/* Super Moonlight Holler - town life: the four festivals, mail, the Help Wanted board, dating and marrying a
   villager (single player), and trees you plant: fruit trees and tree seeds */
#include <snes.h>
#include <string.h>
#include "game.h"

town_t town;
extern u16 say_num;

#define FEST_EGG 1
#define FEST_COOK 2
#define FEST_FAIR 3
#define FEST_MOON 4
#define MAIL_FRIEND 200

static u16 egg_timer, egg_got, morning_note;
static u8 fest_spot[3];

void town_new(void) {
    memset(&town, 0, sizeof(town));
    egg_timer = 0;
    morning_note = 0;
}

/* ------------------------------------------------------------------ festivals */
u16 fest_today(void) {
    if (season == 0 && day == 13) return FEST_EGG;
    if (season == 1 && day == 11) return FEST_COOK;
    if (season == 2 && day == 16) return FEST_FAIR;
    if (season == 3 && day == 25) return FEST_MOON;
    return 0;
}

static u16 fest_on(void) {
    return fest_today() && minutes >= 180 && minutes < 480;
}

/* where villagers stand: festivals gather folks in the square; a spouse lives on the farm */
u8 *town_sched(u16 n, u8 *s) {
    static const u8 ring[16 * 2] = {32, 17, 27, 13, 29, 13, 34, 13, 37, 13, 27, 20, 29, 20, 34, 20,
                                    37, 20, 28, 17, 36, 17, 30, 18, 35, 18, 30, 16, 35, 16, 33, 19};
    u16 b = minutes < 360 ? 0 : (minutes < 720 ? 1 : 2);
    if (fest_today() && minutes < 480) {
        u16 k = n == NPC_HOBBS ? 0 : (n < NPC_HOBBS ? n + 1 : n);
        fest_spot[0] = AREA_TOWN;
        fest_spot[1] = ring[k * 2];
        fest_spot[2] = ring[k * 2 + 1];
        return fest_spot;
    }
    if (town.spouse == n + 1 && town.wed == 2) {
        fest_spot[0] = b == 1 ? AREA_FARM : AREA_FARMHOUSE;
        fest_spot[1] = b == 1 ? 14 : 9;
        fest_spot[2] = b == 1 ? 10 : 8;
        return fest_spot;
    }
    return s;
}

static void add_pts(u16 n, s16 v) {
    s16 f = (s16)friend_pts[n] + v;
    friend_pts[n] = f < 0 ? 0 : (f > 250 ? 250 : f);
}

static void egg_start(void) {
    u16 k = 0, tries = 0, x, y;
    egg_got = 0;
    while (k < 12 && tries < 200) {
        tries++;
        x = 22 + rnd() % 22;
        y = 9 + rnd() % 22;
        eng_ax = x;
        eng_ay = y;
        eng_cell_get();
        if (eng_av & 3) continue;
        eng_ocell_get();
        if (eng_ret) continue;
        set_cell(x, y, MT_T_FEST_EGG, 1);
        k++;
    }
    egg_timer = 60 * 50;
    ui_say(MSG_EGG_GO, 0);
}

void town_egg_pick(u16 cx, u16 cy) {
    if (!egg_timer) return;
    set_cell(cx, cy, 0, 1);
    egg_got++;
}

static void egg_end(void) {
    u16 x, y;
    memset(bg3map, 0, 7 * 2);
    memset(&bg3map[32], 0, 7 * 2);
    memset(&bg3map[64], 0, 7 * 2);
    bg3_dirty = 1;
    /* sweep up any eggs nobody found */
    if (area == AREA_TOWN)
        for (y = 8; y < 32; y++)
        for (x = 20; x < 46; x++)
            if (ocells[y * 64 + x] == MT_T_FEST_EGG) set_cell(x, y, 0, 1);
    if (egg_got >= 9) {
        add_gold(1000);
        inv_add(0, IT_RAINBOW_SHELL, 1);
        ui_say_num(MSG_EGG_WIN, npc_name[NPC_HOBBS], egg_got);
    } else {
        add_gold(100 + egg_got * 20);
        ui_say_num(MSG_EGG_LOSE, npc_name[NPC_HOBBS], egg_got);
    }
}

