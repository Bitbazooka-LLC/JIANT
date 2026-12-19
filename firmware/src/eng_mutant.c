/* (V10.9.31, engine 13: ADD's number, ADD retired in V10.9.30) MUTANT: JIANT BYTE's MUTANT V6 made small for JIANT
 * FM's room; (V10.9.33, the owner: "tiene que sonar más yoy", "un generador de bajos de dubstep bien extremos",
 * "generalmente es el sonido yoy y variaciones") rebuilt as the yoy the way it is made: a dense source, driven, through
 * two resonant peaks moving against each other as a vocal tract's (F1 a resonant low pass, F2 a band pass: the vowel
 * says i -> o -> i on the wobble), the sample rate dropping with the wobble (the downsampler that makes it "talk"),
 * driven again after, a clean sine sub under it:
 *   SOUND  WAVE (WUB a sine bent by itself, SAW and its twin, GROWL a sine FM'd an octave up, SQUARE; neighbours
 *          mixed, the four in a ring), MORPH (inside the wave: the bend, the detune, the FM index, the width; the
 *          wobble takes it up), DRIVE (before the peaks and after them; past 64 the downsampler and the bitcrush on
 *          the gesture), COMB (V10.9.37, was SUB: a comb tuned to the note, swept by the gesture; the sub fixed)
 *   YOY    PATTERN (STEADY every step says it, E3 E5 OFFBEAT those steps alone), SPEED (the step: 1/2 1/4 1/8 1/8T
 *          1/16 1/32; each step one "yoy"), AMOUNT (how far it moves the vowel, MORPH and the downsampler), VOWEL (the two vowels it moves between: YOY i-o, YAH i-a,
 *          WOW u-a, OI o-i, YEA e-a, WAH u-o, YOU i-u, EOW e-o, AYE a-i, OUI u-i)
 * The wobble's phase from the note, on the song's beats (fx.c deq_beat). The matrix's SHAPE moves MORPH. State in the
 * voice's own: ph[0] the wave, ph[1] its twin, ph[2] the sub; s[0] s[1] F1, s[2] the wobble, s[3] the last beat, s[4]
 * s[5] F2, s[6] the downsampler smoothed, s[7] its held sample (high 16) and clock (low 16). No RAM of its own */
static uint32_t deq_beat;                               /* (fx.c) */
enum { MT_WUB, MT_SAW, MT_GRL, MT_SQR, MT_NW };
static const uint16_t MT_PATM[4] = {0x0000u, 0x4949u, 0x1249u, 0x4444u};   /* the 1/16 hits: none, E3 x2, E5, offbeats */
static const uint8_t MT_SPD[6] = {1, 2, 4, 6, 8, 16};  /* half cycles a beat: 1/2 1/4 1/8 1/8T 1/16 1/32 */
/* (V10.9.41) each VOWEL's peak, from (the gesture closed) to (open), as tsvf cutoffs: YOY 1.6 -> 2.5 kHz (the clean
 * references'), YAH 1.2 -> 2.6, WOW 0.7 -> 1.6, OI 2.5 -> 1.6, YEA 2.0 -> 1.2, WAH 0.9 -> 1.8, YOU 2.5 -> 0.9, EOW 2.0 ->
 * 1.1, AYE 1.3 -> 2.5, OUI 0.9 -> 2.5 kHz */
static const uint16_t MT_YP[10][2] = {{20590, 22901}, {19100, 23104}, {16309, 20590}, {22901, 20590}, {21745, 19100}, {17611, 21200}, {22901, 17611}, {21745, 18650}, {19515, 22901}, {17611, 22901}};
/* (V10.9.43, the owner: "mutant puede usar cosas que ya tiene VOICE") each VOWEL's two vowels on VOICE's axis (A E I O U:
 * eng_formant.c vowel_at, Hillenbrand's formants and bandwidths): their F1 a Klatt resonator (VOICE's fres_coef) beside
 * the swept peak, the vowel's body as VOICE sings it */
