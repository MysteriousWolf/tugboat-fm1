/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca update loader, the portable part (step 2 of the M-UPGRADE update
 * protocol).
 *
 * The host serves the package ("logical image") with cmd 0x30 reads (ota.c).
 * The loader:
 *   1. reads the UFW header and finds flash.bin;
 *   2. checks that the package's app area decrypts with THIS chip's key
 *      (taken from isd_config.ini in the device's own flash head), so a
 *      package for another key is refused before anything is erased;
 *   3. for a package with the wavetables (FM_PKG_MAGIC; hal/fm1_flash_map.h): moves the user's data out of the
 *      layout before, if that is what the unit has (ldr_move), and makes sure this loader is staged where nothing
 *      below writes (ldr_stage);
 *   4. writes ONLY the app area and those wavetables that are not the user's own, sector by sector, skipping
 *      sectors that are already equal, and verifies each one: the app's header
 *      (the first sector) is made invalid first and written last; the flash head
 *      (SPL, isd_config) is never written;
 *   5. checks the CRC16 the package stores for flash.bin against everything it
 *      was served (the head too, which it never writes; a mismatch: up to two
 *      more passes, rewriting what differs), asks 0xF0000000 ("success"), then
 *      invalidates the update record (RAM and flash) so the SPL boots the new
 *      app, and resets. A damaged package or no "success" leaves the record:
 *      the loader stays (also after a power cycle) and the host can resume.
 * Power loss during 3: the old app, whose data is all still there. During 4: no app header, and the record is still there: the SPL
 * should run the loader again on the next power-on, and the host can resume
 * (m-bootloader docs/SPEC.md 6.2; not yet tried on a unit).
 *
 * Hooks from the platform (loader.c, tests/ldr_test.c):
 *   ldr_fread(off, p, n)  ldr_erase(off)  ldr_prog(off, p, n)   flash, 0 = ok
 *   ldr_record_clear()    forget the RAM update record
 *   ldr_flash_known()     the flash chip is the 1 MiB part SLOOP's storage expects (else nothing is
 *                         written: the update records go and the old firmware starts again)
 *   ldr_progress(done, total)
 * plus the ota.c hooks (frames, time, idle). */
#include "../hal/fm1_flash_map.h"
#include "../src/wt_store.h"
#define LDR_APP_LO ((uint32_t)FM_APP)
#define LDR_APP_HI ((uint32_t)FM_APP_END)
#define LDR_REC_LO FM_PLAIN                     /* update records live above the app ... */
#define LDR_REC_HI ((uint32_t)FM_UNIT)          /* ... and below the unit's own data */

static int ldr_fread(uint32_t off, void *p, uint32_t n);
static int ldr_erase(uint32_t off);
static int ldr_prog(uint32_t off, const void *p, uint32_t n);
static void ldr_record_clear(void);
static int ldr_flash_known(void);
static void ldr_progress(uint32_t done, uint32_t total);

/* SFC cipher: per 32-byte block, key ^ (block offset >> 2) */
static void ldr_sfc(uint8_t *p, uint32_t n, uint32_t base_off, uint32_t key)
{
    uint32_t i, j;
    for (i = 0; i < n; i += 32u) {
        uint32_t k = key ^ ((base_off + i) >> 2);
        for (j = 0; j < 32u && i + j < n; j++) {
            p[i + j] ^= (uint8_t)k;
            k = ((k << 1) ^ (k & 0x8000u ? 0x1021u : 0u)) & 0xFFFFu;
        }
    }
}

static int st_read(uint32_t off, void *dst, uint32_t n) { return ldr_fread(off, dst, n); }
static int st_erase(uint32_t off) { return ldr_erase(off); }
static int st_prog(uint32_t off, const void *src, uint32_t n) { return ldr_prog(off, src, n); }
#include "../src/storage.c"

