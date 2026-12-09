/* Super Moonlight Holler - the Holler Road update: food effects and buffs, coffee and the bicycle, storage chests,
   the fishing rod overlay, jewelry, Eric and the Chocolate Works, the 6- and 10-heart arcs, Year 3 weddings in
   town, and the Walton Market's rotating stock. Everything here saves in one extension block (ext_t). */
#include <snes.h>
#include <string.h>
#include "game.h"

ext_t ext;

#define BIKE_ACT 25     /* 25, 26: the bicycles under player 1 and 2 */
#define ROD_ACT 27      /* the rod, then the bobber, while fishing */
#define JEWEL_ACT 28    /* 28..31: necklaces on villagers who are here */

extern u8 heart_seen[NPC_COUNT];
extern u8 npc_actor[NPC_COUNT];

void ext_new(void) {
    more_new();
    memset(&ext, 0, sizeof(ext));
    ext.walton_seed = 1;
}

/* ------------------------------------------------------------------ overlay sprites (palette 7) */
static void ovl(u16 a, u16 on, u16 x, u16 y, u16 frame, u16 flip) {
    if (!on) {
        act_on[a] = 0;
        return;
    }
    act_on[a] = on;
    act_x[a] = x;
    act_y[a] = y;
    act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
    act_solid[a] = 0;
    act_fsrc[a] = ovl_ptr[0] + frame * 128;
    act_fbank[a] = ovl_ptr[1];
    act_attr[a] = 0x20 | (7 << 1) | (flip ? 0x40 : 0);
}

/* ------------------------------------------------------------------ dating bits past villager 15 */
u16 dating_has(u16 n) {
    if (n < 16) return (town.dating >> n) & 1;
    return (ext.dating2 >> (n - 16)) & 1;
}

void dating_set(u16 n) {
    if (n < 16) town.dating |= 1 << n;
    else ext.dating2 |= 1 << (n - 16);
}

/* ------------------------------------------------------------------ buffs */
u16 ext_skill_bonus(u16 p, u16 s) {
    /* SK_ order: farming, foraging, mining, fishing, combat */
    static const u8 want[5] = {BUFF_FARM, BUFF_FORAGE, BUFF_MINE, BUFF_FISH, BUFF_DEF};
    if (p > 1) return 0;
    if (s > 4) return 0;
    if (ext.buff_t[p] == 0) return 0;
    if (ext.buff[p] != want[s]) return 0;
    return 1;
}

u16 ext_defense(u16 p) {
    if (more_kada(p)) return 1;
    if (ext.buff_t[p] == 0) return 0;
    if (ext.buff[p] != BUFF_DEF) return 0;
    return 1;
}

static void buff_end(u16 p) {
    if (ext.buff[p] == BUFF_LUCK) {
        if (luck) luck--;
    }
    ext.buff[p] = 0;
    ext.buff_t[p] = 0;
}

/* every two game minutes */
void ext_tick(void) {
    u16 p;
    for (p = 0; p < 2; p++) {
        if (ext.speed_t[p]) ext.speed_t[p]--;
        if (ext.buff_t[p]) {
            if (!--ext.buff_t[p]) buff_end(p);
        }
    }
}

/* the one place food takes effect: energy (done by the caller), health, and one food buff + one drink buff */
void ext_eat(u16 p, u16 item) {
    u16 hp = item_hp[item], b = item_buff[item], t = item_bmin[item], k;
    if (pl[p].hp_max == 0) hp = 0;
    if (hp) {
        u16 h = pl[p].hp + hp;
        pl[p].hp = h > pl[p].hp_max ? pl[p].hp_max : h;
        say_num = hp;
        ui_say(MSG_HEAL, 0);
    }
    if (b == 0) return;
    if (t == 0) return;
    if (b == BUFF_SPEED) {
        /* coffee and Holler Jolt share a drink slot: a second cup refreshes the timer, it never stacks */
        if (ext.speed_t[p]) ui_say(MSG_BUFF_SAME, 0);
        else ui_say(MSG_BUFF1, 0);
        if (ext.speed_t[p] < t) ext.speed_t[p] = t;
        return;
    }
    k = 0;
    if (ext.buff[p] == b) {
        if (ext.buff_t[p]) k = 1;
    }
    if (k) {
        if (ext.buff_t[p] < t) ext.buff_t[p] = t;
        ui_say(MSG_BUFF_SAME, 0);
        return;
    }
    if (ext.buff[p]) buff_end(p);
    ext.buff[p] = b;
    ext.buff_t[p] = t;
    if (b == BUFF_LUCK) {
        if (luck < 4) luck++;
    }
    ui_say(MSG_BUFF1 + b - 1, 0);
}

