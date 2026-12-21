/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* Small-canvas renderer (no full framebuffer). Draw text/lines into
 * an off-screen strip, then blit it in one DMA transfer. Pixels are stored
 * byte-swapped (the panel takes RGB565 big-endian).
 * Text and icons are 4-bit alpha bitmaps made at build time (tools/gen_aa_font.py: Inter Tight;
 * tools/gen_aa_icons.py: Fukiai). A glyph is trimmed to its ink box, advances are in 1/16 px, and
 * each glyph is rasterised at 1 << psh horizontal phases (S M L 2, S M 4 until 0.9.9-snd3: drawn at a pen of +0, +1/2 px);
 * cv_text takes the phase that puts it within a phase step of its true place. Blending uses a 16-entry
 * ramp per (ink, background) pair, cached, so a pixel costs a nibble read and a store. Colours come from the theme tokens. */
#if (!defined(EAR_COLOR) || !EAR_COLOR) && !defined(EAR_NO_LED)
#define EAR_LED 1                       /* (JIANT EAR Noir, the owner's approved "LED v2"): the screen an 80 x 80 matrix of
                                         * LEDs, every 3 x 3 px a dot of 2 x 2 at one of four levels (sk_blit), the type a
                                         * 5 x 7 face on that grid (text_run) */
#endif
typedef struct { uint16_t off, adv; int8_t bx, by; uint8_t bw, bh; } aag_t;   /* a glyph at a phase (ag) */
typedef struct { uint16_t off, adv; } aagh_t;   /* (0.9.0) a glyph: its phases' lowest data offset, the advance */
typedef struct {
    uint8_t h, asc, first, last, nex;   /* line height, baseline; ASCII range; extras */
    uint16_t nk;                        /* kerning: the glyphs ki covers (0: none) */
    const void *gh;                     /* byte-packed records, or aligned aagh_t in the wide format */
    const uint32_t *gp;                 /* .. and each phase's off - gh.off | bx + 1 << 10 | by << 13 | bw << 19 | bh << 26 */
    const uint8_t *data;
    const uint16_t *ki;                 /* (0.9.0) glyph a's pairs: kp[2 ki[a] .. 2 ki[a + 1] - 1] */
    const uint8_t *kp;                  /* .. each b (sorted) and the delta (int8, 1/16 px) */
    const uint8_t *ex;                  /* codes of the extra glyphs */
    uint8_t psh;                        /* log2 of the phases per glyph: entries i << psh .. (i << psh) + phases - 1 */
    const uint8_t *hc;                  /* data's Huffman code (cv_alpha_hc), 0 = 2 px per byte (cv_alpha) */
    uint8_t rise;                       /* the ink drawn this many rows higher (AF_X: S, where the 5 x 7 face was) */
} aafont_t;
typedef struct { const char *name; uint16_t c[12]; } ui_pal_t;   /* (ux's first twelve, tools/gen_ui_palettes.py) */
typedef struct { uint16_t off; uint8_t w; const char *label; } kc_t;
#include "ui_fonts.h"                   /* AF_S 12 px / 400, AF_M 15 px / 500, AF_L 28 px / 600 */
#define FONT_COMPACT (AF_S_COMPACT && AF_M_COMPACT && AF_L_COMPACT)
#define FONT_PHASES (AF_S_PHASES > 1 || AF_M_PHASES > 1 || AF_L_PHASES > 1)
#include "ui_palettes.h"
#include "ui_keycaps.h"                 /* KC_*: the keycaps / badges (tools/gen_aa_keycaps.py), KNOB_* arcs */
#define ELLIPSIS '\x85'                 /* the ellipsis glyph of AF_S and AF_M */

/* host tests hook in here (layout lint, draw cost); nothing in the firmware */
#ifndef GFX_HOOK_TEXT
#define GFX_HOOKS 0                     /* (the firmware: what only the hooks read is not even computed) */
#define GFX_HOOK_TEXT(x0, y0, x1, y1, s, flags) ((void)0)   /* an ink box; flags 1 ellipsised, 2 cut, 4 icon, 8 free text, 32 in a scrolled view */
#define GFX_HOOK_BLIT(x, y, r0) ((void)0)
#define GFX_HOOK_BEGIN() ((void)0)
#define GFX_HOOK_PIXELS(n) ((void)0)
#endif
#ifndef GFX_HOOK_SENT
#define GFX_HOOK_SENT(n) ((void)0)                   /* (0.9.0) pixels sent to the panel (the harness's LCD cost) */
#endif
#ifndef GFX_HOOKS
#define GFX_HOOKS 1
#endif
#ifndef GFX_HOOK_CELL
#define GFX_HOOK_CELL(x0, y0, x1, y1) ((void)0)    /* a cell, card, row or button (cv_rrect): a box touching it lies inside it */
#endif
#ifndef GFX_HOOK_INK
#define GFX_HOOK_INK(ink, bg) ((void)0)            /* a text, icon or keycap label's ink and what it is drawn on */
#endif
#ifndef GFX_HOOK_COVER
#define GFX_HOOK_COVER(x0, y0, x1, y1) ((void)0)   /* (0.9.5) an overlay (a toast's pill) hides what its canvas holds there */
#endif
#ifndef GFX_HOOK_RULE
#define GFX_HOOK_RULE(x, y, w, h) ((void)0)        /* a divider drawn on the screen (ui_draw.c lcd_rule): no box may touch it */
#endif
/* the alignment check (tests/ui_render.c): GFX_HOOK_ALIGN declares that the next item(s) drawn (a text, an icon, a
 * keycap, a cushion) are meant to sit centred in the box x0..x1, y0..y1 (canvas drawing coordinates, x1 y1 past it)
 * along AL_H and / or AL_V; AL_N(n): the next n items together. A text's ink is measured across (its glyphs' boxes)
 * and its capitals' band up and down (GFX_HOOK_PEN: its line top and face); an icon's ink from its cell
 * (GFX_HOOK_ITEM). The tag names the place in the report. */
#ifndef GFX_HOOK_ALIGN
#define GFX_HOOK_ALIGN(x0, y0, x1, y1, mode, tag) ((void)0)
#define GFX_HOOK_PEN(y, f) ((void)0)
#define GFX_HOOK_ITEM(x0, y0, x1, y1) ((void)0)
#define GFX_HOOK_ICON(x, y, size, id) ((void)0)        /* (an icon drawn: GFX_HOOK_ITEM with its ink, icons.c icon_ink) */
#endif
#define AL_H 1u                                    /* centred across */
#define AL_V 2u                                    /* centred up and down (a row's items: on the same centre line) */
#define AL_HV 3u
#define AL_B 4u                                    /* on the baseline y1 (a text: its capitals' bottom) */
#define AL_R 8u                                    /* the ink ending at x1 */
#define AL_PASS 16u                                /* (its item counts for the place declared before it too) */
#define AL_CELLS 32u                               /* the next cells (cv_rrect), not ink: a row of keys, a fill */
#define AL_N(n) ((uint32_t)(n) << 8)

#define CV_MAX (240u * 174u)      /* the graph strip: 240 x 150 (0.8.5: a lens page's panel, 140; was 124; 0.8.9 HUD's HOME:
                                   * its middle, 150) */
static uint16_t cv_px[CV_MAX] __attribute__((section(".pool"), aligned(4)));
static uint32_t cv_w, cv_h;
static uint16_t cv_bg;           /* what cv_begin cleared the canvas to */
static uint8_t cv_scroll;        /* 1: drawing a scrolled view (its text may run past the canvas) */
static int32_t cv_oy;            /* y offset for graph drawing */
static void (*cv_vm)(int32_t *p, uint16_t *c) __attribute__((section(".pool")));   /* (V10.8.67, in the pool) HOME > VISUAL's map (ui_lzhome.c vis_mp): while set, every line
                                                  * and box drawn passes through it (Q4 points; the colour once a line) */
static int16_t cv_cy0, cv_cy1;   /* text clip: canvas rows cv_cy0 .. cv_cy1 - 1 (cv_begin: the whole canvas) */
static uint8_t cv_flip;          /* cv_alpha_hc: the cell mirrored left <-> right (the header's metronome, ui_draw.c) */
static uint8_t cv_turn;          /* cv_alpha_hc: the cell turned a quarter left (cv_text_up) */
/* (0.9.5) the texts drawn on the canvas since cv_begin (their ink boxes, canvas rows: x0 y0 x1 y1), so an overlay (ui_graph.c
 * toast_pill) can keep clear of them; past CV_NTXT the last one grows to take the rest in */
#define CV_NTXT 32u
static int16_t cv_txt[CV_NTXT][4] __attribute__((section(".lowbuf")));   /* (V10.8.79: LOWBUF, the pool's room for the
                                                         * project's DRONE CLAY lines) */
static uint8_t cv_ntxt __attribute__((section(".pool")));
static uint8_t cv_halo __attribute__((section(".pool")));   /* a rounded box's corners blended onto what the canvas holds
                                 * (cv_rrect: the toast's pill; 0.8.9 .. V10.7.22 HUD's and AIR's words outlined too) */

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

/* ------------------------------------------------------------- theme --- */
/* Twelve stored colours per palette (ui_pal_t c[], in this order), four derived (tools/gen_ui_palettes.py) */
static struct {
    uint16_t bg, surf, text, theme, accent, mid, dim, line, sel, tint, rec, raise;
    uint16_t key, lane, grid;
    const uint16_t *k;           /* KNOB 1..4's colours, the palette's (tools/gen_ui_palettes.py KNOBS) */
    uint32_t gen;                /* bumped by palette_set (the text ramps follow) */
} ux;
/* (STYLE, 1.0: FLAT the filled SURF cards and panels, LINE 1 px dividers instead; LINE is retired, FLAT the one style) */
/* (0.8.9 .. V10.7.22 MENU > SKIN: COLORS, AIR. V10.7.23, the owner: COLORS the one skin, the knobs' cards outlined) */
#define T_K(c) ux.k[(c) & 3u]    /* KNOB c's colour: the palette's four, on its card's value and gauge */
#define T_BG ux.bg               /* background */
#define T_SURF ux.surf           /* dialogs, menu rows, mixer strips */
#define T_TEXT ux.text           /* primary text */
#define T_THEME ux.theme         /* values, curves, the gauge's end line */
#define T_ACCENT ux.accent       /* the one active thing: hot knob, cursor, playhead */
#define T_MID ux.mid             /* labels, units, secondary text */
#define T_DIM ux.dim             /* inactive, empty */
#define T_LINE ux.line           /* 1 px dividers, gauge track */
#define T_SEL ux.sel             /* selection and gauge fill */
#define T_TINT ux.tint           /* a faint theme area */
#define T_INK ((uint16_t)0u)     /* text on T_SEL / T_THEME / T_ACCENT / T_REC, a keycap's label: black, every palette */
#define T_REC ux.rec             /* REC: red */
#define T_RAISE ux.raise         /* a raised area on a surface: stubs, guides, slots, chips, button wells */
#define T_KEY ux.key             /* a keycap's fill (its label: T_INK; unavailable: a T_DIM fill) */
#define T_LANE ux.lane           /* the piano roll: an in-scale row (SURF -> THEME 10 %) */
#define T_GRID ux.grid           /* the piano roll: a step line (SURF -> TEXT 6 %; beats and C rows: RAISE) */
#define NPALETTES UI_NPALETTES

/* a + (b - a) * pct / 100 per channel, rounded */
static uint16_t ux_mix(uint16_t a, uint16_t b, int32_t pct)
{
    static const uint8_t SH[3] = {11, 5, 0}, MK[3] = {31, 63, 31};
    uint32_t out = 0, k;
    for (k = 0; k < 3u; k++) {
        int32_t x = (a >> SH[k]) & MK[k], d = (((b >> SH[k]) & MK[k]) - x) * pct;
        out |= (uint32_t)(x + (d + (d >= 0 ? 50 : -50)) / 100) << SH[k];
    }
    return (uint16_t)out;
}