/* chip key from the device's flash head: JLFS top entries (ENC 0xFFFF) -> isd_config.ini blob */
static int ldr_chip_key(uint32_t *key)
{
    uint8_t e[32], blob[34];
    uint32_t off, i, sum, k;
    for (off = 32; off < 0x400u; off += 32u) {
        if (ldr_fread(off, e, 32))
            return -1;
        ota_jl_enc(e, 32);
        if (ota_crc16(e + 2, 30, 0) != ota_rd16(e))
            return -2;
        if (!ota_memeq(e + 16, (const uint8_t *)"isd_config.ini", 15)) {
            if (ota_rd16(e + 14))
                return -3;                               /* last entry, not found */
            continue;
        }
        if (ldr_fread(ota_rd32(e + 4), blob, 34) || ota_crc16(blob, 32, 0) != ota_rd16(blob + 32))
            return -4;
        for (i = 0, sum = 0; i < 16u; i++)
            sum += blob[i];
        sum &= 0xFFu;
        sum = sum >= 0xE0u ? 0xAAu : sum <= 0x10u ? 0x55u : sum;
        for (i = 0, k = 0; i < 16u; i++)
            if ((uint32_t)(blob[16 + i] ^ blob[15 - i]) < sum)
                k |= 1u << i;
        *key = k;
        return 0;
    }
    return -3;
}

#define LDR_EBADPKG (-12)                       /* flash.bin as served does not match the package's CRC16 */
#define LDR_ENOFIN (-13)                        /* no "success" from the host */
#define LDR_EFLASH (-14)                        /* another flash chip: nothing written, the records dropped */

static int ldr_record_at(uint32_t end, uint32_t *stage)   /* a valid update record 256 B before end; its loader's place */
{
    uint8_t r[80];
    if (ldr_fread(end - 0x100u, r, 80) || ota_rd16(r + 6) != 0x5441u || !ota_rd16(r) || ota_rd16(r) != ota_crc16(r + 2, 78, 0))
        return 0;
    *stage = ota_rd32(r + 72);
    return 1;
}

/* the update records (RAM, and flash: a 4K boundary - 256) go: the SPL boots the app */
static void ldr_records_drop(void)
{
    uint32_t s;
    ldr_record_clear();
    for (s = LDR_REC_HI; s > LDR_REC_LO; s -= 0x1000u) {
        uint32_t at;
        if (ldr_record_at(s, &at) && (s <= FMV_UNIT || s > FMV_UNIT_END))
            ldr_erase(s - 0x1000u);
    }
}

static int ldr_get(uint32_t off, uint8_t *p)            /* a sector of the package */
{
    uint32_t k;
    for (k = 0; k < 0x1000u; k += 512u)
        if (ota_read(off + k, p + k, 512))
            return -1;
    return 0;
}

/* a sector written and verified; its first 32 bytes last, so that the app's first sector, cut short, has no header */
static int ldr_sector(uint32_t s, const uint8_t *sec, uint8_t *cur)
{
    uint32_t tries, k;
    for (tries = 0; tries < 2u; tries++) {
        if (ldr_erase(s))
            return -9;
        for (k = 0x1000u - 256u; k; k -= 256u)
            if (ldr_prog(s + k, sec + k, 256))
                return -10;
        if (ldr_prog(s + 32u, sec + 32, 224) || ldr_prog(s, sec, 32))
            return -10;
        if (ldr_fread(s, cur, 0x1000u))
            return -8;
        if (ota_memeq(sec, cur, 0x1000u))
            return 0;
    }
    return -11;                                          /* verify failed twice */
}

/* Before anything of the old app goes, its header does: one page of zeros, then the erase. The SPL runs the loader from
 * the flash record only when it finds no app header (a valid one it starts, whatever follows it: a unit whose power
 * went in the middle of an update that wrote the first sector first stayed dark, ChoralRoot docs/BOOT-SAFETY.md). So
 * from here until the last 32 bytes of the new first sector, a power cut leads back to this loader. */
static int ldr_head_kill(void)
{
    static const uint8_t zero[256];
    if (ldr_prog(LDR_APP_LO, zero, 256))
        return -10;
    return ldr_erase(LDR_APP_LO) ? -9 : 0;
}

static wt_list_t ldr_list;                       /* the wavetables' list (src/wt_store.h) */
static int ldr_list_load(void)
{
    return st_load(OBJ_WLIST, &ldr_list, sizeof ldr_list) == (int)sizeof ldr_list && ldr_list.magic == WT_LIST_MAGIC &&
           ldr_list.n == FM_WAVE_N;
}

static int ldr_crc32_of(uint32_t off, uint32_t n, uint8_t *buf, uint32_t *crc)   /* buf: 4 KiB */
{
    uint32_t c = 0, k;
    for (; n; n -= k, off += k) {
        k = n < 0x1000u ? n : 0x1000u;
        if (ldr_fread(off, buf, k))
            return -8;
        c = st_crc32_more(c, buf, k);
        ldr_progress(0, 1);
    }
    *crc = c;
    return 0;
}

