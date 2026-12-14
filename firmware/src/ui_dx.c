/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * JIANT (FELUCCA TONIC): EDIT > SOUND and SOUND 2, a sound of the DRUM-X kit (docs/TONIC-DRUMX.md). */
/* Shown in the EDIT family on a DRUM track (ui.c page_visible). They edit the section's kit
 * (drumx_voice.c dx_kit, saved with the section: project.c FUNA):
 *   SOUND    LANE (the sound: BD .. CB; a key struck on the track picks its lane too), SIDE (patch A or B), PITCH, DECAY
 *   SOUND 2  LANE, NOISE, COLOR, PMOD
 *   SOUND 3  LANE, WAVE (the side's), FILTER, P.ENV or RATIO
 * The values are the side's; the MORPH plays between the two (EDIT 2 MRPH). The panel shows the kit's specimen
 * with the sound's organ singled out (ui_plates.c graph_p_drum: the iris, its node lit). */
static uint8_t dx_ui_seen = 0xFFu;                   /* the last key note followed */
static const char DX_LANE_ABBR[] = "BD\0" "SD\0" "CP\0" "CH\0" "OH\0" "TM\0" "RS\0" "CB";   /* (V10.8.71: packed, str_nth) */

/* a key struck on the track (seq.c key_on: last_note) picks the sound it plays */
static void dx_follow(void)
{
    if (last_note != dx_ui_seen) {
        if (dx_ui_seen != 0xFFu)                     /* (the first look only takes note of it) */
            dx_ui_lane = (uint8_t)drum_note_lane(TSEL,last_note);
        dx_ui_seen = last_note;
    }
}

/* (JIANT 0.6.54) the pages, the whole kit first, then a sound: KIT (EDIT 1), KIT 2 (EDIT 2), KIT 3 (TONE's BP and FEEDBK,
 * IMAGE: dx_kit3_*), X-MOD, FILTER, LEVELS; then SOUND 1..4, KNOB 1 the sound on each:
 *   SOUND LANE SIDE PITCH DECAY                                        SOUND 3  LANE WAVE FILTER P.ENV
 *   SOUND 2  LANE NOISE COLOR PMOD                                      SOUND 4  LANE LEVEL SEND KEY MAP
 *   (LEVELS and STEREO gone: a sound's LEVEL here, IMAGE on FILTER; a sound's DRIVE off the panel, kept) */
