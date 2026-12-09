/* Goodwill - the opening, before the start screen.
   1. Mode 7: a car comes up Prince Royal Dr, turns into the lot and noses down the drive-thru lane along Goodwill's
      road side. It rolls over the bell strip - DING - and Cody comes out of the side doors for the box: a Game Boy
      someone outgrew. (The stores stand only on the skyline; the ground has no flat buildings.)
   2. Inside (the normal map engine): Cody carries it in from the back, past processing, onto the electronics wall.
      A customer (Gail) comes in the front, spots it, pays Krystal at the register and walks out with it.
   3. Mode 7 again: back in the lot, facing the storefront and its Goodwill sign; the title and the menu appear in the
      sky. START or A skips to the title. Returns 1 for Continue, 0 for New Game. */
#include <snes.h>
#include <string.h>
#include "game.h"

extern s16 pj_dx, pj_dy, pj_fwd, pj_sx, pj_sy, pj_sz;
void m7_proj(void);

#define CH_CODY 3
#define CH_GAIL 13
#define CH_KRYSTAL 2
#define CAMD 84

static u16 skip, cam_h;
static s16 carx, cary, perx, pery;
static u16 rang, car_h, per_dir, per_walk, per_on, box_on, per_ch;

static void frame(void) {
    wait_frame();
    if ((pad_hit[0] | pad_hit[1]) & (KEY_START | KEY_A)) skip = 1;
}

/* ------------------------------------------------------------------ Mode 7 people: a 16x32 villager frame drawn
   as two small sprites; four frames (walk down x2, walk up x2) copied to sprite tiles 128.. */
static void person_frames(u16 ch, u16 pal) {
    static const u8 fr[4] = {1, 2, 4, 5};
    u16 k, r, src;
    for (k = 0; k < 4; k++) {
        src = chr_tab[ch * 2] + fr[k] * 256;
        for (r = 0; r < 4; r++) {
            eng_src = src + r * 64;
            eng_srcb = chr_tab[ch * 2 + 1];
            eng_dst = 0x6000 + (96 + k * 2 + r * 16) * 16;
            eng_len = 64;
            eng_vram();
        }
    }
    eng_src = chr_pal_tab[ch * 2];
    eng_srcb = chr_pal_tab[ch * 2 + 1];
    eng_dst = 128 + pal * 16;
    eng_len = 32;
    eng_cgram();
}

static u16 fixed_cam;

static void m7_camera(s16 x, s16 y, u16 h16) {
    s16 d = (s16)(h16 - cam_h), dist;
    u16 a;
    if (fixed_cam) {
        /* the close shots: one camera facing due south, the storefront standing on the ground's front edge */
        m7_cx = FAC_CX;
        m7_cy = FAC_CY;
        m7_ang = 128;
        m7_split = FAC_SPLIT;
        sky_x = 0;
        sky_y = 0xFFFF;
        return;
    }
    cam_h += d >> 3;
    a = cam_h >> 8;
    m7_ang = a;
    m7_cx = x - mul88(sin8(a), CAMD);
    m7_cy = y + mul88(cos8(a), CAMD);
    sky_x = (a * 2 - 128) & 511;
    /* facing up the lot: lower the skyline so the north row stands right where its storefronts meet the lot */
    m7_split = 72;
    sky_y = 0xFFFF;
    dist = (s16)m7_cy - 112;
    if ((a < 12 || a > 244) && dist > 140) {
        m7_split = M7_HZ + sdiv(M7_H * M7_F, dist);
        sky_y = 71 - m7_split;
    }
}

static void m7_draw(void) {
    s16 cy0 = 0, cx0 = 0, py0 = 0, px0 = 0;
    u16 car_vis = 0, per_vis = 0;
    spr_begin();
    pj_dx = carx - (s16)m7_cx;
    pj_dy = cary - (s16)m7_cy;
    m7_proj();
    if (pj_fwd > 30) {
        car_vis = pj_sz;
        cx0 = pj_sx;
        cy0 = pj_sy;
    }
    if (per_on) {
        pj_dx = perx - (s16)m7_cx;
        pj_dy = pery - (s16)m7_cy;
        m7_proj();
        if (pj_fwd > 30) {
            per_vis = 1;
            px0 = pj_sx;
            py0 = pj_sy;
        }
    }
    if (per_vis) {
        u16 away = (per_dir == D_UP) ^ fixed_cam;       /* facing south, walking north is toward the camera */
        u16 f = (away ? 4 : 0) + (per_walk ? ((frame_count >> 3) & 1) * 2 : 0);
        if (box_on) spr(px0 - 8, py0 - 40, SPR_BOX, 0x30, 0);
        spr(px0 - 8, py0 - 32, 96 + f, 0x30 | (2 << 1), 0);
        spr(px0 - 8, py0 - 16, 96 + 32 + f, 0x30 | (2 << 1), 0);
    }
    if (car_vis) {
        if (car_vis >= 26) spr(cx0 - 16, cy0 - 30, SPR_CAR, 0x30 | (3 << 1), 1);
        else if (car_vis >= 18) spr(cx0 - 16, cy0 - 30, SPR_CAR24, 0x30 | (3 << 1), 1);
        else spr(cx0 - 8, cy0 - 15, SPR_CAR16, 0x30 | (3 << 1), 0);
    }
    spr_end();
}

