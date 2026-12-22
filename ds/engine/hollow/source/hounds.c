// HOUNDS: DESERT OPS - the Holo Hits arcade edition of Hounds Reloaded, rebuilt in real 3D.
// Wave shooter: the Hounds squad holds the dig site. Drones and crawlers fly out of the facility, and from wave two the
// infected and the aliens come too - the same two enemy families the 2D SNES game has, wearing the same colours
// (INFECTED_PAL and ALIEN_PAL in games_source/hounds_reloaded_snes/tools/make_sprites.py), built as full 3D wrestler
// bodies so they read like the 2D characters standing up.
#include "icw.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "h_sand_bin.h"

static int tSand;
static const u32 *dl_site;
static Look soldier, infected, alien;
static int soldier_ready;

// Colours taken from the 2D Hounds game: the infected are rotted skin with torn olive fatigues and yellow eyes, the
// aliens are teal skin with cream eyes and a purple suit.
#define INF_SKIN  RGB15(20, 11, 9)
#define INF_TOP   RGB15(10, 11, 8)
#define INF_PANTS RGB15(7, 9, 12)
#define INF_EYE   RGB15(28, 24, 8)
#define ALN_SKIN  RGB15(9, 15, 13)
#define ALN_TOP   RGB15(11, 5, 12)
#define ALN_PANTS RGB15(6, 8, 8)
#define ALN_EYE   RGB15(24, 31, 30)

// ---------------------------------------------------------------- the dig site
static void rock(float x, float z, float s) { box(x - s, 0, z - s * 0.8f, x + s, s * 1.1f, z + s * 0.8f, 150, 118, 76);
                                              box(x - s * 0.6f, s * 1.0f, z - s * 0.5f, x + s * 0.5f, s * 1.6f, z + s * 0.4f, 170, 136, 90); }
static void sandbags(float x, float z, float w, int along_x)
{
    for (int i = 0; i < 2; i++)
        if (along_x) box(x - w, i * 0.35f, z - 0.35f, x + w, i * 0.35f + 0.33f, z + 0.35f, 150 - i * 10, 140 - i * 10, 96);
        else box(x - 0.35f, i * 0.35f, z - w, x + 0.35f, i * 0.35f + 0.33f, z + w, 150 - i * 10, 140 - i * 10, 96);
}

static void build_site(void)
{
    rec_begin();
    poly(31, 0);
    BIND(tSand); BEGIN(GL_QUADS);
    for (int j = -2; j < 2; j++) for (int i = -2; i < 2; i++) {
        float x0 = i * 8.0f, z0 = j * 8.0f;
        C(255, 240, 220); T(0, 0); V(x0, 0, z0); T(128, 0); V(x0 + 8, 0, z0); T(128, 128); V(x0 + 8, 0, z0 + 8); T(0, 128); V(x0, 0, z0 + 8);
    }
    END();
    BIND(0);
    // dunes / perimeter ridge
    BEGIN(GL_QUADS);
    for (int s = 0; s < 4; s++)
        for (int i = -4; i < 4; i++) {
            float a = i * 4.0f, b = a + 4, h0 = 2.0f + (i & 1), h1 = 2.0f + ((i + 1) & 1);
            C(190, 160, 104);
            if (s == 0) { V(a, 0, -16); V(b, 0, -16); C(150, 124, 80); V(b, h1, -19); V(a, h0, -19); }
            if (s == 1) { V(a, 0, 16); V(b, 0, 16); C(150, 124, 80); V(b, h1, 19); V(a, h0, 19); }
            if (s == 2) { V(-16, 0, a); V(-16, 0, b); C(150, 124, 80); V(-19, h1, b); V(-19, h0, a); }
            if (s == 3) { V(16, 0, a); V(16, 0, b); C(150, 124, 80); V(19, h1, b); V(19, h0, a); }
        }
    END();
    rock(-9, -8, 1.2f); rock(10, -10, 1.6f); rock(-12, 9, 1.0f); rock(7, 11, 1.3f); rock(-2, -13, 0.9f);
    sandbags(-4, 3, 2.0f, 1); sandbags(5, -3, 2.0f, 0); sandbags(0, -6, 1.5f, 1);
    // crashed transport: hull, tail, rotor
    box(-14, 0, -3, -9.5f, 1.8f, 1.0f, 70, 84, 64);
    box(-9.5f, 0.6f, -1.6f, -6.5f, 1.4f, -0.4f, 64, 78, 58);
    box(-12.8f, 1.8f, -1.3f, -12.0f, 2.2f, -0.7f, 40, 40, 44);
    box(-15.5f, 2.2f, -1.15f, -9.0f, 2.3f, -0.85f, 30, 30, 34);
    // the facility hatch the enemies pour out of
    box(11.5f, 0, 2.5f, 14.5f, 0.5f, 5.5f, 60, 64, 76);
    box(12.2f, 0.5f, 3.2f, 13.8f, 0.55f, 4.8f, 40, 200, 120);
    dl_site = rec_end();
}

