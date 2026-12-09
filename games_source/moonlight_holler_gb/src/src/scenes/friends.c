#pragma bank 255
/* Hearts: chat once a day, give a gift once a day, and at five hearts a friend shares a story and a present. */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "game.h"
#include "rt/rt.h"
#include "shared/sound.h"
#include "shared/style.h"

#define PEOPLE 6
uint8_t friendship[PEOPLE], lore_ch[PEOPLE];
uint8_t talk_mask, gift_mask, event_mask, gift_who;
uint8_t gift_list[CROPS + ITEMS];
uint8_t gift_n;

static const char *const pname[PEOPLE] = {"Pearl", "Daisy", "Wendell", "Gus", "Hobbs", "Ivy"};
static const char *const cname[CROPS] = {"Cucumber", "Pepper", "Lettuce", "Corn", "Hay"};
/* love, like (crops are 0..4, items are 5 + item id) */
static const uint8_t pref[PEOPLE][2] = {{CUKE, 5 + IT_EGG}, {LETTUCE, 5 + IT_QUARTZ}, {CORN, 5 + IT_COAL}, {5 + IT_FOSSIL, PEPPER}, {5 + IT_AMBER, PEPPER}, {5 + IT_MSEED, LETTUCE}};
/* friendship needed for each lore chapter */
static const uint8_t lore_at[5] = {8, 20, 35, 65, 85};

void friend_name(uint8_t who, char *dst) BANKED {
    strcpy(dst, pname[who]);
}

uint8_t friend_index(uint8_t role) BANKED {
    switch (role) {
    case R_PEARL: return 0;
    case R_DAISY: return 1;
    case R_WENDELL: return 2;
    case R_GUS: return 3;
    case R_SHOP: return 4;
    case R_LIB: return 5;
    default: return 255;
    }
}

static void add_points(uint8_t who, uint8_t n) {
    uint8_t v = (uint8_t)(friendship[who] + n);
    friendship[who] = v > 100 ? 100 : v;
}

/* returns a dialogue id for a heart event, or 255 */
uint8_t friend_talk(uint8_t who) BANKED {
    uint8_t bit = (uint8_t)(1 << who);
    if (!(talk_mask & bit)) {
        talk_mask |= bit;
        add_points(who, 4);
        needs_fun(4);
    }
    if (friendship[who] >= 50 && !(event_mask & bit)) {
        event_mask |= bit;
        switch (who) {
        case 0: gold_add(60); return DLG_EV_PEARL;
        case 1: items[IT_GLOW] = (uint8_t)(items[IT_GLOW] + 3); return DLG_EV_DAISY;
        case 2: items[IT_MSEED]++; if (story & (1u << 5)) gold_add(40); return DLG_EV_WENDELL;
        case 3: items[IT_FOSSIL]++; return DLG_EV_GUS;
        case 4: gold_add(80); return DLG_EV_HOBBS;
        default: items[IT_RUBY]++; return DLG_EV_IVY;
        }
    }
    if (lore_ch[who] < 5 && friendship[who] >= lore_at[lore_ch[who]]) {
        uint8_t ch = lore_ch[who]++;
        if (ch == 4) {
            switch (who) {
            case 0: gold_add(150); break;
            case 1: items[IT_RUBY]++; break;
            case 2: gold_add(120); break;
            case 3: items[IT_SAPPHIRE]++; break;
            case 4: gold_add(200); break;
            default: items[IT_MOONSTONE]++; break;
            }
        }
        toast(TOAST_LORE);
        return (uint8_t)(DLG_LORE_P1 + who * 5 + ch);
    }
    return 255;
}

/* does the player carry something this friend loves or likes? */
uint8_t friend_wants(uint8_t who) BANKED {
    uint8_t k, e;
    for (k = 0; k < 2; k++) {
        e = pref[who][k];
        if (e < CROPS ? crops[e] : items[e - 5]) {
            return 1;
        }
    }
    return 0;
}

uint8_t lore_count(uint8_t who) BANKED {
    return lore_ch[who];
}

void friends_new_day(void) BANKED {
    talk_mask = 0;
    gift_mask = 0;
}

void gift_build(void) BANKED {
    uint8_t i;
    gift_n = 0;
    for (i = 0; i < CROPS; i++) {
        if (crops[i]) gift_list[gift_n++] = i;
    }
    for (i = 0; i < ITEMS; i++) {
        if (items[i]) gift_list[gift_n++] = (uint8_t)(CROPS + i);
    }
}

void gift_label(uint8_t idx, char *dst) BANKED {
    uint8_t e = gift_list[idx], n;
    if (e < CROPS) {
        strcpy(dst, cname[e]);
        n = crops[e];
    } else {
        item_name((uint8_t)(e - CROPS), dst);
        n = items[e - CROPS];
    }
    while (*dst) dst++;
    *dst++ = ' ';
    *dst++ = 'x';
    *dst++ = (uint8_t)('0' + (n > 9 ? 9 : n));
    *dst = 0;
}

/* give the selected thing; returns the dialogue to show */
uint8_t gift_give(uint8_t idx) BANKED {
    uint8_t e = gift_list[idx], w = gift_who, bit = (uint8_t)(1 << w), pts = 3, d = DLG_GIFT_OK;
    if (gift_mask & bit) {
        return DLG_GIFT_DONE;
    }
    if (e < CROPS) crops[e]--; else items[e - CROPS]--;
    gift_mask |= bit;
    if (e == pref[w][0]) {
        pts = 16;
        d = DLG_GIFT_LOVE;
    } else if (e == pref[w][1]) {
        pts = 8;
        d = DLG_GIFT_LIKE;
    }
    add_points(w, pts);
    sound_chime();
    needs_fun(5);
    whim_done(3);
    return d;
}