/* walking speed multiplier: the bicycle is 4x, coffee 2x; they never stack */
u16 ext_speed(u16 p, u16 sp) {
    if (ext.bike[p]) return sp * 4 > 7 ? 7 : sp * 4;
    if (ext.speed_t[p]) sp = sp * 2;
    if (more_kada(p)) sp += (sp * 3 + (frame_count % 10)) / 10;     /* 1.3x on average */
    return sp;
}

/* ------------------------------------------------------------------ the bicycle */
u16 ext_use_item(u16 p, u16 item) {
    if (item != IT_BICYCLE) return 0;
    if (ext.bike[p]) {
        ext.bike[p] = 0;
        ui_say(MSG_BIKE_OFF, 0);
    } else if (area_flags & F_INDOOR) {
        ui_say(MSG_BIKE_IN, 0);
    } else {
        ext.bike[p] = 1;
        sfx(SFX_MENU_OK);
        ui_say(MSG_BIKE_ON, 0);
    }
    return 1;
}

void ext_dismount(u16 p) {
    ext.bike[p] = 0;
    act_on[BIKE_ACT + p] = 0;
}

/* ------------------------------------------------------------------ jewelry on villagers */
static void jewels_place(void) {
    u16 n, k = 0, a, j, x, y;
    for (n = 0; n < 4; n++) act_on[JEWEL_ACT + n] = 0;
    for (n = 0; n < NPC_COUNT; n++) {
        if (k >= 4) break;
        a = npc_actor[n];
        if (a == 0) continue;
        j = ext.jewel[n];
        if (j == 0) continue;
        if (act_on[a] == 0) continue;
        x = act_x[a];
        y = act_y[a] + 1;
        ovl(JEWEL_ACT + k, 3, x, y, 5 + j, 0);
        k++;
    }
}

/* ------------------------------------------------------------------ every frame */
void ext_frame(void) {
    u16 p;
    more_frame();
    for (p = 0; p < 2; p++) {
        u16 on = 0, f, fr, fl, x, y;
        if (ext.bike[p]) {
            if (pl[p].on) {
                if (act_on[p]) on = 1;
            }
        }
        if (on) {
            f = pl[p].face;
            fr = 1;
            if (f == D_LEFT) fr = 0;
            if (f == D_RIGHT) fr = 0;
            fl = f == D_LEFT;
            x = act_x[p];
            y = act_y[p] + 1;
            ovl(BIKE_ACT + p, 2, x, y, fr, fl);
        } else act_on[BIKE_ACT + p] = 0;
    }
    jewels_place();
}

/* fishing: the rod while you wait, the bobber on the water, a dip when something bites */
void ext_fish_show(u16 p, u16 stage, u16 fx, u16 fy) {
    u16 f = pl[p].face, side = 0;
    if (f == D_LEFT) side = 1;
    if (f == D_RIGHT) side = 1;
    if (stage == 0) {
        act_on[ROD_ACT] = 0;
        return;
    }
    if (stage == 1) {
        s16 dx = f == D_LEFT ? -12 : (f == D_RIGHT ? 12 : 0), dy = f == D_UP ? -14 : (f == D_DOWN ? 12 : -6);
        ovl(ROD_ACT, 2, act_x[p] + dx, act_y[p] + dy, side ? 2 : 3, f == D_LEFT);
        return;
    }
    ovl(ROD_ACT, 2, fx * 16 + 8, fy * 16 + 14, stage == 3 ? 5 : 4, 0);
}

