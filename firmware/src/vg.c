/* SPDX-License-Identifier: GPL-3.0-only */
/* Vector graphics (26.1): filled shapes from tools/gen_logo.py (the format: there) drawn into the canvas (gfx.c
 * cv_px, rows shifted by cv_oy), anti-aliased: 4 rows and 16 columns of coverage per pixel, the nonzero rule.
 * Each shape is one colour; lines and quadratic curves (8 steps). Nothing is kept between rows: the shapes are
 * walked again for each pixel row, so it needs no RAM beyond a row (the boot logo: once; the visualiser: a frame).
 *
 *   vg_draw(data, m)    (vg_draw_n: its first n shapes)
 *                       m: x' = (m[0] x + m[1] y) >> 16 + m[4], y' = (m[2] x + m[3] y) >> 16 + m[5]
 *                       (data units to 1/16 pixel: scale and rotate, then move) */

#define VG_MAXX 64u                                     /* crossings of a sub-row (more: the rest dropped) */

static uint16_t vg_acc[240];                            /* the coverage of the row, 0..64 a pixel */

typedef struct {
    int32_t xs[4][VG_MAXX];                             /* crossings per sub-row: x << 1 | (1: upward) */
    uint8_t n[4];
    int32_t y0;                                         /* the row's top, 1/16 pixel */
} vg_row_t;

static void vg_edge(vg_row_t *r, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    uint32_t s;
    int32_t lo = y0 < y1 ? y0 : y1, hi = y0 < y1 ? y1 : y0;
    if (hi <= r->y0 || lo >= r->y0 + 16 || y0 == y1)
        return;
    for (s = 0; s < 4u; s++) {                          /* sub-rows at 2, 6, 10, 14 / 16 */
        int32_t sy = r->y0 + 2 + (int32_t)s * 4;
        if (sy >= lo && sy < hi && r->n[s] < VG_MAXX) {
            int32_t x = x0 + (int32_t)(((int64_t)(sy - y0) * (x1 - x0)) / (y1 - y0));
            r->xs[s][r->n[s]++] = (x << 1) | (y1 < y0);
        }
    }
}

/* one contour's edges at this row; p points at its first point; returns the byte after it */
static const uint8_t *vg_contour(vg_row_t *r, const uint8_t *p, const int32_t *m, int32_t *bb)
{
    uint32_t n = *p++, k;
    int32_t x = (int16_t)(p[0] | p[1] << 8), y = (int16_t)(p[2] | p[3] << 8);
    int32_t fx = 0, fy = 0, px = 0, py = 0, cx = 0, cy = 0, ctl = 0, flags = 0;
    p += 4;
    for (k = 0; k <= n; k++) {
        int32_t tx, ty, on = 1;
        if (k && k < n) {
            if (!((k - 1u) & 7u))
                flags = *p++;
            on = !((flags >> ((k - 1u) & 7u)) & 1);
            x += (int8_t)p[0], y += (int8_t)p[1];
            p += 2;
        }
        if (k == n)
            tx = fx, ty = fy;                           /* (back to the first point) */
        else {
            tx = (int32_t)(((int64_t)m[0] * x + (int64_t)m[1] * y) >> 16) + m[4];
            ty = (int32_t)(((int64_t)m[2] * x + (int64_t)m[3] * y) >> 16) + m[5];
            if (bb) {
                if (tx < bb[0]) bb[0] = tx;
                if (tx > bb[2]) bb[2] = tx;
                if (ty < bb[1]) bb[1] = ty;
                if (ty > bb[3]) bb[3] = ty;
            }
        }
        if (!k) {
            fx = px = tx, fy = py = ty;
            continue;
        }
        if (!on) {
            cx = tx, cy = ty, ctl = 1;
            continue;
        }
        if (ctl) {                                      /* a quadratic: 8 lines (t = i / 8) */
            int32_t i, ax = px, ay = py;
            for (i = 1; i <= 8; i++) {
                int32_t u = 8 - i;
                int32_t bx = (u * u * px + 2 * u * i * cx + i * i * tx) >> 6;
                int32_t by = (u * u * py + 2 * u * i * cy + i * i * ty) >> 6;
                if (r)
                    vg_edge(r, ax, ay, bx, by);
                ax = bx, ay = by;
            }
            ctl = 0;
        } else if (r) {
            vg_edge(r, px, py, tx, ty);
        }
        px = tx, py = ty;
    }
    return p;
}

