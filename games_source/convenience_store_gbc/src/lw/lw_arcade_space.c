/* SPACE FORCE III - a side-scrolling shooter cabinet (original game in the classic horizontal-shmup mould).
 * A fires (hold for auto-fire), B spends the power meter: every capsule moves the meter one step
 * SPEED -> DOUBLE -> SHIELD, and B buys whatever is lit. Waves of darts and saucers; after 30 kills
 * the Belt Core arrives. Kill it and the next loop is faster. START pauses, SELECT while paused quits.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"
#include "lw/gen_arc_sf3.h"

#define SP_SHIP 0
#define SP_SHIELD 2
#define SP_SHOT 3
#define SP_EN 7
#define SP_ES 13
#define SP_CAP 16
#define SP_BOSS 17

#define NSHOT 4
#define NEN 6
#define NES 3

#define K_NONE 0
#define K_DART 1
#define K_SAUCER 2
#define K_BOOM 3

static uint8_t px, py, lives, inv, spd, dbl, shield, sel, cool, dead_t, dirty;
static uint16_t score;
static uint8_t sx[NSHOT], sy[NSHOT], son[NSHOT];
static int8_t sdy[NSHOT];
static uint8_t ex[NEN], ey[NEN], eb[NEN], ek[NEN], et[NEN], ecar[NEN];
static uint8_t bx[NES], by[NES], bon[NES];
static int8_t bdx[NES], bdy[NES];
static uint8_t cx, cy, con;
static uint8_t boss, bossx, bossy, bosshp, bosst, boss_flash;
static int8_t bossdy;
static uint8_t kills, loop, gap, scroll, frame;
static uint8_t wave_y, wave_n, wave_k;

static const int8_t sine[16] = {0, 5, 8, 11, 12, 11, 8, 5, 0, -5, -8, -11, -12, -11, -8, -5};
static const char *const meter[4] = {"", " [SPEED]", " [DOUBLE]", " [SHIELD]"};

static void spr(uint8_t n, uint8_t tile, uint8_t pal, uint8_t x, uint8_t y) {
    arc_spr(n, tile, pal, (uint8_t)(x + 8), (uint8_t)(y + 16));
}

static void off(uint8_t n) {
    arc_spr(n, 0, 0, 0, 0);
}

/* |a-b| <= r with 8-bit wrap */
static uint8_t near(uint8_t a, uint8_t b, uint8_t r) {
    return (uint8_t)(a - b + r) <= (uint8_t)(r + r);
}

static void add(uint16_t v) {
    if (score < 60000u) score += v;
    dirty = 1;
}

static void hud(void) {
    strcpy(ui_text, "");
    arc_num(score);
    strcat(ui_text, " x");
    ui_text[strlen(ui_text) + 1] = 0;
    ui_text[strlen(ui_text)] = (char)('0' + (lives > 9 ? 9 : lives));
    strcat(ui_text, meter[sel]);
    if (loop) {
        strcat(ui_text, " L");
        ui_text[strlen(ui_text) + 1] = 0;
        ui_text[strlen(ui_text)] = (char)('1' + (loop > 8 ? 8 : loop));
    }
    arc_hud();
    dirty = 0;
}

static void field(void) {
    uint8_t x, y, r, t;
    for (y = 0; y < 15; y++) {
        for (x = 0; x < 32; x++) {
            r = arc_rand();
            t = r < 222 ? 0 : (uint8_t)(1 + r % 3);
            set_bkg_tile_xy(x, y, t);
        }
    }
    fill_bkg_rect(0, 15, 32, 1, 4);
    fill_bkg_rect(0, 16, 32, 2, 5);
    VBK_REG = 1;
    fill_bkg_rect(0, 15, 32, 3, 1);
    VBK_REG = 0;
}

static void respawn(void) {
    uint8_t i;
    px = 16;
    py = 56;
    inv = 120;
    for (i = 0; i < NES; i++) {
        bon[i] = 0;
        off((uint8_t)(SP_ES + i));
    }
    dirty = 1;
}

