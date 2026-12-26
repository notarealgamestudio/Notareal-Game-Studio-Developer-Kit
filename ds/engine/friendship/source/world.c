// Friendship Bracelets (DS) - the 3D town: all eight districts on the ICW town renderer.
// Each district is a 64 m plot laid out from ds/kit/nrlife_data.js: shops on the north row, venues on the
// south row, a paved plaza in the middle, plus lamps, trees and benches. Geometry is recorded once per
// district into display lists (moved by matrices only), characters are put together when a district loads,
// and the follow camera pulls in at the first solid behind the player (ICW town values: 7.5 m back,
// 4.8 m up, 4 m look-ahead, 0.05 / 0.095 m walk / run, 2.2 deg turn).
#include "fb.h"
#include "fs_data.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#pragma GCC optimize("Os")

#include "w_grass_bin.h"
#include "w_walk_bin.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"

int fb_clock_min = 9 * 60, fb_day_no = 1;
// Player state mirrored for headless tools (ds/tools/fb_bot.py reads these through the ELF symbols).
float fb_dbg_px, fb_dbg_pz, fb_dbg_yaw;
int fb_dbg_prompt_i;   // debug: index that the current prompt refers to (building or person)
int fb_dbg_prompt, fb_dbg_dist, fb_dbg_screen;
int fb_quit_to_title;

u16 *fb_sub;
static const float QC[4][2] = { { -20, -20 }, { 20, -20 }, { -20, 20 }, { 20, 20 } };
static int tGrass, tWalk;
static const u32 *dl_ground[4], *dl_bldg[FB_BLDG_N], *dl_prop[32];
static const u32 *dl_fount;
static float prop_x[32], prop_z[32];
static u8 prop_t[32];
static int nprop, cur_dist = -1, built;
static float gox, goz;
static int gq;

#define MAX_PAVE 24
static float PAVE[MAX_PAVE][4];
static int npave;
static int map_bg_dirty = 1;               // the cached map base must be rebuilt

// ---------------------------------------------------------------- looks of the people in this district
static Look npc_looks[12];
static int look_owner[12], nlooks;
static Look preview_look;
static int preview_ok;

// ---------------------------------------------------------------- district geometry
static void gquad(float x0, float z0, float x1, float z1, float y, float tpm)
{
    float sx = x1 - x0, sz = z1 - z0;
    int nx = (int)(sx / 20.0f + 0.999f), nz = (int)(sz / 20.0f + 0.999f);
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
            float a0 = x0 + sx * i / nx, a1 = x0 + sx * (i + 1) / nx, b0 = z0 + sz * j / nz, b1 = z0 + sz * (j + 1) / nz;
            float cx = (a0 + a1) / 2, cz = (b0 + b1) / 2;
            if (((cx >= 0) + 2 * (cz >= 0)) != gq) continue;
            int u0 = (int)((a0 + 32) * tpm) % 1024, v0 = (int)((b0 + 32) * tpm) % 1024, u1 = u0 + (int)((a1 - a0) * tpm), v1 = v0 + (int)((b1 - b0) * tpm);
            T(u0, v0); V(a0 - gox, y, b0 - goz); T(u1, v0); V(a1 - gox, y, b0 - goz);
            T(u1, v1); V(a1 - gox, y, b1 - goz); T(u0, v1); V(a0 - gox, y, b1 - goz);
        }
}
static void grass_cut(const float (*r)[4], int n, float tpm)
{
    float xs[64], zs[64]; int nx = 0, nz = 0;
    xs[nx++] = -32; xs[nx++] = 32; zs[nz++] = -32; zs[nz++] = 32;
    for (int i = 0; i < n; i++) { xs[nx++] = r[i][0]; xs[nx++] = r[i][2]; zs[nz++] = r[i][1]; zs[nz++] = r[i][3]; }
    for (int i = 0; i < nx; i++) for (int j = i + 1; j < nx; j++) if (xs[j] < xs[i]) { float t = xs[i]; xs[i] = xs[j]; xs[j] = t; }
    for (int i = 0; i < nz; i++) for (int j = i + 1; j < nz; j++) if (zs[j] < zs[i]) { float t = zs[i]; zs[i] = zs[j]; zs[j] = t; }
    for (int a = 0; a + 1 < nx; a++) for (int b = 0; b + 1 < nz; b++) {
        float x0 = xs[a], x1 = xs[a + 1], z0 = zs[b], z1 = zs[b + 1];
        if (x1 - x0 < 0.01f || z1 - z0 < 0.01f || x0 < -32 || x1 > 32 || z0 < -32 || z1 > 32) continue;
        float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; int covered = 0;
        for (int i = 0; i < n; i++) if (cx > r[i][0] && cx < r[i][2] && cz > r[i][1] && cz < r[i][3]) { covered = 1; break; }
        if (!covered) gquad(x0, z0, x1, z1, 0, tpm);
    }
}

static int in_bldg_range(int d, float x, float z, float m)
{
    for (int i = 0; i < FB_BLDG_N; i++) {
        const FbBldg *b = &FB_BLDGS[i];
        if (b->dist != d) continue;
        if (x > b->x - b->w / 2 - m && x < b->x + b->w / 2 + m && z > b->z - b->d / 2 - m && z < b->z + b->d / 2 + m) return 1;
    }
    return 0;
}
static void add_prop(int type, float x, float z)
{
    if (nprop >= 32) return;
    prop_t[nprop] = (u8)type; prop_x[nprop] = x; prop_z[nprop] = z; nprop++;
}
static void build_prop(const u8 *t, float x, float z)
{
    int type = *t;
    (void)x; (void)z;           // list is built at the origin and placed by its matrix in draw_district
    if (type == 0) {            // lamp
        tbox(-0.08f, 0, -0.08f, 0.08f, 3.4f, 0.08f, FX_C_LAMP);
        tbox(-0.20f, 3.4f, -0.20f, 0.20f, 3.75f, 0.20f, FX_C_LAMPLIT);
        tbox(-0.26f, 3.75f, -0.26f, 0.26f, 3.85f, 0.26f, FX_C_DARK);
    } else if (type == 1) {     // tree
        tbox(-0.15f, 0, -0.15f, 0.15f, 1.7f, 0.15f, FX_C_TRUNK);
        tbox(-1.05f, 1.5f, -1.05f, 1.05f, 3.1f, 1.05f, FX_C_LEAF);
        tbox(-0.72f, 2.9f, -0.72f, 0.72f, 4.0f, 0.72f, FX_C_LEAF2);
        if (cur_dist == 0 || cur_dist == 5) tbox(-0.95f, 2.1f, -0.95f, -0.55f, 2.5f, -0.55f, FX_C_FLOWER);
    } else {                    // bench facing the plaza
        tbox(-1.25f, 0.40f, -0.30f, 1.25f, 0.50f, 0.30f, FX_C_BENCH);
        tbox(-1.25f, 0.50f, 0.22f, 1.25f, 1.08f, 0.34f, FX_C_BENCH2);
        tbox(-1.12f, 0, -0.24f, -1.00f, 0.40f, 0.24f, FX_C_METAL);
        tbox(1.00f, 0, -0.24f, 1.12f, 0.40f, 0.24f, FX_C_METAL);
    }
}