/* the car drives along a path of points (texels); speed in 1/16 texel a frame */
static const s16 path[] = {24, 980, 24, 560};

static void drive(void) {
    u16 i = 1, n = sizeof(path) / 4, a;
    s16 x = path[0] << 4, y = path[1] << 4, tx, ty, spd = 40;
    car_h = 0;
    cam_h = 0;
    rang = 0;
    while (i < n && !skip) {
        tx = path[i * 2];
        ty = path[i * 2 + 1];
        a = angle_to(tx - (x >> 4), ty - (y >> 4));
        /* turn smoothly toward the next point */
        {
            s16 d = (s16)((a << 8) - car_h);
            if (d > 0x700) d = 0x700;
            if (d < -0x700) d = -0x700;
            car_h += d;
        }
        if (i >= 2 && i < n - 1 && spd > 24) spd--;      /* ease off for the turn into the lane */
        if (i == n - 1 && iabs(ty - (y >> 4)) < 40 && spd > 8) spd--;
        x += mul88(sin8(car_h >> 8), spd);
        y -= mul88(cos8(car_h >> 8), spd);
        if (iabs(tx - (x >> 4)) + iabs(ty - (y >> 4)) < 16) i++;
        carx = x >> 4;
        cary = y >> 4;
        if (!rang && cary >= 618 && carx < 90) {
            /* the front wheels roll over the bell strip */
            rang = 1;
            sfx(SFX_BELL);
        }
        m7_camera(carx, cary, car_h);
        m7_draw();
        frame();
    }
    carx = 72;
    cary = 618;
}

static void walk_m7(s16 tx, s16 ty) {
    per_walk = 1;
    while ((perx != tx || pery != ty) && !skip) {
        if (frame_count & 1) {
            if (perx < tx) perx++;
            else if (perx > tx) perx--;
            if (pery < ty) {
                pery++;
                per_dir = D_DOWN;
            } else if (pery > ty) {
                pery--;
                per_dir = D_UP;
            }
        }
        m7_camera(carx, cary, car_h);
        m7_draw();
        frame();
    }
    per_walk = 0;
}

static void hold(u16 n) {
    while (n-- && !skip) {
        m7_camera(carx, cary, car_h);
        m7_draw();
        frame();
    }
}

static void lot_scene(void) {
    u16 k;
    m7_scene(0);
    mini_sprites();
    person_frames(CH_CODY, 2);
    per_on = 0;
    box_on = 0;
    fixed_cam = 0;
    carx = 24;
    cary = 980;
    cam_h = 0;
    m7_camera(carx, cary, 0);
    m7_draw();
    m7_start();
    music(MUS_TOWN);
    setScreenOn();
    ui_fade(0);
    drive();
    /* cut: the camera waits by Goodwill's drive-thru lane, the car rolls past it down to the bell strip */
    ui_fade(1);
    setScreenOff();
    m7_facade();
    fixed_cam = 1;
    carx = 72;
    cary = 470;
    car_h = 0x8000;
    m7_camera(carx, cary, car_h);
    m7_draw();
    setScreenOn();
    ui_fade(0);
    for (k = 0; cary < 618 && !skip; k++) {
        cary += cary < 590 ? 2 : 1;
        if (!rang && cary >= 616) {
            rang = 1;
            sfx(SFX_BELL);
        }
        m7_camera(carx, cary, car_h);
        m7_draw();
        frame();
    }
    if (!rang) sfx(SFX_BELL);
    hold(50);
    /* Cody comes out of the side doors under the portico, round to the driver's window */
    perx = 98;
    pery = 642;
    per_dir = D_UP;
    per_on = 1;
    walk_m7(86, 630);
    hold(30);
    sfx(SFX_PICKUP);
    box_on = 1;
    hold(30);
    walk_m7(98, 642);
    per_on = 0;
    hold(20);
    ui_fade(1);
    m7_stop();
}

