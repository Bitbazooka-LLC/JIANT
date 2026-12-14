/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* WAVE: a wavetable, JIANT BYTE's (eng_wave.c, BYTE main 94f8ac9) made of tables. Two oscillators, each a table of
 * eight frames of 128 points, read between two points and two frames (bilinear); POS moves through the frames:
 *   A      the first oscillator's table       POS    the position (the matrix's SHAPE moves it too), glided a sample
 *   WARP   the phase bent before the table: OFF SYNC BEND MIRROR QUANT FM (B into A's phase)      AMT its amount
 *   B      the second oscillator's table      MIX    A .. B (B at the same POS)
 *   DETUNE 0 one voice; up three, spread around the note                           SUB    a sine an octave down
 * A and B pick one of BYTE's 16 waves (BYTE draws each from a formula of its formula machine, f(w, A): here they are
 * that formula's frames at POS k x 127 / 7, made by tools/gen_wave_tables.c with BYTE's own machine and kept Rice-coded
 * in wave_tables.h, ~8 KB) or a user table U1..U6 (Studio's wavetable editor, EDITOR_PROTOCOL.md 1.7: editor_wt.c
 * stores them, flash 0xD0000..0xD7FFF; an empty, damaged or 16-bit one, and a stored U7 / U8 of before, play SINE).
 * A user table's frames are BYTE's dynamic grid (wt-core.js userGrid): na frames (8, or 6 when B is a user table
 * heard too: a deviation of FM's; in BYTE only A can be a user table, and nb is 2 when B, a formula, is FM 4 or 14
 * and heard, 0 with SHEPARD) for the POS the part can reach (wv_span, mod.c: the knob's POS
 * and the depths of what moves it, the LFO's, the envelope's, the matrix's; all of 0 .. 127 when something can move it
 * without a depth: CLAY, a route to POS itself), frame k at POS g0 + k gs, each as BYTE's wt_user_frame builds it
 * (wv_draw: the codes read from the flash through XIP), then read as BYTE reads them (wv_fpos). Drawn again, one frame
 * a block, only when the grid's key (the slot, g0, gs, na; the slot's generation: editor_wt.c wt_redo) changes; the
 * table read straight from the flash at POS meanwhile (wv_dread): no silence, nothing half drawn heard. The factory
 * tables keep their fixed grid (POS k x 127 / 7, eight frames). Not BYTE's: CAOS, the spectral warps (SMEAR SKEW
 * SHEPARD DISPERSE), VOICES WIDTH BLEND
 * FRAMES; BITS and NOISE are tables here (BYTE runs their formula as written).
 *
 * Memory: none of its own but a few bytes a part. The frames are int8 in the part's COMB line (voice.c comb_buf: 2 KB,
 * A's eight frames in its first half, B's in its second), free while the part is WAVE: a COMB TYPE plays as BP (as
 * STRING's: string_block), and the line is the tables' again after anything else used it (the COMB, STRING: wave_block
 * finds its marks changed, wv_sig) -- the tables decoded again, four frames a block, the
 * part held silent meanwhile and in again after (voice.c's fade-in, t->xin). Voice state: ph[0..2] the three phases,
 * s[0] POS at the last sample (Q8 + 1), s[3] the sub's phase. Engine 9 (PHYS's, retired in TONIC: its old sounds still
 * play as ANALOG, core.h eng_phys_old) */
#include "wave_tables.h"
/* A's and B's names (BYTE's waves, then the user tables), WARP's: lists of pointers (params.c desc_nm reads a packed
 * list only inside PNB or PNE, and icons.c / ui_graph.c index d->names), here (build.py late_tables: out of .rodata,
 * the sound's recorded tables where they were) */
static const char *const N_WAVEF[] = {"SINE", "FM2", "FMR", "TRISY", "SAWSQ", "DRIVE", "RING", "FOLD", "ODD", "PULSE",
                                      "STEP", "BITS", "FORMT", "NOISE", "SINTR", "SATUR", "U1", "U2", "U3", "U4", "U5",
                                      "U6"};
static const char *const N_WWARP[] = {"OFF", "SYNC", "BEND", "MIRROR", "QUANT", "FM"};
enum { WW_OFF, WW_SYNC, WW_BEND, WW_MIRROR, WW_QUANT, WW_FM, WW_N };
#define WV_NU 6u                                     /* user tables U1..U6 (A and B: WT_NF + 0 .. 5; editor_wt.c's slots) */
#define WV_NT (WT_NF + WV_NU)
#define WV_FN 128u                                   /* points a frame */
#define WV_HALF 1024u                                /* bytes an oscillator: eight frames */
#define WV_STEPS 4u                                  /* frames decoded a block, a part */
#define WV_CH 32u                                    /* samples a pass (the arrays on the audio's stack) */
static int16_t comb_buf[NTRK][1024] __attribute__((section(".pool")));   /* (voice.c's, COMB_LEN: here int8 frames) */
typedef struct {
    uint8_t want[2], have[2];                        /* A's and B's table + 1: asked for, whole in the line (0: none) */
    uint8_t mx0, mx1;                                /* MIX at the block's start and end */
    uint8_t am0, am1;                                /* .. AMT (FM's index, ramped as MIX: a step of it is one of A's phase) */
    uint16_t gk[2][2];                               /* a factory half: [0] the next step of its decoding; a user half:
                                                      * its grid's key, g0 (Q8, signed) and gs (bit 15: six frames, 0:
                                                      * one), whole when have = want, else have 0x40 | the frames drawn */
    uint32_t sig;                                    /* the whole halves' marks (wv_sig) at the last block */
} wv_t;
static wv_t wv[NTRK] __attribute__((section(".pool")));   /* (zeroed at boot; .pool: .bss as it was, the sound's code where it was) */
/* (EDITOR_PROTOCOL.md 1.7) the user slots as the audio reads them (editor_wt.c sets them, the interrupts off): each
 * slot's sector (0xFF none), the directory's current copy (its headers), bit u of play: slot u holds a table WAVE
 * plays (stored whole, 8-bit) */
static struct { uint8_t sec[WV_NU], cur, play; } wvs __attribute__((section(".pool")));
static int wv_user_ok(uint32_t u) { return u < WV_NU && ((wvs.play >> u) & 1u); }
#define WV_FMAX 32u                                  /* frames a played user table holds at most (editor_wt.c WT_FMAX) */
#define WV_USEC(k) (0xD0000u + (k) * 4096u)          /* (editor_wt.c WT_SEC) a table's codes */
#define WV_UHDR(c, s) (0xD6000u + (c) * 4096u + 256u + (s) * 256u)   /* (storage.c: OBJ_WTDIR's copy c) slot s's header */
#ifndef WV_FLASH                                     /* the flash read through XIP (the plain window: bt_hw_seg at power-on;
                                                      * written only the core 1 parked and the cache dropped after,
                                                      * fm1_flash.h; the host: tests/hostsim.c) */
