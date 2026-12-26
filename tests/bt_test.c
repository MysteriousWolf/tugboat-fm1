/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* Host test of Bluetooth MIDI's glue (firmware/src/bt.c) with the real USB / SysEx code (usb.c) and the real stack
 * (src/ble/) on the fake radio (tests/ble_fake/): notes and the clock both ways, the editor's SysEx through real
 * BLE-MIDI packets, USB and Bluetooth side by side, what Bluetooth may never ask for, a lost link, the start. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define UI_SMALL
#define FELUCCA_OTA 1
#define FELUCCA_CDC 0
#define FELUCCA_BT 1
#define BLE_DMA_MEMORY __attribute__((aligned(4)))
#define FM1_RF_CAL_MEMORY
static volatile uint32_t fm1_ms = 1000;
static void fm1_delay_ms(uint32_t ms) { fm1_ms += ms; }
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
#include "../firmware/src/usb.c"
static int peer_reads = 1;
static void peer(void);
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_ms++; if (peer_reads) peer(); }

#include "../firmware/src/bt_cfg.h"
#include "../firmware/hal/fm1_flash_map.h"
static uint8_t settings_later, flash_ok = 1;
static struct { uint32_t unit; } wt_list;
static uint32_t read_at;
static int st_read(uint32_t off, void *dst, uint32_t n) { read_at = off; memset(dst, 0xFF, n); return 0; }
static uint32_t irq_save(void) { return 0; }
static void irq_restore(uint32_t f) { (void)f; }
static int power_ok = 1, power_runs;
#define FM1_POWER_MOCK_ALL
static int fm1_power_stock(void) { power_runs++; return power_ok; }
static void fm1_ble_crumb_boot(void) {}
#define BT_NOINIT
#include "../firmware/src/bt.c"

/* main.c's order: bt_boot, the interrupt table write-protected (fm1_guard_lock_top), bt_start */
static void power_on(uint32_t failed) { fk_vectors_locked = 0; bt_boot(failed); fk_vectors_locked = 1; bt_start(); }

