/* Super Moonlight Holler - Whisper Mine: floors made on the fly, rocks and ore, ladders, slimes and bats */
#include <snes.h>
#include <string.h>
#include "game.h"

#define MW 28
#define MH 20
#define MAX_MON 6

u16 mine_floor, mine_deepest;
static u16 rocks_left, ladder_out, have_sword_msg;
static u8 mon_on[MAX_MON], mon_kind[MAX_MON], mon_hp[MAX_MON], mon_t[MAX_MON], mon_dir[MAX_MON];
static s8 mon_vx[MAX_MON], mon_vy[MAX_MON];

static u16 rock_for_depth(void) {
    u16 r = rnd() & 31;
    if (r < 3) return MT_MROCK5;                      /* quartz / gem */
    if (mine_floor >= 80 && r < 7) return MT_MROCK4;   /* gold */
    if (mine_floor >= 40 && r < 9) return MT_MROCK3;   /* iron */
    if (r < 12) return MT_MROCK2;                     /* copper */
    if (mine_floor >= 50 && r == 31) return MT_MROCK6; /* amethyst */
    return (r & 1) ? MT_MROCK0 : MT_MROCK1;
}

/* monsters: 0 slime, 1 blue slime, 2 bat, 3 rock crab, 4 ghost, 5 dust sprite, 6 shadow brute */
#define MON_KINDS 7
static const u8 mon_base_hp[MON_KINDS] = {20, 40, 15, 50, 35, 25, 120};
static const u8 mon_base_dmg[MON_KINDS] = {8, 12, 6, 10, 14, 9, 22};
static const u8 mon_flies[MON_KINDS] = {0, 0, 1, 0, 1, 1, 0};
static const u16 mon_drop[MON_KINDS] = {IT_SLIME, IT_SLIME, IT_BAT_WING, IT_IRON_ORE, IT_SPIRIT_ESSENCE, IT_COAL,
                                        IT_SHADOW_SHARD};
u16 moon_crown_got;

static u16 pick_kind(void) {
    u16 r = rnd() % 3, f = mine_floor;
    if (f < 10) return 0;
    if (f < 20) return r ? 0 : 3;
    if (f < 30) return r == 0 ? 3 : (r == 1 ? 2 : 0);
    if (f < 45) return r == 0 ? 1 : (r == 1 ? 2 : 4);
    if (f < 70) return r == 0 ? 4 : (r == 1 ? 5 : 1);
    return r == 0 ? 5 : (r == 1 ? 6 : 4);
}

static void mon_gfx(u16 i) {
    u16 a = SLOT_ANIMAL + i, k = mon_kind[i];
    u16 f = (k == 2 ? ANIM_BAT : (k >= 3 ? ANIM_CRAB + (k - 3) * 2 : ANIM_SLIME + k * 2)) + ((frame_count >> 3) & 1);
    act_fsrc[a] = animals_ptr[0] + f * 128;
    act_fbank[a] = animals_ptr[1];
    act_attr[a] = 0x2C;
}

