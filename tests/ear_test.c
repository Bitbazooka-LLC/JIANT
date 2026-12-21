/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The sample engines on the host: the same sources as the firmware (smp.c, ear.c, eng_*.c, voice.c, fx.c).
 *   cc -O2 -w -Ibuild/gen -Ifirmware/src -o build/host/ear_test tests/ear_test.c -lm && build/host/ear_test [DIR]
 * Checks the codec (a block decoded anywhere, the encoder's frames back within its step), the recorder (bars of the
 * tempo into the arena, a slot playing it, RESET), and renders every preset of DRUM-S, SAMPLER, GRAIN and EXT through
 * the real mix: each sounds, stays in range, and its voices end. With DIR, the renders as WAV files there. */
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define __attribute__(x)
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
static uint32_t host_tick_dflt;
#define fm1_ticks() (host_tick_dflt)
#include "felucca_tables.h"
#include "../firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp
static struct { volatile uint32_t notes, buttons; } fm1_in;
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
#include "../firmware/src/core.h"
#include "../firmware/src/engines.c"
#include "../firmware/src/params.c"
#include "../firmware/src/mod.c"
#include "../firmware/src/voice.c"
#include "../firmware/src/slicer.c"
#include "../firmware/src/fx.c"
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#include "../firmware/src/usb.c"
#include "../firmware/src/midi_uart.c"
#include "../firmware/src/song_chain.c"
#include "../firmware/src/seq.c"
#include "../firmware/src/eng_radio.c"
#include "../firmware/src/smp_rec.c"
/* the flash bank (smp_bank.c) on a simulated NOR: erase to 0xFF, program ANDs, XIP reads it as it is */
static uint8_t nor[0x100000];
static uint8_t flash_ok = 1;
static struct { uint8_t b[4096]; } proj_scratch;
static uint32_t nor_erases;
#define FL_STORE_OK(off, n) ((off) >= 0x97000u && (off) + (n) <= 0xE0000u)
#define FL_SAMPLES 0xA8000u              /* (storage.c's) */
#define FL_SAMPLES_SIZE (48u * 4096u)
#define fm1_xip_ptr(off) ((const uint8_t *)nor + (off))
static void fl_plain_window_init(void) {}
static int st_erase(uint32_t off)
{
    if (off % 4096u || !FL_STORE_OK(off, 4096u)) return -8;
    memset(nor + off, 0xFF, 4096u);
    nor_erases++;
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *p = src;
    uint32_t i;
    if (!FL_STORE_OK(off, n)) return -8;
    for (i = 0; i < n; i++) nor[off + i] &= p[i];
    return 0;
}
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static uint32_t st_crc32(const void *p, uint32_t n)
{
    const uint8_t *b = p;
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--) {
        c ^= *b++;
        for (k = 0; k < 8u; k++) c = c >> 1 ^ (0xEDB88320u & -(c & 1u));
    }
    return ~c;
}
static void ui_message(const char *m) { (void)m; }
#define FELUCCA_FLASH 1
#include "../firmware/src/smp_bank.c"
#undef FELUCCA_FLASH

static int bad;
static void check(const char *what, int ok)
{
    printf("ear: %-78s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static void tracks_init(void)
{
    uint32_t i, k;
    memset(trk, 0, sizeof trk);
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (k = 0; k < NTRK; k++) {
        for (i = 0; i < P_E0; i++)
            trk[k].p[i] = TP[i].def;
        for (i = 0; i < NSTEP; i++)
            trk[k].step[i].time = ST_REST;
    }
    song.master_q12 = 4096;
    trk_live = NTRK;
}
/* preset pi of engine e on t, as ui.c apply_preset_to sets it (the extras' defaults, then the preset's MODS) */
static void preset(track_t *t, uint32_t e, uint32_t pi)
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};
    const engine_t *en = ENGINES[e];
    const preset_t *p = &en->presets[pi % en->npresets];
    uint32_t i;
    t->eng_req = t->engine = (uint8_t)e;
    t->preset = (uint8_t)pi;
    for (i = 0; i < P_E0; i++)
        t->p[i] = TP[i].def;
    if (en->xd)
        for (i = 0; i < ear_nx(en); i++)
            t->p[EAR_X[i]] = en->xd[i].def;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = p->e[i];
    t->p[P_ATK] = p->env[0];
    t->p[P_DEC] = p->env[1];
    t->p[P_SUS] = p->env[2];
    t->p[P_REL] = p->env[3];
    t->p[P_VOICE] = PR_MONO(p) ? V_LEGATO : V_POLY;
    if (e == ENGI_DRUM)
        t->p[P_DKEYMODE] = 1;
    for (i = 0; i < 4u; i++)
        t->p[P_DIST + i] = (int16_t)(p->fx[i] ? p->fx[i] - 1 : FX_DEF[i]);
    preset_mods(t, p);
}

static FILE *wav_open(const char *dir, const char *name)
{
    char path[512];
    FILE *f;
    uint32_t z = 0;
    if (!dir)
        return 0;
    snprintf(path, sizeof path, "%s/%s.wav", dir, name);
    for (char *c = path + strlen(dir) + 1; *c; c++)
        if (*c == ' ' || *c == '/') *c = '_';
    if (!(f = fopen(path, "wb")))
        return 0;
    for (int i = 0; i < 11; i++)
        fwrite(&z, 4, 1, f);
    return f;
}
static void wav_close(FILE *f, uint32_t frames)
{
    uint32_t v;
    uint16_t a = 1, ch = 2, ba = 4, bits = 16;
    uint32_t sr = FS, br = FS * 4;
    if (!f)
        return;
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f); v = 36 + frames * 4; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    fwrite(&a, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f);
    fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); v = frames * 4; fwrite(&v, 4, 1, f);
    fclose(f);
}

/* a test signal into the USB input (EXT, the recorder's IN): a 220 Hz saw, a little louder on the left */
static uint32_t in_ph, in_sine;
static void input_block(int on)
{
    uint32_t i;
    uin_on = (uint8_t)on;
    for (i = 0; i < CTL; i++) {
        int32_t s = in_sine ? SINE[in_ph >> 22] / 2 : (int32_t)(in_ph >> 17) - 16384;
        in_ph += (uint32_t)(220.0 / FS * 4294967296.0);
        uin_l[i] = on ? s * 3 / 4 : 0;
        uin_r[i] = on ? s / 2 : 0;
    }
}

typedef struct { double rms, peak, side; uint32_t clips, voices_end; } stats_t;
/* blocks of the mix with notes on t: on at block 0, off at off_blk; the stats of the whole */
static stats_t render(track_t *t, const uint8_t *notes, uint32_t nn, uint32_t blocks, uint32_t off_blk, int input,
                      FILE *w)
{
    static int32_t o[2 * CTL];
    stats_t st = {0};
    double s2 = 0, d2 = 0;
    uint32_t b, i, k;
    for (b = 0; b < blocks; b++) {
        if (b == 0)
            for (k = 0; k < nn; k++)
                trk_note_on(t, notes[k], 110);
        if (b == off_blk)
            for (k = 0; k < nn; k++)
                trk_note_off(t, notes[k]);
        input_block(input);
        mix_block(o, CTL);
        smp_tap(o, CTL);
        for (i = 0; i < CTL; i++) {
            double l = o[2 * i] / 32768.0, r = o[2 * i + 1] / 32768.0;
            s2 += l * l + r * r;
            d2 += (l - r) * (l - r);
            if (fabs(l) > st.peak) st.peak = fabs(l);
            if (fabs(r) > st.peak) st.peak = fabs(r);
            st.clips += fabs(l) >= 0.999 || fabs(r) >= 0.999;
            if (w) {
                int16_t s[2] = {(int16_t)(l > 1 ? 32767 : l < -1 ? -32767 : l * 32767),
                                (int16_t)(r > 1 ? 32767 : r < -1 ? -32767 : r * 32767)};
                fwrite(s, 2, 2, w);
            }
        }
    }
    st.rms = sqrt(s2 / (2.0 * blocks * CTL));
    st.side = sqrt(d2 / (blocks * CTL));
    for (k = 0; k < NVOICE; k++)
        st.voices_end += !t->v[k].active;
    return st;
}

static void silence(void)
{
    static int32_t o[2 * CTL];
    uint32_t b, p, k;
    for (p = 0; p < NPART; p++)
        for (k = 0; k < NVOICE; k++)
            trk[p].v[k].active = 0;
    for (b = 0; b < 200u; b++) {
        input_block(0);
        mix_block(o, CTL);
    }
}

static void test_codec(void)
{
    static uint8_t buf[64 * SMP_BB];
    senc_t e = {buf, 0, 0, 0, 0, 0};
    smp_t s = {.d = buf, .fr = 64 * SMP_BLK, .sh = 0, .root = 60, .fmt = SMP_ADPCM, .nm = "T"};
    srd_t r = {0};
    int32_t x[64 * SMP_BLK], worst = 0, worst_rand = 0;
    uint32_t i;
    for (i = 0; i < 64u * SMP_BLK; i++) {
        x[i] = (int32_t)(12000.0 * sin(i * 0.05) + 4000.0 * sin(i * 0.31));
        senc_put(&e, x[i]);
    }
    for (i = 0; i < 64u * SMP_BLK; i++) {             /* forwards (past the first block: its step index from 0, the
                                                        * steep start overloads a few frames until it has grown) */
        int32_t d = srd_at(&r, &s, i) - x[i];
        if (i >= SMP_BLK && abs(d) > worst) worst = abs(d);
    }
    for (i = 0; i < 4000u; i++) {                      /* anywhere: the same frames */
        uint32_t k = SMP_BLK + (i * 7919u) % (63u * SMP_BLK);
        srd_t a = {0}, b = {0};
        int32_t va = srd_at(&a, &s, k), vb;
        uint32_t j;
        for (j = k & ~31u; j <= k; j++)
            vb = srd_at(&b, &s, j);
        if (va != vb) worst_rand = 99999;
        if (abs(va - x[k]) > worst_rand) worst_rand = abs(va - x[k]);
    }
    printf("ear: codec worst %d, random %d\n", worst, worst_rand);
    check("codec: a 2-sine signal back within 1.5 % of full scale, frame by frame", worst < 500);
    check("codec: any frame read at once decodes as read in order (random access)", worst_rand < 500);
    {   /* the interpolation: halfway between two frames */
        srd_t q = {0};
        int32_t a = srd_at(&q, &s, 100), b = srd_at(&q, &s, 101), m = srd_lerp(&q, &s, (100u << 16) | 0x8000u, 0);
        check("codec: srd_lerp halfway is the two frames' mean", abs(m - (a + b) / 2) <= 1);
    }
    {   /* mu-law: a byte a frame, ~1/32 of the level at most off, read anywhere at once */
        static uint8_t ub[64 * SMP_BLK];
        senc_t eu = {ub, 0, 0, 0, 0, 1};
        smp_t su = {.d = ub, .fr = 64 * SMP_BLK, .root = 60, .fmt = SMP_ULAW, .nm = "U"};
        srd_t ru = {0};
        int32_t wu = 0, rel = 0;
        for (i = 0; i < 64u * SMP_BLK; i++)
            senc_put(&eu, x[i]);
        for (i = 0; i < 64u * SMP_BLK; i++) {
            int32_t d = abs(srd_at(&ru, &su, (i * 7919u) % (64u * SMP_BLK)) - x[(i * 7919u) % (64u * SMP_BLK)]);
            int32_t lv = abs(x[(i * 7919u) % (64u * SMP_BLK)]);
            if (d > wu) wu = d;
            if (d > 16 && d * 24 > lv) rel = 1;
        }
        printf("ear: mu-law worst %d\n", wu);
        check("codec: mu-law: a byte a frame, back within 1/24 of the level, anywhere", eu.n == 64u * SMP_BLK && !rel && wu < 600);
        check("codec: mu-law's EAR_ULAW is ulaw_enc's inverse", EAR_ULAW[ulaw_enc(1000)] > 960 && EAR_ULAW[ulaw_enc(1000)] < 1040 &&
              EAR_ULAW[ulaw_enc(-30000)] < -29000 && abs(EAR_ULAW[ulaw_enc(0)]) <= 4);
    }
    {   /* the factory slots: in range, whole blocks, their heads sane; the kit 8-bit */
        uint32_t k, ok = 1;
        smp_init();
        for (k = 0; k < SMP_N; k++)
            ok &= smp[k].fr > 0 && smp[k].fr % SMP_BLK == 0 && smp[k].fr <= SMP_MAXFR && smp[k].sh < 3 &&
                  (smp[k].fmt == SMP_ULAW || smp[k].d[2] <= 88);
        check("slots: sixteen factory samples, whole blocks, < 65536 frames", ok);
        for (ok = 1, k = 0; k < EAR_NFACT; k++)      /* (TOM, PERC: ADPCM, for the room; the noise too, beta17) */
            if (k % SMP_N == 1u || k % SMP_N == 6u)   /* ((beta33) KICK either: ADPCM where cleaner, banks.txt) */
                ok &= EAR_FACT[k].fmt == SMP_ULAW;
            else if (k % SMP_N && k % SMP_N < 5u)
                ok &= EAR_FACT[k].fmt == SMP_ADPCM;
        check("slots: SNARE, RIM 8-bit mu-law (KICK either); the noise (CLAP, CHAT, OHAT) ADPCM", ok);
        check("slots: the arena empty at power-on, LIVE the 17th", smp_top == 0 && smp[SMP_LIVE].fr == SMP_LIVE_BLK * 32u);
    }
}

