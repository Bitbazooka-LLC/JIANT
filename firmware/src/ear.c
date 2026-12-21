/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) What EAR's four engines share (SAMPLER eng_sample.c, DRUM-S eng_drums.c, GRAIN eng_grain.c, EXT
 * eng_ext.c): a voice's sample state, the pitch from a slot's root, TONE and DESTROY on a voice, the FEEDBK feedback FM on the
 * part (engine_t.post), and the pages EDIT 3 / EDIT 4 (engine_t.xd: eight more parameters in slots no engine of EAR
 * had: P_LN1..P_LN6, P_WRDEP, P_WDUST; params.c track_desc, ui.c ear_x_defaults). EDIT 4 is REC on every one of them:
 * SRC BARS RATE DO (smp_rec.c, smp_bank.c smp_poll). */

/* the extras' slots, EDIT 3 then EDIT 4, then (beta 1 of the shaping, engine_t.nx 11) EDIT 5 SHAPE: slots no engine of
 * EAR reads otherwise (MORPH's, a kit's IMAGE's, the eighth lane level: a value out of the range there, 127 on a part
 * from before, goes to the default, smp_bank.c smp_poll) */
#define EAR_NX 15u
static const uint8_t EAR_X[EAR_NX] = {P_LN1, P_LN2, P_LN3, P_LN4, P_LN5, P_LN6, P_WRDEP, P_WDUST, P_MORPH, P_DXIMG,
                                      P_LN7, P_DRIFT, P_ED_PIT, P_ED_SHP, P_ELOOP};   /* ((beta 2) DRIFT: ANALOG's, gone
                                      * in EAR, voice.c reads it on no EAR engine; ENV DEST's PITCH SHAPE LOOP: nothing on
                                      * DRUM-S (its own envelope: m.envq15 0, the ADSR held at full), its page gone there,
                                      * back to 0 leaving it (ui.c)) */
#define EX_STRETCH 8u
#define EX_SHIFT 9u
#define EX_TRANS 10u
#define EX_TSRC 11u                  /* (beta 2) the transient from another slot (0 OFF, 1..16) */
#define EX_CONTR 12u                 /* .. TEXTURE: CONTRAST, DENSITY, VARIA */
#define EX_DENS 13u
#define EX_VARIA 14u
static uint32_t ear_nx(const engine_t *e) { return !e->xd ? 0u : e->nx ? e->nx : 8u; }
#define EX_SRC 4u
#define EX_BARS 5u
#define EX_RATE 6u
#define EX_DO 7u
static const char *const N_EAR_ONOFF[] = {"OFF", "ON", 0};
static const char *const N_REC_SRC[] = {"IN", "MAIN", "IN+MAIN", "T1", "T2", "T3", "T4", "T5", "T6", "THIS", 0};   /* ((beta17)
                                                         * T1..T6 a track alone, THIS the track that records: EXT's
                                                         * input as it processes it) */
static const char *const N_REC_BARS[] = {"1 BEAT", "2 BEAT", "1 BAR", "2 BAR", "4 BAR", "8 BAR", 0};
static const char *const N_REC_RATE[] = {"44K 8B", "22K 8B", "11K 8B", "44K 4B", "22K 4B", "11K 4B", 0};   /* (smp_rec.c: 8-bit mu-law, 4-bit ADPCM twice as long) */
static const char *const N_REC_DO[] = {"-", "REC", "SAVE", "RESET", "CHOP", 0};
static const char *const N_EAR_SLOT[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14",
                                         "15", "16", "LIVE", "MST", 0};
/* (an EDIT 5 knob an engine leaves empty: no card, the slot as every part holds it: 127, P_XPR's none, DRIFT's 0 %) */
#define EAR_X_NONE {"-", F_PCTINV, 0, 127, 127, 0}
#define EAR_REC_PAGE \
    {"SRC", F_ENUM, 0, 9, 1, N_REC_SRC}, {"BARS", F_ENUM, 0, 5, 2, N_REC_BARS}, \
    {"RATE", F_ENUM, 0, 5, 1, N_REC_RATE}, {"DO", F_ENUM, 0, 4, 0, N_REC_DO}

/* (beta17) a project read back: an extra slot that held the empty knob's 127 (EAR_X_NONE: the slot then had no knob
 * there) where the engine's knob now goes no higher, its default (not clamped to its top: SAMPLER's STRETCH, SHIFT and
 * CONTRAST, an old project's SAMPLER as it sounded) */
