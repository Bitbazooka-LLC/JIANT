/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) GRAIN, engine 8 (ENGI_GRAIN, the number GRAIN had in Felucca): granular synthesis on a slot or on what
 * comes in (SLOT LIVE: smp.c's ring, the USB input when it brings audio, else the main out).
 *
 * Each voice a cloud of up to GR_N grains, at the key's pitch from the slot's root. A grain starts every 1 / DENSITY
 * at the voice's place in the sample plus SPRAY at random, SIZE long (10 .. 550 ms), in a WINDOW (HANN TRI PERC
 * SWELL), at a place of its own in the stereo field (SPREAD: each grain left or right at random, the cloud's width),
 * DETUNE off the pitch at random (past 3/4 some an octave up: a shimmer), backwards at REVERSE's odds. The place
 * TRAVELs: FWD and REV across REGION from POS at SPEED (127: as fast as the sample was recorded: time kept, pitch the
 * key's), PING back and forth, RAND a new place each grain, FREEZE still at POS (LIVE: the ring held). On LIVE, POS is
 * how far back from now (the input's last half second).
 *
 * EDIT 1 CLOUD   SLOT, POS, SIZE, DENSITY         EDIT 2 SPRAY  SPRAY, SPREAD, DETUNE, REVERSE
 * EDIT 3 TRAVEL  TRAVEL, SPEED, REGION, WINDOW    EDIT 4 REC    SRC, BARS, RATE, DO
 * EDIT 5 OSC FB  PLAY, FORMANT, FEEDBACK, SHIMMER
 *
 * (beta17) SLOT MST: the ring takes the mix always (LIVE: the USB input when it brings audio). On LIVE and MST the ring
 * takes the other parts alone (their dry, before the buses and the master: smp.c smp_gm_post), GRAIN's own sound only
 * through FEEDBACK: a granular delay, its echoes as many as FEEDBACK gives (0 %: none). SHIMMER: the odds of a grain an
 * octave up; with FEEDBACK each echo higher again, a shimmer as a reverb's. (On a slot FEEDBACK does nothing.)
 *
 * PLAY OSC (docs/JIANT-EAR.es.md 0.7): the cloud becomes an oscillator. A grain starts on every period of the key's
 * pitch (a phase, exact: no rounding to a sample), at the voice's place, SIZE 1 .. 6 periods long (1: a pulse with gaps,
 * buzzy; 2 and up smooth, the grains overlapping), each reading the sample at its own rate (FORMANT, +-2 octaves from
 * as recorded): the pitch the key's, the colour the sample's at that place. POS, TRAVEL, SPEED and REGION scan it as a
 * wavetable; SPRAY roughens it, DETUNE the formant per grain, REVERSE some grains backwards, SPREAD the field. DENSITY
 * is the cloud's alone. */
static const char *const N_GR_TRAVEL[] = {"FWD", "REV", "PING", "RAND", "FREEZE", 0};
enum { GT_FWD, GT_REV, GT_PING, GT_RAND, GT_FREEZE };
static const char *const N_GR_WIN[] = {"HANN", "TRI", "PERC", "SWELL", 0};
enum { GW_HANN, GW_TRI, GW_PERC, GW_SWELL };
static const char *const N_GR_PLAY[] = {"CLOUD", "OSC", 0};
enum { GP_CLOUD, GP_OSC };
static const param_desc_t GRAIN_X[12] = {
    {"TRAVEL", F_ENUM, 0, 4, GT_FWD, N_GR_TRAVEL},
    {"SPEED", F_PCT, 0, 127, 20, 0},
    {"REGION", F_PCT, 0, 127, 64, 0},
    {"WINDOW", F_ENUM, 0, 3, GW_HANN, N_GR_WIN},
    EAR_REC_PAGE,
    {"PLAY", F_ENUM, 0, 1, GP_CLOUD, N_GR_PLAY},
    {"FORMANT", F_SEMI, -24, 24, 0, 0},
    {"FEEDBACK", F_PCTINV, 0, 127, 127, 0},             /* (beta17; P_LN7, P_DRIFT: 127 stored = 0 %, as a part holds
                                                         * them: an old project's GRAIN as it was) */
    {"SHIMMER", F_PCTINV, 0, 127, 127, 0},
};
#define GX_PLAY 8u
#define GX_FORM 9u
#define GX_FB 10u
#define GX_SHIM 11u
#define GR_MST 17u                                      /* SLOT MST: the ring, always the mix (LIVE: the input first) */
static uint32_t gr_amt(const track_t *t, uint32_t k) { return 127u - (uint32_t)ear_x(t, GRAIN_X, k); }   /* (0 .. 127) */

static const preset_t GRAIN_PRESETS[] = {
    {.name = "CLOUD", TRIM(8), .e = {9, 30, 70, 80, 30, 90, 10, 0}, .env = {60, 64, 127, 80}, FX(0, 30, 20, 70), .mono = TAG(PAD),
     PAT(5)},
    {.name = "SHIMMER", TRIM(20), .e = {12, 10, 60, 90, 20, 127, 110, 0}, .env = {40, 64, 127, 90}, FX(0, 40, 30, 80),
     .mono = TAG(PAD), PAT(5)},
    {.name = "FREEZE", TRIM(7), .e = {10, 50, 80, 90, 45, 80, 6, 0}, .env = {30, 64, 127, 70}, FX(0, 20, 20, 60), .mono = TAG(VOX),
     MODS(P_LN1, GT_FREEZE)},
    {.name = "STRETCH", TRIM(11), .e = {8, 0, 64, 70, 6, 60, 0, 0}, .env = {10, 64, 127, 60}, FX(0, 20, 20, 50), .mono = TAG(KEYS),
     MODS(P_LN1, GT_FWD, P_LN2, 50, P_LN3, 127)},
    {.name = "SCAN", TRIM(20), .e = {14, 0, 40, 100, 4, 70, 0, 0}, .env = {0, 64, 127, 40}, FX(0, 10, 30, 40), .mono = TAG(FX),
     MODS(P_LN1, GT_PING, P_LN2, 90, P_LN3, 127, P_LN4, GW_TRI)},
    {.name = "SCATTER", TRIM(17), .e = {13, 40, 30, 110, 100, 127, 30, 40}, .env = {20, 64, 127, 70}, FX(0, 20, 40, 60),
     .mono = TAG(FX), MODS(P_LN1, GT_RAND, P_LN4, GW_PERC)},
    {.name = "LIVE", TRIM(19), .e = {16, 40, 60, 80, 20, 90, 0, 0}, .env = {20, 64, 127, 60}, FX(0, 20, 20, 60), .mono = TAG(FX),
     MODS(P_LN1, GT_FWD, P_LN2, 0)},
    /* (PLAY OSC) a sample as an oscillator: POS the wave, SIZE how smooth */
    {.name = "OSC", TRIM(4), .e = {9, 40, 20, 80, 0, 30, 0, 0}, .env = {4, 64, 127, 40}, FX(0, 10, 20, 30), .mono = TAG(KEYS),
     MODS(P_LN1, GT_FREEZE, P_MORPH, GP_OSC)},
    {.name = "SCANWAV", TRIM(7), .e = {11, 10, 30, 80, 4, 50, 0, 0}, .env = {10, 64, 127, 50}, FX(0, 20, 20, 50), .mono = TAG(PAD),
     MODS(P_LN1, GT_PING, P_LN2, 12, P_LN3, 100, P_MORPH, GP_OSC)},
    {.name = "VOXSYN", TRIM(4), .e = {9, 60, 10, 80, 10, 20, 0, 0}, .env = {6, 64, 127, 30}, FX(0, 10, 10, 30), .mono = 1 | TAG(LEAD),
     MODS(P_LN1, GT_FREEZE, P_MORPH, GP_OSC, P_DXIMG, 5)},
    /* (beta80) the voices: as oscillators (the vowel the formant: FORMANT, TALKER, VOXBASS), and a cloud (WHISPER) */
    {.name = "FORMANT", TRIM(4), .e = {8, 98, 40, 80, 0, 40, 0, 0}, .env = {20, 64, 127, 60}, FX(0, 30, 20, 60), .mono = TAG(PAD),
     MODS(P_LN1, GT_PING, P_LN2, 10, P_LN3, 100, P_MORPH, GP_OSC)},
    {.name = "TALKER", TRIM(4), .e = {10, 75, 50, 80, 4, 30, 0, 0}, .env = {2, 64, 127, 40}, FX(0, 10, 30, 40), .mono = 1 | TAG(LEAD),
     MODS(P_LN1, GT_FWD, P_LN2, 35, P_LN3, 127, P_MORPH, GP_OSC)},
    {.name = "VOXBASS", TRIM(2), .e = {12, 78, 30, 80, 0, 0, 0, 0}, .env = {0, 64, 127, 20}, FX(0, 0, 0, 10), .mono = 1 | TAG(BASS),
     PAT(2), MODS(P_LN1, GT_FREEZE, P_MORPH, GP_OSC, P_DXIMG, -5)},
    {.name = "WHISPER", TRIM(10), .e = {13, 20, 60, 100, 40, 100, 10, 0}, .env = {40, 64, 127, 80}, FX(0, 30, 30, 70), .mono = TAG(PAD),
     PAT(5), MODS(P_LN1, GT_FWD, P_LN2, 15, P_LN3, 127)},
    /* (beta17) on the mix (SLOT MST): a granular delay, FEEDBACK its echoes; HALO with SHIMMER, each echo higher */
    {.name = "ECHOES", .e = {17, 40, 50, 70, 30, 90, 0, 0}, .env = {20, 64, 127, 60}, FX(0, 20, 20, 50), .mono = TAG(FX),
     MODS(P_LN1, GT_FWD, P_LN2, 0, P_LN7, 127 - 80)},
    {.name = "HALO", .e = {17, 20, 85, 90, 40, 127, 0, 0}, .env = {40, 64, 127, 90}, FX(0, 30, 30, 70), .mono = TAG(FX),
     MODS(P_LN1, GT_FWD, P_LN2, 0, P_LN7, 127 - 90, P_DRIFT, 127 - 70)},
};

#define GR_N 6u                                         /* grains a voice (more asked: DENSITY waits for one to end) */
typedef struct {
    uint32_t pos;                    /* Q16 frames */
    int32_t inc;                     /* Q16 frames a sample (< 0 backwards) */
    uint16_t age, len;               /* samples */
    uint32_t wk;                     /* (beta27) the window's step a sample, 512 << 12 / len, rounded up: no divide */
    int8_t pan;
    uint8_t on;
    uint8_t lv;                      /* (beta45) FEEDBACK on a slot: the grain's level, 255 full, each repeat lower */
    uint32_t p0;                     /* .. where it began (a repeat from there) */
    srd_t r;
} grain_t;
#define GR_CAP 16u                                      /* (beta27) grains a part at once, its voices together (the CPU:
                                                         * a chord of four dense clouds was 24 readers) */
#define GR_NV 4u                                        /* GRAIN's voices (.poly: trk_nvoice never gives it more) */
static grain_t ear_gr[NTRK][GR_NV][GR_N];
#define GR_VI(T_, V_) ((uint32_t)((V_) - (T_)->v))
#define GRS(T_, V_) (ear_gr[(uint32_t)((T_) - trk) % NTRK][GR_VI(T_, V_) % GR_NV])
static uint32_t gr_live_w[2];                           /* the ring's write count this block (each core) */

static uint32_t grain_slot(const track_t *t) { return (uint32_t)clamp(t->p[P_E0], 0, GR_MST); }
static const smp_t *gr_smp(uint32_t sl) { return smp_get(sl < SMP_LIVE ? sl : SMP_LIVE); }
static void grain_note_on(struct track *t, voice_t *v)
{
    ear_v_t *ev = EV(t, v);
    grain_t *g = GRS(t, v);
    const smp_t *s = gr_smp(grain_slot(t));
    uint32_t k;
    memset(ev, 0, sizeof *ev);
    if (GR_VI(t, v) >= GR_NV) {                         /* (never: a voice past GRAIN's four has no grains) */
        ev->done = 1;
        return;
    }
    for (k = 0; k < GR_N; k++)
        g[k].on = 0;
    ev->slot[0] = (uint8_t)grain_slot(t);
    ev->pos[0] = s && s->fr ? (uint32_t)clamp(t->p[P_E1], 0, 127) * s->fr / 128u << 16 : 0u;
    ev->td.hold = -1;                                      /* (the next grain: at once; OSC: its phase about to wrap) */
    ear_last_note[(uint32_t)(t - trk) % NTRK] = v->note;
    ear_fs[(uint32_t)(t - trk) % NTRK].age = 0;
    ear_mo_n[(uint32_t)(t - trk) % NTRK]++;
}

/* the window at age (wk: its step, grain_t.wk), Q15 (a: the grain's phase 0 .. 512) */
static inline int32_t gr_win(uint32_t w, uint32_t age, uint32_t wk)
{
    uint32_t a = (age * wk) >> 12;
    int32_t s;
    if (a > 512u)
        a = 512u;
    switch (w) {
    case GW_TRI: return (int32_t)(a < 256u ? a : 512u - a) << 7;
    case GW_PERC: return a < 32u ? (int32_t)a << 10 : (int32_t)((512u - a) * 32767u / 480u);   /* (fast up, down slow) */
    case GW_SWELL: return a > 480u ? (int32_t)(512u - a) << 10 : (int32_t)(a * 32767u / 480u);
    default: s = SINE[a]; return (s * s) >> 15;
    }
}

static void grain_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    ear_v_t *ev = EV(t, v);
    grain_t *gs = GRS(t, v);
    const int16_t *p = t->p;
    uint32_t sl = ev->slot[0], ti = (uint32_t)(t - trk) % NTRK, i, k, off = ear_off();
    const smp_t *s = gr_smp(sl);
    uint32_t shim = gr_amt(t, GX_SHIM), fr, F, base, travel, len, every, win, osc = (uint32_t)ear_x(t, GRAIN_X, GX_PLAY) == GP_OSC, oinc = m->inc;
    int32_t spray, spread, det, rev, gain;
    int live = sl >= SMP_LIVE;
    uint32_t re = 0, rc = 0, busy, fbs = live || osc ? 0u : gr_amt(t, GX_FB) * 115u / 127u;   /* (beta45: FEEDBACK on a
                                                         * slot, each repeat's level: up to 90 %, Q7) */
    if (GR_VI(t, v) >= GR_NV) {
        ev->done = 1;
        return;
    }
    if (!s || !s->fr)
        return;
    fr = s->fr;
    F = fr << 16;
    base = ear_rate(m->inc, s, 0);
    travel = (uint32_t)ear_x(t, GRAIN_X, 0);
    win = (uint32_t)ear_x(t, GRAIN_X, 3);
    {
        int32_t sz = clamp(p[P_E2], 0, 127), dn = clamp(p[P_E3], 0, 127);
        len = 441u + 441u * (uint32_t)(sz * sz) / 300u;   /* 10 .. 550 ms */
        if (len > 65000u) len = 65000u;
        every = FS / (2u + (uint32_t)(dn * dn) / 80u); /* 2 .. 203 grains a second */
        if (every < 32u) every = 32u;
        if (osc) {                                      /* OSC: a grain a period, SIZE 1 .. 6 periods; at the
                                                         * formant's rate (as recorded, TUNE's key not in it) */
            uint32_t per = 0xFFFFFFFFu / (oinc | 1u), np = 1u + (uint32_t)sz * 5u / 127u;
            len = per * np;
            if (len > 65000u) len = 65000u;
            if (len < 8u) len = 8u;
            base = (uint32_t)(umul64(65536u >> s->sh, ear_ratio(ear_x(t, GRAIN_X, GX_FORM) * 16)) >> 16);
            gain = 65536 / (int32_t)(np + 1u);          /* (the windows overlapping np deep, in phase: they add) */
            if (gain > 30000) gain = 30000;
        } else
        {   /* (beta45) FORMANT in CLOUD: the grains transposed (+-2 octaves), the place and the time as they were */
            int32_t fo = ear_x(t, GRAIN_X, GX_FORM);
            if (fo)
                base = (uint32_t)(umul64(base, ear_ratio(fo * 16)) >> 16);
        }
        if (!osc)
        {   /* (the overlap: grains at random places add as its square root; the cloud about as loud at any DENSITY) */
            uint32_t ov = len * 16u / every, r = 1;
            if (ov > GR_N * 16u)
                ov = GR_N * 16u;
            while (r * r < ov)
                r++;
            gain = 30000 * 8 / (8 + (int32_t)r * 2);
        }
    }
    spray = clamp(p[P_E4], 0, 127);
    spread = clamp(p[P_E5], 0, 127);
    det = clamp(p[P_E6], 0, 127);
    rev = clamp(p[P_E7], 0, 127);
    /* the voice's place: travel (a block at a time) */
    {
        uint32_t lo = (uint32_t)clamp(p[P_E1], 0, 127) * fr / 128u, w = ((uint32_t)ear_x(t, GRAIN_X, 2) * (fr - lo)) / 127u;
        uint32_t sp = (uint32_t)ear_x(t, GRAIN_X, 1), mv = ((sp * sp * 65536u / 16129u) * n) >> s->sh;   /* Q16 frames a
                                                         * block: 127 as fast as it was recorded */
        if (w < 64u) w = 64u;
        if (live) {                                     /* LIVE: POS is how far back, the ring moving under it */
            ev->pos[0] = (uint32_t)(512u + (uint32_t)clamp(p[P_E1], 0, 127) * (fr - 2048u) / 127u) << 16;
        } else if (travel == GT_FREEZE || !sp) {
            ev->pos[0] = lo << 16;
        } else if (travel != GT_RAND) {
            uint32_t pos = ev->pos[0], L = lo << 16, H = (lo + w) << 16;
            if (H > F) H = F;
            if (pos < L || pos >= H) pos = L;
            if (travel == GT_FWD || (travel == GT_PING && !ev->dir)) {
                pos += mv;
                if (pos >= H) {
                    if (travel == GT_PING) { pos = H - 65536u; ev->dir = 1; }
                    else pos = L + (pos - H) % (H - L);
                }
            } else {
                if (pos < L + mv) {
                    if (travel == GT_PING) { pos = L; ev->dir = 0; }
                    else pos = H - 65536u;
                } else
                    pos -= mv;
            }
            ev->pos[0] = pos;
        }
        ev->lo = (uint16_t)lo;
        ev->hi = (uint16_t)(lo + w > fr ? fr : lo + w);
    }
    if (live) {
        smp_live_want = 1;
        if (sl == GR_MST)
            smp_live_src = 1;
        if (travel == GT_FREEZE && ev->age >= 4410u)    /* (beta128: the ring held 100 ms after the note: what was
                                                         * playing then, not the silence from before) */
            smp_live_hold = 1;
        if (ev->age < 60000u) ev->age = (uint16_t)(ev->age + n);
    }
    {
        for (k = 0; k < GR_NV; k++)                     /* (beta100: the live voices' grains only: a finished voice's
                                                         * stayed counted and took the 4th note's whole budget) */
            if (t->v[k].active) {
                const grain_t *vg = ear_gr[ti][k];
                for (i = 0; i < GR_N; i++)
                    re += vg[i].on;
            }
        busy = re;
        if (v->stage == 3u)                             /* (a voice let go: half of them while another is held, the
                                                         * held ones first; alone, its cloud goes on through ENV's
                                                         * release: beta31) */
            for (k = 0; k < NVOICE; k++)
                if (&t->v[k] != v && t->v[k].active && t->v[k].stage != 3u) {
                    busy += GR_CAP / 2u;
                    break;
                }
        re = 0;
    }
    for (i = 0; i < n; i++) {
        int32_t acc = 0, al = 0, ar = 0;
        grain_t *g = 0;
        if (osc) {                                      /* OSC: a period's phase, its wrap the next grain (none free:
                                                         * the oldest gives way) */
            uint32_t ph = (uint32_t)ev->td.hold, q = ph + oinc;
            ev->td.hold = (int32_t)q;
            if (q < ph && (ear_alt[ti][1] <= 0 || (ear_rand(ti) >> 25) * 100u >= (uint32_t)ear_alt[ti][1] * 128u)) {
                uint32_t old = 0;                       /* (beta45: SKIP, DENSITY's knob in OSC: a period's grain
                                                         * left out at its odds; sputter, a lower octave) */
                for (k = 0; k < GR_N && !g; k++)
                    if (!gs[k].on)
                        g = &gs[k];
                for (k = 0; k < GR_N && !g; k++)
                    if (gs[k].age >= gs[old].age)
                        old = k;
                if (!g)
                    g = &gs[old];
            }
        } else if (ev->td.hold <= 0 && busy < GR_CAP)      /* a grain due: a free one (none: it waits for one to end, a
                                                         * window never cut short; the part's GR_CAP the same) */
            for (k = 0; k < GR_N && !g; k++)
                if (!gs[k].on)
                    g = &gs[k];
        if (g) {
            uint32_t r = ear_rand(ti), pos, j, iv;
            if (!osc)
                ev->td.hold = (int32_t)every;
            if (live) {
                uint32_t back = ev->pos[0] >> 16, w = gr_live_w[MC_CPU() & 1u];
                back += (uint32_t)spray * spray * (r & 1023u) / 16129u * 4u;
                if (back > fr - 256u) back = fr - 256u;
                pos = ((w + fr - back % fr) % fr) << 16;
            } else if (travel == GT_RAND) {
                pos = ((uint32_t)ev->lo + (r >> 8) % ((uint32_t)ev->hi - ev->lo + 1u)) << 16;
            } else {
                int32_t j2 = (int32_t)((r >> 10) & 4095u) - 2048, span = (int32_t)(fr >> 1) * spray / 127 * spray / 127;
                int32_t f0 = (int32_t)(ev->pos[0] >> 16) + j2 * span / 2048;
                f0 %= (int32_t)fr;
                pos = (uint32_t)(f0 < 0 ? f0 + (int32_t)fr : f0) << 16;
            }
            iv = base;
            if (det) {                                  /* DETUNE: up to a semitone either way; past 96 an octave up */
                int32_t a = det * 30, dj = (int32_t)((r >> 3) % (uint32_t)(2 * a + 1)) - a;
                iv = (uint32_t)((int32_t)iv + (((int32_t)(iv >> 4) * dj) >> 12));
                if (det > 96 && (r & 3u) == 0u)
                    iv <<= 1;
            }
            if (shim && (ear_rand(ti) >> 25) < shim)   /* SHIMMER: grains an octave up, at its odds (on LIVE / MST with
                                                         * FEEDBACK: up again each time round, a cascade) */
                iv <<= 1;
            if (iv > (8u << 16)) iv = 8u << 16;
            g->inc = (rev && (uint32_t)((r >> 20) & 127u) < (uint32_t)rev) ? -(int32_t)iv : (int32_t)iv;
            {   /* (beta44, the owner: "shimmer y spray estan generando ruido") on a slot a grain fits in the sample: it
                 * used to wrap at the end into the start (the tail into the attack, a click a grain: SPRAY's grains
                 * anywhere, SHIMMER's twice as fast, the more of them); now moved in from the end (or the start,
                 * backwards), and shorter when the sample is (its whole window still): no seam. The ring (LIVE, MST)
                 * wraps as before */
                uint32_t gl = len;
                if (!live && !osc) {
                    uint64_t need = (uint64_t)gl * iv + 65536u;   /* (Q16 frames it reads, and the next for the lerp) */
                    if (need >= F) {
                        gl = (uint32_t)((F - 65536u) / iv);
                        if (gl < 64u) gl = 64u;
                        pos = g->inc > 0 ? 0u : F - 65536u;
                    } else if (g->inc > 0 && pos + need > F)
                        pos = F - (uint32_t)need;
                    else if (g->inc < 0 && pos < need)
                        pos = (uint32_t)need;
                }
                g->pos = pos;
                g->len = (uint16_t)gl;
                g->wk = ((512u << 12) + gl - 1u) / gl;
            }
            busy++;
            g->age = 0;
            j = (r >> 24) & 127u;
            g->pan = (int8_t)(((int32_t)j - 64) * spread / 127);
            g->r.ok = 0;
            g->on = 1;
            g->lv = 255u;
            g->p0 = g->pos;
        }
        if (!osc && ev->td.hold > 0)
            ev->td.hold--;
        for (k = 0; k < GR_N; k++) {
            grain_t *gg = &gs[k];
            int32_t x;
            uint32_t q, op;
            if (!gg->on)
                continue;
            x = srd_lerp(&gg->r, s, gg->pos, 1);
            if (live) {                                 /* (what it reads: smp.c's loop calibration) */
                re += (uint32_t)(x * x) >> 10;
                rc++;
            }
            x = mulq15(x, gr_win(win, gg->age, gg->wk));
            if (gg->lv < 255u)
                x = (x * gg->lv) >> 8;
            op = gg->pos;
            q = gg->pos + (uint32_t)gg->inc;
            if (gg->inc > 0 && q >= F) q -= F;
            else if (gg->inc < 0 && gg->pos < (uint32_t)-gg->inc) q += F;
            gg->pos = q;
            if (++gg->age >= gg->len || (!live && !osc && (gg->inc > 0 ? q < op : q > op))) {   /* (beta44: a
                                                         * slot's grain ends rather than wraps) */
                uint32_t nl = (uint32_t)gg->lv * fbs >> 7;
                if (fbs && nl >= 20u) {                 /* (beta45) FEEDBACK on a slot: the grain again from where it
                                                         * began, lower each time (a granular echo); SHIMMER: an octave
                                                         * up at its odds, the cascade LIVE has */
                    gg->lv = (uint8_t)nl;
                    gg->pos = gg->p0;
                    gg->age = 0;
                    gg->r.ok = 0;
                    if (shim && (ear_rand(ti) >> 25) < shim && gg->len >= 128u && (gg->inc > 0 ? gg->inc : -gg->inc) < (4 << 16)) {
                        gg->inc *= 2;
                        gg->len = (uint16_t)(gg->len / 2u);
                        gg->wk = ((512u << 12) + gg->len - 1u) / gg->len;
                    }
                } else {
                    gg->on = 0;
                    busy--;
                }
            }
            acc += x;                                   /* (beta27: GAIN and the amplitude once a sample, on the
                                                         * sums: the centre, the left side, the right) */
            if (gg->pan > 0)
                al += x * gg->pan;
            else if (gg->pan < 0)
                ar -= x * gg->pan;
        }
        if (acc | al | ar) {
            int32_t a = voice_amp(gain, m, i) >> 3;     /* (GAIN Q15, its amplitude: Q12, the sums < 2^18 under it) */
            out[i] += (acc * a) >> 12;
            if (al)
                dx_sl[off + i] += ((al >> 6) * a) >> 12;
            if (ar)
                dx_sr[off + i] += ((ar >> 6) * a) >> 12;
        }
    }
    if (rc) {
        uint32_t c = MC_CPU() & 1u;
        smp_gm_re[c] += re;
        smp_gm_rc[c] += rc;
    }
}
static void grain_block(struct track *t)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    if (grain_slot(t) >= SMP_LIVE) {                    /* (beta17) on the ring: out of what it takes but through
                                                         * FEEDBACK (smp.c smp_gm_post), from the next block */
        smp_gm_next[MC_CPU() & 1u] |= (uint8_t)(1u << ti);
        uint32_t fb = gr_amt(t, GX_FB) * 4014u / 127u, c = MC_CPU() & 1u;   /* (Q12: each echo against the one
                                                         * before, 100 % 0.98; smp.c calibrates the loop) */
        if (fb > smp_gm_fbn[c])
            smp_gm_fbn[c] = (uint16_t)fb;
    }
    gr_live_w[MC_CPU() & 1u] = smp_live_w() % smp[SMP_LIVE].fr;
    if (grain_slot(t) >= SMP_LIVE && ear_x(t, GRAIN_X, 0) == GT_FREEZE) {   /* (beta128) FREEZE on the ring: it runs
                                                         * before a note, there is something to hold */
        smp_live_want = 1;
        if (grain_slot(t) == GR_MST) smp_live_src = 1;
    }
    if (clamp(t->p[P_E5], 0, 127))
        ear_sides();
}

