/* Super Moonlight Holler - more of farm life: chopping trees, foraging, Hattie's tool upgrades and smelting,
   Earl's coop and chickens, crafting, cooking, farm machines (sprinklers, jars, kegs, furnaces) and the
   Grange's community bundles */
#include <snes.h>
#include <string.h>
#include "game.h"

life_t life;
extern u16 say_num;
extern u16 crop_pos[400];
extern u16 n_crops;

#define M_NONE 0
#define M_SPRINK 1
#define M_QSPRINK 2
#define M_JAR 3
#define M_KEG 4
#define M_FURN 5
#define M_STATUE 6

static u16 hen_actor[MAX_HENS];
static u8 hen_dir[MAX_HENS], hen_t[MAX_HENS], hen_walk[MAX_HENS];
static u16 tree_x, tree_y, tree_n;

void life_new(void) {
    memset(&life, 0, sizeof(life));
    tree_n = 0;
}

static void clear_ui(void) {
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    ui_hud_force();
}

void add_gold(u16 v) {
    u16 g = gold + v;
    gold = g < gold ? 65535 : g;
    hud_dirty = 1;
}

static u16 take_gold(u16 v) {
    if (gold < v) return 0;
    gold -= v;
    hud_dirty = 1;
    return 1;
}

/* ------------------------------------------------------------------ trees */
void life_tree(u16 p, u16 cx, u16 cy, u16 o) {
    u16 part, x0, y0, need;
    if (o >= MT_OAK0 && o < MT_OAK0 + 6) part = o - MT_OAK0;
    else part = o - MT_PINE0;
    x0 = cx - (part & 1);
    y0 = cy - (part >> 1);
    need = 4 - tool_lv[IT_AXE - 1];
    if (need < 1) need = 1;
    if (tree_x == x0 && tree_y == y0) tree_n++;
    else {
        tree_x = x0;
        tree_y = y0;
        tree_n = 1;
    }
    if (tree_n < need) return;
    tree_n = 0;
    tree_x = 0xFFFF;
    /* it falls: a stump is left where the trunk stood */
    sfx(SFX_TREE_FALL);
    set_cell(x0, y0, 0, 1);
    set_cell(x0 + 1, y0, 0, 1);
    set_cell(x0, y0 + 1, MT_STUMP0, 1);
    set_cell(x0 + 1, y0 + 1, MT_STUMP0 + 1, 1);
    set_cell(x0, y0 + 2, MT_STUMP0 + 2, 1);
    set_cell(x0 + 1, y0 + 2, MT_STUMP0 + 3, 1);
    inv_add(p, IT_WOOD, 12 + skill_lv(p, SK_FORAGE));
    inv_add(p, IT_SAP, 2);
    skill_gain(p, SK_FORAGE, 12);
    if (rnd() & 1) inv_add(p, IT_TREE_SEED, 1);
    ui_say_num(MSG_TREE_DOWN, 0, 12);
}

/* ------------------------------------------------------------------ foraging: six spots an area, new each day */
static u16 fseed;

static u16 forage_area(void) {
    return area == AREA_MEADOW || area == AREA_LAKE || area == AREA_TOWN || area == AREA_MOUNTAIN ||
           area == AREA_BEACH || area == AREA_DESERT || area == AREA_BUSSTOP;
}

static u16 frnd(void) {
    fseed = fseed * 25173 + 13849;
    return fseed >> 4;
}

/* finds forage spot k's cell; returns 0 if it does not fit */
static u16 forage_cell(u16 k, u16 *cx, u16 *cy) {
    u16 w = area_hdr[0], h = area_hdr[1], i;
    fseed = day * 97 + season * 1009 + year * 13 + area * 7919;
    for (i = 0; i <= k; i++) {
        *cx = 2 + frnd() % (w - 4);
        *cy = 2 + frnd() % (h - 4);
    }
    eng_ax = *cx;
    eng_ay = *cy;
    eng_cell_get();
    if ((eng_ret < MT_GRASS0 || eng_ret > MT_GRASS0 + 2) && eng_ret != MT_SAND) return 0;
    eng_ocell_get();
    return eng_ret == 0;
}

