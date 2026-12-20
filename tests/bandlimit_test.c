/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* FMX and WSEQ's SAW SQR PULSE across the keyboard (clipper-fm1 #36, #50: dull from A#4 up, like a sine).
 *   HARMONICS  each wave on one FMX carrier, notes 33..108: the harmonics under 16 kHz against the ideal wave's
 *              (dB, their mean level): no step over 3 dB from one note to the next; from A4 up none below -9 dB
 *              (up to A4 the full table plays, 48 harmonics: as before)
 *   ALIASING   nothing between the harmonics above -45 dB at any note
 *   WSEQ       a SAW sequence, A4 and A#4: within 3 dB of each other
 *   bandlimit_test [-v]: -v prints every note */
#define main hostsim_main
#include "hostsim.c"
#undef main

static int fails, verbose;
static void ok(int c, const char *what)
{
    printf("bandlimit: %-96s %s\n", what, c ? "ok" : "FAIL");
    fails += !c;
}
#define NCAP (4096u * 12u)
static double cap[NCAP];
static uint32_t ncap;
static void run(uint32_t nb)
{
    static int32_t o[CTL * 2];
    uint32_t b, i;
    ncap = 0;
    for (b = 0; b < nb; b++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++)
            if (ncap < NCAP)
                cap[ncap++] = o[2 * i];
    }
}
/* the energy at f (Goertzel, Hann window) over [a, a + n) */
static double at_freq(uint32_t a, uint32_t n, double f)
{
    double w = 2 * M_PI * f / FS, c = 2 * cos(w), s1 = 0, s2 = 0;
    uint32_t i;
    for (i = a; i < a + n; i++) {
        double h = 0.5 - 0.5 * cos(2 * M_PI * (i - a) / n), s = cap[i] * h + c * s1 - s2;
        s2 = s1, s1 = s;
    }
    return s1 * s1 + s2 * s2 - c * s1 * s2;
}
static void quiet(void)
{
    uint32_t i, k;
    for (i = 0; i < NPART; i++)
        trk_all_off(&trk[i]);
    run(600);
    for (i = 0; i < NPART; i++)
        for (k = 0; k < NVOICE; k++)
            trk[i].v[k].active = trk[i].v[k].gate = 0, trk[i].v[k].stage = 0, trk[i].v[k].env = trk[i].v[k].env_out = 0;
    run(400);
}
static void dry(track_t *t)
{
    t->p[P_DIST] = t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
    t->p[P_LD_PIT] = t->p[P_LD_FLT] = t->p[P_LD_SHP] = t->p[P_LD_AMP] = 0;
    t->p[P_MWDST] = t->p[P_ATDST] = MD_OFF;
}
/* the ideal wave's harmonic k (amplitude, fundamental 1) */
static double ideal(uint32_t w, uint32_t k)
{
    if (w == FXW_SAW)
        return 1.0 / k;
    if (w == FXW_SQR)
        return k & 1u ? 1.0 / k : 0;
    return fabs(sin(M_PI * k * 0.25) / k) / sin(M_PI * 0.25);   /* PULSE 25 % */
}
#define AN 8192u
/* the harmonics below 16 kHz (but the fundamental) against the ideal's: the mean of their levels, dB (each at -40 dB
 * at worst: a missing one); the worst in-between, dB */
static void measure(uint32_t w, double f0, double *harm_db, double *alias_db)
{
    double e1 = at_freq(2048, AN, f0), sum = 0, al = 0;
    uint32_t k, n = 0;
    for (k = 2; f0 * k < 16000; k++) {
        double a = ideal(w, k);
        if (a < 0.01)
            continue;
        sum += fmax(10 * log10(at_freq(2048, AN, f0 * k) / e1 / (a * a) + 1e-12), -40), n++;
    }
    for (k = 0; f0 * k < FS / 2; k++) {              /* (between the harmonics: 1/4, 1/2, 3/4 of the way) */
        uint32_t j;
        for (j = 1; j < 4u; j++)
            if (f0 * (k + j / 4.0) < FS / 2 && f0 * (k + j / 4.0) > 30 && (j == 2u || f0 > 100))   /* (the window) */
                al = fmax(al, at_freq(2048, AN, f0 * (k + j / 4.0)) / e1);
    }
    *harm_db = n ? sum / n : 0;
    *alias_db = 10 * log10(al + 1e-15);
}