static void ear_fit_x(track_t *t, const engine_t *en)
{
    uint32_t k;
    if (!en->xd)
        return;
    for (k = 0; k < ear_nx(en); k++)
        if (en->xd[k].max < 127 && t->p[EAR_X[k]] >= 127)
            t->p[EAR_X[k]] = en->xd[k].def;
}
/* an extra's value on t, in its range (a value stored by another engine, or JIANT FM's 127: clamped) */
static int32_t ear_x(const track_t *t, const param_desc_t *xd, uint32_t k)
{
    k = k < EAR_NX ? k : 0u;
    return clamp(t->p[EAR_X[k]], xd[k].min, xd[k].max);
}

/* --------------------------------------------------------------------------------------- a voice's state --- */
typedef struct {                     /* TONE's and DESTROY's state (EXT's THRU: one a side, no voice) */
    int32_t lp, hp;                  /* TONE's states */
    int32_t hold;                    /* DESTROY's held sample (GRAIN: its next grain's countdown / phase) .. */
    uint16_t hcnt;                   /* .. and its count */
} ear_td_t;
typedef struct {
    srd_t r[2];                      /* the readers: A, and B (DRUM-S's MORPH, EXT's second head) */
    uint32_t pos[2];                 /* Q16 frames */
    uint16_t lo, hi;                 /* the region it plays, frames [lo, hi) */
    uint8_t slot[2];                 /* the slots A and B */
    uint8_t mode, dir, done, lane;   /* SAMPLER's MODE; the way it goes (0 forwards); 1 = over (done()); DRUM-S's lane */
    ear_td_t td;                     /* TONE, DESTROY */
    int16_t pan;                     /* -64 .. 64 */
    int32_t env;                     /* DRUM-S: the hit's decay, Q24; EXT: its crossfade */
    uint32_t inc;                    /* the last block's increment (Q16 frames a sample) */
    /* (shaping beta 1, DRUM-S's SHAPE) STRETCH and SHIFT: two grains a kit, half a grain apart; pos[] then the time
     * the hit has reached in its sample, the grains reading from where it was when each began */
    srd_t g[2];                      /* the second grain's readers (A, B; the first's: r[]) */
    uint32_t gp[2][2];               /* [kit][grain]: the grains' positions, Q16 frames */
    uint16_t gph;                    /* the first grain's phase (0 .. EAR_G - 1) */
    uint16_t age;                    /* samples since the hit (up to EAR_ATT: its transient, played as it is) */
    uint8_t gon;                     /* 1 = the grains run */
    int32_t tenv;                    /* TRANS: the transient's envelope, Q15 from the hit */
    /* (shaping beta 2) */
    int32_t xs[3];                   /* BLEND SPEC: the low-passes (200 Hz, 1 kHz, 5 kHz) on B - A */
    int32_t cf, cm;                  /* CONTRAST: the hit's level (a follower) and its loudest so far */
    int16_t cg;                      /* .. the gain it reached (Q12) */
    int16_t vst;                     /* VARIA: this hit's pitch (1/16 semitones) .. */
    uint16_t vg;                     /* .. and level (Q15) */
    int16_t bst;                     /* (beta57) BLEND SCALE: B's own pitch this hit (1/16 semitones) */
    int32_t plp, php;                /* (beta42) PUNCH page: BOOM's low-pass, SNAP's last sample */
    uint8_t tsl;                     /* T.SRC: 1 + the slot the transient comes from (0: its own; it reads through g[0] at
                                      * gp[0][1], free until the grains begin) */
    uint16_t fage;                   /* (beta128) DRUM-S frozen: the age it froze at (SYNTH's body, claps stand there) */
} ear_v_t;
#define EAR_G 1024u                  /* a grain: 23 ms */
#define EAR_ATT 441u                 /* the transient: the hit's first 10 ms, neither stretched nor shifted */
/* 2^(st16 / 192), Q16 (st16 in 1/16 semitones, +-60 semitones at most) */
static uint32_t ear_ratio(int32_t st16)
{
    return (pitch_inc((uint32_t)clamp(60 * 16 + st16, 0, 127 * 16)) / (pitch_inc(60u * 16u) >> 12)) << 4;
}
/* TRANS (-64 .. 63) on x, the hit's transient envelope e (Q15 from the hit, ~6 ms): up, the body under the transient
 * down (x 0.25 at 63: a hot sample has no room over it, the contrast is what is heard); down, the transient itself
 * (-64: from nothing, the hit swells in). Never louder than x */