static void kill_enemy(uint8_t i) {
    add(ek[i] == K_SAUCER ? 150 : 100);
    if (ecar[i] && !con) {
        con = 1;
        cx = ex[i];
        cy = ey[i];
    }
    ek[i] = K_BOOM;
    et[i] = 0;
    kills++;
    sound_effect();
}

static void hurt(void) {
    if (inv || dead_t) return;
    if (shield) {
        shield--;
        inv = 40;
        sound_chime();
        return;
    }
    dead_t = 50;
    spd = dbl = sel = 0;
    sound_effect();
    dirty = 1;
}

static void fire(void) {
    uint8_t i, need = dbl ? 2 : 1, made = 0;
    for (i = 0; i < NSHOT && made < need; i++) {
        if (son[i]) continue;
        son[i] = 1;
        sx[i] = (uint8_t)(px + 12);
        sy[i] = py;
        sdy[i] = made ? -2 : 0;
        made++;
    }
    if (made) cool = 7;
}

static void player(void) {
    uint8_t step, k = arc_keys;
    if (dead_t) {
        dead_t--;
        spr(SP_SHIP, dead_t & 8 ? 12 : 13, 4, px, py);
        spr(SP_SHIP + 1, dead_t & 8 ? 13 : 12, 4, (uint8_t)(px + 8), py);
        off(SP_SHIELD);
        if (!dead_t) {
            if (lives) lives--;
            if (lives) respawn();
        }
        return;
    }
    step = (uint8_t)(1 + (spd == 2) + (spd == 1 && (frame & 1)));
    if ((k & J_LEFT) && px > step) px -= step;
    if ((k & J_RIGHT) && px < 136) px += step;
    if ((k & J_UP) && py > step) py -= step;
    if ((k & J_DOWN) && py < 110) py += step;
    if (cool) cool--;
    if ((k & J_A) && !cool) fire();
    if ((arc_press & J_B) && sel) {
        if (sel == 1 && spd < 2) spd++;
        else if (sel == 2) dbl = 1;
        else if (sel == 3) shield = 3;
        sel = 0;
        sound_chime();
        dirty = 1;
    }
    if (inv) inv--;
    if (inv & 4) {
        off(SP_SHIP);
        off(SP_SHIP + 1);
    } else {
        spr(SP_SHIP, 0, 0, px, py);
        spr(SP_SHIP + 1, 1, 0, (uint8_t)(px + 8), py);
    }
    if (shield && !(frame & 2)) spr(SP_SHIELD, 14, 4, (uint8_t)(px + 13), py);
    else off(SP_SHIELD);
}

static void shots(void) {
    uint8_t i, j;
    for (i = 0; i < NSHOT; i++) {
        if (!son[i]) continue;
        sx[i] += 4;
        sy[i] = (uint8_t)(sy[i] + sdy[i]);
        if (sx[i] > 164 || sy[i] > 130) {
            son[i] = 0;
            off((uint8_t)(SP_SHOT + i));
            continue;
        }
        for (j = 0; j < NEN; j++) {
            if (ek[j] == K_NONE || ek[j] == K_BOOM) continue;
            if (near((uint8_t)(sx[i] + 3), (uint8_t)(ex[j] + 4), 6) && near((uint8_t)(sy[i] + 4), (uint8_t)(ey[j] + 4), 5)) {
                son[i] = 0;
                kill_enemy(j);
                break;
            }
        }
        if (son[i] && boss == 2 && near((uint8_t)(sx[i] + 3), (uint8_t)(bossx + 8), 8) && near((uint8_t)(sy[i] + 4), (uint8_t)(bossy + 7), 7)) {
            son[i] = 0;
            boss_flash = 3;
            add(10);
            if (bosshp) bosshp--;
        }
        if (son[i]) spr((uint8_t)(SP_SHOT + i), 2, 0, sx[i], sy[i]);
        else off((uint8_t)(SP_SHOT + i));
    }
}

static void enemy_fire(uint8_t x, uint8_t y, int8_t dx, int8_t dy) {
    uint8_t i;
    for (i = 0; i < NES; i++) {
        if (bon[i]) continue;
        bon[i] = 1;
        bx[i] = x;
        by[i] = y;
        bdx[i] = dx;
        bdy[i] = dy;
        return;
    }
}

