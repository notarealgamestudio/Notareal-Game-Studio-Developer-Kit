/* Goodwill - CANNOLINO: CASTELLO MINESTRONE, the cabinet the six brainrot toys unlock.
   A Mega Man style side-scroller (original characters): Cannolino blasts ricotta from his arm cannon through the
   Pasta Fields, the Kitchen Factory and Castello Minestrone to rescue Pirouetta from Barone Brodo.
   Physics from the ROM library: Super Mario World's 1/16-pixel speeds, gravity and terminal velocity (MarioAccel,
   CODE_00D90D), cut short when the jump button is let go; Oracles' knockback timer + invincibility flash
   (linkUpdateKnockback); LADX's GetVectorTowardsLink for aimed enemy shots; Oracles' weighted timers for enemy AI.
   The rooms are ordinary engine areas, streamed and scrolled by engine.asm; every sprite is drawn by hand here. */
#include <snes.h>
#include <string.h>
#include "game.h"

#define R8(a) (*(volatile u8 *)(a))
#define P_SOLID 1
#define P_LADDER 2
#define P_SPIKE 4
#define P_DEADLY 8
#define HPMAX 32
#define NEN 10
#define NSHOT 3
#define NEB 8
#define NFX 6

extern u16 eng_ready, spr_lim, snes_vblank_count;

/* player */
static s16 px, py, vx, vy;          /* 1/16 px; py = feet */
static u16 face, ground, climb, hp, inv, knock, shoot_t, charge, lives, dead_t, step_t;
/* player shots */
static s16 sx[NSHOT], sy[NSHOT], svx[NSHOT];
static u8 son[NSHOT], sbig[NSHOT];
/* enemies */
static s16 ex[NEN], ey[NEN], evx[NEN], evy[NEN], ebase[NEN];
static u8 eon[NEN], ek[NEN], ehp[NEN], et[NEN], eflash[NEN];
/* enemy bullets */
static s16 bx[NEB], by[NEB], bvx[NEB], bvy[NEB];
static u8 bon[NEB], bgrav[NEB];
/* effects */
static s16 fx_x[NFX], fx_y[NFX];
static u8 fx_t[NFX];
/* boss */
static s16 kx, ky, kvx, kvy;
u16 khp;
static u16 kon, kt, kstate, kflash, kind, kground;
u16 room;
static u16 stage, aw, quit, princess, won;
static s16 qx, qy;
u16 plat_start;                 /* test hook: first room */

/* ------------------------------------------------------------------ frame, map */
static void plat_wait(void) {
    u16 i, k;
    eng_ready = 1;
    WaitForVBlank();
    sound_frame();
    frame_count++;
    for (i = 0; i < 2; i++) {
        k = padsCurrent(i);
        pad_hit[i] = k & ~pad_now[i];
        pad_now[i] = k;
    }
}

static u16 prop(s16 x, s16 y) {
    if (y < 0) return 0;
    if (x < 0 || x >= (s16)(aw * 16)) return P_SOLID;
    if (y >= 224) return 0;
    return mt_prop[cells[(y >> 4) * 64 + (x >> 4)]];
}

static u16 solid(s16 x, s16 y) {
    return prop(x, y) & P_SOLID;
}

static void boom(s16 x, s16 y) {
    u16 k;
    for (k = 0; k < NFX; k++)
        if (!fx_t[k]) {
            fx_x[k] = x;
            fx_y[k] = y;
            fx_t[k] = 16;
            return;
        }
}

static void hurt(u16 dmg, s16 from_x) {
    if (inv || dead_t) return;
    sfx(SFX_HURT);
    hp = hp > dmg ? hp - dmg : 0;
    inv = 60;
    knock = 12;
    climb = 0;
    vx = (from_x < (px >> 4)) ? 20 : -20;
    vy = -24;
    if (!hp) dead_t = 1;
}

