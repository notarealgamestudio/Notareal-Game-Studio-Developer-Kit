// ICW character model: lit, jointed figures built from smooth lathed segments on the shared 15-joint rig,
// with photo-textured heads. Two levels of detail are baked per character (near / far).
#include "fb.h"
#include <string.h>

int wr_lod;                 // 1 = far body (rooms, ring crowd), 2 = lean street body for town NPCs
static int LOD;
static float XS = 1, ZS = 1;

// Cel materials: every u16 colour used by a look lives in a fixed slot of the look's 16x16 material atlas
// (2x2 px blocks, texel (k&7)*2+1, (k>>3)*2+1). mat_col() selects the block; the shader turns the light into a
// toon band index (DIFAMB white/dark), and the texture multiplies the band by the block colour.
u16 look_mat[16];
int look_mat_tex;
static const u16 EARR[4] = { RGB15(31, 26, 10), RGB15(31, 30, 29), RGB15(31, 16, 24), RGB15(10, 26, 26) };
static const u16 NAIL[5] = { RGB15(31, 26, 12), RGB15(31, 30, 29), RGB15(31, 15, 23), RGB15(10, 27, 27), RGB15(3, 3, 5) };
void look_mat_setup(const Look *lk)
{
    memset(look_mat, 0, sizeof look_mat);
    look_mat[0] = lk->skin; look_mat[1] = lk->hair; look_mat[2] = lk->hair2; look_mat[3] = lk->top; look_mat[4] = lk->pants;
    look_mat[5] = lk->boots; look_mat[6] = lk->accent; look_mat[7] = lk->eyes; look_mat[8] = RGB15(31, 31, 31);
    look_mat[9] = lk->earrings ? EARR[(lk->earrings - 1) & 3] : 0;
    look_mat[10] = lk->nails ? NAIL[(lk->nails - 1) % 5] : 0;
    look_mat[11] = lk->wrist1; look_mat[12] = lk->wrist2 ? lk->wrist2 : lk->wrist1;
}
static u8 mat_u = 1, mat_v = 1;
static void mat_col(u16 c)
{
    int k = 0;
    while (k < 13 && look_mat[k] != c) k++;
    if (k >= 13) k = 0;
    mat_u = (u8)((k & 7) * 2 + 1); mat_v = (u8)((k >> 3) * 2 + 1);
    DIFAMB(RGB15(31, 31, 31), RGB15(9, 9, 12));
    BIND(look_mat_tex);
}
static inline void TV(float x, float y, float z) { T(mat_u, mat_v); V(x, y, z); }
static inline void N(float x, float y, float z) { NRM(NORMAL_PACK(floattov10(x), floattov10(y), floattov10(z))); }
static inline void tr(float x, float y, float z) { glTranslatef(x * SC, y * SC, z * SC); }

typedef struct { float y, rx, rz, oz; } Ring;

// Smooth-shaded tube through a list of elliptical rings (x radius, z radius, forward offset).
static void lathe(const Ring *r, int n, u16 col, float k)
{
    int SEG = LOD == 2 ? 3 : LOD ? 4 : 8;
    mat_col(col);
    BEGIN(GL_QUADS);
    for (int i = 0; i < n - 1; i++)
        for (int s = 0; s < SEG; s++) {
            float a0 = s * 6.2832f / SEG, a1 = (s + 1) * 6.2832f / SEG;
            float s0 = sinf(a0), c0 = cosf(a0), s1 = sinf(a1), c1 = cosf(a1);
            N(s0 * 0.97f, 0, c0 * 0.97f); TV(s0 * r[i].rx * XS * k, r[i].y, r[i].oz + c0 * r[i].rz * ZS * k);
            N(s1 * 0.97f, 0, c1 * 0.97f); TV(s1 * r[i].rx * XS * k, r[i].y, r[i].oz + c1 * r[i].rz * ZS * k);
            N(s1 * 0.97f, 0, c1 * 0.97f); TV(s1 * r[i + 1].rx * XS * k, r[i + 1].y, r[i + 1].oz + c1 * r[i + 1].rz * ZS * k);
            N(s0 * 0.97f, 0, c0 * 0.97f); TV(s0 * r[i + 1].rx * XS * k, r[i + 1].y, r[i + 1].oz + c0 * r[i + 1].rz * ZS * k);
        }
    END();
}

