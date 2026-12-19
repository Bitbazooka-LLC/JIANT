/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.31, engine 13: ADD's number, ADD retired in V10.9.30) MUTANT LITE: JIANT BYTE's MUTANT V6 (a dubstep bass of
 * waveform classes moved on the tempo by euclidean rhythms) made small for JIANT FM's room (the owner: "MUTANT mínimo":
 * four waves, four rhythms, two pages, no wave drawn):
 *   SOUND  WAVE (WUB SAW YOY SQUARE, neighbours mixed), MORPH (inside the wave: WUB's self-PM, SAW's detune, YOY's
 *          resonance, SQUARE's width), DRIVE (a soft clip before the low pass), SUB (a sine an octave down)
 *   RHYTHM PATTERN (STEADY, E3, E5, OFFBEAT: on the rhythm's 1/16 hits the wobble runs twice as fast and the wave
 *          mutates a class on, V10.9.33), SPEED (the wobble
 *          on the tempo: 1/2 1/4 1/8 1/8T 1/16 1/32), AMOUNT (how far it opens the low pass, takes MORPH up and
 *          scans WAVE, V10.9.33), CUT (the low pass's floor)
 * The wobble's phase from the note (each note its wobble from the top), on the song's beats (fx.c deq_beat). The
 * matrix's SHAPE moves MORPH. State in the voice's own (ph[0] the wave, ph[1] its detuned twin, ph[2] the sub, s[0]
 * s[1] the low pass, s[2] the wobble's phase, s[3] the last beat): no RAM of its own */
static uint32_t deq_beat;                               /* (fx.c) */
enum { MT_WUB, MT_SAW, MT_YOY, MT_SQR, MT_NW };
static const uint16_t MT_PATM[4] = {0x0000u, 0x4949u, 0x1249u, 0x4444u};   /* the 1/16 hits: none, E3 x2, E5, offbeats */
static const uint8_t MT_SPD[6] = {1, 2, 4, 6, 8, 16};  /* half cycles a beat: 1/2 1/4 1/8 1/8T 1/16 1/32 */
static void mutant_note_on(track_t *t, voice_t *v)
{
    (void)t;
    if (!v->env) v->ph[0] = v->ph[1] = v->ph[2] = 0;
    v->s[2] = 0;                                         /* (the wobble from its top: the note's) */
    v->s[3] = (int32_t)deq_beat;
}
static __attribute__((noinline)) int32_t mt_osc(uint32_t w, uint32_t ph, uint32_t ph2, int32_t mo)
{
    int32_t a, b;
    switch (w) {
    case MT_WUB: return SINE[(ph + (uint32_t)(SINE[ph >> 22] * mo) * 400u) >> 22];   /* (a sine bent by itself: up to
                                                         * ~2.4 rad, V10.9.33; was ~1) */
    case MT_SQR: return (ph >> 16) < 32768u + (uint32_t)mo * 200u ? 30000 : -30000;
    default:                                             /* SAW, YOY: a saw and its twin */
        a = (int32_t)(ph >> 16) - 32768; b = (int32_t)(ph2 >> 16) - 32768;
        return (a + b) >> 1;
    }
}
static void mutant_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t wv, mo = clamp(p[P_E1] + ((m->shape - (64 << 8)) >> 8), 0, 127), am = clamp(p[P_E6], 0, 127), md;
    int32_t drv = 4096 + clamp(p[P_E2], 0, 127) * 224, sub = clamp(p[P_E3], 0, 127) * 258, fr, yoy;
    uint32_t w0, w1, i, b = deq_beat, step, hit, d;
    uint32_t inc = m->inc, inc2, lfo;
    int32_t c, ic1 = v->s[0], ic2 = v->s[1];
    tsvf_t f;
    if (n > CTL) n = CTL;
    d = b - (uint32_t)v->s[3];                           /* (the song's beats this block, Q16) */
    v->s[3] = (int32_t)b;
    step = (b >> 14) & 15u;                              /* (the bar's 1/16) */
    hit = (MT_PATM[clamp(p[P_E4], 0, 3)] >> step) & 1u;
    v->s[2] += (int32_t)((d * MT_SPD[clamp(p[P_E5], 0, 5)] << (15u + hit)));   /* (the wobble: Q32 turns) */
    lfo = (uint32_t)(32768 - SINE[((uint32_t)v->s[2] >> 22) + 256u & 1023u]) >> 1;   /* (0 .. 1: (1 - cos) / 2, Q15) */
    c = clamp(p[P_E7], 0, 127) * 256 + (int32_t)((uint32_t)am * 256u * lfo >> 15);
    /* (V10.9.33, the owner: "al mutant le hace falta muchísima más modulación de timbre") the wobble moves the timbre,
     * not the low pass alone: AMOUNT takes MORPH towards its top and WAVE up to a class and a half along (the four in a
     * ring: SQUARE's neighbour WUB), and a PATTERN hit mutates the wave a class on (BYTE's MUTANT: the classes on the
     * rhythm) */
    md = (int32_t)((uint32_t)am * lfo >> 7);             /* (0 .. 32767: the wobble times AMOUNT) */
    mo += (127 - mo) * md >> 15;
    wv = (clamp(p[P_E0], 0, 127) * (MT_NW - 1) * 256 / 127 + (md * 3 >> 7) + (int32_t)hit * 256) & (MT_NW * 256 - 1);
    fr = wv & 255; w0 = (uint32_t)wv >> 8; w1 = (w0 + 1u) & (MT_NW - 1u);
    inc2 = inc + (inc >> 9) * (uint32_t)(2 + mo / 4);
    yoy = (w0 == MT_YOY ? 256 - fr : w1 == MT_YOY ? fr : 0) * mo;   /* (YOY's resonance: its MORPH) */
    tsvf_coef_k(&f, clamp(c, 0, 127 << 8), 5600 - yoy * 16 / 127);
    for (i = 0; i < n; i++) {
        int32_t x = mt_osc(w0, v->ph[0], v->ph[1], mo), y;
        if (fr) x += (mt_osc(w1, v->ph[0], v->ph[1], mo) - x) * fr >> 8;
        y = tsvf_lp(&f, softclip(x * drv >> 12) >> 1, &ic1, &ic2);   /* (driven, then the wobble's low pass: the
                                                         * harmonics the drive made are what it opens on) */
        y += SINE[v->ph[2] >> 22] * sub >> 15;
        v->ph[0] += inc; v->ph[1] += inc2; v->ph[2] += inc >> 1;
        out[i] += voice_amp(y >> 1, m, i) << 1;
    }
    v->s[0] = ic1; v->s[1] = ic2;
}
static const char *const N_MTPAT[4] = {"STEADY", "E3", "E5", "OFFBEAT"};
static const char *const N_MTSPD[6] = {"1/2", "1/4", "1/8", "1/8T", "1/16", "1/32"};
/* {WAVE, MORPH, DRIVE, SUB, PATTERN, SPEED, AMOUNT, CUT}, {A D S R}, fenv, mono: BYTE's MUTANT's own, small */
static const preset_t MUTANT_PRESETS[] = {
    {"WUB", {0, 40, 50, 70, 0, 2, 90, 20}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"YOY", {85, 100, 60, 50, 1, 3, 100, 25}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"GROWL", {42, 70, 90, 60, 2, 4, 80, 30}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"RIDDIM", {127, 40, 80, 80, 3, 1, 110, 10}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
};
static const engine_t ENG_MUTANT = {
    .name = "MUTANT",
    .page_title = {"SOUND", "RHYTHM"},
    .edit = {
        {"WAVE", F_PCT, 0, 127, 0, 0},
        {"MORPH", F_PCT, 0, 127, 40, 0},          /* (V10.9.33: the wobble moves it, AMOUNT how far) */
        {"DRIVE", F_PCT, 0, 127, 50, 0},
        {"SUB", F_PCT, 0, 127, 70, 0},
        {"PATTERN", F_ENUM, 0, 3, 0, N_MTPAT},
        {"SPEED", F_ENUM, 0, 5, 2, N_MTSPD},
        {"AMOUNT", F_PCT, 0, 127, 90, 0},
        {"CUT", F_PCT, 0, 127, 20, 0},
    },
    .presets = MUTANT_PRESETS,
    .npresets = NELEM(MUTANT_PRESETS),
    .note_on = mutant_note_on,
    .render = mutant_render,
    .knob = {P_E0, P_E2, P_E5, P_E6},
};