static void enemies(void) {
    uint8_t i, n;
    for (i = 0; i < NEN; i++) {
        n = (uint8_t)(SP_EN + i);
        if (ek[i] == K_NONE) continue;
        et[i]++;
        if (ek[i] == K_BOOM) {
            if (et[i] > 16) {
                ek[i] = K_NONE;
                off(n);
            } else {
                spr(n, et[i] < 8 ? 12 : 13, 4, ex[i], ey[i]);
            }
            continue;
        }
        if (ek[i] == K_DART) {
            ex[i] -= (uint8_t)(2 + (loop > 1));
            ey[i] = (uint8_t)(eb[i] + sine[(et[i] >> 2) & 15]);
        } else {
            ex[i] -= (uint8_t)(1 + (loop && (frame & 1)));
            if (frame & 1) {
                if (ey[i] < py) ey[i]++;
                else if (ey[i] > py) ey[i]--;
            }
            if (ex[i] < 150 && ex[i] > px + 24 && arc_rand() < (uint8_t)(3 + loop * 2))
                enemy_fire(ex[i], ey[i], -2, py > ey[i] + 8 ? 1 : py + 8 < ey[i] ? -1 : 0);
        }
        if (ex[i] < 3 || ex[i] > 200) {
            ek[i] = K_NONE;
            off(n);
            continue;
        }
        if (!dead_t && near((uint8_t)(px + 8), (uint8_t)(ex[i] + 4), 9) && near((uint8_t)(py + 4), (uint8_t)(ey[i] + 4), 6)) {
            if (!inv) {
                kill_enemy(i);
                hurt();
            }
        }
        if (ek[i] == K_DART) spr(n, 3, 1, ex[i], ey[i]);
        else if (ek[i] == K_SAUCER) spr(n, et[i] & 8 ? 4 : 5, ecar[i] ? 3 : 1, ex[i], ey[i]);
    }
}

static void eshots(void) {
    uint8_t i;
    for (i = 0; i < NES; i++) {
        if (!bon[i]) continue;
        bx[i] = (uint8_t)(bx[i] + bdx[i]);
        if (frame & 1) by[i] = (uint8_t)(by[i] + bdy[i]);
        if (bx[i] < 2 || bx[i] > 200 || by[i] > 130) {
            bon[i] = 0;
            off((uint8_t)(SP_ES + i));
            continue;
        }
        if (!dead_t && near((uint8_t)(px + 8), (uint8_t)(bx[i] + 4), 7) && near((uint8_t)(py + 4), (uint8_t)(by[i] + 4), 3)) {
            bon[i] = 0;
            off((uint8_t)(SP_ES + i));
            hurt();
            continue;
        }
        spr((uint8_t)(SP_ES + i), 6, 1, bx[i], by[i]);
    }
}

static void capsule(void) {
    if (!con) return;
    if (frame & 1) cx--;
    if (cx < 3) {
        con = 0;
        off(SP_CAP);
        return;
    }
    if (!dead_t && near((uint8_t)(px + 8), (uint8_t)(cx + 4), 10) && near((uint8_t)(py + 4), (uint8_t)(cy + 4), 7)) {
        con = 0;
        off(SP_CAP);
        sel = (uint8_t)(sel % 3 + 1);
        add(100);
        sound_chime();
        return;
    }
    spr(SP_CAP, 7, 3, cx, cy);
}

static void boss_draw(uint8_t pal) {
    spr(SP_BOSS, 8, pal, bossx, bossy);
    spr(SP_BOSS + 1, 9, pal, (uint8_t)(bossx + 8), bossy);
    spr(SP_BOSS + 2, 10, pal, bossx, (uint8_t)(bossy + 8));
    spr(SP_BOSS + 3, 11, pal, (uint8_t)(bossx + 8), (uint8_t)(bossy + 8));
}

