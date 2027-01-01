// Memphis Sigil: North Memphis - back-room illegal gambling.
//   kind 0  DICE HOUSE / street dice crate: craps-style two-dice game, $10 a roll
//   kind 1  POKER ROOM: five-card draw video poker, $10 a hand, jacks-or-better pays
// A: roll / deal / hold, LEFT-RIGHT: pick a card, X: draw, B: leave.
#include "icw.h"
#include "econ.h"
#include <stdio.h>
#include <string.h>
#include "font_ui_bin.h"
#include "font_big_bin.h"

int gamble_open_kind = -1;   /* probe hook: 0 dice, 1 poker, 2 street dice, -1 closed */

static void gbox(u16 *fb, int x, int y, int w, int h, u16 fill, u16 edge)
{
    fill_rect(fb, x, y, x + w, y + h, fill);
    fill_rect(fb, x, y, x + w, y + 1, edge); fill_rect(fb, x, y + h - 1, x + w, y + h, edge);
    fill_rect(fb, x, y, x + 1, y + h, edge); fill_rect(fb, x + w - 1, y, x + w, y + h, edge);
}

/* ---- dice ---- */
static void die_face(u16 *fb, int x, int y, int v)
{
    gbox(fb, x, y, 34, 34, RGB15(26, 24, 22), RGB15(10, 8, 6));
    static const u8 pip[7][9] = {
        { 0 },
        { 4, 16,16, 0,0,0, 0,0,0 },
        { 4, 9,9, 4,24,24, 0,0,0 },
        { 4, 8,8, 4,16,16, 4,24,24 },
        { 4, 8,8, 4,16,16, 4,24,24 },  /* 4 patched below */
        { 4, 8,8, 4,16,16, 4,24,24 },
        { 4, 8,8, 4,16,16, 4,24,24 },
    };
    int px[6], py[6], n = 0;
    if (v == 1) { px[n] = 16; py[n++] = 16; }
    else if (v == 2) { px[n]=9; py[n++]=9; px[n]=23; py[n++]=23; }
    else if (v == 3) { px[n]=8; py[n++]=8; px[n]=16; py[n++]=16; px[n]=24; py[n++]=24; }
    else if (v == 4) { px[n]=9; py[n++]=9; px[n]=25; py[n++]=9; px[n]=9; py[n++]=25; px[n]=25; py[n++]=25; }
    else if (v == 5) { px[n]=8; py[n++]=8; px[n]=24; py[n++]=8; px[n]=16; py[n++]=16; px[n]=8; py[n++]=24; px[n]=24; py[n++]=24; }
    else { px[n]=8; py[n++]=8; px[n]=24; py[n++]=8; px[n]=8; py[n++]=16; px[n]=24; py[n++]=16; px[n]=8; py[n++]=24; px[n]=24; py[n++]=24; }
    (void)pip;
    for (int i = 0; i < n; i++) fill_rect(fb, x + px[i] - 2, y + py[i] - 2, x + px[i] + 2, y + py[i] + 2, RGB15(2, 2, 3));
}