void life_forage_spawn(void) {
    u16 k, cx, cy;
    if (!forage_area()) return;
    for (k = 0; k < 6; k++) {
        if (life.forage_got[area] & (1 << k)) continue;
        if (forage_cell(k, &cx, &cy))
            set_cell(cx, cy, area == AREA_BEACH ? MT_T_FORAGE_SHELL : (area == AREA_DESERT ? MT_T_FORAGE_DESERT : MT_FORAGE0 + season), 1);
    }
}

void life_forage_pick(u16 p, u16 cx, u16 cy) {
    u16 k, x, y, n;
    u8 *t;
    for (k = 0; k < 6; k++) {
        forage_cell(k, &x, &y);
        if (x == cx && y == cy) break;
    }
    if (k < 6) life.forage_got[area] |= 1 << k;
    set_cell(cx, cy, 0, 1);
    t = season == 0 ? forage_spring : (season == 1 ? forage_summer : (season == 2 ? forage_fall : forage_winter));
    if (area == AREA_BEACH) t = forage_beach;
    if (area == AREA_DESERT) t = forage_desert;
    for (n = 0; t[n]; n++) {
    }
    say_item = t[rnd() % n];
    if (!inv_add(p, say_item, 1)) {
        ui_say(MSG_NOBAG, 0);
        return;
    }
    if (skill_roll(p, SK_FORAGE, 5)) inv_add(p, say_item, 1);
    skill_gain(p, SK_FORAGE, 7);
    ui_say(MSG_FORAGE_GOT, 0);
}

/* ------------------------------------------------------------------ the Willow Ridge quarry: new rocks every morning */
#define QX 42
#define QY 6
#define QW 11
#define QH 10

static void quarry_cell(u16 k, u16 *cx, u16 *cy, u16 *mt) {
    u16 i, r = 0;
    fseed = day * 131 + season * 977 + year * 31 + 5;
    for (i = 0; i <= k; i++) {
        *cx = QX + frnd() % QW;
        *cy = QY + frnd() % QH;
        r = frnd() % 100;
    }
    *mt = r < 55 ? MT_T_STONE0 + (k & 1) : (r < 80 ? MT_T_ORE_COPPER : (r < 95 ? MT_T_ORE_IRON : MT_T_ORE_GOLD));
}

static void quarry_spawn(void) {
    u16 k, x, y, mt;
    for (k = 0; k < 14; k++) {
        if (life.quarry_got & (1 << k)) continue;
        quarry_cell(k, &x, &y, &mt);
        eng_ax = x;
        eng_ay = y;
        eng_ocell_get();
        if (!eng_ret) set_cell(x, y, mt, 1);
    }
}

void life_quarry_mark(u16 cx, u16 cy) {
    u16 k, x, y, mt;
    if (area != AREA_MOUNTAIN) return;
    for (k = 0; k < 14; k++) {
        quarry_cell(k, &x, &y, &mt);
        if (x == cx && y == cy) life.quarry_got |= 1 << k;
    }
}

void life_ore(u16 p, u16 cx, u16 cy, u16 o) {
    inv_add(p, IT_STONE, 1);
    skill_gain(p, SK_MINE, 6);
    if (skill_roll(p, SK_MINE, 5)) inv_add(p, o == MT_T_ORE_COPPER ? IT_COPPER_ORE : (o == MT_T_ORE_IRON ? IT_IRON_ORE : IT_GOLD_ORE), 1);
    inv_add(p, o == MT_T_ORE_COPPER ? IT_COPPER_ORE : (o == MT_T_ORE_IRON ? IT_IRON_ORE : IT_GOLD_ORE), 2);
    if ((rnd() & 7) == 0) inv_add(p, IT_COAL, 1);
    set_cell(cx, cy, 0, 1);
    life_quarry_mark(cx, cy);
}

