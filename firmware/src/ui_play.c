/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The playful UI engine (docs/JIANT-EAR.es.md 0.11): every page drawn as the approved mock-up
 * (build/ui_mock2): three bands, each a canvas of its own, drawn again only when what it shows changed.
 *
 *   0..48    the header (the track's dot and number, the room in heavy letters, its sound, the tempo) and the pill tabs
 *   48..176  the room's object: the sample as ovals, the grain as a halftone, the envelope as a hill, the LFO as a pipe
 *            with a ball, the sends as shapes, the steps as dots, the mix as pills with balls, the tracks as balls; a
 *            room without one keeps its page's graph (ui_graph.c draw_graph) in the same place
 *   176..240 the four knobs: balls over the physical knobs, the value inside, a satellite round them, the name under
 *
 * The cards' values come from the pages as ever (draw_columns): draw_column records them here (pl_rec) instead of
 * drawing. Shapes: antialiased discs, rings, ellipses and round pens (Q4: 1/16 px). */

#define GM_CALM 25                                      /* (beta80, the owner: "bajar bastante el ruido visual, se puede
                                                         * tornar muy molesto"): the glitch, the slips, the blocks: this %
                                                         * of what they were, the blocks the big ones alone */
#ifdef EAR_LED                                          /* (the owner's "LED v2": the header a line of 9 LEDs, the picture
                                                         * 40, the four knobs a row of 8 LEDs each: all on the grid of 3) */
#define PL_TOP_H 27u
#define PL_MID_Y 27u
#define PL_MID_H 120u
#define PL_MID_PAD 0u
#define PL_HOME_Y 27u
#else
#define PL_TOP_H 22u                                    /* (beta49, B4: one row of blocks; was 48) */
#define PL_MID_Y 22u
#ifdef EAR_NOIR                                         /* (the owner: "los casilleros de parametros y numeros ... bastante
                                                         * mas grandes": NOIR's cards 58 px, the picture 160) */
#define PL_MID_H 160u
#else
#define PL_MID_H 174u
#endif
#define PL_MID_PAD 27u                                  /* (the pictures drawn for 120 rows: centred in the 174, their
                                                         * ground to the edges: pl_ground) */
#define PL_HOME_Y 22u                                   /* HOME's balls: from here */
#endif /* EAR_LED */
#define PL_BOT_Y (PL_MID_Y + PL_MID_H)
#define PL_BOT_H (240u - PL_BOT_Y)
#ifdef EAR_LED
#define LED_W 0xFFFFu                                   /* the four lights as drawn: white, mid, dim, off */
#define LED_M 0x8C71u
#define LED_D 0x4A49u
#define LED_0 0x0000u
#endif

/* ---------------------------------------------------------------- shapes --- */
static uint32_t pl_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return r;
}
static uint16_t pl_px(int32_t x, int32_t y)                /* the canvas's pixel (its colour) */
{
    y += cv_oy;
    if ((uint32_t)x >= cv_w || (uint32_t)y >= cv_h) return 0;
    return swap16(cv_px[(uint32_t)y * cv_w + (uint32_t)x]);
}
static uint16_t pl_mul(uint16_t a, uint16_t b)            /* multiply, as the mock-up's overlapping balls */
{
    uint32_t r = ((a >> 11) * (b >> 11)) / 31u, g = (((a >> 5) & 63u) * ((b >> 5) & 63u)) / 63u, l = ((a & 31u) * (b & 31u)) / 31u;
    return (uint16_t)(r << 11 | g << 5 | l);
}
/* (the posters' overprint) c laid at (x, y): on the room's ground (or on itself) as it is; on another shape the two mix,
 * as inks on a light room (multiplied: yellow on sky, green) and as lights on a dark one (screened: they brighten);
 * and the grain, fixed as paper's: a pixel in eight a little darker or lighter */
static __attribute__((noinline)) uint16_t pl_op(int32_t x, int32_t y, uint16_t c)
{
    uint16_t u = pl_px(x, y);
    uint32_t g;
    u = u == T_BG || !((u ^ c) & 0xC618u) ? c : room_light() ? pl_mul(u, c) : (uint16_t)~pl_mul((uint16_t)~u, (uint16_t)~c);
    g = ((uint32_t)x * 73856093u ^ (uint32_t)(y + cv_oy) * 19349663u) * 2654435761u >> 27;
    if (g < 2u) u = ux_mix(u, RM_BLACK, 7 + (int32_t)g * 4);
    else if (g > 29u) u = ux_mix(u, RM_CREAM, 12);
    return u;
}
/* a disc (Q4 centre and radius), a = 0..256 its opacity; mul 1: multiplied with what lies under it, 2: screened,
 * 3: overprinted (pl_op) */
#ifndef EAR_NOIR
/* (beta114, the owner: "aplicalo a todas las animaciones": cartoon, exaggerated, chaotic) every ball the pictures draw
 * is jelly: the last hit of any track squashes it wide then springs it tall, less each time, with a shake on impact;
 * while playing it keeps wobbling a little, each ball out of step with the next (its phase from where it is) */
static uint32_t pl_th[NTRK];
static uint8_t pl_jon;                                  /* (play_mid: on while a picture is drawn) */
static uint32_t pl_jt, pl_jag;
static int32_t pl_ja;
static void pl_jel(void)
{
    uint32_t k;
    if (pl_jt == anim_at) return;
    pl_jt = anim_at;
    pl_jag = 9999u;
    for (k = 0; k < NTRK; k++)
        if (pl_th[k] && !trk[k].p[P_MUTE] && anim_at - pl_th[k] < pl_jag) pl_jag = anim_at - pl_th[k];
    pl_ja = pl_jag < 650u ? 82 * (650 - (int32_t)pl_jag) / 650 : 0;
}
#endif /* ! EAR_NOIR */
static __attribute__((noinline)) void pl_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c, int32_t a, int mul)
{
    int32_t x0, x1, y0, y1, x, y, ix = 256, iy = 256;
#ifndef EAR_NOIR
    if (pl_jon && r >= 48) {
        uint32_t ph = (uint32_t)(cx + cy) * 9u;
        int32_t j, rx, ry;
        pl_jel();
        j = pl_ja * og_cos((pl_jag * 290u + ph) & 0xFFFFu) / 32768 + (song.playing ? 12 * og_sin((anim_at * 70u + ph * 2u) & 0xFFFFu) / 32768 : 0);
        if (pl_jag < 240u) {                            /* (the shake: a few px, gone in a quarter second) */
            int32_t sh = (240 - (int32_t)pl_jag) * r / 1400;
            cx += sh * og_sin((anim_at * 900u + ph * 3u) & 0xFFFFu) / 32768;
            cy += sh * og_cos((anim_at * 1100u + ph) & 0xFFFFu) / 32768;
        }
        ix = 65536 / (256 + j);
        iy = 65536 / (256 - j);
        rx = r * (256 + j) >> 8;
        ry = r * (256 - j) >> 8;
        x0 = (cx - rx) >> 4; x1 = (cx + rx) >> 4; y0 = (cy - ry) >> 4; y1 = (cy + ry) >> 4;
    } else
#endif /* ! EAR_NOIR */
    { x0 = (cx - r) >> 4; x1 = (cx + r) >> 4; y0 = (cy - r) >> 4; y1 = (cy + r) >> 4; }
    if (r <= 0) return;
    if (y0 + cv_oy < 0) y0 = -cv_oy;
    if (y1 + cv_oy >= (int32_t)cv_h) y1 = (int32_t)cv_h - 1 - cv_oy;
    if (x0 < 0) x0 = 0;
    if (x1 >= (int32_t)cv_w) x1 = (int32_t)cv_w - 1;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = (x * 16 + 8 - cx) * ix >> 8, dy = (y * 16 + 8 - cy) * iy >> 8, d2 = dx * dx + dy * dy, k;
            if (d2 >= (r + 8) * (r + 8)) continue;
            k = d2 <= (r - 8) * (r - 8) ? 256 : (r + 8 - (int32_t)pl_isqrt((uint32_t)d2)) * 16;
            if (k > 256) k = 256;
            og_plot(x, y, mul == 3 ? pl_op(x, y, c) : mul == 2 ? (uint16_t)~pl_mul((uint16_t)~pl_px(x, y), (uint16_t)~c) : mul ? pl_mul(pl_px(x, y), c) : c, k * a >> 8);
        }
}
/* a ring: radius r, w wide (Q4) */
static __attribute__((noinline)) void pl_ring(int32_t cx, int32_t cy, int32_t r, int32_t w, uint16_t c, int32_t a)
{
    int32_t ro = r + w / 2 + 8, x0 = (cx - ro) >> 4, x1 = (cx + ro) >> 4, y0 = (cy - ro) >> 4, y1 = (cy + ro) >> 4, x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, d = (int32_t)pl_isqrt((uint32_t)(dx * dx + dy * dy)) - r, k;
            if (d < 0) d = -d;
            k = (w / 2 + 8 - d) * 16;
            if (k <= 0) continue;
            og_plot(x, y, c, (k > 256 ? 256 : k) * a >> 8);
        }
}
/* an ellipse, its half axes rx, ry (Q4) */
static __attribute__((noinline)) void pl_oval(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c, int32_t a)
{
    int32_t x0 = (cx - rx) >> 4, x1 = (cx + rx) >> 4, y0 = (cy - ry) >> 4, y1 = (cy + ry) >> 4, x, y, rm = rx < ry ? rx : ry;
    if (rx <= 0 || ry <= 0) return;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, k;
            int32_t u = dx * 4096 / rx, v = dy * 4096 / ry, q = (u * u >> 12) + (v * v >> 12);   /* (d^2, Q12) */
            /* (1 - d) * the smaller half axis: the edge's distance, near enough at the edge (d^2 ~ 1 - 2 (1 - d)) */
            k = (4096 - q) * rm / 8192 * 16 + 128;
            if (k <= 0) continue;
            og_plot(x, y, c, (k > 256 ? 256 : k) * a >> 8);
        }
}
/* a round pen from (x0, y0) to (x1, y1), r its half width (Q4) */
static uint8_t pl_sm;                                   /* pl_seg's pen: 0 plain, 3 overprinted */
static void pl_seg(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, st = r > 32 ? r / 2 : 16,
            n = (ax > ay ? ax : ay) / st + 1, s;
    for (s = 0; s <= n; s++)
        pl_disc(x0 + dx * s / n, y0 + dy * s / n, r, c, 256, pl_sm);
}
static void pl_pill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint16_t under)
{
    cv_rrect(x, y, w, h, (w < h ? w : h) / 2, c, under);
}
/* a convex polygon, n corners (Q4, either winding), antialiased, overprinted (pl_op); a = 0..256 its opacity */
static __attribute__((noinline)) void pl_poly(const int16_t *p, uint32_t n, uint16_t c, int32_t a)
{
    int32_t nx[32], ny[32], x0 = 9999, x1 = -9999, y0 = 9999, y1 = -9999, x, y, ar = 0;
    uint32_t i;
    if (n < 3u || n > 32u) return;
    for (i = 0; i < n; i++) {
        const int16_t *q = p + 2u * i, *r = p + 2u * ((i + 1u) % n);
        ar += q[0] * r[1] - r[0] * q[1];
        if (q[0] < x0) x0 = q[0]; if (q[0] > x1) x1 = q[0];
        if (q[1] < y0) y0 = q[1]; if (q[1] > y1) y1 = q[1];
    }
    for (i = 0; i < n; i++) {                           /* each edge's inward normal, Q12 */
        const int16_t *q = p + 2u * i, *r = p + 2u * ((i + 1u) % n);
        int32_t ex = r[0] - q[0], ey = r[1] - q[1], l = (int32_t)pl_isqrt((uint32_t)(ex * ex + ey * ey));
        if (!l) l = 1;
        if (ar < 0) { ex = -ex; ey = -ey; }
        nx[i] = -ey * 4096 / l;
        ny[i] = ex * 4096 / l;
    }
    x0 >>= 4; x1 = (x1 >> 4) + 1; y0 >>= 4; y1 = (y1 >> 4) + 1;
    if (y0 + cv_oy < 0) y0 = -cv_oy;
    if (y1 + cv_oy >= (int32_t)cv_h) y1 = (int32_t)cv_h - 1 - cv_oy;
    if (x0 < 0) x0 = 0;
    if (x1 >= (int32_t)cv_w) x1 = (int32_t)cv_w - 1;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t px = x * 16 + 8, py = y * 16 + 8, dm = 9999, d;
            uint16_t u;
            for (i = 0; i < n && dm > -8; i++) {
                d = ((px - p[2u * i]) * nx[i] + (py - p[2u * i + 1u]) * ny[i]) >> 12;   /* (Q4: inside > 0) */
                if (d < dm) dm = d;
            }
            if (dm <= -8) continue;
            u = pl_op(x, y, c);
            og_plot(x, y, u, (dm >= 8 ? 256 : (dm + 8) * 16) * a >> 8);
        }
}
/* a band from (xa, ya) to (xb, yb) (px), w wide: a bar of the posters */
static void pl_band(int32_t xa, int32_t ya, int32_t xb, int32_t yb, int32_t w, uint16_t c)
{
    int32_t dx = xb - xa, dy = yb - ya, l = (int32_t)pl_isqrt((uint32_t)(dx * dx + dy * dy)), ox, oy;
    int16_t q[8];
    if (!l) return;
    ox = -dy * w * 8 / l;                               /* (half the width, Q4) */
    oy = dx * w * 8 / l;
    q[0] = (int16_t)(xa * 16 + ox); q[1] = (int16_t)(ya * 16 + oy);
    q[2] = (int16_t)(xb * 16 + ox); q[3] = (int16_t)(yb * 16 + oy);
    q[4] = (int16_t)(xb * 16 - ox); q[5] = (int16_t)(yb * 16 - oy);
    q[6] = (int16_t)(xa * 16 - ox); q[7] = (int16_t)(ya * 16 - oy);
    pl_poly(q, 4, c, 256);
}
/* black text on a light colour, cream on a dark one */
static uint16_t pl_ink(uint16_t bg)
{
#ifdef EAR_MONO
    bg = sk_c(bg);                                      /* (beta124: the grey it shows as decides the ink) */
#endif
    uint32_t l = (bg >> 11) * 2u * 77u + ((bg >> 5) & 63u) * 150u + (bg & 31u) * 2u * 29u;   /* (0 .. ~16000) */
    return l > 7600u ? RM_BLACK : RM_CREAM;
}
#ifdef EAR_MONO
#define PL_SAME(a, b) (sk_c(a) == sk_c(b))              /* (beta124) two colours that show as the same grey */
#else
#define PL_SAME(a, b) ((a) == (b))
#endif
#define PL_Q(v) ((int32_t)(v) * 16)
#define PL_CAPY(F, cy) ((cy) - AF_##F##_CAP_H / 2 - AF_##F##_CAP_Y)   /* the line top that centres F's capitals on cy */
/* (beta36, the owner: "agrandar bastante mas las palabras, los nombres, los knobs") the largest face s fits in w px:
 * L (its capitals 15 px: a sparse face, every glyph of s in it), else M, else S */
static __attribute__((noinline)) const aafont_t *pl_face(const char *s, int32_t w)
{
    const char *p;
    for (p = s; *p && glyph_at(&AF_L, (uint8_t)*p) >= 0; p++) {}
    if (!*p && text_w(&AF_L, s) <= w) return &AF_L;
    return text_w(&AF_M, s) <= w ? &AF_M : &AF_S;
}
/* s in face f (L, M or S), its capitals centred on (cx, cy) */
static __attribute__((noinline)) void pl_text_f(int32_t cx, int32_t cy, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    int32_t y = f == &AF_L ? PL_CAPY(L, cy) : f == &AF_M ? PL_CAPY(M, cy) : PL_CAPY(S, cy);
    cv_text_on(cx + ink_in(f, s, 0), y, f, s, fg, bg);
}
static void pl_text_c(int32_t cx, int32_t cy, const aafont_t *f, int big, const char *s, uint16_t fg, uint16_t bg)
{
    int32_t y = big ? PL_CAPY(M, cy) : PL_CAPY(S, cy);
    cv_text_on(cx + ink_in(f, s, 0), y, f, s, fg, bg);
}


/* ---------------------------------------------------------------- the cards --- */
static struct { char l[12], v[16]; int16_t r; uint8_t hot; const char *h; char hb[48]; } pl_card[4];   /* (hb: its help, unpacked) */
static uint8_t pl_rec;                                  /* draw_column records (the bands draw) */
/* the mock-up's words for the cards' short labels (pairs: short, shown) */
static const char PL_WORD[] = "DLY\0DELAY\0REV\0SPACE\0"
                              "DENSITY\0DENS\0REVERB\0SPACE\0"
                              "LENGTH\0LEN\0CHORUS\0CHOR\0FEEDBK\0FDBK\0MIDI CH\0CHAN\0";   /* (beta36: short enough for the large face) */
/* (beta29, the owner: "it is not clear what each parameter does") a line for each name, shown while its knob turns
 * (play_top: where the tabs are): the name, what it does in Spanish capitals, then in English (beta43) */
#include "ui_help_packed.h"                             /* (beta66) PL_HELP .. DL_HELP: tools/ear_help.txt, packed */
/* (beta43, the owner: "podes hacerlo en espanol e ingles el sistema?") the help tables: a name, its line in Spanish,
 * then in English; MENU > DISPLAY > HELP picks (ES, EN, OFF: ui.c ui_help_off) */
#define pl_en ((ui_help_off & 4u) != 0u)
static const char *pl_tr(const char *es, const char *en) { return pl_en ? en : es; }
/* (beta66) the tables packed, 5 bits a letter (tools/pack_help.py): read a string at a time into o (47 at most) */
static uint32_t hc_at;
C2_FN static uint32_t hc_bits(const uint8_t *d, uint32_t n)
{
    uint32_t b = hc_at >> 3, w = (uint32_t)d[b] << 8 | d[b + 1u];
    w = w >> (16u - n - (hc_at & 7u)) & ((1u << n) - 1u);
    hc_at += n;
    return w;
}
C2_FN static void hc_str(const uint8_t *d, char *o)
{
    uint32_t n = 0, c;
    while ((c = hc_bits(d, 5u)) != 0u) {
        char ch = c == 1u ? ' ' : c < 28u ? (char)('A' + c - 2u) : c < 31u ? HC_X[c - 28u] : HC_X[3u + hc_bits(d, 4u)];
        if (n < 47u) o[n++] = ch;
    }
    o[n] = 0;
}
/* label's line in table t (name, Spanish, English; two: name and Spanish alone), unpacked into o; 0 none */
static const char *pl_look2(const uint8_t *t, const char *label, int two, char *o)
{
    char k[48];
    if (!bt_hw_seg())                                   /* (beta44: the tables in the second code segment) */
        return 0;
    for (hc_at = 0;;) {
        int m;
        hc_str(t, k);
        if (!k[0]) return 0;
        m = str_eq(k, label);
        hc_str(t, m && !(pl_en && !two) ? o : k);
        if (!two) hc_str(t, m && pl_en ? o : k);
        if (m) return o;
    }
}
#define pl_look(t, l) pl_look2(t, l, 0, pl_card[c].hb)
/* (beta46) FX > SLICER's pages; a MOD card's words its value's (HALF, STOP ..) */
static void pl_record(uint32_t c, const char *label, const char *val, const char *unit, int32_t ratio, int hot)
{
    const char *w = PL_WORD;
    uint32_t n;
    (void)unit;                                         /* (the mock-up's balls: the value alone) */
    if (c >= 4u) return;
    pl_card[c].h = 0;
    if (cur_page()->id[0] == ID_TM0 || cur_page()->id[0] == ID_PK0)   /* (beta42) TRIM's words, PUNCH's */
        pl_card[c].h = pl_look(TM_HELP, label);
    if (cur_page()->id[0] == ID_UN0)                    /* (beta86) UNISON's (in MORPH's words) */
        pl_card[c].h = pl_look(MO_HELP, label);
    if (cur_page()->id[0] == ID_MO0 || cur_page()->id[0] == ID_RS0 + 2u)   /* (beta44) MORPH's, (beta79) SAMPLES' */
        pl_card[c].h = pl_look(cur_page()->id[0] != ID_MO0 ? RS_HELP : MO_HELP, label);
    if (cur_page()->graph == GR_SLCR) {                 /* (beta46) the SLICER's; T1..T6: the track goes in */
        pl_card[c].h = pl_look(SQ_HELP, label[0] == 'M' && label[1] == 'O' && label[2] == 'D' ? val : label);
        if (label[0] == 'T' && label[1] >= '1' && label[1] <= '6' && !label[2])
            pl_card[c].h = pl_tr("ESTA PISTA ENTRA AL SLICER", "THIS TRACK GOES INTO THE SLICER");
    }
    if (cur_page()->id[0] == ID_DL0)                    /* (beta36) SOUND: the words for one sound of the kit */
        pl_card[c].h = pl_look(DL_HELP, label);
    if (!pl_card[c].h)
        pl_card[c].h = pl_look(PL_HELP, label);
    if (!pl_card[c].h)
        pl_card[c].h = pl_look2(PL_HELP2, label, 1, pl_card[c].hb);
    str_cpy(pl_card[c].l, label, sizeof pl_card[c].l);
    for (; *w; w += str_len(w) + 1u, w += str_len(w) + 1u)
        if (str_eq(w, label)) { str_cpy(pl_card[c].l, w + str_len(w) + 1u, sizeof pl_card[c].l); break; }
    str_cpy(pl_card[c].v, val, sizeof pl_card[c].v);
    n = str_len(pl_card[c].v);
    if (n > 2u && pl_card[c].v[n - 2u] == '.' && pl_card[c].v[n - 1u] == '0') pl_card[c].v[n - 2u] = 0;   /* "-4.0": "-4" */
    if (str_eq(label, "PAN") && str_eq(val, "0")) str_cpy(pl_card[c].v, "C", sizeof pl_card[c].v);
    pl_card[c].r = (int16_t)ratio;
    pl_card[c].hot = (uint8_t)hot;
}
static uint32_t pl_cards_sig(void)
{
    uint32_t c, h = 0x811C9DC5u + ux.gen * 31u;
    for (c = 0; c < 4u; c++)
        h = str_hash(str_hash(h ^ (uint32_t)(pl_card[c].r + 7) * 2654435761u ^ pl_card[c].hot * 97u, pl_card[c].l), pl_card[c].v);
    return h;
}
#ifdef NOIR4
#define N4_K1 0x4208u                                    /* (the four tones: black, dark grey ~30 %, light grey ~65 %, white) */
#define N4_K2 0xA514u
#endif
static uint16_t pl_ball(uint32_t c)                     /* knob c's ball: the room's; the one being turned black */
{
    uint16_t bc = room_k[c & 3u];
    if (pl_card[c & 3u].hot) bc = bc == RM_BLACK || T_BG == RM_BLACK ? T_ACCENT : RM_BLACK;
    return bc == T_BG ? ux_mix(T_BG, T_TEXT, 20) : bc;
}
static void pl_sq(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);
/* (beta50, the owner: "las barras ... extremadamente altas, tapan animaciones ... los numeros muy chiquitos ... no me
 * gusta la diferenciacion con el color mas oscuro ... me gustaban los circulos") the four knobs as a low strip over the
 * physical knobs, 60 px each, 1 px of black between: each one flat ink of its room, its name small at the top, the
 * value big under it, and where the value stands a ball on a thin line along the bottom (a value with no range: no
 * line); the one turning: its name on a black tag; an action (LOAD, SAVE): OCT+ under its name */
static const aafont_t *pl_vface(const char *s, int32_t w)
{
    const char *p;
    for (p = s; *p && glyph_at(&AF_V, (uint8_t)*p) >= 0; p++) {}
    return !*p && text_w(&AF_V, s) <= w ? &AF_V : pl_face(s, w);
}
#ifdef EAR_NOIR
#define PL_LUM(c) (((c) >> 10 & 62) + ((c) >> 5 & 63) + ((c) << 1 & 62))
static void pl_big(int32_t xc, int32_t cy, const char *t, uint16_t ik, uint16_t bg)   /* t in M twice as big, its
                                                         * capitals centred on (xc, cy), each px ink or ground: drawn small
                                                         * under the strip (rows nobody sees), then each px made four */
{
    uint32_t h0 = cv_h;
    int32_t sy = (int32_t)h0 + 12, tw = text_w(&AF_M, t), x0 = 120 - tw / 2, dx, dy, gi = PL_LUM(ik), gb = PL_LUM(bg);
    cv_h = h0 + 24u; cv_cy1 = (int16_t)cv_h;
    pl_sq(0, (int32_t)h0, 240, 24, bg);
    cv_text_on(x0, PL_CAPY(M, sy), &AF_M, t, ik, bg);
    cv_h = h0; cv_cy1 = (int16_t)h0;
    for (dy = cy - 15; dy < cy + 15; dy++) for (dx = xc - tw - 4; dx < xc + tw + 4; dx++) {
        int32_t g = PL_LUM(swap16(cv_px[(uint32_t)(sy + (dy - cy + 64) / 2 - 32) * cv_w + (uint32_t)(120 + (dx - xc + 256) / 2 - 128)])), e = g - gi, f = g - gb;
        if (dx >= 0 && dx < 240 && dy >= 0 && dy < (int32_t)h0) cv_px[(uint32_t)dy * cv_w + (uint32_t)dx] = swap16(4 * e * e < f * f ? ik : bg);   /* (ink only where clearly ink: the thin gaps kept open) */
    }
}
#define PL_LF AF_M                                      /* (the cards' names, their tag) */
#define PL_LT 17
#else
#define PL_LF AF_S
#define PL_LT 14
#endif
#ifdef EAR_LED
/* (the owner: "en home deberian estar muchisimo mas protagonistas las animaciones, el resto me da lo mismo") HOME: the
 * picture from under the header down to y 201; under it one dim line: what the scanner reads, or the knob turning */
#define LED_HM_H 174
static uint8_t led_big;
static char led_hm[24];
#endif
#ifdef EAR_LED
static const char LED_AB[] = "CHANCE\0PROB\0CONTOUR\0CONT\0DETUNE\0DTUN\0HIGH OCT\0OCT+\0LOW OCT\0OCT-\0HIGH TRK\0TRK+\0LOW TRK\0TRK-\0KEY CUT\0KCUT\0LEADER\0LEAD\0MIDI CH\0CH\0MIDI CUT\0MCUT\0REC GRID\0GRID\0ROTATE\0ROT\0STRETCH\0STRE\0VOICES\0VOIC\0TRACKS\0TRKS\0TRACK\0TRK\0CLEAR\0CLR\0ALL TRK\0ALL\0FEEDBK\0FEED\0INTUNE\0TUNE\0RECURR\0EVRY\0";
#endif
static void play_bot(void)
{
    static uint32_t drawn;
    uint32_t c, sig = pl_cards_sig() + room_now * 7919u;
#ifdef EAR_LED
    for (c = 0; led_hm[c]; c++) sig = (sig ^ (uint8_t)led_hm[c]) * 16777619u;
    sig += led_big * 0x9E3779B9u;
#endif
    if (!ui.force && sig == drawn) return;
    drawn = sig;
    cv_oy = 0;
#ifdef EAR_LED
    if (led_big) {                                      /* (HOME: one line, the knob turning white, else the reading dim) */
        char b[24];
        cv_begin(240, 240 - 27 - LED_HM_H, RM_BLACK);
        str_cpy(b, led_hm, sizeof b);
        for (c = 0; c < 4u; c++)
            if (pl_card[c].hot && pl_card[c].l[0]) {
                str_cpy(b, pl_card[c].l, 8); str_cat(b, " ", sizeof b); str_cat(b, pl_card[c].v, 8);
                break;
            }
        if (str_len(b) > 13u) b[13] = 0;
        led_text(0, 12, b, c < 4u ? LED_W : LED_D, LED_0, 1);
        cv_blit(0, 27 + LED_HM_H);
        return;
    }
#endif
    cv_begin(240, PL_BOT_H, RM_BLACK);
#ifdef EAR_LED
    uint32_t bars = 0;
    for (c = 0; c < 4u; c++) bars |= (uint32_t)(pl_card[c].r >= 0 && (pl_card[c].l[0] || pl_card[c].v[0]));
    for (c = 0; c < 4u; c++) {                          /* (beta104, the owner: the knobs lie left to right, so do their
                                                         * readings) a column each over its knob: the name in the small face,
                                                         * the value, a bar of where it stands; the one turning white */
        const char *l = pl_card[c].l, *v = pl_card[c].v;
        char b[16];
        uint16_t k = pl_card[c].hot ? LED_X : LED_D, kn = pl_card[c].hot ? LED_X : LED_T;   /* (beta116: the one turning whole
                                                         * dots, the other values a light down, their names small) */   /* (UI-clear: values white, names #c8,
                                                         * were #90; the one turning: its name white, its bar thick) */
        int32_t x0 = 60 * (int32_t)c, w, i, n, yo = bars ? 6 : 15;   /* (beta105: centred in the band) */
        if (!l[0] && !v[0]) continue;
        str_cpy(b, l, sizeof b);                         /* (the name: spaces, then vowels from the end, out till 4 fit) */
        for (w = 0; w < 22; w++)                            /* (UI-clear: the names the dropped vowels made cryptic, picked) */
            if (str_eq(l, str_nth(LED_AB, (uint32_t)w * 2u))) { str_cpy(b, str_nth(LED_AB, (uint32_t)w * 2u + 1u), sizeof b); break; }
        for (n = (int32_t)str_len(b), i = n - 1; n > 4 && i > 0; i--)
            if (b[i] == ' ' || b[i] == '.') { str_cpy(b + i, b + i + 1, 16u); n--; }
        for (i = n - 1; n > 4 && i > 0; i--)
            if (b[i] == 'A' || b[i] == 'E' || b[i] == 'I' || b[i] == 'O' || b[i] == 'U') { str_cpy(b + i, b + i + 1, 16u); n--; }
        for (i = n - 1; n > 4 && i > 0; i--)            /* (then a doubled letter: ATTCK, ATCK) */
            if (b[i] == b[i - 1]) { str_cpy(b + i, b + i + 1, 16u); n--; }
        b[n > 4 ? 4 : n] = 0;                            /* (four: a gap of five dots to the next) */
        led_stext(x0 + (60 - ((int32_t)str_len(b) * 4 - 1) * 3) / 2, yo, b, kn);
        str_cpy(b, v[0] ? v : "OCT+", sizeof b);
        if ((w = led_pw(b)) <= 17) led_ptext(x0 + (60 - w * 3) / 2, yo + 21, b, k);
        else {
            for (i = n = 0; b[i]; i++) if (b[i] != ' ' && b[i] != '-') b[n++] = b[i];   /* ("1 BAR": 1BAR, "DRUM-S": DRUM) */
            b[n > 4 ? 4 : n] = 0;
            led_stext(x0 + (60 - ((int32_t)str_len(b) * 4 - 1) * 3) / 2, yo + 27, b, k);
        }
        if (pl_card[c].r >= 0) {                         /* (the bar: 18 dots, lit to the value, the rest dim) */
            int32_t r = pl_card[c].r > 1000 ? 1000 : pl_card[c].r, m = (r * 18 + 500) / 1000;
            for (i = 0; i < 18; i++) if (i < m || !(i & 1) || i == 17) pl_sq(x0 + 3 + i * 3, yo + 57 - (i < m && pl_card[c].hot) * 3, 3, 3 + (i < m && pl_card[c].hot) * 3, i < m ? pl_card[c].hot ? LED_X : LED_T : 0x2104u);   /* (UI-clear:
                                                         * lit solid white, the rest a dotted track) */
        }
    }
    cv_blit(0, PL_BOT_Y);
    return;
#endif
    for (c = 0; c < 4u; c++) {
        const char *l = pl_card[c].l, *v = pl_card[c].v;
        int32_t x = 60 * (int32_t)c + (c ? 1 : 0), w = c ? 59 : 60, h = PL_BOT_H, ly = h - 6;
        uint16_t bc = room_k[c & 3u] == T_BG ? ux_mix(T_BG, T_TEXT, 22) : room_k[c & 3u], ik = pl_ink(bc);
#ifdef NOIR4                                            /* (the four tones: a card dark grey, white ink; the one turning white) */
        bc = pl_card[c].hot ? 0xFFFFu : N4_K1; ik = pl_card[c].hot ? 0x0000u : 0xFFFFu;
#endif
        const aafont_t *f;
        char b[16];
        if (!l[0] && !v[0]) { pl_sq(x, 0, w, h, ux_mix(T_BG, T_TEXT, 8)); continue; }
        pl_sq(x, 0, w, h, bc);
        f = &PL_LF;
        if (text_w(f, l) > w - 8) f = &AF_S;            /* (beta85, the owner: "se cortan"): the whole name, smaller */
        text_fit(b, sizeof b, l, f, w - 8);
#ifdef NOIR4
        if (0) {
#else
        if (pl_card[c].hot) {                           /* (the one turning: its name on a black tag) */
#endif
            int32_t tw = text_w(f, b) + 8;
            pl_sq(x, 0, tw < w ? tw : w, PL_LT, RM_BLACK);
            cv_text_on(x + 4, PL_CAPY(S, 7) + (f != &AF_S) * (PL_CAPY(M, 8) - PL_CAPY(S, 7)), f, b, bc, RM_BLACK);
        } else
            cv_text_on(x + 4, PL_CAPY(S, 7) + (f != &AF_S) * (PL_CAPY(M, 8) - PL_CAPY(S, 7)), f, b, ik, bc);
        {
            const char *vs = v[0] ? v : "OCT+";
            int32_t cy = (pl_card[c].r >= 0 && v[0] ? 24 : 27) + (int32_t)PL_BOT_H - 44, tw;
#ifdef EAR_NOIR
            tw = text_w(&AF_M, vs);
            if (2 * tw <= w - 2) {  /* (the value twice as big: M's capitals 24 px) */
                pl_big(x + w / 2, cy - 3, vs, ik, bc);
            } else
#endif
            {
            f = pl_vface(vs, w - 6);
            text_fit(b, sizeof b, vs, f, w - 6);
            tw = text_w(f, b);
            cv_text_on(x + (w - tw) / 2, f == &AF_V ? PL_CAPY(V, cy) : f == &AF_L ? PL_CAPY(L, cy) : f == &AF_M ? PL_CAPY(M, cy) : PL_CAPY(S, cy), f, b, ik, bc);
            }
        }
        if (pl_card[c].r >= 0 && v[0]) {               /* (the ball on its line: where the value stands) */
            int32_t r = pl_card[c].r < 0 ? 0 : pl_card[c].r > 1000 ? 1000 : pl_card[c].r, bx = x + 7 + (w - 14) * r / 1000;
#ifdef NOIR4
            pl_sq(x + 6, ly, w - 12, 1, pl_card[c].hot ? N4_K2 : N4_K2);
#else
            pl_sq(x + 6, ly, w - 12, 1, ux_mix(bc, ik, 45));
#endif
            pl_disc(PL_Q(bx) + 8, PL_Q(ly) + 8, PL_Q(4), ik, 256, 0);
        }
    }
    cv_blit(0, PL_BOT_Y);
}

/* ---------------------------------------------------------------- the header and the tabs --- */
static const char *pl_room_word(void)
{
    static const char W[RM_N][8] = {"TRACKS", "EDIT", "ENV", "LFO", "FX", "SEQ", "SCALE", "ARP", "MIX", "SAVE", "MENU", "EDIT", "GEN"};
    return W[room_now % RM_N];
}
static int pl_trk_room(void) { return room_now == RM_ENV || room_now == RM_LFO || room_now == RM_SEQ || room_now == RM_SCL ||
                                      room_now == RM_ARP; }
static int pl_home_tracks(void) { return ui.home && !ui.hlv && !ui.hset[0] && !ui.menu && !pl_layer; }
static uint32_t pl_menu_tabs(const char **nm, const char **tab, uint32_t *lv);   /* (ui_menu.c) */
/* (pl_layer: a layer's header, its word, no tabs; ui_draw.c) */
static int pl_flash(uint16_t *bg);
static int pl_fl;                                       /* (beta46) the stutter's ink is on: pm_slcr draws over it */
static void play_top_(void);
/* (beta46, the owner: "me gustaria que la pantalla entera cambie de color, y se pueden dejar estaticos solamente los
 * knobs") while the stutter plays, the header too in the step's ink (its words black or cream on it); the knobs stay */
static void play_top(void)
{
    static uint32_t was;
    uint16_t fb = 0, ob = ux.bg, ot = ux.text;
    uint32_t on = (uint32_t)pl_flash(&fb), key = on ? fb + 1u : 0u, f = ui.force;
    if (key != was) { was = key; ui.force = 1; }
    if (on) { ux.bg = fb; ux.text = pl_ink(fb); }
    play_top_();
    ux.bg = ob; ux.text = ot; ui.force = f;
}
static int32_t pl_env(uint32_t k);
static void play_top_(void)
{
    static uint32_t drawn;
    char ttl[24], sub[24], bpm[8];
    const char *nm[8], *tab[8], *help;
    uint8_t cnt[8] = {0};
    uint32_t lv = 0, at = 0, n = lz_on() && !pl_home_tracks() && !pl_layer ? tabs_now(nm, tab, cnt, &lv, &at) : 0u, k, sig, first = 0;
    uint16_t tc = trk_col(song.sel), mid = ux_mix(T_BG, T_TEXT, 60), pc = room_now == RM_LFO ? T_THEME : T_TEXT;
    sub[0] = 0;
    if (ui.menu == 1) n = pl_menu_tabs(nm, tab, &lv);  /* the menu: DISPLAY CONTROL AUDIO SYSTEM */
    if (pl_layer) {                                     /* a layer: its name, HOLD (locked: LOCKED) */
        str_cpy(ttl, str_nth("\0FX\0MIX\0SCALE\0SOUND\0SEQ\0REC\0SONG\0MACRO\0NAME", pl_layer < 10u ? pl_layer : 0u), sizeof ttl);
        str_cpy(sub, pl_layer == 9u ? "OCT- CANCEL" : "HOLD", sizeof sub);
    } else if (room_now == RM_EDIT || room_now == RM_GRAIN) {   /* EDIT: the sound's name, the engine after it */
        sound_name(TSEL, ttl);
        if (!ttl[0]) str_cpy(ttl, "EDIT", sizeof ttl);
        str_cpy(sub, trk_engp(TSEL)->name, sizeof sub);
    } else {
        str_cpy(ttl, room_now == RM_SEQ && n ? nm[lv] : pl_room_word(), sizeof ttl);   /* (SEQ: STEP, EUCLID ..) */
        if (pl_trk_room()) sound_name(TSEL, sub);
        if (room_now == RM_SAVE) {                      /* SAVE: the project's name */
            if (graph_project_used(0) && graph_project_name(0)[0]) str_cpy(sub, graph_project_name(0), sizeof sub);
            else project_cur_name(sub);
            if (!sub[0]) str_cpy(sub, "NO NAME", sizeof sub);
        }
    }
    if (ui.msg_t) str_cpy(sub, ui.msg, sizeof sub);    /* a message: where the sound's name was */
    fmt_int(bpm, song.g[G_BPM]);
    sig = str_hash(str_hash(str_hash(song.sel * 131u + room_now * 7u + ux.gen * 977u, ttl), sub), bpm) +
          (uint32_t)song.playing * 3u + (song.rec != 0u) * 5u + lv * 40503u + n * 7919u + pl_layer * 104729u;
    for (k = 0; k < n; k++) sig = (sig ^ str_hash(k, nm[k])) * 16777619u;
    {   /* (beta29) while a knob turns, what it does; on a kit, while a key is held, the sound it plays */
        uint32_t c;
        help = 0;
        for (c = 0; c < 4u && !pl_layer && ui.menu != 1 && !(ui_help_off & 1u); c++)
            if (pl_card[c].hot && pl_card[c].h) help = pl_card[c].h;
        if (!help && !pl_layer && drum_track(TSEL) && !song.grid)
            for (c = 0; c < 27u && !help; c++)
                if (((fm1_in.notes & ~kb_layer) >> c & 1u) && kb_trk[c] == song.sel && kb_note[c] != KB_SILENT)
                    help = drum_lane_name(TSEL, drum_note_lane(TSEL, kb_note[c]));
        if (help) sig = str_hash(sig + 0x5Bu, help);
    }
#ifdef EAR_LED
    {   /* (LED) one line: the track and the name white, left; right, mid: the sound (or the tempo); a page just turned:
         * its tab and number for 1.5 s; a knob's help or a message: the line, white, running across if it is long */
        static uint32_t tab_sig, tab_at, mrun;
        static char mlast[48];
        const char *msg = ui.msg_t ? ui.msg : help;
        char l[48], r[24];
        uint32_t ts = lv * 131u + at + n * 7919u + room_now * 31u, ml;
        int32_t off = 0;
        if (ts != tab_sig) { if (tab_sig && n) tab_at = fm1_ms | 1u; tab_sig = ts; }
        if (tab_at && fm1_ms - tab_at >= 1500u) tab_at = 0;
        if (msg) {
            if (!str_eq(msg, mlast)) { str_cpy(mlast, msg, sizeof mlast); mrun = fm1_ms; }
            ml = str_len(msg);
            if (ml > 13u) off = (int32_t)((fm1_ms - mrun) / 110u % (ml * 6u + 30u)) - 10;   /* (a dot each 110 ms, a rest at the start) */
            if (off < 0) off = 0;
            sig += (uint32_t)off * 2654435761u;
        }
        if (tab_at) sig += 0x9E3779B9u;
        for (k = 0; k < NTRK; k++) sig = sig * 31u + (uint32_t)(trk[k].p[P_MUTE] ? 0 : (pl_env(k) * 7 + 999) / 1000);   /* (the meter) */
        sig += at * 2246822519u;
        if (!ui.force && sig == drawn) return;
        drawn = sig;
        cv_begin(240, PL_TOP_H, RM_BLACK);
        if (msg) {
            led_text(-off * 3, 0, msg, LED_W, LED_0, 1);
        } else {
            l[0] = (char)('1' + song.sel % NTRK); l[1] = ' '; l[2] = 0;
            if (room_now == RM_EDIT || room_now == RM_GRAIN) {
                str_cat(l, TSEL->engine == ENGI_DRUM ? "KIT" : sub, sizeof l);
                str_cpy(r, ttl, sizeof r);
                if (TSEL->engine == ENGI_RADIO) str_cpy(r, rd_xc(song.sel % NTRK)->hs > 60 ? "- - -" : rd_name(rd_xc(song.sel % NTRK)), sizeof r);   /* (RADIO: the style heard) */
            }
            else { str_cat(l, ttl, sizeof l); str_cpy(r, sub[0] && (!pl_layer || ui.msg_t) ? sub : bpm, sizeof r); }   /* (beta101,
                                                         * the owner: "no muestra el bpm": a layer held, the tempo, not HOLD) */
            if (tab_at) {                               /* (a page just turned: the track, the tab, its page) */
                l[2] = 0;
                str_cat(l, nm[lv], sizeof l);
            }
            if (str_len(l) > 11u) l[11] = 0;                  /* (beta116: the meter at the right) */
            led_text(0, 0, l, LED_X, LED_0, 1);
            /* (beta116, the owner's "señal": right, what the ear picks up, a bar a track as loud as it plays; the tempo
             * left of it on HOME and MIX alone, RADIO's style on RADIO; the sound's name the picture's) */
            for (k = 0; k < NTRK; k++) {
                int32_t e = trk[k].p[P_MUTE] ? 0 : pl_env(k), hb = (e * 7 + 999) / 1000, j;
                for (j = 0; j < 7; j++) pl_sq(204 + (int32_t)k * 6, 18 - j * 3, 3, 3, j < hb ? LED_X : 0x2104u);
            }
            if (!(room_now == RM_EDIT || room_now == RM_GRAIN ? TSEL->engine == ENGI_RADIO : (room_now == RM_HOME || room_now == RM_GLO) && !(sub[0] && (!pl_layer || ui.msg_t)))) r[0] = 0;
            while (r[0] && led_w(l, 1) + 6 + led_w(r, 1) > 201) r[str_len(r) - 1u] = 0;   /* (what fits left of the meter) */
            if (str_len(r) >= 3u || (r[0] && str_len(r) == str_len(bpm))) led_text(201 - led_w(r, 1), 0, r, LED_D, LED_0, 1);
        }
        for (k = 0, off = 0; k < n; k++, off += 6)        /* (UI-clear: where am I: under the words a dot a page, a group
                                                         * a tab, the page open white, its tab's grey, the rest dim) */
            for (ml = 0; ml < (cnt[k] ? cnt[k] : 1u); ml++, off += 6)
                pl_sq(off, 24, 3, 3, k == lv ? ml == at ? LED_W : 0x8410u : 0x2104u);
        (void)first;
        cv_blit(0, 0);
        return;
    }
#endif
    if (!ui.force && sig == drawn) return;
    drawn = sig;
    {   /* (beta49, the owner: "B4 ... lo de arriba que ocupe toda la pantalla, sigo viendo vacios") one row of flat blocks,
         * edge to edge, 1 px of black between them: the track's square, a block a tab (the open one cream and wider, its
         * page after it), the tempo (cream playing, red recording); a knob turning or a message: the middle in its ink,
         * the words; no tabs (HOME, a layer): the room's or the sound's name */
        uint16_t dk = ux_mix(T_BG, T_TEXT, 16), dt = ux_mix(T_BG, T_TEXT, 72), cc = tc == T_BG ? T_TEXT : tc, tb;
#ifdef NOIR4                                            /* (the four tones: inactive tabs dark grey with white words, the open one white) */
        dk = N4_K1; dt = 0xFFFFu; cc = 0xFFFFu; pc = 0xFFFFu;
#endif
        int32_t x0 = PL_TOP_H, x1 = 240 - 37, w = x1 - x0, hc = (PL_TOP_H - 1) / 2;
        char d[2] = {(char)('1' + song.sel % NTRK), 0}, b[44];
        const char *msg = ui.msg_t ? ui.msg : help;
        uint16_t mc = pc;
        uint32_t c;
        for (c = 0; c < 4u && !ui.msg_t; c++)
            if (pl_card[c].hot && help == pl_card[c].h) mc = room_k[c] == T_BG ? pc : room_k[c];
        (void)mid;
        cv_begin(240, PL_TOP_H, RM_BLACK);
        pl_sq(0, 0, PL_TOP_H - 1, PL_TOP_H - 1, cc);      /* the track */
        pl_text_f((PL_TOP_H - 1) / 2, hc, &AF_M, d, pl_ink(cc), cc);
        tb = song.rec ? RM_RED : song.playing ? RM_CREAM : dk;   /* the tempo */
#ifdef NOIR4
        if (song.rec) tb = N4_K2;
#endif
        pl_sq(x1 + 1, 0, 240 - x1 - 1, PL_TOP_H - 1, tb);
        pl_text_f(x1 + 1 + (240 - x1 - 1) / 2, hc, &AF_M, bpm, tb == dk ? T_TEXT : pl_ink(tb), tb);
        if (msg) {                                        /* what the knob does, or a message */
            const aafont_t *hf = text_w(&AF_M, msg) <= w - 8 ? &AF_M : &AF_S;
#ifdef NOIR4
            mc = 0xFFFFu;
#endif
            pl_sq(x0, 0, w, PL_TOP_H - 1, mc);
            text_fit(b, sizeof b, msg, hf, w - 8);
            pl_text_f(x0 + w / 2, hc, hf, b, pl_ink(mc), mc);
        } else if (n) {                                   /* the tabs */
            int32_t u, x = x0, bw;
            if (n > 5u) { first = lv < 2u ? 0u : lv + 3u > n ? n - 5u : lv - 2u; n = 5u; }
            u = (int32_t)n * 10 + 7;                      /* (the open one 1.7 of the others) */
            for (k = 0; k < n; k++) {
                int on = first + k == lv;
                const char *s = nm[first + k];
                bw = k + 1u == n ? x1 - x : w * (on ? 17 : 10) / u;
                if (tab[first + k] && text_w(&AF_S, s) > bw - 4) s = tab[first + k];
                if (on) {
                    uint16_t bg = pc;
                    pl_sq(x + 1, 0, bw - 1, PL_TOP_H - 1, bg);
                    str_cpy(b, s, sizeof b);
                    if (cnt[first + k] > 1u && text_w(&AF_S, b) + 22 <= bw - 4) {   /* its page: DELAY 2/3 */
                        str_cat(b, " ", sizeof b);
                        fmt_cat(b, (int32_t)at + 1);
                        str_cat(b, "/", sizeof b);
                        fmt_cat(b, cnt[first + k]);
                    }
                    {
                        char f[24];
                        const aafont_t *ff = text_w(&AF_M, b) <= bw - 4 ? &AF_M : &AF_S;
                        text_fit(f, sizeof f, b, ff, bw - 4);
                        pl_text_f(x + 1 + (bw - 1) / 2, hc, ff, f, pl_ink(bg), bg);
                    }
                } else {
                    char f[16];
                    uint32_t q;
                    pl_sq(x + 1, 0, bw - 1, PL_TOP_H - 1, dk);
                    str_cpy(f, s, sizeof f);                /* (cut short, no dots: SP, SEN) */
                    for (q = str_len(f); q > 1u && text_w(&AF_S, f) > bw - 4; ) f[--q] = 0;
                    pl_text_f(x + 1 + (bw - 1) / 2, hc, &AF_S, f, dt, dk);
                }
                x += bw;
            }
        } else {                                          /* no tabs: the name, the sound lighter after it */
            int32_t e;
            const aafont_t *tf = text_w(&AF_M, ttl) <= w - 10 ? &AF_M : &AF_S;
            pl_sq(x0 + 1, 0, w - 1, PL_TOP_H - 1, dk);
            text_fit(b, sizeof b, ttl, tf, w - 10);
            e = cv_text_on(x0 + 6, tf == &AF_M ? PL_CAPY(M, hc) : PL_CAPY(S, hc), tf, b, T_TEXT, dk);
            if (sub[0] && x1 - (e + 6) > 24) {
                text_fit(b, sizeof b, sub, &AF_S, x1 - (e + 6) - 4);
                cv_text_on(e + 6, PL_CAPY(S, hc), &AF_S, b, dt, dk);
            }
        }
    }
    cv_blit(0, 0);
}

/* ---------------------------------------------------------------- the rooms' objects --- */
static uint32_t pl_mid_sig;
static uint32_t pl_mid_kind;
enum { PM_NONE, PM_HOME, PM_SAMPLE, PM_GRAIN, PM_ENV, PM_LFO, PM_FX, PM_STEP, PM_MIX, PM_ROWS, PM_TEMPO, PM_LIB, PM_PARTS,
       PM_USER, PM_PRESETS, PM_SCALE, PM_HARM, PM_SCENE, PM_RING, PM_NOTE, PM_MSEQ, PM_GEN, PM_RADIO, PM_KIT, PM_REC,
       PM_ECHO, PM_SPACE, PM_DIST, PM_CHOR, PM_MST, PM_EQ, PM_TAPE, PM_SCULPT, PM_MORPH, PM_DSND, PM_TRIM, PM_PUNCH, PM_MO, PM_RS,
       PM_SLCR, PM_ARP, PM_ENG, PM_LIFE, PM_MAC, PM_GATE, PM_FILT, PM_ARR };
static uint32_t pl_kind(void)
{
    const page_t *pg = cur_page();
    if (pl_home_tracks()) return PM_HOME;
    if (ui.home && !ui.hlv && !ui.menu && !pl_layer) return ui.hset[0] == 1u ? PM_LIFE : PM_MAC;   /* (beta61) */
    if (ui.home && ui.hlv && !ui.menu && !pl_layer) {  /* (beta60) HOME TRACK: the track's sound, its engine's figure */
        const engine_t *e = trk_engp(TSEL);
        return e == &ENG_SAMPLE ? PM_SAMPLE : e == &ENG_GRAIN ? PM_GRAIN : e == &ENG_DRUM ? PM_KIT : e == &ENG_RADIO ? PM_RADIO : PM_ENG;
    }
    if (pg->fam == FAM_EDIT && str_eq(pg->title, "EDIT 1")) {
        const engine_t *e = trk_engp(TSEL);
        if (e == &ENG_SAMPLE) return PM_SAMPLE;
        if (e == &ENG_GRAIN) return PM_GRAIN;
        if (e == &ENG_DRUM) return PM_KIT;              /* (beta18) */
        if (e == &ENG_RADIO) return PM_RADIO;           /* (beta78: the receiver's dial) */
    }
    if (pg->fam == FAM_EDIT && pg->id[0] == P_LN5 && trk_engp(TSEL) == &ENG_SAMPLE)
        return PM_SAMPLE;                               /* (beta80) LOOP: the sample, its region playing */
    if (pg->id[0] == ID_TM0)
        return PM_TRIM;                                 /* (beta42; beta79 SAVE > TRIM) */
    if (pg->id[0] == ID_RS0 + 2u)
        return PM_REC;                                  /* (beta79) SAVE > SAMPLES */
#ifdef EAR_NOIR
    if (pg->fam == FAM_EDIT && pg->id[0] == P_FTYPE)    /* (beta103) FILTER: its response */
        return PM_FILT;
    if (pg->fam == FAM_EDIT && pg->id[0] != ID_DL0) {   /* (beta85, the owner: "que todas las animaciones muestren algo del
                                                         * engine que representan") every page of the sound: its engine's */
        const engine_t *e = trk_engp(TSEL);
        return e == &ENG_SAMPLE ? PM_SAMPLE : e == &ENG_GRAIN ? PM_GRAIN : e == &ENG_DRUM ? PM_KIT : e == &ENG_RADIO ? PM_RADIO : PM_ENG;
    }
#endif
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_PK0)
        return PM_PUNCH;
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_MO0)
        return PM_MO;                                   /* (beta44) */
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_DL0)
        return PM_DSND;                                 /* (beta36) */
    if (pg->fam == FAM_EDIT && str_eq(pg->title, "EDIT 2") && trk_engp(TSEL) == &ENG_DRUM)
        return PM_MORPH;                                /* (beta30) */
    switch (pg->graph) {
    case GR_ADSR: return pg->fam == FAM_ENV ? PM_ENV : PM_ROWS;
    case GR_LFO: return PM_LFO;
    case GR_FX: return PM_FX;
    case GR_ROLL: case GR_STEPS: case GR_COMP: case GR_MOTION: case GR_EVENTS:
        return drum_track(TSEL) ? PM_STEP : PM_NOTE;   /* ((beta34) a melodic track's STEP page too: the piano roll) */
    case GR_SCALE: return PM_SCALE;
    case GR_HARM: return PM_HARM;
    case GR_SCENE: return PM_SCENE;
    case GR_GEN: return PM_GEN;
    case GR_RADIO: return PM_RADIO;
    case GR_EUCLID: case GR_FUGUE: return PM_RING;
    case GR_MSEQ: return PM_MSEQ;
    case GR_SLCR: return PM_SLCR;                       /* (beta46) */
    case GR_SONG: return ar_pg() ? PM_ARR : PM_PARTS;   /* (beta118) ARRANGE's grid */
    case GR_TRK: return PM_MIX;
    case GR_SLOTS: return save_level() == SV_PROJ ? PM_PARTS : PM_LIB;
    case GR_USER: return PM_USER;
    case GR_BROWSE: return PM_PRESETS;
    case GR_TOOLS: return PM_ROWS;
    case GR_ARP: return PM_ARP;                         /* (beta59) */
    case GR_NONE:
        if (pg->fam == FAM_ARP) return PM_ARP;
        if (str_eq(pg->title, "GLOBAL")) return PM_TEMPO;
        if (pg->fam == FAM_FX) {                        /* (beta20) the FX's objects */
            if (str_eq(pg->title, "DLY") || str_eq(pg->title, "DLY 2") || str_eq(pg->title, "DLY 3")) return PM_ECHO;
            if (str_eq(pg->title, "REVERB") || str_eq(pg->title, "REVERB 2")) return PM_SPACE;
            if (str_eq(pg->title, "DIST")) return PM_DIST;
            if (str_eq(pg->title, "CHORUS")) return PM_CHOR;
            if (str_eq(pg->title, "MASTER")) return PM_MST;
            if (str_eq(pg->title, "EQ")) return PM_EQ;
            if (str_eq(pg->title, "TAPE")) return PM_TAPE;
            if (str_eq(pg->title, "GATE")) return PM_GATE;   /* (beta62) */
            return PM_SCULPT;
        }
        return pg->fam == FAM_EDIT ? PM_SCULPT : PM_ROWS;
    default: return PM_ROWS;
    }
}
static int32_t pl_r(uint32_t c) { return pl_card[c & 3u].r < 0 ? 0 : pl_card[c & 3u].r; }   /* a card's 0..1000 */
static uint16_t pl_faint(int32_t pct) { return ux_mix(T_BG, T_TEXT, room_light() ? 22 + pct * 78 / 100 : pct); }   /* ((beta18) a light room: stronger) */
/* a ring of dashes round (cx, cy) (Q4): the one picked */
static void pl_dashes(int32_t cx, int32_t cy, int32_t r)
{
    int32_t a;
    for (a = 0; a < 65536; a += 65536 / 28)
        pl_disc(cx + og_cos((uint32_t)a) * r / 32768, cy + og_sin((uint32_t)a) * r / 32768, 22, T_TEXT, 256, 0);
}

/* ------------------------------------------------------------ motion (beta18) --- */
/* (docs/JIANT-EAR.es.md 0.27) The sound printed as it happens: each hit a burst of confetti (dots of the six inks,
 * overprinted; some of them pixels on a 3 px grid: the glitch), each grain a dot where it reads, each take a mosaic.
 * Every picture is a function of the animation's clock (ui.c anim_at): a burst is drawn from the time it began, nothing
 * is stepped, so any frame rate shows the same motion (and ANIM OFF / a heavy load: it stands still). What began it:
 * HOME a track's loudness jumping (mod.c track_env), DRUM-S a lane's hit and SAMPLER a note (their voices' age, eng_*.c),
 * GRAIN its grains themselves (eng_grain.c ear_gr), REC the take (smp_rec.c srec_lv) */
#define PL_LIFE 800u                                    /* a burst's life (ms) */
static uint32_t pl_hash(uint32_t a) { a ^= a >> 16; a *= 0x7FEB352Du; a ^= a >> 15; a *= 0x846CA68Bu; return a ^ (a >> 16); }
static uint16_t pl_conf(uint32_t k)                     /* the confetti's seven: the six inks and paper */
{
    static const uint16_t C[6] = {RM_RED, RM_YEL, RM_PINK, RM_GREEN, RM_SKY, RM_COBALT};
    return k % 7u < 6u ? C[k % 7u] : room_light() ? RM_BLACK : RM_CREAM;
}
/* a square, px (the glitch's pixels, its blocks) */
static __attribute__((noinline)) void pl_sq(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t i, j;
    for (j = y < -cv_oy ? -cv_oy : y; j < y + h && j + cv_oy < (int32_t)cv_h; j++)
        for (i = x < 0 ? 0 : x; i < x + w && i < (int32_t)cv_w; i++)
            og_plot(i, j, c, 256);
}
/* (beta49) a picture's ground: the whole middle, whatever the offset its picture is drawn at (PL_MID_PAD); _h: down to
 * row h of the picture */
static void pl_ground_h(int32_t h, uint16_t c)
{
    int32_t oy = cv_oy;
    cv_oy = 0;
    pl_sq(0, 0, 240, h + oy, c);
    cv_oy = oy;
}
static void pl_ground(uint16_t c) { pl_ground_h((int32_t)cv_h, c); }
/* a burst t ms old from (cx, cy) px: n dots out every way, slowing, falling a little, shrinking; a third in c, the rest
 * the confetti's; pw how far (16: 20 .. 70 px); px: one in three a pixel square on the 3 px grid (the glitch) */
static __attribute__((noinline)) void pl_burst(int32_t cx, int32_t cy, uint32_t t, uint32_t s, uint32_t n, uint16_t c, int32_t pw, int px)
{
    uint32_t i, u = t * 256u / PL_LIFE, e = 256u - (256u - u) * (256u - u) / 256u;
    if (t >= PL_LIFE)
        return;
    for (i = 0; i < n; i++) {
        uint32_t h = pl_hash(s * 977u + i * 7919u);
        int32_t d = (20 + (int32_t)(h >> 9 & 63u) * 50 / 63) * pw * (int32_t)e / 4096;   /* (px) */
        int32_t x = PL_Q(cx) + og_cos(h & 0xFFFFu) * d / 2048, y = PL_Q(cy) + og_sin(h & 0xFFFFu) * d / 2048;
        int32_t r = (24 + (int32_t)(h >> 15 & 31u) * 2) * (int32_t)(256u - u) / 256;
        uint16_t k = (h >> 20) % 3u == 0u ? c : pl_conf(h >> 22);
        y += (int32_t)(u * u) * 10 / 256;               /* (Q4: ~10 px fallen by its end) */
        if (px && (h >> 28) % 3u == 0u) {
            int32_t q = (r >> 4) + 2;
            pl_sq((x >> 4) / 3 * 3, (y >> 4) / 3 * 3, q, q, k);
        } else if (r > 4)
            pl_disc(x, y, r, k, 256, 3);
    }
}
/* what began the bursts, looked at each frame (play_mid) */
static uint32_t pl_th[NTRK];                            /* a track's last hit (anim_at, ms; 0 none) */
static int16_t pl_te[NTRK];                             /* .. its loudness the frame before */
static uint32_t pl_lh[8];                               /* the track picked: its lanes' (DRUM-S) or voices' (SAMPLER) last hit */
static uint8_t pl_lt = 0xFF;                            /* .. which track that is */
static uint8_t pl_rst;                                  /* the recorder's state the frame before .. */
static uint32_t pl_rdone;                               /* .. and when its take came in (the mosaic scattered) */
static int pl_alive(uint32_t at) { return at && anim_at - at < PL_LIFE; }
static void pl_listen(void)
{
    uint32_t k, sel = song.sel % NTRK;
    const track_t *t = &trk[sel];
    ui_fol = pl_home_tracks() && song.playing ? 0x3Fu : 0u;   /* (HOME: every track's loudness followed, mod.c) */
    ui_fol |= (uint8_t)(1u << sel);                    /* (beta40, 41: the pictures breathe with the track picked) */
    for (k = 0; k < NTRK; k++) {                        /* a track's loudness jumping: a hit */
        int32_t e = track_env[k], p = pl_te[k];
        if (e > p + 900 + p / 3 && e > 2500 && anim_at - pl_th[k] > 90u)
            pl_th[k] = anim_at | 1u;
        pl_te[k] = (int16_t)e;
    }
    if (pl_lt != sel) {
        memset(pl_lh, 0, sizeof pl_lh);
        pl_lt = (uint8_t)sel;
    }
    if (t->engine == ENGI_DRUM || t->engine == ENGI_SAMPLE)
        for (k = 0; k < NVOICE; k++) {
            const voice_t *v = &t->v[k];
            const ear_v_t *ev = EV(t, v);
            uint32_t at, j;
            if (!v->active || ev->age >= 0xFFFFu)
                continue;
            at = (anim_at - (uint32_t)ev->age / 44u) | 1u;
            j = t->engine == ENGI_DRUM ? ev->lane & 7u : k & 7u;
            if ((int32_t)(at - pl_lh[j]) > 40)
                pl_lh[j] = at;
        }
    if (pl_rst == RQ_REC && srec.st != RQ_REC)
        pl_rdone = anim_at | 1u;
    pl_rst = srec.st;
}
static uint32_t pl_motion(void)                         /* something moving: drawn again each tick */
{
    uint32_t k, m = (uint32_t)pl_alive(pl_rdone);
    for (k = 0; k < NTRK; k++) m |= (uint32_t)pl_alive(pl_th[k]);
    for (k = 0; k < 8u; k++) m |= (uint32_t)pl_alive(pl_lh[k]);
    return m;
}

/* the loudness of each n-th of slot s (the blocks' heads) into pk; the loudest (1 at least) */
static __attribute__((noinline)) int32_t pl_peaks(const smp_t *s, int32_t *pk, uint32_t n)
{
    uint32_t nb = s && s->fr ? s->fr / SMP_BLK : 0u, i;
    int32_t mx = 1;
    for (i = 0; i < n; i++) {
        uint32_t a = nb * i / n, e = nb * (i + 1u) / n, j;
        int32_t m = 0;
        for (j = a; j < e; j++) {
            int32_t v = s->fmt == SMP_ULAW ? EAR_ULAW[s->d[j * SMP_BLK]] : (int16_t)(s->d[j * SMP_BB] | s->d[j * SMP_BB + 1u] << 8);
            if (v < 0) v = -v;
            if (v > m) m = v;
        }
        pk[i] = m;
        if (m > mx) mx = m;
    }
    return mx;
}
/* ------------------------------------------------------- flow (beta37) --- */
/* (docs/JIANT-EAR.es.md 0.46; the owner: "animaciones de gusanillo de colores, pelotitas que rebotan, masas que se mueven,
 * todo con un flow mas motion graphics", and the references sent with it: thick threads of colour, slinkies, loops, beads
 * running along lines) The sample pictures move all the time, as functions of the animation's clock (anim_at): SAMPLER
 * the sample as a spring of colour, as tall as the sound is loud, a ball running along it where each voice reads;
 * GRAIN threads hanging from where each grain reads up to a moving mass of inks; DRUM-S balls that jump off a thread */
static uint16_t fl_grad(uint32_t u)                     /* the six inks round a wheel: u / 256 one of them, between them mixed */
{
    static const uint16_t C[6] = {RM_RED, RM_YEL, RM_GREEN, RM_SKY, RM_COBALT, RM_PINK};
    uint32_t i = u >> 8;
    return ux_mix(C[i % 6u], C[(i + 1u) % 6u], (int32_t)(u & 255u) * 100 / 256);
}
static int16_t fl_pk[108];                              /* the spring's loudness, 108 columns (0 .. 256) */
static void fl_peaks(const smp_t *s, uint32_t n)
{
    int32_t pk[108], mx = pl_peaks(s, pk, n);
    uint32_t i;
    for (i = 0; i < n; i++)
        fl_pk[i] = (int16_t)pl_isqrt((uint32_t)(pk[i] * 65536 / mx));   /* (the square root: the quiet parts seen) */
}
/* a ball's hop t ms after it was thrown up h px: three bounces, each 0.6 as long and 0.36 as high; its height (Q4) and
 * *sq how squashed (0 .. 128: at the floor, as hard as it came down) */
static int32_t fl_hop(uint32_t t, int32_t h, int32_t *sq)
{                                                       /* (beta114, the owner: "bien cartoon": squashed flat on the floor
                                                         * for longer, stretched tall while it flies fast, a wobble as it
                                                         * settles) */
    uint32_t p = 300u + (uint32_t)h * 4u, i;
    *sq = 0;
    for (i = 0; i < 3u; i++, h = h * 36 / 100, p = p * 6u / 10u) {
        int32_t hh = h > 40 ? 40 : h;
        if (t < p) {
            int32_t u = (int32_t)(t * 256u / p), d = (int32_t)(t < p - t ? t : p - t), v = u < 128 ? 256 - 2 * u : 2 * u - 256;
            *sq = d < 70 ? (70 - d) * hh * 200 / 2800 : -v * hh * 90 / 10240;
            return h * 64 * u * (256 - u) / 65536;
        }
        t -= p;
    }
    if (t < 420u)                                       /* (the wobble: wide, tall, wide .. less each time) */
        *sq = 70 * (420 - (int32_t)t) / 420 * og_sin((t * 590u) & 0xFFFFu) / 32768;
    return 0;
}
/* (beta38; the owner: "que no coma cpu, que sea un resorte como el de la referencia que se mueva") one loop of the
 * spring: the ring between two ellipses round (cx, cy), rx ry its half axes and th its thickness (Q4), leaning sh / 256 px
 * a px down; drawn a row at a time (a square root a row, two spans of plain pixels, their ends antialiased): cheap */
static void fl_span(int32_t a, int32_t b, int32_t y, uint16_t c)   /* (a .. b Q4 along row y) */
{
    int32_t x0, x1, x;
    if (a < 0) a = 0;
    if (b > (int32_t)cv_w * 16 - 1) b = (int32_t)cv_w * 16 - 1;
    if (b <= a) return;
    x0 = a >> 4;
    x1 = b >> 4;
    if (x0 == x1) { og_plot(x0, y, c, (b - a) * 16); return; }
    og_plot(x0, y, c, (16 - (a & 15)) * 16);
    for (x = x0 + 1; x < x1; x++) og_plot(x, y, c, 256);
    og_plot(x1, y, c, (b & 15) * 16);
}
/* (beta40; the owner: "que el resorte se expanda cuando suena, y no tenga tanta deformacion y movimiento, tampoco
 * sombras, quiero que todo sea plano y con colores fuertes ... encarar la ui como figuras grandes, cambios de color de
 * pantalla, animaciones mas macro, superposiciones grandes; todo mas grande, que la pantalla entera sea lo que genera
 * variaciones") The sample pictures as big flat shapes in strong inks: each new note the whole picture changes colour
 * (a scene), a giant disc behind breathes with the sound, the spring over it stretches out and grows when it sounds */
static const uint16_t FL_INK[6] = {RM_RED, RM_YEL, RM_PINK, RM_GREEN, RM_SKY, RM_COBALT};
static uint16_t fl_ink(uint32_t i) { return FL_INK[i % 6u]; }
/* a solid ellipse (Q4), a row at a time */
static int32_t fl_cut;                                  /* (beta114) fl_blob's rows kept within this of its middle (Q4; 0: all) */
static void fl_blob(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)
{
    int32_t y, y0 = (cy - (fl_cut && fl_cut < ry ? fl_cut : ry)) >> 4, y1 = (cy + (fl_cut && fl_cut < ry ? fl_cut : ry)) >> 4;
    if (ry < 16 || rx < 16) return;
    if (y0 + cv_oy < 0) y0 = -cv_oy;
    if (y1 + cv_oy >= (int32_t)cv_h) y1 = (int32_t)cv_h - 1 - cv_oy;
    for (y = y0; y <= y1; y++) {
        int32_t dy = y * 16 + 8 - cy, f, w;
        if (dy <= -ry || dy >= ry) continue;
        f = dy * 256 / ry;
        w = rx * (int32_t)pl_isqrt((uint32_t)(65536 - f * f)) / 256;
        fl_span(cx - w, cx + w, y, c);
    }
}
/* (beta48; a viewer: "careful with the blue / red flashes and epilepsy triggers") the picture's ground changes colour at
 * most three times a second, whatever the music does (WCAG 2.3.1: no more than three flashes in any one second).
 * MENU > DISPLAY > FLASH: SOFT (factory: each change fades in over ~100 ms), ON (the limit, no fade), OFF (the ground
 * stays put: only the shapes on it move) */
#define FL_GAP 334u                                     /* ms between two changes of the ground, at least */
#define FL_FADE 100u                                    /* SOFT: the new ground fading in */
static uint32_t fl_mode(void) { uint32_t m = (ui_help_off >> 3) & 3u; return m > 2u ? 0u : m; }   /* 0 SOFT, 1 OFF, 2 ON */
static uint32_t fl_sc, fl_sat, fl_cht;                  /* the scene: one more at a new note (at: its time), at most 3 a
                                                         * second (fl_cht: when it last moved); OFF: none */
static uint32_t fl_scene(uint32_t at)
{
    if (at && at != fl_sat) {
        fl_sat = at;
        if (fl_mode() != 1u && anim_at - fl_cht >= FL_GAP) { fl_sc++; fl_cht = anim_at; }
    }
    return fl_sc;
}
static int32_t fl_fade(uint32_t since)                  /* SOFT: how far in the new ground is, 0 .. 100 */
{
    uint32_t e = anim_at - since;
    return fl_mode() || e >= FL_FADE ? 100 : (int32_t)(e * 100u / FL_FADE);
}
static uint16_t fl_sink(uint32_t i)                     /* a scene's ink (i: the scene, plus a step): faded in from the last */
{
    int32_t p = fl_fade(fl_cht);
    return p >= 100 ? FL_INK[i % 6u] : ux_mix(FL_INK[(i + 5u) % 6u], FL_INK[i % 6u], p);
}
static uint32_t fl_hv = 8u, fl_hp = 8u, fl_ht;          /* a held pick (the kit's last lane, the stutter's step; 8 none):
                                                         * the same limit; fl_hp the one before */
static uint32_t fl_hold(uint32_t want)
{
    if (want != fl_hv && anim_at - fl_ht >= FL_GAP) { fl_hp = fl_hv; fl_hv = want; fl_ht = anim_at; }
    return fl_hv;
}
static uint16_t fl_hmix(uint16_t now, uint16_t was) { int32_t p = fl_fade(fl_ht); return p >= 100 ? now : ux_mix(was, now, p); }
static int32_t pl_env(uint32_t k) { int32_t e = track_env[k % NTRK] * 1000 / 9000; return e > 1000 ? 1000 : e; }
static int32_t fl_e;                                    /* the loudness, smoothed: quick up, slower down (0 .. 1000) */
static int32_t fl_env(uint32_t ti)
{
    int32_t t = track_env[ti % NTRK] * 1000 / 9000;
    if (t > 1000) t = 1000;
    fl_e += (t - fl_e) / (t > fl_e ? 2 : 5);
    return fl_e;
}
#ifndef EAR_NOIR
/* (beta61, the owner: "home lo llevaria mas al estilo de kit") HOME: the six tracks as big balls in a row, each its colour,
 * as big as its level (muted: small and faint); a track's hit throws its ball up, bouncing down (as KIT's); the ground
 * the colour of the track hit last (at most 3 times a second; FLASH OFF: it stays); the one picked ringed; the sound's
 * name large, its engine after */
static void pm_home(void)
{
    uint32_t k, sel = song.sel % NTRK, last = NTRK, lt = 0;
    uint16_t bg, ink;
    char nm[20];
    for (k = 0; k < NTRK; k++)
        if (pl_th[k] && !trk[k].p[P_MUTE] && (last == NTRK || (int32_t)(pl_th[k] - lt) > 0)) { last = k; lt = pl_th[k]; }
    {
        uint32_t h = fl_mode() == 1u ? 8u : fl_hold(last < NTRK ? last : 8u), p = fl_mode() == 1u ? 8u : fl_hp;
        bg = fl_hmix(h < NTRK ? TRK_COL[h] : T_BG, p < NTRK ? TRK_COL[p] : T_BG);
    }
    ink = pl_ink(bg);
    pl_ground(bg);
    for (k = 0; k < NTRK; k++) {
        int32_t sq = 0, hy = 0, mu = trk[k].p[P_MUTE] != 0, r = PL_Q(mu ? 11 : 14 + (int32_t)trk_level(k) * 6 / 127), rx, ry, x = 21 + 40 * (int32_t)k, y;
        uint16_t c = mu ? ux_mix(bg, ink, 25) : TRK_COL[k];
        char d[2] = {(char)('1' + k), 0};
        if (!mu && pl_th[k] && anim_at - pl_th[k] < 2200u) hy = fl_hop(anim_at - pl_th[k], 84, &sq);
        if (PL_SAME(c, bg)) c = ink;
        rx = r + r * sq / 256;
        ry = r - r * sq / 256;
        y = PL_Q(((int32_t)PL_MID_H - (int32_t)PL_MID_PAD) - 6) - ry - hy;
        if (k == sel) pl_ring(PL_Q(x), y, rx + PL_Q(5), 28, ink, 256);
        fl_blob(PL_Q(x), y, rx, ry, c);
        pl_text_c(x, y >> 4, &AF_S, 0, d, pl_ink(c), c);
    }
    pl_sq(0, ((int32_t)PL_MID_H - (int32_t)PL_MID_PAD) - 5, 240, 2, ux_mix(bg, ink, 30));
    sound_name(&trk[sel], nm);
    if (!nm[0]) str_cpy(nm, trk_engp(&trk[sel])->name, sizeof nm);
    text_fit(nm, sizeof nm, nm, &AF_L, 140);
    {
        int32_t e = cv_text_on(10, PL_CAPY(L, 11), &AF_L, nm, ink, bg);
        cv_text_on(e + 8, PL_CAPY(L, 11) + AF_L_CAP_Y + AF_L_CAP_H - AF_M_CAP_H - AF_M_CAP_Y, &AF_M, trk_engp(&trk[sel])->name,
                   ux_mix(bg, ink, 60), bg);
    }
}
#endif /* ! EAR_NOIR */
/* (beta64, the owner: "el resorte se deshace en cada seccion ... hacelo plano y un rulo constante") the spring: one flat
 * curl, a single line looping n times from xa to xb round yc, every loop ry px tall and rx (Q4) wide; inside lo .. hi
 * (0 .. 1000 along it) in c, the rest in o */
static void pl_curl(int32_t xa, int32_t xb, int32_t yc, int32_t n, int32_t ry, int32_t rx, int32_t th, int32_t lo, int32_t hi, uint16_t c, uint16_t o)
{
    int32_t j, m = n * 16, px = 0, py = 0, w = xb - xa;
    pl_sm = 0;
    for (j = 0; j <= m; j++) {
        uint32_t a = (uint32_t)j * 4096u;
        int32_t f = j * 1000 / m, x = PL_Q(xa) + PL_Q(w) * j / m - rx * og_sin(a & 0xFFFFu) / 32768, y = PL_Q(yc) - PL_Q(ry) * og_cos(a & 0xFFFFu) / 32768;
        if (j) pl_seg(px, py, x, y, th, f >= lo && f <= hi ? c : o);
        px = x; py = y;
    }
}
/* the spring of a sample: lo .. hi (0 .. 1000) its part played, in the scene's ink; am px tall */
static void fl_spring(int32_t cx, int32_t half, int32_t yc, int32_t am, uint32_t np, uint32_t n, int32_t lo, int32_t hi,
                      const int32_t *bx, uint32_t nb, int32_t th, uint32_t s, uint16_t bg)
{
    (void)np; (void)bx; (void)nb;
    pl_curl(cx - half, cx + half, yc, (int32_t)n, 10 + am, PL_Q(2 * half) / (int32_t)n * 2 / 5, th / 2, lo, hi, fl_sink(s + 1u), ux_mix(bg, pl_ink(bg), 40));
}
/* a row of beads along y from xa to xb (px), running: way 1 rightwards, -1 left, 2 there and back; the head an arrow */
static void fl_beads(int32_t xa, int32_t xb, int32_t y, int way, uint16_t c)
{
    int32_t i, w = xb - xa, ph = (int32_t)(anim_at / 12u % 12u);
    if (w < 12) w = 12;
    pl_sq(xa, y, w, 1, pl_faint(30));
    if (way == 2) {                                    /* (PING: a ball there and back on the line) */
        int32_t u = (int32_t)(anim_at % 1600u), x = xa + w * (u < 800 ? u : 1600 - u) / 800;
        pl_disc(PL_Q(x), PL_Q(y) + 8, PL_Q(4), c, 256, 0);
        return;
    }
    for (i = 0; i < w; i += 12) {
        int32_t x = way > 0 ? xa + i + ph : xb - i - ph;
        if (x >= xa && x <= xa + w)
            pl_disc(PL_Q(x), PL_Q(y) + 8, 28, c, 256, 0);
    }
    {
        int32_t hx = way > 0 ? xa + w + 2 : xa - 2, d = way > 0 ? 1 : -1;
        int16_t q[6] = {(int16_t)PL_Q(hx + 6 * d), (int16_t)(PL_Q(y) + 8), (int16_t)PL_Q(hx - 2 * d), (int16_t)PL_Q(y - 6),
                        (int16_t)PL_Q(hx - 2 * d), (int16_t)PL_Q(y + 7)};
        pl_poly(q, 3, c, 256);
    }
}
#ifndef EAR_NOIR
/* EDIT SAMPLER (beta40): the picture one strong ink, another each new note; a giant disc of a second ink behind,
 * breathing with the sound; over it the sample as a flat spring, its rings as tall as the sample is loud, gathered in
 * the middle when silent and stretched out across the screen, taller, as it sounds; START and the end two posts; each
 * voice a ball on the spring where it reads, the rings growing round it; under it MODE as beads running its way */
static void pm_sample(void)
{
    const track_t *t = TSEL;
    uint32_t slot = (uint32_t)clamp(t->p[P_E0], 0, 15), mode = (uint32_t)clamp(t->p[P_E3], 0, SM_N - 1), k, nb = 0, last = 0, s;
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    const smp_t *sm = smp_get(slot);
    int32_t st = t->p[P_E1], ln = t->p[P_E2], lo, hi, bx[NVOICE], ex = fl_env(ti), half, am;
    uint16_t bg, ink;
    char b[24];
    const aafont_t *f;
    static const char *const MN[SM_N] = {"ONE", "GATE", "LOOP", "PING", "REV", "SLICE", "BEAT", "CHOP", "FREEZE"};
    lo = st * 1000 / 128;
    hi = lo + (ln + 1) * (1000 - lo) / 128;
    if (sm && sm->fr) {
        fl_peaks(sm, 32);
        for (k = 0; k < NVOICE && t->engine == ENGI_SAMPLE; k++) {   /* where each voice reads */
            const voice_t *v = &t->v[k];
            const ear_v_t *ev = EV(t, v);
            if ((int32_t)(pl_lh[k & 7u] - last) > 0) last = pl_lh[k & 7u];
            if (!v->active || ev->done || ev->slot[0] != slot)
                continue;
            bx[nb++] = (int32_t)((ev->pos[0] >> 16) % sm->fr * 1000u / sm->fr);
        }
    } else
        memset(fl_pk, 0, sizeof fl_pk);
    s = fl_scene(last);
    bg = fl_sink(s);
    ink = pl_ink(bg);
    pl_ground(bg);
    fl_blob(PL_Q(120), PL_Q(62), PL_Q(34 + ex * 70 / 1000), PL_Q(34 + ex * 70 / 1000), fl_sink(s + 2u));
    half = 62 + ex * 50 / 1000;                         /* (silent: gathered; sounding: across the screen) */
    if (last && anim_at - last < 900u)                  /* (beta61: a hit sets it springing, dying out) */
        half += 14 * og_sin(((anim_at - last) * 90u) & 0xFFFFu) / 32768 * (int32_t)(900u - (anim_at - last)) / 900;
    am = 12 + ex * 22 / 1000;
    for (k = 0; k < 2u; k++) {                          /* START and the end: posts */
        int32_t x = 120 - half + 2 * half * (k ? hi : lo) / 1000;
        pl_sq(x - 1, 62 - am - 14, 3, 2 * am + 28, ink);
        pl_disc(PL_Q(x) + 8, PL_Q(62 - am - 14), PL_Q(pl_card[1u + k].hot ? 6 : 4), ink, 256, 0);
    }
    fl_spring(120, half, 62, am, 32, 11, lo, hi, bx, nb, 72, s, bg);
    if (mode == 5u) {                                   /* SLICE: the cuts */
        int32_t ns = ear_x(t, SAMPLE_X, 1), i;
        for (i = 1; i < ns && ns > 1; i++)
            pl_sq(120 - half + 2 * half * (lo + (hi - lo) * i / ns) / 1000, 62 - am - 6, 2, 2 * am + 12, ink);
    }
    for (k = 0; k < nb; k++) {                          /* the voices: balls */
        int32_t x = 120 - half + 2 * half * bx[k] / 1000;
        pl_disc(PL_Q(x), PL_Q(62), PL_Q(10), ink, 256, 0);
        pl_disc(PL_Q(x), PL_Q(62), PL_Q(6), bg, 256, 0);
    }
    fl_beads(120 - half + 2 * half * lo / 1000, 120 - half + 2 * half * hi / 1000, 110, mode == 4u ? -1 : mode == 3u ? 2 : 1, ink);
    if (mode == 2u)                                     /* LOOP: the way back round, a ring */
        pl_ring(PL_Q(120 - half + 2 * half * lo / 1000) - 112, PL_Q(110) + 8, 64, 20, ink, 256);
    str_cpy(b, sm && sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 12);    /* the slot's name, large */
    f = pl_face(b, 120);
    {
        int32_t e = cv_text_on(10, f == &AF_L ? PL_CAPY(L, 11) : PL_CAPY(M, 11), f, b, ink, bg);
        char d[12] = "";
        fmt_cat(d, (int32_t)slot + 1);
        if (sm && sm->fr) { str_cat(d, " \xB7 ", sizeof d); fmt_cat(d, (int32_t)(44 >> sm->sh)); str_cat(d, "K", sizeof d); }
        cv_text_on(e + 6, PL_CAPY(S, 13), &AF_S, d, ink, bg);
    }
    {   /* MODE: a pill on the right */
        int32_t w = text_w(&AF_M, MN[mode]) + 16;
        pl_pill(232 - w, 2, w, 18, ink, bg);
        pl_text_f(232 - w / 2, 11, &AF_M, MN[mode], bg, ink);
    }
}
#endif /* ! EAR_NOIR */
static int trk_any_voice(const track_t *t) { uint32_t k; for (k = 0; k < NVOICE; k++) if (t->v[k].active) return 1; return 0; }
static void fl_wave(const int16_t *lv, uint32_t n, int32_t x0, int32_t x1, int32_t yc, int32_t am, uint32_t lo, uint32_t hi,
                    uint32_t upto, uint16_t c, uint16_t o);
/* (beta51) the night's inks: flat, on black */
#define PL_ORANGE 0xFC43u                               /* #ff8a1f */
static const uint16_t PL_NI[8] = {RM_RED, RM_YEL, RM_PINK, RM_GREEN, RM_SKY, RM_LILAC, PL_ORANGE, RM_CREAM};
#define PL_YT (-(int32_t)PL_MID_PAD)                    /* (a picture's top and bottom rows, its 120-row frame centred) */
#define PL_YB ((int32_t)PL_MID_H - (int32_t)PL_MID_PAD)
#ifndef EAR_NOIR
/* EDIT GRAIN (beta42, the owner: "grain y sampler son practicamente iguales, deberian ser diferentes"): not a spring but
 * a cloud: the sample a strip of bars along the bottom (POS .. REGION in the ink, the rest dim), each grain a big disc
 * rising off it from where it reads as it lives, as big as its window is open and as SIZE (another ink backwards, one
 * faster); idle, three discs breathing over the region; each new note the screen another ink (beta54: back, the owner
 * prefers the balls to beta51's forest of fireflies) */
static void pm_grain(void)
{
    const track_t *t = TSEL;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, k, j, s, nb = 0;
    int32_t pos = clamp(t->p[P_E1], 0, 127), size = clamp(t->p[P_E2], 0, 127);
    int32_t lo = pos * 1000 / 128, hi = lo + ear_x(t, GRAIN_X, 2) * (1000 - lo) / 127 + 20;
    const smp_t *sm = smp_get(grain_slot(t) < SMP_N ? grain_slot(t) : 0u);
    uint16_t bg, ink;
    if (hi > 1000) hi = 1000;
    if (sm && sm->fr && grain_slot(t) < SMP_N) fl_peaks(sm, 72);
    else memset(fl_pk, 0, sizeof fl_pk);
    s = fl_scene(pl_th[ti]) + 3u;
    bg = fl_sink(s);
    ink = pl_ink(bg);
    pl_ground(bg);
    for (k = 0; k < GR_NV && t->engine == ENGI_GRAIN; k++) {
        const voice_t *v = &t->v[k];
        const ear_v_t *ev = EV(t, v);
        uint32_t fr, w, lw = 0xFFFFFFFFu;
        const smp_t *gs;
        if (!v->active)
            continue;
        gs = gr_smp(ev->slot[0]);
        fr = gs ? gs->fr : 0u;
        if (!fr)
            continue;
        w = smp_live_w() % fr;
        for (j = 0; j < GR_N; j++) {
            const grain_t *g = &ear_gr[ti][k][j];
            uint32_t a = (uint32_t)(g->inc < 0 ? -g->inc : g->inc);
            if (g->on && a < lw) lw = a;
        }
        for (j = 0; j < GR_N; j++) {
            const grain_t *g = &ear_gr[ti][k][j];
            uint32_t f = (g->pos >> 16) % fr, inc = (uint32_t)(g->inc < 0 ? -g->inc : g->inc);
            int32_t a = g->len ? (int32_t)((uint32_t)g->age * 256u / g->len) : 0, fx, x, r;
            if (!g->on)
                continue;
            if (a > 256) a = 256;
            nb++;
            fx = ev->slot[0] >= SMP_LIVE ? 1000 - (int32_t)(((w + fr - f) % fr) * 1000u / fr) : (int32_t)(f * 1000u / fr);
            x = 12 + 216 * fx / 1000 + g->pan / 3;
            r = (a < 128 ? a : 256 - a) * PL_Q(10 + size * 30 / 127) / 128 + PL_Q(4);
            fl_blob(PL_Q(x), PL_Q(84 - a * 66 / 256), r, r, g->inc < 0 ? fl_sink(s + 5u) : inc > lw + lw / 2u ? fl_sink(s + 1u) : fl_sink(s + 2u));
        }
    }
    if (!nb)                                            /* (idle: the region breathing) */
        for (k = 0; k < 3u; k++) {
            int32_t ph = (int32_t)((anim_at / 7u + k * 340u) % 1000u), r = 14 + (ph < 500 ? ph : 1000 - ph) * 26 / 500;
            fl_blob(PL_Q(12 + 216 * (lo + (hi - lo) * (int32_t)(1u + k * 2u) / 6) / 1000), PL_Q(70 - ph * 40 / 1000),
                    PL_Q(r), PL_Q(r), fl_sink(s + 1u + k));
        }
    fl_wave(fl_pk, 72, 12, 228, 104, 12, (uint32_t)(72 * lo / 1000), (uint32_t)(72 * hi / 1000 + 1), 72u, ink,
            ux_mix(bg, ink, 35));
}
#endif /* ! EAR_NOIR */
/* a .. b over x0 .. x1, eased as the mock-up's curves */
static int32_t pl_ease(int32_t a, int32_t b, int32_t x, int32_t x0, int32_t x1)
{
    int32_t u;
    if (x1 <= x0) return b;
    u = (x - x0) * 32768 / (x1 - x0);
    u = (int32_t)(32768 - og_cos((uint32_t)u >> 1)) / 2;   /* (1 - cos(pi u)) / 2 */
    return a + (b - a) * u / 32768;
}
#ifndef EAR_NOIR
/* (beta51, the owner's mock "una sola forma") ENV: the envelope one flat shape filling the picture, each stretch the
 * colour of its knob: the attack cream, the decay yellow, the sustain pink, the release sky; a node at each corner
 * (the one turning bigger), the stretches named along the bottom */
static void pm_env(void)
{
    static const char N[4][4] = {"ATK", "DEC", "SUS", "REL"};
    int32_t base = PL_YB - 2, top = PL_YT + 8, x1 = 16 + pl_r(0) * 56 / 1000, x2 = x1 + 18 + pl_r(1) * 56 / 1000,
            ys = base - 4 - pl_r(2) * (base - top - 4) / 1000, x3 = 240 - (16 + pl_r(3) * 66 / 1000), xs[5], k;
    int16_t q[8];
    if (x3 < x2 + 8) x3 = x2 + 8;
    q[0] = 0; q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(x1); q[3] = (int16_t)PL_Q(top);
    q[4] = (int16_t)PL_Q(x1); q[5] = (int16_t)PL_Q(base);
    pl_poly(q, 3, RM_CREAM, 256);
    q[0] = (int16_t)PL_Q(x1); q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(x1); q[3] = (int16_t)PL_Q(top);
    q[4] = (int16_t)PL_Q(x2); q[5] = (int16_t)PL_Q(ys); q[6] = (int16_t)PL_Q(x2); q[7] = (int16_t)PL_Q(base);
    pl_poly(q, 4, RM_YEL, 256);
    pl_sq(x2, ys, x3 - x2, base - ys, RM_PINK);
    q[0] = (int16_t)PL_Q(x3); q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(x3); q[3] = (int16_t)PL_Q(ys);
    q[4] = (int16_t)PL_Q(240); q[5] = (int16_t)PL_Q(base);
    pl_poly(q, 3, RM_SKY, 256);
    xs[0] = 0; xs[1] = x1; xs[2] = x2; xs[3] = x3; xs[4] = 240;
    for (k = 0; k < 4; k++)
        if (xs[k + 1] - xs[k] >= text_w(&AF_M, N[k]) + 8)
            cv_text_on(xs[k] + (k ? 5 : 3), PL_CAPY(M, base - 12), &AF_M, N[k], RM_BLACK, pl_px(xs[k] + (k ? 5 : xs[1] - 4), base - 12));
    pl_disc(PL_Q(x1), PL_Q(top), PL_Q(pl_card[0].hot ? 7 : 4), RM_BLACK, 256, 0);
    pl_disc(PL_Q(x2), PL_Q(ys), PL_Q(pl_card[1].hot || pl_card[2].hot ? 7 : 4), RM_BLACK, 256, 0);
    pl_disc(PL_Q(x3), PL_Q(ys), PL_Q(pl_card[3].hot ? 7 : 4), RM_BLACK, 256, 0);
}
/* (beta54, the owner's mock "pelota en la onda"; the forest of beta51-53 dropped: "prefiero las pelotitas") LFO: the
 * wave a thick stroke of discs in yellow, pink and green, in runs that travel with it, filling the picture's height
 * (DEPTH how tall), a big cream ball riding it; where it goes in a pill */
static void pm_lfo(void)
{
    const track_t *t = TSEL;
    static const char DN[4][7] = {"PITCH", "FILTER", "SHAPE", "AMP"};
    static const uint8_t DP[4] = {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP};
    static const uint16_t TC[3] = {RM_YEL, RM_PINK, RM_GREEN};
    uint32_t span = 0xFFFFFFFFu / 160u, ph0 = t->lfo_ph - 150u * span, k;
    int32_t am = 66, x;
    for (k = 0; k < 4u; k++)
        if (str_eq(pl_card[k].l, "DEPTH") && pl_card[k].r >= 0) am = 16 + pl_card[k].r * 54 / 1000;
    pl_ground(RM_BLACK);
    for (x = -4; x <= 244; x += 8) {                    /* the stroke: discs, a colour a run of two or three */
        uint32_t ph = ph0 + (uint32_t)x * span;
        pl_disc(PL_Q(x), PL_Q(60) - lfo_wave((track_t *)t, ph) * am * 16 / 32768, PL_Q(11), TC[pl_hash(ph >> 27) % 3u], 256, 0);
    }
    pl_disc(PL_Q(150), PL_Q(60) - lfo_wave((track_t *)t, t->lfo_ph) * am * 16 / 32768, PL_Q(22), RM_CREAM, 256, 0);
    for (k = 0; k < 4u; k++)                            /* where it goes: the first destination it has */
        if (t->p[DP[k]]) {
            int32_t w = text_w(&AF_S, DN[k]) + 16;
            pl_pill(232 - w, PL_YT + 6, w, 18, RM_CREAM, pl_px(232 - w, PL_YT + 6));
            pl_text_f(232 - w / 2, PL_YT + 15, &AF_S, DN[k], RM_BLACK, RM_CREAM);
            break;
        }
}
/* (beta55, the owner: "sends puede mejorar") FX SENDS: four balls over the four knobs' columns, each its send's ink
 * and as big as its send, on the night; the track's sound falls into each as drops, as many and as fast as its send and
 * as loud as the track plays; behind each, faint, how big it can get; its name over it */
static void pm_fx(void)
{
    static const uint16_t C[4] = {RM_RED, RM_SKY, RM_LILAC, RM_GREEN};
    static const char N[4][7] = {"DIST", "DELAY", "SPACE", "CHORUS"};
    uint32_t i, k;
    int32_t ex = fl_env(song.sel % NTRK);
    pl_ground(RM_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = 30 + 60 * (int32_t)i, v = pl_r(i), r = 5 + v * 21 / 1000 + ex * v / 1000 * 4 / 1000, yb = 92, n = 2 + v / 90;
        pl_disc(PL_Q(x) + 8, PL_Q(yb), PL_Q(27), ux_mix(RM_BLACK, C[i], 22), 256, 0);   /* (how big it can get) */
        for (k = 0; k < (uint32_t)n && v; k++) {        /* the drops falling into it */
            int32_t y = PL_YT + 24 + (int32_t)((anim_at * (uint32_t)(4 + v / 50) / 100u + k * 211u) % (uint32_t)(yb - PL_YT - 24));
            pl_disc(PL_Q(x + (int32_t)(pl_hash(k * 13u + i) % 13u) - 6), PL_Q(y), PL_Q(3), C[i], 256, 0);
        }
        pl_disc(PL_Q(x) + 8, PL_Q(yb), PL_Q(r), C[i], 256, 0);
        if (pl_card[i].hot) pl_ring(PL_Q(x) + 8, PL_Q(yb), PL_Q(31), 24, RM_CREAM, 256);
        pl_text_c(x, PL_YT + 11, &AF_S, 0, N[i], pl_card[i].hot ? RM_CREAM : C[i], RM_BLACK);
    }
}
#endif /* ! EAR_NOIR */
/* (beta56, the owner: "el step sequencer que sea tipo piano roll con todos los canales visibles") SEQ STEP (a drum
 * track): the kit as a grid, a row a sound (its name at the left, the lane KNOB 2 picked lighter), the sixteen steps
 * across; each hit a ball in its sound's ink, an accent bigger and ringed, a chance lighter; the step playing a light
 * band, the cursor's marked at the top and the bottom; past LEN dark */
/* (beta60, the owner: "el modo seleccion del secuenciador no muestra la seleccion") the steps selected (SEQ EDIT's START
 * END, or step keys held): a sky band behind them, a sky bar over and under them; 0 none, else 1 << 16 | first | last << 8 */
static int seq_sel(const track_t *t, uint32_t *lo, uint32_t *n, uint32_t len);
static uint32_t pl_sel(const track_t *t, uint32_t len)
{
    uint32_t a, n;
    return seq_sel(t, &a, &n, len) ? 1u << 16 | a | (a + n - 1u) << 8 : 0u;
}
static void pl_sel_col(uint32_t sv, uint32_t st, int32_t x, int32_t w, int32_t y, int32_t h)
{
    if (!sv || st < (sv & 255u) || st > (sv >> 8 & 255u)) return;
    pl_sq(x, y, w, h, ux_mix(RM_BLACK, RM_SKY, 30));
    pl_sq(x, PL_YT, w, 4, RM_SKY);
    pl_sq(x, PL_YB - 4, w, 4, RM_SKY);
}
#ifndef EAR_NOIR
static void pm_step(void)
{
    const track_t *t = TSEL;
    uint32_t i, l, base = (uint32_t)ui.bank * 16u, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pl = song.playing ? seq_src(t, t->seq_idx) : 0xFFFFu;
    int32_t rh = (PL_YB - PL_YT - 8) / NLANE, gy = PL_YT + 4 + (PL_YB - PL_YT - 8 - rh * NLANE) / 2, gx = 46, cw = 12;
    uint32_t sv = pl_sel(t, len);
    pl_ground(RM_BLACK);
    for (l = 0; l < NLANE; l++) {                       /* the rows, the names */
        int32_t y = gy + (int32_t)l * rh;
        int sel = l == ui.lane % NLANE;
        pl_sq(0, y, 240, rh - 1, ux_mix(RM_BLACK, RM_CREAM, sel ? 20 : l & 1u ? 7 : 11));
        cv_text_on(4, PL_CAPY(S, y + rh / 2), &AF_S, N_DL_LANE[l], sel ? RM_CREAM : PL_NI[l], pl_px(4, y + 2));
    }
    for (i = 0; i < 16u; i++) {                         /* the columns: playing, past LEN, the cursor, the beats */
        int32_t x = gx + (int32_t)i * cw;
        pl_sel_col(sv, base + i, x, cw, gy, rh * NLANE - 1);
        if (base + i == pl) pl_sq(x, gy, cw, rh * NLANE - 1, ux_mix(RM_BLACK, RM_CREAM, 34));
        if (base + i >= len) pl_sq(x, gy, cw, rh * NLANE - 1, RM_BLACK);
        if (!(i & 3u)) pl_sq(x, gy, 1, rh * NLANE - 1, RM_BLACK);
        if (base + i == ui.cursor) { pl_sq(x + 1, PL_YT, cw - 2, 3, RM_CREAM); pl_sq(x + 1, PL_YB - 3, cw - 2, 3, RM_CREAM); }
    }
    for (i = 0; i < 16u && base + i < len; i++) {       /* the hits */
        const step_t *st = &t->step[(base + i) % NSTEP];
        uint32_t m = step_lanes_of(t, st), ac = step_accents_of(t, st);
        int32_t x = gx + (int32_t)i * cw + cw / 2;
        for (l = 0; l < NLANE; l++) {
            int32_t y = gy + (int32_t)l * rh + rh / 2;
            uint16_t c = PL_NI[l];
            if (!((m >> l) & 1u)) { pl_disc(PL_Q(x), PL_Q(y), 14, ux_mix(RM_BLACK, RM_CREAM, 22), 256, 0); continue; }
            if (st->probability && st->probability < 100u) c = ux_mix(RM_BLACK, c, 50);
            if ((ac >> l) & 1u) pl_ring(PL_Q(x), PL_Q(y), PL_Q(6) + 4, 20, RM_CREAM, 256);
            pl_disc(PL_Q(x), PL_Q(y), PL_Q((ac >> l) & 1u ? 5 : 4), c, 256, 0);
        }
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* GLO MIX: six slanted bars, one a track, overprinted where they lean on each other, as tall as its level; a ball with
 * its number at the top (the one chosen black) */
#ifndef EAR_NOIR
static void pm_mix(void)
{
    uint32_t k, sel = song.sel % NTRK;
    for (k = 0; k < NTRK; k++) {
        int32_t x = 22 + (int32_t)k * 36, l = (int32_t)trk_level(k), y = 108 - l * 88 / 127;
        int16_t q[8];
        q[0] = (int16_t)PL_Q(x - 12); q[1] = (int16_t)PL_Q(116); q[2] = (int16_t)PL_Q(x + 16); q[3] = (int16_t)PL_Q(116);
        q[4] = (int16_t)PL_Q(x + 30); q[5] = (int16_t)PL_Q(y); q[6] = (int16_t)PL_Q(x + 2); q[7] = (int16_t)PL_Q(y);
        pl_poly(q, 4, trk[k].p[P_MUTE] ? pl_faint(22) : TRK_COL[k], 256);
    }
    for (k = 0; k < NTRK; k++) {
        int32_t x = 22 + (int32_t)k * 36 + 16, y = 112 - (int32_t)trk_level(k) * 90 / 127;
        uint16_t bc = k == sel ? RM_BLACK : trk[k].p[P_MUTE] ? pl_faint(30) : TRK_COL[k];
        char d[2] = {(char)('1' + k), 0};
        pl_disc(PL_Q(x), PL_Q(y - 2), PL_Q(10), bc, 256, 0);
        pl_text_c(x, y - 2, &AF_S, 0, d, pl_ink(bc), bc);
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* a value's row: its name at the left, the value at the right, under them a pill that fills to it with the knob's ball
 * at its end (an enumeration: the value in a pill of the knob's colour) */
static void pl_row(uint32_t c, int32_t x0, int32_t x1, int32_t y)
{
    const char *l = pl_card[c].l, *v = pl_card[c].v;
    uint16_t bc = pl_ball(c), lc = pl_card[c].hot ? T_TEXT : pl_faint(70);
    char b[16];
    int32_t w = x1 - x0;
    if (!l[0] && !v[0]) return;
    text_fit(b, sizeof b, l, &AF_S, w / 2);
    cv_text_on(x0, PL_CAPY(S, y + 9), &AF_S, b, lc, T_BG);
    text_fit(b, sizeof b, v[0] ? v : "OCT+", &AF_M, w / 2);
    if (pl_card[c].r >= 0 && v[0]) {
        int32_t fx = 10 + pl_card[c].r * (w - 10) / 1000;
        cv_text_r(x1, PL_CAPY(M, y + 9), &AF_M, b, T_TEXT, T_BG);
        int16_t q[8];
        q[0] = (int16_t)PL_Q(x0 + 2); q[1] = (int16_t)PL_Q(y + 19); q[2] = (int16_t)PL_Q(x0 + w + 2); q[3] = (int16_t)PL_Q(y + 19);
        q[4] = (int16_t)PL_Q(x0 + w - 2); q[5] = (int16_t)PL_Q(y + 27); q[6] = (int16_t)PL_Q(x0 - 2); q[7] = (int16_t)PL_Q(y + 27);
        pl_poly(q, 4, pl_faint(14), 256);              /* (its track, a slanted bar) */
        q[2] = (int16_t)PL_Q(x0 + fx + 2); q[4] = (int16_t)PL_Q(x0 + fx - 2);
        pl_poly(q, 4, bc, 256);                         /* (the value, overprinted on it) */
        pl_disc(PL_Q(x0 + fx - 5) + 8, PL_Q(y + 23), PL_Q(7), bc, 256, 0);
    } else {
        int32_t tw = text_w(&AF_M, b) + 16;
        pl_pill(x1 - tw, y, tw, 19, bc, T_BG);
        pl_text_c(x1 - tw / 2, y + 9, &AF_M, 1, b, pl_ink(bc), bc);
    }
}
#ifndef EAR_NOIR
static void pm_rows(void)
{
    uint32_t c;
    for (c = 0; c < 4u; c++) pl_row(c, 12, 228, 12 - (int32_t)PL_MID_PAD + 42 * (int32_t)c);   /* (beta50: the 174 rows) */
}
#endif /* ! EAR_NOIR */
#ifndef EAR_NOIR
/* GLO GLOBAL: the tempo a big ball that bounces on the beat, its number inside; SWING, CLOCK, TUNE as rows beside it */
static void pm_tempo(void)
{
    uint32_t c;
    int32_t bpm = song.g[G_BPM] > 0 ? song.g[G_BPM] : 120, ph = (int32_t)((fm1_ms * (uint32_t)bpm / 60u) % 1000u), up = 0;
    char b[8];
    uint16_t bc = pl_ball(0);
    if (song.playing) up = (int32_t)(og_sin((uint32_t)(ph * 32768 / 1000)) * 16 / 32768);   /* (half a sine a beat) */
    if (up < 0) up = -up;
    pl_oval(PL_Q(58), PL_Q(118), PL_Q(30 - up / 2), PL_Q(4), pl_faint(18), 256);   /* its shadow */
    pl_disc(PL_Q(58 - 4 - up / 3), PL_Q(68 - up - 3), PL_Q(38), RM_SKY, 256, 3);   /* (its inks out of register) */
    pl_disc(PL_Q(58 + 4 + up / 3), PL_Q(68 - up + 3), PL_Q(38), RM_PINK, 256, 3);
    pl_disc(PL_Q(58), PL_Q(68 - up), PL_Q(34), bc, 256, 3);
    fmt_int(b, bpm);
    cv_text_on(58 + ink_in(&AF_V, b, 0), 68 - up - AF_V_CAP_H / 2 - AF_V_CAP_Y, &AF_V, b, pl_ink(bc), pl_px(58, 68 - up));
    pl_text_c(58, 68 - up + 20, &AF_S, 0, "BPM", pl_ink(bc), pl_px(58, 68 - up + 20));
    for (c = 1; c < 4u; c++) pl_row(c, 112, 228, 14 - (int32_t)PL_MID_PAD + 50 * ((int32_t)c - 1));
}
#endif /* ! EAR_NOIR */
/* SAVE PROJECTS: the eight projects as balls over the knobs' columns, full where they hold music (their parts A-D the
 * four dots under them), the one open ringed, the one picked with dashes */
#ifndef EAR_NOIR
C2_FN static void pm_lib(void)   /* (beta60, the owner: "estas paginas estan muy simples y aburridas") */
{
    uint32_t i, j, pk = song_save_target % NSONG;
    char nm[16];
    for (i = 0; i < NSONG; i++) {                       /* each project a ball, its parts as balls round it */
        int cur = i == song_cur && !song_draft, pick = i == pk;
        uint32_t m = cur ? (uint32_t)(graph_project_used(0) | graph_project_used(1) << 1 | graph_project_used(2) << 2 | graph_project_used(3) << 3) :
                           lib.mask[i] & 15u;
        int32_t s16 = og_sin((anim_at * (pick ? 9u : 3u) + i * 9000u) & 0xFFFFu), x = 30 + 60 * (int32_t)(i % 4u),
                y = 14 + 56 * (int32_t)(i / 4u) - (pick ? (s16 < 0 ? -s16 : s16) * 10 / 32768 : m ? s16 * 2 / 32768 : 0);
        uint16_t c = cur ? T_TEXT : m ? (TRK_COL[i % 6u] == T_BG ? RM_COBALT : TRK_COL[i % 6u]) : pl_faint(18);
        char d[3];
        fmt_int(d, (int32_t)i + 1);
        if (m || cur)
            for (j = 0; j < 4u; j++) {                  /* the parts: full the ones kept, orbiting */
                uint32_t an = anim_at * (pick ? 40u : 12u) + j * 16384u + i * 5000u;
                int32_t px = x + 25 * og_cos(an & 0xFFFFu) / 32768, py = y + 19 * og_sin(an & 0xFFFFu) / 32768;
                pl_disc(PL_Q(px) + 8, PL_Q(py), PL_Q((m >> j) & 1u ? 5 : 3), (m >> j) & 1u ? PL_NI[j] : pl_faint(30), 256, 0);
            }
        pl_disc(PL_Q(x) + 8, PL_Q(y), PL_Q(m || cur ? 17 : 11), c, 256, 0);
        if (pick) pl_dashes(PL_Q(x) + 8, PL_Q(y), PL_Q(m || cur ? 31 : 17));
        pl_text_c(x, y, &AF_M, 1, d, cur ? T_BG : m ? pl_ink(c) : pl_faint(55), c);
    }
    if (pk == song_cur && !song_draft) project_cur_name(nm);   /* the one picked: its name, large */
    else str_cpy(nm, lib.name[pk], sizeof nm);
    if (!nm[0]) str_cpy(nm, pk == song_cur || lib.mask[pk] ? pl_tr("SIN NOMBRE", "NO NAME") : pl_tr("VACIO", "EMPTY"), sizeof nm);
    {
        char w[24];
        uint32_t a = 0, b = 0;
        for (; nm[a] && b < 22u; a++) { w[b++] = nm[a]; if (nm[a] == ' ') w[b++] = ' '; }   /* (AF_L's space is thin) */
        w[b] = 0;
        pl_text_f(120, 132, pl_face(w, 220), w, T_TEXT, pl_px(120, 132));
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* SAVE PART SLOTS: the project's four parts as big balls (the one picked dashed, the one playing bouncing), its arrange
 * under them as pills, a part's colour each, as long as its bars */
#ifndef EAR_NOIR
C2_FN static void pm_parts(void)   /* (beta60) the parts as balls, the arrange a train of balls, the row playing hopped on */
{
    uint32_t i, sel = ((uint32_t)song.g[G_SLOT] - 1u) & 3u, n = chain_config.count;
    int32_t x = 8, y = 92, hop = og_sin((anim_at * 8u) & 0xFFFFu);
    hop = (hop < 0 ? -hop : hop) * 12 / 32768;
    for (i = 0; i < 4u; i++) {
        int used = graph_project_used(i), on = live.cur == (int8_t)i && song.playing;
        int32_t cx = 30 + 60 * (int32_t)i, cy = 22 - (on ? hop : 0);
        uint16_t c = used ? (TRK_COL[i] == T_BG ? RM_COBALT : TRK_COL[i]) : pl_faint(18);
        char l[2] = {(char)('A' + i), 0};
        pl_disc(PL_Q(cx) + 8, PL_Q(cy), PL_Q(used ? 22 : 15), c, 256, 0);
        if (i == sel) pl_dashes(PL_Q(cx) + 8, PL_Q(cy), PL_Q(used ? 29 : 21));
        cv_text_on(cx + ink_in(&AF_V, l, 0), cy - AF_V_CAP_H / 2 - AF_V_CAP_Y, &AF_V, l, used ? pl_ink(c) : pl_faint(55), c);
    }
    pl_sq(0, y - 1, 240, 3, pl_faint(30));             /* the arrange: a ball a row, as big as its bars */
    if (!n) {
        for (i = 0; i < 12u; i++) pl_disc(PL_Q(14 + 19 * (int32_t)i), PL_Q(y), PL_Q(4), pl_faint(35), 256, 0);
        pl_text_c(120, 126, &AF_S, 0, pl_tr("ROW: AGREGA FILAS", "ROW: ADD ROWS"), pl_faint(60), pl_px(120, 126));
        return;
    }
    for (i = 0; i < n && i < CHAIN_ROWS; i++) {
        const chain_row_t *r = &chain_config.row[i];
        int32_t rr = 6 + (int32_t)r->bars * 2;
        char b[2] = {(char)('A' + (r->slot & 3u)), 0};
        uint16_t c = graph_project_used(r->slot & 3u) ? (TRK_COL[r->slot & 3u] == T_BG ? RM_COBALT : TRK_COL[r->slot & 3u]) : pl_faint(30);
        if (rr > 16) rr = 16;
        if (x + 2 * rr > 236) { if (y > 92) break; x = 8; y = 132; pl_sq(0, y - 1, 240, 3, pl_faint(30)); }
        pl_disc(PL_Q(x + rr), PL_Q(y), PL_Q(rr), c, 256, 0);
        if (rr >= 9) pl_text_c(x + rr, y, &AF_S, 0, b, pl_ink(c), c);
        if (chain.running && chain.row == i) {
            pl_ring(PL_Q(x + rr), PL_Q(y), PL_Q(rr + 3), 24, RM_CREAM, 256);
            pl_disc(PL_Q(x + rr), PL_Q(y - rr - 8 - hop), PL_Q(6), RM_CREAM, 256, 0);
        }
        x += 2 * rr + 4;
    }
}
/* (beta118, FM V10.9.23) ARRANGE's grid: 8 bars across, the rows' parts on top, T1..T6 pills in the track's colour (the
 * part's letter, A strongest .. ALL faintest), a silent cell a ring; the cursor's cell ringed, the bar playing a line;
 * the scenes a dot; REC a red foot */
C2_FN static void pm_arr(void)
{
    static const uint8_t PCT[5] = {100, 78, 56, 40, 28};
    uint32_t w0 = ar_win(), n = chain_config.count, tot = ar_total(), pb = ar_play(), i, k;
    int32_t x, y;
    char b[8];
    pl_ground(T_BG);
    for (i = 0; i < 8u; i++) {                          /* the strip */
        uint32_t bb = w0 + i, off, r = ar_row(bb, &off);
        x = 24 + 27 * (int32_t)i;
        if (r < n) {
            uint32_t s = chain_config.row[r].slot % (PART_ALL + 1u);
            pl_sq(x, 14, off + 1u < chain_config.row[r].bars && i < 7u ? 27 : 25, 3, r == ui.song_row ? T_TEXT : pl_faint(35));
            if (off == 0u || i == 0u) {
                str_cpy(b, str_nth(PART_NAME, s), sizeof b);
                if (chain_config.row[r].bars - off < 2u) b[1] = 0;
                cv_text_on(x + 1, PL_CAPY(S, 6), &AF_S, b, r == ui.song_row ? T_TEXT : pl_faint(60), T_BG);
            }
        } else if (bb == tot && n < CHAIN_ROWS)
            cv_text_on(x + 8, PL_CAPY(S, 6), &AF_S, "+", ui.song_row == n ? T_TEXT : pl_faint(45), T_BG);
    }
    for (k = 0; k < NTRK; k++) {
        uint16_t tc = TRK_COL[k] == T_BG ? RM_COBALT : TRK_COL[k];
        y = 22 + 15 * (int32_t)k;
        b[0] = (char)('1' + k); b[1] = 0;
        cv_text_on(6, PL_CAPY(S, y + 6), &AF_S, b, ar_k == k + 1u ? T_TEXT : pl_faint(45), T_BG);
        for (i = 0; i < 8u; i++) {
            int c = ar_cv(k, w0 + i);
            x = 24 + 27 * (int32_t)i;
            if (w0 + i == ar_bar && ar_k == k + 1u) {   /* (the cursor's cell ringed) */
                cv_rrect(x - 2, y - 2, 29, 17, 7, T_TEXT, T_BG);
                cv_rrect(x - 1, y - 1, 27, 15, 6, T_BG, T_TEXT);
            }
            if (c < 0) continue;
            if (c == (int)PART_ALL + 1) pl_ring(PL_Q(x + 12), PL_Q(y + 6), PL_Q(4), 24, pl_faint(35), 256);
            else {
                uint16_t col = ux_mix(T_BG, tc, PCT[(uint32_t)c & 7u]);
                cv_rrect(x, y, 25, 13, 5, col, T_BG);
                str_cpy(b, str_nth(PART_NAME, (uint32_t)c & 7u), sizeof b); b[1] = 0;
                cv_text_on(x + 8, PL_CAPY(S, y + 6), &AF_S, b, pl_ink(col), col);
                if (c & 8) pl_sq(x + 19, y + 2, 3, 3, pl_ink(col));   /* (a variation) */
            }
        }
    }
    y = 113;
    for (i = 0; i < 8u; i++) {
        uint32_t off, r = ar_row(w0 + i, &off);
        if (r < n && !off && song_idx.scene[song_cur][r].on) pl_disc(PL_Q(24 + 27 * (int32_t)i + 4), PL_Q(y), PL_Q(3), T_ACCENT, 256, 0);
        if (w0 + i == ar_bar && (ar_k == 0u || ar_k == 7u)) pl_sq(24 + 27 * (int32_t)i, ar_k ? 118 : 18, 25, 2, T_TEXT);
    }
    if (pb != (uint32_t)-1 && pb >= w0 && pb < w0 + 8u)
        pl_sq(22 + 27 * (int32_t)(pb - w0), 12, 2, 106, RM_CREAM);
    if (ar_rec) {
        str_cpy(b, "REC ", sizeof b);
        b[4] = ar_part >= 0 ? (char)('A' + ar_part) : '-'; b[5] = 0;
        cv_rrect(150, 0, 90, 12, 5, T_REC, T_BG);
        cv_text_on(170, PL_CAPY(S, 6), &AF_S, b, T_INK, T_REC);
    }
    if (!n && !ar_rec) pl_text_c(120, 66, &AF_S, 0, pl_tr("F3-C4: PINTA LA PARTE", "F3-C4: PAINT THE PART"), pl_faint(60), T_BG);
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* SAVE PRESETS (the user's): the slot picked, its name large; the 32 slots as dots, full where one is kept */
#ifndef EAR_NOIR
static void pm_user(void)
{
    uint32_t k;
    char b[16], nm[13];
    up_slot_label(b, ui.uslot);
    cv_text_on(12, PL_CAPY(S, 10), &AF_S, b, pl_faint(60), T_BG);
    if (up_used(ui.uslot)) up_name(ui.uslot, nm); else str_cpy(nm, "EMPTY", sizeof nm);
    cv_text_on(12, PL_CAPY(M, 28), &AF_M, nm, up_used(ui.uslot) ? T_TEXT : pl_faint(45), T_BG);
    for (k = 0; k < UP_SLOTS; k++) {
        int32_t x = 24 + (int32_t)(k & 7u) * 55 / 2, y = 54 + (int32_t)(k >> 3) * 20;
        int used = up_used(k), sel = k == ui.uslot;
        if (sel) pl_disc(PL_Q(x), PL_Q(y), PL_Q(10), T_ACCENT, 256, 0);
        if (used) pl_disc(PL_Q(x), PL_Q(y), PL_Q(7), sel ? pl_ink(T_ACCENT) : T_TEXT, 256, 0);
        else pl_ring(PL_Q(x), PL_Q(y), PL_Q(6), 32, sel ? pl_ink(T_ACCENT) : pl_faint(40), 256);
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* SAVE LIBRARY: the sounds as pills, the one playing filled */
static void pm_presets(void)
{
    uint32_t total, cur = preset_pos(&total), i, first, k, e;
#ifdef EAR_LED                                          /* (LED: five rows, the one playing white, another engine's its name) */
    pl_ground(LED_0);
    if (!total) { led_text(0, 0, "NO PRESETS", LED_M, LED_0, 1); return; }
    first = cur < 1u ? 0u : cur - 1u;                   /* (beta106: four rows 30 apart, the others dimmer; five 24 apart ran
                                                         * together) */
    if (total > 4u && first + 4u > total) first = total - 4u;
    for (i = first; i < total && i < first + 4u; i++) {
        int32_t y = (int32_t)(i - first) * 30 + 3;
        char nm[13], rt[8];
        uint16_t c = i == cur ? LED_W : 0x2104u;
        e = preset_at(i, &k);
        if (e == NENGINES) up_name(k, nm); else str_cpy(nm, ENGINES[e]->presets[k].name, sizeof nm);
        rt[0] = 0;
        if (e != NENGINES && e != TSEL->eng_req) { str_cpy(rt, ENGINES[e]->name, sizeof rt); if (str_len(rt) > 3u) rt[3] = 0; }
        if (str_len(nm) > (rt[0] ? 9u : 13u)) nm[rt[0] ? 9u : 13u] = 0;
        led_text(0, y, nm, c, LED_0, 1);
        if (rt[0]) led_text(240 - led_w(rt, 1), y, rt, i == cur ? LED_W : LED_D, LED_0, 1);
    }
    return;
#endif
    if (!total) { pl_text_c(120, 64, &AF_M, 1, "NO PRESETS", pl_faint(50), T_BG); return; }
    first = cur < 3u ? 0u : cur - 3u;                   /* (beta50: seven, the 174 rows) */
    if (total > 7u && first + 7u > total) first = total - 7u;
    for (i = first; i < total && i < first + 7u; i++) {
        int32_t y = 3 - (int32_t)PL_MID_PAD + (int32_t)(i - first) * 24;
        int sel = i == cur;
        char nm[13];
        e = preset_at(i, &k);
        if (e == NENGINES) up_name(k, nm); else str_cpy(nm, ENGINES[e]->presets[k].name, sizeof nm);
        if (sel) pl_pill(8, y, 224, 22, T_TEXT, T_BG);
        cv_text_on(20, PL_CAPY(M, y + 11), &AF_M, nm, sel ? T_BG : pl_faint(65), sel ? T_TEXT : T_BG);
        if (e != NENGINES && e != TSEL->eng_req)
            cv_text_r(220, PL_CAPY(S, y + 11), &AF_S, ENGINES[e]->name, sel ? T_BG : pl_faint(45), sel ? T_TEXT : T_BG);
    }
}
/* SCL KEY: an octave as balls, the white keys below, the black above between them; the scale's notes full (their name
 * in them), ROOT larger in the theme's colour, the rest a faint ring; the last note played a ring of dashes; the key's
 * name on top */
#ifndef EAR_NOIR
static void pm_scale(void)
{
    static const uint8_t WK[7] = {0, 2, 4, 5, 7, 9, 11}, BK[5] = {1, 3, 6, 8, 10}, BX[5] = {0, 1, 3, 4, 5};
    const track_t *t = TSEL;
    uint32_t mask = scale_mask(t) & 0xFFFu, rt = (uint32_t)clamp(t->p[P_ROOT], 0, 11), i;
    const char *u = "";
    char b[32];
    str_cpy(b, NOTE_NM(rt), 4);
    str_cat(b, " ", 2);
    if (bt_hw_seg()) str_cat(b, SCL_LONG[(uint32_t)t->p[P_SCALE] % NELEM(SCL_LONG)], 30 - str_len(b));
    else param_format(&TP[P_SCALE], t->p[P_SCALE], b + str_len(b), &u);
    text_fit(b, sizeof b, b, &AF_M, 216);
    cv_text_on(12, PL_CAPY(M, 10), &AF_M, b, T_TEXT, T_BG);
    for (i = 0; i < 12u; i++) {
        uint32_t k, n = i, in, root;
        int32_t x, y, r;
        uint16_t c;
        if (i < 7u) { n = WK[i]; x = 25 + (int32_t)i * 32; y = 100; r = 15; }
        else { k = i - 7u; n = BK[k]; x = 41 + (int32_t)BX[k] * 32; y = 60; r = 13; }
        in = (mask >> ((n + 12u - rt) % 12u)) & 1u;
        root = n == rt;
        if (root) r += 3;
        c = root ? T_THEME : T_TEXT;
        if (in) pl_disc(PL_Q(x), PL_Q(y), PL_Q(r), c, 256, 0);
        else pl_ring(PL_Q(x), PL_Q(y), PL_Q(r - 2), 32, pl_faint(35), 256);
        if (last_note % 12u == n) pl_dashes(PL_Q(x), PL_Q(y), PL_Q(r + 5));
        if (in) pl_text_c(x, y, &AF_S, 0, NOTE_NM(n), pl_ink(c), c);
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* SCL PROG: the progression's chords as balls in a row, each its name and degree, the one playing dark and lifted;
 * under them where the progression is, a pill filling */
#ifndef EAR_NOIR
static void pm_harm(void)
{
    static const uint16_t HC[4] = {RM_YEL, RM_PINK, RM_CREAM, RM_SKY};
    const track_t *t = trk;
    uint32_t i, m, np = 0, off = !song.g[G_HPROG] || !hm_n, n = off ? 4u : hm_n, now = song.playing && !off ? hm_now() : 9u;
    uint8_t pc[12];
    char b[8];
    while (t < trk + trk_live - 1 && drum_track(t)) t++;
    m = scale_mask(t);
    if (__builtin_popcount(m & 0xFFFu) != 7) m = 0xAB5u;
    for (i = 0; i < 12u; i++) if ((m >> i) & 1u) pc[np++] = (uint8_t)i;
    for (i = 0; i < n; i++) {
        int32_t x = 120 + ((int32_t)i * 2 - (int32_t)n + 1) * 28, y = i == now ? 48 : 56;
        uint32_t d = off ? i : (uint32_t)hm_dg_at(i) % 7u;
        uint16_t c = off ? pl_faint(20) : i == now ? T_TEXT : HC[i & 3u];
        pl_disc(PL_Q(x), PL_Q(y), PL_Q(32), c, 256, 3);
        if (off) str_cpy(b, "-", 2); else chord_nm(b, pc, d, (uint32_t)t->p[P_ROOT]);
        pl_text_c(x, y - 4, &AF_M, 1, b, pl_ink(c), pl_px(x, y - 4));
        if (!off) pl_text_c(x, y + 12, &AF_S, 0, RN7[d], pl_ink(c), pl_px(x, y + 12));
    }
    pl_pill(16, 100, 208, 8, pl_faint(18), T_BG);
    if (now < n) pl_pill(16, 100, 208 * (int32_t)(now + 1u) / (int32_t)n, 8, T_THEME, pl_faint(18));
    if (off) pl_text_c(120, 116, &AF_S, 0, "PROG OFF", pl_faint(60), T_BG);
}
#endif /* ! EAR_NOIR */
/* SCL SCENE: a row a track, its ball, its role (KEEP faint), the track picked in a pill */
#ifndef EAR_NOIR
static void pm_scene(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        int32_t y = 12 + (int32_t)i * 21;
        uint32_t r = drum_track(t) && scn_role[i] != SC_DRUM ? SC_KEEP : scn_role[i];
        const char *rn = scn_on == 8u ? "PRESS" : scn_on >= 2u && i == scn_on - 2u ? "LEADS" : drum_track(t) && r == SC_KEEP ? "KIT" : SC_ROLE[r];
        uint16_t c = i < trk_live ? TRK_COL[i] : pl_faint(20), ink = r == SC_KEEP ? pl_faint(50) : T_TEXT, bg = T_BG;
        char d[2] = {(char)('1' + i), 0};
        if (i == sc_trk) { pl_pill(30, y - 10, 150, 20, T_TEXT, T_BG); bg = T_TEXT; ink = T_BG; }
        pl_disc(PL_Q(16), PL_Q(y), PL_Q(9), c, 256, 0);
        if (c == T_BG) pl_ring(PL_Q(16), PL_Q(y), PL_Q(9), 24, T_TEXT, 256);
        pl_text_c(16, y, &AF_S, 0, d, c == T_BG ? T_TEXT : RM_BLACK, c);
        cv_text_on(42, PL_CAPY(M, y), &AF_M, rn, ink, bg);
    }
    pl_text_c(208, 40, &AF_S, 0, scn_on ? "ON" : "OFF", scn_on ? T_THEME : pl_faint(50), T_BG);
}
#endif /* ! EAR_NOIR */
/* (beta51, the owner's mock "vista previa") SEQ GEN: what will sound, six rows, a track each, its sixteen steps in its
 * colour; the step playing lighter; a throw shakes it a moment */
#ifndef EAR_NOIR
static void pm_gen(void)
{
    uint32_t i, r, sh = gn_t0 && fm1_ms - gn_t0 < 360u ? 360u - (fm1_ms - gn_t0) : 0u;
    int32_t rh = (PL_YB - PL_YT) / 6;
    pl_ground(RM_BLACK);
    for (r = 0; r < NTRK; r++) {
        const track_t *t = &trk[r];
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pl = song.playing ? seq_src(t, t->seq_idx) % 16u : 99u;
        int me = r == song.sel % NTRK;                  /* (beta60: the track thrown; the others faint) */
        int32_t y = PL_YT + (int32_t)r * rh + 1, dx = sh && me ? (int32_t)(og_sin(fm1_ms * 900u + r * 9000u) * (int32_t)sh / 32768 / 60) : 0;
        uint16_t c = TRK_COL[r] == RM_BLACK ? RM_CREAM : TRK_COL[r];
        if (!me) c = ux_mix(RM_BLACK, c, 40);
        for (i = 0; i < 16u; i++) {
            const step_t *s = &t->step[i % len];
            int on = r < trk_live && s->time == ST_NOTE && (s->n || s->hit);
            pl_sq((int32_t)i * 15 + 1 + dx, y, 14, rh - 1, on ? c : ux_mix(RM_BLACK, RM_CREAM, i == pl ? 30 : (i & 3u) ? 12 : 17));
        }
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* (beta119) RADIO's sixteen pads, a cell each: the one playing lit, a caught one mid, an empty one dim; the one shown
 * (CAPTURE's PAD) underlined */
static void rd_strip(int32_t y, uint16_t on, uint16_t ok, uint16_t off)
{
    const rdx_t *R = rd_xc(song.sel % NTRK);
    uint32_t k, sh = (uint32_t)clamp(ear_x(TSEL, RADIO_X, RX_PAD), 1, 16) - 1u;
    for (k = 0; k < 16u; k++)                           /* (the one shown taller) */
        pl_sq(6 + (int32_t)k * 15, y, 12, k == sh ? 14 : 9, R->pon == k + 1u ? on : rd_pad[k].ok ? ok : off);
}
/* (beta119) RADIO's line on top: what the keys do now */
static void rd_hint(char *h, uint32_t n, uint32_t tg)
{
    const rdx_t *R = rd_xc(song.sel % NTRK);
    (void)R; (void)tg;
    str_cpy(h, clamp(TSEL->p[P_E3], 0, 3) == RK_PADS ? "PADS: WHITE KEYS" : "OCT+ & KEY: PAD", n);
}
#ifndef EAR_NOIR
/* RADIO (JIANT EAR Color): the station as six balls of the tracks' colours, as big as they are loud, shaken and faded as
 * far as it is from the station (the hiss); under them the band, a mark every station, the red needle in the middle, the
 * frequency and the style heard */
static void pm_radio(void)
{
    const rdx_t *R = rd_xc(song.sel % NTRK);
    int32_t d = R->d, s = (d + 5) / 10, hs = R->hs, lo = 0, i, f;
    int32_t yb = PL_YB - 40;
    char b[16];
    pl_ground(RM_BLACK);
    for (i = 0; i < (int32_t)NTRK; i++) {
        uint32_t h = pl_hash((uint32_t)i * 977u + fm1_ms / 90u);
        int32_t mu = trk[i].p[P_MUTE] != 0, sh = (hs + lo) / 25, hy = 0, sq = 0, r;
        int32_t x = 20 + 40 * i + (int32_t)(h % 9u) * sh / 8 - sh / 2, y = yb - 32 + (int32_t)(h >> 8 & 7u) * sh / 8;
        uint16_t c = TRK_COL[i] == RM_BLACK ? RM_CREAM : TRK_COL[i];
        if (!mu && pl_th[i] && anim_at - pl_th[i] < 2200u) hy = fl_hop(anim_at - pl_th[i], 40, &sq);
        r = mu ? 8 : 12 + (int32_t)trk_level((uint32_t)i) * 5 / 127;
        c = ux_mix(RM_BLACK, c, mu ? 25 : 100 - (hs + lo) / 5);
        pl_disc(PL_Q(x), PL_Q(y) - hy, PL_Q(r), c, 256, 0);   /* (hy: Q4) */
    }
    for (i = -7; i <= 7; i++) {                         /* the band: the stations about the needle */
        int32_t st = s + i, x = 120 + (st * 10 - d) * 2;
        if (st < 0 || st > 99 || x < 0 || x > 239) continue;
        pl_sq(x, yb, 1, st % 5 ? 6 : 11, RM_CREAM);
    }
    pl_sq(0, yb + 12, 240, 1, ux_mix(RM_BLACK, RM_CREAM, 40));
    pl_sq(119, yb - 3, 3, 17, RM_RED);                  /* (the needle) */
    f = 8750 + d * 2;
    fmt_int(b, f / 100); i = (int32_t)str_len(b); b[i++] = '.'; b[i++] = (char)('0' + f / 10 % 10); b[i++] = (char)('0' + f % 10); b[i] = 0;
    pl_text_c(60, yb + 26, &AF_M, 0, b, RM_CREAM, RM_BLACK);
    pl_text_c(178, yb + 26, &AF_S, 0, hs > 60 ? "- - -" : rd_name(R), hs > 60 ? ux_mix(RM_BLACK, RM_CREAM, 50) : RM_YEL, RM_BLACK);
    {   /* (beta80) how it is sampled (the Noir's) */
        uint32_t tg = (uint32_t)ear_x(TSEL, RADIO_X, 3) % SMP_N, on = (srec.st == RQ_WAIT || srec.st == RQ_REC) && srec.slot == tg;
        char h[28];
        if (on) { str_cpy(h, srec.st == RQ_WAIT ? "REC AT THE BAR > " : "REC > ", sizeof h); fmt_cat(h, (int32_t)tg + 1); }
        else rd_hint(h, sizeof h, tg);
        pl_sq(0, 0, 240, 15, RM_BLACK);
        rd_strip(yb - 62, RM_RED, RM_CREAM, ux_mix(RM_BLACK, RM_CREAM, 25));
        if (on && srec.st == RQ_REC && srec.want)
            pl_sq(0, 13, (int32_t)(srec.e.n * 240u / srec.want), 2, RM_RED);
        pl_text_c(120, 7, &AF_S, 0, h, on ? RM_RED : RM_CREAM, RM_BLACK);
    }
}
#endif /* ! EAR_NOIR */
/* SEQ EUCLID / FUGUE: the pattern round a ring, the steps with a note full, the one playing the accent; FUGUE's heads
 * as coloured balls on their steps; in the middle the hits over the steps */
#ifndef EAR_NOIR
static void pm_ring(void)
{
    static const uint16_t HC[3] = {RM_RED, RM_COBALT, RM_PINK};
    const track_t *t = TSEL;
    uint32_t i, len = (uint32_t)clamp(t->p[P_SLEN], 1, 32), hits = 0, pl = song.playing ? seq_src(t, t->seq_idx) % len : 0xFFFFu;
    uint32_t ti = song.sel % NTRK;
    int32_t rr = 50;
    int16_t q[64];
    uint32_t nq = 0;
    char b[12];
    for (i = 0; i < len; i++) {                         /* the hits: a polygon through them (on a circle: convex) */
        const step_t *s = &t->step[i];
        uint32_t a = 49152u + i * 65536u / len;
        if (s->time != ST_NOTE || !(s->n || s->hit)) continue;
        q[2u * nq] = (int16_t)(PL_Q(120) + og_cos(a) * PL_Q(rr) / 32768);
        q[2u * nq + 1u] = (int16_t)(PL_Q(62) + og_sin(a) * PL_Q(rr) / 32768);
        nq++;
    }
    if (nq >= 3u) pl_poly(q, nq, RM_PINK, 256);
    else if (nq == 2u) pl_band(q[0] >> 4, q[1] >> 4, q[2] >> 4, q[3] >> 4, 8, RM_PINK);
    if (pl < len) {                                     /* the playhead: a hand from the middle, overprinted */
        uint32_t a = 49152u + pl * 65536u / len;
        pl_band(120, 62, 120 + og_cos(a) * rr / 32768, 62 + og_sin(a) * rr / 32768, 7, T_THEME == T_BG ? RM_COBALT : T_THEME);
    }
    for (i = 0; i < len; i++) {
        const step_t *s = &t->step[i];
        uint32_t a = 49152u + i * 65536u / len;
        int32_t x = PL_Q(120) + og_cos(a) * PL_Q(rr) / 32768, y = PL_Q(62) + og_sin(a) * PL_Q(rr) / 32768;
        int has = s->time == ST_NOTE && (s->n || s->hit);
        hits += (uint32_t)has;
        if (i == pl) pl_disc(x, y, PL_Q(9), RM_RED, 256, 0);
        else if (has) pl_disc(x, y, PL_Q(len > 20u ? 5 : 7), T_TEXT, 256, 0);
        else pl_ring(x, y, PL_Q(4), 28, pl_faint(40), 256);
    }
    if (cur_page()->graph == GR_FUGUE)
        for (i = 0; i < FG_HEADS; i++) {
            uint32_t a;
            if (!fg_set[ti][i].rate) continue;
            a = 49152u + (song.playing ? fg_head[ti][i].idx % len : i * len / 3u) * 65536u / len;
            pl_disc(PL_Q(120) + og_cos(a) * PL_Q(rr - 16 - 8 * (int32_t)i) / 32768, PL_Q(62) + og_sin(a) * PL_Q(rr - 16 - 8 * (int32_t)i) / 32768,
                    PL_Q(6), HC[i], 256, 0);
        }
    fmt_int(b, (int32_t)hits);
    str_cat(b, "/", 2);
    fmt_int(b + str_len(b), (int32_t)len);
    pl_text_c(120, 62, &AF_M, 1, b, T_TEXT, pl_px(120, 62));
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* (beta51, the owner's mock "rollo a pantalla completa") SEQ's notes as a piano roll filling the picture: a row a
 * semitone, the white keys' rows lighter than the black keys', each C named; each note a flat bar as long as it lasts
 * (its TIEs, else the track's GATE) in an ink by its pitch, a chance lighter, an accent a red dot at its head; the step
 * playing a light band; the cursor's step marked at the top and the bottom */
#ifndef EAR_NOIR
static void pm_note(void)
{
    const track_t *t = TSEL;
    uint32_t i, j, base = (uint32_t)ui.bank * 16u, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pl = song.playing ? seq_src(t, t->seq_idx) : 0xFFFFu;
    int32_t lo = 127, hi = 0, rows, rh, gy, sw = 15, n, gate = clamp(t->p[P_SGATE], 1, 127);
    uint32_t sv = pl_sel(t, len);
    char nm[8];
    for (i = 0; i < 16u; i++) {
        const step_t *s = &t->step[(base + i) % NSTEP];
        if (s->time == ST_NOTE)
            for (j = 0; j < s->n && j < 4u; j++) {
                if (s->note[j] < lo) lo = s->note[j];
                if (s->note[j] > hi) hi = s->note[j];
            }
    }
    if (hi < lo) lo = hi = 60;
    lo -= 1; hi += 1;
    if (hi - lo < 12) { lo -= (12 - (hi - lo)) / 2; hi = lo + 12; }
    if (hi - lo > 18) { lo = (lo + hi) / 2 - 9; hi = lo + 18; }   /* (beta51: rows tall enough to read) */
    rows = hi - lo + 1;
    rh = (PL_YB - PL_YT - 8) / rows;
    gy = PL_YT + 4 + (PL_YB - PL_YT - 8 - rows * rh) / 2;
    pl_ground(RM_BLACK);
    for (n = lo; n <= hi; n++)                          /* the rows */
        pl_sq(0, gy + (hi - n) * rh, 240, rh, ux_mix(RM_BLACK, RM_CREAM, (0x54Au >> (n % 12)) & 1u ? 6 : n % 12 ? 13 : 19));
    for (i = 0; i < 16u; i++) {
        int32_t x = (int32_t)i * sw;
        pl_sel_col(sv, base + i, x, sw, gy, rows * rh);
        if (base + i == pl) pl_sq(x, gy, sw, rows * rh, ux_mix(RM_BLACK, RM_CREAM, 34));
        if (base + i >= len) pl_sq(x, gy, sw, rows * rh, RM_BLACK);
        if (base + i == ui.cursor) { pl_sq(x + 1, PL_YT, sw - 2, 3, RM_CREAM); pl_sq(x + 1, PL_YB - 3, sw - 2, 3, RM_CREAM); }
    }
    for (n = lo; n <= hi; n++)
        if (n % 12 == 0 && rh >= 5) {
            note_name(nm, (uint32_t)n);
            cv_text_on(2, PL_CAPY(S, gy + (hi - n) * rh + rh / 2), &AF_S, nm, ux_mix(RM_BLACK, RM_CREAM, 55), pl_px(2, gy + (hi - n) * rh));
        }
    for (i = 0; i < 16u; i++) {                         /* the notes */
        const step_t *s = &t->step[(base + i) % NSTEP];
        uint32_t k = i + 1u;
        int32_t x0 = (int32_t)i * sw + 1, w;
        if (s->time != ST_NOTE || !s->n || base + i >= len)
            continue;
        while (k < 16u && base + k < len && t->step[(base + k) % NSTEP].time == ST_TIE)
            k++;
        w = k > i + 1u ? (int32_t)(k - i) * sw - 2 : 3 + (sw - 5) * (gate > 100 ? 100 : gate) / 100;
        for (j = 0; j < s->n && j < 4u; j++) {
            int32_t nn = s->note[j], y;
            uint16_t c = PL_NI[(uint32_t)nn * 7u % 6u];
            if (nn < lo || nn > hi)
                continue;
            y = gy + (hi - nn) * rh;
            if (s->probability && s->probability < 100u) c = ux_mix(RM_BLACK, c, 55);
            pl_sq(x0, y + (rh > 4 ? 1 : 0), w, rh > 4 ? rh - 2 : rh, c);
            if (!j && s->flags & SF_ACCENT)
                pl_disc(PL_Q(x0 + 3), PL_Q(y) + rh * 8, PL_Q(rh > 8 ? 4 : 3), RM_RED, 256, 0);
        }
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* LFO MSEQ: sixteen pills filling with the levels, past LEN faint, the step picked capped with the accent's ball */
#ifndef EAR_NOIR
static void pm_mseq(void)
{
    const track_t *t = TSEL;
    uint32_t i, k, len = t->p[P_MSLEN] > 0 ? (uint32_t)t->p[P_MSLEN] : 1u;
    int32_t x, y;
    for (k = 0; k < 2u; k++)                            /* the values a ridge of soft lomas (eased step to step); a second
                                                         * print of it, the accent's, out of register */
        for (x = 8; x < 232; x++) {
            int32_t u = (x - 8) * 16, j = u / 224, f = u % 224, a = t->p[P_MS0 + j], b = t->p[P_MS0 + (j < 15 ? j + 1 : j)];
            int32_t h = (f < 150 ? a : pl_ease(a, b, f, 150, 224)) * 84 / 127 + 4, y0 = 106 - h - (int32_t)k * 6;
            uint16_t c = k ? T_ACCENT : (uint32_t)j >= len ? pl_faint(30) : T_THEME;
            for (y = y0; y < 110 - (int32_t)k * 6; y++) og_plot(x + (int32_t)k * 5, y, pl_op(x + (int32_t)k * 5, y, c), 256);
        }
    for (i = 0; i < 16u; i++)                           /* the base line, a tick a step; the step edited a ball */
        pl_disc(PL_Q(8 + 14 * (int32_t)i + 7), PL_Q(114), PL_Q(i == ms_ui_step ? 5 : 2), i == ms_ui_step ? RM_BLACK : pl_faint(45), 256, 0);
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */

/* (beta40) DRUM-S EDIT 1 (KIT): the eight sounds as big balls in a row, overlapping, each its ink; a hit turns the
 * whole picture that sound's colour and throws its ball up, bouncing down; its name large (beta51: the dandelions tried
 * and dropped, the owner: "prefiero las pelotitas que saltan, son hermosas, simples y dinamicas") */
#define FK_X(k) (22 + (int32_t)(k) * 28)
#define FK_FLOOR 100
static uint16_t fk_col(uint32_t k) { return k < 6u ? fl_ink(k) : k == 6u ? RM_CREAM : RM_BLACK; }
#ifndef EAR_NOIR
static void pm_kit(void)
{
    uint32_t k, last = 8u, lt = 0, o;
    uint16_t bg, ink;
    for (k = 0; k < 8u; k++)
        if (pl_lh[k] && (last == 8u || (int32_t)(pl_lh[k] - lt) > 0)) { last = k; lt = pl_lh[k]; }
    {   /* (beta48: the ground follows the hits at most 3 times a second; FLASH OFF: it stays) */
        uint32_t h = fl_mode() == 1u ? 8u : fl_hold(last), p = fl_mode() == 1u ? 8u : fl_hp;
        bg = fl_hmix(h < 8u ? fk_col(h) : T_BG, p < 8u ? fk_col(p) : T_BG);
    }
    ink = pl_ink(bg);
    pl_ground(bg);
    for (o = 0; o < 8u; o++) {                          /* (the one hit last on top) */
        int32_t sq = 0, hy = 0, r = PL_Q(20), rx, ry;
        uint16_t c;
        char d[2];
        k = last < 8u ? (last + 1u + o) % 8u : o;
        if (pl_lh[k] && anim_at - pl_lh[k] < 2200u)
            hy = fl_hop(anim_at - pl_lh[k], 44, &sq);
        rx = r + r * sq / 256;
        ry = r - r * sq / 256;
        c = fk_col(k);
        if (PL_SAME(c, bg)) c = ink;
        fl_blob(PL_Q(FK_X(k)), PL_Q(FK_FLOOR) - ry - hy, rx, ry, c);
        d[0] = (char)('1' + k);
        d[1] = 0;
        pl_text_c(FK_X(k), (PL_Q(FK_FLOOR) - ry - hy) >> 4, &AF_S, 0, d, pl_ink(c), c);
    }
    cv_text_on(10, PL_CAPY(L, 12), &AF_L, last < 8u ? N_DL_LANE[last] : "KIT", ink, bg);
}
#endif /* ! EAR_NOIR */
/* (beta36, beta41 flat) EDIT > SOUND, SOUND 2: the kit's eight sounds, two rows of four, big flat balls each its name
 * under it; the whole picture the colour of the one hit last; the one KNOB 1 picked ringed, each as large as its
 * LEVEL, moved by its PAN, a dot on the ones edited; a hit throws its ball up */
#ifndef EAR_NOIR
static void pm_dsnd(void)
{
    uint32_t ti = song.sel % NTRK, k, j, sel = (uint32_t)dl_lane & 7u, last = 8u, lt = 0;
    uint16_t bg, ink;
    for (k = 0; k < 8u; k++)
        if (pl_lh[k] && (last == 8u || (int32_t)(pl_lh[k] - lt) > 0)) { last = k; lt = pl_lh[k]; }
    {   /* (beta48: the ground follows the hits at most 3 times a second; FLASH OFF: it stays) */
        uint32_t h = fl_mode() == 1u ? 8u : fl_hold(last), p = fl_mode() == 1u ? 8u : fl_hp;
        bg = fl_hmix(h < 8u ? fk_col(h) : T_BG, p < 8u ? fk_col(p) : T_BG);
    }
    ink = pl_ink(bg);
    pl_ground(bg);
    for (k = 0; k < 8u; k++) {
        const int16_t *le = ds_le[ti][k];
        int32_t x = 32 + (int32_t)(k & 3u) * 58 + le[DL_PAN] / 6, y = k < 4u ? 24 : 86, sq = 0, ed = 0;
        int32_t r = PL_Q(k == sel ? 19 : 14) * (96 + le[DL_LVL]) / 96;
        uint16_t c = fk_col(k);
        if (PL_SAME(c, bg)) c = ink;
        for (j = 0; j < DL_N; j++) ed |= le[j];
        if (pl_lh[k] && anim_at - pl_lh[k] < 1600u)
            y -= fl_hop(anim_at - pl_lh[k], 14, &sq) >> 4;
        if (r < PL_Q(4)) r = PL_Q(4);
        if (k == sel)
            fl_blob(PL_Q(x), PL_Q(y), r + PL_Q(4), r + PL_Q(4), ink);
        fl_blob(PL_Q(x), PL_Q(y), r, r, c == ink && k == sel ? bg : c);
        if (ed)
            fl_blob(PL_Q(x + 15), PL_Q(y - 15), PL_Q(4), PL_Q(4), ink);
        cv_text_on(32 + (int32_t)(k & 3u) * 58 + ink_in(&AF_S, N_DL_LANE[k], 0), PL_CAPY(S, (k < 4u ? 24 : 86) + 26), &AF_S, N_DL_LANE[k], ink, bg);
        {   /* (beta124 H, the owner: "visualizaciones de pads") the slot this sound plays: its number and its sound, bars */
            uint32_t sl = le[DL_SLOT] > 0 && le[DL_SLOT] <= 16 ? (uint32_t)le[DL_SLOT] - 1u : (uint32_t)clamp(TSEL->p[P_E0], 0, 1) * 8u + k, i;
            int32_t pk[8], mx = pl_peaks(&smp[sl], pk, 8), x0 = 32 + (int32_t)(k & 3u) * 58 - 24, yc = (k < 4u ? 24 : 86) + 37;
            char b[4];
            str_cpy(b, "", sizeof b);
            fmt_cat(b, (int32_t)sl + 1);
            cv_text_on(x0, PL_CAPY(S, yc), &AF_S, b, ink, bg);
            for (i = 0; i < 8u; i++) {
                int32_t h = smp[sl].fr ? 1 + pk[i] * 5 / mx : 0;
                pl_sq(x0 + 16 + (int32_t)i * 4, yc - h, 3, 2 * h + 1, le[DL_SLOT] > 0 ? ink : ux_mix(bg, ink, 60));
            }
        }
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* (beta42, the owner: "le falta una visualizacion mas clara cuando se samplea o resamplea del main o del usb ... con la
 * wave form"; "tampoco es claro donde estan alojados los samples, cuanta memoria hay disponible, si hay que borrar algo
 * para samplear") a sound as a waveform: n bars (lv 0 .. 256) mirrored round yc, am px at most, x0 .. x1; lo .. hi of
 * them in c, the rest in o; past upto a dot */
static void fl_wave(const int16_t *lv, uint32_t n, int32_t x0, int32_t x1, int32_t yc, int32_t am, uint32_t lo, uint32_t hi,
                    uint32_t upto, uint16_t c, uint16_t o)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t xa = x0 + (x1 - x0) * (int32_t)i / (int32_t)n, xb = x0 + (x1 - x0) * (int32_t)(i + 1u) / (int32_t)n, h;
        if (i >= upto) { pl_sq((xa + xb) / 2 - 1, yc - 1, 2, 2, o); continue; }
        h = 1 + lv[i] * am / 256;
        pl_sq(xa, yc - h, xb - xa > 2 ? xb - xa - 1 : 1, 2 * h, i >= lo && i < hi ? c : o);
    }
}
/* where the sixteen slots live, a strip along the bottom (y 92 .. 120): a cell each, RAM's red (recorded, not saved:
 * gone at power-off), FLASH's green (saved), yellow an edit of a saved or factory one not saved yet, the factory's dim;
 * slot k's taller; under it slot k's place in words and the RAM's room (free seconds at RATE rate, 0 .. 5) */
static const char *fl_where(const smp_t *s)
{
    return !s->fr ? pl_tr("VACIO", "EMPTY") : smp_in_arena(s) ? pl_tr("RAM, SIN GUARDAR", "RAM, NOT SAVED") : !s->user ? pl_tr("FABRICA", "FACTORY")
         : s->saved ? pl_tr("FLASH, GUARDADO", "FLASH, SAVED") : pl_tr("EDITADO, SIN GUARDAR", "EDITED, NOT SAVED");
}
static uint16_t fl_wcol(const smp_t *s)
{
    return !s->fr ? RM_BLACK : smp_in_arena(s) ? RM_RED : !s->user ? ux_mix(RM_BLACK, RM_CREAM, 40) : s->saved ? RM_GREEN : RM_YEL;
}
/* (beta124 D, the owner's "saltos de parametros") EDIT turning a page: the section's chain for a moment over the picture,
 * a line a group, the one now white with its page ("SOUND 3/10"), the next under it */
static uint8_t pc_pg = 255;
static uint32_t pc_at;
static int pl_chain_on(void)
{
    if (ui.home || ui.menu || cur_page()->fam != FAM_EDIT) { pc_pg = 255; return 0; }
    if (ui.page != pc_pg) { pc_at = fm1_ms ? fm1_ms : 1u; pc_pg = (uint8_t)ui.page; }
    if (pc_at && fm1_ms - pc_at > 750u) pc_at = 0;
    return pc_at != 0u;
}
static void pl_chain(void)
{
    uint8_t cnt[8], gi[8], v[NAV_MAX];
    uint32_t g, p, i, m, k, n = 0, sec = nav_sec(), e = nav_cur();
    const ch_t *c = nav_ch(sec);
    const nv_t *pg[12];
    int32_t x, y, rows;
    (void)nav_groups(cnt, gi, &g, &p, &i, &m);
    m = nav_list(sec, v);
    for (k = 0; k < m && n < 12u; k++)                  /* (the group's pages, in their order) */
        if (c->e[v[k]].g == gi[g]) { if (v[k] == e) p = n; pg[n++] = &c->e[v[k]]; }
    if (n < 2u) { pc_at = 0; return; }
    pl_ground(RM_BLACK);
    rows = n > 6u ? ((int32_t)n + 1) / 2 : (int32_t)n;
    for (k = 0; k < n; k++) {
        uint32_t pi = nv_page(sec, (uint32_t)(pg[k] - c->e));
        const char *nm = pi < NPAGES ? eng_page_title(ENGINES[trk_eng(TSEL)], &PAGES[pi]) : 0;
        if (!nm) nm = pg[k]->nm ? pg[k]->nm : pg[k]->t;
        uint16_t bg = k == p ? RM_CREAM : RM_BLACK, ink = k == p ? RM_BLACK : k == p + 1u ? RM_CREAM : ux_mix(RM_BLACK, RM_CREAM, 60);
        x = n > 6u && (int32_t)k >= rows ? 124 : 8;
        y = 60 - rows * 10 + ((int32_t)k % rows) * 20;
        pl_sq(x, y, n > 6u ? 108 : 224, 18, bg);
        cv_text_on(x + 6, PL_CAPY(M, y + 9), &AF_M, nm ? nm : "", ink, bg);
    }
}
/* (beta124, the owner: "visualizaciones de pads ... Slots") the sixteen slots, a grid of 4 x 4 over the picture while
 * SLOT turns (and a moment after): each its number and name, its sound as twelve bars, where it lives a mark at its
 * corner (factory a dot, RAM a ring, saved whole, edited half), the one picked white, an empty one dim */
static uint8_t fl_gk = 255;
static uint32_t fl_gt;
static int fl_grid(uint32_t k)
{
    uint32_t j, i;
    if (k != fl_gk) { if (fl_gk != 255u) fl_gt = fm1_ms; fl_gk = (uint8_t)k; }
    if (fl_gk == 255u || fm1_ms - fl_gt > 1800u) return 0;
    pl_ground(RM_BLACK);
    for (j = 0; j < SMP_N; j++) {
        const smp_t *sm = &smp[j];
        int32_t x = 2 + (int32_t)(j & 3u) * 59, y = (int32_t)(j >> 2) * 30, pk[12], mx = pl_peaks(sm, pk, 12);
        uint16_t bg = j == k ? RM_CREAM : ux_mix(RM_BLACK, RM_CREAM, 12), ink = j == k ? RM_BLACK : sm->fr ? RM_CREAM : ux_mix(RM_BLACK, RM_CREAM, 55);
        char b[10];
        pl_sq(x, y, 57, 28, bg);
        str_cpy(b, "", sizeof b);
        fmt_cat(b, (int32_t)j + 1);
        str_cat(b, " ", sizeof b);
        for (i = 0; i < 6u && sm->fr && sm->nm[i]; i++) { b[str_len(b) + 1u] = 0; b[str_len(b)] = sm->nm[i]; }
        i = (uint32_t)cv_text_on(x + 3, PL_CAPY(S, y + 8), &AF_S, b, ink, bg);
        if (sm->fr) {
            if (i > (uint32_t)x + 46u) {}               /* (a long name: no room for the mark) */
            else if (!sm->user) pl_sq(x + 50, y + 4, 3, 3, ink);
            else if (smp_in_arena(sm)) { pl_sq(x + 48, y + 2, 7, 7, ink); pl_sq(x + 50, y + 4, 3, 3, bg); }
            else if (sm->saved) pl_sq(x + 48, y + 2, 7, 7, ink);
            else { pl_sq(x + 48, y + 2, 7, 7, ink); pl_sq(x + 48, y + 2, 3, 7, bg); }
            for (i = 0; i < 12u; i++) {
                int32_t h = 1 + pk[i] * 5 / mx;
                pl_sq(x + 4 + (int32_t)i * 4, y + 20 - h, 3, 2 * h, ink);
            }
        } else
            pl_sq(x + 4, y + 19, 48, 1, ink);
    }
    return 1;
}
static void fl_slots(uint32_t k, uint32_t rate)
{
    uint32_t j, ff = smp_free_frames(rate), pc = smp_top * 100u / SMP_ARENA;
    char b[40];
    k %= SMP_N;
    if (fl_grid(k)) return;
    pl_sq(0, 92, 240, 28, RM_BLACK);
    for (j = 0; j < SMP_N; j++) {
        int32_t x = 8 + (int32_t)j * 14;
        if (j == k) pl_sq(x - 1, 93, 14, 14, RM_CREAM);
        pl_sq(x + 1, 95, 10, 10, fl_wcol(&smp[j]));
    }
    str_cpy(b, "", sizeof b);
    fmt_cat(b, (int32_t)k + 1);
    str_cat(b, " ", sizeof b);
    str_cat(b, fl_where(&smp[k]), sizeof b);
    cv_text_on(8, PL_CAPY(S, 113), &AF_S, b, RM_CREAM, RM_BLACK);
    str_cpy(b, "RAM ", sizeof b);
    fmt_cat(b, (int32_t)pc);
    str_cat(b, ff < 4096u ? pl_tr("% LLENA", "% FULL") : pl_tr("% LIBRE ", "% FREE "), sizeof b);
    if (ff >= 4096u) {
        uint32_t ds = (uint32_t)(((uint64_t)ff * 10u << (rate % 3u)) / 44100u);
        if (ds < 10u) str_cat(b, "0", sizeof b);
        fmt_fix(b + str_len(b), (int32_t)ds, 1);
        str_cat(b, "S", sizeof b);
    }
    cv_text_on(232 - text_w(&AF_S, b), PL_CAPY(S, 113), &AF_S, b, ff < 4096u ? RM_RED : RM_CREAM, RM_BLACK);
}
/* (beta42) EDIT 4 (REC): what it records from, large (USB: the IN of the USB; MAIN the main out; T1..T6 a part alone),
 * the take as a waveform growing left to right while it records (the screen red), waiting for the bar the screen
 * yellow and a bar blinking, the take in: the slot's own waveform, a new ink wiping over from the right; the slots'
 * places and the RAM's room under it, and what to do when it is full */
#ifndef EAR_NOIR
static const char *const FL_SRC[] = {"USB", "MAIN", "USB+MAIN", "T1", "T2", "T3", "T4", "T5", "T6", "THIS"};
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
#ifndef EAR_NOIR
static void pm_rec(void)
{
    uint32_t i, st = srec.st, k = st != RQ_OFF ? srec.slot : (uint32_t)clamp(rs_v[2], 0, 15), n = 48u, upto = 48u;
    uint32_t src = st != RQ_OFF ? srec.src : (uint32_t)clamp(rs_v[0], 0, 9), rate = (uint32_t)clamp(rs_v[3], 0, 5);
    uint32_t s = fl_scene(pl_rdone) + 2u;
    int32_t gone = pl_alive(pl_rdone) ? (int32_t)((anim_at - pl_rdone) * 256u / PL_LIFE) : 256;
    const smp_t *sm = &smp[k];
    uint16_t bg = st == RQ_REC ? RM_RED : st == RQ_WAIT ? RM_YEL : fl_sink(s), ink;
    int16_t lv[48];
    char b[24];
    ink = pl_ink(bg);
    pl_ground_h(92, bg);
    if (st == RQ_REC || st == RQ_WAIT) {
        upto = st == RQ_REC ? srec.e.n * 48u / (srec.want | 1u) : 0u;
        for (i = 0; i < 48u; i++) lv[i] = (int16_t)pl_isqrt((uint32_t)srec_lv[i] << 8);
        if (st == RQ_REC && upto) {                     /* (the giant disc: how loud it comes in now) */
            int32_t r = 10 + lv[upto - 1u] * 50 / 256;
            fl_blob(PL_Q(12 + (int32_t)upto * 216 / 48), PL_Q(58), PL_Q(r), PL_Q(r), RM_PINK);
        }
    } else if (sm->fr) {
        fl_peaks(sm, 48);
        for (i = 0; i < 48u; i++) lv[i] = fl_pk[i];
        if (gone < 256) {                               /* (the take in: a new ink over it from the right) */
            int32_t r = gone * 300 / 256;
            fl_blob(PL_Q(228), PL_Q(58), PL_Q(r), PL_Q(r), fl_sink(s + 1u));
        }
    } else {
        memset(lv, 0, sizeof lv);
        upto = 0;
    }
    fl_wave(lv, n, 12, 228, 58, 30, 0, 48, upto, ink, ink);
    if (st == RQ_REC)                                   /* (the head writing) */
        pl_sq(12 + (int32_t)upto * 216 / 48, 24, 3, 68, ink);
    if (st == RQ_WAIT && (anim_at / 250u & 1u))
        pl_sq(12, 28, 5, 60, ink);
    str_cpy(b, FL_SRC[src % 10u], sizeof b);           /* (where from, large; into which slot) */
    i = (uint32_t)cv_text_on(10, PL_CAPY(L, 12), &AF_L, b, ink, bg);
    str_cpy(b, "> ", sizeof b);
    fmt_cat(b, (int32_t)k + 1);
    cv_text_on((int32_t)i + 6, PL_CAPY(M, 12), &AF_M, b, ink, bg);
    str_cpy(b, st == RQ_WAIT ? pl_tr("ESPERA", "WAIT") : st == RQ_REC ? "REC " : "OCT+ REC", sizeof b);
    if (st == RQ_REC) { fmt_cat(b, (int32_t)(srec.e.n * 100u / (srec.want | 1u))); str_cat(b, "%", sizeof b); }
    {
        int32_t w = text_w(&AF_S, b) + 14;
        pl_pill(232 - w, 4, w, 16, ink, bg);
        pl_text_f(232 - w / 2, 12, &AF_S, b, bg, ink);
    }
    if (st == RQ_OFF && smp_free_frames(rate) < 4096u)  /* (full: what to do) */
        cv_text_on(10, PL_CAPY(S, 82), &AF_S, pl_tr("LLENA: SAVE O RESET UN SLOT", "FULL: SAVE OR RESET A SLOT"), ink, bg);
    fl_slots(k, rate);
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* (beta42) EDIT > TRIM: the slot's waveform, START .. END its coloured stretch on one ink, what CUT throws away another
 * ink, the whole height (two posts, a ball on each, the knob turned bigger); the voices reading it, balls; its name,
 * how long it is and how long it will be; DO's pill; the slots' strip */
#ifndef EAR_NOIR
C2_FN static void pm_trim(void)
{
    const track_t *t = TSEL;
    uint32_t k = (uint32_t)clamp(rs_v[2], 0, 15), j;
    const smp_t *sm = &smp[k];
    int32_t a = tm_v[0] < tm_v[1] ? tm_v[0] : tm_v[1], z = tm_v[0] < tm_v[1] ? tm_v[1] : tm_v[0];
    int32_t xa = 12 + 216 * a / 100, xb = 12 + 216 * z / 100;
    uint32_t s = fl_scene(pl_th[(uint32_t)(t - trk) % NTRK]);
    uint16_t bg = fl_sink(s), cut = RM_CREAM, ink = pl_ink(bg);
    static const char *const DO[5] = {"OCT+ ?", "OCT+ CUT", "OCT+ CHOP", "OCT+ RESET", "OCT+ SAVE"};
    char b[32];
    if (sm->fr) fl_peaks(sm, 72); else memset(fl_pk, 0, sizeof fl_pk);
    pl_ground_h(92, bg);
    if (xa > 0) pl_sq(0, 0, xa, 92, cut);               /* (what CUT throws away: the other ink, whole height) */
    if (xb < 240) pl_sq(xb, 0, 240 - xb, 92, cut);
    fl_wave(fl_pk, 72, 12, 228, 56, 28, (uint32_t)(72 * a / 100), (uint32_t)((72 * z + 99) / 100), sm->fr ? 72u : 0u, ink,
            ux_mix(cut, RM_BLACK, 35));
    for (j = 0; j < 2u; j++) {                          /* START, END: posts */
        int32_t x = j ? xb : xa, hot = pl_card[j].hot;
        pl_sq(x - 1, 24, 3, 68, RM_BLACK);
        pl_disc(PL_Q(x) + 8, PL_Q(26), PL_Q(hot ? 8 : 5), RM_BLACK, 256, 0);
    }
    for (j = 0; j < NVOICE && sm->fr; j++) {            /* the voices reading it */
        const voice_t *v = &t->v[j];
        const ear_v_t *ev = EV(t, v);
        if (!v->active || ev->done || ev->slot[0] != k) continue;
        pl_disc(PL_Q(12 + (int32_t)((ev->pos[0] >> 16) % sm->fr * 216u / sm->fr)), PL_Q(56), PL_Q(7), RM_BLACK, 256, 0);
    }
    str_cpy(b, sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 12);
    j = (uint32_t)cv_text_on(10, PL_CAPY(M, 12), &AF_M, b, xa > 10 ? RM_BLACK : ink, xa > 10 ? cut : bg);
    if (sm->fr) {                                       /* how long, and how long after CUT */
        uint32_t ms = (uint32_t)(((uint64_t)sm->fr * 1000u << sm->sh) / 44100u);
        str_cpy(b, ms < 1000u ? "0" : "", sizeof b);
        fmt_fix(b + str_len(b), (int32_t)(ms / 10u), 2);
        if (a > 0 || z < 100) {
            uint32_t m2 = ms * (uint32_t)(z - a) / 100u;
            str_cat(b, m2 < 1000u ? "S > 0" : "S > ", sizeof b);
            fmt_fix(b + str_len(b), (int32_t)(m2 / 10u), 2);
        }
        str_cat(b, "S", sizeof b);
        cv_text_on((int32_t)j + 6, PL_CAPY(S, 12), &AF_S, b, xa > (int32_t)j + 40 ? RM_BLACK : ink, xa > (int32_t)j + 40 ? cut : bg);
    }
    {
        const char *d = DO[tm_v[3] % 5];
        int32_t w = text_w(&AF_S, d) + 14;
        pl_pill(232 - w, 4, w, 16, RM_BLACK, cut);
        pl_text_f(232 - w / 2, 12, &AF_S, d, RM_CREAM, RM_BLACK);
    }
    fl_slots(k, 1u);
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
#ifndef EAR_NOIR
/* (beta51, the owner's mock "capas") EDIT > PUNCH (DRUM-S): the hit as three flat layers, mirrored round the middle:
 * BOOM cobalt, the widest and longest, behind; the body red (PUNCH swells it, DRIVE squares its top off); SNAP yellow
 * in front, short; each hit drawn out again from the left */
C2_FN static void pm_punch(void)
{
    uint32_t ti = song.sel % NTRK;
    const int16_t *pk = ds_pk[ti];
    int32_t x, rev = pl_th[ti] ? (int32_t)(anim_at - pl_th[ti]) * 240 / 260 : 240, knee = 80 - pk[DP_DRIVE] * 44 / 100;
    pl_ground(RM_BLACK);
    if (rev > 240 || rev < 0) rev = 240;
    for (x = 0; x < rev; x += 2) {
        int32_t u = x * 1000 / 240, e = 1000 - u, h, hb, hs;
        e = e * e / 1000 * (1000 + pk[DP_PUNCH] * 8 * (u > 30 && u < 500)) / 1000;
        h = e * 80 / 1000;
        if (h > knee) h = knee + (h - knee) * (100 - pk[DP_DRIVE]) / 300;
        if (pk[DP_DRIVE]) h += (80 - h) * pk[DP_DRIVE] / 300;
        hb = pk[DP_BOOM] * (1000 - u / 2) / 1000 * 86 / 100;
        hs = h * (1000 - u) / 1000 * (35 + pk[DP_SNAP] / 2) / 100 + (x < 14 ? pk[DP_SNAP] * 30 / 100 * (14 - x) / 14 : 0);
        if (hb > 86) hb = 86;
        if (h > 84) h = 84;
        if (hs > h - 3) hs = h - 3;
        if (hb > h) pl_sq(x, 60 - hb, 2, 2 * hb, RM_COBALT);
        if (h > 0) pl_sq(x, 60 - h, 2, 2 * h, RM_RED);
        if (hs > 0) pl_sq(x, 60 - hs, 2, 2 * hs, RM_YEL);
    }
    cv_text_on(8, PL_CAPY(M, PL_YT + 12), &AF_M, "BOOM", RM_CREAM, pl_px(8, PL_YT + 12));
    cv_text_on(8, PL_CAPY(M, PL_YB - 12), &AF_M, "SNAP", RM_YEL, pl_px(8, PL_YB - 12));
}
#endif /* ! EAR_NOIR */
/* (beta44) EDIT > MORPH: the part a big disc at the left, TO's sound one at the right, each as big as how much of it is
 * heard (MOVE: live, swinging); TO's waveform across between them in its ink; BLEND drawn: XFADE the two apart, LAYER
 * B on top of A, RING two rings, one in the other, FOLLOW B's wave as tall as the part is loud */
#ifndef EAR_NOIR
C2_FN static void pm_mo(void)
{
    uint32_t ti = song.sel % NTRK, s = fl_scene(pl_th[ti]), k = (uint32_t)clamp(mo_v[ti][1], 0, 15), bl = (uint32_t)mo_v[ti][2] & 3u;
    int32_t m = clamp(mo_v[ti][0], 0, 100), ra, rb, xa = 60, xb = 180;
    uint16_t bg = fl_sink(s), ca = fl_sink(s + 2u), cb = fl_sink(s + 4u), ink = pl_ink(bg);
    const smp_t *sm = &smp[k];
    char b[24];
    if (mo_v[ti][3] > 0) {                              /* (MOVE: where the triangle is now) */
        uint32_t tri = ear_mo[ti].ph >> 16;
        tri = tri & 0x8000u ? 0xFFFFu - tri : tri;
        m = m * (int32_t)tri >> 15;
    }
    ra = 12 + (100 - m) * 30 / 100;
    rb = 12 + m * 30 / 100;
    if (bl == MB_LAYER || bl == MB_RING) { xa = 120 - m * 30 / 100; xb = 120 + (100 - m) * 30 / 100; }
    pl_ground_h(92, bg);
    if (sm->fr) fl_peaks(sm, 48); else memset(fl_pk, 0, sizeof fl_pk);
    fl_wave(fl_pk, 48, 12, 228, 56, bl == MB_FOLLOW ? 8 + (int32_t)(ear_mo[ti].ef >> 9) : 8 + m / 5, 0, 48, sm->fr ? 48u : 0u, cb, cb);
    if (bl == MB_RING) {
        fl_blob(PL_Q(xa), PL_Q(56), PL_Q(ra + 10), PL_Q(ra + 10), ca);
        fl_blob(PL_Q(xa), PL_Q(56), PL_Q(ra), PL_Q(ra), bg);
        fl_blob(PL_Q(xb), PL_Q(56), PL_Q(rb + 10), PL_Q(rb + 10), cb);
        fl_blob(PL_Q(xb), PL_Q(56), PL_Q(rb), PL_Q(rb), bg);
    } else {
        fl_blob(PL_Q(xa), PL_Q(56), PL_Q(ra), PL_Q(ra), ca);
        fl_blob(PL_Q(xb), PL_Q(56), PL_Q(rb), PL_Q(rb), cb);
    }
    pl_disc(PL_Q(30 + m * 180 / 100), PL_Q(86), PL_Q(5), RM_BLACK, 256, 0);   /* (where it is between the two) */
    str_cpy(b, "> ", sizeof b);
    str_cat(b, sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 14);
    cv_text_on(10, PL_CAPY(L, 12), &AF_L, "MORPH", ink, bg);
    cv_text_on(120, PL_CAPY(M, 12), &AF_M, b, ink, bg);
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */

/* (beta46) FX > SLICER (docs/JIANT-EAR.es.md 0.55): its steps as 16 blocks. SEQ: a step's ink its RPT, cut into as many
 * bands as it repeats; a mark under it for each modifier; the step edited a bar over it, the one playing black; past LEN
 * faint; the step edited spelled out at the foot. GATE / STUT: the pattern's open steps */
/* (beta46) the stutter's ink now: the playing step's (by RPT; every other repeat darker where a repeat is long enough to
 * see; GATE's and CHOP's shut half black); STUT and GATE: their ink on a step that cuts. None: 0 */
static int pl_flash(uint16_t *bg)
{
    uint32_t mode = (uint32_t)song.g[G_SLMODE] & 3u, want = 8u, h, p;
    if (fl_mode() == 1u || pl_kind() != PM_SLCR) return 0;   /* (FLASH OFF: never) */
    if (mode && song.playing) {                         /* (beta48: no black gate, no shading each repeat: the step's
                                                         * ink, at most 3 changes a second, faded in) */
        if (mode != SL_SEQ) want = (sl_pattern() >> (sl.idx % 16u)) & 1u ? 1u : 8u;
        else if (sq.fx) want = (uint32_t)clamp(sq_v[sq.i % SQ_N][0], 0, 7);
    }
    h = fl_hold(want);
    p = fl_hp;
    if (h == 8u && (p == 8u || fl_fade(fl_ht) >= 100)) return 0;
    *bg = fl_hmix(h < 8u ? fl_ink(h + 1u) : ux.bg, p < 8u ? fl_ink(p + 1u) : ux.bg);
    return 1;
}
#ifndef EAR_NOIR
/* (beta62, the owner: "paginas que no sean tan simples y alegres: espinas, glitches, ruido de color") FX GATE: two jaws
 * of thorns, red from above and bone from below, crooked and interleaved, round a yellow scribble (the sound); while a
 * gate is shut they bite, the thorns closing on it; open (the return heard) they spread; both GATEs at 0: wide open */
static void pm_gate(void)
{
    int32_t g = pl_r(0) > pl_r(1) ? pl_r(0) : pl_r(1), e = 0, gap, k, x;
    uint32_t open = !g || gt_h[0] || gt_h[1];
    int16_t q[6];
    for (k = 0; k < (int32_t)NTRK; k++) e += pl_env((uint32_t)k);
    e = e > 1000 ? 1000 : e;
    gap = open ? 50 - g * 20 / 1000 : 6 + (int32_t)(pl_hash(anim_at / 90u) % 5u);
    pl_ground(RM_BLACK);
    for (x = 0, k = 0; x < 248; x += 6, k++) {          /* the sound: a scribble, as loud as it is, squeezed by the jaws */
        int32_t a = (int32_t)(pl_hash((uint32_t)k * 31u + anim_at / 50u) % 41u) - 20, y = 60 + a * (4 + e * gap / 1000) / 20;
        if (k) pl_seg(PL_Q(x - 6), q[0], PL_Q(x), PL_Q(y), 20, RM_YEL);
        q[0] = (int16_t)PL_Q(y);
    }
    for (k = 0; k < 13; k++) {                          /* the thorns: from above, then below (between the others) */
        uint32_t h = pl_hash((uint32_t)k * 2654435761u + 7u);
        int32_t cx = k * 20 + 4, len = (int32_t)(h % 16u), lean = (int32_t)(h >> 8 & 15u) - 7, j;
        for (j = 0; j < 2; j++) {
            int32_t tip = j ? 60 + gap - len / 2 + (int32_t)(h >> 16 & 7u) : 60 - gap + len / 2 - (int32_t)(h >> 20 & 7u), base = j ? PL_YB : PL_YT;
            int32_t bx = cx + (j ? 10 : 0), w = 8 + (int32_t)(h >> (12 + j * 4) & 3u) * 2;
            q[0] = (int16_t)PL_Q(bx - w); q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(bx + w); q[3] = (int16_t)PL_Q(base);
            q[4] = (int16_t)PL_Q(bx + lean); q[5] = (int16_t)PL_Q(tip);
            pl_poly(q, 3, j ? ux_mix(RM_BLACK, RM_CREAM, 78) : RM_RED, 256);
            q[0] = (int16_t)PL_Q(bx + lean / 2 - 3); q[1] = (int16_t)PL_Q((base + tip) / 2); q[2] = (int16_t)PL_Q(bx + lean / 2 + 3);   /* a barb */
            q[3] = (int16_t)PL_Q((base + tip) / 2 + (j ? 6 : -6)); q[4] = (int16_t)PL_Q(bx + lean + (k & 1 ? 9 : -9)); q[5] = (int16_t)PL_Q((base + tip) / 2 + (j ? -4 : 4));
            pl_poly(q, 3, j ? ux_mix(RM_BLACK, RM_CREAM, 78) : RM_RED, 256);
        }
    }
}
#endif /* ! EAR_NOIR */
/* (beta62) a band of rows y0 .. y0 + h slipped dx px sideways (the glitch) */
#ifndef EAR_NOIR
static void pl_slip(int32_t y0, int32_t h, int32_t dx)
{
    int32_t y, x;
    for (y = y0; y < y0 + h && dx; y++) {
        uint16_t *r;
        if (y + cv_oy < 0 || y + cv_oy >= (int32_t)cv_h) continue;
        r = &cv_px[(uint32_t)(y + cv_oy) * cv_w];
        if (dx > 0) for (x = (int32_t)cv_w - 1; x >= dx; x--) r[x] = r[x - dx];
        else for (x = 0; x < (int32_t)cv_w + dx; x++) r[x] = r[x - dx];
    }
}
#endif /* ! EAR_NOIR */
/* (beta62) colour noise: n specks of s px, the night's inks dimmed to pct, a new throw every 80 ms, over rows y0 .. y1 */
#ifndef EAR_NOIR
static void pl_noise(uint32_t n, int32_t s, int32_t pct, int32_t y0, int32_t y1, uint32_t seed)
{
    uint32_t i, f = anim_at / 80u * 40503u + seed;
    for (i = 0; i < n; i++) {
        uint32_t h = pl_hash(i * 2654435761u + f);
        pl_sq((int32_t)(h % 240u) / s * s, y0 + (int32_t)((h >> 8) % (uint32_t)(y1 - y0)) / s * s, s, s, ux_mix(RM_BLACK, PL_NI[(h >> 24) % 7u], pct));
    }
}
#endif /* ! EAR_NOIR */
/* (beta49, B4: edge to edge) the stutter's 16 steps fill the whole middle, 1 px of the ground between them: each in its
 * RPT's ink with a band a repeat; OFF dark; past LEN darker; a mark a modifier in the step's foot; the step playing
 * hollow (its frame), the one edited a cream bar over it. GATE, STUT: the pattern's steps that cut */
#ifndef EAR_NOIR
C2_FN static void pm_slcr(void)
{
    uint32_t mode = (uint32_t)song.g[G_SLMODE] & 3u, seq = mode == SL_SEQ, len = seq ? (uint32_t)clamp(sq_len, 1, 16) : 16u;
    uint32_t sel = (uint32_t)(sq_ui[0] - 1) % SQ_N, pat = sl_pattern(), i, k;
    uint32_t play = mode && song.playing ? (seq ? sq.i : sl.idx % 16u) : 99u, edit = seq && cur_page()->id[0] == ID_SQ0;
    int32_t H = (int32_t)cv_h;
    pl_sq(0, 0, 240, H, T_BG);
    for (i = 0; i < 16u; i++) {
        int32_t x = (int32_t)i * 15, w = 14;
        uint32_t r = seq ? (uint32_t)clamp(sq_v[i][0], 0, 7) : 0u, on = seq ? (uint32_t)sq_fx(i) : ((pat >> i) & 1u) && mode;
        uint16_t c = i >= len ? pl_faint(8) : !on ? pl_faint(18) : pl_fl ? T_TEXT : seq ? (r ? fl_ink(r + 1u) : pl_faint(60)) : fl_ink(2);
        if (i == 15u) w = 15;
        pl_sq(x, 0, w, H, c);
        if (r && i < len && i != play) {                /* (its repeats: bands) */
            uint32_t n = SQ_RPT[r];
            for (k = 1; k < n; k++) pl_sq(x, H * (int32_t)k / (int32_t)n, w, 1, T_BG);
        }
        if (seq && i < len)
            for (k = 0; k < 4u; k++)
                if (sq_v[i][k + 1u] > 0) pl_sq(x + 3, H - 8 - (int32_t)k * 7, w - 6, 4, i == play ? T_TEXT : pl_ink(c));
        if (i == play) {                                /* (playing: hollow, a frame) */
            pl_sq(x, 0, w, H, T_BG);
            pl_sq(x, 0, w, 3, T_TEXT); pl_sq(x, H - 3, w, 3, T_TEXT); pl_sq(x, 0, 3, H, T_TEXT); pl_sq(x + w - 3, 0, 3, H, T_TEXT);
        }
        if (edit && i == sel) pl_sq(x, 0, w, 6, i == play ? T_TEXT : RM_CREAM == c ? RM_BLACK : RM_CREAM);
    }
    pl_noise(mode ? 220u : 130u, 3, 85, 0, H, 5u);     /* (beta62) colour noise over it; cutting: the rows slip */
    if (play < 16u && !pl_fl)
        for (k = 0; k < 4u; k++) {
            uint32_t h = pl_hash(anim_at / 60u * 31u + k * 977u);
            pl_slip((int32_t)(h % (uint32_t)H), 2 + (int32_t)(h >> 8 & 15u), (int32_t)(h >> 16 & 31u) - 15);
        }
}
#endif /* ! EAR_NOIR */

/* ------------------------------------------------------ the FX and the engines' pages (beta20) --- */
/* (docs/JIANT-EAR.es.md 0.29) Every FX page an object of its own, moving (the echoes travelling, the space rippling, the
 * wave clipped, the chorus's rings turning, the master pumping, the EQ's hills, the tape's reels), drawn from the FX's
 * own values; the engines' pages (and any page left) a composition of four shapes, each in the colour of the knob that
 * moves it, over the engine's motif */
static int32_t pl_g(uint32_t id)                        /* a global's value, 0 .. 1000 */
{
    const param_desc_t *d = &GP[id];
    int32_t s = d->max - d->min;
    return s > 0 ? (clamp(song.g[id], d->min, d->max) - d->min) * 1000 / s : 0;
}
static int pl_has(uint32_t c) { return pl_card[c & 3u].r >= 0 && (pl_card[c & 3u].l[0] || pl_card[c & 3u].v[0]); }
static uint16_t pl_tone(int32_t v)                      /* 0 .. 1000: cobalt, sky, paper (dark to bright) */
{
    return v < 500 ? ux_mix(RM_COBALT, RM_SKY, v / 5) : ux_mix(RM_SKY, RM_CREAM, (v - 500) / 5);
}
#ifndef EAR_NOIR
/* (beta61, the owner: "le falta movimiento o rediseno") DELAY: on the night, the sound a cream ball at the left; its
 * repeats a row of balls after it, as far apart as TIME, smaller and dimmer as FEEDBK lets them die; each one hops in
 * its turn (a hop a repeat, the sound first), so a wave runs along the row and starts again; TONE their ink (dark sky to
 * bright yellow), MIX how strong; PING up and down in turn; DIGITAL squares, REVERSE rings. Never empty: they rest on
 * the floor between hops */
static void pm_echo(void)
{
    static const uint16_t TI[3] = {RM_COBALT, RM_SKY, RM_YEL};
    int32_t tm = pl_g(G_DTIME), fq = pl_g(G_DFDBK) * 1229 / 1000, mx = pl_g(G_DMIX), amp = 1024, n, x;
    uint32_t typ = (uint32_t)song.g[G_DTYPE], ping = (uint32_t)song.g[G_DPING], per = 140u + (uint32_t)tm / 4u, t;
    uint16_t ic = TI[pl_g(G_DCOLOR) * 3 / 1001];
    pl_ground(RM_BLACK);
    pl_sq(0, 111, 240, 2, ux_mix(RM_BLACK, RM_CREAM, 18));
    for (n = 0, x = 24; n < 12 && x < 236 && amp >= 90; n++) {
        int32_t r = n ? 5 + amp * 11 / 1024 : 18, h = 20 + amp * 66 / 1024, y;
        t = (anim_at + 100000u - (uint32_t)n * per) % (per * 14u);
        y = t < per ? h * 4 * (int32_t)t * (int32_t)(per - t) / (int32_t)(per * per) : 0;
        if (ping && (n & 1)) y = -y;
        y = 110 - r - y;
        {
            uint16_t c = n ? ux_mix(RM_BLACK, ic, 30 + amp * (30 + mx * 40 / 1000) / 1024) : RM_CREAM;
            if (!n || typ == 0u) pl_disc(PL_Q(x), PL_Q(y), PL_Q(r), c, 256, 0);
            else if (typ == 1u) pl_sq(x - r, y - r, 2 * r, 2 * r, c);
            else pl_ring(PL_Q(x), PL_Q(y), PL_Q(r), PL_Q(2), c, 256);
        }
        x += n ? 4 + 2 * r + tm / 50 : 30 + tm / 40;
        if (n) amp = amp * fq / 1024;
        if (amp > 1300) amp = 1300;
    }
}
/* (beta55, the owner: "space puede mejorar") REVERB, REVERB 2: the space as rings of balls going out of a yellow
 * ball over the night, filling the picture: as far as SIZE, smaller and dimmer as they go and gone sooner with DAMP,
 * PRE a gap round the ball, WIDE stretching them, MOD wobbling them; each ring an ink (sky, lilac, pink); SPRING
 * (and the rest): squares */
C2_FN static void pm_space(void)
{
    static const uint16_t RC[3] = {RM_SKY, RM_LILAC, RM_PINK};
    int32_t sz = pl_g(G_RSIZE), dm = pl_g(G_RDAMP), pre = pl_g(G_RPRE), md = pl_g(G_RMOD), wd = pl_g(G_RWIDE), k,
            mx = 40 + sz * 120 / 1000, g = 18 + pre * 26 / 1000;
    uint32_t typ = (uint32_t)song.g[G_RTYPE], cy = (uint32_t)(anim_at / 12u);
    pl_ground(RM_BLACK);
    for (k = 0; k < 6; k++) {
        uint32_t ph = cy + (uint32_t)k * (uint32_t)mx / 6u, ring = ph / (uint32_t)mx;
        int32_t r = g + (int32_t)(ph % (uint32_t)mx), f = 1000 - (r - g) * 1000 / mx, i, n, d;
        f = f - (r - g) * dm / mx;                      /* (DAMP: gone sooner) */
        if (f <= 60) continue;
        d = PL_Q(1) + f * PL_Q(5) / 1000;
        n = 6 + r / 5;
        for (i = 0; i < n; i++) {
            uint32_t a = (uint32_t)i * 65536u / (uint32_t)n + ring * 5000u;
            int32_t w = r + md * og_sin((a * 3u + anim_at * 20u) & 0xFFFFu) / 32768 * 10 / 1000;
            int32_t x = 120 + w * og_cos(a & 0xFFFFu) / 32768 * (1000 + wd) / 1000, y = 60 + w * og_sin(a & 0xFFFFu) / 32768 * 3 / 4;
            uint16_t c = ux_mix(RM_BLACK, RC[ring % 3u], 25 + f * 75 / 1000);
            if (typ) pl_sq(x - d / 16, y - d / 16, d / 8 + 1, d / 8 + 1, c);
            else pl_disc(PL_Q(x), PL_Q(y), d, c, 256, 0);
        }
    }
    pl_disc(PL_Q(120), PL_Q(60), PL_Q(12), RM_YEL, 256, 0);
}
/* (beta51, the owner's mock "una onda que se va enredando") FX DIST: three red waves, tidy with little DIST, a tangled
 * scribble at full; TYPE how sharp their corners (SOFT round, HARD and FOLD broken); TONE their red toward orange;
 * NOISE another, yellow scribble over them */
C2_FN static void pm_dist(void)
{
    int32_t dr = pl_r(0), ty = pl_r(1), tn = pl_r(2), nz = pl_r(3), k, i, n = 30 + (ty > 333 ? -10 : 0) + dr / 20, jx, jy;
    uint32_t sd = anim_at / 140u;
    pl_ground(RM_BLACK);
    for (k = 0; k < (nz > 20 ? 4 : 3); k++) {
        int32_t px = 0, py = 0, m = k < 3 ? dr : (dr + nz) / 2 + 300;
        uint16_t c = k < 3 ? ux_mix(RM_RED, PL_ORANGE, tn * 70 / 1000) : RM_YEL;
        jx = m * m / 1000 * m / 1000 * 120 / 1000;     /* (tidy up to half, then the tangle) */
        jy = m * m / 1000 * m / 1000 * 90 / 1000 + 1;
        for (i = 0; i <= n; i++) {
            uint32_t h = pl_hash((uint32_t)(k * 977 + i) + sd * 7919u);
            int32_t x = i * 240 / n + (int32_t)(h % (uint32_t)(2 * jx + 1)) - jx,
                    y = 60 + (k < 3 ? (k - 1) * 30 : 0) + og_sin((anim_at * 30u + (uint32_t)i * 65536u / (uint32_t)n * 2u) & 0xFFFFu) * 18 / 32768 +
                        (int32_t)((h >> 11) % (uint32_t)(2 * jy + 1)) - jy;
            if (i) pl_seg(PL_Q(px), PL_Q(py), PL_Q(x), PL_Q(y), 20, c);
            px = x;
            py = y;
        }
    }
}
/* CHORUS: three rings, sky, pink, yellow (lights: white where all meet), turning round each other as fast as RATE,
 * as far apart as DEPTH, spread across by STEREO, as strong as MIX; dots riding them */
C2_FN static void pm_chor(void)
{
    static const uint16_t C[3] = {RM_SKY, RM_PINK, RM_YEL};
    int32_t rt = pl_r(0), dp = pl_r(1), st = pl_r(2), mx = pl_r(3), k, i;
    uint32_t a0 = anim_at * (uint32_t)(4 + rt / 12);
    for (k = 0; k < 3; k++) {
        uint32_t a = a0 + (uint32_t)k * 21845u;
        int32_t cx = 120 + (6 + dp * 22 / 1000) * og_cos(a & 0xFFFFu) / 32768 * (600 + st) / 1000, cy = 64 + (6 + dp * 22 / 1000) * og_sin(a & 0xFFFFu) / 32768 / 2;
        int32_t r = 30 + mx * 14 / 1000;
        pl_ring(PL_Q(cx), PL_Q(cy), PL_Q(r), PL_Q(5), C[k], 256);
        for (i = 0; i < 6; i++) {
            uint32_t b = (uint32_t)i * 10923u + a * 2u;
            pl_disc(PL_Q(cx + (r + 9) * og_cos(b & 0xFFFFu) / 32768), PL_Q(cy + (r + 9) * og_sin(b & 0xFFFFu) / 32768), 18, C[k], 256, 2);
        }
    }
}
/* (beta61) MASTER: the six tracks as small balls going round a big red one, each as big as it plays, falling into it on
 * its hits (all into one); the big ball on the beat: CLIP cuts it flat top and bottom, PUNCH throws a ring off it on each
 * beat, DUCK squeezes it after the beat and lets it go as slowly as RELEASE */
C2_FN static void pm_mst(void)
{                                                       /* (beta114, the owner: "bien cartoon ... exagerada, caótica": the
                                                         * big ball a jelly on each beat (squashed, then over-stretched,
                                                         * wobbling down); the tracks fly round it on wobbling orbits, dive
                                                         * into it on their hits and bounce off squashed; CLIP flattens it
                                                         * (no black blocks: its rows cut), its edges lit) */
    int32_t cl = pl_r(0), pu = pl_r(1), du = pl_r(2), rl = pl_r(3), bpm = song.g[G_BPM] > 0 ? song.g[G_BPM] : 120, k, pass;
    uint32_t per = 60000u / (uint32_t)bpm, t = song.playing ? anim_at % per : 999u;
    int32_t rel = 60 + rl * 5, sq = t < (uint32_t)rel ? du * (rel - (int32_t)t) / rel : 0, r = PL_Q(36 - sq * 16 / 1000),
            cut = PL_Q(36 - cl * 22 / 1000), j = 0, rx, ry;
    if (t < 520u)                                       /* (the jelly: 140 squashed at the beat, springing back past round) */
        j = (110 + pu / 20) * (520 - (int32_t)t) / 520 * og_cos((t * 300u) & 0xFFFFu) / 32768;
    rx = r * (256 + j) / 256;
    ry = r * (256 - j) / 256;
    pl_ground(RM_BLACK);
    for (pass = 0; pass < 3; pass++) {                  /* (the tracks behind it, the ball, the tracks in front) */
        if (pass == 1) {
            fl_cut = cut < ry ? cut : 0;
            fl_blob(PL_Q(120), PL_Q(60), rx, ry, RM_RED);
            fl_cut = 0;
            if (cut < ry) {                             /* (the clipper: its flat edges lit, as wide as the ball there) */
                int32_t f = cut * 256 / ry, w = (rx * (int32_t)pl_isqrt((uint32_t)(65536 - f * f)) / 256) >> 4;
                pl_sq(120 - w, 60 - (cut >> 4) - 1, 2 * w, 3, RM_YEL);
                pl_sq(120 - w, 60 + (cut >> 4) - 1, 2 * w, 3, RM_YEL);
            }
            if (pu && t < 360u)                         /* (PUNCH: a fat ring thrown off it, thinning as it goes) */
            {                                           /* (out fast, slowing: 1 - (1 - u)^2) */
                int32_t u = 360 - (int32_t)t;
                pl_ring(PL_Q(120), PL_Q(60), r + PL_Q((14 + pu / 60) * (129600 - u * u) / 129600), PL_Q(6) - PL_Q((int32_t)t * 5 / 360),
                        RM_YEL, 256);
            }
            continue;
        }
        for (k = 0; k < (int32_t)NTRK; k++) {
            uint32_t a = anim_at * (7u + (uint32_t)k) + (uint32_t)k * 10923u + (uint32_t)og_sin((anim_at * (31u + (uint32_t)k * 7u)) & 0xFFFFu) / 8u;
            int32_t e = pl_env((uint32_t)k), d = 82 + 10 * og_sin((anim_at * (53u + (uint32_t)k * 11u) + (uint32_t)k * 9000u) & 0xFFFFu) / 32768,
                    hs = 0, cs = og_sin(a & 0xFFFFu), br = PL_Q(5 + e * 8 / 1000), x, y;
            uint16_t c = TRK_COL[k] == RM_BLACK ? RM_CREAM : TRK_COL[k];
            if ((cs < 0) != (pass == 0)) continue;      /* (the upper half of the orbit behind the ball) */
            if (pl_th[k] && anim_at - pl_th[k] < 700u) {   /* (a hit: a dive into the ball, a bounce back out) */
                uint32_t u = anim_at - pl_th[k];
                d -= u < 160u ? (int32_t)u * 44 / 160 : 44 * (int32_t)(700u - u) / 540;
                if (u < 260u) hs = (260 - (int32_t)u) * 150 / 260;
            }
            x = PL_Q(120) + d * og_cos(a & 0xFFFFu) / 2048;
            y = PL_Q(60) + d * cs / 3072;
            fl_blob(x, y, br * (256 + hs) / 256, br * (256 - hs) / 256, c);
        }
    }
}
/* (beta61) EQ: the sound as 26 columns of balls dancing with what plays, low at the left, high at the right; each band
 * lifts or sinks its columns as it boosts or cuts, in its knob's colour; its handle a big ball at its gain */
C2_FN static void pm_eq(void)
{
    int32_t c, x, i, e = 0;
    for (c = 0; c < (int32_t)NTRK; c++) e += pl_env((uint32_t)c);
    e = e > 1000 ? 1000 : e;
    pl_ground(RM_BLACK);
    for (i = 0, x = 6; i < 26; i++, x += 9) {
        int32_t g = 0, best = 0, bd = 999, y, h;
        for (c = 0; c < 4; c++) {
            int32_t d = x - (34 + c * 57), gc = clamp((pl_r((uint32_t)c) - 500) * 200 / 1000, -40, 50);
            if (d < 0) d = -d;
            if (d < bd) { bd = d; best = c; }
            if (d < 60) g += gc * (32768 + og_cos((uint32_t)((d * 32768 / 60) & 0xFFFF))) / 65536;
        }
        h = clamp(30 + g + (int32_t)(pl_hash((uint32_t)i * 7u + anim_at / 110u) % 30u) * (200 + e) / 1200, 4, 84);
        for (y = 0; y < h; y += 8) {
            pl_disc(PL_Q(x), PL_Q(60 - y), PL_Q(3), pl_ball((uint32_t)best), 256, 0);
            if (y) pl_disc(PL_Q(x), PL_Q(60 + y), PL_Q(3), ux_mix(RM_BLACK, pl_ball((uint32_t)best), 45), 256, 0);
        }
    }
    for (c = 0; c < 4; c++) {                           /* each band's handle, at its gain */
        int32_t g = clamp((pl_r((uint32_t)c) - 500) * 200 / 1000, -40, 50);
        pl_disc(PL_Q(34 + c * 57), PL_Q(60 - g), PL_Q(pl_card[c].hot ? 10 : 8), pl_ball((uint32_t)c), 256, 0);
        pl_ring(PL_Q(34 + c * 57), PL_Q(60 - g), PL_Q(pl_card[c].hot ? 12 : 10), 20, RM_CREAM, 256);
    }
}
/* (beta62) TAPE: colour noise, the hiss, denser and brighter with TAPE, its rows wavering with WOW; two black reels
 * turning in it, the tape between them a dark band */
C2_FN static void pm_tape(void)
{
    int32_t tp = pl_r(0), ww = pl_r(1), k, i, y;
    uint32_t a = anim_at * 30u + (uint32_t)(ww * og_sin((anim_at * 7u) & 0xFFFFu) / 32768 * 8);
    pl_ground(RM_BLACK);
    pl_noise(320u + (uint32_t)tp * 3u / 5u, 3, 38 + tp * 45 / 1000, PL_YT, PL_YB, 9u);
    for (y = PL_YT; y < PL_YB && ww; y += 6)            /* WOW: the rows waver */
        pl_slip(y, 6, ww * og_sin((uint32_t)(y * 2400) + anim_at * 45u) / 32768 * 7 / 1000);
    pl_sq(70, 92, 100, 8, ux_mix(RM_BLACK, RM_RED, 30 + tp / 25));
    for (k = 0; k < 2; k++) {
        int32_t cx = 70 + k * 100;
        pl_disc(PL_Q(cx), PL_Q(58), PL_Q(36), RM_BLACK, 256, 0);
        pl_ring(PL_Q(cx), PL_Q(58), PL_Q(36), 24, ux_mix(RM_BLACK, RM_CREAM, 60), 256);
        for (i = 0; i < 3; i++) {
            uint32_t b = a + (uint32_t)i * 21845u;
            pl_disc(PL_Q(cx + 22 * og_cos(b & 0xFFFFu) / 32768), PL_Q(58 + 22 * og_sin(b & 0xFFFFu) / 32768), PL_Q(6), k ? RM_SKY : RM_PINK, 256, 0);
        }
    }
}
#endif /* ! EAR_NOIR */
/* (beta41; the owner: "mucho mejor, es por ahi, ahora dale asi entidad a cada motor") every page of an engine (all but
 * its own EDIT 1, MORPH, SOUND and REC) its figure, big and flat over a scene of strong ink that changes at each new
 * note: SAMPLER the spring, GRAIN discs going slowly round each other, DRUM-S its balls in a row, EXT bands breathing
 * with what comes in. The page's four knobs move the figure (0 .. 1000 each; none: the middle) */
static uint32_t fl_base(uint32_t e) { return e == ENGI_GRAIN ? 3u : e == ENGI_DRUM ? 1u : e == ENGI_INPUT ? 5u : 0u; }
#ifndef EAR_NOIR
static void pm_engine(void)
{
    const track_t *t = TSEL;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, e = t->engine, s = fl_scene(pl_th[ti]) + fl_base(e), k;
    int32_t v[4], ex = fl_env(ti), i;
    uint16_t bg = fl_sink(s);
    for (k = 0; k < 4u; k++) v[k] = pl_has(k) ? pl_r(k) : 500;
    pl_ground(bg);
    if (e == ENGI_SAMPLE) {                             /* the spring: KNOB 1 how tall, 2 how long, 3 how thick, 4 the lean */
        static const uint8_t R[4] = {1, 3, 4, 5};
        int32_t n = 5 + v[1] * 7 / 1000, half = 40 + v[1] * 64 / 1000 + ex * 14 / 1000, ry = 16 + v[0] * 30 / 1000 + ex * 12 / 1000;
        int32_t th = PL_Q(1) + v[2] * PL_Q(3) / 1000;
        fl_blob(PL_Q(120), PL_Q(60), PL_Q(30 + ex * 60 / 1000 + v[0] * 20 / 1000), PL_Q(30 + ex * 60 / 1000 + v[0] * 20 / 1000), fl_sink(s + 2u));
        (void)R;                                        /* (beta64: one flat curl; KNOB 4 how wide its loops) */
        pl_curl(120 - half, 120 + half, 60, n, ry, PL_Q(2 * half) / n * (2 + v[3] * 5 / 1000) / 10, th, 0, 1000, fl_sink(s + 1u), fl_sink(s + 1u));
    } else if (e == ENGI_GRAIN) {                       /* discs: KNOB 1 how many, 2 how big, 3 how far apart, 4 how fast */
        int32_t n = 3 + v[0] * 5 / 1000, r = 16 + v[1] * 26 / 1000 + ex * 10 / 1000, sp = 8 + v[2] * 70 / 1000;
        uint32_t rot = anim_at * (uint32_t)(2 + v[3] * 14 / 1000);
        for (i = 0; i < n; i++) {
            uint32_t a = (uint32_t)i * 65536u / (uint32_t)n + rot;
            fl_blob(PL_Q(120) + sp * og_cos(a & 0xFFFFu) / 2048, PL_Q(60) + sp * og_sin(a & 0xFFFFu) / 4096, PL_Q(r), PL_Q(r),
                    fl_sink(s + 1u + (uint32_t)i % 5u));
        }
    } else if (e == ENGI_DRUM) {                        /* the balls: each as big as its knob (KNOB 1 .. 4 twice), hits bounce */
        uint32_t last = 8u, lt = 0, o;
        for (k = 0; k < 8u; k++)
            if (pl_lh[k] && (last == 8u || (int32_t)(pl_lh[k] - lt) > 0)) { last = k; lt = pl_lh[k]; }
        if (last < 8u && fl_mode() != 1u) {             /* (beta48: at most 3 a second) */
            uint32_t h = fl_hold(last);
            bg = fl_hmix(h < 8u ? fk_col(h) : bg, fl_hp < 8u ? fk_col(fl_hp) : bg);
            pl_ground(bg);
        }
        for (o = 0; o < 8u; o++) {
            int32_t sq = 0, hy = 0, r = PL_Q(12 + v[o & 3u] * 12 / 1000), rx, ry;
            uint16_t c;
            k = last < 8u ? (last + 1u + o) % 8u : o;
            if (pl_lh[k] && anim_at - pl_lh[k] < 2200u)
                hy = fl_hop(anim_at - pl_lh[k], 40, &sq);
            rx = r + r * sq / 256;
            ry = r - r * sq / 256;
            c = fk_col(k);
            if (c == bg) c = pl_ink(bg);
            fl_blob(PL_Q(FK_X(k)), PL_Q(104) - ry - hy, rx, ry, c);
        }
    } else {                                            /* (beta51, the owner's mock "un estallido de rayas") EXT: a burst
                                                         * of rays from the middle, each as long as what comes in (each
                                                         * its own share, moving), GAIN (KNOB 1) lengthens them all */
        pl_ground(RM_BLACK);
        for (k = 0; k < 28u; k++) {
            uint32_t h = pl_hash(k * 131u + anim_at / 120u), a = k * 65536u / 28u + (pl_hash(k) & 1023u);
            int32_t l = 10 + v[0] * 30 / 1000 + ex * (40 + (int32_t)(h % 110u)) / 1000;
            pl_seg(PL_Q(120), PL_Q(60), PL_Q(120) + og_cos(a & 0xFFFFu) * PL_Q(l) / 32768, PL_Q(60) + og_sin(a & 0xFFFFu) * PL_Q(l) / 32768,
                   18, PL_NI[k % 8u]);
        }
        pl_disc(PL_Q(120), PL_Q(60), PL_Q(3), RM_BLACK, 256, 0);
    }
}
/* (beta41) DRUM-S's MORPH page: two giant discs, A (the kit's sound) on the left and B (where TO sends it) on the
 * right, each as big as it sounds in the mix MORPH makes, overlapping in the middle; their names large */
static void pm_morph(void)
{
    const track_t *t = TSEL;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, kit = (uint32_t)clamp(t->p[P_E0], 0, 1), to = (uint32_t)clamp(t->p[P_E6], 0, 16), k;
    uint32_t s = fl_scene(pl_th[ti]) + 1u;
    int32_t st = 0, mo = clamp(t->p[P_E4], 0, 127), ex = fl_env(ti);
    uint32_t lane = drums_lane(t, ear_last_note[ti] ? ear_last_note[ti] : 36u, &st), sl[2];
    uint16_t bg = fl_sink(s), ink = pl_ink(bg);
    char b[24];
    sl[0] = kit * 8u + lane;
    sl[1] = to ? to - 1u : (kit ^ 1u) * 8u + lane;
    pl_ground(bg);
    for (k = 0; k < 2u; k++) {
        int32_t w = k ? mo : 127 - mo, r = 18 + w * 46 / 127 + ex * 8 / 1000;
        fl_blob(PL_Q(k ? 160 : 80), PL_Q(64), PL_Q(r), PL_Q(r), fl_sink(s + (k ? 3u : 1u)));
    }
    for (k = 0; k < 2u; k++) {
        const smp_t *sm = smp_get(sl[k]);
        b[0] = (char)('A' + k);
        b[1] = ' ';
        b[2] = ' ';
        str_cpy(b + 3, sm && sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 12);
        if (k) { const aafont_t *f = pl_face(b, 150); cv_text_r(232, f == &AF_L ? PL_CAPY(L, 108) : PL_CAPY(M, 108), f, b, ink, bg); }
        else { const aafont_t *f = pl_face(b, 220); cv_text_on(10, f == &AF_L ? PL_CAPY(L, 12) : PL_CAPY(M, 12), f, b, ink, bg); }
    }
    str_cpy(b, "MORPH ", sizeof b);
    fmt_cat(b, mo * 100 / 127);
    str_cat(b, "%", sizeof b);
    cv_text_on(10, PL_CAPY(M, 108), &AF_M, b, ink, bg);
    (void)to;
}
/* any page left (the engines' EDIT 2 .., the rest of FX): four shapes, each the colour of the knob that moves it: KNOB 1
 * a disc (its size), KNOB 2 a band (its angle), KNOB 3 a halftone (its dots), KNOB 4 confetti in orbit (how many, how
 * far); the knob being turned pulses. Under them the engine's motif: DRUM-S's eight dots, SAMPLER's ovals, GRAIN's
 * grains, EXT's wave. The page's name sets where each lies */
static void pm_sculpt(void)
{
    const page_t *pg = cur_page();
    if (pg->fam == FAM_EDIT) {                          /* (beta41) the engine's own figure */
        pm_engine();
        return;
    }
    uint32_t sd = str_hash(0x9E3779B9u, pg->title) + (pg->fam == FAM_EDIT ? TSEL->engine * 77u : 0u), e = TSEL->engine, i;
    int32_t cx = 70 + (int32_t)(sd % 60u), cy = 60 + (int32_t)(sd >> 8 & 15u), pul = (int32_t)(anim_at / 3u & 255u);
    pul = pul < 128 ? pul : 255 - pul;
    if (pg->fam == FAM_EDIT) {                          /* the motif, faint */
        uint16_t m = ux_mix(T_BG, T_TEXT, 40);   /* ((beta30) stronger) */
        if (e == ENGI_DRUM) for (i = 0; i < 8u; i++) pl_disc(PL_Q(20 + (int32_t)i * 28), PL_Q(116), PL_Q(4), m, 256, 0);
        else if (e == ENGI_SAMPLE) for (i = 0; i < 14u; i++) pl_oval(PL_Q(16 + (int32_t)i * 15), PL_Q(112), PL_Q(4), PL_Q(4 + (int32_t)(pl_hash(i) % 9u)), m, 256);
        else if (e == ENGI_GRAIN) for (i = 0; i < 40u; i++) { uint32_t h = pl_hash(i * 7u + anim_at / 120u); pl_disc(PL_Q((int32_t)(h % 240u)), PL_Q(100 + (int32_t)(h >> 8) % 26), 10 + (int32_t)(h >> 16 & 15u), m, 256, 0); }
        else for (i = 0; i < 80u; i++) pl_disc(PL_Q(3 * (int32_t)i), PL_Q(114) - og_sin((i * 1800u + anim_at * 30u) & 0xFFFFu) * 6 * 16 / 32768, 10, m, 256, 0);
    }
    if (pl_has(2)) {                                    /* KNOB 3: a halftone, its dots as big as its value, a wave through */
        int32_t x, y, hx = 120 + (int32_t)(sd >> 12 & 63u), v = pl_r(2);
        for (y = 10; y < 100; y += 9)
            for (x = hx - 50; x < hx + 70 && x < 238; x += 9) {
                int32_t w = og_sin((uint32_t)(x * 500 + y * 300) + anim_at * 40u) / 2048;   /* (-16 .. 16) */
                int32_t r = 12 + v * 30 / 1000 + w + (pl_card[2].hot ? pul / 12 : 0);
                if (r > 4) pl_disc(PL_Q(x), PL_Q(y), r, pl_ball(2), 256, 3);
            }
    }
    if (pl_has(1)) {                                    /* KNOB 2: a band, its angle */
        uint32_t a = (uint32_t)(pl_r(1) * 32768 / 1000) + 49152u + (sd & 4095u);
        int32_t dx = 110 * og_cos(a & 0xFFFFu) / 32768, dy = 110 * og_sin(a & 0xFFFFu) / 32768;
        pl_band(cx + 30 - dx, cy - dy, cx + 30 + dx, cy + dy, 16 + (pl_card[1].hot ? pul / 16 : 0), pl_ball(1));
    }
    if (pl_has(0))                                      /* KNOB 1: a disc, its size, breathing */
        pl_disc(PL_Q(cx), PL_Q(cy), PL_Q(20 + pl_r(0) * 30 / 1000) + og_sin((anim_at * 20u) & 0xFFFFu) * 24 / 32768 + (pl_card[0].hot ? pul / 2 : 0),
                pl_ball(0), 256, 3);
    if (pl_has(3)) {                                    /* KNOB 4: confetti in orbit */
        int32_t v = pl_r(3), n = 5 + v * 19 / 1000, r = 30 + v * 24 / 1000;
        for (i = 0; i < (uint32_t)n; i++) {
            uint32_t a = i * 65536u / (uint32_t)n + anim_at * 12u;
            int32_t x = cx + r * og_cos(a & 0xFFFFu) / 32768, y = cy + r * og_sin(a & 0xFFFFu) / 32768 * 2 / 3;
            if (i % 3u == 2u) pl_sq(x / 3 * 3, y / 3 * 3, 4, 4, pl_ball(3));
            else pl_disc(PL_Q(x), PL_Q(y), 28 + (pl_card[3].hot ? pul / 8 : 0), pl_ball(3), 256, 3);
        }
    }
}
/* (beta61) HOME TRACKS 2/3, LIFE: the six tracks a ring of balls, each as big as it plays; the four knobs (how much each
 * moves the others) as balls running between them, one stream a knob in its colour, as many and as fast as it is up;
 * STEREO opens the ring wide. All at 0: the ring still, breathing */
C2_FN static void pm_life(void)
{
    int32_t k, j, w = 52 + pl_r(2) * 30 / 1000, sum = pl_r(0) + pl_r(1) + pl_r(2) + pl_r(3), px[NTRK], py[NTRK];
    pl_ground(RM_BLACK);
    for (k = 0; k < (int32_t)NTRK; k++) {
        uint32_t a = (uint32_t)k * 10923u + anim_at * 2u;
        px[k] = 120 + (w + 30) * og_cos(a & 0xFFFFu) / 32768;
        py[k] = 60 + w * og_sin(a & 0xFFFFu) / 32768 * 3 / 4;
    }
    for (k = 0; k < 4; k++) {                           /* the streams: track to track (a knob's pairs) */
        int32_t v = pl_r((uint32_t)k), m = (v + 199) / 200;
        for (j = 0; j < m * 3; j++) {
            uint32_t a = (uint32_t)(j % (int32_t)NTRK), b = (a + 1u + (uint32_t)k) % NTRK, f = (anim_at * (uint32_t)(1 + v / 150) / 4u + (uint32_t)j * 337u) % 1000u;
            pl_disc(PL_Q(px[a] + (px[b] - px[a]) * (int32_t)f / 1000), PL_Q(py[a] + (py[b] - py[a]) * (int32_t)f / 1000), PL_Q(3), pl_ball((uint32_t)k), 256, 0);
        }
    }
    for (k = 0; k < (int32_t)NTRK; k++) {
        int32_t e = pl_env((uint32_t)k), r = 11 + e * 9 / 1000 + (sum ? 0 : og_sin((anim_at * 6u + (uint32_t)k * 9000u) & 0xFFFFu) * 2 / 32768);
        uint16_t c = TRK_COL[k] == RM_BLACK ? RM_CREAM : TRK_COL[k];
        char d[2] = {(char)('1' + k), 0};
        pl_disc(PL_Q(px[k]), PL_Q(py[k]), PL_Q(r), c, 256, 0);
        pl_text_c(px[k], py[k], &AF_S, 0, d, pl_ink(c), c);
    }
}
/* (beta61) HOME TRACKS 3/3, MACROS: each macro a column of balls as tall as it is up, its knob's colour, a big ball on
 * top bobbing; at 0 the big ball rests on the floor */
C2_FN static void pm_mac(void)
{
    int32_t k, y;
    pl_ground(RM_BLACK);
    pl_sq(0, 109, 240, 2, ux_mix(RM_BLACK, RM_CREAM, 18));
    for (k = 0; k < 4; k++) {
        int32_t x = 30 + 60 * k, v = pl_r((uint32_t)k), top = 96 - v * 80 / 1000 + og_sin((anim_at * 7u + (uint32_t)k * 16000u) & 0xFFFFu) * (2 + v / 250) / 32768;
        for (y = 104; y > 8; y -= 9) if (y <= top + 12) pl_disc(PL_Q(x), PL_Q(y), PL_Q(2), ux_mix(RM_BLACK, pl_ball((uint32_t)k), 28), 256, 0);
        for (y = 104; y > top + 12; y -= 9) pl_disc(PL_Q(x + (int32_t)(pl_hash((uint32_t)(y + k * 50) + anim_at / 160u) % 3u) - 1), PL_Q(y), PL_Q(3), pl_ball((uint32_t)k), 256, 0);
        pl_disc(PL_Q(x), PL_Q(top), PL_Q(12), pl_ball((uint32_t)k), 256, 0);
    }
}
#endif /* ! EAR_NOIR */
/* (beta59, the owner: "le hace falta una animacion a arp") ARP: the held notes as a stair of balls, low to high across
 * OCT octaves, each column as tall as its pitch and in its note's colour; a cream ball hops to the column sounding (a
 * CHORD's others lit too). Nothing held: C E G over two octaves, the ball walking up and down them. The MODE on a pill */
#ifndef EAR_NOIR
C2_FN static void pm_arp(void)
{
    static uint32_t hop_t0, hop_to;
    static int32_t hop_x0, hop_y0, hop_x, hop_y;
    const track_t *t = TSEL;
    uint8_t L[16];
    uint32_t n = t->nheld, o = t->p[P_AOCT] > 0 ? (uint32_t)t->p[P_AOCT] : 1u, i, j, N, cur = 0xFFu, lo, sp;
    if (!n) { L[0] = 60; L[1] = 64; L[2] = 67; n = 3; o = 2; }
    else for (i = 0; i < n; i++) {                      /* low to high */
        uint8_t v = t->held[i];
        for (j = i; j && L[j - 1u] > v; j--) L[j] = L[j - 1u];
        L[j] = v;
    }
    if (o > 4u) o = 4u;
    N = n * o > 32u ? 32u : n * o;
    lo = L[0];
    sp = L[n - 1u] + 12u * (o - 1u) - lo;
    if (!sp) sp = 1;
    int32_t W = 224 / (int32_t)N, r = W / 2 - 1 > 7 ? 7 : W / 2 - 1;
    if (r < 2) r = 2;
    pl_ground(RM_BLACK);
    if (!t->nheld) { uint32_t k = fm1_ms / 260u % (2u * N - 2u); cur = k < N ? k : 2u * N - 2u - k; }
    for (i = 0; i < N; i++) {
        uint32_t p = L[i % n] + 12u * (i / n), lit = i == cur || (t->nheld && (p == t->arp_note || p == t->arp_ch[0] || p == t->arp_ch[1] || p == t->arp_ch[2]));
        int32_t x = 8 + W * (int32_t)i + W / 2, top = 136 - 18 - (int32_t)((p - lo) * 100u / sp), y;
        uint16_t c = PL_NI[p % 12u % 7u];
        if (!lit) c = ux_mix(RM_BLACK, c, 55);
        else if (cur == 0xFFu) cur = i;
        for (y = 136; y > top; y -= 2 * r + 3) pl_disc(PL_Q(x), PL_Q(y), PL_Q(r), c, 256, 0);
        pl_disc(PL_Q(x), PL_Q(top), PL_Q(r + 2), c, 256, 0);
        if (i == cur && i != hop_to) { hop_x0 = hop_x; hop_y0 = hop_y; hop_to = i; hop_t0 = fm1_ms; }
        if (i == hop_to) { hop_x = x; hop_y = top - r - 13; }
    }
    if (cur != 0xFFu) {                                 /* the ball: a hop of 140 ms from where it was */
        int32_t u = (int32_t)(fm1_ms - hop_t0), bx = hop_x, by = hop_y;
        if (u < 140 && hop_x0) { bx = hop_x0 + (hop_x - hop_x0) * u / 140; by = hop_y0 + (hop_y - hop_y0) * u / 140 - 28 * 4 * u * (140 - u) / 19600; }
        pl_disc(PL_Q(bx), PL_Q(by), PL_Q(10), RM_CREAM, 256, 0);
    }
    {
        const char *m = str_nth((const char *)N_AMODE, (uint32_t)t->p[P_AMODE]);
        int32_t w = text_w(&AF_S, m) + 16;
        pl_pill(8, PL_YT + 6, w, 18, RM_CREAM, pl_px(8, PL_YT + 6));
        pl_text_f(8 + w / 2, PL_YT + 15, &AF_S, m, RM_BLACK, RM_CREAM);
    }
}
#endif /* ! EAR_NOIR (beta66: NOIR draws it on the grid) */
/* the object's signature: what it shows (it is drawn again when that changes) */
#ifdef EAR_NOIR
/* ============================================================ INK (beta65) ===
 * (the owner: "Tengo un problema de identidad con este firmware, es demasiado colorido ... un camino blanco y negro";
 * "Hace un rediseño completo basado en las referencias ... solo quedate con los knobs y cosas estructurales"; "Esta
 * estetica apocaliptica") every picture in black and white, four figures:
 *   TRAMA   chunky pixels: a field (0 .. 1000) printed as squares on a grid, as big as the field is strong (full: they
 *           join into solid ink); on the night (white on black, faint grid lines) or on paper (black on white)
 *   RAYOS   speed lines: wedges out of a point, sprayed with grain
 *   DOMO    the dome: a black half sphere on the horizon, a white rim, the sky swirling over it, the ground streaking
 *           away from its foot, a spray of light where it touches
 *   GRIETAS cracked glass: white cracks out of the impact, a web between them, on dark grey
 * Every knob moves its figure (ik_v: the four cards, 0 .. 1000); the sound moves it too (ik_e: the track's loudness) */
#define IK_W 0xFFFFu
#define IK_K 0x0000u
static int32_t ik_v[4], ik_e, ik_y0, ik_y1;             /* the knobs, the loudness, the picture's rows */
static uint32_t ik_hit;                                 /* the last hit (anim_at), 0 none */
static uint32_t ik_t;                                   /* (beta65, the owner: "todos los cambios deben ser audioritmicos, con una velocidad
                                                         * baja en reposo y mucha modulacion con los golpes") the pictures' clock: a quarter
                                                         * of the time at rest, faster with the sound, a lurch with each hit (ik_begin) */
static uint16_t ik_g(int32_t pct) { return ux_mix(IK_K, IK_W, pct); }
static int32_t ik_rnd(uint32_t s, int32_t n) { return (int32_t)(pl_hash(s) % (uint32_t)(n > 0 ? n : 1)); }
static int32_t ik_ago(void) { return ik_hit ? (int32_t)(anim_at - ik_hit) : 99999; }
static int32_t ik_kick(int32_t life) { int32_t a = ik_ago(); return a < life ? (life - a) * 1000 / life : 0; }   /* a hit: 1000 .. 0 */
static void ik_ln(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)   /* px, a square pen w wide */
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy), s;
    for (s = 0; s <= n; s++) {
        int32_t x = x0 + (n ? dx * s / n : 0), y = y0 + (n ? dy * s / n : 0);
        if (w <= 1) og_plot(x, y, c, 256); else pl_sq(x - w / 2, y - w / 2, w, w, c);
    }
}
/* TRAMA: cell px cells; style IK_SQ squares on the night (faint grid), IK_PAPER black squares on white, IK_TXT
 * characters (beta65, the owner: "rostros random ... con caracteres"): a ramp of 3 x 5 glyphs, as dense as the field
 * is strong, the faint ones grey; two glyphs a step, one or the other by the cell, now and then swapped */
#define IK_SQ 0
#define IK_PAPER 1
#define IK_SOLID 2                                      /* (the owner: "simplificar ... mucha concentracion de puntos"): 8 px
                                                         * blocks, whole or none */
typedef int32_t (*ik_field_t)(int32_t x, int32_t y);
static void ik_trama(int32_t cell, ik_field_t f, int style)
{
    static const uint8_t B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    int paper = style == IK_PAPER;
    uint16_t ink = paper ? IK_K : IK_W;
    int32_t x, y, cx, cy, cw = cell, ch = cell, solid = style == IK_SOLID;
    pl_ground(paper ? IK_W : IK_K);
    for (y = ik_y0, cy = 0; y < ik_y1; y += ch, cy++)
        for (x = 0, cx = 0; x < 240; x += cw, cx++) {   /* one level a cell, 0 .. 9, dithered; then a glyph or a square */
            int32_t v = f(x + cw / 2, y + ch / 2), q, s;
            if (solid) { if (v >= 500) pl_sq(x, y, cw, ch, IK_W); continue; }
            q = (v * 9 + (int32_t)B[(cy & 3) * 4 + (cx & 3)] * 30) / 1000;
            if (q > 9) q = 9;
            if (q <= 0) {                               /* (the grid under it) */
                if (!((cx | cy) & (cell < 4 ? 3 : 1))) pl_sq(x + cell / 2, y + cell / 2, 1, 1, paper ? ik_g(70) : ik_g(22));
                continue;
            }
            s = q * cell / 9; if (s < 1) s = 1; if (s > cell) s = cell;   /* (the owner: "no le pongas lineas negras entre pixels": full, they touch) */
            pl_sq(x + (cell - s) / 2, y + (cell - s) / 2, s, s, ink);
        }
}
/* the sight: dashed lines through (x, y) across the picture and four corner brackets round it, s px wide */
static void ik_mark(int32_t x, int32_t y, int32_t s)
{
    int32_t i, h = s / 2;
    for (i = 0; i < 240; i += 6) pl_sq(i, y, 3, 1, ik_g(35));
    for (i = ik_y0; i < ik_y1; i += 6) pl_sq(x, i, 1, 3, ik_g(35));
    pl_sq(x - h, y - h, 5, 1, IK_W); pl_sq(x - h, y - h, 1, 5, IK_W);
    pl_sq(x + h - 4, y - h, 5, 1, IK_W); pl_sq(x + h, y - h, 1, 5, IK_W);
    pl_sq(x - h, y + h, 5, 1, IK_W); pl_sq(x - h, y + h - 4, 1, 5, IK_W);
    pl_sq(x + h - 4, y + h, 5, 1, IK_W); pl_sq(x + h, y + h - 4, 1, 5, IK_W);
    pl_sq(x - 2, y, 5, 1, IK_W); pl_sq(x, y - 2, 1, 3, IK_W);   /* (its little T) */
}
/* the field's helpers: a soft blob (strength s at the middle, nothing past r), the sky's grain */
static int32_t ik_blob(int32_t x, int32_t y, int32_t bx, int32_t by, int32_t r, int32_t s)
{
    int32_t dx = x - bx, dy = y - by, d2 = dx * dx + dy * dy;
    return r <= 0 || d2 >= r * r ? 0 : s * (r * r - d2) / (r * r);
}
static int32_t ik_dust(int32_t x, int32_t y, int32_t amt)   /* flickering specks, re-thrown every 160 ms */
{
    uint32_t h = pl_hash((uint32_t)((x >> 3) * 7 + (y >> 3) * 4099) ^ (ik_t / 600u) * 2654435761u);   /* (in patches, not specks; calmer: thrown again each 0.6 s) */
    return (int32_t)(h % 1000u) < amt ? 300 + (int32_t)(h >> 20) % 400 : 0;
}
/* RAYOS: n wedges out of (cx, cy), as long as len px, turned by rot, grain specks over them; on bg, in fg */
C2_FN static void ik_rays(int32_t cx, int32_t cy, int32_t n, int32_t len, uint32_t spd, int32_t grain, uint32_t seed, uint16_t bg, uint16_t fg, int32_t hole)
{   /* (beta65, the owner: "no tendria que girar, deberia ser un efecto de tunel a velocidad") nothing turns: streaks
     * on fixed bearings fly out of the hole, slow and thin far off, faster, longer and wider as they near us (their
     * place squared), spd how fast (its travel kept, so a change of speed never jumps) */
    static uint32_t tr, la;
    int32_t i;
    int16_t q[8];
    uint16_t ob = ux.bg;
    tr += (ik_t - la < 200u ? ik_t - la : 0u) * spd; la = ik_t;
    pl_ground(bg);
    ux.bg = bg;                                         /* (the wedges laid flat, not screened over the ground) */
    n = n * 2;
    for (i = 0; i < n; i++) {
        uint32_t h = pl_hash(seed * 977u + (uint32_t)i * 7919u), a = h & 0xFFFFu;
        int32_t u = (int32_t)((h >> 6) + tr / 8u + (uint32_t)i * 37u) & 1023, u2 = u * u / 1024, w = 50 + (int32_t)(h >> 22 & 127u) + u2 / 3;
        int32_t r0 = PL_Q(hole) + u2 * len * 16 / 1024, r1 = r0 + PL_Q(6) + u2 * len * 16 / 900;
        q[0] = (int16_t)(PL_Q(cx) + r0 * og_cos((a - (uint32_t)w / 3u) & 0xFFFFu) / 32768); q[1] = (int16_t)(PL_Q(cy) + r0 * og_sin((a - (uint32_t)w / 3u) & 0xFFFFu) / 32768);
        q[2] = (int16_t)(PL_Q(cx) + r1 * og_cos((a - (uint32_t)w) & 0xFFFFu) / 32768); q[3] = (int16_t)(PL_Q(cy) + r1 * og_sin((a - (uint32_t)w) & 0xFFFFu) / 32768);
        q[4] = (int16_t)(PL_Q(cx) + r1 * og_cos((a + (uint32_t)w) & 0xFFFFu) / 32768); q[5] = (int16_t)(PL_Q(cy) + r1 * og_sin((a + (uint32_t)w) & 0xFFFFu) / 32768);
        q[6] = (int16_t)(PL_Q(cx) + r0 * og_cos((a + (uint32_t)w / 3u) & 0xFFFFu) / 32768); q[7] = (int16_t)(PL_Q(cy) + r0 * og_sin((a + (uint32_t)w / 3u) & 0xFFFFu) / 32768);
        pl_poly(q, 4, fg, 256);
    }
    ux.bg = ob;
    for (i = 0; i < grain; i++) {                       /* the spray: bg specks on the rays, a few fg ones off them */
        uint32_t h = pl_hash((uint32_t)i * 2654435761u ^ (ik_t / 120u) * 40503u);
        int32_t x = (int32_t)(h % 240u), y = ik_y0 + (int32_t)((h >> 8) % (uint32_t)(ik_y1 - ik_y0));
        if (pl_px(x, y) == fg) pl_sq(x, y, 1 + (int32_t)(h >> 30), 1, bg);
        else if ((h >> 28) < 3u) og_plot(x, y, fg, 256);
    }
    pl_disc(PL_Q(cx), PL_Q(cy), PL_Q(hole / 2 + 2), bg, 256, 0);
}
/* DOMO: the dome R px on the horizon at yh, rings of sky, n streaks, spray specks of light */
C2_FN static void ik_dome(int32_t R, int32_t rings, int32_t n, int32_t spray, int32_t yh)
{
    int32_t i, j, cx = 120, W = R * 5 / 2 + 10;
    pl_ground(IK_K);
    for (i = 0; i < rings; i++) {                       /* the sky: flat rings of dashes, turning (the inner faster) */
        int32_t rx = 34 + i * (200 / (rings + 1)), ry = rx / 5 + 2, m = rx / 2 + 8, cy = yh - R - 14 - i * 2;
        uint32_t rot = ik_t * (uint32_t)(30 - i * 2 > 4 ? 30 - i * 2 : 4);
        uint16_t c = ik_g(100 - i * 70 / (rings + 1));
        for (j = 0; j < m; j++) {
            uint32_t a = (uint32_t)j * 65536u / (uint32_t)m + rot, h = pl_hash((uint32_t)(i * 131 + j));
            int32_t x0, y0, x1, y1;
            if ((h & 3u) == 0u) continue;
            x0 = cx + rx * og_cos(a & 0xFFFFu) / 32768; y0 = cy + ry * og_sin(a & 0xFFFFu) / 32768;
            a += 65536u / (uint32_t)m * (1u + (h >> 4 & 1u)) / 2u;
            x1 = cx + rx * og_cos(a & 0xFFFFu) / 32768; y1 = cy + ry * og_sin(a & 0xFFFFu) / 32768;
            if (y0 < yh - 2 && y1 < yh - 2) ik_ln(x0, y0, x1, y1, 1, c);
        }
    }
    for (i = 0; i < n; i++) {                           /* the ground: streaks out of its foot, coming at us */
        uint32_t h = pl_hash((uint32_t)i * 7919u + 17u);
        int32_t xa = cx + ((int32_t)(h & 255u) - 128) * W / 128, xb = cx + (xa - cx) * 4 + (int32_t)(h >> 8 & 63u) - 32;
        int32_t L = ik_y1 - yh, sp = 10 + (int32_t)(h >> 16 & 15u), off = (int32_t)((ik_t * (uint32_t)(20 + ik_e / 25) / 400u + (h >> 20)) % (uint32_t)sp);
        int32_t t;
        for (t = off - sp; t < L; t += sp) {
            int32_t ta = t < 0 ? 0 : t, tb = t + sp * (2 + (int32_t)(h >> 26 & 3u)) / 5;
            if (tb > L) tb = L;
            if (tb <= ta) continue;
            ik_ln(xa + (xb - xa) * ta / L, yh + ta, xa + (xb - xa) * tb / L, yh + tb, 1 + tb * 3 / L, ik_g(55 + 45 * tb / L));
        }
    }
    for (i = 0; i < spray; i++) {                       /* the light where it stands */
        uint32_t h = pl_hash((uint32_t)i * 40503u ^ (ik_t / 140u) * 2654435761u);
        int32_t u = (int32_t)(h & 1023u) - 512, dx = u * (u < 0 ? -u : u) / 512 * W / 512, k = W - (dx < 0 ? -dx : dx);
        int32_t dy = (int32_t)(h >> 10 & 31u) * k / W / 2 - (int32_t)(h >> 16 & 15u) * k / W;
        pl_sq(cx + dx, yh + dy, 1 + (int32_t)(h >> 30), 1, IK_W);
    }
    pl_sq(cx - R - R / 3, yh - 1, 2 * R + R * 2 / 3, 3, IK_W);
    pl_disc(PL_Q(cx), PL_Q(yh), PL_Q(R + 2), IK_W, 256, 0);   /* (its rim) */
    pl_disc(PL_Q(cx), PL_Q(yh), PL_Q(R), IK_K, 256, 0);
    pl_sq(cx - R - 3, yh + 2, 2 * R + 6, R + 4, IK_K);  /* (below the horizon: none of it) */
    for (i = 0; i < 12; i++) {                          /* (its foot hidden by the light) */
        uint32_t h = pl_hash((uint32_t)i * 977u + ik_t / 140u);
        pl_sq(cx - R + (int32_t)(h % (uint32_t)(2 * R)), yh + 1 + (int32_t)(h >> 12 & 3u), 2 + (int32_t)(h >> 16 & 7u), 1, IK_W);
    }
}
/* (beta65, the owner: "sobre todo pantallas de glitches negros"; then the datamosh references) the glitch over a
 * picture: rows slipped sideways, blocks of it copied from elsewhere (the datamosh), bars smeared across with drips
 * under them, blocks of stripes and of checks, grey bands; ink the bars' (white on the night, black on paper); bars a
 * barcode along the bottom; amt 0 .. 1000 how much (a hit: more), thrown again every 110 ms */
C2_FN static void ik_glitch(int32_t amt, int bars, uint16_t ink)
{
    uint32_t sd = ik_t / 110u * 2654435761u, h;
    int32_t i, n, y, H = ik_y1 - ik_y0;
    amt = amt * GM_CALM / 100;                          /* (beta80: calmer) */
    if (amt > 1000) amt = 1000;
    n = 1 + amt / 140;
    for (i = 0; i < n; i++) {                           /* slips: a band of rows moved sideways */
        int32_t hh, dx, r;
        h = pl_hash(sd + (uint32_t)i * 977u);
        y = ik_y0 + (int32_t)(h % (uint32_t)H); hh = 8 + (int32_t)(h >> 12 & 15u); dx = (int32_t)(h >> 16 & 63u) - 32;
        for (r = y; r < y + hh && r < ik_y1; r++) {
            uint16_t *row = cv_px + (uint32_t)(r + cv_oy) * cv_w;
            int32_t c;
            if (dx > 0) for (c = 239; c >= dx; c--) row[c] = row[c - dx];
            else if (dx < 0) for (c = 0; c < 240 + dx; c++) row[c] = row[c - dx];
        }
    }
    n = 1 + amt / 90;
    for (i = 0; i < n; i++) {                           /* smears: bars, drips under them */
        int32_t x, w, hh, k;
        h = pl_hash(sd ^ (uint32_t)(i + 1) * 40503u);
        x = (int32_t)(h % 200u) - 20; w = 30 + (int32_t)(h >> 8 & 127u) + amt / 8; hh = 1 + (int32_t)(h >> 15 & 3u);
        y = ik_y0 + (int32_t)((h >> 18) % (uint32_t)(H - 20));
        pl_sq(x, y, w, hh, ink);
        for (k = x + (int32_t)(h >> 26 & 7u); k < x + w; k += 3 + (int32_t)(pl_hash(h + (uint32_t)k) & 7u))
            pl_sq(k, y + hh, 1, 2 + (int32_t)(pl_hash(h ^ (uint32_t)k) & 7u), ink);
    }
    if (bars) {                                         /* the barcode */
        int32_t x = 0, top = ik_y1 - 16 - amt / 60;
        for (i = 0; x < 240; i++) {
            int32_t w;
            h = pl_hash((uint32_t)i * 7919u + (amt > 300 ? sd : 0u));
            w = 1 + (int32_t)(h & 7u) * (h >> 3 & 1u ? 1 : 3) / 2;
            if (h >> 4 & 1u) pl_sq(x, top + (int32_t)(h >> 8 & 3u) * 2, w, ik_y1 - top, ink);
            x += w + 1 + (int32_t)(h >> 12 & 3u);
        }
    }
}
/* how much the sound throws the glitch: the hit (fading in 400 ms) and the loudness */
static int32_t ik_shake(void) { return ik_kick(400) * 7 / 10 + ik_e / 3; }
/* a label on a black block (structure: what the picture is of), top left */
static void ik_label(const char *s, const char *sub)
{
#ifdef EAR_LED                                          /* (LED: the words on the picture, a ring of dark round them) */
    {
        int32_t le = led_text(3, ik_y0 + 3, s, LED_W, LED_0, 1);
        if (sub && sub[0]) led_text(le + 18, ik_y0 + 3, sub, LED_W, LED_0, 1);
        return;
    }
#endif
    const aafont_t *f = pl_face(s, 150);
    int32_t y0 = ik_y0, w = text_w(f, s) + 12, h = f == &AF_L ? 30 : 22, e;
    pl_sq(0, y0, w, h, IK_K);
    e = cv_text_on(6, f == &AF_L ? PL_CAPY(L, y0 + 15) : PL_CAPY(M, y0 + 11), f, s, IK_W, IK_K);
    if (sub && sub[0]) {
        int32_t sw = text_w(&AF_S, sub) + 10;
        pl_sq(e + 4, y0, sw, 16, IK_W);
        cv_text_on(e + 9, PL_CAPY(S, y0 + 8), &AF_S, sub, IK_K, IK_W);
    }
}
/* (beta85, the owner: "las letras de los engines y nombres de presets estan chicos") over every page of a track's
 * sound: a black band, the engine on a white tag, the sound's name twice as big as M beside it (each px of M four) */
static void ik_big(int32_t x0, int32_t cy, const char *s)
{
    uint8_t m[20][16];
    int32_t tw = text_w(&AF_M, s), x, y, ry = cy - 10;
    if (tw > 127) tw = 127;
    memset(m, 0, sizeof m);
    pl_sq(0, ry, 128, 20, IK_K);
    cv_text_on(0, PL_CAPY(M, ry + 10), &AF_M, s, IK_W, IK_K);
    for (y = 0; y < 20; y++)
        for (x = 0; x < tw; x++)
            if (ry + y >= 0 && ry + y < (int32_t)cv_h && PL_LUM(swap16(cv_px[(uint32_t)(ry + y) * cv_w + (uint32_t)x])) > 128)
                m[y][x >> 3] |= (uint8_t)(0x80u >> (x & 7));
    pl_sq(0, ry, 128, 20, IK_K);
    for (y = 0; y < 20; y++)
        for (x = 0; x < tw; x++)
            if (m[y][x >> 3] >> (7 - (x & 7)) & 1) pl_sq(x0 + 2 * x, cy + 2 * (y - 10), 2, 2, IK_W);
}
#define IK_BAND 36
static void ik_ident(void)
{
    const track_t *t = TSEL;
    const engine_t *e = trk_engp(t);
    const char *en = e == &ENG_DRUM ? "KIT" : e->name;
    char nm[20];
    int32_t ew, x, tw;
    sound_name(t, nm);
    if (!nm[0]) str_cpy(nm, en, sizeof nm);
    pl_sq(0, 0, 240, IK_BAND, IK_K);
    ew = text_w(&AF_M, en) + 10;
    x = ew + 8;
    tw = text_w(&AF_M, nm);
    if (x + 2 * tw <= 238)
        ik_big(x, IK_BAND / 2, nm);
    else {
        text_fit(nm, sizeof nm, nm, &AF_L, 236 - x);
        cv_text_on(x, PL_CAPY(L, IK_BAND / 2), &AF_L, nm, IK_W, IK_K);
    }
    pl_sq(0, 6, ew, IK_BAND - 12, IK_W);
    cv_text_on(5, PL_CAPY(M, IK_BAND / 2), &AF_M, en, IK_K, IK_W);
    pl_sq(0, IK_BAND - 1, 240, 1, ik_g(40));
}

/* (beta66, the owner: "que noir muestre claramente que pasa en cada pagina, mientras tocas o giras knobs deberia
 * dibujarse en la pantalla el nombre") a caption across the picture: the knob turning, its name and its value (the value
 * on paper); else what the track just played, its sound and its note. Black band, white type, across the middle */
static uint32_t sh_at, sh_k;                             /* (the shout: when, which track) */
static void ik_say(const char *a, const char *b)       /* (the owner: "tapa toda la visualizacion, arriba mas chico") */
{
#ifdef EAR_LED                                          /* (LED: the value twice as big, bottom right of the picture, over it) */
    {
        const char *v = b[0] ? b : a;
        int32_t sc = led_w(v, 2) <= 240 ? 2 : 1, w = led_w(v, sc) + 9;
        pl_sq(240 - w, (int32_t)cv_h - 7 * 3 * sc - 12, w, 7 * 3 * sc + 12, LED_0);   /* (UI-clear: on a dark block, the
                                                         * picture under it no longer tangling with the number) */
        led_text(240 - led_w(v, sc), (int32_t)cv_h - 7 * 3 * sc - 6, v, LED_W, LED_0, sc);
        return;
    }
#endif
    int32_t e;
    pl_sq(0, 0, 240, 24, IK_K);                         /* (beta66: "agrandar bastante numeros y letras": AF_L) */
    pl_sq(0, 24, 240, 1, IK_W);
    e = cv_text_on(5, PL_CAPY(L, 12), &AF_L, a, IK_W, IK_K);
    if (b[0]) {
        int32_t w = text_w(&AF_L, b) + 10;
        pl_sq(e + 6, 1, w, 22, IK_W);
        cv_text_on(e + 11, PL_CAPY(L, 12), &AF_L, b, IK_K, IK_W);
    }
}
/* (the owner: "lo que tocas se vea en la pantalla con letras grandes en glitch, pero un instante") the sound just
 * played, its name large on a black slab for 260 ms, torn: bands of it thrown sideways, less as it goes */
static void ik_shout(const char *a, uint32_t age, uint32_t sd)
{
#ifdef EAR_LED                                          /* (LED: the name big in the middle, a moment) */
    {
        int32_t sc = led_w(a, 2) <= 240 ? 2 : 1;
        (void)age; (void)sd;
        led_text((240 - led_w(a, sc)) / 2, ((int32_t)cv_h - 21 * sc) / 2, a, LED_W, LED_0, sc);
        return;
    }
#endif
    int32_t w = text_w(&AF_L, a), h = AF_L.h, S = w * 3 <= 228 ? 3 : w * 2 <= 228 ? 2 : 1, x0, y0, x, y, r, c, k, amp = 18 - (int32_t)age * 16 / 260;
    x0 = (240 - w * S) / 2; y0 = ((int32_t)cv_h - h * S) / 2 - 4;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    pl_sq(x0 - 6, y0 - 4, w * S + 12, h * S + 8, IK_K);
    cv_text_on(x0, y0, &AF_L, a, IK_W, IK_K);
    for (y = h - 1; y >= 0; y--)                         /* (blown up in place, from the far corner: its pixels big and
                                                         * hard, black or white, as the grid's) */
        for (x = w - 1; x >= 0; x--) {
            uint16_t v = cv_px[(uint32_t)(y0 + y) * cv_w + (uint32_t)(x0 + x)], u = (uint16_t)(v >> 8 | v << 8);
            int32_t i2, j2;
            v = (u >> 5 & 63u) >= 32u ? 0xFFFFu : 0u;
            for (j2 = 0; j2 < S; j2++) for (i2 = 0; i2 < S; i2++)
                if (y0 + y * S + j2 < (int32_t)cv_h && x0 + x * S + i2 < 240) cv_px[(uint32_t)(y0 + y * S + j2) * cv_w + (uint32_t)(x0 + x * S + i2)] = v;
        }
    for (k = 0; k < 6; k++) {                           /* (bands thrown sideways, less as it goes) */
        uint32_t hh0 = pl_hash(sd + (uint32_t)k * 977u);
        int32_t yb = y0 + (int32_t)(hh0 % (uint32_t)(h * S)), hh = 2 + (int32_t)(hh0 >> 8 & 7u), dx = ((int32_t)(hh0 >> 12 & 63u) - 32) * amp / 32;
        for (r = yb; r < yb + hh && r < (int32_t)cv_h; r++) {
            uint16_t *row = cv_px + (uint32_t)r * cv_w;
            if (dx > 0) for (c = (int32_t)cv_w - 1; c >= dx; c--) row[c] = row[c - dx];
            else if (dx < 0) for (c = 0; c < (int32_t)cv_w + dx; c++) row[c] = row[c - dx];
        }
    }
}
/* ---------------------------------------------------------------- the pages --- */
/* HOME TRACKS (beta65, the owner: "rostros random"; then the owner's references, "toma esta como referencia"): a
 * portrait on paper, always moving: slowly zooming in or out round its eyes, and every four seconds turning
 * into the next (the morph): a mosaic, a pixel bust, one in ink dots, one in buttons, an eye; a
 * black dot a cell as big as the dark there; a hit (and DELAY) slips some rows; the track picked's knobs: LEVEL how
 * dark, PAN where it stands (and which way it faces), DELAY the rows slipping, SPACE the specks round it; the six
 * tracks' numbers under it */
static const uint8_t FC_DAT[4520] = {   /* each picture 64 rows: a bit a cell, or (FC_PAP & 2) its edges row by row (see fc_row) */
    0x10,0x94,0x46,0x2A,0xB6,0x1A,0x08,0x44,0x4A,0x0A,0x19,0x6C,0x23,0x20,0x8C,0x32,0x98,0x88,0x94,0x22,0xA0,0x94,0x32,0xA0,
    0x88,0x8A,0xE7,0x36,0xD8,0x83,0x11,0x31,0x11,0x28,0x4A,0x11,0x26,0x73,0x9A,0x6B,0x50,0xDE,0xE4,0x44,0x18,0x9F,0x88,0x88,
    0xC4,0x33,0x88,0xF8,0x80,0xF8,0x8C,0x14,0x79,0x2C,0x24,0x08,0xF9,0x24,0x14,0x79,0x44,0x24,0xF9,0x28,0x8C,0x34,0x88,0xF9,
    0x10,0x94,0x25,0x79,0x20,0x8C,0x65,0x60,0xD0,0xC8,0x88,0x88,0x8C,0x65,0x08,0xC0,0xF8,0x78,0xA0,0x98,0x8C,0x85,0xE0,0x90,
    0xA8,0x88,0xA0,0x98,0x88,0x8C,0x76,0x10,0xA0,0x88,0xF8,0xA0,0x88,0x90,0x8C,0xA6,0x28,0xA0,0x88,0x90,0x90,0x88,0x90,0xB0,
    0x88,0x8C,0x96,0x88,0xA8,0x98,0x98,0x90,0xC0,0x89,0x08,0x8C,0x96,0x90,0x98,0x88,0x88,0x89,0x12,0x41,0x08,0x8C,0xB7,0x20,
    0x88,0x88,0x88,0x89,0x88,0x88,0x88,0xA0,0x89,0x8C,0x77,0x21,0x0A,0x8B,0x98,0x91,0x09,0x0C,0x57,0x87,0x90,0x8A,0x0D,0x08,
    0xAC,0x47,0x08,0x97,0x88,0xAA,0x0C,0x47,0x87,0x97,0x89,0x90,0x92,0x0C,0x67,0x10,0x8A,0x0F,0x21,0x09,0x89,0x6D,0x91,0x9D,
    0xE7,0x39,0x8A,0xE2,0x61,0xF0,0xF3,0x11,0x32,0x8A,0xE1,0x11,0x51,0xF1,0x04,0x51,0x8E,0xE2,0x61,0xF1,0x01,0x11,0x11,0x21,
    0x21,0x8A,0xD1,0x11,0x71,0xF1,0x01,0x11,0x88,0xE1,0x71,0xF1,0x11,0x71,0x88,0xD1,0xA1,0xF0,0xF1,0x11,0x86,0xE1,0xF1,0xA1,
    0x71,0x84,0xF1,0x71,0xF0,0xF1,0x84,0xD1,0xF1,0xA1,0x80,0x88,0xC1,0xB1,0xE1,0x91,0x80,0x84,0xC1,0xF1,0x91,0x82,0xF1,0x71,
    0x82,0xF2,0x61,0x82,0xB1,0x82,0xF3,0x11,0x82,0xF2,0x41,0x80,0x00,0xFF,0xFF,0xD3,0xFF,0xFF,0xFF,0xFF,0xFA,0x97,0x7B,0x77,
    0x7F,0xFF,0x00,0x23,0xBF,0x7F,0x7D,0xAA,0x00,0x25,0x4F,0xDF,0xFE,0x80,0x02,0x80,0x1D,0xDF,0xFD,0x00,0x80,0x00,0x5F,0xDE,
    0xE8,0x10,0x05,0x00,0xF6,0xFF,0x80,0x02,0xA8,0x09,0xFF,0xFE,0x20,0x29,0x40,0x0B,0x6F,0xC0,0x00,0x00,0x80,0x0F,0xFF,0xC0,
    0x08,0x00,0x01,0x2D,0xF8,0x00,0x00,0x52,0x80,0x3D,0xF0,0x42,0x00,0x10,0x10,0xFF,0xE0,0x00,0x12,0xB8,0x0D,0x7D,0x00,0x84,
    0x15,0xA0,0x0B,0xBC,0x08,0x01,0x5F,0x92,0x0F,0xE1,0x00,0x12,0xDE,0x90,0x77,0xD0,0x02,0x2D,0x78,0x50,0xFE,0x00,0x06,0xBF,
    0xF8,0x83,0xFC,0x00,0x0D,0xBD,0xC0,0x1B,0xF8,0x01,0x5D,0xFF,0x00,0x3F,0x60,0x10,0xAD,0xFE,0x12,0xFF,0xC2,0x12,0xE8,0xF0,
    0x0F,0x7E,0x02,0x26,0xC9,0xE0,0x2F,0xF8,0x52,0x4D,0x95,0x00,0xEF,0xA0,0x00,0x9D,0x5F,0x02,0xFF,0xC6,0x29,0x69,0xEC,0x0F,
    0xFE,0x02,0x13,0xC5,0x70,0x7D,0xFA,0x51,0x0F,0x95,0xE0,0xDF,0xB0,0x11,0x3F,0x5F,0x0B,0xFF,0x85,0x22,0xFD,0x7E,0x2F,0xFE,
    0x82,0x43,0xF7,0xF0,0xFF,0xF8,0x50,0xAB,0xFF,0xEB,0xFF,0xB4,0x14,0x3F,0xBF,0xBF,0xBF,0xCA,0x84,0xBF,0xFF,0xFF,0xFF,0xC0,
    0xA7,0xFF,0x7F,0xFF,0xFE,0x28,0x47,0xFF,0x7E,0xFF,0xFA,0x14,0x3F,0xFF,0xFF,0xDE,0x82,0x05,0x7F,0xEF,0xFD,0xFE,0x05,0x42,
    0xFF,0xF6,0xFF,0xFC,0x40,0x77,0xFF,0x7F,0x7F,0xA0,0x54,0x0D,0xFF,0xDF,0xFE,0x00,0x00,0x05,0xDD,0xFF,0x7C,0x0A,0x4A,0xAF,
    0xFF,0xF7,0xE0,0x02,0x2F,0xFF,0x7D,0xFE,0x80,0x22,0x0F,0xFF,0xBF,0xFE,0x00,0x22,0xAD,0xDB,0xFB,0xC0,0x22,0x25,0xFB,0x9F,
    0xBF,0x00,0x02,0x3B,0xB4,0xFB,0xFC,0x00,0x02,0x3F,0x78,0x3F,0xD0,0x00,0x03,0x6B,0xA0,0x7F,0xC0,0x21,0x22,0x1A,0x00,0xEF,
    0x00,0x00,0x22,0x78,0x02,0xFC,0x00,0x00,0x02,0xE0,0x03,0xF0,0x00,0x00,0x05,0x80,0x1F,0x40,0x01,0x00,0x9A,0x00,0x3F,0x08,
    0x00,0x00,0x10,0x00,0xFC,0x84,0x00,0x45,0x20,0x03,0xB0,0x40,0x08,0x00,0x00,0x1F,0xC2,0x20,0x81,0x00,0x00,0x3F,0x21,0x28,
    0x40,0x00,0x00,0xDC,0x10,0x04,0x40,0x00,0x03,0xF5,0x15,0x44,0x00,0x00,0x1F,0xC1,0x00,0x00,0x00,0x82,0x3D,0x20,0xBC,0x7F,
    0x21,0xBC,0x6C,0x44,0x47,0x61,0x3C,0x6D,0x8A,0xA2,0x3C,0x5C,0x44,0x45,0x8A,0xE0,0xBC,0x57,0xC6,0xA1,0x3C,0x4C,0x47,0xC6,
    0xE0,0xBC,0x4F,0xC7,0x84,0x17,0x8F,0xF8,0x91,0x86,0x00,0x1C,0x0E,0x83,0x20,0x60,0x32,0x0C,0x80,0x0C,0x80,0x00,0x33,0x90,
    0x74,0x33,0x90,0xC8,0x3B,0x91,0x09,0x3E,0x28,0xCC,0x06,0x4C,0x82,0x19,0x3C,0x4C,0x92,0x09,0x62,0x0C,0xEF,0x14,0x22,0x10,
    0x9E,0x3A,0x50,0x44,0x18,0x81,0x11,0x89,0x89,0x11,0xE4,0x26,0x22,0x66,0x23,0x09,0xE4,0x2C,0x4C,0x08,0x8F,0x21,0x22,0x22,
    0x22,0x20,0x04,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3F,0xA0,0x00,0x00,0x00,0x0A,0xAA,
    0x80,0x00,0x00,0x00,0x5F,0xD2,0x00,0x00,0x00,0x7F,0xFF,0xF0,0x00,0x00,0x09,0xFF,0xFD,0x00,0x00,0x00,0xFF,0xFF,0xFA,0x00,
    0x00,0x7F,0xFF,0xFF,0xF0,0x00,0x03,0xDF,0xFF,0xFE,0x00,0x00,0xB7,0x55,0xBF,0xF4,0x00,0x2F,0x92,0x25,0x7F,0x40,0x01,0x56,
    0x08,0xAA,0xF4,0x00,0x3B,0x0A,0x21,0x5A,0xC0,0x09,0xC8,0x00,0x00,0x5D,0x00,0x58,0x00,0x00,0x15,0xC0,0x0B,0x52,0x00,0x00,
    0x2D,0x00,0xD4,0x00,0x00,0x09,0x68,0x0E,0x80,0x00,0x12,0x1A,0x81,0xB5,0x54,0x84,0x44,0xB0,0x0E,0x8A,0x40,0x12,0x95,0xA5,
    0xEA,0x50,0x01,0x52,0xB4,0x0E,0xB6,0xF4,0x95,0x57,0x85,0xEA,0xDD,0x02,0xDA,0xAE,0x2F,0x6F,0xE9,0x35,0x5F,0x81,0xD5,0xFD,
    0x89,0xE9,0x5E,0x5E,0x76,0xEA,0xB5,0x5F,0xC2,0xD5,0xFE,0x8A,0xF2,0x7C,0x16,0x02,0x12,0x55,0x55,0xC4,0xCA,0xAC,0x8A,0xA9,
    0x7A,0x2E,0x09,0x42,0x55,0x55,0xC0,0x84,0x01,0x08,0x00,0xB4,0x0A,0x00,0x04,0x40,0x15,0x82,0x40,0x12,0x12,0x90,0xA8,0x01,
    0x08,0x14,0x80,0x00,0x00,0x84,0x02,0xAA,0x01,0x50,0x02,0x00,0x91,0x44,0x40,0x80,0x88,0x20,0xAA,0x00,0x80,0x02,0x10,0x29,
    0x41,0x04,0x00,0x84,0x09,0x22,0x82,0x08,0x01,0x08,0x04,0x82,0x0A,0x00,0x82,0x2A,0x12,0x09,0x00,0x01,0x08,0xAD,0x4A,0x00,
    0x00,0x04,0x2B,0xB6,0x04,0x40,0x01,0x15,0x5D,0xAA,0x20,0x00,0x04,0x96,0x54,0x10,0x00,0x01,0x2A,0xAA,0x28,0xA0,0x00,0x02,
    0x55,0x54,0x50,0x00,0x02,0xBA,0xA4,0x92,0x40,0x00,0x05,0x69,0x02,0x90,0x00,0x01,0x5B,0x4A,0x8A,0x40,0x00,0xAB,0xFE,0x13,
    0x52,0x00,0x05,0xFF,0xDA,0xAF,0x40,0x01,0x37,0xEC,0x8B,0xA8,0x00,0x1F,0xFF,0xFF,0x6F,0xB0,0x02,0xFD,0xFF,0xBF,0xEE,0x00,
    0x1F,0x7F,0xFF,0xFF,0xE0,0x07,0xFF,0xFF,0xFB,0xB7,0x40,0x5F,0xFF,0xFD,0xFF,0xF0,0x07,0xFD,0xFF,0x7F,0x5F,0x40,0x7F,0xFD,
    0xDF,0xDF,0xF5,0x0F,0xFB,0x7E,0xD6,0xAF,0xE4,0x12,0x55,0x25,0x55,0x54,0x00,0x00,0x00,0x00,0x00,0x00,0x84,0xF1,0xB1,0xA1,
    0x59,0x62,0xCB,0x22,0x3C,0x44,0x99,0x91,0x98,0x89,0x49,0x51,0x90,0x4C,0xA7,0x05,0x06,0xAC,0x44,0x00,0xA1,0x65,0x16,0x22,
    0xC0,0x42,0xA2,0x9D,0x4D,0xC7,0xC5,0x05,0xCD,0x62,0x1D,0x8B,0xC7,0x05,0xCD,0x40,0x54,0x33,0x39,0x79,0x21,0x34,0x23,0x40,
    0xF9,0x64,0x12,0x79,0xD0,0x11,0x09,0xE2,0x64,0xE5,0x03,0xE2,0x71,0x49,0x62,0xE8,0x6A,0x89,0xE2,0x91,0x20,0x45,0x64,0xBE,
    0x2C,0xC2,0x42,0x56,0x50,0xA0,0x65,0x5E,0x49,0x12,0x06,0x46,0x2D,0xE4,0x8C,0x24,0x50,0x90,0xE2,0x6C,0xBE,0x48,0xAB,0x10,
    0x44,0xCB,0xE4,0x88,0xE3,0x09,0x69,0xE4,0x88,0x85,0x42,0xA4,0x58,0x00,0x41,0x79,0xE0,0x88,0x45,0x1F,0x35,0x28,0x85,0x21,
    0x2A,0x1F,0x26,0x28,0x85,0x69,0x1F,0x18,0x1C,0x32,0x52,0x00,0x4A,0x8A,0x58,0x53,0xF1,0x83,0x23,0x44,0x35,0x48,0xC5,0x00,
    0x06,0x80,0x11,0x11,0xBE,0x2E,0xA2,0xA4,0x91,0x51,0xA4,0x3E,0x28,0xA4,0x88,0x31,0x11,0xA2,0x7E,0x21,0x04,0x91,0x12,0x23,
    0xE2,0x35,0x64,0x91,0x58,0x63,0x84,0xA5,0xA2,0x70,0xD8,0x63,0xE4,0x42,0x60,0x00,0xB0,0x9B,0xE4,0x84,0x50,0xDC,0x23,0xE4,
    0x24,0x30,0x5E,0x23,0xE4,0x11,0x1E,0x22,0xA2,0xA3,0xC2,0xB1,0x5E,0x22,0xA2,0x85,0x22,0x82,0xA5,0x85,0x52,0x33,0xC4,0x8C,
    0xC8,0xCC,0x8C,0xC8,0xCD,0x2C,0x42,0xAC,0xB0,0x9E,0x3C,0x44,0x20,0x20,0xBC,0x48,0x61,0x35,0x4C,0x97,0x37,0x51,0x1A,0x48,
    0x46,0x26,0x50,0x92,0xBA,0x8B,0x96,0x21,0xA0,0x7C,0x4C,0x88,0xE2,0x20,0xD4,0x60,0x4D,0xE2,0x9D,0x10,0xA0,0x89,0x08,0xA2,
    0x16,0x34,0x8C,0x88,0xA1,0x8E,0x3C,0x3D,0x1C,0x62,0x8D,0xE8,0x94,0x44,0x5C,0xA2,0x09,0x08,0x6D,0x74,0x4A,0x4C,0xA2,0x82,
    0x22,0x84,0xD0,0x48,0x90,0x4C,0x45,0xAC,0x26,0x31,0x18,0x22,0x24,0x22,0x86,0x48,0x29,0x14,0x22,0x82,0x84,0x74,0x65,0x09,
    0xE1,0xF8,0x63,0x08,0xA2,0xBE,0x2D,0x0D,0x7A,0x42,0x85,0x10,0x64,0x22,0x3E,0x1F,0x25,0x11,0x02,0xEB,0x04,0x43,0x0C,0xE3,
    0x65,0x85,0x10,0xE3,0x48,0x8A,0x65,0x14,0xE2,0x48,0x88,0x82,0xC7,0x18,0xE2,0x42,0xEA,0x62,0xA8,0x65,0x10,0xC5,0x14,0x8C,
    0x65,0x0C,0xCA,0x7E,0x2E,0x23,0x08,0xDE,0x3E,0x63,0x0C,0x62,0x5E,0x3C,0x83,0x10,0x64,0x3E,0x3C,0x22,0x25,0x10,0xA2,0x34,
    0xF8,0x46,0x21,0x9A,0x02,0x29,0x26,0xB6,0xB6,0x19,0x4C,0x7C,0x64,0x46,0x11,0x4C,0x7C,0x6E,0x19,0xC8,0x5E,0x2E,0x21,0xC8,
    0x5A,0xD8,0x86,0x1A,0x5E,0xCC,0x46,0x12,0xBC,0x51,0x46,0x22,0xA2,0x0C,0x45,0x06,0x1A,0xA5,0x99,0x06,0x22,0xE0,0x48,0x95,
    0x86,0x13,0x3C,0x45,0x86,0x1A,0xC4,0xB9,0x88,0x10,0x4C,0x6E,0xA1,0x2C,0xFC,0x4C,0xC0,0x41,0x25,0x80,0x26,0x48,0x09,0x6A,
    0x46,0xD8,0x37,0x05,0xE2,0x27,0x00,0x20,0x80,0xA0,0xB8,0x62,0x88,0x68,0xA4,0x5C,0x64,0x63,0x08,0x6C,0xA8,0x54,0x68,0x6C,
    0x40,0x00,0x48,0x10,0x24,0x0C,0x6C,0x68,0x90,0xE0,0xAC,0x5C,0x7D,0x00,0x65,0x0C,0x6C,0xA8,0x54,0xA4,0x6C,0x58,0x60,0x58,
    0x7C,0xC4,0x44,0x08,0x14,0x04,0xB1,0x8E,0x14,0x8B,0x14,0x15,0x0A,0x94,0x0B,0x8A,0x97,0x94,0x89,0x84,0x21,0x08,0x04,0x00,
    0x89,0x04,0x88,0x60,0x4C,0x21,0x51,0xC1,0x38,0xC1,0x49,0x30,0xC0,0xB0,0xB8,0xE1,0xF8,0xC8,0x90,0x10,0x40,0x02,0x91,0x88,
    0x88,0x92,0x82,0x17,0x34,0x90,0x89,0x00,0x20,0xCD,0xB4,0x04,0x92,0x20,0x81,0x6D,0xA4,0xA4,0x89,0x00,0x41,0x56,0x68,0x09,
    0x18,0xD6,0x0E,0x09,0xCD,0x8D,0x0D,0x8D,0x4D,0x05,0x53,0xC6,0x0E,0x60,0x3C,0x61,0x11,0x8D,0xCD,0x8D,0x49,0x8D,0x4C,0xC9,
    0x4C,0xDB,0x56,0x50,0x3C,0x88,0xDD,0x0D,0x8D,0x49,0x8D,0x4C,0xC9,0x3A,0x1C,0x94,0x08,0x02,0x5B,0x24,0x1E,0x5A,0x68,0xA6,
    0xA6,0xA6,0xA6,0x46,0x5E,0x24,0x6F,0x14,0x1E,0x6E,0x48,0x68,0xA6,0x9E,0x49,0x08,0x1E,0x90,0x3E,0x52,0x16,0x08,0x3D,0xC4,
    0x00,0x08,0x48,0x40,0xF6,0xE1,0x58,0x60,0x42,0xF6,0x73,0x78,0xA6,0x27,0x83,0x72,0xF4,0x87,0x89,0x86,0x28,0x37,0x45,0x91,
    0xA1,0xF1,0x01,0x61,0x71,0x31,0x42,0x8D,0x49,0x85,0x38,0x28,0x37,0x36,0x56,0x34,0x92,0x42,0x53,0x33,0x3F,0x17,0x45,0x52,
    0x0A,0x4C,0xCB,0x2A,0x98,0x85,0x55,0x14,0x99,0x01,0x35,0x81,0x6A,0x85,0xA0,0x2E,0x13,0x00,0x29,0x4A,0x2D,0xA4,0x81,0x42,
    0xDA,0xA0,0xA4,0x92,0x2D,0xB4,0x5B,0x45,0x02,0x48,0x0A,0x00,0xB0,0xAB,0x80,0x51,0x4B,0x6D,0x52,0x84,0x0A,0x55,0xB5,0x40,
    0x08,0x0B,0x68,0x52,0xA9,0x48,0x25,0x88,0x9C,0x70,0x9C,0x94,0xE8,0xA0,0x6C,0x4C,0x5C,0x7C,0xA4,0x4B,0x40,0xA5,0x00,0x28,
    0x05,0x2D,0xA0,0x25,0x00,0xDC,0x70,0x9C,0xD0,0xAC,0x9C,0x6C,0xCC,0x58,0x8A,0x2A,0xAA,0x8A,0x24,0x90,0x14,0x0D,0x94,0x12,
    0x16,0x0C,0x17,0x88,0x0C,0x0C,0x65,0x0D,0x93,0x92,0x96,0x0C,0x10,0x55,0x50,0x88,0xF1,0x41,0xF1,0x11,0xC1,0x92,0x82,0xF3,
    0x31,0x80,0x00,0x04,0x27,0x9D,0x0B,0x0C,0x17,0x9E,0x8C,0x27,0x93,0x97,0x88,0x8C,0x27,0x94,0x08,0x94,0x27,0x96,0x8C,0x09,
    0x32,0x82,0xF3,0x31,0x82,0xF2,0xDA,0x01,0x06,0x4B,0x0C,0xC7,0xE4,0x62,0x4B,0x08,0xC5,0xE4,0x8C,0x55,0x82,0xF2,0xB6,0x88,
    0xF2,0xB1,0x14,0x91,0x23,0x5B,0x65,0xBA,0x90,0xDE,0x54,0xF0,0x2E,0x71,0x1E,0x53,0x08,0x24,0x50,0x70,0xDE,0x50,0x62,0xA6,
    0xB0,0xDE,0x4F,0x24,0xDE,0x1E,0x31,0x5E,0x4A,0x42,0x44,0x82,0xC5,0x50,0xDE,0x48,0xE2,0x65,0xE2,0x71,0x1E,0x47,0x02,0x63,
    0xE2,0x02,0x91,0x5E,0x43,0x06,0x42,0x23,0xA8,0x90,0xDE,0x43,0x07,0xE2,0x0E,0x71,0x5E,0x3A,0x25,0x02,0x25,0xD4,0x51,0x1E,
    0x37,0x8B,0x64,0x36,0x50,0xDE,0x33,0xE2,0x08,0xBE,0x26,0x50,0x9E,0x31,0xE2,0x3E,0x38,0x4B,0x99,0x22,0x3C,0x57,0x84,0x91,
    0xBC,0x5C,0x61,0xBC,0x4F,0xC4,0x06,0x48,0x61,0x3C,0x4F,0xC4,0x46,0xE1,0xB9,0x07,0xC3,0xD2,0xA1,0x3B,0xC4,0xF4,0xA1,0xAC,
    0x87,0xC4,0xF8,0xA1,0x2B,0xC5,0x7C,0x40,0xA1,0xA7,0xC3,0xC5,0x7C,0x44,0x8B,0x6D,0x91,0x09,0xE2,0xEC,0x28,0xC4,0x91,0x05,
    0xE2,0x22,0xF4,0xC8,0x71,0x05,0x30,0x9C,0x22,0x91,0xC6,0x7A,0x6C,0x28,0x68,0x82,0x42,0xB0,0xDE,0x26,0x55,0x0B,0x31,0xDE,
    0x28,0x24,0x22,0x42,0x23,0x2D,0x24,0x32,0x5E,0x20,0x82,0x22,0x24,0x22,0x42,0x22,0xCD,0x62,0x31,0x9E,0x22,0x90,0x4C,0x4C,
    0xC4,0x62,0x32,0x5E,0x20,0x62,0x42,0x26,0x4C,0x4C,0x42,0x44,0x42,0xD1,0x9C,0xA2,0x76,0x82,0x44,0x63,0x51,0xDB,0x62,0x46,
    0x28,0x82,0x24,0x25,0xE2,0x11,0x17,0xE2,0xA6,0x86,0x45,0xE2,0x11,0x17,0xE3,0x84,0x47,0x82,0x90,0x55,0xE6,0x90,0xD7,0xE3,
    0xC9,0xE2,0x08,0x52,0x18,0x44,0x4A,0x84,0x46,0x56,0x46,0x42,0x90,0x00,0x42,0x31,0x78,0xC1,0xB6,0xCC,0x86,0x39,0x11,0xF0,
    0xFC,0x84,0x1E,0xDE,0x59,0x61,0x2C,0x8E,0x04,0x13,0x16,0x12,0x84,0x22,0x17,0x8C,0x03,0x32,0x16,0xC2,0x41,0x26,0x8A,0x02,
    0x49,0x41,0x72,0x49,0x88,0x02,0x5B,0x92,0x5B,0x8A,0x86,0x13,0x92,0x64,0x32,0x82,0xF0,0xF1,0x63,0xD0,0xC4,0x92,0xEE,0x91,
    0x04,0xCD,0xA6,0xCA,0x70,0x9B,0xE1,0xF8,0xEB,0x2F,0xA1,0xAD,0x87,0x1F,0xC3,0xE2,0x30,0xCC,0x86,0x5F,0xC4,0x22,0x30,0x92,
    0x65,0x47,0x23,0x30,0x96,0x10,0x51,0x08,0x86,0xA2,0xB0,0x99,0x85,0x14,0xCE,0xA2,0xBC,0x55,0x44,0x9C,0xD2,0x50,0x61,0xBC,
    0x6C,0x64,0x5A,0xA1,0x3C,0xB5,0x08,0xE0,0xB9,0xA2,0x1C,0x99,0x59,0x24,0x62,0x11,0x7C,0x42,0x08,0x4D,0xA2,0x0F,0x63,0x50,
    0x44,0xA1,0x0B,0x9B,0xC4,0x17,0x0C,0x44,0x07,0x89,0x92,0x96,0x39,0x47,0x02,0x11,0x13,0x2A,0x19,0x0B,0x3A,0xC8,0x01,0xA1,
    0x0B,0x20,0x89,0x24,0xA0,0x8E,0xC6,0x01,0xA4,0x89,0x19,0x2C,0x0F,0x89,0x47,0x01,0xAB,0x89,0x99,0x33,0x09,0x8F,0x88,0xC6,
    0x09,0x32,0x18,0xF8,0x78,0xA0,0x9F,0x88,0xC3,0x79,0x42,0x18,0x94,0x15,0x19,0x8A,0x32,0xF1,0x46,0x93,0x3A,0x31,0x8C,0x46,
    0xF1,0x02,0x12,0xA2,0x48,0x12,0x88,0x61,0xF2,0x22,0x64,0x22,0x84,0x96,0xF1,0xA2,0x86,0x79,0x31,0xF1,0x61,0x84,0x7E,0xF1,
    0x53,0x86,0x6F,0x10,0x75,0xA6,0x59,0x71,0x3B,0x08,0x9E,0x22,0xDD,0x14,0xA6,0x46,0x30,0x24,0x3E,0x1F,0x0C,0x88,0x78,0x5E,
    0x23,0x10,0x86,0x92,0x8A,0x59,0x18,0xA4,0xCC,0xC6,0x64,0x4C,0x23,0x10,0xA5,0x24,0xE4,0x95,0x14,0xA5,0x23,0x04,0xB0,0x67,
    0x11,0xC7,0x04,0xCC,0x29,0x10,0xF3,0x43,0x04,0x65,0x05,0x0D,0x11,0x02,0x22,0x43,0xA5,0x05,0xE3,0x6F,0x09,0xE3,0xA4,0x23,
    0x00,0x00,0x12,0xAD,0xBB,0xBF,0xFF,0x75,0xAA,0xB6,0xD6,0xEA,0xAA,0xDA,0x12,0xAB,0x7B,0x5F,0xB7,0xAF,0xAA,0xB6,0xD5,0xB5,
    0x6D,0x75,0x4A,0xDB,0xFE,0xDF,0xB7,0xDA,0x2A,0xAD,0x55,0x6A,0xDA,0xB7,0xA5,0x76,0xDB,0x5B,0x6E,0xED,0x2A,0xDB,0x6E,0xD6,
    0xDB,0x5B,0x95,0xB5,0x5B,0x6D,0xB5,0xBD,0x56,0xDE,0xAA,0xDB,0x6D,0x6B,0x25,0x6B,0x57,0x7E,0xD5,0x5D,0x95,0x75,0x55,0xEF,
    0xBA,0xAB,0x49,0x5A,0xAB,0x7E,0xEE,0xDD,0x24,0x95,0x15,0xFF,0xF5,0x56,0x92,0x48,0xAE,0xDF,0xFF,0x55,0x48,0x24,0x25,0xFF,
    0xFD,0xAB,0x51,0x12,0x9B,0x7F,0xFF,0x4A,0x44,0x40,0x4D,0xDF,0xFE,0xA5,0x50,0x01,0x2B,0x7F,0xFF,0x52,0x42,0x08,0x2D,0xDB,
    0xFF,0x89,0x50,0x40,0x96,0xFF,0xFE,0xC4,0x49,0x00,0x5B,0x5F,0xFF,0xA3,0xA4,0x02,0x4A,0xEF,0xFF,0x54,0x50,0x00,0x2B,0x37,
    0xFB,0xA3,0x54,0x05,0x4A,0x9B,0x6E,0x94,0xA9,0x10,0x24,0x4D,0xD5,0x4A,0x44,0x01,0x11,0x2B,0xB5,0x51,0xA8,0x00,0xA4,0xAB,
    0xD5,0x4A,0x20,0x8A,0x55,0x56,0xEA,0xA4,0x80,0x01,0x2B,0x6F,0xFF,0xA9,0x48,0x00,0xDD,0xB7,0xED,0xD2,0x00,0x92,0x57,0xFD,
    0xFF,0xA8,0xA0,0x01,0x6D,0xAF,0xFF,0xC5,0x00,0x00,0xB7,0xFB,0xFF,0xB0,0x40,0x04,0x5B,0x6F,0xFF,0xC5,0x20,0x01,0x2D,0xF5,
    0xFF,0x50,0x80,0x00,0x57,0xAD,0xBF,0xA5,0x40,0x00,0x15,0xF6,0xFF,0x49,0x28,0x01,0x56,0xAB,0xFE,0x95,0x80,0x00,0x17,0xFA,
    0xFE,0x85,0x6A,0x00,0xAA,0x97,0xBD,0x55,0x50,0x04,0x15,0x6A,0xFE,0x96,0x95,0x50,0x4B,0x55,0x75,0x55,0x55,0x01,0x15,0x55,
    0xDE,0xAB,0xAA,0xB4,0x0A,0xAB,0x7F,0x5D,0x55,0x50,0x45,0xB7,0xFD,0xEA,0xAD,0xAA,0x2A,0xDD,0xFF,0x55,0x56,0xE8,0x82,0x6B,
    0xFB,0xF6,0xAB,0x54,0x11,0x5F,0x7F,0xA9,0x5D,0xF5,0x45,0x53,0xEE,0xD4,0xBF,0x54,0x10,0xAD,0x7B,0x41,0xFB,0xF1,0x05,0x2B,
    0xDD,0x24,0xBF,0xD4,0x52,0xAD,0x74,0x80,0xFF,0xE9,0x09,0x56,0xD4,0x00,0xBF,0xA8,0x55,0x6B,0xE9,0x00,0x7F,0xEA,0x4A,0xAD,
    0x50,0x00,0xBF,0xA8,0x2A,0xB6,0xA4,0x00,0x5F,0xE9,0x15,0x55,0x40,0x00,0x3F,0xD4,0x55,0xAA,0x80,0x00,0x2F,0xF4,0x8A,0xDA,
    0x90,0x00,0x3F,0xDA,0x2D,0x55,0x00,0x00,0x17,0xF4,0x96,0xD4,0x40,0x00,0x1F,0xFA,0x55,0x5A,0x00,0x00,0x0F,0x6A,0x2B,0xA9,
    0x00,0x00,0x41,0x78,0xE0,0xA8,0x11,0x08,0x30,0x80,0x48,0x4F,0x1E,0x4F,0x0F,0x34,0x5A,0x85,0x0A,0x98,0xA8,0x4F,0x18,0xCA,
    0x25,0x52,0xCA,0x52,0xC3,0x78,0xAF,0x88,0xAA,0x72,0x82,0x81,0xFE,0x86,0x6E,0xC9,0x56,0x92,0xAE,0xD0,0x54,0x31,0x1F,0x89,
    0x78,0xAB,0x21,0x22,0xD8,0x64,0xE7,0xF1,0x33,0x58,0x6C,0xB3,0xF1,0x91,0x68,0x4F,0x14,0x92,0xF1,0xC4,0x10,0x9E,0x2F,0xE3,
    0xE8,0xB0,0x9E,0x35,0xE2,0xBB,0x30,0x5E,0x3F,0xE2,0x01,0xDC,0xC2,0x78,0xCC,0x1C,0x2D,0x58,0x8F,0x17,0x32,0x34,0x32,0x38,
    0x6F,0x16,0x39,0x33,0x35,0xA0,0xB4,0x19,0xCD,0x0C,0xE6,0xD1,0x6E,0x40,0x51,0x72,0xA1,0x54,0x84,0xF1,0xD3,0x83,0x00,0x83,
    0x22,0x85,0x05,0x02,0x01,0x41,0x70,0x82,0xF1,0xA2,0x2C,0x00,0x82,0x5F,0x17,0x0C,0x21,0xAD,0x04,0x5D,0x21,0x2D,0x25,0x18,
    0xC0,0x6A,0x89,0x50,0x5E,0x21,0x68,0x63,0x6C,0xD5,0x2A,0x13,0xC3,0xD0,0x50,0x48,0xCE,0x64,0x08,0x08,0x2B,0xF1,0x17,0x42,
    0x11,0xDA,0xD1,0x42,0xF4,0x64,0x43,0x1B,0xB0,0xBA,0x41,0x1F,0x8C,0x81,0x08,0x2D,0xE1,0xEC,0x66,0xD1,0x43,0x7B,0x82,0x1F,
    0x16,0x06,0x58,0xB0,0x86,0x8C,0xC6,0x33,0xD8,0x23,0xC6,0x32,0xC0,0x08,0x45,0x42,0x40,0x33,0x9C,0x60,0x4C,0x19,0x88,0x21,
    0xF1,0x40,0x21,0x05,0x35,0x40,0x12,0x08,0x7C,0x64,0x30,0x84,0x34,0xF1,0x14,0x00,0x00,0x00,0x10,0x95,0x42,0x00,0x00,0x00,
    0x42,0x04,0x0A,0x24,0x10,0xA0,0x00,0x00,0x10,0xA0,0x29,0x55,0xCC,0x92,0xA9,0x02,0x8A,0x10,0x14,0x85,0x2A,0xA8,0x50,0x08,
    0x22,0xA4,0x22,0x50,0x15,0x15,0x2A,0x40,0x10,0x00,0x1B,0x5D,0x7F,0x55,0x54,0x9A,0x4A,0xAA,0x24,0x40,0x2D,0x54,0x49,0x00,
    0x10,0x08,0x12,0x94,0xB6,0x22,0x24,0x2A,0x85,0x20,0x15,0x55,0x7F,0xA9,0x52,0x95,0x08,0x94,0x2A,0x49,0xEA,0xA4,0x88,0x4A,
    0x42,0xA0,0x11,0x2A,0xAD,0x52,0x25,0x11,0x00,0x00,0x2D,0xAB,0xF7,0xB5,0xA8,0xA4,0x86,0xAA,0x12,0x48,0x94,0xA4,0x12,0x09,
    0x00,0x10,0x29,0x26,0xEB,0x52,0xA0,0xA4,0x02,0x80,0x16,0xDB,0xBD,0xB5,0x14,0x09,0x42,0x54,0x29,0x2E,0xE5,0x44,0x82,0x80,
    0x01,0x00,0x14,0xA7,0xDA,0xA2,0x54,0x55,0x00,0xA8,0x2A,0xAF,0xED,0x55,0x22,0x00,0x45,0x24,0x12,0xAA,0xB5,0x44,0x88,0xA4,
    0x00,0x48,0x15,0x4F,0xD5,0xA2,0x22,0x11,0x01,0x00,0x2A,0xAA,0xA8,0x94,0x88,0x40,0x04,0xAA,0x11,0x17,0x54,0x42,0x20,0x08,
    0x00,0x00,0x2A,0xDF,0x59,0x74,0x80,0x22,0x42,0xA8,0x15,0x6F,0xED,0x69,0x00,0x80,0x04,0x94,0x2A,0xB6,0xB0,0x5A,0x00,0x08,
    0x01,0x00,0x12,0x7F,0xD5,0x3C,0x00,0x01,0x0A,0x54,0x2A,0xB7,0xE8,0xB8,0x00,0x00,0x04,0x84,0x15,0x7F,0x2A,0x10,0x02,0x00,
    0x08,0x50,0x2A,0xDF,0xF4,0x6A,0x08,0x01,0x42,0x88,0x15,0x95,0x55,0x50,0x00,0x00,0x01,0x24,0x2A,0x9F,0x54,0xB2,0x00,0x01,
    0x00,0x80,0x15,0xEF,0xFB,0xF8,0x80,0x08,0x12,0x54,0x2B,0xB6,0xAD,0x74,0x00,0x02,0x41,0x08,0x14,0x9F,0x57,0xD0,0x04,0x20,
    0x00,0xA2,0x2B,0xF7,0xFF,0xE5,0x20,0x89,0x05,0x14,0x29,0x7F,0xD7,0x50,0x00,0x00,0x10,0xA0,0x0A,0xAF,0xEB,0xE9,0x00,0x24,
    0x02,0x08,0x2A,0xB7,0xFE,0xA0,0x24,0x80,0x29,0x44,0x15,0x1F,0xEB,0x69,0x00,0x00,0x04,0x90,0x28,0xA7,0xF5,0x50,0x10,0x00,
    0x22,0x04,0x16,0xBF,0xFD,0xE8,0x42,0x40,0x81,0x50,0x29,0x4F,0xF4,0x20,0x08,0x04,0x2A,0x48,0x12,0x57,0xFA,0xC1,0x20,0x00,
    0x84,0x04,0x2A,0xAF,0xFF,0xB4,0x42,0x01,0x52,0xA8,0x14,0xAF,0xFD,0xD0,0x08,0x20,0x49,0x02,0x2A,0xA7,0xFB,0x50,0x40,0x01,
    0x24,0xA8,0x15,0x57,0xFE,0xC1,0x01,0x02,0x92,0x44,0x29,0x4B,0xFB,0x44,0x04,0x00,0x49,0x10,0x14,0xA5,0xFF,0xA0,0x00,0x01,
    0x04,0x44,0x2A,0xAB,0xFF,0xC0,0x00,0x00,0xAA,0xA8,0x15,0x45,0xFE,0xA0,0x00,0x00,0x00,0x04,0x2A,0x51,0x7F,0xA8,0x00,0x00,
    0x2A,0xA0,0x2A,0xA9,0x7E,0xE8,0x10,0x00,0x05,0x14,0x14,0x90,0xBD,0x50,0x00,0x00,0x00,0x80,0x2A,0x40,0xFF,0xC4,0x00,0x02,
    0x02,0x2A,0x2A,0x05,0x7F,0xE8,0x00,0x08,0x10,0x10,0x14,0x10,0xB5,0x20,0x00,0x00,0x00,0x44,0x2A,0xA0,0x7F,0xA0,0x00,0x00,
    0x00,0x00,0x29,0x44,0xFF,0xB0,0x00,0x00,0x00,0x04,0x04,0x90,0x3F,0xA8,0x00,0x00,0x00,0x20,0x2A,0x0C,0x7F,0xF4,0x00,0x00,
    0x00,0x00,0x12,0x90,0x3F,0xE8,0x00,0x20,0x00,0x00,0x08,0x08,0x3F,0xE0,0x00,0x00,0x00,0x00,0x25,0x54,0x3F,0xF4,0x02,0x00,
    0x00,0x04,0x02,0x07,0xD0,0x20,0x20,0xBC,0xF0,0x56,0xC0,0x41,0x79,0xC1,0x33,0x56,0xB3,0x96,0x6B,0x39,0x84,0xF2,0xD2,0x12,
    0x82,0xF2,0xA7,0x84,0xF2,0x84,0x13,0x67,0x39,0xAD,0xE6,0xD6,0xF3,0x50,0x5E,0x3D,0xE1,0xF0,0x9E,0x39,0x26,0xB0,0xFE,0x36,
    0xC4,0x28,0xBD,0x11,0xE3,0x2D,0x22,0x2A,0x33,0x09,0xE3,0x0F,0x19,0x15,0xE2,0xF0,0x42,0x22,0x64,0x2B,0x09,0xE2,0xDC,0x4F,
    0x0D,0xE2,0xBA,0x84,0x27,0x0D,0xE2,0x86,0x32,0x8C,0x5C,0x65,0x61,0x3C,0x49,0x39,0x95,0x9B,0x0D,0xE2,0x44,0x27,0x31,0x0D,
    0xE2,0x2A,0x54,0x2F,0x11,0xE2,0x16,0x26,0x4A,0x67,0x09,0xE1,0xFE,0x2A,0xE6,0xAC,0x48,0x8D,0x56,0x71,0x4B,0x25,0xDC,0xB8,
    0x62,0x33,0x99,0x62,0x48,0x69,0x2F,0x0F,0x3F,0x17,0x15,0xCA,0xC9,0x10,0xC5,0xE2,0x43,0x23,0xE2,0x25,0x09,0xE3,0x43,0xE3,
    0xA3,0x10,0x65,0xE2,0xA3,0x43,0xE2,0x64,0xCE,0x49,0x35,0x85,0xC8,0x49,0x0D,0xE3,0x25,0x83,0xE2,0xC5,0x0B,0xE3,0x23,0xA3,
    0xE3,0x10,0x9E,0x32,0x3C,0x20,0x12,0x41,0x78,0xC8,0xC2,0x78,0xC8,0xF8,0x80,0xC1,0x78,0xC1,0x42,0x78,0xC0,0xF8,0x90,0xC1,
    0x78,0xC0,0x80,0x21,0x3C,0x60,0x7C,0x50,0x40,0x21,0x21,0x49,0x81,0x04,0x9E,0x2C,0x18,0xE0,0x82,0x2F,0x22,0x0C,0x60,0x31,
    0x16,0x2D,0x84,0x4F,0x25,0x69,0x84,0xF1,0x1F,0x18,0x69,0x31,0x9A,0x16,0x0B,0xC4,0xFC,0x88,0x31,0x90,0x84,0x26,0x04,0x17,
    0x8D,0x79,0x11,0x18,0x84,0x82,0xF2,0x2F,0x1E,0x64,0x19,0xC0,0x76,0x12,0x13,0xC6,0x3C,0x3D,0x3C,0x68,0x82,0xD1,0x48,0x97,
    0x11,0x42,0x30,0x56,0xB0,0x88,0x4C,0xFB,0x20,0x73,0x38,0xC0,0x20,0xBC,0xEB,0xC3,0xC1,0x80,0xC0,0x19,0x86,0xF3,0xD5,0x13,
    0x11,0x84,0xF3,0xE4,0x12,0x82,0xF3,0xF3,0x44,0x00,0x21,0x3C,0x61,0x6D,0x61,0xBC,0x4D,0xD9,0x1D,0xE2,0xBC,0x49,0x1C,0x85,
    0x44,0x5D,0xE1,0xBC,0x3D,0x66,0xE1,0x99,0x6F,0x13,0x0C,0xDB,0x24,0x5C,0xD9,0x22,0xDB,0x24,0x5C,0xDC,0x48,0xB6,0xC9,0x16,
    0xD4,0x02,0x45,0xB6,0x40,0x05,0x24,0x8B,0x68,0x00,0x01,0x6D,0x01,0x6D,0x00,0x00,0x24,0x80,0x40,0x00,0x40,0x90,0x44,0x98,
    0x44,0x92,0x11,0x24,0x61,0x01,0x01,0x12,0xDA,0x45,0xB4,0x42,0xA4,0x92,0x44,0x82,0x24,0x92,0x42,0x02,0x16,0xE4,0x92,0xDA,
    0x84,0x98,0x49,0x80,0x16,0xD0,0xB6,0x84,0x80,0x05,0xA1,0x54,0x00,0x0B,0x68,0x5B,0x61,0xAD,0x9F,0xC4,0x5D,0xD5,0x6D,0xA1,
    0x54,0x14,0x55,0x50,0x0A,0xA0,0xAA,0x40,0x00,0x10,0x58,0x30,0x80,0x34,0x91,0x00,0x33,0x24,0x66,0x30,0x4F,0xE2,0xD0,0x8D,
    0xE3,0x2E,0x30,0x4D,0xE4,0xB0,0x89,0xE5,0x92,0x2B,0x2C,0x35,0x50,0x41,0xE7,0x70,0x80,0xEB,0xE5,0xF0,0x82,0x9D,0xE5,0x2B,
    0x9F,0x42,0xC0,0xC4,0x2E,0x10,0xC0,0x3E,0x2E,0x2B,0xE4,0x10,0x9E,0x2E,0x67,0xE4,0x2C,0xCA,0x82,0xF1,0x4F,0x2A,0x84,0xE3,
    0x3F,0x29,0x84,0xDF,0x2A,0x23,0x84,0xC9,0x2F,0x1F,0x04,0x20,0x0D,0xF9,0x58,0x42,0x58,0x32,0x2D,0x43,0x00,0xB7,0x87,0x8F,
    0x91,0x09,0x64,0x0A,0x91,0x00,0x31,0x4B,0xE3,0xE4,0x50,0x95,0x2D,0xE3,0xA8,0x56,0x90,0x98,0x94,0x8A,0x62,0xA0,0xBC,0x3F,
    0xC9,0x02,0x57,0x10,0x9E,0x2A,0x67,0xE2,0xD0,0x5E,0x37,0xE2,0xC1,0x2C,0x27,0x8F,0x61,0x94,0x17,0x90,0xAC,0x00,0x00,0x41,
    0x78,0xE0,0xC2,0x28,0xF8,0xB0,0x80,0xC6,0x62,0xE7,0x01,0x04,0x09,0xB1,0x70,0x14,0x04,0x11,0x02,0x26,0x5E,0x28,0x46,0x31,
    0x42,0x22,0x22,0x7E,0x24,0x66,0x51,0x44,0x44,0x6C,0x22,0x4C,0x70,0xCD,0x23,0x86,0x31,0x08,0x25,0x02,0x43,0x30,0x88,0x25,
    0xE2,0x91,0xCA,0x22,0x24,0x82,0x82,0x84,0x22,0x70,0x8A,0x25,0xE2,0x50,0xCA,0x27,0xE2,0x06,0x22,0x01,0x40,0x00,0x10,0x8C,
    0x29,0x82,0x21,0x98,0x57,0x0C,0x40,0x24,0xCA,0xA0,0x9F,0xC5,0x1A,0xDB,0x1B,0x84,0xF1,0x02,0x71,0x86,0x72,0x27,0x27,0x88,
    0x72,0x16,0x18,0x11,0x84,0x71,0x2F,0x0F,0x86,0x71,0x1F,0x10,0x21,0x5A,0x00,0x00,0x02,0x45,0xB7,0x00,0xA9,0x16,0xCC,0xEF,
    0x70,0xC6,0x28,0x23,0xE2,0x10,0xC6,0x2B,0xE2,0x2A,0x20,0x92,0x12,0x7C,0x45,0x85,0x2D,0x43,0x18,0xC6,0xA9,0xC2,0x65,0x88,
    0xC3,0x51,0x0D,0x08,0x96,0x51,0x58,0xDC,0x90,0x92,0x5C,0x30,0x10,0x50,0x45,0x10,0x5E,0x32,0x30,0x92,0x5C,0x30,0x00,0x21,
    0x10,0xBC,0xD4,0x8C,0x67,0x20,0x73,0x59,0x10,0x6B,0xD7,0x28,0xA6,0xA7,0xF2,0xC6,0x3F,0xB0,0x26,0x33,0xF4,0x2B,0x58,0xCE,
    0xC2,0xC2,0xF8,0xB2,0xD9,0xF4,0x46,0x9C,0x2B,0xA5,0x29,0x00,0x6F,0xD0,0x6E,0x80,0xB5,0xDC,0x07,0xFF,0x10,0x64,0x3E,0x24,
    0x28,0xF7,0x10,0x7E,0x2A,0x2C,0xB6,0x29,0x08,0x7E,0x2A,0x3E,0x3C,0x08,0x21,0xF3,0x80,0x60,0x08,0x41,0xF2,0xF2,0x90,0x44,
    0x1F,0x8A,0x9F,0x88,0x11,0xA4,0x94,0x08,0xC3,0xF1,0x33,0x62,0x51,0x44,0x32,0x98,0xC4,0xF1,0x14,0x45,0x41,0x45,0x92,0x22,
    0x80,0x11,0x4D,0x2E,0xAE,0x86,0x8E,0x60,0x02,0x23,0xC4,0xDA,0xD0,0xCA,0x55,0x40,0x43,0x6B,0xF8,0x82,0x1A,0xAF,0xF0,0xD6,
    0x94,0x48,0x64,0xD4,0x02,0x28,0xC1,0x40,0xB9,0x44,0x5B,0x35,0x30,0xA4,0x86,0x73,0x89,0xAD,0x04,0x21,0x10,0xBC,0x9C,0xD0,
    0x90,0x5E,0x5E,0x69,0x08,0xC0,0x40,0x00,
};
#define FC_NP 20
#define FC_H 64
static const uint16_t FC_OFF[FC_NP] = {0, 277, 645, 748, 1100, 1333, 1567, 1923, 2222, 2522, 2906, 3036, 3138, 3650, 3849, 3946, 4065, 4199, 4199, 4367};
static const uint8_t FC_PW[FC_NP] = {53, 46, 59, 44, 64, 44, 131, 78, 62, 48, 70, 30, 64, 65, 78, 71, 64, 64, 36, 62},
    FC_PAP[FC_NP] = {2, 0, 3, 1, 2, 2, 2, 2, 3, 0, 3, 3, 0, 3, 3, 2, 3, 4, 3, 3}, FC_ANC[FC_NP] = {30, 40, 30, 40, 50, 40, 50, 40, 40, 40, 40, 50, 40, 45, 50, 40, 50, 50, 40, 50};   /* deer, mosaic, crow, pixhead, fangs, screen, centi, mantis, eyes, buttons, spider, dna, ascii, eyerays, bird, echo, binary, opart, beetle, ant */
static const char *const FC_KIND[] = {"HUMAN", "MAMMAL", "BIRD", "INSECT", "ARACHNID", "MYRIAPOD", "PREDATOR", "GENOME", "UNKNOWN", "SIGNAL"};
#define FC_NK (uint32_t)(sizeof FC_KIND / sizeof *FC_KIND)
static const uint8_t FC_KI[FC_NP] = {1, 0, 2, 0, 6, 0, 5, 3, 0, 0, 4, 7, 0, 8, 2, 0, 8, 9, 3, 3};
/* (the owner: "un poco mas de resolucion ... sin subir mucho la memoria") the drawn ones kept as their edges: a row
 * either the last one's edges each moved a little (0 still, 10s one, 11nns two .. five) or its own (7 bits how many,
 * then each gap: 4 bits, 15 then 8 bits); read in order, a row at a time, two pictures kept going at once */
typedef struct { int8_t pic, row; uint16_t bp; uint8_t ne, e[32]; } fc_rc_t;
static fc_rc_t fc_rc[2] = {{-1, -1, 0, 0, {0}}, {-1, -1, 0, 0, {0}}};
static uint8_t fc_lu;
static uint32_t fc_get(const uint8_t *d, uint16_t *bp, uint32_t n)
{
    uint32_t v = 0;
    while (n--) { v = v << 1 | (uint32_t)(d[*bp >> 3] >> (7 - (*bp & 7)) & 1); (*bp)++; }
    return v;
}
static const fc_rc_t *fc_row(int32_t pic, int32_t r)
{
    const uint8_t *d = FC_DAT + FC_OFF[pic];
    fc_rc_t *z;
    int32_t i;
    if (fc_rc[fc_lu].pic != pic) { if (fc_rc[fc_lu ^ 1u].pic == pic) fc_lu ^= 1u; else { fc_lu ^= 1u; fc_rc[fc_lu].pic = (int8_t)pic; fc_rc[fc_lu].row = -1; } }
    z = &fc_rc[fc_lu];
    if (r < z->row) z->row = -1;
    if (z->row < 0) { z->bp = 0; z->ne = 0; }
    while (z->row < r) {
        if (!fc_get(d, &z->bp, 1)) {
            for (i = 0; i < z->ne; i++) if (fc_get(d, &z->bp, 1)) {
                int32_t m = fc_get(d, &z->bp, 1) ? (int32_t)fc_get(d, &z->bp, 2) + 2 : 1;
                z->e[i] = (uint8_t)(z->e[i] + (fc_get(d, &z->bp, 1) ? -m : m));
            }
        } else {
            int32_t p = 0;
            z->ne = (uint8_t)fc_get(d, &z->bp, 7);
            for (i = 0; i < z->ne; i++) { int32_t g = (int32_t)fc_get(d, &z->bp, 4); if (g == 15) g = (int32_t)fc_get(d, &z->bp, 8); p += g; z->e[i] = (uint8_t)p; }
        }
        z->row++;
    }
    return z;
}
static int fc_bit(int32_t pic, int32_t c, int32_t r)  /* a cell of a picture: 1 white on the night (paper: its light) */
{
    int32_t b = 0, i;
    if (FC_PAP[pic] & 4) { int32_t u = 2 * c - 63, v = 2 * r - 63; u = u < 0 ? -u : u; v = v < 0 ? -v : v; return ((u > v ? u : v) >> 2 & 1) ^ ((c >> 4) + (r >> 4) & 1); }   /* (the op-art squares: drawn, not kept) */
    if (FC_PAP[pic] & 2) { const fc_rc_t *z = fc_row(pic, r); for (i = 0; i < z->ne && z->e[i] <= c; i++) b ^= 1; }
    else { i = r * FC_PW[pic] + c; b = FC_DAT[FC_OFF[pic] + (uint32_t)i / 8u] >> (7 - (i & 7)) & 1; }
    return FC_PAP[pic] & 1 ? !b : b;
}
/* (beta65, the owner: "todo lo que sea glitch e imagenes deberia usar los mismos pixeles") the one grid: 48 cells of 5 px
 * across, up to 32 rows, a bit each; the glitch and the pictures set its cells, the slips and the copies move them,
 * then each cell lit a 4 px square: one layer */
#define GM_R 68
#define GM_B 10
static uint8_t gm[GM_R][GM_B];
static int32_t gm_p = 4, gm_c = 60;                      /* (beta66, the owner: "los pixeles muy grandes") a cell's size, the columns */
static int32_t gm_n;                                    /* (its rows) */
#define GS(x) ((x) * 4 / gm_p)                            /* (a glitch's size in cells: as big on the finer grid) */
static void gm_set(int32_t c, int32_t r) { if ((uint32_t)c < (uint32_t)gm_c && (uint32_t)r < (uint32_t)gm_n) gm[r][c >> 3] |= (uint8_t)(0x80u >> (c & 7)); }
static int gm_get(int32_t c, int32_t r) { return (uint32_t)c < (uint32_t)gm_c && (uint32_t)r < (uint32_t)gm_n && (gm[r][c >> 3] >> (7 - (c & 7)) & 1); }
static void gm_run(int32_t c, int32_t r, int32_t L, uint32_t g)   /* a tear: a bar, dashes, checks, a barcode, a drip, scattered cells */
{
    int32_t i, k;
    switch (g >> 16 & 7u) {
    case 0: case 1: for (i = 0; i < L; i++) gm_set(c + i, r); break;
    case 2: for (i = 0; i < L; i += 2) gm_set(c + i, r); break;
    case 3: for (i = 0; i < L; i++) gm_set(c + i, r + (i & 1)); break;
    case 4: for (i = 0; i < L; i += 1 + (int32_t)(pl_hash(g + (uint32_t)i) & 1u)) for (k = 0; k < 2 + (int32_t)(g >> 20 & 3u); k++) gm_set(c + i, r + k); break;
    case 5: for (i = 0; i < L; i++) { gm_set(c + i, r); if (!(pl_hash(g + (uint32_t)i) & 3u)) for (k = 1; k < 2 + (int32_t)(g >> (i & 15) & 3u); k++) gm_set(c + i, r + k); } break;
    default: for (i = 0; i < L; i++) if (pl_hash(g + (uint32_t)i) & 1u) gm_set(c + i, r);
    }
}
static void gm_mosh(int32_t amt, uint32_t sd)           /* rows slipped sideways, blocks of cells copied elsewhere */
{
    int32_t i, n = (amt = amt * GM_CALM / 100) / 300, r, c, d, b;
    uint8_t t[GM_B];
    for (i = 0; i < n; i++) {                           /* (a band of 3 .. 10 rows slipped as one) */
        uint32_t h = pl_hash(sd + (uint32_t)i * 977u);
        d = (int32_t)(h >> 8 & 15u) - 8; d += d < 0 ? -3 : 3; d = GS(d);
        for (b = 0, r = (int32_t)(h % (uint32_t)gm_n); b < GS(3 + (int32_t)(h >> 4 & 7u)) && r < gm_n; b++, r++) {
            for (c = 0; c < GM_B; c++) { t[c] = gm[r][c]; gm[r][c] = 0; }
            for (c = 0; c < gm_c; c++) if (t[c >> 3] >> (7 - (c & 7)) & 1) gm_set(c + d, r);
        }
    }
    for (i = 0; i < amt / 400; i++) {
        uint32_t h = pl_hash(sd ^ (uint32_t)(i + 5) * 2246822519u);
        int32_t w = GS(10 + (int32_t)(h >> 1 & 15u)), hh = GS(4 + (int32_t)(h >> 3 & 7u)), sx = (int32_t)(h >> 5 & 31u), sy = (int32_t)((h >> 10) % (uint32_t)gm_n),
                dx = (int32_t)(h >> 16 & 31u), dy = (int32_t)((h >> 21) % (uint32_t)gm_n), x, y;
        for (y = 0; y < hh; y++) for (x = 0; x < w; x++) if (gm_get(sx + x, sy + y)) gm_set(dx + x, dy + y);
    }
}
static int32_t gm_ab;                                    /* (how strong the fringes are now, 0 .. 1000) */
static void gm_hit(void)                                /* (the owner: "la aberracion cromatica ... exclusivamente en los
                                                         * golpes de kick o transients fuertes"): a kick (DRUM-S's first
                                                         * lane) or a loud hit of any track, for 300 ms, fading */
{
    uint32_t k, i, ag;
    gm_ab = 0;
    for (k = 0; k < NTRK && k < trk_live; k++) {
        const track_t *t = &trk[k];
        int strong = (int32_t)trk_level(k) * 8 >= 850, a;
        if (!pl_th[k] || t->p[P_MUTE] || (ag = anim_at - pl_th[k]) >= 300u) continue;
        for (i = 0; !strong && t->engine == ENGI_DRUM && i < NVOICE; i++)
            if (t->v[i].active && EV(t, &t->v[i])->age < 6000u && EV(t, &t->v[i])->lane == 0u) strong = 1;
        a = (int32_t)(300u - ag) * 1000 / 300;
        if (strong && a > gm_ab) gm_ab = a;
    }
}
static void gm_draw(int32_t y0)                         /* each lit cell a red copy to its right, a blue one to its left (only
                                                         * while gm_ab: a kick, a strong hit), as far as it is strong,
                                                         * swaying down the rows; white over them: the colours at the edges */
{
    int32_t r, c, pass, d;
#ifdef EAR_LED
    if (gm_p == 4)                                      /* (LED: a cell of 4 px drawn on the LEDs: 3 cells 4 LEDs) */
        for (r = 0; r < gm_n; r++)
            for (c = 0; c < gm_c; c++)
                if (gm[r][c >> 3] >> (7 - (c & 7)) & 1) {
                    int32_t a = c * 4 / 3, b = (c + 1) * 4 / 3, ra = r * 4 / 3, rb = (r + 1) * 4 / 3;
                    pl_sq(a * 3, y0 + ra * 3, (b - a) * 3, (rb - ra) * 3, IK_W);
                }
    if (gm_p == 4) return;
#endif
    for (pass = gm_p == 3 && gm_ab > 0 ? 0 : 2; pass < 3; pass++)
        for (r = 0; r < gm_n; r++) {
            int32_t w = (int32_t)((uint32_t)r * 6u + ik_t / 40u) & 63;
            d = 1 + gm_ab * 4 / 1000 + (w < 32 ? w : 63 - w) / 16;
            for (c = 0; c < gm_c; c++)
                if (gm[r][c >> 3] >> (7 - (c & 7)) & 1) pl_sq(c * gm_p + (pass == 2 ? 0 : pass ? -d : d), y0 + r * gm_p, gm_p, gm_p, pass == 2 ? IK_W : pass ? 0x2B5Fu : 0xF821u);   /* (two colours the ink lets through: gfx.c sk_c) */
        }
}
static void gm_begin(int32_t rows) { int32_t r, c; gm_n = rows > GM_R ? GM_R : rows; for (r = 0; r < GM_R; r++) for (c = 0; c < GM_B; c++) gm[r][c] = 0; }
static void fc_noise(int32_t dens)                      /* the glitch: each row of cells thrown again on its own beat (never all at once) */
{
    int32_t r, s;
    dens = dens * GM_CALM / 100;                        /* (beta80, the owner: "sigue bastante ruidoso todo visualmente") */
    for (r = 0; r < gm_n; r++) {
        uint32_t per = 280u + pl_hash((uint32_t)r) % 1040u * (uint32_t)(1000 - ik_v[3] * 7 / 10) / 1000u;
        uint32_t h = pl_hash((uint32_t)r * 131u + (ik_t + pl_hash((uint32_t)r * 7u) % 1000u) / per * 977u);
        if ((int32_t)(h % 3000u) >= dens) continue;     /* (the owner: "glitches mas grandes ... tantos chiquitos molestan":
                                                         * a third as many, each a band 2 .. 5 rows deep, 10 .. 41 long, solid
                                                         * or a barcode, never scattered cells) */
        {
            uint32_t g = pl_hash(h + 7919u), k = (g >> 12 & 1u) * 2u;   /* (solid, or stripes: the dashes stacked) */
            int32_t c = (int32_t)(g % (uint32_t)gm_c) - 8, L = GS(10 + (int32_t)(g >> 8 & 31u));
            for (s = 0; s < GS(2 + (int32_t)(h >> 10 & 3u)); s++) gm_run(c, r + s, L, (g & ~0x70000u) | k << 16);
        }
    }
}
/* HOME (beta66, the owner: "un aparato distópico que capta señal humana"): HOME 1 what the receiver takes from the air,
 * caught in three takes (the whole of it, nearer, a detail), and each hit of any track the next picture (the owner:
 * "cada golpe cambie la imagen"; never more than three a second); it fills the room (its edges bleed outward); over it
 * the interference: blocks of every size drifting, rows slipped. HOME 2 ("que se entiendan los tracks ... franjas de
 * glitch verticales"): the same picture in six strips, one a track (its number under it), each rolling as fast as its
 * track plays, a jump at each of its hits, its own tears as loud as it, a silent one the night. The picture drawn once
 * when it changes (fc_buf), each frame a copy with the glitch over it. All on the one grid, on the sound's clock */
#define FC_SC 3600u
static int fc_at(const int32_t *cam, int32_t gx, int32_t gy, int32_t push)
{
    static int8_t inv[FC_NP];                           /* (a picture mostly light turned over, so the night stays dark) */
    int32_t pic = cam[0], s = cam[1] * 1000 / push, u, v, o = 0;
    if (!inv[pic]) { int32_t n = 0; for (v = 0; v < FC_H; v++) for (u = 0; u < FC_PW[pic]; u++) n += fc_bit(pic, u, v); inv[pic] = n * 100 > FC_PW[pic] * FC_H * 55 ? 2 : 1; }
    if (cam[4] && gx >= gm_c / 2) gx = gm_c - 1 - gx;
    u = (cam[2] + (gx - gm_c / 2) * s) >> 8; v = (cam[3] + (gy - gm_n / 2) * s) >> 8;
    if (u < 0) { o = -u; u = 0; } if (u >= FC_PW[pic]) { o = u - FC_PW[pic] + 1; u = FC_PW[pic] - 1; }   /* (the edges bleed out, thinning) */
    if (v < 0) { o += -v; v = 0; } if (v >= FC_H) { o += v - FC_H + 1; v = FC_H - 1; }
    if (o && (int32_t)(pl_hash((uint32_t)(gy * 64 + o)) % 14u) < o) return 0;
    return fc_bit(pic, u, v) ^ (inv[pic] - 1);
}
/* (beta66, the owner: "que se sienta como diferentes señales captadas del aire") a TRANSMISSION: from a seed, one or two
 * pictures, each its own take (how near, where, mirrored) and drift (the take creeping in or out, sideways, ph 0 .. 50:
 * the time since it arrived), and how they come together: one alone, thicker or thinner, two torn apart at a jagged
 * seam, interlaced (two stations on one carrier), one ghosted through the other. 11 pictures: thousands of signals */
static void fc_mk(uint32_t sd, int32_t ph, int32_t *cam, uint32_t k)
{
    uint32_t h = pl_hash(sd + k * 2654435761u);
    int32_t pic = (int32_t)(k ? (cam[-5] + 1 + (int32_t)(h % (FC_NP - 1u))) % FC_NP : (int32_t)(h % FC_NP));
    int32_t w = FC_PW[pic], hh = FC_H, z = 1000 + (int32_t)(h >> 4 & 63u) + ((int32_t)(h >> 13 & 255u) - 128) * ph / 160 + (h >> 28 & 3u ? 0 : 450);   /* (whole, now and then nearer; a slow drift) */
    cam[0] = pic;
    cam[1] = hh * 256 / gm_n * 1000 / (z < 700 ? 700 : z);
    cam[2] = w * 128 + ((int32_t)(h >> 21 & 255u) - 128) * w / 16 + ((int32_t)(h >> 3 & 63u) - 32) * w * ph / 512;
    cam[3] = z > 1200 ? hh * FC_ANC[pic] * 256 / 100 : hh * 128;
    cam[4] = 0;                                         /* (the owner: "dibujar mejor las imagenes": never mirrored) */
}
static int fc_tx(const int32_t *a, uint32_t md, int32_t gx, int32_t gy)
{
    int32_t A = fc_at(a, gx, gy, 1000);
    switch (md & 7u) {
    case 5: return gx < gm_c / 2 + (int32_t)(md >> 8 & 15u) - 8 + (int32_t)(pl_hash(md + (uint32_t)gy / 3u) % 9u) - 4 ? A : fc_at(a + 5, gx, gy, 1000);   /* (torn) */
    default: return A;
    }
}
static void gm_xor(int32_t c, int32_t r) { if ((uint32_t)c < (uint32_t)gm_c && (uint32_t)r < (uint32_t)gm_n) gm[r][c >> 3] ^= (uint8_t)(0x80u >> (c & 7)); }
static void gm_blocks(int32_t n, uint32_t sd)           /* interference: blocks small to huge, each drifting its own way, thrown again on its own beat */
{
    int32_t i, x, y;
    n = n * GM_CALM / 100;                              /* (beta80: calmer, everywhere) */
    for (i = 0; i < n; i++) {
        uint32_t per = 300u + pl_hash(sd + (uint32_t)i) % 1200u, h = pl_hash(sd + (uint32_t)i * 977u + (ik_t + (uint32_t)i * 311u) / per * 2654435761u);
        int32_t cl = 2, bw,                             /* (beta80: the big squares alone; were small to a whole row) */ bh, bx, by, sp = (int32_t)(h >> 4 & 63u) - 32, md = (int32_t)(h >> 12 & 3u) == 3 ? 2 : (int32_t)(h >> 12 & 1u);
        bw = cl == 0 ? 1 + (int32_t)(h >> 14 & 3u) : cl == 1 ? 6 + (int32_t)(h >> 14 & 7u) : cl == 2 ? 12 + (int32_t)(h >> 14 & 15u) : gm_c;
        bh = cl == 0 ? 1 + (int32_t)(h >> 18 & 1u) : cl == 1 ? 3 + (int32_t)(h >> 18 & 3u) : cl == 2 ? 5 + (int32_t)(h >> 18 & 7u) : 2 + (int32_t)(h >> 18 & 1u);
        if (cl < 3) bw = GS(bw);
        bh = GS(bh);
        bx = (int32_t)(h >> 21 & 63u) + sp * (int32_t)(ik_t % per) / 300; bx = (bx % (gm_c + bw) + gm_c + bw) % (gm_c + bw) - bw;
        by = (int32_t)((h >> 8) % (uint32_t)gm_n) + (cl == 0 ? sp * (int32_t)(ik_t % per) / 900 : 0);
        for (y = 0; y < bh; y++) for (x = 0; x < bw; x++)
            if (md == 0) gm_set(bx + x, by + y); else if (md == 1) { if ((x + y) & 1) gm_set(bx + x, by + y); } else gm_xor(bx + x, by + y);
    }
}
static void gm_put(int32_t c, int32_t r, int v) { if ((uint32_t)c < (uint32_t)gm_c && (uint32_t)r < (uint32_t)gm_n) { uint8_t m = (uint8_t)(0x80u >> (c & 7)); if (v) gm[r][c >> 3] |= m; else gm[r][c >> 3] &= (uint8_t)~m; } }
static void sg_tears(uint32_t k, int32_t c0, int32_t c1)   /* (the owner: "menos ranitas y mas cuadrados ... para algunos
                                                         * golpes"): one hit in two of track k (a loud one always) a still
                                                         * square between columns c0 .. c1 for 260 ms, filled by the track:
                                                         * solid, fine stripes, wide stripes, a checker; as high as its note,
                                                         * bigger as loud and with DIST; its DLY repeats it to the right,
                                                         * as many as FEEDBK; its SPACE makes it taller */
{
    const track_t *t = &trk[k];
    uint32_t ag = anim_at - pl_th[k], h = pl_hash(pl_th[k] * 2654435761u + k);
    int32_t e = (int32_t)trk_level(k) * 8, x, y, w = c1 - c0, s = GS(5 + e / 220 + (t->p[P_DIST] > 20) * 3), bw = s * (1 + (int32_t)(h >> 9 & 1u)),
            sh = s + GS(t->p[P_REV] / 30), reps = t->p[P_DLY] > 8 ? 1 + song.g[G_DFDBK] * 2 / 127 : 0, dx = bw + 2 + (song.g[G_DTIME] & 7),
            nt = ear_last_note[k] ? ear_last_note[k] : 60, r, c, rep, pt = (int32_t)(k + (h >> 12 & 1u)) & 3;
    if (t->p[P_MUTE] || k >= trk_live || !pl_th[k] || ag >= 260u || (!(h & 1u) && e < 700)) return;
    r = (int32_t)(127 - nt) * gm_n / 100 - gm_n / 4 + (int32_t)(h >> 4 & 7u) - 4;
    c = c0 + (int32_t)((h >> 8) % (uint32_t)(w > bw ? w - bw + 1 : 1));
    for (rep = 0; rep <= reps; rep++, pt = (pt + 1) & 3)
        for (y = 0; y < sh; y++) for (x = 0; x < bw && c + x + rep * dx < c1; x++)
            if (!pt || (pt == 1 && !(x & 1)) || (pt == 2 && !(x >> 1 & 1)) || (pt == 3 && !((x ^ y) & 1))) gm_set(c + x + rep * dx, r + y);
}
static int pm_strips;                                  /* (HOME 2: the tracks' strips; HOME 1 the air alone) */
static uint8_t fc_buf[GM_R][GM_B];                     /* (the picture as last drawn: one bit a cell) */
static uint32_t fc_rx, fc_age;                          /* (the transmission caught, how long ago it came in) */
static int32_t fc_fq = 9800, fc_f0 = 9800, fc_f1 = 9800; /* (the scanner's frequency, 0.01 MHz: shown, swept from, locked on) */
static uint8_t fc_cls[2];                               /* (what the scanner caught: the two pictures' kinds) */
static uint8_t fc_dome, fc_dome_go;                                 /* (the owner: "esta que aparezca tambien en home": a station in
                                                         * three the MASTER's dome, live, not a creature) */
/* (the owner: "puede decir en la pantalla human mamal fly etc") each picture's kind, by FC_DAT's order */
/* (FC_KIND, FC_KI: with the pictures) */
#define FC_READ 900u                                    /* (ms it takes to read the picture in, once locked) */
#define FC_TUNE 420u                                    /* (ms the scanner sweeps to a station and pulls it in) */
static void pm_home(void)
{
    uint32_t k, lt = 0, sc = anim_at / FC_SC;
#ifdef EAR_LED
    int32_t rows = (gm_p = 3, gm_c = 80, (ik_y1 - ik_y0) / 3), gx, gy, vo[NTRK], sw;   /* (LED: the whole band the picture's) */
#else
    int32_t rows = (gm_p = 3, gm_c = 80, (ik_y1 - (pm_strips ? 18 : 34) - ik_y0) / 3), gx, gy, vo[NTRK], sw;
#endif
#ifdef EAR_LED
    if (pm_strips) str_cpy(led_hm, "TRACKS", sizeof led_hm);
#endif
    for (k = 0; k < NTRK; k++) if ((int32_t)(pl_th[k] - lt) > 0) lt = pl_th[k];
    ik_hit = lt;
    ik_e = 0;
    for (k = 0; k < NTRK; k++) if (pl_env(k) > ik_e) ik_e = pl_env(k);
    {                                                   /* (the owner: "cada golpe cambie la imagen") each hit the next
                                                         * picture, never more than three a second; drawn only when it
                                                         * changes (a hit, a take, the room), the frames copy it */
        static uint32_t seen, at, tx, lsc, key = 0xFFFFFFFFu;
        uint32_t kk, sd, age;
        int32_t ph;
        if (lt != seen) { seen = lt; if (anim_at - at >= 4000u) {   /* (the scanner: a new station at most each 4 s; the owner: "muy ruidosa") */ at = anim_at; tx++; } }
        if (sc != lsc) { lsc = sc; at = anim_at; tx++; }   /* (at rest: now and then) */
        age = anim_at - at;
        ph = age / 120u > 50u ? 50 : (int32_t)(age / 120u);
        sd = pl_hash(tx * 2654435761u + 77u);
        if (tx != fc_rx) { fc_f0 = fc_fq; fc_f1 = 8800 + (int32_t)(pl_hash(sd ^ 0x9e37u) % 2000u); }
        fc_rx = tx; fc_age = age;
        kk = sd + (uint32_t)ph * 7u + (uint32_t)rows * 131u + (uint32_t)gm_c;
        if (kk != key) {                                /* (drawn again as it drifts: every 120 ms, 6 s at most) */
            int32_t cam[10], fd = age > 2500u ? (int32_t)((age - 2500u) / 10u) : 0;
            uint32_t md = pl_hash(sd ^ 0x5bd1e995u);
            key = kk;
            gm_begin(rows);
            fc_mk(sd, ph, cam, 0u); fc_mk(sd, ph, cam + 5, 1u);
            fc_cls[0] = FC_KI[cam[0]]; fc_cls[1] = (md & 7u) == 5u && FC_KI[cam[5]] != fc_cls[0] ? FC_KI[cam[5]] : 0xFFu;
            fc_dome = pl_hash(sd ^ 0xD03Eu) % 3u == 0u;
            if (fc_dome) { fc_cls[0] = (uint8_t)(FC_NK - 1u); fc_cls[1] = 0xFFu; }   /* ("SIGNAL") */
            fd = 0;                                     /* (the owner: "muy desordenado": the picture kept whole) */
            for (gy = 0; gy < gm_n && !fc_dome; gy++) for (gx = 0; gx < gm_c; gx++)
                if (fc_tx(cam, md, gx, gy) && (!fd || (int32_t)(pl_hash(sd + (uint32_t)(gy * 64 + gx)) % 1000u) >= fd)) gm_set(gx, gy);
            memcpy(fc_buf, gm, sizeof fc_buf);
        }
    }
    pl_ground(IK_K);
    gm_begin(rows);
    sw = gm_c / NTRK;
    if (!pm_strips) {                                   /* HOME 1 (the owner: "deberia sentirse como un escaner de
                                                         * señales"): the scanner sweeps the band to the next station
                                                         * (the frequency running), the picture caught torn sideways and
                                                         * thinned, pulled in as it locks; then held clean */
        if (fc_age < FC_TUNE) {
            int32_t u = (int32_t)(FC_TUNE - fc_age), e = u * u / (int32_t)FC_TUNE;   /* (how far from locked, slowing in) */
            fc_fq = fc_f1 + (fc_f0 - fc_f1) * e / (int32_t)FC_TUNE;
            for (gy = 0; gy < gm_n; gy++) {
                uint32_t h = pl_hash(fc_rx * 977u + (uint32_t)gy / 2u + fc_age / 60u * 131u);
                int32_t sl = ((int32_t)(h % 17u) - 8) * e / 60;
                for (gx = 0; gx < gm_c; gx++) {
                    int32_t sx = gx - sl;
                    if (sx >= 0 && sx < gm_c && fc_buf[gy][sx >> 3] >> (7 - (sx & 7)) & 1 && (int32_t)(pl_hash(h + (uint32_t)gx) % 1000u) >= e * 2) gm_set(gx, gy);
                }
            }
            fc_noise(e / 3);
        } else if (fc_age < FC_TUNE + FC_READ) {        /* (the owner: "que se sienta como un scanner") then read in, top
                                                         * to bottom: above the head what is read, at it a line and the
                                                         * row it reads smeared down, ahead a faint glimpse */
            int32_t hr = (int32_t)(fc_age - FC_TUNE) * gm_n / (int32_t)FC_READ, d;
            fc_fq = fc_f1;
            for (gy = 0; gy < gm_n; gy++) {
                if (gy < hr) { memcpy(gm[gy], fc_buf[gy], GM_B); continue; }
                if (gy == hr) { for (gx = 0; gx < gm_c; gx++) gm_set(gx, gy); continue; }
                d = gy - hr;
                for (gx = 0; gx < gm_c; gx++) {
                    uint32_t h = pl_hash(fc_rx + (uint32_t)(gy * 131 + gx));
                    if (d < 6 ? fc_buf[hr][gx >> 3] >> (7 - (gx & 7)) & 1 && (int32_t)(h % 6u) >= d : fc_buf[gy][gx >> 3] >> (7 - (gx & 7)) & 1 && !(h % 9u)) gm_set(gx, gy);
                }
            }
        } else {
            fc_fq = fc_f1;
            memcpy(gm, fc_buf, sizeof gm);
        }
    }
    if (!pm_strips) { for (k = 0; k < NTRK; k++) { int32_t q = gm_c / 6; sg_tears(k, (int32_t)k * q - q < 0 ? 0 : (int32_t)k * q - q, (int32_t)k * q + 2 * q > gm_c ? gm_c : (int32_t)k * q + 2 * q); } }   /* (the tracks tear it with what they play, each over its number) */
    else {                                              /* HOME 2: each track a strip, rolling on its own (as fast as it
                                                         * plays, a jump of a few rows at each of its hits) */
        static int32_t ro[NTRK];
        static uint32_t th[NTRK], la;
        uint32_t dt = ik_t - la < 200u ? ik_t - la : 0u;
        la = ik_t;
        for (k = 0; k < NTRK; k++) {
            if (pl_th[k] != th[k]) { int32_t a = (int32_t)(pl_hash(pl_th[k]) % 11u) - 5; th[k] = pl_th[k]; ro[k] += (a ? a : 3) * 256; }
            ro[k] += (int32_t)dt * pl_env(k) / 300 * (k & 1u ? -1 : 1);
            vo[k] = ((ro[k] >> 8) % gm_n + gm_n) % gm_n;
        }
        for (gy = 0; gy < gm_n; gy++)
            for (gx = 0; gx < gm_c; gx++) {
                uint32_t t = (uint32_t)(gx / sw) % NTRK;
                int32_t sy = (gy + vo[t]) % gm_n;
                if (gx % sw == sw - 1) continue;        /* (a column of night between two strips) */
                if (t >= trk_live || trk[t].p[P_MUTE]) { if (!(pl_hash((uint32_t)(gy * 64 + gx) + ik_t / 200u) % 23u)) gm_set(gx, gy); continue; }   /* (silent: the night) */
                if (fc_buf[sy][gx >> 3] >> (7 - (gx & 7)) & 1) gm_set(gx, gy);
            }
        for (k = 0; k < NTRK; k++) sg_tears(k, (int32_t)k * sw, (int32_t)k * sw + sw - 1);   /* each strip: its track's own signal */
    }
    {   /* (HOME 1: a signal comes in clean, the interference grows as it ages) */
        int32_t ag = pm_strips ? 0 : (int32_t)(fc_age > 4000u ? 4000u : fc_age);
    (void)ag;
    fc_noise(ik_v[0] / 20);   /* (knob 1: how much the air hisses; HOME 1: a hit more) */
    gm_blocks(ik_v[3] * 3 / 1000, 0x51u);   /* (knob 4: blocks drifting) */
    gm_mosh(ik_v[2] / 6, ik_t / 400u * 2654435761u);
    }   /* (knob 3: rows slip, blocks copied) */
    for (gy = 0; pm_strips && gy < gm_n; gy++) for (gx = sw - 1; gx < gm_c; gx += sw) gm[gy][gx >> 3] &= (uint8_t)~(0x80u >> (gx & 7));   /* (the strips kept apart) */
    gm_hit();
    if (!pm_strips && fc_dome && fc_age >= FC_TUNE) fc_dome_go = 1;   /* (the dome: play_mid draws it, the cells over it:
                                                         * it is in the second segment, play_mid the gate) */
    else gm_draw(ik_y0);
    if (!pm_strips) {                                   /* (the scanner: SCAN or LOCK, the frequency; under the picture the
                                                         * band running under a still needle) */
        char b[16] = "SCAN 000.00";
        int32_t n = fc_fq, yb = ik_y0 + rows * gm_p + 3, m, x;
        if (fc_age >= FC_TUNE) str_cpy(b, fc_age < FC_TUNE + FC_READ ? "READ" : "LOCK", 5), b[4] = ' ';
        b[10] = (char)('0' + n % 10); n /= 10; b[9] = (char)('0' + n % 10); n /= 10;
        b[7] = (char)('0' + n % 10); n /= 10; b[6] = (char)('0' + n % 10); n /= 10; b[5] = n ? (char)('0' + n % 10) : ' ';
#ifdef EAR_LED
        str_cpy(led_hm, b, sizeof led_hm);              /* (LED: not on the picture: the dim line under it) */
#else
        pl_sq(0, ik_y0, text_w(&AF_M, b) + 10, 18, IK_K);   /* (the owner: "agrandar bastante numeros y letras") */
        cv_text_on(4, PL_CAPY(M, ik_y0 + 9), &AF_M, b, IK_W, IK_K);
#endif
        for (m = 0; m < 2; m++) {                       /* (what it is: guessed while it scans, then the kind and how sure) */
            uint32_t c = fc_cls[m], q = pl_hash(fc_rx * 31u + (uint32_t)m);
            char t[16];
            if (c >= FC_NK) break;
            if (fc_age < FC_TUNE) c = pl_hash(fc_age / 70u + (uint32_t)m * 7u) % FC_NK;
            str_cpy(t, FC_KIND[c], 9);
            if (fc_age >= FC_TUNE) {
                uint32_t v = 61u + q % 38u, l = str_len(t);
                if (fc_age < FC_TUNE + FC_READ) v = v * (fc_age - FC_TUNE) / FC_READ;
                t[l] = ' '; t[l + 1] = (char)('0' + v / 10u); t[l + 2] = (char)('0' + v % 10u); t[l + 3] = '%'; t[l + 4] = 0;
            }
#ifdef EAR_LED
            if (!m) { char *e = t; while (*e && *e != ' ') e++; *e = 0; str_cpy(led_hm + 5, t, sizeof led_hm - 5); }   /* ("LOCK BIRD") */
        }
        (void)yb; (void)x;
#else
            pl_sq(0, ik_y0 + 18 + m * 17, text_w(&AF_M, t) + 10, 17, IK_K);
            cv_text_on(4, PL_CAPY(M, ik_y0 + 26 + m * 17), &AF_M, t, fc_age < FC_TUNE ? ik_g(50) : IK_W, IK_K);
        }
#endif
#ifndef EAR_LED
        pl_sq(0, yb, 240, 14, IK_K);
        for (m = fc_fq / 10 - 16; m <= fc_fq / 10 + 16; m++) {   /* (a tick each 0.1 MHz, 8 px apart; each MHz tall) */
            x = 120 + (m * 10 - fc_fq) * 8 / 10;
            if (x < 0 || x > 239) continue;
            pl_sq(x, yb + (m % 10 ? 8 : 2), 1, m % 10 ? 4 : 10, m % 10 ? ik_g(50) : IK_W);
            if (!(pl_hash((uint32_t)m * 2654435761u) % 6u)) pl_sq(x - 1, yb + 1, 3, 3, ik_g(70));   /* (stations heard there) */
        }
        pl_sq(119, yb - 3, 3, 17, IK_W);                /* (the needle) */
#endif
    }
    for (k = 0; k < NTRK; k++) {
        char d[2] = {(char)('1' + k), 0};
#ifdef EAR_LED                                          /* (LED: the tracks' numbers, the one picked white, a silent one dim) */
        (void)d; break;                                 /* (LED: no numbers on the picture; the tears are the tracks) */
#endif
        int32_t x = 20 + 40 * (int32_t)k, yy = ik_y1 - 8, sel = k == song.sel % NTRK;
        pl_sq(x - 9, yy - 8, 18, 16, sel ? IK_W : IK_K);
        pl_text_c(x, yy, &AF_S, 0, d, sel ? IK_K : (trk[k].p[P_MUTE] ? ik_g(40) : IK_W), sel ? IK_W : IK_K);
    }
}
/* (beta66, the owner: "rehace las paginas viejas") NOIR's plain pages: the old coloured ones (the steps, the roll, the
 * slots, the projects, the waveforms) drawn again on the one grid of cells, white on the night. A page is a matrix: rows
 * by columns of blocks, what each block is from the page's own function (ikm_f): -1 nothing, 0 a dot, else bits: 1 a
 * block, 2 as wide as its column (touching the next), 4 its cells every other one (faint: a chance, a part cut), 8 its
 * frame alone. The step playing a mark over its column, the cursor's one under it */
typedef int (*ikm_f)(int32_t r, int32_t c);
static int32_t ikm_rh, ikm_top, ikm_c0, ikm_cw, ikm_sel = -1;   /* ikm_sel: the row whose cell under the cursor is boxed */
static void ik_mat(int32_t top, int32_t rows, int32_t nr, int32_t nc, int32_t c0, int32_t cw, ikm_f f, int32_t play, int32_t cur)
{
    int32_t r, c, x, y, w;
    ikm_rh = (rows - 2) / nr; if (ikm_rh < 1) ikm_rh = 1;
    ikm_top = top; ikm_c0 = c0; ikm_cw = cw;
    for (r = 0; r < nr; r++)
        for (c = 0; c < nc; c++) {
            int v = f(r, c), h = ikm_rh - (ikm_rh > 2);
            int32_t x0 = c0 + c * cw, y0 = top + 1 + r * ikm_rh;
            if (v < 0) continue;
            if (!v) { gm_set(x0 + (cw - 1) / 2, y0 + (h - 1) / 2); continue; }
            w = cw - 1 + ((v & 2) != 0);
            for (y = 0; y < h; y++)
                for (x = 0; x < w; x++)
                    if (v & 8 ? (x == 0 || y == 0 || x == w - 1 || y == h - 1) : !(v & 4) || !((x + y) & 1)) gm_set(x0 + x, y0 + y);
        }
    for (x = 0; x < cw - 1; x++) {
        if (play >= 0 && play < nc) gm_set(c0 + play * cw + x, top);
        if (cur >= 0 && cur < nc) gm_set(c0 + cur * cw + x, top + 1 + nr * ikm_rh);
    }
    if (cur >= 0 && cur < nc) {                         /* (the owner: "que se vea la seleccion"): the cursor's column
                                                         * framed its whole height, the cell picked boxed */
        int32_t xa = c0 + cur * cw - 1, xb = c0 + cur * cw + cw - 1;
#ifndef EAR_LED                                         /* (beta105, the owner: "tipografias encimadas": on the LED its dashed
                                                         * sides read as letters; the box and the line under it say it) */
        for (y = top + 1; y <= top + nr * ikm_rh; y++) { if (y & 1) { gm_set(xa, y); gm_set(xb, y); } }
#endif
        if (ikm_sel >= 0 && ikm_sel < nr) {
            int32_t ya = top + ikm_sel * ikm_rh, yb = top + 1 + (ikm_sel + 1) * ikm_rh - (ikm_rh > 2);
            for (x = xa - 1; x <= xb + 1; x++) { gm_set(x, ya); gm_set(x, yb); }
            for (y = ya; y <= yb; y++) { gm_set(xa - 1, y); gm_set(xa, y); gm_set(xb, y); gm_set(xb + 1, y); }
        }
    }
    ikm_sel = -1;
}
static int32_t ikm_y(int32_t r) { return ik_y0 + (ikm_top + 1 + r * ikm_rh) * gm_p + ikm_rh * gm_p / 2; }   /* a row's middle, px */
static void ik_g0(void) { pl_ground(IK_K); gm_begin((ik_y1 - ik_y0) / gm_p); }
static void ik_tag(int32_t x, int32_t y, const char *s, int on)   /* small words on the night (x < 0: right-aligned at -x) */
{
#ifdef EAR_LED                                          /* (LED: the words lit, the one picked white, a ring of dark round them) */
    if (x < 0) x = -x - led_w(s, 1);
    if (x < 0) x = 0;
    {                                                   /* (too long for the line: broken at a space, the first part a line up) */
        uint32_t n = str_len(s), mx = (uint32_t)((243 - x) / 18), i, sp = 0;
        if (n > mx && n < 40u) {
            char a[40];
            for (i = 0; i <= mx && i < n; i++) if (s[i] == ' ') sp = i;
            if (sp) {
                str_cpy(a, s, sp + 1u);
                led_text(x, y - 34, a, on < 0 ? LED_M : LED_W, LED_0, 1);
                str_cpy(a, s + sp + 1u, sizeof a);
                if (str_len(a) > mx) a[mx] = 0;
                led_text(x, y - 10, a, on < 0 ? LED_M : LED_W, LED_0, 1);
                return;
            }
        }
    }
    led_text(x, y - 10, s, on < 0 ? LED_M : LED_W, LED_0, 1);
    return;
#endif
    int32_t w = text_w(&AF_M, s);                       /* (the owner: "agrandar bastante numeros y letras") */
    if (x < 0) x = -x - w;
    pl_sq(x - 2, y - 8, w + 4, 16, on > 0 ? IK_W : IK_K);
    cv_text_on(x, PL_CAPY(M, y), &AF_M, s, on > 0 ? IK_K : on < 0 ? ik_g(50) : IK_W, on > 0 ? IK_W : IK_K);
}
static const track_t *ikm_t;
static uint32_t ikm_b, ikm_n;
static int32_t ikm_lo;
/* SEQ STEP: the eight lanes by sixteen steps; a hit a block, an accent touching the next, a chance faint */
static int ikf_step(int32_t r, int32_t c)
{
    const step_t *st = &ikm_t->step[(ikm_b + (uint32_t)c) % NSTEP];
    uint32_t m = step_lanes_of(ikm_t, st), ac = step_accents_of(ikm_t, st);
    if (ikm_b + (uint32_t)c >= ikm_n) return -1;
    if (!(m >> r & 1u)) return 0;
    return 1 | (ac >> r & 1u ? 2 : 0) | (st->probability && st->probability < 100u ? 4 : 0);
}
static void pm_step(void)
{
    const track_t *t = TSEL;
    uint32_t l, pl = song.playing ? seq_src(t, t->seq_idx) : 0xFFFFu;
    ikm_t = t; ikm_b = (uint32_t)ui.bank * 16u; ikm_n = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP);
    static const char *const LN[8] = {"KK", "SN", "CP", "CH", "OH", "TM", "RM", "PC"};   /* (large: two letters) */
    ik_g0();
    ikm_sel = (int32_t)(ui.lane % NLANE);
    ik_mat(0, gm_n, NLANE, 16, 11, 3, ikf_step, (int32_t)(pl - ikm_b), (int32_t)(ui.cursor - ikm_b));
    gm_draw(ik_y0);
    for (l = 0; l < NLANE; l++)
#ifdef EAR_LED                                          /* (LED: the lane picked named, the others the dots alone) */
        if (l == ui.lane % NLANE)
#endif
        ik_tag(0, ikm_y((int32_t)l), LN[l], l == ui.lane % NLANE ? 1 : -1);
}
/* SEQ GEN: what will sound, a row a track (the one thrown whole, the others faint) */
static int ikf_gen(int32_t r, int32_t c)
{
    const track_t *t = &trk[r];
    const step_t *s = &t->step[(uint32_t)c % (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP)];
    if ((uint32_t)r >= trk_live || s->time != ST_NOTE || !(s->n || s->hit)) return 0;
    return (uint32_t)r == song.sel % NTRK ? 3 : 5;
}
C2_FN static void pm_gen(void)
{
    const track_t *t = TSEL;
    uint32_t k;
    char d[2] = {0, 0};
    ik_g0();
    ik_mat(0, gm_n, NTRK, 16, 8, 3, ikf_gen, song.playing ? (int32_t)(seq_src(t, t->seq_idx) % 16u) : -1, -1);
    if (gn_t0 && fm1_ms - gn_t0 < 360u) gm_mosh(700, fm1_ms / 60u * 2654435761u);   /* (a throw: shaken a moment) */
    gm_draw(ik_y0);
    for (k = 0; k < NTRK; k++) { d[0] = (char)('1' + k); ik_tag(6, ikm_y((int32_t)k), d, k == song.sel % NTRK ? 1 : -1); }
}
/* SEQ NOTE: the roll, a row a semitone (each C dotted and named), a note a block as long as its TIEs */
static int ikf_note(int32_t r, int32_t c)
{
    int32_t n = ikm_lo - r, i = c;
    uint32_t j;
    const step_t *s;
    if (ikm_b + (uint32_t)c >= ikm_n) return -1;
    while (i > 0 && ikm_t->step[(ikm_b + (uint32_t)i) % NSTEP].time == ST_TIE) i--;
    s = &ikm_t->step[(ikm_b + (uint32_t)i) % NSTEP];
    if (s->time == ST_NOTE)
        for (j = 0; j < s->n && j < 4u; j++)
            if (s->note[j] == n) return 2 | 1 | (i == c && s->flags & SF_ACCENT ? 0 : 0) | (s->probability && s->probability < 100u ? 4 : 0);
    return n % 12 ? -1 : 0;
}
static void pm_note(void)
{
    const track_t *t = TSEL;
    uint32_t i, j, pl = song.playing ? seq_src(t, t->seq_idx) : 0xFFFFu;
    int32_t lo = 127, hi = 0, n;
    char nm[8];
    ikm_t = t; ikm_b = (uint32_t)ui.bank * 16u; ikm_n = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP);
    for (i = 0; i < 16u; i++) {
        const step_t *s = &t->step[(ikm_b + i) % NSTEP];
        if (s->time == ST_NOTE) for (j = 0; j < s->n && j < 4u; j++) { if (s->note[j] < lo) lo = s->note[j]; if (s->note[j] > hi) hi = s->note[j]; }
    }
    if (hi < lo) lo = hi = 60;
    lo -= 1; hi += 1;
    if (hi - lo < 12) { lo -= (12 - (hi - lo)) / 2; hi = lo + 12; }
    if (hi - lo > 18) { lo = (lo + hi) / 2 - 9; hi = lo + 18; }
    ikm_lo = hi;
    ik_g0();
#ifdef EAR_LED
    ik_mat(0, gm_n, hi - lo + 1, 16, 12, 3, ikf_note, (int32_t)(pl - ikm_b), -1);   /* (beta117: the cursor a line, below) */
#else
    ik_mat(0, gm_n, hi - lo + 1, 16, 12, 3, ikf_note, (int32_t)(pl - ikm_b), (int32_t)(ui.cursor - ikm_b));
#endif
    {   /* (beta85, the owner: "el piano roll esta dificil de entender, le falta informacion de teclas") a keyboard at
         * the left, a key a row (a white key 4 cells, a black one 2), the keys of the step under the cursor and of the
         * one playing pushed out to the grid; the cursor's notes named (inverted), else every C (dim) */
        const step_t *cs = &t->step[ui.cursor % NSTEP], *ps = pl < NSTEP ? &t->step[pl % NSTEP] : 0;
        int32_t r, x, y, h = ikm_rh - (ikm_rh > 2);
        uint32_t on, cn;
        for (n = lo; n <= hi; n++) {
            r = hi - n;
            on = 0; cn = 0;
            if (cs->time == ST_NOTE) for (j = 0; j < cs->n && j < 4u; j++) cn |= cs->note[j] == n;
            if (ps && ps->time == ST_NOTE) for (j = 0; j < ps->n && j < 4u; j++) on |= ps->note[j] == n;
            for (y = 0; y < h; y++)
#ifdef EAR_LED                                          /* (beta117, the owner: "se superpone": the keys narrower, a held one a
                                                         * cell out, the names in the gap between them and the grid) */
                for (x = 0; x < ((0x54Au >> (n % 12)) & 1u ? 2 : 3) + (on || cn); x++)
#else
                for (x = 0; x < ((0x54Au >> (n % 12)) & 1u ? 2 : 4) + (on || cn ? 6 : 0); x++)
#endif
                    gm_set(x, ikm_top + 1 + r * ikm_rh + y);
        }
        gm_draw(ik_y0);
        {                                               /* the names: the cursor's notes first, then the Cs clear of them */
            int32_t dy[24], nd = 0, pass, q, ok;
            for (pass = 0; pass < 2; pass++)
                for (n = hi; n >= lo; n--) {
                    int32_t yy = ikm_y(hi - n);
                    cn = 0;
                    if (cs->time == ST_NOTE) for (j = 0; j < cs->n && j < 4u; j++) cn |= cs->note[j] == n;
                    if (pass ? cn || n % 12 : !cn) continue;
                    for (ok = 1, q = 0; q < nd; q++) if (yy - dy[q] < 16 && dy[q] - yy < 16) ok = 0;
                    if (!ok || nd >= 24) continue;
                    note_name(nm, (uint32_t)n);
#ifdef EAR_LED
                    led_stext(47 - ((int32_t)str_len(nm) * 4 - 1) * 3, yy - 7, nm, pass ? LED_D : LED_W);
#else
                    ik_tag(-46, yy, nm, pass ? -1 : 1);
#endif
                    dy[nd++] = yy;
                }
        }
#ifdef EAR_LED
        {   /* (beta117, the owner: "dejaria los puntitos, agregaria rayitas por compas y los pasos elegidos con una linea
             * bien contrastada") under the grid a mark each beat (four steps), a bar's first step's taller and white; the
             * step picked a white line the grid's whole height */
            int32_t gy0 = ik_y0 + (ikm_top + 1) * gm_p, gy1 = ik_y0 + (ikm_top + 1 + (hi - lo + 1) * ikm_rh) * gm_p, c;
            for (c = 0; c < 16; c++) {
                uint32_t st = ikm_b + (uint32_t)c;
                if (st >= ikm_n || st % 4u) continue;
                pl_sq(48 + c * 12, gy1 + 1, 3, st % 16u ? 3 : 6, st % 16u ? 0x4A4Au : LED_X);   /* (0x4A4A: a plain #c8, gfx.c) */
            }
            c = (int32_t)(ui.cursor - ikm_b);
            if (c >= 0 && c < 16) pl_sq(48 + c * 12 + 3, gy0, 3, gy1 - gy0, LED_X);
        }
#endif
    }
}
/* LFO MSEQ: the sixteen levels as columns of blocks, past LEN a dot */
static int ikf_ms(int32_t r, int32_t c)
{
    int32_t v = ikm_t->p[P_MS0 + c];
    if ((uint32_t)c >= ikm_n) return r == 7 ? 0 : -1;
    return 7 - r < (v + 8) / 16 ? 3 : r == 7 ? 0 : -1;
}
static void pm_mseq(void)
{
    ikm_t = TSEL; ikm_n = ikm_t->p[P_MSLEN] > 0 ? (uint32_t)ikm_t->p[P_MSLEN] : 1u;
    ik_g0();
    ik_mat(0, gm_n, 8, 16, 6, 3, ikf_ms, -1, (int32_t)ms_ui_step);
    gm_draw(ik_y0);
}
/* SEQ EUCLID / FUGUE (the owner: "euclid mas grande"): the pattern round a ring as wide as the screen, the hits blocks
 * joined by lines of cells (the euclid's polygon), an empty step a dot, the one playing framed large, FUGUE's heads
 * framed small; how many hits of how many, large, in the middle */
static void gm_ln(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int32_t i, n = x1 - x0 < 0 ? x0 - x1 : x1 - x0, m = y1 - y0 < 0 ? y0 - y1 : y1 - y0;
    if (m > n) n = m;
    for (i = 0; i <= n; i++) gm_set(x0 + (x1 - x0) * i / (n ? n : 1), y0 + (y1 - y0) * i / (n ? n : 1));
}
static void gm_box(int32_t x, int32_t y, int32_t r, int fill)
{
    int32_t i, j;
    for (j = -r; j <= r; j++) for (i = -r; i <= r; i++) if (fill || i == -r || i == r || j == -r || j == r) gm_set(x + i, y + j);
}
C2_FN static void pm_ring(void)
{
    const track_t *t = TSEL;
    uint32_t i, k, h = 0, len = (uint32_t)clamp(t->p[P_SLEN], 1, 32), pl = song.playing ? seq_src(t, t->seq_idx) % len : 99u, ti = song.sel % NTRK;
    int32_t cy, rx = 26, ry, fx = -1, fy = 0, px = 0, py = 0, x, y;
    char b[12];
    ik_g0();
    cy = gm_n / 2; ry = gm_n / 2 - 3;
    for (i = 0; i <= len; i++) {                        /* (the hits: blocks, a line from one to the next) */
        uint32_t a = 49152u + (i % len) * 65536u / len;
        const step_t *s = &t->step[i % len];
        x = 30 + og_cos(a) * rx / 32768; y = cy + og_sin(a) * ry / 32768;
        if (i == len) { if (fx >= 0) gm_ln(px, py, fx, fy); break; }
        if (s->time == ST_NOTE && (s->n || s->hit)) {
            h++;
            gm_box(x, y, 1, 1);
            if (fx < 0) { fx = x; fy = y; } else gm_ln(px, py, x, y);
            px = x; py = y;
        } else gm_set(x, y);
        if (i == pl) gm_box(x, y, 3, 0);
        if (cur_page()->graph == GR_FUGUE)
            for (k = 0; k < FG_HEADS; k++)
                if (fg_set[ti][k].rate && (song.playing ? fg_head[ti][k].idx % len : k * len / 3u) == i) gm_box(x, y, 2, 0);
    }
    gm_draw(ik_y0);
    fmt_int(b, (int32_t)h); str_cat(b, "/", 2); fmt_int(b + str_len(b), (int32_t)len);
    {
        int32_t w = text_w(&AF_L, b), my = ik_y0 + cy * gm_p + 2;
        pl_sq(120 - w / 2 - 6, my - 16, w + 12, 32, IK_K);
        cv_text_on(120 - w / 2, PL_CAPY(L, my), &AF_L, b, IK_W, IK_K);
#ifdef EAR_LED
        if (!h && str_eq(cur_page()->title, "EUCLID")) {   /* (UI-clear: empty, what to do: turn the first knob) */
            char g[20] = "GIRA ";
            str_cat(g, pl_card[0].l, sizeof g);
            led_stext(120 - ((int32_t)str_len(g) * 4 - 1) * 3 / 2, my + 21, g, 0x8410u);
        }
#endif
    }
}
/* SCL KEY: the twelve notes, the scale's a block (ROOT touching), the rest a dot, the last played marked; the key named */
static int ikf_key(int32_t r, int32_t c)
{
    uint32_t rt = (uint32_t)clamp(ikm_t->p[P_ROOT], 0, 11);
    (void)r;
    return (ikm_n >> (((uint32_t)c + 12u - rt) % 12u)) & 1u ? (uint32_t)c == rt ? 3 : 1 : 0;
}
C2_FN static void pm_scale(void)
{
    const track_t *t = TSEL;
    uint32_t i;
    const char *u = "";
    char b[32];
    ikm_t = t; ikm_n = scale_mask(t) & 0xFFFu;
    ik_g0();
    ik_mat(gm_n / 2 - 6, 12, 1, 12, 0, 5, ikf_key, (int32_t)(last_note % 12u), -1);
    gm_draw(ik_y0);
#ifdef EAR_LED                                          /* (LED: a letter a key, the sharps a '#' a line up; the root white) */
    for (i = 0; i < 12u; i++) {
        char c[2] = {(0x54Au >> i & 1u) ? '#' : NOTE_NM(i)[0], 0};
        led_text((int32_t)i * 20 + 3, (0x54Au >> i & 1u) ? ik_y1 - 45 : ik_y1 - 21, c,
                 i == (uint32_t)clamp(t->p[P_ROOT], 0, 11) ? LED_W : LED_M, LED_0, 1);
    }
#else
    for (i = 0; i < 12u; i++) ik_tag((int32_t)i * 20 + 2, (0x54Au >> i & 1u) ? ik_y1 - 28 : ik_y1 - 10, NOTE_NM(i), -1);   /* (the sharps a line up) */
#endif
    str_cpy(b, NOTE_NM((uint32_t)clamp(t->p[P_ROOT], 0, 11)), 4);
    str_cat(b, " ", 2);
    if (bt_hw_seg()) str_cat(b, SCL_LONG[(uint32_t)t->p[P_SCALE] % NELEM(SCL_LONG)], 30 - str_len(b));
    else param_format(&TP[P_SCALE], t->p[P_SCALE], b + str_len(b), &u);
    text_fit(b, sizeof b, b, &AF_M, 216);
    ik_label(b, 0);
}
/* GLO MIX: the six tracks' levels as columns of blocks (the one picked touching, a muted one a dot) */
static int ikf_mix(int32_t r, int32_t c)
{
    if (trk[c].p[P_MUTE]) return r == 9 ? 0 : -1;
    return 9 - r < (int32_t)trk_level((uint32_t)c) * 10 / 128 + 1 ? (uint32_t)c == song.sel % NTRK ? 3 : 1 : -1;
}
C2_FN static void pm_mix(void)   /* (beta103, the owner: "las barras de mixer deberian ser mas finas") a track a thin fader: its
                            * rail a dim line, the level three dots wide on it, the one picked white, the others grey;
                            * muted: the rail alone, a dot at its foot */
{
    uint32_t k;
    char d[2] = {0, 0};
    int32_t top = ik_y0 + 6, base = ik_y1 - 20;
    (void)ikf_mix;
    pl_ground(IK_K);
    for (k = 0; k < NTRK; k++) {
        int32_t xc = (int32_t)k * 40 + 18, h = (base - top) * (int32_t)trk_level(k) / 127, y;
        int on = k == song.sel % NTRK;
        for (y = top; y < base; y += 6) pl_sq(xc + 3, y, 3, 3, ik_g(28));
        if (trk[k].p[P_MUTE]) { pl_sq(xc, base - 3, 9, 3, ik_g(55)); }
        else if (h > 0) pl_sq(xc, base - h, 9, h, on ? IK_W : ik_g(62));
        if (on) pl_sq(xc - 6, base + 3, 21, 3, IK_W);   /* (the one the knobs edit: underlined) */
        d[0] = (char)('1' + k);
        ik_tag(xc + 1, ik_y1 - 8, d, on ? 1 : -1);
    }
}
/* SAVE PRESETS (the user's): the 32 slots, a block where one is kept, the one picked framed; its name */
static int ikf_user(int32_t r, int32_t c)
{
    uint32_t k = (uint32_t)(r * 8 + c);
    return (up_used(k) ? 1 : 0) | (k == ui.uslot ? 8 : 0);
}
C2_FN static void pm_user(void)
{
    char b[16], nm[13];
    ik_g0();
    ik_mat(8, gm_n - 8, 4, 8, 2, 7, ikf_user, -1, -1);
    gm_draw(ik_y0);
    up_slot_label(b, ui.uslot);
    if (up_used(ui.uslot)) up_name(ui.uslot, nm); else str_cpy(nm, "EMPTY", sizeof nm);
    ik_label(nm, b);
}
/* SAVE PROJECTS: the eight projects, a block where one holds music (the one open touching), the one picked framed */
static int ikf_lib(int32_t r, int32_t c)
{
    uint32_t i = (uint32_t)(r * 4 + c), cur = i == song_cur && !song_draft;
    return (cur ? 3 : lib.mask[i] & 15u ? 1 : 0) | (i == song_save_target % NSONG ? 8 : 0);
}
C2_FN static void pm_lib(void)
{
    uint32_t pk = song_save_target % NSONG;
    char nm[16];
    ik_g0();
    ik_mat(8, gm_n - 8, 2, 4, 0, 15, ikf_lib, -1, -1);
    gm_draw(ik_y0);
    if (pk == song_cur && !song_draft) project_cur_name(nm); else str_cpy(nm, lib.name[pk], sizeof nm);
    if (!nm[0]) str_cpy(nm, pk == song_cur || lib.mask[pk] ? pl_tr("SIN NOMBRE", "NO NAME") : pl_tr("VACIO", "EMPTY"), sizeof nm);
    ik_label(nm, 0);
}
/* SAVE PARTS: the four parts (kept a block, the one playing touching, the one picked framed), the arrange under them */
static int ikf_part(int32_t r, int32_t c)
{
    (void)r;
    return (graph_project_used((uint32_t)c) ? 1 : 0) | (live.cur == (int8_t)c && song.playing ? 2 : 0) | ((uint32_t)c == (((uint32_t)song.g[G_SLOT] - 1u) & 3u) ? 8 : 0);
}
static int ikf_arr(int32_t r, int32_t c)
{
    (void)r;
    if ((uint32_t)c >= chain_config.count) return -1;
    return chain.running && chain.row == (uint32_t)c ? 3 : 5;
}
C2_FN static void pm_parts(void)
{
    ik_g0();
    ik_mat(0, gm_n / 2, 1, 4, 0, 15, ikf_part, -1, -1);
    ik_mat(gm_n / 2, gm_n / 2, 1, 15, 0, 4, ikf_arr, -1, -1);
    gm_draw(ik_y0);
    if (!chain_config.count) ik_tag(4, ik_y1 - 14, pl_tr("ROW: AGREGA FILAS", "ROW: ADD ROWS"), -1);
}
/* (beta118, FM V10.9.23: "una especie de piano roll de partes") ARRANGE's grid on the LEDs: 8 bars across (9 dots each),
 * the lanes down (the rows' parts, T1..T6, the scenes). A cell's light says its part (A whole white, B white, C mid,
 * D dim, ALL striped), a silent one a dot; a row's bars touching; the bar playing a line, the cursor a mark under its
 * bar and its lane's number white. REC: the strip says it */
static void pm_arr(void)
{
    static const uint16_t LV[5] = {LED_X, LED_P, LED_W, LED_M, LED_X};
    uint32_t w0 = ar_win(), n = chain_config.count, tot = ar_total(), pb = ar_play(), i, k;
    int32_t y0 = ik_y0, x, y;
    char b[8];
    pl_ground(LED_0);
    for (i = 0; i < 8u; i++) {                          /* the strip: a row's part at its first bar shown */
        uint32_t bb = w0 + i, off, r = ar_row(bb, &off);
        x = 24 + 27 * (int32_t)i;
        if (r < n && (off == 0u || i == 0u)) {
            const char *nm = str_nth(PART_NAME, chain_config.row[r].slot % (PART_ALL + 1u));
            uint32_t room = chain_config.row[r].bars - off;
            str_cpy(b, nm, sizeof b);
            if (room < 2u) b[1] = 0;
            led_stext(x, y0, b, r == ui.song_row ? LED_W : LED_M);
        } else if (bb == tot && n < CHAIN_ROWS)
            led_stext(x + 9, y0, "+", ui.song_row == n ? LED_W : LED_D);
        if (!i) pl_sq(ar_k ? 9 : 6, y0 + 6, ar_k ? 3 : 12, 3, ar_k ? LED_T : LED_X);   /* (the strip's lane mark) */
        if (bb == ar_bar && ar_k != 0u)                 /* (the cursor's bar, under the grid) */
            pl_sq(x, y0 + 114, 24, 3, LED_X);
        else if (bb == ar_bar)
            pl_sq(x, y0 + 15, 24, 3, LED_X);
    }
    if (ar_rec) {                                       /* REC: the part sounding, right */
        str_cpy(b, "REC ", sizeof b);
        b[4] = ar_part >= 0 ? (char)('A' + ar_part) : '-'; b[5] = 0;
        pl_sq(144, y0, 96, 15, LED_0);
        led_stext(180, y0, b, LED_W);
    }
    for (k = 0; k < NTRK; k++) {                        /* T1..T6 */
        y = y0 + 18 + 15 * (int32_t)k;
        pl_sq(ar_k == k + 1u ? 6 : 9, y + 6, ar_k == k + 1u ? 12 : 3, 3, ar_k == k + 1u ? LED_X : LED_T);   /* (the lane: a mark, the
                                                         * one picked white; numbers broke up on the dots) */
        for (i = 0; i < 8u; i++) {
            int c = ar_cv(k, w0 + i), nx = ar_cv(k, w0 + i + 1u);
            x = 24 + 27 * (int32_t)i;
            if (c < 0) continue;
            if (c == (int)PART_ALL + 1) { pl_sq(x + 9, y + 6, 3, 3, LED_T); continue; }
            {
                uint32_t p = (uint32_t)c & 7u, wd = 24;
                if (i < 7u && nx == c && ar_row(w0 + i, 0) == ar_row(w0 + i + 1u, 0)) wd = 27;   /* (one row: touching) */
                if (p == PART_ALL) { pl_sq(x, y + 3, wd, 3, LV[p]); pl_sq(x, y + 9, wd, 3, LV[p]); }
                else if (p == 3u) { int32_t xx; for (xx = 0; xx < (int32_t)wd; xx += 6) pl_sq(x + xx, y + 3, 3, 9, LED_W); }   /* (D:
                                                         * every other column, apart from C) */
                else pl_sq(x, y + 3, wd, 9, LV[p % 5u]);
                if (c & 8) pl_sq(x + 9, y + 6, 6, 3, LED_0);   /* (a variation: a gap in it) */
            }
        }
    }
    y = y0 + 108;                                       /* the scenes: a mark where a row stores one */
    pl_sq(ar_k == 7u ? 6 : 9, y, ar_k == 7u ? 12 : 3, 3, ar_k == 7u ? LED_X : LED_T);
    for (i = 0; i < 8u; i++) {
        uint32_t off, r = ar_row(w0 + i, &off);
        if (r < n && song_idx.scene[song_cur][r].on) pl_sq(24 + 27 * (int32_t)i, y, off ? 3 : 24, 3, off ? LED_D : LED_W);
    }
    if (pb != (uint32_t)-1 && pb >= w0 && pb < w0 + 8u)   /* the bar playing */
        pl_sq(21 + 27 * (int32_t)(pb - w0), y0 + 15, 3, 96, LED_X);
    if (!n && !ar_rec) led_stext(24, y0 + 60, pl_tr("F3-C4 PINTA", "F3-C4 PAINT"), LED_M);
}
/* the RAM's slots, a block each one kept (this one framed), and how much room is left */
/* (beta79) the tracks that play slot k (bit t): SAMPLER's and GRAIN's SLOT, DRUM-S's KIT, RADIO's station */
static uint32_t slot_users(uint32_t k)
{
    uint32_t ti, m = 0;
    for (ti = 0; ti < trk_live && ti < NTRK; ti++) {
        const track_t *t = &trk[ti];
        uint32_t e = t->eng_req, s = (uint32_t)clamp(t->p[P_E0], 0, 16);
        if (((e == ENGI_SAMPLE || e == ENGI_GRAIN) && s == k) || (e == ENGI_DRUM && (k >> 3) == (s & 1u)) ||
            (e == ENGI_RADIO && rd_xc(ti)->k == k))
            m |= 1u << ti;
    }
    return m;
}
static int ikf_slot(int32_t r, int32_t c) { (void)r; return (smp[c].fr ? slot_users((uint32_t)c) ? 1 : 5 : 0) | ((uint32_t)c == ikm_n ? 8 : 0); }
static void ik_slots(uint32_t k, uint32_t rate)
{
    uint32_t ff = smp_free_frames(rate);
    char b[40];
    ikm_n = k % SMP_N;
    ik_mat(gm_n - 6, 6, 1, SMP_N, 2, 3, ikf_slot, -1, -1);
    gm_draw(ik_y0);
    str_cpy(b, "RAM ", sizeof b);
    fmt_cat(b, (int32_t)(smp_top * 100u / SMP_ARENA));
    str_cat(b, ff < 4096u ? pl_tr("% LLENA", "% FULL") : "%", sizeof b);
#ifdef EAR_LED                                          /* (LED: on the second line, right; who plays it, the third) */
    {                                                   /* (beta106, the owner: "cosas solapadas": the lines over the wave; now
                                                         * one line of the small face, right: who plays it, the room) */
        uint32_t m = slot_users(ikm_n), t, n = 0, w;
        for (t = 0; t < NTRK && n < 6u; t++) if (m >> t & 1u) { b[n++] = 'T'; b[n++] = (char)('1' + t); b[n++] = ' '; }
        b[n] = 0;
        if (ff < 4096u) str_cat(b, "FULL", sizeof b);
        else { str_cat(b, "RAM ", sizeof b); fmt_cat(b, (int32_t)(smp_top * 100u / SMP_ARENA)); str_cat(b, "%", sizeof b); }
        w = str_len(b) * 12u - 3u;
        led_stext(240 - (int32_t)w, ik_y0 + 27, b, ff < 4096u ? LED_W : 0x8410u);
    }
#else
    ik_tag(-236, ik_y1 - 12, b, ff < 4096u);
    {                                                   /* (beta79) who plays the slot picked */
        uint32_t m = slot_users(ikm_n), t, n = 0;
        for (t = 0; t < NTRK; t++) if (m >> t & 1u) { b[n++] = 'T'; b[n++] = (char)('1' + t); b[n++] = ' '; }
        b[n] = 0;
        if (n) ik_tag(4, ik_y1 - 12, b, 0);
    }
#endif
}
/* a waveform on the grid: a column of cells a column, as tall as it is loud, between lo .. hi (0 .. 60) whole, the rest
 * every other cell; upto: drawn that far */
static void ik_wave(const int16_t *lv, uint32_t n, int32_t lo, int32_t hi, int32_t upto, int32_t am)
{
    int32_t c, y, mid = (gm_n - 6) / 2, h;
#ifdef EAR_LED                                          /* (beta106: under the two lines of words, over the slots) */
    int32_t hm = (gm_n - 6 - 11) / 2 - 1;
    mid = (gm_n - 6 + 11) / 2;
#endif
    for (c = 0; c < gm_c && c < upto; c++) {
        h = lv[(uint32_t)c * n / (uint32_t)gm_c] * am / 256;
#ifdef EAR_LED
        h = h * hm / (gm_n / 2 - 5); if (h > hm) h = hm;
#endif
        for (y = -h; y <= h; y++) if (c >= lo && c < hi ? 1 : !((c + y) & 1)) gm_set(c, mid + y);
    }
}
#ifdef EAR_LED
static void ik_post(int32_t c) { int32_t y; for (y = 11; y < gm_n - 7; y++) gm_set(c, y); }
#else
static void ik_post(int32_t c) { int32_t y; for (y = 4; y < gm_n - 8; y++) gm_set(c, y); }
#endif
/* EDIT REC: the take growing as it records (the head a post), the slot's waveform when it is in; where from, large */
static const char *const FL_SRC[] = {"USB", "MAIN", "USB+MAIN", "T1", "T2", "T3", "T4", "T5", "T6", "THIS"};
static void pm_rec(void)
{
    uint32_t i, st = srec.st, k = st != RQ_OFF ? srec.slot : (uint32_t)clamp(rs_v[2], 0, 15), upto = 60u;
    uint32_t src = st != RQ_OFF ? srec.src : (uint32_t)clamp(rs_v[0], 0, 9), rate = (uint32_t)clamp(rs_v[3], 0, 5);
    char b[24];
    ik_g0();
    if (st == RQ_REC || st == RQ_WAIT) {
        upto = st == RQ_REC ? srec.e.n * 60u / (srec.want | 1u) : 0u;
        for (i = 0; i < 48u; i++) fl_pk[i] = (int16_t)pl_isqrt((uint32_t)srec_lv[i] << 8);
        if (st == RQ_REC) ik_post((int32_t)upto);
    } else if (smp[k].fr) fl_peaks(&smp[k], 48);
    else upto = 0;
    ik_wave(fl_pk, 48, 0, 60, (int32_t)upto, gm_n / 2 - 5);
    ik_slots(k, rate);
    str_cpy(b, "> ", sizeof b); fmt_cat(b, (int32_t)k + 1);
    ik_label(FL_SRC[src % 10u], b);
#ifdef EAR_LED
    str_cpy(b, st == RQ_WAIT ? "WAIT" : st == RQ_REC ? "REC " : "REC +", sizeof b);
    if (st == RQ_REC) { fmt_cat(b, (int32_t)(srec.e.n * 100u / (srec.want | 1u))); str_cat(b, "%", sizeof b); }
    led_stext(3, ik_y0 + 27, b, st != RQ_OFF ? LED_W : 0x8410u);
#else
    str_cpy(b, st == RQ_WAIT ? pl_tr("ESPERA", "WAIT") : st == RQ_REC ? "REC " : "OCT+ REC", sizeof b);
    if (st == RQ_REC) { fmt_cat(b, (int32_t)(srec.e.n * 100u / (srec.want | 1u))); str_cat(b, "%", sizeof b); }
    ik_tag(-236, ik_y0 + 8, b, st != RQ_OFF);
#endif
}
/* EDIT TRIM: the slot's waveform, START .. END whole, what CUT throws away every other cell; the voices reading it posts */
C2_FN static void pm_trim(void)
{
    const track_t *t = TSEL;
    uint32_t k = (uint32_t)clamp(rs_v[2], 0, 15), j;
    const smp_t *sm = &smp[k];
    int32_t a = tm_v[0] < tm_v[1] ? tm_v[0] : tm_v[1], z = tm_v[0] < tm_v[1] ? tm_v[1] : tm_v[0];
    static const char *const DO[5] = {"OCT+ ?", "OCT+ CUT", "OCT+ CHOP", "OCT+ RESET", "OCT+ SAVE"};
    char b[32];
    ik_g0();
    if (sm->fr) { fl_peaks(sm, 60); ik_wave(fl_pk, 60, a * 60 / 100, (z * 60 + 99) / 100, 60, gm_n / 2 - 5); }
    ik_post(a * 60 / 100); ik_post(z * 60 / 100 - (z == 100));
    for (j = 0; j < NVOICE && sm->fr; j++) {
        const voice_t *v = &t->v[j];
        const ear_v_t *ev = EV(t, v);
        if (v->active && !ev->done && ev->slot[0] == k) ik_post((int32_t)((ev->pos[0] >> 16) % sm->fr * 60u / sm->fr));
    }
    ik_slots(k, 1u);
    str_cpy(b, "", sizeof b);
    if (sm->fr) {
        uint32_t ms = (uint32_t)(((uint64_t)sm->fr * 1000u << sm->sh) / 44100u) * (uint32_t)(z - a) / 100u;
        fmt_fix(b, (int32_t)(ms / 10u), 2); str_cat(b, "S", sizeof b);
    }
    ik_label(sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), b);
#ifdef EAR_LED
    led_stext(3, ik_y0 + 27, DO[tm_v[3] % 5] + 5, tm_v[3] % 5 != 0 ? LED_W : 0x8410u);   /* ("CUT"...: + on the right) */
    if (tm_v[3] % 5) led_stext(3 + (int32_t)str_len(DO[tm_v[3] % 5] + 5) * 12 + 9, ik_y0 + 27, "+", LED_W);
#else
    ik_tag(-236, ik_y0 + 8, DO[tm_v[3] % 5], tm_v[3] % 5 != 0);
#endif
}
/* EDIT MORPH: TO's waveform, as tall as how much of it is heard (MOVE: swinging), a post where it is between the two */
C2_FN static void pm_mo(void)
{
    uint32_t ti = song.sel % NTRK, k = (uint32_t)clamp(mo_v[ti][1], 0, 15), bl = (uint32_t)mo_v[ti][2] & 3u;
    int32_t m = clamp(mo_v[ti][0], 0, 100);
    const smp_t *sm = &smp[k];
    char b[24];
    if (mo_v[ti][3] > 0) { uint32_t tri = ear_mo[ti].ph >> 16; tri = tri & 0x8000u ? 0xFFFFu - tri : tri; m = m * (int32_t)tri >> 15; }
    ik_g0();
    if (sm->fr) { fl_peaks(sm, 48); ik_wave(fl_pk, 48, 0, bl == MB_LAYER ? 60 : m * 60 / 100, 60, bl == MB_FOLLOW ? 2 + (int32_t)(ear_mo[ti].ef >> 11) : 2 + m * (gm_n / 2 - 7) / 100); }
    ik_post(m * 59 / 100);
    gm_draw(ik_y0);
    str_cpy(b, "> ", sizeof b);
    str_cat(b, sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 14);
    ik_label("MORPH", b);
}
/* EDIT > SOUND (DRUM-S): the kit's eight sounds, two rows of four; the one picked framed, the ones edited faint-filled, a
 * hit whole for a moment; its name */
static int ikf_ds(int32_t r, int32_t c)
{
    uint32_t k = (uint32_t)(r * 4 + c), j, ed = 0;
    const int16_t *le = ds_le[song.sel % NTRK][k];
    for (j = 0; j < DL_N; j++) ed |= (uint32_t)(le[j] != 0);
    return (pl_lh[k] && anim_at - pl_lh[k] < 260u ? 3 : ed ? 5 : 0) | (k == ((uint32_t)dl_lane & 7u) ? 8 : 0);
}
static void pm_dsnd(void)
{
    ik_g0();
    ik_mat(8, gm_n - 8, 2, 4, 0, 15, ikf_ds, -1, -1);
    gm_draw(ik_y0);
    ik_label(N_DL_LANE[(uint32_t)dl_lane & 7u], 0);
}
/* ARP: the notes it runs through, low to high, as columns of blocks; the one sounding touching; its mode */
static uint8_t ika_l[32];
static int ikf_arp(int32_t r, int32_t c)
{
    uint32_t p = ika_l[c];
    const track_t *t = ikm_t;
    int lit = t->nheld ? p == t->arp_note || p == t->arp_ch[0] || p == t->arp_ch[1] || p == t->arp_ch[2] : (uint32_t)c == fm1_ms / 260u % ikm_n;
    return 9 - r <= (int32_t)(p - (uint32_t)ikm_lo) * 9 / (int32_t)(ikm_b ? ikm_b : 1u) ? lit ? 3 : 1 : r == 9 ? 0 : -1;
}
C2_FN static void pm_arp(void)
{
    const track_t *t = TSEL;
    uint8_t L[16];
    uint32_t n = t->nheld, o = t->p[P_AOCT] > 0 ? (uint32_t)t->p[P_AOCT] : 1u, i, j;
    if (!n) { L[0] = 60; L[1] = 64; L[2] = 67; n = 3; o = 2; }
    else for (i = 0; i < n && i < 16u; i++) { uint8_t v = t->held[i]; for (j = i; j && L[j - 1u] > v; j--) L[j] = L[j - 1u]; L[j] = v; }
    if (n > 16u) n = 16u;
    if (o > 4u) o = 4u;
    ikm_n = n * o > 32u ? 32u : n * o;
    for (i = 0; i < ikm_n; i++) ika_l[i] = (uint8_t)(L[i % n] + 12u * (i / n));
    ikm_t = t; ikm_lo = L[0]; ikm_b = ika_l[ikm_n - 1u] - L[0];
    ik_g0();
    ik_mat(6, gm_n - 6, 10, (int32_t)ikm_n, (60 - 60 / (int32_t)ikm_n * (int32_t)ikm_n) / 2, 60 / (int32_t)ikm_n, ikf_arp, -1, -1);
    gm_draw(ik_y0);
    ik_label(str_nth((const char *)N_AMODE, (uint32_t)t->p[P_AMODE]), 0);
}
/* the plain pages (TOOLS, ..): the four values, each its name and value over a bar of cells as far as it is set */
static __attribute__((unused)) int ikf_rows(int32_t r, int32_t c)
{
    int32_t v = pl_card[r / 2].r;
    if (!(r & 1) || v < 0 || !pl_card[r / 2].l[0]) return -1;
    return c * 1000 / 30 < v ? 3 : 0;
}
C2_FN static void pm_rows(void)
{
    uint32_t c;
#ifdef EAR_LED                                          /* (UI-clear: a line a knob: its whole name, a bar of where it
                                                         * stands, its value; the one turning white) */
    ik_g0();
    for (c = 0; c < 4u; c++)
        if (pl_card[c].l[0]) {
            int32_t y = ik_y0 + 12 + (int32_t)c * 27, i, r = pl_card[c].r, m = r > 1000 ? 22 : r * 22 / 1000;
            uint16_t k = pl_card[c].hot ? LED_W : 0x8410u;
            char nm[8];
            str_cpy(nm, pl_card[c].l, sizeof nm);       /* (seven letters, clear of the bar) */
            led_stext(3, y, nm, k);
            led_stext(237 - ((int32_t)str_len(pl_card[c].v) * 4 - 1) * 3, y, pl_card[c].v, k);
            for (i = 0; r >= 0 && i < 22; i++)
                if (i < m || !(i & 1)) pl_sq(87 + i * 3, y + 3, 3, i < m ? 9 : 3, i < m ? k : 0x2104u);
        }
#else
    ik_g0();
    ik_mat(0, gm_n, 8, 30, 0, 2, ikf_rows, -1, -1);
    gm_draw(ik_y0);
    for (c = 0; c < 4u; c++)
        if (pl_card[c].l[0]) { ik_tag(4, ikm_y((int32_t)c * 2), pl_card[c].l, pl_card[c].hot ? 1 : -1); ik_tag(-236, ikm_y((int32_t)c * 2), pl_card[c].v, 0); }
#endif
}
/* SCL PROG: the progression's chords as blocks (the one playing touching), each its name and degree under it */
static int ikf_harm(int32_t r, int32_t c) { (void)r; return !song.g[G_HPROG] || !hm_n ? 0 : (uint32_t)c == ikm_n ? 3 : 5; }
C2_FN static void pm_harm(void)
{
    const track_t *t = trk;
    uint32_t i, m, np = 0, off = !song.g[G_HPROG] || !hm_n, n = off ? 4u : hm_n > 4u ? 4u : hm_n;
    uint8_t pc[12];
    char b[8];
    while (t < trk + trk_live - 1 && drum_track(t)) t++;
    m = scale_mask(t);
    if (__builtin_popcount(m & 0xFFFu) != 7) m = 0xAB5u;
    for (i = 0; i < 12u; i++) if ((m >> i) & 1u) pc[np++] = (uint8_t)i;
    ikm_n = song.playing && !off ? hm_now() : 9u;
    ik_g0();
    ik_mat(4, gm_n / 2, 1, (int32_t)n, (60 - 15 * (int32_t)n) / 2, 15, ikf_harm, -1, -1);
    gm_draw(ik_y0);
    for (i = 0; i < n; i++) {
        uint32_t d = off ? i : (uint32_t)hm_dg_at(i) % 7u;
        int32_t x = ((60 - 15 * (int32_t)n) / 2 + 15 * (int32_t)i) * gm_p + 4;
        if (off) { ik_tag(x, ik_y0 + gm_n * gm_p * 2 / 3, "-", -1); continue; }
        chord_nm(b, pc, d, (uint32_t)t->p[P_ROOT]);
        ik_tag(x, ik_y0 + gm_n * gm_p * 2 / 3, b, i == ikm_n);
        ik_tag(x, ik_y0 + gm_n * gm_p * 2 / 3 + 16, RN7[d], -1);
    }
    if (off) ik_tag(-236, ik_y1 - 10, "PROG OFF", -1);
}
/* SCL SCENE: a row a track, its number and its role (KEEP faint), the track picked on white */
C2_FN static void pm_scene(void)
{
    uint32_t i;
    char d[2] = {0, 0};
    pl_ground(IK_K);
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
#ifdef EAR_LED                                          /* (beta106, the owner: "tipografias encimadas": six rows 22 px apart
                                                         * of letters 21 tall ran together; two columns of three) */
        int32_t y = ik_y0 + 15 + (int32_t)(i % 3u) * 30, x = i < 3u ? 0 : 123;
#else
        int32_t y = ik_y0 + 14 + (int32_t)i * 22, x = 0;
#endif
        uint32_t r = drum_track(t) && scn_role[i] != SC_DRUM ? SC_KEEP : scn_role[i];
        const char *rn = scn_on == 8u ? "PRESS" : scn_on >= 2u && i == scn_on - 2u ? "LEADS" : drum_track(t) && r == SC_KEEP ? "KIT" : SC_ROLE[r];
        d[0] = (char)('1' + i);
        ik_tag(x, y, d, i < trk_live ? 0 : -1);
        ik_tag(x + 24, y, rn, i == sc_trk ? 1 : r == SC_KEEP ? -1 : 0);
    }
#ifdef EAR_LED
    ik_tag(-240, ik_y0 + 15 + 3 * 30, scn_on ? "ON" : "OFF", scn_on != 0);
#else
    ik_tag(-236, ik_y0 + 14, scn_on ? "ON" : "OFF", scn_on != 0);
#endif
}
/* RADIO (beta66): the station's face caught out of the air, as clean as it is tuned (between two: the cells lost, the
 * hiss, blocks); under it the band, a mark every station, the needle in the middle, the frequency and the style heard */
static void pm_radio(void)
{
    const rdx_t *R = rd_xc(song.sel % NTRK);
    int32_t d = R->d, s = (d + 5) / 10, hs = R->hs, lo = 0;
#ifdef EAR_LED
    int32_t rows = (gm_p = 3, gm_c = 80, (ik_y1 - ik_y0) / 3), gx, gy, cam[10], i, yb = ik_y0 + rows * gm_p + 4, f;
#else
    int32_t rows = (gm_p = 3, gm_c = 80, (ik_y1 - ik_y0 - 46) / 3), gx, gy, cam[10], i, yb = ik_y0 + rows * gm_p + 4, f;
#endif
    char b[16];
    uint32_t keep = 1000u - (uint32_t)hs * 37u / 10u - (uint32_t)lo * 3u;
    pl_ground(IK_K);
    gm_begin(rows);
    {                                                   /* (each station its own transmission, drifting) */
        uint32_t sd = pl_hash((uint32_t)s * 2654435761u + 9u);
        int32_t ph = (int32_t)(ik_t / 400u % 100u); ph = ph > 50 ? 100 - ph : ph;
        fc_mk(sd, ph, cam, 0u); fc_mk(sd, ph, cam + 5, 1u);
        fc_rx = pl_hash(sd ^ 0x5bd1e995u);
    }
    for (gy = 0; gy < rows; gy++) {
        uint32_t h = pl_hash((uint32_t)gy * 977u + ik_t / 70u);
        int32_t sl = (int32_t)(h % 9u) - 4;
        sl = sl * (hs + lo) / 300;                      /* (the rows torn as far as it is from the station) */
        for (gx = 0; gx < gm_c; gx++)
            if (fc_tx(cam, fc_rx, gx - sl, gy) && pl_hash(h + (uint32_t)gx * 131u) % 1000u < keep) gm_set(gx, gy);
    }
    fc_noise(40 + hs * 3 + lo * 2 + ik_kick(300) / 5);
    gm_blocks(hs / 60 + lo / 40 + ik_kick(400) / 300, 0x3Au);
    gm_hit();
    gm_draw(ik_y0);
#ifdef EAR_LED                                          /* (LED: the frequency over the picture, bottom right, FM left; on top
                                                         * how to sample, the two keys in turn) */
    {
        uint32_t tg = (uint32_t)ear_x(TSEL, RADIO_X, 3) % SMP_N, on = (srec.st == RQ_WAIT || srec.st == RQ_REC) && srec.slot == tg;
        char h[20];
        f = 8750 + d * 2;
        fmt_int(b, f / 100); i = (int32_t)str_len(b); b[i++] = '.'; b[i++] = (char)('0' + f / 10 % 10); b[i++] = (char)('0' + f % 10); b[i] = 0;
        led_text(240 - led_w(b, 1), ik_y1 - 24, b, IK_W, IK_K, 1);
        led_text(0, ik_y1 - 24, "FM", LED_M, IK_K, 1);
        if (on) { str_cpy(h, srec.st == RQ_WAIT ? "REC WAIT>" : "REC >", sizeof h); fmt_cat(h, (int32_t)tg + 1); }
        else rd_hint(h, sizeof h, tg);
        led_text(0, ik_y0, h, on ? IK_W : LED_M, IK_K, 1);
        rd_strip(ik_y1 - 48, LED_W, LED_M, LED_D);
        if (on && srec.st == RQ_REC && srec.want) pl_sq(0, ik_y0 + 24, (int32_t)(srec.e.n * 80u / srec.want) * 3, 3, IK_W);
        (void)yb; (void)lo;
        return;
    }
#endif
    for (i = -7; i <= 7; i++) {                         /* the band: the stations about the needle */
        int32_t st = s + i, x = 120 + (st * 10 - d) * 2;
        if (st < 0 || st > 99 || x < 0 || x > 239) continue;
        pl_sq(x, yb, 1, st % 5 ? 6 : 11, IK_W);
        if (x + 10 < 240) pl_sq(x + 10, yb, 1, 3, ik_g(50));
    }
    pl_sq(0, yb + 12, 240, 1, ik_g(50));
    pl_sq(119, yb - 3, 3, 17, IK_W);                    /* (the needle) */
    f = 8750 + d * 2;
    fmt_int(b, f / 100); i = (int32_t)str_len(b); b[i++] = '.'; b[i++] = (char)('0' + f / 10 % 10); b[i++] = (char)('0' + f % 10); b[i] = 0;
    pl_text_c(60, yb + 26, &AF_M, 0, b, IK_W, IK_K);
    pl_text_c(178, yb + 26, &AF_S, 0, hs > 60 ? "- - -" : rd_name(R), hs > 60 ? ik_g(50) : IK_W, IK_K);
    {   /* (beta80, the owner: "no se entiende como se samplea") how: OCT+ records into TARGET, OCT- chops it; while it
         * records, where to and the take filling a line */
        uint32_t tg = (uint32_t)ear_x(TSEL, RADIO_X, 3) % SMP_N, on = (srec.st == RQ_WAIT || srec.st == RQ_REC) && srec.slot == tg;
        char h[28];
        if (on) { str_cpy(h, srec.st == RQ_WAIT ? "REC AT THE BAR > " : "REC > ", sizeof h); fmt_cat(h, (int32_t)tg + 1); }
        else rd_hint(h, sizeof h, tg);
        pl_sq(0, ik_y0, 240, 15, IK_K);
        if (on && srec.st == RQ_REC && srec.want)
            pl_sq(0, ik_y0 + 13, (int32_t)(srec.e.n * 240u / srec.want), 2, IK_W);
        pl_text_c(120, ik_y0 + 7, &AF_S, 0, h, on ? IK_W : ik_g(70), IK_K);
    }
}
/* SAMPLER (beta65, the owner: "me gusta la de la forma de onda"): the sample's own shape, white on the night, a line a
 * column (its lowest to its highest); START .. END bright, the rest dim and dotted; each voice reading it a line across
 * with the stretch it just read lit behind it; the sound swells it; the slot's name and the mode */
static int8_t ik_mn[240], ik_mx[240];
static const smp_t *ik_sm;
static uint32_t ik_sfr;
static void ik_shape(const smp_t *sm)                   /* (once per sample: its lowest and highest per column) */
{
    uint32_t i, fr = sm ? sm->fr : 0u, nb = fr / SMP_BLK;   /* (a block's first sample: what is read without decoding) */
    int32_t top = 1;
    if (sm == ik_sm && fr == ik_sfr) return;
    ik_sm = sm; ik_sfr = fr;
    for (i = 0; i < 240u; i++) {
        uint32_t fa = nb * i / 240u, fb = nb * (i + 1u) / 240u, f;
        int32_t lo = 0, hi = 0;
        if (fb <= fa) fb = fa + 1u;
        if (fb > nb) fb = nb;
        for (f = fa; f < fb; f++) {
            int32_t v = sm->fmt == SMP_ULAW ? EAR_ULAW[sm->d[f * SMP_BLK]] : (int16_t)(sm->d[f * SMP_BB] | sm->d[f * SMP_BB + 1u] << 8);
            if (v < lo) lo = v;
            if (v > hi) hi = v;
        }
        if (-lo > top) top = -lo;
        if (hi > top) top = hi;
        ik_mn[i] = (int8_t)(lo >> 8); ik_mx[i] = (int8_t)(hi >> 8);
    }
    top >>= 8;
    if (top < 1) top = 1;
    for (i = 0; i < 240u; i++) { ik_mn[i] = (int8_t)(ik_mn[i] * 127 / top); ik_mx[i] = (int8_t)(ik_mx[i] * 127 / top); }
}
C2_FN static void pm_sample(void)
{
    const track_t *t = TSEL;
    uint32_t slot = (uint32_t)clamp(t->p[P_E0], 0, 15), mode = (uint32_t)clamp(t->p[P_E3], 0, SM_N - 1), k;
    const smp_t *sm = smp_get(slot);
    static const char *const MN[SM_N] = {"ONE", "GATE", "LOOP", "PING", "REV", "SLICE", "BEAT", "CHOP", "FREEZE"};
    int32_t lo = t->p[P_E1] * 240 / 128, hi, bx[NVOICE], nb = 0, x, mid = (ik_y0 + ik_y1) / 2 + 8, am, kk = ik_kick(500);
    char b[16];
    hi = lo + (t->p[P_E2] + 1) * (240 - lo) / 128;
    pl_ground(IK_K);
    am = 40 + ik_e * 22 / 1000 + kk * og_sin((ik_t * 70u) & 0xFFFFu) / 32768 * 8 / 1000;   /* (a hit: it shivers) */
    if (sm && sm->fr) {
        ik_shape(sm);
        for (k = 0; k < NVOICE && t->engine == ENGI_SAMPLE; k++) {
            const voice_t *v = &t->v[k];
            const ear_v_t *ev = EV(t, v);
            if (v->active && !ev->done && ev->slot[0] == slot)
                bx[nb++] = (int32_t)((ev->pos[0] >> 16) % sm->fr * 240u / sm->fr);
        }
        pl_sq(0, mid, 240, 1, ik_g(25));
        for (x = 0; x < 240; x++) {
            int32_t y0 = mid - ik_mx[x] * am / 127, y1 = mid - ik_mn[x] * am / 127, in = x >= lo && x < hi, lit = 0, i;
            for (i = 0; i < nb; i++) { int32_t d = bx[i] - x; if (mode == 4u) d = -d; if (d >= 0 && d < 28) lit = 1; }
            if (!in && (x & 1)) continue;
            pl_sq(x, y0, 1, y1 - y0 + 1, lit ? IK_W : in ? ik_g(78) : ik_g(30));
        }
        for (k = 0; k < (uint32_t)nb; k++) { pl_sq(bx[k], ik_y0 + 26, 1, ik_y1 - ik_y0 - 30, IK_W); pl_sq(bx[k] - 2, ik_y0 + 24, 5, 4, IK_W); }
        if (nb) ik_mark(bx[0], mid, 26);                /* (the sight on the reading) */
        if (mode == 5u) {                               /* SLICE: the cuts */
            int32_t ns = ear_x(t, SAMPLE_X, 1), i;
            for (i = 1; i < ns && ns > 1; i++) pl_sq(lo + (hi - lo) * i / ns, mid - am - 8, 1, 2 * am + 16, ik_g(60));
        }
    } else
        pl_sq(0, mid, 240, 1, ik_g(40));
    for (k = 0; k < 2u; k++) {                          /* START, END: posts */
        int32_t px = k ? hi - 1 : lo;
        pl_sq(px, ik_y0 + 30, 2, ik_y1 - ik_y0 - 34, IK_W);
        pl_sq(px - 3 + (int32_t)k * 2, ik_y1 - 8, 6, 6, pl_card[1u + k].hot ? IK_W : ik_g(60));
    }
    str_cpy(b, sm && sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 12);
    ik_label(b, MN[mode]);
}
/* the other engines, and EDIT's pages with no figure of their own (beta65, the owner: "glitches frenéticos", then
 * "los glitch para lo otro", on the one grid): tears across the night thrown again every 45 ms, as many as K4 and the
 * sound, as long as K3, round K2, K1 which family; then rows slipped and blocks copied, a barcode along the foot */
static void pm_engine(void)                             /* (beta85, the owner: "que todas las animaciones muestren algo
                                                         * del engine que representan") EXT: the input as it comes, its
                                                         * loudness a trace scrolling in from a jack's plug at the left */
{
    static uint8_t hv[53];
    static uint32_t hat;
    const track_t *t = TSEL;
    int32_t top = ik_y0 + 8, bot = ik_y1 - 6, cy = (top + bot) / 2, a = (bot - top) / 2 - 4, k, v;
    if (anim_at - hat >= 40u) {                         /* (a column every 40 ms) */
        hat = anim_at;
        for (k = 52; k > 0; k--) hv[k] = hv[k - 1];
        v = ik_e > 1000 ? 1000 : ik_e < 0 ? 0 : ik_e;
        hv[0] = (uint8_t)(v * 255 / 1000);
    }
    pl_ground(IK_K);
    pl_sq(28, cy, 212, 1, ik_g(30));
    pl_sq(2, cy - 10, 18, 20, IK_W);                    /* the plug */
    pl_sq(20, cy - 4, 8, 8, IK_W);
    for (k = 0; k < 53; k++) {
        int32_t h = 1 + (int32_t)hv[k] * a / 255;
        pl_sq(30 + k * 4, cy - h, 3, 2 * h, k < 4 ? IK_W : ik_g(90 - k));
    }
    ik_label("THRU", clamp(t->p[P_E0], 0, 1) ? "ON" : "OFF");
}
/* (beta85) DRUM-S: the kit as eight pads, two rows of four, each named; a hit fills its pad from the bottom and the fill
 * sinks back in ~0.4 s (a level, never a flash); the lane picked (SOUND) framed twice */
C2_FN static void pm_kit(void)
{
    uint32_t k;
#ifdef EAR_LED                                          /* (LED: eight pads of dots, the picked one's edge lit, a hit fills it) */
    static const char *const KN[8] = {"KK", "SN", "CP", "CH", "OH", "TM", "RM", "PC"};
    pl_ground(IK_K);
    for (k = 0; k < 8u; k++) {
        int32_t x = 3 + (int32_t)(k & 3u) * 60, y = ik_y0 + 3 + (int32_t)(k >> 2) * 57, w = 54, h = 51, age = (int32_t)(anim_at - pl_lh[k]), i,
                on = pl_lh[k] && age >= 0 && age < 400, sel = k == ui.lane % 8u;
        if (on) pl_sq(x, y, w, h, IK_W);
        else
            for (i = 0; i < 18; i++) {                  /* (the edge: every other LED, the picked one's every LED) */
                if (sel || !(i & 1)) { pl_sq(x + i * 3, y, 3, 3, sel ? IK_W : LED_D); pl_sq(x + i * 3, y + h - 3, 3, 3, sel ? IK_W : LED_D); }
                if (i < 17 && (sel || !(i & 1))) { pl_sq(x, y + i * 3, 3, 3, sel ? IK_W : LED_D); pl_sq(x + w - 3, y + i * 3, 3, 3, sel ? IK_W : LED_D); }
            }
        led_text(x + 12, y + 15, KN[k], on ? IK_K : sel ? IK_W : LED_M, on ? IK_W : IK_K, 1);
    }
    return;
#endif
    int32_t top = ik_y0 + 6, bot = ik_y1 - 4, ph = (bot - top - 6) / 2, pw = 56;
    pl_ground(IK_K);
    for (k = 0; k < 8u; k++) {
        int32_t x = 4 + (int32_t)(k & 3u) * 59, y = top + (int32_t)(k >> 2) * (ph + 6), age = (int32_t)(anim_at - pl_lh[k]), f = 0, tw;
        if (pl_lh[k] && age >= 0 && age < 400) f = (400 - age) * (400 - age) / 400 * ph / 400;
        pl_sq(x, y, pw, 2, IK_W); pl_sq(x, y + ph - 2, pw, 2, IK_W); pl_sq(x, y, 2, ph, IK_W); pl_sq(x + pw - 2, y, 2, ph, IK_W);
        if (k == ui.lane % 8u) { pl_sq(x + 4, y + 4, pw - 8, 1, IK_W); pl_sq(x + 4, y + ph - 5, pw - 8, 1, IK_W); }
        if (f) pl_sq(x + 2, y + ph - 2 - f, pw - 4, f, IK_W);
        tw = text_w(&AF_M, N_DL_LANE[k]);
        if (tw > pw - 6) tw = pw - 6;
        cv_text_on(x + (pw - tw) / 2, PL_CAPY(M, y + ph / 2), &AF_M, N_DL_LANE[k], f > ph / 2 ? IK_K : IK_W, f > ph / 2 ? IK_W : IK_K);
    }
}
/* (beta85, the owner: "que todas las animaciones muestren algo del engine") GRAIN: the slot's sound, faint, its POS
 * window brighter, and each grain playing a white block where it reads, as wide as it is long, swelling and shrinking
 * with its own window; idle: the window's three grains breathing */
C2_FN static void pm_grain(void)
{
    const track_t *t = TSEL;
    uint32_t ti = song.sel % NTRK, k, j, sl = grain_slot(t), nb = 0;
    const smp_t *sm = gr_smp(sl);
    int32_t top = ik_y0 + 6, bot = ik_y1 - 6, mid = (top + bot) / 2, am = (bot - top) / 2 - 6, x;
    int32_t lo = clamp(t->p[P_E1], 0, 127) * 240 / 128, hi = lo + ear_x(t, GRAIN_X, 2) * (240 - lo) / 127 + 6;
    pl_ground(IK_K);
    if (hi > 240) hi = 240;
    if (sm && sm->fr && sl < SMP_LIVE) {
        ik_shape(sm);
        for (x = 0; x < 240; x++) {
            int32_t in = x >= lo && x < hi;
            if (!in && (x & 1)) continue;
            pl_sq(x, mid - ik_mx[x] * am / 127, 1, (ik_mx[x] - ik_mn[x]) * am / 127 + 1, in ? ik_g(45) : ik_g(20));
        }
    } else
        for (x = 0; x < 240; x += 3) pl_sq(x, mid, 1, 1, ik_g(40));
    pl_sq(lo, top, 2, bot - top, ik_g(60));
    pl_sq(hi - 2, top, 2, bot - top, ik_g(60));
    for (k = 0; k < GR_NV && t->engine == ENGI_GRAIN; k++) {
        const voice_t *v = &t->v[k];
        const ear_v_t *ev = EV(t, v);
        const smp_t *gs;
        uint32_t fr, wl;
        if (!v->active) continue;
        gs = gr_smp(ev->slot[0]);
        fr = gs ? gs->fr : 0u;
        if (!fr) continue;
        wl = smp_live_w() % fr;
        for (j = 0; j < GR_N; j++) {
            const grain_t *g = &ear_gr[ti][k][j];
            uint32_t f = (g->pos >> 16) % fr;
            int32_t a = g->len ? (int32_t)((uint32_t)g->age * 256u / g->len) : 0, fx, gw, gh;
            if (!g->on) continue;
            if (a > 256) a = 256;
            nb++;
            fx = ev->slot[0] >= SMP_LIVE ? 240 - (int32_t)(((wl + fr - f) % fr) * 240u / fr) : (int32_t)(f * 240u / fr);
            gw = 2 + (int32_t)g->len * 8 / 8000;
            if (gw > 8) gw = 8;
            gh = 4 + (a < 128 ? a : 256 - a) * am / 160;
            pl_sq(fx - gw / 2 + g->pan / 8, mid - gh / 2, gw, gh, IK_W);
        }
    }
    if (!nb)
        for (k = 0; k < 3u; k++) {
            int32_t p = (int32_t)((anim_at / 6u + k * 340u) % 1000u), gh = 6 + (p < 500 ? p : 1000 - p) * am / 500;
            pl_sq(lo + (hi - lo) * (int32_t)(1u + k * 2u) / 6 - 3, mid - gh / 2, 6, gh, ik_g(70));
        }
    ik_label(sm && sm->fr && sl < SMP_LIVE ? sm->nm : pl_tr("EN VIVO", "LIVE"), 0);
}
C2_FN static void pm_master(void)
{
    ik_dome(24 + ik_v[0] * 26 / 1000 + ik_e * 8 / 1000, 3 + ik_v[1] * 7 / 1000, 8 + ik_v[2] * 30 / 1000, 250 + ik_v[3] * 900 / 1000 + ik_e / 2,
            ik_y0 + (ik_y1 - ik_y0) * 55 / 100);
}
/* ENV: the envelope a slope of pixels (ATK DEC SUS REL), denser at its edge */
static int32_t ikf_env(int32_t x, int32_t y)
{
    int32_t base = ik_y1 - 6, top = ik_y0 + 10, x1 = 8 + ik_v[0] * 60 / 1000, x2 = x1 + 10 + ik_v[1] * 60 / 1000,
            ys = base - ik_v[2] * (base - top) / 1000, x3 = 232 - (10 + ik_v[3] * 70 / 1000), ye;
    if (x3 < x2 + 8) x3 = x2 + 8;
    ye = x < x1 ? base - (base - top) * x / x1 : x < x2 ? top + (ys - top) * (x - x1) / (x2 - x1) : x < x3 ? ys : ys + (base - ys) * (x - x3) / (240 - x3);
    if (y < ye) return 0;
    return y > base ? 0 : 1000 - (y - ye) * 9;
}
C2_FN static void pm_env(void) { ik_trama(8, ikf_env, IK_SOLID); }
/* LFO: the wave a band of pixels travelling, a cloud riding it where it is now */
static int32_t ikf_lfo(int32_t x, int32_t y)
{
    track_t *t = (track_t *)TSEL;
    uint32_t span = 0xFFFFFFFFu / 160u, ph = t->lfo_ph - 150u * span + (uint32_t)x * span;
    int32_t mid = (ik_y0 + ik_y1) / 2, am = 50, k, d, w;
    for (k = 0; k < 4; k++) if (str_eq(pl_card[k].l, "DEPTH") && pl_card[k].r >= 0) am = 12 + pl_card[k].r * 58 / 1000;
    w = mid - lfo_wave(t, ph) * am / 32768;
    d = y - w; if (d < 0) d = -d;
    return (d < 8 ? 1000 : 0) + ik_blob(x, y, 150, mid - lfo_wave(t, t->lfo_ph) * am / 32768, 20, 900);
}
C2_FN static void pm_lfo(void) { ik_trama(8, ikf_lfo, IK_SOLID); }
/* columns of pixels, as tall as the four knobs (SENDS, the macros, EQ's bands), the sound shaking their tops */
static int32_t ikf_cols(int32_t x, int32_t y)
{
    int32_t k = x * 4 / 240, h = (ik_y1 - ik_y0 - 8) * (280 + ik_v[k] * 720 / 1000) / 1000, top = ik_y1 - h - ik_e * 20 / 1000;
    if (x % 60 < 8 || x % 60 > 51) return 0;
    return y < top ? 0 : 1000;
}
C2_FN static void pm_fx(void) { ik_trama(8, ikf_cols, IK_SOLID); }
C2_FN static void pm_mac(void) { ik_trama(8, ikf_cols, IK_SOLID); }
/* EQ: the bands a curve of pixels over the night (each knob a band's hill) */
static int32_t ikf_eq(int32_t x, int32_t y)
{
    int32_t k, c = 0, mid = (ik_y0 + ik_y1) / 2;
    for (k = 0; k < 4; k++) c += (ik_v[k] - 500) * 70 / 500 * ik_blob(x, 0, 30 + 60 * k, 0, 70, 1000) / 1000;
    c = mid - c;
    return y >= c && y - c < 12 ? 1000 : 0;
}
C2_FN static void pm_eq(void) { ik_trama(8, ikf_eq, IK_SOLID); }
/* (beta103, the owner: "habria que sumar un grafico de filtro") FILTER: the response, a hill of pixels over the octaves
 * (left the lows): LP flat then falling past CUT, HP its mirror, BP a peak at CUT, COMB its teeth (COMB- between them);
 * RES the bump at CUT; the sound shaking its top */
static int32_t ikf_filt(int32_t x, int32_t y)
{
    int32_t ty = clamp(TSEL->p[P_FTYPE], 0, 4), xc = 12 + ik_v[1] * 216 / 1000, r = ik_v[2], d = (x - xc) * 1000 / 40, a, h, pk;
    int32_t base = ik_y1 - 4, top = ik_y0 + 6;
    a = d < 0 ? -d : d;                                  /* (octaves from CUT, x 1000) */
    if (ty == 0) h = d <= 0 ? 1000 : 1000 - d * 2 / 3;
    else if (ty == 1) h = d >= 0 ? 1000 : 1000 + d * 2 / 3;
    else if (ty == 2) h = 1000 - a * (900 + r * 2) / 1000;
    else {                                               /* (COMB: teeth every CUT's spacing) */
        int32_t sp = 14 + (1000 - ik_v[1]) * 40 / 1000, ph = (x % sp) * 65536 / sp;
        h = 500 + og_cos((uint32_t)(ty == 4 ? ph + 32768 : ph)) * (300 + r * 2 / 5) / 32768;
    }
    pk = ty < 3 && a < 400 ? r * (400 - a) / 400 * 3 / 4 : 0;   /* (RES: the bump at CUT) */
    h += pk;
    if (h < 0) h = 0;
    h = h * (base - top) / 1350 + ik_e * 12 / 1000;
    if (h > base - top) h = base - top;
    if (x / 8 == xc / 8 && (y / 8) % 2 == 0) return 1000;  /* (CUT: a dotted line up) */
    return y >= base - h && y <= base ? 1000 : 0;
}
C2_FN static void pm_filt(void) { ik_trama(6, ikf_filt, IK_SOLID); }
/* the sound as it goes: the loudest track's loudness, a column a frame (a scope, 64 columns, newest last), and a
 * wobble so it reads as a wave (white on the night, mirrored round mid) */
static uint8_t ik_hist[64];
static uint8_t ik_hp;
static uint32_t ik_ht;
static void ik_listen(void)
{
    uint32_t k;
    int32_t m = 0;
    if (anim_at - ik_ht < 20u) return;
    ik_ht = anim_at;
    for (k = 0; k < NTRK; k++) if (pl_env(k) > m) m = pl_env(k);
    ik_hist[ik_hp++ & 63u] = (uint8_t)(m * 255 / 1000);
}
static int32_t ik_at(int32_t i) { return ik_hist[(ik_hp + (uint32_t)i) & 63u]; }   /* 0 the oldest .. 63 the newest */
/* a column of the wave: x, the column's loudness (0 .. 255), its height (px), pixel size q, how many of it drop out */
static void ik_col(int32_t x, int32_t v, int32_t am, int32_t mid, int32_t q, int32_t drop, uint32_t seed)
{
    int32_t h = (v * am / 255) * (60 + (int32_t)(pl_hash(seed) % 41u)) / 100, y;
    for (y = mid - h; y <= mid + h; y += q)
        if ((int32_t)(pl_hash(seed * 31u + (uint32_t)y) % 100u) >= drop) pl_sq(x, y, q, q, IK_W);
}
/* DELAY (beta65, the owner's pick: "fotocopias"): the sound on the left, then each repeat a worse copy of it: coarser
 * pixels, more of it dropped, smaller by FEEDBACK, as far apart as TIME; MIX how bright the copies */
static void pm_echo(void)
{
    int32_t tm = pl_g(G_DTIME), fq = pl_g(G_DFDBK), mx = pl_g(G_DMIX), w = 40 + tm * 50 / 1000, r, x, amp = 1000, mid = (ik_y0 + ik_y1) / 2 + 6;
    pl_ground(IK_K);
    for (r = 0; r * w < 240 && amp > 40; r++) {
        int32_t q = 1 + r, x0 = r * w;
        for (x = 0; x < w && x0 + x < 240; x += q)
            ik_col(x0 + x, ik_at(63 - w + 1 + x), 58 * amp / 1000, mid, q, r ? 10 + r * 12 + (1000 - mx) / 30 : 0, (uint32_t)(x0 + x) + ik_t / 110u * 7u * (uint32_t)r);
        if (r) pl_sq(x0, ik_y0 + 30, 1, ik_y1 - ik_y0 - 34, ik_g(40));
        amp = amp * (250 + fq * 7 / 10) / 1000;
    }
    ik_label("DELAY", 0);
}
/* CHORUS: two waves of pixels crossing (moire) */
static int32_t ikf_chor(int32_t x, int32_t y)
{
    int32_t mid = (ik_y0 + ik_y1) / 2, am = 14 + ik_v[1] * 40 / 1000, k, v = 0;
    for (k = 0; k < 2; k++) {
        int32_t w = mid + am * og_sin((uint32_t)(x * (200 + ik_v[0] / 2) + (int32_t)ik_t * (k ? 40 : -30) + k * 20000) & 0xFFFFu) / 32768, d = y - w;
        if (d < 0) d = -d;
        if (d < 12 + ik_v[2] / 80) v += 600 - d * 30;
    }
    return v + ik_dust(x, y, 30);
}
C2_FN static void pm_chor(void) { ik_trama(5, ikf_chor, IK_SQ); ik_glitch(ik_v[2] / 6 + ik_shake() / 6, 0, IK_W); }
/* TAPE: bands of pixels slipping, the paper wearing out */
static int32_t ikf_tape(int32_t x, int32_t y)
{
    uint32_t h = pl_hash((uint32_t)(y / 12) * 977u + ik_t / 120u);
    int32_t sh = (int32_t)(h % 41u) - 20, xx = x + sh * ik_v[0] / 1000, mid = (ik_y0 + ik_y1) / 2;
    return ik_blob(xx, y, 120, mid, 70 + ik_v[1] / 20, 1000) * (900 - ik_v[2] / 2) / 1000 + ik_dust(x, y, 40 + ik_v[3] / 8);
}
C2_FN static void pm_tape(void) { ik_trama(6, ikf_tape, IK_SQ); ik_glitch(100 + ik_v[0] * 3 / 10 + ik_shake() / 4, 1, IK_W); }
/* SPACE, MASTER, GLOBAL: the dome (the room's size its size, the sound its light) */
/* SPACE (beta65, the owner's pick: "estela"): the sound a narrow wave on the left, smeared right into long bars, one a
 * row where it is loud enough: as long as SIZE (KNOB 2), DAMP (KNOB 3) cutting them into dots sooner, PRE (KNOB 4) a
 * gap before them; thrown again every 110 ms */
C2_FN static void pm_space(void)
{
    int32_t mid = (ik_y0 + ik_y1) / 2 + 6, x, y, pre = 30 + ik_v[3] * 30 / 1000, cur = 0, i;
    pl_ground(IK_K);
    for (x = 0; x < 28; x++) { ik_col(x, ik_at(35 + x), 60, mid, 1, 0, (uint32_t)x); if (ik_at(35 + x) > cur) cur = ik_at(35 + x); }
    for (i = 0; i < 64; i++) if (ik_at(i) * 2 / 3 > cur) cur = ik_at(i) * 2 / 3;   /* (the tail lingers a while) */
    for (y = ik_y0 + 28; y < ik_y1 - 4; y += 2) {
        uint32_t h = pl_hash((uint32_t)y * 977u + ik_t / 110u * 2654435761u);
        int32_t d = y - mid, L, tail, k;
        if (d < 0) d = -d;
        if (d * 255 > (cur * 62 + 12 * 255) || (h & 3u) == 0u) continue;
        L = 20 + (int32_t)(h >> 8 & 255u) * (50 + ik_v[1] * 160 / 1000) / 255;
        tail = L * (1000 - ik_v[2]) / 1600;
        pl_sq(pre, y, L - tail + 1, 1 + (int32_t)(h >> 20 & 1u), IK_W);
        for (k = pre + L - tail; k < pre + L + 40 && k < 240; k += 3 + (int32_t)(h >> 24 & 3u)) og_plot(k, y, IK_W, 256);
        if ((h >> 28) == 0u) pl_sq(pre + (int32_t)(h >> 12 & 127u), y - 1, 6, 3, IK_W);   /* (a block) */
    }
    ik_label("SPACE", 0);
}
/* DIST: speed lines, as many and as long as it drives, grain as it crushes */
C2_FN static void pm_dist(void)
{
    ik_hit = pl_th[song.sel % NTRK];
    ik_rays(120, (ik_y0 + ik_y1) / 2, 8 + ik_v[0] * 26 / 1000 + ik_kick(400) / 80, 100 + ik_v[1] * 160 / 1000 + ik_e / 8,
            3u + (uint32_t)(ik_e / 150), 200 + ik_v[2] * 1200 / 1000, 7u + (uint32_t)(ik_v[3] / 100), IK_K, IK_W, 6);
}
/* GATE (and the FX with no figure of its own): (beta65, the owner: "la telaraña reemplazala") a wall of blocks, the
 * sound's last 32 moments from left to right, each a stack as tall as it was loud; what clears the threshold (K1, the
 * grey line with its sights) is white and solid, what the gate shuts is a dotted ghost; blocks of it thrown on to the
 * right like echoes (the datamosh), more of them with K2 and the sound */
static void pm_gate(void)
{
    int32_t i, k, H = ik_y1 - ik_y0 - 22, yb = ik_y1 - 20, th = yb - H * (100 + ik_v[0] * 800 / 1000) / 1000;
    uint32_t sd = ik_t / 120u * 2654435761u;
    pl_ground(IK_K);
    for (i = 0; i < 32; i++) {
        int32_t v = ik_at(32 + i), n = v * H * 7 / 10 / 255 / 6, x = 8 + i * 7, open = yb - n * 6 < th;
        for (k = 0; k < n; k++) {
            int32_t y = yb - (k + 1) * 6, dx = 0;
            uint32_t h = pl_hash(sd + (uint32_t)(i * 64 + k));
            if (open && (h & 63u) < (uint32_t)(ik_v[1] / 60 + ik_e / 120)) {   /* K2 (the delay's gate): blocks thrown on like echoes */
                dx = 7 + (int32_t)(h >> 8 & 15u); pl_sq(x, y, 6, 5, ik_g(25));
            }
            if (open) pl_sq(x + dx, y, 6, 5, y < th ? IK_W : ik_g(55));
            else if (((k + i) & 1) == 0) pl_sq(x + 2, y + 2, 2, 1, ik_g(40));
        }
    }
    ik_mark(228, th, 9);                                /* the threshold */
    pl_sq(0, yb + 1, 240, 1, ik_g(30));
}
/* PUNCH, MORPH (DRUM-S): speed lines on paper */
C2_FN static void pm_punch(void)
{
    uint32_t k, lt = 0;
    for (k = 0; k < 8u; k++) if ((int32_t)(pl_lh[k] - lt) > 0) lt = pl_lh[k];
    ik_hit = lt;
    ik_rays(120, (ik_y0 + ik_y1) / 2, 12 + ik_v[0] * 18 / 1000 + ik_kick(500) / 70, 110 + ik_v[1] * 150 / 1000 + ik_kick(500) / 8,
            1u + (uint32_t)(ik_v[2] / 200 + ik_kick(500) / 120), 250 + ik_v[3] * 900 / 1000, 3u, IK_W, IK_K, 5);
}
/* set before a picture: its rows, the knobs, the sound */
static void ik_begin(void)
{
    uint32_t k;
    ik_y0 = -cv_oy; ik_y1 = (int32_t)cv_h - cv_oy;
    gm_p = 4; gm_c = 60;                                /* (HOME and RADIO: finer, 3 px a cell) */
    for (k = 0; k < 4u; k++) ik_v[k] = pl_has(k) ? pl_r(k) : 500;
    ik_e = pl_env(song.sel % NTRK);
    ik_hit = pl_th[song.sel % NTRK];
    {
        static uint32_t la;
        uint32_t lt = 0, dt = anim_at - la < 200u ? anim_at - la : 0u;
        int32_t e = 0, age, kk;
        for (k = 0; k < NTRK; k++) { if ((int32_t)(pl_th[k] - lt) > 0) lt = pl_th[k]; if (pl_env(k) > e) e = pl_env(k); }
        age = lt ? (int32_t)(anim_at - lt) : 9999; kk = age < 450 ? (450 - age) * 1000 / 450 : 0;
        ik_t += dt * (uint32_t)(250 + e / 2 + kk * kk / 1000) / 1000u; la = anim_at;   /* (x0.25 .. x0.75 .. x1.75 on a hit: the owner, "bajarle el movimiento") */
    }
}
/* (beta65, the owner: "efectos de negativos"; beta66: "los estrobos pueden ser muy peligrosos ... que reaccionen con
 * glitch") a hit of any track tears the picture for 90 ms (play_mid: bands slipped sideways); never more than three
 * times a second */
static uint32_t ik_ng;
static int ik_neg(void)
{
    uint32_t k, lt = 0;
    for (k = 0; k < NTRK; k++) if ((int32_t)(pl_th[k] - lt) > 0) lt = pl_th[k];
    if (lt && (int32_t)(lt - ik_ng) > 0 && anim_at - ik_ng >= 340u && anim_at - lt < 60u) ik_ng = anim_at;
    return anim_at - ik_ng < 90u;
}
C2_FN static void pm_sculpt(void) { if (cur_page()->fam == FAM_EDIT) pm_engine(); else pm_gate(); }
C2_FN static void pm_slcr(void)   /* (beta65, the owner: "esta mejorala") the stutter in ink */
{
    uint32_t mode = (uint32_t)song.g[G_SLMODE] & 3u, seq = mode == SL_SEQ, len = seq ? (uint32_t)clamp(sq_len, 1, 16) : 16u;
    uint32_t sel = (uint32_t)(sq_ui[0] - 1) % SQ_N, pat = sl_pattern(), i, k;
    uint32_t play = mode && song.playing ? (seq ? sq.i : sl.idx % 16u) : 99u, edit = seq && cur_page()->id[0] == ID_SQ0;
    int32_t H = (int32_t)cv_h - 10;
    uint16_t bg = IK_K, ink = IK_W;
    pl_sq(0, 0, 240, (int32_t)cv_h, bg);
    for (i = 0; i < 16u; i++) {
        int32_t x = (int32_t)i * 15 + 2, w = 11, y;
        uint32_t r = seq ? (uint32_t)clamp(sq_v[i][0], 0, 7) : 0u, on = seq ? (uint32_t)sq_fx(i) : ((pat >> i) & 1u) && mode;
        uint32_t n = r ? SQ_RPT[r] : 1u;
        if (i >= len) { for (y = 4; y < H; y += 6) pl_sq(x + 5, y, 1, 1, ik_g(20)); continue; }
        if (!on) {                                      /* (off: a dotted upright) */
            for (y = 4; y < H; y += 3) pl_sq(x + 5, y, 1, 1, ik_g(45));
        } else                                          /* (on: as many blocks as it repeats, a gap between) */
            for (k = 0; k < n; k++) {
                int32_t y0 = 4 + (H - 4) * (int32_t)k / (int32_t)n, y1 = 4 + (H - 4) * (int32_t)(k + 1u) / (int32_t)n - (n > 1u ? 2 : 0);
                pl_sq(x, y0, w, y1 - y0, i == play ? ink : ik_g(55));
            }
        if (i == play) {                                /* (playing: it smears to the right, a bar a repeat, ticks after) */
            for (k = 0; k < n; k++) {
                uint32_t h = pl_hash(ik_t / 110u * 31u + k * 977u + i);
                int32_t yy = 4 + (H - 4) * (int32_t)k / (int32_t)n + (int32_t)(h % 6u), L = 40 + (int32_t)(h >> 8 & 127u), t;
                pl_sq(x + w, yy, L, 2 + (int32_t)(h >> 16 & 3u), ink);
                pl_sq(x + w, yy + 8 + (int32_t)(h >> 18 & 7u), L / 2, 1, ik_g(70));
                for (t = x + w + L; t < x + w + L + 40 && t < 240; t += 3 + (int32_t)(t & 3)) pl_sq(t, yy, 1, 3 + (int32_t)(h >> 20 & 3u), ink);
            }
            pl_sq(x - 2, 0, w + 4, 2, ink); pl_sq(x - 2, H + 2, w + 4, 2, ink);
            if (on) {                                   /* (the stutter: copies of it going right, thinner and greyer, jumping) */
                uint32_t ph = ik_t / 70u;
                for (k = 1; k < 6u; k++) {
                    uint32_t h = pl_hash(ph * 7u + k);
                    int32_t gx = x + w + (int32_t)k * 9 + (int32_t)(h & 3u), gy = (int32_t)(h >> 4 & 7u) - 4;
                    pl_sq(gx, 4 + gy, 8 - (int32_t)k, H - 4, ik_g(90 - (int32_t)k * 14));
                }
            }
        }
        if (seq)                                        /* (which tracks it cuts: four ticks under it) */
            for (k = 0; k < 4u; k++) if (sq_v[i][k + 1u] > 0) pl_sq(x + (int32_t)k * 3, H + 5, 2, 3, ink);
        if (edit && i == sel) { pl_sq(x - 2, 0, 1, H + 2, ink); pl_sq(x + w + 1, 0, 1, H + 2, ink); }
    }
}
#endif /* EAR_NOIR */
static uint32_t pm_sig(uint32_t kind)
{
    const track_t *t = TSEL;
    uint32_t h = kind * 2654435761u + pl_cards_sig() + song.sel * 977u + ux.gen * 31u + (uint32_t)song.playing * 7u, k;
#ifdef EAR_NOIR
    if (kind == PM_HOME || kind == PM_SAMPLE || kind == PM_GRAIN || kind == PM_ENV || kind == PM_LFO || kind == PM_FX || kind == PM_TEMPO ||
        kind == PM_KIT || (kind >= PM_ECHO && kind <= PM_MORPH) || kind == PM_PUNCH || kind >= PM_ENG)   /* (beta65: the ink's figures always moving) */
        h += anim_tk / 3u * 2654435761u;
#endif /* EAR_NOIR */
    switch (kind) {
    case PM_HOME:
    case PM_MIX:
        for (k = 0; k < NTRK; k++)
            h = h * 31u + trk_level(k) * 3u + (uint32_t)trk[k].p[P_MUTE] + (song.playing ? seq_src(&trk[k], trk[k].seq_idx) * 101u : 0u);
        break;
    case PM_GRAIN: h += (uint32_t)t->p[P_E4] * 7u + (uint32_t)t->p[P_E2] * 131u + (uint32_t)t->p[P_E3] * 1031u + anim_tk / 3u * 2654435761u; break;
    case PM_SAMPLE: case PM_KIT: case PM_ARP: case PM_ENG: case PM_LIFE: case PM_MAC: case PM_GATE: h += anim_tk / 3u * 2654435761u; break;   /* (beta37: always moving) */
    case PM_DSND:
        h += anim_tk / 3u * 2654435761u;
        for (k = 0; k < DV_NLANE * DL_N; k++) h = h * 31u + (uint32_t)ds_le[song.sel % NTRK][k / DL_N][k % DL_N];
        h += (uint32_t)dl_lane * 977u;
        break;
    case PM_MORPH: h += anim_tk / 3u * 2654435761u + (uint32_t)t->p[P_E4] * 7u + (uint32_t)t->p[P_E6] * 131u + (uint32_t)t->p[P_E0] * 1031u + ear_last_note[(uint32_t)(t - trk) % NTRK] * 3u; break;
    case PM_REC: h += srec.st * 7u + srec.slot * 131u + smp_top * 3u + (uint32_t)rs_v[0] * 977u +
                      (uint32_t)rs_v[3] * 40503u + (uint32_t)rs_v[2] * 31u + (uint32_t)rs_v[1] * 7u + (srec.st == RQ_REC || srec.st == RQ_WAIT ? anim_tk / 4u : 0u) +
                      (pl_alive(pl_rdone) ? anim_tk * 2654435761u : 0u) + (fl_gk != 255u && fm1_ms - fl_gt <= 1800u ? 7919u : 0u); break;
    case PM_MO:                                         /* (beta44) */
        h += anim_tk / 3u * 2654435761u + srec.st * 7u + smp_top * 3u;
        for (k = 0; k < 4u; k++) h = h * 31u + (uint32_t)mo_v[song.sel % NTRK][k] + (uint32_t)rs_v[k] * 7u;
        break;
    case PM_TRIM: case PM_PUNCH:                        /* (beta42) */
        h += anim_tk / 3u * 2654435761u + smp_top * 3u;
        for (k = 0; k < 4u; k++) h = h * 31u + (uint32_t)tm_v[k] + (uint32_t)ds_pk[song.sel % NTRK][k] * 7u;
        for (k = 0; k < SMP_N; k++) h = h * 3u + smp[k].fr + smp[k].saved * 5u + smp[k].user;
        break;
    case PM_LFO: h += (t->lfo_ph >> 25) + (uint32_t)t->p[P_LD_PIT] + (uint32_t)t->p[P_LD_FLT] * 3u + (uint32_t)t->p[P_LD_SHP] * 5u + (uint32_t)t->p[P_LD_AMP] * 7u; break;
    case PM_SCALE: h += (uint32_t)last_note * 7u + scale_mask(t) * 131u + (uint32_t)t->p[P_ROOT]; break;
    case PM_HARM: h += (hm_now() + 1u) * 40503u * song.playing + (uint32_t)song.g[G_HPROG] * 977u + hm_n * 131u; break;
    case PM_SCENE: h += scn_on * 7u + sc_trk * 131u; for (k = 0; k < NTRK; k++) h = h * 7u + scn_role[k]; break;
    case PM_RADIO: h += (uint32_t)rd_xc(song.sel % NTRK)->d * 7u + (uint32_t)rd_xc(song.sel % NTRK)->hs * 131u + ui.frame; break;
    case PM_GEN: h += (uint32_t)gn_v[3] * 7u + trk_live * 131u + song.sel * 977u + (gn_t0 && fm1_ms - gn_t0 < 400u ? ui.frame : 0u); break;
    case PM_RING: h += steps_sig(t) + (song.playing ? seq_src(t, t->seq_idx) * 13u + ui.frame / 2u : 0u); break;
    case PM_MSEQ: h += ms_ui_step * 7u; for (k = 0; k < 16u; k++) h = h * 33u + (uint32_t)t->p[P_MS0 + k]; break;
    case PM_SLCR:                                       /* (beta46) */
        h += (uint32_t)sq_len * 7u + (uint32_t)sq_ui[0] * 131u + (song.playing && song.g[G_SLMODE] ? (sq.i + 1u) * 977u + sl.idx * 40503u : 0u);
        for (k = 0; k < 16u; k++) h = h * 31u + (uint32_t)song.g[G_SLMODE + k];
        for (k = 0; k < SQ_N * 5u; k++) h = h * 33u + (uint32_t)sq_v[k / 5u][k % 5u];
        break;
    case PM_NOTE:
    case PM_STEP:
        h += ui.cursor * 7919u + ui.lane * 104723u + ui.bank * 31u + (song.playing ? seq_src(t, t->seq_idx) * 13u : 0u) + (uint32_t)t->p[P_SLEN] + (uint32_t)t->p[P_SGATE] * 3u + pl_sel(t, (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP)) * 2654435761u;
        for (k = 0; k < 16u; k++) {
            const step_t *s = &t->step[(ui.bank * 16u + k) % NSTEP];
            h = h * 33u + s->note[0] * 11u + s->time * 5u + s->n + s->hit * 7u + s->flags + s->acc + s->probability * 3u;
        }
        break;
    case PM_TEMPO: h += song.playing ? fm1_ms / 40u : 0u; break;
    case PM_LIB:
        h += song_save_target * 7u + song_cur * 131u + (uint32_t)song_draft * 3u + anim_tk / 3u * 2654435761u;
        for (k = 0; k < NSONG; k++) h = h * 33u + lib.mask[k];
        for (k = 0; k < 4u; k++) h = h * 3u + (uint32_t)graph_project_used(k);
        break;
    case PM_PARTS:
        h += (uint32_t)song.g[G_SLOT] * 7u + chain_config.count * 131u + graph_pname_sig + (song.playing ? anim_tk / 3u * 2654435761u + chain.row * 7u : 0u) + (uint32_t)(live.cur + 1) * 977u;
        for (k = 0; k < 4u; k++) h = h * 3u + (uint32_t)graph_project_used(k);
        for (k = 0; k < chain_config.count && k < CHAIN_ROWS; k++) h = h * 33u + chain_config.row[k].slot + chain_config.row[k].bars * 5u;
        break;
    case PM_ARR:                                        /* (beta118) */
        h += ar_bar * 7u + ar_k * 131u + ar_rec * 977u + (uint32_t)(ar_part + 1) * 31u + ui.song_row * 3u + chain_config.count * 5u +
             (chain.running ? ar_play() * 2654435761u + 1u : 0u);
        for (k = 0; k < chain_config.count && k < CHAIN_ROWS; k++)
            h = h * 33u + chain_config.row[k].slot + chain_config.row[k].bars * 5u + song_idx.tsrc[song_cur][k] * 7u +
                song_idx.tvar[song_cur][k] * 13u + song_idx.scene[song_cur][k].on;
        break;
    case PM_USER: h += ui.uslot * 7u; for (k = 0; k < UP_SLOTS; k++) h = h * 3u + (uint32_t)up_used(k); break;
    case PM_PRESETS: { uint32_t tot; h += preset_pos(&tot) * 7u + tot * 131u + TSEL->eng_req; } break;
    default: break;
    }
    if (kind == PM_SAMPLE) h += (uint32_t)t->p[P_E0] * 7u + (uint32_t)t->p[P_E1] * 131u + (uint32_t)t->p[P_E2] * 1031u + (uint32_t)t->p[P_E3] * 40503u;
    if (kind == PM_HOME || kind == PM_SAMPLE || kind == PM_KIT || kind == PM_REC)
        h += pl_motion() ? anim_tk * 2654435761u : 0u;   /* (beta18: a burst flying, drawn each tick) */
    if (kind == PM_HOME) h += anim_tk / 2u * 40503u;    /* (beta18: the sphere turns, the night twinkles) */
    if (kind == PM_LFO) h += anim_at / 160u;
    if (kind >= PM_ECHO && kind <= PM_SCULPT) h += anim_tk / 3u * 2654435761u + (uint32_t)song.g[G_BPM];   /* (beta20: moving) */
    if (kind == PM_HOME && song.playing)
        for (k = 0; k < NTRK; k++) h = h * 7u + (uint32_t)track_env[k] / 2048u;
    return h;
}
/* (beta58, the owner: "un identificador de acordes ... cada vez que tocas 3 o mas notas aparezca la root y el acorde con
 * su extension escrito en la pantalla en un cartelito, que incluya acordes complejos") the notes held (seq.c ch_keys)
 * named as a chord: every note held tried as the root, each against the shapes below (the intervals from the root, a
 * bit each; the fifth may be left out), the simplest shape on the bass first; another bass than the root after a slash;
 * nothing that fits: the notes' names. Shown while held and 1.5 s after, a black label over the picture */
static const struct { uint16_t m; char s[9]; } PL_CH[] = {
    {0x091, ""}, {0x089, "MIN"}, {0x049, "DIM"}, {0x111, "AUG"}, {0x085, "SUS2"}, {0x0A1, "SUS4"},
    {0x891, "MAJ7"}, {0x491, "7"}, {0x489, "MIN7"}, {0x889, "MINMAJ7"}, {0x449, "MIN7-5"}, {0x249, "DIM7"},
    {0x291, "6"}, {0x289, "MIN6"}, {0x4A1, "7SUS4"}, {0x095, "ADD9"}, {0x08D, "MINADD9"}, {0x0B1, "ADD11"},
    {0x895, "MAJ9"}, {0x495, "9"}, {0x48D, "MIN9"}, {0x295, "6/9"}, {0x28D, "MIN6/9"}, {0x4A5, "9SUS4"},
    {0x4B5, "11"}, {0x4AD, "MIN11"}, {0x8B5, "MAJ11"}, {0x695, "13"}, {0xA95, "MAJ13"}, {0x68D, "MIN13"},
    {0x493, "7-9"}, {0x499, "7#9"}, {0x4D1, "7#11"}, {0x591, "7-13"}, {0x451, "7-5"}, {0x511, "7#5"},
    {0x8D1, "MAJ7#11"}, {0x911, "MAJ7#5"}, {0x89D, "MINMAJ9"}, {0x4D5, "9#11"}, {0x593, "7-9-13"}, {0x49B, "7-9#9"},
    {0x55B, "7ALT"}, {0x6D5, "13#11"}, {0x693, "13-9"}, {0x44D, "MIN9-5"}, {0x24D, "DIM9"}};
static uint32_t pl_ch_gen = 0xFFFFFFFFu, pl_ch_at, pl_ch_held;
static char pl_ch_nm[24];
static void pl_chord(void)
{
    uint32_t m = 0, n = 0, i, r, j, bass = 0xFFu, best = 0xFFFFu, br = 0, bj = 0;
    if (ch_gen == pl_ch_gen) return;
    pl_ch_gen = ch_gen;
    for (i = 0; i < 128u; i++)
        if ((ch_keys[i >> 5] >> (i & 31u)) & 1u) {
            if (bass == 0xFFu) bass = i % 12u;
            if (!((m >> (i % 12u)) & 1u)) n++;
            m |= 1u << (i % 12u);
        }
    if (n < 3u) {                                       /* (fewer: the last name stays 1.5 s from now) */
        if (pl_ch_held) pl_ch_at = fm1_ms | 1u;
        pl_ch_held = 0;
        return;
    }
    pl_ch_held = 1;
    for (r = 0; r < 12u; r++) {
        uint32_t rel;
        if (!((m >> r) & 1u)) continue;
        rel = ((m >> r) | (m << (12u - r))) & 0xFFFu;
        for (j = 0; j < NELEM(PL_CH); j++) {
            uint32_t t = PL_CH[j].m, sc;
            if (rel == t) sc = j;
            else if ((t & 0x80u) && rel == (t & ~0x80u) && n >= 3u) sc = j + 60u;   /* (no fifth) */
            else continue;
            sc += r == bass ? 0u : 200u;
            if (sc < best) { best = sc; br = r; bj = j; }
        }
    }
    if (best == 0xFFFFu) {                              /* (no shape: the notes) */
        pl_ch_nm[0] = 0;
        for (i = 0; i < 12u && str_len(pl_ch_nm) < 18u; i++)
            if ((m >> ((bass + i) % 12u)) & 1u) {
                if (pl_ch_nm[0]) str_cat(pl_ch_nm, " ", sizeof pl_ch_nm);
                str_cat(pl_ch_nm, NOTE_NM((bass + i) % 12u), sizeof pl_ch_nm);
            }
    } else {
        str_cpy(pl_ch_nm, NOTE_NM(br), sizeof pl_ch_nm);
        str_cat(pl_ch_nm, PL_CH[bj].s, sizeof pl_ch_nm);
        if (br != bass) { str_cat(pl_ch_nm, "/", sizeof pl_ch_nm); str_cat(pl_ch_nm, NOTE_NM(bass), sizeof pl_ch_nm); }
    }
    pl_ch_at = fm1_ms | 1u;
}
static int pl_ch_on(void) { return pl_ch_at && (pl_ch_held || fm1_ms - pl_ch_at < 1500u); }
#ifdef EAR_NOIR
static int32_t ik_bh;                                   /* (beta85) the name band's height over an engine's picture */
#define PL_CHY (6 + ik_bh)
#else
#define PL_CHY 6
#endif
static void pl_ch_draw(void)                            /* the label: top middle of the picture (under NOIR's name band) */
{
    const aafont_t *f = pl_face(pl_ch_nm, 200);
    int32_t w = text_w(f, pl_ch_nm) + 20, h = f == &AF_L ? 26 : 22;
    pl_pill(120 - w / 2, PL_CHY, w, h, RM_BLACK, pl_px(120 - w / 2, PL_CHY));
    pl_text_f(120, PL_CHY + h / 2, f, pl_ch_nm, RM_CREAM, RM_BLACK);
}
#ifdef EAR_LED
/* (LED, the owner: "un poco de glitch", never a flash) now and then the picture's LEDs slip: a band of rows sideways, a
 * block copied aside, or a row dropped and the next ones pulled back; for 90 .. 170 ms, 1.4 .. 4 s apart */
static uint32_t lg_next, lg_end, lg_sd;
static uint32_t led_glitch_on(void)
{
    if (!lg_next) lg_next = anim_at + 2000u;
    if ((int32_t)(anim_at - lg_next) >= 0) {
        lg_sd = pl_hash(anim_at * 2654435761u + 17u) | 1u;
        lg_end = anim_at + 90u + lg_sd % 80u;
        lg_next = anim_at + 1400u + (lg_sd >> 8) % 2600u;
    }
    return (int32_t)(lg_end - anim_at) > 0 ? lg_sd : 0u;
}
static void led_rows(int32_t y0, int32_t h, int32_t dx)  /* canvas rows y0 .. y0 + h - 1 (px) slid dx px */
{
    int32_t r, c;
    for (r = y0; r < y0 + h && r < (int32_t)cv_h; r++) {
        uint16_t *row = cv_px + (uint32_t)r * cv_w;
        if (r < 0) continue;
        if (dx > 0) for (c = (int32_t)cv_w - 1; c >= 0; c--) row[c] = c >= dx ? row[c - dx] : 0;
        else for (c = 0; c < (int32_t)cv_w; c++) row[c] = c - dx < (int32_t)cv_w ? row[c - dx] : 0;
    }
}
static void led_glitch(uint32_t sd)
{
    int32_t nr = (int32_t)cv_h / 3, k = (int32_t)((sd >> 3) % 3u), y = (int32_t)((sd >> 5) % (uint32_t)(nr > 8 ? nr - 6 : 1)), d = 2 + (int32_t)(sd >> 12 & 3u);
    if (sd >> 15 & 1u) d = -d;
    if (k == 0) { led_rows(y * 3, (2 + (int32_t)(sd >> 17 & 3u)) * 3, d * 3); led_rows((y + 7) * 3, 3, 9); }
    else if (k == 1) {
        int32_t x0 = (int32_t)(sd >> 19 & 31u), w = 14 + (int32_t)(sd >> 24 & 15u), h = 3 + (int32_t)(sd >> 28 & 3u), dx = 4 + (int32_t)(sd >> 20 & 7u), r, c;
        for (r = y * 3; r < (y + h) * 3 && r < (int32_t)cv_h; r++)
            for (c = (x0 + w) * 3 - 1; c >= x0 * 3; c--)
                if (c + dx * 3 < (int32_t)cv_w) cv_px[(uint32_t)r * cv_w + (uint32_t)(c + dx * 3)] = cv_px[(uint32_t)r * cv_w + (uint32_t)c];
    } else {
        int32_t c;
        for (c = 0; c < (int32_t)cv_w; c++) { cv_px[(uint32_t)(y * 3) * cv_w + (uint32_t)c] = 0; cv_px[(uint32_t)(y * 3 + 1) * cv_w + (uint32_t)c] = 0; if (c / 3 % 3 == 0) cv_px[(uint32_t)(y * 3 + 3) * cv_w + (uint32_t)c] = 0; }
        led_rows(y * 3 + 6, 9, -6);
    }
}
#endif
/* the panel: the room's object; 0 = none (the page's graph there) */
static uint16_t pl_ob, pl_ot;
static void pl_unflash(void) { if (pl_fl) { ux.bg = pl_ob; ux.text = pl_ot; pl_fl = 0; } }
#ifdef EAR_LED
static int32_t led_scan_n = -1;
static uint32_t led_nz_n;
#endif
static int play_mid(void)
{
    uint32_t kind = pl_kind(), sig;
#ifdef EAR_NOIR
    int neg, sayk = -1;
    uint32_t say = 0;
#endif /* EAR_NOIR */
    if (kind == PM_NONE && pl_chain_on()) kind = 0xFEu;   /* (beta124: a page of graphs: the chain over it too) */
    if (kind == PM_NONE) {
        if (pl_mid_kind != PM_NONE) ui.force = 1;       /* (the graph's own redraw follows) */
        pl_mid_kind = PM_NONE;
        return 0;
    }
    pl_listen();
    {
        uint16_t fb = 0;
#ifndef EAR_NOIR
        pl_fl = kind == PM_SLCR && pl_flash(&fb);
#else /* EAR_NOIR */
        pl_fl = 0; (void)pl_flash;
#endif /* EAR_NOIR */
        pl_chord();
#ifndef EAR_NOIR
        sig = pm_sig(kind) + (pl_fl ? (fb + 1u) * 2654435761u : 0u) + (pl_ch_on() ? str_hash(0x5bd1e995u, pl_ch_nm) | 1u : 0u);
#else /* EAR_NOIR */
        neg = (kind == PM_HOME || kind == PM_SAMPLE || kind == PM_GRAIN || kind == PM_KIT || kind == PM_PUNCH || kind == PM_MORPH ||
               kind == PM_ENG || kind == PM_SCULPT || kind == PM_GATE || kind == PM_FX || kind == PM_DIST || kind == PM_ECHO ||
               kind == PM_SPACE || kind == PM_CHOR || kind == PM_TAPE || kind == PM_MST || kind == PM_TEMPO || kind == PM_RADIO) && kind == PM_HOME && ik_neg();   /* (the owner: "la ui se siente muy ruidosa": the hits' slips on HOME alone) */
        {   static uint32_t seen;                       /* (a hit: shouted, never more than three a second) */
            uint32_t c, k, lt = 0, lk = NTRK;
            for (c = 0; c < 4u; c++) if (pl_card[c].hot) sayk = (int)c;
            for (k = 0; k < NTRK; k++)                  /* (HOME: any track; elsewhere the one picked) */
                if (kind == PM_HOME && pl_th[k] && !trk[k].p[P_MUTE] && (int32_t)(pl_th[k] - lt) > 0) { lt = pl_th[k]; lk = k; }
            if (lk < NTRK && lt != seen && anim_at - sh_at >= 1500u) { seen = lt; sh_at = anim_at; sh_k = lk; }
            if (sayk < 0 && sh_at && anim_at - sh_at < 260u) sayk = 4;
            if (sayk >= 0) say = str_hash((uint32_t)sayk * 977u + (sayk == 4 ? sh_at + (anim_at - sh_at) / 40u : 0u), sayk < 4 ? pl_card[sayk].v : "") | 1u;
        }
        sig = say + pm_sig(kind) + (pl_fl ? (fb + 1u) * 2654435761u : 0u) + (pl_ch_on() ? str_hash(0x5bd1e995u, pl_ch_nm) | 1u : 0u) + (uint32_t)neg * 0x9E3779B9u;
#ifdef EAR_LED
        sig += led_glitch_on() * 40503u;
        {   /* (beta116, the owner's "señal") playing, a line reads the picture down once a beat (20 stops), the air's
             * faint dots changing each 150 ms; HOME has its own scanner */
            uint32_t bms = 60000u / (uint32_t)(song.g[G_BPM] > 20 ? song.g[G_BPM] : 20);
            uint32_t calm = kind == PM_HOME || kind == PM_NOTE || kind == PM_STEP || kind == PM_RING || kind == PM_MSEQ || kind == PM_ARR;   /* (beta117:
                                                         * the sequencer's pages read clean: nothing over the steps) */
            led_scan_n = song.playing && !calm ? (int32_t)((anim_at % bms) * 20u / bms) * 2 : -1;
            led_nz_n = song.playing && !calm ? anim_at / 150u * 2654435761u | 1u : 0u;
            sig += (uint32_t)(led_scan_n + 1) * 0x85EBCA6Bu + led_nz_n;
        }
#endif
#endif /* EAR_NOIR */
        if (pl_fl) { pl_ob = ux.bg; pl_ot = ux.text; ux.bg = fb; ux.text = pl_ink(fb); }
    }
    sig += kind != PM_HOME && pl_chain_on() ? 0x27D4EB2Fu : 0u;
    if (!ui.force && kind == pl_mid_kind && sig == pl_mid_sig) { pl_unflash(); return 1; }
    pl_mid_kind = kind;
    pl_mid_sig = sig;
#ifdef EAR_LED
    led_big = kind == PM_HOME || kind == PM_LIFE;
    cv_begin(240, led_big ? LED_HM_H : kind == PM_HOME ? PL_BOT_Y - PL_HOME_Y : PL_MID_H, T_BG);
#else
    cv_begin(240, kind == PM_HOME ? PL_BOT_Y - PL_HOME_Y : PL_MID_H, T_BG);
#endif
    cv_oy = kind == PM_HOME || kind == PM_SLCR ? 0 : (int32_t)PL_MID_PAD;   /* (beta49: the 120-row pictures centred) */
#ifdef EAR_LED
    led_pic = 1;                                        /* (its words plain white: not thinned at the edges) */
#endif
#ifdef EAR_NOIR
    ik_begin();
    ik_listen();
    ik_bh = (cur_page()->fam == FAM_EDIT || (ui.home && ui.hlv && !ui.menu && !pl_layer)) &&
            (kind == PM_SAMPLE || kind == PM_GRAIN || kind == PM_KIT || kind == PM_RADIO || kind == PM_ENG || kind == PM_DSND) ? IK_BAND : 0;
#ifdef EAR_LED
    ik_bh = 0;                                          /* (LED: the header names the sound) */
#endif
    ik_y0 += ik_bh;                                    /* (the pictures under the band) */
#endif /* EAR_NOIR */
#ifndef EAR_NOIR
    pl_jon = 1;
#endif
    switch (bt_hw_seg() ? kind : PM_NONE) {               /* (beta44: the pictures in the second code segment, seg2.c:
                                                         * missing, none; the screen says REINSTALL) */
#ifdef EAR_NOIR
    case PM_HOME:
        pm_home();
        if (fc_dome_go) {                               /* (the dome as on MASTER: its size, its rings, its streaks, the
                                                         * light by the knobs and the sound; read in, it rises; the
                                                         * tracks' tears over it) */
            int32_t rise = fc_age < FC_TUNE + FC_READ ? (int32_t)(fc_age - FC_TUNE) * 1000 / (int32_t)FC_READ : 1000;
            fc_dome_go = 0;
            ik_dome(4 + (20 + ik_v[0] * 26 / 1000 + ik_e * 8 / 1000) * rise / 1000, 3 + ik_v[1] * 7 / 1000, 8 + ik_v[2] * 30 / 1000,
                    250 + ik_v[3] * 900 / 1000 + ik_e / 2, ik_y0 + (ik_y1 - ik_y0) * 55 / 100);
            gm_draw(ik_y0);
        }
        break;
#else
    case PM_HOME: pm_home(); break;
#endif
    case PM_SAMPLE: pm_sample(); break;
    case PM_GRAIN: pm_grain(); break;
    case PM_ENV: pm_env(); break;
    case PM_LFO: pm_lfo(); break;
    case PM_FX: pm_fx(); break;
    case PM_STEP: pm_step(); break;
    case PM_MIX: pm_mix(); break;
    case PM_ROWS: pm_rows(); break;
#ifndef EAR_NOIR
    case PM_TEMPO: pm_tempo(); break;
#else /* EAR_NOIR */
    case PM_TEMPO: case PM_MST: pm_master(); break;
#endif /* EAR_NOIR */
    case PM_LIB: pm_lib(); break;
    case PM_PARTS: pm_parts(); break;
    case PM_ARR: pm_arr(); break;
    case PM_USER: pm_user(); break;
    case PM_PRESETS: pm_presets(); break;
    case PM_SCALE: pm_scale(); break;
    case PM_HARM: pm_harm(); break;
    case PM_SCENE: pm_scene(); break;
    case PM_RING: pm_ring(); break;
    case PM_GEN: pm_gen(); break;
    case PM_RADIO: pm_radio(); break;
    case PM_NOTE: pm_note(); break;
    case PM_MSEQ: pm_mseq(); break;
    case PM_KIT: pm_kit(); break;
    case PM_REC: pm_rec(); break;
    case PM_TRIM: pm_trim(); break;
    case PM_PUNCH: pm_punch(); break;
    case PM_MO: pm_mo(); break;
    case PM_SLCR: pm_slcr(); break;
    case PM_ARP: pm_arp(); break;
    case PM_ENG: pm_engine(); break;
#ifndef EAR_NOIR
    case PM_LIFE: pm_life(); break;
#else /* EAR_NOIR */
    case PM_LIFE: pm_strips = 1; pm_home(); pm_strips = 0; break;   /* (beta66: HOME 2, the tracks) */
#endif /* EAR_NOIR */
    case PM_MAC: pm_mac(); break;
    case PM_GATE: pm_gate(); break;
    case PM_ECHO: pm_echo(); break;
    case PM_SPACE: pm_space(); break;
    case PM_DIST: pm_dist(); break;
    case PM_CHOR: pm_chor(); break;
#ifndef EAR_NOIR
    case PM_MST: pm_mst(); break;
#endif /* ! EAR_NOIR */
    case PM_EQ: pm_eq(); break;
#ifdef EAR_NOIR
    case PM_FILT: pm_filt(); break;
#endif
    case PM_TAPE: pm_tape(); break;
    case PM_SCULPT: pm_sculpt(); break;
#ifndef EAR_NOIR
    case PM_MORPH: pm_morph(); break;
#else /* EAR_NOIR */
    case PM_MORPH: pm_punch(); break;
#endif /* EAR_NOIR */
    case PM_DSND: pm_dsnd(); break;
    default: break;
    }
    if (kind != PM_HOME && pc_at) pl_chain();
#ifndef EAR_NOIR
    pl_jon = 0;
#endif
    cv_oy = 0;
#ifdef EAR_NOIR
    if (ik_bh) ik_ident();
    if (sayk >= 0 && sayk < 4 && kind != PM_NOTE && kind != PM_STEP && kind != PM_ARR) ik_say(pl_card[sayk].l, pl_card[sayk].v);   /* (beta117: never over the roll) */
    else if (sayk == 4) {
        char nm[20];
        const track_t *t = &trk[sh_k % NTRK];
        uint32_t i, best = 0xFFFFFFFFu, ln = 99u;
        sound_name(t, nm);
        if (!nm[0]) str_cpy(nm, trk_engp(t)->name, sizeof nm);
        for (i = 0; t->engine == ENGI_DRUM && i < NVOICE; i++)   /* (DRUM-S: the hit, not the kit) */
            if (t->v[i].active && EV(t, &t->v[i])->age < best) { best = EV(t, &t->v[i])->age; ln = EV(t, &t->v[i])->lane; }
        if (ln < 8u) str_cpy(nm, N_DL_LANE[ln], sizeof nm);
        ik_shout(nm, anim_at - sh_at, sh_at * 2654435761u + (anim_at - sh_at) / 40u);
    }
    if (neg) {                                          /* (the owner: no strobes, "que reaccionen con glitch": bands of the
                                                         * picture slipped sideways for a moment, nothing flashes) */
        uint32_t i, sd = pl_hash(ik_ng);
        for (i = 0; i < 5u; i++) {
            uint32_t h = pl_hash(sd + i * 977u);
            int32_t y = (int32_t)(h % (cv_h - 24u)), hh = 3 + (int32_t)(h >> 8 & 15u), dx = (int32_t)(h >> 13 & 31u) - 16, r, c;
            for (r = y; r < y + hh && r < (int32_t)cv_h; r++) {
                uint16_t *row = cv_px + (uint32_t)r * cv_w;
                if (dx > 0) for (c = (int32_t)cv_w - 1; c >= dx; c--) row[c] = row[c - dx];
                else if (dx < 0) for (c = 0; c < (int32_t)cv_w + dx; c++) row[c] = row[c - dx];
            }
        }
    }
#endif /* EAR_NOIR */
    if (pl_ch_on()) pl_ch_draw();                       /* (beta58) the chord played */
#ifdef EAR_LED
    if (led_glitch_on() && kind != PM_NOTE && kind != PM_STEP && kind != PM_RING && kind != PM_MSEQ && kind != PM_ARR) led_glitch(lg_sd);   /* (beta117) */
#endif
#ifdef EAR_LED
    led_half = 1; led_scan = led_scan_n; led_nz = led_nz_n;
#endif
    cv_blit(0, kind == PM_HOME ? PL_HOME_Y : PL_MID_Y);
#ifdef EAR_LED
    led_half = 0; led_scan = -1; led_nz = 0; led_pic = 0;
#endif
    pl_unflash();
    return 1;
}
