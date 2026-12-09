/* Goodwill - Cruisin the Planet, the racing cabinet at Shawn's arcade.
   Mode 7 chase camera over three courses (Bluegrass, Painted Desert, Neon City), five CPU cars, three laps.
   Feel references from the ROM library: Oracles' angle + speed movement (objectApplySpeed) and its momentum steering
   (linkUpdateVelocity: the travel direction turns toward the heading in steps, so the car slides on loose ground);
   Super Mario World's accelerate-toward-a-target-speed (MarioAccel); F-Zero's split sky / Mode 7 floor. */
#include <snes.h>
#include <string.h>
#include "game.h"

#define NCAR 6
#define LAPS 3
#define CAMD 84                 /* camera trails the car by this many texels */
#define TOP_ROAD 54
#define TOP_RUMBLE 44
#define TOP_DIRT 24

u16 racer_place, racer_time, dbg_skip;

static s16 px[NCAR], py[NCAR];          /* 1/16 texel */
static u16 hd[NCAR], va[NCAR];          /* heading / travel direction, 8.8 (256 = full turn << 8) */
static s16 spd[NCAR];                   /* 1/16 texel per frame */
static u8 wpi[NCAR], lap[NCAR], fin[NCAR], top[NCAR];
static s8 lane[NCAR];
static u16 wp[128];
static u16 cam_h, t_frames, finished;
static u8 order[NCAR];
static s16 ofwd[NCAR], osx[NCAR], osy[NCAR], osz[NCAR];
static s16 ctx[NCAR], cty[NCAR];        /* CPU: this waypoint, moved into the car's lane */
static u16 cwant[NCAR];
static u16 rdt, tick;                   /* frames this loop took (the loop may run at 30 Hz) */
extern u16 snes_vblank_count;
extern s16 pj_dx, pj_dy, pj_fwd, pj_sx, pj_sy, pj_sz;
void m7_proj(void);

static const s8 grid_lat[NCAR] = {-18, 18, -18, 18, -18, 18};
static const u8 cpu_top[NCAR] = {0, 50, 52, 48, 53, 46};
static const s8 cpu_lane[NCAR] = {0, -20, 14, 24, -8, 0};
static const u8 car_pal[NCAR] = {0, 1, 2, 3, 1, 2};

static u16 surf_at(s16 x, s16 y) {
    u16 cxl = ((u16)x >> 8) & 63, cyl = ((u16)y >> 8) & 63;
    return cells[cyl * 64 + cxl];
}

static u16 dist1(u16 k, u16 w) {
    s16 dx = (px[k] >> 4) - (s16)wp[w * 2], dy = (py[k] >> 4) - (s16)wp[w * 2 + 1];
    return iabs(dx) + iabs(dy);
}

static void lane_target(u16 k) {
    u16 w = wpi[k], n = (w + 1) & 63, a;
    s16 tx = (s16)wp[w * 2], ty = (s16)wp[w * 2 + 1];
    a = angle_to((s16)wp[n * 2] - tx, (s16)wp[n * 2 + 1] - ty);
    ctx[k] = tx + mul88(cos8(a), lane[k]);
    cty[k] = ty + mul88(sin8(a), lane[k]);
}

static void progress(u16 k) {
    u16 n = (wpi[k] + 1) & 63, d0 = dist1(k, wpi[k]), d1 = dist1(k, n);
    if (d1 < d0 || d0 < 40) {
        wpi[k] = n;
        if (k) lane_target(k);
        if (n == 1) {
            lap[k]++;
            if (k == 0 && lap[0] > 1 && lap[0] <= LAPS) sfx(SFX_COIN);
        }
    }
}

static u16 prog(u16 k) {
    return lap[k] * 64 + ((wpi[k] + 63) & 63);
}

static void move(u16 k) {
    s16 nx, ny, a = va[k] >> 8;
    u16 s;
    nx = px[k] + mul88(sin8(a), spd[k] * rdt);
    ny = py[k] - mul88(cos8(a), spd[k] * rdt);
    if (nx < 256) nx = 256;
    if (ny < 256) ny = 256;
    if (nx > 16128) nx = 16128;
    if (ny > 16128) ny = 16128;
    s = surf_at(nx, ny);
    if (s == 3) {
        /* trees, cacti, buildings: bounce off */
        spd[k] = -(spd[k] >> 1);
        if (k == 0) sfx(SFX_HIT);
        return;
    }
    px[k] = nx;
    py[k] = ny;
    top[k] = s == 0 ? TOP_ROAD : (s == 1 ? TOP_RUMBLE : TOP_DIRT);
}