static void test_engine(const char *dir, uint32_t e, const uint8_t *notes, uint32_t nn, uint32_t hold, int input)
{
    const engine_t *en = ENGINES[e];
    uint32_t pi;
    for (pi = 0; pi < en->npresets; pi++) {
        char nm[64], what[128];
        FILE *w;
        stats_t st;
        tracks_init();
        smp_init();
        preset(&trk[0], e, pi);
        if (e == ENGI_GRAIN && trk[0].p[P_E0] == 17)   /* (SLOT MST: the mix, the input through an EXT THRU) */
            preset(&trk[1], ENGI_INPUT, 0);
        snprintf(nm, sizeof nm, "%s_%s", en->name, en->presets[pi].name);
        w = wav_open(dir, nm);
        {   /* (SLOWPAD: 4 times its PAD, an octave down at C3: 11 s, 14 s to hear it end) */
            const uint32_t sec = strcmp(en->presets[pi].name, "SLOWPAD") ? 4u : 14u;
            st = render(&trk[0], notes, nn, sec * FS / CTL, hold, input, w);
            wav_close(w, sec * FS / CTL * CTL);
        }
        snprintf(what, sizeof what, "%s %-9s sounds (rms %.3f, peak %.2f, side %.3f)", en->name, en->presets[pi].name,
                 st.rms, st.peak, st.side);
        check(what, st.rms > 0.004);
        snprintf(what, sizeof what, "%s %-9s in range (%u clipped samples) and its voices end", en->name,
                 en->presets[pi].name, st.clips);
        check(what, st.clips < 200u && st.voices_end == NVOICE);
        silence();
    }
}

static void test_rec(void)
{
    static int32_t o[2 * CTL];
    uint32_t b, fr0, top0;
    stats_t st;
    tracks_init();
    smp_init();
    song.g[G_BPM] = 120;
    preset(&trk[0], ENGI_INPUT, 0);                    /* EXT THRU: the input on the main out */
    trk[0].p[EAR_X[EX_SRC]] = RS_IN;
    trk[0].p[EAR_X[EX_BARS]] = 2;                      /* 1 BAR */
    trk[0].p[EAR_X[EX_RATE]] = 1;                      /* 22K */
    trk[0].p[EAR_X[3]] = 4;                            /* TARGET: slot 5 */
    fr0 = smp[4].fr;
    top0 = smp_top;
    smp_rec_arm(4, RS_IN, 2, 1, 0);
    check("rec: armed, stopped: recording at once", srec.st == RQ_WAIT);
    for (b = 0; b < 3u * FS / CTL && srec.st != RQ_DONE; b++) {
        input_block(1);
        mix_block(o, CTL);
        smp_tap(o, CTL);
    }
    check("rec: 1 bar at 120 BPM, 22 kHz: done in 2 s", srec.st == RQ_DONE);
    check("rec: the slot takes it", smp_rec_take() == 1u && smp[4].user && smp[4].sh == 1u);
    check("rec: one bar at 22K 8B is 44 KB: whole in the arena (50 KB), whole blocks",
          smp[4].fr == ((22050u * 2u + SMP_BLK - 1u) & ~(SMP_BLK - 1u)) && !srec_cut && SMP_ARENA == 50940u);
    check("rec: 22K 8B: mu-law, the arena holds it a byte a frame", smp[4].fmt == SMP_ULAW && smp_top == top0 + smp[4].fr);
    {   /* the recording plays: the saw back from the SAMPLER */
        uint8_t n = 60;
        preset(&trk[1], ENGI_SAMPLE, 0);
        trk[1].p[P_E0] = 4;
        trk[0].p[P_E0] = 0;                            /* (THRU off) */
        st = render(&trk[1], &n, 1, FS / CTL, 20, 0, 0);
        check("rec: SAMPLER plays the recorded slot", st.rms > 0.01);
    }
    smp_free(4);
    check("rec: RESET: the factory sample back, the arena empty", !smp[4].user && smp[4].fr == fr0 && smp_top == top0);
    {   /* two recordings, the first freed: the second moved down and still plays the same */
        uint32_t k;
        int32_t a0;
        srd_t r = {0};
        for (k = 0; k < 2u; k++) {
            smp_rec_arm(6u + k, RS_IN, 0, 2, 0);
            for (b = 0; b < FS / CTL && srec.st != RQ_DONE; b++) {
                input_block(1);
                mix_block(o, CTL);
                smp_tap(o, CTL);
            }
            smp_rec_take();
        }
        a0 = srd_at(&r, &smp[7], 300);
        smp_free(6);
        memset(&r, 0, sizeof r);
        check("rec: a recording freed, the next one moved down over it, intact",
              smp[7].user && smp[7].d == smp_arena && srd_at(&r, &smp[7], 300) == a0);
        smp_free(7);
    }
}

static void rec_one(uint32_t k, uint32_t rate)          /* a beat from the input into slot k */
{
    static int32_t o[2 * CTL];
    uint32_t b;
    smp_rec_arm(k, RS_IN, 0, rate, 0);
    for (b = 0; b < FS / CTL && srec.st != RQ_DONE; b++) {
        input_block(1);
        mix_block(o, CTL);
        smp_tap(o, CTL);
    }
    smp_rec_take();
}
static uint32_t slot_sum(uint32_t k)                    /* its frames, decoded, summed (a fingerprint) */
{
    srd_t r = {0};
    uint32_t i, h = 0;
    for (i = 0; i < smp[k].fr; i++)
        h = h * 31u + (uint32_t)srd_at(&r, &smp[k], i);
    return h;
}
static void test_bank(void)
{
    uint32_t h6, h9, h4;
    tracks_init();
    smp_init();
    song.g[G_BPM] = 120;
    preset(&trk[0], ENGI_INPUT, 0);
    memset(nor, 0xFF, sizeof nor);
    smp_bank_load();
    check("bank: an empty flash: nothing loaded", !smp[4].user);
    rec_one(4, 1);                                     /* 22K 8B */
    rec_one(6, 4);                                     /* 22K 4B */
    check("bank: 22K 4B: ADPCM, half the bytes of 8B", smp[6].fmt == SMP_ADPCM && smp[4].fmt == SMP_ULAW &&
          smp_bytes(&smp[6]) * 3u < smp_bytes(&smp[4]) * 2u && smp[4].fr == smp[6].fr);
    h4 = slot_sum(4);
    h6 = slot_sum(6);
    check("bank: SAVE", smp_bank_save() == 0);
    check("bank: the saved slots play from the flash, the arena empty", smp[4].saved && smp[6].saved &&
          smp[4].d == nor + SB_DATA && smp[6].d > smp[4].d && smp_top == 0 && !smp_in_arena(&smp[6]));
    check("bank: their frames as recorded", slot_sum(4) == h4 && slot_sum(6) == h6);
    rec_one(9, 0);                                     /* 44K 8B */
    h9 = slot_sum(9);
    smp_free(4);                                       /* RESET a saved one: the factory's at once */
    check("bank: RESET of a saved slot: its factory sample back", !smp[4].user && smp[4].fmt == SMP_ADPCM);
    check("bank: SAVE again: RESET's slot dropped, the rest moved down", smp_bank_save() == 0 &&
          smp[6].d == nor + SB_DATA && slot_sum(6) == h6 && slot_sum(9) == h9 && smp_top == 0);
    smp_init();                                        /* power-on */
    smp_bank_load();
    check("bank: power-on: the saved slots back, as saved", smp[6].user && smp[9].user && !smp[4].user &&
          slot_sum(6) == h6 && slot_sum(9) == h9 && smp[9].sh == 0u && smp[9].fmt == SMP_ULAW && smp[6].fmt == SMP_ADPCM);
    nor[SB_DATA + 100u] ^= 0x55u;                      /* a bit gone bad: the bank refused */
    smp_init();
    smp_bank_load();
    check("bank: a damaged bank: refused, the factory's", !smp[6].user && !smp[9].user);
    {   /* full: what doesn't fit stays in the arena */
        uint32_t k, ok = 1, h;
        memset(nor, 0xFF, sizeof nor);
        smp_init();
        for (k = 0; k < 9u; k++) {                     /* a beat each at 44K 8B: 22080 B; eight fill the 188 KB */
            rec_one(k, 0);
            if (!smp[k].user || smp_bank_save()) ok = 0;
        }
        for (k = 0; k < 8u && ok; k++)
            ok = smp[k].saved;
        h = slot_sum(8);
        check("bank: full: eight saved, the ninth kept in the arena, intact", ok && smp[8].user && !smp[8].saved &&
              smp_in_arena(&smp[8]) && smp[8].d == smp_arena && slot_sum(8) == h && sb_dir.len <= SB_SIZE &&
              SB_DIR == 0xA8000u && SB_SIZE == 188u * 1024u);
    }
}

/* (the light song, song_chain.c / song_play.c) a row plays part B as a window of the steps, its VAR and SLOT; an edit
 * of a plain part goes back into its page; the song's end gives the base back */
static void test_song(void)
{
    uint32_t i, bar;
    int16_t e0;
    tracks_init();
    smp_init();
    preset(&trk[0], ENGI_SAMPLE, 0);
    preset(&trk[1], ENGI_SAMPLE, 0);
    preset(&trk[2], ENGI_SAMPLE, 0);
    for (i = 0; i < NSTEP; i++) {                       /* track 1: 64 steps, note i; track 2: 16 steps; track 3: 64 */
        trk[0].step[i].time = trk[2].step[i].time = ST_NOTE;
        trk[0].step[i].n = trk[2].step[i].n = 1;
        trk[0].step[i].note[0] = trk[2].step[i].note[0] = (uint8_t)i;
        trk[0].step[i].vel = trk[2].step[i].vel = 100;
    }
    trk[0].p[P_SLEN] = trk[2].p[P_SLEN] = 64;
    trk[1].p[P_SLEN] = 16;
    e0 = trk[1].p[P_E0];
    song_cur = 0;
    memset(&song_idx, 0, sizeof song_idx);
    chain_defaults(&chain.config);
    chain.config.count = 2;
    chain.config.row[0] = (chain_row_t){1, 1};          /* B, a bar */
    chain.config.row[1] = (chain_row_t){PART_ALL, 1};   /* ALL, a bar */
    song_idx.tvar[0][0] = RV_REV << (4u * 2u);           /* row 1: track 3 REV */
    song_idx.tslot[0][0][1] = 4;                         /* .. track 2 SLOT 3 */
    song.g[G_BPM] = 120;
    chain.row0 = 0;
    chain.armed = 1;
    song.playing = 1;
    chain_start();
    check("song: row 1 part B: the window of steps 17..32, LEN 16", song_base.on && chain.running &&
          trk[0].p[P_SLEN] == 16 && trk[0].step[0].note[0] == 16 && trk[0].step[15].note[0] == 31);
    check("song: a 16-step track plays its whole pattern under B; its SLOT the row's", trk[1].p[P_SLEN] == 16 &&
          trk[1].p[P_E0] == 3 && song_base.ovr[1]);
    check("song: VAR REV on track 3's window", trk[2].p[P_SLEN] == 16 && trk[2].step[0].note[0] == 31 &&
          trk[2].step[15].note[0] == 16 && song_base.step[2][16].note[0] == 16);
    trk[0].step[0].note[0] = 99;                         /* an edit while B plays plain */
    trk[2].step[0].note[0] = 98;                         /* .. and on the varied one (let go) */
    bar = chain_bar();
    chain_tick(bar);
    check("song: row 2 ALL: the whole patterns, the plain edit in its page, the varied one let go",
          chain.row == 1u && trk[0].p[P_SLEN] == 64 && trk[0].step[16].note[0] == 99 && trk[0].step[0].note[0] == 0 &&
          trk[2].step[16].note[0] == 16 && trk[1].p[P_E0] == e0);
    chain_tick(bar);                                     /* the song's END (STOP) */
    check("song: its end stops the transport", !song.playing && !chain.running && chain.ended && chain.fin);
    song_base_end(1);
    check("song: the base back as the music", !song_base.on && trk[0].p[P_SLEN] == 64 && trk[0].step[16].note[0] == 99 &&
          trk[2].step[0].note[0] == 0 && trk[1].p[P_E0] == e0);
    /* a live part: B, then the part again: ALL */
    part_all(2);
    check("song: live C: every track its page (a short one its whole)", song_base.on && live.cur == 2 &&
          trk[0].step[0].note[0] == 32 && trk[1].p[P_SLEN] == 16);
    part_all(PART_ALL);
    check("song: ALL: the base back", !song_base.on && live.cur == -1 && trk[0].p[P_SLEN] == 64 &&
          trk[0].step[32].note[0] == 32);
    chain.ended = chain.fin = 0;
}