#include "fm1_xip.h"
#define WV_FLASH(off) fm1_xip_ptr(off)
#endif

/* k bits from bit *b of s, LSB first */
static uint32_t wv_bits(const uint8_t *s, uint32_t *b, uint32_t k)
{
    uint32_t v = 0, j;
    for (j = 0; j < k; j++, ++*b)
        v |= (uint32_t)((s[*b >> 3] >> (*b & 7u)) & 1u) << j;
    return v;
}
/* a kept frame from its code s (tools/gen_wave_tables.py): its predictor, k, then 128 Rice-coded residuals; pv the
 * frame before (predictors 2 and 3) */
static void wv_frame(int8_t *x, const int8_t *pv, const uint8_t *s)
{
    uint32_t b = 0, m = wv_bits(s, &b, 2u), k = wv_bits(s, &b, 3u), i;
    for (i = 0; i < WV_FN; i++) {
        uint32_t q = 0, u;
        int32_t a = i ? x[i - 1u] : 0, p;
        while (q < 1024u && wv_bits(s, &b, 1u))
            q++;
        u = q << k | wv_bits(s, &b, k);
        p = m == 0u ? a : m == 1u ? 2 * a - (i > 1u ? x[i - 2u] : 0) : m == 2u ? pv[i] : pv[i] + a - (i ? pv[i - 1u] : 0);
        x[i] = (int8_t)(p + (u & 1u ? -(int32_t)((u + 1u) >> 1) : (int32_t)(u >> 1)));
    }
}
/* step s of factory table f into the eight frames at F: its kept frames one a step, then the rest (copies of SINE's,
 * the blend of POS 0's and 127's); 1 when they are whole */
static int wv_step(int8_t *F, uint32_t f, uint32_t s)
{
    uint32_t n = WT_KEPT[f], j = 0, i, g;
    for (i = 0; i < f; i++)
        j += WT_KEPT[i];
    if (s < n) {
        g = n == 2u ? s * 7u : s;                    /* (the grid's frame it is) */
        wv_frame(F + g * WV_FN, s ? F + (n == 2u ? 0u : g - 1u) * WV_FN : 0, WT_Z + WT_FOFF[j + s]);
        return n == 8u && s == 7u;
    }
    for (g = 1; g < 7u + (n == 1u); g++)
        for (i = 0; i < WV_FN; i++)
            F[g * WV_FN + i] = (int8_t)(n == 1u ? F[i] : (((int32_t)F[i] * (int32_t)(7u - g) + (int32_t)F[7u * WV_FN + i] *
                                                              (int32_t)g + 896) * 2 + 7) / 14 - 128);
    return 1;
}
/* the part plays: each factory half whole (a user half always: read from the flash while its grid is drawn, wv_dread) */
static int wv_ready(const wv_t *w)
{
    return w->want[0] && (w->want[0] > WT_NF || w->have[0] == w->want[0]) && (w->want[1] > WT_NF || w->have[1] == w->want[1]);
}
/* the table a value of A or B plays: a user slot empty or damaged, or past U6 (a U7 / U8 stored before), SINE */
static uint32_t wv_table(int32_t v)
{
    uint32_t f = v < 0 ? 0u : (uint32_t)v;
    return f >= WV_NT || (f >= WT_NF && !wv_user_ok(f - WT_NF)) ? 0u : f;
}

/* the halves whole (bit h: A, B) */
static uint32_t wv_whole(const wv_t *w)
{
    return (uint32_t)(w->want[0] && w->have[0] == w->want[0]) | (uint32_t)(w->want[1] && w->have[1] == w->want[1]) << 1;
}
/* the line's marks: two words of each of its eight 256-byte stretches (a STRING voice's line each: STRING clears its
 * own at a note from silence, the COMB the whole at its start), those of the halves hm, mixed. Another's sound in the
 * line since (STRING's, the COMB's, the part asleep or another engine meanwhile) changes them: no clock of the
 * audio's needed (one would reorder the globals the sound's recorded code reaches, tools/audio_layout.txt) */
static uint32_t wv_sig(const int16_t *L, uint32_t hm)
{
    uint32_t s = hm, k;
    for (k = 0; k < 8u; k++)
        if ((hm >> (k >> 2)) & 1u)
            s = (s << 5 | s >> 27) ^ (uint16_t)L[k * 128u + 16u] ^ (uint32_t)(uint16_t)L[k * 128u + 80u] << 16;
    return s;
}