/* ------------------------------------------------------------------ the player */
static void player(void) {
    u16 k = pad_now[0], hit = pad_hit[0];
    s16 nx, x, y, i;
    if (dead_t) return;
    if (inv) inv--;
    x = px >> 4;
    y = py >> 4;
    /* ladders */
    if (!climb && !knock) {
        u16 lu = prop(x, y - 8) & P_LADDER, ld = prop(x, y + 4) & P_LADDER;
        if ((k & KEY_UP) && lu) climb = 1;
        else if ((k & KEY_DOWN) && ground && ld) {
            climb = 1;
            py += 6 << 4;
        }
        if (climb) {
            px = ((x & ~15) + 8) << 4;
            vx = 0;
            vy = 0;
        }
    }
    if (climb) {
        if (k & KEY_UP) py -= 20;
        if (k & KEY_DOWN) py += 20;
        y = py >> 4;
        u16 l_top = prop(px >> 4, y - 4) & P_LADDER, l_here = prop(px >> 4, y) & P_LADDER, s_below = solid(px >> 4, y + 1);
        if (!l_top) {
            /* climbed off the top: stand on the ladder's top cell */
            climb = 0;
            py = ((y + 4) & ~15) << 4;
            ground = 1;
        } else if (!l_here && s_below) {
            climb = 0;
        }
        if (hit & (KEY_B | KEY_A)) climb = 0;
        if (k & KEY_LEFT) face = 1;
        if (k & KEY_RIGHT) face = 0;
    } else {
        /* walking: Mega Man moves at a fixed 1.375 px a frame, no run-up */
        if (knock) {
            knock--;
        } else {
            vx = 0;
            if (k & KEY_LEFT) {
                vx = -22;
                face = 1;
            }
            if (k & KEY_RIGHT) {
                vx = 22;
                face = 0;
            }
        }
        if ((hit & (KEY_B | KEY_A)) && ground && !knock) {
            vy = -78;               /* about 4.9 px a frame up: a 3-tile jump */
            ground = 0;
            sfx(SFX_PLOP);
        }
        if (!(k & (KEY_B | KEY_A)) && vy < 0 && !knock) vy = 0;     /* let go: the jump stops rising */
        vy += 4;
        if (vy > 112) vy = 112;
        /* move across, blocked by walls at foot, waist and head height */
        nx = px + vx;
        x = (nx >> 4) + (vx > 0 ? 5 : -5);
        y = py >> 4;
        if (vx) {
            u16 w = solid(x, y - 2);
            w |= solid(x, y - 12);
            w |= solid(x, y - 22);
            if (w) nx = px;
        }
        px = nx;
        /* move up/down */
        py += vy;
        x = px >> 4;
        y = py >> 4;
        ground = 0;
        if (vy >= 0) {
            u16 f2 = solid(x - 4, y);
            f2 |= solid(x + 4, y);
            if (f2) {
                py = (y & ~15) << 4;
                vy = 0;
                ground = 1;
            }
        } else {
            u16 h2 = solid(x - 4, y - 24);
            h2 |= solid(x + 4, y - 24);
            if (h2) {
                py = (((y - 24) & ~15) + 16 + 24) << 4;
                vy = 0;
            }
        }
    }
    x = px >> 4;
    y = py >> 4;
    /* hazards */
    {
        u16 here = prop(x, y - 1);
        if (here & P_SPIKE) hurt(8, x + (face ? 8 : -8));
        if (here & P_DEADLY) y = 240;
    }
    if (y > 232) {
        hp = 0;
        dead_t = 1;
        sfx(SFX_HURT);
    }
    /* the ricotta cannon: tap Y for a pellet, hold to charge a blast */
    if (k & KEY_Y) {
        if (charge < 90) charge++;
        if (charge == 45) sfx(SFX_LEVEL_UP);
    }
    if ((hit & KEY_Y) || (!(k & KEY_Y) && charge >= 45)) {
        u16 big = !(k & KEY_Y) && charge >= 45;
        for (i = 0; i < NSHOT; i++)
            if (!son[i]) {
                son[i] = 1;
                sbig[i] = big;
                sx[i] = (x + (face ? -12 : 12)) << 4;
                sy[i] = (y - 13) << 4;
                svx[i] = face ? -80 : 80;
                shoot_t = 16;
                sfx(big ? SFX_SHIP : SFX_PICK);
                break;
            }
        if (!(k & KEY_Y)) charge = 0;
    }
    if (!(k & KEY_Y) && charge < 45) charge = 0;
    if (shoot_t) shoot_t--;
    if (vx && ground) step_t++;
}

