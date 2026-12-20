/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* Parameter descriptors, formatting and the page table. */
/* (V10.8.70) the enum lists of these parameters packed one after another, each name 0-terminated (str_nth: desc_nm),
 * for the flash (a pointer each saved); PNB + the list's byte offset in place of the list, its count _N */
static const char PNB[] =
    /* N_CLEN */ "OFF\0" "1\0" "2\0" "3\0" "4\0" "5\0" "6\0" "7\0" "8\0" "9\0" "10\0" "11\0" "12\0" "13\0" "14\0" "15\0" "16\0" "17\0" "18\0" "19\0" "20\0" "21\0" "22\0" "23\0" "24\0" "25\0" "26\0" "27\0" "28\0" "29\0" "30\0" "31\0" "32\0" "33\0" "34\0" "35\0" "36\0" "37\0" "38\0" "39\0" "40\0" "41\0" "42\0" "43\0" "44\0" "45\0" "46\0" "47\0" "48\0" "49\0" "50\0" "51\0" "52\0" "53\0" "54\0" "55\0" "56\0" "57\0" "58\0" "59\0" "60\0" "61\0" "62\0" "63\0" "64\0" "\0"
    /* N_HPROG */ "OFF\0" "PEDAL\0" "I-bVII\0" "I-VI\0" "I-IV\0" "I-V\0" "I-II\0" "I-III\0" "IV-I\0" "AXIS\0" "TRANCE\0" "MINOR 4\0" "ANDALUZ\0" "EPIC\0" "50S\0" "CADENCE\0" "DEEP\0" "DEEP VI\0" "II-V-I\0" "SUS\0" "POP\0" "PHRYGIAN\0" "ELECTRO\0" "DREAM\0" "DREAM 2\0" "TURN\0" "STAB\0" "NEO SOUL\0" "NEOSOUL2\0" "JAZZ 2\0" "JAZZ 3\0" "IDM 1\0" "IDM 2\0" "LYDIAN\0" "PROG\0"
    /* N_DRTIM */ "=L\0" "x1/2\0" "x2/3\0" "x3/4\0" "x4/3\0" "x3/2\0" "x2\0"
    /* N_HSKIP */ "NONE\0" "T1\0" "T2\0" "T3\0" "T4\0" "T5\0" "T6\0"
    /* N_HLEN */ "1/4\0" "1/2\0" "1 BAR\0" "2 BARS\0" "4 BARS\0"
    /* N_QUANT */ "OFF\0" "SNAP\0" "WHITE\0" "SEQ\0"
    /* N_VOICE */ "POLY\0" "MONO\0" "LEG\0" "UNI\0"
    /* N_GLMODE */ "RATE\0" "TIME\0"
    /* N_PRIO */ "LAST\0" "LOW\0" "HIGH\0"
    /* N_ALLOC */ "ROT\0" "REUSE\0"
    /* N_ORDER */ "NOTE\0" "PLAY\0"
    /* N_CLOCK */ "INT\0" "USB+BT\0" "TRS\0"
    /* N_MIDI_INPUT */ "USB\0" "TRS\0"
    /* N_ROUTE */ "CH1-6\0" "SEL\0"
    /* N_GO */ "--\0" "GO\0"
    /* N_SLCR */ "OFF\0" "GATE\0" "STUT\0"
    /* N_SLDIV */ "1/8\0" "1/16\0" "1/32\0" "8T\0" "16T\0" "32T\0"
    /* N_SLPQ */ "CHR\0" "SCL\0"
    /* N_APSYNC */ "FREE\0" "BEAT\0"
    /* N_APDIV */ "4BAR\0" "2BAR\0" "1BAR\0" "1/2\0" "1/4\0" "1/8\0" "1/16\0" "1/32\0"
    /* N_PFXRES */ "1/8\0" "1/16\0" "1/32\0"
    /* N_TRKS */ "4\0" "6\0"
    /* N_LMODE */ "TRIG\0" "FREE\0"
    /* N_MXM */ "M1\0" "M2\0" "M3\0" "M4\0"
    /* N_VPAL */ "MIXED\0" "THERMAL\0" "ORG/BLUE\0" "GRN/RED\0" "AMBER\0" "MONO\0"
    /* N_RFOLW */ "OFF\0" "T1\0" "T2\0" "T3\0" "T4\0" "T5\0" "T6\0"
    /* N_MSRC */ "OFF\0" "LFO\0" "ENV\0" "VEL\0" "KEY\0" "RAND\0" "MODW\0" "AT\0" "EXPR\0" "M1\0" "M2\0" "M3\0" "M4\0" "MSEQ\0" "NOISE\0" "PROX\0" "ENV2\0" "IN ENV\0" "T1 ENV\0" "T2 ENV\0" "T3 ENV\0" "T4 ENV\0" "T5 ENV\0" "T6 ENV\0" "OCT+\0" "OCT-\0" "RAMP\0"
    /* N_MDST */ "OFF\0" "PITCH\0" "CUT\0" "SHP\0" "AMP\0" "PAN\0" "DIST\0" "CHO\0" "DLY\0" "REV\0" "L.RATE\0" "L.PIT\0" "E1\0" "E2\0" "E3\0" "E4\0" "E5\0" "E6\0" "E7\0" "E8\0" "CLIP\0" "PNCH\0" "D.TIM\0" "D.FB\0" "D.TON\0" "D.MIX\0" "R.SIZ\0" "R.DMP\0" "C.RAT\0" "C.DEP\0" "F.CUT\0" "LEVEL\0" "M1\0" "M2\0" "M3\0" "M4\0"
    /* N_CHRD */ "OFF\0" "TRIAD\0" "7TH\0" "ADD9\0" "SUS2\0" "SUS4\0" "MAJ\0" "MIN\0" "7\0" "MAJ7\0" "MIN7\0" "POWER\0" "POP\0" "JAZZ\0" "SOUL\0" "DREAM\0" "QUART\0" "\0"
    /* N_DTYPE (V10.8.72: BYTE's formulas appended) */ "SOFT\0" "HARD\0" "FOLD\0" "CRUSH\0" "RECT\0" "AMP\0" "RING\0" "STEPS\0" "XOR\0" "WOB\0" "SFOLD\0" "SAT\0"
    /* N_LWAVE6 (N_LWAVE its first five; V10.8.74) */ "SIN\0" "TRI\0" "SAW\0" "SQR\0" "S&H\0" "DRIFT\0"
    /* N_FTYPE (V10.8.74) */ "LP\0" "HP\0" "BP\0" "COMB\0" "COMB-\0"
    /* N_RTYPE (V10.8.74; JIANT EAR: SPACE, ROOM renamed, the one model; the rest unreachable, the length kept) */ "SPACE\0" "SPRNG\0" "SHIMR\0" "RESO\0" "CLOUD\0"
    /* N_DTIME (last: its length the delay line's) */ "1/4\0" "1/8\0" "1/16\0" "1/32\0" "8T\0" "16T\0" "1/2\0" "1/1\0" "2BAR\0" "4BAR\0" "5ms\0" "6ms\0" "7ms\0" "8ms\0" "9ms\0" "10ms\0" "11ms\0" "12ms\0" "13ms\0" "15ms\0" "17ms\0" "19ms\0" "21ms\0" "24ms\0" "27ms\0" "31ms\0" "35ms\0" "39ms\0" "44ms\0" "50ms\0" "56ms\0" "64ms\0" "72ms\0" "81ms\0" "91ms\0" "103ms\0" "116ms\0" "131ms\0" "148ms\0" "167ms\0" "189ms\0" "213ms\0" "241ms\0" "272ms\0" "307ms\0" "346ms\0" "391ms\0" "441ms\0" "498ms\0" "562ms\0" "634ms\0" "716ms\0" "808ms\0" "912ms\0" "1.03s\0" "1.16s\0" "1.31s\0" "1.48s\0"
                                      /* (0.8.4) past the line at the full rate (fx.c dly_lo): half rate to 2.97 s, then a quarter */
                                      "1.67s\0" "1.89s\0" "2.13s\0" "2.40s\0" "2.71s\0"
#if DLY_LEN >= 65536u
                                       "3.06s\0" "3.45s\0" "3.90s\0" "4.40s\0" "4.97s\0" "5.61s\0" "5.90s\0"
#else
                                       "2.95s\0"
#endif
                                       "1/8D\0" "1/16D\0" "1/4D\0"   /* (V10.8) dotted, appended (the values before mean what
                                                         * they did); DTIME_ORDER puts them by their divisions */
    ;
#define N_CLEN ((const char *const *)(PNB + 0))
#define N_CLEN_N 66u
#define N_HPROG ((const char *const *)(PNB + 188))
#define N_HPROG_N 35u
#define N_DRTIM ((const char *const *)(PNB + 405))
#define N_DRTIM_N 7u
#define N_HSKIP ((const char *const *)(PNB + 436))
#define N_HSKIP_N 7u
#define N_HLEN ((const char *const *)(PNB + 459))
#define N_HLEN_N 5u
#define N_QUANT ((const char *const *)(PNB + 487))
#define N_QUANT_N 4u
#define N_VOICE ((const char *const *)(PNB + 506))
#define N_VOICE_N 4u
#define N_GLMODE ((const char *const *)(PNB + 524))
#define N_GLMODE_N 2u
#define N_PRIO ((const char *const *)(PNB + 534))
#define N_PRIO_N 3u
#define N_ALLOC ((const char *const *)(PNB + 548))
#define N_ALLOC_N 2u
#define N_ORDER ((const char *const *)(PNB + 558))
#define N_ORDER_N 2u
#define N_CLOCK ((const char *const *)(PNB + 568))
#define N_CLOCK_N 3u
#define N_MIDI_INPUT ((const char *const *)(PNB + 583))
#define N_MIDI_INPUT_N 2u
#define N_ROUTE ((const char *const *)(PNB + 591))
#define N_ROUTE_N 2u
#define N_GO ((const char *const *)(PNB + 601))
#define N_GO_N 2u
#define N_SLCR ((const char *const *)(PNB + 607))
#define N_SLCR_N 3u
#define N_SLDIV ((const char *const *)(PNB + 621))
#define N_SLDIV_N 6u
#define N_SLPQ ((const char *const *)(PNB + 646))
#define N_SLPQ_N 2u
#define N_APSYNC ((const char *const *)(PNB + 654))
#define N_APSYNC_N 2u
#define N_APDIV ((const char *const *)(PNB + 664))
#define N_APDIV_N 8u
#define N_PFXRES ((const char *const *)(PNB + 701))
#define N_PFXRES_N 3u
#define N_TRKS ((const char *const *)(PNB + 715))
#define N_TRKS_N 2u
#define N_LMODE ((const char *const *)(PNB + 719))
#define N_LMODE_N 2u
#define N_MXM ((const char *const *)(PNB + 729))
#define N_MXM_N 4u
#define N_VPAL ((const char *const *)(PNB + 741))
#define N_VPAL_N 6u
#define N_RFOLW ((const char *const *)(PNB + 783))
#define N_RFOLW_N 7u
#define N_MSRC ((const char *const *)(PNB + 805))
#define N_MSRC_N 27u
#define N_MDST ((const char *const *)(PNB + 940))
#define N_MDST_N 36u
#define N_CHRD ((const char *const *)(PNB + 1101))
#define N_CHRD_N 18u
#define N_DTYPE ((const char *const *)(PNB + 1183))
#define N_DTYPE_N 12u
#define N_LWAVE6 ((const char *const *)(PNB + 1242))
#define N_LWAVE6_N 6u
#define N_LWAVE N_LWAVE6
#define N_LWAVE_N 5u
#define N_FTYPE ((const char *const *)(PNB + 1268))
#define N_FTYPE_N 5u
#define N_RTYPE ((const char *const *)(PNB + 1288))
#define N_RTYPE_N 1u                                    /* (JIANT EAR: ROOM alone; SPRING SHIMR RESO CLOUD gone) */
#define N_DTIME ((const char *const *)(PNB + 1317))
#define N_DTIME_N (DT_DOT + 3u)
#define PN_AT(l, i) str_nth((const char *)(l), (unsigned)(i))   /* a packed list's name i */
static const char *desc_nm(const param_desc_t *d, int32_t i)   /* an enum's name i (a list of PNB's or of pointers) */
{
    const char *p = (const char *)d->names;
    return (uintptr_t)p - (uintptr_t)PNB < sizeof PNB || (uintptr_t)p - (uintptr_t)PNE < sizeof PNE ? str_nth(p, (unsigned)i) : d->names[i];
}
/* (V10.36) N_LWAVE6 the LFO's own, AUTO PAN keeps five (N_LWAVE); (V10.8.74) both PNB (packed, str_nth), with N_FTYPE and N_RTYPE */
/* (JIANT 0.6.51) the LFO's RATE below 0: in time with the tempo, -1 the slowest (next to the slowest free rate) */
static const char N_LSYNC[] = "4BAR\0" "2BAR\0" "1BAR\0" "1/2\0" "1/4\0" "1/8D\0" "1/4T\0" "1/8\0" "1/8T\0" "1/16\0"
                              "1/16T\0" "1/32\0" "8BAR\0" "16BAR";   /* (V10.27: -13 8BAR, -14 16BAR, a tester's; V10.8.71:
                                                         * packed, str_nth) */
/* (V10.8.72) N_AMODE: core.h PNE (packed, str_nth; append-only: seq.c AM_*, JIANT's AM_TRNS last) */
#define N_DIV N_DTIME                                    /* (math-pitch: flash) the note divisions, N_DTIME's first ten
                                                         * (1/4 .. 4BAR; was a table of pointers of its own) */
#define N_DIV_N 10u
/* (JIANT 0.4) the delay's TIME: N_DIV's ten, then free times past the last division (5 ms .. 1.48 s, exponential;
 * fx.c delay_samples, DTIME_MS); (0.8.4) appended up to the longest the line holds at a quarter rate (the values
 * before them mean what they did) */
#define DT_FREE 10
/* (0.8.4) the delay's line (fx.c dly_buf): DLY_LEN samples of int16, the one constant of its size. 32768 (64 KB): the full
 * rate to 0.74 s, half to 1.49 s, a quarter to 2.97 s; 65536 (128 KB): 1.49 / 2.97 / 5.94 s */
#ifndef DLY_LEN
#define DLY_LEN 16384u                  /* (JIANT EAR) 32 KB: the other 32 KB the samples' RAM arena (smp.c) */
#endif
#define DT_DOT (DLY_LEN >= 65536u ? 70u : 64u)          /* the first dotted one */
typedef char dt_dot_ok[N_DTIME_N == DT_DOT + 3u ? 1 : -1];
static const uint16_t DTIME_MS[N_DTIME_N - DT_FREE] = {5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 17, 19, 21, 24, 27, 31, 35, 39, 44, 50, 56, 64, 72, 81, 91, 103, 116, 131, 148, 167, 189, 213, 241, 272, 307, 346, 391, 441, 498, 562, 634, 716, 808, 912, 1029, 1162, 1311, 1480,
                                      1670, 1885, 2128, 2402, 2711
#if DLY_LEN >= 65536u
                                      , 3060, 3454, 3899, 4400, 4967, 5606, 5900
#else
                                      , 2950
#endif
                                      };
/* (V10.8.72) N_SCALE: core.h PNE (packed, str_nth) */
static const char *const N_ONOFF[] = {"OFF", "ON"};
static const char *const N_DLYTYPE[] = {"ANALOG", "DIGITAL", "REVERS", 0};   /* (0.6.90) DLY 3 > TYPE; (V10.6g) REVERSE */
/* (V10.7.66) SCL > HARMONY: the progressions, gen_tables.c PROG's order (1 + PR_*) */
/* seq.c kb_map; 1 = SNAP (stored projects: the former ON); 3 = SEQ: SNAP, and the sequencer's notes snap too as
 * they play (seq.c seq_step; the steps keep what was written). Append-only: older projects hold 0..2 */
/* (V10.8.74) N_FTYPE: PNB */   /* (JIANT 0.5) P_FTYPE: eng_analog.c FT_*
                                                         * (0.9.9-snd1: COMB- the negative comb, MS20) */
static const char N_NOTE_P[] = "C\0C#\0D\0D#\0E\0F\0F#\0G\0G#\0A\0A#\0B"; /* (V10.8.71: packed, str_nth; was a table of pointers) */
#define NOTE_NM(i) str_nth(N_NOTE_P, (unsigned)(i))   /* note i's name (i < 12) */
static const char *const N_DASH[] = {"--"};
/* (V10.8.74) N_RTYPE: PNB */   /* (JIANT 0.5: + 3) */   /* G_RTYPE: the reverb bus's model (fx.c) */
/* modulation matrix (mod.c): sources, destinations (E1..E8 = P_E0..P_E7: shown with the engine's labels; V10.8.70: in PNB)
 * (0.7.0) the FX buses' globals (DELAY TIME FDBK TONE MIX, REVERB SIZE DAMP, CHORUS RATE
                                                         * DEPTH): mod.c macro_master, fx.c GFX() */