/* BYTE's LUT (wt-device.h): code c as int16, LINEAR c x 256, MULAW (mu 7) WT_MU (-128: -32768) */
static const int16_t WT_MU[128] = {
    0, 77, 155, 234, 314, 396, 479, 564, 650, 737, 826, 917, 1008, 1102, 1197, 1293, 1391, 1491, 1592, 1695, 1800, 1906,
    2014, 2124, 2236, 2349, 2465, 2582, 2701, 2823, 2946, 3071, 3199, 3328, 3460, 3594, 3730, 3868, 4008, 4151, 4296, 4444,
    4594, 4747, 4902, 5059, 5219, 5382, 5548, 5716, 5887, 6061, 6238, 6417, 6600, 6785, 6974, 7166, 7361, 7559, 7761, 7965,
    8174, 8385, 8600, 8819, 9041, 9267, 9497, 9730, 9967, 10209, 10454, 10703, 10957, 11214, 11476, 11742, 12013, 12288,
    12567, 12851, 13140, 13434, 13732, 14035, 14344, 14657, 14976, 15300, 15629, 15964, 16304, 16650, 17001, 17359, 17722,
    18091, 18466, 18848, 19236, 19630, 20031, 20438, 20852, 21273, 21701, 22136, 22578, 23027, 23484, 23948, 24421, 24900,
    25388, 25884, 26388, 26900, 27421, 27950, 28488, 29035, 29591, 30156, 30731, 31315, 31909, 32512};
#define WT_MUL(c) ((c) == -128 ? -32768 : (c) < 0 ? -WT_MU[-(c)] : WT_MU[(c)])   /* (MULAW's; LINEAR's c x 256) */
/* a point of user slot s's table at a stored-frame position: codes ca (frame i, gain ga) and cb (frame j, gb) blended
 * by fr (Q12), BYTE's wt_pt and wt_user_frame, then rounded to the line's int8 */
static inline int32_t wv_pt(int32_t ca, int32_t cb, int32_t ga, int32_t gb, int32_t fr, uint32_t enc)
{
    int32_t ya = enc ? (WT_MUL(ca) * ga) >> 8 : ca * ga, yb = enc ? (WT_MUL(cb) * gb) >> 8 : cb * gb;
    int32_t v = (int16_t)(ya + (((yb - ya) * fr) >> 12));
    return clamp((v + 128) >> 8, -128, 127);
}
/* user slot s's header and codes in the flash (XIP), its frames (a header the CRC passed: 1 .. 32) */
static const uint8_t *wv_uhdr(uint32_t s) { return WV_FLASH(WV_UHDR(wvs.cur & 1u, s)); }
static const int8_t *wv_ucode(uint32_t s) { return (const int8_t *)WV_FLASH(WV_USEC(wvs.sec[s] < WV_NU ? wvs.sec[s] : 0u)); }
static uint32_t wv_unf(const uint8_t *hd) { return hd[5] - 1u < WV_FMAX ? hd[5] : 1u; }
/* POS p (Q8) as user slot s's stored-frame position (Q12): wt_user_frame's (the POS clamped to 0 .. 127) */
static int32_t wv_upos(uint32_t s, int32_t p)
{
    uint32_t q = (uint32_t)(p < 0 ? 0 : p > (127 << 8) ? (127 << 8) : p);
    return (int32_t)(q * (wv_unf(wv_uhdr(s)) - 1u) * 16u / 127u);
}
/* one frame of user slot s into F (128 points): BYTE's wt_user_frame at POS pq, rounded to int8. In the audio's block
 * (one a block: wv_user), read from the flash, nothing kept */
static __attribute__((noinline)) void wv_draw(int8_t *F, uint32_t s, int32_t pq)
{
    const uint8_t *hd = wv_uhdr(s);
    const int8_t *cd = wv_ucode(s);
    uint32_t nf = wv_unf(hd), enc = hd[9], x, q = (uint32_t)wv_upos(s, pq), i = q >> 12, j = i + 1u < nf ? i + 1u : i;
    int32_t fr = (int32_t)(q & 4095u), ga = hd[164u + i] + 1, gb = hd[164u + j] + 1;
    const int8_t *a = cd + i * WV_FN, *b = cd + j * WV_FN;
    if (!enc)                                        /* (LINEAR: (c x 256 x g) >> 8 is c x g) */
        for (x = 0; x < WV_FN; x++) {
            int32_t ya = a[x] * ga, v = (int16_t)(ya + (((b[x] * gb - ya) * fr) >> 12));
            F[x] = (int8_t)clamp((v + 128) >> 8, -128, 127);
        }
    else
        for (x = 0; x < WV_FN; x++)
            F[x] = (int8_t)wv_pt(a[x], b[x], ga, gb, fr, 1u);
}
/* user slot s read straight from the flash at phases W, the stored-frame position q (Q12) dq further a sample, as
 * wv_read reads a grid (Q16): the table at POS itself, while its grid is drawn (no silence, nothing half drawn read) */
