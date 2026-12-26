/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 The Tugboat authors */
/* 26.1: the matrix on the effects, NEXT, and FX PATH (TUGBOAT_SYNTH 1).
 *   MATRIX    every effect destination changes the sound and comes back to it bit for bit when its AMT is 0 again;
 *             the knobs' own values untouched; NEXT: the wheel at 0 leaves the next slot nothing, at 127 all of it;
 *             ATK from the velocity; LFO 1's rate; the feedback still moves after the note is gone
 *   ORDER     DIST, INSERT, FILTER in the six orders: six sounds, bounded; with one of them on, the order is nothing
 *   CHAIN     C>D: the delay sounds with its send at 0; D>R, C>D>R, C>R, R>D the same for theirs; full feedback bounded
 *   CLICKS    the order, the chain and a fast LFO on each effect under a held chord: no crack
 *   STORES    all of it kept by a project and a user preset; as an older version reads them: its new slots OFF; stores
 *             of an older version: the defaults */
#define main hostsim_main
#include <stddef.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "hostsim.c"
#undef main
#define PROJ_HOST 1
static const uint8_t TRK_DEF[NPART][2] = {{ENGI_HYBRID, 0}, {1, 0}, {4, 5}};
static uint32_t trk_def_engine(uint32_t i) { return i < NPART ? TRK_DEF[i][0] : 0u; }
#include "../firmware/src/project.c"
#define UP_HOST 1
#include "../firmware/src/upreset.c"

static int fails;
static void ok(int c, const char *what)
{
    printf("route: %-100s %s\n", what, c ? "ok" : "FAIL");
    fails += !c;
}
#define NCAP (CTL * 3000u)
/* each render in a process of its own, from the same start (random phases, tails, the mixer's glides): what it leaves is
 * in memory they share */
static struct shared {
    int32_t l[NCAP], r[NCAP], ref[NCAP], snd[6][CTL * 400];
    uint32_t n;
    double v[4];
} *sh;
#define cl sh->l
#define cr sh->r
#define ref_l sh->ref
#define ncap sh->n
#define ALONE(...) do { pid_t pid_; int st_ = 0; fflush(stdout); pid_ = fork(); \
    if (!pid_) { __VA_ARGS__; fflush(stdout); _exit(0); } \
    if (pid_ < 0 || waitpid(pid_, &st_, 0) != pid_ || st_) ok(0, "a render that crashed"); } while (0)
static void run(uint32_t nb)
{
    static int32_t o[CTL * 2];
    uint32_t b, i;
    ncap = 0;
    for (b = 0; b < nb; b++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL && ncap < NCAP; i++)
            cl[ncap] = o[2 * i], cr[ncap++] = o[2 * i + 1];
    }
}
static double rms(uint32_t a, uint32_t n)
{
    double e = 0;
    uint32_t i;
    for (i = a; i < a + n && i < ncap; i++)
        e += (double)cl[i] * cl[i] + (double)cr[i] * cr[i];
    return sqrt(e / (2.0 * n));
}
static int32_t peak(void)
{
    int32_t m = 0;
    uint32_t i;
    for (i = 0; i < ncap; i++) {
        int32_t a = abs(cl[i]), b = abs(cr[i]);
        m = a > m ? a : m, m = b > m ? b : m;
    }
    return m;
}
static int32_t d2max(void)                           /* what a click leaves (tests/clean_test.c) */
{
    int32_t mx = 0;
    uint32_t i;
    for (i = 2; i < ncap; i++) {
        int32_t a = abs(cl[i] - 2 * cl[i - 1] + cl[i - 2]), b = abs(cr[i] - 2 * cr[i - 1] + cr[i - 2]);
        mx = a > mx ? a : mx, mx = b > mx ? b : mx;
    }
    return mx;
}
static void clear_tails(void)
{
    memset(&fx, 0, sizeof fx);
    memset(cho_buf, 0, sizeof cho_buf), memset(dly_buf, 0, sizeof dly_buf);
    memset(rev_line, 0, sizeof rev_line), memset(rev_ap, 0, sizeof rev_ap);
    memset(fd_g, 0, sizeof fd_g), memset(fd_wet, 0, sizeof fd_wet);
    memset(ins, 0, sizeof ins), memset(tflt, 0, sizeof tflt), memset(jc, 0, sizeof jc);
    memset(&lim_dac, 0, sizeof lim_dac), lim_dac.env = LIM_T, lim_dac.g = 32768;
    pl.ready = 0;
}
static track_t *fresh(void)                          /* ANALOG, plain, dry */
{
    track_t *t = &trk[0];
    uint32_t i;
    host_tracks_init();
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (i = 0; i < NPART; i++)
        memset(trk[i].mm, 0, sizeof trk[i].mm), trk[i].mm_on = 0;
    clear_tails();
    memset(part_ctl, 0, sizeof part_ctl);
    host_preset(t, 0, 0);
    for (i = 0; i < P_E0; i++)
        t->p[i] = TP[i].def;
    t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
    t->p[P_SUS] = 127, t->p[P_REL] = 30;
    t->p[P_MWDST] = MD_OFF, t->p[P_ATDST] = MD_OFF;     /* (the wheel: only the matrix's) */
    return t;
}
static void slot(track_t *t, uint32_t k, int s, int d, int a)
{
    uint32_t id = mx_pid(k);
    t->p[id] = (int16_t)s, t->p[id + 1u] = (int16_t)d, t->p[id + 2u] = (int16_t)a;
}
static void chord(track_t *t) { trk_note_on(t, 48, 100), trk_note_on(t, 55, 100), trk_note_on(t, 64, 100); }
static double differs(void)                          /* the capture against ref_l */
{
    double d = 0;
    uint32_t i;
    for (i = 0; i < ncap; i++)
        d += fabs((double)cl[i] - ref_l[i]);
    return d / ncap;
}

