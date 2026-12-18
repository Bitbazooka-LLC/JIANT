/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (0.8.5) the lens panels of ENV, LFO . MOD, SCL . ARP and GLO (ui_lens.c), as the approved mock-up's; included by
 * ui_graph.c after ui_lzedit.c (ed_cap, ed_chip). The canvas is the lens's panel (240 x 140, x 4..236).
 *   ENV  ENV keeps graph_adsr (V10.8.16: its layers; TRACKS gone) / the DEST columns; STAGE: the envelope with the
 *        stage picked shaded, the stage's own curve large under it, its time */
/* track t's envelope in the box (x, y, w, h): attack straight, decay and release as three bends, sustain flat */
static void env_mini(const track_t *t, int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, int32_t th)
{
    int32_t a = 2 + t->p[P_ATK] * (w / 4) / 127, d = 3 + t->p[P_DEC] * (w / 4) / 127, r = 3 + t->p[P_REL] * (w / 4) / 127;
    int32_t s = t->p[P_SUS] * h / 127, b = y + h, x1 = x + a, x3 = x + w - r, k, px = x1, py = y;
    cv_line_t(x, b, x1, y, c, th);
    for (k = 1; k <= 4; k++) {                          /* (1/2, 3/4, 7/8, 15/16 of the way) */
        int32_t xx = x1 + d * k / 4, yy = b - s - (h - s) / (1 << k);
        cv_line_t(px, py, xx, yy, c, th);
        px = xx;
        py = yy;
    }
    cv_line_t(px, py, x3, b - s, c, th);
    px = x3;
    py = b - s;
    for (k = 1; k <= 4; k++) {
        int32_t xx = x3 + r * k / 4, yy = b - (k == 4 ? 0 : s / (1 << k));
        cv_line_t(px, py, xx, yy, c, th);
        px = xx;
        py = yy;
    }
}
/* the lens's panel for ENV's page pg (1), else 0 (its own) */
static int graph_env_lz(const track_t *t, const page_t *pg)
{
    (void)t; (void)pg;                                  /* (V10.8.35: STAGE, its only one, gone) */
    return 0;
}

/* LFO . MOD  MOD: the matrix as a net, the sources down the left (those a slot reads lit), a curve from each slot's
 *            source to its box D1..D4 on the right (DEST, AMT as a bar), the slot KNOB 1 picked framed, a pulse
 *            running along its curve; LFO: graph_lfo under "RATE . WAVE"; LFO DEST: the LFO small on the left, the four
 *            amounts as rows, each lit by what it sends now; MSEQ, MSEQ 2: graph_mseq under its caption */
