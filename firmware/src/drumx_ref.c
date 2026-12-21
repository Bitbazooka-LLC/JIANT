/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.30, the owner: "snare and toms are terrible, the kick could be better; the references we used in BYTE for the
 * radio sampler are perfect") DRUM-X's REF voices: JIANT BYTE's radio drums (alien_smp.c xv_kick06 xv_snare06
 * xv_kick02 xv_snare02, the owner's references REF06 and REF02, their song's output stages), at the full rate, a
 * sound's WAVE past F48 (dx_fml 49 ..: KICK 1, KICK 2, SNARE 1, SNARE 2, TOM). Every knob at 64: the reference's own;
 *   PITCH (with TUNE, a key's) the tune (3/4 semitone a step), PMOD the sweep's depth, DECAY the envelopes' rates
 *   (x 2^(d / 32), d = DECAY - 64), NOISE the snares' noise (the kicks' click), COLOR the drive into the output stage.
 * TOM: KICK 1's sweep on a tom's pitch (130 Hz, a shallower and longer drop), its decay longer.
 * The state in the hit's: ph the tone's phase, ph2 the age (samples), ph3 the noise's count, ic1 ic2 the noise's
 * filter. Lines over 16 samples (their ends' values, the radio's xa_seg). Only 32-bit products and mul64 helpers */
#define DR_N 5u
#define DR_BASE 49u                                      /* (dx_fml: 1 .. 48 the MATH formulas) */
enum { DR_KICK1, DR_KICK2, DR_SNARE1, DR_SNARE2, DR_TOM };
#ifndef SN_NZ1  /* (V10.9.49, the owner: "el snare tiene mucho del cuerpo y el noise o bordona queda muy bajito, deberia estar
                * mas alto y comprimido, clippeado") the snares' wires up (Q4), the whole driven harder into its clip (Q4), the
                * level after */
#define SN_NZ1 64
#define SN_NZ2 40
#define SN_DRV 48
#define SN_G1 96
#define SN_G2 76
#endif
#define DR_Q 8192                                        /* (1.0: Q13, the radio's) */
static inline uint32_t dr_noise(uint32_t x) { x *= 0x9E3779B1u; x ^= x >> 15; x *= 0x85EBCA77u; return x ^ (x >> 13); }
static int32_t dr_ev(uint32_t age, uint32_t bq4)        /* the line 1 - min(age b / 16 / FS, 1), Q15 (xa_ev) */
{
    uint32_t d;
    if (!bq4 || age >= FS * 16u / bq4) return 0;
    d = age * (bq4 * 12176u >> 10) >> 8;
    return d >= 32768u ? 0 : 32768 - (int32_t)d;
}
static __attribute__((noinline)) int32_t dr_sqrt15(int32_t u)   /* sqrt of u (Q15) */
{
    uint32_t v = (uint32_t)u << 15, r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return (int32_t)r;
}
static uint32_t dr_inc(uint32_t hzq8, uint32_t ratio) { return (uint32_t)(umul64(hzq8 * 380u + (hzq8 * 111u >> 8), ratio) >> 16); }
static uint32_t dr_sc(uint32_t p, int32_t e) { return (uint32_t)(umul64(p, dx_pow2((uint32_t)clamp(16384 + e * 128, 4096, 28672))) >> 20); }   /* p 2^(e / 32) */
/* atan (Q13 in and out): x / (1 + .28 x^2) within 1, pi / 2 - x / (x^2 + .28) past it (0.005 rad at most: the radio's
 * output stage's curve, no table) */
