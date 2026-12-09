/* Super Moonlight Holler - the opening.
   1. Moonrise on the farm: the two farmers walk up to the hutch, guinea pigs hop, hens peck.
   2. Mode 7: a swoop over the Holler, from town past the Bus Stop to the farm (FLY_FRAMES frames).
   3. Mode 7: the logo flies in from far away to the front of the screen, fading up.
   4. Mode 3: the full 256-colour logo, PRESS START blinking.
   START or A skips straight to the logo. */
#include <snes.h>
#include <string.h>
#include "game.h"

#define FLY_FRAMES 67           /* the flyover: town to farm */
#define R(a) (*(volatile u8 *)(a))

static u16 skip;

static void frame(void) {
    wait_frame();
    if ((pad_hit[0] | pad_hit[1]) & (KEY_START | KEY_A)) skip = 1;
}

static void m7reg(u16 reg, u16 v) {
    R(reg) = v & 255;
    R(reg) = v >> 8;
}

static void hide_sprites(void) {
    u16 a;
    for (a = 0; a < 32; a++) act_on[a] = 0;
    bg3_dirty = 0;
    pal_dirty = 0;
}

/* intro_tab: pairs of (address, bank) for m7w_map, m7w_chr, m7w_pal, m7l_map, m7l_chr, m7l_pal, logo_chr0,
   logo_chr1, logo_map, logo_pal, m7_hdma_ad, m7_hdma_tm */
static void src(u16 k) {
    eng_src = intro_tab[k * 2];
    eng_srcb = intro_tab[k * 2 + 1];
}

static void m7_upload(u16 base) {
    src(base);
    eng_len = 16384;
    eng_ax = 0;
    eng_m7();
    src(base + 1);
    eng_len = 16384;
    eng_ax = 1;
    eng_m7();
    src(base + 2);
    eng_dst = 0;
    eng_len = 512;
    eng_cgram();
}

/* ------------------------------------------------------------------ 1. moonrise on the farm */
static void anim(u16 a, u16 coat, u16 dir, u16 walk) {
    u16 facing = dir == D_DOWN ? 0 : (dir == D_UP ? 1 : 2);
    u16 f = (coat * 3 + facing) * 2 + (walk ? ((frame_count >> 3) & 1) : 0);
    act_fsrc[a] = animals_ptr[0] + f * 128;
    act_fbank[a] = animals_ptr[1];
    act_attr[a] = 0x2C | (dir == D_LEFT ? 0x40 : 0);
}

