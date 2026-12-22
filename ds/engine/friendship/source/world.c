// Friendship Bracelets (DS): Friendship Square, the first 3D district.
// Built on the ICW town renderer (ds/icw_source/source/world.c): quadrant-culled static display lists,
// 128x64 storefront maps on palette textures, the follow camera behind the player and a bottom-screen
// panel drawn into an off-screen buffer. Town names come from ds/kit/nrlife_data.js via
// ds/tools/build_friendship.js (source/fs_square_data.h).
//
// Movement and camera numbers follow the ICW town (walk 0.05 m/frame, run 0.095, camera 7.5 m back and
// 4.8 m up looking 4 m ahead) and the ROM data notes in docs/research/transformers/OPEN_WORLD_DATA.md:
// the scene is built once into static display lists and only matrices move each frame.
#include "fb.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#pragma GCC optimize("Os")

#include "w_grass_bin.h"
#include "w_walk_bin.h"
#include "w_field_bin.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"

typedef struct { const char *name, *id; float x0, z0, x1, z1, h; u8 r, g, b, rr, rg, rb, face; const void *tex; const char *note; } FbBldgDef;
#include "fs_square_data.h"

int fb_clock_min = 9 * 60, fb_day_no = 1;
// Player state mirrored for headless tools (ds/tools/fb_tour.py reads these through the emulator).
float fb_dbg_px, fb_dbg_pz, fb_dbg_yaw;
int fb_dbg_prompt;

static u16 *sub;

static const float QC[4][2] = { { -20, -20 }, { 20, -20 }, { -20, 20 }, { 20, 20 } };
static int tGrass, tWalk, tField, btex[FB_BLDG_N], arch_tex;
static const u32 *dl_ground[4], *dl_bldg[FB_BLDG_N], *dl_arch;
static int built;
static float gox, goz;
static int gq;

#define MAYA_X (-10.5f)
#define MAYA_Z (-7.0f)

// Paved areas cut out of the grass (x0, z0, x1, z1): the fountain plaza, door paths, the market approach,
// the east path to the bus stop, the park path and the south path to the welcome arch.
static const float PAVE[][4] = {
    { -16, -2, 16, 14 }, { -24, -20, -20, -2 }, { 15, -20, 19, -2 }, { -24, 14, -20, 18 },
    { 6, 14, 20, 18 }, { 16, 2, 27, 6 }, { -24, 4, -16, 8 }, { -2, 14, 2, 32 },
};
#define PAVE_N ((int)(sizeof PAVE / sizeof PAVE[0]))

static const float TREES[][3] = {
    { -22, -10, 1.25f }, { -29, -8, 1.10f }, { -19, 0, 1.05f }, { -31, -1, 1.30f }, { -24, -15, 1.0f }, { -30, 10.5f, 1.15f },
    { -18, 11, 0.95f }, { -6, -26, 1.15f }, { 0, -28, 1.05f }, { 2, -25, 0.95f }, { 30, -12, 1.20f }, { 24, -16, 1.0f },
    { 31, -26, 1.15f }, { 30, 22, 1.20f }, { 30, 28, 1.05f }, { 22, 30, 1.15f }, { 31, 14, 1.10f }, { -8, 28, 1.10f },
    { -5, 24, 1.0f }, { 5, 27, 1.05f }, { 24, 12, 1.0f }, { 27, 17, 1.1f },
};
#define TREE_N ((int)(sizeof TREES / sizeof TREES[0]))

static const float LAMPS[][2] = {
    { -16.6f, -1.4f }, { 16.6f, -1.4f }, { -16.6f, 13.4f }, { 16.6f, 13.4f }, { -24.2f, -18.4f }, { 19.4f, -18.4f },
    { -24.2f, 16.4f }, { 3.4f, 28.6f }, { -3.4f, 28.6f }, { 25.6f, 8.2f }, { 21.2f, 16.5f },
};
#define LAMP_N ((int)(sizeof LAMPS / sizeof LAMPS[0]))

// BENCHES: x, z, facing (0 south, 1 north, 2 east, 3 west)
static const float BENCHES[][3] = {
    { -6.6f, 6.2f, 2 }, { 6.6f, 6.2f, 3 }, { 0, 11.6f, 1 }, { -21.5f, -4.0f, 2 }, { -25.5f, 12.2f, 1 },
};
#define BENCH_N ((int)(sizeof BENCHES / sizeof BENCHES[0]))

// SOLID props (x0, z0, x1, z1): four market stalls, the stage, the bus shelter and the bulletin board.
static const float SOLID[][4] = {
    { 9, 14, 13.5f, 17 }, { 15, 14, 19.5f, 17 }, { 9, 21, 13.5f, 24 }, { 15, 21, 19.5f, 24 },
    { 6.0f, -17.3f, 15.0f, -12.2f }, { 22.8f, -2.5f, 28.5f, 1.3f }, { -12.8f, 12.9f, -10.2f, 13.6f },
};
#define SOLID_N ((int)(sizeof SOLID / sizeof SOLID[0]))

static const float TABLES[2][2] = { { -25.0f, -15.0f }, { -19.0f, -15.0f } };

// ---------------------------------------------------------------- static geometry
static int load_pal16(const void *bin, int w, int h)
{
    int id;
    glGenTextures(1, &id);
    glBindTexture(0, id);
    glTexImage2D(0, 0, GL_RGB16, w, h, 0, TEXGEN_TEXCOORD, (const u8 *)bin + 32);
    glColorTableEXT(0, 0, 16, 0, 0, (const u16 *)bin);
    return id;
}

