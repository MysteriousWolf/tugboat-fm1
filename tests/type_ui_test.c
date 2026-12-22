/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: engines of one kind as one, with a TYPE (firmware/src/eng_group.c, ui_synth.c type_change), on the harness of
 * tests/ui_pages_test.c.
 *   GROUPS   every engine is in the ENG knob's list once, itself or in one group; the engine numbers as they were
 *   ENG      goes through all of them; the PRESETS filter shows a group's sounds of every type
 *   TYPE     every factory sound of a group to every other type and back: the same sound, bit for bit; what is not the
 *            engine's own untouched; CUT, RES, the wave go over; changed in between: from there; UNDO goes back
 *   FM       FM6 -> FMX: the DX7 patch as it plays; a bank slot stays that slot
 *   MATRIX   a slot on an engine's own value follows it by name, or goes off
 *   LEVEL    a chord on every type: about as loud
 *   screens: DIR/type-*.ppm */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

static void ok(int c, const char *what) { check(c, what); }
static void go_page(const char *t)
{
    uint32_t i;
    for (i = 0; i < NPAGES && strcmp(PAGES[i].title, t); i++)
        ;
    open_family(PAGES[i].fam);
    ui.page = (uint8_t)i;
    ui.fam_last[PAGES[i].fam] = (uint8_t)i;
    page_entered();
    ui.force = 1;
    frame();
}
static void knob(uint32_t k, int32_t s) { encs[panel.enc[EN_K1 + k]] = s; frame(); }
static void load(uint32_t e, uint32_t pi)
{
    set_engine_of(&trk[0], e);
    apply_preset_to(&trk[0], pi);
    trk[0].engine = trk[0].eng_req;
    hy_block(&trk[0]);
    fmx_reload = 0;
    fmx_slot_seen[0] = 0;
    if (e == ENGI_FMX)
        fmx_block(&trk[0]);
    fm6_poll();
    frames(2);
}

