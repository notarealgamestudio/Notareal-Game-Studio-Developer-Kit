#pragma bank 255
/*
 * The old windmill and its meadow.  Every third morning a new rare guinea pig wanders into the meadow.
 * It is shy: it bolts if you come near empty-handed, but a pocket full of veggies makes it curious, and
 * feeding it makes it forget you are there.  Once it trusts you, you choose: take it home, or let it be
 * wild.  Wild pigs form feral colonies that leave glow-cap gifts.  The mill itself grinds corn and hay
 * into pellets, which win a pig's trust at once.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "game.h"
#include "rt/rt.h"
#include "world_data.h"
#include "shared/sound.h"
#include "shared/style.h"

#define C(r, g, b) ((uint16_t)((r) | ((g) << 5) | ((b) << 10)))
#define VARIETIES 11

static const char names[VARIETIES][10] = {"Abyssin", "American", "Peruvian", "Silkie", "Teddy", "Texel",
                                          "Coronet", "Crested", "Skinny", "Baldwin", "Rex"};
/* sprite palette 7: transparent, body, patch, outline.  Every variety has its own colours and a body shape. */
static const uint16_t coats[VARIETIES][2] = {
    {C(24, 16, 8), C(31, 29, 24)}, {C(10, 6, 4), C(28, 20, 12)}, {C(30, 28, 24), C(22, 14, 8)}, {C(31, 31, 31), C(14, 14, 16)},
    {C(20, 12, 6), C(31, 24, 14)}, {C(6, 6, 8), C(31, 31, 30)},   {C(30, 22, 10), C(31, 12, 4)},  {C(30, 30, 22), C(8, 5, 3)},
    {C(30, 24, 24), C(22, 16, 18)}, {C(26, 14, 20), C(31, 16, 28)}, {C(16, 12, 10), C(26, 22, 18)}};
/* 0 short coat, 1 long hair, 2 rosettes, 3 hairless */
static const uint8_t shapes[VARIETIES] = {2, 0, 1, 1, 2, 1, 1, 0, 3, 3, 2};

typedef struct {
    uint8_t x, y, dir, timer, mv;
} mm_t;

#define MM 4 /* 0 = the guest, 1..3 = feral colony pigs */
mm_t mill_mm[MM];
uint8_t mill_distract;
static uint8_t last_coat, last_b;
static palette_color_t coat_pal[4];

uint8_t mill_pig;     /* 0 = nobody, else variety + 1 */
uint8_t mill_calm;    /* 0..60, 60 = trusts you */
uint16_t pig_dex;     /* varieties you have taken home */
uint16_t pig_feral;   /* varieties living wild in the meadow */
uint8_t home_pigs;
uint8_t mill_gift;

uint8_t roster_a[ROSTER_MAX], roster_b[ROSTER_MAX];   /* the two varieties a hutch pig carries, +1; 0 = empty hutch */
uint8_t preg_a, preg_b, preg_days;                    /* the baby on its way */
uint8_t baby_news;
uint8_t roster_nm[ROSTER_MAX];                         /* index into the name list */
#define NAMES 24
static const char pig_names[NAMES][8] = {"Biscuit", "Peanut", "Clover", "Nugget", "Waffles", "Pickle", "Mochi", "Pepper",
                                         "Maple", "Turnip", "Muffin", "Cocoa", "Button", "Sprout", "Pudding", "Tater",
                                         "Honey", "Noodle", "Gravy", "Fritter", "Ginger", "Radish", "Sundae", "Poppy"};

void mill_name(uint8_t id, char *dst) BANKED {
    strcpy(dst, names[id]);
}

static uint16_t dark(uint16_t c) {
    return (uint16_t)(((c & 31) >> 2) | ((((c >> 5) & 31) >> 2) << 5) | ((((c >> 10) & 31) >> 2) << 10));
}

/* the look of a pig with varieties a and b (0..10): body from the lower, patches and outline from the higher */
uint8_t coat_set(uint8_t a, uint8_t b) BANKED {
    uint8_t lo = a < b ? a : b, hi = a < b ? b : a;
    coat_pal[0] = 0;
    coat_pal[1] = coats[lo][0];
    coat_pal[2] = coats[hi][1];
    coat_pal[3] = dark(coats[hi][0]);
    set_sprite_palette(7, 1, coat_pal);
    switch (shapes[lo]) {
    case 1: return SP_PIG_LONG;
    case 2: return SP_PIG_ROSE;
    case 3: return SP_PIG_HAIRLESS;
    default: return SP_PIG_C;
    }
}