/* (the shaping's beta 1) DRUM-S's SHAPE: one hit, block by block: how long it sounds, its first 10 ms' peak, its zero
 * crossings over the body (the pitch), the time it took */
typedef struct { uint32_t len, zc; double peak0, body; double secs; } hit_t;
static uint32_t b2_bank;                                /* (test_ebank: below; here the bank TRANS and GRAIN OSC measure on) */
static hit_t shape_hit(uint32_t kit, int32_t sx, int32_t sh, int32_t tr)
{
    static int32_t o[2 * CTL];
    hit_t h = {0};
    uint32_t b, i, n = 0;
    int32_t prev = 0;
    clock_t c0;
    tracks_init();
    smp_init();
    if (b2_bank) { song.g[G_EBANK] = (int16_t)b2_bank; smp_fbank = 0xFF; smp_bank_pick(b2_bank); }
    preset(&trk[0], ENGI_DRUM, 0);
    trk[0].p[P_E0] = (int16_t)kit;
    trk[0].p[EAR_X[EX_STRETCH]] = (int16_t)sx;
    trk[0].p[EAR_X[EX_SHIFT]] = (int16_t)sh;
    trk[0].p[EAR_X[EX_TRANS]] = (int16_t)tr;
    for (i = 0; i < 4u; i++)                            /* (dry: the sends' tails are not the hit's) */
        trk[0].p[P_DIST + i] = 0;
    c0 = clock();
    for (b = 0; b < 8u * FS / CTL; b++) {
        double e = 0;
        if (b == 0)
            trk_note_on(&trk[0], 36, 110);
        if (b == 10)
            trk_note_off(&trk[0], 36);
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) {
            int32_t x = o[2 * i];
            e += (double)x * x;
            if (n < FS / 200u)
                h.peak0 += fabs(x / 32768.0) / (FS / 200u);   /* (the first 5 ms' mean level) */
            else if (n >= FS / 40u && n < FS / 10u)
                h.body += fabs(x / 32768.0) / (FS / 10u - FS / 40u);   /* (25 .. 100 ms: the body's) */
            if (n >= FS / 20u && n < FS / 5u && ((x >= 0) != (prev >= 0)))
                h.zc++;
            prev = x;
        }
        for (i = 0; i < NVOICE; i++)
            if (trk[0].v[i].active)
                h.len = b + 1u;

    }
    h.secs = (double)(clock() - c0) / CLOCKS_PER_SEC;
    silence();
    return h;
}

/* the voice's own cost: drums_render alone on one ADPCM-free hit, plain against shaped (host's time, a ratio) */
static double shape_cost(int32_t sx, int32_t sh)
{
    static int32_t o[CTL];
    vmod_t m = {0};
    clock_t c0;
    uint32_t r, b;
    tracks_init();
    smp_init();
    preset(&trk[0], ENGI_DRUM, 0);
    trk[0].p[EAR_X[EX_STRETCH]] = (int16_t)sx;
    trk[0].p[EAR_X[EX_SHIFT]] = (int16_t)sh;
    m.amp0 = m.amp1 = 32767;
    c0 = clock();
    for (r = 0; r < 400u; r++) {
        trk[0].v[0].note = 36;
        trk[0].v[0].vel = 110;
        drums_note_on(&trk[0], &trk[0].v[0]);
        for (b = 0; b < 300u; b++)
            drums_render(&trk[0], &trk[0].v[0], o, CTL, &m);
    }
    return (double)(clock() - c0);
}
static void test_shape(void)
{
    hit_t a = shape_hit(0, 0, 0, 0), s = shape_hit(0, 63, 0, 0), q = shape_hit(0, -64, 0, 0);
    hit_t t1, t2, ad;
    b2_bank = 1;                                        /* (TRANS on DURO's kick: OBJETO's, a long-bodied EDM kick, has
                                                         * as much body as attack to tell apart) */
    ad = shape_hit(0, 0, 0, 0); t1 = shape_hit(0, 0, 0, 63); t2 = shape_hit(0, 0, 0, -64);
    b2_bank = 0; song.g[G_EBANK] = 0; smp_init(); smp_fbank = 0xFF; smp_bank_pick(0);
    hit_t ta = shape_hit(1, 0, 0, 0), tu = shape_hit(1, 0, 12, 0), td = shape_hit(1, 0, -12, 0);
    char what[160];
    printf("shape: kick %u blocks, x4 %u, /4 %u; tonal %u blocks, zc %u, +12 %u blocks zc %u, -12 zc %u\n", a.len,
           s.len, q.len, ta.len, ta.zc, tu.len, tu.zc, td.zc);
    {
        double c0 = shape_cost(0, 0), c1 = shape_cost(40, 0), c2 = shape_cost(0, 7);
        printf("shape: a voice's cost, shaped / plain: STRETCH x%.2f, SHIFT x%.2f (host)\n", c1 / c0, c2 / c0);
    }
    snprintf(what, sizeof what, "STRETCH 63: the hit x3 or more longer (%u -> %u blocks)", a.len, s.len);
    check(what, s.len >= a.len * 3u);
    snprintf(what, sizeof what, "STRETCH -64: the hit shorter (%u -> %u blocks)", a.len, q.len);
    check(what, q.len * 2u < a.len);
    snprintf(what, sizeof what, "SHIFT +12: the same length (%u, %u blocks)", ta.len, tu.len);
    check(what, tu.len * 10u >= ta.len * 8u && tu.len * 10u <= ta.len * 12u);
    snprintf(what, sizeof what, "SHIFT +12 / -12: the pitch up / down (zero crossings %u -> %u / %u)", ta.zc, tu.zc, td.zc);
    check(what, tu.zc * 10u > ta.zc * 15u && td.zc * 10u < ta.zc * 7u);
    snprintf(what, sizeof what, "TRANS: the attack over the body x%.1f -> x%.1f (63), x%.1f (-64)", ad.peak0 / ad.body,
             t1.peak0 / t1.body, t2.peak0 / t2.body);
    check(what, t1.peak0 / t1.body > 2.0 * ad.peak0 / ad.body && t2.peak0 / t2.body < 0.6 * ad.peak0 / ad.body);
    {   /* the spectrum: 1 kHz alone into slot 16, mu-law */
        static uint8_t d[8192];
        uint32_t i, f, b, top = 0, tb = 0;
        for (i = 0; i < sizeof d; i++)
            d[i] = ulaw_enc((int32_t)(12000.0 * sin(2 * M_PI * 1000.0 * i / FS)));
        smp[15].d = d; smp[15].fr = sizeof d; smp[15].sh = 0; smp[15].fmt = SMP_ULAW; smp[15].user = 0;
        spec.want = 16;
        for (f = 0; f < SP_F + 2u; f++)
            spec_poll();
        for (b = 0; b < SP_B; b++)
            if (spec.lv[16][b] > top) { top = spec.lv[16][b]; tb = b; }
        snprintf(what, sizeof what, "the spectrum: 1 kHz in its band (%u Hz, %u moments done), tonal", SP_HZ[tb], spec.f);
        check(what, spec.f == SP_F && SP_HZ[tb] == 1000u && spec_kind(16, tb) == SPK_TONE);
        smp_init();
    }
}

/* (the picture's preview, tools: SPEC_DUMP=file) slots 1, 2, 4, 9: their spectra as the pages see them */
static void spec_dump(const char *path)
{
    static const uint8_t SL[4] = {0, 1, 3, 8};
    FILE *f = fopen(path, "w");
    uint32_t k, m, b, i;
    if (!f)
        return;
    smp_init();
    for (k = 0; k < 4u; k++) {
        spec.want = (uint8_t)(SL[k] + 1u);
        for (i = 0; i < SP_F + 2u; i++)
            spec_poll();
        fprintf(f, "slot %u %s fr %u sh %u top %u\n", SL[k] + 1u, smp[SL[k]].nm, spec.fr, spec.sh, spec.top);
        for (m = 0; m < SP_F; m++) {
            for (b = 0; b < SP_B; b++)
                fprintf(f, "%u%c", spec.lv[m][b], b + 1u < SP_B ? ' ' : ' ');
            fprintf(f, "| %u ", spec.all[m]);
            for (b = 0; b < SP_B; b++)
                fprintf(f, "%u", spec_kind(m, b));
            fprintf(f, "\n");
        }
    }
    fclose(f);
}

/* (the factory's BANKs) TOOLS > BANK swaps the slots that hold the factory's sounds, never a recorded one; the song
 * keeps it (storage_test.c) */