static uint8_t ux_skin, sk_dirty;                      /* (beta63) the skin (sk_c below); a change: every cell sent again */
#ifdef EAR_LED
static uint8_t led_style;                              /* (LED, Noir: the matrix fixed; COLOR its glow: DOTS DARK GLOW) */
static uint8_t led_gap_ok;                              /* (beta99) the dark rows already dark on the panel: not sent again
                                                         * (a whole-screen fill writes them: the boot's, main.c) */
#endif
static void palette_set(uint32_t i)
{
#ifdef EAR_MONO
    i = UI_JIANT_INDEX;                                /* (beta124: Noir's greys, whatever the menu says) */
#endif
#ifdef EAR_LED
    led_style = (uint8_t)(i % 3u);
    i = UI_JIANT_INDEX;                                /* (always the ink skin: the LED look never goes) */
#endif
    ux_skin = (uint8_t)(i % NPALETTES);
    sk_dirty = 1;
    const ui_pal_t *p = &UI_PALETTES[i % NPALETTES];
    memcpy(&ux.bg, p->c, sizeof p->c);           /* the stored twelve */
    ux.k = UI_KNOBS[i % NPALETTES];
    ux.key = ux_mix(ux.bg, ux.text, UI_KEY_PCT);
    ux.lane = ux_mix(ux.surf, ux.theme, 10);
    ux.grid = ux_mix(ux.surf, ux.text, 6);
    ux.gen++;                                    /* the text ramps change with the palette */
}

/* settings store a tagged id, UI_PAL_TAG + what the palette is saved as (UI_PAL_STORED: the place its nearest one had
 * in the firmware up to V10.7.18, so that firmware's settings land on the nearest of the family and it reads these
 * as its nearest); ids below 20 are the palettes of the earliest firmware; anything else: JIANT */
static uint32_t palette_from_stored(uint32_t v)
{
    if (v - UI_PAL_TAG < sizeof UI_PAL_READ) return UI_PAL_READ[v - UI_PAL_TAG];
    return v < 20u ? UI_PALETTE_MIGRATE[v] : UI_JIANT_INDEX;
}
static uint32_t palette_to_stored(uint32_t i) { return UI_PAL_TAG + UI_PAL_STORED[i % NPALETTES]; }
static int palette_stored_ok(uint32_t v) { return v < 20u || v - UI_PAL_TAG < sizeof UI_PAL_READ; }

static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }

/* ------------------------------------------------------------ canvas --- */
static void cv_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    uint32_t i, n;
    uint16_t s = swap16(bg);
    if (w * h > CV_MAX)
        h = CV_MAX / w;
    lcd_sync();                     /* the last blit may still read cv_px */
    GFX_HOOK_BEGIN();
    cv_w = w;
    cv_h = h;
    cv_cy0 = 0;
    cv_cy1 = (int16_t)h;
    cv_bg = bg;
    cv_ntxt = 0;
    n = w * h;
    for (i = 0; i < n; i++)
        cv_px[i] = s;
}

/* (0.9.5) holes in the screen: while a dialog's box is up over a live page (ui_draw.c ui_draw_page), what the page sends
 * there is left out (a band at a time round each hole), so the page goes on drawing and moving round the box and nothing
 * blacks it out. No hole (the rest of the time): straight to the panel */
#define SCR_HOLES 3u
static int16_t scr_hole[SCR_HOLES][4];  /* x, y, w, h */
static uint8_t scr_nhole;
static void scr_holes(const int16_t (*r)[4], uint32_t n)
{
    uint32_t i;
    scr_nhole = (uint8_t)(n < SCR_HOLES ? n : SCR_HOLES);
    for (i = 0; i < scr_nhole; i++) {
        scr_hole[i][0] = r[i][0]; scr_hole[i][1] = r[i][1]; scr_hole[i][2] = r[i][2]; scr_hole[i][3] = r[i][3];
    }
}
/* (JIANT EAR beta63, the owner: "habria que hacer funcionar los skins") MENU > DISPLAY > COLOR: the skin, a colour
 * transform on what goes to the panel (the playful UI's rooms draw their own inks: every page, the header and the cards
 * turned at once): JIANT as drawn; SELVA the hues turned (red to green); CONTRAST inverted; BRASA embers; ABISAL the
 * hues turned the other way (red to blue); HUESO bone, one warm grey; NEON saturated. A 3 x 3 mix on 8-bit RGB (/256)
 * and an offset; a pixel at a time into a row (two rows: one goes out while the next is made) */
static const int16_t SK_M[7][12] = {
    {256, 0, 0, 0, 256, 0, 0, 0, 256, 0, 0, 0},
    {0, 0, 256, 256, 0, 0, 0, 256, 0, 0, 0, 0},
    {-256, 0, 0, 0, -256, 0, 0, 0, -256, 255, 255, 255},
    {256, 77, 0, 0, 192, 0, 0, 0, 77, 0, 0, 0},
    {0, 256, 0, 0, 0, 256, 256, 0, 0, 0, 0, 0},
    {256, 0, 0, 0, 256, 0, 0, 0, 256, 0, 0, 0},
    {399, -121, -22, -62, 340, -22, -62, -121, 439, 0, 0, 0}};
/* (beta65, the owner: "es demasiado colorido ... un camino blanco y negro") JIANT, the default, is ink: black and white
 * and the greys between for what is grey (the text, the lines); a colour a halftone of white dots on black, as dense as
 * the colour is bright (a 4 x 4 Bayer screen tied to the panel's pixels): every track its own texture. COLOR (HUESO's
 * place): the colours as they were */
#if !defined(EAR_COLOR) || !EAR_COLOR || defined(EAR_MONO)   /* (beta95: Noir, as core.h says it; core.h comes after gfx.c in
                                                         * felucca.c, so EAR_NOIR was not yet defined here on the FM-1: the
                                                         * device drew the raw canvas, no dots, since beta65; the emulator
                                                         * includes core.h first) */
#define SK_INK 0u
#define SK_ID 5u
#else                                                   /* (JIANT EAR Color: JIANT the colours as they are, no ink) */
#define SK_INK 255u
#define SK_ID 0u
#endif
static const uint8_t SK_B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static uint16_t sk_in = 1, sk_out, sk_sk = 255, sk_lv;   /* the last colour: out (solid) or lv 1..16 (dots) */
static uint16_t sk_c(uint16_t c)                        /* c (RGB565, as drawn) in the skin; ink: sk_lv set for dots */
{
    const int16_t *m = SK_M[ux_skin % 7u];
    int32_t r, g, b, o[3], k, mx, mn, l;
    if (c == sk_in && sk_sk == ux_skin) return sk_out;
    if (c == 0xF821u || c == 0x2B5Fu) { sk_in = c; sk_sk = ux_skin; sk_lv = 0; return sk_out = c; }   /* (NOIR's colour fringes: as they are) */
    r = (c >> 11) << 3; r |= r >> 5; g = ((c >> 5) & 63) << 2; g |= g >> 6; b = (c & 31) << 3; b |= b >> 5;
    sk_in = c; sk_sk = ux_skin; sk_lv = 0;
    if (ux_skin == SK_INK) {
        mx = r > g ? r : g; mx = mx > b ? mx : b; mn = r < g ? r : g; mn = mn < b ? mn : b;
        l = (77 * r + 151 * g + 28 * b) >> 8;
        if (mx - mn < 40) { o[0] = o[1] = o[2] = l; }
        else if ((l = (l + mx) / 2 * 17 / 256) >= 14) {
#ifdef EAR_MONO
            o[0] = o[1] = o[2] = 205;                   /* (beta124: a bright colour a light grey, paper stays white:
                                                         * a yellow track on cream not lost) */
#else
            o[0] = o[1] = o[2] = 255;                   /* bright: paper */
#endif
        }
        else { sk_lv = (uint16_t)(l < 1 ? 1 : l); o[0] = o[1] = o[2] = 0; }
#if defined(EAR_MONO) && !defined(NOIR_PAL)
#define NOIR_PAL 2                                      /* (beta124, the owner: "muy dificil de leer los parametros con la
                                                         * estetica de leds": Noir is Color's screens in six flat greys,
                                                         * no dots, no LED matrix) */
#endif
#ifdef NOIR_PAL                                         /* (a study, emulator only: flat greys instead of the dots) */
        {
            static const uint8_t G6[6] = {0, 48, 96, 150, 205, 255};
            int32_t v = sk_lv ? sk_lv * 255 / 16 : o[0], q;
            sk_lv = 0;
            if (NOIR_PAL == 2) { for (q = 0, k = 1; k < 6; k++) if ((v > G6[k] ? v - G6[k] : G6[k] - v) < (v > G6[q] ? v - G6[q] : G6[q] - v)) q = k; v = G6[q]; }
            else v = (v + 42) / 85 * 85;
            if (NOIR_PAL == 3) v = 255 - v;
            o[0] = o[1] = o[2] = v;
        }
#endif
    } else
        for (k = 0; k < 3; k++) {
            o[k] = (m[k * 3] * r + m[k * 3 + 1] * g + m[k * 3 + 2] * b) / 256 + m[9 + k];
            o[k] = o[k] < 0 ? 0 : o[k] > 255 ? 255 : o[k];
        }
    sk_out = (uint16_t)((o[0] >> 3) << 11 | (o[1] >> 2) << 5 | o[2] >> 3);
    return sk_out;
}
static uint16_t sk_row[2][240];
static uint8_t sk_k;
static uint16_t sk_px(uint16_t v, uint32_t x, uint32_t y)        /* a pixel (as sent: swapped) in the skin at x, y */
{
    v = sk_c((uint16_t)(v >> 8 | v << 8));
    if (sk_lv) v = sk_lv > SK_B[(y & 3u) * 4u + (x & 3u)] ? 0xFFFFu : 0u;
    return (uint16_t)(v >> 8 | v << 8);
}
#ifdef EAR_LED
/* (LED) a block's level 0..3 from its luminance; the four lights, as sent (byte-swapped) */
#define LED_OFF 0x1515u                                 /* #151515: an LED off, still seen */
static const uint16_t LED_KS[3][4] = {                 /* swapped; DOTS: #151515 #707070 #c8c8c8 #fff, DARK: the unlit
                                                        * #080808, GLOW: #242424 #5a5a5a #a8a8a8 #fff (beta97, the owner on
                                                        * the FM-1: "lo siento un poco apagado": a dot lights 4 of its 9 px,
                                                        * the greys up from #4a4a4a #8c8c8c) */
    {0xA210u, 0x9294u, 0x59CEu, 0xFFFFu}, {0x4108u, 0x9294u, 0x59CEu, 0xFFFFu},   /* (beta101: the dim #909090, was #707070:
                                                        * "paginas secundarias que no tienen contraste") */ {0x2421u, 0xCB5Au, 0x55ADu, 0xFFFFu}};
#define LED_K LED_KS[led_style % 3u]
static uint32_t led_lum(uint16_t v)                      /* v as sent (swapped): 0 .. 255 */
{
    uint32_t c = (uint16_t)(v >> 8 | v << 8), r = (c >> 11) << 3, g = ((c >> 5) & 63u) << 2, b = (c & 31u) << 3;
    return (77u * r + 151u * g + 28u * b) >> 8;
}
static uint32_t led_lv(uint32_t l) { return l > 130u ? 3u : l > 64u ? 2u : l > 24u ? 1u : 0u; }   /* (beta97: was 150 80 28) */
/* the rows y .. y + h - 1 of a rectangle at x, w wide: every 3 x 3 block of the panel (its corner at multiples of 3)
 * one dot, its 2 x 2 lit at the level of the block, the third row and column dark. (beta97, the owner on the FM-1: "gasta
 * muchisima cpu") the LED UI draws on the grid of 3: a block's level from one pixel of it (the middle of its part inside
 * the rectangle; was the mean of nine, each block twice), a block row's line made once and sent for both its lit rows in
 * one window (LCD_HAS_STRIDE: stride 0), the dark row a fill */
