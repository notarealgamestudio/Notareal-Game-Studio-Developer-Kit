// Holo Hits arcade cabinets (DS editions of the games from the earlier projects).
// Each game exposes the Arcade interface from icw.h; interior.c runs them with the coin panel.
#include "icw.h"
#include "motion.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#pragma GCC optimize("Os")   // this file holds seven small games; size keeps it inside EWRAM with the rest of the ROM

// ---------------------------------------------------------------- shared 2D-in-3D helpers
static void begin2d(void) { glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBindTexture(0, 0); glBegin(GL_QUADS); }
static void Q(float x0, float y0, float x1, float y1, float z, int r, int g, int b)
{
    C(r, g, b); V(x0, y0, z); V(x1, y0, z); V(x1, y1, z); V(x0, y1, z);
}
static void cam2d(float cy, float dist)
{
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(0, cy * SC, dist * SC, 0, cy * SC, 0, 0, 1, 0);
}

// ================================================================ platformer core (Viper Bros / Triple T's Carved Quest)
#define LW 128
#define LH 12
static char lv[LH][LW];
static int shooter, plevel;
typedef struct { float x, y, vx, vy; int alive, hp, kind, t, act, wait, vt, fuse; } En;
typedef struct { float x, y, vx, vy; int life, mine, num; } Bl;
typedef struct { float x, y, vx, vy; int type, alive, t; } Pw;   // Viper Bros powerup on the map
static void rock_at(float a, float y);
static void tube_at(float a, float y);
static void viper_at(float a, float y, int f);
static void girl_at(float a, float y, int bik, int t);
static En en[24];
static Bl bl[14];
static Pw pws[16];
static float ppx, ppy, pvx, pvy, pcam, psafe;
static int pface = 1, pground, php, pif, pscore;
// Viper Bros: Viper's power state (0 small, 1 big mushroom, 2 fire flower, 3 super leaf), star timer, tail spin,
// fireball cooldown, and the order the ? blocks give the powerups.
static int pwr, pstar, ptail, pfire_cd, pow_serial;
static float pdeb_x[48], pdeb_y[48], pdeb_vx[48], pdeb_vy[48];
static int pdeb_life[48], pdeb_r[48], pdeb_g[48], pdeb_b[48];
// ---- Triple T's Carved Quest: Ballerina Cappuccina, John Pork, the number bosses and the ending
static char pmsg[40], pmsg2[40];
static int pmsg_t, pcage, pcagex, pcagey, pkey, pbeat, pbeat_t, ppunch;
static int pwin, pwin_t;                  // Viper Bros: the last level ends with the money-spread scene
enum { BEAT_TAKE = 1, BEAT_MSG, BEAT_VANISH = 10, BEAT_UNLOCK, BEAT_END, BEAT_MONEY = 20 };
static void psay(const char *a, const char *b, int t)
{
    strncpy(pmsg, a, 39); pmsg[39] = 0;
    strncpy(pmsg2, b, 39); pmsg2[39] = 0;
    pmsg_t = t;
}
static int boss_kind(int n)               // n is the stage index, so stage 1 is 0
{
    int ln = n + 1;
    if (ln == 4 || ln == 8 || ln == 12 || ln == 16) return 2;   // John Pork
    if (ln == 6) return 3;                                     // a big 6
    if (ln == 7) return 4;                                     // a big 7
    return 1;                                                  // Barone Brodo
}
static int stage_has_cage(int n) { int ln = n + 1; return ln == 4 || ln == 8 || ln == 12 || ln == 16; }
static En *boss_ptr(void)
{
    for (int i = 0; i < 24; i++) if (en[i].alive && en[i].kind >= 1) return &en[i];
    return NULL;
}
static int minions_alive(void)
{
    for (int i = 0; i < 24; i++) if (en[i].alive && en[i].kind == 0 && en[i].act == 1) return 1;
    return 0;
}

static int solid(float x, float y)
{
    int tx = (int)floorf(x), ty = (int)floorf(y);
    if (tx < 0 || tx >= LW) return 1;
    if (ty < 0 || ty >= LH) return 0;
    return lv[ty][tx] == '#' || lv[ty][tx] == '=' || lv[ty][tx] == 'B' || lv[ty][tx] == '?' || lv[ty][tx] == 'u';
}

static void gen_level(int n)
{
    srand(n * 7 + shooter * 100 + 3);
    memset(lv, ' ', sizeof lv); memset(en, 0, sizeof en); memset(bl, 0, sizeof bl);
    memset(pws, 0, sizeof pws); memset(pdeb_life, 0, sizeof pdeb_life);
    for (int x = 0; x < LW; x++) lv[0][x] = lv[1][x] = '#';
    int x = 10, ne = 0;
    if (shooter) {
        while (x < LW - 24) {
            int r = rand() % 10;
            if (r < 3) { int w = 2 + rand() % 2; for (int k = 0; k < w; k++) lv[0][x + k] = lv[1][x + k] = ' '; x += w + 3; }
            else if (r < 6) { int h = 4 + rand() % 2, w = 3 + rand() % 3; for (int k = 0; k < w; k++) { lv[h][x + k] = '='; lv[h + 1][x + k] = 'o'; } x += w + 2; }
            else if (r < 8) { if (ne < 20) en[ne++] = (En){ x + 0.5f, 2, -(0.03f + 0.004f * n), 0, 1, 2, 0, 0, 0, 0, 0, 0 }; x += 4; }
            else { lv[2][x] = '#'; if (rand() & 1) lv[2][x + 1] = lv[3][x + 1] = '#'; x += 4; }
        }
    } else {
        // Viper Bros: a Mario-style run with brick rows and ? blocks to bump from below, coins, gaps and
        // platforms. The first ? at the start always gives the Super Mushroom; later blocks cycle through
        // the Fire Flower, Star, Super Leaf and 1-Up.
        lv[4][6] = 'B'; lv[4][7] = '?'; lv[4][8] = 'B'; lv[4][9] = '?';
        int nq = 2;
        x = 13;
        while (x < LW - 25) {
            int r = rand() % 12;
            if (r < 2) {                                        // a pit in the ground
                int w = 2 + rand() % 2;
                for (int k = 0; k < w; k++) lv[0][x + k] = lv[1][x + k] = ' ';
                for (int k = 0; k < 2; k++) if (x + k < LW) lv[5][x + k] = 'o';   // coins over the gap
                x += w + 3;
            } else if (r < 5) {                                 // a platform with coins on top
                int h = 4, w = 3 + rand() % 3;
                for (int k = 0; k < w; k++) { lv[h][x + k] = '='; lv[h + 1][x + k] = 'o'; }
                x += w + 3;
            } else if (r < 9) {                                 // a row of bricks with ? blocks
                int w = 3 + rand() % 4;
                for (int k = 0; k < w; k++) {
                    if (x + k < LW && lv[3][x + k] == ' ' && lv[4][x + k] == ' ') {
                        if ((k + x) % 4 == 0 && nq < 9) { lv[4][x + k] = '?'; nq++; }
                        else lv[4][x + k] = 'B';
                    }
                    if (rand() % 4 == 0 && x + k < LW && lv[5][x + k] == ' ' && lv[4][x + k] == 'B') lv[5][x + k] = 'B';
                }
                if ((rand() & 1) && lv[6][x + 1] == ' ' && x + 1 < LW) lv[6][x + 1] = 'o';
                x += w + 2 + rand() % 2;
            } else if (r < 11) {                                // a SMB2-style enemy on the ground
                if (ne < 20) {
                    int ex = x + 0;
                    if (ex >= 0 && ex < LW && lv[1][ex] == '#') {
                        int vt = (n + ne) % 5;                     // Shy Guy, Snifit, Ninji, Bob-omb, Pidgit
                        float ey = vt == 4 ? 3.35f + 0.25f * (ne & 1) : 2.0f;
                        en[ne++] = (En){ ex + 0.5f, ey, -(0.022f + 0.002f * (n % 4)), 0, 1, 1, 0, 0, 0, 0, vt, 0 };
                    }
                }
                x += 4;
            } else {                                            // a short floating brick group
                if (x < LW && lv[4][x] == ' ' && lv[3][x] == ' ') lv[4][x] = 'B';
                if (x + 1 < LW && lv[4][x + 1] == ' ' && lv[3][x + 1] == ' ') {
                    if (nq < 9) { lv[4][x + 1] = '?'; nq++; } else lv[4][x + 1] = 'B';
                }
                if (x + 2 < LW && lv[4][x + 2] == ' ' && lv[3][x + 2] == ' ') lv[4][x + 2] = 'B';
                x += 5;
            }
        }
        // guarantee enough ? blocks for all five powerups on every level, over solid ground and clear below
        for (int tx = 12; tx < LW - 28 && nq < 5; tx++) {
            if (lv[0][tx] == '#' && lv[1][tx] == '#' && lv[2][tx] == ' ' && lv[3][tx] == ' ' && lv[4][tx] == ' ') {
                lv[4][tx] = '?'; nq++; tx += 6;
            }
        }
        // and at least one of each Mario 2 enemy kind on every level
        for (int want = 0; want < 5 && ne < 20; want++) {
            int have = 0;
            for (int i = 0; i < ne; i++) if (en[i].vt == want) have = 1;
            if (have) continue;
            for (int tx = 16 + want * 7; tx < LW - 28; tx++) {
                if (lv[0][tx] != '#' || lv[1][tx] != '#' || lv[2][tx] != ' ' || lv[3][tx] != ' ' || lv[4][tx] != ' ') continue;
                int clear = 1;
                for (int i = 0; i < ne; i++) if (fabsf(en[i].x - (tx + 0.5f)) < 2.2f) clear = 0;
                if (!clear) continue;
                float ey = want == 4 ? 3.35f : 2.0f;
                en[ne++] = (En){ tx + 0.5f, ey, -(0.022f + 0.002f * (n % 4)), 0, 1, 1, 0, 0, 0, 0, want, 0 };
                break;
            }
        }
    }
    pfire_cd = 0; ptail = 0; pow_serial = 0;
    for (int x = LW - 24; x < LW; x++) {                       // a flat arena for the boss and the cage
        lv[0][x] = lv[1][x] = '#';
        for (int y = 2; y < LH; y++) lv[y][x] = ' ';
    }
    pcage = pkey = pbeat = pbeat_t = ppunch = 0;
    pwin = pwin_t = 0;
    pmsg_t = 0; pmsg[0] = pmsg2[0] = 0;
    if (shooter) {
        en[ne++] = (En){ LW - 8, 2, 0, 0, 1, 10 + 4 * n, boss_kind(n), 0, 1, 0, 0, 0 };
        if (stage_has_cage(n)) { pcage = 1; pcagex = LW - 13; pcagey = 2; }
    } else for (int y = 2; y < 8; y++) lv[y][LW - 6] = 'F';
    ppx = 3; ppy = 2; pvx = pvy = 0; pcam = 8; psafe = 3; pface = 1;
}

static void plat_reset(void) { php = 3; pif = 60; pscore = 0; plevel = 0; pwr = pstar = ptail = pfire_cd = 0; gen_level(0); }
static void viper_init(void) { shooter = 0; plat_reset(); }
static void cann_init(void) { shooter = 1; plat_reset(); }
static void plat_cont(void)
{
    php = 3; pif = 90; pbeat = 0; pbeat_t = 0; pmsg_t = 0; pwr = pstar = ptail = pfire_cd = 0;
    if (shooter && plevel + 1 == 16 && !boss_ptr()) plat_reset();   // the last stage was already won
}
static int plat_score(void) { return pscore; }

static void pshoot(float x, float y, float vx, float vy, int mine, int num)
{
    for (int i = 0; i < 14; i++) if (bl[i].life <= 0) { bl[i] = (Bl){ x, y, vx, vy, mine ? 40 : 120, mine, num }; return; }
}

static void plat_hurt(void)
{
    if (pif || pstar) return;
    if (!shooter && pwr > 0) {                                 // big or powered Viper shrinks instead of losing a life
        pwr = 0; pif = 90; pvy = 0.10f;
        psay("OUCH!", "VIPER LOST HIS POWER.", 70);
        return;
    }
    php--; pif = 70; pvy = 0.15f;
    En *b = boss_ptr();
    if (php <= 0 && shooter && b && b->kind == 2 && !pbeat) { pbeat = BEAT_MONEY; pbeat_t = 0; }   // John Pork fans the cash
}

// ---- Viper Bros powerups, brick bits and the Mario 2 enemies
static void spawn_deb(float x, float y, int r, int g, int b)
{
    for (int i = 0; i < 48; i++) if (pdeb_life[i] <= 0) {
        pdeb_x[i] = x; pdeb_y[i] = y;
        pdeb_vx[i] = ((rand() % 81) - 40) * 0.003f;
        pdeb_vy[i] = 0.06f + (rand() % 40) * 0.002f;
        pdeb_life[i] = 26 + rand() % 18;
        pdeb_r[i] = r; pdeb_g[i] = g; pdeb_b[i] = b;
        return;
    }
}
static void break_brick(int tx, int ty)
{
    if (tx < 0 || tx >= LW || ty < 0 || ty >= LH || lv[ty][tx] != 'B') return;
    lv[ty][tx] = ' ';
    pscore += 50;
    for (int i = 0; i < 6; i++) spawn_deb(tx + 0.25f + (i % 3) * 0.25f, ty + 0.35f + (i / 3) * 0.35f, 196, 112, 56);
}
static void hit_block(int tx, int ty)
{
    if (tx < 0 || tx >= LW || ty < 0 || ty >= LH) return;
    char c = lv[ty][tx];
    if (c == 'B') { break_brick(tx, ty); return; }
    if (c != '?') return;
    lv[ty][tx] = 'u';
    pscore += 200;
    for (int i = 0; i < 5; i++) spawn_deb(tx + 0.2f + i * 0.15f, ty + 0.9f, 255, 220, 90);
    int type = pow_serial % 5;                                 // Mushroom, Fire Flower, Star, Leaf, 1-Up
    pow_serial++;
    for (int i = 0; i < 16; i++) if (!pws[i].alive) {
        pws[i] = (Pw){ tx + 0.5f, ty + 0.05f, 0, 0, type, 1, 18 };
        break;
    }
}
static void pw_apply(int t)
{
    pscore += 1000;
    if (t == 0) { if (pwr < 1) pwr = 1; psay("SUPER MUSHROOM!", "VIPER GROWS BIG.", 80); }
    else if (t == 1) { pwr = 2; psay("FIRE FLOWER!", "PRESS X FOR FIREBALLS.", 100); }
    else if (t == 2) { pstar = 420; psay("SUPER STAR!", "NOTHING CAN STOP VIPER!", 100); }
    else if (t == 3) { pwr = 3; psay("SUPER LEAF!", "HOLD A TO GLIDE. X: TAIL.", 100); }
    else { if (php < 9) php++; psay("1-UP MUSHROOM!", "AN EXTRA LIFE FOR VIPER.", 80); }
}
static void viper_kill_enemy(En *e, int sc)
{
    if (!e->alive) return;
    e->alive = 0; pscore += sc;
    for (int i = 0; i < 5; i++) spawn_deb(e->x - 0.3f + i * 0.13f, e->y + 0.35f + (i & 1) * 0.2f, 238, 226, 210);
}
static void viper_enemy_tick(En *e)
{
    float ph = pwr > 0 ? 1.15f : 0.9f;
    e->t++;
    float w = 0.62f, h = 0.8f;
    if (e->vt == 4) {                                          // Pidgit: flies back and forth on a magic carpet
        if (e->vx == 0) e->vx = -0.025f;
        if (e->x < 6 || e->x > LW - 8 || solid(e->x + (e->vx > 0 ? 0.55f : -0.55f), e->y + 0.1f)) e->vx = -e->vx;
        e->x += e->vx;
        e->y = 3.3f + sinf(frame * 0.055f + e->x * 0.35f) * 0.45f;
        h = 0.95f;
    } else if (e->vt == 3 && e->act == 1) {                    // Bob-omb: the fuse is lit, then it blows up
        e->fuse--;
        if (e->fuse <= 0) {
            e->alive = 0; pscore += 250;
            for (int i = 0; i < 10; i++)
                spawn_deb(e->x + (i - 5) * 0.1f, e->y + 0.4f + (i % 3) * 0.16f, (i & 1) ? 250 : 255, (i & 1) ? 140 : 210, 40);
            for (int j = 0; j < 24; j++) {
                if (&en[j] == e || !en[j].alive || en[j].kind != 0) continue;
                if (fabsf(en[j].x - e->x) < 2.2f && fabsf(en[j].y - e->y) < 1.9f) {
                    if (en[j].vt == 3 && en[j].act == 0) { en[j].act = 1; en[j].fuse = 14; en[j].vx = 0; }
                    else viper_kill_enemy(&en[j], 100);
                }
            }
            if (fabsf(ppx - e->x) < 1.8f && fabsf(ppy - e->y) < 1.6f) plat_hurt();
            return;
        }
    } else if (e->vt == 2) {                                   // Ninji: hops along while it walks
        float d = e->vx > 0 ? 0.32f : -0.32f;
        if (solid(e->x + d, e->y + 0.2f) || !solid(e->x + d, e->y - 0.5f)) e->vx = -e->vx;
        e->x += e->vx * 0.8f;
        if (e->vy != 0) {
            e->y += e->vy; e->vy -= 0.022f;
            if (e->vy < 0 && (solid(e->x - 0.3f, e->y) || solid(e->x + 0.3f, e->y))) { e->y = floorf(e->y) + 1; e->vy = 0; }
        } else if (e->t % 62 == 0) e->vy = 0.2f;
    } else {                                                   // Shy Guy, Snifit and Bob-omb walk on the ground
        if (e->vy != 0) {
            e->y += e->vy; e->vy -= 0.03f;
            if (e->y <= 2) { e->y = 2; e->vy = 0; }
        } else {
            float d = e->vx > 0 ? 0.4f : -0.4f;
            if (solid(e->x + d, e->y + 0.2f) || !solid(e->x + d, e->y - 0.5f)) e->vx = -e->vx;
            e->x += (e->vt == 1) ? e->vx * 0.65f : e->vx;
            if (e->vt == 1 && e->t % 110 == 80 && fabsf(e->x - ppx) < 8) {   // Snifit spits a pellet
                float dx = ppx - e->x, dy = (ppy + 0.45f) - (e->y + 0.55f), l = sqrtf(dx * dx + dy * dy) + 0.01f;
                pshoot(e->x, e->y + 0.55f, dx / l * 0.115f, dy / l * 0.115f, 0, 0);
            }
        }
    }
    if (e->y < -2.0f) { e->alive = 0; return; }                   // fell into a pit
    if (e->alive && fabsf(e->x - ppx) < w && ppy < e->y + h && ppy + ph > e->y) {
        if (pstar) viper_kill_enemy(e, 200);                   // star power bowls them over
        else if (e->vt == 3 && e->act == 1) plat_hurt();
        else if (pvy < -0.02f && ppy > e->y + 0.25f) {         // a stomp from above
            if (e->vt == 3) { e->act = 1; e->fuse = 46; e->vx = 0; pscore += 100; }
            else viper_kill_enemy(e, 100);
            pvy = 0.2f;
        } else plat_hurt();
    }
}
static void viper_items_tick(void)
{
    for (int i = 0; i < 16; i++) {
        Pw *w = &pws[i];
        if (!w->alive) continue;
        if (w->t > 0) {                                        // rising out of the ? block
            w->t--;
            w->y += 0.058f;
            if (w->t == 0) {
                if (w->type == 0 || w->type == 3) w->vx = pface >= 0 ? 0.04f : -0.04f;
                else if (w->type == 2) { w->vx = 0.05f; w->vy = 0.10f; }
            }
        } else if (w->type == 1) {                             // Fire Flower waits on its block
        } else if (w->type == 4) {                             // Super Leaf drifts down, side to side
            w->x += sinf(frame * 0.06f + i) * 0.012f;
            float ny = w->y - 0.018f;
            if (solid(w->x, ny) && ny > 1.9f) w->y = floorf(ny) + 1;
            else if (ny > 2.0f) w->y = ny;
            else w->y = 2.0f;
        } else {                                               // mushroom, star and 1-up move and fall
            w->vy -= 0.012f;
            if (w->vy < -0.2f) w->vy = -0.2f;
            float nx = w->x + w->vx;
            if (solid(nx + (w->vx > 0 ? 0.2f : -0.2f), w->y + 0.2f)) w->vx = -w->vx; else w->x = nx;
            float ny = w->y + w->vy;
            if (w->vy <= 0 && (solid(w->x - 0.2f, ny) || solid(w->x + 0.2f, ny))) {
                ny = floorf(ny) + 1;
                w->vy = (w->type == 2) ? 0.16f : 0;
            }
            w->y = ny;
        }
        if (w->y < -2) { w->alive = 0; continue; }
        float ph = pwr > 0 ? 1.15f : 0.9f;
        if (fabsf(w->x - ppx) < 0.58f && ppy < w->y + 0.75f && ppy + ph > w->y) {
            w->alive = 0;
            pw_apply(w->type);
        }
    }
    for (int i = 0; i < 48; i++) if (pdeb_life[i] > 0) {
        pdeb_life[i]--; pdeb_x[i] += pdeb_vx[i]; pdeb_y[i] += pdeb_vy[i]; pdeb_vy[i] -= 0.006f;
    }
}

// The beats between the fighting: he runs off with the cage, or the last stage ends.
static int plat_beat(void)
{
    En *b = boss_ptr();
    pbeat_t++;
    if (pbeat == BEAT_TAKE) {                                  // stages 4, 8 and 12: he pulls the cage away
        pcagex -= 0.16f; pcagey += 0.008f;
        if (b) { b->x -= 0.15f; b->y += 0.006f; }
        if (pbeat_t > 90) { pbeat = BEAT_MSG; pbeat_t = 0; psay("JOHN PORK TOOK HER", "TO ANOTHER CASTLE!", 170); }
    } else if (pbeat == BEAT_MSG) {
        if (pbeat_t > 170) { pbeat = 0; plevel++; gen_level(plevel); return 1; }
    } else if (pbeat == BEAT_VANISH) {                         // stage 16: he vanishes and leaves the key
        if (pbeat_t > 80) { pbeat = BEAT_UNLOCK; pbeat_t = 0; pmsg_t = 0; psay("A KEY IS LEFT BEHIND.", "TRIPLE T PICKS IT UP.", 110); }
    } else if (pbeat == BEAT_UNLOCK) {                         // Triple T takes the key to the cage
        float kx = LW - 9.0f;
        if (pbeat_t < 55) ppx += (kx - ppx) * 0.08f;
        else if (pbeat_t < 100) ppx += ((pcagex + 1.15f) - ppx) * 0.08f;
        else if (pbeat_t == 100) { pcage = 2; pkey = 0; psay("BALLERINA CAPPUCCINA IS FREE!", "TRIPLE T SAVED HER!", 160); }
        if (pbeat_t > 260) { pbeat = BEAT_END; pbeat_t = 0; }
    } else if (pbeat == BEAT_END) {
        psay("TRIPLE T AND BALLERINA CAPPUCCINA", "LIVED HAPPILY EVER AFTER.", 90);
        if (pbeat_t > 420) return 0;
    }
    float tc = ppx + pface * 1.5f;
    if (tc < 8) tc = 8;
    if (tc > LW - 8) tc = LW - 8;
    pcam += (tc - pcam) * 0.1f;
    return 1;
}

