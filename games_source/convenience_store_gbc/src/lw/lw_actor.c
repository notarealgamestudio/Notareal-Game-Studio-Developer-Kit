/* World actors: wandering pedestrians and story characters, drawn as 16x16 people in 8x16 sprite mode. */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"

lw_actor_t actors[ACTORS];
static uint8_t seed = 0x5A;
static uint8_t spawn_clock;

static uint8_t rnd(void) {
    seed ^= (uint8_t)(seed << 3);
    seed ^= (uint8_t)(seed >> 5);
    seed ^= (uint8_t)(seed << 1);
    seed += (uint8_t)sys_time;
    return seed;
}

static uint8_t flags_at(uint16_t x, uint16_t y) {
    uint8_t c = far_cell((uint8_t)(x >> 4), (uint8_t)(y >> 4));
    return c == 0xFF ? MF_SOLID : meta_flags[c];
}

/* pedestrians keep to walkable, non-road ground */
static uint8_t ped_ok(uint16_t x, uint16_t y) {
    uint8_t f = flags_at(x, y);
    if (f & (MF_SOLID | MF_WATER)) return 0;
    if ((f & MF_ROAD) && !(f & MF_LANEX)) return 0;
    return (uint8_t)((f & MF_WALK) != 0);
}

void actors_clear(void) BANKED {
    memset(actors, 0, sizeof(actors));
    spawn_clock = 0;
}

lw_actor_t *actor_add(uint8_t kind, uint16_t x, uint16_t y, uint8_t pal, uint8_t talk) BANKED {
    uint8_t i;
    for (i = 0; i < ACTORS; i++) {
        if (actors[i].kind == A_NONE) {
            actors[i].kind = kind;
            actors[i].x = x;
            actors[i].y = y;
            actors[i].pal = pal;
            actors[i].talk = talk;
            actors[i].dir = DIR_DOWN;
            actors[i].step = 0;
            actors[i].timer = 0;
            actors[i].speed = 0;
            return &actors[i];
        }
    }
    return 0;
}

static uint16_t dist(uint16_t a, uint16_t b) { return a > b ? a - b : b - a; }

static void spawn_peds(void) {
    uint8_t i, peds = 0, tries;
    uint16_t x, y;
    if (!OUTDOOR(map_id)) return;
    for (i = 0; i < ACTORS; i++) {
        if (actors[i].kind == A_PED) {
            if (dist(actors[i].x, hero_x) > 240 || dist(actors[i].y, hero_y) > 200) actors[i].kind = A_NONE;
            else peds++;
        }
    }
    if (peds >= 4) return;
    for (tries = 0; tries < 4; tries++) {
        x = cam_x + (uint16_t)(rnd() % 176) - 8;
        y = cam_y + (uint16_t)(rnd() % 152) - 8;
        if (x > (uint16_t)map_w * 16 || y > (uint16_t)map_h * 16) continue;
        x = (x & 0xFFF0) | 8;
        y = (y & 0xFFF0) | 12;
        if (dist(x, hero_x) < 40 && dist(y, hero_y) < 40) continue;
        if (!ped_ok(x, y)) continue;
        actor_add(A_PED, x, y, (uint8_t)(SPAL_PED_A + (rnd() & 1)), (uint8_t)(100 + (rnd() & 15)));
        return;
    }
}

void actors_update(void) BANKED {
    uint8_t i;
    lw_actor_t *a;
    uint16_t nx, ny;
    if ((++spawn_clock & 31) == 0) spawn_peds();
    for (i = 0; i < ACTORS; i++) {
        a = &actors[i];
        if (a->kind != A_PED) continue;
        if (gs.watched >= 1 && a->timer > 20) a->timer = 20;   /* jumpy when Austin is Watched */
        if (a->timer == 0) {
            a->timer = (uint8_t)(24 + (rnd() & 63));
            a->dir = (uint8_t)(rnd() & 3);
            if ((rnd() & 3) == 0) a->dir |= 0x80;   /* stand still for a while */
        }
        a->timer--;
        if (a->dir & 0x80) continue;
        if (spawn_clock & 1) continue;               /* peds walk at half speed */
        nx = a->x;
        ny = a->y;
        switch (a->dir) {
        case DIR_DOWN: ny++; break;
        case DIR_UP: ny--; break;
        case DIR_LEFT: nx--; break;
        default: nx++; break;
        }
        if (ped_ok(nx - 4, ny) && ped_ok(nx + 4, ny) && !(dist(nx, hero_x) < 10 && dist(ny, hero_y) < 6)) {
            a->x = nx;
            a->y = ny;
            a->step++;
        } else {
            a->timer = 0;
        }
    }
}

static const uint8_t frame_tile[2][3][2] = {
    {{SPR_P_DOWN0, SPR_P_DOWN1}, {SPR_P_UP0, SPR_P_UP1}, {SPR_P_SIDE0, SPR_P_SIDE1}},
    {{SPR_BIG_DOWN, SPR_BIG_DOWN}, {SPR_BIG_UP, SPR_BIG_UP}, {SPR_BIG_SIDE, SPR_BIG_SIDE}}};

