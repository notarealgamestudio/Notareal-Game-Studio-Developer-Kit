/* Super Moonlight Holler - the farm: tilling, watering, planting, growing, harvesting, clearing debris */
#include <snes.h>
#include <string.h>
#include "game.h"

u8 farm_g[FARM_W * FARM_H];
u8 farm_o[FARM_W * FARM_H];
u8 farm_crop[FARM_W * FARM_H];
u8 farm_age[FARM_W * FARM_H];
static u16 farm_fresh;

#define MAX_CROPS 400
u16 crop_pos[MAX_CROPS];
u16 n_crops;

void farm_new(void) {
    farm_fresh = 1;
    memset(farm_crop, 0, sizeof(farm_crop));
    memset(farm_age, 0, sizeof(farm_age));
    n_crops = 0;
}

static u16 crop_stage(u16 c, u16 age) {
    u16 days = crop_days[c];
    age &= 0x7F;
    if (!age) return 0;
    if (age >= days) return 4;
    return 1 + (age * 3) / days;
}

static u16 crop_metatile(u16 idx) {
    u16 c = farm_crop[idx] - 1;
    return crop_mt[c * 5 + crop_stage(c, farm_age[idx])];
}

/* the farm area was just loaded: put back what the player did to it */
void farm_restore(void) {
    u16 y, i, x;
    if (farm_fresh) {
        farm_fresh = 0;
        for (y = 0; y < FARM_H; y++) {
            memcpy(&farm_g[y * FARM_W], &cells[y * 64], FARM_W);
            memcpy(&farm_o[y * FARM_W], &ocells[y * 64], FARM_W);
        }
    }
    for (y = 0; y < FARM_H; y++) {
        /* the solid woods along the edge come from the map, even in saves made before them */
        for (x = 0; x < FARM_W; x++) {
            if (cells[y * 64 + x] == MT_GRASS_WALL) farm_g[y * FARM_W + x] = MT_GRASS_WALL;
        }
        memcpy(&cells[y * 64], &farm_g[y * FARM_W], FARM_W);
        memcpy(&ocells[y * 64], &farm_o[y * FARM_W], FARM_W);
    }
    /* rain waters everything */
    if (weather == 1 || weather == 2) {
        for (i = 0; i < n_crops; i++) {
            x = crop_pos[i];
            cells[(x >> 6) * 64 + (x & 63)] = MT_TILL_WET;
        }
    }
    for (i = 0; i < n_crops; i++) {
        x = crop_pos[i];
        ocells[x] = crop_metatile(x);
    }
}

void farm_store(void) {
    u16 y;
    for (y = 0; y < FARM_H; y++) {
        memcpy(&farm_g[y * FARM_W], &cells[y * 64], FARM_W);
        memcpy(&farm_o[y * FARM_W], &ocells[y * 64], FARM_W);
    }
}

static void crop_forget(u16 idx) {
    u16 i;
    farm_crop[idx] = 0;
    farm_age[idx] = 0;
    for (i = 0; i < n_crops; i++) {
        if (crop_pos[i] == idx) {
            crop_pos[i] = crop_pos[--n_crops];
            return;
        }
    }
}

/* the night: crops on watered soil grow a day; soil dries; out-of-season crops wither; weeds creep in */
void farm_new_day(void) {
    u16 i, idx, c, k;
    u16 smask = 1 << season;
    for (i = 0; i < n_crops; i++) {
        idx = crop_pos[i];
        c = farm_crop[idx] - 1;
        if (!(crop_seasons[c] & smask) && day == 28) {
            /* the season is ending and this crop can't take the next one */
            farm_o[idx] = 0;
            crop_forget(idx);
            i--;
            continue;
        }
        if (farm_g[idx] == MT_TILL_WET || weather == 1 || weather == 2) {
            if ((farm_age[idx] & 0x7F) < crop_days[c]) farm_age[idx]++;
        }
        farm_g[idx] = MT_TILL_DRY;
    }
    /* any watered soil without a crop dries too */
    for (idx = 0; idx < FARM_W * FARM_H; idx += 1) {
        if (farm_g[idx] == MT_TILL_WET) farm_g[idx] = MT_TILL_DRY;
    }
    /* a few weeds and stones come back */
    for (k = 0; k < 6; k++) {
        u16 x = 14 + (rnd() % 38), y = 22 + (rnd() % 19);
        idx = y * FARM_W + x;
        if (!farm_o[idx] && (farm_g[idx] == MT_GRASS0)) {
            farm_o[idx] = (k & 1) ? MT_WEEDS0 : MT_STONE0;
        }
    }
}

static u16 is_grass(u16 g) {
    /* grass and path tiles come right after the void metatile (0) in the farm set */
    return g == MT_GRASS0 || g == MT_GRASS0 + 1 || g == MT_GRASS0 + 2 || g == MT_GRASS0 + 3 || g == MT_GRASS0 + 4;
}

