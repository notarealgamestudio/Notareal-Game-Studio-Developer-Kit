/* World UI on the window layer: one-row HUD at the bottom, dialogue box, simple menus. */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/life.h"
#include "shared/sound.h"

#define WATTR 0x0F           /* VRAM bank 1, palette 7 */
#define HUD_Y 136
#define BOX_Y 104

char ui_name[16];
char ui_text[320];
static uint8_t row[20];
static uint8_t msg_clock;
static char msg[16];

static const char extras[] = "!?':/$\"&()+%#*@~>^[]";

static uint8_t glyph(char c) {
    uint8_t i;
    if (c >= 'a' && c <= 'z') return (uint8_t)(1 + c - 'a');
    if (c >= 'A' && c <= 'Z') return (uint8_t)(27 + c - 'A');
    if (c >= '0' && c <= '9') return (uint8_t)(53 + c - '0');
    if (c == ',') return 63;
    if (c == '.') return 64;
    if (c == '-') return 65;
    for (i = 0; extras[i]; i++) {
        if (extras[i] == c) return (uint8_t)(66 + i);
    }
    return 0;
}

static void attr_rows(uint8_t first, uint8_t count) {
    uint8_t i;
    memset(row, WATTR, 20);
    VBK_REG = 1;
    for (i = 0; i < count; i++) set_win_tiles(0, (uint8_t)(first + i), 20, 1, row);
    VBK_REG = 0;
}

static void put_text(uint8_t x, uint8_t y, const char *s, uint8_t width) {
    uint8_t i;
    for (i = 0; i < width; i++) {
        row[i] = *s ? glyph(*s++) : 0;
    }
    set_win_tiles(x, y, width, 1, row);
}

static void put_number(uint8_t x, uint8_t y, uint16_t v, uint8_t digits) {
    uint8_t i = digits;
    while (i) {
        i--;
        row[i] = (uint8_t)(53 + v % 10);
        v /= 10;
    }
    set_win_tiles(x, y, digits, 1, row);
}

static void put_bar(uint8_t x, uint8_t y, uint8_t value, uint8_t max) {
    /* two bar tiles = 16 steps */
    uint8_t steps = (uint8_t)(((uint16_t)value * 16 + max - 1) / max);
    row[0] = (uint8_t)(UI_BAR0 + (steps >= 8 ? 8 : steps));
    row[1] = (uint8_t)(UI_BAR0 + (steps > 8 ? steps - 8 : 0));
    set_win_tiles(x, y, 2, 1, row);
}

void ui_load(void) BANKED {
    attr_rows(0, 18);
    memset(row, 0, 20);
    msg_clock = 0;
}

/* $ cash, F food, E energy, R reality bars; a message temporarily covers the bars */
void ui_hud(void) BANKED {
    move_win(7, HUD_Y);
    row[0] = glyph('$');
    set_win_tiles(0, 0, 1, 1, row);
    put_number(1, 0, life.money, 3);
    if (msg_clock) {
        put_text(5, 0, msg, 15);
    } else {
        put_text(4, 0, " F", 2);
        put_bar(6, 0, life.hunger, LIFE_MAX);
        put_text(8, 0, " E", 2);
        put_bar(10, 0, life.energy, LIFE_MAX);
        put_text(12, 0, " R", 2);
        put_bar(14, 0, gs.reality, 99);
        put_text(16, 0, "    ", 4);
        if (gs.probation) put_text(16, 0, "P", 1);
        if (gs.watched) {
            /* Watched stars */
            row[0] = glyph('*');
            row[1] = (uint8_t)(53 + gs.watched);
            set_win_tiles(17, 0, 2, 1, row);
        }
    }
    SHOW_WIN;
}

void ui_hud_msg(void) BANKED {
    uint8_t i;
    for (i = 0; i < 15 && ui_text[i]; i++) msg[i] = ui_text[i];
    msg[i] = 0;
    msg_clock = 150;
    ui_hud();
}

void ui_hud_tick(void) BANKED {
    if (msg_clock && --msg_clock == 0) ui_hud();
}

static uint8_t pressed(uint8_t *last) {
    uint8_t k = joypad();
    uint8_t p = (uint8_t)(k & ~*last);
    *last = k;
    return p;
}

static void frame_box(uint8_t rows) {
    uint8_t i;
    row[0] = UI_TL;
    for (i = 1; i < 19; i++) row[i] = UI_T;
    row[19] = UI_TR;
    set_win_tiles(0, 0, 20, 1, row);
    for (i = 1; i <= rows; i++) {
        memset(row, 0, 20);
        row[0] = UI_L;
        row[19] = UI_R;
        set_win_tiles(0, i, 20, 1, row);
    }
    row[0] = UI_BL;
    for (i = 1; i < 19; i++) row[i] = UI_B;
    row[19] = UI_BR;
    set_win_tiles(0, (uint8_t)(rows + 1), 20, 1, row);
}

