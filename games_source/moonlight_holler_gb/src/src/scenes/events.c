#pragma bank 255
/* The village bulletin board (three requests that change every other day) and the festival on the 14th of
   each season: a pig show, a fish derby, a harvest fair and a moonlight feast. */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "game.h"
#include "rt/rt.h"
#include "shared/sound.h"

#define POOL 12
uint8_t bq_e[3], bq_n[3], bq_done, ribbons, fair_day;
uint8_t f_rank, f_score, f_r[3];

static const uint8_t pool[POOL] = {CUKE, PEPPER, LETTUCE, CORN, HAY, 5 + IT_EGG, 5 + IT_BLUEGILL, 5 + IT_CARP, 5 + IT_SALAD, 5 + IT_PICKLES, 5 + IT_COAL, 5 + IT_QUARTZ};
static const uint8_t crop_unit[CROPS] = {10, 14, 8, 12, 6};
static const char *const cname[CROPS] = {"Cucumber", "Pepper", "Lettuce", "Corn", "Hay"};
static const char *const fname[4] = {"PIG SHOW", "FISH DERBY", "HARVEST FAIR", "MOON FEAST"};

void board_roll(void) BANKED {
    uint8_t i;
    for (i = 0; i < 3; i++) {
        bq_e[i] = pool[rt_random() % POOL];
        bq_n[i] = (uint8_t)(2 + rt_random() % 4);
    }
    bq_done = 0;
}

void board_new_day(void) BANKED {
    if (!(day & 1)) {
        board_roll();
    }
}

void board_line(uint8_t i, char *dst) BANKED {
    uint8_t e = bq_e[i];
    dst[0] = (char)('0' + bq_n[i]);
    dst[1] = ' ';
    if (e < CROPS) {
        strcpy(dst + 2, cname[e]);
    } else {
        item_name((uint8_t)(e - CROPS), dst + 2);
    }
}

uint16_t board_reward(uint8_t i) BANKED {
    uint8_t e = bq_e[i];
    return (uint16_t)(bq_n[i] * (e < CROPS ? crop_unit[e] : item_sell((uint8_t)(e - CROPS))) * 3 / 2 + 15);
}

/* 0 delivered, 1 missing, 2 already done */
uint8_t board_turn(uint8_t i) BANKED {
    uint8_t e = bq_e[i], have = e < CROPS ? crops[e] : items[e - CROPS];
    if (bq_done & (1 << i)) return 2;
    if (have < bq_n[i]) return 1;
    if (e < CROPS) crops[e] -= bq_n[i]; else items[e - CROPS] -= bq_n[i];
    gold_add(board_reward(i));
    bq_done |= (uint8_t)(1 << i);
    needs_fun(8);
    sound_chime();
    return 0;
}

/* ---- the festival ---- */
void fair_name(char *dst) BANKED {
    strcpy(dst, fname[cal_season()]);
}

uint8_t fair_today(void) BANKED {
    return (uint8_t)(cal_dom() == 14 && fair_day != day);
}

static uint8_t best_fish(void) {
    static const uint8_t f[5] = {IT_GOLDCARP, IT_TROUT, IT_CATFISH, IT_CARP, IT_BLUEGILL};
    static const uint8_t v[5] = {110, 45, 30, 18, 12};
    uint8_t i;
    for (i = 0; i < 5; i++) {
        if (items[f[i]]) {
            items[f[i]]--;
            return v[i];
        }
    }
    return 0;
}

/* returns 1 when an entry was made (results in f_*), 0 when there was nothing to enter */
uint8_t fair_run(uint8_t sel) BANKED {
    uint16_t sc = 0;
    uint8_t s = cal_season(), i, k;
    switch (s) {
    case 0:
        if (sel >= ROSTER_MAX || !roster_a[sel]) return 0;
        sc = (uint16_t)((roster_a[sel] == roster_b[sel] ? 30 : 48) + gp_happy * 5 + skill_level(SK_ANIMAL) * 2 + rt_random() % 25);
        break;
    case 1:
        sc = best_fish();
        if (!sc) return 0;
        sc = (uint16_t)(sc + skill_level(SK_FISH) * 2 + rt_random() % 20);
        break;
    case 2:
        for (i = 0; i < CROPS; i++) sc = (uint16_t)(sc + crops[i] * 3);
        sc = (uint16_t)(sc + harvested / 2 + rt_random() % 30);
        break;
    default:
        for (i = IT_SALAD; i <= IT_FISHFRY; i++) sc = (uint16_t)(sc + items[i] * 25);
        for (i = IT_PICKLES; i <= IT_RELISH; i++) sc = (uint16_t)(sc + items[i] * 12);
        for (i = 0; i < 4; i++) sc = (uint16_t)(sc + friendship[i] / 5);
        sc = (uint16_t)(sc + rt_random() % 20);
        break;
    }
    if (sc > 250) sc = 250;
    f_score = (uint8_t)sc;
    f_rank = 1;
    for (i = 0; i < 3; i++) {
        f_r[i] = (uint8_t)((s == 1 ? 20 : 40) + rt_random() % (s == 1 ? 90 : 70));
        if (f_r[i] > f_score) f_rank++;
    }
    fair_day = day;
    k = f_rank;
    if (k <= 3) {
        gold_add(k == 1 ? 200 : (k == 2 ? 100 : 40));
        needs_fun(30);
        sound_chime();
    }
    if (k == 1) {
        ribbons++;
        for (i = 0; i < 4; i++) friendship[i] = (uint8_t)(friendship[i] + 5 > 100 ? 100 : friendship[i] + 5);
    }
    return 1;
}
