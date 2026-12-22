/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Host test of the Felucca update loader (firmware/loader/ldr_core.c): a fake
 * host serves a package over the SysEx protocol, the "device" flash starts as
 * another package's flash.bin (as if that firmware were installed).
 *   ldr_test OLD.fwsc NEW.fwsc   (OLD: a package of the layout before, no wavetables; NEW: this build)
 * The unit also holds the user's data in the layout before (hal/fm1_flash_map.h FMO_*). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FELUCCA_ID "ota-FM-1_900"
#define FELUCCA_OTA_DRYRUN 0

static uint8_t nor[0x100000], *logical;
static size_t logical_len;
static uint8_t rx[1024];
static uint32_t rx_len, rx_full, now_ms, requests, erases, bad_range, record_cleared, f0_asked;
static uint32_t flash_end;                           /* the last flash_off()'s flash.bin: its size */
static uint32_t corrupt_at, corrupt_once, no_finish;   /* the host serves a damaged byte / never says "success" */

static uint32_t pack7(const uint8_t *in, uint32_t n, uint8_t *out)
{
    uint32_t acc = 0, nb = 0, o = 0;
    while (n--) {
        acc |= (uint32_t)*in++ << nb;
        nb += 8;
        while (nb >= 7) { out[o++] = acc & 0x7F; acc >>= 7; nb -= 7; }
    }
    if (nb) out[o++] = acc & 0x7F;
    return o;
}
static uint32_t unpack7h(const uint8_t *in, uint32_t n, uint8_t *out)
{
    uint32_t acc = 0, nb = 0, o = 0;
    while (n--) {
        acc |= (uint32_t)*in++ << nb;
        nb += 7;
        if (nb >= 8) { out[o++] = (uint8_t)acc; acc >>= 8; nb -= 8; }
    }
    return o;
}

static int ota_wire_send(const uint8_t *p, uint32_t n)
{
    uint8_t u[64], m[600];
    uint32_t addr, len, i, s = 0;
    unpack7h(p + 1, n - 2, u);
    if (u[2] == 0x11) return 0;
    addr = u[7] | u[8] << 8 | u[9] << 16 | (uint32_t)u[10] << 24;
    len = u[11] | u[12] << 8 | u[13] << 16;
    requests++;
    memcpy(m, "\x00\x59\x30", 3);
    m[3] = (uint8_t)(len + 8); m[4] = (uint8_t)((len + 8) >> 8); m[5] = 0; m[6] = 0;
    memcpy(m + 7, &addr, 4);
    m[11] = (uint8_t)len; m[12] = (uint8_t)(len >> 8); m[13] = 0;
    if (addr == 0xF0000000u && no_finish) {
        f0_asked++;
        return 0;                                    /* no reply */
    }
    if (addr >= 0xE0000000u) {
        f0_asked += addr == 0xF0000000u;
        memset(m + 14, 0, len);
        memcpy(m + 14, "success", 8);
    } else {
        if (addr + len > logical_len) { printf("read past the package %#x\n", addr); exit(1); }
        memcpy(m + 14, logical + addr, len);
        if (corrupt_at && addr <= corrupt_at && corrupt_at < addr + len) {
            m[14 + corrupt_at - addr] ^= 0x08;       /* (the frame's own checksum is fine: only the CRC sees it) */
            if (corrupt_once)
                corrupt_at = 0;
        }
    }
    for (i = 6; i < 14 + len; i++) s += m[i];
    m[14 + len] = (uint8_t)~s;
    rx_len = pack7(m, 15 + len, rx);
    rx_full = 1;
    return 0;
}
static int ota_frame_get(const uint8_t **p, uint32_t *n) { if (!rx_full) return 0; *p = rx; *n = rx_len; return 1; }
static void ota_frame_done(void) { rx_full = 0; }
static uint32_t ota_now_ms(void) { return now_ms; }
static void ota_idle(void) { now_ms++; }
static int ota_erase(uint32_t off) { (void)off; return -1; }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return -1; }
static int ota_fread(uint32_t off, void *p, uint32_t n) { memcpy(p, nor + off, n); return 0; }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { (void)parm; }
static void ota_leave(void) {}
#include "../firmware/hal/fm1_flash_map.h"
#include "../firmware/src/ota.c"