static int fails;
static void check(const char *what, int ok) { printf("bt: %-96s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }

/* the peer: takes what the stack would send, one BLE-MIDI packet a call */
static uint8_t got[4096];
static uint32_t got_n, got_ev[256], got_evn;
static struct ble_midi_enc enc;
static struct ble_midi_dec dec;
static void sink(void *ctx, uint32_t pkt, uint16_t ts)
{
    uint32_t cin = pkt & 15u, nb = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : cin == 5u ? 1u : 0u, k;
    (void)ctx, (void)ts;
    for (k = 0; k < nb; k++)
        got[got_n++ % sizeof got] = (uint8_t)(pkt >> (8u * (k + 1u)));
    if (!nb)
        got_ev[got_evn++ % 256u] = pkt;
}
static void peer(void)
{
    uint8_t p[20];
    uint32_t pkt, ms;
    ble_midi_enc_begin(&enc, p, sizeof p);
    while (ble_app_midi_peek(&pkt, &ms)) {
        int r = ble_midi_enc_add(&enc, pkt, ms);
        if (!r)
            break;
        ble_app_midi_pop();
    }
    if (ble_midi_enc_len(&enc))
        ble_midi_dec(&dec, p, ble_midi_enc_len(&enc), sink, 0);
}
/* the peer sends: MIDI bytes as USB-MIDI events through the real encoder and our decoder's sink */
static struct ble_midi_enc penc;
static struct ble_midi_dec pdec;
static void to_us(void *ctx, uint32_t pkt, uint16_t ts) { (void)ctx; ble_app_midi_in(pkt, ts, ts); }
static void send_ev(uint32_t pkt)
{
    uint8_t p[20];
    ble_midi_enc_begin(&penc, p, sizeof p);
    ble_midi_enc_add(&penc, pkt, fm1_ms);
    ble_midi_dec(&pdec, p, ble_midi_enc_len(&penc), to_us, 0);
}
static void send_sx(const uint8_t *m, uint32_t n)
{
    uint32_t i = 0;
    while (i < n) {
        uint32_t k = n - i >= 3u ? 3u : n - i, cin = i + k < n ? 4u : 4u + k;
        send_ev(cin | (uint32_t)m[i] << 8 | (k > 1u ? (uint32_t)m[i + 1] << 16 : 0) | (k > 2u ? (uint32_t)m[i + 2] << 24 : 0));
        i += k;
        if (bt.rw - bt.rr > 100u)
            bt_drain();
    }
}
static uint32_t ev(uint32_t st, uint32_t a, uint32_t b) { return (st >= 0xF8u ? 15u : st >> 4) | st << 8 | a << 16 | b << 24; }

static void fresh(void)
{
    memset(&bt, 0, sizeof bt), memset(&bt_cfg, 0, sizeof bt_cfg), memset(&usb, 0, sizeof usb);
    memset(&enc, 0, sizeof enc), memset(&dec, 0, sizeof dec), memset(&penc, 0, sizeof penc), memset(&pdec, 0, sizeof pdec);
    mi_w = mi_r = mo_w = mo_r = so_w = so_r = 0;
    mi_src = sx_own = sx_reply = sx_to = sx_ready = sx_collect = sx_busy = midi_in_lost = settings_later = 0;
    got_n = got_evn = 0;
    usb.config = 1;
    bt_cfg.on = 1;
    bt.started = bt.ready = bt.connected = 1;
}

int main(void)
{
    static uint8_t m[640];
    const uint8_t *f;
    uint32_t i, n;
    /* out */
    fresh();
    midi_out_event(ev(0x90, 60, 100)), midi_out_event(ev(0xF8, 0, 0)), midi_out_event(ev(0xB0, 74, 5));
    peer(), peer(), peer();
    check("out: the clock ahead of the note and the knob", got_evn == 3 && got_ev[0] == ev(0xF8, 0, 0) &&
          got_ev[1] == ev(0x90, 60, 100) && got_ev[2] == ev(0xB0, 74, 5));
    check("out: USB gets the same three", mo_w == 3);
    fresh();
    bt.ready = 0;
    midi_out_event(ev(0x90, 60, 100));
    check("out: nothing kept while nobody listens", bt.tw == 0 && mo_w == 1);
    fresh();
    usb.config = 0;
    for (i = 0; i < 1000; i++)
        midi_out_event(ev(0x90, 60, 100));
    check("out: without USB too; a full ring drops, never waits", bt.tw == BTQ && mo_w == 0);
    /* in */
    fresh();
    send_ev(ev(0x90, 60, 100)), send_ev(ev(0xE3, 1, 2)), send_ev(ev(0xFA, 0, 0));
    bt_drain();
    check("in: a note, a bend and START reach the synth as from USB", mi_w == 3 && midi_in_q[0] == ev(0x90, 60, 100) &&
          midi_in_q[1] == ev(0xE3, 1, 2) && midi_in_q[2] == ev(0xFA, 0, 0));
    fresh();
    mi_w = MQ - 7u;
    send_ev(ev(0x80, 60, 0));
    bt_drain();
    check("in: the synth's ring nearly full: the note-off waits", bt.rr != bt.rw && mi_w == MQ - 7u);
    mi_r = mi_w;
    bt_drain();
    check("in: and comes through afterwards", bt.rr == bt.rw && midi_in_q[(mi_w - 1u) % MQ] == ev(0x80, 60, 0));
    /* the editor */
    fresh();
    m[0] = 0xF0;
    for (i = 1; i < sizeof m - 1u; i++)
        m[i] = (uint8_t)((i * 31u) & 127u);
    m[sizeof m - 1u] = 0xF7;
    n = 0;
    for (i = 3; i <= sizeof m; i += 91) {
        uint8_t keep = m[i - 1];
        m[i - 1] = 0xF7;
        send_sx(m, i);
        bt_drain();
        if (!ota_frame_get(&f, &n) || n != i - 2u || memcmp(f, m + 1, n))
            break;
        ota_frame_done();
        got_n = 0;
        if (ota_wire_send(m, i))
            break;
        while (so_r != so_w)
            peer();
        if (got_n != i || memcmp(got, m, i))
            break;
        m[i - 1] = keep;
    }
    check("editor: frames of 3 to 640 bytes both ways through BLE-MIDI packets, byte for byte", i > sizeof m);
    check("editor: none of it went to USB", mo_w == 0 && sx_to == 1);
    midi_out_event(ev(0x90, 61, 1));
    sx_busy = 1;
    check("editor: a note does not split a reply being written", (peer(), got_evn == 0));
    sx_busy = 0;
    check("editor: then it goes", (peer(), got_evn == 1));
    {
        static const uint8_t A[8] = {0xF0, 1, 2, 3, 4, 5, 6, 0xF7};
        uint32_t k;
        fresh();
        ble_app_midi_in(4u | 0xF0u << 8 | 9u << 16 | 9u << 24, 0, 0);
        bt_drain();
        midi_in_event(ev(0x90, 50, 1));                 /* USB: a note */
        ble_app_midi_in(7u | 9u << 8 | 9u << 16 | 0xF7u << 24, 0, 0);
        bt_drain();
        check("both: a USB note inside a Bluetooth SysEx harms neither", mi_w == 1 && ota_frame_get(&f, &n) && n == 4);
        ota_frame_done();
        check("both: the reply belongs to Bluetooth", sx_reply == 1);
        ble_app_midi_in(4u | 0xF0u << 8 | 9u << 16 | 9u << 24, 0, 0);
        bt_drain();
        for (k = 0; k < 6; k += 3)
            midi_in_event(4u | (uint32_t)A[k] << 8 | (uint32_t)A[k + 1] << 16 | (uint32_t)A[k + 2] << 24);
        ble_app_midi_in(7u | 9u << 8 | 9u << 16 | 0xF7u << 24, 0, 0);   /* the cut one's end: not mixed in */
        bt_drain();
        midi_in_event(6u | (uint32_t)A[6] << 8 | (uint32_t)A[7] << 16);
        check("both: a USB frame cutting in arrives whole", ota_frame_get(&f, &n) && n == 6 && !memcmp(f, A + 1, 6));
        ota_frame_done();
        check("both: its reply goes to USB", ota_wire_send(A, 8) == 0 && !sx_to && (peer(), got_n == 0) && so_w - so_r == 3);
    }
    /* never over Bluetooth */
    {
        static const uint8_t U[6] = {0xF0, 0x22, 0x24, 0x35, 0x7D, 0xF7}, O[6] = {0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7};
        fresh();
        send_sx(U, 6), send_sx(O, 6);
        bt_drain();
        check("never: UBOOT and a firmware update are not taken over Bluetooth", !usb.uboot_req && !usb.ota_req && !sx_ready);
        midi_in_event(4u | 0xF0u << 8 | 0x22u << 16 | 0x24u << 24), midi_in_event(7u | 0x35u << 8 | 0x7Du << 16 | 0xF7u << 24);
        check("never: over USB they still are", usb.uboot_req == 1);
    }
    /* the link lost */
    fresh();
    bt_cfg.on = 1;
    send_ev(ev(0x90, 60, 100));
    ble_app_state();                                    /* (the stack itself has no link) */
    bt_drain();
    check("lost: the held notes end, nothing stale is played", midi_in_lost == 1 && mi_w == 0 && !bt.ready);
    fresh();
    sx_reply = sx_to = 1, bt.ready = 0;
    i = fm1_ms;
    check("lost: a reply with nobody there gives up", ota_wire_send(m, sizeof m) == -1 && fm1_ms - i < 300u && !sx_busy);
    fresh();
    sx_reply = sx_to = 1, peer_reads = 0;
    i = fm1_ms;
    check("lost: a peer that stops reading holds the screen 0.2 s at most", ota_wire_send(m, sizeof m) == -1 && fm1_ms - i < 300u);
    peer_reads = 1;
    /* the start */
    fresh();
    bt.started = bt.ready = bt.connected = 0, bt_cfg.on = 0;
    power_on(0);
    check("start: OFF: nothing touched, not even the supplies", !bt.started && !power_runs && bt_state() == BT_OFF);
    bt_set(1);
    check("start: switched on while running: a restart is asked for", !bt.started && bt_state() == BT_START && !power_runs);
    i = fm1_ms;
    fm1_ms = i + 1499u, check("restart: not at once", !bt_restart_due(1));
    fm1_ms = i + 5000u, check("restart: not while something plays", !bt_restart_due(0) && bt_state() == BT_START);
    bt_set(0), check("restart: OFF again: none", !bt_restart_due(1) && bt_state() == BT_OFF);
    bt_set(1), fm1_ms += 1500u;
    check("restart: once, when quiet", bt_restart_due(1) && !bt_restart_due(1) && bt_state() == BT_WAIT);
    fm1_ms += 3600000u;
    check("restart: never by itself after one that did not help", !bt_restart_due(1));
    bt_back_mark = BT_BACK;
    power_on(1);
    check("restart: a start that failed before: no radio, no second try", !bt.started && !bt_back_mark && bt_came_back() &&
          !bt_came_back() && bt_state() == BT_WAIT && !bt_pair_s() && !bt_restart_due(1));
    power_on(1);
    check("start: never after a start that failed", !bt.started && !power_runs);
    wt_list.unit = 0;
    check("start: the unit's calibration only once it is kept", bt_unit_read(0, FMV_UNIT, m, 4) && !read_at);
    wt_list.unit = 1;
    check("start: read from where it is kept", !bt_unit_read(0, FMV_UNIT + 8u, m, 4) && read_at == FM_UNIT + 8u &&
          bt_unit_read(0, 0x93000u, m, 4));
    power_on(0);
    check("start: on: the supplies once, the radio, visible", bt.started && power_runs == 1 && bt_state() == BT_VISIBLE);
    check("start: its interrupts attached before the table is write-protected", fk_attached == 1 && !fk_attach_late);
    check("start: its interrupts let go at the end: held, it is seen and never answers", !fk_held);
    check("start: a random static address, saved", (bt_cfg.addr[5] & 0xC0u) == 0xC0u && bt_cfg.have == 1 && settings_later);
    {
        char d[16];
        uint8_t a[6];
        bt_name(d);
        check("start: its name: TUGBOAT and four digits", !strncmp(d, "TUGBOAT ", 8) && strlen(d) == 12);
        memcpy(a, bt_cfg.addr, 6);
        ble_app_bond(m, 0x1234, m + 8);
        settings_later = 0;
        bt_poll();
        check("pairing: saved from the main loop", settings_later && bt_cfg.have == 3 && !memcmp(bt_cfg.bond, m, 8) &&
              !memcmp(bt_cfg.bond + 10, m + 8, 16));
        bt.started = 0;
        power_on(0);
        check("start: the same address again", !memcmp(a, bt_cfg.addr, 6));
    }
    /* the pairing window (the exchange itself: ble_stack_test.c test_gate) */
    fresh();
    bt.ready = bt.connected = 0;
    bt_poll();
    check("pairing: nobody new after power-on", !ble_app_pair_ok() && bt_state() == BT_VISIBLE && !bt_pair_s());
    i = fm1_ms;
    bt_pair(1);
    check("pairing: PAIR opens it, 60 s", ble_app_pair_ok() && bt_state() == BT_PAIR && bt_pair_s() == 60u);
    fm1_ms = i + 59999u, bt_poll();
    check("pairing: open to the last millisecond", ble_app_pair_ok() && bt_pair_s() == 1u);
    fm1_ms = i + 60000u;
    check("pairing: closed after a minute, before the main loop looks", !ble_app_pair_ok() && bt_state() == BT_VISIBLE);
    bt_poll();
    fm1_ms = i + 5u;
    check("pairing: and it does not open again by itself", !ble_app_pair_ok());
    fm1_ms = 0xFFFFFFF0u;
    bt_pair(1), fm1_ms += 30000u, bt_poll();
    check("pairing: the clock's wrap does not matter", ble_app_pair_ok() && bt_pair_s() == 30u);
    bt_pair(0);
    check("pairing: ended by hand", !ble_app_pair_ok() && bt_state() == BT_VISIBLE);
    bt_pair(1), bt_set(0), bt_set(1);
    check("pairing: OFF ends it", !ble_app_pair_ok());
    bt_pair(1), bt.connected = bt.ready = 1, bt_poll(), bt.connected = bt.ready = 0;
    check("pairing: somebody connected: it ends", !ble_app_pair_ok());
    bt.ready = 1, bt_pair(1), bt.ready = 0;
    check("pairing: not while somebody is connected", !ble_app_pair_ok());
    bt.started = 0, bt_pair(1), bt.started = 1;
    check("pairing: not without the radio", !ble_app_pair_ok());
    /* a stranger may not hold the one link */
    memset(&bll, 0, sizeof bll), bll.state = LL_CONN, bll.enabled = 1;
    bt_poll(), bt.connected = 1;
    fm1_ms += 9000u, bt_poll();
    check("stranger: 9 s without a key: still there", bll.lproc != P_TERM);
    fm1_ms += 1000u, bt_poll();
    check("stranger: 10 s: put out", bll.lproc == P_TERM && !fk_held);
    memset(&bll, 0, sizeof bll), bll.state = LL_CONN, bll.enabled = 1, bt.known_ms = fm1_ms;
    bt_pair(1);
    check("stranger: PAIR puts it out at once", bll.lproc == P_TERM && ble_app_pair_ok());
    memset(&bll, 0, sizeof bll), bll.state = LL_CONN, bll.enabled = 1;
    fm1_ms += 59000u, bt_poll(), fm1_ms += 1000u, bt_poll();
    check("stranger: one that came within the minute has 10 s more", bll.lproc != P_TERM && !ble_app_pair_ok());
    fm1_ms += 10000u, bt_poll();
    check("stranger: then it goes", bll.lproc == P_TERM);
    memset(&bll, 0, sizeof bll), bll.state = LL_CONN, bll.enabled = 1, bll.enc_tx = 1, bt.known_ms = fm1_ms;
    fm1_ms += 3600000u, bt_poll();
    check("known: an encrypted link stays", ble_ll_encrypted() && bll.lproc != P_TERM);
    memset(&bll, 0, sizeof bll);
    bt.connected = 0;
    bt_set(0);
    bt_drain();
    check("OFF: the link ends, the held notes too", bt_state() == BT_OFF && midi_in_lost == 1);
    {   /* the menu's BT DEVICES: what was paired is not known any more, connected or not */
        uint8_t er[10], k1[16], k2[16];
        ble_host_forget(), bt_cfg.have = 1;             /* (nobody known, whatever the tests above left) */
        bt_set(1), ble_host_new_key(16, er, k1), bt_poll();
        check("forget: a key handed out opens the link", bt_known() && ble_host_ltk(er + 2, ble_rd16(er), k2) && !memcmp(k1, k2, 16));
        memset(&bll, 0, sizeof bll), bll.state = LL_CONN, bll.enabled = 1, bll.enc_tx = 1;
        bt_forget(), bt_poll();
        check("forget: not any more; the link ends", !bt_known() && !ble_host_ltk(er + 2, ble_rd16(er), k2) && bll.lproc == P_TERM && bt_cfg.have == 1);
        memset(&bll, 0, sizeof bll);
        ble_host_new_key(16, er, k1), bt_poll();
        check("forget: the next pairing makes a new one", bt_known() && ble_host_ltk(er + 2, ble_rd16(er), k2) && !memcmp(k1, k2, 16));
        bt_set(0);
    }
    for (i = 0; i < 2u; i++) {
        bt.started = 0, bt_cfg.on = 1, bt_cfg.have = i ? 3 : 1, bt_back_mark = BT_BACK;
        power_on(0);
        check(i ? "restart: back, a device known: ON" : "restart: back, no device yet: PAIR is open", bt.started && bt_came_back() &&
              !bt_came_back() && bt_state() == (i ? BT_VISIBLE : BT_PAIR));
        bt_pair(0);
    }
    bt.started = 0, bt_cfg.on = 1;
    power_on(0);
    check("start: an ordinary power-on: no menu", bt.started && !bt_came_back());
    bt.started = 0, power_ok = 0, bt_cfg.on = 1;
    power_on(0);
    check("start: the supplies failing: no radio", !bt.started && bt_state() == BT_WAIT);
    return fails != 0;
}
