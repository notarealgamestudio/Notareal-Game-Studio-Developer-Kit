/* Built with love and passion on retroable.dev */
#pragma bank 255

#include <gb/gb.h>
#include <stdint.h>

#include "art.h"
#include "lw/lw.h"
#include "probe.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/player.h"
#include "shared/sound.h"
#include "lw/gen_music.h"
#include "shared/style.h"

static const uint8_t town_bits[54] = {
    0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0x80, 0x1F, 0xF0, 0xF9, 0x2F, 0xF0,
    0x81, 0x2F, 0xF0, 0x80, 0x0F, 0xF0, 0xF9, 0xFF, 0x30, 0xE0, 0x78, 0x10, 0xE0, 0x00, 0x10, 0x00, 0x03, 0x80,
    0x00, 0x03, 0x80, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0,
};
static const uint8_t shelf_x[4] = {7, 7, 10, 10};
static const uint8_t shelf_y[4] = {5, 6, 5, 6};
static const uint16_t shirts[4] = {0x137F, 0x52C2, 0x0DDF, 0x4D7F};
static const char *const hints[13][3] = {
    {"HEY", "NEED A", "HINT. B"},
    {"CATCH", "THE", "THIEF"},
    {"SERVE", "THE", "CUSTOMER"},
    {"STOCK", "EMPTY", "SHELVES"},
    {"ORDER", "BOXES AT", "CRATE"},
    {"GO EAT", "AT THE", "TACOS"},
    {"REST", "ON THE", "BENCH"},
    {"MEET", "THE", "NEIGHBOR"},
    {"LIFT", "AT THE", "GYM"},
    {"PLAY", "DAYDREAM", "V 4 BOSS"},
    {"SHARMA", "GOT HIT.", "SEE HIM"},
    {"CATCH 3", "THIEVES", "FOR HIM"},
    {"MANDIR", "PAST THE", "CLINIC"},
};

#define C_OFF 0
#define C_WALK 1
#define C_BROWSE 2
#define C_WAIT 3
#define C_OUT 4

typedef struct {
    uint8_t state, x, y, timer, fig, top, bottom, shelf, happy, next, mh;
    uint16_t patience;
    uint8_t way[12];
    uint8_t at;
} shopper_t;

static shopper_t shoppers[2];
static uint8_t stock[4];
static uint8_t frame;
static uint8_t phone_sel;
static uint8_t thief_timer;
static uint8_t thief_at;
static uint8_t thief_way[10];
static rt_actor_t *thief;
static rt_actor_t *folk[3];
static uint8_t heart_timer;
static uint8_t heart_who;
static uint8_t seeded;

static void report(void) {
    forge_tick++;
    forge_px = player_x;
    forge_py = player_y;
    forge_health = 3;
    forge_enemies = rt_count(RT_ENEMY);
    forge_shots = 0;
    forge_kills = rt_stats.kills;
    forge_objective = life_friends();
}

static void draw_shelf(uint8_t i) {
    uint8_t s = stock[i];
    /* the right-hand shelves carry Moonlight Holler Farms produce */
    if (i >= 2) {
        set_bkg_tile_xy(shelf_x[i], shelf_y[i], s >= 3 ? T_MH3 : s ? T_MH1 : T_SHELF0);
        return;
    }
    set_bkg_tile_xy(shelf_x[i], shelf_y[i], s >= 3 ? T_SHELF3 : s ? T_SHELF1 : T_SHELF0);
}

static void draw_phone(void) {
    uint8_t row[7];
    uint8_t i;
    uint8_t j;
    VBK_REG = 1;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 7; j++) {
            row[j] = (uint8_t)(i == phone_sel ? 0x0F : 0x07);
        }
        set_bkg_tiles(12, (uint8_t)(14 + i), 7, 1, row);
    }
    VBK_REG = 0;
}

static void steve_says(uint8_t hint) {
    style_text(3, 15, hints[hint][0], 6);
    style_text(1, 16, hints[hint][1], 8);
    style_text(1, 17, hints[hint][2], 8);
}

static uint8_t pick_hint(void) {
    uint8_t i;
    if (thief) {
        return 1;
    }
    if (story_stage >= 1 && story_stage <= 3) {
        return (uint8_t)(9 + story_stage);
    }
    for (i = 0; i < 2; i++) {
        if (shoppers[i].state == C_WAIT) {
            return 2;
        }
    }
    for (i = 0; i < 4; i++) {
        if (!stock[i]) {
            return life.boxes ? 3 : 4;
        }
    }
    if (life.hunger < 8) {
        return 5;
    }
    if (life.energy < 8) {
        return 6;
    }
    if (life_friends() < 3) {
        return 7;
    }
    return life.fitness < 16 ? 8 : 9;
}

