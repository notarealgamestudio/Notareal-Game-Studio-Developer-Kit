/* Goodwill - the arcade corner at Shawn's Flea Market, and what every minigame shares:
   the Mode 7 scene loader, sprites, fixed-point helpers, the brainrot toys and the cabinet they unlock. */
#include <snes.h>
#include <string.h>
#include "game.h"

#define R8(a) (*(volatile u8 *)(a))

extern u16 spr_lim, spr_x, spr_y, spr_t, spr_a, spr_big, m_a, m_b, m_c, m_r, m_rh;
void spr_put(void);
void m_mul88(void);
void m_muldiv(void);
void m_div(void);

/* ------------------------------------------------------------------ maths (Oracle of Ages angles: 0 = up,
   clockwise, 256 to a turn; objectApplySpeed-style sin/cos from a table) */
s16 iabs(s16 v) {
    if (v < 0) return -v;
    return v;
}

s16 mul88(s16 a, s16 b) {
    m_a = a;
    m_b = b;
    m_mul88();
    return (s16)m_r;
}

s16 muldiv(s16 a, s16 b, s16 c) {
    m_a = a;
    m_b = b;
    m_c = c;
    m_muldiv();
    return (s16)m_r;
}

s16 sdiv(s16 a, s16 c) {
    m_a = a;
    m_c = c;
    m_div();
    return (s16)m_r;
}

s16 sin8(u16 a) {
    return (s16)m7_sin[a & 255];
}

s16 cos8(u16 a) {
    return (s16)m7_sin[(a + 64) & 255];
}

/* atan(k/32) in 256ths of a turn */
static const u8 at_tab[33] = {0, 1, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
                              26, 27, 27, 28, 29, 30, 31, 31, 32, 32};

/* direction from (0,0) toward (dx,dy): Oracles' angle_towards, 256 steps */
u16 angle_to(s16 dx, s16 dy) {
    u16 ax = iabs(dx), ay = iabs(dy), a;
    while (ax > 1000 || ay > 1000) {
        ax >>= 1;
        ay >>= 1;
    }
    if (!ax && !ay) return 0;
    if (ax <= ay) a = at_tab[(ax << 5) / ay];
    else a = 64 - at_tab[(ay << 5) / ax];
    if (dx >= 0) {
        if (dy < 0) return a;
        return 128 - a;
    }
    if (dy >= 0) return 128 + a;
    return (256 - a) & 255;
}

/* ------------------------------------------------------------------ sprites */
void spr(s16 x, s16 y, u16 t, u16 a, u16 big) {
    spr_x = x;
    spr_y = y;
    spr_t = t;
    spr_a = a;
    spr_big = big;
    spr_put();
}

void mini_sprites(void) {
    eng_src = m7spr_ptr[0];
    eng_srcb = m7spr_ptr[1];
    eng_dst = 0x6000;
    eng_len = 160 * 32;         /* tiles 0..159; the skyline's tiles follow from 160 */
    eng_vram();
    eng_src = m7spr_ptr[2];
    eng_srcb = m7spr_ptr[3];
    eng_dst = 128;
    eng_len = 4 * 32;
    eng_cgram();
}

/* ------------------------------------------------------------------ entering / leaving a minigame */
void mini_begin(void) {
    u16 a;
    ui_fade(1);
    setScreenOff();
    for (a = 0; a < NACT; a++) act_on[a] = 0;
    icons_hide(0, 10);
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    pal_dirty = 0;
    ui_busy = 1;
    spr_lim = 160;
}

void mini_end(u16 a, u16 x, u16 y, u16 face) {
    ui_fade(1);
    video_reset();
    ui_busy = 0;
    world_load(a, x, y, face);
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    ui_hud_force();
    music_for_area(a);
    ui_fade(0);
}

/* a Mode 7 scene: ground (map + tiles + 64 colours at 192), skyline (BG2 tiles at $7000, map at $5800, palettes 4-7),
   BG1 blanked for the Mode 1 sky band (map at $5000 all tile 0, tile 0 blank) */
void m7_scene(u16 si) {
    u16 b = si * 13;
    setScreenOff();
    R8(0x420C) = 0;
    eng_src = m7_scn[b + 0];
    eng_srcb = m7_scn[b + 1];
    eng_len = 16384;
    eng_ax = 0;
    eng_m7();
    eng_src = m7_scn[b + 2];
    eng_srcb = m7_scn[b + 3];
    eng_len = 16384;
    eng_ax = 1;
    eng_m7();
    eng_src = m7_scn[b + 4];
    eng_srcb = m7_scn[b + 5];
    eng_dst = 192;
    eng_len = 128;
    eng_cgram();
    eng_src = m7_scn[b + 6];
    eng_srcb = m7_scn[b + 7];
    eng_len = m7_scn[b + 8];
    eng_dst = 0x6000 + 160 * 16;
    eng_vram();
    eng_src = m7_scn[b + 9];
    eng_srcb = m7_scn[b + 10];
    eng_len = 4096;
    eng_dst = 0x5800;
    eng_vram();
    eng_src = m7_scn[b + 11];
    eng_srcb = m7_scn[b + 12];
    eng_dst = 64;
    eng_len = 128;
    eng_cgram();
    eng_dst = 0x5000;
    eng_len = 4096;
    mini_vclear();
    R8(0x2107) = 0x51;          /* BG1 map $5000, 64x32 (blank) */
    R8(0x2108) = 0x59;          /* BG2 map $5800, 64x32 (skyline) */
    R8(0x210B) = 0x66;          /* BG1 and BG2 tiles at $6000, shared with the sprites (tile 0 blank) */
    R8(0x212C) = 0x17;
    R8(0x212D) = 0;
    R8(0x2130) = 0;
    R8(0x2131) = 0;
    R8(0x211A) = 0xC0;
    m7_split = 72;
    /* the backdrop (seen above a lowered skyline) is the top of the sky */
    R8(0x2121) = 0;
    R8(0x2122) = 0x2A;
    R8(0x2122) = 0x72;
    pal_dirty = 0;              /* sprite palettes 4-7 share colours 192-255 with the ground */
    sky_y = 0xFFFF;             /* BG rows show one line late: -1 lines the panorama up with the split */
}

