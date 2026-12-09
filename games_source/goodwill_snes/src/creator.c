/* Super Moonlight Holler - make your farmer: name, girl or boy, hair style and colour, skin, shirt, pants/skirt */
#include <snes.h>
#include <string.h>
#include "game.h"

#define ROWS 8
/* font index + 1 of a letter: a-z are 1-26, A-Z 27-52 (font index 0 is the space) */
#define LOWER(c) ((c) - 'a' + 2)
#define UPPER(c) ((c) - 'A' + 28)

extern u16 ui_busy;

static void set_name(u16 p, const char *s) {
    u16 k;
    for (k = 0; s[k] && k < 8; k++) {
        char c = s[k];
        pl[p].name[k] = (c >= 'a') ? LOWER(c) : UPPER(c);
    }
    pl[p].name[k] = 0;
}

static void put(u16 x, u16 y, u16 tile, u16 pal) {
    bg3map[y * 32 + x] = tile | (pal << 10) | 0x2000;
}

static void show_preview(u16 p) {
    act_on[p] = 1;
    act_x[p] = cam_x + 232;
    act_y[p] = cam_y + 120;
    pl[p].face = D_DOWN;
    pl[p].step = (frame_count >> 5) & 1;
    pl[p].anim = frame_count;
    player_palette(p);
    player_frame_gfx(p);
}

/* on-screen keyboard: 10 letters a row, then DEL and OK.  pad = which controller types */
void keyboard_name(u16 p, u8 *name, u16 title) {
    static const char keys[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    u16 sel = 0, n, i, len, prev = name == pl[p].name;
    ui_busy = 1;
    for (len = 0; name[len]; len++) {
    }
    n = 52 + 2;
    while (1) {
        memset(bg3map, 0, 2048);
        ui_box(1, 2, 24, 18);
        ui_text_at(3, 3, title, 0);
        ui_put_str(8, 5, name, 0);
        for (i = 0; i < 52; i++) {
            u16 x = 3 + (i % 10) * 2, y = 7 + (i / 10) * 2;
            char c = keys[i];
            put(x - 1, y, i == sel ? UI_ARROW : UI_PAPER, 0);
            put(x, y, GLYPH0 + ((c >= 'a') ? LOWER(c) : UPPER(c)) - 1, 0);
        }
        put(14, 17, sel == 52 ? UI_ARROW : UI_PAPER, 0);
        ui_text_at(15, 17, W_BACK, 0);
        put(19, 17, sel == 53 ? UI_ARROW : UI_PAPER, 0);
        ui_text_at(20, 17, W_DONE, 0);
        bg3_dirty = 1;
        do {
            if (prev) show_preview(p);
            wait_frame();
        } while (!(pad_hit[p] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_A | KEY_B | KEY_START)));
        if ((pad_hit[p] & KEY_LEFT) && sel) sel--;
        if ((pad_hit[p] & KEY_RIGHT) && sel + 1 < n) sel++;
        if ((pad_hit[p] & KEY_UP) && sel >= 10) sel -= 10;
        if ((pad_hit[p] & KEY_DOWN)) sel = sel + 10 < n ? sel + 10 : (sel < 52 ? 52 : sel);
        if ((pad_hit[p] & KEY_B) && len) name[--len] = 0;
        if (pad_hit[p] & KEY_START) sel = 53;
        if (pad_hit[p] & (KEY_A | KEY_START)) {
            if (sel == 52) {
                if (len) name[--len] = 0;
            } else if (sel == 53) {
                if (len) break;
            } else if (len < 8) {
                char c = keys[sel];
                name[len++] = (c >= 'a') ? LOWER(c) : UPPER(c);
                name[len] = 0;
            }
        }
    }
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    if (!prev) ui_busy = 0;
}