/* (V10.8.72) N_ENGNAME: core.h PNE (packed, str_nth; its last list: DIGITAL by FELUCCA_FM4) */   /* (JIANT: SAMPLE 4, GRAIN 8, SLICE 13 retired; 0.8.3 ANIMAL;
                                                         * 0.9.9-snd5 STRING ADD) */

#define PD(l, f, mn, mx, df) {l, f, mn, mx, df, 0}
#define PE(l, n, df) {l, F_ENUM, 0, (int16_t)(sizeof(n) / sizeof(n[0]) - 1), df, n}
#define PEN(l, n, df) {l, F_ENUM, 0, (int16_t)(n##_N - 1u), df, n}   /* (V10.8.70) a packed list (PNB) */

static const param_desc_t TP[P_COUNT];
/* (V10.6i) a factory preset's movement (preset_t.mod): each pair a common parameter (< P_E0) and its value, within its
 * range (ui.c apply_preset_to, tests/hostsim.c) */
_Static_assert(P_E0 <= 127, "preset_t.mod names a parameter in an int8_t");
static void preset_mods(track_t *t, const preset_t *pr)
{
    const int8_t *m = pr->mod;
    for (; m && m[0] >= 0; m += 2)
        if (m[0] < P_E0)
            t->p[m[0]] = (int16_t)clamp(m[1], TP[m[0]].min, TP[m[0]].max);
}
static const param_desc_t TP[P_COUNT] = {
    [P_LEVEL] = PD("LEVEL", F_DB, 0, 127, 104),
    [P_ATK] = PD("ATK", F_TIME, 0, 127, 10),
    [P_DEC] = PD("DEC", F_TIME, 0, 127, 70),
    [P_SUS] = PD("SUS", F_PCT, 0, 127, 90),
    [P_REL] = PD("REL", F_TIME, 0, 127, 60),
    [P_ED_FLT] = PD("FILTER", F_BIPCT, -64, 63, 0),
    [P_ED_PIT] = PD("PITCH", F_BIPCT, -64, 63, 0),
    [P_ED_SHP] = PD("SHAPE", F_BIPCT, -64, 63, 0),
    [P_ED_FX] = PE("LOOP", N_ONOFF, 0),          /* (JIANT 0.4, P_ELOOP) ON: held, the ENV starts again at the sustain */
    [P_LRATE] = PD("RATE", F_LFOHZ, -14, 127, 60),  /* (JIANT 0.6.51) below 0 in time: 4BAR .. 1/32 (N_LSYNC) */
    [P_LWAVE] = PEN("WAVE", N_LWAVE6, 0),
    [P_LPHASE] = PD("PHASE", F_INT, -1, 127, 0),   /* (JIANT 0.6.51) -1: FREE, never restarted by a note (0.9.18: nor its
                                                     * FADE); the pages show it as MODE TRIG / FREE and PHASE 0..127 */
    [P_LFADE] = PD("FADE", F_TIME, 0, 127, 0),
    [P_LD_PIT] = PD("PITCH", F_BIPCT, -64, 63, 0),
    [P_LD_FLT] = PD("FILTER", F_BIPCT, -64, 63, 0),
    [P_LD_SHP] = PD("SHAPE", F_BIPCT, -64, 63, 0),
    [P_LD_AMP] = PD("AMP", F_PCT, 0, 127, 0),
    [P_AMODE] = PEN("MODE", N_AMODE, 0),
    [P_ARATE] = PEN("RATE", N_DIV, 2),
    [P_AOCT] = PD("OCT", F_INT, 1, 4, 1),
    [P_AGATE] = PD("GATE", F_PCT, 1, 127, 64),
    [P_ASWING] = PD("SWING", F_PCT, 0, 100, 0),
    [P_APROB] = PD("PROB", F_PCT, 0, 127, 127),
    [P_AHOLD] = PE("HOLD", N_ONOFF, 0),
    [P_AORDER] = PEN("ORDER", N_ORDER, 0),
    [P_ROOT] = PD("ROOT", F_NOTE, 0, 11, 0),
    [P_SCALE] = PEN("SCALE", N_SCALE, 0),
    [P_QUANT] = PEN("QUANT", N_QUANT, 0),
    [P_TRANS] = PD("TRANS", F_SEMI, -36, 36, 0),   /* (beta100: +-3 octaves, GRAIN's TUNE) */
    [P_SLEN] = PD("LEN", F_STEPS, 1, NSTEP, 16),
    [P_SDIV] = PEN("DIV", N_DIV, 2),
    [P_SSWING] = PD("SWING", F_PCT, 0, 100, 0),
    [P_SGATE] = PD("GATE", F_PCT, 1, 127, 127),   /* (V10.6z4, the owner: 100 %, was 50 %; stored as before: param_store_def) */
    [P_DIST] = PD("DIST", F_PCT, 0, 127, 0),
    [P_CHOR] = PD("CHORUS", F_PCT, 0, 127, 0),
    [P_DLY] = PD("DLY", F_PCT, 0, 127, 0),
    [P_REV] = PD("REV", F_PCT, 0, 127, 0),
    [P_VOICE] = PEN("POLY", N_VOICE, 0),         /* (codex/coherence: was VOICE, the engine's, the group's and the page's) */
    [P_GLIDE] = PD("GLIDE", F_TIME, 0, 127, 0),
    [P_GLMODE] = PEN("GL TYPE", N_GLMODE, 0),    /* (codex/coherence: the glide's MODE) */
    [P_PRIO] = PEN("NOTE PRIO", N_PRIO, 0),
    [P_ALLOC] = PEN("VOICE ORDER", N_ALLOC, 0),
    [P_DETUNE] = PD("UNISON", F_PCT, 0, 127, 40),   /* (codex/coherence) UNISON's detune, how far apart (was DETUNE, a
                                                     * bare number: the engines' DETUNE is another) */
    [P_PAN] = PD("PAN", F_BIPCT, -64, 63, 0),
    [P_MUTE] = PE("MUTE", N_ONOFF, 0),
    [P_APDEP] = PD("DEPTH", F_PCT, 0, 127, 0),       /* (JIANT 0.6.9) AUTO PAN (core.h: the old SLICER's slots) */
    [P_APRATE] = PD("RATE", F_LFOHZ, 0, 127, 2),    /* (BEAT: 0..7, page_desc AP_BEAT) */
    [P_APWAVE] = PEN("WAVE", N_LWAVE, 1),
    [P_APSYNC] = PEN("SYNC", N_APSYNC, 1),
#define MSLOT(k) [P_M##k##SRC] = PEN("SRC" #k, N_MSRC, 0), [P_M##k##DST] = PEN("DEST" #k, N_MDST, 0), \
                 [P_M##k##AMT] = PD("AMT" #k, F_BIPCT, -128, 127, 0)
    MSLOT(1), MSLOT(2), MSLOT(3), MSLOT(4),
#undef MSLOT
/* the OP ENV / OP LEVEL values of DIGITAL (ids 61..80): with FELUCCA_FM4 its operator envelopes; without it
 * inert, on no page and in no editor layout, read only when a DIGITAL sound converts (fm4_convert.c). Their labels
 * stay: the editor's library files key parameters by label ("ATK#2" ..), so an old file's values still find them */
#define FMOP(k) [P_FM##k##_ATK] = PD("ATK", F_TIME, 0, 127, 0), \
                [P_FM##k##_DEC] = PD("DEC", F_TIME, 0, 127, 0), \
                [P_FM##k##_SUS] = PD("SUS", F_PCT, 0, 127, 127), \
                [P_FM##k##_REL] = PD("REL", F_TIME, 0, 127, 0), \
                [P_FM##k##_LEVEL] = PD("LEVEL", F_PCT, 0, 127, 127)
    FMOP(1), FMOP(2), FMOP(3), FMOP(4),
#undef FMOP
    [P_SOFS] = PD("ROTATE", F_INT, -32, 32, 0),    /* the sequence played OFS steps later (seq.c seq_src; 0.6.92: was OFFSET) */
    [P_POFS] = PD("PITCH", F_SEMI, -24, 24, 0),   /* its notes PIT semitones up (not on a kit) */
/* the DRUM engine's lane levels (eng_drum.c, #97): 100 % = the kit as designed (the sound before 1.1) */
#define LANE(k, l) [P_LN0 + (k)] = PD(l, F_PCT, 0, 127, 127)
    LANE(0, "KICK"), LANE(1, "SNARE"), LANE(2, "CLAP"), LANE(3, "HH CL"),
    LANE(4, "HH OP"), LANE(5, "TOM"), LANE(6, "RIM"), LANE(7, "BELL"),
#undef LANE
    [P_DTYPE] = PEN("TYPE", N_DTYPE, 0),        /* (JIANT) DIST: SOFT (as before) HARD FOLD CRUSH RECT AMP; (V10.8.72) BYTE's
                                                         * formulas RING STEPS XOR WOB SFOLD SAT */
    [P_DTONE] = PD("TONE", F_BIPCT, -64, 63, 0),   /* .. its tone: darker / brighter */
    [P_MSLEN] = PD("LEN", F_STEPS, 1, 16, 16),  /* (JIANT) the modulation sequence (mod.c MS_STEP) */
    [P_MSDIV] = PEN("DIV", N_DIV, 2),
    [P_MSSLW] = PD("SLEW", F_PCT, 0, 127, 0),
#define MSTEP(k) [P_MS0 + (k)] = PD("LEVEL", F_PCT, 0, 127, 0)
    MSTEP(0), MSTEP(1), MSTEP(2), MSTEP(3), MSTEP(4), MSTEP(5), MSTEP(6), MSTEP(7),
    MSTEP(8), MSTEP(9), MSTEP(10), MSTEP(11), MSTEP(12), MSTEP(13), MSTEP(14), MSTEP(15),
#undef MSTEP
    [P_FTYPE] = PEN("TYPE", N_FTYPE, 0),         /* (JIANT 0.5) the filter: LP (as before) HP BP COMB */
    [P_FCUT] = PD("CUT", F_CUTOFF, 0, 127, 127),  /* .. the other engines' (on the part): open, */
    [P_FRES] = PD("RES", F_PCT, 0, 127, 0),       /* no resonance: out of the chain (its drive: DIST, the part's) */
};

/* (JIANT EAR beta46) the SLICER's MODE: SEQ the fourth (slicer.c SL_SEQ) */
#define SLM_SEQ 3
static const char *const N_SLCR4[] = {"OFF", "GATE", "STUT", "SEQ", 0};
static const param_desc_t GP[G_COUNT] = {
    [G_BPM] = PD("BPM", F_BPM, 40, 240, 120),
    [G_SWING] = PD("SWING", F_PCT, 0, 100, 0),
    [G_CLOCK] = PEN("CLOCK", N_CLOCK, 0),
    [G_TUNE] = PD("TUNE", F_INT, -50, 50, 0),
    [G_DTIME] = PEN("TIME", N_DTIME, 1),                 /* (JIANT 0.4: past the divisions, free times) */
    [G_DFDBK] = PD("FEEDBK", F_PCT, 0, 120, 60),
    [G_DCOLOR] = PD("TONE", F_PCT, 0, 127, 64),        /* (JIANT 0.4, was COLR + HPF) the repeats: below 64 darker, above
                                                        * thinner (64 open) */
    [G_DMIX] = PD("MIX", F_PCT, 0, 127, 90),
    [G_RSIZE] = PD("SIZE", F_PCT, 0, 127, 90),
    [G_RDAMP] = PD("DAMP", F_PCT, 0, 127, 60),
    [G_CRATE] = PD("RATE", F_LFOHZ, 0, 127, 40),
    [G_CDEPTH] = PD("DEPTH", F_PCT, 0, 127, 60),
    [G_MIDI] = PEN("MIDI", N_MIDI_INPUT, 0),
    [G_DREL] = PD("D.REL", F_PCT, 0, 100, 30),     /* DUCK's release: 40 .. 600 ms (fx.c duck_block) */
    [G_ROUTE] = PEN("ROUTE", N_ROUTE, 0),          /* (was "--": stored 0 = CH1-4, as MIDI IN always was) */
    [G_INFO] = PD("CPU", F_INT, 0, 0, 0),
    [G_SLOT] = PD("SLOT", F_INT, 1, 4, 1),
    [G_DJF] = PD("DJ FILT", F_BIPCT, -64, 63, 0),   /* (0.9.1) the master DJ FILTER: 0 off, - low-pass, + high-pass (fx.c) */
    [G_LOAD] = PEN("LOAD", N_GO, 0),
    [G_SAVE] = PEN("SAVE", N_GO, 0),
    [G_ENGSEL] = PEN("ENG", N_ENGNAME, 0),
    [G_CLIP] = PD("CLIP", F_PCT, 0, 100, 0),     /* the master clipper: drive x1 .. x4 into the soft clip */
    [G_CLRSEQ] = PEN("CLEAR SEQ", N_GO, 0),
    [G_INITSND] = PEN("INIT", N_GO, 0),
    /* the reverb's model on the REVERB page: the id of the old GM drum channel (G_DRCH, inert since 1.0) */
    [G_RTYPE] = PEN("TYPE", N_RTYPE, 0),
    /* (JIANT) the drum bus and the kick's ducking (fx.c, eng_drum.c); the ids of the GM drum part's level and
     * reverb send, inert since 1.0 */
    [G_PUNCH] = PD("PUNCH", F_PCT, 0, 100, 0),    /* DRUM fattened: up to +5 dB the first 4 ms, the body +3 dB (0.5) */
    [G_DUCK] = PD("DUCK", F_PCT, 0, 100, 0),     /* the kick ducks the other parts: up to -18 dB */
    /* (JIANT, FUNB) the buses: not in a project's header (project.c: after the punch-in lane) */
    [G_CSTER] = PD("STEREO", F_BIPCT, -64, 63, 0), /* (0.6.9) the CHORUS's stereo: 0 as before, -64 mono, 63 ~2x (was G_DHPF) */
    [G_WIDTH] = PD("WIDE", F_PCT, 0, 127, 0),    /* the delay's right echo up to 1/32 later, the chorus's taps apart */
    [G_DTYPE] = {"TYPE", F_ENUM, 0, 2, 0, N_DLYTYPE},   /* (0.6.90) ANALOG (saturating, resonant, past 100 % grows) / DIGITAL */
    [G_DPING] = {"PING", F_ENUM, 0, 1, 0, N_ONOFF},   /* (0.6.90) PING-PONG: the repeats left, right, left .. */
    [G_PFXLEN] = PD("LEN", F_INT, 1, 64, 64),    /* (0.6.99) the punch-in lane: its steps and their size */
    [G_PFXRES] = {"RES", F_ENUM, 0, 2, 1, N_PFXRES},
    [G_DRTIM] = PEN("RIGHT", N_DRTIM, 0),           /* (V10.49) the right echo's time, a ratio of TIME (fx.c dly_rate) */
    [G_HPROG] = PEN("PROG", N_HPROG, 0),            /* (V10.7.66) SCL > HARMONY */
    [G_HLEN] = PEN("LENGTH", N_HLEN, 2),
    [G_HEVO] = PD("EVOLVE", F_PCT, 0, 127, 0),
    [G_HSKIP] = PEN("SKIP", N_HSKIP, 0),
    [G_EBANK] = {"BANK", F_ENUM, 0, EAR_NBANK - 1u, 0, EAR_BANK_NM},   /* (JIANT EAR) the factory samples' bank */
    [G_DDRV] = PD("DRIVE", F_PCT, 0, 100, 0),    /* (snd2) the delay's loop driven: 0 clean as before, 100 x4 into the clip */
    [G_DMOD] = PD("MOD", F_PCT, 0, 127, 0),      /* (0.6.89: 0, the repeats exact copies, by default) */     /* (0.6.86) the delay's drift: WOW + FLUTTER (fx.c dly_wow_adv) */
    [G_RMOD] = PD("MOD", F_PCT, 0, 127, 0),      /* the reverb's modulation depth (ROOM: the combs, SPRING: its wobble) */
    [G_RRATE] = PD("RATE", F_LFOHZ, 0, 127, 30), /* .. its rate */
    [G_RPRE] = PD("PRE", F_INT, -24, 100, 0),    /* the reverb's pre-delay, ms (0.6.12: SHIMMER / CLOUD's AIR, -24..24, below 0) */
    [G_RFILT] = PD("FILT", F_BIPCT, -64, 63, 0), /* (JIANT 0.3) the reverb's input: darker (low-pass) / brighter (low cut) */
    [G_RWIDE] = PD("WIDE", F_PCT, 0, 127, 0),    /* .. its width: its combs (ROOM) / taps (SPRING) apart, left and right */
    [G_DPIT] = PD("PITCH", F_SEMI, -12, 12, 0),  /* the GRAIN delay: each repeat through two grains this far up / down */
    [G_DSPRY] = PD("SCATTER", F_PCT, 0, 127, 0),    /* .. their spray: each grain from a random place (0: plain delay) */
    [G_STRN] = PD("ALL TRK", F_INT, -14, 14, 0),  /* (JIANT 0.4) every sequence this many steps up / down its scale (0.6.45:
                                                  * named ALL TR, was STRN: nobody knew what moved their notes) */
    [G_SLMODE] = {"MODE", F_ENUM, 0, 3, 0, N_SLCR4},         /* (JIANT 0.6.3) the SLICER bus (slicer.c) */
    [G_SLPAT] = PD("PAT", F_INT, 1, 16, 1),
    [G_SLRATE] = PEN("RATE", N_SLDIV, 1),
    [G_SLDEP] = PD("DEPTH", F_PCT, 0, 127, 127),
    [G_SLT1] = PE("T1", N_ONOFF, 1), [G_SLT1 + 1] = PE("T2", N_ONOFF, 1), [G_SLT1 + 2] = PE("T3", N_ONOFF, 1),
    [G_SLT1 + 3] = PE("T4", N_ONOFF, 1), [G_SLT1 + 4] = PE("T5", N_ONOFF, 1), [G_SLT6] = PE("T6", N_ONOFF, 1),
    [G_SLFX] = PE("FX", N_ONOFF, 1),            /* the delay, reverb and chorus returns: on, the tails cut too */
    [G_SLPLEN] = PD("LEN", F_INT, 1, 16, 16),
    [G_SLPQ] = PEN("QUANT", N_SLPQ, 1),            /* the pitch steps: every semitone / the scale's */
    [G_SLP0] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP0 + 1] = PD("PITCH", F_SEMI, -24, 24, 0),
    [G_SLP0 + 2] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP0 + 3] = PD("PITCH", F_SEMI, -24, 24, 0),
    [G_SLP0 + 4] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP0 + 5] = PD("PITCH", F_SEMI, -24, 24, 0),
    [G_SLP0 + 6] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP0 + 7] = PD("PITCH", F_SEMI, -24, 24, 0),
    [G_SLP0 + 8] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP0 + 9] = PD("PITCH", F_SEMI, -24, 24, 0),
    [G_SLP0 + 10] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP0 + 11] = PD("PITCH", F_SEMI, -24, 24, 0),
    [G_SLP0 + 12] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP0 + 13] = PD("PITCH", F_SEMI, -24, 24, 0),
    [G_SLP0 + 14] = PD("PITCH", F_SEMI, -24, 24, 0), [G_SLP15] = PD("PITCH", F_SEMI, -24, 24, 0),
};

