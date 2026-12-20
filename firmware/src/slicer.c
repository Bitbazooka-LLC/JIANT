/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* SLICER (JIANT 0.6.3: one, on a bus): a tempo-synced 16-step gate / stutter on the tracks routed to it (SL BUS: T1..T6
 * ON / OFF) and, with FX ON, on the delay, reverb and chorus returns too: everything ON, the whole mix's stutter after the
 * effects, a sampler's cut. The routed tracks reach it after their DIST, filter, LEVEL and PAN (fx.c mix_part: into
 * sl_l / sl_r, not the dry mix); their sends stay as they were (the effects get them unchopped: with FX OFF the tails
 * ring free over the cut). The bus goes into the mix before the master's clip and leveler. Globals (core.h G_SLMODE..):
 *   SLCR  OFF / GATE / STUT      PAT   one of SL_NPAT patterns of 16 steps ('x' live / open, '.' gated / repeated)
 *   RATE  the step: 1/8, 1/16, 1/32, 8T, 16T, 32T    DEPTH  GATE: how far a '.' step closes; STUT: the repeat's level
 *   SL PITCH: the repeats' pitch, a 16-step sequence (LEN steps of the pattern's, semitones, QNT SCL: snapped to the
 *   song's scale), played as a tape: faster up, slower down; the loop keeps the step's rhythm.
 * GATE: the gain moves at most 1 / SL_RAMP per sample (2.9 ms from open to closed): a closing ramp ends on the step
 *   boundary, an opening one starts on it.
 * STUT: an 'x' step plays live and is recorded (stereo, 22.05 kHz, 16 bit, SL_FR frames: 371 ms); a '.' step plays that
 *   recording from its start, looped at the step length (halved until it fits the recording; up a pitch, as much as it
 *   holds), cross-faded with the live sound by DEPTH. Every pass of the loop is windowed (SL_RAMP at both ends and at
 *   the step end), the cross-fade moves as the gate does.
 * The step clock: always running (also with the SLICER OFF, so switching it on lands in time), on the transport's grid
 * while it plays, the global SWING; sample exact. With the SLICER OFF and no ramp left nothing goes through it.
 * perform.c borrows sl_buf as its REPEAT loop (sl_lent): STUT plays live meanwhile. */
#define SL_NPAT 16
#define SL_FR 8192u                     /* the recording: stereo frames, 22.05 kHz, 371 ms, 32 KB (a power of 2) */
#define SL_RAMP_LOG2 7
#define SL_RAMP (1 << SL_RAMP_LOG2)     /* 128 samples, 2.9 ms */
#define SL_SLOPE (32768 / SL_RAMP)
enum { SL_OFF, SL_GATE, SL_STUT, SL_SEQ };   /* G_SLMODE (params.c N_SLCR4; SEQ: JIANT EAR beta46, below) */

/* bit k = step k: 1 = 'x' (open / live), 0 = '.' (closed / repeat) */
static const uint16_t SL_PAT[SL_NPAT] = {
    0x5555,   /*  1 x.x.x.x.x.x.x.x. */
    0xB6DB,   /*  2 xx.xx.xx.xx.xx.x */
    0x5249,   /*  3 x..x..x..x..x.x. */
    0xB777,   /*  4 xxx.xxx.xxx.xx.x */
    0x6D6D,   /*  5 x.xx.xx.x.xx.xx. */
    0x0F0F,   /*  6 xxxx....xxxx.... */
    0x1111,   /*  7 x...x...x...x... */
    0x54A5,   /*  8 x.x..x.x..x.x.x. */
    0x5333,   /*  9 xx..xx..xx..x.x. */
    0xA929,   /* 10 x..x.x..x..x.x.x */
    0xAAFF,   /* 11 xxxxxxxx.x.x.x.x */
    0xD501,   /* 12 x.......x.x.x.xx */
    0xAAAA,   /* 13 .x.x.x.x.x.x.x.x */
    0xAB6B,   /* 14 xx.x.xx.xx.x.x.x */
    0xBB5D,   /* 15 x.xxx.x.xx.xxx.x */
    0x7597,   /* 16 xxx.x..xx.x.xxx. */
};
static const uint8_t SL_DEN[6] = {2, 4, 8, 3, 6, 12};   /* G_SLRATE (N_SLDIV): a step = 1 / DEN beats */
static const uint32_t SL_RATIO[49] = {                  /* 2^(s / 12), Q16, s = -24 .. 24 */
    16384, 17358, 18390, 19484, 20643, 21870, 23170, 24548, 26008, 27554, 29193, 30929, 32768, 34716, 36781, 38968,
    41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858, 65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193,
    104032, 110218, 116772, 123715, 131072, 138866, 147123, 155872, 165140, 174960, 185364, 196386, 208064, 220436,
    233544, 247431, 262144};