// Ground quad split into the four 40 m quadrants so 16-bit vertex coordinates never wrap.
static void gquad(float x0, float z0, float x1, float z1, float y, float tpm)
{
    float sx = x1 - x0, sz = z1 - z0;
    int nx = (int)(sx / 20.0f + 0.999f), nz = (int)(sz / 20.0f + 0.999f);
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
            float a0 = x0 + sx * i / nx, a1 = x0 + sx * (i + 1) / nx, b0 = z0 + sz * j / nz, b1 = z0 + sz * (j + 1) / nz;
            float cx = (a0 + a1) / 2, cz = (b0 + b1) / 2;
            if (((cx >= 0) + 2 * (cz >= 0)) != gq) continue;
            int u0 = (int)(a0 * tpm) % 1024, v0 = (int)(b0 * tpm) % 1024, u1 = u0 + (int)((a1 - a0) * tpm), v1 = v0 + (int)((b1 - b0) * tpm);
            T(u0, v0); V(a0 - gox, y, b0 - goz); T(u1, v0); V(a1 - gox, y, b0 - goz);
            T(u1, v1); V(a1 - gox, y, b1 - goz); T(u0, v1); V(a0 - gox, y, b1 - goz);
        }
}

// Box in the current quadrant's local space (skipped when its centre belongs to another quadrant).
static void gbox(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b)
{
    float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
    if (((cx >= 0) + 2 * (cz >= 0)) != gq) return;
    box(x0 - gox, y0, z0 - goz, x1 - gox, y1, z1 - goz, r, g, b);
}

// Grass everywhere except under the paved rectangles, so no ground layers overlap (coplanar layers z-fight).
static void grass_cut(const float (*r)[4], int n, float tpm)
{
    float xs[48], zs[48]; int nx = 0, nz = 0;
    xs[nx++] = -40; xs[nx++] = 40; zs[nz++] = -40; zs[nz++] = 40;
    for (int i = 0; i < n; i++) { xs[nx++] = r[i][0]; xs[nx++] = r[i][2]; zs[nz++] = r[i][1]; zs[nz++] = r[i][3]; }
    for (int i = 0; i < nx; i++) for (int j = i + 1; j < nx; j++) if (xs[j] < xs[i]) { float t = xs[i]; xs[i] = xs[j]; xs[j] = t; }
    for (int i = 0; i < nz; i++) for (int j = i + 1; j < nz; j++) if (zs[j] < zs[i]) { float t = zs[i]; zs[i] = zs[j]; zs[j] = t; }
    for (int a = 0; a + 1 < nx; a++) for (int b = 0; b + 1 < nz; b++) {
        float x0 = xs[a], x1 = xs[a + 1], z0 = zs[b], z1 = zs[b + 1];
        if (x1 - x0 < 0.01f || z1 - z0 < 0.01f || x0 < -40 || x1 > 40 || z0 < -40 || z1 > 40) continue;
        float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; int covered = 0;
        for (int i = 0; i < n; i++) if (cx > r[i][0] && cx < r[i][2] && cz > r[i][1] && cz < r[i][3]) { covered = 1; break; }
        if (!covered) gquad(x0, z0, x1, z1, 0, tpm);
    }
}

static void gtree(float x, float z, float s)
{
    gbox(x - 0.15f, 0, z - 0.15f, x + 0.15f, 1.4f * s, z + 0.15f, 96, 66, 40);
    gbox(x - 1.0f * s, 1.2f * s, z - 1.0f * s, x + 1.0f * s, 2.6f * s, z + 1.0f * s, 48, 110, 46);
    gbox(x - 0.7f * s, 2.5f * s, z - 0.7f * s, x + 0.7f * s, 3.4f * s, z + 0.7f * s, 66, 132, 56);
}

static void gbench(float x, float z, int facing)
{
    if (facing <= 1) {
        gbox(x - 1.3f, 0.38f, z - 0.32f, x + 1.3f, 0.48f, z + 0.32f, 156, 116, 74);
        float b0 = facing == 0 ? z - 0.38f : z + 0.28f, b1 = facing == 0 ? z - 0.28f : z + 0.38f;
        gbox(x - 1.3f, 0.48f, b0, x + 1.3f, 1.08f, b1, 140, 100, 62);
        gbox(x - 1.15f, 0, z - 0.26f, x - 1.02f, 0.38f, z + 0.26f, 70, 70, 78);
        gbox(x + 1.02f, 0, z - 0.26f, x + 1.15f, 0.38f, z + 0.26f, 70, 70, 78);
    } else {
        gbox(x - 0.32f, 0.38f, z - 1.3f, x + 0.32f, 0.48f, z + 1.3f, 156, 116, 74);
        float b0 = facing == 2 ? x - 0.38f : x + 0.28f, b1 = facing == 2 ? x - 0.28f : x + 0.38f;
        gbox(b0, 0.48f, z - 1.3f, b1, 1.08f, z + 1.3f, 140, 100, 62);
        gbox(x - 0.26f, 0, z - 1.15f, x + 0.26f, 0.38f, z - 1.02f, 70, 70, 78);
        gbox(x - 0.26f, 0, z + 1.02f, x + 0.26f, 0.38f, z + 1.15f, 70, 70, 78);
    }
}

static void glamp(float x, float z)
{
    gbox(x - 0.08f, 0, z - 0.08f, x + 0.08f, 3.7f, z + 0.08f, 66, 68, 80);
    gbox(x - 0.2f, 3.7f, z - 0.2f, x + 0.2f, 4.05f, z + 0.2f, 250, 238, 176);
    gbox(x - 0.26f, 4.05f, z - 0.26f, x + 0.26f, 4.15f, z + 0.26f, 60, 62, 74);
}