/* (shaping beta 2) a hit of DRUM-S rendered dry into o (left, /32768), its parameters from set (id, value pairs) */
#define B2N (FS / 2u)
static uint32_t b2_bank;                                /* (the factory bank the hits play: 0 the default) */
static void b2_hit(const int16_t (*set)[2], uint32_t ns, uint8_t note, uint16_t step, double *o)
{
    static int32_t buf[2 * CTL];
    uint32_t b, i, n = 0;
    tracks_init();
    smp_init();
    song.g[G_EBANK] = (int16_t)b2_bank; smp_fbank = 0xFF; smp_bank_pick(b2_bank);
    preset(&trk[0], ENGI_DRUM, 0);
    for (i = 0; i < 4u; i++)
        trk[0].p[P_DIST + i] = 0;
    trk[0].p[EAR_X[0]] = 0;                             /* (SPREAD 0: every lane in the middle) */
    for (i = 0; i < ns; i++)
        trk[0].p[set[i][0]] = set[i][1];
    trk[0].seq_idx = step;
    for (b = 0; n < B2N; b++) {
        if (b == 0)
            trk_note_on(&trk[0], note, 110);
        if (b == 10)
            trk_note_off(&trk[0], note);
        input_block(0);
        mix_block(buf, CTL);
        for (i = 0; i < CTL && n < B2N; i++, n++)
            o[n] = buf[2 * i] / 32768.0;
    }
    silence();
}
/* the mean square of a - b over [from, to) seconds, after a one-pole (lp: its Hz, 0 none; hp: the rest above it) */
static double b2_err(const double *a, const double *b, double from, double to, double lp, double hp)
{
    double ka = lp ? 1 - exp(-2 * M_PI * lp / FS) : 0, kh = hp ? 1 - exp(-2 * M_PI * hp / FS) : 0, la = 0, lb = 0, ha = 0,
           hb = 0, e = 0;
    uint32_t i, i0 = (uint32_t)(from * FS), i1 = (uint32_t)(to * FS);
    for (i = 0; i < i1 && i < B2N; i++) {
        double x = a[i], y = b[i];
        if (lp) { la += (x - la) * ka; lb += (y - lb) * ka; x = la; y = lb; }
        if (hp) { ha += (x - ha) * kh; hb += (y - hb) * kh; x -= ha; y -= hb; }
        if (i >= i0)
            e += (x - y) * (x - y);
    }
    return e / (i1 - i0);
}
static double b2_lvl(const double *a, double from, double to)
{
    double e = 0;
    uint32_t i;
    for (i = (uint32_t)(from * FS); i < (uint32_t)(to * FS); i++)
        e += a[i] * a[i];
    return sqrt(e / ((to - from) * FS));
}
static void test_shape2(void)
{
    static double kick[B2N], clap[B2N], ts[B2N], A[B2N], B[B2N], sp[B2N], c0[B2N], cu[B2N], cd[B2N], dn[B2N],
                  v1[B2N], v2[B2N], f1[B2N], f2[B2N], f3[B2N];
    const int16_t P_TS = EAR_X[EX_TSRC], P_CT = EAR_X[EX_CONTR], P_DN = EAR_X[EX_DENS], P_VA = EAR_X[EX_VARIA];
    char what[160];
    {   /* T.SRC: the kick with the clap's (slot 3) first 10 ms */
        const int16_t s[1][2] = {{P_TS, 3}};
        double e1, e2, eb;
        b2_hit(0, 0, 36, 0, kick);
        b2_hit(0, 0, 39, 0, clap);
        b2_hit(s, 1, 36, 0, ts);
        e1 = b2_err(ts, clap, 0, 0.003, 0, 0); e2 = b2_err(ts, kick, 0, 0.003, 0, 0);
        eb = b2_err(ts, kick, 0.02, 0.3, 0, 0) / (b2_lvl(kick, 0.02, 0.3) * b2_lvl(kick, 0.02, 0.3) + 1e-12);
        snprintf(what, sizeof what, "T.SRC 3: the first 3 ms the clap's (err %.2g against the kick's %.2g), the body the kick's (%.1g)",
                 e1, e2, eb);
        check(what, e1 * 4 < e2 && eb < 0.01);   /* (the master's dynamics: a trace of the other attack) */
    }
    {   /* BLEND SPEC at MORPH 25 %: B's lows, A's highs (kit A slot 1 KICK, B slot 9; bank DURO's, whose kick has
         * highs and whose slot 9 lows: OBJETO's djembe and bell have nothing over 6 kHz or under 120 Hz to tell apart) */
        const int16_t sa[2][2] = {{P_E4, 0}, {P_E5, 4}}, sb[2][2] = {{P_E4, 127}, {P_E5, 0}}, ss[2][2] = {{P_E4, 34}, {P_E5, 4}};
        double la, lb, ha, hb;
        b2_bank = 1;
        b2_hit(sa, 2, 36, 0, A);
        b2_hit(sb, 2, 36, 0, B);
        b2_hit(ss, 2, 36, 0, sp);
        b2_bank = 0; song.g[G_EBANK] = 0; smp_init(); smp_fbank = 0xFF; smp_bank_pick(0);
        la = b2_err(sp, A, 0.01, 0.4, 120, 0); lb = b2_err(sp, B, 0.01, 0.4, 120, 0);
        ha = b2_err(sp, A, 0.01, 0.4, 0, 6000); hb = b2_err(sp, B, 0.01, 0.4, 0, 6000);
        snprintf(what, sizeof what, "BLEND SPEC 25 %%: under 120 Hz B's (err %.2g vs A %.2g), over 6 kHz A's (%.2g vs B %.2g)", lb, la, ha, hb);
        check(what, lb * 3 < la && ha * 3 < hb);
    }
    {   /* CONTRAST: the tail against the attack */
        const int16_t su[1][2] = {{P_CT, 63}}, sd[1][2] = {{P_CT, -64}};
        double r0, ru, rd;
        b2_hit(0, 0, 36, 0, c0);
        b2_hit(su, 1, 36, 0, cu);
        b2_hit(sd, 1, 36, 0, cd);
        r0 = b2_lvl(c0, 0.15, 0.35) / b2_lvl(c0, 0, 0.02);
        ru = b2_lvl(cu, 0.15, 0.35) / b2_lvl(cu, 0, 0.02);
        rd = b2_lvl(cd, 0.15, 0.35) / b2_lvl(cd, 0, 0.02);
        snprintf(what, sizeof what, "CONTRAST: the tail over the attack x%.3f -> x%.3f (63), x%.3f (-64)", r0, ru, rd);
        check(what, ru < r0 * 0.7 && rd > r0 * 1.5);
    }
    {   /* DENSITY alone: grains on (the body other than the plain one), the same length, in range */
        const int16_t s[1][2] = {{P_DN, 63}};
        double eb, l0, l1;
        b2_hit(s, 1, 36, 0, dn);
        eb = b2_err(dn, c0, 0.02, 0.3, 0, 0) / (b2_lvl(c0, 0.02, 0.3) * b2_lvl(c0, 0.02, 0.3) + 1e-12);
        l0 = b2_lvl(c0, 0.02, 0.3); l1 = b2_lvl(dn, 0.02, 0.3);
        snprintf(what, sizeof what, "DENSITY 63: the body in grains (%.2f of its energy changed), its level kept (%.3f, %.3f)", eb, l0, l1);
        check(what, eb > 0.01 && l1 > l0 * 0.5 && l1 < l0 * 1.6 && b2_err(dn, c0, 0, 0.009, 0, 0) < eb * 1e-3);
    }
    {   /* VARIA: up, anew each hit; down, each step its own and the same every time round */
        const int16_t su[1][2] = {{P_VA, 63}}, sd[1][2] = {{P_VA, -64}};
        double d12, d33, d34;
        b2_hit(su, 1, 36, 3, v1);
        b2_hit(su, 1, 36, 3, v2);
        b2_hit(sd, 1, 36, 3, f1);
        b2_hit(sd, 1, 36, 3, f2);
        b2_hit(sd, 1, 36, 4, f3);
        d12 = b2_err(v1, v2, 0, 0.3, 0, 0); d33 = b2_err(f1, f2, 0, 0.3, 0, 0); d34 = b2_err(f1, f3, 0, 0.3, 0, 0);
        snprintf(what, sizeof what, "VARIA: +63 two hits differ (%.2g); -64 the same step alike (%.2g), another step not (%.2g)", d12, d33, d34);
        check(what, d12 > d33 * 100 && d34 > d33 * 100);
    }
    {   /* the voice's cost with all of it on (SPEC, CONTRAST, DENSITY, VARIA, T.SRC, STRETCH) against plain (host) */
        static int32_t o[CTL];
        vmod_t m = {0};
        double c[2];
        uint32_t k, r, b;
        for (k = 0; k < 2u; k++) {
            clock_t c0;
            tracks_init();
            smp_init();
            preset(&trk[0], ENGI_DRUM, 0);
            if (k) {
                trk[0].p[P_E4] = 64; trk[0].p[P_E5] = 4; trk[0].p[P_CT] = 40; trk[0].p[P_DN] = 30;
                trk[0].p[P_VA] = 30; trk[0].p[P_TS] = 3; trk[0].p[EAR_X[EX_STRETCH]] = 40;
            }
            m.amp0 = m.amp1 = 32767;
            c0 = clock();
            for (r = 0; r < 400u; r++) {
                trk[0].v[0].note = 36;
                trk[0].v[0].vel = 110;
                drums_note_on(&trk[0], &trk[0].v[0]);
                for (b = 0; b < 300u; b++)
                    drums_render(&trk[0], &trk[0].v[0], o, CTL, &m);
            }
            c[k] = (double)(clock() - c0);
        }
        printf("shape2: a voice with everything on / plain: x%.2f (host)\n", c[1] / c[0]);
    }
}

static void test_ebank(void)
{
    uint32_t k, ok = 1;
    tracks_init();
    memset(nor, 0xFF, sizeof nor);
    smp_init();
    song.g[G_EBANK] = 0;
    smp_poll();
    for (k = 0; k < SMP_N; k++)
        ok &= smp[k].d == EAR_SMP + EAR_FACT[k].off;
    check("ebank: bank 1 at power-on", ok && EAR_NBANK >= 2u);
    rec_one(3, 1);
    song.g[G_EBANK] = 1;
    smp_poll();
    for (ok = 1, k = 0; k < SMP_N; k++)
        if (k != 3u)
            ok &= smp[k].d == EAR_SMP + EAR_FACT[SMP_N + k].off && smp[k].fr == EAR_FACT[SMP_N + k].fr;
    check("ebank: BANK 2: the factory's slots from bank 2", ok);
    check("ebank: a recorded slot kept", smp[3].user && smp_in_arena(&smp[3]));
    song.g[G_EBANK] = 0;
    smp_poll();
    check("ebank: back to bank 1", smp[0].d == EAR_SMP + EAR_FACT[0].off && smp[3].user);
    if (EAR_NBANK >= 3u) {                              /* (GOLPE: a kit of its own, KEYS..FX shared with OBJETO and DURO) */
        uint32_t own = 1, shared = 1, j;
        song.g[G_EBANK] = 2;
        smp_poll();
        for (k = 0; k < 8u; k++)
            for (j = 0; j < 2u * SMP_N; j++)
                own &= EAR_FACT[2u * SMP_N + k].off != EAR_FACT[j].off;
        for (k = 8; k < SMP_N; k++) {
            uint32_t hit = 0;
            for (j = 0; j < 2u; j++)
                hit |= EAR_FACT[2u * SMP_N + k].off == EAR_FACT[j * SMP_N + k].off;
            shared &= hit;
        }
        check("ebank: BANK 3 GOLPE: its eight hits its own, its 9..16 OBJETO's or DURO's bytes", own && shared &&
              smp[0].d == EAR_SMP + EAR_FACT[2u * SMP_N].off && smp[3].user);
        song.g[G_EBANK] = 0;
        smp_poll();
    }
}


/* (beta 3) a note of engine e's preset named pn, dry, into o (left, /32768): set (id, value pairs) over it, off at off_blk */
#define B3N (FS * 3u / 4u)
static int16_t b3_rtype;                                /* (test_reverb) G_RTYPE set after tracks_init */
static void b3_note(uint32_t e, const char *pn, const int16_t (*set)[2], uint32_t ns, uint8_t note, uint32_t off_blk,
                    double *o)
{
    static int32_t buf[2 * CTL];
    const engine_t *en = ENGINES[e];
    uint32_t b, i, n = 0, pi = 0;
    for (i = 0; i < en->npresets; i++)
        if (!strcmp(en->presets[i].name, pn))
            pi = i;
    tracks_init();
    smp_init();
    if (b2_bank) { song.g[G_EBANK] = (int16_t)b2_bank; smp_fbank = 0xFF; smp_bank_pick(b2_bank); }
    preset(&trk[0], e, pi);
    for (i = 0; i < 4u; i++)
        trk[0].p[P_DIST + i] = 0;
    for (i = 0; i < ns; i++)
        trk[0].p[set[i][0]] = set[i][1];
    song.g[G_RTYPE] = b3_rtype;
    for (b = 0; n < B3N; b++) {
        if (b == 0)
            trk_note_on(&trk[0], note, 110);
        if (b == off_blk)
            trk_note_off(&trk[0], note);
        input_block(0);
        mix_block(buf, CTL);
        for (i = 0; i < CTL && n < B3N; i++, n++)
            o[n] = buf[2 * i] / 32768.0;
    }
    silence();
}
/* the period, frames, of a over [from, to) s: the lag (lo .. hi) of the normalised autocorrelation's best peak */
static double b3_period(const double *a, double from, double to, uint32_t lo, uint32_t hi)
{
    uint32_t i0 = (uint32_t)(from * FS), i1 = (uint32_t)(to * FS), L, i;
    double best = -2, bl = 0, r[2048];
    for (L = lo; L <= hi && L < 2048u; L++) {
        double xy = 0, xx = 0, yy = 0;
        for (i = i0; i + L < i1; i++) {
            xy += a[i] * a[i + L];
            xx += a[i] * a[i];
            yy += a[i + L] * a[i + L];
        }
        r[L] = xy / sqrt(xx * yy + 1e-30);
    }
    for (L = lo + 1; L < hi && L < 2047u; L++)          /* (the first peak near the best: not its multiples) */
        if (r[L] > r[L - 1] && r[L] >= r[L + 1] && r[L] > best + 0.02) {
            if (best > 0.5 && r[L] < best + 0.1)
                continue;
            best = r[L];
            bl = L;
        }
    return bl;
}
/* the mean |x[n] - x[n-1]| over the frames of the loudest 1 % (the clicks) against the mean, of a over [from, to) s */
static double b3_click(const double *a, double from, double to)
{
    uint32_t i0 = (uint32_t)(from * FS), i1 = (uint32_t)(to * FS), i, n = i1 - i0, h[1000] = {0}, k, top = 0;
    double mx = 1e-9, m = 0, t = 0;
    for (i = i0 + 1; i < i1; i++) {
        double d = fabs(a[i] - a[i - 1]);
        m += d;
        if (d > mx) mx = d;
    }
    for (i = i0 + 1; i < i1; i++)
        h[(uint32_t)(fabs(a[i] - a[i - 1]) / mx * 999)]++;
    for (k = 999; top < n / 100u; k--) top += h[k];
    for (i = i0 + 1; i < i1; i++) {
        double d = fabs(a[i] - a[i - 1]);
        if ((uint32_t)(d / mx * 999) >= k) t += d;
    }
    return (t / top) / (m / n);
}
/* the spectrum's centroid, Hz, of a over [from, to) s (a DFT at 64 bins to 8 kHz) */
static double b3_centroid(const double *a, double from, double to)
{
    uint32_t i0 = (uint32_t)(from * FS), i1 = (uint32_t)(to * FS), i, k;
    double num = 0, den = 0;
    for (k = 1; k <= 64u; k++) {
        double f = k * 125.0, re = 0, im = 0, p;
        for (i = i0; i < i1; i++) {
            double w = 0.5 - 0.5 * cos(2 * M_PI * (i - i0) / (i1 - i0));
            re += a[i] * w * cos(2 * M_PI * f * i / FS);
            im += a[i] * w * sin(2 * M_PI * f * i / FS);
        }
        p = re * re + im * im;
        num += f * p;
        den += p;
    }
    return num / (den + 1e-30);
}

