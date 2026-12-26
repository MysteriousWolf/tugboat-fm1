/* SPDX-License-Identifier: GPL-3.0-only */
/* firmware/hal/fm1_flash_map.h: the flash layout and the one before it, and that the user's data can go from one to the
 * other without a place where it would be on neither (the loader doing it, cut anywhere: tests/ldr_test.c). */
#include <stdint.h>
#include <stdio.h>
#include "../firmware/hal/fm1_flash_map.h"

static int bad;
static void check(const char *what, int ok) { printf("%-76s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }

typedef struct { const char *name; uint32_t lo, hi; } area_t;
#define A(n, l, h) {#n, l, h},
static const area_t now[] = {FM_AREAS(A)};
static const area_t old[] = {              /* what held the user's data before: a slot's first 12 KiB, the rest never read */
    {"autosave A", FMO_AUTOSAVE_A, FMO_AUTOSAVE_A + 0x1000u}, {"USR1", FMO_USR(0u), FMO_USR(0u) + 0x3000u},
    {"USR2", FMO_USR(1u), FMO_USR(1u) + 0x3000u}, {"USR3", FMO_USR(2u), FMO_USR(2u) + 0x3000u},
    {"user presets", FMO_UPRESETS, FMO_UPRESETS + 0x4000u}, {"staged loader", FMO_OTA, FMO_OTA + FMO_OTA_SIZE},
    {"FM6 bank", FMO_FM6BANK, FMO_FM6BANK + 0x2000u}, {"USR4", FMO_USR4, FMO_USR4 + 0x3000u},
    {"settings, autosave B", FMO_SETTINGS, FM_KEY}};
typedef struct { const char *name; uint32_t from, to, n; } move_t;
#define M(n, f, t, b) {n, f, (uint32_t)(t), (b) * 0x1000u},
static const move_t moves[] = {FMO_MOVES(M) {"USR1..USR4", FMO_USR1, FM_WAVE(16), 4u * FM_WAVE_SIZE},
                               {"the wavetables' list", 0, FM_WLIST, 0x2000u}};
#define N(a) (sizeof(a) / sizeof(a)[0])
static int meets(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { return a < d && c < b; }

int main(void)
{
    uint32_t i, j, at = 0;
    int ok = 1;
    for (i = 0; i < N(now); i++) {
        ok &= now[i].lo == at && now[i].hi > at && !(now[i].hi & 0xFFFu);
        at = now[i].hi;
    }
    check("whole sectors, no gap, no overlap, 1 MiB", ok && at == FM_SIZE);
    check("20 wavetables of 8 KiB, the package's flash.bin ends after the 16 shipped",
          FM_WAVE(FM_WAVE_N) == FM_WAVES_END && FM_PKG_END == 0xD3000u);
    for (ok = 1, i = 0; i < N(moves); i++)
        for (j = 0; j < N(old); j++) ok &= !meets(moves[i].to, moves[i].to + moves[i].n, old[j].lo, old[j].hi);
    check("the user's data moves only to flash that held none before", ok);
    for (ok = 1, i = 0; i < N(moves); i++) {
        ok &= !(moves[i].to & 0xFFFu) && !meets(moves[i].to, moves[i].to + moves[i].n, FM_WAVES, FM_PKG_END) &&
              FL_STORE_OK(moves[i].to, moves[i].n);
        for (j = 0; j < i; j++) ok &= !meets(moves[i].to, moves[i].to + moves[i].n, moves[j].to, moves[j].to + moves[j].n);
    }
    check("... each its own sectors, off the shipped wavetables, inside the store", ok);
    for (ok = 1, at = 0; at < FM_SIZE; at += 0x1000u) {
        int may = (at >= FM_WAVES && at < 0xE8000u) || (at >= 0xEA000u && at < FM_OTA) || (at >= FM_UNIT && at < FM_KEY);
        ok &= FL_STORE_OK(at, 0x1000u) == may && FL_OTA_OK(at, 0x1000u) == (at >= FM_OTA && at < FM_UNIT);
    }
    check("the store and the staging: never the program, modules, M-VAVE's unit data or key", ok);
    check("... nor past an area's end, nor wrapped around",
          !FL_STORE_OK(FMV_UNIT - 0x1000u, 0x1001u) && !FL_STORE_OK(FM_SETTINGS, 0x2001u) && !FL_STORE_OK(FM_UNIT, 0x2001u) && !FL_STORE_OK(FM_WAVES, 0xFFFFFFFFu));
    for (ok = 1, at = 0; at < FM_SIZE; at += 0x1000u) {   /* V16: VM 0xBA000, SEQ64 0xDA000, BTIF 0xEC000 (one sector) */
        if (at >= 0xBA000u && at < 0xED000u && (at < 0xE8000u || at >= 0xEA000u)) ok &= FL_LEAVE(at);
        if (at < FM_WAVES || at >= FM_OTA || at == 0xE8000u || at == 0xE9000u) ok &= !FL_LEAVE(at);
    }
    for (ok = 1, i = 0; i < FM_LOOP_N; i++) {
        uint32_t s = FM_LOOP_SEC(i);
        ok &= FL_IN(s, 0x1000u, FM_LOOPS, FM_LOOPS_END) && !meets(s, s + 0x1000u, FMV_UNIT, FMV_UNIT_END) &&
              !meets(s, s + 0x1000u, FM_LOOPS, FM_LOOPS + 0x8000u) && (!i || s > FM_LOOP_SEC(i - 1u));
    }
    check("the looper's sectors: inside LOOPS, off the projects and M-VAVE's unit data", ok);
    check("back to V16: all it keeps its data in is blanked, but the unit's own; the staged loader stays", ok);
    printf("%s\n", bad ? "FLASH MAP TEST FAILED" : "flash map test passed");
    return bad != 0;
}