u16 farm_use(u16 p, u16 cx, u16 cy, u16 item) {
    u16 idx = cy * 64 + cx, g = cells[idx], o = ocells[idx];
    u16 fidx = cy * FARM_W + cx;
    if (cx >= FARM_W || cy >= FARM_H) return 0;
    if (item == IT_HOE) {
        if (!o && is_grass(g)) {
            set_cell(cx, cy, MT_TILL_DRY, 0);
            artifact_roll(p, 40);
            return 1;
        }
        return 0;
    }
    if (item == IT_WATERING_CAN) {
        if (mt_prop[g] & 2) {
            can_water = 40 + tool_lv[1] * 20;
            hud_dirty = 1;
            return 1;
        }
        if (g == MT_TILL_DRY) {
            if (!can_water) return 1;
            can_water--;
            set_cell(cx, cy, MT_TILL_WET, 0);
            return 1;
        }
        return g == MT_TILL_WET;
    }
    if (item_kind[item] == IK_SEED) {
        u16 c;
        if ((g != MT_TILL_DRY && g != MT_TILL_WET) || o) return 1;
        for (c = 0; c < CROP_COUNT; c++)
            if (crop_seed[c] == item) break;
        if (c == CROP_COUNT) return 1;
        if (!(crop_seasons[c] & (1 << season))) {
            ui_say(MSG_SEASON_NO, 0);
            return 1;
        }
        if (n_crops >= MAX_CROPS) return 1;
        farm_crop[idx] = c + 1;
        farm_age[idx] = 0;
        crop_pos[n_crops++] = idx;
        set_cell(cx, cy, crop_mt[c * 5], 1);
        inv_take(p, pl[p].sel, 1);
        pl[p].busy = 6;
        return 1;
    }
    if (item == IT_SCYTHE && farm_crop[idx]) {
        return farm_harvest(p, cx, cy);
    }
    if (item == IT_HOE && farm_crop[idx]) return 1;
    (void)fidx;
    return 0;
}

u16 farm_harvest(u16 p, u16 cx, u16 cy) {
    u16 idx = cy * 64 + cx, c, regrow;
    if (cx >= FARM_W || cy >= FARM_H || !farm_crop[idx]) return 0;
    c = farm_crop[idx] - 1;
    if (crop_stage(c, farm_age[idx]) != 4) return 1;
    if (!inv_add(p, crop_item[c], 1)) {
        ui_say(MSG_NOBAG, 0);
        return 1;
    }
    pl[p].busy = 10;
    skill_gain(p, SK_FARM, 8);
    if (skill_roll(p, SK_FARM, 3)) inv_add(p, crop_item[c], 1);   /* a bonus crop */
    regrow = crop_regrow[c];
    if (regrow) {
        farm_age[idx] = (crop_days[c] - regrow) | 0x80;
        set_cell(cx, cy, crop_metatile(idx), 1);
    } else {
        crop_forget(idx);
        set_cell(cx, cy, 0, 1);
    }
    return 1;
}

/* weeds, stones, twigs, stumps, boulders and logs - anywhere */
void world_debris_tool(u16 p, u16 cx, u16 cy, u16 tool) {
    u16 o, kind, x0 = cx, y0 = cy, w = 1, need = 0, give = 0, n = 1, ok = 0;
    eng_ax = cx;
    eng_ay = cy;
    eng_ocell_get();
    o = eng_ret;
    kind = eng_av >> 4;
    if (!o) return;
    switch (kind) {
    case 1: ok = 1; give = (rnd() & 1) ? IT_FIBER : 0; break;                     /* weeds: any tool */
    case 2: ok = tool == IT_PICKAXE; give = IT_STONE; break;
    case 3: ok = tool == IT_AXE; give = IT_WOOD; break;
    case 4: ok = tool == IT_AXE; need = 0; give = IT_WOOD; n = 4; w = 2;           /* stump 2x2 */
        x0 = cx - ((o - MT_STUMP0) & 1);
        y0 = cy - ((o - MT_STUMP0) >> 1);
        break;
    case 5: ok = tool == IT_PICKAXE; need = 1; give = IT_STONE; n = 6; w = 2;      /* boulder needs copper */
        x0 = cx - ((o - MT_BOULDER0) & 1);
        y0 = cy - ((o - MT_BOULDER0) >> 1);
        break;
    case 7: life_forage_pick(p, cx, cy); return;
    case 11: if (tool == IT_PICKAXE) life_ore(p, cx, cy, o); return;
    case 9: if (tool == IT_AXE) life_tree(p, cx, cy, o); return;
    case 10: if (tool == IT_AXE || tool == IT_PICKAXE) life_machine_pickup(p, cx, cy); return;
    case 8: ok = tool == IT_AXE; need = 1; give = IT_WOOD; n = 8; w = 2;           /* log 2x1 */
        x0 = cx - (o - MT_LOG0);
        break;
    default: return;
    }
    if (!ok) return;
    if (tool_lv[tool == IT_AXE ? 2 : 3] < need) {
        ui_say(MSG_NEED_UPGRADE, 0);
        return;
    }
    set_cell(x0, y0, 0, 1);
    if (kind == 2 || kind == 5) sfx(SFX_ROCK);
    else if (kind == 4 || kind == 8) sfx(SFX_TREE_FALL);
    if (w == 2) {
        set_cell(x0 + 1, y0, 0, 1);
        if (kind != 8) {
            set_cell(x0, y0 + 1, 0, 1);
            set_cell(x0 + 1, y0 + 1, 0, 1);
        }
    }
    if (give) inv_add(p, give, n);
    if (kind == 2) life_quarry_mark(cx, cy);
}

void farm_mark_loaded(void) {
    farm_fresh = 0;
}
