// Legend Of Stevie - Nintendo DS prototype: experiments A, B and C plus the first fight loop in one ROM.
//   A: large textured 3D terrain (a 384 x 384 m plateau) with a distant mountain range.
//   B: Ash as a blocky 3D character with a third-person camera, walk/run, jump, climb, glide and collision.
//   C: sector streaming - 16 x 16 sectors of 24 m, drawn at a coarser level of detail with distance, with a live
//      count of sectors, polygons and vertices on the touch screen.
//   Fight: three enemies on one state machine - a quick husk, a slower armoured brute that blocks with a guard, and
//      an archer that keeps its distance and shoots arrows - one sword with a light and a heavy swing that wears out,
//      a shield (Y on the ground), and one chest that opens when a swing reaches it and holds a fresh sword.
// The touch screen is also the benchmark panel: the draw radius and the level of detail change at run time.
// No boot film: the plateau is on screen in the first frame. Nothing in this file needs a data block.
#include <nds.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "font_bin.h"
#include "music.h"
#include "../../../shared/mailbox.h"

#define SEC     24.0f                 // metres per sector
#define SECN    12                    // cells per sector side
#define CELL    2.0f                  // metres per cell
#define GRID    16                    // sectors per side
#define SPAN    (GRID * 24)           // metres across the world (384)
#define HNV     (GRID * SECN + 1)     // height samples per side (193)
#define VUNIT   64                    // v16 per metre (1 metre = 1/64 GL unit = 64 v16)
#define SC      (1.0f / 64.0f)        // GL units per metre
#define CSTEP   ((int)(CELL * VUNIT))  // v16 per terrain cell
#define EYE     1.55f
#define VERTS_PER_SEC 614400          // Nintendo DS geometry engine limit, vertices per second

static s16 H[HNV * HNV];              // heights, already in v16
static s16 SIN[512];
static u16 gramp[26];
static int polyCount, vertCount, secCount, grassTex, texFail, frames, hudFrames;
static int msEmu, fps10 = 600, dbgX, dbgY, dbgK;
static float hurtT;                   // seconds left of Ash's hit flash; person() is drawn before the combat state
static int blocking;                  // Y on the ground: the shield is up (person() reads it before the state block)

// ---------------------------------------------------------------- the story: Ash, Stevie and old Steve
// Ash and Stevie are brother and sister with the same skin tone; Ash has dark brown hair and Stevie red. Old Man
// Steve never says outright that he is their father, and nothing in the game names their mother. When Ash has done
// all four of his missions Steve is back, only half there, and Stevie becomes playable. Her four missions find the
// things he left behind; after them the ghost has nothing left to say but love.
static int hero;                      // 0 Ash, 1 Stevie
static int stevieUnlocked, stevieAllDone, ghostStage;   // ghostStage 0 none, 1 hints, 2 affirmations
static float ghostX = 8.0f, ghostZ = 16.0f;
#define ASH_N 4
#define STE_N 4
static const char *const M_ASH[ASH_N] =
{ "OPEN THE CHEST", "CLEAR THE SHRINE", "CLIMB THE TOWER", "PUT DOWN ONE OF EACH FOE" };
static const char *const M_STE[STE_N] =
{ "FIND STEVE'S LANTERN", "FIND HIS OLD COAT", "FIND THE LETTER", "TELL STEVE" };
static int ashDone[ASH_N], steDone[STE_N];
typedef struct { float x, z; int found; } Token;
static Token lantern = { -4.0f, 30.0f, 0 }, coat = { -10.0f, 12.0f, 0 }, letter = { -23.0f, -20.0f, 0 };
static int talkOn, talkLine;
// The hints are the whole point: a father's habits, never the word. The mother is never mentioned, once, anywhere.
static const char *const STEVE_HINT[6] =
{
    "STEVE: YOU HOLD THAT SWORD LIKE I TAUGHT",
    "STEVE: I WAS CLOSER THAN YOU THOUGHT",
    "STEVE: THE FIRE. THE COAT. I LEFT THEM.",
    "STEVE: YOU HAVE MY JAW. HE HAS MY TEMPER",
    "STEVE: I NEVER SAID IT. NOT THEN.",
    "STEVE: GO ON. I WILL BE HERE.",
};
// After Stevie's missions: acceptance, pride and love, and nothing else.
static const char *const STEVE_LOVE[5] =
{
    "STEVE: YOU WERE ALWAYS ENOUGH.",
    "STEVE: I AM PROUD OF WHO YOU BECAME.",
    "STEVE: NOTHING YOU DO COULD LOSE MY LOVE.",
    "STEVE: YOU ARE MY CHILD. ALWAYS.",
    "STEVE: I LOVE YOU. I SHOULD HAVE SAID SO.",
};
#define STEVE_HINT_N 6
#define STEVE_LOVE_N 5

// ------------------------------------------------------------------ helpers
static u16 shade(u16 c, int f)
{
    int r = (c & 31) * f >> 5, g = ((c >> 5) & 31) * f >> 5, b = ((c >> 10) & 31) * f >> 5;
    return RGB15(r, g, b) | BIT(15);
}
static int iv16(float metres) { return (int)(metres * VUNIT); }
static int isn(float radians) { int i = ((int)(radians * 81.48733f)) & 511; return SIN[i]; }   // 512 / 2 pi

// ------------------------------------------------------------------ world shape
static s16 hcalc(int wx, int wz)
{
    int h = 7 * VUNIT;
    int a = (isn(wx * 0.031f) * isn(wz * 0.027f)) >> 12;
    int b = (isn(wx * 0.071f + 1.3f) * isn(wz * 0.063f + 0.4f)) >> 12;
    int c = (isn(wx * 0.19f + 2.1f) * isn(wz * 0.17f)) >> 12;
    h += (4 * VUNIT * a) >> 12;
    h += (2 * VUNIT * b) >> 12;
    h += (5 * VUNIT * c) >> 12;
    int d2 = wx * wx + wz * wz;
    if (d2 < 4900) h = h * (35 + 65 * d2 / 4900) / 100;          // spawn sits in an open bowl
    if (wz < -110) h += (-110 - wz) * 30 * VUNIT / 100;          // northern ridge climbs
    if (wx > 120) h += (wx - 120) * 22 * VUNIT / 100;
    if (h < 10) h = 10;
    if (h > 90 * VUNIT) h = 90 * VUNIT;
    return (s16)h;
}
static float ground(float x, float z)
{
    float fx = (x + SPAN * 0.5f) / CELL, fz = (z + SPAN * 0.5f) / CELL;
    if (fx < 0) fx = 0; if (fx > HNV - 1.001f) fx = HNV - 1.001f;
    if (fz < 0) fz = 0; if (fz > HNV - 1.001f) fz = HNV - 1.001f;
    int ix = (int)fx, iz = (int)fz; float tx = fx - ix, tz = fz - iz;
    float a = H[iz * HNV + ix], b = H[iz * HNV + ix + 1], c = H[(iz + 1) * HNV + ix], d = H[(iz + 1) * HNV + ix + 1];
    return ((a * (1 - tx) + b * tx) * (1 - tz) + (c * (1 - tx) + d * tx) * tz) / VUNIT;
}
static float gslope(float x, float z)
{
    float s = fabsf(ground(x + 0.6f, z) - ground(x - 0.6f, z)) + fabsf(ground(x, z + 0.6f) - ground(x, z - 0.6f));
    return s / 1.2f;
}

// ------------------------------------------------------------------ grass texture (built in RAM, uploaded once)
static int mk_grass(void)
{
    static u16 px[64 * 64];
    unsigned seed = 2463534242u;
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++)
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        int n = (seed >> 24) & 31;
        int r = 8 + (n >> 3), g = 20 + (n >> 2), b = 6 + (n >> 3);
        int patch = ((x >> 4) * 3 + (y >> 4) * 5) & 3;
        if (patch == 0) { r += 6; g += 9; }                              // sunlit patch
        else if (patch == 1) { r += 9; g -= 7; b += 2; }                 // dry patch
        if (((x * 5 + y * 3) & 31) < 4) { r += 6; g -= 9; b += 3; }      // sparse soil
        if ((n & 3) == 0) { g += 9; r += 2; }                            // bright blades
        if ((x & 31) == 0 || (y & 31) == 0) g -= 6;                      // scale lines
        if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31; if (g < 2) g = 2;
        px[y * 64 + x] = RGB15(r, g, b) | BIT(15);
    }
    int id; glGenTextures(1, &id); glBindTexture(0, id);
    if (!glTexImageNtr2D(GL_RGB, 64, 64, TEXGEN_TEXCOORD | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T, px, NULL))
    { texFail = 1; return 0; }
    return id;
}

// ------------------------------------------------------------------ boxes, trees, people
static void qbox_sc(float cx, float y0, float cz, float hx, float h, float hz, float s, float c, u16 col)
{
    v16 xs[8], ys[8], zs[8];
    for (int i = 0; i < 8; i++)
    {
        float lx = (i & 1 ? hx : -hx), lz = (i & 2 ? hz : -hz), ly = i & 4 ? h : 0;
        xs[i] = floattov16((cx + lx * c + lz * s) * SC);
        zs[i] = floattov16((cz - lx * s + lz * c) * SC);
        ys[i] = floattov16((y0 + ly) * SC);
    }
    static const u8 Q[6][4] = { { 4, 6, 7, 5 }, { 2, 3, 7, 6 }, { 1, 0, 4, 5 }, { 3, 1, 5, 7 }, { 0, 2, 6, 4 }, { 0, 1, 3, 2 } };
    for (int f = 0; f < 6; f++)
    {
        glColor(shade(col, 31 - f * 2));
        for (int k = 0; k < 4; k++) glVertex3v16(xs[Q[f][k]], ys[Q[f][k]], zs[Q[f][k]]);
        polyCount++; vertCount += 4;
    }
}
static void qbox(float cx, float y0, float cz, float hx, float h, float hz, float yaw, u16 col)
{
    qbox_sc(cx, y0, cz, hx, h, hz, sinf(yaw), cosf(yaw), col);
}
static s16 treeq[4][36][3];                    // four pine sizes, built once
static void build_tree_meshes(void)
{
    for (int t = 0; t < 4; t++)
    {
        float sc = 0.85f + (t + 1) * 0.08f, r = 1.9f * sc, top = 4.6f * sc, mid = 2.2f * sc;
        int v = 0;
        for (int a = 0; a < 6; a++)
        {
            float a0 = a * 1.0472f, a1 = (a + 1) * 1.0472f;
            treeq[t][v][0] = 0; treeq[t][v][1] = (s16)iv16(top); treeq[t][v][2] = 0; v++;
            treeq[t][v][0] = (s16)iv16(sinf(a0) * r); treeq[t][v][1] = (s16)iv16(mid); treeq[t][v][2] = (s16)iv16(-cosf(a0) * r); v++;
            treeq[t][v][0] = (s16)iv16(sinf(a1) * r); treeq[t][v][1] = (s16)iv16(mid); treeq[t][v][2] = (s16)iv16(-cosf(a1) * r); v++;
        }
        for (int a = 0; a < 6; a++)
        {
            float a0 = a * 1.0472f, a1 = (a + 1) * 1.0472f;
            treeq[t][v][0] = 0; treeq[t][v][1] = (s16)iv16(5.6f * sc); treeq[t][v][2] = 0; v++;
            treeq[t][v][0] = (s16)iv16(sinf(a0) * r * 0.6f); treeq[t][v][1] = (s16)iv16(top); treeq[t][v][2] = (s16)iv16(-cosf(a0) * r * 0.6f); v++;
            treeq[t][v][0] = (s16)iv16(sinf(a1) * r * 0.6f); treeq[t][v][1] = (s16)iv16(top); treeq[t][v][2] = (s16)iv16(-cosf(a1) * r * 0.6f); v++;
        }
    }
}
static void tree_cones(int x16, int y16, int z16, int t, unsigned k)
{
    u16 leaf = RGB15(4 + (k & 3), 19 + (k & 7), 6) | BIT(15);
    glColor(leaf);
    for (int i = 0; i < 18; i++)
    { glVertex3v16((v16)(x16 + treeq[t][i][0]), (v16)(y16 + treeq[t][i][1]), (v16)(z16 + treeq[t][i][2])); if ((i % 3) == 2) { polyCount++; vertCount += 3; } }
    glColor(shade(leaf, 24));
    for (int i = 18; i < 36; i++)
    { glVertex3v16((v16)(x16 + treeq[t][i][0]), (v16)(y16 + treeq[t][i][1]), (v16)(z16 + treeq[t][i][2])); if ((i % 3) == 2) { polyCount++; vertCount += 3; } }
}
static void person(float x, float y, float z, float yaw, float sc, float anim, int glide)
{
    float sw = sinf(anim) * 0.5f, c = cosf(yaw), s = sinf(yaw);
    // One skin tone for both siblings; the hair and the clothes tell them apart. Ash: dark brown hair, green tunic.
    // Stevie: red hair, deep red tunic.
    u16 tunic = hero ? (RGB15(19, 5, 6) | BIT(15)) : (RGB15(5, 16, 7) | BIT(15));
    u16 skin = RGB15(26, 20, 14) | BIT(15);
    u16 hair = hero ? (RGB15(31, 10, 4) | BIT(15)) : (RGB15(12, 8, 5) | BIT(15));
    u16 boot = RGB15(9, 6, 4) | BIT(15);
    if (hurtT > 0.0f)                       // a red flash over Ash when the husk lands a blow
    { tunic = RGB15(31, 8, 8) | BIT(15); skin = RGB15(31, 14, 12) | BIT(15); }
    qbox_sc(x + c * 0.14f * sc, y, z - s * 0.14f * sc, 0.09f * sc, 0.62f * sc, 0.1f * sc, s, c, boot);
    qbox_sc(x - c * 0.14f * sc, y, z + s * 0.14f * sc, 0.09f * sc, 0.62f * sc, 0.1f * sc, s, c, boot);
    qbox_sc(x, y + 0.6f * sc, z, 0.23f * sc, 0.62f * sc, 0.14f * sc, s, c, tunic);
    qbox_sc(x, y + 1.2f * sc, z, 0.13f * sc, 0.26f * sc, 0.13f * sc, s, c, skin);
    qbox_sc(x + s * 0.02f * sc, y + 1.44f * sc, z, 0.17f * sc, 0.09f * sc, 0.17f * sc, s, c, hair);
    if (hero) qbox_sc(x - s * 0.06f * sc, y + 1.10f * sc, z + c * 0.09f * sc, 0.19f * sc, 0.50f * sc, 0.11f * sc, s, c, hair);
    if (glide)
    {
        qbox_sc(x + c * 0.5f * sc, y + 1.75f * sc, z - s * 0.5f * sc, 0.7f * sc, 0.06f * sc, 0.35f * sc, s, c, RGB15(22, 10, 6) | BIT(15));
        qbox_sc(x - c * 0.5f * sc, y + 1.75f * sc, z + s * 0.5f * sc, 0.7f * sc, 0.06f * sc, 0.35f * sc, s, c, RGB15(22, 10, 6) | BIT(15));
    }
    if (blocking)                                                                 // the shield Ash raises with Y
        qbox_sc(x + s * 0.44f * sc, y + 0.42f * sc, z - c * 0.44f * sc, 0.27f * sc, 0.66f * sc, 0.05f * sc, s, c, RGB15(13, 19, 25) | BIT(15));
    else
    {
        qbox_sc(x + c * 0.33f * sc, y + 0.72f * sc, z - s * 0.33f * sc, 0.06f * sc, 0.5f * sc, 0.07f * sc, sinf(sw), cosf(sw), skin);
        qbox_sc(x - c * 0.33f * sc, y + 0.72f * sc, z + s * 0.33f * sc, 0.06f * sc, 0.5f * sc, 0.07f * sc, sinf(sw), cosf(sw), skin);
    }
}

// ------------------------------------------------------------------ state
static float px, py, pz, vy, yaw, camyaw = 0.35f, campitch = 0.42f;
static float spawnX = 0.0f, spawnZ = 18.0f;      // the level page can move this; Ash comes back here when he goes down
static int onground = 1, gliding, climbing, paused;
static float stamina = 100.0f, anim;
static int radius = 2, coarseLod = 1;   // coarse LOD past the first ring keeps the vertex budget
#ifndef PAGE_START
#define PAGE_START 0                    // test hooks: -DPAGE_START=1 -DSEL_START=16 opens the map on the shrine
#endif
#ifndef SEL_START
#define SEL_START 1
#endif
static int page = PAGE_START, sel = SEL_START;   // 0 panel, 1 level map, 2 fight numbers; and the marker it edits
static int svDirty, svType = -2, svOK;  // a page changed something; the save chip type (-2 = not asked yet)
static float svMsgT;
static const char *svMsg;
static void sv_save(void);
static void page_cycle(void);
static void page_close(void);

