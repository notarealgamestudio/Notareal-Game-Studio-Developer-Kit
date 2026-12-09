/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#include "art.h"
#include "rt/rt.h"
#include "shared/style.h"

BANKREF_EXTERN(forge_assets)

static const palette_color_t boot_palettes[] = {
    RGB(28, 31, 26), RGB(17, 24, 14), RGB(6, 13, 10), RGB(1, 3, 4),
    RGB(8, 16, 31), RGB(4, 8, 24), RGB(2, 4, 16), RGB(0, 0, 6)
};

void style_boot(void) {
    BGP_REG = 0xE4;
    OBP0_REG = 0xE4;
    set_bkg_palette(0, 2, boot_palettes);
    set_sprite_palette(0, 2, boot_palettes);
}

void style_paint(void) {
    uint8_t row[20];
    uint8_t line;
    uint8_t column;
    VBK_REG = 1;
    for (line = 0; line < 18; line++) {
        for (column = 0; column < 20; column++) {
            row[column] = (uint8_t)(line >= 9);
        }
        set_bkg_tiles(0, line, 20, 1, row);
    }
    VBK_REG = 0;
}

void style_fill(uint8_t tile) {
    uint8_t row[20];
    uint8_t line;
    for (line = 0; line < 20; line++) {
        row[line] = tile;
    }
    for (line = 0; line < 18; line++) {
        set_bkg_tiles(0, line, 20, 1, row);
    }
}

void style_screen(const uint8_t *map, const uint8_t *attr, const palette_color_t *bg, const palette_color_t *spr) {
    uint8_t glyph[16];
    uint8_t i;
    uint8_t j;
    const uint8_t *font = rt_font_tiles;
    uint8_t save = CURRENT_BANK;
    DISPLAY_OFF;
    SWITCH_ROM(BANK(forge_assets));
    set_bkg_palette(0, 8, bg);
    set_sprite_palette(0, 8, spr);
    set_bkg_data(0, BG_TILE_COUNT, bg_tiles);
    rt_text_load(FONT_TILE);
    VBK_REG = 1;
    for (i = 0; i < RT_FONT_TILES; i++) {
        for (j = 0; j < 16; j += 2) {
            glyph[j] = 0;
            glyph[j + 1] = (uint8_t)~font[j];
        }
        set_bkg_data((uint8_t)(FONT_TILE + i), 1, glyph);
        font += 16;
    }
    set_sprite_data(FIG_AUSTIN, 4, austin_spr);
    set_sprite_data(FIG_WALK, 4, walk_spr);
    set_sprite_data(FIG_LIFT, 4, lift_spr);
    set_sprite_data(FIG_GIRL, 4, girl_spr);
    set_sprite_data(FIG_SHOPPER, 4, shopper_spr);
    set_sprite_data(FIG_THIEF, 4, thief_spr);
    set_sprite_data(FIG_MAYA, 4, maya_spr);
    set_sprite_data(FIG_LEO, 4, leo_spr);
    set_sprite_data(FIG_RAY, 4, ray_spr);
    set_sprite_data(FIG_HERO4, 4, hero4_spr);
    set_sprite_data(FIG_SLIME, 4, slime_spr);
    set_sprite_data(FIG_BOSS, 4, boss_spr);
    set_sprite_data(FIG_GOLEM, 4, golem_spr);
    set_sprite_data(FIG_WYRM, 4, wyrm_spr);
    set_sprite_data(FIG_KING, 4, king_spr);
    set_sprite_data(ICON_ALERT, 3, icon_tiles);
    set_bkg_tiles(0, 0, 20, 18, attr);
    for (i = 0; i < 4; i++) {
        style_win_row(i, 0);
    }
    VBK_REG = 0;
    set_bkg_tiles(0, 0, 20, 18, map);
    SWITCH_ROM(save);
    move_bkg(0, 0);
    HIDE_WIN;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

void style_win_row(uint8_t y, uint8_t tile) {
    uint8_t row[20];
    uint8_t i;
    for (i = 0; i < 20; i++) {
        row[i] = tile;
    }
    set_win_tiles(0, y, 20, 1, row);
}

uint8_t style_fig(uint8_t slot, uint8_t x, uint8_t y, uint8_t tile, uint8_t top, uint8_t bottom) {
    OAM_item_t *oam = &shadow_OAM[slot];
    uint8_t left = (uint8_t)(x - 4);
    uint8_t up = (uint8_t)(y - 8);
    top |= 0x08;
    bottom |= 0x08;
    oam->y = up;
    oam->x = left;
    oam->tile = tile;
    oam->prop = top;
    oam++;
    oam->y = up;
    oam->x = (uint8_t)(left + 8);
    oam->tile = (uint8_t)(tile + 1);
    oam->prop = top;
    oam++;
    oam->y = y;
    oam->x = left;
    oam->tile = (uint8_t)(tile + 2);
    oam->prop = bottom;
    oam++;
    oam->y = y;
    oam->x = (uint8_t)(left + 8);
    oam->tile = (uint8_t)(tile + 3);
    oam->prop = bottom;
    return (uint8_t)(slot + 4);
}

uint8_t style_icon(uint8_t slot, uint8_t x, uint8_t y, uint8_t tile, uint8_t pal) {
    OAM_item_t *oam = &shadow_OAM[slot];
    oam->y = y;
    oam->x = x;
    oam->tile = tile;
    oam->prop = (uint8_t)(pal | 0x08);
    return (uint8_t)(slot + 1);
}

void style_hide(uint8_t slot) {
    for (; slot < 40; slot++) {
        shadow_OAM[slot].y = 0;
    }
}

void style_text(uint8_t x, uint8_t y, const char *text, uint8_t width) {
    uint8_t row[20];
    uint8_t i = 0;
    while (i < width) {
        row[i] = (uint8_t)(FONT_TILE + (*text ? rt_glyph(*text++) : 0));
        i++;
    }
    set_bkg_tiles(x, y, width, 1, row);
}

void style_number(uint8_t x, uint8_t y, uint16_t value, uint8_t digits) {
    uint8_t row[3];
    uint8_t hundreds = 0;
    uint8_t tens = 0;
    while (value >= 100) {
        value -= 100;
        hundreds++;
    }
    while (value >= 10) {
        value -= 10;
        tens++;
    }
    row[0] = (uint8_t)(FONT_TILE + 53 + (digits == 3 ? hundreds : tens));
    row[1] = (uint8_t)(FONT_TILE + 53 + (digits == 3 ? tens : value));
    row[2] = (uint8_t)(FONT_TILE + 53 + value);
    set_bkg_tiles(x, y, digits, 1, row);
}

void style_bar(uint8_t x, uint8_t y, uint8_t value) {
    uint8_t row[3];
    uint8_t i;
    for (i = 0; i < 3; i++) {
        row[i] = (uint8_t)(T_BAR0 + (value >= 8 ? 8 : value));
        value = value >= 8 ? (uint8_t)(value - 8) : 0;
    }
    set_bkg_tiles(x, y, 3, 1, row);
}

/* tile animation and palette swaps read the art bank, so they go through here (bank 0) */
void style_anim(uint8_t first, uint8_t count, const uint8_t *data) {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(forge_assets));
    set_bkg_data(first, count, data);
    SWITCH_ROM(save);
}

void style_pals(uint8_t bg_first, uint8_t bg_count, const palette_color_t *bg, uint8_t spr_first,
                const palette_color_t *spr) {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(forge_assets));
    set_bkg_palette(bg_first, bg_count, bg);
    set_sprite_palette(spr_first, 1, spr);
    SWITCH_ROM(save);
}
