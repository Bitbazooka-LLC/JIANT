/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* PERFORM: the effects of the FX hold layer, on the master. A key pressed while FX is held belongs to the
 * layer (seq.c keyboard_block): it plays no note, sends no MIDI, records nothing, and holds its effect until
 * it is let go (ui_input.c opens the layer and shows the map). The 5 white keys from the left (F3 .. C4):
 *   REPEAT 1/8 1/16 1/32, LPF | HPF; then (JIANT) the 10 punch-in MIDI effects D4 .. F5 (pfx.c); black keys 1..4
 *   (F#3 G#3 A#3 C#4): tracks 1..4 muted while held (not P_MUTE, never saved); A#4 the MIDI effects' tracks.
 *   (0.9.9-snd2) G#4 C#5 D#5 LOOP 3 / 5 / 7: every track (of A#4's) plays its last 3 / 5 / 7 steps again while held, on
 *   the transport's 1/16, not on the bar; let go, back where it would have been (pfx.c, seq.c seq_tick). F#5 GLITCH,
 *   0.9.18's (its knobs at their defaults: DENS 50 PITCH 0 SIZE 0 VARI 1): a buffer effect as REPEAT. 0.9.18's TAPE STOP,
 *   SHUFFLE, FREEZE and the sweeps are not here: the app slot (flash) has a few hundred bytes left.
 * TONIC keeps only the audio stutters (REPEAT): REVERSE, TAPE STOP, FREEZE and OCT UP / DN (the harmonizer) were
 * removed; the punch-in effects of TONIC act on the notes instead (FELUCCA-TONIC-SPEC.md).
 * REPEAT starts on the next beat (V10.8.86: its slice the beat's first 1/8, 1/16, 1/32, the repeats with the bar; a
 * shorter one than the loop recorded, a roll, on the next 1/16, in the bar's phase; perf_q), the other buffer effects
 * on the next 1/16 (all at once while stopped); the filters at once; all end when let go, with a 2.9 ms ramp. Effects
 * of different kinds stack; of the REPEATs the last pressed plays, and letting it go returns to the one held before
 * (V10.8.86: in the bar's phase, perf_grid).
 * The buffer: the SLICER's recordings (sl_buf, 32 KB) borrowed as one stereo loop of 8192 frames at 22.05 kHz
 * (371 ms). While borrowed, STUT tracks play live; their recordings are dropped afterwards. A REPEAT 1/8 longer
 * than the loop at the tempo (below 81 BPM) records at 11 kHz (V10.59: lo-fi, down to ~41 BPM; slower: dimmed).
 * KNOB 1..4 with FX: (V10.7.59) the MACROS M1..M4 (ui_layer.c); (codex/djfx, the owner) KNOB 1 the master DJ FILTER
 * (fx.c djf_block, GLO > MIXER's KNOB 4's value), KNOB 2..4 M2..M4. The old knob stages, set by no knob since V10.7.59,
 * gone (codex/djfx): FILTER (perf_k[0], the LPF / HPF), CRUSH, THROW (the dry mix into the delay and reverb sends, and
 * with it fx.c's loop band) and DEPTH (the REPEAT's level). What the sound's pinned code reads of them stays, always 0
 * (perf_k[3] in perf_buf, pf.td in fx.c db_block: tools/audio_layout.txt, unmoved).
 * MENU > FX LATCH ON (#40, a hand that cannot hold FX, a key and a knob together): a key pressed with FX turns its
 * effect on, the next press turns it off (perf_latched; letting the key or FX go does nothing), the macros keep
 * their values when FX is let go, FX + OCT- turns everything off (ui_layer.c), so does the menu or a dialog.
 * Chain: REPEAT, after the master level and before master_out (the limiter); FREEZE and the mutes act before the buses
 * (fx.c mix_block / mix_part).
 * Idle (no key, no knob, no ramp left) every stage is skipped: the output is bit-identical. */
/* (V10.7.59, the owner) B3 REVERSE and C4 FREEZE where the LPF / HPF sweeps were (KNOB 1's FILTER stays); A#4 TAPE STOP,
 * C#5 D#5 PITCH UP / DOWN, F#5 STRETCH where TRACKS, LOOP 5 / 7 and GLITCH were (the MIDI effects on every track). A lane
 * or scene of before: its LOOP 5 / 7 bits play the PITCH ramps, its GLITCH STRETCH, its LPF / HPF REVERSE / FREEZE */
enum { PF_R8, PF_R16, PF_R32, PF_REV, PF_FRZ,
       PF_OCTD, PF_OCTU, PF_HALF, PF_DSHT, PF_DLNG, PF_S8, PF_S16, PF_ATK, PF_ARP, PF_RND,   /* the MIDI ones: pfx.c */
       PF_M1, PF_STR = PF_M1 + NTRK,                      /* F#5 STRETCH (was GLITCH's bit) */
       PF_LP3, PF_PUP, PF_PDN,                             /* G#4 LOOP 3 (pfx.c); C#5 D#5 PITCH UP / DOWN (were LOOP 5 / 7) */
       PF_TAPE,                                            /* A#4 TAPE STOP (was TRACKS, no bit) */
       PF_N, PF_CLR = PF_N + 1 };                          /* PF_CLR: G5, erases the punch-in lane (pfx.c) */
_Static_assert(PF_N == 26 && PF_CLR == 27 && PF_STR == 21 && PF_PDN == 24, "PF bits: the lane, the scenes, the PUNCH push");
#define PF_BIT(e) (1u << (e))
#define PF_REPEAT 0x3u                                         /* the REPEAT rates (beta121: two; RPT 1/32's key the slicer's GATE) */
#define PF_PITCH (PF_BIT(PF_PUP) | PF_BIT(PF_PDN))
#define PF_Q (PF_REPEAT | PF_BIT(PF_REV) | PF_BIT(PF_TAPE))   /* (beta121: STRETCH's key the slicer's STUTTER) */   /* start on the 1/16 (REPEAT: the beat) */
#define PF_BUF (PF_Q | PF_PITCH)                               /* the buffer effects (the last pressed plays) */
#define PF_LOOPS PF_BIT(PF_LP3)                                /* (snd2) on the sequencer (pfx.c), as the MIDI ones */
#define PF_MUTE (((1u << NTRK) - 1u) << PF_M1)
#define PF_MIDI (((1u << (PF_RND + 1)) - 1u) & ~((1u << PF_OCTD) - 1u))   /* PF_OCTD .. PF_RND: on the notes (pfx.c) */
#define PB_FRAMES SL_FR                       /* stereo frames in sl_buf (a power of 2: the mask), 371 ms at 22.05 kHz */
_Static_assert(PB_FRAMES <= SL_FR && !(PB_FRAMES & (PB_FRAMES - 1u)), "the REPEAT loop in sl_buf");
#define PB_MAX (2u * PB_FRAMES)               /* the longest loop, 44.1 kHz samples */
#define PT_G 2048u                            /* (V10.7.36) PITCH: the delay's span read (46 ms), its least, the jump's fade */
#define PT_LO 320u
#define PT_X 256u
#define ST_G 2048u                            /* (V10.7.59) STRETCH: a grain (46 ms), two overlapping by half */
enum { BM_NONE, BM_LOOP, BM_REV, BM_TAPE, BM_PIT, BM_STR };

static volatile uint32_t perf_mask;   /* main: the FX button's bit while its layer may own keys, 0 = none */
static volatile uint32_t kb_mask;     /* main: the button bits whose hold makes keys a layer's (ui_layer.c), 0 = none */
static volatile uint8_t perf_solo;    /* main: tracks soloed in the GLO layer (the others muted as by a black key) */
static volatile uint32_t scene_pfx;  /* (JIANT) the punch-in MIDI effects a song row's scene holds (song_play.c), PF bits */
static volatile uint8_t perf_kill;    /* main: every effect off (the menu, a dialog, UBOOT) */
static volatile int8_t perf_k[4];     /* (codex/djfx) the old knob macros, gone: never written, 0 (perf_buf's pinned code
                                       * still reads [3], DEPTH) */
static volatile uint32_t kb_layer;    /* ISR: the keys held that are the layer's, a bit per key */
static volatile uint32_t perf_held;   /* ISR: the effects held (PF_*) */
static volatile uint8_t perf_pkeys;     /* main: (beta110) MENU > AUDIO > PUNCH KEYS ON: the keys with a MIDI or LOOP
                                         * punch-in are its, on the selected track, without FX (seq.c pk_punch) */
static volatile uint8_t perf_latch_on;   /* main: MENU > FX LATCH ON (#40): a key with FX toggles its effect */
static volatile uint32_t perf_latched;   /* ISR: the effects latched (FX LATCH; main clears it: OCT-, the menu) */
static volatile uint32_t perf_act;    /* ISR: .. running (a 1/16 one from its start on) */
static uint32_t perf_ord[PF_N], perf_seq;   /* press order: the last pressed buffer effect plays */
/* (V10.7.65, the owner: "each user sets what each key does and how") the PUNCH-IN EDITOR's keys: 27 (F3 .. G5 white
 * 0..15, F#3 .. F#5 black 16..26), each an effect (e: 0 the slot's default, today's map; else effect + 1: PF_* , PF_CLR,
 * PK_MOD a MACRO moved) and its options (o: TARGET bits 0-3 ALL SYN DRM T1..T6, MODE bits 4-5 HOLD LATCH QUANT
 * (a MOD: its shape RAMP UP / DOWN, SINE, S&H), AMOUNT bits 6-7 (a MOD: 1 BEAT, 1 BAR, 2, 4 BARS)); four slots in the
 * settings (ui_layer.c pke_*), the one played here. In the pool (set at power-on: pk_load) */
enum { PK_MOD = PF_CLR + 1, PK_N };                 /* MOD: a MACRO (its TARGET M1..M4) moved while held */
#define PK_KEYS 27u
static struct {
    uint8_t e[PK_KEYS], o[PK_KEYS], x[PK_KEYS], slot;   /* the slot played (V10.7.66 x: a PARAM key's AMOUNT, TIME) */
    uint8_t we[PK_KEYS], wo[PK_KEYS], wx[PK_KEYS], eslot;   /* the editor's copy, the slot it edits */
    volatile uint8_t edit, ekey;                    /* the editor open (keys edit, play nothing); the key held last */
    uint32_t qpend;                                 /* QUANT keys waiting for the beat */
    uint32_t exd, exs, mt[NTRK];                    /* TARGET: the effects kept off the kits / the synths, a track's own */
    uint8_t mod, mon, mo[4], mv0[4];                /* MOD keys held (M1..M4), moving, their options, the macros before */
    uint8_t mx[4], ms[4], pkey, po, px, ps;         /* (V10.7.66) their AMOUNT / TIME, HOW; the PARAM key held (slot + 1),
                                                     * its options */
    uint32_t mt0[4], pt0, magic;                    /* .. since when (ms); PK_MAGIC once loaded (the pool: not zeroed) */
} pk __attribute__((section(".pool")));

/* the ZDF state-variable filter at cutoff index i (30 Hz * 2^(i / 7), 0..63: up to 15.4 kHz), k = 1:
 * a1 a2 a3 in Q14 (tools: g = tan(pi fc / fs), a1 = 1 / (1 + g (g + k)), a2 = g a1, a3 = g a2) */
/* (codex/djfx) the FILTER gone, its table kept where it was (perf_begin names it: one of the sound's tables, so it
 * and those after it in tools/audio_layout.txt keep their addresses; a repin may drop it) */
static const int16_t PF_SVF[64][3] = {
    {16349, 35, 0}, {16345, 39, 0}, {16341, 43, 0}, {16337, 47, 0}, {16332, 52, 0}, {16327, 57, 0}, {16321, 63, 0},
    {16314, 70, 0}, {16307, 77, 0}, {16299, 85, 0}, {16290, 94, 1}, {16280, 103, 1}, {16269, 114, 1},
    {16257, 126, 1}, {16244, 139, 1}, {16229, 153, 1}, {16213, 169, 2}, {16196, 186, 2}, {16176, 205, 3},
    {16154, 227, 3}, {16130, 250, 4}, {16104, 275, 5}, {16075, 303, 6}, {16043, 334, 7}, {16007, 368, 8},
    {15968, 406, 10}, {15925, 447, 13}, {15877, 492, 15}, {15824, 541, 19}, {15766, 596, 22}, {15702, 655, 27},
    {15631, 720, 33}, {15553, 791, 40}, {15467, 869, 49}, {15372, 953, 59}, {15267, 1046, 72}, {15151, 1146, 87},
    {15024, 1255, 105}, {14883, 1374, 127}, {14729, 1502, 153}, {14559, 1640, 185}, {14372, 1790, 223},
    {14166, 1950, 268}, {13940, 2121, 323}, {13692, 2304, 388}, {13420, 2499, 465}, {13122, 2704, 557},
    {12797, 2921, 667}, {12441, 3147, 796}, {12053, 3382, 949}, {11631, 3624, 1129}, {11173, 3870, 1341},
    {10677, 4119, 1589}, {10140, 4365, 1879}, {9562, 4605, 2218}, {8940, 4832, 2612}, {8274, 5040, 3070},
    {7563, 5219, 3602}, {6807, 5359, 4219}, {6006, 5444, 4934}, {5163, 5456, 5766}, {4282, 5369, 6733},
    {3372, 5149, 7863}, {2449, 4745, 9190},
};

static struct {
    uint32_t ph, P, split;             /* samples since play; the 1/16; this block: where a 1/16 starts */
    uint32_t act, act0;                /* running after / before split */
    uint8_t busy, sync, mute;          /* sync: a 1/16 starts with the next block; mute: tracks to ramp */
    /* the buffer */
    uint8_t mode, src, next;           /* BM_*, the effect it plays (PF_N none), one waiting for the fade */
    uint8_t state, odd;                /* LOOP: 0 recording, 1 playing; the sample of a frame's (1 << q) */
    uint8_t q;                         /* (V10.59) samples a frame, log2: 1 (22.05 kHz), 2 (11 kHz: a REPEAT longer than the
                                        * loop at 22.05, a slow tempo's 1/8: lo-fi, the effect's) */
    uint32_t len, wr, rp;              /* loop length (samples), frames written, read (samples into the loop) */
    uint32_t xrp, xlen, xn;            /* the loop it switched from, faded over xn samples */
    int32_t w, tw, hl, hr;             /* the buffer's share and its target, Q15; the first of a pair */
    int32_t yl, yr;                    /* what REVERSE, TAPE, PITCH, STRETCH play this sample */
    struct {
        struct {                       /* (V10.7.36) REVERSE, TAPE STOP, PITCH, (V10.7.59) STRETCH: samples held (REVERSE:
                                        * into its window; STRETCH: into its grain), the window (TAPE: the stop's length);
                                        * REVERSE: the window's start, windows past; TAPE: the read place (Q16), the speed
                                        * (Q24); PITCH: the delay read (Q16), the one it fades from and the fade's samples
                                        * left, the speed (Q16); STRETCH: the two grains' starts, the play place (Q16) */
            uint32_t t, len, s0, k;
            uint32_t d, xd, xn;
            int32_t v;
        } r;
    } u;
    int32_t gone[15];                  /* (codex/djfx) the FILTER's LPF / HPF state, gone: its room kept (what follows keeps
                                        * its offsets: the sound's pinned code, tools/audio_layout.txt, unmoved) */
    int32_t fz;                        /* (V10.7.59) FREEZE: the reverb's send shut, Q15 */
    int32_t gone2[5];                  /* (codex/djfx) CRUSH's state, gone: its room kept (as gone) */
    int32_t td;                        /* THROW's share, gone: 0 (fx.c db_block's pinned code reads it) */
    int32_t mg[NTRK];                  /* mute gains, Q15 (32768 = open) */
} pf = {.src = PF_N, .next = PF_N, .mg = {[0 ... NTRK - 1] = 32768}};   /* (every track open: 0.6, six) */

/* the loop length of a REPEAT at the tempo, 44.1 kHz samples; 0 = not one */
static const uint8_t PF_DEN[PF_R32 + 1] = {2, 4, 8};
static uint32_t perf_len(uint32_t e) { return e <= PF_R16 ? beat_samples() / PF_DEN[e] : 0u; }
/* the effects that can run at the tempo: a REPEAT longer than the loop cannot */
static uint32_t perf_avail(void)
{
    uint32_t e, m = ~0u, b = beat_samples();
    for (e = PF_R8; e <= PF_R16; e++)
        if (b > 2u * PB_MAX * PF_DEN[e])   /* (V10.59: longer than the loop: at 11 kHz, pf.q 2) */
            m &= ~PF_BIT(e);
    return m;
}

/* seq.c keyboard_block: a layer key down / up (e: PF_*, PF_N = no effect) */
static volatile uint8_t pfx_tgt;      /* main / keys: the MIDI effects' tracks, 0 ALL, 1 SYN, 2 DRM (pfx.c) */
static volatile uint8_t pfx_clr;      /* keys: G5 held (pfx.c: the lane erased where it passes, or all of it) */
static uint32_t pfx_lph;              /* samples into the punch-in lane (pfx.c): from the transport's start, a section's */
static uint8_t pfx_lane[32], pfx_ltgt;   /* the section's punch-in lane (pfx.c), its tracks (as pfx_tgt) */
static void perf_press(uint32_t e, int down)
{
    if (e == PF_CLR)
        pfx_clr = (uint8_t)(down ? 1u : 0u);
    if (e >= PF_N)
        return;
    if (perf_latch_on) {                  /* FX LATCH: a press turns it on or off, letting go does nothing */
        if (down) {
            perf_latched ^= PF_BIT(e);
            perf_ord[e] = ++perf_seq;
        }
        return;
    }
    if (down) {
        perf_held |= PF_BIT(e);
        perf_ord[e] = ++perf_seq;
    } else {
        perf_held &= ~PF_BIT(e);
    }
}

static void perf_start(void) { pf.ph = 0; pf.sync = 1; pfx_lph = 0; }   /* seq_start: a 1/16 starts with the transport */

/* the SLICER's recordings dropped (when the buffer is taken and given back) */
static void perf_drop_slicer(void) { slicer_drop(); }

/* the buffer effect to play: the last pressed of those running */
static uint32_t perf_pick(uint32_t a)
{
    uint32_t e, best = PF_N;
    a &= PF_BUF;
    for (e = 0; e < PF_N; e++)
        if (((a >> e) & 1u) && (best == PF_N || perf_ord[e] - perf_ord[best] < 0x80000000u))
            best = e;
    return best;
}

static __attribute__((noinline)) void perf_buf_start(uint32_t e)
{
    static const uint8_t BM[PF_N] = {[PF_R8] = BM_LOOP, [PF_R16] = BM_LOOP, [PF_REV] = BM_REV,
                                     [PF_TAPE] = BM_TAPE, [PF_PUP] = BM_PIT, [PF_PDN] = BM_PIT};
    if (!sl_lent) {
        sl_lent = 1;
        perf_drop_slicer();
    }
    pf.src = (uint8_t)e;
    pf.next = PF_N;
    pf.wr = pf.rp = 0;
    pf.odd = 0;
    pf.hl = pf.hr = 0;
    pf.xn = 0;
    pf.mode = BM[e];
    pf.state = 0;
    pf.len = perf_len(e);
    pf.q = pf.mode == BM_LOOP && pf.len > PB_MAX ? 2u : 1u;
    memset(&pf.u, 0, sizeof pf.u);
    memset(sl_buf[PB_FRAMES - 2u], 0, 2u * sizeof sl_buf[0]);   /* (what is read before the start: quiet) */
    if (pf.mode == BM_REV) {              /* REVERSE: a 1/16 window (1/8 when two fit the loop, 1/32 when one does not) */
        uint32_t w = pf.P ? pf.P : 1u;
        pf.u.r.len = 4u * w + 1024u <= PB_MAX ? 2u * w : 2u * w + 1024u <= PB_MAX ? w : w / 2u;
        pf.u.r.t = ~0u;                           /* (its first sample: 0) */
    } else if (pf.mode == BM_TAPE) {      /* TAPE STOP: over a beat (the read falls behind by half of it), else half */
        uint32_t b = beat_samples();
        b = b / 2u + 1024u <= PB_MAX ? b : b / 4u + 1024u <= PB_MAX ? b / 2u : 2u * (PB_MAX - 1024u);
        pf.u.r.len = b > 64u ? b : 64u;
        pf.u.r.v = 1 << 24;
    } else if (pf.mode == BM_PIT) {
        pf.u.r.d = (e == PF_PUP ? PT_LO + 512u : PT_LO) << 16;
        pf.u.r.v = 65536;
        pf.u.r.k = e == PF_PDN;                   /* (down) */
    }
}

/* (V10.8.86) the switch to a REPEAT's loop (pf.src, pf.len), read where the bar is (a loop recorded from a beat): in
 * phase when a roll starts on a 1/16, or a REPEAT let go gives the one held before back mid-beat (it was played from its
 * start: off the beat). At the block's start, or at pf.split for one started there (perf_block); stopped: from its
 * start. Out of perf_switch (its size pinned: tools/audio_layout.txt) */
static __attribute__((noinline)) void perf_grid(void)
{
    uint32_t off = (pf.act & ~pf.act0) >> pf.src & 1u ? pf.split : 0u;
    pf.rp = song.playing && clk_pos != CLK_START ? ((clk_n & 3u) * pf.P + clk_pos + off) % pf.len : 0u;
}
/* the buffer effect to play becomes e (at a 1/16): a shorter REPEAT of what is
 * recorded switches with a cross-fade, anything else fades the old one out first */
static void perf_buf_select(uint32_t e)
{
    if (e == pf.src && pf.next == PF_N)
        return;
    if (e != PF_N && pf.mode == BM_LOOP && pf.state && e <= PF_R16 && pf.src != PF_N &&
        perf_len(e) <= pf.wr << pf.q) {
        pf.xrp = pf.rp;
        pf.xlen = pf.len;
        pf.xn = SL_RAMP;
        pf.src = (uint8_t)e;
        pf.next = PF_N;
        pf.len = perf_len(e);
        perf_grid();
        return;
    }
    if (pf.mode == BM_NONE || !pf.w) {
        if (e == PF_N) {
            pf.src = PF_N;
            pf.next = PF_N;
        } else {
            perf_buf_start(e);
        }
        return;
    }
    pf.src = PF_N;                                  /* fade out, then the next one (perf_seg) */
    pf.next = (uint8_t)e;
}

/* each block, after the keys (seq.c) and before the parts: what runs, the 1/16, the filters, the mutes.
 * Returns 1 when a stage has something to do */
/* (0.6.19) a track let go from its mute, silent (its voices ended at 0, perf_hush_end): nothing to ramp back, open at
 * once; else mix_part never reached perf_mute again (no signal) and the FX layer stayed busy every block */
static __attribute__((noinline)) void perf_unhush(void)   /* (out of perf_begin: target_budget.py) */
{
    uint32_t k, i, on;
    for (k = 0; k < NTRK; k++)
        if (!pf.mg[k] && !((pf.act >> (PF_M1 + k)) & 1u)) {
            for (i = on = 0; i < NVOICE; i++)
                on |= trk[k].v[i].active;
            if (!on)
                pf.mg[k] = 32768;
        }
}
/* (V10.7.65) the editor's QUANT keys, on the beat (the transport's, else a free one): held from now on (pk); 0 bits of
 * its own */
static __attribute__((noinline)) uint32_t pk_step(uint32_t n)
{
    static uint32_t ph __attribute__((section(".pool"))), last __attribute__((section(".pool")));
    uint32_t b = beat_samples(), beat, e, m;
    if (!pk.qpend) {
        last = ~0u;
        return 0;
    }
    ph += n;
    beat = song.playing && clk_pos != CLK_START ? clk_n / 4u : ph / (b ? b : 1u);
    if (last == ~0u || beat == last) {
        last = beat;
        return 0;
    }
    last = beat;
    m = pk.qpend;
    pk.qpend = 0;
    for (e = 0; m; e++, m >>= 1)
        if (m & 1u) {
            perf_held |= PF_BIT(e);
            perf_ord[e] = ++perf_seq;
        }
    return 0;
}
static uint32_t (*const volatile PERF_PK)(uint32_t) = pk_step;   /* (out of perf_begin's RAM code: its reach) */
/* (V10.8.86, a user's, the owner: "cuantizar el inicio") the 1/16 effects q pressed start at the 1/16 bnd of this block
 * (pf.split: its n samples, none at n; stopped: at once). A REPEAT that records waits for the beat (the transport's 1/16
 * a multiple of 4; no clock yet: PLAY's), so the slice it repeats is the beat's first 1/8, 1/16, 1/32 and its repeats
 * stay with the bar (Fatboy Slim's stutter); one no longer than the loop a REPEAT has recorded (a roll, 1/8 -> 1/16 ->
 * 1/32) needs no recording: on the 1/16, read where the bar is (perf_grid). Out of perf_begin's RAM code. (The buffer
 * is the SLICER's until a press: nothing recorded before it, so a press just after the beat waits for the next one) */
static __attribute__((noinline)) void perf_q(uint32_t q, uint32_t bnd)
{
    uint32_t e, n = pf.split;
    if (!song.playing) {
        pf.split = 0;
    } else {
        if (bnd >= n)
            return;
        if ((clk_pos != CLK_START ? clk_n + (clk_pos + bnd) / pf.P : (pf.ph - n + bnd) / pf.P) & 3u)   /* (not a beat) */
            for (e = PF_R8; e <= PF_R16; e++)
                if (!(pf.mode == BM_LOOP && pf.state && pf.src != PF_N && perf_len(e) <= pf.wr << pf.q))
                    q &= ~PF_BIT(e);
        if (!q)
            return;
        pf.split = bnd;
    }
    pf.act |= q;
}
static __attribute__((noinline)) int perf_begin(uint32_t n)
{
    uint32_t held = perf_kill ? 0u : (perf_held | perf_latched | PERF_PK(n) | (perf_solo ? (~(uint32_t)perf_solo & ((1u << NTRK) - 1u)) << PF_M1 : 0u)) & perf_avail() & ~(PF_MIDI | PF_LOOPS);
    uint32_t q, k, ph0, bnd;
    if (!held && !pf.busy) {                        /* idle: the clock only */
        pf.ph += n;
        pf.sync = 0;
        perf_act = 0;
        trk_hush = 0;
        sl_pk = 0;
        return 0;
    }
    {                                               /* (codex/djfx) the FILTER's table, never read, kept in its place */
        const void *keep = PF_SVF;
        FM1_OPAQUE(keep);
        pf.gone[0] = (int32_t)(uintptr_t)keep;
    }
    pf.P = beat_samples() >> 2;
    if (pf.sync) {
        pf.ph = 0;
        pf.sync = 0;
    }
    if (song.playing && clk_pos != CLK_START)       /* (JIANT) playing: the transport's 1/16 (seq.c click_tick, through
                                                     * tempo changes and an external clock), so a REPEAT starts on the grid */
        pf.P = div_samples(2);
    ph0 = (song.playing && clk_pos != CLK_START ? clk_pos : pf.ph) % pf.P;   /* the 1/16 in this block (n: none) */
    bnd = ph0 ? (pf.P - ph0 < n ? pf.P - ph0 : n) : 0u;
    pf.ph += n;
    pf.act &= held;                                 /* let go: at once */
    pf.act |= held & ~PF_Q;
    sl_pk = (uint8_t)(pf.act >> PF_STR & 1u ? 2u : pf.act >> PF_R32 & 1u ? 1u : 0u);   /* (beta121) STUTTER, GATE */
    pf.act0 = pf.act;
    q = held & PF_Q & ~pf.act;
    pf.split = n;
    if (q) {                                        /* (V10.8.86: REPEAT on the beat; through a register: out of the RAM
                                                     * code's reach, no constant moved: tools/audio_layout.txt) */
        void (*f)(uint32_t, uint32_t) = perf_q;
        FM1_OPAQUE(f);
        f(q, bnd);
    }
    perf_act = pf.act;
    if (pf.act & PF_BIT(PF_FRZ))                    /* (V10.7.59) FREEZE: the reverb's SIZE at its top (mod.c's offset,
                                                     * written again every block: let go, the user's; perf_pre: nothing
                                                     * new sent into it) */
        gfx_off[GF_RSIZE] = 255;
    pf.mute = 0;
    perf_unhush();
    for (k = 0; k < NTRK; k++)
        if (((held >> (PF_M1 + k)) & 1u) || pf.mg[k] != 32768)
            pf.mute |= (uint8_t)(1u << k);
    trk_hush = (uint8_t)((pf.act >> PF_M1) & ((1u << NTRK) - 1u));   /* (0.6.15) muted: no new notes (voice.c) */
    pf.busy = 1;
    return 1;
}

/* a track muted by its black key: its signal ramps to 0 and back (fx.c mix_part, after the SLICER) */
static __attribute__((noinline)) void perf_hush_end(uint32_t k)   /* (out of perf_mute's loop: target_budget.py) */
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &trk[k].v[i];
        v->active = v->gate = 0;
        v->stage = 0;
        v->env = v->env_out = 0;
    }
}
static __attribute__((noinline)) void perf_mute(uint32_t k, int32_t *b, uint32_t n)
{
    uint32_t i;
    int32_t g = pf.mg[k], t = (pf.act >> (PF_M1 + k)) & 1u ? 0 : 32768;
    for (i = 0; i < n; i++) {
        g += clamp(t - g, -SL_SLOPE, SL_SLOPE);
        b[i] = mulq16(b[i], (uint32_t)g << 1);
    }
    pf.mg[k] = g;
    if (!g && !t)                                       /* (0.6.15) silent: its voices end, the track costs nothing
                                                         * while muted (a MIDI mute: no new notes, trk_hush) */
        perf_hush_end(k);
}

/* (V10.7.59) FREEZE: nothing new sent into the reverb (its SIZE at the top: perf_begin), in and out over 2.9 ms */
static __attribute__((noinline)) void perf_frz(int32_t *sr, uint32_t n)
{
    uint32_t i;
    int32_t ft = (pf.act >> PF_FRZ) & 1u ? 32768 : 0;
    for (i = 0; i < n; i++) {
        pf.fz += clamp(ft - pf.fz, -SL_SLOPE, SL_SLOPE);
        sr[i] = mulq16(sr[i], (uint32_t)(32768 - pf.fz) << 1);
    }
}
/* before the buses: FREEZE on the reverb's send (codex/djfx: THROW, the dry mix into the sends, gone; the arguments
 * kept: fx.c's call as it was) */
static __attribute__((noinline)) void perf_pre(const int32_t *ml, const int32_t *mr, const int32_t *bl, const int32_t *br,
                                               int32_t *sd, int32_t *sr, uint32_t n)
{
    (void)ml; (void)mr; (void)bl; (void)br; (void)sd;
    if ((pf.act & PF_BIT(PF_FRZ)) || pf.fz) {       /* (V10.7.59, through a register: out of the RAM code's reach) */
        void (*f)(int32_t *, uint32_t) = perf_frz;
        FM1_OPAQUE(f);
        f(sr, n);
    }
}

/* x towards y by w (Q15, 32768 = y) */
static inline int32_t pf_mix(int32_t x, int32_t y, int32_t w)
{
    return w == 32768 ? y : x + mulq16(y - x, (uint32_t)w << 1);
}

/* the loop: frame f of it, both channels (Q15) */
static inline void pb_put(uint32_t f, int32_t l, int32_t r)
{
    int16_t *p = &sl_buf[0][0] + 2u * (f & (PB_FRAMES - 1u));
    p[0] = (int16_t)clamp(l, -32768, 32767);
    p[1] = (int16_t)clamp(r, -32768, 32767);
}
/* sample s of the frames recorded from 0 (n of them): between two frames on an odd one */
static inline void pb_at(uint32_t s, uint32_t n, int32_t *l, int32_t *r)
{
    uint32_t f = s >> 1 < n ? s >> 1 : n - 1u;    /* (an odd loop's last sample: the frame before) */
    const int16_t *p = &sl_buf[0][0] + 2u * (f & (PB_FRAMES - 1u));
    const int16_t *q;                               /* a frame is the mean of samples 2f, 2f + 1: sample s */
    if (pf.q > 1u) {                                /* (V10.59) 11 kHz: four samples a frame, linear between frames */
        int32_t fr = (int32_t)(s & 3u);
        f = s >> 2 < n ? s >> 2 : n - 1u;
        p = &sl_buf[0][0] + 2u * (f & (PB_FRAMES - 1u));
        q = f + 1u < n ? p + 2 : p;
        *l = 2 * (p[0] + (((q[0] - p[0]) * fr) >> 2));
        *r = 2 * (p[1] + (((q[1] - p[1]) * fr) >> 2));
        return;
    }
    if (s & 1u)                                     /* lies a quarter frame from it, towards f + 1 or f - 1 */
        q = f + 1u < n ? p + 2 : p;
    else
        q = f ? p - 2 : p;
    *l = (3 * p[0] + q[0]) >> 1;
    *r = (3 * p[1] + q[1]) >> 1;
}
/* REPEAT at sample rp of a loop of len, windowed at both ends */
static inline void pb_loop(uint32_t rp, uint32_t len, uint32_t n, int32_t *l, int32_t *r)
{
    uint32_t e = len - 1u - rp;
    pb_at(rp, n, l, r);
    if (rp < e)
        e = rp;
    if (e < (uint32_t)SL_RAMP) {
        *l = (*l * (int32_t)e) >> SL_RAMP_LOG2;
        *r = (*r * (int32_t)e) >> SL_RAMP_LOG2;
    }
}

/* record the pair into frame f (the mean, >> 1: headroom) */
static inline uint32_t pb_rec(uint32_t f, int32_t l, int32_t r)
{
    pf.hl += l;                                     /* (V10.59: 1 << q samples a frame, their mean >> 1) */
    pf.hr += r;
    if (++pf.odd < (1u << pf.q))
        return f;
    pf.odd = 0;
    pb_put(f, pf.hl >> (pf.q + 1u), pf.hr >> (pf.q + 1u));
    pf.hl = pf.hr = 0;
    return f + 1u;
}

/* (0.9.18's) the loop as a ring (GLITCH: frames recorded on and on) at the place s (Q16 of a 44.1 kHz sample),
 * between its two frames (linear): any speed, backwards too */
static __attribute__((noinline)) void pb_ring_f(uint32_t s, int32_t *l, int32_t *r)
{
    uint32_t f = s >> 17;
    int32_t fr = (int32_t)((s >> 2) & 0x7FFFu);
    const int16_t *p = &sl_buf[f & (PB_FRAMES - 1u)][0], *q = &sl_buf[(f + 1u) & (PB_FRAMES - 1u)][0];
    *l = 2 * (p[0] + (((q[0] - p[0]) * fr) >> 15));
    *r = 2 * (p[1] + (((q[1] - p[1]) * fr) >> 15));
}
/* a slice's place in its 2-bar cycle (and its variation) to 32 random bits */
static uint32_t semi_q16(int32_t st);              /* fx.c: 2^(st / 12), Q16 */

/* ------------------------------------------- REVERSE, TAPE STOP, PITCH, STRETCH --- */
static __attribute__((noinline)) int perf_rtp(int32_t l, int32_t r)
{
    uint32_t g0, t = pf.u.r.t, L = pf.u.r.len, g = 32768u;
    pf.wr = pb_rec(pf.wr, l, r);
    g0 = 2u * pf.wr + pf.odd;
    if (pf.mode == BM_REV) {
        uint32_t e;
        if (++t >= L) {
            t = 0;
            pf.u.r.s0 = g0;
            pf.u.r.k++;
        }
        pf.u.r.t = t;
        if (!pf.u.r.k)
            return 0;
        e = L - 1u - t < t ? L - 1u - t : t;
        if (e < (uint32_t)SL_RAMP)
            g = e << (15 - SL_RAMP_LOG2);
        pb_ring_f((pf.u.r.s0 - 4u - t) << 16, &pf.yl, &pf.yr);
    } else if (pf.mode == BM_TAPE) {
        uint32_t v = (uint32_t)pf.u.r.v;
        if (!t)
            pf.u.r.d = (g0 - 8u) << 16;
        if (t < L) {
            pf.u.r.t = ++t;
            pf.u.r.d += v >> 8;
            pf.u.r.v = (int32_t)(v > (1u << 24) / L && t < L ? v - (1u << 24) / L : 0u);
        }
        if (t < 16u)
            return 0;
        if (!v) {
            pf.yl = pf.yr = 0;
            return 1;
        }
        if (v < 1u << 22)
            g = v >> 7;
        pb_ring_f(pf.u.r.d, &pf.yl, &pf.yr);
    } else {
        int32_t dv;
        if (!(t & 31u)) {                           /* the speed, every 32 samples */
            uint32_t bar = 16u * (pf.P ? pf.P : 1u), x = (t << 8) / ((bar >> 8) | 1u), up;
            x = x < 65535u ? x : 65535u;
            up = 65536u + ((x * (43024u + ((22512u * x) >> 16))) >> 16);
            pf.u.r.v = (int32_t)(pf.u.r.k ? 0xFFFFFFFFu / up : up);
        }
        pf.u.r.t = t < 0xFFFFFF00u ? t + 1u : t;
        dv = 65536 - pf.u.r.v;
        pf.u.r.d += (uint32_t)dv;
        if (pf.u.r.xn) {
            pf.u.r.xd += (uint32_t)dv;
            pf.u.r.xn--;
        } else if (pf.u.r.d < PT_LO << 16 || pf.u.r.d > (PT_LO + PT_G) << 16) {
            pf.u.r.xd = pf.u.r.d;
            pf.u.r.d = dv < 0 ? pf.u.r.d + (PT_G << 16) : pf.u.r.d - (PT_G << 16);
            pf.u.r.xn = PT_X;
        }
        if (t < (pf.u.r.d >> 16) + 16u)            /* (not recorded yet) */
            return 0;
        pb_ring_f((g0 << 16) - pf.u.r.d, &pf.yl, &pf.yr);
        if (pf.u.r.xn) {
            int32_t ol, orr, k = (int32_t)pf.u.r.xn;
            pb_ring_f((g0 << 16) - pf.u.r.xd, &ol, &orr);
            pf.yl += ((ol - pf.yl) * k) >> 8;
            pf.yr += ((orr - pf.yr) * k) >> 8;
        }
        return 1;
    }
    pf.yl = mulq16(pf.yl, g << 1);
    pf.yr = mulq16(pf.yr, g << 1);
    return 1;
}

static __attribute__((noinline)) void perf_buf_done(void)
{
    if (pf.next != PF_N) {
        perf_buf_start(pf.next);
    } else {
        pf.mode = BM_NONE;
        if (sl_lent) {
            sl_lent = 0;
            perf_drop_slicer();
        }
    }
}

/* the buffer effect on one sample: the share pf.w of what it plays, the rest live (snd2: out of perf_block's loop, as
 * 0.9.18's: the RAM code's room) */
static __attribute__((noinline)) void perf_buf(int32_t *pl, int32_t *pr)
{
    int32_t l = *pl, r = *pr, yl = 0, yr = 0, on = 0;
    if (pf.mode == BM_LOOP) {
        if (!pf.state) {
            pf.wr = pb_rec(pf.wr, l, r);
            if (++pf.rp >= pf.len) {                /* (rp: samples recorded) */
                pf.state = 1;
                pf.rp = 0;
            }
        } else {
            pb_loop(pf.rp, pf.len, pf.wr, &yl, &yr);
            if (pf.xn) {                            /* the loop it switched from, fading out */
                int32_t ol, orr, g = (int32_t)pf.xn;
                pb_loop(pf.xrp, pf.xlen, pf.wr, &ol, &orr);
                yl += (ol * g) >> SL_RAMP_LOG2;
                yr += (orr * g) >> SL_RAMP_LOG2;
                pf.xn--;
                if (++pf.xrp >= pf.xlen)
                    pf.xrp = 0;
            }
            if (++pf.rp >= pf.len)
                pf.rp = 0;
            on = 1;
        }
    } else if ((on = perf_rtp(l, r)) != 0) {        /* (V10.7.36) REVERSE, TAPE STOP, PITCH; (V10.7.59) STRETCH */
        yl = pf.yl;
        yr = pf.yr;
    }
    pf.tw = on && pf.src != PF_N ? 32768 - perf_k[3] * 327 : 0;
    pf.w += clamp(pf.tw - pf.w, -SL_SLOPE, SL_SLOPE);
    if (pf.w) {
        *pl = pf_mix(l, yl, pf.w);
        *pr = pf_mix(r, yr, pf.w);
    } else if (pf.src == PF_N) {                    /* faded out: the next one, or the buffer back */
        perf_buf_done();
    }
}

static __attribute__((noinline)) void perf_switch(uint32_t a) { perf_buf_select(perf_pick(a)); }

/* after the master level: the buffer effect on l / r (stereo, Q15) */
static __attribute__((noinline)) void perf_block(int32_t *bl, int32_t *br, uint32_t n)
{
    uint32_t i, a = pf.act0;
    if (pf.split)
        perf_switch(a);
    for (i = 0; i < n; i++) {
        int32_t l = bl[i], r = br[i];
        if (i == pf.split) {
            a = pf.act;
            perf_switch(a);
        }
        if (pf.mode != BM_NONE)
            perf_buf(&l, &r);
        bl[i] = l;
        br[i] = r;
    }
    pf.busy = pf.act || pf.mode != BM_NONE || pf.w || pf.fz || pf.mute;
}
