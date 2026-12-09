#pragma bank 255
/* Story choices: at three hearts each friend puts a question to you.  What you say changes the friendship,
   your purse, and flags in `story` that later scenes read (Wendell repays a loan, for one). */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "game.h"
#include "shared/sound.h"

uint8_t choice_mask;
uint16_t story;
uint8_t choice_who;

static const char *const q[4] = {"Pearl: roof leaks", "Daisy snuck out", "Wendell needs cash", "Gus fish tale"};
static const char *const opt[4][3] = {
    {"Pay 30 coins", "I'll fix it", "Not right now"},
    {"Keep her secret", "Tell Mamaw", "Join her!"},
    {"Lend 25 coins", "Sorry, no", "Give 5 coins"},
    {"Believe him", "Doubt it", "Top his tale"},
};
static const int8_t gold_d[4][3] = {{-30, 0, 0}, {0, 10, 0}, {-25, 0, -5}, {0, 0, 0}};
static const int8_t fr_d[4][3] = {{20, 10, -5}, {15, -10, 10}, {15, -5, 5}, {10, 3, 12}};
static const uint8_t flag_d[4][3] = {{0, 1, 255}, {2, 3, 4}, {5, 255, 6}, {7, 8, 9}};

uint8_t choice_due(uint8_t who) BANKED {
    if (who < 4 && friendship[who] >= 30 && !(choice_mask & (1 << who))) {
        choice_who = who;
        return 1;
    }
    return 0;
}

void choice_line(uint8_t row, char *dst) BANKED {
    strcpy(dst, row == 0 ? q[choice_who] : opt[choice_who][row - 1]);
}

/* returns the dialogue to show */
uint8_t choice_pick(uint8_t sel) BANKED {
    uint8_t w = choice_who;
    int8_t g = gold_d[w][sel], f = fr_d[w][sel];
    choice_mask |= (uint8_t)(1 << w);
    if (g < 0 && gold < (uint16_t)(-g)) {
        return DLG_CH_POOR;
    }
    if (g < 0) {
        gold -= (uint16_t)(-g);
        hud_dirty |= HD_GOLD;
    } else if (g > 0) {
        gold_add((uint16_t)g);
    }
    if (flag_d[w][sel] != 255) {
        story |= (uint16_t)(1u << flag_d[w][sel]);
    }
    if (f < 0) {
        friendship[w] = (uint8_t)(friendship[w] > -f ? friendship[w] + f : 0);
    } else {
        friendship[w] = (uint8_t)(friendship[w] + f > 100 ? 100 : friendship[w] + f);
    }
    sound_chime();
    return f >= 10 ? DLG_CH_GOOD : (f < 0 ? DLG_CH_BAD : DLG_CH_MEH);
}