static void build_district(int d)
{
    const FbDistrict *D = &FB_DISTRICTS[d];
    tGrass = tGrass ? tGrass : load_tex(w_grass_bin, 64, 64, 1);
    tWalk = tWalk ? tWalk : load_tex(w_walk_bin, 64, 64, 1);
    // paved plaza, ring and the path to every door
    npave = 0;
    PAVE[npave][0] = -13; PAVE[npave][1] = -9; PAVE[npave][2] = 13; PAVE[npave][3] = 9; npave++;
    PAVE[npave][0] = -27; PAVE[npave][1] = -9; PAVE[npave][2] = 27; PAVE[npave][3] = -7; npave++;
    PAVE[npave][0] = -27; PAVE[npave][1] = 7; PAVE[npave][2] = 27; PAVE[npave][3] = 9; npave++;
    for (int i = 0; i < D->bn && npave < MAX_PAVE; i++) {
        const FbBldg *b = &FB_BLDGS[D->b0 + i];
        int row = b->row;
        PAVE[npave][0] = b->doorx - 1.2f; PAVE[npave][2] = b->doorx + 1.2f;
        if (row == 0) { PAVE[npave][1] = b->doorz - 0.7f; PAVE[npave][3] = -9; }
        else { PAVE[npave][1] = 9; PAVE[npave][3] = b->doorz + 0.7f; }
        if (PAVE[npave][3] - PAVE[npave][1] > 0.2f) npave++;
    }
    rec_pool(town_geom_pool, REC_WORDS(town_geom_pool));
    rec_pool_reset(town_geom_pool);
    for (gq = 0; gq < 4; gq++) {
        gox = QC[gq][0]; goz = QC[gq][1];
        rec_begin();
        poly_fog(0);                                 // lit, textured ground: the one thing the fog eats
        BIND(tGrass); BEGIN(GL_QUADS); C(226, 238, 214);
        grass_cut(PAVE, npave, 8);
        END();
        BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
        for (int i = 0; i < npave; i++) gquad(PAVE[i][0], PAVE[i][1], PAVE[i][2], PAVE[i][3], 0, 12);
        END();
        // boundary hedges (cel shaded, fog free)
        BIND(fx_toon_tex); poly_toon(0);
        tbox(-33, 0, -33, 33, 1.15f, -32.2f, FX_C_HEDGE);
        tbox(-33, 0, 32.2f, 33, 1.15f, 33, FX_C_HEDGE);
        tbox(-33, 0, -32.2f, -32.2f, 1.15f, 32.2f, FX_C_HEDGE);
        tbox(32.2f, 0, -32.2f, 33, 1.15f, 32.2f, FX_C_HEDGE);
        dl_ground[gq] = rec_end();
    }
    // buildings: cel-shaded boxes coloured by their atlas blocks (base = 2*i, roof = 2*i+1 of FB_BLDGS)
    for (int i = 0; i < D->bn; i++) {
        const FbBldg *b = &FB_BLDGS[D->b0 + i];
        int sb = (D->b0 + i) * 2, rb = sb + 1;
        rec_begin();
        BIND(fx_toon_tex);
        poly_toon(0);
        float w = b->w / 2, dd = b->d / 2, h = b->h;
        tbox(-w, 0, -dd, w, h, dd, sb);
        tbox(-w - 0.25f, h, -dd - 0.25f, w + 0.25f, h + 0.4f, dd + 0.25f, rb);
        tbox(-w * 0.3f, h + 0.4f, -dd * 0.4f, -w * 0.3f + 0.8f, h + 1.4f, -dd * 0.4f + 0.8f, FX_C_ROOFBOX);
        // plaza-facing wall at z = +dd for the north row, z = -dd for the south row
        float zf = b->row == 0 ? dd + 0.03f : -dd - 0.03f;
        int zdir = b->row == 0 ? 1 : -1;
        float za = zf, zb = zf + zdir * 0.10f;
        float z0 = za < zb ? za : zb, z1 = za < zb ? zb : za;
        // door with frame and glass
        tbox(-1.05f, 0, z0, 1.05f, 2.55f, z1, FX_C_CREAM);
        tbox(-0.88f, 0, z0 - 0.03f, 0.88f, 2.35f, z1 + 0.03f, FX_C_WOOD);
        tbox(-0.66f, 1.25f, z0 - 0.055f, 0.66f, 2.2f, z1 + 0.055f, FX_C_DOORGLASS);
        tbox(0.52f, 1.02f, z0 - 0.075f, 0.64f, 1.14f, z1 + 0.075f, FX_C_HANDLE);
        // two windows
        for (int k = 0; k < 2; k++) {
            float wxc = (k ? 1 : -1) * (w * 0.55f + 0.8f);
            if (wxc < -w + 1.2f) wxc = (k ? 1 : -1) * 1.9f;
            if (wxc > w - 1.2f) wxc = (k ? 1 : -1) * 1.9f;
            tbox(wxc - 0.9f, 1.15f, z0, wxc + 0.9f, 2.55f, z1, FX_C_CREAM);
            tbox(wxc - 0.72f, 1.3f, z0 - 0.03f, wxc + 0.72f, 2.4f, z1 + 0.03f, FX_C_WINGLASS);
            tbox(wxc - 0.05f, 1.3f, z0 - 0.05f, wxc + 0.05f, 2.4f, z1 + 0.05f, FX_C_CREAM);
        }
        // striped awning over the door and sign board in the roof colour
        for (int k = 0; k < 7; k++) {
            float ax0 = -w + 0.3f + (2 * w - 0.6f) * k / 7.0f, ax1 = -w + 0.3f + (2 * w - 0.6f) * (k + 1) / 7.0f;
            float az0 = b->row == 0 ? dd + 0.05f : -dd - 1.05f, az1 = b->row == 0 ? dd + 1.05f : -dd - 0.05f;
            tbox(ax0, 2.75f, az0, ax1, 2.95f, az1, (k & 1) ? FX_C_CREAM : rb);
        }
        tbox(-w * 0.6f, 3.25f, b->row == 0 ? dd + 0.02f : -dd - 0.14f, w * 0.6f, 4.15f, b->row == 0 ? dd + 0.14f : -dd - 0.02f, rb);
        tbox(-w * 0.55f, 3.45f, b->row == 0 ? dd + 0.15f : -dd - 0.17f, w * 0.55f, 3.95f, b->row == 0 ? dd + 0.18f : -dd - 0.15f, FX_C_GOLD);
        dl_bldg[i] = rec_end();
    }
    // props: lamps, benches, trees placed where they do not collide with a building
    nprop = 0;
    static const float LAMP[][2] = { { -12.5f, -11.5f }, { 12.5f, -11.5f }, { -12.5f, 11.5f }, { 12.5f, 11.5f }, { 0, 12.8f } };
    for (int i = 0; i < 5; i++) {
        float lx = LAMP[i][0], lz = LAMP[i][1];
        if (!in_bldg_range(d, lx, lz, 0.9f)) add_prop(0, lx, lz);
    }
    if (!in_bldg_range(d, -4.5f, 8.2f, 0.9f)) add_prop(2, -4.5f, 8.2f);
    if (!in_bldg_range(d, 4.5f, 8.2f, 0.9f)) add_prop(2, 4.5f, 8.2f);
    if (!in_bldg_range(d, 0, -8.2f, 0.9f)) add_prop(2, 0, -8.2f);
    static const float TREE[][2] = { { -28.5f, -27.0f }, { 28.5f, -27.0f }, { -28.5f, 27.0f }, { 28.5f, 27.0f }, { -29.0f, 0.0f }, { 29.0f, 0.0f }, { -7.5f, 28.5f }, { 7.5f, 28.5f }, { -7.5f, -28.5f }, { 7.5f, -28.5f }, { -22.0f, 0.0f }, { 22.0f, 0.0f } };
    for (int i = 0; i < 12; i++) {
        float tx = TREE[i][0], tz = TREE[i][1];
        if (!in_bldg_range(d, tx, tz, 1.5f) && fabsf(tx) > 3.0f) add_prop(1, tx, tz);
    }
    for (int i = 0; i < nprop; i++) { rec_begin(); BIND(fx_toon_tex); poly_toon(0); build_prop(&prop_t[i], 0, 0); dl_prop[i] = rec_end(); }
    // the plaza fountain (the round feature in the middle of every district); fx_env_sphere() floats a chrome
    // bead over its top every frame
    rec_begin(); BIND(fx_toon_tex); poly_toon(0);
    tbox(-2.4f, 0, -2.4f, 2.4f, 0.45f, 2.4f, FX_C_STONE);
    tbox(-2.0f, 0.45f, -2.0f, 2.0f, 0.5f, 2.0f, FX_C_WATER);
    tbox(-0.3f, 0.5f, -0.3f, 0.3f, 1.6f, 0.3f, FX_C_STONE2);
    tbox(-0.9f, 1.55f, -0.9f, 0.9f, 1.72f, 0.9f, FX_C_STONE3);
    tbox(-0.55f, 1.72f, -0.55f, 0.55f, 1.85f, 0.55f, FX_C_WATER2);
    dl_fount = rec_end();
    rec_pool(NULL, 0);
    built = 1;
}