static void graph_mod_net(const track_t *t)
{
    uint32_t k;
    for (k = 0; k < NMSLOT; k++) {
        const int16_t *p = &t->p[P_M1SRC + 3u * k];
        int32_t y = 4 + (int32_t)k * 33, on = p[0] && p[1], sel = k == mod_ui_slot, sy = y + 11, w;
        uint16_t bg = sel ? T_TINT : T_RAISE, lc = sel ? T_THEME : on ? T_MID : T_DIM;
        char b[16];
        const char *u = "";
        cv_text(6, sy - AF_X_CAP_Y, &AF_X, PN_AT(N_MSRC, clamp(p[0], 0, MS_N - 1)), on ? T_TEXT : T_DIM);
        if (on) {
            cv_rect(58, sy, 100, 1, lc);
            if (sel && !ANIM_OFF())
                og_node((58 + (int32_t)(anim_fr * 3u % 100u)) * 16, sy * 16, 2, T_TEXT);
        } else
            cv_text(124, y + 9 - AF_X_CAP_Y, &AF_X, "----", T_DIM);
        cv_rrect(160, y, 72, 26, 10, bg, cv_bg);        /* (V10.8.94, JIANT BIO: round, the pick ringed) */
        if (sel)
            cv_ring(160, y, 72, 26, 10, T_THEME);
        b[0] = 'D'; b[1] = (char)('1' + k); b[2] = ' '; b[3] = 0;
        str_cpy(b + 3, on ? mod_dst_name(t, p[1]) : "OFF", 13);
        cv_clip_text(165, y + 5 - AF_X_CAP_Y, &AF_X, b, on ? T_TEXT : T_DIM, bg, 64);
        param_format(&TP[P_M1AMT], p[2], b, &u);
        w = p[2] * 30 / 128;
        cv_rrect(166, y + 17, 60, 2, 1, T_LINE, bg);
        if (on && w)
            cv_rrect(w < 0 ? 196 + w : 196, y + 16, w < 0 ? -w : w, 4, 2, p[2] < 0 ? T_ACCENT : T_THEME, bg);
    }
}
static void lfo_cap(const track_t *t, int32_t x, int32_t y, int mode)   /* "1.18Hz . SIN" (mode: ". FREE" / ". TRIG") */
{
    const char *u = "";
    char b[32], w[12];
    param_format(&TP[P_LRATE], t->p[P_LRATE], b, &u);
    str_cat(b, u, 32 - str_len(b));
    str_cat(b, " \xB7 ", 32 - str_len(b));
    param_format(&TP[P_LWAVE], t->p[P_LWAVE], w, &u);
    str_cat(b, w, 32 - str_len(b));
    if (UI_VISUAL_ACTIVE)                                         /* (the visual page: RATE WAVE MODE on top already) */
        return;
    if (mode)                                           /* (0.9.18) LFO, LFO 2: MODE too (LFO DEST: no room) */
        str_cat(b, t->p[P_LPHASE] < 0 ? " \xB7 FREE" : " \xB7 TRIG", 32 - str_len(b));
    ed_cap(x, y, b, T_TEXT);
}
static __attribute__((noinline)) void graph_lfodest(const track_t *t, const page_t *pg)
{
    int32_t x, py = 0, src = mulq15(t->lfo_val, t->lfo_fade), k;
    uint32_t span = 0xFFFFFFFFu / 40u, ph = t->lfo_ph - 20u * span;
    lfo_cap(t, 10, 6, 0);
    cv_rect(10, 70, 80, 1, T_RAISE);
    for (x = 0; x < 80; x++) {                          /* (two cycles, the phase now a third in) */
        int32_t y = 70 - lfo_wave((track_t *)t, ph + (uint32_t)x * span) * 44 / 32768;
        if (x)
            cv_line_t(10 + x - 1, py, 10 + x, y, T_THEME, 2);
        py = y;
    }
    cv_rect(30, 22, 1, 96, T_MID);
    og_node(30 * 16, (70 - src * 44 / 32768) * 16, 3, T_TEXT);
    for (k = 0; k < 4; k++) {                           /* the amounts, lit by the LFO now */
        int16_t *vp;
        const param_desc_t *d = page_desc(pg, (uint32_t)k, &vp);
        int32_t y = 8 + k * 32, w = *vp * 46 / 100, live = w * src / 32767;
        const char *u = "";
        char b[16];
        if (!d)
            continue;
        ed_cap(105, y + 4, d->label, T_MID);            /* (V10.8.94: no row box; a pill from the middle) */
        param_format(d, *vp, b, &u);
        str_cat(b, u, 16 - str_len(b));
        cv_text_r(228, y + 4 - AF_X_CAP_Y, &AF_X, b, T_TEXT, cv_bg);
        cv_rrect(106, y + 16, 120, 6, 3, T_RAISE, cv_bg);
        if (w)
            cv_rrect(w < 0 ? 166 + w : 166, y + 16, (w < 0 ? -w : w) + 1, 6, 3, ux_mix(T_RAISE, T_THEME, 45), T_RAISE);
        if (live)
            cv_rrect(live < 0 ? 166 + live : 166, y + 16, (live < 0 ? -live : live) + 1, 6, 3, heat_col(110 + (live < 0 ? -live : live) * 3), T_RAISE);
    }
}
static void mseq_cap(const track_t *t, const page_t *pg)
{
    const char *u = "";
    char b[24];
    if (pg->id[0] == P_MSDIV) {                         /* MSEQ 2: "DIV 1/16" */
        str_cpy(b, "DIV ", 24);
        param_format(&TP[P_MSDIV], t->p[P_MSDIV], b + 4, &u);
        ed_cap(10, 6, b, T_ACCENT);
    } else
        ed_cap(10, 6, "MOD SRC: STEP", T_TEXT);
    str_cpy(b, "LEN ", 24);
    fmt_int(b + 4, t->p[P_MSLEN]);
    cv_text_r(228, 6 - AF_X_CAP_Y, &AF_X, b, T_DIM, T_SURF);
}
/* the lens's panel for LFO . MOD's page pg (1), else 0 (its own) */
static int graph_mod_lz(const track_t *t, const page_t *pg)
{
    if (pg->graph == GR_MOD)
        graph_mod_net(t);
    else if (pg->graph == GR_LFO) {
        lfo_cap(t, 10, 6, 1);
        cv_oy_set(GOY + 12);
        graph_lfo(t, T_THEME);
    } else if (pg->id[0] == P_LD_PIT)
        graph_lfodest(t, pg);
    else if (pg->graph == GR_MSEQ || pg->id[0] == P_MSDIV) {
        mseq_cap(t, pg);
        cv_oy_set(GOY + 12);
        graph_mseq(t, T_THEME);
    } else
        return 0;
    return 1;
}

