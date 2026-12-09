/* Last Daydream V: graphics for the field and battle screens.
 * All of the art lives in this bank (gen_ldv_art.h) and is only read here, so other banks never
 * touch it directly (the cross-bank constant problem described in EXPANSION.md).
 *
 * VRAM plan (CGB): BG tiles 0..99 field metatiles, or 0..79 battle monsters + 120/121 backdrop;
 * UI font in VRAM1 (palette 7, loaded by arc_screen); sprites 0..33 party/cursor/spark.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "ldv/ldv_defs.h"
#include "ldv/ldv_gfx.h"
#include "ldv/gen_ldv_art.h"

static uint8_t row2[4];

/* ---------------------------------------------------------------- field */
void lg_field_load(uint8_t variant, uint8_t job) BANKED {
    set_bkg_data(0, LA_MT_TILES, la_mt);
    set_bkg_palette(0, 6, la_variant + (uint16_t)variant * 24);
    set_sprite_data(0, 24, la_spr + (uint16_t)job * 24 * 16);
    set_sprite_data(24, 2, la_spr + (uint16_t)LA_SPR_CURSOR * 16);
    set_sprite_palette(0, 1, la_spr_pal + (uint16_t)job * 4);
    set_sprite_palette(6, 2, la_spr_pal + 6 * 4);
}

/* one 16x16 map cell at BG tile (bx, by); the BG map wraps at 32 */
void lg_cell(uint8_t bx, uint8_t by, uint8_t mt) BANKED {
    uint8_t t = (uint8_t)(mt * 4), a = la_mt_pal[mt];
    bx &= 31;
    by &= 31;
    row2[0] = row2[1] = a;
    VBK_REG = 1;
    set_bkg_tiles(bx, by, 2, 1, row2);
    set_bkg_tiles(bx, (uint8_t)((by + 1) & 31), 2, 1, row2);
    VBK_REG = 0;
    row2[0] = t;
    row2[1] = (uint8_t)(t + 1);
    set_bkg_tiles(bx, by, 2, 1, row2);
    row2[0] = (uint8_t)(t + 2);
    row2[1] = (uint8_t)(t + 3);
    set_bkg_tiles(bx, (uint8_t)((by + 1) & 31), 2, 1, row2);
}

static void spr(uint8_t n, uint8_t tile, uint8_t prop, uint8_t x, uint8_t y) {
    uint8_t *o = (uint8_t *)shadow_OAM + ((uint16_t)n << 2);
    *o++ = y;
    *o++ = x;
    *o++ = tile;
    *o = prop;
}

/* 16x16 figure from 4 consecutive tiles at screen (x, y) using hardware sprites n..n+3; flip mirrors it */
static void fig(uint8_t n, uint8_t base, uint8_t pal, uint8_t flip, uint8_t x, uint8_t y) {
    uint8_t l = flip ? 1 : 0, p = (uint8_t)(pal | (flip ? S_FLIPX : 0));
    x = (uint8_t)(x + 8);
    y = (uint8_t)(y + 16);
    spr(n, (uint8_t)(base + l), p, x, y);
    spr((uint8_t)(n + 1), (uint8_t)(base + 1 - l), p, (uint8_t)(x + 8), y);
    spr((uint8_t)(n + 2), (uint8_t)(base + 2 + l), p, x, (uint8_t)(y + 8));
    spr((uint8_t)(n + 3), (uint8_t)(base + 3 - l), p, (uint8_t)(x + 8), (uint8_t)(y + 8));
}

/* the party leader on the field. dir: 0 down, 1 up, 2 right, 3 left */
void lg_leader(uint8_t x, uint8_t y, uint8_t dir, uint8_t frame) BANKED {
    uint8_t pose = dir == 0 ? 0 : dir == 1 ? 1 : 2;
    fig(0, (uint8_t)(pose * 8 + (frame ? 4 : 0)), 0, dir == 3, x, y);
}

void lg_leader_hide(void) BANKED {
    uint8_t k;
    for (k = 0; k < 4; k++) spr(k, 0, 0, 0, 0);
}