static int plat_tick(u32 kd, u32 kh)
{
    if (pmsg_t) pmsg_t--;
    if (pwin) {                                                // Viper Bros: the last level is won, and the scene plays
        pwin_t++;
        return pwin_t < 300;
    }
    if (pbeat == BEAT_MONEY) { pbeat_t++; return pbeat_t < 150; }
    if (pbeat) return plat_beat();
    if (ppunch) ppunch--;
    float ph = (!shooter && pwr > 0) ? 1.15f : 0.9f;
    if (pstar) pstar--;
    if (pfire_cd) pfire_cd--;
    if (!shooter && (kd & KEY_X)) {                            // Fire Viper throws fire; Leaf Viper spins his tail
        if (pwr == 2 && !pfire_cd) { pshoot(ppx + pface * 0.5f, ppy + 0.55f, pface * 0.30f, 0, 1, 0); pfire_cd = 16; }
        else if (pwr == 3 && !ptail) ptail = 20;
    }
    float tv = 0, sp = (!shooter && (kh & KEY_B)) ? 0.14f : 0.09f;
    if (kh & KEY_LEFT) { tv = -sp; pface = -1; }
    if (kh & KEY_RIGHT) { tv = sp; pface = 1; }
    pvx += (tv - pvx) * 0.2f;
    if ((kd & KEY_A) && pground) pvy = 0.25f;
    float grav = ((kh & KEY_A) && pvy > 0) ? 0.009f : 0.017f;
    if (!shooter && pwr == 3 && pvy < 0 && (kh & KEY_A)) grav = 0.004f;   // leaf glide
    pvy -= grav;
    float minvy = (!shooter && pwr == 3 && (kh & KEY_A)) ? -0.07f : -0.4f;
    if (pvy < minvy) pvy = minvy;
    float nx = ppx + pvx, s = pvx > 0 ? 0.35f : -0.35f;
    if (solid(nx + s, ppy + 0.05f) || solid(nx + s, ppy + ph - 0.05f)) pvx = 0; else ppx = nx;
    float ny = ppy + pvy;
    if (pvy <= 0) {
        if (solid(ppx - 0.3f, ny) || solid(ppx + 0.3f, ny)) { ny = floorf(ny) + 1; pvy = 0; pground = 1; psafe = ppx; }
        else pground = 0;
    } else if (solid(ppx - 0.3f, ny + ph) || solid(ppx + 0.3f, ny + ph)) {
        if (!shooter && pvy > 0) {                            // Viper bumps a block from below
            int ty = (int)floorf(ny + ph);
            int tl = (int)floorf(ppx - 0.3f), tr = (int)floorf(ppx + 0.3f);
            if (solid(ppx - 0.3f, ny + ph)) hit_block(tl, ty);
            if (tr != tl && solid(ppx + 0.3f, ny + ph)) hit_block(tr, ty);
        }
        pvy = 0; ny = ppy;
    }
    ppy = ny;
    if (pif) pif--;
    if (!shooter) viper_items_tick();
    int tx = (int)ppx, ty = (int)(ppy + 0.5f);
    if (ty >= 0 && ty < LH && tx >= 0 && tx < LW) {
        if (lv[ty][tx] == 'o') { lv[ty][tx] = ' '; pscore += 50; }
        if (lv[ty][tx] == 'F') {
            pscore += 1000;
            if (!shooter && plevel + 1 >= 8) {                 // Viper Bros: level 8 is the last one
                pwin = 1; pwin_t = 0; pvx = pvy = 0;
                psay("VIPER BROS: THE MONEY SPREAD", "YOU CLEARED ALL 8 LEVELS!", 290);
                return 1;
            }
            plevel++; gen_level(plevel); return 1;
        }
    }
    if (ppy < -2) { php--; pif = 90; ppx = psafe - pface * 0.5f; ppy = 7; pvy = 0; pvx = 0; }
    if (shooter && (kd & KEY_B)) pshoot(ppx + pface * 0.5f, ppy + 0.5f, pface * 0.3f, 0, 1, 0);
    if (!shooter && ptail) {                                   // Leaf Viper's tail spin clears enemies and bricks around him
        for (int i = 0; i < 24; i++) {
            En *e = &en[i];
            if (!e->alive || e->kind != 0) continue;
            if (fabsf(e->x - ppx) < 1.35f && fabsf(e->y - ppy) < 1.3f) {
                if (e->vt == 3 && e->act == 0) { e->act = 1; e->fuse = 20; e->vx = 0; pscore += 100; }
                else if (!(e->vt == 3 && e->act == 1)) viper_kill_enemy(e, 100);
            }
        }
        int bx0 = (int)floorf(ppx - 1.4f), bx1 = (int)floorf(ppx + 1.4f);
        int by0 = (int)floorf(ppy), by1 = (int)floorf(ppy + 1.4f);
        for (int tx = bx0; tx <= bx1; tx++) for (int ty = by0; ty <= by1; ty++)
            if (tx >= 0 && tx < LW && ty >= 0 && ty < LH && lv[ty][tx] == 'B') break_brick(tx, ty);
    }
    for (int i = 0; i < 24; i++) {
        En *e = &en[i];
        if (!e->alive || fabsf(e->x - pcam) > 12) continue;
        if (!shooter && e->kind == 0) { viper_enemy_tick(e); continue; }
        e->t++;
        float w = e->kind ? 1.2f : 0.7f, h = e->kind ? 1.8f : 0.8f;
        if (e->kind == 0) {
            if (e->vy != 0) {                                  // the three men John Pork shakes out of the sky
                e->y += e->vy; e->vy -= 0.03f;
                if (e->y <= 2) { e->y = 2; e->vy = 0; }
            } else {
                float d = e->vx > 0 ? 0.4f : -0.4f;
                if (solid(e->x + d, e->y + 0.2f) || !solid(e->x + d, e->y - 0.5f)) e->vx = -e->vx;
                e->x += e->vx;
            }
        } else {
            if (e->wait && !minions_alive()) e->wait = 0;      // the next act starts when the three men are down
            if (e->kind != 2) { e->x += (ppx < e->x ? -0.02f : 0.02f); if (e->x < LW - 14) e->x = LW - 14; }
            if (e->t % 60 == 0 && !e->wait) {
                float dx = ppx - e->x, dy = ppy - e->y, l = sqrtf(dx * dx + dy * dy) + 0.01f;
                int num = e->kind == 3 ? 7 : e->kind == 4 ? 6 : 0;
                pshoot(e->x, e->y + 1.2f, dx / l * 0.12f, dy / l * 0.12f, 0, num);
            }
        }
        if (fabsf(e->x - ppx) < w && ppy < e->y + h && ppy + 0.9f > e->y) {
            if (e->kind == 0 && pvy < -0.02f && ppy > e->y + 0.3f) { e->alive = 0; pvy = 0.2f; pscore += 100; }
            else plat_hurt();
        }
    }
    for (int i = 0; i < 14; i++) {
        Bl *b = &bl[i];
        if (b->life <= 0) continue;
        b->x += b->vx; b->y += b->vy; b->life--;
        if (solid(b->x, b->y)) {
            if (!shooter && b->mine) {                         // Viper's fireball smashes bricks and opens ? blocks
                int tx = (int)floorf(b->x), ty = (int)floorf(b->y);
                if (tx >= 0 && tx < LW && ty >= 0 && ty < LH) {
                    if (lv[ty][tx] == 'B') break_brick(tx, ty);
                    else if (lv[ty][tx] == '?') hit_block(tx, ty);
                }
            }
            b->life = 0; continue;
        }
        if (b->mine) {
            for (int j = 0; j < 24; j++) {
                En *e = &en[j];
                float w = e->kind ? 1.2f : 0.6f, h = e->kind ? 1.8f : 0.8f;
                if (e->alive && !e->wait && fabsf(e->x - b->x) < w && b->y > e->y && b->y < e->y + h) {
                    b->life = 0;
                    if (!shooter) {                        // Viper Bros: a fireball knocks out a Mario 2 enemy
                        if (e->vt == 3) {
                            if (e->act == 0) { e->act = 1; e->fuse = 30; e->vx = 0; pscore += 100; }
                        } else viper_kill_enemy(e, 100);
                        break;
                    }
                    if (--e->hp <= 0) {
                        if (e->kind == 2 && e->act < 3 && plevel + 1 == 16) {   // John Pork fights in three acts on stage 16
                            e->act++; e->hp = 10 + 4 * plevel; e->wait = 1; ppunch = 45;
                            for (int j = 0, k = 0; j < 24 && k < 3; j++)
                                if (!en[j].alive) { en[j] = (En){ e->x - 3.0f + k * 2.4f, 10.5f, -0.02f, -0.02f, 1, 1, 0, 0, 1, 0 }; k++; }
                            psay("JOHN PORK PUNCHES THE GROUND!", "SHOOT OR STOMP THE THREE MEN!", 110);
                            pscore += 500;
                        } else if (shooter && plevel + 1 == 16) {          // the last stage: he vanishes and leaves the key
                            e->alive = 0; pscore += 2000; pkey = 1; pbeat = BEAT_VANISH; pbeat_t = 0; pmsg_t = 0;
                        } else if (shooter && e->kind == 2) {              // stages 4, 8 and 12: he stays alive and runs off with her
                            e->hp = 1; pscore += 2000; pbeat = BEAT_TAKE; pbeat_t = 0; pmsg_t = 0;
                        } else {
                            e->alive = 0; pscore += e->kind ? 2000 : 100;
                            if (e->kind) { plevel++; gen_level(plevel); return 1; }   // only a boss ends a stage; a shot minion is just a point
                        }
                    }
                    break;
                }
            }
        } else if (fabsf(b->x - ppx) < 0.45f && b->y > ppy && b->y < ppy + ph) { b->life = 0; plat_hurt(); }
    }
    float tc = ppx + pface * 1.5f;
    if (tc < 8) tc = 8;
    if (tc > LW - 8) tc = LW - 8;
    pcam += (tc - pcam) * 0.1f;
    if (php <= 0 && shooter) {                                 // John Pork gets his money spread before the game over
        En *b = boss_ptr();
        if (b && b->kind == 2 && !pbeat) { pbeat = BEAT_MONEY; pbeat_t = 0; }
    }
    return php > 0 || pbeat == BEAT_MONEY;
}

