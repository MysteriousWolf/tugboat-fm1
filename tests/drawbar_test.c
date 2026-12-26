/* SPDX-License-Identifier: GPL-3.0-only */
/* The organ's OWN bars (eng_drawbar.c DRW_OWN): every level holds and plays; the registrations sound as before; the
 * editor, a project, a user preset and a restart keep them; the knobs, the matrix and odd values never leave the range.
 *     cc -DTUGBOAT_SYNTH=1 -Ibuild/gen -Ifirmware/src -Ifirmware/hal -o /tmp/drawbar_test tests/drawbar_test.c -lm */
#include "editor_host.c"

static int fails;
static void check(int ok, const char *what) { printf("bars: %-90s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static uint32_t rs = 7;
static uint32_t rn(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (rs >> 8) % n; }
static void own(int16_t *p, const uint8_t *b)            /* as web/editor.html does */
{
    p[P_E0] = (int16_t)(1000 + b[7] + 9 * b[8]);
    p[P_E1] = (int16_t)(1000 + b[0] + 9 * b[1]);
    p[P_E2] = (int16_t)(1000 + b[2] + 9 * b[3]);
    p[P_E3] = (int16_t)(1000 + b[4] + 9 * b[5] + 81 * b[6]);
}
static void set(uint32_t id, int32_t v)                  /* the editor's SET */
{
    uint8_t f[8] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_SET, 0, (uint8_t)id, (uint8_t)((v + 8192) & 127), (uint8_t)((v + 8192) >> 7)};
    usb_sysex(f, 8);
}
static int same(const int16_t *p, const uint8_t *b)
{
    uint32_t k;
    for (k = 0; k < 9u; k++) if (drw_level(p, k) != b[k]) return 0;
    return 1;
}
int main(void)
{
    static project_t pr;
    uint8_t b[9];
    int16_t q[P_COUNT], w[4];
    uint32_t i, k, bad = 0;
    int32_t e;
    char v[12];
    const char *u;
    for (i = 0; i < G_COUNT; i++) song.g[i] = GP[i].def;
    nor_blank();
    persist_boot();
    set_engine_of(&trk[0], 7);
    audio_blocks(4);
    memcpy(q, trk[0].p, sizeof q);
    for (i = 0; i < 16u; i++)                             /* registrations and offsets as they were */
        for (e = -8; e <= 8; e++)
            for (k = 0; k < 9u; k++) {
                q[P_E0] = (int16_t)i, q[P_E1] = q[P_E2] = q[P_E3] = (int16_t)e;
                bad |= drw_level(q, k) != clamp(DRW_REG[i][k] - '0' + e, 0, 8);
            }
    check(!bad, "the 16 registrations with SUB, BODY, TOP: as before");
    for (bad = 0, i = 0; i < 3000u; i++) {
        for (k = 0; k < 9u; k++) b[k] = (uint8_t)rn(9);
        own(q, b);
        for (k = 0; k < 4u; k++) set(P_E0 + k, q[P_E0 + k]);
        bad |= !same(trk[0].p, b);
        for (k = 0; k < 4u; k++) param_format(&ENG_DRAWBAR.edit[k], trk[0].p[P_E0 + k], v, &u), bad |= strlen(v) > 5u;
    }
    check(!bad, "3000 settings of nine bars: set by the editor, played as set, shown");
    proj_capture(&pr);
    set(P_E0, 3), set(P_E1, 0), set(P_E2, 0), set(P_E3, 0);
    check(drw_level(trk[0].p, 0) == 8 && drw_level(trk[0].p, 1) == 3, "back to a registration");
    proj_apply(&pr, 1);
    check(same(trk[0].p, b), "a project keeps them");
    {
        up_rec_t r;
        memset(&r, 0, sizeof r);
        r.used = UP_USED, r.ver = UP_VER, r.engine = 7;
        up_rec_set(&r, trk[0].p);
        up_values(&r, q);
        check(same(q, b), "a user preset keeps them");
    }
    for (bad = 0, i = 0; i < 200000u; i++) {              /* knobs, the matrix and any value a file may hold */
        for (k = 0; k < 4u; k++) {
            const param_desc_t *d = &ENG_DRAWBAR.edit[k];
            int32_t x = desc_clamp(d, (int32_t)rn(65536) - 32768);
            x = desc_turn(d, x, (int32_t)rn(41) - 20);
            bad |= x != desc_clamp(d, x);
            w[k] = q[P_E0 + k] = (int16_t)x;
        }
        for (k = 0; k < 9u; k++) bad |= drw_level(q, k) < 0 || drw_level(q, k) > 8;
    }
    (void)w;
    check(!bad, "any value, any turn: a level is 0 to 8");
    for (k = 0; k < 9u; k++) b[k] = 4;
    own(q, b);
    q[P_E2] = (int16_t)desc_turn(&ENG_DRAWBAR.edit[2], q[P_E2], 3), b[2] = b[3] = 7;
    check(same(q, b), "BODY turned: 8' and 4' move together");
    q[P_E0] = (int16_t)desc_turn(&ENG_DRAWBAR.edit[0], q[P_E0], 1);
    check(q[P_E0] == 0, "REG turned: a registration again");
    check(desc_clamp(&ENG_ANALOG.edit[0], 1500) == ENG_ANALOG.edit[0].max && desc_clamp(&TP[P_LEVEL], 1500) == TP[P_LEVEL].max, "no other value takes them");
    printf("bars: %d failed\n", fails);
    return fails != 0;
}
