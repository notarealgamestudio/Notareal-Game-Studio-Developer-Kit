/* Last Daydream V: text boxes and menus on the window layer.
 * Text from other banks always arrives through the WRAM buffer ui_text (see lw.h), never as a pointer
 * to another bank's constants.
 *   lu_message()   shows ui_text ('|' = new line) in a box at the bottom, waits for A
 *   lu_menu(x, y)  ui_text = items separated by '\n'; returns the choice, or 255 for B
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"
#include "ldv/ldv_defs.h"
#include "ldv/ldv_ui.h"
#include "ldv/ldv_gfx.h"

static char buf[320];
static char line[21];
uint8_t lu_top;            /* window top row (tiles) while a box is open */

static void put(uint8_t x, uint8_t y, const char *s, uint8_t n) {
    uint8_t i;
    for (i = 0; i < n && s[i]; i++) line[i] = s[i];
    line[i] = 0;
    strcpy(ui_text, line);
    ui_win_text(x, y);
}

/* open the window from tile row `top` to the bottom, blank */
void lu_open(uint8_t top) BANKED {
    uint8_t y;
    lu_top = top;
    move_win(7, (uint8_t)(top * 8));
    strcpy(ui_text, "                    ");
    for (y = 0; y < (uint8_t)(18 - top); y++) ui_win_text(0, y);
    SHOW_WIN;
}

void lu_close(void) BANKED {
    HIDE_WIN;
    lg_cursor(0, 0);
}

/* ui_text at window row y (does not clear the rest of the row) */
void lu_print(uint8_t x, uint8_t y) BANKED {
    strcpy(buf, ui_text);
    put(x, y, buf, (uint8_t)(20 - x));
}

void lu_wait(void) BANKED {
    uint8_t t = 0;
    for (;;) {
        wait_vbl_done();
        arc_input();
        if (arc_press & (J_A | J_B)) break;
        if (++t > 250) t = 0;
        sound_music(t);
    }
}

void lu_pause(uint8_t frames) BANKED {
    while (frames--) {
        wait_vbl_done();
        arc_input();
        if (arc_press & J_A) break;
    }
}

/* ui_text, '|'-separated lines (up to 4 of 18), in a 6-row box at the bottom */
void lu_message(void) BANKED {
    uint8_t y = 1, i = 0, j;
    strcpy(buf, ui_text);
    lu_open(12);
    while (buf[i] && y < 6) {
        j = 0;
        while (buf[i] && buf[i] != '|' && j < 19) line[j++] = buf[i++];
        line[j] = 0;
        strcpy(ui_text, line);
        ui_win_text(1, y);
        y++;
        if (buf[i] == '|') i++;
    }
    lu_wait();
    lu_close();
}

/* same box, but no wait (for battle running commentary) */
void lu_note(void) BANKED {
    uint8_t y = 1, i = 0, j;
    strcpy(buf, ui_text);
    lu_open(12);
    while (buf[i] && y < 6) {
        j = 0;
        while (buf[i] && buf[i] != '|' && j < 19) line[j++] = buf[i++];
        line[j] = 0;
        strcpy(ui_text, line);
        ui_win_text(1, y);
        y++;
        if (buf[i] == '|') i++;
    }
}

/* menu: ui_text = items separated by '\n', drawn from window (x, y), one per row; returns choice or 255 */
uint8_t lu_menu(uint8_t x, uint8_t y) BANKED {
    uint8_t n = 0, i = 0, j, sel = 0, t = 0;
    strcpy(buf, ui_text);
    while (buf[i] && n < 12) {
        j = 0;
        while (buf[i] && buf[i] != '\n' && j < 19) line[j++] = buf[i++];
        line[j] = 0;
        strcpy(ui_text, line);
        ui_win_text((uint8_t)(x + 1), (uint8_t)(y + n));
        n++;
        if (buf[i] == '\n') i++;
    }
    if (!n) return 255;
    for (;;) {
        wait_vbl_done();
        arc_input();
        lg_cursor((uint8_t)(x * 8 - 1), (uint8_t)((lu_top + y + sel) * 8));
        if (arc_press & J_UP) sel = sel ? (uint8_t)(sel - 1) : (uint8_t)(n - 1);
        if (arc_press & J_DOWN) sel = (uint8_t)(sel + 1 < n ? sel + 1 : 0);
        if (arc_press & J_A) {
            sound_effect();
            lg_cursor(0, 0);
            return sel;
        }
        if (arc_press & J_B) {
            lg_cursor(0, 0);
            return 255;
        }
        sound_music(++t);
    }
}

/* append v as decimal to s (no padding) */
void lu_num(char *s, uint16_t v) BANKED {
    char tmp[6];
    uint8_t n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 5);
    s += strlen(s);
    while (n) *s++ = tmp[--n];
    *s = 0;
}

/* append v right-aligned in `w` columns */
void lu_numw(char *s, uint16_t v, uint8_t w) BANKED {
    char tmp[8];
    uint8_t n;
    tmp[0] = 0;
    lu_num(tmp, v);
    n = (uint8_t)strlen(tmp);
    s += strlen(s);
    while (n < w) {
        *s++ = ' ';
        w--;
    }
    strcpy(s, tmp);
}