static inline int32_t ear_trans(int32_t x, int32_t tr, int32_t e)
{
    int32_t g = tr > 0 ? 4096 - ((tr * 49 * ((32767 - e) >> 3)) >> 12) : 4096 - ((-tr * 64 * (e >> 3)) >> 12);
    return (x * g) >> 12;
}
/* CONTRAST (-64 .. 63; DRUM-S's TEXTURE, SAMPLER's SHAPE): the gain a block reaches, from the sound's level (a
 * follower, ev->cf) against its loudest (ev->cm): up, the quiet parts down (to the level cubed: tighter, gated); down,
 * they come up (up to x 8, never over the loudest: the tail held). The step a sample to it, Q12 */
static int32_t ear_ct_step(const ear_v_t *ev, int32_t ct, int32_t cg, uint32_t n)
{
    uint32_t cf = (uint32_t)ev->cf > 65535u ? 65535u : (uint32_t)ev->cf;
    int32_t r = ev->cm > 0 ? (int32_t)((cf << 15) / (uint32_t)ev->cm) : 32768, gq;
    r = r > 32768 ? 32768 : r;
    if (ct > 0)                                         /* (63: the level cubed, the quiet parts gone) */
        gq = (r * (32768 - ct * (32768 - r) / 63)) >> 15;
    else {                                              /* (-64: up to x 8, never over the loudest) */
        gq = 32768 + -ct * (32768 - r) * 7 / 64;
        if (r > 4096 && gq > (int32_t)(0x40000000u / (uint32_t)r))
            gq = (int32_t)(0x40000000u / (uint32_t)r);
    }
    return ((gq >> 3) - cg) / (int32_t)n;
}
/* .. a sample: the level followed (fast up, ~12 ms down), x at the gain */
static inline int32_t ear_ct(ear_v_t *ev, int32_t x, int32_t *cg, int32_t cgd)
{
    int32_t a = x < 0 ? -x : x;
    ev->cf += (a - ev->cf) >> (a > ev->cf ? 2 : 9);
    if (ev->cf > ev->cm)
        ev->cm = ev->cf;
    x = (x * *cg) >> 12;
    *cg += cgd;
    return x;
}
static ear_v_t ear_v[NTRK][NVOICE];
#define EV(T_, V_) (&ear_v[(uint32_t)((T_) - trk) % NTRK][(uint32_t)((V_) - (T_)->v) % NVOICE])
static uint8_t ear_last_note[NTRK];                     /* the part's last note: FEEDBK's pitch */
/* (beta42, the owner: "para los drum kits faltan modificadores que le agreguen punch") EDIT > PUNCH on DRUM-S, the
 * part's own, 0 .. 100 each, 0 none (the kit as before): PUNCH the master's PUNCH on this kit alone (the larger of the
 * two), SNAP the attack's highs up over the first ~13 ms (the click of the beater), BOOM the lows up (a one-pole low-pass
 * at ~150 Hz added back: the body, the thump), DRIVE the hit driven into a soft knee, the level held (denser, fatter).
 * Kept with the project ('D' 'P', a block per part with one set) */
enum { DP_PUNCH, DP_SNAP, DP_BOOM, DP_DRIVE, DP_N };
static int16_t ds_pk[NTRK][DP_N];
/* (beta32) FX > MASTER's PUNCH on DRUM-S, as DRUM-X's drum bus had it (gone with it; pnch_eff read by nothing since):
 * each hit by its age, its first ~3 ms up to x1.45, its body (~15 .. 115 ms) up to x1.7, back to unity by ~180 ms,
 * driven into a soft knee: the peak held, the body denser and louder, the tail whole. Q15, p 0..100, age in samples */