static void gstall(float x0, float z0, float x1, float z1, int r, int g, int b)
{
    gbox(x0, 0, z0, x1, 1.0f, z1, 150, 110, 70);
    gbox(x0 - 0.06f, 1.0f, z0 - 0.06f, x1 + 0.06f, 1.07f, z1 + 0.06f, 176, 134, 88);
    gbox(x0, 0, z0, x0 + 0.14f, 2.45f, z0 + 0.14f, 108, 80, 52);
    gbox(x1 - 0.14f, 0, z0, x1, 2.45f, z0 + 0.14f, 108, 80, 52);
    gbox(x0, 0, z1 - 0.14f, x0 + 0.14f, 2.45f, z1, 108, 80, 52);
    gbox(x1 - 0.14f, 0, z1 - 0.14f, x1, 2.45f, z1, 108, 80, 52);
    for (int i = 0; i < 6; i++) {
        float a = x0 - 0.25f + (x1 - x0 + 0.5f) * i / 6, b2 = x0 - 0.25f + (x1 - x0 + 0.5f) * (i + 1) / 6;
        int rr = (i & 1) ? 242 : r, gg = (i & 1) ? 232 : g, bb = (i & 1) ? 214 : b;
        gbox(a, 2.35f, z0 - 0.25f, b2, 2.55f, z1 + 0.25f, rr, gg, bb);
    }
    gbox(x0 + 0.5f, 1.07f, z0 + 0.4f, x0 + 1.2f, 1.32f, z0 + 1.0f, 238, 120, 170);
    gbox(x0 + 1.6f, 1.07f, z0 + 0.6f, x0 +2.3f, 1.28f, z0 + 1.1f, 70, 180, 176);
    gbox(x0 + 2.7f, 1.07f, z0 + 0.4f, x0 + 3.3f, 1.35f, z0 + 1.0f, 246, 206, 80);
}

static void gtable(float x, float z)
{
    gbox(x - 0.5f, 0.7f, z - 0.5f, x + 0.5f, 0.78f, z + 0.5f, 242, 236, 224);
    gbox(x - 0.07f, 0, z - 0.07f, x + 0.07f, 0.7f, z + 0.07f, 96, 96, 104);
    gbox(x - 0.06f, 0.78f, z - 0.06f, x + 0.06f, 2.55f, z + 0.06f, 128, 98, 66);
    gbox(x - 1.15f, 2.35f, z - 1.15f, x + 1.15f, 2.5f, z + 1.15f, 220, 84, 92);
    gbox(x - 0.7f, 2.5f, z - 0.7f, x + 0.7f, 2.6f, z + 0.7f, 250, 236, 216);
}

static void gplanter(float x, float z)
{
    static const u8 FL[4][3] = { { 240, 120, 160 }, { 246, 214, 84 }, { 250, 244, 230 }, { 120, 190, 100 } };
    gbox(x - 1.0f, 0, z - 0.36f, x + 1.0f, 0.42f, z + 0.36f, 168, 128, 94);
    for (int i = 0; i < 4; i++) {
        float fx = x - 0.66f + i * 0.44f;
        gbox(fx - 0.13f, 0.42f, z - 0.13f, fx + 0.13f, 0.66f, z + 0.13f, FL[i][0], FL[i][1], FL[i][2]);
    }
}

