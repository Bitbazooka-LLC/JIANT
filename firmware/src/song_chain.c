/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * JIANT (FELUCCA TONIC): the song's rows and scenes after SLOOP 2.4.1's arranger (isod89/sloop-fm1, GPL-3.0), on
 * Felucca's sequencer. (JIANT EAR) rebuilt light: a song is one project, its rows only say how it plays. */
/* THE LIGHT SONG (JIANT EAR, docs/JIANT-EAR.es.md 0.3).
 *
 * A song is ONE project (its sounds, every track's 64 steps, the motion, the globals) and up to CHAIN_ROWS rows. The
 * project's four PARTS A..D are its tracks' four pages of 16 steps (the step editor's pages): a track playing part B
 * plays its steps 17..32 round and round; a track whose LEN does not reach that page plays its whole pattern (a short
 * loop goes on under every part). PART_ALL: the whole pattern, as edited.
 *
 *   a row        a part (A..D, ALL) and its bars (1..CHAIN_BARS); per track (ARRANGE 2): another part, a variation
 *                (VAR: MUTE, THIN, FILL, HALF, REV, SHIFT, OCT+, OCT-, VAR 1..4: song_play.c row_vary) and a SLOT
 *                (the sample, DRUM-S's kit: the engine's EDIT 1 first knob for the row; 0 the track's own); its scene
 *                (the mutes, DRUM's groups, the macros, the punch-in effects as stored)
 *   the song     PLAY on SONG plays the rows from the top; each row goes in on the bar line, every track from its
 *                step 0; at the end (END: STOP, x2..x8, LOOP) the music is back as it was
 *   live         (the song layer) a part asked for while playing goes in on the next bar (stopped: at once), every
 *                track on its page of that part; ALL (the part playing asked again) the whole patterns back
 *
 * Nothing is copied whole: the tracks' steps as edited are kept in song_base (NOINIT, once the four project slots'),
 * and what plays is their window of the part, varied (song_play.c part_apply, in the ISR on the bar line, nothing
 * staged). An edit while a part plays plain (no VAR) goes back into its page when the part changes or the song ends;
 * a varied part's edits are the variation's, let go. Saving takes song_base (song_main.c song_base_into). The motion's
 * steps are the playhead's (a part plays its page's steps at 1..16: the automation of steps 1..16 with them).
 * Each song is one flash object (storage.c: songs 1..4 the four project slots' objects, 5..8 OBJ_SONG1..+3) and
 * its rows, scenes, parts, variations and slots in the index (OBJ_SONGIDX).
 *
 * This file: the state and the rows; song_play.c (included at the end of seq.c): the ISR's part; song_main.c
 * (included by project.c): the main loop's. */
static chain_config_t chain_config;           /* the current song's rows */
#define dice_secs (chain_config.rsv[1])       /* (no generator in EAR: always 0, kept in the rows' layout) */
#define NSONG 8u                              /* (JIANT EAR) songs, one object each (storage.c) */
#define NSONG_IDX 8u
#define SONG_MODE_TAG 0xA0u                    /* chain.rsv[2]: saved LOOP/SONG mode, old files have zero */
#define SONG_MAGIC 0x474E4F53u                /* "SONG" */
#define PART_ALL 4u                           /* a row's or a track's part: the whole pattern */
#define PART_STEPS 16u                        /* a part: a page of the step editor */
/* (JIANT) a row's scene: when the row goes in the tracks' mutes, DRUM's group mutes, the macros and the punch-in MIDI
 * effects become what was stored; they stay through the rows after it that have none. Stored by KNOB 4 on SONG */
