#pragma bank 255
/*
 * The mine.  Like Stardew's: every floor is a fresh room of rocks (stone, coal, ores, gems, the odd rare find)
 * with a ladder hidden inside one of them, and slimes that chase you.  Floors are made from the day and the
 * floor number, so a floor you leave comes back as you left it until morning, when everything regrows.
 * Every fifth floor you reach becomes the place you start from next time (the elevator).
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "game.h"
#include "rt/rt.h"
#include "world_data.h"
#include "shared/sound.h"
#include "shared/style.h"

#define N_ROCK 1
#define N_LADDER 11
#define MONS 6
#define K_SLIME 0
#define K_BAT 1
#define K_CRAB 2
#define K_GHOST 3

uint8_t mine_nodes[CAVE_NODES];
uint8_t mine_cleared[MINE_MAX * 3];   /* per floor: 12-bit mask of mined spots, kill count (bit 7 = ladder found) */

typedef struct {
    uint8_t x, y, hp, alive, kind;
} mon_t;

static mon_t mons[MONS];
static const uint8_t mon_tile[4] = {SP_SLIME_A, SP_BAT_A, SP_CRAB_A, SP_GHOST_A};
static const uint8_t mon_pal[4] = {3, 6, 4, 7};
static uint8_t hurt_cool;
static uint8_t ladder_spot;
static uint16_t rng;

static const uint8_t node_item[16] = {255, IT_STONE, IT_QUARTZ, IT_AMBER, IT_GLOW, IT_FOSSIL, IT_MSEED, IT_COPPER, IT_IRON, IT_GOLDORE, IT_COAL, 255, IT_RUBY, IT_EMERALD, IT_SAPPHIRE, IT_MOONSTONE};

static uint8_t rnd(void) {
    rng = (uint16_t)(rng * 25173u + 13849u);
    return (uint8_t)(rng >> 8);
}

uint8_t mine_area(uint8_t floor) BANKED {
    return floor > 5 ? AREA_CAVE2 : AREA_CAVE1;
}

void mine_new_day(void) BANKED {
    memset(mine_cleared, 0, sizeof(mine_cleared));
}

static uint8_t spot_x(uint8_t i) {
    return area == AREA_CAVE2 ? cave2_x[i] : cave1_x[i];
}

static uint8_t spot_y(uint8_t i) {
    return area == AREA_CAVE2 ? cave2_y[i] : cave1_y[i];
}

static void set_solid(uint8_t col, uint8_t row, uint8_t on) {
    uint8_t *b = &solid[(uint8_t)(row * ((aw + 7) >> 3) + (col >> 3))];
    if (on) {
        *b |= (uint8_t)(0x80 >> (col & 7));
    } else {
        *b &= (uint8_t)~(0x80 >> (col & 7));
    }
}

static uint8_t pick_type(void) {
    uint8_t f = mine_floor, w[16], i, total = 0, r, luck = (uint8_t)(skill_level(SK_MINE) / 2);
    memset(w, 0, sizeof(w));
    w[1] = f >= 25 ? 28 : 40;                     /* stone */
    w[10] = f >= 3 ? 12 : 0;                      /* coal */
    w[7] = f <= 25 ? (f < 10 ? 22 : 12) : 0;      /* copper */
    w[8] = f >= 6 ? 14 : 0;                       /* iron */
    w[9] = f >= 15 ? 9 : 0;                       /* gold ore */
    w[2] = f >= 2 ? 8 : 0;                        /* quartz */
    w[4] = 5;                                     /* glow cap */
    w[3] = f >= 8 ? 4 : 0;                        /* amber */
    w[5] = f >= 10 ? 3 : 0;                       /* fossil */
    w[6] = f >= 5 ? 2 : 0;                        /* moon seed */
    /* the deeper you go, the better the finds (and a little luck from your mining skill) */
    w[12] = f >= 12 ? (uint8_t)(2 + f / 6 + luck) : 0;        /* ruby */
    w[13] = f >= 22 ? (uint8_t)(1 + f / 9 + luck) : 0;        /* emerald */
    w[14] = f >= 32 ? (uint8_t)(1 + f / 12 + luck) : 0;       /* sapphire */
    w[15] = f >= 42 ? (uint8_t)(1 + (f - 42) / 2 + luck) : 0; /* moonstone */
    for (i = 1; i < 16; i++) {
        total = (uint8_t)(total + w[i]);
    }
    r = (uint8_t)(rnd() % total);
    for (i = 1; i < 16; i++) {
        if (r < w[i]) {
            return i;
        }
        r = (uint8_t)(r - w[i]);
    }
    return N_ROCK;
}

