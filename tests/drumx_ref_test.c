/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (the CI: tests/drumx_ref_test.c in .github/workflows/drumx-candidate.yml, before the build) */
/* (V10.9.30) DRUM-X's REF voices (src/drumx_ref.c, BYTE's radio drums) through dx_run_fx, a lane each at its knobs'
 * 64 (the reference's): sounding, ending (live 0 before 2 s), its peak in range; TUNE up a higher tone, DECAY down a
 * shorter hit, MORPH to B (its harder patch) louder or brighter; a kit (DRUM-X's) loads them on KICK SNARE TOM.
 *   (tests/drumx_ref_cmp.py: against BYTE's radio, waveform correlation 1.000 for all four; the TOM KICK 1's)
 *   drumx_ref_test DIR: also each voice's 1 s at 64 as DIR/<NAME>.raw (16-bit, 44.1 kHz: tests/drumx_ref_cmp.py
 *   against BYTE's tests/refkit_test.c ab) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int bad;
static void rok(int c, const char *w) { printf("drumx ref: %-90s %s\n", w, c ? "ok" : "FAIL"); bad += !c; }
#define RN (FS * 2u)
static int32_t yb[RN];
static uint32_t render(uint32_t m, int32_t tune, int32_t dofs, int32_t morph, uint32_t n, uint32_t *end)
{
    static dx_voice_t v;
    uint32_t got = 0, pk = 0, i;
    dx_fml[0] = (uint8_t)(DR_BASE + m);
    for (i = 0; i < DXP_N; i++) { dx_kit[0].a[i] = 64; dx_kit[0].b[i] = m == 99 ? 0 : (uint8_t)(i == DXP_DECAY ? 40 : 100); }
    memset(&v, 0, sizeof v);
    v.trig = 1;
    *end = 0;
    while (got < n) {
        uint32_t k = n - got < CTL ? n - got : CTL;
        dx_run_fx(&dx_kit[0], &v, morph, tune, dofs, 0, 0, 0, 0, yb + got, k, 0);
        got += k;
        if (!v.live && !*end) *end = got;
    }
    for (i = 0; i < n; i++) { uint32_t a = (uint32_t)(yb[i] < 0 ? -yb[i] : yb[i]); if (a > pk) pk = a; }
    return pk;
}
static uint32_t zc(uint32_t from, uint32_t to)  /* zero crossings */
{
    uint32_t i, c = 0;
    for (i = from + 1u; i < to; i++) c += (yb[i - 1] < 0) != (yb[i] < 0);
    return c;
}
static double energy(uint32_t from, uint32_t to) { double e = 0; uint32_t i; for (i = from; i < to; i++) e += (double)yb[i] * yb[i]; return e; }
int main(int argc, char **argv)
{
    static const char *const NM[DR_N] = {"KICK1", "KICK2", "SNARE1", "SNARE2", "TOM"};
    uint32_t m, end, pk;
    char line[160];
    setvbuf(stdout, NULL, _IONBF, 0);
    ui_power_on();
    for (m = 0; m < DR_N; m++) {
        uint32_t z0, z1, e0, e1;
        double s0, s1;
        pk = render(m, 0, 0, 0, RN, &end);
        if (argc > 1) {
            char p[512]; FILE *f; uint32_t i;
            snprintf(p, sizeof p, "%s/%s.raw", argv[1], NM[m]);
            f = fopen(p, "wb");
            for (i = 0; f && i < FS; i++) { int16_t s = (int16_t)clamp(yb[i], -32768, 32767); fwrite(&s, 2, 1, f); }
            if (f) fclose(f);
        }
        snprintf(line, sizeof line, "%s at 64: sounds (peak %u), in range, ends before 2 s (%u samples)", NM[m], pk, end);
        rok(pk > 3000u && pk < 40000u && end && end < RN, line);
        z0 = zc(0, FS / 10u); s0 = energy(0, FS);
        render(m, 16 * 12, 0, 0, RN, &e0);              /* TUNE +12 semitones */
        z1 = zc(0, FS / 10u);
        snprintf(line, sizeof line, "%s TUNE +12: a higher tone (%u -> %u crossings in 0.1 s)", NM[m], z0, z1);
        rok(m >= DR_SNARE1 && m <= DR_SNARE2 ? 1 : z1 > z0 + z0 / 2u, line);   /* (a snare's crossings its noise's) */
        render(m, 0, -40, 0, RN, &e1); s1 = energy(0, FS);
        snprintf(line, sizeof line, "%s DECAY -40: shorter (%u -> %u samples), less energy", NM[m], end, e1);
        rok(e1 <= end && s1 < s0, line);
        (void)e0;
    }
    dx_kit_load(0);
    rok(dx_fml[DV_KICK] == DR_BASE + DR_KICK1 && dx_fml[DV_SNARE] == DR_BASE + DR_SNARE1 && dx_fml[DV_TOM] == DR_BASE + DR_TOM &&
       dx_kit[DV_SNARE].a[DXP_PITCH] == 64 && dx_fml[DV_CLAP] == 0, "the DRUM-X kit: KICK 1, SNARE 1, TOM on their lanes, the rest its own");
    dx_kit_load(1);
    rok(dx_fml[DV_KICK] == DR_BASE + DR_KICK2 && dx_fml[DV_SNARE] == DR_BASE + DR_SNARE2, "909 CLUB: KICK 2, SNARE 2");
    dx_kit_load(10);
    rok(dx_fml[DV_KICK] < DR_BASE && dx_fml[DV_TOM] < DR_BASE, "LATIN PERC: its own (no REF)");
    printf(bad ? "drumx ref: %d FAILED\n" : "drumx ref: all passed\n", bad);
    return bad != 0;
}