static void scene(void) {
    static const u8 coat[5] = {0, 3, 5, 8, 9};      /* three guinea pigs, two hens */
    static const u8 sx[5] = {17, 19, 21, 15, 16};
    static const u8 sy[5] = {11, 12, 11, 12, 13};
    u16 t, k, a;
    s16 dx[5];
    game_new();
    pl[0].girl = 1;
    pl[0].style = 2;
    pl[1].style = 0;
    pl[1].hair = 1;
    pl[1].skin = 1;
    pl[1].shirt = 1;
    two_player = 1;
    ui_busy = 1;
    world_load(AREA_FARM, 13 * 16 + 8, 9 * 16, D_RIGHT);
    two_player = 0;
    act_x[1] = act_x[0] - 22;
    act_y[1] = act_y[0] + 6;
    /* the animals */
    eng_src = animals_ptr[2];
    eng_srcb = animals_ptr[3];
    eng_dst = (u16)&pal_ram[6 * 16];
    eng_dstb = 0x7E;
    eng_len = 32;
    eng_copy();
    pal_dirty |= 1 << 6;
    for (k = 0; k < 5; k++) {
        a = SLOT_ANIMAL + k;
        act_on[a] = 2;
        act_x[a] = sx[k] * 16 + 8;
        act_y[a] = sy[k] * 16 + 8;
        act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
        act_solid[a] = 0;
        dx[k] = (k & 1) ? 1 : -1;
        anim(a, coat[k], D_DOWN, 0);
    }
    ui_fade(0);
    for (t = 0; t < 230 && !skip; t++) {
        /* moonlight: subtract red and green, keep the blues */
        REG_CGWSEL = 0x00;
        REG_CGADSUB = 0x80 | 0x33;
        REG_COLDATA = 0x20 | 9;
        REG_COLDATA = 0x40 | 7;
        REG_COLDATA = 0x80 | 1;
        /* the farmers stroll toward the hutch, then turn to each other */
        for (k = 0; k < 2; k++) {
            if (t < 150) {
                if (t & 1) act_x[k] += 1;
                pl[k].step = 1;
                pl[k].face = D_RIGHT;
            } else {
                pl[k].step = 0;
                pl[k].face = k ? D_RIGHT : D_LEFT;
            }
            pl[k].anim++;
            player_frame_gfx(k);
        }
        /* guinea pigs hop back and forth, hens peck */
        for (k = 0; k < 5; k++) {
            u16 walking = ((t + k * 23) & 63) < 24;
            a = SLOT_ANIMAL + k;
            if (walking && (t & 1)) act_x[a] += dx[k];
            if (((t + k * 23) & 63) == 63) dx[k] = -dx[k];
            anim(a, coat[k], dx[k] > 0 ? D_RIGHT : D_LEFT, walking);
        }
        frame();
    }
    ui_fade(1);
    REG_CGADSUB = 0;
    hide_sprites();
}

/* ------------------------------------------------------------------ 2. the flyover */
static void fly(void) {
    u16 t, camx = 512, camy;
    setScreenOff();
    R(0x420C) = 0;
    hide_sprites();
    m7_upload(0);
    R(0x2105) = 7;              /* Mode 7 */
    R(0x211A) = 0x80;           /* outside the map: see-through to the night sky */
    R(0x212C) = 0x01;
    R(0x212D) = 0;
    R(0x2131) = 0;
    m7reg(0x211B, 0x100);
    m7reg(0x211C, 0);
    m7reg(0x211D, 0);
    m7reg(0x211E, 0x100);
    /* HDMA: scale (A and D) per scanline for the perspective floor, BG1 on below the horizon */
    src(10);
    R(0x4320) = 0x02;
    R(0x4321) = 0x1B;
    R(0x4322) = eng_src & 255;
    R(0x4323) = eng_src >> 8;
    R(0x4324) = eng_srcb;
    R(0x4330) = 0x02;
    R(0x4331) = 0x1E;
    R(0x4332) = eng_src & 255;
    R(0x4333) = eng_src >> 8;
    R(0x4334) = eng_srcb;
    src(11);
    R(0x4340) = 0x00;
    R(0x4341) = 0x2C;
    R(0x4342) = eng_src & 255;
    R(0x4343) = eng_src >> 8;
    R(0x4344) = eng_srcb;
    for (t = 0; t <= FLY_FRAMES; t++) {
        /* from the bottom of town up past the Bus Stop to the farmhouse */
        camy = 1000 - (t * 740) / FLY_FRAMES;
        /* the screen's bottom row looks at (camx, camy); see intro_gfx.py for the scale table */
        cam_x = camx - 128;
        cam_y = camy - M7_H0 + 1;
        if (t == 0) {
            m7reg(0x211F, camx);
            m7reg(0x2120, camy);
            R(0x420C) = 0x1C;
            R(0x2100) = 0x0F;
        }
        frame();
        m7reg(0x211F, camx);
        m7reg(0x2120, camy);
        if (skip) break;
    }
    R(0x420C) = 0;
}

