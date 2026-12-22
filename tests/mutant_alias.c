/* SPDX-License-Identifier: GPL-3.0-only
 * (V10.9.59, the owner: "un usuario dice que mutant suena horrible") MUTANT's presets measured, each held still
 * (AMOUNT 0) and moving (its own): the energy off the note's harmonics (aliasing, the hold's images, the crush) and
 * over 6 kHz, in dB under the whole; with WAVDIR set, each preset's 2 s as a WAV to hear.
 *   tests/mutant_alias [WAVDIR] */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <math.h>

#define AN (FS * 2u)
static int32_t ab[AN];
static void aplay(uint32_t pi, int amount, int note)
{
    static int32_t blk[CTL];
    uint32_t got = 0, i;
    track_t *t = &trk[0];
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    host_preset(t, ENGI_MUTANT, pi);
    t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
    if (amount >= 0) t->p[P_E6] = (int16_t)amount, t->p[P_E4] = 0;   /* (still: no gesture, no chop: STEADY) */
    if (getenv("MA_DRIVE")) t->p[P_E2] = (int16_t)atoi(getenv("MA_DRIVE"));
    if (getenv("MA_MORPH")) t->p[P_E1] = (int16_t)atoi(getenv("MA_MORPH"));
    trk_note_on(t, note, 110);
    while (got < AN) {
        track_render(t, blk, CTL);
        deq_beat += (uint32_t)(65536u * 2u * CTL / FS);
        for (i = 0; i < CTL && got < AN; i++) ab[got++] = blk[i];
    }
}
/* 32768 samples of the second second (a Hann window, 1.35 Hz bins, an FFT), each bin harmonic (within 2 bins + 0.6 %
 * of k f0/2) or not */
#define NF 32768u
static void fft(double *re, double *im, uint32_t n)
{
    uint32_t i, j = 0, k, m;
    for (i = 1; i < n; i++) { uint32_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b;
        if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
    for (m = 2; m <= n; m <<= 1) {
        double a = -2 * M_PI / m, wr = cos(a), wi = sin(a);
        for (k = 0; k < n; k += m) { double cr = 1, ci = 0; uint32_t h;
            for (h = 0; h < m / 2; h++) { uint32_t p = k + h, q = p + m / 2;
                double tr = re[q] * cr - im[q] * ci, ti = re[q] * ci + im[q] * cr, t;
                re[q] = re[p] - tr; im[q] = im[p] - ti; re[p] += tr; im[p] += ti;
                t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } }
    }
}
static double lo_db, lm_db;
static void spec(double f0, double *off_db, double *hi_db, double *rms)
{
    static double re[NF], im[NF];
    uint32_t k, j, nb = NF / 2;
    double tot = 0, off = 0, hi = 0, s2 = 0, bw = (double)FS / NF, lo = 0, lm = 0;
    for (k = 0; k < NF; k++) { double x = ab[FS / 2 + k]; s2 += x * x; re[k] = x * (0.5 - 0.5 * cos(2 * M_PI * k / NF)); im[k] = 0; }
    *rms = sqrt(s2 / NF);
    fft(re, im, NF);
    for (j = (uint32_t)(20 / bw); j < nb; j++) {
        double fq = j * bw, kk = floor(fq / (f0 / 2) + 0.5), d = fabs(fq - kk * f0 / 2), pw = re[j] * re[j] + im[j] * im[j];
        tot += pw;
        if (d > 2 * bw + 0.006 * kk * f0 / 2) off += pw;
        if (fq > 6000) hi += pw;
        if (fq < 120) lo += pw; else if (fq < 500) lm += pw;
    }
    if (getenv("MA_PEAKS")) { uint32_t q, c = 0;
        for (q = 2; q < nb - 2 && c < 14; q++) { double a = re[q]*re[q]+im[q]*im[q];
            if (a > re[q-1]*re[q-1]+im[q-1]*im[q-1] && a >= re[q+1]*re[q+1]+im[q+1]*im[q+1] && 10*log10(a/tot) > -30) { printf("  %.1f Hz %.1f dB\n", q*bw, 10*log10(a/tot)); c++; } } }
    *off_db = 10 * log10(off / tot + 1e-12);
    *hi_db = 10 * log10(hi / tot + 1e-12);
    lo_db = 10 * log10(lo / tot + 1e-12); lm_db = 10 * log10(lm / tot + 1e-12);
}
static void wav(const char *dir, const char *name)
{
    char p[512]; FILE *f; uint32_t k, n = AN, b = n * 2u;
    snprintf(p, sizeof p, "%s/%s.wav", dir, name);
    if (!(f = fopen(p, "wb"))) return;
    fwrite("RIFF", 1, 4, f); k = 36u + b; fwrite(&k, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    k = 16; fwrite(&k, 4, 1, f); { uint16_t a = 1, c = 1; fwrite(&a, 2, 1, f); fwrite(&c, 2, 1, f); }
    k = FS; fwrite(&k, 4, 1, f); k = FS * 2u; fwrite(&k, 4, 1, f); { uint16_t a = 2, c = 16; fwrite(&a, 2, 1, f); fwrite(&c, 2, 1, f); }
    fwrite("data", 1, 4, f); fwrite(&b, 4, 1, f);
    for (k = 0; k < n; k++) { int32_t v = ab[k] >> 2; int16_t s = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); fwrite(&s, 2, 1, f); }
    fclose(f);
}
int main(int argc, char **argv)
{
    uint32_t pi, np = 0;
    const char *dir = argc > 1 ? argv[1] : 0;
    np = ENG_MUTANT.npresets;
    printf("%-8s %22s %22s %8s\n", "preset", "still: off  >6k  (C3)", "still: off  >6k  (C4)", "rms C2");
    for (pi = getenv("MA_P") ? (uint32_t)atoi(getenv("MA_P")) : 0; pi < np; pi++) {
        double o1, h1, o2, h2, r, f1 = 130.81, f2 = 261.63;
        aplay(pi, 0, 48); spec(f1, &o1, &h1, &r);
        aplay(pi, 0, 60); spec(f2, &o2, &h2, &r);
        aplay(pi, -1, 36); { double a, b; spec(65.41, &a, &b, &r); }
        if (dir && !getenv("MA_DRIVE")) wav(dir, ENG_MUTANT.presets[pi].name);
        printf("%-8s %10.1f %10.1f %10.1f %10.1f %8.0f  C2 <120 %5.1f 120-500 %5.1f\n", ENG_MUTANT.presets[pi].name, o1, h1, o2, h2, r, lo_db, lm_db);
    }
    return 0;
}