static const param_desc_t LOFI_RTRG = {"RESTART", F_ONOFF, 0, 1, 1, 0};   /* (0.6.12) P_LRTRG on a MATH track (V10.6d: ON its default) */
static const param_desc_t TRK_CHANCE = {"CHANCE", F_PCTINV, 0, 127, 0, 0};   /* (0.6.37) P_TCHAN: 0 = 100 % */
static const param_desc_t MORPH_DESC = {"MORPH", F_PCT, 0, 127, 0, 0};   /* (0.6.45) P_MORPH */
static const param_desc_t CLEN_DESC = {"C.LEN", F_ENUM, 0, 64, 0, N_CLEN};   /* (0.6.47) P_CLEN */
static const param_desc_t DXIMG_DESC = {"IMAGE", F_INT, 0, 127, 0, 0};       /* (0.6.48) P_DXIMG */
/* (V10.6) SEQ > EUCLID / MODES' knobs (ui_euclid.c: ids ID_EU0 + EK_*, the views of the selected track's settings) */
#define ID_EU0 0xF0u
#define ID_SC0 0xE8u                                    /* (V10.25) SCL > SCENE's four (ui_scene.c sc_desc) */
#define ID_MU0 0xE4u                                    /* (V10.16) SEQ > MUTATE's four (EK_U0 + 0..3) */
static const param_desc_t *eu_desc(uint32_t k, int16_t **valp);
static const param_desc_t *sc_desc(uint32_t k, int16_t **valp);   /* (V10.25) ui_scene.c */
#define ID_RD0 0xDBu                                    /* (beta66) SEQ > RADIO's four (ui_gen.c rd_desc): past SEQ's */
#define ID_GN0 0xC0u                                    /* (JIANT EAR) SEQ > GEN's four (ui_gen.c gn_desc) */
static const param_desc_t *gn_desc(uint32_t k, int16_t **valp);
static const char *const N_CVOI[] = {"CLOSE", "LEAD", "OPEN", "+BASS", 0};
static const param_desc_t CHORD_DESC[3] = {              /* (0.6.81) SCL > CHORD: P_CHRD P_CVOI P_CSTR */
    {"CHORD", F_ENUM, 0, 16, 0, N_CHRD}, {"VOICING", F_ENUM, 0, 3, 0, N_CVOI}, {"STRUM", F_PCT, 0, 127, 0, 0}};
static const param_desc_t ENV2_DESC[4] = {             /* (V10.22) ENV > ENV 2 (core.h P_E2*): as ENV's */
    {"ATK", F_TIME, 0, 127, 0, 0}, {"DEC", F_TIME, 0, 127, 0, 0}, {"SUS", F_PCT, 0, 127, 0, 0},
    {"REL", F_TIME, 0, 127, 0, 0}};
static const param_desc_t HUM_DESC[3] = {                /* (0.6.87) SEQ > HUMAN: P_HVEL P_HTIM P_HGAT (127 = 0 %) */
    {"HUMAN", F_PCTINV, 0, 127, 127, 0}, {"TIME", F_PCTINV, 0, 127, 127, 0}, {"GATE", F_PCTINV, 0, 127, 127, 0}};   /* (0.6.92:
                                                         * one amount, P_HVEL; TIME and GATE stay stored, 127) */
static const param_desc_t RECQ_DESC = {"REC GRID", F_PCT, 0, 127, 127, 0};   /* (0.6.88) P_HRQ: 100 % on the grid */
static const param_desc_t DRIFT_DESC = {"DRIFT", F_PCTINV, 0, 127, 127, 0};   /* (0.7.8) P_DRIFT: 127 = 0 % */
static const param_desc_t TVEL_DESC = {"VEL", F_PCT, 0, 127, 127, 0};   /* (after V10.7.2) P_TVEL: 127 = 100 % (core.h) */
static const param_desc_t WROT_DESC[2] = {               /* (0.7.8) WHEEL's ROTOR: P_WRDEP (127 = 100 %, as before), P_WDUST */
    {"DEPTH", F_PCT, 0, 127, 127, 0}, {"DUST", F_PCTINV, 0, 127, 127, 0}};
/* (V10.8.72) N_DKEYMODE: core.h PNE (packed, str_nth) */
static const param_desc_t DKEYMODE_DESC = {"KEY MAP",F_ENUM,0,9,1,N_DKEYMODE};   /* (V10.7.62: 2..9 named, the sound OCT -1
                                                         * plays up the keys, eng_drum.c drum_chrom; on PLAY's KNOB 4) */
static const param_desc_t SIMG_DESC = {"IMAGE", F_PCTINV, 0, 127, 127, 0};   /* (V10.49) P_SIMG: 127 = 0 % */
static const param_desc_t NONE_DESC = {"-", F_PCTINV, 0, 127, 127, 0};      /* (codex/coherence) EXT's P_SIMG: no card on PLAY 2,
                                                         * the range IMAGE's (an NRPN or a lock keeps its meaning) */
static const param_desc_t *track_desc(const track_t *t, uint32_t id)
{
    if (id == MOT_DJF)                                /* (0.9.1) a DJ FILTER record (motion.c): the global's */
        return &GP[G_DJF];
    if (id == P_SIMG)                                 /* (V10.49) a track's STEREO IMAGE */
        return &SIMG_DESC;
    if (id == P_TRANS && eng_idx(t->eng_req) == ENGI_GRAIN) {   /* (beta100) GRAIN's TUNE page: the part's TRANS */
        static const param_desc_t GR_TUNE = PD("TUNE", F_SEMI, -36, 36, 0);
        return &GR_TUNE;
    }
    if (id >= P_E0 && id <= P_E7) {                   /* the engine asked for (t->engine follows after a fade) */
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        const param_desc_t *d = e->desc ? e->desc(t, id - P_E0) : 0;   /* a mode-dependent label / names */
        return d ? d : &e->edit[id - P_E0];
    }
    {   /* (JIANT EAR) EDIT 3 / EDIT 4: the engine's extras (ear.c EAR_X) */
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        uint32_t k;
        if (e->xd)
            for (k = 0; k < ear_nx(e); k++)
                if (EAR_X[k] == id)
                    return &e->xd[k];
    }
    if (id == P_TCHAN && !(FELUCCA_FM4 && t->eng_req % NENGINES == ENGI_DIGITAL))   /* (0.6.37) SHIFT's CHANCE */
        return &TRK_CHANCE;
    if (!(FELUCCA_FM4 && t->eng_req % NENGINES == ENGI_DIGITAL))   /* (0.6.43) MUTATE's four */
        switch (id) {
        case P_MORPH: return &MORPH_DESC;
        case P_CLEN: return &CLEN_DESC;
        case P_DXIMG: return &DXIMG_DESC;
        case P_CHRD: return &CHORD_DESC[0];
        case P_CVOI: return &CHORD_DESC[1];
        case P_CSTR: return &CHORD_DESC[2];
        case P_HVEL: return &HUM_DESC[0];
        case P_E2ATK: return &ENV2_DESC[0];
        case P_E2DEC: return &ENV2_DESC[1];
        case P_E2SUS: return &ENV2_DESC[2];
        case P_E2REL: return &ENV2_DESC[3];
        case P_HTIM: return &HUM_DESC[1];
        case P_HGAT: return &HUM_DESC[2];
        case P_HRQ: return &RECQ_DESC;
        case P_DRIFT: return &DRIFT_DESC;
        case P_TVEL: return &TVEL_DESC;
        case P_WRDEP: return &WROT_DESC[0];
        case P_WDUST: return &WROT_DESC[1];
        default: break;
        }
    return &TP[id];
}

/* the descriptor of parameter id for engine e without the engine's desc hook (the device display
 * only; range and default are the same): what the editor protocol, user presets and projects use */
static const param_desc_t *param_desc_of(uint32_t e, uint32_t id)
{
    return id >= P_E0 ? &ENGINES[e]->edit[id - P_E0] : &TP[id];
}
/* (V10.6z4) the default a store (projects, user presets) leaves out or fills in: GATE's 50 % as every store before
 * (its value then not written), so one saved at the old default loads 50 %, a new track's 100 % is written */
#define GATE_STORE_DEF 64
static int16_t param_store_def(uint32_t e, uint32_t id)
{
    return id == P_SGATE ? GATE_STORE_DEF : param_desc_of(e, id)->def;
}

/* a retired F_ENUM value kept as an alias (the sample engines' SET / SRC aliases left with them in JIANT): none now.
 * -> the value v stands for */
static int32_t enum_orig(const param_desc_t *d, int32_t v)
{
    (void)d;
    return v;
}
static uint32_t as_mix(uint32_t h, const void *p, uint32_t n)   /* FNV-1a, continued (project.c autosave_sig; song_play.c snd_sig) */
{
    const uint8_t *b = p;
    while (n--) {
        h ^= *b++;
        h *= 16777619u;
    }
    return h;
}
/* the track's settings, not the sound's: what a sound load (factory or user preset, an engine jump,
 * TOOLS INIT) leaves alone. The mix (LEVEL, PAN, MUTE: the TRACKS faders), the arpeggiator (ARP, ARP 2),
 * the scale and key map (SCL), the pattern parameters (LEN, DIV, SWING, GATE) and the SLICER insert,
 * which chops whatever the track plays in time with its sequencer */
static int param_kept(uint32_t i)
{
    return i == P_LEVEL || i == P_PAN || i == P_MUTE || (i >= P_AMODE && i <= P_SGATE) ||
           (i >= P_SLCR && i <= P_SLDEPTH) || i == P_SOFS || i == P_POFS ||
           (!FELUCCA_FM4 && (i == P_HVEL || i == P_HTIM || i == P_HGAT || i == P_HRQ)) ||   /* (0.6.87) HUMAN: the sequencer's, a sound
                                                         * keeps it (FELUCCA_FM4: DIGITAL's OP SUS / LEVEL there) */
           (!FELUCCA_FM4 && (i == P_CHRD || i == P_CVOI || i == P_CSTR || i == P_CLEN || i == P_TCHAN));   /* (0.7.0)
                                                         * SCL > CHORD, C.LEN, CHANCE: the sequencer's too (a community
                                                         * report: browsing presets switched CHORD off); (V10.6i) MUTATE's
                                                         * old slots are ENV 2's now, (VEL) its P_MCFG the sound's VEL: a
                                                         * sound's, set by its preset */
}

/* a stored value as the parameter takes it (projects, user presets, motion): inside d's range. FM6's SLOT is never
 * stored as a bank slot (JIANT 0.6.11, from Felucca 1.4.1): 9..40 (B1..B32) is 8, OWN, and the patch comes with what is
 * loaded */
static int32_t param_fit(const param_desc_t *d, int32_t v)
{
    v = clamp(v, d->min, d->max);
    return v;
}

/* v is a value a knob passes over: an alias, or one of FM6's bank slots without a voice */
static int enum_skip(const param_desc_t *d, int32_t v)
{
    return enum_orig(d, v) != v;
}
/* a knob moved an F_ENUM from `from` to v: past any value it skips in that direction; with none left to the end, the
 * last one it does not skip on the way from `from` (else `from`) */
static int32_t enum_step(const param_desc_t *d, int32_t from, int32_t v)
{
    int32_t dir = v > from ? 1 : -1, w = v;
    while (w != from && enum_skip(d, w))
        w = w + dir > d->max || w + dir < d->min ? from : w + dir;
    while (w == from && v != from && enum_skip(d, v))
        v -= dir;
    return w == from ? v : w;
}

/* #48: the note divisions in the order of their length, longest first (triplets between their neighbours), on the
 * knobs and the gauges; the stored values (N_DIV, N_SLDIV indices: projects, presets, the editor protocol) stay.
 * -> the shown order of d's values (index: position, entry: value), 0 = the values' own order */
static const uint8_t DIV_ORDER[10] = {9, 8, 7, 6, 0, 1, 4, 2, 5, 3};   /* 4BAR 2BAR 1/1 1/2 1/4 1/8 8T 1/16 16T 1/32 */
static const uint8_t SLDIV_ORDER[6] = {0, 3, 1, 4, 2, 5};              /* 1/8 8T 1/16 16T 1/32 32T */
static const uint8_t DTIME_ORDER[N_DTIME_N] = {9, 8, 7, 6, DT_DOT + 2u, 0, DT_DOT, 1, DT_DOT + 1u, 4, 2, 5, 3, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57,
                                                 58, 59, 60, 61, 62
#if DLY_LEN >= 65536u
                                                 , 63, 64, 65, 66, 67, 68, 69
#else
                                                 , 63
#endif
                                                 };   /* the divisions as DIV_ORDER,
                                                         * then the free times, short to long */
static const uint8_t *enum_order(const param_desc_t *d)
{
    return d->names == N_DTIME ? (d->max < (int16_t)N_DIV_N ? DIV_ORDER : DTIME_ORDER) : d->names == N_SLDIV ? SLDIV_ORDER :
           0;                                           /* (N_DIV: N_DTIME's first ten, its max 9) */
}
static int32_t enum_rank(const param_desc_t *d, int32_t v)   /* v's place in the shown order (+ min): the gauges */
{
    const uint8_t *o = enum_order(d);
    int32_t r;
    if (d->fmt == F_PCTINV) return d->max + d->min - v;   /* (the gauge full at 0) */
    for (r = 0; o && r < d->max - d->min; r++)
        if (o[r] == v - d->min)
            break;
    return o ? r + d->min : v;
}
/* a knob turned `steps` (signed) from v: clamped, over the shown order, past aliases (enum_step) */
/* (p1, main 0.9.16) a value with names (F_INT, its range split evenly over them: engine desc hooks): its name's index,
 * *k the names */