static void knob_cap(track_t *t, uint32_t id);      /* (ui_input.c) */
static void dx_lane_turn(int32_t s) { dx_ui_lane = (uint8_t)clamp((int32_t)dx_ui_lane + (s > 0 ? 1 : -1), 0, 7); }
/* SOUND 4's SEND as one value: 0 OFF, then CHORUS, DELAY, REVERB 16 amounts each (1..48) */
static int32_t dx_send_ix(uint32_t sn)
{
    int32_t a = (DXS_AMT(sn) + 1) / 4;
    return DXS_BUS(sn) ? (int32_t)(DXS_BUS(sn) - 1u) * 16 + (a < 1 ? 1 : a > 16 ? 16 : a) : 0;
}
static uint8_t dx_send_of(int32_t ix)
{
    return ix <= 0 ? 0u : (uint8_t)((uint32_t)((ix - 1) / 16 + 1) << 6 | (uint32_t)(((ix - 1) % 16 + 1) * 4 - 1));
}
/* KNOB k (0..3) turned s on a SOUND page or X-MOD */
static __attribute__((noinline)) void dx_knob(const page_t *pg, uint32_t k, int32_t s)
{
    dx_lane_t *L = &dx_kit[dx_ui_lane & 7u];
    uint8_t *v = dx_ui_side ? L->b : L->a;
    uint32_t pn = dx_pagen(pg);
    if (pn == 4u) {                                     /* (JIANT 0.5.1) X-MOD: the kit's, not a sound's */
        static const uint8_t MX[4] = {8, 127, 4, 127};
        int32_t v0 = dx_mot[k & 3u];
        dx_mot[k & 3u] = (uint8_t)clamp(v0 + (MX[k & 3u] > 8 ? accel(EN_K1 + k, s, 127) : (s > 0 ? 1 : -1)), 0, MX[k & 3u]);
        return;
    }
    if (k == 0u) {                                      /* every SOUND page: KNOB 1 the sound */
        dx_lane_turn(s);
        return;
    }
    if (pn == 8u) {                                     /* SOUND 4: LEVEL (was on SOUND), SEND, the kit's KEY MAP.
                                                         * SIDE moved to SOUND so it is the second knob of the first page. */
        if (k == 1u) {
            uint32_t id = P_LN0 + (dx_ui_lane & 7u);
            TSEL->p[id] = (int16_t)clamp(TSEL->p[id] + accel(EN_K2, s, 127), 0, 127);
            knob_cap(TSEL, id);
        } else if (k == 2u)
            dx_snd[dx_ui_lane & 7u] = dx_send_of(clamp(dx_send_ix(dx_snd[dx_ui_lane & 7u]) + (s > 0 ? 1 : -1), 0, 48));
        else
            TSEL->p[P_DKEYMODE] = (int16_t)clamp(TSEL->p[P_DKEYMODE] + (s > 0 ? 1 : -1), 0, 9);
        return;
    }
    if (pn == 1u && k == 1u) {                          /* SOUND: KNOB 2 is SIDE, on every visit, before the side's values */
        dx_ui_side = s > 0;
        return;
    }
    if (pn == 3u) {                                     /* (V10.7.63, the owner: "MODE, PM.TYPE: not understood at all")
                                                         * SOUND 3: WAVE, FILTER (LP BP HP GR, each with SNAP: its noise a
                                                         * click), P.ENV (the pitch envelope's shape) */
        uint32_t m = L->mode, f = ((m >> 2) & 3u) * 2u + ((m >> 4) & 1u);
        int32_t d = s > 0 ? 1 : -1;
        if (k == 1u) {                                  /* WAVE of this side: SINE FM METAL BELL, U1..U6, then F01..F48.
                                                         * A table (or a native different from the other side) is blended by MORPH. */
            uint32_t lane = dx_ui_lane & 7u;
            uint8_t *side = dx_ui_side ? &dx_wvb[lane] : &dx_wva[lane];
            int32_t cur = *side >= 5u ? (int32_t)*side - 1 : dx_fml[lane] ? 9 + (int32_t)dx_fml[lane]
                                                                          : *side ? (int32_t)*side - 1 : (int32_t)(m & 3u);
            int32_t w = clamp(cur + d, 0, 57);
            if (w <= 3) {
                *side = (uint8_t)(w + 1);
                dx_fml[lane] = 0;
                m = (m & ~3u) | (uint32_t)w;
            } else if (w <= 9) {
                *side = (uint8_t)(w + 1);            /* 5..10 = U1..U6 */
                dx_fml[lane] = 0;
            } else {
                *side = 0;                           /* the formula uses the FM loop; the side follows that native */
                dx_fml[lane] = (uint8_t)(w - 9);
                m = (m & ~3u) | DXW_FM;
            }
        }
        else if (k == 2u) {
            f = (uint32_t)clamp((int32_t)f + d, 0, 7);
            m = (m & ~0x1Cu) | (f >> 1) << 2 | (f & 1u) << 4;
        } else if (dx_fml[dx_ui_lane & 7u])            /* (V10.7.75) a formula: KNOB 4 its RATIO */
            dx_frt[dx_ui_lane & 7u] = (uint8_t)((clamp((int32_t)((dx_frt[dx_ui_lane & 7u] + 3u) % 24u) + accel(EN_K4, s, 23), 0, 23) + 21) % 24);
        else m = (m & ~0x60u) | (uint32_t)clamp((int32_t)((m >> 5) & 3u) + d, 0, 3) << 5;
        L->mode = (uint8_t)m;
        return;
    }
    if (pn == 2u && k == 3u && (dx_ui_lane & 7u) == DV_CLAP) {   /* (V10.7.63) the CLAP's: HANDS (BUS's, gone) */
        dx_hands = (uint8_t)clamp((int32_t)dx_hands + (s > 0 ? 1 : -1), 0, 15);
        return;
    }
    if (pn == 2u) {                                     /* (V10.7.63) SOUND 2: NOISE COLOR PMOD (the side's) */
        uint32_t i = k == 1u ? DXP_NOISE : k == 2u ? DXP_COLOR : DXP_PMOD;
        v[i] = (uint8_t)clamp(v[i] + accel(EN_K1 + k, s, 127), 0, 127);
        return;
    }
    /* SOUND: KNOB 3 PITCH, KNOB 4 DECAY (LEVEL moved to SOUND 4 with SIDE). KNOB 2 already returned as SIDE. */
    v[k == 2u ? DXP_PITCH : DXP_DECAY] = (uint8_t)clamp(v[k == 2u ? DXP_PITCH : DXP_DECAY] + accel(EN_K1 + k, s, 127), 0, 127);
}
/* the four cards of a SOUND page or X-MOD */
static void dx_cards(const page_t *pg)
{
    static const char *const BUS[4] = {"OFF", "CHO", "DLY", "REV"};
    const dx_lane_t *L = &dx_kit[dx_ui_lane & 7u];
    const uint8_t *v = dx_ui_side ? L->b : L->a;
    uint32_t pn = dx_pagen(pg);
    char val[12], ln[8];
    dx_follow();
    if (pn == 4u) {                                     /* (JIANT 0.5.1) X-MOD */
        static const char RT[] = "OFF\0" "4BAR\0" "2BAR\0" "1BAR\0" "1/2\0" "1/4\0" "1/8\0" "1/16\0" "1/32";   /* (V10.8.71: packed, str_nth) */
        static const char SH[] = "SINE\0" "TRI\0" "SAW\0" "RAMP\0" "S&H";   /* (V10.8.71: packed, str_nth) */
        gauge_column(0, "RATE", str_nth(RT, (unsigned)(dx_mot[XM_RATE] % 9u)), dx_mot[XM_RATE] ? VAL(0u) : T_DIM, dx_mot[XM_RATE] * 125);
        fmt_int(val, dx_mot[XM_DPTH]);
        gauge_column(1, "DEPTH", val, dx_mot[XM_DPTH] ? VAL(1u) : T_DIM, dx_mot[XM_DPTH] * 1000 / 127);
        hot_gauge_column(2, "SHAPE", str_nth(SH, (unsigned)(dx_mot[XM_SHPE] % 5u)), dx_mot[XM_SHPE] * 250);
        fmt_int(val, dx_mot[XM_RAND]);
        gauge_column(3, "RAND", val, dx_mot[XM_RAND] ? VAL(3u) : T_DIM, dx_mot[XM_RAND] * 1000 / 127);
        return;
    }
    str_cpy(ln, str_nth(DX_LANE_ABBR, (unsigned)(dx_ui_lane & 7u)), sizeof ln);   /* KNOB 1: the sound, and the side, on every SOUND page */
    if (pn != 4u) {
        ln[2] = ' ';
        ln[3] = dx_ui_side ? 'B' : 'A';
        ln[4] = 0;
    }
    hot_gauge_column(0, "SOUND", ln, (int32_t)(dx_ui_lane & 7u) * 1000 / 7);
    if (pn == 8u) {                                     /* SOUND 4: LEVEL SEND KEY MAP (SIDE is on SOUND) */
        uint32_t sn = dx_snd[dx_ui_lane & 7u], km = (uint32_t)TSEL->p[P_DKEYMODE] % 10u;
        int32_t ix = dx_send_ix(sn), lv = TSEL->p[P_LN0 + (dx_ui_lane & 7u)];
        char un[8];
        fmt_int(val, lv * 100 / 127);
        hot_gauge_column(1, "LEVEL", val, lv * 1000 / 127);
        fmt_int(un, ix ? ((ix - 1) % 16 + 1) * 100 / 16 : 0);
        str_cat(un, "%", 2);
        draw_column(2, "SEND", BUS[DXS_BUS(sn)], ix ? un : "", ix ? VAL(2u) : T_DIM, ix * 1000 / 48, ICON_MIX);
        hot_gauge_column(3, "KEY MAP", PN_AT(N_DKEYMODE, km), (int32_t)km * 1000 / 9);
        return;
    }
    if (pn == 3u) {                                     /* SOUND 3: WAVE FILTER P.ENV */
        static const char *const PM[4] = {"DECAY", "LONG", "NOISE", "SINE"}, *const W[4] = {"SINE", "FM", "METAL", "BELL"},
                                 *const F[4] = {"LP", "BP", "HP", "GUIRO"};
        uint32_t m = L->mode, f = (m >> 2) & 3u;
        {   /* this side: a native, "U3", or "F07" */
            uint32_t lane = dx_ui_lane & 7u, fm = dx_fml[lane];
            uint8_t sid = dx_ui_side ? dx_wvb[lane] : dx_wva[lane];
            char wb[4];
            const char *nm = W[m & 3u];
            int32_t g = (int32_t)(m & 3u) * 1000 / 57;
            if (sid >= 5u) {
                wb[0] = 'U'; wb[1] = (char)('1' + sid - 5u); wb[2] = 0;
                nm = wb; g = (int32_t)(sid - 1u) * 1000 / 57;
            } else if (fm) {
                wb[0] = 'F'; wb[1] = (char)('0' + fm / 10u); wb[2] = (char)('0' + fm % 10u); wb[3] = 0;
                nm = wb; g = (int32_t)(9u + fm) * 1000 / 57;
            } else if (sid) {
                nm = W[sid - 1u]; g = (int32_t)(sid - 1u) * 1000 / 57;
            }
            hot_gauge_column(1, "WAVE", nm, g);
        }
        draw_column(2, "FILTER", F[f], (m >> 4) & 1u ? "SHORT" : "", VAL(2u), (int32_t)(f * 2u + ((m >> 4) & 1u)) * 1000 / 7, ICON_TONE);
        if (dx_fml[dx_ui_lane & 7u])                    /* (V10.7.75) a formula: its RATIO */
        {   /* "2.76": the ratio, two decimals at most */
            uint32_t ix = (dx_frt[dx_ui_lane & 7u] + 3u) % 24u, r = (DX_FRT[ix] * 100u + 2048u) >> 12;
            fmt_int(val, (int32_t)(r / 100u));
            if (r % 100u) { uint32_t l = str_len(val); val[l] = '.'; val[l + 1] = (char)('0' + r / 10u % 10u); val[l + 2] = (char)('0' + r % 10u); val[l + 3 - !(r % 10u)] = 0; }
            hot_gauge_column(3, "RATIO", val, (int32_t)ix * 1000 / 23);
        }
        else hot_gauge_column(3, "P.ENV", PM[(m >> 5) & 3u], (int32_t)((m >> 5) & 3u) * 333);
        return;
    }
    if (pn == 2u) {                                     /* SOUND 2: NOISE COLOR PMOD */
        fmt_int(val, v[DXP_NOISE]);
        hot_gauge_column(1, "NOISE", val, v[DXP_NOISE] * 1000 / 127);
        fmt_int(val, v[DXP_COLOR]);
        hot_gauge_column(2, dx_fml[dx_ui_lane & 7u] ? "MOD AMT" : "COLOR", val, v[DXP_COLOR] * 1000 / 127);   /* (V10.7.75) */
        if ((dx_ui_lane & 7u) == DV_CLAP) {             /* (V10.7.63) the CLAP's HANDS */
            fmt_int(val, (int32_t)dx_hands);
            gauge_column(3, "HANDS", dx_hands ? val : "OFF", dx_hands ? VAL(3u) : T_DIM, (int32_t)dx_hands * 1000 / 15);
            return;
        }
        fmt_int(val, v[DXP_PMOD]);
        hot_gauge_column(3, ((L->mode >> 2) & 3u) == DXF_GR ? "SCRAPE" : "PMOD", val, v[DXP_PMOD] * 1000 / 127);   /* (V10.7.8: GR's) */
        return;
    }
    hot_gauge_column(1, "SIDE", dx_ui_side ? "B" : "A", dx_ui_side ? 1000 : 0);
    fmt_int(val, v[DXP_PITCH]);                         /* SOUND: SIDE PITCH DECAY */
    hot_gauge_column(2, "PITCH", val, v[DXP_PITCH] * 1000 / 127);
    fmt_int(val, v[DXP_DECAY]);
    hot_gauge_column(3, "DECAY", val, v[DXP_DECAY] * 1000 / 127);
}
/* what the cards and the panel show changed */
static uint32_t dx_sig(void)
{
    const dx_lane_t *L = &dx_kit[dx_ui_lane & 7u];
    uint32_t h = (uint32_t)dx_ui_lane * 31u + dx_ui_side * 977u + L->mode * 131u + (uint32_t)TSEL->p[P_LN0 + (dx_ui_lane & 7u)] * 7919u, i;
    h ^= (uint32_t)dx_fml[dx_ui_lane & 7u] << 16 ^ (uint32_t)dx_frt[dx_ui_lane & 7u] << 8;
    h ^= (uint32_t)dx_wva[dx_ui_lane & 7u] * 19u ^ (uint32_t)dx_wvb[dx_ui_lane & 7u] * 23u;
    h ^= (uint32_t)dx_mot[0] << 24 ^ (uint32_t)dx_mot[1] << 16 ^ (uint32_t)dx_mot[2] << 8 ^ dx_mot[3];   /* (X-MOD) */
    h = (h ^ (uint32_t)TSEL->p[P_DKEYMODE] << 24 ^ dx_tone ^ (uint32_t)dx_hands << 8 ^ (uint32_t)dx_glue << 12) * 2654435761u;   /* (TONE, HANDS, GLUE) */
    for (i = 0; i < DV_NLANE; i++)                      /* (0.6.48) the SENDs, (0.6.49) the LAYERs */
        h = (h ^ dx_snd[i] ^ (uint32_t)dx_lay[i] << 8) * 16777619u;
    for (i = 0; i < DXP_N; i++)
        h = (h ^ (uint32_t)L->a[i] << 8 ^ L->b[i]) * 16777619u;
    return h;
}