static uint8_t bits(uint16_t v) {
    uint8_t n = 0;
    while (v) {
        n = (uint8_t)(n + (v & 1));
        v >>= 1;
    }
    return n;
}

uint8_t mill_feral_count(void) BANKED {
    return bits(pig_feral);
}

void mill_arrive(void) BANKED {
    uint8_t v, tries;
    if (mill_pig) {
        pig_feral |= (uint16_t)(1u << (mill_pig - 1));
    }
    v = (uint8_t)(rt_random() % VARIETIES);
    for (tries = 0; tries < 8 && (pig_dex & (1u << v)); tries++) {
        v = (uint8_t)(rt_random() % VARIETIES);
    }
    mill_pig = (uint8_t)(v + 1);
    mill_calm = 0;
}

void mill_new_day(void) BANKED {
    uint8_t n = bits(pig_feral);
    if (n) {
        mill_gift = (uint8_t)(mill_gift + n > 9 ? 9 : mill_gift + n);
    }
    roster_new_day();
    if (day % 3 == 0) {
        mill_arrive();
    }
}

void mill_reset(void) BANKED {
    mill_pig = 0;
    mill_calm = 0;
    pig_dex = 0;
    pig_feral = 0;
    home_pigs = 0;
    mill_gift = 0;
    memset(roster_a, 0, ROSTER_MAX);
    memset(roster_b, 0, ROSTER_MAX);
    preg_days = 0;
    baby_news = 0;
    mill_arrive();
}

void mill_place(void) BANKED {
    uint8_t i;
    mill_mm[0].x = 112; mill_mm[0].y = 48;
    mill_mm[1].x = 96;  mill_mm[1].y = 104;
    mill_mm[2].x = 150; mill_mm[2].y = 100;
    mill_mm[3].x = 160; mill_mm[3].y = 40;
    for (i = 0; i < MM; i++) {
        mill_mm[i].dir = (uint8_t)(i & 1);
        mill_mm[i].timer = (uint8_t)(10 + i * 13);
        mill_mm[i].mv = 0;
    }
    mill_distract = 0;
    last_coat = 255;
}

static uint8_t free_at(uint8_t x, uint8_t y) {
    return (uint8_t)(x >= 8 && x <= 176 && y >= 8 && y <= 108 && !cell_solid((uint16_t)x + 1, (uint16_t)y + 1) &&
                     !cell_solid((uint16_t)x + 14, (uint16_t)y + 1) && !cell_solid((uint16_t)x + 1, (uint16_t)y + 6) &&
                     !cell_solid((uint16_t)x + 14, (uint16_t)y + 6));
}

static uint8_t step(mm_t *m, int8_t dx, int8_t dy) {
    uint8_t nx = (uint8_t)(m->x + dx), ny = (uint8_t)(m->y + dy);
    if (free_at(nx, ny)) {
        m->x = nx;
        m->y = ny;
        if (dx) {
            m->dir = (uint8_t)(dx > 0);
        }
        return 1;
    }
    return 0;
}

static uint8_t has_food(void) {
    return (uint8_t)(items[IT_PELLET] || crops[CUKE] || crops[LETTUCE] || crops[PEPPER] || crops[HAY]);
}

static void roam(mm_t *m, uint8_t fear) {
    int16_t dx = (int16_t)m->x - hx, dy = (int16_t)m->y - hy;
    int16_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    int8_t sx = (int8_t)(dx > 0 ? 1 : -1), sy = (int8_t)(dy > 0 ? 1 : -1);
    uint8_t d = (uint8_t)(ax > ay ? ax : ay);
    if (fear && d < 24) {
        if (!(frame & 1)) {
            if (ax >= ay) {
                if (!step(m, sx, 0)) {
                    step(m, 0, sy);
                }
            } else if (!step(m, 0, sy)) {
                step(m, sx, 0);
            }
        }
        return;
    }
    if (!fear && d < 26) {
        return; /* curious: it watches you and your treats */
    }
    if (m->timer == 0) {
        m->mv = (uint8_t)(rt_random() % 5);
        m->timer = (uint8_t)(20 + rt_random() % 50);
    } else {
        m->timer--;
    }
    if (m->mv && (frame & 3) == 0) {
        switch (m->mv) {
        case 1: step(m, -1, 0); break;
        case 2: step(m, 1, 0); break;
        case 3: step(m, 0, -1); break;
        default: step(m, 0, 1); break;
        }
    }
}