static uint32_t name_of(const param_desc_t *d, int32_t v, uint32_t *k)
{
    uint32_t n = 0;
    const char *s;
    while ((s = desc_nm(d, (int32_t)n)) != 0 && *s)    /* (V10.8.72: a packed list too, its "" the end) */
        n++;
    *k = n;
    return (uint32_t)(clamp(v, d->min, d->max) - d->min) * n / (uint32_t)(d->max - d->min + 1);
}
/* (V10.27) the LFO's RATE turned: Hz down to its slowest, then 16BAR 8BAR (stored -14 -13: appended), 4BAR .. 1/32 */
static int32_t lrate_rank(int32_t v) { return v >= 0 ? v + 14 : v >= -12 ? v + 12 : v == -13 ? 12 : 13; }
static int32_t lrate_at(int32_t r) { return r >= 14 ? r - 14 : r <= 11 ? r - 12 : r == 12 ? -13 : -14; }
static int32_t param_turn(const param_desc_t *d, int32_t v, int32_t steps)
{
    if (d == &TP[P_LRATE])
        return lrate_at(clamp(lrate_rank(v) + steps, 0, 141));
    const uint8_t *o = enum_order(d);
    uint32_t k, i, w = (uint32_t)(d->max - d->min + 1);
    if (d->fmt == F_PCTINV) steps = -steps;         /* (right: more chance, less skipped) */
    if (d->fmt == F_INT && d->min == 0 && d->max == 999 && !d->names)   /* (beta92) RADIO's DIAL: a station a detent (it took
                                                         * 10; the owner: "no respondio el knob"), from the nearest one */
        return clamp((v + 5) / 10 * 10 + steps * 10, 0, 990);
    if (o)
        return o[clamp(enum_rank(d, v) - d->min + steps, 0, d->max - d->min)] + d->min;
    if (d->fmt == F_INT && d->names && (i = name_of(d, v, &k), k < w)) {   /* (p1, main 0.9.16) a name a detent (VOICE's
                                                         * THEME was 16 detents a name), onto its middle */
        i = (uint32_t)clamp((int32_t)i + steps, 0, (int32_t)k - 1);
        return d->min + (int32_t)((2u * i + 1u) * w / (2u * k));
    }
    return enum_step(d, v, clamp(v + steps, d->min, d->max));
}

static uint8_t fmt_named;        /* the last param_format was a name (F_ENUM, even "4"): ui_draw.c's digits do not roll it */

/* value string (<= 5 chars) and unit for a parameter value */
/* (V10.38, the user: a random INT out of tune spoils the song) an interval chosen at random (GEN, the sound dice):
 * unison, fourth, fifth or octave, up or down, within the parameter's range; semi_snap: the nearest of them */
static const int8_t SEMI_OK[9] = {0, 7, 12, -12, 5, -5, -7, 0, 7};
static int32_t semi_pick(uint32_t r, int32_t lo, int32_t hi)
{
    int32_t v = SEMI_OK[r % 9u];
    return v < lo || v > hi ? 0 : v;
}
static int32_t semi_snap(int32_t v)
{
    static const int8_t C[11] = {0, 5, -5, 7, -7, 12, -12, 19, -19, 24, -24};   /* (19: GLASS KEYS' octave and fifth) */
    uint32_t i;
    int32_t best = 0;
    for (i = 1; i < 11u; i++)
        if ((C[i] - v) * (C[i] - v) < (best - v) * (best - v))
            best = C[i];
    return best;
}
/* (V10.8.89, the owner: "una página GLOBAL ENVELOPE ... cada etapa del ADSR en off deje como están los canales y cada uno
 * aumenta proporcionalmente, por ejemplo el decay en todas las pistas") GLO > GLOBAL ENVELOPE: KNOB 1..4 ATTACK DECAY
 * SUSTAIN RELEASE, -19 .. 19 each, 0 (the middle) OFF: every track's ENV as it is. Each step one of the times' own steps
 * (ENV's knobs: 1 ms .. 10 s, x10000 over 127, so +k is every time x 10000^(k/127)): +19 x3.97, -19 x0.25, the same factor
 * on every track whatever its own value; SUSTAIN its level times that factor (up to the top). The ENV page's envelope of
 * every track (a synth's amplitude, and ENV DEST through it; a kit's ENV) and a kit's hits' DECAY (DECAY x1.5 in the kit's
 * own steps: 9 octaves over 127); ENV 2, the filters' and the operators' own envelopes as they are. Applied a block at a
 * time in the matrix's place (mod.c genv_mod, mod_begin): every knob OFF, nothing runs, the sound bit for bit. Kept with
 * the project ('G' 'E', project.c; absent: OFF) */
#define ID_GE0 0xB4u                                    /* (past OTT's ids, under DRONE CLAY's) */
#define GE_MAX 19
_Static_assert(P_COUNT < ID_GE0 && ID_GE0 + 4u <= 0xC0u, "GLOBAL ENV's ids past the parameters");
/* (beta36) EDIT > SOUND, SOUND 2 on DRUM-S: KNOB 1 the kit's sound (dl_lane), the others its own TUNE DECAY LEVEL, PAN
 * TONE SLOT (eng_drums.c ds_le) */
#define ID_DL0 0xB8u
_Static_assert(ID_GE0 + 4u <= ID_DL0 && ID_DL0 + 7u <= 0xC0u, "the sounds' ids between GLOBAL ENV's and GEN's");
static int16_t dl_lane;                                 /* the sound KNOB 1 picked (0 KICK .. 7 PERC) */
static const char *const N_DL_LANE[] = {"KICK", "SNARE", "CLAP", "CHAT", "OHAT", "TOM", "RIM", "PERC", 0};
static const param_desc_t DL_DESC[8] = {
    {"SOUND", F_ENUM, 0, 7, 0, N_DL_LANE}, {"TUNE", F_SEMI, -24, 24, 0, 0}, {"DECAY", F_BIPCT, -64, 63, 0, 0},
    {"LEVEL", F_BIPCT, -64, 63, 0, 0}, {"PAN", F_BIPCT, -64, 63, 0, 0}, {"TONE", F_BIPCT, -64, 63, 0, 0},
    {"SLOT", F_ENUM, 0, 16, 0, N_DS_TO},
    {"SYNTH", F_PCT, 0, 127, 0, 0},                     /* (beta121) SOUND 3: the hit rebuilt (eng_drums.c ds_syn) */
};
/* (beta42) EDIT > TRIM on the engines that record (a REC page: SAMPLER GRAIN DRUM-S INPUT): the slot's START and END (% of
 * it), SLOT (THIS: the one the track's REC records into), DO (OCT+: CUT keeps START .. END, SAVE the bank); UI's own, the
 * slot's picture over them (ui_play.c pm_trim; smp_bank.c tm_poll, smp.c smp_trim) */
#define ID_TM0 0xC4u
_Static_assert(ID_GN0 + 4u <= ID_TM0 && ID_TM0 + 4u <= 0xDFu, "TRIM's ids past GEN's");
static int16_t tm_v[4] = {0, 100, 0, 0};
static const char *const N_TM_SLOT[] = {"THIS", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14",
                                        "15", "16", 0};
static const char *const N_TM_DO[] = {"-", "CUT", "CHOP", "RESET", "SAVE", 0};   /* (beta79: the slot's whole care here) */
static const param_desc_t TM_DESC[4] = {
    {"START", F_PCT, 0, 100, 0, 0}, {"END", F_PCT, 0, 100, 100, 0}, {"SLOT", F_ENUM, 0, 16, 0, N_TM_SLOT},
    {"DO", F_ENUM, 0, 4, 0, N_TM_DO},
};
/* (beta42) EDIT > PUNCH on DRUM-S: PUNCH SNAP BOOM DRIVE, the part's (eng_drums.c ds_pk) */
#define ID_PK0 0xC8u
_Static_assert(ID_TM0 + 4u <= ID_PK0 && ID_PK0 + 4u <= 0xDFu, "PUNCH's ids past TRIM's");
static const param_desc_t PK_DESC[4] = {
    {"PUNCH", F_PCT, 0, 100, 0, 0}, {"SNAP", F_PCT, 0, 100, 0, 0}, {"BOOM", F_PCT, 0, 100, 0, 0}, {"DRIVE", F_PCT, 0, 100, 0, 0},
};
/* (beta86) EDIT > UNISON on every engine: DETUNE VOICES WIDTH MIX, the part's (ear.c un_v, ear_uni) */
#define ID_UN0 0xA8u
_Static_assert(P_COUNT < ID_UN0 && ID_UN0 + 4u <= 0xB0u, "UNISON's ids past the parameters, under OTT's");
static const param_desc_t UN_DESC[4] = {
    {"DETUNE", F_PCT, 0, 100, 0, 0}, {"VOICES", F_INT, 1, 4, 2, 0}, {"WIDTH", F_PCT, 0, 100, 60, 0}, {"MIX", F_PCT, 0, 100, 60, 0},
};
/* (beta44) EDIT > MORPH on SAMPLER GRAIN EXT: MORPH TO BLEND MOVE, the part's (ear.c mo_v, ear_morph) */
#define ID_MO0 0xCCu
_Static_assert(ID_PK0 + 4u <= ID_MO0 && ID_MO0 + 4u <= 0xDFu, "MORPH's ids past PUNCH's");
static const char *const N_MO_BL[] = {"XFADE", "LAYER", "RING", "FOLLOW", 0};
static const param_desc_t MO_DESC[4] = {
    {"MORPH", F_PCT, 0, 100, 0, 0}, {"TO", F_ENUM, 0, 15, 0, N_EAR_SLOT}, {"BLEND", F_ENUM, 0, 3, 0, N_MO_BL},
    {"MOVE", F_PCT, 0, 100, 0, 0},
};
/* (beta44) EDIT > RESAMPLE on the engines that record: SRC (a part, the main, the input) BARS TO (THIS: the track's REC
 * slot) and DO (OCT+: GO, at the next bar while playing); the REC page's RATE (smp_bank.c rs_poll) */
#define ID_RS0 0xD0u
_Static_assert(ID_MO0 + 4u <= ID_RS0 && ID_RS0 + 4u <= 0xDFu, "RESAMPLE's ids past MORPH's");
/* (beta79, the owner: "si es logico poner el rec adentro de los engines o deberia ser su propio ...") SAVE > SAMPLES: the
 * one recorder of the sixteen slots every engine plays (SAMPLER its SLOT, DRUM-S its KIT, GRAIN, RADIO): SLOT (shared
 * with TRIM's), SRC (THIS: the selected track), BARS, RATE; OCT+ records (smp_bank.c rs_poll), OCT- calls it off. The
 * engines' own REC pages gone. (Its ids RESAMPLE's: SRC BARS SLOT RATE) */
static int16_t rs_v[4] = {1, 2, 0, 4};
enum { SG_NONE, SG_REC, SG_STOP, SG_DO, SG_KREC, SG_KCHOP };   /* (smp_go: what the main loop does next) */
static uint8_t smp_go, smp_go_k, smp_go_bars = 0xFFu, smp_go_rate, srec_sync = 1u;   /* (beta102: RADIO's capture: its
                                                         * BARS (0xFF: SAMPLES'), RATE, and the bars its start waits for) */                        /* OCT+ / OCT- on SAMPLES and TRIM, RADIO's capture into smp_go_k
                                                         * (ui_input.c; smp_bank.c smp_go_poll) */
static const param_desc_t RS_DESC[4] = {
    {"SRC", F_ENUM, 0, 9, 1, N_REC_SRC}, {"BARS", F_ENUM, 0, 5, 2, N_REC_BARS}, {"SLOT", F_ENUM, 0, 15, 0, N_EAR_SLOT},
    {"RATE", F_ENUM, 0, 5, 4, N_REC_RATE},
};
/* (beta46) FX > SLICER in SEQ (slicer.c sq_*): SL STEP (STEP, its RPT, MOD 1, MOD 2), SL STEP 2 (STEP, MOD 3, MOD 4,
 * LOAD: a factory pattern, OCT+); the SLICER page's PAT is LEN there, DEPTH its MIX */
#define ID_SQ0 0xD4u
#define ID_DFZ (ID_SQ0 + 6u)                            /* (beta123) DRUM-S's FREEZE (the SLICER's SEQ gone) */
static const param_desc_t DFZ_DESC = {"FREEZE", F_PCT, 0, 127, 0, 0};
_Static_assert(ID_RS0 + 4u <= ID_SQ0 && ID_SQ0 + 7u <= 0xDFu, "SEQ's ids past RESAMPLE's");
#define SQ_N 16u
static int16_t sq_v[SQ_N][5];           /* each step: RPT (0 OFF), its four modifiers (slicer.c SQM_*; project.c 'S' 'Q') */
static int16_t sq_len = 16;             /* LEN: the steps played */
static int16_t sq_ui[2] = {1, 0};       /* the step shown (1..16), LOAD's pick */
static const char *const N_SQRPT[] = {"OFF", "2", "3", "4", "6", "8", "12", "16", 0};
static const char *const N_SQM[] = {"--", "HALF", "STOP", "REV", "SCR", "SPD", "CHOP", "GATE", "DEC", "LPF", "PAN", "CRU", 0};
static const char *const N_SQPRE[] = {"ROLL", "HALF", "STOP", "REV", "SCRATCH", "GATE", "GATE RPT", "STACK", 0};
static const param_desc_t SQ_DESC[9] = {
    {"STEP", F_INT, 1, 16, 1, 0}, {"RPT", F_ENUM, 0, 7, 0, N_SQRPT}, {"MOD 1", F_ENUM, 0, 11, 0, N_SQM},
    {"MOD 2", F_ENUM, 0, 11, 0, N_SQM}, {"MOD 3", F_ENUM, 0, 11, 0, N_SQM}, {"MOD 4", F_ENUM, 0, 11, 0, N_SQM},
    {"LOAD", F_ENUM, 0, 7, 0, N_SQPRE}, {"LEN", F_INT, 1, 16, 16, 0}, {"MIX", F_PCT, 0, 127, 127, 0},
};
#define ID_EQ0 0xE0u
static const param_desc_t EQ_DESC[8] __attribute__((section(".rodata.tape"))) = {   /* (V10.8.89: GLOBAL ENVELOPE's after
                                                         * the EQ's, ENV's names and icons; flash: one table, one store) */
    PD("LOW", F_INT, -12, 12, 0), PD("LO MID", F_INT, -12, 12, 0), PD("HI MID", F_INT, -12, 12, 0), PD("HIGH", F_INT, -12, 12, 0),
    PD("ATK", F_INT, -GE_MAX, GE_MAX, 0), PD("DEC", F_INT, -GE_MAX, GE_MAX, 0), PD("SUS", F_INT, -GE_MAX, GE_MAX, 0),
    PD("REL", F_INT, -GE_MAX, GE_MAX, 0)};
#define GENV_DESC (EQ_DESC + 4)
static union { int16_t v[8]; uint32_t w[4]; } eqg __attribute__((section(".bss.tape")));   /* (out of the merged statics, as
                                                         * fx.c's djf) the master's EQ, then GLOBAL ENVELOPE's four */
#define eq_v eqg.v
#define genv_v (eqg.v + 4)
#define GENV_ON (eqg.w[2] | eqg.w[3])                   /* (a knob of GLOBAL ENVELOPE off its middle) */
static const uint8_t GENV_F[GE_MAX + 1] __attribute__((section(".rodata.tape"))) =   /* 10000^(k/127), Q6 */
    {64, 69, 74, 80, 86, 92, 99, 106, 114, 123, 132, 142, 153, 164, 177, 190, 204, 220, 236, 254};