// One rounded chest: a forward half-ellipsoid sitting on the torso, so a female figure reads as a woman in
// silhouette and in profile, not as a narrower man. cx and y are the centre of the base on the chest;
// rx, ry are its half-width and half-height; rz is how far it reaches forward.
static void bust(float cx, float y, float z, float rx, float ry, float rz, u16 col, float k)
{
    const int SEG = LOD == 2 ? 3 : LOD ? 4 : 9, RING = LOD == 2 ? 1 : LOD ? 2 : 4;
    mat_col(col);
    BEGIN(GL_QUADS);
    for (int r = 0; r < RING; r++) {
        float t0 = (r / (float)RING) * 1.5708f, t1 = ((r + 1) / (float)RING) * 1.5708f;
        float c0 = cosf(t0), s0 = sinf(t0), c1 = cosf(t1), s1 = sinf(t1);
        for (int s = 0; s < SEG; s++) {
            float a0 = s * 6.2832f / SEG, a1 = (s + 1) * 6.2832f / SEG;
            float sa0 = sinf(a0), ca0 = cosf(a0), sa1 = sinf(a1), ca1 = cosf(a1);
            N(ca0 * c0, sa0 * c0, s0); TV((cx + ca0 * rx * c0) * XS * k, y + sa0 * ry * c0, (z + s0 * rz) * ZS * k);
            N(ca1 * c0, sa1 * c0, s0); TV((cx + ca1 * rx * c0) * XS * k, y + sa1 * ry * c0, (z + s0 * rz) * ZS * k);
            N(ca1 * c1, sa1 * c1, s1); TV((cx + ca1 * rx * c1) * XS * k, y + sa1 * ry * c1, (z + s1 * rz) * ZS * k);
            N(ca0 * c1, sa0 * c1, s1); TV((cx + ca0 * rx * c1) * XS * k, y + sa0 * ry * c1, (z + s1 * rz) * ZS * k);
        }
    }
    END();
}

static void lbox(float x0, float y0, float z0, float x1, float y1, float z1, u16 col)
{
    x0 *= XS; x1 *= XS;
    mat_col(col);
    BEGIN(GL_QUADS);
    N(0, 0.99f, 0);  TV(x0, y1, z0); TV(x1, y1, z0); TV(x1, y1, z1); TV(x0, y1, z1);
    if (LOD != 2) { N(0, -0.99f, 0); TV(x0, y0, z0); TV(x1, y0, z0); TV(x1, y0, z1); TV(x0, y0, z1); }
    N(0, 0, 0.99f);  TV(x0, y0, z1); TV(x1, y0, z1); TV(x1, y1, z1); TV(x0, y1, z1);
    N(0, 0, -0.99f); TV(x0, y0, z0); TV(x1, y0, z0); TV(x1, y1, z0); TV(x0, y1, z0);
    N(-0.99f, 0, 0); TV(x0, y0, z0); TV(x0, y0, z1); TV(x0, y1, z1); TV(x0, y1, z0);
    N(0.99f, 0, 0);  TV(x1, y0, z0); TV(x1, y0, z1); TV(x1, y1, z1); TV(x1, y1, z0);
    END();
}