/* ------------------------------------------------------------------ chests */
static u16 chest_kind(u16 item) {
    if (item < IT_WOOD_CHEST) return 0;
    if (item > IT_WALTON_TOTE) return 0;
    return item - IT_WOOD_CHEST + 1;
    return 0;
}

static u16 chest_find(u16 idx) {
    u16 i;
    for (i = 0; i < MAX_CHESTS; i++)
        if (ext.cstyle[i]) {
            if (ext.cpos[i] == idx) return i;
        }
    return 0xFF;
}

u16 ext_chest_place(u16 p, u16 cx, u16 cy) {
    u16 item = pl[p].item[pl[p].sel], k = chest_kind(item), i, a;
    if (!k) return 0;
    if (area != AREA_FARM) {
        ui_say(MSG_CHEST_NEED, 0);
        return 1;
    }
    eng_ax = cx;
    eng_ay = cy;
    eng_ocell_get();
    if (eng_ret) return 0;
    eng_cell_get();
    if (eng_av & 3) {
        ui_say(MSG_PLACE_NO, 0);
        return 1;
    }
    for (a = 0; a < 2; a++) {
        if (!pl[a].on) continue;
        if ((act_x[a] >> 4) != cx) continue;
        if (((act_y[a] - 4) >> 4) == cy) return 0;
    }
    for (i = 0; i < MAX_CHESTS; i++)
        if (!ext.cstyle[i]) break;
    if (i == MAX_CHESTS) {
        ui_say(MSG_PLACE_NO, 0);
        return 1;
    }
    ext.cstyle[i] = k;
    ext.cpos[i] = cy * 64 + cx;
    memset(ext.citem[i], 0, sizeof(ext.citem[i]));
    memset(ext.ccount[i], 0, sizeof(ext.ccount[i]));
    set_cell(cx, cy, MT_M_CHEST0 + k - 1, 1);
    inv_take(p, pl[p].sel, 1);
    return 1;
}

static void chest_store_all(u16 p, u16 c) {
    u16 s, j, moved = 0;
    for (s = 0; s < INV; s++) {
        u16 it = pl[p].item[s];
        if (it == 0) continue;
        if (item_kind[it] == IK_TOOL) continue;
        if (it == IT_BICYCLE) continue;
        if (chest_kind(it)) continue;
        for (j = 0; j < CHEST_SLOTS; j++) {
            if (ext.citem[c][j] != it) continue;
            if (ext.ccount[c][j] + pl[p].count[s] <= 99) break;
        }
        if (j == CHEST_SLOTS)
            for (j = 0; j < CHEST_SLOTS; j++)
                if (!ext.citem[c][j]) break;
        if (j == CHEST_SLOTS) {
            ui_say(MSG_CHEST_FULLY, 0);
            break;
        }
        ext.citem[c][j] = it;
        ext.ccount[c][j] += pl[p].count[s];
        inv_take(p, s, pl[p].count[s]);
        moved = 1;
    }
    if (moved) sfx(SFX_PICKUP);
}

static void chest_take(u16 p, u16 c) {
    u16 labels[CHEST_SLOTS + 1], map[CHEST_SLOTS], n = 0, j, k;
    for (j = 0; j < CHEST_SLOTS; j++)
        if (ext.citem[c][j]) {
            map[n] = j;
            labels[n++] = item_name[ext.citem[c][j]];
        }
    if (!n) {
        ui_say(MSG_CHEST_EMPTY, 0);
        return;
    }
    k = ui_list(n, labels);
    if (k >= n) return;
    j = map[k];
    if (!inv_add(p, ext.citem[c][j], ext.ccount[c][j])) {
        ui_say(MSG_NOBAG, 0);
        return;
    }
    sfx(SFX_PICKUP);
    ext.citem[c][j] = 0;
    ext.ccount[c][j] = 0;
}