static int ldr_fread(uint32_t off, void *p, uint32_t n) { memcpy(p, nor + off, n); return 0; }
/* the power goes in the cut_at-th flash operation: how much of it was done depends on cut_how */
#include <setjmp.h>
static jmp_buf power;
static uint32_t ops, cut_at, cut_how;
/* never: the head, the modules (the user's), M-VAVE's data of the unit, the places of the last ones */
static int may_write(uint32_t o)
{
    return (o >= FM_APP && o < FM_APP_END) || (o >= FM_WAVES && o < FMV_UNIT) || (o >= FMV_UNIT_END && o < FM_UNIT);
}
static int cut_now(void) { return cut_at && ++ops == cut_at; }
static int ldr_erase(uint32_t off)
{
    if (cut_now()) {                                 /* nothing, the first or second half, or all of it erased */
        if (cut_how & 1u) memset(nor + off, 0xFF, 0x800);
        if (cut_how & 2u) memset(nor + off + 0x800, 0xFF, 0x800);
        longjmp(power, 1);
    }
    if (!may_write(off) || (off & 0xFFFu)) bad_range++;
    if (off < 0x4000u) { printf("ERASE IN THE HEAD %#x\n", off); exit(1); }
    erases++;
    memset(nor + off, 0xFF, 0x1000);
    return 0;
}
static int ldr_prog(uint32_t off, const void *p, uint32_t n)
{
    const uint8_t *s = p;
    uint32_t i;
    if (!may_write(off) || !n || ((off & 0xFFu) + n) > 256u) bad_range++;
    if (cut_now()) {
        for (i = 0; i < n * cut_how / 3u; i++) nor[off + i] &= s[i];
        longjmp(power, 1);
    }
    for (i = 0; i < n; i++) nor[off + i] &= s[i];
    return 0;
}
static void ldr_record_clear(void) { record_cleared++; }
static uint32_t flash_unknown;
static int ldr_flash_known(void) { return !flash_unknown; }
static void ldr_progress(uint32_t done, uint32_t total) { (void)done; (void)total; }
#include "../firmware/loader/ldr_core.c"

static uint8_t *load_logical(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    uint8_t *raw = malloc(0x200000), *lg;
    size_t n, i;
    if (!f) { perror(path); exit(2); }
    n = fread(raw, 1, 0x200000, f);
    fclose(f);
    lg = malloc(n);
    for (i = 0; i < 20; i++) memcpy(lg + i * 47, raw + i * 48, 47);
    memcpy(lg + 20 * 47, raw + 20 * 48, n - 20 * 48);
    *len = n - 20;
    free(raw);
    return lg;
}

static uint32_t flash_off(const uint8_t *lg)        /* flash.bin offset in the logical image */
{
    uint8_t h[0x400];
    uint32_t i, n;
    memcpy(h, lg, sizeof h);
    ota_jl_enc(h, 0x40);
    n = ota_rd16(h + 8);
    for (i = 0; i < n; i++) {
        uint8_t *e = h + 0x40 + i * 0x50u;
        ota_jl_enc(e, 0x50);
        if (ota_rd16(e) == 0) { flash_end = ota_rd32(e + 12); return ota_rd32(e + 8); }
    }
    return 0;
}

static int check(const char *what, int ok) { printf("%-56s %s\n", what, ok ? "ok" : "FAIL"); return ok ? 0 : 1; }

static void put_record_at(uint32_t end, uint32_t stage)   /* a valid update record (the SPL runs the loader) */
{
    uint8_t r[112];
    ota_parm_make(r);
    ota_wr32(r + 72, stage);
    ota_wr16(r, ota_crc16(r + 2, 78, 0));
    memset(nor + end - 0x1000u, 0xFF, 0x1000u);
    memcpy(nor + end - 0x100u, r, sizeof r);
}
static void put_record(void) { put_record_at(FMO_OTA + FMO_OTA_SIZE, FMO_OTA); }