/* SCL . ARP  KEY: the twelve notes round a circle (C on top), the scale's lit and joined, ROOT in the accent, its name
 *            and the scale's in the middle; the scale on a keyboard under it. CHORD: the
 *            chord each degree of the key plays now (chord_build, as a key would), I..VII. ARP / MOD: "MODE . RATE .
 *            OCT" and the pattern it plays over a triad (OFF: "ARP OFF"; V10.8.98: graph_arp) */
/* (V10.6i) a note's colour: each of the twelve its own heat, C coldest .. B hottest (the user's pick B: the same note
 * the same colour on KEY, CHORD, ARP, SCENE); other palettes their theme */
static uint16_t note_col(uint32_t n)
{
    return heat_col(40 + (int32_t)(n % 12u) * 200 / 11);
}
/* (V10.8.19, the owner: "big, clear, the notes it uses") KEY: "D MAJOR" large (the scale's whole name, AF_L, else M,
 * else its short one); the scale's notes as chips in their colours from ROOT (ROOT framed); an octave of keys, those
 * lit, each its degree (1 ..) on it */
static const char SCL_LONG[16][15] BTAPP_RO = {   /* (V10.8.59: in the Bluetooth segment, room) */"CHROMATIC", "MAJOR", "MINOR", "DORIAN", "MIXOLYDIAN", "PENTATONIC", "MINOR PENTA",
                                       "HARMONIC MIN", "PHRYGIAN", "LYDIAN", "LOCRIAN", "MELODIC MIN", "BLUES", "WHOLE TONE",
                                       "DIM HALF-WHOLE", "DIM WHOLE-HALF"};
static __attribute__((noinline)) void graph_key(const track_t *t, const page_t *pg)
{
    uint32_t mask = scale_mask(t) & 0xFFFu, rt = (uint32_t)clamp(t->p[P_ROOT], 0, 11), i, n = 0, dg[12];
    const aafont_t *f = &AF_L;
    const char *u = "";
    char b[32];
    (void)pg;
    str_cpy(b, NOTE_NM(rt), 4);
    str_cat(b, " ", 2);
    if (bt_hw_seg()) str_cat(b, SCL_LONG[(uint32_t)t->p[P_SCALE] % NELEM(SCL_LONG)], 30 - str_len(b));
    if (text_w(f, b) > 228) f = &AF_M;
    if (text_w(f, b) > 228 || !bt_hw_seg()) {           /* (too long, or the segment missing: the short name) */ b[str_len(NOTE_NM(rt)) + 1u] = 0; param_format(&TP[P_SCALE], t->p[P_SCALE], b + str_len(b), &u); }
    cv_text(6, 4 - (f == &AF_L ? AF_L_CAP_Y : AF_M_CAP_Y), f, b, T_TEXT);
    for (i = 0; i < 12u; i++)                           /* dg[note]: its degree (1 ..), 0 not in the scale */
        dg[(rt + i) % 12u] = mask >> i & 1u ? ++n : 0u;
    for (i = 0; i < 12u; i++)                           /* the chips, from ROOT */
        if (mask >> i & 1u) {
            uint32_t nt = (rt + i) % 12u, k = dg[nt] - 1u;
            int32_t w = 228 / (int32_t)n, x = 6 + (int32_t)k * w;
            cv_rrect(x, 34, w - 2, 24, 6, note_col(nt), cv_bg);   /* (V10.8.94: round) */
            cv_text_in(x, 34 + (n > 9u ? CAP_IN(X, 24) : CAP_IN(M, 24)), w - 2, n > 9u ? &AF_X : &AF_M, NOTE_NM(nt), T_INK, note_col(nt));
            if (!i) cv_ring(x - 1, 33, w, 26, 7, T_TEXT);   /* (V10.8.95: round, as the chip) */
        }
    {   /* an octave of keys from C, the scale's lit, each its degree (ui_gx.c gx_keys); ROOT's its degree 1 */
        uint16_t col[12];
        const char *lab[12];
        char dn[12][3];
        for (i = 0; i < 12u; i++) {
            col[i] = dg[i] ? note_col(i) : (0x54Au >> i & 1u) ? 0u : 0xCE59u;
            fmt_int(dn[i], (int32_t)dg[i]);
            lab[i] = dg[i] ? dn[i] : 0;
        }
        gx_keys(8, 66, 1u, 32, 68, col, lab);
    }
}
/* (V10.8.19, JIANT BYTE's CHORD redesign (GPL, as BYTE has it), the owner's pick) a chord's name from its notes (pn[0]
 * the root): "D MIN ADD9" (V10.8.59: the short form gone; the degrees' tags name their triads, chord_nm) */