/* (beta116, the owner's halftone: "ensanchando los puntos con mas jerarquia ... como un half tone") a dot's size says what
 * matters: three inks the drawing marks it with (as drawn) light a dot whole (LED_X: 3 x 3, the dots touch: the room's name,
 * the knob turning), small (LED_T: 1 px, white: the other knobs' names) or plain on a picture (LED_P); a picture
 * (led_half, play_mid) one light down, each dot whole inside the shape and small at its edge (two of its four neighbours
 * dark), and while it plays (led_scan) a line reading it down at the tempo, the dots it crosses whole and white, the dark
 * ones under it faint; led_nz: a few dark dots of the picture faintly lit, the air picked up */
#define LED_X 0xFFDFu
#define LED_T 0x4A69u
#define LED_P 0xFFFEu
static uint8_t led_half, led_pic, led_gd[10];   /* (led_pic: a picture drawn: its words LED_P) */                    /* (led_gd: a dark row a whole dot lit, to be darkened again) */
static int32_t led_scan = -1;                           /* (the block row the line reads, in the band; -1: none) */
static uint32_t led_nz;
static uint16_t led_lc_c = 1;
static uint32_t led_h(uint32_t a) { a ^= a >> 16; a *= 0x7FEB352Du; a ^= a >> 15; return a ^ (a >> 13); }
static uint8_t led_lc_q, led_lc_s;
static uint32_t led_cls(uint16_t v)                      /* v as sent: its light (bits 0, 1), 16 small, 32 whole, 64 plain */
{
    if (v != led_lc_c || led_lc_s != led_style) {
        led_lc_c = v; led_lc_s = led_style;
        led_lc_q = (uint8_t)(v == 0xDFFFu ? 3u | 32u : v == 0x694Au ? 3u | 16u : v == 0xFEFFu ? 3u | 64u : v == 0x4A4Au ? 2u | 64u : led_lv(led_lum(v)));
    }
    return led_lc_q;
}
/* the dots of the block row b0 (its top), x .. x + w - 1 of the rectangle: q[block - x / 3]; past the rectangle: dark.
 * (beta101) a block's light: the brightest of its diagonal's three pixels (any thin line across the block crosses it) */
static void led_row(uint8_t *q, const uint16_t *px, uint32_t stride, uint32_t x, uint32_t y, uint32_t w, uint32_t h, int32_t b0)
{
    const uint16_t *r3[3];
    uint32_t k, a0, n = (x + w + 2u) / 3u - x / 3u;
    if (b0 + 2 < (int32_t)y || b0 >= (int32_t)(y + h)) { for (k = 0; k < n; k++) q[k] = 0; return; }
    for (k = 0; k < 3u; k++) {
        int32_t ry = b0 + (int32_t)k < (int32_t)y ? (int32_t)y : b0 + (int32_t)k >= (int32_t)(y + h) ? (int32_t)(y + h) - 1 : b0 + (int32_t)k;
        r3[k] = px + (uint32_t)(ry - (int32_t)y) * stride;
    }
    for (a0 = x - x % 3u; a0 < x + w; a0 += 3u) {
        uint32_t cx[3];
        uint16_t v, v1, v2;
        for (k = 0; k < 3u; k++) cx[k] = a0 + k < x ? 0u : a0 + k >= x + w ? w - 1u : a0 + k - x;
        v = r3[0][cx[0]]; v1 = r3[1][cx[1]]; v2 = r3[2][cx[2]];
        if (v1 != v || v2 != v) {                       /* (all one: a flat block, most of them) */
            uint32_t m = led_lum(v), m1 = led_lum(v1), m2 = led_lum(v2);
            if (m1 > m) { v = v1; m = m1; }
            if (m2 > m) v = v2;
        }
        q[a0 / 3u - x / 3u] = (uint8_t)led_cls(v);
    }
}
static void led_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint32_t stride)
{
    static uint8_t qa[82], qb[82], qc[82], sz[82];
    static uint16_t col[82];
    uint8_t *qp = qa, *qq = qb, *qn = qc, *t;
    uint32_t bx0, nb, i, r;
    int32_t b0, first;
    if (w > 240u) w = 240u;
    bx0 = x / 3u; nb = (x + w + 2u) / 3u - bx0;
    first = (int32_t)(y - y % 3u);
    if (led_half) led_row(qp, px, stride, x, y, w, h, first - 3);
    led_row(qq, px, stride, x, y, w, h, first);
    for (b0 = first; b0 < (int32_t)(y + h); b0 += 3) {
        int32_t br = (b0 - first) / 3, big = 0, small = 0;
        if (led_half) led_row(qn, px, stride, x, y, w, h, b0 + 3);
        for (i = 0; i < nb; i++) {                      /* (each dot: its size, its light) */
            uint32_t c = qq[i], lv = c & 3u, s = c & 32u ? 3u : c & 16u ? 1u : 2u;
            if (!lv) {
                uint16_t o = LED_K[0];
                if (led_half && br == led_scan) o = 0x8631u;   /* (#303030, swapped) */
                else if (led_nz && led_h(led_nz + (uint32_t)br * 977u + i * 131u) % 37u == 0u) o = 0x4529u;   /* (#282828) */
                sz[i] = 0; col[i] = o;
                continue;
            }
            if (led_half && !(c & 96u)) {
                uint32_t nn = ((qp[i] & 3u) != 0) + ((qn[i] & 3u) != 0) + (i > 0 && (qq[i - 1] & 3u)) + (i + 1 < nb && (qq[i + 1] & 3u));
                lv = lv > 1u ? lv - 1u : 1u;
                s = nn <= 2u ? 1u : 2u;
                if (br == led_scan) { lv = 3u; s = 3u; }
                else if (br + 1 == led_scan) lv = 3u;
            }
            sz[i] = (uint8_t)s; col[i] = LED_K[lv];
            big |= s == 3u; small |= s == 1u;
        }
        for (r = 0; r < 3u; r++) {
            uint32_t ay = (uint32_t)b0 + r;
            uint16_t *o;
            if (ay < y) continue;
            if (ay >= y + h) break;
            if (r == 2u && !big) {                      /* (the dark row: dark already, nothing sent; beta99) */
                uint32_t gb = ay / 3u;
                if (!led_gap_ok || (led_gd[gb >> 3] >> (gb & 7u) & 1u)) {
                    lcd_fill(x, ay, w, 1u, 0u);
                    if (!x && w == 240u) led_gd[gb >> 3] &= (uint8_t)~(1u << (gb & 7u));
                }
                continue;
            }
            o = sk_row[sk_k ^= 1u];
            for (i = 0; i < w; i++) {
                uint32_t ax = x + i, k = ax / 3u - bx0, p = ax % 3u, s = sz[k];
                o[i] = s == 3u || (r < 2u && p < 2u && (s == 2u || !s || (s == 1u && !p && !r))) ? col[k] : 0u;
            }
            if (r == 2u) { uint32_t gb = ay / 3u; led_gd[gb >> 3] |= (uint8_t)(1u << (gb & 7u)); }
#ifdef LCD_HAS_STRIDE
            if (r == 0u && !small && ay + 1u < y + h) { lcd_blit_stride(x, ay, w, 2u, o, 0u); r = 1u; continue; }   /* (both lit rows one window) */
#endif
            lcd_blit(x, ay, w, 1u, o);
        }
        if (led_half) { t = qp; qp = qq; qq = qn; qn = t; }   /* (the rows roll: above, this, below) */
        else led_row(qq, px, stride, x, y, w, h, b0 + 3);
    }
}
#endif
#ifdef EAR_LED
static uint8_t led_plain;                               /* (beta126, the owner: "cambiar solamente los casilleros de
                                                         * parametros y pads"): set, a strip goes to the panel as drawn,
                                                         * crisp, no LEDs (the knobs' cards, the pads) */
#endif
static void sk_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint32_t stride)
{
#ifdef EAR_LED
    if (ux_skin == SK_INK && led_plain) {
        uint32_t r, gb;
        for (r = 0; r < h; r++) lcd_blit(x, y + r, w, 1u, px + r * stride);
        for (gb = y / 3u; gb <= (y + h - 1u) / 3u && gb < 80u; gb++) led_gd[gb >> 3] |= (uint8_t)(1u << (gb & 7u));   /* (its rows
                                                         * not dark: the LEDs after it send them again) */
        return;
    }
    if (ux_skin == SK_INK) { led_blit(x, y, w, h, px, stride); return; }
#endif
    uint32_t r, i;
    if (ux_skin == SK_ID) {
        if (w == stride) lcd_blit(x, y, w, h, px);
        else for (r = 0; r < h; r++) lcd_blit(x, y + r, w, 1u, px + r * stride);
        return;
    }
    for (r = 0; r < h; r++) {
        uint16_t *o = sk_row[sk_k ^= 1u];
        const uint16_t *p = px + r * stride;
        for (i = 0; i < w && i < 240u; i++) o[i] = sk_px(p[i], x + i, y + r);
        lcd_blit(x, y + r, w, 1u, o);
    }
}
static void sk_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t r, i;
#ifdef EAR_LED
    if (ux_skin == SK_INK && w <= 240u) {                /* (a fill: its dots, all at its colour's level; beta97: the line
                                                         * made once, a block row's lit rows in one window) */
        uint16_t lit = LED_K[led_lv(led_lum(swap16(c)))], *o = sk_row[sk_k ^= 1u];
        uint32_t ay = y;
        if (!x && !y && w == 240u && h == 240u) {      /* (a whole screen: every dark row written, then known dark) */
            led_gap_ok = 0;
            memset(led_gd, 0, sizeof led_gd);
            for (i = 0; i < w; i++) o[i] = (x + i) % 3u == 2u ? 0u : lit;
            for (; ay < 240u; ay++)
                if (ay % 3u == 2u) lcd_fill(0, ay, 240u, 1u, 0u);
#ifdef LCD_HAS_STRIDE
                else if (ay % 3u == 0u) { lcd_blit_stride(0, ay, 240u, 2u, o, 0u); ay++; }
#else
                else lcd_blit(0, ay, 240u, 1u, o);
#endif
            led_gap_ok = 1;
            return;
        }
        for (i = 0; i < w; i++) o[i] = (x + i) % 3u == 2u ? 0u : lit;
        while (ay < y + h) {
            uint32_t n = ay % 3u == 2u ? 1u : (ay % 3u == 0u && ay + 1u < y + h ? 2u : 1u);
            if (ay % 3u == 2u) { if (!led_gap_ok) lcd_fill(x, ay, w, 1u, 0u); }
#ifdef LCD_HAS_STRIDE
            else lcd_blit_stride(x, ay, w, n, o, 0u);
#else
            else for (r = 0; r < n; r++) lcd_blit(x, ay + r, w, 1u, o);
#endif
            ay += n;
        }
        return;
    }
