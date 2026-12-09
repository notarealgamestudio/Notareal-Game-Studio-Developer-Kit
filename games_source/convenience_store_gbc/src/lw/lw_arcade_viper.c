/* VIPER BROS - a side-scrolling platformer cabinet (original game in the classic run-and-jump mould).
 * You are Viper, a rapper working his way across town to get to the money: his silver chainpiece.
 * A jumps (hold for height), hold B to run. Hit $ blocks from below for gold, stomp the hard-hat goons.
 * A hot link powers you up: B throws spinning gold records, and you can take one hit.
 * Four stages, then the city loops harder. START pauses, SELECT while paused quits.
 * Music: "Y'all Cowards Don't Even Smoke Crack" (the MIDI supplied for this cabinet).
 *
 * MOVEMENT = SUPER MARIO WORLD'S, recovered from the SMW disassembly (SMWDisX, US ROM, bank $00):
 *   target speeds DATA_00D535, acceleration/skid table MarioAccel_ ($00:D345), ground/air friction
 *   DATA_00D2CD, P-meter CODE_00D96A (+2/frame running flat-out, -1 otherwise, full at $70), jump speed
 *   by |X speed| DATA_00D2BD, gravity DATA_00D7A5 (3 holding jump, 6 not), fall cap DATA_00D7AF,
 *   stomp bounce BoostMarioSpeed ($01:AA33: $D0, or $A8 holding jump).
 * SMW blocks are 16 px and Mario is 16-32 px; here tiles are 8 px and Viper is 16 px, i.e. "big Mario"
 * proportions. So every distance-based value is halved and every timing is kept: jumps are the same
 * number of frames long and reach the same number of tiles as Mario's reach blocks.
 * Speeds are in 1/16 px per frame, 8.8 fixed point (0x0100 = 1/16 px per frame).
 *
 * Mario-style additions: stomp chains (100, 200, 400 ... 1UP), orange-hat goons that leave a hard hat you
 * can kick like a shell, hopping goons, multi-coin $ blocks, hidden 1UP blocks, a midway gate that
 * saves your place and powers you up, and four stages built the Mario way: show an idea safely,
 * test it, then combine it with the ones before.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/gen_music.h"
#include "shared/sound.h"
#include "lw/gen_arc_viper.h"

/* ---------------------------------------------------------------- physics (SMW values, distances halved) */
#define WALK_TOP   0x0A00     /* SMW $14 */
#define RUN_TOP    0x1200     /* SMW $24 */
#define PRUN_TOP   0x1800     /* SMW $30 */
#define P_FAST     0x1180     /* SMW $23: fast enough to charge the P-meter */
#define ACCEL      0x00C0     /* SMW $0180 */
#define SKID_WALK  0x0140     /* SMW $0280 */
#define SKID_RUN   0x0280     /* SMW $0500 */
#define FRICTION   0x0080     /* SMW $0100, ground and air */
#define GRAV_HELD  0x0180     /* SMW 3 */
#define GRAV       0x0300     /* SMW 6 */
#define FALL_MAX   0x2000     /* SMW $40 */
#define STOMP      (-0x1800)  /* SMW $D0 */
#define STOMP_HELD (-0x2C00)  /* SMW $A8 */
#define P_FULL     0x70
static const int16_t jump_speed[8] = {   /* SMW $B0,$AE,$AB,$A9,$A6,$A4,$A1,$9F halved */
    -0x2800, -0x2900, -0x2A80, -0x2B80, -0x2D00, -0x2E00, -0x2F80, -0x3080};
static const uint16_t chain_pts[8] = {100, 200, 400, 800, 1000, 2000, 4000, 8000};

/* level features: kind, x, y, w */
#define F_END 0
#define F_PIT 1
#define F_BRICK 2
#define F_Q 3       /* w: 0 gold, 1 hot link, 2 eight-coin block, 3 1UP */
#define F_SPK 4     /* speaker stack, 2 wide, y = height */
#define F_UP 5      /* stairs up, w wide */
#define F_DOWN 6    /* stairs down */
#define F_REC 7     /* floating gold records */
#define F_GOON 8    /* w: 0 walker, 1 orange hat (leaves a shell), 2 hopper */
#define F_GOAL 9
#define F_MID 10    /* midway gate */
#define F_HID 11    /* hidden block (invisible until hit from below), w = content as F_Q */

#define Q_GOLD 0
#define Q_LINK 1
#define Q_MULTI 2
#define Q_1UP 3

#define T_SKY 0
#define T_STREET 1
#define T_DIRT 2
#define T_BRICK 3
#define T_Q 4
#define T_USED 5
#define T_SPK_TOP 6
#define T_SPK 7
#define T_CLOUD 8
#define T_BUSH 9
#define T_REC 10
#define T_CHAIN 11
#define T_PEND 12   /* 12-15: the chainpiece, 2x2 */
#define T_POLE 16
#define T_TAPE 17

/* 1-1 THIRD WARD: one idea at a time. A lone $ block, a lone goon, a block row with the hot link,
 * speaker stacks to hop, a two-goon stomp chain, a coin trail showing the first jump over a pit,
 * a hidden 1UP, the midway gate, then the first hard hat with goons lined up to bowl over. */
static const uint8_t lv1[] = {
    F_Q, 14, 11, Q_GOLD, F_GOON, 22, 13, 0,
    F_BRICK, 24, 11, 1, F_Q, 25, 11, Q_LINK, F_BRICK, 26, 11, 1, F_Q, 27, 11, Q_GOLD, F_BRICK, 28, 11, 1,
    F_Q, 26, 7, Q_GOLD,
    F_GOON, 31, 13, 0, F_SPK, 34, 2, 0, F_GOON, 38, 13, 0, F_SPK, 42, 3, 0,
    F_GOON, 47, 13, 0, F_GOON, 49, 13, 0, F_SPK, 53, 4, 0,
    F_REC, 56, 12, 3, F_PIT, 60, 0, 2, F_REC, 60, 10, 2, F_HID, 66, 11, Q_1UP,
    F_MID, 72, 0, 0,
    F_BRICK, 78, 11, 2, F_Q, 80, 11, Q_MULTI, F_BRICK, 81, 11, 2, F_GOON, 86, 13, 1,
    F_GOON, 94, 13, 0, F_GOON, 97, 13, 0, F_GOON, 100, 13, 0, F_SPK, 104, 2, 0,
    F_PIT, 108, 0, 3, F_REC, 108, 9, 3,
    F_UP, 114, 0, 4, F_PIT, 118, 0, 2, F_DOWN, 120, 0, 4,
    F_GOON, 126, 13, 0, F_GOON, 129, 13, 2,
    F_UP, 134, 0, 6, F_GOAL, 145, 0, 0, F_END, 154, 0, 0};