static uint8_t put_person(uint8_t slot, uint16_t x, uint16_t y, uint8_t dir, uint8_t step, uint8_t pal, uint8_t big) {
    OAM_item_t *o = &shadow_OAM[slot];
    int16_t sx = (int16_t)(x - cam_x) - 8;
    int16_t sy = (int16_t)(y - cam_y) - 15;
    uint8_t t, prop;
    if (sx < -16 || sx >= 160 || sy < -16 || sy >= 136) {
        o[0].y = 0;
        o[1].y = 0;
        return (uint8_t)(slot + 2);
    }
    t = frame_tile[big][dir >= DIR_LEFT ? 2 : dir][(step >> 3) & 1];
    prop = pal;
    if (dir == DIR_LEFT) {
        prop |= S_FLIPX;
        o[0].tile = (uint8_t)(t + 2);
        o[1].tile = t;
    } else {
        o[0].tile = t;
        o[1].tile = (uint8_t)(t + 2);
    }
    o[0].x = (uint8_t)(sx + 8);
    o[1].x = (uint8_t)(sx + 16);
    o[0].y = o[1].y = (uint8_t)(sy + 16);
    o[0].prop = o[1].prop = prop;
    return (uint8_t)(slot + 2);
}

/* cars are 32x16 facing left/right and 16x32 facing up/down; (x, y) is the centre */
static uint8_t put_car(uint8_t slot, uint16_t x, uint16_t y, uint8_t dir, uint8_t pal) {
    OAM_item_t *o = &shadow_OAM[slot];
    int16_t sx, sy;
    uint8_t i;
    if (slot > 36) return slot;
    if (dir == DIR_LEFT || dir == DIR_RIGHT) {
        sx = (int16_t)(x - cam_x) - 16;
        sy = (int16_t)(y - cam_y) - 8;
        if (sx < -32 || sx >= 160 || sy < -16 || sy >= 136) {
            for (i = 0; i < 4; i++) o[i].y = 0;
            return (uint8_t)(slot + 4);
        }
        for (i = 0; i < 4; i++) {
            o[i].x = (uint8_t)(sx + 8 + i * 8);
            o[i].y = (uint8_t)(sy + 16);
            o[i].prop = pal;
        }
        if (dir == DIR_RIGHT) {
            o[0].tile = SPR_CAR_R0;
            o[1].tile = SPR_CAR_R0 + 2;
            o[2].tile = SPR_CAR_R1;
            o[3].tile = SPR_CAR_R1 + 2;
        } else {
            o[0].tile = SPR_CAR_R1 + 2;
            o[1].tile = SPR_CAR_R1;
            o[2].tile = SPR_CAR_R0 + 2;
            o[3].tile = SPR_CAR_R0;
            for (i = 0; i < 4; i++) o[i].prop = (uint8_t)(pal | S_FLIPX);
        }
    } else {
        sx = (int16_t)(x - cam_x) - 8;
        sy = (int16_t)(y - cam_y) - 16;
        if (sx < -16 || sx >= 160 || sy < -32 || sy >= 136) {
            for (i = 0; i < 4; i++) o[i].y = 0;
            return (uint8_t)(slot + 4);
        }
        o[0].x = o[2].x = (uint8_t)(sx + 8);
        o[1].x = o[3].x = (uint8_t)(sx + 16);
        o[0].y = o[1].y = (uint8_t)(sy + 16);
        o[2].y = o[3].y = (uint8_t)(sy + 32);
        if (dir == DIR_UP) {
            o[0].tile = SPR_CAR_U0;
            o[1].tile = SPR_CAR_U0 + 2;
            o[2].tile = SPR_CAR_U1;
            o[3].tile = SPR_CAR_U1 + 2;
            for (i = 0; i < 4; i++) o[i].prop = pal;
        } else {
            o[0].tile = SPR_CAR_U1;
            o[1].tile = SPR_CAR_U1 + 2;
            o[2].tile = SPR_CAR_U0;
            o[3].tile = SPR_CAR_U0 + 2;
            for (i = 0; i < 4; i++) o[i].prop = (uint8_t)(pal | S_FLIPY);
        }
    }
    return (uint8_t)(slot + 4);
}

void actors_draw(uint8_t hero_step) BANKED {
    uint8_t slot = 0, i;
    if (!gta_driving) slot = put_person(0, hero_x, hero_y, hero_dir, hero_step, SPAL_AUSTIN, 0);
    for (i = 0; i < ACTORS && slot < 38; i++) {
        lw_actor_t *a = &actors[i];
        if (a->kind == A_NONE) continue;
        if (a->kind == A_CAR) slot = put_car(slot, a->x, a->y, (uint8_t)(a->dir & 3), a->pal);
        else slot = put_person(slot, a->x, a->y, (uint8_t)(a->dir & 3), a->step, a->kind == A_COP ? SPAL_COP : a->pal,
                                                  (uint8_t)(a->kind == A_STORY && a->talk == TALK_BIG));
    }
    slot = gta_draw_marker(slot);
    for (; slot < 40; slot++) shadow_OAM[slot].y = 0;
}

lw_actor_t *actor_near(uint16_t x, uint16_t y, uint8_t reach) BANKED {
    uint8_t i;
    for (i = 0; i < ACTORS; i++) {
        if (actors[i].kind != A_NONE && dist(actors[i].x, x) <= reach + (actors[i].kind == A_CAR ? 12 : 0) &&
            dist(actors[i].y, y) <= reach) {
            return &actors[i];
        }
    }
    return 0;
}