static __attribute__((noinline)) void wv_dread(uint32_t s, const uint32_t *W, uint32_t n, int32_t q, int32_t dq, int32_t *y)
{
    const uint8_t *hd = wv_uhdr(s);
    const int8_t *cd = wv_ucode(s);
    uint32_t nf = wv_unf(hd), enc = hd[9], i;
    for (i = 0; i < n; i++, q += dq) {
        uint32_t w = W[i] & 0xFFFFu, x0 = w >> 9, x1 = (x0 + 1u) & (WV_FN - 1u), f = (uint32_t)q >> 12, g = f + 1u < nf ? f + 1u : f;
        int32_t fr = (int32_t)((uint32_t)q & 4095u), ga = hd[164u + f] + 1, gb = hd[164u + g] + 1;
        const int8_t *a = cd + f * WV_FN, *b = cd + g * WV_FN;
        int32_t v0 = wv_pt(a[x0], b[x0], ga, gb, fr, enc), v1 = wv_pt(a[x1], b[x1], ga, gb, fr, enc);
        y[i] = (v0 << 9) + (v1 - v0) * (int32_t)(w & 511u);
    }
}
/* (mod.c) how far POS can move from the knob's base on part t: lo .. hi (Q8, 0 .. 127 << 8), BYTE's wf_span */
static void wv_span(const track_t *t, int32_t base, int32_t *lo, int32_t *hi);
/* the user halves of mask u: BYTE's userGrid for the POS the part can reach (wv_span: its parameters, not what it
 * does now: a steady LFO keeps the key), drawn a frame a block when its key changes (have: 0x40 | the frames drawn;
 * read from the flash meanwhile, wv_dread). Nothing can move POS: one frame, at the knob's POS; else na frames gs apart
 * from g0, the frame at or before lo on the knob's POS + k gs. na: 8, or 6 when B is a user table heard too (FM's: BYTE's
 * B is no user table, its 6 when B is a formula heard) */
static __attribute__((noinline)) void wv_user(track_t *t, wv_t *w, int8_t *F, uint32_t u, uint32_t needb)
{
    int32_t base = clamp(t->p[P_E1], 0, 127) << 8, lo, hi, g0;
    uint32_t h, gs, na, key, k;
    wv_span(t, base, &lo, &hi);
    if (hi <= lo)
        g0 = base, gs = 0, na = 1;
    else {
        na = (u & 2u) && needb ? 6u : 8u;
        gs = (uint32_t)(hi - lo) / (na - 2u) + 1u;
        g0 = base - (base - lo + (int32_t)gs - 1) / (int32_t)gs * (int32_t)gs;
    }
    key = gs | (na == 6u ? 0x8000u : 0u);
    for (h = 0; h < 2u; h++) {
        if (!((u >> h) & 1u) || (h && !needb))      /* (B unheard: not drawn now) */
            continue;
        if (w->gk[h][0] != (uint16_t)g0 || w->gk[h][1] != key || !(w->have[h] == w->want[h] || (w->have[h] & 0x40u))) {
            w->gk[h][0] = (uint16_t)g0;              /* (a new key: drawn again from its first frame) */
            w->gk[h][1] = (uint16_t)key;
            w->have[h] = 0x40u;
        }
        if (w->have[h] == w->want[h])
            continue;
        k = w->have[h] & 15u;
        wv_draw(F + h * WV_HALF + k * WV_FN, w->want[h] - 1u - WT_NF, g0 + (int32_t)(k * gs));
        w->have[h] = (uint8_t)(k + 1u == na ? w->want[h] : 0x40u | (k + 1u));
    }
}
/* POS p (Q8) as half h's frame (Q12): a factory table's fixed grid (frame k at POS k x 127 / 7); a user table's
 * drawn grid as BYTE reads it ((p - g0) x rq >> 16, rq = 4096 x 65536 / gs, within its frames); a user table whose
 * grid is being drawn: its stored-frame position (wv_dread) */
static int32_t wv_fpos(const wv_t *w, uint32_t h, int32_t p)
{
    uint32_t g = w->gk[h][1], gs = g & 0x7FFFu;
    int32_t f, top = (g >> 15 ? 5 : 7) << 12;
    if (w->want[h] <= WT_NF)
        return p * 112 / 127;
    if (w->have[h] != w->want[h])
        return wv_upos(w->want[h] - 1u - WT_NF, p);
    if (!gs)
        return 0;
    f = (int32_t)(mul64(p - (int16_t)w->gk[h][0], (int32_t)((4096u << 16) / gs)) >> 16);   /* (core.h: the CPU's fault) */
    return f < 0 ? 0 : f > top ? top : f;
}

/* once a block and part: A's and B's frames into the line when they are not there (a factory table's decoded, the
 * part held silent until they are; a user table's grid drawn: wv_user); MIX's ramp */
static void wave_block(track_t *t)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, h, n = 0, hm, u = 0;
    wv_t *w = &wv[ti];
    int8_t *F = (int8_t *)comb_buf[ti];
    if (FT_IS_COMB(ft_of(t->p)))                     /* (the line is the tables': a COMB TYPE plays as BP) */
        t->p[P_FTYPE] = FT_BP;
    if ((hm = wv_whole(w)) && wv_sig(comb_buf[ti], hm) != w->sig) {   /* (the line another's meanwhile) */
        w->have[0] = w->have[1] = 0;
        w->gk[0][0] = w->gk[1][0] = 0;
    }
    w->mx0 = w->mx1;
    w->mx1 = (uint8_t)clamp(t->p[P_E5], 0, 127);
    w->am0 = w->am1;
    w->am1 = (uint8_t)clamp(t->p[P_E3], 0, 127);
    for (h = 0; h < 2u; h++) {
        uint32_t f = wv_table(t->p[h ? P_E4 : P_E0]);
        if (w->want[h] != f + 1u) {
            w->want[h] = (uint8_t)(f + 1u);
            w->have[h] = 0;
            w->gk[h][0] = 0;
        }
        if (f >= WT_NF) {                            /* (a user table: its grid, below) */
            u |= 1u << h;
            continue;
        }
        while (w->have[h] != w->want[h] && n++ < WV_STEPS)
            if (wv_step(F + h * WV_HALF, f, w->gk[h][0]++))
                w->have[h] = w->want[h];
    }
    if (u)                                           /* (B heard: MIX, its ramp, or WARP FM) */
        wv_user(t, w, F, u, w->mx0 || w->mx1 || clamp(t->p[P_E2], 0, WW_N - 1) == WW_FM);
    w->sig = wv_sig(comb_buf[ti], wv_whole(w));
    if (!wv_ready(w)) {                              /* held silent, then in (voice.c track_render: t->xin) */
        if (!t->xin_len)
            t->xin_len = (uint8_t)(128u / CTL);
        t->xin = (uint8_t)(t->xin_len + 1u);
    }
}