static int16_t sl_buf[SL_FR][2] __attribute__((section(".pool")));
typedef struct {
    uint32_t pos, len;           /* samples into the step, its length */
    uint32_t base;               /* the step without swing */
    uint32_t rp, loop;           /* repeat: output samples into the loop, its length (44.1 kHz), 0 = none */
    uint32_t rq, inc;            /* .. the read position (frames, Q16) and its step a sample (the pitch) */
    uint32_t rec;                /* recorded frames */
    int32_t gc;                  /* gate closure, Q15: 0 = open */
    int32_t w;                   /* STUT cross-fade, Q15: 0 = live */
    int32_t hl, hr;              /* recording: the first sample of a pair */
    uint8_t idx;                 /* step 0..15 */
    uint8_t bit;                 /* this step's pattern bit (latched at its start) */
    uint8_t rec_on;              /* recording this step */
} sl_t;
static sl_t sl;
static uint8_t sl_lent;          /* perform.c has borrowed sl_buf: STUT plays live, records nothing */
/* (JIANT EAR beta121, the owner: "sacaría el slicer y lo pondría como algo mucho más minimal en los punch in") the
 * SLICER's page, its buses, its PITCH and its SEQ gone: two punch-in keys play it, fixed, on the whole mix (every track
 * and the returns): GATE (RPT 1/32's key) a 1/16 gate x.x., STUTTER (STRETCH's key) a 1/16 caught and repeated x...
 * (perform.c sets sl_pk: 1 GATE, 2 STUTTER) */
static volatile uint8_t sl_pk;
#define SL_MODE ((uint32_t)(sl_pk == 1u ? SL_GATE : sl_pk == 2u ? SL_STUT : SL_OFF))
static int32_t sl_l[CTL], sl_r[CTL];   /* the bus, a block (fx.c mix_block) */

/* (JIANT EAR beta46, the owner: "una especie de grossbeat, un secuenciador de stutters, cada paso puede definir una
 * frecuencia de repeticion, y cada paso puede apilar hasta 4 modificadores"; docs/JIANT-EAR.es.md 0.55) SEQ: the bus
 * (the tracks routed in, and with FX ON the returns: the mix as it sounds) recorded without a stop into a ring (sl_buf
 * as mu-law bytes, both sides: SQ_FR frames at 22.05 kHz, 743 ms) and played back from it, moved in time, step by step.
 * Each step of SQ_N (LEN of them, PAT's knob; RATE the step): RPT, the times it repeats its own start (OFF: once, its
 * modifiers on the step as it comes), and four modifiers stacked:
 *   HALF half speed   STOP a tape stop over each repeat   REV backwards from the step's start   SCR a scratch, there and
 *   back   SPD each repeat faster   CHOP the live mix cut at RPT's rate (nothing repeated)   GATE each repeat cut in half
 *   DEC each repeat quieter   LPF a low-pass closing over the step   PAN the repeats left and right in turn   CRU fewer
 *   levels (a crush)
 * DEPTH the effect's MIX; SL PITCH the repeats' pitch from the second one on (up: the repeat read faster, wrapped in its
 * length). Every edge on the grid: a cut opens on its tick and is shut by its end (1 ms), a repeat is windowed at its
 * ends (2 ms), going back to the live mix ends on the step's boundary; a step after one with an effect fades in. The
 * clock is the SLICER's: sample exact on the transport's grid, the global SWING */
_Static_assert(SL_SEQ == SLM_SEQ, "params.c's SEQ");
#define SQ_FR 16384u                    /* the ring: frames of two mu-law bytes, 743 ms at 22.05 kHz (sl_buf's 32 KB) */
_Static_assert(SQ_FR * 2u == sizeof sl_buf, "SEQ's ring: sl_buf whole");
enum { SQM_NONE, SQM_HALF, SQM_STOP, SQM_REV, SQM_SCR, SQM_SPD, SQM_CHOP, SQM_GATE, SQM_DEC, SQM_LPF, SQM_PAN, SQM_CRU,
       SQM_N };