u16 ext_chest_open(u16 p, u16 cx, u16 cy) {
    u16 c = chest_find(cy * 64 + cx), labels[3];
    if (c == 0xFF) return 0;
    (void)labels;
    ui_storage(p, ext.citem[c], ext.ccount[c], 1, W_CHEST);
    return 1;
}

/* axe or pickaxe on an empty chest: pick it back up */
u16 ext_chest_pickup(u16 p, u16 cx, u16 cy) {
    u16 c = chest_find(cy * 64 + cx), j;
    if (c == 0xFF) return 0;
    for (j = 0; j < CHEST_SLOTS; j++)
        if (ext.citem[c][j]) return 1;     /* empty it first */
    if (!inv_add(p, IT_WOOD_CHEST + ext.cstyle[c] - 1, 1)) return 1;
    ext.cstyle[c] = 0;
    set_cell(cx, cy, 0, 1);
    return 1;
}

/* ------------------------------------------------------------------ Walton Market: today's rotating shelf */
u16 ext_walton_has(u16 i) {
    if (i < 2) return 1;                     /* the tote and the bicycle are always on the floor */
    return ((i * 5 + ext.walton_seed) % 3) != 0;
}

/* ------------------------------------------------------------------ the area hook: gate chain and letters */
void ext_area_loaded(void) {
    u16 y, k;
    static const u8 lx[3] = {11, 30, 27}, ly[3] = {7, 19, 8};
    if (area == AREA_HOLLERROAD) {
        if (ext.gate_open)
            for (y = 17; y < 21; y++) ocells[y * 64 + 52] = 0;
    }
    if (area == AREA_CHOCWORKS)
        for (k = 0; k < 3; k++)
            if (ext.letters & (1 << k)) ocells[ly[k] * 64 + lx[k]] = 0;
    more_area_loaded();
    if (area_flags & F_INDOOR) {
        ext_dismount(0);
        ext_dismount(1);
    }
}

u16 ext_letter(u16 p, u16 k, u16 cx, u16 cy) {
    u16 n = 0, j;
    if (ext.letters & (1 << k)) return 1;
    if (!inv_add(p, IT_OLD_LETTER, 1)) {
        ui_say(MSG_NOBAG, 0);
        return 1;
    }
    ext.letters |= 1 << k;
    set_cell(cx, cy, 0, 1);
    for (j = 0; j < 3; j++)
        if (ext.letters & (1 << j)) n++;
    sfx(SFX_PICKUP);
    say_num = n;
    ui_say(MSG_LETTER_GOT, 0);
    return 1;
}

u16 ext_cook_count(void) {
    return (ext.letters & 0x80) ? COOK_REC_N : COOK_REC_N - 1;
}

/* ------------------------------------------------------------------ villagers: jewelry, Eric, the arcs */
u16 ext_npc_talk(u16 p, u16 n) {
    u16 item = pl[p].item[pl[p].sel], hearts = friend_pts[n] / 25, k, c;
    /* jewelry: they put it on and wear it from then on */
    k = 0;
    if (item >= IT_GOLD_NECKLACE) {
        if (item <= IT_RUBY_PENDANT) k = 1;
    }
    if (k) {
        inv_take(p, pl[p].sel, 1);
        friend_pts[n] = friend_pts[n] > 250 - 40 ? 250 : friend_pts[n] + 40;
        if (ext.jewel[n]) ui_say(MSG_JEWEL_HAVE, npc_name[n]);
        ext.jewel[n] = 1 + item - IT_GOLD_NECKLACE;
        ui_say(MSG_JEWEL_WEAR, npc_name[n]);
        return 1;
    }
    if (n == NPC_ERIC) {
        if (hearts >= 8) ext.gate_open = 1;
        k = 0;
        if ((ext.letters & 7) == 7) {
            if (!(ext.letters & 0x80)) {
                c = inv_count(p, IT_OLD_LETTER);
                if (c >= 3) k = 1;
            }
        }
        if (k) {
            inv_remove(p, IT_OLD_LETTER, 3);
            ext.letters |= 0x80;
            friend_pts[n] = friend_pts[n] > 200 ? 250 : friend_pts[n] + 50;
            ui_say(MSG_ERIC_LETTERS, npc_name[n]);
            sfx(SFX_MENU_OK);
            ui_say(MSG_ERIC_RECIPE, 0);
            return 1;
        }
    }
    return 0;
}