/* 1-2 SOUTH PARK: develops shells and pits. A brick bridge over a wide gap, the first hopper between
 * speaker stacks, a visible 1UP, a row of goons to bowl with a hat, a run-only gap, high multi-coins. */
static const uint8_t lv2[] = {
    F_REC, 8, 12, 3, F_PIT, 14, 0, 3, F_BRICK, 18, 11, 1, F_Q, 19, 11, Q_LINK, F_BRICK, 20, 11, 1,
    F_GOON, 25, 13, 1, F_GOON, 29, 13, 0, F_GOON, 31, 13, 0,
    F_PIT, 34, 0, 5, F_BRICK, 33, 12, 7, F_REC, 34, 10, 5,
    F_SPK, 44, 3, 0, F_GOON, 47, 13, 2, F_SPK, 50, 5, 0, F_PIT, 52, 0, 3, F_SPK, 55, 3, 0,
    F_MID, 62, 0, 0,
    F_Q, 66, 11, Q_GOLD, F_Q, 68, 11, Q_1UP, F_Q, 70, 11, Q_GOLD, F_GOON, 68, 13, 1,
    F_GOON, 73, 13, 0, F_GOON, 75, 13, 0, F_GOON, 77, 13, 0,
    F_PIT, 82, 0, 5, F_REC, 82, 9, 5,
    F_BRICK, 90, 11, 4, F_BRICK, 94, 7, 4, F_Q, 96, 7, Q_MULTI, F_GOON, 91, 9, 0, F_GOON, 101, 13, 2,
    F_UP, 106, 0, 3, F_PIT, 109, 0, 4, F_DOWN, 113, 0, 3, F_GOON, 118, 13, 2, F_GOON, 121, 13, 2,
    F_PIT, 126, 0, 3, F_REC, 126, 10, 3, F_GOON, 132, 13, 1,
    F_UP, 136, 0, 7, F_GOAL, 147, 0, 0, F_END, 156, 0, 0};

/* 1-3 FIFTH WARD: up high. Speaker towers that step up to a long gap, rhythm pits, a brick fort with a
 * hidden 1UP on its roof, a seven-wide gap that needs a running start, then a tall tower climb. */
static const uint8_t lv3[] = {
    F_GOON, 16, 13, 0, F_SPK, 20, 2, 0, F_SPK, 24, 4, 0, F_SPK, 28, 6, 0, F_PIT, 30, 0, 6,
    F_REC, 31, 6, 5, F_SPK, 36, 4, 0,
    F_GOON, 42, 13, 1, F_GOON, 46, 13, 0, F_GOON, 48, 13, 0,
    F_PIT, 50, 0, 2, F_PIT, 54, 0, 2, F_GOON, 56, 13, 2, F_PIT, 58, 0, 2,
    F_MID, 66, 0, 0,
    F_BRICK, 70, 11, 8, F_BRICK, 72, 7, 4, F_Q, 74, 7, Q_LINK, F_HID, 78, 7, Q_1UP,
    F_GOON, 71, 9, 0, F_GOON, 76, 9, 0,
    F_PIT, 82, 0, 7, F_REC, 82, 8, 7,
    F_SPK, 92, 3, 0, F_SPK, 96, 5, 0, F_SPK, 100, 7, 0, F_PIT, 102, 0, 5, F_SPK, 107, 4, 0,
    F_GOON, 112, 13, 2, F_GOON, 116, 13, 2, F_GOON, 120, 13, 1, F_GOON, 124, 13, 0, F_GOON, 126, 13, 0,
    F_UP, 130, 0, 8, F_GOAL, 145, 0, 0, F_END, 154, 0, 0};

/* 1-4 THE STUDIO: the finale mixes everything, longer and faster. */
static const uint8_t lv4[] = {
    F_Q, 10, 11, Q_LINK, F_GOON, 13, 13, 1, F_GOON, 18, 13, 0, F_GOON, 20, 13, 0, F_GOON, 22, 13, 0,
    F_PIT, 26, 0, 3, F_SPK, 30, 3, 0, F_PIT, 32, 0, 4, F_SPK, 36, 5, 0, F_PIT, 38, 0, 3, F_SPK, 41, 3, 0,
    F_GOON, 46, 13, 2, F_GOON, 50, 13, 2,
    F_BRICK, 54, 11, 6, F_Q, 56, 11, Q_MULTI, F_Q, 58, 7, Q_GOLD, F_GOON, 55, 9, 0,
    F_MID, 66, 0, 0,
    F_UP, 70, 0, 4, F_PIT, 74, 0, 3, F_DOWN, 77, 0, 4, F_PIT, 81, 0, 2, F_UP, 83, 0, 5,
    F_PIT, 88, 0, 6, F_REC, 88, 7, 6, F_DOWN, 94, 0, 5,
    F_GOON, 100, 13, 1, F_GOON, 104, 13, 0, F_GOON, 106, 13, 2, F_GOON, 108, 13, 0, F_GOON, 110, 13, 0,
    F_PIT, 114, 0, 4, F_HID, 117, 11, Q_1UP, F_PIT, 120, 0, 4,
    F_SPK, 126, 2, 0, F_SPK, 128, 4, 0, F_SPK, 130, 6, 0, F_PIT, 132, 0, 7, F_REC, 132, 6, 7,
    F_GOON, 142, 13, 0, F_GOON, 145, 13, 2,
    F_UP, 148, 0, 8, F_GOAL, 162, 0, 0, F_END, 171, 0, 0};

