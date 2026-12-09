/* Goodwill - the rest of the plaza: food counters, Shawn's booths, Binmart's bins, Nails Pro, the daycare,
   eating to refuel, and the empty storefront next to Goodwill */
#include <snes.h>
#include "game.h"

#define RENT 200

void plaza_spawn(void) {
}

/* which shop list each counter uses (order of tools/gw_items.SHOPS) */
static u16 shop_list(u16 shop) {
    if (shop == SHOP_BUFFET) return SHOPLIST_BUFFET;
    if (shop == SHOP_PAPA) return SHOPLIST_PAPA;
    if (shop == SHOP_VENDING) return SHOPLIST_VENDING;
    if (shop == SHOP_FLEA) return SHOPLIST_FLEA;
    return SHOPLIST_BINMART;
}

void plaza_counter(u16 p, u16 shop) {
    ui_pad = p;
    if (shop == SHOP_NAILS) {
        if (gold < 15) {
            ui_say(MSG_POOR, 0);
            return;
        }
        if (ui_yesno(MSG_NAILS)) {
            gold -= 15;
            pl[p].energy = pl[p].energy_max;
            sfx(SFX_HEART);
            hud_dirty = 1;
        }
        return;
    }
    if (shop == SHOP_DAYCARE) {
        ui_say(MSG_DAYCARE, 0);
        return;
    }
    ui_shop(shop_list(shop));
}

/* a flea booth sells one odd thing; a Binmart bin costs a dollar to dig and gives you something random */
void plaza_booth(u16 p, u16 b) {
    u16 it;
    ui_pad = p;
    if (b >= 10) {
        if (gold < 1) {
            ui_say(MSG_POOR, 0);
            return;
        }
        gold -= 1;
        it = don_all[((rnd() & 255) % DON_ALL_N) * 2];
        if (inv_add(p, it, 1)) {
            say_item = it;
            sfx(SFX_PICKUP);
            ui_say(MSG_BIN_DIG, 0);
        } else {
            ui_say(MSG_NOBAG, 0);
        }
        hud_dirty = 1;
        return;
    }
    ui_say(MSG_BOOTH, 0);
    ui_shop(SHOPLIST_FLEA);
}

void eat_item(u16 p, u16 slot) {
    u16 it = pl[p].item[slot], e;
    say_item = it;
    if (!ui_yesno(MSG_EAT_ASK)) return;
    e = pl[p].energy + item_energy[it];
    if (e > pl[p].energy_max) e = pl[p].energy_max;
    pl[p].energy = e;
    inv_take(p, slot, 1);
    sfx(SFX_EAT);
    ui_say(MSG_ATE, 0);
    hud_dirty = 1;
}

/* the empty storefront: yours to rent after 30 good days at Goodwill */
void plaza_rent(u16 p) {
    ui_pad = p;
    if (job.store_rented) {
        ui_say(MSG_SOON, 0);
        return;
    }
    if (job.good_days < 30) {
        ui_say(MSG_RENT_LOCKED, 0);
        return;
    }
    if (gold < RENT) {
        ui_say_num(MSG_RENT_ASK, 0, RENT);
        ui_say(MSG_POOR, 0);
        return;
    }
    {
        extern u16 say_num;
        say_num = RENT;
    }
    if (ui_yesno(MSG_RENT_ASK)) {
        gold -= RENT;
        job.store_rented = 1;
        sfx(SFX_FANFARE);
        ui_say(MSG_RENT_DONE, 0);
        hud_dirty = 1;
    }
}
