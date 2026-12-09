/* Chapter 6, "Deconstructing the Game": the GTA layer (design doc v2, section 7).
 *
 *  - traffic follows the lane metatiles and takes right turns at intersections
 *  - B next to a car gets in (or carjacks it); B again gets out; A held = faster
 *  - crimes raise Watched stars ("attention"); stars fade with time, faster indoors
 *  - at 2+ stars cops chase on foot; caught = BUSTED (lose a quarter of your cash, wake up at the PD)
 *  - missions: marker, task, MISSION PASSED card ("SYSTEM REINFORCED" / "FOR WHOM?")
 */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/life.h"
#include "shared/sound.h"
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
#endif

#define TALK_PICKUP 200
#define HEAT_OUTSIDE 600
#define HEAT_INSIDE 150

uint8_t gta_driving;
uint8_t gta_dani_hit;
static uint16_t heat;
static uint8_t seed = 0x3C;
static uint8_t tick;
static uint16_t pickup_x, pickup_y;
static uint8_t pickup_dir;

static uint8_t rnd(void) {
    seed ^= (uint8_t)(seed << 3);
    seed ^= (uint8_t)(seed >> 5);
    seed ^= (uint8_t)(seed << 1);
    seed += (uint8_t)sys_time;
    return seed;
}

static uint16_t dist(uint16_t a, uint16_t b) { return a > b ? a - b : b - a; }

static uint8_t flags_at(uint16_t x, uint16_t y) {
    uint8_t c = far_cell((uint8_t)(x >> 4), (uint8_t)(y >> 4));
    return c == 0xFF ? MF_SOLID : meta_flags[c];
}

static uint8_t hard(uint16_t x, uint16_t y) { return (uint8_t)((flags_at(x, y) & (MF_SOLID | MF_WATER)) != 0); }

static uint8_t car_blocked(uint16_t x, uint16_t y, uint8_t dir) {
    uint8_t hw = (dir == DIR_LEFT || dir == DIR_RIGHT) ? 13 : 6;
    uint8_t hh = (dir == DIR_LEFT || dir == DIR_RIGHT) ? 6 : 13;
    if (x < 16 || y < 16) return 1;
    return (uint8_t)(hard(x - hw, y - hh) || hard(x + hw, y - hh) || hard(x - hw, y + hh) || hard(x + hw, y + hh));
}

static uint8_t lane_dir(uint8_t f) {
    if (!(f & MF_ROAD) || (f & MF_LANEX)) return 0xFF;
    switch (f & MF_LANE_MASK) {
    case LANE_E: return DIR_RIGHT;
    case LANE_W: return DIR_LEFT;
    case LANE_N: return DIR_UP;
    default: return DIR_DOWN;
    }
}

static uint8_t right_of(uint8_t d) {
    switch (d) {
    case DIR_RIGHT: return DIR_DOWN;
    case DIR_DOWN: return DIR_LEFT;
    case DIR_LEFT: return DIR_UP;
    default: return DIR_RIGHT;
    }
}

static void step(uint16_t *x, uint16_t *y, uint8_t d) {
    switch (d) {
    case DIR_RIGHT: (*x)++; break;
    case DIR_LEFT: (*x)--; break;
    case DIR_UP: (*y)--; break;
    default: (*y)++; break;
    }
}

/* ---------------------------------------------------------------- Watched */
void gta_crime(uint8_t stars) BANKED {
    uint8_t w;
    if (gs.probation) stars++;      /* on probation the police pay more attention */
    w = (uint8_t)(gs.watched + stars);
    gs.watched = w > 5 ? 5 : w;
    heat = 0;
    ui_hud();
}

static void heat_tick(void) {
    if (!gs.watched) return;
    if (++heat >= (OUTDOOR(map_id) ? (gs.probation ? HEAT_OUTSIDE * 2 : HEAT_OUTSIDE) : HEAT_INSIDE)) {
        heat = 0;
        gs.watched--;
        ui_hud();
    }
}

/* ---------------------------------------------------------------- traffic */
static uint8_t count(uint8_t kind, uint8_t moving) {
    uint8_t i, n = 0;
    for (i = 0; i < ACTORS; i++) {
        if (actors[i].kind == kind && (!moving || actors[i].speed)) n++;
    }
    return n;
}

