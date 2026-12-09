/* PILLMAN - a maze-chase cabinet (original game in the classic dot-eater mould).
 * Eat every BLUE pill in the maze. Four Narcs patrol it: Sarge chases you straight, Snitch cuts you off,
 * Shades works off Sarge, Rookie loses his nerve up close. Big pills turn them blue and edible.
 * Side tunnels wrap. START pauses, SELECT while paused quits.
 *
 * THE RULES ARE ARCADE PAC-MAN'S, as documented in "The Pac-Man Dossier" (Jamey Pittman):
 *  - scatter/chase waves on a per-level schedule (7/20/7/20/5/20/5 s then chase for good on level 1,
 *    tighter later); every switch, and every big pill, makes the Narcs turn around
 *  - speeds as a % of full speed (1.25 px/frame) per level: Pillman 80/90/100%, Narcs 75/85/95%,
 *    50-60% when blue, 40-50% in the side tunnels
 *  - Pillman stops for a frame on each pill and three on a big pill, so a chaser gains while you eat
 *  - cornering: Pillman may turn up to 3 px before or after a junction and cuts the corner diagonally
 *  - the house: each Narc leaves when its own pill counter is reached, or when you stop eating for 4 s;
 *    after you lose a life a shared counter takes over
 *  - "Elroy": Sarge speeds up when few pills are left (and keeps chasing during scatter)
 *  - blue time per level 6, 5, 4, 3, 2, 5, 2, 2, 1, 5, 2, 1, 1, 3, 1, 1, 0, 1, 0 s, ending in white flashes
 *  - Snitch's and Shades's targets carry the arcade's overflow quirk when you face up
 *  - bonus cash appears under the house twice a level (Pac-Man's fruit), 100 to 5000 points
 * The arcade maze holds 244 dots and this one 134, so every pill count is scaled by 134/244.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"
#include "lw/gen_arc_pill.h"

#define W 20
#define H 17
#define T_EMPTY 0
#define T_PILL 1
#define T_POWER 2
#define T_WALL 3
#define T_DOOR 4

#define D_R 0
#define D_L 1
#define D_U 2
#define D_D 3
#define D_NONE 0xFF

#define M_PEN 0
#define M_LEAVE 1
#define M_HUNT 2
#define M_EYES 3
#define M_ENTER 4

static const char maze_src[H][W + 1] = {
    "####################",
    "#....#........#....#",
    "#o##.#.##..##.#.##o#",
    "#..................#",
    "#.##.####..####.##.#",
    "#....#........#....#",
    "####.#        #.####",
    "####.# ##--## #.####",
    "T   .  #    #  .   T",
    "####.# ###### #.####",
    "####.#        #.####",
    "####.# ###### #.####",
    "#..................#",
    "#o##.###.##.###.##o#",
    "#..................#",
    "#.......#..#.......#",
    "####################",
};
static const int8_t ddx[4] = {1, -1, 0, 0};
static const int8_t ddy[4] = {0, 0, -1, 1};
static const uint8_t corner_x[4] = {18, 1, 18, 1};
static const uint8_t corner_y[4] = {0, 0, 16, 16};
static const uint8_t pen_x[4] = {72, 64, 72, 80};
static const uint8_t pen_y[4] = {48, 64, 64, 64};
static const uint8_t power_x[4] = {1, 18, 1, 18};
static const uint8_t power_y[4] = {2, 2, 13, 13};
static const uint16_t pts[4] = {200, 400, 800, 1600};

/* ---------------------------------------------------------------- the arcade tables */
/* speed in 1/256 px per frame; 100% = 1.25 px/frame = 320. Rows: level 1, 2-4, 5-20, 21+ */
static const uint16_t sp_pill[4] = {256, 288, 320, 288};
static const uint16_t sp_pill_fr[4] = {288, 304, 320, 320};
static const uint16_t sp_narc[4] = {240, 272, 304, 304};
static const uint16_t sp_narc_fr[4] = {160, 176, 192, 192};
static const uint16_t sp_tunnel[4] = {128, 144, 160, 160};
static const uint16_t sp_elroy1[4] = {256, 288, 320, 320};
static const uint16_t sp_elroy2[4] = {272, 304, 336, 336};
/* scatter/chase waves, frames: S C S C S C S (C forever after) */
static const uint16_t waves[3][7] = {
    {420, 1200, 420, 1200, 300, 1200, 300},
    {420, 1200, 420, 1200, 300, 61980u, 1},
    {300, 1200, 300, 1200, 300, 62220u, 1},
};
static const uint8_t fright_s[19] = {6, 5, 4, 3, 2, 5, 2, 2, 1, 5, 2, 1, 1, 3, 1, 1, 0, 1, 0};
static const uint8_t flashes[19] = {5, 5, 5, 5, 5, 5, 5, 5, 3, 5, 5, 3, 3, 5, 3, 3, 0, 3, 0};
/* Elroy 1 pills-left thresholds (arcade 20, 30, 40x3, 50x3, 60x3, 80x3, 100x4, 120), scaled to 134 pills */
static const uint8_t elroy_left[19] = {11, 16, 22, 22, 22, 27, 27, 27, 33, 33, 33, 44, 44, 44, 55, 55, 55, 55, 66};
static const uint16_t bonus_pts[13] = {100, 300, 500, 500, 700, 700, 1000, 1000, 2000, 2000, 3000, 3000, 5000};
/* house: personal pill limits for Snitch, Shades, Rookie (arcade L1 0/30/60, L2 0/0/50, then 0) */
static const uint8_t house_lim[3][3] = {{0, 16, 33}, {0, 0, 27}, {0, 0, 0}};
/* after a lost life: shared counter releases at 7/17/32 arcade dots */
static const uint8_t house_global[3] = {4, 9, 18};
#define BONUS_AT1 38          /* arcade: 70 and 170 dots eaten */
#define BONUS_AT2 93
#define BONUS_X 72
#define BONUS_Y 80