static void vg_draw_n(const uint8_t *d, const int32_t *m, uint32_t ns)
{
    if (ns > *d)
        ns = *d;
    d++;
    while (ns--) {
        uint32_t col = (uint32_t)d[0] | (uint32_t)d[1] << 8, nc = d[2], k, s;
        const uint8_t *c0 = d + 3, *p = c0;
        int32_t bb[4] = {0x7FFFFFFF, 0x7FFFFFFF, -0x7FFFFFFF, -0x7FFFFFFF}, y, ya, yb, xa, xb;
        vg_row_t r;
        for (k = 0; k < nc; k++)                        /* the bounds (and where the next shape starts) */
            p = vg_contour(0, p, m, bb);
        d = p;
        ya = bb[1] >> 4, yb = (bb[3] + 15) >> 4;
        if (ya < -cv_oy) ya = -cv_oy;
        if (yb > (int32_t)cv_h - cv_oy) yb = (int32_t)cv_h - cv_oy;
        xa = bb[0] >> 4, xb = (bb[2] + 15) >> 4;
        if (xa < 0) xa = 0;
        if (xb > (int32_t)cv_w) xb = (int32_t)cv_w;
        if (xa >= xb)
            continue;
        for (y = ya; y < yb; y++) {
            uint16_t *row = cv_px + (uint32_t)(y + cv_oy) * cv_w;
            int32_t x;
            r.n[0] = r.n[1] = r.n[2] = r.n[3] = 0;
            r.y0 = y * 16;
            for (p = c0, k = 0; k < nc; k++)
                p = vg_contour(&r, p, m, 0);
            for (x = xa; x < xb; x++)
                vg_acc[x] = 0;
            for (s = 0; s < 4u; s++) {
                int32_t *xs = r.xs[s], a, b, w = 0;
                for (a = 1; a < (int32_t)r.n[s]; a++)   /* (a few: insertion sort) */
                    for (b = a; b > 0 && xs[b - 1] > xs[b]; b--) {
                        int32_t t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t;
                    }
                for (a = 0; a + 1 < (int32_t)r.n[s]; a++) {
                    int32_t x0, x1, p0, p1;
                    w += (xs[a] & 1) ? 1 : -1;
                    if (!w)
                        continue;
                    x0 = xs[a] >> 1, x1 = xs[a + 1] >> 1;   /* inside from x0 to x1 (1/16 pixel) */
                    if (x0 < xa * 16) x0 = xa * 16;
                    if (x1 > xb * 16) x1 = xb * 16;
                    if (x0 >= x1)
                        continue;
                    p0 = x0 >> 4, p1 = x1 >> 4;
                    if (p0 == p1) {
                        vg_acc[p0] += (uint16_t)(x1 - x0);
                    } else {
                        vg_acc[p0] += (uint16_t)(16 - (x0 & 15));
                        for (x = p0 + 1; x < p1; x++)
                            vg_acc[x] += 16;
                        if (p1 < (int32_t)cv_w)
                            vg_acc[p1] += (uint16_t)(x1 & 15);
                    }
                }
            }
            for (x = xa; x < xb; x++) {
                uint32_t a = vg_acc[x], dst, rr, gg, bl;
                if (!a)
                    continue;
                if (a >= 64u) {
                    row[x] = swap16(col);
                    continue;
                }
                dst = swap16(row[x]);                   /* (the canvas holds the LCD's byte order) */
                rr = ((dst >> 11) * (64u - a) + (col >> 11) * a) >> 6;
                gg = (((dst >> 5) & 63u) * (64u - a) + ((col >> 5) & 63u) * a) >> 6;
                bl = ((dst & 31u) * (64u - a) + (col & 31u) * a) >> 6;
                row[x] = swap16((rr << 11) | (gg << 5) | bl);
            }
        }
    }
}

static void vg_draw(const uint8_t *d, const int32_t *m) { vg_draw_n(d, m, 255u); }

#include "vg_logo.h"
static const int16_t VG_MARK_BOX[4] = VG_MARK_VB, VG_WORD_BOX[4] = VG_WORD_VB;

/* a transform: data units (SVG unit / 4) to 1/16 pixel, scaled by s (Q16: pixels per SVG unit), turned by
 * (sn, cs) (Q15), the data point (ox, oy) to the pixel (x, y) in 1/16 pixel */
static void vg_xform(int32_t *m, int32_t s, int32_t sn, int32_t cs, int32_t ox, int32_t oy, int32_t x, int32_t y)
{
    int32_t k = s * 4;                                  /* (x 16 / 4: data units to 1/16 pixel, Q16) */
    m[0] = (int32_t)(((int64_t)k * cs) >> 15), m[1] = -(int32_t)(((int64_t)k * sn) >> 15);
    m[2] = (int32_t)(((int64_t)k * sn) >> 15), m[3] = (int32_t)(((int64_t)k * cs) >> 15);
    m[4] = x - (int32_t)(((int64_t)m[0] * ox + (int64_t)m[1] * oy) >> 16);
    m[5] = y - (int32_t)(((int64_t)m[2] * ox + (int64_t)m[3] * oy) >> 16);
}

/* the mark (px: its size) or the wordmark (px: its width), its view box's corner at the pixel (x, y), turned by
 * (sn, cs) (Q15) about that corner */
static void vg_place(const uint8_t *d, const int16_t *vb, int32_t x, int32_t y, int32_t px, int32_t sn, int32_t cs)
{
    int32_t m[6];
    vg_xform(m, (int32_t)(((int64_t)px << 18) / vb[2]), sn, cs, vb[0], vb[1], x * 16, y * 16);
    vg_draw(d, m);
}