static void build_looks(int d)
{
    fb_chars_reset();
    fb_dbg_prompt = 21;
    fb_player_look_refresh();
    fb_dbg_prompt = 22;
    nlooks = 0;
    for (int i = 0; i < FB_NPC_N && nlooks < 12; i++) {
        if (FB_NPCS[i].home != d) continue;
        look_owner[nlooks] = i;
        fb_npc_look_with_rel(i, &npc_looks[nlooks]);
        nlooks++;
    }
    fb_dbg_prompt = 23;
    preview_ok = 0;
}

void world_enter(int district, float x, float z, float yaw)
{
    if (district < 0 || district >= FB_DISTRICT_N) district = 0;
    fb_dbg_screen = 10;
    if (district != cur_dist || !built) {
        cur_dist = district;
        build_district(cur_dist);
        fb_dbg_screen = 11;
        build_looks(cur_dist);
        fb_dbg_screen = 12;
    } else {
        // the same district can be re-entered after a look change (creator, a new bracelet): rebuild the looks
        fb_dbg_screen = 20;
        build_looks(cur_dist);
        fb_dbg_screen = 12;
    }
    G.district = (u8)cur_dist; G.discovered |= (u8)(1 << cur_dist);
    G.px = x; G.pz = z; G.yaw = yaw;
    fb_music(cur_dist + 1);
    fb_dbg_dist = cur_dist;
    fb_dbg_screen = 13;
}

// Boot: build the Town Square geometry for the title fly-by only. Character looks are built when a game starts,
// so the title is on screen a few frames after the 0.4 s studio mark (well inside 2 s).
void world_boot(void)
{
    fb_dbg_screen = 10;
    cur_dist = 0;
    build_district(0);
    nlooks = 0;
    preview_ok = 0;
    fb_dbg_screen = 0;
    fb_dbg_dist = 0;
}

void world_travel(int district)
{
    if (district < 0 || district >= FB_DISTRICT_N) return;
    if (district == cur_dist) return;
    cur_dist = district;
    world_enter(district, 0, 8.2f, 180);
}

void world_place_player(int bldg)
{
    if (bldg < 0 || bldg >= FB_BLDG_N) return;
    const FbBldg *b = &FB_BLDGS[bldg];
    G.px = b->doorx; G.pz = b->doorz + (b->row == 0 ? 1.5f : -1.5f);
    G.yaw = b->row == 0 ? 0 : 180;
    world_travel(b->dist);
}

int world_district(void) { return cur_dist; }

void square_begin(void)
{
    if (!built) { cur_dist = 0; build_district(0); }
}

// ---------------------------------------------------------------- collision
static float npc_x[FB_NPC_N], npc_z[FB_NPC_N];
static u8 npc_vis[FB_NPC_N];
static int npc_atb[FB_NPC_N];

static int blocked(float x, float z)
{
    if (x < -30.6f || x > 30.6f || z < -30.6f || z > 30.6f) return 1;
    const FbDistrict *D = &FB_DISTRICTS[cur_dist];
    for (int i = 0; i < D->bn; i++) {
        const FbBldg *b = &FB_BLDGS[D->b0 + i];
        if (x > b->x - b->w / 2 - 0.45f && x < b->x + b->w / 2 + 0.45f && z > b->z - b->d / 2 - 0.45f && z < b->z + b->d / 2 + 0.45f) return 1;
    }
    if (x * x + z * z < 6.25f) return 1;                         // the plaza feature (fountain / flower bed)
    for (int i = 0; i < nprop; i++) {
        float dx = x - prop_x[i], dz = z - prop_z[i];
        float r = prop_t[i] == 1 ? 0.45f : prop_t[i] == 2 ? 0.55f : 0.22f;
        if (prop_t[i] == 2) { if (x > prop_x[i] - 1.35f && x < prop_x[i] + 1.35f && z > prop_z[i] - 0.5f && z < prop_z[i] + 0.5f) return 1; }
        else if (dx * dx + dz * dz < r * r) return 1;
    }
    for (int i = 0; i < FB_NPC_N; i++) {
        if (!npc_vis[i]) continue;
        float dx = x - npc_x[i], dz = z - npc_z[i];
        if (dx * dx + dz * dz < 0.30f) return 1;
    }
    return 0;
}