// ------------------------------------------------------------------ combat: sword, three enemy kinds, chest
// Three enemies share one state machine. The husk is quick and fragile. The armoured brute is slower, has more health
// and raises a shield guard, so light swings bounce off it: hit it from behind, or break the guard with heavy swings.
// The archer stays back and shoots, so Ash must close on it behind his own shield.
#define FOE_N       3
#define FOE_POSTS   3
#define ARROW_N     4
#define PL_N        13                      // Ash and sword numbers: the first rows of the tune page
// Every fight number is a variable with a default, not a #define read at compile time, so the tune page changes the
// game on the spot and the save file keeps the change. The defaults are the second-pass balance from 2026-12-13.
static float lightDmg = 16.0f, heavyDmg = 36.0f;
static float lightReach = 2.6f, heavyReach = 3.3f;
static float lightTime = 0.34f, heavyTime = 0.62f;
static float wearMax = 30.0f;               // sword swings before it breaks: 1 a light swing, 3 a heavy one
static float chestBonus = 25.0f;
static float walkSpd = 5.0f, runSpd = 9.0f, jumpV = 7.4f;
static float staminaMax = 100.0f, shieldDrain = 6.0f;
static float plDef[PL_N];                   // the defaults, captured at boot for the B key
enum { FOE_HUSK, FOE_BRUTE, FOE_ARCHER };
enum { FOE_PATROL, FOE_ALERT, FOE_CHASE, FOE_WINDUP, FOE_RECOVER, FOE_STUN, FOE_DEAD };

typedef struct
{
    const char *name, *sees, *falls, *wakes, *hits;
    int maxhp, dmg, blocks, ranged;
    // sight m, walk, run, strike m, body, radius, wind-up s, wake s, recover s, ranged stand-off m
    float sight, patrol, chase, strike, scale, rad, wind, wait, rec, keep;
} FoeKind;
static const FoeKind FK_DEF[FOE_N] =
{
    { "HUSK",  "THE HUSK SAW YOU",  "THE HUSK FALLS",  "ANOTHER HUSK WAKES",       "THE HUSK HIT YOU",
      100, 12, 0, 0, 16.0f, 1.5f, 3.6f, 2.9f, 1.00f, 0.55f, 0.45f, 6.0f, 0.60f, 0.0f },
    { "BRUTE", "THE BRUTE SAW YOU", "THE BRUTE FALLS", "THE BRUTE RISES",          "THE BRUTE HIT YOU",
      180, 14, 1, 0, 13.0f, 1.0f, 1.8f, 3.1f, 1.32f, 0.80f, 0.85f, 9.0f, 1.05f, 0.0f },
    { "ARCHER", "THE ARCHER SAW YOU", "THE ARCHER FALLS", "ANOTHER ARCHER STEPS OUT", "THE ARCHER HIT YOU",
      70, 5, 0, 1, 13.5f, 1.2f, 2.6f, 0.0f, 0.95f, 0.50f, 0.95f, 7.0f, 2.20f, 8.5f },
};
static const float POST_DEF[FOE_N][FOE_POSTS][2] =
{
    { { -3.5f, 4.0f }, { 5.0f, -3.0f }, { -8.0f, -9.0f } },     // husk posts
    { { 7.0f, 9.0f }, { -9.0f, 5.0f }, { -1.0f, -9.0f } },      // brute posts, the first one in view of the spawn
    { { -13.0f, 32.0f }, { 14.0f, 30.0f }, { -18.0f, -4.0f } }, // archer posts, the first one out of sight of the spawn
};
static float POST[FOE_N][FOE_POSTS][2];          // copied from POST_DEF, then moved on the level page
static FoeKind FK[FOE_N];                       // live copy of FK_DEF: the tune page edits this one

typedef struct { float x, y, z, vx, vy, vz, t; int live; } Arrow;
static Arrow arrow[ARROW_N];
static int arrowNext;

typedef struct { float x, z, y, yaw, t, anim, hurt, lost, guard, gcd; int hp, state, post, kind, guarding, broke; } Foe;
static Foe foe[FOE_N];
static int kindKilled[FOE_N];            // one of each, for Ash's fourth mission

#define CHEST_X 3.5f
#define CHEST_Z 10.5f
typedef struct { float x, z, t; int open; } Chest;
static Chest chest = { CHEST_X, CHEST_Z, 0.0f, 0 };

// ---------------------------------------------------------------- BoTW-style landmarks
// The three things Breath of the Wild taught the player to look for, scaled down to one plateau: a campfire (warmth
// and a cooked meal), a shrine (a stamina vessel) and a tower (the map). A cold band above 30 m is the reason to want
// the fire. Each one is a position plus a flag, so the level page can move it and the save file can keep it.
typedef struct { float x, z; int done; } Landmark;
#define FIRE_X   (-9.0f)
#define FIRE_Z   14.0f
#define SHRINE_X 18.0f
#define SHRINE_Z (-8.0f)
#define TOWER_X  (-22.0f)
#define TOWER_Z  (-18.0f)
static Landmark fire    = { FIRE_X, FIRE_Z, 0 };
static Landmark shrine  = { SHRINE_X, SHRINE_Z, 0 };
static Landmark tower   = { TOWER_X, TOWER_Z, 0 };
static float cookT, coldT;
static int warm;
#ifndef START_X
#define START_X 0.0f                     // test hook: -DSTART_X=170 -DSTART_Z=-190 starts in the cold band
#endif
#ifndef START_Z
#define START_Z 18.0f
#endif

static float hp = 100.0f, maxhp = 100.0f, deadT, msgT;
static const char *msg;
static float swT;                       // seconds into the current swing, 0 = no swing
static int swHeavy, swHitChest, kills;
static int swHit[FOE_N];                 // a swing hits each target once
static int dur = 30, broken;             // sword swings left (from wearMax at boot), and whether it has broken
static void tune_page(void);
static void tune_input(float dt, u32 kh, u32 kd);
static void level_page(void);
static void level_input(float dt, u32 kh, u32 kd, touchPosition t, int pen);

static float sw_angle(void)
{
    if (swT <= 0.0f) return 0.0f;
    float k = swT / (swHeavy ? heavyTime : lightTime);
    if (k > 1.0f) k = 1.0f;
    k = k * k * (3.0f - 2.0f * k);                 // ease in and out, no per-frame trigonometry table needed
    return -1.3f + 3.2f * k;
}
static void start_swing(int heavy)
{
    if (swT > 0.0f || hp <= 0.0f || blocking || broken) return;
    float cost = heavy ? 20.0f : 4.0f;
    if (stamina < cost) return;
    stamina -= cost;
    dur -= heavy ? 3 : 1;                      // the sword wears out; a broken one swings no more
    if (dur <= 0) { dur = 0; broken = 1; }
    // a small aim assist: the swing turns Ash toward the nearest live enemy inside 4 m, so the pad alone can land a hit
    float best = 16.0f; int bi = -1;
    for (int i = 0; i < FOE_N; i++)
    {
        if (foe[i].state == FOE_DEAD) continue;
        float dx = foe[i].x - px, dz = foe[i].z - pz, d2 = dx * dx + dz * dz;
        if (d2 < best) { best = d2; bi = i; }
    }
    if (bi >= 0) yaw = atan2f(foe[bi].x - px, -(foe[bi].z - pz));
    else if (!chest.open)
    {
        float dx = chest.x - px, dz = chest.z - pz;
        if (dx * dx + dz * dz < 9.0f) yaw = atan2f(dx, -dz);
    }
    swHeavy = heavy; swT = 0.0001f; swHitChest = 0; swHit[0] = swHit[1] = 0;
}
static void hit_foe(int i, int heavy)
{
    Foe *f = &foe[i]; const FoeKind *k = &FK[f->kind];
    float dx = f->x - px, dz = f->z - pz, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.01f) { dx = sinf(yaw); dz = -cosf(yaw); d = 1.0f; }
    int blocked = k->blocks && f->guarding && f->state != FOE_STUN;
    int dmg = (int)(heavy ? heavyDmg : lightDmg);
    f->hp -= blocked ? dmg * 25 / 100 : dmg;
    f->hurt = 0.16f;
    if (blocked)
    {
        f->guard -= heavy ? 56.0f : 30.0f;         // a guard wears down, then it breaks and the brute is open
        f->gcd = 0.0f;
        if (f->guard <= 0.0f)
        {
            f->guard = 0.0f; f->guarding = 0; f->broke = 1;
            f->state = FOE_STUN; f->t = 1.3f;
            msg = "GUARD BROKEN - STRIKE NOW"; msgT = 2.4f;
        }
        else { msg = heavy ? "BLOCKED - SWING AGAIN" : "BLOCKED"; msgT = 0.9f; }
    }
    else
    {
        float kb = (heavy ? 1.8f : 0.5f) / k->scale;    // the brute is heavy: it barely moves
        f->x += dx / d * kb; f->z += dz / d * kb;
        if (f->hp > 0) { f->state = FOE_STUN; f->t = heavy ? 0.65f : 0.40f; msg = heavy ? "HEAVY HIT" : "HIT"; msgT = 0.9f; }
    }
    if (f->hp <= 0)
    { f->hp = 0; f->state = FOE_DEAD; f->t = 0.0f; f->guarding = 0; kills++; kindKilled[f->kind] = 1; msg = k->falls; msgT = 2.6f; }
}
static void hurt_ash(float dmg, float kx, float kz, const char *who)
{
    if (hp <= 0.0f) return;
    float dd = sqrtf(kx * kx + kz * kz);
    // the shield is a broad round shield: it covers the front and both shoulders (about 220 degrees) and only the
    // back is open, so one raised shield can hold against three enemies that stand around him. The arms pay stamina.
    if (blocking && stamina > 2.0f && dd > 0.01f && (-kx / dd) * sinf(yaw) - (-kz / dd) * cosf(yaw) > -0.35f)
    {
        stamina -= dmg * 0.6f + 2.5f;             // a block is cheap enough that three enemies cannot drain the shield dry
        if (stamina < 0.0f) stamina = 0.0f;
        hurtT = 0.12f;
        px += kx / dd * 0.10f; pz += kz / dd * 0.10f;
        msg = "SHIELD BLOCKED THE BLOW"; msgT = 1.2f;
        return;
    }
    hp -= dmg; hurtT = 0.40f;
    float d = sqrtf(kx * kx + kz * kz);
    if (d > 0.01f) { px += kx / d * 0.45f; pz += kz / d * 0.45f; }
    if (hp <= 0.0f) { hp = 0.0f; deadT = 2.0f; msg = "ASH IS DOWN"; msgT = 2.5f; }
    else { msg = who; msgT = 1.4f; }
}
static void open_chest(void)
{
    if (chest.open) return;
    chest.open = 1; chest.t = 0.001f;
    maxhp += chestBonus; hp = maxhp;
    msg = "CHEST OPEN: MAX HP +25"; msgT = 3.5f;
}
// A broken sword is replaced at the chest, so the loop never leaves Ash unarmed.
static void take_sword(void)
{
    float dx = chest.x - px, dz = chest.z - pz;
    if (!broken || dx * dx + dz * dz > 3.0f * 3.0f) return;
    dur = (int)wearMax; broken = 0;
    msg = "A FRESH SWORD FROM THE CHEST"; msgT = 2.6f;
}
// The field rules of the plateau. A fire within 3.2 m is warmth: a meal heals and refills stamina (once every 20 s,
// like a cooking pot), and it holds off the cold. The shrine hands out one stamina vessel. The tower trades 40 stamina
// for the map, which is the climb in a game with no climbing gear. Going down keeps every flag: they are progress.
static void landmarks_update(float dt)
{
    if (cookT > 0.0f) cookT -= dt;
    float fx = fire.x - px, fz = fire.z - pz;
    warm = (fx * fx + fz * fz < 3.2f * 3.2f);
    if (warm && cookT <= 0.0f && (hp < maxhp || stamina < staminaMax - 1.0f))
    {
        cookT = 20.0f;
        hp += 25.0f; if (hp > maxhp) hp = maxhp;
        stamina = staminaMax;
        msg = "COOKED MEAL: HEALED, STAMINA FULL"; msgT = 2.8f;
    }
    float sx = shrine.x - px, sz = shrine.z - pz;
    if (!shrine.done && sx * sx + sz * sz < 2.2f * 2.2f)
    {
        shrine.done = 1;
        staminaMax += 25.0f; stamina = staminaMax;       // the stamina vessel, as BoTW gives one for four orbs
        msg = "SHRINE CLEARED: STAMINA +25"; msgT = 3.2f;
        svDirty = 1;
    }
    float tx = tower.x - px, tz = tower.z - pz;
    if (!tower.done && tx * tx + tz * tz < 2.6f * 2.6f && stamina > 40.0f)
    {
        tower.done = 1; stamina -= 40.0f;
        msg = "TOWER CLIMBED: THE MAP IS REVEALED"; msgT = 3.2f;
        svDirty = 1;
    }
    if (py > 30.0f && !warm)                             // the cold band, the snowy region of this plateau
    {
        coldT += dt;
        if (coldT > 3.0f) { coldT = 0.0f; hurt_ash(4.0f, 0.0f, 0.0f, "THE COLD BITES"); }
    }
    else coldT = 0.0f;
}
// The mission the player is on. Ash's four read the world's own flags, so they cannot drift from it. Stevie's four are
// finds. The panel always shows the next one, so a player never has to guess.
static const char *mission_now(void)
{
    if (hero == 1)
    {
        if (!steDone[0]) return "NEXT: FIND STEVE'S LANTERN";
        if (!steDone[1]) return "NEXT: FIND HIS OLD COAT";
        if (!steDone[2]) return "NEXT: FIND THE LETTER";
        if (!steDone[3]) return "NEXT: TELL STEVE";
        return "STEVIE: ALL FOUR DONE";
    }
    if (!ashDone[0]) return "NEXT: OPEN THE CHEST";
    if (!ashDone[1]) return "NEXT: CLEAR THE SHRINE";
    if (!ashDone[2]) return "NEXT: CLIMB THE TOWER";
    if (!ashDone[3]) return "NEXT: PUT DOWN ONE OF EACH FOE";
    return "ALL FOUR DONE - STEVIE IS READY";
}
static void story_update(float dt)
{
    (void)dt;
    ashDone[0] = chest.open;
    ashDone[1] = shrine.done;
    ashDone[2] = tower.done;
    ashDone[3] = kindKilled[0] && kindKilled[1] && kindKilled[2];
    if (!stevieUnlocked && ashDone[0] && ashDone[1] && ashDone[2] && ashDone[3])
    {
        stevieUnlocked = 1; ghostStage = 1; talkLine = 0;
        msg = "STEVE IS BACK. STEVIE CAN WALK HERE NOW"; msgT = 4.5f;
        svDirty = 1;
    }
    if (hero == 1)
    {
        float dx = lantern.x - px, dz = lantern.z - pz;
        if (!steDone[0] && dx * dx + dz * dz < 2.2f * 2.2f)
        { lantern.found = 1; steDone[0] = 1; msg = "HIS LANTERN. HE SAT UP HERE TO WATCH"; msgT = 3.4f; svDirty = 1; }
        dx = coat.x - px; dz = coat.z - pz;
        if (!steDone[1] && dx * dx + dz * dz < 2.2f * 2.2f)
        { coat.found = 1; steDone[1] = 1; msg = "HIS COAT. IT STILL SMELLS OF THE FIRE"; msgT = 3.4f; svDirty = 1; }
        dx = letter.x - px; dz = letter.z - pz;
        if (!steDone[2] && dx * dx + dz * dz < 2.2f * 2.2f)
        { letter.found = 1; steDone[2] = 1; msg = "A LETTER: FOR MY GIRL, WHEN SHE IS READY"; msgT = 4.5f; svDirty = 1; }
        dx = ghostX - px; dz = ghostZ - pz;
        if (!steDone[3] && steDone[0] && steDone[1] && steDone[2] && dx * dx + dz * dz < 3.5f * 3.5f)
        {
            steDone[3] = 1; stevieAllDone = 1; ghostStage = 2; talkLine = 0;
            msg = "STEVE HAS ONLY LOVE LEFT TO GIVE"; msgT = 4.5f;
            svDirty = 1;
        }
    }
    {
        float gx = ghostX - px, gz = ghostZ - pz;
        talkOn = (ghostStage > 0 && gx * gx + gz * gz < 3.5f * 3.5f) ? 1 : 0;
    }
}
static const char *foe_state(int i)
{
    const Foe *f = &foe[i];
    if (FK[f->kind].blocks && f->state != FOE_DEAD)
    {
        if (f->broke && f->state == FOE_STUN) return "OPEN";
        if (f->guarding) return "GUARD";
    }
    switch (f->state)
    {
    case FOE_PATROL:  return "PATROL";
    case FOE_ALERT:   return "ALERT";
    case FOE_CHASE:   return "CHASE";
    case FOE_WINDUP:  return "ATTACK";
    case FOE_RECOVER: return "RECOVER";
    case FOE_STUN:    return "STUNNED";
    default:          return "DEAD";
    }
}
// The archer's arrow: a straight shot at 15 m/s with a slight drop, blocked by the shield like any other blow.
static void spawn_arrow(int i)
{
    Foe *f = &foe[i];
    float dx = px - f->x, dz = pz - f->z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.2f) return;
    Arrow *a = &arrow[arrowNext]; arrowNext = (arrowNext + 1) % ARROW_N;
    a->x = f->x + dx / d * 0.5f; a->z = f->z + dz / d * 0.5f; a->y = f->y + 1.15f;
    a->vx = dx / d * 15.0f; a->vz = dz / d * 15.0f; a->t = 1.6f; a->live = 1;
    // aim at Ash's chest, so a still target is hit and a moving one can still be missed
    a->vy = ((py + 0.9f) - a->y) / (d / 15.0f);
}
static void arrow_update(float dt)
{
    for (int i = 0; i < ARROW_N; i++)
    {
        Arrow *a = &arrow[i];
        if (!a->live) continue;
        a->x += a->vx * dt; a->z += a->vz * dt; a->y += a->vy * dt; a->t -= dt;
        float dx = a->x - px, dz = a->z - pz;
        if (dx * dx + dz * dz < 0.36f && fabsf(a->y - (py + 0.9f)) < 0.9f)
        { a->live = 0; hurt_ash((float)FK[FOE_ARCHER].dmg, a->vx, a->vz, FK[FOE_ARCHER].hits); continue; }
        if (a->t <= 0.0f || a->y < ground(a->x, a->z)) a->live = 0;
    }
}
static void foe_update(int i, float dt)
{
    Foe *f = &foe[i]; const FoeKind *k = &FK[f->kind];
    if (f->hurt > 0.0f) f->hurt -= dt;
    if (f->state == FOE_DEAD)
    {
        f->t += dt;
        if (f->t > 1.0f) f->y -= dt * 1.5f;                       // sinks into the ground, then wakes again
        if (f->t > k->wait)
        {
            f->x = POST[i][0][0]; f->z = POST[i][0][1]; f->y = ground(f->x, f->z);
            f->hp = k->maxhp; f->state = FOE_PATROL; f->t = 0.0f; f->post = 0; f->lost = 0.0f;
            f->guard = 100.0f; f->guarding = 0; f->broke = 0; f->gcd = 0.0f;
            msg = k->wakes; msgT = 2.0f;
        }
        return;
    }
    f->y = ground(f->x, f->z);
    float dx = px - f->x, dz = pz - f->z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.001f) d = 0.001f;
    float dot = (dx * sinf(f->yaw) - dz * cosf(f->yaw)) / d;
    // the brute is slow and hard to look away from: a wider cone than the husk, so it still comes for Ash
    int sees = hp > 0.0f && d < k->sight && (d < 4.0f || dot > (k->blocks ? -0.35f : 0.15f));
    if (sees) f->lost = 0.0f; else f->lost += dt;

    switch (f->state)
    {
    case FOE_PATROL:
    {
        float ax = POST[i][f->post][0] - f->x, az = POST[i][f->post][1] - f->z;
        float ad = sqrtf(ax * ax + az * az);
        if (ad < 0.7f) f->post = (f->post + 1) % FOE_POSTS;
        else
        {
            f->yaw = atan2f(ax, -az);
            float mv = k->patrol * dt;
            f->x += ax / ad * mv; f->z += az / ad * mv;
            f->anim += dt * 5.0f;
        }
        if (sees) { f->state = FOE_ALERT; f->t = 0.35f; msg = k->sees; msgT = 1.8f; }
        break;
    }
    case FOE_ALERT:
        f->yaw = atan2f(dx, -dz);
        f->t -= dt;
        if (f->t <= 0.0f) f->state = FOE_CHASE;
        break;
    case FOE_CHASE:
        f->yaw = atan2f(dx, -dz);
        if (k->ranged)
        {
            // the archer closes only until its stand-off distance, and backs away if Ash gets close
            float mv = k->chase * dt;
            if (d > k->keep + 1.0f) { f->x += dx / d * mv; f->z += dz / d * mv; f->anim += dt * 7.0f; }
            else if (d < k->keep - 2.0f) { f->x -= dx / d * mv; f->z -= dz / d * mv; f->anim += dt * 7.0f; }
            if (d < k->keep + 2.5f) { f->state = FOE_WINDUP; f->t = k->wind; }
            else if (f->lost > 3.0f) f->state = FOE_PATROL;
            break;
        }
        if (d > 2.0f)
        {
            float mv = k->chase * dt;
            f->x += dx / d * mv; f->z += dz / d * mv;
            f->anim += dt * (k->chase > 3.0f ? 9.0f : 6.0f);
        }
        if (d < 2.1f) { f->state = FOE_WINDUP; f->t = k->wind; }
        else if (f->lost > 2.0f) f->state = FOE_PATROL;
        break;
    case FOE_WINDUP:
        f->t -= dt;
        if (f->t <= 0.0f)
        {
            if (hp > 0.0f)
            {
                if (k->ranged) spawn_arrow(i);
                else if (d < k->strike) hurt_ash((float)k->dmg, dx, dz, k->hits);
            }
            f->state = FOE_RECOVER; f->t = k->rec;               // each kind rests for its own time, from the table
        }
        break;
    case FOE_RECOVER:
        f->t -= dt;
        if (f->t <= 0.0f) f->state = sees ? FOE_CHASE : FOE_PATROL;
        break;
    case FOE_STUN:
        f->t -= dt;
        if (f->t <= 0.0f) f->state = sees ? FOE_CHASE : FOE_PATROL;
        break;
    }
    // guard: only the brute. It raises the shield at close range while it faces Ash, and the guard wears down.
    if (k->blocks)
    {
        f->gcd += dt;
        if (f->guard < 100.0f && f->gcd > 1.4f)
        {
            f->guard += dt * 55.0f;
            if (f->guard > 100.0f) f->guard = 100.0f;
        }
        if (f->guard > 25.0f) f->broke = 0;
        f->guarding = (f->guard > 0.0f && d < 3.6f && dot > 0.30f &&
                       (f->state == FOE_CHASE || f->state == FOE_ALERT || f->state == FOE_WINDUP));
    }
    if (f->x < -SPAN * 0.5f + 2) f->x = -SPAN * 0.5f + 2;
    if (f->x >  SPAN * 0.5f - 2) f->x =  SPAN * 0.5f - 2;
    if (f->z < -SPAN * 0.5f + 2) f->z = -SPAN * 0.5f + 2;
    if (f->z >  SPAN * 0.5f - 2) f->z =  SPAN * 0.5f - 2;
}
static void combat_update(float dt)
{
    if (hurtT > 0.0f) hurtT -= dt;
    if (msgT > 0.0f) msgT -= dt;
    arrow_update(dt);
    if (swT > 0.0f)
    {
        swT += dt;
        float a0 = swHeavy ? 0.20f : 0.07f, a1 = swHeavy ? 0.40f : 0.18f;
        if (swT >= a0 && swT <= a1)
        {
            for (int i = 0; i < FOE_N; i++)
            {
                if (swHit[i] || foe[i].state == FOE_DEAD) continue;
                float rx = foe[i].x - px, rz = foe[i].z - pz, d = sqrtf(rx * rx + rz * rz);
                if (d >= (swHeavy ? heavyReach : lightReach)) continue;
                float dot = d > 0.01f ? (rx * sinf(yaw) - rz * cosf(yaw)) / d : 1.0f;
                if (dot > (swHeavy ? 0.30f : 0.62f)) { hit_foe(i, swHeavy); swHit[i] = 1; }
            }
            if (!swHitChest && !chest.open)
            {
                float rx = chest.x - px, rz = chest.z - pz;
                if (rx * rx + rz * rz < 2.6f * 2.6f) { open_chest(); swHitChest = 1; }
            }
        }
        if (swT > (swHeavy ? heavyTime : lightTime)) swT = 0.0f;
    }
    for (int i = 0; i < FOE_N; i++) foe_update(i, dt);
    if (chest.open && chest.t < 1.0f) { chest.t += dt * 2.0f; if (chest.t > 1.0f) chest.t = 1.0f; }
}