/* (V10.6z6) EDIT > SWARM, SWARM 2 on a SWARM track (eng_input.c sw_sv): KNOB 1 SIDE (FAR / NEAR, as SOUND's A / B), then
 * the side's values: RATE MOVE TONE, NOISE MOD; SWARM 2's KNOB 4 NOW, where the morph is (0 FAR .. 128 NEAR), named by
 * what gives it (PROX, AIR, SELF: none). In the Bluetooth segment (its pages are a SWARM track's; without the segment
 * they show nothing and turn nothing) */
static uint8_t sw_ui_side;
static BTAPP_FN void sw_ui_knob_bt(const page_t *pg, uint32_t k, int32_t s)
{
    uint32_t q = pg->title[5] == ' ' ? 3u : 0u;
    if (k == 0u)
        sw_ui_side = s > 0;
    else if (k + q - 1u == SWS_N)                       /* (SWARM 2's KNOB 4: WAVE, 0 the sine) */
        TSEL->p[P_MORPH] = (int16_t)clamp(TSEL->p[P_MORPH] + (s > 0) - (s < 0), 0, 8);
    else if (k + q - 1u < SWS_N)
        sw_sv_put(TSEL, sw_ui_side, k + q - 1u, sw_sv(TSEL, sw_ui_side, k + q - 1u) + accel(EN_K1 + k, s, 127));
}
static BTAPP_FN void sw_ui_cards_bt(const page_t *pg)
{
    static const char LB[] = "RATE\0" "MOVE\0" "TONE\0" "NOISE\0" "MOD\0" "WAVE";   /* (V10.8.71: packed, str_nth) */
    uint32_t q = pg->title[5] == ' ' ? 3u : 0u, c, i;
    char val[8];
    hot_gauge_column(0, "SIDE", sw_ui_side ? "NEAR" : "FAR", sw_ui_side ? 1000 : 0);
    for (c = 1; c < 4u; c++) {                          /* (RATE as the note, 1/1 .. 1/32; NOW the morph, by its source) */
        int32_t v = (i = c + q - 1u) < SWS_N ? sw_sv(TSEL, sw_ui_side, i) : TSEL->p[P_MORPH] * 15;
        val[0] = '1', val[1] = '/';
        fmt_int(val + (i ? 0 : 2), i == SWS_N ? v / 15 : i ? v : 1 << ((uint32_t)v * 6u >> 7));
        hot_gauge_column(c, str_nth(LB, (unsigned)(i)), val, v * 1000 / 128);
    }
}
static void sw_ui_knob(const page_t *pg, uint32_t k, int32_t s) { if (bt_hw_seg()) sw_ui_knob_bt(pg, k, s); }
