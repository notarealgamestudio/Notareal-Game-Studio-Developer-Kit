#pragma bank 255
/*
 * The crew: two villagers you can hire once the farm is doing well.  They live in the bunkhouse (the barn),
 * work the farm by the hour, and have needs (food, rest, fun) that the furniture you buy keeps topped up.
 * Their work is done by the numbers; they are only drawn standing at the plot they last worked.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "game.h"
#include "rt/rt.h"
#include "world_data.h"
#include "shared/sound.h"
#include "shared/style.h"

uint8_t crew_hired[2];
uint8_t crew_task[2];
uint8_t crew_need[2][3];   /* food, rest, fun: 0..60 */
uint8_t crew_unpaid[2];
uint8_t crew_cx[2], crew_cy[2];
uint8_t furn;
static uint8_t scan;

uint8_t crew_fee[2] = {40, 90};
uint8_t crew_wage[2] = {10, 15};

uint8_t crew_can_hire(uint8_t i) BANKED {
    if (crew_hired[i]) {
        return 0;
    }
    return i == 0 ? (uint8_t)(earned >= 100 && harvested >= 15) : (uint8_t)(earned >= 400 && harvested >= 50);
}

uint8_t crew_mood(uint8_t i) BANKED {
    int16_t m = (int16_t)(crew_need[i][0] + crew_need[i][1] + crew_need[i][2]) / 3;
    if (furn & 4) m += 4;
    if (furn & 8) m += 4;
    if (furn & 16) m += 6;
    if (crew_unpaid[i]) m -= 12;
    return m >= 36 ? 2 : (m >= 22 ? 1 : 0);   /* 2 happy, 1 ok, 0 sad */
}

void crew_hire(uint8_t i) BANKED {
    crew_hired[i] = 1;
    crew_task[i] = 0;
    crew_unpaid[i] = 0;
    crew_need[i][0] = crew_need[i][1] = crew_need[i][2] = 50;
    crew_cx[i] = 0;
}

static void bump(uint8_t kind) {
    if (items[kind] < 99) items[kind]++;
}

/* find a plot for the task, starting from a rotating index; returns 255 when there is nothing to do */
static uint8_t find_plot(uint8_t task) {
    uint8_t n, i;
    for (n = 0; n < PLOTS; n++) {
        i = (uint8_t)((scan + n) % PLOTS);
        switch (task) {
        case 0:
            if ((plot[i] & P_TILL) && (plot[i] & P_PLANT) && (plot[i] & 3) < RIPE && !(plot[i] & P_WET)) return i;
            break;
        case 1:
            if ((plot[i] & P_PLANT) && (plot[i] & 3) == RIPE) return i;
            break;
        default:
            if (!(plot[i] & P_PLANT)) return i;
            break;
        }
    }
    return 255;
}

static void work_once(uint8_t who) {
    uint8_t t = crew_task[who], i, col, row, kind;
    switch (t) {
    case 0:
    case 1:
    case 2:
        i = find_plot(t);
        if (i == 255) {
            return;
        }
        scan = (uint8_t)(i + 1);
        plot_cell(i, &col, &row, &kind);
        if (t == 0) {
            plot[i] |= P_WET;
        } else if (t == 1) {
            harvest_at((uint8_t)(col << 3), (uint8_t)(row << 3));
        } else if (!(plot[i] & P_TILL)) {
            plot[i] = P_TILL;
        } else if (seeds[kind]) {
            seeds[kind]--;
            plot[i] |= P_PLANT;
            plot[i] &= (uint8_t)~3;
        } else {
            return;
        }
        plot_mark(i);
        crew_cx[who] = (uint8_t)((col << 3) - 6);
        crew_cy[who] = (uint8_t)(row << 3);
        break;
    case 3:
        if (gp_happy < 5) feed_pigs(); else feed_hens();
        crew_cx[who] = who ? 140 : 60;
        crew_cy[who] = who ? 70 : 60;
        break;
    case 4:
        i = (uint8_t)(rt_random() % 10);
        bump(i < 6 ? IT_STONE : (i < 8 ? IT_GLOW : (i == 8 ? IT_QUARTZ : IT_EGG)));
        crew_cx[who] = 0;
        break;
    }
}

/* once an hour, 8am to 4pm */
void crew_hour(void) BANKED {
    uint8_t w, k, n, mood;
    for (w = 0; w < 2; w++) {
        if (!crew_hired[w]) {
            continue;
        }
        if (hour < 8 || hour >= 17) {
            crew_cx[w] = 0;
            continue;
        }
        if (crew_task[w] == 5) {
            crew_need[w][1] = (uint8_t)(crew_need[w][1] + 3 > 60 ? 60 : crew_need[w][1] + 3);
            crew_need[w][2] = (uint8_t)(crew_need[w][2] + 2 > 60 ? 60 : crew_need[w][2] + 2);
            crew_cx[w] = 0;
            continue;
        }
        if (crew_need[w][1] < 3 || crew_need[w][0] < 2) {
            crew_cx[w] = 0;
            continue;
        }
        mood = crew_mood(w);
        n = (uint8_t)(1 + mood);
        for (k = 0; k < n; k++) {
            work_once(w);
        }
        crew_need[w][0] -= 2;
        crew_need[w][1] -= 3;
        crew_need[w][2] = crew_need[w][2] ? (uint8_t)(crew_need[w][2] - 1) : 0;
    }
}

/* morning: pay the wages, then everybody has slept and eaten as well as the furniture allows */
void crew_new_day(void) BANKED {
    uint8_t w;
    for (w = 0; w < 2; w++) {
        if (!crew_hired[w]) {
            continue;
        }
        if (gold >= crew_wage[w]) {
            gold -= crew_wage[w];
            crew_unpaid[w] = 0;
        } else {
            crew_unpaid[w] = 1;
        }
        crew_need[w][0] = (uint8_t)(30 + ((furn & 2) ? 25 : 0));
        crew_need[w][1] = (uint8_t)(36 + ((furn & 32) ? 16 : 0));
        crew_need[w][2] = (uint8_t)(20 + ((furn & 1) ? 20 : 0) + ((furn & 32) ? 10 : 0));
        crew_cx[w] = 0;
    }
    hud_dirty |= HD_GOLD;
}

/* put the furniture you own into the bunkhouse, and the crew that is home */
void bunk_draw(void) BANKED {
    uint8_t i, w;
    npc_t *n;
    for (i = 0; i < FURN_CELLS; i++) {
        if (furn & (1 << furn_item[i])) {
            style_cell(furn_x[i], furn_y[i], furn_tile[i], furn_attr[i], 0);
            solid[(uint8_t)(furn_y[i] * 3 + (furn_x[i] >> 3))] |= (uint8_t)(0x80 >> (furn_x[i] & 7));
        }
    }
    for (w = 0, n = npcs; w < nnpc; w++, n++) {
        uint8_t who = (uint8_t)(n->role - R_CREW0);
        if (!crew_hired[who] || (crew_task[who] != 5 && hour >= 8 && hour < 17)) {
            n->x = n->tx = 255;
            n->y = n->ty = 255;
        }
    }
}
