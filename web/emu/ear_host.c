/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The browser build's host part: libc, engines, voices, FX, sequencer and the recorder, in src/felucca.c's
 * order, and the few helpers web/emu/felucca_web.c uses (the presets as ui.c apply_preset_to sets them, the steps).
 * tests/hostsim.c was JIANT FM's (its engines are gone in EAR); this is what the emulator needed of it. */
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define __attribute__(x)
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "felucca_tables.h"
#include "../../firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp
static struct { volatile uint32_t notes, buttons; } fm1_in;
#include "../../firmware/src/core.h"
#include "../../firmware/src/engines.c"
#include "../../firmware/src/params.c"
#include "../../firmware/src/mod.c"
#include "../../firmware/src/voice.c"
#include "../../firmware/src/slicer.c"
#include "../../firmware/src/fx.c"
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#include "../../firmware/src/usb.c"
#include "../../firmware/src/midi_uart.c"
#include "../../firmware/src/song_chain.c"
#include "../../firmware/src/seq.c"
#include "../../firmware/src/eng_radio.c"   /* (beta78) RADIO (engines.c ENGINES[12]) */
#include "../../firmware/src/smp_rec.c"

/* preset pi of engine e on t, as ui.c apply_preset_to sets it (the extras' defaults, then the preset's MODS) */
static void host_preset(track_t *t, uint32_t e, uint32_t pi)
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};
    const engine_t *en = ENGINES[e];
    const preset_t *p;
    uint32_t i;
    t->eng_req = t->engine = (uint8_t)e;
    if (!en->npresets) {
        t->preset = 0;
        for (i = 0; i < 8u; i++)
            t->p[P_E0 + i] = en->edit[i].def;
        return;
    }
    p = &en->presets[pi % en->npresets];
    t->preset = (uint8_t)(pi % en->npresets);
    if (en->xd)
        for (i = 0; i < ear_nx(en); i++)
            t->p[EAR_X[i]] = en->xd[i].def;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = p->e[i];
    t->p[P_ATK] = p->env[0];
    t->p[P_DEC] = p->env[1];
    t->p[P_SUS] = p->env[2];
    t->p[P_REL] = p->env[3];
    t->p[P_VOICE] = PR_MONO(p) ? V_LEGATO : V_POLY;
    if (e == ENGI_DRUM)
        t->p[P_DKEYMODE] = 1;
    for (i = 0; i < 4u; i++)
        t->p[P_DIST + i] = (int16_t)(p->fx[i] ? p->fx[i] - 1 : FX_DEF[i]);
    preset_mods(t, p);
}
static void host_drums(track_t *t) { host_preset(t, ENGI_DRUM, 0); }

static void put_step(track_t *t, uint32_t i, uint32_t n, const uint8_t *notes, uint32_t time, uint32_t flags)
{
    step_t *s = &t->step[i];
    uint32_t k;
    s->n = (uint8_t)n;
    for (k = 0; k < 4u; k++)
        s->note[k] = k < n ? notes[k] : 0;
    s->time = (uint8_t)time;
    s->flags = (uint8_t)flags;
    s->vel = n ? 100 : 0;
}