/* build floor n in the cell grids (the area itself is already loaded for its tiles) */
static void gen_floor(void) {
    u16 x, y, i, k, n;
    memset(cells, 0, 4096);
    memset(ocells, 0, 4096);
    area_w = MW;
    area_h = MH;
    for (y = 0; y < MH; y++) {
        for (x = 0; x < MW; x++) {
            u16 v;
            if (x == 0 || y == 0 || x == MW - 1 || y == MH - 1) v = (x + y) & 1 ? MT_MWALL0 : MT_MWALL1;
            else {
                k = rnd() & 7;
                v = k < 5 ? MT_MFLOOR0 : (k < 7 ? MT_MFLOOR1 : MT_MFLOOR2);
            }
            cells[y * 64 + x] = v;
        }
    }
    /* a few wall chunks inside, so floors are not plain boxes */
    for (i = 0; i < 5; i++) {
        u16 bx = 4 + (rnd() % (MW - 10)), by = 4 + (rnd() % (MH - 8));
        u16 bw = 1 + (rnd() & 3), bh = 1 + (rnd() & 1);
        for (y = by; y < by + bh; y++)
            for (x = bx; x < bx + bw; x++) cells[y * 64 + x] = MT_MWALL0;
    }
    cells[2 * 64 + 2] = MT_STAIRS_UP;
    /* rocks in little clusters */
    n = 0;
    for (i = 0; i < 26; i++) {
        u16 cx = 2 + (rnd() % (MW - 4)), cy = 2 + (rnd() % (MH - 4));
        for (k = 0; k < 4; k++) {
            x = cx + (rnd() % 3);
            y = cy + (rnd() % 3);
            if (x >= MW - 1 || y >= MH - 1) continue;
            if (x < 5 && y < 5) continue;             /* keep the arrival spot clear */
            if (cells[y * 64 + x] == MT_MWALL0 || cells[y * 64 + x] == MT_STAIRS_UP) continue;
            if (ocells[y * 64 + x]) continue;
            ocells[y * 64 + x] = rock_for_depth();
            n++;
        }
    }
    rocks_left = n;
    ladder_out = 0;
    /* monsters */
    for (i = 0; i < MAX_MON; i++) {
        u16 a = SLOT_ANIMAL + i;
        mon_on[i] = 0;
        act_on[a] = 0;
        if (i >= 2 + mine_floor / 20 || mine_floor >= 100) continue;
        for (k = 0; k < 20; k++) {
            x = 6 + (rnd() % (MW - 8));
            y = 4 + (rnd() % (MH - 6));
            if (!ocells[y * 64 + x] && cells[y * 64 + x] != MT_MWALL0) break;
        }
        mon_on[i] = 1;
        mon_kind[i] = pick_kind();
        {
            /* deeper floors make everything tougher */
            u16 hp = mon_base_hp[mon_kind[i]] + (mon_base_hp[mon_kind[i]] * mine_floor) / 50;
            mon_hp[i] = hp > 250 ? 250 : hp;
        }
        mon_t[i] = rnd() & 31;
        act_on[a] = 2;
        act_x[a] = x * 16 + 8;
        act_y[a] = y * 16 + 12;
        act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
        act_solid[a] = 0;
        mon_gfx(i);
    }
}

void mine_enter(u16 floor) {
    u16 i;
    mine_floor = floor;
    if (floor > 100) floor = 100;
    mine_floor = floor;
    if (floor > mine_deepest) mine_deepest = floor;
    ui_fade(1);
    world_load(AREA_MINE, 3 * 16 + 8, 3 * 16 + 12, D_DOWN);
    if (floor) {
        setScreenOff();
        gen_floor();
        /* monster palette (animal palette slot 6) */
        eng_src = animals_ptr[2];
        eng_srcb = animals_ptr[3];
        eng_dst = (u16)&pal_ram[6 * 16];
        eng_dstb = 0x7E;
        eng_len = 32;
        eng_copy();
        pal_dirty |= 1 << 6;
        act_x[0] = 3 * 16 + 8;
        act_y[0] = 3 * 16 + 12;
        if (two_player) {
            act_x[1] = 4 * 16 + 8;
            act_y[1] = 3 * 16 + 12;
        }
        cam_follow();
        eng_redraw();
        setScreenOn();
    } else {
        for (i = 0; i < MAX_MON; i++) mon_on[i] = 0;
    }
    ui_fade(0);
    if (floor) ui_say_num(MSG_MINE_FLOOR, 0, floor);
    if (floor == 40 && mine_deepest == 40) ui_say(MSG_MINE_DEEP, 0);
    if (floor == 100 && !moon_crown_got && inv_add(0, IT_MOON_CROWN, 1)) {
        moon_crown_got = 1;
        ui_say(MSG_MINE_BOTTOM, 0);
    }
    else if (!inv_count(0, IT_SWORD) && !have_sword_msg) {
        have_sword_msg = 1;
        inv_add(0, IT_SWORD, 1);
        if (two_player) inv_add(1, IT_SWORD, 1);
        ui_say(MSG_MINE_SWORD, 0);
    }
}

/* a pickaxe on a mine rock: stone, maybe ore or a gem, and now and then the ladder down */
u16 statue_odds = 10000;