#define SQ_RPT_N 8u
static const uint8_t SQ_RPT[SQ_RPT_N] = {1, 2, 3, 4, 6, 8, 12, 16};   /* RPT: OFF, then the repeats a step */
/* the factory's patterns (SL STEP 2 > LOAD, OCT+): the prototype's (docs 0.55), RPT and up to four modifiers a step */
#define SQ_PRE_N 8u
static const uint8_t SQ_PRE[SQ_PRE_N][SQ_N][5] = {
    /* ROLL */ {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {1}, {3}, {5}, {5, SQM_LPF}},
    /* HALF */ {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0, SQM_HALF}, {0, SQM_HALF}, {0, SQM_HALF}, {0, SQM_HALF},
                {0, SQM_HALF}, {0, SQM_HALF}, {0, SQM_HALF}, {0, SQM_HALF}},
    /* STOP */ {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0, SQM_STOP}, {0, SQM_STOP}, {1, SQM_STOP},
                {3, SQM_STOP, SQM_DEC}},
    /* REV */  {{0}, {0}, {0}, {0}, {0, SQM_REV}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0, SQM_REV}, {0}, {0, SQM_REV}, {0}},
    /* SCRATCH */ {{0}, {0}, {0}, {0}, {0}, {0}, {0, SQM_SCR}, {0, SQM_SCR}, {0}, {0}, {0}, {0}, {1, SQM_SCR},
                   {1, SQM_SCR}, {0, SQM_SCR}, {0, SQM_SCR}},
    /* GATE */ {{1, SQM_CHOP}, {1, SQM_CHOP}, {1, SQM_CHOP}, {1, SQM_CHOP}, {1, SQM_CHOP, SQM_PAN}, {1, SQM_CHOP, SQM_PAN},
                {1, SQM_CHOP}, {1, SQM_CHOP}, {1, SQM_CHOP}, {1, SQM_CHOP}, {1, SQM_CHOP}, {1, SQM_CHOP},
                {3, SQM_CHOP, SQM_PAN}, {3, SQM_CHOP, SQM_PAN}, {3, SQM_CHOP, SQM_PAN}, {3, SQM_CHOP, SQM_PAN}},
    /* GATE RPT */ {{1, SQM_GATE}, {1, SQM_GATE}, {1, SQM_GATE}, {1, SQM_GATE}, {1, SQM_GATE, SQM_PAN},
                    {1, SQM_GATE, SQM_PAN}, {1, SQM_GATE}, {1, SQM_GATE}, {1, SQM_GATE}, {1, SQM_GATE}, {1, SQM_GATE},
                    {1, SQM_GATE}, {3, SQM_GATE, SQM_PAN}, {3, SQM_GATE, SQM_PAN}, {3, SQM_GATE, SQM_PAN},
                    {3, SQM_GATE, SQM_PAN}},
    /* STACK */ {{0}, {0}, {0}, {0}, {0, SQM_HALF, SQM_PAN}, {0}, {1, SQM_DEC}, {0}, {0, SQM_REV, SQM_LPF}, {0},
                 {1, SQM_SPD}, {0}, {3, SQM_SPD, SQM_PAN, SQM_DEC}, {3, SQM_CRU}, {5, SQM_LPF, SQM_PAN},
                 {5, SQM_STOP, SQM_LPF}},
};
static void sq_load(uint32_t k)         /* factory pattern k into the steps (LEN 16) */
{
    uint32_t i, j;
    for (i = 0; i < SQ_N; i++)
        for (j = 0; j < 5u; j++)
            sq_v[i][j] = SQ_PRE[k % SQ_PRE_N][i][j];
    sq_len = 16;
}
static void sq_put(const uint8_t *b)    /* (project.c) a project's SEQ: LEN, the steps; LEN 0 (none saved): ROLL */
{
    uint32_t k;
    if (!b[0] || b[0] > SQ_N) {
        sq_load(0);
        return;
    }
    sq_len = b[0];
    for (k = 0; k < SQ_N * 5u; k++)
        sq_v[k / 5u][k % 5u] = (int16_t)(b[1u + k] < (k % 5u ? SQM_N : SQ_RPT_N) ? b[1u + k] : 0u);
}
static uint32_t sq_bits(uint32_t i)     /* step i's modifiers, a bit each */
{
    uint32_t j, b = 0;
    for (j = 1; j < 5u; j++)
        if (sq_v[i % SQ_N][j] > 0 && sq_v[i % SQ_N][j] < (int16_t)SQM_N)
            b |= 1u << (uint32_t)sq_v[i % SQ_N][j];
    return b;
}
static int sq_fx(uint32_t i) { return sq_v[i % SQ_N][0] > 0 || sq_bits(i); }   /* step i does something */
static struct {
    uint32_t n;                         /* samples through the bus (the ring's frame: n >> 1) */
    uint32_t step;                      /* steps counted (the pattern's: step % LEN) */
    uint32_t L, c, kk;                  /* a repeat's length (samples), the repeat, the sample in it */
    uint32_t kd, v, dv;                 /* where the repeat reads (Q16 samples into it), its speed now, STOP's slowing */
    uint32_t inc;                       /* SL PITCH: the repeats' speed, Q16 */
    uint16_t m;                         /* this step's modifiers (1 << SQM_*) */
    uint8_t fx, prev, next, i;          /* this step does something; the one before, the next; its number */
    int32_t w;                          /* the effect's weight now, Q15 (DEPTH its most) */
    int32_t dg;                         /* DEC: this repeat's gain, Q15 */
    int32_t lp[2], hl, hr;              /* LPF's; the ring's pair */
} sq;
static uint8_t *const sq_ring = (uint8_t *)&sl_buf[0][0];
static const uint16_t SQ_LPF[17] = {23678, 21453, 19200, 16996, 14898, 12949, 11172, 9579, 8169, 6934, 5864, 4943,
                                    4155, 3485, 2917, 2438, 2035};   /* LPF over the step: 9 kHz .. 450 Hz, one pole, Q15 */