typedef struct {
    uint8_t on;                               /* bit 0 = the row has one; (JIANT 0.6) bits 1, 2: T5, T6 muted */
    uint8_t mute;                             /* bits 0..3 T1..T4 muted, 4..7 DRUM's groups (DXG_*) */
    uint16_t pfx;                             /* the punch-in MIDI effects held: bit k = PF_OCTD + k */
    uint8_t mac[4];                           /* M1..M4 (mod.c macro_v) */
} scene_t;
typedef struct {                              /* the song index (flash: OBJ_SONGIDX) */
    uint32_t magic;
    uint8_t version, cur, rsv[2];
    chain_config_t rows[NSONG_IDX];           /* each song's rows (the current one's: chain_config, kept here) */
    scene_t scene[NSONG_IDX][CHAIN_ROWS];     /* their scenes */
    uint32_t tsrc[NSONG_IDX][CHAIN_ROWS];     /* each track's part in the row: 3 bits a track, 0 the row's, 1..5 A..D ALL */
    uint32_t tvar[NSONG_IDX][CHAIN_ROWS];     /* each track's variation in the row: 4 bits a track, RV_* (0 none) */
    uint8_t tslot[NSONG_IDX][CHAIN_ROWS][NTRK];   /* (version 5, JIANT EAR) each track's SLOT in the row: 0 its own, 1 + v */
} song_index_t;
#define SONG_IDX_V 5u
/* a row's variation of a track (ARRANGE 2's VAR): what its steps become while the row plays (song_play.c row_vary),
 * MUTE the track silent for the row */
enum { RV_NONE, RV_MUTE, RV_THIN, RV_FILL, RV_HALF, RV_REV, RV_SHIFT, RV_OCTU, RV_OCTD, RV_MUT1, RV_N = RV_MUT1 + 4 };
static const char RV_NAME[] =   /* (V10.8.69: packed, str_nth) */
    "--\0" "MUTE\0" "THIN\0" "FILL\0" "HALF\0" "REV\0" "SHIFT\0" "OCT+\0" "OCT-\0" "VAR 1\0" "VAR 2\0"
    "VAR 3\0" "VAR 4";
static const char PART_NAME[] = "A\0" "B\0" "C\0" "D\0" "ALL";   /* (str_nth: a part's name) */
static void song_idx_touch(void);             /* song_main.c: the index changed, into flash soon */
/* the state now as a scene (main loop: KNOB 4 on SONG) */
static void scene_capture(scene_t *s)
{
    uint32_t i, m = dx_mute & DXG_ALL, on = 1u;
    m <<= 4;
    for (i = 0; i < NTRK; i++)
        if (trk[i].p[P_MUTE]) {
            if (i < 4u) m |= 1u << i;
            else on |= 1u << (i - 3u);
        }
    s->on = (uint8_t)on;
    s->mute = (uint8_t)m;
    s->pfx = (uint16_t)((((perf_held | perf_latched) & PF_MIDI) >> PF_OCTD) | (scene_pfx >> PF_OCTD));
    memcpy(s->mac, macro_v, sizeof s->mac);
}
static song_index_t song_idx;
static uint8_t song_cur;                      /* the song open (0..NSONG - 1) */
static uint8_t song_draft;                    /* the music is no saved song's (GEN, CLEAR): SAVE says where it goes */
/* track k of the current song's row r: the part it plays (the row's own unless ARRANGE 2 gave it another) */
static uint32_t row_src(uint32_t r, uint32_t k, uint32_t s)
{
    uint32_t v = r < CHAIN_ROWS ? song_idx.tsrc[song_cur][r] >> (3u * k) & 7u : 0u;
    return v && v <= PART_ALL + 1u ? v - 1u : s % (PART_ALL + 1u);
}
static uint32_t row_var(uint32_t r, uint32_t k)
{
    return r < CHAIN_ROWS ? song_idx.tvar[song_cur][r] >> (4u * k) & 15u : 0u;
}
static uint32_t row_slot(uint32_t r, uint32_t k)    /* 0 the track's own, else 1 + its EDIT 1 first value */
{
    return r < CHAIN_ROWS && k < NTRK ? song_idx.tslot[song_cur][r][k] : 0u;
}
/* the tracks as edited while a part or a song plays (song_play.c): NOINIT, set up when one begins */
static struct {
    step_t step[NTRK][NSTEP];
    int16_t slen[NTRK], e0[NTRK];             /* LEN, EDIT 1's first value (SLOT, KIT) */
    uint8_t mute[NTRK];
    uint8_t part[NTRK], var[NTRK], ovr[NTRK]; /* what plays: the part, its variation, a row's SLOT over e0 */
    uint16_t dxm;                             /* DRUM's group mutes */
    volatile uint8_t on;                      /* 1: the tracks play their parts, song_base is the music */
} song_base __attribute__((section(".noinit")));
static step_t song_vtmp[NSTEP] __attribute__((section(".lowbuf")));   /* (row_vary's copy, the ISR's) */
static struct {
    chain_config_t config;
    volatile uint8_t armed, running, row, remaining;   /* remaining: the bars of the row still to play */
    volatile uint8_t ended;           /* ISR: the song ended or stopped (song_poll brings the music back) */
    volatile uint8_t fin;             /* ISR: the song played to its END (not a STOP) */
    volatile uint8_t applied;         /* ISR: a row or a part went in (song_poll: the screen) */
    volatile uint8_t armed_bar;       /* the song from row `row0` on the next bar (chain_goto while playing) */
    volatile uint8_t pass;            /* the song's times through so far (its END) */
    uint8_t row0;                     /* the row it starts from */
    uint8_t scn;                      /* the row whose scene is in effect + 1 (0: none since the song began) */
    uint8_t rec;
    uint32_t carry;                   /* samples past the bar line at the end of the block: the first step's */
    uint32_t bar_pos;                 /* samples into the bar (while playing) */
    uint8_t hold;                     /* TIMELINE's PLAY: the row round and round (PLAY again: the song goes on) */
} chain;
/* PARTS / TIMELINE: each part's tracks that play (steps, not muted: bit k) (song_main.c part_scan) */
static union { uint8_t b[4]; uint32_t w; } part_play;
static struct {
    volatile int8_t req;              /* a part asked for (0..3, PART_ALL), in on the next bar; -1 none */
    volatile int8_t cur;              /* the part playing (0..3); -1 the whole patterns */
    uint8_t mode;                     /* 1 SONG: PLAY plays the song; 0 LOOP */
} live = {.req = -1, .cur = -1};