static void param_format(const param_desc_t *d, int32_t v, char *val, const char **unit)
{
    *unit = "";
    fmt_named = d->fmt == F_ENUM;
    if (d == &GP[G_CLOCK] && v == 1) {                  /* (V10.37) CLOCK USB+BT on a card: USB, +BT as its unit */
        str_cpy(val, "USB", 6);
        *unit = "+BT";
        fmt_named = 1;
        return;
    }
    if (d == &TP[P_LPHASE] && v < 0) {                  /* (0.6.51) the LFO's PHASE FREE */
        str_cpy(val, "FREE", 6);
        fmt_named = 1;
        return;
    }
    if (d->fmt == F_REG64) {                            /* (V10.6d) ANIMAL's SIZE: semitones from the key */
        static const param_desc_t SEMI = {0, F_SEMI, 0, 0, 0, 0};
        d = &SEMI;
        v = 64 - v;
    }
    if (d >= GENV_DESC && d < GENV_DESC + 4) {          /* (V10.8.89) GLOBAL ENV: OFF, else its factor x0.25 .. x3.97 */
        int32_t f = GENV_F[v < 0 ? -v : v];
        fmt_named = 1;
        str_cpy(val, "OFF", 6);
        if (v) {
            val[0] = 'x';
            val[1] = '0';                               /* (x0.25: under 1 its 0) */
            fmt_fix(val + 1 + (v < 0), v > 0 ? (f * 100 + 32) >> 6 : (6400 + f / 2) / f, 2);
        }
        return;
    }
    switch (d->fmt) {
    case F_PCT:                                     /* a 0..100 range (SWG) is its value, others a share of 127 */
        fmt_int(val, d->max == 100 || d->max == 120 ? v : (v * 100 + 63) / 127);   /* (0.6.86: DLY FEEDBK 0..120 %, 100 the
                                                                              * loop's gain 1) */
        *unit = "%";
        break;
    case F_PCTINV:
        fmt_int(val, ((d->max - v) * 100 + 63) / 127);
        *unit = "%";
        break;
    case F_BIPCT:
        fmt_int(val, v * 100 / 64);
        if (v > 0) {
            char t[8];
            fmt_int(t, v * 100 / 64);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        }
        *unit = "%";
        break;
    case F_TIME: {
        uint32_t ms10 = TIME_MS_X10_AT(v);
        if (ms10 < 100u) {
            fmt_fix(val, (int32_t)ms10, 1);
            *unit = "ms";
        } else if (ms10 < 10000u) {
            fmt_int(val, (int32_t)((ms10 + 5u) / 10u));
            *unit = "ms";
        } else {
            fmt_fix(val, (int32_t)(ms10 / 100u), 2);
            if (ms10 >= 100000u)
                fmt_fix(val, (int32_t)(ms10 / 1000u), 1);
            *unit = "s";
        }
        break;
    }
    case F_LFOHZ: {
        uint32_t h = LFO_HZ_X100[v & 127];
        if (v < 0) {                                    /* (0.6.51) the LFO in time */
            str_cpy(val, str_nth(N_LSYNC, (uint32_t)(-v - 1) % 14u), 6);
            break;
        }
        if (h < 1000u)
            fmt_fix(val, (int32_t)h, 2);
        else
            fmt_fix(val, (int32_t)(h / 10u), 1);
        *unit = "Hz";
        break;
    }
    case F_CUTOFF: {
        uint32_t h = CUTOFF_HZ[v & 127];
        if (h < 1000u) {
            fmt_int(val, (int32_t)h);
            *unit = "Hz";
        } else {
            fmt_fix(val, (int32_t)(h / 100u), 1);
            *unit = "kHz";
        }
        break;
    }
    case F_DB:
        if (v <= 0) {
            str_cpy(val, "OFF", 6);
        } else {
            fmt_fix(val, LEVEL_DB_X10_AT(v), 1);
            *unit = "dB";
        }
        break;
    case F_SEMI:
        fmt_int(val, v);
        if (v > 0) {
            char t[8];
            fmt_int(t, v);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        }
        *unit = "st";
        break;
    case F_ENUM:
        str_cpy(val, desc_nm(d, v < d->min ? d->min : v <= d->max ? v : d->max), 6);   /* (WAVE:
                                                         * a U7 / U8 stored before plays SINE, shown so) */
        break;
    case F_BPM:
        fmt_int(val, v);
        *unit = "BPM";
        break;
    case F_NOTE:
        str_cpy(val, NOTE_NM(v % 12), 6);
        break;
    case F_ONOFF:
        str_cpy(val, N_ONOFF[v ? 1 : 0], 6);
        break;
    case F_STEPS:
        fmt_int(val, v);
        *unit = "STEP";
        break;
    default:
        if (d->names) {                               /* F_INT with a 0-terminated name list: the range */
            uint32_t k;                               /* split evenly over the names (engine desc hooks) */
            str_cpy(val, desc_nm(d, (int32_t)name_of(d, v, &k)), 6);
        } else {
            fmt_int(val, v);
        }
        if (desc_unit(d))                             /* (F_INT_CT ..: its unit) */
            *unit = desc_unit(d);
        break;
    }
}

/* ------------------------------------------------------------ pages --- */
enum { FAM_HOME, FAM_ENV, FAM_LFO, FAM_FX, FAM_SCL, FAM_EDIT, FAM_GLO, FAM_SAVE, FAM_ARP, FAM_SEQ, FAM_TRK,
       FAM_COUNT };
enum { SC_TRACK, SC_GLOBAL, SC_ENGINE, SC_STEP, SC_TRK };   /* SC_TRK: the TRACKS page (ui_input.c tracks_edit) */
enum { GR_NONE, GR_ADSR, GR_LFO, GR_STEPS, GR_ARP, GR_SCALE, GR_FX, GR_ROLL, GR_BROWSE, GR_SLOTS, GR_USER, GR_TRK,
       GR_SLCR, GR_MOD, GR_PATS, GR_SONG, GR_TOOLS, GR_CHANCE, GR_MOTION, GR_EVENTS, GR_DXSND, GR_MSEQ, GR_SLPIT,
       GR_FMOP, GR_FMOP2, GR_FMENV,
       GR_COMP, GR_EUCLID, GR_MORPH, GR_DXIMG, GR_FUGUE, GR_SHAPE, GR_PUNCH, GR_BUSES, GR_FOCUS, GR_STAGE,
       GR_LYRIC, GR_GCOMP, GR_LIVE, GR_SCENE, GR_SONGSAVE, GR_SPLIT, GR_SPLIT2, GR_LYRSTEP, GR_TRACKGEN, GR_SWARM, GR_HARM, GR_CLAY, GR_GEN, GR_RADIO };   /* append only */   /* (0.8.5:
                                                         * LENTE's EDIT > FOCUS, ENV > STAGE) */   /* (0.6.99) FX > PUNCH: the punch-in lane */   /* (JIANT 0.6.39) SEQ > COMP: the step components (ui_input.c comp_*, ui_graph.c graph_comp) */   /* (JIANT 0.6.10, from Felucca 1.5: FM6's operator pages, ui_fm6op.c) */

typedef struct {
    const char *title;
    uint8_t fam, scope, graph;
    uint8_t id[4];               /* param ids; 0xFF = empty slot */
} page_t;

/* (0.6.18) GLO > SYSTEM's TRKS: how many tracks play, the setting of MENU > AUDIO > TRACKS (ui.c ui_rec_prefs bit 7,
 * kept with the settings, not in the song). An id past the globals (no song.g of its own): trks_ui mirrors the setting
 * (ui.c rp_apply), a turn writes it back (ui_input.c knob_turn) */
#define G_TRKS 0xFEu
static const param_desc_t TRKS_DESC = PEN("TRACKS", N_TRKS, 0);
static int16_t trks_ui;
/* (0.6.30) .. and LOAD, next to it (ui.c ui_load, voice.c sys_load): the heavy parts lightened or gone while they
 * sound, ECO the lightest. load_ui mirrors it as trks_ui does */
#define G_LOADP 0xFDu
/* (0.7.6) a track page's slot holding the global ALL TR (G_STRN): SCL's KNOB 4, where TRANS was (page_desc) */
#define ID_ALLTR 0xFCu
#define ID_DNZ 0xE5u                                    /* (V10.8.36) a track's DIST NOISE (fx.c dnz_v) */
extern int16_t dnz_v[NTRK];
#define ID_CMIX 0xE6u                                   /* (V10.8.36) FX > CHORUS's MIX (fx.c cho_mix); both in MUTATE's old ids */
extern int16_t cho_mix;
extern int16_t fx_gt[2];                                /* (V10.8.44) FX > REVERB's and FX > DLY's GATE (fx.c) */
#define GATE_PG(pg) ((pg)->fam == FAM_FX && (pg)->scope == SC_GLOBAL && ((pg)->id[0] == G_RTYPE || (pg)->id[0] == G_DTIME))
#define ID_GTR 0xE4u                                    /* (V10.8.74, the owner) FX > GATE: KNOB 1 the reverb's GATE, KNOB 2 */
#define ID_GTD 0xE7u                                    /* the delay's (fx_gt[0], [1]; MUTATE's old ids, as DNZ and CMIX) */
#define ID_GAIN 0xDFu                                   /* (V10.7.64) a track's GAIN (trk_gain) */
static int16_t trk_gain[NTRK] __attribute__((section(".bss.tape")));   /* (V10.7.64, the owner: GAIN, not DRIVE)
                                                         * 0..12 dB clean on the track's level (fx.c) */
static const uint16_t TGAIN_Q12[13] = {4096, 4596, 5157, 5786, 6492, 7284, 8173, 9170, 10289, 11544, 12953, 14533, 16306};
static const char *const N_LOAD[] = {"ECO", "LITE", "FULL"};
static const param_desc_t LOAD_DESC = PE("LOAD", N_LOAD, 2);
static int16_t load_ui;
/* (0.9.18) the LFO's MODE TRIG / FREE (LFO KNOB 3) and its PHASE (LFO 2 KNOB 1): views of P_LPHASE, whose -1 has been FREE
 * since 0.6.51 (stored as ever: every project and preset opens as it was). page_desc reads them into lmode_ui / lphase_ui,
 * a turn writes P_LPHASE back (ui_input.c lfo_view_put). FREE keeps no phase: the one TRIG had stays in lfo_ph_mem
 * (RAM, a track each) for TRIG again, and PHASE turned in FREE moves only that (shown dimmed) */
#define ID_LMODE 0xFBu
#define ID_LPHS 0xFAu
static const param_desc_t LFO_MODE_DESC = PEN("MODE", N_LMODE, 0);
static const param_desc_t LFO_PHASE_DESC = PD("PHASE", F_INT, 0, 127, 0);
static int16_t lmode_ui, lphase_ui;
/* (0.9.9-snd8) the master's TAPE (FX > TAPE): its DRIVE and WOW, 0..100 (fx.c tape_block). Not song globals: song_t's size
 * is the sound's (its fields' offsets in the recorded code); a project keeps them (project.c 'T' 'P') */
#define ID_TAPE 0xF8u
#define ID_TWOW 0xF9u
static const param_desc_t TAPE_DESC __attribute__((section(".rodata.tape"))) = PD("TAPE", F_PCT, 0, 100, 0);
static const param_desc_t TWOW_DESC __attribute__((section(".rodata.tape"))) = PD("WOW", F_PCT, 0, 100, 0);   /* (their own
                                                         * section: out of the merged constants, whose places are recorded) */
static int16_t tape_v[2] __attribute__((section(".bss.tape")));
/* (p9, the owner: "a light 4-band EQ on the master, to refine the song") FX > EQ: LOW (under ~200 Hz), LO MID (200 Hz ..
 * 1 kHz), HI MID (1 .. 4 kHz), HIGH (over 4 kHz), -12 .. +12 dB each (fx.c eq_block; all 0: not run). Kept with the
 * project ('E' 'Q', project.c proj_eq) */
#define MX_N 16u                                        /* (V10.7.59) the MACROS' routes (mod.c); (V10.8.7) 16, shared */
#define MX_OLD 8u                                       /* (the first eight: project.c's 'M' 'X' block, the rest 'M' 'Y') */
typedef struct { uint8_t m, d; int8_t a; } mx_t;
static mx_t mx_r[MX_N];
/* (V10.8.7, the owner) FX > MACROS: KNOB 1 the macro (M1..M4), 2 a destination, 3 how much that macro moves it (0: none;
 * the destinations add up, a macro moves as many as it is given), 4 its next destination set (the count shown) */
#define ID_MX0 0xECu
static const param_desc_t MX_DESC[4] = {PEN("MACRO", N_MXM, 0), PEN("DEST", N_MDST, 0), PD("AMOUNT", F_BIPCT, -128, 127, 0),
                                        PD("DESTS", F_INT, 0, MX_N, 0)};
static int16_t mx_ui[4] = {0, 2, 0, 0};                 /* (the macro, the destination: MD_CUT; the views) */
/* (V10.7.62, the owner: "the tracks interacting, completely audible, as light as it can be") LIFE: HOME > LIFE, ECO's
 * second page: each track moved by the others' sound, a block late (mod.c life_block): KNOB 1 FILTER (a kit's hits close
 * the others' filter, a voice's open it), 2 TIMBRE (the same on the shape), 3 PUMP (a kit's hits duck the others' level),
 * 4 FX (the reverb and delay sends breathe). All 0: nothing runs, the sound bit for bit as before. Kept with the project
 * ('L' 'F', project.c) */
static const param_desc_t LIFE_DESC[4] = {PD("FILTER", F_PCT, 0, 100, 0), PD("TIMBRE", F_PCT, 0, 100, 0),
                                          PD("STEREO", F_PCT, 0, 100, 0), PD("FX", F_PCT, 0, 100, 0)};   /* (V10.8.64: STEREO, was PUMP) */
static int16_t life_v[4] __attribute__((section(".bss.tape")));
/* (V10.8.56, the owner: "visuales random en HOME") HOME > VISUAL, BEING's second page, and the screensaver (ui.c scr_*): a
 * figure from a seed (OCT+ a new one), drawn with the creatures' pieces (ui_lzhome.c vis_fig): KNOB 1 COMPLEX (how many
 * pieces), 2 WOBBLE (the circles' deformation), 3 PALETTE, 4 REACT (how much it follows the sound). Not saved */
static const param_desc_t VIS_DESC[4] = {PD("DENSITY", F_PCT, 0, 100, 0), PD("WOBBLE", F_PCT, 0, 100, 0),
                                         PEN("PALETTE", N_VPAL, 0), PD("REACT", F_PCT, 0, 100, 0)};
static int16_t vis_v[4] __attribute__((section(".bss.tape")));
static uint16_t vis_seed __attribute__((section(".bss.tape")));   /* (0: not set yet: vis_fig sets the knobs' defaults) */
/* (V10.8.71, JIANT BYTE 43923fd4's, GPL) FX > OTT, a track each (fx.c ott_block): DEPTH (0: off, the track's chain as
 * before, bit for bit, not run), TIME (the envelopes' release, the attack's index 50 under it; V10.8.72: 48, ~32 ms back and 1 ms up, pumping with
 * the kick; a V10.8.71 file's TIME, kept less its default, comes 24 lower), UP/DN (- less upward, + less downward), X-OVER (the two bands' split). Not track parameters (as DIST's NOISE): kept with the project ('O' 'T',
 * project.c: each less its default, so the four are kept whatever DEPTH is; without it: these defaults, OTT off) and a
 * user preset's sound (upreset.c UP_OT_AT). Ids past the parameters, under DRONE CLAY's (no editor command: the
 * Studio protocol as it was) */
#define ID_OT0 0xB0u
enum { OT_DEPTH, OT_TIME, OT_UPDN, OT_XO, OT_N };
_Static_assert(P_COUNT < ID_OT0 && ID_OT0 + OT_N <= ID_GE0 && MOT_DJF < ID_OT0, "OTT's ids between the parameters and GLOBAL ENV's");
static const param_desc_t OTT_DESC[OT_N] __attribute__((section(".rodata.tape"))) = {
    PD("DEPTH", F_PCT, 0, 100, 0), PD("TIME", F_TIME, 30, 100, 48), PD("UP/DN", F_BIPCT, -64, 63, 0),
    PD("X-OVER", F_CUTOFF, 15, 100, 37)};
static int16_t ott_v[NTRK][OT_N] __attribute__((section(".bss.tape")));   /* (out of the merged statics) */
static __attribute__((noinline)) void ott_put(uint32_t k, const int8_t *v)   /* track k's OTT from v, each less its
                                                         * default (clamped), or (v 0) off at its defaults */
{
    uint32_t i;
    for (i = 0; i < OT_N; i++)
        ott_v[k % NTRK][i] = (int16_t)clamp(OTT_DESC[i].def + (v ? v[i] : 0), OTT_DESC[i].min, OTT_DESC[i].max);
}
static void ott_defaults(void) { uint32_t k; for (k = 0; k < NTRK; k++) ott_put(k, 0); }   /* every track's OTT off */
static __attribute__((noinline)) void ott_get(uint32_t k, int8_t *v)   /* .. and back: each less its default */
{
    uint32_t i;
    for (i = 0; i < OT_N; i++)
        v[i] = (int8_t)(ott_v[k % NTRK][i] - OTT_DESC[i].def);
}
static uint8_t lfo_ph_mem[NTRK];
static int lfo_mode_of(const track_t *t) { return t->p[P_LPHASE] < 0; }   /* 1 FREE */
/* (deadcode) a page no chain shows any more keeps its row (the index, its ids for the section's masks), its title
 * empty: ui.c page_visible hides every page without one */
