/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The recordings kept: the flash bank, and the REC pages' DO (smp.c, smp_rec.c, ear.c).
 *
 * THE BANK: 0xA8000..0xD7FFF, 192 KB (storage.c FL_SAMPLES: after the songs 5..8's objects; once JIANT FM's songs, the
 * second code segment and the user wavetables, all gone in EAR). 0xA8000 its directory (each slot's place, length,
 * rate, format, root and name; the data's CRC, its own), 0xA9000..0xD7FFF the data, 188 KB: ~8.7 s of 8-bit at 22 kHz,
 * ~14 s of ADPCM (5 bits a frame). The slots it holds play from it IN PLACE, through
 * the plain XIP window (hal/fm1_flash.h fl_plain_window_init: 0x93000 up, as Sloop's samples and the old SAMPLE's): no
 * RAM spent on them, the arena free again for recording.
 *
 * SAVE (stopped only: the audio is silent while a sector erases) writes the bank anew: the directory erased first (a
 * power cut meanwhile: an empty bank, never a wrong one), then the slots it keeps (the bank's own, end to end, moved
 * down over the ones RESET left, in their order; then the arena's recordings, as many as fit), a sector at a time
 * through a 4 KB bounce (proj_scratch: main-loop work, never the audio's), then the directory. The arena's recordings
 * saved move to the bank (their slots play from the flash), the arena empties.
 *
 * DO (EDIT 4 > DO, any of EAR's engines): REC arms the recorder into the engine's slot (SAMPLER and GRAIN: SLOT, GRAIN
 * on LIVE the slot 16; DRUM-S and EXT: TARGET) from SRC, BARS long, at RATE; SAVE the bank; RESET the slot its factory
 * sample (a saved one: until power-on, unless SAVE follows); CHOP the slot's hits into the other kit (smp_chop.c). The
 * knob picks, OCT+ does it (turning to CHOP passes REC, SAVE and RESET: none of them done); the knob keeps it (OCT+
 * again: another take). */
#define SB_DIR FL_SAMPLES
#define SB_DATA (FL_SAMPLES + 0x1000u)
#define SB_END (FL_SAMPLES + FL_SAMPLES_SIZE)
#define SB_SIZE (SB_END - SB_DATA)
#define SB_MAGIC 0x33524145u                            /* "EAR3" (EAR2: the bank at 0xA0000) */
typedef struct {
    uint32_t off;                                       /* in the data, bytes */
    uint16_t fr;
    uint8_t sh, root;
    char nm[6];
    uint8_t used, fmt;
} sb_ent_t;
typedef struct {
    uint32_t magic, len, crc, dcrc;                     /* the data's length and CRC; the directory's CRC (dcrc 0 in it) */
    sb_ent_t e[SMP_N];
} sb_dir_t;
_Static_assert(sizeof(sb_ent_t) == 16u && sizeof(sb_dir_t) == 16u + 16u * SMP_N, "the bank's directory");
static sb_dir_t sb_dir;

#ifndef SB_FAILED
#define SB_FAILED "SAVE FAILED"
#endif
#if FELUCCA_FLASH && !(BOARD_SMK37 && !FELUCCA_SMK_FLASH)   /* (SMK-37 RAM-only: no bank, docs/SMK37-EAR.md) */
_Static_assert(FL_STORE_OK(SB_DIR, SB_END - SB_DIR), "the sample bank: inside the store's flash, outside the code");
_Static_assert(SB_DIR >= 0x93000u, "the sample bank: in the plain XIP window");
_Static_assert(sizeof proj_scratch >= 4096u, "the bank's bounce: a sector");
static uint32_t sb_crc(void)
{
    sb_dir.dcrc = 0;
    return st_crc32(&sb_dir, sizeof sb_dir);
}
/* the recordings -> the bank (main loop, stopped). 0 done */
static int smp_bank_save(void)
{
    const uint8_t *src[SMP_N];
    uint32_t k, len = 0, a, rc = 0, pass;
    uint8_t *bb = (uint8_t *)(void *)&proj_scratch;
    memset(&sb_dir, 0, sizeof sb_dir);
    for (pass = 0; pass < 2u; pass++) {                 /* the bank's own first (in their order: they only move down),
                                                         * then the arena's */
        for (;;) {
            uint32_t best = SMP_N;
            for (k = 0; k < SMP_N; k++) {
                const smp_t *s = &smp[k];
                if (!s->user || sb_dir.e[k].used || (pass ? !smp_in_arena(s) : smp_in_arena(s)))
                    continue;
                if (best == SMP_N || s->d < smp[best].d)
                    best = k;
            }
            if (best == SMP_N)
                break;
            k = best;
            sb_dir.e[k].used = 2;                       /* (2: looked at; 1: kept) */
            if (len + smp_bytes(&smp[k]) > SB_SIZE)
                continue;                               /* (doesn't fit: stays in the arena, unsaved) */
            src[k] = smp[k].d;
            sb_dir.e[k].off = len;
            sb_dir.e[k].fr = smp[k].fr;
            sb_dir.e[k].sh = smp[k].sh;
            sb_dir.e[k].fmt = smp[k].fmt;
            sb_dir.e[k].root = smp[k].root;
            memcpy(sb_dir.e[k].nm, smp[k].nm, sizeof sb_dir.e[k].nm);
            sb_dir.e[k].nm[5] = (char)smp[k].tn;     /* (beta109: the fine tune, in the name's NUL: 0 in older banks) */
            sb_dir.e[k].used = 1;
            len += smp_bytes(&smp[k]);
        }
    }
    smp_busy = 1;                                       /* (the user slots silent while their bytes move) */
    if (st_erase(SB_DIR))
        rc = 1;
    for (a = 0; a < len && !rc; a += 4096u) {           /* the data, a sector at a time */
        uint32_t n = len - a < 4096u ? len - a : 4096u;
        for (k = 0; k < SMP_N; k++) {                   /* the sector's bytes from where they are now */
            uint32_t o = sb_dir.e[k].off, b = sb_dir.e[k].used == 1u ? smp_fbytes(sb_dir.e[k].fr, sb_dir.e[k].fmt) : 0u;
            uint32_t lo = o > a ? o : a, hi = o + b < a + n ? o + b : a + n, j;
            for (j = lo; j < hi; j++)                   /* (a moved slot reads at or above where it goes: unwritten) */
                bb[j - a] = src[k][j - o];
        }
        rc = (uint32_t)st_erase(SB_DATA + a);
        if (!rc)
            rc = (uint32_t)st_prog(SB_DATA + a, bb, n);
    }
    sb_dir.magic = SB_MAGIC;
    sb_dir.len = len;
    sb_dir.crc = st_crc32(fm1_xip_ptr(SB_DATA), len);
    for (k = 0; k < SMP_N; k++)
        if (sb_dir.e[k].used != 1u)
            memset(&sb_dir.e[k], 0, sizeof sb_dir.e[k]);
    if (!rc) {
        sb_dir.dcrc = sb_crc();
        rc = st_prog(SB_DIR, &sb_dir, sizeof sb_dir) ? 1u : 0u;
    }
    fm1_irq_off();
    if (!rc) {
        uint32_t top = 0;
        for (k = 0; k < SMP_N; k++) {                   /* the saved ones play from the bank */
            if (!sb_dir.e[k].used)
                continue;
            smp[k].d = fm1_xip_ptr(SB_DATA + sb_dir.e[k].off);
            smp[k].saved = 1;
        }
        for (k = 0; k < SMP_N; k++)                     /* the arena: what didn't fit, moved down */
            if (smp_in_arena(&smp[k])) {
                uint32_t b = smp_bytes(&smp[k]), j, o = (uint32_t)(smp[k].d - smp_arena);
                for (j = 0; j < b; j += 4u)             /* (down, or in place: a forward copy of words) */
                    *(uint32_t *)(void *)(smp_arena + top + j) = *(const uint32_t *)(const void *)(smp_arena + o + j);
                smp[k].d = smp_arena + top;
                top += b;
            }
        smp_top = top;
    } else {
        for (k = 0; k < SMP_N; k++)                     /* (the bank's own are gone: the factory's back) */
            if (smp[k].user && !smp_in_arena(&smp[k]))
                smp_factory(k);
    }
    smp_busy = 0;
    fm1_irq_on();
    return (int)rc;
}
/* power-on: the bank's slots, played from it */
static void smp_bank_load(void)
{
    uint32_t k, c;
    if (!flash_ok)
        return;
#if !FELUCCA_BT
    fl_plain_window_init();                             /* (with Bluetooth: bt_hw_seg did, before) */
#endif
    if (st_read(SB_DIR, &sb_dir, sizeof sb_dir) || sb_dir.magic != SB_MAGIC || sb_dir.len > SB_SIZE)
        return;
    c = sb_dir.dcrc;
    if (sb_crc() != c || st_crc32(fm1_xip_ptr(SB_DATA), sb_dir.len) != sb_dir.crc)
        return;
    for (k = 0; k < SMP_N; k++) {
        const sb_ent_t *e = &sb_dir.e[k];
        smp_t *s = &smp[k];
        if (!e->used || !e->fr || e->fr > SMP_MAXFR || e->fr % SMP_BLK || e->fmt > SMP_ULAW || e->off % 4u ||
            e->off + smp_fbytes(e->fr, e->fmt) > sb_dir.len)
            continue;
        s->d = fm1_xip_ptr(SB_DATA + e->off);
        s->fr = e->fr;
        s->sh = (uint8_t)(e->sh % 3u);
        s->fmt = e->fmt;
        s->root = e->root;
        s->user = 1;
        s->saved = 1;
        memcpy(s->nm, e->nm, sizeof s->nm);
        s->tn = (int8_t)s->nm[5];
        s->nm[sizeof s->nm - 1u] = 0;
    }
}
#else
static int smp_bank_save(void) { return -1; }
static void smp_bank_load(void) {}
#endif

/* the slot an engine's REC records into */

#include "smp_chop.c"                                   /* (CHOP: a loop into a kit) */

/* (beta79) SAVE > SAMPLES and TRIM, the one recorder of the sixteen slots (the engines' REC pages gone): rs_v SRC BARS
 * SLOT RATE, tm_v START END - DO. smp_go: OCT+ / OCT- there (and RADIO's quick capture, any slot: smp_go_k) */
static void smp_go_rec(uint32_t k, uint32_t src)
{
    if (srec.st != RQ_OFF) { ui_message("REC IS ON: WAIT"); return; }
    smp_rec_arm(k, src, (uint32_t)clamp(rs_v[1], 0, 5), (uint32_t)clamp(rs_v[3], 0, 5), song.sel % NTRK);
    ui_message(srec.st == RQ_OFF ? "NO ROOM: SAVE OR RESET" : srec_cut ? "CUT SHORT: TRY 4B OR 11K" :
               song.playing ? "REC AT NEXT BAR" : "RECORDING");
}
static void smp_go_chop(uint32_t k)
{
    static char m[24];
    uint32_t d0;
    int32_t n;
    if (srec.st != RQ_OFF) { ui_message("REC IS ON: WAIT"); return; }
    n = smp_chop(k, &d0);
    if (n > 0) {
        if (TSEL->eng_req == ENGI_DRUM) TSEL->p[P_E0] = d0 ? 1 : 0;   /* (DRUM-S: the kit the cuts went to) */
        str_cpy(m, "CHOP: ", sizeof m);
        fmt_cat(m, n);
        str_cat(m, chop_even ? (d0 ? " EVEN > 9-16" : " EVEN > 1-8") : d0 ? " HITS > 9-16" : " HITS > 1-8", sizeof m);
        ui_message(m);
    } else
        ui_message(n < 0 ? "NO ROOM: SAVE OR RESET" : "NO HITS FOUND");
}
static void smp_go_poll(void)
{
    uint32_t k = (uint32_t)clamp(rs_v[2], 0, 15), a, b, g = smp_go;
    const smp_t *s;
    if (!g)
        return;
    smp_go = 0;
    if (g >= SG_KREC) {                                 /* (RADIO: its own slot) */
        if (g == SG_KREC) {
            if (smp_go_bars != 0xFFu) {                 /* (beta102) RADIO's LOOP: its bars, its RATE, from its first bar */
                int16_t b1 = rs_v[1], r3 = rs_v[3];
                rs_v[1] = (int16_t)smp_go_bars; rs_v[3] = (int16_t)smp_go_rate;
                smp_go_rec(smp_go_k % SMP_N, RS_THIS);
                rs_v[1] = b1; rs_v[3] = r3;
            } else {
                srec_sync = 1u;
                smp_go_rec(smp_go_k % SMP_N, RS_THIS);
            }
        } else smp_go_chop(smp_go_k % SMP_N);
        return;
    }
    if (g == SG_STOP) {
        if (srec.st != RQ_OFF) { srec.st = RQ_OFF; ui_message("REC CALLED OFF"); }
        return;
    }
    if (g == SG_REC) { smp_go_rec(k, (uint32_t)clamp(rs_v[0], 0, 9)); return; }
    s = &smp[k];                                        /* SG_DO: TRIM's DO */
    switch (tm_v[3]) {
    case 1:
        if (srec.st != RQ_OFF) { ui_message("REC IS ON: WAIT"); break; }
        a = (uint32_t)clamp(tm_v[0] < tm_v[1] ? tm_v[0] : tm_v[1], 0, 100);
        b = (uint32_t)clamp(tm_v[0] < tm_v[1] ? tm_v[1] : tm_v[0], 0, 100);
        switch (smp_trim(k, s->fr * a / 100u, s->fr * b / 100u)) {
        case 0: tm_v[0] = 0; tm_v[1] = 100; ui_message("CUT: SAVE TO KEEP"); break;
        case 1: ui_message("MOVE START OR END"); break;
        default: ui_message("NOTHING TO CUT"); break;
        }
        break;
    case 2: smp_go_chop(k); break;
    case 3:
        if (smp_rec_busy(k)) srec.st = RQ_OFF;
        smp_free(k);
        ui_message("SLOT RESET");
        break;
    case 4:
        if (song.playing || srec.st != RQ_OFF)
            ui_message("STOP TO SAVE");
        else
            ui_message(smp_bank_save() ? SB_FAILED : "SAMPLES SAVED");
        break;
    default:
        ui_message("DO: CUT CHOP RESET SAVE");
        break;
    }
}
/* the main loop: a recording done, the pages' DO, the extras in their ranges */
static void smp_poll(void)
{
    uint32_t i, k;
    {
        uint32_t sl = srec.slot % SMP_N;
        if (smp_rec_take()) {                           /* (beta80: where it went) */
            static char m[20];
            str_cpy(m, "REC DONE > SLOT ", sizeof m);
            fmt_cat(m, (int32_t)sl + 1);
            ui_message(m);
        }
    }
    for (i = 0; i < NTRK; i++) {                       /* (beta80) SAMPLER BEAT: its slot's hits, once a slot */
        const track_t *t = &trk[i];
        const smp_t *s;
        uint16_t at[BT_N];
        uint32_t n, md = (uint32_t)clamp(t->p[P_E3], 0, SM_N - 1), mx;
        if (eng_idx(t->eng_req) != ENGI_SAMPLE || (md != SM_BEAT && md != SM_CHOP))
            continue;
        mx = md == SM_BEAT ? BT_N : (uint32_t)clamp(t->p[P_LN2], 2, 16);   /* (CHOP: SLICES' strongest) */
        s = smp_get((uint32_t)clamp(t->p[P_E0], 0, 15));
        if (!s || !s->fr || (bt_c[i].d == s->d && bt_c[i].fr == s->fr && bt_c[i].mx == mx))
            continue;
        n = smp_chop_find(s, at, mx);
        bt_c[i].n = 0;
        memcpy(bt_c[i].at, at, sizeof at);
        bt_c[i].d = s->d;
        bt_c[i].fr = s->fr;
        bt_c[i].mx = (uint8_t)mx;
        bt_c[i].n = (uint8_t)n;
    }
    rd_open = (srec.st == RQ_WAIT || srec.st == RQ_REC) && srec.src >= RS_T1 && srec.src < RS_THIS ?
              (uint8_t)(1u << (srec.src - RS_T1)) : 0u;   /* (RADIO: the air open while its part is taken) */
    spec_poll();                                        /* (the shaping's picture: a moment of its slot) */
    smp_go_poll();
    smp_bank_pick((uint32_t)song.g[G_EBANK]);           /* (SAVE > TOOLS > BANK, or a song's own) */
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        if (!e->xd)
            continue;
        for (k = 0; k < ear_nx(e); k++)                 /* (a value another engine left: in range, the pages' names) */
            if (t->p[EAR_X[k]] < e->xd[k].min || t->p[EAR_X[k]] > e->xd[k].max)
                t->p[EAR_X[k]] = e->xd[k].def;
    }
}