#define NSTAGE 4
static const uint8_t *const levels[NSTAGE] = {lv1, lv2, lv3, lv4};
static const char *const stage_name[NSTAGE] = {"THIRD WARD", "SOUTH PARK", "FIFTH WARD", "THE STUDIO"};
static const uint8_t tile_attr[18] = {0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 1, 2, 2, 2, 2, 2, 2, 1};

#define NG 4
#define SP_V 0
#define SP_G 4
#define SP_ITEM 20
#define SP_SHOT 21
#define SP_POP 23
#define SP_WING 24      /* 24-27: hopper wings, one per goon slot */

/* sprite palettes */
#define PAL_V 0
#define PAL_GOON 1
#define PAL_ITEM 2
#define PAL_VGOLD 3
#define PAL_HAT 4
#define PAL_HOP 5
#define PAL_1UP 6

/* goon states */
#define G_OFF 0
#define G_WALK 1
#define G_FLAT 2
#define G_KO 3
#define G_SHELL 4
#define G_SLIDE 5

static const uint8_t *lv;
static uint8_t stage, loops, lives, coins, dirty, frame, next_col, goal, lv_end, mid, mid_hit;
static uint16_t score, cam;
static uint8_t cache[32][17];
static uint8_t colbuf[17], attrbuf[17];

static uint16_t px;          /* 1/16 px */
static int16_t py;           /* 1/16 px */
static int16_t vxf, vyf;     /* 1/16 px per frame, 8.8 */
static uint8_t pxs, pys;     /* the fractions */
static uint8_t on_ground, face, powered, inv, anim, pmeter, skid, chain, pm_shown;

static uint16_t gox[NG];
static uint8_t goy[NG], gost[NG], godir[NG], got[NG], gtype[NG], gchain[NG];
static int8_t govy[NG];

static uint8_t it_on, it_dir, it_y, it_kind;
static uint16_t it_x;
static int8_t it_vy;

static uint8_t sh_on[2], sh_y[2], sh_t[2];
static uint16_t sh_x[2];
static int8_t sh_vx[2], sh_vy[2];

static uint8_t pop_t, pop_y;
static uint16_t pop_x;

static uint8_t mc_tx, mc_ty, mc_left;

#ifdef ARC_TEST
/* test builds: the emulator scripts read Viper's state from here */
uint8_t vb_probe[16];
#endif

static void add(uint16_t v) {
    if (score < 60000u) score += v;
    dirty = 1;
}

static void one_up(void) {
    if (lives < 9) lives++;
    sound_chime();
    dirty = 1;
}

static void hud(void) {
    uint8_t n;
    strcpy(ui_text, "");
    arc_num(score);
    strcat(ui_text, " x0 $00 0-0 ");
    ui_text[7] = (char)('0' + (lives > 9 ? 9 : lives));
    ui_text[10] = (char)('0' + coins / 10);
    ui_text[11] = (char)('0' + coins % 10);
    ui_text[13] = (char)('1' + (loops > 8 ? 8 : loops));
    ui_text[15] = (char)('1' + stage);
    /* the P-meter, as in SMW's status bar: three arrows, then P when it's full */
    n = pmeter >= P_FULL ? 4 : (uint8_t)(pmeter / 0x25);
    ui_text[17] = n > 0 ? '>' : '-';
    ui_text[18] = n > 1 ? '>' : '-';
    ui_text[19] = n > 3 ? ((frame & 8) ? 'P' : ' ') : n > 2 ? '>' : '-';
    ui_text[20] = 0;
    pm_shown = n;
    arc_hud();
    dirty = 0;
}

/* ---------------------------------------------------------------- the level, one column at a time */
static void spawn_goon(uint8_t tx, uint8_t ty, uint8_t type) {
    uint8_t i;
    for (i = 0; i < NG; i++) {
        if (gost[i]) continue;
        gost[i] = G_WALK;
        gox[i] = (uint16_t)tx * 8;
        goy[i] = (uint8_t)(ty * 8);
        godir[i] = 1;
        govy[i] = 0;
        got[i] = 0;
        gtype[i] = type;
        gchain[i] = 0;
        return;
    }
}

static void build_col(uint8_t tx) {
    const uint8_t *f = lv;
    uint8_t y, k, x, fy, w, h, slot = (uint8_t)(tx & 31);
    for (y = 0; y < 17; y++) colbuf[y] = T_SKY;
    if (tx < lv_end) {
        colbuf[15] = T_STREET;
        colbuf[16] = T_DIRT;
    }
    if ((tx & 15) == 3 || (tx & 15) == 4) colbuf[(tx & 16) ? 3 : 2] = T_CLOUD;
    if (tx % 12 == 7) colbuf[14] = T_BUSH;
    for (;;) {
        k = f[0];
        if (k == F_END) break;
        x = f[1];
        fy = f[2];
        w = f[3];
        if (k == F_PIT) {
            if (tx >= x && tx < x + w) colbuf[14] = colbuf[15] = colbuf[16] = T_SKY;
        } else if (k == F_BRICK) {
            if (tx >= x && tx < x + w) colbuf[fy] = T_BRICK;
        } else if (k == F_Q) {
            if (tx == x) colbuf[fy] = T_Q;
        } else if (k == F_SPK) {
            if (tx == x || tx == x + 1) {
                colbuf[14] = colbuf[14] == T_BUSH ? T_SKY : colbuf[14];
                for (y = (uint8_t)(15 - fy); y < 15; y++) colbuf[y] = y == 15 - fy ? T_SPK_TOP : T_SPK;
            }
        } else if (k == F_UP || k == F_DOWN) {
            if (tx >= x && tx < x + w) {
                h = k == F_UP ? (uint8_t)(tx - x + 1) : (uint8_t)(w - (tx - x));
                for (y = (uint8_t)(15 - h); y < 15; y++) colbuf[y] = T_USED;
            }
        } else if (k == F_REC) {
            if (tx >= x && tx < x + w) colbuf[fy] = T_REC;
        } else if (k == F_GOON) {
            if (tx == x) spawn_goon(tx, fy, w);
        } else if (k == F_MID) {
            if (tx == x && !mid_hit) {
                for (y = 9; y < 15; y++) colbuf[y] = T_POLE;
            } else if (tx == x + 1 && !mid_hit) {
                colbuf[10] = T_TAPE;
            } else if (tx == x + 2) {
                for (y = 9; y < 15; y++) colbuf[y] = T_POLE;
            }
        } else if (k == F_GOAL) {
            if (tx == x || tx == x + 1) {           /* the chain hangs from the sky, the piece just off the ground */
                h = (uint8_t)(tx - x);
                for (y = 3; y < 12; y++) colbuf[y] = T_CHAIN;
                colbuf[12] = (uint8_t)(T_PEND + h);
                colbuf[13] = (uint8_t)(T_PEND + 2 + h);
            }
        }
        f += 4;
    }
    for (y = 0; y < 17; y++) {
        cache[slot][y] = colbuf[y];
        attrbuf[y] = tile_attr[colbuf[y]];
    }
    VBK_REG = 1;
    set_bkg_tiles(slot, 0, 1, 17, attrbuf);
    VBK_REG = 0;
    set_bkg_tiles(slot, 0, 1, 17, colbuf);
}