/* (JIANT EAR) the reverb, ROOM alone: a hit sent to it rings on after it (an old project's SPRING / CLOUD: ROOM too) */
/* CHOP: a break of hits in a slot, cut into the other kit */
static uint32_t chop_break(uint32_t k, const uint16_t *blk, const int32_t *amp, uint32_t n, uint32_t nfr, int32_t dec)
{
    smp_t *s = &smp[k];
    uint32_t i, f, h = 0;
    uint8_t *d = smp_arena + smp_top;
    uint32_t r = 12345u;
    for (f = 0; f < nfr; f++) {
        int32_t x = 0;
        for (i = 0; i < n; i++)
            if (f >= blk[i] * 32u) {
                int32_t a = amp[i] - (int32_t)(f - blk[i] * 32u) * dec;   /* (a burst, its level falling) */
                r = r * 1103515245u + 12345u;
                if (a > 0) x += (int32_t)((r >> 16) % 2001u - 1000u) * a / 1000;
            }
        if (x > 32000) x = 32000;
        if (x < -32000) x = -32000;
        d[f] = ulaw_enc(x);
    }
    s->d = d; s->fr = (uint16_t)nfr; s->sh = 1; s->fmt = SMP_ULAW; s->root = 60; s->user = 1; s->saved = 0;
    str_cpy(s->nm, "BRK", sizeof s->nm);
    smp_top += nfr;
    return h;
}
static void test_chop(void)
{
    static const uint16_t B6[6] = {0, 88, 176, 264, 352, 412};
    static const int32_t A6[6] = {24000, 16000, 20000, 9000, 22000, 14000};
    static const uint16_t B12[12] = {0, 40, 80, 120, 160, 200, 240, 280, 320, 360, 400, 440};
    static const int32_t A12[12] = {24000, 6000, 20000, 5000, 22000, 7000, 21000, 6500, 23000, 5500, 19000, 26000};
    uint32_t d0, i, ok = 1;
    int32_t n;
    tracks_init();
    memset(nor, 0xFF, sizeof nor);
    smp_init();
    song.g[G_EBANK] = 0;
    smp_poll();
    chop_break(14, B6, A6, 6, 480u * 32u, 12);
    n = smp_chop(14, &d0);
    check("chop: six hits in slot 15: six cuts, into 1..8", n == 6 && d0 == 0u);
    for (i = 0; i < 6u; i++) {
        uint32_t b1 = i < 5u ? B6[i + 1u] : 480u;
        ok &= smp[i].user && smp_in_arena(&smp[i]) && smp[i].fr == (b1 - B6[i]) * 32u && smp[i].sh == 1u &&
              smp[i].fmt == SMP_ULAW && !memcmp(smp[i].d, smp[14].d + B6[i] * 32u, smp[i].fr) && smp[i].nm[3] == (char)('1' + i);
    }
    check("chop: each cut from its hit to the next, the break's own bytes, named CUT1..", ok);
    check("chop: slots 7, 8 as they were (the factory's)", !smp[6].user && !smp[7].user);
    check("chop: the arena holds the break and its cuts", smp_top == 2u * 480u * 32u - 0u * 32u);
    smp_init();
    chop_break(14, B12, A12, 12, 480u * 32u, 40);
    n = smp_chop(14, &d0);
    for (ok = 1, i = 0; i < 8u; i++) ok &= smp[i].d && smp[i].user;
    check("chop: twelve hits: the eight that jump the most, in order (the soft ones out)", n == 8 && ok &&
          smp[1].fr == 80u * 32u && smp[2].fr == 40u * 32u && smp[3].fr == 40u * 32u && smp[7].fr == 40u * 32u);
    /* the DO on a DRUM-S track: a break in its TARGET 3 (in 1..8): the cuts into 9..16, its KIT B */
    smp_init();
    trk[0].eng_req = ENGI_DRUM;
    trk[0].p[P_E0] = 0;
    chop_break(2, B6, A6, 6, 480u * 32u, 12);
    trk[0].p[EAR_X[3]] = 2;
    trk[0].p[EAR_X[EX_DO]] = DO_CHOP;
    song.sel = 0;
    smp_poll();
    check("chop: DO turned to CHOP alone does nothing (OCT+ does it)", !smp[8].user);
    ear_go = 1;
    smp_poll();
    check("chop: REC > DO > CHOP, OCT+, on DRUM-S: the cuts into 9..16, its KIT B, DO kept",
          smp[8].user && smp[13].user && !smp[14].user && trk[0].p[P_E0] == 1 && trk[0].p[EAR_X[EX_DO]] == DO_CHOP && !ear_go);
    trk[0].p[EAR_X[EX_DO]] = DO_NONE;
    smp_poll();
    {
        const smp_t *f = &smp[14];
        uint32_t fr0;
        smp_init();
        fr0 = f->fr;
        n = smp_chop(14, &d0);
        if (getenv("CHOP_INFO")) {
            uint32_t b;
            for (b = 0; b < EAR_NBANK; b++) {
                song.g[G_EBANK] = (int16_t)b; smp_poll(); smp_init(); smp_fbank = 0xFF; smp_bank_pick(b);
                printf("bank %u LOOP %u frames: %d cuts:", b + 1u, smp[14].fr, smp_chop(14, &d0));
                for (i = 0; i < 8u; i++) if (smp[i].user) printf(" %u", smp[i].fr);
                printf("\n");
            }
            song.g[G_EBANK] = 0; smp_init(); smp_fbank = 0xFF; smp_bank_pick(0); n = smp_chop(14, &d0);
        }
        check("chop: the factory's LOOP (VIVO): its hits found, cut into 1..8", n >= 2 && d0 == 0u && smp[0].user &&
              smp[0].fmt == f->fmt && fr0 == f->fr && !chop_even);
        song.g[G_EBANK] = 1; smp_poll(); smp_init(); smp_fbank = 0xFF; smp_bank_pick(1);
        n = smp_chop(14, &d0);
        check("chop: DURO's LOOP, a wall of breakcore (no hit stands out): eight even cuts", n == 8 && chop_even &&
              smp[0].fr == smp[1].fr && smp[7].user);
        song.g[G_EBANK] = 0; smp_poll();
    }
    smp_init();
}
static void test_reverb(void)
{
    static double dry[B3N], wet[B3N], old[B3N];
    const int16_t sd[2][2] = {{P_REV, 0}, {P_REV, 100}};
    char what[160];
    double ld, lw, lo;
    b3_note(ENGI_SAMPLE, "KEYS", sd[0], 1, 60, 2, dry);
    b3_note(ENGI_SAMPLE, "KEYS", sd[1], 1, 60, 2, wet);
    b3_rtype = 4;                                       /* (CLOUD, as an old project would hold it, past the knob: the
                                                         * audio plays ROOM) */
    b3_note(ENGI_SAMPLE, "KEYS", sd[1], 1, 60, 2, old);
    b3_rtype = 0;
    ld = b2_lvl(dry, 0.6, 0.74); lw = b2_lvl(wet, 0.6, 0.74); lo = b2_lvl(old, 0.6, 0.74);
    snprintf(what, sizeof what, "REVERB SPACE: the tail after the hit (%.5f dry, %.5f sent; TYPE 4 %.5f)", ld, lw, lo);
    check(what, lw > ld * 4 + 1e-4 && fabs(lo - lw) < lw * 0.2 + 1e-6);   /* (0.2: the tank carries a run into the next) */
    check("REVERB: TYPE's one model named SPACE, the delay's TIME list in place (1/4 first)",
          !strcmp(PN_AT(N_RTYPE, 0), "SPACE") && N_RTYPE_N == 1u && !strcmp(PN_AT(N_DTIME, 0), "1/4"));
}
static void test_osc(void)
{
    static double c3[B3N], c4[B3N], c5[B3N], fu[B3N], cl[B3N], l0[B3N], l1[B3N];
    const int16_t P_PL = EAR_X[8], P_FO = EAR_X[9];
    const int16_t fup[1][2] = {{P_FO, 12}}, cld[1][2] = {{P_PL, 0}};
    const int16_t x0[3][2] = {{P_E0 + 1, 40}, {P_E0 + 2, 12}, {EAR_X[8], 0}},
                  x1[3][2] = {{P_E0 + 1, 40}, {P_E0 + 2, 12}, {EAR_X[8], 127}};
    double p3, p4, p5, pu, k0, k1, cc4, ccu;
    char what[160];
    b2_bank = 1;                                        /* (on DURO: OSC's colour measured on a material that has it) */
    b3_note(ENGI_GRAIN, "OSC", 0, 0, 48, 1000, c3);
    b3_note(ENGI_GRAIN, "OSC", 0, 0, 60, 1000, c4);
    b3_note(ENGI_GRAIN, "OSC", 0, 0, 72, 1000, c5);
    b3_note(ENGI_GRAIN, "OSC", fup, 1, 60, 1000, fu);
    b3_note(ENGI_GRAIN, "OSC", cld, 1, 60, 1000, cl);
    b2_bank = 0; song.g[G_EBANK] = 0; smp_init(); smp_fbank = 0xFF; smp_bank_pick(0);
    p3 = b3_period(c3, 0.2, 0.5, 40, 1500);
    p4 = b3_period(c4, 0.2, 0.5, 40, 1500);
    p5 = b3_period(c5, 0.2, 0.5, 40, 1500);
    pu = b3_period(fu, 0.2, 0.5, 40, 1500);
    snprintf(what, sizeof what, "GRAIN OSC: the key's pitch (C3 C4 C5: %.1f %.1f %.1f frames, C4 %.1f)", p3, p4, p5,
             FS / 261.63);
    check(what, fabs(p4 - FS / 261.63) < 3 && fabs(p3 / p4 - 2) < 0.06 && fabs(p4 / p5 - 2) < 0.06);
    cc4 = b3_centroid(c4, 0.2, 0.5);
    ccu = b3_centroid(fu, 0.2, 0.5);
    snprintf(what, sizeof what, "GRAIN OSC: FORMANT +12 the colour up (%.0f -> %.0f Hz), the pitch kept (%.1f)", cc4, ccu, pu);
    check(what, ccu > cc4 * 1.25 && fabs(pu - p4) < 3);
    snprintf(what, sizeof what, "GRAIN OSC: PLAY CLOUD the cloud again (rms %.3f)", b2_lvl(cl, 0.2, 0.5));
    check(what, b2_lvl(cl, 0.2, 0.5) > 0.003 && b2_lvl(c4, 0.2, 0.5) > 0.01);
    {   /* (a sine recorded into slot 10: any jump the loop's) */
        static int32_t buf[2 * CTL];
        double *o[2] = {l0, l1};
        uint32_t r, b, i, n;
        for (r = 0; r < 2u; r++) {
            tracks_init();
            smp_init();
            in_sine = 1;
            rec_one(9, 0);
            in_sine = 0;
            preset(&trk[0], ENGI_SAMPLE, 1);
            for (i = 0; i < 4u; i++)
                trk[0].p[P_DIST + i] = 0;
            for (i = 0; i < 3u; i++)
                trk[0].p[(r ? x1 : x0)[i][0]] = (r ? x1 : x0)[i][1];
            trk[0].p[P_E0] = 9;
            trk[0].p[P_E4] = 0;
            trk[0].p[P_E6] = 0;
            trk[0].p[P_E7] = 0;
            for (b = 0, n = 0; n < B3N; b++) {
                if (b == 0)
                    trk_note_on(&trk[0], 60, 110);
                input_block(0);
                mix_block(buf, CTL);
                for (i = 0; i < CTL && n < B3N; i++, n++)
                    o[r][n] = buf[2 * i] / 32768.0;
            }
            silence();
        }
    }
    {   /* the worst second difference against the mean: a jump stands out of a sine's */
        double *o[2] = {l0, l1}, w[2];
        uint32_t r, i;
        for (r = 0; r < 2u; r++) {
            double mx = 0, m = 0;
            for (i = (uint32_t)(0.15 * FS); i < B3N - 1u; i++) {
                double d = fabs(o[r][i + 1] - 2 * o[r][i] + o[r][i - 1]);
                m += d;
                if (d > mx) mx = d;
            }
            w[r] = mx / (m / (B3N - 1u - (uint32_t)(0.15 * FS)));
        }
        k0 = w[0];
        k1 = w[1];
    }
    snprintf(what, sizeof what, "SAMPLER LOOP: XFADE the loop's click gone (its worst step %.1fx the mean -> %.1fx)", k0, k1);
    check(what, k0 > 20 && k1 < k0 / 8 && b2_lvl(l1, 0.15, 0.7) > b2_lvl(l0, 0.15, 0.7) * 0.6);
}

