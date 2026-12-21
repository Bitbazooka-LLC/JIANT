/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * (JIANT EAR) SEQ > GEN, the dice: a beat, a bass, chords and a line thrown on the six tracks at once. KNOB 1 STYLE
 * (BOOM HOUSE TECHNO BREAK DUB AFRO IDM DREAMPOP SHOEGAZE GABBER DUBSTEP AMBIENT), 2 DENS (how much plays), 3 SWING, 4 SEED; a knob turned throws again with the
 * new setting (the same seed: the same throw); OCT+ a new seed (another throw), OCT- back to before the first throw
 * of the gesture (project.c undo_do). 64 steps a track (gn_make): a kit its lanes from the style's template (x always,
 * o by DENS), the melodic tracks in their order BASS (on the kick), CHORDS (POLY), LEAD
 * (a walk over the chord's notes), more LEADs an octave up; the track's own key (ROOT, SCALE; chromatic: minor).
 * Included by ui_graph.c. Cost: nothing while it plays, ~0.2 ms a throw */
enum { GN_BOOM, GN_HOUSE, GN_TECHNO, GN_BREAK, GN_DUB, GN_AFRO, GN_IDM, GN_DREAM, GN_GAZE, GN_GABBER, GN_DSTEP, GN_AMBIENT, GN_NSTYLE };
static const char *const N_GNSTYLE[GN_NSTYLE + 1] = {"BOOM", "HOUSE", "TECHNO", "BREAK", "DUB", "AFRO", "IDM", "DREAMPOP", "SHOEGAZE",
                                                     "GABBER", "DUBSTEP", "AMBIENT", 0};
/* (the owner: "mas techno, idm, dreampop, shoegaze, gabber, dubstep, ambient") each style: its tempo (set when the style
 * is picked, and by RADIO), how the chords comp (GC_), how the bass goes (GB_), how the line goes (GL_), its touches (GF_) */
enum { GC_POP, GC_OFF, GC_SKANK, GC_THREE, GC_PAD, GC_STRUM, GC_SPARSE, GC_HALF };   /* downbeats; offbeat stabs; the skank;
                                                         * every 3rd; held a chord long; 8ths; now and then; beat 3, held */
enum { GB_KICK, GB_ROLL, GB_HOLD, GB_WOB, GB_EIGHT };  /* on the kick; offbeat rumble; held; wobble (slides, octaves); 8ths */
enum { GL_WALK, GL_ARP, GL_GLITCH };                   /* a walk; the chord's notes, sparse, held; jumps, ratchets, chances */
#define GF_RATCH 1u                                     /* hats now and then rolled (x2 .. x4) */
#define GF_SEVENTH 2u                                   /* chords of four: the seventh */
#define GF_SOFT 4u                                      /* the kit sparse, no fill */
#define GF_SHIFT 8u                                     /* hits pushed a step off the grid */
typedef struct { uint8_t lo, hi, comp, bass, lead, fx; } gn_sty_t;
static const gn_sty_t GN_S[GN_NSTYLE] = {
    {82, 96, GC_POP, GB_KICK, GL_WALK, 0},      {118, 126, GC_OFF, GB_KICK, GL_WALK, 0},     {126, 140, GC_OFF, GB_ROLL, GL_WALK, 0},
    {160, 174, GC_POP, GB_KICK, GL_WALK, 0},    {68, 84, GC_SKANK, GB_KICK, GL_WALK, 0},     {100, 116, GC_THREE, GB_KICK, GL_WALK, 0},
    {96, 150, GC_SPARSE, GB_KICK, GL_GLITCH, GF_RATCH | GF_SHIFT}, {84, 104, GC_PAD, GB_HOLD, GL_ARP, GF_SEVENTH},
    {104, 128, GC_STRUM, GB_EIGHT, GL_ARP, GF_SEVENTH},            {170, 200, GC_OFF, GB_KICK, GL_WALK, 0},
    {138, 142, GC_HALF, GB_WOB, GL_WALK, GF_RATCH},                {60, 84, GC_PAD, GB_HOLD, GL_ARP, GF_SEVENTH | GF_SOFT}};
static int16_t gn_v[4] = {GN_BOOM, 60, 12, 417};       /* STYLE DENS SWING SEED */
static param_desc_t gn_d;
static uint32_t gn_ms, gn_t0;                           /* the last throw (an UNDO point after 2 s); the dice's shake */
static const param_desc_t *gn_desc(uint32_t k, int16_t **valp)
{
    static const char *const L[4] = {"STYLE", "DENS", "SWING", "SEED"};
    static const int16_t MX[4] = {GN_NSTYLE - 1, 100, 60, 999};
    k &= 3u;
    gn_d.label = L[k];
    gn_d.fmt = k ? F_INT : F_ENUM;
    gn_d.min = 0;
    gn_d.max = MX[k];
    gn_d.def = gn_v[k];
    gn_d.names = k ? 0 : N_GNSTYLE;
    *valp = &gn_v[k];
    return &gn_d;
}
/* the kits' templates: BD SD CP CH OH TM RS CB, a bar of 16, 2 bits a step (step i at bits 2i): 2 always, 1 by DENS, 0
 * never (DENS high: CH TM RS now and then) */
static const uint32_t GN_KIT[GN_NSTYLE][NLANE] = {
    {18878594u, 1107296768u, 0u, 572662306u, 268435456u, 0u, 16384u, 0u},   /* BOOM */
    {33686018u, 0u, 33554944u, 1376915986u, 538976288u, 0u, 268451840u, 0u},   /* HOUSE */
    {33686018u, 16777216u, 16777472u, 538976288u, 268439552u, 4194304u, 4194368u, 0u},   /* TECHNO */
    {69206034u, 33833472u, 0u, 572662306u, 16384u, 4194304u, 0u, 0u},   /* BREAK */
    {2162690u, 0u, 0u, 269488144u, 16777216u, 0u, 33554944u, 0u},   /* DUB */
    {69214274u, 2097152u, 0u, 579373602u, 0u, 268439552u, 1048640u, 35659906u},   /* AFRO */
    {17072194u, 402670080u, 16777216u, 1150370961u, 16384u, 1074790464u, 71319556u, 65536u},   /* IDM */
    {1179650u, 33554944u, 0u, 555819297u, 268435456u, 0u, 0u, 0u},   /* DREAMPOP */
    {1187842u, 33554944u, 0u, 572662306u, 536870912u, 285212672u, 0u, 0u},   /* SHOEGAZE */
    {302121474u, 0u, 16777472u, 538976288u, 269488144u, 0u, 0u, 0u},   /* GABBER */
    {4098u, 131072u, 65536u, 303174162u, 4096u, 1073741824u, 1048576u, 0u},   /* DUBSTEP */
    {1u, 0u, 0u, 268501008u, 0u, 1048576u, 4096u, 0u},   /* AMBIENT */
};
/* the progressions: two chords a bar (scale degrees), four to choose */
static const int8_t GN_PROG[4][4] = {{0, 0, 5, 5}, {0, 3, 4, 0}, {0, 5, 3, 4}, {0, 6, 5, 6}};
static uint32_t gn_r;
static uint32_t gn_rnd(void) { gn_r ^= gn_r << 13; gn_r ^= gn_r >> 17; gn_r ^= gn_r << 5; return gn_r; }
static int gn_pct(uint32_t p) { return gn_rnd() % 100u < p; }
/* the key's degree d (any) from octave base: its note (mask from the root; no seven notes: natural minor) */
static int32_t gn_note(uint32_t mask, uint32_t root, int32_t base, int32_t d)
{
    uint8_t pc[12];
    uint32_t n = 0, i;
    int32_t o;
    for (i = 0; i < 12u; i++) if ((mask >> i) & 1u) pc[n++] = (uint8_t)i;
    if (n < 5u || n == 12u) { static const uint8_t MIN[7] = {0, 2, 3, 5, 7, 8, 10}; memcpy(pc, MIN, 7); n = 7; }
    o = d >= 0 ? d / (int32_t)n : -((-d + (int32_t)n - 1) / (int32_t)n);
    return clamp(base + (int32_t)root + 12 * o + pc[d - o * (int32_t)n], 12, 120);
}
static void gn_put(step_t *s, const uint8_t *nt, uint32_t n, int acc)
{
    uint32_t k;
    step_clear(s);
    s->time = ST_NOTE;
    for (k = 0; k < n && k < 4u; k++) s->note[k] = nt[k];
    s->n = (uint8_t)(n < 4u ? n : 4u);
    if (acc) s->flags |= SF_ACCENT;
}
#define GN_N 64u                                        /* (steps a throw) */
static void gn_tie(step_t *st, uint32_t i, uint32_t n)  /* the note at i held n steps more (up to the next note, the end) */
{
    uint32_t j;
    for (j = i + 1u; j <= i + n && j < GN_N && st[j].time != ST_NOTE; j++) st[j].time = ST_TIE;
}
/* one throw on the track selected (beta60, the owner: "el generador deberia generar de a una pista si se activa desde
 * seq"); (beta77, the owner: "que no sea todo frenético ... las progresiones cada 2 bars o mas para que se sienta como una
 * cancion y no un loop") 64 steps a track: the kit at 1/16 (four bars: the groove, a bar a little changed, the groove,
 * the fill), the melodic tracks at 1/8 (eight bars; AMBIENT at 1/4, sixteen): a chord every two bars (four), the bass and
 * the chords held, the line a phrase of two bars that comes back over the next chords, silent the first two bars (the
 * song comes in; each line more two bars later), the last two its answer. Written into core.h mscr (the main loop's scratch) */
static C2_FN void gn_make(void)
{
    step_t *st = mscr.gen_keep;
    uint32_t sty = (uint32_t)gn_v[0] % GN_NSTYLE, dens = (uint32_t)gn_v[1], ti, mel = 0, kick = 0, prog, sel = song.sel % NTRK;
    const gn_sty_t *S = &GN_S[sty];
    if (chain_busy()) { ui_message("SONG PLAYS: STOP IT TO EDIT"); return; }
    if (fm1_ms - gn_ms > 2000u) undo_mark();           /* (a new gesture: OCT- brings back what was before) */
    gn_ms = fm1_ms;
    gn_t0 = fm1_ms | 1u;
    gn_r = (uint32_t)gn_v[3] * 2654435761u + sty * 40503u + 1u;
    prog = gn_rnd() % 4u;
    for (ti = 0; ti < trk_live && ti < NTRK; ti++) {
        track_t *t = &trk[ti];
        uint32_t i, l, mask = scale_mask(t) & 0xFFFu, root = (uint32_t)clamp(t->p[P_ROOT], 0, 11), div = 2u;
        int32_t walk = 2;
        int8_t wk[16];
        gn_r = (uint32_t)gn_v[3] * 2654435761u + (ti + 1u) * 977u + sty * 40503u + 7u;
        if (ti != sel) {                               /* (not thrown: only what the thrown one needs from it) */
            if (drum_track(t)) { if (!kick) for (i = 0; i < 16u; i++) kick |= (uint32_t)(t->step[i].time == ST_NOTE && (step_lanes_of(t, &t->step[i]) & 1u)) << i; }
            else mel++;
            continue;
        }
        for (i = 0; i < GN_N; i++) step_clear(&st[i]);
        if (drum_track(t)) {                           /* the kit: a bar from the template, four bars of it */
            uint8_t h[16];
            uint32_t po = (25u + dens * 6u / 10u) >> (S->fx & GF_SOFT ? 1 : 0);
            for (i = 0; i < 16u; i++) h[i] = 0;
            for (i = 0; i < 16u; i++)
                for (l = 0; l < NLANE; l++) {
                    uint32_t c = GN_KIT[sty][l] >> (i * 2u) & 3u, j = i;
                    if (!(c == 2u || (c == 1u && gn_pct(po)))) continue;
                    if ((S->fx & GF_SHIFT) && l && gn_pct(14)) j = (i + 1u) & 15u;   /* (off the grid) */
                    h[j] |= (uint8_t)(1u << l);
                }
            for (i = 0; i < GN_N; i++) {
                uint32_t hit = h[i & 15u], b = i >> 4;
                if ((b & 1u) && gn_pct(20)) hit ^= (uint32_t)(GN_KIT[sty][2] >> ((i & 15u) * 2u) & 1u) << 2;   /* (bars 2, 4: a touch changed) */
                if (i >= 60u && dens > 35u && !(S->fx & GF_SOFT) && gn_pct(dens)) hit |= gn_rnd() & 1u ? 1u << 1 : 1u << 5;   /* (the fill) */
                if (!hit) continue;
                st[i].time = ST_NOTE; st[i].hit = (uint8_t)hit; st[i].acc = (uint8_t)(!(i & 3u) ? hit & 1u : 0u);
                if ((S->fx & GF_RATCH) && (hit & 8u) && gn_pct(12)) st[i].flags |= (uint8_t)((1u + gn_rnd() % 3u) << SF_RATCH_SH);
            }
        } else {                                       /* a melodic track: its role by its order, at 1/8 */
            uint32_t role = mel;                       /* 0 BASS, 1 CHORDS, 2.. LEAD */
            if (!kick) kick = 0x1111u;
            div = S->fx & GF_SOFT ? 0u : 1u;
            for (i = 0; i < GN_N; i++) {
                int32_t deg = GN_PROG[prog][i / 16u];
                uint32_t q = i & 7u;                   /* (the 8th in its bar) */
                uint8_t nt[4];
                int on;
                if (st[i].time == ST_TIE) continue;
                if (role == 0u) {                      /* BASS: by the style */
                    switch (S->bass) {
                    case GB_ROLL: on = (q & 1u) && gn_pct(60u + dens / 3u); break;
                    case GB_HOLD: on = !(i & 15u) || (q == 0u && gn_pct(dens / 3u)); break;
                    case GB_WOB: on = (0x49u >> q & 1u) && gn_pct(45u + dens / 2u); break;   /* (0, 3, 6) */
                    case GB_EIGHT: on = !(q & 1u) || gn_pct(dens / 3u); break;
                    default: on = (kick >> (q * 2u) & 1u) || ((q & 1u) && gn_pct(dens / 4u));
                    }
                    if (!on) continue;
                    nt[0] = (uint8_t)gn_note(mask, root, S->bass == GB_WOB ? 24 : 36, deg + (gn_pct(15) ? 4 : 0) + (gn_pct(S->bass == GB_WOB ? 35 : 8) ? 7 : 0));
                    gn_put(&st[i], nt, 1, !q);
                    if (S->bass == GB_WOB && gn_pct(40)) st[i].flags |= SF_SLIDE;
                    gn_tie(st, i, S->bass == GB_HOLD ? 15u : S->bass == GB_WOB ? 1u + gn_rnd() % 2u : 0u);
                } else if (role == 1u) {               /* CHORDS: the triad (or the seventh), by the style's comping */
                    uint32_t n = S->fx & GF_SEVENTH ? 4u : 3u, k, hold = 0;
                    switch (S->comp) {
                    case GC_OFF: on = (q & 1u) && gn_pct(35u + dens / 3u); break;
                    case GC_SKANK: on = (q & 3u) == 2u; break;
                    case GC_THREE: on = (i % 3u) == 0u && gn_pct(30u + dens / 2u); hold = 1; break;
                    case GC_PAD: on = !(i & 15u); hold = 15; break;
                    case GC_STRUM: on = !(q & 1u) && gn_pct(50u + dens / 3u); hold = 1; break;
                    case GC_SPARSE: on = gn_pct(6u + dens / 6u); hold = 1u + gn_rnd() % 3u; break;
                    case GC_HALF: on = q == 4u; hold = 3; break;
                    default: on = !q || (q == 6u && gn_pct(dens / 2u)); hold = q ? 1u : 5u;
                    }
                    if (!on) continue;
                    for (k = 0; k < n; k++) nt[k] = (uint8_t)gn_note(mask, root, 60, deg + 2 * (int32_t)k);
                    gn_put(&st[i], nt, n, 0);
                    gn_tie(st, i, hold);
                } else {                               /* LEAD: a phrase of two bars, back over the next chords */
                    uint32_t p = i & 15u;
                    if (i < 16u) {                     /* (the phrase thought, not played: the song comes in) */
                        wk[p] = -128;
                        if (!gn_pct(S->lead == GL_ARP ? (p & 1u ? 0u : 15u + dens / 4u) : 12u + dens * 30u / 100u)) continue;
                        walk += S->lead == GL_GLITCH ? (int32_t)(gn_rnd() % 9u) - 4 : S->lead == GL_ARP ? (int32_t)(gn_rnd() % 4u) * 2 - walk : (int32_t)(gn_rnd() % 5u) - 2;
                        walk = clamp(walk, -2, 9);
                        wk[p] = (int8_t)walk;
                        continue;
                    }
                    if (i < 16u * (role - 1u)) continue;   /* (each line after it two bars later: the song builds) */
                    if (i >= 48u && gn_pct(50)) {      /* (the answer: some of it new) */
                        wk[p] = -128;
                        if (gn_pct(10u + dens / 4u)) wk[p] = (int8_t)clamp(walk + (int32_t)(gn_rnd() % 5u) - 2, -2, 9);
                    }
                    if (wk[p] == -128) continue;
                    nt[0] = (uint8_t)gn_note(mask, root, role == 2u ? 72 : 84, deg + wk[p]);
                    gn_put(&st[i], nt, 1, !p);
                    gn_tie(st, i, S->lead == GL_ARP ? 1u + gn_rnd() % 3u : gn_rnd() % 2u);
                    if (S->lead == GL_GLITCH) {        /* (rolled, now and then only a chance) */
                        if (gn_pct(20)) st[i].flags |= (uint8_t)((1u + gn_rnd() % 2u) << SF_RATCH_SH);
                        if (gn_pct(25)) st[i].probability = (uint8_t)(40u + gn_rnd() % 50u);
                    }
                }
            }
            if (role == 1u && t->p[P_VOICE] != V_POLY) t->p[P_VOICE] = V_POLY;
        }
        fm1_irq_off();
        for (i = 0; i < GN_N; i++) t->step[i] = st[i];
        t->p[P_SLEN] = (int16_t)GN_N;
        t->p[P_SDIV] = (int16_t)div;
        t->p[P_SSWING] = gn_v[2];
        fm1_irq_on();
    }
    ui.force = 1;
}
static void seg_missing(void);
static __attribute__((noinline)) void gn_go(void)       /* (beta78: gn_make in the second code segment) */
{
    if (!bt_hw_seg()) { seg_missing(); return; }
    gn_make();
}
static void gn_put_knob(uint32_t k, int32_t v)
{
    if (!(k & 3u)) {                                  /* (a style picked: its tempo) */
        const gn_sty_t *S = &GN_S[(uint32_t)v % GN_NSTYLE];
        if (!chain_busy()) song.g[G_BPM] = (int16_t)((S->lo + S->hi) / 2);
    }
    gn_v[k & 3u] = (int16_t)v;
    gn_go();
}
static void undo_ui(void);                              /* (ui_layer.c) */
static void gn_roll(void)                               /* OCT+: another throw */
{
    gn_v[3] = (int16_t)((fm1_ms * 2654435761u >> 16) % 1000u);
    gn_go();
    ui_message("NEW ROLL");
}