/* ------------------------------------------------------------------ inside: the engine, scripted actors */
#define A_CODY SLOT_NPC
#define A_GAIL (SLOT_NPC + 1)
#define A_KRYS (SLOT_NPC + 2)

static void actor(u16 a, u16 ch, u16 pal, u16 x, u16 y) {
    act_on[a] = 1;
    act_x[a] = x * 16 + 8;
    act_y[a] = y * 16 + 14;
    act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
    act_attr[a] = 0x20 | (pal << 1);
    act_solid[a] = 0;
    eng_src = chr_pal_tab[ch * 2];
    eng_srcb = chr_pal_tab[ch * 2 + 1];
    eng_dst = (u16)&pal_ram[pal * 16];
    eng_dstb = 0x7E;
    eng_len = 32;
    eng_copy();
    pal_dirty |= 1 << pal;
}

static void pose(u16 a, u16 ch, u16 dir, u16 walking) {
    static const u8 base[4] = {0, 3, 6, 6};
    u16 f = base[dir] + (walking ? ((frame_count >> 3) & 1) + 1 : 0);
    act_fsrc[a] = chr_tab[ch * 2] + f * 256;
    act_fbank[a] = chr_tab[ch * 2 + 1];
    act_attr[a] = (act_attr[a] & 0xBF) | (dir == D_LEFT ? 0x40 : 0);
}

static void inside_frame(u16 a) {
    s16 cx = (s16)act_x[a] - 128, cy = (s16)act_y[a] - 120;
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    if (cx > 40 * 16 - 256) cx = 40 * 16 - 256;
    if (cy > 30 * 16 - 224) cy = 30 * 16 - 224;
    cam_x = cx;
    cam_y = cy;
    eng_scroll();
    if (box_on) ui_icon_show(0, 0, act_x[a] - cx - 8, act_y[a] - cy - 40, IT_GAME_CONSOLE);
    else icons_hide(0, 1);
    frame();
}

/* walk actor a to tile (tx, ty): across first, then up/down */
static void walk(u16 a, u16 ch, u16 tx, u16 ty) {
    u16 gx = tx * 16 + 8, gy = ty * 16 + 14, dir = D_DOWN;
    while ((act_x[a] != gx || act_y[a] != gy) && !skip) {
        if (act_x[a] != gx) {
            dir = act_x[a] < gx ? D_RIGHT : D_LEFT;
            act_x[a] += act_x[a] < gx ? 1 : -1;
            if (act_x[a] != gx) act_x[a] += act_x[a] < gx ? 1 : -1;
        } else {
            dir = act_y[a] < gy ? D_DOWN : D_UP;
            act_y[a] += act_y[a] < gy ? 1 : -1;
            if (act_y[a] != gy) act_y[a] += act_y[a] < gy ? 1 : -1;
        }
        pose(a, ch, dir, 1);
        inside_frame(a);
    }
    pose(a, ch, dir, 0);
}

static void wait_in(u16 a, u16 n) {
    while (n-- && !skip) inside_frame(a);
}