u16 ext_npc_arc(u16 p, u16 n) {
    u16 hearts = friend_pts[n] / 25, t, a = ext.arc[n];
    (void)p;
    if (npc_six[n] == 0) return 0;
    if (two_player) return 0;
    t = ext_npc_taken(n);
    if (t) return 0;
    {
        /* the 6-heart choice: say yes and you're sweet on each other (bouquet not needed after this) */
        t = 0;
        if (hearts >= 6) {
            if (!(a & 1)) t = 1;
        }
        if (t) {
            ext.arc[n] |= 1;
            if (ui_yesno(npc_six[n])) {
                ext.arc[n] |= 2;
                dating_set(n);
                ui_say(MSG_SIX_YES, npc_name[n]);
            } else ui_say(MSG_SIX_NO, npc_name[n]);
            return 1;
        }
        t = 0;
        if (hearts >= 10) {
            if (a & 2) {
                if (!(a & 4)) t = 1;
            }
        }
        if (t) {
            ext.arc[n] |= 4;
            ui_say(npc_ten[n], npc_name[n]);
            return 1;
        }
    }
    return 0;
}

/* Year 3 on: villagers you haven't married find each other, one wedding a season */
void ext_new_day(void) {
    u16 k, c;
    ext.walton_seed = (ext.walton_seed * 7 + day + season) & 255;
    if (two_player) return;
    if (year < 3) return;
    if (day != 14) return;
    for (k = 0; k < NPC_PAIRS; k++) {
        u16 a = npc_pairs[k * 2], b = npc_pairs[k * 2 + 1];
        if (ext.npc_wed & (1 << k)) continue;
        c = 0;
        if (town.spouse == a + 1) c = 1;
        if (town.spouse == b + 1) c = 1;
        if (c) {
            ext.npc_wed |= 1 << k;      /* you married one of them: that pairing never happens */
            continue;
        }
        c = dating_has(a);
        if (c) continue;
        c = dating_has(b);
        if (c) continue;
        ext.npc_wed |= 1 << k;
        ext.wed_news = k + 1;
        return;
    }
}

void ext_morning(void) {
    more_morning();
    if (ext.wed_news) {
        ui_say(MSG_NPCWED0 + ext.wed_news - 1, 0);
        ext.wed_news = 0;
    }
}

/* a villager wed in town no longer accepts a bouquet */
u16 ext_npc_taken(u16 n) {
    u16 k;
    for (k = 0; k < NPC_PAIRS; k++) {
        if (!(ext.npc_wed & (1 << k))) continue;
        if (town.spouse == n + 1) continue;
        if (npc_pairs[k * 2] == n) return 1;
        if (npc_pairs[k * 2 + 1] == n) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ never stuck inside a tree */
void ext_unstuck(u16 p) {
    extern u16 world_feet_solid(u16 x, u16 y);
    u16 s, x, y, av = 0xFFFF;
    if (!pl[p].on) return;
    x = act_x[p];
    y = act_y[p];
    s = world_feet_solid(x, y);
    if (!s) return;
    if (p) av = ((act_y[0] - 2) >> 4) * 64 + (act_x[0] >> 4);
    s = world_safe_spot(x, y, av);
    if (s) {
        act_x[p] = spawn_x;
        act_y[p] = spawn_y;
        cam_follow();
        ui_say(MSG_UNSTUCK, 0);
    }
}