static uint8_t cell[H][W];
static uint8_t pills, eaten, lives, level, dirty, streak, frame, extra, li;
static uint16_t score, fright, mode_t;
static uint8_t wave, chase;                /* chase: 0 scatter, 1 chase */
static uint8_t mx, my, mdir, mwant, mstall; /* pillman */
static uint16_t macc;
static uint8_t gx[4], gy[4], gdir[4], gmode[4], gfr[4];
static uint16_t gacc[4];
static uint8_t dotc[4], global_house, gdots;
static uint16_t idle_t, bonus_t;

static uint8_t near(uint8_t a, uint8_t b, uint8_t r) {
    return (uint8_t)(a - b + r) <= (uint8_t)(r + r);
}

static void add(uint16_t v) {
    uint16_t before = score;
    if (score < 60000u) score += v;
    if (!extra && before < 5000 && score >= 5000) {
        extra = 1;
        if (lives < 9) lives++;
        sound_chime();
    }
    dirty = 1;
}

static void hud(void) {
    strcpy(ui_text, "");
    arc_num(score);
    strcat(ui_text, " x0 LV00");
    ui_text[7] = (char)('0' + lives);
    ui_text[11] = (char)('0' + (level + 1) / 10 % 10);
    ui_text[12] = (char)('0' + (level + 1) % 10);
    arc_hud();
    dirty = 0;
}

static void build(void) {
    uint8_t x, y, t;
    char c;
    pills = 0;
    for (y = 0; y < H; y++) {
        for (x = 0; x < W; x++) {
            c = maze_src[y][x];
            t = c == '#' ? T_WALL : c == '-' ? T_DOOR : c == '.' ? T_PILL : c == 'o' ? T_POWER : T_EMPTY;
            if (t == T_PILL || t == T_POWER) pills++;
            cell[y][x] = t;
        }
        set_bkg_tiles(0, y, W, 1, cell[y]);
    }
    eaten = 0;
}

static uint8_t open_cell(uint8_t cx, uint8_t cy, uint8_t d, uint8_t door) {
    uint8_t nx = (uint8_t)((cx + ddx[d] + W) % W), ny = (uint8_t)(cy + ddy[d]), t;
    if (ny >= H) return 0;
    t = cell[ny][nx];
    if (t == T_WALL) return 0;
    if (t == T_DOOR && !door) return 0;
    return 1;
}

static uint8_t sx_, sy_;
static void step(uint8_t d) {
    if (d == D_R) sx_ = sx_ >= 159 ? 0 : (uint8_t)(sx_ + 1);
    else if (d == D_L) sx_ = sx_ ? (uint8_t)(sx_ - 1) : 159;
    else if (d == D_U) sy_--;
    else sy_++;
}

