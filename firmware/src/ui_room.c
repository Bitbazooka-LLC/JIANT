/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The rooms: the playful look (docs/JIANT-EAR.es.md 0.11). Every button a room with its own colour field: HOME
 * black ((beta18) its night: HOME's sphere, ui_play.c), EDIT cobalt, ENV red, LFO black and green, FX black and sky, SEQ yellow, SCL green, ARP lilac, GLO cream, SAVE
 * pink, the menu black. room_apply (ui_draw, every frame) sets the palette (gfx.c ux) from the room's four colours:
 * the ground, the text, the theme (values, curves, the balls) and the accent (the one active thing), the rest blended
 * as JIANT's were (gen_ui_palettes.py derive); a room changed: the whole screen drawn again. Flat colours: no thermal
 * ramp on the values (ui_graph.c heat_on). The tracks' six colours (ui.c TRK_COL) the look's too. */
enum { RM_HOME, RM_EDIT, RM_ENV, RM_LFO, RM_FX, RM_SEQ, RM_SCL, RM_ARP, RM_GLO, RM_SAVE, RM_MENU, RM_GRAIN, RM_GEN, RM_N };
#define RM_CREAM 0xF77Bu                                /* #f2ecdc */
#define RM_COBALT 0x19FFu                               /* #1f3cff */
#define RM_RED 0xF9E5u                                  /* #ff3d2e */
#define RM_YEL 0xFE83u                                  /* #ffd21a */
#define RM_PINK 0xFC7Bu                                 /* #ff8fd8 */
#define RM_GREEN 0x158Du                                /* #17b26a */
#define RM_SKY 0x5E5Fu                                  /* #5cc8ff */
#define RM_LILAC 0xBD1Fu                                /* #b9a2ff */
#define RM_BLACK 0x1082u                                /* #111111 */
#define RM_INK 0x0000u
/* ground, text, theme, accent; the four knobs' balls */
static const uint16_t ROOM[RM_N][8] = {
    [RM_HOME] = {RM_BLACK, RM_CREAM, RM_CREAM, RM_RED,     RM_YEL, RM_PINK, RM_SKY, RM_GREEN},   /* ((beta18) the night: HOME's sphere) */
    [RM_EDIT] = {RM_COBALT, RM_CREAM, RM_PINK, RM_YEL,     RM_CREAM, RM_YEL, RM_PINK, RM_SKY},   /* ((beta20) four inks: the page's shapes) */
    [RM_ENV] = {RM_RED, RM_CREAM, RM_CREAM, RM_YEL,        RM_YEL, RM_BLACK, RM_YEL, RM_YEL},
    [RM_LFO] = {RM_BLACK, RM_CREAM, RM_GREEN, RM_PINK,     RM_GREEN, RM_CREAM, RM_CREAM, RM_PINK},
    [RM_FX] = {RM_BLACK, RM_CREAM, RM_SKY, RM_YEL,         RM_RED, RM_YEL, RM_SKY, RM_PINK},
    [RM_SEQ] = {RM_YEL, RM_BLACK, RM_BLACK, RM_RED,        RM_RED, RM_BLACK, RM_BLACK, RM_BLACK},
    [RM_SCL] = {RM_GREEN, RM_CREAM, RM_YEL, RM_PINK,       RM_YEL, RM_CREAM, RM_CREAM, RM_PINK},
    [RM_ARP] = {RM_LILAC, RM_BLACK, RM_BLACK, RM_RED,      RM_BLACK, RM_BLACK, RM_BLACK, RM_RED},
    [RM_GLO] = {RM_CREAM, RM_BLACK, RM_BLACK, RM_COBALT,   RM_SKY, RM_BLACK, RM_BLACK, RM_BLACK},
    [RM_SAVE] = {RM_PINK, RM_BLACK, RM_BLACK, RM_COBALT,   RM_BLACK, RM_BLACK, RM_BLACK, RM_COBALT},
    [RM_MENU] = {RM_BLACK, RM_CREAM, RM_YEL, RM_PINK,      RM_YEL, RM_CREAM, RM_CREAM, RM_PINK},
    [RM_GRAIN] = {RM_YEL, RM_BLACK, RM_BLACK, RM_RED,      RM_BLACK, RM_RED, RM_COBALT, RM_PINK},   /* EDIT on a GRAIN track */
    [RM_GEN] = {RM_PINK, RM_BLACK, RM_BLACK, RM_COBALT,    RM_BLACK, RM_BLACK, RM_BLACK, RM_CREAM},
};
static uint8_t room_now = 0xFF;
static uint16_t room_k[4];
static uint32_t room_of(void)
{
    static const uint8_t FAM_ROOM[FAM_COUNT] = {[FAM_HOME] = RM_HOME, [FAM_ENV] = RM_ENV, [FAM_LFO] = RM_LFO, [FAM_FX] = RM_FX,
                                                [FAM_SCL] = RM_SCL, [FAM_EDIT] = RM_EDIT, [FAM_GLO] = RM_GLO, [FAM_SAVE] = RM_SAVE,
                                                [FAM_ARP] = RM_ARP, [FAM_SEQ] = RM_SEQ, [FAM_TRK] = RM_GLO};
    if (ui.menu)
        return RM_MENU;
    if (ui.layer) {                                     /* a layer: its own room */
        static const uint8_t LR[LAYER_N] = {RM_HOME, RM_FX, RM_GLO, RM_SCL, RM_EDIT, RM_SEQ, RM_ENV, RM_SAVE, RM_HOME};
        return LR[ui.layer % LAYER_N];
    }
    if (ui.home)
        return RM_HOME;
    if (cur_page()->graph == GR_GEN || cur_page()->graph == GR_RADIO)
        return RM_GEN;
    if (cur_page()->fam == FAM_EDIT && trk_engp(TSEL) == &ENG_GRAIN)
        return RM_GRAIN;
    return FAM_ROOM[cur_page()->fam % FAM_COUNT];
}
static int room_light(void) { return room_now < RM_N && (ROOM[room_now][0] == RM_CREAM || ROOM[room_now][0] == RM_YEL ||
                                                          ROOM[room_now][0] == RM_PINK || ROOM[room_now][0] == RM_LILAC); }
static void room_apply(void)
{
    uint32_t r = room_of();
    static uint8_t sk = 0xFF;
    uint16_t c[8];
    if (r == room_now && sk == ux_skin)
        return;
    room_now = (uint8_t)r; sk = ux_skin;
    memcpy(c, ROOM[r], sizeof c);
    if (ux_skin == SK_INK)                              /* (beta65) ink: a dark room black, a light one paper */
    {   uint32_t k, lt = (uint32_t)room_light();
        c[0] = lt ? 0xFFFFu : RM_INK;
        for (k = 1; k < 8u; k++) if (c[k] == (lt ? RM_CREAM : RM_BLACK)) c[k] = lt ? RM_INK : RM_CREAM;   /* not lost on it */
        for (k = 4; k < 8u; k++) c[k] = 0xFFFFu;        /* (the knobs' cards: paper, their values black) */
        c[2] = c[3] = c[1];                             /* (the tabs and the one active thing: the text's ink) */
    }
    ux.bg = c[0];
    ux.text = c[1];
    ux.theme = c[2];
    ux.accent = c[3];
    ux.mid = ux_mix(c[0], c[1], 70);
    ux.dim = ux_mix(c[0], c[1], room_light() ? 62 : 40);   /* ((beta18) on a light room: stronger) */
    ux.line = ux_mix(c[0], c[1], 18);
    ux.surf = ux_mix(c[0], c[1], 7);
    ux.raise = ux_mix(ux.surf, c[1], 6);
    ux.sel = ux_mix(c[0], c[2], 80);
    ux.tint = ux_mix(c[0], c[2], 14);
    ux.rec = c[0] == RM_RED ? RM_INK : RM_RED;
    memcpy(room_k, &c[4], sizeof room_k);
    ux.k = room_k;
    ux.key = ux_mix(ux.bg, ux.text, UI_KEY_PCT);
    ux.lane = ux_mix(ux.surf, ux.theme, 10);
    ux.grid = ux_mix(ux.surf, ux.text, 6);
    ux.gen++;
    ui.force = 1;
    ui.head_sig = ~0u;
}