u16 mine_rock(u16 p, u16 cx, u16 cy) {
    u16 o, give = 0;
    if (area != AREA_MINE || !mine_floor) return 0;
    o = ocells[cy * 64 + cx];
    if (o < MT_MROCK0 || o > MT_MROCK6) return 0;
    set_cell(cx, cy, 0, 1);
    sfx(SFX_ROCK);
    inv_add(p, IT_STONE, 1);
    /* one rock in ten thousand hides the Golden Guinea Pig Statue */
    if (rnd() % (town.blessed ? statue_odds / 2 : statue_odds) == 0 && inv_add(p, IT_GOLDEN_GUINEA_PIG_STATUE, 1)) {
        sfx(SFX_FANFARE);
        ui_say(MSG_STATUE_FOUND, 0);
    }
    switch (o) {
    case MT_MROCK2: give = IT_COPPER_ORE; break;
    case MT_MROCK3: give = IT_IRON_ORE; break;
    case MT_MROCK4: give = IT_GOLD_ORE; break;
    case MT_MROCK5: give = (rnd() & 3) ? IT_QUARTZ : IT_GEODE; break;
    case MT_MROCK6: give = IT_AMETHYST; break;
    default:
        if ((rnd() & 15) == 0) give = IT_COAL;
        if ((rnd() & 31) == 0) give = IT_GEODE;
    }
    if (town.blessed && !give) {
        /* blessed: a second roll at the small finds */
        if ((rnd() & 15) == 0) give = IT_COAL;
        if ((rnd() & 31) == 0) give = IT_GEODE;
    }
    if (give) inv_add(p, give, town.blessed && o >= MT_MROCK2 && o <= MT_MROCK4 ? 2 : 1);
    if (give && o >= MT_MROCK2 && o <= MT_MROCK4 && skill_roll(p, SK_MINE, 5)) inv_add(p, give, 1);
    skill_gain(p, SK_MINE, give ? 8 : 4);
    artifact_roll(p, town.blessed ? 30 : 60);
    if (rocks_left) rocks_left--;
    if (!ladder_out && mine_floor < 100 && ((rnd() % 12) == 0 || rocks_left < 12)) {
        ladder_out = 1;
        set_cell(cx, cy, MT_LADDER, 0);
        ui_say(MSG_MINE_LADDER, 0);
    }
    return 1;
}

void mine_attack(u16 p) {
    u16 i, a;
    s16 fx = (s16)act_x[p], fy = (s16)act_y[p] - 6;
    switch (pl[p].face) {
    case D_DOWN: fy += 14; break;
    case D_UP: fy -= 14; break;
    case D_LEFT: fx -= 14; break;
    default: fx += 14; break;
    }
    for (i = 0; i < MAX_MON; i++) {
        s16 dx, dy;
        if (!mon_on[i]) continue;
        a = SLOT_ANIMAL + i;
        dx = (s16)act_x[a] - fx;
        dy = (s16)act_y[a] - 6 - fy;
        if (dx > -16 && dx < 16 && dy > -16 && dy < 16) {
            u16 dmg = 10 + tool_lv[IT_SWORD - 1] * 6 + skill_lv(p, SK_COMBAT) * 2;
            mon_vx[i] = (s8)((dx > 0 ? 3 : -3));
            mon_vy[i] = (s8)((dy > 0 ? 3 : -3));
            mon_t[i] = 10;
            sfx(SFX_HIT);
            if (mon_hp[i] <= dmg) {
                sfx(SFX_MONSTER_DIE);
                mon_on[i] = 0;
                act_on[a] = 0;
                inv_add(p, mon_drop[mon_kind[i]], mon_kind[i] == 5 ? 2 : 1);
                if ((rnd() & 7) == 0) inv_add(p, IT_COAL, 1);
                skill_gain(p, SK_COMBAT, 8 + mon_kind[i] * 4);
            } else {
                mon_hp[i] -= dmg;
            }
        }
    }
}

static void hurt(u16 p, u16 dmg, s16 dx, s16 dy) {
    player_t *q = &pl[p];
    if (q->hurt) return;
    q->hurt = 60;
    sfx(SFX_HURT);
    if (ext_defense(p) && dmg > 3) dmg -= dmg / 4;
    q->hp = q->hp > dmg ? q->hp - dmg : 0;
    hud_dirty = 1;
    eng_av = p;
    eng_ax = dx > 0 ? 8 : -8;
    eng_ay = dy > 0 ? 8 : -8;
    eng_move();
    if (!q->hp) {
        ui_say(MSG_MINE_FAINT, 0);
        gold -= gold / 10;
        pl[0].hp = pl[0].hp_max;
        pl[1].hp = pl[1].hp_max;
        new_day();
    }
}

