/* Boot splash: the Hindu Defense League recruitment poster (in-game faction), in colour.
 * Shows until START or A (or about 20 seconds), with PRESS START blinking. */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"
#include "lw/gen_music.h"

/* NOTAREAL Game Studio logo: fade in, hold, fade out (A/START skips). First thing on boot. */
void logo_run(void) BANKED {
    uint8_t i, keys, last;
    uint16_t t;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    move_bkg(0, 0);
    far_logo_pals(0);
    far_logo_load();
    SHOW_BKG;
    DISPLAY_ON;
    for (i = 0; i <= 8; i++) { far_logo_pals(i); wait_vbl_done(); wait_vbl_done(); wait_vbl_done(); }
    last = joypad();
    for (t = 0; t < 150; t++) {
        wait_vbl_done();
        keys = joypad();
        if ((keys & ~last) & (J_START | J_A)) break;
        last = keys;
    }
    for (i = 8; i > 0; i--) { far_logo_pals(i - 1); wait_vbl_done(); wait_vbl_done(); }
    DISPLAY_OFF;
}

void splash_run(void) BANKED {
    sound_song(SONG_TITLE);
    uint8_t row[20];
    uint16_t t = 0;
    uint8_t keys, last;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    move_bkg(0, 0);
    far_splash_load();
    /* the window hides the PRESS START row while it blinks */
    memset(row, splash_blank_attr, 20);
    VBK_REG = 1;
    set_win_tiles(0, 0, 20, 1, row);
    VBK_REG = 0;
    memset(row, splash_blank_tile, 20);
    set_win_tiles(0, 0, 20, 1, row);
    move_win(7, 136);
    SHOW_BKG;
    DISPLAY_ON;
    last = joypad();
    for (;;) {
        wait_vbl_done();
        t++;
        if (t & 32) SHOW_WIN;
        else HIDE_WIN;
        keys = joypad();
        if ((keys & ~last) & (J_START | J_A)) break;
        last = keys;
        if (t >= 1200) break;
    }
    sound_chime();
    HIDE_WIN;
    DISPLAY_OFF;
}