static void t_fmx(void)
{
    static const uint32_t W[3] = {FXW_SAW, FXW_SQR, FXW_PULSE};
    uint32_t wi;
    char m[200];
    for (wi = 0; wi < 3u; wi++) {
        uint32_t w = W[wi], note;
        double prev = 0, step = 0, low = 0, alias = -200;
        uint32_t stepn = 0, lown = 0;
        for (note = 33; note <= 108; note++) {
            double f0 = 440.0 * pow(2, ((int)note - 69) / 12.0), h, a;
            fmx_patch_t p = FMX_FACTORY[FMX_NFACTORY - 1u];
            track_t *t = &trk[0];
            p.op[0].wave = (uint8_t)w, p.op[0].mode = FXM_PM;
            p.op[0].adsr[0] = 0, p.op[0].adsr[1] = 0, p.op[0].adsr[2] = 127, p.op[0].adsr[3] = 20;
            quiet();
            host_preset(t, ENGI_FMX, 15);
            dry(t);
            t->p[P_E1] = 0;
            run(2);
            fmx_cur[0] = p;
            fmx_dirty[0] = 1;
            trk_note_on(t, (uint8_t)note, 100);
            run(400);
            measure(w, f0, &h, &a);
            trk_note_off(t, (uint8_t)note);
            if (verbose)
                printf("  %s note %3u %7.1f Hz: harmonics %6.2f dB, aliasing %6.1f dB\n", N_FMX_WAVE[w], note, f0, h, a);
            if (note > 33 && fabs(h - prev) > step)
                step = fabs(h - prev), stepn = note;
            if (note >= 69 && f0 * 3 < 16000 && h < low)
                low = h, lown = note;
            alias = fmax(alias, a);
            prev = h;
        }
        snprintf(m, sizeof m, "%s: harmonics from note to note, largest step %.2f dB (note %u)", N_FMX_WAVE[w], step, stepn);
        ok(step < 3.0, m);
        snprintf(m, sizeof m, "%s: from A4 up, harmonics against the ideal wave's, lowest %.2f dB (note %u)", N_FMX_WAVE[w], low, lown);
        ok(low > -9.0, m);
        snprintf(m, sizeof m, "%s: no aliasing between the harmonics (worst %.1f dB)", N_FMX_WAVE[w], alias);
        ok(alias < -45.0, m);
    }
}

/* WSEQ: MINOR (all SAW), filter wide open, no fade: A4 and A#4's first step */
static double wseq_at(uint32_t note)
{
    track_t *t = &trk[0];
    double f0 = 440.0 * pow(2, ((int)note - 69) / 12.0), h, a;
    quiet();
    host_preset(t, ENGI_WSEQ, 0);
    dry(t);
    t->p[P_ED_FLT] = 0;
    t->p[P_ATK] = 0, t->p[P_SUS] = 127, t->p[P_REL] = 10;
    t->p[P_E0] = 4, t->p[P_E1] = 127, t->p[P_E2] = 0, t->p[P_E3] = 0, t->p[P_E4] = 0;
    t->p[P_E5] = 64, t->p[P_E6] = 127, t->p[P_E7] = 0;
    song.g[G_BPM] = 120;
    trk_note_on(t, (uint8_t)note, 100);
    run(400);
    measure(FXW_SAW, f0, &h, &a);
    trk_note_off(t, (uint8_t)note);
    if (verbose)
        printf("  WSEQ SAW note %u: harmonics %.2f dB, aliasing %.1f dB\n", note, h, a);
    return h;
}

int main(int argc, char **argv)
{
    uint32_t i;
    char m[200];
    double a, b;
    verbose = argc > 1 && !strcmp(argv[1], "-v");
    host_tracks_init();
    for (i = 0; i < NPART; i++)
        host_preset(&trk[i], i ? 1u : ENGI_FMX, 0);
    tugboat_proj_neutral();
    trk[1].p[P_LYMODE] = LY_OFF;
    t_fmx();
    a = wseq_at(69), b = wseq_at(70);
    snprintf(m, sizeof m, "WSEQ SAW: A4 and A#4 as bright (harmonics %.2f and %.2f dB)", a, b);
    ok(fabs(a - b) < 3.0, m);
    printf("bandlimit: %s\n", fails ? "FAILED" : "all ok");
    return fails != 0;
}