static uint8_t walk(uint8_t *x, uint8_t *y, const uint8_t *way, uint8_t *at) {
    uint8_t tx = CELL_X(way[*at]);
    uint8_t ty = CELL_Y(way[*at + 1]);
    if (*x != tx) {
        *x += *x < tx ? 1 : -1;
    } else if (*y != ty) {
        *y += *y < ty ? 1 : -1;
    } else {
        *at += 2;
        return way[*at] == 255;
    }
    return 0;
}

static void set_way(uint8_t *way, const uint8_t *from, uint8_t count) {
    uint8_t i;
    for (i = 0; i < count; i++) {
        way[i] = from[i];
    }
}

static void shopper_leave(shopper_t *c, uint8_t happy) {
    static const uint8_t out[] = {0, 7, 5, 7, 5, 10, 0, 10, 255};
    set_way(c->way, out, sizeof(out));
    c->way[0] = (uint8_t)((uint8_t)(c->x - 8) >> 3);
    c->at = 0;
    c->happy = happy;
    c->state = C_OUT;
    if (!happy) {
        life_rep(-1);
    }
}

static uint8_t register_busy(void) {
    uint8_t i;
    for (i = 0; i < 2; i++) {
        if (shoppers[i].state != C_OFF && shoppers[i].next == 2 && shoppers[i].state != C_OUT) {
            return 1;
        }
    }
    return 0;
}

static void shopper_queue(shopper_t *c) {
    uint8_t spot = register_busy() ? 4 : 2;
    c->way[0] = (uint8_t)((uint8_t)(c->x - 8) >> 3);
    c->way[1] = 7;
    c->way[2] = spot;
    c->way[3] = 7;
    c->way[4] = spot;
    c->way[5] = 6;
    c->way[6] = 255;
    c->at = 0;
    c->next = spot;
    c->state = C_WALK;
}

static void shopper_enter(shopper_t *c) {
    static const uint8_t in[] = {3, 10, 5, 10, 5, 7, 8, 7, 8, 6, 255};
    set_way(c->way, in, sizeof(in));
    c->way[6] = c->way[8] = (uint8_t)(c->shelf ? 9 : 8);
    c->x = CELL_X(0);
    c->y = CELL_Y(10);
    c->at = 0;
    c->next = 0;
    c->state = C_WALK;
}

static void shopper_update(shopper_t *c) {
    uint8_t s;
    switch (c->state) {
    case C_OFF:
        if (--c->timer == 0) {
            shopper_enter(c);
        }
        break;
    case C_WALK:
        if (walk(&c->x, &c->y, c->way, &c->at)) {
            if (c->next == 0) {
                c->state = C_BROWSE;
                c->timer = 90;
            } else {
                c->state = C_WAIT;
            }
        }
        break;
    case C_BROWSE:
        if (--c->timer == 0) {
            s = (uint8_t)(c->shelf * 2);
            if (!stock[s] && stock[s + 1]) {
                s++;
            }
            if (!stock[s]) {
                life_msg("NO STOCK");
                shopper_leave(c, 0);
            } else if (life.price > 6 && s < 2 && (rt_random() & 3) == 0) {
                /* nobody haggles over Moonlight Holler produce */
                life_msg("PRICEY");
                shopper_leave(c, 0);
            } else {
                c->mh = (uint8_t)(s >= 2);
                if (c->mh) {
                    life_msg("MH FRESH");
                }
                stock[s]--;
                draw_shelf(s);
                shopper_queue(c);
            }
        }
        break;
    case C_WAIT:
        if (c->next == 4 && !register_busy()) {
            c->way[0] = 2;
            c->way[1] = 6;
            c->way[2] = 255;
            c->at = 0;
            c->next = 2;
            c->state = C_WALK;
        } else if (--c->patience == 0) {
            life_msg("LEFT MAD");
            shopper_leave(c, 0);
        }
        break;
    case C_OUT:
        if (walk(&c->x, &c->y, c->way, &c->at)) {
            c->state = C_OFF;
            c->timer = (uint8_t)(120 + (rt_random() & 127));
            c->patience = 1500;
        }
        break;
    }
}

