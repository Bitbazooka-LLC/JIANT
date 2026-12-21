/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (beta36, the owner: "el dado ... siempre usa los mismos presets ... deberia cambiar los sonidos, para que realmente
 * sean cosas diferentes. Un randomizador") the sound randomizer: EDIT + SELECT (ui_input.c sound_dice_of) and HOME's
 * OCT+ IDEAS (ui_euclid.c eu_dice). Not a factory preset nudged: a sound built anew by the part's role, within what
 * works for it. A factory preset of the role first (its movement, its voice), then everything a sound is made of:
 *   SAMPLER  the slot (BASS: the bass, the keys, the lead an octave or two down; PAD: the pad, the air, the keys, the
 *            bell; LEAD: the lead, the bell, the keys, the FX, the loop cut in slices), MODE, the region, TUNE by
 *            octaves only (the slots are tuned to their root: the key kept), TONE, now and then FEEDBK, DESTROY,
 *            STRETCH, SHIFT (an octave), CONTRAST; SPREAD and XFADE; the envelope by role (ONE and REV: REL 127, the
 *            whole sample)
 *   GRAIN    a preset with a slot of its own (not LIVE or the mix), then its slot by role, POS SIZE DENSITY SPRAY
 *            SPREAD, now and then DETUNE and REVERSE
 *   DRUM-S   a preset, KIT A or B, TUNE a little, LENGTH, TONE, now and then MORPH (TO the other kit or any slot, its
 *            BLEND) and FEEDBK; and each sound of the kit its own (EDIT > SOUND): TUNE DECAY LEVEL PAN, a few another
 *            slot
 * The sends by role; the rest of the part (level, steps, LFO) as it was. UNDO (OCT-, the dialog's CANCEL) brings it back */
enum { SR_BASS, SR_PAD, SR_LEAD };
static int32_t sr_rr(int32_t lo, int32_t hi) { return hi <= lo ? lo : lo + (int32_t)(rng() % (uint32_t)(hi - lo + 1)); }
static int sr_ch(uint32_t pct) { return rng() % 100u < pct; }
static void sr_x(track_t *t, uint32_t k, int32_t v) { t->p[EAR_X[k % EAR_NX]] = (int16_t)v; }

/* the part's role: its sound's type (the preset it came from), else its place among the melodic parts */
static __attribute__((noinline)) uint32_t snd_role_of(const track_t *t)
{
    const engine_t *e = trk_engp(t);
    uint32_t tag = e->npresets && t->preset < e->npresets ? PR_TAG(&e->presets[t->preset]) : PT_NONE, k, n = 0;
    if (tag == PT_BASS) return SR_BASS;
    if (tag == PT_PAD || tag == PT_KEYS || tag == PT_VOX) return SR_PAD;
    if (tag && tag != PT_DRUM) return SR_LEAD;
    for (k = 0; k < NTRK && &trk[k] != t; k++)
        n += !drum_track(&trk[k]);
    return n == 0u ? SR_BASS : n == 1u ? SR_PAD : SR_LEAD;
}
static int sr_tag_fits(uint32_t tag, uint32_t role)
{
    if (role == SR_BASS) return tag == PT_BASS;
    if (role == SR_PAD) return tag == PT_PAD || tag == PT_KEYS || tag == PT_VOX;
    return tag != PT_BASS && tag != PT_PAD;
}
static void sr_env(track_t *t, uint32_t role, int whole)
{
    if (role == SR_BASS) {
        t->p[P_ATK] = (int16_t)sr_rr(0, 4); t->p[P_DEC] = (int16_t)sr_rr(40, 80);
        t->p[P_SUS] = (int16_t)sr_rr(90, 127); t->p[P_REL] = (int16_t)sr_rr(10, 30);
    } else if (role == SR_PAD) {
        t->p[P_ATK] = (int16_t)sr_rr(15, 80); t->p[P_DEC] = (int16_t)sr_rr(50, 90);
        t->p[P_SUS] = (int16_t)sr_rr(100, 127); t->p[P_REL] = (int16_t)sr_rr(50, 110);
    } else {
        t->p[P_ATK] = (int16_t)(sr_ch(70) ? sr_rr(0, 6) : sr_rr(10, 40)); t->p[P_DEC] = (int16_t)sr_rr(30, 90);
        t->p[P_SUS] = (int16_t)sr_rr(70, 127); t->p[P_REL] = (int16_t)sr_rr(20, 70);
    }
    if (whole)                                          /* (ONE, REV: the sample to its end) */
        t->p[P_REL] = 127;
}
static void sr_sends(track_t *t, uint32_t role)
{
    t->p[P_DIST] = (int16_t)(sr_ch(role == SR_BASS ? 30 : 15) ? sr_rr(5, 35) : 0);
    t->p[P_CHOR] = (int16_t)(role == SR_PAD ? sr_rr(10, 50) : sr_rr(0, 25));
    t->p[P_DLY] = (int16_t)(role == SR_BASS ? sr_rr(0, 15) : role == SR_PAD ? sr_rr(10, 40) : sr_rr(15, 50));
    t->p[P_REV] = (int16_t)(role == SR_BASS ? sr_rr(5, 25) : role == SR_PAD ? sr_rr(30, 80) : sr_rr(15, 50));
}
/* (beta80) the factory's 9..16: VOZ1 PAD VOZ2 DRONE VOZ3 VOZ4 LOOP BEAT; a voice's loop a few periods long, a wave */
static int sr_voice(uint32_t sl) { return sl == 8u || sl == 10u || sl == 12u || sl == 13u; }
static int32_t sr_vpos(uint32_t sl)                     /* .. its loudest vowels (START, POS), a little either side */
{
    return clamp((sl == 8u ? 98 : sl == 10u ? 75 : sl == 12u ? 76 : 4) + sr_rr(-4, 10), 0, 120);
}
static uint32_t sr_slot(uint32_t role)                  /* a tonal slot by role */
{
    static const uint8_t SB[] = {11, 11, 8, 10, 12, 13}, SP[] = {9, 9, 11, 8, 10, 12, 13}, SL[] = {8, 10, 12, 13, 9, 14};
    return role == SR_BASS ? SB[rng() % sizeof SB] : role == SR_PAD ? SP[rng() % sizeof SP] : SL[rng() % sizeof SL];
}
static void sr_sampler(track_t *t, uint32_t role)
{
    static const uint8_t MB[] = {SM_GATE, SM_GATE, SM_GATE, SM_ONE}, MP[] = {SM_LOOP, SM_LOOP, SM_PING, SM_GATE, SM_ONE},
                         ML[] = {SM_GATE, SM_GATE, SM_ONE, SM_LOOP, SM_REV, SM_PING};
    uint32_t slot = sr_slot(role), mode;
    int32_t tune;
    mode = role == SR_BASS ? MB[rng() % sizeof MB] : role == SR_PAD ? MP[rng() % sizeof MP] : ML[rng() % sizeof ML];
    if (slot == 14u && sr_ch(65)) mode = sr_ch(33) ? SM_SLICE : sr_ch(50) ? SM_BEAT : SM_CHOP;   /* (the loop: cut in slices, each key one; or
                                                         * (beta80) its hits on the grid, the tempo's) */
    if (sr_voice(slot)) mode = sr_ch(80) ? SM_LOOP : SM_PING;   /* (a voice: its wave, CYCLES below) */
    if (role == SR_BASS)
        tune = slot == 11u ? (sr_ch(25) ? -12 : 0) : sr_ch(60) ? -24 : -12;
    else if (role == SR_PAD)
        tune = sr_ch(25) ? -12 : sr_ch(15) ? 12 : 0;
    else
        tune = sr_ch(30) ? 12 : sr_ch(15) ? -12 : 0;
    t->p[P_E0] = (int16_t)slot;
    t->p[P_E1] = (int16_t)(sr_voice(slot) ? sr_vpos(slot) : sr_ch(30) && mode != SM_SLICE ? sr_rr(0, 50) : 0);
    t->p[P_E2] = (int16_t)(mode == SM_LOOP || mode == SM_PING ? sr_rr(25, 127) : sr_rr(70, 127));
    t->p[P_E3] = (int16_t)mode;
    t->p[P_E4] = (int16_t)tune;
    t->p[P_E5] = (int16_t)(sr_ch(20) ? sr_rr(10, 70) : 0);   /* FEEDBK */
    t->p[P_E6] = (int16_t)(role == SR_BASS ? sr_rr(-40, 10) : sr_rr(-30, 30));   /* TONE */
    t->p[P_E7] = (int16_t)(sr_ch(20) ? sr_rr(10, 60) : 0);   /* DESTROY */
    sr_x(t, 0, 0);                                      /* KEYS: PITCH */
    sr_x(t, 1, sr_ch(50) ? 8 : sr_ch(50) ? 4 : 16);     /* SLICES */
    sr_x(t, 2, role == SR_PAD ? sr_rr(30, 127) : sr_rr(0, 40));   /* SPREAD */
    sr_x(t, 3, mode == SM_SLICE);                       /* CHOKE: the slices cut each other */
    sr_x(t, SX_XFADE, sr_rr(10, 80));
    sr_x(t, SX_STRETCH, sr_ch(15) ? sr_rr(-40, 40) : 0);
    sr_x(t, SX_SHIFT, sr_ch(10) ? (sr_ch(50) ? 12 : -12) : 0);
    sr_x(t, SX_CONTR, sr_ch(20) ? sr_rr(-40, 40) : 0);
    sr_x(t, SX_CYC, sr_voice(slot) ? sr_rr(1, role == SR_BASS ? 2 : 3) : 0);   /* (beta80) LOOP: a voice a wave, */
    if (sr_voice(slot) && ear_x(t, SAMPLE_X, SX_CYC) > 1)   /* (2 and 4 periods: an octave down, two; back up one) */
        t->p[P_E4] = (int16_t)clamp(t->p[P_E4] + 12, -24, 24);
    sr_x(t, SX_FINE, 0);                                /* in tune, moving through the voice now and then, each note */
    sr_x(t, SX_SCAN, sr_voice(slot) && sr_ch(60) ? sr_rr(5, role == SR_PAD ? 25 : 45) : 0);   /* its vowel */
    sr_x(t, SX_VARY, sr_voice(slot) && sr_ch(40) ? sr_rr(20, 100) : 0);
    t->p[P_VOICE] = role == SR_BASS ? V_LEGATO : V_POLY;
    sr_env(t, role, mode == SM_ONE || mode == SM_REV || mode == SM_SLICE);
}
static void sr_grain(track_t *t, uint32_t role)
{
    t->p[P_E0] = (int16_t)sr_slot(role);
    t->p[P_E1] = (int16_t)sr_rr(0, 110);                /* POS */
    t->p[P_E2] = (int16_t)sr_rr(20, 110);               /* SIZE */
    t->p[P_E3] = (int16_t)sr_rr(50, 120);               /* DENSITY */
    t->p[P_E4] = (int16_t)sr_rr(0, 80);                 /* SPRAY */
    t->p[P_E5] = (int16_t)sr_rr(40, 127);               /* SPREAD */
    t->p[P_E6] = (int16_t)(sr_ch(25) ? sr_rr(5, 40) : 0);   /* DETUNE */
    t->p[P_E7] = (int16_t)(sr_ch(20) ? sr_rr(10, 60) : 0);   /* REVERSE */
    if (sr_voice((uint32_t)t->p[P_E0]) && sr_ch(65)) {  /* (beta80) a voice as an oscillator: 2 .. 3 periods a grain */
        sr_x(t, GX_PLAY, GP_OSC);
        t->p[P_E1] = (int16_t)sr_vpos((uint32_t)t->p[P_E0]);
        t->p[P_E2] = (int16_t)sr_rr(26, 76);
        sr_x(t, GX_FORM, sr_ch(50) ? 0 : sr_rr(-7, 7));
        t->p[P_E7] = 0;
    } else
        sr_x(t, GX_PLAY, GP_CLOUD);
    t->p[P_VOICE] = role == SR_BASS ? V_LEGATO : V_POLY;
    sr_env(t, role == SR_BASS ? SR_BASS : SR_PAD, 0);
}
static void sr_kit(track_t *t)
{
    uint32_t ti = trk_slot(t), l;
    t->p[P_E0] = (int16_t)sr_rr(0, 1);                  /* KIT */
    t->p[P_E1] = (int16_t)(sr_ch(40) ? sr_rr(-3, 3) : 0);   /* TUNE */
    t->p[P_E2] = (int16_t)sr_rr(60, 127);               /* LENGTH */
    t->p[P_E3] = (int16_t)sr_rr(-25, 25);               /* TONE */
    t->p[P_E4] = (int16_t)(sr_ch(40) ? sr_rr(15, 100) : 0);   /* MORPH */
    t->p[P_E5] = (int16_t)sr_rr(0, 4);                  /* BLEND */
    t->p[P_E6] = (int16_t)(sr_ch(50) ? 0 : sr_rr(1, 16));   /* TO */
    t->p[P_E7] = (int16_t)(sr_ch(15) ? sr_rr(10, 60) : 0);   /* FEEDBK */
    sr_x(t, 0, sr_rr(30, 110));                         /* SPREAD */
    sr_x(t, 2, sr_ch(20) ? sr_rr(10, 50) : 0);          /* DESTROY */
    for (l = 0; l < DV_NLANE; l++) {                    /* each sound its own (EDIT > SOUND) */
        int16_t *le = ds_le[ti][l];
        memset(le, 0, DL_N * sizeof le[0]);
        if (sr_ch(45)) le[DL_TUNE] = (int16_t)sr_rr(l == DV_KICK ? -3 : -6, l == DV_KICK ? 3 : 6);
        if (sr_ch(40)) le[DL_DEC] = (int16_t)sr_rr(-40, 20);
        if (sr_ch(30)) le[DL_LVL] = (int16_t)sr_rr(-16, 10);
        if (sr_ch(30)) le[DL_PAN] = (int16_t)sr_rr(-24, 24);
        if (sr_ch(25)) le[DL_TONE] = (int16_t)sr_rr(-30, 30);
        if (l != DV_KICK && sr_ch(12))                  /* another slot: the other kit's same sound, or any */
            le[DL_SLOT] = (int16_t)(sr_ch(70) ? (int32_t)((uint32_t)(t->p[P_E0] ^ 1) * 8u + l + 1u) : sr_rr(1, 16));
    }
}
/* the randomizer: role SR_* (a kit: its own); a preset of the role first, then everything anew */
static __attribute__((noinline)) void snd_rand(track_t *t, uint32_t role)
{
    uint32_t e = trk_eng(t), np = ENGINES[e]->npresets, i, n, pi = 0;
    if (e != ENGI_SAMPLE && e != ENGI_GRAIN && e != ENGI_DRUM)
        return;
    for (i = 0, n = 0; i < 2u * np; i++) {              /* a preset of the role (GRAIN: one with a slot, not LIVE or the
                                                         * mix), each as likely (one in n); none of the role: any */
        const preset_t *pr = &ENGINES[e]->presets[i % np];
        if (i == np && n)
            break;
        if ((i < np && e != ENGI_DRUM && !sr_tag_fits(PR_TAG(pr), role)) || (e == ENGI_GRAIN && pr->e[0] >= 16))
            continue;
        if (rng() % ++n == 0u)
            pi = i % np;
    }
    if (np)
        apply_preset_to(t, pi);
    fm1_irq_off();                                      /* (the sound changes at once, whole) */
    if (e == ENGI_SAMPLE) sr_sampler(t, role);
    else if (e == ENGI_GRAIN) sr_grain(t, role);
    else sr_kit(t);
    if (e != ENGI_DRUM) sr_sends(t, role);
    else {
        t->p[P_DIST] = (int16_t)(sr_ch(25) ? sr_rr(5, 30) : 0);
        t->p[P_REV] = (int16_t)sr_rr(5, 30);
        t->p[P_DLY] = (int16_t)(sr_ch(30) ? sr_rr(5, 25) : 0);
    }
    fm1_irq_on();
    t->user = 0;
}
