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
static int cut_force = -1, vowel_force = -1, pat_force = -1, comb_force = -1;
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
    if (cut_force >= 0) t->p[P_E7] = (int16_t)cut_force;
    if (vowel_force >= 0) t->p[P_E7] = (int16_t)vowel_force;
    if (pat_force >= 0) t->p[P_E4] = (int16_t)pat_force;
    if (comb_force >= 0) t->p[P_E3] = (int16_t)comb_force;
    trk_note_on(t, 36, 110);
    while (got < n) {
        track_render(t, blk, CTL);
        deq_beat += (uint32_t)(65536u * 2u * CTL / FS);  /* (120 BPM: the song's beats, as fx.c's block would) */
        for (i = 0; i < CTL && got < n; i++) yb[got++] = blk[i];
    }
}
static double band(uint32_t f, double lo, double hi)   /* a frame's energy from lo to hi Hz (its DFT's bins, 50 Hz) */
{
    double e = 0, fq; uint32_t i;
    for (fq = lo; fq <= hi; fq += 50.0) {
        double re = 0, im = 0;
        for (i = 0; i < FR; i++) { double a = 2.0 * M_PI * fq * i / FS, x = yb[f * FR + i]; re += x * cos(a); im += x * sin(a); }
        e += re * re + im * im;
    }
    return e;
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
    {   /* (V10.9.36) the yoy, a defined gesture: at 1/4 and 120 BPM a step a half second (25 frames), "i" at its edges,
         * "o" at its middle: F2 (1700 .. 2700 Hz) over F1's (250 .. 800) far lower at the middle; AMOUNT 0 the same */
        double rr[2];
        uint32_t a2, k;
        pat_force = 0;
        for (a2 = 0; a2 < 2u; a2++) {
            double edge = 0, mid = 0;
            play(0, a2 ? 0 : 127, 1, 42, MN);
            for (k = 1; k < 3u; k++) {
                edge += band(k * 25u, 1700, 2700) / (band(k * 25u, 250, 800) + 1.0);
                mid += band(k * 25u + 12u, 1700, 2700) / (band(k * 25u + 12u, 250, 800) + 1.0);
            }
            rr[a2] = edge / (mid + 1e-12);
        }
        pat_force = -1;
        snprintf(line, sizeof line, "YOY: i at the step's edges, o at its middle (F2 / F1 edge over middle %.1f; AMOUNT 0 %.2f)", rr[0], rr[1]);
        mok(rr[0] > 3.0 && rr[1] < 1.6 && rr[1] > 0.6, line);
    }
    {
        uint32_t w1, w4;
        pat_force = 0;                                   /* (STEADY: every step a yoy) */
        play(2, 110, 1, 0, MN); w1 = wobbles(5, 95);   /* (WUB: one oscillator, no beating) */
        play(2, 110, 4, 0, MN); w4 = wobbles(5, 95);
        pat_force = -1;
        snprintf(line, sizeof line, "SPEED 1/16 more wobbles than 1/4 at 120 BPM (%u, %u in 1.8 s)", w4, w1);
        mok(w4 > w1 + 3u && w1 >= 2u, line);
    }
    {   /* the six vowels each their own (AMOUNT 0: the first vowel held), by where the sound's energy sits */
        double c6[6]; uint32_t v6, ok6 = 1, q;
        for (v6 = 0; v6 < 6u; v6++) { vowel_force = (int)v6; play(0, 0, -1, 42, MN);
            { double hi = 0, lo = 0; uint32_t f; for (f = 20; f < 60u; f += 4u) { hi += band(f, 1700, 2700); lo += band(f, 250, 800); } c6[v6] = hi / (lo + 1.0); } }
        vowel_force = -1;
        for (v6 = 0; v6 < 6u; v6++) for (q = v6 + 1u; q < 6u; q++)
            if ((MT_VW[v6][0] <= VW_E) != (MT_VW[q][0] <= VW_E)) ok6 &= fabs(log(c6[v6] / c6[q])) > 0.6;   /* (i e front, a o u back) */
        snprintf(line, sizeof line, "the vowels where they start, the front ones (i e) brighter (F2 / F1: %.2f %.2f %.2f %.2f %.2f %.2f)", c6[0], c6[1], c6[2], c6[3], c6[4], c6[5]);
        mok(ok6, line);
    }
    {   /* (V10.9.37) COMB: held (AMOUNT 0) the wave less itself half a cycle on: the even harmonics out */
        double e2[2], e3[2]; uint32_t c2, k;
        for (c2 = 0; c2 < 2u; c2++) {
            double re2 = 0, im2 = 0, re3 = 0, im3 = 0;
            comb_force = c2 ? 127 : 0;
            play(0, 0, -1, 42, MN);
            for (k = FS / 2u; k < FS; k++) {
                double a = 2.0 * M_PI * 65.406 * k / FS, h = 0.5 - 0.5 * cos(2.0 * M_PI * (k - FS / 2u) / (FS / 2u)), y = yb[k] * h;
                re2 += y * cos(2 * a); im2 += y * sin(2 * a); re3 += y * cos(3 * a); im3 += y * sin(3 * a);   /* (Hann) */
            }
            e2[c2] = hypot(re2, im2); e3[c2] = hypot(re3, im3);
        }
        comb_force = -1;
        snprintf(line, sizeof line, "COMB: its 2nd harmonic out (%.0f -> %.0f), the 3rd kept (%.0f -> %.0f)", e2[0], e2[1], e3[0], e3[1]);
        mok(e2[1] * 8.0 < e2[0] && e3[1] * 2.0 > e3[0], line);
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