/* the phase w (Q16 turns) bent by WARP, its amount k (0 .. 127): BYTE's wave_warp / wph_init / wave_phw (BEND MIRROR:
 * their slopes once a block) */
typedef struct { uint32_t warp, amt, mb, r0, r1, sm; } wph_t;
static void wph_init(wph_t *q, uint32_t warp, uint32_t amt)
{
    q->warp = warp, q->amt = amt, q->mb = 0, q->sm = warp == WW_SYNC ? 16u + amt * 112u / 127u : 0u;   /* (SYNC: x1 .. x8) */
    if (warp == WW_BEND || warp == WW_MIRROR) {
        uint32_t top = warp == WW_BEND ? 32768u : 65535u;
        q->mb = warp == WW_BEND ? 32768u - amt * 29491u / 127u : 65535u - amt * 32767u / 127u;
        q->r0 = (top << 16) / q->mb, q->r1 = (top << 16) / (65536u - q->mb);
    }
}
static uint32_t wv_phw(const wph_t *q, uint32_t *W, uint32_t n, uint32_t ph, uint32_t iu)
{
    uint32_t i, mb = q->mb;
    if (mb) {
        for (i = 0; i < n; i++, ph += iu) {
            uint32_t w = ph >> 16;
            w = w < mb ? (uint32_t)(((uint64_t)w * q->r0) >> 16) : q->warp == WW_BEND ? 32768u + (uint32_t)(((uint64_t)(w - mb) * q->r1) >> 16)
                : (uint32_t)(((uint64_t)(65535u - w) * q->r1) >> 16);
            W[i] = w & 0xFFFFu;
        }
    } else if (q->sm)
        for (i = 0; i < n; i++, ph += iu)
            W[i] = ((ph >> 16) * q->sm >> 4) & 0xFFFFu;
    else if (q->warp == WW_QUANT) {                  /* 64 .. 4 steps a cycle */
        uint32_t s = 65536u / (64u - q->amt * 60u / 127u);
        for (i = 0; i < n; i++, ph += iu)
            W[i] = (ph >> 16) / s * s;
    } else
        for (i = 0; i < n; i++, ph += iu)
            W[i] = ph >> 16;
    return ph;
}
/* eight frames F read at phases W, the frame fi (Q12) dfi further a sample: Q16 (a frame's int8 x 512) */
static void wv_read(const int8_t *F, const uint32_t *W, uint32_t n, int32_t fi, int32_t dfi, int32_t *y)
{
    uint32_t i;
    for (i = 0; i < n; i++, fi += dfi) {
        uint32_t w = W[i] & 0xFFFFu, j = w >> 9, j1 = (j + 1u) & (WV_FN - 1u), b = (uint32_t)fi & 4095u;
        const int8_t *r = F + ((uint32_t)fi >> 12) * WV_FN;
        int32_t x = (int32_t)(w & 511u), a = (r[j] << 9) + (r[j1] - r[j]) * x;
        if (b) {
            const int8_t *q = r + WV_FN;
            int32_t c = (q[j] << 9) + (q[j1] - q[j]) * x;
            a += ((c - a) * (int32_t)b) >> 12;
        }
        y[i] = a;
    }
}

static void wave_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->ph[0] = v->ph[1] = v->ph[2] = 0;
    v->s[0] = 0;
    v->s[3] = 0;
}