void town_frame(void) {
    if (!egg_timer) return;
    if (area != AREA_TOWN) {
        egg_timer = 0;      /* walked off: the whistle blows */
        egg_end();
        ui_hud_force();
        return;
    }
    if ((egg_timer % 60) == 0) {
        ui_box(0, 0, 7, 3);
        ui_num_at(1, 1, egg_timer / 60, 2, 0);
        ui_num_at(4, 1, egg_got, 2, 0);
        bg3_dirty = 1;
    }
    if (!--egg_timer || egg_got >= 12) {
        egg_timer = 0;
        egg_end();
    }
}

static void fest_hobbs(u16 p) {
    u16 f = fest_today(), item = pl[p].item[pl[p].sel], v;
    if (town.fest_done) {
        ui_say(MSG_FEST_DONE, npc_name[NPC_HOBBS]);
        return;
    }
    if (f == FEST_EGG) {
        if (ui_yesno(MSG_EGG_START)) {
            town.fest_done = 1;
            egg_start();
        }
        return;
    }
    if (f == FEST_MOON) {
        ui_say(MSG_MOON_FRIEND, npc_name[town.secret]);
        return;
    }
    if (!item || item_kind[item] == IK_TOOL) {
        ui_say(f == FEST_COOK ? MSG_COOK_HOLD : MSG_FAIR_HOLD, npc_name[NPC_HOBBS]);
        return;
    }
    say_item = item;
    if (!ui_yesno(f == FEST_COOK ? MSG_COOK_ASK : MSG_FAIR_ASK)) return;
    inv_take(p, pl[p].sel, 1);
    town.fest_done = 1;
    v = item_sell[item];
    if (f == FEST_COOK) {
        s16 d = v >= 250 ? 50 : (v >= 60 ? 20 : -10);
        u16 n;
        for (n = 0; n < NPC_COUNT; n++) add_pts(n, d);
        ui_say(v >= 250 ? MSG_COOK_GREAT : (v >= 60 ? MSG_COOK_OK : MSG_COOK_BAD), 0);
    } else {
        if (v >= 300) {
            add_gold(2000);
            ui_say(MSG_FAIR_1, 0);
        } else if (v >= 100) {
            add_gold(1000);
            ui_say(MSG_FAIR_2, 0);
        } else {
            add_gold(300);
            ui_say(MSG_FAIR_3, 0);
        }
    }
}

/* ------------------------------------------------------------------ talking to villagers: festival, quests, love */
static u16 marry_low(u16 n);

