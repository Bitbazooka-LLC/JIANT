/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (the CI: .github/workflows/mutant-candidate.yml runs it before the build) */
/* (V10.9.31b: and WHEEL's BARS 16..19, the spectra) */
/* (V10.9.31) MUTANT LITE (src/eng_mutant.c, engine 13) through the whole chain (a part's note, mix_block):
 *   each preset sounds, never stuck at full scale; AMOUNT moves the level on the wobble (its frames' loudest over its
 *   quietest: far more with AMOUNT than without); SPEED faster: more wobbles a second; the four waves each their own;
 *   (the stores: tests/mutant_store_test.c) */
#define main hostsim_main
#include "hostsim.c"
#undef main

static int bad;
static void mok(int c, const char *w) { printf("mutant: %-96s %s\n", w, c ? "ok" : "FAIL"); bad += !c; }
#define MN (FS * 2u)
#define FR 882u                                          /* (20 ms frames) */
static int32_t yb[MN];
static int cut_force = -1;
static void play(uint32_t pi, int amount, int speed, int wave, uint32_t n)   /* (-1: the preset's) */
{
    static int32_t blk[CTL];
    uint32_t got = 0, i;
    track_t *t = &trk[0];
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    host_preset(t, ENGI_MUTANT, pi);
    t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
    if (amount >= 0) t->p[P_E6] = (int16_t)amount;
    if (speed >= 0) t->p[P_E5] = (int16_t)speed;
    if (wave >= 0) t->p[P_E0] = (int16_t)wave;
    if (amount == 0) t->p[P_E7] = 100;                  /* (no wobble: the low pass open, the waves heard) */
    if (cut_force >= 0) t->p[P_E7] = (int16_t)cut_force;
    trk_note_on(t, 36, 110);
    while (got < n) {
        track_render(t, blk, CTL);
        deq_beat += (uint32_t)(65536u * 2u * CTL / FS);  /* (120 BPM: the song's beats, as fx.c's block would) */
        for (i = 0; i < CTL && got < n; i++) yb[got++] = blk[i];
    }
}
static double frms(uint32_t f)   /* a frame's brightness: its first difference's RMS (the low pass's opening, not the sub) */
{ double e = 0; uint32_t i; for (i = f * FR + 1u; i < (f + 1u) * FR; i++) { double d = (double)yb[i] - yb[i - 1]; e += d * d; } return sqrt(e / FR); }
static double depth(uint32_t from, uint32_t to) { double mx = 0, mn = 1e30; uint32_t f; for (f = from; f < to; f++) { double r = frms(f); if (r > mx) mx = r; if (r < mn) mn = r; } return mx / (mn + 1.0); }
static uint32_t wobbles(uint32_t from, uint32_t to)     /* the frames' RMS crossing its mean, up: a wobble each */
{
    double m = 0; uint32_t f, c = 0; int up = 0;
    for (f = from; f < to; f++) m += frms(f);
    m /= (double)(to - from);
    for (f = from; f < to; f++) { int u = frms(f) > m; c += u && !up; up = u; }
    return c;
}
static double cen(void)                                  /* the brightness over the second half second */
{
    double e = 0, r = 0; uint32_t i;
    for (i = FS / 2u; i < FS; i++) { double d = (double)yb[i] - yb[i - 1]; e += d * d; r += (double)yb[i] * yb[i]; }
    return 1000.0 * sqrt(e / (r + 1.0));
}
int main(void)
{
    uint32_t i, pk;
    char line[160];
    double d1, d0, c[4];
    setvbuf(stdout, NULL, _IONBF, 0);
    for (i = 0; i < ENG_MUTANT.npresets; i++) {
        double r = 0;
        play(i, -1, -1, -1, MN);
        for (pk = 0, r = 0; pk < MN; pk++) r += (double)yb[pk] * yb[pk];
        r = sqrt(r / MN);
        { int32_t mx = 0; uint32_t k; for (k = 0; k < MN; k++) if (yb[k] > mx || -yb[k] > mx) mx = yb[k] < 0 ? -yb[k] : yb[k]; pk = (uint32_t)mx; }
        snprintf(line, sizeof line, "%s sounds (RMS %.0f, peak %u)", ENG_MUTANT.presets[i].name, r, pk);
        mok(r > 300.0, line);
    }
    play(2, 110, 1, 30, MN); d1 = depth(10, 95);   /* (GROWL's drive on a SAW: the harmonics it opens on) */
    play(2, 0, 1, 30, MN); d0 = depth(10, 95);
    snprintf(line, sizeof line, "AMOUNT opens the low pass on the wobble (brightest / darkest frame %.1f, at 0 %.1f)", d1, d0);
    mok(d1 > 2.0 * d0 && d1 > 2.5, line);
    {
        uint32_t w1, w4;
        play(2, 110, 1, 30, MN); w1 = wobbles(5, 95);
        play(2, 110, 4, 30, MN); w4 = wobbles(5, 95);
        snprintf(line, sizeof line, "SPEED 1/16 more wobbles than 1/4 at 120 BPM (%u, %u in 1.8 s)", w4, w1);
        mok(w4 > w1 + 3u && w1 >= 2u, line);
    }
    for (i = 0; i < 4u; i++) { play(0, 0, -1, (int)(i * 127u / 3u), MN); c[i] = cen(); }   /* (AMOUNT 0: CUT alone) */
    snprintf(line, sizeof line, "the four waves each their own, WUB the darkest (brightness %.0f %.0f %.0f %.0f)", c[0], c[1], c[2], c[3]);
    mok(c[0] + 10 < c[1] && fabs(c[1] - c[2]) >= 1.5 && fabs(c[1] - c[3]) >= 1.5 && fabs(c[2] - c[3]) >= 1.5, line);   /* (WUB the dark one) */
    {   /* (V10.9.33) the wobble moves the timbre with the low pass wide open: a frame's brightness against its own level */
        double tv[2];
        uint32_t a2, f;
        cut_force = 127;
        for (a2 = 0; a2 < 2u; a2++) {
            double mx = 0, mn = 1e30;
            play(0, a2 ? 127 : 1, 1, 0, MN);
            for (f = 10; f < 95u; f++) {
                double e = 0, r = 0; uint32_t k;
                for (k = f * FR + 1u; k < (f + 1u) * FR; k++) { double dd = (double)yb[k] - yb[k - 1]; e += dd * dd; r += (double)yb[k] * yb[k]; }
                e = sqrt(e / (r + 1.0));
                if (e > mx) mx = e; if (e < mn) mn = e;
            }
            tv[a2] = mx / (mn + 1e-9);
        }
        cut_force = -1;
        snprintf(line, sizeof line, "WUB, the low pass open: AMOUNT moves the timbre on the wobble (brightest / darkest %.2f, AMOUNT 1 %.2f)", tv[1], tv[0]);
        mok(tv[1] > 1.6 && tv[1] > tv[0] * 1.4, line);
    }
    {   /* (V10.9.31) WHEEL's spectra: BARS 16 HARM (every harmonic), 17 ODD (the odd ones only) */
        double h2[2], h3[2];
        uint32_t s2;
        for (s2 = 0; s2 < 2u; s2++) {
            static int32_t blk[CTL];
            uint32_t got = 0, k;
            track_t *t = &trk[0];
            double re2 = 0, im2 = 0, re3 = 0, im3 = 0;
            memset(trk, 0, sizeof trk);
            host_tracks_init();
            host_preset(t, ENGI_WHEEL, 0);
            t->p[P_E0] = (int16_t)(16 + s2); t->p[P_E4] = 0; t->p[P_E5] = 0; t->p[P_E6] = 0; t->p[P_E7] = 0;
            t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
            trk_note_on(t, 57, 100);
            while (got < FS / 2u) { track_render(t, blk, CTL); for (k = 0; k < CTL && got < FS / 2u; k++) yb[got++] = blk[k]; }
            for (k = FS / 4u; k < FS / 2u; k++) {         /* (the second quarter second: 440 and 660 Hz, the 2nd and 3rd) */
                double a = 2.0 * M_PI * (double)k / FS;
                re2 += yb[k] * cos(a * 440.0); im2 += yb[k] * sin(a * 440.0);
                re3 += yb[k] * cos(a * 660.0); im3 += yb[k] * sin(a * 660.0);
            }
            h2[s2] = sqrt(re2 * re2 + im2 * im2); h3[s2] = sqrt(re3 * re3 + im3 * im3);
        }
        snprintf(line, sizeof line, "WHEEL BARS HARM: its 2nd harmonic (%.0f); ODD: none (%.0f), its 3rd (%.0f)", h2[0], h2[1], h3[1]);
        mok(h2[0] > 20.0 * h2[1] + 1.0 && h3[1] > 20.0 * h2[1] + 1.0, line);
    }
    printf(bad ? "mutant: %d FAILED\n" : "mutant: all passed\n", bad);
    return bad != 0;
}