static void spawn_traffic(void) {
    uint8_t tries, cx, cy, d, f;
    lw_actor_t *a;
    if (!OUTDOOR(map_id) || count(A_CAR, 1) >= 4) return;
    for (tries = 0; tries < 6; tries++) {
        /* a lane cell on the edge just outside the view */
        cx = (uint8_t)(cam_x >> 4);
        cy = (uint8_t)(cam_y >> 4);
        if (rnd() & 1) {
            cx = (uint8_t)(cx + (rnd() % 12) - 1);
            cy = (uint8_t)((rnd() & 1) ? cy - 1 : cy + 9);
        } else {
            cx = (uint8_t)((rnd() & 1) ? cx - 1 : cx + 11);
            cy = (uint8_t)(cy + (rnd() % 10) - 1);
        }
        f = far_cell(cx, cy);
        if (f == 0xFF) continue;
        d = lane_dir(meta_flags[f]);
        if (d == 0xFF) continue;
        a = actor_add(A_CAR, (uint16_t)cx * 16 + 8, (uint16_t)cy * 16 + 8, (uint8_t)((rnd() & 1) ? SPAL_CAR_A : SPAL_CAR_B), 0);
        if (a) {
            a->dir = d;
            a->speed = 1;
        }
        return;
    }
}

static void traffic_move(lw_actor_t *a) {
    uint8_t f, d;
    uint16_t nx, ny;
    if ((a->x & 15) == 8 && (a->y & 15) == 8) {
        f = flags_at(a->x, a->y);
        if (!(f & MF_ROAD)) {
            a->kind = A_NONE;
            return;
        }
        d = lane_dir(f);
        if (d != 0xFF) {
            a->dir = d;
            a->timer = 0;
        } else if (!a->timer) {
            /* first cell of an intersection: sometimes take the right turn */
            a->timer = 1;
            d = right_of(a->dir);
            nx = a->x;
            ny = a->y;
            step(&nx, &ny, d);
            step(&nx, &ny, d);
            if ((rnd() % 3) == 0 && (flags_at(nx + (d == DIR_RIGHT ? 8 : 0), ny + (d == DIR_DOWN ? 8 : 0)) & MF_ROAD)) {
                a->dir = d;
            }
        }
    }
    nx = a->x;
    ny = a->y;
    step(&nx, &ny, a->dir);
    /* don't drive into Austin when he's on foot */
    if (!gta_driving && dist(nx, hero_x) < 18 && dist(ny, hero_y) < 14) return;
    a->x = nx;
    a->y = ny;
    if (dist(a->x, hero_x) > 240 || dist(a->y, hero_y) > 200) a->kind = A_NONE;
}

/* ---------------------------------------------------------------- driving */
static void knock_people(lw_actor_t *car) {
    uint8_t i;
    for (i = 0; i < ACTORS; i++) {
        lw_actor_t *p = &actors[i];
        if (p->kind == A_STORY && p->talk == 11 && dist(p->x, car->x) < 14 && dist(p->y, car->y) < 12) {
            p->kind = A_NONE;
            gta_dani_hit = 1;
            continue;
        }
        if ((p->kind == A_PED || p->kind == A_COP) && dist(p->x, car->x) < 14 && dist(p->y, car->y) < 12) {
            p->kind = A_NONE;
            gta_crime(1);
            sound_effect();
            strcpy(ui_text, "HIT AND RUN");
            ui_hud_msg();
        }
    }
}

static void drive(uint8_t keys) {
    lw_actor_t *car = &actors[gta_driving - 1];
    uint8_t want = 0xFF, i, speed;
    uint16_t nx, ny;
    if (keys & J_LEFT) want = DIR_LEFT;
    else if (keys & J_RIGHT) want = DIR_RIGHT;
    else if (keys & J_UP) want = DIR_UP;
    else if (keys & J_DOWN) want = DIR_DOWN;
    if (want == 0xFF) return;
    if (want != car->dir && !car_blocked(car->x, car->y, want)) car->dir = want;
    speed = (uint8_t)(((keys & J_A) ? 3 : 2) + (FLAG(F_BET_TEO) ? 1 : 0));   /* Teo's garage pass */
    for (i = 0; i < speed; i++) {
        nx = car->x;
        ny = car->y;
        step(&nx, &ny, car->dir);
        if (car_blocked(nx, ny, car->dir)) break;
        car->x = nx;
        car->y = ny;
    }
    knock_people(car);
    hero_x = car->x;
    hero_y = car->y;
}