static uint32_t rec_crc;                            /* the package's loader, as staged */
static int staged_ok(void)                           /* FM_OTA: the head and body as ota.c writes them */
{
    uint32_t len = ota_rd32(nor + FM_OTA + 8) - 32u;
    return len < 0x4E00u && ota_crc16(nor + FM_OTA + 2, 30, 0) == ota_rd16(nor + FM_OTA) &&
           ota_crc16(nor + FM_OTA + 32, len, 0) == rec_crc;
}

/* what the SPL does at power-on: starts the app if its header is valid, else the loader of the first record found from
 * the top down, if that loader is still there */
enum { DARK, OLD_APP, NEW_APP, LOADER };
static int waves_ok(const uint8_t *new_);
static int power_on(const uint8_t *old, const uint8_t *new_)
{
    uint8_t h[32];
    uint32_t key, s, at;
    if (ldr_chip_key(&key)) return DARK;
    memcpy(h, nor + 0x4000, 32);
    ldr_sfc(h, 32, 0, key);
    if (ota_crc16(h + 2, 30, 0) == ota_rd16(h))
        return !memcmp(nor + 0x4000, new_ + 0x4000, 0x8F000) && waves_ok(new_) ? NEW_APP : !memcmp(nor + 0x4000, old + 0x4000, 0x8F000) ? OLD_APP : DARK;
    for (s = 0xFF000u; s > 0x1000u; s -= 0x1000u)
        if (ldr_record_at(s, &at))
            return at == FM_OTA ? (staged_ok() ? LOADER : DARK) : at == FMO_OTA ? LOADER : DARK;
    return DARK;
}

