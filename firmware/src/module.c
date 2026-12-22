/* SPDX-License-Identifier: GPL-3.0-only */
/* The base's side of engine and effect modules (FELUCCA_MODULES=1; off by default). docs/modules.md.
 * mod_boot finds the modules in flash once, at start-up, checks each and puts it into ENGINES[] / mod_fx[]. Nothing here
 * writes the flash. Included by engines.c. */
#include "module.h"
#if !TUGBOAT_SYNTH
#error "FELUCCA_MODULES needs TUGBOAT_SYNTH"
#endif
#ifndef MOD_FLASH
#error "MOD_FLASH(off): a readable pointer to flash offset off (felucca.c; the tests have their own)"
#endif
#ifndef MOD_ADDR                 /* the CPU address of a pointer, and back (tests: a simulated flash) */
#define MOD_ADDR(p) ((uint32_t)(uintptr_t)(p))
#define MOD_PTR(a) ((const void *)(uintptr_t)(a))
#endif
#define MOD_FIRST (FM_MODULES + 0x1000u)   /* the first sector: left alone (the package has its mark there) */
#define MOD_RAM_LEN 0x5000u      /* for modules that run from RAM */
#define MOD_INS_RAM 512u         /* an insert's state: ins_t.line (fx.c) */
#define MOD_LIST_N 16u
enum { MOD_OK, MOD_ENONE, MOD_EHEAD, MOD_ESTATE, MOD_ESIZE, MOD_ECRC, MOD_EABI, MOD_EKIND, MOD_EID, MOD_ELINK, MOD_ERAM,
       MOD_EDESC, MOD_ECRASH };  /* mod_list[].rc, also what the editor will show */

static uint8_t mod_ram[MOD_RAM_LEN] __attribute__((section(".modram"), aligned(8)));
static uint32_t mod_ram_used;
static uint32_t mod_code_hi;     /* the end of the last module that runs in place (CPU address), 0: none */
static struct { uint32_t off, size; uint8_t rc, kind, id; char name[12]; } mod_list[MOD_LIST_N];
static uint32_t mod_n;
static const mod_engine_t *mod_eng[NENGINES - ENGI_MOD];
static const mod_fx_t *mod_fx[MOD_FX_N];

static void *mod_arena(const track_t *t) { return eng_arena_of(t, t->engine); }
const mod_host_t mod_host __attribute__((section(".modhost"), used)) = {
    MOD_ABI, sizeof(mod_host_t), SINE, TANH_Q15, SVF_G, PITCH_OCT, LEVEL_Q12, LFO_INC, ENV_LIN, ENV_EXP, DECAY_K, mod_arena,
};

static uint32_t mod_crc(const uint8_t *p, uint32_t n)       /* zlib's CRC-32 */
{
    static const uint32_t T[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
        0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu,
    };
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *p++;
        c = (c >> 4) ^ T[c & 15u];
        c = (c >> 4) ^ T[c & 15u];
    }
    return ~c;
}

static int mod_in(uint32_t a, uint32_t n, uint32_t lo, uint32_t hi) { return a >= lo && a <= hi && n <= hi - a; }

/* the head at page p of flash offset off: MOD_OK, or why there is no module that can start. room: bytes to the area's end */
static int mod_check(const uint8_t *p, uint32_t off, uint32_t room, mod_hdr_t *h)
{
    uint32_t ram = MOD_ADDR(mod_ram);
    if (room < MOD_HEAD)
        return MOD_ENONE;
    memcpy(h, p, sizeof *h);
    if (h->magic != MOD_MAGIC)
        return MOD_ENONE;
    if (h->hcrc != mod_crc(p, __builtin_offsetof(mod_hdr_t, hcrc)))
        return MOD_EHEAD;
    if (h->size <= MOD_HEAD || (h->size & 3u) || h->size > room || h->nrel * 2u > h->size - MOD_HEAD || h->name[11])
        return MOD_ESIZE;
    if (h->state != MOD_ST_ON)
        return MOD_ESTATE;
    if (h->crc != mod_crc(p + MOD_HEAD, h->size - MOD_HEAD))
        return MOD_ECRC;
    if (h->abi != MOD_ABI || h->layout != MOD_LAYOUT || h->need > sizeof(mod_host_t))
        return MOD_EABI;
    if (h->kind != MODK_ENGINE && h->kind != MODK_INSERT)
        return MOD_EKIND;
    if (h->kind == MODK_ENGINE ? h->id < ENGI_MOD || h->id >= NENGINES : h->id < MOD_FX_FIRST || h->id >= MOD_FX_FIRST + MOD_FX_N)
        return MOD_EID;
    if (h->ram > (h->kind == MODK_ENGINE ? sizeof(eng_arena_t) : MOD_INS_RAM))
        return MOD_ERAM;
    if (h->link != MOD_ADDR(MOD_FLASH(off)) &&
        ((h->link & 7u) || !mod_in(h->link, h->size, ram + mod_ram_used, ram + MOD_RAM_LEN)))
        return MOD_ELINK;
    if ((h->desc & 3u) || !mod_in(h->desc, h->kind == MODK_ENGINE ? sizeof(mod_engine_t) : sizeof(mod_fx_t),
                                  h->link + MOD_HEAD, h->link + h->size))
        return MOD_EDESC;
    return MOD_OK;
}