static void shots(void) {
    u16 i, e;
    s16 x, y, cl = cam_x;
    for (i = 0; i < NSHOT; i++) {
        if (!son[i]) continue;
        sx[i] += svx[i];
        x = sx[i] >> 4;
        y = sy[i] >> 4;
        if (x < cl - 8 || x > cl + 264) {
            son[i] = 0;
            continue;
        }
        if (solid(x, y)) {
            son[i] = 0;
            continue;
        }
        for (e = 0; e < NEN; e++) {
            s16 dx, dy;
            if (!eon[e] || ek[e] == E_HEALTH) continue;
            dx = iabs(x - (ex[e] >> 4));
            dy = iabs(y - ((ey[e] >> 4) - 8));
            if (dx < 10 && dy < 10) {
                u16 d = sbig[i] ? 3 : 1;
                ehp[e] = ehp[e] > d ? ehp[e] - d : 0;
                eflash[e] = 6;
                sfx(SFX_HIT);
                if (!ehp[e]) {
                    eon[e] = 0;
                    boom(ex[e] >> 4, (ey[e] >> 4) - 8);
                    sfx(SFX_MONSTER_DIE);
                }
                if (!sbig[i]) son[i] = 0;
                break;
            }
        }
        if (son[i] && kon && !kflash) {
            s16 dx = iabs(x - (kx >> 4)), dy = iabs(y - ((ky >> 4) - 16));
            if (dx < 16 && dy < 16) {
                u16 d = sbig[i] ? 3 : 1;
                khp = khp > d ? khp - d : 0;
                kflash = 12;
                sfx(SFX_HIT);
                son[i] = 0;
            }
        }
    }
}

/* ------------------------------------------------------------------ enemies */
static void fire(s16 x, s16 y, s16 vxx, s16 vyy, u16 grav) {
    u16 k;
    for (k = 0; k < NEB; k++)
        if (!bon[k]) {
            bon[k] = 1;
            bx[k] = x << 4;
            by[k] = y << 4;
            bvx[k] = vxx;
            bvy[k] = vyy;
            bgrav[k] = grav;
            return;
        }
}

static void aim(s16 x, s16 y, s16 spd, s16 spread) {
    u16 a = (angle_to((px >> 4) - x, ((py >> 4) - 12) - y) + spread) & 255;
    fire(x, y, mul88(sin8(a), spd), -mul88(cos8(a), spd), 0);
}