/* ---- the user's data in the layout before */
static uint8_t old_img[0x100000], new_wave[4][FM_WAVE_SIZE];
static int have_wave[4] = {1, 1, 0, 1};
static void rec_at(uint32_t off, uint32_t type, uint32_t copy, uint32_t seq, uint32_t len)
{
    st_hdr_t h = {ST_MAGIC, (uint16_t)type, (uint16_t)copy, seq, len, 0, {~0u, ~0u}, 0};
    uint32_t i;
    memset(nor + off, 0xFF, 0x1000);
    for (i = 0; i < len; i++) nor[off + 256 + i] = (uint8_t)(type * 31 + copy * 7 + i * 13 + i / 256);
    h.crc = st_crc32(nor + off + 256, len);
    h.hcrc = st_crc32(&h, sizeof h - 4);
    memcpy(nor + off, &h, sizeof h);
}
static void put_user(void)
{
    uint32_t k, i;
    rec_at(FMO_SETTINGS, OBJ_SETTINGS, 0, 4, 1700);
    rec_at(FMO_SETTINGS + 0x1000, OBJ_SETTINGS, 1, 5, 1700);
    rec_at(FMO_AUTOSAVE_A, OBJ_AUTOSAVE, 0, 9, 3000);
    rec_at(FMO_AUTOSAVE_B, OBJ_AUTOSAVE, 1, 8, 3000);
    rec_at(FMO_UPRESETS, OBJ_UPRESET0, 0, 2, 3100);
    rec_at(FMO_FM6BANK + 0x1000, OBJ_FM6BANK, 1, 3, 3472);
    for (k = 0; k < 4; k++) {
        wt_user_hdr_t w = {WT_USER_MAGIC, 1, 16, 128, "MINE", WT_USER_LEN, 0, {0, 0}};
        for (i = 0; i < FM_WAVE_SIZE; i++) new_wave[k][i] = (uint8_t)(i * (k + 3) + i / 200);
        w.name[4] = (char)('1' + k);
        w.crc = st_crc32(new_wave[k], FM_WAVE_SIZE) ^ (k == 2);        /* USR3: a damaged one, not taken */
        memset(nor + FMO_USR(k), 0xFF, 0x3000);
        memcpy(nor + FMO_USR(k), &w, sizeof w);
        memcpy(nor + FMO_USR(k) + 512, new_wave[k], FM_WAVE_SIZE);
    }
    memset(nor + FMO_USR4 + 0x3000, 0xFF, 0x1000);
}
static int old_user_ok(void)                         /* the old app would find all of it */
{
    uint32_t k;
    int ok = !memcmp(nor + FMO_SETTINGS, old_img + FMO_SETTINGS, 0x3000) && !memcmp(nor + FMO_AUTOSAVE_A, old_img + FMO_AUTOSAVE_A, 0x1000) &&
             !memcmp(nor + FMO_UPRESETS, old_img + FMO_UPRESETS, 0x4000) && !memcmp(nor + FMO_FM6BANK, old_img + FMO_FM6BANK, 0x2000);
    for (k = 0; k < 4; k++) ok &= !memcmp(nor + FMO_USR(k), old_img + FMO_USR(k), 0x2200);
    return ok;
}
static int new_user_ok(void)
{
    uint32_t k;
    wt_list_t l;
    int ok = !memcmp(nor + FM_SETTINGS, old_img + FMO_SETTINGS, 0x2000) && !memcmp(nor + FM_AUTOSAVES, old_img + FMO_AUTOSAVE_A, 0x1000) &&
             !memcmp(nor + FM_AUTOSAVES + 0x1000, old_img + FMO_AUTOSAVE_B, 0x1000) &&
             !memcmp(nor + FM_UPRESETS, old_img + FMO_UPRESETS, 0x4000) && !memcmp(nor + FM_FM6BANK, old_img + FMO_FM6BANK, 0x2000);
    if (st_load(OBJ_WLIST, &l, sizeof l) != (int)sizeof l || l.magic != WT_LIST_MAGIC) return 0;
    for (k = 0; k < 4; k++)
        ok &= l.e[16 + k].state == (have_wave[k] ? WT_USER : WT_ASIS) &&
              (!have_wave[k] || (!memcmp(nor + FM_WAVE(16 + k), new_wave[k], FM_WAVE_SIZE) && l.e[16 + k].name[4] == (char)('1' + k)));
    return ok;
}
static int own_table = -1;                           /* a shipped table the user replaced: it must stay */
static uint8_t own_wave[FM_WAVE_SIZE];
static int waves_ok(const uint8_t *new_)
{
    int t, ok = 1;
    for (t = 0; t < 16; t++)
        ok &= !memcmp(nor + FM_WAVE(t), t == own_table ? own_wave : new_ + FM_WAVE(t), FM_WAVE_SIZE);
    return ok;
}

/* the unit before the update. from: 0 our layout before, 1 M-VAVE's firmware (its loader staged where the wavetables go,
 * nothing of ours), 2 today's layout (the update before this one, with a table of the user's) */
static uint8_t unit_was[0x2000];
static void unit(const uint8_t *old, int from)
{
    memset(nor, 0xFF, sizeof nor);
    if (from == 1) memset(nor + 0x93000, 0x5A, 0xE8000 - 0x93000);
    memcpy(nor, old, 0x93000);
    if (from == 0) {
        put_user();
        put_record();
        memcpy(old_img, nor, sizeof nor);
    } else if (from == 1) {
        put_record_at(0xBF000, 0xB9000);
    } else {
        memcpy(nor + FM_MODULES, "MODULE", 6);
            put_record_at(FM_OTA_END, FM_OTA);
    }
    if (from == 1) memset(nor + FMV_UNIT, 0x77, 0x2000);   /* the unit's own data (from 0: the old USR4 lies on it) */
    memcpy(unit_was, nor + FMV_UNIT, sizeof unit_was);
}
static int unit_data_ok(void)
{
    return !memcmp(nor + FMV_UNIT, unit_was, sizeof unit_was);
}

