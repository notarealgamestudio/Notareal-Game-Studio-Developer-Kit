/* Last Daydream V: the field - world map, towns and dungeons.
 * 16x16 cells on a 32x32-tile BG ring (16x16 cells), streamed a row/column at a time on the 32x32 world.
 * Steps take 8 frames (2 px a frame). Random battles use a Final Fantasy VI-style danger counter: each
 * step adds to it and the chance of a fight is the counter itself, so fights never come back-to-back.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/gen_music.h"
#include "shared/sound.h"
#include "ldv/ldv_defs.h"
#include "ldv/ldv_data.h"
#include "ldv/ldv_rules.h"
#include "ldv/ldv_ui.h"
#include "ldv/ldv_gfx.h"
#include "ldv/ldv_play.h"

static ldv_mapinfo_t mi;
static uint8_t ovx[12], ovy[12], ovflag[12], ovkind[12], nov;
static uint16_t fcam_x, fcam_y;
static uint8_t rx, ry;            /* top-left cell of the 16x16 cells held in the BG ring */
static uint8_t dir, moving, frame, danger, banner;
static int8_t mdx, mdy;
static uint16_t ppx, ppy;         /* player pixel position */
static char tbuf[84];

static const int8_t dxs[4] = {0, 0, 1, -1};
static const int8_t dys[4] = {1, -1, 0, 0};

static uint8_t passable(uint8_t t) {
    return t <= M_ROAD ? (t != M_MOUNT && t != M_WATER) : (t == M_FLOOR || t == M_STAIRS || t == M_DOOR);
}

static uint8_t is_warp(uint8_t t) {
    return t == M_TOWN || t == M_CAVE || t == M_CASTLE || t == M_STAIRS || t == M_DOOR;
}

/* the cell as drawn: opened chests and beaten bosses override the map */
static uint8_t cell(uint8_t x, uint8_t y) {
    uint8_t i, t = ldv_map_tile(ldv_g.map, x, y);
    for (i = 0; i < nov; i++) {
        if (ovx[i] == x && ovy[i] == y && ldv_flag_get(ovflag[i])) return ovkind[i] == M_CHEST ? M_CHESTO : M_FLOOR;
    }
    return t;
}

static void draw_cell(uint8_t x, uint8_t y) {
    lg_cell((uint8_t)(x * 2), (uint8_t)(y * 2), x < mi.w && y < mi.h ? cell(x, y) : M_VOID);
}

static void draw_col(uint8_t x) {
    uint8_t y;
    for (y = ry; y < (uint8_t)(ry + 16); y++) draw_cell(x, y);
}

static void draw_row(uint8_t y) {
    uint8_t x;
    for (x = rx; x < (uint8_t)(rx + 16); x++) draw_cell(x, y);
}

static uint8_t clampc(int16_t v, uint8_t hi) {
    return v < 0 ? 0 : v > hi ? hi : (uint8_t)v;
}

static void camera(void) {
    int16_t cx = (int16_t)ppx - 72, cy = (int16_t)ppy - 64;
    int16_t mx = (int16_t)mi.w * 16 - 160, my = (int16_t)mi.h * 16 - 144;
    uint8_t want;
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    if (cx > mx) cx = mx < 0 ? 0 : mx;
    if (cy > my) cy = my < 0 ? 0 : my;
    fcam_x = (uint16_t)cx;
    fcam_y = (uint16_t)cy;
    /* keep the ring's 16x16 cells around the view (11x10 visible) */
    want = clampc((int16_t)(fcam_x >> 4) - 2, mi.w > 16 ? (uint8_t)(mi.w - 16) : 0);
    while (want > rx) { rx++; draw_col((uint8_t)(rx + 15)); }
    while (want < rx) { rx--; draw_col(rx); }
    want = clampc((int16_t)(fcam_y >> 4) - 2, mi.h > 16 ? (uint8_t)(mi.h - 16) : 0);
    while (want > ry) { ry++; draw_row((uint8_t)(ry + 15)); }
    while (want < ry) { ry--; draw_row(ry); }
    move_bkg((uint8_t)fcam_x, (uint8_t)fcam_y);
}

static uint8_t leader_job(void) {
    uint8_t i;
    for (i = 0; i < LDV_PARTY; i++)
        if (!(ldv_g.m[i].status & ST_KO)) return ldv_g.m[i].job;
    return ldv_g.m[0].job;
}

static void draw_player(void) {
    lg_leader((uint8_t)(ppx - fcam_x), (uint8_t)(ppy - fcam_y - 2), dir, (uint8_t)((frame >> 3) & 1 && moving));
}