/* what's in a block: F_Q or F_HID at this tile. 0xFF = no such block */
static uint8_t block_content(uint8_t tx, uint8_t ty, uint8_t kind) {
    const uint8_t *f = lv;
    while (f[0] != F_END) {
        if (f[0] == kind && f[1] == tx && f[2] == ty) return f[3];
        f += 4;
    }
    return 0xFF;
}

static uint8_t tile_at(int16_t x, int16_t y) {
    uint8_t tx;
    if (x < 0 || y < 0 || y >= 136) return T_SKY;
    tx = (uint8_t)(x >> 3);
    if (tx >= next_col) return T_SKY;
    return cache[tx & 31][(uint8_t)(y >> 3)];
}

static uint8_t solid(int16_t x, int16_t y) {
    uint8_t t = tile_at(x, y);
    return t >= T_STREET && t <= T_SPK;
}

static void set_tile(uint8_t tx, uint8_t ty, uint8_t t) {
    VBK_REG = 1;
    set_bkg_tile_xy(tx & 31, ty, tile_attr[t]);
    VBK_REG = 0;
    cache[tx & 31][ty] = t;
    set_bkg_tile_xy(tx & 31, ty, t);
}

static void stream(void) {
    while ((uint16_t)next_col * 8 < cam + 176 && next_col < 250) {
        build_col(next_col);
        next_col++;
    }
}

/* ---------------------------------------------------------------- sprites */
static void big(uint8_t n, uint8_t base, uint8_t pal, uint8_t flip, int16_t sx, int16_t sy) {
    uint8_t l = flip ? 1 : 0, prop = (uint8_t)(pal | (flip ? S_FLIPX : 0)), hx, hy;
    if (sx < -15 || sx > 167 || sy < -15 || sy > 143) {
        arc_spr(n, 0, 0, 0, 0);
        arc_spr((uint8_t)(n + 1), 0, 0, 0, 0);
        arc_spr((uint8_t)(n + 2), 0, 0, 0, 0);
        arc_spr((uint8_t)(n + 3), 0, 0, 0, 0);
        return;
    }
    hx = (uint8_t)(sx + 8);
    hy = (uint8_t)(sy + 16);
    arc_spr(n, (uint8_t)(base + l), prop, hx, hy);
    arc_spr((uint8_t)(n + 1), (uint8_t)(base + 1 - l), prop, (uint8_t)(hx + 8), hy);
    arc_spr((uint8_t)(n + 2), (uint8_t)(base + 2 + l), prop, hx, (uint8_t)(hy + 8));
    arc_spr((uint8_t)(n + 3), (uint8_t)(base + 3 - l), prop, (uint8_t)(hx + 8), (uint8_t)(hy + 8));
}

static void small(uint8_t n, uint8_t tile, uint8_t pal, int16_t sx, int16_t sy) {
    if (sx < -7 || sx > 167 || sy < -7 || sy > 143) {
        arc_spr(n, 0, 0, 0, 0);
        return;
    }
    arc_spr(n, tile, pal, (uint8_t)(sx + 8), (uint8_t)(sy + 16));
}

static int16_t scr(uint16_t wx) {
    return (int16_t)(wx - cam);
}

/* ---------------------------------------------------------------- Viper */
#define PL 3
#define PR 12
#define PT 2
#define PB 15

static void spawn_item(uint8_t tx, uint8_t ty, uint8_t kind) {
    it_on = 1;
    it_kind = kind;
    it_x = (uint16_t)tx * 8;
    it_y = (uint8_t)(ty * 8 - 8);
    it_dir = 1;
    it_vy = 0;
}

static void coin_pop(uint8_t tx, uint8_t ty) {
    coins++;
    add(100);
    pop_t = 20;
    pop_x = (uint16_t)tx * 8;
    pop_y = (uint8_t)(ty * 8 - 8);
}

static void give(uint8_t tx, uint8_t ty, uint8_t c) {
    if (c == Q_LINK) spawn_item(tx, ty, 0);
    else if (c == Q_1UP) spawn_item(tx, ty, 1);
    else coin_pop(tx, ty);
    sound_chime();
}

static void bump(uint8_t tx, uint8_t ty) {
    uint8_t t = cache[tx & 31][ty], c;
    if (t == T_Q) {
        c = block_content(tx, ty, F_Q);
        if (c == Q_MULTI) {                     /* SMB3's ten-coin brick: keeps paying until it runs dry */
            if (mc_tx != tx || mc_ty != ty) {
                mc_tx = tx;
                mc_ty = ty;
                mc_left = 8;
            }
            coin_pop(tx, ty);
            sound_chime();
            if (--mc_left) return;
            set_tile(tx, ty, T_USED);
            return;
        }
        set_tile(tx, ty, T_USED);
        give(tx, ty, c);
    } else if (t == T_BRICK) {
        if (powered) {
            set_tile(tx, ty, T_SKY);
            add(50);
        }
        sound_effect();
    }
}

