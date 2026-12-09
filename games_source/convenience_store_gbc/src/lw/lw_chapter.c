/* Chapter title cards, styled after the panel headers of the story image. */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"

static const palette_color_t card_pal[4] = {RGB(1, 1, 2), RGB(8, 8, 10), RGB(22, 20, 14), RGB(30, 29, 24)};
static const palette_color_t dread_pal[4] = {RGB(0, 0, 0), RGB(6, 0, 1), RGB(16, 2, 3), RGB(29, 6, 6)};
static const palette_color_t dread_dim[4] = {RGB(0, 0, 0), RGB(3, 0, 0), RGB(8, 1, 1), RGB(14, 3, 3)};

static const char *const titles[14] = {
    "THE CONVENIENCE|STORE", "GOING INTO ANALYSIS", "IT GETS WORSE", "THE CONSPIRACY|REVEALED",
    "FACTIONS FORM", "THE FACTIONS", "DECONSTRUCTING|THE GAME", "ATLANTA", "INTERVENTIONS",
    "PAID TELEVISION|ACTORS", "THE GAZE AND|THE SCENE", "BITCOIN MILLIONAIRES", "FLOWS OF CAPITAL",
    "THE [PLACEHOLDER]",
};
static const char *const quotes[14] = {
    "NOBODY BELONGS HERE.", "\"I DON'T KNOW WHAT|I'M DOING ANYMORE.\"", "SCRIPTS I DON'T|REMEMBER AGREEING|TO.",
    "AND WHO'S WATCHING?", "THEY JUST KNOW|THEIR ROLE.", "EVERYONE HAS|AN AGENDA.", "MISSION PASSED:|SYSTEM REINFORCED.",
    "NEW STATE.|SAME SCRIPT.", "NOT TO SAVE ME.|TO PLACE THEIR BET.", "DOES IT MATTER?", "CECI N'EST PAS MOI.",
    "WEALTH IS THE POWER|TO WRITE REALITY.", "CONTROL THE FLOW.|CONTROL THE STORY.", "I WANT TO BE|THE WHOLE GAME.",
};

static void centered(uint8_t y, const char *s) {
    uint8_t i = 0;
    while (*s) {
        if (*s == '|') {
            ui_text[i] = 0;
            ui_bg_text(255, y++, 0x0E);
            i = 0;
            s++;
            continue;
        }
        if (i < 20) ui_text[i++] = *s;
        s++;
    }
    ui_text[i] = 0;
    ui_bg_text(255, y, 0x0E);
}

/* full-screen "CHAPTER n" card; waits for A or about 5 seconds */
void chapter_card(uint8_t n) BANKED {
    uint16_t t;
    uint8_t last = 0xFF, k;
    if (n > 13) n = 13;
    DISPLAY_OFF;
    HIDE_WIN;
    memset(shadow_OAM, 0, 160);
    move_bkg(0, 0);
    far_load_ui();
    set_bkg_palette(6, 1, card_pal);
    ui_bg_clear(0x0E);
    if (n) {
        strcpy(ui_text, "CHAPTER ");
        if (n >= 10) {
            ui_text[8] = '1';
            ui_text[9] = (char)('0' + n - 10);
            ui_text[10] = 0;
        } else {
            ui_text[8] = (char)('0' + n);
            ui_text[9] = 0;
        }
    } else {
        strcpy(ui_text, "PROLOGUE");
    }
    ui_bg_text(255, 5, 0x0E);
    centered(7, titles[n]);
    centered(12, quotes[n]);
    SHOW_BKG;
    DISPLAY_ON;
    sound_chime();
    for (t = 0; t < 300; t++) {
        wait_vbl_done();
        k = joypad();
        if ((k & ~last) & (J_A | J_START)) break;
        last = k;
    }
    DISPLAY_OFF;
}

static char card_buf[200];

static void card_lines(void) {
    /* card_buf holds lines separated by '|'; centre them vertically */
    uint8_t lines = 1, y, i = 0;
    const char *p = card_buf;
    for (; *p; p++) {
        if (*p == '|') lines++;
    }
    y = (uint8_t)(9 - lines / 2);
    for (p = card_buf;; p++) {
        if (*p == '|' || *p == 0) {
            ui_text[i] = 0;
            if (i) ui_bg_text(255, y, 0x0E);
            y++;
            i = 0;
            if (*p == 0) break;
            continue;
        }
        if (i < 20) ui_text[i++] = *p;
    }
}

void text_card(uint8_t mood) BANKED {
    uint16_t t;
    uint8_t last = 0xFF, k;
    strcpy(card_buf, ui_text);
    DISPLAY_OFF;
    HIDE_WIN;
    memset(shadow_OAM, 0, 160);
    move_bkg(0, 0);
    far_load_ui();
    set_bkg_palette(6, 1, mood ? dread_pal : card_pal);
    ui_bg_clear(0x0E);
    card_lines();
    SHOW_BKG;
    DISPLAY_ON;
    for (t = 0; t < 360; t++) {
        wait_vbl_done();
        if (mood && (t & 15) == 0) set_bkg_palette(6, 1, ((t >> 4) % 5) == 3 ? dread_dim : dread_pal);
        k = joypad();
        if (t > 20 && ((k & ~last) & (J_A | J_START))) break;
        last = k;
    }
    DISPLAY_OFF;
}

/* Chapter 2 opening (panel 2): three flickering cards */
void nightmare_run(void) BANKED {
    strcpy(ui_text, "NIGHTMARES.");
    text_card(1);
    strcpy(ui_text, "PARANOIA.");
    text_card(1);
    strcpy(ui_text, "SCRIPTS I DON'T|REMEMBER AGREEING|TO.");
    text_card(1);
}
