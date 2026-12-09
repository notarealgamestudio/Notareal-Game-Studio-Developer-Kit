/* Boot flow (design doc v2, section 3): production card, title screen, main menu, Session slots, options.
 * Runs after the HDL poster. Game Boy Color only; on DMG the original v1 flow is used. */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"
#include "lw/gen_music.h"

#define ATTR_UI 0x0F       /* VRAM1 font, palette 7 */
#define ATTR_NEON 0x0E     /* VRAM1 font, palette 6 */

static const palette_color_t neon_on[4] = {RGB(0, 0, 1), RGB(8, 1, 3), RGB(20, 4, 8), RGB(31, 9, 12)};
static const palette_color_t neon_dim[4] = {RGB(0, 0, 1), RGB(4, 1, 2), RGB(8, 2, 4), RGB(12, 3, 5)};
static const palette_color_t live_red[4] = {RGB(0, 0, 1), RGB(10, 2, 2), RGB(20, 3, 3), RGB(31, 4, 4)};
static const palette_color_t card_blue[4] = {RGB(3, 6, 20), RGB(6, 10, 24), RGB(20, 24, 31), RGB(31, 31, 31)};

static const char *const chapter_name[14] = {
    "PROLOGUE", "ANALYSIS", "WORSE", "CONSPIRA", "FACTIONS", "THE FACT", "DECONSTR",
    "ATLANTA", "INTERVEN", "ACTORS", "THE GAZE", "BITCOIN", "FLOWS", "PLACEHLD",
};

static uint8_t last;
static uint8_t seed = 77;

static uint8_t rnd(void) {
    seed = (uint8_t)(seed * 37 + 11 + (uint8_t)sys_time);
    return seed;
}

static uint8_t edge(void) {
    uint8_t k = joypad();
    uint8_t p = (uint8_t)(k & ~last);
    last = k;
    return p;
}

static void spr(uint8_t slot, uint8_t x, uint8_t y, uint8_t tile, uint8_t prop) {
    shadow_OAM[slot].x = x;
    shadow_OAM[slot].y = y;
    shadow_OAM[slot].tile = tile;
    shadow_OAM[slot].prop = prop;
}

static void screen_off(void) {
    DISPLAY_OFF;
    HIDE_WIN;
    memset(shadow_OAM, 0, 160);
    move_bkg(0, 0);
}

static void say_line(uint8_t y, const char *s, uint8_t attr) {
    strcpy(ui_text, s);
    ui_bg_text(255, y, attr);
}

/* ---------------------------------------------------------------- production card (about 6 s) */
void production_run(void) BANKED {
    static const char sign[] = "QUICK MART";
    uint16_t t;
    uint8_t shown = 0, i, p;
    char part[11];
    screen_off();
    far_load_ui();
    ui_load();
    set_bkg_palette(6, 1, neon_dim);
    set_bkg_palette(5, 1, live_red);
    ui_bg_clear(ATTR_NEON);
    SPRITES_8x16;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
    last = joypad();
    for (t = 0; t < 360; t++) {
        wait_vbl_done();
        p = edge();
        if (p & (J_A | J_B | J_START)) break;
        /* 1: the neon sign builds letter by letter, with a flicker */
        if (t < 100 && (t & 7) == 0 && shown < 10) {
            shown++;
            memcpy(part, sign, shown);
            part[shown] = 0;
            strcpy(ui_text, part);
            ui_bg_text(5, 8, ATTR_NEON);
            sound_effect();
        }
        if (t < 180) set_bkg_palette(6, 1, (rnd() & 15) == 0 ? neon_dim : neon_on);
        /* 2: security cameras blink on in the corners, red LIVE dot */
        if (t == 100) {
            strcpy(ui_text, "LIVE");
            ui_bg_text(15, 1, 0x0D);
        }
        if (t >= 100 && t < 190) {
            uint8_t on = (uint8_t)((t >> 4) & 1);
            spr(0, 12, 20, on ? SPR_CAM : 0, SPAL_CAR_B);
            spr(1, 156, 20, on ? SPR_CAM : 0, SPAL_CAR_B | S_FLIPX);
            spr(2, 12, 148, on ? SPR_CAM : 0, SPAL_CAR_B);
            spr(3, 156, 148, on ? SPR_CAM : 0, SPAL_CAR_B | S_FLIPX);
            spr(4, 124, 25, (t & 16) ? SPR_DOT : 0, SPAL_CAR_A);
            for (i = 0; i < 4; i++) {
                if (!on) shadow_OAM[i].y = 0;
            }
            if (!(t & 16)) shadow_OAM[4].y = 0;
        }
        /* 3: the card */
        if (t == 190) {
            memset(shadow_OAM, 0, 160);
            set_bkg_palette(6, 1, card_blue);
            ui_bg_clear(ATTR_NEON);
            say_line(7, "NOBODY KNOWS", ATTR_NEON);
            say_line(8, "WHO'S WATCHING", ATTR_NEON);
            say_line(10, "PRODUCTIONS", ATTR_NEON);
        }
    }
    screen_off();
}