#endif
    if (ux_skin == SK_ID) { lcd_fill(x, y, w, h, c); return; }
    c = sk_c(c);
    if (!sk_lv || w > 240u) { lcd_fill(x, y, w, h, c); return; }
    c = swap16(sk_in);
    for (r = 0; r < h; r++) {                    /* dots: a row at a time */
        uint16_t *o = sk_row[sk_k ^= 1u];
        for (i = 0; i < w; i++) o[i] = sk_px(c, x + i, y + r);
        lcd_blit(x, y + r, w, 1u, o);
    }
}
/* x, y, w, h less holes k..: the parts sent (px: rows of stride pixels; else a fill of c) */
static void scr_out(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *px, uint32_t stride, uint16_t c, uint32_t k)
{
    int32_t hx, hy, hx1, hy1, y0, y1, r;
    if (w <= 0 || h <= 0)
        return;
    if (k >= scr_nhole) {
        if (!px)
            sk_fill((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, c);
        else
            sk_blit((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, px, stride);
        (void)r;
        return;
    }
    hx = scr_hole[k][0]; hy = scr_hole[k][1]; hx1 = hx + scr_hole[k][2]; hy1 = hy + scr_hole[k][3];
    if (hx >= x + w || hx1 <= x || hy >= y + h || hy1 <= y) {
        scr_out(x, y, w, h, px, stride, c, k + 1u);
        return;
    }
    y0 = hy > y ? hy : y;
    y1 = hy1 < y + h ? hy1 : y + h;
    scr_out(x, y, w, y0 - y, px, stride, c, k + 1u);                                   /* above it */
    scr_out(x, y1, w, y + h - y1, px ? px + (uint32_t)(y1 - y) * stride : 0, stride, c, k + 1u);   /* below */
    if (hx > x)                                                                         /* left of it */
        scr_out(x, y0, hx - x, y1 - y0, px ? px + (uint32_t)(y0 - y) * stride : 0, stride, c, k + 1u);
    if (hx1 < x + w)                                                                    /* right */
        scr_out(hx1, y0, x + w - hx1, y1 - y0, px ? px + (uint32_t)(y0 - y) * stride + (uint32_t)(hx1 - x) : 0, stride, c, k + 1u);
}
static void scr_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    if (!scr_nhole) sk_fill(x, y, w, h, c);
    else scr_out((int32_t)x, (int32_t)y, (int32_t)w, (int32_t)h, 0, 0u, c, 0u);
}
static void scr_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    if (!scr_nhole) sk_blit(x, y, w, h, px, w);
    else scr_out((int32_t)x, (int32_t)y, (int32_t)w, (int32_t)h, px, w, 0u, 0u);
}
#ifdef LCD_HAS_STRIDE
static void scr_blit_stride(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint32_t stride)
{
    if (!scr_nhole) { if (ux_skin != SK_ID) sk_blit(x, y, w, h, px, stride); else lcd_blit_stride(x, y, w, h, px, stride); }
    else scr_out((int32_t)x, (int32_t)y, (int32_t)w, (int32_t)h, px, stride, 0u, 0u);
}
#define lcd_blit_stride scr_blit_stride
#endif
#define lcd_fill scr_fill               /* (everything after: through the holes) */
#define lcd_blit scr_blit

static uint8_t dc_stale;          /* (0.9.0) a strip went to the panel outside cv_blit_cells: the cells' hashes are stale */
static __attribute__((noinline)) void dc_touch(uint32_t x, uint32_t y);
static void cv_blit(uint32_t x, uint32_t y)
{
    GFX_HOOK_BLIT(x, y, 0u);
    GFX_HOOK_SENT(cv_w * cv_h);
    dc_touch(x, y);
    lcd_blit(x, y, cv_w, cv_h, cv_px);
}

/* canvas rows r0 .. cv_h-1 only, to screen row y + r0 */
static void cv_blit_from(uint32_t x, uint32_t y, uint32_t r0)
{
    GFX_HOOK_BLIT(x, y, r0);
    dc_touch(x, y);
    if (r0 < cv_h) {
        GFX_HOOK_SENT(cv_w * (cv_h - r0));
        lcd_blit(x, y + r0, cv_w, cv_h - r0, cv_px + r0 * cv_w);
    }
}

/* (0.9.0) SKIN HUD's HOME (ui_draw.c ui_draw_page): every strip is drawn whole each frame, the beings swimming under all of
 * them, but only what changed goes to the panel (at 12 MHz the whole screen took ~77 ms, the UI ~12 frames a second). Each
 * strip is cut in 8 x 4 cells, a hash of each kept; the runs of cells whose hash changed are sent (cv_blit_cells), a row
 * of them a window. A frame drawn in full (dc_frame(1): ui.force, a page change, a wake, a blit outside the cells) sends
 * them all. A cell goes out when any of its pixels changed (a 16-bit hash, snd7: 3.8 kB of the pool back; a change missed
 * about once in 65536 changed cells, and one cell of each strip a frame sent anyway, in turn: a miss mended within seconds)
 * (V10.40: a strip's n / 128 + 1 cells a frame, side by side (one window): every strip sent again within ~128 frames (~10 s;
 * HOME's panel strip, 1140 cells, took ~95 s), ~7 % more sent. A wider hash would want 3.8 kB more of the pool) */
#ifndef DC_CW
#define DC_CW 8u                        /* a cell: 8 x 4 (8 x 8 sent ~15 % more, 4 x 4 wants twice the hashes) */
#define DC_CH 4u
#endif
#define DC_MAX 1920u                    /* cells: HUD's HOME has 1878 (header 180, tabs 150, the panel 1140, the knobs 4 x 72,
                                         * the footer 120): 3.8 kB of the pool */
#define DC_STRIPS 10u
#define DC_USE (DC_MAX - 32u)           /* (codex/anim) the cells the strips may take (HUD's HOME 1878); the last 64 B of the
                                         * hashes keep the animation's clock, its detail (ui.c anim_st): no new RAM, the RAM's
                                         * layout (and so the sound code's addressing) as it was */
static uint16_t dc_hash[DC_MAX] __attribute__((section(".pool"), aligned(4)));   /* (beta25: aligned: ui.c anim_st, 32-bit words, lives in its tail; at 2 the FM-1 crashed MA on its first frame) */
static uint16_t dc_roll __attribute__((section(".pool")));   /* (the cell sent anyway, in turn) */
static struct { int16_t x, y, w, h; uint16_t base, n; } dc_st[DC_STRIPS] __attribute__((section(".pool")));
static uint8_t dc_n __attribute__((section(".pool")));
static uint8_t dc_all __attribute__((section(".pool")));
#ifndef LCD_HAS_STRIDE
static void lcd_blit_stride(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint32_t stride)
{
    uint32_t r;
    for (r = 0; r < h; r++)
        lcd_blit(x, y + r, w, 1u, px + r * stride);
}
#endif
/* (codex/anim) a strip sent whole at x, y (the canvas's size): the cells' hashes stale only where its rows lie over a strip
 * of cells (COLORS' panel is one: ui_graph.c draw_graph; the header's, the cards' and the footer's rows leave it be) */
static __attribute__((noinline)) void dc_touch(uint32_t x, uint32_t y)
{
    (void)x;                                    /* (HUD's HOME: its strips the whole screen, any blit over one; COLORS: the
                                                 * panel the one strip) */
    if (dc_n > 1u || (dc_n && (int32_t)y < dc_st[0].y + dc_st[0].h && dc_st[0].y < (int32_t)(y + cv_h)))
        dc_stale = 1;
}
static void dc_frame(int all)           /* a frame of cells begins; all: every cell sent (the strips found again) */
{
    dc_all = (uint8_t)(all || dc_stale || sk_dirty);
    dc_stale = 0;
    sk_dirty = 0;
    if (dc_all)
        dc_n = 0;
}
static void dc_send(uint32_t x, uint32_t y, uint32_t sx, uint32_t sy, uint32_t w, uint32_t h)
{
    GFX_HOOK_SENT(w * h);
    if (w == cv_w)
        lcd_blit(x + sx, y + sy, w, h, cv_px + sy * cv_w);
    else
        lcd_blit_stride(x + sx, y + sy, w, h, cv_px + sy * cv_w + sx, cv_w);
}
static uint32_t dc_cell(uint32_t cx, uint32_t cy)     /* the hash of canvas cell cx, cy */
{
    uint32_t x0 = cx * DC_CW, y0 = cy * DC_CH, w = cv_w - x0 < DC_CW ? cv_w - x0 : DC_CW;
    uint32_t h = cv_h - y0 < DC_CH ? cv_h - y0 : DC_CH, r, k, hs = 2166136261u;
    for (r = 0; r < h; r++) {
        const uint16_t *p = cv_px + (y0 + r) * cv_w + x0;
        for (k = 0; k < w; k++)
            hs = (hs ^ p[k]) * 16777619u;
    }
    return hs;
}
static __attribute__((noinline)) void cv_blit_cells(uint32_t x, uint32_t y)   /* (snd7: out of the recorded code) */
{
    uint32_t i, ncx = (cv_w + DC_CW - 1u) / DC_CW, ncy = (cv_h + DC_CH - 1u) / DC_CH, cx, cy, base, roll;
    uint16_t *hp;
    GFX_HOOK_BLIT(x, y, 0u);                            /* (the screen shows the whole strip after it) */
    for (i = 0; i < dc_n; i++)
        if (dc_st[i].x == (int16_t)x && dc_st[i].y == (int16_t)y && dc_st[i].w == (int16_t)cv_w && dc_st[i].h == (int16_t)cv_h)
            break;
    if (i == dc_n) {                                    /* a strip not seen since the last full frame: its cells, all sent */
        base = dc_n ? dc_st[dc_n - 1u].base + dc_st[dc_n - 1u].n : 0u;
        if (dc_n == DC_STRIPS || base + ncx * ncy > DC_USE) {
            GFX_HOOK_SENT(cv_w * cv_h);
            dc_stale = 1;                               /* (no room: sent whole, the next frame all) */
            lcd_blit(x, y, cv_w, cv_h, cv_px);
            return;
        }
        dc_st[i].x = (int16_t)x; dc_st[i].y = (int16_t)y; dc_st[i].w = (int16_t)cv_w; dc_st[i].h = (int16_t)cv_h;
        dc_st[i].base = (uint16_t)base;
        dc_st[i].n = (uint16_t)(ncx * ncy);
        dc_n++;
    } else if (!dc_all) {
        hp = dc_hash + dc_st[i].base;
        roll = ncx * ncy / 128u + 1u;
        base = (++dc_roll * roll) % (ncx * ncy);
        for (cy = 0; cy < ncy; cy++) {                  /* each row of cells: its runs of changed cells, a window each */
            uint32_t y0 = cy * DC_CH, h = cv_h - y0 < DC_CH ? cv_h - y0 : DC_CH, run = 0xFFFFu;
            for (cx = 0; cx <= ncx; cx++) {
                uint32_t ch = 0;
                if (cx < ncx) {
                    uint32_t hs = dc_cell(cx, cy);
                    hs = (hs ^ hs >> 16) & 0xFFFFu;
                    {
                        uint32_t idx = cy * ncx + cx, d = idx >= base ? idx - base : idx + ncx * ncy - base;
                        ch = hp[idx] != hs || d < roll;        /* (the roll cells from base: sent anyway) */
                    }
                    hp[cy * ncx + cx] = (uint16_t)hs;
                }
                if (ch && run == 0xFFFFu)
                    run = cx;
                else if (!ch && run != 0xFFFFu) {
                    uint32_t e = cx * DC_CW < cv_w ? cx * DC_CW : cv_w;
                    dc_send(x, y, run * DC_CW, y0, e - run * DC_CW, h);
                    run = 0xFFFFu;
                }
            }
        }
        return;
    }
    hp = dc_hash + dc_st[i].base;                       /* every cell: hashed, the strip sent whole */
    for (cy = 0; cy < ncy; cy++)
        for (cx = 0; cx < ncx; cx++) {
            uint32_t hs = dc_cell(cx, cy);
            hp[cy * ncx + cx] = (uint16_t)(hs ^ hs >> 16);
        }
    dc_send(x, y, 0u, 0u, cv_w, cv_h);
}

static inline void cv_pset(int32_t x, int32_t y, uint16_t c)
{
    y += cv_oy;
    if ((uint32_t)x < cv_w && (uint32_t)y < cv_h)
        cv_px[(uint32_t)y * cv_w + (uint32_t)x] = swap16(c);
}

static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w, y1 = y + h + cv_oy, i;
    uint16_t sc = swap16(c);
    y += cv_oy;                             /* clipped once, then filled row by row */
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x1 > (int32_t)cv_w)
        x1 = (int32_t)cv_w;
    if (y1 > (int32_t)cv_h)
        y1 = (int32_t)cv_h;
    for (; y < y1; y++)
        for (i = x; i < x1; i++)
            cv_px[(uint32_t)y * cv_w + (uint32_t)i] = sc;
}