// ------------------------------------------------------------------ mountains: a two-ridge ring that follows the camera
#define MNT 64
static s16 msx[2][MNT + 1], msz[2][MNT + 1], mpeak[2][MNT + 1], msin[MNT + 1], mcos[MNT + 1];
static void mk_mountains(void)
{
    for (int i = 0; i <= MNT; i++)
    {
        float a = i * 6.2831853f / MNT;
        msin[i] = (s16)(sinf(a) * 4096.0f); mcos[i] = (s16)(cosf(a) * 4096.0f);
        mpeak[0][i] = (s16)iv16(34.0f + 16.0f * sinf(a * 3.0f + 0.7f) + 11.0f * sinf(a * 7.0f + 2.1f));
        mpeak[1][i] = (s16)iv16(88.0f + 42.0f * sinf(a * 2.0f + 2.4f) + 22.0f * sinf(a * 5.0f + 1.1f) + 11.0f * sinf(a * 11.0f));
        if (mpeak[0][i] < iv16(10)) mpeak[0][i] = iv16(10);
        for (int r = 0; r < 2; r++)
        {
            float rad = r ? 480.0f : 380.0f;
            msx[r][i] = (s16)floattov16(sinf(a) * rad * SC);
            msz[r][i] = (s16)floattov16(-cosf(a) * rad * SC);
        }
    }
}
static void draw_mountains(void)
{
    int cy = (int)(cosf(camyaw) * 4096.0f), sy = (int)(sinf(camyaw) * 4096.0f), og = iv16(py);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_QUADS);
    for (int r = 1; r >= 0; r--)
    {
        u16 base = r ? RGB15(10, 15, 22) | BIT(15) : RGB15(5, 9, 14) | BIT(15);
        u16 cap = shade(base, 16);
        for (int i = 0; i < MNT; i++)
        {
            int facing = (mcos[i] * cy + msin[i] * sy) >> 12;      // cos(a - camyaw) * 4096
            if (facing < -1400) continue;                          // behind the camera
            glColor(base);
            glVertex3v16(msx[r][i], iv16(-6) - og, msz[r][i]);
            glVertex3v16(msx[r][i + 1], iv16(-6) - og, msz[r][i + 1]);
            glColor(cap);
            glVertex3v16(msx[r][i + 1], mpeak[r][i + 1] - og, msz[r][i + 1]);
            glVertex3v16(msx[r][i], mpeak[r][i] - og, msz[r][i]);
            polyCount++; vertCount += 4;
        }
    }
    glEnd();
}

// ------------------------------------------------------------------ terrain
static void draw_terrain(void)
{
    int py16 = iv16(py);
    int psx = (int)((px + SPAN * 0.5f) / 24.0f), psz = (int)((pz + SPAN * 0.5f) / 24.0f);
    if (psx < 0) psx = 0; if (psx > GRID - 1) psx = GRID - 1;
    if (psz < 0) psz = 0; if (psz > GRID - 1) psz = GRID - 1;
    secCount = 0;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(1));
    for (int sz = psz - radius; sz <= psz + radius; sz++)
    for (int sx = psx - radius; sx <= psx + radius; sx++)
    {
        if (sx < 0 || sz < 0 || sx >= GRID || sz >= GRID) continue;
        int ddx = sx - psx, ddz = sz - psz;
        int d = (ddx < 0 ? -ddx : ddx) > (ddz < 0 ? -ddz : ddz) ? (ddx < 0 ? -ddx : ddx) : (ddz < 0 ? -ddz : ddz);
        int stride = (d <= 1 && !coarseLod) ? 1 : 2;
        int bx = iv16(sx * 24.0f - SPAN * 0.5f) - iv16(px);
        int bz = iv16(sz * 24.0f - SPAN * 0.5f) - iv16(pz);
        int dcx = sx * 24 + 12 - (int)(px + SPAN * 0.5f), dcz = sz * 24 + 12 - (int)(pz + SPAN * 0.5f);
        int d2 = dcx * dcx + dcz * dcz;                          // no square root: 3600 = 60 m, 25600 = 160 m
        int fog = 32 - (d2 > 3600 ? (d2 - 3600) * 32 / 22000 : 0);
        if (fog > 32) fog = 32; if (fog < 0) fog = 0;
        secCount++;
        for (int j = 0; j < SECN; j += stride)
        for (int i = 0; i < SECN; i += stride)
        {
            int hx = sx * SECN + i, hz = sz * SECN + j, w = stride * 2;
            s16 h00 = H[hz * HNV + hx], h10 = H[hz * HNV + hx + w];
            s16 h01 = H[(hz + w) * HNV + hx], h11 = H[(hz + w) * HNV + hx + w];
            int slope = (h00 > h11 ? h00 - h11 : h11 - h00) + (h10 > h01 ? h10 - h01 : h01 - h10);
            int avg = (h00 + h10 + h01 + h11) >> 2, lvl = avg >> 9;   // 2 m of height per colour step
            if (lvl < 0) lvl = 0; if (lvl > 24) lvl = 24;
            int f = 31 - (slope > 120 ? 13 : slope * 13 / 120);
            u16 col = shade(gramp[lvl], f);
            if (fog < 32)
            {
                int r = ((col & 31) * fog + 19 * (32 - fog)) >> 5;
                int g = (((col >> 5) & 31) * fog + 25 * (32 - fog)) >> 5;
                int b = (((col >> 10) & 31) * fog + 31 * (32 - fog)) >> 5;
                col = RGB15(r, g, b) | BIT(15);
            }
            glColor(col);
            v16 x0 = bx + i * CSTEP, x1 = bx + (i + w) * CSTEP, z0 = bz + j * CSTEP, z1 = bz + (j + w) * CSTEP;   // 2 m cells
            s16 u0 = (s16)((sx * SECN + i) * 4), u1 = (s16)((sx * SECN + i + w) * 4);
            s16 v0 = (s16)((sz * SECN + j) * 4), v1 = (s16)((sz * SECN + j + w) * 4);
            glTexCoord2t16(u0, v0); glVertex3v16(x0, h00 - py16, z0);
            glTexCoord2t16(u0, v1); glVertex3v16(x0, h01 - py16, z1);
            glTexCoord2t16(u1, v1); glVertex3v16(x1, h11 - py16, z1);
            glTexCoord2t16(u1, v0); glVertex3v16(x1, h10 - py16, z0);
            polyCount++; vertCount += 4;
        }
    }
}