static void refresh_npcs(void)
{
    map_bg_dirty = 1;
    int count[FB_BLDG_N]; memset(count, 0, sizeof count);
    for (int i = 0; i < FB_NPC_N; i++) {
        npc_vis[i] = 0;
        int b = -1;
        int dist = fb_npc_place(i, &b);
        if (dist != cur_dist || b < 0) continue;
        if (FB_NPCS[i].home != cur_dist) continue;             // visitors at far-away events are handled at the event venue
        int k = count[b]++; npc_atb[i] = b;
        const FbBldg *bb = &FB_BLDGS[b];
        float side = bb->row == 0 ? 1.0f : -1.0f;
        npc_x[i] = bb->doorx + ((k % 3) - 1) * 1.15f;
        npc_z[i] = bb->doorz + side * (1.7f + (k / 3) * 0.95f);
        npc_vis[i] = 1;
    }
}

// ---------------------------------------------------------------- drawing
static int in_view(float dx, float dz, float fx, float fz, float rad) { return dx * fx + dz * fz > -rad; }

static void draw_district(float camx, float camz, float fx, float fz)
{
    for (int q = 0; q < 4; q++) {
        float qx0 = QC[q][0] - 20.0f, qx1 = QC[q][0] + 20.0f, qz0 = QC[q][1] - 20.0f, qz1 = QC[q][1] + 20.0f;
        float c0 = (qx0 - camx) * fx + (qz0 - camz) * fz, c1 = (qx1 - camx) * fx + (qz0 - camz) * fz;
        float c2 = (qx0 - camx) * fx + (qz1 - camz) * fz, c3 = (qx1 - camx) * fx + (qz1 - camz) * fz;
        if (c0 < -14.0f && c1 < -14.0f && c2 < -14.0f && c3 < -14.0f) continue;
        glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); glCallList(dl_ground[q]); glPopMatrix(1);
    }
    const FbDistrict *D = &FB_DISTRICTS[cur_dist];
    for (int i = 0; i < D->bn; i++) {
        const FbBldg *b = &FB_BLDGS[D->b0 + i];
        float dx = b->x - camx, dz = b->z - camz;
        if (dx * dx + dz * dz > 2200.0f) continue;
        if (!in_view(dx, dz, fx, fz, (b->w + b->d) * 0.5f + 2.0f)) continue;
        glPushMatrix(); glTranslatef(b->x * SC, 0, b->z * SC); glCallList(dl_bldg[i]); glPopMatrix(1);
    }
    for (int i = 0; i < nprop; i++) {
        float dx = prop_x[i] - camx, dz = prop_z[i] - camz;
        if (dx * dx + dz * dz > 1600.0f) continue;
        if (!in_view(dx, dz, fx, fz, 2.5f)) continue;
        glPushMatrix(); glTranslatef(prop_x[i] * SC, 0, prop_z[i] * SC); glCallList(dl_prop[i]); glPopMatrix(1);
    }
    // plaza feature: a round fountain basin in the district's colour
    { float fdx = 0 - camx, fdz = 0 - camz;
      if (fdx * fdx + fdz * fdz < 2000.0f) glCallList(dl_fount);
    }
    (void)D;
}

static void sky_now(void)
{
    fx_set_sky(cur_dist, G.min / 60);        // pre-rendered sky panorama palette + fog colour for the hour/district
    glClearColor(0, 0, 0, 0);                // 3D rear plane is transparent: the BG2 sky shows behind the world
}

static void walk_pose(Pose *p, float walk, float speed, int run)
{
    memset(p, 0, sizeof *p);
    float s = sinf(walk), amp = speed > 0.001f ? 1.0f : 0.0f;
    p->sh[0] = 8 - 22 * s * amp * (run ? 1.6f : 1); p->sh[1] = 8 + 22 * s * amp * (run ? 1.6f : 1);
    p->roll[0] = p->roll[1] = 8; p->el[0] = p->el[1] = run && amp ? 80 : 14;
    p->hip[0] = 22 * s * amp * (run ? 1.4f : 1); p->hip[1] = -22 * s * amp * (run ? 1.4f : 1);
    p->kn[0] = (s < 0 ? -s * 32 : 4) * amp + 3; p->kn[1] = (s > 0 ? s * 32 : 4) * amp + 3;
    p->hroll[0] = p->hroll[1] = 3;
    p->torso = run && amp ? 10 : sinf(frame * 0.06f) * 1.2f;
    p->py = -MAT_Y - fabsf(s) * 0.03f * amp + sinf(frame * 0.06f) * 0.006f;
}

// The title screen view: a slow orbit over the current district. 3D sits between the BG2 sky panorama and the
// BG1 glint overlay + OBJ petals, with the plaza's chrome bead and W-buffered fog for depth.
void title_top(void)
{
    if (fx_capture_active()) fx_capture_end();
    float t = frame * 0.006f;
    float camx = sinf(t) * 13.0f, camz = 15.0f + cosf(t) * 12.0f;
    float tx = 0, tz = 0, dx = tx - camx, dz = tz - camz, l = sqrtf(dx * dx + dz * dz);
    if (l < 0.01f) l = 1;
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camx * SC, 9.0f * SC, camz * SC, tx * SC, 1.4f * SC, tz * SC, 0, 1, 0);
    draw_district(camx, camz, dx / l, dz / l);
    lights_on();
    Pose mp; walk_pose(&mp, 0, 0, 0);
    wr_lod = 1;
    for (int i = 0; i < nlooks; i++) draw_wrestler(&npc_looks[i], 0, 0, 0, &mp, 3);
    wr_lod = 0;
    fx_edge_colors(frame);
    fx_env_sphere(0, 2.95f, 0, 0.60f, (int)(frame * 2));
    sky_now();                                   // sky palette + fog colour + transparent rear plane
    fx_sky_scroll((int)(frame * 0.45f) & 511);
    fx_shimmer(1, frame, frame / 3);
    fx_particles(12, frame);
    glFlush(GL_TRANS_MANUALSORT | GL_WBUFFERING);
}