static void song_mode_restore(void)
{
    /* (V10.9.29c, the owner: "LOOP por defecto") a project opens in LOOP, whatever it was saved in: PLAY loops the part,
     * SONG only when picked (SAVE + D5, PARTS' KNOB 4). The mode is still saved (chain_config.rsv[2]: older firmware
     * reads it as before) */
    live.mode = 0;
}

static void chain_start(void);                   /* song_play.c (end of seq.c) */
static void chain_stop(void);
static void chain_tick(uint32_t n);
static uint32_t step_samples(const track_t *t, uint32_t period, uint32_t idx);   /* seq.c (motion.c uses it) */

static void chain_defaults(chain_config_t *c)
{
    uint32_t i;
    memset(c, 0, sizeof *c);
    for (i = 0; i < CHAIN_ROWS; i++)
        c->row[i].bars = 1;
}
/* (0.6.22) a song's END (rsv[0]): 0 it stops after once, 2..8 it plays that many times, SONG_FOREVER round and round */
#define SONG_END(c) ((c)->rsv[0])
#define SONG_FOREVER 255u
static uint32_t song_end_step(uint32_t v, int32_t d)   /* ARRANGE's END: STOP x2 .. x8 LOOP */
{
    uint32_t i = v == SONG_FOREVER ? 8u : v >= 2u && v <= 8u ? v - 1u : 0u;   /* 0 STOP, 1..7 x2..x8, 8 LOOP */
    i = (uint32_t)clamp((int32_t)i + d, 0, 8);
    return i == 8u ? SONG_FOREVER : i ? i + 1u : 0u;
}
static int chain_valid(const chain_config_t *c)
{
    uint32_t i;
    if (c->count > CHAIN_ROWS)
        return 0;
    for (i = 0; i < c->count; i++)
        if (c->row[i].slot > PART_ALL || !c->row[i].bars || c->row[i].bars > CHAIN_BARS)
            return 0;
    return 1;
}
static inline __attribute__((always_inline)) const step_t *seq_steps(const track_t *t) { return t->step; }
