/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* ANALOG: two band-limited oscillators (saw / square / tri / sine / PWM),
 * noise, drive and a trapezoidal low-pass. (JIANT 0.4, TRIO folded in: TRIO's sounds play here, project.c) three more
 * WAVEs in a loop of their own (analog_ext): SYNC (osc 2's saw restarted by osc 1, DTN its ratio 1 .. 8.9: the sync
 * lead's sweep), RING (osc 1's saw times osc 2's sine at that ratio: bells, metal), SAW3 (three saws, osc 2 DTN cents up,
 * osc 3 down: TRIO's fat stack). MIX: osc 1 against the other(s) as before. INT (0.4, once KTR): osc 2 INT semitones
 * from osc 1, as a classic two-oscillator synth (fifths, octaves; SAW3: its osc 2). */
/* (V10.8.73) N_ANALOG_WAVE: core.h PNE (packed, str_nth) */
enum { AW_SYNC = 5, AW_RING, AW_ACID };   /* (V10.9.48, the owner: SAW3 and PLS3 gone, "una voz de acid": ACID, below; a
                                         * project's SAW3 / PLS3 SAW, two saws as near: project.c proj_phys_gone) */
#define AN_ACID(p) ((p)[P_E0] == AW_ACID)
/* ACID's knobs: DETUNE its envelope's DECAY, NOISE its ENV MOD, MIX the square against the saw (as the 303's switch) */
static const param_desc_t AN_ACID_DESC[3] = {{"DECAY", F_PCT, 0, 127, 0, 0}, {"SQUARE", F_PCT, 0, 127, 0, 0},
                                             {"ENV MOD", F_PCT, 0, 127, 0, 0}};
static const param_desc_t *analog_desc(const track_t *t, uint32_t k)
{
    return t->p[P_E0] == AW_ACID && k - 1u < 3u ? &AN_ACID_DESC[k - 1u] : 0;
}
/* (JIANT 0.5) FILTER TYPE (P_FTYPE): LP as before (analog_render's loop); HP BP from the same state-variable filter
 * (analog_ext's loop, every WAVE); COMB the filter open, the part's sum through a feedback comb tuned to the newest
 * note and CUT (+-32 semitones about it), RES its feedback (voice.c track_comb).
 * (0.9.9-snd1) COMB- the same comb with its feedback negative: odd harmonics, hollow (its line half as long: the note
 * where COMB's is). FT_POST(ft): a TYPE the part's (voice.c tf_run), every engine's own filter open under it */
enum { FT_LP, FT_HP, FT_BP, FT_COMB, FT_COMBN, FT_N };   /* (V10.8.35, the owner: MS20 (5) and LP24 (6) gone, not far
                                                         * enough from LP for their flash: a stored 5 or 6 plays LP) */
#define FT_IS_COMB(ft) ((ft) == FT_COMB || (ft) == FT_COMBN)
#define FT_POST(ft) ((ft) >= FT_COMB)
/* the TYPE stored, in range (was & 3: a value past the last read as another TYPE) */
static inline uint32_t ft_of(const int16_t *p)
{
    return (uint32_t)p[P_FTYPE] < FT_N ? (uint32_t)p[P_FTYPE] : FT_LP;   /* (V10.8.35: past the last, MS20's and LP24's: LP) */
}
/* (V10.8.37, the owner: "the keyboard tracking on FILTER, to sequence the comb or the resonance in tune") a track's KEY
 * TRK (EDIT > FILTER, OCT+ held and CUT turned; the project's 'D' 'N'): 0 OFF, 1 50 %, 2 100 % (the cutoff a semitone a
 * semitone about C4: an octave of SVF_G's 127 steps is 3589 of the Q8 cut), 3 NOTE: 100 % and the cutoff after all its
 * modulation on the nearest semitone (A4 is cut 13905), so a MOD SEQUENCE on CUT plays the resonance's notes. The cut
 * Q8 of mode m (not 0) at the note p16 (1/16 semitone): voice.c, the part's filter (tf_run) and a voice's own
 * (voice_block: ANALOG's, LOFI's) */
static uint8_t kt_v[NTRK];
static __attribute__((noinline)) int32_t kt_cut(uint32_t m, int32_t cut, int32_t p16)
{
    cut += (((p16 - 60 * 16) * 299) >> 4) >> (m == 1u);
    if (m == 3u)
        cut = 13905 + (((cut - 13905) * 219 + 32768) >> 16) * 3589 / 12;
    return cut;
}
/* (V10.8.38) KEY TRK NOTE on the part's LP and HP: the resonance's peak sits off the cutoff by the damping (LP below, HP
 * above: f0 sqrt(1 - k^2 / 2), a quarter of a semitone at RES 120, a semitone at 105), so the cut moves by what brings
 * the peak onto the note: 3589 / 2 x -log2(1 - x), x = k^2 / 2 (three terms of its series), Q8 cut. BP rings at f0.
 * The cut of LP HP BP after it */
static __attribute__((noinline)) int32_t kt_res(int32_t cut, int32_t res, uint32_t ft)
{
    int32_t k = 8192 - res * 7600 / 127, x = (k * k) >> 13, x2;
    if (x > 2458)
        x = 2458;                                       /* (little resonance: no peak to place) */
    x2 = (x * x) >> 12;
    x = ((x + (x2 >> 1) + ((x2 * x) >> 12) / 3) * 2589) >> 12;
    cut += ft == FT_LP ? x : ft == FT_HP ? -x : 0;
    return cut + 2589 / SVF_G[clamp(cut, 0, 127 << 8) >> 8];   /* (tsvf_coef's g, Q12, cut short between the table's
                                                         * points: half a unit of it back, a fifth of a semitone at 150 Hz) */
}
/* the TYPE a voice's own filter plays (ANALOG, LOFI): LP HP BP, or open (FT_COMB in svf_mode) under a part's TYPE */
static inline uint32_t ft_voice(const int16_t *p)
{
    uint32_t f = (uint16_t)p[P_FTYPE];                  /* (a stray negative one: open, as a part's) */
    return f < FT_COMB ? f : f < FT_N ? FT_COMB : FT_LP;   /* (V10.8.35: MS20's and LP24's numbers: its own LP) */
}
/* (V10.9.56, the owner: "con resonancia alta baja muchísimo la ganancia") BP's k: sqrt(k x 8192), its peak up as sqrt(Q)
 * (the same at RES 0, ~+11 dB at the top), as the part's FILTER (voice.c) */
static int32_t bp_k(int32_t k)
{
    uint32_t q = (uint32_t)k * 8192u, r = 8192u, j;
    for (j = 0; j < 6u; j++) r = (r + q / r) >> 1;
    return (int32_t)r;
}
static inline int32_t svf_mode(const tsvf_t *c, int32_t in, int32_t *ic1, int32_t *ic2, uint32_t ft, int32_t k)
{
    int32_t v3 = in - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = clamp(2 * v2 - *ic2, -150000, 150000);
    return ft == FT_HP ? in - v2 - ((k * v1) >> 12) : ft == FT_BP ? (k * v1) >> 12 : ft == FT_COMB ? in : v2;
}

static void analog_note_on(track_t *t, voice_t *v)
{
    if (t->p[P_E0] == AW_ACID) {                      /* (V10.9.48) ACID: its envelope from the top, the ladder on (a
                                                         * state another WAVE left, its noise's seed: cleared) */
        uint32_t i;
        if ((uint32_t)(v->s[2] + (1 << 20)) > (2u << 20) || (uint32_t)(v->s[4] + (1 << 20)) > (2u << 20))
            for (i = 0; i < 6u; i++) v->s[i] = 0;
        v->s[6] = 32767;
        return;
    }
    v->ph[1] = v->ph[0] + 0x40000000u;
    v->s[0] = v->s[1] = 0;                            /* filter */
    if (!v->s[2])
        v->s[2] = 0x1234567 + (int32_t)v->age;        /* noise state */
}

/* (0.6.45) MORPH: the plain WAVEs (SAW SQR TRI SIN) on towards the next ones: the place, Q8 from WAVE (0..1536), the
 * knob and the SHAPE modulation (LFO / ENV -> SHAPE) together; -1: none (the WAVE as it is). (0.6.81) Round in a
 * loop: SIN on towards SAW (it did nothing from SIN) */
static int32_t an_mpos(const int16_t *p, int32_t mq8, const vmod_t *m)   /* (mq8: the morph Q8, track_t.mo_cur) */
{
    int32_t mo;
    if (p[P_E0] >= 4 || (!mq8 && m->shape == (64 << 8)))
        return -1;
    mo = clamp(mq8 + m->shape - (64 << 8), 0, 127 << 8);
    return clamp(p[P_E0] * 256 + mo * 768 / (127 << 8), 0, 1536);
}
/* (0.6.81) MORPH on PWM SYNC RING SAW3 (and the SHAPE modulation on the last three, which had none): how far, Q8
 * 0..127 << 8, the knob and SHAPE together */
static int32_t an_mext(int32_t mq8, const vmod_t *m)
{
    return clamp(mq8 + m->shape - (64 << 8), 0, 127 << 8);
}
static inline int32_t an_osc(uint32_t w, uint32_t ph, uint32_t inc)
{
    w &= 3u;
    return w == 1u ? osc_pulse(ph, inc, 0x80000000u) : w == 2u ? osc_tri(ph) : w == 3u ? osc_sine(ph) : osc_saw(ph, inc);
}
static inline int32_t an_morph(int32_t pos, uint32_t ph, uint32_t inc)
{
    int32_t a = an_osc((uint32_t)pos >> 8, ph, inc), f = pos & 255;
    return f ? a + (((an_osc(((uint32_t)pos >> 8) + 1u, ph, inc) - a) * f) >> 8) : a;
}

/* (0.6.45) MORPH: the plain WAVEs blended toward the next (an_mpos), osc 2 as analog_render's, the same noise, drive
 * and filter as analog_ext (a loop of its own: the others' as they were) */
static __attribute__((noinline)) void analog_morph(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m,
                                                   int32_t mpos0, int32_t mpos1)   /* (0.6.50: ramped mpos0 -> mpos1) */
{
    const int16_t *p = t->p;
    uint32_t i, inc1 = m->inc, ph0 = v->ph[0], ph1 = v->ph[1], ft = ft_voice(p);
    uint32_t inc2 = p[P_E1] || p[P_E7] ? cents_inc(m->pitch16 + p[P_E7] * 16, p[P_E1], 0) : inc1;
    int32_t m2 = p[P_E2] * 258, m1 = 32767 - m2, nz = p[P_E3] * 200, drv = p[P_E6], kd = 8192 - p[P_E5] * 7600 / 127;
    int32_t drive = 32768 + drv * 512, cut = (p[P_E4] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 2);
    int32_t ic1 = v->s[0], ic2 = v->s[1], nst = v->s[2];
    tsvf_t flt;
    tsvf_coef(&flt, cut, p[P_E5]);
    if (ft == FT_BP) kd = bp_k(kd);
    int32_t dq = ((mpos1 - mpos0) << 8) / (int32_t)(n ? n : 1u);
    for (i = 0; i < n; i++) {
        int32_t mpos = mpos0 + ((dq * (int32_t)i) >> 8);
        int32_t s = mulq15(an_morph(mpos, ph0, inc1), m1) + mulq15(an_morph(mpos, ph1, inc2), m2);
        ph0 += inc1;
        ph1 += inc2;
        if (nz)
            s += mulq15((int32_t)(noise32(&nst) >> 17) - 16384, nz);
        if (drv)
            s = softclip(((s >> 2) * (drive >> 2)) >> 11);
        out[i] += voice_amp(soft_knee(svf_mode(&flt, s >> 1, &ic1, &ic2, ft, kd), 16000) << 1, m, i) << 1;
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = nst;
}

/* PWM's width: SHAPE as before, (0.6.81) MORPH narrowing it further (toward ~4 %) */
static uint32_t an_pw(const track_t *t, const vmod_t *m)
{
    int32_t q = (m->shape - (64 << 8)) + (t->p[P_E0] == 4 ? t->mo_cur * 2 : 0);
    return 0x80000000u + (uint32_t)(clamp(q, -16384, 65000) << 15);
}

/* SYNC RING (see the top): a render of their own (the other WAVEs' loop untouched), the same noise, drive and filter */
static __attribute__((noinline)) void analog_ext(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t wave = (uint32_t)p[P_E0], i, inc1 = m->inc, ph0 = v->ph[0], ph1 = v->ph[1], r, inc2;
    uint32_t ft = ft_voice(p), pw = an_pw(t, m);
    int32_t mx = wave >= AW_SYNC ? an_mext(t->mo_cur, m) : 0;   /* (0.6.81) MORPH, SHAPE on SYNC RING */
    int32_t det = p[P_E1], m2 = p[P_E2] * 258, m1 = 32767 - m2, nz = p[P_E3] * 200, drv = p[P_E6], kd = 8192 - p[P_E5] * 7600 / 127;
    int32_t drive = 32768 + drv * 512, cut = (p[P_E4] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 2);
    int32_t ic1 = v->s[0], ic2 = v->s[1], nst = v->s[2];
    tsvf_t flt;
    tsvf_coef(&flt, cut, p[P_E5]);
    if (ft == FT_BP) kd = bp_k(kd);
    r = 16u + (uint32_t)det + (uint32_t)(mx * 64 / (127 << 8));   /* SYNC / RING: osc 2 at r / 16 of osc 1 (1 .. 8.9;
                                                         * 0.6.81: MORPH up to 4 more) */
    inc2 = (inc1 >> 4) * r;
    if (p[P_E7]) {                          /* (JIANT 0.5) SYNC / RING: INT moves osc 2 too, semitones */
        inc2 = (cents_inc(m->pitch16 + p[P_E7] * 16, 0, 0) >> 4) * r;
        r = inc1 >> 8 ? (inc2 / (inc1 >> 8)) >> 4 : r; /* (its ratio to osc 1, x16: the restart below) */
        if (r < 1u) r = 1u;
    }
    if (wave < AW_SYNC)                                 /* (JIANT 0.5: HP BP COMB) the plain WAVEs: osc 2 as analog_render */
        inc2 = det || p[P_E7] ? cents_inc(m->pitch16 + p[P_E7] * 16, det, 0) : inc1;
    for (i = 0; i < n; i++) {
        int32_t a = osc_saw(ph0, inc1), b, s;
        if (wave < AW_SYNC) {
            switch (wave) {
            case 1: a = osc_pulse(ph0, inc1, 0x80000000u); b = osc_pulse(ph1, inc2, 0x80000000u); break;
            case 2: a = osc_tri(ph0); b = osc_tri(ph1); break;
            case 3: a = osc_sine(ph0); b = osc_sine(ph1); break;
            case 4: a = osc_pulse(ph0, inc1, pw); b = osc_pulse(ph1, inc2, pw); break;
            default: b = osc_saw(ph1, inc2); break;
            }
        } else if (wave == AW_SYNC) {
            b = osc_saw(ph1, inc2);
        } else {
            b = ((a >> 1) * (osc_sine(ph1) >> 1)) >> 13;   /* RING (32 bits) */
        }
        ph1 += inc2;
        if (wave == AW_SYNC && ph0 + inc1 < ph0)        /* osc 1 starts a cycle: osc 2 with it */
            ph1 = ((ph0 + inc1) >> 4) * r;              /* (the new cycle's fraction, at osc 2's rate) */
        ph0 += inc1;
        s = mulq15(a, m1) + mulq15(b, m2);
        if (nz)
            s += mulq15((int32_t)(noise32(&nst) >> 17) - 16384, nz);
        if (drv)
            s = softclip(((s >> 2) * (drive >> 2)) >> 11);
        out[i] += voice_amp(soft_knee(svf_mode(&flt, s >> 1, &ic1, &ic2, ft, kd), 16000) << 1, m, i) << 1;
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = nst;
}

/* (V10.9.48, the owner: "una voz de acid", as the TB-303's open clones build it: Open303, the x0xb0x's notes, the KVR
 * thread) ACID: osc 1's saw (SQUARE toward the 303's square), a four-pole ladder (four one-poles, TPT) whose feedback
 * runs through a high pass (~150 Hz: the 303's thin, squelchy resonance, RES up to the edge of oscillation), its output's
 * lows cut too (~60 Hz, as the 303 loses its low end before the VCA); its own envelope on the cutoff (DECAY, ENV MOD),
 * restarted by each note (a slide, LEGATO's tied note, keeps it: PLAY > GLIDE the 303's slide); a hard note (VEL 100+)
 * its ACCENT, the sweep higher and louder; DRIVE after; INT the note's interval; CUT the ladder's (FILTER's envelope
 * and LFO too) */
static int32_t acid_g(const int16_t *p, int32_t mc, int32_t env, int32_t ac)   /* the ladder's g / (1 + g), Q15 */
{
    int32_t cut = (p[P_E4] << 8) + mc + ((env >> 7) * p[P_E3] * 80 >> 7) + ((ac >> 7) * p[P_E3] * 50 >> 7), g;
    cut = clamp(cut, 0, 126 << 8);
    g = SVF_G[cut >> 8] + (((SVF_G[(cut >> 8) + 1] - SVF_G[cut >> 8]) * (cut & 255)) >> 8);
    return (g << 15) / (4096 + g);
}
static __attribute__((noinline)) void analog_acid(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t i, ph = v->ph[0], inc = p[P_E7] ? cents_inc(m->pitch16 + p[P_E7] * 16, 0, 0) : m->inc;
    int32_t s1 = v->s[0], s2 = v->s[1], s3 = v->s[2], s4 = v->s[3], hf = v->s[4], ho = v->s[5], env = v->s[6];
    int32_t acc = v->vel >= 100, sq = p[P_E2] * 258, G, R, c[5], k = p[P_E5] * 15200 / 127, drive = 32768 + p[P_E6] * 512;
    int32_t ac = clamp(v->s[7], 0, 32767), mc = m->cutoff + ((v->pitch16 - 60 * 16) << 2) - (v->vel > 110 ? (m->envq15 * 24) >> 7 : 0);
    /* (V10.9.51, the owner: "debe ser el filtro") the cutoff: ANALOG's quarter of the key as the other WAVEs (KEY TRK
     * takes it out for all), not the voice's accent on the filter (the amplitude's envelope holding it open: ~24 index
     * up for the whole note, the ladder wide open; ACID's accent its own, below) */
    /* (V10.9.51, the owner: "no se siente como una tb303, el sonido y la modulación") the 303's: the envelope on the
     * cutoff as its MEG (exponential, so a sweep in octaves, up to ~4.5 with ENV MOD), an accent's decay the short one
     * (~200 ms, DECAY's for the rest) and its sweep circuit (s[7]: a capacitor the accents charge from the envelope,
     * ~60 ms, leaking ~0.4 s, its charge on the cutoff: accents one after another climb higher, the squelch), the
     * cutoff glided through the block (no steps) */
    env -= (int32_t)((uint32_t)env * n / (uint32_t)(acc ? 8800 : 1300 + p[P_E1] * p[P_E1] * 7));   /* (32 bits: env <= 32767, n a block) */   /* (DECAY 0: ~30 ms .. 127: ~2.6 s; an accent ~200 ms) */
    ac = clamp(ac + (acc ? (env - ac) * (int32_t)n / 2650 : -(ac * (int32_t)n / 17600)), 0, 32767);
    G = acid_g(p, mc, env, ac);                         /* (the block's end: a block ~1.5 ms) */
    {   /* (V10.9.51) the feedback solved in the sample (zero delay, as the analog loop: no whistle near Nyquist at a high
         * cutoff, the V10.9.48 one-sample loop's): the ladder's output from its input and states, its terms Q12 */
        int32_t g1 = 32768 - G, G2 = G * G >> 15, G3 = G2 * G >> 15;
        c[0] = (G3 * g1 >> 15) >> 3; c[1] = (G2 * g1 >> 15) >> 3; c[2] = (G * g1 >> 15) >> 3; c[3] = g1 >> 3;
        c[4] = (G3 * G >> 15) >> 3;
        R = (int32_t)((1u << 24) / (uint32_t)(4096 + (k * c[4] >> 12)));   /* (1 / (1 + k G^4), Q12) */
    }
    for (i = 0; i < n; i++) {
        int32_t x = osc_saw(ph, inc), y, u;
        if (sq) x += mulq15(osc_pulse(ph, inc, 0x80000000u) - x, sq);
        ph += inc;
        hf += ((s4 - hf) * 700) >> 15;                  /* (the feedback's high pass, ~150 Hz) */
        u = (x >> 1) + (hf * k >> 12);
        y = ((c[4] * u + c[0] * s1 + c[1] * s2 + c[2] * s3 + c[3] * s4) >> 12) * R >> 12;
        x = softclip(u - (y * k >> 12));                /* (RES 127: x3.7, the edge of oscillation) */
#define AC_POLE(s, in) do { int32_t vv = mulq15((in) - (s), G); y = vv + (s); (s) = y + vv; } while (0)
        AC_POLE(s1, x); AC_POLE(s2, y); AC_POLE(s3, y); AC_POLE(s4, y);
#undef AC_POLE
        ho += ((y - ho) * 280) >> 15;                   /* (the output's lows cut, ~60 Hz) */
        y = (y - ho) * (3 + (k >> 12) + acc) >> 1;      /* (the ladder's loss at RES made up; an accent louder) */
        if (p[P_E6]) y = softclip(((y >> 2) * (drive >> 2)) >> 11);
        out[i] += voice_amp(soft_knee(y, 30000), m, i) << 1;
    }
    v->ph[0] = ph;
    v->s[0] = s1; v->s[1] = s2; v->s[2] = s3; v->s[3] = s4; v->s[4] = hf; v->s[5] = ho; v->s[6] = env; v->s[7] = ac;
}

static __attribute__((noinline)) void analog_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t wave = (uint32_t)p[P_E0], i;
    int32_t det = p[P_E1], mix = p[P_E2], noise = p[P_E3];
    int32_t cut = (p[P_E4] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 2);
    tsvf_t flt;
    int32_t drive = 32768 + p[P_E6] * 512;                       /* 1x .. 3x */
    uint32_t inc1 = m->inc;
    uint32_t inc2 = det || p[P_E7] ? cents_inc(m->pitch16 + p[P_E7] * 16, det, 0) : inc1;   /* (JIANT 0.4) osc 2: INT
                                                         * semitones away, DTN cents */
    uint32_t pw = an_pw(t, m);
    int32_t m2 = mix * 258, m1 = 32767 - m2;                    /* osc mix Q15 */
    int32_t nz = noise * 200, drv = p[P_E6];
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1];                  /* state in locals: out[] may alias v->s[] */
    int32_t ic1 = v->s[0], ic2 = v->s[1], nst = v->s[2];
    tsvf_coef(&flt, cut, p[P_E5]);
    for (i = 0; i < n; i++) {
        int32_t a, b, s;
        switch (wave) {
        case 1:
            a = osc_pulse(ph0, inc1, 0x80000000u);
            b = osc_pulse(ph1, inc2, 0x80000000u);
            break;
        case 2:
            a = osc_tri(ph0);
            b = osc_tri(ph1);
            break;
        case 3:
            a = osc_sine(ph0);
            b = osc_sine(ph1);
            break;
        case 4:
            a = osc_pulse(ph0, inc1, pw);
            b = osc_pulse(ph1, inc2, pw);
            break;
        default:
            a = osc_saw(ph0, inc1);
            b = osc_saw(ph1, inc2);
            break;
        }
        ph0 += inc1;
        ph1 += inc2;
        s = mulq15(a, m1) + mulq15(b, m2);
        if (nz)
            s += mulq15((int32_t)(noise32(&nst) >> 17) - 16384, nz);
        if (drv)
            s = softclip(((s >> 2) * (drive >> 2)) >> 11);   /* pre-shifts: drive is up to 3x, no overflow */
        {   /* filter, linear up to half scale, then a soft knee (only resonance peaks saturate); soft_knee()
             * written out: the host compiler makes this loop 1 % slower with the call */
            int32_t y = tsvf_lp(&flt, s >> 1, &ic1, &ic2), a = y < 0 ? -y : y;
            if (a > 16000) {
                a = 16000 + (softclip((a - 16000) * 2) >> 1);
                y = y < 0 ? -a : a;
            }
            s = y << 1;
        }
        out[i] += voice_amp(s, m, i) << 1;
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = nst;
}

/* the engine's render: SYNC RING SAW3 (0.4) and the FILTER TYPEs HP BP COMB (0.5) in analog_ext, the rest (LP) here
 * (a dispatch of its own: analog_render's loop as before) */
static void analog_dispatch(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    int32_t m1 = an_mpos(t->p, t->mo_cur, m), m0 = an_mpos(t->p, t->mo_prev, m);
    if (m1 >= 0 || m0 >= 0) {                         /* (0.6.45) MORPH; (0.6.50) ramped from the last block's */
        int32_t base = (int32_t)t->p[P_E0] * 256;      /* (as it leaves or comes: the plain WAVE) */
        analog_morph(t, v, out, n, m, m0 < 0 ? base : m0, m1 < 0 ? base : m1);
    }
    else if ((uint32_t)t->p[P_E0] >= AW_ACID)
        analog_acid(t, v, out, n, m);
    else if ((uint32_t)t->p[P_E0] >= AW_SYNC || t->p[P_FTYPE])
        analog_ext(t, v, out, n, m);
    else
        analog_render(t, v, out, n, m);
}

static const preset_t ANALOG_PRESETS[] = {
    /* (V10.6i, reworked in place: the stored numbers kept, PROGRAM CHANGE and GEN's picks too, gen_tables.c RECIPE) the
     * sounds to play first, then the experiments moved by the MOD matrix, then two bare INITs (browsed in ANALOG_ORDER).
     * VIB: MODW 1 = ~0.4 st of vibrato at the full wheel (AMT 64 = LD PIT's whole range) */
    {"SAW LEAD", {0, 12, 64, 0, 90, 30, 10, 12}, {3, 70, 100, 50}, 20, 1 | TAG(LEAD), FX(0, 10, 45, 30), PAT(4),
     MODS(P_LRATE, 86, P_LFADE, 60, MMOD(1, PS_MODW, PD_VIB, 2), MMOD(2, PS_VEL, PD_CUT, 12))},   /* (no LFO WAVE / FILTER:
                                                         * ui_test reads preset 0 as the LFO's defaults) */
    {"SOFT PAD", {0, 20, 64, 4, 60, 10, 0, 0}, {85, 90, 110, 105}, 10, TAG(PAD), FX(0, 60, 25, 70), PAT(5), BREATHE(14, 0, 0),
     MODS(MMOD(1, PS_RAND, PD_PAN, 28), MENV2(100, 110, 40, 100), MMOD(2, PS_ENV2, PD_E(1), 16),
          MMOD(3, PS_KEY, PD_CUT, 20))},                  /* each chord somewhere else, its saws spreading as it swells */
    {"SQR BASS", {1, 0, 0, 0, 50, 70, 40, 0}, {0, 60, 40, 22}, 30, 1 | TAG(BASS), FX(5, 0, 0, 5), PAT(2), .mod = R_VELKEY},
    {"PWM STR", {4, 8, 40, 0, 75, 20, 0, 0}, {60, 80, 110, 85}, 8, TAG(PAD), FX(0, 50, 20, 60), PAT(5),
     MODS(MLFO(LW_TRI, 44, 0, 0), P_LD_SHP, 22, MMOD(1, PS_MODW, PD_CUT, 28))},   /* the width swept slowly */
    {"ACID", {7, 40, 0, 96, 34, 104, 30, 0}, {0, 80, 100, 12}, 0, 1 | TAG(BASS), FX(20, 0, 30, 8), PAT(1),   /* (V10.9.48: the
                                                         * ACID voice, its own sweep; was SAW through the FILTER's) */
     MODS(MMOD(1, PS_VEL, PD_CUT, 18), MMOD(2, PS_MODW, PD_E(5), 12), P_GLIDE, 14)},
    {"SINE KEY", {3, 6, 50, 0, 127, 0, 0, 0}, {2, 80, 30, 70}, 0, TAG(KEYS), FX(0, 30, 25, 40), PAT(6),
     MODS(P_LRATE, 84, MMOD(1, PS_MODW, PD_VIB, 1))},    /* (tests/hostsim.c: a plain held sine) */
    {"RAVE", {4, 30, 64, 0, 85, 20, 30, 7}, {4, 80, 110, 60}, 10, 1 | TAG(LEAD), FX(30, 40, 35, 25), PAT(13),
     MODS(MLFO(LW_TRI, -8, 0, 0), P_LD_SHP, 30, MMOD(1, PS_RAND, PD_PAN, 30), MMOD(2, PS_MODW, PD_E(1), 30),
          MMOD(3, PS_AT, PD_E(6), 30))},                  /* the width on the 1/8s, each note elsewhere */
    {"SUB BASS", {3, 0, 0, 0, 40, 0, 20, 0}, {0, 60, 100, 18}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(8),
     MODS(MMOD(1, PS_VEL, PD_E(6), 16), MENV2(0, 14, 0, 10), MMOD(2, PS_ENV2, PD_PITCH, 3))},   /* a thump on each note */
    {"PLUCK", {0, 8, 50, 0, 30, 40, 0, 0}, {0, 84, 0, 60}, 55, TAG(PLUCK), FX(0, 20, 50, 30), PAT(3), .mod = R_VELKEY},
    {"INIT SAW", {0, 0, 0, 0, 127, 0, 0, 0}, {0, 64, 60, 20}, 0, TAG(LEAD), FX(0, 0, 0, 0)},
    {"INIT PWM", {4, 0, 0, 0, 127, 0, 0, 0}, {0, 64, 71, 20}, 0, TAG(KEYS), FX(0, 0, 0, 0)},
    {"STRINGS", {0, 25, 64, 0, 70, 10, 0, 0}, {75, 90, 115, 95}, 5, TAG(PAD), FX(0, 60, 20, 70), PAT(5), BREATHE(10, 1, 0),
     MODS(MMOD(1, PS_MODW, PD_CUT, 24), P_DRIFT, 100)},
    /* (JIANT 0.4: TRIO's, folded in) SYNC (ratio 1 + 11/16), RING (1 + 18/16), SAW3 (9 ct a side) */
    {"SYNC LEAD", {5, 11, 90, 0, 82, 30, 10, 0}, {2, 70, 100, 40}, 18, 1 | TAG(LEAD), FX(0, 10, 40, 25), PAT(4),
     MODS(MENV2(0, 60, 10, 30), MMOD(1, PS_ENV2, PD_E(1), 24), MMOD(2, PS_MODW, PD_E(1), 30), P_LRATE, 88,
          MMOD(3, PS_AT, PD_VIB, 2), P_GLIDE, 16, P_LFADE, 60, P_LD_PIT, 1)},     /* each note's sync swept down (ENV 2), MODW higher */
    {"RING BELL", {6, 18, 100, 0, 110, 20, 0, 0}, {0, 92, 0, 85}, 0, TAG(BELL), FX(0, 20, 35, 55), PAT(7),
     MODS(MMOD(1, PS_RAND, PD_E(1), 4), MMOD(2, PS_RAND, PD_PAN, 36), MMOD(3, PS_RAND, PD_REV, 20))},   /* each strike
                                                         * its own metal, place and room */
    {"FAT BASS", {0, 9, 64, 0, 62, 45, 20, -12},   /* (V10.9.48: SAW3 gone, two saws) */ {0, 62, 60, 25}, 40, 1 | TAG(BASS), FX(10, 0, 0, 5), PAT(2),
     MODS(MMOD(1, PS_VEL, PD_CUT, 14), MMOD(2, PS_AT, PD_E(6), 30), MMOD(3, PS_MODW, PD_SHP, 30))},   /* MODW: wider */
    /* (0.7.0) a palette for the song generator and the player: pads, a reese, a hoover, a dub stab, a cello, an
     * arp pluck, a lead, keys, an organ */
    {"JUNO PAD", {4, 14, 64, 2, 58, 12, 0, 0}, {45, 90, 115, 90}, 8, TAG(PAD), FX(0, 70, 25, 60), PAT(5), BREATHE(16, 1, 0),
     MODS(P_LD_SHP, 12, MMOD(1, PS_VEL, PD_CUT, 12), MMOD(2, PS_MODW, PD_CUT, 24))},   /* the width drifting too */
    {"REESE", {0, 22, 64, 0, 44, 20, 25, 0}, {2, 80, 110, 30}, 0, 1 | TAG(BASS), FX(10, 20, 0, 6), PAT(2),
     MODS(MLFO(LW_DRIFT, 30, 0, 6), MMOD(1, PS_LFO, PD_E(1), 12), MMOD(2, PS_MODW, PD_CUT, 30),
          MMOD(3, PS_AT, PD_E(6), 24))},                  /* the beating wanders */
    {"HOOVER", {0, 40, 64, 0, 92, 15, 35, 12}, {10, 80, 110, 55}, 12, 1 | TAG(LEAD), FX(25, 50, 35, 28), PAT(13),
     MODS(MENV2(0, 30, 0, 20), MMOD(1, PS_ENV2, PD_PITCH, -10), MMOD(2, PS_MODW, PD_SHP, 40),
          MMOD(3, PS_RAND, PD_PAN, 24), P_GLIDE, 20)},  /* each note swoops up ~2 st (ENV 2) */
    {"DUB STAB", {1, 6, 64, 0, 52, 55, 45, 7}, {0, 50, 20, 45}, 50, TAG(KEYS), FX(0, 15, 60, 55), PAT(6),
     MODS(MLFO(LW_SH, -10, 0, 14), MMOD(1, PS_RAND, PD_DLY, 30), MMOD(2, PS_RAND, PD_PAN, 24))},   /* S&H on the
                                                         * cutoff, a throw into the delay now and then */
    {"CELLO", {0, 4, 40, 2, 48, 18, 15, -12}, {30, 85, 110, 70}, 10, TAG(PAD), FX(5, 30, 20, 55), PAT(5),
     MODS(MLFO(LW_SIN, 82, 1, 0), P_LFADE, 80, MMOD(1, PS_AT, PD_CUT, 24))},   /* the vibrato comes late */
    {"ARP PLUCK", {1, 10, 50, 0, 50, 50, 0, 12}, {0, 62, 0, 40}, 60, TAG(PLUCK), FX(0, 25, 55, 35), PAT(3), .mod = R_VELKEY},
    {"MOOG LEAD", {2, 6, 40, 0, 72, 40, 40, -12}, {6, 75, 100, 45}, 25, 1 | TAG(LEAD), FX(10, 0, 35, 25), PAT(4),
     MODS(P_LRATE, 84, P_LFADE, 50, MMOD(1, PS_MODW, PD_VIB, 2), MMOD(2, PS_AT, PD_CUT, 24), P_GLIDE, 24, P_LD_PIT, 1)},
    {"DARK PAD", {0, 18, 64, 6, 38, 30, 10, -12}, {70, 95, 120, 105}, 12, TAG(PAD), FX(0, 55, 30, 75), PAT(5), BREATHE(22, 1, 1),
     MODS(MMOD(1, PS_RAND, PD_PAN, 30), MMOD(2, PS_KEY, PD_CUT, 24), MMOD(3, PS_MODW, PD_E(3), 30),
          MENV2(110, 120, 60, 110), MMOD(4, PS_ENV2, PD_REV, 30))},   /* (the LFO BREATHE's) the room grows as it swells */
    {"GLASS KEYS", {3, 8, 60, 0, 120, 0, 0, 19}, {0, 82, 20, 65}, 0, TAG(KEYS), FX(0, 35, 35, 50), PAT(6),
     MODS(MMOD(1, PS_VEL, PD_E(2), 24), P_LRATE, 40, MMOD(2, PS_LFO, PD_PAN, 14))},   /* harder: more of the 12th */
    {"ORGAN SQR", {1, 4, 64, 0, 100, 0, 5, 12}, {0, 64, 127, 30}, 0, TAG(KEYS), FX(0, 35, 10, 35), PAT(6),
     MODS(P_LRATE, 92, MMOD(1, PS_MODW, PD_VIB, 1), P_LD_AMP, 10)},
    /* (V10.6p) the TR-808's cowbell, pitched (phonk's melody): two squares at x 1.48 (its 540 / 800 Hz: INT 6 + 79 ct),
     * band-passed (FILTER BP), a short decay, driven */
    {"808 COWBELL", {1, 79, 64, 0, 74, 50, 90, 6}, {0, 40, 0, 30}, 20, TAG(BELL), FX(10, 0, 20, 25), PAT(7),
     MODS(P_FTYPE, 2, MMOD(1, PS_VEL, PD_CUT, 12))},       /* (TYPE 2: BP) */
    /* (V10.9.48) the ACID voice's square, slid and driven */
    {"303 SQUARE", {7, 28, 127, 110, 26, 112, 60, 0}, {0, 80, 100, 10}, 0, 1 | TAG(BASS), FX(30, 0, 35, 10), PAT(1),
     MODS(MMOD(1, PS_VEL, PD_CUT, 10), P_GLIDE, 14)},
};
/* (V10.6i) the browsing order (ui.c preset_order): to play, then the experiments, then the INITs. 4 5 6 in a row:
 * ui_test steps from ACID (TRK_OLD) to SINE KEY to RAVE */
static const uint8_t ANALOG_ORDER[] = {14, 2, 7, 0, 21, 15, 11, 3, 19, 8, 20, 23, 24, 25, 26, 4, 5,  /* to play */
                                       6, 17, 12, 16, 18, 13, 1, 22,                            /* experiments */
                                       9, 10};                                                  /* INIT */
_Static_assert(sizeof ANALOG_ORDER == NELEM(ANALOG_PRESETS), "ANALOG's browsing order: every preset once");

static const engine_t ENG_ANALOG = {
    .name = "ANALOG",
    .page_title = {"OSC", "FLT"},
    .edit = {
        {"WAVE", F_ENUM, 0, 7, 0, N_ANALOG_WAVE},
        {"DETUNE", F_INT_CT, 0, 127, 10, 0},
        {"MIX", F_PCT, 0, 127, 64, 0},
        {"NOISE", F_PCT, 0, 127, 0, 0},
        {"CUT", F_CUTOFF, 0, 127, 90, 0},
        {"RES", F_PCT, 0, 127, 30, 0},
        {"DRIVE", F_PCT, 0, 127, 0, 0},
        {"INT", F_SEMI, -24, 24, 0, 0},             /* (JIANT 0.4: osc 2's interval, was KTR: the filter's key
                                                         * tracking, fixed at its old default, half) */
    },
    .desc = analog_desc,
    .presets = ANALOG_PRESETS,
    .npresets = NELEM(ANALOG_PRESETS),
    .note_on = analog_note_on,
    .render = analog_dispatch,
    .knob = {P_E4, P_E5, P_ATK, P_REL},
    .keep = 0x03,                /* the filter */
    .half = 1,                   /* (codex/voices) */
};
