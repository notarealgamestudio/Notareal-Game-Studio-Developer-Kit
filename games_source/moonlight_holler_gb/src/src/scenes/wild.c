#pragma bank 255
/* Foraging (spots that regrow each morning) and fishing (cast, wait for a bite, time the reel). */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "game.h"
#include "rt/rt.h"
#include "shared/sound.h"
#include "shared/style.h"

#define SPOTS 4
uint16_t forage_got;      /* bit per spot: slot * 4 + i, cleared each morning */
uint8_t spot_x[SPOTS], spot_y[SPOTS], spot_n;
static uint16_t seed16;

static uint8_t slot(void) {
    switch (area) {
    case AREA_LAKE: return 0;
    case AREA_MILL: return 1;
    case AREA_VILLAGE: return 2;
    default: return 255;
    }
}

static uint8_t rnd(void) {
    seed16 = (uint16_t)(seed16 * 25173u + 13849u);
    return (uint8_t)(seed16 >> 8);
}

void forage_new_day(void) BANKED {
    forage_got = 0;
}

void forage_place(void) BANKED {
    uint8_t s = slot(), i, tries, tx, ty;
    spot_n = 0;
    if (s == 255) {
        return;
    }
    seed16 = (uint16_t)(day * 37 + s * 101 + 7);
    for (i = 0; i < SPOTS; i++) {
        for (tries = 0; tries < 12; tries++) {
            tx = (uint8_t)(2 + rnd() % (aw - 4));
            ty = (uint8_t)(2 + rnd() % (ah - 4));
            if (!cell_solid((uint16_t)tx * 8 + 4, (uint16_t)ty * 8 + 4) && !cell_solid((uint16_t)tx * 8 + 4, (uint16_t)ty * 8 + 12)) {
                break;
            }
        }
        if (tries < 12) {
            spot_x[spot_n] = (uint8_t)(tx * 8);
            spot_y[spot_n] = (uint8_t)(ty * 8);
            spot_n++;
        } else {
            spot_x[spot_n] = 0;
        }
    }
    if (spot_n > SPOTS) {
        spot_n = SPOTS;
    }
}

void forage_sprites(void) BANKED {
    uint8_t i, s = slot(), base = area == AREA_MILL ? 38 : SLOT_HUD, n = area == AREA_MILL ? 2 : SPOTS;
    OAM_item_t *o;
    int16_t sx;
    if (s == 255 || (area != AREA_MILL && 0)) {
        return;
    }
    for (i = 0; i < n; i++) {
        o = &shadow_OAM[base + i];
        sx = i < spot_n ? (int16_t)spot_x[i] - view_x + 8 : 0;
        if (i >= spot_n || (forage_got & (1u << (s * 4 + i))) || sx < 1 || sx > 167) {
            o->y = 0;
            continue;
        }
        o->y = (uint8_t)(spot_y[i] - view_y + 16);
        o->x = (uint8_t)sx;
        o->tile = SP_FORAGE;
        o->prop = (uint8_t)(cal_season() == 1 ? 4 : (cal_season() == 2 ? 2 : (cal_season() == 3 ? 5 : 3)));
    }
}

uint8_t forage_action(uint8_t fx, uint8_t fy) BANKED {
    uint8_t i, s = slot(), it;
    if (s == 255) {
        return 0;
    }
    for (i = 0; i < spot_n; i++) {
        if (!(forage_got & (1u << (s * 4 + i))) && (uint8_t)(fx - spot_x[i] + 4) < 16 && (uint8_t)(fy - spot_y[i] + 4) < 16) {
            forage_got |= (uint16_t)(1u << (s * 4 + i));
            it = (uint8_t)(IT_LEEK + cal_season());
            items[it] = (uint8_t)(items[it] + (skill_level(SK_FORAGE) >= 3 && (rnd() & 1) ? 2 : 1));
            skill_xp(SK_FORAGE, 3);
            toast_item(it);
            whim_done(2);
            needs_fun(3);
            sound_chime();
            return 1;
        }
    }
    return 0;
}

