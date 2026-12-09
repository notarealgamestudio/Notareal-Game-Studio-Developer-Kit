#pragma bank 255
/*
 * Time of year (4 seasons of 14 days), weather, which crops grow when, the colour grading that goes with
 * season / weather / time of day, and the skill levels.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "game.h"
#include "rt/rt.h"

uint8_t cal_dom(void) BANKED {
    return (uint8_t)((day - 1) % 14 + 1);
}

uint8_t cal_season(void) BANKED {
    return (uint8_t)(((day - 1) / 14) & 3);
}

uint8_t cal_year(void) BANKED {
    return (uint8_t)((day - 1) / 56 + 1);
}

/* spring, summer, fall, winter masks */
static const uint8_t season_mask[CROPS] = {0x03, 0x06, 0x05, 0x06, 0x0F};

uint8_t crop_in_season(uint8_t kind) BANKED {
    return (uint8_t)((season_mask[kind] >> cal_season()) & 1);
}

void cal_weather_roll(void) BANKED {
    uint8_t r = (uint8_t)(rt_random() % 100), s = cal_season();
    weather = WX_SUN;
    if (day == 1) {
        r = 99;
    }
    switch (s) {
    case 0: if (r < 22) weather = WX_RAIN; else if (r < 26) weather = WX_STORM; break;
    case 1: if (r < 12) weather = WX_RAIN; else if (r < 22) weather = WX_STORM; break;
    case 2: if (r < 22) weather = WX_RAIN; break;
    default: if (r < 30) weather = WX_SNOW; break;
    }
    rain = (uint8_t)(weather == WX_RAIN || weather == WX_STORM);
}

/* a new season: whatever cannot stand the weather withers */
void season_change(void) BANKED {
    uint8_t i, col, row, kind;
    for (i = 0; i < PLOTS; i++) {
        if (plot[i] & P_PLANT) {
            plot_cell(i, &col, &row, &kind);
            if (!crop_in_season(kind)) {
                plot[i] = P_TILL;
            }
        }
    }
}

/* ---- colour grading ---------------------------------------------------------------------------- */

static const uint8_t season_rgb[4][3] = {{8, 8, 8}, {9, 8, 7}, {9, 7, 5}, {7, 8, 10}};
static const uint8_t weather_rgb[4][3] = {{8, 8, 8}, {6, 6, 7}, {5, 5, 6}, {8, 9, 10}};

void tint_apply(palette_color_t *dst, const palette_color_t *src) BANKED {
    uint8_t i, k, c[3], hr[3] = {8, 8, 8};
    const uint8_t *sr = season_rgb[cal_season()];
    const uint8_t *wr = weather_rgb[weather & 3];
    uint16_t v;
    if (aflags & FLAG_INDOOR) {
        for (i = 0; i < 32; i++) dst[i] = src[i];
        return;
    }
    if (hour == 6 || hour == 7) {
        hr[0] = 9; hr[2] = 7;
    } else if (hour == 18 || hour == 19) {
        hr[0] = 9; hr[1] = 7; hr[2] = 6;
    }
    for (i = 0; i < 32; i++) {
        if (i >= 4 && i < 8) {      /* the HUD palette is never tinted */
            dst[i] = src[i];
            continue;
        }
        v = src[i];
        c[0] = (uint8_t)(v & 31);
        c[1] = (uint8_t)((v >> 5) & 31);
        c[2] = (uint8_t)((v >> 10) & 31);
        for (k = 0; k < 3; k++) {
            uint16_t t = (uint16_t)(c[k] * sr[k] >> 3);
            t = (uint16_t)(t * wr[k] >> 3);
            t = (uint16_t)(t * hr[k] >> 3);
            c[k] = (uint8_t)(t > 31 ? 31 : t);
        }
        dst[i] = (palette_color_t)(c[0] | ((uint16_t)c[1] << 5) | ((uint16_t)c[2] << 10));
    }
}

/* ---- skills ------------------------------------------------------------------------------------- */

static const uint16_t thresholds[10] = {15, 40, 80, 130, 190, 260, 340, 430, 530, 650};

uint8_t skill_level(uint8_t sk) BANKED {
    uint8_t l = 0;
    while (l < 10 && xp[sk] >= thresholds[l]) {
        l++;
    }
    return l;
}

void energy_recalc(void) BANKED {
    uint8_t k, total = 0;
    uint16_t cap;
    for (k = 0; k < SKILLS; k++) {
        total = (uint8_t)(total + skill_level(k));
    }
    cap = (uint16_t)(ENERGY_MAX + total * 2);
    if (mood_tier() == 2) cap += 10;
    else if (mood_tier() == 0) cap -= 10;
    energy_cap = (uint8_t)(cap > 120 ? 120 : cap);
    if (energy > energy_cap) {
        energy = energy_cap;
    }
    hud_dirty |= HD_ENERGY;
}

void skill_xp(uint8_t sk, uint8_t amount) BANKED {
    uint8_t before = skill_level(sk);
    xp[sk] = (uint16_t)(xp[sk] + amount > 999 ? 999 : xp[sk] + amount);
    if (skill_level(sk) != before) {
        toast(TOAST_LEVEL);
        sound_chime();
        energy_recalc();
    }
}
