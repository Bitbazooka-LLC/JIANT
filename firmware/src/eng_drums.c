/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) DRUM-S, engine 10 (ENGI_DRUM, DRUM-X's number: every page of the kit comes back with it, kit.c): a kit of
 * samples. Its eight lanes (KICK SNARE CLAP CHAT OHAT TOM RIM COWB, kit.c DV_*) play eight slots: KIT A the slots
 * 1..8, B 9..16; MORPH takes each lane towards the same lane of the other kit (BLEND: XFADE across, LAYER the other one
 * added, RING the two multiplied, VEL the hit's velocity picks: soft A, hard B). The keys and the grid play the GM map as
 * DRUM-X did (kit.c drum_note_lane; the KEY MAP's chromatic octave too). Each hit its own decay (DECAY, 127 the whole
 * sample), TUNE the kit's; a closed hat chokes the open one (CHOKE). Recording a lane: TARGET the slot, the REC page.
 *
 * EDIT 1 KIT    KIT, TUNE, LENGTH, TONE          EDIT 2 MORPH  MORPH, BLEND, TO, FEEDBK
 * EDIT 3 KIT 2  SPREAD, CHOKE, DESTROY, TARGET  EDIT 4 REC    SRC, BARS, RATE, DO
 * EDIT 5 SHAPE  STRETCH, SHIFT, TRANS, T.SRC   EDIT 6 TEXTURE  CONTRAST, DENSITY, VARIA
 *
 * SHAPE (the shaping's beta 1, docs/JIANT-EAR.es.md 0.4): the hit's first 10 ms (its transient) as recorded, then its
 * body in grains: STRETCH its time (x 0.25 .. x 4) and SHIFT its pitch (+-24 semitones) apart, TUNE both as before;
 * TRANS the transient over the body (the body down to x 0.25) or under it (the hit swells in). Both 0: the samples read as before, nothing more.
 *
 * (beta 2, docs/JIANT-EAR.es.md 0.6) T.SRC: the first 10 ms from another slot, fading into the hit's own body (a kick's
 * click on a pad). BLEND SPEC: MORPH takes B band by band, the lows first (200 Hz, 1 kHz, 5 kHz apart: at 25 % B's
 * lows under A's top, at 100 % B). CONTRAST: up, the quiet parts of each hit down (to the level cubed: tighter,
 * gated); down, they come up (up to x 8, never over the hit's loudest: the tail held). DENSITY: the grains' length (up: 512 .. 128 frames, a dense
 * cloud; down: 2048, smeared) and the grains on with a scatter even with STRETCH and SHIFT at 0. VARIA: each hit its
 * own pitch (+- 1 semitone) and level (down to -6 dB), the grains scattered; up, anew every hit; down, the same on
 * each step every time round (the step, the lane, the part: a fixed variation) */
static const char *const N_DS_KIT[] = {"A 1-8", "B 9-16", 0};
static const char *const N_DS_TO[] = {"KIT", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14",
                                      "15", "16", 0};   /* (beta30) TO: where MORPH goes, the other kit's lane or a slot */
static const char *const N_DS_BLEND[] = {"XFADE", "LAYER", "RING", "VEL", "SPEC", "SCALE", "HIT", 0};
enum { DB_XFADE, DB_LAYER, DB_RING, DB_VEL, DB_SPEC, DB_SCALE, DB_HIT };
/* (beta57, the owner: "el morph de kit ... repite una nota ... habria que cuantizar a escala y generar secuencias ... o
 * sintetizar los sonidos del banco B para que sean los golpes con el espectro del sample") two more BLENDs, both a
 * crossfade as XFADE, for a B that is not a drum (the factory's B: KEYS PAD LEAD BASS ..):
 * SCALE: B played in key, its note a melody: each lane its own line, a degree of the song's scale (the first melodic
 *   part's ROOT and SCALE) from the step it falls on (the same each time round: a sequence, not chance), near B's root;
 * HIT: B made into the lane's drum: KICK and TOM its body swept down from two octaves up and darkened, SNARE CLAP RIM
 *   its middle with noise shaped by its own level, the hats its top with that noise, PERC its middle; each the lane's
 *   own short decay */
static uint32_t scale_mask(const track_t *t);           /* seq.c */
static int drum_track(const track_t *t);               /* seq.c */
static const uint16_t DS_HLEN[8] = {9000, 6000, 5000, 1800, 12000, 9000, 2500, 5000};   /* HIT: each lane's length (samples) */
static const char *const N_DS_TSRC[] = {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
                                        "14", "15", "16", 0};
static const param_desc_t DRUMS_X[EAR_NX] = {
    {"SPREAD", F_PCT, 0, 127, 64, 0},
    {"CHOKE", F_ENUM, 0, 1, 1, N_EAR_ONOFF},
    {"DESTROY", F_PCT, 0, 127, 0, 0},
    EAR_X_NONE,                                         /* (beta79: TARGET gone, SAVE > SAMPLES records) */
    EAR_REC_PAGE,
    {"STRETCH", F_BIPCT, -64, 63, 0, 0},
    {"SHIFT", F_SEMI, -24, 24, 0, 0},
    {"TRANS", F_BIPCT, -64, 63, 0, 0},
    {"T.SRC", F_ENUM, 0, 16, 0, N_DS_TSRC},
    {"CONTRAST", F_BIPCT, -64, 63, 0, 0},
    {"DENSITY", F_BIPCT, -64, 63, 0, 0},
    {"VARIA", F_BIPCT, -64, 63, 0, 0},
};
/* (beta36, the owner: "un knob que selecciona el sonido del kit y despues lo editas") EDIT > SOUND and SOUND 2: each of
 * the kit's eight sounds its own TUNE, DECAY, LEVEL, PAN, TONE and SLOT (KIT: its lane's own; 1..16 any slot), over the
 * kit's: 0 everywhere is the kit as it was. A part's eight (not track parameters: none left), kept with the project
 * (project.c 'D' 'L', a block per DRUM-S part with one set) and by UNDO; KNOB 1 picks the sound (dl_lane, the UI's;
 * a key or a pad played, stopped, picks it too) */
enum { DL_TUNE, DL_DEC, DL_LVL, DL_PAN, DL_TONE, DL_SLOT, DL_N };
static int16_t ds_le[NTRK][DV_NLANE][DL_N];
/* (beta121, the owner: "quiero que los samples se resampleen, y se puedan llevar a lo que está haciendo JIANT FM y JIANT
 * BYTE con el kick, snare y claps", "con un parámetro que sea SYNTHESIZE") EDIT > SOUND 3: each sound's SYNTH, 0 the
 * sample as it is; up, the hit rebuilt on it as JIANT FM V10.9.40's DRUM-X: every hit a front (up to x1.7 the first
 * 25 ms, falling as a square); KICK and TOM a sine body swept down (KICK ~160 -> 50 Hz, TOM ~260 -> 110, over 60 ms;
 * TUNE moves it) and a click; SNARE and RIM a crack of noise (3 ms) and the wires (high noise, ~160 ms); CLAP the 808's
 * three claps 11.6 ms apart (each a falling cube on the sample and on a ~1 kHz band of noise, its "reverb" under them
 * at ~0.3) and the tail. Kept with the project ('D' 'S'; absent: 0) */
static int16_t ds_syn[NTRK][DV_NLANE];
/* (beta123, the owner: Koala's stretch without an end, "en samples sintetizados" too) SOUND 3's FREEZE: 0 the hit ends
 * with its sample; up, 60 ms into the hit (its body; or a grain before its end) the hit held there (two grains round that place, each up to half a grain
 * earlier, at its rate: its texture; the time stood), fading as DECAY would at FREEZE's value (127: for ever; the hit's
 * own DECAY until then). ev->gon 2 once frozen. Kept with the project ('D' 'F'; absent: 0) */
static int16_t ds_frz[NTRK][DV_NLANE];
static volatile uint8_t ds_hit[NTRK];                   /* the lane last hit + 1 (the UI follows it, stopped) */
static int32_t ds_lane_any(uint32_t ti, uint32_t k)     /* lane values k of part ti: any set */
{
    uint32_t l;
    for (l = 0; l < DV_NLANE; l++)
        if (ds_le[ti % NTRK][l][k]) return 1;
    return 0;
}
static const int8_t DS_PAN[DV_NLANE] = {0, 4, -18, 26, 34, -30, -22, 40};   /* the kit's places, at SPREAD 100 % */

static const preset_t DRUMS_PRESETS[] = {
    {.name = "KIT", TRIM(4), .e = {0, 0, 127, 0, 0, DB_XFADE, 0, 0}, .env = {0, 64, 127, 64}, FX(0, 0, 4, 16), .mono = TAG(DRUM),
     PAT(12)},
    {.name = "TIGHT", TRIM(3), .e = {0, 0, 70, 8, 0, DB_XFADE, 0, 0}, .env = {0, 64, 127, 64}, FX(14, 0, 0, 8), .mono = TAG(DRUM),
     PAT(14)},
    {.name = "MORPH", .e = {0, 0, 127, 0, 48, DB_XFADE, 0, 0}, .env = {0, 64, 127, 64}, FX(0, 10, 10, 24),
     .mono = TAG(DRUM), PAT(12)},
    {.name = "RING", TRIM(-2), .e = {0, 0, 110, 0, 80, DB_RING, 0, 0}, .env = {0, 64, 127, 64}, FX(10, 0, 10, 20),
     .mono = TAG(DRUM), PAT(14)},
    {.name = "VEL", TRIM(-1), .e = {0, 0, 127, 0, 64, DB_VEL, 0, 0}, .env = {0, 64, 127, 64}, FX(0, 0, 4, 16), .mono = TAG(DRUM),
     PAT(12)},
    {.name = "CRUSH", TRIM(-7), .e = {0, -3, 100, -10, 0, DB_XFADE, 0, 0}, .env = {0, 64, 127, 64}, FX(34, 0, 0, 10),
     .mono = TAG(DRUM), PAT(14), MODS(P_LN3, 70)},
    {.name = "METAL", TRIM(-1), .e = {0, 0, 127, 0, 0, DB_XFADE, 0, 70}, .env = {0, 64, 127, 64}, FX(0, 0, 20, 30),
     .mono = TAG(DRUM), PAT(12)},
};


/* a note's lane and its semitones from the lane's pitch (kit.c: the GM map, the extended key map's octave) */
static uint32_t drums_lane(const track_t *t, uint32_t note, int32_t *st)
{
    uint32_t l = drum_note_lane(t, note);
    if (drum_ext(t) && note < 27u)
        *st = drum_chrom(t) >= 0 ? (int32_t)note - 13 : note < 13u ? (int32_t)note - 6 : (int32_t)note - 20;
    else if (drum_ext(t) && drum_fx_id(note))
        *st = 0;
    else
        *st = DRUM_GM[drum_gm_ix(note)][1];
    return l & 7u;
}
static void drums_note_on(struct track *t, voice_t *v)
{
    ear_v_t *ev = EV(t, v);
    const int16_t *p = t->p;
    int32_t st = 0;
    uint32_t l = drums_lane(t, v->note, &st), kit = (uint32_t)clamp(p[P_E0], 0, 1), sp = (uint32_t)ear_x(t, DRUMS_X, 0);
    const int16_t *le = ds_le[(uint32_t)(t - trk) % NTRK][l];
    memset(ev, 0, sizeof *ev);
    ev->lane = (uint8_t)l;
    ds_hit[(uint32_t)(t - trk) % NTRK] = (uint8_t)(l + 1u);
    ev->slot[0] = (uint8_t)(le[DL_SLOT] > 0 && le[DL_SLOT] <= 16 ? le[DL_SLOT] - 1 : (int32_t)(kit * 8u + l));   /* (beta36) SLOT */
    {   /* (beta30) TO: KIT the same lane of the other kit (as before); 1..16 that slot for every lane (a take resampled
         * into it: the kit goes there) */
        uint32_t to = (uint32_t)clamp(p[P_E6], 0, 16);
        ev->slot[1] = (uint8_t)(to ? to - 1u : (kit ^ 1u) * 8u + l);
    }
    ev->pan = (int16_t)clamp(DS_PAN[l] * (int32_t)sp / 100 + le[DL_PAN], -64, 64);   /* (|DS_PAN| <= 40: within 64 at
                                                         * 127; beta36: the sound's PAN on it) */
    ev->env = 1 << 24;
    ev->tenv = 32767;
    ev->td.hold = 0;
    ev->td.hcnt = 0;
    ev->dir = (uint8_t)(st + 64 + clamp(le[DL_TUNE], -24, 24));   /* (the lane's semitones, kept for the render; beta36:
                                                         * the sound's TUNE) */
    ev->tsl = (uint8_t)ear_x(t, DRUMS_X, EX_TSRC);
    if (clamp(p[P_E5], 0, 6) == DB_SCALE) {             /* (beta57) SCALE: B's note this hit, a degree of the song's key */
        static const int8_t DG[8] = {0, 2, 4, 5, 7, 3, 1, 6};   /* (each lane's line starts on its own degree) */
        const track_t *k = trk;
        const smp_t *b = smp_get(ev->slot[1]);
        uint32_t m, i, np = 0, h;
        uint8_t pc[12];
        int32_t dg, rt, br = b && b->fr ? b->root : 60, n;
        while (k < trk + trk_live - 1 && drum_track(k)) k++;
        m = scale_mask(k) & 0xFFFu;
        rt = clamp(k->p[P_ROOT], 0, 11);
        for (i = 0; i < 12u; i++) if ((m >> i) & 1u) pc[np++] = (uint8_t)i;
        if (!np) { pc[0] = 0; np = 1; }
        h = ((uint32_t)(t - trk) * 0x9E3779B9u) ^ (l * 0x85EBCA6Bu) ^ (((uint32_t)t->seq_idx & 15u) * 0xC2B2AE35u);
        h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
        dg = DG[l & 7u] + (int32_t)(h % 5u) - 2;        /* (steps of a degree or two round the lane's own) */
        n = (dg + 7 * (int32_t)np) / (int32_t)np - 7;   /* (octaves, floored) */
        n = br - (br - rt + 120) % 12 + pc[(uint32_t)(dg - n * (int32_t)np) % np] + 12 * n;   /* (from the key's root at or
                                                         * under B's own) */
        ev->bst = (int16_t)((n - br) * 16);
    }
    ev->cg = 4096;
    ev->vg = 32767;
    {   /* VARIA: this hit's pitch and level; down, from the step, the lane and the part alone (each time round the same) */
        int32_t va = ear_x(t, DRUMS_X, EX_VARIA), a = va < 0 ? -va : va;
        uint32_t ti = (uint32_t)(t - trk) % NTRK, r;
        if (a) {
            if (va > 0)
                r = ear_rand(ti);
            else {
                r = (ti * 0x9E3779B9u) ^ (l * 0x85EBCA6Bu) ^ ((uint32_t)t->seq_idx * 0xC2B2AE35u) ^ 0x27D4EB2Fu;
                r ^= r >> 15; r *= 0x2C1B3C6Du; r ^= r >> 12; r *= 0x297A2D39u; r ^= r >> 15;
            }
            ev->vst = (int16_t)((((int32_t)(r & 511u) - 256) * a) >> 10);   /* (+- 16: a semitone at 64) */
            ev->vg = (uint16_t)(32767 - ((int32_t)((r >> 9) & 1023u) * a >> 2));   /* (down to x 0.5) */
        }
    }
    if (le[DL_LVL])                                     /* (beta36) the sound's LEVEL: -100 % silent .. +100 % x 2 */
        ev->vg = (uint16_t)clamp((int32_t)ev->vg * (64 + clamp(le[DL_LVL], -64, 63)) >> 6, 0, 65535);
    ear_last_note[(uint32_t)(t - trk) % NTRK] = v->note;
    if (l == DV_KICK)                                   /* (beta32, the owner: "el sidechain no esta funcionando") the
                                                         * KICK's hit ducks the other parts (FX > MASTER, DUCK, REL; fx.c
                                                         * duck_block): DRUM-X set it, gone with it; nothing did since */
        duck_hit = 1;
    if (l == DV_HATC && ear_x(t, DRUMS_X, 1)) {         /* CHOKE: the open hat stops (fast, no click) */
        uint32_t k;
        for (k = 0; k < NVOICE; k++)
            if (&t->v[k] != v && t->v[k].active && EV(t, &t->v[k])->lane == DV_HATO)
                EV(t, &t->v[k])->mode = 1;
    }
}

/* kit k's sample s at the voice's time: as recorded (pos[k] += in), or (gr: the grains) two grains half a grain apart
 * reading at rr from where the time was when each began, the time going on at ta */
static inline int32_t ds_read(ear_v_t *ev, uint32_t k, const smp_t *s, uint32_t in, uint32_t gr, uint32_t rr,
                              uint32_t ta, int32_t w0)
{
    int32_t x;
    if (!gr) {
        x = srd_lerp(&ev->r[k], s, ev->pos[k], 0);
        ev->pos[k] += in;
        return x;
    }
    x = w0 ? mulq15(srd_lerp(&ev->r[k], s, ev->gp[k][0], 0), w0) : 0;
    if (w0 < 32768)
        x += mulq15(srd_lerp(&ev->g[k], s, ev->gp[k][1], 0), 32768 - w0);
    ev->gp[k][0] += rr;
    ev->gp[k][1] += rr;
    ev->pos[k] += ta;
    return x;
}
/* (beta121) SYNTH on the hit's sample x at its age: the front, then the lane's own; s the amount (Q15); b0 b1 the KICK's
 * or TOM's body at rest and its sweep (phase steps); the body's phase in ev->inc, the noise's filters in ev->lo ev->hi
 * (none of them DRUM-S's) */
#ifndef DSY_KB
#define DSY_KB 56                                       /* (beta122: the body x3.5 in 16ths, as loud as the kick it was) */
#define DSY_KR 16000                                    /* (the sample's lows given way: half, Q15) */
#define DSY_SF 16384                                    /* (the body under the front: down by half at 127, Q15) */
#define DSY_SW 40                                       /* (the wires, 16ths) */
#define DSY_WL 3528u                                    /* (their length: 80 ms) */
#endif
static __attribute__((noinline)) int32_t ds_synth(ear_v_t *ev, int32_t x, int32_t s, uint32_t b0, uint32_t b1, uint32_t ti)
{
    uint32_t ag = ev->gon == 2u ? ev->fage : ev->age, l = ev->lane;   /* (beta128: frozen, its age stands) */
    int32_t y = 0, nz = (int32_t)(ear_rand(ti) & 0xFFFFu) - 32768, f, a;
    {   /* the front: the first 25 ms as they are, the body under them down (by DSY_SF at SYNTH 127): the hit x1.7 against
         * it without its peak into PUNCH's knee (boosted, the knee flattened it again) */
        f = ag < 1102u ? (int32_t)(1102u - ag) * 29 : 0;
        f = f * f >> 15;
        x = mulq15(x, 32767 - mulq15(mulq15(DSY_SF, s), 32767 - f));
    }
    if (l == DV_KICK || l == DV_TOM) {
        a = ag < 2646u ? (int32_t)(2646u - ag) * 12 : 0;   /* (the sweep: 60 ms, as a square) */
        a = a * a >> 15;
        ev->inc += b0 + (uint32_t)(((uint64_t)(b1 * 2u) * (uint32_t)a) >> 15);
        a = ag < 13230u ? (int32_t)(13230u - ag) * 2 : 0;  /* (its own decay: 300 ms, as a square, under the hit's) */
        y = mulq15(sine_i(ev->inc), a * a >> 15) * DSY_KB >> 4;   /* (x1.5: as loud as the lows it takes) */
        if (ag < 132u) y += mulq15(nz, (int32_t)(132u - ag) * 124);   /* the click, 3 ms */
        {   /* (the sample's own lows, ~150 Hz, given way to the body: added on them, the two cancelled each other) */
            int32_t lp = (int16_t)ev->lo;
            lp += (clamp(x, -32767, 32767) - lp) * 700 >> 15;
            ev->lo = (uint16_t)(int16_t)lp;
            x -= mulq15(lp, mulq15(s, DSY_KR));
        }
    } else if (l == DV_SNARE || l == DV_RIM) {
        int32_t lp = (int16_t)ev->lo;
        lp += (nz - lp) >> 2;
        ev->lo = (uint16_t)(int16_t)lp;
        a = ag < DSY_WL ? (int32_t)(DSY_WL - ag) * (int32_t)(32000u / DSY_WL) : 0;   /* the wires: high noise, as a square */
        y = mulq15((nz - lp) >> 1, a * a >> 15) * DSY_SW >> 4;
        if (ag < 132u) y += mulq15(nz, (int32_t)(132u - ag) * 248);   /* the crack, 3 ms */
    } else if (l == DV_CLAP) {
        int32_t l1 = (int16_t)ev->lo, l2 = (int16_t)ev->hi, g;
        l1 += (nz - l1) * 4650 >> 15;                   /* (a band ~350 Hz .. 1 kHz) */
        l2 += (l1 - l2) * 1600 >> 15;
        ev->lo = (uint16_t)(int16_t)l1; ev->hi = (uint16_t)(int16_t)l2;
        if (ag < 1536u) {                               /* the three claps, 11.6 ms apart, each a falling cube */
            g = (int32_t)(512u - (ag & 511u)) * 64;
            g = mulq15(mulq15(g, g), g);
            g = 9830 + mulq15(g, 22937);                /* (its "reverb" under them: ~0.3) */
        } else {                                        /* the tail: ~200 ms, as a square */
            g = ag < 1536u + 8820u ? (int32_t)(1536u + 8820u - ag) * 3 : 0;
            g = mulq15(g * g >> 15, 9830);
        }
        x += mulq15(mulq15(x, g) - x, s);               /* (the sample through the claps) */
        y = mulq15((l1 - l2) * 3, g);
    }
    return clamp(x + mulq15(y, s), -65535, 65535);
}
static void drums_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    ear_v_t *ev = EV(t, v);
    const int16_t *p = t->p;
    const smp_t *a = smp_get(ev->slot[0]), *b = smp_get(ev->slot[1]);
    uint32_t i, ia, ib, ha, hb, blend = (uint32_t)clamp(p[P_E5], 0, 6), off = ear_off();
    uint32_t sr, st, ra = 0, rb = 0, tra = 0, trb = 0, shape;
    int32_t st16 = ((int32_t)ev->dir - 64 + clamp(p[P_E1], -24, 24)) * 16 + m->pitch16 - v->note * 16 + ev->vst;
    const int16_t *pk = ds_pk[(uint32_t)(t - trk) % NTRK];
    int32_t pu = pnch_eff > pk[DP_PUNCH] ? pnch_eff : pk[DP_PUNCH], snap = pk[DP_SNAP] * 330, boom = pk[DP_BOOM] * 600;
    int32_t drv = pk[DP_DRIVE], mo = clamp(p[P_E4], 0, 127) * 258, k, d, g = v->vel * 258, dec, e = ev->env;
    int32_t de = 0, tr = ear_x(t, DRUMS_X, EX_TRANS);
    int32_t ct = ear_x(t, DRUMS_X, EX_CONTR), dn = ear_x(t, DRUMS_X, EX_DENS), va = ear_x(t, DRUMS_X, EX_VARIA);
    int32_t cg = ev->cg, cgd = 0, sw[4] = {0, 0, 0, 0};
    uint32_t gl = 1024u, gk = 64u, spray = 0, it = 0;
    const smp_t *ts = ev->tsl && ev->age < EAR_ATT ? smp_get((uint32_t)ev->tsl - 1u) : 0;
    if (ev->done)
        return;
    if (blend == DB_VEL)                                /* (VEL: the velocity picks, MORPH how far it goes) */
        mo = mo * v->vel / 127;
    if (!a || !a->fr)
        mo = 32767;
    if (!b || !b->fr)
        mo = 0;
    if ((!a || !a->fr) && (!b || !b->fr)) {
        ev->done = 1;
        return;
    }
    ia = a && a->fr ? ear_rate_st(a, st16) : 0u;
    {   /* (beta57) B's own pitch: SCALE its note; HIT a KICK or TOM swept down from two octaves up, an octave under */
        int32_t sb = st16 + ev->bst;
        if (blend == DB_HIT && (ev->lane == DV_KICK || ev->lane == DV_TOM)) {
            int32_t a = 4000 - (int32_t)ev->age;
            sb += -12 * 16 + (a > 0 ? a * a / 41667 : 0);   /* (+24 semitones at the hit, gone in ~90 ms) */
        }
        ib = b && b->fr ? ear_rate_st(b, sb) : 0u;
    }
    ha = a ? (uint32_t)a->fr << 16 : 0u;
    hb = b ? (uint32_t)b->fr << 16 : 0u;
    {   /* SHAPE: the grains' read rate (TUNE x SHIFT) and the time's (TUNE / STRETCH), once a block; DENSITY their
         * length (a power of two: the two triangles still 1 together) and, with VARIA, their scatter */
        int32_t sh = ear_x(t, DRUMS_X, EX_SHIFT), sx = ear_x(t, DRUMS_X, EX_STRETCH);
        uint32_t ad = (uint32_t)(dn < 0 ? -dn : dn), av = (uint32_t)(va < 0 ? -va : va);
        shape = sh || sx || dn;
        gl = dn >= 48 ? 128u : dn >= 24 ? 256u : dn >= 6 ? 512u : dn > -24 ? 1024u : 2048u;
        gk = 65536u / gl;
        spray = (ad > av * 2u ? ad / 2u : av) * gl / 64u;   /* (frames: up to the grain's length) */
        if (shape) {
            sr = ear_ratio(sh * 16);
            st = ear_ratio(sx * -6);                    /* (x 4 longer at 63 .. x 4 shorter at -64) */
            ra = (uint32_t)(umul64(ia, sr) >> 16);
            rb = (uint32_t)(umul64(ib, sr) >> 16);
            tra = (uint32_t)(umul64(ia, st) >> 16);
            trb = (uint32_t)(umul64(ib, st) >> 16);
        } else if (ev->gon != 2u)                       /* (FREEZE's grains kept) */
            ev->gon = 0;
    }
    int32_t fq = ds_frz[(uint32_t)(t - trk) % NTRK][ev->lane & 7u];   /* (beta123) FREEZE */
    if (ev->gon == 2u) {                                /* (frozen: the grains at the hit's rate, the time stood) */
        ra = ia; rb = ib; tra = trb = 0;
        spray = gl / 2u;
    }
    {   /* DECAY: the hit's own, a ramp across the block (127: none; the choke: fast) */
        int32_t dc = clamp(p[P_E2] + ds_le[(uint32_t)(t - trk) % NTRK][ev->lane & 7u][DL_DEC], 0, 127), r;   /* (beta36: the
                                                         * sound's DECAY on LENGTH) */
        if (ev->mode)
            r = 12000;
        else if (dc >= 127)
            r = 0;
        else
            r = dc >= 12 ? 65535 / (1 + dc * dc / 24) : 14000 - 4638 * dc / 12;   /* (beta87, under 12: on down to a
                                                         * ~25 ms hit, never cut to nothing) (beta87, the owner: "length de kit a partir de 4 para abajo deja
                                                         * de hacer efecto": 65536 made e x r / 2 reach 2^31, the decay
                                                         * turned round and the hit rang whole) */
        if (ev->gon == 2u && !ev->mode) {               /* (beta123) frozen: FREEZE the fade (beta128: to -60 dB, 0.5 s at 1,
                                                         * an octave longer every 18: ~5 s at 64, ~1 min at 127; never
                                                         * quicker than the hit's own, never for ever: the time stands,
                                                         * its end never comes) */
            int32_t rh = 656 >> (fq / 18), rf = rh - rh * (fq % 18) / 36;
            if (!r || rf < r) r = rf;
        }
        dec = ((e >> 8) * (r >> 1)) >> 7;              /* (e Q24 x r Q16, in 32 bits) */
        de = -dec / (int32_t)n;
    }
    k = ear_tone_k(clamp(p[P_E3] + ds_le[(uint32_t)(t - trk) % NTRK][ev->lane & 7u][DL_TONE], -64, 63) + 64);
    d = ear_x(t, DRUMS_X, 2);
    if (ct)     /* CONTRAST: the gain from the hit's level against its loudest, ramped across the block (ear.c) */
        cgd = ear_ct_step(ev, ct, cg, n);
    else
        cg = 4096;
    int32_t hg = 0, hgd = 0;
    if (blend == DB_HIT) {    /* (beta57) HIT: B's own decay, the lane's length, squared; ramped across the block */
        int32_t L = DS_HLEN[ev->lane & 7u], a0 = L - (int32_t)ev->age, a1 = a0 - (int32_t)n;
        a0 = a0 < 0 ? 0 : a0;
        a1 = a1 < 0 ? 0 : a1;
        a0 = a0 * 32767 / L;                            /* (in 32 bits: no 64-bit division here) */
        a1 = a1 * 32767 / L;
        hg = a0 * a0 / 32767;
        hgd = (a1 * a1 / 32767 - hg) / (int32_t)n;
    }
    if (blend == DB_SPEC) {   /* SPEC: each band's share of B, the lows first */
        uint32_t b;
        for (b = 0; b < 4u; b++)
            sw[b] = clamp(mo * 4 - (int32_t)b * 32768, 0, 32767);
    }
    int32_t sa = ds_syn[(uint32_t)(t - trk) % NTRK][ev->lane & 7u] * 258;   /* (beta121) SYNTH, Q15 */
    uint32_t sb0 = 0, sb1 = 0;
    if (sa && (ev->lane == DV_KICK || ev->lane == DV_TOM)) {   /* (the body: its two ends, TUNE on them; Hz x 97391) */
        uint32_t r = ear_ratio((clamp(p[P_E1], -24, 24) + ds_le[(uint32_t)(t - trk) % NTRK][ev->lane & 7u][DL_TUNE]) * 16);
        sb0 = (uint32_t)(umul64((ev->lane == DV_KICK ? 50u : 110u) * 97391u, r) >> 16);
        sb1 = (uint32_t)(umul64((ev->lane == DV_KICK ? 55u : 75u) * 97391u, r) >> 16);   /* (x2 at the hit: 160, 260 Hz) */
    }
    if (ts && ts->fr)                                   /* T.SRC: its rate as the hit's */
        it = ear_rate_st(ts, st16);
    else
        ts = 0;
    for (i = 0; i < n; i++) {
        int32_t xa = 0, xb = 0, x, w0 = 0;
        uint32_t gr = ev->gon;
        if (fq && gr != 2u && ev->age >= EAR_ATT && (ev->age >= 2646u || ev->pos[0] + gl * ia >= ha) && ev->pos[0] < ha) {   /* (beta123)
                                                         * FREEZE: a grain before the end, held there */
            ev->gp[0][0] = ev->gp[0][1] = ev->pos[0];
            ev->gp[1][0] = ev->gp[1][1] = ev->pos[1];
            memset(ev->g, 0, sizeof ev->g);
            ev->gph = (uint16_t)(gl / 2u);
            ev->gon = 2; gr = 2; ev->fage = ev->age;
            ra = ia; rb = ib; tra = trb = 0; spray = gl / 2u;
        }
        if (shape && !gr && ev->age >= EAR_ATT) {       /* the transient over: the grains from here, the first at its
                                                         * peak (no seam), the second from nothing */
            ev->gp[0][0] = ev->gp[0][1] = ev->pos[0];
            ev->gp[1][0] = ev->gp[1][1] = ev->pos[1];
            memset(ev->g, 0, sizeof ev->g);             /* (g[0]: T.SRC's until now) */
            ev->gph = (uint16_t)(gl / 2u);
            ev->gon = 1;
            gr = 1;
        }
        if (gr) {
            uint32_t ph = ev->gph;
            if (ph >= gl)                               /* (DENSITY shortened them: this one ends) */
                ph = ev->gph = 0;
            w0 = (int32_t)((ph < gl / 2u ? ph : gl - ph) * gk);   /* (the two triangles: always 1 together) */
        }
        if (mo < 32767 && ev->pos[0] < ha)
            xa = ds_read(ev, 0, a, ia, gr, ra, tra, w0);
        if (mo && ev->pos[1] < hb)
            xb = ds_read(ev, 1, b, ib, gr, rb, trb, w0);
        if (gr) {                                       /* a grain at its end begins again where the time is (VARIA,
                                                         * DENSITY: up to `spray` frames before it) */
            uint32_t ph = ev->gph + 1u, j = ph >= gl ? 0u : ph == gl / 2u ? 1u : 2u;
            ev->gph = (uint16_t)(ph >= gl ? 0u : ph);
            if (j < 2u) {
                uint32_t o = spray ? (ear_rand((uint32_t)(t - trk) % NTRK) % (spray + 1u)) << 16 : 0u;
                ev->gp[0][j] = ev->pos[0] - (o < ev->pos[0] ? o : ev->pos[0]);
                ev->gp[1][j] = ev->pos[1] - (o < ev->pos[1] ? o : ev->pos[1]);
            }
        }
        if (blend == DB_HIT && mo) {                    /* (beta57) HIT: B as the lane's drum */
            int32_t *s = ev->xs, l = ev->lane, nz;
            switch (l) {
            case DV_KICK: case DV_TOM:                  /* (dark: ~330 Hz) */
                s[0] += ((xb - s[0]) * 1500) >> 15;
                xb = s[0] * 2;
                break;
            case DV_HATC: case DV_HATO:                 /* (the top: over ~4 kHz) */
                s[0] += ((xb - s[0]) * 14000) >> 15;
                xb -= s[0];
                break;
            default:                                    /* (the middle: ~300 Hz .. 5 kHz) */
                s[0] += ((xb - s[0]) * 16698) >> 15;
                s[1] += ((xb - s[1]) * 1400) >> 15;
                xb = s[0] - s[1];
                break;
            }
            if (l != DV_KICK && l != DV_TOM && l != DV_BELL) {   /* noise as loud as B is (its level, followed) */
                s[2] += (((xb < 0 ? -xb : xb) - s[2]) * 2000) >> 15;
                nz = (int32_t)(ear_rand((uint32_t)(t - trk) % NTRK) & 0xFFFFu) - 32768;
                xb += mulq15(nz, s[2]) * (l == DV_HATC || l == DV_HATO ? 3 : 2);
            }
            xb = mulq15(clamp(xb, -32767, 32767), hg);
            hg += hgd;
        }
        switch (blend) {
        case DB_LAYER: x = xa + mulq15(xb, mo); break;
        case DB_RING: x = xa + mulq15(mulq15(xa, xb) * 2 - xa, mo); break;
        case DB_SPEC: {                                 /* B - A in four bands, each its share */
            int32_t df = xb - xa, *s = ev->xs;
            s[0] += ((df - s[0]) * 922) >> 15;          /* (200 Hz, 1 kHz, 5 kHz at 44.1k: 1 - e^(-2 pi f / FS), Q15) */
            s[1] += ((df - s[1]) * 4349) >> 15;
            s[2] += ((df - s[2]) * 16698) >> 15;
            x = xa + mulq15(s[0], sw[0]) + mulq15(s[1] - s[0], sw[1]) + mulq15(s[2] - s[1], sw[2]) + mulq15(df - s[2], sw[3]);
            break;
        }
        default: x = xa + mulq15(xb - xa, mo); break;
        }
        if (ts && ev->age <= EAR_ATT) {                 /* T.SRC: the other slot's first 10 ms, the hit's own fading in */
            int32_t xt = ev->gp[0][1] < ((uint32_t)ts->fr << 16) ? srd_lerp(&ev->g[0], ts, ev->gp[0][1], 0) : 0;
            ev->gp[0][1] += it;
            x = xt + (((x - xt) * (int32_t)ev->age * 74) >> 15);   /* (74: 32768 / 441) */
        }
        if (sa)                                         /* (beta121) SYNTH: the hit rebuilt (above) */
            x = ds_synth(ev, x, sa, sb0, sb1, (uint32_t)(t - trk) % NTRK);
        if (ct)                                         /* CONTRAST: the level followed (fast up, ~12 ms down) */
            x = ear_ct(ev, x, &cg, cgd);
        if (ev->age < 0xFFFFu)
            ev->age++;
        if (tr)                                         /* TRANS: the transient over the body, or under it */
            x = ear_trans(x, tr, ev->tenv);
        if (snap) {                                     /* (beta42) SNAP: the first ~13 ms's highs, fading */
            int32_t h = x - ev->php;
            ev->php = x;
            if (ev->age < 600u)
                x += (int32_t)(((int64_t)h * (snap * (600 - (int32_t)ev->age) / 600)) >> 14);
        }
        if (boom) {                                     /* BOOM: the lows (~150 Hz) added back */
            ev->plp += ((x - ev->plp) * 700) >> 15;
            x += (int32_t)(((int64_t)ev->plp * boom) >> 15);
        }
        if (snap || boom)                               /* (their peaks into the knee: PUNCH's product in range) */
            x = clamp(soft_knee(x, 24000), -32767, 32767);
        if (drv)                                        /* DRIVE: into the knee, the level held */
            x = (soft_knee(clamp((x * (256 + drv * 10)) >> 8, -131071, 131071), 14000) * (512 - drv * 2)) >> 9;
        if (pu && ev->age < 8000u) {                    /* PUNCH (FX > MASTER), into the knee */
            x = soft_knee((x * ds_punch(ev->age, pu)) >> 15, 24000);
            x = clamp(x, -32767, 32767);
        }
        ev->tenv -= ev->tenv >> 8;                      /* (~6 ms) */
        x = ear_destroy(&ev->td, ear_tone(&ev->td, x, k), d);
        x = mulq15(x, mulq15(mulq15(g, ev->vg), e >> 9));
        x = voice_amp(x, m, i);
        if (ev->pan)
            ear_pan(out, i, x, ev->pan, off);
        else
            out[i] += x;
        e += de;
    }
    ev->env = e > 0 ? e : 0;
    ev->cg = (int16_t)cg;
    if (ev->env < (1 << 13) || ((mo >= 32767 || ev->pos[0] >= ha) && (!mo || ev->pos[1] >= hb)))
        ev->done = 1;
}
/* (beta27) the ENV page on every hit: ATK DEC SUS over the hit's own LENGTH (a hit has no key to let go: no REL) */
static int32_t drums_amp(struct track *t, voice_t *v, int32_t adsr)
{
    (void)t;
    if (v->stage == 3u)
        v->stage = 2;
    return adsr;
}
/* (beta27, the owner: "the drum kit is not well laid out on the keys") the keys: the 8 lanes in order on the white
 * keys, twice (F3 KICK SNARE CLAP HAT HAT-OPEN TOM RIM PERC, then again from G4), and on the black keys 1..8 as the
 * grid has them (the rest again from the first). OCT still the kit's octaves (seq.c key_next: the key's index) */
static int32_t drums_keys(const struct track *t, uint32_t k)
{
    static const uint8_t PL[12] = {0x80, 0x00, 0x81, 0x01, 0x82, 0x83, 0x02, 0x84, 0x03, 0x85, 0x04, 0x86};   /* C..B: bit 7
                                                         * white, its place in the octave (from C) */
    uint32_t pc = (k + 5u) % 12u, o = (k + 5u) / 12u, w = PL[pc] >> 7, i = (PL[pc] & 7u) + o * (w ? 7u : 5u) - (w ? 3u : 2u);
    (void)t;
    return DRUM_LANE_NOTE[i & 7u];
}
static int drums_done(struct track *t, voice_t *v) { return EV(t, v)->done; }
static void drums_block(struct track *t)
{
    if (ear_x(t, DRUMS_X, 0) || ds_lane_any((uint32_t)(t - trk), DL_PAN))   /* (beta36: a sound's PAN too) */
        ear_sides();
}
static uint32_t drums_post(struct track *t, int32_t *out, uint32_t n)
{
    uint32_t k, live = 0;
    for (k = 0; k < NVOICE; k++)
        live |= t->v[k].active;
    return ear_comb(t, out, n, clamp(t->p[P_E7], 0, 127), live);
}

static const engine_t ENG_DRUM = {
    .name = "DRUM-S",
    .page_title = {"KIT", "MORPH", "KIT 2", "REC", "SHAPE", "TEXTURE"},
    .edit = {
        {"KIT", F_ENUM, 0, 1, 0, N_DS_KIT},
        {"TUNE", F_SEMI, -24, 24, 0, 0},
        {"LENGTH", F_PCT, 0, 127, 127, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0},
        {"MORPH", F_PCT, 0, 127, 0, 0},
        {"BLEND", F_ENUM, 0, 6, 0, N_DS_BLEND},
        {"TO", F_ENUM, 0, 16, 0, N_DS_TO},
        {"FEEDBK", F_PCT, 0, 127, 0, 0},
    },
    .xd = DRUMS_X,
    .nx = EAR_NX,
    .presets = DRUMS_PRESETS,
    .npresets = sizeof DRUMS_PRESETS / sizeof DRUMS_PRESETS[0],
    .knob = {P_E1, P_E2, P_E3, P_E4},
    .sampled = 1,
    .oneshot = 1,
    .ownenv = 1,
    .note_on = drums_note_on,
    .render = drums_render,
    .done = drums_done,
    .amp = drums_amp,
    .keys = drums_keys,
    .block = drums_block,
    .post = drums_post,
};