static int32_t ds_punch(uint32_t age, int32_t p)
{
    int32_t up = 32768 + p * 150, body = 32768 + p * 230;
    age >>= 5;                                          /* (the shape in steps of 32 samples) */
    return age < 4u ? up : age < 20u ? up + (body - up) * (int32_t)(age - 4u) / 16
                       : age < 160u ? body : age < 250u ? body + (32768 - body) * (int32_t)(age - 160u) / 90 : 32768;
}
/* (beta84, the owner: "faltan parametros para engordar los samples en los engines como hicimos con kit") the same
 * PUNCH page on SAMPLER, GRAIN, RADIO and EXT: on the part's mix, after its post (ear_fat, voice.c), each note
 * restarting the hit's age (ear_fs age: SNAP's and PUNCH's shapes) */
static struct { int32_t lp, hp; uint16_t age; } ear_fs[NTRK];
static void ear_fat(uint32_t ti, int32_t *out, uint32_t n)
{
    const int16_t *pk = ds_pk[ti % NTRK];
    int32_t pu = pk[DP_PUNCH], snap = pk[DP_SNAP] * 330, boom = pk[DP_BOOM] * 600, drv = pk[DP_DRIVE], x;
    uint32_t i, age = ear_fs[ti].age;
    if (!(pu | snap | boom | drv))
        return;
    for (i = 0; i < n; i++, age += age < 0xFFFFu) {
        x = out[i];
        if (snap) {                                     /* SNAP: the note's first ~13 ms's highs, fading */
            int32_t h = x - ear_fs[ti].hp;
            ear_fs[ti].hp = x;
            if (age < 600u)
                x += (int32_t)(((int64_t)h * (snap * (600 - (int32_t)age) / 600)) >> 14);
        }
        if (boom) {                                     /* BOOM: the lows (~150 Hz) added back */
            ear_fs[ti].lp += ((x - ear_fs[ti].lp) * 700) >> 15;
            x += (int32_t)(((int64_t)ear_fs[ti].lp * boom) >> 15);
        }
        if (snap || boom)
            x = clamp(soft_knee(x, 24000), -65535, 65535);
        if (drv)                                        /* DRIVE: into the knee, the level held */
            x = (soft_knee(clamp((x * (256 + drv * 10)) >> 8, -131071, 131071), 14000) * (512 - drv * 2)) >> 9;
        if (pu && age < 8000u)                          /* PUNCH: the note's attack and body up, into the knee */
            x = clamp(soft_knee((int32_t)(((int64_t)x * ds_punch(age, pu)) >> 15), 24000), -65535, 65535);
        out[i] = x;
    }
    ear_fs[ti].age = (uint16_t)age;
}
static uint32_t ear_rnd[NTRK] = {0x1234567u, 0x2345671u, 0x3456712u, 0x4567123u, 0x5671234u, 0x6712345u};
static uint32_t ear_rand(uint32_t ti)                   /* xorshift, the part's own (either core) */
{
    uint32_t x = ear_rnd[ti % NTRK];
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    ear_rnd[ti % NTRK] = x;
    return x;
}

/* Q16 frames a sample for a voice at increment inc (vmod_t.inc: the note's pitch, the bend, the glide in it) on slot s
 * tuned st semitones: 1.0 at the slot's root, at its own rate (FS >> sh) */
static uint32_t ear_rate(uint32_t inc, const smp_t *s, int32_t st)
{
    int32_t p = ((int32_t)s->root - st) * 16 + s->tn;
    uint32_t r = pitch_inc((uint32_t)clamp(p, 0, 127 * 16)) >> 12, q;
    if (!r)
        r = 1;
    q = (inc / r) << 4;
    q >>= s->sh;                                        /* (FS >> sh: its frames go by slower) */
    return q > (16u << 16) ? 16u << 16 : q;
}
/* .. from semitones off the root alone (DRUM-S: its lanes, no keyboard pitch) */
static uint32_t ear_rate_st(const smp_t *s, int32_t st16)
{
    uint32_t q = (pitch_inc((uint32_t)clamp(60 * 16 + st16 - s->tn, 0, 127 * 16)) / (pitch_inc(60u * 16u) >> 12)) << 4;
    q >>= s->sh;
    return q > (16u << 16) ? 16u << 16 : q;
}

/* TONE (0..127, 64 flat): below a low-pass darker as it goes down, above a high-pass brighter as it goes up; the
 * coefficient once a block */