// ------------------------------------------------------------------ trees and ruins, pre-built at start
#define MAXT 720
static s16 tx[MAXT], tz[MAXT], ty[MAXT];
static u8 tsc[MAXT]; static unsigned tseed[MAXT]; static int ntree;
typedef struct { float x, z, r; } Pillar;
static const Pillar PILL_DEF[4] = { { -14, 26, 1.2f }, { 16, 20, 1.4f }, { 2, 61, 1.0f }, { -30, 44, 1.6f } };
static Pillar PILL[4];                           // copied from PILL_DEF, then moved on the level page
static unsigned hsh(int a, int b, int c)
{
    unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u + (unsigned)c * 2246822519u;
    h ^= h >> 13; h *= 1274126177u; return h ^ (h >> 16);
}
static void build_trees(void)
{
    ntree = 0;
    for (int sz = 0; sz < GRID; sz++) for (int sx = 0; sx < GRID; sx++) for (int k = 0; k < 3 && ntree < MAXT; k++)
    {
        unsigned h = hsh(sx, sz, k);
        float x = sx * 24.0f - SPAN * 0.5f + 1.5f + ((h >> 8) & 255) / 255.0f * 21.0f;
        float z = sz * 24.0f - SPAN * 0.5f + 1.5f + ((h >> 16) & 255) / 255.0f * 21.0f;
        if (gslope(x, z) > 0.9f || x * x + z * z < 120.0f) continue;
        tx[ntree] = (s16)iv16(x); tz[ntree] = (s16)iv16(z); ty[ntree] = (s16)iv16(ground(x, z));
        tsc[ntree] = (u8)(((h >> 4) & 3) + 1); tseed[ntree] = h; ntree++;
    }
}
static void draw_trees(void)
{
    int rng = radius * 24 + 12, px16 = iv16(px), pz16 = iv16(pz);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < ntree; i++)
    {
        int dx = tx[i] - px16, dz = tz[i] - pz16;
        if (dx * dx + dz * dz > (rng * VUNIT) * (rng * VUNIT)) continue;
        tree_cones(dx, ty[i] - iv16(py), dz, tsc[i] - 1, tseed[i]);
    }
    glEnd();
    glBegin(GL_QUADS);
    for (int i = 0; i < ntree; i++)
    {
        int dx = tx[i] - px16, dz = tz[i] - pz16;
        if (dx * dx + dz * dz > (rng * VUNIT) * (rng * VUNIT)) continue;
        qbox_sc((float)dx / VUNIT, (float)(ty[i] - iv16(py)) / VUNIT, (float)dz / VUNIT, 0.16f, 2.0f, 0.16f, 0.0f, 1.0f, RGB15(12, 8, 4) | BIT(15));
    }
    glEnd();
}
static s16 ring6[6][2];
static void build_ring(void)
{
    for (int a = 0; a < 6; a++)
    { ring6[a][0] = (s16)(cosf(a * 1.0472f) * 4096.0f); ring6[a][1] = (s16)(sinf(a * 1.0472f) * 4096.0f); }
}
// ------------------------------------------------------------------ the husk, its club, the chest and Ash's sword
static void draw_chest(void)
{
    float cx = chest.x - px, cz = chest.z - pz, cy = ground(chest.x, chest.z) - py;
    u16 wood = RGB15(16, 9, 4) | BIT(15), trim = RGB15(26, 20, 6) | BIT(15);
    qbox_sc(cx, cy, cz, 0.45f, 0.52f, 0.32f, 0.0f, 1.0f, wood);                  // body
    qbox_sc(cx, cy + 0.52f, cz, 0.47f, 0.07f, 0.34f, 0.0f, 1.0f, trim);          // rim
    if (chest.t < 0.05f) qbox_sc(cx, cy + 0.59f, cz, 0.46f, 0.06f, 0.33f, 0.0f, 1.0f, wood);   // closed lid
    else
    {
        float k = chest.t;
        qbox_sc(cx, cy + 0.62f + 0.28f * k, cz + 0.30f, 0.46f, 0.62f * k + 0.05f, 0.05f, 0.0f, 1.0f, wood);  // lid stands up
        qbox_sc(cx, cy + 0.92f, cz, 0.34f, 0.05f, 0.24f, 0.0f, 1.0f, trim);       // light inside
    }
}
static void barquad(float x0, float z0, float x1, float z1, float top, float bot, u16 col)
{
    glColor(col);
    glVertex3v16(floattov16(x0 * SC), floattov16(top * SC), floattov16(z0 * SC));
    glVertex3v16(floattov16(x0 * SC), floattov16(bot * SC), floattov16(z0 * SC));
    glVertex3v16(floattov16(x1 * SC), floattov16(bot * SC), floattov16(z1 * SC));
    glVertex3v16(floattov16(x1 * SC), floattov16(top * SC), floattov16(z1 * SC));
    polyCount++; vertCount += 4;
}
static void draw_foe(int i)
{
    Foe *f = &foe[i]; const FoeKind *k = &FK[f->kind];
    if (f->state == FOE_DEAD && f->t > 3.2f) return;
    float sc = k->scale, fx = f->x - px, fz = f->z - pz, fy = f->y - py;
    float s = sinf(f->yaw), c = cosf(f->yaw), bob = sinf(f->anim * 2.0f) * 0.05f * sc;
    int brute = (f->kind == FOE_BRUTE);
    u16 hide = brute ? RGB15(14, 16, 20) | BIT(15) : RGB15(11, 8, 6) | BIT(15);
    u16 rag  = brute ? RGB15(19, 8, 8) | BIT(15)   : RGB15(19, 10, 6) | BIT(15);
    u16 skin = brute ? RGB15(17, 18, 13) | BIT(15) : RGB15(13, 19, 9) | BIT(15);
    u16 eye  = brute ? RGB15(31, 22, 4) | BIT(15)  : RGB15(31, 8, 4) | BIT(15);
    u16 iron = RGB15(20, 21, 24) | BIT(15), wood = RGB15(12, 8, 4) | BIT(15);
    if (f->hurt > 0.0f) { hide = shade(hide, 27); rag = shade(rag, 27); skin = shade(skin, 27); iron = shade(iron, 27); }
    // legs, spaced across the facing direction
    qbox_sc(fx + c * 0.17f * sc, fy, fz - s * 0.17f * sc, 0.11f * sc, 0.55f * sc, 0.12f * sc, s, c, hide);
    qbox_sc(fx - c * 0.17f * sc, fy, fz + s * 0.17f * sc, 0.11f * sc, 0.55f * sc, 0.12f * sc, s, c, hide);
    // body, head, two eyes, two horns
    qbox_sc(fx, fy + 0.48f * sc + bob, fz, 0.30f * sc, 0.72f * sc, 0.24f * sc, s, c, rag);
    qbox_sc(fx + s * 0.06f * sc, fy + 1.28f * sc + bob, fz - c * 0.06f * sc, 0.19f * sc, 0.26f * sc, 0.19f * sc, s, c, skin);
    qbox_sc(fx + c * 0.09f * sc + s * 0.19f * sc, fy + 1.36f * sc + bob, fz - s * 0.09f * sc - c * 0.19f * sc, 0.045f * sc, 0.05f * sc, 0.03f * sc, s, c, eye);
    qbox_sc(fx - c * 0.09f * sc + s * 0.19f * sc, fy + 1.36f * sc + bob, fz + s * 0.09f * sc - c * 0.19f * sc, 0.045f * sc, 0.05f * sc, 0.03f * sc, s, c, eye);
    qbox_sc(fx + c * 0.12f * sc, fy + 1.54f * sc + bob, fz - s * 0.12f * sc, 0.04f * sc, 0.14f * sc, 0.04f * sc, s, c, hide);
    qbox_sc(fx - c * 0.12f * sc, fy + 1.54f * sc + bob, fz + s * 0.12f * sc, 0.04f * sc, 0.14f * sc, 0.04f * sc, s, c, hide);
    if (brute)
    {
        // iron plate on the chest, a plate on each shoulder, and a hammer
        qbox_sc(fx + s * 0.24f * sc, fy + 0.50f * sc + bob, fz - c * 0.24f * sc, 0.30f * sc, 0.60f * sc, 0.04f * sc, s, c, iron);
        qbox_sc(fx + c * 0.30f * sc, fy + 1.10f * sc + bob, fz - s * 0.30f * sc, 0.10f * sc, 0.16f * sc, 0.14f * sc, s, c, iron);
        qbox_sc(fx - c * 0.30f * sc, fy + 1.10f * sc + bob, fz + s * 0.30f * sc, 0.10f * sc, 0.16f * sc, 0.14f * sc, s, c, iron);
        float ha = f->yaw + (f->state == FOE_WINDUP ? -1.2f : (f->state == FOE_RECOVER ? 0.8f : 0.0f));
        float hs = sinf(ha), hc = cosf(ha);
        qbox_sc(fx + hs * 0.68f, fy + 1.0f + bob, fz - hc * 0.68f, 0.06f, 0.06f, 0.28f, hs, -hc, wood);
        qbox_sc(fx + hs * 1.00f, fy + 1.0f + bob, fz - hc * 1.00f, 0.17f, 0.17f, 0.17f, hs, -hc, iron);
        // shield guard: a plate held in front while it blocks
        if (f->guarding)
            qbox_sc(fx + s * 0.56f * sc, fy + 0.30f * sc + bob, fz - c * 0.56f * sc, 0.36f * sc, 0.78f * sc, 0.05f * sc, s, c, iron);
    }
    else if (k->ranged)
    {
        // a bow held out front, drawn back in the wind-up, plus one arrow in the hand
        float bend = (f->state == FOE_WINDUP) ? 0.0f : 0.20f;
        qbox_sc(fx + s * 0.40f * sc, fy + 0.75f * sc + bob, fz - c * 0.40f * sc, 0.035f * sc, 0.62f * sc, 0.035f * sc, s, c, wood);
        qbox_sc(fx + c * 0.14f * sc + s * (0.40f - bend) * sc, fy + 0.98f * sc + bob, fz - s * 0.14f * sc - c * (0.40f - bend) * sc, 0.30f * sc, 0.02f * sc, 0.02f * sc, s, c, wood);
        if (f->state == FOE_WINDUP)
            qbox_sc(fx + s * 0.55f * sc, fy + 1.02f * sc + bob, fz - c * 0.55f * sc, 0.012f * sc, 0.012f * sc, 0.34f * sc, s, c, iron);
    }
    else
    {
        // club: raised in the wind-up, down in the recovery
        float ca = f->yaw + (f->state == FOE_WINDUP ? -1.1f : (f->state == FOE_RECOVER ? 0.7f : 0.0f));
        float cs = sinf(ca), cc = cosf(ca);
        qbox_sc(fx + cs * 0.55f, fy + 0.95f + bob, fz - cc * 0.55f, 0.05f, 0.05f, 0.26f, cs, -cc, wood);
        qbox_sc(fx + cs * 0.85f, fy + 0.95f + bob, fz - cc * 0.85f, 0.10f, 0.10f, 0.14f, cs, -cc, hide);
    }
    // health bar over its head, turned to face the camera; the brute also shows how much guard is left
    if (f->state != FOE_DEAD)
    {
        float bw = 0.62f * sc, ux = cosf(camyaw), uz = sinf(camyaw);
        float top = fy + 1.88f * sc, bot = top - 0.11f;
        float x0 = fx - ux * bw, z0 = fz - uz * bw, x1 = fx + ux * bw, z1 = fz + uz * bw;
        barquad(x0, z0, x1, z1, top, bot, RGB15(3, 3, 4) | BIT(15));
        float kk = (float)f->hp / (float)k->maxhp;
        float ex = x0 + (x1 - x0) * 0.96f * kk, ez = z0 + (z1 - z0) * 0.96f * kk;
        barquad(x0, z0, ex, ez, top - 0.02f, bot + 0.02f, brute ? RGB15(22, 27, 31) | BIT(15)
            : (k->ranged ? RGB15(11, 24, 13) | BIT(15) : RGB15(29, 7, 5) | BIT(15)));
        if (k->blocks && f->guard < 99.5f)
        {
            float gt = bot - 0.03f, gb = gt - 0.06f, g = f->guard / 100.0f;
            barquad(x0, z0, x1, z1, gt, gb, RGB15(3, 3, 4) | BIT(15));
            float gx = x0 + (x1 - x0) * 0.96f * g, gz = z0 + (z1 - z0) * 0.96f * g;
            barquad(x0, z0, gx, gz, gt - 0.01f, gb + 0.01f, RGB15(12, 26, 28) | BIT(15));
        }
    }
}
static void draw_sword(void)
{
    float a = yaw + sw_angle(), s = sinf(a), c = cosf(a);
    float hand = 0.36f, blade = 0.45f, y = 0.95f;
    u16 steel = RGB15(26, 27, 29) | BIT(15), grip = RGB15(10, 6, 4) | BIT(15), gold = RGB15(26, 20, 8) | BIT(15);
    qbox_sc(s * hand, y, -c * hand, 0.05f, 0.05f, 0.05f, s, -c, grip);                              // hand and grip
    qbox_sc(s * (hand + 0.06f), y - 0.01f, -c * (hand + 0.06f), 0.14f, 0.04f, 0.04f, s, -c, gold);  // guard
    qbox_sc(s * (hand + 0.06f + blade), y, -c * (hand + 0.06f + blade), 0.045f, 0.05f, blade, s, -c, steel);
}
static void draw_arrows(void)
{
    for (int i = 0; i < ARROW_N; i++)
    {
        Arrow *a = &arrow[i];
        if (!a->live) continue;
        float ay = atan2f(a->vx, -a->vz), s = sinf(ay), c = cosf(ay);
        qbox_sc(a->x - px, a->y - py, a->z - pz, 0.012f, 0.012f, 0.30f, s, -c, RGB15(24, 20, 12) | BIT(15));
    }
}

static void draw_fire(void)
{
    float cx = fire.x - px, cz = fire.z - pz, cy = ground(fire.x, fire.z) - py;
    u16 log = RGB15(9, 5, 3) | BIT(15);
    qbox_sc(cx, cy + 0.02f, cz, 0.55f, 0.11f, 0.13f, 0.5f, 0.866f, log);
    qbox_sc(cx, cy + 0.02f, cz, 0.13f, 0.11f, 0.55f, 0.866f, 0.5f, log);
    int fl = (frames >> 1) & 3;
    qbox_sc(cx, cy + 0.12f, cz, 0.18f + fl * 0.02f, 0.34f + fl * 0.07f, 0.18f, 0.0f, 1.0f,
            fl > 1 ? RGB15(31, 20, 4) | BIT(15) : RGB15(31, 28, 12) | BIT(15));
    qbox_sc(cx, cy + 0.10f, cz, 0.30f, 0.10f, 0.30f, 0.0f, 1.0f, RGB15(31, 10, 2) | BIT(15));
}
static void draw_shrine(void)
{
    float cx = shrine.x - px, cz = shrine.z - pz, cy = ground(shrine.x, shrine.z) - py;
    u16 stone = RGB15(16, 17, 18) | BIT(15), stone2 = RGB15(11, 12, 13) | BIT(15);
    u16 glow = shrine.done ? (RGB15(8, 26, 30) | BIT(15)) : (RGB15(31, 16, 4) | BIT(15));
    qbox_sc(cx, cy, cz, 1.60f, 0.25f, 1.60f, 0.0f, 1.0f, stone2);              // base slab
    qbox_sc(cx, cy + 0.25f, cz, 1.15f, 0.35f, 1.15f, 0.0f, 1.0f, stone);       // the pad to stand on
    qbox_sc(cx, cy + 0.60f, cz, 0.22f, 1.30f, 0.22f, 0.0f, 1.0f, stone);       // pedestal
    qbox_sc(cx, cy + 1.90f, cz, 0.34f, 0.20f, 0.34f, 0.0f, 1.0f, glow);       // orange until cleared, teal after
}
static void draw_tower(void)
{
    float cx = tower.x - px, cz = tower.z - pz, cy = ground(tower.x, tower.z) - py;
    u16 stone = RGB15(13, 14, 16) | BIT(15), band = RGB15(19, 20, 22) | BIT(15);
    u16 light = tower.done ? (RGB15(31, 22, 6) | BIT(15)) : (RGB15(12, 9, 6) | BIT(15));
    qbox_sc(cx, cy, cz, 1.25f, 0.60f, 1.25f, 0.0f, 1.0f, stone);
    qbox_sc(cx, cy + 0.60f, cz, 0.75f, 12.0f, 0.75f, 0.0f, 1.0f, stone);
    for (int i = 0; i < 4; i++) qbox_sc(cx, cy + 1.60f + i * 2.9f, cz, 0.85f, 0.22f, 0.85f, 0.0f, 1.0f, band);
    qbox_sc(cx, cy + 12.60f, cz, 0.90f, 0.70f, 0.90f, 0.0f, 1.0f, light);
}
// The things Steve left behind. They are only missions for Stevie; for Ash they are just things in the grass.
static void draw_tokens(void)
{
    float cx, cz, cy;
    cx = lantern.x - px; cz = lantern.z - pz; cy = ground(lantern.x, lantern.z) - py;
    qbox_sc(cx, cy, cz, 0.07f, 1.05f, 0.07f, 0.0f, 1.0f, RGB15(9, 7, 5) | BIT(15));
    qbox_sc(cx, cy + 1.05f, cz, 0.16f, 0.24f, 0.16f, 0.0f, 1.0f,
            lantern.found ? (RGB15(12, 12, 10) | BIT(15)) : (RGB15(31, 26, 10) | BIT(15)));
    cx = coat.x - px; cz = coat.z - pz; cy = ground(coat.x, coat.z) - py;
    qbox_sc(cx, cy + 0.04f, cz, 0.42f, 0.12f, 0.30f, 0.30f, 0.953f,
            coat.found ? (RGB15(12, 9, 7) | BIT(15)) : (RGB15(21, 12, 8) | BIT(15)));
    cx = letter.x - px; cz = letter.z - pz; cy = ground(letter.x, letter.z) - py;
    qbox_sc(cx, cy + 0.02f, cz, 0.20f, 0.03f, 0.14f, 0.20f, 0.98f,
            letter.found ? (RGB15(14, 13, 11) | BIT(15)) : (RGB15(29, 27, 22) | BIT(15)));
}
// Steve is only half there: drawn in its own polygon batch at low alpha, and it bobs, so it reads as a ghost.
static void draw_steve(void)
{
    float cx = ghostX - px, cz = ghostZ - pz, cy = ground(ghostX, ghostZ) - py;
    float bob = sinf(frames * 0.06f) * 0.10f;
    u16 pale = RGB15(22, 27, 31) | BIT(15), robe = RGB15(16, 21, 26) | BIT(15);
    qbox_sc(cx, cy + 0.02f + bob, cz, 0.30f, 0.22f, 0.20f, 0.0f, 1.0f, robe);          // robe hem
    qbox_sc(cx, cy + 0.62f + bob, cz, 0.26f, 0.90f, 0.18f, 0.0f, 1.0f, robe);          // robe
    qbox_sc(cx - 0.19f, cy + 0.80f + bob, cz, 0.07f, 0.50f, 0.09f, 0.0f, 1.0f, robe);  // arms
    qbox_sc(cx + 0.19f, cy + 0.80f + bob, cz, 0.07f, 0.50f, 0.09f, 0.0f, 1.0f, robe);
    qbox_sc(cx, cy + 1.18f + bob, cz, 0.14f, 0.24f, 0.14f, 0.0f, 1.0f, pale);          // head
    qbox_sc(cx, cy + 1.44f + bob, cz, 0.24f, 0.04f, 0.24f, 0.0f, 1.0f, robe);          // hat brim
    qbox_sc(cx, cy + 1.52f + bob, cz, 0.12f, 0.14f, 0.12f, 0.0f, 1.0f, robe);          // hat
}
static void draw_ruins_and_player(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_TRIANGLES);
    glColor(RGB15(16, 16, 14) | BIT(15));
    for (int i = 0; i < 4; i++)
    {
        const Pillar *p = &PILL[i]; float gy = ground(p->x, p->z);
        int bx = iv16(p->x - px), bz = iv16(p->z - pz), rr = (int)(p->r * VUNIT);
        for (int a = 0; a < 6; a++)
        {
            int b = (a + 1) % 6;
            int x0 = bx + (int)((long)ring6[a][0] * rr / 4096), z0 = bz + (int)((long)ring6[a][1] * rr / 4096);
            int x1 = bx + (int)((long)ring6[b][0] * rr / 4096), z1 = bz + (int)((long)ring6[b][1] * rr / 4096);
            glVertex3v16(x0, iv16(gy + 7.0f) - iv16(py), z0);
            glVertex3v16(x0, iv16(gy) - iv16(py), z0);
            glVertex3v16(x1, iv16(gy) - iv16(py), z1);
            polyCount++; vertCount += 3;
            glVertex3v16(x0, iv16(gy + 7.0f) - iv16(py), z0);
            glVertex3v16(x1, iv16(gy) - iv16(py), z1);
            glVertex3v16(x1, iv16(gy + 7.0f) - iv16(py), z1);
            polyCount++; vertCount += 3;
        }
    }
    glEnd();
    glBegin(GL_QUADS);
    for (int i = 0; i < 4; i++)
        qbox_sc(PILL[i].x - px, ground(PILL[i].x, PILL[i].z) + 6.9f - py, PILL[i].z - pz, PILL[i].r * 1.2f, 0.35f, PILL[i].r * 1.2f, 0.2955f, 0.9553f, RGB15(14, 15, 16) | BIT(15));
    draw_chest();
    draw_tokens();
    draw_fire();
    draw_shrine();
    draw_tower();
    for (int i = 0; i < FOE_N; i++) draw_foe(i);
    draw_arrows();
    draw_sword();
    person(0.0f, 0.0f, 0.0f, yaw, 1.0f, anim, gliding);
    glEnd();
    if (ghostStage > 0)
    {
        glPolyFmt(POLY_ALPHA(13) | POLY_CULL_NONE | POLY_ID(2));
        glBegin(GL_QUADS);
        draw_steve();
        glEnd();
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    }
}

