/* Candidate DRUM-X kits. Same dx_lane_t layout as drumx_voice.c DX_KITS (12 kits)
 * plus MATH LAB as index 12 (the firmware builds it from kit 0 + DX_KFML[1]).
 * fml is 0 or F01..F48. frt is the value ui_dx stores (dx_frt_q12 adds 3 before DX_FRT).
 * Not wired into the firmware. Designed to be heard at MORPH 64 with the knobs centered:
 * A and B stay the same instrument, B a little higher and brighter. */
#pragma once

typedef struct {
    dx_lane_t lane[8];
    uint8_t lay[8];
    uint8_t fml[8];
    uint8_t frt[8];
} cand_kit_t;

static const cand_kit_t CAND_KITS[] = {
    {   /* 0 DRUM-X: the default. Round kick, snare with a body, hats that are not ice. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {8, 76, 82, 4, 16}, {12, 104, 94, 8, 36}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {36, 28, 50, 86, 72}, {42, 18, 62, 104, 84}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {52, 0, 40, 120, 70}, {48, 0, 52, 124, 78}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {96, 0, 16, 100, 104}, {104, 0, 10, 112, 112}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {92, 0, 58, 96, 100}, {100, 0, 70, 108, 108}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {28, 36, 68, 10, 40}, {34, 52, 78, 16, 56}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {58, 8, 12, 8, 36}, {64, 16, 16, 14, 48}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {68, 0, 40, 18, 28}, {74, 0, 48, 26, 40}},
        },
        {0, 4, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 1 909 CLUB: short kick click, bright snare, very short hats. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1) | DX_DRIVE, {10, 96, 64, 2, 40}, {14, 120, 76, 6, 70}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {40, 36, 46, 100, 96}, {46, 22, 56, 116, 108}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {56, 0, 36, 124, 88}, {52, 0, 44, 127, 96}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {108, 0, 8, 108, 118}, {114, 0, 4, 116, 122}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {104, 0, 40, 100, 112}, {110, 0, 52, 110, 118}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {34, 48, 52, 8, 64}, {40, 64, 60, 12, 80}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {66, 12, 8, 6, 52}, {72, 20, 12, 10, 64}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {72, 0, 28, 12, 36}, {78, 0, 36, 18, 48}},
        },
        {0, 5, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 2 808 BOOM: long sine kick, noisy snare, long dull hats, long tom. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1) | (DXM_LONG << 5), {4, 48, 112, 0, 4}, {8, 72, 122, 2, 18}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {30, 16, 58, 108, 48}, {36, 8, 70, 120, 58}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {46, 0, 64, 118, 52}, {42, 0, 76, 124, 60}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {84, 0, 22, 90, 96}, {92, 0, 12, 100, 104}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {80, 0, 78, 86, 90}, {88, 0, 90, 96, 98}},
            {DX_MODE(DXW_SINE, DXF_HP, 1) | (DXM_LONG << 5), {20, 30, 96, 8, 22}, {26, 44, 108, 12, 34}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {60, 6, 18, 6, 24}, {66, 12, 24, 10, 32}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {58, 0, 64, 16, 8}, {64, 0, 76, 22, 16}},
        },
        {0, 3, 0, 0, 0, 2, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 3 LOFI DUST: darker, band-passed hats, shorter bodies. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {11, 64, 60, 10, 8}, {15, 88, 72, 16, 22}},
            {DX_MODE(DXW_FM, DXF_BP, 1), {38, 22, 40, 112, 52}, {44, 12, 50, 122, 60}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {50, 0, 34, 116, 48}, {46, 0, 44, 122, 54}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {90, 0, 14, 100, 86}, {98, 0, 8, 108, 94}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {86, 0, 46, 96, 80}, {94, 0, 58, 104, 88}},
            {DX_MODE(DXW_SINE, DXF_LP, 1), {26, 28, 54, 18, 20}, {32, 40, 64, 24, 30}},
            {DX_MODE(DXW_BELL, DXF_BP, 1), {54, 6, 10, 14, 18}, {60, 12, 14, 20, 26}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {62, 0, 36, 28, 16}, {68, 0, 44, 36, 24}},
        },
        {0, 6, 0, 0, 0, 0, 3, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 4 INDUSTRIAL: driven, metal snare, hats bright but not pinned at 127. */
        {
            {DX_MODE(DXW_FM, DXF_LP, 1) | DX_DRIVE, {8, 100, 70, 8, 48}, {12, 122, 82, 14, 78}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {44, 40, 48, 110, 108}, {50, 28, 58, 122, 116}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {58, 0, 32, 124, 100}, {54, 0, 40, 127, 108}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {112, 0, 12, 112, 120}, {118, 0, 6, 120, 124}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {108, 0, 36, 108, 116}, {114, 0, 48, 116, 122}},
            {DX_MODE(DXW_FM, DXF_HP, 1) | DX_DRIVE, {30, 60, 58, 16, 72}, {36, 80, 68, 22, 92}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {70, 16, 14, 20, 64}, {76, 28, 18, 28, 80}},
            {DX_MODE(DXW_METAL, DXF_BP, 1) | (DXM_NOISE << 5), {76, 8, 30, 40, 70}, {82, 16, 38, 52, 88}},
        },
        {0, 8, 0, 0, 0, 0, 4, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 5 ACOUSTIC: kick with a little noise, bell-wave snare and tom, woody rim. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {9, 58, 70, 14, 10}, {13, 82, 82, 20, 24}},
            {DX_MODE(DXW_BELL, DXF_BP, 0), {34, 24, 56, 96, 64}, {40, 14, 68, 112, 74}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {48, 0, 46, 120, 60}, {44, 0, 56, 124, 68}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {88, 0, 18, 92, 100}, {96, 0, 10, 104, 108}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {84, 0, 64, 88, 96}, {92, 0, 76, 100, 104}},
            {DX_MODE(DXW_BELL, DXF_LP, 1), {24, 26, 74, 16, 18}, {30, 40, 86, 22, 28}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {56, 8, 14, 10, 20}, {62, 14, 18, 16, 28}},
            {DX_MODE(DXW_BELL, DXF_BP, 1), {64, 0, 50, 12, 22}, {70, 0, 60, 18, 32}},
        },
        {0, 4, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 6 DUB ROOTS: long kick, snare with room, hats present but not sharp. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1) | (DXM_LONG << 5), {5, 56, 100, 2, 6}, {9, 80, 112, 6, 20}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {32, 26, 68, 90, 68}, {38, 16, 80, 108, 78}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {50, 0, 56, 116, 64}, {46, 0, 68, 122, 72}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {90, 0, 20, 94, 102}, {98, 0, 12, 104, 110}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {86, 0, 70, 90, 98}, {94, 0, 82, 100, 106}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {22, 34, 80, 10, 30}, {28, 48, 92, 14, 42}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {54, 8, 22, 8, 32}, {60, 16, 28, 12, 42}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {66, 0, 56, 20, 18}, {72, 0, 66, 28, 28}},
        },
        {0, 4, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 7 TECHNO RAW: tight driven kick, dry short hats, snare on the backbeat. */
        {
            {DX_MODE(DXW_FM, DXF_LP, 1) | DX_DRIVE, {9, 92, 68, 4, 44}, {13, 118, 78, 8, 72}},
            {DX_MODE(DXW_FM, DXF_HP, 0), {42, 34, 40, 96, 100}, {48, 22, 50, 112, 110}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {54, 0, 30, 122, 90}, {50, 0, 38, 127, 98}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {110, 0, 8, 104, 116}, {116, 0, 4, 112, 122}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {106, 0, 34, 100, 112}, {112, 0, 44, 108, 118}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {32, 44, 48, 8, 50}, {38, 60, 56, 12, 66}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {68, 10, 8, 8, 48}, {74, 18, 12, 12, 60}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {80, 0, 24, 22, 54}, {86, 0, 32, 30, 68}},
        },
        {0, 5, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 8 BREAKS: punchy kick, cracking snare, hats in a band so they sit in the loop. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {10, 84, 72, 6, 28}, {14, 108, 84, 12, 52}},
            {DX_MODE(DXW_FM, DXF_BP, 1), {40, 32, 52, 104, 92}, {46, 20, 62, 118, 104}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {54, 0, 38, 122, 80}, {50, 0, 48, 127, 88}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {98, 0, 18, 104, 100}, {106, 0, 10, 112, 108}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {94, 0, 56, 100, 96}, {102, 0, 68, 110, 104}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {30, 40, 60, 12, 48}, {36, 56, 70, 18, 64}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {62, 10, 12, 10, 40}, {68, 18, 16, 16, 52}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {70, 0, 36, 24, 30}, {76, 0, 44, 32, 42}},
        },
        {0, 5, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 9 HIP HOP: low kick, fat snare, dusty hats, low tom, shaker in the bell slot. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {6, 78, 86, 6, 14}, {10, 104, 98, 12, 32}},
            {DX_MODE(DXW_FM, DXF_BP, 1), {34, 30, 64, 108, 70}, {40, 18, 76, 122, 80}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {48, 0, 42, 118, 66}, {44, 0, 52, 124, 74}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {86, 0, 14, 96, 90}, {94, 0, 8, 104, 98}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {82, 0, 50, 92, 84}, {90, 0, 62, 100, 92}},
            {DX_MODE(DXW_SINE, DXF_LP, 1), {22, 32, 76, 10, 26}, {28, 46, 88, 14, 36}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {52, 6, 12, 8, 22}, {58, 12, 16, 12, 30}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {78, 0, 24, 112, 72}, {86, 0, 32, 120, 80}},
        },
        {0, 6, 0, 0, 0, 0, 3, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 10 LATIN: bombo, timbal, llamador, guiro, maracas, conga, clave, cowbell. Pitches in a key. */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {8, 64, 74, 4, 14}, {12, 88, 86, 8, 28}},
            {DX_MODE(DXW_BELL, DXF_BP, 0), {48, 18, 36, 60, 84}, {54, 10, 46, 78, 96}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {44, 22, 28, 16, 48}, {50, 32, 36, 22, 60}},
            {DX_MODE(DXW_METAL, DXF_GR, 0), {96, 80, 24, 120, 96}, {104, 110, 30, 124, 104}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {90, 0, 16, 116, 100}, {98, 0, 22, 122, 108}},
            {DX_MODE(DXW_SINE, DXF_LP, 1), {36, 28, 48, 8, 32}, {42, 40, 58, 12, 44}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {72, 4, 8, 4, 28}, {78, 8, 12, 8, 36}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {64, 0, 46, 14, 22}, {70, 0, 54, 20, 32}},
        },
        {0, 3, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},
    },
    {   /* 11 GLITCH FM: short, FM carriers, the new formulas (tonal, not hash). Ratios 1, 3/2, 2. */
        {
            {DX_MODE(DXW_FM, DXF_LP, 1) | DX_DRIVE, {8, 88, 48, 0, 28}, {12, 112, 58, 4, 48}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {46, 36, 32, 40, 70}, {52, 22, 40, 60, 88}},
            {DX_MODE(DXW_FM, DXF_HP, 0), {60, 10, 22, 70, 64}, {66, 0, 30, 90, 80}},
            {DX_MODE(DXW_FM, DXF_HP, 0), {100, 0, 10, 40, 80}, {108, 0, 6, 56, 96}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {92, 16, 36, 36, 72}, {100, 28, 46, 50, 88}},
            {DX_MODE(DXW_FM, DXF_LP, 1), {26, 70, 42, 4, 40}, {32, 96, 50, 8, 58}},
            {DX_MODE(DXW_FM, DXF_HP, 1), {74, 20, 10, 6, 60}, {82, 36, 14, 10, 78}},
            {DX_MODE(DXW_FM, DXF_BP, 1), {70, 8, 28, 12, 50}, {78, 16, 36, 18, 66}},
        },
        {0, 4, 0, 0, 0, 0, 3, 0},
        {28, 30, 33, 33, 40, 29, 35, 40},
        {0, 2, 0, 3, 3, 0, 4, 2},
    },
    {   /* 12 MATH LAB: DRUM-X's pitches, FM on, formulas picked for the lane. COLOR already at 5/8. */
        {
            {DX_MODE(DXW_FM, DXF_LP, 1), {8, 76, 82, 4, 10}, {12, 104, 94, 8, 22}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {36, 28, 50, 86, 45}, {42, 18, 62, 104, 52}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {52, 0, 40, 120, 44}, {48, 0, 52, 124, 49}},
            {DX_MODE(DXW_FM, DXF_HP, 0), {96, 0, 16, 100, 65}, {104, 0, 10, 112, 70}},
            {DX_MODE(DXW_FM, DXF_HP, 0), {92, 0, 58, 96, 62}, {100, 0, 70, 108, 68}},
            {DX_MODE(DXW_FM, DXF_HP, 1), {28, 36, 68, 10, 25}, {34, 52, 78, 16, 35}},
            {DX_MODE(DXW_FM, DXF_HP, 1), {58, 8, 12, 8, 22}, {64, 16, 16, 14, 30}},
            {DX_MODE(DXW_FM, DXF_BP, 1), {68, 0, 40, 18, 18}, {74, 0, 48, 26, 25}},
        },
        {0, 4, 0, 0, 0, 0, 0, 0},
        {28, 30, 33, 33, 40, 29, 35, 36},
        {0, 2, 0, 3, 3, 0, 1, 0},
    },
};
#define CAND_NKIT ((uint32_t)(sizeof CAND_KITS / sizeof CAND_KITS[0]))
/* Knobs of the DRUM preset that loads each kit: MORPH TUNE TONE DECAY NOISE SNAP BODY DRIVE.
 * Centered on purpose. The lane already has the brightness; the old knobs were pushing
 * COLOR up on top of kits that were already copies of each other. */