// Everything that is not ground or a building, recorded into the four quadrant lists.
static void build_props(void)
{
    // boundary hedges with gaps at the south gate (x -3..3) and the east road (z 1.2..6.8)
    gbox(-34.2f, 0, -34.0f, -33.4f, 1.15f, 34.0f, 52, 108, 58);
    gbox(33.4f, 0, -34.0f, 34.2f, 1.15f, 0.8f, 52, 108, 58);
    gbox(33.4f, 0, 7.2f, 34.2f, 1.15f, 34.0f, 52, 108, 58);
    gbox(-34.0f, 0, -34.2f, 34.0f, 1.15f, -33.4f, 52, 108, 58);
    gbox(-34.0f, 0, 33.4f, -3.1f, 1.15f, 34.2f, 52, 108, 58);
    gbox(3.1f, 0, 33.4f, 34.0f, 1.15f, 34.2f, 52, 108, 58);

    // the fountain at (0, 6)
    gbox(-3.0f, 0, 3.0f, 3.0f, 0.75f, 9.0f, 190, 186, 176);
    gbox(-2.55f, 0.75f, 3.45f, 2.55f, 0.80f, 8.55f, 70, 150, 210);
    gbox(-0.5f, 0.75f, 5.5f, 0.5f, 2.0f, 6.5f, 176, 172, 164);
    gbox(-1.25f, 1.95f, 4.75f, 1.25f, 2.15f, 7.25f, 196, 192, 182);
    gbox(-1.0f, 2.15f, 5.0f, 1.0f, 2.2f, 7.0f, 90, 170, 225);
    gbox(-0.12f, 2.2f, 5.88f, 0.12f, 3.1f, 6.12f, 200, 230, 250);

    // café terrace, two tables under umbrellas
    for (int i = 0; i < 2; i++) gtable(TABLES[i][0], TABLES[i][1]);

    // outdoor market: four stalls with striped awnings
    gstall(9, 14, 13.5f, 17, 216, 84, 92);
    gstall(15, 14, 19.5f, 17, 52, 150, 150);
    gstall(9, 21, 13.5f, 24, 230, 180, 60);
    gstall(15, 21, 19.5f, 24, 132, 84, 180);

    // the event stage in front of Town Hall
    gbox(6.0f, 0, -17.2f, 15.0f, 0.55f, -12.8f, 104, 78, 54);
    gbox(6.0f, 0.55f, -17.25f, 15.0f, 0.62f, -12.75f, 138, 104, 72);
    gbox(6.0f, 0.55f, -17.3f, 15.0f, 4.4f, -16.9f, 46, 48, 72);
    gbox(6.0f, 3.3f, -16.92f, 15.0f, 3.95f, -16.84f, 240, 196, 84);
    for (int i = 0; i < 5; i++) { float bx = 6.8f + i * 1.9f; gbox(bx, 3.48f, -16.86f, bx + 0.24f, 3.72f, -16.8f, 255, 246, 214); }
    gbox(6.3f, 0.55f, -13.6f, 7.1f, 2.15f, -13.0f, 28, 28, 36);
    gbox(13.9f, 0.55f, -13.6f, 14.7f, 2.15f, -13.0f, 28, 28, 36);
    gbox(9.5f, 0, -12.8f, 11.5f, 0.3f, -12.35f, 120, 92, 64);
    gbox(9.5f, 0.3f, -12.35f, 11.5f, 0.5f, -11.95f, 130, 100, 70);

    // bus stop on the east path
    gbox(23.0f, 0, -2.2f, 23.1f, 2.5f, -2.1f, 70, 72, 84);
    gbox(27.9f, 0, -2.2f, 28.0f, 2.5f, -2.1f, 70, 72, 84);
    gbox(23.0f, 0, 0.7f, 23.1f, 2.5f, 0.8f, 70, 72, 84);
    gbox(27.9f, 0, 0.7f, 28.0f, 2.5f, 0.8f, 70, 72, 84);
    gbox(22.6f, 2.5f, -2.5f, 28.4f, 2.72f, 1.1f, 52, 102, 196);
    gbox(23.4f, 0.42f, -1.0f, 27.6f, 0.52f, 0.2f, 152, 122, 84);
    gbox(23.6f, 0, -0.85f, 23.74f, 0.42f, 0.05f, 70, 70, 78);
    gbox(27.26f, 0, -0.85f, 27.4f, 0.42f, 0.05f, 70, 70, 78);
    gbox(29.15f, 0, 2.55f, 29.25f, 2.7f, 2.65f, 90, 90, 100);
    gbox(28.6f, 2.1f, 2.5f, 29.8f, 2.7f, 2.6f, 40, 90, 180);
    gbox(28.7f, 2.3f, 2.6f, 29.7f, 2.42f, 2.64f, 240, 240, 240);

    // bulletin board at the south edge of the plaza
    gbox(-12.4f, 0, 13.15f, -12.2f, 2.55f, 13.35f, 120, 88, 58);
    gbox(-10.8f, 0, 13.15f, -10.6f, 2.55f, 13.35f, 120, 88, 58);
    gbox(-12.7f, 1.25f, 13.2f, -10.3f, 2.55f, 13.32f, 150, 110, 70);
    gbox(-12.45f, 1.42f, 13.32f, -11.75f, 2.05f, 13.36f, 242, 226, 190);
    gbox(-11.55f, 1.55f, 13.32f, -10.85f, 2.2f, 13.36f, 232, 130, 150);
    gbox(-11.2f, 1.35f, 13.32f, -10.5f, 1.8f, 13.36f, 130, 200, 220);

    // flower planters
    gplanter(-14.2f, -0.5f); gplanter(14.2f, -0.5f); gplanter(-14.2f, 12.6f); gplanter(14.2f, 12.6f);
    gplanter(-27.2f, -19.5f); gplanter(-16.8f, -19.5f);

    for (int i = 0; i < BENCH_N; i++) gbench(BENCHES[i][0], BENCHES[i][1], (int)BENCHES[i][2]);
    for (int i = 0; i < LAMP_N; i++) glamp(LAMPS[i][0], LAMPS[i][1]);
    for (int i = 0; i < TREE_N; i++) gtree(TREES[i][0], TREES[i][1], TREES[i][2]);
}

// The arch stands at z = 31.7 m; it is recorded around that origin so no vertex goes past the v16 limit
// (a world-space z above 32 m wraps to -32 m and turns the arch into a sheet across the whole square).
#define ARCH_Z 31.7f
static void build_arch(void)
{
    arch_tex = load_pal16(fs_arch_bin, 128, 64);
    rec_begin(); poly(31, 0); BIND(0);
    box(-3.7f, 0, 31.3f - ARCH_Z, -2.9f, 4.6f, 32.1f - ARCH_Z, 150, 112, 72);
    box(2.9f, 0, 31.3f - ARCH_Z, 3.7f, 4.6f, 32.1f - ARCH_Z, 150, 112, 72);
    box(-3.9f, 4.6f, 31.2f - ARCH_Z, 3.9f, 5.1f, 32.2f - ARCH_Z, 126, 94, 60);
    BIND(arch_tex); BEGIN(GL_QUADS); C(255, 255, 255);
    T(0, 64); V(3.2f, 3.05f, 31.2f - ARCH_Z); T(128, 64); V(-3.2f, 3.05f, 31.2f - ARCH_Z); T(128, 0); V(-3.2f, 4.65f, 31.2f - ARCH_Z); T(0, 0); V(3.2f, 4.65f, 31.2f - ARCH_Z);
    T(0, 64); V(-3.2f, 3.05f, 32.25f - ARCH_Z); T(128, 64); V(3.2f, 3.05f, 32.25f - ARCH_Z); T(128, 0); V(3.2f, 4.65f, 32.25f - ARCH_Z); T(0, 0); V(-3.2f, 4.65f, 32.25f - ARCH_Z);
    END(); BIND(0);
    dl_arch = rec_end();
}