static void grab_records(void) {
    int16_t x = (int16_t)(px >> 4) + 8, y = py >> 4;
    uint8_t k;
    for (k = 0; k < 2; k++) {
        int16_t yy = (int16_t)(y + (k ? 12 : 4));
        if (tile_at(x, yy) == T_REC) {
            set_tile((uint8_t)(x >> 3), (uint8_t)(yy >> 3), T_SKY);
            coins++;
            add(50);
        }
    }
}

static void throw_record(void) {
    uint8_t i;
    for (i = 0; i < 2; i++) {
        if (sh_on[i]) continue;
        sh_on[i] = 1;
        sh_x[i] = (uint16_t)((px >> 4) + (face ? 0 : 8));
        sh_y[i] = (uint8_t)((py >> 4) + 4);
        sh_vx[i] = face ? -3 : 3;
        sh_vy[i] = 0;
        sh_t[i] = 0;
        sound_effect();
        return;
    }
}

static int16_t absv(int16_t v) {
    return v < 0 ? (int16_t)-v : v;
}

static void viper(void) {
    uint8_t k = arc_keys, run = (uint8_t)(k & J_B);
    int16_t top, x, y, nx, ny, np, d;
    int8_t dir = (k & J_RIGHT) ? 1 : (k & J_LEFT) ? -1 : 0;
    uint16_t acc;

    /* ---- horizontal speed: MarioAccel_ / DATA_00D535 / DATA_00D2CD */
    top = run ? (pmeter >= P_FULL ? PRUN_TOP : RUN_TOP) : WALK_TOP;
    skid = 0;
    if (dir > 0) {
        face = 0;
        if (vxf < 0) {                                  /* pushing against your momentum: skid */
            vxf += run ? SKID_RUN : SKID_WALK;
            if (vxf > 0) vxf = 0;
            skid = on_ground;
        } else if (vxf < top) {
            vxf += ACCEL;
            if (vxf > top) vxf = top;
        } else if (vxf > top) {                         /* let go of run while sprinting: ease down */
            vxf -= FRICTION;
            if (vxf < top) vxf = top;
        }
    } else if (dir < 0) {
        face = 1;
        if (vxf > 0) {
            vxf -= run ? SKID_RUN : SKID_WALK;
            if (vxf < 0) vxf = 0;
            skid = on_ground;
        } else if (vxf > -top) {
            vxf -= ACCEL;
            if (vxf < -top) vxf = (int16_t)-top;
        } else if (vxf < -top) {
            vxf += FRICTION;
            if (vxf > -top) vxf = (int16_t)-top;
        }
    } else if (vxf > 0) {                               /* no input: friction, on the ground and in the air */
        vxf -= FRICTION;
        if (vxf < 0) vxf = 0;
    } else if (vxf < 0) {
        vxf += FRICTION;
        if (vxf > 0) vxf = 0;
    }

    /* ---- the P-meter (CODE_00D96A): +2 a frame running flat-out on the ground, -1 otherwise */
    if (on_ground) {
        if (run && dir && absv(vxf) >= P_FAST && !skid) {
            pmeter = (uint8_t)(pmeter + 2);
            if (pmeter > P_FULL) pmeter = P_FULL;
        } else if (pmeter) {
            pmeter--;
        }
    }

    /* ---- jump (DATA_00D2BD: faster = higher) and gravity (DATA_00D7A5 / DATA_00D7AF) */
    if ((arc_press & J_A) && on_ground) {
        d = absv(vxf) >> 10;                           /* (|speed| in SMW units) / 8 */
        vyf = jump_speed[d > 7 ? 7 : d];
        on_ground = 0;
        chain = 0;
        sound_effect();
    }
    if (powered && (arc_press & J_B)) throw_record();
    vyf += (k & J_A) ? GRAV_HELD : GRAV;
    if (vyf > FALL_MAX) vyf = FALL_MAX;

    /* ---- horizontal move + walls */
    y = py >> 4;
    acc = (uint16_t)pxs + (uint8_t)vxf;
    pxs = (uint8_t)acc;
    np = (int16_t)px + (int8_t)(vxf >> 8) + (int16_t)(acc >> 8);
    if (np < (int16_t)(cam << 4)) {
        np = (int16_t)(cam << 4);
        vxf = 0;
    }
    nx = np >> 4;
    if (vxf > 0 && (solid(nx + PR, y + PT + 1) || solid(nx + PR, y + 8) || solid(nx + PR, y + PB - 1))) {
        nx = (int16_t)(((nx + PR) & ~7) - PR - 1);
        np = (int16_t)(nx << 4);
        vxf = 0;
        pxs = 0;
    } else if (vxf < 0 && (solid(nx + PL, y + PT + 1) || solid(nx + PL, y + 8) || solid(nx + PL, y + PB - 1))) {
        nx = (int16_t)(((nx + PL) | 7) + 1 - PL);
        np = (int16_t)(nx << 4);
        vxf = 0;
        pxs = 0;
    }
    px = (uint16_t)np;
    x = (int16_t)(px >> 4);

    /* ---- vertical move + floors, ceilings, $ blocks and hidden blocks */
    acc = (uint16_t)pys + (uint8_t)vyf;
    pys = (uint8_t)acc;
    py += (int8_t)(vyf >> 8) + (int16_t)(acc >> 8);
    ny = py >> 4;
    on_ground = 0;
    if (vyf >= 0) {
        if (solid(x + PL + 1, ny + PB + 1) || solid(x + PR - 1, ny + PB + 1)) {
            ny = (int16_t)(((ny + PB + 1) & ~7) - PB - 1);
            py = (int16_t)(ny << 4);
            vyf = 0;
            pys = 0;
            on_ground = 1;
            chain = 0;
        }
    } else if (ny + PT >= 0) {
        uint8_t htx = (uint8_t)((x + 8) >> 3), hty = (uint8_t)((ny + PT) >> 3), c;
        if (tile_at(x + 8, ny + PT) == T_SKY && (c = block_content(htx, hty, F_HID)) != 0xFF) {
            set_tile(htx, hty, T_USED);                 /* a hidden block appears where you hit your head */
            give(htx, hty, c);
            ny = (int16_t)((((ny + PT) | 7) + 1) - PT);
            py = (int16_t)(ny << 4);
            vyf = 0;
        } else if (solid(x + 8, ny + PT) || solid(x + PL + 1, ny + PT) || solid(x + PR - 1, ny + PT)) {
            int16_t hx = x + 8;
            if (!solid(hx, ny + PT)) hx = solid(x + PL + 1, ny + PT) ? x + PL + 1 : x + PR - 1;
            bump((uint8_t)(hx >> 3), (uint8_t)((ny + PT) >> 3));
            ny = (int16_t)((((ny + PT) | 7) + 1) - PT);
            py = (int16_t)(ny << 4);
            vyf = 0;
        }
    }
    grab_records();
    if (vxf || !on_ground) anim = (uint8_t)(anim + 1 + (absv(vxf) >> 11));
    if (inv) inv--;
    if (cam + 64 < (uint16_t)x && cam < (uint16_t)lv_end * 8 - 160) {
        cam = (uint16_t)x - 64;
        if (cam > (uint16_t)lv_end * 8 - 160) cam = (uint16_t)lv_end * 8 - 160;
    }
    /* the midway gate: save your place, and it powers you up like SMW's */
    if (mid && !mid_hit && x + 8 >= (int16_t)mid * 8) {
        mid_hit = 1;
        set_tile((uint8_t)(mid + 1), 10, T_SKY);       /* the tape breaks */
        if (!powered) powered = 1;
        add(500);
        sound_chime();
    }
    {
        uint8_t n = pmeter >= P_FULL ? 4 : (uint8_t)(pmeter / 0x25);
        if (n != pm_shown || n == 4) dirty = 1;
    }
#ifdef ARC_TEST
    vb_probe[0] = (uint8_t)px; vb_probe[1] = (uint8_t)(px >> 8);
    vb_probe[2] = (uint8_t)py; vb_probe[3] = (uint8_t)((uint16_t)py >> 8);
    vb_probe[4] = (uint8_t)vxf; vb_probe[5] = (uint8_t)((uint16_t)vxf >> 8);
    vb_probe[6] = (uint8_t)vyf; vb_probe[7] = (uint8_t)((uint16_t)vyf >> 8);
    vb_probe[8] = on_ground; vb_probe[9] = pmeter; vb_probe[10] = (uint8_t)cam; vb_probe[11] = (uint8_t)(cam >> 8);
    vb_probe[12] = stage; vb_probe[13] = lives; vb_probe[14] = mid_hit; vb_probe[15] = powered;
#endif
}