static void slicer_reset(void) { memset(&sl, 0, sizeof sl); }
static void slicer_start(void)   /* seq_start: the next block starts step 0 */
{
    sl.idx = 15;
    sl.pos = sl.len = 0;
}
static void slicer_drop(void)    /* the recording dropped (perform.c takes the buffer, gives it back) */
{
    sl.rec = sl.loop = sl.rec_on = 0;
}

static uint32_t sl_pattern(void) { return sl_pk == 2u ? 0x1111u : 0x5555u; }   /* (beta121) STUTTER x... GATE x.x. */
/* running or still fading: the routed tracks go through it */
static int slicer_on(void) { return sys_load != LOAD_ECO && (SL_MODE != SL_OFF || sl.gc || sl.w); }   /* (0.6.30: LOAD ECO
                                                                                                            * none) */
static int slicer_routes(uint32_t k) { return k < NTRK && slicer_on(); }   /* (beta121: every track, the returns too) */
static int slicer_fx(void) { return slicer_on(); }

static uint32_t scale_mask(const track_t *t);           /* seq.c */
/* the pitch step of pattern step i: semitones (QNT SCL: the nearest of the song's scale, the first melodic track's) */
static int32_t sl_pitch(uint32_t i) { (void)i; return 0; }   /* (beta121: SL PITCH gone) */

/* (beta46) SEQ enters step abs (the steps counted on the grid), len samples long, at sample pos of it */
static __attribute__((noinline)) void sq_enter(uint32_t abs, uint32_t len, uint32_t pos, uint32_t pidx)
{
    uint32_t n = (uint32_t)clamp(sq_len, 1, (int32_t)SQ_N), i = abs % n, r;
    sq.prev = sq.fx;
    sq.step = abs;
    sq.i = (uint8_t)i;
    sq.m = (uint16_t)sq_bits(i);
    sq.fx = (uint8_t)sq_fx(i);
    sq.next = (uint8_t)sq_fx((abs + 1u) % n);
    r = SQ_RPT[(uint32_t)clamp(sq_v[i][0], 0, (int32_t)SQ_RPT_N - 1)];
    sq.L = len / r;
    if (sq.L < 64u)
        sq.L = 64u;
    while (sq.L > 2u * SQ_FR - 256u)                    /* (a step longer than the ring: a half, a quarter .. of it) */
        sq.L >>= 1;
    sq.c = pos / sq.L;
    sq.kk = pos % sq.L;
    sq.kd = 0;
    sq.v = 65536u;
    sq.dv = 65536u / sq.L;
    sq.dg = 32767;
    sq.inc = SL_RATIO[sl_pitch(pidx) + 24];
    if (!sq.prev) {                                     /* (LPF from where the live sound is) */
        sq.lp[0] = sq.lp[1] = 0x7FFFFFFF;
    }
}
/* the step clock enters the next step, at sample at of the block. While the transport runs it is the transport's grid
 * (mod.c clk_n / clk_pos: the 1/16 steps since PLAY, through tempo changes and an external clock): the step and the
 * place in it from there, so a SLICER switched on, its RATE changed or the tempo moved lands on the bar at once. Swing
 * pairs two steps: their pair from the grid, the step in it */
