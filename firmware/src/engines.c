/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* Engine table (order = PRESETS browsing order and the engine numbers of the editor protocol), the
 * factory patterns (SEQ > PATTERNS) and the parts' sounds at power-on. */
#include "dsp.c"
/* (JIANT EAR) no synthesis engine: every track plays samples. The engines of JIANT FM (ANALOG, PHASE, MATH, VOICE,
 * WHEEL, STRING, WAVE, DRUM-X, WEST, FM6, ADD, ANIMAL, INPUT) are gone; their numbers stay reserved (the stores name
 * engines by index and the table is append-only) and a sound of theirs that arrives -- a project of JIANT FM, a user
 * preset, the editor -- plays as SAMPLER (eng_live). EAR's four (docs/JIANT-EAR.es.md) take numbers their kind had:
 * SAMPLER 4 (SAMPLE's), GRAIN 8 (GRAIN's), DRUM-S 10 (DRUM-X's: the kit's pages and grid, kit.c), EXT 15 (INPUT's). They
 * play smp.c's slots; ear.c is what they share. */
#include "kit.c"                /* (EAR) the kit's sequencer side: lanes, grid, mutes (DRUM-S's) */
#include "bus.c"                /* (EAR) the parts' shared chain: FILTER types, sides, the input block */
#include "smp.c"                /* (EAR) the sample store: the slots, the codec, the live ring */
#include "ear.c"                /* (EAR) what the four engines share */
#include "eng_sample.c"
#include "eng_drums.c"
#include "eng_grain.c"
#include "eng_ext.c"
#include "ear_spec.c"           /* (EAR) a slot's spectrum for the pages (the shaping's picture) */

static const engine_t ENG_RADIO;                       /* (beta78: eng_radio.c, after seq.c: the tempo, the clock) */
static void eng_gone_note_on(struct track *t, voice_t *v) { (void)t; (void)v; }
static void eng_gone_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    (void)t; (void)v; (void)out; (void)n; (void)m;
}
static const engine_t ENG_GONE = {
    .name = "-",
    .page_title = {"-", "-"},
    .edit = {
        {"-", F_INT, 0, 127, 0, 0}, {"-", F_INT, 0, 127, 0, 0}, {"-", F_INT, 0, 127, 0, 0},
        {"-", F_INT, 0, 127, 0, 0}, {"-", F_INT, 0, 127, 0, 0}, {"-", F_INT, 0, 127, 0, 0},
        {"-", F_INT, 0, 127, 0, 0}, {"-", F_INT, 0, 127, 0, 0},
    },
    .note_on = eng_gone_note_on,
    .render = eng_gone_render,
    .knob = {P_E0, P_E1, P_E2, P_E3},
};
#define ENGI_PHYS_TO ENGI_SAMPLE  /* the engine a retired engine's sound plays as */

/* the editor protocol, user presets and projects store these indices: append, never reorder */
static const engine_t *const ENGINES[NENGINES] = {
    &ENG_GONE, &ENG_GONE, &ENG_GONE, &ENG_GONE,
    &ENG_SAMPLE,                 /* 4 (ENGI_SAMPLE): SAMPLER */
    &ENG_GONE, &ENG_GONE, &ENG_GONE,
    &ENG_GRAIN,                  /* 8 (ENGI_GRAIN) */
    &ENG_GONE,
    &ENG_DRUM,                   /* 10 (ENGI_DRUM): DRUM-S */
    &ENG_GONE,
    &ENG_RADIO,                  /* 12 (ENGI_RADIO, beta78) */
    &ENG_GONE, &ENG_GONE,
    &ENG_EXT,                    /* 15 (ENGI_INPUT): EXT */
};

/* cold voice weights for admission and core assignment, until the part has a measured render time */
static inline uint32_t eng_voice_weight(const engine_t *e) { (void)e; return 2u; }

/* a track's engine number as an index (the audio paths: a compare, cheaper than % NENGINES; a bad number: 0) */
static inline uint32_t eng_idx(uint32_t e) { return e < NENGINES ? e : 0u; }

/* the order the engines are shown in (PRESETS, the EDIT layer's keys, the editor's list) and PROGRAM CHANGE's */
static const uint8_t ENGINE_ORDER[NENG_SHOWN] = {ENGI_DRUM, ENGI_SAMPLE, ENGI_GRAIN, ENGI_INPUT, ENGI_RADIO};
static const uint8_t ENGINE_PC_ORDER[NENG_SHOWN] = {ENGI_DRUM, ENGI_SAMPLE, ENGI_GRAIN, ENGI_INPUT, ENGI_RADIO};

/* the engines one can pick, in ENGINE_ORDER: eng_ok(e), the n-th of them eng_vis(n), e's place among them eng_rank(e),
 * the next / previous one eng_step(e, dir) (wraps) */
static int eng_ok(uint32_t e) { return e < NENGINES && !eng_gone(e); }
/* the engine a stored engine number plays on: its own if EAR has it, else SAMPLER */
static uint32_t eng_live(uint32_t e) { return eng_ok(e) ? e : ENGI_SAMPLE; }
static uint32_t eng_vis(uint32_t n) { return ENGINE_ORDER[n % NENG_SHOWN]; }
static uint32_t eng_rank(uint32_t e)
{
    uint32_t n;
    e = eng_live(e);                             /* (DIGITAL: FM6, PHYS: ANALOG) */
    for (n = 0; n < NENG_SHOWN && ENGINE_ORDER[n] != e; n++)
        ;
    return n < NENG_SHOWN ? n : 0u;
}
static uint32_t eng_step(uint32_t e, int32_t dir)
{
    return eng_vis((eng_rank(e % NENGINES) + (dir > 0 ? 1u : NENG_SHOWN - 1u)) % NENG_SHOWN);
}

