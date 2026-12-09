#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "bank.h"
#include "probe.h"
#include "game.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/farm_animals.h"
#include "shared/sound.h"
#include "shared/style.h"

/* ====================================================================== HUD: the Stardew-style toolbar */

#define HY(y) ((uint8_t)(hud_y + (y)))

static uint8_t toast_time;

void style_number16(uint8_t x, uint8_t y, uint16_t value, uint8_t digits, uint8_t pal, uint8_t win) BANKED {
    x = (uint8_t)(x + digits - 1);
    while (digits--) {
        style_cell(x, y, (uint8_t)(128 + 53 + value % 10), (uint8_t)(pal | 0x08), win);
        value /= 10;
        x--;
    }
}

void ui_icon(uint8_t x, uint8_t y, uint8_t tile, uint8_t win) BANKED {
    style_cell(x, y, tile, (uint8_t)(1 | 0x08), win);
}

void hud_hearts(void) BANKED {
}

void hud_tools(void) BANKED {
    uint8_t i;
    for (i = 0; i < TOOLS; i++) {
        ui_icon((uint8_t)(i * 2), HY(0), (uint8_t)((i == tool ? UI_TOOL_HAND_SEL : UI_TOOL_HAND) + i), 1);
        style_cell((uint8_t)(i * 2 + 1), HY(0), T_HUD, 1, 1);
    }
}

void hud_gold(void) BANKED {
    ui_icon(12, HY(0), UI_COIN, 1);
    style_number16(13, HY(0), gold, 4, 1, 1);
    style_cell(17, HY(0), T_HUD, 1, 1);
}

void hud_energy(void) BANKED {
    uint8_t i, t, e = (uint8_t)((uint16_t)energy * 14 / energy_cap);
    uint8_t low = (uint8_t)((uint16_t)energy * 3 < energy_cap);
    ui_icon(0, HY(1), UI_BOLT, 1);
    for (i = 0; i < 7; i++) {
        if (e >= i * 2 + 2) {
            t = low ? UI_EN_LOW : UI_EN_FULL;
        } else if (e >= i * 2 + 1) {
            t = low ? UI_EN_LOW : UI_EN_HALF;
        } else {
            t = UI_EN_EMPTY;
        }
        ui_icon((uint8_t)(1 + i), HY(1), t, 1);
    }
}

void hud_sky(void) BANKED {
    ui_icon(18, HY(0), weather == WX_SNOW ? UI_CLOUD : (rain ? UI_RAIN : (night ? UI_MOON : UI_SUN)), 1);
    style_cell(19, HY(0), T_HUD, 1, 1);
}

void hud_clock(void) BANKED {
    uint8_t h12 = (uint8_t)(hour % 12);
    if (h12 == 0) {
        h12 = 12;
    }
    static const char *const sn[4] = {"Sp", "Su", "Fa", "Wi"};
    ui_icon(12, HY(1), (uint8_t)(mood_tier() == 2 ? UI_FACE_HAPPY : (mood_tier() == 1 ? UI_FACE_OK : UI_FACE_SAD)), 1);
    style_text(8, HY(1), sn[cal_season()], 1, 1);
    style_number(10, HY(1), cal_dom(), 2, 1, 1);
    if (h12 < 10) {
        style_text(14, HY(1), " ", 1, 1);
        style_number(15, HY(1), h12, 1, 1, 1);
    } else {
        style_number(14, HY(1), h12, 2, 1, 1);
    }
    style_text(16, HY(1), ":", 1, 1);
    style_number(17, HY(1), minute, 2, 1, 1);
    style_text(19, HY(1), hour < 12 ? "a" : "p", 1, 1);
}

void toast_item(uint8_t item) BANKED {
    char buf[13];
    uint8_t x;
    buf[0] = '+';
    item_name(item, buf + 1);
    buf[11] = 0;
    for (x = 0; x < 11; x++) {
        style_cell(x, HY(0), T_HUD, 1, 1);
    }
    style_text(0, HY(0), buf, 1, 1);
    toast_time = 70;
}

void toast_buf(char *s) BANKED {
    char buf[12];
    uint8_t x;
    strncpy(buf, s, 11);
    buf[11] = 0;
    for (x = 0; x < 11; x++) {
        style_cell(x, HY(0), T_HUD, 1, 1);
    }
    style_text(0, HY(0), buf, 1, 1);
    toast_time = 70;
}

void toast_floor(uint8_t floor) BANKED {
    uint8_t x;
    for (x = 0; x < 11; x++) {
        style_cell(x, HY(0), T_HUD, 1, 1);
    }
    style_text(0, HY(0), "Floor", 1, 1);
    style_number(6, HY(0), floor, 2, 1, 1);
    toast_time = 70;
}

uint8_t toast_busy(void) BANKED {
    return toast_time;
}