static int32_t ear_tone_k(int32_t tone)
{
    int32_t d = tone - 64;
    if (!d)
        return 0;
    if (d < 0) {
        d = 64 + d;                                     /* 0 .. 63 */
        return -(400 + d * d * 8);                      /* (< 0: the low-pass's) */
    }
    return 60 + d * d * 6;
}
static inline int32_t ear_tone(ear_td_t *ev, int32_t x, int32_t k)
{
    if (k < 0) {
        ev->lp += ((x - ev->lp) * -k) >> 15;
        return ev->lp;
    }
    if (k > 0) {
        ev->hp += ((x - ev->hp) * k) >> 15;
        return x - ev->hp;
    }
    return x;
}
/* DESTROY (0..127): fewer bits and a lower rate as it goes up (16 bits -> 4, every sample -> every 9th) */
static inline int32_t ear_destroy(ear_td_t *ev, int32_t x, int32_t d)
{
    uint32_t hn;
    int32_t mask;
    if (!d)
        return x;
    hn = 1u + (uint32_t)d / 16u;
    mask = ~((1 << (d / 11)) - 1);
    if (++ev->hcnt >= hn) {
        ev->hcnt = 0;
        ev->hold = x & mask;
    }
    return ev->hold;
}

/* ------------------------------------------------------------------------- FEEDBK: feedback FM on the part --- */
/* (beta30, the owner: "Feedback deberia ser feedback FM no un resonador") The part's sum read back through a short line
 * whose delay its own output moves: y[n] = x(n - D(1 + y'[n-1])), y' the last two outputs averaged (an FM operator's
 * feedback, as the DX does it, against the chaos) and brought to full scale (the level followed, so a quiet sample
 * goes as far as a loud one). For a sine at the key's pitch that is sin(wn - wD - wD y'): exactly an operator fed back
 * with index wD, so D is set from the last note's period: FEEDBK 0 .. 100 % index 0 .. ~3 radians (a sine to a saw,
 * to noise at the top), less in the bass where the line runs out. FEEDBK 0 off (no delay); engine_t.post: after the
 * voices, before the part's FILTER; keeps the part rendering a moment after its voices (the line's tail) */
#define EAR_CMB 512u
static int16_t ear_cmb[NTRK][EAR_CMB];
static uint16_t ear_cmb_w[NTRK];
static uint8_t ear_cmb_tail[NTRK];
static int16_t ear_fy[NTRK][2];      /* the last two outputs */
static int32_t ear_fpk[NTRK];        /* the level followed */
static int32_t ear_fdm[NTRK];        /* D now, Q8 frames (glides to the new one across a block) */
static int32_t ear_flp[NTRK][2];     /* (beta84) the fed-back signal's low-pass, the output's */
static uint32_t ear_comb(track_t *t, int32_t *out, uint32_t n, int32_t fb, uint32_t live)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, w = ear_cmb_w[ti], per;
    int16_t *ln = ear_cmb[ti];
    int32_t dm, d0, dd, gq, fq, pk = ear_fpk[ti], y1 = ear_fy[ti][0], y2 = ear_fy[ti][1];
    int32_t fl = ear_flp[ti][0], ol = ear_flp[ti][1], ok = 32768 - fb * 175;
    if (!fb) {
        if (ear_cmb_tail[ti]) {                         /* (off: the line cleared once) */
            for (i = 0; i < EAR_CMB; i++)
                ln[i] = 0;
            ear_cmb_tail[ti] = 0;
            ear_fy[ti][0] = ear_fy[ti][1] = 0;
            ear_fdm[ti] = 0;
            ear_flp[ti][0] = ear_flp[ti][1] = 0;
        }
        return 0;
    }
    if (live)
        ear_cmb_tail[ti] = 24;                          /* (~70 ms after the last voice: the line empties) */
    else if (ear_cmb_tail[ti])
        ear_cmb_tail[ti]--;
    else
        return 0;
    per = 0xFFFFFFFFu / (pitch_inc((uint32_t)ear_last_note[ti] * 16u) | 1u);   /* (the period: 2^32 / the increment) */
    per = per > 4096u ? 4096u : per;
    /* (beta84, the owner: "el feedback sigue sonando muy extremo y chillón, genera mucho contenido agudo chirriante muy
     * rapido") the knob squared (the first half a warm thickening, the top ~1.9 rad: a saw, short of the noise), the
     * fed-back signal low-passed (~2.5 kHz: its highs no longer fold into a whistle) and the output darkened with the
     * amount (~10 kHz at a third, ~3 kHz at the top) */
    fq = fb * fb / 127;
    dm = (int32_t)((per * (uint32_t)fq * 156u) >> 8);   /* (Q8: index fq * 1.9 / 127 rad, over 2 pi, x the period) */
    dm = dm > (int32_t)((EAR_CMB / 2u - 2u) << 8) ? (int32_t)((EAR_CMB / 2u - 2u) << 8) : dm;
    d0 = ear_fdm[ti];
    dd = (dm - d0) / (int32_t)(n ? n : 1u);
    gq = (int32_t)((32767u << 10) / (uint32_t)(pk + 1024));   /* (Q10: the level to full scale, this block) */
    for (i = 0; i < n; i++) {
        int32_t x = clamp(out[i], -32767, 32767), f, o, y, a;
        uint32_t r, k;
        ln[w & (EAR_CMB - 1u)] = (int16_t)x;
        f = clamp((((int32_t)y1 + y2) >> 1) * gq >> 10, -32767, 32767);
        fl += ((f - fl) * 11000) >> 15;                 /* (~2.5 kHz) */
        f = fl;
        o = d0 + ((d0 * f) >> 15);                      /* (0 .. 2 D; d0 < 2^16, f < 2^15: within 32 bits) */
        r = (w << 8) - (uint32_t)o;
        k = r >> 8;
        y = ln[k & (EAR_CMB - 1u)];
        y += ((ln[(k + 1u) & (EAR_CMB - 1u)] - y) * (int32_t)(r & 255u)) >> 8;
        y2 = y1;
        y1 = y;
        a = y < 0 ? -y : y;
        pk = a > pk ? a : pk - (pk >> 11);
        ol += (int32_t)(((int64_t)(y - ol) * ok) >> 15);
        out[i] = ol;
        d0 += dd;
        w++;
    }
    ear_fdm[ti] = dm;
    ear_fpk[ti] = pk;
    ear_flp[ti][0] = fl;
    ear_flp[ti][1] = ol;
    ear_fy[ti][0] = (int16_t)y1;
    ear_fy[ti][1] = (int16_t)y2;
    ear_cmb_w[ti] = (uint16_t)w;
    return 1;
}