// ---------------------------------------------------------------- entities
typedef struct { float x, z, vx, vz; int life, kind; } Shot;      // kind 0 player bullet, 1 enemy orb
typedef struct { float x, z, y; int kind, hp, t, alive, flash; } Foe;    // 0 drone, 1 crawler, 2 infected, 3 alien
typedef struct { float x, z; int t; } Boom;
#define MS 48
#define MF 24
#define MB 12
static Shot S[MS];
static Foe F[MF];
static Boom X[MB];

static float px, pz, pyaw, walkph, pspeed;
static int hp, iframes, roll_t, fire_cd, score, wave, wave_left, spawn_cd, best = 12500;

static const int FOE_HP[4] = { 3, 2, 3, 2 };          // drone, crawler, infected, alien
static const int FOE_PTS[4] = { 150, 100, 200, 250 };

static void spawn_foe(void)
{
    for (int i = 0; i < MF; i++) if (!F[i].alive) {
        Foe *f = &F[i];
        int side = rand() & 3;
        float t = (rand() % 2400) / 100.0f - 12;
        f->x = side == 0 ? t : side == 1 ? t : side == 2 ? -14.5f : 14.5f;
        f->z = side == 0 ? -14.5f : side == 1 ? 14.5f : t;
        if ((rand() % 3) == 0) { f->x = 13; f->z = 4; }               // out of the hatch
        int roll = rand() % 100;
        if (wave >= 3 && roll < 20) f->kind = 3;                       // aliens from wave 3
        else if (wave >= 2 && roll < 50) f->kind = 2;                  // infected from wave 2
        else f->kind = (roll < 72) ? 1 : 0;
        f->hp = FOE_HP[f->kind];
        f->alive = 1; f->t = rand() % 90; f->flash = 0; f->y = f->kind == 0 ? 1.6f : 0.2f;
        wave_left--;
        return;
    }
}

static void boom(float x, float z) { for (int i = 0; i < MB; i++) if (X[i].t <= 0) { X[i].x = x; X[i].z = z; X[i].t = 24; return; } }

static void shoot(float x, float z, float dx, float dz, int kind, float sp)
{
    for (int i = 0; i < MS; i++) if (S[i].life <= 0) {
        S[i] = (Shot){ x, z, dx * sp, dz * sp, kind ? 140 : 36, kind };
        return;
    }
}

static int site_blocked(float x, float z)
{
    if (x < -15.5f || x > 15.5f || z < -15.5f || z > 15.5f) return 1;
    if (x > -14.2f && x < -6.3f && z > -3.2f && z < 1.2f) return 1;      // wreck
    return 0;
}

void hounds_reset(void)
{
    memset(S, 0, sizeof S); memset(F, 0, sizeof F); memset(X, 0, sizeof X);
    px = 0; pz = 6; pyaw = 180; hp = 5; iframes = 90; roll_t = 0; fire_cd = 0; score = 0; wave = 1;
    wave_left = 5; spawn_cd = 60;
}

void hounds_continue(void) { hp = 5; iframes = 120; }
int hounds_score(void) { return score; }
int hounds_best(void) { return best; }
int hounds_wave(void) { return wave; }
int hounds_hp(void) { return hp; }