static void thief_update(void) {
    static const uint8_t run[] = {11, 7, 5, 7, 5, 10, 0, 10, 255};
    uint8_t x;
    uint8_t y;
    if (!thief) {
        if (--thief_timer == 0) {
            thief = rt_spawn_actor(RT_ENEMY, CELL_X(11), CELL_Y(7), FIG_THIEF);
            set_way(thief_way, run, sizeof(run));
            thief_at = 0;
            if (stock[3]) {
                stock[3]--;
                draw_shelf(3);
            }
        }
        return;
    }
    if (rt_near(rt_player(), thief, 12)) {
        rt_kill(thief);
        thief = 0;
        thief_timer = 240;
        if (rt_stats.kills < 255) {
            rt_stats.kills++;
        }
        life_add(5);
        life_rep(2);
        life_msg("CAUGHT");
        sound_chime();
        return;
    }
    if (frame % 3 == 0) {
        return;
    }
    x = thief->x;
    y = thief->y;
    if (walk(&x, &y, thief_way, &thief_at)) {
        rt_kill(thief);
        thief = 0;
        thief_timer = 240;
        life.money = life.money > 8 ? life.money - 8 : 0;
        life_rep(-2);
        life_msg("STOLEN");
        return;
    }
    thief->x = x;
    thief->y = y;
}

static void use_things(void) {
    uint8_t i;
    shopper_t *c;
    for (i = 0; i < 3; i++) {
        if (rt_near(rt_player(), folk[i], 16)) {
            life_talk(i);
            heart_who = i;
            heart_timer = 90;
            return;
        }
    }
    if (player_near(2, 5) || player_near(3, 5)) {
        for (i = 0; i < 2; i++) {
            c = &shoppers[i];
            if (c->state == C_WAIT && c->next == 2) {
                life_add((uint8_t)(life.price + (c->mh ? 3 : 0)));
                life_rep(c->mh ? 2 : 1);
                life_msg(c->mh ? "MH SOLD" : "SOLD");
                sound_chime();
                shopper_leave(c, 1);
                return;
            }
        }
        life.price = life.price == 3 ? 5 : life.price == 5 ? 8 : 3;
        life_msg("PRICE");
        return;
    }
    for (i = 0; i < 4; i++) {
        if (player_near(shelf_x[i], shelf_y[i]) && stock[i] < 3) {
            if (life.boxes) {
                life.boxes--;
                stock[i] = 3;
                draw_shelf(i);
                life_msg("STOCKED");
            } else {
                life_msg("NO BOXES");
            }
            return;
        }
    }
    if (player_near(11, 4)) {
        if (life_pay(10)) {
            life.boxes = life.boxes > 95 ? 99 : life.boxes + 4;
            life_msg("ORDERED");
        }
    } else if (player_near(1, 10) || player_near(2, 10)) {
        if (life_pay(4)) {
            life.hunger = LIFE_MAX;
            life_msg("YUM TACO");
        }
    } else if (player_near(9, 9) || player_near(10, 9)) {
        if (life_pay(12)) {
            life.shirt = (uint8_t)((life.shirt + 1) & 3);
            set_sprite_palette_entry(0, 3, shirts[life.shirt]);
            life_msg("NEWSHIRT");
        }
    } else if (player_near(11, 9) || player_near(12, 9)) {
        life.energy = life.energy > LIFE_MAX - 8 ? LIFE_MAX : life.energy + 8;
        life_msg("RESTED");
    }
}

static void draw_all(void) {
    uint8_t slot;
    uint8_t i;
    shopper_t *c;
    slot = style_fig(0, player_x, player_y, (player_step & 8) ? FIG_WALK : FIG_AUSTIN, 0, 1);
    if (thief) {
        slot = style_fig(slot, thief->x, thief->y, FIG_THIEF, 4, 5);
    }
    for (i = 0; i < 2; i++) {
        c = &shoppers[i];
        if (c->state == C_OFF) {
            continue;
        }
        slot = style_fig(slot, c->x, c->y, c->fig, c->top, c->bottom);
        if ((c->state == C_OUT && !c->happy) || (c->state == C_WAIT && c->patience < 400 && (frame & 16))) {
            slot = style_icon(slot, c->x, (uint8_t)(c->y - 16), ICON_ALERT, 4);
        }
    }
    slot = style_fig(slot, folk[0]->x, folk[0]->y, FIG_MAYA, 2, 6);
    slot = style_fig(slot, folk[1]->x, folk[1]->y, FIG_LEO, 7, 7);
    slot = style_fig(slot, folk[2]->x, folk[2]->y, FIG_RAY, 0, 1);
    if (heart_timer) {
        heart_timer--;
        slot = style_icon(slot, folk[heart_who]->x, (uint8_t)(folk[heart_who]->y - 18), ICON_HEART, 2);
    }
    style_hide(slot);
}