static void draw_viper(void) {
    uint8_t base = skid ? 31 : !on_ground ? 8 : (vxf && (anim & 8)) ? 4 : 0;
    if (inv & 4) {
        big(SP_V, 0, 0, 0, -32, -32);
        return;
    }
    big(SP_V, base, powered ? PAL_VGOLD : PAL_V, face, scr(px >> 4), py >> 4);
}

/* ---------------------------------------------------------------- goons, shells, items, records */
static uint8_t hurt(void) {
    if (inv) return 0;
    if (powered) {
        powered = 0;
        inv = 90;
        sound_effect();
        return 0;
    }
    return 1;
}

/* score for the n-th thing in a row (stomps, or goons hit by one shell); the 9th and on are 1UPs */
static void chain_score(uint8_t n, uint16_t wx, uint8_t wy) {
    if (n < 8) add(chain_pts[n]);
    else one_up();
    pop_t = 16;
    pop_x = wx + 4;
    pop_y = wy;
}

static void hide_goon(uint8_t i) {
    big((uint8_t)(SP_G + i * 4), 0, PAL_GOON, 0, -32, -32);
    small((uint8_t)(SP_WING + i), 0, 0, -16, -16);
}

static uint8_t goons(void) {
    uint8_t i, j, dead = 0, pal, tile, landed;
    int16_t gx, gy, vxp, vyp, sx;
    for (i = 0; i < NG; i++) {
        if (!gost[i]) continue;
        sx = scr(gox[i]);
        if (sx < -24 || goy[i] > 140 || (gost[i] == G_SLIDE && sx > 200)) {
            gost[i] = G_OFF;
            hide_goon(i);
            continue;
        }
        if (gost[i] == G_FLAT || gost[i] == G_KO) {     /* squashed / knocked out */
            got[i]++;
            if (gost[i] == G_KO) {
                goy[i] = (uint8_t)(goy[i] + (got[i] < 8 ? -2 : 3));
                if (goy[i] > 140) got[i] = 40;
            }
            if (got[i] > 24) {
                gost[i] = G_OFF;
                hide_goon(i);
            } else {
                big((uint8_t)(SP_G + i * 4), gost[i] == G_FLAT ? 23 : 12, gtype[i] == 1 ? PAL_HAT : PAL_GOON,
                    0, (gost[i] == G_FLAT || (!(got[i] & 2) && goy[i] < 120)) ? sx : -32, goy[i]);
            }
            continue;
        }
        if (sx > 168) continue;                         /* not on stage yet */
        gx = (int16_t)gox[i];
        gy = goy[i];
        /* walking (or a kicked shell sliding at 2 px a frame, bouncing off walls) */
        if (gost[i] == G_SLIDE) {
            if (godir[i]) {
                if (solid(gx + 1, gy + 12) || gx < 2) godir[i] = 0;
                else gox[i] -= 2;
            } else {
                if (solid(gx + 15, gy + 12)) godir[i] = 1;
                else gox[i] += 2;
            }
        } else if (gost[i] == G_WALK && ((frame & 1) || loops)) {
            if (godir[i]) {
                if (solid(gx + 2, gy + 8) || gx < 1) godir[i] = 0;
                else gox[i]--;
            } else {
                if (solid(gx + 14, gy + 8)) godir[i] = 1;
                else gox[i]++;
            }
        }
        gx = (int16_t)gox[i];
        landed = 0;
        if (govy[i] < 0 || (!solid(gx + 4, gy + 16) && !solid(gx + 11, gy + 16))) {
            if (govy[i] < 4) govy[i]++;
            goy[i] = (uint8_t)(goy[i] + govy[i]);
        } else {
            govy[i] = 0;
            goy[i] = (uint8_t)((goy[i] + 4) & ~7);
            landed = 1;
        }
        got[i]++;
        /* hoppers spring every half second, like SMW's bouncing paratroopas */
        if (gtype[i] == 2 && gost[i] == G_WALK && landed && (got[i] & 31) == 0) govy[i] = -5;
        /* a sliding shell takes out the goons in its path, scoring a chain */
        if (gost[i] == G_SLIDE) {
            for (j = 0; j < NG; j++) {
                if (j == i || (gost[j] != G_WALK && gost[j] != G_SHELL)) continue;
                vxp = (int16_t)gox[j] - gx;
                vyp = (int16_t)goy[j] - (int16_t)goy[i];
                if (vxp > -12 && vxp < 12 && vyp > -12 && vyp < 12) {
                    gost[j] = G_KO;
                    got[j] = 0;
                    chain_score(gchain[i], gox[j], goy[j]);
                    if (gchain[i] < 9) gchain[i]++;
                    sound_effect();
                }
            }
        }
        /* the player */
        vxp = (int16_t)(px >> 4) - gx;
        vyp = (py >> 4) - (int16_t)goy[i];
        if (vxp > -12 && vxp < 12 && vyp > -15 && vyp < 13) {
            if (gost[i] == G_SHELL) {
                /* touch a resting hat to kick it away from you (SMB3) */
                gost[i] = G_SLIDE;
                godir[i] = vxp > 0 ? 1 : 0;
                gchain[i] = 0;
                got[i] = 0;
                gox[i] = (uint16_t)(godir[i] ? gx - 4 : gx + 4);
                add(400);
                sound_effect();
            } else if (vyf > 0 && vyp < -6) {
                /* a stomp: bounce higher if A is held (BoostMarioSpeed), and chain the score */
                vyf = (arc_keys & J_A) ? STOMP_HELD : STOMP;
                pys = 0;
                chain_score(chain, gox[i], goy[i]);
                if (chain < 9) chain++;
                if (gost[i] == G_SLIDE) {
                    gost[i] = G_SHELL;                  /* stop a moving shell */
                } else if (gtype[i] == 1) {
                    gost[i] = G_SHELL;                  /* orange hat: the hat stays behind */
                    govy[i] = 0;
                } else {
                    gost[i] = G_FLAT;
                }
                got[i] = 0;
                sound_effect();
            } else if (gost[i] == G_SLIDE && got[i] < 12) {
                /* just kicked: give Viper a moment to get clear */
            } else if (hurt()) {
                dead = 1;
            }
        }
        /* draw */
        pal = gtype[i] == 1 ? PAL_HAT : gtype[i] == 2 ? PAL_HOP : PAL_GOON;
        if (gost[i] == G_SHELL || gost[i] == G_SLIDE) {
            big((uint8_t)(SP_G + i * 4), 27, PAL_HAT, gost[i] == G_SLIDE && (frame & 4), sx, goy[i]);
            small((uint8_t)(SP_WING + i), 0, 0, -16, -16);
        } else {
            tile = (got[i] & 16) ? 16 : 12;
            big((uint8_t)(SP_G + i * 4), tile, pal, godir[i] ? 0 : 1, sx, goy[i]);
            if (gtype[i] == 2) small((uint8_t)(SP_WING + i), 36, PAL_HOP, sx + 4, (int16_t)goy[i] - 4 + ((frame & 8) ? 1 : 0));
        }
    }
    return dead;
}