static void enemies(void) {
    u16 e;
    s16 x, y, cl = cam_x, pxx = px >> 4, pyy = py >> 4;
    for (e = 0; e < NEN; e++) {
        if (!eon[e]) continue;
        x = ex[e] >> 4;
        y = ey[e] >> 4;
        if (x < cl - 48 || x > cl + 304) continue;      /* asleep off screen */
        if (eflash[e]) eflash[e]--;
        et[e]++;
        if (ek[e] == E_MEAT) {
            /* rolls along, turns at walls and ledges */
            s16 ahead = x + (evx[e] > 0 ? 8 : -8);
            u16 wall = solid(ahead, y - 8), floor_ = solid(ahead, y + 2);
            if (wall || !floor_) evx[e] = -evx[e];
            ex[e] += evx[e];
        } else if (ek[e] == E_OLIVE) {
            /* hops toward you every second */
            evy[e] += 4;
            if (evy[e] > 96) evy[e] = 96;
            ey[e] += evy[e];
            y = ey[e] >> 4;
            if (solid(x, y)) {
                ey[e] = (y & ~15) << 4;
                evy[e] = 0;
                evx[e] = 0;
                if (et[e] > 60) {
                    et[e] = 0;
                    evy[e] = -64;
                    evx[e] = pxx < x ? -16 : 16;
                }
            }
            if (!solid(x + (evx[e] > 0 ? 7 : -7), (ey[e] >> 4) - 8)) ex[e] += evx[e];
        } else if (ek[e] == E_FORK) {
            /* swoops in a wave, drifting toward you */
            ex[e] += pxx < x ? -10 : 10;
            ey[e] = ebase[e] + mul88(sin8(et[e] << 2), 24 << 4);
        } else if (ek[e] == E_POT) {
            if (et[e] >= 100) {
                et[e] = 0;
                aim(x, y - 10, 40, 0);
                sfx(SFX_CAST);
            }
        }
        /* touch damage / pick-ups */
        y = ey[e] >> 4;
        {
            s16 tdx = iabs(pxx - (ex[e] >> 4)), tdy = iabs((pyy - 12) - (y - 8));
            if (tdx >= 12 || tdy >= 18) continue;
        }
        {
            if (ek[e] == E_HEALTH) {
                eon[e] = 0;
                hp = hp + 10 > HPMAX ? HPMAX : hp + 10;
                sfx(SFX_EAT);
            } else {
                hurt(ek[e] == E_POT ? 2 : 3, ex[e] >> 4);
            }
        }
    }
    for (e = 0; e < NEB; e++) {
        if (!bon[e]) continue;
        bx[e] += bvx[e];
        by[e] += bvy[e];
        if (bgrav[e]) bvy[e] += 3;
        x = bx[e] >> 4;
        y = by[e] >> 4;
        if (x < cl - 16 || x > cl + 272 || y < -16 || y > 232) {
            bon[e] = 0;
            continue;
        }
        {
            s16 tdx = iabs(x - pxx), tdy = iabs(y - (pyy - 12));
            if (tdx < 8 && tdy < 12) {
                bon[e] = 0;
                hurt(3, x);
            }
        }
    }
    for (e = 0; e < NFX; e++)
        if (fx_t[e]) fx_t[e]--;
}