/* (re)build the whole field screen for the current map */
void lf_load(void) BANKED {
    uint8_t x, y;
    DISPLAY_OFF;
    ldv_map_get(ldv_g.map, &mi);
    nov = ldv_flag_cells(ldv_g.map, ovx, ovy, ovflag, ovkind);
    lg_hide_all();
    lg_field_load(mi.pal, leader_job());
    ppx = (uint16_t)ldv_g.x * 16;
    ppy = (uint16_t)ldv_g.y * 16;
    {
        int16_t cx = (int16_t)ppx - 72, cy = (int16_t)ppy - 64;
        rx = clampc((int16_t)(cx >> 4) - 2, mi.w > 16 ? (uint8_t)(mi.w - 16) : 0);
        ry = clampc((int16_t)(cy >> 4) - 2, mi.h > 16 ? (uint8_t)(mi.h - 16) : 0);
    }
    for (y = ry; y < (uint8_t)(ry + 16); y++)
        for (x = rx; x < (uint8_t)(rx + 16); x++) draw_cell(x, y);
    camera();
    moving = 0;
    HIDE_WIN;
    draw_player();
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
    if (mi.kind != MK_WORLD) {
        strcpy(ui_text, mi.name);
        lu_open(16);
        lu_print(1, 0);
        banner = 90;
    }
}

static void text(uint8_t id) {
    ldv_text_get(id, tbuf);
    strcpy(ui_text, tbuf);
    lu_message();
}

static uint8_t orbs(void) {
    return (uint8_t)(ldv_flag_get(FLAG_ORB0) + ldv_flag_get(FLAG_ORB0 + 1) + ldv_flag_get(FLAG_ORB0 + 2) +
                     ldv_flag_get(FLAG_ORB0 + 3));
}

/* returns an LF_* result for the play loop */
static uint8_t do_battle(uint8_t form, uint8_t boss) {
    uint8_t r = lb_run(form, boss, mi.pal);
    if (r == 2) {
        lp_game_over();
        ldv_defeat_penalty();
        lf_load();
        return LF_CONTINUE;
    }
    lf_load();
    return LF_CONTINUE;
}

static void open_chest(uint8_t x, uint8_t y) {
    ldv_chest_t c;
    ldv_item_t it;
    ldv_weapon_t w;
    ldv_armor_t a;
    if (!ldv_chest_at(ldv_g.map, x, y, &c) || ldv_flag_get(c.flag)) {
        strcpy(ui_text, "IT'S EMPTY.");
        lu_message();
        return;
    }
    ldv_flag_set(c.flag);
    draw_cell(x, y);
    strcpy(tbuf, "FOUND ");
    if (c.kind == CK_GOLD) {
        lu_num(tbuf, c.qty);
        strcat(tbuf, " GOLD!");
        ldv_g.gold = (uint16_t)(ldv_g.gold + c.qty > LDV_GOLD_CAP ? LDV_GOLD_CAP : ldv_g.gold + c.qty);
    } else if (c.kind == CK_ITEM) {
        ldv_item_get(c.id, &it);
        strcat(tbuf, it.name);
        if (c.qty > 1) {
            strcat(tbuf, " x");
            lu_num(tbuf, c.qty);
        }
        strcat(tbuf, "!");
        ldv_g.items[c.id] = (uint8_t)(ldv_g.items[c.id] + c.qty > 99 ? 99 : ldv_g.items[c.id] + c.qty);
    } else if (c.kind == CK_WPN) {
        ldv_wpn_get(c.id, &w);
        strcat(tbuf, w.name);
        strcat(tbuf, "!");
        if (ldv_g.wpns[c.id] < 99) ldv_g.wpns[c.id]++;
    } else {
        ldv_arm_get(c.id, &a);
        strcat(tbuf, a.name);
        strcat(tbuf, "!");
        if (ldv_g.arms[c.id] < 99) ldv_g.arms[c.id]++;
    }
    sound_chime();
    strcpy(ui_text, tbuf);
    lu_message();
}