/* (beta45, the owner: "siempre todos los knobs deben poder hacer algo") the knobs a mode gives another job, a part's
 * own (0: off): [0] SAMPLER's CYCLE (SLICES out of SLICE: each note the next slice), [1] GRAIN's SKIP (DENSITY on
 * OSC: a period's grain left out at its odds). params.c ear_alt_desc, project.c 'A' 'L' */
#define ALT_N 2u
static int16_t ear_alt[NTRK][ALT_N];
static uint8_t ear_cyc[NTRK];                           /* CYCLE: the slice the next note plays */
/* ---------------------------------------------------------------- (beta44) MORPH on SAMPLER, GRAIN and EXT --- */
/* (the owner: "una pagina de morph en todos los motores") EDIT > MORPH: a second sound under the part, slot TO read from
 * each note (its pitch the note's, from the slot's root), looping while the part sounds; MORPH how far the part goes
 * to it: XFADE across, LAYER on top, RING the two multiplied, FOLLOW TO's sound carried by the part's own loudness (its
 * dynamics, the other one's colour). MOVE: MORPH swung by a slow triangle (0 still .. 8 Hz). DRUM-S keeps its own
 * MORPH (EDIT 2). engine_t.post, after the voices: the part's sum; params.c ID_MO0, project.c 'M' 'O' */