#define MT_A 0
#define MT_E (32 << 8)
#define MT_I (64 << 8)
#define MT_O (96 << 8)
#define MT_U (127 << 8)
static const uint16_t MT_VP[10][2] = {{MT_E, MT_A}, {MT_I, MT_A}, {MT_U, MT_A}, {MT_O, MT_I}, {MT_E, MT_A}, {MT_U, MT_O},
    {MT_I, MT_U}, {MT_E, MT_O}, {MT_A, MT_I}, {MT_U, MT_I}};
/* (V10.9.44, the owner: "these sounds have three OTTs, a compressor, a clipper, an EQ: inside the engine, one compact
 * formula that gives that chain's feel") the CHAIN: the voice split in three bands (two one-poles: ~150 Hz, ~2.5 kHz),
 * each band's level followed (its mean, a block's: up fast, down ~25 ms) and brought towards its own target (the
 * EQ: the body's mids the loudest), the gain 2^(p (log2 T - log2 e)), p up to 0.9 (three OTTs stacked: near a full
 * levelling), up to x8 / x1/8; then a clipper. Its state a track's (MUTANT is mono): .eu_keep, set at the note */
static int32_t mt_ch[NTRK][5] __attribute__((section(".eu_keep.mt")));   /* l1 l2 (the splits), e0 e1 e2 (the bands') */
static const int32_t MT_CT[3] = {2600, 7000, 9000};     /* (the bands' targets, their mean |x|: low, mid (the body), high) */
static __attribute__((noinline)) int32_t mt_log2(uint32_t u)   /* log2 u, Q12 (~0.01 octave) */
{
    int32_t n = 31 - __builtin_clz(u | 1u), f = (int32_t)(((u << (31 - n)) >> 19) & 0xFFFu);
    return (n << 12) + f + ((f * (4096 - f)) >> 13) * 11 / 8;   /* (log2 (1 + f) ~ f + .34 f (1 - f)) */
}
static void mutant_note_on(track_t *t, voice_t *v)
{
    if (!v->env) {
        v->ph[0] = v->ph[1] = v->ph[2] = 0;
        memset(mt_ch[(uint32_t)(t - trk) % NTRK], 0, sizeof mt_ch[0]);   /* (the CHAIN from rest) */
    }
    v->s[2] = 0;                                         /* (the gesture from the note's start: its beats) */
    v->s[3] = (int32_t)deq_beat;
}
static __attribute__((noinline)) int32_t mt_osc(uint32_t w, uint32_t ph, uint32_t ph2, int32_t mo)
{
    int32_t a, b;
    switch (w) {
    case MT_WUB: return SINE[(ph + (uint32_t)(SINE[ph >> 22] * mo) * 400u) >> 22];   /* (a sine bent by itself: ~2.4 rad) */
    case MT_GRL: return SINE[(ph + (uint32_t)(SINE[(ph << 1) >> 22] * mo) * 420u) >> 22];   /* (FM'd an octave up) */
    case MT_SQR: return (ph >> 16) < 32768u + (uint32_t)mo * 200u ? 30000 : -30000;
    default:                                             /* SAW: a saw and its twin */
        a = (int32_t)(ph >> 16) - 32768; b = (int32_t)(ph2 >> 16) - 32768;
        return (a + b) >> 1;
    }
}
/* (V10.9.38, the reference's chops) the gate at the note's beat q (Q15): with a PATTERN, its steps sound and the rest
 * a third as loud (V10.9.39), each step cut its last eighth (the gap that makes the chop); STEADY never cut */
