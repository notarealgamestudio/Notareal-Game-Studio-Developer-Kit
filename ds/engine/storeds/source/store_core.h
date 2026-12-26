/* CONVENIENCE STORE DS - DS / PC core (ported from CONVENIENCE STORE 64). One translation unit: a platform file (hal_n64.c, host.c) includes this.
 * Third-person open world: the Lakewood map from the GBC game (80x64 cells, 6 m each), walk or drive, a GTA-style radar in the corner,
 * a 24-minute day/night clock, shops to enter. Software rasteriser (the same one as Bmac Goes to War), no libm, no RSP microcode:
 * it draws the same on the stock handheld core as on the PC test host. Everything the editor can change is in store_data.h (map, buildings,
 * doors, spots) and the tunables just below. */
#include "store_data.h"
#include "st_bm.h"
#include <stdio.h>
#include <stdlib.h>

/* ---- platform layer (same as Bmac) ---- */
#if defined(BM_RDPBLIT) || defined(BM_HALBLIT)
void h_world_blit(const void *px, int w, int h);
#endif
pix_t *h_frame(void);
void h_present(const pix_t *buf);
int h_steps(void);
unsigned h_keys(void);
void h_stick(int *sx, int *sy);
void h_blip(int hz, int ch);
void h_mus_song(int id);               /* 0 title 1 couch static (day) 2 sharma spice (shops) 3 night shift 4 chrome hounds (chase) */
int h_save_read(void *buf, int n);       /* EEPROM (N64) or a file (PC host): fills buf, 0 when there is no save device */
void h_save_write(const void *buf, int n);
int h_save_media(void);                   /* where the last save went: 0 RAM only, 1 cart chip, 2 SD file */
void h_start(void);                    /* called once after the start position is set (the PC host overrides it for tests) */
int ds_hook(unsigned kd, unsigned kh, int *steps);   /* DS-only per-frame hook (arcade cabinets); the PC host returns 0 */
#define K_UP 1
#define K_DOWN 2
#define K_LEFT 4
#define K_RIGHT 8
#define K_SL 16
#define K_SR 32
#define K_FIRE 64
#define K_KICK 128
#define K_RELOAD 256
#define K_GREN 512
#define K_ABIL 1024
#define K_WEAP 2048
#define K_USE 4096
#define K_START 8192

/* ---- tunables ---- */
#define CS 6.0f                 /* metres per map cell */
#define WALK 0.085f             /* metres per tick on foot */
#define RUN_MUL 1.8f
#define P_R 0.45f               /* body radius */
#define CAM_BACK 7.5f
#define CAM_UP 3.8f
#define VIEW_CELLS 15           /* ground and props are drawn this many cells around the camera */
#define MIN_PER_SEC 1.0f        /* game minutes per real second: a 24-minute day */

/* ---- world queries ---- */
static int cell_kind(int cx, int cy) { return (cx < 0 || cy < 0 || cx >= WORLD_W || cy >= WORLD_H) ? T_TREE : world_grid[cy][cx]; }
static int kind_at(float x, float z) { return cell_kind((int)floori(x / CS), (int)floori(z / CS)); }
static int full_block(int k) { return k == T_BUILDING || k == T_HOUSE || k == T_WATER || k == T_FENCE || k == T_BARRIER; }
static int post_block(int k) { return k == T_TREE || k == T_LAMP || k == T_STAND || k == T_MISC || k == T_BENCH; }
static int blocked(float x, float z, float r)
{
    int cx0 = floori((x - r) / CS), cx1 = floori((x + r) / CS), cy0 = floori((z - r) / CS), cy1 = floori((z + r) / CS);
    for (int cy = cy0; cy <= cy1; cy++) for (int cx = cx0; cx <= cx1; cx++)
    {   int k = cell_kind(cx, cy);
        if (full_block(k)) { if (k == T_FENCE) { float zc = (cy + 0.5f) * CS; if (f_abs(z - zc) < 0.1f + r) return 1; continue; } return 1; }
        if (post_block(k)) { float px = (cx + 0.5f) * CS, pz = (cy + 0.5f) * CS, hw = k == T_STAND ? 2.0f : k == T_BENCH ? 1.2f : k == T_MISC ? 1.0f : 0.45f; if (f_abs(x - px) < hw + r && f_abs(z - pz) < (k == T_STAND ? 1.0f : 0.6f) + r) return 1; }
    }
    return 0;
}