/* ---- fishing ------------------------------------------------------------------------------------ */
#define F_IDLE 0
#define F_WAIT 1
#define F_BITE 2
#define F_REEL 3
uint8_t fish_state;
uint8_t fish_pos;
static uint8_t fish_timer, fish_dir, hx0, hy0;
static char fbuf[12];

static uint8_t is_water(uint8_t fx, uint8_t fy) {
    int16_t dx, dy;
    if (area != AREA_LAKE) {
        return 0;
    }
    if (fy >= 88 && fy < 112 && !(fx >= 72 && fx < 88)) {
        return 1;
    }
    dx = (int16_t)fx - 128;
    dy = (int16_t)fy - 148;
    return (uint8_t)(dx * dx + 4 * dy * dy < 1500);
}

static void say(const char *s) {
    strcpy(fbuf, s);
    toast_buf(fbuf);
}

static void reel_draw(void) {
    uint8_t i, zl = (uint8_t)(3 - (skill_level(SK_FISH) > 4 ? 1 : 0));
    for (i = 0; i < 10; i++) {
        fbuf[i] = (uint8_t)(i == fish_pos ? 'x' : (i >= zl && i < zl + 3 + skill_level(SK_FISH) / 3 ? 'O' : '-'));
    }
    fbuf[10] = 0;
    toast_buf(fbuf);
}

void fish_cancel(void) BANKED {
    fish_state = F_IDLE;
}

uint8_t fish_action(uint8_t fx, uint8_t fy) BANKED {
    uint8_t r, zl, it;
    switch (fish_state) {
    case F_IDLE:
        if (!is_water(fx, fy)) {
            return 0;
        }
        if (!energy_use(2)) {
            return 1;
        }
        fish_state = F_WAIT;
        fish_timer = (uint8_t)(70 + rnd() % 90 - skill_level(SK_FISH) * 4 - tool_lv[TOOL_ROD] * 12);
        hx0 = hx;
        hy0 = hy;
        say("Casting...");
        return 1;
    case F_WAIT:
        fish_state = F_IDLE;
        say("Too soon!");
        return 1;
    case F_BITE:
        fish_state = F_REEL;
        fish_pos = 0;
        fish_dir = 1;
        fish_timer = 0;
        return 1;
    default:
        zl = (uint8_t)(3 - (skill_level(SK_FISH) > 4 ? 1 : 0));
        fish_state = F_IDLE;
        if (fish_pos >= zl && fish_pos < zl + 3 + skill_level(SK_FISH) / 3) {
            r = (uint8_t)(rnd() % 100 + skill_level(SK_FISH) * 3);
            it = r < 40 ? IT_BLUEGILL : (r < 70 ? IT_CARP : (r < 88 ? IT_CATFISH : (r < 98 ? IT_TROUT : IT_GOLDCARP)));
            items[it]++;
            skill_xp(SK_FISH, 4);
            whim_done(1);
            needs_fun(4);
            toast_item(it);
            sound_chime();
        } else {
            say("Got away!");
        }
        return 1;
    }
}

void fish_update(void) BANKED {
    if (fish_state == F_IDLE) {
        return;
    }
    if (hx != hx0 || hy != hy0 || tool != TOOL_ROD) {
        fish_state = F_IDLE;
        return;
    }
    switch (fish_state) {
    case F_WAIT:
        if (fish_timer) {
            fish_timer--;
        } else {
            fish_state = F_BITE;
            fish_timer = 40;
            say("BITE! (A)");
        }
        break;
    case F_BITE:
        if (fish_timer) {
            fish_timer--;
        } else {
            fish_state = F_IDLE;
            say("It left...");
        }
        break;
    default:
        if (++fish_timer >= 3) {
            fish_timer = 0;
            if (fish_dir) {
                if (++fish_pos >= 9) fish_dir = 0;
            } else if (fish_pos == 0 || --fish_pos == 0) {
                fish_dir = 1;
            }
            reel_draw();
        }
        break;
    }
}
