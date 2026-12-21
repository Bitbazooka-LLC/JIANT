/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.32) GRAIN (fx.c rev_cloud, G_RTYPE 1) and its SHIM (G_RMOD): 0 the cloud, 127 the shimmer. A chord sent for
 * a second, then the tail alone: SHIM up the tail brighter (its octaves climbing), every setting bounded (no block
 * fx_insane would trip on) and dying out (SIZE below FREEZE).  build: cc -O1 -Ibuild/gen -Ifirmware/src
 * tests/grain_test.c -lm */
#define main hostsim_main
#include "hostsim.c"
#undef main
static int bad;
static void check(const char *what, int ok) { printf("grain: %-96s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
#define SECS 12u
#define NS (SECS * FS / CTL * CTL)
static int32_t wl[NS];
static void run(int32_t shim, int32_t size, double *pk, double *zc2, double *e2, double *e12, uint32_t *trips)
{
    static int32_t c[CTL], d[CTL], r[CTL], w[CTL];
    static const double F[3] = {220.0, 261.63, 329.63};
    uint32_t t, i, k, z = 0;
    double a2 = 0, a12 = 0;
    host_tracks_init();
    rev_clear();
    fx.rtype = 1; fx.rv_w = 0; fx.cl_w = 0; fx.cl_rng = 0; fx.cl_next = 0; fx.rm_ph = 0; fx.cl_lp = 0;
    memset(fx.rm_m, 0, sizeof fx.rm_m);
    fxg_g = 32767; fxg_quiet = 0;
    song.g[G_RTYPE] = 1; song.g[G_DMIX] = 0; song.g[G_RFILT] = 0; song.g[G_RPRE] = 0;
    song.g[G_RMOD] = (int16_t)shim; song.g[G_RSIZE] = (int16_t)size; song.g[G_RRATE] = 80; song.g[G_RDAMP] = 30;
    song.g[G_RWIDE] = 60;
    *pk = 0; *trips = 0;
    for (t = 0; t < NS; t += CTL) {
        for (i = 0; i < CTL; i++) {
            double s = 0;
            for (k = 0; k < 3u; k++) s += sin(2.0 * M_PI * F[k] * (t + i) / FS);
            c[i] = d[i] = 0; fx_sl[i] = 0;
            r[i] = t + i < FS ? (int32_t)(s * 6000.0) : 0;
        }
        fx_buses(c, d, r, w, CTL);
        {
            uint32_t m = 0;
            for (i = 0; i < CTL; i++) m |= ((uint32_t)w[i] + FX_SANE) | ((uint32_t)fx_sl[i] + FX_SANE);
            *trips += m >= 2u * FX_SANE;
        }
        for (i = 0; i < CTL; i++) { wl[t + i] = w[i]; if (fabs((double)w[i]) > *pk) *pk = fabs((double)w[i]); }
    }
    for (i = 2u * FS; i < 3u * FS; i++) { a2 += (double)wl[i] * wl[i]; z += (wl[i] >= 0) != (wl[i - 1] >= 0); }
    for (i = NS - FS; i < NS; i++) a12 += (double)wl[i] * wl[i];
    *zc2 = z; *e2 = a2; *e12 = a12;
}
int main(void)
{
    static const int32_t SH[3] = {0, 64, 127}, SZ[2] = {80, 120};
    double zc[2][3], pk, e2, e12, z;
    uint32_t a, b, tr;
    char line[160];
    for (a = 0; a < 2u; a++)
        for (b = 0; b < 3u; b++) {
            run(SH[b], SZ[a], &pk, &z, &e2, &e12, &tr);
            zc[a][b] = z;
            snprintf(line, sizeof line, "SIZE %d SHIM %d: peak %.0f, no trip (%u), the tail dies (%.1f dB in 10 s), its zero crossings %.0f",
                     SZ[a], SH[b], pk, tr, 10.0 * log10((e12 + 1) / (e2 + 1)), z);
            check(line, !tr && pk < 200000.0 && e2 > 1e6 && e12 < e2 * 0.01);
        }
    for (a = 0; a < 2u; a++) {
        snprintf(line, sizeof line, "SIZE %d: SHIM up, the tail brighter (crossings %.0f -> %.0f)", SZ[a], zc[a][0], zc[a][2]);
        check(line, zc[a][2] > zc[a][0] * 1.3);
    }
    printf(bad ? "grain: %d FAILED\n" : "grain: all passed\n", bad);
    return bad != 0;
}
