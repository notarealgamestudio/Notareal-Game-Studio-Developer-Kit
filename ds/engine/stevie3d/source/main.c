// Legend Of Stevie - Nintendo DS prototype: experiments A, B and C plus the first fight loop in one ROM.
//   A: large textured 3D terrain (a 384 x 384 m plateau) with a distant mountain range.
//   B: Ash as a blocky 3D character with a third-person camera, walk/run, jump, climb, glide and collision.
//   C: sector streaming - 16 x 16 sectors of 24 m, drawn at a coarser level of detail with distance, with a live
//      count of sectors, polygons and vertices on the touch screen.
//   Fight: one husk (patrol, sight, attack, hit reaction, death, respawn), one sword (light and heavy swing) and one
//      chest that opens when a swing reaches it.
// The touch screen is also the benchmark panel: the draw radius and the level of detail change at run time.
// No boot film: the plateau is on screen in the first frame. Nothing in this file needs a data block.
#include <nds.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "font_bin.h"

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
    u16 tunic = RGB15(5, 16, 7) | BIT(15), skin = RGB15(26, 20, 14) | BIT(15), hair = RGB15(30, 26, 10) | BIT(15), boot = RGB15(9, 6, 4) | BIT(15);
    if (hurtT > 0.0f)                       // a red flash over Ash when the husk lands a blow
    { tunic = RGB15(31, 8, 8) | BIT(15); skin = RGB15(31, 14, 12) | BIT(15); }
    qbox_sc(x + c * 0.14f * sc, y, z - s * 0.14f * sc, 0.09f * sc, 0.62f * sc, 0.1f * sc, s, c, boot);
    qbox_sc(x - c * 0.14f * sc, y, z + s * 0.14f * sc, 0.09f * sc, 0.62f * sc, 0.1f * sc, s, c, boot);
    qbox_sc(x, y + 0.6f * sc, z, 0.23f * sc, 0.62f * sc, 0.14f * sc, s, c, tunic);
    qbox_sc(x, y + 1.2f * sc, z, 0.13f * sc, 0.26f * sc, 0.13f * sc, s, c, skin);
    qbox_sc(x + s * 0.02f * sc, y + 1.44f * sc, z, 0.15f * sc, 0.07f * sc, 0.15f * sc, s, c, hair);
    if (glide)
    {
        qbox_sc(x + c * 0.5f * sc, y + 1.75f * sc, z - s * 0.5f * sc, 0.7f * sc, 0.06f * sc, 0.35f * sc, s, c, RGB15(22, 10, 6) | BIT(15));
        qbox_sc(x - c * 0.5f * sc, y + 1.75f * sc, z + s * 0.5f * sc, 0.7f * sc, 0.06f * sc, 0.35f * sc, s, c, RGB15(22, 10, 6) | BIT(15));
    }
    else
    {
        qbox_sc(x + c * 0.33f * sc, y + 0.72f * sc, z - s * 0.33f * sc, 0.06f * sc, 0.5f * sc, 0.07f * sc, sinf(sw), cosf(sw), skin);
        qbox_sc(x - c * 0.33f * sc, y + 0.72f * sc, z + s * 0.33f * sc, 0.06f * sc, 0.5f * sc, 0.07f * sc, sinf(sw), cosf(sw), skin);
    }
}

// ------------------------------------------------------------------ state
static float px, py, pz, vy, yaw, camyaw = 0.35f, campitch = 0.42f;
static int onground = 1, gliding, climbing, paused;
static float stamina = 100.0f, anim;
static int radius = 2, coarseLod = 1;   // coarse LOD past the first ring keeps the vertex budget

// ------------------------------------------------------------------ combat: sword, husk, chest
// One enemy and one weapon with fixed numbers, so the fight can be counted and measured like the terrain.
#define FOE_MAXHP   100
#define LIGHT_DMG   16
#define HEAVY_DMG   36
#define FOE_HIT     12          // damage one husk blow does to Ash
#define LIGHT_REACH 2.6f
#define HEAVY_REACH 3.3f
#define LIGHT_TIME  0.34f
#define HEAVY_TIME  0.62f
enum { FOE_PATROL, FOE_ALERT, FOE_CHASE, FOE_WINDUP, FOE_RECOVER, FOE_STUN, FOE_DEAD };