/* every pointer of a description inside the module [lo, hi): a module built wrong is refused here, not at its first note */
static uint32_t mod_lo, mod_hi;
static int mod_data(const void *p, uint32_t n) { return mod_in(MOD_ADDR(p), n, mod_lo, mod_hi); }
static int mod_code(const void *p) { return !(MOD_ADDR(p) & 1u) && mod_data(p, 2u); }
static int mod_text(const char *s, uint32_t max)            /* a 0-terminated string of at most max characters */
{
    uint32_t i;
    for (i = 0; i <= max && mod_data(s + i, 1u); i++)
        if (!s[i])
            return 1;
    return 0;
}
static int mod_param_ok(const param_desc_t *d)
{
    int32_t k;
    if (!mod_text(d->label, 7u) || d->fmt > F_SPLIT || d->min > d->max || d->def < d->min || d->def > d->max ||
        (d->unit && !mod_text(d->unit, 7u)))
        return 0;
    if (d->fmt == F_ENUM && !d->names)
        return 0;
    if (d->fmt == F_ENUM)
        for (k = 0; k <= d->max; k++)
            if (d->min < 0 || !mod_data(&d->names[k], sizeof d->names[k]) || !mod_text(d->names[k], 15u))
                return 0;
    return !d->names || d->fmt == F_ENUM;                   /* (names over an F_INT's range: not in ABI 0) */
}
static int mod_ui_ok(const mod_ui_t *u, uint32_t np)
{
    uint32_t i;
    if (!u)
        return 1;
    if (!mod_data(u, sizeof *u) || !u->npages || u->npages > 8u || !mod_data(u->page, u->npages * sizeof *u->page))
        return 0;
    for (i = 0; i < u->npages; i++) {
        const mod_page_t *g = &u->page[i];
        if (!mod_text(g->title, 8u) || !g->widget || g->widget >= MODW_N || g->keys >= MODKEY_N || !g->n ||
            g->first >= np || g->n > np - g->first || (g->widget == MODW_WAVE ? !mod_data(g->data, g->n * 64u) : g->data != 0))
            return 0;
    }
    return 1;
}
static int mod_engine_ok(const mod_engine_t *d)
{
    const engine_t *e = d->eng;
    uint32_t i, k;
    if (!mod_data(e, sizeof *e) || !mod_text(e->name, 8u) || !mod_text(e->page_title[0], 8u) || !mod_text(e->page_title[1], 8u))
        return 0;
    for (i = 0; i < 8u; i++)
        if (!mod_param_ok(&e->edit[i]))
            return 0;
    if (!e->npresets || !mod_data(e->presets, e->npresets * sizeof(preset_t)) || (d->trim && !mod_data(d->trim, e->npresets)))
        return 0;
    for (k = 0; k < e->npresets; k++) {
        if (!mod_text(e->presets[k].name, 12u))
            return 0;
        for (i = 0; i < 8u; i++)
            if (e->presets[k].e[i] < e->edit[i].min || e->presets[k].e[i] > e->edit[i].max)
                return 0;
    }
    for (i = 0; i < 4u; i++)
        if (e->macro[i] >= P_COUNT)
            return 0;
    return mod_code(e->note_on) && mod_code(e->render) && e->poly <= NVOICE && e->fil_page <= 1 && e->fil_page >= -1 &&
           (!e->amp || mod_code(e->amp)) && (!e->desc || mod_code(e->desc)) && (!e->block || mod_code(e->block)) &&
           (!e->done || mod_code(e->done)) && (!e->ownenv || e->done) && (!d->spread || mod_code(d->spread)) &&
           d->keep < 256u && mod_ui_ok(d->ui, 8u);
}
static int mod_fx_ok(const mod_fx_t *d)
{
    uint32_t i;
    for (i = 0; i < 3u; i++)
        if (!mod_param_ok(&d->p[i]) || d->p[i].min || d->p[i].max != 127)   /* (stored as TP's: 0..127) */
            return 0;
    return mod_text(d->name, 5u) && mod_code(d->run) && mod_ui_ok(d->ui, 3u);
}