static void wave_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, u, o;
    const wv_t *w = &wv[ti];
    const int8_t *FA = (const int8_t *)comb_buf[ti], *FB = FA + WV_HALF;
    uint32_t warp = (uint32_t)clamp(p[P_E2], 0, WW_N - 1), amt = (uint32_t)clamp(p[P_E3], 0, 127);
    uint32_t det = (uint32_t)clamp(p[P_E6], 0, 127), sub = (uint32_t)clamp(p[P_E7], 0, 127), inc = m->inc;
    uint32_t nu = det ? 3u : 1u, dr = (w->want[0] > WT_NF && w->have[0] != w->want[0]) |   /* (bit h: half h read from */
                  (uint32_t)(w->want[1] > WT_NF && w->have[1] != w->want[1]) << 1;    /* the flash, wv_dread) */
    int32_t p1 = clamp((clamp(p[P_E1], 0, 127) << 8) + m->shape - (64 << 8), 0, 127 << 8), p0 = v->s[0] ? v->s[0] - 1 : p1;
    int32_t fi, dfi, fb, dfb, mx, dmx, am, dam;      /* (POS Q8 -> A's and B's frame, Q12: wv_fpos) */
    wph_t wq;
    if (!n || !wv_ready(w))
        return;
    v->s[0] = p1 + 1;
    fi = wv_fpos(w, 0u, p0);
    dfi = (wv_fpos(w, 0u, p1) - fi) / (int32_t)n;
    fi += dfi;
    fb = wv_fpos(w, 1u, p0);
    dfb = (wv_fpos(w, 1u, p1) - fb) / (int32_t)n;
    fb += dfb;
    dmx = ((w->mx1 - w->mx0) << 8) / (int32_t)n;
    mx = (w->mx0 << 8) + dmx;
    dam = ((w->am1 - w->am0) << 8) / (int32_t)n;
    am = (w->am0 << 8) + dam;
    wph_init(&wq, warp, amt);
    for (o = 0; o < n; o += WV_CH) {
        uint32_t c = n - o < WV_CH ? n - o : WV_CH, needb = mx || dmx || warp == WW_FM;
        int32_t acc[WV_CH], ya[WV_CH], yb[WV_CH];
        uint32_t W[WV_CH];
        for (i = 0; i < c; i++)
            acc[i] = 0;
        for (u = 0; u < nu; u++) {
            uint32_t ph = v->ph[u], iu = u == 0u ? inc : u == 1u ? inc + (inc >> 16) * det * 3u : inc - (inc >> 16) * det * 3u;
            if (warp == WW_OFF && !needb && !(dr & 1u)) {   /* (one table, the phase as it runs) */
                int32_t q = fi;
                for (i = 0; i < c; i++, ph += iu, q += dfi) {
                    uint32_t j = ph >> 25, j1 = (j + 1u) & (WV_FN - 1u), b = (uint32_t)q & 4095u;
                    const int8_t *r = FA + ((uint32_t)q >> 12) * WV_FN;
                    int32_t x = (int32_t)(ph >> 16 & 511u), a = (r[j] << 9) + (r[j1] - r[j]) * x;
                    if (b) {
                        const int8_t *s = r + WV_FN;
                        int32_t d = (s[j] << 9) + (s[j1] - s[j]) * x;
                        a += ((d - a) * (int32_t)b) >> 12;
                    }
                    acc[i] += a;
                }
            } else {
                ph = wv_phw(&wq, W, c, ph, iu);
                if (needb)
                    dr & 2u ? wv_dread(w->want[1] - 1u - WT_NF, W, c, fb, dfb, yb) : wv_read(FB, W, c, fb, dfb, yb);
                if (warp == WW_FM)                   /* FM: B into A's phase, AMT the index (up to a turn) */
                    for (i = 0; i < c; i++)
                        W[i] = (W[i] + (uint32_t)(((yb[i] >> 1) * ((am + dam * (int32_t)i) >> 1)) >> 13)) & 0xFFFFu;
                dr & 1u ? wv_dread(w->want[0] - 1u - WT_NF, W, c, fi, dfi, ya) : wv_read(FA, W, c, fi, dfi, ya);
                if (mx || dmx)                       /* A .. B (Q8 MIX ramped) */
                    for (i = 0; i < c; i++)
                        ya[i] += (((yb[i] - ya[i]) >> 1) * ((mx + dmx * (int32_t)i) >> 1)) >> 13;
                for (i = 0; i < c; i++)
                    acc[i] += ya[i];
            }
            v->ph[u] = ph;
        }
        for (i = 0; i < c; i++) {
            int32_t s = nu == 1u ? acc[i] >> 1 : ((acc[i] >> 2) * 18919) >> 14;   /* (Q16 -> Q15; three: / sqrt 3 x 0.5) */
            if (sub) {
                uint32_t sp = (uint32_t)v->s[3];
                s += sine_i(sp) * (int32_t)sub >> 8;
                v->s[3] = (int32_t)(sp + (inc >> 1));
            }
            out[o + i] += voice_amp(soft_knee(s >> 1, 16000) << 1, m, o + i);
        }
        fi += dfi * (int32_t)c;
        fb += dfb * (int32_t)c;
        mx += dmx * (int32_t)c;
        am += dam * (int32_t)c;
    }
}

/* {A, POS, WARP, AMT, B, MIX, DETUNE, SUB}, {A D S R}, fenv, mono: BYTE's WAVE presets (eng_wave.c), but SHEPARD, PPG
 * STEP and WAVE SEQ (the spectral warp, FRAMES STEP and SEQ: not here) and VOICES (P_MORPH on BYTE) */