static __attribute__((noinline)) void sl_enter(sl_t *s, uint32_t at)
{
    uint32_t mode = SL_MODE, den = SL_DEN[1], abs = sq.step + 1u;
    int32_t sw;
    s->idx = (uint8_t)((s->idx + 1u) & 15u);
    s->base = (uint32_t)FS * 60u / (uint32_t)song.g[G_BPM] / den;
    s->pos = 0;
    sw = clamp(song.g[G_SWING], 0, SWING_MAX);
    if (song.playing && clk_pos != CLK_START) {
        uint32_t p = div_samples(2), q = 4u * p, a, k, r, b, rp, l0;
        a = ((clk_n % 192u) * p + clk_pos + at) * den;  /* (192 1/16s: a whole number of every RATE's 16 steps) */
        k = a / q;                                      /* the step (no swing), exact in 1/(4p den) */
        r = (a % q) / den;                              /* .. samples into it */
        b = q / den;
        s->base = b;
        l0 = b + (uint32_t)(sw * (int32_t)b / 250);
        rp = (k & 1u ? b : 0u) + r;                     /* into the swung pair */
        k &= ~1u;
        if (2u * b - rp <= 16u) {                       /* (a hair before a step's start: that start) */
            k += 2u;
            rp = 0;
        } else if (rp < l0 && l0 - rp <= 16u) {
            rp = l0;
        }
        s->idx = (uint8_t)((k + (rp >= l0)) & 15u);
        s->pos = rp >= l0 ? rp - l0 : rp;
        abs = (clk_n / 192u) * 48u * den + k + (rp >= l0);   /* (beta46: SEQ's LEN, any: the steps since PLAY) */
    }
    sw = sw * (int32_t)s->base / 250;
    s->len = s->base + (uint32_t)((s->idx & 1u) ? -sw : sw);   /* (as core.h swing_step_len, the global SWING) */
    if (s->pos >= s->len)
        s->pos = s->len - 1u;
    s->bit = (uint8_t)((sl_pattern() >> s->idx) & 1u);
    s->rp = s->rq = 0;
    s->loop = 0;
    s->rec_on = 0;
    if (mode != SL_STUT || sl_lent) {
        s->rec = 0;                                 /* nothing old to repeat when STUT comes on */
    } else if (s->bit) {
        s->rec = 0;                                 /* a live step: record it */
        s->rec_on = 1;
    } else if (s->rec >= 2u * SL_RAMP) {            /* a repeat: the last live step, looped at the step's pitch */
        uint32_t l = s->base, ratio = SL_RATIO[sl_pitch(s->idx) + 24], most;
        while (l > 2u * SL_FR)
            l >>= 1;                                /* (a long step: a half, a quarter .. of it) */
        most = (uint32_t)(((uint64_t)s->rec << 17) / ratio);   /* (output samples the recording holds at this pitch) */
        s->loop = l < most ? l : most;
        s->inc = ratio >> 1;                        /* (frames a 44.1 kHz sample, Q16: 1/2 at the pitch as played) */
    }
}

/* (0.9.8) MENU > USB STEMS with the SLICER on (sl_seg_tr): what each sample of the bus became, so that each part through
 * it has a stem of its own (fx.c stem_fx_block): sl_tg the live sound's gain (the gate's and the repeat's cross-fade,
 * Q15), sl_tl / sl_tr the rest of the output (the repeats: the recording of the whole bus, and the gains' rounding) */