/* checked: into the tables. d in [lo, hi) */
static int mod_register(uint32_t kind, uint32_t id, const void *d, uint32_t lo, uint32_t hi)
{
    mod_lo = lo, mod_hi = hi;
    if (kind == MODK_ENGINE) {
        const mod_engine_t *m = d;
        if (mod_eng[id - ENGI_MOD])
            return MOD_EID;                                 /* (two with one number: the first stays) */
        if (!mod_engine_ok(m))
            return MOD_EDESC;
        mod_eng[id - ENGI_MOD] = m;
        ENGINES[id] = m->eng;
    } else {
        if (mod_fx[id - MOD_FX_FIRST])
            return MOD_EID;
        if (!mod_fx_ok(d))
            return MOD_EDESC;
        mod_fx[id - MOD_FX_FIRST] = d;
    }
    return MOD_OK;
}

/* once at start-up, before a sound is loaded and before the second core starts. skip: the last start failed (the boot
 * guard): no module runs this time. pc, rets: where the last crash since power-on was (0: none): that module stays out */
static void mod_boot(int skip, uint32_t pc, uint32_t rets)
{
    uint32_t off = MOD_FIRST;
    while (off < FM_MODULES_END) {
        const uint8_t *p = MOD_FLASH(off);
        mod_hdr_t h;
        int rc = mod_check(p, off, FM_MODULES_END - off, &h);
        uint32_t step = rc == MOD_ENONE || rc == MOD_EHEAD || rc == MOD_ESIZE ? MOD_PAGE : (h.size + MOD_PAGE - 1u) & ~(MOD_PAGE - 1u);
        if (rc == MOD_OK && (skip || mod_in(pc, 1u, h.link, h.link + h.size) || mod_in(rets, 1u, h.link, h.link + h.size)))
            rc = MOD_ECRASH;
        if (rc == MOD_OK) {
            if (h.link != MOD_ADDR(p)) {                    /* it runs from RAM */
                uint32_t at = h.link - MOD_ADDR(mod_ram);
                memcpy(mod_ram + at, p, h.size);
                rc = mod_register(h.kind, h.id, MOD_PTR(h.desc), h.link, h.link + h.size);
                if (rc == MOD_OK)
                    mod_ram_used = (at + h.size + 7u) & ~7u;
            } else {
                rc = mod_register(h.kind, h.id, MOD_PTR(h.desc), h.link, h.link + h.size);
                if (rc == MOD_OK)
                    mod_code_hi = h.link + h.size;
            }
        }
        if (rc != MOD_ENONE && mod_n < MOD_LIST_N) {
            mod_list[mod_n].off = off, mod_list[mod_n].size = h.size, mod_list[mod_n].rc = (uint8_t)rc;
            mod_list[mod_n].kind = h.kind, mod_list[mod_n].id = h.id;
            memcpy(mod_list[mod_n].name, h.name, 11u);
            mod_n++;
        }
        off += step;
    }
}

/* the module behind engine e; 0: a built-in one, or a number without its module */
static const mod_engine_t *mod_of(const engine_t *e)
{
    uint32_t i;
    for (i = 0; i < NENGINES - ENGI_MOD; i++)
        if (mod_eng[i] && mod_eng[i]->eng == e)
            return mod_eng[i];
    return 0;
}
static int mod_two_cores(const engine_t *e)
{
    const mod_engine_t *m = mod_of(e);
    return m && (m->flags & MODF_TWO_CORES);
}
/* the insert of P_ITYPE's value ty, 0: none */
static const mod_fx_t *mod_insert(int32_t ty)
{
    return ty >= (int32_t)MOD_FX_FIRST && ty < (int32_t)(MOD_FX_FIRST + MOD_FX_N) ? mod_fx[ty - (int32_t)MOD_FX_FIRST] : 0;
}
