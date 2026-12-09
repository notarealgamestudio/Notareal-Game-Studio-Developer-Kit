#pragma bank 255
/* The stove: four recipes, and a preserves jar that turns a crop into something worth three times as much. */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "game.h"
#include "shared/sound.h"

uint8_t jar_kind, jar_days, jar_pick;

static const char *const rname[4] = {"Salad", "Pepper stew", "Cornbread", "Fish fry"};
static const char *const rreq[4] = {"1 lettuce 1 cuke", "2 pepper", "2 corn 1 egg", "1 fish 1 corn"};
static const uint8_t rres[4] = {IT_SALAD, IT_STEW, IT_CORNBREAD, IT_FISHFRY};
static const char *const cname[4] = {"Cucumber", "Pepper", "Lettuce", "Corn"};
static const uint8_t jar_item[4] = {IT_PICKLES, IT_HOTSAUCE, IT_SLAW, IT_RELISH};

void recipe_line(uint8_t i, uint8_t which, char *dst) BANKED {
    strcpy(dst, which ? rreq[i] : rname[i]);
}

static void add(uint8_t it) {
    items[it] = (uint8_t)(items[it] + 1 > 99 ? 99 : items[it] + 1);
}

/* 1 = cooked, 0 = missing something */
uint8_t cook(uint8_t i) BANKED {
    uint8_t fish = 255;
    switch (i) {
    case 0:
        if (crops[LETTUCE] < 1 || crops[CUKE] < 1) return 0;
        crops[LETTUCE]--; crops[CUKE]--;
        break;
    case 1:
        if (crops[PEPPER] < 2) return 0;
        crops[PEPPER] -= 2;
        break;
    case 2:
        if (crops[CORN] < 2 || !items[IT_EGG]) return 0;
        crops[CORN] -= 2; items[IT_EGG]--;
        break;
    default:
        if (items[IT_BLUEGILL]) fish = IT_BLUEGILL;
        else if (items[IT_CARP]) fish = IT_CARP;
        else if (items[IT_CATFISH]) fish = IT_CATFISH;
        else if (items[IT_TROUT]) fish = IT_TROUT;
        if (fish == 255 || crops[CORN] < 1) return 0;
        items[fish]--; crops[CORN]--;
        break;
    }
    add(rres[i]);
    whim_done(0);
    sound_chime();
    return 1;
}

void jar_label(char *dst) BANKED {
    if (jar_kind && jar_days) {
        strcpy(dst, "Jar: ready in ");
        dst[14] = (char)('0' + jar_days);
        dst[15] = 0;
    } else if (jar_kind) {
        strcpy(dst, "Jar: READY! A-take");
    } else {
        strcpy(dst, "Jar: ");
        strcat(dst, cname[jar_pick]);
        strcat(dst, " (L/R)");
    }
}

/* returns a message number: 3 collected, 4 started, 5 busy, 6 missing */
uint8_t jar_action(void) BANKED {
    if (jar_kind && !jar_days) {
        add(jar_item[jar_kind - 1]);
        jar_kind = 0;
        sound_chime();
        return 3;
    }
    if (jar_kind) return 5;
    if (!crops[jar_pick]) return 6;
    crops[jar_pick]--;
    jar_kind = (uint8_t)(jar_pick + 1);
    jar_days = 2;
    return 4;
}

void kitchen_new_day(void) BANKED {
    if (jar_kind && jar_days) jar_days--;
}