// Creator preview: a live turning look on a small round stage (cel shaded, ink outlines, shadow volume, sky).
void creator_top(const FbLookSpec *s, int spin)
{
    if (fx_capture_active()) fx_capture_end();
    static FbLookSpec last;
    if (!preview_ok || memcmp(&last, s, sizeof *s)) { fb_preview_look(&preview_look, s); last = *s; preview_ok = 1; }
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(0, 3.2f * SC, 3.6f * SC, 0, 1.8f * SC, 0, 0, 1, 0);   // full body head to boots, head not cut off
    BIND(fx_toon_tex); poly_toon(0);
    tbox(-1.6f, -0.25f, -1.6f, 1.6f, 0.0f, 1.6f, FX_C_PLAT2);
    tbox(-1.3f, 0.0f, -1.3f, 1.3f, 0.08f, 1.3f, FX_C_PLAT1);
    lights_on();
    wr_lod = 1;
    glPushMatrix(); glRotateY((float)spin);
    draw_wrestler(&preview_look, 0, 0, 0, &(Pose){ 0 }, 2);
    glPopMatrix(1);
    wr_lod = 0;
    fx_edge_colors(frame + spin);
    fx_shadow_box(0, 0, 0.30f, 1.70f, 0.80f, 1.0f, 0.50f, 0.085f);     // soft cast shadow on the stage (fits its 1.3 m radius)
    fx_env_sphere(0.98f, 1.55f, -1.05f, 0.32f, (int)(frame * 3));
    sky_now();
    fx_sky_scroll((int)(frame * 0.35f) & 511);
    fx_shimmer(1, frame, frame / 3);
    fx_particles(10, frame);
    glFlush(GL_TRANS_MANUALSORT | GL_WBUFFERING);
}

// Bracelet bench preview: the current design as a bead ring that turns on the top screen.
static int bench_sig;
static void bench_build(const FbDesign *d)
{
    rec_pool(bench_pool, REC_WORDS(bench_pool));
    rec_pool_reset(bench_pool);
    rec_begin();
    poly(31, 0);
    float R = 1.45f;
    int filled = 0; for (int i = 0; i < d->len; i++) if (d->slots[i] != 255) filled++;
    float step = 6.2832f / (d->len > 0 ? d->len : 1);
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < d->len; i++) {
            float a = i * step + 0.4f;
            float x = sinf(a) * R, z = cosf(a) * R;
            if (pass == 0) {
                float a2 = (i + 1) * step + 0.4f, x2 = sinf(a2) * R, z2 = cosf(a2) * R;
                // cord segment between this slot and the next
                float cx = (x + x2) / 2, cz = (z + z2) / 2;
                int col = d->cord != 255 ? d->cord : 0;
                int cr = 236, cg = 130, cb = 180;
                if (d->cord != 255 && d->cord < FB_COMP_N) { cr = FB_COMPS[col].r; cg = FB_COMPS[col].g; cb = FB_COMPS[col].b; }
                box(cx - 0.09f, 1.35f, cz - 0.09f, cx + 0.09f, 1.53f, cz + 0.09f, cr, cg, cb);
            } else if (d->slots[i] != 255) {
                const FbComp *c = &FB_COMPS[d->slots[i]];
                float s = c->kind == CK_CHARM ? 0.26f : c->kind == CK_STONE ? 0.23f : 0.20f;
                float y = c->kind == CK_CHARM ? 1.05f : 1.44f;
                box(x - s, y - s, z - s, x + s, y + s, z + s, c->r, c->g, c->b);
                if (c->letter) box(x - 0.08f, 1.44f, z - s - 0.07f, x + 0.08f, 1.66f, z - s - 0.02f, 250, 248, 240);
            }
        }
    }
    // clasp at the top of the ring
    { int ci = d->clasp < FB_CLASP_N ? d->clasp : 0;
      box(-0.26f, 1.30f, -R - 0.24f, 0.26f, 1.62f, -R - 0.02f, 250, 214, 90);
      if (ci) box(-0.16f, 1.38f, -R - 0.27f, 0.16f, 1.54f, -R - 0.24f, 250, 250, 246); }
    (void)filled;
    rec_end();
    rec_pool(NULL, 0);
}
// Screen capture feedback: the 3D stage is captured into VRAM bank D (displayed directly) and blended with the
// previous frame at 10:6, so turning the bracelet leaves a soft motion-blur trail behind every bead.
void bench_top(const FbDesign *d, int spin)
{
    u32 sig = 2166136261u;
    const u8 *bp = (const u8 *)d->slots;
    for (int i = 0; i < FB_MAX_SLOTS; i++) { sig ^= bp[i]; sig *= 16777619u; }
    sig ^= d->len | (d->type << 8) | (d->clasp << 16) | ((u32)d->cord << 20);
    if ((int)sig != bench_sig) { bench_build(d); bench_sig = (int)sig; }
    if (!fx_capture_active()) fx_capture_begin(RGB15(16, 12, 26));
    glClearColor(12, 8, 22, 31);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(0, 3.1f * SC, 4.2f * SC, 0, 1.4f * SC, 0, 0, 1, 0);
    BIND(fx_toon_tex); poly_toon(0);
    tbox(-3.0f, -0.3f, -2.4f, 3.0f, -0.05f, 2.4f, FX_C_STAGE1);
    tbox(-2.6f, -0.05f, -2.0f, 2.6f, 0.0f, 2.0f, FX_C_STAGE2);
    lights_on();
    glPushMatrix();
    glRotateY((float)spin);
    glTranslatef(0, -0.1f, 0);
    glCallList((const u32 *)bench_pool);
    glPopMatrix(1);
    fx_edge_colors(frame + spin);
    fx_env_sphere(0, 1.30f, 0, 0.34f, spin * 3);              // glossy bead at the centre of the ring
    glFlush(GL_TRANS_MANUALSORT | GL_WBUFFERING);
    fx_capture_frame();
}

