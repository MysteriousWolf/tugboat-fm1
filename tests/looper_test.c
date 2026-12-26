/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* The looper (firmware/src/looper.c) on the harness of tests/ui_pages_test.c, played with the real buttons and keys:
 *   the free take and its tempo, the loop as played, layers, undo / redo, clear, LEVEL, QUANT, STOP inside a take, a take
 *   on the clock, the arp, long notes, more notes and layers than there is room for, no note left sounding */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

#define FR 15964u                                    /* a frame in us: 22 blocks of 32 samples */
static uint32_t hits[8], hit_at[8][64];              /* per watched note: how often the loop started it, at which frame */
static uint8_t was[8];
static uint32_t now_f;
static const uint8_t W[8] = {60, 62, 64, 65, 67, 69, 71, 72};
static void run_f(uint32_t n)
{
    uint32_t i;
    while (n--) {
        frame();
        now_f++;
        for (i = 0; i < 8u; i++) {
            uint8_t h = (uint8_t)lp_has(W[i]);
            if (h && !was[i] && hits[i] < 64u)
                hit_at[i][hits[i]++] = now_f;
            was[i] = h;
        }
    }
}
static void hits_clear(void) { memset(hits, 0, sizeof hits); }
static uint32_t k_of(uint32_t note) { return note - 53u; }
static void note(uint32_t n, uint32_t down, uint32_t up)     /* a key: frames down, then up */
{
    fm1_in.notes |= 1u << k_of(n);
    run_f(down);
    fm1_in.notes &= ~(1u << k_of(n));
    run_f(up);
}
static void down(uint32_t b) { edges_btn |= BT(b); fm1_in.buttons |= BT(b); run_f(1); }
static void up(uint32_t b) { fm1_in.buttons &= ~BT(b); run_f(1); }
static void btn(uint32_t b) { down(b); up(b); }
static void combo(uint32_t a, uint32_t b) { down(a); down(b); up(b); up(a); }
static uint32_t gated(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[0].v[i].active && trk[0].v[i].gate;
    return n;
}
static void clear_all(void)
{
    if (song.playing)
        btn(B_PLAY);
    lp_drop();
    song.rec = 0, rec_wait = 0;
    lp_quant = 0, lp_level = 127;
    song.g[G_BPM] = 120;
    run_f(20);
    hits_clear();
}
/* a two second loop at 120: four notes, half a second apart */
static void take_quick(uint32_t ui_first)            /* (no wait after the REC that closes it) */
{
    static const uint8_t N[4] = {60, 64, 67, 72};
    uint32_t i;
    btn(B_REC);
    for (i = 0; i < 4u; i++)
        note(N[i], 10, i < 3u ? 21 : 20);
    if (ui_first) {                                  /* the UI sees the press a block before the audio closes the take */
        edges_btn |= BT(B_REC), fm1_in.buttons |= BT(B_REC);
        ui_input();
        run_f(1), up(B_REC);
    } else {
        btn(B_REC);
    }
}
static void take(void)
{
    static const uint8_t N[4] = {60, 64, 67, 72};
    uint32_t i;
    btn(B_REC);
    for (i = 0; i < 4u; i++)
        note(N[i], 10, i < 3u ? 21 : 20);
    btn(B_REC);
    run_f(20);                                       /* (the press that closed it is not taken twice: 0.3 s) */
}
static void shot(const char *n) { ui.force = 1; frame(); now_f++; ppm(n); }