// ------------------------------------------------------------------ touch screen
static u16 botb[256 * 192], *botv, *fbp;
static void px2(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) fbp[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px2(i, j, c); }
static void text(int x, int y, const char *s, u16 c)
{
    for (; *s; s++, x += 6)
    {
        int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch <= 32 || ch > 127) continue;
        const u8 *g = font_bin + (ch - 32) * 64;
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++)
            if (g[j * 8 + i]) { int X = x + i, Y = y + j; if ((unsigned)X < 256 && (unsigned)Y < 192) fbp[Y * 256 + X] = c; }
    }
}
static void hud(void)
{
    char b[80];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15), gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15);
    const u16 grn = RGB15(10, 26, 10) | BIT(15), red = RGB15(28, 8, 8) | BIT(15);
    fbp = botb; rect(0, 0, 256, 192, bg);
    text(6, 4, "LEGEND OF STEVIE", gold);
    text(6, 14, "PROTO A+B+C: HUSK BRUTE ARCHER", gr);
    sprintf(b, "FPS %d.%d   EMU FRAME %d.%d MS (NOT DS)", fps10 / 10, fps10 % 10, msEmu / 10, msEmu % 10); text(6, 28, b, wh);
    sprintf(b, "POLYS %d  VERTS %d  SECTORS %d", polyCount, vertCount, secCount); text(6, 40, b, wh);
    sprintf(b, "GEOM LOAD %d%% OF DS LIMIT AT 60 FPS", vertCount * 60 / (VERTS_PER_SEC / 100)); text(6, 50, b, vertCount * 60 / (VERTS_PER_SEC / 100) > 100 ? red : gr);
    text(6, 62, "STAMINA", gr); rect(64, 62, 120, 6, RGB15(4, 4, 6) | BIT(15));
    rect(64, 62, (int)(120 * stamina / staminaMax), 6, stamina > staminaMax * 0.25f ? grn : red);
    sprintf(b, "%d", (int)(stamina + 0.5f)); text(188, 62, b, stamina > staminaMax * 0.25f ? wh : red);
    sprintf(b, "X %d  Z %d  Y %d  %s%s", (int)px, (int)pz, (int)py, climbing ? "CLIMB " : "", onground ? "GROUND" : "AIR");
    text(6, 72, b, gr);
    int mx = 6, my = 86, ms = 4;
    for (int sz = 0; sz < GRID; sz++) for (int sx = 0; sx < GRID; sx++)
    {
        int ddx = sx - (int)((px + SPAN * 0.5f) / 24.0f), ddz = sz - (int)((pz + SPAN * 0.5f) / 24.0f);
        int d = (ddx < 0 ? -ddx : ddx) > (ddz < 0 ? -ddz : ddz) ? (ddx < 0 ? -ddx : ddx) : (ddz < 0 ? -ddz : ddz);
        rect(mx + sx * ms, my + sz * ms, ms - 1, ms - 1, d <= radius ? RGB15(8, 22, 9) | BIT(15)
            : (tower.done ? RGB15(5, 13, 7) | BIT(15) : RGB15(4, 7, 5) | BIT(15)));
    }
    rect(mx + (int)((px + SPAN * 0.5f) / 24.0f) * ms, my + (int)((pz + SPAN * 0.5f) / 24.0f) * ms, 3, 3, RGB15(31, 31, 31) | BIT(15));
    text(78, 86, texFail ? "TEXTURE FAILED" : (tower.done ? "MAP KNOWN - TOWER ACTIVE" : "GREEN = STREAMED SECTORS"),
         texFail ? red : (tower.done ? gold : gr));

    sprintf(b, "RADIUS %d %s  X ON LEVEL", radius, coarseLod ? "COARSE" : "FINE"); text(78, 94, b, wh);
    rect(196, 1, 56, 12, RGB15(7, 9, 8) | BIT(15));
    rect(196, 1, 56, 1, gr); rect(196, 12, 56, 1, gr); rect(196, 1, 1, 12, gr); rect(251, 1, 1, 12, gr);
    text(209, 3, "LEVEL", wh);
    rect(196, 15, 56, 12, RGB15(7, 9, 8) | BIT(15));
    rect(196, 15, 56, 1, gr); rect(196, 26, 56, 1, gr); rect(196, 15, 1, 12, gr); rect(251, 15, 1, 12, gr);
    text(212, 17, "TUNE", wh);
    text(78, 102, paused ? "PAUSED" : (blocking ? "SHIELD UP" : "RUNNING"), paused ? gold : grn);
    sprintf(b, "%s HP %d/%d", hero ? "STEVIE" : "ASH", (int)(hp + 0.5f), (int)(maxhp + 0.5f)); text(78, 112, b, wh);
    rect(78, 121, 172, 6, RGB15(4, 4, 6) | BIT(15));
    rect(78, 121, (int)(172 * hp / maxhp), 6, hp > maxhp * 0.3f ? grn : red);
    sprintf(b, "HUSK   %d/%d  %s", foe[0].hp, FK[0].maxhp, foe_state(0)); text(78, 130, b, wh);
    sprintf(b, "BRUTE  %d/%d  %s", foe[1].hp, FK[1].maxhp, foe_state(1)); text(78, 139, b, RGB15(30, 24, 10) | BIT(15));
    sprintf(b, "ARCHER %d/%d  %s", foe[2].hp, FK[2].maxhp, foe_state(2)); text(78, 148, b, RGB15(12, 26, 12) | BIT(15));
    sprintf(b, "KILLS %d   SWORD %d/%d", kills, dur, (int)wearMax); text(78, 157, b, broken ? red : gr);
    if (talkOn)
    {
        // Steve's ghost stands in front of you: his lines take the bottom of the panel, A turns the page.
        const char *line = ghostStage == 2 ? STEVE_LOVE[talkLine % STEVE_LOVE_N] : STEVE_HINT[talkLine % STEVE_HINT_N];
        rect(6, 144, 244, 34, RGB15(5, 8, 11) | BIT(15));
        rect(6, 144, 244, 1, RGB15(20, 26, 30) | BIT(15));
        text(10, 150, line, RGB15(22, 28, 31) | BIT(15));
        text(10, 164, ghostStage == 2 ? "A NEXT   YOU AND STEVE" : "A NEXT   WALK AWAY TO FIGHT", gr);
    }
    else text(78, 166, msg && msgT > 0.0f ? msg
        : (broken ? "SWORD BROKEN - GO TO THE CHEST" : mission_now()), gold);
    text(6, 174, "PAD MOVE B JUMP X RUN Y SHIELD-GLIDE", gr);
    text(6, 184, "A SWORD L/R CAM START PAUSE SELECT PAGE", gr);
}

// ------------------------------------------------------------------ game step
static void step(float dt)
{
    scanKeys(); u32 kh = keysHeld(), kd = keysDown();
    // The custom ARM7 (ds/arm7) publishes X, Y and the pen in the shared mailbox, not in libnds's key word, so
    // keysHeld() never carries them. Read the same word the other engines read, or the run key, the shield and the
    // stylus do nothing. 0xFFFF is the fill the ARM7 writes before its first poll.
    Mailbox *mb = MAILBOX;
    static u32 kxWas;
    u32 kx = (mb->magic == MB_MAGIC_ARM7 && mb->frame7) ? (u32)(mb->keyxy & (KEY_X | KEY_Y | KEY_TOUCH)) : 0;
    kh |= kx; kd |= (kx & ~kxWas); kxWas = kx;
    touchPosition t = { mb->px, mb->py, mb->rawx, mb->rawy };
    dbgX = t.px; dbgY = t.py; dbgK = kh;
    static int lx = -1, ly = -1, drag, penWas;
    static int aWas; static float aHold;

    if (kd & KEY_SELECT) { page_cycle(); blocking = 0; }
    // Take the pen bit straight from the mailbox. The merged key word above carries it too, but the ARM7's
    // frame counter starts late here, and a tap must not wait for it; 0xFFFF is the fill before the first poll.
    int pen = ((mb->keyxy & KEY_TOUCH) && mb->keyxy != 0xFFFF) ? 1 : 0;
    int tabHit = pen && t.px >= 196 && t.px <= 252 && t.py >= 1 && t.py <= 13;
    int tabTune = pen && t.px >= 196 && t.px <= 252 && t.py >= 15 && t.py <= 27;
    if (pen && !penWas && tabHit) { page = 1; blocking = 0; }    // the LEVEL tab on the panel is a touch button too
    if (pen && !penWas && tabTune) { page = 2; blocking = 0; }   // and so is TUNE
    if (pen && !penWas) drag = 1;
    if (pen)
    {
        if (drag && page == 0 && !tabHit && !tabTune && lx >= 0) { camyaw += (t.px - lx) * 0.012f; campitch -= (t.py - ly) * 0.008f; }
        lx = t.px; ly = t.py;
    }
    else lx = ly = -1;
    penWas = pen;
    if (kd & KEY_START) paused ^= 1;
    if (paused) return;
    {
        float nd = 1e9f;                        // the boss track comes in when an enemy is on Ash
        for (int i = 0; i < FOE_N; i++)
        {
            if (foe[i].state == FOE_DEAD) continue;
            float ddx = foe[i].x - px, ddz = foe[i].z - pz, dd = ddx * ddx + ddz * ddz;
            if (dd < nd) nd = dd;
        }
        music_fight(nd < 9.0f * 9.0f);      // close enough that the fight has started, not just in sight
    }

    if (hp <= 0.0f)                                   // down: no control for a moment, then back at the start
    {
        deadT -= dt; anim += dt * 2.0f;
        if (swT > 0.0f) swT = 0.0f;
        combat_update(dt);
        if (deadT <= 0.0f)
        { px = spawnX; pz = spawnZ; py = ground(px, pz); vy = 0; onground = 1; hp = maxhp; stamina = staminaMax;
          dur = (int)wearMax; broken = 0; }   // going down is a reset: full health and a fresh sword, at the spawn marker
        return;
    }
    if (page == 1)
    {
        level_input(dt, kh, kd, t, pen);
        combat_update(dt);                        // the fight keeps running, so a moved post or prop is seen at once
        landmarks_update(dt);                     // and so does a shrine or a tower Ash was just put beside
        story_update(dt);                         // and a moved lantern or ghost counts for the mission the moment it moves
        return;
    }
    if (page == 2)
    {
        tune_input(dt, kh, kd);
        combat_update(dt);                        // a changed number is in the fight on the next swing
        return;
    }

    // Y is the shield on the ground and the paraglider in the air. A raised shield spends stamina slowly.
    blocking = ((kh & KEY_Y) && onground && swT <= 0.0f && hp > 0.0f && stamina > 2.0f) ? 1 : 0;
    if (blocking) { stamina -= shieldDrain * dt; if (stamina < 0.0f) stamina = 0.0f; }

    // A is the sword: a tap swings light, holding it and letting go swings heavy. With Steve in front of you A turns
    // the page of his dialogue instead, so the ghost never makes the sword swing at nothing.
    if (talkOn && (kd & KEY_A)) talkLine++;
    if ((kh & KEY_A) && !talkOn) { if (!aWas) aHold = 0.0f; aHold += dt; }
    else { if (aWas && !talkOn) start_swing(aHold >= 0.26f); aHold = 0.0f; }
    aWas = (kh & KEY_A) ? 1 : 0;

    if (kh & KEY_L) camyaw -= 0.045f;
    if (kh & KEY_R) camyaw += 0.045f;
    if (campitch < 0.06f) campitch = 0.06f;
    if (campitch > 1.1f) campitch = 1.1f;

    float fx = sinf(camyaw), fz = -cosf(camyaw), rx = cosf(camyaw), rz = sinf(camyaw);
    float mf = 0, mr = 0;
    if (kh & KEY_UP) mf += 1;
    if (kh & KEY_DOWN) mf -= 1;
    if (kh & KEY_RIGHT) mr += 1;
    if (kh & KEY_LEFT) mr -= 1;
    int moving = (mf != 0 || mr != 0);
    float len = sqrtf(mf * mf + mr * mr); if (len > 0) { mf /= len; mr /= len; }
    float slope = gslope(px, pz);
    climbing = moving && slope > 1.2f && stamina > 1.0f;         // steep ground is climbed automatically now
    float speed = (kh & KEY_X) ? runSpd : walkSpd;
    if (swT > 0.0f) speed *= 0.35f;                             // a swing slows Ash down
    if (blocking) speed *= 0.35f;                                // so does a raised shield
    if (climbing) { speed *= 0.55f; stamina -= 18.0f * dt; }
    else if (slope > 1.4f) speed *= 0.6f;                       // steep ground is slow, not a wall
    float dx = (fx * mf + rx * mr) * speed * dt, dz = (fz * mf + rz * mr) * speed * dt;
    px += dx; pz += dz;
    if (px < -SPAN * 0.5f + 2) px = -SPAN * 0.5f + 2;
    if (px > SPAN * 0.5f - 2) px = SPAN * 0.5f - 2;
    if (pz < -SPAN * 0.5f + 2) pz = -SPAN * 0.5f + 2;
    if (pz > SPAN * 0.5f - 2) pz = SPAN * 0.5f - 2;
    for (int i = 0; i < 4; i++)
    {
        float ddx = px - PILL[i].x, ddz = pz - PILL[i].z, d = sqrtf(ddx * ddx + ddz * ddz), rr = PILL[i].r + 0.4f;
        if (d < rr && d > 0.001f) { px = PILL[i].x + ddx / d * rr; pz = PILL[i].z + ddz / d * rr; }
    }
    {
        for (int i = 0; i < FOE_N; i++)
        {
            if (foe[i].state == FOE_DEAD) continue;
            float ddx = px - foe[i].x, ddz = pz - foe[i].z, d = sqrtf(ddx * ddx + ddz * ddz), rr = FK[foe[i].kind].rad + 0.35f;
            if (d < rr && d > 0.001f) { px = foe[i].x + ddx / d * rr; pz = foe[i].z + ddz / d * rr; }
        }
        float ddx = px - chest.x, ddz = pz - chest.z, d = sqrtf(ddx * ddx + ddz * ddz), rr = 0.62f + 0.35f;
        if (d < rr && d > 0.001f) { px = chest.x + ddx / d * rr; pz = chest.z + ddz / d * rr; }
    }
    take_sword();
    landmarks_update(dt);
    story_update(dt);
    if (onground) py = ground(px, pz);
    if (moving) { anim += dt * (speed > 6.0f ? 13.0f : 8.0f); if (swT <= 0.0f) yaw = atan2f(dx, -dz); }

    if ((kd & KEY_B) && onground) { vy = jumpV; onground = 0; }
    gliding = (!onground && (kh & KEY_Y) && stamina > 1.0f && vy < 2.0f);
    if (gliding) { vy -= 2.4f * dt; stamina -= 7.0f * dt; if (vy < -2.4f) vy = -2.4f; }
    else vy -= 22.0f * dt;
    py += vy * dt;
    float gy = ground(px, pz);
    if (py <= gy) { py = gy; vy = 0; onground = 1; } else onground = 0;
    if (onground && !climbing && stamina < staminaMax) { stamina += 22.0f * dt; if (stamina > staminaMax) stamina = staminaMax; }
    // A raised shield turns Ash toward the nearest enemy, so the body behind the shield is the one about to swing.
    // The old test compared a squared distance with 20, so it only turned him inside 4.5 m and walked into blows
    // with his side open; an arrow is only faced when no enemy is left to face.
    if (blocking)
    {
        float best = 1e9f, tx = px, tz = pz; int have = 0;
        for (int i = 0; i < FOE_N; i++)
        {
            if (foe[i].state == FOE_DEAD) continue;
            float ddx = foe[i].x - px, ddz = foe[i].z - pz, dd = ddx * ddx + ddz * ddz;
            if (dd >= best) continue;
            best = dd; tx = foe[i].x; tz = foe[i].z; have = 1;
        }
        if (!have)
            for (int i = 0; i < ARROW_N; i++)
            {
                Arrow *a = &arrow[i];
                if (!a->live) continue;
                float ddx = a->x - px, ddz = a->z - pz, dd = ddx * ddx + ddz * ddz;
                if (dd >= best) continue;
                best = dd; tx = a->x; tz = a->z; have = 1;
            }
        if (have) yaw = atan2f(tx - px, -(tz - pz));
    }
    combat_update(dt);
}