static void chord_label(const uint8_t *pn, uint32_t n, char *o)
{
    static const char LQ[12][10] = {" DIM7", " HALF-DIM", " DIM", " AUG", " SUS4", " SUS2", " MIN7", " MIN MAJ7", " MIN", " MAJ7",
                                    " 7", " MAJ"};
    uint32_t m = 0, k, q;
    int mi, dim, aug, s4, s2, b7, M7, six, nine, d7;
    for (k = 1; k < n && k < 8u; k++) m |= 1u << (((uint32_t)pn[k] + 120u - pn[0]) % 12u);
    mi = (m >> 3 & 1) && !(m >> 4 & 1); dim = mi && (m >> 6 & 1) && !(m >> 7 & 1); aug = (m >> 4 & 1) && (m >> 8 & 1) && !(m >> 7 & 1);
    s4 = !(m >> 3 & 1) && !(m >> 4 & 1) && (m >> 5 & 1); s2 = !(m >> 3 & 1) && !(m >> 4 & 1) && !s4 && (m >> 2 & 1);
    b7 = m >> 10 & 1; M7 = m >> 11 & 1; six = (m >> 9 & 1) && !dim; nine = (m >> 2 & 1) && !s2; d7 = dim && (m >> 9 & 1);
    q = dim ? (d7 ? 0u : b7 ? 1u : 2u) : aug ? 3u : s4 ? 4u : s2 ? 5u : mi ? (b7 ? 6u : M7 ? 7u : 8u) : M7 ? 9u : b7 ? 10u : 11u;
    str_cpy(o, NOTE_NM(pn[0] % 12u), 24);
    str_cat(o, LQ[q], 24);
    if (six && !d7) str_cat(o, " 6", 24);
    if (nine) str_cat(o, b7 || M7 ? " 9" : " ADD9", 24);
}
/* CHORD: the last key's chord named large (yellow while it sounds, else the track's colour), TYPE . VOICING under it; two
 * octaves of keys, the chord's notes lit (its root the track's colour) and each its interval; the seven degrees as tags,
 * each its chord's short name, the one of the last key yellow */