static void player(void) {
    u16 k = pad_now[0];
    s16 turn = 0x1C0, diff;
    if (spd[0] < 16) turn = (spd[0] < 0 ? -spd[0] : spd[0]) * 0x1C;
    turn *= rdt;
    if (!finished) {
        if (k & KEY_LEFT) hd[0] -= turn;
        if (k & KEY_RIGHT) hd[0] += turn;
        if (k & (KEY_B | KEY_A)) {
            if (spd[0] < top[0]) spd[0] += rdt;
        } else if (k & KEY_Y) {
            spd[0] -= 3 * rdt;
            if (spd[0] < -8) spd[0] = -8;
        } else if ((frame_count & 3) == 0) {
            if (spd[0] > 0) spd[0]--;
            if (spd[0] < 0) spd[0]++;
        }
    } else if (spd[0] > 0 && (frame_count & 1)) {
        spd[0]--;
    }
    if (spd[0] > top[0]) spd[0] -= 2 * rdt;
    /* travel direction follows the heading: quickly on asphalt, slowly in the dirt (a slide) */
    diff = (s16)(hd[0] - va[0]);
    if (top[0] == TOP_DIRT) va[0] += (diff >> 3) * rdt;
    else if (rdt > 1) va[0] = hd[0];
    else va[0] += diff >> 1;
    move(0);
}

static void cpu(u16 k) {
    s16 d, lim = 0x260 * rdt;
    s16 target;
    /* aim at the lane point (re-aimed every other loop, cars take turns) */
    cwant[k] = angle_to(ctx[k] - (px[k] >> 4), cty[k] - (py[k] >> 4)) << 8;
    d = (s16)(cwant[k] - hd[k]);
    if (d > lim) d = lim;
    if (d < -lim) d = -lim;
    hd[k] += d;
    va[k] = hd[k];
    target = cpu_top[k];
    if (iabs(d) >= lim) target = target - 10;
    /* a little rubber band so the race stays close */
    if (prog(k) > prog(0) + 6) target -= 6;
    if (prog(k) + 6 < prog(0)) target += 4;
    if (target > top[k]) target = top[k];
    if (spd[k] < target) spd[k] += rdt;
    else if (spd[k] > target) spd[k] -= rdt;
    if (finished && fin[k]) spd[k] = spd[k] > 8 ? spd[k] - 1 : spd[k];
    move(k);
}

static void bumps(void) {
    u16 i, j;
    s16 dx, dy;
    for (i = 0; i < NCAR; i++)
        for (j = i + 1; j < NCAR; j++) {
            dx = (px[j] - px[i]) >> 4;
            dy = (py[j] - py[i]) >> 4;
            u16 adx = iabs(dx), ady = iabs(dy);
            if (adx < 12 && ady < 12) {
                s16 sx = dx < 0 ? -24 : 24, sy = dy < 0 ? -24 : 24;
                px[i] -= sx;
                px[j] += sx;
                py[i] -= sy;
                py[j] += sy;
                if (spd[i] > spd[j]) spd[i] -= 4;
                else spd[j] -= 4;
                if (i == 0) sfx(SFX_PUNCH);
            }
        }
}

static u16 place(void) {
    u16 k, n = 1, me = prog(0);
    for (k = 1; k < NCAR; k++) {
        u16 o = prog(k), dk, d0;
        dk = dist1(k, wpi[k]);
        d0 = dist1(0, wpi[0]);
        if (fin[k] && !fin[0]) n++;
        else if (!fin[k] && o > me) n++;
        else if (o == me && dk < d0) n++;
    }
    return n;
}

static void camera(void) {
    s16 d = (s16)(hd[0] - cam_h);
    u16 a;
    cam_h += d >> 2;
    a = cam_h >> 8;
    m7_ang = a;
    m7_cx = (px[0] >> 4) - mul88(sin8(a), CAMD);
    m7_cy = (py[0] >> 4) + mul88(cos8(a), CAMD);
    sky_x = (a * 2 - 128) & 511;
}

static void draw(void) {
    u16 k, n = 0, i;
    spr_begin();
    for (k = 0; k < NCAR; k++) {
        s16 f;
        pj_dx = (px[k] >> 4) - (s16)m7_cx;
        pj_dy = (py[k] >> 4) - (s16)m7_cy;
        m7_proj();
        f = pj_fwd;
        if (f < 30 || f > 900) continue;
        if (pj_sx < -32 || pj_sx > 288) continue;
        ofwd[k] = f;
        osy[k] = pj_sy;
        osx[k] = pj_sx;
        osz[k] = pj_sz;
        /* insert by distance, nearest first (lower OAM entries draw on top) */
        i = n;
        while (i > 0 && ofwd[order[i - 1]] > f) {
            order[i] = order[i - 1];
            i--;
        }
        order[i] = k;
        n++;
    }
    for (i = 0; i < n; i++) {
        u16 t, big = 1, attr;
        s16 z;
        k = order[i];
        z = osz[k];
        attr = 0x30 | (car_pal[k] << 1);
        if (k == 0) {
            t = SPR_CAR;
            if (pad_now[0] & KEY_LEFT) t = SPR_CARL;
            if (pad_now[0] & KEY_RIGHT) t = SPR_CARR;
            spr(osx[k] - 16, osy[k] - 30 + ((top[0] != TOP_ROAD && spd[0] > 8) ? (frame_count & 1) : 0), t, attr, 1);
            continue;
        }
        if (z >= 28) t = SPR_CAR;
        else if (z >= 20) t = SPR_CAR24;
        else {
            big = 0;
            if (z >= 14) t = SPR_CAR16;
            else if (z >= 10) t = SPR_CAR12;
            else t = SPR_CAR8;
        }
        if (big) spr(osx[k] - 16, osy[k] - 30, t, attr, 1);
        else spr(osx[k] - 8, osy[k] - 15, t, attr, 0);
    }
    /* dust when the player is off the asphalt */
    if (top[0] == TOP_DIRT && spd[0] > 12) spr(112 + (frame_count & 7), 176 - (frame_count & 3), SPR_PUFF, 0x30, 0);
    spr_end();
}