static int32_t sl_tg[CTL], sl_tl[CTL], sl_tr[CTL];
/* m samples of one step (no boundary inside), the bus l / r; tr: the trace above from tg / tl / tr on */
static inline __attribute__((always_inline)) void sl_seg_x(sl_t *s, int32_t *bl, int32_t *br, uint32_t m, int tr,
                                                          int32_t *tgp, int32_t *tlp, int32_t *trp)
{
    uint32_t mode = SL_MODE, j, nbit = (sl_pattern() >> ((s->idx + 1u) & 15u)) & 1u;
    int32_t depth = 127 * 258;          /* Q15, 0..32766 */
    int32_t tc = mode == SL_GATE && !s->bit ? depth : 0;           /* gate closure of this step */
    int32_t tn = mode == SL_GATE && !nbit ? depth : 0;             /* .. of the next one */
    int32_t tw = mode == SL_STUT && s->loop ? depth : 0;           /* repeat level */
    for (j = 0; j < m; j++) {
        int32_t xl = bl[j], xr = br[j], yl, yr, tg = tc;
        uint32_t left = s->len - s->pos - j;        /* samples to the step end, >= 1 */
        if (left <= (uint32_t)SL_RAMP && tn > tg)
            tg = tn;                                /* close by the boundary */
        s->gc += clamp(tg - s->gc, -SL_SLOPE, SL_SLOPE);
        s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
        yl = s->gc ? xl - mulq16(xl, (uint32_t)s->gc << 1) : xl;
        yr = s->gc ? xr - mulq16(xr, (uint32_t)s->gc << 1) : xr;
        if (s->rec_on) {                            /* 2:1, the pair's mean; >> 3: the mix's headroom */
            if ((s->pos + j) & 1u) {
                sl_buf[s->rec][0] = (int16_t)clamp((s->hl + xl) >> 3, -32768, 32767);
                sl_buf[s->rec][1] = (int16_t)clamp((s->hr + xr) >> 3, -32768, 32767);
                if (++s->rec >= SL_FR)
                    s->rec_on = 0;
            } else {
                s->hl = xl;
                s->hr = xr;
            }
        }
        if (s->loop) {                              /* the repeat, windowed, read between frames at its pitch */
            uint32_t f = s->rq >> 16, fr = (s->rq >> 1) & 0x7FFFu, e = s->loop - 1u - s->rp, f1;
            int32_t rl, rr;
            if (f >= s->rec)
                f = s->rec - 1u;
            f1 = f + 1u < s->rec ? f + 1u : f;
            rl = sl_buf[f][0] + (((sl_buf[f1][0] - sl_buf[f][0]) * (int32_t)fr) >> 15);
            rr = sl_buf[f][1] + (((sl_buf[f1][1] - sl_buf[f][1]) * (int32_t)fr) >> 15);
            rl <<= 2;
            rr <<= 2;
            if (s->rp < e)
                e = s->rp;
            if (left - 1u < e)
                e = left - 1u;
            if (e < (uint32_t)SL_RAMP) {
                rl = (rl * (int32_t)e) >> SL_RAMP_LOG2;
                rr = (rr * (int32_t)e) >> SL_RAMP_LOG2;
            }
            s->rq += s->inc;
            if (++s->rp >= s->loop)
                s->rp = s->rq = 0;
            yl += mulq16(rl - yl, (uint32_t)s->w << 1);
            yr += mulq16(rr - yr, (uint32_t)s->w << 1);
        } else if (s->w) {
            yl -= mulq16(yl, (uint32_t)s->w << 1);  /* (the repeat ended on a boundary: it is 0 there) */
            yr -= mulq16(yr, (uint32_t)s->w << 1);
        }
        if (tr) {                                   /* (sl_seg_tr) the live gain, and what is not the live sound */
            int32_t g = ((32768 - s->gc) * (32768 - s->w)) >> 15;
            tgp[j] = g;
            tlp[j] = yl - mulq16(xl, (uint32_t)g << 1);
            trp[j] = yr - mulq16(xr, (uint32_t)g << 1);
        }
        bl[j] = yl;
        br[j] = yr;
    }
}
static void sl_seg(sl_t *s, int32_t *bl, int32_t *br, uint32_t m) { sl_seg_x(s, bl, br, m, 0, 0, 0, 0); }
/* (0.9.8) the same with the trace, only while the stems are on (its own copy: the SLICER's loop as it was otherwise) */
static __attribute__((noinline)) void sl_seg_tr(sl_t *s, int32_t *bl, int32_t *br, uint32_t m, uint32_t at)
{
    sl_seg_x(s, bl, br, m, 1, sl_tg + at, sl_tl + at, sl_tr + at);
}

/* (beta46) SEQ's pieces: a gain x (Q15) on a, at any size; CHOP / GATE's cut over a repeat (open on its start, shut
 * by its half); the ring read at f16 (frames, Q16; one side) back on the bus's scale */