/* word-wrap ui_text into pages of three 18-column lines and show them one page at a time */
void ui_dialog(void) BANKED {
    static char line[3][19];
    const char *p = ui_text;
    uint8_t last = 0xFF;
    uint8_t n, col, i, len, blink;
    move_win(7, BOX_Y);
    SHOW_WIN;
    while (*p) {
        frame_box(3);
        if (ui_name[0]) put_text(2, 0, ui_name, (uint8_t)strlen(ui_name));
        memset(line, 0, sizeof(line));
        for (n = 0; n < 3 && *p; n++) {
            col = 0;
            while (*p == ' ') p++;
            while (*p && *p != '\n') {
                len = 0;
                while (p[len] && p[len] != ' ' && p[len] != '\n') len++;
                if (col + len > 18) {
                    if (col == 0) len = 18;
                    else break;
                }
                for (i = 0; i < len; i++) line[n][col++] = *p++;
                if (*p == ' ' && col < 18) line[n][col++] = *p++;
                else if (*p == ' ') p++;
            }
            if (*p == '\n') p++;
        }
        /* typewriter reveal at the Options text speed; A or B shows the rest of the page at once */
        if (settings.text_speed >= 3) {
            for (n = 0; n < 3; n++) put_text(1, (uint8_t)(1 + n), line[n], 18);
        } else {
            uint8_t delay = settings.text_speed == 0 ? 4 : settings.text_speed == 1 ? 2 : 1;
            uint8_t skip = 0, d;
            for (n = 0; n < 3; n++) {
                for (col = 0; col < 18 && line[n][col]; col++) {
                    row[0] = glyph(line[n][col]);
                    set_win_tiles((uint8_t)(1 + col), (uint8_t)(1 + n), 1, 1, row);
                    if (skip || line[n][col] == ' ') continue;
                    for (d = 0; d < delay; d++) {
                        wait_vbl_done();
                        if (pressed(&last) & (J_A | J_B)) skip = 1;
                    }
                }
            }
            for (n = 0; n < 3; n++) put_text(1, (uint8_t)(1 + n), line[n], 18);
        }
        blink = 0;
        for (;;) {
            wait_vbl_done();
            sound_music(blink);
            blink++;
            row[0] = (blink & 16) ? glyph('>') : UI_B;
            set_win_tiles(18, 4, 1, 1, row);
            if (pressed(&last) & (J_A | J_B)) break;
        }
        sound_effect();
    }
    move_win(7, HUD_Y);
    frame_box(0);
    memset(row, 0, 20);
    set_win_tiles(0, 0, 20, 1, row);
    ui_hud();
}

/* ui_name is the title, ui_text holds up to 7 items separated by '\n' */
uint8_t ui_menu(void) BANKED {
    const char *item[7];
    uint8_t count = 0, sel = 0, i, last = 0xFF, p;
    char *s = ui_text;
    item[count++] = s;
    while (*s && count < 7) {
        if (*s == '\n') {
            *s = 0;
            item[count++] = s + 1;
        }
        s++;
    }
    move_win(7, (uint8_t)(144 - (count + 2) * 8));
    SHOW_WIN;
    frame_box(count);
    put_text(2, 0, ui_name, (uint8_t)strlen(ui_name));
    for (i = 0; i < count; i++) put_text(3, (uint8_t)(1 + i), item[i], 16);
    for (;;) {
        for (i = 0; i < count; i++) {
            row[0] = i == sel ? glyph('>') : 0;
            set_win_tiles(2, (uint8_t)(1 + i), 1, 1, row);
        }
        wait_vbl_done();
        p = pressed(&last);
        if (p & J_UP) sel = sel ? sel - 1 : count - 1;
        if (p & J_DOWN) sel = (uint8_t)(sel + 1 == count ? 0 : sel + 1);
        if (p & (J_A | J_START)) {
            sound_chime();
            break;
        }
        if (p & J_B) {
            sel = 255;
            break;
        }
    }
    frame_box(0);
    for (i = 0; i <= count + 1; i++) {
        memset(row, 0, 20);
        set_win_tiles(0, i, 20, 1, row);
    }
    move_win(7, HUD_Y);
    ui_hud();
    return sel;
}

void ui_fade(uint8_t in) BANKED {
    (void)in;
}

/* full-screen menus draw on the BG with the UI font in VRAM1 */
void ui_bg_text(uint8_t x, uint8_t y, uint8_t attr) BANKED {
    uint8_t n = (uint8_t)strlen(ui_text), i;
    if (n > 20) n = 20;
    if (n == 0) return;
    if (x == 255) x = (uint8_t)((20 - n) / 2);
    memset(row, attr, 20);
    VBK_REG = 1;
    set_bkg_tiles(x, y, n, 1, row);
    VBK_REG = 0;
    for (i = 0; i < n; i++) row[i] = glyph(ui_text[i]);
    set_bkg_tiles(x, y, n, 1, row);
}

void ui_bg_clear(uint8_t attr) BANKED {
    uint8_t y;
    memset(row, attr, 20);
    VBK_REG = 1;
    for (y = 0; y < 18; y++) set_bkg_tiles(0, y, 20, 1, row);
    VBK_REG = 0;
    memset(row, 0, 20);
    for (y = 0; y < 18; y++) set_bkg_tiles(0, y, 20, 1, row);
}

/* text on the window layer (arcade score bars): ui_text at (x, y), up to 20 columns, UI font */
void ui_win_text(uint8_t x, uint8_t y) BANKED {
    uint8_t n = (uint8_t)strlen(ui_text), i;
    if (n > 20) n = 20;
    if (!n) return;
    memset(row, WATTR, 20);
    VBK_REG = 1;
    set_win_tiles(x, y, n, 1, row);
    VBK_REG = 0;
    for (i = 0; i < n; i++) row[i] = glyph(ui_text[i]);
    set_win_tiles(x, y, n, 1, row);
}