u16 town_npc_talk(u16 p, u16 n) {
    u16 item = pl[p].item[pl[p].sel];
    if (fest_on() && n == NPC_HOBBS && area == AREA_TOWN) {
        fest_hobbs(p);
        return 1;
    }
    if (fest_on() && fest_today() == FEST_MOON && n == town.secret && !town.fest_done && item &&
        item_kind[item] != IK_TOOL) {
        say_item = item;
        inv_take(p, pl[p].sel, 1);
        inv_add(p, IT_MOON_PIE, 1);
        add_pts(n, 75);
        town.fest_done = 1;
        ui_say(MSG_MOON_GIFT, npc_name[n]);
        return 1;
    }
    if (n == NPC_AMOS && met[n] && (!item || item_kind[item] == IK_TOOL)) {
        /* a word from the pulpit, then a prayer if you like */
        if (!talked_today[n]) {
            talked_today[n] = 1;
            add_pts(n, 10);
        }
        ui_say(ln_chat[n * 5 + (day % 5)], npc_name[n]);
        if (town.blessed) ui_say(MSG_PRAY_AGAIN, npc_name[n]);
        else if (ui_yesno(MSG_PRAY_ASK)) {
            town.blessed = 3;
            sfx(SFX_BELL);
            ui_say(MSG_PRAY, npc_name[n]);
        }
        return 1;
    }
    if (town.quest_days && town.quest_npc == n && item == town.quest_item) {
        u16 r = item_sell[item] * 3;
        if (r < 150) r = 150;
        inv_take(p, pl[p].sel, 1);
        add_gold(r);
        add_pts(n, 25);
        town.quest_days = 0;
        say_item = item;
        ui_say_num(MSG_QUEST_DONE, npc_name[n], r);
        return 1;
    }
    if (item == IT_BOUQUET) {
        u16 no = !npc_marry[n], tk = ext_npc_taken(n);
        if (tk) no = 1;
        if (town.spouse) {
            if (town.spouse != n + 1) no = 1;
        }
        if (no) ui_say(MSG_DATE_NO, npc_name[n]);
        else if (friend_pts[n] < 200) ui_say(MSG_DATE_LOW, npc_name[n]);
        else {
            inv_take(p, pl[p].sel, 1);
            dating_set(n);
            add_pts(n, 25);
            ui_say(MSG_DATE_YES, npc_name[n]);
        }
        return 1;
    }
    if (item == IT_MOON_PENDANT && npc_marry[n]) {
        if (town.spouse || fam.married) ui_say(MSG_MARRY_TAKEN, npc_name[n]);
        else if (marry_low(n)) ui_say(MSG_MARRY_LOW, npc_name[n]);
        else {
            inv_take(p, pl[p].sel, 1);
            town.spouse = n + 1;
            town.spouse_of = p;
            town.wed = 1;
            say_player = p;
            ui_say(MSG_MARRY_YES, npc_name[n]);
        }
        return 1;
    }
    if (town.spouse == n + 1 && town.wed == 2) {
        if (!talked_today[n]) {
            talked_today[n] = 1;
            add_pts(n, 10);
        }
        say_player = town.spouse_of;
        ui_say(MSG_SPOUSE_LINE0 + rnd() % 3, npc_name[n]);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ mail and the board */
static void mail_add(u16 id, u16 item) {
    if (town.mail_n >= 8) return;
    town.mail[town.mail_n] = id;
    town.mail_item[town.mail_n] = item;
    town.mail_n++;
}

void town_mail(u16 p) {
    u16 i;
    if (!town.mail_n) {
        ui_say(MSG_MAIL_NONE, 0);
        return;
    }
    for (i = 0; i < town.mail_n; i++) {
        u16 id = town.mail[i], it = town.mail_item[i];
        say_item = it;
        if (id >= MAIL_FRIEND) ui_say(MSG_MAIL_FRIEND, npc_name[id - MAIL_FRIEND]);
        else ui_say(MSG_MAIL_SPRING + id, npc_name[NPC_HOBBS]);
        if (it) inv_add(p, it, id >= MAIL_FRIEND ? 1 : 5);
    }
    town.mail_n = 0;
}

void town_board(u16 p) {
    (void)p;
    if (!town.quest_days) {
        ui_say(MSG_QUEST_NONE, 0);
        return;
    }
    say_item = town.quest_item;
    ui_say(MSG_QUEST_NEW, npc_name[town.quest_npc]);
}

/* ------------------------------------------------------------------ trees you plant */
static u16 tree_find(u16 idx) {
    u16 i;
    for (i = 0; i < MAX_TREES; i++)
        if (town.tkind[i] && town.tpos[i] == idx) return i;
    return 0xFF;
}

static u16 tree_new(u16 idx, u16 kind, u16 age) {
    u16 i;
    for (i = 0; i < MAX_TREES; i++)
        if (!town.tkind[i]) break;
    if (i == MAX_TREES) return 0xFF;
    town.tkind[i] = kind;
    town.tpos[i] = idx;
    town.tage[i] = age;
    town.tpicked[i] = 0;
    return i;
}

static u16 marry_low(u16 n) {
    u16 d = dating_has(n), t = ext_npc_taken(n);
    if (!d) return 1;
    if (t) return 1;
    if (friend_pts[n] < 250) return 1;
    return 0;
}

static u16 free_cell(u16 x, u16 y) {
    u16 a;
    extern u16 world_warp_cell(u16 cx, u16 cy);
    for (a = 0; a < 2; a++) {
        if (!pl[a].on) continue;
        if ((act_x[a] >> 4) != x) continue;
        if (((act_y[a] - 2) >> 4) == y) return 0;
    }
    a = world_warp_cell(x, y);
    if (a) return 0;
    eng_ax = x;
    eng_ay = y;
    eng_cell_get();
    if (eng_ret < MT_GRASS0 || eng_ret > MT_GRASS0 + 4) return 0;
    eng_ocell_get();
    return eng_ret == 0;
}

/* fruit: kind 1 cherry (spring), 2 peach (summer), 3 apple (fall); kind 8 an oak sapling */
void town_fruit(u16 p, u16 cx, u16 cy, u16 o) {
    u16 part = o - MT_FRUIT0, x0 = cx - (part & 1), y0 = cy - (part >> 1), t, k;
    if (area != AREA_FARM) {
        /* wild Kentucky trees off the farm: a pawpaw or a persimmon, picked once a day */
        u16 bit = 1 << (6 + (x0 & 1));
        k = 3 + ((x0 + y0) & 1);
        if (fruit_season[k] != season) {
            ui_say(MSG_FRUIT_WAIT, 0);
            return;
        }
        if (life.forage_got[area] & bit) {
            ui_say(MSG_WILD_DONE, 0);
            return;
        }
        life.forage_got[area] |= bit;
        inv_add(p, IT_CHERRY + k, 1 + (rnd() % 3));
        skill_gain(p, SK_FORAGE, 3);
        ui_say(MSG_WILD_FRUIT, 0);
        return;
    }
    t = tree_find(y0 * 64 + x0);
    if (t == 0xFF) t = tree_new(y0 * 64 + x0, 1 + ((x0 + y0) % 3), 30);   /* the old trees by the house */
    if (t == 0xFF) return;
    k = town.tkind[t] - 1;
    if (town.tage[t] < 14) {
        ui_say(MSG_FRUIT_YOUNG, 0);
        return;
    }
    if (k == 8) {
        /* the grafted tree bears something new each season: cherry, peach, apple, persimmon */
        static const u8 gk[4] = {0, 1, 2, 4};
        if (town.tpicked[t]) {
            ui_say(MSG_FRUIT_WAIT, 0);
            return;
        }
        town.tpicked[t] = 1;
        inv_add(p, IT_CHERRY + gk[season], 2 + (rnd() % 3));
        skill_gain(p, SK_FORAGE, 4);
        ui_say(MSG_FRUIT_GOT, 0);
        return;
    }
    if (fruit_season[k] != season || town.tpicked[t]) {
        ui_say(MSG_FRUIT_WAIT, 0);
        return;
    }
    town.tpicked[t] = 1;
    inv_add(p, IT_CHERRY + k, 1 + (rnd() % 3));
    skill_gain(p, SK_FORAGE, 3);
    ui_say(MSG_FRUIT_GOT, 0);
}

/* holding a sapling or a tree seed on the farm: plant it in front of you */
u16 town_plant(u16 p, u16 cx, u16 cy) {
    u16 item = pl[p].item[pl[p].sel], r, c;
    if (area != AREA_FARM) return 0;
    if (item == IT_TREE_SEED) {
        if (!free_cell(cx, cy)) return 0;
        if (tree_new(cy * 64 + cx, 8, 0) == 0xFF) return 0;
        set_cell(cx, cy, MT_SAPLING, 1);
        inv_take(p, pl[p].sel, 1);
        ui_say(MSG_PLANT_TREE, 0);
        return 1;
    }
    if (item != IT_GRAFTED_SAPLING && (item < IT_CHERRY_SAPLING || item >= IT_CHERRY_SAPLING + FRUIT_KINDS)) return 0;
    /* a 2 x 3 tree on the cell you face, laid out so it never covers the spot you're standing on */
    {
        u16 x0 = cx, y0, f = pl[p].face, ok;
        if (f == D_DOWN) y0 = cy;
        else {
            if (cy < 2) return 0;
            y0 = cy - 2;
        }
        if (f == D_LEFT) {
            if (cx < 1) return 0;
            x0 = cx - 1;
        }
        for (r = 0; r < 3; r++)
            for (c = 0; c < 2; c++) {
                ok = free_cell(x0 + c, y0 + r);
                if (!ok) {
                    ui_say(MSG_PLACE_NO, 0);
                    return 1;
                }
            }
        ok = tree_new(y0 * 64 + x0, item == IT_GRAFTED_SAPLING ? 9 : 1 + item - IT_CHERRY_SAPLING, 0);
        if (ok == 0xFF) return 0;
        for (r = 0; r < 3; r++)
            for (c = 0; c < 2; c++) set_cell(x0 + c, y0 + r, MT_FRUIT0 + r * 2 + c, 1);
    }
    inv_take(p, pl[p].sel, 1);
    ui_say(MSG_PLANT_FRUIT, 0);
    return 1;
}

/* ------------------------------------------------------------------ the night and the morning */
static void grow_trees(void) {
    u16 i;
    for (i = 0; i < MAX_TREES; i++) {
        u16 k = town.tkind[i], idx, x, y, r, c, ok = 1;
        if (!k) continue;
        if (town.tage[i] < 250) town.tage[i]++;
        town.tpicked[i] = 0;
        if (k != 8 || town.tage[i] < 10) continue;
        /* a sapling grows into an oak if there's room above it */
        idx = town.tpos[i];
        x = idx & 63;
        y = idx >> 6;
        if (y < 2 || x + 1 >= FARM_W) continue;
        for (r = 0; r < 3; r++)
            for (c = 0; c < 2; c++) {
                u16 j = (y - 2 + r) * FARM_W + x + c;
                if (j != idx && farm_o[j]) ok = 0;
                if (j != idx) {
                    if (farm_g[j] < MT_GRASS0) ok = 0;
                    if (farm_g[j] > MT_GRASS0 + 4) ok = 0;
                }
            }
        if (!ok) continue;
        for (r = 0; r < 3; r++)
            for (c = 0; c < 2; c++) farm_o[(y - 2 + r) * FARM_W + x + c] = MT_OAK0 + r * 2 + c;
        town.tkind[i] = 0;
    }
}

void town_new_day(void) {
    u16 n;
    town.fest_done = 0;
    egg_timer = 0;
    morning_note = 0;
    if (town.blessed && !--town.blessed) morning_note |= 16;
    grow_trees();
    if (town.wed == 1) {
        town.wed = 2;
        morning_note |= 1;
    }
    /* the spouse waters a few crops now and then */
    if (town.wed == 2 && (rnd() % 3) == 0) {
        extern u16 crop_pos[400];
        extern u16 n_crops;
        u16 i, k = 0;
        for (i = 0; i < n_crops && k < 12; i++, k++) farm_g[crop_pos[i]] = MT_TILL_WET;
        if (k) morning_note |= 2;
    }
    /* quests */
    if (town.quest_days) town.quest_days--;
    if (!town.quest_days && (rnd() & 1)) {
        do {
            n = rnd() % NPC_COUNT;
        } while (n == NPC_HOBBS);
        town.quest_npc = n;
        town.quest_item = quest_items[season * 12 + rnd() % 12];
        town.quest_days = 3;
    }
    /* letters: the new season, and now and then a friend */
    if (day == 1) mail_add(season, 0);
    if ((rnd() & 7) == 0) {
        n = rnd() % NPC_COUNT;
        if (friend_pts[n] >= 75) mail_add(MAIL_FRIEND + n, npc_love[n * 3]);
    }
    if (town.mail_n) morning_note |= 4;
    {
        u16 f;
        day++;
        f = fest_today();
        day--;
        if (f || (day == 28 && season == 3 && 0)) morning_note |= 8;
    }
    /* the Moon Festival's secret friend is someone who'll be at the square */
    town.secret = (year + season) & 1 ? NPC_AUSTIN : NPC_IVY;
}

void town_morning(void) {
    u16 f = fest_today();
    if (morning_note & 1) {
        u16 x = act_x[0], y = act_y[0], n = town.spouse - 1;
        ui_fade(1);
        world_load(AREA_TOWN, 32 * 16 + 8, 17 * 16, D_UP);
        ui_hud_force();
        ui_hud();
        ui_fade(0);
        ui_say(MSG_VWEDDING, npc_name[n]);
        ui_fade(1);
        world_load(AREA_FARMHOUSE, x, y, D_DOWN);
        ui_fade(0);
    }
    if (morning_note & 2) ui_say(MSG_SPOUSE_WORK, 0);
    if (morning_note & 16) ui_say(MSG_BLESS_END, 0);
    if (f) ui_say(MSG_FEST_EGG + f - 1, 0);
    else if (morning_note & 8) ui_say(MSG_FEST_SOON, 0);
    if (morning_note & 4) ui_say(MSG_MAIL_GOT, 0);
    morning_note = 0;
}

/* the Holler Almanac at the library: where anyone will be, any day */
void town_almanac(void) {
    u16 labels[NPC_COUNT + 1], k;
    ui_say(MSG_ALMANAC, 0);
    for (k = 0; k < NPC_COUNT; k++) labels[k] = npc_name[k];
    labels[NPC_COUNT] = W_BACK;
    k = ui_list(NPC_COUNT, labels);
    if (k < NPC_COUNT) ui_say(npc_almanac[k], npc_name[k]);
}