static __attribute__((noinline)) int32_t dr_atan(int32_t y)
{
    int32_t a = y < 0 ? -y : y, r;
    a = a > 64 * DR_Q ? 64 * DR_Q : a;
    if (a <= DR_Q) r = (a << 10) / ((DR_Q + (int32_t)((uint32_t)a * (uint32_t)a / 29236u)) >> 3);   /* (.28 a^2: a^2 / 29236) */
    else r = 12868 - (a << 10) / (((int32_t)(umul64((uint32_t)a, (uint32_t)a) >> 13) + 2294) >> 3);
    return y < 0 ? -r : r;
}
static inline int32_t dr_cube(int32_t x) { return (x * x >> 15) * x >> 15; }
static __attribute__((noinline)) int32_t dr_tan(int32_t a)   /* tan(y) ~ y + y^3 / 3 + 2 y^5 / 15 (Q13, |y| <= 1) */
{
    int32_t a2 = a * a >> 13;
    return a + (int32_t)(mul64(a * a2, 0x55555556) >> 45) + (int32_t)(mul64((a * a2 >> 13) * a2 * 2, 0x11111111) >> 45);
}
/* a REF voice's lines at age a: k[0] the noise's level, k[1] the tone's, k[2] the tone's phase a sample (Q15 levels) */
typedef struct { uint32_t p0, p1, p2, p3, dk, sw; int32_t nz; } dr_par_t;   /* (V10.9.52: sw PMOD's share of the snares' sweeps, Q8) */
static __attribute__((noinline)) void dr_lines(uint32_t m, const dr_par_t *P, uint32_t a, uint32_t ratio, int32_t *k)
{
    uint32_t dk = P->dk;                                 /* (DECAY: the envelopes' rates, Q8) */
    int32_t x, y;
    k[0] = k[1] = k[2] = 0;
    if (m == DR_KICK1 || m == DR_TOM) {                  /* REF06: a sine swept p0 / (1 + p1 x 100 A) + p2 Hz, e(A, p3)^.5 x 1.2 */
        k[1] = dr_sqrt15(dr_ev(a, P->p3 * dk >> 8)) * 39322 >> 15;
        k[2] = (int32_t)dr_inc(P->p0 * 112896u / (441u + P->p1 * (a < 4000000u ? a : 4000000u)) + P->p2 * 256u, ratio);
    } else if (m == DR_KICK2) {                          /* REF02: tan(sin) swept p0 e(K,60)^6 + p1 e(K,25)^2 + p2 Hz, 1.7 e(K,p3)^2;
                                                          * a click .15 e(K,6)^2 */
        x = dr_ev(a, 960u); x = x * x >> 15; x = dr_cube(x);
        y = dr_ev(a, 400u);
        k[2] = (int32_t)dr_inc(((uint32_t)((int32_t)P->p0 * x + (int32_t)P->p1 * (y * y >> 15)) >> 7) + P->p2 * 256u, ratio);
        x = dr_ev(a, P->p3 * dk >> 8); k[1] = (x * x >> 15) * 55706 >> 15;
        x = dr_ev(a, 96u); k[0] = (int32_t)((x * x >> 15) * 4915 >> 15) * P->nz >> 6;
    } else if (m == DR_SNARE1) {                         /* REF06: the noise less its low pass, (e(B,40)^3 / 3 + e(B,p2)^2 min(15 B,
                                                          * 1)^1.5) 2; a tone p0 e(B,50)^6 + 200 e(B,25)^2 + p1 Hz, e(B,p3)^2 1.7 */
        int32_t e40 = dr_ev(a, 640u * dk >> 8), e5 = dr_ev(a, P->p2 * dk >> 8), e50 = dr_ev(a, 800u), e25 = dr_ev(a, 400u),
                e10 = dr_ev(a, P->p3 * dk >> 8), mm = a >= FS / 15u ? 32768 : (int32_t)(a * 15u * 32768u / FS);
        mm = mm * dr_sqrt15(mm) >> 15;
        k[0] = (int32_t)((dr_cube(e40) / 3 + ((e5 * e5 >> 15) * mm >> 15)) * P->nz >> 6) * SN_NZ1 >> 4;
        k[1] = (e10 * e10 >> 15) * 65535 >> 15;   /* (V10.9.46: x2, was x1.7: the body) */
        e50 = e50 * e50 >> 15; e50 = dr_cube(e50);
        k[2] = (int32_t)dr_inc(((uint32_t)((int32_t)P->p0 * e50 + (int32_t)(200u * P->sw >> 8) * (e25 * e25 >> 15)) >> 7) + P->p1 * 256u, ratio);
    } else {                                             /* REF02: (band - low + (n - low) .2) (e(S,30)^4 / 2 + e(S,3)^2.25
                                                          * min(15 S, 1)^1.5) + a tone p0 e(S,50)^6 + 100 e(S,25)^2 + p1 Hz,
                                                          * sin and cos, e(S,5)^2, x 2 */
        int32_t e30 = dr_ev(a, 480u * dk >> 8), e3 = dr_ev(a, 48u * dk >> 8), mm = a >= FS / 15u ? 32768 : (int32_t)(a * 15u * 32768u / FS);
        x = dr_ev(a, 800u); x = x * x >> 15; x = dr_cube(x);
        y = dr_ev(a, 400u);
        k[2] = (int32_t)dr_inc(((uint32_t)((int32_t)P->p0 * x + (int32_t)(100u * P->sw >> 8) * (y * y >> 15)) >> 7) + P->p1 * 256u, ratio);
        e30 = e30 * e30 >> 15; e30 = e30 * e30 >> 15;
        e3 = (e3 * e3 >> 15) * dr_sqrt15(dr_sqrt15(e3)) >> 15;
        mm = mm * dr_sqrt15(mm) >> 15;
        k[0] = (int32_t)(((e30 >> 1) + (e3 * mm >> 15)) * P->nz >> 6) * SN_NZ2 >> 4;
        x = dr_ev(a, 60u * dk >> 8); k[1] = (x * x >> 15) * 3 >> 1;   /* (V10.9.46: x1.5, ~33 % longer: the body) */
    }
}
/* the references' parameters (alien_smp.c XA_SONGS: REF06's kick and snare, REF02's) and a tom of KICK 1's */
static const uint16_t DR_P[DR_N][4] = {{3000, 12, 45, 112}, {1000, 70, 50, 80}, {2000, 185, 80, 110}, {2500, 185, 0, 0},   /* (V10.9.46, the owner:
                                         * "snares con una capa de tono bajo medio con envelope al pitch": their tone ~185 Hz
                                         * under the sweep, was 100 / 150; SNARE 1's ~45 % longer) */
                                       {700, 6, 130, 40}};
