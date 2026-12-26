/* SPDX-License-Identifier: GPL-3.0-only */
/* What lies where in the FM-1's 1 MiB of flash. Offsets, not XIP addresses; every area is whole 4 KiB sectors.
 * FM_*: the layout. FMO_*: the one before it (26.1-beta3 and older), which the update loader moves the user's data out
 * of (loader/ldr_core.c). tests/flash_map_test.c checks both, and that the way from one to the other is safe. */
#ifndef FM1_FLASH_MAP_H
#define FM1_FLASH_MAP_H

#define FM_SIZE        0x100000u

/* X(name, start, end), in order, without a gap */
#define FM_AREAS(X) \
    X(BOOT,      0x00000u, 0x04000u)  /* the bootloader: never written */ \
    X(APP,       0x04000u, 0x93000u)  /* the program */ \
    X(MODULES,   0x93000u, 0xB3000u)  /* for engine and effect modules; from here up: not encrypted */ \
    X(WAVES,     0xB3000u, 0xDB000u)  /* 20 wavetables of 8 KiB: 16 as shipped, then USR1..USR4; all editable */ \
    X(LOOPS,     0xDB000u, 0xEC000u)  /* the 4 projects, A / B, then the looper's loop (FM_LOOP_SEC) */ \
    X(WLIST,     0xEC000u, 0xEE000u)  /* the wavetables' list, A / B (src/wt_store.h) */ \
    X(UPRESETS,  0xEE000u, 0xF2000u)  /* 2 user preset banks, A / B */ \
    X(FM6BANK,   0xF2000u, 0xF4000u)  /* A / B */ \
    X(AUTOSAVES, 0xF4000u, 0xF6000u)  /* the working sound, A / B */ \
    X(SETTINGS,  0xF6000u, 0xF8000u)  /* A / B */ \
    X(OTA,       0xF8000u, 0xFD000u)  /* the update loader, staged; its record 256 B before the end */ \
    X(UNIT,      0xFD000u, 0xFF000u)  /* the copy of FMV_UNIT (project.c unit_keep) */ \
    X(KEY,       0xFF000u, 0x100000u) /* key_mac: never written */

#define FM_ENUM(name, lo, hi) FM_##name = (int)(lo), FM_##name##_END = (int)(hi),
enum { FM_AREAS(FM_ENUM) FM_COUNT_ };
#define FM_PLAIN       ((uint32_t)FM_MODULES)
#define FM_WAVE_SIZE   0x2000u
#define FM_WAVE_SHIPPED 16u           /* tables 0..15: in the update package */
#define FM_WAVE_N      20u
#define FM_WAVE(t)     (FM_WAVES + (uint32_t)(t) * FM_WAVE_SIZE)
#define FM_PKG_END     FM_WAVE(FM_WAVE_SHIPPED)   /* where the package's flash.bin ends */
#define FM_PKG_MAGIC   0x4C475554u    /* "TUGL", flash.bin's first word at MODULES; then the layout's version. The rest
                                       * of MODULES is 0xFF in the package and never written by the loader */
#define FM_PKG_LAYOUT  2u

/* [off, off + n) inside [lo, hi), without wrapping: off + n can overflow, and
 * the 1 MiB part ignores the high address bits, so a wrapped range lands low. */
#define FL_IN(off, n, lo, hi) ((uint32_t)(off) >= (uint32_t)(lo) && (uint32_t)(off) <= (uint32_t)(hi) && \
                               (uint32_t)(n) <= (uint32_t)(hi) - (uint32_t)(off))
/* what M-VAVE's V15 saved about this unit: its radio's calibration (0xE8000) and Bluetooth identity (0xE9000). Blank
 * on many units, and V16 keeps them elsewhere. The new program copies both to UNIT at its first start (wt_list.unit) and
 * never writes here: the looper's sectors go around it */
#define FMV_UNIT       0xE8000u
#define FMV_UNIT_END   0xEA000u
/* the looper's sectors (src/loop_store.c), s 0..FM_LOOP_N - 1: what the projects and FMV_UNIT leave of LOOPS */
#define FM_LOOP_N      7u
#define FM_LOOP_FIRST  0xE3000u
#define FM_LOOP_SEC(s) ((s) < 5u ? FM_LOOP_FIRST + (uint32_t)(s) * 0x1000u : FMV_UNIT_END + ((uint32_t)(s) - 5u) * 0x1000u)
/* the firmware's own store: all but the program, the modules, FMV_UNIT, the staging and the key */
#define FL_STORE_OK(off, n) (FL_IN(off, n, FM_WAVES, FMV_UNIT) || FL_IN(off, n, FMV_UNIT_END, FM_SETTINGS_END) || \
                             FL_IN(off, n, FM_UNIT, FM_UNIT_END))
/* going back to M-VAVE's V16 (felucca.c ota_leave): blank these sectors first, all from the wavetables to the staged
 * loader but FMV_UNIT; the modules lie where V16 writes its own program and sounds, or nothing */
#define FL_LEAVE(s) (FL_IN(s, 0x1000u, FM_WAVES, FM_OTA) && !FL_IN(s, 0x1000u, FMV_UNIT, FMV_UNIT_END))
#define FL_OTA_OK(off, n) FL_IN(off, n, FM_OTA, FM_OTA_END)
/* the modules (src/editor_mod.c, only with FELUCCA_MODULES): never the first sector, the package's mark */
#define FL_MOD_OK(off, n) FL_IN(off, n, FM_MODULES + 0x1000u, FM_MODULES_END)

/* ---- the layout before */
#define FMO_PROJECTS   0x97000u      /* 4 projects, A / B: Tugboat has no page for them, so they are left behind */
#define FMO_AUTOSAVE_A 0x9F000u
#define FMO_USR1       0xA0000u      /* USR1..USR3, 80 KiB each: a wavetable uses the first 12 KiB (header, data at +512) */
#define FMO_USR_SIZE   0x14000u
#define FMO_USR4       0xE7000u
#define FMO_USR(k)     ((k) < 3u ? FMO_USR1 + (k) * FMO_USR_SIZE : FMO_USR4)
#define FMO_UPRESETS   0xDC000u      /* 2 banks, A / B */
#define FMO_FM6BANK    0xE5000u      /* A / B */
#define FMO_OTA        0xE0000u
#define FMO_OTA_SIZE   0x05000u
#define FMO_SETTINGS   0xFC000u      /* A / B */
#define FMO_AUTOSAVE_B 0xFE000u

/* the storage records (src/storage.c), one sector each: X(what, from, to, sectors). No target held anything before, so
 * until the new program starts the old one still finds everything; the user wavetables likewise go to FM_WAVE(16..) */
#define FMO_MOVES(X) \
    X("autosave A", FMO_AUTOSAVE_A, FM_AUTOSAVES,            1u) \
    X("autosave B", FMO_AUTOSAVE_B, FM_AUTOSAVES + 0x1000,   1u) \
    X("presets",    FMO_UPRESETS,   FM_UPRESETS,             4u) \
    X("FM6 bank",   FMO_FM6BANK,    FM_FM6BANK,              2u) \
    X("settings",   FMO_SETTINGS,   FM_SETTINGS,             2u)
#endif