// ------------------------------------------------------------------ render
static void render(void)
{
    polyCount = vertCount = 0;
    glClearColor(19, 25, 31, 31); glClearPolyID(63); glClearDepth(0x7FFF);
    float cp = cosf(campitch), sp = sinf(campitch), dist = 6.5f;
    float ex = px - sinf(camyaw) * dist * cp, ez = pz + cosf(camyaw) * dist * cp;
    float ey = py + EYE + dist * sp + 1.1f;
    float cg = ground(ex, ez) + 1.3f;   if (ey < cg) ey = cg;      // never let a hill swallow the camera

    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(70, 256.0f / 192.0f, 0.012f, 20.0f);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    // The world is drawn relative to Ash (x/z minus his position, y minus his height), so the camera sits at
    // its offset from him and looks at the origin. Absolute world coordinates would overflow 20.12 fixed point.
    gluLookAt((ex - px) * SC, (ey - py) * SC, (ez - pz) * SC, 0.0f, EYE * SC, 0.0f, 0.0f, 1.0f, 0.0f);

    draw_mountains();
    if (grassTex) { glEnable(GL_TEXTURE_2D); glBindTexture(0, grassTex); }
    glBegin(GL_QUADS); draw_terrain(); glEnd();
    glDisable(GL_TEXTURE_2D);
    draw_trees();
    draw_ruins_and_player();
    glFlush(0);
}

// ------------------------------------------------------------------ level page
// SELECT swaps the bottom screen to a top-down map. The pad, or the stylus, moves one marker at a time: the spawn
// point, the nine patrol posts, the chest and the four stone props. Each move writes the same value the game reads
// every frame, so the 3D view behind the page changes at once and the enemies walk to their new posts.
// 0 spawn, 1..9 posts, 10 chest, 11..14 props
#define SEL_N (1 + FOE_N * FOE_POSTS + 1 + 4 + 7)   // 15 fire, 16 shrine, 17 tower, 18 lantern, 19 coat, 20 letter, 21 ghost
#define MAP_X 6
#define MAP_Y 14
#define MAP_W 168
#define MAP_H 168
#define MAP_SPAN 120.0f                          // the map shows 120 m around Ash, not the whole 384 m world
static int map_rawx(float wx) { return MAP_X + (int)((wx - px + MAP_SPAN * 0.5f) * ((float)MAP_W / MAP_SPAN)); }
static int map_rawy(float wz) { return MAP_Y + (int)((wz - pz + MAP_SPAN * 0.5f) * ((float)MAP_H / MAP_SPAN)); }
// a marker outside the window stays on the edge, so it can still be picked and pulled back in
static int map_sx(float wx) { int v = map_rawx(wx); return v < MAP_X ? MAP_X : (v > MAP_X + MAP_W - 1 ? MAP_X + MAP_W - 1 : v); }
static int map_sy(float wz) { int v = map_rawy(wz); return v < MAP_Y ? MAP_Y : (v > MAP_Y + MAP_H - 1 ? MAP_Y + MAP_H - 1 : v); }
static float map_wx(int sx) { return px - MAP_SPAN * 0.5f + (sx - MAP_X) * (MAP_SPAN / (float)MAP_W); }
static float map_wz(int sy) { return pz - MAP_SPAN * 0.5f + (sy - MAP_Y) * (MAP_SPAN / (float)MAP_H); }
static void marker_get(int s, float *x, float *z)
{
    if (s <= 0) { *x = spawnX; *z = spawnZ; return; }
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS, p = (s - 1) % FOE_POSTS; *x = POST[i][p][0]; *z = POST[i][p][1]; return; }
    if (s == FOE_N * FOE_POSTS + 1) { *x = chest.x; *z = chest.z; return; }
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k < 4) { *x = PILL[k].x; *z = PILL[k].z; return; }
    if (k == 4) { *x = fire.x;   *z = fire.z;   return; }
    if (k == 5) { *x = shrine.x; *z = shrine.z; return; }
    if (k == 6) { *x = tower.x;  *z = tower.z;  return; }
    if (k == 7) { *x = lantern.x; *z = lantern.z; return; }
    if (k == 8) { *x = coat.x;    *z = coat.z;    return; }
    if (k == 9) { *x = letter.x;  *z = letter.z;  return; }
    *x = ghostX; *z = ghostZ;
}
static void marker_set(int s, float x, float z)
{
    svDirty = 1;                                  // the save file keeps the new place
    if (x < -SPAN * 0.5f + 3) x = -SPAN * 0.5f + 3;
    if (x >  SPAN * 0.5f - 3) x =  SPAN * 0.5f - 3;
    if (z < -SPAN * 0.5f + 3) z = -SPAN * 0.5f + 3;
    if (z >  SPAN * 0.5f - 3) z =  SPAN * 0.5f - 3;
    if (s <= 0) { spawnX = x; spawnZ = z; return; }
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS, p = (s - 1) % FOE_POSTS; POST[i][p][0] = x; POST[i][p][1] = z; return; }
    if (s == FOE_N * FOE_POSTS + 1) { chest.x = x; chest.z = z; return; }
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k < 4) { PILL[k].x = x; PILL[k].z = z; return; }
    if (k == 4) { fire.x = x;   fire.z = z;   return; }
    if (k == 5) { shrine.x = x; shrine.z = z; return; }
    if (k == 6) { tower.x = x;  tower.z = z;  return; }
    if (k == 7) { lantern.x = x; lantern.z = z; return; }
    if (k == 8) { coat.x = x;    coat.z = z;    return; }
    if (k == 9) { letter.x = x;  letter.z = z;  return; }
    ghostX = x; ghostZ = z;
}
// The map and the tune page are the editor; a save file is what makes an edit stick. Closing a page writes the save
// when a page changed anything.
static void page_close(void) { if (svDirty) sv_save(); page = 0; }
static void page_cycle(void)
{
    int next = (page + 1) % 4;
    if (page != 0 && svDirty) sv_save();
    page = next;
}
static void marker_reset(int s)
{
    if (s <= 0) { spawnX = 0.0f; spawnZ = 18.0f; return; }
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS, p = (s - 1) % FOE_POSTS; POST[i][p][0] = POST_DEF[i][p][0]; POST[i][p][1] = POST_DEF[i][p][1]; return; }
    if (s == FOE_N * FOE_POSTS + 1) { chest.x = CHEST_X; chest.z = CHEST_Z; return; }
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k < 4) { PILL[k] = PILL_DEF[k]; return; }
    if (k == 4) { fire.x = FIRE_X;     fire.z = FIRE_Z;     return; }
    if (k == 5) { shrine.x = SHRINE_X; shrine.z = SHRINE_Z; return; }
    if (k == 6) { tower.x = TOWER_X;   tower.z = TOWER_Z;   return; }
    if (k == 7) { lantern.x = -4.0f;  lantern.z = 30.0f;   return; }
    if (k == 8) { coat.x = -10.0f;    coat.z = 12.0f;      return; }
    if (k == 9) { letter.x = -23.0f;  letter.z = -20.0f;   return; }
    ghostX = 8.0f; ghostZ = 16.0f;
}
static const char *marker_label(int s)
{
    if (s <= 0) return "SPAWN POINT";
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS; return i == 0 ? "HUSK POST" : (i == 1 ? "BRUTE POST" : "ARCHER POST"); }
    if (s == FOE_N * FOE_POSTS + 1) return "CHEST";
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k == 4) return "CAMPFIRE";
    if (k == 5) return "SHRINE";
    if (k == 6) return "TOWER";
    if (k == 7) return "STEVE'S LANTERN";
    if (k == 8) return "STEVE'S OLD COAT";
    if (k == 9) return "THE LETTER";
    if (k == 10) return "STEVE'S GHOST";
    return "PROP";
}
static const char *marker_sub(int s, char *b)
{
    if (s <= 0) return "ASH RESPAWN";
    if (s <= FOE_N * FOE_POSTS) { sprintf(b, "%d OF %d", (s - 1) % FOE_POSTS + 1, FOE_POSTS); return b; }
    if (s == FOE_N * FOE_POSTS + 1) return "SWING OPENS";
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k == 4) return "COOKS A MEAL";
    if (k == 5) return shrine.done ? "STAMINA TAKEN" : "STAMINA +25";
    if (k == 6) return tower.done ? "MAP REVEALED" : "CLIMB IT";
    if (k == 7) return lantern.found ? "FOUND" : "STEVIE ONLY";
    if (k == 8) return coat.found ? "FOUND" : "STEVIE ONLY";
    if (k == 9) return letter.found ? "FOUND" : "STEVIE ONLY";
    if (k == 10) return ghostStage == 0 ? "NOT HERE YET" : (ghostStage == 2 ? "ONLY LOVE LEFT" : "HALF THERE");
    sprintf(b, "%d OF 4", k + 1); return b;
}
static u16 marker_col(int s)
{
    if (s <= 0) return RGB15(28, 28, 30) | BIT(15);
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS; return i == 0 ? RGB15(29, 7, 5) | BIT(15) : (i == 1 ? RGB15(30, 24, 10) | BIT(15) : RGB15(11, 24, 13) | BIT(15)); }
    if (s == FOE_N * FOE_POSTS + 1) return RGB15(26, 20, 6) | BIT(15);
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k == 4) return RGB15(31, 14, 4) | BIT(15);
    if (k == 5) return RGB15(8, 26, 30) | BIT(15);
    if (k == 6) return RGB15(28, 22, 8) | BIT(15);
    if (k == 7) return RGB15(31, 26, 10) | BIT(15);
    if (k == 8) return RGB15(21, 12, 8) | BIT(15);
    if (k == 9) return RGB15(29, 27, 22) | BIT(15);
    if (k == 10) return RGB15(20, 26, 30) | BIT(15);
    return RGB15(17, 18, 20) | BIT(15);
}
static void level_page(void)
{
    char b[40];
    float mx, mz;
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              line = RGB15(5, 9, 7) | BIT(15);
    fbp = botb; rect(0, 0, 256, 192, bg);
    text(6, 3, "LEVEL MAP - 120 M - SELECT CLOSES", gold);
    rect(MAP_X - 1, MAP_Y - 1, MAP_W + 2, MAP_H + 2, RGB15(8, 10, 9) | BIT(15));
    rect(MAP_X, MAP_Y, MAP_W, MAP_H, RGB15(3, 6, 4) | BIT(15));
    for (int i = 0; i <= GRID; i++)
    {
        int gx = map_rawx(-SPAN * 0.5f + i * SEC), gz = map_rawy(-SPAN * 0.5f + i * SEC);
        if (gx >= MAP_X && gx < MAP_X + MAP_W) rect(gx, MAP_Y, 1, MAP_H, line);
        if (gz >= MAP_Y && gz < MAP_Y + MAP_H) rect(MAP_X, gz, MAP_W, 1, line);
    }
    for (int i = 0; i < 4; i++) rect(map_sx(PILL[i].x) - 2, map_sy(PILL[i].z) - 2, 5, 5, RGB15(17, 18, 20) | BIT(15));
    rect(map_sx(chest.x) - 3, map_sy(chest.z) - 2, 6, 5, RGB15(26, 20, 6) | BIT(15));
    rect(map_sx(fire.x) - 2, map_sy(fire.z) - 2, 5, 5, RGB15(31, 14, 4) | BIT(15));
    rect(map_sx(shrine.x) - 2, map_sy(shrine.z) - 2, 5, 5, marker_col(16));
    rect(map_sx(tower.x) - 2, map_sy(tower.z) - 2, 5, 5, marker_col(17));
    rect(map_sx(lantern.x) - 1, map_sy(lantern.z) - 1, 3, 3, marker_col(18));
    rect(map_sx(coat.x) - 1, map_sy(coat.z) - 1, 3, 3, marker_col(19));
    rect(map_sx(letter.x) - 1, map_sy(letter.z) - 1, 3, 3, marker_col(20));
    if (ghostStage > 0) rect(map_sx(ghostX) - 2, map_sy(ghostZ) - 2, 5, 5, marker_col(21));
    for (int i = 0; i < FOE_N; i++) for (int p = 0; p < FOE_POSTS; p++)
    {
        int x = map_sx(POST[i][p][0]), y = map_sy(POST[i][p][1]);
        u16 c = marker_col(1 + i * FOE_POSTS + p);
        rect(x - 2, y - 2, 5, 5, c);
        rect(x - 1, y - 1, 1, 1, RGB15(2, 2, 4) | BIT(15));
        if (foe[i].state != FOE_DEAD && foe[i].post == p)
        { rect(x - 4, y - 4, 9, 1, c); rect(x - 4, y + 4, 9, 1, c); rect(x - 4, y - 4, 1, 9, c); rect(x + 4, y - 4, 1, 9, c); }
    }
    for (int i = 0; i < FOE_N; i++)
    {
        int x = map_sx(foe[i].x), y = map_sy(foe[i].z);
        u16 c = marker_col(1 + i * FOE_POSTS);
        rect(x - 3, y - 3, 7, 1, c); rect(x - 3, y + 3, 7, 1, c); rect(x - 3, y - 3, 1, 7, c); rect(x + 3, y - 3, 1, 7, c);
    }
    {
        int x = map_sx(spawnX), y = map_sy(spawnZ);
        rect(x - 4, y - 4, 9, 1, wh); rect(x - 4, y + 4, 9, 1, wh); rect(x - 4, y - 4, 1, 9, wh); rect(x + 4, y - 4, 1, 9, wh);
    }
    rect(map_sx(px) - 1, map_sy(pz) - 1, 3, 3, RGB15(8, 26, 28) | BIT(15));
    marker_get(sel, &mx, &mz);
    {
        int x = map_sx(mx), y = map_sy(mz);
        u16 c = ((hudFrames >> 3) & 1) ? wh : gold;
        rect(x - 5, y - 5, 11, 1, c); rect(x - 5, y + 5, 11, 1, c);
        rect(x - 5, y - 5, 1, 11, c); rect(x + 5, y - 5, 1, 11, c);
    }
    text(180, 14, marker_label(sel), gold);
    text(180, 24, marker_sub(sel, b), wh);
    sprintf(b, "X %d  Z %d", (int)(mx + (mx < 0 ? -0.5f : 0.5f)), (int)(mz + (mz < 0 ? -0.5f : 0.5f))); text(180, 40, b, wh);
    sprintf(b, "H %d M", (int)(ground(mx, mz) + 0.5f)); text(180, 50, b, gr);
    {
        const u16 lc[6] = { wh, marker_col(1), marker_col(4), marker_col(7), marker_col(10), marker_col(11) };
        const char *ln[6] = { "SPAWN", "HUSK", "BRUTE", "ARCHER", "CHEST", "PROP" };
        for (int i = 0; i < 6; i++) { rect(180, 67 + i * 10, 6, 6, lc[i]); text(190, 66 + i * 10, ln[i], gr); }
    }
    rect(180, 130, 72, 14, RGB15(7, 9, 8) | BIT(15));
    rect(180, 130, 72, 1, gr); rect(180, 143, 72, 1, gr); rect(180, 130, 1, 14, gr); rect(251, 130, 1, 14, gr);
    sprintf(b, "RADIUS %d", radius); text(186, 133, b, wh);
    rect(180, 146, 72, 14, RGB15(7, 9, 8) | BIT(15));
    rect(180, 146, 72, 1, gr); rect(180, 159, 72, 1, gr); rect(180, 146, 1, 14, gr); rect(251, 146, 1, 14, gr);
    text(186, 149, "CLOSE", wh);
    text(180, 164, "L/R PICK", gr);
    text(180, 173, "X RADIUS", gr);
    text(180, 182, "A GO  B BACK", gr);
    text(6, 183, "120 M VIEW  SECTOR 24 M  LINES", gr);
}
static void level_input(float dt, u32 kh, u32 kd, touchPosition t, int pen)
{
    static int pPen, pDrag;
    float x, z, mx = 0.0f, mz = 0.0f;
    if (kd & KEY_L) sel = (sel + SEL_N - 1) % SEL_N;
    if (kd & KEY_R) sel = (sel + 1) % SEL_N;
    if (kd & KEY_X) { radius++; if (radius > 4) { radius = 1; coarseLod ^= 1; } }
    if (kd & KEY_B) marker_reset(sel);
    if (kd & KEY_A)
    {
        marker_get(sel, &x, &z);
        px = x; pz = z + 2.2f;                  // stand just south of the marker, close enough for a sword swing
        if (px < -SPAN * 0.5f + 2) px = -SPAN * 0.5f + 2;
        if (px >  SPAN * 0.5f - 2) px =  SPAN * 0.5f - 2;
        if (pz < -SPAN * 0.5f + 2) pz = -SPAN * 0.5f + 2;
        if (pz >  SPAN * 0.5f - 2) pz =  SPAN * 0.5f - 2;
        py = ground(px, pz); vy = 0; onground = 1;
        yaw = atan2f(x - px, -(z - pz));
    }
    if (kh & KEY_LEFT) mx -= 1;
    if (kh & KEY_RIGHT) mx += 1;
    if (kh & KEY_UP) mz -= 1;
    if (kh & KEY_DOWN) mz += 1;
    if (mx != 0.0f || mz != 0.0f)
    {
        marker_get(sel, &x, &z);
        marker_set(sel, x + mx * 26.0f * dt, z + mz * 26.0f * dt);
    }
    if (pen && !pPen)
    {
        if (t.px >= 180 && t.px <= 252 && t.py >= 130 && t.py <= 143)
        { radius++; if (radius > 4) { radius = 1; coarseLod ^= 1; } }
        else if (t.px >= 180 && t.px <= 252 && t.py >= 146 && t.py <= 159) page_close();
        else if (t.px >= MAP_X && t.px < MAP_X + MAP_W && t.py >= MAP_Y && t.py < MAP_Y + MAP_H)
        {
            int best = -1, bd = 12 * 12;         // a tap picks the marker under the pen, then the pen drags it
            for (int s = 0; s < SEL_N; s++)
            {
                marker_get(s, &x, &z);
                int dx = map_sx(x) - t.px, dy = map_sy(z) - t.py, d = dx * dx + dy * dy;
                if (d < bd) { bd = d; best = s; }
            }
            if (best >= 0) { sel = best; pDrag = 1; }
        }
    }
    if (pen && pDrag && t.px >= MAP_X && t.px < MAP_X + MAP_W && t.py >= MAP_Y && t.py < MAP_Y + MAP_H)
        marker_set(sel, map_wx(t.px), map_wz(t.py));
    if (!pen) pDrag = 0;
    pPen = pen;
}

