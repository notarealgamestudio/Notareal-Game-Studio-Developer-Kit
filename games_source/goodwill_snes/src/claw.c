/* Goodwill - the claw machine at Shawn's arcade ("Claw City").
   Steer the claw with LEFT/RIGHT, A drops it. Where it closes over a plush decides the grip (dead centre is a good
   bet, an edge is a long shot) and the grip can slip on the way up: weighted rolls, like the odds tables in the ROM
   library (Oracles' getRandomIndexFromProbabilityDistribution, Pokemon Red's slot machine reel odds). */
#include <snes.h>
#include <string.h>
#include "game.h"

#define R8(a) (*(volatile u8 *)(a))
#define NPZ 7

u16 claw_won;
static s16 cx, cy, pzx[NPZ], pzy[NPZ];
static u8 pzk[NPZ], pzon[NPZ];
static u16 phase, timer, closed, held;

static void draw(void) {
    s16 y;
    u16 k;
    spr_begin();
    spr(cx - 16, cy - 2, closed ? 4 : 0, 0x30, 1);
    for (y = cy - 14; y > CL_T - 10; y -= 16) spr(cx - 8, y, 8, 0x30, 0);
    for (k = 0; k < NPZ; k++)
        if (pzon[k]) spr(pzx[k] - 8, pzy[k] - 8, 10 + (pzk[k] % 3) * 2 + (pzk[k] / 3) * 32, 0x30, 0);
    spr_end();
}

static void frame(void) {
    draw();
    wait_frame();
    timer++;
}

void claw_play(void) {
    u16 k, best, r;
    s16 d, bd;
    mini_begin();
    eng_src = cl_ptr[0];
    eng_srcb = cl_ptr[1];
    eng_len = cl_ptr[2];
    eng_dst = 0x0000;
    eng_vram();
    eng_src = cl_ptr[3];
    eng_srcb = cl_ptr[4];
    eng_len = 4096;
    eng_dst = 0x5800;
    eng_vram();
    eng_src = cl_ptr[5];
    eng_srcb = cl_ptr[6];
    eng_dst = 32;
    eng_len = 128;
    eng_cgram();
    eng_src = cl_ptr[7];
    eng_srcb = cl_ptr[8];
    eng_len = cl_ptr[9];
    eng_dst = 0x6000;
    eng_vram();
    eng_src = cl_ptr[10];
    eng_srcb = cl_ptr[11];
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
    for (k = 0; k < NPZ; k++) {
        pzon[k] = 1;
        pzk[k] = rnd() % 6;
        pzx[k] = 98 + k * 17 + (rnd() & 3);
        pzy[k] = CL_FLOOR - 2 - (k & 1) * 5;
    }
    cx = 128;
    cy = CL_T + 8;
    closed = 0;
    held = 0xFF;
    claw_won = 0;
    timer = 0;
    music(MUS_BEACH);
    draw();
    setScreenOn();
    ui_fade(0);
    /* steer: 15 seconds, A drops */
    while (timer < 900) {
        if (pad_now[0] & KEY_LEFT) cx -= 2;
        if (pad_now[0] & KEY_RIGHT) cx += 2;
        if (cx < CL_L + 52) cx = CL_L + 52;
        if (cx > CL_R - 16) cx = CL_R - 16;
        if (pad_hit[0] & (KEY_A | KEY_B)) break;
        if (pad_hit[0] & KEY_START) {
            music_stop();
            return;
        }
        frame();
    }
    sfx(SFX_MENU_OK);
    /* down */
    while (cy + 22 < CL_FLOOR - 6) {
        cy++;
        frame();
    }
    /* close, and see what it caught */
    closed = 1;
    sfx(SFX_PICK);
    best = 0xFF;
    bd = 99;
    for (k = 0; k < NPZ; k++) {
        if (!pzon[k]) continue;
        d = iabs(pzx[k] - cx);
        if (d < bd) {
            bd = d;
            best = k;
        }
    }
    r = rnd() & 255;
    if (best != 0xFF && ((bd < 4 && r < 200) || (bd < 8 && r < 120) || (bd < 12 && r < 50))) held = best;
    for (k = 0; k < 20; k++) frame();
    /* up, the grip may slip */
    while (cy > CL_T + 8) {
        cy--;
        if (held != 0xFF) {
            pzx[held] = cx;
            pzy[held] = cy + 24;
            if ((timer & 15) == 0 && (rnd() & 255) < 7) {
                sfx(SFX_ERROR);
                pzy[held] = CL_FLOOR - 2;
                held = 0xFF;
            }
        }
        frame();
    }
    /* over to the chute */
    while (cx > CL_CHUTE) {
        cx--;
        if (held != 0xFF) pzx[held] = cx;
        frame();
    }
    closed = 0;
    sfx(SFX_PLOP);
    if (held != 0xFF) {
        while (pzy[held] < CL_B - 12) {
            pzy[held] += 2;
            frame();
        }
        claw_won = pzk[held] + 1;
        sfx(SFX_FANFARE);
    }
    for (k = 0; k < 60; k++) frame();
    music_stop();
}