static void fx_on(track_t *t)                        /* all of the effects on, half way */
{
    t->p[P_DIST] = 40, t->p[P_ITYPE] = 7 /* a swept one */, t->p[P_IA] = 60, t->p[P_IB] = 60, t->p[P_IC] = 40, t->p[P_IMIX] = 60;
    t->p[P_TFLT] = -20, t->p[P_CHOR] = 50, t->p[P_DLY] = 50, t->p[P_REV] = 50;
}
#define REF() memcpy(ref_l, cl, sizeof ref_l)
static int same_knobs(const int16_t *keep, const track_t *t) { return !memcmp(keep, t->p, sizeof t->p); }
static void test_dest(void)
{
    uint32_t d;
    char b[120];
    ALONE(track_t *t = fresh(); fx_on(t); chord(t); run(2400); REF());
    ALONE(track_t *t = fresh(); fx_on(t); chord(t); run(2400));
    ok(differs() == 0, "(the same sound twice: the same samples)");
    ALONE(track_t *t = fresh(); fx_on(t); slot(t, 0, MS_MW, MT_DIST, 0); slot(t, 1, MS_LFO1, MT_REV, 0);
          part_ctl[0].mw = 100; chord(t); run(2400));
    ok(differs() == 0, "MATRIX > the effects with AMT 0: as no slot, bit for bit");
    for (d = MT_FX; d < MT_COUNT; d++) {
        ALONE(track_t *t = fresh(); int16_t keep[P_COUNT]; fx_on(t);
              if (d == MT_FILT) slot(t, 0, MS_VEL, (int)d, -40); else slot(t, 0, MS_MW, (int)d, 63), part_ctl[0].mw = 100;
              memcpy(keep, t->p, sizeof keep); chord(t); run(2400); sh->v[0] = same_knobs(keep, t));
        snprintf(b, sizeof b, "MATRIX > %s: heard (a mean of %.0f), bounded, the knobs as they were", N_MDST[d], differs());
        ok(differs() > 20 && peak() <= 32767 && sh->v[0], b);
    }
    ALONE(track_t *t = fresh(); fx_on(t); slot(t, 0, MS_MW, MT_DIST, 63); part_ctl[0].mw = 127; chord(t); run(300);
          ok(t->mm_on && t->mm[MT_DIST - MT_FX] > 100, "MATRIX > DRIVE: the wheel up: all of it");
          sh->v[0] = fails; slot(t, 0, 0, 0, 0); run(60);
          ok(!t->mm_on && !t->mm[MT_DIST - MT_FX], "MATRIX > DRIVE: the slot off: back to the knob, nothing runs");
          sh->v[0] = fails);
    fails = (int)sh->v[0];
    ALONE(track_t *t = fresh(); t->p[P_DLY] = 100; song.g[G_DFDBK] = 0; slot(t, 0, MS_MW, MT_DFDBK, 63);
          trk_note_on(t, 60, 100); run(200); trk_all_off(t); run(600); part_ctl[0].mw = 127; run(30);
          sh->v[0] = t->mm[MT_DFDBK - MT_FX]);
    ok(sh->v[0] > 100, "MATRIX > FDBK: moved by the wheel with no note sounding");
}
static void next_case(int ks, int kd, int wheel)     /* the wheel > NEXT in slot ks (-1: none), LFO 2 > PITCH in kd (-1) */
{
    ALONE(track_t *t = fresh(); t->p[P_L2RATE] = 80; part_ctl[0].mw = (uint8_t)wheel;
          if (ks >= 0) slot(t, (uint32_t)ks, MS_MW, MT_NEXT, 63);
          if (kd >= 0) slot(t, (uint32_t)kd, MS_LFO2, MT_PITCH, 30);
          chord(t); run(600));
}
static void test_next(void)
{
    double full, plain;
    next_case(-1, -1, 0), REF();
    next_case(2, 3, 0);
    ok(differs() == 0, "NEXT, the wheel at 0: the next slot gives nothing, bit for bit");
    next_case(5, 6, 0);
    ok(differs() == 0, "NEXT from slot 6 to slot 7 (the two halves of the matrix)");
    next_case(2, 4, 0);
    ok(differs() > 100, "NEXT before an empty slot: scales nothing else");
    next_case(-1, 3, 127), plain = differs();
    next_case(2, 3, 127), full = differs();
    ok(full > plain * 0.8 && plain > 100, "NEXT, the wheel up: the next slot gives all of it");
    next_case(11, -1, 127);
    ok(differs() == 0, "NEXT in the last slot: nothing after it");
}
static void rate_case(int lfo3, int wheel)
{
    ALONE(track_t *t = fresh(); uint32_t *ph = lfo3 ? &t->l3ph : &t->lfo_ph; uint32_t p0;
          t->p[lfo3 ? P_L3RATE : P_LRATE] = 40; slot(t, lfo3 ? 7 : 0, MS_MW, lfo3 ? MT_L3RATE : MT_L1RATE, 63);
          part_ctl[0].mw = (uint8_t)wheel; trk_note_on(t, 60, 100); run(1); p0 = *ph; run(50); sh->v[wheel != 0] = *ph - p0);
}
static void test_times(void)
{
    uint32_t v;
    for (v = 0; v < 4u; v++)                           /* soft, hard; without and with the slot */
        ALONE(track_t *t = fresh(); if (v & 2u) slot(t, 0, MS_VEL, MT_ATK, -64); t->p[P_ATK] = 80;
              trk_note_on(t, 60, v & 1u ? 127 : 20); run(60); sh->v[v] = rms(0, 60 * CTL); if (t->p[P_ATK] != 80) sh->v[v] = 0);
    ok(sh->v[3] / sh->v[1] > 1.5 * sh->v[2] / sh->v[0] && sh->v[2] > 0,
       "MATRIX > ATK from the velocity: a hard note comes in faster, the knob as it was");
    rate_case(0, 0), rate_case(0, 100);
    ok(sh->v[1] > 2 * sh->v[0], "MATRIX > LFO1: its rate up with the wheel");
    rate_case(1, 0), rate_case(1, 100);
    ok(sh->v[1] > 2 * sh->v[0], "MATRIX > LFO3: its rate up with the wheel");
}
static void order_sound(track_t *t)
{
    t->p[P_DIST] = 90, t->p[P_ITYPE] = 5 /* CRUSH */, t->p[P_IA] = 30, t->p[P_IB] = 40, t->p[P_IMIX] = 127, t->p[P_TFLT] = -40;
}
static void test_order(void)
{
    uint32_t o, q, same, spread;
    int32_t pk = 0;
    for (spread = 0; spread < 2u; spread++) {
        for (same = 0, o = 0; o < FO_N; o++) {
            ALONE(track_t *t = fresh(); order_sound(t); t->p[P_FXORD] = (int16_t)o; t->p[P_SPREAD] = spread ? 100 : 0;
                  chord(t); run(400); memcpy(sh->snd[o], cl, sizeof sh->snd[o]));
            pk = peak() > pk ? peak() : pk;
            same += rms(0, ncap) < 100;
            for (q = 0; q < o; q++)
                same += !memcmp(sh->snd[q], sh->snd[o], sizeof sh->snd[o]);
        }
        ok(!same && pk <= 32767, spread ? "ORDER with SPREAD: six orders, six sounds, bounded" : "ORDER: six orders, six sounds, bounded");
    }
    for (same = 0, o = 0; o < FO_N; o++) {
        ALONE(track_t *t = fresh(); t->p[P_DIST] = 90; t->p[P_FXORD] = (int16_t)o; chord(t); run(400); if (!o) REF());
        same += differs() == 0;
    }
    ok(same == FO_N, "ORDER with DIST alone: the same sound in every order, bit for bit");
}
static double wet(uint32_t route, int c, int d, int r, uint32_t rtype)   /* what is left after the note is gone */
{
    ALONE(track_t *t = fresh(); t->p[P_CHOR] = (int16_t)c; t->p[P_DLY] = (int16_t)d; t->p[P_REV] = (int16_t)r; t->p[P_REL] = 0;
          song.g[G_FXRT] = (int16_t)route; song.g[G_DMIX] = 127; song.g[G_RTYPE] = (int16_t)rtype; song.g[G_DFDBK] = 60;
          run(20); chord(t); run(200); trk_all_off(t); run(700));
    return rms(100 * CTL, 600 * CTL);
}
static void test_chain(void)
{
    uint32_t rt, r;
    char b[120];
    {
        double dry = wet(FR_PARA, 0, 0, 0, 0), cho = wet(FR_PARA, 100, 0, 0, 0);
        snprintf(b, sizeof b, "CHAIN PARA: the chorus alone leaves no tail (%.0f, dry %.0f)", cho, dry);
        ok(cho < 2 * dry + 10, b);
    }
    ok(wet(FR_CD, 100, 0, 0, 0) > 1000, "CHAIN C>D: the chorus goes on into the delay, whose send is 0");
    for (rt = 0; rt < 4u; rt++) {
        double only = wet(FR_PARA, 0, 100, 0, rt), in = wet(FR_DR, 0, 100, 0, rt), c;
        snprintf(b, sizeof b, "CHAIN D>R, reverb %s: more tail than the delay alone (%.0f, %.0f)", N_RTYPE[rt], in, only);
        ok(in > only * 1.02, b);
        c = wet(FR_CR, 100, 0, 0, rt);
        snprintf(b, sizeof b, "CHAIN C>R, reverb %s: the chorus into the reverb (%.0f)", N_RTYPE[rt], c);
        ok(c > 20, b);
        only = wet(FR_PARA, 0, 0, 100, rt), in = wet(FR_RD, 0, 0, 100, rt);
        snprintf(b, sizeof b, "CHAIN R>D, reverb %s: the reverb into the delay (%.0f, %.0f)", N_RTYPE[rt], in, only);
        ok(in > only * 1.02, b);
    }
    {
        double cd = wet(FR_CD, 100, 0, 0, 0);
        ok(wet(FR_CDR, 100, 0, 0, 0) > cd * 1.02, "CHAIN C>D>R: all three from the chorus's send");
    }
    for (r = 0; r < FR_N; r++)
        for (rt = 0; rt < 4u; rt++) {                  /* everything up: it must die away, never run off */
            int32_t pk;
            ALONE(track_t *t = fresh(); t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 127; t->p[P_REL] = 0; t->p[P_DIST] = 127;
                  song.g[G_FXRT] = (int16_t)r; song.g[G_DMIX] = 127; song.g[G_RTYPE] = (int16_t)rt; song.g[G_DFDBK] = 100;
                  song.g[G_RSIZE] = 127; song.g[G_RDAMP] = 0; song.g[G_DCOLOR] = 127;
                  chord(t); run(1500); trk_all_off(t); run(1500); sh->v[0] = rms(100 * CTL, 700 * CTL);
                  run(3000); run(3000); run(3000); sh->v[1] = rms(2000 * CTL, 700 * CTL));
            pk = peak();
            snprintf(b, sizeof b, "CHAIN %s, reverb %s, everything up: dies away (%.0f then %.0f)", N_FXRT[r], N_RTYPE[rt], sh->v[0], sh->v[1]);
            ok(pk <= 32767 && sh->v[1] < sh->v[0] * 0.9 + 5, b);
        }
}
static void test_clicks(void)
{
    uint32_t i, k, end;
    int32_t worst, base = 0, a;
    char b[120];
    for (i = 0; i < FO_N; i++) {                       /* each order's own sound, settled */
        ALONE(track_t *t = fresh(); order_sound(t); t->p[P_ITYPE] = 1; t->p[P_DIST] = 40; t->p[P_FXORD] = (int16_t)i;
              chord(t); run(600); run(1200));
        base = d2max() > base ? d2max() : base;
    }
    ALONE(track_t *t = fresh(); uint32_t j; order_sound(t); t->p[P_ITYPE] = 1; t->p[P_DIST] = 40; chord(t); run(600); sh->v[0] = 0;
          for (j = 0; j < 12u; j++) {
              t->p[P_FXORD] = (int16_t)((j * 5u + 1u) % FO_N);
              run(100); sh->v[0] = d2max() > sh->v[0] ? d2max() : sh->v[0];
          });
    worst = (int32_t)sh->v[0];
    snprintf(b, sizeof b, "ORDER turned under a chord: no crack (%d, the steady sound %d)", (int)worst, (int)base);
    ok(worst < 2 * base + 400, b);
    ALONE(track_t *t = fresh(); t->p[P_TFLT] = 0; chord(t); run(600); run(1200));
    base = d2max();
    ALONE(track_t *t = fresh(); uint32_t j; chord(t); run(600); sh->v[0] = 0;
          for (j = 0; j < 40u; j++) {
              t->p[P_TFLT] = (int16_t)(j & 1u ? -6 : 5);
              run(67); sh->v[0] = d2max() > sh->v[0] ? d2max() : sh->v[0];
          });
    worst = (int32_t)sh->v[0];
    snprintf(b, sizeof b, "FILTER through the middle under a chord: no crack (%d, the steady sound %d)", (int)worst, (int)base);
    ok(worst < 2 * base + 400, b);
    for (base = 0, i = 0; i < FR_N; i++) {
        ALONE(track_t *t = fresh(); t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 80; song.g[G_FXRT] = (int16_t)i;
              chord(t); run(600); run(1200));
        base = d2max() > base ? d2max() : base;
    }
    ALONE(track_t *t = fresh(); uint32_t j; t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 80; chord(t); run(600); sh->v[0] = 0;
          for (j = 0; j < 12u; j++) {
              song.g[G_FXRT] = (int16_t)((j * 5u + 1u) % FR_N);
              run(100); sh->v[0] = d2max() > sh->v[0] ? d2max() : sh->v[0];
          });
    worst = (int32_t)sh->v[0];
    snprintf(b, sizeof b, "CHAIN turned under a chord: no crack (%d, the steady sound %d)", (int)worst, (int)base);
    ok(worst < 2 * base + 400, b);
    for (k = MT_FX; k < MT_COUNT; k++) {               /* a square LFO: the hardest edge there is, against its two ends */
        for (end = 0, base = 0; end < 3u; end++) {     /* (2: FILT goes through open) */
            ALONE(track_t *t = fresh(); fx_on(t); t->p[P_ITYPE] = 1; if (end < 2u) slot(t, 0, MS_VEL, (int)k, end ? 30 : -30); else t->p[P_TFLT] = 0;
                  chord(t); run(1000); run(900));
            a = d2max(), base = a > base ? a : base;
        }
        ALONE(track_t *t = fresh(); int z; fx_on(t); t->p[P_ITYPE] = 1; t->p[P_L2RATE] = 70;
              for (z = 0; z < 5 && strcmp(N_LWAVE[z], "SQR"); z++) ;
              t->p[P_L2WAVE] = (int16_t)z; slot(t, 0, MS_LFO2, (int)k, 24); chord(t); run(1000); run(1500));
        a = d2max();
        snprintf(b, sizeof b, "MATRIX > %s from a square LFO: no crack (%d, the steady sound %d)", N_MDST[k], (int)a, (int)base);
        ok(a < 2 * base + 400, b);
    }
}
static void put_new(track_t *t)
{
    slot(t, 0, MS_MW, MT_NEXT, 63), slot(t, 1, MS_LFO2, MT_DFDBK, -20), slot(t, 2, MS_VEL, MT_E1 + 3, 11);
    slot(t, 5, MS_MAC2, MT_IMIX, 5), slot(t, 6, MS_LFO3, MT_CDEPTH, 33), slot(t, 11, MS_SEQ1, MT_CUT, -7);
    t->p[P_FXORD] = FO_FDI;
}
static void test_stores(void)
{
    static project_t pj;
    static int16_t want[2][P_COUNT], got[P_COUNT], def[P_COUNT];
    uint32_t i, k, old_ok = 1;
    up_rec_t r;
    track_t *t = fresh();
    ok(P_COUNT <= 127 && P_COUNT == 127 && P_E0 == 119 && P_FXORD == 118 && G_FXRT == 34 && G_COUNT == 35,
       "the numbers of the editor protocol: ORDER 118, P_E0 119, CHAIN global 34");
    put_new(t), put_new(&trk[1]), trk[1].p[P_FXORD] = FO_FID, slot(&trk[1], 3, MS_AT, MT_REV, 9);
    song.g[G_FXRT] = FR_CDR;
    memcpy(want[0], trk[0].p, sizeof want[0]), memcpy(want[1], trk[1].p, sizeof want[1]);
    memset(&pj, 0, sizeof pj);
    proj_capture(&pj);
    fresh();
    proj_apply(&pj, 1);
    ok(!memcmp(want[0], trk[0].p, sizeof want[0]) && !memcmp(want[1], trk[1].p, sizeof want[1]) && song.g[G_FXRT] == FR_CDR,
       "a project keeps the new destinations, ORDER and CHAIN, of the sound and its layer");
    {   /* as an older version reads it: the first 72 bytes beside it, the rest not there */
        proj_x10_t *x = &proj_x10s[proj_x10_at(&pj)];
        memset(x->e, 0xFF, sizeof *x - PROJ_X10_V1);
        proj_apply(&pj, 1);
        for (k = 0; k < MX_SLOTS; k++) {
            int32_t d = trk[0].p[mx_pid(k) + 1u], w = want[0][mx_pid(k) + 1u];
            old_ok &= d == (w > MT_OLD ? MT_OFF : w) && trk[0].p[mx_pid(k)] == want[0][mx_pid(k)] &&
                      trk[0].p[mx_pid(k) + 2u] == want[0][mx_pid(k) + 2u];
        }
        ok(old_ok && trk[0].p[P_FXORD] == FO_DIF && song.g[G_FXRT] == FR_PARA,
           "a project as an older version reads it (and an older one here): the new slots OFF, the rest kept");
    }
    for (i = 0; i < P_COUNT; i++)
        def[i] = i < P_E0 ? TP[i].def : 0;
    memset(&r, 0, sizeof r);
    r.used = UP_USED, r.ver = UP_VER;
    up_rec_set(&r, want[0]);
    up_params(&r, got, def);
    for (i = 0, k = 0; i < P_COUNT; i++)
        k += got[i] != want[0][i];
    ok(!k, "a user preset keeps the new destinations and ORDER");
    memset(up_xn, 0, sizeof up_xn);
    up_params(&r, got, def);
    for (old_ok = 1, k = 0; k < MX_SLOTS; k++) {
        int32_t w = want[0][mx_pid(k) + 1u];
        old_ok &= got[mx_pid(k) + 1u] == (w > MT_OLD ? MT_OFF : w) && got[mx_pid(k)] == want[0][mx_pid(k)];
    }
    ok(old_ok && got[P_FXORD] == FO_DIF, "a user preset as an older version reads it: the new slots OFF, the rest kept");
}
int main(void)
{
    sh = mmap(0, sizeof *sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    if (sh == MAP_FAILED)
        return 1;
    test_dest();
    test_next();
    test_times();
    test_order();
    test_chain();
    test_clicks();
    test_stores();
    printf("route: %d failed\n", fails);
    return fails != 0;
}
