/* The scrolling open world: Lakewood plus its interiors. Metatiles are 16x16; the 32x32 BG map is a ring of
 * 16x16 metatiles that is refilled one row/column at a time as the camera moves. */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "probe.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"
#include "lw/gen_music.h"
#include <gb/cgb.h>

#define VIEW_W 160
#define VIEW_H 136

uint16_t cam_x, cam_y;
uint16_t hero_x, hero_y;
uint8_t hero_dir;
uint8_t world_return_map = MAP_LAKEWOOD;
uint8_t world_return_x = SPOT_LAKEWOOD_START_X;
uint8_t world_return_y = SPOT_LAKEWOOD_START_Y;
uint8_t world_active;
uint8_t world_reload;
uint8_t world_exit_to;     /* a story scene can send the game to a section other than RELOAD (endings) */

static uint8_t exit_section(void) {
    uint8_t s = world_exit_to ? world_exit_to : SECTION_RELOAD;
    world_exit_to = 0;
    if (s != SECTION_RELOAD) world_active = 0;
    return s;
}

static uint8_t hero_step;
static uint8_t frame;
static uint8_t col0, row0;
static uint8_t last_keys;
static uint8_t hunger_clock, energy_clock;

static uint8_t flags_at(uint16_t x, uint16_t y) {
    uint8_t c = far_cell((uint8_t)(x >> 4), (uint8_t)(y >> 4));
    return c == 0xFF ? MF_SOLID : meta_flags[c];
}

uint8_t world_flags_at(uint16_t x, uint16_t y) BANKED { return flags_at(x, y); }

static void draw_meta(uint8_t mx, uint8_t my) {
    uint8_t id = far_cell(mx, my);
    uint8_t bx = (uint8_t)((mx & 15) << 1);
    uint8_t by = (uint8_t)((my & 15) << 1);
    uint16_t at;
    if (id == 0xFF) id = OUTDOOR(map_id) ? MT_TREE : MT_VOID;
    at = (uint16_t)id << 2;
    VBK_REG = 1;
    set_bkg_tiles(bx, by, 2, 2, &meta_attrs[at]);
    VBK_REG = 0;
    set_bkg_tiles(bx, by, 2, 2, &meta_tiles[at]);
}

static void draw_col(uint8_t mx) {
    uint8_t r;
    for (r = 0; r < 10; r++) draw_meta(mx, (uint8_t)(row0 + r));
}

static void draw_row(uint8_t my) {
    uint8_t c;
    for (c = 0; c < 11; c++) draw_meta((uint8_t)(col0 + c), my);
}

static void camera_aim(void) {
    uint16_t max_x = (uint16_t)map_w * 16 > VIEW_W ? (uint16_t)map_w * 16 - VIEW_W : 0;
    uint16_t max_y = (uint16_t)map_h * 16 > VIEW_H ? (uint16_t)map_h * 16 - VIEW_H : 0;
    cam_x = hero_x > VIEW_W / 2 ? hero_x - VIEW_W / 2 : 0;
    cam_y = hero_y > VIEW_H / 2 + 4 ? hero_y - (VIEW_H / 2 + 4) : 0;
    if (cam_x > max_x) cam_x = max_x;
    if (cam_y > max_y) cam_y = max_y;
}

static void redraw_all(void) {
    uint8_t r;
    camera_aim();
    col0 = (uint8_t)(cam_x >> 4);
    row0 = (uint8_t)(cam_y >> 4);
    for (r = 0; r < 10; r++) draw_row((uint8_t)(row0 + r));
    move_bkg((uint8_t)cam_x, (uint8_t)cam_y);
}

static void camera_update(void) {
    uint8_t c, r;
    camera_aim();
    c = (uint8_t)(cam_x >> 4);
    r = (uint8_t)(cam_y >> 4);
    while (col0 < c) {
        col0++;
        draw_col((uint8_t)(col0 + 10));
    }
    while (col0 > c) {
        col0--;
        draw_col(col0);
    }
    while (row0 < r) {
        row0++;
        draw_row((uint8_t)(row0 + 9));
    }
    while (row0 > r) {
        row0--;
        draw_row(row0);
    }
    move_bkg((uint8_t)cam_x, (uint8_t)cam_y);
}