static const preset_t WAVE_PRESETS[] = {
    {"INIT WAVE", {0, 0, 0, 0, 0, 0, 0, 0}, {0, 64, 100, 30}, 0, TAG(KEYS), FX(0, 0, 0, 0)},
    {"FM KEYS", {1, 40, 0, 0, 0, 0, 0, 0}, {0, 70, 60, 40}, 0, TAG(KEYS), FX(0, 15, 25, 30), PAT(6),
     MODS(MENV2(0, 60, 0, 30), MMOD(1, PS_ENV2, PD_SHP, 30))},          /* POS opens with the note, closes */
    {"SAW PAD", {4, 20, 0, 0, 3, 50, 40, 0}, {80, 90, 100, 95}, 0, TAG(PAD), FX(0, 40, 30, 60), PAT(5),
     MODS(P_LRATE, 12, MMOD(1, PS_LFO, PD_SHP, 20))},                  /* three voices, POS breathing */
    {"SYNC LEAD", {3, 30, 1, 60, 0, 0, 12, 0}, {2, 70, 100, 40}, 0, 1 | TAG(LEAD), FX(0, 0, 35, 25), PAT(4),
     MODS(MMOD(1, PS_MODW, PD_SHP, 40), P_GLIDE, 10)},
    {"SUB BASS", {7, 30, 2, 40, 0, 0, 0, 80}, {0, 60, 90, 20}, 0, 1 | TAG(BASS), FX(0, 0, 5, 0), PAT(2),
     MODS(P_GLIDE, 8)},
    {"BIT TABLE", {11, 64, 4, 50, 13, 30, 0, 0}, {0, 75, 80, 40}, 0, 1 | TAG(FX), FX(0, 10, 30, 30), PAT(3),
     MODS(P_LWAVE, LW_SH, P_LRATE, -8, MMOD(1, PS_LFO, PD_SHP, 40))},  /* POS jumps each 1/8 */
    {"FM BELL", {0, 0, 5, 70, 2, 0, 0, 0}, {0, 88, 0, 70}, 12, TAG(BELL), FX(0, 20, 35, 55), PAT(7),
     MODS(MMOD(1, PS_VEL, PD_SHP, 30))},                               /* B into A's phase */
    {"FORMANT", {12, 50, 0, 0, 8, 40, 20, 0}, {30, 80, 90, 60}, 0, TAG(PAD), FX(0, 30, 30, 50), PAT(5),
     MODS(P_LRATE, 6, MMOD(1, PS_LFO, PD_SHP, 35))},
    {"REESE", {4, 8, 0, 0, 0, 0, 90, 50}, {0, 70, 110, 25}, 0, 1 | TAG(BASS), FX(10, 0, 0, 10), PAT(2),
     MODS(P_GLIDE, 8, P_FCUT, 76, P_FRES, 30, MLFO(LW_TRI, 20, 0, 14), MMOD(1, PS_LFO, PD_SHP, 16))},
    {"ACID BASS", {3, 6, 0, 0, 0, 0, 0, 30}, {0, 60, 100, 15}, 0, 1 | TAG(BASS), FX(25, 0, 20, 0), PAT(2),
     MODS(P_GLIDE, 12, P_FCUT, 46, P_FRES, 100, MENV2(0, 76, 0, 20), MMOD(1, PS_ENV2, PD_SHP, 50),
          MMOD(2, PS_ENV2, PD_FCUT, 40))},                             /* ENV 2: the sync and the filter snap */
    {"FM GROWL", {5, 27, 5, 30, 2, 0, 0, 40}, {0, 70, 110, 20}, 0, 1 | TAG(BASS), FX(15, 0, 0, 0), PAT(2),
     MODS(P_GLIDE, 6, MENV2(0, 75, 30, 30), MMOD(1, PS_ENV2, PD_E(3), 40), MLFO(LW_TRI, -5, 0, 0),
          MMOD(2, PS_LFO, PD_E(3), 16), MMOD(3, PS_LFO, PD_SHP, 8))}, /* FM's index: struck, then a 1/4 growl */
    {"808 BOOM", {5, 6, 0, 0, 0, 0, 0, 30}, {0, 100, 0, 50}, 0, 1 | TAG(BASS), FX(5, 0, 0, 5), PAT(2),
     MODS(MENV2(0, 68, 0, 10), MMOD(1, PS_ENV2, PD_PITCH, 36), MMOD(2, PS_ENV2, PD_SHP, 40))},   /* the drop, the click */
    {"WOBBLE", {7, 40, 0, 0, 0, 0, 0, 60}, {0, 70, 110, 20}, 0, 1 | TAG(BASS), FX(20, 0, 0, 0), PAT(2),
     MODS(P_FCUT, 96, MLFO(LW_SIN, -8, 0, 20), MMOD(1, PS_LFO, PD_SHP, 40))},   /* the fold in 1/8, from each note */
    {"SWEEP PAD", {7, 0, 0, 0, 0, 0, 40, 0}, {90, 90, 110, 100}, 0, TAG(PAD), FX(0, 30, 30, 70), PAT(5),
     MODS(MENV2(115, 0, 127, 105), MMOD(1, PS_ENV2, PD_SHP, 63), P_LRATE, 10, MMOD(2, PS_LFO, PD_SHP, 14))},   /* ~4 s up */
    {"MORPH PAD", {4, 30, 0, 0, 8, 64, 50, 0}, {70, 90, 110, 95}, 0, TAG(PAD), FX(0, 35, 25, 60), PAT(5),
     MODS(MLFO(LW_TRI, -2, 0, 0), P_LPHASE, -1, MMOD(1, PS_LFO, PD_E(5), 30), MMOD(2, PS_LFO, PD_SHP, -20))},   /* A .. B, 2 bars */
    {"GLASS PAD", {2, 62, 0, 0, 0, 40, 20, 0}, {40, 90, 100, 90}, 0, TAG(PAD), FX(0, 40, 35, 75), PAT(5),
     MODS(P_LRATE, 30, MMOD(1, PS_LFO, PD_E(5), 30), MMOD(2, PS_VEL, PD_SHP, 8))},   /* the 4:1 glass, a sine in and out */
    {"PWM STRNG", {9, 80, 0, 0, 0, 0, 0, 0}, {50, 90, 110, 80}, 0, TAG(PAD), FX(0, 60, 20, 60), PAT(5),
     MODS(P_LRATE, 45, MMOD(1, PS_LFO, PD_SHP, 36))},                  /* the width swung */
    {"SUPERSAW", {4, 0, 0, 0, 0, 0, 127, 20}, {20, 90, 110, 70}, 0, TAG(PAD), FX(0, 60, 30, 55), PAT(5),
     MODS(MENV2(60, 100, 40, 70), MMOD(1, PS_ENV2, PD_SHP, 40), P_DXIMG, 90)},   /* the saws bloom square, settle */
    {"SHIMMER", {14, 40, 3, 20, 0, 0, 30, 0}, {80, 100, 110, 110}, 0, TAG(PAD), FX(0, 50, 60, 100), PAT(5),
     MODS(MENV2(110, 0, 127, 110), MMOD(1, PS_ENV2, PD_SHP, 50), P_LRATE, 30, MMOD(2, PS_LFO, PD_E(3), 20), P_DXIMG, 80)},
    {"DARK DRONE", {8, 30, 0, 0, 0, 0, 60, 60}, {100, 100, 127, 110}, 0, TAG(PAD), FX(10, 20, 20, 80), PAT(5),
     MODS(P_FCUT, 60, P_FRES, 40, MLFO(LW_SIN, 4, 0, 16), MMOD(1, PS_LFO, PD_SHP, 30))},   /* the odd partials, slowly */
    {"FM PLUCK", {1, 0, 0, 0, 0, 0, 0, 0}, {0, 85, 0, 60}, 0, TAG(PLUCK), FX(0, 15, 40, 40), PAT(6),
     MODS(MENV2(0, 70, 0, 40), MMOD(1, PS_ENV2, PD_SHP, 63), MMOD(2, PS_VEL, PD_SHP, 20), P_ED_SHP, 40)},   /* the index struck */
    {"METAL PLK", {2, 90, 1, 0, 0, 0, 0, 0}, {0, 82, 0, 55}, 0, TAG(PLUCK), FX(0, 10, 45, 45), PAT(6),
     MODS(MENV2(0, 72, 0, 40), MMOD(1, PS_ENV2, PD_SHP, 30), MMOD(2, PS_ENV2, PD_E(3), 30))},   /* the ratio steps down */
    {"YAH LEAD", {12, 20, 0, 0, 8, 30, 10, 0}, {5, 80, 110, 40}, 0, 1 | TAG(VOX), FX(0, 10, 40, 35), PAT(4),
     MODS(P_GLIDE, 15, MENV2(65, 75, 30, 40), MMOD(1, PS_ENV2, PD_SHP, 45), P_LRATE, 88, P_LFADE, 70, P_LD_PIT, 1)},   /* "ya" */
    {"CHIME", {6, 100, 0, 0, 0, 120, 0, 0}, {0, 100, 0, 95}, 0, TAG(BELL), FX(0, 20, 40, 65), PAT(7),
     MODS(MENV2(0, 80, 0, 60), MMOD(1, PS_ENV2, PD_E(5), -50))},          /* the 5th and 7th die first */
    {"NOISE RISE", {13, 0, 0, 0, 7, 50, 0, 0}, {60, 90, 127, 90}, 0, 1 | TAG(FX), FX(0, 20, 50, 70), PAT(3),
     MODS(MENV2(112, 0, 127, 90), MMOD(1, PS_ENV2, PD_SHP, 63), MMOD(2, PS_ENV2, PD_PITCH, 40))},   /* finer, up */
    {"HYPER SAW", {4, 0, 0, 0, 0, 0, 100, 0}, {10, 90, 110, 70}, 0, TAG(PAD), FX(0, 30, 30, 60), PAT(5),
     MODS(P_DXIMG, 127)},
};
/* browsing (BYTE's order): KEYS PLUCK, PAD, LEAD VOX, BASS, BELL, FX, INIT */
static const uint8_t WAVE_ORDER[] = {1, 20, 21, 2, 13, 14, 15, 16, 17, 18, 19, 25, 7, 3, 22, 4, 8, 9, 10, 11, 12, 6, 23, 5,
                                     24, 0};
