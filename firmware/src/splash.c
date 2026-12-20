/* SPDX-License-Identifier: GPL-3.0-only */
/* The boot screen: the Tugboat logo (26.1: vectors, tools/gen_logo.py -> vg_logo.h, drawn by vg.c), the version,
 * where it comes from. */
static void sloop_logo_draw(uint32_t y0)
{
    static const int16_t MK[3] = VG_SPLASH_MARK, WD[3] = VG_SPLASH_WORD;
    uint32_t r0;
    for (r0 = 0; r0 < VG_SPLASH_H; r0 += 120u) {
        uint32_t rows = VG_SPLASH_H - r0 > 120u ? 120u : VG_SPLASH_H - r0;
        cv_begin(240, rows, C_BLACK);
        cv_oy = -(int32_t)r0;
        vg_place(VG_MARK, VG_MARK_BOX, MK[0], MK[1], MK[2], 0, 32768);
        vg_place(VG_WORD, VG_WORD_BOX, WD[0], WD[1], WD[2], 0, 32768);
        cv_oy = 0;
        cv_blit(0, y0 + r0);
    }
}

/* the boot screen: the logo, the version, where it comes from */
static void sloop_splash(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    sloop_logo_draw(10);
    const char *v = FELUCCA_VERSION;
    if (v[0] == 'T' && v[1] == 'U' && v[7] == ' ')
        v += 8;                                         /* "TUGBOAT 26.1" -> "26.1" under the wordmark */
    cv_begin(240, 36, C_BLACK);
    cv_text(120 - text_w(&FONT_S, v) / 2, 0, &FONT_S, v, RGB(196, 196, 204));
    cv_text(120 - text_w(&FONT_S, "based on felucca") / 2, 18, &FONT_S, "based on felucca", RGB(96, 96, 104));
    cv_blit(0, 202);
}