static const page_t PAGES[] = {
    {"ENV", FAM_ENV, SC_TRACK, GR_ADSR, {P_ATK, P_DEC, P_SUS, P_REL}},
    {"ENV DEST", FAM_ENV, SC_TRACK, GR_NONE, {P_ED_FLT, P_ED_PIT, P_ED_SHP, P_ELOOP}},   /* JIANT 0.4: LOOP */
    {"LFO", FAM_LFO, SC_TRACK, GR_LFO, {P_LRATE, P_LWAVE, ID_LMODE, P_LFADE}},   /* (0.9.18: MODE where PHASE was) */
    {"LFO DEST", FAM_LFO, SC_TRACK, GR_NONE, {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP}},
    {"MOD", FAM_LFO, SC_TRACK, GR_MOD, {0xFF, P_M1SRC, P_M1DST, P_M1AMT}},   /* KNOB 1: the slot (mod_ui_slot) */
    {"MACROS", FAM_FX, SC_GLOBAL, GR_NONE, {ID_MX0, ID_MX0 + 1u, ID_MX0 + 2u, ID_MX0 + 3u}},   /* (V10.7.59) the MACROS'
                                                         * own matrix (mod.c mx_r), beside the tracks' */
    {"MSEQ", FAM_LFO, SC_TRACK, GR_MSEQ, {0xFF, P_MS0, P_MSLEN, P_MSSLW}},   /* JIANT: KNOB 1 the step (ms_ui_step) */
    {"MSEQ 2", FAM_LFO, SC_TRACK, GR_NONE, {P_MSDIV, 0xFF, 0xFF, 0xFF}},
    {"FX", FAM_FX, SC_TRACK, GR_FX, {P_DIST, P_DLY, P_REV, P_CHOR}},   /* (JIANT EAR: DIST DELAY SPACE CHORUS, the mock-up's) */   /* (codex/coherence) SENDS: the sends; (V10.7.58,
                                                         * the owner) DIST back on KNOB 4 (and on its own page) */
    {"MASTER", FAM_FX, SC_GLOBAL, GR_NONE, {G_CLIP, G_PUNCH, G_DUCK, G_DREL}},   /* JIANT: clipper, drum bus, ducking;
                                                         * (0.7.6) FX's second page, at hand (was after SL PITCH) */
    {"TAPE", FAM_FX, SC_GLOBAL, GR_NONE, {ID_TAPE, ID_TWOW, 0xFF, 0xFF}},
    {"EQ", FAM_FX, SC_GLOBAL, GR_NONE, {ID_EQ0, ID_EQ0 + 1u, ID_EQ0 + 2u, ID_EQ0 + 3u}},   /* (p9) the master's EQ, last */   /* (0.9.9-snd8) the master's tape, after MASTER */
    {"DIST", FAM_FX, SC_TRACK, GR_NONE, {P_DIST, P_DTYPE, P_DTONE, ID_DNZ}},   /* (V10.8.36) NOISE */   /* JIANT: the drive's type and tone */
    {"AUTO PAN", FAM_FX, SC_TRACK, GR_NONE, {P_APDEP, P_APRATE, P_APSYNC, P_APWAVE}},   /* (JIANT 0.6.9) the track's pan swung */
    {"BUSES", FAM_FX, SC_GLOBAL, GR_BUSES, {G_DMIX, G_RSIZE, G_CDEPTH, G_SLDEP}},   /* (0.8.5) FX's lens: the buses' main values */
    {"DLY", FAM_FX, SC_GLOBAL, GR_NONE, {G_DTIME, G_DFDBK, G_DCOLOR, G_DMIX}},
    {"DLY 2", FAM_FX, SC_GLOBAL, GR_NONE, {G_WIDTH, G_DPIT, G_DSPRY, G_DMOD}},
    {"DLY 3", FAM_FX, SC_GLOBAL, GR_NONE, {G_DTYPE, G_DPING, G_DDRV, G_DRTIM}},   /* (0.6.90) ANALOG / DIGITAL, PING-PONG */   /* JIANT: width, the grains (0.4: the low cut
                                                                                 * in DLY's TONE; G_DHPF stored, unused) */
    {"REVERB", FAM_FX, SC_GLOBAL, GR_NONE, {G_RTYPE, G_RSIZE, G_RDAMP, G_RPRE}},   /* TYPE: ROOM / SPRING */
    {"REVERB 2", FAM_FX, SC_GLOBAL, GR_NONE, {G_RMOD, G_RRATE, G_RFILT, G_RWIDE}},   /* JIANT: modulation, tone, width */
    {"GATE", FAM_FX, SC_GLOBAL, GR_NONE, {ID_GTR, ID_GTD, 0xFF, 0xFF}},   /* (V10.8.74, the owner: "es ridículo un comando
                                                         * tan raro") the reverb's and the delay's GATE on a page of their
                                                         * own, after REVERB 2 (REVERB's group: its third); OCT+ + KNOB 4
                                                         * on REVERB / DLY still turns them */
    {"CHORUS", FAM_FX, SC_GLOBAL, GR_NONE, {G_CRATE, G_CDEPTH, G_CSTER, ID_CMIX}},   /* (V10.8.36) MIX */   /* (0.6.9: STEREO) */
    /* (0.6.81) the SLICER after the buses, before MASTER: DELAY, REVERB and CHORUS nearer at hand */
    {"" /* SLICER (beta121: the punch-in keys GATE STUTTER) */, FAM_FX, SC_GLOBAL, GR_SLCR, {G_SLMODE, G_SLPAT, G_SLRATE, G_SLDEP}},   /* (0.6.3) one, on a bus */
    {"" /* SL STEP (beta121: the punch-in keys GATE STUTTER) */, FAM_FX, SC_GLOBAL, GR_SLCR, {ID_SQ0, ID_SQ0 + 1u, ID_SQ0 + 2u, ID_SQ0 + 3u}},   /* (JIANT EAR beta46) SEQ's
                                                         * steps (only in SEQ: ui.c page_visible) */
    {"" /* SL STEP 2 (beta121: the punch-in keys GATE STUTTER) */, FAM_FX, SC_GLOBAL, GR_SLCR, {ID_SQ0, ID_SQ0 + 4u, ID_SQ0 + 5u, ID_SQ0 + 6u}},
    {"" /* SL BUS (beta121: the punch-in keys GATE STUTTER) */, FAM_FX, SC_GLOBAL, GR_SLCR, {G_SLT1, G_SLT1 + 1, G_SLT1 + 2, G_SLT1 + 3}},   /* what goes in */
    {"" /* SL BUS 2 (beta121: the punch-in keys GATE STUTTER) */, FAM_FX, SC_GLOBAL, GR_SLCR, {G_SLT1 + 4, G_SLT6, G_SLFX, 0xFF}},
    {"" /* SL PITCH (beta121: the punch-in keys GATE STUTTER) */, FAM_FX, SC_GLOBAL, GR_SLPIT, {0xFF, G_SLP0, G_SLPLEN, G_SLPQ}},   /* KNOB 1 the step (sl_ui_step) */
    {"PUNCH IN", FAM_FX, SC_GLOBAL, GR_PUNCH, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (V10.7.66, the owner) KNOB 1..4 the MACROS M1..M4
                                                         * (ui_input.c, ui_draw.c), OCT+ the punch-in editor */
    {"SCL", FAM_SCL, SC_TRACK, GR_SCALE, {P_ROOT, P_SCALE, P_QUANT, ID_ALLTR}},   /* (JIANT: ROOT, SCALE every melodic track's;
                                                         * 0.7.6: ALL TR, the global, where TRANS was: SCL 2 gone) */
    {"CHORD", FAM_SCL, SC_TRACK, GR_NONE, {P_CHRD, P_CVOI, P_CSTR, P_TRANS}},   /* (V10.8.38, the owner: TRANS, KNOB 4) */   /* (0.6.81) a key plays a chord (seq.c) */
    {"HARMONY", FAM_SCL, SC_GLOBAL, GR_HARM, {G_HPROG, G_HLEN, G_HEVO, G_HSKIP}},   /* (V10.7.66, the owner) a progression
                                                         * every melodic sequence follows (seq.c hm_shift) */
    {"SCENE", FAM_SCL, SC_TRACK, GR_SCENE, {ID_SC0, ID_SC0 + 1u, ID_SC0 + 2u, ID_SC0 + 3u}},   /* (V10.25) the multitimbral
                                                         * mode: SCENE, TRACK, ROLE, CHORD (ui_scene.c) */
    {"EDIT 1", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E0, P_E1, P_E2, P_E3}},
    {"EDIT 2", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E4, P_E5, P_E6, P_E7}},
    {"WORDS", FAM_EDIT, SC_TRACK, GR_LYRIC, {P_VLANG, P_VLYR, P_VCONS, 0xFF}},   /* (0.8.5) VOICE: LANG LYRIC, (V10.6y) CONS
                                                         * where POS was (POS: EDIT 1's KNOB 1, LANG on), OCT+ TYPE
                                                         * (the lyric on the NAME screen, ui_name.c) */
    /* (V10.7.60, the owner: fewer pages) MORE, the voices' last page: an engine's few extras (MATH BYTE's RESTART; ANALOG
     * and PHASE's MORPH DRIFT; WHEEL's ROTOR DEPTH DUST) with UNISON and VEL; one MORE an engine (page_visible). ALLOC
     * and NOTE PRIO off the panel (kept: the editor, NRPN, the projects) */
    {"MORE", FAM_EDIT, SC_TRACK, GR_NONE, {P_LRTRG, P_MTIME, P_MALGB, P_MMRPH}},   /* (V10.7.64: UNISON VEL on PLAY; math-pitch:
                                                         * MATH's TIME by RESTART; byte-morph: BYTE's ALGO B, MORPH) */
    {"MORE", FAM_EDIT, SC_TRACK, GR_MORPH, {P_MORPH, P_DRIFT, 0xFF, 0xFF}},   /* (V10.8.44: GAIN on LEVEL) */   /* (V10.7.64: ANALOG's GAIN, its DRIVE off the panel) */   /* (0.6.45) the wave morphs;
                                                         * (0.7.8) DRIFT: the voices wander */
    {"MORE", FAM_EDIT, SC_TRACK, GR_NONE, {P_WRDEP, P_WDUST, 0xFF, 0xFF}},   /* (0.7.8) WHEEL: the rotor's depth, DUST */
    /* (JIANT 0.6.54) DRUM: the whole kit first (KIT = EDIT 1, KIT 2 = EDIT 2, KIT 3, X-MOD, FILTER), then a sound
     * (SOUND 1..4, KNOB 1 the sound on each), (0.6.58) then the volumes (LEVELS, LEVELS 2); (0.7.8) STEREO after X-MOD */
    {"" /* KIT 3 */, FAM_EDIT, SC_TRACK, GR_DXIMG, {0xFF, 0xFF, 0xFF, 0xFF}},     /* TONE's BP and FEEDBK (the kit's) */
    {"" /* KIT 4 */, FAM_EDIT, SC_TRACK, GR_DXIMG, {0xFF, 0xFF, 0xFF, 0xFF}}, /* KEY MAP (KNOB 2; V10.6o: ACOUST gone) */
    {"X-MOD", FAM_EDIT, SC_TRACK, GR_DXSND, {0xFF, 0xFF, 0xFF, 0xFF}},     /* (JIANT 0.5.1) the kit's LFO on MORPH, RAND */
    {"" /* STEREO */, FAM_EDIT, SC_TRACK, GR_DXIMG, {P_DXIMG, 0xFF, 0xFF, 0xFF}}, /* (0.6.58) IMAGE: the kit's stereo placings; (0.7.8)
                                                         * with the kit's pages, before the sounds (the volumes last) */
    {"OPERATOR", FAM_EDIT, SC_TRACK, GR_FMOP, {0xFF, 0xFF, 0xFF, 0xFF}},    /* FM6 only: KNOB 1 the operator, then its */
    {"OP ENV", FAM_EDIT, SC_TRACK, GR_FMENV, {0xFF, 0xFF, 0xFF, 0xFF}},     /* bytes of the track's patch (ui_fm6op.c): */
    {"OPERATOR 2", FAM_EDIT, SC_TRACK, GR_FMOP2, {0xFF, 0xFF, 0xFF, 0xFF}}, /* CRS FINE LEVEL / STG RATE LEVEL / MODE DTUN VEL */
    {"FILTER", FAM_EDIT, SC_TRACK, GR_NONE, {P_FTYPE, P_E4, P_E5, P_SIMG}},   /* (V10.7.64, the owner: IMAGE up front, DRV off the panel) */   /* (JIANT 0.5) ANALOG: TYPE CUT RES DRV */
    {"FILTER", FAM_EDIT, SC_TRACK, GR_NONE, {P_FTYPE, P_FCUT, P_FRES, P_SIMG}},   /* (V10.7.64: IMAGE; the DIST SENDS's only) */   /* .. every other engine's (on the part;
                                                         * DRV: the part's DIST, after it) */
    {"SOUND", FAM_EDIT, SC_TRACK, GR_NONE, {ID_DL0, ID_DL0 + 1u, ID_DL0 + 2u, ID_DL0 + 3u}},   /* (beta36) DRUM-S: a sound of
                                                         * the kit (KNOB 1), its TUNE DECAY LEVEL */
    {"SOUND 2", FAM_EDIT, SC_TRACK, GR_NONE, {ID_DL0, ID_DL0 + 4u, ID_DL0 + 5u, ID_DL0 + 6u}},   /* .. its PAN TONE SLOT */
    {"PUNCH", FAM_EDIT, SC_TRACK, GR_NONE, {ID_PK0, ID_PK0 + 1u, ID_PK0 + 2u, ID_PK0 + 3u}},   /* (beta42) DRUM-S: PUNCH
                                                         * SNAP BOOM DRIVE */
    {"UNISON", FAM_EDIT, SC_TRACK, GR_NONE, {ID_UN0, ID_UN0 + 1u, ID_UN0 + 2u, ID_UN0 + 3u}},   /* (beta86) every engine: the analog detune */
    {"MORPH", FAM_EDIT, SC_TRACK, GR_NONE, {ID_MO0, ID_MO0 + 1u, ID_MO0 + 2u, ID_MO0 + 3u}},   /* (beta44) SAMPLER GRAIN
                                                         * EXT: MORPH TO BLEND MOVE */
    {"SAMPLES", FAM_SAVE, SC_GLOBAL, GR_NONE, {ID_RS0 + 2u, ID_RS0, ID_RS0 + 1u, ID_RS0 + 3u}},   /* (beta79) the recorder: SLOT SRC BARS RATE */
    {"TRIM", FAM_SAVE, SC_GLOBAL, GR_NONE, {ID_TM0, ID_TM0 + 1u, ID_RS0 + 2u, ID_TM0 + 3u}},   /* (beta79) the slot: START END SLOT DO
                                                         * END, SLOT, DO: CUT, SAVE */
    {"SOUND 3", FAM_EDIT, SC_TRACK, GR_DXSND, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (JIANT 0.4) MODE, the pitch modulation, DRIVE */
    {"SOUND 4", FAM_EDIT, SC_TRACK, GR_DXSND, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (JIANT 0.6.54) LAYER, FEEDBK, SEND */
    {"" /* LEVELS */, FAM_EDIT, SC_TRACK, GR_NONE, {P_LN0, P_LN1, P_LN2, P_LN3}},   /* DRUM only: the sounds' levels (was LANES) */
    {"" /* LEVELS 2 */, FAM_EDIT, SC_TRACK, GR_NONE, {P_LN4, P_LN5, P_LN6, P_LN7}},
    {"OP1 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM1_ATK, P_FM1_DEC, P_FM1_SUS, P_FM1_REL}},
    {"OP2 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM2_ATK, P_FM2_DEC, P_FM2_SUS, P_FM2_REL}},
    {"OP3 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM3_ATK, P_FM3_DEC, P_FM3_SUS, P_FM3_REL}},
    {"OP4 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM4_ATK, P_FM4_DEC, P_FM4_SUS, P_FM4_REL}},
    {"OP LEVEL", FAM_EDIT, SC_TRACK, GR_NONE, {P_FM1_LEVEL, P_FM2_LEVEL, P_FM3_LEVEL, P_FM4_LEVEL}},
    {"PLAY", FAM_EDIT, SC_TRACK, GR_NONE, {P_VOICE, P_GLIDE, P_DETUNE, P_TVEL}},   /* (V10.7.64: PLAY and MORE one page; GL MODE off the panel) */   /* (V10.7.60, the owner: IMAGE at hand, NOTE PRIO to PLAY 2) */   /* (codex/coherence: was VOICE) POLY GLIDE
                                                         * GL MODE PRIO */
    {"GLOBAL", FAM_GLO, SC_GLOBAL, GR_NONE, {G_BPM, G_SWING, G_CLOCK, G_TUNE}},
    {"SYSTEM", FAM_GLO, SC_GLOBAL, GR_NONE, {G_TRKS, G_LOADP, G_ROUTE, G_INFO}},   /* (0.6.18) TRACKS 4 / 6; (0.6.30)
                                                         * LOAD ECO / LITE / FULL (the USB card: the header's icon) */
    {"MIDI OUT", FAM_GLO, SC_GLOBAL, GR_NONE, {0xACu, 0xADu, 0xFF, 0xFF}},   /* (beta115) each track's MIDI OUT channel, in SYSTEM 2's row (ID_MOC) */   /* (V10.8.38, the owner) gone from GLO: its row kept (the index) */   /* (V10.37) KNOB 3 Bluetooth's state */   /* (0.9.9-snd8) MIDI IN at a glance (ui_draw.c):
                                                         * KNOB 1 USB's state OFF WAIT BUS ENUM MIDI, KNOB 2 the TRS messages come in */
    {"KEY SPLIT", FAM_GLO, SC_GLOBAL, GR_SPLIT, {0xFF, 0xFF, 0xFF, 0xFF}},
    {"KEY SPLIT 2", FAM_GLO, SC_GLOBAL, GR_SPLIT2, {0xFF, 0xFF, 0xFF, 0xFF}},
    {"LYRIC STEP", FAM_SEQ, SC_TRACK, GR_LYRSTEP, {0xFF,0xFF,0xFF,0xFF}},
    {"TRACK GEN", FAM_SEQ, SC_TRACK, GR_TRACKGEN, {0xFF,0xFF,0xFF,0xFF}},   /* (codex/coherence: was GENERATE, beside HOME's GENE) */
    {"GLOBAL ENVELOPE", FAM_GLO, SC_GLOBAL, GR_NONE, {ID_GE0, ID_GE0 + 1u, ID_GE0 + 2u, ID_GE0 + 3u}},   /* (V10.8.89) GLO >
                                                         * GLOBAL ENVELOPE, in G.COMP's row (gone; the index kept): (0.9.9-seq2f)
                                                         * the global lane's step: ACTION LENGTH CONDITION VALUE */
    {"" /* G.COMP 2 */, FAM_GLO, SC_GLOBAL, GR_GCOMP, {0xFF, 0xFF, 0xFF, 0xFF}},   /* .. its TRACKS, MONO / POLY (codex/coherence:
                                                         * G.COMP, was COMPS, SEQ > COMP's name and an S) */
    {"PRESETS", FAM_SAVE, SC_GLOBAL, GR_BROWSE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* browser: PRESETS knob / KNOB 1 */
    {"USER", FAM_SAVE, SC_GLOBAL, GR_USER, {0xFF, 0xFF, 0xFF, 0xFF}},       /* user presets: SLOT LOAD ERASE SAVE */
    {"PROJECT", FAM_SAVE, SC_GLOBAL, GR_SLOTS, {0xFF, G_LOAD, G_SLOT, G_SAVE}},   /* (0.6.12) PROJECT 1-6 (V10.6p; 1-8 before), PART A-D;
                                                         * (codex/coherence) LOAD ERASE SAVE, as USER (G_SLOT: ERASE's place) */
    {"ARRANGE", FAM_SAVE, SC_GLOBAL, GR_SONG, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (0.6.12) the project's song (SEQ > SONG) */
    {"TOOLS", FAM_SAVE, SC_GLOBAL, GR_TOOLS, {G_CLRSEQ, G_INITSND, G_EBANK, 0xFF}},   /* (EAR) BANK: the factory samples */
    {"ARP", FAM_ARP, SC_TRACK, GR_ARP, {P_AMODE, P_ARATE, P_AOCT, P_AGATE}},
    {"ARP 2", FAM_ARP, SC_TRACK, GR_NONE, {P_ASWING, P_APROB, P_AHOLD, P_AORDER}},
    /* (0.6.90) SEQ: STEP (the piano roll) and the pages that edit it, one after another: NOTE, TIMING, STRETCH, COMP,
     * COMP 2, WHEN; then the track's: PATTERN, SHIFT, HUMAN, PLAYHEADS, AUTOMATION, AUTO LIST, MUTATE; PHRASES, SONG and
     * CHANCE out of the cycle (ui.c page_visible) */
    /* (0.6.92) eleven pages, was fifteen: the piano roll, the pattern, the roll's edits (NOTE: FOCUS PITCH MOVE MICRO,
     * TIMING folded in), STRETCH (on the turn), the step's two components (EVERY on them: WHEN and TRIG's loops in
     * one), TRACK (SHIFT's PITCH and CHANCE, HUMAN as one amount, REC Q; C.LEN retired from the pages), then the rest */
    {"STEP", FAM_SEQ, SC_STEP, GR_ROLL, {0, 1, 2, 3}},
    {"PATTERN", FAM_SEQ, SC_TRACK, GR_STEPS, {P_SLEN, P_SDIV, P_SSWING, P_SGATE}},
    {"NOTE", FAM_SEQ, SC_STEP, GR_ROLL, {4, 5, 6, 9}},   /* (0.6.81) the piano roll's edits: FOCUS PITCH MOVE; (0.6.92) MICRO */
    {"" /* STRETCH */, FAM_SEQ, SC_TRACK, GR_SHAPE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (0.6.85) STRETCH REPEAT NUDGE (0.6.92: on the turn) ROTATE */
    {"COMP", FAM_SEQ, SC_STEP, GR_COMP, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (0.6.39) STEP TYPE and its two values */
    {"COMP 2", FAM_SEQ, SC_STEP, GR_COMP, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (0.6.82) the step's second component, EVERY */
    {"PLAYHEADS", FAM_SEQ, SC_TRACK, GR_FUGUE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (0.6.52) three more playheads (fugue.c; was FUGUE) */
    /* (0.8.2) the pages above edit the piano roll and keep it in the panel (ui_graph.c roll_view); TRACK and the ones
     * after are the track's own, with their own graphs. (0.8.3) LENTE (ui.c lens_*) groups them by level, the table
     * as it was: PATTERN (PATTERN STRETCH PLAYHEADS TRACK MUTATE), BAR (STEP NOTE AUTOMATION AUTO LIST), STEP (NOTE
     * COMP COMP 2); SELECT zooms, a SEQ tap the level's next set */
    {"TRACK", FAM_SEQ, SC_TRACK, GR_STEPS, {P_POFS, P_TCHAN, P_HVEL, P_HRQ}},   /* (0.6.92) PITCH CHANCE HUMAN REC Q */
    {"" /* PHRASES */, FAM_SEQ, SC_GLOBAL, GR_PATS, {0xFF, 0xFF, 0xFF, 0xFF}},    /* pattern loader (ui.c pat_load); 0.6.37: hidden */
    {"MIXER", FAM_TRK, SC_TRK, GR_TRK, {0, 1, 2, 3}},   /* GLO button; LEVEL PAN REV, (0.9.1) the DJ FILTER (was MUTE) */
    {"" /* SONG */, FAM_SEQ, SC_GLOBAL, GR_SONG, {0xFF, 0xFF, 0xFF, 0xFF}},
    {"" /* CHANCE */, FAM_SEQ, SC_STEP, GR_CHANCE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* a step's CHANCE RATCH; 0.6.37: hidden */
    {"AUTOMATION", FAM_SEQ, SC_TRACK, GR_MOTION, {0xFF, 0xFF, 0xFF, 0xFF}},
    {"AUTO LIST", FAM_SEQ, SC_TRACK, GR_EVENTS, {0xFF, 0xFF, 0xFF, 0xFF}},   /* 1.1.5: the locks and events, edited */
    {"EUCLID", FAM_SEQ, SC_TRACK, GR_EUCLID, {ID_EU0, ID_EU0 + 1u, ID_EU0 + 2u, ID_EU0 + 3u}},   /* (V10.6, MUTATE's place)
                                                         * HITS STEPS ROTATE, LANE / VARY (ui_euclid.c) */
    {"GEN", FAM_SEQ, SC_TRACK, GR_GEN, {ID_GN0, ID_GN0 + 1u, ID_GN0 + 2u, ID_GN0 + 3u}},   /* (JIANT EAR) the dice: STYLE
                                                         * DENS SWING SEED, the six tracks thrown (ui_gen.c) */
    {"" /* RADIO: an engine now (beta78, eng_radio.c) */, FAM_SEQ, SC_TRACK, GR_NONE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (beta66) the stations:
                                                         * DIAL SIGNAL FORM BARS (ui_gen.c) */
    /* (0.8.5) LENTE everywhere (ui_lens.c): pages the mock-up added, appended (the table's order is no one's index) */
    {"LEVEL", FAM_EDIT, SC_TRACK, GR_NONE, {ID_GAIN, P_LEVEL, P_PAN, 0xAEu}},   /* (beta118, FM V10.9.24) KNOB 4 OCTAVE */   /* (V10.8.44, the owner: "GAIN near the first parameters") a synth's GAIN LEVEL PAN, after EDIT (the plain MORE's row) */   /* (V10.7.60: was PLAY 2's ALLOC UNISON VEL PRIO) */   /* ALLOC, UNISON's detune (in TP since
                                                         * Felucca, on no page until 0.8.5), (after V10.7.2) VEL,
                                                         * (codex/coherence) IMAGE, the voices across (POLY; V10.49's STEREO
                                                         * page gone; was VOICE 2) */
    {"FOCUS", FAM_EDIT, SC_TRACK, GR_FOCUS, {0xFF, 0xFF, 0xFF, 0xFF}},   /* EDIT's detail on a synth: PARAM (E1..E8), its
                                                         * VALUE, the MOD slot aimed at it: SRC AMT (ui_input.c focus_knob) */
    {"" /* STAGE */, FAM_ENV, SC_TRACK, GR_STAGE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* ENV's detail: STAGE (ATK DEC SUS REL), its
                                                         * value (ui_input.c stage_knob; codex/coherence: LOOP, ENV DEST's) */
    {"SENDS", FAM_TRK, SC_TRACK, GR_TRK, {P_CHOR, P_DLY, P_REV, 0xFF}},   /* GLO > MIX: the track's sends (as FX > SENDS),
                                                         * the six tracks' as bars (ui_graph.c track_col6) */
    {"" /* BAR */, FAM_SEQ, SC_TRACK, GR_PATS, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (0.9.2) SEQ > BAR: the pattern's bars, KNOB 1
                                                         * the bar (the cursor at its place in it; was PRESETS on PATTERN's
                                                         * level), KNOB 2 LEN (ui_input.c edit_param) */
    {"MODES", FAM_SEQ, SC_TRACK, GR_EUCLID, {ID_EU0 + 4u, ID_EU0 + 5u, ID_EU0 + 6u, ID_EU0 + 7u}},   /* (V10.6) the four
                                                         * modes' amounts */
    {"LFO 2", FAM_LFO, SC_TRACK, GR_LFO, {ID_LPHS, 0xFF, 0xFF, 0xFF}},   /* (0.9.18) PHASE: where TRIG starts (FREE: dimmed) */
    {"PADS", FAM_GLO, SC_GLOBAL, GR_LIVE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* GLO > PADS (ui_pads.c, seq_pads.c), LIVE's row; was KEYS: (p2, main 0.9.11) GLO > LIVE: the keys a board of
                                                         * live modifiers (ui_live.c, seq_live.c); (V10.7.58, the owner) shown as RAILS in GLO, the
                                                         * old RAILS page gone (the two were nearly the same) */
    {"ARRANGE 2", FAM_SAVE, SC_GLOBAL, GR_SONG, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (JIANT EAR) the row's track (the one picked): its
                                                         * PART, VAR and SLOT in the row (song_chain.c row_src row_var row_slot) */
    {"" /* MUTATE */, FAM_SEQ, SC_TRACK, GR_EUCLID, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (V10.8.37: out of the chain, its row kept: the index; EVERY on EUCLID, OCT+ held + KNOB 4) */
    {"ENV 2", FAM_ENV, SC_TRACK, GR_ADSR, {P_E2ATK, P_E2DEC, P_E2SUS, P_E2REL}},   /* (V10.22) a second ADSR, a MOD
                                                         * source (SRC ENV2) */   /* (V10.16) EUCLID's
                                                         * mutations on the bar: EVERY AMOUNT MODE WHAT */
    {"RHYTHM", FAM_SEQ, SC_TRACK, GR_STEPS, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (codex/coherence) SPAN FIT (seq_fit), KNOB 1 and 2;
                                                         * LEN and DIV on LENGTH only, the page before */
    {"" /* TAKE */, FAM_SAVE, SC_GLOBAL, GR_SONG, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (JIANT EAR: JAM's take gone; the index kept) */
    {"" /* JAM */, FAM_SAVE, SC_GLOBAL, GR_SONG, {0xFF, 0xFF, 0xFF, 0xFF}},    /* (JIANT EAR: CLIPS / JAM gone; the index kept) */
    {"SWARM", FAM_EDIT, SC_TRACK, GR_SWARM, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (V10.6z6) a SWARM track's FAR / NEAR: SIDE RATE MOVE
                                                         * TONE, (SWARM 2) SIDE NOISE MOD NOW (ui_dx.c sw_ui_*) */
    {"SWARM 2", FAM_EDIT, SC_TRACK, GR_SWARM, {0xFF, 0xFF, 0xFF, 0xFF}},
    {"EDIT 1", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E0, P_E1, P_E2, P_E7}},   /* (V10.7.21) ANALOG's EDIT 1 (OSC): WAVE DETUNE MIX
                                                         * INT; its EDIT 2 gone (FILTER has TYPE CUT RES DRIVE), NOISE on
                                                         * FOCUS (ui.c page_visible) */
    {"EDIT 1", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E0, P_E7, P_E3, P_E1}},   /* (V10.7.22) .. on SAW3 / PLS3 (three oscillators):
                                                         * WAVE INT INT 3 DETUNE, the intervals together; MIX on FOCUS */
    {"EDIT 2", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E7, P_E4, P_E5, P_E6}},   /* (codex/coherence) FM6's EDIT 2 (PATCH): SLOT on KNOB 1
                                                         * (rule 4: a page that picks, picks with KNOB 1), MEG VMOD SPREAD */
    /* (V10.8.21, JIANT BYTE's DRONE CLAY) a track's sequencer: its drone, four modulators on the matrix (seq.c clay.c) */
    /* (V10.8.27, BYTE's 1adbf0a6) DRONE CLAY: ON, the drone's OCT, its PITCH, its RATE; CLAY MOD and CLAY RHYTHM: KNOB 1
     * the MOD (1 .. 4), the others its DEST SHAPE AMOUNT, its RATE EUCLID DECAY (MOD 1's ids: clay.c clay_page_desc);
     * CLAY TIME: RUN SEED */
    {"", FAM_SEQ, SC_TRACK, GR_NONE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (EAR) DRONE CLAY gone: its row kept */
    {"", FAM_SEQ, SC_TRACK, GR_NONE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (EAR) DRONE CLAY gone: its row kept */
    {"", FAM_SEQ, SC_TRACK, GR_NONE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (EAR) DRONE CLAY gone: its row kept */
    {"", FAM_SEQ, SC_TRACK, GR_NONE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (EAR) DRONE CLAY gone: its row kept */
    {"OTT", FAM_FX, SC_TRACK, GR_NONE, {ID_OT0, ID_OT0 + 1u, ID_OT0 + 2u, ID_OT0 + 3u}},   /* (V10.8.71, BYTE's) the track's
                                                         * two-band up / down compressor (FX > TRACK's fourth, after AUTO
                                                         * PAN; last: the rows' indices kept) */
    /* (JIANT EAR) EDIT 3 and EDIT 4: an engine's extras (engine_t.xd; titled by engine_t.page_title[2], [3]) */
    {"EDIT 3", FAM_EDIT, SC_TRACK, GR_NONE, {P_LN1, P_LN2, P_LN3, P_LN4}},
    {"EDIT 4", FAM_EDIT, SC_TRACK, GR_NONE, {P_LN5, P_LN6, P_WRDEP, P_WDUST}},
    {"EDIT 5", FAM_EDIT, SC_TRACK, GR_NONE, {P_MORPH, P_DXIMG, P_LN7, P_DRIFT}},   /* (EAR, shaping beta 1) SHAPE: STRETCH
                                                         * SHIFT TRANS, (beta 2) T.SRC (engine_t.nx; MORE's P_MORPH page: GR_MORPH) */
    {"EDIT 6", FAM_EDIT, SC_TRACK, GR_NONE, {P_ED_PIT, P_ED_SHP, P_ELOOP, P_ED_FLT}},   /* (EAR, shaping beta 2) TEXTURE:
                                                         * CONTRAST DENSITY VARIA in ENV DEST's PITCH SHAPE LOOP (nothing on
                                                         * DRUM-S: its own envelope, ear.c EAR_X), its FILTER (the kit's ENV on
                                                         * the part's filter) the fourth; ENV DEST gone on DRUM-S (ui.c) */
    /* (beta100, the owner: "grain no tiene tune, no se puede bajar octavas para hacer bajos") GRAIN's TUNE, after its
     * CLOUD: the part's TRANS (every note, the keys and the sequence alike, +-3 octaves), FORMANT (EDIT 5's), GLIDE
     * (PLAY's), DETUNE (EDIT 2's) */
    {"TUNE", FAM_EDIT, SC_TRACK, GR_NONE, {P_TRANS, P_DXIMG, P_GLIDE, P_E6}},
    {"SOUND 3", FAM_EDIT, SC_TRACK, GR_NONE, {ID_DL0, ID_DL0 + 7u, ID_DFZ, 0xFF}},   /* (beta121) DRUM-S: a sound's SYNTH,
                                                         * (beta123) its FREEZE */
};
#define SPLIT_PAGE(pg) ((uint32_t)((pg)->graph - GR_SPLIT) < 2u)
#define FIT_PAGE(pg) ((pg)->graph == GR_STEPS && (pg)->id[1] == 0xFFu)   /* RHYTHM (BAR: KNOB 2 LEN) */
#define BAR_PAGE(pg) 0                                   /* (V10.8.38, the owner) SEQ > BAR gone (its row kept: the index) */
#define NPAGES (sizeof(PAGES) / sizeof(PAGES[0]))
/* (JIANT EAR) the engine's name for its page pg (EDIT 1..4: page_title[0..3]), 0 none */
static const char *eng_page_title(const engine_t *e, const page_t *pg)
{
    if (pg->scope == SC_ENGINE)
        return e->page_title[pg->id[0] != P_E0];
    if (pg->fam == FAM_EDIT && (pg->id[0] == P_LN1 || pg->id[0] == P_LN5))
        return e->page_title[pg->id[0] == P_LN1 ? 2 : 3];
    if (pg->fam == FAM_EDIT && pg->id[0] == P_MORPH && pg->graph == GR_NONE && ear_nx(e) > 8u)
        return e->page_title[4];
    if (pg->fam == FAM_EDIT && pg->id[0] == P_ED_PIT && ear_nx(e) > 12u)
        return e->page_title[5];
    return 0;
}
static uint8_t mod_ui_slot;      /* the MOD page: the matrix slot (0..3) KNOB 2..4 edit */
static uint8_t ms_ui_step;       /* (JIANT) the MSEQ page: the step (0..15) KNOB 2 edits */
static const param_desc_t REV_PRE = PD("PRE", F_INT, 0, 100, 0);       /* ROOM / SPRING: the pre-delay, ms (G_RPRE) */
static const param_desc_t REV_DIFF = PD("DIFF", F_PCT, 0, 127, 0);   /* ROOM: the tail's diffusion, the lines' noise (G_RMOD) */
static const param_desc_t AP_BEAT = PEN("RATE", N_APDIV, 2);          /* (0.6.9) AUTO PAN's RATE on the tempo (SYNC BEAT) */
static uint8_t sl_ui_step;       /* (JIANT 0.6.3) the SL PITCH page: the step KNOB 2 edits */

/* page_desc's views (ids ID_TAPE .. ID_LMODE): (0.9.18) the LFO's MODE and PHASE, views of P_LPHASE; (0.9.9-snd8) the
 * master's TAPE (noinline: page_desc is recorded code) */
static __attribute__((noinline)) const param_desc_t *page_desc_v(uint32_t id, int16_t **valp)
{
    if (id >= ID_MX0 && id < ID_MX0 + 4u) {           /* (V10.7.59) LFO > MACROS */
        uint32_t k;
        mx_ui[2] = mx_ui[3] = 0;
        for (k = 0; k < MX_N; k++)
            if (mx_r[k].d && mx_r[k].a && (mx_r[k].m & 3) == mx_ui[0]) {
                mx_ui[3]++;
                if (mx_r[k].d == mx_ui[1]) mx_ui[2] = mx_r[k].a;
            }
        *valp = &mx_ui[id - ID_MX0];
        return &MX_DESC[id - ID_MX0];
    }
    if (id - ID_EQ0 < 4u || id - ID_GE0 < 4u) {       /* (p9) the master's EQ; (V10.8.89) GLO > GLOBAL ENVELOPE */
        uint32_t k = id - ID_EQ0 < 4u ? id - ID_EQ0 : id - ID_GE0 + 4u;
        *valp = eq_v + k;
        return EQ_DESC + k;
    }
    if (id == ID_TAPE || id == ID_TWOW) {
        *valp = &tape_v[id - ID_TAPE];
        return id == ID_TAPE ? &TAPE_DESC : &TWOW_DESC;
    } else {
        int32_t ph = TSEL->p[P_LPHASE];
        lmode_ui = (int16_t)(ph < 0);
        lphase_ui = (int16_t)(ph < 0 ? lfo_ph_mem[song.sel % NTRK] : ph);
        *valp = id == ID_LMODE ? &lmode_ui : &lphase_ui;
        return id == ID_LMODE ? &LFO_MODE_DESC : &LFO_PHASE_DESC;
    }
}
static uint8_t eu_hold;                                 /* (ui_euclid.c: OCT+ held on a page with a knob under it) */
/* (beta45, the owner: "siempre todos los knobs deben poder hacer algo") a knob a mode would leave doing nothing gets
 * another job there: SAMPLER's SLICES out of SLICE is CYCLE (each note the next slice, OFF .. 16: ear.c ear_alt), its
 * XFADE out of LOOP is FADE (the region's end to 0: the same value); GRAIN's DENSITY on OSC is SKIP (a period's grain
 * left out at its odds) */
static const char *const N_ALT_CYC[] = {"OFF", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15",
                                        "16", 0};
static const param_desc_t ALT_DESC[4] = {{"CYCLE", F_ENUM, 0, 15, 0, N_ALT_CYC}, {"SKIP", F_PCT, 0, 100, 0, 0},
                                         {"FADE", F_PCT, 0, 127, 20, 0}, {"GRID", F_INT, 2, 16, 8, N_BT_GRID}};
static const param_desc_t *ear_alt_desc(uint32_t id, int16_t **valp)
{
    track_t *t = TSEL;
    uint32_t e = eng_idx(t->eng_req), ti = trk_slot(t) % NTRK, mode = (uint32_t)clamp(t->p[P_E3], 0, SM_N - 1);
    if (e == ENGI_SAMPLE && id == P_LN2 && mode == SM_BEAT) {   /* (beta80) BEAT: the grid its pieces fall on */
        *valp = &t->p[P_LN2];
        return &ALT_DESC[3];
    }
    if (e == ENGI_SAMPLE && id == P_LN2 && mode != SM_SLICE && mode != SM_CHOP) {
        *valp = &ear_alt[ti][0];
        return &ALT_DESC[0];
    }
    if (e == ENGI_SAMPLE && id == P_MORPH && mode != SM_LOOP) {
        *valp = &t->p[P_MORPH];
        return &ALT_DESC[2];
    }
    if (e == ENGI_GRAIN && id == P_E3 && ear_x(t, GRAIN_X, GX_PLAY) == GP_OSC) {
        *valp = &ear_alt[ti][1];
        return &ALT_DESC[1];
    }
    return 0;
}
/* (beta115; V10.9.18's, the owner: "rutear las salidas MIDI: el canal 1 al 10 para mi JD-Xi") GLO > MIDI OUT: each track's
 * MIDI OUT channel, 0 its own (T1 1 .. T6 6, as ever), else 1..16; the device's setting (ui.c MO_ROW, saved). What goes
 * out by USB and Bluetooth moves to it as it is sent (usb.c mo_route), never in the sound's code. moc_ui: the page's
 * views, the track (1..6) and its channel; ids 0xAC, 0xAD (free: past UNISON's, under OTT's) */
#define ID_MOC 0xACu
_Static_assert(ID_UN0 + 4u <= ID_MOC && ID_MOC + 3u <= ID_OT0, "MIDI OUT's ids between UNISON's and OTT's");
uint8_t mo_ch[NTRK];
static int16_t moc_ui[3] = {1, 1, 0};
static const param_desc_t MOC_DESC[3];             /* (ui_tools.c: a late table) */
static const param_desc_t *page_desc(const page_t *pg, uint32_t slot, int16_t **valp)
{
    uint32_t id = pg->id[slot];
    if (id == 0xFFu) {
        *valp = 0;
        return 0;
    }
    if (pg->fam == FAM_EDIT && (id == P_LN2 || id == P_MORPH || id == P_E3)) {   /* (beta45) */
        const param_desc_t *d = ear_alt_desc(id, valp);
        if (d)
            return d;
    }
    if (id == ID_GAIN || (pg->scope == SC_ENGINE && pg->fam == FAM_EDIT &&
                          (eu_hold && slot == 3u && pg->id[0] == P_E0))) {   /* (V10.8.38, the owner) every engine's
                                                         * EDIT 1, OCT+ held: KNOB 4 the track's GAIN (its card says so) */   /* (V10.7.64) GAIN: ANALOG's MORE, WHEEL's
                                                         * COLOR (DRIVE's place; their DRIVE off the panel, kept) */
        static const param_desc_t TGAIN_DESC = {"GAIN", F_INT, 0, 12, 0, 0};
        *valp = &trk_gain[trk_slot(TSEL)];
        return &TGAIN_DESC;
    }
    if (id == ID_GTR || id == ID_GTD || (eu_hold && slot == 3u && GATE_PG(pg))) {   /* (V10.8.74) FX > GATE's REV, DLY;
                                                         * (V10.8.44) FX > REVERB / DLY, OCT+ held: KNOB 4 the GATE */
        static const param_desc_t GATE_DESC[3] = {{"REV", F_INT, 0, 127, 0, 0}, {"DLY", F_INT, 0, 127, 0, 0},
                                                  {"GATE", F_INT, 0, 127, 0, 0}};
        uint32_t k = id == ID_GTD || pg->id[0] == G_DTIME;
        *valp = &fx_gt[k];
        return &GATE_DESC[id == ID_GTR || id == ID_GTD ? k : 2u];
    }
    if (id == ID_CMIX) {                              /* (V10.8.36) FX > CHORUS's MIX: chorus .. vibrato */
        static const param_desc_t CMIX_DESC = {"MIX", F_PCT, 0, 100, 0, 0};
        *valp = &cho_mix;
        return &CMIX_DESC;
    }
    if (id == ID_DNZ) {                               /* (V10.8.36) FX > DIST's NOISE */
        static const param_desc_t DNZ_DESC = {"NOISE", F_PCT, 0, 127, 0, 0};
        *valp = &dnz_v[trk_slot(TSEL)];
        return &DNZ_DESC;
    }
    if (id == ID_ALLTR) {                             /* (0.7.6) SCL's KNOB 4: the global ALL TR on the track page */
        *valp = &song.g[G_STRN];
        return &GP[G_STRN];
    }
    if (id == G_TRKS) {                               /* (0.6.18) not a song global: the device's setting */
        *valp = &trks_ui;
        return &TRKS_DESC;
    }
    if ((id >= ID_TAPE && id <= ID_LMODE) || (id >= ID_EQ0 && id < ID_EQ0 + 4u) || (id >= ID_MX0 && id < ID_MX0 + 4u) ||
        id - ID_GE0 < 4u)   /* (0.9.18) the LFO's MODE and PHASE;
                                                         * (snd8) the master's TAPE; (p9) its EQ */
        return page_desc_v(id, valp);
    if (id - ID_MOC < 3u) {                           /* (beta115) GLO > MIDI OUT: TRACK, MIDI CH (ui.c rp_apply); (beta118, FM
                                                         * V10.9.24, the owner: "una perilla es mas facil y visual") EDIT > LEVEL's
                                                         * OCTAVE: the track's TRANS in octaves, its semitones kept */
        if (id == ID_MOC + 2u) moc_ui[2] = (int16_t)((TSEL->p[P_TRANS] + 42) / 12 - 3);
        *valp = &moc_ui[id - ID_MOC];
        return &MOC_DESC[id - ID_MOC];
    }
    if (id == G_LOADP) {                              /* (0.6.30) the same */
        *valp = &load_ui;
        return &LOAD_DESC;
    }
    if (pg->scope == SC_STEP || pg->scope == SC_TRK) {
        *valp = 0;
        return 0;
    }
    if (id - ID_SQ0 < 6u) {                           /* (beta46) SL STEP, SL STEP 2: the step shown's (beta121: hidden;
                                                         * beta123: the seventh DRUM-S's FREEZE, ID_DFZ) */
        uint32_t k = id - ID_SQ0;
        *valp = k == 0u ? &sq_ui[0] : k == 6u ? &sq_ui[1] : &sq_v[(uint32_t)(sq_ui[0] - 1) % SQ_N][k - 1u];
        return &SQ_DESC[k];
    }
    if (id - ID_RS0 < 4u) {                           /* (beta79) SAMPLES' (global pages: before song.g) */
        *valp = &rs_v[id - ID_RS0];
        return &RS_DESC[id - ID_RS0];
    }
    if (id - ID_TM0 < 4u) {                           /* (beta42) TRIM's */
        *valp = &tm_v[id - ID_TM0];
        return &TM_DESC[id - ID_TM0];
    }
    if (pg->scope == SC_GLOBAL) {
        if (pg->graph == GR_SLCR && song.g[G_SLMODE] == SLM_SEQ && (id == G_SLPAT || id == G_SLDEP)) {   /* (beta46) */
            *valp = id == G_SLPAT ? &sq_len : &song.g[G_SLDEP];
            return &SQ_DESC[id == G_SLPAT ? 7u : 8u];
        }
        if (pg->graph == GR_SLPIT && id == G_SLP0)    /* the pitch of the step shown */
            id += sl_ui_step & 15u;
        *valp = &song.g[id];
        if (id == G_RMOD)                             /* ROOM: MOD is DIFF */
            return &REV_DIFF;
        if (id == G_RPRE)                             /* the pre-delay */
            return &REV_PRE;
        return &GP[id];
    }
    if (pg->graph == GR_MOD)                          /* SRC DST AMT of the slot shown */
        id += 3u * mod_ui_slot;
    if (pg->graph == GR_MSEQ && id == P_MS0)          /* the level of the step shown */
        id += ms_ui_step & 15u;
    if (id >= ID_EU0 && id < ID_EU0 + 8u)            /* (V10.6) EUCLID's and MODES' views (ui_euclid.c eu_put) */
        return eu_desc(id - ID_EU0, valp);
    if (id >= ID_SC0 && id < ID_SC0 + 4u)            /* (V10.25) SCENE's */
        return sc_desc(id - ID_SC0, valp);
    if (id >= ID_GN0 && id < ID_GN0 + 4u)            /* (JIANT EAR) GEN's */
        return gn_desc(id - ID_GN0, valp);
    if (id == ID_DFZ) {                                 /* (beta123) DRUM-S: the sound's FREEZE */
        *valp = &ds_frz[song.sel % NTRK][dl_lane & 7];
        return &DFZ_DESC;
    }
    if (id - ID_DL0 < 8u) {                           /* (beta36) DRUM-S: the sound picked, its values; (beta121) SYNTH */
        *valp = id == ID_DL0 ? &dl_lane : id == ID_DL0 + 7u ? &ds_syn[song.sel % NTRK][dl_lane & 7] :
                &ds_le[song.sel % NTRK][dl_lane & 7][id - ID_DL0 - 1u];
        return &DL_DESC[id - ID_DL0];
    }
    if (id - ID_PK0 < 4u) {                           /* (beta42) DRUM-S's PUNCH */
        *valp = &ds_pk[song.sel % NTRK][id - ID_PK0];
        return &PK_DESC[id - ID_PK0];
    }
    if (id - ID_UN0 < 4u) {                           /* (beta86) UNISON's */
        *valp = &un_v[song.sel % NTRK][id - ID_UN0];
        return &UN_DESC[id - ID_UN0];
    }
    if (id - ID_MO0 < 4u) {                           /* (beta44) MORPH's */
        *valp = &mo_v[song.sel % NTRK][id - ID_MO0];
        return &MO_DESC[id - ID_MO0];
    }
    if (id - ID_OT0 < OT_N) {                         /* (V10.8.71) FX > OTT's */
        *valp = &ott_v[song.sel % NTRK][id - ID_OT0];
        return &OTT_DESC[id - ID_OT0];
    }
    *valp = &TSEL->p[id];
    if (id == P_APRATE && TSEL->p[P_APSYNC])         /* (0.6.9) AUTO PAN on the tempo: a division */
        return &AP_BEAT;
    return track_desc(TSEL, id);
}