static void item(void) {
    int16_t x, y, dx, dy;
    if (!it_on) {
        small(SP_ITEM, 21, PAL_ITEM, -16, -16);
        return;
    }
    x = (int16_t)it_x;
    y = it_y;
    if (it_dir) {
        if (solid(x + 8, y + 4)) it_dir = 0;
        else it_x++;
    } else {
        if (solid(x - 1, y + 4)) it_dir = 1;
        else it_x--;
    }
    if (!solid((int16_t)it_x + 4, y + 8)) {
        if (it_vy < 3) it_vy++;
        it_y = (uint8_t)(it_y + it_vy);
    } else {
        it_vy = 0;
        it_y = (uint8_t)(it_y & ~7);
    }
    if (it_y > 140 || scr(it_x) < -8) it_on = 0;
    dx = (int16_t)(px >> 4) + 8 - (int16_t)it_x - 4;
    dy = (py >> 4) + 8 - (int16_t)it_y - 4;
    if (dx > -10 && dx < 10 && dy > -12 && dy < 12) {
        it_on = 0;
        if (it_kind) {
            one_up();
        } else {
            powered = 1;
            add(1000);
            sound_chime();
        }
    }
    if (it_kind) small(SP_ITEM, 35, PAL_1UP, scr(it_x), it_y);
    else small(SP_ITEM, 21, PAL_ITEM, scr(it_x), it_y);
}

static void records(void) {
    uint8_t i, j;
    int16_t x, y, dx, dy;
    for (i = 0; i < 2; i++) {
        if (!sh_on[i]) {
            small((uint8_t)(SP_SHOT + i), 20, PAL_ITEM, -16, -16);
            continue;
        }
        sh_t[i]++;
        sh_x[i] = (uint16_t)(sh_x[i] + sh_vx[i]);
        if (sh_vy[i] < 4) sh_vy[i]++;
        sh_y[i] = (uint8_t)(sh_y[i] + sh_vy[i]);
        x = (int16_t)sh_x[i];
        y = sh_y[i];
        if (solid(x + 4, y + 7)) {
            sh_y[i] = (uint8_t)((sh_y[i] & ~7) - 1);
            sh_vy[i] = -4;
        }
        if (solid(x + 4, y + 3) || sh_t[i] > 90 || y > 136 || scr(sh_x[i]) > 164 || scr(sh_x[i]) < -8) {
            sh_on[i] = 0;
            continue;
        }
        for (j = 0; j < NG; j++) {
            if (gost[j] != G_WALK && gost[j] != G_SHELL && gost[j] != G_SLIDE) continue;
            dx = x + 4 - (int16_t)gox[j] - 8;
            dy = y + 4 - (int16_t)goy[j] - 8;
            if (dx > -9 && dx < 9 && dy > -9 && dy < 9) {
                gost[j] = G_KO;
                got[j] = 0;
                sh_on[i] = 0;
                add(200);
                sound_effect();
                break;
            }
        }
        small((uint8_t)(SP_SHOT + i), (sh_t[i] & 4) ? 20 : 22, PAL_ITEM, scr(sh_x[i]), sh_y[i]);
    }
}