/* a 1 px outline */
static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}

static void cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int32_t dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy, guard = 2000;
    if (cv_vm) {                            /* (V10.8.67) VIS: the line through the map, in pieces of ~10 px */
        void (*m)(int32_t *, uint16_t *) = cv_vm;
        int32_t p[2] = {x0 * 16, y0 * 16}, q[2], i, n = (dx - dy) / 10 + 1, sx_ = n > 1 ? (x1 - x0) * 16 / n : (x1 - x0) * 16,
                sy_ = n > 1 ? (y1 - y0) * 16 / n : (y1 - y0) * 16;   /* (one division a long line, none a point) */
        cv_vm = 0;
        m(p, &c);
        for (i = 1; i <= n; i++) {
            q[0] = i == n ? x1 * 16 : x0 * 16 + sx_ * i; q[1] = i == n ? y1 * 16 : y0 * 16 + sy_ * i;
            m(q, 0);
            cv_line(p[0] >> 4, p[1] >> 4, q[0] >> 4, q[1] >> 4, c);
            p[0] = q[0]; p[1] = q[1];
        }
        cv_vm = m;
        return;
    }
    while (guard--) {                       /* bounded: a line is never longer than 480 px */
        int32_t e2 = 2 * err;               /* both tests use the same error value */
        cv_pset(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/* a line `thick` px tall (the scope's trace: 2) */
static void cv_line_t(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c, int32_t thick)
{
    int32_t t;
    for (t = 0; t < thick; t++)
        cv_line(x0, y0 + t, x1, y1 + t, c);
}

/* coverage (0..16) of corner pixel (i, j) of a radius-r corner, (0, 0) the outermost: 4 x 4 samples */
static uint32_t rr_cov(int32_t r, int32_t i, int32_t j)
{
    int32_t sx, sy, n = 0;
    for (sy = 0; sy < 4; sy++)
        for (sx = 0; sx < 4; sx++) {
            int32_t dx = r * 8 - ((i * 4 + sx) * 2 + 1), dy = r * 8 - ((j * 4 + sy) * 2 + 1);   /* 1/8 px */
            n += dx * dx + dy * dy <= r * r * 64;
        }
    return (uint32_t)n;
}
/* a filled rectangle with rounded corners (r <= 8), the corners anti-aliased against `under` (what lies
 * behind it): the flat look's cards, panels, rows, bars and buttons */
static void cv_rrect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c, uint16_t under)
{
    int32_t i, j;
    GFX_HOOK_CELL(x, y + cv_oy, x + w, y + h + cv_oy);   /* (the lint: what is drawn on it stays inside it) */
    if (r < 0) r = -r;                           /* (-r: as r; it was "rounded in LINE too", a keycap-like cushion) */
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r < 1) {
        cv_rect(x, y, w, h, c);
        return;
    }
    /* ((JIANT 0.6.60 .. 0.8.8) JIANT's SURF was black: its boxes square; 0.8.9 the 0.6 colours, a near-black SURF:
     * rounded, as the mock-up) */
    cv_rect(x + r, y, w - 2 * r, h, c);
    cv_rect(x, y + r, r, h - 2 * r, c);
    cv_rect(x + w - r, y + r, r, h - 2 * r, c);
    for (j = 0; j < r; j++)
        for (i = 0; i < r; i++) {
            uint32_t a = rr_cov(r, i, j), q;
            uint16_t px = a >= 16u ? c : a == 0u ? under : ux_mix(under, c, (int32_t)(a * 100u / 16u));
            if (cv_halo && under == ux.bg && a < 16u) {   /* (the corners on what is there) */
                for (q = 0; q < 4u; q++) {
                    int32_t px_ = q & 1u ? x + w - 1 - i : x + i, py = (q & 2u ? y + h - 1 - j : y + j) + cv_oy;
                    if ((uint32_t)px_ < cv_w && (uint32_t)py < cv_h && a) {
                        uint16_t *d = &cv_px[(uint32_t)py * cv_w + (uint32_t)px_];
                        *d = swap16(ux_mix(swap16(*d), c, (int32_t)(a * 100u / 16u)));
                    }
                }
                continue;
            }
            cv_pset(x + i, y + j, px);
            cv_pset(x + w - 1 - i, y + j, px);
            cv_pset(x + i, y + h - 1 - j, px);
            cv_pset(x + w - 1 - i, y + h - 1 - j, px);
        }
}

/* ------------------------------------------------- 4-bit alpha blit --- */
/* the coverage curve: a little heavier than linear (light ink on dark; every palette is dark) */
static const uint8_t CURVE_DARK[16] = {0, 24, 43, 62, 80, 97, 114, 130, 147, 163, 178, 194, 210, 225, 240, 255};
#define NRAMP 6u
static struct {
    uint16_t fg[NRAMP], bg[NRAMP], v[NRAMP][16];   /* v: byte-swapped panel values */
    uint32_t gen;
    uint8_t next, n;
} rc;

static const uint16_t *ramp(uint16_t fg, uint16_t bg)
{
    static const uint8_t SH[3] = {11, 5, 0}, MK[3] = {31, 63, 31};
    const uint8_t *cv = CURVE_DARK;
    uint32_t i, a, k;
    uint16_t *v;
    GFX_HOOK_INK(fg, bg);
    if (rc.gen != ux.gen) {
        rc.gen = ux.gen;
        rc.n = rc.next = 0;
    }
    for (i = 0; i < rc.n; i++)
        if (rc.fg[i] == fg && rc.bg[i] == bg)
            return rc.v[i];
    i = rc.next;
    rc.next = (uint8_t)((i + 1u) % NRAMP);
    if (rc.n < NRAMP)
        rc.n++;
    rc.fg[i] = fg;
    rc.bg[i] = bg;
    v = rc.v[i];
    for (a = 0; a < 16u; a++) {
        uint32_t out = 0;
        int32_t w = cv[a];
        for (k = 0; k < 3u; k++) {
            int32_t x = (bg >> SH[k]) & MK[k], y = (fg >> SH[k]) & MK[k];
            out |= (uint32_t)(x + (((y - x) * w + 128) >> 8)) << SH[k];
        }
        v[a] = swap16(out);
    }
    return v;
}

/* w x h nibbles, rows back to back, at canvas (x, y) */
static void cv_alpha(int32_t x, int32_t y, uint32_t w, uint32_t h, const uint8_t *d, const uint16_t *rv)
{
    uint32_t k = 0, gx, gy;
    y += cv_oy;
    for (gy = 0; gy < h; gy++) {
        int32_t py = y + (int32_t)gy;
        uint16_t *row;
        if (py < cv_cy0 || py >= cv_cy1) {
            k += w;
            continue;
        }
        row = cv_px + (uint32_t)py * cv_w;
        for (gx = 0; gx < w; gx++, k++) {
            uint32_t v = (d[k >> 1] >> ((k & 1u) ? 0 : 4)) & 15u;
            int32_t px = x + (int32_t)gx;
            if (v && (uint32_t)px < cv_w)
                row[px] = rv[v];
        }
    }
    GFX_HOOK_PIXELS(w * h);
}

/* the same from a glyph's Huffman-coded bit stream (tools/gen_aa_font.py huff_pack): canonical codes, MSB
 * first; hc = the number of codes of each length 1..15, then the symbols in code order, each a value and
 * its repeat count ((count - 1) << 4 | value: runs of zeros and 15s; 0.9.0, the keycaps: of any value). Codes of up
 * to 8 bits come from a 256-entry table made once per font in RAM (symbol | length << 8; 0 = a longer code: bit by bit). The
 * stream is read in order, so rows outside the clip are decoded and dropped; a run spans rows */
#define HC_FONTS 4                       /* the codes: the faces M and L (gen_aa_font.py HUFF), the icons, the keycaps */
static struct { const uint8_t *hc; uint16_t lut[256]; } hc_tab[HC_FONTS]
    __attribute__((section(".lowbuf")));   /* (the drawing's, main loop only: 0.8.4 LOWBUF, was .bss; 0.8.5 the pool, LOWBUF
                                            * full; 0.9.9-beta4 LOWBUF again, 4 KiB wider: the pool's top went to the RAM code) */
static const uint16_t *hc_lut(const uint8_t *hc)
{
    uint32_t k, len, code = 0, sym = 15, i;
    for (k = 0; k < HC_FONTS - 1u && hc_tab[k].hc && hc_tab[k].hc != hc; k++)
        ;
    if (hc_tab[k].hc != hc) {                        /* (more fonts than slots: the last slot is rebuilt) */
        hc_tab[k].hc = hc;
        for (i = 0; i < 256u; i++)
            hc_tab[k].lut[i] = 0;
        for (len = 1; len <= 8u; len++, code <<= 1)
            for (i = 0; i < hc[len - 1u]; i++, code++, sym++) {
                uint32_t a = code << (8u - len), n = 1u << (8u - len);
                while (n--)
                    hc_tab[k].lut[a + n] = (uint16_t)(hc[sym] | len << 8);
            }
    }
    return hc_tab[k].lut;
}

static void cv_alpha_hc(int32_t x, int32_t y, uint32_t w, uint32_t h, const uint8_t *d, const uint8_t *hc,
                        const uint16_t *rv)
{
    const uint16_t *lut = hc_lut(hc);
    uint32_t gy, v = 0, run = 0, acc = 0, nb = 0;
    y += cv_oy;
    for (gy = 0; gy < h; gy++) {
        int32_t py = y + (int32_t)gy;
        uint16_t *row = py < cv_cy0 || py >= cv_cy1 ? 0 : cv_px + (uint32_t)py * cv_w;
        uint32_t gx = 0;
        while (gx < w) {
            uint32_t n;
            if (!run) {                              /* the next symbol */
                uint32_t e, s;
                while (nb < 16u) {                   /* (the data ends with 2 spare bytes) */
                    acc = acc << 8 | *d++;
                    nb += 8;
                }
                e = lut[(acc >> (nb - 8u)) & 255u];
                if (e) {
                    nb -= e >> 8;
                    s = e & 255u;
                } else {                             /* a code over 8 bits */
                    uint32_t code = 0, first = 0, idx = 0, len = 0;
                    for (;;) {
                        code |= (acc >> --nb) & 1u;
                        if (code - first < hc[len])
                            break;
                        idx += hc[len];
                        first = (first + hc[len]) << 1;
                        code <<= 1;
                        len++;
                    }
                    s = hc[15u + idx + code - first];
                }
                v = s & 15u;
                run = (s >> 4) + 1u;
            }
            n = run < w - gx ? run : w - gx;
            if (v && cv_turn) {                      /* (cv_text_up) turned a quarter left: column x + its row, row y - its column */
                uint32_t k;
                for (k = 0; k < n; k++) {
                    int32_t px = x + (int32_t)gy, py = y - (int32_t)(gx + k);
                    if ((uint32_t)px < cv_w && py >= cv_cy0 && py < cv_cy1)
                        cv_px[(uint32_t)py * cv_w + (uint32_t)px] = rv[v];
                }
            } else if (v && row) {
                int32_t px = cv_flip ? x + (int32_t)(w - 1u - gx) : x + (int32_t)gx, dx = cv_flip ? -1 : 1;
                uint32_t k;
                for (k = 0; k < n; k++, px += dx)
                    if ((uint32_t)px < cv_w)
                        row[px] = rv[v];
            }
            gx += n;
            run -= n;
        }
    }
    GFX_HOOK_PIXELS(w * h);
}

/* ------------------------------------------------------------- text --- */
/* the glyph number of ch in f, -1 = not in the face */
static int32_t glyph_at(const aafont_t *f, uint32_t ch)
{
    uint32_t i;
    if (ch >= f->first && ch <= f->last)
        return (int32_t)(ch - f->first);
    for (i = 0; i < f->nex; i++)
        if (f->ex[i] == ch)
            return (int32_t)(f->last - f->first + 1u + i);
    return -1;
}