/* ------------------------------------------------------------------ the bosses */
static void boss(void) {
    s16 x, y, pxx = px >> 4;
    if (!kon) return;
    if (kflash) kflash--;
    kt++;
    x = kx >> 4;
    y = ky >> 4;
    if (kind == 1) {
        /* Polpettone: crouch, leap at you, land with a thud that rolls two meatball crumbs out */
        kvy += 4;
        if (kvy > 112) kvy = 112;
        ky += kvy;
        kx += kvx;
        y = ky >> 4;
        x = kx >> 4;
        if (x < 24) kx = 24 << 4;
        if (x > aw * 16 - 24) kx = (aw * 16 - 24) << 4;
        if (solid(x, y)) {
            ky = (y & ~15) << 4;
            if (!kground) {
                sfx(SFX_ROCK);
                fire(x - 12, (ky >> 4) - 6, -32, 0, 0);
                fire(x + 12, (ky >> 4) - 6, 32, 0, 0);
            }
            kground = 1;
            kvy = 0;
            kvx = 0;
            if (kt > (khp < 14 ? 30 : 50)) {
                kt = 0;
                kground = 0;
                kvy = -88;
                kvx = sdiv((pxx - x) << 4, 44);
            }
        }
    } else if (kind == 2) {
        /* Grattugia Cavaliere: march at you, stop and lob three cheese wedges, then a dash */
        kvy += 4;
        if (kvy > 112) kvy = 112;
        ky += kvy;
        y = ky >> 4;
        if (solid(x, y)) {
            ky = (y & ~15) << 4;
            kvy = 0;
        }
        if (kstate == 0) {
            kvx = pxx < x ? -16 : 16;
            if (kt > 60) {
                kstate = 1;
                kt = 0;
            }
        } else if (kstate == 1) {
            kvx = 0;
            if (kt == 10 || kt == 25 || kt == 40) {
                fire(x, (ky >> 4) - 24, pxx < x ? -36 : 36, -60, 1);
                sfx(SFX_CAST);
            }
            if (kt > 50) {
                kstate = 2;
                kt = 0;
                kvx = pxx < x ? -56 : 56;
                sfx(SFX_PUNCH);
            }
        } else if (kt > 30) {
            kstate = 0;
            kt = 0;
        }
        kx += kvx;
        x = kx >> 4;
        if (x < 28) {
            kx = 28 << 4;
            kvx = 0;
        }
        if (x > aw * 16 - 28) {
            kx = (aw * 16 - 28) << 4;
            kvx = 0;
        }
    } else {
        /* Barone Brodo: floats across the hall, sprays a three-way splash of noodles at you, rains soup */
        kx = (128 << 4) + mul88(sin8(kt), 88 << 4);
        ky = (128 << 4) + mul88(sin8(kt << 1), 12 << 4);
        x = kx >> 4;
        y = ky >> 4;
        if ((kt % (khp < 14 ? 50 : 70)) == 0) {
            aim(x, y - 16, 40, 0);
            aim(x, y - 16, 40, 12);
            aim(x, y - 16, 40, 244);
            sfx(SFX_CAST);
        }
        if ((kt % 150) == 75) {
            u16 k;
            for (k = 0; k < 4; k++) fire(32 + k * 60 + (rnd() & 15), 16, 0, 16, 1);
            sfx(SFX_WATER);
        }
    }
    /* touching the boss hurts */
    {
        s16 tdx = iabs(pxx - x), tdy = iabs(((py >> 4) - 12) - (y - 16));
        if (tdx < 18 && tdy < 26) hurt(4, x);
    }
    if (!khp) {
        kon = 0;
        boom(x - 8, y - 20);
        boom(x + 8, y - 10);
        boom(x, y - 24);
        sfx(SFX_TREE_FALL);
    }
}

/* ------------------------------------------------------------------ drawing */
static void draw(void) {
    s16 cl = cam_x, x, y;
    u16 i, t, a, f;
    spr_begin();
    /* HUD-ish: nothing (bars are BG3) */
    if (!dead_t && (!inv || (frame_count & 2))) {
        x = (px >> 4) - cl - 8;
        y = (py >> 4) - 32;
        if (climb) t = PF_CLIMB;
        else if (knock) t = PF_HURT;
        else if (!ground) t = shoot_t ? PF_JUMP_S : PF_JUMP;
        else if (vx) {
            static const u8 runs[4] = {0, 1, 2, 1};
            f = runs[(step_t >> 3) & 3];
            t = shoot_t ? PF_RUN0_S : PF_RUN0;
            t += f * 2;
        } else t = shoot_t ? PF_STAND_S : PF_STAND;
        a = 0x30 | (face ? 0x40 : 0);
        if (climb && ((py >> 6) & 1)) a ^= 0x40;
        spr(x, y, t, a, 0);
        spr(x, y + 16, t + 32, a, 0);
        if (charge >= 45 && (frame_count & 4)) spr(x + (face ? -10 : 10), y + 12, PF_SHOT, 0x30 | (5 << 1), 0);
    }
    for (i = 0; i < NSHOT; i++)
        if (son[i]) spr((sx[i] >> 4) - cl - 8, (sy[i] >> 4) - 8, sbig[i] ? PF_BLAST : PF_SHOT, 0x30 | (5 << 1), 0);
    for (i = 0; i < NEB; i++)
        if (bon[i]) spr((bx[i] >> 4) - cl - 8, (by[i] >> 4) - 8, PF_PEA, 0x30 | (5 << 1), 0);
    for (i = 0; i < NFX; i++)
        if (fx_t[i]) spr(fx_x[i] - cl - 8, fx_y[i] - 8, fx_t[i] > 8 ? PF_BOOM0 : PF_BOOM1, 0x30 | (5 << 1), 0);
    if (kon && (!kflash || (frame_count & 2))) {
        static const u16 base_t[4] = {0, PF_MEATB0, PF_GRAT0, PF_BARO0};
        t = base_t[kind] + (((kt >> 4) & 1) ? 4 : 0);
        a = 0x30 | ((kind == 3 ? 3 : 2) << 1) | ((px < kx && kind != 3) ? 0 : 0x40);
        if (kind == 3) a &= ~0x40;
        spr((kx >> 4) - cl - 16, (ky >> 4) - 32, t, a, 1);
    }
    if (princess) {
        t = ((frame_count >> 4) & 1) ? PF_PRIN1 : PF_PRIN0;
        spr(qx - cl - 8, qy - 32, t, 0x30 | (4 << 1), 0);
        spr(qx - cl - 8, qy - 16, t + 32, 0x30 | (4 << 1), 0);
    }
    for (i = 0; i < NEN; i++) {
        static const u8 et0[6] = {0, PF_MEAT0, PF_OLIVE0, PF_FORK0, PF_POT0, PF_HEALTH};
        if (!eon[i]) continue;
        x = (ex[i] >> 4) - cl;
        if (x < -16 || x > 272) continue;
        if (eflash[i] & 2) continue;
        t = et0[ek[i]];
        if (ek[i] != E_HEALTH && ((et[i] >> 3) & 1)) t += 2;
        a = 0x30 | ((ek[i] == E_HEALTH ? 0 : 1) << 1);
        if (ek[i] == E_MEAT && evx[i] > 0) a |= 0x40;
        if (ek[i] == E_FORK && (px >> 4) > (ex[i] >> 4)) a |= 0x40;
        spr(x - 8, (ey[i] >> 4) - 16, t, a, 0);
    }
    spr_end();
}