/* The user's data out of the layout before (FMO_*) into today's. Its places are only read, and nothing here lies on
 * them, so a cut leaves the old app with all of it, and the next session does this again from the start. The
 * wavetables' list goes in last: with it and no app header, the data has moved (and its old places may be gone).
 * With an app header: moved again if this session was started by an app of the old layout (its record is there: the
 * user went back to it, and what it holds is newer). A record left there is not enough: the power can go after the new
 * app's header, before the record goes, and by then the old places are written over. So the list says which app this
 * loader wrote (app, before its header), and if that is the one there, nothing moves. */
static int ldr_move(uint32_t key, uint8_t *sec, uint8_t *cur)
{
#define LDR_MV(what, from, to, n) {from, to, n},
    static const struct { uint32_t from, to, n; } MV[] = {FMO_MOVES(LDR_MV)};
    uint32_t i, k, at;
    int rc, alive, listed = ldr_list_load();
    uint32_t app;
    if (ldr_fread(LDR_APP_LO, cur, 32))
        return -8;
    app = st_crc32(cur, 32);
    ldr_sfc(cur, 32, 0, key);
    alive = ota_crc16(cur + 2, 30, 0) == ota_rd16(cur);
    if (listed && !(alive && app != ldr_list.app && ldr_record_at(FMO_OTA + FMO_OTA_SIZE, &at) && at == FMO_OTA))
        return 0;
    for (i = 0; i < sizeof MV / sizeof MV[0]; i++)
        for (k = 0; k < MV[i].n; k++) {
            uint32_t to = MV[i].to + k * 0x1000u;
            if (ldr_fread(MV[i].from + k * 0x1000u, sec, 0x1000u) || ldr_fread(to, cur, 0x1000u))
                return -8;
            if (ota_rd32(sec) == ST_MAGIC) {
                if (!ota_memeq(sec, cur, 0x1000u) && (rc = ldr_sector(to, sec, cur)) != 0)
                    return rc;
            } else if (ota_rd32(cur) == ST_MAGIC && ldr_erase(to)) {   /* (nothing there: not an older one either) */
                return -9;
            }
            ldr_progress(0, 1);
        }
    if (!listed)
        for (i = 0; i < sizeof ldr_list; i++)
            ((uint8_t *)&ldr_list)[i] = 0;
    ldr_list.magic = WT_LIST_MAGIC;
    ldr_list.n = FM_WAVE_N;
    for (i = 0; i < FM_WAVE_N - FM_WAVE_SHIPPED; i++) {   /* USR1..USR4: a wavetable, or empty (a sample: Tugboat plays none) */
        wt_ent_t *e = &ldr_list.e[FM_WAVE_SHIPPED + i];
        uint32_t from = FMO_USR(i), to = FM_WAVE(FM_WAVE_SHIPPED + i), crc;
        wt_user_hdr_t w;
        for (k = 0; k < sizeof *e; k++)
            ((uint8_t *)e)[k] = 0;
        if (ldr_fread(from, &w, sizeof w))
            return -8;
        if (!wt_user_hdr_ok(&w))
            continue;
        if (ldr_crc32_of(from + 0x200u, WT_USER_LEN, sec, &crc))
            return -8;
        if (crc != w.crc)
            continue;
        for (k = 0; k < WT_USER_LEN; k += 0x1000u) {
            if (ldr_fread(from + 0x200u + k, sec, 0x1000u))
                return -8;
            if ((rc = ldr_sector(to + k, sec, cur)) != 0)
                return rc;
        }
        for (k = 0; k < 8u; k++)
            e->name[k] = w.name[k];
        e->crc = crc;
        e->state = WT_USER;
    }
    ldr_list.unit = 0;                                   /* (the layout before had its settings and autosave there) */
    return st_save(OBJ_WLIST, &ldr_list, sizeof ldr_list) ? -11 : 0;
}

/* This loader must be in flash, with a record, somewhere that is not written below: M-VAVE's firmware stages it where
 * the wavetables go. If it is not in one of our two places, it is fetched again (the package's ota.bin) into FM_OTA,
 * as ota.c stages it: the body, then the head, then the record. */