/* the standing storefront picture replaces the skyline (BG2) for the opening's fixed close shots */
void m7_facade(void) {
    u16 b = M7_SCENES * 13;
    eng_src = m7_scn[b + 0];
    eng_srcb = m7_scn[b + 1];
    eng_len = m7_scn[b + 2];
    eng_dst = 0x6000 + 160 * 16;
    eng_vram();
    eng_src = m7_scn[b + 3];
    eng_srcb = m7_scn[b + 4];
    eng_len = 4096;
    eng_dst = 0x5800;
    eng_vram();
    eng_src = m7_scn[b + 5];
    eng_srcb = m7_scn[b + 6];
    eng_dst = 64;
    eng_len = 128;
    eng_cgram();
}

/* ------------------------------------------------------------------ the brainrot toys */
static const u8 toy_items[6] = {IT_LEONE_LAVATRICE, IT_GNOCCO_RAZZETTO, IT_FISARMONITARTA,
                                IT_POLPO_PIANOFORTE, IT_ZEBRA_SCOOTERINA, IT_MOZZATOSAERBA};

void toys_check(u16 p, u16 item) {
    u16 k, n = 0;
    for (k = 0; k < 6; k++)
        if (toy_items[k] == item) job.toys |= 1 << k;
    for (k = 0; k < 6; k++)
        if (job.toys & (1 << k)) n++;
    for (k = 0; k < 6; k++)
        if (toy_items[k] == item) break;
    if (k == 6) return;
    ui_pad = p;
    if (n == 6 && !job.plat_unlocked) {
        job.plat_unlocked = 1;
        sfx(SFX_FANFARE);
        ui_say(MSG_TOYS_ALL, 0);
    } else if (n < 6) {
        ui_say_num(MSG_TOYS_COUNT, 0, n);
    }
}

/* ------------------------------------------------------------------ the cabinets */
static u16 pay(u16 p) {
    ui_pad = p;
    if (gold < 1) {
        ui_say(MSG_NO_QUARTERS, 0);
        return 0;
    }
    if (!ui_yesno(MSG_INSERT_COIN)) return 0;
    gold -= 1;
    sfx(SFX_COIN);
    return 1;
}

void arcade_play(u16 p, u16 game) {
    u16 x = act_x[0], y = act_y[0], labels[4], pick, a0 = area;
    ui_pad = p;
    if (game == GAME_RACER) {
        if (!pay(p)) return;
        labels[0] = W_BLUEGRASS;
        labels[1] = W_DESERT;
        labels[2] = W_NEON_CITY;
        labels[3] = W_BACK;
        pick = ui_menu(4, labels, 0);
        if (pick == 3) {
            gold += 1;
            return;
        }
        racer_play(pick);
        mini_end(a0, x, y, D_UP);
        if (racer_place == 1) {
            sfx(SFX_FANFARE);
            inv_add(p, IT_PRIZE_TICKET, 1);
        }
        ui_say_num(MSG_RACE_DONE, 0, racer_place);
        if (racer_time < 9999) ui_say_num(MSG_RACE_TIME, 0, racer_time / 10);
        if (!job.race_best || racer_time < job.race_best) {
            job.race_best = racer_time;
            ui_say(MSG_NEW_RECORD, 0);
        }
        return;
    }
    if (game == GAME_HOCKEY) {
        if (!pay(p)) return;
        hockey_play();
        mini_end(a0, x, y, D_UP);
        if (hockey_you > hockey_cpu) {
            sfx(SFX_FANFARE);
            inv_add(p, IT_PRIZE_TICKET, 1);
            ui_say_num(MSG_HOCKEY_WIN, 0, hockey_you);
            if (hockey_you - hockey_cpu > job.arcade_best[0]) job.arcade_best[0] = hockey_you - hockey_cpu;
        } else {
            ui_say_num(MSG_HOCKEY_LOSE, 0, hockey_you);
        }
        return;
    }
    if (game == GAME_CLAW) {
        if (!pay(p)) return;
        claw_play();
        mini_end(a0, x, y, D_UP);
        if (claw_won) {
            inv_add(p, IT_CLAW_PLUSH, 1);
            ui_say(MSG_CLAW_WIN, 0);
        } else {
            ui_say(MSG_CLAW_LOSE, 0);
        }
        return;
    }
    if (game == GAME_OLD) {
        if (!job.plat_unlocked) {
            ui_say(MSG_OLD_LOCKED, 0);
            return;
        }
        if (!pay(p)) return;
        plat_start = 0;
        plat_play();
        mini_end(a0, x, y, D_UP);
        if (job.plat_done) ui_say(MSG_PLAT_WON, 0);
        return;
    }
    ui_say(MSG_SOON, 0);
}
