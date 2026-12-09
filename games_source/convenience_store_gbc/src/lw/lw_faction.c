/* Factions (design doc v2, section 8): reputation tracks and the faction summary screen (panel 5). */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"

static const palette_color_t fac_pal[4] = {RGB(2, 2, 4), RGB(8, 8, 12), RGB(20, 20, 24), RGB(30, 30, 28)};
static const palette_color_t hi_pal[4] = {RGB(2, 2, 4), RGB(8, 8, 12), RGB(20, 20, 24), RGB(31, 18, 4)};

static const char *const fac_name[4] = {"HINDU DEFENSE LEAGUE", "THE HIERARCHY", "LEDGER ALLIANCE", "TINYCHAT CREW"};
static const char *const fac_tag[4] = {"faith & duty", "streets, rank", "capital, info", "online psyops"};

/* rivals: helping one faction costs rep with another */
static const uint8_t rival[4] = {FAC_HIERARCHY, FAC_HDL, FAC_TINYCHAT, FAC_LEDGER};

void rep_add(uint8_t f, int8_t d) BANKED {
    int16_t v;
    uint8_t r;
    if (f > 3) return;
    v = (int16_t)gs.rep[f] + d;
    gs.rep[f] = (int8_t)(v > 100 ? 100 : v < -100 ? -100 : v);
    if (d > 0) {
        r = rival[f];
        v = (int16_t)gs.rep[r] - d / 2;
        gs.rep[r] = (int8_t)(v < -100 ? -100 : v);
    }
}

static void put_rep(uint8_t y, int8_t v) {
    uint8_t a = (uint8_t)(v < 0 ? -v : v);
    ui_text[0] = v < 0 ? '-' : '+';
    ui_text[1] = (char)('0' + a / 100);
    ui_text[2] = (char)('0' + (a / 10) % 10);
    ui_text[3] = (char)('0' + a % 10);
    ui_text[4] = 0;
    if (ui_text[1] == '0') {
        ui_text[1] = ui_text[2];
        ui_text[2] = ui_text[3];
        ui_text[3] = 0;
    }
    ui_bg_text(15, y, v >= 40 ? 0x0D : 0x0E);
}

/* full-screen faction summary; waits for A */
void factions_screen(void) BANKED {
    uint8_t i, last = 0xFF, k;
    DISPLAY_OFF;
    HIDE_WIN;
    far_load_ui();
    ui_load();
    set_bkg_palette(6, 1, fac_pal);
    set_bkg_palette(5, 1, hi_pal);
    ui_bg_clear(0x0E);
    strcpy(ui_text, "THE FACTIONS");
    ui_bg_text(255, 0, 0x0D);
    for (i = 0; i < 4; i++) {
        strcpy(ui_text, fac_name[i]);
        ui_bg_text(0, (uint8_t)(2 + i * 3), 0x0D);
        strcpy(ui_text, fac_tag[i]);
        ui_bg_text(1, (uint8_t)(3 + i * 3), 0x0E);
        put_rep((uint8_t)(3 + i * 3), gs.rep[i]);
    }
    strcpy(ui_text, "EVERYONE HAS AN");
    ui_bg_text(255, 15, 0x0E);
    strcpy(ui_text, "AGENDA. NOBODY HAS");
    ui_bg_text(255, 16, 0x0E);
    strcpy(ui_text, "THE WHOLE PICTURE.");
    ui_bg_text(255, 17, 0x0E);
    SHOW_BKG;
    DISPLAY_ON;
    for (;;) {
        wait_vbl_done();
        k = joypad();
        if ((k & ~last) & (J_A | J_B | J_START)) break;
        last = k;
    }
    sound_chime();
    DISPLAY_OFF;
}