// Head: an ellipsoid lathe wrapped with the character's face map (photo wraps are 128x128, painted ones 64x64).
static void head(const Look *lk)
{
    const int SEG = LOD == 2 ? 4 : LOD ? 6 : 12, RING = LOD == 2 ? 2 : LOD ? 3 : 8;
    const float H = 0.27f, RX = 0.094f, RZ = 0.106f;
    const int TS = lk->face2x ? 2 : 1;
    float xs = XS, zs = ZS; XS = ZS = 1;
    DIFAMB(RGB15(31, 31, 31), RGB15(9, 9, 12));
    BIND(lk->faceTex);
    BEGIN(GL_QUADS);
    for (int r = 0; r < RING; r++) {
        float y0 = H * r / RING, y1 = H * (r + 1) / RING, k0, k1;
        { float t = (y0 - 0.135f) / 0.140f; k0 = sqrtf(1 - t * t); if (y0 < 0.07f) k0 *= 0.78f + y0 * 3.1f; }
        { float t = (y1 - 0.135f) / 0.140f; k1 = sqrtf(1 - t * t); if (y1 < 0.07f) k1 *= 0.78f + y1 * 3.1f; }
        if (r == RING - 1) k1 = 0.18f;
        for (int s = 0; s < SEG; s++) {
            float a0 = (s / (float)SEG) * 6.2832f - 3.1416f, a1 = ((s + 1) / (float)SEG) * 6.2832f - 3.1416f;
            float sa0 = sinf(a0), ca0 = cosf(a0), sa1 = sinf(a1), ca1 = cosf(a1);
            int u0 = s * 64 / SEG * TS, u1 = (s + 1) * 64 / SEG * TS;
            int v0 = (int)(64 - y0 / H * 64) * TS, v1 = (int)(64 - y1 / H * 64) * TS;
            N(sa0 * 0.9f, (y0 - 0.135f) * 3, ca0 * 0.9f); T(u0, v0); V(sa0 * RX * k0, y0, ca0 * RZ * k0);
            N(sa1 * 0.9f, (y0 - 0.135f) * 3, ca1 * 0.9f); T(u1, v0); V(sa1 * RX * k0, y0, ca1 * RZ * k0);
            N(sa1 * 0.9f, (y1 - 0.135f) * 3, ca1 * 0.9f); T(u1, v1); V(sa1 * RX * k1, y1, ca1 * RZ * k1);
            N(sa0 * 0.9f, (y1 - 0.135f) * 3, ca0 * 0.9f); T(u0, v1); V(sa0 * RX * k1, y1, ca0 * RZ * k1);
        }
    }
    END();
    if (!lk->face2x && LOD != 2) lbox(-0.011f, 0.086f, 0.098f, 0.011f, 0.128f, 0.117f, lk->skin);
    if (!lk->face2x && lk->goatee && LOD != 2) lbox(-0.028f, 0.005f, 0.088f, 0.028f, 0.058f, 0.112f, lk->hair);
    static const Ring HAWK[3] = { { 0.21f, 0.026f, 0.090f, 0 }, { 0.29f, 0.018f, 0.074f, 0 }, { 0.31f, 0.004f, 0.02f, 0 } };
    static const Ring TOP[3] = { { 0.20f, 0.090f, 0.102f, -0.004f }, { 0.265f, 0.070f, 0.084f, -0.006f }, { 0.288f, 0.02f, 0.03f, -0.008f } };
    static const Ring BACK[3] = { { 0.21f, 0.074f, 0.030f, -0.094f }, { 0.02f, 0.060f, 0.026f, -0.100f }, { -0.14f, 0.040f, 0.018f, -0.104f } };
    static const Ring LONG[4] = { { 0.24f, 0.098f, 0.040f, -0.080f }, { 0.08f, 0.108f, 0.046f, -0.086f }, { -0.10f, 0.100f, 0.038f, -0.090f }, { -0.20f, 0.070f, 0.02f, -0.092f } };
    static const Ring FLONG[4] = { { 0.24f, 0.102f, 0.044f, -0.078f }, { 0.06f, 0.118f, 0.052f, -0.084f }, { -0.16f, 0.110f, 0.042f, -0.090f }, { -0.30f, 0.070f, 0.02f, -0.094f } };
    static const Ring PONY[4] = { { 0.24f, 0.030f, 0.030f, -0.11f }, { 0.20f, 0.040f, 0.040f, -0.14f }, { 0.02f, 0.034f, 0.030f, -0.15f }, { -0.14f, 0.012f, 0.012f, -0.14f } };
    static const Ring BUN[3] = { { 0.25f, 0.030f, 0.030f, -0.045f }, { 0.31f, 0.044f, 0.044f, -0.050f }, { 0.36f, 0.02f, 0.02f, -0.050f } };
    static const Ring VOL[3] = { { 0.16f, 0.100f, 0.112f, -0.008f }, { 0.25f, 0.086f, 0.096f, -0.010f }, { 0.285f, 0.03f, 0.04f, -0.010f } };
    static const Ring BOBH[4] = { { 0.30f, 0.040f, 0.060f, -0.012f }, { 0.255f, 0.110f, 0.120f, -0.010f }, { 0.13f, 0.124f, 0.116f, -0.012f }, { 0.015f, 0.116f, 0.096f, -0.022f } };
    static const Ring WAVY[5] = { { 0.30f, 0.050f, 0.066f, -0.010f }, { 0.24f, 0.112f, 0.118f, -0.012f }, { 0.04f, 0.132f, 0.086f, -0.058f }, { -0.18f, 0.128f, 0.076f, -0.076f }, { -0.38f, 0.086f, 0.042f, -0.080f } };
    static const Ring BRD[4] = { { 0.25f, 0.034f, 0.034f, 0.030f }, { 0.10f, 0.040f, 0.040f, 0.070f }, { -0.06f, 0.036f, 0.036f, 0.082f }, { -0.24f, 0.022f, 0.022f, 0.086f } };
    static const Ring TWL[4] = { { 0.24f, 0.036f, 0.036f, 0.0f }, { 0.18f, 0.050f, 0.050f, 0.0f }, { -0.02f, 0.046f, 0.044f, 0.0f }, { -0.22f, 0.018f, 0.018f, 0.0f } };
    static const Ring PIX[3] = { { 0.285f, 0.040f, 0.056f, -0.006f }, { 0.235f, 0.100f, 0.110f, -0.008f }, { 0.15f, 0.106f, 0.114f, -0.010f } };
    switch (lk->hairstyle) {
    case HAIR_MOHAWK: lathe(HAWK, 3, lk->hair, 1); if (LOD != 2) lathe(BACK, 3, lk->hair2, 1); break;
    case HAIR_LONG: lathe(lk->fem ? FLONG : LONG, 4, lk->hair, 1); break;
    case HAIR_PONY: lathe(PONY, 4, lk->hair, 1); break;
    case HAIR_BUN: if (!lk->face2x) lathe(VOL, 3, lk->hair, 1); lathe(BUN, 3, lk->hair, 1); break;
    case HAIR_BOB: lathe(BOBH, 4, lk->hair, 1); break;
    case HAIR_WAVY: lathe(lk->fem ? WAVY : FLONG, 5, lk->hair, 1); break;
    case HAIR_BRAIDS: lathe(TOP, 3, lk->hair, 1);
        lathe(BRD, 4, lk->hair, 1);
        glPushMatrix(); glRotateY(180); lathe(BRD, 4, lk->hair, 1); glPopMatrix(1);
        if (LOD != 2) lbox(-0.045f, -0.27f, 0.062f, 0.045f, -0.235f, 0.110f, lk->hair2);
        break;
    case HAIR_TWIN:
        lathe(TOP, 3, lk->hair, 1);
        glPushMatrix(); glTranslatef(0.108f, 0, -0.02f); lathe(TWL, 4, lk->hair, 1); glPopMatrix(1);
        glPushMatrix(); glTranslatef(-0.108f, 0, -0.02f); lathe(TWL, 4, lk->hair, 1); glPopMatrix(1);
        if (LOD != 2) { lbox(0.07f, 0.225f, 0.0f, 0.145f, 0.265f, 0.06f, lk->accent); lbox(-0.145f, 0.225f, 0.0f, -0.07f, 0.265f, 0.06f, lk->accent); }
        break;
    case HAIR_PIXIE: lathe(PIX, 3, lk->hair, 1); break;
    case HAIR_CURLY: {                                   // short curls: a full cap covered in little lumps, two shades
        static const Ring CAP[3] = { { 0.15f, 0.104f, 0.116f, -0.010f }, { 0.25f, 0.092f, 0.102f, -0.012f }, { 0.300f, 0.036f, 0.046f, -0.012f } };
        lathe(CAP, 3, lk->hair, 1);
        if (LOD == 2) break;
        const int rows = LOD ? 2 : 4;
        for (int r = 0; r < rows; r++) {
            float y = 0.165f + r * (LOD ? 0.06f : 0.035f);
            float k = 1.0f - (y - 0.15f) * (y - 0.15f) * 28.0f; if (k < 0.35f) k = 0.35f;
            int n = LOD ? 7 : 12 - r * 2;
            for (int i = 0; i < n; i++) {
                float a = (i + 0.5f * (r & 1)) * 6.2832f / n;
                float sa = sinf(a), ca = cosf(a);
                if (ca > 0.55f && y < 0.215f) continue;      // keep the forehead clear
                float cx = sa * 0.104f * k, cz = ca * 0.114f * k - 0.012f, sz = LOD ? 0.026f : 0.019f;
                lbox(cx - sz, y - sz, cz - sz, cx + sz, y + sz, cz + sz, ((i + r) & 1) ? lk->hair2 : lk->hair);
            }
        }
        if (!LOD) lbox(-0.03f, 0.30f, -0.03f, 0.03f, 0.318f, 0.02f, lk->hair2);
        break;
    }
    default: break;
    }
    XS = xs; ZS = zs;
    if (lk->accessory == 1) {                            // hair bow in the person's accent colour
        lbox(-0.140f, 0.225f, 0.010f, -0.018f, 0.310f, 0.080f, lk->accent);
        lbox(0.018f, 0.225f, 0.010f, 0.140f, 0.310f, 0.080f, lk->accent);
        lbox(-0.026f, 0.238f, 0.028f, 0.026f, 0.298f, 0.088f, lk->accent);
    } else if (lk->accessory == 2) {                     // bright cap
        lbox(-0.108f, 0.238f, -0.080f, 0.108f, 0.302f, 0.072f, lk->accent);
        lbox(-0.088f, 0.230f, 0.060f, 0.088f, 0.252f, 0.155f, lk->accent);
    }
    if (lk->earrings) {                                  // gold, pearl, pink or teal drops on both ears
        u16 ec = EARR[(lk->earrings - 1) & 3];
        lbox(-0.108f, 0.070f, 0.000f, -0.086f, 0.125f, 0.036f, ec);
        lbox(0.086f, 0.070f, 0.000f, 0.108f, 0.125f, 0.036f, ec);
    }
}

