/* Super Moonlight Holler - areas: loading, doors and warps, the camera */
#include <snes.h>
#include <string.h>
#include "game.h"

u8 area_hdr[8];
u8 warps[8 * 32];
u8 spots[4 * 48];
u16 n_warps, n_spots, area, area_flags, cur_set = 0xFFFF;
u16 spot_kind, spot_arg;
static u16 area_src, area_bank;
static u16 warp_cool;
u16 warp_bx = 0xFFFF, warp_by;   /* the warp's own landing spot, if the shifted one is no good */

static void copy_rom(u16 lo, u16 bank, void *dst, u16 dstb, u16 len) {
    eng_src = lo;
    eng_srcb = bank;
    eng_dst = (u16)dst;
    eng_dstb = dstb;
    eng_len = len;
    eng_copy();
}

static void load_set(u16 s) {
    if (s == cur_set) return;
    cur_set = s;
    eng_src = set_tiles[s * 2];
    eng_srcb = set_tiles[s * 2 + 1];
    eng_dst = 0x0000;
    eng_len = set_tiles_len[s];
    eng_vram();
    eng_src = set_pal[s * 2];
    eng_srcb = set_pal[s * 2 + 1];
    eng_dst = 32;           /* BG palettes 2-7 */
    eng_len = 192;
    eng_cgram();
    copy_rom(set_mt[s * 2], set_mt[s * 2 + 1], mt_bg, 0x7E, 2048);
    copy_rom(set_prop[s * 2], set_prop[s * 2 + 1], mt_prop, 0x7E, 256);
}

/* rows of the area blob go into the 64-wide cell grids */
static void load_cells(u16 w, u16 h) {
    u16 y, src = area_src + 8;
    for (y = 0; y < h; y++) {
        copy_rom(src, area_bank, &cells[y * 64], 0x7F, w);
        src += w;
    }
    for (y = 0; y < h; y++) {
        copy_rom(src, area_bank, &ocells[y * 64], 0x7F, w);
        src += w;
    }
    n_warps = area_hdr[4];
    n_spots = area_hdr[5];
    copy_rom(src, area_bank, warps, 0x7E, n_warps * 8);
    src += n_warps * 8;
    copy_rom(src, area_bank, spots, 0x7E, n_spots * 4);
}

/* would a player standing at pixel (x, y) be inside something solid? */
static u16 land_solid(u16 x, u16 y) {
    u16 c = (y >> 4) * 64 + (x >> 4);
    if (mt_prop[ocells[c]] & 1) return 1;
    if (mt_prop[cells[c]] & 1) return 1;
    return 0;
}

u16 world_feet_solid(u16 x, u16 y) {
    if (y < 4) return 0;
    return land_solid(x, y - 2);
}

/* is cell (cx, cy) a doorway or edge warp? */
static u16 warp_cell(u16 cx, u16 cy) {
    u16 i;
    u8 *w = warps;
    for (i = 0; i < n_warps; i++, w += 8)
        if (cx >= w[0] && cx < w[0] + w[2] && cy >= w[1] && cy < w[1] + w[3]) return 1;
    return 0;
}

u16 world_warp_cell(u16 cx, u16 cy) {
    return warp_cell(cx, cy);
}

/* a clear cell for a player near pixel (x, y): walkable, not a warp, not the cell 'avoid' (the other player),
   searched in growing rings so a second player never lands in a wall, on a door, or on top of player 1 */
u16 spawn_x, spawn_y;
u16 world_safe_spot(u16 x, u16 y, u16 avoid) {
    static const s8 ring[24 * 2] = {1, 0, -1, 0, 0, 1, 0, -1, 1, 1, -1, 1, 1, -1, -1, -1,
                                    2, 0, -2, 0, 0, 2, 0, -2, 2, 1, -2, 1, 2, -1, -2, -1, 1, 2, -1, 2, 1, -2, -1, -2,
                                    3, 0, -3, 0, 0, 3, 0, -3};
    s16 cx = x >> 4, cy = (y - 2) >> 4, nx, ny;
    u16 k, c;
    for (k = 0; k < 24; k++) {
        nx = cx + ring[k * 2];
        ny = cy + ring[k * 2 + 1];
        if (nx < 1 || ny < 1 || nx >= (s16)area_w - 1 || ny >= (s16)area_h - 1) continue;
        c = (u16)ny * 64 + (u16)nx;
        if (c == avoid) continue;
        if (land_solid(nx * 16 + 8, ny * 16 + 12)) continue;
        if (warp_cell(nx, ny)) continue;
        spawn_x = nx * 16 + 8;
        spawn_y = ny * 16 + 12;
        return 1;
    }
    spawn_x = x;
    spawn_y = y;
    return 0;
}