static __attribute__((noinline)) void graph_chord(const track_t *t)
{
    uint32_t mask = scale_mask(t), c = 0, i, d, rt = (uint32_t)clamp(t->p[P_ROOT], 0, 11);
    uint16_t tc = TRK_COL[trk_slot(t)];
    uint32_t key = last_note, kd, pd = 99u, snd = 0, k, n;
    uint8_t deg[12], pn[8];
    char nm[24];
    for (i = 0; i < 12u; i++)
        if (mask >> i & 1u && c < 7u)
            deg[c++] = (uint8_t)i;
    /* (V10.8.59) TYPE . VOICING no longer repeated under the name: the page's cards say them */
    kd = (key + 12u - rt) % 12u;
    for (k = 0; k < NVOICE; k++) snd |= t->v[k].active && t->v[k].gate;
    for (d = 0; d < c; d++) if (deg[d] == kd) pd = d;
    n = t->p[P_CHRD] ? chord_peek(t, key, pn) : 0u;
    if (n == 1u) {                                      /* (V10.8.20) CHORD on, one note sounds: say why (a kit, not POLY) */
        str_cpy(nm, drum_track(t) ? "DRUM TRACK" : "NOT POLY", sizeof nm);
        n = 0;
    } else if (t->p[P_CHRD]) {
        chord_label(pn, n, nm);
        if ((t->p[P_CHRD] <= 5 || t->p[P_CHRD] >= 12) && str_len(nm) + 7u < sizeof nm)   /* (V10.9.29, a user asked for
                                                         * diatonic chords: TRIAD 7TH ADD9 SUS2 SUS4 and the SETS are
                                                         * already the key's own on each degree; said so) */
            str_cat(nm, " IN KEY", sizeof nm);
    } else str_cpy(nm, "CHORD OFF", sizeof nm);
    cv_text(10, 4 - AF_L_CAP_Y + 1, text_w(&AF_L, nm) <= 220 ? &AF_L : &AF_M, nm, snd ? HUD_YE : t->p[P_CHRD] ? tc : T_DIM);
    {   /* the keys: two octaves from the C under its lowest note (ui_gx.c gx_keys), each note its interval */
        static const char IV[12][3] = {"R", "-9", "9", "-3", "3", "4", "-5", "5", "#5", "6", "-7", "7"};
        uint32_t lo = n ? pn[0] : key, base = lo / 12u * 12u, r;
        uint16_t col[24] = {0};
        const char *lab[24] = {0};
        for (k = 0; k < n && k < 8u; k++) {
            for (r = (uint32_t)pn[k] - base; r >= 24u; r -= 12u) ;
            col[r] = k ? (snd ? HUD_YE : T_TEXT) : tc;
            lab[r] = k ? IV[((uint32_t)pn[k] + 120u - pn[0]) % 12u] : "R";
        }
        gx_keys(8, 40, 2u, 16, 52, col, lab);
    }
    for (d = 0; d < c; d++) {                           /* the degrees: numeral tag, its triad (chord_nm; a mode of seven) */
        int32_t x = 8 + (int32_t)d * 32, tw = text_w(&AF_X, RN7[d]) + 4;
        uint32_t on = d == pd;
        uint16_t bg = on ? HUD_YE : d == 0u ? tc : HUD_BL;
        char sn[6];
        cv_rrect(x, 100, tw, 11, 5, bg, cv_bg);         /* (V10.8.94: a pill) */
        cv_text_on(x + 2, 101 - AF_X_CAP_Y, &AF_X, RN7[d], on || d == 0u ? 0x0000u : T_TEXT, bg);
        if (c == 7u) { chord_nm(sn, deg, d, rt); cv_text(x, 116 - AF_X_CAP_Y, &AF_X, sn, on ? HUD_YE : T_TEXT); }
    }
}
/* (V10.8.98) the ARP's picture: 16 steps of its own core over a C triad as it would play them (the rhythm's rests a tick,
 * an accent taller, its OCT, GATE and SWING; MOD's amount a mark over each hit), MODE RATE OCT and E(HITS, STEPS) above */
static void graph_arp(const track_t *t)
{
    static const uint8_t TRI[3] = {60, 64, 67};
    const char *u = "";
    char b[40], v[12];
    arpc_par_t pr;
    arpc_st_t st;
    arpc_ev_t ev;
    uint32_t i, k;
    arp_par(t, &pr);
    str_cpy(b, AV_MN[(uint32_t)t->p[P_AMODE] % 27u], 40);
    str_cat(b, " \xB7 ", 40 - str_len(b));
    param_format(&TP[P_ARATE], t->p[P_ARATE], v, &u);
    str_cat(b, v, 40 - str_len(b));
    str_cat(b, " \xB7 OCT ", 40 - str_len(b));
    str_cat(b, AV_ON[pr.oct < 2u ? 0u : pr.oct - 1u + 3u * (pr.odir % 3u)], 40 - str_len(b));
    ed_cap(10, 6, b, T_TEXT);
    if (pr.hits && pr.hits < pr.steps) {
        str_cpy(b, "E(", 8); fmt_cat(b, pr.hits); str_cat(b, ",", 8); fmt_cat(b, pr.steps); str_cat(b, ")", 8);
        cv_text_r(228, 6 - AF_X_CAP_Y, &AF_X, b, T_DIM, T_SURF);
    }
    if (!pr.mode || t->p[P_AMODE] == AM_TRNS) {
        cv_text_in(4, 56 - AF_M_CAP_Y, 232, &AF_M, "ARP OFF", T_MID, T_SURF);
        return;
    }
    arpc_start(&st, &pr, 1);
    for (i = 0; i < 16u; i++) {
        int32_t x = 10 + (int32_t)i * 14 + (i & 1u ? (t->p[P_ASWING] & 127) * 6 / 127 : 0), w, y = 0;
        if (!arpc_step(&st, &pr, TRI, 3u, 100u, &ev)) {
            cv_rect(x, 121, 4, 2, T_RAISE);             /* (a rest) */
            continue;
        }
        w = 2 + ev.gate * 10 / 127;
        for (k = 0; k < ev.n; k++) {
            int32_t semi = (int32_t)ev.note[k] - 60;
            y = clamp(100 - semi * 3 / 2, 18, 118);
            cv_rect(x, y, w, ev.acc ? 6 : 4, note_col((uint32_t)(clamp(t->p[P_ROOT], 0, 11) + semi + 120)));
        }
        if (pr.dest && ev.mod)                          /* (MOD: how much, over the hit) */
            cv_rect(x, y - 3 - (ev.mod < 0 ? -ev.mod : ev.mod) / 16, 2, 1 + (ev.mod < 0 ? -ev.mod : ev.mod) / 16, T_ACCENT);
    }
    cv_rect(10, 124, 220, 1, T_RAISE);
}
/* the lens's panel for SCL . ARP's page pg (1), else 0 */
static int graph_key_lz(const track_t *t, const page_t *pg)
{
    if (pg->graph == GR_SCALE)
        graph_key(t, pg);
    else if (pg->id[0] == P_CHRD)
        graph_chord(t);
    else if (pg->fam == FAM_ARP)
        graph_arp(t);
    else
        return 0;
    return 1;
}