static const uint8_t CAND_DRUM_E[13][8] = {
    {64, 64, 64, 64, 64, 0, 0, 0},   /* DRUM-X */
    {56, 64, 64, 60, 64, 0, 0, 8},   /* 909, a little toward A, a touch of drive */
    {64, 60, 58, 72, 60, 0, 0, 0},   /* 808, longer, darker */
    {72, 64, 52, 56, 70, 0, 0, 12},  /* LOFI, toward B, duller, a little drive */
    {64, 66, 72, 58, 68, 8, 0, 16},  /* INDUSTRIAL */
    {60, 64, 56, 64, 60, 0, 0, 0},   /* ACOUSTIC */
    {64, 60, 56, 74, 58, 0, 0, 0},   /* DUB */
    {64, 64, 68, 56, 62, 6, 0, 12},  /* TECHNO */
    {62, 64, 64, 62, 66, 0, 0, 6},   /* BREAKS */
    {58, 62, 56, 68, 64, 0, 0, 8},   /* HIP HOP */
    {64, 64, 64, 60, 64, 0, 0, 0},   /* LATIN */
    {64, 66, 70, 48, 60, 10, 0, 18}, /* GLITCH */
    {64, 64, 64, 60, 58, 0, 8, 8},   /* MATH LAB */
};
