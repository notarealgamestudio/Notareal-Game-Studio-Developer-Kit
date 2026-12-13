// Legend Of Stevie - Nintendo DS prototype: experiments A, B and C in one ROM.
//   A: large textured 3D terrain (a 384 x 384 m plateau) with a distant mountain range.
//   B: Ash as a blocky 3D character with a third-person camera, walk/run, jump, climb, glide and collision.
//   C: sector streaming - 16 x 16 sectors of 24 m, drawn at a coarser level of detail with distance, with a live
//      count of sectors, polygons and vertices on the touch screen.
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
    int cy = (int)(cosf(camyaw) * 4096.0f), sy = (int)(sinf(camyaw) * 4096.0f);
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
            glVertex3v16(msx[r][i], iv16(-6), msz[r][i]);
            glVertex3v16(msx[r][i + 1], iv16(-6), msz[r][i + 1]);
            glColor(cap);
            glVertex3v16(msx[r][i + 1], mpeak[r][i + 1], msz[r][i + 1]);
            glVertex3v16(msx[r][i], mpeak[r][i], msz[r][i]);
            polyCount++; vertCount += 4;
        }
    }
    glEnd();
}

// ------------------------------------------------------------------ terrain
static void draw_terrain(void)
{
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
            glTexCoord2t16(u0, v0); glVertex3v16(x0, h00, z0);
            glTexCoord2t16(u0, v1); glVertex3v16(x0, h01, z1);
            glTexCoord2t16(u1, v1); glVertex3v16(x1, h11, z1);
            glTexCoord2t16(u1, v0); glVertex3v16(x1, h10, z0);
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
        qbox_sc(PILL[i].x, ground(PILL[i].x, PILL[i].z) + 6.9f, PILL[i].z, PILL[i].r * 1.2f, 0.35f, PILL[i].r * 1.2f, 0.2955f, 0.9553f, RGB15(14, 15, 16) | BIT(15));
    person(px, py, pz, yaw, 1.0f, anim, gliding);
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
    char b[64];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15), gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15);
    const u16 grn = RGB15(10, 26, 10) | BIT(15), red = RGB15(28, 8, 8) | BIT(15);
    fbp = botb; rect(0, 0, 256, 192, bg);
    text(6, 4, "LEGEND OF STEVIE", gold);
    text(6, 14, "PROTOTYPE A+B+C  BLOCKSDS + LIBNDS 3D", gr);
    sprintf(b, "FPS %d.%d   EMU FRAME %d.%d MS (NOT DS)", fps10 / 10, fps10 % 10, msEmu / 10, msEmu % 10); text(6, 28, b, wh);
    sprintf(b, "POLYS %d  VERTS %d  SECTORS %d", polyCount, vertCount, secCount); text(6, 40, b, wh);
    sprintf(b, "GEOM LOAD %d%% OF DS LIMIT AT 60 FPS", vertCount * 60 / (VERTS_PER_SEC / 100)); text(6, 50, b, vertCount * 60 / (VERTS_PER_SEC / 100) > 100 ? red : gr);
    text(6, 62, "STAMINA", gr); rect(64, 62, 120, 6, RGB15(4, 4, 6) | BIT(15));
    rect(64, 62, (int)(120 * stamina / 100.0f), 6, stamina > 25 ? grn : red);
    sprintf(b, "X %d  Z %d  Y %d  %s%s%s", (int)px, (int)pz, (int)py, climbing ? "CLIMB " : "", gliding ? "GLIDE " : "",
            onground ? "GROUND" : "AIR"); text(6, 72, b, gr);
    int mx = 6, my = 86, ms = 4;
    for (int sz = 0; sz < GRID; sz++) for (int sx = 0; sx < GRID; sx++)
    {
        int ddx = sx - (int)((px + SPAN * 0.5f) / 24.0f), ddz = sz - (int)((pz + SPAN * 0.5f) / 24.0f);
        int d = (ddx < 0 ? -ddx : ddx) > (ddz < 0 ? -ddz : ddz) ? (ddx < 0 ? -ddx : ddx) : (ddz < 0 ? -ddz : ddz);
        rect(mx + sx * ms, my + sz * ms, ms - 1, ms - 1, d <= radius ? RGB15(8, 22, 9) | BIT(15) : RGB15(4, 7, 5) | BIT(15));
    }
    rect(mx + (int)((px + SPAN * 0.5f) / 24.0f) * ms, my + (int)((pz + SPAN * 0.5f) / 24.0f) * ms, 3, 3, RGB15(31, 31, 31) | BIT(15));
    text(78, 86, "GREEN = STREAMED SECTORS", gr);
    sprintf(b, "RADIUS %d  %s", radius, coarseLod ? "LOD COARSE" : "LOD FINE"); text(78, 98, b, wh);
    text(78, 108, texFail ? "TEXTURE FAILED" : "GRASS TEXTURE OK", texFail ? red : gr);
    text(78, 118, paused ? "PAUSED" : "RUNNING", paused ? gold : grn);
    text(6, 130, "PAD MOVE  B JUMP  A CLIMB  Y GLIDE", gr);
    text(6, 140, "L/R CAMERA   X RUN   START PAUSE", gr);
    text(6, 150, "SELECT DRAW RADIUS   STYLUS DRAG = LOOK", gr);
}

// ------------------------------------------------------------------ game step
static void step(float dt)
{
    scanKeys(); u32 kh = keysHeld(), kd = keysDown();
    touchPosition t; touchRead(&t); dbgX = t.px; dbgY = t.py; dbgK = kh;
    static int lx = -1, ly = -1, drag, penWas;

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
    climbing = moving && (kh & KEY_A) && slope > 0.6f && stamina > 1.0f;
    float speed = (kh & KEY_X) ? 9.0f : 5.0f;
    if (climbing) { speed *= 0.55f; stamina -= 25.0f * dt; }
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
    if (onground) py = ground(px, pz);
    if (moving) { anim += dt * (speed > 6.0f ? 13.0f : 8.0f); yaw = atan2f(dx, -dz); }

    if ((kd & KEY_B) && onground) { vy = 7.4f; onground = 0; }
    gliding = (!onground && (kh & KEY_Y) && stamina > 1.0f && vy < 2.0f);
    if (gliding) { vy -= 2.4f * dt; stamina -= 7.0f * dt; if (vy < -2.4f) vy = -2.4f; }
    else vy -= 22.0f * dt;
    py += vy * dt;
    float gy = ground(px, pz);
    if (py <= gy) { py = gy; vy = 0; onground = 1; } else onground = 0;
    if (onground && !climbing && stamina < 100.0f) { stamina += 22.0f * dt; if (stamina > 100.0f) stamina = 100.0f; }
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
    gluLookAt(ex * SC, ey * SC, ez * SC, px * SC, (py + EYE) * SC, pz * SC, 0.0f, 1.0f, 0.0f);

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