/* (beta17) GRAIN on MST: the ring the other parts' mix, GRAIN's own through FEEDBACK; SHIMMER's octave up */
#define MST_N (4u * FS)
static double mst_o[MST_N];
static void mst_run(uint32_t fb, uint32_t shim, uint32_t src_ms)
{
    static int32_t o[2 * CTL];
    uint32_t b, i, n, off = src_ms * (FS / 1000u) / CTL;
    tracks_init();
    smp_init();
    preset(&trk[0], ENGI_SAMPLE, 1);                    /* (LEAD, held: the source) */
    trk[0].p[P_E0] = 10;
    trk[0].p[P_REL] = 0;
    preset(&trk[1], ENGI_GRAIN, 10);                    /* ECHOES: SLOT MST */
    trk[1].p[P_LN7] = (int16_t)(127 - fb);
    trk[1].p[P_DRIFT] = (int16_t)(127 - shim);
    for (i = 0; i < 2u; i++)
        trk[i].p[P_CHOR] = trk[i].p[P_DLY] = trk[i].p[P_REV] = 0;
    for (b = 0, n = 0; n < MST_N; b++) {
        if (b == 0) {
            trk_note_on(&trk[0], 60, 110);
            trk_note_on(&trk[1], 60, 110);
        }
        if (b == off)
            trk_note_off(&trk[0], 60);
        input_block(0);
        mix_block(o, CTL);
        smp_tap(o, CTL);
        for (i = 0; i < CTL && n < MST_N; i++, n++)
            mst_o[n] = (o[2 * i] + o[2 * i + 1]) / 65536.0;
    }
    silence();
}
static double mst_rms(double a, double z)
{
    uint32_t i, i0 = (uint32_t)(a * FS), i1 = (uint32_t)(z * FS);
    double s = 0;
    for (i = i0; i < i1; i++) s += mst_o[i] * mst_o[i];
    return sqrt(s / (i1 - i0));
}
static double mst_hf(double a, double z)               /* the first difference's rms over the signal's: brightness */
{
    uint32_t i, i0 = (uint32_t)(a * FS), i1 = (uint32_t)(z * FS);
    double s = 0, d = 0;
    for (i = i0; i < i1; i++) { s += mst_o[i] * mst_o[i]; d += (mst_o[i] - mst_o[i - 1]) * (mst_o[i] - mst_o[i - 1]); }
    return sqrt(d / (s + 1e-12));
}
static void test_mst(void)
{
    char what[200];
    double on0, tail0, tail8, pk = 0, hf0, hf1, late;
    uint32_t i;
    mst_run(0, 0, 400);
    on0 = mst_rms(0.45, 0.6);
    tail0 = mst_rms(1.6, 2.4);
    snprintf(what, sizeof what, "MST: GRAIN granulates the mix (%.3f after the source), FEEDBACK 0 %%: no echo of its own (%.5f)", on0, tail0);
    check(what, on0 > 0.002 && tail0 < 0.001);
    mst_run(100, 0, 400);
    tail8 = mst_rms(1.6, 2.4);
    snprintf(what, sizeof what, "MST: FEEDBACK 79 %%: its echoes go on (%.4f a second later)", tail8);
    check(what, tail8 > 0.0003 && tail8 > 100 * tail0);
    mst_run(127, 127, 400);
    for (i = 0; i < MST_N; i++) if (fabs(mst_o[i]) > pk) pk = fabs(mst_o[i]);
    late = mst_rms(3.0, 4.0);
    snprintf(what, sizeof what, "MST: FEEDBACK and SHIMMER all the way: bounded (peak %.3f, %.4f at 3 s)", pk, late);
    check(what, pk < 1.0 && late < 0.5);
    mst_run(127, 0, 400);                               /* (the echoes alone, the source gone) */
    hf0 = mst_hf(1.5, 2.5);
    mst_run(127, 127, 400);
    hf1 = mst_hf(1.5, 2.5);
    snprintf(what, sizeof what, "MST: SHIMMER: its echoes an octave up each time round (brightness %.3f -> %.3f)", hf0, hf1);
    check(what, hf1 > hf0 * 1.2);
}

/* (beta17) REC SRC T1..T6 / THIS: a track alone into a slot */
static uint32_t rtrk_take(uint32_t src, uint32_t trkn, int other, int input, uint32_t *pk)
{
    static int32_t o[2 * CTL];
    uint32_t b, h;
    smp_rec_arm(4, src, 1, 1, trkn);                    /* (2 beats, 22K 8B, into slot 5) */
    for (b = 0; b < 2u * FS / CTL && srec.st != RQ_DONE; b++) {
        if (b == 0) {
            trk_note_on(&trk[0], 60, 110);
            if (other)
                trk_note_on(&trk[2], 48, 127);
        }
        input_block(input);
        mix_block(o, CTL);
        smp_tap(o, CTL);
    }
    smp_rec_take();
    h = slot_sum(4);
    {
        srd_t r = {0};
        uint32_t i;
        *pk = 0;
        for (i = 0; i < smp[4].fr; i++) { int32_t v = abs(srd_at(&r, &smp[4], i)); if ((uint32_t)v > *pk) *pk = (uint32_t)v; }
    }
    silence();
    return h;
}
static void test_rec_trk(void)
{
    uint32_t h1, h2, p1, p2, p3, p4, p5;
    char what[160];
    tracks_init(); smp_init(); song.g[G_BPM] = 120;
    preset(&trk[0], ENGI_SAMPLE, 1); trk[0].p[P_E0] = 10;   /* (LEAD) */
    preset(&trk[2], ENGI_SAMPLE, 1); trk[2].p[P_E0] = 11;   /* (BASS) */
    h1 = rtrk_take(RS_T1, 5, 0, 0, &p1);
    smp_free(4);
    h2 = rtrk_take(RS_T1, 5, 1, 0, &p2);
    smp_free(4);
    rtrk_take(RS_T1 + 3u, 5, 1, 0, &p3);               /* (T4: nothing on it) */
    smp_free(4);
    snprintf(what, sizeof what, "rec: SRC T1, the track alone: the same take with another track playing (peak %u, %u); T4 empty (%u)", p1, p2, p3);
    check(what, p1 > 1000 && h1 == h2 && p3 < 64);
    tracks_init(); smp_init(); song.g[G_BPM] = 120;
    preset(&trk[0], ENGI_INPUT, 0);                     /* EXT THRU: the input as the track makes it */
    preset(&trk[2], ENGI_SAMPLE, 1); trk[2].p[P_E0] = 11;
    rtrk_take(RS_THIS, 0, 1, 1, &p4);
    smp_free(4);
    trk[0].p[P_LEVEL] = 0;                              /* (its LEVEL down: the take too, what it gives the mix) */
    rtrk_take(RS_THIS, 0, 1, 1, &p5);
    smp_free(4);
    snprintf(what, sizeof what, "rec: SRC THIS on EXT: its input as processed (peak %u), LEVEL 0 nothing (%u)", p4, p5);
    check(what, p4 > 1000 && p5 < 64);
    check("rec: no track followed once the take is in", smp_rp_want == 0u);
}

/* (beta17) SAMPLER's SHAPE: STRETCH, SHIFT, CONTRAST on a tonal ONE shot (BELL) */
typedef struct { uint32_t len, zc; double att, tail; } sshape_t;
static sshape_t sshape_run(int sx, int sh, int ct)
{
    static int32_t o[2 * CTL];
    sshape_t r = {0, 0, 0, 0};
    uint32_t b, i, n = 0, k, on;
    int32_t last = 0;
    double a2 = 0, t2 = 0;
    static uint8_t dd[32768];
    tracks_init(); smp_init();
    for (i = 0; i < sizeof dd; i++)                     /* (440 Hz, from full down by 40 dB over its 0.74 s: mu-law) */
        dd[i] = ulaw_enc((int32_t)(28000.0 * exp(-4.6 * i / (double)sizeof dd) * sin(2 * M_PI * 440.0 * i / FS)));
    smp[15].d = dd; smp[15].fr = sizeof dd; smp[15].sh = 0; smp[15].fmt = SMP_ULAW; smp[15].user = 0; smp[15].root = 60;
    preset(&trk[0], ENGI_SAMPLE, 4);                    /* BELL's: ONE, on the tone in slot 16 */
    trk[0].p[P_E0] = 15;
    trk[0].p[P_E4] = 0;
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    trk[0].p[EAR_X[SX_STRETCH]] = (int16_t)sx;
    trk[0].p[EAR_X[SX_SHIFT]] = (int16_t)sh;
    trk[0].p[EAR_X[SX_CONTR]] = (int16_t)ct;
    trk_note_on(&trk[0], 60, 110);
    for (b = 0; b < 8u * FS / CTL; b++) {
        if (b == 4u)
            trk_note_off(&trk[0], 60);
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) {
            int32_t x = o[2 * i] + o[2 * i + 1];
            double y = x / 65536.0;
            if (n >= FS / 20u && n < FS / 20u + FS / 5u && ((x > 0) != (last > 0)))
                r.zc++;
            last = x;
            if (n < FS / 50u) a2 += y * y;
            else if (n >= FS / 4u && n < FS / 2u) t2 += y * y;
        }
        for (k = 0, on = 0; k < NVOICE; k++)
            on |= trk[0].v[k].active;
        if (!on) break;
    }
    r.len = b;
    r.att = sqrt(a2 / (FS / 50u));
    r.tail = sqrt(t2 / (FS / 4u));
    silence();
    return r;
}
/* (beta30) FEEDBK, feedback FM: a steady 440 Hz sine played at its own pitch; FEEDBK up, its harmonics (2nd, 3rd over
 * the fundamental, a DFT on 0.1 .. 0.3 s) grow from none, the level about the same; 0: the sine as it was */
static void fmfb_run(int fb, double *br, double *rms)
{
    static int32_t o[2 * CTL];
    static uint8_t dd[32768];
    uint32_t b, i, n = 0, h;
    double re[4] = {0}, im[4] = {0}, e2 = 0;
    tracks_init(); smp_init();
    for (i = 0; i < sizeof dd; i++)
        dd[i] = ulaw_enc((int32_t)(20000.0 * sin(2 * M_PI * 440.0 * i / FS)));
    smp[15].d = dd; smp[15].fr = sizeof dd; smp[15].sh = 0; smp[15].fmt = SMP_ULAW; smp[15].user = 0; smp[15].root = 69;
    preset(&trk[0], ENGI_SAMPLE, 4);
    trk[0].p[P_E0] = 15;
    trk[0].p[P_E4] = 0;
    trk[0].p[P_E5] = (int16_t)fb;
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    trk_note_on(&trk[0], 69, 110);
    for (b = 0; b < FS / 3u / CTL; b++) {
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) {
            double y = (o[2 * i] + o[2 * i + 1]) / 65536.0;
            if (n < FS / 10u || n >= FS * 3u / 10u)
                continue;
            for (h = 1; h < 4u; h++) {
                re[h] += y * cos(2 * M_PI * 440.0 * h * n / FS);
                im[h] += y * sin(2 * M_PI * 440.0 * h * n / FS);
            }
            e2 += y * y;
        }
    }
    *br = (hypot(re[2], im[2]) + hypot(re[3], im[3])) / (hypot(re[1], im[1]) + 1e-9);
    *rms = sqrt(e2 / (FS / 5u));
    silence();
}
static void test_fmfb(void)
{
    char what[200];
    double b0, r0, b1, r1, b2, r2;
    fmfb_run(0, &b0, &r0);
    fmfb_run(50, &b1, &r1);
    fmfb_run(100, &b2, &r2);
    snprintf(what, sizeof what, "FEEDBK, feedback FM: the harmonics over the fundamental %.3f -> %.3f (50) -> %.3f (100), the level x%.2f, x%.2f",
             b0, b1, b2, r1 / r0, r2 / r0);
    check(what, b0 < 0.05 && b1 > 0.1 && b2 > b1 && r1 / r0 > 0.6 && r1 / r0 < 1.5 && r2 / r0 > 0.5 && r2 / r0 < 1.6);
}
/* (beta31, the owner: "envelope deberia funcionar sobre los motores en todos los modos, gate, loop, rev etc") ENV's
 * ATK, SUS and REL on SAMPLER in each MODE, GRAIN and DRUM-S: a steady 440 Hz tone (slot 16, 0.74 s), the note held
 * 0.5 s. The level at the start (0 .. 15 ms), held (0.30 .. 0.40 s), after the release (0.56 .. 0.64 s) */
