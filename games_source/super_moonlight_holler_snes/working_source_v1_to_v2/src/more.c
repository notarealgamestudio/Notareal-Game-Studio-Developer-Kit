/* Super Moonlight Holler - the "Stranger Things" update: fridge and barn storage, Walton Market membership,
   Rumi / Mani / Zoro, and putting planted trees and chests back when the farm loads. */
#include <snes.h>
#include <string.h>
#include "game.h"

ext2_t ext2;
extern u8 ocells[];

void more_new(void) {
    memset(&ext2, 0, sizeof(ext2));
}

/* the farm is rebuilt from farm_o on load: put every registered tree and chest back on top of it */
static void restore_farm(void) {
    u16 i, r, c, x, y;
    for (i = 0; i < MAX_TREES; i++) {
        u16 k = town.tkind[i];
        if (!k) continue;
        x = town.tpos[i] & 63;
        y = town.tpos[i] >> 6;
        if (k == 8) {
            ocells[y * 64 + x] = MT_SAPLING;
            continue;
        }
        if (y + 2 >= FARM_H || x + 1 >= FARM_W) continue;
        for (r = 0; r < 3; r++)
            for (c = 0; c < 2; c++) ocells[(y + r) * 64 + x + c] = MT_FRUIT0 + r * 2 + c;
    }
    for (i = 0; i < MAX_CHESTS; i++)
        if (ext.cstyle[i]) ocells[ext.cpos[i]] = MT_M_CHEST0 + ext.cstyle[i] - 1;
}

/* a stranger may be waiting: rolled whenever you walk into a new place, played out once the screen is up */
void more_area_loaded(void) {
    if (area == AREA_FARM) restore_farm();
    if (ext2.pending) return;
    if (!(ext2.secret & 1)) {
        if (!(area_flags & F_INDOOR) && rnd() % 1000 == 0) ext2.pending = 1;
    } else if (!(ext2.secret & 2)) {
        if (!(area_flags & F_INDOOR) && rnd() % 2000 == 0) ext2.pending = 2;
    } else if (!(ext2.secret & 4)) {
        if (area == AREA_CHURCH && rnd() % 3000 == 0) ext2.pending = 3;
    }
}

void more_frame(void) {
    u16 p;
    if (!ext2.pending || ui_busy) return;
    for (p = 0; p < 2; p++)
        if (pl[p].on && pl[p].busy) return;
    p = ext2.pending;
    ext2.pending = 0;
    if (p == 1) {
        ext2.secret |= 1;
        ui_say(MSG_RUMI0, W_RUMI);
        ui_say(MSG_RUMI1, W_RUMI);
        if (!inv_add(0, IT_GRAFTED_SAPLING, 1)) {
            /* a full bag: she leaves it on the ground by dropping something else, so just make room */
            inv_take(0, INV - 1, 99);
            inv_add(0, IT_GRAFTED_SAPLING, 1);
        }
        sfx(SFX_PICKUP);
    } else if (p == 2) {
        ext2.secret |= 2;
        ui_say(MSG_MANI0, W_MANI);
        ui_say(MSG_MANI1, W_MANI);
    } else if (p == 3) {
        ext2.secret |= 4;
        ui_say(MSG_ZORO0, W_ZORO);
        ui_say(MSG_ZORO1, W_ZORO);
        if (!inv_add(0, IT_PLATINUM_KADA, 1)) {
            inv_take(0, INV - 1, 99);
            inv_add(0, IT_PLATINUM_KADA, 1);
        }
        sfx(SFX_COIN);
        ui_say(MSG_ZORO2, W_ZORO);
    }
}

/* the Platinum Kada: carry it and every skill is maxed, 1.3x walking speed, tougher hits */
u16 more_kada(u16 p) {
    if (p > 1) return 0;
    return inv_count(p, IT_PLATINUM_KADA) ? 1 : 0;
}

void more_fridge(u16 p) {
    ui_say(MSG_FRIDGE_HI, 0);
    ui_storage(p, ext2.fitem, ext2.fcount, 2, W_FRIDGE);
}

/* Walton Market members pay 5 percent more everywhere else */
u16 more_price(u16 shop, u16 it) {
    u16 b = item_buy[it];
    if (shop != 7 && ext2.member) b += (b + 19) / 20;
    return b;
}

void more_new_day(void) {
    if (!ext2.member && !ext2.closed && year >= 3) {
        ext2.closed = 1;
        ext2.news = 1;
    }
}

void more_morning(void) {
    if (ext2.news) {
        ext2.news = 0;
        ui_say(MSG_WALTON_NEWS, 0);
    }
    if (ext2.member && !ext2.austin_msg && day != 1) {
        ext2.austin_msg = 1;
        ui_say(MSG_AUSTIN_CLOSE, npc_name[NPC_AUSTIN]);
    }
}