/* ---- state ---- */
static float p_x, p_z, p_yaw, p_walk, p_speed, cam_yaw, cam_h; static float game_min = 9 * 60 + 4; static int game_day = 1, cash = 120, health = 100, frames;
static int near_door = -1; static char msg[48]; static int msg_t; static char banner_a[40], banner_b[40]; static int banner_t;
static unsigned st_prev;
static void say(const char *s) { strncpy(msg, s, 47); msg[47] = 0; msg_t = 240; }
static void banner(const char *a, const char *b, int t) { strncpy(banner_a, a, 39); banner_a[39] = 0; strncpy(banner_b, b, 39); banner_b[39] = 0; banner_t = t; }
static float night_amt(void)          /* 0 = day, 1 = deep night */
{
    float h = game_min / 60.0f;
    if (h >= 7.5f && h <= 18.0f) return 0;
    if (h >= 20.5f || h <= 5.0f) return 1;
    if (h > 18.0f) return (h - 18.0f) / 2.5f;
    return (7.5f - h) / 2.5f;
}
/* sky colours by time of day (r,g,b 0..31): top of the sky in sk[], horizon (also the fog colour) in FOG_R/G/B */
static int sk[3];
static void sky_colours(void)
{
    float n = night_amt(), hr = game_min / 60.0f;
    float dusk = (hr > 16.5f && hr < 20.5f) ? 1.0f - f_abs(hr - 18.5f) / 2.0f : (hr > 5.0f && hr < 8.0f) ? 1.0f - f_abs(hr - 6.4f) / 1.6f : 0; if (dusk < 0) dusk = 0;
    static const float dt[3] = { 7, 13, 27 }, dh[3] = { 18, 24, 30 }, nt[3] = { 1, 2, 7 }, nh[3] = { 3, 4, 10 }, ds[3] = { 26, 14, 10 };
    int hz[3];
    for (int i = 0; i < 3; i++) { sk[i] = (int)(dt[i] + (nt[i] - dt[i]) * n); float b = dh[i] + (nh[i] - dh[i]) * n; b = b + (ds[i] - b) * dusk * 0.7f; hz[i] = b > 31 ? 31 : (int)b; }
    FOG_R = hz[0]; FOG_G = hz[1]; FOG_B = hz[2];
}

/* ---- facades: colour of each building ---- */
static const unsigned char FAC_COL[FACADES][3] = { { 150, 160, 170 }, { 200, 60, 50 }, { 220, 150, 40 }, { 230, 200, 150 }, { 70, 90, 150 }, { 90, 170, 160 }, { 60, 80, 140 }, { 220, 220, 225 }, { 130, 100, 150 }, { 190, 150, 120 }, { 40, 120, 70 }, { 160, 70, 150 } };
static const unsigned char FAC_ROOF[FACADES][3] = { { 90, 95, 105 }, { 110, 40, 40 }, { 120, 80, 40 }, { 150, 100, 60 }, { 50, 60, 90 }, { 60, 100, 100 }, { 40, 50, 90 }, { 150, 150, 155 }, { 90, 70, 100 }, { 110, 90, 80 }, { 30, 70, 50 }, { 100, 50, 100 } };
static int c5(int v, float k) { v = (int)(v / 8 * k); return v > 31 ? 31 : v; }
static int bld_door(const bld_t *b)       /* door cell on the south face, or -1 */
{
    for (int i = 0; i < DOOR_N; i++) if (doors[i].fac == b->fac && doors[i].x >= b->x && doors[i].x < b->x + b->w) return i;
    return -1;
}