enum { DL_PELVIS, DL_THIGH, DL_SHIN, DL_TORSO, DL_UPPER, DL_FORE, DL_HEAD, DL_N };

// The torso, recorded on its own so a top can be swapped without rebuilding the rest of the body.
static void torso_build(Look *lk, const u32 **dl)
{
    int f = lk->fem;
    int dressy = f && (lk->outfit == OUT_DRESS || lk->outfit == OUT_ELEGANT || lk->outfit == OUT_SKIRT);
    rec_begin();
    { static const Ring M[6] = { { 0, 0.150f, 0.105f, 0 }, { 0.14f, 0.150f, 0.106f, 0.004f }, { 0.30f, 0.174f, 0.118f, 0.008f },
                                 { 0.44f, 0.196f, 0.126f, 0.010f }, { 0.52f, 0.186f, 0.108f, 0 }, { 0.565f, 0.070f, 0.060f, 0 } };
      static const Ring F[6] = { { 0, 0.116f, 0.092f, 0 }, { 0.12f, 0.100f, 0.082f, 0.002f }, { 0.27f, 0.130f, 0.102f, 0.012f },
                                 { 0.40f, 0.146f, 0.120f, 0.030f }, { 0.50f, 0.138f, 0.098f, 0.008f }, { 0.565f, 0.058f, 0.052f, 0 } };
      static const Ring NK[2] = { { 0.54f, 0.056f, 0.052f, 0.004f }, { 0.64f, 0.050f, 0.048f, 0.006f } };
      static const Ring NF[2] = { { 0.54f, 0.046f, 0.044f, 0.004f }, { 0.64f, 0.042f, 0.042f, 0.006f } };
      const Ring *t = f ? F : M;
      u16 belly = lk->overalls ? lk->pants : lk->club ? lk->skin : lk->top;
      u16 chest = lk->club ? lk->skin : lk->top;
      u16 bcol = lk->club ? (lk->club == 1 ? lk->accent : lk->skin) : lk->top;   // bikini top, or bare
      lathe(t, 3, belly, 1);
      if (lk->stripes) { lathe(t + 2, 2, lk->accent, 1); lathe(t + 3, 3, lk->top, 1); }
      else lathe(t + 2, LOD == 2 ? 3 : 4, chest, 1);
      if (f && !lk->overalls) {                                // the bust itself, in the colour of the top
          bust(-0.060f, 0.375f, 0.082f, 0.080f, 0.084f, 0.096f, bcol, 1);
          bust(0.060f, 0.375f, 0.082f, 0.080f, 0.084f, 0.096f, bcol, 1);
      }
      if (dressy) lbox(-0.142f, 0.060f, 0.082f, 0.142f, 0.105f, 0.114f, lk->accent);   // ribbon waist band
      if (f && lk->outfit == OUT_ELEGANT) {                                            // off-shoulder ruffle
          lathe(t + 3, 2, lk->accent, 1);
      }
      if (lk->vest) {                                           // open work vest with a name tag
          static const Ring VS[4] = { { 0.02f, 0.160f, 0.112f, -0.004f }, { 0.30f, 0.184f, 0.126f, 0.002f }, { 0.44f, 0.204f, 0.132f, 0.004f }, { 0.53f, 0.19f, 0.112f, -0.004f } };
          float xs = XS; lathe(VS, 4, lk->accent, 1); XS = xs;
          if (LOD != 2) {
              lbox(-0.05f, 0.04f, 0.10f, 0.05f, 0.50f, 0.142f, lk->top);
              lbox(0.07f, 0.36f, 0.125f, 0.13f, 0.40f, 0.146f, RGB15(31, 31, 31));
          }
      }
      if (lk->overalls) {
          lbox(-0.11f, 0.20f, 0.08f, 0.11f, 0.40f, 0.128f, lk->pants);
          if (LOD != 2) {
              lbox(-0.10f, 0.38f, 0.07f, -0.06f, 0.53f, 0.126f, lk->pants); lbox(0.06f, 0.38f, 0.07f, 0.10f, 0.53f, 0.126f, lk->pants);
              lbox(-0.105f, 0.36f, 0.12f, -0.07f, 0.395f, 0.134f, lk->accent); lbox(0.07f, 0.36f, 0.12f, 0.105f, 0.395f, 0.134f, lk->accent);
          }
      } else if (lk->accent != lk->top && !lk->stripes && !lk->vest && !lk->club && (!LOD || LOD == 2))
          lbox(-0.07f, 0.30f, f ? 0.125f : 0.112f, 0.07f, 0.40f, f ? 0.14f : 0.126f, lk->accent);
      lathe(f ? NF : NK, 2, lk->skin, 1); }
    dl[DL_TORSO] = rec_end();
}