static void dice_run(u16 *sub, const char *title, int street)
{
    u16 *fb = ui_back;
    int point = 0, active = 0, d1 = 0, d2 = 0, leave = 0;
    char msg[64] = "PUT $10 DOWN. PRESS A TO ROLL.";
    int prev_money = money;
    while (!leave) {
        frame++; input_scan();
        u32 kd = keys_down();
        if (kd & KEY_B) {
            if (active == 1) { snprintf(msg, sizeof msg, "YOU WALK AWAY FROM THE POINT."); active = 0; point = 0; sfx(SFX_BELL); }
            else leave = 1;
        }
        int roll = 0;
        if ((kd & KEY_A) && !(kd & KEY_B)) {
            if (active == 0) {
                if (money < 10) { snprintf(msg, sizeof msg, "NO $10. THE TABLE LAUGHS."); sfx(SFX_BELL); }
                else { money -= 10; active = 1; roll = 1; }
            } else if (active == 1) roll = 1;
            else if (active == 2) {
                if (money < 10) { snprintf(msg, sizeof msg, "NO $10. THE TABLE LAUGHS."); sfx(SFX_BELL); }
                else { money -= 10; active = 1; point = 0; roll = 1; }
            }
        }
        if (roll) {
            d1 = rand() % 6 + 1; d2 = rand() % 6 + 1;
            int sum = d1 + d2;
            if (point == 0) {
                if (sum == 7 || sum == 11) {
                    money += 20; active = 2;
                    snprintf(msg, sizeof msg, "ROLL %d. WIN! PAID $20.", sum); sfx(SFX_COIN); game_save();
                } else if (sum == 2 || sum == 3 || sum == 12) {
                    active = 2; snprintf(msg, sizeof msg, "ROLL %d. CRAPS. YOU LOSE $10.", sum); sfx(SFX_BELL); game_save();
                } else {
                    point = sum; active = 1;
                    snprintf(msg, sizeof msg, "POINT IS %d. A: ROLL AGAIN.", sum); sfx(SFX_UI);
                }
            } else {
                if (sum == point) {
                    money += 20; active = 2; point = 0;
                    snprintf(msg, sizeof msg, "ROLL %d. POINT HIT! PAID $20.", sum); sfx(SFX_COIN); game_save();
                } else if (sum == 7) {
                    active = 2; point = 0;
                    snprintf(msg, sizeof msg, "ROLL %d. SEVEN OUT. YOU LOSE $10.", sum); sfx(SFX_BELL); game_save();
                } else {
                    snprintf(msg, sizeof msg, "ROLL %d. POINT STILL %d.", sum, point); sfx(SFX_UI);
                }
            }
        }
        (void)prev_money;
        if (frame % 2400 == 0 && active == 0) snprintf(msg, sizeof msg, "ILLEGAL GAME. PRESS A: $10 ROLL.");

        for (int y = 0; y < 104; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(4 + y / 50, 3, 5 + y / 40));
        gbox(fb, 20, 12, 216, 30, RGB15(20, 8, 8), RGB15(30, 22, 8));
        draw_text_fit(fb, font_big_bin, 128, 22, title, RGB15(31, 26, 8), 198);
        draw_text_fit(fb, font_ui_bin, 128, 46, "A: ROLL  B: LEAVE   $10 A ROLL", RGB15(24, 25, 30), 230);
        /* felt table */
        fill_rect(fb, 0, 58, 256, 100, RGB15(5, 18, 10));
        fill_rect(fb, 0, 58, 256, 60, RGB15(30, 22, 8));
        if (d1) { die_face(fb, 58, 64, d1); die_face(fb, 164, 64, d2); }
        else { gbox(fb, 58, 64, 34, 34, RGB15(3, 9, 6), RGB15(12, 24, 14)); gbox(fb, 164, 64, 34, 34, RGB15(3, 9, 6), RGB15(12, 24, 14)); }
        if (point) {
            char pb[24]; snprintf(pb, sizeof pb, "POINT %d", point);
            draw_text_fit(fb, font_ui_bin, 128, 76, pb, RGB15(31, 26, 8), 90);
        }
        /* bottom screen panel */
        gbox(fb, 0, 102, 256, 90, RGB15(2, 2, 5), RGB15(29, 23, 7));
        char b[80];
        snprintf(b, sizeof b, "CASH $%d", money);
        draw_text(fb, font_ui_bin, 8, 108, b, RGB15(31, 26, 8));
        draw_text_fit(fb, font_ui_bin, 128, 122, msg, RGB15(28, 24, 12), 244);
        if (active == 1 && point) draw_text_fit(fb, font_ui_bin, 128, 140, "POINT ROLL - HIT IT BEFORE A 7", RGB15(24, 25, 30), 230);
        else if (active == 2) draw_text_fit(fb, font_ui_bin, 128, 140, "A: NEW ROLL   B: WALK AWAY", RGB15(22, 23, 28), 220);
        else draw_text_fit(fb, font_ui_bin, 128, 140, "THE BONES ARE HOT. NO COPS BACK HERE.", RGB15(28, 18, 14), 230);
        ui_flip(sub);
        swiWaitForVBlank();
    }
}

void gamble_street_dice(u16 *sub)
{
    gamble_open_kind = 2;
    dice_run(sub, "STREET DICE", 1);
    gamble_open_kind = -1;
}

/* ---- five-card draw poker ---- */
static const char *rank_ch = "23456789TJQKA";
static const char *suit_ch = "SHDC";

static int rv(int c) { return c % 13 + 2; }
static int rs(int c) { return c / 13; }

