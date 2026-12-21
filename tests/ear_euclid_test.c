/* (EAR, from JIANT V10.9.08) EUCLID a modifier of the user's sequence: ROTATE STEPS HITS on a recorded melody and kit, back whole.
 *   cc -O1 -w -DFELUCCA_VERSION=\"t\" -Ibuild/gen -Ifirmware/src -Iweb/emu -DFELUCCA_WEB_EDITOR=1 -o build/host/ear_euclid_test tests/ear_euclid_test.c -lm */
#include "felucca_web.c"
#include <stdio.h>
static int bad;
static void ck(const char *n, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", n); bad += !ok; }
static uint32_t lanes(const step_t *s) { return step_lanes_of(&trk[0], s); }
int main(void)
{
    static const uint8_t NT[4] = {60, 64, 67, 72};
    step_t was[NSTEP];
    uint32_t i, n, c, r;
    track_t *d = &trk[0], *m = &trk[1];
    int ok;
    web_boot();
    for (i = 0; i < 200; i++) web_render(128);
    set_engine_of(d, ENGI_DRUM); apply_preset_to(d, 0);
    set_engine_of(m, 8); apply_preset_to(m, 0);
    trk_live = trk_live < 2 ? 2 : trk_live;
    /* melody */
    song.sel = 1;
    for (i = 0; i < NSTEP; i++) step_clear(&m->step[i]);
    for (i = 0; i < 4u; i++) { step_t *q = &m->step[i * 4u]; q->time = ST_NOTE; q->n = i ? 1 : 3; q->vel = (uint8_t)(60 + i * 20); q->note[0] = NT[i]; q->note[1] = 67; q->note[2] = 71; }
    ST_MICRO_SET(&m->step[4], 9);
    m->step[9].time = ST_TIE;
    m->p[P_SLEN] = 16;
    memcpy(was, m->step, sizeof was);
    eu_put(EK_M0 + 3u, 30);
    ok = memcmp(was, m->step, sizeof was) != 0;
    eu_put(EK_M0 + 3u, 0);
    ok &= !memcmp(was, m->step, sizeof was) && m->p[P_SLEN] == 16;
    ck("melody: VARY 30 then 0, the sequence back whole", ok);
    eu_put(EK_ROT, 3);
    for (i = 0, ok = m->p[P_SLEN] == 16; i < 16u; i++) ok &= !memcmp(&m->step[(i + 3u) % 16u], &was[i], sizeof was[i]);
    eu_put(EK_ROT, 0);
    ok &= !memcmp(was, m->step, sizeof was);
    ck("melody: ROTATE 3 turns the steps whole, 0 back", ok);
    eu_put(EK_HITS, 2);
    for (i = n = 0; i < 16u; i++) n += m->step[i].time == ST_NOTE;
    ok = n == 2u && !memcmp(&m->step[0], &was[0], sizeof was[0]) && !memcmp(&m->step[8], &was[8], sizeof was[0]) && m->step[9].time == ST_TIE;
    eu_put(EK_HITS, 6);
    for (i = n = c = 0; i < 16u; i++) if (m->step[i].time == ST_NOTE) { n++; c += memchr(NT, m->step[i].note[0], 4) != 0; }
    ok &= n == 6u && c == 6u;
    eu_put(EK_HITS, 4);
    ok &= !memcmp(was, m->step, sizeof was) && eu[1].l[0].h == 4u;
    ck("melody: HITS 2 thins, 6 copies notes, 4 back", ok);
    eu_put(EK_STEPS, 8);
    ok = m->p[P_SLEN] == 8 && !memcmp(was, m->step, 8 * sizeof was[0]) && eu[1].l[0].h == 2u;
    eu_put(EK_STEPS, 32);
    for (i = 0, ok &= m->p[P_SLEN] == 32; i < 32u; i++) ok &= !memcmp(&m->step[i], &was[i % 16u], sizeof was[0]);
    eu_put(EK_STEPS, 16);
    ok &= !memcmp(was, m->step, sizeof was) && eu[1].l[0].h == 4u;
    ck("melody: STEPS 8 cuts, 32 repeats, 16 back", ok);
    /* kit */
    song.sel = 0;
    for (i = 0; i < NSTEP; i++) step_clear(&d->step[i]);
    for (i = 0; i < 16u; i += 4u) grid_hit(d, i, (i % 8u) ? DV_SNARE : DV_KICK, 1);
    grid_hit(d, 2, DV_HATC, 1); grid_hit(d, 10, DV_HATC, 1);
    d->p[P_SLEN] = 16;
    eu_of(0)->lane = 0; eu_put(EK_M0 + 3u, 0);
    memcpy(was, d->step, sizeof was);
    eu_put(EK_ROT, 4);
    for (i = 0, ok = 1; i < 16u; i++) ok &= lanes(&d->step[(i + 4u) % 16u]) == lanes(&was[i]);
    eu_put(EK_ROT, 0);
    ok &= !memcmp(was, d->step, sizeof was);
    ck("kit: ROTATE 4 turns it, 0 back", ok);
    eu_put(EK_HITS, 50);
    for (r = 0, ok = 1; r < 3u; r++) {
        static const uint8_t LN[3] = {DV_KICK, DV_SNARE, DV_HATC};
        for (i = n = 0; i < 16u; i++) n += (lanes(&d->step[i]) >> LN[r]) & 1u;
        ok &= n == 1u;
    }
    eu_put(EK_HITS, 100);
    ok &= !memcmp(was, d->step, sizeof was);
    ck("kit: ALL HITS% 50 halves every lane, 100 back", ok);
    eu[0].lane = 1u + DV_SNARE;
    eu_put(EK_HITS, 4);
    for (i = n = c = 0; i < 16u; i++) { n += (lanes(&d->step[i]) >> DV_SNARE) & 1u; c += (lanes(&d->step[i]) & ~(1u << DV_SNARE)) != (lanes(&was[i]) & ~(1u << DV_SNARE)); }
    ok = n == 4u && c == 0u;
    eu_put(EK_HITS, 2);
    ok &= !memcmp(was, d->step, sizeof was);
    eu[0].lane = 0;
    ck("kit: a lane's HITS 4 its own only, 2 back", ok);
    song.sel = 1;
    m->step[0].note[0] = 62; eu_put(EK_M0 + 3u, 10);
    ok = eu_bk_k == 1u;
    song.sel = 0;
    eu_put(EK_ROT, 5);
    ok &= eu_bk_k == 0u;
    eu_put(EK_ROT, 0);
    ok &= !memcmp(was, d->step, sizeof was) && d->p[P_SLEN] == 16;
    ck("copy taken by another track: back on the kit, EUCLID takes what it has", ok);
    for (i = 0; i < NSTEP; i++) step_clear(&trk[2].step[i]);
    song.sel = 2; eu_put(EK_HITS, 5);
    for (i = n = 0; i < 16u; i++) n += trk[2].step[i].time == ST_NOTE;
    ck("empty track: EUCLID generates as before (HITS 5)", n == 5u);
    printf(bad ? "%d FAILED\n" : "all ok\n", bad);
    return bad != 0;
}