static void build_parts(Look *lk, const u32 **dl)
{
    int f = lk->fem;
    int dressy = f && (lk->outfit == OUT_DRESS || lk->outfit == OUT_ELEGANT || lk->outfit == OUT_SKIRT);
    int long_sl = (lk->outfit == OUT_HOODIE || lk->outfit == OUT_COZY);
    float lk_l = 1 + (lk->build - 1) * 0.7f;                  // limbs thicken less than the trunk
    XS = lk->build; ZS = 1 + (lk->build - 1) * 0.6f;

    rec_begin();
    { static const Ring M[3] = { { 0.08f, 0.150f, 0.105f, 0 }, { -0.03f, 0.164f, 0.116f, -0.004f }, { -0.15f, 0.110f, 0.098f, 0 } };
      static const Ring F[3] = { { 0.08f, 0.112f, 0.092f, 0 }, { -0.04f, 0.186f, 0.130f, -0.020f }, { -0.15f, 0.126f, 0.108f, -0.006f } };
      static const Ring SK[4] = { { 0.07f, 0.116f, 0.096f, 0 }, { -0.05f, 0.172f, 0.132f, -0.008f }, { -0.22f, 0.204f, 0.152f, -0.016f }, { -0.33f, 0.222f, 0.164f, -0.020f } };
      static const Ring SKE[4] = { { 0.07f, 0.116f, 0.096f, 0 }, { -0.06f, 0.160f, 0.126f, -0.008f }, { -0.30f, 0.176f, 0.136f, -0.012f }, { -0.47f, 0.190f, 0.146f, -0.014f } };
      lathe(f ? F : M, 3, dressy ? lk->top : lk->pants, 1);
      if (dressy) {
          int elegant = lk->outfit == OUT_ELEGANT;
          lathe(elegant ? SKE : SK, 4, lk->top, 1);
          if (LOD != 2) lathe((elegant ? SKE : SK) + 3, 1, lk->accent, 1);
      }
    }
    dl[DL_PELVIS] = rec_end();

    rec_begin();
    { static const Ring M[3] = { { 0.03f, 0.088f, 0.094f, 0 }, { -0.16f, 0.086f, 0.092f, 0.004f }, { -0.44f, 0.060f, 0.064f, 0 } };
      static const Ring F[3] = { { 0.03f, 0.104f, 0.108f, -0.004f }, { -0.15f, 0.092f, 0.096f, 0 }, { -0.44f, 0.056f, 0.060f, 0 } };
      lathe(f ? F : M, 3, (lk->club || dressy) ? lk->skin : lk->pants, lk_l / XS); }
    dl[DL_THIGH] = rec_end();

    rec_begin();
    { static const Ring M[3] = { { 0, 0.060f, 0.064f, 0 }, { -0.13f, 0.064f, 0.072f, -0.010f }, { -0.30f, 0.048f, 0.052f, 0 } };
      static const Ring F[3] = { { 0, 0.054f, 0.058f, 0 }, { -0.13f, 0.056f, 0.064f, -0.010f }, { -0.30f, 0.042f, 0.046f, 0 } };
      static const Ring B[3] = { { -0.28f, 0.056f, 0.060f, 0 }, { -0.40f, 0.054f, 0.060f, 0.004f }, { -0.44f, 0.056f, 0.064f, 0.01f } };
      lathe(f ? F : M, 3, (lk->club || dressy) ? lk->skin : lk->pants, lk_l / XS); if (LOD != 2) lathe(B, 3, (lk->club || dressy) ? lk->skin : lk->boots, (f ? 0.9f : 1) * lk_l / XS);
      lbox(-0.054f, -0.50f, -0.065f, 0.054f, -0.43f, 0.15f, (lk->club || dressy) ? lk->boots : lk->boots); }
    dl[DL_SHIN] = rec_end();

    torso_build(lk, dl);

    float as = (f ? 0.80f : 1.0f) * lk_l / XS;
    rec_begin();
    { static const Ring S[3] = { { 0.045f, 0.050f, 0.052f, 0 }, { -0.02f, 0.070f, 0.068f, 0 }, { -0.13f, 0.060f, 0.058f, 0 } };
      static const Ring A[2] = { { -0.13f, 0.056f, 0.055f, 0 }, { -0.30f, 0.045f, 0.045f, 0 } };
      lathe(S, 3, (lk->sleeveless || lk->club) ? lk->skin : lk->top, as);
      if (long_sl) lathe(A + 1, 1, lk->top, as); else lathe(A, 2, lk->skin, as);
      if (lk->outfit == OUT_ELEGANT) lathe(S + 1, 1, lk->accent, as); }
    dl[DL_UPPER] = rec_end();

    rec_begin();
    { static const Ring A[3] = { { 0, 0.045f, 0.045f, 0 }, { -0.08f, 0.048f, 0.046f, 0 }, { -0.26f, 0.034f, 0.032f, 0 } };
      static const Ring A2[2] = { { -0.02f, 0.048f, 0.047f, 0 }, { -0.24f, 0.038f, 0.036f, 0 } };
      lathe(long_sl ? A2 : A, 3, long_sl ? lk->top : lk->skin, as);
      if (LOD != 2) {
          lbox(-0.032f * as, -0.36f, -0.018f, 0.032f * as, -0.26f, 0.042f, lk->skin);
          if (lk->nails) {                                      // painted nails: gold, pearl, pink, teal or black tips
              lbox(-0.034f * as, -0.372f, -0.020f, 0.034f * as, -0.352f, 0.044f, NAIL[(lk->nails - 1) % 5]);
          }
          if (lk->wrist1) {                                     // the gifted bracelet, two bead-coloured bands at the wrist
              lbox(-0.050f * as, -0.315f, -0.050f, 0.050f * as, -0.292f, 0.050f, lk->wrist1);
              lbox(-0.050f * as, -0.338f, -0.050f, 0.050f * as, -0.315f, 0.050f, lk->wrist2 ? lk->wrist2 : lk->wrist1);
          }
      } }
    dl[DL_FORE] = rec_end();

    rec_begin();
    head(lk);
    dl[DL_HEAD] = rec_end();
    XS = ZS = 1;
}

