/* Super Moonlight Holler - Stardew touches: the overnight shipping report, the TV (weather, Madame Moonbeam's
   fortune, Livin' Off the Land), daily luck, and the town calendar on the board */
#include <snes.h>
#include <string.h>
#include "game.h"

#define SHIP_MAX 24
u8 ship_item[SHIP_MAX];
u16 ship_cnt[SHIP_MAX];
u16 ship_k;
u16 luck = 2;                   /* 0 (grumpy spirits) .. 4 (dancing spirits), new every day */

extern u16 stand_week;

void extras_new(void) {
    ship_k = 0;
    stand_week = 0;
    luck = 2;
}

void ship_log(u16 item, u16 n) {
    u16 i;
    for (i = 0; i < ship_k; i++)
        if (ship_item[i] == item) {
            ship_cnt[i] += n;
            return;
        }
    if (ship_k < SHIP_MAX) {
        ship_item[ship_k] = item;
        ship_cnt[ship_k] = n;
        ship_k++;
    }
}

/* what went in the bin, with icons, a page of 6 at a time */
void ship_report(u16 total) {
    u16 page, r, i;
    if (!ship_k) return;
    ui_busy = 1;
    for (page = 0; page * 6 < ship_k; page++) {
        memset(bg3map, 0, 2048);
        ui_box(1, 1, 30, 20);
        ui_text_at(3, 2, MSG_SHIP_HEAD, 0);
        for (r = 0; r < 6; r++) {
            u16 y = 4 + r * 2;
            i = page * 6 + r;
            if (i >= ship_k) {
                oamSetVisible((10 + r) * 4, OBJ_HIDE);
                continue;
            }
            /* a window in the box for the icon */
            bg3map[(y - 1) * 32 + 3] = 0;
            bg3map[(y - 1) * 32 + 4] = 0;
            bg3map[y * 32 + 3] = 0;
            bg3map[y * 32 + 4] = 0;
            ui_icon_put(10 + r, 10 + r, 3 * 8, (y - 1) * 8, ship_item[i]);
            ui_text_at(6, y, item_name[ship_item[i]], 0);
            ui_num_at(20, y, ship_cnt[i], 3, 0);
            ui_num_at(24, y, ship_cnt[i] * item_sell[ship_item[i]], 5, 0);
        }
        ui_box(1, 17, 30, 4);
        say_num = total;
        ui_text_at(3, 18, W_SHIPPED, 0);
        ui_num_at(12, 18, total, 5, 0);
        bg3_dirty = 1;
        do {
            wait_frame();
        } while (!((pad_hit[0] | pad_hit[1]) & (KEY_A | KEY_B | KEY_START)));
    }
    for (r = 0; r < 6; r++) oamSetVisible((10 + r) * 4, OBJ_HIDE);
    ship_k = 0;
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    ui_busy = 0;
    ui_hud_force();
}

void extras_new_day(void) {
    luck = rnd() % 5;
}

void tv(u16 p) {
    u16 labels[5];
    labels[0] = W_WEATHER;
    labels[1] = W_FORTUNE;
    labels[2] = W_TIPS;
    labels[3] = W_CHANNELS;
    labels[4] = W_BACK;
    switch (ui_menu(5, labels, 0)) {
    case 0: ui_say_num(MSG_TV, 0, weather_next); break;
    case 1: ui_say(MSG_LUCK0 + luck, 0); break;
    case 2: ui_say(MSG_TIP0 + (day & 7), 0); break;
    case 3: ui_say(MSG_TV_AD0 + ((day + season + rnd()) & 3), 0); break;
    }
    (void)p;
}

void board(u16 p) {
    u16 labels[3];
    labels[0] = W_HELP_WANTED;
    labels[1] = W_CALENDAR;
    labels[2] = W_LEAVE;
    switch (ui_menu(3, labels, 0)) {
    case 0: town_board(p); break;
    case 1: ui_say(MSG_CAL0 + season, 0); break;
    }
}

/* the Holler Farm Stand at the Bus Stop: Saturdays 9am-5pm, once a week, after four seasons of farming.
   Every piece of fruit you carry sells for half again its price. */
u16 stand_week;

void farm_stand(u16 p) {
    u16 s, total = 0, week = (year - 1) * 16 + season * 4 + (day - 1) / 7;
    if (year < 2) {
        ui_say(MSG_STAND_NOTYET, 0);
        return;
    }
    if ((day - 1) % 7 != 5 || minutes < 180 || minutes >= 660) {
        ui_say(MSG_STAND_DAY, 0);
        return;
    }
    if (stand_week == week + 1) {
        ui_say(MSG_STAND_DONE, 0);
        return;
    }
    for (s = 0; s < INV; s++)
        if (pl[p].item[s] && item_fruit[pl[p].item[s]]) total = 1;
    if (!total) {
        ui_say(MSG_STAND_NONE, 0);
        return;
    }
    if (!ui_yesno(MSG_STAND_ASK)) return;
    total = 0;
    for (s = 0; s < INV; s++) {
        u16 it = pl[p].item[s];
        if (it && item_fruit[it]) {
            u16 v = item_sell[it] * pl[p].count[s];
            total += v + v / 2;
            pl[p].item[s] = 0;
            pl[p].count[s] = 0;
        }
    }
    stand_week = week + 1;
    add_gold(total);
    hud_dirty = 1;
    ui_say_num(MSG_STAND_SOLD, 0, total);
}
