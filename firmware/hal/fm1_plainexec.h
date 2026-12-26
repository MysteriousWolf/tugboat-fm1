/* SPDX-License-Identifier: GPL-3.0-only */
/* Does the CPU run code from the plain (not encrypted) flash window? docs/modules.md, "The hardware experiment". Only
 * with FELUCCA_PLAINEXEC=1, a test build. Run on one FM-1 (2026-12-26): it does, 34 calls of 34 right.
 *
 * It writes no flash. `rts` is the halfword 0x0080, and the wavetables hold that value by chance some 30 times. A call
 * to such a place comes back at once with r0 as it was, if the CPU fetches the bytes that a data read shows. If it
 * fetches them decrypted instead, it runs one or a few wrong instructions and most likely ends in the crash report
 * (the PC limit stops just after the halfword). After fm1_guard.h, fm1_flash.h, fm1_time.h. */
#pragma once
typedef uint32_t (*fm1_px_fn)(uint32_t);
typedef struct { uint32_t found, called, wrong, cold, warm; } fm1_px_t;   /* cold, warm: 24 MHz ticks of 1 and of 1000 calls */

static void fm1_px_window(uint32_t hi)
{
    fm1__dbg_unlock();
    FM1_PC_LIMIT0_H = hi;
    fm1__dbg_lock();
}

/* up to max places in flash [lo, hi), lowest first */
static void fm1_plainexec(uint32_t lo, uint32_t hi, uint32_t max, fm1_px_t *r)
{
    uint32_t off, i, t0, x = 0x5AA51234u;
    memset(r, 0, sizeof *r);
    for (off = lo; off + 2u <= hi; off += 2u) {
        const volatile uint16_t *p = (const volatile uint16_t *)FL_XIP(off);
        fm1_px_fn f = (fm1_px_fn)(uintptr_t)FL_XIP(off);
        uint32_t fl;
        if (*p != 0x0080u)
            continue;
        r->found++;
        if (r->called >= max)
            continue;
        fl = irq_save();
        fm1_px_window(FL_XIP(off) + 1u);
        t0 = fm1_ticks();
        r->wrong += f(x) != x;
        if (!r->called)
            r->cold = fm1_ticks() - t0;
        t0 = fm1_ticks();
        for (i = 0; i < 1000u && !r->called; i++)
            r->wrong += f(x + i) != x + i;
        if (!r->called)
            r->warm = fm1_ticks() - t0;
        r->called++;
        x = x * 1664525u + 1013904223u;
        fm1_guard_enable(FM1_GUARD_PC);
        irq_restore(fl);
    }
}