void hounds_init(void)
{
    if (!tSand) { tSand = load_tex(h_sand_bin, 64, 64, 1); build_site(); }
    if (!soldier_ready) {
        soldier_ready = 1;
        npc_look(&soldier, 0, 3, HAIR_SHORT, 1, 1, 1, 3, 9, 4, 1.0f, 1.08f);  // Hound Grey: olive top, grey fatigues
        soldier.top = RGB15(11, 14, 7); soldier.pants = RGB15(12, 12, 11); soldier.accent = RGB15(6, 8, 4);
        // the infected: rotted skin, torn olive fatigues, one yellow eye, hunched and bald
        npc_look(&infected, 0, 3, HAIR_BALD, 1, 1, 0, 3, 9, 4, 0.96f, 0.94f);
        infected.skin = INF_SKIN; infected.top = INF_TOP; infected.pants = INF_PANTS; infected.boots = RGB15(5, 5, 5);
        infected.accent = RGB15(13, 7, 6);
        // the alien: tall and thin, teal skin, cream eyes, purple suit
        npc_look(&alien, 0, 3, HAIR_BALD, 1, 1, 0, 3, 9, 4, 1.12f, 0.82f);
        alien.skin = ALN_SKIN; alien.top = ALN_TOP; alien.pants = ALN_PANTS; alien.boots = RGB15(4, 6, 6);
        alien.accent = RGB15(7, 20, 18);
        rec_pool(NULL, 0);
        build_look(&soldier); build_look(&infected); build_look(&alien);
    }
    hounds_reset();
}

// one frame of game logic; returns 1 while the player is alive
int hounds_tick(u32 kd, u32 kh)
{
    if (hp <= 0) return 0;
    float dx = 0, dz = 0;
    if (kh & KEY_LEFT) dx -= 1;
    if (kh & KEY_RIGHT) dx += 1;
    if (kh & KEY_UP) dz -= 1;
    if (kh & KEY_DOWN) dz += 1;
    pspeed = 0;
    float sp = roll_t > 0 ? 0.16f : 0.07f;
    if (roll_t > 0) { roll_t--; dx = sinf(pyaw / 57.3f); dz = cosf(pyaw / 57.3f); }
    if (dx || dz) {
        float l = sqrtf(dx * dx + dz * dz), nx = px + dx / l * sp, nz = pz + dz / l * sp;
        if (!site_blocked(nx, pz)) px = nx;
        if (!site_blocked(px, nz)) pz = nz;
        pspeed = sp; walkph += 0.3f;
        if (!(kh & KEY_L) && roll_t == 0) {                   // L: hold facing (strafe)
            float ty = atan2f(dx, dz) * 57.3f, dd = ty - pyaw;
            while (dd > 180) dd -= 360;
            while (dd < -180) dd += 360;
            pyaw += dd * 0.35f;
        }
    }
    if ((kd & KEY_B) && roll_t == 0) { roll_t = 14; iframes = iframes > 16 ? iframes : 16; }
    if (fire_cd) fire_cd--;
    if ((kh & KEY_A) && !fire_cd && roll_t == 0) {
        // aim assist: snap to the nearest foe within 35 degrees
        float fx = sinf(pyaw / 57.3f), fz = cosf(pyaw / 57.3f), bd = 16, ax = fx, az = fz;
        for (int i = 0; i < MF; i++) if (F[i].alive) {
            float ex = F[i].x - px, ez = F[i].z - pz, d = sqrtf(ex * ex + ez * ez);
            if (d < bd && (ex * fx + ez * fz) / d > 0.82f) { bd = d; ax = ex / d; az = ez / d; }
        }
        shoot(px + ax * 0.6f, pz + az * 0.6f, ax, az, 0, 0.55f);
        fire_cd = 6;
    }
    if (iframes) iframes--;

    // spawning
    if (wave_left > 0 && --spawn_cd <= 0) { spawn_foe(); spawn_cd = 70 - wave * 4 > 20 ? 70 - wave * 4 : 20; }
    int alive = 0;
    for (int i = 0; i < MF; i++) alive += F[i].alive;
    if (wave_left <= 0 && alive == 0) { wave++; wave_left = 4 + wave * 2; spawn_cd = 120; score += 500 * (wave - 1); }

    // foes
    for (int i = 0; i < MF; i++) {
        Foe *f = &F[i];
        if (!f->alive) continue;
        f->t++; if (f->flash) f->flash--;
        float ex = px - f->x, ez = pz - f->z, d = sqrtf(ex * ex + ez * ez) + 0.001f;
        if (f->kind == 0) {                                   // drone: keep range, strafe, fire orbs
            float want = d > 7 ? 1 : d < 5 ? -1 : 0;
            f->x += (ex / d * want * 0.03f) + (-ez / d) * 0.02f * sinf(f->t * 0.02f);
            f->z += (ez / d * want * 0.03f) + (ex / d) * 0.02f * sinf(f->t * 0.02f);
            f->y = 1.6f + sinf(f->t * 0.08f) * 0.25f;
            if (f->t % (100 - (wave > 6 ? 30 : wave * 5)) == 0) shoot(f->x, f->z, ex / d, ez / d, 1, 0.11f + wave * 0.005f);
        } else if (f->kind == 1) {                            // crawler: rush
            float spd = 0.035f + wave * 0.003f;
            f->x += ex / d * spd; f->z += ez / d * spd;
            if (d < 0.7f && !iframes) { hp--; iframes = 60; f->alive = 0; boom(f->x, f->z); }
        } else if (f->kind == 2) {                            // infected: a slow shamble with a sideways sway, arms out
            float spd = 0.026f + wave * 0.002f, sw = sinf(f->t * 0.09f) * 0.008f;
            f->x += ex / d * spd - ez / d * sw; f->z += ez / d * spd + ex / d * sw;
            if (d < 0.85f && !iframes) { hp--; iframes = 70; boom(f->x, f->z); f->hp = 0; }   // it grabs you and falls
        } else {                                             // alien: keeps its distance and spits orbs
            float want = d > 7.5f ? 1 : d < 5.5f ? -1 : 0;
            f->x += (ex / d * want * 0.032f) + (-ez / d) * 0.024f;
            f->z += (ez / d * want * 0.032f) + (ex / d) * 0.024f;
            if (f->t % (90 - (wave > 6 ? 25 : wave * 4)) == 0) shoot(f->x, f->z, ex / d, ez / d, 1, 0.13f + wave * 0.005f);
            if (d < 0.6f && !iframes) { hp--; iframes = 60; }
        }
    }
    // shots
    for (int i = 0; i < MS; i++) {
        Shot *s = &S[i];
        if (s->life <= 0) continue;
        s->x += s->vx; s->z += s->vz; s->life--;
        if (site_blocked(s->x, s->z)) { s->life = 0; continue; }
        if (s->kind == 0) {
            for (int j = 0; j < MF; j++) if (F[j].alive) {
                float ex = F[j].x - s->x, ez = F[j].z - s->z;
                if (ex * ex + ez * ez < 0.45f) {
                    s->life = 0; F[j].flash = 6;
                    if (--F[j].hp <= 0) { F[j].alive = 0; boom(F[j].x, F[j].z); score += FOE_PTS[F[j].kind & 3]; if (score > best) best = score; }
                    break;
                }
            }
        } else {
            float ex = px - s->x, ez = pz - s->z;
            if (ex * ex + ez * ez < 0.3f) { s->life = 0; if (!iframes) { hp--; iframes = 60; } }
        }
    }
    for (int i = 0; i < MB; i++) if (X[i].t > 0) X[i].t--;
    return hp > 0;
}