#define MO_N 4u
enum { MB_XFADE, MB_LAYER, MB_RING, MB_FOLLOW };
static int16_t mo_v[NTRK][MO_N];     /* MORPH 0..100, TO 0..15, BLEND, MOVE 0..100 */
static uint8_t ear_mo_n[NTRK];       /* the part's notes (note_on): TO from its start each time */
static struct {
    srd_t r;
    uint32_t pos, ph;
    int32_t g, ef;
    uint8_t n;
} ear_mo[NTRK];
static uint32_t ear_morph(track_t *t, int32_t *out, uint32_t n, uint32_t live)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, inc, fr, f, bl;
    const int16_t *mv = mo_v[ti];
    const smp_t *s = smp_get((uint32_t)clamp(mv[1], 0, 15));
    int32_t m = clamp(mv[0], 0, 100) * 327, g = ear_mo[ti].g, ef = ear_mo[ti].ef;
    uint32_t pos = ear_mo[ti].pos;
    if (!m || !s || !s->fr || (!live && !g)) {
        ear_mo[ti].g = 0;
        ear_mo[ti].n = ear_mo_n[ti];
        return 0;
    }
    if (ear_mo[ti].n != ear_mo_n[ti]) {                 /* (a note: TO from its start) */
        ear_mo[ti].n = ear_mo_n[ti];
        pos = 0;
        memset(&ear_mo[ti].r, 0, sizeof ear_mo[ti].r);
    }
    if (mv[3] > 0) {                                    /* MOVE: 0.03 .. 8 Hz, MORPH 0 .. its value */
        uint32_t ph = ear_mo[ti].ph + (uint32_t)(mv[3] * mv[3] + 15) * 78u * n, tri = ph >> 16;
        ear_mo[ti].ph = ph;
        tri = tri & 0x8000u ? 0xFFFFu - tri : tri;
        m = (int32_t)(((uint32_t)m * tri) >> 15);
    }
    fr = s->fr;
    bl = (uint32_t)clamp(mv[2], 0, 3);
    inc = ear_rate(pitch_inc((uint32_t)ear_last_note[ti] * 16u), s, 0);
    for (i = 0; i < n; i++) {
        int32_t a = clamp(out[i], -32767, 32767), b, y;
        g += live ? (32767 - g) >> 6 : -(g >> 11) - 1;  /* (the part's gate: 1.5 ms up, ~50 ms down) */
        if (g < 0)
            g = 0;
        f = pos >> 16;
        b = srd_lerp(&ear_mo[ti].r, s, pos, 1);
        f = f < fr - 1u - f ? f : fr - 1u - f;          /* (the loop's seam: 64 frames each side to 0) */
        if (f < 64u)
            b = b * (int32_t)f >> 6;
        b = (b * g) >> 15;
        b = (b * 5) >> 3;                               /* (TO about as loud as a voice of the part) */
        pos += inc;
        if ((pos >> 16) >= fr)
            pos -= fr << 16;
        switch (bl) {
        case MB_LAYER: y = a + ((b * m) >> 15); break;
        case MB_RING: y = a + (((((a * b) >> 15) - a) * m) >> 15); break;
        case MB_FOLLOW: {
            int32_t e = a < 0 ? -a : a;
            ef += (e - ef) >> (e > ef ? 3 : 10);
            y = a + (((((b * (ef > 8191 ? 32767 : ef << 2)) >> 15) - a) * m) >> 15);
            break; }
        default: y = a + (((b - a) * m) >> 15); break;
        }
        out[i] = y;
    }
    ear_mo[ti].pos = pos;
    ear_mo[ti].g = g;
    ear_mo[ti].ef = ef;
    return g > 0;
}

/* the stereo sides on for this part's block (dx_sl / dx_sr: what each side gives up; bus.c), cleared if no IMAGE did */
static void ear_sides(void)
{
    uint32_t j;
    if (dx_xon & 1u)
        return;
    dx_xon |= 1u;
    for (j = 0; j < CTL; j++)
        dx_sl[j] = dx_sr[j] = 0;
}
/* x panned p (-64 left .. 64 right) on top of what out[i] holds: the sum takes x, the other side gives it up */
static inline void ear_pan(int32_t *out, uint32_t i, int32_t x, int32_t p, uint32_t off)
{
    out[i] += x;
    if (p > 0)
        dx_sl[off + i] += (x * p) >> 6;
    else if (p < 0)
        dx_sr[off + i] += (x * -p) >> 6;
}
/* (voice.c: render's out is the part's buffer from the voice's sample: where in the block it starts) */
static inline uint32_t ear_off(void) { return vo_off_c[MC_CPU() & 1u]; }

/* ------------------------------------------------------------------- (beta86) UNISON: the analog detune --- */
/* (the owner: "un detune tipo engordado de sonido como en los sintes analogicos") EDIT > UNISON on every engine: the
 * part's sound and up to four copies of it, each a few cents off (DETUNE 0 .. 100: 0 .. 30 cents, squared: the first
 * half the fine beating, the top a wide supersaw-like spread), the sharp ones to the left, the flat ones to the right
 * (WIDTH), MIX how loud the copies against the part. Each copy a pitch shifter on a short line (~9 ms): two taps
 * sweeping through it half a window apart, crossfaded by a triangle (no clicks); works on chords, slices, anything.
 * After the part's post (voice.c), before PUNCH's chain. Kept with the project ('U' 'N'); DETUNE 0: off, no cost */
