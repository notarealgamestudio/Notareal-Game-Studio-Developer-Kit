/* Shared plumbing for the three arcade cabinets (Space Force III, Pillman, Viper Bros).
 * Each game lives in its own file/bank and only reads its own const data; everything here works on RAM.
 * The screen: BG layer is the playfield (VRAM0 tiles, game palettes), the window is a one-row score bar
 * at the bottom (UI font in VRAM1, palette 7), sprites are 8x8 while a cabinet is running.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"

uint8_t arc_keys, arc_press;
static uint8_t arc_last = 0xFF;
static uint16_t arc_seed = 0xACE1;

void arc_screen(void) BANKED {
    uint8_t i;
    DISPLAY_OFF;
    HIDE_WIN;
    memset(shadow_OAM, 0, 160);
    SPRITES_8x8;
    move_bkg(0, 0);
    if (_cpu == CGB_TYPE) cpu_fast();          /* cabinets run in CGB double speed; arc_done drops back */
    far_load_ui();
    VBK_REG = 1;
    fill_bkg_rect(0, 0, 32, 32, 0);
    VBK_REG = 0;
    fill_bkg_rect(0, 0, 32, 32, 0);
    for (i = 0; i < 20; i++) ui_text[i] = ' ';
    ui_text[20] = 0;
    ui_win_text(0, 0);
    move_win(7, 136);
    arc_last = 0xFF;
    arc_seed ^= (uint16_t)sys_time;
}

/* one hardware sprite, in hardware coordinates (x+8, y+16). Written as plain byte stores: SDCC 4.4 computed the
 * wrong address for set_sprite_prop() with a variable sprite number in these files. */
void arc_spr(uint8_t n, uint8_t tile, uint8_t prop, uint8_t x, uint8_t y) BANKED {
    uint8_t *o = (uint8_t *)shadow_OAM + ((uint16_t)n << 2);
    *o++ = y;
    *o++ = x;
    *o++ = tile;
    *o = prop;
}

void arc_show(void) BANKED {
    SHOW_BKG;
    SHOW_SPRITES;
    SHOW_WIN;
    DISPLAY_ON;
}

void arc_done(void) BANKED {
    DISPLAY_OFF;
    memset(shadow_OAM, 0, 160);
    HIDE_WIN;
    move_bkg(0, 0);
    if (_cpu == CGB_TYPE) cpu_slow();
    SPRITES_8x16;
}

/* call once per frame after wait_vbl_done(); the first frame after arc_screen ignores held buttons */
void arc_input(void) BANKED {
    arc_keys = joypad();
    arc_press = (uint8_t)(arc_keys & ~arc_last);
    arc_last = arc_keys;
}

uint8_t arc_rand(void) BANKED {
    arc_seed ^= (uint16_t)(arc_seed << 7);
    arc_seed ^= (uint16_t)(arc_seed >> 9);
    arc_seed ^= (uint16_t)(arc_seed << 8);
    return (uint8_t)arc_seed;
}

/* append a zero-padded 5-digit number to ui_text */
void arc_num(uint16_t v) BANKED {
    char *o = ui_text + strlen(ui_text);
    uint8_t i;
    for (i = 5; i; i--) {
        o[i - 1] = (char)('0' + v % 10);
        v /= 10;
    }
    o[5] = 0;
}

/* draw ui_text (padded to 20) on the score bar */
void arc_hud(void) BANKED {
    uint8_t n = (uint8_t)strlen(ui_text);
    while (n < 20) ui_text[n++] = ' ';
    ui_text[20] = 0;
    ui_win_text(0, 0);
}

/* START pauses; SELECT while paused quits. Returns 1 to quit. */
uint8_t arc_pause(void) BANKED {
    uint8_t r = 0;
    if (!(arc_press & J_START)) return 0;
    strcpy(ui_text, "  PAUSED  SEL=QUIT");
    arc_hud();
    for (;;) {
        wait_vbl_done();
        arc_input();
        if (arc_press & J_START) break;
        if (arc_press & J_SELECT) { r = 1; break; }
    }
    return r;
}

/* the game-over card, then the screen is left off for the caller to return to the world */
void arc_over(uint16_t score, uint8_t game) BANKED {
    arc_done();
    strcpy(ui_text, "GAME OVER||SCORE ");
    arc_num(score);
    strcat(ui_text, "|HIGH  ");
    arc_num(score > gs.hi[game] ? score : gs.hi[game]);
    if (score > gs.hi[game]) strcat(ui_text, "||NEW HIGH SCORE!");
    text_card(0);
}
