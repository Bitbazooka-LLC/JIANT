/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (0.8.5) EDIT's lens panels (ui_lens.c), as the approved mock-up's; included by ui_graph.c. The canvas is the
 * lens's panel (240 x 140, x 4..236).
 *   SOUND   (EDIT 1 / EDIT 2 of a synth) the engine's being on the left (graph_being's, alive with the sound), the
 *           engine's page name over it and the sound's name under it; on the right the scope in a well and the eight
 *           E parameters as chips, the page's four lit. DRUM's KIT keeps its colony (graph_colony)
 *   FILTER  the response of TYPE at CUT with RES (LP HP BP COMB), CUT a line, DRIVE a row of cells
 *   VOICE   the track's voices one a row, each as full as its envelope now; VOICE and PRIO (VOICE 2: ALLOC); GLIDE's
 *           curve
 *   FOCUS   the parameter as a gauge, its value large, the MOD slot that moves it ("M1 -> +63%"); E1..E8 as tabs
 * The others (MORPH, RETRIG, ROTOR, the kit's, the operators') keep their panels. */
#define ED_CH 17                                        /* a chip's height (two lines of AF_X) */
/* a chip: the stripe, the label, the value (on: the page's) */
static void ed_chip(int32_t x, int32_t y, int32_t w, const param_desc_t *d, int16_t v, int on)
{
    char b[24];
    const char *u = "";
    uint16_t bg = on ? T_TINT : T_RAISE;
    cv_rect(x, y, w, ED_CH - 1, bg);
    cv_rect(x, y, 2, ED_CH - 1, on ? T_THEME : T_LINE);
    if (!d || !d->label || d->label[0] == '-')
        return;
    param_format(d, v, b, &u);
    str_cat(b, u, 24 - str_len(b));
    cv_clip_text(x + 5, y - AF_X_CAP_Y + 1, &AF_X, d->label, on ? T_MID : T_DIM, bg, w - 6);
    cv_clip_text(x + 5, y - AF_X_CAP_Y + 9, &AF_X, b, on ? T_TEXT : T_DIM, bg, w - 6);
}
static void ed_cap(int32_t x, int32_t y, const char *s, uint16_t c)   /* a caption, its capitals from y */
{
    cv_text(x, y - AF_X_CAP_Y, &AF_X, s, c);
}
static __attribute__((noinline)) void graph_sound_lz(const track_t *t)
{
    int32_t x = 122, w = 106, ty = 2;
    /* (V10.7.15, the owner) no parameter list beside the being: the knobs' cards above say the same. SCOPE OFF (the
     * default): the creature (or the generic being) on the whole panel; SCOPE ON: the being left, the scope tall right */
    if (!ui_scope) {
        const engine_t *e = trk_engp(t);                /* (visual-ui, the owner: each creature its own size round
                                                         * (120, 106), Q8: "West esta chico, y todos los otros menos cuerda
                                                         * enormes"; STRING's web "que ocupe toda la pantalla") */
        int32_t k = e == &ENG_ANALOG ? 318 : e == &ENG_WEST ? 256 : e == &ENG_ADD || e == &ENG_INPUT ? 170 : e == &ENG_FORMANT && UI_VISUAL_ACTIVE ? 132 :
                    e == &ENG_STRING ? 376 : e == &ENG_LOFI || e == &ENG_WAVE ? 300 : 240, w = 232 * k >> 8, h = 236 * k >> 8;
                                                        /* (still, not wandering: the sizes they had wandering, 0.8 x) */
        int32_t gh = (int32_t)graph_h(), cy = gh / 2 + (e == &ENG_FORMANT ? 18 : 4);   /* (the visual page: their sizes for a 240 tall picture,
                                                         * scaled to the one under the four: whole, not cut at the foot) */
        if (UI_VISUAL_ACTIVE) w = w * gh / 200, h = h * gh / 200;
        if (UI_VISUAL_ACTIVE ? !vx_draw(t, 120 - w / 2, cy - h / 2, w, h, -1) : !vx_draw(t, 4, 2, 232, (int32_t)cv_h - 4, -1))
            graph_being_at(t, 120 * 16, ((int32_t)cv_h / 2) * 16, 34 * 16);
    } else {
        if (!vx_draw(t, 8, 14, 108, (int32_t)cv_h - 28, -1))          /* (0.9.4 / 0.9.6: the engines' own creatures: ui_engvis.c) */
            graph_being_at(t, 60 * 16, ((int32_t)cv_h / 2 - 2) * 16, 22 * 16);
        cv_rect(0, 0, 4, (int32_t)cv_h, T_BG);
        cv_rect(116, 0, 60, (int32_t)cv_h, T_SURF);
        /* (V10.7.19, the owner: the users like the trace on the background) no tile behind the scope in any skin
         * (COLORS drew a RAISE card): the trace and its title on the panel itself */
        GFX_HOOK_ALIGN(0, ty + 4, 0, ty + 4 + AF_X_CAP_H, AL_V | AL_PASS, "EDIT scope title");
        cv_text_on(x, ty + 4 - AF_X_CAP_Y, &AF_X, "SCOPE", T_TEXT, T_SURF);
        scope_at(x + 4, w - 8, (int32_t)cv_h / 2, (int32_t)cv_h / 2 - 22, T_THEME);   /* (V10.9.09: as tall as the panel) */
    }
    /* (the page's name stood at the top left and the sound's at the foot: the breadcrumb and the header say them) */
}
/* FILTER: y of the response at x (px, 10..226), the cut at xc, res 0..1000; the unity line at y 62 */
static int32_t ed_resp(uint32_t ty, int32_t x, int32_t xc, int32_t res)
{
    int32_t d = x - xc, a = d < 0 ? -d : d, pk = res * 46 / 1000, y;
    int32_t bump = pk * 64 / (64 + d * d / 2);
    if (ty == 3u || ty == 4u)                           /* COMB: teeth CUT apart, as deep as RES (COMB-: between) */
        return 62 - (int32_t)(((ty == 4u ? -1 : 1) * og_cos((uint32_t)x * (uint32_t)(4096 + xc * 160)) * (8 + pk / 2)) >> 15);
    y = ty == 0u ? (d > 0 ? 2 * d : 0) : ty == 1u ? (d < 0 ? 2 * a : 0) : 2 * a / 3;   /* LP HP BP */
    return clamp(62 + y - bump - (ty == 2u ? pk / 3 : 0), 8, 104);
}
static const char KT_N[] = "\0" "KEY TRK 50\0" "KEY TRK 100\0" "KEY TRK NOTE";   /* (V10.8.71: packed, str_nth) */   /* (V10.8.37) */
static void graph_filter_lz(const track_t *t, const page_t *pg)
{
    static const char *const FX[3] = {"100", "1k", "10k"};
    int16_t *vp;
    const param_desc_t *d;
    int32_t r[4], x, py = 0, xc, k, nd;
    uint32_t ty = ft_of(t->p);
    char b[32];
    for (k = 0; k < 4; k++) {
        d = page_desc(pg, (uint32_t)k, &vp);
        r[k] = d ? clamp(RATIO(d, enum_rank(d, *vp)), 0, 1000) : 0;
    }
    xc = 10 + r[1] * 216 / 1000;
    for (k = 0; k < 3; k++)
        cv_rect(64 + k * 54, 6, 1, 99, T_RAISE);
    for (x = 10; x <= 226; x++) {                       /* (V10.8.95, flat: one soft fill, its foot round; the curve thermal) */
        int32_t y = ed_resp(ty, x, xc, r[2]), e = x - 10 < 226 - x ? x - 10 : 226 - x;
        cv_rect(x, y, 1, 105 - y - (e < 4 ? 4 - e - (e > 1) : 0), ux_mix(cv_bg, T_THEME, 16));
        if (x > 10)
            cv_line_t(x - 1, py, x, y, heat_col(60 + x * 180 / 226), 2);
        py = y;
    }
    for (k = 0; k < 3; k++)
        cv_text(67 + k * 54, 108 - AF_X_CAP_Y, &AF_X, FX[k], T_DIM);
    cv_rect(xc, 8, 1, 97, T_ACCENT);
    og_node(xc * 16 + 8, 8 * 16, 2, T_ACCENT);         /* (V10.8.95: its cap a dot) */
    og_node(xc * 16, ed_resp(ty, xc, xc, r[2]) * 16, 4, T_ACCENT);
    str_cpy(b, PN_AT(N_FTYPE, ty), 32);
    str_cat(b, trk_eng(t) == 0u ? " \xB7 PER VOICE" : " \xB7 ON THE PART", 32 - str_len(b));
    ed_cap(10, 6, b, T_TEXT);
    if (kt_v[song.sel % NTRK])                          /* (V10.8.37) KEY TRK, a tag on the curve */
        cv_text_r(226, 22 - AF_X_CAP_Y, &AF_X, str_nth(KT_N, (unsigned)(kt_v[song.sel % NTRK])), T_ACCENT, T_SURF);
    d = page_desc(pg, 3, &vp);
    if (d) {
        const char *u = "";
        str_cpy(b, d->label, 32);
        str_cat(b, " ", 2);
        param_format(d, *vp, b + str_len(b), &u);
        str_cat(b, u, 32 - str_len(b));
        ed_cap(10, 120, b, T_MID);
    }
    nd = r[3] * 20 / 1000;
    gx_pill(110, 119, 120, r[3], 0);                    /* (V10.8.94: a pill, no cells) */
    (void)nd;
}
static void graph_voice_lz(const track_t *t, const page_t *pg)
{
    uint32_t i, nv = trk_nvoice(t) ? trk_nvoice(t) : NVOICE;
    int32_t glide = t->p[P_GLIDE], py = 0, x;
    const char *u = "";
    char b[40];
    fmt_int(b, (int32_t)nv);
    str_cat(b, nv == 1u ? " VOICE" : " VOICES", 40 - str_len(b));
    ed_cap(10, 6, b, T_DIM);
    for (i = 0; i < NVOICE; i++) {
        int32_t y = 17 + (int32_t)i * 9, lv = 0;
        if (t->v[i].stage && t->v[i].stage < 4u)
            lv = (int32_t)(((int64_t)t->v[i].env * 210) >> 24);
        cv_rrect(10, y + 2, 220, 3, 1, i < nv ? T_RAISE : T_LINE, cv_bg);   /* (V10.8.95: thin pills, a ball each voice
                                                         * sounding, as far and as hot as its envelope) */
        if (lv > 0)
            cv_rrect(10 + lv, y, 7, 7, 3, heat_col(60 + lv * 196 / 210), cv_bg);
    }
    param_format(track_desc(t, P_VOICE), t->p[P_VOICE], b, &u);
    str_cat(b, pg->id[0] == P_ALLOC ? " \xB7 ALLOC " : " \xB7 PRIO ", 40 - str_len(b));
    param_format(track_desc(t, pg->id[0] == P_ALLOC ? P_ALLOC : P_PRIO), t->p[pg->id[0] == P_ALLOC ? P_ALLOC : P_PRIO],
                 b + str_len(b), &u);
    ed_cap(10, 95, b, T_TEXT);
    str_cpy(b, "GLIDE ", 40);
    param_format(track_desc(t, P_GLIDE), t->p[P_GLIDE], b + 6, &u);
    str_cat(b, u, 40 - str_len(b));
    ed_cap(10, 120, b, T_MID);
    for (x = 0; x <= 104; x++) {                        /* the glide: low note to high, as slow as GLIDE */
        int32_t tm = glide ? x * 127 * 6 / (glide * 4 + 1) : 1000, k = tm > 255 ? 255 : tm;
        int32_t y = x < 16 ? 130 : 130 - 22 * (k * (255 - (255 - k) * (255 - k) / 255)) / 65025;
        if (x)
            cv_line_t(122 + x - 1, py, 122 + x, y, T_THEME, 2);
        if (!x || x == 104)                             /* (V10.8.95: its ends round) */
            cv_rrect(121 + x, y - 2, 5, 5, 2, T_THEME, cv_bg);
        py = y;
    }
}
/* (V10.8.17, the owner) FOCUS: the parameter's name and value large, its place (OSC 1/4) small; a thermal bar to its value,
 * a yellow marker there, a MOD slot aimed at it its reach in the track's colour over the bar and its words; the eight
 * as two rows of four, their names whole, the one picked a tag in the track's colour, each a small bar of its value */