void creator(u16 p) {
    u16 row = 0, i, k;
    static const u16 label[ROWS] = {W_NAME, W_GIRL, W_HAIR, W_HAIR_COLOR, W_SKIN, W_SHIRT, W_BOTTOM, W_DONE};
    player_t *q = &pl[p];
    ui_busy = 1;
    u16 fresh = !q->name[0];
    /* sensible starting looks; no name: every farmer types their own */
    if (fresh) {
        if (p == 0) {
            q->girl = 1; q->style = 2; q->skirt = 0; q->hair = 0; q->skin = 0; q->shirt = 0;
        } else {
            q->girl = 0; q->style = 0; q->skirt = 0; q->hair = 1; q->skin = 1; q->shirt = 1;
        }
    }
    act_slot[p] = p * 2;
    act_attr[p] = 0x20 | (p << 1);
    act_solid[p] = 0;
    if (fresh) keyboard_name(p, pl[p].name, W_TYPE_A_NAME);    /* the name comes first */
    while (1) {
        memset(bg3map, 0, 2048);
        ui_box(1, 2, 25, ROWS * 2 + 4);
        ui_text_at(3, 3, p ? W_PLAYER_2__MAKE_YOURS : W_MAKE_YOUR_CHARACTER, 0);
        for (i = 0; i < ROWS; i++) {
            u16 y = 5 + i * 2;
            put(2, y, i == row ? UI_ARROW : UI_PAPER, 0);
            if (i == 1) {
                ui_text_at(3, y, q->girl ? W_GIRL : W_BOY, 0);
                continue;
            }
            ui_text_at(3, y, label[i], 0);
            switch (i) {
            case 0: ui_put_name(15, y, p, 0); break;
            case 2: ui_text_at(15, y, W_SHORT + q->style, 0); break;
            case 3: ui_num_at(15, y, q->hair + 1, 1, 0); break;
            case 4: ui_num_at(15, y, q->skin + 1, 1, 0); break;
            case 5: ui_num_at(15, y, q->shirt + 1, 1, 0); break;
            case 6: ui_text_at(15, y, q->skirt ? W_SKIRT : W_PANTS, 0); break;
            }
            if (i >= 2 && i <= 6) {
                put(14, y, UI_ARROW, 0);    /* left/right changes it */
            }
        }
        bg3_dirty = 1;
        do {
            show_preview(p);
            wait_frame();
        } while (!(pad_hit[p] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_A | KEY_START)));
        if (pad_hit[p] & KEY_UP) row = row ? row - 1 : ROWS - 1;
        if (pad_hit[p] & KEY_DOWN) row = row + 1 < ROWS ? row + 1 : 0;
        k = 0;
        if (pad_hit[p] & KEY_RIGHT) k = 1;
        if (pad_hit[p] & KEY_LEFT) k = 2;
        if (k) {
            switch (row) {
            case 1:
                q->girl ^= 1;
                /* a new look to go with it (any style can still be picked) */
                q->style = q->girl ? 2 : 0;
                break;
            case 2: q->style = k == 1 ? (q->style + 1) % FARMER_STYLES : (q->style + FARMER_STYLES - 1) % FARMER_STYLES; break;
            case 3: q->hair = k == 1 ? (q->hair + 1) % N_HAIR : (q->hair + N_HAIR - 1) % N_HAIR; break;
            case 4: q->skin = k == 1 ? (q->skin + 1) % N_SKIN : (q->skin + N_SKIN - 1) % N_SKIN; break;
            case 5: q->shirt = k == 1 ? (q->shirt + 1) % N_SHIRT : (q->shirt + N_SHIRT - 1) % N_SHIRT; break;
            case 6: q->skirt ^= 1; break;
            }
        }
        if (pad_hit[p] & KEY_A) {
            if (row == 0) keyboard_name(p, pl[p].name, W_TYPE_A_NAME);
            else if (row == ROWS - 1) k = 9;
        }
        if (pad_hit[p] & KEY_START) k = 9;
        if (k == 9) {
            if (q->name[0]) break;
            keyboard_name(p, pl[p].name, W_TYPE_A_NAME);     /* can't leave without a name */
        }
    }
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    act_on[p] = 0;
    act_solid[p] = 1;
    ui_busy = 0;
}