static int ldr_stage(uint32_t ota_off, uint32_t ota_len, uint8_t *sec, uint8_t *cur)
{
    uint32_t at, i, n, len, crc = 0;
    if ((ldr_record_at(FM_OTA_END, &at) && at == FM_OTA) || (ldr_record_at(FMO_OTA + FMO_OTA_SIZE, &at) && at == FMO_OTA))
        return 0;
    if (!ota_off || ota_len <= 0x40u || ota_len > FM_OTA_END - FM_OTA - 0x200u)
        return -3;
    len = ota_len - 0x20u;                               /* (after its outer head, which ota.c leaves out too) */
    for (i = 0; i < (uint32_t)(FM_OTA_END - FM_OTA); i += 0x1000u)
        if (ldr_erase(FM_OTA + i))
            return -9;
    for (i = 0; i < len; i += n) {
        uint32_t p, room = 0x100u - ((0x20u + i) & 0xFFu);
        n = len - i < 224u ? len - i : 224u;
        if (ota_read(ota_off + 0x20u + i, sec, n))
            return -7;
        crc = ota_crc16(sec, n, crc);
        p = n < room ? n : room;                         /* (a program stays inside its 256-byte page) */
        if (ldr_prog(FM_OTA + 0x20u + i, sec, p) || (n > p && ldr_prog(FM_OTA + 0x20u + i + p, sec + p, n - p)))
            return -10;
        if (ldr_fread(FM_OTA + 0x20u + i, cur, n) || !ota_memeq(sec, cur, n))
            return -11;
    }
    if (ota_read(ota_off, sec, 32))
        return -7;
    if (ota_rd16(sec + 2) != crc)                        /* the head's CRC of the body */
        return LDR_EBADPKG;
    ota_stage_head_make(sec, len);
    if (ldr_prog(FM_OTA, sec, 32) || ldr_fread(FM_OTA, cur, 32) || !ota_memeq(sec, cur, 32))
        return -11;
    ota_parm_make(sec);
    if (ldr_prog(FM_OTA_END - 0x100u, sec, OTA_PARM_LEN) || !ldr_record_at(FM_OTA_END, &at))
        return -11;
    return 0;
}

static int ldr_wave_mine(uint32_t s, uint8_t *buf)       /* the sector's table is the user's own, whole: left alone */
{
    static uint32_t of, mine;                            /* (of: 1 + the table last looked at) */
    uint32_t t = (s - FM_WAVES) / FM_WAVE_SIZE, crc;
    if (s == FM_WAVES)
        of = 0;
    if (of != t + 1u) {
        of = t + 1u;
        mine = ldr_list.e[t].state == WT_USER && !ldr_crc32_of(FM_WAVE(t), WT_USER_LEN, buf, &crc) && crc == ldr_list.e[t].crc;
    }
    return (int)mine;
}

