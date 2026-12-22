/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * (V10.9.60) the tutorial film's footage (EN and ES, no voice, subtitles): a wavetable from JIANT Studio into U1 and
 * played on WAVE (POS sweeping it), then two songs made with the song's gestures and ARRANGE: a FUNK (written here, step
 * by step: drums, a slap bass, an electric piano, horns; parts A B C D, the song A B C C D C) and a dark DRUM & BASS
 * (the generator's, a REESE and a DARK PAD; its parts by the tracks heard). Studio's own pages are shown by the
 * composer (tu_shots.txt), the FM-1's screen the rest. Writes audio.wav, screen.rgb, frames.txt; the scenes' lengths from
 * timeline.txt (one "key seconds" a line).
 *   cc -O2 -w -Ibuild/gen -Ifirmware/src -Itests -o build/tut2/capture tools/video/capture_tut2.c -lm
 *   build/tut2/capture build/tut2 timeline.txt TABLE.jwt */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

#define FPS 30u
static FILE *wav, *rgb, *frm;
static uint32_t nsamp;
static char key[24][16];
static double start[25];
static uint32_t nsc;
static const char *JWT;

/* a Studio .jwt record put into user slot s as editor_wt.c leaves it (the header in the directory's copy 0, the codes
 * in sector s, the slot playable) */
static int tu_upload(uint32_t s, const char *path)
{
    static uint8_t r[8192];
    FILE *f = fopen(path, "rb");
    uint32_t n;
    if (!f) return -1;
    n = (uint32_t)fread(r, 1, sizeof r, f); fclose(f);
    memcpy((uint8_t *)host_wt + (WV_UHDR(0, s) - 0xD0000u), r, 256);
    memcpy((uint8_t *)host_wt + (WV_USEC(s) - 0xD0000u), r + 256, n - 256u);
    wvs.sec[s] = (uint8_t)s; wvs.cur = 0; wvs.play |= (uint8_t)(1u << s);
    return 0;
}
static uint32_t genre_of(const char *name)
{
    uint32_t i;
    for (i = 0; i < NGENRE; i++) if (str_eq(GENRE[i].name, name)) return i + 1u;
    return 0;
}
static uint32_t preset_of(uint32_t e, const char *name)
{
    const engine_t *E = ENGINES[e];
    uint32_t i;
    for (i = 0; i < E->npresets; i++) if (str_eq(E->presets[i].name, name)) return i;
    fprintf(stderr, "no preset %s\n", name);
    return 0;
}
static void sound(uint32_t k, uint32_t e, const char *preset)
{
    track_t *t = &trk[k];
    if (t->eng_req != e) { set_engine_of(t, e); t->engine = t->eng_req; }
    apply_preset_to(t, preset_of(e, preset));
    t->engine = t->eng_req;
}
static void mutes(uint32_t on)                          /* bit k: track k heard */
{
    uint32_t k;
    for (k = 0; k < NTRK; k++) trk[k].p[P_MUTE] = !((on >> k) & 1u);
}
static void page(uint32_t sel, const char *title) { song.sel = (uint8_t)sel; go_title(title); ui.force = 1; }

/* ---- the funk, written: 2 bars a part, E dorian, 100 BPM, swung */
enum { F_DR, F_BS, F_EP, F_HN };
static void nstep(track_t *t, uint32_t i, const uint8_t *nn, uint32_t n, uint32_t vel, uint32_t fl)
{
    step_t *s = &t->step[i];
    uint32_t j;
    memset(s, 0, sizeof *s);
    for (j = 0; j < n && j < 4u; j++) s->note[j] = nn[j];
    s->n = (uint8_t)n; s->time = ST_NOTE; s->vel = (uint8_t)vel; s->flags = (uint8_t)fl;
}
static void tie(track_t *t, uint32_t i) { memset(&t->step[i], 0, sizeof t->step[i]); t->step[i].time = ST_TIE; }
static void rest(track_t *t, uint32_t i) { memset(&t->step[i], 0, sizeof t->step[i]); t->step[i].time = ST_REST; }
static void funk(void)
{
    static const char *BD = "X..x...X..X.....X.....X...XX....";      /* (2 bars: X loud, x soft) */
    static const char *SD = "....X..g.g..X..g..g.X..g.g..X.gg";      /* (g a ghost) */
    static const char *HH = "xXxXxXxXxXxXxXo.xXxXxXxXxXxXxXo.";      /* (o the open hat) */
    static const int8_t BS[32] = {40, 0, 0, 52, 0, 40, 0, 43, 0, 45, 0, 40, 0, 50, 52, 0,
                                  40, 0, 0, 52, 0, 40, 0, 47, 0, 48, 0, 47, 0, 45, 43, 0};
    static const uint8_t EM9[4] = {55, 59, 62, 66}, A13[4] = {55, 61, 64, 66};
    static const int8_t EP[32] = {0, 0, 1, 2, 0, 0, 1, 0, 0, 0, 1, 2, 2, 0, 1, 0, 0, 0, 3, 2, 0, 0, 3, 0, 0, 0, 3, 2, 2, 0, 3, 0};
    static const int8_t HN[32] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 74, 0, 76, -1, 0, 79, 76, 0};
    uint32_t i, k;
    track_t *d, *b, *e, *h;
    transport_req = 2;
    for (k = 0; k < NTRK; k++) { memset(trk[k].step, 0, sizeof trk[k].step); trk[k].p[P_SLEN] = 32; }
    sound(F_DR, ENGI_DRUM, "ACOUSTIC");
    sound(F_BS, ENGI_FM6, "FM BASS");
    sound(F_EP, ENGI_FM6, "TINE EP");
    sound(F_HN, ENGI_FM6, "BRASS");
    d = &trk[F_DR]; b = &trk[F_BS]; e = &trk[F_EP]; h = &trk[F_HN];
    for (i = 0; i < 32u; i++) {
        if (BD[i] != '.') gdrum_hit(d, i, 0, BD[i] == 'X' ? 118 : 80, BD[i] == 'X');
        if (SD[i] == 'X') gdrum_hit(d, i, 1, 124, 1);
        else if (SD[i] == 'g') gdrum_hit(d, i, 1, 42, 0);
        if (HH[i] == 'o') gdrum_hit(d, i, 4, 96, 0);
        else gdrum_hit(d, i, 3, HH[i] == 'X' ? 100 : 62, 0);
        if (BS[i]) { uint8_t n = (uint8_t)BS[i]; nstep(b, i, &n, 1, i % 4u == 0u ? 120 : 96, i % 8u == 0u ? SF_ACCENT : 0u); }
        else rest(b, i);
        if (EP[i] == 1 || EP[i] == 3) nstep(e, i, EP[i] == 1 ? EM9 : A13, 4, 92, 0);
        else if (EP[i] == 2) tie(e, i);
        else rest(e, i);
        if (HN[i] > 0) { uint8_t n = (uint8_t)HN[i]; nstep(h, i, &n, 1, 110, 0); }
        else if (HN[i] < 0) tie(h, i);
        else rest(h, i);
    }
    for (k = 4; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    song.g[G_BPM] = 100; song.g[G_SWING] = 58;
    song.master_q12 = 4096;
    mutes(1u << F_DR | 1u << F_BS);
    ui.msg_t = 0; ui.msg[0] = ui.msg2[0] = 0;
    transport_req = 1;
}
/* ---- the dark drum & bass: the generator's, then its sounds darker */
static uint32_t D_DR, D_BS, D_PD, D_LD;
static void dnb(void)
{
    uint32_t k;
    transport_req = 2;
    gp.genre = (uint8_t)genre_of("DRUM & BASS"); gp.seed = 6661; gp.energy = 85; gp.form = 0;
    for (k = 0; k < GP_N; k++) gp.amt[k] = GA_AUTO;
    gp.complex = 60; gp.swing = GA_AUTO; gp.human = 15;
    gen_go();
    D_DR = D_BS = D_PD = D_LD = 0;
    for (k = 0; k < NTRK; k++) {
        if (trk[k].eng_req == ENGI_DRUM) D_DR = k;
        if (gs.role[k] == RL_BASS) D_BS = k;
        if (gs.role[k] == RL_PAD) D_PD = k;
        if (gs.role[k] == RL_LEAD) D_LD = k;
    }
    sound(D_BS, ENGI_ANALOG, "REESE");
    if (D_PD != D_BS && D_PD != D_DR) sound(D_PD, ENGI_ANALOG, "DARK PAD");
    song.master_q12 = 4096;
    live.mode = 0;
    ui.msg_t = 0; ui.msg[0] = ui.msg2[0] = 0;
    transport_req = 1;
}

static void acid_line(uint32_t k)                       /* a 303 line: 16 steps, its accents and slides */
{
    static const int8_t N[16] = {36, 36, 48, 36, 39, 36, 51, 46, 36, 48, 43, 36, 41, 39, 46, 48};
    static const uint8_t FL[16] = {1, 0, 3, 0, 0, 2, 1, 0, 1, 2, 0, 1, 2, 1, 0, 1};
    static const uint8_t R[16] = {0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0};
    track_t *t = &trk[k];
    uint32_t i;
    memset(t->step, 0, sizeof t->step);
    for (i = 0; i < 16u; i++) {
        step_t *st = &t->step[i];
        if (R[i]) { st->time = ST_REST; continue; }
        st->note[0] = (uint8_t)N[i]; st->n = 1; st->time = ST_NOTE; st->vel = 90;
        st->flags = (uint8_t)((FL[i] & 1u ? SF_ACCENT : 0u) | (FL[i] & 2u ? SF_SLIDE : 0u));
    }
    t->p[P_SLEN] = 16; t->p[P_GLIDE] = 18; t->p[P_TRANS] = 0;
}
static uint32_t A_DR, A_BS;
static void techno(void)
{
    uint32_t k;
    transport_req = 2;
    gp.genre = (uint8_t)genre_of("MINIMAL TECHNO"); gp.seed = 303; gp.energy = 80; gp.form = 0;
    for (k = 0; k < GP_N; k++) gp.amt[k] = GA_AUTO;
    gp.complex = 55; gp.swing = GA_AUTO; gp.human = 20;
    gen_go();
    A_DR = A_BS = 0;
    for (k = 0; k < NTRK; k++) {
        if (trk[k].eng_req == ENGI_DRUM) A_DR = k;
        if (gs.role[k] == RL_BASS) A_BS = k;
    }
    sound(A_BS, ENGI_ANALOG, "ACID"); acid_line(A_BS);
    mutes(1u << A_DR | 1u << A_BS);
    song.master_q12 = 4096; live.mode = 0;
    ui.msg_t = 0; ui.msg[0] = ui.msg2[0] = 0;
    transport_req = 1;
}
static void comb_pad(void)                              /* WAVE chords through its COMB (V10.9.56) */
{
    static const uint8_t C1[3] = {45, 52, 57}, C2[3] = {41, 48, 53}, C3[3] = {43, 50, 55}, C4[3] = {40, 47, 52};
    const uint8_t *CC[4] = {C1, C2, C3, C4};
    track_t *w = &trk[0];
    uint32_t i, j;
    transport_req = 2;
    for (i = 0; i < NTRK; i++) memset(trk[i].step, 0, sizeof trk[i].step);
    sound(0, ENGI_WAVE, "SAW PAD");
    w->p[P_SLEN] = 32;
    for (j = 0; j < 4u; j++) { nstep(w, j * 8u, CC[j], 3, 100, 0); for (i = 1; i < 8u; i++) tie(w, j * 8u + i); }
    w->p[P_FTYPE] = FT_COMB; w->p[P_FCUT] = 64; w->p[P_FRES] = 30; w->p[P_REV] = 40;
    song.g[G_BPM] = 110;
    mutes(1);
    transport_req = 1;
}
/* a tap of key k while button btn is held, u seconds into scene s */
static int at(uint32_t s, double u, double t, double t0) { return t0 < start[s] + u && t >= start[s] + u; }
static void tap(uint32_t s, double u, double t, double t0, uint32_t k)
{
    if (at(s, u, t, t0)) key_down(k);
    if (at(s, u + 0.16, t, t0)) key_up(k);
}
static void hld(uint32_t s, double u0, double u1, double t, double t0, uint32_t b)
{
    if (at(s, u0, t, t0)) btn_down(b);
    if (at(s, u1, t, t0)) btn_up(b);
}
static void events(double t0, double t)
{
    uint32_t s;
    for (s = 0; s < nsc; s++) {
        const char *k = key[s];
        if (str_eq(k, "intro") && at(s, 0.0, t, t0)) { funk(); mutes(0x0F); go_home(); }
        if (str_eq(k, "wt_pick") && at(s, 0.0, t, t0)) {   /* (Studio on screen: the FM-1 quiet, a pad under it) */
            uint32_t q;
            transport_req = 2;
            for (q = 0; q < NTRK; q++) memset(trk[q].step, 0, sizeof trk[q].step);
            sound(0, ENGI_WAVE, "INIT WAVE");
            trk[0].p[P_E0] = 10; trk[0].p[P_E1] = 0;      /* (A = U1) */
            mutes(1);
            {
                static const uint8_t C1[3] = {40, 47, 52}, C2[3] = {36, 43, 50};
                track_t *w = &trk[0];
                uint32_t i;
                w->p[P_SLEN] = 32;
                for (i = 0; i < 32u; i++) rest(w, i);
                nstep(w, 0, C1, 3, 96, 0); for (i = 1; i < 15u; i++) tie(w, i);
                nstep(w, 16, C2, 3, 96, 0); for (i = 17; i < 31u; i++) tie(w, i);
            }
            song.g[G_BPM] = 90;
            trk[0].p[P_REV] = 70;
            transport_req = 1;
        }
        if (str_eq(k, "wt_fm") && at(s, 0.0, t, t0)) page(0, "EDIT 1");
        if (str_eq(k, "funk_a")) {
            if (at(s, 0.0, t, t0)) { funk(); go_home(); }
            hld(s, 5.0, 6.4, t, t0, B_SAVE); tap(s, 5.6, t, t0, white(0));
        }
        if (str_eq(k, "funk_b")) {
            if (at(s, 0.3, t, t0)) mutes(1u << F_DR | 1u << F_BS | 1u << F_EP);
            hld(s, 5.0, 6.4, t, t0, B_SAVE); tap(s, 5.6, t, t0, white(1));
        }
        if (str_eq(k, "funk_c")) {
            if (at(s, 0.3, t, t0)) mutes(0x0F);
            hld(s, 3.6, 4.8, t, t0, B_SAVE); tap(s, 4.1, t, t0, white(2));
            if (at(s, 5.4, t, t0)) mutes(1u << F_DR | 1u << F_HN);
            hld(s, 7.6, 8.8, t, t0, B_SAVE); tap(s, 8.1, t, t0, white(3));
        }
        if (str_eq(k, "funk_song")) {                    /* REC held: A B C C D C */
            static const uint8_t SQ[6] = {0, 1, 2, 2, 3, 2};
            uint32_t j;
            hld(s, 0.6, 8.6, t, t0, B_REC);
            for (j = 0; j < 6u; j++) tap(s, 1.4 + j * 1.05, t, t0, white(SQ[j]));
        }
        if (str_eq(k, "funk_arr")) {
            if (at(s, 0.0, t, t0)) { btn_down(B_SAVE); }
            if (at(s, 0.3, t, t0)) { host_enc[panel.enc[EN_K3]] += panel.dir[EN_K3]; }
            if (at(s, 0.8, t, t0)) btn_up(B_SAVE);
            if (at(s, 1.6, t, t0)) page(F_BS, "ARRANGE");
            if (at(s, 2.2, t, t0)) transport_req = 2;
            if (at(s, 2.6, t, t0)) btn_down(B_PLAY);
            if (at(s, 2.75, t, t0)) btn_up(B_PLAY);
            if (at(s, 9.0, t, t0)) host_enc[panel.enc[EN_PRESET]] += panel.dir[EN_PRESET];
            if (at(s, 11.0, t, t0)) host_enc[panel.enc[EN_PRESET]] += panel.dir[EN_PRESET];
        }
        if (str_eq(k, "dnb_gen")) {
            if (at(s, 0.0, t, t0)) { transport_req = 2; go_home(); }
            if (at(s, 0.4, t, t0)) host_enc[panel.enc[EN_SELECT]] += 6 * panel.dir[EN_SELECT];   /* (HOME: SELECT to GENERATOR 1) */
            if (at(s, 2.0, t, t0)) { dnb(); }
            if (at(s, 5.0, t, t0)) page(D_BS, "PRESETS");
        }
        if (str_eq(k, "dnb_parts")) {
            if (at(s, 0.0, t, t0)) { go_home(); mutes(1u << D_PD | 1u << D_DR); }
            hld(s, 1.6, 2.6, t, t0, B_SAVE); tap(s, 2.0, t, t0, white(0));
            if (at(s, 3.0, t, t0)) mutes(0x3F);
            hld(s, 4.6, 5.6, t, t0, B_SAVE); tap(s, 5.0, t, t0, white(1));
            if (at(s, 6.0, t, t0)) mutes(1u << D_BS | 1u << D_PD | (D_LD != D_BS ? 1u << D_LD : 0u));
            hld(s, 7.4, 8.4, t, t0, B_SAVE); tap(s, 7.8, t, t0, white(2));
            if (at(s, 8.8, t, t0)) mutes(0x3F & ~(1u << D_PD));
            hld(s, 10.2, 11.2, t, t0, B_SAVE); tap(s, 10.6, t, t0, white(3));
        }
        if (str_eq(k, "dnb_song")) {                     /* REC held: A B B C D B */
            static const uint8_t SQ[6] = {0, 1, 1, 2, 3, 1};
            uint32_t j;
            hld(s, 0.5, 7.8, t, t0, B_REC);
            for (j = 0; j < 6u; j++) tap(s, 1.2 + j * 1.0, t, t0, white(SQ[j]));
        }
        if (str_eq(k, "dnb_arr")) {
            if (at(s, 0.0, t, t0)) host_enc[panel.enc[EN_SELECT]] -= panel.dir[EN_SELECT];   /* (GENERATOR 1 -> ARRANGE) */
            if (at(s, 0.5, t, t0)) transport_req = 2;
            if (at(s, 0.9, t, t0)) btn_down(B_PLAY);
            if (at(s, 1.05, t, t0)) btn_up(B_PLAY);
            if (at(s, 7.0, t, t0)) host_enc[panel.enc[EN_PRESET]] += panel.dir[EN_PRESET];
            if (at(s, 9.5, t, t0)) host_enc[panel.enc[EN_PRESET]] += panel.dir[EN_PRESET];
        }
        if (str_eq(k, "demo_mutant")) {
            if (at(s, 0.0, t, t0)) { dnb(); sound(D_BS, ENGI_MUTANT, "YOY"); mutes(1u << D_DR | 1u << D_BS); page(D_BS, "EDIT 1"); }
            if (at(s, 4.0, t, t0)) { sound(D_BS, ENGI_MUTANT, "GROWL"); ui.force = 1; }
        }
        if (str_eq(k, "demo_drumx")) {
            if (at(s, 0.0, t, t0)) { sound(D_DR, ENGI_DRUM, "DRUM-X"); mutes(1u << D_DR); page(D_DR, "SOUND"); }
            if (at(s, 5.5, t, t0)) { mutes(1u << D_DR | 1u << D_BS); }
        }
        if (str_eq(k, "demo_acid") && at(s, 0.0, t, t0)) { techno(); page(A_BS, "EDIT 1"); }
        if (str_eq(k, "demo_comb") && at(s, 0.0, t, t0)) { comb_pad(); page(0, "FILTER"); }
        if (str_eq(k, "outro") && at(s, 0.0, t, t0)) { go_home(); mutes(1); }
    }
    for (s = 0; s < nsc; s++) {
        double u = t - start[s];
        if (t < start[s] || t >= start[s + 1]) continue;
        if (str_eq(key[s], "demo_mutant") && u > 6.5) { trk[D_BS].p[P_E2] = (int16_t)(50 + 77 * fmin((u - 6.5) / 3.5, 1.0)); ui.force = 1; }
        if (str_eq(key[s], "demo_acid")) {
            trk[A_BS].p[P_E4] = (int16_t)(22 + 30 * (0.5 - 0.5 * cos(u * 0.9)));
            trk[A_BS].p[P_E5] = (int16_t)(100 + 20 * (0.5 - 0.5 * cos(u * 0.6)));
            trk[A_BS].p[P_E1] = (int16_t)(30 + 50 * (0.5 - 0.5 * cos(u * 0.5)));
            if ((int)(u * FPS) % 4 == 0) ui.force = 1;
        }
        if (str_eq(key[s], "demo_comb")) {
            trk[0].p[P_FRES] = (int16_t)(20 + 100 * fmin(u / 7.0, 1.0));
            trk[0].p[P_FCUT] = (int16_t)(40 + 50 * (0.5 - 0.5 * cos(u * 0.8)));
            if ((int)(u * FPS) % 4 == 0) ui.force = 1;
        }
    }
    /* WAVE: POS breathing through the table over its scene */
    for (s = 0; s < nsc; s++)
        if (str_eq(key[s], "wt_fm") && t >= start[s] && t < start[s + 1]) {
            double u = t - start[s];
            trk[0].p[P_E1] = (int16_t)(127 * (0.5 - 0.5 * cos(u * 0.9)));
            if (u > 0.05 && (int)(u * FPS) % 6 == 0) ui.force = 1;
        }
}

static void put_screen(void)
{
    static uint8_t buf[240u * 240u * 3u];
    uint32_t i;
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t c = swap16(host_screen[i]);
        buf[3u * i] = (uint8_t)((c >> 11) * 255u / 31u);
        buf[3u * i + 1u] = (uint8_t)(((c >> 5) & 63u) * 255u / 63u);
        buf[3u * i + 2u] = (uint8_t)((c & 31u) * 255u / 31u);
    }
    fwrite(buf, 1, sizeof buf, rgb);
}
int main(int argc, char **argv)
{
    char p[512], kk[16];
    double sec, end, tprev = -1.0;
    const char *dir = argc > 1 ? argv[1] : "build/tut2";
    FILE *tl = fopen(argc > 2 ? argv[2] : "timeline.txt", "r");
    uint32_t f, total, nwav, k;
    JWT = argc > 3 ? argv[3] : 0;
    if (!tl) { fprintf(stderr, "no timeline\n"); return 1; }
    start[0] = 0;
    while (nsc < 24u && fscanf(tl, "%15s %lf", kk, &sec) == 2) { str_cpy(key[nsc], kk, 16); start[nsc + 1] = start[nsc] + sec; nsc++; }
    fclose(tl);
    end = start[nsc];
    snprintf(p, sizeof p, "%s/audio.wav", dir); wav = fopen(p, "wb");
    snprintf(p, sizeof p, "%s/screen.rgb", dir); rgb = fopen(p, "wb");
    snprintf(p, sizeof p, "%s/frames.txt", dir); frm = fopen(p, "w");
    if (!wav || !rgb || !frm) { fprintf(stderr, "cannot write in %s\n", dir); return 1; }
    ui_power_on();
    if (JWT && tu_upload(0, JWT)) fprintf(stderr, "no %s\n", JWT);
    settings.palette = UI_JIANT_INDEX; palette_set(UI_JIANT_INDEX);
    ui_rec_prefs |= PREF_SIX >> 8; rp_apply();
    go_home(); frames(60);
    total = (uint32_t)(FPS * end); nwav = (uint32_t)(FS * end);
    wav_hdr(wav, nwav);
    for (f = 0; f < total; f++) {
        double t = (double)f / FPS;
        uint32_t want = (uint32_t)((uint64_t)(f + 1u) * FS / FPS);
        events(tprev, t); tprev = t;
        while (nsamp < want && nsamp < nwav) {
            int32_t o[2 * CTL];
            int16_t s[2 * CTL];
            uint32_t i, n = CTL;
            mix_block(o, CTL);
            for (i = 1; i < CTL; i += 2u)
                scope_buf[scope_w++ & (SCOPE_N - 1u)] = (int16_t)clamp(o[2u * i], -32768, 32767);
            if (nsamp + n > nwav) n = nwav - nsamp;
            for (i = 0; i < 2u * n; i++) s[i] = (int16_t)clamp(o[i], -32768, 32767);
            fwrite(s, 2, 2u * n, wav);
            nsamp += n;
        }
        {   /* (the composer's panel) the buttons held (bit: panel label), the keys held, the knobs turned this frame */
            static int32_t pe[NE];
            uint32_t l, bm = 0, em = 0;
            for (l = 0; l < NB; l++) if ((fm1_in.buttons >> panel.btn[l]) & 1u) bm |= 1u << l;
            for (l = 0; l < NE; l++) { if (host_enc[panel.enc[l]] != pe[l]) em |= 1u << l; pe[l] = host_enc[panel.enc[l]]; }
            fprintf(frm, "%s %u %u %u\n", ui.home ? "home" : "page", bm, fm1_in.notes, em);
        }
        host_ticks += 1000000u / FPS; fm1_ms += 1000u / FPS;
        if (t < 2.5) {
            if (f == 0) { spl_anim = 1; draw_splash(); }
            splash_write((uint32_t)(t * 1000.0));
        } else {
            static int first = 1;
            if (first) { ui.force = 1; first = 0; }
            ui_input();
            ui_draw();
        }
        if (getenv("TU_DBG") && f % 30u == 0u) { printf("%5.1f", t); for (k = 0; k < NTRK; k++) printf(" T%u:%s%5d", k + 1u, trk[k].p[P_MUTE] ? "m" : " ", trk[k].peak); printf("  %s\n", ui.msg); }
        for (k = 0; k < NTRK; k++) trk[k].peak = 0;
        put_screen();
    }
    fclose(wav); fclose(rgb); fclose(frm);
    printf("%u frames, %u samples, %.2f s; dnb drums T%u bass T%u pad T%u lead T%u\n", total, nsamp, end, D_DR + 1u, D_BS + 1u, D_PD + 1u, D_LD + 1u);
    return 0;
}