void lg_cursor(uint8_t x, uint8_t y) BANKED {
    if (!x) spr(36, 0, 0, 0, 0);
    else spr(36, 24, 6, (uint8_t)(x + 8), (uint8_t)(y + 16));
}

void lg_hide_all(void) BANKED {
    memset(shadow_OAM, 0, 160);
}

/* ---------------------------------------------------------------- battle */
static const uint16_t backdrops[7][4] = {
    {RGB(2, 6, 12), RGB(6, 14, 6), RGB(10, 20, 8), RGB(16, 26, 12)},   /* world: dusk over grass */
    {RGB(2, 2, 6), RGB(10, 8, 6), RGB(18, 14, 10), RGB(26, 22, 16)},   /* town */
    {RGB(1, 4, 2), RGB(2, 8, 4), RGB(6, 14, 6), RGB(10, 20, 8)},       /* forest */
    {RGB(1, 1, 2), RGB(4, 4, 5), RGB(8, 8, 10), RGB(14, 14, 16)},      /* cave */
    {RGB(4, 6, 12), RGB(12, 16, 24), RGB(20, 24, 30), RGB(28, 30, 31)}, /* ice */
    {RGB(3, 1, 4), RGB(8, 4, 8), RGB(14, 8, 12), RGB(20, 12, 16)},     /* castle */
    {RGB(0, 0, 0), RGB(6, 2, 8), RGB(14, 4, 14), RGB(28, 22, 6)},      /* the set: spotlight */
};
static const uint8_t slot_x[4] = {1, 6, 1, 6};
static const uint8_t slot_y[4] = {1, 1, 5, 5};
static uint8_t fx[4], fy[4], fw[4], fbase[4], fpal[4];
static uint16_t fcols[4][4];
static uint16_t white[4];
static uint8_t bd;
static uint8_t tilebuf[20];

static void fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t tile, uint8_t attr) {
    uint8_t j;
    memset(tilebuf, attr, 20);
    VBK_REG = 1;
    for (j = 0; j < h; j++) set_bkg_tiles(x, (uint8_t)(y + j), w, 1, tilebuf);
    VBK_REG = 0;
    memset(tilebuf, tile, 20);
    for (j = 0; j < h; j++) set_bkg_tiles(x, (uint8_t)(y + j), w, 1, tilebuf);
}

static const uint8_t backdrop_tiles[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                        /* 120: plain colour 0 */
    0xAA, 0, 0x55, 0, 0xAA, 0, 0x55, 0, 0xFF, 0, 0xFF, 0, 0xFF, 0xFF, 0xFF, 0xFF, /* 121: horizon -> ground */
};