static void graph_focus_lz(const track_t *t)
{
    const engine_t *e = trk_engp(t);
    uint32_t k = focus_k(), i;
    int32_t j = focus_slot(k), r, fill, px;
    const param_desc_t *d = track_desc(t, P_E0 + k);
    const char *u = "", *pt = e->page_title[k >> 2];
    uint16_t tc = TRK_COL[song.sel % 6u];
    char b[24];
    param_format(d, t->p[P_E0 + k], b, &u);
    str_cat(b, u, 24 - str_len(b));
    cv_text(8, 4, &AF_M, d->label, T_TEXT);
    cv_text_r(232, 2, large_face_has(b) ? &AF_L : &AF_M, b, HUD_YE, T_SURF);
    str_cpy(b, pt && pt[0] != '-' ? pt : e->name, 16);
    str_cat(b, " ", 2);
    fmt_cat(b, (int32_t)(k & 3u) + 1);
    str_cat(b, "/4", 3);
    cv_text(8, 26, &AF_X, b, T_DIM);
    r = clamp(RATIO(d, enum_rank(d, t->p[P_E0 + k])), 0, 1000);
    fill = r * 220 / 1000;
    gx_pill(10, 56, 220, r, 0);                         /* (V10.8.94) the bar: a pill, thermal to the value, its ball */
    (void)px;
    if (j >= 0) {                                       /* MOD: its reach over the bar, its words */
        const param_desc_t *da = track_desc(t, P_M1AMT + 3u * (uint32_t)j);
        int32_t am = t->p[P_M1AMT + 3u * (uint32_t)j], sp = (am < 0 ? -am : am) * 220 / (da->max > 0 ? 2 * da->max : 1);
        int32_t x0 = clamp(fill - sp, 0, 220), x1 = clamp(fill + sp, 0, 220);
        char a[16];
        cv_rect(10 + x0, 42, x1 - x0 + 1, 3, tc);
        cv_rect(10 + x0, 40, 1, 5, tc); cv_rect(10 + x1, 40, 1, 5, tc);
        str_cpy(b, "MOD: ", 24);
        str_cpy(b + 5, PN_AT(N_MSRC, clamp(t->p[P_M1SRC + 3u * (uint32_t)j], 0, MS_N - 1)), 19);
        str_cat(b, " \xB7 ", 4);
        param_format(da, am, a, &u);
        str_cat(b, a, 24 - str_len(b));
        str_cat(b, u, 24 - str_len(b));
        cv_text(10, 74, &AF_X, b, tc);
    } else
        cv_text(10, 74, &AF_X, "NO MOD", T_DIM);
    for (i = 0; i < 8u; i++) {                          /* the eight: two rows of four */
        const param_desc_t *di = track_desc(t, P_E0 + i);
        int32_t x = 6 + (int32_t)(i & 3u) * 57, y = 90 + (int32_t)(i >> 2) * 24;
        uint16_t bg = i == k ? tc : T_RAISE;
        r = di ? clamp(RATIO(di, enum_rank(di, t->p[P_E0 + i])), 0, 1000) : 0;
        cv_rrect(x, y, 54, 16, 8, bg, cv_bg);
        if (di && di->label && di->label[0] != '-')
            cv_clip_text(x + 2, y + 3 - AF_X_CAP_Y + 2, &AF_X, di->label, i == k ? trk_ink(song.sel) : T_TEXT, bg, 50);
        cv_rrect(x + 4, y + 18, 46 * r / 1000 + 3, 3, 1, heat_col(r * 256 / 1000), cv_bg);
    }
}
/* the lens's panel for EDIT's page pg (1), else 0 (its own) */
static int graph_edit_lz(const track_t *t, const page_t *pg)
{
    uint32_t e = trk_eng(t);
    if ((pg->scope == SC_ENGINE && e != ENGI_DRUM && !(FELUCCA_FM4 && e == ENGI_DIGITAL)) || pg->graph == GR_SWARM)
        graph_sound_lz(t);
    else if (pg->id[0] == P_FTYPE)
        graph_filter_lz(t, pg);
    else if (pg->id[0] == P_VOICE || pg->id[0] == P_ALLOC)
        graph_voice_lz(t, pg);
    else if (pg->graph == GR_FOCUS)
        graph_focus_lz(t);
    else
        return 0;
    return 1;
}