/* ------------------------------------------------------------------ minecarts and the bus */
static void travel(u8 *d) {
    ui_fade(1);
    world_load(d[0], d[1] * 16 + 8, d[2] * 16 + 12, D_DOWN);
    ui_hud_force();
    ui_fade(0);
}

void life_cart(u16 p, u16 arg) {
    u16 labels[5], dest[4], n = 0, k;
    if (!life.carts) {
        if (!ui_yesno(MSG_CART_BROKEN)) return;
        if (!take_gold(5000)) {
            ui_say(MSG_NOT_ENOUGH, 0);
            return;
        }
        life.carts = 1;
        ui_say(MSG_CART_FIXED, 0);
        return;
    }
    for (k = 0; k < 4; k++) {
        if (k == arg) continue;
        labels[n] = W_BUS_STOP + k;
        dest[n++] = k;
    }
    labels[n] = W_LEAVE;
    k = ui_menu(n + 1, labels, 0);
    if (k == n) return;
    travel(&cart_dest[dest[k] * 3]);
    (void)p;
}

void life_bus(u16 p, u16 arg) {
    if (arg == 1) {
        if (ui_yesno(MSG_BUS_HOME)) travel(&bus_dest[0]);
        return;
    }
    if (!life.bus) {
        if (!ui_yesno(MSG_BUS_BROKEN)) return;
        if (!take_gold(20000)) {
            ui_say(MSG_NOT_ENOUGH, 0);
            return;
        }
        life.bus = 1;
        ui_say(MSG_BUS_FIXED, 0);
        return;
    }
    if (minutes < 240 || minutes > 660) {
        ui_say(MSG_BUS_CLOSED, 0);
        return;
    }
    if (!ui_yesno(MSG_BUS_ASK)) return;
    if (!take_gold(500)) {
        ui_say(MSG_NOT_ENOUGH, 0);
        return;
    }
    travel(&bus_dest[3]);
    ui_say(MSG_BUS_ARRIVE, 0);
    (void)p;
}

/* ------------------------------------------------------------------ Hattie: upgrades and smelting */
static const u16 upg_gold[3] = {2000, 5000, 10000};
static const u16 upg_bar[3] = {IT_COPPER_BAR, IT_IRON_BAR, IT_GOLD_BAR};

static void upgrade(u16 p) {
    u16 labels[7], k, tool, lv;
    labels[0] = W_HOE;
    labels[1] = W_WATERING_CAN;
    labels[2] = W_AXE;
    labels[3] = W_PICKAXE;
    labels[4] = W_FISHING_ROD;
    labels[5] = W_SWORD;
    labels[6] = W_BACK;
    k = ui_menu(7, labels, 0);
    if (k == 6) return;
    tool = k < 4 ? IT_HOE + k : (k == 4 ? IT_FISHING_ROD : IT_SWORD);
    lv = tool_lv[tool - 1];
    if (lv >= 3) {
        ui_say(MSG_UPG_MAX, 0);
        return;
    }
    ui_say(MSG_UPG_FX0 + k, 0);
    say_num = upg_gold[lv];
    if (!ui_yesno(MSG_UPG_ASK0 + lv)) return;
    k = gold < upg_gold[lv];
    if (inv_count(p, upg_bar[lv]) < 5) k = 1;
    if (k) {
        ui_say(MSG_UPG_POOR, 0);
        return;
    }
    take_gold(upg_gold[lv]);
    inv_remove(p, upg_bar[lv], 5);
    tool_lv[tool - 1] = lv + 1;
    ui_say(MSG_UPG_DONE, 0);
}

static void smelt(u16 p) {
    u16 labels[4], k, ore, n, coal;
    labels[0] = W_COPPER;
    labels[1] = W_IRON;
    labels[2] = W_GOLD;
    labels[3] = W_BACK;
    k = ui_menu(4, labels, 0);
    if (k == 3) return;
    ore = IT_COPPER_ORE + k;
    n = inv_count(p, ore) / 5;
    coal = inv_count(p, IT_COAL);
    if (coal < n) n = coal;
    if (!n) {
        ui_say(MSG_SMELT_NONE, 0);
        return;
    }
    inv_remove(p, ore, n * 5);
    inv_remove(p, IT_COAL, n);
    inv_add(p, IT_COPPER_BAR + k, n);
    ui_say_num(MSG_SMELT_DONE, 0, n);
}

