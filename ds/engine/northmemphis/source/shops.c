// Memphis Sigil: North Memphis - the enterable shops (MS-20/MS-21).
// Every shop door on the block opens a real interior that does a job:
//   kind 0  CORNER STORE / MARKET counter: sells plain and cursed dubs at the district price, hot plate ($8, HP full)
//   kind 1  RECORD SHOP / TAPE ROOM: sells dubs and the five studio gear upgrades (MIC, 4-TRACK, DRUM BOX, DUPLICATOR, CAR)
// A: pick / buy, UP/DOWN: move, B: leave. Touch works on every row. No lore text, no talk menus.
#include "icw.h"
#include "econ.h"
#include <stdio.h>
#include <string.h>
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include "../../../shared/mailbox.h"

static void pbox(u16 *fb, int x, int y, int w, int h, u16 fill, u16 edge)
{
    fill_rect(fb, x, y, x + w, y + h, fill);
    fill_rect(fb, x, y, x + w, y + 1, edge); fill_rect(fb, x, y + h - 1, x + w, y + h, edge);
    fill_rect(fb, x, y, x + 1, y + h, edge); fill_rect(fb, x + w - 1, y, x + w, y + h, edge);
}

int shop_open_kind = -1;   /* probe hook: the shop interior that is open (0 or 1), -1 when you are on the street */