typedef struct { float x, z, y, yaw, t, anim, hurt, lost; int hp, state, post; } Foe;
static Foe foe;
static const float FOE_POST[3][2] = { { -3.5f, 4.0f }, { 5.0f, -3.0f }, { -8.0f, -9.0f } };

typedef struct { float x, z, t; int open; } Chest;
static Chest chest = { 3.5f, 10.5f, 0.0f, 0 };

static float hp = 100.0f, maxhp = 100.0f, deadT, msgT;
static const char *msg;
static float swT;                       // seconds into the current swing, 0 = no swing
static int swHeavy, swHitFoe, swHitChest, kills;

static float sw_angle(void)
{
    if (swT <= 0.0f) return 0.0f;
    float k = swT / (swHeavy ? HEAVY_TIME : LIGHT_TIME);
    if (k > 1.0f) k = 1.0f;
    k = k * k * (3.0f - 2.0f * k);                 // ease in and out, no per-frame trigonometry table needed
    return -1.3f + 3.2f * k;
}
static void start_swing(int heavy)
{
    if (swT > 0.0f || hp <= 0.0f) return;
    float cost = heavy ? 20.0f : 4.0f;
    if (stamina < cost) return;
    stamina -= cost;
    // a small aim assist: the swing turns Ash toward the nearest target, so the pad alone can land a hit
    if (foe.state != FOE_DEAD)
    {
        float dx = foe.x - px, dz = foe.z - pz;
        if (dx * dx + dz * dz < 16.0f) yaw = atan2f(dx, -dz);
    }
    else if (!chest.open)
    {
        float dx = chest.x - px, dz = chest.z - pz;
        if (dx * dx + dz * dz < 9.0f) yaw = atan2f(dx, -dz);
    }
    swHeavy = heavy; swT = 0.0001f; swHitFoe = 0; swHitChest = 0;
}
static void hit_foe(int heavy)
{
    foe.hp -= heavy ? HEAVY_DMG : LIGHT_DMG;
    foe.hurt = 0.16f;
    float dx = foe.x - px, dz = foe.z - pz, d = sqrtf(dx * dx + dz * dz), kb = heavy ? 1.8f : 0.5f;
    if (d < 0.01f) { dx = sinf(yaw); dz = -cosf(yaw); d = 1.0f; }
    foe.x += dx / d * kb; foe.z += dz / d * kb;
    if (foe.hp <= 0)
    { foe.hp = 0; foe.state = FOE_DEAD; foe.t = 0.0f; kills++; msg = "THE HUSK FALLS"; msgT = 2.6f; }
    else { foe.state = FOE_STUN; foe.t = heavy ? 0.65f : 0.40f; msg = heavy ? "HEAVY HIT" : "HIT"; msgT = 0.9f; }
}
static void hurt_ash(float dmg, float kx, float kz)
{
    if (hp <= 0.0f) return;
    hp -= dmg; hurtT = 0.40f;
    float d = sqrtf(kx * kx + kz * kz);
    if (d > 0.01f) { px += kx / d * 0.45f; pz += kz / d * 0.45f; }
    if (hp <= 0.0f) { hp = 0.0f; deadT = 2.0f; msg = "ASH IS DOWN"; msgT = 2.5f; }
    else { msg = "THE HUSK HIT YOU"; msgT = 1.4f; }
}
static void open_chest(void)
{
    if (chest.open) return;
    chest.open = 1; chest.t = 0.001f;
    maxhp += 25.0f; hp = maxhp;
    msg = "CHEST OPEN: MAX HP +25"; msgT = 3.5f;
}
static const char *foe_name(void)
{
    switch (foe.state)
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
static void foe_update(float dt)
{
    if (foe.hurt > 0.0f) foe.hurt -= dt;
    if (foe.state == FOE_DEAD)
    {
        foe.t += dt;
        if (foe.t > 1.0f) foe.y -= dt * 1.5f;                       // sinks into the ground, then wakes again
        if (foe.t > 6.0f)
        {
            foe.x = FOE_POST[0][0]; foe.z = FOE_POST[0][1]; foe.y = ground(foe.x, foe.z);
            foe.hp = FOE_MAXHP; foe.state = FOE_PATROL; foe.t = 0.0f; foe.post = 0; foe.lost = 0.0f;
            msg = "ANOTHER HUSK WAKES"; msgT = 2.0f;
        }
        return;
    }
    foe.y = ground(foe.x, foe.z);
    float dx = px - foe.x, dz = pz - foe.z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.001f) d = 0.001f;
    int sees = hp > 0.0f && d < 16.0f && (d < 4.0f || (dx * sinf(foe.yaw) - dz * cosf(foe.yaw)) / d > 0.15f);
    if (sees) foe.lost = 0.0f; else foe.lost += dt;

    switch (foe.state)
    {
    case FOE_PATROL:
    {
        float ax = FOE_POST[foe.post][0] - foe.x, az = FOE_POST[foe.post][1] - foe.z;
        float ad = sqrtf(ax * ax + az * az);
        if (ad < 0.7f) foe.post = (foe.post + 1) % 3;
        else
        {
            foe.yaw = atan2f(ax, -az);
            float mv = 1.5f * dt;
            foe.x += ax / ad * mv; foe.z += az / ad * mv;
            foe.anim += dt * 5.0f;
        }
        if (sees) { foe.state = FOE_ALERT; foe.t = 0.35f; msg = "THE HUSK SAW YOU"; msgT = 1.8f; }
        break;
    }
    case FOE_ALERT:
        foe.yaw = atan2f(dx, -dz);
        foe.t -= dt;
        if (foe.t <= 0.0f) foe.state = FOE_CHASE;
        break;
    case FOE_CHASE:
        foe.yaw = atan2f(dx, -dz);
        if (d > 2.0f) { float mv = 3.6f * dt; foe.x += dx / d * mv; foe.z += dz / d * mv; foe.anim += dt * 9.0f; }
        if (d < 2.1f) { foe.state = FOE_WINDUP; foe.t = 0.45f; }
        else if (foe.lost > 2.0f) foe.state = FOE_PATROL;
        break;
    case FOE_WINDUP:
        foe.t -= dt;
        if (foe.t <= 0.0f)
        {
            if (d < 2.9f && hp > 0.0f) hurt_ash(FOE_HIT, dx, dz);
            foe.state = FOE_RECOVER; foe.t = 0.6f;
        }
        break;
    case FOE_RECOVER:
        foe.t -= dt;
        if (foe.t <= 0.0f) foe.state = sees ? FOE_CHASE : FOE_PATROL;
        break;
    case FOE_STUN:
        foe.t -= dt;
        if (foe.t <= 0.0f) foe.state = sees ? FOE_CHASE : FOE_PATROL;
        break;
    }
    if (foe.x < -SPAN * 0.5f + 2) foe.x = -SPAN * 0.5f + 2;
    if (foe.x >  SPAN * 0.5f - 2) foe.x =  SPAN * 0.5f - 2;
    if (foe.z < -SPAN * 0.5f + 2) foe.z = -SPAN * 0.5f + 2;
    if (foe.z >  SPAN * 0.5f - 2) foe.z =  SPAN * 0.5f - 2;
}
static void combat_update(float dt)
{
    if (hurtT > 0.0f) hurtT -= dt;
    if (msgT > 0.0f) msgT -= dt;
    if (swT > 0.0f)
    {
        swT += dt;
        float a0 = swHeavy ? 0.20f : 0.07f, a1 = swHeavy ? 0.40f : 0.18f;
        if (swT >= a0 && swT <= a1)
        {
            if (!swHitFoe && foe.state != FOE_DEAD)
            {
                float rx = foe.x - px, rz = foe.z - pz, d = sqrtf(rx * rx + rz * rz);
                if (d < (swHeavy ? HEAVY_REACH : LIGHT_REACH))
                {
                    float dot = d > 0.01f ? (rx * sinf(yaw) - rz * cosf(yaw)) / d : 1.0f;
                    if (dot > (swHeavy ? 0.30f : 0.62f)) { hit_foe(swHeavy); swHitFoe = 1; }
                }
            }
            if (!swHitChest && !chest.open)
            {
                float rx = chest.x - px, rz = chest.z - pz;
                if (rx * rx + rz * rz < 2.6f * 2.6f) { open_chest(); swHitChest = 1; }
            }
        }
        if (swT > (swHeavy ? HEAVY_TIME : LIGHT_TIME)) swT = 0.0f;
    }
    foe_update(dt);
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
static const Pillar PILL[4] = { { -14, 26, 1.2f }, { 16, 20, 1.4f }, { 2, 61, 1.0f }, { -30, 44, 1.6f } };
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
static void draw_foe(void)
{
    if (foe.state == FOE_DEAD && foe.t > 3.2f) return;
    float fx = foe.x - px, fz = foe.z - pz, fy = foe.y - py, s = sinf(foe.yaw), c = cosf(foe.yaw);
    float bob = sinf(foe.anim * 2.0f) * 0.05f;
    u16 hide = RGB15(11, 8, 6) | BIT(15), rag = RGB15(19, 10, 6) | BIT(15);
    u16 skin = RGB15(13, 19, 9) | BIT(15), eye = RGB15(31, 8, 4) | BIT(15), wood = RGB15(12, 8, 4) | BIT(15);
    if (foe.hurt > 0.0f) { hide = shade(hide, 27); rag = shade(rag, 27); skin = shade(skin, 27); }
    // legs, spaced across the facing direction
    qbox_sc(fx + c * 0.17f, fy, fz - s * 0.17f, 0.10f, 0.55f, 0.11f, s, c, hide);
    qbox_sc(fx - c * 0.17f, fy, fz + s * 0.17f, 0.10f, 0.55f, 0.11f, s, c, hide);
    // ragged body, head, two eyes, two horns
    qbox_sc(fx, fy + 0.48f + bob, fz, 0.30f, 0.72f, 0.22f, s, c, rag);
    qbox_sc(fx + s * 0.06f, fy + 1.28f + bob, fz - c * 0.06f, 0.19f, 0.26f, 0.19f, s, c, skin);
    qbox_sc(fx + c * 0.09f + s * 0.19f, fy + 1.36f + bob, fz - s * 0.09f - c * 0.19f, 0.045f, 0.05f, 0.02f, s, c, eye);
    qbox_sc(fx - c * 0.09f + s * 0.19f, fy + 1.36f + bob, fz + s * 0.09f - c * 0.19f, 0.045f, 0.05f, 0.02f, s, c, eye);
    qbox_sc(fx + c * 0.12f, fy + 1.54f + bob, fz - s * 0.12f, 0.04f, 0.14f, 0.04f, s, c, hide);
    qbox_sc(fx - c * 0.12f, fy + 1.54f + bob, fz + s * 0.12f, 0.04f, 0.14f, 0.04f, s, c, hide);
    // club: raised in the wind-up, down in the recovery
    float ca = foe.yaw + (foe.state == FOE_WINDUP ? -1.1f : (foe.state == FOE_RECOVER ? 0.7f : 0.0f));
    float cs = sinf(ca), cc = cosf(ca);
    qbox_sc(fx + cs * 0.55f, fy + 0.95f + bob, fz - cc * 0.55f, 0.05f, 0.05f, 0.26f, cs, -cc, wood);
    qbox_sc(fx + cs * 0.85f, fy + 0.95f + bob, fz - cc * 0.85f, 0.10f, 0.10f, 0.14f, cs, -cc, hide);
    // health bar over its head, turned to face the camera
    if (foe.state != FOE_DEAD)
    {
        float barx = cosf(camyaw) * 0.62f, barz = sinf(camyaw) * 0.62f;
        float top = fy + 1.85f, bot = top - 0.11f;
        glColor(RGB15(3, 3, 4) | BIT(15));
        glVertex3v16(floattov16((fx - barx) * SC), floattov16(top * SC), floattov16((fz - barz) * SC));
        glVertex3v16(floattov16((fx - barx) * SC), floattov16(bot * SC), floattov16((fz - barz) * SC));
        glVertex3v16(floattov16((fx + barx) * SC), floattov16(bot * SC), floattov16((fz + barz) * SC));
        glVertex3v16(floattov16((fx + barx) * SC), floattov16(top * SC), floattov16((fz + barz) * SC));
        polyCount++; vertCount += 4;
        float half = 1.24f * (float)foe.hp / (float)FOE_MAXHP;
        glColor(RGB15(29, 7, 5) | BIT(15));
        glVertex3v16(floattov16((fx - 0.62f) * SC), floattov16((top - 0.02f) * SC), floattov16((fz - 0.02f) * SC));
        glVertex3v16(floattov16((fx - 0.62f) * SC), floattov16((bot + 0.02f) * SC), floattov16((fz - 0.02f) * SC));
        glVertex3v16(floattov16((fx - 0.62f + half) * SC), floattov16((bot + 0.02f) * SC), floattov16((fz + 0.02f) * SC));
        glVertex3v16(floattov16((fx - 0.62f + half) * SC), floattov16((top - 0.02f) * SC), floattov16((fz + 0.02f) * SC));
        polyCount++; vertCount += 4;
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
    draw_foe();
    draw_sword();
    person(0.0f, 0.0f, 0.0f, yaw, 1.0f, anim, gliding);
    glEnd();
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
    text(6, 14, "PROTOTYPE A+B+C + FIGHT LOOP", gr);
    sprintf(b, "FPS %d.%d   EMU FRAME %d.%d MS (NOT DS)", fps10 / 10, fps10 % 10, msEmu / 10, msEmu % 10); text(6, 28, b, wh);
    sprintf(b, "POLYS %d  VERTS %d  SECTORS %d", polyCount, vertCount, secCount); text(6, 40, b, wh);
    sprintf(b, "GEOM LOAD %d%% OF DS LIMIT AT 60 FPS", vertCount * 60 / (VERTS_PER_SEC / 100)); text(6, 50, b, vertCount * 60 / (VERTS_PER_SEC / 100) > 100 ? red : gr);
    text(6, 62, "STAMINA", gr); rect(64, 62, 120, 6, RGB15(4, 4, 6) | BIT(15));
    rect(64, 62, (int)(120 * stamina / 100.0f), 6, stamina > 25 ? grn : red);
    sprintf(b, "X %d  Z %d  Y %d  %s%s", (int)px, (int)pz, (int)py, climbing ? "CLIMB " : "", onground ? "GROUND" : "AIR");
    text(6, 72, b, gr);
    int mx = 6, my = 86, ms = 4;
    for (int sz = 0; sz < GRID; sz++) for (int sx = 0; sx < GRID; sx++)
    {
        int ddx = sx - (int)((px + SPAN * 0.5f) / 24.0f), ddz = sz - (int)((pz + SPAN * 0.5f) / 24.0f);
        int d = (ddx < 0 ? -ddx : ddx) > (ddz < 0 ? -ddz : ddz) ? (ddx < 0 ? -ddx : ddx) : (ddz < 0 ? -ddz : ddz);
        rect(mx + sx * ms, my + sz * ms, ms - 1, ms - 1, d <= radius ? RGB15(8, 22, 9) | BIT(15) : RGB15(4, 7, 5) | BIT(15));
    }
    rect(mx + (int)((px + SPAN * 0.5f) / 24.0f) * ms, my + (int)((pz + SPAN * 0.5f) / 24.0f) * ms, 3, 3, RGB15(31, 31, 31) | BIT(15));
    text(78, 86, "GREEN = STREAMED SECTORS", gr);
    sprintf(b, "RADIUS %d  %s", radius, coarseLod ? "LOD COARSE" : "LOD FINE"); text(78, 94, b, wh);
    text(78, 102, texFail ? "TEXTURE FAILED" : "GRASS TEXTURE OK", texFail ? red : gr);
    text(78, 110, paused ? "PAUSED" : "RUNNING", paused ? gold : grn);
    sprintf(b, "ASH HP %d/%d", (int)(hp + 0.5f), (int)(maxhp + 0.5f)); text(78, 120, b, wh);
    rect(78, 129, 172, 6, RGB15(4, 4, 6) | BIT(15));
    rect(78, 129, (int)(172 * hp / maxhp), 6, hp > maxhp * 0.3f ? grn : red);
    sprintf(b, "HUSK %d/%d  %s", foe.hp, FOE_MAXHP, foe_name()); text(78, 138, b, wh);
    sprintf(b, "KILLS %d   CHEST %s", kills, chest.open ? "OPEN" : "SHUT"); text(78, 147, b, chest.open ? gold : gr);
    text(78, 156, msg && msgT > 0.0f ? msg : "HIT THE CHEST TO OPEN IT", gold);
    text(6, 164, "PAD MOVE  B JUMP  X RUN  Y GLIDE", gr);
    text(6, 174, "A: TAP LIGHT, HOLD+RELEASE HEAVY", gr);
    text(6, 184, "L/R CAM  START PAUSE  SELECT RADIUS", gr);
}

// ------------------------------------------------------------------ game step
static void step(float dt)
{
    scanKeys(); u32 kh = keysHeld(), kd = keysDown();
    touchPosition t; touchRead(&t); dbgX = t.px; dbgY = t.py; dbgK = kh;
    static int lx = -1, ly = -1, drag, penWas;
    static int aWas; static float aHold;

    if (kd & KEY_SELECT) { radius++; if (radius > 4) { radius = 1; coarseLod ^= 1; } }
    int pen = (kh & KEY_TOUCH) ? 1 : 0;              // sample the pen state, so a quick tap is never missed
    if (pen && !penWas) drag = 1;
    if (pen)
    {
        if (drag && lx >= 0) { camyaw += (t.px - lx) * 0.012f; campitch -= (t.py - ly) * 0.008f; }
        lx = t.px; ly = t.py;
    }
    else lx = ly = -1;
    penWas = pen;
    if (kd & KEY_START) paused ^= 1;
    if (paused) return;

    if (hp <= 0.0f)                                   // down: no control for a moment, then back at the start
    {
        deadT -= dt; anim += dt * 2.0f;
        if (swT > 0.0f) swT = 0.0f;
        combat_update(dt);
        if (deadT <= 0.0f) { px = 0; pz = 18; py = ground(px, pz); vy = 0; onground = 1; hp = maxhp; stamina = 100.0f; }
        return;
    }

    // A is the sword: a tap swings light, holding it and letting go swings heavy
    if (kh & KEY_A) { if (!aWas) aHold = 0.0f; aHold += dt; }
    else { if (aWas) start_swing(aHold >= 0.26f); aHold = 0.0f; }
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
    float speed = (kh & KEY_X) ? 9.0f : 5.0f;
    if (swT > 0.0f) speed *= 0.35f;                             // a swing slows Ash down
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
        float bx[2] = { chest.x, foe.x }, bz[2] = { chest.z, foe.z }, br[2] = { 0.62f, 0.55f };
        for (int i = 0; i < 2; i++)
        {
            if (i == 1 && foe.state == FOE_DEAD) continue;
            float ddx = px - bx[i], ddz = pz - bz[i], d = sqrtf(ddx * ddx + ddz * ddz), rr = br[i] + 0.35f;
            if (d < rr && d > 0.001f) { px = bx[i] + ddx / d * rr; pz = bz[i] + ddz / d * rr; }
        }
    }
    if (onground) py = ground(px, pz);
    if (moving) { anim += dt * (speed > 6.0f ? 13.0f : 8.0f); if (swT <= 0.0f) yaw = atan2f(dx, -dz); }

    if ((kd & KEY_B) && onground) { vy = 7.4f; onground = 0; }
    gliding = (!onground && (kh & KEY_Y) && stamina > 1.0f && vy < 2.0f);
    if (gliding) { vy -= 2.4f * dt; stamina -= 7.0f * dt; if (vy < -2.4f) vy = -2.4f; }
    else vy -= 22.0f * dt;
    py += vy * dt;
    float gy = ground(px, pz);
    if (py <= gy) { py = gy; vy = 0; onground = 1; } else onground = 0;
    if (onground && !climbing && stamina < 100.0f) { stamina += 22.0f * dt; if (stamina > 100.0f) stamina = 100.0f; }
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

// ------------------------------------------------------------------ setup
static void setup_world(void)
{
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
    grassTex = mk_grass();
    px = 0; pz = 18; py = ground(px, pz);
    foe.x = FOE_POST[0][0]; foe.z = FOE_POST[0][1]; foe.y = ground(foe.x, foe.z);
    foe.yaw = 3.0f; foe.hp = FOE_MAXHP; foe.state = FOE_PATROL;
    timerStart(2, ClockDivider_1024, 0, NULL);
    u16 lastT = TIMER2_DATA; u32 ticks = 0;

    for (;;)
    {
        if ((hudFrames & 7) == 0) { hud(); dmaCopy(botb, botv, sizeof botb); }   // panel at 10 Hz, not 60
        hudFrames++;
        step(1.0f / 60.0f);
        render();
        u16 now = TIMER2_DATA; ticks += (u16)(now - lastT); lastT = now;
        msEmu = ticks * 1000 / 32768; ticks = 0;
        if (frames > 20 && msEmu > 0) fps10 = 10000 / msEmu;
        frames++;
        swiWaitForVBlank();
    }
}