/* the smithy counter, with Hattie behind it */
void life_smithy(u16 p, u16 who) {
    u16 labels[6];
    labels[0] = W_BUY;
    labels[1] = W_UPGRADE;
    labels[2] = W_SMELT;
    labels[3] = W_TALK;
    labels[4] = W_GEODES;
    labels[5] = W_LEAVE;
    switch (ui_menu(6, labels, 0)) {
    case 0: ui_shop(4); break;
    case 1: upgrade(p); break;
    case 2: smelt(p); break;
    case 3: npc_talk(p, who); break;
    case 4: geode_crack(p); break;
    }
}

/* ------------------------------------------------------------------ Earl: the coop and chickens */
static void build_coop(void) {
    u16 r, c;
    for (r = 0; r < COOP_H; r++)
        for (c = 0; c < COOP_W; c++) farm_o[(COOP_Y + r) * FARM_W + COOP_X + c] = MT_COOP0 + r * COOP_W + c;
}

void life_ranch(u16 p) {
    u16 labels[3], i;
    ui_say(MSG_RANCH_HI, 0);
    labels[0] = W_COOP;
    labels[1] = W_CHICKEN;
    labels[2] = W_LEAVE;
    switch (ui_menu(3, labels, 0)) {
    case 0:
        if (life.coop_built) {
            ui_say(MSG_COOP_HAVE, 0);
            break;
        }
        if (!ui_yesno(MSG_COOP_ASK)) break;
        i = gold < 4000;
        if (inv_count(p, IT_WOOD) < 150) i = 1;
        if (inv_count(p, IT_STONE) < 50) i = 1;
        if (i) {
            ui_say(MSG_NOT_ENOUGH, 0);
            break;
        }
        take_gold(4000);
        inv_remove(p, IT_WOOD, 150);
        inv_remove(p, IT_STONE, 50);
        life.coop_built = 1;
        build_coop();
        ui_say(MSG_COOP_BUILT, 0);
        break;
    case 1:
        if (!life.coop_built) {
            ui_say(MSG_COOP_NONE, 0);
            break;
        }
        for (i = 0; i < MAX_HENS; i++)
            if (!life.hen[i].on) break;
        if (i == MAX_HENS) {
            ui_say(MSG_CHICK_FULL, 0);
            break;
        }
        if (!ui_yesno(MSG_CHICK_ASK)) break;
        if (!take_gold(800)) {
            ui_say(MSG_NOT_ENOUGH, 0);
            break;
        }
        life.hen[i].on = 1;
        life.hen[i].hearts = 2;
        life.hen[i].age = 0;
        life.hen[i].petted = 0;
        ui_say(MSG_CHICK_NEW, 0);
        break;
    }
}

/* the coop: hens wander, the feeder takes hay, the nest boxes give eggs */
static void hen_gfx(u16 a, u16 col, u16 dir, u16 walk) {
    u16 facing = dir == D_DOWN ? 0 : (dir == D_UP ? 1 : 2);
    u16 f = ((8 + col) * 3 + facing) * 2 + (walk ? ((frame_count >> 3) & 1) : 0);
    act_fsrc[a] = animals_ptr[0] + f * 128;
    act_fbank[a] = animals_ptr[1];
    act_attr[a] = 0x2C | (dir == D_LEFT ? 0x40 : 0);
}