/* the table entry of ch at phase 0 (its other phases follow it). Not in the face: the ellipsis as '.',
 * else '?', else the face's first glyph (L is sparse: its space) */
static uint32_t glyph(const aafont_t *f, uint32_t ch)
{
    int32_t k;
    if (ch >= 'a' && ch <= 'z' && f->last < 'a')
        ch -= 32u;                                   /* L has capitals only */
    if ((k = glyph_at(f, ch)) < 0 && (ch != (uint8_t)ELLIPSIS || (k = glyph_at(f, '.')) < 0) &&
        (k = glyph_at(f, '?')) < 0)
        k = 0;
#if FONT_PHASES
    return (uint32_t)k << f->psh;
#else
    return (uint32_t)k;
#endif
}
/* table entry i (glyph i >> psh at phase i & (phases - 1)), unpacked */
static aag_t ag(const aafont_t *f, uint32_t i)
{
    if(FONT_COMPACT || !f->gp) {
        const uint8_t *p=(const uint8_t *)f->gh+5u*i;
        aag_t g={(uint16_t)(p[0]|(p[1]&15u)<<8), (uint16_t)((p[1]>>4|p[2]<<4)&511u),
                 (int8_t)((p[2]>>5)-1),p[3]&31u,(p[3]>>5|p[4]<<3)&31u,(p[4]>>2)&31u};
        return g;
    }
#if !FONT_COMPACT
    const aagh_t *h = &((const aagh_t *)f->gh)[i >> f->psh];
    uint32_t v = f->gp[i];
    aag_t g;
    g.off = (uint16_t)(h->off + (v & 1023u));
    g.adv = h->adv;
    g.bx = (int8_t)((int32_t)((v >> 10) & 7u) - 1);
    g.by = (uint8_t)((v >> 13) & 63u);
    g.bw = (uint8_t)((v >> 19) & 127u);
    g.bh = (uint8_t)(v >> 26);
    return g;
#endif
}
static uint32_t font_advance(const aafont_t *f,uint32_t i)
{
#if !FONT_COMPACT
    if(f->gp) return ((const aagh_t *)f->gh)[i>>f->psh].adv;
#endif
    const uint8_t *p=(const uint8_t *)f->gh+5u*i;
    return (p[1]>>4|p[2]<<4)&511u;
}

static int32_t kern(const aafont_t *f, uint32_t a, uint32_t b)       /* 1/16 px */
{
    int32_t ga = glyph_at(f, a);
    uint32_t lo, hi;
    if (ga < 0 || (uint32_t)ga >= f->nk)
        return 0;
    lo = f->ki[ga];
    hi = f->ki[ga + 1];
    while (lo < hi) {                                /* (a's pairs, by b) */
        uint32_t m = (lo + hi) / 2u, c = f->kp[2u * m];
        if (c == b)
            return (int8_t)f->kp[2u * m + 1u];
        if (c < b)
            lo = m + 1u;
        else
            hi = m;
    }
    return 0;
}

static uint32_t fold(const aafont_t *f, uint32_t c) { return c >= 'a' && c <= 'z' && f->last < 'a' ? c - 32u : c; }

static const uint8_t LED_F[64][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},   /*   */
    {0x00, 0x00, 0x5F, 0x00, 0x00},   /* ! */
    {0x00, 0x03, 0x00, 0x03, 0x00},   /* " */
    {0x14, 0x7F, 0x14, 0x7F, 0x14},   /* # */
    {0x20, 0x2E, 0x6B, 0x3A, 0x02},   /* $ */
    {0x63, 0x13, 0x08, 0x64, 0x63},   /* % */
    {0x76, 0x49, 0x15, 0x62, 0x10},   /* & */
    {0x00, 0x00, 0x03, 0x00, 0x00},   /* ' */
    {0x00, 0x1C, 0x22, 0x41, 0x00},   /* ( */
    {0x00, 0x41, 0x22, 0x1C, 0x00},   /* ) */
    {0x2A, 0x1C, 0x3E, 0x1C, 0x2A},   /* * */
    {0x08, 0x08, 0x3E, 0x08, 0x08},   /* + */
    {0x00, 0x40, 0x30, 0x00, 0x00},   /* , */
    {0x00, 0x08, 0x08, 0x08, 0x00},   /* - */
    {0x00, 0x60, 0x60, 0x00, 0x00},   /* . */
    {0x60, 0x10, 0x08, 0x04, 0x03},   /* / */
    {0x3E, 0x51, 0x49, 0x45, 0x3E},   /* 0 */
    {0x00, 0x42, 0x7F, 0x40, 0x00},   /* 1 */
    {0x42, 0x61, 0x51, 0x49, 0x46},   /* 2 */
    {0x41, 0x49, 0x49, 0x49, 0x36},   /* 3 */
    {0x18, 0x14, 0x12, 0x7F, 0x10},   /* 4 */
    {0x27, 0x45, 0x45, 0x45, 0x39},   /* 5 */
    {0x3E, 0x49, 0x49, 0x49, 0x30},   /* 6 */
    {0x01, 0x71, 0x09, 0x05, 0x03},   /* 7 */
    {0x36, 0x49, 0x49, 0x49, 0x36},   /* 8 */
    {0x06, 0x49, 0x49, 0x49, 0x3E},   /* 9 */
    {0x00, 0x36, 0x36, 0x00, 0x00},   /* : */
    {0x00, 0x46, 0x36, 0x10, 0x00},   /* ; */
    {0x08, 0x14, 0x22, 0x41, 0x00},   /* < */
    {0x14, 0x14, 0x14, 0x14, 0x14},   /* = */
    {0x00, 0x41, 0x22, 0x14, 0x08},   /* > */
    {0x02, 0x01, 0x01, 0x59, 0x06},   /* ? */
    {0x56, 0x49, 0x75, 0x1D, 0x2E},   /* @ */
    {0x7E, 0x09, 0x09, 0x09, 0x7E},   /* A */
    {0x7F, 0x49, 0x49, 0x49, 0x36},   /* B */
    {0x3E, 0x41, 0x41, 0x41, 0x22},   /* C */
    {0x7F, 0x41, 0x41, 0x41, 0x3E},   /* D */
    {0x7F, 0x49, 0x49, 0x49, 0x41},   /* E */
    {0x7F, 0x09, 0x09, 0x09, 0x01},   /* F */
    {0x3E, 0x41, 0x49, 0x49, 0x7A},   /* G */
    {0x7F, 0x08, 0x08, 0x08, 0x7F},   /* H */
    {0x00, 0x41, 0x7F, 0x41, 0x00},   /* I */
    {0x30, 0x40, 0x41, 0x3F, 0x01},   /* J */
    {0x7F, 0x08, 0x14, 0x22, 0x41},   /* K */
    {0x7F, 0x40, 0x40, 0x40, 0x40},   /* L */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F},   /* M */
    {0x7F, 0x04, 0x08, 0x10, 0x7F},   /* N */
    {0x3E, 0x41, 0x41, 0x41, 0x3E},   /* O */
    {0x7F, 0x09, 0x09, 0x09, 0x06},   /* P */
    {0x3E, 0x41, 0x51, 0x21, 0x5E},   /* Q */
    {0x7F, 0x09, 0x19, 0x29, 0x46},   /* R */
    {0x46, 0x49, 0x49, 0x49, 0x31},   /* S */
    {0x01, 0x01, 0x7F, 0x01, 0x01},   /* T */
    {0x3F, 0x40, 0x40, 0x40, 0x3F},   /* U */
    {0x1F, 0x20, 0x40, 0x20, 0x1F},   /* V */
    {0x3F, 0x40, 0x38, 0x40, 0x3F},   /* W */
    {0x63, 0x14, 0x08, 0x14, 0x63},   /* X */
    {0x03, 0x04, 0x78, 0x04, 0x03},   /* Y */
    {0x61, 0x51, 0x49, 0x45, 0x43},   /* Z */
    {0x00, 0x7F, 0x41, 0x41, 0x00},   /* [ */
    {0x41, 0x02, 0x04, 0x08, 0x10},   /* bs */
    {0x00, 0x41, 0x41, 0x7F, 0x00},   /* ] */
    {0x04, 0x02, 0x01, 0x02, 0x04},   /* ^ */
    {0x40, 0x40, 0x40, 0x40, 0x40},   /* _ */
};
/* (beta126) the anti-aliased type (Inter Tight); LED: led_aa set, the knobs' cards and the pads in it */
static int32_t aa_text_w(const aafont_t *f, const char *s)
{
    int32_t pen = 0;
    uint32_t prev = 0;
    for (; *s; s++) {
        uint32_t c = fold(f, (uint8_t)*s);
        if (prev)
            pen += kern(f, prev, c);
        pen += font_advance(f,glyph(f,c));
        prev = c;
    }
    return (pen + 8) >> 4;
}

static int32_t aa_text_run(int32_t x, int32_t y, const aafont_t *f, const char *s, const uint16_t *rv, int32_t *bb)
{
    int32_t pen = 0, err = 0, x0 = 0x7FFF, y0 = 0x7FFF, x1 = -0x7FFF, y1 = -0x7FFF;
    const int32_t step = 16 >> f->psh;
    uint32_t prev = 0;
    for (; *s; s++) {
        uint32_t c = fold(f, (uint8_t)*s), gi;
        aag_t gv;
        const aag_t *g = &gv;
        int32_t pos, d0, d1;
        if (prev)
            pen += kern(f, prev, c);
        gi = glyph(f, c);
#if FONT_PHASES
        if (f->psh && (f->gp[gi + 1u] & 1023u) != (f->gp[gi] & 1023u)) {   /* (phase 1's bitmap is not phase 0's) */
            pos = pen - (pen & (step - 1));          /* the phase position at or left of the pen */
            d0 = pos - pen - err;                    /* .. and the one right of it: which keeps the gap truer */
            d1 = d0 + step;
            if ((d0 < 0 ? -d0 : d0) > (d1 < 0 ? -d1 : d1))
                pos += step;
            gi += ((uint32_t)pos >> (4u - f->psh)) & ((1u << f->psh) - 1u);
        } else {
#endif
            pos = (pen + 8) & ~15;                   /* one phase (figures, ., blanks): the rounded pen */
#if FONT_PHASES
        }
#endif
        gv = ag(f, gi);
        err = pos - pen;
        if (g->bw) {
            int32_t gx = x + (pos >> 4) + g->bx, gy = y + g->by - f->rise;
            if (!rv)
                ;                                    /* (text_ink: measured only) */
            else if (f->hc)
                cv_alpha_hc(gx, gy, g->bw, g->bh, f->data + g->off, f->hc, rv);
            else
                cv_alpha(gx, gy, g->bw, g->bh, f->data + g->off, rv);
            if (gx < x0) x0 = gx;
            if (gx + g->bw > x1) x1 = gx + g->bw;
            if (gy < y0) y0 = gy;                    /* (the rows: the host's lint, cv_txt_note) */
            if (gy + g->bh > y1) y1 = gy + g->bh;
        }
        pen += g->adv;
        prev = c;
    }
    bb[0] = x0;
    bb[1] = y0;
    bb[2] = x1;
    bb[3] = y1;
    return pen;
}
#ifdef EAR_LED
static uint8_t led_aa;
#endif
#ifdef EAR_LED
/* (LED) the type: a 5 x 7 face, each of its dots a 3 x 3 block on the panel's grid (the output makes it one LED); a
 * letter 6 dots on. The capitals' middle where f's were; the line's top and left snapped to the grid */
