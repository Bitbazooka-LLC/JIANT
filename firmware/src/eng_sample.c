/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) SAMPLER, engine 4 (ENGI_SAMPLE): a slot of smp.c played from the keys (docs/JIANT-EAR.es.md).
 *
 * EDIT 1 SAMPLE  SLOT, START, LENGTH, MODE      EDIT 2 WARP  TUNE, FEEDBK, TONE, DESTROY
 * EDIT 3 KEYS    KEYS, SLICES, SPREAD, CHOKE    EDIT 4 LOOP  FINE, SCAN, VARY, CYCLES
 * EDIT 5 SHAPE   XFADE, STRETCH, SHIFT, CONTRAST
 *
 * (beta17) SHAPE, as DRUM-S's (docs/JIANT-EAR.es.md 0.26): the note's first 10 ms as recorded, then the sample in two
 * grains half a grain apart (46 ms): STRETCH its time (x 0.25 .. x 4) and SHIFT its pitch (+-24 semitones) apart, the
 * key's pitch both as before; both 0: the sample read as before. Not on REV and PING (read as before). CONTRAST: up,
 * the quiet parts of the note down (a tighter, gated sound); down, they come up (the tail held up to x 8, never over
 * its loudest). Old projects held 127 in these slots (no knob there): read back as 0 (ear.c ear_fit_x)
 *
 * XFADE (LOOP, docs/JIANT-EAR.es.md 0.7): the loop's end crossfades into its start (up to half the region, equal
 * gain), so any piece loops without a click: the first time round from START; after it, from START + the fade (what
 * the fade already played), the end fading into the start's first frames each time round.
 *
 * MODE: ONE plays the region to its end (the key let go or not), GATE while held, LOOP and PING (back and forth) while
 * held, REV backwards to its start, SLICE: the region cut in SLICES, each key its slice (C4 the first). KEYS: PITCH the
 * key's pitch (C4 the slot's root), FIXED every key at the root (TUNE still), SLOTS each key its own slot (C4 slot 1 ..
 * D#5 slot 16, the region and the mode the same). CHOKE: a new note cuts the ones sounding (an open hat, a vocal chop).
 * SPREAD: each voice its own place, left and right. FEEDBK: feedback FM on the part, its index from the last note's pitch (ear.c). REC
 * records into SLOT (the page's DO = REC; SAVE keeps every recording in the flash, RESET gives the slot back its own) */
static const char *const N_SMP_MODE[] = {"ONE", "GATE", "LOOP", "PING", "REV", "SLICE", "BEAT", "CHOP", "FREEZE", 0};
enum { SM_ONE, SM_GATE, SM_LOOP, SM_PING, SM_REV, SM_SLICE, SM_BEAT, SM_CHOP, SM_FRZ, SM_N };
/* (beta123, the owner: Koala Sampler's "Quantum looping", its stretch without an end) FREEZE: the region played as GATE;
 * near its end (a grain before it) the sound held there for as long as the key is: two grains at the reading's own
 * rate begin again and again round that place, each up to half a grain earlier (its texture, never a loop heard), the
 * time stood still. The ENVELOPE's SUSTAIN and REL shape it, as Koala's DECAY; STRETCH and SHIFT as before until then
 * (ev->bst: 1 once frozen) */
/* (beta80) CHOP, the owner: "un modo tipo sampler tradicional con autochopeo y que cada tecla toque un pedazo del sample;
 * cuando terminan los pedazos empieza de nuevo una octava arriba y lo mismo para abajo". The region cut at its hits (up
 * to SLICES of them, the strongest; none: SLICES even cuts), C4 the first piece, each key up the next; past the last the
 * first again an octave up, below C4 the last ones an octave down, and so on. Each piece played as SLICE's (to its end,
 * CHOKE, the envelope) */
/* (beta80) BEAT, the owner: "cuantizar directamente el sample para que caigan los transients a tempo, y que el teclado lo
 * transponga pero no cambie su velocidad, con un selector de resolucion". The region cut at its hits (CHOP's finder:
 * smp_bank.c fills bt_c in the main loop, up to BT_N a slot), its length taken as the nearest power of two of beats at
 * the tempo, each hit's place in it moved onto GRID (1/4 .. 1/32, the SLICES knob in BEAT): while the key holds, each
 * piece starts on its step, read from its hit at the key's pitch (up: it ends sooner, a gap; down: the next one cuts
 * it), round again at the end. The tempo the song's whatever the key; a piece in 32 samples (no click), out in 64.
 * Fewer than two hits (a pad, a voice): even pieces, one a step (up to 16) */
#define BT_N 16u
static struct { const uint8_t *d; uint16_t fr; uint8_t n, mx; uint16_t at[BT_N]; } bt_c[NTRK];   /* the hits' blocks (mx:
                                                         * as many as asked: BEAT BT_N, CHOP SLICES) */
static uint32_t div_samples(uint32_t div);              /* (fx.c) */
static const char *const N_BT_GRID[] = {"1/4", "1/8", "1/16", "1/32", 0};   /* (SLICES' value, 2 .. 16, split over them) */
#define BT_GRID(T_) ((uint32_t)(clamp((T_)->p[P_LN2], 2, 16) - 2) * 4u / 15u)   /* (N_DTIME: 1/4 .. 1/32) */
static const char *const N_SMP_CYC[] = {"OFF", "1", "2", "4", "8", 0};
static const char *const N_SMP_KEYS[] = {"PITCH", "FIXED", "SLOTS", 0};
enum { SK_PITCH, SK_FIXED, SK_SLOTS };
static const param_desc_t SAMPLE_X[12] = {
    {"KEYS", F_ENUM, 0, 2, 0, N_SMP_KEYS},
    {"SLICES", F_INT, 2, 16, 8, 0},
    {"SPREAD", F_PCT, 0, 127, 0, 0},
    {"CHOKE", F_ENUM, 0, 1, 0, N_EAR_ONOFF},
    /* (beta80) EDIT 4 LOOP, the owner: "bajando el length a 2 o 3 funciona bien, ... un fine tuning de largo para afinar
     * la nota": a region a few periods long, looped, is a wave (the voices as wavetables). FINE the region's length x
     * 0.5 .. 1.5 (128 steps); CYCLES the region one, two, four or eight periods of the slot's root long (the loop then
     * plays the key in tune; the MODE a LOOP), FINE detuning it; SCAN the region moving on through the sample while
     * held (100: as fast as it was recorded), round to START at the end; VARY each note's region a place of its own
     * after START, at random (each note another vowel). Their max under 127: an old project's 127 (JIANT FM's, no knob
     * there) back to 0 (ear.c ear_fit_x); the REC page these held before (SRC BARS RATE DO: 1 2 1 0) next to nothing */
    {"FINE", F_BIPCT, -64, 63, 0, 0},
    {"SCAN", F_PCT, 0, 100, 0, 0},
    {"VARY", F_PCT, 0, 100, 0, 0},
    {"CYCLES", F_ENUM, 0, 4, 0, N_SMP_CYC},
    {"XFADE", F_PCT, 0, 127, 20, 0},
    {"STRETCH", F_BIPCT, -64, 63, 0, 0},                /* (beta17: P_DXIMG, P_LN7, P_DRIFT) */
    {"SHIFT", F_SEMI, -24, 24, 0, 0},
    {"CONTRAST", F_BIPCT, -64, 63, 0, 0},
};
#define SX_FINE 4u
#define SX_SCAN 5u
#define SX_VARY 6u
#define SX_CYC 7u
#define SX_XFADE 8u
#define SX_STRETCH 9u
#define SX_SHIFT 10u
#define SX_CONTR 11u
#define SMP_GL 2048u                                     /* SHAPE's grains: 46 ms (a tone's pitch moved: long ones) */

static const preset_t SAMPLE_PRESETS[] = {
    {.name = "KEYS", TRIM(-1), .e = {8, 0, 127, SM_GATE, 0, 0, 0, 0}, .env = {0, 64, 127, 40}, FX(0, 10, 16, 30), .mono = TAG(KEYS)},
    {.name = "PAD", TRIM(-2), .e = {9, 0, 127, SM_LOOP, 0, 0, -8, 0}, .env = {60, 64, 127, 80}, FX(0, 40, 20, 60), .mono = TAG(PAD),
     MODS(P_LN3, 70)},
    {.name = "VOX", TRIM(-4), .e = {10, 0, 127, SM_LOOP, 0, 0, 0, 0}, .env = {20, 64, 127, 60}, FX(0, 30, 20, 50), .mono = TAG(VOX)},
    {.name = "BASS", TRIM(-6), .e = {11, 0, 127, SM_GATE, 0, 0, -12, 0}, .env = {0, 64, 127, 18}, .mono = 1 | TAG(BASS),
     FX(0, 0, 0, 10), PAT(2)},
    {.name = "BELL", TRIM(11), .e = {12, 0, 127, SM_ONE, 0, 0, 6, 0}, .env = {0, 64, 127, 127}, FX(0, 20, 30, 50), .mono = TAG(BELL),
     PAT(7)},
    {.name = "CHOP", TRIM(4), .e = {14, 0, 127, SM_CHOP, 0, 0, 0, 0}, .env = {0, 64, 127, 127}, FX(0, 0, 10, 20), .mono = TAG(DRUM),
     PAT(9), MODS(P_LN4, 1)},
    {.name = "LOFI", TRIM(1), .e = {8, 0, 127, SM_GATE, -12, 0, -28, 70}, .env = {0, 64, 127, 40}, FX(10, 20, 30, 40), .mono = TAG(KEYS)},
    {.name = "RESO", TRIM(-7), .e = {13, 0, 127, SM_LOOP, 0, 96, 0, 0}, .env = {30, 64, 127, 60}, FX(0, 20, 20, 50), .mono = TAG(FX)},
    {.name = "RESAMPLE", TRIM(6), .e = {15, 0, 127, SM_ONE, 0, 0, 0, 0}, .env = {0, 64, 127, 127}, FX(0, 0, 0, 20), .mono = TAG(FX),
     },
    /* (beta17) SHAPE: the PAD four times as long, its pitch the key's; the KEYS an octave up, the time kept, tight */
    {.name = "SLOWPAD", TRIM(-9), .e = {9, 0, 127, SM_ONE, 0, 0, -6, 0}, .env = {40, 64, 127, 127}, FX(0, 30, 20, 60), .mono = TAG(PAD),
     MODS(P_DXIMG, 63)},
    {.name = "OCTKEYS", TRIM(14), .e = {8, 0, 127, SM_GATE, 0, 0, 0, 0}, .env = {0, 64, 127, 40}, FX(0, 10, 16, 30), .mono = TAG(KEYS),
     MODS(P_LN7, 12, P_DRIFT, 40)},
    /* (beta80) the voices as waves (EDIT 4 LOOP): a loop CYCLES periods long, in tune (2: an octave down, 4: two; TUNE
     * +12 back up one), SCAN moving it through the voice (its vowels as a wavetable's frames), VARY each note another
     * place; START on each voice's loudest vowels */
    {.name = "VOXWAVE", .e = {8, 98, 127, SM_LOOP, 12, 0, 0, 0}, .env = {2, 64, 127, 40}, FX(0, 10, 25, 30), .mono = 1 | TAG(LEAD),
     MODS(P_LN6, 10, P_WDUST, 2, P_MORPH, 40)},
    {.name = "CHOIR", .e = {10, 70, 127, SM_LOOP, 12, 0, -10, 0}, .env = {50, 64, 127, 80}, FX(0, 40, 20, 60), .mono = TAG(PAD),
     MODS(P_LN3, 90, P_LN6, 8, P_WRDEP, 40, P_WDUST, 2, P_MORPH, 60)},
    {.name = "THROAT", .e = {12, 70, 127, SM_LOOP, -12, 0, -25, 0}, .env = {0, 64, 127, 20}, FX(0, 0, 0, 10), .mono = 1 | TAG(BASS),
     PAT(2), MODS(P_LN6, 30, P_WDUST, 1, P_MORPH, 30)},
    {.name = "VOWELS", .e = {13, 0, 127, SM_LOOP, 12, 0, 0, 0}, .env = {0, 64, 100, 30}, FX(0, 10, 20, 30), .mono = TAG(KEYS),
     PAT(6), MODS(P_WRDEP, 60, P_WDUST, 2, P_MORPH, 30)},
    /* (beta80) BEAT: the loops' hits on the tempo's grid, the keys their pitch alone */
    {.name = "ONGRID", .e = {14, 0, 127, SM_BEAT, 0, 0, 0, 0}, .env = {0, 64, 127, 10}, FX(0, 0, 10, 15), .mono = 1 | TAG(DRUM),
     MODS(P_LN2, 11)},
    {.name = "BEATSHFT", .e = {15, 0, 127, SM_BEAT, -5, 0, -10, 0}, .env = {0, 64, 127, 10}, FX(10, 0, 20, 20), .mono = 1 | TAG(DRUM),
     MODS(P_LN2, 5)},
    {.name = "MOUTHS", .e = {13, 4, 127, SM_LOOP, 12, 0, -5, 0}, .env = {30, 64, 127, 70}, FX(0, 30, 30, 60), .mono = TAG(PAD),
     MODS(P_LN3, 60, P_LN6, 40, P_WDUST, 2, P_MORPH, 40)},
};

static uint32_t sample_slot(const track_t *t, uint32_t note)
{
    return ear_x(t, SAMPLE_X, 0) == SK_SLOTS ? (note + 128u - 60u) % SMP_N : (uint32_t)clamp(t->p[P_E0], 0, 15);
}
/* (beta128, the owner: "fijate que el modo freeze funcione") FREEZE's place: the last of the region still a quarter as
 * loud as its loudest (a block's first frame, 256 looks at most), not its end, often its silence; a short one its third */
static uint32_t smp_frz_at(const smp_t *s, uint32_t lo, uint32_t hi)
{
    uint32_t b0 = lo / SMP_BLK + 1u, b1 = hi / SMP_BLK, st, j, last = b0;
    int32_t m = 1, a[256], k = 0, n;
    if (b1 < b0 + 8u) return lo + (hi - lo) / 3u;
    st = (b1 - b0 + 255u) / 256u;
    for (j = b0; j < b1 && k < 256; j += st, k++) {
        int32_t v = s->fmt == SMP_ULAW ? EAR_ULAW[s->d[j * SMP_BLK]] : (int16_t)(s->d[j * SMP_BB] | s->d[j * SMP_BB + 1u] << 8);
        a[k] = v < 0 ? -v : v;
        if (a[k] > m) m = a[k];
    }
    for (n = 0; n < k; n++)
        if (a[n] * 4 >= m) last = b0 + (uint32_t)n * st;
    return last * SMP_BLK;
}
static void sample_note_on(struct track *t, voice_t *v)
{
    ear_v_t *ev = EV(t, v);
    const int16_t *p = t->p;
    uint32_t mode = (uint32_t)clamp(p[P_E3], 0, SM_N - 1), slot = sample_slot(t, v->note), fr, lo, hi, ti = (uint32_t)(t - trk);
    int32_t oct16 = 0;
    const smp_t *s = smp_get(slot);
    memset(ev, 0, sizeof *ev);
    ev->slot[0] = (uint8_t)slot;
    ev->mode = (uint8_t)mode;
    ear_last_note[ti % NTRK] = v->note;
    ear_fs[ti % NTRK].age = 0;
    ear_mo_n[ti % NTRK]++;                              /* (beta44: MORPH's TO from its start) */
    if (!s || !s->fr) {
        ev->done = 1;
        return;
    }
    fr = s->fr;
    lo = (uint32_t)clamp(p[P_E1], 0, 127) * fr / 128u;
    hi = lo + ((uint32_t)clamp(p[P_E2], 0, 127) + 1u) * (fr - lo) / 128u;
    if (mode == SM_SLICE) {                             /* the key's slice of the region */
        uint32_t ns = (uint32_t)ear_x(t, SAMPLE_X, 1), k = (v->note + 128u - 60u) % ns, w = hi - lo;
        hi = lo + (k + 1u) * w / ns;
        lo = lo + k * w / ns;
    }
    else if (mode == SM_BEAT)                           /* (beta80: the whole region, its pieces sample_beat's) */
        ;
    else if (mode == SM_CHOP) {                         /* (beta80) the key's piece, the octave it wraps into */
        uint32_t fs[BT_N + 1u], np = 1, k, ns = (uint32_t)ear_x(t, SAMPLE_X, 1), tk = ti % NTRK;
        int32_t dn = (int32_t)v->note - 60, oc;
        fs[0] = lo;
        if (bt_c[tk].d == s->d && bt_c[tk].fr == fr && bt_c[tk].mx == ns && bt_c[tk].n >= 2u)
            for (k = 0; k < bt_c[tk].n && np < ns; k++) {   /* (SLICES pieces at most; a hit within 30 ms of the
                                                         * one before (the region's start a piece's) part of it) */
                uint32_t f = (uint32_t)bt_c[tk].at[k] * SMP_BLK, gap = (30u * (44100u >> s->sh)) / 1000u;
                if (f > fs[np - 1u] + gap && f + gap < hi) fs[np++] = f;
            }
        if (np < 2u)                                    /* (no hits: SLICES even cuts) */
            for (np = 1; np < ns; np++) fs[np] = lo + np * (hi - lo) / ns;
        fs[np] = hi;
        oc = dn >= 0 ? dn / (int32_t)np : -((-dn + (int32_t)np - 1) / (int32_t)np);
        k = (uint32_t)(dn - oc * (int32_t)np);
        lo = fs[k];
        hi = fs[k + 1u];
        oct16 = oc * 192;
        ev->mode = (uint8_t)(mode = SM_SLICE);          /* (played as a slice: to its end) */
    }
    else if (ear_alt[ti % NTRK][0] > 0) {               /* (beta45) CYCLE (SLICES' knob out of SLICE): the region cut
                                                         * in 2 .. 16, each note the next one, in its MODE */
        uint32_t ns = (uint32_t)ear_alt[ti % NTRK][0] + 1u, k = ear_cyc[ti % NTRK]++ % ns, w = hi - lo;
        hi = lo + (k + 1u) * w / ns;
        lo = lo + k * w / ns;
    }
    else {                                              /* (beta80) LOOP's page: CYCLES, FINE, VARY */
        uint32_t cy = (uint32_t)ear_x(t, SAMPLE_X, SX_CYC), w = hi - lo;
        int32_t fn = ear_x(t, SAMPLE_X, SX_FINE), va = ear_x(t, SAMPLE_X, SX_VARY);
        if (cy) {                                       /* the root's period, in the slot's frames, x 1 2 4 8 */
            w = (0xFFFFFFFFu / (pitch_inc((uint32_t)(s->root * 16 + s->tn)) | 1u) >> s->sh) << (cy - 1u);
            if (mode != SM_PING)
                ev->mode = (uint8_t)(mode = SM_LOOP);
        }
        if (fn)
            w = w * (uint32_t)(128 + fn) / 128u;
        if (cy && mode == SM_LOOP) {                    /* (XFADE: round the loop from START + its fade, the period
                                                         * w - xf (sample_render, a fade of 16 frames and up): the
                                                         * region the fade longer) */
            uint32_t X = (uint32_t)ear_x(t, SAMPLE_X, SX_XFADE), wc = w * 254u / (254u - X);
            if (X * wc / 254u >= 16u)
                w = wc;
        }
        if (w < 2u) w = 2u;
        if (w > fr - lo) w = fr - lo;
        if (va && fr - lo > w)                          /* (its odds squared: low VARY near START) */
            lo += (uint32_t)(umul64(ear_rand(ti % NTRK), (uint32_t)(va * va) * (fr - lo - w) / 10000u) >> 32);
        hi = lo + w;
    }
    if (hi <= lo + 2u)
        hi = lo + 2u < fr ? lo + 2u : fr;
    ev->lo = (uint16_t)lo;
    ev->hi = (uint16_t)hi;
    if (mode == SM_FRZ)
        ev->gp[1][0] = smp_frz_at(s, lo, hi);           /* (frames: FREEZE's place, render's to hold) */
    ev->dir = mode == SM_REV;
    ev->pos[0] = (ev->dir ? hi - 1u : lo) << 16;
    {   /* SPREAD: each voice its place (alternating, further out each pair) */
        uint32_t vi = (uint32_t)(v - t->v), sp = (uint32_t)ear_x(t, SAMPLE_X, 2);
        int32_t pl = (int32_t)(16u + 16u * (vi >> 1 & 3u)) * (int32_t)sp / 127;
        ev->pan = (int16_t)(vi & 1u ? pl : -pl);
    }
    ev->cg = mode == SM_BEAT ? 0 : 4096;                /* (CONTRAST's gain from 1; BEAT: the piece's fade in) */
    ev->env = oct16;                                    /* (BEAT: the time since the note, mod the loop; CHOP: its
                                                         * octave, 16ths of a semitone) */
    ev->gph = 0;                                        /* (.. the piece it is in) */
    if (ear_x(t, SAMPLE_X, 3)) {                        /* CHOKE: the others let go, and the one-shots with them */
        uint32_t k;
        for (k = 0; k < NVOICE; k++) {
            voice_t *o = &t->v[k];
            if (o != v && o->active && o->stage < 3u) {
                o->gate = 0;
                o->stage = 3;
                EV(t, o)->lane = 1;                     /* (sample_amp: its release, not its end) */
            } else if (o != v && o->active)
                EV(t, o)->lane = 1;
        }
    }
}

/* BEAT's pieces at the tempo now: their first frames fs[] (fs[n] the region's end), their steps ts[] (samples from the
 * note); *per the loop; n */
static uint32_t bt_pieces(const track_t *t, const ear_v_t *ev, const smp_t *s, uint32_t *fs, uint32_t *ts, uint32_t *per)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, lo = ev->lo, hi = ev->hi, L = hi - lo, Ls = L << s->sh, bt = div_samples(0),
             g = div_samples(BT_GRID(t)), M = 1, n = 1, k, rq;
    if (!bt) bt = 1;
    if (!g) g = 1;
    while (M < 64u && (uint64_t)Ls * 128u > (uint64_t)M * bt * 181u)   /* (the nearest power of two: past x 1.41) */
        M <<= 1;
    *per = M * bt;
    if (!Ls) Ls = 1;
    rq = (*per / Ls) << 12 | ((*per % Ls) << 12) / Ls;   /* (the stretch, Q12: 32-bit divides alone, Ls < 2^20) */
    fs[0] = lo;
    ts[0] = 0;
    if (bt_c[ti].d == s->d && bt_c[ti].fr == s->fr && bt_c[ti].mx == BT_N && bt_c[ti].n >= 2u)
        for (k = 0; k < bt_c[ti].n && n < BT_N; k++) {
            uint32_t f = (uint32_t)bt_c[ti].at[k] * SMP_BLK, q;
            if (f <= lo + SMP_BLK || f >= hi)
                continue;
            q = (uint32_t)(umul64((f - lo) << s->sh, rq) >> 12);
            q = (q + g / 2u) / g * g;                   /* (onto the grid) */
            if (q <= ts[n - 1u] || q >= *per)
                continue;
            fs[n] = f;
            ts[n] = q;
            n++;
        }
    if (n < 2u) {                                       /* (no hits: even pieces, a step each) */
        uint32_t ne = *per / g;
        if (ne > BT_N) ne = BT_N;
        if (ne < 1u) ne = 1u;
        for (n = 1; n < ne; n++) {
            fs[n] = lo + n * L / ne;
            ts[n] = n * (*per / ne);
        }
    }
    fs[n] = hi;
    return n;
}
static void sample_beat(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m, const smp_t *s, uint32_t inc)
{
    ear_v_t *ev = EV(t, v);
    uint32_t fs[BT_N + 1u], ts[BT_N], per, np = bt_pieces(t, ev, s, fs, ts, &per), i, k = ev->gph, tt = (uint32_t)ev->env,
             off = ear_off();
    int32_t kt = ear_tone_k(clamp(t->p[P_E6], -64, 63) + 64), d = clamp(t->p[P_E7], 0, 127), g = v->vel * 258, fi = ev->cg;
    if (k >= np) k = 0;
    if (tt >= per) { tt = 0; k = 0; ev->pos[0] = fs[0] << 16; fi = 0; }
    for (i = 0; i < n; i++) {
        uint32_t pos = ev->pos[0], end = fs[k + 1u] << 16;
        int32_t x = 0;
        if (k + 1u < np && tt >= ts[k + 1u]) {          /* the next piece's step: from its hit */
            k++;
            pos = fs[k] << 16;
            end = fs[k + 1u] << 16;
            fi = 0;
        }
        if (pos < end) {
            uint32_t rem = (end - pos) >> 16;
            x = srd_lerp(&ev->r[0], s, pos, 0);
            if (rem < 64u) x = x * (int32_t)rem >> 6;
            if (fi < 32) x = x * fi >> 5;
            pos += inc;
        }
        if (fi < 32) fi++;
        if (++tt >= per) {                              /* round again */
            tt = 0;
            k = 0;
            pos = fs[0] << 16;
            fi = 0;
        }
        ev->pos[0] = pos;
        x = ear_destroy(&ev->td, ear_tone(&ev->td, x, kt), d);
        x = voice_amp(mulq15(x, g), m, i);
        if (ev->pan)
            ear_pan(out, i, x, ev->pan, off);
        else
            out[i] += x;
    }
    ev->gph = (uint16_t)k;
    ev->env = (int32_t)tt;
    ev->cg = (int16_t)fi;
}
static void sample_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    ear_v_t *ev = EV(t, v);
    const smp_t *s = smp_get(ev->slot[0]);
    const int16_t *p = t->p;
    uint32_t i, inc, tinc, rinc = 0, keys, lo, hi, mode = ev->mode, off = ear_off(), xz, xr, xl, fl, fr2;
    int32_t k, d, g = v->vel * 258, tune = clamp(p[P_E4], -24, 24), ct = ear_x(t, SAMPLE_X, SX_CONTR), cg = ev->cg,
            cgd = 0;
    int shape;
    if (!s || ev->done || ev->hi > s->fr) {
        ev->done = 1;
        return;
    }
    keys = (uint32_t)ear_x(t, SAMPLE_X, 0);
    inc = keys == SK_PITCH && mode != SM_SLICE ? ear_rate(m->inc, s, tune)
                                               : ear_rate_st(s, tune * 16 + m->pitch16 - v->note * 16 + (mode == SM_SLICE ? ev->env : 0));
    ev->inc = inc;
    if (mode == SM_BEAT) {                              /* (beta80) the pieces on the tempo */
        sample_beat(t, v, out, n, m, s, inc);
        return;
    }
    tinc = inc;
    {   /* SHAPE: the time's rate (the key's / STRETCH) and the grains' (the key's x SHIFT), once a block */
        int32_t sx = ear_x(t, SAMPLE_X, SX_STRETCH), sh = ear_x(t, SAMPLE_X, SX_SHIFT);
        shape = sx || sh;                               /* (beta45: REV and PING too, the grains read the way it goes) */
        if (shape) {
            tinc = (uint32_t)(umul64(inc, ear_ratio(sx * -6)) >> 16);   /* (x 4 longer at 63 .. x 4 shorter at -64) */
            rinc = (uint32_t)(umul64(inc, ear_ratio(sh * 16)) >> 16);
            if (rinc > (16u << 16)) rinc = 16u << 16;
        } else if (!ev->bst)                            /* (FREEZE's grains kept) */
            ev->gon = 0;
    }
    if (ct)                                             /* CONTRAST: the gain, ramped across the block (ear.c) */
        cgd = ear_ct_step(ev, ct, cg, n);
    else
        cg = 4096;
    k = ear_tone_k(clamp(p[P_E6], -64, 63) + 64);
    d = clamp(p[P_E7], 0, 127);
    if (mode == SM_LOOP || mode == SM_PING) {           /* (beta80) SCAN: the region moving on (pos[1] its Q16 frames) */
        uint32_t sc = (uint32_t)ear_x(t, SAMPLE_X, SX_SCAN), st;
        if (sc) {
            ev->pos[1] += (sc * sc * 65536u / 10000u * n) >> s->sh;
            st = ev->pos[1] >> 16;
            if (st) {
                uint32_t w = (uint32_t)ev->hi - ev->lo, nl = (uint32_t)ev->lo + st, s0 = (uint32_t)clamp(p[P_E1], 0, 127) * s->fr / 128u;
                ev->pos[1] &= 65535u;
                if (nl + w > s->fr)
                    nl = s0 + w <= s->fr ? s0 : 0u;
                if (nl < ev->lo)                        /* (round to START: the reading there too) */
                    ev->pos[0] = ev->pos[0] - ((uint32_t)ev->lo << 16) + (nl << 16);
                ev->lo = (uint16_t)nl;                  /* (else the reading as it was: the window alone moves, the
                                                         * loop's rate, the pitch, kept) */
                ev->hi = (uint16_t)(nl + w);
            }
        }
    }
    lo = (uint32_t)ev->lo << 16;
    hi = (uint32_t)ev->hi << 16;
    {   /* XFADE (LOOP): xf frames at the end fade into the start's first xf; the loop from lo + xf after the first time */
        uint32_t xf = mode == SM_LOOP ? (uint32_t)ear_x(t, SAMPLE_X, SX_XFADE) * ((uint32_t)ev->hi - ev->lo) / 254u : 0u;
        xz = xf >= 16u ? hi - (xf << 16) : hi;
        xr = xf >= 16u ? 0x7FFFFFFFu / xf : 0u;          /* (2^31 / xf: a frame's step of the fade, Q31) */
        xl = xf >= 16u ? xf << 16 : 0u;
        fl = mode != SM_LOOP ? (uint32_t)ear_x(t, SAMPLE_X, SX_XFADE) * ((uint32_t)ev->hi - ev->lo) / 254u : 0u;
        fr2 = fl ? 0x7FFFFFFFu / fl : 0u;
    }
    uint64_t gq = (uint64_t)SMP_GL * inc;               /* (a grain's frames at the reading's rate, Q16) */
    uint32_t fz = 0;
    if (mode == SM_FRZ) {                               /* (beta128: where the sound still is; a grain before the end) */
        fz = ev->gp[1][0] << 16;
        if ((uint64_t)(hi - lo) > gq * 2u && fz > hi - (uint32_t)gq) fz = hi - (uint32_t)gq;
        if (fz <= lo) fz = lo + 1u;
    }
    if (ev->bst) rinc = inc;                            /* (frozen: the grains at the reading's own rate) */
    for (i = 0; i < n; i++) {
        uint32_t pos = ev->pos[0], rem;
        int32_t x;
        if (fz && !ev->bst && pos >= fz) {              /* (beta123) FREEZE: here on, the grains round this place */
            ev->gp[0][0] = ev->gp[0][1] = pos;
            memset(ev->g, 0, sizeof ev->g);
            ev->gph = (uint16_t)(SMP_GL / 2u);
            ev->gon = 1;
            ev->bst = 1;
            rinc = inc;
        }
        if (shape && !ev->gon && ev->age >= EAR_ATT) {  /* the attack over: the grains from here, the first at its peak
                                                         * (no seam), the second from nothing */
            ev->gp[0][0] = ev->gp[0][1] = pos;
            memset(ev->g, 0, sizeof ev->g);
            ev->gph = (uint16_t)(SMP_GL / 2u);
            ev->gon = 1;
        }
        if (ev->age < 0xFFFFu)
            ev->age++;
        if (ev->gon) {                                  /* two grains, their triangles 1 together; one at its end begins
                                                         * again where the time is */
            uint32_t ph = ev->gph, j, q;
            int32_t w0 = (int32_t)((ph < SMP_GL / 2u ? ph : SMP_GL - ph) * (65536u / SMP_GL)), x0, x1;
            x0 = ev->gp[0][0] < hi ? srd_lerp(&ev->g[0], s, ev->gp[0][0], 0) : 0;
            x1 = ev->gp[0][1] < hi ? srd_lerp(&ev->g[1], s, ev->gp[0][1], 0) : 0;
            x = (int32_t)(((int64_t)x0 * w0 + (int64_t)x1 * (32768 - w0)) >> 15);
            for (j = 0; j < 2u; j++) {
                q = ev->gp[0][j];
                if (q < hi && ev->dir)                  /* (backwards: the grain read backwards, silent at the start) */
                    q = q >= lo + rinc ? q - rinc : hi;
                else if (q < hi) {
                    q += rinc;
                    if (q >= hi && mode == SM_LOOP)     /* (round the loop: the grain goes on from its start) */
                        q = lo + xl + (q - hi) % (hi - lo - xl);
                }
                ev->gp[0][j] = q;
            }
            ph++;
            j = ph >= SMP_GL ? 0u : ph == SMP_GL / 2u ? 1u : 2u;
            ev->gph = (uint16_t)(ph >= SMP_GL ? 0u : ph);
            if (j < 2u)                                 /* (FREEZE: up to half a grain before the place, at random) */
                ev->gp[0][j] = ev->bst ? pos - (uint32_t)((gq >> 1) * (ear_rand((uint32_t)(t - trk) % NTRK) & 1023u) >> 10) : pos;
        } else
            x = srd_lerp(&ev->r[0], s, pos, 0);
        if (pos >= xz && !ev->dir && !ev->gon) {        /* XFADE: the start under the end, equal gain */
            uint32_t f = pos - xz, a = (uint32_t)(umul64(f, xr) >> 39);    /* (f / xl, 0 .. 256: a quarter of SINE) */
            int32_t y = srd_lerp(&ev->r[1], s, lo + f, 0);
            if (a > 256u) a = 256u;
            x = mulq15(y, SINE[a]) + mulq15(x, SINE[256u - a]);   /* (sin, cos: equal power) */
        }
        if (ev->bst) rem = 999u;                        /* (frozen: the time stands) */
        else if (!ev->dir) {
            pos += tinc;
            if (pos >= hi) {
                if (mode == SM_LOOP)
                    pos = lo + xl + (pos - hi) % (hi - lo - xl);
                else if (mode == SM_PING) {
                    pos = hi - 65536u - (pos - hi) % (hi - lo);
                    ev->dir = 1;
                } else {
                    ev->done = 1;
                    pos = hi - 1u;
                }
            }
            rem = (hi - pos) >> 16;
        } else {
            if (pos < lo + tinc) {
                if (mode == SM_PING) {
                    pos = lo + (tinc - (pos - lo));
                    ev->dir = 0;
                } else {
                    ev->done = 1;
                    pos = lo;
                }
            } else
                pos -= tinc;
            rem = (pos - lo) >> 16;
        }
        ev->pos[0] = pos;
        if (rem < 128u && mode != SM_LOOP && mode != SM_PING)   /* (the end: 128 frames to 0, no click) */
            x = x * (int32_t)rem >> 7;
        if (rem < fl)                                   /* (beta45) FADE (XFADE's knob out of LOOP): the last part
                                                         * of the region to 0 (PING: a dip at each turn) */
            x = (int32_t)(((int64_t)x * (int64_t)umul64(rem, fr2)) >> 31);
        if (ct)                                         /* CONTRAST: the level followed */
            x = ear_ct(ev, x, &cg, cgd);
        x = ear_destroy(&ev->td, ear_tone(&ev->td, x, k), d);
        x = voice_amp(mulq15(x, g), m, i);
        if (ev->pan)
            ear_pan(out, i, x, ev->pan, off);
        else
            out[i] += x;
        if (ev->done)
            break;
    }
    ev->cg = (int16_t)cg;
}
/* (beta27, the owner: "the ADSR does nothing on some engines") every mode the envelope's ATK DEC SUS: ONE, REV and
 * SLICE play to their end, the key let go keeps them where the envelope is (no REL: done() ends them); LOOP, PING and
 * GATE the whole ADSR. CHOKE (lane) lets a one-shot go too */