static void build_square(void)
{
    tGrass = load_tex(w_grass_bin, 64, 64, 1);
    tWalk = load_tex(w_walk_bin, 64, 64, 1);
    tField = load_tex(w_field_bin, 64, 64, 1);
    rec_pool(town_geom_pool, REC_WORDS(town_geom_pool));
    for (gq = 0; gq < 4; gq++) {
        gox = QC[gq][0]; goz = QC[gq][1];
        rec_begin();
        poly(31, 0);
        BIND(tGrass); BEGIN(GL_QUADS); C(230, 240, 220);
        grass_cut(PAVE, PAVE_N, 8);
        END();
        BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
        for (int i = 0; i < PAVE_N; i++) gquad(PAVE[i][0], PAVE[i][1], PAVE[i][2], PAVE[i][3], 0, 12);
        END();
        BIND(0);
        build_props();
        dl_ground[gq] = rec_end();
    }
    for (int i = 0; i < FB_BLDG_N; i++) {
        const FbBldgDef *b = &FB_BLDGS[i];
        btex[i] = load_pal16(b->tex, 128, 64);
        rec_begin();
        poly(31, 0);
        BIND(0);
        float w = (b->x1 - b->x0) / 2, d = (b->z1 - b->z0) / 2, h = b->h;
        box(-w, 0, -d, w, h, d, b->r, b->g, b->b);
        box(-w - 0.2f, h, -d - 0.2f, w + 0.2f, h + 0.35f, d + 0.2f, b->rr, b->rg, b->rb);
        box(w * 0.35f, h + 0.35f, -d * 0.4f, w * 0.35f + 0.7f, h + 1.3f, -d * 0.4f + 0.7f, 150, 110, 96);
        float fz = b->face == 0 ? d + 0.03f : -d - 0.03f, fw = w > 9 ? 9 : w, fh = h > 6 ? 6 : h;
        BIND(btex[i]); BEGIN(GL_QUADS); C(255, 255, 255);
        if (b->face == 0) { T(0, 64); V(-fw, 0, fz); T(128, 64); V(fw, 0, fz); T(128, 0); V(fw, fh, fz); T(0, 0); V(-fw, fh, fz); }
        else { T(0, 64); V(fw, 0, fz); T(128, 64); V(-fw, 0, fz); T(128, 0); V(-fw, fh, fz); T(0, 0); V(fw, fh, fz); }
        END(); BIND(0);
        float mz = b->face == 0 ? d : -d - 1.2f;
        box(-1.1f, 0.01f, mz, 1.1f, 0.04f, mz + 1.2f, 240, 220, 80);
        dl_bldg[i] = rec_end();
    }
    build_arch();
    rec_pool(NULL, 0);
    built = 1;
}

void square_begin(void)
{
    if (!built) build_square();
}

// ---------------------------------------------------------------- collision
static int blocked(float x, float z)
{
    if (x < -32.2f || x > 32.2f || z < -32.2f || z > 32.2f) return 1;
    for (int i = 0; i < FB_BLDG_N; i++) {
        const FbBldgDef *b = &FB_BLDGS[i];
        if (x > b->x0 - 0.45f && x < b->x1 + 0.45f && z > b->z0 - 0.45f && z < b->z1 + 0.45f) return 1;
    }
    if (x * x + (z - 6.0f) * (z - 6.0f) < 12.25f) return 1;                  // fountain (radius 3.5 m)
    if (z > 30.9f && fabsf(x) < 4.2f) return 1;                               // the welcome arch: the south gate is closed until FB-7
    for (int i = 0; i < SOLID_N; i++)
        if (x > SOLID[i][0] - 0.35f && x < SOLID[i][2] + 0.35f && z > SOLID[i][1] - 0.35f && z < SOLID[i][3] + 0.35f) return 1;
    for (int i = 0; i < TREE_N; i++) {
        float dx = x - TREES[i][0], dz = z - TREES[i][1];
        if (dx * dx + dz * dz < 0.30f) return 1;
    }
    for (int i = 0; i < LAMP_N; i++) {
        float dx = x - LAMPS[i][0], dz = z - LAMPS[i][1];
        if (dx * dx + dz * dz < 0.09f) return 1;
    }
    for (int i = 0; i < BENCH_N; i++) {
        float bx = BENCHES[i][0], bz = BENCHES[i][1];
        if (BENCHES[i][2] <= 1) { if (x > bx - 1.4f && x < bx + 1.4f && z > bz - 0.5f && z < bz + 0.5f) return 1; }
        else { if (x > bx - 0.5f && x < bx + 0.5f && z > bz - 1.4f && z < bz + 1.4f) return 1; }
    }
    for (int i = 0; i < 2; i++) {
        float dx = x - TABLES[i][0], dz = z - TABLES[i][1];
        if (dx * dx + dz * dz < 1.1f) return 1;
    }
    { float dx = x - MAYA_X, dz = z - MAYA_Z; if (dx * dx + dz * dz < 0.36f) return 1; }
    return 0;
}

// ---------------------------------------------------------------- drawing
static int in_view(float dx, float dz, float fx, float fz, float rad) { return dx * fx + dz * fz > -rad; }

static void draw_square(float camx, float camz, float fx, float fz)
{
    for (int q = 0; q < 4; q++) {
        float qx0 = QC[q][0] - 20.0f, qx1 = QC[q][0] + 20.0f, qz0 = QC[q][1] - 20.0f, qz1 = QC[q][1] + 20.0f;
        float ddx = camx < qx0 ? qx0 - camx : (camx > qx1 ? camx - qx1 : 0.0f);
        float ddz = camz < qz0 ? qz0 - camz : (camz > qz1 ? camz - qz1 : 0.0f);
        if (ddx * ddx + ddz * ddz > 1600.0f) continue;
        float c0 = (qx0 - camx) * fx + (qz0 - camz) * fz, c1 = (qx1 - camx) * fx + (qz0 - camz) * fz;
        float c2 = (qx0 - camx) * fx + (qz1 - camz) * fz, c3 = (qx1 - camx) * fx + (qz1 - camz) * fz;
        if (c0 < -12.0f && c1 < -12.0f && c2 < -12.0f && c3 < -12.0f) continue;
        glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); glCallList(dl_ground[q]); glPopMatrix(1);
    }
    for (int i = 0; i < FB_BLDG_N; i++) {
        const FbBldgDef *b = &FB_BLDGS[i];
        float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f, dx = bx - camx, dz = bz - camz;
        if (dx * dx + dz * dz > 2200.0f) continue;
        float bw = (b->x1 - b->x0) * 0.5f, bd = (b->z1 - b->z0) * 0.5f;
        if (!in_view(dx, dz, fx, fz, (bw > bd ? bw : bd) + 1.5f)) continue;
        glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); glCallList(dl_bldg[i]); glPopMatrix(1);
    }
    { float dx = 0 - camx, dz = ARCH_Z - camz; if (dx * dx + dz * dz < 2200.0f && dx * fx + dz * fz > 4.2f) { glPushMatrix(); glTranslatef(0, 0, ARCH_Z * SC); glCallList(dl_arch); glPopMatrix(1); } }
}