typedef struct { double a, h, r; } envm_t;
static envm_t env_run(uint32_t e, uint32_t pi, int mode, int atk, int dec, int sus, int rel)
{
    static int32_t o[2 * CTL];
    static uint8_t dd[32768];
    envm_t r = {0, 0, 0};
    uint32_t b, i, n = 0;
    tracks_init(); smp_init();
    for (i = 0; i < sizeof dd; i++)
        dd[i] = ulaw_enc((int32_t)(20000.0 * sin(2 * M_PI * 440.0 * i / FS)));
    for (i = 0; i < 16u; i++) {                         /* (every slot the tone: DRUM-S's lanes, GRAIN's) */
        smp[i].d = dd; smp[i].fr = sizeof dd; smp[i].sh = 0; smp[i].fmt = SMP_ULAW; smp[i].user = 0; smp[i].root = 69;
    }
    preset(&trk[0], e, pi);
    if (e == ENGI_SAMPLE) {
        trk[0].p[P_E0] = 15;
        trk[0].p[P_E3] = (int16_t)mode;
        trk[0].p[P_E5] = 0;
    }
    if (e == ENGI_GRAIN)                                /* (PLAY OSC: its grains on the period, the level steady) */
        trk[0].p[P_MORPH] = GP_OSC;
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    trk[0].p[P_ATK] = (int16_t)atk; trk[0].p[P_DEC] = (int16_t)dec; trk[0].p[P_SUS] = (int16_t)sus; trk[0].p[P_REL] = (int16_t)rel;
    trk_note_on(&trk[0], e == ENGI_DRUM ? 36u : 69u, 110);
    for (b = 0; b < FS * 2u / 3u / CTL; b++) {
        if (n >= FS / 2u && n < FS / 2u + CTL)
            trk_note_off(&trk[0], e == ENGI_DRUM ? 36u : 69u);
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) {
            double y = (o[2 * i] + o[2 * i + 1]) / 65536.0;
            if (n < FS * 15u / 1000u) r.a += y * y;
            else if (n >= FS * 3u / 10u && n < FS * 4u / 10u) r.h += y * y;
            else if (n >= FS * 56u / 100u && n < FS * 64u / 100u) r.r += y * y;
        }
    }
    r.a = sqrt(r.a / (FS * 15u / 1000u)); r.h = sqrt(r.h / (FS / 10u)); r.r = sqrt(r.r / (FS * 8u / 100u));
    silence();
    return r;
}
static void test_env_modes(void)
{
    static const char *const MN[] = {"ONE", "GATE", "LOOP", "PING", "REV"};
    char what[240];
    int k;
    for (k = 0; k < 6; k++) {                           /* SAMPLER's ONE GATE LOOP PING REV, then GRAIN */
        uint32_t e = k < 5 ? ENGI_SAMPLE : ENGI_GRAIN;
        int md = k < 5 ? k : 0;
        envm_t base = env_run(e, 0, md, 0, 64, 127, 0), at = env_run(e, 0, md, 100, 64, 127, 0),
               su = env_run(e, 0, md, 0, 30, 0, 0), rl = env_run(e, 0, md, 0, 64, 127, 100);
        snprintf(what, sizeof what, "ENV on %s: ATK the start x%.2f, SUS 0 held x%.2f, REL 0 / 100 after the key %.3f / %.3f (held %.3f)",
                 k < 5 ? MN[k] : "GRAIN", at.a / (base.a + 1e-9), su.h / (base.h + 1e-9), base.r, rl.r, base.h);
        check(what, at.a < 0.5 * base.a && su.h < 0.2 * base.h && base.r < 0.15 * base.h && rl.r > 0.3 * base.h);
    }
    for (k = 0; k < 5; k += 4) {                        /* ONE, REV: REL at its top, the one-shot to its end */
        envm_t h = env_run(ENGI_SAMPLE, 0, k, 0, 64, 127, 127);
        snprintf(what, sizeof what, "ENV on %s: REL 127, the key let go, the sample to its end (%.3f after, %.3f held)", MN[k], h.r, h.h);
        check(what, h.r > 0.9 * h.h);
    }
}
/* (beta32) DUCK: DRUM-S's KICK (its LEVEL 0: silent) ducks a SAMPLER's steady tone; DUCK 0 nothing; a SNARE nothing */
static double duck_run(int duck, uint32_t note)
{
    static int32_t o[2 * CTL];
    static uint8_t dd[32768];
    uint32_t b, i, n = 0;
    double pre = 0, post = 0;
    tracks_init(); smp_init();
    for (i = 0; i < sizeof dd; i++)
        dd[i] = ulaw_enc((int32_t)(20000.0 * sin(2 * M_PI * 440.0 * i / FS)));
    smp[15].d = dd; smp[15].fr = sizeof dd; smp[15].sh = 0; smp[15].fmt = SMP_ULAW; smp[15].user = 0; smp[15].root = 69;
    preset(&trk[0], ENGI_DRUM, 0);
    trk[0].p[P_LEVEL] = 0;                              /* (the kit silent: only the ducking heard) */
    preset(&trk[1], ENGI_SAMPLE, 0);
    trk[1].p[P_E0] = 15;
    trk[1].p[P_E3] = 2;                                 /* (LOOP) */
    trk[1].p[P_CHOR] = trk[1].p[P_DLY] = trk[1].p[P_REV] = 0;
    song.g[G_DUCK] = (int16_t)duck;
    trk_note_on(&trk[1], 69, 110);
    for (b = 0; b < FS / 2u / CTL; b++) {
        if (n >= FS * 3u / 10u && n < FS * 3u / 10u + CTL)
            trk_note_on(&trk[0], note, 120);
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) {
            double y = (o[2 * i] + o[2 * i + 1]) / 65536.0;
            if (n >= FS * 2u / 10u && n < FS * 29u / 100u) pre += y * y;
            else if (n >= FS * 32u / 100u && n < FS * 36u / 100u) post += y * y;
        }
    }
    song.g[G_DUCK] = 0;
    silence();
    return sqrt(post / (FS * 4u / 100u)) / (sqrt(pre / (FS * 9u / 100u)) + 1e-9);
}
static void test_duck(void)
{
    char what[200];
    double d100 = duck_run(100, 36), d0 = duck_run(0, 36), sn = duck_run(100, 38);
    snprintf(what, sizeof what, "DUCK: DRUM-S's KICK ducks a SAMPLER x%.2f (DUCK 100), x%.2f (DUCK 0); a SNARE x%.2f", d100, d0, sn);
    check(what, d100 < 0.3 && d0 > 0.9 && sn > 0.9);
}
/* (beta32) PUNCH (FX > MASTER) on DRUM-S: the kick's body (15 .. 115 ms) louder, its tail (0.3 .. 0.4 s) as it was */
static void punch_run(int pu, double *body, double *tail)
{
    static int32_t o[2 * CTL];
    uint32_t b, i, n = 0;
    *body = *tail = 0;
    tracks_init(); smp_init();
    preset(&trk[0], ENGI_DRUM, 0);
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    song.g[G_PUNCH] = (int16_t)pu;
    pnch_eff = (int16_t)pu;
    trk_note_on(&trk[0], 36, 120);
    for (b = 0; b < FS / 2u / CTL; b++) {
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) {
            double y = (o[2 * i] + o[2 * i + 1]) / 65536.0;
            if (n >= FS * 15u / 1000u && n < FS * 115u / 1000u) *body += y * y;
            else if (n >= FS * 3u / 10u && n < FS * 4u / 10u) *tail += y * y;
        }
    }
    *body = sqrt(*body / (FS / 10u));
    *tail = sqrt(*tail / (FS / 10u));
    song.g[G_PUNCH] = 0;
    pnch_eff = 0;
    silence();
}
static void test_punch(void)
{
    char what[200];
    double b0, t0, b1, t1;
    punch_run(0, &b0, &t0);
    punch_run(100, &b1, &t1);
    snprintf(what, sizeof what, "PUNCH 100 on DRUM-S's KICK: its body x%.2f, its tail x%.2f", b1 / (b0 + 1e-9), t1 / (t0 + 1e-9));
    check(what, b1 > 1.25 * b0 && t1 < 1.15 * t0 && t1 > 0.85 * t0);
}
/* (beta44) EDIT > MORPH: a SAMPLER on a 440 Hz slot, TO a 880 Hz one: MORPH 0 the 440 alone; 100 XFADE the 880 alone;
 * 50 LAYER both; GRAIN and EXT take it too (the 880 there) */
static double mo_goe(const double *a, uint32_t n, double f)
{
    double s0 = 0, s1 = 0, s2, c = 2 * cos(2 * M_PI * f / FS);
    uint32_t i;
    for (i = 0; i < n; i++) { s2 = s1; s1 = s0; s0 = a[i] + c * s1 - s2; }
    return sqrt(s0 * s0 + s1 * s1 - c * s0 * s1) / n;
}
static void mo_run(uint32_t eng, int amt, int bl, double *f1, double *f2)
{
    static int32_t o[2 * CTL];
    static uint8_t d1[32768], d2[32768];
    static double a[FS / 4u];
    uint32_t b, i, n = 0;
    tracks_init(); smp_init();
    for (i = 0; i < sizeof d1; i++) {
        d1[i] = ulaw_enc((int32_t)(16000.0 * sin(2 * M_PI * 440.0 * i / FS)));
        d2[i] = ulaw_enc((int32_t)(16000.0 * sin(2 * M_PI * 880.0 * i / FS)));
    }
    smp[15].d = d1; smp[15].fr = sizeof d1; smp[15].sh = 0; smp[15].fmt = SMP_ULAW; smp[15].user = 0; smp[15].root = 69;
    smp[14].d = d2; smp[14].fr = sizeof d2; smp[14].sh = 0; smp[14].fmt = SMP_ULAW; smp[14].user = 0; smp[14].root = 69;
    preset(&trk[0], eng, 0);
    trk[0].p[P_E0] = 15;
    if (eng == ENGI_SAMPLE) trk[0].p[P_E3] = 2;
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    mo_v[0][0] = (int16_t)amt; mo_v[0][1] = 14; mo_v[0][2] = (int16_t)bl; mo_v[0][3] = 0;
    trk_note_on(&trk[0], 69, 110);
    for (b = 0; b < FS / 2u / CTL; b++) {
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++)
            if (n >= FS / 4u && n < FS / 2u) a[n - FS / 4u] = (o[2 * i] + o[2 * i + 1]) / 65536.0;
    }
    *f1 = mo_goe(a, FS / 4u, 440.0);
    *f2 = mo_goe(a, FS / 4u, 880.0);
    memset(mo_v, 0, sizeof mo_v);
    silence();
}
static void test_morph(void)
{
    char what[200];
    double a0, b0, a1, b1, a2, b2, ga, gb;
    mo_run(ENGI_SAMPLE, 0, 0, &a0, &b0);
    mo_run(ENGI_SAMPLE, 100, 0, &a1, &b1);
    mo_run(ENGI_SAMPLE, 50, 1, &a2, &b2);
    mo_run(ENGI_GRAIN, 100, 0, &ga, &gb);
    snprintf(what, sizeof what, "MORPH: 0 440 %.4f 880 %.4f; XFADE 100 440 %.4f 880 %.4f; LAYER 50 %.4f %.4f; GRAIN XFADE %.4f %.4f",
             a0, b0, a1, b1, a2, b2, ga, gb);
    check(what, a0 > 10 * b0 && b1 > 10 * a1 && a2 > 0.3 * a0 && b2 > 0.2 * a0 && gb > 3 * ga);
}
/* (beta45, the owner: "siempre todos los knobs deben poder hacer algo") the knobs a mode used to leave doing nothing:
 * each one, at its two ends, two different sounds there (the distance between them over their level) */
#define AL_N (FS * 8u / 10u)
static double al_a[AL_N], al_b[AL_N];
static void al_run(uint32_t eng, uint32_t pi, const int16_t *ov, uint32_t nov, int alt, int altv, double *out)
{
    static int32_t o[2 * CTL];
    uint32_t b, i, n = 0, k;
    uint8_t n1 = eng == ENGI_DRUM ? 36 : 60, n2 = eng == ENGI_DRUM ? 38 : 67;
    tracks_init(); smp_init();
    preset(&trk[0], eng, pi);
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    for (k = 0; k < nov; k++) trk[0].p[ov[2 * k]] = ov[2 * k + 1];
    memset(ear_alt, 0, sizeof ear_alt);
    if (alt >= 0) ear_alt[0][alt] = (int16_t)altv;
    trk_note_on(&trk[0], n1, 110);
    for (b = 0; b < AL_N / CTL; b++) {
        if (n == FS / 5u / CTL * CTL) trk_note_on(&trk[0], n2, 100);
        if (n == FS * 45u / 100u / CTL * CTL) { trk_note_off(&trk[0], n1); trk_note_off(&trk[0], n2); }
        input_block(eng == ENGI_INPUT);
        mix_block(o, CTL);
        smp_tap(o, CTL);
        for (i = 0; i < CTL; i++, n++) out[n] = (o[2 * i] + 0.7 * o[2 * i + 1]) / 65536.0;
    }
    memset(ear_alt, 0, sizeof ear_alt);
    silence();
}
static double al_dist(void)
{
    double d = 0, e = 0;
    uint32_t i;
    for (i = 0; i < AL_N; i++) { d += (al_a[i] - al_b[i]) * (al_a[i] - al_b[i]); e += al_a[i] * al_a[i] + al_b[i] * al_b[i]; }
    return sqrt(d / (e / 2 + 1e-12));
}
/* (beta46) the SLICER's SEQ: a DRUM-S loop through it. GATE (CHOP, 2 a step: open a 1/32, shut the next) shut on the
 * grid (the second half of each 1/32 near silence, the first not); every factory pattern changes the sound, and every
 * modifier alone on a repeated step does; MIX 0 is the loop as it was; LEN and the project's block kept */
