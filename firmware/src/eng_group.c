/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: engines that do the same job, as one engine with a TYPE (EDIT > ENGINE: ENG, TYPE):
 *   ANALOG  VA, HYBRID, JUNO, TRIO        PHASE  CZ, VPS
 *   FM      FM6 (DX7), FMX (any routing)  WAVE   TABLE, WSEQ
 * The engine numbers stay as they are (projects, user presets, favourites and the editor store them): a group is a
 * name over some of them, and every sound made with any of them plays as it did. TYPE takes the sound along
 * (ui_synth.c type_change). */
#ifndef UI_SMALL
#define UI_SMALL                /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
#define PRESET_NONE 0xFEu       /* track_t.preset: a sound that is no factory preset (0xFF is taken: project.c) */
typedef struct {
    const char *name;
    uint8_t n, e[4];             /* the engines; e[0] stands for the group */
    const char *type[4];
} eng_group_t;
#if TUGBOAT_SYNTH
static const eng_group_t ENG_GROUPS[] = {
    {"ANALOG", 4, {0, ENGI_HYBRID, ENGI_JUNO, 6}, {"VA", "HYBRID", "JUNO", "TRIO"}},
    {"FM", 2, {ENGI_FM6, ENGI_FMX}, {"FM6", "FMX"}},
    {"PHASE", 2, {2, ENGI_VPS}, {"CZ", "VPS"}},
    {"WAVE", 2, {ENGI_WAVE, ENGI_WSEQ}, {"TABLE", "WSEQ"}},
};
/* the group of engine e and its place in it; 0: an engine of its own */
UI_SMALL static const eng_group_t *eng_group(uint32_t e, uint32_t *at)
{
    uint32_t g, k;
    for (g = 0; g < NELEM(ENG_GROUPS); g++)
        for (k = 0; k < ENG_GROUPS[g].n; k++)
            if (ENG_GROUPS[g].e[k] == e) {
                if (at)
                    *at = k;
                return &ENG_GROUPS[g];
            }
    return 0;
}
#else
UI_SMALL static const eng_group_t *eng_group(uint32_t e, uint32_t *at) { (void)e; (void)at; return 0; }
#endif
/* the engine that stands for e's group (e itself without one), and the name the lists show for it */
UI_SMALL static uint32_t eng_base(uint32_t e)
{
    const eng_group_t *g = eng_group(e, 0);
    return g ? g->e[0] : e;
}
/* engine e has a place of its own in the list of engines (cur: the one playing, there even when its module is not) */
#if FELUCCA_MODULES
UI_SMALL static int eng_listed(uint32_t e, uint32_t cur)
{
    if (e >= ENGI_MOD && ENGINES[e % NENGINES] == &ENG_NONE && e != cur)
        return 0;
    return eng_base(e) == e;
}
#else
#define eng_listed(e, cur) (eng_base(e) == (e))
#endif
UI_SMALL static const char *eng_label(uint32_t e)
{
    const eng_group_t *g = eng_group(e, 0);
    return g ? g->name : ENGINES[e % NENGINES]->name;
}
/* the name of engine e's preset k */
UI_SMALL static const char *preset_name(uint32_t e, uint32_t k)
{
    const engine_t *en = ENGINES[e % NENGINES];
    return k == PRESET_NONE ? "NEW SOUND" : en->npresets ? en->presets[k % en->npresets].name : en->name;
}