/* figs[] by foe slot (0..20, bosses 16..20), pals[] the monster palette ids, jobs[] the party */
void lg_battle_load(const uint8_t *figs, const uint8_t *pals, uint8_t nfoe, uint8_t variant, const uint8_t *jobs) BANKED {
    uint8_t i, j, next = 0, y, x;
    uint8_t seen_fig[4], seen_base[4], nseen = 0;
    bd = variant > 6 ? 0 : variant;
    set_bkg_data(120, 2, backdrop_tiles);
    set_bkg_palette(0, 1, backdrops[bd]);
    fill(0, 0, 20, 8, 120, 0);
    fill(0, 8, 20, 1, 121, 0);
    fill(0, 9, 20, 1, 121, 0);
    for (i = 0; i < 4; i++) {
        set_sprite_data((uint8_t)(i * 8), 8, la_spr + ((uint16_t)jobs[i] * 24 + 16) * 16);   /* side pose, 2 frames */
        set_sprite_palette(i, 1, la_spr_pal + (uint16_t)jobs[i] * 4);
    }
    set_sprite_data(32, 2, la_spr + (uint16_t)LA_SPR_CURSOR * 16);
    set_sprite_palette(6, 2, la_spr_pal + 6 * 4);
    for (i = 0; i < nfoe; i++) {
        uint8_t f = figs[i], big = f >= 16, n = big ? 16 : 9, base = 0xFF;
        for (j = 0; j < nseen; j++)
            if (seen_fig[j] == f) base = seen_base[j];
        if (base == 0xFF) {
            base = next;
            if (big) set_bkg_data(base, 16, la_boss + (uint16_t)(f - 16) * 16 * 16);
            else set_bkg_data(base, 9, la_mon + (uint16_t)(f > 12 ? 0 : f) * 9 * 16);
            next = (uint8_t)(next + n);
            seen_fig[nseen] = f;
            seen_base[nseen++] = base;
        }
        fw[i] = big ? 4 : 3;
        fx[i] = big && i == 0 ? 1 : slot_x[i];
        fy[i] = big && i == 0 ? 1 : slot_y[i];
        if (big && nfoe > 1 && i == 0) { fx[i] = 1; fy[i] = 2; }
        fbase[i] = base;
        fpal[i] = (uint8_t)(1 + i);
        memcpy(fcols[i], la_mon_pal + (uint16_t)(pals[i] > 11 ? 0 : pals[i]) * 4, 8);
        fcols[i][0] = backdrops[bd][0];
        set_bkg_palette(fpal[i], 1, fcols[i]);
        /* draw it into the BG map */
        for (y = 0; y < fw[i]; y++) {
            for (x = 0; x < fw[i]; x++) tilebuf[x] = (uint8_t)(base + y * fw[i] + x);
            set_bkg_tiles(fx[i], (uint8_t)(fy[i] + y), fw[i], 1, tilebuf);
            memset(tilebuf, fpal[i], 4);
            VBK_REG = 1;
            set_bkg_tiles(fx[i], (uint8_t)(fy[i] + y), fw[i], 1, tilebuf);
            VBK_REG = 0;
        }
    }
    white[0] = backdrops[bd][0];
    white[1] = white[2] = white[3] = RGB(31, 31, 31);
}

/* mode 0: gone (KO), 1: normal, 2: flash white (hit) */
void lg_foe_show(uint8_t i, uint8_t mode) BANKED {
    if (mode == 0) fill(fx[i], fy[i], fw[i], fw[i], 120, 0);
    else set_bkg_palette(fpal[i], 1, mode == 2 ? white : fcols[i]);
}

/* screen position of a foe's centre, for the target cursor and sparks */
uint8_t lg_foe_x(uint8_t i) BANKED { return (uint8_t)(fx[i] * 8 + fw[i] * 4); }
uint8_t lg_foe_y(uint8_t i) BANKED { return (uint8_t)(fy[i] * 8 + fw[i] * 4); }

/* party member i in the battle line; frame 1 = swing; dx steps forward when acting */
void lg_party(uint8_t i, uint8_t dx, uint8_t frame, uint8_t visible) BANKED {
    uint8_t x = (uint8_t)(132 - dx), y = (uint8_t)(6 + i * 17);
    if (!visible) {
        uint8_t k;
        for (k = 0; k < 4; k++) spr((uint8_t)(i * 4 + k), 0, 0, 0, 0);
        return;
    }
    fig((uint8_t)(i * 4), (uint8_t)(i * 8 + (frame ? 4 : 0)), i, 1, x, y);   /* facing left, towards the foes */
}

void lg_bcursor(uint8_t x, uint8_t y) BANKED {
    if (!x) spr(36, 0, 0, 0, 0);
    else spr(36, 32, 6, (uint8_t)(x + 8), (uint8_t)(y + 16));
}

void lg_spark(uint8_t x, uint8_t y) BANKED {
    if (!x) spr(37, 0, 0, 0, 0);
    else spr(37, 33, 7, (uint8_t)(x + 4), (uint8_t)(y + 12));
}

/* the whole screen flashes on a heavy blow (palette 0 only) */
void lg_flash_backdrop(uint8_t on) BANKED {
    set_bkg_palette(0, 1, on ? white : backdrops[bd]);
}