// ------------------------------------------------------------------ missions page
// The story on one screen: Ash's four missions, Stevie's four, and what Steve has become. Every row reads the same
// flag the world writes, so nothing here can disagree with the play state.
static void mission_page(void)
{
    char b[48];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              grn = RGB15(12, 26, 12) | BIT(15), pale = RGB15(22, 28, 31) | BIT(15);
    fbp = botb; rect(0, 0, 256, 192, bg);
    text(6, 4, "MISSIONS - SELECT CLOSES", gold);
    sprintf(b, "PLAYING: %s", hero ? "STEVIE" : "ASH"); text(160, 4, b, wh);
    text(6, 18, "ASH", gold);
    for (int i = 0; i < ASH_N; i++)
    {
        text(14, 29 + i * 11, M_ASH[i], ashDone[i] ? grn : wh);
        text(208, 29 + i * 11, ashDone[i] ? "DONE" : "OPEN", ashDone[i] ? grn : gr);
    }
    text(6, 78, "STEVIE", RGB15(28, 10, 8) | BIT(15));
    if (!stevieUnlocked) text(14, 89, "LOCKED - FINISH ASH'S FOUR", gr);
    else for (int i = 0; i < STE_N; i++)
    {
        text(14, 89 + i * 11, M_STE[i], steDone[i] ? grn : wh);
        text(208, 89 + i * 11, steDone[i] ? "DONE" : "OPEN", steDone[i] ? grn : gr);
    }
    text(6, 138, ghostStage == 0 ? "STEVE: GONE SINCE THE FIRST MISSION"
         : (ghostStage == 1 ? "STEVE: BACK, AND YOU SEE THROUGH HIM" : "STEVE: ONLY LOVE LEFT TO SAY"),
         ghostStage ? pale : gr);
    text(6, 152, stevieUnlocked ? "HERO ROW IS ON THE TUNE PAGE" : "FOUR MISSIONS UNLOCK STEVIE", gr);
    text(6, 168, "HE NEVER SAYS IT. IT IS THERE ANYWAY.", gold);
    text(6, 180, "SELECT CLOSES  -  TABS OPEN THIS PAGE", gr);
}

// ------------------------------------------------------------------ fight numbers page
// Every number the fight uses is on this page: Ash and the sword first, then all twelve numbers of the husk, the
// brute and the archer. UP/DOWN picks a row, LEFT/RIGHT changes the value (hold it for faster), B puts one row back,
// SELECT closes and writes the save. The page edits the same variables the fight reads, so a new number is in the
// next swing and nothing is copied on close. This is the studio's no-code rule for the engine: the game's numbers
// are a page, not a source file.
#define TUNE_FIGHT_N (PL_N + FOE_N * 12)
#define TUNE_HERO    (TUNE_FIGHT_N + MUS_N)   // the last row: 0 plays Ash, 1 plays Stevie once she is unlocked
#define TUNE_N       (TUNE_FIGHT_N + MUS_N + 1)   // the fight numbers, the music rows, then the hero row
#define TUNE_ROWS    11
#ifndef TUNE_START
#define TUNE_START   0                      // test hook: -DTUNE_START=48 opens the page at the music rows
#endif
// Music rows: on/off, track, tempo, four volumes. They share the page with the fight numbers, so one page carries
// every number the game has.
static const float MUS_LO[MUS_N] = { 0, 0, 60, 0, 0, 0, 0, 0 };
static const float MUS_HI[MUS_N] = { 1, 2, 220, 127, 127, 127, 127, 127 };
static const float MUS_ST[MUS_N] = { 1, 1, 5, 8, 8, 8, 8, 8 };
static float musDef[MUS_N];
typedef struct { const char *name; float lo, hi, step; } PlField;
static const PlField PLF[PL_N] =
{
    { "LIGHT DAMAGE",  1, 99, 1 }, { "HEAVY DAMAGE", 1, 199, 1 },
    { "LIGHT REACH", 0.5f, 6, 0.5f }, { "HEAVY REACH", 0.5f, 6, 0.5f },
    { "LIGHT TIME", 0.1f, 2, 0.05f }, { "HEAVY TIME", 0.1f, 2, 0.05f },
    { "SWORD WEAR",    1, 200, 1 }, { "CHEST HEALTH", 0, 100, 5 },
    { "WALK SPEED",    1, 20, 1 }, { "RUN SPEED", 1, 30, 1 }, { "JUMP", 1, 20, 1 },
    { "STAMINA MAX",  10, 200, 10 }, { "SHIELD DRAIN", 0, 30, 1 },
};
typedef struct { int off; int isInt; float lo, hi, step; } FoeField;
static const FoeField FKF[12] =
{
    { offsetof(FoeKind, maxhp),  1,  10, 999,  10 },
    { offsetof(FoeKind, dmg),    1,   1, 99,   1 },
    { offsetof(FoeKind, sight),  0,   2, 40,   1 },
    { offsetof(FoeKind, patrol), 0,   0, 8,    0.5f },
    { offsetof(FoeKind, chase),  0, 0.5f, 14,  0.5f },
    { offsetof(FoeKind, strike), 0,   1, 6,    0.5f },
    { offsetof(FoeKind, scale),  0, 0.6f, 2.5f, 0.1f },
    { offsetof(FoeKind, rad),    0, 0.2f, 2,   0.1f },
    { offsetof(FoeKind, wind),   0, 0.1f, 3,   0.1f },
    { offsetof(FoeKind, wait),   0,   2, 30,   1 },
    { offsetof(FoeKind, rec),    0, 0.2f, 5,   0.2f },
    { offsetof(FoeKind, keep),   0,   0, 20,   1 },
};
static const char *const FKF_NAME[12] =
{
    "HP", "DAMAGE", "SIGHT", "PATROL", "CHASE", "STRIKE",
    "BODY", "RADIUS", "WIND-UP", "WAKE", "RECOVER", "KEEP",
};
static int tsel = TUNE_START, ttop = TUNE_START;

static float *pl_ptr(int i)
{
    static float *const P[PL_N] =
    {
        &lightDmg, &heavyDmg, &lightReach, &heavyReach, &lightTime, &heavyTime, &wearMax,
        &chestBonus, &walkSpd, &runSpd, &jumpV, &staminaMax, &shieldDrain,
    };
    return P[i];
}
static int tune_foe(int i) { return (i - PL_N) / 12; }
static int tune_field(int i) { return (i - PL_N) % 12; }
static float tune_get(int i)
{
    if (i == TUNE_HERO) return (float)hero;
    if (i >= TUNE_FIGHT_N) return music_get(i - TUNE_FIGHT_N);
    if (i < PL_N) return *pl_ptr(i);
    const FoeField *q = &FKF[tune_field(i)];
    char *b = (char *)&FK[tune_foe(i)] + q->off;
    return q->isInt ? (float)*(int *)b : *(float *)b;
}
static float tune_def(int i)
{
    if (i == TUNE_HERO) return 0.0f;
    if (i >= TUNE_FIGHT_N) return musDef[i - TUNE_FIGHT_N];
    if (i < PL_N) return plDef[i];
    const FoeField *q = &FKF[tune_field(i)];
    const char *b = (const char *)&FK_DEF[tune_foe(i)] + q->off;
    return q->isInt ? (float)*(const int *)b : *(const float *)b;
}
static float tune_lo(int i) { return i == TUNE_HERO ? 0.0f : (i >= TUNE_FIGHT_N ? MUS_LO[i - TUNE_FIGHT_N] : (i < PL_N ? PLF[i].lo : FKF[tune_field(i)].lo)); }
static float tune_hi(int i) { return i == TUNE_HERO ? 1.0f : (i >= TUNE_FIGHT_N ? MUS_HI[i - TUNE_FIGHT_N] : (i < PL_N ? PLF[i].hi : FKF[tune_field(i)].hi)); }
static float tune_step(int i) { return i == TUNE_HERO ? 1.0f : (i >= TUNE_FIGHT_N ? MUS_ST[i - TUNE_FIGHT_N] : (i < PL_N ? PLF[i].step : FKF[tune_field(i)].step)); }
static void tune_set(int i, float v)
{
    float lo = tune_lo(i), hi = tune_hi(i), st = tune_step(i);
    float n = (v - lo) / st;                    // snap to the step, so 0.05 steps do not drift or print 30.000001
    v = lo + (float)(int)(n < 0 ? n - 0.5f : n + 0.5f) * st;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    if (i == TUNE_HERO)
    {
        int h = v >= 1.0f;
        if (h && !stevieUnlocked) { h = 0; msg = "STEVIE UNLOCKS WHEN ASH FINISHES"; msgT = 3.0f; }
        else if (h != hero) { msg = h ? "STEVIE TAKES THE ROAD" : "ASH TAKES THE ROAD"; msgT = 2.6f; }
        hero = h; talkLine = 0; svDirty = 1;
        return;
    }
    if (i >= TUNE_FIGHT_N) { music_set(i - TUNE_FIGHT_N, v); svDirty = 1; return; }
    if (i < PL_N) *pl_ptr(i) = v;
    else
    {
        int f = tune_foe(i);
        const FoeField *q = &FKF[tune_field(i)];
        char *b = (char *)&FK[f] + q->off;
        if (q->isInt) *(int *)b = (int)(v + 0.5f); else *(float *)b = v;
        if (foe[f].hp > FK[f].maxhp) foe[f].hp = FK[f].maxhp;
    }
    if (stamina > staminaMax) stamina = staminaMax;
    if (dur > (int)wearMax) dur = (int)wearMax;
    svDirty = 1;
}
static void tune_nudge(int i, int dir) { tune_set(i, tune_get(i) + dir * tune_step(i)); }
static const char *tune_label(int i)
{
    static char b[32];
    if (i == TUNE_HERO) return "HERO 0 ASH 1 STEVIE";
    if (i >= TUNE_FIGHT_N) return music_row(i - TUNE_FIGHT_N);
    if (i < PL_N) return PLF[i].name;
    sprintf(b, "%s %s", FK_DEF[tune_foe(i)].name, FKF_NAME[tune_field(i)]);
    return b;
}
static void tune_value(char *b, int i)
{
    float v = tune_get(i), st = tune_step(i);
    if (st >= 1.0f) sprintf(b, "%d", (int)(v + (v < 0 ? -0.5f : 0.5f)));
    else if (st >= 0.1f) sprintf(b, "%.1f", v);
    else sprintf(b, "%.2f", v);
}
static void tune_input(float dt, u32 kh, u32 kd)
{
    static int tdir, vdirWas; static float thold, tacc, vhold, vacc;
    int vdir = (kh & KEY_UP) ? -1 : ((kh & KEY_DOWN) ? 1 : 0);
    if (vdir == 0) { vdirWas = 0; vhold = 0.0f; vacc = 0.0f; }
    else if (vdir != vdirWas)
    {
        vdirWas = vdir; vhold = 0.0f; vacc = 0.0f;
        tsel += vdir; if (tsel < 0) tsel = TUNE_N - 1; if (tsel >= TUNE_N) tsel = 0;
    }
    else
    {
        vhold += dt;
        if (vhold > 0.35f)
        {
            vacc += dt;
            while (vacc > 0.05f)
            {
                vacc -= 0.05f;
                tsel += vdir; if (tsel < 0) tsel = TUNE_N - 1; if (tsel >= TUNE_N) tsel = 0;
            }
        }
    }
    if (kd & KEY_B)
    {
        tune_set(tsel, tune_def(tsel));
        if (tsel >= PL_N && tsel < TUNE_FIGHT_N) foe[tune_foe(tsel)].hp = FK[tune_foe(tsel)].maxhp;
    }
    int dir = (kh & KEY_LEFT) ? -1 : ((kh & KEY_RIGHT) ? 1 : 0);
    if (dir == 0) { tdir = 0; thold = 0.0f; tacc = 0.0f; }
    else if (dir != tdir) { tdir = dir; thold = 0.0f; tacc = 0.0f; tune_nudge(tsel, dir); }
    else
    {
        thold += dt;
        if (thold > 0.40f)
        {
            tacc += dt;
            while (tacc > 0.06f) { tacc -= 0.06f; tune_nudge(tsel, dir); }
        }
    }
    if (tsel < ttop) ttop = tsel;
    if (tsel >= ttop + TUNE_ROWS) ttop = tsel - TUNE_ROWS + 1;
    if (ttop > TUNE_N - TUNE_ROWS) ttop = TUNE_N - TUNE_ROWS;
    if (ttop < 0) ttop = 0;
}
static void tune_page(void)
{
    char b[40];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              red = RGB15(28, 8, 8) | BIT(15), bar = RGB15(9, 12, 9) | BIT(15);
    fbp = botb; rect(0, 0, 256, 192, bg);
    text(6, 3, "GAME NUMBERS - SELECT CLOSES AND SAVES", gold);
    text(6, 13, "UP/DOWN PICK  LEFT/RIGHT CHANGE  B DEFAULT", gr);
    for (int r = 0; r < TUNE_ROWS; r++)
    {
        int i = ttop + r;
        if (i >= TUNE_N) break;
        int y = 25 + r * 12;
        if (i == tsel)
        {
            rect(2, y - 2, 252, 11, RGB15(11, 13, 9) | BIT(15));
            rect(2, y - 2, 2, 11, gold);
        }
        text(8, y, tune_label(i), i == tsel ? wh : gr);
        tune_value(b, i);
        text(200, y, b, i == tsel ? gold : wh);
    }
    rect(246, 25, 3, TUNE_ROWS * 12 - 2, bar);
    {
        int h = (TUNE_ROWS * 12 - 2) * TUNE_ROWS / TUNE_N;
        int y = 25 + (TUNE_ROWS * 12 - 2 - h) * ttop / (TUNE_N - TUNE_ROWS > 0 ? TUNE_N - TUNE_ROWS : 1);
        rect(246, y, 3, h < 3 ? 3 : h, wh);
    }
    if (svType > 0) { sprintf(b, "SAVE CHIP TYPE %d - WRITES AND READS BACK", svType); text(6, 162, b, gr); }
    else { sprintf(b, "NO SAVE CHIP (TYPE %d) - THIS RUN ONLY", svType > -2 ? svType : -1); text(6, 162, b, red); }
    if (svMsg && svMsgT > 0.0f) text(6, 172, svMsg, gold);
    else
    {
        sprintf(b, "%s BAR %d STEP %d  MUSIC %s", music_track_name(), music_bar(), music_step(), music_playing() ? "ON" : "OFF");
        text(6, 172, b, gr);
    }
    sprintf(b, "ROW %d OF %d", tsel + 1, TUNE_N);
    text(6, 182, b, gr);
}