void mill_update(void) BANKED {
    uint8_t i, n = bits(pig_feral);
    if (mill_gift) {
        items[IT_GLOW] = (uint8_t)(items[IT_GLOW] + mill_gift > 99 ? 99 : items[IT_GLOW] + mill_gift);
        mill_gift = 0;
        toast_item(IT_GLOW);
    }
    if (mill_pig) {
        if (mill_distract) {
            mill_distract--;
        } else if (mill_calm < 60) {
            roam(&mill_mm[0], (uint8_t)!has_food());
        }
    }
    for (i = 1; i <= n && i < MM; i++) {
        roam(&mill_mm[i], 1);
    }
}

void mill_sprites(void) BANKED {
    uint8_t i, k, t;
    int16_t sx;
    OAM_item_t *o = &shadow_OAM[SLOT_HUD];
    uint8_t n = bits(pig_feral);
    if (mill_pig && (last_coat != mill_pig || !(frame & 15))) {
        last_coat = mill_pig;
        last_b = coat_set((uint8_t)(mill_pig - 1), (uint8_t)(mill_pig - 1));
    }
    for (i = 0; i < MM; i++) {
        for (k = 0; k < 2; k++, o++) {
            sx = (int16_t)mill_mm[i].x - view_x + 8 + k * 8;
            if ((i == 0 && !mill_pig) || (i > 0 && i > n) || sx < 1 || sx > 167) {
                o->y = 0;
                continue;
            }
            t = (uint8_t)(SP_PIG_C + (mill_mm[i].dir ? (1 - k) : k));
            o->y = (uint8_t)(mill_mm[i].y - view_y + 16);
            o->x = (uint8_t)sx;
            o->tile = t;
            o->prop = (uint8_t)((i == 0 ? 7 : 4) | (mill_mm[i].dir ? S_FLIPX : 0));
        }
    }
    t = (frame & 32) ? SP_BLADE_B : SP_BLADE_A;
    for (k = 0; k < 4; k++, o++) {
        sx = (int16_t)56 + (k & 1) * 8 - view_x + 8;
        if (sx < 1 || sx > 167) {
            o->y = 0;
            continue;
        }
        o->y = (uint8_t)(22 + (k >> 1) * 8 - view_y + 16);
        o->x = (uint8_t)sx;
        o->tile = (uint8_t)(t + k);
        o->prop = 4;
    }
}

/* A pressed facing (fx, fy): feed or befriend the guest */
uint8_t mill_action(uint8_t fx, uint8_t fy) BANKED {
    if (!mill_pig || (uint8_t)(fx - mill_mm[0].x + 6) >= 28 || (uint8_t)(fy - mill_mm[0].y + 6) >= 20) {
        return 0;
    }
    if (mill_calm >= 60) {
        menu_open(MENU_MILL);
        return 1;
    }
    if (items[IT_PELLET]) {
        items[IT_PELLET]--;
        mill_calm = 60;
    } else if (crops[CUKE]) {
        crops[CUKE]--;
        mill_calm = (uint8_t)(mill_calm + 25);
    } else if (crops[LETTUCE]) {
        crops[LETTUCE]--;
        mill_calm = (uint8_t)(mill_calm + 25);
    } else if (crops[PEPPER]) {
        crops[PEPPER]--;
        mill_calm = (uint8_t)(mill_calm + 20);
    } else if (crops[HAY]) {
        crops[HAY]--;
        mill_calm = (uint8_t)(mill_calm + 12);
    } else {
        toast(TOAST_TREATS);
        return 1;
    }
    mill_distract = 150;
    sound_chime();
    if (mill_calm >= 60) {
        mill_calm = 60;
        dialog_open(DLG_PIG_TRUST);
    } else {
        toast(TOAST_MUNCH);
    }
    return 1;
}