// lodonly: background characters (fans, shop staff) only get the far model, which saves memory.
// The full look is the same model at the higher detail, and a look first built for the street is
// promoted in place the first time it is needed in the ring (build_look), so no list is recorded twice.
void build_look2(Look *lk, int lodonly)
{
    if (lodonly) {
        if (!lk->dl[8]) { LOD = 1; build_parts(lk, lk->dl + 8); LOD = 0; }
        for (int i = 0; i < DL_N; i++) lk->dl[i] = lk->dl[8 + i];
    } else {
        LOD = 0; build_parts(lk, lk->dl);
        if (!lk->dl[8]) { LOD = 1; build_parts(lk, lk->dl + 8); }
        LOD = 0;
    }
}
void build_look(Look *lk) { build_look2(lk, 0); }

/* A private-room dancer: the same face and body in a bikini, and with topless set, no top. It gets its own
 * display lists so the street and ring look of the same person never changes. */
void build_club_look(Look *dst, const Look *src, int topless)
{
    int state = topless ? 2 : 1;
    if (!dst->club) {                       // first time: bake the whole bikini body
        *dst = *src;
        memset(dst->dl, 0, sizeof dst->dl);
        dst->club = state; dst->fem = 1;
        dst->vest = 0; dst->overalls = 0; dst->stripes = 0;
        dst->sleeveless = 1;
        build_look2(dst, 0);
    } else if (dst->club != state) {        // only the chest changes: the top comes off (or back on)
        dst->club = state;
        XS = dst->build; ZS = 1 + (dst->build - 1) * 0.6f;
        LOD = 0; torso_build(dst, dst->dl);
        if (dst->dl[8]) { LOD = 1; torso_build(dst, dst->dl + 8); }
        LOD = 0; XS = ZS = 1;
    }
}

