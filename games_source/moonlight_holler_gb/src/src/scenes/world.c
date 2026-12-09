#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "bank.h"
#include "probe.h"
#include "game.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/farm_animals.h"
#include "shared/sound.h"
#include "shared/style.h"

/* ====================================================================== movement and collision */

uint8_t npc_blocks(uint16_t x, uint16_t y) BANKED {
    uint8_t i;
    npc_t *n = npcs;
    if (area == AREA_FARM) {
        return 0;
    }
    for (i = 0; i < nnpc; i++, n++) {
        if ((uint8_t)((uint8_t)x - n->x + 5) < 11 && (uint8_t)((uint8_t)y - n->y + 4) < 9) {
            return 1;
        }
    }
    return 0;
}

uint8_t cell_solid(uint16_t px, uint16_t py) BANKED {
    uint8_t col = (uint8_t)(px >> 3);
    uint8_t row = (uint8_t)(py >> 3);
    if (px >= 256 || py >= 256 || col >= aw || row >= ah) {
        return 1;
    }
    return (uint8_t)(solid[(uint8_t)(row * ((aw + 7) >> 3) + (col >> 3))] & (0x80 >> (col & 7)));
}

/* the hero's feet: a 6 x 5 box inside the 8 x 8 cell at (x, y) */
uint8_t hero_fits(uint16_t x, uint16_t y) BANKED {
    if (cell_solid(x + 1, y + 3) || cell_solid(x + 6, y + 3) || cell_solid(x + 1, y + 7) || cell_solid(x + 6, y + 7)) {
        return 0;
    }
    return (uint8_t)!npc_blocks(x, y);
}

void hero_move(uint8_t keys) BANKED {
    int16_t nx, ny;
    int8_t dx = 0, dy = 0;
    if (keys & J_LEFT) {
        dx = -1;
        hdir = DIR_LEFT;
    } else if (keys & J_RIGHT) {
        dx = 1;
        hdir = DIR_RIGHT;
    }
    if (keys & J_UP) {
        dy = -1;
        if (!dx) hdir = DIR_UP;
    } else if (keys & J_DOWN) {
        dy = 1;
        if (!dx) hdir = DIR_DOWN;
    }
    hmoving = 0;
    if (dx) {
        nx = (int16_t)hx + dx;
        if (nx >= 0 && hero_fits((uint16_t)nx, hy)) {
            hx = (uint8_t)nx;
            hmoving = 1;
        }
    }
    if (dy) {
        ny = (int16_t)hy + dy;
        if (ny >= 0 && hero_fits(hx, (uint16_t)ny)) {
            hy = (uint8_t)ny;
            hmoving = 1;
        }
    }
    if (hmoving) {
        hstep++;
    }
}

void camera_snap(void) BANKED {
    int16_t v;
    v = (int16_t)hx + 4 - 80;
    if (v < 0) v = 0;
    if (aw <= 20) v = 0;
    else if (v > (int16_t)(aw * 8 - 160)) v = (int16_t)(aw * 8 - 160);
    view_x = (uint8_t)v;
    v = (int16_t)hy + 4 - 64;
    if (v < 0) v = 0;
    if (ah <= 16) v = 0;
    else if (v > (int16_t)(ah * 8 - 128)) v = (int16_t)(ah * 8 - 128);
    view_y = (uint8_t)v;
}

void camera(void) BANKED {
    int16_t rx = (int16_t)hx + 4 - view_x;
    int16_t ry = (int16_t)hy + 4 - view_y;
    if (aw > 20) {
        if (rx > 100 && view_x < (uint8_t)(aw * 8 - 160)) {
            view_x++;
        } else if (rx < 60 && view_x > 0) {
            view_x--;
        }
    }
    if (ah > 16) {
        if (ry > 80 && view_y < (uint8_t)(ah * 8 - 128)) {
            view_y++;
        } else if (ry < 48 && view_y > 0) {
            view_y--;
        }
    }
}
/* ====================================================================== villagers */

void npcs_update(void) BANKED {
    uint8_t i, col, row;
    npc_t *n = npcs;
    for (i = 0; i < nnpc; i++, n++) {
        n->moving = 0;
        if (n->role == R_SHOP) {
            continue;
        }
        if (n->timer) {
            n->timer--;
            continue;
        }
        if (n->x != n->tx) {
            uint8_t nx = n->x < n->tx ? (uint8_t)(n->x + 1) : (uint8_t)(n->x - 1);
            n->dir = n->x < n->tx ? DIR_RIGHT : DIR_LEFT;
            if ((uint8_t)(nx - hx + 5) < 11 && (uint8_t)(n->y - hy + 4) < 9) {
                n->timer = 12;
            } else {
                n->x = nx;
                n->step++;
                n->moving = 1;
            }
        } else if (n->y != n->ty) {
            uint8_t ny = n->y < n->ty ? (uint8_t)(n->y + 1) : (uint8_t)(n->y - 1);
            n->dir = n->y < n->ty ? DIR_DOWN : DIR_UP;
            if ((uint8_t)(n->x - hx + 5) < 11 && (uint8_t)(ny - hy + 4) < 9) {
                n->timer = 12;
            } else {
                n->y = ny;
                n->step++;
                n->moving = 1;
            }
        } else {
            col = (uint8_t)(n->x0 + rt_random() % (uint8_t)(n->x1 - n->x0 + 1));
            row = (uint8_t)(n->y0 + rt_random() % (uint8_t)(n->y1 - n->y0 + 1));
            n->tx = (uint8_t)(col << 3);
            n->ty = (uint8_t)(row << 3);
            n->timer = (uint8_t)(40 + (rt_random() & 63));
        }
    }
}
/* ====================================================================== loading an area */