/* a cut in every flash operation of an update, each in four ways; then the update again, itself cut, then finished */
static int power_cuts(const uint8_t *old, const uint8_t *new_, int from)
{
    volatile uint32_t n, how, seen[4] = {0}, stuck = 0, dark = 0, cuts = 0, over = 0, lost = 0, total;
    static uint8_t start[0x100000];
    char w[120];
    unit(old, from);
    if (from == 2) {                                 /* the user's own table 5; the list; this loader staged */
        uint32_t i;
        put_record();
        put_user();
        memcpy(old_img, nor, sizeof nor);
        ldr_session();                               /* (made by an update from the layout before) */
        for (i = 0; i < FM_WAVE_SIZE; i++) own_wave[i] = (uint8_t)(i * 5 + i / 77);
        own_table = 5;
        memcpy(nor + FM_WAVE(5), own_wave, FM_WAVE_SIZE);
        st_load(OBJ_WLIST, &ldr_list, sizeof ldr_list);
        ldr_list.e[5].state = WT_USER; ldr_list.e[5].crc = st_crc32(own_wave, FM_WAVE_SIZE);
        ldr_list.e[6].state = WT_GONE;               /* one erased: as shipped again after an update */
        memset(nor + FM_WAVE(6), 0xFF, FM_WAVE_SIZE);
        st_save(OBJ_WLIST, &ldr_list, sizeof ldr_list);
        memcpy(nor, old, 0x93000);
        memset(nor + FM_OTA, 0xFF, 0x5000);
        {   /* staged as this firmware's ota.c does */
            uint8_t a[0x1000], b[0x1000], hdr[0x400];
            uint32_t fo, fs, oo, ol, cr;
            ota_ufw(hdr, &fo, &fs, &oo, &ol, &cr);
            ldr_stage(oo, ol, a, b);
        }
        memset(nor + FMV_UNIT, 0x77, 0x2000);
        memcpy(unit_was, nor + FMV_UNIT, sizeof unit_was);
    }
    memcpy(start, nor, sizeof nor);
    ops = 0; cut_at = ~0u;
    ldr_session();
    total = ops;
    for (n = 1; !over; n++)                          /* (the body's sectors are all alike: every 7th operation there) */
        for (how = 0; how < 4u; how++) {
            int st;
            if (n > 420u && n < total - 100u && n % 7u) continue;
            memcpy(nor, start, sizeof nor);
            ops = 0; cut_at = n; cut_how = how;
            if (!setjmp(power)) { ldr_session(); over = 1; cut_at = 0; break; }
            cuts++;
            cut_at = 0;
            st = power_on(old, new_);
            seen[st]++;
            if (st == DARK) dark++;
            if (from == 0 && st == OLD_APP && !old_user_ok()) lost++;
            if (from != 1 && st == NEW_APP && !new_user_ok()) lost++;
            if (n % 97u && n <= total - 100u && (n > 420u || n % 5u)) continue;   /* (resuming: some; all near the end) */
            ops = 0; cut_at = 1u + n * 7u % 300u; cut_how = (how + 1u) & 3u;   /* cut again soon after */
            if (st == OLD_APP && from == 0) put_record();    /* (the old app stages the update again) */
            if (st == OLD_APP && from == 1) put_record_at(0xBF000, 0xB9000);
            if (st != NEW_APP && !setjmp(power)) ldr_session();
            cut_at = 0;
            st = power_on(old, new_);
            if (st == DARK) dark++;
            if (from == 0 && st == OLD_APP) { if (!old_user_ok()) lost++; put_record(); }
            if (ldr_session() || memcmp(nor + 0x4000, new_ + 0x4000, 0x8F000) || !waves_ok(new_)) stuck++;
            if (from != 1 && !new_user_ok()) lost++;
            if (!unit_data_ok()) lost++;
        }
    printf("  %u of %u operations cut, %u cuts: old app %u, loader %u, new app %u, dark %u\n", (unsigned)(cuts / 4), (unsigned)total, (unsigned)cuts,
           (unsigned)seen[OLD_APP], (unsigned)seen[LOADER], (unsigned)seen[NEW_APP], (unsigned)dark);
    {
        static const char *const F[3] = {"from the layout before", "from M-VAVE's firmware", "from this layout"};
        int bad = 0;
        snprintf(w, sizeof w, "%s: cut anywhere: old app, new app or loader", F[from]);
        bad += check(w, cuts > 1000u && !dark && seen[LOADER] > 1000u && seen[OLD_APP] && seen[NEW_APP]);
        snprintf(w, sizeof w, "... the update again always finishes (%u not)", (unsigned)stuck);
        bad += check(w, !stuck);
        snprintf(w, sizeof w, "... nothing of the user's lost (%u times)", (unsigned)lost);
        bad += check(w, !lost);
        bad += check("... the modules and M-VAVE's unit data untouched", unit_data_ok() && !memcmp(nor + 0x93000, start + 0x93000, FM_WAVES - 0x93000));
        own_table = -1;
        return bad;
    }
}