_Static_assert(sizeof WAVE_ORDER == NELEM(WAVE_PRESETS), "WAVE's browsing order: every preset once");
_Static_assert(NELEM(WAVE_PRESETS) <= 32u, "WAVE's stars: four bytes (favorites.c)");

static const engine_t ENG_WAVE = {
    .name = "WAVE",
    .page_title = {"WAVE", "OSC B"},
    .edit = {
        {"A", F_ENUM, 0, WV_NT - 1u, 0, N_WAVEF},
        {"POS", F_PCT, 0, 127, 0, 0},
        {"WARP", F_ENUM, 0, WW_N - 1u, 0, N_WWARP},
        {"AMT", F_PCT, 0, 127, 0, 0},
        {"B", F_ENUM, 0, WV_NT - 1u, 0, N_WAVEF},
        {"MIX", F_PCT, 0, 127, 0, 0},
        {"DETUNE", F_PCT, 0, 127, 0, 0},
        {"SUB", F_PCT, 0, 127, 0, 0},
    },
    .presets = WAVE_PRESETS,
    .npresets = NELEM(WAVE_PRESETS),
    .note_on = wave_note_on,
    .render = wave_render,
    .block = wave_block,                             /* (the tables into the line; MIX's ramp) */
    .half = 1,                                       /* (voice.c voice_half's generic path: the increments doubled) */
    .knob = {P_E0, P_E1, P_E2, P_E3},
};
/* a DRUM-X cycle (drumx_voice.c): 64 int8. 0..3 a native shape that loops, 4..9 user slot U1..U6 at POS 64
 * (an empty slot, a sine). Called once a block, and only when a side is not the shared native. */
static void dx_cyc_fill(int8_t *d, uint32_t id)
{
    int8_t fr[128];
    uint32_t i, u = id - 4u;
    if (id >= 4u && u < WV_NU && wv_user_ok(u)) {
        wv_draw(fr, u, 64 << 8);
        for (i = 0; i < 64u; i++) d[i] = fr[i * 2u];
        return;
    }
    if (id >= 4u) id = 0;
    for (i = 0; i < 64u; i++) {
        uint32_t ph = i << 26;
        int32_t s = sine_i(ph);
        if (id == 1u) s = sine_i(ph + (uint32_t)(s * 48) * 512u);
        else if (id == 2u) s = sine_i(ph + (uint32_t)(sine_i(ph + (ph >> 1)) * 40) * 512u);
        else if (id == 3u) s = sine_i(ph + (uint32_t)(sine_i(ph * 3u) * 36) * 512u);
        d[i] = (int8_t)(s >> 8);
    }
}