/* each voice's level (Q8) in the kit: the kicks about the old ones', the snares and the tom under (louder than the
 * old over their first quarter second, and GEN's mix is tuned to the old kit: tests/gen_test.c's mix pass) */
static const uint8_t DR_G[DR_N] = {184, 160, SN_G1 / 2, SN_G2 / 2, 56};   /* (V10.9.52, the owner: "el kick y el snare nuevos
                                                         * suenan altísimos y el resto bajito": the tom x0.8, the snares x0.5, as loud as the classic ones at DECAY 64; V10.9.54, the
                                                         * owner: "los kicks no tienen pegada": the kicks back at theirs) */
/* (V10.9.52) where each one's knobs sit as the reference: PITCH where its tone settles (45, 50, 185, 185, 130 Hz on the
 * classic scale), DECAY its length on the classic one */
static const uint8_t DR_PN[DR_N] = {7, 10, 40, 40, 32}, DR_DN[DR_N] = {57, 57, 63, 63, 60};
static __attribute__((noinline)) void dx_ref(const dx_lane_t *L, dx_voice_t *v, uint32_t m, int32_t morph, int32_t tune16,
                                             int32_t dofs, int32_t *y, uint32_t n)
{
    int32_t q[DXP_N], k0[3], k1[3], kl, drv, on, act = 1;
    uint32_t i, e, j, z = 0, ratio, sub, *A = &v->ph2;
    dr_par_t P;
    if (!v->live && !v->trig) {
        for (i = 0; i < n; i++) y[i] = 0;
        return;
    }
    morph = clamp(morph, 0, 127);
    for (i = 0; i < DXP_N; i++) q[i] = L->a[i] + ((L->b[i] - L->a[i]) * morph) / 127;
    if (v->trig) {
        if (!v->live) v->ic1 = v->ic2 = 0;               /* (struck again ringing: its filter as it is) */
        v->ph = 0; *A = 0; v->ph4 = 0; v->trig = 0; v->live = 1;
    }
    /* (V10.9.52, the owner: "DRUM-X quedó partido, los sonidos anteriores no se pueden volver a hacer, el kick con el sine
     * queda muy agudo, los nuevos no tienen rango") the knobs DRUM-X's own, as every WAVE reads them: PITCH the note on
     * the classic voices' scale (3/4 of a semitone a step, 0 at C1: each REF voice at its own reference where its tone
     * settles, DR_PN; up and down, -3 .. +6 octaves), PMOD the sweep's depth (0 none, 64 the reference's, 127 ~4x), DECAY
     * the length on the classic one (an octave every ~14 steps: ~9 ms .. ~4 s, its reference at DR_DN), NOISE the noise
     * (0 none, 64 the reference's) */
    ratio = dx_pow2((uint32_t)clamp(16384 + ((q[DXP_PITCH] - DR_PN[m]) * 12 + tune16) * 64 / 3, 4096, 40960)) >> 4;
    P.sw = (uint32_t)(q[DXP_PMOD] * q[DXP_PMOD]) >> 4;   /* ((PMOD / 64)^2, Q8) */
    P.p0 = DR_P[m][0] * P.sw >> 8;
    P.p1 = m == DR_KICK2 ? DR_P[m][1] * P.sw >> 8 : DR_P[m][1]; P.p2 = DR_P[m][2]; P.p3 = DR_P[m][3];
    P.dk = dx_pow2((uint32_t)clamp(32768 + ((int32_t)DR_DN[m] - clamp(q[DXP_DECAY] + dofs, 0, 127)) * 290, 0, 61440)) >> 16;
    P.dk += !P.dk;                                       /* (Q8, the rates: DECAY up longer) */
    P.nz = q[DXP_NOISE] * q[DXP_NOISE] >> 6;
    drv = (int32_t)dr_sc(4096u, m <= DR_KICK2 && q[DXP_COLOR] > 64 ? (q[DXP_COLOR] - 64) * 2 : q[DXP_COLOR] - 64);   /* (Q12: the
                                                         * drive; V10.9.54 a kick's past 64 twice as steep: up to ~16x, fat) */
    sub = m <= DR_KICK2 ? dr_inc(DR_P[m][2] * 256u, ratio) : 0u;   /* (V10.9.54, the owner: "no tienen low end") a kick's sub: a
                                                         * sine at the note it settles on, under the sweep from the hit on,
                                                         * the body's envelope, into the stage's curve (its harmonics heard
                                                         * on a small speaker too) */
    for (i = 0; i < n; i = e) {
        int32_t tg, ck;
        e = i + 16u < n ? i + 16u : n; kl = (int32_t)(e - i);
        dr_lines(m, &P, *A, ratio, k0); dr_lines(m, &P, *A + (e - i), ratio, k1);
        /* (V10.9.40, the owner: "pegada en kick y snare") the hit's front: its level up to ~1.65x (kicks) / 1.7x (snares)
         * over its first ~25 ms, falling as a square, and a click (the kicks) / a crack (the snares), the noise high
         * passed, over its first ~3 ms */
        tg = dr_ev(*A, m == DR_TOM ? 0u : m <= DR_KICK2 ? 640u : 800u); tg = 32768 + ((tg * tg >> 15) * (m <= DR_KICK2 ? 21000 : 23000) >> 15);
        ck = dr_ev(*A, 5400u); ck = m == DR_TOM ? 0 : ck * ck >> 15;
        act = k1[0] | k1[1];                             /* (its lines at the block's end: over when both are 0) */
        for (j = 0; j < 3u; j++) k1[j] = (k1[j] - k0[j]) / kl;
        for (j = i; j < e; j++) {
            int32_t s = 0, ns = (int32_t)dr_noise(v->ph3++) >> 18;
            if (m == DR_KICK1 || m == DR_TOM)
                s = (sine_i(v->ph) >> 2) * k0[1] >> 15;
            else if (m == DR_KICK2) {
                int32_t a = dr_tan(sine_i(v->ph) >> 2), c = dr_tan(sine_i(v->ph + 0x40000000u) >> 2);
                s = (((a + c) >> 1) * k0[1] >> 15) + ((ns >> 1) * k0[0] >> 15);
            } else if (m == DR_SNARE1) {
                v->ic1 += 892 * (ns - v->ic1 + (4666 * (v->ic1 - v->ic2) >> 12)) >> 12;   /* (f .2, q .5) */
                v->ic2 += 892 * (v->ic1 - v->ic2) >> 12;
                s = ((ns - v->ic1) * (k0[0] >> 2) >> 12) + ((sine_i(v->ph) >> 2) * k0[1] >> 15);
            } else {
                v->ic1 += 892 * (ns - v->ic1 + (1867 * (v->ic1 - v->ic2) >> 12)) >> 12;   /* (f .2, q .2) */
                v->ic2 += 892 * (v->ic1 - v->ic2) >> 12;
                s = (v->ic1 - v->ic2 + ((ns - v->ic2) * 6554 >> 15)) * (k0[0] >> 2) >> 13;
                s = (s + (((sine_i(v->ph) + sine_i(v->ph + 0x40000000u)) >> 3) * k0[1] >> 15)) * 2;
            }
            if (sub) {                                   /* (V10.9.54) the kicks' sub, ~0.55 the body */
                s += ((sine_i(v->ph4) >> 2) * 18000 >> 15) * k0[1] >> 15;
                v->ph4 += sub;
            }
            if (ck) s += ((ns - (v->ph3 & 1u ? ns >> 1 : -(ns >> 1))) * ck >> (m <= DR_KICK2 ? 15 : 14)) *
                         (m <= DR_KICK2 ? P.nz : 64) >> 6;   /* (the click / crack; V10.9.54 a kick's NOISE its click: 0 none,
                                                         * 64 the reference's, 127 ~4x) */
            s = s * drv >> 12;
            if (m == DR_SNARE1 || m == DR_SNARE2) s = s * SN_DRV >> 4;   /* (V10.9.49: harder into the clip) */
            if (m == DR_KICK1 || m == DR_SNARE1 || m == DR_TOM) {   /* REF06's stage: clp (atan 1.2 n / 1.2), x 1.5625 */
                s = dr_atan(s * 4915 >> 12) * 27307 >> 15;
                s = (s + (s >> 1) + (s >> 4)) * 3 >> 1;  /* (x 1.5: DRUM-X's level) */
            } else
                s = dr_atan(s) * 155 >> 6;               /* REF02's: atan x 2.42 */
            s = (s * tg >> 15) * DR_G[m] >> 8;            /* (the front) */
            y[j] = s;
            z |= (uint32_t)s;
            v->ph += (uint32_t)k0[2];
            for (kl = 0; kl < 3; kl++) k0[kl] += k1[kl];
        }
        *A += e - i;
    }
    on = act && *A < FS * 2u;                            /* (its lines out: over, its voice free; 2 s at most) */
    if (v->choke) {                                      /* (choked: out over the block) */
        int32_t g = 32768, dg = 32768 / (int32_t)(n ? n : 1u);
        for (i = 0; i < n; i++, g -= dg) y[i] = (int32_t)(mul64(y[i], g) >> 15);
        on = 0;
    }
    if (!on || (!z && *A > 2u * CTL)) v->live = 0, v->choke = 0;
    v->ea = v->live ? (z ? 1 << 30 : 1 << 28) : 0;      /* (the screens' glow: sounding) */
    v->hl = n ? y[n - 1u] : 0;
}