/* ---- rendering ---- */
static float light_k(void) { float n = night_amt(); return 1.0f - 0.62f * n; }
#ifndef STORE_DS_GL   /* the DS hardware-3D build draws the town in st_gl_scene.h / gl_render_room instead */
static void draw_sky(void)
{
    sky_colours(); int h = WH / 2 + 6;
    for (int y = 0; y < WH; y++)
    {   float t = y < h ? (float)y / (float)h : 1.0f; t = t * t; int r = (int)(sk[0] + (FOG_R - sk[0]) * t), g = (int)(sk[1] + (FOG_G - sk[1]) * t), b = (int)(sk[2] + (FOG_B - sk[2]) * t);
        u32 c = RGB15(r, g, b); c |= c << 16; u32 *row = (u32 *)(wb + y * WW); for (int x = 0; x < WW / 2; x++) row[x] = c; }
}
static void ground_cell(int cx, int cy)
{
    int k = world_grid[cy][cx]; int gk = k;
    if (k >= GROUND_KINDS) { if (k == T_BUILDING || k == T_HOUSE) return; gk = (k == T_LAMP || k == T_BENCH || k == T_MISC) ? T_SIDEWALK : (k == T_STAND ? T_PARKING : T_GRASS); }
    float x0 = cx * CS, z0 = cy * CS, y = gk == T_WATER ? -0.3f : 0.0f;
    float cxm = x0 + CS * 0.5f, czm = z0 + CS * 0.5f; float d = dist3(cxm, 0, czm);
    int r = ground_rgb[gk][0] / 8, g = ground_rgb[gk][1] / 8, b = ground_rgb[gk][2] / 8;
    if (gk <= 2 && ((cx * 7 + cy * 13) & 3) == 0) { r -= 1; g -= 1; }       /* grass patches */
    if (gk == T_WATER && ((cx + cy + (frames >> 5)) & 1)) { r += 1; g += 2; b += 2; }
    float lk = light_k(); g_noz = 1;
    quad3(v3(x0, y, z0), v3(x0, y, z0 + CS), v3(x0 + CS, y, z0 + CS), v3(x0 + CS, y, z0), shade_col(r, g, b, lk * 0.95f, d));
    /* road markings */
    if (gk >= T_ROAD_HN && gk <= T_ROAD_VE)
    {   u16 yc = shade_col(26, 22, 4, lk, d), wc = shade_col(24, 24, 24, lk, d);
        if (gk == T_ROAD_HN && (cx & 1)) quad3(v3(x0 + 0.5f, 0.01f, z0 + CS - 0.18f), v3(x0 + 0.5f, 0.01f, z0 + CS), v3(x0 + CS - 0.5f, 0.01f, z0 + CS), v3(x0 + CS - 0.5f, 0.01f, z0 + CS - 0.18f), yc);
        if (gk == T_ROAD_HS && (cx & 1)) quad3(v3(x0 + 0.5f, 0.01f, z0), v3(x0 + 0.5f, 0.01f, z0 + 0.18f), v3(x0 + CS - 0.5f, 0.01f, z0 + 0.18f), v3(x0 + CS - 0.5f, 0.01f, z0), yc);
        if (gk == T_ROAD_VW && (cy & 1)) quad3(v3(x0 + CS - 0.18f, 0.01f, z0 + 0.5f), v3(x0 + CS - 0.18f, 0.01f, z0 + CS - 0.5f), v3(x0 + CS, 0.01f, z0 + CS - 0.5f), v3(x0 + CS, 0.01f, z0 + 0.5f), yc);
        if (gk == T_ROAD_VE && (cy & 1)) quad3(v3(x0, 0.01f, z0 + 0.5f), v3(x0, 0.01f, z0 + CS - 0.5f), v3(x0 + 0.18f, 0.01f, z0 + CS - 0.5f), v3(x0 + 0.18f, 0.01f, z0 + 0.5f), yc);
        (void)wc;
    }
    if (gk == T_CROSS_H || gk == T_CROSS_V)
    {   u16 wc = shade_col(26, 26, 25, lk, d);
        for (int i = 0; i < 5; i++)
        {   float o = 0.4f + i * 1.15f;
            if (gk == T_CROSS_H) quad3(v3(x0 + o, 0.012f, z0 + 0.3f), v3(x0 + o, 0.012f, z0 + CS - 0.3f), v3(x0 + o + 0.55f, 0.012f, z0 + CS - 0.3f), v3(x0 + o + 0.55f, 0.012f, z0 + 0.3f), wc);
            else quad3(v3(x0 + 0.3f, 0.012f, z0 + o), v3(x0 + 0.3f, 0.012f, z0 + o + 0.55f), v3(x0 + CS - 0.3f, 0.012f, z0 + o + 0.55f), v3(x0 + CS - 0.3f, 0.012f, z0 + o), wc);
        }
    }
    if (gk == T_PARKING && ((cx & 1) == 0)) { u16 wc = shade_col(24, 24, 24, lk, d); quad3(v3(x0 + 0.1f, 0.012f, z0 + 0.5f), v3(x0 + 0.1f, 0.012f, z0 + CS - 0.5f), v3(x0 + 0.25f, 0.012f, z0 + CS - 0.5f), v3(x0 + 0.25f, 0.012f, z0 + 0.5f), wc); }
    g_noz = 0;
}
static void tree_at(float x, float z, float hscale)
{
    float d = dist3(x, 0, z); if (d > 85) return; float lk = light_k();
    abox(x, 1.4f * hscale, z, 0.22f, 1.4f * hscale, 0.22f, 12, 9, 5);
    abox(x, 3.5f * hscale, z, 1.25f, 1.15f * hscale, 1.25f, 5, 15, 6);
    abox(x, 4.9f * hscale, z, 0.8f, 0.55f * hscale, 0.8f, 6, 18, 7); (void)lk;
}
static void prop_at(int k, int cx, int cy)
{
    float x = (cx + 0.5f) * CS, z = (cy + 0.5f) * CS;
    switch (k)
    {
    case T_TREE: tree_at(x + (((cx * 5 + cy * 3) & 3) - 1.5f) * 0.4f, z + (((cx * 3 + cy * 7) & 3) - 1.5f) * 0.4f, 0.85f + ((cx + cy) & 3) * 0.12f); break;
    case T_BUSH: abox(x, 0.5f, z, 0.8f, 0.5f, 0.8f, 5, 13, 5); break;
    case T_FENCE: abox(x, 1.0f, z, CS * 0.5f, 1.0f, 0.06f, 17, 17, 18); break;
    case T_BARRIER: abox(x, 0.5f, z, 1.0f, 0.5f, CS * 0.5f, 22, 22, 21); abox(x, 0.9f, z, 1.0f, 0.1f, CS * 0.5f, 28, 18, 4); break;
    case T_BENCH: abox(x, 0.45f, z, 1.2f, 0.07f, 0.4f, 16, 10, 6); abox(x, 0.8f, z - 0.35f, 1.2f, 0.3f, 0.05f, 16, 10, 6); abox(x - 1.0f, 0.2f, z, 0.07f, 0.2f, 0.3f, 8, 8, 9); abox(x + 1.0f, 0.2f, z, 0.07f, 0.2f, 0.3f, 8, 8, 9); break;
    case T_LAMP: abox(x, 2.75f, z, 0.12f, 2.75f, 0.12f, 9, 9, 11); { int night = night_amt() > 0.35f; abox(x, 5.7f, z, 0.45f, 0.15f, 0.45f, night ? 31 : 28, night ? 28 : 26, night ? 18 : 18); } break;
    case T_STAND: abox(x, 0.5f, z, 2.0f, 0.5f, 1.0f, 17, 11, 6); abox(x, 1.12f, z, 1.8f, 0.12f, 0.8f, 9, 19, 6); abox(x, 2.7f, z, 2.1f, 0.1f, 1.2f, 26, 6, 6); abox(x - 1.9f, 1.3f, z, 0.08f, 1.3f, 0.08f, 15, 11, 6); abox(x + 1.9f, 1.3f, z, 0.08f, 1.3f, 0.08f, 15, 11, 6); break;
    case T_MISC: abox(x, 1.1f, z, 1.0f, 1.1f, 0.6f, 23, 19, 6); break;
    }
}
static void house_at(int hx, int hy)
{
    float x0 = hx * CS, z0 = hy * CS, x1 = x0 + 2 * CS, z1 = z0 + 2 * CS, cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; int v = (hx * 3 + hy * 5) & 3;
    static const unsigned char HW[4][3] = { { 200, 190, 160 }, { 150, 170, 190 }, { 190, 150, 140 }, { 170, 190, 160 } };
    abox(cx, 1.7f, cz, CS - 0.4f, 1.7f, CS - 0.4f, HW[v][0] / 8, HW[v][1] / 8, HW[v][2] / 8);
    abox(cx, 3.7f, cz, CS - 0.2f, 0.35f, CS - 0.2f, 9, 7, 6);                 /* roof slab */
    abox(cx, 4.3f, cz, CS - 1.6f, 0.35f, CS - 1.6f, 8, 6, 5);
    abox(cx, 1.0f, z1 - 0.38f, 0.45f, 1.0f, 0.06f, 8, 5, 3);                  /* door */
    abox(cx - 2.6f, 1.9f, z1 - 0.38f, 0.8f, 0.6f, 0.05f, 16, 22, 28); abox(cx + 2.6f, 1.9f, z1 - 0.38f, 0.8f, 0.6f, 0.05f, 16, 22, 28);
}
static void building_at(int bi)
{
    const bld_t *b = &blds[bi]; float x0 = b->x * CS, z0 = b->y * CS, w = b->w * CS, d = b->h * CS, h = b->height, cx = x0 + w / 2, cz = z0 + d / 2; int f = b->fac;
    if (dist3(cx, h / 2, cz) > 130) return;
    abox(cx, h / 2, cz, w / 2, h / 2, d / 2, c5(FAC_COL[f][0], 1.0f), c5(FAC_COL[f][1], 1.0f), c5(FAC_COL[f][2], 1.0f));
    abox(cx, h + 0.25f, cz, w / 2 + 0.2f, 0.25f, d / 2 + 0.2f, FAC_ROOF[f][0] / 8, FAC_ROOF[f][1] / 8, FAC_ROOF[f][2] / 8);
    float zf = z0 + d;                                                         /* storefront faces south */
    int nwin = b->w * 2; float night = night_amt();
    for (int i = 0; i < nwin; i++)
    {   float wx = x0 + (i + 0.5f) * (w / nwin); if (h > 8) { for (int r = 0; r < (int)(h / 3.4f); r++) abox(wx, 1.8f + r * 3.4f, zf + 0.03f, w / nwin * 0.32f, 0.9f, 0.04f, night > 0.4f ? 29 : 14, night > 0.4f ? 26 : 22, night > 0.4f ? 14 : 28); }
        else abox(wx, 1.9f, zf + 0.03f, w / nwin * 0.34f, 0.8f, 0.04f, night > 0.4f ? 29 : 14, night > 0.4f ? 26 : 22, night > 0.4f ? 14 : 28); }
    int di = bld_door(b); float dx = di >= 0 ? (doors[di].x + 0.5f) * CS : cx;
    abox(dx, 1.15f, zf + 0.05f, 0.8f, 1.15f, 0.05f, 5, 5, 8);
    if (f >= 1) abox(cx, h > 7 ? 4.6f : 3.5f, zf + 0.12f, w / 2 - 0.4f, 0.45f, 0.1f, FAC_ROOF[f][0] / 6 > 31 ? 31 : FAC_ROOF[f][0] / 6, FAC_ROOF[f][1] / 6 > 31 ? 31 : FAC_ROOF[f][1] / 6, FAC_ROOF[f][2] / 6 > 31 ? 31 : FAC_ROOF[f][2] / 6);
}
#endif /* !STORE_DS_GL */