uint16_t u16(const uint8_t *p) BANKED {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

void area_load(void) BANKED {
    static uint8_t hdr[24], row[32], row2[32], tbuf[256];
    static uint8_t raw[9];
    uint8_t bank = area_bank[area];
    uint16_t base = area_addr[area];
    uint8_t i, y, n, ntiles;
    bk_copy(hdr, bank, base, 24);
    aw = hdr[0];
    ah = hdr[1];
    aflags = hdr[2];
    nexit = hdr[3] > MAX_EXITS ? MAX_EXITS : hdr[3];
    nhot = hdr[4] > MAX_HOTS ? MAX_HOTS : hdr[4];
    nnpc = hdr[5] > MAX_NPCS ? MAX_NPCS : hdr[5];
    ntiles = hdr[6];
    /* tiles */
    for (i = 0; i < ntiles; i = (uint8_t)(i + 16)) {
        n = (uint8_t)(ntiles - i);
        if (n > 16) {
            n = 16;
        }
        bk_copy(tbuf, bank, (uint16_t)(base + u16(&hdr[16]) + (uint16_t)i * 16), (uint16_t)n * 16);
        set_bkg_data((uint8_t)(128 + i), n, tbuf);
    }
    /* map + attributes, one row at a time */
    for (y = 0; y < ah; y++) {
        bk_copy(row, bank, (uint16_t)(base + u16(&hdr[8]) + (uint16_t)y * aw), aw);
        bk_copy(row2, bank, (uint16_t)(base + u16(&hdr[10]) + (uint16_t)y * aw), aw);
        VBK_REG = 1;
        set_bkg_tiles(0, y, aw, 1, row2);
        VBK_REG = 0;
        set_bkg_tiles(0, y, aw, 1, row);
    }
    bk_copy(solid, bank, (uint16_t)(base + u16(&hdr[12])), (uint16_t)(((aw + 7) >> 3) * ah));
    bk_copy(pal_day, bank, (uint16_t)(base + u16(&hdr[14])), 64);
    bk_copy(pal_night, bank, (uint16_t)(base + u16(&hdr[14]) + 64), 64);
    for (i = 0; i < nexit; i++) {
        bk_copy(exits[i], bank, (uint16_t)(base + u16(&hdr[18]) + (uint16_t)i * 8), 8);
    }
    for (i = 0; i < nhot; i++) {
        bk_copy(hots[i], bank, (uint16_t)(base + u16(&hdr[20]) + (uint16_t)i * 6), 6);
    }
    for (i = 0; i < nnpc; i++) {
        npc_t *np = &npcs[i];
        bk_copy(raw, bank, (uint16_t)(base + u16(&hdr[22]) + (uint16_t)i * 9), 9);
        np->x = np->tx = (uint8_t)(raw[0] << 3);
        np->y = np->ty = (uint8_t)(raw[1] << 3);
        np->look = raw[2];
        np->role = raw[3];
        np->x0 = raw[5];
        np->y0 = raw[6];
        np->x1 = raw[7];
        np->y1 = raw[8];
        np->dir = DIR_DOWN;
        np->step = 0;
        np->moving = 0;
        np->timer = (uint8_t)(20 + i * 30);
    }
    for (i = 0; i < SLOT_HUD; i++) {
        shadow_OAM[i].y = 0;
        shadow_OAM[i].prop = 0;
    }
    if (area == AREA_CAVE1 || area == AREA_CAVE2) {
        mine_draw();
    } else if (area == AREA_BUNK) {
        bunk_draw();
    } else if (area == AREA_MILL) {
        mill_place();
    }
    fish_cancel();
    forage_place();
}
/* walk through a door or off the end of a trail */
void area_music(void) BANKED {
    switch (area) {
    case AREA_CAVE1:
    case AREA_CAVE2:
        sound_song(SONG_CAVE);
        break;
    case AREA_TRAILER:
    case AREA_BUNK:
        sound_song(SONG_LOUNGE);
        break;
    case AREA_VILLAGE:
    case AREA_STORE:
        sound_song(night && area == AREA_VILLAGE ? SONG_NIGHT : SONG_VILLAGE);
        break;
    case AREA_MILL:
    case AREA_LAKE:
        sound_song(night ? SONG_NIGHT : SONG_LAKE);
        break;
    default:
        sound_song(night ? SONG_NIGHT : SONG_FARM);
        break;
    }
}

void go(uint8_t id, uint8_t tx, uint8_t ty, uint8_t dir) BANKED {
    fade_out();
    DISPLAY_OFF;
    area = id;
    area_load();
    hx = (uint8_t)(tx << 3);
    hy = (uint8_t)(ty << 3);
    hdir = dir;
    hmoving = 0;
    camera_snap();
    move_bkg(view_x, view_y);
    light_calc();
    fade_apply(0);
    if (area == AREA_FARM) {
        farm_creatures_reset();
    }
    plots_redraw();
    hud_sprites();
    draw();
    DISPLAY_ON;
    fade_in();
    area_music();
    sound_effect();
}