// ---------------------------------------------------------------- bottom screen HUD
static const char *zone_at(void)
{
    if (cur_dist == 0) return "TOWN SQUARE";
    if (cur_dist == 1) return "SHOPPING STREET";
    if (cur_dist == 2) return "GALLERIES";
    if (cur_dist == 3) return "BOUTIQUES";
    if (cur_dist == 4) return "SEASIDE";
    if (cur_dist == 5) return "HISTORY QUARTER";
    if (cur_dist == 6) return "MALL HALL";
    return "GEM ROW";
}
#define MAP_X 8
#define MAP_Y 38
#define MAP_S 92
#define MAP_BUF_S 96
static u16 map_bg[MAP_BUF_S * MAP_BUF_S];
static int map_bg_ok;
#define MPX(x) (MAP_X + (int)(((x) + 32.5f) * (MAP_S / 65.0f)))
#define MPZ(z) (MAP_Y + (int)(((z) + 32.5f) * (MAP_S / 65.0f)))
static void draw_map_base(u16 *fb)
{
    fill_rect(fb, MAP_X - 2, MAP_Y - 2, MAP_X + MAP_S + 2, MAP_Y + MAP_S + 2, RGB15(29, 23, 7));
    fill_rect(fb, MAP_X, MAP_Y, MAP_X + MAP_S, MAP_Y + MAP_S, RGB15(8, 15, 10));
    for (int i = 0; i < 3 && i < npave; i++) fill_rect(fb, MPX(PAVE[i][0]), MPZ(PAVE[i][1]), MPX(PAVE[i][2]), MPZ(PAVE[i][3]), RGB15(16, 17, 22));
    fill_rect(fb, MPX(-2.4f), MPZ(-2.4f), MPX(2.4f), MPZ(2.4f), RGB15(6, 16, 28));
    const FbDistrict *D = &FB_DISTRICTS[cur_dist];
    for (int i = 0; i < D->bn; i++) {
        const FbBldg *b = &FB_BLDGS[D->b0 + i];
        fill_rect(fb, MPX(b->x - b->w / 2), MPZ(b->z - b->d / 2), MPX(b->x + b->w / 2), MPZ(b->z + b->d / 2), RGB15(b->r >> 3, b->g >> 3, b->b >> 3));
    }
    for (int i = 0; i < FB_NPC_N; i++) if (npc_vis[i]) fill_rect(fb, MPX(npc_x[i]) - 1, MPZ(npc_z[i]) - 1, MPX(npc_x[i]) + 2, MPZ(npc_z[i]) + 2, RGB15(31, 11, 20));
}
static void draw_map_player(u16 *fb, float px, float pz)
{
    int ppx = MPX(px), ppz = MPZ(pz);
    if (ppx < MAP_X + 1) ppx = MAP_X + 1;
    if (ppx > MAP_X + MAP_S - 5) ppx = MAP_X + MAP_S - 5;
    if (ppz < MAP_Y + 1) ppz = MAP_Y + 1;
    if (ppz > MAP_Y + MAP_S - 5) ppz = MAP_Y + MAP_S - 5;
    fill_rect(fb, ppx - 1, ppz - 1, ppx + 5, ppz + 5, RGB15(1, 1, 2));
    fill_rect(fb, ppx, ppz, ppx + 4, ppz + 4, RGB15(31, 27, 8));
}
static void map_store(u16 *fb)
{
    for (int y = 0; y < MAP_BUF_S; y++) {
        const u32 *src = (const u32 *)&fb[(MAP_Y - 2 + y) * 256 + (MAP_X - 2)];
        u32 *dst = (u32 *)&map_bg[y * MAP_BUF_S];
        for (int x = 0; x < MAP_BUF_S / 2; x++) dst[x] = src[x];
    }
}
static void map_restore(u16 *fb)
{
    for (int y = 0; y < MAP_BUF_S; y++) {
        u32 *dst = (u32 *)&fb[(MAP_Y - 2 + y) * 256 + (MAP_X - 2)];
        const u32 *src = (const u32 *)&map_bg[y * MAP_BUF_S];
        for (int x = 0; x < MAP_BUF_S / 2; x++) dst[x] = src[x];
    }
}
static void map_ensure(u16 *fb)
{
    if (!map_bg_ok || map_bg_dirty) { draw_map_base(fb); map_store(fb); map_bg_ok = 1; map_bg_dirty = 0; }
    else map_restore(fb);
}

static int prompt, prompt_i;
static void prompt_text(char *l1, char *l2)
{
    l1[0] = l2[0] = 0;
    if (prompt == PR_BLDG) {
        const FbBldg *b = &FB_BLDGS[prompt_i];
        snprintf(l1, 40, "%s", b->n);
        snprintf(l2, 44, "A: ENTER  (%s)", b->kind);
    } else if (prompt == PR_NPC) {
        const FbNpc *n = &FB_NPCS[prompt_i];
        snprintf(l1, 40, "%s", n->n);
        snprintf(l2, 44, "%s - %s", FB_STAGES[G.rel[prompt_i].stage], FB_CIRCLES[n->circle].n);
    } else {
        snprintf(l1, 40, "%s", FB_DISTRICTS[cur_dist].n);
        snprintf(l2, 44, "START: MENU   A: TALK / ENTER");
    }
}

static const char *const FB_WD[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
static void hud_right_panel(u16 *fb)
{
    char b[64];
    sprintf(b, "%s %02d:%02d", FB_WD[fb_weekday()], G.min / 60, G.min % 60);
    draw_text(fb, font_ui_bin, 104, 38, b, RGB15(31, 27, 10));
    sprintf(b, "$%d.%02d", G.money_c / 100, G.money_c % 100);
    draw_text(fb, font_ui_bin, 104, 50, b, RGB15(12, 31, 14));
    sprintf(b, "REP %d", G.rep_c / 100);
    draw_text(fb, font_ui_bin, 172, 50, b, RGB15(31, 24, 10));
    sprintf(b, "ENERGY %d", G.energy);
    draw_text(fb, font_ui_bin, 104, 62, b, RGB15(20, 26, 31));
    draw_text_fit(fb, font_ui_bin, 180, 74, zone_at(), RGB15(22, 22, 28), 140);
    draw_text(fb, font_ui_bin, 104, 86, "CH.", RGB15(18, 20, 26));
    { char cb[28]; snprintf(cb, sizeof cb, "%s", G.chapter < 8 ? FB_CHAPTERS[G.chapter].n : "STORY COMPLETE"); draw_text(fb, font_ui_bin, 124, 86, cb, RGB15(29, 22, 31)); }
}
static void hud_draw(float px, float pz)
{
    u16 *fb = ui_back;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 4 + y / 40, 9 + y / 30));
    fill_rect(fb, 0, 0, 256, 22, RGB15(4, 10, 16));
    fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
    draw_text_c(fb, font_big_bin, 128, 2, FB_DISTRICTS[cur_dist].n, RGB15(31, 26, 10));
    map_ensure(fb);
    draw_map_player(fb, px, pz);
    hud_right_panel(fb);
    fill_rect(fb, 6, 134, 250, 160, RGB15(29, 23, 7));
    fill_rect(fb, 8, 136, 248, 158, RGB15(7, 9, 16));
    draw_text_fit(fb, font_ui_bin, 128, 141, G.msg[0] ? G.msg : "WALK THE TOWN. TALK TO PEOPLE. MAKE BRACELETS.", RGB15(29, 26, 14), 232);
    char l1[40], l2[44];
    prompt_text(l1, l2);
    fill_rect(fb, 6, 162, 250, 189, RGB15(29, 23, 7));
    fill_rect(fb, 8, 164, 248, 187, RGB15(20, 8, 14));
    draw_text_fit(fb, font_ui_bin, 128, 168, l1, RGB15(31, 30, 31), 232);
    draw_text_fit(fb, font_ui_bin, 128, 178, l2, RGB15(31, 22, 28), 232);
}
// Clock / money / energy only change the right panel: repaint that strip instead of the whole bottom screen.
static void hud_clock_update(void)
{
    u16 *fb = ui_back;
    for (int y = 36; y < 100; y++) fill_rect(fb, 104, y, 256, y + 1, RGB15(2 + y / 64, 4 + y / 40, 9 + y / 30));
    hud_right_panel(fb);
}
// Walking moves the map marker: restore the cached map and repaint the marker only.
static void hud_map_update(float px, float pz)
{
    u16 *fb = ui_back;
    map_ensure(fb);
    draw_map_player(fb, px, pz);
}
#undef MAP_X
#undef MAP_Y
#undef MAP_S
#undef MAP_BUF_S
#undef MPX
#undef MPZ