static int32_t sample_amp(struct track *t, voice_t *v, int32_t adsr)
{
    ear_v_t *ev = EV(t, v);
    (void)t;
    /* (beta31, the owner: "envelope deberia funcionar sobre los motores en todos los modos") ONE, REV and SLICE let go
     * of the key: ENV's release as in every other MODE; REL at its top (127) the one-shot as it was, to the sample's end */
    if ((ev->mode == SM_ONE || ev->mode == SM_REV || ev->mode == SM_SLICE) && !ev->lane && v->stage == 3u && t->p[P_REL] >= 127)
        v->stage = 2;
    return adsr;
}
static int sample_done(struct track *t, voice_t *v) { return EV(t, v)->done; }
static void sample_block(struct track *t)
{
    if (ear_x(t, SAMPLE_X, 2))
        ear_sides();
}
static uint32_t sample_post(struct track *t, int32_t *out, uint32_t n)
{
    uint32_t k, live = 0;
    for (k = 0; k < NVOICE; k++)
        live |= t->v[k].active;
    k = ear_morph(t, out, n, live);                     /* (beta44) MORPH */
    return ear_comb(t, out, n, clamp(t->p[P_E5], 0, 127), live | k) | k;
}

static const engine_t ENG_SAMPLE = {
    .name = "SAMPLER",
    .page_title = {"SAMPLE", "WARP", "KEYS", "LOOP", "SHAPE"},
    .edit = {
        {"SLOT", F_ENUM, 0, 15, 8, N_EAR_SLOT},
        {"START", F_PCT, 0, 127, 0, 0},
        {"LENGTH", F_PCT, 0, 127, 127, 0},
        {"MODE", F_ENUM, 0, SM_N - 1, SM_GATE, N_SMP_MODE},
        {"TUNE", F_SEMI, -24, 24, 0, 0},
        {"FEEDBK", F_PCT, 0, 127, 0, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0},
        {"DESTROY", F_PCT, 0, 127, 0, 0},
    },
    .xd = SAMPLE_X,
    .nx = 12,
    .presets = SAMPLE_PRESETS,
    .npresets = sizeof SAMPLE_PRESETS / sizeof SAMPLE_PRESETS[0],
    .knob = {P_E0, P_E1, P_E2, P_E6},
    .sampled = 1,
    .ownenv = 1,
    .note_on = sample_note_on,
    .render = sample_render,
    .amp = sample_amp,
    .done = sample_done,
    .block = sample_block,
    .post = sample_post,
};