static __attribute__((noinline)) int32_t mt_gate(uint32_t q, uint32_t sp, uint32_t pat, int32_t am)
{
    uint32_t pos = (q >> 1) * sp, f = pos & 0xFFFFu;
    int32_t fa = f < 6144u ? (int32_t)(6144u - f) * 3 * am / 127 : 0;   /* (the front, AMOUNT's share: none held) */
    if (!pat) return 32767 + fa;                         /* (STEADY: never cut, its fronts too) */
    if (f > 57344u) return 0;                            /* (the gap) */
    if (fa && ((pat >> ((pos >> 16) & 15u)) & 1u)) return 32767 + fa;   /* (V10.9.40, the
                                                         * owner: "le faltaría más transiente": a step's front up to
                                                         * 1.55x, falling over its first ~9 %) */
    if (!((pat >> ((pos >> 16) & 15u)) & 1u)) return 11000;   /* (V10.9.39: the rest a third, not silent: the
                                                         * reference's chops are its gaps, it is rarely quiet) */
    return f < 1024u ? (int32_t)(f << 5) : 32767;        /* (a 1/64 step's attack: no click) */
}
static inline uint32_t dr_hash(uint32_t x) { x *= 0x9E3779B1u; x ^= x >> 15; x *= 0x85EBCA77u; return x ^ (x >> 13); }
/* the two neighbour waves mixed (fr: w1's share, /256) */
static __attribute__((noinline)) int32_t mt_mix(uint32_t w0, uint32_t w1, int32_t fr, uint32_t ph, uint32_t ph2, int32_t mo)
{
    int32_t x = mt_osc(w0, ph, ph2, mo);
    return fr ? x + ((mt_osc(w1, ph, ph2, mo) - x) * fr >> 8) : x;
}
/* the gesture at the note's beat q (Q16): its step's "yoy" if PATTERN says that step, times AMOUNT (0 .. 32767) */
static __attribute__((noinline)) int32_t mt_curve(uint32_t q, uint32_t sp, uint32_t pat, int32_t am)
{
    uint32_t pos = (q >> 1) * sp;                        /* (the steps, Q16: q x sp / 2) */
    if (pat && !((pat >> ((pos >> 16) & 15u)) & 1u)) return 0;
    return (int32_t)((uint32_t)am * ((uint32_t)(32768 - SINE[((pos >> 6) + 256u) & 1023u]) >> 1) >> 7);
}
static void mutant_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t wv, mo = clamp(p[P_E1] + ((m->shape - (64 << 8)) >> 8), 0, 127), am = clamp(p[P_E6], 0, 127), md, dg;
    int32_t md0, wb, dw, mb, dm;
    uint32_t pat, sp, cq;
    int32_t gt, dgt, gh, yf, cgn[3], *ch;
    uint32_t ea[3];
    int32_t dv = clamp(p[P_E2], 0, 127), drv = 4096 + dv * 240, sub = 60 * 258, cg = clamp(p[P_E3], 0, 127) * 2, fr;
    uint32_t w0, w1, i, b = deq_beat, d, inc = m->inc, inc2, ds;
    uint32_t vi = (uint32_t)clamp(p[P_E7], 0, 9);
    int32_t c1, ic1 = v->s[0], ic2 = v->s[1], hold = v->s[6];
    uint32_t dclk = (uint32_t)v->s[7] & 0xFFFFu;
    int32_t sh = v->s[7] >> 16 << 1;                     /* (the held sample, 16 bits over the clock's: s[7]) */
    tsvf_t f1;
    fres_t r1;
    int32_t z1 = v->s[4], z2 = v->s[5];
    if (n > CTL) n = CTL;
    /* (V10.9.36, the owner: "le falta definición a las modulaciones, parecen bytebeats random") the wobble a defined
     * gesture: SPEED cuts the note into steps (from the note's start, on the song's beats), each step one "yoy" (the
     * curve 0 -> 1 -> 0, (1 - cos) / 2 of the step), PATTERN which steps say it (STEADY all; E3 E5 OFFBEAT theirs, the
     * others closed). No doubled speed, no wave mutating on a hit: the same gesture each time */
    d = b - (uint32_t)v->s[3];                           /* (the song's beats this block, Q16) */
    v->s[3] = (int32_t)b;
    pat = MT_PATM[clamp(p[P_E4], 0, 3)];
    sp = MT_SPD[clamp(p[P_E5], 0, 5)];                   /* (steps: half of it a beat) */
    md0 = mt_curve((uint32_t)v->s[2], sp, pat, am);
    v->s[2] += (int32_t)d;                               /* (the note's beats, Q16) */
    md = mt_curve((uint32_t)v->s[2], sp, pat, am);
    /* (V10.9.41, the owner's clean references, "el formante suena claro": measured, a yoi there is one resonant low
     * pass's peak swept (~1.6 -> 2.5 kHz) and the sample rate held near 5 kHz, its image R - f moving against the
     * peak, the two meeting at R / 2 and parting: the contrary-motion peaks, no second filter; clean, no hard drive)
     * the peak from the one vowel's F2 to the other's */
    c1 = MT_YP[vi][0] + ((MT_YP[vi][1] - MT_YP[vi][0]) * md >> 15);
    /* (V10.9.42, from the owner's references, vfd-plugin-suite's YOI-BOI: its onset glides in from a "Y", F2 ~2.3 kHz,
     * and a consonant's noise burst; the idea, its code not taken) each step's front, AMOUNT's share, the peak from
     * 2.3 kHz into the vowel (the "y" of "yoy") and a short noise into it (the consonant) */
    gt = mt_gate((uint32_t)v->s[2] - d, sp, pat, am) << 8;
    yf = gt > 32767 << 8 ? ((gt >> 8) - 32767) * 16 / 9 : 0;   /* (the front, 0 .. 32767) */
    c1 += (22469 - c1) * (yf >> 1) >> 14;
    tsvf_coef_k(&f1, c1, 560);                           /* (the peak: resonant, Q ~12) */
    {
        int32_t vf[3], vb[3];
        vowel_at(MT_VP[vi][0] + ((MT_VP[vi][1] - MT_VP[vi][0]) * md >> 15), vf, vb);
        fres_coef(&r1, (uint32_t)vf[0], (uint32_t)vb[0]);   /* (F1, VOICE's) */
    }
    /* (V10.9.35, the owner: "extremadamente ruidoso") the wave, MORPH and the hit's class ramped through the block
     * sample by sample (they stepped a block at a time: a 689 Hz zipper, the FM's index jumping) */
    wb = clamp(p[P_E0], 0, 127) * (MT_NW - 1) * 256 / 127;
    wv = wb << 8; dw = 0;                                 /* (V10.9.36: the wave where WAVE puts it) */
    mb = mo; mo = (md0 << 7) & ~127; dm = ((md - md0) << 7) / (int32_t)(n ? n : 1u);   /* (md, Q22 .. a ramp) */
    inc2 = inc + (inc >> 12) * (uint32_t)(2 + (mb + ((127 - mb) * md >> 15)) / 8);   /* (the twin: up to ~0.4%, was 3%) */
    /* (V10.9.36) the downsampler on the note's own cycle: ds steps a cycle (128 .. 8 as DRIVE past 64 and the gesture
     * rise), a sample held from one step to the next, so what it adds stays the note's harmonics (a free-running clock
     * aliased against the note: the bytebeat-like crackle); 0 off */
    /* (V10.9.41) the sample rate R held from 9 kHz (DRIVE 16) to ~3.3 kHz (127), on the note's cycle (ds steps a
     * cycle, R / f0: its images stay harmonics); under DRIVE 16 off */
    ds = dv >= 8 ? 5080u * 97391u / (inc | 1u) : 0u;    /* (V10.9.44: R at the references' ~5 kHz, DRIVE the CHAIN's) */
    ds = ds > 1024u ? 1024u : ds < 4u && ds ? 4u : ds;
    cq = dv > 64 ? (uint32_t)((dv - 64) * md >> 15) * 6u / 63u : 0u;    /* (the bitcrush: bits off, up to 6 of 16 (was 10),
                                                         * DRIVE past 64 times the gesture) */
    dg = 4096 + dv * 96;                                  /* (V10.9.44: the clipper, DRIVE's) */
    {   /* the CHAIN's gains for this block, from its bands' levels (p: DRIVE's, three OTTs at the top) */
        uint32_t j;
        ch = mt_ch[(uint32_t)(t - trk) % NTRK];
        for (j = 0; j < 3u; j++) {
            int32_t o = (dv * 115 >> 7) * (mt_log2((uint32_t)MT_CT[j]) - mt_log2((uint32_t)ch[2 + j] + 16u)) >> 7;   /* (p ~ 0 .. 0.9) */
            cgn[j] = (int32_t)(dx_pow2((uint32_t)(16384 + clamp(o, -3 * 4096, 3 * 4096))) >> 8);   /* (Q12) */
            ea[j] = 0;
        }
    }
    gh = (127 - am) * 6 * 16;                           /* (V10.9.41: the highs over the low pass 0 closed .. 1.5x open, the
                                                         * references' clean balance; AMOUNT 0 ~0.75x) */                  /* (closed: dark with AMOUNT up, AMOUNT 0 a bright still tone) */
    gh += (int32_t)((uint32_t)md * (uint32_t)(1536 * 16 - gh) >> 15);   /* (the highs' gain, Q10 x 16: 0.2 .. 4.5, the gesture;
                                                         * per block) */
    if (gt > 32767 << 8) gh += ((gt >> 8) - 32767) * 16 / 9;   /* (the front brighter: up to +2x its highs) */   /* (the chop: its ramp through the block, Q23) */
    dgt = ((mt_gate((uint32_t)v->s[2], sp, pat, am) << 8) - gt) / (int32_t)(n ? n : 1u);
    for (i = 0; i < n; i++) {
        /* (V10.9.43, YOI-BOI's articulation: the index up at the onset) a front takes MORPH half way up */
        int32_t wq = (wv >> 8) & (MT_NW * 256 - 1), mi = mb + ((127 - mb) * (mo >> 7) >> 15) + (yf * (127 - mb) >> 16), x, y;
        fr = wq & 255; w0 = (uint32_t)wq >> 8; w1 = (w0 + 1u) & (MT_NW - 1u);
        x = mt_mix(w0, w1, fr, v->ph[0], v->ph[1], mi);
        if (cg) {                                         /* (V10.9.37, the owner: "comb afinado") COMB: the wave less
                                                         * itself a fraction of its cycle on (a comb tuned to the note,
                                                         * no line: the wave's own phase), the fraction from 1/2 (the
                                                         * even harmonics out: hollow) to 1/8 on the gesture (metal) */
            uint32_t of = 0x80000000u - (uint32_t)(mo >> 7) * 49152u;
            x -= mt_mix(w0, w1, fr, v->ph[0] + of, v->ph[1] + of, mi) * cg >> 8;
            x >>= 1;
        }
        wv += dw; mo += dm;
        if (yf) x += ((int32_t)dr_hash(v->ph[0] + i) >> 17) * yf >> 15;   /* (the consonant: a hash of the phase) */
        x = softclip(x * drv >> 12) >> 1;
        /* (V10.9.38, the owner's reference growl: bright, dense to the top, the vowels peaks in it, not a low pass
         * closing) the whole band, the two formants' band passes on it ((ic1 before + after) / 2) */
        y = tsvf_lp(&f1, x, &ic1, &ic2) * 3 >> 1;
        {   /* F1: VOICE's resonator (Q30, the signal x 64 inside), its output beside the peak */
            int32_t a = (int32_t)((mac2_64(r1.a, x << 6, r1.b, z1) + mul64(r1.c, z2) + (1 << 29)) >> 30);
            z2 = z1; z1 = clamp(a, -(1 << 28), 1 << 28);
            y += z1 >> 6;                                /* (V10.9.44: whole: the body, the references' 400 .. 700 Hz) */
        }           /* (the resonant low pass: its peak and the body under it) */
        if (!ds) sh = y;
        else { uint32_t sg = ((v->ph[0] >> 20) * ds) >> 12;   /* (the cycle's step) */
               if (sg != dclk) dclk = sg, sh = y; }
        y += (sh - y) * 5 >> 3;                           /* (V10.9.41: the hold 5/8 in: its images ~-8 dB, the clean
                                                         * references') */
        y = cq ? y >> cq << cq : y;                     /* (V10.9.37, the owner: "un bitcrush ayuda al yoy") */
        y = clamp(y, -200000, 200000) >> 1;
        {   /* the CHAIN: three bands, each to its target, then the clipper */
            int32_t lo, mi2, hi;
            ch[0] += (y - ch[0]) * 700 >> 15; ch[1] += (y - ch[1]) * 11000 >> 15;
            lo = ch[0]; mi2 = ch[1] - ch[0]; hi = y - ch[1];
            ea[0] += (uint32_t)(lo < 0 ? -lo : lo); ea[1] += (uint32_t)(mi2 < 0 ? -mi2 : mi2); ea[2] += (uint32_t)(hi < 0 ? -hi : hi);
            y = (lo * cgn[0] + mi2 * cgn[1] + hi * cgn[2] + ((y * 0) )) >> 12;
            y = softclip(clamp(y, -120000, 120000) * dg >> 12) >> 1;   /* (the clipper) */
        }
        y += SINE[v->ph[2] >> 22] * sub >> 15;
        y = clamp(y, -40000, 40000) * (gt >> 8) >> 15; gt += dgt;   /* (the chop, the sub with it; 32-bit) */
        v->ph[0] += inc; v->ph[1] += inc2; v->ph[2] += inc;
        out[i] += voice_amp(y >> 1, m, i) << 1;
    }
    {   /* the bands' levels: their block's mean, up at once, down ~25 ms */
        uint32_t j;
        for (j = 0; j < 3u; j++) {
            int32_t mn = (int32_t)(ea[j] / (n ? n : 1u)), *e = &ch[2 + j];
            *e += mn > *e ? (mn - *e) >> 1 : (mn - *e) >> 4;
        }
    }
    v->s[0] = ic1; v->s[1] = ic2; v->s[4] = z1; v->s[5] = z2; v->s[6] = hold;
    v->s[7] = (int32_t)(((uint32_t)(clamp(sh, -65536, 65534) >> 1) << 16) | dclk);
}
static const char *const N_MTPAT[4] = {"STEADY", "E3", "E5", "OFFBEAT"};
static const char *const N_MTSPD[6] = {"1/2", "1/4", "1/8", "1/8T", "1/16", "1/32"};
static const char *const N_MTVW[10] = {"YOY", "YAH", "WOW", "OI", "YEA", "WAH", "YOU", "EOW", "AYE", "OUI"};
/* {WAVE, MORPH, DRIVE, SUB, PATTERN, SPEED, AMOUNT, VOWEL}, {A D S R}, fenv, mono */
static const preset_t MUTANT_PRESETS[] = {
    {"YOY", {42, 70, 88, 0, 0, 2, 127, 0}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"WUB", {0, 90, 90, 0, 0, 1, 127, 2}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"GROWL", {85, 90, 100, 50, 2, 4, 127, 5}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"RIDDIM", {127, 40, 90, 40, 3, 3, 127, 1}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"METAL", {42, 70, 80, 110, 0, 2, 127, 7}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (V10.9.37) */
    {"CRUSH", {85, 60, 124, 0, 1, 2, 127, 8}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
};
static const engine_t ENG_MUTANT = {
    .name = "MUTANT",
    .page_title = {"SOUND", "YOY"},
    .edit = {
        {"WAVE", F_PCT, 0, 127, 0, 0},
        {"MORPH", F_PCT, 0, 127, 60, 0},
        {"DRIVE", F_PCT, 0, 127, 70, 0},               /* (V10.9.44: the CHAIN's depth too: three OTTs, the clipper) */
        {"COMB", F_PCT, 0, 127, 0, 0},                /* (V10.9.37: was SUB, the sub now fixed) */
        {"PATTERN", F_ENUM, 0, 3, 0, N_MTPAT},
        {"SPEED", F_ENUM, 0, 5, 2, N_MTSPD},
        {"AMOUNT", F_PCT, 0, 127, 110, 0},
        {"VOWEL", F_ENUM, 0, 9, 0, N_MTVW},
    },
    .presets = MUTANT_PRESETS,
    .npresets = NELEM(MUTANT_PRESETS),
    .note_on = mutant_note_on,
    .render = mutant_render,
    .knob = {P_E0, P_E2, P_E5, P_E6},
};
