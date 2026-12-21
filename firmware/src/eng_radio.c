/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR beta78) RADIO, engine 12 (a number no engine of EAR had; the owner: "la radio la sacaria del sequencer, la
 * pondria sola como un engine mas, con una funcion de sampleo de pedazos para usar como sampler de ideas rapido"). The
 * part is a receiver: the air holds a hundred stations (DIAL 0 .. 999, 87.50 .. 107.48 MHz, a station every 0.20), each
 * songs made of the signal the device caught (the sample slots: the factory's and the recordings; beta88, beta89
 * below), on the tempo (from PLAY on the transport's grid); PARTS what of them is heard. Between two stations the static (a hiss, the neighbours' whistle); a step either side of one
 * is on it, and once the dial rests the set pulls the station in (as the HOME scanner does). (beta89: CLEAN gone, always
 * clean; EXTREME in its place: the harmony.) KEYS: GATE (the default, beta80) only while a note
 * holds (the steps cut the air), AIR all the time, SEEK a note tunes away while it holds (C4 the dial, a semitone a
 * station). While OCT+'s capture records the part the air is open whatever KEYS says. SCAN: the
 * dial walks on by itself, a station every 8 .. 1 bars. The part's FEEDBK, TONE, DESTROY as EXT's.
 * The capture (the quick sampler of ideas): OCT+ on any of its pages records what the part plays (THIS) into TARGET at
 * the next bar (SAVE > SAMPLES' BARS and RATE); OCT- CHOPs TARGET into a kit (smp_bank.c smp_go_poll). Then any SAMPLER or
 * DRUM-S plays it. Cost: one slot read a sample (srd_lerp), the static's few multiplies.
 *
 * EDIT 1 AIR      DIAL, EXTREME, GAIN, KEYS         EDIT 2 PROCESS FEEDBK, TONE, DESTROY, PARTS
 * EDIT 3 STATION  PITCH, SCAN, RANDOM, TARGET */
static const char *const N_RD_KEYS[] = {"AIR", "GATE", "SEEK", "PADS", 0};
enum { RK_AIR, RK_GATE, RK_SEEK, RK_PADS };   /* (beta119) PADS: the white keys play the pads, the air silent */
/* (beta88) PARTS: what of the song is heard (one alone: always, whatever the arrangement; to sample a piece) */
static const char *const N_RD_PARTS[] = {"FULL", "BEAT", "BASS", "CHORDS", "LEAD", "VOICES", "NOBEAT", 0};
static const uint8_t RD_PM[7] = {31, 1, 2, 4, 8, 16, 30};
/* (beta102, the owner: "no es claro como samplear .. tendria que tener un menu de sampleo o captura, depende que ocupe
 * menos espacio, si es captura deberia poderse setear el largo de un loop que tenga inicio y final") EDIT 4 CAPTURE: LOOP
 * holds the song playing now on LOOP bars from START (its first bar; the song's number SONG: a few bytes in the project,
 * no audio), the dial and the song's end ignored while it holds; OCT+ records it as audio into TARGET at RATE, the loop's
 * length, from its first bar. TARGET 15 (LOOP: the radio plays it no more), never its own BEAT */
/* (beta119, the owner: "la captura ... es bastante mala"; JIANT BYTE v1.9.9's sampler) the PADS: OCT+ held + a white key
 * catches what the radio plays now into that key's pad (F .. G, sixteen whites from the lowest key): its song's number,
 * the beat it starts on, its LEN, the station's family, EXTREME, WEIRD and PARTS; 10 B, no audio (the song is drawn
 * again from its number: the same notes on the same samples). KEYS PADS plays them: a white key (or a step of the
 * sequencer) its pad from its start, looped while held, the radio's own song silent; another pad cuts it (a 3 ms fade).
 * EDIT 4 CAPTURE: PAD the one shown, its LEN and START (the beat) turned there; OCT+ alone still records the air as
 * audio into TARGET (LEN long), OCT- CHOPs TARGET */
static const char *const N_RD_LEN[] = {"1/4", "1/2", "1 BAR", "2 BAR", "4 BAR", 0};
static const param_desc_t RADIO_X[8] = {
    {"PITCH", F_SEMI, -12, 12, 0, 0},
    {"SCAN", F_PCT, 0, 127, 0, 0},
    {"WEIRD", F_PCT, 0, 127, 24, 0},                  /* (beta108, the owner: "lo pone mucho mas frenetico, raro, mas idm") */
    {"TARGET", F_ENUM, 0, 15, 14, N_EAR_SLOT},
    {"PAD", F_INT, 1, 16, 1, 0},
    {"LEN", F_ENUM, 0, 4, 2, N_RD_LEN},
    {"START", F_INT, 1, 256, 1, 0},
    {"RATE", F_ENUM, 0, 5, 1, N_REC_RATE},
};
#define RX_PAD 4u
#define RX_LEN 5u
#define RX_START 6u
#define RX_RATE 7u
typedef struct { uint16_t u, st; uint8_t len, fam, h, r, pm, ok; } rpad_t;   /* (beta119) a pad: the song's number, its
                                                         * first step (16ths), LEN, the family, EXTREME, WEIRD, PARTS */
_Static_assert(sizeof(rpad_t) == 10u, "a pad is 10 B");
static rpad_t rd_pad[16] __attribute__((section(".pool"), aligned(4)));   /* (the project's 'R' 'P') */
static volatile uint8_t rd_arm;                         /* (ui_input.c) OCT+ held on a RADIO page: 1, 2 once a pad caught */
static volatile uint8_t rd_caught;                      /* (the pad last caught + 1: the page's message) */
static const preset_t RADIO_PRESETS[] = {
    {.name = "DIAL", .e = {50, 30, 96, RK_GATE, 0, 0, 0, 0}, .env = {0, 64, 127, 10}, FX(0, 0, 10, 30), .mono = TAG(FX)},
    {.name = "AIR", .e = {50, 30, 96, RK_AIR, 0, 0, 0, 0}, .env = {0, 64, 127, 10}, FX(0, 0, 10, 30), .mono = TAG(FX)},
    {.name = "STRANGE", .e = {77, 120, 96, RK_GATE, 0, -10, 0, 0}, .env = {0, 64, 127, 10}, FX(0, 0, 20, 40), .mono = TAG(FX)},
    {.name = "CUTS", .e = {23, 40, 96, RK_GATE, 0, 0, 0, 1}, .env = {0, 64, 127, 4}, FX(0, 0, 20, 10), .mono = TAG(DRUM)},
    {.name = "SEEKER", .e = {100, 70, 96, RK_SEEK, 0, 10, 0, 6}, .env = {0, 64, 127, 20}, FX(0, 20, 20, 40), .mono = TAG(PAD)},
};
/* (beta88, the owner: "deberia generar canciones"; "usa los kits y chops, las voces como fx y los presets tonales como
 * acordes y leads"; beta89: "parece la misma cancion con otro ritmo una y otra vez .. que la radio sea una radio: termina
 * un tema y empieza otro, y que nunca sea igual, que no puedas volver nunca al mismo tema"). A station plays songs, one
 * after the other: each from a seed never drawn before (the clock, the milliseconds since power-on, the noise), so a
 * song is never heard again, not even back on the same station; tuning in finds one already playing. The station keeps
 * a leaning (its family: HOUSE .. CHILL, the beat and the bass it starts from), RANDOM how far each song strays from it
 * and how abstract it gets, EXTREME (P_E1) how plain or strange its harmony: from minor / dorian / major triads to the
 * modes, harmonic minor, phrygian dominant, whole tone, octatonic .., rootless sevenths and ninths, quartal stacks,
 * clusters, chromatic chords. A song: a key and a scale; a progression of 2 .. 8 chords, a chord every half bar .. two
 * bars; how the chords are played (held, pushed ahead of the bar, 3-3-2, off the beat, euclidean, strummed); a lead of
 * its own (the PAD, the DRONE, a cowbell, a tom, a voice; a motif of 3 .. 7 notes on 16ths .. half notes, answered,
 * turned over); the drums (the family's, mutated, euclidean, a hat on 3 .. 7 steps over the bar, swing, the kit tuned);
 * a form (INTRO, A, B, BREAK, ABSTRACT, OUTRO, sections of 4 or 8 bars), then a bar of the station's voice, then the
 * next. The voices (9, 11, 13, 14) cut, pitched, stuttered, driven, more often; BREAK and ABSTRACT throw the part to the
 * delay and the reverb (fx.c). The bass and the sounds as beta88 (the owner: "el bajo puede permanecer"). */
enum { RDV_K, RDV_S, RDV_H, RDV_B, RDV_C, RDV_L = RDV_C + 6, RDV_X, RDV_N };   /* (beta119: two sets of chord voices) */
#define RS_SYN 255u                                     /* (beta119) a voice that is no slot: the bass, a sine and its octave */
typedef struct {
    srd_t r;
    uint32_t pos, inc, hold;
    int32_t e, a;
    uint16_t dk, lp;                                    /* lp: the frame it loops back to (a long release), 0 none */
    uint8_t sl, on, at;                                 /* at: its attack (a shift: 6 fast .. 13 a swell) */
} rdv_t;
typedef struct {
    uint32_t sd;
    uint16_t kk, sn, hh;
    uint8_t fam, key, n, np, hr, cm, cm2, snl, hhl, hln, sw, chop, cps, ls, llo, ln, ltot, lenv, cenv, lbm, cbm, lstu, vch, bars, secb, nsec, vd, lpc, hv, rv, sty, rch;
    int8_t dt;
    uint8_t sc[8], pd[8], pv[8], form[10], ld[8];
    int8_t pc[8], mot[8];
} rds_t;
typedef struct {
    rdv_t v[RDV_N];
    rds_t S;
    ear_td_t td;
    uint32_t u, j, fr, ld, mv, wph, ls, j0, lp0;   /* lp0: where the lead's note began (a stutter) */
    int32_t nz, gt, t1, t2, x1, fxd, fxs;
    int16_t d, hs;
    uint8_t k, ok, sty, lst, lst2;                      /* (lst2: the CAPTURE page's PAD shown + 1) */
    uint16_t u15;                                       /* (beta102) the song's number */
    uint8_t cset, pk, pon, ptg, pseen, pnote, fam;      /* (beta119) the chord set; the pad asked, the pad playing (+1),
                                                         * the triggers asked and seen, its note; the station's family */
    uint32_t pcl;                                       /* (the pad's own clock: samples since its key) */
    int32_t kd, hp;                                     /* (the kick's duck; the chords' high-pass) */
    uint8_t rq, rdv, cs;                                /* (beta108) the drums rolled this step (a bit a voice), in rdv parts;
                                                         * cs: the break's slice a roll goes back to */
} rdx_t;
#define RD_NI 2u                                        /* (beta119, the pool's room) two receivers: two RADIO tracks at most
                                                         * (a third shares the second's) */
static rdx_t rdx[RD_NI] __attribute__((section(".pool")));
static uint8_t rd_own[RD_NI];                          /* (the track + 1 each receiver serves) */
static rdx_t *rd_x(uint32_t ti)                         /* (the track's receiver: found, else a free one, from silence) */
{
    uint32_t i;
    for (i = 0; i < RD_NI; i++) if (rd_own[i] == ti + 1u) return &rdx[i];
    for (i = 0; i < RD_NI; i++)
        if (!rd_own[i] || trk[(rd_own[i] - 1u) % NTRK].engine != ENGI_RADIO) {
            rd_own[i] = (uint8_t)(ti + 1u); memset(&rdx[i], 0, sizeof rdx[i]); return &rdx[i];
        }
    return &rdx[RD_NI - 1u];
}
static const rdx_t *rd_xc(uint32_t ti)                  /* (the pages: the track's, never a claim) */
{
    uint32_t i;
    for (i = 0; i < RD_NI; i++) if (rd_own[i] == ti + 1u) return &rdx[i];
    return &rdx[0];
}
static volatile uint8_t rd_open;                        /* (beta80) the parts the recorder takes (smp_bank.c smp_poll) */
static uint32_t rd_rng = 0x6A09E667u;                   /* (the songs' seeds: stirred by the clock, the noise, the mix) */
static uint32_t rd_h(uint32_t a) { a ^= a >> 16; a *= 0x7FEB352Du; a ^= a >> 15; a *= 0x846CA68Bu; return a ^ (a >> 16); }
static uint32_t rd_sd(uint32_t u15) { return rd_h(u15 * 0x9E3779B1u + 0x7F4A7C15u); }   /* (a song's number: its seed) */
static __attribute__((noinline)) uint32_t rd_rn(uint32_t *s, uint32_t n) { *s = *s * 1664525u + 1013904223u; return rd_h(*s) % n; }
static __attribute__((noinline)) int rd_rp(uint32_t *s, int32_t p) { return (int32_t)rd_rn(s, 128u) < p; }
#define RN(n) rd_rn(&q, (uint32_t)(n))
#define RP(p) rd_rp(&q, (int32_t)(p))
/* the families (the station's leaning): 16 steps a bar, bit i step i: kick, snare (lane sl), hat (lane hl), bass (gate
 * bg steps), chords (cg) */
typedef struct { char nm[7]; uint16_t k, s, h, b, c; uint8_t sl, hl, bg, cg, chop; } rsty_t;
enum { RL_KICK, RL_SNARE, RL_CLAP, RL_CHAT, RL_OHAT, RL_TOM, RL_RIM, RL_PERC };
static const rsty_t RD_STY[9] = {
    {"HOUSE", 0x1111, 0x1010, 0x4444, 0x4444, 0x2424, RL_CLAP, RL_OHAT, 1, 1, 0},
    {"TECHNO", 0x1111, 0x1000, 0xEEEE, 0xEEEE, 0x4040, RL_CLAP, RL_CHAT, 1, 1, 0},
    {"HIPHOP", 0x0281, 0x1010, 0x5555, 0x0281, 0x0101, RL_SNARE, RL_CHAT, 3, 6, 0},
    {"DUB", 0x0100, 0x0100, 0x4444, 0x0C4D, 0x4444, RL_RIM, RL_CHAT, 2, 1, 0},
    {"BREAK", 0, 0x1010, 0, 0x0101, 0x0001, RL_SNARE, RL_CHAT, 6, 16, 1},
    {"POP", 0x0501, 0x1010, 0x5555, 0x5555, 0x1111, RL_SNARE, RL_CHAT, 2, 3, 0},
    {"CHILL", 0x0001, 0x0100, 0x4040, 0x0001, 0x0101, RL_RIM, RL_OHAT, 12, 8, 0},
    {"ABSTR", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},            /* (the names only: a song all abstract, one between songs) */
    {"- ID -", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};
/* the scales (12-bit: bit k the k-th semitone), from the plainest to the strangest: HARMONY reaches further down */
static const uint16_t RD_SCM[16] = {
    0x5AD, 0x6AD, 0xAB5, 0x6B5, 0x4A9, 0x5AB, 0xAD5, 0x9AD, 0xAAD, 0x5B3, 0x9CD, 0x4A3, 0x9B3, 0x555, 0x6DB, 0x56B,
};   /* aeolian dorian major mixolydian min-pentatonic phrygian lydian harmonic-min melodic-min phrygian-dom
      * hungarian-min in-sen double-harmonic whole-tone octatonic locrian */
static const uint8_t RD_PR[2][4][4] = {
    {{0, 5, 2, 6}, {0, 3, 4, 0}, {0, 6, 5, 6}, {0, 3, 5, 4}},    /* minor, dorian */
    {{0, 4, 5, 3}, {0, 5, 3, 4}, {5, 3, 0, 4}, {0, 3, 0, 4}},    /* major */
};
static const int8_t RD_STP[8] = {3, -3, 4, 1, -1, 2, -2, 5};    /* (a progression's steps: fourths, fifths first) */
static const int8_t RD_CO[7] = {-1, 1, 3, -3, 4, -4, 6};        /* (a chord moved off the scale, in semitones) */
static const uint8_t RD_VT[8][3] = {{0, 2, 4}, {2, 4, 7}, {4, 7, 9}, {0, 2, 6}, {0, 3, 4}, {2, 4, 6}, {0, 4, 8}, {0, 3, 6}};   /* (beta107: the triad and its
                                                         * inversions first; the stacks only as HARMONY climbs; no cluster) */
static const uint8_t RD_NP[8] = {2, 3, 4, 4, 4, 5, 6, 8};
static const uint16_t RD_KP[8] = {0x1111, 0x0101, 0x0281, 0x0921, 0x0111, 0x4901, 0x1191, 0x0505};
static const uint16_t RD_HP[6] = {0x5555, 0x4444, 0xFFFF, 0xEEEE, 0xDDDD, 0x2222};
static const uint8_t RD_SNL[4] = {RL_SNARE, RL_CLAP, RL_RIM, RL_SNARE};
static const uint8_t RD_HHL[5] = {RL_CHAT, RL_OHAT, RL_CHAT, RL_CHAT, RL_OHAT};   /* (beta107: no tom, no cowbell on the hat's
                                                         * steps: each a pitch of its own, detuned, off the song's key) */
static const uint8_t RD_LS[8] = {9, 11, 9, 9, 11, 9, 9, 11};   /* (the lead: the PAD or the DRONE; beta93, the owner: "los leads, acordes y
                                                         * bajos ... suenan empastados y desafinados": no voice, cowbell or tom, none has a pitch) */
static const uint8_t RD_LLO[4] = {67, 69, 70, 72};   /* (beta93: above the chords, not in them; beta107: an octave, no more) */
static const uint8_t RD_LD[8] = {4, 6, 8, 3, 4, 12, 2, 1};
static const uint8_t RD_BM[7] = {15, 15, 5, 3, 7, 12, 10};   /* (beta107: the lead a phrase and its answer) */
static const int8_t RD_MV[8] = {1, -1, 2, -2, 0, 3, -3, 5};
/* the sections: 0 INTRO 1 A 2 B 3 BREAK 4 ABSTRACT 5 OUTRO; their layers (1 drums 2 bass 4 chords 8 lead 16 voices) */
enum { SI, SA, SB, SBR, SAB, SO };
static const uint8_t RD_LAY[6] = {1 | 2, 1 | 2 | 4, 31, 4 | 8 | 16, 31, 1 | 2 | 4};   /* (beta107: the voices only in B, the break, abstract) */
static const uint8_t RD_VOX[4] = {8, 10, 12, 13};
static const int8_t RD_VP[8] = {0, 0, 0, -12, 0, 12, 0, -12};   /* (beta102: octaves only, no fifths: off the key) */
enum { RS_PAD = 9, RS_DRONE = 11, RS_LOOP = 14, RS_BEAT = 15 };
static uint16_t rd_eu(uint32_t k, uint32_t rot)         /* k hits spread over 16 steps, turned by rot */
{
    uint32_t i, m = 0;
    for (i = 0; i < 16u; i++)
        if ((i * k) % 16u < k) m |= 1u << ((i + rot) & 15u);
    return (uint16_t)m;
}
static uint16_t rd_mut(uint16_t m, uint32_t q, int32_t rn)   /* (RANDOM: a few steps flipped) */
{
    uint32_t k = (uint32_t)rn / 64u;                    /* (beta107: was / 40) */
    while (k--) m |= (uint16_t)(1u << (RN(8) * 2u + 1u));   /* (beta119: only added, on an off 16th: the groove kept) */
    return m;
}
/* a song from seed sd, family fam, HARMONY H, RANDOM R: each side from its own stream (a knob moves its side alone) */
static void rd_gen(rds_t *S, uint32_t sd, uint32_t fam, int32_t H, int32_t R)
{
    uint32_t q = sd, i, k, m;
    const rsty_t *D;
    int32_t d, ab;
    S->sd = sd; S->hv = (uint8_t)H; S->rv = (uint8_t)R;
    if (RP(R / 3)) fam = RN(7);                         /* (beta107: the station's family kept, but for RANDOM) */
    S->fam = S->sty = (uint8_t)fam;
    D = &RD_STY[fam];
    q = sd ^ 0x1234567u;                                /* the harmony */
    S->key = (uint8_t)RN(12);
    k = 3u + (uint32_t)H * 13u / 127u;
    i = RN(k);
    if (H > 64 && (m = RN(k)) > i) i = m;
    for (S->n = 0, m = 0; m < 12u; m++)
        if (RD_SCM[i] >> m & 1u) S->sc[S->n++] = (uint8_t)m;
    S->hr = (uint8_t)(RP(40) ? 32 : RP(30) ? 8 : 16);
    if (S->n == 7u && RP(120 - H / 2)) {               /* (beta107: the classic progressions far more often) */
        const uint8_t *P = RD_PR[S->sc[2] == 4u][RN(4)];
        for (S->np = 4, k = 0; k < 4u; k++) S->pd[k] = P[k];
    } else {
        S->np = RD_NP[RN(8)];
        for (S->pd[0] = 0, k = 1; k < S->np; k++)
            S->pd[k] = (uint8_t)(((int32_t)S->pd[k - 1] + RD_STP[RN(H > 64 ? 8 : 4)] + 7 * (int32_t)S->n) % (int32_t)S->n);
    }
    m = 1u + (uint32_t)H * 7u / 127u;
    i = RN(m);
    for (k = 0; k < S->np; k++) {
        S->pv[k] = (uint8_t)(RP(H / 2) ? RN(m) : i);
        S->pc[k] = (int8_t)(k && H > 96 && RP((H - 96) * 2) ? RD_CO[RN(7)] : 0);   /* (beta107: off the scale only near the top) */
    }
    q = sd ^ 0x2345678u;                                /* how the chords are played, the drums */
    S->cm = (uint8_t)RN(7);
    S->cm2 = (uint8_t)(RP(R + 30) ? RN(7) : S->cm);
    S->kk = rd_mut(RP(R / 2) ? rd_eu(3u + RN(4), RN(4)) : RP(30) ? RD_KP[RN(8)] : D->k, q + 1u, R);
    S->sn = RP(R / 3) ? (RP(64) ? 0x0100 : rd_eu(2u + RN(3), 4)) : D->s;
    S->snl = RP(64) ? D->sl : RD_SNL[RN(4)];
    S->hh = RP(64) ? D->h : RD_HP[RN(6)];
    S->hln = 16;
    if (RP(R / 4 + (R > 56 ? R - 56 : 0))) { S->hln = (uint8_t)(3u + RN(5)); S->hh = (uint16_t)(1u | RN(1u << S->hln)); }
    else S->hh = rd_mut(S->hh, q + 2u, R);
    S->hhl = RP(64) ? D->hl : RD_HHL[RN(5)];
    S->sw = (uint8_t)(RP(50) ? RN(4) * 5u : 0u);
    S->dt = (int8_t)((int32_t)RN(5) - 2 + (R > 64 ? (int32_t)RN(9) - 4 : 0));
    S->chop = (uint8_t)(D->chop || RP(R / 6 + (R > 48 ? R - 48 : 0)));   /* (WEIRD: the break cut up) */
    S->rch = (uint8_t)(R > 32 ? (R - 32) * 5 / 4 : 0);           /* (WEIRD: the drums rolled, 32nds .. 64ths) */
    if (R > 80 && RP(R - 64)) S->hh = (uint16_t)(S->hh | rd_eu(9u + RN(6), RN(16)));   /* (and the hat busier) */
    (void)RN(2); S->cps = RS_BEAT;      /* (beta102, the owner: "muchos sonidos desafinados": the LOOP
                                                         * has notes, stretched to the tempo it went off key; the BEAT alone) */
    S->lpc = (uint8_t)RN(8);
    q = sd ^ 0x3456789u;                                /* the lead */
    S->ls = RP(15) ? 255u : RD_LS[RN(R > 40 ? 8 : 3)];
    S->vch = 0u;                                        /* (beta93: never sung: a voice has no pitch; the voices stay the fx layer) */
    S->llo = RD_LLO[RN(4)];
    S->lenv = (uint8_t)RN(4);                           /* (a pluck, held, a long release, a swell) */
    S->cenv = (uint8_t)RN(4);
    S->lbm = RD_BM[RN(7)];                              /* (the bars of four it plays in: silences, answers) */
    S->cbm = RP(R / 3) ? RD_BM[RN(7)] : 15u;           /* (beta107: the chords every bar, but for RANDOM) */
    S->lstu = (uint8_t)(RP(R / 3 + (R > 64 ? R - 64 : 0)) ? 20u + RN(30) + (uint32_t)(R > 64 ? R - 64 : 0) / 2u : 0u);
    S->ln = (uint8_t)(3u + RN(6));
    m = 40u + RN(40);
    for (S->ltot = 0, d = (int32_t)RN(5), k = 0; k < 8u; k++) {
        S->ld[k] = RD_LD[RN(R > 50 ? 8 : 6)];          /* (its rhythm: durations, not a grid; spaced) */
        if (k < S->ln) S->ltot = (uint8_t)(S->ltot + S->ld[k]);
        S->mot[k] = (int8_t)(k && RN(100) >= m ? -128 : d);
        d += RD_MV[RN(R > 64 ? 8 : 5)];
        if (d < -3 || d > 9) d = (int32_t)RN(5);
    }
    q = sd ^ 0x456789Au;                                /* the form */
    S->secb = (uint8_t)(RP(R / 3) ? 4 : 8);
    {                                                   /* (beta107, the owner: "demasiado aleatorio en estructura": a form
                                                         * from a few songs' shapes; ABSTRACT only past RANDOM 80) */
        static const uint8_t FORM[6][6] = {{SA, SA, SB, SA, 0, 0}, {SA, SB, SA, SB, 0, 0}, {SA, SB, SBR, SB, 0, 0},
                                           {SA, SA, SB, SBR, SA, 0}, {SA, SB, SA, SBR, SB, 0}, {SA, SB, SB, 0, 0, 0}};
        const uint8_t *F = FORM[RN(6)];
        ab = R > 112 ? (R - 112) * 3 : 0;               /* (beta108: WEIRD frantic, not sparse: ABSTRACT only at its top) */
        i = 0;
        S->form[0] = SI;
        for (k = 1; k <= 5u && F[k - 1u]; k++)
            S->form[k] = (uint8_t)(i || (F[k - 1u] != SA && RP(ab)) ? SAB : F[k - 1u]);
        S->nsec = (uint8_t)(k - 1u);
        S->form[k] = SO;
    }
    if (i) S->sty = 7;
    S->bars = (uint8_t)((S->nsec + 2u) * S->secb);
    S->vd = (uint8_t)(8u + RN(16) + (uint32_t)R / 4u);   /* (beta107: the voices now and then, not every bar) */
}
static void rdv_go(rdv_t *v, uint32_t sl, uint32_t pos, uint32_t inc, int32_t a, uint32_t hold, uint32_t dk, int hard)
{
    v->sl = (uint8_t)sl; v->pos = pos; v->inc = inc; v->a = a; v->hold = hold; v->dk = (uint16_t)dk;
    v->r.ok = 0; v->on = 1; v->at = 6; v->lp = 0;
    if (hard) v->e = a;
}
static uint32_t rd_rate(uint32_t sl, int32_t note)     /* (a tonal slot at MIDI note: its root's distance) */
{
    const smp_t *s = smp_get(sl);
    return s && s->fr ? ear_rate_st(s, (note - (int32_t)s->root) * 16) : 0u;
}
/* a tonal note with an envelope: 0 a pluck, 1 held, 2 held then a long release (~1.5 s, looping), 3 a swell */
static void rd_tone(rdv_t *v, uint32_t sl, uint32_t pos, int32_t note, int32_t a, uint32_t g, uint32_t env)
{
    static const uint16_t DK[4] = {65514u, 65400u, 65531u, 65528u};
    const smp_t *s = smp_get(sl);
    if (!s || !s->fr) return;
    rdv_go(v, sl, pos, ear_rate_st(s, (note - (int32_t)s->root) * 16), a, env ? g : 300u, DK[env & 3u], 0);
    v->at = (uint8_t)(env == 3u ? 13u : 6u);
    v->lp = (uint16_t)(env >= 2u && (sl == RS_PAD || sl == RS_DRONE) ? s->fr / 3u : 0u);
}
static int32_t rd_note(const rds_t *S, int32_t d, int32_t lo, int32_t hi)
{
    int32_t n = lo - 12 + S->key, k = S->n;
    d += k * 8;
    n += S->sc[d % k] + 12 * (d / k - 8);
    while (n < lo) n += 12;
    while (n > hi) n -= 12;
    return n;
}
static void rd_drum(rdv_t *v, uint32_t sl, int32_t a, int32_t st)
{
    const smp_t *s = smp_get(sl);
    if (s && s->fr) rdv_go(v, sl, 0, ear_rate_st(s, st * 16), a, 0xFFFFFFFFu, 64000u, 1);
}
/* (the owner: "las voces ... deberian ser chops chiquitos de fonemas para que no moleste") a voice: a phoneme, one of
 * its 16 pieces, held a 32nd .. a 16th, low in the mix; never a phrase */
static void rd_vox(rdv_t *v, uint32_t sl, uint32_t r, int32_t st, uint32_t g)
{
    const smp_t *s = smp_get(sl);
    if (s && s->fr) rdv_go(v, sl, ((r & 15u) * (s->fr / 16u)) << 16, ear_rate_st(s, st * 16), 11000, g, 64000u, 0);
}
/* the song's step J (sixteenths since the clock's start): its hits and its notes */
static void rd_step(rdx_t *R, uint32_t J, uint32_t st, int32_t pt, uint32_t pm)
{
    const rds_t *S = &R->S;
    const rsty_t *D = &RD_STY[S->fam];
    uint32_t sj = J - R->j0, bar = sj >> 4, i = sj & 15u, sec, bis, ty, lay, k, r, rb, ci, cm, ab, tr = 0;
    int32_t deg, co, a;
    if (bar >= S->bars) {                               /* (the song is over: the station's voice, then the next) */
        R->sty = 8;
        if (bar == S->bars && !i && pm & 16u) rd_vox(&R->v[RDV_X], RD_VOX[S->sd >> 7 & 3u], S->sd >> 9, 0, st);   /* (a phoneme, not a phrase) */
        return;
    }
    R->sty = S->sty;
    R->rq = 0;
    sec = bar / S->secb; bis = bar % S->secb; ty = S->form[sec]; ab = ty == SAB;
    lay = pm == 31u || pm == 30u ? RD_LAY[ty] & pm : pm;
    if (ty == SI && bis < S->secb / 2u && pm >= 30u) lay &= 1u;   /* (beta119) the intro: the drums alone, then the bass */
    r = rd_h(S->sd ^ sj * 0x9E3779B1u);
    rb = rd_h(S->sd + bar * 0x85EBCA6Bu);
    ci = sj / S->hr % S->np;
    deg = S->pd[ci]; co = S->pc[ci];
    R->fxd = ab || ty == SBR ? 50 : S->fam == 3u ? 25 : 0;
    if (lay & 1u) {
        a = 30000 - (int32_t)(r & 4095u);
        if (ab) {                                       /* (abstract: a few hits, the toms and the bells tuned to the scale) */
            if (rd_eu(2u + (S->sd >> 3 & 3u), S->sd >> 8) >> i & 1u && r >> 12 & 1u)
                rd_drum(&R->v[RDV_H], (r >> 4 & 1u) ? RL_TOM : (r >> 5 & 1u) ? RL_PERC : RL_RIM, a * 2 / 3,
                        (r >> 8 & 3u) ? 0 : -12);       /* (beta102: as recorded, or an octave down: the TOM and the PERC
                                                         * a quarter tone off any note, "tuned" to the scale they were off it) */
        } else if (S->chop) {                           /* (a break cut in sixteenths, played in another order) */
            if (!(r >> 20 & 7u) && i & 2u)           /* (beta90: the voices' syllables cut in with the break) */
                rd_vox(&R->v[RDV_X], RD_VOX[r >> 23 & 3u], r >> 25, 0, st / 2u);
            else if (!(i & 1u) || (r & 3u) == 0u) {
                const smp_t *s = smp_get(S->cps);
                if (s && s->fr >= 512u) {
                    uint32_t c = (r >> 8 & 3u) ? i : (r >> 12) & 15u, fs = s->fr / 16u;
                    if (bis == S->secb - 1u && i >= 12u) c = 4u + (i & 1u) * 8u;
                    uint32_t inc = ((uint32_t)s->fr << 12) / st;
                    if (S->rv > 64u && !(r >> 27 & 3u)) inc *= 2u;   /* (WEIRD: a slice an octave up, twice as quick) */
                    rdv_go(&R->v[RDV_K], S->cps, (c * fs) << 16, inc, 30000, st * 2u - 64u, 63000u, 1);
                    R->cs = (uint8_t)c;
                    if ((r >> 13) % 128u < S->rch) { R->rq = 1u << RDV_K; R->rdv = (uint8_t)(2u + (r >> 17) % 3u); }
                }
            }
        } else {
            if (S->kk >> i & 1u) { rd_drum(&R->v[RDV_K], RL_KICK, a, 0); R->kd = 32767; }   /* (beta119: and the duck) */   /* (beta102: the kick as recorded, under the bass) */
            if (ty != SI) {
                if (S->sn >> i & 1u) rd_drum(&R->v[RDV_S], S->snl, a * 4 / 5, S->dt);
                else if ((bis == S->secb - 1u || (S->rv > 64u && (bis & 3u) == 3u)) && i >= 12u && rb & 1u) {
                    rd_drum(&R->v[RDV_S], S->snl, 9000 + (int32_t)(i - 12u) * 5000, S->dt);
                    if (S->rch) { R->rq |= 1u << RDV_S; R->rdv = (uint8_t)(2u + (i & 1u)); }   /* (the fill rolled) */
                }
            }
            if (S->hh >> (S->hln == 16u ? i : sj % S->hln) & 1u) rd_drum(&R->v[RDV_H], S->hhl, i & 2u ? a / 2 : a / 3, S->dt);
            if ((r >> 13) % 128u < S->rch) {            /* (WEIRD: a roll, 32nds .. 64ths: the hat, the snare, now and
                                                         * then the kick) */
                R->rq |= (uint8_t)((S->hh >> (S->hln == 16u ? i : sj % S->hln) & 1u ? 1u << RDV_H : 0u) | (ty != SI && S->sn >> i & 1u ? 1u << RDV_S : 0u) |
                                   (S->kk >> i & 1u && !(r >> 21 & 3u) ? 1u << RDV_K : 0u));
                R->rdv = (uint8_t)(2u + (r >> 17) % 3u);
            }
        }
    }
    if (lay & 2u) {
        int32_t n = rd_note(S, deg, 36, 50) + co;     /* (beta93: C2 .. D3, the DRONE not two octaves down) */
        if (ab ? !(bar & 1u) && !i : D->b >> i & 1u) {
            if (i && (r & 7u) == 0u) n += (r & 8u) ? 12 : 7;
            rdv_go(&R->v[RDV_B], RS_SYN, 0, pitch_inc((uint32_t)clamp(n + pt, 12, 100) * 16u), 21000, st * (ab ? 32u : D->bg ? D->bg : 2u),
                   65420u, 0);                          /* (beta119: was the DRONE stretched: out of tune, in the mud) */
            R->v[RDV_B].at = 7;
        }
    }
    if (lay & 4u) {                                     /* (the chords, as the song plays them) */
        uint32_t g = 2u, c3 = ci, sk = 0;
        cm = ab ? 7u : ty == SB ? S->cm2 : S->cm;
        switch (cm) {
        case 0: tr = !(sj % S->hr) || !i; g = 14u; break;                              /* held */
        case 1: tr = !((sj + 2u) % S->hr) || i == 10u; c3 = (sj + 2u) / S->hr % S->np; g = 5u; break;   /* pushed */
        case 2: tr = 0x1041u >> i & 1u; g = 3u; break;                                  /* 3-3-2 */
        case 3: tr = 0x4444u >> i & 1u; g = 1u; break;                                  /* off the beat */
        case 4: tr = rd_eu(2u + (rb >> 3) % 4u, rb >> 6) >> i & 1u; g = 2u; break;       /* euclidean, another each bar */
        case 5: tr = sj % S->hr < 6u && !(sj % 2u); sk = 1; g = 12u; break;             /* strummed */
        case 6: tr = D->c >> i & 1u; g = D->cg ? D->cg : 2u; break;                      /* the family's */
        default: tr = !(bar & 1u) && !i; g = 32u;                                        /* abstract: a cluster, low */
        }
        if (tr && (cm == 7u || S->cbm >> (bar & 3u) & 1u)) {
            uint32_t cb = RDV_C + 3u * (R->cset ^= 1u);
            for (k = 0; k < 3u; k++) {                  /* (beta119) the chord before rings out under this one */
                rdv_t *o = &R->v[RDV_C + 3u * (R->cset ^ 1u) + k];
                o->hold = 0; o->lp = 0; if (o->dk < 65480u) o->dk = 65480u;
            }
            for (k = 0; k < 3u; k++) {
                static const uint8_t OPEN[3] = {0, 4, 7};      /* (beta93: abstract an open fifth, not a low cluster) */
                uint32_t v = S->pv[c3];
                if (sk && k != sj % S->hr / 2u) continue;
                rd_tone(&R->v[cb + k], RS_PAD, 0, rd_note(S, (int32_t)S->pd[c3] + (cm == 7u ? OPEN[k] : RD_VT[v][k]), 55, 71) + S->pc[c3] + pt,
                        8500 - (int32_t)(r >> (k * 4) & 1023u), st * g, cm == 7u ? 2u : S->cenv);
            }
        }
    }
    if (lay & 8u && S->ls != 255u && S->lbm >> (bar & 3u) & 1u) {   /* (the lead: its phrase, answered, over the chords) */
        uint32_t ps = (bis * 16u + i) % S->ltot, t0 = 0, lsl = S->vch ? S->vch : S->ls;
        int32_t m, d;
        for (k = 0; k < S->ln && t0 < ps; k++) t0 += S->ld[k];
        if (ab) {
            if (r % 100u < 14u)
            {
                const smp_t *vs = smp_get(lsl);           /* (sung: a phoneme, a pluck; else held, a long release) */
                rd_tone(&R->v[RDV_L], lsl, S->vch && vs ? (r >> 4 & 15u) * (vs->fr / 16u) << 16 : 0u,
                        rd_note(S, (int32_t)(r >> 8) % (2 * (int32_t)S->n), 60, 86) + pt, S->vch ? 8000 : 13000, st * 6u, S->vch ? 0u : 2u);
            }
        } else if (t0 == ps && k < S->ln && (m = S->mot[k]) != -128) {
            const smp_t *vs = smp_get(lsl);
            d = deg + m;
            if (bar & 2u) d = rb & 2u ? deg - m + 4 : d + 2;   /* (every other two bars: turned over, or a step up) */
            if (ty == SB) d += S->sd >> 11 & 1u ? 2 : -1;
            rd_tone(&R->v[RDV_L], lsl, S->vch && vs ? ((k * 5u + sec * 3u) % 16u * (vs->fr / 16u)) << 16 : 0u,   /* (sung: a phoneme a note) */
                    rd_note(S, d, S->llo, S->llo + 12) + co + pt, S->vch ? 9000 : 12500, S->vch ? st : st * S->ld[k], S->vch ? 0u : S->lenv);
            R->lp0 = R->v[RDV_L].pos;
            R->lst = (uint8_t)(r % 100u < S->lstu ? 1u + (r >> 8 & 3u) : 0u);
        } else if (R->lst && R->v[RDV_L].on) {          /* (a stutter: the note again, cut short) */
            rdv_t *v = &R->v[RDV_L];
            R->lst--;
            v->pos = R->lp0; v->r.ok = 0; v->hold = st / 2u; v->lp = 0; v->dk = 65300u;
        }
    }
    if (lay & 16u) {                                    /* (the voices: a section's start, then now and then; stuttered) */
        static const uint8_t VI[8] = {0, 4, 8, 12, 6, 10, 14, 2};
        uint32_t pi = VI[rb >> 4 & 7u];
        if ((!bis && !i && rb & 1u) || (rb % 100u < S->vd && (i == pi || (rb >> 9 & 1u && i > pi && i <= pi + 2u))))
            rd_vox(&R->v[RDV_X], RD_VOX[(rb >> 12) & 3u], (rb >> 14) + i, RD_VP[(rb >> 16) % (S->rv > 50u ? 8u : 4u)] + pt,
                   rb >> 9 & 1u ? st / 2u : st);         /* (a phoneme a step: a 32nd stuttered, else a 16th) */
    }
}
static int32_t rdv_run(rdv_t *v, const smp_t *s)
{
    int32_t x;
    if (!v->on) return 0;
    if (v->sl == RS_SYN) {                              /* (beta119) the bass: a sine and a quarter of its octave, in tune */
        x = (sine_i(v->pos) * 5 + sine_i(v->pos << 1) * 3) >> 3;
        v->pos += v->inc;
        s = 0;
    } else {
    if (s && v->pos >= (uint32_t)s->fr << 16 && v->lp && v->lp < s->fr) v->pos -= (uint32_t)(s->fr - v->lp) << 16;   /* (a long release: around again) */
    if (!s || v->pos >= (uint32_t)s->fr << 16) { v->on = 0; v->e = 0; return 0; }
    x = srd_lerp(&v->r, s, v->pos, 0);
    v->pos += v->inc;
    }
    if (v->hold) { v->hold--; v->e += (v->a - v->e) >> v->at; }
    else if ((v->e = (int32_t)((uint32_t)v->e * v->dk >> 16)) < 8) { v->on = 0; v->e = 0; }
    return x * v->e >> 15;
}
/* the next song: a seed never drawn before; off bars already played (tuning in) */
static void rd_next(rdx_t *R, uint32_t ti, uint32_t fam, int32_t H, int32_t Rn, uint32_t off)
{
    uint32_t k;
    rd_rng = rd_h(rd_rng + fm1_ms * 2654435761u + R->j * 40503u + (uint32_t)R->nz + ti + R->ls * 0x9E3779B1u + R->mv);
    R->u15 = (uint16_t)(rd_rng & 0x7FFFu);              /* (beta102: a number, 32768 songs a family: SONG recalls one) */
    rd_gen(&R->S, rd_sd(R->u15), fam, H, Rn);
    R->j0 = (R->j & ~15u) - (off % (R->S.bars / 2u + 1u)) * 16u;
    for (k = 0; k < RDV_N; k++) if (k != RDV_X) R->v[k].on = 0, R->v[k].e = 0;
}

/* (beta119) a note's white key from the lowest key at the octave (F): 0 .. 15, -1 a black key or past the sixteenth */
static int32_t rd_white(uint32_t note)
{
    static const int8_t WI[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6};
    int32_t w = WI[note % 12u], b = 53 + 12 * song.octave;
    if (w < 0) return -1;
    w = (int32_t)(note / 12u) * 7 + w - ((b / 12) * 7 + 3);
    return w >= 0 && w < 16 ? w : -1;
}
static const uint8_t RD_LENS[5] = {4, 8, 16, 32, 64};   /* (LEN: 16ths) */
static void radio_note_on(struct track *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    rdx_t *R = rd_x(ti);
    int32_t w = rd_white(v->note);
    ear_last_note[ti] = v->note; ear_fs[ti].age = 0;
    if (w < 0) return;
    if (rd_arm && ti == song.sel % NTRK) {              /* (OCT+ held: catch what plays now into the key's pad) */
        uint32_t L = RD_LENS[clamp(ear_x(t, RADIO_X, RX_LEN), 0, 4)], sj = R->j - R->j0, q = L < 16u ? L : 16u;
        rpad_t *P = &rd_pad[w];
        if (!R->S.bars || sj >> 4 >= R->S.bars || R->pon) { rd_caught = 0xFFu; return; }   /* (between songs, or a pad) */
        P->u = R->u15; P->st = (uint16_t)(sj - sj % q); P->len = (uint8_t)clamp(ear_x(t, RADIO_X, RX_LEN), 0, 4);
        P->fam = R->fam; P->h = R->S.hv; P->r = R->S.rv; P->pm = (uint8_t)clamp(t->p[P_E7], 0, 6); P->ok = 1;
        t->p[EAR_X[RX_PAD]] = (int16_t)(w + 1);
        rd_arm = 2; rd_caught = (uint8_t)(w + 1);
        return;
    }
    if (clamp(t->p[P_E3], 0, 3) == RK_PADS && rd_pad[w].ok) {   /* (PADS: this pad from its start) */
        R->pk = (uint8_t)(w + 1); R->pnote = v->note; R->ptg++;
        t->p[EAR_X[RX_PAD]] = (int16_t)(w + 1);
    }
}
static void radio_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    (void)t; (void)v; (void)out; (void)n; (void)m;      /* (the air is the part's: radio_post) */
}
static uint32_t radio_post(struct track *t, int32_t *out, uint32_t n)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, k, live = 0, h, st, c, pm, fam, sw, lb;
    rdx_t *R = rd_x(ti);
    const int16_t *p = t->p;
    const smp_t *vs[RDV_N];
    int32_t d = clamp(p[P_E0], 0, 999), keys, s, a, hs, g, wf, gt, scan, tk, ds, pt, H, Rn, lpc, dka;
    int32_t lvl = clamp(p[P_E2], 0, 127);
    for (k = 0; k < NVOICE; k++)
        live |= t->v[k].active;
    keys = clamp(p[P_E3], 0, 3);
    if (keys == RK_PADS) {                              /* (beta119) the pads: the key's still held? a new one asked? */
        uint32_t held = 0;
        for (k = 0; k < NVOICE; k++)
            held |= t->v[k].active && t->v[k].note == R->pnote;
        if (!held) R->pk = 0;
        if (R->pk != R->pon || R->ptg != R->pseen) {    /* (a change: down to silence first, 3 ms, then the pad) */
            if (R->gt <= 64) {
                R->pon = R->pk; R->pseen = R->ptg; R->pcl = 0;
                if (R->pon) {
                    const rpad_t *P = &rd_pad[(R->pon - 1u) & 15u];
                    rd_gen(&R->S, rd_sd(P->u), P->fam, P->h, P->r);
                    R->u15 = P->u; R->j0 = 0; R->ok = 0;
                    for (k = 0; k < RDV_N; k++) R->v[k].on = 0, R->v[k].e = 0;
                }
            }
        }
    } else R->pon = 0;
    c = R->pon ? R->pcl : song.playing ? ms_clock : R->fr;
    if (R->pon) R->pcl += n;
    else if (!song.playing) R->fr += n;
    rd_rng += (uint32_t)out[0] ^ c;
    scan = ear_x(t, RADIO_X, 1);
    if (scan)                                           /* SCAN: a station on every 8 .. 1 bars */
        d = (d + (int32_t)(c / (div_samples(2) * 16u) / (8u - (uint32_t)scan * 7u / 127u)) * 10) % 1000;
    if (keys == RK_SEEK && live)
        d = clamp(d + ((int32_t)ear_last_note[ti] - 60) * 10, 0, 999);
    gt = keys == RK_PADS ? (R->pon && R->pon == R->pk && R->ptg == R->pseen ? 4096 : 0) :
         keys == RK_AIR || live || (rd_open >> ti & 1u) ? 4096 : 0;   /* (beta80: SEEK too a note's; a capture of
                                                         * the part's: the air open while it records) */
    if (d != (int32_t)R->ld) { R->ld = (uint32_t)d; R->mv = 0; } else if (R->mv < 1u << 28) R->mv += n;
    s = (d + 5) / 10;
    a = d - s * 10; a = a < 0 ? -a : a;
    hs = a <= 1 ? 0 : (a - 1) * 65;
    {   /* (the set pulls the station in once the dial rests: 250 ms, then gone in 600) */
        uint32_t ag = R->mv / 44u;
        if (ag > 250u) hs = ag >= 850u ? 0 : hs * (int32_t)(850u - ag) / 600;
    }
    R->d = (int16_t)d; R->hs = (int16_t)hs;
    h = rd_h((uint32_t)s * 2654435761u + 0x9E3779B9u);
    fam = h % 7u;
    R->fam = (uint8_t)fam;
    H = clamp(p[P_E1], 0, 127);
    Rn = ear_x(t, RADIO_X, 2);
    {   /* (beta119) the CAPTURE page's PAD: its LEN and START shown; turned, the pad's */
        uint32_t pi = (uint32_t)clamp(ear_x(t, RADIO_X, RX_PAD), 1, 16) - 1u;
        rpad_t *P = &rd_pad[pi];
        int16_t *pl = &t->p[EAR_X[RX_LEN]], *ps = &t->p[EAR_X[RX_START]];
        if (pi + 1u != R->lst2) { R->lst2 = (uint8_t)(pi + 1u); if (P->ok) { *pl = P->len; *ps = (int16_t)(P->st / 4u + 1u); } }
        else if (P->ok) { P->len = (uint8_t)clamp(*pl, 0, 4); P->st = (uint16_t)((clamp(*ps, 1, 256) - 1) * 4); }
    }
    st = div_samples(2);                                /* (a sixteenth) */
    if (!R->ok || R->u >= st || R->j != c / st) {       /* (a jump: the clock moved, the tempo) */
        R->u = c % st; R->j = c / st; R->ok = 1;
    }
    if (R->pon) {                                       /* (beta119) a pad: its song, its own LEN from its START */
        const rpad_t *P = &rd_pad[(R->pon - 1u) & 15u];
        lb = RD_LENS[P->len % 5u]; H = P->h; Rn = P->r;
        hs = 0; R->hs = 0;
    } else {
        lb = 0;
        if (keys == RK_PADS) hs = 0, R->hs = 0;         /* (PADS: no air, no static) */
        else if ((uint32_t)s + 1u != R->ls) {           /* (another station: a song already playing on it) */
            R->ls = (uint32_t)s + 1u;
            rd_next(R, ti, fam, H, Rn, rd_h(rd_rng) >> 4);
        } else if (R->S.hv != H || R->S.rv != Rn)       /* (a knob: the same song, its harmony or its strays redrawn) */
            rd_gen(&R->S, R->S.sd, fam, H, Rn);
    }
    R->k = 9;
    R->fxs += (R->fxd - R->fxs) / 4;                    /* (the throws to the delay, the reverb: fx.c) */
    rd_fxs[ti] = (int8_t)R->fxs;
    for (k = 0; k < RDV_N; k++) vs[k] = R->v[k].on ? smp_get(R->v[k].sl) : 0;
    g = 256 - hs * 3 / 4;
    if (!R->nz) R->nz = 0x1F2E3D4C + (int32_t)ti;
    wf = (int32_t)(300u + (uint32_t)hs * 11u) * 97391;  /* (the whistle: 300 Hz .. ~3 kHz, the farther the higher) */
    tk = ear_tone_k(clamp(p[P_E5], -64, 63) + 64);
    ds = clamp(p[P_E6], 0, 127);
    lvl = lvl * lvl * 4 / 9;                            /* (96: x 1, Q12) */
    pt = ear_x(t, RADIO_X, 0);
    pm = RD_PM[R->pon ? rd_pad[(R->pon - 1u) & 15u].pm % 7u : (uint32_t)clamp(p[P_E7], 0, 6)];
    dka = R->S.fam < 2u ? 20000 : R->S.fam == 3u || R->S.fam == 6u ? 6000 : 12000;   /* (the duck: HOUSE TECHNO the most) */
    lpc = 9000 + R->S.lpc * 1400;                      /* (beta93: was 4200 + 1100 a step: the chords and the bass in mud) */
    sw = st * R->S.sw / 64u;
    for (i = 0; i < n; i++) {
        int32_t x, tn, fx, nzv = ((int32_t)(noise32(&R->nz) >> 16) - 32768) * hs >> 12;   /* (beta88: the static a quarter of what it was, the owner: "bajale el volumen al noise") */
        if (R->u == (R->j & 1u ? sw : 0u)) {            /* (a step, the odd ones swung) */
            if (lb) {                                   /* (beta119) a pad: LEN 16ths from its START, again and again */
                uint32_t s0 = rd_pad[(R->pon - 1u) & 15u].st;
                rd_step(R, s0 + R->j % lb, st, pt, pm);
            } else if (keys != RK_PADS) {
                if ((R->j - R->j0) >> 4 > R->S.bars) rd_next(R, ti, fam, H, Rn, 0);
                rd_step(R, R->j, st, pt, pm);
            }
            for (k = 0; k < RDV_N; k++) vs[k] = R->v[k].on ? smp_get(R->v[k].sl) : 0;
        } else if (R->rq && R->rdv && R->u && R->u % (st / R->rdv) == 0u) {   /* (beta108: a roll's next hit) */
            for (k = RDV_K; k <= RDV_H; k++)
                if (R->rq >> k & 1u) {
                    rdv_t *v = &R->v[k];
                    vs[k] = smp_get(v->sl);
                    v->pos = k == RDV_K && R->S.chop && vs[k] ? (R->cs * (vs[k]->fr / 16u)) << 16 : 0u;
                    v->r.ok = 0; v->on = 1; v->a = v->a * 3 / 4; v->e = v->a;
                }
        }
        if (++R->u >= st) { R->u = 0; R->j++; }
        {
            int32_t y[RDV_N];
            for (k = 0; k < RDV_N; k++) y[k] = rdv_run(&R->v[k], vs[k]);
            x = y[RDV_K] + y[RDV_S] + (y[RDV_H] * 3 >> 2);
            tn = y[RDV_C] + y[RDV_C + 1] + y[RDV_C + 2] + y[RDV_C + 3] + y[RDV_C + 4] + y[RDV_C + 5];
            R->hp += (tn - R->hp) * 900 >> 15;          /* (beta119) the chords without their mud: a high-pass ~200 Hz */
            tn = tn - R->hp + y[RDV_B] + y[RDV_L];
            tn = tn * (32767 - (R->kd * dka >> 15)) >> 15;   /* (the kick's duck on the bass and the chords) */
            R->kd -= R->kd >> 11;
            fx = y[RDV_X];
        }
        R->t1 += (tn - R->t1) * lpc >> 15;              /* (the low-pass: the tonal's, two poles; the voices', one) */
        R->t2 += (R->t1 - R->t2) * lpc >> 15;
        R->x1 += (fx - R->x1) * 9000 >> 15;
        fx = R->x1;                                     /* (the voices clean, under the music: no drive) */
        x = ((x + R->t2 + clamp(fx, -24000, 24000)) * 11 >> 4) * g >> 8;
        R->wph += (uint32_t)wf;
        x += nzv + (hs > 20 ? (sine_i(R->wph) * (hs - 20)) >> 13 : 0);
        x = ear_destroy(&R->td, ear_tone(&R->td, x, tk), ds);
        R->gt += (gt - R->gt) >> 6;
        out[i] += (int32_t)(((int64_t)x * lvl * R->gt) >> 24);
    }
    return ear_comb(t, out, n, clamp(p[P_E4], 0, 127), 1u) | 1u;
}
#undef RN
#undef RP
static const char *rd_name(const rdx_t *R) { return RD_STY[R->sty % 9u].nm; }   /* (the page: the song's family) */
static const engine_t ENG_RADIO = {
    .name = "RADIO",
    .page_title = {"AIR", "PROCESS", "STATION", "CAPTURE"},
    .edit = {
        {"DIAL", F_INT, 0, 999, 500, 0},
        {"EXTREME", F_PCT, 0, 127, 30, 0},                 /* (beta89: CLEAN gone, always clean; the harmony: NICE 0 .. EXTREME) */
        {"GAIN", F_PCT, 0, 127, 96, 0},
        {"KEYS", F_ENUM, 0, 2, RK_GATE, N_RD_KEYS},
        {"FEEDBK", F_PCT, 0, 127, 0, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0},
        {"DESTROY", F_PCT, 0, 127, 0, 0},
        {"PARTS", F_ENUM, 0, 6, 0, N_RD_PARTS},
    },
    .xd = RADIO_X,
    .nx = 8,                                            /* (beta79: no REC page, SAVE > SAMPLES records; beta102: CAPTURE) */
    .presets = RADIO_PRESETS,
    .npresets = sizeof RADIO_PRESETS / sizeof RADIO_PRESETS[0],
    .knob = {P_E0, P_E1, P_E7, P_E4},
    .poly = 1,
    .note_on = radio_note_on,
    .render = radio_render,
    .post = radio_post,
};
