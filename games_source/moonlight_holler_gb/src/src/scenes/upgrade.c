#pragma bank 255
/* Hobbs upgrades your tools with copper, iron and gold ore: each level saves energy and speeds the work. */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "game.h"
#include "shared/sound.h"

uint8_t tool_lv[TOOLS];

static const char *const tname[TOOLS] = {"Hand", "Can", "Hoe", "Scythe", "Pick", "Rod"};
static const uint16_t cost_g[3] = {150, 400, 900};
static const uint8_t ore_it[3] = {IT_COPPER, IT_IRON, IT_GOLDORE};

void upgrade_label(char *dst) BANKED {
    static const char *const oname[3] = {"Cu", "Fe", "Au"};
    uint8_t l = tool_lv[tool];
    strcpy(dst, tname[tool]);
    strcat(dst, " Lv");
    dst[strlen(dst) + 1] = 0;
    dst[strlen(dst)] = (char)('0' + l);
    if (l < 3 && tool != 0) {
        strcat(dst, " ");
        strcat(dst, oname[l]);
        strcat(dst, "x5");
    }
}

uint16_t upgrade_cost(void) BANKED {
    return tool_lv[tool] < 3 ? cost_g[tool_lv[tool]] : 0;
}

/* 0 upgraded, 1 max, 2 need ore, 3 too poor, 4 cannot */
uint8_t upgrade_try(void) BANKED {
    uint8_t l = tool_lv[tool];
    if (tool == 0) return 4;
    if (l >= 3) return 1;
    if (items[ore_it[l]] < 5) return 2;
    if (gold < cost_g[l]) return 3;
    gold -= cost_g[l];
    items[ore_it[l]] -= 5;
    tool_lv[tool] = (uint8_t)(l + 1);
    sound_chime();
    return 0;
}