void world_place(uint8_t map, uint8_t mx, uint8_t my) BANKED {
    world_return_map = map;
    world_return_x = mx;
    world_return_y = my;
}

void world_mark_here(void) BANKED {
    world_place(map_id, (uint8_t)(hero_x >> 4), (uint8_t)(hero_y >> 4));
}

static void load_map(uint8_t map, uint8_t mx, uint8_t my) {
    /* music follows the place: Quick Marts get "accepted", the gym gets "file", everything else the city song */
    sound_song(map == MAP_STORE || map == MAP_QM2 ? SONG_STORE : map == MAP_GYM ? SONG_GYM : SONG_CITY);
    far_map_use(map);
    hero_x = (uint16_t)mx * 16 + 8;
    hero_y = (uint16_t)my * 16 + 12;
    actors_clear();
    story_spawn(map);
    gta_map_changed();
    redraw_all();
}

#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
#endif

void world_enter(void) BANKED {
#ifdef HOST
    /* test hook: LW_WARP="map x y [stage chapter flags0 flags1 reality]" */
    if (getenv("LW_WARP")) {
        int m, x, y, st = -1, ch = -1, f0 = -1, f1 = -1, re = -1, f2 = -1;
        sscanf(getenv("LW_WARP"), "%d %d %d %d %d %d %d %d %d", &m, &x, &y, &st, &ch, &f0, &f1, &re, &f2);
        if (f2 >= 0) gs.flags[2] = (uint8_t)f2;
        if (getenv("LW_F3")) gs.flags[3] = (uint8_t)atoi(getenv("LW_F3"));
        if (getenv("LW_F4")) gs.flags[4] = (uint8_t)atoi(getenv("LW_F4"));
        if (getenv("LW_F5")) gs.flags[5] = (uint8_t)atoi(getenv("LW_F5"));
        if (getenv("LW_FLAGS")) {      /* "byte:value,byte:value" */
            const char *q = getenv("LW_FLAGS");
            int bi, bv, n;
            while (sscanf(q, "%d:%d%n", &bi, &bv, &n) == 2) {
                gs.flags[bi] = (uint8_t)bv;
                q += n;
                if (*q == ',') q++;
            }
        }
        world_place((uint8_t)m, (uint8_t)x, (uint8_t)y);
        if (st >= 0) story_stage = (uint8_t)st;
        if (ch >= 0) gs.chapter = gs.card = (uint8_t)ch;
        if (f0 >= 0) gs.flags[0] = (uint8_t)f0;
        if (f1 >= 0) gs.flags[1] = (uint8_t)f1;
        if (re >= 0) gs.reality = (uint8_t)re;
        unsetenv("LW_WARP");
    }
#endif
    /* first step outside opens Chapter 1 */
    if (gs.chapter == 0) gs.chapter = 1;
    if (gs.card < gs.chapter) {
        gs.card = gs.chapter;
        chapter_card(gs.chapter);
    }
    world_reload = 0;
    DISPLAY_OFF;
    HIDE_WIN;
    HIDE_SPRITES;
    SPRITES_8x16;
    memset(shadow_OAM, 0, 160);
    far_load_gfx();
    ui_load();
    load_map(world_return_map, world_return_x, world_return_y);
    hero_dir = DIR_DOWN;
    frame = 0;
    last_keys = 0xFF;
    ui_hud();
    actors_draw(hero_step);
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

static void leave_world(void) {
    DISPLAY_OFF;
    HIDE_WIN;
    SPRITES_8x8;
    memset(shadow_OAM, 0, 160);
    move_bkg(0, 0);
    VBK_REG = 0;
}

static uint8_t solid(uint16_t x, uint16_t y) { return (uint8_t)((flags_at(x, y) & (MF_SOLID | MF_WATER)) != 0); }

static uint8_t blocked(uint16_t x, uint16_t y) {
    uint8_t i;
    if (x < 6 || y < 6) return 1;
    if (solid(x - 5, y - 5) || solid(x + 4, y - 5) || solid(x - 5, y) || solid(x + 4, y)) return 1;
    for (i = 0; i < ACTORS; i++) {
        if (actors[i].kind == A_STORY || actors[i].kind == A_CAR) {
            uint16_t dx = actors[i].x > x ? actors[i].x - x : x - actors[i].x;
            uint16_t dy = actors[i].y > y ? actors[i].y - y : y - actors[i].y;
            if (actors[i].kind == A_CAR ? (dx < 20 && dy < 10) : (dx < 10 && dy < 6)) return 1;
        }
    }
    return 0;
}

/* doors: returns a section number when leaving the world, 0 otherwise */
static uint8_t try_door(uint8_t mx, uint8_t my) {
    uint8_t i, s;
    s = story_door(mx, my);
    if (s == 0xFE) return 0;     /* the story handled it (locked door, a line of dialogue) */
    if (s) return s;
    (void)i;
    if (far_door_find(mx, my)) {
        uint8_t to = door_hit.to_map, tx = door_hit.to_x, ty = door_hit.to_y;
        if (to == 0xFE) {
            /* a shared interior: back out the door you came in through */
            to = gs.back_map;
            tx = gs.back_x;
            ty = (uint8_t)(gs.back_y + 1);
        } else if (OUTDOOR(map_id)) {
            gs.back_map = map_id;
            gs.back_x = mx;
            gs.back_y = my;
            gs.place_tag = door_hit.tag;
        }
        DISPLAY_OFF;
        load_map(to, tx, ty);
        hero_dir = OUTDOOR(to) ? DIR_DOWN : DIR_UP;
        actors_draw(hero_step);
        DISPLAY_ON;
        sound_chime();
        return 0;
    }
    return 0;
}

static void needs_tick(void) {
    if (++hunger_clock >= 150) {
        hunger_clock = 0;
        if (life.hunger) life.hunger--;
        if (life.hunger == 6) MSG("HUNGRY");
        ui_hud();
    }
    if (++energy_clock >= 200) {
        energy_clock = 0;
        if (life.energy) life.energy--;
        if (life.energy == 6) MSG("TIRED");
        ui_hud();
    }
}

/* Reality below 50: the HUD lies for a moment; below 35 the street flickers like a cheap TV set */
static const palette_color_t street_tint[4] = {RGB(25, 18, 22), RGB(14, 6, 12), RGB(6, 2, 6), RGB(17, 20, 24)};
static uint8_t glitch;

static void reality_glitch(void) {
    if (gs.reality >= 50) return;
    if (glitch) {
        if (--glitch == 0) {
            far_restore_pal(1);
            ui_hud();
        }
        return;
    }
    if ((uint8_t)(sys_time * 7) == 3 && (frame & 3) == 0) {
        glitch = 8;
        if (gs.reality < 35) set_bkg_palette(1, 1, street_tint);
        strcpy(ui_text, "$#?%  &RE@L1TY");
        ui_hud_msg();
    }
}

static void report(void) {
    forge_tick++;
    forge_px = (uint8_t)(hero_x - cam_x);
    forge_py = (uint8_t)(hero_y - cam_y);
    forge_health = 3;
    forge_section = SECTION_WORLD;
}

uint8_t world_frame(uint8_t keys, uint8_t prev) BANKED {
    uint8_t press = (uint8_t)(keys & ~last_keys);
    uint8_t speed, i, moved = 0, s = 0;
    uint16_t nx, ny, fx, fy;
    lw_actor_t *a;
    (void)prev;
    last_keys = keys;

    /* ---- B next to a car gets in; driving replaces walking */
    if (!gta_driving && (press & J_B) && OUTDOOR(map_id) && gta_try_enter()) press = 0;
    /* ---- walking (B held runs, costs energy over time) */
    speed = (keys & J_B) && life.energy > 2 ? 2 : 1;
    if (gta_driving) speed = 0;
    for (i = 0; i < speed; i++) {
        nx = hero_x;
        ny = hero_y;
        if (keys & J_LEFT) {
            nx--;
            hero_dir = DIR_LEFT;
        } else if (keys & J_RIGHT) {
            nx++;
            hero_dir = DIR_RIGHT;
        }
        if (nx != hero_x && !blocked(nx, hero_y)) {
            hero_x = nx;
            moved = 1;
        }
        if (keys & J_UP) {
            ny--;
            if (!(keys & (J_LEFT | J_RIGHT))) hero_dir = DIR_UP;
        } else if (keys & J_DOWN) {
            ny++;
            if (!(keys & (J_LEFT | J_RIGHT))) hero_dir = DIR_DOWN;
        }
        if (ny != hero_y) {
            if (!blocked(hero_x, ny)) {
                hero_y = ny;
                moved = 1;
            } else if (ny < hero_y && (flags_at(hero_x, ny - 5) & MF_DOOR)) {
                s = try_door((uint8_t)(hero_x >> 4), (uint8_t)((ny - 5) >> 4));
                if (s) break;
            }
        }
    }
    if (moved) {
        hero_step++;
        /* exit mats and walk-on doors */
        if (!OUTDOOR(map_id)) {
            if (flags_at(hero_x + 4, hero_y) & MF_DOOR) s = try_door((uint8_t)((hero_x + 4) >> 4), (uint8_t)(hero_y >> 4));
            else if (flags_at(hero_x - 5, hero_y) & MF_DOOR) s = try_door((uint8_t)((hero_x - 5) >> 4), (uint8_t)(hero_y >> 4));
        }
        if (OUTDOOR(map_id) && (hero_y < 20 || hero_x < 20 || hero_y > (uint16_t)map_h * 16 - 40)) {
            story_edge((uint8_t)(hero_x >> 4), (uint8_t)(hero_y >> 4));
        }
    }
    if (s) {
        leave_world();
        return s;
    }

    /* ---- A: talk to whoever is in front, or use the thing in front (hold B and press A to punch) */
    if ((press & J_A) && !gta_driving) {
        fx = hero_x;
        fy = hero_y - 4;
        switch (hero_dir) {
        case DIR_UP: fy -= 12; break;
        case DIR_DOWN: fy += 12; break;
        case DIR_LEFT: fx -= 14; break;
        default: fx += 14; break;
        }
        a = actor_near(fx, fy + 4, 14);
        if ((keys & J_B) && gs.gun_on && OUTDOOR(map_id) && items_shoot()) {
            a = 0;      /* the pistol: a shot down the line you're facing */
        } else if (a && (keys & J_B) && (a->kind == A_PED || a->kind == A_COP)) {
            /* punch */
            a->kind = A_NONE;
            gta_crime(a->talk == 90 ? 2 : 1);
            sound_effect();
            MSG("POW");
            a = 0;
        } else if (a && a->kind == A_CAR && !a->talk) {
            a = 0;
        } else if (a) {
            /* face the hero */
            a->dir = hero_dir == DIR_UP ? DIR_DOWN : hero_dir == DIR_DOWN ? DIR_UP : hero_dir == DIR_LEFT ? DIR_RIGHT : DIR_LEFT;
            actors_draw(hero_step);
            story_talk(a);
            if (world_reload) {
                world_mark_here();
                leave_world();
                return exit_section();
            }
        } else {
            uint8_t c = far_cell((uint8_t)(fx >> 4), (uint8_t)(fy >> 4));
            if (c != 0xFF && (meta_flags[c] & (MF_USE | MF_DOOR))) {
                s = (meta_flags[c] & MF_DOOR) ? try_door((uint8_t)(fx >> 4), (uint8_t)(fy >> 4))
                                               : story_use((uint8_t)(fx >> 4), (uint8_t)(fy >> 4), c);
            }
        }
    }
    if (!s && world_reload) {
        world_mark_here();
        leave_world();
        return exit_section();
    }
    if (!s && (press & J_START)) {
        world_mark_here();
        s = SECTION_PAUSE;
    }
    if (s) {
        if (s != SECTION_WORLD) leave_world();
        return s;
    }
    reality_glitch();

    s = gta_update(keys, press);
    if (!s) s = ch8_tick();
    if (s) {
        leave_world();
        return s;
    }
    actors_update();
    camera_update();
    actors_draw(hero_step);
    needs_tick();
    ui_hud_tick();
    if (frame % 60 == 0) ui_hud();
    sound_music(frame);
    frame++;
    report();
    return SECTION_WORLD;
}