static void sky_now(void)
{
    int h = fb_clock_min / 60, r = 14, g = 20, b = 30;
    if (h >= 22 || h < 5) { r = 2; g = 3; b = 10; }
    else if (h < 7) { r = r * 2 / 3; g = g * 2 / 3; b = b * 3 / 4; }
    else if (h >= 20) { r = r * 3 / 4; g = g * 2 / 3; b = b * 3 / 4; }
    else if (h >= 18) { r = r * 9 / 10; g = g * 4 / 5; b = b * 9 / 10; }
    glClearColor(r, g, b, 31);
}

static void walk_pose(Pose *p, float walk, float speed, int run)
{
    memset(p, 0, sizeof *p);
    float s = sinf(walk), amp = speed > 0.001f ? 1.0f : 0.0f;
    p->sh[0] = 8 - 22 * s * amp * (run ? 1.6f : 1); p->sh[1] = 8 + 22 * s * amp * (run ? 1.6f : 1);
    p->roll[0] = p->roll[1] = 10; p->el[0] = p->el[1] = run && amp ? 80 : 14;
    p->hip[0] = 24 * s * amp * (run ? 1.4f : 1); p->hip[1] = -24 * s * amp * (run ? 1.4f : 1);
    p->kn[0] = (s < 0 ? -s * 34 : 4) * amp + 3; p->kn[1] = (s > 0 ? s * 34 : 4) * amp + 3;
    p->hroll[0] = p->hroll[1] = 4;
    p->torso = run && amp ? 12 : sinf(frame * 0.06f) * 1.2f;
    p->py = -MAT_Y - fabsf(s) * 0.03f * amp + sinf(frame * 0.06f) * 0.006f;
}

// The attract camera over the square, behind the title screen.
void square_attract_top(void)
{
    frame++;
    float t = frame * 0.009f;
    float camx = sinf(t) * 15.5f, camz = 4.0f + cosf(t) * 16.5f;
    float tx = 0, tz = -2.0f, dx = tx - camx, dz = tz - camz, l = sqrtf(dx * dx + dz * dz);
    if (l < 0.01f) l = 1;
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camx * SC, 8.5f * SC, camz * SC, tx * SC, 1.2f * SC, tz * SC, 0, 1, 0);
    draw_square(camx, camz, dx / l, dz / l);
    lights_on();
    Pose mp; walk_pose(&mp, 0, 0, 0);
    wr_lod = 1; draw_wrestler(&fb_maya_look, MAYA_X, MAYA_Z, 35, &mp, 3); wr_lod = 0;
    sky_now();
    glFlush(0);
}

// ---------------------------------------------------------------- bottom screen
enum { PR_NONE, PR_BLDG, PR_MAYA, PR_SOUTH, PR_EAST };
static int prompt, prompt_i, paused, psel;

static const char *zone_at(float x, float z)
{
    if (z > 16.5f && x < -10.0f) return "HOME WORKSHOP";
    if (z > 11.0f && x > 6.0f) return "OUTDOOR MARKET";
    if (z < -10.5f) return x < 0 ? "SUNNY SIDE CAFE" : "TOWN HALL AND STAGE";
    if (x > 19.0f) return "BUS STOP";
    if (x < -16.5f && z > -17.0f && z < 14.0f) return "THE PARK";
    return "FOUNTAIN PLAZA";
}

static void draw_map(u16 *fb, float px, float pz)
{
    const int mx = 8, my = 34, ms = 104;
    #define MPX(x) (mx + (int)(((x) + 32.5f) * (ms / 65.0f)))
    #define MPZ(z) (my + (int)(((z) + 32.5f) * (ms / 65.0f)))
    fill_rect(fb, mx - 2, my - 2, mx + ms + 2, my + ms + 2, RGB15(29, 23, 7));
    fill_rect(fb, mx, my, mx + ms, my + ms, RGB15(8, 15, 10));
    for (int i = 0; i < PAVE_N; i++)
        fill_rect(fb, MPX(PAVE[i][0]), MPZ(PAVE[i][1]), MPX(PAVE[i][2]), MPZ(PAVE[i][3]), RGB15(16, 17, 22));
    fill_rect(fb, MPX(6), MPZ(-17.2f), MPX(15), MPZ(-12.8f), RGB15(12, 12, 22));          // stage
    for (int i = 0; i < FB_BLDG_N; i++) {
        const FbBldgDef *b = &FB_BLDGS[i];
        fill_rect(fb, MPX(b->x0), MPZ(b->z0), MPX(b->x1), MPZ(b->z1), RGB15(b->r >> 3, b->g >> 3, b->b >> 3));
    }
    fill_rect(fb, MPX(-3.1f), MPZ(31.2f), MPX(3.1f), MPZ(31.8f), RGB15(31, 25, 9));      // the welcome arch
    fill_rect(fb, MPX(-2.5f), MPZ(3.5f), MPX(2.5f), MPZ(8.5f), RGB15(6, 16, 28));        // fountain water
    fill_rect(fb, MPX(-0.5f), MPZ(5.5f), MPX(0.5f), MPZ(6.5f), RGB15(24, 24, 26));
    static const u8 ST[4][3] = { { 216, 84, 92 }, { 52, 150, 150 }, { 230, 180, 60 }, { 132, 84, 180 } };
    for (int i = 0; i < 4; i++)
        fill_rect(fb, MPX(SOLID[i][0]), MPZ(SOLID[i][1]), MPX(SOLID[i][2]), MPZ(SOLID[i][3]), RGB15(ST[i][0] >> 3, ST[i][1] >> 3, ST[i][2] >> 3));
    fill_rect(fb, MPX(23), MPZ(-2.2f), MPX(28.4f), MPZ(1.1f), RGB15(6, 12, 24));         // bus shelter
    for (int i = 0; i < TREE_N; i++)
        fill_rect(fb, MPX(TREES[i][0]) - 1, MPZ(TREES[i][1]) - 1, MPX(TREES[i][0]) + 2, MPZ(TREES[i][1]) + 2, RGB15(4, 17, 6));
    fill_rect(fb, MPX(MAYA_X) - 1, MPZ(MAYA_Z) - 1, MPX(MAYA_X) + 3, MPZ(MAYA_Z) + 3, RGB15(31, 11, 20));
    int ppx = MPX(px), ppz = MPZ(pz);
    if (ppx < mx + 1) ppx = mx + 1;
    if (ppx > mx + ms - 5) ppx = mx + ms - 5;
    if (ppz < my + 1) ppz = my + 1;
    if (ppz > my + ms - 5) ppz = my + ms - 5;
    fill_rect(fb, ppx - 1, ppz - 1, ppx + 5, ppz + 5, RGB15(1, 1, 2));
    fill_rect(fb, ppx, ppz, ppx + 4, ppz + 4, RGB15(31, 27, 8));
    #undef MPX
    #undef MPZ
}