int main(int argc, char **argv)
{
    static uint8_t seen[NENGINES];
    track_t *t = &trk[0];
    uint32_t i, j, k, g, n, good, rest;
    hist_t a, b;
    outdir = argc > 1 ? argv[1] : "build/host";
    bank_resolve();
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], i ? 1u : 0u); apply_preset_to(&trk[i], 0); trk[i].engine = trk[i].eng_req; }
    tugboat_proj_neutral();
    go_home(); ui.force = 1; frames(4);

    for (g = 0; g < NELEM(ENG_GROUPS); g++)
        for (k = 0; k < ENG_GROUPS[g].n; k++)
            seen[ENG_GROUPS[g].e[k]]++;
    for (i = n = 0, good = 1; i < NENGINES; i++) {
        good &= seen[i] <= 1u && eng_base(eng_base(i)) == eng_base(i);
        n += eng_base(i) == i;
    }
    ok(good && n == 17u && NENGINES == 23, "GROUPS: 23 engines as 17, each in one group at most");

    load(0, 0);
    go_page("ENGINE");
    memset(seen, 0, sizeof seen);
    knob(0, -30);
    for (i = 0; i < n; i++) {
        seen[t->eng_req]++;
        ui.force = 1; frame();
        if (i == 0) ppm("type-analog");
        knob(0, 1);
    }
    for (i = 0, good = 1; i < NENGINES; i++)
        good &= seen[i] >= (eng_base(i) == i);
    ok(good, "ENG: one knob goes through every engine");

    for (g = 0; g < NELEM(ENG_GROUPS); g++) {
        uint32_t all = 0, total, q, x, nf;
        br_eng = ENG_GROUPS[g].e[0];
        preset_pos(&total);
        { uint32_t f[FAV_N]; nf = fav_list(f); }
        for (q = nf; q < total; q++)
            if (preset_at(q, &x) < NENGINES && eng_base(preset_at(q, &x)) == br_eng)
                all++;
        for (k = 0, n = 0; k < ENG_GROUPS[g].n; k++)
            n += ENGINES[ENG_GROUPS[g].e[k]]->npresets;
        ok(br_count(&x) == all && all == n, "PRESETS: the filter shows every type's sounds");
    }
    br_eng = BR_ALL;

    good = rest = 1; n = 0;
    for (g = 0; g < NELEM(ENG_GROUPS); g++)
        for (k = 0; k < ENG_GROUPS[g].n; k++)
            for (i = 0; i < ENGINES[ENG_GROUPS[g].e[k]]->npresets; i++)
                for (j = 0; j < ENG_GROUPS[g].n; j++) {
                    uint32_t q, e = ENG_GROUPS[g].e[k], to = ENG_GROUPS[g].e[j];
                    if (j == k)
                        continue;
                    load(e, i);
                    hist_take(&a);
                    type_change(to);
                    for (q = 0; q < P_E0; q++) {
                        int dst = q == P_ED_FX;
                        for (uint32_t m = 0; m < MX_SLOTS; m++)
                            dst |= q == mx_pid(m) + 1u;
                        rest &= dst || t->p[q] == a.s.p[q];
                    }
                    for (q = 0; q < 8u; q++) {
                        const param_desc_t *d = &ENGINES[to]->edit[q];
                        rest &= t->p[P_E0 + q] >= d->min && t->p[P_E0 + q] <= d->max;
                    }
                    rest &= t->eng_req == to && t->preset == PRESET_NONE;
                    type_change(ENG_GROUPS[g].e[(j + 1u) % ENG_GROUPS[g].n]);   /* (on through a third one) */
                    type_change(e);
                    hist_take(&b);
                    good &= hist_same(&a, &b) && b.s.preset == a.s.preset && b.s.p[P_ED_FX] == a.s.p[P_ED_FX];
                    n++;
                }
    printf("type: %u changes\n", n);
    ok(rest, "TYPE: envelopes, LFOs, FX and the rest untouched, the engine's values in range");
    ok(good, "TYPE there and back, through a third type too: the same sound");

    load(0, 0);
    t->p[P_E0] = 1, t->p[P_E4] = 47, t->p[P_E5] = 71;
    go_page("ENGINE");
    knob(1, 1);
    ok(t->eng_req == ENGI_HYBRID && t->p[P_E3] == (int32_t)HY_INIT && HY_FACTORY[HY_INIT].flt[0].cut + t->p[P_E0] == 47, "VA to HYBRID: its INIT patch, CUT where it was");
    hy_slot_seen[0] = 0; hy_block(t);
    knob(1, 1);
    ok(t->eng_req == ENGI_JUNO && t->p[P_E0] == JW_PLS && t->p[P_E5] == 47 && t->p[P_E6] == 71, "on to JUNO: the wave, CUT and RES of the first sound");
    ui.force = 1; frame(); ppm("type-juno");
    knob(1, 1);
    ok(t->eng_req == 6u && t->p[P_E0] == 1 && t->p[P_E5] == 47 && t->p[P_E6] == 71, "on to TRIO: the same");
    t->p[P_E5] = 90;
    knob(1, -3);
    ok(t->eng_req == 0u && t->p[P_E4] == 90 && t->p[P_E0] == 1, "changed on TRIO, back to VA: with the change");
    frames(70);
    hist_step(-1);
    ok(t->eng_req == 6u, "UNDO: the type before");

    load(0, 0);
    t->p[P_M1SRC] = 1, t->p[P_M1DST] = MT_E1 + 4, t->p[P_M1AMT] = 20;   /* CUT */
    t->p[P_M2SRC] = 1, t->p[P_M2DST] = MT_E1 + 6, t->p[P_M2AMT] = 20;   /* DRV */
    type_change(ENGI_JUNO);
    ok(t->p[P_M1DST] == MT_E1 + 5 && t->p[P_M2DST] == MT_OFF && t->p[P_M1AMT] == 20, "MATRIX: a slot on CUT follows it, one on DRV goes off");

    load(ENGI_FM6, 3);
    t->p[P_E1] = 2;                                     /* FB */
    {
        uint8_t v[FP_SIZE + 1u];
        fmx_patch_t want;
        memcpy(v, fm6_patch[0], sizeof v);
        v[FP_FB] = (uint8_t)clamp(v[FP_FB] + 2, 0, 7);
        fmx_from_dx7(v, &want);
        type_change(ENGI_FMX);
        ok(t->eng_req == ENGI_FMX && !memcmp(&want, &fmx_cur[0], sizeof want), "FM6 to FMX: the DX7 patch, its FB value in it");
        t->engine = ENGI_FMX;
        fmx_block(t);
        ok(!memcmp(&want, &fmx_cur[0], sizeof want), "... and it stays (not PTCH's own)");
    }
    load(ENGI_FM6, 0);
    t->p[P_E7] = FM6_NFACTORY + 5;
    fm6_poll();
    type_change(ENGI_FMX);
    ok(t->p[P_E0] == FMX_NFACTORY + 5, "a bank patch: the same slot on FMX");

    /* LEVEL: a chord on every type of the first sounds of each: about as loud, never off the scale */
    {
        double lo = 99, hi = -99;
        for (g = 0; g < NELEM(ENG_GROUPS); g++)
            for (k = 0; k < ENG_GROUPS[g].n; k++)
                for (i = 0; i < 4u; i++)
                    for (j = 0; j < ENG_GROUPS[g].n; j++) {
                        static double ref;
                        double e = 0, db;
                        uint32_t q, x, m = 0;
                        int32_t o[CTL * 2];
                        if (j && j == k)
                            continue;
                        load(ENG_GROUPS[g].e[k], i);
                        if (j) type_change(ENG_GROUPS[g].e[j == k ? 0u : j == 0u ? 0u : j]);
                        frames(20);
                        t->p[P_AMODE] = 0;
                        trk_note_on(t, 48, 100); trk_note_on(t, 55, 100); trk_note_on(t, 64, 100);
                        for (q = 0; q < 1600u; q++) {
                            mix_block(o, CTL);
                            for (x = 0; x < CTL; x++) e += (double)o[2 * x] * o[2 * x], m++;
                        }
                        trk_all_off(t);
                        frames(60);
                        db = 10 * log10(e / m + 1);
                        if (!j) { ref = db; continue; }
                        if (getenv("VERBOSE")) printf("  %s %u -> %s %+.1f dB\n", ENGINES[ENG_GROUPS[g].e[k]]->name, i, ENGINES[ENG_GROUPS[g].e[j]]->name, db - ref);
                        lo = db - ref < lo ? db - ref : lo, hi = db - ref > hi ? db - ref : hi;
                    }
        printf("type: levels %+.1f .. %+.1f dB\n", lo, hi);
        ok(lo > -18 && hi < 12, "LEVEL: about as loud on every type");
    }
    printf(fails ? "type: %d FAILED\n" : "type: all passed\n", fails);
    return fails != 0;
}