static int ldr_pass(void)
{
    static uint8_t hdr[0x400], sec[0x1000], cur[0x1000];
    uint32_t i, fl_off, fl_size, ota_off, ota_len, key, s, n, want, crc = 0, done = 0, total = LDR_APP_HI - LDR_APP_LO;
    int rc, stale = 0, waves = 0;
    /* 1. UFW header + entry list (ota.c) */
    if ((rc = ota_ufw(hdr, &fl_off, &fl_size, &ota_off, &ota_len, &want)) != 0)
        return rc;
    if (!fl_off || fl_size < LDR_APP_HI)
        return -3;
    /* 2. the package's app area must decrypt with this chip's key */
    if ((rc = ldr_chip_key(&key)) != 0)
        return -40 + rc;
    if (ota_read(fl_off + LDR_APP_LO, sec, 32))
        return -5;
    ldr_sfc(sec, 32, 0, key);
    if (ota_crc16(sec + 2, 30, 0) != ota_rd16(sec))
        return -6;                                       /* package for another chip key */
    if (!ldr_flash_known()) {                            /* SLOOP would run without its storage and could not */
        ldr_records_drop();                              /* be updated again: keep the firmware there is */
        return LDR_EFLASH;
    }
    if (fl_size == FM_PKG_END) {                         /* only our own: another firmware's flash.bin may be this long */
        if (ota_read(fl_off + FM_MODULES, sec, 32))
            return -5;
        waves = ota_rd32(sec) == FM_PKG_MAGIC && ota_rd32(sec + 4) == FM_PKG_LAYOUT;
    }
    if (waves) {
        total += FM_PKG_END - FM_WAVES;
        if ((rc = ldr_move(key, sec, cur)) != 0 || (rc = ldr_stage(ota_off, ota_len, sec, cur)) != 0)
            return rc;
        if (!ldr_list_load())                            /* (just written, or found) */
            return -11;
    }
    /* the head of flash.bin is never written, but it is part of the package's CRC */
    for (s = 0; s < LDR_APP_LO; s += 512u) {
        if (ota_read(fl_off + s, sec, 512))
            return -7;
        crc = ota_crc16(sec, 512, crc);
    }
    /* 4. the app area, then the wavetables, sector by sector; the first one is only compared here, and written last (ldr_head_kill) */
    for (s = LDR_APP_LO; s < (waves ? FM_PKG_END : LDR_APP_HI); s += 0x1000u) {
        if (s == FM_MODULES) {                           /* our package: a mark, then blank, not written (the modules there
                                                          * are the user's), and not asked for but for the CRC */
            if (ota_read(fl_off + s, sec, 512))
                return -7;
            crc = ota_crc16(sec, 512, crc);
            for (i = 0; i < 512u; i++)
                sec[i] = 0xFF;
            for (s += 512u; s < FM_WAVES; s += 512u) {
                crc = ota_crc16(sec, 512, crc);
                if (!(s & 0xFFFu))
                    ldr_progress(done, total);
            }
        }
        if (ldr_get(fl_off + s, sec))
            return -7;
        crc = ota_crc16(sec, 0x1000u, crc);
        if (ldr_fread(s, cur, 0x1000u))
            return -8;
        if (!ota_memeq(sec, cur, 0x1000u) && !(s >= FM_WAVES && ldr_wave_mine(s, cur))) {
            if (!stale && (rc = ldr_head_kill()) != 0)
                return rc;
            stale = 1;
            if (s != LDR_APP_LO && (rc = ldr_sector(s, sec, cur)) != 0)
                return rc;
        }
        done += 0x1000u;
        ldr_progress(done, total);
    }
    for (; s < fl_size; s += n) {                 /* (a flash.bin longer than what is written) */
        n = fl_size - s < 512u ? fl_size - s : 512u;
        if (ota_read(fl_off + s, sec, n))
            return -7;
        crc = ota_crc16(sec, n, crc);
    }
    /* 5. finish: the whole package arrived as it was built, the host confirms, the record goes,
     *    the SPL boots the app */
    if (crc != want)
        return LDR_EBADPKG;                              /* (the first sector stays invalid: nothing half-right starts) */
    if (stale) {
        if (ldr_get(fl_off + LDR_APP_LO, sec))
            return -7;
        if (waves && ldr_list.app != st_crc32(sec, 32)) {    /* (first: ldr_move) */
            ldr_list.app = st_crc32(sec, 32);
            if (st_save(OBJ_WLIST, &ldr_list, sizeof ldr_list))
                return -11;
        }
        if ((rc = ldr_sector(LDR_APP_LO, sec, cur)) != 0)
            return rc;
        if (ldr_fread(LDR_APP_LO, cur, 0x1000u) || !ota_memeq(sec, cur, 0x1000u))
            return -11;
    }
    if (waves) {                                         /* what was erased or damaged is as shipped again */
        for (i = 0, n = 0; i < FM_WAVE_SHIPPED; i++)
            if ((ldr_list.e[i].state || ldr_list.e[i].crc) && !ldr_wave_mine(FM_WAVE(i), cur)) {   /* (a shipped
                                                          * one's CRC: the new program puts it back, wt_boot) */
                for (s = 0; s < sizeof ldr_list.e[i]; s++)
                    ((uint8_t *)&ldr_list.e[i])[s] = 0;
                n++;
            }
        if (n && st_save(OBJ_WLIST, &ldr_list, sizeof ldr_list))
            return -11;
    }
    for (i = 0; i < 4u; i++)
        if (!ota_read(0xF0000000u, sec, 8))
            break;
    if (i == 4u)
        return LDR_ENOFIN;
    ldr_records_drop();
    return 0;
}

/* a pass that does not add up (a byte damaged on the way) is run again: the host answers any read, so it
 * just serves the image once more and the sectors that differ are rewritten; a package that is damaged
 * itself fails every pass and the record stays */
static int ldr_session(void)
{
    int rc = LDR_EBADPKG;
    uint32_t pass;
    for (pass = 0; pass < 3u && rc == LDR_EBADPKG; pass++)
        rc = ldr_pass();
    return rc;
}