void mine_frame(void) {
    u16 i, a, p;
    for (p = 0; p < 2; p++) {
        if (pl[p].hurt) {
            pl[p].hurt--;
            /* flicker while hurt */
            act_on[p] = (pl[p].on && (!(pl[p].hurt & 4))) ? 1 : (pl[p].on ? 0 : act_on[p]);
            if (!pl[p].hurt && pl[p].on) act_on[p] = 1;
        }
    }
    if (area != AREA_MINE) return;
    mine_ladder_check();
    for (i = 0; i < MAX_MON; i++) {
        s16 dx, dy, best = 0x7FFF;
        u16 target = 0;
        if (!mon_on[i]) continue;
        a = SLOT_ANIMAL + i;
        for (p = 0; p < 2; p++) {
            s16 d;
            if (!pl[p].on) continue;
            dx = (s16)act_x[p] - (s16)act_x[a];
            dy = (s16)act_y[p] - (s16)act_y[a];
            d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            if (d < best) {
                best = d;
                target = p;
            }
        }
        dx = (s16)act_x[target] - (s16)act_x[a];
        dy = (s16)act_y[target] - (s16)act_y[a];
        if (mon_t[i]) {
            /* knocked back */
            mon_t[i]--;
            if (mon_t[i] > 4) {
                eng_av = a;
                eng_ax = mon_vx[i];
                eng_ay = mon_vy[i];
                eng_move();
            }
        } else if (best < 140) {
            /* slimes hop toward you every half second; bats flutter straight in */
            u16 k = mon_kind[i], hop;
            if (k == 5) hop = 1;                                  /* dust sprites zip */
            else if (k == 3 || k == 6) hop = (frame_count & 3) == 0;   /* crabs and brutes lumber */
            else if (mon_flies[k]) hop = frame_count & 1;
            else hop = (frame_count & 31) < 10;
            if (hop) {
                s16 mx = dx > 2 ? 1 : (dx < -2 ? -1 : 0), my = dy > 2 ? 1 : (dy < -2 ? -1 : 0);
                if (k == 4) {
                    /* ghosts drift through the walls */
                    act_x[a] += mx;
                    act_y[a] += my;
                } else {
                    eng_av = a;
                    eng_ax = mx;
                    eng_ay = my;
                    eng_move();
                }
            }
        }
        if (dx > -10 && dx < 10 && dy > -10 && dy < 10) {
            hurt(target, mon_base_dmg[mon_kind[i]] + mine_floor / 10, dx, dy);
            if (area != AREA_MINE) return;
        }
        mon_gfx(i);
    }
}

/* standing on the ladder goes down, on the stairs goes up */
void mine_ladder_check(void) {
    u16 cx = act_x[0] >> 4, cy = (act_y[0] - 4) >> 4, g = cells[cy * 64 + cx], o = ocells[cy * 64 + cx];
    if (g == MT_LADDER || o == MT_LADDER) {
        if (!mine_floor && mine_deepest >= 5) {
            /* the elevator at the top */
            u16 labels[12], floors[12], n = 0, k;
            static const u16 stops[11] = {5, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
            static const u16 names[11] = {W_FLOOR_5, W_FLOOR_10, W_FLOOR_20, W_FLOOR_30, W_FLOOR_40, W_FLOOR_50,
                                          W_FLOOR_60, W_FLOOR_70, W_FLOOR_80, W_FLOOR_90, W_FLOOR_100};
            labels[n] = W_TOP;
            floors[n++] = 1;
            for (k = 0; k < 11; k++) {
                if (mine_deepest >= stops[k]) {
                    labels[n] = names[k];
                    floors[n++] = stops[k];
                }
            }
            labels[0] = W_TOP;
            floors[0] = 1;
            ui_say(MSG_MINE_ELEV, 0);
            k = ui_menu(n, labels, 0);
            mine_enter(floors[k]);
        } else {
            sfx(SFX_LADDER);
            mine_enter(mine_floor + 1);
        }
    } else if (g == MT_STAIRS_UP && mine_floor) {
        mine_enter(0);
        act_y[0] = 11 * 16 + 12;
    }
}