void life_spawn(void) {
    u16 i, a, k = 0;
    memset(hen_actor, 0, sizeof(hen_actor));
    if (area == AREA_FARM && life.coop_built) {
        /* the farm cells came from farm memory; make sure the coop is drawn */
        u16 r, c;
        for (r = 0; r < COOP_H; r++)
            for (c = 0; c < COOP_W; c++) {
                u16 idx = (COOP_Y + r) * 64 + COOP_X + c;
                if (ocells[idx] != MT_COOP0 + r * COOP_W + c) set_cell(COOP_X + c, COOP_Y + r, MT_COOP0 + r * COOP_W + c, 1);
            }
    }
    life_forage_spawn();
    if (area == AREA_MOUNTAIN) quarry_spawn();
    if (area != AREA_COOP) return;
    eng_src = animals_ptr[2];
    eng_srcb = animals_ptr[3];
    eng_dst = (u16)&pal_ram[6 * 16];
    eng_dstb = 0x7E;
    eng_len = 32;
    eng_copy();
    pal_dirty |= 1 << 6;
    for (i = 0; i < MAX_HENS; i++) {
        if (!life.hen[i].on) continue;
        a = SLOT_ANIMAL + k++;
        hen_actor[i] = a;
        act_on[a] = 2;
        act_x[a] = (5 + (i % 4)) * 16 + 8;
        act_y[a] = (6 + (i / 4) * 2) * 16 + 8;
        act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
        act_solid[a] = 0;
        hen_dir[i] = rnd() & 3;
        hen_t[i] = 1 + (rnd() & 63);
        hen_walk[i] = 0;
        hen_gfx(a, i & 1, hen_dir[i], 0);
    }
}

void life_frame(void) {
    u16 i, a;
    if (area != AREA_COOP) return;
    for (i = 0; i < MAX_HENS; i++) {
        a = hen_actor[i];
        if (!a) continue;
        if (hen_walk[i]) {
            s16 dx = 0, dy = 0;
            if (hen_dir[i] == D_LEFT) dx = -1;
            else if (hen_dir[i] == D_RIGHT) dx = 1;
            else if (hen_dir[i] == D_UP) dy = -1;
            else dy = 1;
            eng_av = a;
            eng_ax = dx;
            eng_ay = dy;
            eng_move();
            if (eng_ret || !--hen_walk[i]) {
                hen_walk[i] = 0;
                hen_t[i] = 30 + (rnd() & 63);
            }
        } else if (!--hen_t[i]) {
            hen_dir[i] = rnd() & 3;
            hen_walk[i] = 6 + (rnd() & 15);
        }
        hen_gfx(a, i & 1, hen_dir[i], hen_walk[i]);
    }
}

u16 life_hen_at(u16 cx, u16 cy) {
    u16 i, a;
    for (i = 0; i < MAX_HENS; i++) {
        a = hen_actor[i];
        if (a && (act_x[a] >> 4) == cx && ((act_y[a] - 4) >> 4) == cy) return i;
    }
    return 0xFF;
}

void life_hen_pet(u16 i) {
    if (!life.hen[i].petted) {
        life.hen[i].petted = 1;
        if (life.hen[i].hearts < 10) life.hen[i].hearts++;
    }
    ui_say(MSG_HEN_PET, 0);
}

void life_coop_spot(u16 p, u16 arg) {
    u16 item = pl[p].item[pl[p].sel];
    if (arg == 0) {
        if (life.coop_hay) ui_say(MSG_COOP_FULL, 0);
        else if (item == IT_HAY) {
            u16 n = 0, i;
            for (i = 0; i < MAX_HENS; i++) n += life.hen[i].on;
            if (!n) n = 1;
            if (n > pl[p].count[pl[p].sel]) n = pl[p].count[pl[p].sel];
            inv_take(p, pl[p].sel, n);
            life.coop_hay = 1;
            ui_say(MSG_COOP_HAY, 0);
        } else ui_say(MSG_COOP_NOHAY, 0);
        return;
    }
    if (!life.eggs && !life.big_eggs) {
        ui_say(MSG_EGG_NONE, 0);
        return;
    }
    inv_add(p, IT_EGG, life.eggs);
    inv_add(p, IT_LARGE_EGG, life.big_eggs);
    ui_say_num(MSG_EGG_GOT, 0, life.eggs + life.big_eggs);
    life.eggs = 0;
    life.big_eggs = 0;
}