static void arm(const Look *lk, const u32 *const *dl, int side, const Pose *p)
{
    float sx = (side ? -1 : 1) * (lk->fem ? 0.164f : 0.218f);
    glPushMatrix();
    tr(sx * lk->build, 0.47f, 0);
    glRotateZ(side ? -p->roll[side] : p->roll[side]);
    glRotateX(-p->sh[side]);
    glCallList(dl[DL_UPPER]);
    tr(0, -0.30f, 0);
    glRotateX(-p->el[side]);
    glCallList(dl[DL_FORE]);
    glPopMatrix(1);
}

static void leg(const Look *lk, const u32 *const *dl, int side, const Pose *p)
{
    float sx = (side ? -1 : 1) * (lk->fem ? 0.112f : 0.092f);
    glPushMatrix();
    tr(sx * lk->build, -0.08f, 0);
    glRotateZ(side ? -p->hroll[side] : p->hroll[side]);
    glRotateX(-p->hip[side]);
    glCallList(dl[DL_THIGH]);
    tr(0, -0.44f, 0);
    glRotateX(p->kn[side]);
    glCallList(dl[DL_SHIN]);
    glPopMatrix(1);
}

/* ---- ground contact ------------------------------------------------------------------------------------------
 * draw_wrestler puts the pelvis at MAT_Y + 1.02*h + py, turns it by body / hipy / bank, then scales the meshes by h.
 * The meshes are solid lathes, so for any pose the lowest point sits a fixed distance below the pelvis: one capsule
 * per bone, with the radius its mesh gives it. pose_low() measures that distance and pose_ground() turns it into the
 * py that puts the lowest part of the pose exactly on a surface. That is the rule the reference ROM uses (the origin
 * sits on the surface and the pose carries the body), and it is what stops a lying body sinking into the mat or
 * floating above it, on the flat, on the apron or on a ramp. */
typedef struct { float m[9]; } PgRot;
typedef struct { PgRot r; float t[3]; } PgMv;
static void pg_r3(PgRot *o, const PgRot *a, const PgRot *b)
{ for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) o->m[r * 3 + c] = a->m[r * 3] * b->m[c] + a->m[r * 3 + 1] * b->m[3 + c] + a->m[r * 3 + 2] * b->m[6 + c]; }
static PgRot pg_rx(float d) { float c = cosf(d * 0.017453293f), s = sinf(d * 0.017453293f); PgRot r = { { 1, 0, 0, 0, c, -s, 0, s, c } }; return r; }
static PgRot pg_ry(float d) { float c = cosf(d * 0.017453293f), s = sinf(d * 0.017453293f); PgRot r = { { c, 0, s, 0, 1, 0, -s, 0, c } }; return r; }
static PgRot pg_rz(float d) { float c = cosf(d * 0.017453293f), s = sinf(d * 0.017453293f); PgRot r = { { c, -s, 0, s, c, 0, 0, 0, 1 } }; return r; }
static PgMv pg_rot(PgMv a, PgRot r) { PgMv o; pg_r3(&o.r, &a.r, &r); o.t[0] = a.t[0]; o.t[1] = a.t[1]; o.t[2] = a.t[2]; return o; }
static PgMv pg_tr(PgMv a, float x, float y, float z)
{
    PgMv o = a;
    o.t[0] = a.t[0] + a.r.m[0] * x + a.r.m[1] * y + a.r.m[2] * z;
    o.t[1] = a.t[1] + a.r.m[3] * x + a.r.m[4] * y + a.r.m[5] * z;
    o.t[2] = a.t[2] + a.r.m[6] * x + a.r.m[7] * y + a.r.m[8] * z;
    return o;
}
/* lowest point of a capsule (a to b, radius r) along y: the axis end, minus the radius the axis does not already
 * cover - nothing for a vertical bone (its end is the low point) and the full radius for a horizontal one */
static float pg_cap(const float *a, const float *b, float r)
{
    float dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2], l = sqrtf(dx * dx + dy * dy + dz * dz);
    float s = l > 0.0001f ? fabsf(dy) / l : 0; if (s > 1) s = 1;
    return (a[1] < b[1] ? a[1] : b[1]) - r * sqrtf(1 - s * s);
}
static float pg_seg(PgMv m, float x0, float y0, float z0, float x1, float y1, float z1, float r)
{
    float a[3], b[3];
    for (int i = 0; i < 3; i++) {
        a[i] = m.r.m[i * 3] * x0 + m.r.m[i * 3 + 1] * y0 + m.r.m[i * 3 + 2] * z0 + m.t[i];
        b[i] = m.r.m[i * 3] * x1 + m.r.m[i * 3 + 1] * y1 + m.r.m[i * 3 + 2] * z1 + m.t[i];
    }
    return pg_cap(a, b, r);
}
/* The lowest point of the posed body, in body units below the pelvis (negative). Built from the same joint offsets and
 * rotations draw_wrestler sends to the GPU, so the number always matches what is on screen. */