int main(int argc, char **argv)
{
    uint32_t i, a, b;
    outdir = argc > 1 ? argv[1] : ".";
    bank_resolve(); panel = PANEL_DEFAULT; layers_init();
    settings.palette = 4; palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    song.g[G_BPM] = 120;
    go_home(); frames(5);

    open_family(FAM_SEQ); shot("loop-empty");
    check(!strcmp(cur_page()->title, "LOOP") && fam_pages(FAM_SEQ, (uint8_t[24]){0}, 24, &a) == 1u, "SEQ has one page: LOOP");
    go_home(); frame();

    /* ---- the free take ---- */
    btn(B_REC);
    check(rec_wait && !song.playing, "REC: armed, nothing runs yet");
    shot("loop-ready");
    btn(B_REC);
    check(!rec_wait && lp_empty(), "REC again: not armed");
    take();
    check(!ft_on && song.playing && !song.rec && lp_n == 1u && lp_cnt == 4u && lp_len == LP_BAR && ui.home,
          "a take of 2 s, REC: it plays, one layer, four notes, one bar; the page did not change");
    check(song.g[G_BPM] >= 115 && song.g[G_BPM] <= 125, "its length set the tempo (about 120)");
    for (i = 0; i < 2u; i++) {
        clear_all(); take_quick(i); btn(B_REC); run_f(2);
        check(song.rec && song.playing && lp_n == 1u, i ? ".. also when the UI sees the press first" : "REC twice at once: the loop closes, the next layer records");
        btn(B_REC); run_f(2);
        check(!song.rec && song.playing, ".. and REC ends it");
    }
    clear_all(); take();
    hits_clear();
    run_f(126u * 2u);
    check(hits[0] == 2u && hits[2] == 2u && hits[4] == 2u && hits[7] == 2u && !hits[1], "two times round: each note twice, no other");
    check(hits[0] == 2u && hits[2] == 2u && (hit_at[2][1] + 126u - hit_at[0][1]) % 126u >= 29u && (hit_at[2][1] + 126u - hit_at[0][1]) % 126u <= 34u, "as played: half a second apart, not on a grid");
    shot("loop-play-home");

    /* ---- layers ---- */
    btn(B_REC);
    check(song.rec && lp_n == 1u, "REC while it plays: layering, no empty layer yet");
    hits_clear();
    note(62, 10, 10);
    check(lp_n == 2u && !hits[1], "a note: the second layer; the loop does not play it again at once");
    shot("loop-layer");
    btn(B_REC);
    run_f(130);
    check(hits[1] == 1u && hits[0] >= 1u, "the next time round: both layers");
    btn(B_REC); note(71, 10, 0); btn(B_REC);
    check(lp_n == 3u, "a third layer");
    open_family(FAM_SEQ); run_f(20); shot("loop-3");
    combo(B_SEQ, B_OCTDN);
    check(lp_n == 2u && !strncmp(ui.msg, "LAYER OFF", 9), "SEQ + OCT-: the last layer off");
    combo(B_SEQ, B_OCTDN);
    hits_clear(); run_f(130);
    check(lp_n == 1u && !hits[1] && !hits[6] && hits[0], "again: only the first plays");
    combo(B_SEQ, B_OCTUP); combo(B_SEQ, B_OCTUP);
    hits_clear(); run_f(130);
    check(lp_n == 3u && hits[1] && hits[6], "SEQ + OCT+ twice: both back");
    combo(B_SEQ, B_OCTDN);
    btn(B_REC); note(69, 6, 4); btn(B_REC);
    combo(B_SEQ, B_OCTUP);
    hits_clear(); run_f(130);
    check(lp_n == 3u && hits[5] && !hits[6], "a new layer after an undo: the undone one is gone");
    down(B_SEQ); run_f(20); shot("loop-seq-held"); up(B_SEQ); run_f(4);

    /* ---- LEVEL, QUANT ---- */
    lp_level = 0; run_f(130); hits_clear(); run_f(130);
    check(!hits[0] && !hits[1], "LEVEL 0: the loop is silent");
    lp_level = 127;

    /* ---- PLAY, clear ---- */
    btn(B_PLAY); run_f(3);
    check(!song.playing && !gated() && lp_n == 3u, "PLAY: it stops, no note stays, the loop is kept");
    shot("loop-stop");
    hits_clear(); btn(B_PLAY); run_f(3);
    check(song.playing && hits[0] == 1u, "PLAY: from its top");
    down(B_REC); run_f(20); ppm("loop-clear-hold"); run_f(130); up(B_REC); run_f(3);
    check(lp_empty() && !song.rec && !strcmp(ui.msg, "LOOP CLEARED"), "REC held: cleared");
    run_f(20);
    check(!gated(), ".. no note stays");
    combo(B_SEQ, B_OCTUP);
    check(lp_n == 3u, "SEQ + OCT+: the whole loop back");

    /* ---- QUANT ---- */
    clear_all();
    btn(B_REC); note(60, 5, 29); note(64, 5, 30); note(67, 5, 22); note(72, 5, 22); btn(B_REC);
    lp_quant = 1;                                     /* 1/8 */
    hits_clear(); run_f(252);
    a = hits[0] > 1u ? hit_at[2][1] - hit_at[0][1] : 0;
    b = hits[0] > 1u ? hit_at[4][1] - hit_at[2][1] : 0;
    {   /* (the four starts, in eighths of the loop) */
        uint32_t loop = hit_at[0][1] - hit_at[0][0], e = 0, q;
        for (i = 0; i < 4u; i++) {
            static const uint8_t K[4] = {0, 2, 4, 7};
            q = (hit_at[K[i]][1] - hit_at[0][1]) % loop * 80u / loop % 10u;
            e += q > 1u && q < 9u;
        }
        check(a && b && !e, "QUANT 1/8: every note on an eighth");
        lp_quant = 0;
    }

    /* ---- a loop at a stop: REC, a note starts both ---- */
    clear_all(); take(); btn(B_PLAY); run_f(10);
    btn(B_REC);
    check(rec_wait && !song.playing, "stopped, REC: armed");
    hits_clear(); note(62, 5, 5);
    check(song.playing && song.rec && lp_n == 2u && hits[0] == 1u, "a note: the loop runs from its top, layering");
    btn(B_REC); run_f(60); hits_clear(); run_f(126);
    check(hits[1] == 1u && hits[0] == 1u && hit_at[1][0] == hit_at[0][0], "that note is at the loop's top");

    /* ---- PLAY drops a free take ---- */
    clear_all(); btn(B_REC); note(60, 10, 10); btn(B_PLAY); run_f(3);
    check(!ft_on && lp_empty() && !song.playing && !lp_cnt, "PLAY inside a free take: dropped");

    /* ---- on the clock ---- */
    clear_all(); btn(B_PLAY); run_f(150);
    btn(B_REC); note(60, 5, 60); note(64, 5, 60); note(67, 5, 90);
    check(lp_first && !ft_on, "the clock runs: the take is on it");
    shot("loop-take-clock");
    btn(B_REC); run_f(2);
    check(!lp_first && lp_len == 2u * LP_BAR && song.g[G_BPM] == 120 && lp_a0 % LP_BAR == 0u, ".. whole bars (2), the tempo stays");
    clear_all(); btn(B_PLAY); run_f(10); btn(B_REC); note(60, 5, 40); btn(B_PLAY); run_f(3);
    check(!song.playing && lp_n == 1u && lp_len == LP_BAR && !lp_first, "STOP inside such a take: it is kept");

    /* ---- a note held over the loop's end; one longer than the loop ---- */
    clear_all(); take();
    while (lp_pos() < lp_len * 9u / 10u) run_f(1);
    btn(B_REC); note(62, 40, 2); btn(B_REC);
    hits_clear(); run_f(300);
    check(hits[1] >= 2u && lp_ev[4].d < lp_len, "a note over the loop's end comes round whole");
    btn(B_REC); note(65, 200, 2); btn(B_REC); run_f(10);
    check(lp_ev[5].d <= lp_len, "a note longer than the loop: as long as the loop");
    btn(B_PLAY); run_f(3);
    check(!gated(), "STOP: nothing stays");

    /* ---- the arp: its notes, as heard ---- */
    clear_all(); trk[0].p[P_AMODE] = 1; run_f(3);
    btn(B_REC);
    fm1_in.notes = 1u << k_of(60) | 1u << k_of(64); run_f(122); fm1_in.notes = 0; run_f(1);
    btn(B_REC);
    run_f(20);
    b = 0;
    for (i = 0; i < lp_cnt; i++)
        b += lp_ev[i].d == LP_OPEN || lp_ev[i].d > LP_TPB;
    printf("arp: %u notes, %u odd, len %u\n", lp_cnt, b, lp_len);
    check(lp_cnt >= 10u && !b, "the arp in a take: its notes, each its own length");
    trk[0].p[P_AMODE] = 0; run_f(3); hits_clear(); run_f(126);
    check(hits[0] + hits[2] >= 10u, ".. and they play with the arp off");

    /* ---- the player's note wins ---- */
    clear_all(); take();
    fm1_in.notes = 1u << k_of(64); run_f(200);
    for (a = 0, i = 0; i < NVOICE; i++)
        a += trk[0].v[i].active && trk[0].v[i].gate && trk[0].v[i].note == 64;
    check(a == 1u, "a key held on a note of the loop: it goes on sounding, once");
    fm1_in.notes = 0; run_f(3);

    /* ---- no room ---- */
    clear_all(); take();
    for (i = 0; i < 20u; i++) { btn(B_REC); note(62, 2, 1); btn(B_REC); }
    check(lp_n == LP_LAYERS, "more layers than there are: the last one takes them");
    open_family(FAM_SEQ); shot("loop-full");
    btn(B_REC);
    for (i = 0; i < 700u; i++) note(53u + i % 27u, 1, 0);
    check(lp_cnt == LP_MAX, "more notes than there is room for: the first 512 are kept");
    btn(B_REC); run_f(200); btn(B_PLAY); run_f(3);
    check(!gated(), ".. and nothing stays");

    /* ---- random buttons and keys: never a stuck note, never out of its room ---- */
    {
        uint32_t s = 1, bad = 0, j;
        static const uint8_t B[5] = {B_REC, B_PLAY, B_SEQ, B_OCTDN, B_OCTUP};
        clear_all();
        for (j = 0; j < 3000u; j++) {
            s = s * 1664525u + 1013904223u;
            if ((s >> 28) < 3u) btn(B[(s >> 8) % 5u]);
            else if ((s >> 28) == 3u) combo(B_SEQ, (s >> 9) & 1u ? B_OCTDN : B_OCTUP);
            else if ((s >> 28) == 4u) lp_quant = (int16_t)((s >> 8) % 6u);
            else { fm1_in.notes ^= 1u << ((s >> 8) % 27u); run_f(1 + (s >> 16) % 6u); }
            bad += lp_cnt > LP_MAX || lp_n > lp_top || lp_top > LP_LAYERS || (lp_n && !ft_on && !lp_first && !lp_len);
            for (i = 0; i < lp_cnt; i++)
                bad += lp_len && !lp_first && lp_ev[i].t >= lp_len;
        }
        fm1_in.notes = 0; run_f(2);
        if (ft_on || song.playing) btn(B_PLAY);
        run_f(5);
        check(!bad, "3000 random presses: the loop stays whole");
        check(!gated() && !song.playing, ".. and nothing stays sounding");
    }
    printf("looper: %d failed\n", fails);
    return fails != 0;
}