/* ------------------------------------------------------------------ crafting and cooking */
static u16 slot_of(u16 p, u16 item) {
    u16 s;
    for (s = 0; s < INV; s++) {
        u16 it = pl[p].item[s];
        if (!it) continue;
        if (item == 255 ? item_kind[it] == IK_FISH : it == item) return s;
    }
    return 0xFF;
}

static u16 have(u16 p, u16 item, u16 n) {
    if (item == 255) return slot_of(p, 255) != 0xFF;
    return inv_count(p, item) >= n;
}

static void recipe_menu(u16 p, u8 *rec, u16 n, u16 done_msg) {
    u16 labels[28], i, k;
    u8 *r;
    for (i = 0; i < n; i++) labels[i] = item_name[rec[i * 7]];
    k = ui_list(n, labels);
    if (k >= n) return;
    r = &rec[k * 7];
    for (i = 0; i < 3; i++)
        if (r[1 + i * 2] && !have(p, r[1 + i * 2], r[2 + i * 2])) {
            ui_say(MSG_CRAFT_NEED, 0);
            return;
        }
    for (i = 0; i < 3; i++) {
        u16 it = r[1 + i * 2];
        if (!it) continue;
        if (it == 255) inv_take(p, slot_of(p, 255), 1);
        else inv_remove(p, it, r[2 + i * 2]);
    }
    say_item = r[0];
    if (!inv_add(p, r[0], 1)) {
        ui_say(MSG_NOBAG, 0);
        return;
    }
    ui_say(done_msg, 0);
}

void life_craft(u16 p) {
    recipe_menu(p, craft_rec, CRAFT_REC_N, MSG_CRAFT_DONE);
}

void life_cook(u16 p) {
    recipe_menu(p, cook_rec, ext_cook_count(), MSG_COOK_DONE);
}

/* ------------------------------------------------------------------ farm machines */
static u16 mach_find(u16 idx) {
    u16 i;
    for (i = 0; i < MAX_MACH; i++)
        if (life.mkind[i] && life.mpos[i] == idx) return i;
    return 0xFF;
}

static u16 mach_kind_of(u16 item) {
    switch (item) {
    case IT_SPRINKLER: return M_SPRINK;
    case IT_QUALITY_SPRINKLER: return M_QSPRINK;
    case IT_JAR: return M_JAR;
    case IT_KEG: return M_KEG;
    case IT_FURNACE: return M_FURN;
    case IT_GOLDEN_GUINEA_PIG_STATUE: return M_STATUE;
    }
    return 0;
}

static const u16 mach_mt[7] = {0, MT_M_SPRINKLER, MT_M_QSPRINKLER, MT_M_JAR, MT_M_KEG, MT_M_FURNACE, MT_M_STATUE};
static const u16 mach_item[7] = {0, IT_SPRINKLER, IT_QUALITY_SPRINKLER, IT_JAR, IT_KEG, IT_FURNACE,
                                 IT_GOLDEN_GUINEA_PIG_STATUE};

/* holding a machine and pressing B in front of an empty farm cell: put it down */
u16 life_place(u16 p, u16 cx, u16 cy) {
    u16 item = pl[p].item[pl[p].sel], k = mach_kind_of(item), i, a;
    if (!k || area != AREA_FARM) return 0;
    eng_ax = cx;
    eng_ay = cy;
    eng_ocell_get();
    if (eng_ret) return 0;
    eng_cell_get();
    if (eng_av & 3) {
        ui_say(MSG_PLACE_NO, 0);
        return 1;
    }
    for (a = 0; a < 32; a++)
        if (act_on[a] && (act_x[a] >> 4) == cx && ((act_y[a] - 4) >> 4) == cy) return 0;
    for (i = 0; i < MAX_MACH; i++)
        if (!life.mkind[i]) break;
    if (i == MAX_MACH) {
        ui_say(MSG_PLACE_NO, 0);
        return 1;
    }
    life.mkind[i] = k;
    life.mpos[i] = cy * 64 + cx;
    life.min[i] = 0;
    life.mdays[i] = 0;
    set_cell(cx, cy, mach_mt[k], 1);
    inv_take(p, pl[p].sel, 1);
    return 1;
}