/* whole steps this frame from a speed (1/256 px) and its accumulator */
static uint8_t steps_for(uint16_t speed, uint8_t who) {
    uint16_t a = (who == 4 ? macc : gacc[who]) + speed;
    uint8_t n = (uint8_t)(a >> 8);
    a &= 0xFF;
    if (who == 4) macc = a;
    else gacc[who] = a;
    return n;
}

static void reset_actors(void) {
    uint8_t i;
    mx = 72;
    my = 96;
    mdir = D_L;
    mwant = D_L;
    mstall = 0;
    macc = 0;
    for (i = 0; i < 4; i++) {
        gx[i] = pen_x[i];
        gy[i] = pen_y[i];
        gdir[i] = D_L;
        gmode[i] = i ? M_PEN : M_HUNT;
        gfr[i] = 0;
        gacc[i] = 0;
    }
    fright = 0;
    mode_t = 0;
    wave = 0;
    chase = 0;
    idle_t = 0;
    bonus_t = 0;
}

static void reverse_hunters(void) {
    uint8_t i;
    for (i = 0; i < 4; i++)
        if (gmode[i] == M_HUNT) gdir[i] ^= 1;
}

/* the Narc next in line to leave the house */
static uint8_t house_next(void) {
    uint8_t i;
    for (i = 1; i < 4; i++)
        if (gmode[i] == M_PEN) return i;
    return 0;
}

static void house_pill(void) {
    uint8_t n = house_next();
    idle_t = 0;
    if (!n) return;
    if (global_house) {
        gdots++;
        if (gdots >= house_global[n - 1]) gmode[n] = M_LEAVE;
        if (n == 3 && gdots >= house_global[2]) global_house = 0;
        return;
    }
    dotc[n]++;
}

static void house_update(void) {
    uint8_t n = house_next(), row = level > 1 ? 2 : level;
    if (!n) return;
    if (!global_house && dotc[n] >= house_lim[row][n - 1]) {
        gmode[n] = M_LEAVE;
        return;
    }
    /* stop eating for 4 s (3 s from level 5) and the next one comes out anyway */
    if (++idle_t > (level >= 4 ? 180 : 240)) {
        idle_t = 0;
        gmode[n] = M_LEAVE;
    }
}

static void eat(uint8_t cx, uint8_t cy) {
    uint8_t t = cell[cy][cx], i, lv;
    if (t != T_PILL && t != T_POWER) return;
    cell[cy][cx] = T_EMPTY;
    set_bkg_tile_xy(cx, cy, T_EMPTY);
    pills--;
    eaten++;
    house_pill();
    if (eaten == BONUS_AT1 || eaten == BONUS_AT2) bonus_t = 570;   /* 9.5 s */
    if (t == T_PILL) {
        mstall = 1;
        add(10);
        if ((pills & 3) == 0) sound_effect();
        return;
    }
    mstall = 3;
    add(50);
    lv = level > 18 ? 18 : level;
    fright = (uint16_t)fright_s[lv] * 60;
    streak = 0;
    reverse_hunters();                         /* a big pill always turns them, blue time or not */
    for (i = 0; i < 4; i++)
        if (gmode[i] == M_HUNT && fright) gfr[i] = 1;
    sound_chime();
}

