/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.31) MUTANT's engine 13 in the stores: of before MUTANT (ADD's: a project below PROJ_MUTANT, a user preset
 * not UP_VER_MT) ANALOG's first; a MUTANT track's project written with PROJ_MUTANT and loaded as MUTANT */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static int bad;
static void mok(int c, const char *w) { printf("mutant store: %-90s %s\n", w, c ? "ok" : "FAIL"); bad += !c; }
int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    ui_power_on();
    {   /* ADD's 13 of before, MUTANT's of now */
        static project_t q;
        project_capture(&q);
        q.t[1].engine = ENGI_MUTANT; q.t[1].p[P_E0] = 3; q.phys = 4;   /* (PROJ_WAVE: before MUTANT) */
        proj_add_old(&q);
        mok(q.t[1].engine == ENGI_ANALOG && q.t[1].preset == 0 && q.t[1].p[P_E0] == ENGINES[ENGI_ANALOG]->presets[0].e[0],
            "a project of before MUTANT: its engine 13 ADD's, ANALOG's first preset");
        set_engine_of(&trk[1], ENGI_MUTANT);
        project_capture(&q);
        mok(q.phys == PROJ_MUTANT && q.t[1].engine == ENGI_MUTANT, "a project with a MUTANT track: PROJ_MUTANT");
        proj_add_old(&q);
        mok(q.t[1].engine == ENGI_MUTANT, ".. and loaded as MUTANT");
    }
    {
        up_rec_t r;
        memset(&r, 0, sizeof r);
        r.used = UP_USED; r.ver = UP_VER; r.engine = ENGI_MUTANT; r.np = P_COUNT; r.name[0] = 'A';
        up_migrate(&r);
        mok(r.engine == ENGI_SAMPLE, "a user preset of engine 13 not UP_VER_MT: ADD's (a retired engine's: ANALOG)");
        r.ver = UP_VER_MT; r.engine = ENGI_MUTANT;
        up_migrate(&r);
        mok(r.engine == ENGI_MUTANT && up_valid(&r), "a UP_VER_MT one: MUTANT's, valid");
    }
    printf(bad ? "mutant store: %d FAILED\n" : "mutant store: all passed\n", bad);
    return bad != 0;
}