/* ---------------------------------------------------------------- shared menus */
static void slot_line(char *out, uint8_t n) {
    slot_info_t info;
    out[0] = (char)('1' + n);
    out[1] = ' ';
    if (!sv_peek(n, &info)) {
        strcpy(out + 2, "- empty -");
        return;
    }
    strcpy(out + 2, chapter_name[info.chapter < 14 ? info.chapter : 0]);
    n = (uint8_t)strlen(out);
    out[n++] = ' ';
    if (info.hours > 9) out[n++] = (char)('0' + info.hours / 10);
    out[n++] = (char)('0' + info.hours % 10);
    out[n++] = ':';
    out[n++] = (char)('0' + info.minutes / 10);
    out[n++] = (char)('0' + info.minutes % 10);
    out[n] = 0;
}

/* returns 0-2, or 255 if cancelled */
static uint8_t pick_slot(const char *title) {
    uint8_t i;
    char line[20];
    strcpy(ui_name, title);
    ui_text[0] = 0;
    for (i = 0; i < 3; i++) {
        slot_line(line, i);
        strcat(ui_text, line);
        if (i < 2) strcat(ui_text, "\n");
    }
    return ui_menu();
}

static uint8_t confirm(const char *title) {
    strcpy(ui_name, title);
    strcpy(ui_text, "No\nYes");
    return (uint8_t)(ui_menu() == 1);
}

void options_menu(void) BANKED {
    static const char *const speed[4] = {"SLOW", "NORMAL", "FAST", "INSTANT"};
    uint8_t c = 0, s;
    for (;;) {
        strcpy(ui_name, "OPTIONS");
        strcpy(ui_text, "Text ");
        strcat(ui_text, speed[settings.text_speed & 3]);
        strcat(ui_text, settings.music ? "\nMusic ON" : "\nMusic OFF");
        strcat(ui_text, settings.sfx ? "\nSound ON" : "\nSound OFF");
        strcat(ui_text, "\nErase a session\nDone");
        c = ui_menu();
        if (c == 0) settings.text_speed = (uint8_t)((settings.text_speed + 1) & 3);
        else if (c == 1) settings.music ^= 1;
        else if (c == 2) settings.sfx ^= 1;
        else if (c == 3) {
            s = pick_slot("ERASE WHICH?");
            if (s < 3 && confirm("ERASE IT?")) sv_erase(s);
        } else break;
        sv_settings_store();
    }
    sv_settings_store();
}

/* ---------------------------------------------------------------- title screen + main menu */
static const char title_a[] = "CONVENIENCE STORE";
static const char title_b[] = "THE SHOW NEVER ENDS";

static void draw_title(uint8_t which, uint8_t glitch) {
    const char *src = which ? title_b : title_a;
    uint8_t i, n = (uint8_t)strlen(src);
    say_line(1, "                    ", ATTR_UI);
    for (i = 0; i < n; i++) {
        ui_text[i] = src[i];
        if (glitch && (rnd() % 5) == 0) ui_text[i] = (char)("#%*~/^&?"[rnd() & 7]);
    }
    ui_text[n] = 0;
    ui_bg_text(255, 1, ATTR_UI);
}

static uint8_t rain_x[12], rain_y[12];