#define LED_ADV 18
static int32_t led_scale = 1;                           /* (2: the big figures, ui_play.c) */
static int32_t text_w(const aafont_t *f, const char *s)
{
    if (led_aa) return aa_text_w(f, s);
    int32_t n = (int32_t)str_len(s);
    (void)f;
    return n ? n * LED_ADV * led_scale - 3 * led_scale : 0;
}
static void led_blk(int32_t x, int32_t y, int32_t n, uint16_t v)   /* an n x n block at canvas x, y (with cv_oy) */
{
    int32_t i, j;
    for (j = 0; j < n; j++) {
        int32_t py = y + j;
        if (py < cv_cy0 || py >= cv_cy1) continue;
        for (i = 0; i < n; i++)
            if ((uint32_t)(x + i) < cv_w) cv_px[(uint32_t)py * cv_w + (uint32_t)(x + i)] = v;
    }
}
static uint16_t led_pf(uint16_t v)                      /* (beta116) words on a picture: plain, never thinned at its edges */
{
    uint32_t l;
    if (!led_pic || !v || v == 0xDFFFu || v == 0x694Au) return v;
    l = led_lv(led_lum(v));
    return l >= 3u ? 0xFEFFu : l == 2u ? 0x4A4Au : v;
}
static void led_draw(int32_t gx, int32_t gy, const char *s, uint16_t fg, uint16_t bg, int32_t S)   /* swapped inks; gy with cv_oy */
{
    int32_t n, pass, k;
    for (pass = 0; pass < 2; pass++)                     /* a ring of dark round the letters, then the letters */
        for (n = 0; s[n]; n++) {
            uint32_t c = (uint8_t)s[n], col, row;
            const uint8_t *g;
            if (c >= 'a' && c <= 'z') c -= 32u;
            g = LED_F[c >= 32u && c < 96u ? c - 32u : (c == (uint8_t)ELLIPSIS ? '.' - 32u : 0u)];
            for (col = 0; col < 5u; col++)
                for (row = 0; row < 7u; row++)
                    if (g[col] >> row & 1u) {
                        int32_t px = gx + (n * 6 + (int32_t)col) * S, py = gy + (int32_t)row * S;
                        if (pass) led_blk(px, py, S, led_pf(fg));
                        else if (bg != fg) for (k = 0; k < 9; k++) if (k != 4) led_blk(px + (k % 3 - 1) * 3, py + (k / 3 - 1) * 3, 3, bg);
                    }
        }
}
/* (LED) s with its top left at canvas x, y (snapped to the grid), each of the face's dots sc LEDs; fg, bg as drawn
 * (not swapped); returns the x after its last letter */
static int32_t led_text(int32_t x, int32_t y, const char *s, uint16_t fg, uint16_t bg, int32_t sc)
{
    int32_t gx = x - ((x % 3) + 3) % 3, gy = y + cv_oy, n = (int32_t)str_len(s);
    gy -= ((gy % 3) + 3) % 3;
    led_draw(gx, gy, s, swap16(fg), swap16(bg), 3 * sc);
    return gx + n * 18 * sc - 3 * sc;
}
static int32_t led_w(const char *s, int32_t sc) { int32_t n = (int32_t)str_len(s); return n ? (n * 18 - 3) * sc : 0; }
static const uint16_t LED_S[64] = {   /* (beta104) a 3x5 face for the knob columns: bit col*5+row */
    0x0000, 0x02E0, 0x0C03, 0x7D5F, 0x27F2, 0x4C99, 0x6AAA, 0x0060,
    0x45C0, 0x01D1, 0x288A, 0x11C4, 0x0110, 0x1084, 0x0200, 0x0C98,
    0x7E3F, 0x43F2, 0x4AB9, 0x2AB1, 0x7C87, 0x26B7, 0x76BE, 0x0FA1,
    0x7EBF, 0x3EB7, 0x0140, 0x0150, 0x4544, 0x294A, 0x1151, 0x0AA1,
    0x5AAE, 0x78BE, 0x2ABF, 0x462E, 0x3A3F, 0x46BF, 0x04BF, 0x762E,
    0x7C9F, 0x47F1, 0x3E08, 0x6C9F, 0x421F, 0x7CDF, 0x783F, 0x3A2E,
    0x08BF, 0x5B2E, 0x68BF, 0x26B2, 0x07E1, 0x7E1F, 0x3E0F, 0x7D9F,
    0x6C9B, 0x0F83, 0x4EB9, 0x023F, 0x6083, 0x7E20, 0x0822, 0x4210,
};
static uint32_t led_span(uint32_t c, uint32_t *f0)    /* (beta104) a 5x7 letter's lit columns: its first, how many */
{
    const uint8_t *g = LED_F[c >= 'a' && c <= 'z' ? c - 64u : c >= 32u && c < 96u ? c - 32u : 0u];
    uint32_t a = 5u, b = 0u, k;
    for (k = 0; k < 5u; k++) if (g[k]) { if (a > k) a = k; b = k + 1u; }
    *f0 = a < 5u ? a : 0u;
    return a < 5u ? b - a : 2u;
}
static int32_t led_pw(const char *s)                    /* the dots s takes, letters packed one dot apart */
{
    int32_t w = 0; uint32_t f;
    for (; *s; s++) w += (int32_t)led_span((uint8_t)*s, &f) + (s[1] ? 1 : 0);
    return w;
}
static void led_ptext(int32_t x, int32_t y, const char *s, uint16_t fg)   /* s packed, top left at canvas x, y */
{
    char one[2] = {0, 0};
    uint32_t f, w;
    for (; *s; s++) {
        w = led_span((uint8_t)*s, &f);
        one[0] = *s;
        led_text(x - (int32_t)f * 3, y, one, fg, fg, 1);
        x += ((int32_t)w + 1) * 3;
    }
}
static void led_stext(int32_t x, int32_t y, const char *s, uint16_t fg)   /* s in the 3x5 face, top left at canvas x, y */
{
    int32_t gx = x - ((x % 3) + 3) % 3, gy = y + cv_oy, k;
    uint16_t v = swap16(fg);
    gy -= ((gy % 3) + 3) % 3;
    for (; *s; s++, gx += 12) {
        uint32_t c = (uint8_t)*s, g;
        if (c >= 'a' && c <= 'z') c -= 32u;
        g = LED_S[c >= 32u && c < 96u ? c - 32u : 0u];
        for (k = 0; k < 15; k++) if (g >> k & 1u) led_blk(gx + k / 5 * 3, gy + k % 5 * 3, 3, led_pf(v));
    }
}
static int32_t text_run(int32_t x, int32_t y, const aafont_t *f, const char *s, const uint16_t *rv, int32_t *bb)
{
    if (led_aa) return aa_text_run(x, y, f, s, rv, bb);
    int32_t S = 3 * led_scale, cy = y - f->rise + (f == &AF_L ? AF_L_CAP_Y + AF_L_CAP_H / 2 :   /* (beta128: no V on LED: its glyphs not in Noir) */
            f == &AF_M ? AF_M_CAP_Y + AF_M_CAP_H / 2 : f == &AF_X ? AF_X_CAP_Y + AF_X_CAP_H / 2 + 2 : AF_S_CAP_Y + AF_S_CAP_H / 2);
    int32_t gy = cy + cv_oy - 7 * S / 2, gx = x, n;
    gy -= ((gy % 3) + 3) % 3;                            /* (on the grid) */
    gx -= ((gx % 3) + 3) % 3;
    if (rv) led_draw(gx, gy, s, rv[15], rv[0], S);
    n = (int32_t)str_len(s);
    bb[0] = gx; bb[1] = gy - cv_oy; bb[2] = gx + (n ? n * 6 * S - S : 0); bb[3] = gy - cv_oy + 7 * S;
    return (n * 6 * S + (x - gx)) * 16;
}
#else
static int32_t text_w(const aafont_t *f, const char *s) { return aa_text_w(f, s); }
static int32_t text_run(int32_t x, int32_t y, const aafont_t *f, const char *s, const uint16_t *rv, int32_t *bb) { return aa_text_run(x, y, f, s, rv, bb); }
#endif /* EAR_LED */
/* (0.9.5) a text's ink box on the canvas (its rows with cv_oy), kept for an overlay to keep clear of (cv_txt) */
static void cv_txt_note(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int16_t *t;
    if (x1 <= x0 || y1 <= y0)
        return;
    if (cv_ntxt < CV_NTXT) {
        t = cv_txt[cv_ntxt++];
        t[0] = (int16_t)x0; t[1] = (int16_t)y0; t[2] = (int16_t)x1; t[3] = (int16_t)y1;
        return;
    }
    t = cv_txt[CV_NTXT - 1u];                       /* (full: the last box takes this one in) */
    if (x0 < t[0]) t[0] = (int16_t)x0;
    if (y0 < t[1]) t[1] = (int16_t)y0;
    if (x1 > t[2]) t[2] = (int16_t)x1;
    if (y1 > t[3]) t[3] = (int16_t)y1;
}
/* any text noted on the canvas touching x0 .. x1 - 1, y0 .. y1 - 1 */
static int cv_txt_in(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    uint32_t i;
    for (i = 0; i < cv_ntxt; i++)
        if (cv_txt[i][0] < x1 && x0 < cv_txt[i][2] && cv_txt[i][1] < y1 && y0 < cv_txt[i][3])
            return 1;
    return 0;
}
/* y = top of the line box (the baseline is y + f->asc); returns the pen x at the end.
 * fg on bg: bg is what lies under the text (the canvas, a card, a selection).
 * Placement (text_run): the pen (1/16 px) lies between two phase positions a step (16 >> psh) apart; the glyph takes
 * the one whose offset from the pen is nearer the previous glyph's offset, so the space between neighbours stays
 * truest and no glyph is a whole step from its true place (tools/aa_raster.py, text_spacing_test.py).
 * A glyph with one phase (its phases share one bitmap: figures and .) sits at the rounded pen, as when it
 * is drawn alone at text_w of what precedes it (ui_draw.c roll_text). */
static int32_t cv_text_flags(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg,
                             uint32_t flags)
{
    int32_t b[4], pen;
    pen = text_run(x, y, f, s, ramp(fg, bg), b);
    cv_txt_note(b[0], b[1] + cv_oy, b[2], b[3] + cv_oy);
    if (GFX_HOOKS && b[2] > b[0]) {
        int32_t y0 = b[1], y1 = b[3];
        if (b[0] < 0 || b[2] > (int32_t)cv_w || y0 + cv_oy < cv_cy0 || y1 + cv_oy > cv_cy1)
            flags |= 2u;                             /* cut by the canvas */
        if (cv_scroll) {                             /* a scrolled view: what lands on the screen is its visible part */
            flags |= 32u;
            if (y0 + cv_oy < cv_cy0) y0 = cv_cy0 - cv_oy;
            if (y1 + cv_oy > cv_cy1) y1 = cv_cy1 - cv_oy;
        }
        GFX_HOOK_PEN(y, f);
        GFX_HOOK_TEXT(b[0], y0 + cv_oy, b[2], y1 + cv_oy, s, flags);
    }
    (void)flags;
    return x + ((pen + 8) >> 4);
}
static int32_t cv_text_on(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    return cv_text_flags(x, y, f, s, fg, bg, 0);
}
/* .. on the canvas background */
static int32_t cv_text(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t fg)
{
    return cv_text_flags(x, y, f, s, fg, cv_bg, 0);
}
/* right-aligned: the advance ends at xr */
static int32_t cv_text_r(int32_t xr, int32_t y, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    int32_t w = text_w(f, s);
    cv_text_on(xr - w, y, f, s, fg, bg);
    return xr - w;
}
/* (centred: cv_text_in, by the ink; by the advance a text sat up to 1.5 px off) */

/* centring by ink: the ink of s in f drawn at (0, 0) across (b[0] .. b[2], past it; b[2] <= b[0]: none); up and down
 * a text is centred by its face's capitals' band (AF_S_CAP_Y ..: the ink of H; figures and round letters reach at most
 * a faint row past it), so the words of a row keep one baseline */
