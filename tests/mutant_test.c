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
static int cut_force = -1, vowel_force = -1, pat_force = -1, comb_force = -1, drive_force = -1;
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
    if (drive_force >= 0) t->p[P_E2] = (int16_t)drive_force;
    trk_note_on(t, 36, 110);
    while (got < n) {
        track_render(t, blk, CTL);
        deq_beat += (uint32_t)(65536u * 2u * CTL / FS);  /* (120 BPM: the song's beats, as fx.c's block would) */
        for (i = 0; i < CTL && got < n; i++) yb[got++] = blk[i];
    }
}
static double frms(uint32_t f);
static uint32_t period(uint32_t from, uint32_t to)       /* the frames' brightness's period (its autocorrelation's peak, 4 .. 40) */
{
    double b[128], m = 0, best = -1e30; uint32_t f, l, n = to - from, bl = 0;
    for (f = 0; f < n; f++) { b[f] = frms(from + f); m += b[f]; }
    m /= n;
    double cs[41];
    for (l = 4; l <= 40u; l++) { double c = 0; for (f = 0; f + l < n; f++) c += (b[f] - m) * (b[f + l] - m); cs[l] = c / (double)(n - l); if (cs[l] > best) best = cs[l], bl = l; }
    for (l = 4; l < bl; l++)                             /* (the first lag nearly as high: the period, not a multiple) */
        if (cs[l] > 0.6 * best && cs[l] >= cs[l - 1] && cs[l] >= cs[l + 1]) return l;
    return bl;
}
static double band(uint32_t f, double lo, double hi)   /* a frame's energy from lo to hi Hz (its DFT's bins, 50 Hz) */
{
    double e = 0, fq; uint32_t i;
    for (fq = lo; fq <= hi; fq += 50.0) {
        double re = 0, im = 0;
        for (i = 0; i < FR; i++) { double a = 2.0 * M_PI * fq * i / FS, x = yb[f * FR + i] * (0.5 - 0.5 * cos(2.0 * M_PI * i / FR)); re += x * cos(a); im += x * sin(a); }   /* (Hann) */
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
    {   /* (V10.9.38) the yoy, a defined gesture: at 1/4 and 120 BPM a step a half second (25 frames), one vowel at its
         * edges, the other at its middle: the spectrum (third octaves 250 Hz .. 4 kHz, dB) far apart between them at
         * AMOUNT 127, near at AMOUNT 0 (through both drives the vowel shows as where the energy is, not one band) */
        double rr[2];
        uint32_t a2, k, bnd;
        pat_force = 0;
        for (a2 = 0; a2 < 2u; a2++) {
            double dd = 0;
            play(0, a2 ? 0 : 127, 1, 85, MN);            /* (GROWL: one oscillator, no twin beating) */
            for (k = 1; k < 3u; k++)
                for (bnd = 0; bnd < 12u; bnd++) {
                    double lo = 250.0 * pow(2.0, bnd / 3.0), hi = lo * 1.26;
                    dd += fabs(10.0 * log10((band(k * 25u + 22u, lo, hi) + 1.0) / (band(k * 25u + 12u, lo, hi) + 1.0)));   /* (V10.9.43: the step's end, past its front) */
                }
            rr[a2] = dd / 24.0;
        }
        pat_force = -1;
        snprintf(line, sizeof line, "YOY: the step's edge and middle apart (%.1f dB a band; AMOUNT 0 %.1f dB)", rr[0], rr[1]);
        mok(rr[0] > 4.5 && rr[0] > 3.0 * rr[1], line);
    }
    {
        uint32_t w1, w4;
        pat_force = 0;                                   /* (STEADY: every step a yoy) */
        play(2, 110, 1, 0, MN); w1 = period(5, 95);   /* (V10.9.43: the brightness's period, autocorrelation, frames) */
        play(2, 110, 4, 0, MN); w4 = period(5, 95);
        pat_force = -1;
        snprintf(line, sizeof line, "SPEED: 1/4 a step every %u frames (25 at 120 BPM), 1/16 every %u (6)", w1, w4);
        mok(w1 >= 22u && w1 <= 28u && w4 >= 5u && w4 <= 8u, line);
    }
    {   /* the vowels each their own: AMOUNT 0 (the first vowel held), the spectra of the four starts (i e u o) apart */
        static const uint8_t ST[4] = {0, 4, 2, 3};      /* (YOY 1.6 kHz, YEA 2.0, WOW 0.7, OI 2.5: their peaks held) */
        double sp4[4][12], mn = 1e9; uint32_t v6, q, bnd, f;
        for (v6 = 0; v6 < 4u; v6++) {
            vowel_force = ST[v6]; play(0, 0, -1, 42, MN);
            for (bnd = 0; bnd < 12u; bnd++) { double lo = 250.0 * pow(2.0, bnd / 3.0), e = 0; for (f = 20; f < 60u; f += 8u) e += band(f, lo, lo * 1.26); sp4[v6][bnd] = 10.0 * log10(e + 1.0); }
        }
        vowel_force = -1;
        for (v6 = 0; v6 < 4u; v6++) for (q = v6 + 1u; q < 4u; q++) {
            double dd = 0; for (bnd = 0; bnd < 12u; bnd++) dd += fabs(sp4[v6][bnd] - sp4[q][bnd]);
            if (dd / 12.0 < mn) mn = dd / 12.0;
        }
        snprintf(line, sizeof line, "the vowels each their own spectrum, held (the nearest two %.1f dB a band apart)", mn);
        mok(mn > 1.5, line);
    }
    {   /* (V10.9.45) ATTACK: T a consonant, a noise burst at the note's start (its first 10 ms brighter than OFF's) */
        double h[2]; uint32_t a2, k;
        for (a2 = 0; a2 < 2u; a2++) {
            double e = 0;
            comb_force = a2 ? 1 : 0;                     /* (P_E3: ATTACK, OFF / T) */
            play(0, 0, -1, 0, MN);
            for (k = 1; k < FS / 100u; k++) { double dd = (double)yb[k] - yb[k - 1]; e += dd * dd; }
            h[a2] = e;
        }
        comb_force = -1;
        snprintf(line, sizeof line, "ATTACK T: the note's first 10 ms brighter (%.3g, OFF %.3g)", h[1], h[0]);
        mok(h[1] > 1.5 * h[0], line);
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
    {   /* (V10.9.50, BYTE's MUTANT V10) the six waves, PATTERN's four shapes, VOWEL's four new: each its own sound */
        static int32_t ref[MN / 4];
        uint32_t w, q, k, ok = 1;
        double dd[8];
        int ws[2] = {102, 127};                           /* (FM 3:1, DROP: WAVE over six) */
        for (w = 0; w < 2u; w++) {
            play(0, 127, -1, 76, MN / 4); memcpy(ref, yb, sizeof ref);   /* (SQUARE) */
            play(0, 127, -1, ws[w], MN / 4);
            dd[w] = 0; for (k = 0; k < MN / 4; k++) dd[w] += fabs((double)yb[k] - ref[k]);
            ok &= dd[w] > 1e6;
        }
        snprintf(line, sizeof line, "V10.9.50 MUTANT WAVE FM 3:1 and DROP sound their own (%.0f %.0f)", dd[0], dd[1]);
        mok(ok, line);
        ok = 1;
        for (q = 4; q < 8u; q++) {
            pat_force = 0; play(0, 127, 2, -1, MN / 4); memcpy(ref, yb, sizeof ref);
            pat_force = (int)q; play(0, 127, 2, -1, MN / 4);
            dd[q - 4] = 0; for (k = 0; k < MN / 4; k++) dd[q - 4] += fabs((double)yb[k] - ref[k]);
            ok &= dd[q - 4] > 1e6;
        }
        pat_force = -1;
        snprintf(line, sizeof line, "V10.9.50 MUTANT PATTERN WOW YOYO STUTTER RISE each its gesture (%.0f %.0f %.0f %.0f)", dd[0], dd[1], dd[2], dd[3]);
        mok(ok, line);
        ok = 1;
        for (q = 10; q < 14u; q++) {
            vowel_force = 0; play(0, 127, 2, -1, MN / 4); memcpy(ref, yb, sizeof ref);
            vowel_force = (int)q; play(0, 127, 2, -1, MN / 4);
            dd[q - 10] = 0; for (k = 0; k < MN / 4; k++) dd[q - 10] += fabs((double)yb[k] - ref[k]);
            ok &= dd[q - 10] > 1e6;
        }
        vowel_force = -1;
        snprintf(line, sizeof line, "V10.9.50 MUTANT VOWEL YER WAE IHA UHI each its mouth (%.0f %.0f %.0f %.0f)", dd[0], dd[1], dd[2], dd[3]);
        mok(ok, line);
    }
    printf(bad ? "mutant: %d FAILED\n" : "mutant: all passed\n", bad);
    return bad != 0;
}