static void bar(u16 x0, u16 v, u16 max) {
    u16 n = (v * 32) / max, k;
    for (k = 0; k < 4; k++) {
        u16 w = n > 8 ? 8 : n;
        ui_put(x0 + k, 1, UI_BAR0 + w, v * 4 < max ? 3 : 2);
        n -= w;
    }
}

/* ------------------------------------------------------------------ rooms */
static void load_room(u16 r) {
    u16 a = pl_rooms[r * 4], off = pl_rooms[r * 4 + 2], n = pl_rooms[r * 4 + 3], k, e = 0;
    s16 stx = 32, sty = 160;
    stage = pl_rooms[r * 4 + 1];
    room = r;
    ui_fade(1);
    world_load(a, 32, 160, D_RIGHT);
    setScreenOff();
    for (k = 0; k < NACT; k++) act_on[k] = 0;
    memset(npc_actor, 0, NPC_COUNT);
    aw = area_w;
    /* sprites: the whole sheet, both name tables, and palettes 0-5 */
    eng_src = pl_spr_ptr[0];
    eng_srcb = pl_spr_ptr[1];
    eng_len = pl_spr_ptr[2];
    eng_dst = 0x6000;
    eng_vram();
    eng_src = pl_spr_ptr[3];
    eng_srcb = pl_spr_ptr[4];
    eng_dst = (u16)pal_ram;
    eng_dstb = 0x7E;
    eng_len = 6 * 32;
    eng_copy();
    pal_dirty = 0x3F;
    memset(son, 0, NSHOT);
    memset(eon, 0, NEN);
    memset(bon, 0, NEB);
    memset(fx_t, 0, NFX);
    kon = 0;
    kind = 0;
    khp = 1;
    princess = 0;
    for (k = 0; k < n; k++) {
        u16 kk = pl_ents[(off + k) * 3], x = pl_ents[(off + k) * 3 + 1], y = pl_ents[(off + k) * 3 + 2];
        if (kk == E_START) {
            stx = x * 16 + 8;
            sty = y * 16 + 16;
        } else if (kk == E_BOSS) {
            kon = 1;
            kind = stage;
            khp = HPMAX;
            kx = (x * 16 + 8) << 4;
            ky = (y * 16 + 16) << 4;
            kvx = kvy = 0;
            kt = 0;
            kstate = 0;
            kflash = 0;
            kground = 0;
        } else if (kk == E_PRINCESS) {
            princess = 1;
            qx = x * 16 + 8;
            qy = y * 16 + 16;
        } else if (e < NEN) {
            eon[e] = 1;
            ek[e] = kk;
            ex[e] = (x * 16 + 8) << 4;
            ey[e] = (y * 16 + 16) << 4;
            ebase[e] = ey[e] - (8 << 4);
            evx[e] = kk == E_MEAT ? -8 : 0;
            evy[e] = 0;
            ehp[e] = kk == E_POT ? 3 : (kk == E_OLIVE ? 1 : 2);
            et[e] = e * 23;
            eflash[e] = 0;
            e++;
        }
    }
    px = stx << 4;
    py = sty << 4;
    vx = vy = 0;
    face = 0;
    climb = 0;
    knock = 0;
    inv = 30;
    charge = 0;
    dead_t = 0;
    ground = 1;
    cam_x = 0;
    cam_y = 0;
    eng_redraw();
    memset(bg3map, 0, 2048);
    ui_num_at(6, 1, lives, 1, 0);
    bg3_dirty = 1;
    music(stage == 3 ? MUS_MINE : (stage == 2 ? MUS_BUSSTOP : MUS_BRAWLER));
    setScreenOn();
    ui_fade(0);
}

