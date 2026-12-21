/* SPDX-License-Identifier: GPL-3.0-only */
/* The boot screen: the Tugboat logo (26.1: vectors, tools/gen_logo.py -> vg_logo.h, drawn by vg.c) and the version.
 * The sea under the boat is a wavetable: it scrolls and goes once through sine, triangle, saw
 * and square, back to the sine, and the boat rides on it. The web pages draw the same (assets/brand/sea.js). */
#define SPL_MS 1600u                                    /* once through the wavetable */
#define SPL_ROWS 124u                                   /* the boat and the sea (one canvas); the wordmark below */
#define SPL_WAVE 2386u                                  /* phase per column x 100 (1024 a turn): a wave is 43 pixels */

/* the frames: harmonics 1..8, Q12, softened at the top (sigma factors) so the edges do not ring */
static const int16_t SPL_WT[4][8] = {
    {4096, 0, 0, 0, 0, 0, 0, 0},                        /* sine */
    {3320, 0, -369, 0, 133, 0, -68, 0},                 /* triangle */
    {2555, 1200, 719, 458, 294, 180, 98, 40},           /* saw */
    {5110, 0, 1437, 0, 587, 0, 197, 0},                 /* square */
};

/* the sea's height at the phase a (1024 a turn), pos 0..1023: where in the table; Q12, up is positive */
static int32_t spl_wave(uint32_t a, uint32_t pos)
{
    const int16_t *f0 = SPL_WT[(pos >> 8) & 3u], *f1 = SPL_WT[((pos >> 8) + 1u) & 3u];
    int32_t k = (int32_t)(pos & 255u), h, s = 0;
    for (h = 0; h < 8; h++) {
        int32_t c = f0[h] + (((f1[h] - f0[h]) * k) >> 8);
        s += (c * SINE[(a * (uint32_t)(h + 1)) & 1023u]) >> 15;
    }
    return s;
}

/* column x from y0 to y1 (1/256 pixel), its ends anti-aliased */
static void spl_col(int32_t x, int32_t y0, int32_t y1, uint16_t c)
{
    int32_t y;
    for (y = y0 >> 8; y <= (y1 >> 8) && y < (int32_t)cv_h; y++) {
        int32_t a = y0 > y * 256 ? y0 : y * 256, b = y1 < y * 256 + 256 ? y1 : y * 256 + 256;
        uint16_t *p;
        if (y < 0 || b <= a)
            continue;
        p = cv_px + (uint32_t)y * cv_w + (uint32_t)x;
        *p = swap16(mix565(swap16(*p), c, b - a));
    }
}

/* the boat on the sea, t of SPL_MS (0: the logo as it is printed: a sine) */
static void sloop_logo_draw(uint32_t y0, uint32_t t)
{
    static const int16_t MK[3] = VG_SPLASH_MARK;
    uint32_t pos = t * 1023u / SPL_MS, ph = 721u + t * 1024u / 1100u;
    int32_t x, ys[242], m[6], amp = 10 * MK[2] * 256 / 240, sea = (MK[1] * 240 + 190 * MK[2]) * 256 / 240;
    int32_t th = 11 * MK[2] * 128 / 240, gap = 6 * 256;
    uint32_t mid = ph + 121u * SPL_WAVE / 100u;         /* the boat floats on the wave's fundamental: heave and pitch */
    int32_t fade = t < 200u ? (int32_t)t : 200, up = (SINE[mid & 1023u] * fade / 200) >> 7;
    int32_t tilt = -(SINE[(mid + 256u) & 1023u] * 9 * fade / 200) >> 15;
    for (x = 0; x < 242; x++)
        ys[x] = sea - ((spl_wave(ph + (uint32_t)x * SPL_WAVE / 100u, pos) * amp) >> 12);
    cv_begin(240, SPL_ROWS, C_BLACK);
    vg_xform(m, (MK[2] << 16) / 240, SINE[(uint32_t)tilt & 1023u], SINE[((uint32_t)tilt + 256u) & 1023u],
             120 * 4, 176 * 4, (MK[0] + MK[2] / 2) * 16, (MK[1] * 240 + 176 * MK[2]) / 15 - up / 6);
    vg_draw_n(VG_MARK, m, VG_MARK_BOAT);
    for (x = 0; x < 240; x++) {                         /* under water nothing shows; then the wave */
        int32_t lo = ys[x], hi = ys[x], e = x < 120 ? x : 239 - x, k;
        for (k = 1; k < 3; k++) {
            if (ys[x + k] < lo) lo = ys[x + k];
            if (ys[x + k] > hi) hi = ys[x + k];
        }
        spl_col(x, lo - th - gap, (int32_t)SPL_ROWS * 256, C_BLACK);
        spl_col(x, lo - th, hi + th, e < 48 ? mix565(C_BLACK, RGB(40, 124, 255), e * 256 / 48) : RGB(40, 124, 255));
    }
    cv_blit(0, y0);
}

/* the boot screen: the logo, the version */
static void sloop_splash(void)
{
    static const int16_t WD[3] = VG_SPLASH_WORD;
    const char *v = FELUCCA_VERSION;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    sloop_logo_draw(6, 0);
    if (v[0] == 'T' && v[1] == 'U' && v[7] == ' ')
        v += 8;                                         /* "TUGBOAT 26.1" -> "26.1" under the wordmark */
    cv_begin(240, 106, C_BLACK);                        /* rows 134 .. 239 */
    vg_place(VG_WORD, VG_WORD_BOX, WD[0], WD[1] - 128, WD[2], 0, 32768);
    cv_text(120 - text_w(&FONT_S, v) / 2, 72, &FONT_S, v, RGB(196, 196, 204));
    cv_blit(0, 134);
}