static void move_pillman(void) {
    uint8_t k = arc_keys, n, cx, cy, horiz;
    int8_t off;
    if (k & J_RIGHT) mwant = D_R;
    else if (k & J_LEFT) mwant = D_L;
    else if (k & J_UP) mwant = D_U;
    else if (k & J_DOWN) mwant = D_D;
    if (mstall) {                              /* chewing */
        mstall--;
        return;
    }
    n = steps_for(fright ? sp_pill_fr[li] : sp_pill[li], 4);
    while (n--) {
        horiz = mdir < 2;
        /* nearest cell centre, and how far we are from it along the way we're going */
        cx = (uint8_t)((mx + 4) >> 3);
        cy = (uint8_t)((my + 4) >> 3);
        if (cx >= W) cx = 0;
        eat(cx, cy);
        if (mwant == (mdir ^ 1)) {
            mdir = mwant;                      /* reversing is always allowed */
        } else if (mwant != mdir && ((mwant < 2) != horiz)) {
            /* cornering: a perpendicular turn up to 3 px either side of the centre */
            off = (int8_t)(horiz ? (int8_t)mx - (int8_t)(cx << 3) : (int8_t)my - (int8_t)(cy << 3));
            if (off >= -3 && off <= 3 && open_cell(cx, cy, mwant, 0)) mdir = mwant;
        }
        horiz = (uint8_t)(mdir < 2);
        /* walls: stop at the centre of a cell when the way ahead is shut */
        if (!(mx & 7) && !(my & 7) && !open_cell((uint8_t)(mx >> 3), (uint8_t)(my >> 3), mdir, 0)) return;
        sx_ = mx;
        sy_ = my;
        step(mdir);
        /* cut the corner: drift back onto the lane's centre line while moving */
        if (horiz) {
            if (sy_ & 7) sy_ = (uint8_t)((sy_ & 7) < 4 ? sy_ - 1 : sy_ + 1);
        } else {
            if (sx_ & 7) sx_ = (uint8_t)((sx_ & 7) < 4 ? sx_ - 1 : sx_ + 1);
        }
        mx = sx_;
        my = sy_;
    }
}

/* the Narcs: choose at each cell, never reversing unless boxed in */
static int8_t tgt_x, tgt_y;
static void target(uint8_t i) {
    int8_t pcx = (int8_t)(mx >> 3), pcy = (int8_t)(my >> 3), dx, dy, ax, ay;
    if (gmode[i] == M_EYES) {
        tgt_x = 9;
        tgt_y = 6;
        return;
    }
    /* Elroy keeps hunting through scatter */
    if (!chase && !(i == 0 && pills <= elroy_left[level > 18 ? 18 : level])) {
        tgt_x = (int8_t)corner_x[i];
        tgt_y = (int8_t)corner_y[i];
        return;
    }
    /* "4 ahead" (and Shades's "2 ahead") are also 4 (2) to the left when facing up: the arcade quirk */
    ax = (int8_t)ddx[mdir];
    ay = (int8_t)ddy[mdir];
    if (mdir == D_U) ax = -1;
    if (i == 0) {
        tgt_x = pcx;
        tgt_y = pcy;
    } else if (i == 1) {
        tgt_x = (int8_t)(pcx + ax * 4);
        tgt_y = (int8_t)(pcy + ay * 4);
    } else if (i == 2) {
        dx = (int8_t)(pcx + ax * 2);
        dy = (int8_t)(pcy + ay * 2);
        tgt_x = (int8_t)(dx * 2 - (int8_t)(gx[0] >> 3));
        tgt_y = (int8_t)(dy * 2 - (int8_t)(gy[0] >> 3));
    } else {
        dx = (int8_t)(pcx - (int8_t)(gx[3] >> 3));
        dy = (int8_t)(pcy - (int8_t)(gy[3] >> 3));
        if ((int16_t)dx * dx + (int16_t)dy * dy > 64) {
            tgt_x = pcx;
            tgt_y = pcy;
        } else {
            tgt_x = (int8_t)corner_x[3];
            tgt_y = (int8_t)corner_y[3];
        }
    }
}

static const uint8_t order[4] = {D_U, D_L, D_D, D_R};

static void choose(uint8_t i) {
    uint8_t cx = (uint8_t)(gx[i] >> 3), cy = (uint8_t)(gy[i] >> 3), d, best = D_NONE, r;
    int16_t bd = 0x7FFF, dd, ax, ay;
    if (gfr[i] && gmode[i] == M_HUNT) {
        r = (uint8_t)(arc_rand() & 3);
        for (d = 0; d < 4; d++) {
            uint8_t e = (uint8_t)((r + d) & 3);
            if (e == (gdir[i] ^ 1)) continue;
            if (open_cell(cx, cy, e, 0)) {
                gdir[i] = e;
                return;
            }
        }
        gdir[i] ^= 1;
        return;
    }
    target(i);
    for (d = 0; d < 4; d++) {
        uint8_t e = order[d];
        if (e == (gdir[i] ^ 1)) continue;
        if (!open_cell(cx, cy, e, 0)) continue;
        ax = (int16_t)((int8_t)(cx + ddx[e]) - tgt_x);
        ay = (int16_t)((int8_t)(cy + ddy[e]) - tgt_y);
        dd = (int16_t)(ax * ax + ay * ay);
        if (dd < bd) {
            bd = dd;
            best = e;
        }
    }
    gdir[i] = best == D_NONE ? (uint8_t)(gdir[i] ^ 1) : best;
}