float pose_low(const Look *lk, const Pose *p)
{
    float low = 4.0f, v;
    PgMv body = { { { 1, 0, 0, 0, 1, 0, 0, 0, 1 } }, { 0, 0, 0 } };
    body = pg_rot(pg_rot(pg_rot(body, pg_rz(p->bank)), pg_ry(p->hipy)), pg_rx(p->body));
    v = pg_seg(body, 0, 0.08f, 0, 0, -0.15f, 0, 0.11f); if (v < low) low = v;                  /* pelvis */
    float hx = (lk->fem ? 0.108f : 0.092f) * lk->build, hw = (lk->fem ? 0.172f : 0.218f) * lk->build;
    for (int s = 0; s < 2; s++) {
        float sd = s ? -1.0f : 1.0f;
        PgMv leg = pg_tr(body, sd * hx, -0.08f, 0);
        leg = pg_rot(pg_rot(leg, pg_rz(s ? -p->hroll[s] : p->hroll[s])), pg_rx(-p->hip[s]));
        v = pg_seg(leg, 0, 0, 0, 0, -0.44f, 0, 0.075f); if (v < low) low = v;                    /* thigh */
        PgMv shin = pg_tr(pg_rot(leg, pg_rx(p->kn[s])), 0, -0.44f, 0);
        v = pg_seg(shin, 0, 0, 0, 0, -0.50f, 0, 0.06f); if (v < low) low = v;                    /* shin and boot */
    }
    PgMv tor = pg_tr(body, 0, 0.06f, 0);
    tor = pg_rot(pg_rot(tor, pg_ry(p->twist)), pg_rx(p->torso));
    v = pg_seg(tor, 0, 0, 0, 0, 0.56f, 0, 0.17f); if (v < low) low = v;                         /* torso and shoulders */
    for (int s = 0; s < 2; s++) {
        float sd = s ? -1.0f : 1.0f;
        PgMv arm = pg_tr(tor, sd * hw, 0.47f, 0);
        arm = pg_rot(pg_rot(arm, pg_rz(s ? -p->roll[s] : p->roll[s])), pg_rx(-p->sh[s]));
        v = pg_seg(arm, 0, 0, 0, 0, -0.30f, 0, 0.05f); if (v < low) low = v;                     /* upper arm */
        PgMv fore = pg_tr(pg_rot(arm, pg_rx(-p->el[s])), 0, -0.30f, 0);
        v = pg_seg(fore, 0, 0, 0, 0, -0.36f, 0, 0.045f); if (v < low) low = v;                  /* forearm and hand */
    }
    PgMv head = pg_tr(tor, 0, 0.60f, 0.005f); head = pg_rot(head, pg_rx(p->head));
    v = pg_seg(head, 0, 0, 0, 0, 0.26f, 0, 0.115f); if (v < low) low = v;                       /* head */
    return low;
}
/* The pelvic offset that puts the lowest point of the pose on `surface` (a world height). */
float pose_ground(const Look *lk, const Pose *p, float surface)
{
    return surface - MAT_Y - 1.02f * lk->height - lk->height * pose_low(lk, p);
}

void draw_wrestler(const Look *lk, float x, float z, float yaw, const Pose *p, int polyid)
{
    if (!lk->dl[0]) build_look((Look *)lk);
    const u32 *const *dl;
    if (wr_lod == 2) {
        if (!lk->dl[16]) {
            LOD = 2; build_parts((Look *)lk, lk->dl + 16); LOD = 0;
        }
        dl = lk->dl + 16;
    } else dl = lk->dl + (wr_lod ? 8 : 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1 | POLY_TOON_HIGHLIGHT | POLY_ID(polyid));
    glBindTexture(0, lk->matTex);
    glPushMatrix();
    float h = lk->height;
    tr(x, MAT_Y + 1.02f * h, z);
    glRotateY(yaw);
    tr(p->px, p->py, p->pz);
    glRotateZ(p->bank);
    glRotateY(p->hipy);
    glRotateX(p->body);
    glScalef(h, h, h);
    glCallList(dl[DL_PELVIS]);
    leg(lk, dl, 0, p);
    leg(lk, dl, 1, p);
    glPushMatrix();
    tr(0, 0.06f, 0);
    glRotateY(p->twist);
    glRotateX(p->torso);
    glCallList(dl[DL_TORSO]);
    arm(lk, dl, 0, p);
    arm(lk, dl, 1, p);
    glPushMatrix();
    tr(0, 0.60f, 0.005f);
    glRotateX(p->head);
    glCallList(dl[DL_HEAD]);
    glPopMatrix(1);
    glPopMatrix(1);
    glPopMatrix(1);
}

void pose_lerp(Pose *o, const Pose *a, const Pose *b, float t)
{
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    t = t * t * (3 - 2 * t);
    const float *fa = (const float *)a, *fb = (const float *)b;
    float *fo = (float *)o;
    for (unsigned i = 0; i < sizeof(Pose) / sizeof(float); i++)
        fo[i] = fa[i] + (fb[i] - fa[i]) * t;
}

void lights_on(void)
{
    glLight(0, RGB15(31, 29, 25), floattov10(-0.35f), floattov10(-0.85f), floattov10(-0.40f));
    glLight(1, RGB15(9, 11, 18), floattov10(0.5f), floattov10(-0.2f), floattov10(0.8f));
    glMaterialf(GL_SPECULAR, RGB15(4, 4, 4));
    glMaterialf(GL_EMISSION, RGB15(1, 1, 2));
}