static void card_draw(u16 *fb, int x, int y, int c, int hold, int cur, int hidden)
{
    u16 ink = (rs(c) == 1 || rs(c) == 2) ? RGB15(31, 8, 8) : RGB15(3, 3, 4);
    gbox(fb, x, y, 36, 50, hidden ? RGB15(10, 8, 16) : RGB15(30, 29, 26), cur ? RGB15(31, 26, 8) : RGB15(10, 9, 8));
    if (hold) fill_rect(fb, x + 1, y + 40, x + 35, y + 48, RGB15(8, 22, 10));
    if (hidden) { fill_rect(fb, x + 7, y + 7, x + 29, y + 43, RGB15(22, 8, 10)); return; }
    char t[3] = { rank_ch[c % 13], suit_ch[c / 13], 0 };
    /* rank top-left and big suit in the middle */
    draw_text(fb, font_ui_bin, x + 4, y + 5, t, ink);
    char big[2] = { suit_ch[c / 13], 0 };
    draw_text(fb, font_big_bin, x + 11, y + 20, big, ink);
    if (hold) draw_text(fb, font_ui_bin, x + 16, y + 40, "H", RGB15(22, 31, 16));
}

/* returns total return (0 = loss, 10 = push) */
static int poker_score(const int h[5], char *name, int n)
{
    int cnt[15] = { 0 }, seen[5], ns = 0, flush = 1;
    for (int i = 0; i < 5; i++) { cnt[rv(h[i])]++; if (rs(h[i]) != rs(h[0])) flush = 0; }
    int pairs = 0, trips = 0, quads = 0, highp = 0;
    for (int r = 2; r <= 14; r++) {
        if (cnt[r] == 4) quads++;
        else if (cnt[r] == 3) trips++;
        else if (cnt[r] == 2) { pairs++; if (r >= 11) highp = 1; }
    }
    for (int r = 14; r >= 2; r--) if (cnt[r]) seen[ns++] = r;
    int straight = ns == 5;
    if (straight) {
        for (int i = 0; i < 4; i++) if (seen[i] - seen[i + 1] != 1) straight = 0;
        if (!straight && seen[0] == 14 && seen[1] == 5) straight = 1;   /* A-2-3-4-5 */
    }
    int ret = 0;
    if (quads) { snprintf(name, n, "FOUR OF A KIND"); ret = 150; }
    else if (straight && flush) { snprintf(name, n, "STRAIGHT FLUSH"); ret = 300; }
    else if (trips && pairs) { snprintf(name, n, "FULL HOUSE"); ret = 100; }
    else if (flush) { snprintf(name, n, "FLUSH"); ret = 60; }
    else if (straight) { snprintf(name, n, "STRAIGHT"); ret = 50; }
    else if (trips) { snprintf(name, n, "THREE OF A KIND"); ret = 30; }
    else if (pairs == 2) { snprintf(name, n, "TWO PAIR"); ret = 20; }
    else if (pairs == 1 && highp) { snprintf(name, n, "JACKS OR BETTER"); ret = 10; }
    else { snprintf(name, n, "NO PAIR - BUST"); ret = 0; }
    return ret;
}

