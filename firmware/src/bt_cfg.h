/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
#pragma once
#include <stdint.h>
/* menu BLUETOOTH (bt.c), with this unit's address and its pairing: a tail of the settings object (project.c) */
#define BT_MAGIC 0x31495442u                    /* "BTI1" */
typedef struct {
    uint32_t magic;
    uint8_t on, have, addr[6], bond[26], rsv[2];   /* have: bit 0 the address, bit 1 the pairing (rand 8, ediv 2, key 16) */
    uint32_t crc;
} bt_cfg_t;
static bt_cfg_t bt_cfg;
enum { BT_OFF, BT_WAIT, BT_START, BT_VISIBLE, BT_PAIR, BT_READY }; /* bt_state(): WAIT: on, the radio not running; START: the
                                         * FM-1 restarts for it once nothing plays; PAIR: new devices too */
