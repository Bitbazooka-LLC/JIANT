/* SPDX-License-Identifier: GPL-3.0-only
 * Render a small set of current manual screens with the public firmware's UI.
 * Reuse the scene setup and drawing code; the renderer's test main is not called. */
#define main ui_render_unused_main
#include "ui_render.c"
#undef main

int main(int argc, char **argv)
{
    static const struct { const char *file; uint32_t sec; const char *page; } scenes[] = {
        {"home", SEC_HOME, "ECOSYSTEM"}, {"home_life", SEC_HOME, "LIFE"},
        {"home_macros", SEC_HOME, "MACROS"}, {"home_being", SEC_HOME, "BEING"},
        {"home_visual", SEC_HOME, "VISUAL"}, {"save_arrange", SEC_HOME, "ARRANGE"},
        {"gen_explore", SEC_HOME, "GENERATOR 1"}, {"gen_parts", SEC_HOME, "GENERATOR 2"},
        {"gen_lead", SEC_HOME, "GENERATOR 3"}, {"gen_song", SEC_HOME, "GENERATOR 4"},
        {"save_project", SEC_SAVE, "PART SLOTS"}, {"save_library", SEC_SAVE, "PROJECTS"},
        {"save_tools", SEC_SAVE, "TOOLS"}, {"save_sound", SEC_SAVE, "USER"},
        {"save_presets", SEC_SAVE, "PRESETS"}, {"clay", SEC_SEQ, "DRONE CLAY"},
        {"lente_step_comp", SEC_SEQ, "STEP FX"}, {"lente_step_comp2", SEC_SEQ, "STEP FX 2"},
        {"mseq", SEC_LFO, "MOD SEQ"}, {"mseq2", SEC_LFO, "MOD SEQ 2"},
    };
    unsigned i;
    if (argc != 2) return 2;
    ut_vis = 1;
    for (i = 0; i < sizeof scenes / sizeof scenes[0]; ++i) {
        setup(S_SAVE_PROJ);
        if (!nav_put(scenes[i].sec, scenes[i].page)) {
            fprintf(stderr, "Manual screen not found: %s\n", scenes[i].page);
            return 1;
        }
        pal(UI_JIANT_INDEX);
        ui_scope = 0;
        draw(S_SAVE_PROJ);
        write_ppm(argv[1], "JIANT", scenes[i].file);
    }
    return 0;
}