static void poker_run(u16 *sub, const char *title)
{
    u16 *fb = ui_back;
    int hand[5] = { 0 }, hold[5] = { 0 }, deck[52], cur = 0, phase = 0, leave = 0;
    char msg[64] = "A: DEAL $10", result[32] = "";
    int showed = 0;
    while (!leave) {
        frame++; input_scan();
        u32 kd = keys_down();
        if (kd & KEY_B) leave = 1;
        if (phase == 0) {
            if (kd & KEY_LEFT) { cur = (cur + 4) % 5; sfx(SFX_UI); }
            if (kd & KEY_RIGHT) { cur = (cur + 1) % 5; sfx(SFX_UI); }
            if ((kd & KEY_A) && !(kd & KEY_B)) {
                if (money < 10) { snprintf(msg, sizeof msg, "NO $10. THE DEALER TURNS AWAY."); sfx(SFX_BELL); }
                else {
                    money -= 10;
                    for (int i = 0; i < 52; i++) deck[i] = i;
                    for (int i = 51; i > 0; i--) { int j = rand() % (i + 1); int t = deck[i]; deck[i] = deck[j]; deck[j] = t; }
                    for (int i = 0; i < 5; i++) { hand[i] = deck[i]; hold[i] = 0; }
                    cur = 0; phase = 1; showed = 0; result[0] = 0;
                    snprintf(msg, sizeof msg, "LEFT/RIGHT PICK  A HOLD  X DRAW"); sfx(SFX_UI);
                }
            }
        } else if (phase == 1) {
            if (kd & KEY_LEFT) { cur = (cur + 4) % 5; sfx(SFX_UI); }
            if (kd & KEY_RIGHT) { cur = (cur + 1) % 5; sfx(SFX_UI); }
            if ((kd & KEY_A) && !(kd & KEY_B)) { hold[cur] = !hold[cur]; sfx(SFX_UI); }
            if ((kd & KEY_X) && !(kd & KEY_B)) {
                int di = 5;
                for (int i = 0; i < 5; i++) if (!hold[i]) hand[i] = deck[di++];
                int ret = poker_score(hand, result, sizeof result);
                if (ret > 0) { money += ret; sfx(SFX_COIN); }
                else sfx(SFX_BELL);
                snprintf(msg, sizeof msg, "%s  %s $%d", result, ret > 0 ? "PAID" : "LOST", ret);
                phase = 2; showed = ret;
                game_save();
            }
        } else {
            if ((kd & KEY_A) && !(kd & KEY_B)) {
                if (money < 10) { snprintf(msg, sizeof msg, "NO $10. THE DEALER TURNS AWAY."); sfx(SFX_BELL); }
                else {
                    money -= 10;
                    for (int i = 0; i < 52; i++) deck[i] = i;
                    for (int i = 51; i > 0; i--) { int j = rand() % (i + 1); int t = deck[i]; deck[i] = deck[j]; deck[j] = t; }
                    for (int i = 0; i < 5; i++) { hand[i] = deck[i]; hold[i] = 0; }
                    cur = 0; phase = 1; result[0] = 0;
                    snprintf(msg, sizeof msg, "LEFT/RIGHT PICK  A HOLD  X DRAW"); sfx(SFX_UI);
                }
            }
        }
        (void)showed;

        /* draw poker table */
        for (int y = 0; y < 104; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(6 + y / 50, 5, 9 + y / 40));
        gbox(fb, 20, 8, 216, 28, RGB15(22, 8, 10), RGB15(30, 22, 8));
        draw_text_fit(fb, font_big_bin, 128, 16, title, RGB15(31, 26, 8), 198);
        fill_rect(fb, 0, 40, 256, 100, RGB15(6, 20, 10));
        fill_rect(fb, 0, 40, 256, 42, RGB15(30, 22, 8));
        for (int i = 0; i < 5; i++) {
            int x = 13 + i * 47;
            if (phase == 0) gbox(fb, x, 46, 36, 50, RGB15(10, 16, 12), RGB15(14, 26, 16));
            else card_draw(fb, x, 46, hand[i], phase == 1 ? hold[i] : (hold[i] && phase == 2), phase == 1 && cur == i, 0);
        }
        gbox(fb, 0, 102, 256, 90, RGB15(2, 2, 5), RGB15(29, 23, 7));
        char b[96];
        snprintf(b, sizeof b, "CASH $%d", money);
        draw_text(fb, font_ui_bin, 8, 108, b, RGB15(31, 26, 8));
        draw_text_fit(fb, font_ui_bin, 128, 122, msg, RGB15(28, 24, 12), 244);
        if (phase == 1) draw_text_fit(fb, font_ui_bin, 128, 140, "JACKS OR BETTER: PAIR $10  2 PAIR $20  TRIPS $30", RGB15(22, 23, 28), 240);
        else if (phase == 2) draw_text_fit(fb, font_ui_bin, 128, 140, "A: NEW HAND $10   B: LEAVE", RGB15(22, 23, 28), 220);
        else draw_text_fit(fb, font_ui_bin, 128, 140, "BACK ROOM POKER. $10 A HAND. NO COPS.", RGB15(28, 18, 14), 230);
        draw_text_fit(fb, font_ui_bin, 128, 166, "STRAIGHT $50  FLUSH $60  FULL HOUSE $100  QUADS $150", RGB15(16, 17, 22), 240);
        ui_flip(sub);
        swiWaitForVBlank();
    }
}

void gamble_run(u16 *sub, int kind, const char *name)
{
    const char *title = (name && name[0]) ? name : (kind == 0 ? "DICE HOUSE" : "POKER ROOM");
    gamble_open_kind = kind ? 1 : 0;
    if (kind == 0) dice_run(sub, title, 0);
    else poker_run(sub, title);
    gamble_open_kind = -1;
}
