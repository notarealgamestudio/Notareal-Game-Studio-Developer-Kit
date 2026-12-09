/* Goodwill - air hockey at Shawn's arcade. First to 7.
   References from the ROM library: Oracles' momentum steering (linkUpdateVelocity: velocity eases toward the input,
   so the mallet has weight), LADX's GetVectorTowardsLink for the CPU mallet chasing the puck, and Kirby's Block Ball
   style paddle deflection (where the puck meets the mallet decides where it goes, plus the mallet's own speed). */
#include <snes.h>
#include <string.h>
#include "game.h"

#define R8(a) (*(volatile u8 *)(a))
#define PR 7            /* puck radius */
#define MR 12           /* mallet radius */
#define WIN 7

u16 hockey_you, hockey_cpu;
static s16 px, py, pvx, pvy;            /* puck, 1/16 px */
static s16 mx[2], my[2], mvx[2], mvy[2]; /* mallets (0 you, 1 CPU), 1/16 px */
static u16 pause_t;

static s16 clamp(s16 v, s16 lo, s16 hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static s16 toward(s16 v, s16 target, s16 step) {
    if (v < target) {
        v += step;
        if (v > target) v = target;
    } else if (v > target) {
        v -= step;
        if (v < target) v = target;
    }
    return v;
}

static void reset_puck(u16 cpu_side) {
    px = 128 << 4;
    py = (cpu_side ? HK_MID - 36 : HK_MID + 36) << 4;
    pvx = 0;
    pvy = 0;
}

static void mallet_hit(u16 k) {
    s16 dx = (px - mx[k]) >> 4, dy = (py - my[k]) >> 4, ax, ay, d, nx, ny, vn, rx, ry, j;
    ax = iabs(dx);
    ay = iabs(dy);
    if (ax > PR + MR || ay > PR + MR) return;
    /* distance, alpha-max-plus-beta-min */
    d = ax > ay ? ax + ((ay * 3) >> 3) : ay + ((ax * 3) >> 3);
    if (d >= PR + MR) return;
    if (d < 1) {
        d = 1;
        dy = k ? 1 : -1;
    }
    nx = sdiv(dx << 8, d);
    ny = sdiv(dy << 8, d);
    /* push the puck out of the mallet */
    px = mx[k] + mul88(nx, (PR + MR) << 4);
    py = my[k] + mul88(ny, (PR + MR) << 4);
    rx = pvx - mvx[k];
    ry = pvy - mvy[k];
    vn = mul88(rx, nx) + mul88(ry, ny);
    if (vn < 0) {
        j = -vn + (-vn >> 1) + 8;
        pvx += mul88(nx, j);
        pvy += mul88(ny, j);
        sfx(SFX_HIT);
    }
    pvx = clamp(pvx, -112, 112);
    pvy = clamp(pvy, -112, 112);
}

static void puck(void) {
    s16 x, y;
    px += pvx;
    py += pvy;
    x = px >> 4;
    y = py >> 4;
    /* rails */
    if (x < HK_L + PR) {
        px = (HK_L + PR) << 4;
        pvx = -pvx;
        sfx(SFX_PLOP);
    }
    if (x > HK_R - PR) {
        px = (HK_R - PR) << 4;
        pvx = -pvx;
        sfx(SFX_PLOP);
    }
    x = px >> 4;
    if (y < HK_T + PR) {
        if (x > HK_GL + 4 && x < HK_GR - 4) {
            if (y < HK_T - 6) {
                hockey_you++;
                sfx(SFX_FANFARE);
                pause_t = 60;
                reset_puck(1);
            }
        } else {
            py = (HK_T + PR) << 4;
            pvy = -pvy;
            sfx(SFX_PLOP);
        }
    }
    if (y > HK_B - PR) {
        if (x > HK_GL + 4 && x < HK_GR - 4) {
            if (y > HK_B + 6) {
                hockey_cpu++;
                sfx(SFX_ERROR);
                pause_t = 60;
                reset_puck(0);
            }
        } else {
            py = (HK_B - PR) << 4;
            pvy = -pvy;
            sfx(SFX_PLOP);
        }
    }
    /* the air cushion: a little friction */
    if ((frame_count & 3) == 0) {
        pvx -= pvx >> 5;
        pvy -= pvy >> 5;
    }
}

static void you(void) {
    u16 k = pad_now[0];
    s16 tx = 0, ty = 0, ox = mx[0], oy = my[0], top = 44;
    if (k & KEY_LEFT) tx = -top;
    if (k & KEY_RIGHT) tx = top;
    if (k & KEY_UP) ty = -top;
    if (k & KEY_DOWN) ty = top;
    mvx[0] = toward(mvx[0], tx, 6);
    mvy[0] = toward(mvy[0], ty, 6);
    mx[0] = clamp(mx[0] + mvx[0], (HK_L + MR) << 4, (HK_R - MR) << 4);
    my[0] = clamp(my[0] + mvy[0], (HK_MID + MR) << 4, (HK_B - MR) << 4);
    mvx[0] = mx[0] - ox;
    mvy[0] = my[0] - oy;
}

static void cpu(void) {
    s16 tx, ty, ox = mx[1], oy = my[1], top = 30 + (hockey_you << 1), dx, dy, ax, ay, d, vx, vy;
    /* attack when the puck is on its side and not racing toward the goal, else guard the goal */
    if ((py >> 4) < HK_MID && pvy < 40) {
        tx = px;
        ty = py - (10 << 4);
    } else {
        tx = 128 * 16 + ((px - 128 * 16) >> 1);
        ty = (HK_T + 26) << 4;
    }
    dx = (tx - mx[1]) >> 4;
    dy = (ty - my[1]) >> 4;
    ax = iabs(dx);
    ay = iabs(dy);
    d = ax > ay ? ax + ((ay * 3) >> 3) : ay + ((ax * 3) >> 3);
    vx = 0;
    vy = 0;
    if (d > 1) {
        vx = sdiv(dx * top, d);
        vy = sdiv(dy * top, d);
    }
    mvx[1] = toward(mvx[1], vx, 4);
    mvy[1] = toward(mvy[1], vy, 4);
    mx[1] = clamp(mx[1] + mvx[1], (HK_L + MR) << 4, (HK_R - MR) << 4);
    my[1] = clamp(my[1] + mvy[1], (HK_T + MR) << 4, (HK_MID - MR) << 4);
    mvx[1] = mx[1] - ox;
    mvy[1] = my[1] - oy;
}

static void draw(void) {
    spr_begin();
    spr((px >> 4) - 8, (py >> 4) - 8, 8, 0x30, 0);
    spr((mx[0] >> 4) - 16, (my[0] >> 4) - 16, 0, 0x30, 1);
    spr((mx[1] >> 4) - 16, (my[1] >> 4) - 16, 4, 0x30, 1);
    spr_end();
}

void hockey_play(void) {
    u16 quit = 0;
    mini_begin();
    eng_src = hk_ptr[0];
    eng_srcb = hk_ptr[1];
    eng_len = hk_ptr[2];
    eng_dst = 0x0000;
    eng_vram();
    eng_src = hk_ptr[3];
    eng_srcb = hk_ptr[4];
    eng_len = 4096;
    eng_dst = 0x5800;
    eng_vram();
    eng_src = hk_ptr[5];
    eng_srcb = hk_ptr[6];
    eng_dst = 32;
    eng_len = 128;
    eng_cgram();
    eng_src = hk_ptr[7];
    eng_srcb = hk_ptr[8];
    eng_len = hk_ptr[9];
    eng_dst = 0x6000;
    eng_vram();
    eng_src = hk_ptr[10];
    eng_srcb = hk_ptr[11];
    eng_dst = 128;
    eng_len = 32;
    eng_cgram();
    eng_dst = 0x5000;
    eng_len = 4096;
    mini_vclear();
    R8(0x2107) = 0x51;
    R8(0x2108) = 0x59;
    R8(0x210B) = 0x00;
    R8(0x212C) = 0x17;
    cam_x = 0;
    cam_y = 0;
    hockey_you = 0;
    hockey_cpu = 0;
    mx[0] = 128 << 4;
    my[0] = (HK_B - 30) << 4;
    mx[1] = 128 << 4;
    my[1] = (HK_T + 30) << 4;
    mvx[0] = mvy[0] = mvx[1] = mvy[1] = 0;
    reset_puck(0);
    pause_t = 0;
    ui_text_at(0, 10, W_YOU, 0);
    ui_text_at(29, 10, W_CPU, 0);
    draw();
    music(MUS_BRAWLER);
    setScreenOn();
    ui_fade(0);
    while (hockey_you < WIN && hockey_cpu < WIN) {
        ui_num_at(1, 12, hockey_you, 1, 0);
        ui_num_at(30, 12, hockey_cpu, 1, 0);
        you();
        cpu();
        if (pause_t) {
            pause_t--;
        } else {
            puck();
            mallet_hit(0);
            mallet_hit(1);
        }
        draw();
        wait_frame();
        if (pad_hit[0] & KEY_START) {
            quit = 1;
            break;
        }
    }
    ui_num_at(1, 12, hockey_you, 1, 0);
    ui_num_at(30, 12, hockey_cpu, 1, 0);
    ui_wait_frames(60);
    if (quit) hockey_cpu = WIN;
    music_stop();
}