/* GLO  MIX: the six strips (draw_tracks, track_col6; SENDS: the three sends as cells); GLOBAL the scope;
 *      SYSTEM: the tracks that play as chips, LOAD's three settings (the one set lit), MIDI's route, (V10.7.63) the output's scope
 *      and the CPU in % */
static void scope_at(int32_t x0, int32_t pw, int32_t cy, int32_t a, uint16_t c);   /* (ui_graph.c) */
static __attribute__((noinline)) void graph_system(void)
{
    static const char *const LD[3] = {"ECO", "LITE", "FULL"};
    uint32_t c, k, ld = 3;
    const char *u = "";
    char b[24];
    int16_t *vp;
    const param_desc_t *dl = page_desc(cur_page(), 1, &vp);   /* (LOAD, as its card names it) */
    if (dl) {
        param_format(dl, *vp, b, &u);
        for (k = 0; k < 3u; k++)
            if (str_eq(b, LD[k]))
                ld = k;
    }
    for (c = 0; c < NTRK; c++) {
        char n[3] = {'T', (char)('1' + c), 0};
        uint16_t bg = c < trk_live ? T_THEME : T_RAISE;
        cv_rrect(8 + (int32_t)c * 22, 8, 20, 16, 8, bg, cv_bg);   /* (V10.8.94: pills) */
        cv_text_in(8 + (int32_t)c * 22, 12 - AF_X_CAP_Y, 20, &AF_X, n, c < trk_live ? T_INK : T_DIM, bg);
    }
    fmt_int(b, (int32_t)trk_live);
    str_cat(b, " TRACKS PLAY", 24 - str_len(b));
    ed_cap(144, 13, b, T_TEXT);
    for (k = 0; k < 3u; k++) {
        uint16_t bg = k == ld ? T_THEME : T_RAISE;
        cv_rrect(8 + (int32_t)k * 40, 34, 38, 14, 7, bg, cv_bg);
        cv_text_in(8 + (int32_t)k * 40, 38 - AF_X_CAP_Y, 38, &AF_X, LD[k], k == ld ? T_INK : T_MID, bg);
    }
    param_format(&GP[G_ROUTE], song.g[G_ROUTE], b + 5, &u);
    b[0] = 'M'; b[1] = 'I'; b[2] = 'D'; b[3] = 'I'; b[4] = ' ';
    ed_cap(134, 38, b, T_DIM);
    scope_at(8, 224, 96, 28, T_THEME);                  /* (V10.7.63, the owner: an animation that said little: the
                                                         * output's scope, the CPU's number at its right) */
    str_cpy(b, "CPU ", 24);
    fmt_int(b + 4, (int32_t)(song.cpu_q8 * 100u / 256u));
    str_cat(b, "%", 2);
    cv_text_r(230, 62 - AF_X_CAP_Y, &AF_X, b, T_TEXT, T_SURF);
}