static inline int32_t sq_g(int32_t a, int32_t g) { return mulq16(a, (uint32_t)g << 1); }
static inline int32_t sq_cut(uint32_t kk, uint32_t L)
{
    uint32_t d = L >> 1;
    return kk < 44u ? (int32_t)kk * 744 : kk + 44u < d ? 32767 : kk < d ? (int32_t)(d - kk) * 744 : 0;
}
static inline int32_t sq_rd(uint32_t f16, uint32_t ch)
{
    uint32_t f = (f16 >> 16) & (SQ_FR - 1u), g = (f + 1u) & (SQ_FR - 1u);
    int32_t a = EAR_ULAW[sq_ring[2u * f + ch]], b = EAR_ULAW[sq_ring[2u * g + ch]];
    return (a + (((b - a) * (int32_t)((f16 >> 1) & 0x7FFFu)) >> 15)) * 4;
}
/* m samples of one step (no boundary inside): the bus recorded into the ring, and the step's effect on it, faded in by
 * DEPTH (tr: the stems' trace, as sl_seg_tr) */
static __attribute__((noinline)) void sq_seg(sl_t *s, int32_t *bl, int32_t *br, uint32_t m, int32_t *tgp, int32_t *tlp,
                                             int32_t *trp)
{
    uint32_t j, rec = !sl_lent, md = sq.m, sp = 65536u;
    int32_t tw = sq.fx && rec ? 127 * 258 : 0, alf = SQ_LPF[(s->pos << 4) / (s->len | 1u) & 15u];
    if (md & (1u << SQM_HALF)) sp >>= 1;
    for (j = 0; j < m; j++) {
        int32_t xl = bl[j], xr = br[j], yl = xl, yr = xr, t = tw;
        uint32_t N = sq.n + j, k = s->pos + j, left = s->len - k;
        if (rec) {                                      /* the ring: 2:1, the pair's mean (>> 3: the mix's headroom) */
            if (N & 1u) {
                uint32_t f = (N >> 1) & (SQ_FR - 1u);
                sq_ring[2u * f] = ulaw_enc(clamp((sq.hl + xl) >> 3, -32767, 32767));
                sq_ring[2u * f + 1u] = ulaw_enc(clamp((sq.hr + xr) >> 3, -32767, 32767));
            } else {
                sq.hl = xl;
                sq.hr = xr;
            }
        }
        if (!sq.next && left <= 88u)
            t = 0;                                      /* (back to the live mix by the boundary) */
        sq.w += clamp(t - sq.w, -373, 373);
        if (sq.fx && rec) {
            uint32_t L = sq.L, kk = sq.kk, c = sq.c;
            int32_t a = 32767, el, er;
            if (md & (1u << SQM_CHOP)) {                /* the live mix, cut at RPT's rate */
                el = xl;
                er = xr;
                a = sq_cut(kk, L);
            } else {
                uint32_t kd = sq.kd, b8;
                if (md & (1u << SQM_SCR)) {             /* there and back: 0 .. 0.6 L .. 0, a smooth step each way */
                    uint32_t x = kk * sq.dv, u = x < 32768u ? x << 1 : (65536u - x) << 1, h;
                    u = u > 65535u ? 65535u : u;
                    h = ((((u * u) >> 16) >> 1) * ((196608u - 2u * u) >> 1)) >> 14;   /* (u^2 (3 - 2u), Q16) */
                    kd = ((L * (h > 65535u ? 65535u : h)) >> 16) * 39322u;
                }
                b8 = md & (1u << SQM_REV) ? (k << 8) + (kd >> 8) : (k << 8) - (kd >> 8 < k << 8 ? kd >> 8 : k << 8);
                if (b8 < 4u << 8) {
                    el = xl;
                    er = xr;
                } else if (b8 > (2u * SQ_FR - 64u) << 8) {
                    el = er = 0;
                } else {
                    uint32_t f16 = ((N >> 1) << 16) - (b8 << 7);
                    el = sq_rd(f16, 0);
                    er = sq_rd(f16, 1);
                }
                if (L < s->len && !(md & (1u << SQM_GATE))) {   /* a repeat windowed at its ends */
                    uint32_t e = kk < L - 1u - kk ? kk : L - 1u - kk;
                    if (e < 88u)
                        a = (int32_t)e * 372;
                }
            }
            if (md & (1u << SQM_GATE))
                a = sq_g(a, sq_cut(kk, L));
            if (md & (1u << SQM_DEC))
                a = sq_g(a, sq.dg);
            if (sq.prev && k < 44u)
                a = a * (int32_t)k / 44;               /* (after a step with an effect: in from nothing) */
            if (sq.next && left <= 44u)
                a = a * (int32_t)(left - 1u) / 44;      /* (before one: out to nothing by the boundary) */
            if (md & (1u << SQM_PAN)) {
                el = sq_g(el, c & 1u ? 6554 : 32767);
                er = sq_g(er, c & 1u ? 32767 : 6554);
                el += el >> 2;
                er += er >> 2;
            }
            if (md & (1u << SQM_LPF)) {
                if (sq.lp[0] == 0x7FFFFFFF) {
                    sq.lp[0] = el;
                    sq.lp[1] = er;
                }
                sq.lp[0] += sq_g(el - sq.lp[0], alf);
                sq.lp[1] += sq_g(er - sq.lp[1], alf);
                el = sq.lp[0];
                er = sq.lp[1];
            }
            if (md & (1u << SQM_CRU)) {
                el = (el + 4096) & ~8191;
                er = (er + 4096) & ~8191;
            }
            el = sq_g(el, a);
            er = sq_g(er, a);
            yl = xl + sq_g(el - xl, sq.w);
            yr = xr + sq_g(er - xr, sq.w);
            {   /* the repeat on: where it reads next, the next repeat */
                uint32_t v = sp;
                if (md & (1u << SQM_SPD))
                    v = v * (4u + (c < 4u ? c : 4u)) >> 2;
                if (c && sq.inc != 65536u)
                    v = (uint32_t)(((uint64_t)v * sq.inc) >> 16);
                if (md & (1u << SQM_STOP)) {
                    v = (uint32_t)(((uint64_t)v * sq.v) >> 16);
                    sq.v = sq.v > sq.dv ? sq.v - sq.dv : 0u;
                }
                sq.kd += v;
                if (sq.kd >= L << 16)
                    sq.kd -= L << 16;                   /* (up: wrapped in the repeat) */
                if (++sq.kk >= L) {
                    sq.kk = 0;
                    sq.c++;
                    sq.kd = 0;
                    sq.v = 65536u;
                    sq.dg = (sq.dg * 19661) >> 15;      /* (DEC: x 0.6 a repeat) */
                }
            }
        } else if (sq.w) {
            yl = xl - sq_g(xl, sq.w);                   /* (an effect off at once: it is 0 there) */
            yr = xr - sq_g(xr, sq.w);
        }
        if (tgp) {                                      /* (stems: the live gain, what is not the live sound) */
            int32_t g = 32768 - sq.w;
            tgp[j] = g;
            tlp[j] = yl - mulq16(xl, (uint32_t)g << 1);
            trp[j] = yr - mulq16(xr, (uint32_t)g << 1);
        }
        bl[j] = yl;
        br[j] = yr;
    }
}