// ---------------------------------------------------------------- interactions and the game loop
static void handle_building(int bldg)
{
    const FbBldg *b = &FB_BLDGS[bldg];
    if (!strcmp(b->id, "bus") || !strcmp(b->id, "pier") || !strcmp(b->id, "station")) { screens_map(); return; }
    if (fb_shop_kind_of_bldg(bldg)) { screens_shop(bldg); return; }
    screens_building(bldg);
}

// Dual-screen panorama (SELECT in town): Engine A renders the upper and the lower half of one 256x384 view on
// alternate frames; each half is captured into VRAM and shown on the other screen as a 16-bit bitmap, so both
// screens show live 3D at 30 fps and line up into one tall picture.
static void pano_draw(float camx, float camz, float fx, float fz, float px, float pz, float camyaw, int half)
{
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    if (half == 0) glFrustumf32(floattof32(-0.01773f), floattof32(0.01773f), 0, floattof32(0.02659f), floattof32(0.05f), floattof32(40.0f));
    else glFrustumf32(floattof32(-0.01773f), floattof32(0.01773f), floattof32(-0.02659f), 0, floattof32(0.05f), floattof32(40.0f));
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camx * SC, 4.4f * SC, camz * SC, (px + fx * 4.0f) * SC, 1.8f * SC, (pz + fz * 4.0f) * SC, 0, 1, 0);
    draw_district(camx, camz, fx, fz);
    lights_on();
    Pose pp; walk_pose(&pp, 0, 0, 0);
    wr_lod = 2;
    draw_wrestler(&fb_player_look, px, pz, 180.0f - camyaw + 180.0f, &pp, 2);
    for (int i = 0; i < FB_NPC_N; i++) {
        if (!npc_vis[i]) continue;
        float ddx = px - npc_x[i], ddz = pz - npc_z[i], md = sqrtf(ddx * ddx + ddz * ddz);
        if (md > 26.0f) continue;
        int li = -1; for (int k = 0; k < nlooks; k++) if (look_owner[k] == i) li = k;
        if (li < 0) continue;
        Pose mp; walk_pose(&mp, 0, 0, 0);
        draw_wrestler(&npc_looks[li], npc_x[i], npc_z[i], atan2f(ddx, ddz) * 57.3f, &mp, 3);
    }
    wr_lod = 0;
    fx_edge_colors(frame);
    fx_env_sphere(0, 2.95f, 0, 0.60f, (int)(frame * 2));
    fx_sky_clear();
    glFlush(GL_TRANS_MANUALSORT | GL_WBUFFERING);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(48, 256.0 / 192.0, 0.05, 40);
    glMatrixMode(GL_MODELVIEW);
}

static void world_panorama(void)
{
    fb_dbg_screen = 40;
    fx_pano_enter();
    int top_half = 1;
    for (;;) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        if (kd & (KEY_SELECT | KEY_B | KEY_START)) break;
        float px = G.px, pz = G.pz, camyaw = G.yaw;
        if (kh & KEY_LEFT) camyaw += 2.2f;
        if (kh & KEY_RIGHT) camyaw -= 2.2f;
        float pu = ((kh & KEY_UP) ? 1.0f : 0.0f) - ((kh & KEY_DOWN) ? 1.0f : 0.0f);
        float fx0 = sinf(camyaw / 57.3f), fz0 = cosf(camyaw / 57.3f);
        if (pu) {
            float sp = (kh & KEY_R) ? 0.095f : 0.05f;
            float nx = px + fx0 * pu * sp, nz = pz + fz0 * pu * sp;
            if (!blocked(nx, pz)) px = nx;
            if (!blocked(px, nz)) pz = nz;
        }
        G.px = px; G.pz = pz; G.yaw = camyaw;
        float dist = 7.5f;
        for (float d = 0.25f; d <= 7.5f; d += 0.25f) {
            float tx = px - fx0 * d, tz = pz - fz0 * d;
            if (blocked(tx, tz)) { dist = d - 0.3f; if (dist < 1.2f) dist = 1.2f; break; }
        }
        float camx = px - fx0 * dist, camz = pz - fz0 * dist;
        swiWaitForVBlank();
        fx_pano_frame(top_half);                     // main LCD + capture bank for this frame (alternates)
        pano_draw(camx, camz, fx0, fz0, px, pz, camyaw, top_half ? 1 : 0);   // far (upper) half on top, near (lower) half on bottom
        top_half = !top_half;
    }
    fx_pano_end();
    fb_dbg_screen = 1;
}

