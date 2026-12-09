#pragma bank 255
/* Sims-style life: hunger and fun drain through the day, mood follows the lower of the two, a daily whim
   pays out when fulfilled, and three long aspirations (farmer, rancher, explorer) reward milestones. */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "game.h"
#include "rt/rt.h"
#include "shared/sound.h"

uint8_t hunger = 40, fun = 40, whim, whim_ok;
uint8_t asp_tier[3];

static const char *const wname[6] = {"Cook a meal", "Catch a fish", "Forage a plant", "Give a gift", "Harvest a crop", "Beat a slime"};
static const char *const aname[3] = {"Farmer", "Rancher", "Explorer"};
static const uint8_t farm_goal[3] = {25, 80, 160};
static const uint8_t pig_goal[3] = {3, 6, 11};
static const uint8_t mine_goal[3] = {5, 15, 30};

uint8_t mood_tier(void) BANKED {
    uint8_t m = hunger < fun ? hunger : fun;
    return m >= 40 ? 2 : (m >= 15 ? 1 : 0);
}

static uint8_t last_tier = 1;

static void check_mood(void) {
    uint8_t t = mood_tier();
    hud_dirty |= HD_CLOCK;
    if (t != last_tier) {
        last_tier = t;
        energy_recalc();
    }
}

void needs_eat(uint8_t e) BANKED {
    uint16_t v = (uint16_t)(hunger + e);
    hunger = (uint8_t)(v > 60 ? 60 : v);
    check_mood();
}

void needs_fun(uint8_t n) BANKED {
    uint16_t v = (uint16_t)(fun + n);
    fun = (uint8_t)(v > 60 ? 60 : v);
    check_mood();
}

void needs_hour(void) BANKED {
    if (hunger) hunger--;
    if (fun && (hour & 1)) fun--;
    check_mood();
}

void whim_done(uint8_t id) BANKED {
    if (whim == id && !whim_ok) {
        whim_ok = 1;
        gold_add(15);
        needs_fun(20);
        toast(TOAST_WHIM);
        sound_chime();
    }
}

static uint8_t progress(uint8_t a) {
    uint8_t n = 0, k;
    switch (a) {
    case 0: return harvested;
    case 1:
        for (k = 0; k < 11; k++) if (pig_dex & (1u << k)) n++;
        return n;
    default: return mine_max;
    }
}

static const uint8_t *goals(uint8_t a) {
    return a == 0 ? farm_goal : (a == 1 ? pig_goal : mine_goal);
}

void asp_check(void) BANKED {
    uint8_t a;
    for (a = 0; a < 3; a++) {
        if (asp_tier[a] < 3 && progress(a) >= goals(a)[asp_tier[a]]) {
            gold_add((uint16_t)(100 * (1 + asp_tier[a] * 2)));
            asp_tier[a]++;
            toast(TOAST_LEVEL);
        }
    }
}

void needs_new_day(void) BANKED {
    if (hunger < 30) hunger = 30;
    if (fun < 30) fun = 30;
    whim = (uint8_t)(rt_random() % 6);
    whim_ok = 0;
    asp_check();
    check_mood();
}

void whim_line(char *dst) BANKED {
    strcpy(dst, wname[whim]);
}

void asp_line(uint8_t a, char *dst) BANKED {
    strcpy(dst, aname[a]);
}

/* progress and the next goal, for the screen */
uint8_t asp_prog(uint8_t a) BANKED {
    return progress(a);
}

uint8_t asp_goal(uint8_t a) BANKED {
    return asp_tier[a] < 3 ? goals(a)[asp_tier[a]] : 0;
}