#define UN_N 4u
#define UN_LEN 256u
#define UN_WIN 200
static int16_t un_v[NTRK][UN_N];                         /* DETUNE 0..100, VOICES 1..4, WIDTH 0..100, MIX 0..100 */
static uint8_t un_on;                                    /* (a part's line in use: cleared when it starts) */
static struct { int16_t b[UN_LEN]; uint32_t ph[4]; uint32_t w; } un_x[NTRK] __attribute__((section(".pool")));
static void un_put(uint32_t ti, const int8_t *s)         /* (project.c, ui.c) a part's four, or the defaults */
{
    static const int16_t D[UN_N] = {0, 2, 60, 60};
    uint32_t k;
    for (k = 0; k < UN_N; k++)
        un_v[ti % NTRK][k] = s && (s[0] | s[1] | s[2] | s[3]) ? (int16_t)clamp(s[k], k == 1u ? 1 : 0, k == 1u ? 4 : 100) : D[k];
}
static void ear_uni(uint32_t ti, int32_t *out, uint32_t n)
{
    static const int16_t CM[4] = {1000, -1000, 470, -530}, PN[4] = {-64, 64, -44, 44}, KG[5] = {0, 200, 150, 125, 105};
    const int16_t *u = un_v[ti % NTRK];
    int32_t dt = clamp(u[0], 0, 100), nv = clamp(u[1], 1, 4), wd = clamp(u[2], 0, 100), mx = clamp(u[3], 0, 100);
    int32_t gd = 256 - mx * 90 / 100, gc = mx * KG[nv] / 100, c, dp[4], pn[4];
    uint32_t i, w, k, bit = 1u << (ti % NTRK);
    int16_t *b;
    if (!dt) { un_on &= (uint8_t)~bit; return; }
    b = un_x[ti % NTRK].b;
    if (!(un_on & bit)) {                               /* (a fresh line: no old sound in it) */
        for (i = 0; i < UN_LEN; i++) b[i] = 0;
        for (k = 0; k < 4u; k++) un_x[ti % NTRK].ph[k] = (uint32_t)k * 0x40000000u;
        un_on |= (uint8_t)bit;
    }
    for (c = 0; c < nv; c++) {                           /* (the phase a sample: Q32 of the window; up: the delay shrinks) */
        dp[c] = -(dt * dt * 3 / 10) * CM[c] / 1000 * 62;
        pn[c] = PN[c] * wd / 100;
    }
    if (wd) ear_sides();
    w = un_x[ti % NTRK].w;
    for (i = 0; i < n; i++) {
        int32_t x = clamp(out[i], -32767, 32767), acc = 0;
        b[w & (UN_LEN - 1u)] = (int16_t)x;
        for (c = 0; c < nv; c++) {
            uint32_t p = un_x[ti % NTRK].ph[c] += (uint32_t)dp[c], q, h;
            int32_t y = 0, g, yc;
            for (h = 0; h < 2u; h++, p += 0x80000000u) {
                uint32_t pos = (w << 16) - ((8u << 16) + (p >> 16) * (uint32_t)UN_WIN), kk = pos >> 16, fr = pos >> 8 & 255u;
                int32_t a = b[kk & (UN_LEN - 1u)], e = b[(kk + 1u) & (UN_LEN - 1u)];
                q = p >> 24;
                g = 255 - (q > 127u ? (int32_t)q * 2 - 255 : 255 - (int32_t)q * 2);
                y += ((a + (((e - a) * (int32_t)fr) >> 8)) * g) >> 8;
            }
            yc = (y * gc) >> 8;
            acc += yc;
            if (pn[c] > 0) dx_sl[i] += (yc * pn[c]) >> 6;
            else if (pn[c] < 0) dx_sr[i] += (yc * -pn[c]) >> 6;
        }
        out[i] = ((x * gd) >> 8) + acc;
        w++;
    }
    un_x[ti % NTRK].w = w;
}
