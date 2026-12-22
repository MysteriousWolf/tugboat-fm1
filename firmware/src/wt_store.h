/* SPDX-License-Identifier: GPL-3.0-only */
/* The wavetables in flash (hal/fm1_flash_map.h WAVES): 20 of 8 KiB, bare spectra, and their list, a storage object
 * (OBJ_WLIST, A / B). Shared by the firmware (eng_wave.c, editor.c) and the update loader (loader/ldr_core.c). */
#ifndef WT_STORE_H
#define WT_STORE_H
#include "../hal/fm1_flash_map.h"
#define WT_USER_MAGIC 0x42545746u                /* "FWTB" */
#define WT_USER_LEN FM_WAVE_SIZE                 /* 16 frames x 128 harmonics x (cos, sin), Q15 */
typedef struct {                                 /* a table's header as the editor sends it, and as the slots before
                                                  * this layout held it (the data 512 bytes on) */
    uint32_t magic;
    uint16_t version;                            /* 1 */
    uint8_t nf, nh;                              /* 16, 128 */
    char name[8];
    uint32_t data_len, crc, rsv2[2];             /* WT_USER_LEN, CRC-32 of the data */
} wt_user_hdr_t;
static inline int wt_user_hdr_ok(const wt_user_hdr_t *h)
{
    return h->magic == WT_USER_MAGIC && h->version == 1 && h->nf == 16 && h->nh == 128 && h->data_len == WT_USER_LEN;
}
enum { WT_ASIS, WT_USER, WT_GONE };              /* as shipped (USR1..USR4: empty), the user's, erased or half written */
typedef struct {
    char name[8];                                /* (WT_USER) */
    uint32_t crc;                                /* of the 8 KiB there; 0: not known */
    uint8_t state, rsv[3];
} wt_ent_t;
#define WT_LIST_MAGIC 0x3154534Cu                /* "LST1" */
typedef struct {
    uint32_t magic, n;
    wt_ent_t e[FM_WAVE_N];
    uint32_t app;                  /* CRC-32 of the first 32 bytes of the program the loader wrote last (ldr_move) */
    uint32_t unit;                 /* 1: UNIT holds the copy of FMV_UNIT (project.c unit_keep) */
} wt_list_t;
#endif