// ------------------------------------------------------------------ save file (cartridge EEPROM)
// The level page and the fight-number page both write to the cartridge save, so an edit is still there after a
// power-off. libnds's cardReadEeprom/cardWriteEeprom do the chip work: type 1 is 512 bytes in 8-byte writes, type 2
// is 8 KB in 128-byte pages, type 3 is flash and needs a sector erase first. With no chip the pages still work and
// the panel says so. The record carries a magic word and a checksum, so a blank or damaged save starts from the
// defaults instead of loading rubbish.
#define SV_MAGIC 0x34565453u                    // "STV4": the record grew by the story state
#define SV_BUF   512
typedef struct
{
    u32 magic, crc;
    float spawn[2];
    float post[FOE_N][FOE_POSTS][2];
    float pill[4][2];
    float chestx, chestz;
    float pl[PL_N];
    float fk[FOE_N][12];
    float mus[MUS_N];
    float land[3][3];                        // campfire, shrine, tower: x, z, done
    // The story: hero, the two unlock flags, both mission lists, the three kills, the three finds, the ghost and the
    // three tokens' places. Saved as floats like everything else, so one record carries the whole game.
    float story[26];
} StevSave;
#define SV_LANTERN_X 20
#define SV_LANTERN_Z 21
#define SV_COAT_X    22
#define SV_COAT_Z    23
#define SV_LETTER_X  24
#define SV_LETTER_Z  25
static u32 sv_crc(const u8 *p, u32 n)
{
    u32 h = 2166136261u;
    for (u32 i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}
static u32 sv_unit(int t) { return t == 2 ? 128 : (t == 3 ? 256 : 8); }
// Not every emulator or cartridge answers the ID probe that cardEepromGetType() sends. When it says "no chip", write
// eight test bytes near the end of the smallest chip and read them back for type 1, then for type 2. The test sits at
// the far end of the chip, not at the start, so it cannot damage the record this code reads at address 0.
// The write-and-read-back test. A DS EEPROM takes a few milliseconds to commit a page, and an emulator that models the
// chip does the same: reading straight after the write gets the old bytes and the probe then reports "no chip" even
// when a 64 Kbit chip is attached. Wait three frames between the write and the read. Type 2 is tried first because it is
// the 64 Kbit chip that nearly every DS cart and emulator has.
static int sv_probe(int t)
{
    static const u8 pat[8] = { 0x53, 0x54, 0x56, 0x31, 0xA5, 0x5A, 0x11, 0x22 };
    static u8 w[256], back[256];
    u32 unit = sv_unit(t), at = (t == 1 ? 512u : 8192u) - unit;
    memset(w, 0, sizeof w); memcpy(w, pat, 8);
    memset(back, 0, sizeof back);
    cardWriteEeprom(at, w, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardReadEeprom(at, back, unit, t);
    return memcmp(back, pat, 8) ? 0 : t;
}
static int sv_type(void)
{
    if (svType != -2) return svType;
    svType = cardEepromGetType();
    if (svType > 0) return svType;
    svType = -1;
    if (sv_probe(2)) { svType = 2; return svType; }
    if (sv_probe(1)) { svType = 1; return svType; }
    return svType;
}
static void sv_fill(StevSave *s)
{
    memset(s, 0, sizeof *s);
    s->magic = SV_MAGIC;
    s->spawn[0] = spawnX; s->spawn[1] = spawnZ;
    memcpy(s->post, POST, sizeof s->post);
    memcpy(s->pill, PILL, sizeof s->pill);
    s->chestx = chest.x; s->chestz = chest.z;
    for (int i = 0; i < PL_N; i++) s->pl[i] = *pl_ptr(i);
    for (int f = 0; f < FOE_N; f++) for (int k = 0; k < 12; k++) s->fk[f][k] = tune_get(PL_N + f * 12 + k);
    for (int i = 0; i < MUS_N; i++) s->mus[i] = music_get(i);
    s->land[0][0] = fire.x;   s->land[0][1] = fire.z;   s->land[0][2] = (float)fire.done;
    s->land[1][0] = shrine.x; s->land[1][1] = shrine.z; s->land[1][2] = (float)shrine.done;
    s->land[2][0] = tower.x;  s->land[2][1] = tower.z;  s->land[2][2] = (float)tower.done;
    {
        float *st = s->story;
        st[0] = (float)hero; st[1] = (float)stevieUnlocked; st[2] = (float)stevieAllDone;
        for (int i = 0; i < ASH_N; i++) st[3 + i] = (float)ashDone[i];
        for (int i = 0; i < STE_N; i++) st[7 + i] = (float)steDone[i];
        for (int i = 0; i < FOE_N; i++) st[11 + i] = (float)kindKilled[i];
        st[14] = (float)lantern.found; st[15] = (float)coat.found; st[16] = (float)letter.found;
        st[17] = ghostX; st[18] = ghostZ; st[19] = (float)ghostStage;
        st[SV_LANTERN_X] = lantern.x; st[SV_LANTERN_Z] = lantern.z;
        st[SV_COAT_X] = coat.x;       st[SV_COAT_Z] = coat.z;
        st[SV_LETTER_X] = letter.x;   st[SV_LETTER_Z] = letter.z;
    }
    s->crc = sv_crc((u8 *)s + 8, sizeof *s - 8);
}
static void sv_save(void)
{
    static StevSave s; static u8 buf[SV_BUF];
    int t = sv_type();
    svDirty = 0;
    if (t <= 0) { svOK = 0; svMsg = "NO SAVE CHIP"; svMsgT = 2.2f; return; }
    if (sizeof s > SV_BUF) { svOK = 0; return; }
    sv_fill(&s);
    u32 unit = sv_unit(t), n = ((u32)sizeof s + unit - 1) / unit * unit;
    memset(buf, 0, sizeof buf); memcpy(buf, &s, sizeof s);
    if (t == 3) cardEepromSectorErase(0);
    for (u32 a = 0; a < n; a += unit) cardWriteEeprom(a, buf + a, unit, t);
    // A write is only a save when the chip gives the record back. Wait for the commit, read it and compare.
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    memset(buf, 0, sizeof buf);
    for (u32 a = 0; a < n; a += unit) cardReadEeprom(a, buf + a, unit, t);
    if (memcmp(buf, &s, sizeof s)) { svOK = 0; svMsg = "THE CHIP DID NOT KEEP IT"; svMsgT = 3.0f; return; }
    svOK = 1; svMsg = "SAVED TO THE CARTRIDGE"; svMsgT = 2.6f;
}
static void sv_load(void)
{
    static StevSave s; static u8 buf[SV_BUF];
    int t = sv_type();
    if (t <= 0 || sizeof s > SV_BUF) { svOK = 0; return; }
    u32 unit = sv_unit(t), n = ((u32)sizeof s + unit - 1) / unit * unit;
    memset(buf, 0, sizeof buf);
    for (u32 a = 0; a < n; a += unit) cardReadEeprom(a, buf + a, unit, t);
    memcpy(&s, buf, sizeof s);
    if (s.magic != SV_MAGIC || s.crc != sv_crc((u8 *)&s + 8, sizeof s - 8))
    { svOK = svType > 0; return; }                                                  // blank or damaged: defaults
    spawnX = s.spawn[0]; spawnZ = s.spawn[1];
    memcpy(POST, s.post, sizeof POST);
    memcpy(PILL, s.pill, sizeof PILL);
    chest.x = s.chestx; chest.z = s.chestz;
    for (int i = 0; i < PL_N; i++) *pl_ptr(i) = s.pl[i];
    for (int f = 0; f < FOE_N; f++) for (int k = 0; k < 12; k++) tune_set(PL_N + f * 12 + k, s.fk[f][k]);
    for (int i = 0; i < MUS_N; i++) music_set(i, s.mus[i]);
    fire.x = s.land[0][0];   fire.z = s.land[0][1];   fire.done = (int)s.land[0][2];
    shrine.x = s.land[1][0]; shrine.z = s.land[1][1]; shrine.done = (int)s.land[1][2];
    tower.x = s.land[2][0];  tower.z = s.land[2][1];  tower.done = (int)s.land[2][2];
    {
        const float *st = s.story;
        stevieUnlocked = (int)st[1]; stevieAllDone = (int)st[2];
        hero = (stevieUnlocked && (int)st[0]) ? 1 : 0;
        for (int i = 0; i < ASH_N; i++) ashDone[i] = (int)st[3 + i];
        for (int i = 0; i < STE_N; i++) steDone[i] = (int)st[7 + i];
        for (int i = 0; i < FOE_N; i++) kindKilled[i] = (int)st[11 + i];
        lantern.found = (int)st[14]; coat.found = (int)st[15]; letter.found = (int)st[16];
        ghostX = st[17]; ghostZ = st[18]; ghostStage = (int)st[19];
        lantern.x = st[SV_LANTERN_X]; lantern.z = st[SV_LANTERN_Z];
        coat.x = st[SV_COAT_X];       coat.z = st[SV_COAT_Z];
        letter.x = st[SV_LETTER_X];   letter.z = st[SV_LETTER_Z];
        if (ghostStage == 0 && stevieUnlocked) ghostStage = 1;   // an old record can hold the unlock without the ghost
    }
    svDirty = 0; svOK = 1;
}
static void tune_defaults(void)
{
    memcpy(FK, FK_DEF, sizeof FK);
    for (int i = 0; i < PL_N; i++) plDef[i] = *pl_ptr(i);
    for (int i = 0; i < MUS_N; i++) musDef[i] = music_get(i);
}

// ------------------------------------------------------------------ setup
static void layout_defaults(void)
{
    memcpy(POST, POST_DEF, sizeof POST);
    memcpy(PILL, PILL_DEF, sizeof PILL);
    spawnX = START_X; spawnZ = START_Z;
    chest.x = CHEST_X; chest.z = CHEST_Z;
    fire.x = FIRE_X;   fire.z = FIRE_Z;   fire.done = 0;
    shrine.x = SHRINE_X; shrine.z = SHRINE_Z; shrine.done = 0;
    tower.x = TOWER_X;  tower.z = TOWER_Z;  tower.done = 0;
}
static void setup_world(void)
{
    layout_defaults();
    tune_defaults();
    sv_load();                                    // a saved layout and tune replace the defaults, if the chip answers
#ifndef STORY_TEST
#define STORY_TEST 0
#endif
#if STORY_TEST == 1          // test build only: everything done, Stevie playable, Steve at his last stage
    stevieUnlocked = 1; stevieAllDone = 1; hero = 1; ghostStage = 2;
    ghostX = START_X + 1.6f; ghostZ = START_Z - 1.6f;   // test build: the ghost stands in front of Stevie
    for (int i = 0; i < ASH_N; i++) ashDone[i] = 1;
    for (int i = 0; i < STE_N; i++) steDone[i] = 1;
#elif STORY_TEST == 2        // test build only: Ash's four done, so Steve is back with his hints
    stevieUnlocked = 1; ghostStage = 1; hero = 0;
    ghostX = START_X + 1.6f; ghostZ = START_Z - 1.6f;   // test build: the ghost stands in front of Ash
    for (int i = 0; i < ASH_N; i++) ashDone[i] = 1;
#elif STORY_TEST == 4        // test build only: Stevie at the start of her four, the ghost stays where he lives
    stevieUnlocked = 1; hero = 1; ghostStage = 1;
    for (int i = 0; i < ASH_N; i++) ashDone[i] = 1;
#elif STORY_TEST == 3        // test build only: three of Ash's four are done IN THE WORLD and the shrine is not, so
    chest.open = 1; tower.done = 1;                     // clearing the shrine is the fourth, and the real unlock runs
    for (int i = 0; i < FOE_N; i++) kindKilled[i] = 1;
#endif
    for (int i = 0; i < 512; i++) SIN[i] = (s16)(sinf(i * 6.2831853f / 512.0f) * 4096.0f);
    for (int z = 0; z < HNV; z++) for (int x = 0; x < HNV; x++)
        H[z * HNV + x] = hcalc((int)(x * CELL - SPAN * 0.5f), (int)(z * CELL - SPAN * 0.5f));
    for (int i = 0; i < 25; i++)
    {
        int t = i; u16 c;
        if (t < 11) c = RGB15(26 + t / 4, 31, 24 + t / 4);                                  // grass tint
        else if (t < 19) c = RGB15(26 - (t - 11) / 2, 24 - (t - 11) / 2, 22 - (t - 11) / 2); // rock
        else c = RGB15(31, 31, 31);                                                        // snow
        gramp[i] = c | BIT(15);
    }
    mk_mountains();
    build_tree_meshes();
    build_ring();
    build_trees();
}

int main(void)
{
    defaultExceptionHandler();
    powerOn(POWER_ALL_2D | POWER_3D_CORE);
    lcdMainOnTop();
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    botv = bgGetGfxPtr(bg);
    glInit(); glViewport(0, 0, 255, 191);      // no AA: it is the most expensive option on this GPU

    setup_world();
    music_init();
    grassTex = mk_grass();
    dur = (int)wearMax; stamina = staminaMax;      // the save file may have changed both
    px = spawnX; pz = spawnZ; py = ground(px, pz);
    for (int i = 0; i < FOE_N; i++)
    {
        foe[i].kind = i;
        foe[i].x = POST[i][0][0]; foe[i].z = POST[i][0][1]; foe[i].y = ground(foe[i].x, foe[i].z);
        foe[i].yaw = 3.0f; foe[i].hp = FK[i].maxhp; foe[i].state = FOE_PATROL; foe[i].guard = 100.0f;
    }
    timerStart(2, ClockDivider_1024, 0, NULL);
    u16 lastT = TIMER2_DATA; u32 ticks = 0;

    for (;;)
    {
        if ((hudFrames & 7) == 0)
        {
            if (page == 1) level_page(); else if (page == 2) tune_page(); else if (page == 3) mission_page(); else hud();
            dmaCopy(botb, botv, sizeof botb);      // 10 Hz
        }
        hudFrames++;
        step(1.0f / 60.0f);
        // Some cartridges and emulators do not answer the save probe on the very first frame. Ask again a second in,
        // then twice more, and load what the chip holds before the player has had time to change anything.
        if ((frames == 60 || frames == 180 || frames == 400) && svType <= 0)
        {
            svType = -2;
            if (sv_type() > 0 && !svOK) sv_load();
        }
        render();
        u16 now = TIMER2_DATA; ticks += (u16)(now - lastT); lastT = now;
        msEmu = ticks * 1000 / 32768; ticks = 0;
        // The music runs on the measured frame time, not on the 1/60 s the game logic uses: a frame the DS cannot
        // finish in 16 ms must not slow the track down. A hitch is capped so the pattern cannot jump.
        {
            float mdt = msEmu > 0 ? (float)msEmu / 1000.0f : 1.0f / 60.0f;
            if (mdt > 0.10f) mdt = 0.10f;
            music_tick(mdt);
        }
        if (frames > 20 && msEmu > 0) fps10 = 10000 / msEmu;
        frames++;
        swiWaitForVBlank();
    }
}