static void popper(void) {
    if (!pop_t) {
        small(SP_POP, 22, PAL_ITEM, -16, -16);
        return;
    }
    pop_t--;
    if (pop_t > 10) pop_y -= 2;
    small(SP_POP, pop_t & 2 ? 22 : 20, PAL_ITEM, scr(pop_x), pop_y);
}

/* ---------------------------------------------------------------- stages */
static void stage_start(void) {
    uint8_t i;
    DISPLAY_OFF;
    lv = levels[stage];
    goal = 0;
    mid = 0;
    lv_end = 0;
    {
        const uint8_t *f = lv;
        while (f[0] != F_END) {
            if (f[0] == F_GOAL) goal = f[1];
            if (f[0] == F_MID) mid = f[1];
            f += 4;
        }
        lv_end = f[1];
    }
    cam = 0;
    next_col = 0;
    for (i = 0; i < NG; i++) gost[i] = G_OFF;
    it_on = 0;
    sh_on[0] = sh_on[1] = 0;
    pop_t = 0;
    mc_tx = 0xFF;
    memset(shadow_OAM, 0, 160);
    move_bkg(0, 0);
    stream();
#ifdef VB_TEST_GOAL
    while ((uint16_t)next_col * 8 < (uint16_t)goal * 8 - 40) {
        cam += 8;
        stream();
    }
    for (i = 0; i < NG; i++) gost[i] = G_OFF;
    move_bkg((uint8_t)cam, 0);
    px = (uint16_t)((cam + 24) << 4);
#else
#ifdef VB_TEST_X
    mid = VB_TEST_X;
    mid_hit = 1;
#endif
    if (mid_hit) {
        /* restart from the midway gate */
        while (cam + 48 < (uint16_t)mid * 8) {
            cam += 8;
            for (i = 0; i < NG; i++)                    /* free the slots of goons already scrolled past */
                if (gost[i] && gox[i] + 16 < cam) gost[i] = G_OFF;
            stream();
        }
        px = (uint16_t)(((uint16_t)mid * 8 + 8) << 4);
        /* keep the goons that are far enough ahead; the ones on top of the gate go */
        for (i = 0; i < NG; i++)
            if (gost[i] && gox[i] < (uint16_t)mid * 8 + 48) gost[i] = G_OFF;
        move_bkg((uint8_t)cam, 0);
    } else {
        px = (uint16_t)(24 << 4);
    }
#endif
    py = (int16_t)(104 << 4);
    vxf = vyf = 0;
    pxs = pys = 0;
    pmeter = 0;
    on_ground = 0;
    face = 0;
    inv = 0;
    chain = 0;
    strcpy(ui_text, "0-0 ");
    ui_text[0] = (char)('1' + (loops > 8 ? 8 : loops));
    ui_text[2] = (char)('1' + stage);
    strcat(ui_text, stage_name[stage]);
    arc_hud();
    arc_show();
    for (i = 0; i < 90; i++) {
        wait_vbl_done();
        draw_viper();
    }
    dirty = 1;
}

static void death(void) {
    int16_t y = py >> 4;
    int8_t v = -5;
    uint8_t t;
    sound_effect();
    for (t = 0; t < 80; t++) {
        wait_vbl_done();
        if (t > 20) {
            y += v;
            if ((t & 3) == 0 && v < 5) v++;
        }
        big(SP_V, 8, PAL_V, 0, scr(px >> 4), y);
    }
}

static uint8_t clear_stage(void) {
    uint8_t t;
    uint16_t y = (uint16_t)(py >> 4);
    add((uint16_t)(y < 40 ? 2000 : y < 80 ? 800 : 400));     /* grab it high, like SMW's goal tape */
    sound_chime();
    strcpy(ui_text, "GOT THE MONEY!");
    arc_hud();
    for (t = 0; t < 90; t++) {
        wait_vbl_done();
        if (t < 40 && (py >> 4) < 104) py += 32;
        big(SP_V, t & 8 ? 0 : 4, powered ? PAL_VGOLD : PAL_V, 0, scr(px >> 4), py >> 4);
    }
    mid_hit = 0;
    if (++stage >= NSTAGE) {
        stage = 0;
        if (loops < 250) loops++;
    }
    return 1;
}

uint16_t arcade_viper(void) BANKED {
    strcpy(ui_text, "VIPER BROS||A JUMP   B RUN|STOMP THE GOONS|GET TO THE MONEY||HIGH ");
    arc_num(gs.hi[2]);
    sound_song(SONG_VIPER);
    text_card(0);

    arc_screen();
    set_bkg_data(0, VB_BG_TILES, vb_bg);
    set_sprite_data(0, VB_SPR_TILES, vb_spr);
    set_bkg_palette(0, 4, vb_bgpal);
    set_sprite_palette(0, 7, vb_sprpal);
    score = 0;
    lives = 3;
    coins = 0;
    stage = loops = 0;
    powered = 0;
    frame = 0;
    mid_hit = 0;
    pm_shown = 0;
#ifdef VB_TEST_STAGE
    stage = VB_TEST_STAGE;
#endif
    stage_start();

    for (;;) {
        wait_vbl_done();
        arc_input();
        if (arc_pause()) break;
        if (arc_press & J_START) dirty = 1;
        frame++;
        move_bkg((uint8_t)cam, 0);
        stream();
        viper();
        draw_viper();
        if (goons() || (py >> 4) > 136) {
            death();
            powered = 0;
            if (!--lives) break;
            stage_start();
            continue;
        }
        item();
        records();
        popper();
        if (coins >= 100) {
            coins -= 100;
            one_up();
        }
        if (goal && (px >> 4) + 8 >= (uint16_t)goal * 8) {
            clear_stage();
            stage_start();
            continue;
        }
        if (dirty) hud();
    }
    arc_over(score, 2);
    return score;
}
