/* Super Moonlight Holler - fishing: cast, wait for the bite, then keep the fish inside the green bar
   (hold A to push the bar up) until the catch meter fills - the same idea as Stardew Valley's minigame */
#include <snes.h>
#include "game.h"

#define TRACK_TOP 40
#define TRACK_H 128
#define BAR_X 200

static u16 pick_fish(void) {
    u16 where = 1, t = minutes < 720 ? 1 : 2, i, n = 0;
    u8 cand[FISH_COUNT];
    if (area == AREA_FARM || area == AREA_MEADOW) where = 4;
    else if (area == AREA_MINE) where = 8;
    else if (area == AREA_BEACH) where = 16;
    else if (area == AREA_DESERT) where = 32;
    for (i = 0; i < FISH_COUNT; i++) {
        if (!(fish_season[i] & (1 << season))) continue;
        if (!(fish_where[i] & where)) continue;
        if (!(fish_time[i] & t)) continue;
        /* the moon minnow only bites on rare nights */
        if (fish_diff[i] >= 9 && (rnd() & (town.blessed ? 7 : 15))) continue;
        cand[n++] = i;
    }
    if (!n) return 5;   /* carp */
    if (town.blessed) {
        /* blessed: two tries, keep the better fish */
        u16 a = cand[rnd() % n], b = cand[rnd() % n];
        if (item_sell[fish_item[a]] >= item_sell[fish_item[b]]) return a;
        return b;
    }
    return cand[rnd() % n];
}

static void spr(u16 oam, u16 slot, u16 x, u16 y, u16 item, u16 show);

/* returns 1 if something was caught */
static const s16 fdx[4] = {0, 0, -1, 1};
static const s16 fdy[4] = {1, -1, 0, 0};

u16 fish_go(u16 p) {
    u16 f, diff, wait, k;
    s16 fish_y, fish_v, bar_y, bar_v, prog, target;
    u16 bar_h = 32 + tool_lv[5] * 8 + (town.blessed ? 12 : 0) + skill_lv(p, SK_FISH) * 2 + luck * 2;
    u16 bx = (act_x[p] + fdx[pl[p].face] * 28) >> 4, by = (act_y[p] - 4 + fdy[pl[p].face] * 28) >> 4;
    sfx(SFX_CAST);
    ext_fish_show(p, 1, 0, 0);
    ui_say(MSG_FISH_CAST, 0);
    sfx(SFX_PLOP);
    ext_fish_show(p, 2, bx, by);
    ui_busy = 1;
    pl[p].busy = 0;
    wait = 60 + (rnd() & 127);
    while (wait--) {
        wait_frame();
        if (pad_hit[p] & KEY_B) {
            ui_busy = 0;
            return 0;
        }
    }
    sfx(SFX_FISH_BITE);
    ext_fish_show(p, 3, bx, by);
    ui_say(MSG_FISH_BITE, 0);
    ext_fish_show(p, 1, 0, 0);
    f = pick_fish();
    diff = fish_diff[f];
    ui_busy = 1;
    fish_y = TRACK_H / 2;
    fish_v = 0;
    target = fish_y;
    bar_y = TRACK_H - bar_h;
    bar_v = 0;
    prog = 300;
    /* the track, the bar and the fish are sprites in OAM 2..12 */
    for (k = 0; k < 8; k++) spr(10 + k, 40 + (k & 1), BAR_X, TRACK_TOP + k * 16, IT_UI_TRACK, 1);
    while (1) {
        /* the fish darts about; harder fish dart more often and further */
        if ((rnd() & 63) < diff * 3) target = (s16)(rnd() % (TRACK_H - 16));
        if (fish_y < target) fish_v += 1 + (diff >> 2);
        else if (fish_y > target) fish_v -= 1 + (diff >> 2);
        if (fish_v > 3 + (s16)diff) fish_v = 3 + diff;
        if (fish_v < -3 - (s16)diff) fish_v = -3 - diff;
        fish_y += fish_v >> 1;
        if (fish_y < 0) fish_y = 0;
        if (fish_y > TRACK_H - 16) fish_y = TRACK_H - 16;
        /* the green bar: hold A to rise, let go to sink */
        if (pad_now[p] & KEY_A) bar_v -= 1;
        else bar_v += 1;
        if (bar_v > 4) bar_v = 4;
        if (bar_v < -4) bar_v = -4;
        bar_y += bar_v;
        if (bar_y < 0) { bar_y = 0; bar_v = 0; }
        if (bar_y > TRACK_H - (s16)bar_h) { bar_y = TRACK_H - bar_h; bar_v = 0; }
        if (fish_y + 8 >= bar_y && fish_y + 8 < bar_y + (s16)bar_h) prog += 5;
        else prog -= 4;
        for (k = 0; k < 3; k++)
            spr(3 + k, 42, BAR_X, TRACK_TOP + bar_y + k * 16, IT_UI_ZONE, k * 16 < bar_h);
        spr(2, 43, BAR_X, TRACK_TOP + fish_y, fish_item[f], 1);
        spr(6, 44, BAR_X + 16, TRACK_TOP + TRACK_H - (prog * TRACK_H) / 1000, IT_UI_PROGRESS, 1);
        wait_frame();
        if (prog >= 1000 || prog <= 0) break;
    }
    for (k = 2; k < 18; k++) oamSetVisible(k * 4, OBJ_HIDE);
    ui_busy = 0;
    if (prog >= 1000) {
        if (!inv_add(p, fish_item[f], 1)) {
            ui_say(MSG_NOBAG, 0);
            return 0;
        }
        say_item = fish_item[f];
        sfx(SFX_FISH_CATCH);
        ui_say(MSG_FISH_GOT2, 0);
        skill_gain(p, SK_FISH, 5 + fish_diff[f] * 3);
        return 1;
    }
    sfx(SFX_FISH_LOST);
    ui_say(MSG_FISH_LOST, 0);
    return 0;
}

extern void ui_icon_put(u16 oam, u16 slot, u16 x, u16 y, u16 item);
static void spr(u16 oam, u16 slot, u16 x, u16 y, u16 item, u16 show) {
    if (!show) {
        oamSetVisible(oam * 4, OBJ_HIDE);
        return;
    }
    ui_icon_put(oam, slot, x, y, item);
}