// ---- the cast of Triple T's Carved Quest, drawn from blocks like the rest of the cabinet
static void ballerina_at(float a, float y)   // Ballerina Cappuccina: a cappuccino-cup ballerina
{
    Q(a + 0.05f, y + 0.00f, a + 0.14f, y + 0.34f, 0.05f, 246, 158, 190);   // front leg, pink tights
    Q(a - 0.13f, y + 0.00f, a - 0.04f, y + 0.30f, 0.05f, 246, 158, 190);   // back leg
    Q(a + 0.14f, y + 0.06f, a + 0.34f, y + 0.13f, 0.05f, 250, 196, 216);   // pointed toe, out to the side
    Q(a - 0.30f, y + 0.34f, a + 0.30f, y + 0.46f, 0.06f, 242, 130, 176);   // tutu, lower frill
    Q(a - 0.24f, y + 0.44f, a + 0.24f, y + 0.52f, 0.07f, 250, 170, 202);   // tutu, middle frill
    Q(a - 0.19f, y + 0.50f, a + 0.19f, y + 0.56f, 0.08f, 252, 196, 220);   // tutu, top frill
    Q(a - 0.12f, y + 0.54f, a + 0.12f, y + 0.82f, 0.09f, 238, 124, 172);   // leotard
    Q(a - 0.44f, y + 0.78f, a - 0.12f, y + 0.85f, 0.09f, 248, 222, 206);   // arm across
    Q(a + 0.12f, y + 0.82f, a + 0.44f, y + 0.89f, 0.09f, 248, 222, 206);   // arm out
    Q(a - 0.21f, y + 0.80f, a + 0.21f, y + 1.26f, 0.10f, 246, 232, 214);   // cup head
    Q(a + 0.15f, y + 0.82f, a + 0.21f, y + 1.24f, 0.105f, 216, 198, 180);  // cup shading
    Q(a + 0.21f, y + 0.92f, a + 0.33f, y + 1.14f, 0.10f, 246, 232, 214);   // cup handle
    Q(a - 0.21f, y + 1.24f, a + 0.21f, y + 1.36f, 0.11f, 176, 112, 62);    // coffee
    Q(a - 0.21f, y + 1.34f, a + 0.21f, y + 1.40f, 0.12f, 238, 212, 176);   // foam
    Q(a - 0.08f, y + 1.40f, a + 0.08f, y + 1.45f, 0.12f, 250, 232, 200);   // latte swirl
    Q(a - 0.15f, y + 1.00f, a - 0.02f, y + 1.16f, 0.13f, 255, 255, 255);   // left eye white
    Q(a + 0.02f, y + 1.00f, a + 0.15f, y + 1.16f, 0.13f, 255, 255, 255);   // right eye white
    Q(a - 0.12f, y + 1.03f, a - 0.04f, y + 1.14f, 0.135f, 40, 26, 16);     // left pupil
    Q(a + 0.04f, y + 1.03f, a + 0.12f, y + 1.14f, 0.135f, 40, 26, 16);     // right pupil
    Q(a - 0.09f, y + 0.88f, a + 0.09f, y + 0.91f, 0.13f, 150, 60, 80);     // smile
    Q(a - 0.19f, y + 0.94f, a - 0.12f, y + 0.98f, 0.13f, 242, 150, 172);   // blush
    Q(a + 0.12f, y + 0.94f, a + 0.19f, y + 0.98f, 0.13f, 242, 150, 172);   // blush
    Q(a - 0.10f, y + 1.45f, a + 0.10f, y + 1.50f, 0.14f, 240, 200, 70);    // tiara band
    Q(a - 0.03f, y + 1.50f, a + 0.03f, y + 1.56f, 0.14f, 250, 220, 110);   // tiara point
}
static void cage_draw(float a, float y, int open)   // her cage: a dark box of bars with a brass lock, open once the key is turned
{
    ballerina_at(a, y + 0.04f);
    Q(a - 0.98f, y + 0.00f, a + 0.98f, y + 0.14f, 0.20f, 96, 96, 108);    // base
    if (open) return;
    Q(a - 0.98f, y + 2.06f, a + 0.98f, y + 2.20f, 0.20f, 96, 96, 108);    // top
    for (int i = -4; i <= 4; i++)
        Q(a + i * 0.24f - 0.035f, y + 0.12f, a + i * 0.24f + 0.035f, y + 2.08f, 0.25f, 132, 132, 148);
    Q(a - 0.12f, y + 0.92f, a + 0.12f, y + 1.14f, 0.26f, 206, 176, 70);   // the lock
}
static void key_draw(float a, float y)
{
    Q(a - 0.34f, y + 0.28f, a - 0.14f, y + 0.48f, 0.25f, 250, 208, 72);   // bow
    Q(a - 0.30f, y + 0.33f, a - 0.18f, y + 0.43f, 0.26f, 90, 70, 20);
    Q(a - 0.16f, y + 0.33f, a + 0.32f, y + 0.41f, 0.25f, 250, 208, 72);   // shaft
    Q(a + 0.22f, y + 0.20f, a + 0.30f, y + 0.34f, 0.25f, 250, 208, 72);   // teeth
    Q(a + 0.12f, y + 0.24f, a + 0.19f, y + 0.34f, 0.25f, 250, 208, 72);
}
static void seg_digit(float a, float y, float s, int d, int r, int g, int b)
{
    static const unsigned char ON[10] = { 63, 6, 91, 79, 102, 109, 125, 7, 127, 111 };
    static const float SEG[7][4] = {
        { 0.10f, 1.82f, 0.80f, 0.18f }, { 0.82f, 0.98f, 0.18f, 0.84f }, { 0.82f, 0.09f, 0.18f, 0.84f },
        { 0.10f, 0.00f, 0.80f, 0.18f }, { 0.00f, 0.09f, 0.18f, 0.84f }, { 0.00f, 0.98f, 0.18f, 0.84f },
        { 0.10f, 0.91f, 0.80f, 0.18f } };
    int on = ON[d % 10];
    for (int i = 0; i < 7; i++) if ((on >> i) & 1)
        Q(a + SEG[i][0] * s, y + SEG[i][1] * s, a + (SEG[i][0] + SEG[i][2]) * s, y + (SEG[i][1] + SEG[i][3]) * s, 0.12f, r, g, b);
    if (d % 10 == 7)                                           // a real diagonal stem: a bar over a right column alone reads as a 1
        for (int k = 0; k < 4; k++)
            Q(a + (0.62f - k * 0.18f) * s, y + (0.62f - k * 0.18f) * s, a + (0.82f - k * 0.18f) * s, y + (0.92f - k * 0.18f) * s, 0.121f, r, g, b);
}
static void number_boss(float a, float y, float s, int d)   // the big 6 and the big 7, standing on two legs with two arms
{
    float bob = sinf(frame * 0.07f) * 0.06f;
    float by = y + 0.5f * s + bob;                              // the digit sits on the legs and bobs up and down
    Q(a - 0.46f * s, y + 0.10f, a - 0.30f * s, by + 0.14f, 0.11f, 92, 58, 30);    // left leg
    Q(a + 0.10f * s, y + 0.10f, a + 0.26f * s, by + 0.14f, 0.11f, 92, 58, 30);    // right leg
    Q(a - 0.56f * s, y + 0.00f, a - 0.24f * s, y + 0.12f, 0.115f, 66, 40, 20);    // left boot
    Q(a + 0.06f * s, y + 0.00f, a + 0.38f * s, y + 0.12f, 0.115f, 66, 40, 20);    // right boot
    Q(a - 0.62f * s, by + 0.08f, a + 0.62f * s, by + 2.1f * s, 0.10f, 46, 26, 42);  // the dark slab behind the body
    Q(a - 0.80f * s, by + 1.00f * s, a - 0.56f * s, by + 1.44f * s, 0.11f, 92, 58, 30);  // left arm, out from the body
    Q(a + 0.36f * s, by + 1.00f * s, a + 0.60f * s, by + 1.44f * s, 0.11f, 92, 58, 30); // right arm
    Q(a - 0.94f * s, by + 0.92f * s, a - 0.74f * s, by + 1.10f * s, 0.12f, 246, 240, 230); // left glove
    Q(a + 0.58f * s, by + 0.92f * s, a + 0.78f * s, by + 1.10f * s, 0.12f, 246, 240, 230); // right glove
    seg_digit(a - 0.55f * s, by + 0.12f, s, d, 250, 202, 62);
}
static void john_pork(float a, float y, int t, int money, int punch)   // from the owner's sheets: pig head, blue denim jacket, brown cargo pants, a pistol
{
    float bob = sinf(t * 0.07f) * 0.03f;
    if (punch) y -= 0.10f;
    y += bob;
    Q(a - 0.46f, y + 0.00f, a - 0.04f, y + 0.16f, 0.11f, 92, 58, 30);     // brown boots
    Q(a + 0.04f, y + 0.00f, a + 0.46f, y + 0.16f, 0.11f, 92, 58, 30);
    Q(a - 0.40f, y + 0.14f, a - 0.05f, y + 0.72f, 0.10f, 158, 104, 48);   // cargo trousers
    Q(a + 0.05f, y + 0.14f, a + 0.40f, y + 0.72f, 0.10f, 158, 104, 48);
    Q(a - 0.42f, y + 0.64f, a + 0.42f, y + 0.76f, 0.105f, 132, 84, 38);   // belt
    Q(a - 0.30f, y + 0.70f, a + 0.30f, y + 1.42f, 0.10f, 238, 236, 232);  // white shirt
    Q(a - 0.52f, y + 0.74f, a - 0.24f, y + 1.44f, 0.11f, 54, 92, 152);    // denim jacket, left panel
    Q(a + 0.24f, y + 0.74f, a + 0.52f, y + 1.44f, 0.11f, 54, 92, 152);    // denim jacket, right panel
    Q(a - 0.54f, y + 1.34f, a + 0.54f, y + 1.48f, 0.115f, 46, 80, 134);   // collar
    if (punch) {
        Q(a + 0.30f, y + 0.30f, a + 0.54f, y + 1.14f, 0.115f, 54, 92, 152);   // the punching arm, straight down
        Q(a + 0.30f, y + 0.10f, a + 0.58f, y + 0.34f, 0.12f, 240, 158, 170);   // fist on the ground
        Q(a + 0.62f, y + 0.02f, a + 0.72f, y + 0.22f, 0.13f, 150, 110, 70);    // dust
        Q(a - 0.70f, y + 0.02f, a - 0.60f, y + 0.20f, 0.13f, 150, 110, 70);
    } else if (money) {
        // the money spread: both arms out, a fan of wide green bills in each fist, waving as he shows it off
        float wv = sinf(t * 0.22f) * 0.04f;
        for (int d = -1; d <= 1; d += 2) {
            for (int i = 0; i < 4; i++) {                                       // four bills, each one further out and up
                float x0 = a + d * (0.50f + i * 0.13f), x1 = a + d * (0.90f + i * 0.13f);
                float ny = y + 1.00f + i * 0.15f + wv * (1 + i * 0.4f);
                Q(x0, ny, x1, ny + 0.20f, 0.14f + i * 0.004f, i & 1 ? 76 : 92, i & 1 ? 172 : 188, i & 1 ? 100 : 108);   // the bill
                Q(x0, ny + 0.15f, x1, ny + 0.20f, 0.142f + i * 0.004f, 150, 226, 150);      // lit top edge
                Q(x0 + d * 0.06f, ny + 0.07f, x1 - d * 0.06f, ny + 0.11f, 0.144f + i * 0.004f, 226, 244, 210);   // the printed band on the bill
            }
            Q(d < 0 ? a - 0.50f : a + 0.24f, y + 1.24f, d < 0 ? a - 0.24f : a + 0.50f, y + 1.38f, 0.175f, 54, 92, 152);   // upper arm, out to the side
            Q(d < 0 ? a - 0.64f : a + 0.46f, y + 1.06f, d < 0 ? a - 0.46f : a + 0.64f, y + 1.26f, 0.176f, 54, 92, 152);   // forearm, down to the fist
            Q(d < 0 ? a - 0.72f : a + 0.56f, y + 0.98f, d < 0 ? a - 0.56f : a + 0.72f, y + 1.14f, 0.178f, 240, 158, 170);  // the fist round the bundle
        }
    } else {
        Q(a - 0.66f, y + 0.78f, a - 0.52f, y + 1.30f, 0.11f, 54, 92, 152);    // back arm
        Q(a + 0.52f, y + 0.78f, a + 0.66f, y + 1.30f, 0.11f, 54, 92, 152);    // gun arm
        Q(a + 0.62f, y + 0.88f, a + 0.90f, y + 0.98f, 0.12f, 40, 40, 46);      // the pistol
        Q(a + 0.88f, y + 0.85f, a + 1.02f, y + 0.94f, 0.125f, 90, 90, 96);
    }
    Q(a - 0.42f, y + 1.42f, a + 0.42f, y + 2.16f, 0.13f, 244, 176, 168);  // pig head
    Q(a - 0.56f, y + 1.90f, a - 0.34f, y + 2.24f, 0.12f, 236, 160, 154);  // ears
    Q(a + 0.34f, y + 1.90f, a + 0.56f, y + 2.24f, 0.12f, 236, 160, 154);
    Q(a - 0.24f, y + 1.46f, a + 0.24f, y + 1.76f, 0.15f, 250, 186, 178);  // big round snout
    Q(a - 0.13f, y + 1.55f, a - 0.05f, y + 1.67f, 0.16f, 150, 84, 88);    // nostrils
    Q(a + 0.05f, y + 1.55f, a + 0.13f, y + 1.67f, 0.16f, 150, 84, 88);
    Q(a - 0.28f, y + 1.80f, a - 0.12f, y + 1.94f, 0.15f, 250, 250, 252);  // eyes
    Q(a + 0.12f, y + 1.80f, a + 0.28f, y + 1.94f, 0.15f, 250, 250, 252);
    Q(a - 0.23f, y + 1.83f, a - 0.16f, y + 1.91f, 0.155f, 26, 20, 18);
    Q(a + 0.16f, y + 1.83f, a + 0.23f, y + 1.91f, 0.155f, 26, 20, 18);
    Q(a - 0.16f, y + 1.70f, a + 0.16f, y + 1.73f, 0.155f, 120, 50, 56);   // mouth
}
static void rock_at(float a, float y)             // Viper Bros pickup: a white rock, three chunky blocks with a glint
{
    float t = sinf(frame * 0.08f + a) * 0.03f;
    Q(a + 0.02f, y + 0.20f + t, a + 0.42f, y + 0.52f + t, 0.05f, 226, 226, 220);   // the main block
    Q(a + 0.06f, y + 0.46f + t, a + 0.36f, y + 0.56f + t, 0.06f, 246, 246, 242);   // lit top
    Q(a + 0.34f, y + 0.14f + t, a + 0.58f, y + 0.38f + t, 0.05f, 198, 198, 194);   // second block, down and right
    Q(a - 0.10f, y + 0.12f + t, a + 0.08f, y + 0.30f + t, 0.05f, 210, 210, 206);   // third, small
    Q(a + 0.12f, y + 0.34f + t, a + 0.24f, y + 0.42f + t, 0.07f, 252, 252, 250);   // glint
}
static void tube_at(float a, float y)             // Viper Bros pickup: a long glass cylinder, pale blue with a bright side
{
    float t = sinf(frame * 0.06f + a) * 0.02f;
    float x0 = a + 0.18f, x1 = a + 0.42f, top = y + 0.94f + t, bot = y + 0.04f + t;
    Q(x0, bot, x1, top, 0.05f, 196, 224, 236);          // the glass body
    Q(x0, bot, x0 + 0.06f, top, 0.055f, 236, 250, 255); // bright edge, left
    Q(x1 - 0.05f, bot, x1, top, 0.055f, 128, 168, 190);// darker rim, right
    Q(x0, top - 0.05f, x1, top, 0.06f, 246, 252, 255);  // open top
    Q(x0, bot, x1, bot + 0.05f, 0.06f, 150, 186, 200);  // foot
    Q(x0 + 0.07f, bot + 0.14f, x0 + 0.10f, top - 0.12f, 0.06f, 255, 255, 255);   // the long glint down the glass
}
static void girl_at(float a, float y, int bik, int t)   // a girl in a two-piece bikini, both arms up, a fan of notes in her hands
{
    float bob = sinf(t * 0.05f + bik * 2.1f) * 0.03f;
    y += bob;
    int r = bik ? 250 : 236, g = bik ? 96 : 226, b = bik ? 150 : 92;       // pink and lime, so the two girls differ
    Q(a - 0.26f, y + 0.00f, a - 0.06f, y + 0.05f, 0.10f, 250, 246, 240);   // bare feet
    Q(a + 0.06f, y + 0.00f, a + 0.26f, y + 0.05f, 0.10f, 250, 246, 240);
    Q(a - 0.23f, y + 0.04f, a - 0.07f, y + 0.56f, 0.09f, 242, 198, 168);   // left leg
    Q(a + 0.07f, y + 0.04f, a + 0.23f, y + 0.56f, 0.09f, 242, 198, 168);   // right leg
    Q(a - 0.25f, y + 0.52f, a + 0.25f, y + 0.66f, 0.10f, r, g, b);         // bikini bottom
    Q(a - 0.21f, y + 0.64f, a + 0.21f, y + 1.02f, 0.09f, 246, 204, 174);   // waist
    Q(a - 0.05f, y + 0.72f, a + 0.05f, y + 0.86f, 0.10f, 238, 190, 160);   // navel
    Q(a - 0.25f, y + 1.00f, a + 0.25f, y + 1.20f, 0.10f, r, g, b);         // bikini top
    Q(a - 0.54f, y + 1.26f, a - 0.30f, y + 1.62f, 0.09f, 246, 204, 174);   // left arm up
    Q(a + 0.30f, y + 1.26f, a + 0.54f, y + 1.62f, 0.09f, 246, 204, 174);   // right arm up
    Q(a - 0.58f, y + 1.58f, a - 0.30f, y + 1.70f, 0.11f, 246, 204, 174);   // left hand
    Q(a + 0.30f, y + 1.58f, a + 0.58f, y + 1.70f, 0.11f, 246, 204, 174);   // right hand
    Q(a - 0.24f, y + 0.92f, a + 0.24f, y + 1.68f, 0.105f, 96, 56, 30);     // hair behind
    Q(a - 0.20f, y + 1.18f, a + 0.20f, y + 1.64f, 0.12f, 246, 204, 174);   // face
    Q(a - 0.24f, y + 1.56f, a + 0.24f, y + 1.70f, 0.13f, 96, 56, 30);      // hair on top
    Q(a - 0.24f, y + 0.90f, a - 0.19f, y + 1.60f, 0.125f, 104, 62, 34);    // hair down the left
    Q(a + 0.19f, y + 0.90f, a + 0.24f, y + 1.60f, 0.125f, 104, 62, 34);    // hair down the right
    Q(a - 0.14f, y + 1.38f, a - 0.04f, y + 1.46f, 0.135f, 30, 22, 18);     // left eye
    Q(a + 0.04f, y + 1.38f, a + 0.14f, y + 1.46f, 0.135f, 30, 22, 18);     // right eye
    Q(a - 0.08f, y + 1.26f, a + 0.08f, y + 1.29f, 0.135f, 190, 90, 96);    // smile
    for (int i = 0; i < 4; i++) {                                          // the money spread: a fan of notes in both hands
        float up = i * 0.10f;
        Q(a - 0.78f + i * 0.05f, y + 1.68f + up, a + 0.78f - i * 0.05f, y + 1.78f + up, 0.14f, 96, 194, 112);
    }
    Q(a - 0.10f, y + 1.86f, a + 0.10f, y + 1.94f, 0.15f, 136, 214, 146);   // the band round the notes
}
static void viper_draw(float a, float y, int f, int pw, int star, int tail)   // Viper: tracksuit, white stripes and sneakers; powerups change his size and suit
{
    float s = pw ? 1.24f : 1.0f;
    int jr = 32, jg = 34, jb = 54;                             // dark tracksuit
    if (pw == 2) { jr = 186; jg = 54; jb = 42; }              // Fire Viper: red and white suit
    else if (pw == 3) { jr = 112; jg = 76; jb = 46; }         // Leaf Viper: brown raccoon suit
    if (star && ((frame >> 2) & 1)) { jr = 250; jg = 232; jb = 80; }
    float step = (!pwin && pground && fabsf(pvx) > 0.02f) ? sinf(frame * 0.5f) * 0.08f : 0;
#define VQ(x0, y0, x1, y1, z, r, g, b) Q(a + (x0) * s, y + (y0) * s, a + (x1) * s, y + (y1) * s, z, r, g, b)
    VQ(-0.26f, -0.02f + step, -0.02f, 0.08f + step, 0.20f, 242, 242, 246);  // back sneaker
    VQ(0.00f, -0.02f - step, 0.24f, 0.08f - step, 0.20f, 250, 250, 254);    // front sneaker
    VQ(-0.22f, 0.06f + step, -0.05f, 0.44f + step, 0.21f, jr, jg, jb);      // back leg
    VQ(-0.25f, 0.10f + step, -0.22f, 0.42f + step, 0.215f, 236, 236, 242);  // back leg stripe
    VQ(0.02f, 0.06f - step, 0.19f, 0.46f - step, 0.21f, jr, jg, jb);        // front leg
    VQ(0.16f, 0.10f - step, 0.19f, 0.44f - step, 0.215f, 236, 236, 242);    // front leg stripe
    VQ(-0.20f, 0.42f, 0.20f, 0.96f, 0.22f, jr, jg, jb);                     // jacket
    VQ(-0.02f, 0.46f, 0.02f, 0.93f, 0.225f, 76, 78, 100);                   // zip
    VQ(-0.11f, 0.92f, 0.11f, 0.99f, 0.226f, 232, 232, 240);                 // collar
    VQ(-0.35f, 0.54f + step, -0.20f, 0.90f + step, 0.22f, jr, jg, jb);      // back arm
    VQ(-0.38f, 0.58f + step, -0.35f, 0.88f + step, 0.225f, 236, 236, 242);  // sleeve stripe
    VQ(-0.37f, 0.44f + step, -0.27f, 0.56f + step, 0.226f, 150, 100, 70);   // back hand
    VQ(0.20f, 0.60f - step, f * 0.40f, 0.74f - step, 0.23f, jr, jg, jb);    // front arm, forward
    VQ(f < 0 ? f * 0.40f : 0.24f, 0.72f - step, f < 0 ? 0.24f : f * 0.40f, 0.75f - step, 0.235f, 236, 236, 242); // sleeve stripe
    VQ(f * 0.38f, 0.62f - step, f * 0.46f, 0.72f - step, 0.24f, 150, 100, 70); // front hand
    VQ(-0.19f, 0.92f, 0.19f, 1.34f, 0.24f, 152, 102, 72);                   // head
    VQ(-0.23f, 1.06f, -0.19f, 1.18f, 0.24f, 140, 94, 66);                   // left ear
    VQ(0.19f, 1.06f, 0.23f, 1.18f, 0.24f, 140, 94, 66);                     // right ear
    VQ(-0.19f, 1.30f, 0.19f, 1.38f, 0.245f, 24, 22, 24);                    // short hair
    VQ(-0.19f, 1.20f, -0.15f, 1.30f, 0.245f, 24, 22, 24);                   // sideburn
    VQ(0.15f, 1.20f, 0.19f, 1.30f, 0.245f, 24, 22, 24);                     // sideburn
    VQ(-0.14f, 1.24f, -0.03f, 1.26f, 0.25f, 30, 24, 20);                    // left brow
    VQ(0.03f, 1.24f, 0.14f, 1.26f, 0.25f, 30, 24, 20);                      // right brow
    VQ(-0.13f, 1.12f, -0.03f, 1.20f, 0.25f, 246, 244, 240);                 // left eye
    VQ(0.03f, 1.12f, 0.13f, 1.20f, 0.25f, 246, 244, 240);                   // right eye
    VQ(-0.10f, 1.13f, -0.05f, 1.19f, 0.255f, 26, 20, 16);                   // left pupil
    VQ(0.05f, 1.13f, 0.10f, 1.19f, 0.255f, 26, 20, 16);                     // right pupil
    VQ(-0.03f, 1.04f, 0.03f, 1.10f, 0.25f, 132, 86, 60);                    // nose
    VQ(-0.08f, 0.99f, 0.08f, 1.02f, 0.255f, 120, 60, 56);                   // mouth
    VQ(-0.07f, 0.93f, 0.07f, 0.99f, 0.246f, 30, 24, 22);                    // goatee
    if (pw == 2) {                                            // Fire Viper: a white cap with a red mark
        VQ(-0.23f, 1.30f, 0.23f, 1.40f, 0.25f, 246, 242, 232);
        VQ(0.00f, 1.36f, 0.34f, 1.43f, 0.252f, 246, 242, 232);
        VQ(0.06f, 1.32f, 0.14f, 1.38f, 0.253f, 220, 60, 40);
    } else if (pw == 3) {                                     // Leaf Viper: raccoon ears and a striped tail
        VQ(-0.22f, 1.48f, -0.08f, 1.68f, 0.245f, 120, 78, 42);
        VQ(0.08f, 1.48f, 0.22f, 1.68f, 0.245f, 120, 78, 42);
        VQ(-0.18f, 1.50f, -0.12f, 1.62f, 0.25f, 224, 196, 156);
        VQ(0.12f, 1.50f, 0.18f, 1.62f, 0.25f, 224, 196, 156);
        float wag = sinf(frame * 0.25f) * 0.08f;
        VQ(-0.68f, 0.34f + wag, -0.34f, 0.56f + wag, 0.205f, 132, 86, 42);
        VQ(-0.84f, 0.48f + wag, -0.56f, 0.68f + wag, 0.21f, 104, 64, 32);
        VQ(-0.74f, 0.46f + wag, -0.64f, 0.66f + wag, 0.215f, 224, 196, 156);
        VQ(-0.52f, 0.38f + wag, -0.42f, 0.56f + wag, 0.215f, 224, 196, 156);
    }
    if (tail) {                                               // tail spin: a ring of brown/white tail blocks
        for (int i = 0; i < 6; i++) {
            float ang = frame * 0.9f + i * 1.05f;
            float cx = cosf(ang) * 0.62f, cy = 0.68f + sinf(ang) * 0.36f;
            VQ(cx - 0.11f, cy - 0.11f, cx + 0.11f, cy + 0.11f, 0.26f, i & 1 ? 224 : 150, i & 1 ? 196 : 96, i & 1 ? 156 : 46);
        }
    }
#undef VQ
}
static void viper_at(float a, float y, int f) { viper_draw(a, y, f, 0, 0, 0); }
static void plat_draw(int attract)
{
    if (attract) pcam = 8 + (frame / 2) % 100;
    if (shooter) glClearColor(5, 3, 10, 31); else glClearColor(11, 19, 30, 31);
    cam2d(5.6f, 13.2f);
    begin2d();
    int x0 = (int)pcam - 10, x1 = (int)pcam + 10;
    if (x0 < 0) x0 = 0;
    if (x1 > LW) x1 = LW;
    for (int i = 0; i < 6; i++) {                                // far hills / towers
        float bx = i * 9.0f - fmodf(pcam * 0.4f, 9.0f) - 22, bh = 3 + (i * 37 % 4);
        if (shooter) Q(bx, 0, bx + 3, bh + 3, -0.4f, 24, 16, 44); else Q(bx, 0, bx + 6, bh, -0.4f, 70, 150, 90);
    }
    for (int y = 0; y < LH; y++) {
        for (int x = x0; x < x1; x++) {
            char c = lv[y][x];
            if (c == '#' || c == '=') {                           // merge horizontal runs
                int e = x;
                while (e + 1 < x1 && lv[y][e + 1] == c) e++;
                float a = x - pcam, b2 = e + 1 - pcam;
                if (c == '#') {
                    if (shooter) Q(a, y, b2, y + 1, 0, 70, 60, 96); else Q(a, y, b2, y + 1, 0, 150, 96, 50);
                    if (y == LH - 1 || (lv[y + 1][x] != '#')) { if (shooter) Q(a, y + 0.8f, b2, y + 1, 0.02f, 150, 130, 190); else Q(a, y + 0.75f, b2, y + 1, 0.02f, 80, 190, 70); }
                } else { Q(a, y, b2, y + 1, 0, 200, 120, 60); Q(a, y + 0.42f, b2, y + 0.5f, 0.02f, 120, 60, 30); }
                x = e;
            } else if (c == 'o') {
                float a = x - pcam + 0.3f;
                if (shooter) {                                     // Triple T's stage: the gold coin
                    float w = 0.4f * fabsf(sinf(frame * 0.1f + x)) + 0.05f;
                    Q(a + 0.2f - w / 2, y + 0.25f, a + 0.2f + w / 2, y + 0.75f, 0.05f, 255, 220, 40);
                } else if (x & 1) tube_at(a, y);                   // Viper Bros: long glass cylinder tube
                else rock_at(a, y);                                // Viper Bros: white rock
            } else if (c == 'B' && !shooter) {                     // Viper Bros: breakable brick
                float a = x - pcam;
                Q(a + 0.02f, y + 0.02f, a + 0.98f, y + 0.98f, 0.04f, 190, 96, 46);
                Q(a + 0.02f, y + 0.02f, a + 0.98f, y + 0.16f, 0.05f, 234, 142, 80);
                Q(a + 0.02f, y + 0.44f, a + 0.98f, y + 0.52f, 0.05f, 124, 56, 26);
                Q(a + 0.44f, y + 0.16f, a + 0.52f, y + 0.44f, 0.05f, 124, 56, 26);
                Q(a + 0.44f, y + 0.52f, a + 0.52f, y + 0.98f, 0.05f, 124, 56, 26);
            } else if (c == '?' && !shooter) {                     // Viper Bros: ? block with a powerup inside
                float a = x - pcam;
                int glow = (int)(sinf(frame * 0.12f + x) * 18);
                Q(a + 0.02f, y + 0.02f, a + 0.98f, y + 0.98f, 0.04f, 224 + glow, 150 + glow, 28);
                Q(a + 0.08f, y + 0.08f, a + 0.92f, y + 0.92f, 0.05f, 250, 190, 52);
                Q(a + 0.30f, y + 0.72f, a + 0.68f, y + 0.82f, 0.06f, 88, 50, 16);
                Q(a + 0.58f, y + 0.50f, a + 0.68f, y + 0.74f, 0.06f, 88, 50, 16);
                Q(a + 0.40f, y + 0.44f, a + 0.68f, y + 0.54f, 0.06f, 88, 50, 16);
                Q(a + 0.40f, y + 0.28f, a + 0.50f, y + 0.46f, 0.06f, 88, 50, 16);
                Q(a + 0.42f, y + 0.12f, a + 0.54f, y + 0.22f, 0.06f, 88, 50, 16);
            } else if (c == 'u' && !shooter) {                     // used ? block
                float a = x - pcam;
                Q(a + 0.02f, y + 0.02f, a + 0.98f, y + 0.98f, 0.04f, 118, 80, 44);
                Q(a + 0.08f, y + 0.08f, a + 0.92f, y + 0.92f, 0.05f, 154, 106, 58);
            } else if (c == 'F') {
                if (y == 2 && !pwin) {                             // the scene has its own figures
                    if (shooter) ballerina_at(x - pcam, y);        // Ballerina Cappuccina waits at the level end
                    else john_pork(x - pcam, y, frame, 1, 0);      // Viper Bros: John Pork and the money spread
                }
            }
        }
    }
    if (!shooter) {                                            // powerups and brick bits in the world
        for (int i = 0; i < 16; i++) if (pws[i].alive) {
            Pw *w = &pws[i];
            float a = w->x - pcam, y = w->y + sinf(frame * 0.1f + i) * 0.025f;
            if (w->type == 0 || w->type == 3) {                // Super Mushroom (red) / 1-Up Mushroom (green)
                int cr = w->type == 0 ? 226 : 64, cg = w->type == 0 ? 52 : 184, cb = w->type == 0 ? 44 : 72;
                Q(a - 0.32f, y + 0.30f, a + 0.32f, y + 0.64f, 0.14f, cr, cg, cb);
                Q(a - 0.24f, y + 0.56f, a + 0.24f, y + 0.70f, 0.145f, cr, cg, cb);
                Q(a - 0.20f, y + 0.10f, a + 0.20f, y + 0.34f, 0.135f, 242, 224, 184);
                Q(a - 0.24f, y + 0.40f, a - 0.12f, y + 0.52f, 0.15f, 250, 246, 238);   // white spots
                Q(a + 0.06f, y + 0.48f, a + 0.20f, y + 0.60f, 0.15f, 250, 246, 238);
                Q(a + 0.02f, y + 0.30f, a + 0.14f, y + 0.40f, 0.15f, 250, 246, 238);
                Q(a - 0.10f, y + 0.20f, a - 0.04f, y + 0.26f, 0.145f, 80, 58, 40);     // eyes on the stem
                Q(a + 0.04f, y + 0.20f, a + 0.10f, y + 0.26f, 0.145f, 80, 58, 40);
            } else if (w->type == 1) {                        // Fire Flower: green stem and leaves, orange/yellow flower
                Q(a - 0.07f, y + 0.04f, a + 0.07f, y + 0.44f, 0.14f, 60, 156, 72);
                Q(a - 0.28f, y + 0.12f, a - 0.06f, y + 0.22f, 0.14f, 76, 178, 84);
                Q(a + 0.06f, y + 0.12f, a + 0.28f, y + 0.22f, 0.14f, 76, 178, 84);
                Q(a - 0.24f, y + 0.42f, a + 0.24f, y + 0.66f, 0.15f, 248, 126, 38);    // outer petals
                Q(a - 0.14f, y + 0.58f, a + 0.14f, y + 0.76f, 0.155f, 252, 178, 46);
                Q(a - 0.14f, y + 0.38f, a + 0.14f, y + 0.54f, 0.16f, 255, 238, 200);   // face
                Q(a - 0.10f, y + 0.44f, a - 0.03f, y + 0.50f, 0.165f, 40, 30, 24);
                Q(a + 0.03f, y + 0.44f, a + 0.10f, y + 0.50f, 0.165f, 40, 30, 24);
            } else if (w->type == 2) {                        // Super Star: yellow star with a bright face
                float tw = sinf(frame * 0.3f + i) * 0.03f;
                Q(a - 0.14f, y + 0.12f + tw, a + 0.14f, y + 0.62f + tw, 0.14f, 250, 224, 56);
                Q(a - 0.30f, y + 0.28f + tw, a + 0.30f, y + 0.46f + tw, 0.145f, 250, 224, 56);
                Q(a - 0.08f, y + 0.58f + tw, a + 0.08f, y + 0.80f + tw, 0.14f, 250, 224, 56);
                Q(a - 0.22f, y + 0.04f + tw, a - 0.10f, y + 0.20f + tw, 0.135f, 250, 224, 56);
                Q(a + 0.10f, y + 0.04f + tw, a + 0.22f, y + 0.20f + tw, 0.135f, 250, 224, 56);
                Q(a - 0.11f, y + 0.34f + tw, a - 0.03f, y + 0.44f + tw, 0.155f, 36, 28, 20);
                Q(a + 0.03f, y + 0.34f + tw, a + 0.11f, y + 0.44f + tw, 0.155f, 36, 28, 20);
                Q(a - 0.05f, y + 0.24f + tw, a + 0.05f, y + 0.28f + tw, 0.155f, 160, 84, 36);
            } else {                                           // Super Leaf: brown leaf with a pale centre stripe
                Q(a - 0.20f, y + 0.10f, a + 0.20f, y + 0.68f, 0.14f, 164, 104, 48);
                Q(a - 0.28f, y + 0.30f, a - 0.16f, y + 0.52f, 0.14f, 140, 84, 36);
                Q(a + 0.16f, y + 0.30f, a + 0.28f, y + 0.52f, 0.14f, 140, 84, 36);
                Q(a - 0.05f, y + 0.14f, a + 0.05f, y + 0.64f, 0.15f, 232, 204, 164);
                Q(a - 0.12f, y + 0.40f, a - 0.05f, y + 0.46f, 0.16f, 58, 38, 24);
                Q(a + 0.05f, y + 0.40f, a + 0.12f, y + 0.46f, 0.16f, 58, 38, 24);
            }
        }
        for (int i = 0; i < 48; i++) if (pdeb_life[i] > 0) {
            float a = pdeb_x[i] - pcam;
            Q(a - 0.08f, pdeb_y[i] - 0.08f, a + 0.08f, pdeb_y[i] + 0.08f, 0.16f, pdeb_r[i], pdeb_g[i], pdeb_b[i]);
        }
    }
    for (int i = 0; i < 24; i++) {
        En *e = &en[i];
        if (!e->alive || fabsf(e->x - pcam) > 11) continue;
        if (pbeat == BEAT_VANISH && pbeat_t > 30) continue;        // John Pork has gone; only the key is left
        float a = e->x - pcam, y = e->y, wob = sinf(frame * 0.3f + i) * 0.05f;
        if (e->kind == 1) {                                       // Barone Brodo: a soup pot with a crown
            Q(a - 1.1f, y, a + 1.1f, y + 1.3f, 0.1f, 120, 124, 140);
            Q(a - 1.3f, y + 1.2f, a + 1.3f, y + 1.45f, 0.12f, 170, 174, 190);
            Q(a - 0.9f, y + 1.45f, a + 0.9f, y + 1.6f, 0.12f, 230, 120, 40);
            Q(a - 0.5f, y + 1.6f, a + 0.5f, y + 2.0f, 0.12f, 250, 210, 60);
            Q(a - 0.6f, y + 0.6f, a - 0.2f, y + 0.9f, 0.14f, 255, 255, 255); Q(a + 0.2f, y + 0.6f, a + 0.6f, y + 0.9f, 0.14f, 255, 255, 255);
            Q(a - 0.45f, y + 0.65f, a - 0.3f, y + 0.8f, 0.16f, 20, 20, 20); Q(a + 0.3f, y + 0.65f, a + 0.45f, y + 0.8f, 0.16f, 20, 20, 20);
        } else if (e->kind == 2) {                                // John Pork: a pig head in a suit
            john_pork(a, y, e->t, pbeat == BEAT_MONEY, ppunch > 0);
        } else if (e->kind == 3) {                                // a big 6 that throws little 7s
            number_boss(a, y, 1.2f, 6);
        } else if (e->kind == 4) {                                // a big 7 that throws little 6s
            number_boss(a, y, 1.2f, 7);
        } else if (shooter) {                                     // ladle minion
            Q(a - 0.35f, y, a + 0.35f, y + 0.5f + wob, 0.1f, 150, 80, 170);
            Q(a - 0.08f, y + 0.5f, a + 0.08f, y + 1.0f, 0.1f, 190, 190, 200);
        } else if (e->vt == 0) {                                  // Shy Guy: red robe, white mask, brown shoes
            float hop = fabsf(e->vx) > 0.001f ? sinf(frame * 0.35f + i) * 0.03f : 0;
            y += hop;
            Q(a - 0.30f, y + 0.00f, a - 0.04f, y + 0.14f, 0.20f, 120, 72, 32);
            Q(a + 0.04f, y + 0.00f, a + 0.30f, y + 0.14f, 0.20f, 120, 72, 32);
            Q(a - 0.34f, y + 0.12f, a + 0.34f, y + 0.66f, 0.20f, 208, 42, 48);
            Q(a - 0.34f, y + 0.56f, a + 0.34f, y + 0.70f, 0.205f, 236, 70, 70);
            Q(a - 0.12f, y + 0.34f, a + 0.12f, y + 0.42f, 0.21f, 226, 190, 64);   // belt buckle
            Q(a - 0.22f, y + 0.62f, a + 0.22f, y + 1.04f, 0.22f, 248, 242, 232);
            Q(a - 0.11f, y + 0.82f, a - 0.04f, y + 0.94f, 0.23f, 30, 26, 24);
            Q(a + 0.04f, y + 0.82f, a + 0.11f, y + 0.94f, 0.23f, 30, 26, 24);
            Q(a - 0.07f, y + 0.72f, a + 0.07f, y + 0.76f, 0.23f, 120, 76, 70);
        } else if (e->vt == 1) {                                  // Snifit: purple robe and a white mask with a round snout
            Q(a - 0.28f, y + 0.00f, a - 0.04f, y + 0.14f, 0.20f, 112, 66, 32);
            Q(a + 0.04f, y + 0.00f, a + 0.28f, y + 0.14f, 0.20f, 112, 66, 32);
            Q(a - 0.32f, y + 0.12f, a + 0.32f, y + 0.66f, 0.20f, 142, 62, 164);
            Q(a - 0.32f, y + 0.56f, a + 0.32f, y + 0.68f, 0.205f, 186, 96, 204);
            Q(a - 0.20f, y + 0.62f, a + 0.20f, y + 1.02f, 0.22f, 248, 242, 232);
            Q(a - 0.11f, y + 0.84f, a - 0.04f, y + 0.94f, 0.23f, 30, 26, 24);
            Q(a + 0.04f, y + 0.84f, a + 0.11f, y + 0.94f, 0.23f, 30, 26, 24);
            Q(a - 0.13f, y + 0.68f, a + 0.13f, y + 0.80f, 0.235f, 26, 22, 28);   // the snout barrel
            Q(a - 0.06f, y + 0.71f, a + 0.06f, y + 0.77f, 0.24f, 252, 216, 120);
        } else if (e->vt == 2) {                                  // Ninji: black spiky ninja that hops
            float jy = (e->vy > 0) ? 0.10f : 0.0f;
            y += jy;
            Q(a - 0.24f, y + 0.18f, a + 0.24f, y + 0.68f, 0.20f, 32, 30, 44);
            Q(a - 0.11f, y + 0.62f, a + 0.11f, y + 0.92f, 0.195f, 32, 30, 44);   // top spike
            Q(a - 0.44f, y + 0.34f, a - 0.18f, y + 0.54f, 0.20f, 32, 30, 44);    // side spikes
            Q(a + 0.18f, y + 0.34f, a + 0.44f, y + 0.54f, 0.20f, 32, 30, 44);
            Q(a - 0.30f, y + 0.02f, a - 0.10f, y + 0.22f, 0.20f, 32, 30, 44);    // feet spikes
            Q(a + 0.10f, y + 0.02f, a + 0.30f, y + 0.22f, 0.20f, 32, 30, 44);
            Q(a - 0.17f, y + 0.40f, a - 0.04f, y + 0.54f, 0.215f, 250, 248, 242);
            Q(a + 0.04f, y + 0.40f, a + 0.17f, y + 0.54f, 0.215f, 250, 248, 242);
            Q(a - 0.10f, y + 0.24f, a + 0.10f, y + 0.30f, 0.215f, 250, 248, 242); // fangs
        } else if (e->vt == 3) {                                  // Bob-omb: dark bomb, yellow feet, key and fuse
            float lit = e->act == 1 && ((e->fuse / 4) & 1);
            Q(a - 0.28f, y + 0.00f, a - 0.04f, y + 0.16f, 0.20f, 246, 198, 54);
            Q(a + 0.04f, y + 0.00f, a + 0.28f, y + 0.16f, 0.20f, 246, 198, 54);
            Q(a - 0.34f, y + 0.12f, a + 0.34f, y + 0.76f, 0.20f, 34, 38, 62);
            Q(a - 0.26f, y + 0.18f, a + 0.26f, y + 0.68f, 0.21f, 54, 62, 100);
            Q(a - 0.20f, y + 0.46f, a - 0.06f, y + 0.62f, 0.22f, 250, 248, 242);
            Q(a + 0.06f, y + 0.46f, a + 0.20f, y + 0.62f, 0.22f, 250, 248, 242);
            Q(a - 0.15f, y + 0.50f, a - 0.09f, y + 0.58f, 0.225f, 24, 20, 20);
            Q(a + 0.09f, y + 0.50f, a + 0.15f, y + 0.58f, 0.225f, 24, 20, 20);
            Q(a - 0.10f, y + 0.76f, a + 0.10f, y + 0.86f, 0.21f, 198, 198, 208);   // key stem
            Q(a - 0.18f, y + 0.84f, a - 0.06f, y + 0.98f, 0.21f, 198, 198, 208);
            Q(a + 0.06f, y + 0.84f, a + 0.18f, y + 0.98f, 0.21f, 198, 198, 208);
            if (e->act == 1) {
                Q(a - 0.06f, y + 0.94f, a + 0.06f, y + 1.08f, 0.22f, lit ? 255 : 248, lit ? 244 : 150, lit ? 170 : 40);
                Q(a - 0.02f, y + 1.04f, a + 0.02f, y + 1.16f, 0.23f, 255, 228, 100);
            }
        } else {                                                  // Pidgit: black bird riding a red magic carpet
            Q(a - 0.62f, y + 0.04f, a + 0.62f, y + 0.20f, 0.20f, 196, 48, 62);
            Q(a - 0.62f, y + 0.02f, a + 0.62f, y + 0.08f, 0.205f, 244, 200, 70);   // gold fringe
            Q(a - 0.52f, y + 0.20f, a - 0.26f, y + 0.34f, 0.20f, 226, 74, 86);
            Q(a + 0.26f, y + 0.20f, a + 0.52f, y + 0.34f, 0.20f, 226, 74, 86);
            Q(a - 0.26f, y + 0.20f, a + 0.26f, y + 0.72f, 0.21f, 34, 32, 42);      // bird body
            Q(a - 0.54f, y + 0.34f, a - 0.24f, y + 0.58f, 0.215f, 46, 44, 56);     // wings
            Q(a + 0.24f, y + 0.34f, a + 0.54f, y + 0.58f, 0.215f, 46, 44, 56);
            Q(a - 0.12f, y + 0.48f, a + 0.16f, y + 0.62f, 0.22f, 248, 160, 42);    // beak
            Q(a - 0.18f, y + 0.54f, a - 0.06f, y + 0.66f, 0.22f, 250, 248, 242);   // eyes
            Q(a + 0.06f, y + 0.54f, a + 0.18f, y + 0.66f, 0.22f, 250, 248, 242);
            Q(a - 0.13f, y + 0.57f, a - 0.08f, y + 0.63f, 0.225f, 24, 20, 20);
            Q(a + 0.08f, y + 0.57f, a + 0.13f, y + 0.63f, 0.225f, 24, 20, 20);
        }
    }
    for (int i = 0; i < 14; i++) if (bl[i].life > 0) {
        float a = bl[i].x - pcam;
        if (bl[i].mine) {
            if (shooter) Q(a - 0.15f, bl[i].y - 0.08f, a + 0.15f, bl[i].y + 0.08f, 0.15f, 226, 188, 126);
            else {                                                // Viper's fireball
                Q(a - 0.17f, bl[i].y - 0.17f, a + 0.17f, bl[i].y + 0.17f, 0.15f, 242, 88, 30);
                Q(a - 0.11f, bl[i].y - 0.11f, a + 0.11f, bl[i].y + 0.11f, 0.16f, 255, 180, 50);
                Q(a - 0.05f, bl[i].y - 0.05f, a + 0.05f, bl[i].y + 0.05f, 0.17f, 255, 240, 156);
            }
        } else if (bl[i].num) {                                   // a little 6 or 7 on a dark plate, big enough to read as a number
            Q(a - 0.34f, bl[i].y - 0.40f, a + 0.34f, bl[i].y + 0.24f, 0.145f, 44, 26, 58);
            seg_digit(a - 0.22f, bl[i].y - 0.40f, 0.5f, bl[i].num, 255, 236, 120);
        }
        else if (shooter) Q(a - 0.15f, bl[i].y - 0.15f, a + 0.15f, bl[i].y + 0.15f, 0.15f, 255, 120, 40);
        else {                                                    // Snifit pellet
            Q(a - 0.14f, bl[i].y - 0.14f, a + 0.14f, bl[i].y + 0.14f, 0.15f, 40, 38, 50);
            Q(a - 0.07f, bl[i].y - 0.07f, a + 0.07f, bl[i].y + 0.07f, 0.16f, 250, 242, 226);
        }
    }
    if (pcage) cage_draw(pcagex - pcam, pcagey, pcage == 2);
    if (pkey) key_draw(LW - 9.0f - pcam, 2);
    if (ppunch > 0) {                                          // the ground punch shakes the floor
        float a = boss_ptr() ? boss_ptr()->x - pcam : LW - 8 - pcam;
        Q(a - 2.2f, 1.94f, a - 1.4f, 2.00f, 0.18f, 250, 230, 160); Q(a + 1.4f, 1.94f, a + 2.2f, 2.00f, 0.18f, 250, 230, 160);
        Q(a - 1.6f, 1.90f, a - 1.2f, 1.94f, 0.17f, 250, 210, 120); Q(a + 1.2f, 1.90f, a + 1.6f, 1.94f, 0.17f, 250, 210, 120);
    }
    if (pbeat == BEAT_MONEY) {                                 // the money spread over a beaten Triple T
        float a = LW - 8 - pcam;
        for (int i = 0; i < 12; i++) {
            float ph = pbeat_t * 0.03f + i * 1.7f;
            float nx = a + sinf(ph) * (0.9f + i * 0.16f);
            float ny = 2.4f + cosf(ph * 1.3f) * 0.8f + (i % 3) * 0.55f;
            Q(nx - 0.17f, ny, nx + 0.17f, ny + 0.10f, 0.20f, 96, 196, 116);
        }
    }
    if (!attract && !pwin && (!pif || (frame & 2))) {
        float a = ppx - pcam, y = ppy, f = pface, step = pground && fabsf(pvx) > 0.02f ? sinf(frame * 0.5f) * 0.08f : 0;
        if (shooter) {                                            // Triple T: an upright log with a carved face, twig arms and legs, and a wooden rifle
            Q(a - 0.14f, y + step, a - 0.03f, y + 0.05f + step, 0.20f, 158, 102, 52);      // left foot
            Q(a + 0.03f, y + step, a + 0.14f, y + 0.05f + step, 0.20f, 158, 102, 52);      // right foot
            Q(a - 0.10f, y + 0.04f + step, a - 0.02f, y + 0.30f + step, 0.21f, 176, 118, 62); // left leg
            Q(a + 0.02f, y + 0.04f + step, a + 0.10f, y + 0.30f + step, 0.21f, 176, 118, 62); // right leg
            Q(a - 0.19f, y + 0.28f + step, a + 0.19f, y + 1.04f + step, 0.22f, 176, 118, 62); // log body
            Q(a - 0.12f, y + 0.30f + step, a - 0.09f, y + 1.02f + step, 0.225f, 148, 94, 46); // grain, left
            Q(a + 0.07f, y + 0.30f + step, a + 0.10f, y + 1.02f + step, 0.225f, 148, 94, 46); // grain, right
            Q(a - 0.19f, y + 1.02f + step, a + 0.19f, y + 1.08f + step, 0.22f, 190, 132, 70);  // rounded top
            Q(a - 0.14f, y + 1.08f + step, a + 0.14f, y + 1.13f + step, 0.225f, 200, 142, 78); // rounded top
            Q(a - 0.13f, y + 0.84f + step, a - 0.02f, y + 0.96f + step, 0.23f, 250, 246, 238); // left eye white
            Q(a + 0.02f, y + 0.84f + step, a + 0.13f, y + 0.96f + step, 0.23f, 250, 246, 238); // right eye white
            Q(a - 0.10f, y + 0.86f + step, a - 0.04f, y + 0.94f + step, 0.235f, 30, 20, 12);  // left pupil
            Q(a + 0.04f, y + 0.86f + step, a + 0.10f, y + 0.94f + step, 0.235f, 30, 20, 12);  // right pupil
            Q(a - 0.13f, y + 0.98f + step, a - 0.02f, y + 1.00f + step, 0.235f, 110, 68, 32); // left brow
            Q(a + 0.02f, y + 0.98f + step, a + 0.13f, y + 1.00f + step, 0.235f, 110, 68, 32); // right brow
            Q(a - 0.06f, y + 0.72f + step, a + 0.06f, y + 0.75f + step, 0.23f, 100, 56, 26);  // smile
            Q(a - 0.27f, y + 0.68f + step, a - 0.19f, y + 0.86f + step, 0.22f, 176, 118, 62); // left arm
            Q(a + 0.19f, y + 0.64f + step, a + 0.30f, y + 0.78f + step, 0.24f, 176, 118, 62); // right arm, forward
            Q(a + f * 0.10f, y + 0.66f + step, a + f * 0.26f, y + 0.74f + step, 0.245f, 128, 78, 36); // rifle stock
            Q(a + f * 0.24f, y + 0.68f + step, a + f * 0.66f, y + 0.74f + step, 0.25f, 196, 148, 92);  // rifle barrel
            Q(a + f * 0.64f, y + 0.68f + step, a + f * 0.70f, y + 0.74f + step, 0.255f, 70, 46, 24);  // muzzle
        } else viper_draw(a, y, pface, pwr, pstar > 0, ptail > 0);
    }
    if (pwin) {                                                // the last level: Viper and a girl on each side, all three holding out the cash
        float c = 0;                                           // screen coordinates: the world is drawn as x - pcam
        for (int i = 0; i < 14; i++) {                          // notes drifting down over them
            float ph = pwin_t * 0.03f + i * 1.7f;
            float nx = c + sinf(ph) * (1.2f + i * 0.22f);
            float ny = 3.2f + cosf(ph * 1.3f) * 0.9f + (i % 3) * 0.5f;
            Q(nx - 0.15f, ny, nx + 0.15f, ny + 0.09f, 0.30f, 96, 196, 116);
        }
        girl_at(c - 2.5f, 2, 0, (int)frame);
        girl_at(c + 2.5f, 2, 1, (int)frame + 40);
        viper_at(c, 2, 1);
    }
    glEnd();
    glFlush(0);
}
static void plat_hud(void)
{
    printf("\x1b[1;1HLIVES ");
    for (int i = 0; i < (shooter ? 3 : 9); i++) printf("%c", i < php ? '#' : '.');
    if (shooter) printf("  STAGE %d ", plevel + 1);
    else printf("  STAGE %d/8", plevel + 1);
    if (!shooter) {
        const char *pn = pwr == 2 ? "FIRE" : pwr == 3 ? "LEAF" : pwr == 1 ? "BIG" : "SMALL";
        char b[40];
        if (pstar) sprintf(b, "  POWER STAR %d", (pstar + 59) / 60);
        else sprintf(b, "  POWER %s", pn);
        printf("\x1b[2;1H%-31s", b);
    }
    if (shooter) {
        En *b = boss_ptr();
        if (b && b->alive && !pbeat) {
            if (b->kind == 2 && plevel + 1 == 16) printf(" JOHN PORK ACT %d/3  HP %d ", b->act, b->hp);
            else if (b->kind == 2) printf(" JOHN PORK  HP %d ", b->hp);
            else if (b->kind == 3) printf(" BOSS 6  HP %d ", b->hp);
            else if (b->kind == 4) printf(" BOSS 7  HP %d ", b->hp);
            else printf(" BARONE BRODO  HP %d ", b->hp);
        }
    }
    if (pmsg_t) {
        printf("\x1b[5;2H%-30s", pmsg);
        printf("\x1b[6;2H%-30s", pmsg2);
    }
}