static void store_scene(void) {
    u16 k;
    video_reset();
    world_load(AREA_GOODWILL, 38 * 16 + 8, 8 * 16 + 14, D_LEFT);
    for (k = 0; k < NACT; k++) act_on[k] = 0;
    memset(npc_actor, 0, NPC_COUNT);
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    actor(A_CODY, CH_CODY, 2, 38, 8);
    actor(A_KRYS, CH_KRYSTAL, 3, 4, 27);
    pose(A_KRYS, CH_KRYSTAL, D_RIGHT, 0);
    box_on = 1;
    pose(A_CODY, CH_CODY, D_LEFT, 0);
    inside_frame(A_CODY);
    ui_fade(0);
    /* in through the donation door, onto the wares table to be checked and stickered */
    walk(A_CODY, CH_CODY, 34, 8);
    walk(A_CODY, CH_CODY, 34, 16);
    pose(A_CODY, CH_CODY, D_DOWN, 0);
    sfx(SFX_PLANT);
    wait_in(A_CODY, 40);
    /* out to the sales floor, round the aisles to the electronics wall */
    walk(A_CODY, CH_CODY, 27, 16);
    walk(A_CODY, CH_CODY, 27, 20);
    walk(A_CODY, CH_CODY, 24, 20);
    walk(A_CODY, CH_CODY, 24, 18);
    walk(A_CODY, CH_CODY, 3, 18);
    walk(A_CODY, CH_CODY, 3, 11);
    walk(A_CODY, CH_CODY, 6, 11);
    pose(A_CODY, CH_CODY, D_UP, 0);
    wait_in(A_CODY, 20);
    sfx(SFX_PICKUP);
    box_on = 0;
    wait_in(A_CODY, 30);
    walk(A_CODY, CH_CODY, 3, 11);
    walk(A_CODY, CH_CODY, 3, 14);
    act_on[A_CODY] = 0;
    /* a customer comes in the front */
    actor(A_GAIL, CH_GAIL, 4, 11, 28);
    pose(A_GAIL, CH_GAIL, D_UP, 0);
    wait_in(A_GAIL, 20);
    walk(A_GAIL, CH_GAIL, 11, 18);
    walk(A_GAIL, CH_GAIL, 3, 18);
    walk(A_GAIL, CH_GAIL, 3, 11);
    walk(A_GAIL, CH_GAIL, 6, 11);
    pose(A_GAIL, CH_GAIL, D_UP, 0);
    wait_in(A_GAIL, 30);
    sfx(SFX_HEART);
    box_on = 1;
    wait_in(A_GAIL, 30);
    walk(A_GAIL, CH_GAIL, 3, 11);
    walk(A_GAIL, CH_GAIL, 3, 18);
    walk(A_GAIL, CH_GAIL, 7, 18);
    walk(A_GAIL, CH_GAIL, 7, 27);
    pose(A_GAIL, CH_GAIL, D_LEFT, 0);
    pose(A_KRYS, CH_KRYSTAL, D_RIGHT, 0);
    wait_in(A_GAIL, 20);
    sfx(SFX_MENU_OK);
    wait_in(A_GAIL, 10);
    sfx(SFX_COIN);
    wait_in(A_GAIL, 30);
    walk(A_GAIL, CH_GAIL, 10, 27);
    walk(A_GAIL, CH_GAIL, 10, 29);
    ui_fade(1);
    icons_hide(0, 1);
    box_on = 0;
}

/* ------------------------------------------------------------------ the start screen over the lot */
/* the title logo: 16x4 BG3 tiles after the font, BG3 palette 2 */
static void logo_load(void) {
    eng_src = logo_ptr[0];
    eng_srcb = logo_ptr[1];
    eng_len = logo_ptr[2];
    eng_dst = 0x4000 + LOGO_T0 * 8;
    eng_vram();
    eng_src = logo_ptr[3];
    eng_srcb = logo_ptr[4];
    eng_dst = 8;
    eng_len = 8;
    eng_cgram();
}

static void logo_show(void) {
    u16 x, y;
    for (y = 0; y < 4; y++)
        for (x = 0; x < 16; x++) ui_put(8 + x, y, LOGO_T0 + y * 16 + x, 2);
}

static u16 title_scene(u16 has) {
    u16 sel = 0, t = 0, k;
    video_reset();
    for (k = 0; k < NACT; k++) act_on[k] = 0;
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    m7_scene(0);
    mini_sprites();
    person_frames(CH_GAIL, 2);
    logo_load();
    carx = 72;
    cary = 618;
    per_on = 0;
    box_on = 0;
    fixed_cam = 1;
    m7_facade();
    m7_camera(carx, cary, 0x8000);
    m7_draw();
    m7_start();
    music(MUS_OLDIES);
    setScreenOn();
    ui_fade(0);
    skip = 0;
    while (1) {
        m7_camera(carx, cary, 0x8000);
        if (t == 60) {
            logo_show();
            sfx(SFX_FANFARE);
        }
        if (t >= 120) {
            if (t == 120) {
                ui_text_at(13, 5, W_NEW_GAME, 0);
                if (has) ui_text_at(13, 6, W_CONTINUE, 0);
            }
            ui_put(11, 5, sel == 0 ? UI_ARROW : 0, 0);
            if (has) ui_put(11, 6, sel == 1 ? UI_ARROW : 0, 0);
            if (has && (pad_hit[0] & (KEY_UP | KEY_DOWN))) {
                sel ^= 1;
                sfx(SFX_MENU_MOVE);
            }
            if (pad_hit[0] & (KEY_A | KEY_START)) {
                sfx(SFX_MENU_OK);
                break;
            }
        } else if (pad_hit[0] & (KEY_A | KEY_START)) {
            t = 119;
            logo_show();
        }
        m7_draw();
        wait_frame();
        t++;
    }
    ui_fade(1);
    m7_stop();
    return sel;
}

u16 intro_play(u16 has) {
    skip = 0;
    mini_begin();
    lot_scene();
    if (!skip) store_scene();
    return title_scene(has);
}