void town_enter(void) BANKED {
    sound_song(SONG_STORE);
    uint8_t i;
    life_init();
    rt_scene_enter();
    style_screen(town_map, town_attr, town_bg_pal, spr_pal);
    set_sprite_palette_entry(0, 3, shirts[life.shirt]);
    player_grid(town_bits);
    player_place(life.town_x, life.town_y);
    folk[0] = rt_spawn_actor(RT_NPC, CELL_X(7), CELL_Y(10), FIG_MAYA);
    folk[1] = rt_spawn_actor(RT_NPC, CELL_X(14), CELL_Y(10), FIG_LEO);
    folk[2] = rt_spawn_actor(RT_NPC, CELL_X(18), CELL_Y(10), FIG_RAY);
    if (!seeded) {
        seeded = 1;
        stock[0] = 3;
        stock[1] = 1;
        stock[2] = 3;
        stock[3] = 0;
    }
    for (i = 0; i < 4; i++) {
        draw_shelf(i);
    }
    shoppers[0].fig = FIG_GIRL;
    shoppers[0].top = 2;
    shoppers[0].bottom = 3;
    shoppers[0].shelf = 0;
    shoppers[0].state = C_WAIT;
    shoppers[0].next = 2;
    shoppers[0].x = CELL_X(2);
    shoppers[0].y = CELL_Y(6);
    shoppers[0].patience = 1500;
    shoppers[1].fig = FIG_SHOPPER;
    shoppers[1].top = 7;
    shoppers[1].bottom = 7;
    shoppers[1].shelf = 1;
    shoppers[1].state = C_BROWSE;
    shoppers[1].next = 0;
    shoppers[1].x = CELL_X(9);
    shoppers[1].y = CELL_Y(6);
    shoppers[1].timer = 200;
    shoppers[1].patience = 1500;
    thief = 0;
    thief_timer = 40;
    phone_sel = 0;
    heart_timer = 0;
    life_talking = 0;
    frame = 0;
    draw_phone();
    steve_says(0);
    life_hud();
    draw_all();
    report();
    if (_cpu == CGB_TYPE) life_msg("TO CITY");   /* hint: walk off either end of the street to leave */
}

uint8_t town_frame(uint8_t keys, uint8_t prev) BANKED {
    if (_cpu == CGB_TYPE && (keys & J_START) && !(prev & J_START) && !life_talking) {
        return SECTION_PAUSE;   /* pause menu: save at the back-office cot, options, journal */
    }
    uint8_t i;
    (void)prev;
    rt_frame_begin(keys);
    if (!life_talk_update()) {
        player_update();
        if (rt_pressed(RT_A)) {
            use_things();
        }
        if (rt_pressed(RT_SELECT)) {
            phone_sel = (uint8_t)((phone_sel + 1) & 3);
            draw_phone();
        }
        if (rt_pressed(RT_B)) {
            life.town_x = player_x;
            life.town_y = player_y;
            if (phone_sel == 0) {
                steve_says(pick_hint());
                life_msg("STEVE");
                sound_chime();
            } else if (phone_sel == 1) {
                return SECTION_DAYDREAM;
            } else if (phone_sel == 2) {
                return SECTION_GYM;
            } else if (_cpu == CGB_TYPE) {
                /* Explore Town: out the shop door into Lakewood */
                world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_STORE_DOOR_X, SPOT_LAKEWOOD_STORE_DOOR_Y + 1);
                world_active = 1;
                return SECTION_WORLD;
            } else {
                player_move(CELL_X(5), CELL_Y(10));
                life_msg("OFF WORK");
            }
        }
        /* walk off either end of the street (or down at its curb): out into Lakewood (the phone's TOWN does the same) */
        if (_cpu == CGB_TYPE && (uint8_t)((uint8_t)(player_y - 16) >> 3) >= 11 &&
            (((keys & J_DOWN) && player_solid(player_x, (uint8_t)(player_y + 6))) ||
             ((keys & J_LEFT) && player_x <= 17) || ((keys & J_RIGHT) && player_x >= 150))) {
            life.town_x = player_x;
            life.town_y = (uint8_t)(player_y - 4);
            world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_STORE_DOOR_X, SPOT_LAKEWOOD_STORE_DOOR_Y + 1);
            world_active = 1;
            return SECTION_WORLD;
        }
        if (player_y <= CELL_Y(8) + 2 && player_x >= CELL_X(16) && player_x <= CELL_X(17)) {
            life.town_x = CELL_X(16);
            life.town_y = CELL_Y(10);
            return SECTION_GYM;
        }
    }
    for (i = 0; i < 2; i++) {
        shopper_update(&shoppers[i]);
    }
    thief_update();
    if ((frame & 15) == 4) {
        style_anim(ANIM_FIRST, 6, (frame & 16) ? anim_b_tiles : bg_tiles + ANIM_FIRST * 16);
    } else if ((frame & 15) == 12) {
        style_anim(ANIM_WALK, 3, (frame & 16) ? anim_b_tiles + 96 : bg_tiles + ANIM_WALK * 16);
    }
    if (rt_pressed(RT_A)) {
        sound_effect();
    }
    life_tick(frame);
    sound_music(frame);
    frame++;
    rt_frame_end();
    draw_all();
    report();
    return SECTION_TOWN;
}
