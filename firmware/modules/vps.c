/* SPDX-License-Identifier: GPL-3.0-only */
/* VPS: vector phaseshaping, the built-in engine once more */
/* The proof: eng_vps.c unchanged, as a module. A number of its own (23) while VPS is also built in (17). */
#include "module_sdk.h"
#include "eng_vps.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_17;
_Static_assert(sizeof TRIM == NELEM(VPS_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_vps = {&ENG_VPS, MODF_TWO_CORES, 0, vps_spread, TRIM, 0};
MODULE(MODK_ENGINE, 23, 0, 1, "VPS", mod_desc_vps)