static void boss_tick(void) {
    uint8_t i;
    if (!boss) return;
    if (boss == 1) {                 /* entering */
        bossx--;
        if (bossx <= 124) boss = 2;
        boss_draw(2);
        return;
    }
    if (boss == 3) {                 /* blowing up */
        bosst++;
        boss_draw(4);
        spr(SP_BOSS, bosst & 4 ? 12 : 13, 4, bossx, bossy);
        spr(SP_BOSS + 3, bosst & 4 ? 13 : 12, 4, (uint8_t)(bossx + 8), (uint8_t)(bossy + 8));
        if (bosst > 60) {
            for (i = 0; i < 4; i++) off((uint8_t)(SP_BOSS + i));
            boss = 0;
            kills = 0;
            if (loop < 250) loop++;
            if (lives < 9) lives++;
            gap = 90;
            dirty = 1;
        }
        return;
    }
    bossy = (uint8_t)(bossy + bossdy);
    if (bossy < 10) bossdy = 1;
    if (bossy > 92) bossdy = -1;
    bosst++;
    if (bosst >= (uint8_t)(loop > 3 ? 30 : 56 - loop * 8)) {
        bosst = 0;
        enemy_fire(bossx, (uint8_t)(bossy + 4), -2, -1);
        enemy_fire(bossx, (uint8_t)(bossy + 4), -2, 0);
        enemy_fire(bossx, (uint8_t)(bossy + 4), -2, 1);
    }
    if (!dead_t && !inv && near((uint8_t)(px + 8), (uint8_t)(bossx + 8), 12) && near((uint8_t)(py + 4), (uint8_t)(bossy + 7), 9)) hurt();
    if (boss_flash) boss_flash--;
    boss_draw(boss_flash ? 4 : 2);
    if (!bosshp) {
        boss = 3;
        bosst = 0;
        add(1000);
        sound_chime();
    }
}

static void waves(void) {
    uint8_t i;
    if (boss) return;
    if (kills >= 30) {
        boss = 1;
        bossx = 168;
        bossy = 48;
        bossdy = 1;
        bosshp = (uint8_t)(24 + (loop > 10 ? 80 : loop * 8));
        bosst = 0;
        return;
    }
    if (wave_n) {
        if ((frame & 15) != 0) return;
        for (i = 0; i < NEN; i++) {
            if (ek[i] != K_NONE) continue;
            ek[i] = wave_k;
            et[i] = 0;
            ex[i] = 166;
            eb[i] = wave_y;
            ey[i] = wave_k == K_DART ? wave_y : (uint8_t)(8 + arc_rand() % 96);
            ecar[i] = wave_n == 1;
            wave_n--;
            return;
        }
        return;
    }
    if (gap) {
        gap--;
        return;
    }
    wave_k = (arc_rand() & 3) ? K_DART : K_SAUCER;
    wave_n = wave_k == K_DART ? 5 : 3;
    wave_y = (uint8_t)(20 + arc_rand() % 76);
    gap = (uint8_t)(loop > 4 ? 20 : 60 - loop * 10);
}

uint16_t arcade_space(void) BANKED {
    uint8_t i;
    strcpy(ui_text, "SPACE FORCE III||A FIRE   B POWER|CAPSULES LIGHT|THE METER||HIGH ");
    arc_num(gs.hi[0]);
    text_card(0);

    arc_screen();
    set_bkg_data(0, SF3_BG_TILES, sf3_bg);
    set_sprite_data(0, SF3_SPR_TILES, sf3_spr);
    set_bkg_palette(0, 2, sf3_bgpal);
    set_sprite_palette(0, 5, sf3_sprpal);
    field();
    score = 0;
    lives = 3;
    spd = dbl = shield = sel = cool = dead_t = 0;
    kills = loop = 0;
    boss = boss_flash = 0;
    con = 0;
    wave_n = 0;
    gap = 60;
    scroll = frame = 0;
    for (i = 0; i < NSHOT; i++) son[i] = 0;
    for (i = 0; i < NEN; i++) ek[i] = K_NONE;
    respawn();
    hud();
    arc_show();

    for (;;) {
        wait_vbl_done();
        arc_input();
        if (arc_pause()) break;
        if (arc_press & J_START) dirty = 1;
        frame++;
        scroll++;
        move_bkg(scroll, 0);
        player();
        if (!lives) break;
        shots();
        enemies();
        eshots();
        capsule();
        boss_tick();
        waves();
        if (dirty || (frame & 63) == 0) hud();
    }
    arc_over(score, 0);
    return score;
}