static void prompt_text(char *l1, char *l2)
{
    switch (prompt) {
    case PR_BLDG: strcpy(l1, FB_BLDGS[prompt_i].name); strcpy(l2, FB_BLDGS[prompt_i].note); break;
    case PR_MAYA: strcpy(l1, FB_MAYA_FULL); strcpy(l2, "TALK OPENS IN FB-4"); break;
    case PR_SOUTH: strcpy(l1, "SOUTH GATE"); strcpy(l2, "BOARDWALK OPENS IN FB-7"); break;
    case PR_EAST: strcpy(l1, "EAST ROAD"); strcpy(l2, "BEAD BOULEVARD OPENS IN FB-5"); break;
    default: strcpy(l1, "WALK THE SQUARE"); strcpy(l2, "TRY EVERY DOOR AND THE ARCH"); break;
    }
}

static void hud_draw(float px, float pz)
{
    u16 *fb = ui_back;
    static const char *const WD[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
    char b[48];
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 4 + y / 40, 9 + y / 30));
    fill_rect(fb, 0, 0, 256, 27, RGB15(4, 10, 16));
    fill_rect(fb, 0, 27, 256, 28, RGB15(29, 23, 7));
    draw_text_c(fb, font_big_bin, 128, 4, FB_SQ_NAME, RGB15(31, 26, 10));
    draw_map(fb, px, pz);
    sprintf(b, "%s %02d:%02d", WD[(fb_day_no - 1) % 7], fb_clock_min / 60, fb_clock_min % 60);
    draw_text(fb, font_ui_bin, 122, 34, b, RGB15(31, 27, 10));
    draw_text(fb, font_ui_bin, 122, 50, "YOU ARE IN", RGB15(15, 17, 23));
    draw_text_fit(fb, font_big_bin, 186, 62, zone_at(px, pz), RGB15(31, 31, 31), 130);
    draw_text(fb, font_ui_bin, 122, 90, FB_MAYA_FULL, RGB15(31, 16, 24));
    draw_text(fb, font_ui_bin, 122, 102, FB_MAYA_CIRCLE, RGB15(23, 21, 14));
    draw_text(fb, font_ui_bin, 122, 120, "D-PAD: WALK / TURN", RGB15(18, 20, 26));
    draw_text(fb, font_ui_bin, 122, 132, "HOLD R: RUN", RGB15(18, 20, 26));
    draw_text(fb, font_ui_bin, 122, 144, "START: MENU", RGB15(18, 20, 26));
    fill_rect(fb, 6, 156, 250, 187, RGB15(29, 23, 7));
    fill_rect(fb, 8, 158, 248, 185, RGB15(7, 9, 16));
    char l1[40], l2[40];
    prompt_text(l1, l2);
    draw_text_fit(fb, font_ui_bin, 128, 163, l1, prompt ? RGB15(31, 27, 10) : RGB15(21, 22, 27), 232);
    draw_text_fit(fb, font_ui_bin, 128, 174, l2, prompt ? RGB15(17, 24, 28) : RGB15(15, 17, 23), 232);
    ui_flip(sub);
}

static void draw_pause(void)
{
    u16 *fb = ui_back;
    fill_rect(fb, 44, 54, 212, 140, RGB15(29, 23, 7));
    fill_rect(fb, 47, 57, 209, 137, RGB15(6, 7, 13));
    draw_text_c(fb, font_big_bin, 128, 62, "PAUSED", RGB15(31, 27, 10));
    draw_text_c(fb, font_ui_bin, 128, 92, psel == 0 ? "> RESUME <" : "RESUME", psel == 0 ? RGB15(31, 27, 10) : RGB15(21, 22, 27));
    draw_text_c(fb, font_ui_bin, 128, 108, psel == 1 ? "> BACK TO TITLE <" : "BACK TO TITLE", psel == 1 ? RGB15(31, 27, 10) : RGB15(21, 22, 27));
    draw_text_c(fb, font_ui_bin, 128, 124, "UP/DOWN + A   START/B: RESUME", RGB15(16, 17, 23));
    ui_flip(sub);
}