// ================================================================ Pillman
static const char *MZ[13] = {
    "#####################", "#*........#........*#", "#.###.###.#.###.###.#", "#...................#",
    "#.###.#.#####.#.###.#", "#.....#...#...#.....#", "#####.### # ###.#####", "#.....#.......#.....#",
    "#.###.#.#####.#.###.#", "#...................#", "#.###.###.#.###.###.#", "#*........#........*#",
    "#####################" };
static char dots[13][22];
typedef struct { int cx, cy, dx, dy; float t; } Mv;
static Mv pm, gm[3];
static int pl_score, pl_lives, pl_power, pl_left, pl_level, pl_if;

static int wall(int x, int y) { return x < 0 || y < 0 || x > 20 || y > 12 || MZ[y][x] == '#'; }
static void pl_place(void)
{
    pm = (Mv){ 10, 9, 0, 0, 0 };
    for (int i = 0; i < 3; i++) gm[i] = (Mv){ 9 + i, 7, 0, 0, 0 };
    pl_if = 90; pl_power = 0;
}
static void pl_board(void)
{
    pl_left = 0;
    for (int y = 0; y < 13; y++) for (int x = 0; x < 21; x++) {
        dots[y][x] = (MZ[y][x] == '.' || MZ[y][x] == '*') ? MZ[y][x] : ' ';
        if (dots[y][x] != ' ') pl_left++;
    }
    pl_place();
}
static void pill_init(void) { pl_score = 0; pl_lives = 3; pl_level = 0; pl_board(); }
static void pill_cont(void) { pl_lives = 3; pl_place(); }
static int pill_score(void) { return pl_score; }
static float mvx(const Mv *m) { return m->cx + m->dx * m->t; }
static float mvy(const Mv *m) { return m->cy + m->dy * m->t; }

static int pill_tick(u32 kd, u32 kh)
{
    (void)kd;
    int wx = 0, wy = 0;
    if (kh & KEY_LEFT) wx = -1; else if (kh & KEY_RIGHT) wx = 1; else if (kh & KEY_UP) wy = -1; else if (kh & KEY_DOWN) wy = 1;
    if ((wx || wy) && wx == -pm.dx && wy == -pm.dy && pm.t > 0) { pm.cx += pm.dx; pm.cy += pm.dy; pm.dx = wx; pm.dy = wy; pm.t = 1 - pm.t; }
    if (pm.dx || pm.dy) { pm.t += 0.075f; if (pm.t >= 1) { pm.cx += pm.dx; pm.cy += pm.dy; pm.t = 0; } }
    if (pm.t == 0) {
        char *d = &dots[pm.cy][pm.cx];
        if (*d == '.') { *d = ' '; pl_score += 10; pl_left--; }
        if (*d == '*') { *d = ' '; pl_score += 50; pl_left--; pl_power = 360; }
        if ((wx || wy) && !wall(pm.cx + wx, pm.cy + wy)) { pm.dx = wx; pm.dy = wy; }
        else if (wall(pm.cx + pm.dx, pm.cy + pm.dy)) pm.dx = pm.dy = 0;
    }
    if (pl_left <= 0) { pl_level++; pl_score += 500; pl_board(); return 1; }
    if (pl_power) pl_power--;
    if (pl_if) { pl_if--; return 1; }
    for (int i = 0; i < 3; i++) {
        Mv *g = &gm[i];
        if (g->dx || g->dy) { g->t += pl_power ? 0.035f : 0.05f + pl_level * 0.005f; if (g->t >= 1) { g->cx += g->dx; g->cy += g->dy; g->t = 0; } }
        if (g->t == 0) {
            static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
            int best = -1, bd = 0, opts[4], no = 0;
            for (int k = 0; k < 4; k++) {
                if (wall(g->cx + DX[k], g->cy + DY[k])) continue;
                if (DX[k] == -g->dx && DY[k] == -g->dy && (g->dx || g->dy)) continue;
                opts[no++] = k;
                int ddx = pm.cx - (g->cx + DX[k]) + (i == 1 ? 3 : 0), ddy = pm.cy - (g->cy + DY[k]) + (i == 2 ? -3 : 0);
                int d = ddx * ddx + ddy * ddy;
                if (pl_power) d = -d;
                if (best < 0 || d < bd) { best = k; bd = d; }
            }
            if (no == 0) { g->dx = -g->dx; g->dy = -g->dy; }
            else { if (rand() % 100 < 30) best = opts[rand() % no]; g->dx = DX[best]; g->dy = DY[best]; }
        }
        float ex = mvx(g) - mvx(&pm), ey = mvy(g) - mvy(&pm);
        if (ex * ex + ey * ey < 0.4f) {
            if (pl_power) { pl_score += 200; *g = (Mv){ 10, 7, 0, 0, 0 }; }
            else { pl_lives--; pl_place(); if (pl_lives <= 0) return 0; break; }
        }
    }
    return 1;
}

static void pill_draw(int attract)
{
    glClearColor(1, 1, 5, 31);
    cam2d(0, 18.2f);
    begin2d();
    for (int y = 0; y < 13; y++) {
        float wy = 6 - y;
        for (int x = 0; x < 21; x++) {
            if (MZ[y][x] == '#') {
                int e = x;
                while (e + 1 < 21 && MZ[y][e + 1] == '#') e++;
                Q(x - 10.5f + 0.08f, wy - 0.42f, e - 9.5f - 0.08f, wy + 0.42f, 0, 40, 70, 220);
                Q(x - 10.5f + 0.2f, wy - 0.3f, e - 9.5f - 0.2f, wy + 0.3f, 0.02f, 8, 12, 60);
                x = e;
            } else if (dots[y][x] == '.') Q(x - 10.08f, wy - 0.08f, x - 9.92f, wy + 0.08f, 0, 255, 230, 200);
            else if (dots[y][x] == '*') { float r = 0.2f + 0.06f * sinf(frame * 0.2f); Q(x - 10 - r, wy - r, x - 10 + r, wy + r, 0, 120, 255, 140); }
        }
    }
    static const u8 GC[3][3] = { { 240, 80, 200 }, { 80, 230, 230 }, { 250, 160, 40 } };
    for (int i = 0; i < 3; i++) {
        float x = mvx(&gm[i]) - 10, y = 6 - mvy(&gm[i]);
        if (attract) { x = sinf(frame * 0.02f + i * 2) * 6; y = cosf(frame * 0.03f + i) * 3; }
        int blue = pl_power && (pl_power > 90 || (frame & 8));
        float wob = sinf(frame * 0.3f + i) * 0.05f;
        Q(x - 0.36f, y - 0.36f + wob, x + 0.36f, y + 0.36f, 0.1f, blue ? 60 : GC[i][0], blue ? 60 : GC[i][1], blue ? 255 : GC[i][2]);
        Q(x - 0.48f, y - 0.06f, x - 0.36f, y + 0.06f, 0.1f, GC[i][0], GC[i][1], GC[i][2]);       // germ spikes
        Q(x + 0.36f, y - 0.06f, x + 0.48f, y + 0.06f, 0.1f, GC[i][0], GC[i][1], GC[i][2]);
        Q(x - 0.06f, y + 0.36f, x + 0.06f, y + 0.48f, 0.1f, GC[i][0], GC[i][1], GC[i][2]);
        Q(x - 0.2f, y + 0.02f, x - 0.06f, y + 0.18f, 0.12f, 255, 255, 255); Q(x + 0.06f, y + 0.02f, x + 0.2f, y + 0.18f, 0.12f, 255, 255, 255);
    }
    if (!attract && (!pl_if || (frame & 4))) {                    // Pillman: a two-tone capsule
        float x = mvx(&pm) - 10, y = 6 - mvy(&pm);
        int horiz = pm.dy == 0;
        if (horiz) { Q(x - 0.4f, y - 0.26f, x, y + 0.26f, 0.15f, 240, 60, 70); Q(x, y - 0.26f, x + 0.4f, y + 0.26f, 0.15f, 250, 250, 250); }
        else { Q(x - 0.26f, y - 0.4f, x + 0.26f, y, 0.15f, 240, 60, 70); Q(x - 0.26f, y, x + 0.26f, y + 0.4f, 0.15f, 250, 250, 250); }
        Q(x - 0.06f, y + 0.02f, x + 0.06f, y + 0.14f, 0.17f, 20, 20, 20);
    }
    glEnd();
    glFlush(0);
}
static void pill_hud(void)
{
    printf("\x1b[1;1HLIVES ");
    for (int i = 0; i < 3; i++) printf("%c", i < pl_lives ? '#' : '.');
    printf("  ROUND %d ", pl_level + 1);
}

// ================================================================ Last Daydream (2D top-down RPG with turn battles)
// The cabinet's real game: a forest you walk from above, nightmare battles that start when one finds you, and a shrine
// that wakes you up once three nightmares are beaten. The turn rules are the ones this cabinet always had.
#define LDM_W 33
#define LDM_H 33
enum { LDM_GRASS, LDM_TREE, LDM_PATH, LDM_SHRINE };
static unsigned char ld_map[LDM_W][LDM_H];
static const char *LD_MON[6] = { "SLIME KING", "BAT SWARM", "STONE GOLEM", "MIRROR KNIGHT", "STORM WYRM", "DREAM EATER" };
static const char *LD_CMD[4] = { "FIGHT", "STARFIRE 5MP", "HEAL    4MP", "DEFEND" };
static int ld_hp, ld_mp, ld_mhp, ld_n, ld_sel, ld_state, ld_t, ld_score, ld_def, ld_act;
static char ld_msg[32];
static float ld_px, ld_py;                 // where the hero stands on the map
static int ld_mode, ld_face, ld_walk_t, ld_next, ld_fights, ld_over_t, ld_hurt_t;

enum { LDM_MAP, LDM_BATTLE, LDM_WAKE };

// The map camera sits over the hero in both directions, so the forest fills the screen around them.
static void ld_cam(float x, float y, float dist)
{
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(x * SC, y * SC, dist * SC, x * SC, y * SC, 0, 0, 1, 0);
}

static int ld_open(float x, float y)
{
    int tx = (int)floorf(x), ty = (int)floorf(y);
    if (tx < 1 || ty < 1 || tx >= LDM_W - 1 || ty >= LDM_H - 1) return 0;
    return ld_map[tx][ty] != LDM_TREE;
}

// A forest cut into blocks by walking lanes: about eleven tiles of cover between paths, so a walk always has a way
// through, and the shrine clearing sits at the far corner.
static void ld_gen(void)
{
    srand(4242);
    for (int x = 0; x < LDM_W; x++)
        for (int y = 0; y < LDM_H; y++) {
            int border = x == 0 || y == 0 || x == LDM_W - 1 || y == LDM_H - 1;
            ld_map[x][y] = (border || (rand() % 100) < 34) ? LDM_TREE : LDM_GRASS;
        }
    for (int i = 4; i < LDM_W - 1; i += 4) {
        for (int x = 1; x < LDM_W - 1; x++) ld_map[x][i] = LDM_PATH;
        for (int y = 1; y < LDM_H - 1; y++) ld_map[i][y] = LDM_PATH;
    }
    for (int x = 1; x <= 5; x++) for (int y = 1; y <= 5; y++) if (ld_map[x][y] == LDM_TREE) ld_map[x][y] = LDM_GRASS;
    for (int x = 25; x <= 31; x++) for (int y = 25; y <= 31; y++) if (ld_map[x][y] == LDM_TREE) ld_map[x][y] = LDM_GRASS;
    ld_map[28][28] = LDM_SHRINE;
    ld_px = 3.5f; ld_py = 3.5f; ld_face = 1;
}

