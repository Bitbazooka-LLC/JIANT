/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) EXT, engine 15 (ENGI_INPUT, INPUT's number): the outside world through the FM-1. What comes in by USB
 * (the host's audio, or an audio interface on USB HOST: bus.c uin_l / uin_r) plays on the part (THRU: in stereo, WIDTH
 * from mono to wide, GAIN up to +5 dB, TONE, DESTROY, FEEDBK's feedback FM at the last note), through its FILTER, its sends and
 * the buses like any part. The keys play it too: each voice the input pitched to the key (C4 as it comes) by two heads
 * reading smp.c's live ring, crossfaded (SIZE the window, DELAY how far back), apart across the field; FREEZE holds
 * the ring, the voices then play what it holds, looping. Its REC page records the input or the main out into a slot
 * (the others' engines play it): processed inside the FM-1, then sampled.
 *
 * EDIT 1 INPUT    THRU, GAIN, FREEZE, WIDTH       EDIT 2 PROCESS FEEDBK, TONE, DESTROY, VOICES
 * EDIT 3 VOICES   SIZE, DELAY, KEYS, TARGET       EDIT 4 REC     SRC, BARS, RATE, DO */
static const char *const N_EXT_KEYS[] = {"PITCH", "FIXED", 0};
static const param_desc_t EXT_X[8] = {
    {"SIZE", F_PCT, 0, 127, 60, 0},
    {"DELAY", F_PCT, 0, 127, 0, 0},
    {"KEYS", F_ENUM, 0, 1, 0, N_EXT_KEYS},
    EAR_X_NONE,                                         /* (beta79: TARGET gone, SAVE > SAMPLES records) */
    {"SRC", F_ENUM, 0, 9, 0, N_REC_SRC}, {"BARS", F_ENUM, 0, 5, 2, N_REC_BARS},
    {"RATE", F_ENUM, 0, 5, 1, N_REC_RATE}, {"DO", F_ENUM, 0, 3, 0, N_REC_DO},
};

static const preset_t EXT_PRESETS[] = {
    {.name = "THRU", .e = {1, 96, 0, 64, 0, 0, 0, 100}, .env = {0, 64, 127, 30}, FX(0, 0, 0, 0), .mono = TAG(FX)},
    {.name = "HARMONY", TRIM(2), .e = {1, 96, 0, 64, 0, 0, 0, 110}, .env = {10, 64, 127, 40}, FX(0, 20, 10, 40), .mono = TAG(VOX)},
    {.name = "OCTAVER", TRIM(19), .e = {0, 96, 0, 64, 0, -10, 0, 120}, .env = {0, 64, 127, 20}, FX(0, 0, 0, 20), .mono = TAG(BASS)},
    {.name = "FREEZE", TRIM(1), .e = {1, 96, 1, 90, 0, 0, 0, 110}, .env = {40, 64, 127, 70}, FX(0, 30, 20, 70), .mono = TAG(PAD),
     MODS(P_LN1, 90)},
    {.name = "RESO", TRIM(-4), .e = {1, 90, 0, 64, 100, 0, 0, 90}, .env = {0, 64, 127, 40}, FX(0, 10, 10, 40), .mono = TAG(FX)},
    {.name = "CRUSH", TRIM(7), .e = {1, 100, 0, 100, 0, 10, 80, 90}, .env = {0, 64, 127, 30}, FX(20, 0, 10, 20), .mono = TAG(FX)},
    {.name = "WIDE", TRIM(2), .e = {1, 96, 0, 127, 0, 0, 0, 100}, .env = {0, 64, 127, 30}, FX(0, 30, 10, 40), .mono = TAG(FX),
     MODS(P_LN2, 40)},
};

static ear_td_t ext_thru[NTRK][2];                       /* the THRU's TONE and DESTROY, left and right */
static uint32_t ext_w[2];                               /* the ring's frame written up to, this block (each core) */

static void ext_note_on(struct track *t, voice_t *v)
{
    ear_v_t *ev = EV(t, v);
    memset(ev, 0, sizeof *ev);
    ev->pos[0] = 0;                                     /* (the lag: set on the first block) */
    ev->done = 0;
    {
        uint32_t vi = (uint32_t)(v - t->v);
        int32_t pl = (int32_t)(12u + 8u * (vi >> 1 & 3u));   /* (the voices apart: left, right, further out each pair) */
        ev->pan = (int16_t)(vi & 1u ? pl : -pl);
    }
    ear_last_note[(uint32_t)(t - trk) % NTRK] = v->note;
    ear_fs[(uint32_t)(t - trk) % NTRK].age = 0;
    ear_mo_n[(uint32_t)(t - trk) % NTRK]++;
}

static void ext_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    ear_v_t *ev = EV(t, v);
    const smp_t *s = &smp[SMP_LIVE];
    const int16_t *p = t->p;
    uint32_t fr = s->fr, F = fr << 16, W, D, rate, hs, head, i, off = ear_off();
    int32_t lvl = clamp(p[P_E7], 0, 127) * 258, k = ear_tone_k(clamp(p[P_E5], -64, 63) + 64), d = clamp(p[P_E6], 0, 127);
    int32_t g = clamp(p[P_E1], 0, 127), pan = clamp(ev->pan * clamp(p[P_E3], 0, 127) / 64, -64, 64);
    lvl = (int32_t)(((int64_t)lvl * (g * g * 4 / 9)) >> 12);   /* (beta45: GAIN and WIDTH the voices' too, THRU on or
                                                         * off: the input's level, how far apart they are) */
    W = (441u / 2u + (uint32_t)ear_x(t, EXT_X, 0) * 18u) << 16;   /* 10 .. 113 ms (the ring's frames, 22.05 kHz) */
    D = (64u + (uint32_t)ear_x(t, EXT_X, 1) * ((fr - 1024u - (W >> 16)) / 127u)) << 16;
    rate = ear_x(t, EXT_X, 2) ? 32768u : ear_rate(m->inc, s, 0);
    hs = clamp(p[P_E2], 0, 1) ? 0u : 32768u;            /* (the write head: half a frame a sample; held: still) */
    head = (ext_w[MC_CPU() & 1u] % fr) << 16;
    if (ev->pos[0] < D || ev->pos[0] >= D + W)
        ev->pos[0] = D + W / 2u;
    for (i = 0; i < n; i++) {
        uint32_t la = ev->pos[0], lb = la + W / 2u, pa, pb, fa;
        int32_t xa, xb, x;
        if (lb >= D + W) lb -= W;
        pa = (head + F - la) % F;
        pb = (head + F - lb) % F;
        xa = srd_lerp(&ev->r[0], s, pa, 1);
        xb = srd_lerp(&ev->r[1], s, pb, 1);
        fa = ((la - D) >> 8) * 512u / (W >> 8);        /* 0 .. 512: A's triangle, B's the other half */
        fa = fa < 256u ? fa : 512u - fa;
        x = (xa * (int32_t)fa + xb * (int32_t)(256u - fa)) >> 8;
        x = ear_destroy(&ev->td, ear_tone(&ev->td, x, k), d);
        x = voice_amp(mulq15(x, lvl), m, i);
        if (pan)
            ear_pan(out, i, x, pan, off);
        else
            out[i] += x;
        la += hs;                                       /* the head goes on, the read at rate: the lag between */
        la = la >= rate ? la - rate : la + W - rate;
        if (la >= D + W) la -= W;
        if (la < D) la += W;
        ev->pos[0] = la;
        head += hs;
        if (head >= F) head -= F;
    }
}
static void ext_block(struct track *t)
{
    uint32_t k, on = 0;
    for (k = 0; k < NVOICE; k++)
        on |= t->v[k].active;
    ext_w[MC_CPU() & 1u] = smp_live_w();
    if (on || clamp(t->p[P_E2], 0, 1)) {
        smp_live_want = 1;
        if (clamp(t->p[P_E2], 0, 1))
            smp_live_hold = 1;
    }
    if ((clamp(t->p[P_E0], 0, 1) && uin_on) || on)
        ear_sides();
}
/* THRU, then FEEDBK's feedback FM */
static uint32_t ext_post(struct track *t, int32_t *out, uint32_t n)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, k, live = 0;
    const int16_t *p = t->p;
    int thru = clamp(p[P_E0], 0, 1) && uin_on;
    for (k = 0; k < NVOICE; k++)
        live |= t->v[k].active;
    if (thru) {
        int32_t g = clamp(p[P_E1], 0, 127), gq = g * g * 4 / 9, wd = clamp(p[P_E3], 0, 127);   /* (96: 0 dB) */
        int32_t tk = ear_tone_k(clamp(p[P_E5], -64, 63) + 64), d = clamp(p[P_E6], 0, 127);
        for (i = 0; i < n; i++) {
            int32_t l = (uin_l[i] * gq) >> 12, r = (uin_r[i] * gq) >> 12, mid, side;
            l = ear_destroy(&ext_thru[ti][0], ear_tone(&ext_thru[ti][0], l, tk), d);
            r = ear_destroy(&ext_thru[ti][1], ear_tone(&ext_thru[ti][1], r, tk), d);
            mid = (l + r) >> 1;
            side = (((l - r) >> 1) * wd) >> 6;
            out[i] += mid;
            if (dx_xon & 1u) {
                dx_sl[i] -= side;
                dx_sr[i] += side;
            }
        }
        live = 1;
    }
    k = ear_morph(t, out, n, live);                     /* (beta44) MORPH: the input under another sound */
    return ear_comb(t, out, n, clamp(p[P_E4], 0, 127), live | k) | (uint32_t)thru | k;
}

static const engine_t ENG_EXT = {
    .name = "EXT",
    .page_title = {"INPUT", "PROCESS", "VOICES", "REC"},
    .edit = {
        {"THRU", F_ENUM, 0, 1, 1, N_EAR_ONOFF},
        {"GAIN", F_PCT, 0, 127, 96, 0},
        {"FREEZE", F_ENUM, 0, 1, 0, N_EAR_ONOFF},
        {"WIDTH", F_PCT, 0, 127, 64, 0},
        {"FEEDBK", F_PCT, 0, 127, 0, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0},
        {"DESTROY", F_PCT, 0, 127, 0, 0},
        {"VOICES", F_PCT, 0, 127, 100, 0},
    },
    .xd = EXT_X,
    .presets = EXT_PRESETS,
    .npresets = sizeof EXT_PRESETS / sizeof EXT_PRESETS[0],
    .knob = {P_E1, P_E2, P_E4, P_E5},
    .poly = 4,
    .sampled = 1,
    .note_on = ext_note_on,
    .render = ext_render,
    .block = ext_block,
    .post = ext_post,
};