static void get_out(void) {
    lw_actor_t *car = &actors[gta_driving - 1];
    static const int8_t off[4][2] = {{0, 20}, {0, -16}, {-22, 4}, {22, 4}};
    uint8_t i;
    for (i = 0; i < 4; i++) {
        uint16_t x = (uint16_t)(car->x + off[i][0]);
        uint16_t y = (uint16_t)(car->y + off[i][1]);
        if (!hard(x - 5, y - 5) && !hard(x + 4, y - 5) && !hard(x - 5, y) && !hard(x + 4, y)) {
            hero_x = x;
            hero_y = y;
            break;
        }
    }
    if (car->talk == TALK_PICKUP) {
        pickup_x = car->x;
        pickup_y = car->y;
        pickup_dir = car->dir;
    }
    car->speed = 0;
    gta_driving = 0;
    hero_dir = DIR_DOWN;
}

uint8_t gta_try_enter(void) BANKED {
    uint8_t i;
    for (i = 0; i < ACTORS; i++) {
        lw_actor_t *c = &actors[i];
        if (c->kind != A_CAR || dist(c->x, hero_x) > 24 || dist(c->y, hero_y) > 22) continue;
        if (c->talk && c->talk != TALK_PICKUP) {
            SAY("", "Locked. Nobody inside. Or nobody you can see.");
            return 0;
        }
        if (c->talk != TALK_PICKUP) {
            gta_crime(c->speed ? 2 : 1);
            strcpy(ui_text, c->speed ? "CARJACKED" : "STOLEN");
            ui_hud_msg();
        }
        c->speed = 0;
        gta_driving = (uint8_t)(i + 1);
        sound_chime();
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- cops */
static void spawn_cop(void) {
    uint8_t tries;
    uint16_t x, y;
    for (tries = 0; tries < 4; tries++) {
        x = cam_x + ((rnd() & 1) ? 168 : 0) - 4;
        y = cam_y + (uint16_t)(rnd() % 128) + 8;
        if (rnd() & 1) {
            x = cam_x + (uint16_t)(rnd() % 150) + 5;
            y = cam_y + ((rnd() & 1) ? 140 : 4);
        }
        x = (x & 0xFFF0) | 8;
        y = (y & 0xFFF0) | 12;
        if (hard(x, y)) continue;
        actor_add(A_COP, x, y, SPAL_COP, 90);
        return;
    }
}

static uint8_t busted(void) {
    if (gta_driving) get_out();
    strcpy(ui_text, "BUSTED.||POLICING AS A|GAME MECHANIC.");
    text_card(1);
    life.money -= life.money / 4;
    gs.watched = 0;
    heat = 0;
    if (FLAG(F_M2_ACTIVE)) {
        gs.flags[F_M2_ACTIVE >> 3] &= (uint8_t)~(1 << (F_M2_ACTIVE & 7));
        strcpy(ui_text, "MISSION FAILED||Talk to Price again|to retry.");
        text_card(0);
    }
    ch8_busted();
    if (IN_ATLANTA(map_id)) {
        /* APD drops you off downtown, not in Lakewood */
        world_place(MAP_ATLANTA, SPOT_ATLANTA_HOTEL_DOOR_X, SPOT_ATLANTA_HOTEL_DOOR_Y + 2);
    } else {
        world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_PD_DOOR_X, SPOT_LAKEWOOD_PD_DOOR_Y + 1);
    }
    return SECTION_RELOAD;
}

static uint8_t cops(void) {
    uint8_t i, want;
    lw_actor_t *c;
    if (!OUTDOOR(map_id)) return 0;
    want = gs.watched >= 2 ? (uint8_t)(gs.watched - 1) : 0;
    if (want > 3) want = 3;
    if (count(A_COP, 0) < want && (tick & 63) == 0) spawn_cop();
    for (i = 0; i < ACTORS; i++) {
        c = &actors[i];
        if (c->kind != A_COP) continue;
        if (!want) {
            c->kind = A_NONE;
            continue;
        }
        if ((tick & 1) && gs.watched < 4) continue;   /* fast cops at 4+ stars */
        {
            uint16_t nx = c->x, ny = c->y;
            uint16_t dx = dist(c->x, hero_x), dy = dist(c->y, hero_y);
            if (dx > dy) {
                nx = c->x < hero_x ? c->x + 1 : c->x - 1;
                c->dir = c->x < hero_x ? DIR_RIGHT : DIR_LEFT;
            } else {
                ny = c->y < hero_y ? c->y + 1 : c->y - 1;
                c->dir = c->y < hero_y ? DIR_DOWN : DIR_UP;
            }
            if (!hard(nx, ny)) {
                c->x = nx;
                c->y = ny;
                c->step++;
            } else if (dx > dy) {
                ny = c->y < hero_y ? c->y + 1 : c->y - 1;
                if (!hard(c->x, ny)) c->y = ny;
            } else {
                nx = c->x < hero_x ? c->x + 1 : c->x - 1;
                if (!hard(nx, c->y)) c->x = nx;
            }
        }
        if (!gta_driving && dist(c->x, hero_x) < 9 && dist(c->y, hero_y) < 7) {
            if (gs.armor) {
                /* body armour: you take the tackle and shove free */
                gs.armor--;
                c->kind = A_NONE;
                strcpy(ui_text, gs.armor ? "ARMOUR HELD" : "ARMOUR BROKE");
                ui_hud_msg();
                sound_effect();
                continue;
            }
            return busted();
        }
        if (dist(c->x, hero_x) > 260 || dist(c->y, hero_y) > 220) c->kind = A_NONE;
    }
    return 0;
}

/* ---------------------------------------------------------------- missions */
static uint16_t target_x, target_y;
static uint8_t target_on;

static void aim(void) {
    target_on = 0;
    if (map_id != MAP_LAKEWOOD) return;
    if (FLAG(F_M1_ACTIVE)) {
        target_x = (uint16_t)SPOT_LAKEWOOD_SHARMA_LOT_X * 16 + 8;
        target_y = (uint16_t)SPOT_LAKEWOOD_SHARMA_LOT_Y * 16 + 8;
        target_on = 1;
    } else if (FLAG(F_M2_ACTIVE)) {
        target_x = (uint16_t)SPOT_LAKEWOOD_VANE_DOOR_X * 16 + 8;
        target_y = (uint16_t)(SPOT_LAKEWOOD_VANE_DOOR_Y + 1) * 16 + 8;
        target_on = 1;
    }
}

uint8_t gta_draw_marker(uint8_t slot) BANKED {
    int16_t sx, sy;
    if (!target_on || slot > 39) return slot;
    sx = (int16_t)(target_x - cam_x) - 4;
    sy = (int16_t)(target_y - cam_y) - 20 + ((tick >> 3) & 3);
    if (sx < -8 || sx >= 160 || sy < -16 || sy >= 136) {
        shadow_OAM[slot].y = 0;
    } else {
        shadow_OAM[slot].x = (uint8_t)(sx + 8);
        shadow_OAM[slot].y = (uint8_t)(sy + 16);
        shadow_OAM[slot].tile = SPR_MARKER;
        shadow_OAM[slot].prop = SPAL_AUSTIN;
    }
    return (uint8_t)(slot + 1);
}

static uint8_t passed(const char *card, uint8_t cash) {
    if (gta_driving) get_out();
    strcpy(ui_text, card);
    text_card(0);
    life_add(cash);
    sound_chime();
    world_mark_here();
    sv_autosave();
    return SECTION_RELOAD;
}

static uint8_t missions(void) {
    uint8_t near;
    aim();
    if (!target_on) return 0;
    near = (uint8_t)(dist(hero_x, target_x) < 20 && dist(hero_y, target_y) < 20);
    if (!near) return 0;
    if (FLAG(F_M1_ACTIVE)) {
        if (!gta_driving || actors[gta_driving - 1].talk != TALK_PICKUP) {
            strcpy(ui_text, "BRING THE PICKUP");
            ui_hud_msg();
            return 0;
        }
        gs.flags[F_M1_ACTIVE >> 3] &= (uint8_t)~(1 << (F_M1_ACTIVE & 7));
        FLAG_SET(F_M1_DONE);
        FLAG_SET(F_SCRIPT_LAYER);
        rep_add(FAC_HDL, 5);
        return passed("MISSION PASSED||SYSTEM REINFORCED.||+$50", 50);
    }
    gs.flags[F_M2_ACTIVE >> 3] &= (uint8_t)~(1 << (F_M2_ACTIVE & 7));
    FLAG_SET(F_M2_DONE);
    rep_add(FAC_LEDGER, 10);
    return passed("MISSION PASSED||FOR WHOM?||+$80", 80);
}

/* ---------------------------------------------------------------- per frame */
void gta_map_changed(void) BANKED {
    uint8_t i;
    if (gta_driving) {
        /* a full reload while driving leaves the pickup where it was */
        lw_actor_t *c = &actors[gta_driving - 1];
        if (c->talk == TALK_PICKUP) {
            pickup_x = c->x;
            pickup_y = c->y;
            pickup_dir = c->dir;
        }
    }
    gta_driving = 0;
    for (i = 0; i < ACTORS; i++) {
        if (actors[i].kind == A_COP) actors[i].kind = A_NONE;
    }
    if (map_id == MAP_LAKEWOOD && gs.chapter >= 6) {
        lw_actor_t *p;
#ifdef HOST
        if (getenv("LW_PICKUP")) {
            int px, py, pd;
            sscanf(getenv("LW_PICKUP"), "%d %d %d", &px, &py, &pd);
            pickup_x = (uint16_t)px;
            pickup_y = (uint16_t)py;
            pickup_dir = (uint8_t)pd;
            unsetenv("LW_PICKUP");
        }
#endif
        if (!pickup_x) {
            pickup_x = (uint16_t)SPOT_LAKEWOOD_PICKUP_X * 16 + 8;
            pickup_y = (uint16_t)SPOT_LAKEWOOD_PICKUP_Y * 16 + 8;
            pickup_dir = DIR_UP;
        }
        p = actor_add(A_CAR, pickup_x, pickup_y, SPAL_CAR_B, TALK_PICKUP);
        if (p) p->dir = pickup_dir;
    }
    aim();
}

/* "B: DRIVE" in the HUD when Austin walks up to a car he can take */
static uint8_t near_car;
static void car_prompt(void) {
    uint8_t i, n = 0;
    if (gta_driving || (tick & 15) != 3) return;
    for (i = 0; i < ACTORS; i++) {
        lw_actor_t *c = &actors[i];
        if (c->kind != A_CAR || dist(c->x, hero_x) > 24 || dist(c->y, hero_y) > 22) continue;
        if (c->talk && c->talk != TALK_PICKUP) continue;
        n = 1;
        break;
    }
    if (n && !near_car) MSG("B: DRIVE");
    near_car = n;
}

uint8_t gta_update(uint8_t keys, uint8_t press) BANKED {
    uint8_t i, s;
    tick++;
    car_prompt();
    if (gta_driving) {
        if (press & J_B) {
            get_out();
        } else {
            drive(keys);
        }
    }
    if (OUTDOOR(map_id) && gs.chapter >= 6) {
        if ((tick & 31) == 7) spawn_traffic();
        for (i = 0; i < ACTORS; i++) {
            if (actors[i].kind == A_CAR && actors[i].speed && (uint8_t)(i + 1) != gta_driving) traffic_move(&actors[i]);
        }
    }
    if (gta_dani_hit) {
        gta_dani_hit = 0;
        if (gta_driving) get_out();
        story_dani_hit();
        return SECTION_RELOAD;
    }
    heat_tick();
    s = cops();
    if (s) return s;
    return missions();
}

/* Script Layer: every pedestrian has a role card */
uint8_t gta_role(uint8_t talk) BANKED { return (uint8_t)((talk * 7) % 5); }