void toast(uint8_t id) BANKED {
    static const char *const text[23] = {"Too tired!", "No seeds", "Glow treat!", "Wheek!", "Cluck!", "Use pickaxe", "", "", "", "", "", "",
                                         "Wrong season", "Level up!", "Ladder!", "Ouch!", "Slain!", "Need pickaxe", "Munch munch!", "Bring treats", "Whim done!", "Guide tip!", "New story!"};
    uint8_t x;
    for (x = 0; x < 11; x++) {
        style_cell(x, HY(0), T_HUD, 1, 1);
    }
    style_text(0, HY(0), text[id], 1, 1);
    toast_time = 70;
}

void hud_draw(void) BANKED {
    uint8_t x, y;
    for (y = 0; y < 2; y++) {
        for (x = 0; x < 20; x++) {
            style_cell(x, HY(y), T_HUD, 1, 1);
        }
    }
    toast_time = 0;
    hud_tools();
    hud_gold();
    hud_energy();
    hud_sky();
    hud_clock();
    hud_dirty = 0;
}

/* one piece of the HUD per frame keeps the screen steady */
void hud_update(void) BANKED {
    if (toast_time && --toast_time == 0) {
        hud_dirty |= HD_TOOLS;
    }
    if (hud_dirty && !toast_time) {
        if (hud_dirty & HD_TOOLS) {
            hud_dirty &= (uint8_t)~HD_TOOLS;
            hud_tools();
        } else if (hud_dirty & HD_ENERGY) {
            hud_dirty &= (uint8_t)~HD_ENERGY;
            hud_energy();
        } else if (hud_dirty & HD_GOLD) {
            hud_dirty &= (uint8_t)~HD_GOLD;
            hud_gold();
        } else if (hud_dirty & HD_CLOCK) {
            hud_dirty &= (uint8_t)~HD_CLOCK;
            hud_clock();
        } else if (hud_dirty & HD_SKY) {
            hud_dirty &= (uint8_t)~HD_SKY;
            hud_sky();
        } else {
            hud_dirty = 0;
        }
    } else if (hud_dirty & ~HD_TOOLS) {
        if (hud_dirty & HD_ENERGY) {
            hud_dirty &= (uint8_t)~HD_ENERGY;
            hud_energy();
        } else if (hud_dirty & HD_GOLD) {
            hud_dirty &= (uint8_t)~HD_GOLD;
            hud_gold();
        } else if (hud_dirty & HD_CLOCK) {
            hud_dirty &= (uint8_t)~HD_CLOCK;
            hud_clock();
        } else if (hud_dirty & HD_SKY) {
            hud_dirty &= (uint8_t)~HD_SKY;
            hud_sky();
        }
    }
}
/* ====================================================================== light and fades */

static palette_color_t fade_b[32];
static palette_color_t tinted[32];
static palette_color_t fade_o[32];

palette_color_t dim(palette_color_t c, uint8_t level) BANKED {
    uint8_t r = (uint8_t)(c & 31);
    uint8_t g = (uint8_t)((c >> 5) & 31);
    uint8_t b = (uint8_t)((c >> 10) & 31);
    r = (uint8_t)((uint8_t)(r * level) >> 3);
    g = (uint8_t)((uint8_t)(g * level) >> 3);
    b = (uint8_t)((uint8_t)(b * level) >> 3);
    return (palette_color_t)(r | ((uint16_t)g << 5) | ((uint16_t)b << 10));
}

void light_calc(void) BANKED {
    night = (uint8_t)((hour >= 20 || hour < 6) && !(aflags & FLAG_INDOOR));
}

/* level 8 = normal, 0 = black */
void fade_apply(uint8_t level) BANKED {
    uint8_t i;
    tint_apply(tinted, night ? pal_night : pal_day);
    for (i = 0; i < 32; i++) {
        fade_b[i] = dim(tinted[i], level);
        fade_o[i] = dim(farm_spr_pal[i], level);
    }
    set_bkg_palette(0, 8, fade_b);
    set_sprite_palette(0, 8, fade_o);
}

void set_light(void) BANKED {
    light_calc();
    tint_apply(tinted, night ? pal_night : pal_day);
    set_bkg_palette(0, 8, tinted);
    hud_sprites();
    area_music();
}

void fade_out(void) BANKED {
    uint8_t l;
    for (l = 7; l < 8; l--) {
        vsync();
        fade_apply(l);
        if (l == 0) {
            break;
        }
    }
}

void fade_in(void) BANKED {
    uint8_t l;
    for (l = 1; l <= 8; l++) {
        vsync();
        fade_apply(l);
    }
}
void hud_sprites(void) BANKED {
    uint8_t i;
    for (i = SLOT_HUD; i < 40; i++) {
        shadow_OAM[i].y = 0;
    }
}