/* factory sequence patterns: SEQ > PATTERNS loads one into the selected track (ui.c pat_load); a preset
 * only suggests one with PAT(n), loading a sound never touches the steps. Absolute notes, loaded as they
 * are (DRUM plays them as GM drums, SLICE as slices; SCL TRANS and OCT transpose): 0 = rest;
 * flags 1 = accent, 2 = slide, 4 = tie (holds the previous note). Names: at most 8 characters */
#define T_ 4
static const struct {
    const char *name;
    uint8_t note[16], flags[16];
} PATTERNS[] = {
    {"ACID", {45, 45, 57, 45, 0, 48, 45, 55, 45, 0, 57, 52, 45, 48, 0, 50},          /* 1 */
     {1, 0, 2, 0, 0, 0, 1, 2, 0, 0, 1, 0, 0, 2, 0, 1}},
    {"OFFBEAT", {0, 36, 0, 36, 0, 36, 0, 48, 0, 36, 0, 36, 0, 39, 0, 43},          /* 2 bass */
     {0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0}},
    {"MELODY", {60, 0, 67, 0, 72, 67, 0, 64, 62, 0, 69, 0, 74, 69, 0, 67},         /* 3 pluck */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    {"LEAD", {72, 0, 0, 74, 0, 0, 76, 0, 79, 0, 76, 0, 74, 0, 0, 0},               /* 4 */
     {1, T_, 0, 2, T_, 0, 0, 0, 1, 0, 2, 0, 0, T_, T_, 0}},
    {"PAD", {60, 0, 0, 0, 0, 0, 0, 0, 57, 0, 0, 0, 55, 0, 0, 0},                   /* 5 long notes */
     {0, T_, T_, T_, T_, T_, T_, 0, 0, T_, T_, 0, 0, T_, T_, 0}},
    {"KEYS", {0, 0, 60, 0, 0, 63, 0, 0, 0, 0, 60, 0, 0, 65, 0, 63},                /* 6 offbeat stabs */
     {0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0}},
    {"BELL", {72, 0, 0, 79, 0, 0, 84, 0, 0, 0, 76, 0, 0, 0, 0, 0},                 /* 7 sparse */
     {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"SUB", {36, 0, 0, 0, 0, 0, 0, 36, 0, 0, 34, 0, 0, 0, 0, 0},                   /* 8 low, held */
     {1, T_, T_, T_, 0, 0, 0, 0, 0, 0, 0, T_, T_, T_, 0, 0}},
    /* SLICE (eng_slice.c): note = C4 + slice */
    {"CHOP", {60, 61, 62, 67, 64, 65, 60, 69, 68, 70, 62, 67, 72, 72, 74, 64},     /* 9 16 slices re-ordered */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"STUTTER", {60, 60, 61, 61, 62, 0, 63, 63, 64, 65, 65, 0, 66, 66, 66, 67},    /* 10 8 slices, repeats */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"SLICES", {60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75},   /* 11 in order */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* DRUM (General MIDI: 36 kick, 38 snare, 42 closed / 46 open hi-hat) */
    {"BEAT", {36, 42, 42, 42, 38, 42, 36, 42, 36, 42, 42, 36, 38, 42, 46, 42},     /* 12 */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* 16ths up a C minor arpeggio, twice: the line the ARP presets (RAVE, ARP 8BIT, ARP LEAD) suggest
     * now that the arpeggiator is the track's and a preset no longer switches it on */
    {"ARP", {48, 51, 55, 60, 63, 67, 72, 75, 48, 51, 55, 60, 63, 67, 72, 75},       /* 13 */
     {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0}},
    /* (V10.34) boom bap (HIP HOP's): the kick on 1, the "and" of 2 and 3's second 16th, the snare on 2 and 4 */
    {"BOOM BAP", {36, 0, 42, 0, 38, 0, 42, 36, 0, 36, 42, 0, 38, 0, 42, 46},     /* 14 */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0}},
};
#undef T_
#define NPATTERNS (sizeof PATTERNS / sizeof PATTERNS[0])

/* the parts at power-on, INIT SYSTEM and NEW PROJECT (engine, preset, PATTERNS[n - 1] in the sequencer, 0 = empty):
 * (JIANT EAR) a kit with its beat, a sampled bass, keys, a granular pad, a chop, the outside world. TRK_OLD: what an old
 * project's tracks it had no room for load as (project.c) */
static const uint8_t TRK_DEF[NPART][3] = {{ENGI_DRUM, 0, 0}, {ENGI_SAMPLE, 3, 0}, {ENGI_SAMPLE, 0, 0},   /* (the owner: "cada vez que abro ... un loop ya hecho, molesto": the sounds, no patterns) */
                                          {ENGI_GRAIN, 0, 0}, {ENGI_SAMPLE, 5, 0}, {ENGI_INPUT, 0, 0}};
static const uint8_t TRK_OLD[NPART][3] = {{ENGI_SAMPLE, 0, 0}, {ENGI_SAMPLE, 0, 0}, {ENGI_SAMPLE, 0, 0},
                                          {ENGI_SAMPLE, 0, 0}, {ENGI_SAMPLE, 0, 0}, {ENGI_SAMPLE, 0, 0}};
static uint32_t trk_old_engine(uint32_t i) { return TRK_OLD[i % NPART][0]; }
static uint32_t trk_def_engine(uint32_t i) { return TRK_DEF[i % NPART][0]; }