#define SQ_T (FS * 2u)
static double sq_a[SQ_T], sq_b[SQ_T];
static int16_t sq_dep = 127;                            /* (DEPTH: set after tracks_init, which puts the globals back) */
static void sq_run(int mode, double *out)
{
    static int32_t o[2 * CTL];
    uint32_t b, i, n = 0;
    tracks_init(); smp_init();
    preset(&trk[0], ENGI_DRUM, 0);
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    song.g[G_SLMODE] = (int16_t)mode;
    song.g[G_SLDEP] = sq_dep;
    slicer_reset();                                     /* (the step clock from here: step 0 at the first sample) */
    slicer_start();
    memset(&sq, 0, sizeof sq);
    sq.step = ~0u;
    for (b = 0; b < SQ_T / CTL; b++) {
        if (n % (FS / 8u) < CTL) { ev_off = (FS / 8u - n % (FS / 8u)) % (FS / 8u); trk_note_on(&trk[0], (n / (FS / 8u)) & 1u ? 42 : 36, 110); ev_off = 0; }
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) out[n] = (o[2 * i] + o[2 * i + 1]) / 65536.0;
    }
    song.g[G_SLMODE] = 0;
    silence();
}
static double sq_dist(void)
{
    double d = 0, e = 0;
    uint32_t i;
    for (i = FS / 4u; i < SQ_T; i++) { d += (sq_a[i] - sq_b[i]) * (sq_a[i] - sq_b[i]); e += sq_a[i] * sq_a[i] + sq_b[i] * sq_b[i]; }
    return sqrt(d / (e / 2 + 1e-12));
}
static void test_seq(void)
{
    char what[300];
    uint32_t k, j, st = FS * 60u / 120u / 4u, worst = 0;
    double open = 0, shut = 0, dmin = 9, mmin = 9, mix0;
    int16_t keep[SQ_N][5], kl;
    sq_run(0, sq_a);
    sq_load(5);                                         /* GATE: CHOP 2 a step on steps 1..12 */
    sq_run(SLM_SEQ, sq_b);
    for (k = 2; k < 12; k++)                            /* (steps 2..11 of the first bar: their two 1/32s) */
        for (j = 0; j < 2; j++) {
            uint32_t a = k * st + j * (st / 2u), i;
            for (i = 60; i < st / 4u - 60u; i++) open += sq_b[a + i] * sq_b[a + i];
            for (i = st / 4u + 4u; i < st / 2u - 4u; i++) shut += sq_b[a + i] * sq_b[a + i];
        }
    for (k = 0; k < SQ_PRE_N; k++) {
        double d;
        sq_load(k);
        sq_run(SLM_SEQ, sq_b);
        d = sq_dist();
        if (d < dmin) { dmin = d; worst = k; }
    }
    sq_load(0);
    for (k = 1; k < SQM_N; k++) {                       /* each modifier alone on steps of 4 repeats (CHOP: none) */
        double d;
        memset(sq_v, 0, sizeof sq_v);
        for (j = 0; j < SQ_N; j++) { sq_v[j][0] = k == SQM_CHOP ? 1 : 3; sq_v[j][1] = (int16_t)k; }
        sq_run(SLM_SEQ, sq_b);
        memset(sq_v, 0, sizeof sq_v);
        for (j = 0; j < SQ_N; j++) sq_v[j][0] = k == SQM_CHOP ? 0 : 3;
        sq_run(SLM_SEQ, sq_a);
        d = sq_dist();
        if (d < mmin) { mmin = d; worst = 100u + k; }
    }
    sq_run(0, sq_a);
    sq_load(7);
    sq_dep = 0;
    sq_run(SLM_SEQ, sq_b);
    sq_dep = 127;
    mix0 = sq_dist();
    sq_load(4);
    sq_len = 7;
    memcpy(keep, sq_v, sizeof keep);
    kl = sq_len;
    {   /* (as project.c keeps it: LEN, then the steps; read back by sq_put) */
        uint8_t blk[1u + SQ_N * 5u];
        blk[0] = (uint8_t)sq_len;
        for (k = 0; k < SQ_N * 5u; k++) blk[1u + k] = (uint8_t)sq_v[k / 5u][k % 5u];
        sq_load(0);
        sq_put(blk);
    }
    snprintf(what, sizeof what, "SLICER SEQ: GATE shut %.5f of open %.5f; patterns differ >= %.3f, modifiers >= %.3f (worst %u); MIX 0 %.5f; LEN %d kept",
             shut, open, dmin, mmin, worst, mix0, sq_len);
    check(what, shut < open * 0.01 && open > 0 && dmin > 0.15 && mmin > 0.05 && mix0 < 0.1 && sq_len == kl &&
                !memcmp(keep, sq_v, sizeof keep));
    sq_load(0);
}
static void test_alive(void)
{
    static const struct { const char *what; uint32_t eng, pi; int16_t ov[6]; uint32_t nov; int16_t id, lo, hi; int alt; } AL[] = {
        {"SAMPLER GATE: SLICES' knob (CYCLE)", ENGI_SAMPLE, 0, {P_E3, 1}, 1, -1, 0, 0, 0},
        {"SAMPLER ONE: XFADE's knob (FADE)", ENGI_SAMPLE, 4, {P_E3, 0}, 1, P_MORPH, 0, 127, -1},
        {"SAMPLER REV: STRETCH", ENGI_SAMPLE, 0, {P_E3, 4}, 1, P_DXIMG, 0, 63, -1},
        {"SAMPLER PING: SHIFT", ENGI_SAMPLE, 0, {P_E3, 3}, 1, P_LN7, 0, 12, -1},
        {"GRAIN on a slot: FEEDBACK", ENGI_GRAIN, 0, {0}, 0, P_LN7, 127, 0, -1},
        {"GRAIN CLOUD: FORMANT", ENGI_GRAIN, 0, {0}, 0, P_ED_PIT, 0, 12, -1},
        {"GRAIN OSC: DENSITY's knob (SKIP)", ENGI_GRAIN, 7, {0}, 0, -1, 0, 70, 1},
        {"EXT THRU OFF: GAIN", ENGI_INPUT, 0, {P_E0, 0}, 1, P_E1, 20, 127, -1},
        {"EXT THRU OFF: WIDTH", ENGI_INPUT, 0, {P_E0, 0, P_E1, 96}, 2, P_E3, 0, 127, -1},
    };
    uint32_t k;
    for (k = 0; k < sizeof AL / sizeof AL[0]; k++) {
        char what[160];
        int16_t ov[8];
        double d;
        uint32_t n = AL[k].nov;
        memcpy(ov, AL[k].ov, sizeof AL[k].ov);
        if (AL[k].id >= 0) { ov[2 * n] = AL[k].id; ov[2 * n + 1] = AL[k].lo; }
        al_run(AL[k].eng, AL[k].pi, ov, n + (AL[k].id >= 0), AL[k].alt, AL[k].alt == 0 ? 0 : AL[k].lo, al_a);
        if (AL[k].id >= 0) ov[2 * n + 1] = AL[k].hi;
        al_run(AL[k].eng, AL[k].pi, ov, n + (AL[k].id >= 0), AL[k].alt, AL[k].alt == 0 ? 3 : AL[k].hi, al_b);
        d = al_dist();
        snprintf(what, sizeof what, "%s does something (its ends %.3f apart)", AL[k].what, d);
        check(what, d > 0.08);
    }
}
/* (beta36) EDIT > SOUND on DRUM-S: each sound its own LEVEL (KICK at -100 %: silent, the SNARE as it was), SLOT (the
 * KICK's lane playing slot 2: the SNARE's sound) and TUNE (an octave up: the KICK's hit half as long) */
static double dl_run(uint32_t note, uint32_t ms, double *len)
{
    static int32_t o[2 * CTL];
    uint32_t b, i, n = 0, last = 0;
    double e = 0;
    preset(&trk[0], ENGI_DRUM, 0);
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    trk_note_on(&trk[0], note, 120);
    for (b = 0; b < FS * ms / 1000u / CTL; b++) {
        input_block(0);
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, n++) {
            double y = (o[2 * i] + o[2 * i + 1]) / 65536.0;
            e += y * y;
            if (fabs(y) > 0.002) last = n;
        }
    }
    if (len) *len = last / (double)FS;
    silence();
    return sqrt(e / n);
}
static void test_dlane(void)
{
    char what[240];
    double k0, k1, s0, s1, ks, sn, l0, l1;
    tracks_init(); smp_init();
    memset(ds_le, 0, sizeof ds_le);
    k0 = dl_run(36, 400, &l0); s0 = dl_run(38, 400, 0);
    ds_le[0][DV_KICK][DL_LVL] = -64;
    k1 = dl_run(36, 400, 0); s1 = dl_run(38, 400, 0);
    ds_le[0][DV_KICK][DL_LVL] = 0;
    ds_le[0][DV_KICK][DL_SLOT] = 2;
    ks = dl_run(36, 400, 0); sn = s0;
    ds_le[0][DV_KICK][DL_SLOT] = 0;
    ds_le[0][DV_KICK][DL_TUNE] = 12;
    dl_run(36, 400, &l1);
    memset(ds_le, 0, sizeof ds_le);
    snprintf(what, sizeof what, "SOUND: KICK LEVEL -100 %% %.4f (was %.4f), the SNARE %.4f (%.4f); KICK SLOT 2 %.4f (the "
             "SNARE %.4f); TUNE +12 %.2f s (%.2f s)", k1, k0, s1, s0, ks, sn, l1, l0);
    check(what, k1 < k0 * 0.01 && fabs(s1 - s0) < s0 * 0.06 && fabs(ks - sn) < sn * 0.08 && l1 < l0 * 0.7);
}
static void test_sshape(void)
{
    char what[200];
    sshape_t a = sshape_run(0, 0, 0), s = sshape_run(63, 0, 0), q = sshape_run(-64, 0, 0), u = sshape_run(0, 12, 0),
             d = sshape_run(0, -12, 0), c1 = sshape_run(0, 0, 63), c2 = sshape_run(0, 0, -64);
    snprintf(what, sizeof what, "SAMPLER STRETCH 63 / -64: the note longer / shorter (%u -> %u / %u blocks), its pitch kept (zc %u, %u)", a.len, s.len, q.len, a.zc, s.zc);
    check(what, s.len >= a.len * 3u && q.len * 2u < a.len && s.zc * 10u > a.zc * 8u && s.zc * 10u < a.zc * 12u);
    snprintf(what, sizeof what, "SAMPLER SHIFT +12 / -12: the pitch up / down (zc %u -> %u / %u), the length kept (%u, %u)", a.zc, u.zc, d.zc, a.len, u.len);
    check(what, u.zc * 10u > a.zc * 15u && d.zc * 10u < a.zc * 7u && u.len * 10u >= a.len * 8u && u.len * 10u <= a.len * 12u);
    snprintf(what, sizeof what, "SAMPLER CONTRAST: the tail over the attack x%.3f -> x%.3f (63), x%.3f (-64)", a.tail / a.att, c1.tail / c1.att, c2.tail / c2.att);
    check(what, c1.tail / c1.att < 0.7 * a.tail / a.att && c2.tail / c2.att > 1.3 * a.tail / a.att);
    {   /* an old project: 127 in the three (no knob there then): read back as 0 */
        track_t t0;
        memset(&t0, 0, sizeof t0);
        t0.p[EAR_X[SX_STRETCH]] = t0.p[EAR_X[SX_SHIFT]] = t0.p[EAR_X[SX_CONTR]] = 127;
        t0.p[EAR_X[SX_XFADE]] = 127;
        ear_fit_x(&t0, ENGINES[ENGI_SAMPLE]);
        check("SAMPLER: an old project's 127 in STRETCH, SHIFT, CONTRAST read back as 0 (XFADE's 127 kept)",
              !t0.p[EAR_X[SX_STRETCH]] && !t0.p[EAR_X[SX_SHIFT]] && !t0.p[EAR_X[SX_CONTR]] && t0.p[EAR_X[SX_XFADE]] == 127);
    }
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : 0;
    static const uint8_t KIT[4] = {36, 38, 42, 46}, CHORD[3] = {48, 55, 60}, ONE[1] = {60}, TWO[2] = {57, 64};
    test_codec();
    test_engine(dir, ENGI_DRUM, KIT, 4, 10, 0);
    test_engine(dir, ENGI_SAMPLE, CHORD, 3, 2u * FS / CTL, 0);
    test_engine(dir, ENGI_GRAIN, TWO, 2, 2u * FS / CTL, 1);   /* (the input: LIVE's) */
    test_engine(dir, ENGI_INPUT, ONE, 1, 2u * FS / CTL, 1);
    test_rec();
    test_bank();
    test_song();
    test_shape();
    test_shape2();
    test_osc();
    test_reverb();
    test_ebank();
    test_chop();
    test_mst();
    test_rec_trk();
    test_sshape();
    test_fmfb();
    test_env_modes();
    test_duck();
    test_punch();
    test_morph();
    test_alive();
    test_seq();
    test_dlane();
    if (getenv("SPEC_DUMP"))
        spec_dump(getenv("SPEC_DUMP"));
    printf("ear: %s\n", bad ? "FAILED" : "all ok");
    return bad != 0;
}