void world_run(void)
{
    if (fx_capture_active()) fx_capture_end();
    prompt = PR_NONE; prompt_i = 0;
    fb_quit_to_title = 0;
    memset(npc_vis, 0, sizeof npc_vis);
    refresh_npcs();
    fb_dbg_screen = 1;
    int walk_t = 0, last_prompt = -1, last_prompt_i = -1, last_hx = 0, last_hz = 0;
    u32 last_msg_h = 0xFFFFFFFFu;
    while (!fb_quit_to_title) {
        frame++;
        fb_dbg_screen = 1;
        if ((frame & 15) == 0) fb_advance(1);
        if (G.msg_t) G.msg_t--;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        int run = (kh & KEY_R) != 0;
        float px = G.px, pz = G.pz, camyaw = G.yaw;
        if (kh & KEY_LEFT) camyaw += 2.2f;
        if (kh & KEY_RIGHT) camyaw -= 2.2f;
        float pu = ((kh & KEY_UP) ? 1.0f : 0.0f) - ((kh & KEY_DOWN) ? 1.0f : 0.0f);
        float fx0 = sinf(camyaw / 57.3f), fz0 = cosf(camyaw / 57.3f);
        float dx = fx0 * pu, dz = fz0 * pu, speed = 0;
        if (dx || dz) {
            float l = sqrtf(dx * dx + dz * dz), sp = run ? 0.095f : 0.05f;
            float nx = px + dx / l * sp, nz = pz + dz / l * sp;
            if (!blocked(nx, pz)) px = nx;
            if (!blocked(px, nz)) pz = nz;
            walk_t++; speed = sp;
        }
        G.px = px; G.pz = pz; G.yaw = camyaw;
        // what is close enough to use?
        prompt = PR_NONE; prompt_i = 0;
        {
            float best = 1e9f;
            const FbDistrict *D = &FB_DISTRICTS[cur_dist];
            for (int i = 0; i < D->bn; i++) {
                const FbBldg *b = &FB_BLDGS[D->b0 + i];
                float ddx = b->doorx - px, ddz = b->doorz - pz, d2 = ddx * ddx + ddz * ddz;
                if (d2 < 5.3f && d2 < best) { best = d2; prompt = PR_BLDG; prompt_i = D->b0 + i; }
            }
            for (int i = 0; i < FB_NPC_N; i++) {
                if (!npc_vis[i]) continue;
                float ddx = npc_x[i] - px, ddz = npc_z[i] - pz, d2 = ddx * ddx + ddz * ddz;
                if (d2 < 4.2f && d2 < best) { best = d2; prompt = PR_NPC; prompt_i = i; }
            }
        }
        // draw the 3D town
        {
            float scy = sinf(camyaw / 57.3f), ccy = cosf(camyaw / 57.3f);
            float dist = 7.5f;
            for (float d = 0.25f; d <= 7.5f; d += 0.25f) {
                float tx = px - scy * d, tz = pz - ccy * d;
                if (blocked(tx, tz)) { dist = d - 0.3f; if (dist < 1.2f) dist = 1.2f; break; }
            }
            float camx = px - scy * dist, camz = pz - ccy * dist;
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            gluLookAt(camx * SC, 4.4f * SC, camz * SC, (px + scy * 4.0f) * SC, 1.8f * SC, (pz + ccy * 4.0f) * SC, 0, 1, 0);
            draw_district(camx, camz, scy, ccy);
            lights_on();
            Pose pp; walk_pose(&pp, walk_t * 0.2f, speed, run);
            wr_lod = 2;   // lean street body for everyone in town (LOD 0/1 are the close-up arena models)
            draw_wrestler(&fb_player_look, px, pz, 180.0f - camyaw + 180.0f, &pp, 2);
            for (int i = 0; i < FB_NPC_N; i++) {
                if (!npc_vis[i]) continue;
                float ddx = px - npc_x[i], ddz = pz - npc_z[i], md = sqrtf(ddx * ddx + ddz * ddz);
                if (md > 26.0f) continue;
                if (ddx * scy + ddz * ccy < -6.0f && md > 5.0f) continue;   // behind the camera
                float yaw = atan2f(ddx, ddz) * 57.3f;   // always face the player, like a friendly town
                if (yaw > 180) yaw -= 360;
                if (yaw < -180) yaw += 360;
                int li = -1; for (int k = 0; k < nlooks; k++) if (look_owner[k] == i) li = k;
                if (li < 0) continue;
                Pose mp; walk_pose(&mp, 0, 0, 0);
                mp.torso = 3 + (fx_sin[(((u32)frame * 33379u + (u32)i * 667580u) >> 16) & 63] * 1.5f) / 127.0f;
                mp.sh[0] = 4; mp.sh[1] = 4; mp.roll[0] = mp.roll[1] = 8;
                wr_lod = 2;
                draw_wrestler(&npc_looks[li], npc_x[i], npc_z[i], yaw, &mp, 3);
                fx_shadow_person(npc_x[i], npc_z[i], 0.30f, 1.72f);
            }
            wr_lod = 0;
            // the player's shadow volume (behind the character so it never darkens her own feet)
            fx_shadow_person(px, pz, 0.30f, 1.75f);
            // prompt beacon: glowing crystal over the door / person you can interact with (pulsing gold outline)
            if (prompt == PR_BLDG) {
                const FbBldg *b = &FB_BLDGS[prompt_i];
                fx_beacon(b->doorx, 3.30f, b->doorz + (b->row == 0 ? 0.85f : -0.85f), frame);
            } else if (prompt == PR_NPC) {
                fx_beacon(npc_x[prompt_i], 1.98f, npc_z[prompt_i], frame);
            }
            fx_edge_colors(frame);
            fx_env_sphere(0, 2.95f, 0, 0.60f, (int)(frame * 2));   // chrome bead over the plaza fountain, fog immune
        }
        fb_dbg_px = px; fb_dbg_pz = pz; fb_dbg_yaw = camyaw; fb_dbg_prompt = prompt; fb_dbg_prompt_i = prompt_i;
        sky_now();
        fx_sky_scroll(-(int)(camyaw * 0.9f) & 511);
        fx_shimmer(1, frame, frame / 3);
        fx_particles(10, frame);
        glFlush(GL_TRANS_MANUALSORT | GL_WBUFFERING);
        swiWaitForVBlank();
        fx_tick();
        // Redraw the 2D HUD in pieces: a full repaint only when the prompt or message changes, the clock strip
        // every 16 frames, and just the map marker while walking. The old full redraw on every move and clock tick
        // was a large slice of the frame in town.
        {
            u32 mh = 2166136261u;
            for (const char *mp_ = G.msg; *mp_; mp_++) { mh ^= (u8)*mp_; mh *= 16777619u; }
            int hx = (int)(px * 2.0f), hz = (int)(pz * 2.0f);
            if (prompt != last_prompt || prompt_i != last_prompt_i || mh != last_msg_h) {
                hud_draw(px, pz);
                last_prompt = prompt; last_prompt_i = prompt_i; last_msg_h = mh; last_hx = hx; last_hz = hz;
                ui_flip(fb_sub);
            } else {
                if ((frame & 15) == 0) { hud_clock_update(); ui_flip_rows(fb_sub, 36, 100); }
                if (hx != last_hx || hz != last_hz || (frame & 63) == 1) { hud_map_update(px, pz); ui_flip_rows(fb_sub, 36, 132); last_hx = hx; last_hz = hz; }
            }
        }
        // input: interact or open the phone menu
        if (kd & KEY_START) {
            screens_phone();
            if (fb_quit_to_title) break;
            if ((int)G.district != cur_dist) { world_enter(G.district, 0, 8.2f, 180); }
            else build_looks(cur_dist);
            refresh_npcs();
        } else if (kd & KEY_SELECT) {
            sfx(SFX_UI);
            world_panorama();
            last_prompt = -2;
            refresh_npcs();
        } else if (kd & KEY_A) {
            if (prompt == PR_BLDG) { sfx(SFX_BELL); handle_building(prompt_i); }
            else if (prompt == PR_NPC) { sfx(SFX_UI); screens_npc(prompt_i); }
            if (fb_quit_to_title) break;
            if ((int)G.district != cur_dist) { world_enter(G.district, G.px, G.pz, G.yaw); }
            else build_looks(cur_dist);
            refresh_npcs();
        }
        if ((frame & 63) == 0) refresh_npcs();
    }
    fb_dbg_screen = 0;
    glClearColor(6, 9, 14, 31);
}
