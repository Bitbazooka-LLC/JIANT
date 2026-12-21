/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) smp.c's recorder (after seq.c: the tempo, the transport's clock; audio.c calls smp_tap) */
/* ---------------------------------------------------------------------------------------- the recorder --- */
enum { RS_IN, RS_MST, RS_BOTH, RS_T1, RS_THIS = RS_T1 + 6, RS_N };   /* SRC ((beta17) T1..T6, THIS: a track alone) */
enum { RQ_OFF, RQ_WAIT, RQ_REC, RQ_DONE };              /* the recorder's state */
static struct {
    volatile uint8_t st;
    uint8_t slot, src, sh, ph, trk;
    int32_t acc;
    uint32_t want;                                      /* frames to record */
    senc_t e;
} srec;
static uint32_t srec_pk;                                /* the recording's peak (the REC page's meter) */
static uint8_t srec_lv[48];                             /* (beta17) the take's loudness, 48 steps of it (the REC page's
                                                         * mosaic, ui_play.c pm_rec) */
static uint8_t srec_cut;                                /* the last arm: shorter than BARS (the arena, or 65536 frames) */
/* (audio.c audio_block, after the mix: out = the main out, interleaved Q15, before the click) */
static void smp_tap(const int32_t *out, uint32_t n)
{
    uint32_t i;
    uint64_t gi = 0, gs = 0;
    if (smp_live_want && !smp_live_hold) {
        int in = uin_on && !smp_live_src;
        for (i = 0; i < n; i++) {
            int32_t x = in ? (uin_l[i] + uin_r[i]) >> 1 : smp_gm ? smp_mst[0][i] + smp_mst[1][i]
                                                                 : (out[2u * i] + out[2u * i + 1u]) >> 1;
            if (smp_gm) {                               /* (beta17) GRAIN's own, through its FEEDBACK (smp.c smp_gm_w) */
                int32_t y = smp_self[0][i] + smp_self[1][i];
                static int32_t dmp;                     /* (beta44) the loop damped (~4.5 kHz, one pole): SHIMMER's
                                                         * octaves up each time round die away rather than pile into
                                                         * hiss */
                dmp += ((y - dmp) * 15000) >> 15;
                x = clamp(soft_knee(x + (int32_t)(((int64_t)dmp * smp_gm_w) >> 12), 20000), -32767, 32767);
                gs += (uint64_t)((int64_t)y * y);
            }
            slive_acc += x;
            if (++slive_ph >= 2u) {                     /* (22.05 kHz: the mean of two) */
                senc_put(&slive, slive_acc >> 1);
                slive_acc = 0;
                slive_ph = 0;
            }
        }
    }
    if (smp_gm) {                                       /* (the cloud's gain, smoothed: a block in 16) */
        uint32_t c = smp_gm_rc[0] + smp_gm_rc[1];
        gi = c ? (uint64_t)((smp_gm_re[0] + smp_gm_re[1]) / c * n) << 10 : 0u;
        smp_gm_ei += (gi >> 4) - (smp_gm_ei >> 4);
        smp_gm_es += (gs >> 4) - (smp_gm_es >> 4);
    }
    smp_live_want = 0;
    smp_live_src = 0;
    smp_live_hold = 0;
    if (srec.st == RQ_OFF || srec.st == RQ_DONE)       /* (a track's take over or called off: no part followed) */
        smp_rp_want = 0;                                  /* (beta17: each block, as want; it never let go before, the
                                                         * ring held from the first FREEZE on) */
    if (srec.st == RQ_WAIT) {                           /* the next bar's first block (stopped: at once) */
        if (song.playing && !(clk_pos != CLK_START && (clk_step & 15u) == 0u && clk_pos < n &&
                              (clk_step >> 4) % (srec_sync ? srec_sync : 1u) == 0u))   /* (beta102: a loop's first bar) */
            return;
        srec.st = RQ_REC;
    }
    if (srec.st != RQ_REC)
        return;
    for (i = 0; i < n && srec.e.n < srec.want; i++) {
        int32_t x = srec.src >= RS_T1 ? smp_rtrk[0][i] + smp_rtrk[1][i]
                  : srec.src == RS_MST ? (out[2u * i] + out[2u * i + 1u]) >> 1 : uin_on ? (uin_l[i] + uin_r[i]) >> 1 : 0;
        if (srec.src == RS_BOTH)
            x = (x + ((out[2u * i] + out[2u * i + 1u]) >> 1)) >> 1;
        srec.acc += x;
        if (++srec.ph >= 1u << srec.sh) {
            int32_t y = srec.acc >> srec.sh, a = y < 0 ? -y : y;
            if ((uint32_t)a > srec_pk)
                srec_pk = (uint32_t)a;
            {
                uint32_t q = srec.e.n * 48u / (srec.want | 1u);
                if (q < 48u && (uint32_t)(a >> 7) > srec_lv[q])
                    srec_lv[q] = (uint8_t)(a >> 7 > 255 ? 255 : a >> 7);
            }
            senc_put(&srec.e, y);
            srec.acc = 0;
            srec.ph = 0;
        }
    }
    if (srec.e.n >= srec.want) {
        srec.st = RQ_DONE;
        smp_rp_want = 0;
    }
}