void shop_run(u16 *sub, int kind, const char *name)
{
    shop_open_kind = kind;
    u16 *fb = ui_back;
    int sel = 0, msg_t = 0, leave = 0;
    char msg[48] = "";
    int nopt = kind == 0 ? 4 : 8;      /* kind 0: 2 sell + hot plate + leave; kind 1: 2 sell + 5 gear + leave */
    int dist = street_district(); if (dist < 0 || dist >= EC_DIST) dist = 0;
    const char *title = (name && name[0]) ? name : (kind == 0 ? "CORNER STORE" : "RECORD SHOP");
    int prev_touch = 0;

    while (!leave) {
        frame++; input_scan();
        u32 kd = keys_down();
        Mailbox *mb = MAILBOX;
        int pen = (mb->magic == MB_MAGIC_ARM7) && (mb->keyxy & KEY_TOUCH) ? 1 : 0;
        int tx = mb->px, ty = mb->py;
        if (tx < 0 || tx > 255 || ty < 0 || ty > 191) pen = 0;
        if (!pen && (kd & KEY_TOUCH)) { touchPosition tp; touch_get(&tp); tx = tp.px; ty = tp.py; pen = 1; }
        int tdown = pen && !prev_touch; prev_touch = pen;

        if (kd & KEY_B) leave = 1;
        if (kd & KEY_UP) { sel = (sel + nopt - 1) % nopt; sfx(SFX_UI); }
        if (kd & KEY_DOWN) { sel = (sel + 1) % nopt; sfx(SFX_UI); }

        /* menu rows sit in the bottom panel under the money/stock line: 8 rows from y=116, 9 px apart */
        int row_y = 116, row_h = 9;
        int act = 0;
        if (tdown && ty >= row_y && ty < row_y + nopt * row_h) {
            int r = (ty - row_y) / row_h;
            if (r >= 0 && r < nopt) { sel = r; act = 1; sfx(SFX_UI); }
        }
        if (kd & KEY_A) act = 1;

        if (act) {
            if (sel == 0 || sel == 1) {
                int cursed = (sel == 0);
                int val = 0;
                int cash = econ_sell_kind(dist, cursed, &val);
                if (cash < 0) {
                    snprintf(msg, sizeof msg, "NO %s DUBS", cursed ? "CURSED" : "PLAIN");
                    sfx(SFX_BELL);
                } else {
                    money += cash;
                    if (cursed) snprintf(msg, sizeof msg, "CURSED DUB SOLD $%d  HEAT %d", cash, ec_heat);
                    else snprintf(msg, sizeof msg, "PLAIN DUB SOLD $%d", cash);
                    sfx(SFX_COIN);
                    game_save();
                }
            } else if (kind == 0 && sel == 2) {
                if (money < 8) { snprintf(msg, sizeof msg, "A HOT PLATE COSTS $8"); sfx(SFX_BELL); }
                else { money -= 8; street_heal(); snprintf(msg, sizeof msg, "HOT PLATE. HP FULL."); sfx(SFX_COIN); game_save(); }
            } else if (kind == 1 && sel >= 2 && sel <= 6) {
                int g = sel - 2;
                if (econ_has(g)) { snprintf(msg, sizeof msg, "%s ALREADY OWNED", econ_gear_name(g)); sfx(SFX_BELL); }
                else if (econ_buy(g, &money)) { snprintf(msg, sizeof msg, "BOUGHT %s", econ_gear_name(g)); sfx(SFX_COIN); game_save(); }
                else { snprintf(msg, sizeof msg, "%s COSTS $%d", econ_gear_name(g), econ_gear_cost(g)); sfx(SFX_BELL); }
            } else leave = 1;
            msg_t = 150;
        }
        if (msg_t > 0) msg_t--;

        /* ---- draw the room ---- */
        for (int y = 0; y < 104; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(5 + (y > 60 ? 2 : 0) + y / 40, 4 + y / 70, 7 + y / 50));
        fill_rect(fb, 0, 100, 256, 104, RGB15(20, 15, 6));
        fill_rect(fb, 0, 100, 256, 102, RGB15(8, 6, 3));
        /* night window with a street lamp */
        pbox(fb, 14, 14, 72, 42, RGB15(2, 3, 8), RGB15(26, 22, 10));
        fill_rect(fb, 17, 17, 83, 53, RGB15(3, 4, 12));
        fill_rect(fb, 68, 26, 71, 52, RGB15(30, 22, 8)); fill_rect(fb, 64, 24, 76, 27, RGB15(31, 26, 10));
        for (int i = 0; i < 5; i++) fill_rect(fb, 20 + i * 12, 34 + (i % 2) * 5, 30 + i * 12, 51, RGB15(6, 6, 12));
        /* sign */
        pbox(fb, 96, 10, 146, 20, RGB15(16, 8, 6), RGB15(29, 23, 7));
        draw_text_fit(fb, font_big_bin, 169, 14, title, RGB15(31, 26, 8), 138);
        /* shelves of tapes or goods */
        for (int s = 0; s < 2; s++) {
            int sy = 38 + s * 24;
            fill_rect(fb, 98, sy + 14, 248, sy + 17, RGB15(24, 18, 8));
            for (int i = 0; i < 14; i++) {
                int tx2 = 102 + i * 10;
                u16 col = (u16)(RGB15((i * 7 + s * 3) % 20 + 6, (i * 5 + s * 9) % 16 + 4, (i * 3 + s * 5) % 18 + 6));
                fill_rect(fb, tx2, sy, tx2 + 7, sy + 13, col);
                fill_rect(fb, tx2 + 1, sy + 3, tx2 + 6, sy + 5, RGB15(28, 24, 14));
            }
        }
        /* counter and clerk */
        fill_rect(fb, 0, 74, 256, 100, RGB15(22, 14, 8));
        fill_rect(fb, 0, 74, 256, 77, RGB15(34, 22, 10));
        fill_rect(fb, 8, 78, 14, 98, RGB15(14, 9, 5)); fill_rect(fb, 120, 78, 126, 98, RGB15(14, 9, 5)); fill_rect(fb, 238, 78, 244, 98, RGB15(14, 9, 5));
        fill_rect(fb, 176, 56, 214, 76, RGB15(20, 16, 24));               /* clerk shoulders */
        fill_rect(fb, 186, 42, 204, 60, RGB15(46, 30, 20));               /* head */
        fill_rect(fb, 184, 40, 206, 44, RGB15(8, 6, 6));                  /* cap */
        fill_rect(fb, 190, 50, 193, 53, RGB15(6, 4, 4)); fill_rect(fb, 197, 50, 200, 53, RGB15(6, 4, 4));
        fill_rect(fb, 150, 68, 170, 80, RGB15(30, 26, 20));               /* register */
        fill_rect(fb, 152, 70, 168, 74, RGB15(10, 22, 12));
        if (kind == 1) { pbox(fb, 22, 66, 44, 22, RGB15(18, 18, 22), RGB15(30, 26, 10)); fill_rect(fb, 28, 70, 40, 82, RGB15(40, 10, 12)); fill_rect(fb, 46, 70, 58, 82, RGB15(40, 10, 12)); }

        /* ---- header + menu panel ---- */
        pbox(fb, 0, 102, 256, 90, RGB15(2, 2, 5), RGB15(29, 23, 7));
        char b[64];
        snprintf(b, sizeof b, "$%d", money); draw_text(fb, font_ui_bin, 6, 106, b, RGB15(31, 26, 8));
        if (msg_t > 0) draw_text_fit(fb, font_ui_bin, 150, 106, msg, RGB15(31, 26, 8), 198);
        else {
            snprintf(b, sizeof b, "PLAIN %d  CURSED %d  HEAT %d  FEAR %d", ec_plain, ec_cursed, ec_heat, ec_fear[dist]);
            draw_text_fit(fb, font_ui_bin, 150, 106, b, RGB15(22, 23, 28), 198);
        }

        for (int i = 0; i < nopt; i++) {
            int y = row_y + i * row_h;
            char row[56];
            int col = i == sel ? RGB15(31, 28, 12) : RGB15(24, 25, 31);
            if (i == 0) {
                int price = ec_cursed > 0 ? econ_price(dist, 1, ec_cstack[ec_cursed - 1]) : 0;
                snprintf(row, sizeof row, "SELL CURSED DUB  $%d", price);
            } else if (i == 1) {
                snprintf(row, sizeof row, "SELL PLAIN DUB   $%d", econ_price(dist, 0, 0));
            } else if (kind == 0 && i == 2) {
                snprintf(row, sizeof row, "HOT PLATE  $8  (HP FULL)");
            } else if (kind == 1 && i >= 2 && i <= 6) {
                int g = i - 2;
                if (econ_has(g)) snprintf(row, sizeof row, "%-10s OWNED", econ_gear_name(g));
                else snprintf(row, sizeof row, "%-10s $%d", econ_gear_name(g), econ_gear_cost(g));
            } else snprintf(row, sizeof row, "LEAVE");
            if (i == sel) fill_rect(fb, 4, y, 252, y + row_h - 1, RGB15(22, 17, 5));
            snprintf(b, sizeof b, "%c %s", i == sel ? '>' : ' ', row);
            draw_text_fit(fb, font_ui_bin, 128, y + 4, b, col, 244);
        }

        ui_flip(sub);
        swiWaitForVBlank();
    }
    shop_open_kind = -1;
}