static uint8_t mon_fits(uint8_t x, uint8_t y) {
    return (uint8_t)(!cell_solid((uint16_t)x + 1, (uint16_t)y + 3) && !cell_solid((uint16_t)x + 6, (uint16_t)y + 3) &&
                     !cell_solid((uint16_t)x + 1, (uint16_t)y + 7) && !cell_solid((uint16_t)x + 6, (uint16_t)y + 7));
}

void mine_generate(void) BANKED {
    uint8_t i, n, tries, mask_lo, mask_hi, found, kills, want;
    uint8_t *c = &mine_cleared[(mine_floor - 1) * 3];
    rng = (uint16_t)(day * 251u + mine_floor * 37u + cal_season() * 11u + 7u);
    mask_lo = c[0];
    mask_hi = c[1];
    found = (uint8_t)(c[2] & 0x80);
    kills = (uint8_t)(c[2] & 0x7F);
    for (i = 0; i < CAVE_NODES; i++) {
        mine_nodes[i] = (rnd() & 3) == 0 ? 0 : pick_type();
    }
    ladder_spot = (uint8_t)(rnd() % CAVE_NODES);
    for (i = 0; i < CAVE_NODES; i++) {
        n = (uint8_t)((ladder_spot + i) % CAVE_NODES);
        if (mine_nodes[n] == N_ROCK) {
            ladder_spot = n;
            break;
        }
    }
    mine_nodes[ladder_spot] = N_ROCK;
    for (i = 0; i < CAVE_NODES; i++) {
        if (i < 8 ? (mask_lo & (1 << i)) : (mask_hi & (1 << (i - 8)))) {
            mine_nodes[i] = 0;
        }
    }
    if (found) {
        mine_nodes[ladder_spot] = N_LADDER;
    }
    if (mine_floor == MINE_MAX && mine_nodes[ladder_spot] == N_LADDER) {
        mine_nodes[ladder_spot] = 0;
    }
    /* slimes */
    want = mine_floor < 2 ? 0 : (uint8_t)(1 + (mine_floor - 2) / 3);
    if (mine_floor >= 30) want = (uint8_t)(want + 1);
    if (want > MONS) want = MONS;
    want = want > kills ? (uint8_t)(want - kills) : 0;
    for (i = 0; i < MONS; i++) {
        mons[i].alive = 0;
        if (i < want) {
            for (tries = 0; tries < 30; tries++) {
                uint8_t mx = (uint8_t)(16 + rnd() % (uint8_t)(aw * 8 - 32));
                uint8_t my = (uint8_t)(32 + rnd() % (uint8_t)(ah * 8 - 80));
                if (mon_fits(mx, my) && (uint8_t)(my - 100) > 20) {
                    mons[i].x = mx;
                    mons[i].y = my;
                    {
                        uint8_t r = (uint8_t)(rnd() % 100), k = K_SLIME;
                        if (mine_floor >= 35 && r < 20) k = K_GHOST;
                        else if (mine_floor >= 20 && r < 45) k = K_CRAB;
                        else if (mine_floor >= 10 && r < 70) k = K_BAT;
                        mons[i].kind = k;
                        mons[i].hp = k == K_BAT ? (uint8_t)(2 + mine_floor / 10) : (k == K_CRAB ? (uint8_t)(8 + mine_floor / 5) : (k == K_GHOST ? (uint8_t)(5 + mine_floor / 6) : (uint8_t)(3 + mine_floor / 8)));
                    }
                    mons[i].alive = 1;
                    break;
                }
            }
        }
    }
    hurt_cool = 60;
}

static void spot_draw(uint8_t i) {
    uint8_t t = mine_nodes[i];
    uint8_t x = spot_x(i), y = spot_y(i);
    if (t == N_LADDER) {
        style_cell(x, y, ICON_LADDER, (uint8_t)(7 | 0x08), 0);
    } else if (t) {
        style_cell(x, y, node_item[t], (uint8_t)(7 | 0x08), 0);
        if (t == N_ROCK) {
            style_cell(x, y, ICON_STONE, (uint8_t)(7 | 0x08), 0);
        }
    } else {
        style_cell(x, y, cave_floor[area == AREA_CAVE2], 0, 0);
    }
    set_solid(x, y, t != 0);
}