static void move_one(uint8_t i) {
    if (gmode[i] == M_PEN) {
        if (frame & 1) gy[i] = (uint8_t)(pen_y[i] + ((frame >> 4) & 1 ? 2 : 0));
        return;
    }
    if (gmode[i] == M_LEAVE) {
        if (gx[i] < 72) gx[i]++;
        else if (gx[i] > 72) gx[i]--;
        else if (gy[i] > 48) gy[i]--;
        else {
            gmode[i] = M_HUNT;
            gdir[i] = D_L;
        }
        return;
    }
    if (gmode[i] == M_ENTER) {
        if (gy[i] < 64) gy[i]++;
        else gmode[i] = M_LEAVE;
        return;
    }
    if (!(gx[i] & 7) && !(gy[i] & 7)) {
        if (gmode[i] == M_EYES && gx[i] == 72 && gy[i] == 48) {
            gmode[i] = M_ENTER;
            gfr[i] = 0;
            return;
        }
        choose(i);
    }
    sx_ = gx[i];
    sy_ = gy[i];
    step(gdir[i]);
    gx[i] = sx_;
    gy[i] = sy_;
}

static uint16_t narc_speed(uint8_t i) {
    uint8_t lv = level > 18 ? 18 : level;
    if (gmode[i] == M_PEN || gmode[i] == M_LEAVE || gmode[i] == M_ENTER) return 256;
    if (gfr[i]) return sp_narc_fr[li];
    if (gy[i] == 64 && (gx[i] < 32 || gx[i] >= 128)) return sp_tunnel[li];   /* the side tunnels */
    if (i == 0 && pills <= elroy_left[lv] / 2) return sp_elroy2[li];
    if (i == 0 && pills <= elroy_left[lv]) return sp_elroy1[li];
    return sp_narc[li];
}

static void freeze(uint8_t n) {
    while (n--) wait_vbl_done();
}

static uint8_t narcs(void) {
    uint8_t i, n, hit = 0;
    for (i = 0; i < 4; i++) {
        n = gmode[i] == M_EYES ? 2 : steps_for(narc_speed(i), i);
        while (n--) move_one(i);
        if (gmode[i] == M_HUNT && near(mx, gx[i], 5) && near(my, gy[i], 5)) {
            if (gfr[i]) {
                gfr[i] = 0;
                gmode[i] = M_EYES;
                add(pts[streak]);
                if (streak < 3) streak++;
                sound_chime();
                freeze(20);                     /* the arcade's beat while the points show */
            } else {
                hit = 1;
            }
        }
    }
    return hit;
}

static void draw(void) {
    uint8_t i, tile, pal;
    uint16_t flash_from = (uint16_t)flashes[level > 18 ? 18 : level] * 28;
    tile = (frame & 8) ? 4 : mdir;
    arc_spr(0, tile, 0, (uint8_t)(mx + 8), (uint8_t)(my + 16));
    for (i = 0; i < 4; i++) {
        pal = (uint8_t)(i + 1);
        if (gmode[i] == M_EYES || gmode[i] == M_ENTER) {
            tile = 7;
        } else {
            tile = (frame & 8) ? 5 : 6;
            if (gfr[i] && gmode[i] == M_HUNT) pal = (fright < flash_from && (frame & 16)) ? 7 : 5;
        }
        arc_spr((uint8_t)(1 + i), tile, pal, (uint8_t)(gx[i] + 8), (uint8_t)(gy[i] + 16));
    }
    if (bonus_t) arc_spr(5, 8, 6, BONUS_X + 8, BONUS_Y + 16);
    else arc_spr(5, 0, 0, 0, 0);
}

static void bonus(void) {
    if (!bonus_t) return;
    bonus_t--;
    if (near(mx, BONUS_X, 5) && near(my, BONUS_Y, 5)) {
        add(bonus_pts[level > 12 ? 12 : level]);
        bonus_t = 0;
        sound_chime();
    }
}