int main(int argc, char **argv)
{
    size_t olen;
    uint8_t *old, head[0x4000];
    uint32_t ofo, nfo;
    int bad = 0, rc;
    if (argc < 3) { printf("usage: ldr_test OLD.fwsc NEW.fwsc\n"); return 2; }
    old = load_logical(argv[1], &olen);
    logical = load_logical(argv[2], &logical_len);
    ofo = flash_off(old);
    nfo = flash_off(logical);
    if (flash_end != FM_PKG_END) { printf("flash.bin ends at %#x\n", flash_end); return 2; }
    {   /* the loader in the package: the CRC its head stores for its body */
        uint8_t h[0x400];
        uint32_t i;
        memcpy(h, logical, sizeof h);
        ota_jl_enc(h, 0x40);
        for (i = 0; i < ota_rd16(h + 8); i++) {
            ota_jl_enc(h + 0x40 + i * 0x50u, 0x50);
            if (ota_rd16(h + 0x40 + i * 0x50u) == 100) rec_crc = ota_rd16(logical + ota_rd32(h + 0x40 + i * 0x50u + 8) + 2);
        }
    }
    /* device: OLD installed, the user's data, plus a valid update record at 0xE4F00 */
    unit(old + ofo, 0);
    memcpy(head, nor, sizeof head);
    rc = ldr_session();
    printf("  rc %d, %u requests, %u sector erases\n", rc, requests, erases);
    bad += check("install completes", rc == 0);
    bad += check("app area == the new package's flash.bin", !memcmp(nor + 0x4000, logical + nfo + 0x4000, 0x93000 - 0x4000));
    bad += check("the shipped wavetables == the package's", waves_ok(logical + nfo));
    bad += check("settings, working sound, presets, patches, USR1..USR4 there", new_user_ok());
    bad += check("the old projects left where they are (modules area)", !memcmp(nor + 0x93000, old_img + 0x93000, FM_WAVES - 0x93000));
    bad += check("flash head [0, 0x4000) untouched", !memcmp(nor, head, sizeof head));
    bad += check("finish asked (0xF0000000)", f0_asked >= 1);
    bad += check("update record cleared (RAM + flash)", record_cleared && nor[0xE4F06] == 0xFF);
    bad += check("no write outside the allowed windows", bad_range == 0);
    /* same package again: nothing to erase */
    erases = 0; requests = 0;
    put_record_at(FM_OTA_END, FM_OTA);               /* (staged by the new firmware) */
    rc = ldr_session();
    bad += check("re-run with the same package erases its record only", rc == 0 && erases == 1);
    nor[FM_WAVE(3) + 0x1123] ^= 0x10;                /* a wavetable damaged: only its sector is written, and the first */
    put_record_at(FM_OTA_END, FM_OTA);
    erases = 0;
    rc = ldr_session();
    bad += check("a damaged shipped wavetable is repaired", rc == 0 && erases == 4 && waves_ok(logical + nfo));
    logical[nfo + 0x93000] ^= 1;                     /* not ours (no mark): its CRC is wrong too, so nothing starts, */
    memset(nor + FM_WAVES, 0xA5, 0x4000);            /* but above all nothing is written up there */
    rc = ldr_session();
    bad += check("a longer flash.bin that is not ours: only the app is written", nor[FM_WAVES] == 0xA5 && nor[FM_WAVES + 0x3FFF] == 0xA5);
    logical[nfo + 0x93000] ^= 1;
    unit(old + ofo, 0);                              /* another package: the user went back to the layout before and on */
    ldr_session();
    memcpy(nor, old + ofo, 0x93000);
    rec_at(FMO_SETTINGS, OBJ_SETTINGS, 0, 6, 1500);
    put_record();
    rc = ldr_session();
    bad += check("back to an old version, then here again: its newer data comes along", rc == 0 && !memcmp(nor + FM_SETTINGS, nor + FMO_SETTINGS, 0x1000));
    /* a package for another chip key is refused before any erase */
    {
        uint8_t save = logical[nfo + 0x4000 + 5];
        logical[nfo + 0x4000 + 5] ^= 0x5A;           /* app area head no longer decrypts */
        unit(old + ofo, 0);
        erases = 0;
        rc = ldr_session();
        bad += check("foreign key / damaged app head refused, nothing erased", rc == -6 && erases == 0);
        logical[nfo + 0x4000 + 5] = save;
    }
    /* one bit damaged on the way, once: the CRC sees it, the next pass rewrites that sector */
    {
        const uint8_t r6 = 0x41;                     /* byte 6 of a valid record ("AT"); 0xFF once erased */
        unit(old + ofo, 0);
        record_cleared = 0;
        corrupt_at = nfo + 0x30123u;
        corrupt_once = 1;
        rc = ldr_session();
        bad += check("a byte damaged once: caught by the CRC, fixed by a 2nd pass", rc == 0 && record_cleared
                     && nor[0xE4F06] == 0xFF && !memcmp(nor + 0x4000, logical + nfo + 0x4000, 0x93000 - 0x4000));
        /* the package itself damaged (every pass): the record stays, nothing is booted */
        unit(old + ofo, 0);
        record_cleared = 0;
        corrupt_at = nfo + 0x30123u;
        corrupt_once = 0;
        rc = ldr_session();
        bad += check("a damaged package: refused after 3 passes, the record stays", rc == -12 && !record_cleared
                     && nor[0xE4F06] == r6);
        corrupt_at = nfo + 0x100u;                   /* in the head: never written, still checked */
        rc = ldr_session();
        bad += check("... also when the damage is in the head", rc == -12 && !record_cleared);
        corrupt_at = 0;
        /* no "success" from the host: the record stays (the host can finish later) */
        no_finish = 1;
        rc = ldr_session();
        bad += check("no \"success\" from the host: the record stays", rc == -13 && !record_cleared && nor[0xE4F06] == r6);
        no_finish = 0;
        rc = ldr_session();
        bad += check("... and the next session finishes", rc == 0 && record_cleared && nor[0xE4F06] == 0xFF);
    }
    /* another flash chip: nothing written, the records go (the old firmware starts again) */
    {
        unit(old + ofo, 0);
        record_cleared = 0;
        erases = 0;
        flash_unknown = 1;
        rc = ldr_session();
        bad += check("unknown flash chip: nothing written, record dropped", rc == -14 && record_cleared && erases == 1
                     && nor[0xE4F06] == 0xFF && !memcmp(nor, old + ofo, 0x93000));
        flash_unknown = 0;
    }
    no_finish = 0; corrupt_at = 0;
    bad += check("no write outside the allowed windows, ever", bad_range == 0);
    bad += power_cuts(old + ofo, logical + nfo, argc > 3 ? atoi(argv[3]) : 0);
    printf("%s\n", bad ? "LOADER TEST FAILED" : "loader test passed");
    return bad != 0;
}