void mine_draw(void) BANKED {
    uint8_t i;
    mine_generate();
    for (i = 0; i < CAVE_NODES; i++) {
        spot_draw(i);
    }
}

void mine_goto(uint8_t floor) BANKED {
    if (floor < 1) floor = 1;
    if (floor > MINE_MAX) floor = MINE_MAX;
    mine_floor = floor;
    if (floor > mine_max) {
        mine_max = floor;
    }
    if (mine_area(floor) == AREA_CAVE2) {
        go(AREA_CAVE2, 10, 15, DIR_UP);
    } else {
        go(AREA_CAVE1, 9, 13, DIR_UP);
    }
    toast_floor(floor);
}

void mine_leave(void) BANKED {
    if (mine_floor <= 1) {
        go(AREA_LAKE, 16, 5, DIR_DOWN);
    } else {
        mine_goto((uint8_t)(mine_floor - 1));
    }
}

static void damage_spot(uint8_t i) {
    uint8_t *c = &mine_cleared[(mine_floor - 1) * 3];
    if (i < 8) c[0] |= (uint8_t)(1 << i); else c[1] |= (uint8_t)(1 << (i - 8));
}

static void kill_mon(mon_t *m) {
    whim_done(5);
    uint8_t *c = &mine_cleared[(mine_floor - 1) * 3 + 2];
    uint8_t r = (uint8_t)(rt_random() % 10);
    m->alive = 0;
    if ((*c & 0x7F) < 120) (*c)++;
    skill_xp(SK_MINE, (uint8_t)(5 + m->kind * 2));
    toast(TOAST_SLAIN);
    sound_chime();
    if ((uint8_t)(rt_random() % 100) < (uint8_t)(mine_floor + m->kind * 10)) {
        /* deeper monsters carry ore, and sometimes a gem */
        uint8_t it = mine_floor < 15 ? IT_COPPER : (mine_floor < 30 ? IT_IRON : IT_GOLDORE);
        if (mine_floor >= 25 && (rt_random() & 7) == 0) it = mine_floor >= 40 ? IT_SAPPHIRE : IT_RUBY;
        if (items[it] < 99) items[it]++;
        toast_item(it);
    } else if (r < 5) {
        gold_add((uint16_t)(3 + rt_random() % 6 + mine_floor / 3 + m->kind * 4));
    } else if (r < 8) {
        if (items[IT_STONE] < 99) items[IT_STONE]++;
    } else if (items[IT_GLOW] < 99) {
        items[IT_GLOW]++;
    }
}

/* the swing / dig in front of the hero; returns 1 if it did something */
uint8_t mine_action(uint8_t px, uint8_t py) BANKED {
    uint8_t i, col = (uint8_t)(px >> 3), row = (uint8_t)(py >> 3), t, item, n;
    for (i = 0; i < CAVE_NODES; i++) {
        if (spot_x(i) == col && spot_y(i) == row && mine_nodes[i]) {
            t = mine_nodes[i];
            if (t == N_LADDER) {
                sound_effect();
                mine_goto((uint8_t)(mine_floor + 1));
                return 1;
            }
            if (tool != TOOL_PICK) {
                toast(TOAST_NEEDPICK);
                return 1;
            }
            if (!energy_use(skill_cost(3, SK_MINE))) {
                return 1;
            }
            mine_nodes[i] = 0;
            damage_spot(i);
            if (i == ladder_spot && mine_floor < MINE_MAX) {
                mine_nodes[i] = N_LADDER;
                mine_cleared[(mine_floor - 1) * 3 + 2] |= 0x80;
                toast(TOAST_LADDER);
                sound_chime();
            } else {
                item = node_item[t];
                n = (uint8_t)((skill_level(SK_MINE) >= 5 && (rt_random() & 3) == 0) ? 2 : 1);
                items[item] = (uint8_t)(items[item] + n > 99 ? 99 : items[item] + n);
                toast_item(item);
                sound_hit();
            }
            skill_xp(SK_MINE, (uint8_t)(t >= 7 ? 3 : 2));
            spot_draw(i);
            return 1;
        }
    }
    /* swing at a slime */
    for (i = 0; i < MONS; i++) {
        if (mons[i].alive && (uint8_t)(mons[i].x + 4 - px + 10) < 21 && (uint8_t)(mons[i].y + 4 - py + 10) < 21) {
            uint8_t dmg = tool == TOOL_PICK ? 2 : (tool == TOOL_SCYTHE ? 3 : 1);
            sound_hit();
            if (mons[i].hp <= dmg) {
                kill_mon(&mons[i]);
            } else {
                mons[i].hp -= dmg;
                if (hdir == DIR_LEFT && mons[i].x > 6 && mon_fits((uint8_t)(mons[i].x - 6), mons[i].y)) mons[i].x -= 6;
                else if (hdir == DIR_RIGHT && mon_fits((uint8_t)(mons[i].x + 6), mons[i].y)) mons[i].x += 6;
                else if (hdir == DIR_UP && mons[i].y > 6 && mon_fits(mons[i].x, (uint8_t)(mons[i].y - 6))) mons[i].y -= 6;
                else if (hdir == DIR_DOWN && mon_fits(mons[i].x, (uint8_t)(mons[i].y + 6))) mons[i].y += 6;
            }
            return 1;
        }
    }
    return 0;
}