static void blink_power(void) {
    uint8_t i;
    if (frame & 15) return;
    for (i = 0; i < 4; i++) {
        if (cell[power_y[i]][power_x[i]] != T_POWER) continue;
        set_bkg_tile_xy(power_x[i], power_y[i], (frame & 16) ? T_POWER : T_EMPTY);
    }
}

static void timers(void) {
    uint8_t i, row = level == 0 ? 0 : level < 4 ? 1 : 2;
    house_update();
    if (fright) {                              /* blue time pauses the wave clock */
        fright--;
        if (!fright)
            for (i = 0; i < 4; i++) gfr[i] = 0;
        return;
    }
    if (wave >= 7) return;                     /* chase for good */
    if (++mode_t >= waves[row][wave]) {
        mode_t = 0;
        wave++;
        chase = (uint8_t)(wave & 1);
        reverse_hunters();
    }
}

static void pause_frames(uint8_t n) {
    while (n--) wait_vbl_done();
}

static void dying(void) {
    uint8_t t, i;
    for (i = 1; i < 6; i++) arc_spr(i, 0, 0, 0, 0);
    sound_effect();
    for (t = 0; t < 72; t++) {
        wait_vbl_done();
        if (t > 56) arc_spr(0, 0, 0, 0, 0);
        else arc_spr(0, (uint8_t)((t >> 3) & 3), 0, (uint8_t)(mx + 8), (uint8_t)(my + 16));
    }
}

static void level_clear(void) {
    static const uint16_t flash[4] = {0, 0, 0, 0x7FFF};
    uint8_t t;
    for (t = 1; t < 6; t++) arc_spr(t, 0, 0, 0, 0);
    sound_chime();
    for (t = 0; t < 8; t++) {
        pause_frames(10);
        set_bkg_palette(0, 1, (t & 1) ? pill_bgpal : flash);
    }
    set_bkg_palette(0, 1, pill_bgpal);
    add(500);
}

static void new_level(void) {
    uint8_t i;
    li = level == 0 ? 0 : level < 4 ? 1 : level < 20 ? 2 : 3;
    build();
    for (i = 0; i < 4; i++) dotc[i] = 0;
    global_house = 0;
    gdots = 0;
    reset_actors();
}

uint16_t arcade_pill(void) BANKED {
    strcpy(ui_text, "PILLMAN||EAT THE BLUE PILLS|DODGE THE NARCS|BIG PILLS FLIP|THE SCRIPT||HIGH ");
    arc_num(gs.hi[1]);
    text_card(0);

    arc_screen();
    set_bkg_data(0, PILL_BG_TILES, pill_bg);
    set_sprite_data(0, PILL_SPR_TILES, pill_spr);
    set_bkg_palette(0, 1, pill_bgpal);
    set_sprite_palette(0, 8, pill_sprpal);
    score = 0;
    lives = 3;
    level = 0;
    extra = 0;
    frame = 0;
#ifdef PILL_TEST_LEVEL
    level = PILL_TEST_LEVEL;
#endif
    new_level();
    hud();
    arc_show();
    pause_frames(60);

    for (;;) {
        wait_vbl_done();
        arc_input();
        if (arc_pause()) break;
        if (arc_press & J_START) dirty = 1;
        frame++;
        move_pillman();
        if (narcs()) {
            dying();
            lives--;
            dirty = 1;
            if (!lives) break;
            reset_actors();
            global_house = 1;                  /* after a death the shared house counter runs */
            gdots = 0;
            hud();
            draw();
            pause_frames(45);
            continue;
        }
        bonus();
        draw();
        blink_power();
        timers();
        if (!pills) {
            level_clear();
            if (level < 98) level++;
            new_level();
            hud();
            draw();
            pause_frames(45);
        }
        if (dirty) hud();
#ifdef ARC_TEST
        {
            extern uint8_t pill_probe[12];
            pill_probe[0] = mx; pill_probe[1] = my; pill_probe[2] = mdir; pill_probe[3] = chase;
            pill_probe[4] = wave; pill_probe[5] = pills; pill_probe[6] = (uint8_t)fright;
            pill_probe[7] = gmode[1]; pill_probe[8] = gmode[2]; pill_probe[9] = gmode[3];
            pill_probe[10] = lives; pill_probe[11] = (uint8_t)(bonus_t != 0);
        }
#endif
    }
    arc_over(score, 1);
    return score;
}

#ifdef ARC_TEST
uint8_t pill_probe[12];
#endif