static u16 product(u16 kind, u16 in) {
    if (kind == M_FURN) return in;
    if (kind == M_JAR) return item_fruit[in] ? IT_JAM : IT_PICKLES;
    return item_fruit[in] ? IT_WINE : IT_JUICE;
}

void life_machine(u16 p, u16 cx, u16 cy) {
    u16 m = mach_find(cy * 64 + cx), item = pl[p].item[pl[p].sel], k;
    if (ext_chest_open(p, cx, cy)) return;
    if (m == 0xFF) return;
    k = life.mkind[m];
    if (k == M_SPRINK || k == M_QSPRINK) {
        ui_say(MSG_SPRINK, 0);
        return;
    }
    if (k == M_STATUE) {
        /* one treasure a day; it waits for you if you don't come by */
        if (!life.min[m]) {
            ui_say(MSG_STATUE_LOOK, 0);
            return;
        }
        say_item = life.min[m];
        if (!inv_add(p, say_item, 1)) {
            ui_say(MSG_NOBAG, 0);
            return;
        }
        life.min[m] = 0;
        ui_say(MSG_STATUE_GIFT, 0);
        return;
    }
    if (life.min[m]) {
        if (life.mdays[m]) {
            ui_say(MSG_MACH_WORK, 0);
            return;
        }
        say_item = product(k, life.min[m]);
        if (!inv_add(p, say_item, 1)) {
            ui_say(MSG_NOBAG, 0);
            return;
        }
        life.min[m] = 0;
        ui_say(MSG_MACH_TAKE, 0);
        return;
    }
    if (k == M_FURN) {
        u16 ok = item >= IT_COPPER_ORE && item <= IT_GOLD_ORE;
        if (ok && inv_count(p, item) < 5) ok = 0;
        if (ok && !inv_count(p, IT_COAL)) ok = 0;
        if (ok) {
            inv_remove(p, item, 5);
            inv_remove(p, IT_COAL, 1);
            life.min[m] = IT_COPPER_BAR + (item - IT_COPPER_ORE);
            life.mdays[m] = 1;
            say_item = item;
            ui_say(MSG_MACH_PUT, 0);
        } else ui_say(MSG_MACH_FURN, 0);
        return;
    }
    if (item && (item_kind[item] == IK_CROP || item_kind[item] == IK_FORAGE)) {
        inv_take(p, pl[p].sel, 1);
        life.min[m] = item;
        life.mdays[m] = k == M_JAR ? 3 : (item_fruit[item] ? 7 : 4);
        say_item = item;
        ui_say(MSG_MACH_PUT, 0);
    } else ui_say(k == M_JAR ? MSG_MACH_JAR : MSG_MACH_KEG, 0);
}

/* pickaxe or axe on an empty machine: pick it back up */
void life_machine_pickup(u16 p, u16 cx, u16 cy) {
    u16 m = mach_find(cy * 64 + cx);
    if (ext_chest_pickup(p, cx, cy)) return;
    if (m == 0xFF || (life.min[m] && life.mkind[m] != M_STATUE)) return;
    if (life.mkind[m] == M_STATUE && life.min[m]) return;   /* take today's treasure first */
    if (!inv_add(p, mach_item[life.mkind[m]], 1)) return;
    life.mkind[m] = 0;
    set_cell(cx, cy, 0, 1);
}

static void wet(s16 x, s16 y) {
    u16 idx;
    if (x < 0 || y < 0 || x >= FARM_W || y >= FARM_H) return;
    idx = y * FARM_W + x;
    if (farm_g[idx] == MT_TILL_DRY) farm_g[idx] = MT_TILL_WET;
}