static void ld_monster(void) { ld_mhp = 30 + ld_n * 14; ld_state = 0; ld_sel = 0; ld_def = 0; strcpy(ld_msg, "A nightmare blocks the way!"); }
static void ld_fight(void) { ld_mode = LDM_BATTLE; ld_hurt_t = 0; ld_monster(); sfx(SFX_UI); }

static void dream_init(void)
{
    ld_hp = 60; ld_mp = 20; ld_n = 0; ld_score = 0; ld_fights = 0; ld_walk_t = 0; ld_next = 130; ld_over_t = 0;
    ld_mode = LDM_MAP; ld_msg[0] = 0;
    ld_gen();
}
static void dream_cont(void) { ld_hp = 60; ld_mp = 20; ld_mode = LDM_MAP; ld_hurt_t = 0; }
static int dream_score(void) { return ld_score; }

static int dream_tick(u32 kd, u32 kh)
{
    (void)kd;
    if (ld_mode == LDM_MAP) {
        float sp = 0.055f, dx = 0, dy = 0;
        if (kh & KEY_LEFT) { dx = -sp; ld_face = 0; }
        if (kh & KEY_RIGHT) { dx = sp; ld_face = 1; }
        if (kh & KEY_UP) { dy = sp; ld_face = 2; }
        if (kh & KEY_DOWN) { dy = -sp; ld_face = 3; }
        if (dx || dy) {
            if (ld_open(ld_px + dx, ld_py)) ld_px += dx;
            if (ld_open(ld_px, ld_py + dy)) ld_py += dy;
            int tx = (int)ld_px, ty = (int)ld_py;
            if (ld_map[tx][ty] == LDM_SHRINE) {
                if (ld_fights >= 3) { ld_mode = LDM_WAKE; ld_over_t = 0; ld_score += 1500 + ld_hp * 20; return 1; }
                strcpy(ld_msg, "The shrine is sealed. Three nightmares.");
            } else if (ld_map[tx][ty] != LDM_PATH) {
                if (++ld_walk_t > ld_next) { ld_walk_t = 0; ld_next = 130 + rand() % 130; ld_fight(); }
            }
        }
        return 1;
    }
    if (ld_mode == LDM_WAKE) {
        ld_over_t++;
        return ld_over_t < 260;                   // the run ends on its own score, back at the cabinet
    }
    if (ld_state == 0) {
        if (kd & KEY_UP) ld_sel = (ld_sel + 3) % 4;
        if (kd & KEY_DOWN) ld_sel = (ld_sel + 1) % 4;
        if (kd & KEY_A) {
            if ((ld_sel == 1 && ld_mp < 5) || (ld_sel == 2 && ld_mp < 4)) { strcpy(ld_msg, "Not enough MP!"); return 1; }
            ld_act = ld_sel; ld_state = 1; ld_t = 40; ld_def = 0;
        }
    } else if (ld_state == 1) {
        if (--ld_t == 20) {
            int d;
            if (ld_act == 0) { d = 8 + rand() % 6 + ld_n; ld_mhp -= d; sprintf(ld_msg, "You hit for %d!", d); }
            if (ld_act == 1) { d = 18 + rand() % 8 + ld_n; ld_mhp -= d; ld_mp -= 5; sprintf(ld_msg, "Starfire! %d!", d); }
            if (ld_act == 2) { ld_hp += 25; if (ld_hp > 60) ld_hp = 60; ld_mp -= 4; strcpy(ld_msg, "You feel better."); }
            if (ld_act == 3) { ld_def = 1; strcpy(ld_msg, "You brace yourself."); }
            sfx(ld_act == 2 ? SFX_OK : SFX_HIT);
        }
        if (ld_t <= 0) {
            if (ld_mhp <= 0) {
                ld_state = 3; ld_t = 80; ld_score += 100 * (ld_n + 1); ld_fights++;
                if (ld_n < 8) ld_n++;
                ld_mp += 4; if (ld_mp > 20) ld_mp = 20;
                ld_hp += 10; if (ld_hp > 60) ld_hp = 60;
                strcpy(ld_msg, ld_fights >= 3 ? "Victory! The shrine is open." : "Victory!");
            } else { ld_state = 2; ld_t = 40; }
        }
    } else if (ld_state == 2) {
        if (--ld_t == 20) {
            int d = 5 + ld_n * 2 + rand() % 5;
            if (ld_def) d /= 2;
            ld_hp -= d; ld_hurt_t = 20; sprintf(ld_msg, "It hits for %d!", d);
            sfx(SFX_HIT);
        }
        if (ld_t <= 0) { if (ld_hp <= 0) { ld_hp = 0; return 0; } ld_state = 0; }
    } else if (--ld_t <= 0) { ld_mode = LDM_MAP; }
    return 1;
}

// ---- the map, from above: grass tiles, tree cover, the lane you walk and the shrine at the far end
static void ld_map_draw(void)
{
    // Drawn around the hero: every vertex stays near zero, which the DS vertex format wants, and the map scrolls past.
    ld_cam(0, 0, 12.0f);
    begin2d();
    Q(-7.2f, -5.4f, 7.2f, 5.4f, 0, 8, 22, 14);
    for (int y = (int)ld_py - 6; y <= (int)ld_py + 6; y++)
        for (int x = (int)ld_px - 8; x <= (int)ld_px + 8; x++) {
            if (x < 0 || y < 0 || x >= LDM_W || y >= LDM_H) continue;
            float fx = x - ld_px, fy = y - ld_py;
            int t = ld_map[x][y];
            if (t == LDM_TREE) {
                Q(fx, fy, fx + 1, fy + 1, 0.02f, 14, 40, 20);
                Q(fx + 0.1f, fy + 0.1f, fx + 0.9f, fy + 0.9f, 0.06f, 26, 86, 42);
                Q(fx + 0.3f, fy + 0.3f, fx + 0.7f, fy + 0.7f, 0.07f, 44, 124, 58);
                Q(fx + 0.42f, fy - 0.02f, fx + 0.58f, fy + 0.2f, 0.05f, 72, 50, 30);
            } else if (t == LDM_PATH) {
                Q(fx, fy, fx + 1, fy + 1, 0.01f, 96, 78, 52);
                Q(fx + 0.07f, fy + 0.07f, fx + 0.93f, fy + 0.93f, 0.015f, 110, 92, 62);
            } else if (t == LDM_SHRINE) {
                Q(fx, fy, fx + 1, fy + 1, 0.01f, 96, 78, 52);
                int open = ld_fights >= 3;
                Q(fx + 0.06f, fy + 0.06f, fx + 0.94f, fy + 0.94f, 0.03f, open ? 210 : 70, open ? 190 : 70, open ? 120 : 100);
                Q(fx + 0.28f, fy + 0.28f, fx + 0.72f, fy + 0.72f, 0.05f, open ? 255 : 120, open ? 240 : 120, open ? 180 : 150);
                if (open && (frame & 16)) Q(fx + 0.16f, fy + 0.16f, fx + 0.84f, fy + 0.84f, 0.06f, 255, 250, 210);
            } else {
                int alt = (x + y) & 1;
                Q(fx, fy, fx + 1, fy + 1, 0, alt ? 30 : 34, alt ? 74 : 82, alt ? 40 : 46);
            }
        }
    float px = 0, py = 0, bob = sinf(frame * 0.2f) * 0.02f;
    Q(px - 0.32f, py + 0.05f + bob, px + 0.32f, py + 0.75f + bob, 0.2f, 48, 96, 220);
    Q(px - 0.32f + ld_face * 0.4f, py + 0.45f + bob, px - 0.32f + ld_face * 0.4f + 0.1f, py + 0.6f + bob, 0.21f, 236, 210, 180);
    Q(px - 0.22f, py + 0.75f + bob, px + 0.22f, py + 1.15f + bob, 0.21f, 236, 200, 170);
    Q(px - 0.26f, py + 1.1f + bob, px + 0.26f, py + 1.28f + bob, 0.22f, 170, 60, 60);
    glEnd();
    glFlush(0);
}

// ---- the battle, drawn on the same overhead field: hero left, nightmare right
static void ld_battle_draw(void)
{
    cam2d(0, 12.0f);
    begin2d();
    Q(-10.0f, -5.4f, 10.0f, 5.4f, 0, 12, 8, 28);
    Q(-10.0f, -5.4f, 10.0f, -1.1f, 0.01f, 26, 22, 46);
    for (int i = 0; i < 10; i++) Q(-8.6f + i * 1.9f, -1.2f, -8.2f + i * 1.9f, -1.1f, 0.02f, 64, 56, 96);
    float hx = -3.4f, hy = -0.7f;
    if (ld_state == 1 && ld_act < 2) hx += sinf((40 - ld_t) / 40.0f * 3.14f) * 1.8f;
    int hf = ld_hurt_t > 0 && (frame & 2);
    if (ld_hurt_t > 0) ld_hurt_t--;
    Q(hx - 0.45f, hy, hx + 0.45f, hy + 1.2f, 0.1f, hf ? 255 : 50, hf ? 255 : 90, hf ? 255 : 200);   // tunic
    Q(hx - 0.3f, hy + 1.2f, hx + 0.3f, hy + 1.8f, 0.11f, 236, 200, 170);                              // face
    Q(hx - 0.34f, hy + 1.7f, hx + 0.34f, hy + 1.94f, 0.12f, 150, 100, 40);                             // cap
    Q(hx + 0.5f, hy + 0.55f, hx + 1.55f, hy + 0.72f, 0.12f, 220, 224, 240);                           // sword
    if (ld_def) Q(hx - 0.95f, hy + 0.15f, hx - 0.55f, hy + 1.1f, 0.13f, 255, 230, 80);                // shield up
    if (ld_state != 3 || (frame & 4)) {
        int k = ld_n % 6;
        float mx = 3.2f, bob = sinf(frame * 0.09f) * 0.08f;
        if (ld_state == 2) mx -= sinf((40 - ld_t) / 40.0f * 3.14f) * 2.0f;
        int mf = ld_state == 1 && ld_t < 20 && ld_act < 2 && (frame & 2);
        static const u8 MC[6][3] = { { 70, 220, 110 }, { 110, 70, 160 }, { 150, 150, 160 }, { 200, 210, 240 }, { 60, 130, 230 }, { 180, 40, 90 } };
        int r = mf ? 255 : MC[k][0], g = mf ? 255 : MC[k][1], b = mf ? 255 : MC[k][2];
        float base = -1.0f;
        Q(mx - 1.0f, base, mx + 1.0f, base + 0.18f, 0.04f, 16, 12, 30);                               // shadow
        if (k == 0) {                                                     // slime king: a squat blob with a crown
            Q(mx - 1.0f, base + 0.1f, mx + 1.0f, base + 1.5f + bob, 0.08f, r, g, b);
            Q(mx - 0.55f, base + 1.5f + bob, mx + 0.55f, base + 1.95f + bob, 0.09f, 250, 210, 60);
        } else if (k == 1) {                                              // bat swarm
            for (int i = 0; i < 4; i++) {
                float bx = mx + sinf(frame * 0.12f + i * 1.6f) * 1.1f, by = base + 1.3f + cosf(frame * 0.15f + i) * 0.6f;
                Q(bx - 0.55f, by, bx + 0.55f, by + 0.1f, 0.09f, r, g, b);
                Q(bx - 0.16f, by - 0.12f, bx + 0.16f, by + 0.26f, 0.1f, r / 2, g / 2, b / 2);
            }
        } else if (k == 2) {                                              // stone golem
            Q(mx - 0.85f, base + 0.1f, mx + 0.85f, base + 2.0f + bob, 0.08f, r, g, b);
            Q(mx - 0.5f, base + 2.0f + bob, mx + 0.5f, base + 2.7f + bob, 0.09f, r - 20, g - 20, b - 20);
            Q(mx - 1.5f, base + 0.9f, mx - 0.85f, base + 1.8f, 0.09f, r, g, b);
            Q(mx + 0.85f, base + 0.9f, mx + 1.5f, base + 1.8f, 0.09f, r, g, b);
        } else if (k == 3) {                                              // mirror knight
            Q(mx - 0.4f, base + 0.1f, mx + 0.4f, base + 1.7f + bob, 0.08f, r, g, b);
            Q(mx - 0.28f, base + 1.7f + bob, mx + 0.28f, base + 2.3f + bob, 0.09f, r, g, b);
            Q(mx - 1.45f, base + 1.0f, mx - 0.45f, base + 1.15f, 0.09f, 255, 255, 255);
        } else if (k == 4) {                                              // storm wyrm
            for (int i = 0; i < 6; i++) {
                float bx = mx + i * 0.34f - 0.9f, by = base + 1.0f + sinf(frame * 0.12f + i * 0.8f) * 0.5f + bob;
                Q(bx - 0.3f, by, bx + 0.3f, by + 0.5f, 0.08f + i * 0.003f, r, g - i * 10, b);
            }
        } else {                                                          // dream eater
            Q(mx - 1.05f, base + 0.4f + bob, mx + 1.05f, base + 2.4f + bob, 0.08f, r, g, b);
            Q(mx - 0.75f, base + 0.8f + bob, mx + 0.75f, base + 1.15f + bob, 0.09f, 20, 0, 10);
            Q(mx - 0.55f, base + 1.7f + bob, mx - 0.25f, base + 2.0f + bob, 0.1f, 255, 240, 80);
            Q(mx + 0.25f, base + 1.7f + bob, mx + 0.55f, base + 2.0f + bob, 0.1f, 255, 240, 80);
        }
    }
    glEnd();
    glFlush(0);
}

// ---- the wake-up: daylight, the field, the hero standing
static void ld_wake_draw(void)
{
    cam2d(0, 12.0f);
    begin2d();
    Q(-7.2f, -5.4f, 7.2f, 5.4f, 0, 150, 198, 240);
    Q(-7.2f, -5.4f, 7.2f, -0.8f, 0.01f, 108, 178, 96);
    Q(-2.4f, -0.8f, 2.4f, 0.6f, 0.02f, 78, 148, 72);
    float s = sinf(frame * 0.05f) * 0.1f;
    Q(-0.45f, -0.6f, 0.45f, 0.6f + s, 0.1f, 48, 96, 220);
    Q(-0.3f, 0.6f + s, 0.3f, 1.2f + s, 0.11f, 236, 200, 170);
    Q(-0.34f, 1.1f + s, 0.34f, 1.34f + s, 0.12f, 150, 100, 40);
    Q(-1.8f, 2.2f, -1.4f, 2.6f, 0.05f, 255, 248, 210);                    // the sun
    Q(-1.4f, 2.6f, -0.4f, 2.9f, 0.05f, 255, 244, 170);
    glEnd();
    glFlush(0);
}

static void dream_draw(int attract)
{
    glClearColor(4, 8, 12, 31);
    if (attract) { ld_battle_draw(); return; }     // the cabinet's attract screen keeps showing a fight
    if (ld_mode == LDM_WAKE) { ld_wake_draw(); return; }
    if (ld_mode == LDM_BATTLE) { ld_battle_draw(); return; }
    ld_map_draw();
}

static void dream_hud(void)
{
    if (ld_mode == LDM_MAP) {
        printf("\x1b[1;1HHP %2d/60  MP %2d/20   ", ld_hp, ld_mp);
        printf("\x1b[2;1HNIGHTMARES %d/3   SHRINE %s   ", ld_fights, ld_fights >= 3 ? "OPEN  " : "SEALED");
        printf("\x1b[3;1H%-31s", "");                                    // no leftover foe line from a battle
        printf("\x1b[17;1H%-31s\x1b[18;1H%-31s\x1b[19;1H%-31s\x1b[20;1H%-31s", "", "", "", "");
        printf("\x1b[22;1H%-31s", ld_msg[0] ? ld_msg : "D-PAD WALK. FIND THE SHRINE.");
    } else if (ld_mode == LDM_WAKE) {
        printf("\x1b[1;1H HP %2d/60  MP %2d/20   ", ld_hp, ld_mp);
        printf("\x1b[17;1H%-31s\x1b[18;1H%-31s\x1b[19;1H%-31s\x1b[20;1H%-31s", "", "", "", "");
        printf("\x1b[10;10HYOU WAKE UP.        ");
        printf("\x1b[12;8HTHE NIGHT LETS GO.   ");
    } else {
        printf("\x1b[1;1HHP %2d/60  MP %2d/20   ", ld_hp, ld_mp);
        printf("\x1b[3;1H%-14s HP %3d  ", LD_MON[ld_n % 6], ld_mhp > 0 ? ld_mhp : 0);
        for (int i = 0; i < 4; i++) printf("\x1b[%d;2H%c%-13s", 17 + i, (ld_state == 0 && i == ld_sel) ? '>' : ' ', LD_CMD[i]);
        printf("\x1b[22;1H%-31s", ld_msg);
    }
}
// ================================================================ Cruisin' the Planet (3D road racer)
// The car table is the Getaway driver game's own (ds/kit/nrphys.js, the sedan entry): 5 gears, 165 km/h, accel 24,
// brake 10, grip 0.91, 30 degrees of steering, a handbrake that lets the tail step out.
// Steering is a sideways speed (5 m/s at a crawl, 9 m/s at top speed) with the road's own sideways rate added, so a bend
// is a small correction; with the D-pad released the car returns to its lane. A hard hit on a car or the guard rail
// wrecks it: spin, roll, hop, sparks and dust, camera shake, body damage, then a stalled engine back on the road.
// A 3 second countdown, seven rivals racing the same road, checkpoints that pay time, gears, a speedometer, a place,
// kerbs, guard rails and its own scenery for each of the three stages.
typedef struct { float d, x, v; } Car;
static Car tc[7];
static float cr_d, cr_x, cr_v, cr_time, cr_next, cr_slip, cr_yaw;
static float cr_steer, cr_lat, cr_roll, cr_pitch, cr_lift, cr_shake;
static float cr_spin, cr_rollv, cr_vy, cr_wreck_t;
static int cr_wreck, cr_stall, cr_inv, cr_dmg, cr_edge, cr_dust;
static int cr_stage, cr_gear, cr_count, cr_cp, cr_place, cr_msg_t;
static char cr_msg[28];
/* Gentler than the old road: half the sideways wander, so a 165 km/h bend is readable. */
static float curve(float d) { return 6.0f * sinf(d * 0.010f) + 2.5f * sinf(d * 0.024f); }
/* metres the road centre moves sideways in one frame of travel at d: the car must move this much to hold its lane */
static float curve_rate(float d, float step) { return (curve(d + 2.0f) - curve(d)) * 0.5f * step * 60.0f; }

#define CR_GEARS 5
#define CR_KMH   165.0f                    // top speed
#define CR_ACCEL 24.0f
#define CR_BRAKE 10.0f
#define CR_GRIP  0.91f
#define CR_STEER 30.0f
#define CR_VTOP  (CR_KMH / 220.0f)         // cr_v: speed / 220 km/h
#define CR_LAT_MIN 5.0f                    // full lock: sideways metres a second at a crawl
#define CR_LAT_MAX 9.0f                    // full lock at top speed (the road asks for about 5.5 m/s)
#define CR_TARMAC 4.5f                     // edge of the asphalt
#define CR_EDGE   5.35f                    // the guard rail

static void cr_say(const char *s, int t) { strncpy(cr_msg, s, 27); cr_msg[27] = 0; cr_msg_t = t; }

/* crash spray: kind 0 dust, 1 sparks, 2 smoke. Positions are in the player car's own frame (cbox metres). */
typedef struct { float x, y, z, vx, vy, vz, life, size; int kind; } CrFx;
static CrFx cfx[26];
static void cr_spray(float x, float y, float z, int n, int kind, float spd)
{
    for (int i = 0; i < 26 && n > 0; i++) if (cfx[i].life <= 0) {
        CrFx *f = &cfx[i];
        f->x = x + (rand() % 100 - 50) * 0.01f;
        f->y = y + (rand() % 50) * 0.01f;
        f->z = z + (rand() % 100 - 50) * 0.01f;
        f->vx = (rand() % 100 - 50) * 0.01f * spd;
        f->vy = (0.25f + (rand() % 60) * 0.01f) * spd * (kind == 2 ? 1.2f : 1.0f);
        f->vz = (rand() % 100 - 50) * 0.01f * spd;
        f->life = kind == 1 ? 0.22f + (rand() % 10) * 0.02f : 0.5f + (rand() % 20) * 0.02f;
        f->size = kind == 1 ? 0.09f : kind == 2 ? 0.45f : 0.30f + (rand() % 12) * 0.02f;
        f->kind = kind;
        n--;
    }
}
static void cr_fx_step(void)
{
    for (int i = 0; i < 26; i++) if (cfx[i].life > 0) {
        CrFx *f = &cfx[i];
        f->life -= 1 / 60.0f;
        f->vy -= (f->kind == 1 ? 9.0f : f->kind == 2 ? -0.7f : 1.2f) / 60.0f;
        f->x += f->vx / 60.0f; f->y += f->vy / 60.0f; f->z += f->vz / 60.0f;
        if (f->y < 0) f->y = 0;
    }
}

static void cruise_init(void)
{
    cr_d = 0; cr_x = 0; cr_v = 0; cr_time = 45; cr_next = 1200; cr_stage = 0;
    cr_slip = 0; cr_yaw = 0; cr_gear = 1; cr_count = 180; cr_cp = 0; cr_place = 8; cr_msg_t = 0; cr_msg[0] = 0;
    cr_steer = cr_lat = cr_roll = cr_pitch = cr_lift = cr_shake = 0;
    cr_spin = cr_rollv = cr_vy = cr_wreck_t = 0;
    cr_wreck = cr_stall = cr_inv = cr_dmg = cr_edge = cr_dust = 0;
    memset(cfx, 0, sizeof cfx);
    for (int i = 0; i < 7; i++) tc[i] = (Car){ 30 + i * 26, (i & 1) ? 1.9f : -1.9f, 0.26f + (i % 4) * 0.05f };
}
static void cruise_cont(void)
{
    cr_time = 30; cr_wreck = cr_stall = 0; cr_inv = 60;
    cr_x = curve(cr_d); cr_lat = cr_steer = cr_yaw = cr_roll = cr_pitch = cr_lift = cr_spin = cr_rollv = cr_vy = 0;
}
static int cruise_score(void) { return (int)cr_d; }

/* Something solid was hit: spin, roll, a hop, and the engine dead afterwards. impact = closing speed (m/s). */
static void cr_crash(float impact, int head)
{
    if (cr_wreck || cr_inv > 0) return;
    cr_wreck = (int)(66.0f + impact * 3.0f); if (cr_wreck > 132) cr_wreck = 132;
    cr_wreck_t = 0;
    cr_spin = (impact > 14.0f ? 300.0f : 190.0f) * ((rand() & 1) ? 1.0f : -1.0f);
    cr_rollv = ((rand() & 1) ? 1.0f : -1.0f) * (150.0f + impact * 6.0f);
    cr_lat = ((rand() & 1) ? 1.0f : -1.0f) * (1.6f + impact * 0.06f);
    cr_v *= head ? 0.12f : 0.40f;
    cr_vy = 1.0f + impact * 0.03f; cr_lift = 0.02f;
    cr_shake = 1.0f;
    if (cr_dmg < 3) cr_dmg++;
    cr_spray(0, 0.35f, -3.2f, impact > 14.0f ? 12 : 8, 0, 1.0f);
    cr_spray(0, 0.55f, -2.4f, impact > 14.0f ? 8 : 5, 1, 1.4f);
    cr_say(impact > 17.0f ? "TOTALED!" : "WRECKED!", 120);
}