static void hud(u16 pl) {
    u16 l = lap[0];
    if (l < 1) l = 1;
    if (l > LAPS) l = LAPS;
    ui_num_at(5, 1, l, 1, 0);
    ui_num_at(13, 1, pl, 1, 0);
    ui_num_at(23, 1, t_frames / 60, 3, 0);
}

void racer_play(u16 course) {
    u16 k, a0, pl = 6, quit = 0, cd;
    s16 bx, by;
    dbg_skip = 0;
    mini_begin();
    /* course data: surface map into the (idle) world cell buffer, waypoints into RAM */
    eng_src = m7_course[course * 4];
    eng_srcb = m7_course[course * 4 + 1];
    eng_dst = (u16)cells;
    eng_dstb = 0x7F;
    eng_len = 4096;
    eng_copy();
    eng_src = m7_course[course * 4 + 2];
    eng_srcb = m7_course[course * 4 + 3];
    eng_dst = (u16)wp;
    eng_dstb = 0x7E;
    eng_len = 256;
    eng_copy();
    m7_scene(1 + course);
    mini_sprites();
    /* the starting grid behind the line (waypoint 0), the player at the back */
    a0 = angle_to((s16)wp[0] - (s16)wp[126], (s16)wp[1] - (s16)wp[127]);
    for (k = 0; k < NCAR; k++) {
        u16 slot = NCAR - 1 - k, back = 30 + (slot >> 1) * 36;
        bx = (s16)wp[0] - mul88(sin8(a0), back) + mul88(cos8(a0), grid_lat[slot]);
        by = (s16)wp[1] + mul88(cos8(a0), back) + mul88(sin8(a0), grid_lat[slot]);
        px[k] = bx << 4;
        py[k] = by << 4;
        hd[k] = va[k] = a0 << 8;
        spd[k] = 0;
        wpi[k] = 0;
        lap[k] = 0;
        fin[k] = 0;
        top[k] = TOP_ROAD;
        lane[k] = cpu_lane[k];
    }
    cam_h = hd[0];
    t_frames = 0;
    rdt = 1;
    tick = 0;
    for (k = 1; k < NCAR; k++) lane_target(k);
    finished = 0;
    camera();
    ui_text_at(1, 1, W_LAP, 0);
    ui_text_at(9, 1, W_POS, 0);
    ui_text_at(18, 1, W_TIME, 0);
    hud(6);
    draw();
    m7_start();
    music(MUS_BRAWLER);
    setScreenOn();
    ui_fade(0);
    /* 3, 2, 1, GO */
    for (cd = 3; cd > 0; cd--) {
        ui_num_at(15, 4, cd, 1, 0);
        sfx(SFX_MENU_MOVE);
        for (k = 0; k < 50; k++) {
            camera();
            draw();
            wait_frame();
        }
    }
    ui_text_at(14, 4, W_GO, 0);
    sfx(SFX_BELL);
    cd = snes_vblank_count;
    for (k = 0; k < 60 * 300; k++) {
        u16 now = snes_vblank_count;
        rdt = now - cd;
        cd = now;
        if (rdt < 1) rdt = 1;
        if (rdt > 3) rdt = 3;
        tick++;
        if (k == 40) clear_rect(12, 4, 8, 1);
        if (!(dbg_skip & 1)) player();
        if (!(dbg_skip & 2)) {
            /* CPU cars run at 30 Hz, half of them each loop, with twice the step */
            u16 r = rdt;
            rdt = r * 2;
            for (cd = 1 + (tick & 1); cd < NCAR; cd += 2) cpu(cd);
            rdt = r;
        }
        if ((tick & 1) && !(dbg_skip & 4)) bumps();
        if (!(dbg_skip & 8)) for (cd = tick & 1; cd < NCAR; cd += 2) {
            progress(cd);
            if (!fin[cd] && lap[cd] > LAPS) fin[cd] = 1;
        }
        if (!finished) {
            t_frames += rdt;
            if ((tick & 7) == 0) pl = place();
            if (fin[0]) {
                finished = 1;
                racer_place = pl;
                racer_time = t_frames / 6;
                ui_text_at(12, 4, W_FINISH, 0);
                sfx(SFX_FANFARE);
                quit = 0;
            }
        } else if (++quit > 90) {
            break;
        }
        if (!(dbg_skip & 16)) camera();
        if (!(dbg_skip & 32)) draw();
        if ((frame_count & 7) == 0 && !(dbg_skip & 64)) hud(pl);
        wait_frame();
        if (!finished && (pad_hit[0] & KEY_START)) break;
    }
    if (!finished) {
        racer_place = NCAR;
        racer_time = 9999;
    }
    music_stop();
    m7_stop();
}