static void camera(void) {
    s16 c = (px >> 4) - 128, maxc = aw * 16 - 256;
    if (c < 0) c = 0;
    if (c > maxc) c = maxc;
    cam_x = c;
    cam_y = 0;
    eng_scroll();
}

void plat_play(void) {
    u16 t = 0;
    mini_begin();
    spr_lim = 512;
    lives = 3;
    hp = HPMAX;
    won = 0;
    quit = 0;
    t = plat_start < PL_ROOMS ? plat_start : 0;
    plat_start = 0;
    load_room(t);
    if (!t) {
        ui_say(MSG_PL_INTRO, 0);
        ui_say(MSG_PL_KEYS, 0);
    }
    ui_busy = 1;
    memset(bg3map, 0, 2048);
    ui_num_at(6, 1, lives, 1, 0);
    while (!quit) {
        player();
        shots();
        enemies();
        boss();
        camera();
        draw();
        bar(1, hp, HPMAX);
        if (kon || kind) {
            if (kon) bar(27, khp, HPMAX);
        }
        plat_wait();
        t++;
        if (pad_hit[0] & KEY_START) {
            quit = 1;
            break;
        }
        if (dead_t) {
            if (++dead_t == 2) {
                boom(px >> 4, (py >> 4) - 12);
                music_stop();
            }
            if (dead_t > 90) {
                if (!--lives) {
                    ui_say(MSG_PL_OVER, 0);
                    break;
                }
                hp = HPMAX;
                load_room(room);
            }
            continue;
        }
        /* walked off the right edge: the next room */
        if ((px >> 4) > (s16)(aw * 16 - 10) && !kon) {
            if ((room % 3) < 2) load_room(room + 1);
        }
        /* a boss beaten */
        if ((room % 3) == 2 && !kon && kind == stage && khp == 0) {
            kind = 0;
            ui_wait_frames(60);
            if (stage < 3) {
                sfx(SFX_FANFARE);
                ui_say(stage == 1 ? MSG_PL_CLEAR1 : MSG_PL_CLEAR2, 0);
                ui_busy = 1;
                hp = HPMAX;
                load_room(room + 1);
            } else {
                sfx(SFX_FANFARE);
                ui_say(MSG_PL_SAVED, 0);
                ui_say(MSG_PL_END, 0);
                won = 1;
                break;
            }
        }
    }
    if (won) job.plat_done = 1;
    music_stop();
    spr_lim = 160;
    spr_begin();
    spr_end();
}