static int cruise_tick(u32 kd, u32 kh)
{
    (void)kd;
    if (cr_msg_t > 0) cr_msg_t--;
    if (cr_count > 0) {                                    // 3 - 2 - 1 - GO
        cr_count--;
        if (cr_count == 120) cr_say("2", 40); else if (cr_count == 60) cr_say("1", 40); else if (cr_count == 0) cr_say("GO!", 60);
        return cr_time > 0;
    }
    int hb = (kh & KEY_L) != 0;                            // L: handbrake
    float steer_in = 0; if (kh & KEY_LEFT) steer_in = -1; else if (kh & KEY_RIGHT) steer_in = 1;
    cr_steer += (steer_in - cr_steer) * (hb ? 0.28f : 0.38f);   // about four frames lock to lock
    cr_time -= 1 / 60.0f;
    cr_shake *= 0.90f;
    cr_fx_step();
    if (cr_dmg >= 2 && (frame % 14) == 0 && !cr_wreck) cr_spray(0.35f, 0.95f, -2.3f, 1, 2, 0.45f);

    if (cr_wreck > 0) {                     /* the car spins, rolls, hops and slides to a stop where it hit */
        cr_wreck--; cr_wreck_t += 1 / 60.0f;
        cr_d += cr_v * 1.02f;
        cr_x += cr_lat / 60.0f;
        cr_v *= 0.986f; cr_lat *= 0.986f;
        cr_yaw += cr_spin / 60.0f; cr_spin *= 0.988f;
        cr_roll += cr_rollv / 60.0f; cr_rollv *= 0.988f;
        cr_vy -= 26.0f / 60.0f; cr_lift += cr_vy / 60.0f;
        if (cr_lift < 0) { cr_lift = 0; cr_vy = -cr_vy * 0.3f; if (fabsf(cr_vy) < 0.6f) cr_vy = 0; }
        cr_pitch = 9.0f * sinf(cr_wreck_t * 9.0f);
        if (cr_dust-- <= 0) { cr_spray(0, 0.25f, -3.4f, 1, 0, 0.7f); cr_dust = 5; }
        {   float c = curve(cr_d); if (cr_x - c > CR_EDGE) cr_x = c + CR_EDGE; if (cr_x - c < -CR_EDGE) cr_x = c - CR_EDGE; }
        if (cr_wreck == 0) {                /* back on the road, engine dead for a moment, then drive off */
            cr_x = curve(cr_d); cr_lat = cr_steer = 0; cr_roll = cr_pitch = cr_lift = 0; cr_vy = 0;
            cr_spin = cr_rollv = 0; cr_yaw = 0; cr_v *= 0.25f; cr_stall = 48; cr_inv = 100;
            cr_spray(0, 0.3f, -3.2f, 6, 0, 0.8f);
            cr_say("HOLD A TO GO", 120);
        }
    } else if (cr_stall > 0) {              /* stalled after a wreck: hold A and it catches again sooner */
        cr_stall--; if (kh & KEY_A) cr_stall -= 3; if (cr_stall < 0) cr_stall = 0;
        cr_v *= 0.994f; cr_d += cr_v * 1.02f;
        cr_x += cr_lat / 60.0f; cr_lat *= 0.90f;
        cr_roll *= 0.90f; cr_pitch *= 0.90f; cr_yaw *= 0.94f;
        if (cr_stall == 0) cr_say("GO!", 40);
    } else {
        if (cr_inv > 0) cr_inv--;
        float off = cr_x - curve(cr_d), aoff = fabsf(off);
        int offroad = aoff > CR_TARMAC;
        float grip = CR_GRIP - (hb ? 0.45f : 0.0f) - (offroad ? 0.30f : 0.0f); if (grip < 0.30f) grip = 0.30f;
        float gear_scale = 1.0f - 0.28f * (cr_gear - 1) / CR_GEARS;
        if (kh & KEY_A) cr_v += (CR_ACCEL / 220.0f) * 0.075f * gear_scale;
        else if (kh & KEY_B) cr_v -= (CR_BRAKE / 220.0f) * 0.10f;
        else cr_v -= 0.0022f;
        if (hb) cr_v -= 0.010f;
        float top = CR_VTOP * (offroad ? 0.60f : 1.0f);
        if (cr_v > top) cr_v -= (cr_v - top) * 0.12f;           // over the limit: bleed off, never snap
        if (cr_v < 0) cr_v = 0;
        /* ---- lateral: a real sideways speed, so a bend is a nudge and not a fight ------------------------------
         * The old code moved the car 0.09 m a frame at top speed while the road itself swings up to 0.15 m a frame.
         * Full lock now gives 6 m/s at a crawl and 14 m/s at speed, and the road's own sideways rate is added to the
         * command, so holding a lane through a bend needs a small correction instead of perfect timing. With no
         * steering input a gentle lane assist pulls the car back to the middle. */
        float sc = cr_v / CR_VTOP; if (sc > 1.0f) sc = 1.0f;
        float lat_max = (CR_LAT_MIN + (CR_LAT_MAX - CR_LAT_MIN) * sc) * grip * (hb ? 1.3f : 1.0f);
        float step = cr_v * 1.02f;
        float lat_want = curve_rate(cr_d, step) + cr_steer * lat_max;
        if (fabsf(steer_in) < 0.01f) {                    // hands off: the car comes back to the lane quickly
            float pull = -off * 3.2f; if (pull > 5.0f) pull = 5.0f; if (pull < -5.0f) pull = -5.0f;
            lat_want += pull;
        }
        cr_lat += (lat_want - cr_lat) * (0.35f * (0.4f + 0.6f * grip));
        cr_slip += (cr_steer * 0.6f - cr_slip) * (hb ? 0.16f : 0.10f) * (0.2f + cr_v);
        cr_slip *= 0.94f;
        cr_x += cr_lat / 60.0f;
        float yaw_t = -(cr_steer * (10.0f + 16.0f * sc) + cr_slip * 20.0f) * grip * (hb ? 1.7f : 1.0f);
        cr_yaw += (yaw_t - cr_yaw) * 0.22f;
        if (offroad) cr_v *= 0.985f;
        if (aoff > 4.2f) cr_shake = fmaxf(cr_shake, 0.22f);     // rattle over the rumble strip
        /* ---- guard rail: a hard sideways hit wrecks, a shallow one scrapes and throws sparks ---- */
        if (fabsf(cr_x - curve(cr_d)) > CR_EDGE) {
            float sgn = (cr_x - curve(cr_d)) > 0 ? 1.0f : -1.0f;
            cr_x = curve(cr_d) + sgn * CR_EDGE;
            if (cr_lat * sgn > 5.0f) {
                cr_crash(fabsf(cr_lat) * 1.6f, 0);
                if (cr_wreck) cr_say("OFF THE TRACK!", 120);
            } else {
                if (cr_lat * sgn > 0) cr_lat = -cr_lat * 0.35f;
                cr_v *= 0.985f; cr_shake = fmaxf(cr_shake, 0.55f);
                if (cr_edge % 14 == 0) cr_spray(-sgn * 0.9f, 0.55f, -2.2f, 2, 1, 1.0f);
                cr_edge++;
                if (cr_edge == 1 || cr_edge % 90 == 0) cr_say("OFF THE TRACK!", 60);
            }
        } else cr_edge = 0;
        cr_d += step;
        cr_gear = 1 + (int)(cr_v / CR_VTOP * CR_GEARS); if (cr_gear < 1) cr_gear = 1; if (cr_gear > CR_GEARS) cr_gear = CR_GEARS;
    }
    if (cr_d >= cr_next) {
        cr_time += 20; cr_next += 1200; cr_stage++; cr_cp++;
        cr_say(cr_cp % 3 == 0 ? "STAGE CLEAR  +20S" : "CHECKPOINT  +20S", 90);
    }
    int ahead = 0;
    float pspd = cr_v * 1.02f * 60.0f;                      // the player's speed, m/s
    for (int i = 0; i < 7; i++) {
        Car *c = &tc[i];
        c->d += c->v;
        if (c->d < cr_d - 12) { c->d = cr_d + 110 + rand() % 90; c->x = (rand() % 5 - 2) * 1.2f; c->v = 0.26f + (rand() % 24) * 0.01f; }
        if (c->d > cr_d) ahead++;
        if (cr_wreck || cr_stall > 0 || cr_inv > 0) continue;
        if (fabsf(c->d - cr_d) < 2.6f && fabsf(curve(c->d) + c->x - cr_x) < 1.6f) {
            float rel = pspd - c->v * 60.0f;                // closing speed, m/s
            if (rel > 14.0f) {                              // rammed a slower car: both are thrown
                cr_crash(rel, 1);
                c->d += 4; c->x += ((c->x >= 0) ? 1.5f : -1.5f);
                if (cr_wreck) cr_say(rel > 24.0f ? "TOTALED!" : "WRECKED!", 120);
            } else {
                cr_v *= 0.55f; c->d += 3; c->x += 1.2f;
                cr_lat += (c->x > 0 ? -1.2f : 1.2f);
                cr_shake = fmaxf(cr_shake, 0.5f);
                cr_spray(0.5f, 0.55f, -2.4f, 4, 1, 1.1f);
                cr_say("BUMP!", 40);
            }
        }
    }
    cr_place = 1 + ahead;
    return cr_time > 0;
}
#define CS 0.3f
static void cbox(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) { box(x0 * CS, y0 * CS, z0 * CS, x1 * CS, y1 * CS, z1 * CS, r, g, b); }

/* one car: wedge nose, body, cabin, glass, lights, wheels and a shadow. yaw is degrees round the car's own axis.
 * Every piece goes through cbox(), which scales all three axes by CS, so the car keeps its real shape (4.5 m long,
 * 1.7 m wide, 1.4 m tall). The old code scaled x and z by CS and left y in metres, so every car was 3.3 times too
 * tall for its length and read as a standing box. */
static void car_draw(float x, float z, float yaw, float roll, float pitch, float lift, int r, int g, int b, int player)
{
    glPushMatrix();
    glTranslatef(x * CS * SC, 0, z * CS * SC);
    cbox(-0.95f, 0.01f, -2.25f, 0.95f, 0.03f, 2.25f, 22, 22, 26);                    // shadow stays on the road
    glTranslatef(0, lift * CS * SC, 0);
    glRotateY(yaw);
    glRotateZ(roll);                      // roll: lean, and the tumble in a wreck
    glRotateX(pitch);                     // pitch: nose up or down
    cbox(-0.86f, 0.28f, -2.25f, 0.86f, 0.82f, 2.10f, r, g, b);                         // lower body
    cbox(-0.80f, 0.20f, -2.18f, 0.80f, 0.52f, -1.70f, r * 9 / 10, g * 9 / 10, b * 9 / 10);   // wedge nose
    cbox(-0.72f, 0.82f, -1.30f, 0.72f, 1.32f, 0.35f, r * 3 / 4, g * 3 / 4, b * 3 / 4); // cabin
    cbox(-0.66f, 0.98f, -1.26f, 0.66f, 1.26f, -1.06f, 120, 160, 200);                 // windscreen
    cbox(-0.66f, 0.98f, 0.26f, 0.66f, 1.26f, 0.40f, 110, 150, 190);                   // rear glass
    cbox(-0.76f, 0.98f, -1.06f, -0.66f, 1.26f, 0.30f, 92, 132, 172);                  // side glass
    cbox(0.66f, 0.98f, -1.06f, 0.76f, 1.26f, 0.30f, 92, 132, 172);
    cbox(-0.74f, 0.50f, -2.26f, -0.34f, 0.66f, -2.18f, 255, 240, 190);                // headlights
    cbox(0.34f, 0.50f, -2.26f, 0.74f, 0.66f, -2.18f, 255, 240, 190);
    cbox(-0.76f, 0.52f, 2.04f, -0.34f, 0.70f, 2.12f, 226, 34, 34);                    // tail lights
    cbox(0.34f, 0.52f, 2.04f, 0.74f, 0.70f, 2.12f, 226, 34, 34);
    if (player) cbox(-0.50f, 1.32f, 1.55f, 0.50f, 1.52f, 2.05f, r * 7 / 8, g * 7 / 8, b * 7 / 8);   // rear wing
    if (player && cr_dmg >= 2) {                                                       // the bonnet crumples and darkens
        cbox(-0.66f, 0.62f, -2.05f, 0.66f, 0.88f, -1.30f, r * 6 / 10, g * 6 / 10, b * 6 / 10);
        cbox(-0.30f, 0.82f, -1.98f, 0.30f, 0.95f, -1.46f, 46, 44, 46);
    }
    if (player && cr_dmg >= 3) cbox(-0.42f, 1.30f, 0.90f, 0.42f, 1.47f, 1.45f, 40, 40, 44);   // crushed roof
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) {
        float wx = sx * 0.88f, wz = sz * 1.45f;
        cbox(wx - 0.12f, 0.0f, wz - 0.36f, wx + 0.12f, 0.62f, wz + 0.36f, 18, 18, 21);   // tyre
        cbox(wx - 0.08f, 0.18f, wz - 0.37f, wx + 0.08f, 0.46f, wz + 0.37f, 120, 122, 130);   // rim
    }
    glPopMatrix(1);
}

/* crash spray, drawn in the player car's frame so it stays on the car while the road moves */
static void cr_fx_draw(void)
{
    for (int i = 0; i < 26; i++) {
        CrFx *f = &cfx[i];
        if (f->life <= 0) continue;
        float s = f->size * (f->kind == 1 ? 1.0f : 0.6f + f->life);
        if (f->kind == 1) cbox(f->x - s, f->y - s, f->z - s, f->x + s, f->y + s, f->z + s, 255, 214, 90);
        else if (f->kind == 2) cbox(f->x - s, f->y - s * 0.5f, f->z - s, f->x + s, f->y + s * 0.5f, f->z + s, 52, 52, 56);
        else cbox(f->x - s, f->y - s * 0.5f, f->z - s, f->x + s, f->y + s * 0.5f, f->z + s, 158, 152, 140);
    }
}