// ---------------------------------------------------------------- drawing
void hounds_draw(int attract)
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float cxp = attract ? sinf(frame * 0.004f) * 6 : px, czp = attract ? cosf(frame * 0.004f) * 4 : pz;
    gluLookAt(cxp * SC, 8.0f * SC, (czp + 6.5f) * SC, cxp * SC, 0.5f * SC, (czp - 0.5f) * SC, 0, 1, 0);
    glCallList(dl_site);
    lights_on();
    if (!attract && (iframes == 0 || (frame & 2))) {
        Pose p; memset(&p, 0, sizeof p);
        float s = sinf(walkph), amp = pspeed > 0 ? 1.0f : 0;
        p.hip[0] = 26 * s * amp; p.hip[1] = -26 * s * amp;
        p.kn[0] = (s < 0 ? -s * 36 : 4) * amp + 6; p.kn[1] = (s > 0 ? s * 36 : 4) * amp + 6;
        p.sh[0] = 70; p.sh[1] = 80; p.el[0] = 40; p.el[1] = 10; p.roll[0] = 18; p.roll[1] = 4;   // rifle up
        p.torso = 8; p.py = -MAT_Y - 0.04f;
        if (roll_t > 0) { p.body = (14 - roll_t) * 25.7f; p.py = -MAT_Y - 0.5f; p.kn[0] = p.kn[1] = 110; p.hip[0] = p.hip[1] = 90; }
        draw_wrestler(&soldier, px, pz, pyaw, &p, 2);
        // rifle
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(5));
        glBindTexture(0, 0);
        glPushMatrix();
        glTranslatef(px * SC, 1.28f * SC, pz * SC);
        glRotateY(pyaw);
        if (roll_t == 0) box(-0.03f, -0.03f, 0.15f, 0.03f, 0.05f, 0.85f, 30, 32, 30);
        glPopMatrix(1);
    }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(6));
    glBindTexture(0, 0);
    for (int i = 0; i < MF; i++) {
        Foe *f = &F[i];
        if (!f->alive && !attract) continue;
        float x = f->x, z = f->z, y = f->y;
        if (attract) { if (i > 5) break; x = sinf(frame * 0.01f + i) * 8; z = cosf(frame * 0.013f + i * 2) * 8; y = i & 1 ? 1.6f : 0.2f; }
        int k = attract ? (i & 3) : f->kind;
        float fl = !attract && f->flash;
        if (k >= 2) {                                         // infected / alien: the 2D Hounds enemies, standing up in 3D
            const Look *lk = k == 2 ? &infected : &alien;
            Pose p; memset(&p, 0, sizeof p);
            float w = sinf(frame * (k == 2 ? 0.10f : 0.16f) + i * 1.7f);
            p.hip[0] = 20 * w; p.hip[1] = -20 * w;
            p.kn[0] = (w < 0 ? -w * 32 : 4) + 6; p.kn[1] = (w > 0 ? w * 32 : 4) + 6;
            if (k == 2) { p.sh[0] = 64 + 6 * w; p.sh[1] = 70 - 6 * w; p.el[0] = 24; p.el[1] = 24; p.torso = 18; p.head = 16; }
            else { p.sh[0] = 18; p.sh[1] = 18; p.el[0] = 34; p.el[1] = 34; p.torso = 6; }
            float fyaw = atan2f(px - x, pz - z) * 57.3f;
            draw_wrestler(lk, x, z, fyaw, &p, 6);
            if (fl) {                                         // hit flash: a pale box over the body
                glPolyFmt(POLY_ALPHA(18) | POLY_CULL_NONE | POLY_ID(9)); glBindTexture(0, 0);
                box(x - 0.34f, 0, z - 0.34f, x + 0.34f, 1.85f, z + 0.34f, 255, 255, 255);
            }
            continue;
        }
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(6));
        glBindTexture(0, 0);
        glPushMatrix();
        glTranslatef(x * SC, y * SC, z * SC);
        glRotateY((frame * 4 + i * 40) % 360);
        if (k == 0) {                                         // drone: core + spinning blades
            box(-0.3f, -0.3f, -0.3f, 0.3f, 0.3f, 0.3f, fl ? 255 : 60, fl ? 255 : 210, fl ? 255 : 120);
            box(-0.75f, -0.04f, -0.08f, 0.75f, 0.04f, 0.08f, 50, 54, 64);
            box(-0.08f, -0.04f, -0.75f, 0.08f, 0.04f, 0.75f, 50, 54, 64);
            box(-0.12f, -0.45f, -0.12f, 0.12f, -0.3f, 0.12f, 255, 80, 60);
        } else {                                              // crawler: low, spiked
            box(-0.45f, 0, -0.35f, 0.45f, 0.35f, 0.35f, fl ? 255 : 110, fl ? 255 : 40, fl ? 255 : 130);
            for (int l = 0; l < 3; l++) {
                float lz = -0.25f + l * 0.25f, lift = sinf(frame * 0.4f + l) * 0.08f;
                box(-0.75f, lift, lz - 0.04f, 0.75f, 0.08f + lift, lz + 0.04f, 70, 30, 80);
            }
            box(0.1f, 0.25f, 0.3f, 0.2f, 0.35f, 0.4f, 255, 230, 60);
            box(-0.2f, 0.25f, 0.3f, -0.1f, 0.35f, 0.4f, 255, 230, 60);
        }
        glPopMatrix(1);
    }
    for (int i = 0; i < MS; i++) {
        Shot *s = &S[i];
        if (s->life <= 0) continue;
        float y = s->kind ? 1.4f : 1.28f, r = s->kind ? 0.16f : 0.07f;
        if (s->kind) box(s->x - r, y - r, s->z - r, s->x + r, y + r, s->z + r, 255, 90, 200);
        else box(s->x - r, y - r, s->z - r, s->x + r, y + r, s->z + r, 255, 250, 150);
    }
    for (int i = 0; i < MB; i++) if (X[i].t > 0) {
        float k = (24 - X[i].t) / 24.0f, r = 0.3f + k * 1.4f;
        glPolyFmt(POLY_ALPHA(4 + X[i].t) | POLY_CULL_NONE | POLY_ID(10 + i));
        box(X[i].x - r, 0.1f, X[i].z - r, X[i].x + r, 0.1f + r * 1.2f, X[i].z + r, 255, 160 - (int)(k * 100), 40);
    }
    glFlush(0);
}