void mine_update(void) BANKED {
    uint8_t i;
    mon_t *m = mons;
    if (hurt_cool) {
        hurt_cool--;
    }
    for (i = 0; i < MONS; i++, m++) {
        if (!m->alive || (m->kind == K_BAT ? 0 : (m->kind == K_CRAB ? ((frame + i) & 3) : ((frame + i) & 1)))) {
            continue;
        }
        if ((uint8_t)(hx - m->x + 60) < 121 && (uint8_t)(hy - m->y + 60) < 121) {
            uint8_t nx = m->x, ny = m->y;
            if (m->kind == K_BAT && (rt_random() & 7) == 0) {
                /* bats flutter about */
                nx = (uint8_t)(m->x + (rt_random() & 1 ? 2 : -2));
                ny = (uint8_t)(m->y + (rt_random() & 1 ? 2 : -2));
            } else {
                if (m->x != hx && (m->kind == K_BAT || (frame & 2))) {
                    nx = m->x < hx ? (uint8_t)(m->x + 1) : (uint8_t)(m->x - 1);
                }
                if (m->y != hy && (m->kind == K_BAT || !(frame & 2))) {
                    ny = m->y < hy ? (uint8_t)(m->y + 1) : (uint8_t)(m->y - 1);
                }
            }
            if (m->kind == K_GHOST) {
                /* ghosts drift through the rocks */
                if (nx > 8 && nx < (uint8_t)(aw * 8 - 16)) m->x = nx;
                if (ny > 24 && ny < (uint8_t)(ah * 8 - 24)) m->y = ny;
            } else {
                if (mon_fits(nx, m->y)) m->x = nx;
                if (mon_fits(m->x, ny)) m->y = ny;
            }
        }
        if (!hurt_cool && (uint8_t)(m->x - hx + 6) < 13 && (uint8_t)(m->y - hy + 6) < 13) {
            hurt_cool = 70;
            {
                uint8_t d = (uint8_t)(5 + mine_floor / 12 + (m->kind >= K_CRAB ? 2 : 0));
                energy = energy > d ? (uint8_t)(energy - d) : 0;
            }
            hud_dirty |= HD_ENERGY;
            toast(TOAST_OUCH);
            sound_hit();
            if (energy == 0) {
                passout = 1;
            }
        }
    }
}

void mine_sprites(void) BANKED {
    uint8_t i;
    OAM_item_t *o = &shadow_OAM[SLOT_HUD];
    for (i = 0; i < MONS; i++, o++) {
        if (mons[i].alive) {
            o->y = (uint8_t)(mons[i].y - view_y + 16);
            o->x = (uint8_t)(mons[i].x - view_x + 8);
            o->tile = (uint8_t)(mon_tile[mons[i].kind] + ((frame & 16) ? 1 : 0));
            o->prop = mon_pal[mons[i].kind];
        } else {
            o->y = 0;
        }
    }
}