void mill_choose(uint8_t sel) BANKED {
    uint16_t m = (uint16_t)(1u << (mill_pig - 1));
    if (sel == 0) {
        if (!roster_add((uint8_t)(mill_pig - 1), (uint8_t)(mill_pig - 1))) {
            dialog_open(DLG_NO_ROOM);
            return;
        }
        gp_happy = 5;
        skill_xp(SK_ANIMAL, 12);
        mill_pig = 0;
        dialog_open(DLG_PIG_HOME);
    } else {
        dialog_open((pig_feral & m) ? DLG_PIG_WILD : DLG_PIG_FERAL);
        pig_feral |= m;
        mill_pig = 0;
    }
}

/* the door of the windmill */
void mill_grind(void) BANKED {
    if (crops[CORN] >= 3) {
        crops[CORN] -= 3;
        items[IT_PELLET] = (uint8_t)(items[IT_PELLET] + 2 > 99 ? 99 : items[IT_PELLET] + 2);
    } else if (crops[HAY] >= 4) {
        crops[HAY] -= 4;
        items[IT_PELLET] = (uint8_t)(items[IT_PELLET] + 1 > 99 ? 99 : items[IT_PELLET] + 1);
    } else {
        dialog_open(DLG_MILL_NEED);
        return;
    }
    skill_xp(SK_FARM, 2);
    dialog_open(DLG_MILL_OK);
}

/* ---- the hutch: pigs at home and crossbreeding ------------------------------------------------- */
uint8_t roster_add(uint8_t a, uint8_t b) BANKED {
    uint8_t i;
    for (i = 0; i < ROSTER_MAX; i++) {
        if (!roster_a[i]) {
            roster_a[i] = (uint8_t)(a + 1);
            roster_b[i] = (uint8_t)(b + 1);
            roster_nm[i] = (uint8_t)(rt_random() % NAMES);
            pig_dex |= (uint16_t)((1u << a) | (1u << b));
            home_pigs++;
            return 1;
        }
    }
    return 0;
}

void roster_name(uint8_t i, char *dst) BANKED {
    strcpy(dst, names[roster_a[i] - 1]);
    if (roster_a[i] != roster_b[i]) {
        strcat(dst, "/");
        strcat(dst, names[roster_b[i] - 1]);
    }
}

/* a child takes one variety from each parent, so it always carries exactly two */
uint8_t roster_breed(uint8_t p, uint8_t q) BANKED {
    if (preg_days || p == q || !roster_a[p] || !roster_a[q]) {
        return 0;
    }
    preg_a = (uint8_t)((rt_random() & 1) ? roster_a[p] : roster_b[p]);
    preg_b = (uint8_t)((rt_random() & 1) ? roster_a[q] : roster_b[q]);
    preg_days = 3;
    return 1;
}

void roster_release(uint8_t i) BANKED {
    pig_feral |= (uint16_t)((1u << (roster_a[i] - 1)) | (1u << (roster_b[i] - 1)));
    roster_a[i] = roster_b[i] = 0;
    home_pigs--;
}

void roster_new_day(void) BANKED {
    if (preg_days && --preg_days == 0) {
        if (roster_add((uint8_t)(preg_a - 1), (uint8_t)(preg_b - 1))) {
            baby_news = 1;
            skill_xp(SK_ANIMAL, 8);
        } else {
            preg_days = 1; /* waits for a free hutch */
        }
    }
}

/* the preview sprite in the hutch screen */
uint8_t roster_look(uint8_t i) BANKED {
    return coat_set((uint8_t)(roster_a[i] - 1), (uint8_t)(roster_b[i] - 1));
}

void roster_nick(uint8_t i, char *dst) BANKED {
    strcpy(dst, pig_names[roster_nm[i]]);
}

void roster_rename(uint8_t i, int8_t d) BANKED {
    uint8_t v = (uint8_t)(roster_nm[i] + NAMES + d);
    roster_nm[i] = (uint8_t)(v % NAMES);
}

/* the body shape the farm pigs wear: hutch pigs show their own, the rest keep the farm look */
uint8_t farm_pig_tile(uint8_t i) BANKED {
    static const uint8_t dflt[3] = {SP_PIG_A, SP_PIG_B, SP_PIG_C};
    if (i < ROSTER_MAX && roster_a[i]) {
        switch (shapes[(roster_a[i] < roster_b[i] ? roster_a[i] : roster_b[i]) - 1]) {
        case 1: return SP_PIG_LONG;
        case 2: return SP_PIG_ROSE;
        case 3: return SP_PIG_HAIRLESS;
        default: return SP_PIG_C;
        }
    }
    return dflt[i];
}