static void text_ink(const aafont_t *f, const char *s, int32_t *b) { text_run(0, 0, f, s, 0, b); }
#define HALF_UP(v) ((v) >> 1)                       /* half, a pixel left over going left / up (also below 0) */
/* the line top that centres face F's (S M) capitals' band in h rows (a row, a cell, a button): constant */
#define CAP_IN(F, h) (HALF_UP((h) - AF_##F##_CAP_H) - AF_##F##_CAP_Y)
/* the pen x that centres s's ink in w px */
static int32_t ink_in(const aafont_t *f, const char *s, int32_t w)
{
    int32_t b[4];
    text_ink(f, s, b);
    return HALF_UP(w - (b[2] - b[0])) - b[0];
}
/* s with its ink centred across x0 .. x0 + w (y: its line top, CAP_IN to centre it up and down too); a pixel left
 * over goes left / up, as everywhere (the cushions too) */
static int32_t cv_text_in(int32_t x0, int32_t y, int32_t w, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    return cv_text_on(x0 + ink_in(f, s, w), y, f, s, fg, bg);
}

/* s into d (n bytes), at most maxw px wide: never a smaller font, the end ellipsised. 1 = cut */
static int text_fit(char *d, uint32_t n, const char *s, const aafont_t *f, int32_t maxw)
{
    uint32_t k = 0;
    while (s[k] && k + 1u < n) {
        d[k] = s[k];
        k++;
    }
    d[k] = 0;
    if (!s[k] && text_w(f, d) <= maxw)
        return 0;
    if (k + 2u > n)
        k = n - 2u;
    for (;;) {                                       /* drop characters until "text..." fits */
        while (k && d[k - 1u] == ' ')
            k--;
        d[k] = ELLIPSIS;
        d[k + 1u] = 0;
        if (!k || text_w(f, d) <= maxw)
            return 1;
        k--;
    }
}
/* text in maxw px, ellipsised when it is longer: a label or a value should always fit (the host
 * layout lint reports a cut one), free text (cv_free_text: a preset name, a message) may be cut */
static int32_t cv_text_fit(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg,
                           int32_t maxw)
{
    char b[48];
    int cut = text_fit(b, sizeof b, s, f, maxw);
    return cv_text_flags(x, y, f, b, fg, bg, cut ? 1u : 0u);
}
#if GFX_HOOKS
static int32_t cv_free_text(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg,
                            int32_t maxw)
{
    char b[48];
    int cut = text_fit(b, sizeof b, s, f, maxw);
    return cv_text_flags(x, y, f, b, fg, bg, cut ? 9u : 8u);
}
#else
#define cv_free_text cv_text_fit                /* (the firmware: the flags only the hooks read, the same code) */
#endif
/* (0.8.5) free text cut to maxw without an ellipsis, as the mock-up's chips cut a name ("WOBBL"): its first characters */
static int32_t cv_clip_text(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg, int32_t maxw)
{
    char b[48];
    uint32_t k = 0;
    while (s[k] && k + 1u < sizeof b) {
        b[k] = s[k];
        b[k + 1u] = 0;
        if (text_w(f, b) > maxw)
            break;
        k++;
    }
    while (k && b[k - 1u] == ' ')
        k--;
    b[k] = 0;
    return cv_text_flags(x, y, f, b, fg, bg, 8u);
}

/* (0.8.9) s turned a quarter left (reading upwards, as the mock-up's keys name themselves): its line's top at column x,
 * its first character's foot at row y; maxh: at most this many rows (the rest dropped). Returns the rows used. (A
 * Huffman-coded face's: cv_alpha_hc with cv_turn) */
static int32_t cv_text_up(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg, int32_t maxh)
{
    int32_t pen = 0, x0 = 0x7FFF, y0 = 0x7FFF, x1 = -0x7FFF, y1 = -0x7FFF;
    const uint16_t *rv = ramp(fg, bg);
    const char *s0 = s;
    for (; *s; s++) {
        const aag_t gv = ag(f, glyph(f, fold(f, (uint8_t)*s))), *g = &gv;
        int32_t adv = (g->adv + 8) >> 4;
        if (pen + adv - 1 > maxh)
            break;
        if (g->bw && f->hc) {
            int32_t px = x + g->by - f->rise, py = y - (pen + g->bx);
            cv_turn = 1;
            cv_alpha_hc(px, py, g->bw, g->bh, f->data + g->off, f->hc, rv);
            cv_turn = 0;
            py += cv_oy;
            if (px < x0) x0 = px;
            if (px + g->bh > x1) x1 = px + g->bh;
            if (py - g->bw + 1 < y0) y0 = py - g->bw + 1;
            if (py + 1 > y1) y1 = py + 1;
        }
        pen += adv;
    }
    cv_txt_note(x0, y0, x1, y1);
    if (GFX_HOOKS && x1 > x0)
        GFX_HOOK_TEXT(x0, y0, x1, y1, s0, 0u);
    (void)x0; (void)y0; (void)x1; (void)y1; (void)s0;
    return pen;
}

/* ---------------------------------------------------------- keycaps --- */
/* a pre-rendered pill (tools/gen_aa_keycaps.py): nibble 0 outside, 1..4 the edge over `under`, 5 the fill,
 * 6..15 the label over the fill; the 16 colours per (under, fill, ink) are cached like the text ramps */
#define NKRAMP 4u
static struct {
    uint16_t key[NKRAMP][3], v[NKRAMP][16];
    uint32_t gen;
    uint8_t next, n;
} kr __attribute__((section(".pool")));      /* (zero-initialised; outside .bss) */
static const uint16_t *kc_ramp(uint16_t under, uint16_t fill, uint16_t ink)
{
    uint32_t i, a;
    uint16_t *v;
    if (ink == fill)                             /* (as ramp) */
        ink = ux.bg;
    GFX_HOOK_INK(ink, fill);
    if (kr.gen != ux.gen) {
        kr.gen = ux.gen;
        kr.n = kr.next = 0;
    }
    for (i = 0; i < kr.n; i++)
        if (kr.key[i][0] == under && kr.key[i][1] == fill && kr.key[i][2] == ink)
            return kr.v[i];
    i = kr.next;
    kr.next = (uint8_t)((i + 1u) % NKRAMP);
    if (kr.n < NKRAMP)
        kr.n++;
    kr.key[i][0] = under;
    kr.key[i][1] = fill;
    kr.key[i][2] = ink;
    v = kr.v[i];
    v[0] = swap16(under);
    for (a = 1; a < 16u; a++) {
        int32_t p = a < 5u ? (int32_t)a * 20 : (int32_t)(a - 5u) * 10;
        v[a] = swap16(a < 5u ? ux_mix(under, fill, p) : ux_mix(fill, ink, p));
    }
    return v;
}
static int32_t kc_w(uint32_t id) { return id < KC_COUNT ? KC[id].w : 0; }
/* keycap / badge `id` with its top-left at (x, y), KC_H tall: fill and label tinted with tokens, `under` what lies
 * behind its corners; returns its right edge */
static int32_t cv_keycap(int32_t x, int32_t y, uint32_t id, uint16_t fill, uint16_t ink, uint16_t under)
{
    const kc_t *k = &KC[id < KC_COUNT ? id : 0u];
    const uint16_t *rv = kc_ramp(under, fill, ink);
    cv_alpha_hc(x, y, k->w, KC_H, KC_DATA + k->off, KC_HC, rv);   /* (0.9.0: Huffman-coded, 2.4 KB less) */
    if (x < 0 || x + k->w > (int32_t)cv_w || y + cv_oy < 0 || y + KC_H + cv_oy > (int32_t)cv_h)
        GFX_HOOK_TEXT(x, y + cv_oy, x + k->w, y + KC_H + cv_oy, k->label, 6u);      /* cut by the canvas */
    else
        GFX_HOOK_TEXT(x, y + cv_oy, x + k->w, y + KC_H + cv_oy, k->label, 4u);
    return x + k->w;
}

/* a key hint: the keycap, then what it does (S, TEXT); unavailable: a DIM keycap and a DIM word. The word sits on
 * the keycap's centre line (S caps 9 rows, the keycap's 7). act may be 0 (the keycap alone); returns the end x */
#define KH_GAP 4                                  /* keycap -> its word */
static int32_t kh_w(uint32_t id, const char *act) { return kc_w(id) + (act && act[0] ? KH_GAP + text_w(&AF_S, act) : 0); }
/* .. its ink: the keycap to the word's last inked column (centring a hint by what is seen) */
static int32_t kh_ink(uint32_t id, const char *act)
{
    int32_t b[4];
    if (!act || !act[0])
        return kc_w(id);
    text_ink(&AF_S, act, b);
    return kc_w(id) + KH_GAP + b[2];
}
static int32_t cv_key_hint(int32_t x, int32_t y, uint32_t id, const char *act, int on, uint16_t under)
{
    x = cv_keycap(x, y, id, on ? T_KEY : T_DIM, T_INK, under);
    if (act && act[0]) {
        GFX_HOOK_ALIGN(0, y, 0, y + KC_H, AL_V | AL_PASS, "key hint word on its keycap's line");
        x = cv_text_on(x + KH_GAP, y - 1, &AF_S, act, on ? T_TEXT : T_DIM, under);
    }
    return x;
}
/* a row of key hints from x0 to x1: the first at x0, the last ending at x1, the space shared between them. When
 * the row is too wide the action words go first, from the last hint back (the keycaps never shrink).
 * on: a bit per hint (1 = available) */
typedef struct { uint8_t key; const char *act; } khint_t;
static void cv_key_row(int32_t x0, int32_t x1, int32_t y, const khint_t *h, uint32_t n, uint32_t on, uint16_t under)
{
    uint32_t i, words = n;                         /* hints 0 .. words-1 keep their word */
    int32_t w, gap, x = x0;
    for (;;) {
        w = 0;
        for (i = 0; i < n; i++)
            w += kh_w(h[i].key, i < words ? h[i].act : 0);
        if (w + 6 * (int32_t)(n - 1u) <= x1 - x0 || !words)
            break;
        words--;
    }
    gap = n > 1u ? (x1 - x0 - w) / (int32_t)(n - 1u) : 0;
    for (i = 0; i < n; i++) {
        if (n > 1u && i + 1u == n)
            x = x1 - kh_w(h[i].key, i < words ? h[i].act : 0);   /* the last one flush right */
        x = cv_key_hint(x, y, h[i].key, i < words ? h[i].act : 0, (on >> i) & 1u, under) + gap;
    }
}

/* "[OCT+]..." -> the keycap's id and the length of the bracket, else -1 (a bracketed word that is no keycap is text) */
static int32_t kc_tag(const char *s, uint32_t *len)
{
    uint32_t i, n;
    if (s[0] != '[')
        return -1;
    for (n = 1; s[n] && s[n] != ']'; n++)
        if (n > 8u)
            return -1;
    if (s[n] != ']')
        return -1;
    for (i = 0; i < KC_COUNT; i++) {
        const char *l = KC[i].label;
        uint32_t k = 0;
        while (k + 1u < n && l[k] == s[k + 1u])
            k++;
        if (k + 1u == n && !l[k]) {
            *len = n + 1u;
            return (int32_t)i;
        }
    }
    return -1;
}

/* one-shot: a line of text in a box of colour bg, blitted (align: 0 left, 1 centre, 2 right) */
static void draw_text_line(uint32_t x, uint32_t y, uint32_t w, const aafont_t *f, const char *s,
                           uint16_t c, uint16_t bg, int align)
{
    int32_t tw = text_w(f, s), tx = 0;
    cv_begin(w, f->h, bg);
    if (align == 1) {
        tx = ink_in(f, s, (int32_t)w);
        GFX_HOOK_ALIGN(0, 0, (int32_t)w, 0, AL_H, "one-shot line centred");
    }
    else if (align == 2)
        tx = (int32_t)w - tw;
    cv_text(tx, 0, f, s, c);
    cv_blit(x, y);
    lcd_sync();                     /* one-shots (boot, crash, UBOOT, update) finish here */
}
static void draw_text_box(uint32_t x, uint32_t y, uint32_t w, const aafont_t *f, const char *s,
                          uint16_t c, int align)
{
    draw_text_line(x, y, w, f, s, c, T_BG, align);
}