/* ------------------------------------------------------------------ the Grange bundles */
static void bundle_show(u16 b) {
    u16 j;
    memset(bg3map, 0, 2048);
    ui_box(2, 3, 28, 12);
    ui_text_at(4, 4, bundle_name[b], 0);
    for (j = 0; j < 4; j++) {
        ui_text_at(4, 6 + j * 2, item_name[bundle_items[b * 6 + j]], 0);
        ui_text_at(24, 6 + j * 2, (life.bundle[b] & (1 << j)) ? W_HAVE : W_NEED, 0);
    }
    bg3_dirty = 1;
    do {
        wait_frame();
    } while (!((pad_hit[0] | pad_hit[1]) & (KEY_A | KEY_B)));
    clear_ui();
}

void life_bundle(u16 p) {
    u16 item = pl[p].item[pl[p].sel], b, j;
    if (item) {
        for (b = 0; b < BUNDLE_N; b++)
            for (j = 0; j < 4; j++)
                if (bundle_items[b * 6 + j] == item && !(life.bundle[b] & (1 << j))) goto found;
    }
    {
        u16 labels[BUNDLE_N + 1];
        ui_say(MSG_BUNDLE_HI, 0);
        for (b = 0; b < BUNDLE_N; b++) labels[b] = bundle_name[b];
        labels[BUNDLE_N] = W_BACK;
        b = ui_menu(BUNDLE_N + 1, labels, 0);
        if (b < BUNDLE_N) bundle_show(b);
    }
    return;
found:
    inv_take(p, pl[p].sel, 1);
    life.bundle[b] |= 1 << j;
    say_item = item;
    ui_say(MSG_BUNDLE_ADD, 0);
    if (life.bundle[b] == 15) {
        say_item = bundle_items[b * 6 + 4];
        inv_add(p, say_item, bundle_items[b * 6 + 5]);
        add_gold(500);
        ui_say_num(MSG_BUNDLE_DONE, 0, bundle_items[b * 6 + 5]);
        if (b == 7 && !life.carts) {            /* the Smiths bundle */
            life.carts = 1;
            ui_say(MSG_CART_SMITHS, 0);
        }
        for (b = 0; b < BUNDLE_N; b++)
            if (life.bundle[b] != 15) return;
        if (!life.bundles_all) {
            life.bundles_all = 1;
            life.bus = 1;
            add_gold(5000);
            ui_say(MSG_BUNDLE_ALL, 0);
        }
    }
}

/* ------------------------------------------------------------------ the night */
void life_new_day(void) {
    u16 i;
    memset(life.forage_got, 0, sizeof(life.forage_got));
    life.quarry_got = 0;
    /* hens: fed ones lay, petted ones warm up; big eggs from happy hens */
    for (i = 0; i < MAX_HENS; i++) {
        hen_t_ *h = &life.hen[i];
        if (!h->on) continue;
        if (h->age < 255) h->age++;
        if (life.coop_hay) {
            if (h->age >= 3) {
                if (h->hearts >= 6 && (rnd() & 1)) life.big_eggs++;
                else life.eggs++;
            }
        } else if (h->hearts) h->hearts--;
        h->petted = 0;
    }
    if (life.eggs > 99) life.eggs = 99;
    if (life.big_eggs > 99) life.big_eggs = 99;
    life.coop_hay = (fam.stage == 4 && life.coop_built);   /* the farmhand fills the feeder too */
    /* machines tick; sprinklers water around themselves (after the soil dried) */
    for (i = 0; i < MAX_MACH; i++) {
        u16 k = life.mkind[i], x, y;
        if (!k) continue;
        if (life.mdays[i]) life.mdays[i]--;
        if (k == M_STATUE && !life.min[i]) life.min[i] = statue_items[rnd() % STATUE_N];
        x = life.mpos[i] & 63;
        y = life.mpos[i] >> 6;
        if (k == M_SPRINK || k == M_QSPRINK) {
            wet(x - 1, y);
            wet(x + 1, y);
            wet(x, y - 1);
            wet(x, y + 1);
            if (k == M_QSPRINK) {
                wet(x - 1, y - 1);
                wet(x + 1, y - 1);
                wet(x - 1, y + 1);
                wet(x + 1, y + 1);
            }
        }
    }
}
