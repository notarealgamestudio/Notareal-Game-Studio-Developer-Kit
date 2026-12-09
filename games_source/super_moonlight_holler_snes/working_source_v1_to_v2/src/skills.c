/* Super Moonlight Holler - skills (farming, foraging, mining, fishing, combat), ten levels each, per farmer;
   the museum at the library (artifacts and minerals) and geodes cracked at the smithy */
#include <snes.h>
#include <string.h>
#include "game.h"

u16 sk_xp[2][SK_N];
u8 museum[4];               /* donated bits, by museum_items order */
extern u16 say_num;

static const u16 sk_need[10] = {100, 380, 770, 1300, 2150, 3300, 4800, 6900, 10000, 15000};

void skills_new(void) {
    memset(sk_xp, 0, sizeof(sk_xp));
    memset(museum, 0, sizeof(museum));
}

u16 skill_lv(u16 p, u16 s) {
    u16 l = 0, x = sk_xp[p][s];
    while (l < 10 && x >= sk_need[l]) l++;
    if (more_kada(p)) return 10 + ext_skill_bonus(p, s);
    return l + ext_skill_bonus(p, s);
}

void skill_gain(u16 p, u16 s, u16 xp) {
    u16 before = skill_lv(p, s), after, x = sk_xp[p][s] + xp;
    sk_xp[p][s] = x < sk_xp[p][s] ? 65535 : x;
    after = skill_lv(p, s);
    if (after > before) {
        if (s == SK_COMBAT) {
            pl[p].hp_max = 100 + after * 5;
            pl[p].hp = pl[p].hp_max;
        }
        say_player = p;
        sfx(SFX_LEVEL_UP);
        ui_say_num(MSG_SKILL_UP0 + s, 0, after);
    }
}

/* a percent roll that grows with a skill: level * per % */
u16 skill_roll(u16 p, u16 s, u16 per) {
    return (rnd() % 100) < skill_lv(p, s) * per;
}

void skills_show(u16 p) {
    u16 s, k;
    memset(bg3map, 0, 2048);
    ui_box(3, 3, 26, 14);
    ui_text_at(5, 4, W_SKILLS, 0);
    ui_put_name(16, 4, p, 0);
    for (s = 0; s < SK_N; s++) {
        u16 y = 6 + s * 2, lv = skill_lv(p, s);
        ui_text_at(5, y, W_FARMING + s, 0);
        ui_text_at(15, y, W_LV, 0);
        ui_num_at(18, y, lv, 2, 0);
        for (k = 0; k < 6; k++) {
            /* progress to the next level, 6 cells */
            u16 lo = lv ? sk_need[lv - 1] : 0, hi = lv < 10 ? sk_need[lv] : sk_need[9];
            u16 have = lv < 10 ? (sk_xp[p][s] - lo) / ((hi - lo) / 48 + 1) : 48;
            u16 v = have > k * 8 ? have - k * 8 : 0;
            bg3map[y * 32 + 21 + k] = (UI_BAR0 + (v > 8 ? 8 : v)) | (2 << 10) | 0x2000;
        }
    }
    bg3_dirty = 1;
    do {
        wait_frame();
    } while (!((pad_hit[0] | pad_hit[1]) & (KEY_A | KEY_B)));
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    ui_hud_force();
}

/* ------------------------------------------------------------------ museum */
static u16 mus_index(u16 item) {
    u16 i;
    for (i = 0; i < MUSEUM_N; i++)
        if (museum_items[i] == item) return i;
    return 0xFF;
}

static u16 mus_count(void) {
    u16 i, n = 0;
    for (i = 0; i < MUSEUM_N; i++)
        if (museum[i >> 3] & (1 << (i & 7))) n++;
    return n;
}

static void mus_donate(u16 p) {
    u16 item = pl[p].item[pl[p].sel], i = mus_index(item), n;
    if (i == 0xFF) {
        ui_say(MSG_MUS_NOT, 0);
        return;
    }
    if (museum[i >> 3] & (1 << (i & 7))) {
        ui_say(MSG_MUS_HAVE, npc_name[NPC_IVY]);
        return;
    }
    inv_take(p, pl[p].sel, 1);
    museum[i >> 3] |= 1 << (i & 7);
    say_item = item;
    ui_say(MSG_MUS_ADD, npc_name[NPC_IVY]);
    n = mus_count();
    if (n == 4) {
        add_gold(1000);
        ui_say(MSG_MUS_PRIZE0, npc_name[NPC_IVY]);
    } else if (n == 8) {
        inv_add(p, IT_QUALITY_SPRINKLER, 2);
        ui_say(MSG_MUS_PRIZE1, npc_name[NPC_IVY]);
    } else if (n == 13) {
        add_gold(5000);
        ui_say(MSG_MUS_PRIZE2, npc_name[NPC_IVY]);
    } else if (n == MUSEUM_N) {
        inv_add(p, IT_GOLDEN_GUINEA_PIG_STATUE, 1);
        ui_say(MSG_MUS_PRIZE3, npc_name[NPC_IVY]);
    }
}

static void mus_show(void) {
    u16 page, j;
    for (page = 0; page < 2; page++) {
        memset(bg3map, 0, 2048);
        ui_box(1, 1, 30, 22);
        ui_text_at(3, 2, W_COLLECTION, 0);
        ui_num_at(16, 2, mus_count(), 2, 0);
        for (j = 0; j < 9; j++) {
            u16 i = page * 9 + j;
            if (i >= MUSEUM_N) break;
            ui_text_at(3, 4 + j * 2, item_name[museum_items[i]], 0);
            ui_text_at(24, 4 + j * 2, (museum[i >> 3] & (1 << (i & 7))) ? W_HAVE : W_NEED, 0);
        }
        bg3_dirty = 1;
        do {
            wait_frame();
        } while (!((pad_hit[0] | pad_hit[1]) & (KEY_A | KEY_B)));
    }
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    ui_hud_force();
}

/* the library counter: the almanac and the museum */
void library_counter(u16 p) {
    u16 labels[4];
    labels[0] = W_ALMANAC;
    labels[1] = W_DONATE;
    labels[2] = W_COLLECTION;
    labels[3] = W_LEAVE;
    switch (ui_menu(4, labels, 0)) {
    case 0: town_almanac(); break;
    case 1:
        ui_say(MSG_MUS_HI, npc_name[NPC_IVY]);
        mus_donate(p);
        break;
    case 2: mus_show(); break;
    }
}

/* Hattie cracks geodes */
void geode_crack(u16 p) {
    u16 n = inv_count(p, IT_GEODE);
    if (!n) {
        ui_say(MSG_GEODE_NONE, 0);
        return;
    }
    if (!ui_yesno(MSG_GEODE_ASK)) return;
    if (gold < 25) {
        ui_say(MSG_NOT_ENOUGH, 0);
        return;
    }
    gold -= 25;
    hud_dirty = 1;
    inv_remove(p, IT_GEODE, 1);
    say_item = geode_out[rnd() & 31];
    inv_add(p, say_item, 1);
    ui_say(MSG_GEODE_OUT, 0);
}

/* an artifact, now and then: 1 in 'odds' */
void artifact_roll(u16 p, u16 odds) {
    if (luck > 2) odds = odds * 2 / 3;      /* Madame Moonbeam was right */
    if (luck < 2) odds += odds / 2;
    if (rnd() % odds) return;
    say_item = artifact_items[rnd() % ARTIFACT_N];
    if (inv_add(p, say_item, 1)) ui_say(MSG_ARTIFACT, 0);
}