static void title_screen(void) {
    uint8_t i;
    screen_off();
    far_load_ui();
    far_title_load();
    ui_load();
    SPRITES_8x16;
    draw_title(0, 0);
    for (i = 0; i < 12; i++) {
        rain_x[i] = rnd();
        rain_y[i] = (uint8_t)(rnd() % 150);
    }
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

static void title_animate(uint16_t t) {
    uint8_t i, x;
    /* rain */
    for (i = 0; i < 12; i++) {
        rain_y[i] = (uint8_t)(rain_y[i] + 3);
        rain_x[i]--;
        if (rain_y[i] > 152) {
            rain_y[i] = 8;
            rain_x[i] = (uint8_t)(rnd() % 176);
        }
        spr(i, rain_x[i], rain_y[i], SPR_RAIN, SPAL_CAR_B);
    }
    /* a car passes every few seconds */
    {
        uint16_t c = (uint16_t)((t * 2) & 0x1FF);
        x = (c > 0 && c < 200) ? (uint8_t)c : 0;
    }
    if (x) {
        spr(12, x, 150, SPR_CAR_R0, SPAL_CAR_B);
        spr(13, (uint8_t)(x + 8), 150, SPR_CAR_R0 + 2, SPAL_CAR_B);
        spr(14, (uint8_t)(x + 16), 150, SPR_CAR_R1, SPAL_CAR_B);
        spr(15, (uint8_t)(x + 24), 150, SPR_CAR_R1 + 2, SPAL_CAR_B);
    } else {
        for (i = 12; i < 16; i++) shadow_OAM[i].y = 0;
    }
    /* the title flips to the glitched second title every 8 seconds */
    if ((t % 480) == 0) draw_title((uint8_t)((t / 480) & 1), 0);
    else if (t > 480 && (t % 480) < 18 && (t & 3) == 0) draw_title((uint8_t)((t / 480) & 1), 1);
    else if ((t % 480) == 18) draw_title((uint8_t)((t / 480) & 1), 0);
    if ((t & 31) == 0) say_line(15, (t & 32) ? "PRESS START" : "           ", ATTR_UI);
}

static uint8_t any_session(void) {
    slot_info_t info;
    uint8_t i;
    for (i = 0; i < 3; i++) {
        if (sv_peek(i, &info)) return 1;
    }
    return 0;
}

static uint8_t start_section(void) {
    return world_active ? SECTION_WORLD : SECTION_TOWN;
}

static uint8_t main_menu(void) {
    uint8_t has = any_session(), c, s;
    slot_info_t info;
    for (;;) {
        strcpy(ui_name, "SESSION");
        strcpy(ui_text, has ? "Continue\nNew session\nLoad session\nOptions" : "New session\nOptions");
        c = ui_menu();
        if (c == 255) return 255;
        if (!has) c = c == 0 ? 1 : 3;
        if (c == 0) {
            s = settings.last_slot;
            if (s > 2 || !sv_peek(s, &info)) {
                for (s = 0; s < 3 && !sv_peek(s, &info); s++) {
                }
            }
            if (s < 3 && sv_load(s)) return start_section();
        } else if (c == 1) {
            s = pick_slot("NEW SESSION");
            if (s > 2) continue;
            if (sv_peek(s, &info) && !confirm("OVERWRITE?")) continue;
            sv_new_game(s);
            sv_save(s);
            sv_settings_store();
            return SECTION_TOWN;
        } else if (c == 2) {
            s = pick_slot("LOAD SESSION");
            if (s < 3 && sv_load(s)) {
                sv_settings_store();
                return start_section();
            }
        } else if (c == 3) {
            options_menu();
        }
    }
}

uint8_t title_run(void) BANKED {
    sound_song(SONG_TITLE);
    uint16_t t = 0;
    uint8_t p, s;
    sv_init();
    title_screen();
    last = joypad();
    for (;;) {
        wait_vbl_done();
        title_animate(t);
        sound_music((uint8_t)t);
        t++;
        p = edge();
        if (p & (J_START | J_A)) {
            sound_chime();
            say_line(15, "           ", ATTR_UI);
            s = main_menu();
            if (s != 255) break;
            last = joypad();
        }
    }
    screen_off();
    SPRITES_8x8;
    return s;
}