void world_load(u16 a, u16 x, u16 y, u16 face) {
    u16 i, w, h;
    setScreenOff();
    if (area == AREA_FARM && cur_set != 0xFFFF) farm_store();
    for (i = 0; i < NACT; i++) act_on[i] = 0;
    area = a;
    area_src = area_tab[a * 2];
    area_bank = area_tab[a * 2 + 1];
    copy_rom(area_src, area_bank, area_hdr, 0x7E, 8);
    w = area_hdr[0];
    h = area_hdr[1];
    area_flags = area_hdr[6];
    load_set(area_hdr[2]);
    memset(cells, 0, 4096);
    memset(ocells, 0, 4096);
    area_w = w;
    area_h = h;
    load_cells(w, h);
    if (a == AREA_FARM) farm_restore();
    ext_area_loaded();
    /* never land off the map or inside something: fall back to the warp's own spot */
    if (warp_bx != 0xFFFF) {
        if (x >= w * 16 || y >= h * 16) { x = warp_bx; y = warp_by; }
        else {
            if (land_solid(x, y)) { x = warp_bx; y = warp_by; }
        }
        warp_bx = 0xFFFF;
    }
    /* still standing inside something (a wall, a tree)? step down until clear */
    for (i = 0; i < 4; i++) {
        if (y + 16 >= h * 16) break;
        if (!land_solid(x, y)) break;
        y += 16;
    }
    if (x >= w * 16) x = w * 16 - 24;
    if (y >= h * 16) y = h * 16 - 20;
    music_for_area(a);
    player_spawn(0, x, y, face);
    if (two_player) {
        /* player 2 lands on the nearest clear cell beside player 1: never a wall, a door or the same cell */
        world_safe_spot(x, y, ((y - 2) >> 4) * 64 + (x >> 4));
        player_spawn(1, spawn_x, spawn_y, face);
    }
    npc_spawn_area();
    pigs_spawn();
    life_spawn();
    cam_follow();
    eng_redraw();
    warp_cool = 20;
    hud_dirty = 1;
    ui_hud_force();
    /* night tint outdoors is handled by the HUD tick */
    setScreenOn();
}

void set_cell(u16 x, u16 y, u16 mt, u16 overlay) {
    eng_ax = x;
    eng_ay = y;
    eng_av = mt;
    eng_ret = overlay;
    eng_cell_set();
}

/* the camera follows the player (or the middle of both players) and stops at the edges */
void cam_follow(void) {
    s16 cx, cy, maxx, maxy;
    if (two_player) {
        cx = (s16)((act_x[0] + act_x[1]) >> 1);
        cy = (s16)((act_y[0] + act_y[1]) >> 1);
    } else {
        cx = (s16)act_x[0];
        cy = (s16)act_y[0];
    }
    cx -= 128;
    cy -= 120;
    maxx = (s16)(area_w * 16) - 256;
    maxy = (s16)(area_h * 16) - 224;
    if (cx > maxx) cx = maxx;
    if (cy > maxy) cy = maxy;
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    cam_x = cx;
    cam_y = cy;
}

u16 spot_at(u16 cx, u16 cy) {
    u16 i;
    u8 *s = spots;
    for (i = 0; i < n_spots; i++, s += 4) {
        if (s[0] == cx && s[1] == cy) {
            spot_kind = s[2];
            spot_arg = s[3];
            return 1;
        }
    }
    return 0;
}

/* warps: stepping onto one moves everyone */
void world_frame(void) {
    u16 i, p, cx, cy;
    u8 *w;
    if (warp_cool) {
        warp_cool--;
        return;
    }
    for (p = 0; p < 2; p++) {
        if (!pl[p].on) continue;
        cx = act_x[p] >> 4;
        cy = (act_y[p] - 2) >> 4;
        w = warps;
        for (i = 0; i < n_warps; i++, w += 8) {
            if (cx >= w[0] && cx < w[0] + w[2] && cy >= w[1] && cy < w[1] + w[3]) {
                if (w[4] == AREA_COOP && !life.coop_built) continue;    /* no coop yet */
                u16 dx = w[5], dy = w[6], along = 0;
                /* edge warps keep the position along the edge; the offset goes along the
                   destination's edge, which runs across the way you arrive walking */
                if (w[2] == 1 && w[3] >= 4) along = cy - w[1];
                if (w[3] == 1 && w[2] >= 4) along = cx - w[0];
                warp_bx = dx * 16 + 8;
                warp_by = dy * 16 + 12;
                if (w[7] == D_LEFT || w[7] == D_RIGHT) dy += along;
                else dx += along;
                if (w[2] == 1 && w[3] == 1) sfx(SFX_DOOR);     /* a doorway */
                ui_fade(1);
                world_load(w[4], dx * 16 + 8, dy * 16 + 12, w[7]);
                ui_fade(0);
                return;
            }
        }
    }
}

/* is there a doorway (a small warp) at cell (cx, cy)? */
u16 door_at(u16 cx, u16 cy) {
    u16 i;
    u8 *w = warps;
    for (i = 0; i < n_warps; i++, w += 8) {
        if (w[2] >= 4 || w[3] >= 4) continue;       /* map edges aren't doors */
        if (cx >= w[0] && cx < w[0] + w[2] && cy >= w[1] && cy < w[1] + w[3]) return 1;
    }
    return 0;
}