static void cruise_draw(int attract)
{
    static const u8 SKY[3][3] = { { 14, 20, 31 }, { 31, 18, 10 }, { 4, 4, 12 } };
    static const u8 GR[3][3] = { { 60, 150, 60 }, { 200, 170, 110 }, { 230, 236, 244 } };
    int st = cr_stage % 3;
    if (attract) { cr_d += 0.6f; cr_x = curve(cr_d); }
    glClearColor(SKY[st][0], SKY[st][1], SKY[st][2], 31);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float ahead = curve(cr_d + 25) - cr_x;
    float shx = sinf(frame * 2.1f) * 0.55f * cr_shake, shy = sinf(frame * 3.3f) * 0.35f * cr_shake;   // crash shake
    gluLookAt(shx * CS * SC, (2.4f + shy) * CS * SC, 5.5f * CS * SC, ahead * 0.5f * CS * SC, (0.8f + shy * 0.5f) * CS * SC, -20 * CS * SC, 0, 1, 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBindTexture(0, 0);
    // sun or moon low on the horizon, and a far skyline so the world does not stop at the grass
    if (st == 2) cbox(-90, 26, -260, -74, 42, -244, 226, 232, 244);
    else cbox(-90, 22, -260, -70, 42, -240, 255, st == 1 ? 190 : 236, st == 1 ? 120 : 190);
    for (int i = 0; i < 10; i++) {
        float bx = -120 + i * 26, bh = 10 + ((i * 37) % 17), bz = -250 - (i & 1) * 18;
        if (st == 0) cbox(bx, 0, bz, bx + 22, bh, bz + 10, 44, 92, 60);
        else if (st == 1) cbox(bx, 0, bz, bx + 26, bh * 0.7f, bz + 12, 150, 118, 80);
        else cbox(bx, 0, bz, bx + 18, bh * 1.5f, bz + 10, 26, 28, 44);
    }
    float base = floorf(cr_d / 3) * 3;
    glBegin(GL_QUADS);
    for (int i = 33; i >= -1; i--) {
        float d0 = base + i * 3, d1 = d0 + 3, z0 = -(d0 - cr_d) * CS, z1 = -(d1 - cr_d) * CS;
        float a0 = (curve(d0) - cr_x) * CS, a1 = (curve(d1) - cr_x) * CS;
        int alt = ((int)(d0 / 3)) & 1;
        C(GR[st][0] - alt * 14, GR[st][1] - alt * 14, GR[st][2] - alt * 14);
        V(a0 - 30 * CS, -0.02f, z0); V(a0 + 30 * CS, -0.02f, z0); V(a1 + 30 * CS, -0.02f, z1); V(a1 - 30 * CS, -0.02f, z1);
        C(64 + alt * 10, 66 + alt * 10, 72 + alt * 10);                       // asphalt with a faint tone change
        V(a0 - 4.5f * CS, 0, z0); V(a0 + 4.5f * CS, 0, z0); V(a1 + 4.5f * CS, 0, z1); V(a1 - 4.5f * CS, 0, z1);
        C(alt ? 226 : 196, alt ? 226 : 36, alt ? 226 : 34);                   // rumble strips
        V(a0 - 4.95f * CS, 0.01f, z0); V(a0 - 4.5f * CS, 0.01f, z0); V(a1 - 4.5f * CS, 0.01f, z1); V(a1 - 4.95f * CS, 0.01f, z1);
        V(a0 + 4.5f * CS, 0.01f, z0); V(a0 + 4.95f * CS, 0.01f, z0); V(a1 + 4.95f * CS, 0.01f, z1); V(a1 + 4.5f * CS, 0.01f, z1);
        C(240, 240, 236);                                                     // lane edge line on both sides
        V(a0 - 4.35f * CS, 0.01f, z0); V(a0 - 4.20f * CS, 0.01f, z0); V(a1 - 4.20f * CS, 0.01f, z1); V(a1 - 4.35f * CS, 0.01f, z1);
        V(a0 + 4.20f * CS, 0.01f, z0); V(a0 + 4.35f * CS, 0.01f, z0); V(a1 + 4.35f * CS, 0.01f, z1); V(a1 + 4.20f * CS, 0.01f, z1);
        if (alt) { C(240, 240, 240); V(a0 - 0.1f * CS, 0.01f, z0); V(a0 + 0.1f * CS, 0.01f, z0); V(a1 + 0.1f * CS, 0.01f, z1); V(a1 - 0.1f * CS, 0.01f, z1); }
        C(st == 2 ? 40 : 90, st == 2 ? 44 : 140, st == 2 ? 60 : 70);          // grass / sand / night verge
        V(a0 - 26 * CS, 0.005f, z0); V(a0 - 5.1f * CS, 0.005f, z0); V(a1 - 5.1f * CS, 0.005f, z1); V(a1 - 26 * CS, 0.005f, z1);
        V(a0 + 5.1f * CS, 0.005f, z0); V(a0 + 26 * CS, 0.005f, z0); V(a1 + 26 * CS, 0.005f, z1); V(a1 + 5.1f * CS, 0.005f, z1);
    }
    glEnd();
    for (int i = 0; i < 36; i += 3) {                                  // roadside scenery, dense but cheap
        float d0 = base + i * 3, z = -(d0 - cr_d), a = curve(d0) - cr_x;
        int k = ((int)(d0 / 12)) & 1;
        for (int s = -1; s <= 1; s += 2) {
            float x = a + s * (7.5f + k * 2.5f);
            if (st == 0) {
                cbox(x - 0.22f, 0, z - 0.22f, x + 0.22f, 2.2f, z + 0.22f, 96, 66, 40);
                cbox(x - 1.5f, 2.2f, z - 1.5f, x + 1.5f, 5.0f, z + 1.5f, 38, 118, 52);
                cbox(x - 0.9f, 5.0f, z - 0.9f, x + 0.9f, 5.9f, z + 0.9f, 52, 146, 64);
            } else if (st == 1) {
                if (k) { cbox(x - 0.35f, 0, z - 0.35f, x + 0.35f, 3.2f, z + 0.35f, 62, 142, 72); cbox(x - 0.9f, 1.6f, z - 0.2f, x - 0.35f, 2.0f, z + 0.2f, 62, 142, 72); cbox(x + 0.35f, 2.4f, z - 0.2f, x + 0.9f, 2.8f, z + 0.2f, 62, 142, 72); }
                else { cbox(x - 1.1f, 0, z - 0.9f, x + 1.1f, 1.1f, z + 0.9f, 168, 132, 88); cbox(x - 0.6f, 1.1f, z - 0.5f, x + 0.6f, 1.8f, z + 0.5f, 186, 150, 100); }
            } else {
                cbox(x - 1.8f, 0, z - 1.8f, x + 1.8f, 6.5f + (k ? 4 : 0), z + 1.8f, 34, 38, 58);
                for (int wy = 1; wy < 5; wy++) for (int wx = 0; wx < 3; wx++)
                    cbox(x - 1.3f + wx * 1.1f, wy * 1.2f, z - 1.85f, x - 0.9f + wx * 1.1f, wy * 1.2f + 0.6f, z - 1.82f, 255, 226, 130);
                cbox(x - 0.18f, 0, z + 1.8f, x + 0.18f, 5.0f, z + 1.95f, 70, 70, 78);
                cbox(x - 0.5f, 5.0f, z + 1.75f, x + 0.5f, 5.3f, z + 2.0f, 255, 240, 180);
            }
        }
        if (i % 6 == 0) {                                              // guard rails down the near side
            float x = a + 5.4f;
            cbox(x, 0, z - 0.1f, x + 0.2f, 1.1f, z + 0.1f, 150, 150, 160);
            cbox(a - 5.6f, 0.7f, z - 0.1f, a - 5.4f, 0.95f, z + 0.1f, 160, 160, 172);
        }
    }
    if ((int)((cr_next - cr_d) / 3) < 33 && cr_next > cr_d) {     // checkpoint arch
        float z = -(cr_next - cr_d), a = curve(cr_next) - cr_x;
        cbox(a - 5.2f, 0, z - 0.2f, a - 4.8f, 5, z + 0.2f, 240, 200, 40); cbox(a + 4.8f, 0, z - 0.2f, a + 5.2f, 5, z + 0.2f, 240, 200, 40);
        cbox(a - 5.2f, 4.2f, z - 0.2f, a + 5.2f, 5.2f, z + 0.2f, 220, 40, 40);
        cbox(a - 5.2f, 3.1f, z - 0.18f, a + 5.2f, 4.1f, z + 0.18f, 250, 250, 250);
    }
    for (int i = 0; i < 7; i++) {
        float z = -(tc[i].d - cr_d), x = curve(tc[i].d) + tc[i].x - cr_x;
        if (z > 4 || z < -100) continue;
        static const u8 TCc[4][3] = { { 70, 100, 230 }, { 240, 200, 40 }, { 230, 230, 232 }, { 90, 190, 120 } };
        car_draw(x, z, 0, 0, 0, 0, TCc[i & 3][0], TCc[i & 3][1], TCc[i & 3][2], 0);
    }
    /* The player's car used to be drawn at the camera's own mark, so its back half filled a third of the screen. It now
     * sits a chase distance down the road, clear of the near plane. */
    if (!attract) {
        car_draw(0, -3.2f, cr_yaw, cr_roll, cr_pitch, cr_lift, 220, 30, 40, 1);
        cr_fx_draw();
    }
    glFlush(0);
}
static void cruise_hud(void)
{
    static const char *ST[3] = { "GREEN HILLS ", "RED DESERT  ", "NIGHT CITY  " };
    printf("\x1b[1;1HTIME %2d  %3d KM/H  GEAR %d  POS %d/8 ", (int)cr_time, (int)(cr_v * 220), cr_gear, cr_place);
    printf("\x1b[2;1H%s DMG %d  CKPT %d ", ST[cr_stage % 3], cr_dmg, cr_cp);
#ifdef CRUISE_PROBE
    printf("\x1b[4;1HOFF %6.2f LAT %5.2f V %3d W %3d D %d ", cr_x - curve(cr_d), cr_lat, (int)(cr_v * 220), cr_wreck, cr_dmg);
#endif
    if (cr_count > 0) printf("\x1b[3;1HSTART IN %d   ", 1 + cr_count / 60);
    else if (cr_msg_t > 0) printf("\x1b[3;1H%-20s", cr_msg);
    else printf("\x1b[3;1H%-20s", "                    ");
}

// ================================================================ Dirt Road Brawler (rural Kentucky fighter)
// Title screen, fighter select and an eight-fight gauntlet, in the layout of the arcade fighters: two health
// bars in the top corners, the round clock between them, one round pip per round won, and FIGHT! / K.O. over
// the road. The challenge screen (arcade / gauntlet) is the ladder: six locals, a mirror of yourself, then
// Sheriff Bob. The coin panel on the lower screen keeps showing the move list while you fight.
#define BR_FIGHTS 8
#define BR_NLOOK 7
enum { BRB_TITLE, BRB_SELECT, BRB_FIGHT, BRB_ROUND_END, BRB_FIGHT_END, BRB_LOSE, BRB_END };
typedef struct { float x; int st, t, hp, face; } Ft;      // st: 0 idle 1 punch 2 kick 3 block 4 hit 5 down
static Ft fa, fb;
static Look br_lk[BR_NLOOK];
static int br_lk_ready, br_sel, br_state, br_fight, br_round, br_timer, br_wait;
static int br_wins[2], br_msg_t, br_dirty, br_end_t, br_cont, br_score, br_foe;
static int br_power[2], br_speed[2], br_grit[2];
static const char *BR_FN[BR_NLOOK] = { "DUSTY", "BIG HOSS", "REBECCA", "CLETUS", "MERLE", "JOLENE", "SHERIFF BOB" };
static const int BR_ST[BR_NLOOK][3] = { { 7, 7, 7 }, { 10, 4, 8 }, { 5, 10, 6 }, { 6, 7, 5 }, { 8, 5, 6 }, { 5, 9, 4 }, { 9, 6, 9 } };
static const signed char BR_LADDER[BR_FIGHTS] = { 2, 0, 1, 3, 4, 5, -1, 6 };   // -1: a mirror of your own fighter

// ---- a 5x7 block font, so the title, FIGHT! and K.O. can be drawn big in the 3D scene
static const unsigned char BRF[37][7] = {
    { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }, { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E },   // A B
    { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E }, { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E },   // C D
    { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F }, { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 },   // E F
    { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E }, { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 },   // G H
    { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E }, { 0x01, 0x01, 0x01, 0x01, 0x01, 0x11, 0x0E },   // I J
    { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 }, { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F },   // K L
    { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 }, { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 },   // M N
    { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }, { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 },   // O P
    { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D }, { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 },   // Q R
    { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E }, { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 },   // S T
    { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }, { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 },   // U V
    { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 }, { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 },   // W X
    { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F },   // Y Z
    { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E },   // 0 1
    { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F }, { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E },   // 2 3
    { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },   // 4 5
    { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },   // 6 7
    { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }, { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C },   // 8 9
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                                                  // space
};
static const unsigned char BRF_DOT[7] = { 0, 0, 0, 0, 0, 0x0C, 0x0C };
static const unsigned char BRF_BANG[7] = { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 };
static const unsigned char BRF_APOS[7] = { 0x04, 0x04, 0x08, 0, 0, 0, 0 };
static const unsigned char BRF_COMMA[7] = { 0, 0, 0, 0, 0x0C, 0x04, 0x08 };
static const unsigned char *br_glyph(char c)
{
    if (c >= 'A' && c <= 'Z') return BRF[c - 'A'];
    if (c >= '0' && c <= '9') return BRF[26 + c - '0'];
    if (c == '.') return BRF_DOT;
    if (c == '!') return BRF_BANG;
    if (c == '\'') return BRF_APOS;
    if (c == ',') return BRF_COMMA;
    return BRF[36];
}
// block text centred on cx, pixel size px, standing at y, on the plane z
static void br_text(const char *s, float cx, float y, float z, float px, int r, int g, int b)
{
    int n = (int)strlen(s); if (n <= 0) return;
    float total = n * 6 * px - px, x0 = cx - total / 2;
    for (int i = 0; i < n; i++) {
        const unsigned char *gl = br_glyph(s[i]);
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (gl[row] & (16 >> col)) {
                    float x = x0 + i * 6 * px + col * px, yy = y + (6 - row) * px;
                    box(x, yy, z, x + px, yy + px, z + 0.02f, r, g, b);
                }
    }
}
// a red drop shadow and the cream face, the same word twice
static void br_text_big(const char *s, float cx, float y, float z, float px)
{
    br_text(s, cx + px * 1.4f, y - px * 0.9f, z, px, 120, 16, 14);
    br_text(s, cx, y, z, px, 250, 226, 170);
}

static void br_pose(const Ft *f, Pose *p)
{
    memset(p, 0, sizeof *p);
    p->py = -MAT_Y - 0.05f; p->torso = 10; p->head = -6;
    p->sh[0] = 45; p->sh[1] = 40; p->el[0] = 95; p->el[1] = 100; p->roll[0] = p->roll[1] = 16;
    p->hip[0] = 14; p->hip[1] = -6; p->kn[0] = 18; p->kn[1] = 20; p->hroll[0] = p->hroll[1] = 6;
    float k = f->t;
    if (f->st == 0) p->py += sinf(frame * 0.15f) * 0.02f;
    if (f->st == 1) { float a = k < 7 ? k / 7 : 1 - (k - 7) / 11; p->sh[1] = 40 + 50 * a; p->el[1] = 100 - 96 * a; p->torso = 10 + 12 * a; p->pz = 0.15f * a; }
    if (f->st == 2) { float a = k < 13 ? k / 13 : 1 - (k - 13) / 15; p->hip[1] = -6 + 104 * a; p->kn[1] = 20 - 14 * a; p->torso = 10 - 22 * a; }
    if (f->st == 3) { p->sh[0] = p->sh[1] = 80; p->el[0] = p->el[1] = 130; p->roll[0] = p->roll[1] = 4; p->torso = 4; }
    if (f->st == 4) { p->torso = -18; p->head = -26; p->pz = -0.15f; p->sh[0] = p->sh[1] = 20; p->el[0] = p->el[1] = 30; }
    if (f->st == 5) { float a = k < 24 ? k / 24 : 1; p->body = -90 * a; p->py = -MAT_Y - 0.05f - 0.87f * a; p->sh[0] = p->sh[1] = 20 + 100 * a; p->el[0] = p->el[1] = 20; p->hip[0] = p->hip[1] = 8; p->kn[0] = p->kn[1] = 12; p->torso = 0; }
}
static Motion br_mo[2]; static int br_last[2] = { -1, -1 };
// the arcade brawler runs through the same motion layer as the matches: overshoot, limb speed limits, bounce on the KO
static void br_smooth(int i, const Ft *f, Pose *p)
{
    static const signed char CLS[6] = { MC_IDLE, MC_STRIKE, MC_KICK, MC_DODGE, MC_DODGE, MC_FALL };
    if (f->st != br_last[i]) {
        if (f->st == 4) motion_hit(&br_mo[i], 0.6f);
        else if (f->st == 5) { motion_hit(&br_mo[i], 1.0f); motion_fall(&br_mo[i], 0.2f, 1.2f); }
        br_last[i] = f->st;
    }
    Pose t = *p; motion_step(&br_mo[i], &t, CLS[f->st < 6 ? f->st : 0], p);
}
// ---- title scene: a dirt road at sunset, a barn, a windmill, a pickup and the sign
static void br_title_draw(void)
{
    glClearColor(34, 12, 4, 31);
    gluLookAt(0, 3.4f * SC, 12.5f * SC, 0, 1.7f * SC, -2.0f * SC, 0, 1, 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBindTexture(0, 0);
    box(-30, -0.2f, -18, 30, 0, 4, 96, 76, 44);                                  // the dirt
    box(-30, -0.1f, -18, -5, 0.02f, 4, 70, 112, 50); box(5, -0.1f, -18, 30, 0.02f, 4, 70, 112, 50);
    box(-30, 0, -18.2f, 30, 2.2f, -18, 58, 74, 44);                              // the far bank
    for (int i = 0; i < 8; i++) {                                                 // the sun: an eight-sided disc
        float a = i * 0.785f;
        box(cosf(a) * 1.5f - 0.75f, 4.4f + sinf(a) * 1.5f - 0.75f, -17.6f, cosf(a) * 1.5f + 0.75f, 4.4f + sinf(a) * 1.5f + 0.75f, -17.5f, 255, 186, 74);
    }
    box(-7.6f, 0, -14, -0.4f, 4.2f, -9.2f, 168, 38, 36);                          // barn
    box(-7.9f, 4.2f, -14.3f, -0.1f, 4.6f, -8.9f, 92, 26, 24);
    box(-6.2f, 0, -9.2f, -1.8f, 2.6f, -9.0f, 236, 228, 210);                      // barn door
    box(-5.9f, 2.6f, -9.15f, -2.1f, 3.1f, -9.0f, 150, 40, 36);
    box(8.4f, 0, -13, 8.9f, 7.0f, -12.5f, 150, 150, 158);                         // windmill tower
    for (int i = 0; i < 4; i++) {                                                 // its blades turn
        float a = frame * 0.02f + i * 1.571f;
        box(8.65f + cosf(a) * 0.15f, 7.0f + sinf(a) * 0.15f, -12.4f, 8.65f + cosf(a) * 1.9f + 0.12f, 7.0f + sinf(a) * 1.9f + 0.12f, -12.35f, 236, 232, 220);
    }
    for (int i = 0; i < 12; i++) {                                                // fence posts either side
        float x = -16 + i * 2.9f;
        if (x > -8 && x < 0) continue;
        box(x, 0, -6.4f, x + 0.16f, 1.25f, -6.2f, 128, 96, 58);
    }
    box(-16, 0.55f, -6.32f, -8.2f, 0.70f, -6.28f, 140, 106, 62);
    box(0.2f, 0.55f, -6.32f, 15.8f, 0.70f, -6.28f, 140, 106, 62);
    box(2.6f, 0, -4.6f, 6.6f, 1.55f, -2.4f, 176, 52, 44);                          // the pickup
    box(3.4f, 0.55f, -2.5f, 5.8f, 1.30f, -2.35f, 150, 40, 34);
    box(2.9f, 0.95f, -4.55f, 4.2f, 1.52f, -2.5f, 220, 226, 230);
    box(2.5f, -0.02f, -4.4f, 3.1f, 0.55f, -2.6f, 26, 24, 26); box(6.1f, -0.02f, -4.4f, 6.7f, 0.55f, -2.6f, 26, 24, 26);
    box(3.2f, 0.05f, -2.35f, 3.9f, 0.30f, -2.3f, 255, 230, 150);                   // headlights
    for (int i = 0; i < 3; i++) box(-10 + i * 9.0f, 0, -15.5f, -9.8f + i * 9.0f, 5.5f, -15.3f, 74, 58, 40);   // poles
}

// ---- select scene: four fighters on the road, the boss on the right
static void br_select_draw(void)
{
    glClearColor(22, 12, 8, 31);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(0, 1.75f * SC, 7.2f * SC, 0, 1.0f * SC, 0, 0, 1, 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBindTexture(0, 0);
    box(-14, -0.2f, -6, 14, 0, 3, 96, 78, 46);
    box(-14, 0, -7, 14, 3.2f, -6.6f, 70, 96, 48);
    box(-3.4f, 0, -6.6f, 3.4f, 2.4f, -6.4f, 120, 62, 40);                          // barn doors behind them
    for (int i = 0; i < 7; i++) box(-12.0f + i * 4.0f, 0, -5.2f, -11.8f + i * 4.0f, 1.2f, -5.0f, 130, 98, 58);
    lights_on();
    for (int i = 0; i < 4; i++) {
        int li = i == 3 ? 6 : i;                                                    // the fourth card is the boss
        Pose p; Ft d = { 0, 0, 0, 100, 1 };
        if (i == br_sel) d.st = 0;
        br_pose(&d, &p);
        if (i != br_sel) { p.head = sinf(frame * 0.05f + i) * 3; }
        draw_wrestler(&br_lk[li], -3.3f + i * 2.2f, 0, 0, &p, 2 + (i & 1));
        box(-3.75f + i * 2.2f, -0.01f, -0.75f, -2.85f + i * 2.2f, 0.02f, 0.75f, i == br_sel ? 30 : 60, i == br_sel ? 90 : 60, i == br_sel ? 40 : 62);
    }
    glFlush(0);
}

static int br_card(void);

// ---- fight scene: the dirt road, the barn, the windmill and a fence, two fighters facing off
static void br_fight_draw(int attract)
{
    glClearColor(24, 26, 34, 31);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float mid = attract ? 0 : (fa.x + fb.x) / 2;
    gluLookAt(mid * SC, 1.5f * SC, 5.4f * SC, mid * SC, 1.0f * SC, 0, 0, 1, 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBindTexture(0, 0);
    box(-16, 1.8f, -14, 16, 7.4f, -14.1f, 26, 34, 52);                              // the evening sky
    box(-16, 0.9f, -13.9f, 16, 1.9f, -13.8f, 226, 128, 62);                         // sunset band
    for (int i = 0; i < 8; i++) { float a = i * 0.785f;
        box(cosf(a) * 1.1f - 0.55f, 2.2f + sinf(a) * 1.1f - 0.55f, -13.7f, cosf(a) * 1.1f + 0.55f, 2.2f + sinf(a) * 1.1f + 0.55f, -13.6f, 255, 196, 96); }
    box(-10, -0.1f, -1.5f, 10, 0, 1.5f, 150, 110, 64);                              // the dirt road
    box(-10, -0.1f, -9, -1.5f, -0.02f, -1.5f, 74, 120, 52);
    box(1.5f, -0.1f, -9, 10, -0.02f, -1.5f, 74, 120, 52);
    for (int i = -4; i <= 4; i++) { box(i * 2.2f - 0.06f, 0, -1.9f, i * 2.2f + 0.06f, 0.9f, -1.8f, 110, 80, 50); }
    box(-10, 0.5f, -1.88f, 10, 0.58f, -1.82f, 120, 90, 56); box(-10, 0.2f, -1.88f, 10, 0.28f, -1.82f, 120, 90, 56);
    box(-7, 0, -7, -3, 3, -5, 170, 40, 40); box(-7.3f, 3, -7.2f, -2.7f, 3.3f, -4.8f, 90, 30, 30);   // barn
    box(-5.5f, 0, -5, -4.5f, 1.8f, -4.95f, 250, 250, 240);
    box(4.6f, 0, -6, 4.8f, 4, -5.8f, 110, 110, 120);                                // windmill
    for (int i = 0; i < 4; i++) { float a = frame * 0.03f + i * 1.571f;
        box(4.7f + cosf(a) * 0.1f, 4 + sinf(a) * 0.1f, -5.7f, 4.7f + cosf(a) * 1.3f + 0.1f, 4 + sinf(a) * 1.3f + 0.1f, -5.65f, 230, 230, 230); }
    lights_on();
    Pose p;
    if (attract) { Ft d = { 0, 0, 0, 100, 1 }; d.st = (frame / 30) % 3; d.t = frame % 30 < 18 ? frame % 30 : 0; br_pose(&d, &p); draw_wrestler(&br_lk[0], -1, 0, 90, &p, 2); d.st = 0; br_pose(&d, &p); draw_wrestler(&br_lk[6], 1, 0, -90, &p, 3); }
    else { br_pose(&fa, &p); br_smooth(0, &fa, &p); draw_wrestler(&br_lk[br_card()], fa.x, 0, 90, &p, 2);
           br_pose(&fb, &p); br_smooth(1, &fb, &p); draw_wrestler(&br_lk[br_foe], fb.x, 0, -90, &p, 3); }
    // the big words, over the road and behind the fighters
    if (attract) { }
    else if (br_state == BRB_FIGHT && br_wait > 20) br_text_big("FIGHT!", mid, 2.15f, -1.2f, 0.15f);
    else if (br_state == BRB_ROUND_END) br_text_big("K.O.", mid, 2.15f, -1.2f, 0.17f);
    else if (br_state == BRB_FIGHT_END) br_text_big("YOU WIN", mid, 2.15f, -1.2f, 0.14f);
    else if (br_state == BRB_LOSE) br_text_big("CONTINUE", mid, 2.15f, -1.2f, 0.13f);
    glFlush(0);
}

// ---- ladder and rounds
static int br_lk_n;
static void br_look_one(int i)
{
    switch (i) {
    case 0: npc_look(&br_lk[0], 0, 2, HAIR_SHORT, 2, 0, 1, 0, 1, 4, 1.00f, 1.02f); break;        // DUSTY
    case 1: npc_look(&br_lk[1], 0, 5, HAIR_BALD, 0, 1, 4, 3, 9, 4, 1.10f, 1.22f); break;          // BIG HOSS
    case 2: npc_look(&br_lk[2], 1, 1, HAIR_LONG, 3, 1, 0, 6, 2, 5, 0.90f, 0.92f); break;          // REBECCA
    case 3: npc_look(&br_lk[3], 0, 3, HAIR_MULLET, 1, 0, 1, 4, 7, 9, 0.97f, 1.00f); break;        // CLETUS
    case 4: npc_look(&br_lk[4], 0, 4, HAIR_BUN, 2, 0, 1, 2, 0, 6, 0.95f, 1.04f); break;           // MERLE
    case 5: npc_look(&br_lk[5], 1, 0, HAIR_PONY, 5, 1, 0, 8, 3, 2, 0.92f, 0.95f); break;          // JOLENE
    case 6: npc_look(&br_lk[6], 0, 3, HAIR_SHORT, 0, 1, 2, 5, 9, 1, 1.06f, 1.12f); break;         // SHERIFF BOB
    }
}
static void br_looks(void)
{
    if (br_lk_ready) return;
    while (br_lk_n < 7) br_look_one(br_lk_n++);
    br_lk_ready = 1;
}
/* Boot-cutscene preload: build one brawler per call so opening the cabinet does not freeze the film. */
int arcade_preload_step(void)
{
    if (br_lk_ready) return 0;
    br_look_one(br_lk_n++);
    if (br_lk_n >= 7) br_lk_ready = 1;
    return br_lk_n < 7;
}
static int br_card(void) { return br_sel == 3 ? 6 : br_sel; }   // card 4 is the boss, SHERIFF BOB
static void br_new_round(void)
{
    fa = (Ft){ -1.5f, 0, 0, 100, 1 }; fb = (Ft){ 1.5f, 0, 0, 100, -1 };
    br_timer = 60 * 60; br_wait = 70; br_msg_t = 0; br_dirty = 1;
}
static void br_start_fight(int n)
{
    br_looks();
    br_fight = n; br_round = 0; br_wins[0] = br_wins[1] = 0;
    int me = br_card();
    br_foe = BR_LADDER[n] < 0 ? me : BR_LADDER[n];
    br_power[0] = BR_ST[me][0]; br_speed[0] = BR_ST[me][1]; br_grit[0] = BR_ST[me][2];
    br_power[1] = BR_ST[br_foe][0]; br_speed[1] = BR_ST[br_foe][1]; br_grit[1] = BR_ST[br_foe][2];
    if (n == BR_FIGHTS - 1) { br_power[1] += 1; br_grit[1] += 1; }                  // the sheriff is the boss
    br_state = BRB_FIGHT; br_new_round();
}
static void brawl_init(void)
{
    br_looks();
    br_state = BRB_TITLE; br_sel = 0; br_fight = 0; br_score = 0; br_msg_t = br_wait = br_end_t = br_cont = 0;
    br_dirty = 1;
    br_new_round();
}
static void brawl_cont(void)
{
    if (br_state == BRB_LOSE || br_state == BRB_FIGHT || br_state == BRB_ROUND_END) br_start_fight(br_fight);
    else { br_state = BRB_TITLE; br_dirty = 1; }
}
static int brawl_score(void) { return br_score; }

// ---- fighting
static int br_dmg(int side, int base) { int v = base * (6 + br_power[side]) / 13; return v < 2 ? 2 : v; }
static void br_attack(Ft *a, Ft *d, int dmgp, int dmgk, int side)
{
    int hitf = a->st == 1 ? 7 : 13; float rng = a->st == 1 ? 1.25f : 1.6f;
    if ((a->st == 1 || a->st == 2) && a->t == hitf && fabsf(a->x - d->x) < rng && d->st != 5) {
        int dmg = br_dmg(side, a->st == 1 ? dmgp : dmgk);
        if (d->st == 3) dmg /= 4; else { d->st = 4; d->t = 0; }
        dmg -= (br_grit[side ? 0 : 1] - 7) / 2; if (dmg < 1) dmg = 1;
        d->hp -= dmg; d->x += a->face * 0.25f;
        if (d->hp <= 0) { d->hp = 0; d->st = 5; d->t = 0; }
    }
}
static void br_step(Ft *f) { f->t++; if ((f->st == 1 && f->t > 18) || (f->st == 2 && f->t > 28) || (f->st == 4 && f->t > 16)) { f->st = 0; f->t = 0; } }
static void br_end_round(int winner) { br_wins[winner]++; br_state = BRB_ROUND_END; br_msg_t = 0; br_dirty = 1; }
static int brawl_tick(u32 kd, u32 kh)
{
    br_looks();
    if (br_state == BRB_TITLE) {
        if (kd & (KEY_START | KEY_A)) { br_state = BRB_SELECT; br_dirty = 1; }
        return 1;
    }
    if (br_state == BRB_SELECT) {
        if (kd & (KEY_LEFT | KEY_L)) { br_sel = (br_sel + 3) % 4; br_dirty = 1; }    // four cards, including the boss
        if (kd & (KEY_RIGHT | KEY_R)) { br_sel = (br_sel + 1) % 4; br_dirty = 1; }
        if (kd & (KEY_A | KEY_START)) { br_score = 0; br_start_fight(0); }
        else if (kd & KEY_B) { br_state = BRB_TITLE; br_dirty = 1; }
        return 1;
    }
    if (br_state == BRB_ROUND_END) {
        br_msg_t++;
        if (br_msg_t > 110) {
            if (br_wins[0] >= 2) { br_score += 1000 + fa.hp * 10 + br_fight * 250; br_state = BRB_FIGHT_END; br_msg_t = 0; br_dirty = 1; }
            else if (br_wins[1] >= 2) { br_state = BRB_LOSE; br_msg_t = 0; br_cont = 9; br_dirty = 1; }
            else { br_round++; br_state = BRB_FIGHT; br_new_round(); }
        }
        return 1;
    }
    if (br_state == BRB_FIGHT_END) {
        br_msg_t++;
        if (br_msg_t > 130) {
            if (br_fight + 1 >= BR_FIGHTS) { br_state = BRB_END; br_end_t = 0; br_dirty = 1; }
            else br_start_fight(br_fight + 1);
        }
        return 1;
    }
    if (br_state == BRB_LOSE) {
        if (br_msg_t == 0) { br_msg_t = 1; br_cont = 9; }
        else { br_msg_t++; if ((br_msg_t % 60) == 0 && br_cont > 0) { br_cont--; br_dirty = 1; } }
        if (kd & (KEY_START | KEY_A)) { br_start_fight(br_fight); return 1; }
        if (br_cont <= 0) return 0;                 // the coin panel offers one more continue
        return 1;
    }
    if (br_state == BRB_END) {
        br_end_t++;
        if (br_end_t > 260 || (kd & (KEY_START | KEY_A))) { br_state = BRB_TITLE; br_dirty = 1; br_score = 0; }
        return 1;
    }
    // ---- BRB_FIGHT
    if (br_wait) { br_wait--; return 1; }
    if (br_timer > 0) br_timer--;
    if (fa.st == 0 || fa.st == 3) {
        fa.st = (kh & KEY_L) || (kh & KEY_DOWN) ? 3 : 0;
        if (fa.st == 0) {
            float sp = 0.030f + br_speed[0] * 0.0035f;
            if (kh & KEY_LEFT) fa.x -= sp;
            if (kh & KEY_RIGHT) fa.x += sp;
            if (kd & KEY_A) { fa.st = 1; fa.t = 0; }
            if (kd & KEY_B) { fa.st = 2; fa.t = 0; }
        }
    }
    float dist = fb.x - fa.x;
    if (fb.st == 0 || fb.st == 3) {
        fb.st = 0;
        int ag = 3 + br_round * 2 + br_fight;
        float sp = 0.022f + br_speed[1] * 0.0030f;
        if (dist > 1.5f) fb.x -= sp;
        else if ((fa.st == 1 || fa.st == 2) && rand() % 100 < 20 + br_round * 8) fb.st = 3;
        else if (rand() % 100 < ag) { fb.st = (rand() & 1) ? 1 : 2; fb.t = 0; }
        else if (dist < 0.9f) fb.x += sp;
    }
    if (fa.x < -5) fa.x = -5;
    if (fb.x > 5) fb.x = 5;
    if (fb.x - fa.x < 0.8f) { float m = (0.8f - (fb.x - fa.x)) / 2; fa.x -= m; fb.x += m; }
    br_attack(&fa, &fb, 7, 12, 0); br_attack(&fb, &fa, 6 + br_round, 10 + br_round, 1);
    br_step(&fa); br_step(&fb);
    if (fa.st == 5 || fb.st == 5) { fa.t++; fb.t++; }
    if (br_timer == 0) { br_end_round(fa.hp > fb.hp ? 0 : 1); return 1; }
    if (fb.st == 5 && fb.t > 100) { br_end_round(0); return 1; }
    if (fa.st == 5 && fa.t > 100) { br_end_round(1); return 1; }
    return 1;
}
static void brawl_draw(int attract)
{
    if (attract) { br_fight_draw(1); return; }
    switch (br_state) {
    case BRB_TITLE: br_title_draw(); br_text_big("DIRT ROAD", 0, 3.5f, -2.4f, 0.13f); br_text_big("BRAWLER", 0, 2.55f, -2.4f, 0.15f); glFlush(0); break;
    case BRB_SELECT: br_select_draw(); break;
    case BRB_END: br_title_draw(); br_text_big("CHAMP '94", 0, 3.2f, -2.4f, 0.16f);
                   br_text("THE DIRT ROAD IS YOURS", 0, 2.1f, -2.4f, 0.06f, 250, 226, 170); glFlush(0); break;
    default: br_fight_draw(0); break;
    }
}
static void brawl_hud(void)
{
    const char *n0 = BR_FN[br_card()], *n1 = BR_FN[br_foe];
    char bar0[16], bar1[16];
    if (br_dirty) { printf("\x1b[2J"); br_dirty = 0; }
    if (br_state == BRB_TITLE) {
        printf("\x1b[0;1H%-30s\x1b[1;1H%-30s\x1b[2;1H%-30s\x1b[3;1H%-30s", "", "", "", "");
        printf("\x1b[18;1H%-30s", "  MOONLIGHT HOLLER, KY");
        printf("\x1b[20;1H%-30s", (frame & 32) ? "        PRESS START" : "");
        printf("\x1b[23;1H%-30s", "A PUNCH B KICK L/DOWN BLOCK");
        return;
    }
    if (br_state == BRB_SELECT) {
        if (br_dirty) { printf("\x1b[2J"); br_dirty = 0; }                  /* a new card clears what the coin panel wrote */
        int st = br_card();
        char l2[40]; sprintf(l2, "POWER %d  SPEED %d  GRIT %d", BR_ST[st][0], BR_ST[st][1], BR_ST[st][2]);
        printf("\x1b[0;1H%-30s\x1b[1;1H%-30s\x1b[3;1H%-30s", "", "", "");      /* the wrapper's SCORE line and stale rows */
        printf("\x1b[2;1H%-30s", "    CHOOSE YOUR FIGHTER");
        printf("\x1b[16;1H%-30s\x1b[18;1H%-30s", "", "");
        printf("\x1b[17;1H%-30s", BR_FN[st]);
        printf("\x1b[19;1H%-30s", l2);
        printf("\x1b[22;1H%-30s", "<> PICK  A: FIGHT  B: BACK");
        return;
    }
    if (br_state == BRB_END) {
        printf("\x1b[1;1H%-32s\x1b[2;1H%-32s\x1b[3;1H%-32s\x1b[4;1H%-32s", "", "", "", "");
        printf("\x1b[17;8HALL EIGHT FIGHTS WON");
        printf("\x1b[19;12HCHAMP '94");
        printf("\x1b[21;11H%s", (frame & 32) ? "PRESS START" : "           ");
        return;
    }
    // ---- fight, round end, fight end and the continue: the two bars, the clock, the pips
    int secs = (br_timer + 59) / 60;
    for (int i = 0; i < 13; i++) { bar0[i] = i * 100 / 13 < fa.hp ? '=' : ' '; bar1[i] = i * 100 / 13 < fb.hp ? '=' : ' '; }
    bar0[13] = bar1[13] = 0;
    printf("\x1b[1;1H%-13s\x1b[1;14H%02d\x1b[1;20H%13s", n0, secs, n1);
    printf("\x1b[2;1H%s\x1b[2;20H%s", bar0, bar1);
    printf("\x1b[3;1H%s%s\x1b[3;29H%s%s", br_wins[0] > 0 ? "* " : "  ", br_wins[0] > 1 ? "*" : " ", br_wins[1] > 1 ? "* " : "  ", br_wins[1] > 0 ? "*" : " ");
    printf("\x1b[4;7HFIGHT %d OF %d   ROUND %d", br_fight + 1, BR_FIGHTS, br_round + 1);
    if (br_state == BRB_ROUND_END) printf("\x1b[13;13H%s", br_wins[0] + br_wins[1] ? "ROUND OVER" : "");
    if (br_state == BRB_FIGHT_END) printf("\x1b[13;5H%s BEATS %s", n0, n1);
    if (br_state == BRB_LOSE) printf("\x1b[13;11HCONTINUE? %d", br_cont);
    printf("\x1b[22;4HA PUNCH  B KICK  L/DOWN BLOCK");
    printf("\x1b[23;6H%s", br_state == BRB_LOSE ? "START OR A: CONTINUE" : "< > WALK IN FOR A HIT");
}

// ================================================================ Air Hockey (first to seven)
static float hx, hy, hvx, hvy, mx_, my_, cx_, cy_;
static int hs_me, hs_cpu, hk_round, hk_score, hk_wait;
static void hk_serve(int to_me) { hx = 0; hy = to_me ? -2 : 2; hvx = hvy = 0; hk_wait = 50; }
static void hockey_init(void) { hs_me = hs_cpu = hk_round = hk_score = 0; mx_ = 0; my_ = -5; cx_ = 0; cy_ = 5; hk_serve(1); }
static void hockey_cont(void) { hs_me = hs_cpu = 0; hk_serve(1); }
static int hockey_score(void) { return hk_score; }
static void hk_mallet(float px, float py, float pvx, float pvy)
{
    float dx = hx - px, dy = hy - py, d = sqrtf(dx * dx + dy * dy);
    if (d < 0.95f && d > 0.001f) {
        dx /= d; dy /= d; hx = px + dx * 0.95f; hy = py + dy * 0.95f;
        float rel = (hvx - pvx) * dx + (hvy - pvy) * dy;
        if (rel < 0) { hvx -= 1.9f * rel * dx; hvy -= 1.9f * rel * dy; }
        float sp = sqrtf(hvx * hvx + hvy * hvy); if (sp > 0.42f) { hvx *= 0.42f / sp; hvy *= 0.42f / sp; }
    }
}
// Two-screen mode while playing: the CPU's half is the 3D view on the top screen, your half is drawn on the
// bottom (touch) screen at the same scale (24 px per table unit, centre line on the seam between screens).
static u16 *hk_sub;
#define hk_bg (ew_share.arcade_bg)
static int hk_split, hk_bg_ok, hk_old[2][3];
#define HK_S 24.0f
static int hk_px(float x) { return 128 + (int)(x * HK_S); }
static int hk_py(float y) { return (int)(-y * HK_S); }

static int hockey_tick(u32 kd, u32 kh)
{
    (void)kd;
    float ox = mx_, oy = my_, ocx = cx_, ocy = cy_, sp = 0.16f;
    if (kh & KEY_LEFT) mx_ -= sp;
    if (kh & KEY_RIGHT) mx_ += sp;
    if (kh & KEY_UP) my_ += sp;
    if (kh & KEY_DOWN) my_ -= sp;
    if (hk_split && (kh & KEY_TOUCH)) {               // drag the mallet with the stylus
        touchPosition tp; touchRead(&tp);
        if (tp.px || tp.py) {
            float tx = (tp.px - 128) / HK_S, ty = -tp.py / HK_S, dx = tx - mx_, dy = ty - my_, d = sqrtf(dx * dx + dy * dy), mv = 0.42f;
            if (d > mv) { dx *= mv / d; dy *= mv / d; }
            mx_ += dx; my_ += dy;
        }
    }
    if (mx_ < -3.4f) mx_ = -3.4f;
    if (mx_ > 3.4f) mx_ = 3.4f;
    if (my_ < -6.3f) my_ = -6.3f;
    if (my_ > -0.6f) my_ = -0.6f;
    float cs = 0.07f + hk_round * 0.012f, tx = hy > 0 ? hx : hx * 0.4f, ty = (hy > 0.5f && hvy > -0.05f) ? hy + 0.3f : 5.2f;
    if (hy > cy_) ty = hy + 0.6f;
    cx_ += tx > cx_ ? (tx - cx_ > cs ? cs : tx - cx_) : (cx_ - tx > cs ? -cs : tx - cx_);
    cy_ += ty > cy_ ? (ty - cy_ > cs ? cs : ty - cy_) : (cy_ - ty > cs ? -cs : ty - cy_);
    if (cy_ < 0.6f) cy_ = 0.6f;
    if (cy_ > 6.3f) cy_ = 6.3f;
    if (hk_wait) { hk_wait--; return 1; }
    hx += hvx; hy += hvy; hvx *= 0.995f; hvy *= 0.995f;
    if (hx < -3.6f) { hx = -3.6f; hvx = -hvx; }
    if (hx > 3.6f) { hx = 3.6f; hvx = -hvx; }
    if (fabsf(hy) > 6.6f) {
        if (fabsf(hx) < 1.3f) {
            if (hy > 0) { hs_me++; hk_score += 100; hk_serve(0); } else { hs_cpu++; hk_serve(1); }
            if (hs_me >= 7) { hk_score += 1000; hk_round++; hs_me = hs_cpu = 0; mx_ = 0; my_ = -5; cx_ = 0; cy_ = 5; }   /* a new round starts with both mallets home */
            if (hs_cpu >= 7) return 0;
            return 1;
        }
        hy = hy > 0 ? 6.6f : -6.6f; hvy = -hvy;
    }
    hk_mallet(mx_, my_, mx_ - ox, my_ - oy); hk_mallet(cx_, cy_, cx_ - ocx, cy_ - ocy);
    return 1;
}
static void hk_make_bg(void)
{
    for (int y = 0; y < 192; y++) for (int x = 0; x < 256; x++) {
        float tx = (x - 128) / HK_S, ty = -y / HK_S;
        u16 c;
        if (fabsf(tx) > 4.6f || ty < -7.6f) c = RGB15(2, 2, 6);                         // cabinet
        else if (fabsf(tx) > 4.1f || ty < -7.1f) {                                      // rail: dark with a chrome lip
            float e = fabsf(tx) > 4.1f ? fabsf(tx) - 4.1f : -7.1f - ty;
            int k = e < 0.08f ? 26 : 6 + (int)(e * 10);
            c = RGB15(k / 2, k / 2, k);
            if (ty < -7.1f && fabsf(tx) < 1.3f) c = RGB15(1, 1, 2);                      // your goal mouth
        } else {
            int g = 29 - (int)((fabsf(tx) / 4.1f) * 3) - (int)((-ty / 7.1f) * 2);          // soft vignette on the ice
            c = RGB15(g - 2, g, 31);
            if (((x + 6) % 12 == 0) && ((y + 6) % 12 == 0)) c = RGB15(g - 8, g - 6, 27);  // air holes
            float rc = sqrtf(tx * tx + ty * ty);
            if (fabsf(rc - 1.5f) < 0.06f) c = RGB15(12, 18, 30);                          // centre circle (lower half)
            float rg = sqrtf(tx * tx + (ty + 7.1f) * (ty + 7.1f));
            if (fabsf(rg - 1.8f) < 0.06f) c = RGB15(28, 10, 12);                          // goal crease
            if (y < 3) c = RGB15(31, 8, 8);                                               // centre line on the seam
        }
        hk_bg[y * 256 + x] = c | BIT(15);
    }
    hk_bg_ok = 1;
}
static void hk_restore(int cx, int cy, int r)
{
    for (int y = cy - r - 1; y <= cy + r + 1; y++) if (y >= 0 && y < 192)
        for (int x = cx - r - 1; x <= cx + r + 1; x++) if (x >= 0 && x < 256) hk_sub[y * 256 + x] = hk_bg[y * 256 + x];
}
// Pre-rendered round sprites (0 = transparent): drawing them per frame is just a masked copy.
#define HK_MR 14
#define HK_PR 10
static u16 spr_mallet[(2 * HK_MR + 1) * (2 * HK_MR + 1)], spr_puck[(2 * HK_PR + 1) * (2 * HK_PR + 1)], spr_shadow[(2 * HK_PR + 1) * (2 * HK_PR + 1)];
static void hk_render_disc(u16 *dst, int r, int cr, int cg, int cb, int knob)
{
    int w = 2 * r + 1;
    for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) {
        int d2 = x * x + y * y; u16 *o = &dst[(y + r) * w + x + r];
        if (d2 > r * r) { *o = 0; continue; }
        float d = sqrtf((float)d2) / r;
        float lit = 1.0f - 0.45f * d + ((x + y) < -r / 2 ? 0.15f : 0);
        if (d > 0.82f) lit *= 0.7f;
        if (knob && d < 0.42f) lit = 1.15f - d * 0.6f;
        int R = (int)(cr * lit), G = (int)(cg * lit), B = (int)(cb * lit);
        if (R > 31) R = 31; if (G > 31) G = 31; if (B > 31) B = 31;
        *o = RGB15(R, G, B) | BIT(15);
    }
}
static void hk_blit(const u16 *spr, int r, int cx, int cy)
{
    int w = 2 * r + 1;
    for (int y = 0; y < w; y++) { int sy = cy - r + y; if (sy < 0 || sy >= 192) continue;
        u16 *row = &hk_sub[sy * 256]; const u16 *src = &spr[y * w];
        for (int x = 0; x < w; x++) { int sx = cx - r + x; if (src[x] && sx >= 0 && sx < 256) row[sx] = src[x]; } }
}
static void hk_bottom_frame(void)
{
    if (!hk_split || !hk_sub) return;
    int px = hk_px(hx), py = hk_py(hy), mx = hk_px(mx_), my = hk_py(my_);
    int puck = hy < 0.45f;                                // overlaps the seam slightly so it never vanishes between screens
    // erase last frame's objects, then draw the new ones (all cheap copies, done in one go)
    if (hk_old[0][2]) hk_restore(hk_old[0][0], hk_old[0][1], hk_old[0][2]);
    if (hk_old[1][2]) hk_restore(hk_old[1][0], hk_old[1][1], hk_old[1][2]);
    hk_old[0][2] = hk_old[1][2] = 0;
    if (puck) {
        hk_blit(spr_shadow, HK_PR, px + 2, py + 2);
        hk_blit(spr_puck, HK_PR, px, py);
        hk_old[0][0] = px + 1; hk_old[0][1] = py + 1; hk_old[0][2] = HK_PR + 2;
    }
    hk_blit(spr_mallet, HK_MR, mx, my);
    hk_old[1][0] = mx; hk_old[1][1] = my; hk_old[1][2] = HK_MR;
}
void hockey_split(u16 *sub, int on)
{
    hk_sub = sub; hk_split = on;
    hk_old[0][2] = hk_old[1][2] = 0;
    if (!on && sub) dmaFillHalfWords(RGB15(2, 1, 4) | BIT(15), sub, 256 * 192 * 2);   // hand back a clean screen
    if (on) {
        if (!hk_bg_ok) {
            hk_make_bg();
            hk_render_disc(spr_mallet, HK_MR, 30, 7, 9, 1);
            hk_render_disc(spr_puck, HK_PR, 7, 7, 9, 1);
            hk_render_disc(spr_shadow, HK_PR, 18, 20, 26, 0);
        }
        DC_FlushRange(hk_bg, sizeof hk_bg);
        dmaCopy(hk_bg, sub, sizeof hk_bg);
    }
}
static void hk_disc(float x, float y, float r, float z, int cr, int cg, int cb)
{
    float a = r * 0.414f, b = r * 0.707f;            // three overlapping quads give a near-round silhouette
    Q(x - r, y - a, x + r, y + a, z, cr, cg, cb);
    Q(x - a, y - r, x + a, y + r, z, cr, cg, cb);
    Q(x - b, y - b, x + b, y + b, z, cr, cg, cb);
}
// ---- top half in two-screen mode: built to match the bottom bitmap (hk_make_bg) pixel-for-pixel in style
static void C15(int r, int g, int b) { C(r * 255 / 31, g * 255 / 31, b * 255 / 31); }
static void V2(float x, float y, float z) { V(x, y, z); }
static void hk_quad15(float x0, float y0, float x1, float y1, float z, int r, int g, int b)
{
    C15(r, g, b); V2(x0, y0, z); V2(x1, y0, z); V2(x1, y1, z); V2(x0, y1, z);
}
// radial-shaded disc as a fan of degenerate quads (centre colour -> edge colour)
static void hk_fan(float cx, float cy, float r, float z, int c0[3], int c1[3])
{
    for (int i = 0; i < 16; i++) {
        float a0 = i * 0.3927f, a1 = (i + 1) * 0.3927f;
        C15(c0[0], c0[1], c0[2]); V2(cx, cy, z); V2(cx, cy, z);
        C15(c1[0], c1[1], c1[2]); V2(cx + cosf(a1) * r, cy + sinf(a1) * r, z); V2(cx + cosf(a0) * r, cy + sinf(a0) * r, z);
    }
}
static void hk_disc3(float cx, float cy, float r, float z, int cr, int cg, int cb, int knob)
{
    #define SH(k) { (int)(cr * (k)) > 31 ? 31 : (int)(cr * (k)), (int)(cg * (k)) > 31 ? 31 : (int)(cg * (k)), (int)(cb * (k)) > 31 ? 31 : (int)(cb * (k)) }
    int rim0[3] = SH(0.62f), rim1[3] = SH(0.5f), f0[3] = SH(1.05f), f1[3] = SH(0.66f), k0[3] = SH(1.15f), k1[3] = SH(0.92f);
    hk_fan(cx, cy, r, z, rim0, rim1);
    hk_fan(cx, cy, r * 0.82f, z + 0.005f, f0, f1);
    if (knob) hk_fan(cx, cy, r * 0.42f, z + 0.01f, k0, k1);
    #undef SH
}
static void hk_ring(float cx, float cy, float r, float w, float a0, float a1, float z, int cr, int cg, int cb)
{
    C15(cr, cg, cb);
    for (int i = 0; i < 24; i++) {
        float t0 = a0 + (a1 - a0) * i / 24, t1 = a0 + (a1 - a0) * (i + 1) / 24;
        V2(cx + cosf(t0) * (r - w), cy + sinf(t0) * (r - w), z); V2(cx + cosf(t1) * (r - w), cy + sinf(t1) * (r - w), z);
        V2(cx + cosf(t1) * (r + w), cy + sinf(t1) * (r + w), z); V2(cx + cosf(t0) * (r + w), cy + sinf(t0) * (r + w), z);
    }
}
static void hk_top_half(void)
{
    glClearColor(2, 2, 6, 31);
    cam2d(4.0f, 8.98f);
    begin2d();
    // rails: chrome lip then darkening outward (k = 6 + 10 * distance, colour k/2,k/2,k)
    for (int s = -1; s <= 1; s += 2) {
        float a = s * 4.1f, b = s * 4.18f, c = s * 4.6f;
        hk_quad15(s < 0 ? b : a, 0, s < 0 ? a : b, 7.18f, 0, 13, 13, 26);
        C15(3, 3, 7); V2(b, 0, 0); V2(b, 7.6f, 0); C15(5, 5, 11); V2(c, 7.6f, 0); V2(c, 0, 0);
    }
    hk_quad15(-4.1f, 7.1f, 4.1f, 7.18f, 0, 13, 13, 26);
    C15(3, 3, 7); V2(-4.18f, 7.18f, 0); V2(4.18f, 7.18f, 0); C15(5, 5, 11); V2(4.6f, 7.6f, 0); V2(-4.6f, 7.6f, 0);
    hk_quad15(-1.3f, 7.1f, 1.3f, 7.6f, 0.002f, 1, 1, 2);                                   // the CPU's goal mouth
    // ice with the same vignette: g = 29 - 3|x|/4.1 - 2y/7.1, colour (g-2, g, 31)
    // (the bitmap's integer maths makes flat bands: 3 across each side, 2 down)
    for (int s = -1; s <= 1; s += 2) for (int bx = 0; bx < 3; bx++) for (int by = 0; by < 2; by++) {
        int g = 29 - bx - by;
        float x0 = s * 4.1f * bx / 3, x1 = s * 4.1f * (bx + 1) / 3, y0 = 7.1f * by / 2, y1 = 7.1f * (by + 1) / 2;
        hk_quad15(s < 0 ? x1 : x0, y0, s < 0 ? x0 : x1, y1, 0, g - 2, g, 31);
    }
    // air holes on the same 12-pixel grid, mirrored across the seam
    for (int py = 6; py < 171; py += 12) for (int px = 6; px < 256; px += 12) {
        float x = (px - 128) / HK_S, y = py / HK_S;
        if (fabsf(x) >= 4.1f || y >= 7.1f) continue;
        int g = 29 - (int)((fabsf(x) / 4.1f) * 3) - (int)((y / 7.1f) * 2);
        hk_quad15(x, y, x + 1 / HK_S, y + 1 / HK_S, 0.004f, g - 8, g - 6, 27);
    }
    hk_ring(0, 0, 1.5f, 0.06f, 0, 3.1416f, 0.006f, 12, 18, 30);                            // centre circle (upper half)
    hk_ring(0, 7.1f, 1.8f, 0.06f, 3.1416f, 6.2832f, 0.006f, 28, 10, 12);                   // CPU's goal crease
    hk_quad15(-4.1f, 0, 4.1f, 3 / HK_S, 0.008f, 31, 8, 8);                                 // centre line on the seam
    if (hy >= 0) {                                                                         // puck on this half
        hk_disc3(hx + 2 / HK_S, hy - 2 / HK_S, 0.42f, 0.02f, 18, 20, 26, 0);
        hk_disc3(hx, hy, 0.42f, 0.03f, 7, 7, 9, 1);
    }
    hk_disc3(cx_, cy_, 0.58f, 0.05f, 7, 10, 30, 1);                                        // CPU mallet: blue, same shading as yours
    glEnd();
    glFlush(0);
    hk_bottom_frame();
}

static void hockey_draw(int attract)
{
    if (hk_split && !attract) { hk_top_half(); return; }
    glClearColor(3, 2, 6, 31);
    int split = hk_split && !attract;
    if (split) cam2d(4.0f, 8.98f);                    // top screen = y 0..8: the CPU's half, seam at the bottom edge
    else cam2d(0, 17.5f);
    begin2d();
    Q(-4.6f, -7.6f, 4.6f, 7.6f, -0.1f, 40, 40, 60);
    Q(-4.1f, -7.1f, 4.1f, 7.1f, 0, 214, 230, 250);
    Q(-4.1f, -0.05f, 4.1f, 0.05f, 0.01f, 255, 70, 70);
    Q(-1.3f, 7.1f, 1.3f, 7.4f, 0.01f, 20, 20, 30); Q(-1.3f, -7.4f, 1.3f, -7.1f, 0.01f, 20, 20, 30);
    for (int i = 0; i < 8; i++) { float a = i * 0.785f; Q(cosf(a) * 1.5f - 0.05f, sinf(a) * 1.5f - 0.05f, cosf(a) * 1.5f + 0.05f, sinf(a) * 1.5f + 0.05f, 0.01f, 110, 150, 240); }
    float ax = attract ? sinf(frame * 0.05f) * 3 : hx, ay = attract ? cosf(frame * 0.037f) * 5 : hy;
    hk_disc(ax + 0.08f, ay - 0.08f, 0.42f, 0.03f, 190, 196, 210);                       // shadow
    hk_disc(ax, ay, 0.4f, 0.05f, 30, 30, 34); hk_disc(ax, ay, 0.25f, 0.06f, 70, 70, 80);
    hk_disc(mx_, my_, 0.58f, 0.08f, 150, 20, 30); hk_disc(mx_, my_, 0.5f, 0.09f, 225, 45, 55); hk_disc(mx_, my_, 0.22f, 0.1f, 255, 160, 160);
    hk_disc(cx_, cy_, 0.58f, 0.08f, 20, 50, 150); hk_disc(cx_, cy_, 0.5f, 0.09f, 45, 95, 225); hk_disc(cx_, cy_, 0.22f, 0.1f, 160, 190, 255);
    glEnd();
    glFlush(0);
    if (split) hk_bottom_frame();
}
static void hockey_hud(void) { printf("\x1b[1;1HYOU %d   CPU %d   ROUND %d ", hs_me, hs_cpu, hk_round + 1); }

// ================================================================ table
void hounds_init(void); void hounds_reset(void); void hounds_continue(void); int hounds_tick(u32, u32);
void hounds_draw(int); int hounds_score(void); int hounds_wave(void); int hounds_hp(void);
static void hounds_hud(void)
{
    printf("\x1b[1;1HHP ");
    for (int i = 0; i < 5; i++) printf("%c", i < hounds_hp() ? '#' : '.');
    printf("  WAVE %2d", hounds_wave());
}
static void hounds_start(void) { hounds_init(); }

const Arcade ARC[8] = {
    { "HOUNDS: DESERT OPS", "DRONES, INFECTED AND ALIENS. HOLD THE SITE.", "D-PAD MOVE  A FIRE  B ROLL  L STRAFE", hounds_start, hounds_continue, hounds_tick, hounds_draw, hounds_score, hounds_hud },
    { "VIPER BROS", "RUN, JUMP, SMASH BRICKS. GRAB POWERUPS.", "D-PAD MOVE  A JUMP  B RUN  X FIRE/TAIL", viper_init, plat_cont, plat_tick, plat_draw, plat_score, plat_hud },
    { "PILLMAN", "EAT THE DOTS. DODGE THE GERMS.", "D-PAD MOVE.  GREEN VITAMINS = POWER", pill_init, pill_cont, pill_tick, pill_draw, pill_score, pill_hud },
    { "LAST DAYDREAM", "WALK THE NIGHT FOREST. WAKE AT THE SHRINE.", "D-PAD WALK  A CHOOSE", dream_init, dream_cont, dream_tick, dream_draw, dream_score, dream_hud },
    { "CRUISIN' THE PLANET", "EIGHT CARS. THREE STAGES. BEAT THE CLOCK.", "D-PAD STEER  A GAS  B BRAKE  L DRIFT", cruise_init, cruise_cont, cruise_tick, cruise_draw, cruise_score, cruise_hud },
    { "DIRT ROAD BRAWLER", "SETTLE IT ON THE DIRT ROAD.", "A PUNCH  B KICK  L/DOWN BLOCK", brawl_init, brawl_cont, brawl_tick, brawl_draw, brawl_score, brawl_hud },
    { "TRIPLE T'S CARVED QUEST", "SAVE BALLERINA CAPPUCCINA!", "D-PAD MOVE  A JUMP  B CHISEL", cann_init, plat_cont, plat_tick, plat_draw, plat_score, plat_hud },
    { "AIR HOCKEY", "FIRST TO SEVEN.", "TOUCH OR D-PAD: YOUR MALLET", hockey_init, hockey_cont, hockey_tick, hockey_draw, hockey_score, hockey_hud },
};

// ---------------------------------------------------------------- boot cutscene: cabinet attract screens (intro.c)
// One attract-mode frame of a cabinet, with no coin panel and no input: the opening film cuts between the
// cabinets the player can play in Holo Hits.
static int demo_cab = -1;
void arcade_demo_begin(int cab)
{
    demo_cab = cab >= 0 && cab < 8 ? cab : -1;
    if (demo_cab >= 0) ARC[demo_cab].init();
}
void arcade_demo_end(void) { demo_cab = -1; }
void arcade_demo_draw(void)
{
    if (demo_cab < 0) return;
    ARC[demo_cab].draw(1);           // every cabinet draw flushes the 3D frame itself
}