// ---------------------------------------------------------------- the square loop
void world_run(u16 *subfb, int from_title)
{
    sub = subfb;
    float px = 0, pz = 22, pyaw = 180, camyaw = 180, walk = 0, speed = 0;
    float maya_yaw = 35;
    int quit = 0, last_prompt = -1, last_pi = -1, last_paused = 4;
    paused = 0; psel = 0; prompt = PR_NONE; prompt_i = 0;
    while (!quit) {
        frame++;
        if ((frame & 31) == 0) { if (++fb_clock_min >= 1440) { fb_clock_min = 0; fb_day_no++; } }
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        int run = (kh & KEY_R) != 0;
        if (paused) {
            if (kd & (KEY_START | KEY_B)) { paused = 0; sfx(SFX_UI); }
            else if (kd & (KEY_UP | KEY_DOWN)) { psel ^= 1; sfx(SFX_UI); }
            else if (kd & KEY_A) { if (psel == 1) { quit = 1; sfx(SFX_OK); } else { paused = 0; sfx(SFX_UI); } }
            speed = 0;
        } else {
            if (kd & KEY_START) { paused = 1; psel = 0; sfx(SFX_UI); }
            else {
                if (kh & KEY_LEFT) camyaw += 2.2f;
                if (kh & KEY_RIGHT) camyaw -= 2.2f;
                float pu = ((kh & KEY_UP) ? 1.0f : 0.0f) - ((kh & KEY_DOWN) ? 1.0f : 0.0f);
                float fx0 = sinf(camyaw / 57.3f), fz0 = cosf(camyaw / 57.3f);
                float dx = fx0 * pu, dz = fz0 * pu;
                speed = 0;
                if (dx || dz) {
                    float l = sqrtf(dx * dx + dz * dz), sp = run ? 0.095f : 0.05f;
                    float nx = px + dx / l * sp, nz = pz + dz / l * sp;
                    if (!blocked(nx, pz)) px = nx;
                    if (!blocked(px, nz)) pz = nz;
                    float ty = atan2f(dx, dz) * 57.3f, d2 = ty - pyaw;
                    while (d2 > 180) d2 -= 360;
                    while (d2 < -180) d2 += 360;
                    pyaw += d2 * 0.3f;
                    speed = sp; walk += run ? 0.32f : 0.2f;
                }
                // the prompt: a shop door, Maya, the south gate or the east road
                prompt = PR_NONE; prompt_i = 0;
                for (int i = 0; i < FB_BLDG_N; i++) {
                    const FbBldgDef *b = &FB_BLDGS[i];
                    float ddx = (b->x0 + b->x1) * 0.5f - px, ddz = (b->face == 0 ? b->z1 + 0.9f : b->z0 - 0.9f) - pz;
                    if (ddx * ddx + ddz * ddz < 4.4f) { prompt = PR_BLDG; prompt_i = i; }
                }
                { float mdx = px - MAYA_X, mdz = pz - MAYA_Z; if (mdx * mdx + mdz * mdz < 5.8f && prompt == PR_NONE) prompt = PR_MAYA; }
                if (prompt == PR_NONE && px > 28.6f && pz > 1.4f && pz < 6.6f) prompt = PR_EAST;
                if (prompt == PR_NONE && pz > 30.0f && fabsf(px) < 3.0f) prompt = PR_SOUTH;
                if (kd & KEY_A) { if (prompt != PR_NONE) sfx(SFX_BELL); else sfx(SFX_UI); }
            }
        }
        // follow camera: 7.5 m behind the player and 4.8 m up, pulled in when a wall is in the way
        float scy = sinf(camyaw / 57.3f), ccy = cosf(camyaw / 57.3f);
        float dist = 7.5f, camx = px - scy * dist, camz = pz - ccy * dist;
        {   // pull the camera in at the first solid on the way back (not only at the end point), so it never
            // rests inside a stall or a wall; it also stays north of the welcome arch
            for (float d = 0.25f; d <= 7.5f; d += 0.25f) {
                float tx = px - scy * d, tz = pz - ccy * d;
                if (blocked(tx, tz) || (fabsf(tx) < 4.3f && tz > 30.7f)) { dist = d - 0.3f; if (dist < 1.2f) dist = 1.2f; break; }
            }
            camx = px - scy * dist; camz = pz - ccy * dist;
        }
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt(camx * SC, 4.8f * SC, camz * SC, (px + scy * 4.0f) * SC, 2.2f * SC, (pz + ccy * 4.0f) * SC, 0, 1, 0);
        draw_square(camx, camz, scy, ccy);
        lights_on();
        Pose pp; walk_pose(&pp, walk, speed, run);
        wr_lod = 1;
        draw_wrestler(&fb_player_look, px, pz, pyaw, &pp, 2);
        {   // Maya turns toward the player when they come close; she stands by the park corner for now (talk is FB-4)
            float mdx = px - MAYA_X, mdz = pz - MAYA_Z, md = sqrtf(mdx * mdx + mdz * mdz);
            if (md < 3.2f) {
                float ty = atan2f(mdx, mdz) * 57.3f, dd = ty - maya_yaw;
                while (dd > 180) dd -= 360;
                while (dd < -180) dd += 360;
                maya_yaw += dd * 0.15f;
            }
            Pose mp; walk_pose(&mp, 0, 0, 0);
            mp.torso = 3 + sinf(frame * 0.05f) * 2;
            draw_wrestler(&fb_maya_look, MAYA_X, MAYA_Z, maya_yaw, &mp, 3);
        }
        wr_lod = 0;
        fb_dbg_px = px; fb_dbg_pz = pz; fb_dbg_yaw = camyaw; fb_dbg_prompt = prompt;
        sky_now();
        glFlush(0);
        swiWaitForVBlank();
        if (paused) { draw_pause(); }
        else if (last_paused == 1 || ((frame & 7) == 0) || prompt != last_prompt || prompt_i != last_pi) hud_draw(px, pz);
        last_paused = paused; last_prompt = prompt; last_pi = prompt_i;
    }
    glClearColor(6, 9, 14, 31);
}