/* ------------------------------------------------------------------ 3. the logo flies in */
static void logo_zoom(void) {
    u16 t, a = 4096, bright = 0;
    R(0x2100) = 0x80;
    R(0x420C) = 0;
    m7_upload(3);
    R(0x2105) = 7;
    R(0x211A) = 0x80;
    R(0x212C) = 0x01;
    m7reg(0x211B, a);
    m7reg(0x211C, 0);
    m7reg(0x211D, 0);
    m7reg(0x211E, a);
    m7reg(0x211F, 64);
    m7reg(0x2120, 44);
    cam_x = (64 - 128) & 0x1FFF;
    cam_y = ((44 - 112) + 1) & 0x1FFF;
    for (t = 0; t < 60 && !skip; t++) {
        a -= a >> 4;
        if (a < 128) a = 128;
        if (bright < 15 && (t & 3) == 3) bright++;
        frame();
        m7reg(0x211B, a);
        m7reg(0x211E, a);
        R(0x2100) = bright;
    }
}

/* ------------------------------------------------------------------ 4. the title logo */
static void logo_title(void) {
    u16 t = 0, b;
    static const u16 on_col[2] = {0x53BF, 0x1C42};  /* PRESS START: cream, or the night sky */
    R(0x2100) = 0x80;
    R(0x420C) = 0;
    hide_sprites();
    src(6);
    eng_dst = 0;
    eng_len = LOGO_CHR0_LEN;
    eng_vram();
    src(7);
    eng_dst = LOGO_CHR0_LEN / 2;
    eng_len = LOGO_CHR1_LEN;
    eng_vram();
    src(8);
    eng_dst = 0x5000;
    eng_len = 2048;
    eng_vram();
    src(9);
    eng_dst = 0;
    eng_len = 512;
    eng_cgram();
    R(0x2105) = 3;              /* Mode 3: BG1 in 256 colours */
    R(0x2107) = 0x50;
    R(0x210B) = 0x00;
    R(0x212C) = 0x01;
    R(0x2131) = 0;
    cam_x = 0;
    cam_y = 0;
    frame();
    for (b = 0; b <= 15; b++) {
        R(0x2100) = b;
        wait_frame();
    }
    skip = 0;
    while (!skip) {
        frame();
        t++;
        R(0x2121) = 2;
        R(0x2122) = on_col[(t >> 5) & 1] & 255;
        R(0x2122) = on_col[(t >> 5) & 1] >> 8;
    }
    for (b = 15; b > 0; b--) {
        R(0x2100) = b;
        wait_frame();
    }
    R(0x2100) = 0x80;
}

/* ------------------------------------------------------------------ 0. the studio logo */
void studio_logo(void) {
    u16 t, b;
    R(0x2100) = 0x80;
    R(0x420C) = 0;
    hide_sprites();
    src(12);
    eng_dst = 0;
    eng_len = STUDIO_CHR0_LEN;
    eng_vram();
    src(13);
    eng_dst = STUDIO_CHR0_LEN / 2;
    eng_len = STUDIO_CHR1_LEN;
    eng_vram();
    src(14);
    eng_dst = 0x5000;
    eng_len = 2048;
    eng_vram();
    src(15);
    eng_dst = 0;
    eng_len = 512;
    eng_cgram();
    R(0x2105) = 3;              /* Mode 3: BG1 in 256 colours */
    R(0x2107) = 0x50;
    R(0x210B) = 0x00;
    R(0x212C) = 0x01;
    R(0x2131) = 0;
    cam_x = 0;
    cam_y = 0;
    wait_frame();
    for (b = 0; b <= 15; b++) { R(0x2100) = b; wait_frame(); wait_frame(); }
    skip = 0;
    for (t = 0; t < 150 && !skip; t++) frame();
    for (b = 15; b > 0; b--) { R(0x2100) = b; wait_frame(); }
    R(0x2100) = 0x80;
    skip = 0;
}

void intro(void) {
    skip = 0;
    scene();
    if (!skip) fly();
    if (!skip) logo_zoom();
    logo_title();
    R(0x420C) = 0;
    ui_busy = 0;
}