/* arm: slot k, from src, bars of the tempo (0 a beat .. 5 8 bars), at rate (the REC page's RATE: 0..2 44K 22K 11K in
 * 8-bit mu-law, 3..5 the same in 4-bit ADPCM: twice as long). The slot's old recording goes first (the factory's plays
 * until the new one is done). Main loop */
static const uint8_t SREC_BEATS[6] = {1, 2, 4, 8, 16, 32};
static uint32_t smp_free_frames(uint32_t rate)          /* what the arena still takes at that RATE, frames */
{
    uint32_t b = SMP_ARENA - smp_top;
    return (rate % 6u < 3u ? b : b / SMP_BB * SMP_BLK) & ~(SMP_BLK - 1u);
}
static void smp_rec_arm(uint32_t k, uint32_t src, uint32_t bars, uint32_t rate, uint32_t trk)
{
    uint32_t cap, want, sh = rate % 3u;
    k %= SMP_N;
    srec.st = RQ_OFF;
    smp_free(k);
    cap = smp_free_frames(rate);
    want = (beat_real() * SREC_BEATS[bars % 6u]) >> (sh % 3u);
    want = (want + SMP_BLK - 1u) & ~(SMP_BLK - 1u);
    srec_cut = want > cap || want > SMP_MAXFR;
    if (want > cap) want = cap;
    if (want > SMP_MAXFR) want = SMP_MAXFR;
    srec.slot = (uint8_t)k;
    srec.src = (uint8_t)(src % RS_N);
    if (srec.src == RS_THIS)                            /* (the track that records: EXT, what it makes of its input) */
        srec.src = (uint8_t)(RS_T1 + trk % 6u);
    srec.sh = (uint8_t)(sh % 3u);
    srec.trk = (uint8_t)trk;
    srec.ph = 0;
    srec.acc = 0;
    srec.want = want;
    srec.e.d = smp_arena + smp_top;
    srec.e.n = 0;
    srec.e.wrap = 0;
    srec.e.u = rate % 6u < 3u;
    srec.e.idx = 24;                                    /* (a mid step: a steep start overloads less) */
    srec_pk = 0;
    memset(srec_lv, 0, sizeof srec_lv);
    smp_rp_want = srec.src >= RS_T1 && want ? (uint8_t)(srec.src - RS_T1 + 1u) : 0u;
    if (want)
        srec.st = RQ_WAIT;
}
/* the recording done: the slot plays it (main loop). Its name "REC" and the slot's number */
static uint32_t smp_rec_take(void)
{
    smp_t *s;
    uint32_t fr;
    if (srec.st != RQ_DONE)
        return 0;
    fr = srec.e.n & ~(SMP_BLK - 1u);
    s = &smp[srec.slot];
    srec.st = RQ_OFF;
    if (!fr)
        return 0;
    fm1_irq_off();
    s->d = srec.e.d;
    s->fr = (uint16_t)fr;
    s->sh = srec.sh;
    s->fmt = srec.e.u ? SMP_ULAW : SMP_ADPCM;
    s->root = 60;
    s->tn = 0;
    s->user = 1;
    s->saved = 0;
    s->nm[0] = 'R'; s->nm[1] = 'E'; s->nm[2] = 'C';
    s->nm[3] = (char)('0' + (srec.slot + 1u) / 10u);
    s->nm[4] = (char)('0' + (srec.slot + 1u) % 10u);
    s->nm[5] = 0;
    smp_top += smp_fbytes(fr, s->fmt);
    fm1_irq_on();
    return 1;
}
static int smp_rec_busy(uint32_t k) { return srec.st != RQ_OFF && srec.slot == k % SMP_N; }   /* (the pages: REC ..) */
static uint32_t smp_rec_pct(void)                       /* how far the recording is, % (0 waiting) */
{
    return srec.st == RQ_REC && srec.want ? srec.e.n * 100u / srec.want : 0u;
}