static uint32_t grain_post(struct track *t, int32_t *out, uint32_t n)   /* (beta44) MORPH */
{
    uint32_t k, live = 0;
    for (k = 0; k < NVOICE; k++)
        live |= t->v[k].active;
    return ear_morph(t, out, n, live);
}

static const engine_t ENG_GRAIN = {
    .name = "GRAIN",
    .page_title = {"CLOUD", "SPRAY", "TRAVEL", "REC", "OSC FB"},
    .edit = {
        {"SLOT", F_ENUM, 0, GR_MST, 9, N_EAR_SLOT},
        {"POS", F_PCT, 0, 127, 0, 0},
        {"SIZE", F_PCT, 0, 127, 64, 0},
        {"DENSITY", F_PCT, 0, 127, 80, 0},
        {"SPRAY", F_PCT, 0, 127, 20, 0},
        {"SPREAD", F_PCT, 0, 127, 80, 0},
        {"DETUNE", F_PCT, 0, 127, 0, 0},
        {"REVERSE", F_PCT, 0, 127, 0, 0},
    },
    .xd = GRAIN_X,
    .nx = 12,
    .presets = GRAIN_PRESETS,
    .npresets = sizeof GRAIN_PRESETS / sizeof GRAIN_PRESETS[0],
    .knob = {P_E1, P_E2, P_E3, P_E4},
    .poly = GR_NV,
    .sampled = 1,
    .note_on = grain_note_on,
    .render = grain_render,
    .block = grain_block,
    .post = grain_post,
};