/* the step clock over n samples and the SLICER on the bus l / r (fx.c mix_block: every block, on or not) */
static __attribute__((noinline)) void slicer_bus(int32_t *bl, int32_t *br, uint32_t n)
{
    uint32_t i = 0;
    int act = slicer_on();
    if (SL_MODE != SL_SEQ)
        sq.w = 0;                                       /* (beta46: SEQ off) */
    while (i < n) {
        uint32_t m;
        if (sl.pos >= sl.len)
            sl_enter(&sl, i);
        m = sl.len - sl.pos;
        if (m > n - i)
            m = n - i;
        else if (act)
            sl_seg(&sl, bl + i, br + i, m);
        sl.pos += m;
        sq.n += m;
        i += m;
    }
}
/* (0.9.8) the same with the trace (fx.c stem_slicer_bus, the stems on): its own copy, slicer_bus as it was */
static __attribute__((noinline)) void slicer_bus_tr(int32_t *bl, int32_t *br, uint32_t n)
{
    uint32_t i = 0;
    int act = slicer_on();
    if (SL_MODE != SL_SEQ)
        sq.w = 0;                                       /* (beta46: SEQ off) */
    while (i < n) {
        uint32_t m;
        if (sl.pos >= sl.len)
            sl_enter(&sl, i);
        m = sl.len - sl.pos;
        if (m > n - i)
            m = n - i;
        else if (act)
            sl_seg_tr(&sl, bl + i, br + i, m, i);
        sl.pos += m;
        sq.n += m;
        i += m;
    }
}