static uint8_t interact(void) {
    uint8_t fx = (uint8_t)(ldv_g.x + dxs[dir]), fy = (uint8_t)(ldv_g.y + dys[dir]), t;
    ldv_npc_t n;
    ldv_boss_t b;
    if (fx >= mi.w || fy >= mi.h) return LF_CONTINUE;
    t = cell(fx, fy);
    /* talk across a shop counter */
    if (t == M_COUNTER) {
        fx = (uint8_t)(fx + dxs[dir]);
        fy = (uint8_t)(fy + dys[dir]);
        if (fx >= mi.w || fy >= mi.h) return LF_CONTINUE;
        t = cell(fx, fy);
    }
    if (t == M_NPC && ldv_npc_at(ldv_g.map, fx, fy, &n)) {
        text(n.text);
    } else if (t == M_CHEST || t == M_CHESTO) {
        open_chest(fx, fy);
    } else if (t == M_INN) {
        if (lm_inn(mi.inn)) {
            ldv_g.home_map = ldv_g.map;
            ldv_g.home_x = ldv_g.x;
            ldv_g.home_y = ldv_g.y;
            strcpy(ui_text, "SAVE YOUR GAME?\nNOT NOW");
            lu_open(12);
            if (lu_menu(1, 1) == 0) lp_save();
            lu_close();
        }
    } else if (t >= M_SHOPI && t <= M_SHOPA) {
        lm_shop(ldv_g.map, t);
    } else if (t == M_ORB && ldv_boss_at(ldv_g.map, fx, fy, &b) && !ldv_flag_get(b.flag)) {
        text(b.text);
        do_battle(b.form, 1);
        if (lb_last == 1) {
            ldv_flag_set(b.flag);
            if (b.flag == FLAG_DIRECTOR) {
                text(22);
                text(23);
                text(24);
                return LF_ENDING;
            }
            text((uint8_t)(17 + (b.flag - FLAG_ORB0)));
            draw_cell(fx, fy);
        }
    }
    return LF_CONTINUE;
}

static uint8_t arrive(void) {
    ldv_warp_t w;
    uint8_t t = cell(ldv_g.x, ldv_g.y), zone;
    ldv_g.steps++;
    if (ldv_step_poison()) sound_effect();
    if (is_warp(t) && ldv_warp_at(ldv_g.map, ldv_g.x, ldv_g.y, &w)) {
        if (orbs() < w.need) {
            text(21);
            /* step back off the door */
            ldv_g.x = (uint8_t)(ldv_g.x - dxs[dir]);
            ldv_g.y = (uint8_t)(ldv_g.y - dys[dir]);
            ppx = (uint16_t)ldv_g.x * 16;
            ppy = (uint16_t)ldv_g.y * 16;
            return LF_CONTINUE;
        }
        ldv_g.map = w.to_map;
        ldv_g.x = w.to_x;
        ldv_g.y = w.to_y;
        danger = 0;
        sound_effect();
        lf_load();
        return LF_CONTINUE;
    }
    if (mi.kind == MK_TOWN) return LF_CONTINUE;
    /* the danger counter (FF VI): forests and dungeons are more dangerous than open grass */
    danger = (uint8_t)(danger + (mi.kind == MK_DUNGEON ? 9 : t == M_FOREST ? 11 : 6));
    if (ldv_rand(255) < danger) {
        danger = 0;
        zone = mi.kind == MK_WORLD ? ldv_world_zone(ldv_g.x, ldv_g.y) : mi.zone;
        return do_battle(ldv_zone_form(zone, ldv_rand(6)), 0);
    }
    return LF_CONTINUE;
}

/* one field session; returns LF_QUIT or LF_ENDING */
uint8_t lf_run(void) BANKED {
    uint8_t k, r, t;
    sound_song(SONG_TITLE);
    lf_load();
    for (;;) {
        wait_vbl_done();
        arc_input();
        k = arc_keys;
        frame++;
        sound_music(frame);
        if (banner && !--banner) lu_close();
        if (moving) {
            ppx = (uint16_t)(ppx + mdx * 2);
            ppy = (uint16_t)(ppy + mdy * 2);
            camera();
            draw_player();
            if (--moving == 0) {
                r = arrive();
                if (r != LF_CONTINUE) return r;
            }
            continue;
        }
        if (arc_press & J_START) {
            lg_leader_hide();
            r = lm_main();
            if (lm_request) {
                uint8_t ex, ey;
                lm_request = 0;
                if (ldv_exit_point(ldv_g.map, &ex, &ey)) {
                    ldv_g.map = 0;
                    ldv_g.x = ex;
                    ldv_g.y = ey;
                    lf_load();
                }
            }
            if (r == 1) lp_save();
            if (r == 2) return LF_QUIT;
            draw_player();
            continue;
        }
        if (arc_press & J_A) {
            lg_leader_hide();
            r = interact();
            if (r != LF_CONTINUE) return r;
            draw_player();
            continue;
        }
        {
            uint8_t d = (k & J_DOWN) ? 0 : (k & J_UP) ? 1 : (k & J_RIGHT) ? 2 : (k & J_LEFT) ? 3 : 0xFF;
            if (d != 0xFF) {
                uint8_t nx = (uint8_t)(ldv_g.x + dxs[d]), ny = (uint8_t)(ldv_g.y + dys[d]);
                dir = d;
                if (nx < mi.w && ny < mi.h && passable(t = cell(nx, ny))) {
                    ldv_g.x = nx;
                    ldv_g.y = ny;
                    mdx = dxs[d];
                    mdy = dys[d];
                    moving = 8;
                }
                draw_player();
            }
        }
    }
}
