// NOTAREAL Game Studio - DS 3D world engine (one ROM, three game types: star-collecting sandbox, warfare, wasteland).
// The world (boxes, ramps, enemies, pickups, weapons, physics numbers) is the W3DW section of the data block; the kit builds it from the same
// world definitions the PC / Xbox 3D engines use (kit/nr3d_sandbox.js, nr3d_war.js, nr3d_rpg.js), so a game plays the same on every console.
// Top screen: the 3D view (libnds GL, boxes pre-converted to 16-bit vertices at load). Bottom screen: map, status and stylus look.
#include <nds.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fat.h>
#include "font_bin.h"
#include "splash_bin.h"
#include "aset.h"
#include "inv.h"
#include "foliage_art.h"
#include "rhodesia_audio.h"
// ---- Per-frame GPU geometry budget. The DS geometry engine stores at most 2048 polygons and 6144 vertices
// per frame; anything sent after that is dropped, and emulators with fixed frame buffers overrun and corrupt
// the late geometry (the top-screen cards, crosshair, gun and hit ticks are sent last). Every vertex sent in a
// frame is counted here (inline calls by macro, display lists by their pre-counted contents) and the optional
// scenery batches stop before the budget runs out, keeping a reserve free for the overlay pass.
static u32 fr_v, fr_p, fr_cap_p, fr_cap_v; static int fr_mode, fr_cnt, fr_on;
#define FR_PLIM 2010u   // hard polygon cap per frame (hardware 2048)
#define FR_VLIM 6020u   // hard vertex cap per frame (hardware 6144)
#define FR_RES_P 210u   // polygons kept free for the overlay pass (cards, crosshair, gun)
#define FR_RES_V 760u   // vertices kept free for the overlay pass
typedef struct { const u32 *dl; u16 p, v; } FrDl;
static FrDl fr_dlc[256]; static int fr_ndlc;
static void fr_vert(void) { if (!fr_on) return; fr_v++; fr_cnt++; int n = fr_mode == GL_TRIANGLES ? 3 : 4; if (fr_cnt == n) { fr_cnt = 0; fr_p++; } }
static void fr_begin(void) { fr_v = fr_p = 0; fr_mode = 0; fr_cnt = 0; fr_on = 1; fr_cap_p = FR_PLIM - FR_RES_P; fr_cap_v = FR_VLIM - FR_RES_V; }
static void fr_end(void) { fr_on = 0; }
static void fr_cap(u32 p, u32 v) { fr_cap_p = p; fr_cap_v = v; }
static void fr_allow(u32 p, u32 v)    // give the next scenery layer p more polygons / v more vertices beyond what is used now, never past the world-pass limit
{
    u32 lp = FR_PLIM - FR_RES_P, lv = FR_VLIM - FR_RES_V, cp = fr_p + p, cv = fr_v + v;
    if (cp > lp) cp = lp; if (cv > lv) cv = lv;
    fr_cap_p = cp; fr_cap_v = cv;
}
static int fr_room(u32 p, u32 v) { return !fr_on || (fr_p + p <= fr_cap_p && fr_v + v <= fr_cap_v); }
static void fr_count_dl(const u32 *l, u16 *pp, u16 *pv)
{
    u32 len = l[0], i = 1, mode = 0, vc = 0, v = 0, pp2 = 0;
    while (i <= len) { u32 c = l[i] & 0xFF;
        if (c == 0x23) { v++; vc++; if ((mode == GL_TRIANGLES && vc == 3) || (mode == GL_QUADS && vc == 4)) { pp2++; vc = 0; } i += 3; }
        else if (c == 0x40) { mode = l[i + 1] & 0xFF; vc = 0; i += 2; }
        else if (c == 0x41) { i += 1; } else { i += 2; } }
    *pv = v > 65000 ? 65000 : (u16)v; *pp = pp2 > 65000 ? 65000 : (u16)pp2;
}
static int fr_call(const u32 *l)
{
    if (!l || !fr_on) return 1;
    FrDl *u = 0;
    for (int i = 0; i < fr_ndlc; i++) if (fr_dlc[i].dl == l) { u = &fr_dlc[i]; break; }
    if (!u) { if (fr_ndlc >= 256) return 1; u = &fr_dlc[fr_ndlc++]; u->dl = l; fr_count_dl(l, &u->p, &u->v); }
    if (fr_p + u->p > fr_cap_p || fr_v + u->v > fr_cap_v) return 0;
    fr_p += u->p; fr_v += u->v; return 1;
}
#define glBegin(m) (fr_mode = (m), fr_cnt = 0, glBegin(m))
#define glVertex3v16(x, y, z) (fr_vert(), glVertex3v16((x), (y), (z)))
#define glCallList(l) (fr_call(l) ? (glCallList(l), 0) : 0)
// Capability stamp: the kit's tools and the bag test read this out of the ROM. A ROM without NRCAPS1
// predates the inventory, which is how a stale build is told apart from a broken one. Bump the bits
// when a feature lands. 0x01 bag, 0x02 save file, 0x04 stylus select, 0x08 save record v2.
__attribute__((used)) static const unsigned char NR_CAPS[9] = { 'N', 'R', 'C', 'A', 'P', 'S', '1', 0x0F, 2 };
void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_stop(int ch);
void snd_master(int vol);
void snd_input(void);
void snd_sample_ch(int ch, const void *data, u32 bytes, int fmt, int hz, int vol, int pan, int loop);
extern const unsigned char nr_gamedata[];
typedef struct { char id[4]; unsigned off, size; } Sec;
typedef struct { char magic[8]; unsigned capacity, used, count; Sec sec[]; } Hdr;

#pragma pack(push, 1)
typedef struct { s16 x0, y0, z0, x1, y1, z1; u16 col, top; u8 kind, axis; s16 h0, h1, pad; } Bx;              // 24 bytes, metres x 8; kind 2 = ramp
typedef struct { u8 type, flags; s16 x, y, z; } Ent;                                                          // 8 bytes. type 0-3 enemy, 4 star, 5 health, 6 ammo, 7 loot, 8 npc
typedef struct { char name[12]; u8 dmg, rate, mag, pellets; u16 reserve; u8 spread, autof; u16 reload; u8 pad[2]; } Wp;   // 24 bytes
typedef struct { u16 hp, sh, spd; u8 dmg, cd, burst, acc; u16 score; u8 scale, range; u16 col; } Et;          // 16 bytes
typedef struct { u8 mode, res; u16 nbox, nent; u8 nweap, nety; s16 sx, sz, yaw, half; u16 sky0, sky1, ground, time; s16 ex, ez; u16 goal, pad; char title[32]; u16 run, jump, grav, hp, sh, pad2[3]; } Hd;  // 80 bytes
typedef struct { u8 type, wp0, wp1, flags, airstrikes, pad[3]; s16 sx, sz, syaw; u16 nbox, nent, nobj; u16 sky, ground, time, pad2; s16 ex, ez; char code[16], name[24], place[24], date[16], brief[120], note[120]; } RhM;  // 352 bytes, C Squadron mission
typedef struct { u8 kind, hold, flags, power; s16 x, z; u16 radius; char text[40]; } RhO;   // 50 bytes, campaign objective
#pragma pack(pop)
typedef char rhm_size_check[(sizeof(RhM) == 352) ? 1 : -1];
typedef char rho_size_check[(sizeof(RhO) == 50) ? 1 : -1];
typedef struct { u8 trig, who, cam, act, dur, pad[3]; s16 x, z; u16 r, pad2; char text[40]; } RhS;   // 56 bytes, cutscene / radio beat
typedef char rhs_size_check[(sizeof(RhS) == 56) ? 1 : -1];
typedef struct { s16 p1x, p1z, p2x, p2z, cx, cz; u8 role, squad, pad[2]; } RhA;   // 16 bytes, enemy AI: patrol P1/P2, cover point, role, squad
typedef char rha_size_check[(sizeof(RhA) == 16) ? 1 : -1];

// ---------------------------------------------------------------- world
#define SC (1.0f / 16.0f)
#define MAXB 300
#define MAXE 64
static const Hd *H; static const Bx *B; static const Ent *E0; static const Wp *W; static const Et *ET; static int nb, ne0, nw, nety;
typedef struct { v16 X[2], Y[2], Z[2]; u16 c[6]; float x0, y0, z0, x1, y1, z1, h0, h1; u8 ramp, axis, tall, tex, nodraw; s16 tu[6][4], tv[6][4]; } Cb;
static Cb cb[MAXB];
// uniform 8 m grid over the map (-64..64 m) so collision, floor and line-of-sight checks touch only nearby boxes
#define GCELL 8.0f
#define GN 16
static u32 gbits[GN * GN][(MAXB + 31) / 32];
static u16 gcnt[GN * GN]; static u16 glist[GN * GN][48];   // compact per-cell box list (48 cap; 0xffff = overflow, use gbits)
typedef struct { float x, y, z, yaw, anim, hurt, aim; int type, hp, sh, st, cd, burst, losc, los, alive; float hx, hz, p1x, p1z, p2x, p2z, cx, cz, lx, lz; int wpn, wt, role, squad, atcover, share, lost; int dt; int vis, vist; } En;
static En en[MAXE]; static int nen;
typedef struct { float x, y, z; int type, taken; } Pk;
static Pk pk[MAXE]; static int npk;
static u16 shade(u16 c, int f) { int r = (c & 31) * f >> 5, g = ((c >> 5) & 31) * f >> 5, b = ((c >> 10) & 31) * f >> 5; return RGB15(r, g, b) | BIT(15); }
static const int LV[6] = { 32, 30, 19, 31, 22, 11 };
static void make_box(Cb *o, const Bx *b)
{
    o->x0 = b->x0 / 8.0f; o->y0 = b->y0 / 8.0f; o->z0 = b->z0 / 8.0f; o->x1 = b->x1 / 8.0f; o->y1 = b->y1 / 8.0f; o->z1 = b->z1 / 8.0f;
    o->ramp = b->kind == 2; o->nodraw = b->kind == 3; o->tall = (b->kind != 2) && (o->y1 - o->y0) >= 4.0f; o->axis = b->axis; o->h0 = b->h0 / 8.0f; o->h1 = b->h1 / 8.0f;
    o->tex = (b->pad >= 0 && b->pad < 8) ? (u8)b->pad : 0;
    o->X[0] = floattov16(o->x0 * SC); o->X[1] = floattov16(o->x1 * SC); o->Y[0] = floattov16(o->y0 * SC); o->Y[1] = floattov16(o->y1 * SC); o->Z[0] = floattov16(o->z0 * SC); o->Z[1] = floattov16(o->z1 * SC);
    u16 c = b->col, t = b->top ? b->top : b->col; for (int f = 0; f < 6; f++) o->c[f] = shade(f == 0 ? t : c, LV[f]);
}
static void grid_build(void)
{
    memset(gbits, 0, sizeof gbits);
    for (int i = 0; i < nb && i < MAXB; i++) {
        const Cb *c = &cb[i];
        int x0 = (int)floorf((c->x0 + 64.0f) * (1.0f / GCELL)), x1 = (int)floorf((c->x1 + 64.0f) * (1.0f / GCELL));
        int z0 = (int)floorf((c->z0 + 64.0f) * (1.0f / GCELL)), z1 = (int)floorf((c->z1 + 64.0f) * (1.0f / GCELL));
        if (x0 < 0) x0 = 0; if (z0 < 0) z0 = 0; if (x1 >= GN) x1 = GN - 1; if (z1 >= GN) z1 = GN - 1;
        for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) gbits[z * GN + x][i >> 5] |= 1u << (i & 31);
    }
    for (int c = 0; c < GN * GN; c++) { int n = 0; for (int w = 0; w < (MAXB + 31) / 32; w++) n += __builtin_popcount(gbits[c][w]);
        if (n > 48) { gcnt[c] = 0xffff; continue; } int k = 0;
        for (int w = 0; w < (MAXB + 31) / 32; w++) { u32 bits = gbits[c][w]; while (bits) { int b = __builtin_ctz(bits); bits &= bits - 1; int bi = w * 32 + b; if (bi < nb && k < 48) glist[c][k++] = (u16)bi; } }
        gcnt[c] = (u16)k; }
}
static const u8 FC[6][4][3] = { { { 0, 1, 0 }, { 0, 1, 1 }, { 1, 1, 1 }, { 1, 1, 0 } }, { { 0, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 1, 1 } }, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 } },
    { { 1, 0, 1 }, { 1, 0, 0 }, { 1, 1, 0 }, { 1, 1, 1 } }, { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 0, 1, 0 } }, { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 } } };
static void box_uv_init(void)    // precomputed texture coordinates for the visible-face box pass (no float math per frame)
{
    for (int i = 0; i < nb; i++) { Cb *c = &cb[i];
        for (int f = 0; f < 6; f++) for (int k = 0; k < 4; k++) { int cx = FC[f][k][0], cyk = FC[f][k][1], cz = FC[f][k][2]; int tu, tv;
            if (f == 0) { tu = 1024 + (int)((cx ? c->x1 : c->x0) * 21.3333f); tv = 1024 + (int)((cz ? c->z1 : c->z0) * 21.3333f); }
            else { float hv = (f == 1 || f == 2) ? (cx ? c->x1 : c->x0) : (cz ? c->z1 : c->z0); float yy = cyk ? c->y1 : c->y0; tu = 1024 + (int)(hv * 21.3333f); tv = (int)((c->y1 - yy) * 21.3333f); }
            c->tu[f][k] = (s16)tu; c->tv[f][k] = (s16)tv; }
    }
}
// ---- shared asset library (ASET): skyline ring, tiled ground, building facades. Textures are uploaded once; no ASET = the flat-colour look.
static int tSky, tLand, tWall, useTex;
static int up_tex(const u8 *b, int w, int h)
{
    int id; glGenTextures(1, &id); glBindTexture(0, id); int bpp = b[2], n = bpp == 8 ? 256 : 16;
    glTexImage2D(0, 0, bpp == 8 ? GL_RGB256 : GL_RGB16, w, h, 0, TEXGEN_TEXCOORD | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T, b + 4 + n * 2);
    glColorTableEXT(0, 0, n, 0, 0, (const u16 *)(b + 4)); return id;
}
// ---- C Squadron pre-rendered art: RART screens (256x192 8bpp), RSPR sprites (64x128 4bpp, colour 0 clear), RTEX tiles (128x128 8bpp)
static const u8 *rArtP, *rSprP, *rTexP, *rPrpP; static unsigned rArtS, rSprS, rTexS; static int rArtN, rSprN, rTexN;
static int tArt, rTexT[8], rSprT[16], rhod_art_loaded = -1; static int tTreeCut, tBushCut, tKnifeCut;   // pre-rendered cut-out foliage + knife textures
static const u8 *seq_blob(const u8 *base, int idx)
{
    if (!base || base[0] != 1 || idx < 0 || idx >= base[1]) return 0;
    unsigned o = 8;
    for (int i = 0; i < base[1]; i++) { unsigned l = base[o] | base[o + 1] << 8; o += 2; if (i == idx) return base + o; o += l; }
    return 0;
}
// RART entries may be LZSS-compressed (length bit 15 set, then u32 raw length and the stream: 4 KB window, 3-18 byte matches)
static u8 rart_raw[52000];
static const u8 *rhod_art_blob(int idx)
{
    if (!rArtP || idx < 0 || idx >= rArtN) return 0;
    unsigned o = 8, l = 0;
    for (int i = 0; i < rArtN; i++) { if (o + 4 > rArtS) return 0; l = (unsigned)rArtP[o] | ((unsigned)rArtP[o + 1] << 8) | ((unsigned)rArtP[o + 2] << 16) | ((unsigned)rArtP[o + 3] << 24); o += 4; if (i == idx) break; unsigned n = l & 0x7FFFFFFFu; if (o + n > rArtS) return 0; o += n; }
    unsigned clen = l & 0x7FFFFFFFu; if (o + clen > rArtS) return 0;
    const u8 *in = rArtP + o;
    if (!(l & 0x80000000u)) return in;
    if (clen < 4) return 0;
    unsigned rawlen = in[0] | ((unsigned)in[1] << 8) | ((unsigned)in[2] << 16) | ((unsigned)in[3] << 24);
    if (rawlen > sizeof rart_raw) return 0;
    unsigned ip = 4, op = 0; u8 flag = 0; int bits = 0;
    while (ip < clen && op < rawlen) {
        if (bits == 0) { if (ip >= clen) break; flag = in[ip++]; bits = 8; }
        if (flag & 1) {
            if (ip + 1 >= clen) break;
            unsigned b1 = in[ip++], b2 = in[ip++], off = b1 | ((b2 & 15) << 8), len = (b2 >> 4) + 3;
            if (!off || off > op) break;
            while (len-- && op < rawlen) { rart_raw[op] = rart_raw[op - off]; op++; }
        } else { if (ip >= clen) break; rart_raw[op++] = in[ip++]; }
        flag >>= 1; bits--;
    }
    return op == rawlen ? rart_raw : 0;
}
static int up_pt(const u8 *pt, int w, int h, int key)
{
    if (!pt || pt[0] != 'P' || pt[1] != 'T') return 0;
    int id; glGenTextures(1, &id); glBindTexture(0, id); int bpp = pt[2], n = bpp == 8 ? 256 : 16;
    int fl = TEXGEN_TEXCOORD | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T; if (key) fl |= GL_TEXTURE_COLOR0_TRANSPARENT;
    glTexImage2D(0, 0, bpp == 8 ? GL_RGB256 : GL_RGB16, w, h, 0, fl, pt + 4 + n * 2);
    glColorTableEXT(0, 0, n, 0, 0, (const u16 *)(pt + 4)); return id;
}
static void rhod_art_tex(int idx)
{
    if (!rArtP || idx < 0 || idx >= rArtN) return;
    if (tArt && idx == rhod_art_loaded) return;
    const u8 *pt = rhod_art_blob(idx); if (!pt) return;
    if (tArt) { glDeleteTextures(1, &tArt); tArt = 0; }
    glGenTextures(1, &tArt); glBindTexture(0, tArt);
    static u8 abuf[4 + 512 + 65536];
    memcpy(abuf, pt, 4 + 512); memset(abuf + 4 + 512, 0, 65536);
    memcpy(abuf + 4 + 512, pt + 4 + 512, 256 * 192);
    glTexImage2D(0, 0, GL_RGB256, 256, 256, 0, TEXGEN_TEXCOORD, abuf + 4 + 512);
    glColorTableEXT(0, 0, 256, 0, 0, abuf + 4);
    rhod_art_loaded = idx; glBindTexture(0, 0);
}
// ---- DS GPU display-list recorder (the method ICW and Tony Soprano Pro Skater use): static geometry is converted
// once into packed GPU commands and replayed with glCallList, so the GPU transforms and lights it and the ARM9
// only pushes a short command stream.
static u32 *g_rec; static u32 g_reclen, g_room; static u8 g_trunc;
#define RHOD_POOL_W 80000
#define SD_POOL_W   52000
#define MDL_POOL_W  60000
static u32 rhod_pool[RHOD_POOL_W], sd_pool[SD_POOL_W], mdl_pool[MDL_POOL_W], rhod_pool_used, sd_pool_used, mdl_pool_used;
static u32 *cur_pool = rhod_pool, *cur_used = &rhod_pool_used, cur_cap = RHOD_POOL_W;
static void rec_pool(u32 *buf, u32 words) { cur_pool = buf; cur_cap = words; cur_used = buf == rhod_pool ? &rhod_pool_used : buf == sd_pool ? &sd_pool_used : &mdl_pool_used; }
static const u32 dl_empty[1] = { 0 };
static void RW(u32 w) { if (g_rec) { if (g_reclen < g_room) g_rec[g_reclen++] = w; else g_trunc = 1; } }
static void REC(u32 c, u32 p) { RW(c); RW(p); }
static void rec_begin(void) { g_rec = cur_pool + *cur_used; g_reclen = 1; g_trunc = 0; g_room = *cur_used < cur_cap ? cur_cap - *cur_used : 0; }
static const u32 *rec_end(void)
{
    const u32 *l = dl_empty;
    if (g_rec && !g_trunc && g_room > 0) { g_rec[0] = g_reclen - 1; l = g_rec; *cur_used += g_reclen; }
    g_rec = 0; g_trunc = 0; g_room = 0; return l;
}
static void RV(int x, int y, int z) { if (g_rec) { RW(0x23); RW((u16)x | ((u32)(u16)y << 16)); RW((u16)z); } else glVertex3v16(x, y, z); }
static void RT(int u, int v) { if (g_rec) REC(0x22, (u16)u | ((u32)(u16)v << 16)); else glTexCoord2t16(u, v); }
static void RC(u16 c) { if (g_rec) REC(0x20, c); else glColor(c); }
static void RN(u32 n) { if (g_rec) REC(0x21, n); else glNormal(n); }
static void RFmt(u32 v) { if (g_rec) REC(0x29, v); else glPolyFmt(v); }
static void RDifAmb(u16 dif, u16 amb) { if (g_rec) REC(0x30, 0x80008000u | dif | ((u32)amb << 16)); else { glMaterialf(GL_DIFFUSE, dif); glMaterialf(GL_AMBIENT, amb); } }
static void RB(int id) { glBindTexture(0, id); if (g_rec) { REC(0x2A, glGetTexParameter()); int pal = 0; if (id && glGetColorTableParameterEXT(0, GL_COLOR_TABLE_FORMAT_EXT, &pal) && pal >= 0) REC(0x2B, pal); } }
static void RBegin(int t) { if (g_rec) REC(0x40, t); else glBegin(t); }
static void REnd(void) { if (g_rec) RW(0x41); else glEnd(); }
static void mat_col(u16 c)
{
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    RDifAmb(RGB15(r, g, b), RGB15(r * 7 / 24, g * 7 / 24, b * 7 / 24));
}
static void RNM(float x, float y, float z) { RN(NORMAL_PACK(floattov10(x), floattov10(y), floattov10(z))); }
static void draw_cb(const Cb *o, int faces)
{
    for (int f = 0; f < 6; f++) { if (o->tall && tWall && f >= 1 && f <= 4) continue; if (f == 5 && !(faces & 1)) continue; RC(o->c[f]); for (int k = 0; k < 4; k++) RV(o->X[FC[f][k][0]], o->Y[FC[f][k][1]], o->Z[FC[f][k][2]]); }
}
// a rotated box in world metres (people, pickups): 5 faces, colour shaded per face
static void qbox(float cx, float y0, float cz, float hx, float h, float hz, float yaw, u16 col)
{
    int cy = (int)(cosf(yaw) * 4096.0f), sy = (int)(sinf(yaw) * 4096.0f);
    int ox = floattov16(cx * SC), oz = floattov16(cz * SC), oy = floattov16(y0 * SC), ex = floattov16(hx * SC), ey = floattov16(h * SC), ez = floattov16(hz * SC);
    v16 xs[8], ys[8], zs[8];
    for (int i = 0; i < 8; i++) { int lx = (i & 1) ? ex : -ex, lz = (i & 2) ? ez : -ez;
        xs[i] = (v16)(ox + ((lx * cy + lz * sy) >> 12)); zs[i] = (v16)(oz + ((-lx * sy + lz * cy) >> 12)); ys[i] = (v16)(oy + ((i & 4) ? ey : 0)); }
    static const u8 Q[6][4] = { { 4, 6, 7, 5 }, { 2, 3, 7, 6 }, { 1, 0, 4, 5 }, { 3, 1, 5, 7 }, { 0, 2, 6, 4 }, { 0, 1, 3, 2 } };
    for (int f = 0; f < 6; f++) { RC(shade(col, LV[f])); for (int k = 0; k < 4; k++) RV(xs[Q[f][k]], ys[Q[f][k]], zs[Q[f][k]]); }
}
// 3D soldier: swinging legs and boots, torso with webbing and pack, head with bush hat, arms, rifle. armup > 0.1 = rifle at the shoulder, > 1 = firing.
static void person(float x, float y, float z, float yaw, float sc, u16 body, u16 skin, float anim, float armup)
{
    float c = cosf(yaw), s = sinf(yaw), sw = sinf(anim) * 0.20f * sc, lw = 0.085f * sc, lh = 0.74f * sc;
    u16 trou = shade(body, 16), dark = RGB15(4, 4, 3) | BIT(15), web = shade(body, 28), hat = shade(body, 22), stl = RGB15(6, 7, 8) | BIT(15), slv = shade(body, 22);
    for (int sd = -1; sd <= 1; sd += 2) {                       // legs: stride along the facing direction, boots at the foot
        float ox = c * 0.11f * sc * sd, oz = -s * 0.11f * sc * sd, fw = (float)sd * sw;
        qbox(x + ox + s * fw, y, z + oz - c * fw, lw, lh, lw, yaw, trou);
        qbox(x + ox + s * fw, y, z + oz - c * fw, lw * 0.9f, 0.07f * sc, lw * 1.35f, yaw, dark);
    }
    qbox(x, y + lh, z, 0.21f * sc, 0.56f * sc, 0.115f * sc, yaw, body);
    qbox(x + c * 0.10f * sc, y + lh + 0.10f * sc, z - s * 0.10f * sc, 0.15f * sc, 0.30f * sc, 0.035f * sc, yaw, web);
    qbox(x - c * 0.13f * sc, y + lh + 0.10f * sc, z + s * 0.13f * sc, 0.14f * sc, 0.30f * sc, 0.06f * sc, yaw, shade(body, 12));
    float hy = y + lh + 0.58f * sc;
    qbox(x, hy, z, 0.055f * sc, 0.05f * sc, 0.055f * sc, yaw, skin);
    qbox(x, hy + 0.04f * sc, z, 0.105f * sc, 0.20f * sc, 0.105f * sc, yaw, skin);
    qbox(x, hy + 0.22f * sc, z, 0.20f * sc, 0.035f * sc, 0.20f * sc, yaw, hat);
    qbox(x, hy + 0.25f * sc, z, 0.115f * sc, 0.08f * sc, 0.115f * sc, yaw, hat);
    float up = armup > 0.1f ? 1.0f : 0.0f, ry = y + lh + 0.20f * sc + up * 0.10f * sc;
    qbox(x + c * 0.36f * sc, ry, z - s * 0.36f * sc, 0.032f * sc, 0.07f * sc, 0.44f * sc, yaw, stl);           // rifle along the facing line
    qbox(x + c * 0.78f * sc, ry + 0.02f * sc, z - s * 0.78f * sc, 0.022f * sc, 0.05f * sc, 0.20f * sc, yaw, shade(stl, 26));
    qbox(x + c * 0.22f * sc + s * 0.22f * sc, y + lh + 0.14f * sc, z - s * 0.22f * sc - c * 0.22f * sc, 0.06f * sc, 0.34f * sc, 0.07f * sc, yaw, slv);   // right arm
    qbox(x + c * 0.34f * sc + s * 0.19f * sc, ry - 0.10f * sc, z - s * 0.34f * sc - c * 0.19f * sc, 0.06f * sc, 0.30f * sc, 0.06f * sc, yaw, skin);  // left arm under the fore-end
    if (armup > 1.0f) qbox(x + c * 0.96f * sc, ry + 0.02f * sc, z - s * 0.96f * sc, 0.09f * sc, 0.09f * sc, 0.09f * sc, yaw, RGB15(31, 24, 8) | BIT(15));   // muzzle flash
}

// ---------------------------------------------------------------- state
enum { M_SAND, M_WAR, M_WASTE, M_RHOD };
enum { ST_PLAY = 0, ST_WIN = 1, ST_DEAD = 2, ST_TITLE = 3, ST_LOAD = 4, ST_INTRO = 5, ST_COMIC = 6, ST_ARCH = 7 };
static int mode, goal, score, frames, state, stars, kills, killsNeeded, tleft, msgt, hitm, flashd, tp, runi;
static int rhod_twarm(void);
static void lights_on(void)
{
    if (mode == M_RHOD && !rhod_twarm()) {          // blue-sky missions: neutral sun and a bluer sky fill
        glLight(0, RGB15(27, 28, 25), floattov10(-0.45f), floattov10(-0.72f), floattov10(-0.52f));
        glLight(1, RGB15(7, 8, 11), floattov10(0.62f), floattov10(-0.18f), floattov10(0.76f));
    } else {
        glLight(0, RGB15(31, 25, 17), floattov10(-0.45f), floattov10(-0.72f), floattov10(-0.52f));     // low warm sun
        glLight(1, RGB15(6, 6, 10), floattov10(0.62f), floattov10(-0.18f), floattov10(0.76f));          // cool sky fill
    }
    glMaterialf(GL_SPECULAR, RGB15(4, 4, 3));
    glMaterialf(GL_EMISSION, RGB15(0, 0, 1));
}
// ---- Battle for Rhodesia: C Squadron campaign state
static const RhM *RM; static const Wp *W0; static const Et *ET0;
static int rhod_n, rhod_cur, rhod_obj, rhod_nobj, rhod_hold, rhod_unlocked = 1, rhod_sel, rhod_strikes, rhod_kills, rhod_done[15], rhod_tag[MAXE], rhod_enemyPct = 100, rhod_hp0 = 100, rhod_time, rhod_shots, rhod_hits, rhod_stealth, rhod_w0, rhod_w1, rhod_flash, rhod_air_t, rhod_bonus, rhod_killm;
static u32 rhod_kprev, rhod_kdown; static int rhod_remap, rhod_remap_sel; static u8 rhod_kc[6] = { 0, 1, 2, 3, 4, 5 }; static unsigned rhod_kb[6] = { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R }; static char remapPath[256];
static const u32 rhod_btn_mask[6] = { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R }; static const char *rhod_btn_name[6] = { "A", "B", "X", "Y", "L", "R" }; static const char *rhod_act_name[6] = { "FIRE", "AIM", "RELOAD", "USE", "WEAPON", "KNIFE" };
static int rhod_pause, rhod_pause_sel, rhod_load_i, rhod_load_t, rhod_art_idx;
static int rhod_sf[12], rhod_q[16], rhod_qh, rhod_qt, rhod_rt, rhod_rwho, rhod_cut_t, rhod_cut_dur, rhod_cut_cam, rhod_ext, rhod_contact, rhod_obj_prev;
static float rhod_cut_x, rhod_cut_z; static char rhod_rtext[44];
static int rhod_ads, rhod_melee, rhod_raise, rhod_banner, rhod_recoil, rhod_reload_t; static char rhod_banner_s[16];
static float rhod_spread; static int rhod_sprint = 240, rhod_sprt, rhod_tapup, rhod_dmg_t = 9999, rhod_invuln, rhod_rld_stage;
static int rhod_pf, rhod_pa, rhod_pk, rhod_pr;   // touch buttons held this frame (pressed glow in the HUD)
static int rhod_objnew, rhod_tut, rhod_tutf;   // new-objective amber strip; mission-1 tutorial step (0 walk, 1 look/fire, 2 done) and its play-frame timer
// Controls: D-pad up/down walks, left/right turns (or strafes when the D-pad sides option is STRAFE); the stylus or right stick looks; A fires, B aims; the touch FIRE and AIM buttons work too.
static float pvx, pvz, rhod_turnv, lookvx, lookvy; static int rhod_turns = 1;   // walker velocity, eased look/turn, D-pad sides mode (0 strafe, 1 turn; turn is the default)
static int rhod_intro_i, rhod_intro_t, rhod_intro_dur = 600, rhod_diff = 1, rhod_run_medal, rhod_newbest, rhod_gr_cd, rhod_gr_on;
typedef struct { float x, y, z, dx, dz, d; int t; } RhTr;   // enemy tracer round: muzzle point, ground direction, range, life in frames
static RhTr rhod_tr[10]; static int rhod_hurt_t; static float rhod_hurt_x, rhod_hurt_z;   // incoming-fire direction marker
static int rhod_cm_t, rhod_cm_panel, rhod_arch_i, rhod_qte_t, rhod_qte_stage, rhod_qte_next, rhod_title_t;   // comic-panel briefing, historical archive, quick-time touch moments, frames on the title
static int rhod_fade, rhod_fade_to = -1, rhod_fadein, rhod_end_t;   // deploy fade-out, pending mission, fade-in counter, frames on the debrief/medal panel
static float rhod_tcx, rhod_tcz, rhod_tgy;                          // live title camera orbit centre and ground height
static int mus_cur = -1, mus_tick, mus_idx[8], mus_left[8], amb_on, mus_sting;   // music player state (title + mission songs, wind bed, win sting)
static u16 rhod_best[15]; static u8 rhod_medal[15]; static float rhod_shake, rhod_kick; static struct { float x, y, z, t; } rhod_gr[4]; static int rhod_gr_live[4];
static char profPath[256];
static const char *rhod_diff_name[3] = { "RECRUIT", "REGULAR", "VETERAN" }; static const char *rhod_medal_name[4] = { "NONE", "BRONZE", "SILVER", "GOLD" };
static float rhod_airx, rhod_airz, rhod_boom_t, rhod_bx, rhod_bz, rhod_br;
static float rhod_hitx[8], rhod_hity[8], rhod_hitz[8]; static u8 rhod_hitk[8], rhod_hitc[8];   // bullet impact puffs: life and kind (0 dust, 1 spark)
// stealth crouch, the two friendly SAS troopers and the mid-mission checkpoint
static int rhod_crouch, rhod_cp_t, rhod_ghost; static float rhod_crouch_amt;
#define MAXSQ 2
typedef struct { float x, z, y, yaw, anim, aim; int cd, burst, tgt; } RhSq;
static RhSq rsq[MAXSQ]; static int rhod_nsq;
typedef struct { int ok, cur, obj, hp, mag[4], res[4], wsel, time, shots, hits, kills, strikes, contact, ghost, objnew, tut, npk, nen; float px, pz, py, yaw, pit; u32 sf[12]; En en[MAXE]; u8 tag[MAXE]; Pk pk[MAXE]; } RhCp;
static RhCp rcp;
static float trk[4][2]; static int trk_n, trk_cur = -1; static int sc_n, sc_cur = -1; static int dl_cur = -99; static float sc_x[640], sc_z[640], sc_s[640]; static u8 sc_t[640];   // patrol track and terrain scatter (0 grass tuft, 1 shrub, 2 stone, 3 grass clump)
// drivable mounts (mission entities 8-11): Land Rover, Alouette III, river boat, horse; static railway pieces (12 track, 13 bridge, 14 wagon, 15 locomotive)
#define MAXV 6
static float vh_x[MAXV], vh_y[MAXV], vh_z[MAXV], vh_yaw[MAXV]; static u8 vh_t[MAXV]; static int veh_n, veh_in, veh_near; static float veh_spd, veh_eye;
static const char *veh_name[4] = { "LAND ROVER", "ALOUETTE III", "RIVER BOAT", "HORSE" };
#define MAXR 32
static float rl_x[MAXR], rl_y[MAXR], rl_z[MAXR], rl_yaw[MAXR]; static u8 rl_t[MAXR]; static int rail_n;
static void rhod_free_spot(float *fx, float *fz, float fy); static void rhod_cp_save(void); static void rhod_cp_restore(void); static void rhod_squad_step(void);
static void rhod_call_strike(void); static void rhod_next(void); static void rhod_start(int i); static void rhod_setup(int i); static void rhod_intro_begin(int i); static void rhod_intro_step(void); static void rhod_prof_save(void); static void rhod_prof_load(void); static void rhod_begin_load(int i); static void rhod_load_step(void); static void rhod_pause_step(void); static void rhod_title_load(void); static void rhod_title_step(void); static void rhod_debrief_step(void); static void rhod_update(void); static void rhod_hud(void); static void rhod_banner_set(void); static void rhod_comic_step(void); static void rhod_arch_step(void); static void rhod_load_start(void); static void rhod_arch_open(int i);
static float spd, jt; static int plat, jchain, lj, hitwall;   // 3D platformer movement (header res bit 1): momentum, jump chain, long jump
static int perf_fps, perf_show; static float px, py, pz, vy, yaw, pit, bob; static int onground, hp, sh, maxhp, maxsh, wsel, cdw, reload, hurtf, rundown;
static int mag[4], res[4]; static char msg[40];
static float RUN, JUMP, GRAV; static u16 sky0, sky1, groundc;
// Built-in ground: with no ASET land texture the floor was a single flat colour. This builds a 64x64 4bpp tile texture from the game's ground colour
// (2x2-unit tiles, grout lines, alternating tint, speckle) in the same 'PT' format aset_tex returns: [w,h,bpp=4,0][16 x u16 palette][4bpp pixels].
static u8 a_defland[4 + 32 + 64 * 32];
static const u8 *default_land(u16 gc)
{   int r = gc & 31, g = (gc >> 5) & 31, b = (gc >> 10) & 31; static const int m[5] = { 52, 100, 118, 88, 76 };
    a_defland[0] = 64; a_defland[1] = 64; a_defland[2] = 4; a_defland[3] = 0;
    for (int i = 0; i < 5; i++) { int rr = r * m[i] / 100, gg = g * m[i] / 100, bb = b * m[i] / 100; if (rr > 31) rr = 31; if (gg > 31) gg = 31; if (bb > 31) bb = 31; u16 c = rr | gg << 5 | bb << 10 | BIT(15); a_defland[4 + i * 2] = c & 255; a_defland[5 + i * 2] = c >> 8; }
    unsigned h = 12345u;
    for (int v = 0; v < 64; v++) for (int u = 0; u < 64; u++)
    {   int lu = u & 31, lv = v & 31, tile = ((u >> 5) + (v >> 5)) & 1, c = tile ? 3 : 1; h = h * 1103515245u + 12345u; int rn = (h >> 16) & 15;
        if (lu < 1 || lv < 1) c = 0; else if (lu == 1 || lv == 1) c = 2; else if (rn == 0) c = 4; else if (rn == 1 && !tile) c = 2;
        int k = v * 64 + u; a_defland[4 + 32 + (k >> 1)] = (a_defland[4 + 32 + (k >> 1)] & ~(15 << ((k & 1) * 4))) | (c << ((k & 1) * 4)); }
    return a_defland;
}
static const float EYE = 1.62f, RAD = 0.42f;
static void say(const char *s) { strncpy(msg, s, 39); msg[39] = 0; msgt = 150; }
static int rnd(void) { static unsigned s = 12345; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s & 0x7fffffff; }
static float frand(void) { return (rnd() & 0xffff) / 65535.0f; }
// Short one-shot effects plus the Rhodesian-era music player. The ARM7 PSG channels ring until they are stopped,
// so every PSG effect has a lifetime in frames (then it is cut). Real sampled effects play one-shot on channels 5-7 and the
// looping bush-wind bed uses channel 4; the music uses 0-3 and 8-9 (brass band: cornet, tenor horn, tuba, snare, bass drum; pipe band: chanter, drone, snare, bass drum).
// All instruments and effects come from rhodesia_audio.h (generated by ds/tools/build_rhodesia_audio.py).
static u8 sfx_life[4];
static void sfx_cut(int ch, int frames) { int i = ch - 12; if (i >= 0 && i < 4) sfx_life[i] = (u8)(frames > 0 ? frames : 1); }
static void sfx_tick(void) { for (int i = 0; i < 4; i++) if (sfx_life[i] && --sfx_life[i] == 0) snd_stop(12 + i); }
static void sfx_tone(int ch, int duty, int hz, int vol, int frames) { snd_psg_ch(ch, duty, hz, vol, 64); sfx_cut(ch, frames); }
static void sfx_noise(int ch, int hz, int vol, int frames) { snd_noise_ch(ch, hz, vol, 64); sfx_cut(ch, frames); }
static void sfx_shot(int big) { if (big) snd_sample_ch(5, rau_boom, RAU_BOOM_N, 0, 11025, 100, 64, 0); else snd_sample_ch(5, rau_rifle, RAU_RIFLE_N, 0, 11025, 92, 64, 0); }
static void sfx_eshot(void) { snd_sample_ch(6, rau_eshot, RAU_ESHOT_N, 0, 11025, 56, 64, 0); }
static void sfx_blip(int hz, int ch) { sfx_tone(12 + (ch & 1), 2, hz, 17, 3); }
static void sfx_knife(void) { snd_sample_ch(7, rau_knife, RAU_KNIFE_N, 0, 11025, 82, 64, 0); }
static void sfx_reload(void) { snd_sample_ch(7, rau_reload, RAU_RELOAD_N, 0, 11025, 74, 64, 0); }
static void sfx_hit(void) { snd_sample_ch(7, rau_hit, RAU_HIT_N, 0, 11025, 74, 64, 0); }
static void sfx_radio(void) { snd_sample_ch(7, rau_static, RAU_STATIC_N, 0, 11025, 44, 64, 0); }
static void sfx_chime(void) { snd_sample_ch(7, rau_chime, RAU_CHIME_N, 0, 11025, 78, 64, 0); }

// ---- Rhodesian-era music: two original tunes in the styles Rhodesians listened to in the 1970s (owner: music of the
// Rhodesian people, not modern Zimbabwean music). Song 0 "C Squadron on the March" is a regimental brass-band quick march
// (B-flat major, 2/4: cornets, tenor horns, tuba, snare and bass drum) on the title and menus; song 1 "Green Line Patrol"
// is a pipe-band retreat air (A mixolydian: bagpipe chanter, looping A drone, snare and bass drum, softer, with the wind
// bed) in the intro and missions. A note is { MIDI note or -1 rest, duration in sixteenth-note steps }; drums: 0 soft, 1 accent.
typedef struct { s8 n; u8 d; } MusN;
static const MusN T0L[] = {
    {74,1},{74,1},{77,2},{70,1},{74,1},{77,2}, {79,1},{77,1},{75,2},{74,4},
    {72,1},{72,1},{75,2},{77,1},{75,1},{72,2}, {74,2},{70,2},{70,4},
    {77,1},{77,1},{82,2},{81,1},{79,1},{77,2}, {75,2},{74,2},{72,2},{74,2},
    {75,1},{75,1},{79,2},{77,1},{75,1},{74,2}, {72,2},{70,2},{70,4},
    {74,1},{74,1},{77,2},{70,1},{74,1},{77,2}, {79,1},{77,1},{75,2},{74,4},
    {72,1},{72,1},{75,2},{77,1},{75,1},{72,2}, {74,2},{70,2},{70,4},
    {77,1},{77,1},{82,2},{81,1},{79,1},{77,2}, {75,2},{74,2},{72,2},{74,2},
    {75,1},{75,1},{79,2},{77,1},{75,1},{74,2}, {72,2},{74,2},{70,4}
};
static const MusN T0H[] = {
    {-1,2},{65,2},{-1,2},{62,2}, {-1,2},{65,2},{-1,2},{62,2}, {-1,2},{67,2},{-1,2},{67,2}, {-1,2},{65,2},{-1,2},{60,2},
    {-1,2},{65,2},{-1,2},{70,2}, {-1,2},{67,2},{-1,2},{60,2}, {-1,2},{67,2},{-1,2},{70,2}, {-1,2},{60,2},{-1,2},{65,2},
    {-1,2},{65,2},{-1,2},{62,2}, {-1,2},{65,2},{-1,2},{62,2}, {-1,2},{67,2},{-1,2},{67,2}, {-1,2},{65,2},{-1,2},{60,2},
    {-1,2},{65,2},{-1,2},{70,2}, {-1,2},{67,2},{-1,2},{60,2}, {-1,2},{67,2},{-1,2},{70,2}, {-1,2},{60,2},{-1,2},{65,2}
};
static const MusN T0B[] = {
    {46,4},{53,4}, {46,4},{53,4}, {39,4},{46,4}, {46,4},{41,4}, {46,4},{53,4}, {39,4},{41,4}, {39,4},{46,4}, {41,4},{46,4},
    {46,4},{53,4}, {46,4},{53,4}, {39,4},{46,4}, {46,4},{41,4}, {46,4},{53,4}, {39,4},{41,4}, {39,4},{46,4}, {41,4},{46,4}
};
static const MusN T0S[] = {
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1},
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1},
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1},
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1},
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1},
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1},
    {1,1},{0,1},{0,1},{1,1},{0,1},{0,1},{1,1},{0,1}, {1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{1,1}
};
static const MusN T0D[] = {
    {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4},
    {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{0,4}, {1,4},{1,4}
};
static const MusN T1P[] = {
    {76,2},{81,4},{79,2},{76,4}, {74,2},{76,4},{73,2},{71,4}, {69,2},{71,4},{73,2},{74,4}, {76,2},{74,4},{73,2},{71,4},
    {76,2},{81,4},{79,2},{76,4}, {74,2},{76,4},{78,2},{79,4}, {81,4},{79,2},{78,4},{76,2}, {76,2},{74,2},{73,2},{71,6},
    {76,2},{81,4},{79,2},{76,4}, {74,2},{76,4},{73,2},{71,4}, {69,2},{71,4},{73,2},{74,4}, {76,4},{78,2},{79,4},{76,2},
    {81,2},{81,4},{79,2},{76,4}, {74,2},{76,4},{78,2},{79,4}, {81,4},{79,2},{78,4},{76,2}, {74,2},{71,4},{69,6}
};
static const MusN T1S[] = {
    {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2},
    {1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},
    {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2},
    {1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{1,1},
    {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2},
    {1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},
    {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2}, {1,2},{0,2},{0,2},{1,2},{0,2},{0,2},
    {1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{0,1},{1,1},{1,1}
};
static const MusN T1D[] = {
    {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8},
    {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{0,8}, {1,4},{1,8}
};
// voices: inst 0 cornet, 1 low brass (tenor horn / tuba), 2 snare, 3 bass drum, 4 pipe chanter, 5 looping drone.
// Music uses sample channels 0-3 and 8-9 (wind bed on 4, effects on 5-7, PSG effects on 12+).
#define MUSV 6
typedef struct { const MusN *seq; int n, ch, vol, inst; } RhVoice;
typedef struct { const RhVoice *v; int nv, step; } RhSong;
#define TRN(a) ((int)(sizeof a / sizeof a[0]))
static const RhVoice rh_v0[] = {
    { T0L, TRN(T0L), 0, 52, 0 }, { T0H, TRN(T0H), 1, 32, 1 }, { T0B, TRN(T0B), 2, 40, 1 }, { T0S, TRN(T0S), 3, 24, 2 }, { T0D, TRN(T0D), 8, 40, 3 }
};
static const RhVoice rh_v1[] = {
    { T1P, TRN(T1P), 0, 46, 4 }, { 0, 0, 1, 28, 5 }, { T1S, TRN(T1S), 2, 20, 2 }, { T1D, TRN(T1D), 3, 30, 3 }
};
static const RhSong rh_songs[2] = {
    { rh_v0, TRN(rh_v0), 8 },
    { rh_v1, TRN(rh_v1), 12 }
};
static const float mus_rat[12] = { 1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f };
static int mus_hz(int note)    // playback rate for the pitched samples (synthesised at C5 = 523.25 Hz at 11025 Hz)
{
    int oct = (note - 72) / 12, rem = (note - 72) % 12; if (rem < 0) { rem += 12; oct--; }
    float r = mus_rat[rem]; while (oct > 0) { r *= 2.0f; oct--; } while (oct < 0) { r *= 0.5f; oct++; }
    return (int)(11025.0f * r);
}
static void mus_stop_ch(void) { for (int c = 0; c < 4; c++) snd_stop(c); for (int c = 8; c < 12; c++) snd_stop(c); }
static void mus_set(int song)
{
    if (mus_cur == song) return;
    mus_stop_ch();
    for (int c = 0; c < MUSV; c++) { mus_idx[c] = 0; mus_left[c] = 0; }
    mus_cur = song; mus_tick = 0;
    if (song >= 0) {
        const RhSong *s = &rh_songs[song];
        for (int i = 0; i < s->nv; i++) if (s->v[i].inst == 5) snd_sample_ch(s->v[i].ch, rau_drone, RAU_DRONE_N, 0, 11025, s->v[i].vol, 64, 1);
    }
}
static void mus_win_sting(void)    // brass fanfare with a snare roll and a bass drum hit after a mission is won
{
    mus_set(-1); mus_sting = 54;
}
static void mus_trigger(const RhVoice *v, int val)
{
    if (val < 0) return;
    if (v->inst == 0) snd_sample_ch(v->ch, rau_cornet, RAU_CORNET_N, 0, mus_hz(val), v->vol, 56, 0);
    else if (v->inst == 1) snd_sample_ch(v->ch, rau_lowbrass, RAU_LOWBRASS_N, 0, mus_hz(val), v->vol, 62, 0);
    else if (v->inst == 2) snd_sample_ch(v->ch, rau_snare, RAU_SNARE_N, 0, 11025, v->vol + (val ? 12 : 0), 64, 0);
    else if (v->inst == 3) snd_sample_ch(v->ch, rau_bassdrum, RAU_BASSDRUM_N, 0, 11025, v->vol + (val ? 8 : 0), 64, 0);
    else if (v->inst == 4) snd_sample_ch(v->ch, rau_pipe, RAU_PIPE_N, 0, mus_hz(val), v->vol, 60, 0);
}
static void mus_frame(void)
{
    if (mus_sting > 0) {
        static const s8 wn[4] = { 67, 72, 76, 79 };    // G4 C5 E5 G5
        if (mus_sting == 54) { snd_sample_ch(9, rau_bassdrum, RAU_BASSDRUM_N, 0, 11025, 66, 64, 0); snd_sample_ch(1, rau_lowbrass, RAU_LOWBRASS_N, 0, mus_hz(55), 42, 64, 0); }
        if ((mus_sting % 12) == 0) {
            int k = mus_sting / 12;
            if (k >= 1 && k <= 4) snd_sample_ch(0, rau_cornet, RAU_CORNET_N, 0, mus_hz(wn[4 - k]), 64, 64, 0);
            if (k == 1) snd_sample_ch(1, rau_lowbrass, RAU_LOWBRASS_N, 0, mus_hz(43), 50, 64, 0);
        }
        if ((mus_sting % 3) == 0 && mus_sting > 12) snd_sample_ch(3, rau_snare, RAU_SNARE_N, 0, 11025, 24, 64, 0);
        mus_sting--;
    }
    if (mus_cur < 0) return;
    if (mus_tick > 0) { mus_tick--; return; }
    const RhSong *s = &rh_songs[mus_cur]; mus_tick = s->step - 1;
    for (int i = 0; i < s->nv; i++) {
        const RhVoice *v = &s->v[i]; if (v->inst == 5) continue;
        if (mus_left[i] <= 0) { const MusN *m = &v->seq[mus_idx[i]]; mus_trigger(v, m->n); mus_left[i] = m->d; if (++mus_idx[i] >= v->n) mus_idx[i] = 0; }
        mus_left[i]--;
    }
}
static void rhod_audio_step(void)    // one call per frame: pick the song for the current screen, wind bed in mission, run the sequencer
{
    int wantSong = -1, wantAmb = 0;
    if (state == ST_TITLE || state == ST_LOAD || state == ST_ARCH || state == ST_COMIC) wantSong = 0;
    else if (state == ST_INTRO || state == ST_PLAY) { wantSong = 1; wantAmb = 1; }
    if (rhod_fade_to >= 0) wantSong = 0;
    if (wantSong >= 0) mus_set(wantSong); else if (mus_cur >= 0) mus_set(-1);
    if (wantAmb && !amb_on) { snd_sample_ch(4, rau_wind, RAU_WIND_N, 0, 11025, 15, 64, 1); amb_on = 1; }
    else if (!wantAmb && amb_on) { snd_stop(4); amb_on = 0; }
    mus_frame();
}

// small fast float helpers for the per-frame soldier logic (keeps the ARM9 soft-float math out of libm)
static float fast_sqrtf(float x) { if (x <= 1e-8f) return 0; union { float f; unsigned i; } u; u.f = x; u.i = (u.i >> 1) + 0x1fc00000u; float y = u.f; y = 0.5f * (y + x / y); y = 0.5f * (y + x / y); return y; }
static float fast_atan2f(float y, float x)
{
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y; int sw = ay > ax; if (sw) { float t = ax; ax = ay; ay = t; }
    float a = ax > 1e-6f ? ay / ax : 0.0f, s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (sw) r = 1.57079637f - r; if (x < 0) r = 3.14159274f - r; if (y < 0) r = -r; return r;
}
static float fast_sinf(float a)
{
    const float pi = 3.14159274f, halfpi = 1.57079637f, two = 6.28318548f;
    while (a > pi) a -= two; while (a < -pi) a += two;
    float sg = a < 0 ? -1.0f : 1.0f, q = a < 0 ? -a : a; if (q > halfpi) q = pi - q;
    float r = 1.27323954f * q - 0.40528473f * q * q; if (r > 1.0f) r = 1.0f; if (r < 0.0f) r = 0.0f;
    return sg * r;
}
static float fast_cosf(float a) { return fast_sinf(a + 1.57079637f); }
static float ramp_h(const Cb *c, float x, float z)
{
    float t = c->axis == 2 ? (z - c->z0) / (c->z1 - c->z0) : (x - c->x0) / (c->x1 - c->x0); if (t < 0) t = 0; if (t > 1) t = 1; return c->y0 + c->h0 + (c->h1 - c->h0) * t;
}
// highest walkable surface under (x,z) that is not above 'ref + step'
static float floor_at(float x, float z, float ref, float r)
{
    float f = 0; int cx = (int)floorf((x + 64.0f) * (1.0f / GCELL)), cz = (int)floorf((z + 64.0f) * (1.0f / GCELL));
    for (int oz = -1; oz <= 1; oz++) for (int ox = -1; ox <= 1; ox++) {
        int gx = cx + ox, gz = cz + oz; if ((unsigned)gx >= GN || (unsigned)gz >= GN) continue;
        int cell = gz * GN + gx; u16 cn = gcnt[cell]; if (cn == 0) continue;
        if (cn != 0xffff) { for (int k = 0; k < cn; k++) { const Cb *c = &cb[glist[cell][k]];
                if (x < c->x0 - r * 0.3f || x > c->x1 + r * 0.3f || z < c->z0 - r * 0.3f || z > c->z1 + r * 0.3f) continue;
                float top = c->ramp ? ramp_h(c, x, z) : c->y1; if (top <= ref + 0.62f && top > f) f = top; } continue; }
        const u32 *bm = gbits[cell];
        for (int w = 0; w < (MAXB + 31) / 32; w++) { u32 bits = bm[w]; while (bits) { int b = __builtin_ctz(bits); bits &= bits - 1; int i = w * 32 + b; if (i >= nb) continue;
            const Cb *c = &cb[i]; if (x < c->x0 - r * 0.3f || x > c->x1 + r * 0.3f || z < c->z0 - r * 0.3f || z > c->z1 + r * 0.3f) continue;
            float top = c->ramp ? ramp_h(c, x, z) : c->y1; if (top <= ref + 0.62f && top > f) f = top; } }
    }
    return f;
}
static int blocked(float x, float z, float y, float h, float r)
{
    int cx = (int)floorf((x + 64.0f) * (1.0f / GCELL)), cz = (int)floorf((z + 64.0f) * (1.0f / GCELL));
    for (int oz = -1; oz <= 1; oz++) for (int ox = -1; ox <= 1; ox++) {
        int gx = cx + ox, gz = cz + oz; if ((unsigned)gx >= GN || (unsigned)gz >= GN) continue;
        int cell = gz * GN + gx; u16 cn = gcnt[cell]; if (cn == 0) continue;
        if (cn != 0xffff) { for (int k = 0; k < cn; k++) { const Cb *c = &cb[glist[cell][k]];
                if (c->ramp) continue; if (x < c->x0 - r || x > c->x1 + r || z < c->z0 - r || z > c->z1 + r) continue;
                if (c->y1 > y + 0.6f && c->y0 < y + h) return 1; } continue; }
        const u32 *bm = gbits[cell];
        for (int w = 0; w < (MAXB + 31) / 32; w++) { u32 bits = bm[w]; while (bits) { int b = __builtin_ctz(bits); bits &= bits - 1; int i = w * 32 + b; if (i >= nb) continue;
            const Cb *c = &cb[i]; if (c->ramp) continue; if (x < c->x0 - r || x > c->x1 + r || z < c->z0 - r || z > c->z1 + r) continue;
            if (c->y1 > y + 0.6f && c->y0 < y + h) return 1; } }
    }
    for (int rr = 0; rr < rail_n; rr++)                              // train wagons and locomotives stand solid on the rails
    {   int t = rl_t[rr]; if (t < 2) continue; float base = rl_y[rr], top = base + (t == 2 ? 1.72f : 2.38f); if (top <= y + 0.6f || base >= y + h) continue;
        float dx = x - rl_x[rr], dz = z - rl_z[rr], a = rl_yaw[rr], c = cosf(a), s = sinf(a);
        float along = dx * s - dz * c, lat = dx * c + dz * s;
        if (fabsf(along) < 2.80f + r && fabsf(lat) < 0.62f + r) return 1;
    }
    return 0;
}
// round body against boxes: the player is a circle, so corners slide instead of snagging on the square test
static int circ_hits(const Cb *c, float x, float z, float y, float h, float r)
{
    if (c->ramp) return 0; if (c->y1 <= y + 0.6f || c->y0 >= y + h) return 0;
    float dx = x < c->x0 ? c->x0 - x : x > c->x1 ? x - c->x1 : 0, dz = z < c->z0 ? c->z0 - z : z > c->z1 ? z - c->z1 : 0;
    return dx * dx + dz * dz < r * r;
}
static int blockedc(float x, float z, float y, float h, float r)
{
    int cx = (int)floorf((x + 64.0f) * (1.0f / GCELL)), cz = (int)floorf((z + 64.0f) * (1.0f / GCELL));
    for (int oz = -1; oz <= 1; oz++) for (int ox = -1; ox <= 1; ox++) {
        int gx = cx + ox, gz = cz + oz; if ((unsigned)gx >= GN || (unsigned)gz >= GN) continue;
        int cell = gz * GN + gx; u16 cn = gcnt[cell]; if (cn == 0) continue;
        if (cn != 0xffff) { for (int k = 0; k < cn; k++) if (circ_hits(&cb[glist[cell][k]], x, z, y, h, r)) return 1; continue; }
        const u32 *bm = gbits[cell];
        for (int w = 0; w < (MAXB + 31) / 32; w++) { u32 bits = bm[w]; while (bits) { int b = __builtin_ctz(bits); bits &= bits - 1; int i = w * 32 + b; if (i >= nb) continue; if (circ_hits(&cb[i], x, z, y, h, r)) return 1; } }
    }
    for (int rr = 0; rr < rail_n; rr++)
    {   int t = rl_t[rr]; if (t < 2) continue; float base = rl_y[rr], top = base + (t == 2 ? 1.72f : 2.38f); if (top <= y + 0.6f || base >= y + h) continue;
        float dx = x - rl_x[rr], dz = z - rl_z[rr], a = rl_yaw[rr], c = cosf(a), s = sinf(a);
        float along = dx * s - dz * c, lat = dx * c + dz * s;
        if (fabsf(along) < 2.80f + r && fabsf(lat) < 0.62f + r) return 1;
    }
    return 0;
}
static int seg_hits_box(const Cb *c, float ox, float oy, float oz, float dx, float dy, float dz, float *tout)
{
    float t0 = 0, t1 = *tout; float o[3] = { ox, oy, oz }, d[3] = { dx, dy, dz }, lo[3] = { c->x0, c->y0, c->z0 }, hi[3] = { c->x1, c->y1, c->z1 };
    for (int a = 0; a < 3; a++)
    {   if (fabsf(d[a]) < 1e-6f) { if (o[a] < lo[a] || o[a] > hi[a]) return 0; }
        else { float a0 = (lo[a] - o[a]) / d[a], a1 = (hi[a] - o[a]) / d[a]; if (a0 > a1) { float t = a0; a0 = a1; a1 = t; } if (a0 > t0) t0 = a0; if (a1 < t1) t1 = a1; if (t0 > t1) return 0; }
    }
    *tout = t0; return 1;
}
static float world_ray(float ox, float oy, float oz, float dx, float dy, float dz, float maxt)    // nearest world hit distance (boxes + ground)
{
    float best = maxt; if (dy < -1e-5f) { float t = -oy / dy; if (t > 0 && t < best) best = t; }
    for (int i = 0; i < nb; i++) { float t = best; if (seg_hits_box(&cb[i], ox, oy, oz, dx, dy, dz, &t) && t < best) best = t; }
    return best;
}
static int has_los(float x0, float y0, float z0, float x1, float y1, float z1)
{
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0, l = fast_sqrtf(dx * dx + dy * dy + dz * dz); if (l < 0.1f) return 1;
    float xa = x0 < x1 ? x0 : x1, xb = x0 > x1 ? x0 : x1, ya = y0 < y1 ? y0 : y1, yb = y0 > y1 ? y0 : y1, za = z0 < z1 ? z0 : z1, zb = z0 > z1 ? z0 : z1;
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i];
        if (xb < c->x0 || xa > c->x1 || ya > c->y1 || yb < c->y0 - 0.5f || zb < c->z0 || za > c->z1) continue;
        float t = 1; if (seg_hits_box(c, x0, y0, z0, dx, dy, dz, &t) && t < 0.98f && c->y1 > y0 - 0.5f) return 0; }
    return 1;
}

// ---------------------------------------------------------------- inventory (logic lives in inv.c, tested on the host)
#define INVT_MAX 8
static Inv inv; static InvItem invItems[INVT_MAX]; static int invN;
static InvSlot invStart[INV_SLOTS]; static int invStartN;
static char savePath[256]; static int saveOk;
static const InvItem DEF_ITEMS[] = { { "STIMPAK", INV_USE_HEAL, 45 }, { "ROUNDS", INV_USE_AMMO, 20 }, { "SHELLS", INV_USE_AMMO, 10 } };
static const InvSlot DEF_SLOTS[] = { { 1, 2 }, { 2, 36 } };
static void inv_default_table(void)
{
    invN = (int)(sizeof DEF_ITEMS / sizeof DEF_ITEMS[0]); memcpy(invItems, DEF_ITEMS, sizeof DEF_ITEMS);
    invStartN = (int)(sizeof DEF_SLOTS / sizeof DEF_SLOTS[0]); memcpy(invStart, DEF_SLOTS, sizeof DEF_SLOTS);
}
// INVT section: count(1) slots(1) | items (count x 12: name, kind, amount) | start slots (slots x 2: id, count)
static void inv_read_section(const u8 *p, unsigned size)
{
    if (size < 2) return; int ni = p[0], ns = p[1];
    if (ni < 1 || ni > INVT_MAX || ns < 0 || ns > INV_SLOTS || size < (unsigned)(2 + ni * 12 + ns * 2)) return;
    for (int i = 0; i < ni; i++) { memcpy(&invItems[i], p + 2 + i * 12, 12); invItems[i].name[INV_NAME - 1] = 0; }
    invN = ni; invStartN = ns;
    for (int i = 0; i < ns; i++) { invStart[i].id = p[2 + ni * 12 + i * 2]; invStart[i].count = p[3 + ni * 12 + i * 2]; }
}
// ---------------------------------------------------------------- engine rules (RULS section, packed by kit/nrworld3d.js)
// The knobs a user turns without touching C: how tough enemies are, how rich the loot is, how long a day
// lasts, honor that moves when you kill, and extra enemies roaming. No RULS section = the classic game.
static int ruleScale = 100, ruleLoot = 40, ruleDay = 0, ruleHonor = 0, ruleStep = 0, ruleExtra = 0, ruleFlags = 0, honorA = 0;
static void rules_read_section(const u8 *p, unsigned size)
{
    if (size < 16 || memcmp(p, "RULS", 4) || p[4] != 1) return;
    ruleFlags = p[5]; ruleScale = p[6] ? p[6] : 100; ruleLoot = p[7] > 100 ? 100 : p[7];
    ruleDay = p[8] | (p[9] << 8); ruleHonor = (s16)(p[10] | (p[11] << 8)); ruleStep = (s16)(p[12] | (p[13] << 8)); ruleExtra = p[14];
}
static void inv_reset(void) { inv_init(&inv, invItems, invN); for (int i = 0; i < invStartN; i++) inv_add(&inv, invStart[i].id, invStart[i].count); }
static int savewarn;
static int inv_save(void)
{
    if (!saveOk || !savePath[0]) return 0;
    u8 b[INV_PACK_SIZE]; if (inv_pack(&inv, b, sizeof b) != INV_PACK_SIZE) return 0;
    FILE *f = fopen(savePath, "wb"); if (!f) return 0;
    if (fwrite(b, INV_PACK_SIZE, 1, f) != 1) { fclose(f); return 0; }
    fclose(f); return 1;
}
/* save, and tell the player when it did not work (full or removed card) instead of failing silently */
static void inv_persist(void)
{
    if (inv_save() || !saveOk) return;
    savewarn = 240; say("SAVE FAILED");
}
static void inv_load(void)
{
    if (!saveOk || !savePath[0]) return; u8 b[INV_PACK_SIZE]; FILE *f = fopen(savePath, "rb"); if (!f) return;
    int got = (int)fread(b, 1, sizeof b, f); fclose(f); if (got == INV_PACK_SIZE) inv_unpack(&inv, b, got);
}
static void inv_path(int argc, char **argv)
{
    savePath[0] = 0; if (argc < 1 || !argv[0] || strlen(argv[0]) < 4 || strlen(argv[0]) > 250) return;
    strcpy(savePath, argv[0]); char *dot = strrchr(savePath, '.'); if (dot) strcpy(dot, ".sav"); else strcat(savePath, ".sav");
}
static void inv_use_current(void)
{
    int ammo = nw > wsel ? res[wsel] : 0, kind = inv_use(&inv, &hp, maxhp, 0, &ammo);
    if (kind == INV_USE_HEAL) { say("HEALTH"); sfx_blip(1100, 1); sfx_chime(); }
    else if (kind == INV_USE_AMMO) { if (nw > wsel) res[wsel] = ammo; say("AMMO"); sfx_blip(1200, 1); sfx_chime(); }
    else if (kind == INV_ERR_UNUSABLE) say("CANNOT USE");
    else if (kind == INV_ERR_NOEFFECT) say("NO EFFECT");
    else if (kind == INV_ERR_EMPTY) say("EMPTY SLOT");
    if (kind > 0) inv_persist();
}

// ---------------------------------------------------------------- setup
static const Wp DW[2] = { { "RIFLE", 8, 5, 30, 1, 210, 20, 1, 100, { 0, 0 } }, { "PISTOL", 22, 16, 12, 1, 60, 4, 0, 80, { 0, 0 } } };
static const Et DE[3] = { { 20, 0, 33, 6, 55, 3, 7, 100, 78, 14, 0x28a4 | 0x8000 }, { 45, 70, 43, 11, 44, 4, 4, 300, 100, 18, 0x1d66 | 0x8000 }, { 30, 30, 34, 48, 140, 1, 0, 250, 100, 40, 0x3c0c | 0x8000 } };
static Bx dbox[6]; static Ent dent[10]; static Hd dhd;
static void default_world(void)
{
    memset(&dhd, 0, sizeof dhd); dhd.mode = M_SAND; dhd.nbox = 6; dhd.nent = 7; dhd.nweap = 2; dhd.nety = 3; dhd.half = 40 * 8; dhd.sky0 = RGB15(12, 20, 30) | BIT(15); dhd.sky1 = RGB15(20, 26, 31) | BIT(15); dhd.ground = RGB15(10, 20, 8) | BIT(15);
    dhd.time = 300; dhd.goal = 3; dhd.run = 82; dhd.jump = 108; dhd.grav = 260; dhd.hp = 6; dhd.sh = 0; strcpy(dhd.title, "NOTAREAL 3D WORLD");
    static const s16 bx[6][6] = { { -12, 0, 10, 12, 3, 22 }, { -4, 3, 14, 8, 6, 20 }, { 14, 0, -8, 24, 4, -2 }, { -24, 0, -10, -18, 8, -4 }, { 0, 0, -20, 6, 2, -14 }, { 22, 0, 12, 30, 5, 20 } };
    for (int i = 0; i < 6; i++) { for (int k = 0; k < 6; k++) (&dbox[i].x0)[k] = bx[i][k] * 8; dbox[i].col = RGB15(24, 18, 12) | BIT(15); dbox[i].top = RGB15(14, 24, 10) | BIT(15); }
    for (int i = 0; i < 3; i++) { dent[i].type = 4; dent[i].x = (i * 10 - 10) * 8; dent[i].z = (i * 7 + 8) * 8; dent[i].y = 9 * 8; }
    H = &dhd; B = dbox; E0 = dent; W = DW; ET = DE; nb = 6; ne0 = 3; nw = 2; nety = 3;
}
static void load_world(void)
{
    const Hdr *h = (const Hdr *)nr_gamedata; H = 0;
    if (h->used) for (unsigned i = 0; i < h->count; i++) if (!memcmp(h->sec[i].id, "W3DW", 4)) { const u8 *p = nr_gamedata + h->sec[i].off; H = (const Hd *)p; p += sizeof(Hd); B = (const Bx *)p; nb = H->nbox; p += nb * sizeof(Bx); E0 = (const Ent *)p; ne0 = H->nent; p += ne0 * sizeof(Ent); W = (const Wp *)p; nw = H->nweap; p += nw * sizeof(Wp); ET = (const Et *)p; nety = H->nety; }
    if (!H) default_world(); if (nb > MAXB) nb = MAXB; if (ne0 > MAXE) ne0 = MAXE;
    invN = 0; invStartN = 0;
    if (h->used && h->count < 32) for (unsigned i = 0; i < h->count; i++) if (!memcmp(h->sec[i].id, "INVT", 4)) inv_read_section(nr_gamedata + h->sec[i].off, h->sec[i].size);
    if (h->used && h->count < 32) for (unsigned i = 0; i < h->count; i++) if (!memcmp(h->sec[i].id, "RULS", 4)) rules_read_section(nr_gamedata + h->sec[i].off, h->sec[i].size);
    if (!invN) inv_default_table();
    for (int i = 0; i < nb; i++) make_box(&cb[i], &B[i]);
    grid_build();
    W0 = W; ET0 = ET; RM = 0; rhod_n = 0; rhod_unlocked = 1; memset(rhod_done, 0, sizeof rhod_done); rhod_enemyPct = 100; rhod_hp0 = H->hp ? H->hp : 100;
    rArtP = rSprP = rTexP = rPrpP = 0; rArtS = rSprS = rTexS = 0; rArtN = rSprN = rTexN = 0;
    if (h->used && h->count < 32 && H->mode == 6) for (unsigned i = 0; i < h->count; i++) {
        const u8 *sp = nr_gamedata + h->sec[i].off; unsigned ss = h->sec[i].size;
        if (!memcmp(h->sec[i].id, "RHOD", 4)) { if (ss >= 8 && sp[0] == 1 && sp[1] > 0) { RM = (const RhM *)(sp + 8); rhod_n = sp[1] > 15 ? 15 : sp[1]; rhod_enemyPct = sp[2] ? sp[2] : 100; { const RhM *m0 = (const RhM *)RM; unsigned bm = (unsigned)m0->time | (((unsigned)m0->pad2 & 0xff) << 16); for (int k = 0; k < 6; k++) { unsigned c = (bm >> (k * 3)) & 7; rhod_kc[k] = (u8)(c < 6 ? c : 0); rhod_kb[k] = rhod_btn_mask[rhod_kc[k]]; } } } }
        else if (!memcmp(h->sec[i].id, "RART", 4) && ss >= 8 && sp[0] == 1) { rArtP = sp; rArtS = ss; rArtN = sp[1] > 16 ? 16 : sp[1]; }
        else if (!memcmp(h->sec[i].id, "RSPR", 4) && ss >= 8 && sp[0] == 1) { rSprP = sp; rSprS = ss; rSprN = sp[1] > 16 ? 16 : sp[1]; }
        else if (!memcmp(h->sec[i].id, "RTEX", 4) && ss >= 8 && sp[0] == 1) { rTexP = sp; rTexS = ss; rTexN = sp[1] > 8 ? 8 : sp[1]; }
        else if (!memcmp(h->sec[i].id, "RPRP", 4) && ss >= 8 && sp[0] == 1) { rPrpP = sp; }
    }
    mode = (H->mode == 6 && RM) ? M_RHOD : (H->mode > 2 ? 0 : H->mode); if (mode == M_RHOD) useTex = 0; tp = H->res & 1; plat = (H->res & 2) != 0 && mode == 0; sky0 = H->sky0 | BIT(15); sky1 = H->sky1 | BIT(15); groundc = H->ground | BIT(15); RUN = H->run / 10.0f; JUMP = H->jump / 10.0f; GRAV = H->grav / 10.0f; if (RUN < 2) RUN = 7; if (JUMP < 2) JUMP = 9; if (GRAV < 5) GRAV = 24;
}
static void new_game(void)
{
    px = H->sx / 8.0f; pz = H->sz / 8.0f; yaw = H->yaw * 0.0174533f; pit = 0; py = floor_at(px, pz, 50, 0.4f); vy = 0; hp = H->hp ? H->hp : 100; sh = H->sh; maxhp = hp; maxsh = sh; wsel = 0; cdw = reload = 0; score = stars = kills = 0; state = 0; tleft = H->time * 60; goal = H->goal;
    for (int i = 0; i < 4; i++) { mag[i] = i < nw ? W[i].mag : 0; res[i] = i < nw ? W[i].reserve : 0; }
    nen = npk = 0; killsNeeded = 0; static int dummy; (void)dummy; inv_reset(); inv_load();
    for (int i = 0; i < ne0; i++)
    {   const Ent *e = &E0[i];
        if (e->type <= 3 && nen < MAXE) { En *n = &en[nen++]; memset(n, 0, sizeof *n); n->x = e->x / 8.0f; n->z = e->z / 8.0f; n->y = floor_at(n->x, n->z, e->y / 8.0f + 1, 0.4f); n->type = e->type < nety ? e->type : 0; n->hp = ET[n->type].hp * ruleScale / 100; if (n->hp < 1) n->hp = 1; n->sh = ET[n->type].sh; n->alive = 1; n->yaw = frand() * 6.28f; n->cd = 30 + rnd() % 60; if (e->flags & 1) n->st = 0; killsNeeded++; }
        else if (e->type >= 4 && npk < MAXE) { Pk *k = &pk[npk++]; k->x = e->x / 8.0f; k->y = e->y / 8.0f; k->z = e->z / 8.0f; k->type = e->type; k->taken = 0; }
    }
    honorA = ruleHonor;
    for (int i = 0; i < ruleExtra && nety > 0 && nen < MAXE; i++)        // the sandbox knob: more trouble on the map
    {   En *n = &en[nen++]; memset(n, 0, sizeof *n);
        n->x = px + (frand() - .5f) * 20; n->z = pz + (frand() - .5f) * 20; n->y = floor_at(n->x, n->z, 40, .4f);
        n->type = rnd() % nety; n->hp = ET[n->type].hp * ruleScale / 100; if (n->hp < 1) n->hp = 1; n->sh = ET[n->type].sh;
        n->alive = 1; n->yaw = frand() * 6.28f; n->cd = 30 + rnd() % 60;
    }
    if (mode == M_SAND && goal == 0) goal = npk;
    say(mode == M_SAND ? "COLLECT THE STARS" : mode == M_WAR ? "CLEAR THE AREA" : "CLEAR THE RAIDERS");
}

// ---------------------------------------------------------------- 2D text on the stylus screen
static u16 botb[256 * 192], *botv, *fbp;
static u8 hud_dirty = 1; static int hud_fl_pend = -1;
#define C_BLK RGB15(1, 1, 3) | BIT(15)
static char *unum(char *d, int v) { char t[12]; int n = 0; if (v < 0) { *d++ = '-'; v = -v; } do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n) *d++ = t[--n]; return d; }
static void px2(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) fbp[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c)      // clipped row fill, 32-bit stores where it can
{
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > 256) w = 256 - x; if (y + h > 192) h = 192 - y; if (w <= 0 || h <= 0) return;
    u32 cc = (u32)c | ((u32)c << 16);
    for (int j = y; j < y + h; j++) { u16 *p = fbp + j * 256 + x; int n = w;
        if (((u32)p) & 2) { *p++ = c; n--; }
        u32 *q = (u32 *)p; int m = n >> 1; for (int i = 0; i < m; i++) q[i] = cc; if (n & 1) p[n - 1] = c; }
}
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; if (x >= 0 && x <= 247 && y >= 0 && y <= 183) { u16 *p = fbp + y * 256 + x; for (int j = 0; j < 8; j++, p += 256) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { p[256 + i + 1] = 0x8000; p[i] = c; } } else for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { px2(x + i + 1, y + j + 1, 0x8000); px2(x + i, y + j, c); } } }
// Compact 3 x 5 pixel font (4 px advance) for labels, the objective bar and the touch-button captions
static const char *g3(char ch)
{
    static const char *const A[26] = {
    ".#.#.#####.##.#",
    "##.#.###.#.###.",
    "####..#..#..###",
    "##.#.##.##.###.",
    "####..##.#..###",
    "####..##.#..#..",
    "####..#.##.####",
    "#.##.#####.##.#",
    "###.#..#..#.###",
    "..#..#..##.####",
    "#.##.###.#.##.#",
    "#..#..#..#..###",
    "#.########.##.#",
    "##.#.##.##.##.#",
    "####.##.##.####",
    "####.#####..#..",
    "####.##.####..#",
    "##.#.###.#.##.#",
    "####..###..####",
    "###.#..#..#..#.",
    "#.##.##.##.####",
    "#.##.##.##.#.#.",
    "#.##.########.#",
    "#.##.#.#.#.##.#",
    "#.##.####.#..#.",
    "###..#.#.#..###" };
    static const char *const D[10] = {
    "####.##.##.####",
    ".#.##..#..#.###",
    "###..#####..###",
    "###..####..####",
    "#.##.####..#..#",
    "####..###..####",
    "####..####.####",
    "###..#..#..#..#",
    "####.#####.####",
    "####.####..####" };
    static const char *const DOT = "...............";
    if (ch == ' ') return DOT;
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    if (ch >= 'A' && ch <= 'Z') return A[ch - 'A'];
    if (ch >= '0' && ch <= '9') return D[ch - '0'];
    switch (ch) {
    case ':': return "....#.....#....";
    case '-': return "......###......";
    case '.': return ".............#.";
    case '/': return "..#..#.#.#..#..";
    case '%': return "#.#..#.#.#..#.#";
    case ',': return "..........#.#..";
    case '!': return ".#..#..#.....#.";
    case '+': return "....#.###.#....";
    case '=': return "...###...###...";
    case '(': return ".#.#..#..#...#.";
    case ')': return ".#...#..#..#.#.";
    case '?': return "###..#.#.....#.";
    case '>': return "#...#...#.#.#..";
    case '<': return "..#.#.#...#...#";
    }
    return DOT;
}
static int swidth(const char *s) { int n = 0; for (; *s; s++) n += 4; return n; }
static void sfont(int x, int y, const char *s, u16 c)
{
    for (; *s; s++, x += 4) { const char *g = g3(*s); if (x >= 0 && x <= 251 && y >= 0 && y <= 185) { for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g[j * 3 + i] == '#') { fbp[(y + j + 1) * 256 + x + i + 1] = 0x8000; fbp[(y + j) * 256 + x + i] = c; } } else for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g[j * 3 + i] == '#') { px2(x + i + 1, y + j + 1, 0x8000); px2(x + i, y + j, c); } }
}
static void bar(int x, int y, int w, int v, int mx, u16 c) { rect(x, y, w, 6, RGB15(4, 4, 6) | BIT(15)); if (mx > 0) rect(x, y, w * (v < 0 ? 0 : v > mx ? mx : v) / mx, 6, c); }
// 5 x 7 pixel font (6 px advance, 1 px shadow) for the campaign UI: labels, counters, buttons and captions
static const u8 F5[][7] = {
    {0,0,0,0,0,0,0}, {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {15,16,16,16,16,16,15}, {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16}, {15,16,16,17,17,17,14},
    {17,17,17,31,17,17,17}, {31,4,4,4,4,4,31}, {7,1,1,1,1,17,14}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31}, {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17}, {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10},
    {17,17,10,4,10,17,17}, {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}, {14,17,19,21,25,17,14}, {4,12,4,4,4,4,31}, {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2},
    {31,16,30,1,1,17,14}, {14,16,16,30,17,17,14}, {31,1,2,4,4,4,4}, {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}, {0,0,0,0,0,0,4}, {0,0,0,0,0,4,8}, {0,4,4,0,4,4,0},
    {0,0,0,14,0,0,0}, {1,1,2,4,8,16,16}, {17,18,2,4,8,9,17}, {4,4,4,4,4,0,4}, {0,4,4,31,4,4,0}, {0,0,31,0,31,0,0}, {6,4,8,8,8,4,6}, {12,4,2,2,2,4,12},
    {14,17,1,2,4,0,4}, {16,8,4,2,4,8,16}, {1,2,4,8,4,2,1}, {4,4,0,0,0,0,0}, {7,4,4,4,4,4,7}, {28,4,4,4,4,4,28}, {0,21,14,31,14,21,0},
};
static const u8 F5MAP[96] = {
    0, 43, 0, 0, 0, 42, 0, 51, 46, 47, 54, 44, 38, 40, 37, 41, 27, 28, 29, 30, 31, 32, 33, 34,
    35, 36, 39, 0, 50, 45, 49, 48, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 52, 0, 53, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static int fw5(const char *s) { int n = 0; for (; *s; s++) n += 6; return n > 0 ? n - 1 : 0; }
static void f5(int x, int y, const char *s, u16 c)
{
    for (; *s; s++, x += 6) { int ch = (u8)*s; if (ch < 32 || ch > 127) continue; const u8 *g = F5[F5MAP[ch - 32]];
        for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++) if (g[j] & (16 >> i)) {
            if ((unsigned)(x + i + 1) < 256 && (unsigned)(y + j + 1) < 192) fbp[(y + j + 1) * 256 + x + i + 1] = 0x8000;
            if ((unsigned)(x + i) < 256 && (unsigned)(y + j) < 192) fbp[(y + j) * 256 + x + i] = c; } }
}
static void f5c(int cx, int y, const char *s, u16 c) { f5(cx - fw5(s) / 2, y, s, c); }
static void hud_bottom(void)
{
    fbp = botb; rect(0, 0, 256, 192, RGB15(2, 2, 5) | BIT(15)); char b[48]; u16 gold = RGB15(26, 22, 8) | BIT(15), wh = RGB15(28, 28, 28) | BIT(15), gr = RGB15(14, 14, 16) | BIT(15);
    text(6, 4, H->title, gold);
    const char *obj = mode == M_SAND ? "STARS" : mode == M_WAR ? "HOSTILES" : "RAIDERS"; int have = mode == M_SAND ? stars : kills, need = mode == M_SAND ? goal : killsNeeded;
    sprintf(b, "%s %d/%d", obj, have, need); text(6, 18, b, wh); { char *kp = b; memcpy(kp, "SCORE ", 6); kp = unum(kp + 6, score); *kp = 0; } text(6, 30, b, gr);
    if ((ruleFlags & 1) || ruleStep) { sprintf(b, "HONOR %d", honorA); text(150, 4, b, honorA < 0 ? RGB15(28, 6, 6) | BIT(15) : gold); }
    if (H->time) { sprintf(b, "TIME %d:%02d", tleft / 3600, (tleft / 60) % 60); text(6, 42, b, gr); }
    if (mode != M_SAND) { text(6, 58, "HEALTH", gr); bar(6, 68, 100, hp, maxhp, RGB15(24, 5, 5) | BIT(15)); if (maxsh) { text(6, 78, "SHIELD", gr); bar(6, 88, 100, sh, maxsh, RGB15(8, 18, 28) | BIT(15)); }
        if (nw) { char wn[13]; memcpy(wn, W[wsel].name, 12); wn[12] = 0; wn[10] = 0; text(6, 102, wn, wh); sprintf(b, "AMMO %d/%d", mag[wsel], res[wsel]); text(6, 112, b, reload ? gold : wh); } }
    else { text(6, 58, "LIVES", gr); for (int i = 0; i < hp; i++) rect(6 + i * 14, 70, 10, 10, RGB15(26, 6, 6) | BIT(15)); }
    // map: boxes, enemies, pickups, player
    int mx = 130, my = 16, ms = 120; float half = H->half / 8.0f; if (half < 8) half = 60; float k = ms / (half * 2);
    rect(mx, my, ms, ms, RGB15(3, 3, 6) | BIT(15)); for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; int x0 = mx + (int)((c->x0 + half) * k), z0 = my + (int)((c->z0 + half) * k), w = (int)((c->x1 - c->x0) * k) + 1, d = (int)((c->z1 - c->z0) * k) + 1; rect(x0, z0, w, d, c->y1 > 6 ? RGB15(8, 8, 10) | BIT(15) : RGB15(11, 10, 9) | BIT(15)); }
    for (int i = 0; i < npk; i++) if (!pk[i].taken) rect(mx + (int)((pk[i].x + half) * k) - 1, my + (int)((pk[i].z + half) * k) - 1, 3, 3, pk[i].type == 4 || pk[i].type == 7 ? gold : RGB15(8, 26, 8) | BIT(15));
    for (int i = 0; i < nen; i++) if (en[i].alive) rect(mx + (int)((en[i].x + half) * k) - 1, my + (int)((en[i].z + half) * k) - 1, 3, 3, RGB15(28, 4, 4) | BIT(15));
    int ppx = mx + (int)((px + half) * k), ppz = my + (int)((pz + half) * k); rect(ppx - 1, ppz - 1, 3, 3, wh); for (int i = 1; i < 6; i++) px2(ppx + (int)(sinf(yaw) * i), ppz - (int)(cosf(yaw) * i), wh);
    if (mode != M_SAND) { int ex = mx + (int)((H->ex / 8.0f + half) * k), ez = my + (int)((H->ez / 8.0f + half) * k); if (H->ex || H->ez) rect(ex - 2, ez - 2, 5, 5, RGB15(10, 26, 10) | BIT(15)); }
    if (inv.open) {                                     // inventory overlay: slots, cursor, controls
        rect(18, 36, 220, 108, RGB15(2, 4, 8) | BIT(15)); rect(18, 36, 220, 1, gold); rect(18, 143, 220, 1, gold);
        text(26, 40, "INVENTORY", gold);
        for (int i = 0; i < INV_SLOTS; i++) { const InvSlot *sl = inv_slot(&inv, i); int y = 52 + i * 9; if (!sl) continue; const InvItem *it = inv_item(&inv, sl->id); if (!it) continue;
            char line[18]; sprintf(line, "%s%s", i == inv.cursor ? ">" : " ", it->name); text(26, y, line, i == inv.cursor ? wh : gr); sprintf(line, "X%d", sl->count); text(150, y, line, wh); }
        if (savewarn > 0) text(26, 134, "SAVE FAILED", RGB15(28, 6, 6) | BIT(15));
        else text(26, 134, inv_count(&inv) ? "A USE  TAP ROW  B CLOSE" : "BAG EMPTY  B CLOSE", gr);
    } else if (msgt) text(6, 120, msg, gold);
    text(4, 142, plat ? "A JUMP (CHAIN 3X)  X+A LONG JUMP" : "D-PAD MOVE  L/R TURN  A JUMP", gr); text(4, 152, plat ? "B GROUND POUND  A AT WALL: KICK" : mode == M_SAND ? "STYLUS: LOOK" : "B FIRE  X RELOAD  SEL WEAPON", gr); text(4, 162, "Y 3RD PERSON  STYLUS LOOKS", gr);
    if (state == 1) { text(60, 176, "MISSION COMPLETE  A=AGAIN", gold); } else if (state == 2) text(70, 176, "DOWN  A=RETRY", RGB15(28, 6, 6) | BIT(15));
}

// ---------------------------------------------------------------- game step
static void damage_player(int d)
{
    if (state) return; if (mode == M_RHOD && (rhod_time < 120 || rhod_invuln > 0)) return; hurtf = 12;   // 2 s spawn grace so the first steps of a mission are safe
    if (mode == M_RHOD) { d = rhod_diff == 0 ? (d * 3 + 2) / 5 : rhod_diff == 2 ? (d * 3 + 1) / 2 : d; if (d < 1) d = 1; if (rhod_shake < 0.07f) rhod_shake = 0.07f; }   // difficulty scales incoming damage
    if (mode == M_SAND) { hp--; if (hp <= 0) state = 2; say("OUCH"); return; }
    if (sh > 0) { sh -= d; if (sh < 0) { hp += sh; sh = 0; } } else hp -= d; if (hp <= 0) { hp = 0; state = 2; say("YOU DIED"); if (mode == M_RHOD) { mus_set(-1); mus_sting = 0; if (amb_on) { snd_stop(4); amb_on = 0; } snd_sample_ch(2, rau_bassdrum, RAU_BASSDRUM_N, 0, 11025, 62, 64, 0); } }
    if (mode == M_RHOD && state == 0) { rhod_dmg_t = 0; if (hp > 0 && hp <= 1) { hp = 2; rhod_invuln = rhod_diff == 0 ? 102 : rhod_diff == 1 ? 36 : 6; } }   // 2 HP lethal cushion with a short immunity window
}
static void hurt_enemy(int i, int dmg)
{
    En *n = &en[i]; if (!n->alive) return;
    if (n->sh > 0) { n->sh -= dmg; if (n->sh < 0) { n->hp += n->sh; n->sh = 0; } } else n->hp -= dmg;
    n->hurt = 8; n->st = 2; hitm = 8; if (n->hp <= 0 && mode == M_RHOD) rhod_killm = 16;
    if (mode == M_RHOD) { for (int j = 0; j < nen; j++) { En *m2 = &en[j]; if (m2 == n || !m2->alive || m2->st || m2->squad != n->squad) continue; float ax = m2->x - n->x, az = m2->z - n->z; if (ax * ax + az * az < 26 * 26) { m2->st = 1; m2->share = 0; { int rcd = 50 + (j % 4) * 12; if (m2->cd < rcd) m2->cd = rcd; } } } }
    if (n->hp <= 0) { n->alive = 0; n->dt = 1; kills++; score += ET[n->type].score; say("TARGET DOWN"); if (mode == M_RHOD) { rhod_kills++;
            if (n->role == 1) { for (int j = 0; j < nen; j++) { En *m2 = &en[j]; if (m2 == n || !m2->alive || m2->squad != n->squad) continue; m2->role = 1; m2->atcover = 0; m2->st = 2; m2->share = 1; break; } } }
        if (ruleStep) { honorA += ruleStep; if (honorA > 100) honorA = 100; if (honorA < -100) honorA = -100; }
        if (frand() * 100.0f < (float)ruleLoot && npk < MAXE) { Pk *k = &pk[npk++]; k->x = n->x; k->y = n->y + .3f; k->z = n->z; k->type = frand() < .5f ? 5 : 6; k->taken = 0; } }
}
static void rhod_banner_set(void) { rhod_raise = 20; rhod_banner = 90; if (W && wsel < nw) { memcpy(rhod_banner_s, W[wsel].name, 12); rhod_banner_s[12] = 0; } }
typedef struct { float hipmin, hipmax, ads, decay, fireadd, moveadd, ads_s, near_m, far_m, farfrac, headmul; } RhWp;
static RhWp rhod_wprof(const Wp *w)
{
    RhWp p; p.hipmin = 2.5f; p.hipmax = 6.0f; p.ads = 0.15f; p.decay = 1.2f; p.fireadd = 0.34f; p.moveadd = 0.5f; p.ads_s = 0.20f; p.near_m = 14.0f; p.far_m = 48.0f; p.farfrac = 0.60f; p.headmul = 3.0f;
    if (w->name[0] == 'M' && w->name[1] == 'A') { p.hipmin = 3.0f; p.hipmax = 7.0f; p.ads = 0.35f; p.ads_s = 0.30f; p.fireadd = 0.28f; p.near_m = 12.0f; p.far_m = 42.0f; p.farfrac = 0.55f; }
    else if (w->name[0] == 'A' && w->name[1] == 'K') { p.hipmin = 3.0f; p.hipmax = 7.5f; p.ads = 0.30f; p.ads_s = 0.26f; p.fireadd = 0.30f; p.near_m = 11.0f; p.far_m = 38.0f; p.farfrac = 0.55f; }
    else if (w->name[0] == 'A' && w->name[1] == 'M') { p.hipmin = 3.5f; p.hipmax = 8.0f; p.ads = 0.45f; p.ads_s = 0.24f; p.fireadd = 0.25f; p.near_m = 8.0f; p.far_m = 30.0f; p.farfrac = 0.50f; p.headmul = 2.7f; }
    return p;
}
static void fire(void)
{
    if (!nw || state) return; const Wp *w = &W[wsel]; if (cdw > 0 || reload > 0) return; if (mag[wsel] <= 0) { if (res[wsel] > 0) { reload = w->reload; sfx_reload(); } return; }
    mag[wsel]--; cdw = w->rate; if (rhod_stealth && mode == M_RHOD) sfx_blip(320 + rnd() % 90, 1); else sfx_shot(w->pellets > 1);
    if (mode == M_RHOD) { rhod_recoil = 12; if (rhod_flash < 5) rhod_flash = 5; float k = 1.0f - rhod_ads * 0.006f; float rk = (0.0055f + frand() * 0.0045f) * k; pit += rk; rhod_kick += rk; yaw += (frand() - 0.5f) * 0.009f * k; if (pit > 1.2f) pit = 1.2f; rhod_shake += 0.009f; if (rhod_shake > 0.05f) rhod_shake = 0.05f; }
    if (mode == M_RHOD) { rhod_shots++; float ar = rhod_stealth ? 3.0f : wsel == 3 ? 6.0f : 24.0f; for (int i = 0; i < nen; i++) { En *n = &en[i]; if (!n->alive || n->st) continue; float ddx = n->x - px, ddz = n->z - pz; if (ddx * ddx + ddz * ddz < ar * ar) { n->st = 2; if (n->cd < 20) n->cd = 20; } } } float fx = sinf(yaw) * cosf(pit), fy = sinf(pit), fz = -cosf(yaw) * cosf(pit), ex = px, ey = py + EYE - (mode == M_RHOD ? rhod_crouch_amt * 0.5f : 0.0f), ez = pz;
    RhWp pf = rhod_wprof(w);
    if (mode == M_RHOD) { rhod_spread += pf.fireadd; if (rhod_spread > 1.0f) rhod_spread = 1.0f; }   // each shot widens the cone until it decays
    for (int p = 0; p < w->pellets; p++)
    {   float ax = fx, ay = fy, az = fz;   // shots go where the crosshair points: two-cone spread (hip cone, tight ADS cone)
        float sp;
        if (mode == M_RHOD) { float hip = pf.hipmin + (pf.hipmax - pf.hipmin) * rhod_spread, adsf = rhod_ads / 100.0f; sp = tanf((hip + (pf.ads - hip) * adsf) * 0.0174533f); }
        else sp = w->spread / 1000.0f * 3.0f;
        float dx = ax + (frand() - .5f) * 2.0f * sp, dy = ay + (frand() - .5f) * 2.0f * sp, dz = az + (frand() - .5f) * 2.0f * sp, l = sqrtf(dx * dx + dy * dy + dz * dz); dx /= l; dy /= l; dz /= l;
        float wt = world_ray(ex, ey, ez, dx, dy, dz, 90), bt = wt; int hit = -1;
        for (int i = 0; i < nen; i++) { if (!en[i].alive) continue; float rx = en[i].x - ex, ry = en[i].y + 1.0f - ey, rz = en[i].z - ez, t = rx * dx + ry * dy + rz * dz; if (t < 0 || t > bt) continue; float qx = ex + dx * t - en[i].x, qy = ey + dy * t - (en[i].y + 1.0f), qz = ez + dz * t - en[i].z; float r = 0.6f * ET[en[i].type].scale / 100.0f; if (qx * qx + qz * qz + qy * qy * 0.5f < r * r) { bt = t; hit = i; } }
        if (hit >= 0) {
            int dmg = w->dmg, head = 0;
            if (mode == M_RHOD) {
                float hh = ey + dy * bt - en[hit].y, ff = 1.0f;   // hit height above the feet picks the zone; damage falls off with range
                float zone = hh > 1.42f ? pf.headmul : hh < 0.66f ? 0.70f : 1.0f;
                head = hh > 1.42f;
                if (bt > pf.near_m) { ff = 1.0f - (1.0f - pf.farfrac) * (bt - pf.near_m) / (pf.far_m - pf.near_m); if (ff < pf.farfrac) ff = pf.farfrac; }
                dmg = (int)(w->dmg * ff * zone); if (dmg < 1) dmg = 1;
            }
            hurt_enemy(hit, dmg);
            if (mode == M_RHOD) { rhod_hits++; snd_sample_ch(7, head ? rau_headclick : rau_hollow, head ? RAU_HEADCLICK_N : RAU_HOLLOW_N, 0, 11025, head ? 82 : 74, 64, 0); }
            else sfx_hit();
        }
        else if (mode == M_RHOD && wt < 89.0f) { float hx = ex + dx * wt, hy = ey + dy * wt, hz = ez + dz * wt; int s = -1; for (int e = 0; e < 8; e++) if (rhod_hitk[e] == 0) { s = e; break; } if (s < 0) s = (int)(frames & 7); rhod_hitx[s] = hx; rhod_hity[s] = hy; rhod_hitz[s] = hz; rhod_hitk[s] = 9; rhod_hitc[s] = hy > 0.25f ? 1 : 0; }
    }
}
static void step_player(void)
{
    u32 kh = keysHeld(), kd = rhod_kdown; touchPosition t; touchRead(&t); static int lx = -1, ly = -1;   // main scans keys once per frame; a second scanKeys() here would clear keysDown()
    if (mode == M_RHOD && state == ST_PLAY && rhod_cut_t > 0) { kh = 0; kd = 0; }
    if (savewarn > 0) savewarn--;
    if (kd & KEY_START) { if (inv.open) { inv_close(&inv); inv_persist(); } else inv_open(&inv); return; }
    if (inv.open) {
        if (kd & KEY_DOWN) inv_move(&inv, 1); if (kd & KEY_UP) inv_move(&inv, -1);
        if (kd & KEY_A) inv_use_current();
        if (kh & KEY_TOUCH) { int row = (t.py - 52) / 9; if (t.py >= 50 && t.py < 130 && row >= 0 && row < INV_SLOTS) inv_select(&inv, row); }
        if (kd & KEY_B) { inv_close(&inv); inv_persist(); }
        return;
    }
    int td = mode == M_RHOD && state == ST_PLAY && !rhod_pause && rhod_cut_t <= 0;
    int drv = mode == M_RHOD && veh_in != 0;   // driving: the D-pad steers the vehicle, not the walker
    int btnFire = td && (kh & KEY_TOUCH) && t.px >= 4 && t.px <= 60 && t.py >= 42 && t.py <= 120;
    int btnAim = td && (kh & KEY_TOUCH) && t.px >= 196 && t.px <= 252 && t.py >= 42 && t.py <= 98;
    static int tbKnifePrev, tbReloadPrev;   // latch on the held touch zone, not the pen-down frame (the first pen frame can still carry stale coordinates)
    int tKnife = td && ((kh | kd) & KEY_TOUCH) && t.px >= 4 && t.px <= 60 && t.py >= 124 && t.py <= 158;
    int tReload = td && ((kh | kd) & KEY_TOUCH) && t.px >= 196 && t.px <= 252 && t.py >= 102 && t.py <= 158;
    int btnKnife = tKnife && !tbKnifePrev; tbKnifePrev = tKnife;
    int btnReload = tReload && !tbReloadPrev; tbReloadPrev = tReload;
    static int airPrev; int airNow = td && rhod_strikes > 0 && (kh & KEY_TOUCH) && t.px >= 64 && t.px <= 192 && t.py >= 168 && t.py <= 188; int airTap = airNow && !airPrev; airPrev = airNow;   // latch on the held zone: the pen-down frame can carry stale coordinates
    int anyBtn = td && (kh & KEY_TOUCH) && ((t.px >= 4 && t.px <= 60 && t.py >= 42 && t.py <= 158) || (t.px >= 196 && t.px <= 252 && t.py >= 42 && t.py <= 158));
    if (kh & KEY_TOUCH) { if (airTap) { rhod_call_strike(); lx = ly = -1; } else if (anyBtn) { lx = ly = -1; } else { if (lx >= 0) { float lk = 1.0f - rhod_ads * 0.0018f; int ddx = t.px - lx, ddy = t.py - ly; if (ddx > 32) ddx = 32; if (ddx < -32) ddx = -32; if (ddy > 32) ddy = 32; if (ddy < -32) ddy = -32;   // cap one-frame jumps; the ease keeps the same total angle
                    lookvx += (ddx * 0.011f * lk - lookvx) * 0.55f; lookvy += (ddy * 0.0085f * lk - lookvy) * 0.55f; } lx = t.px; ly = t.py; } } else lx = ly = -1;
    if (lookvx > -0.0004f && lookvx < 0.0004f) lookvx = 0; if (lookvy > -0.0004f && lookvy < 0.0004f) lookvy = 0;
    if (mode != M_RHOD || (state == ST_PLAY && !rhod_pause)) { yaw += lookvx; pit -= lookvy; lookvx *= 0.55f; lookvy *= 0.55f; } else lookvx = lookvy = 0;
    if (mode == M_RHOD) { float tt = (!drv && rhod_turns) ? ((kh & KEY_RIGHT) ? 1.0f : 0.0f) - ((kh & KEY_LEFT) ? 1.0f : 0.0f) : 0.0f; float tv = tt * 0.050f * (1.0f - rhod_ads * 0.0018f); rhod_turnv += (tv - rhod_turnv) * 0.22f; if (rhod_turnv > -0.0006f && rhod_turnv < 0.0006f) rhod_turnv = 0; if (!drv) yaw += rhod_turnv; }
    if (mode == M_RHOD) { rhod_pf = btnFire; rhod_pa = btnAim; rhod_pk = tKnife; rhod_pr = tReload; }
    { static int tutTouchPrev; if (td) { int tt = ((kh & KEY_TOUCH) && t.px > 2 && t.px < 253 && t.py > 2 && t.py < 189) != 0; if (tt && !tutTouchPrev && rhod_cur == 0 && rhod_tut < 2) { rhod_tut++; sfx_blip(1000, 0); } tutTouchPrev = tt; } else tutTouchPrev = 0; }
    if (mode != M_RHOD) { if (!drv && (kh & KEY_LEFT)) yaw -= 0.045f; if (!drv && (kh & KEY_RIGHT)) yaw += 0.045f; if (kh & KEY_L) yaw -= 0.03f; if (kh & KEY_R) yaw += 0.03f; }
    if (mode == M_RHOD) { if (td && (kd & KEY_UP) && !drv) { if (rhod_tapup > 0 && rhod_sprint > 30 && !rhod_crouch && rhod_ads < 30) rhod_sprt = 1; rhod_tapup = 16; } else if (rhod_tapup > 0) rhod_tapup--; if (rhod_sprt) { if (!(kh & KEY_UP) || rhod_crouch || rhod_ads > 30 || reload > 0) rhod_sprt = 0; else if (--rhod_sprint <= 0) { rhod_sprint = 0; rhod_sprt = 0; } } else if (rhod_sprint < 240) rhod_sprint++; }
    if (mode == M_RHOD) { int aimBtn = ((kh & rhod_kb[1]) && rhod_kb[1] != KEY_L && rhod_kb[1] != KEY_R) || btnAim; int wa = td && aimBtn && reload == 0 && rhod_melee == 0; int ainc = nw ? (int)(100.0f / (rhod_wprof(&W[wsel]).ads_s * 60.0f) + 0.5f) : 14; if (ainc < 1) ainc = 1; if (wa && rhod_ads < 100) { rhod_ads += ainc; if (rhod_ads > 100) rhod_ads = 100; } else if (!wa && rhod_ads > 0) { rhod_ads -= 15; if (rhod_ads < 0) rhod_ads = 0; } }
    if (kh & (mode == M_RHOD ? rhod_kb[2] : KEY_X) && mode != M_SAND) { if (reload == 0 && mag[wsel] < W[wsel].mag && res[wsel] > 0) { reload = W[wsel].reload; rhod_reload_t = reload; sfx_reload(); } }
    if (btnReload) { if (reload == 0 && mag[wsel] < W[wsel].mag && res[wsel] > 0) { reload = W[wsel].reload; rhod_reload_t = reload; sfx_blip(600, 0); sfx_reload(); } }
    if (td && (btnKnife || (kd & (mode == M_RHOD ? rhod_kb[5] : KEY_Y))) && rhod_melee == 0) { rhod_melee = 18; rhod_ads = 0; sfx_blip(900, 1); }
    if (mode != M_RHOD && (kd & KEY_Y)) tp ^= 1;
    if (td && (kd & KEY_SELECT)) { rhod_crouch ^= 1; say(rhod_crouch ? "CROUCH" : "STAND"); sfx_blip(rhod_crouch ? 700 : 1000, 0); }
    if (((kd & KEY_SELECT) || (mode == M_RHOD && (kd & rhod_kb[4]))) && nw > 1) { if (mode == M_RHOD) { wsel = (wsel == rhod_w0 && rhod_w1 != rhod_w0) ? rhod_w1 : rhod_w0; cdw = 0; reload = 0; rhod_melee = 0; rhod_ads = 0; rhod_raise = 12; rhod_banner_set(); sfx_blip(1000, 0); } else { wsel = (wsel + 1) % (nw > 4 ? 4 : nw); cdw = 10; reload = 0; } }
    if (pit > 1.2f) pit = 1.2f; if (pit < -1.2f) pit = -1.2f;
    if (state) { if (kd & KEY_A) new_game(); return; }
    float f = 0, r = 0; if (!drv) { if (kh & KEY_UP) f += 1; if (kh & KEY_DOWN) f -= 1; if (mode == M_RHOD && !rhod_turns) { if (kh & KEY_RIGHT) r += 1; if (kh & KEY_LEFT) r -= 1; } }   // D-pad moves and strafes (or turns in TURN mode); it never changes look
    float sp = RUN * (mode == M_SAND ? 1.0f : 0.8f), dt = 1.0f / 60.0f; float mx = sinf(yaw) * f * sp * dt, mz = -cosf(yaw) * f * sp * dt;
    if (mode == M_RHOD && r != 0) { mx += cosf(yaw) * r * sp * dt; mz += sinf(yaw) * r * sp * dt; }
    if (f != 0 && r != 0) { mx *= 0.7071f; mz *= 0.7071f; }
    if ((kh & KEY_UP) && (kh & KEY_DOWN)) { mx = 0; mz = 0; }
    if (mode == M_RHOD) {   // walker: speed builds up and bleeds off, aiming slows the walk, strafe and back-pedal are slower
        float maxsp = sp * 0.9f * (rhod_ads > 30 ? 0.70f : 1.0f) * (rhod_crouch ? 0.65f : 1.0f) * (rhod_sprt ? 1.5f : 1.0f);
        float tf = f > 0 ? 1.0f : f < 0 ? -0.70f : 0.0f, tr = r * (rhod_sprt ? 0.53f : 0.80f); if (tf != 0 && tr != 0) { tf *= 0.7071f; tr *= 0.7071f; }
        float tvx = (sinf(yaw) * tf + cosf(yaw) * tr) * maxsp, tvz = (-cosf(yaw) * tf + sinf(yaw) * tr) * maxsp;
        int mv_in = (f != 0 || r != 0);
        float acc = (mv_in ? (rhod_crouch ? 40.0f : 30.0f) : 44.0f) * (onground ? 1.0f : 0.45f) * dt, dvx = tvx - pvx, dvz = tvz - pvz, dl = sqrtf(dvx * dvx + dvz * dvz);
        if (dl > acc) { dvx = dvx / dl * acc; dvz = dvz / dl * acc; }
        pvx += dvx; pvz += dvz;
        if (!mv_in && pvx * pvx + pvz * pvz < 0.004f) pvx = pvz = 0;
        mx = pvx * dt; mz = pvz * dt; spd = sqrtf(pvx * pvx + pvz * pvz);
    } else if (plat) {   // Mario-64 style: speed builds up and bleeds off, less control in the air, back-pedalling is slow
        float target = f > 0 ? sp : f < 0 ? -sp * 0.5f : 0, acc = (f ? sp * 0.06f : sp * 0.10f) * (onground ? 1.0f : 0.35f);
        if (!onground && lj) acc = 0;
        float dv = target - spd; spd += dv > acc ? acc : dv < -acc ? -acc : dv;
        mx = sinf(yaw) * spd * dt; mz = -cosf(yaw) * spd * dt;
    }
    float ny = py; hitwall = 0;
    if (mode == M_RHOD) {                               // two sub-steps with a round body: walls slide, corners do not snag
        float sx2 = mx * 0.5f, sz2 = mz * 0.5f;
        for (int s = 0; s < 2; s++) {
            if (!blockedc(px + sx2, pz, ny, 1.7f, RAD)) px += sx2; else { hitwall = 1; pvx = 0; }
            if (!blockedc(px, pz + sz2, ny, 1.7f, RAD)) pz += sz2; else { hitwall = 1; pvz = 0; }
        }
    } else { if (!blocked(px + mx, pz, ny, 1.7f, RAD)) px += mx; else hitwall = 1; if (!blocked(px, pz + mz, ny, 1.7f, RAD)) pz += mz; else hitwall = 1; }
    float half = H->half / 8.0f; if (half > 8) { if (px > half - 1) px = half - 1; if (px < -half + 1) px = -half + 1; if (pz > half - 1) pz = half - 1; if (pz < -half + 1) pz = -half + 1; }
    float fl = floor_at(px, pz, py, RAD); if (!onground || vy > 0) { /* airborne */ } else { if (fl > py) { py += (fl - py) * (mode == M_RHOD ? 0.4f : 1.0f); if (fl - py < 0.03f) py = fl; } }
    if (plat && onground) jt += 1;
    if ((kd & KEY_A) && onground && !drv && mode != M_RHOD) {
        if (plat) {
            if (jt < 12 && spd > sp * 0.4f) jchain = jchain < 2 ? jchain + 1 : 0; else jchain = 0;
            float k = jchain == 2 ? 1.64f : jchain == 1 ? 1.24f : 1.0f;   // single / double / triple jump heights (Mario 64: 42 / 52 / 69)
            if ((kh & KEY_X) && spd > sp * 0.4f) { vy = JUMP * 0.72f; lj = 1; spd = sp * 1.6f; jchain = 0; say("LONG JUMP"); } else vy = JUMP * k;
            sfx_blip(jchain == 2 ? 1400 : jchain == 1 ? 1100 : 900, 1);
        } else vy = JUMP;
        onground = 0; if (!plat) sfx_blip(900, 1);
    } else if (plat && !onground && hitwall && (kd & KEY_A)) { vy = JUMP * 1.05f; spd = sp; yaw += 3.14159f; lj = 0; jchain = 0; say("WALL KICK"); sfx_blip(1300, 1); }
    vy -= GRAV * dt; py += vy * dt; fl = floor_at(px, pz, py - vy * dt, RAD);
    if (py <= fl) { if (!onground) { jt = 0; lj = 0; } py = fl; vy = 0; onground = 1; } else if (py > fl + 0.05f) onground = 0; else onground = 1;
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->ramp) continue; if (vy > 0 && px > c->x0 - RAD && px < c->x1 + RAD && pz > c->z0 - RAD && pz < c->z1 + RAD && py + 1.75f > c->y0 && py + 1.6f < c->y0 + 0.4f) vy = 0; }
    if (py < -30) { damage_player(40); px = H->sx / 8.0f; pz = H->sz / 8.0f; py = floor_at(px, pz, 50, RAD); vy = 0; }
    if (mode == M_RHOD) { if (onground && spd > 0.6f) bob += 0.12f + 0.10f * spd / sp; } else if ((f || r) && onground) bob += 0.2f;
    if (cdw > 0) cdw--; if (reload > 0 && --reload == 0) { int n = W[wsel].mag - mag[wsel]; if (n > res[wsel]) n = res[wsel]; mag[wsel] += n; res[wsel] -= n; sfx_blip(500, 0); }
    if (mode != M_SAND) { if (mode == M_RHOD && W && nw) { u32 fb = rhod_kb[0]; int fh = (kh & fb) || btnFire, fe = (kd & fb) || ((btnFire && (kd & KEY_TOUCH)) != 0); if (rhod_melee == 0 && rhod_raise == 0 && (W[wsel].autof ? fh : fe)) fire(); } else if (W && nw && ((kh & KEY_B) && (W[wsel].autof || (kd & KEY_B)))) fire(); }
    else if (kd & KEY_B) { /* sandbox: ground pound feel */ if (!onground) vy = plat ? -24 : -14; }
    if (mode == M_RHOD && rhod_cur == 0 && rhod_cut_t <= 0 && rhod_tut < 2) {   // mission-1 field notes clear on the real action, not only on a touch
        if (rhod_tut == 0 && (f > 0 || r != 0 || (rhod_turns && (kh & (KEY_LEFT | KEY_RIGHT))))) { rhod_tut = 1; sfx_blip(1000, 0); }
        else if (rhod_tut == 1 && (rhod_ads > 20 || ((kh | kd) & rhod_kb[0]))) { rhod_tut = 2; sfx_blip(1100, 0); }
    }
    for (int i = 0; i < npk; i++) { Pk *k = &pk[i]; if (k->taken) continue; float dx = k->x - px, dz = k->z - pz, dy = k->y - (py + 0.9f); if (dx * dx + dz * dz + dy * dy < 1.6f * 1.6f)
        { k->taken = 1; if (k->type == 4) { stars++; score += 500; say("STAR!"); sfx_blip(1500, 0); } else if (k->type == 5) { hp += 25; if (hp > maxhp) hp = maxhp; say("HEALTH"); sfx_blip(1100, 1); } else if (k->type == 6) { for (int q = 0; q < nw; q++) res[q] += W[q].mag; say("AMMO"); sfx_blip(1200, 1); } else if (k->type == 7) { score += 100; if (frand() < .5f) hp = hp + 10 > maxhp ? maxhp : hp + 10; say("LOOT"); sfx_blip(1300, 0); } } }
    if (mode != M_RHOD && (mode == M_SAND ? stars >= goal : killsNeeded > 0 ? kills >= killsNeeded && (!(H->ex || H->ez) || ((px - H->ex / 8.0f) * (px - H->ex / 8.0f) + (pz - H->ez / 8.0f) * (pz - H->ez / 8.0f) < 25)) : 0)) { state = 1; say("COMPLETE"); sfx_blip(2000, 0); }
    if (H->time && state == 0 && --tleft <= 0) { state = 2; say("TIME UP"); }
    if (hurtf > 0) hurtf--; if (hitm > 0) hitm--; if (rhod_killm > 0) rhod_killm--; if (msgt > 0) msgt--;
}
static float ea_d[MAXE];
static int rhod_onscreen(const En *n)    // is this enemy inside the player's view (front cone, inside the 34 m draw range)?
{
    float dx = n->x - px, dz = n->z - pz, d = sqrtf(dx * dx + dz * dz);
    if (d < 1.2f) return 1;
    if (d > 34.0f) return 0;
    float hx = sinf(yaw), hz = -cosf(yaw), along = dx * hx + dz * hz, side = dx * cosf(yaw) + dz * sinf(yaw);
    if (along < 0.3f) return 0;
    return fabsf(side) <= along * 0.60f + 0.4f;   // the 61 degree view plus a small edge margin
}
static void step_enemies(void)
{
    for (int i = 0; i < nen; i++)
    {   En *n = &en[i];
        if (!n->alive) { if (n->dt > 0 && n->dt < 18) n->dt++; continue; }   // the dead fall over during the first frames, then stay down
        n->aim += ((n->st && n->los ? 1.0f : 0.0f) - n->aim) * 0.22f;   // rifle raise: 0 = carried low, 1 = shouldered on a target
        if (n->aim < 0.0f) n->aim = 0.0f; if (n->aim > 1.0f) n->aim = 1.0f;
        const Et *t = &ET[n->type];
        if (n->cd > 0) n->cd--;
        int heavy = mode != M_RHOD || ((frames + i) % 4) == 0;
        if (heavy) {
            const float K = (mode == M_RHOD) ? 4.0f : 1.0f;
            float dx = px - n->x, dz = pz - n->z, d = fast_sqrtf(dx * dx + dz * dz); float wy = (n->st || n->los) ? fast_atan2f(dx, -dz) : 0.0f; ea_d[i] = d;
            if (mode == M_RHOD) { n->vis = rhod_onscreen(n); if (n->vis) { if (n->vist < 9000) n->vist += 4; } else n->vist = 0; }   // 4 frames per heavy pass: visible time for the fair-fire rule
            if (n->hurt > 0) n->hurt--;
            if (mode == M_RHOD) {
                if (d > 60) n->los = 0; else if (((frames + i) % 12) == 0) n->los = has_los(n->x, n->y + 1.5f, n->z, px, py + 1.4f, pz);
                if (n->los) { n->lx = px; n->lz = pz; n->lost = 0; } else if (n->st && n->lost < 900) n->lost += 4;
                if (n->st && !n->share) { n->share = 1;
                    for (int j = 0; j < nen; j++) { En *m2 = &en[j]; if (j == i || !m2->alive || m2->st || m2->squad != n->squad) continue; float sx = m2->x - n->x, sz = m2->z - n->z; if (sx * sx + sz * sz < 26 * 26) { m2->st = 1; m2->share = 1; { int rcd = 50 + (j % 4) * 12; if (m2->cd < rcd) m2->cd = rcd; } } } }
            } else {
                if (((frames + i * 3) & 7) == 0 && d < 60) n->los = has_los(n->x, n->y + 1.5f, n->z, px, py + 1.4f, pz);
                if (d > 60) n->los = 0;
            }
            if (n->st == 0 && n->los) { float det = mode == M_RHOD ? (rhod_stealth ? (rhod_crouch ? 8.0f : 12.0f) : (rhod_crouch ? 11.0f : 16.0f)) : 32.0f; if (d < det) { n->st = 1; if (mode == M_RHOD) { int rcd = 50 + (i % 4) * 12; if (n->cd < rcd) n->cd = rcd; } } }   // sight range plus a short reaction before the first shot
            if (n->st == 0) {
                if (mode == M_RHOD && (n->p1x != 0 || n->p1z != 0)) {          // patrol route: spawn -> P1 -> P2 -> P1 ...
                    float tx = n->wpn == 0 ? n->p1x : n->wpn == 1 ? n->p2x : n->hx, tz = n->wpn == 0 ? n->p1z : n->wpn == 1 ? n->p2z : n->hz;
                    if (n->wpn == 1 && n->p2x == 0 && n->p2z == 0) { tx = n->hx; tz = n->hz; }
                    float vx = tx - n->x, vz = tz - n->z, vd = fast_sqrtf(vx * vx + vz * vz);
                    if (vd < 0.55f) { if (n->wt > 0) { n->wt -= 4; n->yaw += 0.075f; } else { n->wt = 80; n->wpn = n->wpn == 0 ? ((n->p2x != 0 || n->p2z != 0) ? 1 : 2) : 0; } n->anim += 0.06f; }
                    else { float sp2 = t->spd / 10.0f / 60.0f * 0.45f * K, mx2 = vx / vd * sp2, mz2 = vz / vd * sp2;
                        if (!blocked(n->x + mx2, n->z, n->y, 1.7f, 0.45f)) n->x += mx2; if (!blocked(n->x, n->z + mz2, n->y, 1.7f, 0.45f)) n->z += mz2;
                        n->yaw += (fast_atan2f(vx, -vz) - n->yaw) * 0.49f; n->y = floor_at(n->x, n->z, n->y + 1, 0.4f); n->anim += 0.18f * K; }
                } else if (mode == M_RHOD) n->anim += 0.06f;
                else n->anim += 0.02f;
            } else {
                if (mode == M_RHOD && n->st == 2 && d > 70) n->st = 1;
                float want = t->range > 3 ? t->range * 0.6f : 1.2f; n->yaw += (wy - n->yaw) * (mode == M_RHOD ? 0.55f : 0.18f); if (n->yaw - wy > 3.14f) n->yaw -= 6.28f; if (n->yaw - wy < -3.14f) n->yaw += 6.28f;
                float sp = t->spd / 10.0f / 60.0f; int mv = 0;
                if (mode == M_RHOD) {                                              // alerted: cover, leader flank, marksman fallback, last-known search
                    float tx = n->x, tz = n->z; int has = 0, searching = 0;
                    if (n->role == 2 && d < 7.0f && n->los) { tx = n->x - dx / (d > 0.01f ? d : 1.0f) * 4.0f; tz = n->z - dz / (d > 0.01f ? d : 1.0f) * 4.0f; has = 1; n->atcover = 0; }
                    else if (n->role == 1) { float fwx = fast_sinf(yaw), fwz = -fast_cosf(yaw), side = ((i + n->squad) & 1) ? 1.0f : -1.0f; tx = px + fwz * 6.5f * side - fwx * 1.5f; tz = pz - fwx * 6.5f * side - fwz * 1.5f; has = 1; }
                    else if (n->cx != 0 || n->cz != 0) { tx = n->cx; tz = n->cz; has = 1; }
                    if (n->role == 0 && !n->los && n->lost > 110 && (n->lx != 0 || n->lz != 0) && ((n->lx - n->x) * (n->lx - n->x) + (n->lz - n->z) * (n->lz - n->z)) > 1.0f) { tx = n->lx; tz = n->lz; has = 1; searching = 1; }
                    if (has) {
                        float cdx = tx - n->x, cdz = tz - n->z, cdl = fast_sqrtf(cdx * cdx + cdz * cdz);
                        int moveit = n->role == 1 ? (d > want * 0.85f && cdl > 0.6f) : searching ? (cdl > 0.6f) : (!n->atcover && cdl > 0.45f);
                        if (n->role == 2 && n->atcover && !searching && d >= 7.0f) moveit = 0;
                        if (moveit) { float sp2 = sp * 3.0f * (n->role == 1 ? 0.85f : searching ? 0.6f : 1.2f), il = cdl > 0.01f ? cdl : 1.0f, mx = cdx / il * sp2, mz = cdz / il * sp2;
                            if (!blocked(n->x + mx, n->z, n->y, 1.7f, 0.45f)) { n->x += mx; mv = 1; } if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; }
                            if (!mv) { float s2 = fast_sinf(n->yaw + 1.5f) * sp2, c2 = -fast_cosf(n->yaw + 1.5f) * sp2; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; mv = 1; } }
                        } else if (n->role != 1 && !searching) n->atcover = 1;
                    }
                } else if (d > want || !n->los) { float mx = fast_sinf(n->yaw) * sp, mz = -fast_cosf(n->yaw) * sp; if (!blocked(n->x + mx, n->z, n->y, 1.7f, 0.45f)) { n->x += mx; mv = 1; } else if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; } if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; }
                    if (!mv) { float s2 = fast_sinf(n->yaw + 1.5f) * sp, c2 = -fast_cosf(n->yaw + 1.5f) * sp; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; } } }
                else if (t->range > 3) { float s2 = fast_sinf(n->yaw + 1.57f) * sp * 0.6f, c2 = -fast_cosf(n->yaw + 1.57f) * sp * 0.6f; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; mv = 1; } }
                if (mode == M_RHOD) n->y = floor_at(n->x, n->z, n->y + 1, 0.4f);
                if (mv) n->anim += 0.25f * K;
            }
        }
        float d = ea_d[i];
        int cansee = mode != M_RHOD || (n->vis && n->aim > 0.85f && n->vist >= 28);   // hold fire until the shooter is on screen and has shouldered the rifle
        if (n->burst > 0 && (frames & 3) == 0 && n->los && n->st && cansee) { n->burst--; sfx_eshot();
            { float ch = 0.40f - d * 0.014f - t->acc * 0.010f; if (spd > 1.5f) ch -= 0.07f; if (n->role == 2) ch += 0.05f; if (n->atcover) ch -= 0.06f; if (mode == M_RHOD) ch += rhod_diff == 0 ? -0.10f : rhod_diff == 2 ? 0.09f : 0.0f; if (ch < 0.05f) ch = 0.05f;
              float fwd = fast_sinf(n->yaw), fwz = -fast_cosf(n->yaw), mx2 = n->x + fwd * 0.8f, my2 = n->y + 1.15f, mz2 = n->z + fwz * 0.8f, tx2 = px + (frand() - 0.5f) * 1.3f, tz2 = pz + (frand() - 0.5f) * 1.3f;
              float adx = tx2 - mx2, adz = tz2 - mz2, al = sqrtf(adx * adx + adz * adz); if (al < 0.1f) al = 0.1f;
              int ti = 0; for (int g2 = 0; g2 < 10; g2++) if (rhod_tr[g2].t <= 0) { ti = g2; break; }   // visible tracer from the muzzle toward the player
              rhod_tr[ti].x = mx2; rhod_tr[ti].y = my2; rhod_tr[ti].z = mz2; rhod_tr[ti].dx = adx / al; rhod_tr[ti].dz = adz / al; rhod_tr[ti].d = al + 1.5f; rhod_tr[ti].t = 5;
              if (frand() < ch) { rhod_hurt_t = 36; rhod_hurt_x = n->x; rhod_hurt_z = n->z; damage_player(t->dmg); } } }
        else if (n->st && n->cd == 0 && n->los && (t->range > 3 ? (cansee && d < t->range + 8) : d < 1.8f)) { if (t->range > 3) { n->burst = t->burst; n->cd = t->cd; } else { damage_player((t->dmg * 2 + 4) / 5); n->cd = t->cd; } }   // only alerted enemies open fire, and only when they are on screen
        if (mode == M_RHOD && n->st && n->los && n->role != 2 && d > 7.0f && d < 28.0f && n->vis && n->vist >= 28 && rhod_gr_cd <= 0) { for (int g = 0; g < 4; g++) if (!rhod_gr_live[g]) { rhod_gr_live[g] = 1; rhod_gr[g].x = n->x; rhod_gr[g].y = n->y + 1.4f; rhod_gr[g].z = n->z; rhod_gr[g].t = 95.0f; rhod_gr_cd = rhod_diff == 2 ? 150 : rhod_diff == 0 ? 420 : 280; sfx_blip(600, 1); break; } }
    }
}
// ---------------------------------------------------------------- Battle for Rhodesia: C Squadron campaign
// The RHOD section of the data block holds up to 10 missions: each is a RhM header followed by its boxes,
// entities and objectives. A mission is loaded into the same world arrays the other 3D game types use.
static Hd chd; static Bx cbox[MAXB];
static const RhM *rhod_m(int i)
{
    if (!RM || i < 0 || i >= rhod_n) return 0;
    const u8 *p = (const u8 *)RM;
    for (int k = 0; k < i; k++) { const RhM *m = (const RhM *)p; p += sizeof(RhM) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent) + (unsigned)m->nobj * sizeof(RhO) + (unsigned)m->pad[1] * sizeof(RhS) + (unsigned)m->pad[2] * sizeof(RhA); }
    return (const RhM *)p;
}
static const RhO *rhod_o(int i)
{
    const RhM *m = rhod_m(rhod_cur); if (!m || i < 0 || i >= rhod_nobj) return 0;
    return (const RhO *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent)) + i;
}
static const RhS *rhod_sm(const RhM *m, int i)
{
    if (!m || i < 0 || i >= m->pad[1]) return 0;
    return (const RhS *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent) + (unsigned)m->nobj * sizeof(RhO)) + i;
}
static const RhS *rhod_s(int i) { return rhod_sm(rhod_m(rhod_cur), i); }
// scenery mesh props for mission mi (RPRP section): 8 bytes each [type, yaw, x*8, z*8, scale*256]
static const u8 *rhod_props(int mi, int *n)
{
    *n = 0; if (!rPrpP || rPrpP[0] != 1 || mi < 0 || mi >= rPrpP[1]) return 0;
    const u8 *p = rPrpP + 8;
    for (int k = 0; k < mi; k++) { int c = p[0] | (p[1] << 8); p += 2 + c * 8; }
    *n = p[0] | (p[1] << 8); return p + 2;
}
static const char *rhod_who_name[4] = { "SQUAD", "C SQUADRON", "COMMAND", "EXFIL" };
static void rhod_win_now(void);
static int rhod_script_trig(int trig);
static void rhod_bind_default(void); static void rhod_bind_save(void); static void rhod_bind_load(void);
static void rhod_radio_pump(void);
static void rhod_mission(int i)
{
    const RhM *m = rhod_m(i); if (!m) return; const Bx *bx = (const Bx *)(m + 1);
    memset(&chd, 0, sizeof chd); chd.mode = 1; chd.nbox = m->nbox > MAXB ? MAXB : m->nbox; chd.nweap = nw; chd.nety = nety;
    chd.sx = m->sx; chd.sz = m->sz; chd.yaw = m->syaw; chd.half = 62 * 8; chd.sky0 = m->sky; chd.sky1 = m->sky; chd.ground = m->ground;
    chd.ex = m->ex; chd.ez = m->ez; chd.hp = rhod_hp0; chd.run = 64; chd.jump = 90; chd.grav = 240;
    { int k = 0; for (; k < 15 && m->code[k]; k++) chd.title[k] = m->code[k]; chd.title[k] = 0; }
    H = &chd; B = cbox; nb = chd.nbox; for (int k = 0; k < nb; k++) { cbox[k] = bx[k]; make_box(&cb[k], &cbox[k]); }
    box_uv_init();
    grid_build();
    W = W0; ET = ET0; sky0 = chd.sky0 | BIT(15); sky1 = chd.sky1 | BIT(15); groundc = chd.ground | BIT(15); RUN = 6.4f; JUMP = 9.0f; GRAV = 24.0f;
}
static void rhod_next(void)
{
    while (rhod_obj < rhod_nobj) {
        const RhO *o = rhod_o(rhod_obj); if (!o || o->kind != 3) break;
        int left = 0; for (int i = 0; i < nen; i++) if (en[i].alive && rhod_tag[i]) left++;
        if (left) break;
        rhod_obj++; sfx_blip(1500, 0);
    }
}
static void rhod_blast(float x, float z, float rad, int dmg)
{
    rhod_bx = x; rhod_bz = z; rhod_br = rad; rhod_boom_t = 30; rhod_flash = 8;
    for (int i = 0; i < nen; i++) { En *n = &en[i]; if (!n->alive) continue; float dx = n->x - x, dz = n->z - z, d = sqrtf(dx * dx + dz * dz);
        if (d <= rad) { int dd = d > rad * 0.5f ? dmg / 2 : dmg; hurt_enemy(i, dd > 0 ? dd : 1); }
        else if (d <= rad * 2.2f) n->st = 2; }
    sfx_shot(1);
}
static void rhod_win_now(void)
{
    if (state != ST_PLAY) return;
    state = ST_WIN; rhod_obj = rhod_nobj; say("MISSION COMPLETE"); mus_win_sting(); sfx_chime(); rhod_end_t = 0;
    int nx = rhod_cur + 2; if (nx > rhod_n) nx = rhod_n; if (nx > rhod_unlocked) rhod_unlocked = nx;
    if (rhod_cur < 10) rhod_done[rhod_cur] = 1;
    int secs = rhod_time / 60, bonus = 300; if (secs < 150) bonus += (150 - secs) * 4; if (rhod_shots > 0) bonus += (rhod_hits * 200 / rhod_shots) * 2; bonus += rhod_strikes * 100;
    int ghost = rhod_stealth && rhod_contact == 0; rhod_ghost = ghost; if (ghost) bonus += 500;
    rhod_bonus = bonus; score += bonus;
    if (rhod_diff == 2) score += score / 4; else if (rhod_diff == 0) score -= score / 5;   // difficulty score factor
    {     int acc = rhod_shots ? rhod_hits * 100 / rhod_shots : 0, par = rhod_nobj * 50 + 40, good = (secs <= par) + (acc >= 50) + ghost;
      int medal = good >= 2 ? 3 : good == 1 ? 2 : 1; rhod_run_medal = medal;
      if (rhod_cur >= 0 && rhod_cur < 15) { rhod_newbest = score > rhod_best[rhod_cur]; if (rhod_newbest) rhod_best[rhod_cur] = score > 65535 ? 65535 : (u16)score; if (medal > rhod_medal[rhod_cur]) rhod_medal[rhod_cur] = (u8)medal; }
      rhod_prof_save(); }
}
static int rhod_script_trig(int trig)
{
    int n = 0;
    for (int i = 0; i < 12; i++) {
        if (rhod_sf[i]) continue; const RhS *s = rhod_s(i); if (!s || s->trig != trig) continue;
        if (trig == 2) { float dx = s->x - px, dz = s->z - pz; if (dx * dx + dz * dz > (float)s->r * s->r) continue; }
        if (trig == 5 && rhod_time < (int)s->x * 60) continue; if (trig == 6 && rhod_kills < (int)s->x) continue;
        rhod_sf[i] = 1; if (rhod_qt - rhod_qh < 16) { rhod_q[rhod_qt & 15] = i; rhod_qt++; n++; }
    }
    return n;
}
static void rhod_radio_pump(void)
{
    if (rhod_rt > 0) rhod_rt--;
    while (rhod_rt == 0 && rhod_qh < rhod_qt) {
        int i = rhod_q[rhod_qh & 15]; rhod_qh++; const RhS *s = rhod_s(i); if (!s) continue;
        int k = 0; for (; k < 39 && s->text[k]; k++) rhod_rtext[k] = s->text[k]; rhod_rtext[k] = 0;
        rhod_rwho = s->who & 3; rhod_rt = s->dur ? s->dur : 150; sfx_radio();
        if (s->act == 1) rhod_blast((float)s->x, (float)s->z, s->r ? (float)s->r : 8.0f, 40);
        else if (s->act == 2) rhod_ext = 1;
        else if (s->act == 3) { for (int k = 0; k < nen; k++) if (en[k].alive) { en[k].st = 2; en[k].share = 1; } rhod_contact = 1; }
        else if (s->act == 4) rhod_blast((float)s->x, (float)s->z, s->r ? (float)s->r : 12.0f, 55);
        else if (s->act == 5) { hp = maxhp; for (int w = 0; w < nw; w++) res[w] += W[w].mag; say("RESUPPLIED"); sfx_chime(); }
        if (s->cam > 0) { rhod_cut_dur = s->dur ? s->dur : 150; rhod_cut_t = rhod_cut_dur; rhod_cut_cam = s->cam; rhod_cut_x = (float)s->x; rhod_cut_z = (float)s->z; }
        break;
    }
    if (rhod_ext && rhod_cut_t == 0 && rhod_rt == 0 && rhod_qh >= rhod_qt) { rhod_ext = 0; rhod_win_now(); }
}
static void rhod_call_strike(void)
{
    if (mode != M_RHOD || state != ST_PLAY || rhod_strikes <= 0 || rhod_air_t > 0) return;
    const RhO *o = rhod_o(rhod_obj); float tx = px + sinf(yaw) * 10.0f, tz = pz - cosf(yaw) * 10.0f;
    if (o) { tx = o->x / 8.0f; tz = o->z / 8.0f; }
    rhod_airx = tx; rhod_airz = tz; rhod_air_t = 75; rhod_strikes--; say("K-CAR INBOUND"); sfx_blip(1500, 1);
}
static void rhod_free_spot(float *fx, float *fz, float fy)
{
    if (!blocked(*fx, *fz, fy, 1.7f, 0.45f)) return;
    for (int r = 1; r <= 3; r++) for (int k = 0; k < 8; k++) { float a = k * 0.785398f, nx = *fx + cosf(a) * 0.8f * r, nz = *fz + sinf(a) * 0.8f * r; if (!blocked(nx, nz, fy, 1.7f, 0.45f)) { *fx = nx; *fz = nz; return; } }
    *fx = *fz = 0;
}
static void rhod_cp_save(void)
{
    if (mode != M_RHOD || state != ST_PLAY) return;
    rcp.ok = 1; rcp.cur = rhod_cur; rcp.obj = rhod_obj; rcp.hp = hp; rcp.wsel = wsel; rcp.time = rhod_time; rcp.shots = rhod_shots; rcp.hits = rhod_hits; rcp.kills = rhod_kills; rcp.strikes = rhod_strikes; rcp.contact = rhod_contact; rcp.ghost = rhod_ghost; rcp.objnew = rhod_objnew; rcp.tut = rhod_tut; rcp.npk = npk; rcp.nen = nen;
    rcp.px = px; rcp.pz = pz; rcp.py = py; rcp.yaw = yaw; rcp.pit = pit;
    for (int w = 0; w < 4; w++) { rcp.mag[w] = mag[w]; rcp.res[w] = res[w]; }
    memcpy(rcp.sf, rhod_sf, sizeof rhod_sf); memcpy(rcp.en, en, sizeof(En) * nen); memcpy(rcp.tag, rhod_tag, sizeof rhod_tag); memcpy(rcp.pk, pk, sizeof(Pk) * npk);
}
static void rhod_cp_restore(void)
{
    if (!rcp.ok || rcp.cur != rhod_cur) return;
    rhod_obj = rcp.obj; hp = rcp.hp; wsel = rcp.wsel; rhod_time = rcp.time; rhod_shots = rcp.shots; rhod_hits = rcp.hits; rhod_kills = rcp.kills; rhod_strikes = rcp.strikes; rhod_contact = rcp.contact; rhod_ghost = rcp.ghost; rhod_objnew = rcp.objnew; rhod_tut = rcp.tut; npk = rcp.npk; nen = rcp.nen;
    px = rcp.px; pz = rcp.pz; py = rcp.py; yaw = rcp.yaw; pit = rcp.pit;
    for (int w = 0; w < 4; w++) { mag[w] = rcp.mag[w]; res[w] = rcp.res[w]; }
    memcpy(rhod_sf, rcp.sf, sizeof rhod_sf); memcpy(en, rcp.en, sizeof(En) * nen); memcpy(rhod_tag, rcp.tag, sizeof rhod_tag); memcpy(pk, rcp.pk, sizeof(Pk) * npk);
    rhod_hold = 0; cdw = 0; reload = 0; rhod_reload_t = 0; rhod_ads = 0; rhod_melee = 0; rhod_raise = 0; rhod_cut_t = rhod_cut_dur = rhod_cut_cam = 0; rhod_ext = 0; rhod_qh = rhod_qt = 0; rhod_rt = 0; rhod_rtext[0] = 0; rhod_boom_t = 0; rhod_flash = 0; rhod_air_t = 0; rhod_pause = 0; rhod_remap = 0; rhod_hurt_t = 0; rhod_shake = 0; rhod_kick = 0;
    for (int g = 0; g < 4; g++) rhod_gr_live[g] = 0; for (int g = 0; g < 10; g++) rhod_tr[g].t = 0; for (int g = 0; g < 8; g++) rhod_hitk[g] = 0;
    inv_reset(); inv.open = 0; veh_in = 0; tp = 0; vy = 0; onground = 1; pvx = pvz = 0; lookvx = lookvy = 0; rhod_turnv = 0; rhod_obj_prev = rhod_obj;
    rhod_crouch = 0; rhod_crouch_amt = 0; state = ST_PLAY; rhod_cp_t = 60; say("CHECKPOINT LOADED"); sfx_blip(1100, 0);
    for (int s = 0; s < rhod_nsq; s++) { rsq[s].x = px + (s ? 1.7f : -1.7f); rsq[s].z = pz + 1.6f; rsq[s].y = floor_at(rsq[s].x, rsq[s].z, 30, 0.4f); rsq[s].yaw = yaw; rsq[s].tgt = -1; }
}
static void rhod_squad_step(void)
{
    if (mode != M_RHOD || state != ST_PLAY || rhod_nsq <= 0 || rhod_pause || rhod_cut_t > 0) return;
    for (int s = 0; s < rhod_nsq; s++) {
        RhSq *q = &rsq[s]; if (q->cd > 0) q->cd--; if (q->burst > 0) q->burst--;
        int tgt = -1; float bd = 18.0f * 18.0f;
        if (!rhod_stealth || rhod_contact) for (int i = 0; i < nen; i++) { En *n = &en[i]; if (!n->alive) continue; float dx = n->x - q->x, dz = n->z - q->z, d2 = dx * dx + dz * dz; if (d2 < bd && has_los(q->x, q->y + 1.4f, q->z, n->x, n->y + 1.1f, n->z)) { bd = d2; tgt = i; } }
        q->tgt = tgt;
        float fx = px - sinf(yaw) * 2.2f + cosf(yaw) * (s ? 1.9f : -1.9f), fz = pz + cosf(yaw) * 2.2f + sinf(yaw) * (s ? 1.9f : -1.9f);
        rhod_free_spot(&fx, &fz, py);
        float mdx = fx - q->x, mdz = fz - q->z, md = sqrtf(mdx * mdx + mdz * mdz), pdx = px - q->x, pdz = pz - q->z, pd = sqrtf(pdx * pdx + pdz * pdz);
        if (pd > 26.0f) { q->x = fx; q->z = fz; q->y = floor_at(q->x, q->z, 30, 0.4f); }
        else if (md > 0.55f) { float sp2 = (pd > 7.0f ? 4.6f : 3.1f) / 60.0f, ux = mdx / md, uz = mdz / md, nx = q->x + ux * sp2, nz = q->z + uz * sp2;
            if (!blocked(nx, q->z, q->y, 1.7f, 0.35f)) q->x = nx; if (!blocked(q->x, nz, q->y, 1.7f, 0.35f)) q->z = nz; q->anim += 0.25f; }
        q->y += (floor_at(q->x, q->z, q->y + 1.0f, 0.5f) - q->y) * 0.3f;
        if (tgt >= 0) { q->yaw = atan2f(en[tgt].x - q->x, -(en[tgt].z - q->z)); q->aim += (1.0f - q->aim) * 0.2f;
            if (q->cd <= 0 && q->burst <= 0) { q->burst = 4; q->cd = 52 + (int)(rnd() % 40); }
            if (q->burst > 0 && ((frames + s * 2) & 3) == 0) { hurt_enemy(tgt, 7 + (int)(rnd() % 5)); if ((frames + s) & 1) sfx_shot(0); } }
        else { if (md > 0.55f) q->yaw = atan2f(mdx, -mdz); q->aim += (0.0f - q->aim) * 0.2f; }
    }
}
static void rhod_setup(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_cur = i; rhod_obj = 0; rhod_hold = 0; rhod_time = 0; rhod_shots = rhod_hits = rhod_kills = 0; rhod_bonus = 0; rhod_remap = 0;
    rhod_strikes = m->airstrikes; rhod_stealth = (m->flags & 1) != 0; rhod_air_t = 0; rhod_flash = 0; rhod_boom_t = 0; rhod_pause = 0; rhod_pause_sel = 0; rhod_ads = 0; rhod_melee = 0; rhod_recoil = 0; rhod_raise = 0; rhod_banner = 90; rhod_reload_t = 0; rhod_killm = 0; rhod_spread = 0; rhod_sprint = 240; rhod_sprt = 0; rhod_tapup = 0; rhod_dmg_t = 9999; rhod_invuln = 0; rhod_rld_stage = 0;
    rhod_objnew = 0; rhod_tut = i == 0 ? 0 : 2; rhod_tutf = 0; rhod_crouch = 0; rhod_crouch_amt = 0; rhod_ghost = 0; rhod_cp_t = 0; rcp.ok = 0;
    rhod_art_idx = (u8)m->pad[0] < rArtN ? (int)(u8)m->pad[0] : 0; rhod_art_tex(rhod_art_idx);
    rhod_mission(i);
    px = m->sx / 8.0f; pz = m->sz / 8.0f; yaw = m->syaw * 0.0174533f; pit = 0; py = floor_at(px, pz, 50, 0.4f); vy = 0; onground = 1; bob = 0; tp = 0; spd = 0; jt = lj = jchain = 0; pvx = pvz = 0; rhod_turnv = 0; lookvx = lookvy = 0;
    maxhp = H->hp; hp = maxhp; sh = 0; maxsh = 0; hurtf = msgt = hitm = rhod_killm = cdw = reload = 0;
    rhod_nobj = m->nobj > 12 ? 12 : m->nobj;
    memset(rhod_sf, 0, sizeof rhod_sf); rhod_qh = rhod_qt = 0; rhod_rt = 0; rhod_rwho = 0; rhod_cut_t = rhod_cut_dur = rhod_cut_cam = 0; rhod_ext = rhod_contact = 0; rhod_rtext[0] = 0;
    rhod_w0 = m->wp0 < nw ? m->wp0 : 0; rhod_w1 = m->wp1 < nw ? m->wp1 : rhod_w0; wsel = rhod_w0; rhod_banner_set();
    for (int w = 0; w < 4; w++) { mag[w] = w < nw ? W[w].mag : 0; res[w] = w < nw ? W[w].reserve : 0; }
    nen = npk = kills = score = 0; memset(rhod_tag, 0, sizeof rhod_tag); veh_n = 0; veh_in = 0; veh_eye = 0; veh_spd = 0; veh_near = -1; rail_n = 0;
    const Ent *es = (const Ent *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx)); int ne = m->nent > MAXE ? MAXE : m->nent;
    const RhA *as = (const RhA *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent) + (unsigned)m->nobj * sizeof(RhO) + (unsigned)m->pad[1] * sizeof(RhS)); int na = m->pad[2], ai = 0;
    for (int k = 0; k < ne; k++) {
        const Ent *e = &es[k];
        if (e->type <= 3 && nen < MAXE) {
            En *n = &en[nen]; memset(n, 0, sizeof *n);
            n->x = e->x / 8.0f; n->z = e->z / 8.0f; n->y = floor_at(n->x, n->z, e->y / 8.0f + 1, 0.4f);
            n->type = e->type < nety ? e->type : 0; n->hp = ET[n->type].hp * rhod_enemyPct / 100; if (n->hp < 1) n->hp = 1; n->alive = 1; n->yaw = frand() * 6.28f; n->cd = 30 + rnd() % 60; n->st = (e->flags & 1) ? 1 : 0;
            n->hx = n->x; n->hz = n->z;
            if (ai < na) { const RhA *a = &as[ai]; n->p1x = a->p1x; n->p1z = a->p1z; n->p2x = a->p2x; n->p2z = a->p2z; n->cx = a->cx; n->cz = a->cz; n->role = a->role; n->squad = a->squad;
                if (n->p1x != 0 || n->p1z != 0) rhod_free_spot(&n->p1x, &n->p1z, n->y); if (n->p2x != 0 || n->p2z != 0) rhod_free_spot(&n->p2x, &n->p2z, n->y);
                if (n->cx != 0 || n->cz != 0) rhod_free_spot(&n->cx, &n->cz, n->y); }
            ai++;
            rhod_tag[nen] = 0;
            nen++;
        } else if (e->type >= 12 && e->type <= 15 && rail_n < MAXR) {        // static rail piece or train: heading in flags, y = base height
            int ri = rail_n++; rl_t[ri] = (u8)(e->type - 12); rl_x[ri] = e->x / 8.0f; rl_z[ri] = e->z / 8.0f; rl_yaw[ri] = (e->flags & 255) * 0.0245437f; rl_y[ri] = e->y / 8.0f;
        } else if (e->type >= 8 && e->type <= 11 && veh_n < MAXV) {          // parked vehicle or horse: heading in flags
            int vi = veh_n++; vh_t[vi] = (u8)(e->type - 8); vh_x[vi] = e->x / 8.0f; vh_z[vi] = e->z / 8.0f; vh_yaw[vi] = (e->flags & 255) * 0.0245437f;
            if (vh_t[vi] == 2) vh_y[vi] = 0.14f; else { float fx = vh_x[vi], fz = vh_z[vi]; if (blocked(fx, fz, 0.1f, 1.4f, 1.0f)) rhod_free_spot(&fx, &fz, 0.1f); vh_x[vi] = fx; vh_z[vi] = fz; vh_y[vi] = floor_at(fx, fz, 0.25f, 0.8f); }
        } else if ((e->type == 5 || e->type == 6) && npk < MAXE) { Pk *k2 = &pk[npk++]; k2->x = e->x / 8.0f; k2->y = e->y / 8.0f; k2->z = e->z / 8.0f; k2->type = e->type; k2->taken = 0; }
    }
    { int hasCmd = 0, hasLead = 0; for (int k = 0; k < nen; k++) { if (en[k].type == 3) hasCmd = 1; if (en[k].role == 1) hasLead = 1; }
      for (int oi = 0; oi < rhod_nobj; oi++) { const RhO *o = rhod_o(oi); if (o->kind != 3) continue; int fl = o->flags;
        for (int k = 0; k < nen; k++) { En *n = &en[k]; float ox = o->x / 8.0f - n->x, oz = o->z / 8.0f - n->z, rr = o->radius / 8.0f; int inr = ox * ox + oz * oz <= rr * rr, tg = 0;
          if (fl == 3) tg = 1; else if (fl == 1) tg = hasCmd ? (n->type == 3) : inr; else if (fl == 2) tg = (hasCmd || hasLead) ? (n->type == 3 || n->role == 1) : inr; else tg = inr;
          if (tg) rhod_tag[k] = 1; } } }
    rhod_nsq = 0;
    { const float offs[2][2] = { { -1.7f, 1.5f }, { 1.7f, 1.7f } }; for (int s = 0; s < MAXSQ; s++) { float sx = px + offs[s][0], sz = pz + offs[s][1]; rhod_free_spot(&sx, &sz, floor_at(sx, sz, 30, 0.4f)); if (sx == 0 && sz == 0) { sx = px + offs[s][0]; sz = pz + offs[s][1]; }
        RhSq *q = &rsq[s]; memset(q, 0, sizeof *q); q->x = sx; q->z = sz; q->y = floor_at(sx, sz, 30, 0.4f); q->yaw = yaw; q->tgt = -1; rhod_nsq++; } }
    inv_reset(); inv.open = 0; rhod_run_medal = 0; rhod_newbest = 0; rhod_gr_cd = 480; rhod_shake = 0; rhod_kick = 0; rhod_qte_t = 0; rhod_qte_stage = 0; rhod_qte_next = 0;
    for (int g = 0; g < 4; g++) { rhod_gr_live[g] = 0; rhod_gr[g].x = rhod_gr[g].y = rhod_gr[g].z = rhod_gr[g].t = 0; }
    rhod_hurt_t = 0; for (int g = 0; g < 10; g++) rhod_tr[g].t = 0;
    memset(rhod_hitk, 0, 8); trk_cur = -1; sc_cur = -1; dl_cur = -99;
}
static void rhod_start(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_setup(i); state = ST_PLAY; rhod_raise = 0; rhod_next(); say(m->code); rhod_obj_prev = rhod_obj; rhod_script_trig(0); rhod_cp_save();
}
static void rhod_title_load(void)
{
    if (!RM) return;
    if (rhod_sel < 0) rhod_sel = 0; if (rhod_sel >= rhod_n) rhod_sel = rhod_n - 1;
    if (state != ST_TITLE) rhod_fadein = 14;
    rhod_cur = rhod_sel;   // live title backdrop: the selected mission's own world, camera orbiting its first objective
    rhod_mission(rhod_sel); nen = npk = 0; rhod_obj = 0; rhod_hold = 0; rhod_boom_t = 0; rhod_flash = 0; rhod_air_t = 0;
    px = chd.sx / 8.0f; pz = chd.sz / 8.0f; yaw = chd.yaw * 0.0174533f; pit = -0.02f; py = floor_at(px, pz, 50, 0.4f); vy = 0; onground = 1; tp = 0; rhod_title_t = 0; veh_n = 0; veh_in = 0; veh_eye = 0; rail_n = 0; state = ST_TITLE;
    rhod_art_idx = 0; rhod_art_tex(0);
    { const RhM *m = rhod_m(rhod_sel); const RhO *o = (m && m->nobj) ? (const RhO *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent)) : 0;
      rhod_tcx = o ? o->x / 8.0f : 0.0f; rhod_tcz = o ? o->z / 8.0f : 0.0f;
      if (rhod_tcx > 44.0f) rhod_tcx = 44.0f; if (rhod_tcx < -44.0f) rhod_tcx = -44.0f; if (rhod_tcz > 44.0f) rhod_tcz = 44.0f; if (rhod_tcz < -44.0f) rhod_tcz = -44.0f;
      rhod_tgy = floor_at(rhod_tcx, rhod_tcz, 40.0f, 0.5f); }
}
// C.O.R.E.-style loading/briefing card: the mission's pre-rendered art on the top screen and its map on the HUD screen
static void rhod_load_start(void) { rhod_load_t = 80; state = ST_LOAD; }
static void rhod_begin_load(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_load_i = i; rhod_cm_t = 0; rhod_cm_panel = 0; rhod_pause = 0; rhod_cur = i;   // comic briefing and archive are off for now: go straight to the loading card
    rhod_art_idx = (u8)m->pad[0] < rArtN ? (int)(u8)m->pad[0] : 0; rhod_art_tex(rhod_art_idx);
    rhod_load_start(); snd_sample_ch(7, rau_jingle, RAU_JINGLE_N, 0, 11025, 74, 64, 0); snd_sample_ch(3, rau_static, RAU_STATIC_N, 0, 11025, 44, 64, 0);
}
// Comic-panel story briefing (Call of Duty style): three captioned panels cropped from the mission's own art, before the loading card
static const char *rhod_panel_label[3] = { "THE GROUND", "THE ORDER", "THE JOB" };
static void rhod_cap(const RhM *m, int k, char *out, int cap)
{
    out[0] = 0; if (!m) return;
    if (k == 0) { snprintf(out, cap, "%s - %s", m->place, m->date); return; }
    int want = k == 1 ? 0 : 2, got = 0;
    for (int i = 0; i < 24 && i < m->pad[1]; i++) { const RhS *s = rhod_sm(m, i); if (s && s->trig == want && s->text[0]) { snprintf(out, cap, "%s", s->text); got = 1; break; } }
    if (!got) snprintf(out, cap, "%s", k == 1 ? m->brief : m->name);
}
// Cutscene captions for the elapsed frame of the intro: top bar (place/date or operation name) and narration line
enum { RI_S1 = 0, RI_S2 = 140, RI_S3 = 330, RI_S4 = 480, RI_S5 = 540, RI_END = 600 };   // intro shot cuts (frames)
static void rhod_intro_text(int ie, const RhM *m, char *top, int tc, char *bot, int bc)
{
    top[0] = 0; bot[0] = 0; if (!m) return;
    if (ie < RI_S2) { snprintf(top, tc, "%s  -  %s", m->place, m->date); snprintf(bot, bc, "%s", "K-CAR GUNSHIPS INBOUND // GUNS ON THE CAMP"); }
    else if (ie < RI_S3) { snprintf(top, tc, "%s // %s", m->code, m->name); snprintf(bot, bc, "%s", "C SQUADRON RIDES ON THE CAMP. GUNS AND GRENADES."); }
    else if (ie < RI_S4) { snprintf(top, tc, "%s // %s", m->code, m->name); snprintf(bot, bc, "%s", "SENTRIES DOWN. THE GATE IS OPEN."); }
    else if (ie < RI_S5) { snprintf(top, tc, "%s // %s", m->code, m->name); snprintf(bot, bc, "%s", "FUEL DUMP HIT. THE CAMP IS BURNING."); }
    else { snprintf(top, tc, "%s // %s", m->code, m->name); snprintf(bot, bc, "%s", "MOVE OUT."); }
}
static void rhod_comic_step(void)
{
    u32 kd = rhod_kdown;
    rhod_cm_t++;
    int adv = (kd & (KEY_A | KEY_B | KEY_START | KEY_TOUCH)) != 0;
    if (rhod_cm_t >= 90) adv = 1;
    if (!adv) return;
    rhod_cm_t = 0; sfx_blip(1000, 0);
    if (++rhod_cm_panel >= 3) rhod_load_start();
}
// Historical archive: one mission's note at a time, unlocked missions only; shows the mission picture behind it
static void rhod_arch_art(void)
{
    const RhM *m = rhod_m(rhod_arch_i); int ai = (m && rhod_arch_i < rhod_unlocked && (u8)m->pad[0] < rArtN) ? (int)(u8)m->pad[0] : 0;
    rhod_art_idx = ai; rhod_art_tex(ai);
}
static int rhod_arch_back;
static void rhod_arch_open(int i)
{
    rhod_arch_i = i < 0 ? 0 : i >= rhod_n ? rhod_n - 1 : i; state = ST_ARCH; rhod_arch_art(); sfx_blip(1000, 0);
}
static void rhod_arch_leave(void) { sfx_blip(700, 0); if (rhod_arch_back) { rhod_arch_back = 0; rhod_begin_load(rhod_arch_i); } else rhod_title_load(); }
static void rhod_arch_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t);
    if (kd & (KEY_B | KEY_START)) { rhod_arch_leave(); return; }
    int d = 0;
    if (kd & KEY_LEFT) d = -1; if (kd & KEY_RIGHT) d = 1;
    if (kd & KEY_TOUCH) { if (t.px < 64 && t.py >= 40 && t.py < 150) d = -1; else if (t.px >= 192 && t.py >= 40 && t.py < 150) d = 1; else if (t.py >= 174) { rhod_arch_leave(); return; } }
    if (d && rhod_n) { rhod_arch_i = (rhod_arch_i + d + rhod_n) % rhod_n; sfx_blip(700, 0); rhod_arch_art(); }
    if (state == ST_ARCH) yaw += 0.0035f;
}
static void rhod_prof_save(void)
{
    if (!saveOk || !profPath[0]) return;
    u8 pb[56]; memset(pb, 0, sizeof pb); pb[0] = 'R'; pb[1] = 'P'; pb[2] = 'F'; pb[3] = '1'; pb[4] = (u8)(rhod_diff & 3); pb[5] = (u8)(rhod_unlocked > 15 ? 15 : rhod_unlocked);
    for (int i = 0; i < 15; i++) { pb[8 + i * 3] = rhod_best[i] & 255; pb[9 + i * 3] = rhod_best[i] >> 8; pb[10 + i * 3] = rhod_medal[i] & 3; }
    FILE *f = fopen(profPath, "wb"); if (!f) return; fwrite(pb, 1, 53, f); fclose(f);
}
static void rhod_prof_load(void)
{
    if (!profPath[0]) return; FILE *f = fopen(profPath, "rb"); if (!f) return;
    u8 pb[56]; int got = (int)fread(pb, 1, sizeof pb, f); fclose(f);
    if (got < 53 || pb[0] != 'R' || pb[1] != 'P' || pb[2] != 'F' || pb[3] != '1') return;
    if (pb[4] <= 2) rhod_diff = pb[4];
    int un = pb[5]; if (un >= 1 && un <= rhod_n) rhod_unlocked = un;
    for (int i = 0; i < 15; i++) { rhod_best[i] = (u16)(pb[8 + i * 3] | (pb[9 + i * 3] << 8)); rhod_medal[i] = pb[10 + i * 3] <= 3 ? pb[10 + i * 3] : 0; }
}
static void rhod_load_step(void)
{
    u32 kd = rhod_kdown, kh = keysHeld(); touchPosition t; touchRead(&t);
    static int arc_latch;
    if (rhod_load_t > 0) rhod_load_t--;
    int zone = (kh & KEY_TOUCH) && t.px >= 88 && t.px <= 172 && t.py >= 166, arc = 0;
    if (zone || (kd & KEY_X)) { if (!arc_latch) arc = 1; arc_latch = 1; } else arc_latch = 0;   // latch on the held key so it opens once
    if (arc) { rhod_arch_back = 1; rhod_arch_open(rhod_load_i); return; }
    int skip = rhod_load_t < 70 && ((kd & (KEY_A | KEY_START)) || (!zone && (kd & KEY_TOUCH)));
    if (rhod_load_t <= 0 || skip) { sfx_blip(1400, 0); rhod_intro_begin(rhod_load_i); }
}
// Action intro: an air-cavalry assault on the mission's own camp, drawn over the real map (ST_INTRO only).
// Visual only: the guard bursts, hit flashes and falls are set in rhod_intro_step and fully restored when play starts.
typedef struct { s16 t; float x, z, r; } RhFxB;      // frame, world x/z, fireball radius (m)
#define RHOD_FXBN 24
static RhFxB rfx_fb[RHOD_FXBN]; static int rfx_nfb;
typedef struct { float x0, z0, x1, z1, tx, tz; int ph; } RhFg;      // friendly trooper: start/end spot, aim point, burst phase
static RhFg rfx_fg4[4];
static float rfx_sx, rfx_sz, rfx_gx, rfx_gz, rfx_fx, rfx_fz, rfx_rx, rfx_rz, rfx_gd;   // spawn, gate anchor, forward/right axes, gate distance
static float rfx_cx, rfx_cz;                                                          // centre of the camp guards
static float rfx_px(float side, float fwd) { return rfx_sx + rfx_rx * side + rfx_fx * fwd; }
static float rfx_pz(float side, float fwd) { return rfx_sz + rfx_rz * side + rfx_fz * fwd; }
static void rhod_fx_near(float tx, float tz, int *idx, int n)      // n nearest live enemies to a world point, nearest first
{
    float best[8]; for (int k = 0; k < n; k++) { idx[k] = -1; best[k] = 1e9f; }
    for (int i = 0; i < nen; i++) { float dx = en[i].x - tx, dz = en[i].z - tz, d2 = dx * dx + dz * dz;
        for (int k = 0; k < n; k++) if (d2 < best[k]) { for (int j = n - 1; j > k; j--) { best[j] = best[j - 1]; idx[j] = idx[j - 1]; } best[k] = d2; idx[k] = i; break; } }
}
static void rfx_add(float t, float x, float z, float r) { if (rfx_nfb < RHOD_FXBN) { rfx_fb[rfx_nfb].t = (s16)t; rfx_fb[rfx_nfb].x = x; rfx_fb[rfx_nfb].z = z; rfx_fb[rfx_nfb].r = r; rfx_nfb++; } }
// The four K-car Alouette III gunships: lead and wingman in the first shot, the strafing pass in the gate fight, the climb over the burning camp.
static void rfx_heli_pos(int id, float ie, float *x, float *y, float *z, float *yaw)
{
    float s0, f0, a0, s1, f1, a1, t0, t1;
    if (id == 0) { s0 = -4.0f; f0 = rfx_gd - 38.0f; a0 = 9.6f; s1 = 2.0f; f1 = rfx_gd - 2.0f; a1 = 6.0f; t0 = 0; t1 = 136; }
    else if (id == 1) { s0 = -22.0f; f0 = rfx_gd - 44.0f; a0 = 11.2f; s1 = -17.0f; f1 = rfx_gd - 16.0f; a1 = 8.2f; t0 = 6; t1 = 150; }
    else if (id == 2) { s0 = -24.0f; f0 = rfx_gd - 10.0f; a0 = 8.6f; s1 = 18.0f; f1 = rfx_gd + 4.0f; a1 = 6.2f; t0 = 326; t1 = 486; }
    else { s0 = -12.0f; f0 = rfx_gd - 8.0f; a0 = 6.8f; s1 = 8.0f; f1 = rfx_gd - 12.0f; a1 = 8.4f; t0 = 472; t1 = 606; }
    float u = (ie - t0) / (t1 - t0); if (u < -0.15f) u = -0.15f; if (u > 1.15f) u = 1.15f;
    float x0 = rfx_px(s0, f0), z0 = rfx_pz(s0, f0), x1 = rfx_px(s1, f1), z1 = rfx_pz(s1, f1);
    *x = x0 + (x1 - x0) * u; *z = z0 + (z1 - z0) * u; *y = a0 + (a1 - a0) * u;
    *yaw = atan2f(x1 - x0, -(z1 - z0));
}
static int rfx_heli_on(int id, float ie)
{
    if (id == 0) return ie <= 140.0f; if (id == 1) return ie >= 4.0f && ie <= 152.0f;
    if (id == 2) return ie >= 326.0f && ie <= 486.0f; return ie >= 472.0f && ie <= 604.0f;
}
// Mounted SAS troopers: four ride in on the flank in shot 2, two more charge past in the finale.
static void rfx_rider_pos(int group, int i, float ie, float *x, float *z, float *yaw)
{
    float t0 = group ? (float)RI_S4 : (float)RI_S2, t1 = group ? (float)(RI_END + 14) : (float)(RI_S3 + 8);
    float u = (ie - t0) / (t1 - t0), ui = u * 1.20f - i * 0.05f; if (ui < -0.15f) ui = -0.15f; if (ui > 1.15f) ui = 1.15f;
    float side, fwd, dside, dfwd;
    if (!group) { side = -7.0f + i * 1.35f + ui * 2.2f; fwd = rfx_gd - 21.0f + (i & 1) * 0.8f + ui * 15.0f; dside = 2.2f; dfwd = 15.0f; }
    else { side = -11.0f + i * 2.4f + ui * 15.0f; fwd = rfx_gd - 24.0f + (i & 1) * 1.2f + ui * 13.0f; dside = 15.0f; dfwd = 13.0f; }
    *x = rfx_px(side, fwd); *z = rfx_pz(side, fwd);
    *yaw = atan2f(rfx_rx * dside + rfx_fx * dfwd, -(rfx_rz * dside + rfx_fz * dfwd));
}
// The intro action is built from this mission's own ground: spawn, first objective and enemy positions.
static void rfx_anchors(float sx, float sz)
{
    rfx_sx = sx; rfx_sz = sz; rfx_nfb = 0;
    const RhO *o0 = rhod_o(0); float ax = (o0 && (o0->x || o0->z)) ? o0->x / 8.0f : sx, az = (o0 && (o0->x || o0->z)) ? o0->z / 8.0f : sz - 14.0f;
    float cx = 0, cz = 0; int nc = 0; for (int i = 0; i < nen; i++) { cx += en[i].x; cz += en[i].z; nc++; } if (nc) { cx /= nc; cz /= nc; } else { cx = ax; cz = az - 4.0f; }
    float dx = ax - sx, dz = az - sz, dl = sqrtf(dx * dx + dz * dz); if (dl < 1.0f) { dx = 0; dz = -1; dl = 1; }
    rfx_fx = dx / dl; rfx_fz = dz / dl; rfx_rx = -rfx_fz; rfx_rz = rfx_fx;
    rfx_gx = ax; rfx_gz = az; rfx_gd = dl; rfx_cx = cx; rfx_cz = cz;
    int s[2]; rhod_fx_near(rfx_gx, rfx_gz, s, 2);
    // shot 1: rocket and door-gun hits walk across the camp as the gunships run in
    rfx_add(40, cx, cz, 3.2f);
    if (nen) { int j = s[0] >= 0 ? s[0] : 0; rfx_add(48, en[j].x, en[j].z, 2.8f); }
    rfx_add(58, rfx_gx + rfx_rx * 2.2f, rfx_gz + rfx_rz * 2.2f, 3.0f);
    rfx_add(68, cx + rfx_rx * 3.0f, cz + rfx_rz * 3.0f, 3.3f);
    // shot 2: blasts ripple through the camp while the horsemen ride in
    rfx_add(158, rfx_gx, rfx_gz, 3.0f);
    if (nen) { int j = s[1] >= 0 ? s[1] : 0; rfx_add(196, en[j].x, en[j].z, 2.8f); }
    rfx_add(234, cx + rfx_rx * 5.0f, cz + rfx_rz * 5.0f, 3.4f);
    rfx_add(270, nen > 2 ? en[nen / 2].x : cx, nen > 2 ? en[nen / 2].z : cz, 2.9f);
    rfx_add(300, rfx_gx, rfx_gz + 1.0f, 3.1f);
    // shot 3: gate fight blasts
    rfx_add(348, rfx_gx, rfx_gz, 2.9f);
    if (nen) { int j = s[0] >= 0 ? s[0] : 0; rfx_add(384, en[j].x, en[j].z, 2.9f); }
    rfx_add(420, cx, cz, 3.3f);
    rfx_add(456, rfx_gx, rfx_gz, 3.0f);
    // shot 4: the fuel dump and camp go up in one rolling series of fireballs
    rfx_add(486, rfx_gx, rfx_gz, 3.4f);
    rfx_add(494, cx, cz, 4.0f);
    rfx_add(502, cx - rfx_rx * 5.0f, cz - rfx_rz * 5.0f, 3.9f);
    rfx_add(516, cx + rfx_fx * 3.0f, cz + rfx_fz * 3.0f, 3.5f);
    rfx_add(530, cx + rfx_rx * 4.0f, cz + rfx_rz * 4.0f, 4.2f);
    for (int i = 0; i < 4; i++) { float side0 = -5.0f + i * 2.7f, side1 = -3.0f + i * 2.0f, fw0 = rfx_gd - 10.0f + (i & 1) * 1.2f, fw1 = rfx_gd - 5.5f + (i & 1) * 0.9f;
        rfx_fg4[i].x0 = rfx_px(side0, fw0); rfx_fg4[i].z0 = rfx_pz(side0, fw0); rfx_fg4[i].x1 = rfx_px(side1, fw1); rfx_fg4[i].z1 = rfx_pz(side1, fw1);
        int ti = s[i & 1]; if (ti < 0) ti = nen ? (i * nen) / 4 : 0; rfx_fg4[i].tx = nen ? en[ti].x : rfx_gx; rfx_fg4[i].tz = nen ? en[ti].z : rfx_gz; rfx_fg4[i].ph = i * 7; }
}
// Cinematic mission insert: the map is loaded and the action plays out on this mission's own ground, then the camera settles into the player's eyes
static void rhod_intro_begin(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_intro_i = i; rhod_intro_t = RI_END; rhod_intro_dur = RI_END; rhod_setup(i); state = ST_INTRO; rhod_cur = i; rfx_anchors(px, pz);
    rhod_art_idx = (u8)m->pad[0] < rArtN ? (int)(u8)m->pad[0] : 0;
    sfx_blip(1100, 0);
}
static void rhod_intro_step(void)
{
    u32 kd = rhod_kdown;
    if (rhod_intro_t > 0) rhod_intro_t--;
    int skip = rhod_intro_t < rhod_intro_dur - 12 && (kd & (KEY_A | KEY_B | KEY_START | KEY_TOUCH));
    int ie = rhod_intro_dur - rhod_intro_t; if (ie < 0) ie = 0;
    if (mode == M_RHOD) {                                        // action beats: guards fire back, the gate pair goes down on cue, blasts flash the screen and sound
        int g[4], s[2]; rhod_fx_near(rfx_gx, rfx_gz, g, 4); rhod_fx_near(rfx_gx, rfx_gz, s, 2);
        for (int i = 0; i < nen; i++) { en[i].burst = 0; en[i].aim = 0.0f; if (ie < RI_S3) { en[i].hurt = 0; en[i].dt = 0; en[i].alive = 1; } }
        if (ie >= RI_S2 && ie < RI_S3) { for (int k = 0; k < 4; k++) if (g[k] >= 0) { en[g[k]].burst = ((ie + k * 7) % 30) < 12 ? 1 : 0; en[g[k]].aim = en[g[k]].burst ? 1.0f : 0.0f; } }
        else if (ie >= RI_S3 && ie < RI_S3 + 70) { if (s[0] >= 0) { en[s[0]].burst = (ie % 20) < 9 ? 1 : 0; en[s[0]].aim = en[s[0]].burst ? 1.0f : 0.0f; } if (s[1] >= 0) { en[s[1]].burst = ((ie + 8) % 22) < 9 ? 1 : 0; en[s[1]].aim = en[s[1]].burst ? 1.0f : 0.0f; } }
        if (s[0] >= 0) { if (ie >= RI_S3 + 46 && ie < RI_S3 + 59) en[s[0]].hurt = 1; else if (ie >= RI_S3 + 59) { en[s[0]].alive = 0; en[s[0]].dt = 16; } }
        if (s[1] >= 0) { if (ie >= RI_S3 + 54 && ie < RI_S3 + 67) en[s[1]].hurt = 1; else if (ie >= RI_S3 + 67) { en[s[1]].alive = 0; en[s[1]].dt = 16; } }
        rhod_flash = 0;
        for (int b = 0; b < rfx_nfb; b++) { int d = ie - rfx_fb[b].t; if (d >= 0 && d < 4) rhod_flash = 6; if (d == 0) sfx_shot(1); }
        if (((ie >= RI_S1 && ie < RI_S1 + 124) || (ie >= RI_S2 + 8 && ie < RI_S3) || (ie >= RI_S3 + 8 && ie < RI_S4) || (ie >= RI_S4 && ie < RI_END)) && (ie % 7) == 0) sfx_shot(0);   // gunship, rifle and carbine fire
        if (ie >= RI_S2 && ie < RI_S3 && (ie % 14) == 5) sfx_eshot();                                     // enemy return fire
        if (ie >= RI_S3 && ie < RI_S3 + 70 && (ie % 11) == 3) sfx_eshot();
        if (ie >= RI_S3 + 44 && ie < RI_S3 + 72 && (ie % 3) == 0) sfx_shot(0);                            // the burst that cuts the sentries down
    }
    if (rhod_intro_t <= 0 || skip) {
        const RhM *m = rhod_m(rhod_intro_i);
        for (int i = 0; i < nen; i++) { en[i].alive = 1; en[i].hurt = 0; en[i].burst = 0; en[i].dt = 0; en[i].aim = 0.0f; }   // the intro fight is visual only: the real mission starts with every guard on his feet
        rhod_flash = 0; rhod_shake = 0;
        pit = 0; rhod_raise = 0;   // the cutscene camera ends looking down; the player starts at eye level with the rifle up
        state = ST_PLAY; rhod_next(); say(m ? m->code : ""); rhod_obj_prev = rhod_obj; rhod_script_trig(0); rhod_cp_save(); sfx_blip(1400, 0); rhod_fadein = 8;
    }
}
static void rhod_bind_default(void) { static const u8 dk[6] = { 0, 1, 2, 3, 4, 5 }; for (int i = 0; i < 6; i++) { rhod_kc[i] = dk[i]; rhod_kb[i] = rhod_btn_mask[dk[i]]; } rhod_turns = 1; }
static void rhod_bind_save(void)
{
    if (!saveOk || !remapPath[0]) return; FILE *f = fopen(remapPath, "wb"); if (!f) return; u8 b[8]; for (int i = 0; i < 6; i++) b[i] = rhod_kc[i]; b[6] = (u8)(rhod_turns & 1); b[7] = 0x52; fwrite(b, 1, 8, f); fclose(f);   // 0x52 marks the new default layout; older remap files are ignored
}
static void rhod_bind_load(void)
{
    if (!remapPath[0]) return; FILE *f = fopen(remapPath, "rb"); if (!f) return; u8 b[8];
    int got = (int)fread(b, 1, 8, f);
    if (got >= 8 && b[7] == 0x52) { int ok = 1; for (int i = 0; i < 6; i++) if (b[i] > 5) ok = 0; if (ok) { for (int i = 0; i < 6; i++) { rhod_kc[i] = b[i]; rhod_kb[i] = rhod_btn_mask[b[i]]; } rhod_turns = b[6] & 1; } }
    fclose(f);
}
static void rhod_pause_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t);   // main already scanned keys this frame; scanning again would clear keysDown()
    if (rhod_remap) {
        if (kd & KEY_UP) { rhod_remap_sel = (rhod_remap_sel + 6) % 7; sfx_blip(700, 0); }
        if (kd & KEY_DOWN) { rhod_remap_sel = (rhod_remap_sel + 1) % 7; sfx_blip(700, 0); }
        int cyc = 0;
        if (kd & KEY_LEFT) cyc = -1; if (kd & KEY_RIGHT) cyc = 1; if (kd & KEY_A) cyc = 1;
        if (kd & KEY_X) { rhod_bind_default(); rhod_bind_save(); sfx_blip(900, 0); }
        if ((kd & KEY_TOUCH) && t.py >= 50 && t.py < 50 + 7 * 13) { int row = (t.py - 50) / 13; if (row >= 0 && row < 7) { rhod_remap_sel = row; cyc = 1; } }
        if (cyc && rhod_remap_sel == 6) { rhod_turns ^= 1; rhod_bind_save(); sfx_blip(900, 0); }   // D-pad sides: strafe or turn
        else if (cyc) { int cur = rhod_kc[rhod_remap_sel], c = (cur + cyc + 6) % 6;
            for (int i = 0; i < 6; i++) if (i != rhod_remap_sel && rhod_kc[i] == c) { rhod_kc[i] = (u8)cur; rhod_kb[i] = rhod_btn_mask[cur]; }   // swap with the action that had this button
            rhod_kc[rhod_remap_sel] = (u8)c; rhod_kb[rhod_remap_sel] = rhod_btn_mask[c]; rhod_bind_save(); sfx_blip(900, 0); }
        if (kd & KEY_B) { rhod_remap = 0; sfx_blip(900, 0); }
        return;
    }
    if (kd & (KEY_UP | KEY_L)) { rhod_pause_sel = (rhod_pause_sel + 3) % 4; sfx_blip(700, 0); }
    if (kd & (KEY_DOWN | KEY_R)) { rhod_pause_sel = (rhod_pause_sel + 1) % 4; sfx_blip(700, 0); }
    int act = 0;
    if (kd & KEY_TOUCH) { int y = t.py; if (y >= 52 && y < 114) { int row = (y - 52) / 15; if (row >= 0 && row < 4) { rhod_pause_sel = row; act = 1; } } }
    if (kd & KEY_A) act = 1;
    if (kd & KEY_B) { rhod_pause = 0; sfx_blip(900, 0); return; }
    if (!act) return;
    if (rhod_pause_sel == 0) { rhod_pause = 0; sfx_blip(900, 0); }
    else if (rhod_pause_sel == 1) { rhod_remap = 1; rhod_remap_sel = 0; sfx_blip(800, 0); }
    else if (rhod_pause_sel == 2) { rhod_pause = 0; rhod_remap = 0; rhod_begin_load(rhod_cur); }
    else { rhod_pause = 0; rhod_remap = 0; rhod_sel = rhod_cur; sfx_blip(700, 0); rhod_title_load(); }
}
static void rhod_title_orbit(void)    // live title camera: slow circle around the mission's first objective, a little above the ground
{
    float ca = frames * 0.0032f, rad = 17.0f;
    float x = rhod_tcx + sinf(ca) * rad, z = rhod_tcz - cosf(ca) * rad;
    if (x > 53.0f) x = 53.0f; if (x < -53.0f) x = -53.0f; if (z > 53.0f) z = 53.0f; if (z < -53.0f) z = -53.0f;
    px = x; pz = z; py = rhod_tgy + 3.1f;
    yaw = atan2f(rhod_tcx - px, -(rhod_tcz - pz)); pit = -0.14f + 0.05f * sinf(frames * 0.009f);
}
static void rhod_deploy(int i)    // A / DEPLOY: fade the title screen to black, then open the loading card for mission i
{
    if (rhod_fade_to >= 0) return;
    rhod_fade = 12; rhod_fade_to = i; sfx_blip(1300, 0);
}
static void rhod_title_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t); rhod_title_t++;
    if (rhod_fade_to >= 0) { rhod_title_orbit(); return; }
    if (kd & (KEY_UP | KEY_L)) { rhod_sel = (rhod_sel + rhod_n - 1) % rhod_n; sfx_blip(700, 0); rhod_title_load(); }
    if (kd & (KEY_DOWN | KEY_R)) { rhod_sel = (rhod_sel + 1) % rhod_n; sfx_blip(700, 0); rhod_title_load(); }
    if (kd & KEY_SELECT) { rhod_diff = (rhod_diff + 1) % 3; sfx_blip(1000, 0); rhod_prof_save(); }
    if (kd & KEY_TOUCH) {
        if (t.py >= 37 && t.py < 46 && t.px >= 100) { rhod_diff = (rhod_diff + 1) % 3; sfx_blip(1000, 0); rhod_prof_save(); return; }
        if (t.py >= 179 && t.py < 191 && t.px >= 168 && t.px < 250) { if (rhod_sel < rhod_unlocked) { rhod_deploy(rhod_sel); return; } }
        if (rhod_n && t.py >= 47 && t.py < 47 + 5 * 14) {
            int row = (t.py - 47) / 14, col = t.px >= 169 ? 2 : t.px >= 87 ? 1 : 0, idx = row * 3 + col;
            if (idx < rhod_n) { if (idx == rhod_sel && idx < rhod_unlocked) { rhod_deploy(rhod_sel); return; } rhod_sel = idx; sfx_blip(700, 0); rhod_title_load(); }
        }
    }
    if ((kd & (KEY_A | KEY_START)) && rhod_sel < rhod_unlocked) { rhod_deploy(rhod_sel); return; }
    if (state == ST_TITLE) rhod_title_orbit();
}
static void rhod_debrief_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t); int win = state == ST_WIN;
    int actA = (kd & (KEY_A | KEY_START)) != 0, actB = (kd & KEY_B) != 0, actX = !win && (kd & KEY_X) != 0;
    if (kd & KEY_TOUCH) { if (t.px < 128) actB = 1; else actA = 1; }
    if (actB) { rhod_sel = rhod_cur; sfx_blip(700, 0); rhod_title_load(); return; }
    if (actX) { sfx_blip(1000, 0); rhod_begin_load(rhod_cur); return; }
    if (!actA) return;
    if (!win) { sfx_blip(1100, 0); if (rcp.ok && rcp.cur == rhod_cur) rhod_cp_restore(); else rhod_begin_load(rhod_cur); return; }
    if (rhod_cur + 1 < rhod_n) { rhod_begin_load(rhod_cur + 1); }
    else { sfx_blip(1300, 0); rhod_sel = rhod_cur; rhod_title_load(); }
}
static int rhod_touch_use(void)
{
    touchPosition t; touchRead(&t); return (keysHeld() & KEY_TOUCH) && t.px >= 60 && t.px <= 196 && t.py >= 140 && t.py <= 168;
}
static void rhod_update(void)
{
    if (mode != M_RHOD || state != ST_PLAY) return;
    if (rhod_cut_t > 0) { rhod_cut_t--; rhod_radio_pump(); return; }
    rhod_radio_pump(); if (state != ST_PLAY) return;
    if (rhod_banner > 0) rhod_banner--; if (rhod_raise > 0) rhod_raise--; if (rhod_recoil > 0) rhod_recoil--; if (rhod_objnew > 0 && rhod_rt == 0) rhod_objnew--;
    if (rhod_hurt_t > 0) rhod_hurt_t--; for (int ti = 0; ti < 10; ti++) if (rhod_tr[ti].t > 0) rhod_tr[ti].t--;
    if (rhod_cur == 0 && rhod_tut < 2 && ++rhod_tutf > 1800) rhod_tut = 2;   // the mission-1 field note never blocks the view for long
    rhod_qte_t = 0;   // quick-time touch prompts are off for now
    if (reload > rhod_reload_t) rhod_reload_t = reload;
    if (rhod_melee > 0) { if (rhod_melee == 12) { float fxx = sinf(yaw), fzz = -cosf(yaw); int any = 0; for (int i = 0; i < nen; i++) { En *nn = &en[i]; if (!nn->alive) continue; float dx2 = nn->x - px, dz2 = nn->z - pz, d2 = sqrtf(dx2 * dx2 + dz2 * dz2); if (d2 < 2.6f && (dx2 * fxx + dz2 * fzz) / (d2 > 0.01f ? d2 : 1.0f) > 0.25f) { nn->st = 2; if (nn->cd < 20) nn->cd = 20; hurt_enemy(i, 60 + (int)(frand() * 30.0f)); any = 1; } } say(any ? "KNIFE KILL" : "KNIFE"); sfx_knife(); sfx_blip(1400, 1); } rhod_melee--; }
    rhod_time++; if (rhod_flash > 0) rhod_flash--; if (rhod_boom_t > 0) rhod_boom_t -= 1.0f;
    if (rhod_invuln > 0) rhod_invuln--;
    if (rhod_dmg_t < 100000) rhod_dmg_t++;
    if (hp > 0 && hp < maxhp) {   // health regen: quick climb above the very-hurt line, 5 s wait and slow climb below it
        int delay = rhod_diff == 2 ? 72 : rhod_diff == 1 ? 120 : 144, cut = rhod_diff == 0 ? 20 : rhod_diff == 1 ? 30 : 50;
        if (rhod_dmg_t > delay) { if (hp * 100 > maxhp * cut) hp = maxhp; else if (rhod_dmg_t > delay + 300) { hp += maxhp / 50 + 1; if (hp > maxhp) hp = maxhp; } }
    }
    if (nw > wsel) { RhWp pfw = rhod_wprof(&W[wsel]); rhod_spread -= pfw.decay * (1.0f / 60.0f); if (spd > 0.6f && rhod_ads < 50 && !rhod_sprt) rhod_spread += pfw.moveadd * (spd > RUN * 0.5f ? 1.0f : 0.5f) * (1.0f / 60.0f); if (rhod_spread < 0) rhod_spread = 0; if (rhod_spread > 1) rhod_spread = 1; }
    if (reload > 0 && rhod_reload_t > 0) { int stg = (rhod_reload_t - reload) * 4 / rhod_reload_t; if (stg > rhod_rld_stage) { rhod_rld_stage = stg; if (stg == 1) sfx_blip(520, 0); else if (stg == 2) snd_sample_ch(7, rau_click, RAU_CLICK_N, 0, 11025, 70, 64, 0); else if (stg == 3) sfx_blip(760, 0); } } else rhod_rld_stage = 0;
    if (rhod_shake > 0) { rhod_shake -= 0.005f; if (rhod_shake < 0) rhod_shake = 0; }
    if (rhod_kick > 0) { float rk2 = rhod_kick < 0.0038f ? rhod_kick : 0.0038f; pit -= rk2; rhod_kick -= rk2; if (pit < -1.2f) pit = -1.2f; }   // recoil settles back down
    if (rhod_gr_cd > 0) rhod_gr_cd--; rhod_gr_on = 0;
    for (int g = 0; g < 4; g++) { if (!rhod_gr_live[g]) continue; rhod_gr_on = 1;
        float gx = rhod_gr[g].x, gz = rhod_gr[g].z, tx = px - gx, tz = pz - gz, tl = sqrtf(tx * tx + tz * tz);
        if (tl > 0.9f) { float nx2 = gx + tx / tl * 0.11f, nz2 = gz + tz / tl * 0.11f; if (!blocked(nx2, nz2, rhod_gr[g].y - 1.35f, 1.0f, 0.2f)) { rhod_gr[g].x = nx2; rhod_gr[g].z = nz2; gx = nx2; gz = nz2; } }
        rhod_gr[g].t -= 1.0f;
        if (rhod_gr[g].t <= 0) { rhod_gr_live[g] = 0; rhod_gr_on = 0; for (int g2 = 0; g2 < 4; g2++) if (rhod_gr_live[g2]) rhod_gr_on = 1;
            float pd = sqrtf((px - gx) * (px - gx) + (pz - gz) * (pz - gz)); rhod_blast(gx, gz, 4.0f, 45);
            if (pd < 5.5f) damage_player(pd < 2.0f ? 10 : pd < 3.6f ? 6 : 3); if (rhod_shake < 0.09f) rhod_shake = 0.09f; } }
    if (rhod_air_t > 0 && --rhod_air_t == 0) { rhod_blast(rhod_airx, rhod_airz, 12.0f, 55); say("STOP ONE ON TARGET"); rhod_next(); }
    if (rhod_obj != rhod_obj_prev) { rhod_obj_prev = rhod_obj; if (rhod_cur == 0) rhod_objnew = 150; rhod_script_trig(1); }
    if (rhod_nobj > 0) rhod_script_trig(2);
    rhod_script_trig(5); if (rhod_kills > 0) rhod_script_trig(6); if (rhod_obj >= rhod_nobj) rhod_script_trig(7);
    if (!rhod_contact) { for (int ci = 0; ci < nen; ci++) if (en[ci].alive && en[ci].st) { rhod_contact = 1; rhod_script_trig(3); for (int wj = 0; wj < nen; wj++) { En *e2 = &en[wj]; if (!e2->alive || e2->st) continue; float ax = e2->x - px, az = e2->z - pz; if (ax * ax + az * az < 20 * 20) e2->st = 1; } break; } }
    if (rhod_obj >= rhod_nobj) return;
    const RhO *o = rhod_o(rhod_obj); if (!o) return;
    float ox = o->x / 8.0f, oz = o->z / 8.0f, dx = px - ox, dz = pz - oz, d = sqrtf(dx * dx + dz * dz), rr = o->radius / 8.0f + 0.5f;
    if (o->kind == 0) { if (d <= rr) { rhod_obj++; rhod_hold = 0; say("POSITION REACHED"); sfx_blip(1000, 0); rhod_next(); } }
    else if (o->kind == 1 || o->kind == 2) {
        int need = o->hold > 0 ? o->hold * 6 : 60;
        if (d <= rr) {
            if (!veh_in && ((keysHeld() & rhod_kb[3]) || rhod_touch_use())) {
                if (rhod_hold == 0) { say(o->kind == 1 ? "PLANTING CHARGE" : "DESIGNATING TARGET"); sfx_blip(700, 0); }
                rhod_hold++; if ((rhod_hold % 20) == 0) sfx_blip(800 + rhod_hold * 2, 0);
                if (rhod_hold >= need) {
                    if (o->kind == 1) { float rad = 5.0f + o->power * 0.4f; rhod_blast(ox, oz, rad, 30 + o->power * 3); say("CHARGE SET"); }
                    else { rhod_blast(ox, oz, 16.0f, 55 + o->power); say("AIR STRIKE ON TARGET"); }
                    rhod_obj++; rhod_hold = 0; sfx_blip(1600, 0); rhod_next();
                }
            } else rhod_hold = 0;
        } else rhod_hold = 0;
    }
    else if (o->kind == 3) {
        int left = 0; for (int i = 0; i < nen; i++) if (en[i].alive && rhod_tag[i]) left++;
        if (!left) { rhod_obj++; rhod_hold = 0; say("TARGETS ELIMINATED"); sfx_blip(1500, 0); rhod_next(); }
    }
    else if (o->kind == 4) {
        if (d <= rr) {
            rhod_obj = rhod_nobj;
            if (rhod_script_trig(4)) { rhod_ext = 1; rhod_radio_pump(); } else rhod_win_now();
        }
    }
}

// ---------------------------------------------------------------- drivable vehicles: Land Rover (8), Alouette III (9), river boat (10)
static int veh_on_water(float x, float z)
{
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->tex != 5 || c->y0 > 0.2f) continue; if (x > c->x0 && x < c->x1 && z > c->z0 && z < c->z1) return 1; }
    return 0;
}
static void veh_body(float vx, float vy, float vz, float vyaw, float lx, float lz, float y0, float hx, float h, float hz, u16 col)   // lx = right, lz = forward
{
    float c = cosf(vyaw), s = sinf(vyaw); qbox(vx + lx * c + lz * s, vy + y0, vz - lx * s - lz * c, hx, h, hz, vyaw, col);
}
enum { SMP_LEG, SMP_TORSO, SMP_HEAD, SMP_ARM, SMP_N };
static const u32 *sdl[5][3][SMP_N];
static const u32 *mdl_dl[24];   // scenery (0..6), vehicle / railway (7..15) and landmark props (16..20) display lists
static const u32 *mdl_far[21];  // small far LODs of the landmark props, shown from 30 m out (same slots as mdl_dl)
enum { VM_ROVER = 7, VM_HELI, VM_ROTOR, VM_BOAT, VM_HORSE, VM_LEG, VM_WAGON, VM_LOCO, VM_BRIDGE };
static void veh_draw(int v)    // Land Rover, Alouette III, river boat and horse drawn as lit mesh display lists
{
    float vx = vh_x[v], vy = vh_y[v], vz = vh_z[v], a = vh_yaw[v] * 57.29578f;
    glPushMatrix(); glTranslatef(vx * SC, vy * SC, vz * SC); glRotateY(180.0f - a);
    if (vh_t[v] == 0) glCallList(mdl_dl[VM_ROVER]);
    else if (vh_t[v] == 1) {                              // Alouette III: body list plus a spinning three-blade rotor
        glCallList(mdl_dl[VM_HELI]);
        glPushMatrix(); glTranslatef(0.0f, 2.16f * SC, 0.05f * SC); glRotateY((float)((frames * 28 + v * 120) & 1023) * 0.3515625f); glCallList(mdl_dl[VM_ROTOR]); glPopMatrix(1);
    } else if (vh_t[v] == 3) {                            // horse: body list, four swinging leg lists and the mounted trooper
        glCallList(mdl_dl[VM_HORSE]);
        float g = fast_sinf(frames * 0.55f) * (0.05f + 0.20f * fabsf(veh_spd) / 11.2f) * 57.29578f;
        static const float lxz[4][2] = { { -0.22f, 0.72f }, { 0.22f, 0.72f }, { -0.22f, -0.70f }, { 0.22f, -0.70f } };
        static const float sg[4] = { 1.0f, -1.0f, -1.0f, 1.0f };
        for (int k = 0; k < 4; k++) { glPushMatrix(); glTranslatef(lxz[k][0] * SC, 1.06f * SC, lxz[k][1] * SC); glRotateX(g * sg[k]); glCallList(mdl_dl[VM_LEG]); glPopMatrix(1); }
        if (veh_in != v + 1) { glPushMatrix(); glTranslatef(0.0f, 0.70f * SC, 0.0f); glCallList(sdl[4][0][SMP_TORSO]); glPushMatrix(); glTranslatef(0.255f * SC, 1.40f * SC, 0.0f); glRotateX(-30.0f); glTranslatef(-0.255f * SC, -1.40f * SC, 0.0f); glCallList(sdl[4][0][SMP_ARM]); glPopMatrix(1); glCallList(sdl[4][0][SMP_HEAD]); glPopMatrix(1); }
    } else glCallList(mdl_dl[VM_BOAT]);
    glPopMatrix(1);
}
// static railway pieces: girder bridge span (13) or ballasted track (12) 6 m long; train wagon (14) and locomotive (15) standing on the line
static void rail_draw(int r)
{
    float x = rl_x[r], y = rl_y[r], z = rl_z[r], a = rl_yaw[r]; int t = rl_t[r];
    if (t >= 2) {                                         // wagon and locomotive: lit mesh models standing on the rails
        glPushMatrix(); glTranslatef(x * SC, (y + 0.30f) * SC, z * SC); glRotateY(180.0f - a * 57.29578f);
        glCallList(mdl_dl[t == 2 ? VM_WAGON : VM_LOCO]); glPopMatrix(1);
        return;
    }
    if (t == 1) {                                         // bridge span: steel through-truss model, rails on top
        glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(180.0f - a * 57.29578f);
        glCallList(mdl_dl[VM_BRIDGE]); glPopMatrix(1);
    }
    u16 bal = RGB15(12, 11, 9) | BIT(15), slp = RGB15(6, 4, 3) | BIT(15), stl = RGB15(17, 18, 19) | BIT(15);
    float ry = t == 1 ? y + 0.34f : y;
    glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_QUADS);
    if (t == 0) veh_body(x, y, z, a, 0, 0, 0.0f, 1.30f, 0.20f, 3.0f, bal);
    for (int i = 0; i < 7; i++) veh_body(x, ry, z, a, 0, -2.5f + i * 0.8333f, 0.06f, 0.95f, 0.22f, 0.17f, slp);
    for (int sx = -1; sx <= 1; sx += 2) veh_body(x, ry, z, a, sx * 0.56f, 0, 0.10f, 0.075f, 0.34f, 3.0f, stl);
    glEnd();
}
static void veh_step(void)
{
    if (mode != M_RHOD || state != ST_PLAY || rhod_pause || inv.open || rhod_cut_t > 0) return;
    u32 kh = keysHeld(); int hint;
    { touchPosition ht; touchRead(&ht); hint = ((rhod_kdown & KEY_TOUCH) != 0) && ht.px >= 58 && ht.px <= 198 && ht.py >= 140 && ht.py <= 163; }
    veh_near = -1; float near_d2 = 3.6f * 3.6f;
    if (!veh_in) {
        veh_eye = 0;
        for (int v = 0; v < veh_n; v++) { float dx = vh_x[v] - px, dz = vh_z[v] - pz, d2 = dx * dx + dz * dz; if (d2 < near_d2) { near_d2 = d2; veh_near = v; } }
        if (veh_near >= 0 && (((rhod_kdown & KEY_A) != 0) || hint)) {
            int v = veh_near; veh_in = v + 1; veh_spd = 0; pvx = pvz = 0; veh_eye = vh_t[v] == 0 ? 0.24f : vh_t[v] == 1 ? -0.07f : vh_t[v] == 3 ? 0.62f : -0.32f;
            px = vh_x[v]; pz = vh_z[v]; py = vh_y[v]; vy = 0; onground = 1; yaw = vh_yaw[v]; say(veh_name[vh_t[v]]); sfx_blip(1200, 1);
        }
        return;
    }
    int v = veh_in - 1; if (v < 0 || v >= veh_n) { veh_in = 0; veh_eye = 0; return; }
    int ty = vh_t[v]; float dt = 1.0f / 60.0f, half = H->half / 8.0f;
    veh_eye = ty == 0 ? 0.24f : ty == 1 ? -0.07f : ty == 3 ? 0.62f : -0.32f;
    if (((rhod_kdown & KEY_B) != 0) || hint) {            // get out at a free spot beside the vehicle
        float fx = vh_x[v] + cosf(yaw) * 1.9f, fz = vh_z[v] + sinf(yaw) * 1.9f; rhod_free_spot(&fx, &fz, 0.2f);
        if (ty == 1) vh_y[v] = floor_at(vh_x[v], vh_z[v], 0.3f, 1.0f);
        veh_in = 0; veh_eye = 0; veh_spd = 0; pvx = pvz = 0; px = fx; pz = fz; py = floor_at(fx, fz, 50.0f, 0.4f); vy = 0; onground = 1; say("ON FOOT"); sfx_blip(800, 0); return;
    }
    float steer = ((kh & KEY_RIGHT) ? 1.0f : 0.0f) - ((kh & KEY_LEFT) ? 1.0f : 0.0f);
    if (ty == 0 || ty == 2 || ty == 3) {                   // wheels, hull or hooves: accelerate, reverse, steer; the boat needs water, the horse avoids it
        int wet = ty == 2 ? veh_on_water(vh_x[v], vh_z[v]) : ty == 3 ? !veh_on_water(vh_x[v], vh_z[v]) : 1;
        float mx = ty == 0 ? 6.4f : ty == 2 ? 4.6f : 11.2f, acc = ty == 0 ? 0.11f : ty == 2 ? 0.08f : 0.22f;
        if (wet && (kh & KEY_UP)) veh_spd += acc; else if (wet && (kh & KEY_DOWN)) veh_spd -= acc * (veh_spd > 0 ? 1.6f : 0.7f);
        else veh_spd *= wet ? 0.95f : 0.86f;
        if (veh_spd > mx) veh_spd = mx; if (veh_spd < -(mx * 0.4f)) veh_spd = -(mx * 0.4f);
        yaw += steer * (ty == 3 ? 0.034f : 0.026f) * (veh_spd < 0 ? -1.0f : 1.0f) * (0.35f + 0.65f * fabsf(veh_spd) / mx);
        float nx = vh_x[v] + sinf(yaw) * veh_spd * dt, nz = vh_z[v] - cosf(yaw) * veh_spd * dt;
        if (nx > half - 2) nx = half - 2; if (nx < -half + 2) nx = -half + 2; if (nz > half - 2) nz = half - 2; if (nz < -half + 2) nz = -half + 2;
        if (!blocked(nx, nz, vh_y[v] + 0.45f, 1.3f, ty == 0 ? 1.0f : ty == 3 ? 0.7f : 0.95f)) { vh_x[v] = nx; vh_z[v] = nz; } else veh_spd = -veh_spd * 0.25f;
        if (ty == 0 || ty == 3) vh_y[v] = floor_at(vh_x[v], vh_z[v], vh_y[v] + 0.45f, 0.7f); else vh_y[v] = 0.14f;
    } else {                                               // Alouette: hover forward, UP/DOWN for altitude
        float g0 = floor_at(vh_x[v], vh_z[v], 0.30f, 0.9f), alt = vh_y[v] - g0;
        yaw += steer * 0.024f;
        if ((kh & KEY_UP) && alt < 11.5f) alt += 0.09f; if ((kh & KEY_DOWN) && alt > 0.9f) alt -= 0.09f;
        if (alt > 0.95f) veh_spd += 0.06f; else veh_spd = 0; if (veh_spd > 3.4f) veh_spd = 3.4f;
        float nx = vh_x[v] + sinf(yaw) * veh_spd * dt, nz = vh_z[v] - cosf(yaw) * veh_spd * dt;
        if (nx > half - 2) nx = half - 2; if (nx < -half + 2) nx = -half + 2; if (nz > half - 2) nz = half - 2; if (nz < -half + 2) nz = -half + 2;
        float ng = floor_at(nx, nz, 0.30f, 0.9f), na = alt < 0.9f ? 0.9f : alt;
        if (na > 4.8f || !blocked(nx, nz, ng + na, 1.4f, 1.3f)) { vh_x[v] = nx; vh_z[v] = nz; vh_y[v] = ng + na; } else veh_spd = 0;
    }
    vh_yaw[v] = yaw; px = vh_x[v]; pz = vh_z[v]; py = vh_y[v]; vy = 0; onground = 1;
}
static int rhod_wrapw(const char *s, int cols, char out[][31], int maxl)
{
    int l = 0, n = 0;
    while (*s && l < maxl) {
        while (*s == ' ') s++; if (!*s) break;
        int wl = 0; while (s[wl] && s[wl] != ' ') wl++;
        if (n > 0 && n + 1 + wl > cols) { out[l][n] = 0; l++; n = 0; if (l >= maxl) break; }
        if (n > 0) out[l][n++] = ' ';
        for (int k = 0; k < wl && n < cols; k++) out[l][n++] = s[k];
        s += wl;
    }
    if (l < maxl && n > 0) { out[l][n] = 0; l++; }
    return l;
}
static int rhod_wrap(const char *s, char out[][31], int maxl) { return rhod_wrapw(s, 30, out, maxl); }
static int rhod_wrape(const char *s, int cols, char out[][31], int maxl)    // word wrap with a trailing ... when the text is cut
{
    char tmp[16][31]; int n = rhod_wrapw(s, cols, tmp, 16), cut = n > maxl, m = cut ? maxl : n; if (m > maxl) m = maxl;
    for (int i = 0; i < m; i++) { int k = 0; for (; k < cols && tmp[i][k]; k++) out[i][k] = tmp[i][k]; if (cut && i == m - 1) { if (k > cols - 3) k = cols - 3; out[i][k++] = '.'; out[i][k++] = '.'; out[i][k++] = '.'; } out[i][k] = 0; }
    return m;
}
// HUD drawing helpers: metal frames, round radar, vertical C.O.R.E.-style health and ammo tubes
static void hframe(int x, int y, int w, int h, u16 line) { rect(x, y, w, 1, line); rect(x, y + h - 1, w, 1, line); rect(x, y, 1, h, line); rect(x + w - 1, y, 1, h, line); }
static void hud_card(int x, int y, int w, int h, u16 accent)    // smoked-glass card in the same style as the top-screen cards: dark body, accent frame and bar, cut corner
{
    rect(x, y, w, h, RGB15(3, 5, 3) | BIT(15));
    hframe(x, y, w, h, accent);
    hframe(x + 1, y + 1, w - 2, h - 2, RGB15(9, 12, 9) | BIT(15));
    rect(x + 3, y + 2, 3, h - 4, accent);
    rect(x + 6, y + 2, w - 8, 1, RGB15(17, 21, 16) | BIT(15));
    rect(x + w - 10, y + h - 4, 8, 2, RGB15(9, 10, 8) | BIT(15));
    rect(x + w - 6, y + h - 6, 4, 2, RGB15(9, 10, 8) | BIT(15));
    rect(x + w - 3, y + h - 3, 2, 2, RGB15(2, 3, 2) | BIT(15));
}
static s16 mclip[41][81]; static int mclip_ready;
static void mapclip_tab(void) { if (mclip_ready) return; for (int r = 0; r <= 40; r++) for (int dy = -40; dy <= 40; dy++) { int q = r * r - dy * dy, w = 0; if (q > 0) { w = 1; while ((w + 1) * (w + 1) <= q) w++; } mclip[r][dy + 40] = (s16)w; } mclip_ready = 1; }
static void disc(int cx, int cy, int r, u16 c) { if (r <= 40) mapclip_tab(); for (int y = -r; y <= r; y++) { int w; if (r <= 40) w = mclip[r][y + 40]; else { int q = r * r - y * y; w = 0; if (q > 0) { w = 1; while ((w + 1) * (w + 1) <= q) w++; } } rect(cx - w, cy + y, w * 2 + 1, 1, c); } }
static float hud_tc[96], hud_ts[96]; static int hud_trig_ready;
static void hud_trig_init(void) { if (hud_trig_ready) return; for (int i = 0; i < 96; i++) { hud_tc[i] = cosf(i * 6.2831853f / 96); hud_ts[i] = sinf(i * 6.2831853f / 96); } hud_trig_ready = 1; }
static void ringc(int cx, int cy, int r, u16 c)
{
    hud_trig_init();
    for (int i = 0; i < 96; i++) px2(cx + (int)(hud_tc[i] * r + 0.5f), cy + (int)(hud_ts[i] * r + 0.5f), c);
}
static void vtube(int x, int y, int w, int h, int v, int mx, u16 c) { rect(x, y, w, h, RGB15(1, 2, 2) | BIT(15)); if (mx > 0) { int f = h * (v < 0 ? 0 : v > mx ? mx : v) / mx; rect(x, y + h - f, w, f, c); rect(x + 1, y + h - f, 2, f, shade(c, 28)); } hframe(x - 1, y - 1, w + 2, h + 2, RGB15(9, 10, 8) | BIT(15)); }
// HUD icons drawn from pixels/rects: cartridge, crosshair, knife, reload arrows, aircraft
static void icon_bullet(int cx, int cy, u16 c, u16 tip)
{
    // muzzle flash burst: hot core, four long rays and diagonal sparks (the button draws the ring)
    rect(cx - 2, cy - 2, 5, 5, tip); rect(cx - 4, cy - 1, 9, 3, c); rect(cx - 1, cy - 4, 3, 9, c);
    rect(cx - 1, cy - 10, 3, 7, c); rect(cx - 1, cy + 4, 3, 7, c); rect(cx - 10, cy - 1, 7, 3, c); rect(cx + 4, cy - 1, 7, 3, c);
    for (int i = 0; i < 3; i++) { int d = 6 + i; px2(cx - d, cy - d, c); px2(cx + d, cy - d, c); px2(cx - d, cy + d, c); px2(cx + d, cy + d, c); }
}
static void icon_cross(int cx, int cy, int r, u16 c)
{
    ringc(cx, cy, r, c); ringc(cx, cy, r > 6 ? r - 5 : 1, shade(c, 20));
    rect(cx - r - 4, cy, 5, 1, c); rect(cx + r, cy, 5, 1, c); rect(cx, cy - r - 4, 1, 5, c); rect(cx, cy + r, 1, 5, c);
    rect(cx - 1, cy - 1, 2, 2, c);
}
static void icon_knife(int cx, int cy, u16 c, u16 h)
{
    for (int i = 0; i < 12; i++) { int x = cx - 2 + i, y = cy + 1 - i; rect(x - 1, y, 3, 3, c); }
    rect(cx - 5, cy - 3, 6, 2, h);
    for (int i = 0; i < 6; i++) rect(cx - 5 - i, cy + 2 + i, 3, 3, h);
}
static void icon_reload(int cx, int cy, u16 c)
{
    int r = 7; hud_trig_init();
    for (int i = 0; i < 24; i++) { int k = (int)((3.35f + i * 0.105f) * 15.2789f) & 95; px2(cx + (int)(hud_tc[k] * r), cy + (int)(hud_ts[k] * r), c); }
    for (int i = 0; i < 24; i++) { int k = (int)((0.20f + i * 0.105f) * 15.2789f) & 95; px2(cx + (int)(hud_tc[k] * r), cy + (int)(hud_ts[k] * r), c); }
    rect(cx + r - 2, cy - 2, 2, 5, c); rect(cx + r, cy - 1, 2, 3, c);
    rect(cx - r, cy - 2, 2, 5, c); rect(cx - r - 2, cy - 1, 2, 3, c);
}
static void icon_plane(int cx, int cy, u16 c)
{
    rect(cx - 1, cy - 9, 3, 18, c); rect(cx - 8, cy, 17, 3, c); rect(cx - 4, cy + 7, 9, 2, c); rect(cx - 2, cy - 10, 5, 2, c);
}
static void gun_icon(int x, int y, int id, u16 c)        // 24 x 9 px weapon silhouette (R1, MAG, AK, AM-180)
{
    switch (id & 3) {
    case 0: rect(x, y + 3, 20, 2, c); rect(x + 2, y + 5, 4, 3, c); rect(x + 10, y, 6, 3, c); rect(x + 21, y + 3, 3, 1, c); break;
    case 1: rect(x, y + 3, 23, 2, c); rect(x + 2, y + 5, 7, 2, c); rect(x + 11, y + 5, 4, 4, c); rect(x + 6, y + 2, 9, 1, c); break;
    case 2: rect(x, y + 3, 19, 2, c); rect(x + 5, y + 5, 3, 3, c); rect(x + 10, y + 5, 4, 3, c); rect(x + 19, y + 2, 3, 1, c); rect(x + 1, y + 1, 4, 2, c); break;
    default: rect(x + 1, y + 2, 14, 5, c); rect(x + 15, y + 3, 7, 3, c); rect(x + 3, y + 7, 5, 2, c); rect(x + 8, y, 4, 2, c); break;
    }
}
static void mapclip(int cx, int cy, int r, int x0, int y0, int x1, int y1, u16 c)
{
    if (x0 < cx - r) x0 = cx - r; if (x1 > cx + r) x1 = cx + r; if (y0 < cy - r) y0 = cy - r; if (y1 > cy + r) y1 = cy + r;
    if (r <= 40) mapclip_tab();
    for (int y = y0; y <= y1; y++) { int dy = y - cy, half = (r <= 40 && dy >= -40 && dy <= 40) ? mclip[r][dy + 40] : 0; int a = x0 < cx - half ? cx - half : x0, b = x1 > cx + half ? cx + half : x1; if (b >= a) rect(a, y, b - a + 1, 1, c); }
}
// olive-drab field console (lower screen): brushed metal grain and wear flecks are pure functions of (x, y), so sliced and full redraws match
static void console_bg(int x0, int y0, int x1, int y1)
{
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > 255) x1 = 255; if (y1 > 191) y1 = 191; if (x0 > x1 || y0 > y1) return;
    for (int y = y0; y <= y1; y++) { int k = y & 7; rect(x0, y, x1 - x0 + 1, 1, (k == 0 || k == 4) ? RGB15(13, 14, 8) | BIT(15) : (k == 2 || k == 6) ? RGB15(10, 11, 6) | BIT(15) : RGB15(12, 13, 7) | BIT(15)); }
    for (int y = (y0 & ~3); y <= y1; y += 4) for (int x = (x0 & ~7); x <= x1; x += 8) { unsigned h = (unsigned)(x * 73856093u) ^ (unsigned)(y * 19349663u); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; if ((h & 7) == 0) px2(x + ((h >> 8) & 7), y + ((h >> 11) & 3), RGB15(9, 10, 6) | BIT(15)); }
}
static void hscrew(int x, int y)    // 3 px rivet: dark rim with a light glint
{ rect(x, y, 3, 3, RGB15(6, 7, 4) | BIT(15)); px2(x + 1, y + 1, RGB15(24, 23, 14) | BIT(15)); px2(x, y, RGB15(15, 15, 9) | BIT(15)); }
static void hud_back(u16 panel, u16 gridc) { (void)panel; (void)gridc; console_bg(0, 0, 255, 191); }
static void hflag(int x, int y, int w)    // waving Rhodesian flag: green-white-green cloth with the coat of arms, one column at a time along a slow wave
{
    int h = w / 2, bw = w / 3;
    for (int c = 0; c < w; c++) { int off = (int)(fast_sinf(frames * 0.17f + c * 0.42f) * 1.7f);
        u16 col = c < bw ? RGB15(2, 17, 8) | BIT(15) : c < 2 * bw ? RGB15(30, 30, 28) | BIT(15) : RGB15(2, 17, 8) | BIT(15);
        rect(x + c, y + off, 1, h, col); }
    if (h >= 9) { int cx = x + w / 2, cy = y + h / 2 + (int)(fast_sinf(frames * 0.17f + (w / 2) * 0.42f) * 1.7f); rect(cx - 2, cy - 2, 4, 4, RGB15(31, 24, 4) | BIT(15)); rect(cx - 1, cy - 3, 2, 1, RGB15(31, 24, 4) | BIT(15)); px2(cx - 3, cy, RGB15(9, 6, 4) | BIT(15)); px2(cx - 3, cy + 1, RGB15(9, 6, 4) | BIT(15)); px2(cx + 3, cy, RGB15(9, 6, 4) | BIT(15)); px2(cx + 3, cy + 1, RGB15(9, 6, 4) | BIT(15)); }
}
static void hud_medal(int cx, int cy, int kind, int t)    // animated campaign medal on the debrief card: ribbon, disc drops in, star, moving shine and sparkles
{
    u16 gold2 = RGB15(26, 22, 8) | BIT(15), wh2 = RGB15(30, 30, 28) | BIT(15), dk = RGB15(5, 7, 5) | BIT(15);
    u16 mc = kind == 3 ? RGB15(31, 26, 8) | BIT(15) : kind == 2 ? RGB15(24, 24, 24) | BIT(15) : RGB15(26, 14, 7) | BIT(15);
    u16 rc = kind == 3 ? RGB15(20, 4, 4) | BIT(15) : kind == 2 ? RGB15(8, 16, 26) | BIT(15) : RGB15(10, 20, 10) | BIT(15);
    int drop = t * 2; if (drop > 14) drop = 14;
    int cy2 = cy - 14 + drop + (drop >= 14 ? (int)(fast_sinf(frames * 0.07f) * 1.0f + 0.5f) : 0);
    rect(cx - 7, cy2 - 22, 5, 16, rc); rect(cx + 2, cy2 - 22, 5, 16, rc); rect(cx - 2, cy2 - 22, 4, 16, kind == 3 ? gold2 : wh2);
    disc(cx, cy2, 11, shade(mc, 20)); disc(cx, cy2, 10, mc); disc(cx, cy2, 6, dk); ringc(cx, cy2, 10, shade(mc, 30));
    if (kind <= 1) { rect(cx - 1, cy2 - 4, 2, 8, mc); rect(cx - 4, cy2 - 1, 8, 2, mc); }
    else { rect(cx - 1, cy2 - 4, 3, 9, mc); rect(cx - 4, cy2 - 1, 9, 3, mc); rect(cx - 2, cy2 - 2, 5, 5, mc); if (kind == 3) rect(cx - 1, cy2 - 1, 3, 3, wh2); px2(cx, cy2 - 5, wh2); px2(cx, cy2 + 3, wh2); px2(cx - 5, cy2, wh2); px2(cx + 3, cy2, wh2); }
    { int sp = frames % 56; if (sp < 14) { int sx2 = cx - 7 + sp, sy2 = cy2 - 7 + (sp >> 1); if ((sx2 - cx) * (sx2 - cx) + (sy2 - cy2) * (sy2 - cy2) <= 81) { px2(sx2, sy2, wh2); px2(sx2 + 1, sy2, gold2); } } }
    { int tw = (int)((frames >> 2) & 7); static const s8 pxo[3] = { -11, 10, 6 }, pyo[3] = { -7, -8, 6 }; if (tw < 3) { px2(cx + pxo[tw], cy2 + pyo[tw], wh2); px2(cx + pxo[tw] - 1, cy2 + pyo[tw], gold2); px2(cx + pxo[tw] + 1, cy2 + pyo[tw], gold2); px2(cx + pxo[tw], cy2 + pyo[tw] - 1, gold2); px2(cx + pxo[tw], cy2 + pyo[tw] + 1, gold2); } }
}
static int hud_slice = -1;   // -1: full redraw; 0..6: one band group of the play HUD per frame
// repaint one rectangular slice of the panel background (fill, grid lines, outer frame edge) so each slice owns its pixels
static void hud_band(int x0, int y0, int x1, int y1, u16 panel, u16 gridc, u16 metal)
{
    (void)panel; (void)gridc;
    console_bg(x0, y0, x1, y1);
    if (x0 == 0) rect(0, y0, 1, y1 - y0 + 1, metal);
    if (x1 == 255) rect(255, y0, 1, y1 - y0 + 1, metal);
    if (y0 == 0) rect(0, 0, 256, 1, metal);
    if (y1 >= 191) rect(x0, 191, x1 - x0 + 1, 1, metal);
}
// copy only the rectangles one HUD slice repainted to the visible bottom screen (small DMA, keeps 60 fps)
static void hud_dma_rows(int x0, int y0, int x1, int y1) { int n = (x1 - x0 + 1) * 2; for (int y = y0; y <= y1; y++) dmaCopy(botb + y * 256 + x0, botv + y * 256 + x0, n); }
static void hud_flush_slice(int sl)
{
    switch (sl) {
    case 0: hud_dma_rows(0, 0, 255, 18); break;
    case 1: hud_dma_rows(0, 19, 255, 41); break;
    case 2: hud_dma_rows(0, 41, 60, 192); break;
    case 3: hud_dma_rows(195, 41, 255, 166); break;
    case 4: hud_dma_rows(61, 41, 80, 141); hud_dma_rows(169, 41, 194, 141); break;
    case 5: hud_dma_rows(81, 41, 168, 141); break;
    case 6: hud_dma_rows(61, 142, 194, 166); hud_dma_rows(61, 167, 196, 192); hud_dma_rows(197, 167, 255, 192); break;
    }
}
static void hbevel(int x, int y, int w, int h, u16 hi, u16 lo) { rect(x + 1, y + 1, w - 2, 1, hi); rect(x + 1, y + 1, 1, h - 2, hi); rect(x + 1, y + h - 2, w - 2, 1, lo); rect(x + w - 2, y + 1, 1, h - 2, lo); }
typedef struct { const char *line, *src; } RhArch;
static const RhArch rhod_arch[15] = {
    { "SECURITY FORCES ARE WINNING; TERRORISTS ARE ON THE RUN.", "FORWARD RHODESIA SLOGAN, 1966 (NYT, 25 MAR 1966)" },
    { "THE GOVERNMENT REPORTS THE WAR IS UNDER CONTROL.", "RHODESIAN COMMENTARY, FIRST ISSUE, JAN 1966" },
    { "PROTECTED VILLAGES KEEP THE PEOPLE SAFE FROM TERROR.", "OPERATION OVERLOAD, 25 JULY 1974 (GOVT STATEMENT)" },
    { "ZAMBIA HARBOURS TERRORISTS WHO THREATEN RHODESIA.", "GREEN LEADER, 19 OCT 1978; RBC BROADCAST 22 OCT" },
    { "A SERVICE CAREER IN THE SUN - JOIN THE SECURITY FORCES.", "ARMY RECRUITMENT AD, JULY 1976 (NYT, 25 JUL 1976)" },
    { "RHODESIA IS SUPER - VISIT THE SUNNY PLAYGROUND.", "RHODESIA IS SUPER TOURIST CAMPAIGN, JAN 1977" },
    { "THE SECURITY FORCES HAVE THE TERRORISTS ON THE RUN.", "1976 CENSORSHIP STICKERS (R. WRIGHT, MAY 1976)" },
    { "THE TRIBAL TRUST LANDS ENJOY PEACE AND PROGRESS.", "FOCUS ON RHODESIA, BUREAU OF INFORMATION 1976" },
    { "SCORES OF TERRORISTS HAVE BEEN KILLED OR CAPTURED.", "GOVT WAR COMMUNIQUE, 1977 (PARAPHRASED)" },
    { "RHODESIA OFFERS A SERVICE CAREER IN THE SUN.", "ARMY RECRUITMENT AD, JULY 1976 (NYT, 25 JUL 1976)" },
    { "THE TERRORISTS ARE MAD-DOG COMMUNISTS.", "GOVT LEAFLETS, APRIL 1976 (MSU ACTIVIST ARCHIVE)" },
    { "A TERRORIST TODAY IS A VICTIM TOMORROW - REPORT THEM.", "TOURISM JINGLE, CINEMA AND TV 1977-79 (NYT 1979)" },
    { "THERE IS NO HIDE-OUT FOR THE TERRORISTS.", "NO HIDE-OUT LEAFLET, MIN. OF INFORMATION OCT 1966" },
    { "BE A MAN AMONG MEN - JOIN THE ARMY.", "BE A MAN AMONG MEN POSTER (RHODESIANSERVICES.ORG)" },
    { "RHODESIA UNAFRAID - THE NATION STANDS TOGETHER.", "FILM RHODESIA UNAFRAID 1978; LAST FOCUS 1979" },
};
static const char *rhod_slogan[8] = { "SUPPORT RHODESIA", "BE A MAN AMONG MEN", "TERRORISM STOPS HERE", "AN OPEN MOUTH MAKES A BIG TARGET", "IS YOUR CONVERSATION KILLING?", "THIS IS THE RBC", "A SERVICE CAREER IN THE SUN", "RHODESIA IS SUPER" };
static void rhod_hud(void)
{
    fbp = botb; char b[64], ls[9][31];
    const u16 gold = RGB15(31, 23, 8) | BIT(15), wh = RGB15(31, 30, 25) | BIT(15), gr = RGB15(23, 22, 17) | BIT(15), dim = RGB15(19, 19, 15) | BIT(15), red = RGB15(30, 6, 4) | BIT(15), grn = RGB15(13, 26, 9) | BIT(15), bgrn = RGB15(20, 31, 14) | BIT(15), org = RGB15(31, 17, 4) | BIT(15), metal = RGB15(20, 19, 11) | BIT(15), dmetal = RGB15(15, 16, 10) | BIT(15), panel = RGB15(12, 13, 7) | BIT(15), gridc = RGB15(13, 14, 8) | BIT(15);
    // (olive field-console palette: metal = plate edge / raised rim, dmetal = raised key cap, panel = console base)
    if (state == ST_TITLE) {
        // Designed mission-select panel: banner with flag and C Squadron shield, a 3 x 5 grid of operation plates
        // (number tab, padlock glyph for locked missions, highlight and arrow for the selected plate), a dossier
        // with a live mini-map of the selected mission and a DEPLOY button.
        const u16 plate = RGB15(17, 18, 11) | BIT(15), selbg = RGB15(24, 23, 11) | BIT(15), lkbg = RGB15(6, 7, 4) | BIT(15);
        const u16 steel = RGB15(20, 19, 12) | BIT(15), lkline = RGB15(10, 11, 7) | BIT(15), dkred = RGB15(14, 4, 4) | BIT(15);
        const u16 head = RGB15(14, 15, 8) | BIT(15), dhead = RGB15(8, 9, 5) | BIT(15), dgrid = RGB15(9, 13, 8) | BIT(15);
        console_bg(0, 0, 255, 191);
        for (int d = -192; d < 256; d += 16) for (int y2 = 36; y2 < 192; y2++) { int x2 = d + y2; if ((unsigned)x2 < 256) px2(x2, y2, RGB15(14, 15, 9) | BIT(15)); }
        rect(0, 0, 256, 36, head); rect(0, 0, 256, 1, metal); rect(0, 35, 256, 1, metal); rect(0, 34, 256, 1, RGB15(5, 6, 4) | BIT(15));
        rect(40, 4, 162, 28, dhead); rect(40, 4, 162, 1, RGB15(9, 12, 9) | BIT(15)); rect(40, 31, 162, 1, RGB15(9, 12, 9) | BIT(15));
        hflag(6, 5, 28); rect(6, 21, 28, 1, metal); rect(6, 23, 9, 2, RGB15(2, 17, 8) | BIT(15)); rect(17, 23, 6, 2, wh); rect(25, 23, 9, 2, RGB15(2, 17, 8) | BIT(15));
        { int bx = 226, by = 5, bw = 24; rect(bx, by, bw, 20, RGB15(4, 10, 6) | BIT(15)); rect(bx, by, bw, 1, gold); rect(bx, by, 1, 20, gold); rect(bx + bw - 1, by, 1, 20, gold);
          for (int i = 0; i < 7; i++) { int w = bw - 2 - i * 3; if (w < 2) w = 2; rect(bx + (bw - w) / 2, by + 20 + i, w, 1, gold); }
          text(bx + 8, by + 4, "C", gold); rect(bx + 5, by + 14, 14, 1, bgrn); rect(bx + 8, by + 16, 8, 1, grn); }
        text(44, 6, "BATTLE FOR RHODESIA", gold);
        text(44, 17, "C SQUADRON", bgrn); text(128, 17, "1972-1980", dim);
        text(44, 26, "RHODESIAN BUSH WAR", gr);
        text(6, 38, "OPERATIONS", gr); sprintf(b, "DIFF %s (SEL)", rhod_diff_name[rhod_diff % 3]); f5(252 - fw5(b), 39, b, rhod_diff == 2 ? red : rhod_diff == 0 ? grn : gold); rect(6, 46, 244, 1, metal);
        for (int i = 0; i < rhod_n && i < 15; i++) {
            const RhM *m = rhod_m(i); if (!m) continue;
            int col = i % 3, row = i / 3, x = 5 + col * 82, y = 47 + row * 14, un = i < rhod_unlocked, on = i == rhod_sel;
            rect(x, y, 82, 13, on ? selbg : un ? plate : lkbg); hframe(x, y, 82, 13, on ? gold : un ? steel : lkline);
            if (on) { int pl = (frames >> 2) & 1; hframe(x, y, 82, 13, pl ? gold : bgrn); hframe(x + 1, y + 1, 80, 11, pl ? RGB15(22, 28, 14) | BIT(15) : RGB15(12, 20, 11) | BIT(15)); int swp = x + 4 + (int)((frames * 2) % 70); rect(swp, y + 11, 8, 1, bgrn); }
            { int cl = rhod_medal[i] > 0; rect(x + 2, y + 2, 2, 9, on ? bgrn : cl ? gold : un ? grn : dkred); }
            if (un) { sprintf(b, "%02d", i + 1); f5(x + 5, y + 3, b, on ? bgrn : gr); }
            else { int lx = x + 5, ly = y + 2; rect(lx + 1, ly, 5, 1, dkred); rect(lx, ly + 1, 2, 3, dkred); rect(lx + 5, ly + 1, 2, 3, dkred); rect(lx, ly + 4, 7, 6, red); rect(lx + 3, ly + 6, 1, 2, lkbg); }
            { const char *cd = m->code; if (cd[0] == 'O' && cd[1] == 'P' && cd[2] == ' ') cd += 3; char nb[9]; int k = 0; for (; k < 7 && cd[k]; k++) nb[k] = cd[k]; nb[k] = 0; f5(x + 22, y + 3, nb, on ? bgrn : rhod_medal[i] > 0 ? gold : un ? wh : dim); }
            if (un && rhod_medal[i] > 0) { int md2 = rhod_medal[i] & 3; u16 mc2 = md2 == 3 ? gold : md2 == 2 ? RGB15(22, 22, 22) | BIT(15) : RGB15(24, 13, 6) | BIT(15); disc(x + 76, y + 6, 3, mc2); px2(x + 76, y + 6, RGB15(5, 7, 5) | BIT(15)); }
        }
        rect(4, 117, 248, 60, head); hframe(4, 117, 248, 60, metal); hframe(6, 119, 244, 56, RGB15(4, 6, 4) | BIT(15));
        const RhM *m = rhod_m(rhod_sel);
        if (m) {
            int mx = 9, my = 121, ms = 49; rect(mx, my, ms, ms, RGB15(2, 5, 3) | BIT(15)); hframe(mx, my, ms, ms, metal);
            float k = ms / 124.0f, half = 62.0f;
            for (int v = -60; v <= 60; v += 20) { rect(mx + 1 + (int)((v + half) * k), my + 1, 1, ms - 2, dgrid); rect(mx + 1, my + 1 + (int)((v + half) * k), ms - 2, 1, dgrid); }
            const Bx *mbx = (const Bx *)(m + 1);
            for (int i = 0; i < m->nbox && i < MAXB; i++) { if (mbx[i].y1 <= 24) continue; int x0 = mx + (int)((mbx[i].x0 / 8.0f + half) * k), z0 = my + (int)((mbx[i].z0 / 8.0f + half) * k), w = (int)(((mbx[i].x1 - mbx[i].x0) / 8.0f) * k) + 1, d = (int)(((mbx[i].z1 - mbx[i].z0) / 8.0f) * k) + 1; if (x0 < mx + 1) { w -= mx + 1 - x0; x0 = mx + 1; } if (z0 < my + 1) { d -= my + 1 - z0; z0 = my + 1; } if (x0 + w > mx + ms - 1) w = mx + ms - 1 - x0; if (z0 + d > my + ms - 1) d = my + ms - 1 - z0; if (w > 0 && d > 0) rect(x0, z0, w, d, mbx[i].y1 > 160 ? RGB15(8, 16, 9) | BIT(15) : mbx[i].y1 > 24 ? RGB15(11, 20, 10) | BIT(15) : RGB15(6, 11, 7) | BIT(15)); }
            const Ent *mep = (const Ent *)(mbx + m->nbox);
            for (int i = 0; i < m->nent; i++) if (mep[i].type <= 3) { int ex2 = mx + (int)((mep[i].x / 8.0f + half) * k), ez2 = my + (int)((mep[i].z / 8.0f + half) * k); if (ex2 > mx && ex2 < mx + ms - 2 && ez2 > my && ez2 < my + ms - 2) rect(ex2, ez2, 2, 2, RGB15(24, 6, 6) | BIT(15)); }
            const RhO *moo = (const RhO *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent));
            for (int i = 0; i < m->nobj; i++) { int ox = mx + (int)((moo[i].x / 8.0f + half) * k), oz = my + (int)((moo[i].z / 8.0f + half) * k); if (ox < mx + 1) ox = mx + 1; if (ox > mx + ms - 3) ox = mx + ms - 3; if (oz < my + 1) oz = my + 1; if (oz > my + ms - 3) oz = my + ms - 3; rect(ox - 1, oz - 1, 3, 3, i == 0 ? (((frames >> 4) & 1) ? gold : wh) : (moo[i].kind == 4 ? bgrn : gr)); }
            { int sx2 = mx + (int)((m->sx / 8.0f + half) * k), sz2 = my + (int)((m->sz / 8.0f + half) * k); if (sx2 > mx && sx2 < mx + ms - 2 && sz2 > my && sz2 < my + ms - 2) rect(sx2, sz2, 2, 2, wh); }
            int tx = 64;
            text(tx, 120, m->code, gold); text(248 - (int)strlen(m->date) * 8, 120, m->date, gr);
            text(tx, 130, m->name, wh); text(tx, 140, m->place, gr);
            int nl = rhod_wrape(m->brief, 23, ls, 3); for (int i = 0; i < nl && i < 3; i++) text(tx, 149 + i * 9, ls[i], wh);
        }
        rect(0, 177, 256, 1, metal); rect(0, 178, 256, 14, head);
        if (rhod_medal[rhod_sel] > 0) { sprintf(b, "BEST %d %s", rhod_best[rhod_sel], rhod_medal_name[rhod_medal[rhod_sel] & 3]); f5(6, 182, b, gold); }
        else f5(6, 182, "D-PAD/TAP: PICK  RBC RADIO", gr);
        if (rhod_sel < rhod_unlocked) { int pul = (frames >> 3) & 1;
            rect(168, 179, 82, 12, pul ? RGB15(13, 24, 11) | BIT(15) : RGB15(7, 14, 8) | BIT(15)); hframe(168, 179, 82, 12, pul ? bgrn : grn); rect(168, 179, 3, 12, pul ? gold : bgrn);
            f5(175, 182, "A: DEPLOY", pul ? wh : bgrn);
            for (int i = 0; i < 3; i++) { int ph = (int)(((frames >> 2) + i) & 3); f5(233 + i * 5, 182, ">", (ph == 1 || ph == 2) ? gold : metal); } }
        else { rect(182, 179, 68, 12, RGB15(12, 4, 4) | BIT(15)); hframe(182, 179, 68, 12, red); text(190, 181, "LOCKED", red); }
        return;
    }
    if (state == ST_LOAD) {
        hud_back(panel, gridc); hframe(0, 0, 256, 192, metal); hframe(2, 2, 252, 188, RGB15(7, 8, 6) | BIT(15));
        const RhM *m = rhod_m(rhod_load_i);
        text(8, 7, m ? m->code : "", bgrn); if (m) { int dx2 = 252 - (int)strlen(m->date) * 8; text(dx2, 7, m->date, gr); text(8, 17, m->name, wh); }
        int px0 = 8, py0 = 30, pw = 116; rect(px0, py0, pw, pw, RGB15(2, 5, 3) | BIT(15)); hframe(px0, py0, pw, pw, metal);
        float k = pw / 124.0f, half = 62.0f;
        for (int v = -60; v <= 60; v += 10) { rect(px0 + 2 + (int)((v + half) * k), py0 + 2, 1, pw - 4, RGB15(5, 10, 6) | BIT(15)); rect(px0 + 2, py0 + 2 + (int)((v + half) * k), pw - 4, 1, RGB15(5, 10, 6) | BIT(15)); }
        if (m) {
            const Bx *bx = (const Bx *)(m + 1);
            for (int i = 0; i < m->nbox && i < MAXB; i++) { if (bx[i].y1 <= 24) continue; int x0 = px0 + (int)((bx[i].x0 / 8.0f + half) * k), z0 = py0 + (int)((bx[i].z0 / 8.0f + half) * k), w = (int)(((bx[i].x1 - bx[i].x0) / 8.0f) * k) + 1, d = (int)(((bx[i].z1 - bx[i].z0) / 8.0f) * k) + 1; if (x0 < px0 + 2) { w -= px0 + 2 - x0; x0 = px0 + 2; } if (z0 < py0 + 2) { d -= py0 + 2 - z0; z0 = py0 + 2; } if (x0 + w > px0 + pw - 2) w = px0 + pw - 2 - x0; if (z0 + d > py0 + pw - 2) d = py0 + pw - 2 - z0; if (w > 0 && d > 0) rect(x0, z0, w, d, bx[i].y1 > 160 ? RGB15(8, 16, 9) | BIT(15) : bx[i].y1 > 24 ? RGB15(11, 20, 10) | BIT(15) : RGB15(6, 11, 7) | BIT(15)); }
            const Ent *ep = (const Ent *)(bx + m->nbox);
            for (int i = 0; i < m->nent; i++) if (ep[i].type <= 3) rect(px0 + (int)((ep[i].x / 8.0f + half) * k) - 1, py0 + (int)((ep[i].z / 8.0f + half) * k) - 1, 2, 2, RGB15(24, 6, 6) | BIT(15));
            const RhO *oo = (const RhO *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent));
            for (int i = 0; i < m->nobj; i++) { int ox = px0 + (int)((oo[i].x / 8.0f + half) * k), oz = py0 + (int)((oo[i].z / 8.0f + half) * k); rect(ox - 1, oz - 1, 3, 3, i == 0 ? (((frames >> 4) & 1) ? gold : wh) : (oo[i].kind == 4 ? bgrn : gr)); }
            rect(px0 + (int)((m->sx / 8.0f + half) * k) - 1, py0 + (int)((m->sz / 8.0f + half) * k) - 1, 3, 3, wh);
        }
        int tx = 130;
        sprintf(b, "LOADING%s", ((frames >> 3) & 7) < 4 ? "..." : ""); text(tx, 34, b, bgrn);
        if (m) { int nl = rhod_wrape(m->brief, 15, ls, 4); for (int i = 0; i < nl; i++) text(tx, 50 + i * 10, ls[i], wh); }
        f5(tx, 98, "THE OFFICIAL LINE", gr);
        if (m) { f5(tx, 110, m->place, gr); f5(tx, 120, m->date, gold); }
        f5(tx, 132, "RBC RADIO BULLETIN", gr);
        { char sg[52]; snprintf(sg, sizeof sg, "NOTICE: %s", rhod_slogan[(rhod_load_i + (frames >> 7)) & 7]); f5(8, 161, sg, gold); }
        { int pw2 = 112 * (80 - rhod_load_t) / 80; if (pw2 > 110) pw2 = 110; if (pw2 < 0) pw2 = 0; rect(tx, 144, 112, 10, RGB15(2, 4, 3) | BIT(15)); hframe(tx, 144, 112, 10, metal); rect(tx + 1, 145, pw2, 8, bgrn); }
        rect(6, 170, 244, 1, metal); f5(8, 175, "A/START: SKIP", gr); f5(94, 175, "X: ARCHIVE", gold); f5(176, 175, "MAP BELOW", dim);
        return;
    }
    if (state == ST_ARCH) {
        hud_back(panel, gridc); hframe(0, 0, 256, 192, metal); hframe(2, 2, 252, 188, RGB15(7, 8, 6) | BIT(15));
        rect(6, 6, 244, 16, RGB15(8, 12, 7) | BIT(15)); hframe(6, 6, 244, 16, gold);
        text(12, 10, "HISTORICAL ARCHIVE", gold);
        { sprintf(b, "%d/%d", rhod_arch_i + 1, rhod_n); text(248 - (int)strlen(b) * 8, 10, b, wh); }
        const RhM *m = rhod_arch_i >= 0 && rhod_arch_i < rhod_n ? rhod_m(rhod_arch_i) : 0;
        if (m) {
            text(10, 28, m->code, gold); text(92, 28, m->name, wh);
            { char meta[48]; snprintf(meta, sizeof meta, "%s - %s", m->place, m->date); f5(10, 39, meta, gr); }
            rect(8, 48, 240, 1, metal);
            if (rhod_arch_i < rhod_unlocked) {
                const RhArch *ar = rhod_arch_i >= 0 && rhod_arch_i < 15 ? &rhod_arch[rhod_arch_i] : 0;
                f5(10, 53, "THE OFFICIAL LINE (PARAPHRASED)", gold);
                if (ar) { int ol = rhod_wrap(ar->line, ls, 2); for (int i = 0; i < ol && i < 2; i++) text(10, 63 + i * 9, ls[i], wh); }
                f5(10, 83, "THE RECORD", gold);
                { int nl = rhod_wrap(m->note, ls, 4); for (int i = 0; i < nl && i < 4; i++) text(10, 93 + i * 9, ls[i], wh); }
                if (ar) { int sl = rhod_wrap(ar->src, ls, 2); for (int i = 0; i < sl && i < 2; i++) f5(8, 130 + i * 8, ls[i], dim); }
            }
            else { int lx = 122, ly = 74; rect(lx + 3, ly, 10, 3, red); rect(lx, ly + 3, 4, 8, red); rect(lx + 9, ly + 3, 4, 8, red); rect(lx, ly + 8, 13, 10, red); rect(lx + 5, ly + 11, 3, 4, panel); f5c(128, 96, "LOCKED", red); f5c(128, 110, "CLEAR EARLIER OPERATIONS TO UNLOCK", gr); }
            f5(6, 92, "<", ((frames >> 3) & 1) ? wh : gr); f5(246, 92, ">", ((frames >> 3) & 1) ? wh : gr);
        }
        rect(6, 146, 244, 1, metal);
        f5(8, 148, "FICTIONALISED HISTORY - NO ENDORSEMENT.", dim);
        f5(8, 156, "RHODESIA WAS AN UNRECOGNISED STATE.", dim);
        f5(8, 164, "ZIMBABWE BECAME INDEPENDENT IN 1980.", dim);
        f5(8, 172, "CASUALTY CLAIMS ARE DISPUTED.", dim);
        f5(8, 182, "LEFT/RIGHT: PAGE", gr); f5(252 - fw5("B: BACK"), 182, "B: BACK", gr);
        return;
    }
    if (state == ST_COMIC) {
        hud_back(panel, gridc); hframe(0, 0, 256, 192, metal); hframe(2, 2, 252, 188, RGB15(7, 8, 6) | BIT(15));
        const RhM *m = rhod_m(rhod_load_i);
        rect(6, 6, 244, 16, RGB15(8, 12, 7) | BIT(15)); hframe(6, 6, 244, 16, gold);
        text(12, 10, "FIELD BRIEFING", gold);
        sprintf(b, "PANEL %d/3", rhod_cm_panel + 1); text(248 - (int)strlen(b) * 8, 10, b, wh);
        { char cap[128]; rhod_cap(m, rhod_cm_panel, cap, sizeof cap); text(10, 30, rhod_panel_label[rhod_cm_panel % 3], gold);
          int nl = rhod_wrapw(cap, 29, ls, 5); for (int i = 0; i < nl && i < 5; i++) text(10, 44 + i * 12, ls[i], wh); }
        rect(8, 110, 240, 1, metal);
        if (m) { text(10, 118, m->code, gold); text(10 + (int)strlen(m->code) * 8 + 10, 118, m->name, wh); f5(10, 132, m->place, gr); f5(252 - fw5(m->date), 132, m->date, gr); }
        for (int i = 0; i < 3; i++) { int px2_ = 112 + i * 12, on = i == rhod_cm_panel; rect(px2_, 146, 8, 8, on ? gold : dmetal); hframe(px2_, 146, 8, 8, on ? gold : metal); }
        rect(6, 162, 244, 1, metal);
        f5(8, 171, "A / TAP: NEXT PANEL", gr); f5(252 - fw5("START: SKIP"), 171, "START: SKIP", gr);
        { int pw = 200 * (rhod_cm_t > 90 ? 90 : rhod_cm_t) / 90; rect(28, 184, 200, 2, RGB15(9, 10, 8) | BIT(15)); rect(28, 184, pw, 2, bgrn); }
        return;
    }
    if (state == ST_WIN || state == ST_DEAD) {
        int win = state == ST_WIN; const RhM *m = rhod_m(rhod_cur);
        hud_card(2, 2, 252, 188, win ? bgrn : red);
        rect(9, 6, 238, 16, win ? RGB15(8, 12, 7) | BIT(15) : RGB15(14, 5, 5) | BIT(15)); hframe(9, 6, 238, 16, win ? bgrn : red); rect(9, 6, 3, 16, gold);
        text(12, 10, win ? "MISSION COMPLETE" : "KILLED IN ACTION", win ? bgrn : red); if (m) text(160, 10, m->code, gold);
        if (m) { text(8, 28, m->name, wh); text(8, 38, m->place, gr); int dx = 252 - (int)strlen(m->date) * 8; text(dx < 120 ? 120 : dx, 38, m->date, gr); }
        sprintf(b, "TIME %d:%02d", (rhod_time / 60) / 60, (rhod_time / 60) % 60); text(8, 52, b, wh);
        sprintf(b, "HOSTILES DOWN %d", rhod_kills); text(8, 62, b, wh);
        sprintf(b, "ACCURACY %d%%", rhod_shots ? rhod_hits * 100 / rhod_shots : 0); text(8, 72, b, wh);
        sprintf(b, "BONUS %d", rhod_bonus); text(8, 82, b, gold); sprintf(b, "SCORE %d", score); text(120, 82, b, gold);
        if (win) { u16 mc = rhod_run_medal == 3 ? gold : rhod_run_medal == 2 ? RGB15(24, 24, 24) | BIT(15) : RGB15(26, 13, 6) | BIT(15);
            sprintf(b, "MEDAL %s", rhod_medal_name[rhod_run_medal & 3]); text(8, 92, b, mc);
            if (rhod_newbest) text(120, 92, "NEW BEST!", gold); else { sprintf(b, "BEST %d", rhod_best[rhod_cur >= 0 && rhod_cur < 15 ? rhod_cur : 0]); text(120, 92, b, gr); }
            rect(214, 38, 34, 62, RGB15(4, 6, 4) | BIT(15)); hframe(214, 38, 34, 62, metal); hud_medal(231, 70, rhod_run_medal, rhod_end_t); }
        text(8, 104, "HISTORICAL NOTE", gr);
        if (m) { int nl = rhod_wrap(m->note, ls, 7); for (int i = 0; i < nl && 114 + i * 10 < 170; i++) text(8, 114 + i * 10, ls[i], dim); }
        rect(6, 172, 244, 1, metal);
        if (win) text(8, 176, rhod_cur + 1 < rhod_n ? "A NEXT MISSION   B MISSIONS" : "A TITLE   B MISSIONS", bgrn);
        else if (rcp.ok && rcp.cur == rhod_cur) f5(8, 176, "A CHECKPOINT  X RESTART  B MISSIONS", bgrn);
        else text(8, 176, "A RETRY   B MISSIONS", bgrn);
        text(8, 184, win ? "TAP LEFT: BACK TAP RIGHT: NEXT" : "TAP LEFT: BACK TAP RIGHT: A", gr); return;
    }
    if (state == ST_INTRO) {
        // cutscene panel on the touch screen: black reel, mission title, narration, reel progress and skip hint
        const RhM *m = rhod_m(rhod_intro_i);
        rect(0, 0, 256, 192, RGB15(2, 3, 3) | BIT(15)); hframe(0, 0, 256, 192, metal); hframe(4, 4, 248, 184, RGB15(6, 8, 6) | BIT(15));
        int ie = rhod_intro_dur - rhod_intro_t; if (ie < 0) ie = 0;
        rect(10, 12, 3, 11, gold); text(18, 13, "BATTLE FOR RHODESIA", gold); f5(248 - fw5("C SQUADRON"), 15, "C SQUADRON", bgrn);
        rect(10, 28, 236, 1, metal);
        if (m) {
            text(12, 36, m->code, gold); text(12 + ((int)strlen(m->code) + 1) * 8, 36, m->name, wh);
            f5(12, 48, m->place, gr); f5(248 - fw5(m->date), 48, m->date, gr);
        }
        char capT[96], capB[128]; rhod_intro_text(ie, m, capT, sizeof capT, capB, sizeof capB);
        rect(10, 60, 236, 76, RGB15(4, 6, 5) | BIT(15)); hframe(10, 60, 236, 76, RGB15(9, 12, 9) | BIT(15)); rect(10, 60, 3, 76, ie < 150 ? grn : bgrn);
        f5(20, 65, ie < RI_S2 ? "REEL 1 // K-CAR STRIKE" : ie < RI_S3 ? "REEL 2 // HORSE CHARGE" : ie < RI_S4 ? "REEL 3 // GATE FIGHT" : ie < RI_S5 ? "REEL 4 // FUEL DUMP" : "REEL 5 // MOVE OUT", gold);
        { int nl = rhod_wrapw(capB, 26, ls, 4), cnt = 0, show = (ie % 150) * 46 / 100 + 4;
          for (int i = 0; i < nl && i < 4; i++) { char tmp[31]; int L = (int)strlen(ls[i]); for (int k = 0; k < L && k < 30; k++) tmp[k] = (cnt + k < show) ? ls[i][k] : ' '; tmp[L] = 0; text(20, 78 + i * 11, tmp, wh); cnt += L; } }
        f5(20, 126, "RADIO // FIELD COMMAND", gr);
        { int pw = 236 * ie / (rhod_intro_dur ? rhod_intro_dur : 1); if (pw > 234) pw = 234; rect(10, 144, 236, 8, RGB15(2, 4, 3) | BIT(15)); hframe(10, 144, 236, 8, metal); rect(11, 145, pw, 6, bgrn); }
        f5(12, 160, "CUTSCENE", gr); f5(70, 160, "A / START / TOUCH: SKIP", ie < RI_S2 ? wh : gr);
        sprintf(b, "SHOT %d/5", ie < RI_S2 ? 1 : ie < RI_S3 ? 2 : ie < RI_S4 ? 3 : ie < RI_S5 ? 4 : 5); f5(12, 172, b, gold);
        sprintf(b, "MISSION %02d OF %02d", rhod_intro_i + 1, rhod_n); f5(248 - fw5(b), 172, b, gr);
        return;
    }
    if (rhod_pause) {                              // pause card on a clean screen: no HUD bands behind it
        hud_back(panel, gridc); hframe(0, 0, 256, 192, metal);
        hud_card(22, 26, 212, 152, bgrn);
        if (rhod_remap) {
            text(100, 38, "CONTROLS", bgrn);
            for (int i = 0; i < 6; i++) { int y = 50 + i * 13; if (i == rhod_remap_sel) { rect(36, y - 2, 184, 11, RGB15(10, 14, 9) | BIT(15)); rect(36, y - 2, 3, 11, bgrn); }
                sprintf(b, "%s  < %s >", rhod_act_name[i], rhod_btn_name[rhod_kc[i]]); text(48, y, b, i == rhod_remap_sel ? bgrn : wh); }
            { int y = 50 + 6 * 13; if (rhod_remap_sel == 6) { rect(36, y - 2, 184, 11, RGB15(10, 14, 9) | BIT(15)); rect(36, y - 2, 3, 11, bgrn); }
                sprintf(b, "D-PAD SIDES  < %s >", rhod_turns ? "TURN" : "STRAFE"); text(48, y, b, rhod_remap_sel == 6 ? bgrn : wh); }
            f5c(128, 140, "UP/DOWN PICK  LEFT/RIGHT CHANGE", gold);
            f5c(128, 152, "A CHANGE  B DONE  X RESET", gr);
        } else {
            rect(104, 37, 48, 12, RGB15(3, 5, 3) | BIT(15)); text(104, 40, "PAUSED", gold);
            const char *rows[4] = { "RESUME", "CONTROLS", "RESTART MISSION", "MISSION SELECT" };
            for (int i = 0; i < 4; i++) { int y = 54 + i * 15; if (i == rhod_pause_sel) { int pl = (frames >> 3) & 1; rect(38, y - 2, 180, 12, RGB15(10, 14, 9) | BIT(15)); hframe(38, y - 2, 180, 12, pl ? bgrn : grn); rect(38, y - 2, 3, 12, pl ? bgrn : gold); } text(50, y, rows[i], i == rhod_pause_sel ? (((frames >> 3) & 1) ? bgrn : gold) : wh); }
            sprintf(b, "%s FIRE  %s AIM  %s LOAD", rhod_btn_name[rhod_kc[0]], rhod_btn_name[rhod_kc[1]], rhod_btn_name[rhod_kc[2]]); f5c(128, 126, b, dim);
            sprintf(b, "%s GUN  %s USE  %s KNIFE", rhod_btn_name[rhod_kc[4]], rhod_btn_name[rhod_kc[3]], rhod_btn_name[rhod_kc[5]]); f5c(128, 136, b, dim);
            f5c(128, 152, "A SELECT  B RESUME  SEL: CROUCH", gr);
            f5c(128, 163, "FICTIONALISED - NO ENDORSEMENT", dim);
        }
        return;
    }
    const RhM *m = rhod_m(rhod_cur); const RhO *o = rhod_o(rhod_obj);
    if (hud_slice < 0) { hud_back(panel, gridc); hframe(0, 0, 256, 192, metal); }
    if (hud_slice < 0 || hud_slice == 0) {
      if (hud_slice >= 0) hud_band(0, 0, 255, 18, panel, gridc, metal);
      float dist = 0; if (o) { float dx = px - o->x / 8.0f, dz = pz - o->z / 8.0f; dist = sqrtf(dx * dx + dz * dz); }
      char cntb[20]; { char *cp = cntb; cp = unum(cp, rhod_obj + 1); *cp++ = '/'; cp = unum(cp, rhod_nobj); *cp++ = ' '; cp = unum(cp, (int)(dist + 0.5f)); *cp++ = 'M'; *cp = 0; } int cw = fw5(cntb);
      // zone 1: slim objective bar, one small-font line; the full text fits with the "progress range" counter, long custom text drops the range instead of being clipped
      int isnew = rhod_objnew > 0;
      rect(4, 2, 248, 14, isnew ? RGB15(20, 14, 4) | BIT(15) : RGB15(2, 5, 3) | BIT(15)); hframe(4, 2, 248, 14, isnew ? gold : metal); rect(4, 2, 3, 14, isnew ? wh : gold);
      { const char *ot = o ? o->text : ""; int L = (int)strlen(ot), cx = 250 - cw, mx = (cx - 12) / 6 + 1;
        if (L > mx && L > 0) { char *cp = cntb; cp = unum(cp, rhod_obj + 1); *cp++ = '/'; cp = unum(cp, rhod_nobj); *cp = 0; cw = fw5(cntb); cx = 250 - cw; mx = (cx - 12) / 6 + 1; }
        if (L > mx) L = mx; if (L > 60) L = 60; char ob[64]; int k = 0; for (; k < L; k++) { char ch = ot[k]; if (ch >= 'a' && ch <= 'z') ch -= 32; ob[k] = ch; } while (k > 0 && ob[k - 1] == ' ') k--; ob[k] = 0; f5(10, 6, ob, isnew ? gold : wh); }
      f5(250 - cw, 6, cntb, isnew ? wh : gold);
    }
    if (hud_slice < 0 || hud_slice == 1) {
      if (hud_slice >= 0) hud_band(0, 19, 255, 41, panel, gridc, metal);
      // zone 2: two weapon slots with gun silhouettes (no extra slot boxes); mission number sits top right
      { int sl[2] = { rhod_w0, rhod_w1 }, ns = rhod_w1 == rhod_w0 ? 1 : 2;
        for (int s = 0; s < ns; s++) { int w = 88, x = 4 + s * 92, y = 19, on = wsel == sl[s]; rect(x, y, w, 14, on ? RGB15(23, 24, 12) | BIT(15) : RGB15(8, 9, 5) | BIT(15)); hframe(x, y, w, 14, on ? bgrn : metal); hbevel(x, y, w, 14, on ? RGB15(31, 30, 18) | BIT(15) : RGB15(14, 14, 9) | BIT(15), RGB15(3, 4, 2) | BIT(15)); if (on) rect(x, y, 3, 14, bgrn);
          gun_icon(x + 4, y + 3, sl[s], on ? bgrn : gr); if (sl[s] < nw) f5(x + 29, y + 4, W[sl[s]].name, on ? bgrn : gr); }
        if (ns < 2) { rect(96, 19, 88, 14, RGB15(3, 5, 3) | BIT(15)); hframe(96, 19, 88, 14, metal); f5c(140, 23, "NO SIDEARM", dmetal); } }
      { sprintf(b, "M%02d", rhod_cur + 1); f5(250 - fw5(b), 23, b, gold); }
    }
    if (hud_slice < 0 || hud_slice == 2) {
      if (hud_slice >= 0) hud_band(0, 41, 60, 192, panel, gridc, metal);
      // zone 3: big touch buttons with icons and a pressed glow
      { u16 fb = rhod_pf ? RGB15(25, 26, 13) | BIT(15) : dmetal; rect(4, 42, 56, 78, fb); hframe(4, 42, 56, 78, rhod_pf ? bgrn : metal); hbevel(4, 42, 56, 78, rhod_pf ? RGB15(31, 30, 18) | BIT(15) : RGB15(27, 26, 16) | BIT(15), RGB15(4, 5, 3) | BIT(15)); if (rhod_pf) hframe(5, 43, 54, 76, grn); hscrew(56, 45); hscrew(6, 113);
        disc(32, 70, 18, rhod_pf ? RGB15(12, 22, 9) | BIT(15) : RGB15(7, 9, 5) | BIT(15)); ringc(32, 70, 18, rhod_pf ? bgrn : grn);
        icon_bullet(32, 66, rhod_pf ? wh : bgrn, rhod_pf ? gold : grn); f5c(32, 104, "FIRE", rhod_pf ? wh : bgrn); f5(10, 46, rhod_btn_name[rhod_kc[0]], rhod_pf ? wh : RGB15(27, 26, 17) | BIT(15)); }
      { u16 kb = rhod_pk ? RGB15(25, 26, 13) | BIT(15) : dmetal; rect(4, 124, 56, 34, kb); hframe(4, 124, 56, 34, rhod_pk ? bgrn : metal); hbevel(4, 124, 56, 34, rhod_pk ? RGB15(31, 30, 18) | BIT(15) : RGB15(27, 26, 16) | BIT(15), RGB15(4, 5, 3) | BIT(15)); hscrew(56, 127); hscrew(6, 152);
        icon_knife(31, 136, rhod_pk ? wh : wh, rhod_pk ? gold : gr); f5c(32, 145, "KNIFE", rhod_pk ? gold : wh); f5(10, 128, rhod_btn_name[rhod_kc[5]], rhod_pk ? wh : RGB15(27, 26, 17) | BIT(15)); }
    }
    if (perf_show && state == ST_PLAY) { char pb[40]; sprintf(pb, "FPS %d", perf_fps); f5(4, 181, pb, gold); }
    if (hud_slice < 0 || hud_slice == 3) {
      if (hud_slice >= 0) hud_band(195, 41, 255, 166, panel, gridc, metal);
      { u16 ab = rhod_pa ? RGB15(25, 26, 13) | BIT(15) : dmetal; rect(196, 42, 56, 56, ab); hframe(196, 42, 56, 56, rhod_pa ? bgrn : metal); hbevel(196, 42, 56, 56, rhod_pa ? RGB15(31, 30, 18) | BIT(15) : RGB15(27, 26, 16) | BIT(15), RGB15(4, 5, 3) | BIT(15)); hscrew(248, 45); hscrew(198, 91);
        icon_cross(224, 62, 11, rhod_pa ? wh : bgrn); f5c(224, 85, "AIM", rhod_pa ? gold : bgrn); f5(202, 46, rhod_btn_name[rhod_kc[1]], rhod_pa ? wh : RGB15(27, 26, 17) | BIT(15)); }
      { u16 rb = rhod_pr ? RGB15(25, 26, 13) | BIT(15) : reload > 0 ? RGB15(16, 20, 10) | BIT(15) : dmetal; rect(196, 102, 56, 56, rb); hframe(196, 102, 56, 56, rhod_pr || reload > 0 ? bgrn : metal); hbevel(196, 102, 56, 56, rhod_pr || reload > 0 ? RGB15(31, 30, 18) | BIT(15) : RGB15(27, 26, 16) | BIT(15), RGB15(4, 5, 3) | BIT(15)); hscrew(248, 105); hscrew(198, 151);
        icon_reload(224, 121, reload > 0 ? bgrn : gr); f5c(224, 138, "RELOAD", reload > 0 ? bgrn : gr); f5(202, 106, rhod_btn_name[rhod_kc[2]], reload > 0 ? wh : RGB15(27, 26, 17) | BIT(15)); }
    }
    if (hud_slice < 0 || hud_slice == 4) {
      if (hud_slice >= 0) { hud_band(61, 41, 80, 141, panel, gridc, metal); hud_band(169, 41, 194, 141, panel, gridc, metal); }
      // pipes: HP green / amber / red; ammo amber below a quarter, red when empty
      { int hr = maxhp ? hp * 100 / maxhp : 0; u16 hc = hr > 50 ? bgrn : hr > 25 ? gold : red; u16 ht = hr > 50 ? bgrn : hr > 25 ? gold : red;
        rect(62, 42, 16, 98, dmetal); hframe(62, 42, 16, 98, metal); hbevel(62, 42, 16, 98, RGB15(27, 26, 16) | BIT(15), RGB15(4, 5, 3) | BIT(15)); f5(65, 44, "HP", ht); rect(66, 54, 8, 2, ht); rect(69, 51, 2, 8, ht);
        vtube(65, 63, 10, 57, hp, maxhp ? maxhp : 1, hc); *unum(b, hp < 0 ? 0 : hp) = 0; f5c(70, 125, b, ht);
        for (int tk = 0; tk < 5; tk++) rect(76, 66 + tk * 12, 2, 1, RGB15(23, 22, 14) | BIT(15)); }
      { int mm = W[wsel].mag ? W[wsel].mag : 1, low = mag[wsel] * 4 < mm, empt = mag[wsel] <= 0; u16 ac = empt ? red : low ? gold : RGB15(23, 29, 31) | BIT(15); u16 at = empt ? red : low ? gold : RGB15(23, 29, 31) | BIT(15);
        rect(170, 42, 24, 98, dmetal); hframe(170, 42, 24, 98, metal); hbevel(170, 42, 24, 98, RGB15(27, 26, 16) | BIT(15), RGB15(4, 5, 3) | BIT(15)); f5(171, 44, "AMMO", at);
        vtube(176, 56, 12, 54, mag[wsel], mm, ac); *unum(b, mag[wsel]) = 0; f5c(182, 112, b, at); rect(171, 124, 22, 1, RGB15(10, 11, 7) | BIT(15));
        *unum(b, res[wsel]) = 0; f5c(182, 128, b, gr);
        for (int tk = 0; tk < 5; tk++) rect(190, 59 + tk * 11, 2, 1, RGB15(23, 22, 14) | BIT(15)); }
    }
    if (hud_slice < 0 || hud_slice == 5) {
      if (hud_slice >= 0) hud_band(81, 41, 168, 141, panel, gridc, metal);
      int alertN = 0; for (int i = 0; i < nen; i++) if (en[i].alive && en[i].st) alertN++;
      // compass strip (Defiance): sliding N/NE/E labels and ticks under a centre marker plus the numeric heading; then the CORE-style green round radar
      { int hd = ((int)(yaw * 57.29578f) % 360 + 360) % 360; static const char *const cd[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
        rect(83, 42, 84, 13, RGB15(3, 5, 3) | BIT(15)); hframe(83, 42, 84, 13, metal); hbevel(83, 42, 84, 13, RGB15(10, 12, 10) | BIT(15), RGB15(2, 3, 2) | BIT(15)); rect(83, 42, 3, 13, gold);
        for (int deg = 0; deg < 360; deg += 15) { int dd = deg - hd; if (dd > 180) dd -= 360; if (dd < -180) dd += 360; if (dd < -36 || dd > 36) continue; int tx = 116 + dd * 80 / 100; if (tx < 88 || tx > 146) continue; int major = (deg % 45) == 0; rect(tx, major ? 49 : 50, 1, major ? 4 : 2, major ? bgrn : gr); }
        for (int k = 0; k < 8; k++) { int dd = k * 45 - hd; if (dd > 180) dd -= 360; if (dd < -180) dd += 360; if (dd < -34 || dd > 34) continue; int tx = 116 + dd * 80 / 100; if (tx < 88 || tx > 146) continue; f5(tx - fw5(cd[k]) / 2, 44, cd[k], k == 0 ? wh : bgrn); }
        rect(115, 42, 1, 5, gold); rect(114, 42, 3, 1, gold); sprintf(b, "%03d", hd); f5(148, 46, b, gold);
      }
      { int cx = 125, cy = 98, rr = 31; float k = rr / 40.0f;
        disc(cx, cy, 35, RGB15(5, 6, 4) | BIT(15)); ringc(cx, cy, 35, metal); ringc(cx, cy, 34, RGB15(9, 10, 6) | BIT(15));
        disc(cx, cy, rr, RGB15(2, 5, 2) | BIT(15)); ringc(cx, cy, rr, grn); ringc(cx, cy, rr / 2, RGB15(6, 12, 7) | BIT(15));
        hud_trig_init();
        for (int deg = 0; deg < 360; deg += 15) { int idx = (deg * 4 / 15) & 95, major = (deg % 90) == 0; u16 tc2 = deg == 270 ? gold : major ? wh : RGB15(26, 25, 17) | BIT(15);
            for (int r = major ? 25 : 27; r <= 30; r++) px2(cx + (int)(hud_tc[idx] * r), cy + (int)(hud_ts[idx] * r), tc2); }
        px2(cx, cy - 27, gold); px2(cx - 1, cy - 26, gold); px2(cx + 1, cy - 26, gold); px2(cx - 2, cy - 25, gold); px2(cx + 2, cy - 25, gold);
        hscrew(84, 58); hscrew(163, 58);
        rect(cx - rr, cy, rr * 2 + 1, 1, RGB15(5, 10, 6) | BIT(15)); rect(cx, cy - rr, 1, rr * 2 + 1, RGB15(5, 10, 6) | BIT(15));
        float sw = rhod_time * 0.05f; int csi = (int)(cosf(sw) * 4096.0f), sni = (int)(sinf(sw) * 4096.0f); for (int i = 3; i < rr; i += 2) px2(cx + ((csi * i) >> 12), cy + ((sni * i) >> 12), RGB15(10, 22, 10) | BIT(15));
        for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->y1 <= 0.3f) continue; float bx0 = (c->x0 - px) * k, bx1 = (c->x1 - px) * k, bz0 = (c->z0 - pz) * k, bz1 = (c->z1 - pz) * k; if (bx1 < -rr || bx0 > rr || bz1 < -rr || bz0 > rr) continue; mapclip(cx, cy, rr - 1, cx + (int)bx0, cy + (int)bz0, cx + (int)bx1, cy + (int)bz1, c->y1 > 2.0f ? RGB15(6, 13, 7) | BIT(15) : RGB15(9, 17, 9) | BIT(15)); }
        for (int i = 0; i < rhod_nobj; i++) { const RhO *oo = rhod_o(i); if (!oo) continue; float dx = oo->x / 8.0f - px, dz = oo->z / 8.0f - pz; if (dx * dx + dz * dz > 40 * 40) continue; int ox = cx + (int)(dx * k), oz = cy + (int)(dz * k); u16 c = i < rhod_obj ? gr : i == rhod_obj ? (((frames >> 4) & 1) ? gold : wh) : dim; rect(ox - 1, oz - 1, 3, 3, c); }
        for (int i = 0; i < npk; i++) if (!pk[i].taken) { float dx = pk[i].x - px, dz = pk[i].z - pz; if (dx * dx + dz * dz > 40 * 40) continue; rect(cx + (int)(dx * k), cy + (int)(dz * k), 2, 2, pk[i].type == 5 ? bgrn : RGB15(8, 18, 30) | BIT(15)); }
        for (int v = 0; v < veh_n; v++) if (veh_in != v + 1) { float dx = vh_x[v] - px, dz = vh_z[v] - pz; if (dx * dx + dz * dz > 40 * 40) continue; int ox = cx + (int)(dx * k), oz = cy + (int)(dz * k); hframe(ox - 2, oz - 2, 5, 5, RGB15(12, 28, 30) | BIT(15)); }
        for (int s = 0; s < rhod_nsq; s++) { float dx = rsq[s].x - px, dz = rsq[s].z - pz; if (dx * dx + dz * dz > 40 * 40) continue; int sx2 = cx + (int)(dx * k), sz2 = cy + (int)(dz * k); rect(sx2 - 1, sz2 - 1, 3, 3, bgrn); }
        for (int i = 0; i < nen; i++) if (en[i].alive) { float dx = en[i].x - px, dz = en[i].z - pz, d2 = dx * dx + dz * dz; if (d2 > 40 * 40) continue; if (rhod_stealth && !en[i].st && d2 > 100.0f) continue; int ex = cx + (int)(dx * k), ez = cy + (int)(dz * k);
            u16 bc = en[i].st ? RGB15(31, 7, 7) | BIT(15) : RGB15(18, 6, 6) | BIT(15);
            float hx = sinf(en[i].yaw), hz = -cosf(en[i].yaw), d = sqrtf(d2);
            int fx2 = ex + (int)(hx * 3.2f), fy2 = ez + (int)(hz * 3.2f);          // heading tick: the blip turns with the soldier
            int px_1 = ex + (int)(hx * 1.6f), py_1 = ez + (int)(hz * 1.6f); px2(px_1, py_1, bc); px2(fx2, fy2, en[i].st ? gold : RGB15(22, 10, 8) | BIT(15));
            int facing = d > 0.1f && ((hx * dx + hz * dz) / d) > 0.55f && d < 28.0f;
            rect(ex - 1, ez - 1, en[i].st ? 3 : 2, en[i].st ? 3 : 2, bc);
            if (facing) hframe(ex - 3, ez - 3, 7, 7, en[i].st ? (((frames >> 3) & 1) ? gold : RGB15(31, 7, 7) | BIT(15)) : RGB15(24, 12, 8) | BIT(15));
        }
        for (int g = 0; g < 4; g++) if (rhod_gr_live[g]) { float gdx = rhod_gr[g].x - px, gdz = rhod_gr[g].z - pz, gd = sqrtf(gdx * gdx + gdz * gdz), kk = k * ((gd * k > 34.0f) ? 34.0f / (gd * k) : 1.0f); int gx = cx + (int)(gdx * kk), gy = cy + (int)(gdz * kk); disc(gx, gy, 2, ((frames >> 2) & 1) ? red : gold); px2(gx, gy, RGB15(4, 4, 4) | BIT(15)); }
        rect(cx - 2, cy + 1, 5, 1, wh); rect(cx - 1, cy, 3, 1, wh); px2(cx, cy - 1, wh); px2(cx, cy, wh); }
      // under the radar: state indicator (same slice as the radar so the row never flickers) and grenade warning
      { const char *st = alertN ? (rhod_stealth ? "ALERT" : "CONTACT") : rhod_stealth ? (rhod_crouch ? "HIDDEN" : "STEALTH") : (rhod_crouch ? "CROUCH" : "CLEAR"); u16 sc2 = alertN ? red : (rhod_stealth ? bgrn : gr);
        rect(94, 134, 4, 5, sc2); f5(101, 133, st, sc2); }
      if (rhod_gr_on) { rect(88, 127, 80, 11, RGB15(16, 4, 4) | BIT(15)); hframe(88, 127, 80, 11, ((frames >> 2) & 1) ? red : gold); f5c(128, 129, "GRENADE!", ((frames >> 2) & 1) ? gold : red); }
    }
    if (hud_slice < 0 || hud_slice == 6) {
      if (hud_slice >= 0) { hud_band(61, 142, 194, 166, panel, gridc, metal); hud_band(61, 167, 196, 192, panel, gridc, metal); hud_band(197, 167, 255, 192, panel, gridc, metal); }
      // under the radar: the objective action or the last message
      if (state == ST_PLAY && veh_in) { int vt = vh_t[veh_in - 1]; rect(62, 142, 132, 18, RGB15(4, 7, 4) | BIT(15)); hframe(62, 142, 132, 18, ((frames >> 4) & 1) ? gold : bgrn); sprintf(b, "%s  %s: %s", veh_name[vt], rhod_btn_name[rhod_kc[3]], vt == 3 ? "DISMOUNT" : "EXIT"); f5c(128, 148, b, gold); }
      else if (state == ST_PLAY && veh_near >= 0) { int vt = vh_t[veh_near]; rect(62, 142, 132, 18, RGB15(4, 7, 4) | BIT(15)); hframe(62, 142, 132, 18, ((frames >> 4) & 1) ? gold : bgrn); if (vt == 3) sprintf(b, "%s: MOUNT  HORSE", rhod_btn_name[rhod_kc[3]]); else sprintf(b, "%s: DRIVE  %s", rhod_btn_name[rhod_kc[3]], veh_name[vt]); f5c(128, 148, b, bgrn); }
      else if (o && (o->kind == 1 || o->kind == 2)) { int need = o->hold > 0 ? o->hold * 6 : 60; float rr = o->radius / 8.0f + 0.5f; float dx = px - o->x / 8.0f, dz = pz - o->z / 8.0f; int near = dx * dx + dz * dz <= rr * rr;
        { char hb[24]; sprintf(hb, "HOLD %s: %s", rhod_btn_name[rhod_kc[3]], o->kind == 1 ? "PLANT" : "MARK"); f5(66, 143, near ? hb : "MOVE TO MARKER", near && rhod_hold ? gold : gr); } bar(66, 154, 100, rhod_hold, need, gold); }
      else if (msgt > 0) { char mb[40]; int k = 0; for (; k < 40 && msg[k]; k++) mb[k] = msg[k]; while (k > 0 && mb[k - 1] == ' ') k--; if (k > 21) k = 21; mb[k] = 0; f5(66, 146, mb, gold); }
      // zone 4: context bar with an aircraft icon; greyed with no strikes, lit and pulsing when ready, orange when inbound
      { int on = rhod_strikes > 0, inb = rhod_air_t > 0; rect(64, 168, 128, 20, on ? RGB15(15, 18, 9) | BIT(15) : RGB15(8, 9, 5) | BIT(15));
        hframe(64, 168, 128, 20, inb ? RGB15(31, 14, 6) | BIT(15) : on ? (((frames >> 4) & 1) ? gold : bgrn) : metal);
        icon_plane(79, 178, inb ? RGB15(31, 16, 6) | BIT(15) : on ? gold : RGB15(12, 13, 9) | BIT(15));
        if (inb) { f5(94, 170, "INBOUND", ((frames >> 2) & 1) ? RGB15(31, 16, 6) | BIT(15) : gold); f5(94, 179, "K-CAR 20MM CALL", dim); }
        else if (on) { sprintf(b, "K-CAR x%d", rhod_strikes); f5(94, 173, b, ((frames >> 4) & 1) ? gold : wh); }
        else f5(94, 173, "NO K-CAR ON CALL", dim); }
      { char *kp = b; memcpy(kp, "KILLS ", 6); kp = unum(kp + 6, rhod_kills); *kp = 0; } f5(197, 170, b, gr); { char *kp = b; memcpy(kp, "SCR ", 4); kp = unum(kp + 4, score); *kp = 0; } f5(197, 180, b, gr);
  if (rhod_cp_t > 0 && state == ST_PLAY) { f5c(128, 162, "CHECKPOINT", gold); }
  if (rhod_qte_t > 0 && state == ST_PLAY) {                              // quick-time touch prompt over the radar
        int cx = 128, cy = 94, pul = ((frames >> 2) & 7) < 4;
        disc(cx, cy, 32, RGB15(2, 4, 3) | BIT(15)); ringc(cx, cy, 32, pul ? gold : bgrn); ringc(cx, cy, pul ? 22 : 26, bgrn); ringc(cx, cy, 12, gold); disc(cx, cy, pul ? 6 : 9, gold);
        { const char *ql = rhod_qte_stage == 0 ? "TAP: DIVE!" : "TAP: MARK!"; int qw = fw5(ql); rect(cx - qw / 2 - 5, cy + 36, qw + 10, 12, RGB15(3, 5, 3) | BIT(15)); hframe(cx - qw / 2 - 5, cy + 36, qw + 10, 12, gold); f5c(cx, cy + 39, ql, wh); }
        rect(cx - 30, cy + 50, 60, 4, RGB15(6, 8, 6) | BIT(15)); rect(cx - 30, cy + 50, 60 * (rhod_qte_t > 150 ? 150 : rhod_qte_t) / 150, 4, rhod_qte_t > 45 ? gold : red);
    }
    }
    if (rhod_pause) {
        hud_card(22, 28, 212, 150, bgrn);
        if (rhod_remap) {
            text(100, 40, "CONTROLS", bgrn);
            for (int i = 0; i < 6; i++) { int y = 52 + i * 13; if (i == rhod_remap_sel) { rect(36, y - 2, 184, 11, RGB15(10, 14, 9) | BIT(15)); rect(36, y - 2, 3, 11, bgrn); }
                sprintf(b, "%s  < %s >", rhod_act_name[i], rhod_btn_name[rhod_kc[i]]); text(48, y, b, i == rhod_remap_sel ? bgrn : wh); }
            { int y = 52 + 6 * 13; if (rhod_remap_sel == 6) { rect(36, y - 2, 184, 11, RGB15(10, 14, 9) | BIT(15)); rect(36, y - 2, 3, 11, bgrn); }
                sprintf(b, "D-PAD SIDES  < %s >", rhod_turns ? "TURN" : "STRAFE"); text(48, y, b, rhod_remap_sel == 6 ? bgrn : wh); }
            f5c(128, 140, "UP/DOWN WALK  LEFT/RIGHT TURN", gold);
            text(30, 149, "UP/DOWN: ACT  L/R: CHANGE", gr); text(30, 158, "A CHANGE  B DONE  X RESET", gr);
        } else {
            rect(104, 39, 48, 12, RGB15(3, 5, 3) | BIT(15)); text(104, 42, "PAUSED", gold);
            const char *rows[4] = { "RESUME", "CONTROLS", "RESTART MISSION", "MISSION SELECT" };
            for (int i = 0; i < 4; i++) { int y = 56 + i * 15; if (i == rhod_pause_sel) { int pl = (frames >> 3) & 1; rect(38, y - 2, 180, 12, RGB15(10, 14, 9) | BIT(15)); hframe(38, y - 2, 180, 12, pl ? bgrn : grn); rect(38, y - 2, 3, 12, pl ? bgrn : gold); } text(50, y, rows[i], i == rhod_pause_sel ? (((frames >> 3) & 1) ? bgrn : gold) : wh); }
            sprintf(b, "%s FIRE  %s AIM  %s LOAD", rhod_btn_name[rhod_kc[0]], rhod_btn_name[rhod_kc[1]], rhod_btn_name[rhod_kc[2]]); f5c(128, 127, b, dim);
            sprintf(b, "%s GUN  %s USE  %s KNIFE", rhod_btn_name[rhod_kc[4]], rhod_btn_name[rhod_kc[3]], rhod_btn_name[rhod_kc[5]]); f5c(128, 137, b, dim);
            f5c(128, 151, "A SELECT  B RESUME  SEL: CROUCH", gr);
            f5c(128, 162, "FICTIONALISED - NO ENDORSEMENT", dim);
        }
    }
}

// ---------------------------------------------------------------- DS look: generated textures and prebuilt low-poly soldiers
// The Stevie3D engine way: small generated RGBA textures, and characters built once at boot from tapered prisms and
// limbs (no per-vertex trig at run time). The whole soldier is one fixed-point mesh per distance level; a frame only
// rotates and adds its vertices with integer math. Faces are 16-bit RGBA pixel art; trees are alpha billboards.
static int faceTex, faceTexAf, aTreeTex, tTopFont; static u8 topfont_buf[4 + 32 + 256 * 64 / 2];
static s16 ridge_v[24][24], mtn_v[24][18];   // hill and far mountain rings prebuilt once per segment
static void overlay_quad(float x0, float y0, float x1, float y1, u16 c);
static int make_pt4(const u16 *px, int w, int h)    // 16-colour PT tile, colour 0 clear (cheap hardware colour-key cut-out, no alpha blending)
{
    static u8 buf[4 + 32 + 64 * 32]; u8 pal[16][3]; int np = 0; buf[0] = 'P'; buf[1] = 'T'; buf[2] = 4; buf[3] = 0;
    memset(buf + 36, 0, (size_t)(w * h / 2));
    for (int i = 0; i < w * h; i++) { u16 c = px[i]; if (!(c & BIT(15))) continue; int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31, idx = -1;
        for (int k = 1; k <= np; k++) if (pal[k][0] == r && pal[k][1] == g && pal[k][2] == b) { idx = k; break; }
        if (idx < 0) { if (np < 15) { idx = ++np; pal[idx][0] = r; pal[idx][1] = g; pal[idx][2] = b; }
            else { int bd = 1 << 30, best = 1; for (int k = 1; k <= 15; k++) { int dr = pal[k][0] - r, dg = pal[k][1] - g, db = pal[k][2] - b, d = dr * dr + dg * dg + db * db; if (d < bd) { bd = d; best = k; } } idx = best; } }
        buf[36 + (i >> 1)] |= (u8)(idx << ((i & 1) * 4));
    }
    for (int k = 0; k < 16; k++) { u16 cc = 0; if (k >= 1 && k <= np) cc = pal[k][0] | pal[k][1] << 5 | pal[k][2] << 10 | BIT(15); buf[4 + k * 2] = cc & 255; buf[5 + k * 2] = cc >> 8; }
    DC_FlushRange(buf, (unsigned)(36 + w * h / 2));
    return up_pt(buf, w, h, 1);
}
static int make_pt4_idx(const u8 *idx, const u16 *pal, int w, int h)    // 16-colour PT cut-out from palette indices (0 clear) and an RGB15 palette
{
    static u8 buf[4 + 32 + 64 * 128]; u8 *px = buf + 36; memset(buf, 0, sizeof buf); buf[0] = 'P'; buf[1] = 'T'; buf[2] = 4; buf[3] = 0;
    for (int k = 1; k < 16; k++) { u16 cc = pal[k] | BIT(15); buf[4 + k * 2] = cc & 255; buf[5 + k * 2] = cc >> 8; }
    for (int i = 0; i < w * h; i++) px[i >> 1] |= (u8)(idx[i] << ((i & 1) * 4));
    DC_FlushRange(buf, (unsigned)(36 + w * h / 2));
    return up_pt(buf, w, h, 1);
}
static int make_face_wrap(int dark)    // 64x64 head wrap: 0 = white C Squadron SAS soldier, 1 = African ZANLA/ZIPRA fighter
{
    static u16 fb[64 * 64] ALIGN(4);
    int br = dark ? 14 : 30, bg = dark ? 9 : 23, bb = dark ? 6 : 19;    // base skin (dark African fighter / white SAS)
    int hr = dark ? 4 : 11, hg = dark ? 3 : 8, hb = dark ? 3 : 6;       // short hair / brows
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int r = br, g = bg, b = bb;
        if (y < 13) { r = hr; g = hg; b = hb; }                                          // hair on top
        if (y < 30 && (x < 13 || x > 50)) { r = hr + 1; g = hg + 1; b = hb + 1; }       // hair at the sides and back
        if (x < 6 || x > 57) { r = dark ? 8 : 21; g = dark ? 5 : 15; b = dark ? 4 : 12; } // back of the head, in shadow
        if (y >= 13 && y < 18 && x >= 18 && x <= 45) { r = dark ? 12 : 27; g = dark ? 8 : 20; b = dark ? 5 : 16; } // forehead shade
        if ((y == 20 || y == 21) && ((x >= 23 && x <= 29) || (x >= 34 && x <= 40))) { r = hr; g = hg; b = hb; }    // brows
        if ((y == 23 || y == 24) && ((x >= 24 && x <= 28) || (x >= 35 && x <= 39))) { r = 28; g = 26; b = 22; } // eye whites
        if (y == 23 && (x == 26 || x == 37)) { r = 4; g = 4; b = 4; }                 // pupils
        if (y == 24 && (x == 25 || x == 26 || x == 37 || x == 38)) { r = dark ? 6 : 10; g = dark ? 4 : 8; b = dark ? 4 : 7; }
        if ((x == 31 || x == 32) && y >= 22 && y <= 33) { r = dark ? 11 : 25; g = dark ? 7 : 18; b = dark ? 5 : 14; } // nose ridge
        if (y == 32 && (x == 30 || x == 33)) { r = dark ? 6 : 18; g = dark ? 4 : 12; b = dark ? 3 : 10; }             // nostrils
        if ((y == 38 || y == 39) && x >= 27 && x <= 36) { r = dark ? 7 : 17; g = dark ? 3 : 7; b = dark ? 3 : 7; }     // mouth
        if (y == 40 && x >= 28 && x <= 35) { r = dark ? 11 : 24; g = dark ? 6 : 13; b = dark ? 5 : 11; }              // lower lip
        if (y >= 43 && y <= 55 && x >= 20 && x <= 43 && ((x * 7 + y * 13) % 5) == 0) { r = dark ? 9 : 22; g = dark ? 6 : 17; b = dark ? 4 : 14; } // stubble
        if ((y == 27 || y == 28) && ((x >= 18 && x <= 22) || (x >= 41 && x <= 45))) { r = dark ? 16 : 31; g = dark ? 10 : 20; b = dark ? 7 : 17; } // cheeks
        if (y >= 18 && y <= 22 && ((x >= 21 && x <= 30) || (x >= 33 && x <= 42)) && (y <= 19 || x <= 22 || x >= 29) && (y <= 19 || x <= 34 || x >= 41)) { r = dark ? 11 : 25; g = dark ? 7 : 18; b = dark ? 5 : 14; } // eye sockets
        if ((x == 25 || x == 26 || x == 37 || x == 38) && y >= 25 && y <= 29) { r = dark ? 11 : 25; g = dark ? 7 : 18; b = dark ? 5 : 14; } // under-eye shade
        if ((y == 34 + (x & 1)) && ((x >= 23 && x <= 26) || (x >= 37 && x <= 40))) { r = dark ? 10 : 23; g = dark ? 6 : 16; b = dark ? 5 : 13; } // smile lines
        if (y >= 41 && y <= 45 && x >= 18 && x <= 45 && (x < 26 || x > 37)) { r = dark ? 10 : 23; g = dark ? 6 : 16; b = dark ? 4 : 13; } // jaw shadow
        if (y >= 56 && y <= 63) { r = dark ? 8 : 20; g = dark ? 5 : 14; b = dark ? 4 : 11; } // neck in shadow
        if ((x <= 2 || x >= 61) && y >= 20 && y <= 38) { r = dark ? 17 : 28; g = dark ? 10 : 18; b = dark ? 7 : 15; } // ear rims
        fb[y * 64 + x] = RGB15(r, g, b) | BIT(15);
    }
    return make_pt4(fb, 64, 64);
}
static void setup_look_tex(void)
{
    faceTex = make_face_wrap(0); faceTexAf = make_face_wrap(1);
    static u16 tb[64 * 64] ALIGN(4);
    memset(tb, 0, sizeof tb);
    for (int y = 22; y < 64; y++) { int hw = 1 + (y > 46 ? (y - 46) / 5 : 0); for (int x = 31 - hw; x <= 32 + hw; x++) tb[y * 64 + x] = RGB15(x < 32 ? 16 : 10, x < 32 ? 11 : 7, 5) | BIT(15); }
    for (int y = 26; y < 42; y++) { int xa = 32 - (42 - y) * 9 / 16, xb = 32 + (40 - y) * 10 / 16; for (int k = -1; k <= 1; k++) { if (xa + k >= 0 && xa + k < 64) tb[y * 64 + xa + k] = RGB15(13, 9, 5) | BIT(15); if (xb + k >= 0 && xb + k < 64) tb[y * 64 + xb + k] = RGB15(12, 8, 5) | BIT(15); } }
    for (int pass = 0; pass < 4; pass++) {
        float cx = pass == 0 ? 32.0f : pass == 1 ? 31.0f : pass == 2 ? 27.0f : 38.0f, cy = pass == 0 ? 19.0f : pass == 1 ? 17.0f : pass == 2 ? 14.0f : 16.0f;
        float rx = pass == 0 ? 29.0f : pass == 1 ? 24.0f : pass == 2 ? 16.0f : 11.0f, ry = pass == 0 ? 9.0f : pass == 1 ? 7.0f : pass == 2 ? 4.0f : 5.0f;
        int r = pass == 0 ? 7 : pass == 1 ? 10 : pass == 2 ? 14 : 12, g = pass == 0 ? 12 : pass == 1 ? 16 : pass == 2 ? 21 : 19, b = pass == 0 ? 5 : pass == 1 ? 7 : pass == 2 ? 9 : 8;
        for (int y = 0; y < 34; y++) for (int x = 0; x < 64; x++) { float dx = (x - cx) / rx, dy = (y - cy) / ry; float q = dx * dx + dy * dy; if (q > 1.0f) continue; if (pass == 0 && q > 0.82f && ((x * 7 + y * 13) & 3) == 0) continue; tb[y * 64 + x] = RGB15(r, g, b) | BIT(15); }
    }
    for (int x = 8; x < 56; x++) for (int y = 22; y < 27; y++) { int dx = x - 32; if ((dx * dx) / 576 + ((y - 24) * (y - 24)) / 9 <= 1 && tb[y * 64 + x]) tb[y * 64 + x] = shade(tb[y * 64 + x], 22); }
    aTreeTex = make_pt4(tb, 64, 64);
    tTreeCut = make_pt4_idx(fol_tree_px, fol_tree_pal, FOL_TREE_W, FOL_TREE_H);
    tBushCut = make_pt4_idx(fol_bush_px, fol_bush_pal, FOL_BUSH_W, FOL_BUSH_H);
    tKnifeCut = make_pt4_idx(fol_knife_px, fol_knife_pal, FOL_KNIFE_W, FOL_KNIFE_H);
    glBindTexture(0, 0);
}

// ---- C Squadron soldiers built the ICW way: smooth-shaded lathed body segments with hardware normals, a 64x64
// face-wrap head and bush hat, lit by the two hardware lights, with dark outline silhouettes. Every part is recorded
// once into a display list; a frame only sets a matrix and calls four lists per soldier, so the GPU does the
// transforms, lighting and shading. Near (8 sides) and far (5 sides) lists are baked per enemy type.
typedef struct { float y, rx, rz, oz; } Ring;
static int sm_lod;
static void sm_lathe_at(const Ring *r, int n, u16 col, float cx, float cz)
{
    int SEG = sm_lod == 0 ? 6 : sm_lod == 1 ? 4 : 3;
    mat_col(col);
    RBegin(GL_QUADS);
    for (int i = 0; i < n - 1; i++)
        for (int s = 0; s < SEG; s++) {
            float a0 = s * 6.2832f / SEG, a1 = (s + 1) * 6.2832f / SEG;
            float s0 = sinf(a0), c0 = cosf(a0), s1 = sinf(a1), c1 = cosf(a1);
            RNM(s0, 0.0f, c0); RV(floattov16((cx + s0 * r[i].rx) * SC), floattov16(r[i].y * SC), floattov16((cz + r[i].oz + c0 * r[i].rz) * SC));
            RNM(s1, 0.0f, c1); RV(floattov16((cx + s1 * r[i].rx) * SC), floattov16(r[i].y * SC), floattov16((cz + r[i].oz + c1 * r[i].rz) * SC));
            RNM(s1, 0.0f, c1); RV(floattov16((cx + s1 * r[i + 1].rx) * SC), floattov16(r[i + 1].y * SC), floattov16((cz + r[i + 1].oz + c1 * r[i + 1].rz) * SC));
            RNM(s0, 0.0f, c0); RV(floattov16((cx + s0 * r[i + 1].rx) * SC), floattov16(r[i + 1].y * SC), floattov16((cz + r[i + 1].oz + c0 * r[i + 1].rz) * SC));
        }
    REnd();
}
static void sm_lathe(const Ring *r, int n, u16 col) { sm_lathe_at(r, n, col, 0.0f, 0.0f); }
static void sm_lbox(float x0, float y0, float z0, float x1, float y1, float z1, u16 col)
{
    mat_col(col); RBegin(GL_QUADS);
    RNM(0, 0.99f, 0); RV(floattov16(x0 * SC), floattov16(y1 * SC), floattov16(z0 * SC)); RV(floattov16(x1 * SC), floattov16(y1 * SC), floattov16(z0 * SC)); RV(floattov16(x1 * SC), floattov16(y1 * SC), floattov16(z1 * SC)); RV(floattov16(x0 * SC), floattov16(y1 * SC), floattov16(z1 * SC));
    RNM(0, 0, 0.99f); RV(floattov16(x0 * SC), floattov16(y0 * SC), floattov16(z1 * SC)); RV(floattov16(x1 * SC), floattov16(y0 * SC), floattov16(z1 * SC)); RV(floattov16(x1 * SC), floattov16(y1 * SC), floattov16(z1 * SC)); RV(floattov16(x0 * SC), floattov16(y1 * SC), floattov16(z1 * SC));
    if (sm_lod == 0) RNM(0, 0, -0.99f); RV(floattov16(x0 * SC), floattov16(y0 * SC), floattov16(z0 * SC)); RV(floattov16(x1 * SC), floattov16(y0 * SC), floattov16(z0 * SC)); RV(floattov16(x1 * SC), floattov16(y1 * SC), floattov16(z0 * SC)); RV(floattov16(x0 * SC), floattov16(y1 * SC), floattov16(z0 * SC));
    RNM(-0.99f, 0, 0); RV(floattov16(x0 * SC), floattov16(y0 * SC), floattov16(z0 * SC)); RV(floattov16(x0 * SC), floattov16(y0 * SC), floattov16(z1 * SC)); RV(floattov16(x0 * SC), floattov16(y1 * SC), floattov16(z1 * SC)); RV(floattov16(x0 * SC), floattov16(y1 * SC), floattov16(z0 * SC));
    RNM(0.99f, 0, 0); RV(floattov16(x1 * SC), floattov16(y0 * SC), floattov16(z0 * SC)); RV(floattov16(x1 * SC), floattov16(y0 * SC), floattov16(z1 * SC)); RV(floattov16(x1 * SC), floattov16(y1 * SC), floattov16(z1 * SC)); RV(floattov16(x1 * SC), floattov16(y1 * SC), floattov16(z0 * SC));
    REnd();
}
static void sm_head(float y0, int tex)
{
    const int SEG = sm_lod == 0 ? 6 : sm_lod == 1 ? 4 : 4, RING = sm_lod == 0 ? 3 : sm_lod == 1 ? 2 : 2;
    const float H = 0.252f, RX = 0.090f, RZ = 0.098f;   // slimmer, slightly shorter skull so the face plate sits on it cleanly
    RB(tex);
    mat_col(RGB15(31, 31, 31));
    RBegin(GL_QUADS);
    for (int r = 0; r < RING; r++) {
        float ya = H * r / RING, yb = H * (r + 1) / RING;
        float ta = (ya - 0.135f) / 0.145f, tb = (yb - 0.135f) / 0.145f;
        float ka = 1.0f - ta * ta, kb = 1.0f - tb * tb; if (ka < 0.06f) ka = 0.06f; if (kb < 0.06f) kb = 0.06f; ka = sqrtf(ka); kb = sqrtf(kb);
        for (int s = 0; s < SEG; s++) {
            float a0 = (s / (float)SEG) * 6.2832f - 3.1416f, a1 = ((s + 1) / (float)SEG) * 6.2832f - 3.1416f;
            float sa0 = sinf(a0), ca0 = cosf(a0), sa1 = sinf(a1), ca1 = cosf(a1);
            int u0 = s * 1024 / SEG, u1 = (s + 1) * 1024 / SEG;
            int v0 = (int)((1.0f - ya / H) * 1024.0f), v1 = (int)((1.0f - yb / H) * 1024.0f);
            RNM(sa0 * 0.9f, (ya - 0.135f) * 3.0f, ca0 * 0.9f); RT(u0, v0); RV(floattov16(sa0 * RX * ka * SC), floattov16((y0 + ya) * SC), floattov16((ca0 * RZ * ka + 0.01f) * SC));
            RNM(sa1 * 0.9f, (ya - 0.135f) * 3.0f, ca1 * 0.9f); RT(u1, v0); RV(floattov16(sa1 * RX * ka * SC), floattov16((y0 + ya) * SC), floattov16((ca1 * RZ * ka + 0.01f) * SC));
            RNM(sa1 * 0.9f, (yb - 0.135f) * 3.0f, ca1 * 0.9f); RT(u1, v1); RV(floattov16(sa1 * RX * kb * SC), floattov16((y0 + yb) * SC), floattov16((ca1 * RZ * kb + 0.01f) * SC));
            RNM(sa0 * 0.9f, (yb - 0.135f) * 3.0f, ca0 * 0.9f); RT(u0, v1); RV(floattov16(sa0 * RX * kb * SC), floattov16((y0 + yb) * SC), floattov16((ca0 * RZ * kb + 0.01f) * SC));
        }
    }
    REnd(); RB(0);
}
typedef struct { u16 tunic, trou, hat, skin, web, pack, boot, steel, wood; u8 cap, afr; } SPal;   // cap 1 = soft cap with peak, afr 1 = African fighter face wrap
static const SPal spal[5] = {
    // 0 ZANLA militia (Mozambique): faded olive-green cotton, bush hat, dark African skin
    { RGB15(15, 16, 10), RGB15(13, 13, 8), RGB15(18, 17, 10), RGB15(14, 9, 6), RGB15(9, 8, 5), RGB15(12, 10, 6), RGB15(7, 6, 4), RGB15(8, 9, 10), RGB15(12, 7, 4), 0, 1 },
    // 1 ZANLA gunner (Mozambique): brown-khaki cotton, soft cap, drum-fed gun
    { RGB15(18, 14, 9), RGB15(13, 10, 6), RGB15(14, 12, 7), RGB15(14, 9, 6), RGB15(10, 8, 5), RGB15(14, 11, 7), RGB15(6, 5, 4), RGB15(9, 9, 10), RGB15(11, 7, 4), 1, 1 },
    // 2 ZIPRA marksman (Zambia): light khaki uniform, bush hat, dark African skin
    { RGB15(21, 19, 13), RGB15(14, 12, 8), RGB15(21, 19, 13), RGB15(14, 9, 6), RGB15(11, 10, 7), RGB15(15, 13, 9), RGB15(7, 6, 4), RGB15(8, 9, 10), RGB15(13, 8, 5), 0, 1 },
    // 3 ZIPRA commander (Zambia): brown-khaki tunic, cap, cross strap
    { RGB15(20, 16, 10), RGB15(14, 11, 7), RGB15(16, 13, 8), RGB15(13, 8, 6), RGB15(9, 8, 5), RGB15(10, 9, 6), RGB15(6, 5, 4), RGB15(10, 10, 9), RGB15(12, 8, 5), 1, 1 },
    // 4 C Squadron SAS (Rhodesia): white soldiers, olive-green jungle fatigues, bush hat, webbing and boots
    { RGB15(11, 14, 8), RGB15(10, 12, 7), RGB15(17, 16, 10), RGB15(30, 23, 19), RGB15(8, 9, 6), RGB15(10, 11, 7), RGB15(5, 5, 4), RGB15(8, 9, 10), RGB15(12, 7, 4), 0, 0 },
};
static void build_soldier_dl(void)
{
    rec_pool(sd_pool, SD_POOL_W); sd_pool_used = 0;
    for (int ty = 0; ty < 5; ty++) for (sm_lod = 0; sm_lod < 3; sm_lod++) {
        const SPal *p = &spal[ty];
        rec_begin();
        { static const Ring R[5] = { { 0.88f, 0.100f, 0.105f, 0.0f }, { 0.84f, 0.108f, 0.114f, 0.0f }, { 0.50f, 0.098f, 0.104f, 0.005f }, { 0.44f, 0.086f, 0.092f, 0.005f }, { 0.12f, 0.076f, 0.084f, 0.0f } };
          static const Ring R4[4] = { { 0.88f, 0.100f, 0.105f, 0.0f }, { 0.84f, 0.108f, 0.114f, 0.0f }, { 0.46f, 0.094f, 0.100f, 0.004f }, { 0.10f, 0.078f, 0.086f, 0.0f } };
          static const Ring F[3] = { { 0.88f, 0.100f, 0.105f, 0.0f }, { 0.46f, 0.092f, 0.098f, 0.004f }, { 0.10f, 0.078f, 0.086f, 0.0f } };
          if (sm_lod == 0) sm_lathe(R, 5, p->trou); else if (sm_lod == 1) sm_lathe(R4, 4, p->trou); else sm_lathe(F, 3, p->trou); }
        sm_lbox(-0.085f, 0.0f, -0.065f, 0.085f, 0.11f, 0.13f, p->boot);
        if (sm_lod == 0) sm_lbox(-0.10f, 0.0f, 0.05f, 0.10f, 0.09f, 0.25f, p->boot);
        sdl[ty][sm_lod][SMP_LEG] = rec_end();
        rec_begin();
        { static const Ring T[6] = { { 0.86f, 0.175f, 0.112f, 0.0f }, { 0.94f, 0.190f, 0.122f, 0.004f }, { 1.08f, 0.205f, 0.130f, 0.008f }, { 1.26f, 0.238f, 0.140f, 0.006f }, { 1.40f, 0.246f, 0.132f, 0.0f }, { 1.46f, 0.135f, 0.095f, 0.0f } };
          static const Ring T2[4] = { { 0.86f, 0.175f, 0.112f, 0.0f }, { 1.02f, 0.205f, 0.130f, 0.008f }, { 1.26f, 0.236f, 0.140f, 0.006f }, { 1.44f, 0.150f, 0.100f, 0.0f } };
          static const Ring T3[3] = { { 0.86f, 0.175f, 0.112f, 0.0f }, { 1.04f, 0.205f, 0.130f, 0.008f }, { 1.44f, 0.150f, 0.100f, 0.0f } };
          if (sm_lod == 0) sm_lathe(T, 6, p->tunic); else if (sm_lod == 1) sm_lathe(T2, 4, p->tunic); else sm_lathe(T3, 3, p->tunic);
          static const Ring B[2] = { { 0.90f, 0.196f, 0.128f, 0.002f }, { 0.97f, 0.196f, 0.128f, 0.002f } };
          if (sm_lod == 0) sm_lathe(B, 2, p->web); }
        if (sm_lod == 2) {      // far LOD: arms and rifle stay baked into the torso like a statue
            static const Ring RUA[3] = { { 1.40f, 0.068f, 0.072f, 0.0f }, { 1.24f, 0.070f, 0.074f, 0.0f }, { 1.06f, 0.060f, 0.064f, 0.0f } };
            static const Ring LUA[3] = { { 1.40f, 0.068f, 0.072f, 0.0f }, { 1.24f, 0.070f, 0.074f, 0.0f }, { 1.10f, 0.060f, 0.064f, 0.0f } };
            sm_lathe_at(RUA, 3, p->tunic, 0.255f, 0.0f); sm_lathe_at(LUA, 3, p->tunic, -0.255f, 0.0f);
            sm_lbox(-0.030f, 1.075f, 0.10f, 0.030f, 1.145f, 0.94f, p->steel); sm_lbox(-0.040f, 1.045f, -0.10f, 0.040f, 1.150f, 0.30f, p->wood);
        } else {
            if (sm_lod == 0) { sm_lbox(-0.17f, 1.02f, 0.125f, -0.03f, 1.17f, 0.185f, p->web); sm_lbox(0.03f, 1.02f, 0.125f, 0.17f, 1.17f, 0.185f, p->web); sm_lbox(-0.05f, 1.44f, 0.02f, 0.05f, 1.50f, 0.10f, p->web); }
            sm_lbox(-0.17f, 1.04f, -0.23f, 0.17f, 1.31f, -0.115f, p->pack);
        }
        sdl[ty][sm_lod][SMP_TORSO] = rec_end();
        if (sm_lod < 2) {       // near and mid LOD: both arms, hands and the type's own rifle in one list that pivots at the shoulders
            rec_begin();
            { static const Ring RUA[3] = { { 1.40f, 0.068f, 0.072f, 0.0f }, { 1.24f, 0.070f, 0.074f, 0.0f }, { 1.06f, 0.060f, 0.064f, 0.0f } };
              static const Ring LUA[3] = { { 1.40f, 0.068f, 0.072f, 0.0f }, { 1.24f, 0.070f, 0.074f, 0.0f }, { 1.10f, 0.060f, 0.064f, 0.0f } };
              if (sm_lod == 0) { sm_lathe_at(RUA, 3, p->tunic, 0.255f, 0.0f); sm_lathe_at(LUA, 3, p->tunic, -0.255f, 0.0f); }
              else { static const Ring RUA2[2] = { { 1.40f, 0.068f, 0.072f, 0.0f }, { 1.06f, 0.060f, 0.064f, 0.0f } }, LUA2[2] = { { 1.40f, 0.068f, 0.072f, 0.0f }, { 1.10f, 0.060f, 0.064f, 0.0f } };
                  sm_lathe_at(RUA2, 2, p->tunic, 0.255f, 0.0f); sm_lathe_at(LUA2, 2, p->tunic, -0.255f, 0.0f); } }
            if (ty == 0) {          // AK: wooden stock and fore-end, steel barrel, curved magazine
                sm_lbox(-0.040f, 1.045f, -0.12f, 0.040f, 1.150f, 0.28f, p->wood);
                sm_lbox(-0.026f, 1.160f, 0.28f, 0.026f, 1.205f, 0.58f, p->wood);
                sm_lbox(-0.022f, 1.100f, 0.20f, 0.022f, 1.165f, 0.90f, p->steel);
                if (sm_lod == 0) sm_lbox(-0.020f, 1.120f, 0.90f, 0.020f, 1.160f, 0.99f, p->steel);
                sm_lbox(-0.024f, 0.930f, 0.34f, 0.024f, 1.060f, 0.44f, p->steel);
                sm_lbox(-0.022f, 0.890f, 0.38f, 0.022f, 0.940f, 0.49f, p->steel);
            } else if (ty == 1) {   // drum-fed gun: heavier barrel, big drum magazine, wood butt
                sm_lbox(-0.042f, 1.040f, -0.12f, 0.042f, 1.155f, 0.26f, p->wood);
                sm_lbox(-0.026f, 1.100f, 0.26f, 0.026f, 1.170f, 0.94f, p->steel);
                sm_lbox(-0.018f, 1.125f, 0.94f, 0.018f, 1.165f, 1.04f, p->steel);
                sm_lbox(-0.070f, 0.900f, 0.36f, 0.070f, 1.060f, 0.52f, p->steel);
                sm_lbox(-0.080f, 0.915f, 0.40f, 0.080f, 1.045f, 0.48f, p->web);
                if (sm_lod == 0) sm_lbox(-0.014f, 1.170f, 0.50f, 0.014f, 1.195f, 0.70f, p->steel);
            } else if (ty == 2) {   // marksman's long scoped rifle: slim barrel, wood stock, scope on top
                sm_lbox(-0.038f, 1.045f, -0.14f, 0.038f, 1.150f, 0.36f, p->wood);
                sm_lbox(-0.022f, 1.115f, 0.36f, 0.022f, 1.160f, 1.14f, p->steel);
                sm_lbox(-0.016f, 1.130f, 1.14f, 0.016f, 1.160f, 1.20f, p->steel);
                if (sm_lod == 0) sm_lbox(-0.030f, 1.190f, 0.30f, 0.030f, 1.245f, 0.68f, p->steel);
                if (sm_lod == 0) sm_lbox(-0.040f, 1.200f, 0.28f, 0.040f, 1.235f, 0.34f, p->web);
                if (sm_lod == 0) sm_lbox(-0.040f, 1.200f, 0.64f, 0.040f, 1.235f, 0.70f, p->web);
            } else if (ty == 3) {   // SMG: stubby barrel, straight magazine, wire stock
                sm_lbox(-0.038f, 1.050f, -0.08f, 0.038f, 1.150f, 0.22f, p->steel);
                sm_lbox(-0.026f, 1.115f, 0.22f, 0.026f, 1.170f, 0.54f, p->steel);
                sm_lbox(-0.016f, 1.130f, 0.54f, 0.016f, 1.165f, 0.60f, p->steel);
                sm_lbox(-0.022f, 0.960f, 0.30f, 0.022f, 1.080f, 0.39f, p->steel);
                if (sm_lod == 0) sm_lbox(-0.010f, 1.080f, 0.12f, 0.010f, 1.140f, 0.30f, p->web);
            } else {                // R1 / SLR: wood fore-end and butt, long barrel, flash hider
                sm_lbox(-0.040f, 1.045f, -0.14f, 0.040f, 1.155f, 0.32f, p->wood);
                sm_lbox(-0.032f, 1.110f, 0.32f, 0.032f, 1.175f, 0.62f, p->wood);
                sm_lbox(-0.020f, 1.120f, 0.62f, 0.020f, 1.165f, 1.12f, p->steel);
                if (sm_lod == 0) sm_lbox(-0.024f, 1.115f, 1.12f, 0.024f, 1.175f, 1.20f, p->steel);
                if (sm_lod == 0) sm_lbox(-0.012f, 1.170f, 0.50f, 0.012f, 1.195f, 0.60f, p->web);
            }
            if (sm_lod == 0) { sm_lbox(0.015f, 1.035f, 0.18f, 0.085f, 1.140f, 0.28f, p->skin); sm_lbox(-0.085f, 1.045f, 0.42f, -0.010f, 1.130f, 0.54f, p->skin); }
            sdl[ty][sm_lod][SMP_ARM] = rec_end();
        }
        rec_begin();
        if (sm_lod == 0) { static const Ring NK[2] = { { 1.42f, 0.060f, 0.058f, 0.01f }, { 1.52f, 0.055f, 0.054f, 0.012f } };
          sm_lathe(NK, 2, p->skin); }
        sm_head(1.50f, p->afr ? faceTexAf : faceTex);
        { static const Ring BR[4] = { { 1.735f, 0.112f, 0.114f, 0.006f }, { 1.715f, 0.235f, 0.250f, 0.018f }, { 1.700f, 0.300f, 0.315f, 0.024f }, { 1.718f, 0.130f, 0.132f, 0.008f } };
          static const Ring CR[3] = { { 1.715f, 0.132f, 0.134f, 0.008f }, { 1.800f, 0.124f, 0.126f, 0.002f }, { 1.840f, 0.060f, 0.062f, -0.005f } };
          static const Ring BR2[2] = { { 1.735f, 0.112f, 0.114f, 0.006f }, { 1.700f, 0.300f, 0.315f, 0.024f } };
          static const Ring CR2[2] = { { 1.715f, 0.132f, 0.134f, 0.008f }, { 1.830f, 0.070f, 0.072f, -0.005f } };
          static const Ring CP[3] = { { 1.700f, 0.135f, 0.138f, 0.006f }, { 1.765f, 0.150f, 0.155f, 0.006f }, { 1.835f, 0.105f, 0.110f, 0.0f } };
          static const Ring CP2[2] = { { 1.700f, 0.135f, 0.138f, 0.006f }, { 1.830f, 0.115f, 0.120f, 0.0f } };
          if (p->cap) { if (sm_lod == 0) { sm_lathe(CP, 3, p->hat); sm_lbox(-0.095f, 1.700f, 0.105f, 0.095f, 1.725f, 0.235f, p->hat); } else sm_lathe(CP2, 2, p->hat); }
          else if (sm_lod == 0) { sm_lathe(BR, 4, p->hat); sm_lathe(CR, 3, p->hat); } else { sm_lathe(BR2, 2, p->hat); sm_lathe(CR2, 2, p->hat); } }
        sdl[ty][sm_lod][SMP_HEAD] = rec_end();
    }
    rec_pool(rhod_pool, RHOD_POOL_W);
}
// ---- low-poly scenery models (acacia, round hut, tent, kopje rock, watchtower, truck, bush). Built once at boot as GPU
// display lists with hardware normals, the two lights and 128x128 tile textures; a frame only places each instance.
static void rv3(float x, float y, float z) { RV(floattov16(x * SC), floattov16(y * SC), floattov16(z * SC)); }
static void rn3(float x, float y, float z) { RNM(x, y, z); }
static void mdl_mat(u16 c) { mat_col(shade(c | BIT(15), 18)); }
static void mdl_band(float cx, float cz, float y0, float r0, float y1, float r1, int seg, u16 col, int tid, int urep, int v0, int v1, float amp, int seed)
{
    if (seg > 6) seg = 6;
    float dr = r1 - r0, dy = y1 - y0, nl = sqrtf(dy * dy + dr * dr); if (nl < 1e-4f) nl = 1.0f;
    float nr = dy / nl, ny = -dr / nl;
    if (tid >= 0 && tid < 8 && rTexT[tid]) RB(rTexT[tid]); else RB(0);
    mdl_mat(col); RBegin(GL_QUADS);
    for (int s = 0; s < seg; s++) {
        float a0 = s * 6.2831853f / seg, a1 = (s + 1) * 6.2831853f / seg;
        float j0 = 1.0f + amp * fast_sinf((float)seed + s * 1.9f), j1 = 1.0f + amp * fast_sinf((float)seed + (s + 1) * 1.9f);
        float sn0 = fast_sinf(a0), cs0 = fast_cosf(a0), sn1 = fast_sinf(a1), cs1 = fast_cosf(a1);
        int u0 = s * 2048 * urep / seg, u1 = (s + 1) * 2048 * urep / seg;
        rn3(sn0 * nr, ny, cs0 * nr); RT(u0, v0); rv3(cx + sn0 * r0 * j0, y0, cz + cs0 * r0 * j0);
        rn3(sn1 * nr, ny, cs1 * nr); RT(u1, v0); rv3(cx + sn1 * r0 * j1, y0, cz + cs1 * r0 * j1);
        rn3(sn1 * nr, ny, cs1 * nr); RT(u1, v1); rv3(cx + sn1 * r1 * j1, y1, cz + cs1 * r1 * j1);
        rn3(sn0 * nr, ny, cs0 * nr); RT(u0, v1); rv3(cx + sn0 * r1 * j0, y1, cz + cs0 * r1 * j0);
    }
    REnd();
}
static void mdl_disc(float cx, float y, float cz, float r, int seg, u16 col, int tid)
{
    if (seg > 6) seg = 6;
    if (tid >= 0 && tid < 8 && rTexT[tid]) RB(rTexT[tid]); else RB(0);
    mdl_mat(col); RBegin(GL_TRIANGLES);
    for (int s = 0; s < seg; s++) { float a0 = s * 6.2831853f / seg, a1 = (s + 1) * 6.2831853f / seg;
        rn3(0, 1, 0); RT(1024, 1024); rv3(cx, y, cz);
        RT(0, 0); rv3(cx + fast_sinf(a1) * r, y, cz + fast_cosf(a1) * r);
        RT(2048, 0); rv3(cx + fast_sinf(a0) * r, y, cz + fast_cosf(a0) * r); }
    REnd();
}
static void mdl_tube(float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1, int seg, u16 col)
{
    if (seg > 6) seg = 6;
    float ux = x1 - x0, uy = y1 - y0, uz = z1 - z0, l = sqrtf(ux * ux + uy * uy + uz * uz); if (l < 1e-4f) return; ux /= l; uy /= l; uz /= l;
    float sx = 0, sy = 1, sz = 0; if (fabsf(uy) > 0.9f) { sx = 1; sy = 0; }
    float px = uy * sz - uz * sy, py = uz * sx - ux * sz, pz = ux * sy - uy * sx, pl = sqrtf(px * px + py * py + pz * pz); if (pl < 1e-5f) return; px /= pl; py /= pl; pz /= pl;
    float qx = uy * pz - uz * py, qy = uz * px - ux * pz, qz = ux * py - uy * px;
    RB(0); mdl_mat(col); RBegin(GL_QUADS);
    for (int i = 0; i < seg; i++) {
        float a0 = i * 6.2831853f / seg, a1 = (i + 1) * 6.2831853f / seg, ca0 = fast_cosf(a0), sa0 = fast_sinf(a0), ca1 = fast_cosf(a1), sa1 = fast_sinf(a1);
        float d0x = px * ca0 + qx * sa0, d0y = py * ca0 + qy * sa0, d0z = pz * ca0 + qz * sa0;
        float d1x = px * ca1 + qx * sa1, d1y = py * ca1 + qy * sa1, d1z = pz * ca1 + qz * sa1;
        rn3(d0x, d0y, d0z); rv3(x0 + d0x * r0, y0 + d0y * r0, z0 + d0z * r0);
        rn3(d1x, d1y, d1z); rv3(x0 + d1x * r0, y0 + d1y * r0, z0 + d1z * r0);
        rn3(d1x, d1y, d1z); rv3(x1 + d1x * r1, y1 + d1y * r1, z1 + d1z * r1);
        rn3(d0x, d0y, d0z); rv3(x1 + d0x * r1, y1 + d0y * r1, z1 + d0z * r1);
    }
    REnd();
}
static void mdl_quad(float x0, float y0, float z0, float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3, u16 col, float nx, float ny, float nz)
{
    RB(0); mdl_mat(col); RBegin(GL_QUADS); rn3(nx, ny, nz); rv3(x0, y0, z0); rv3(x1, y1, z1); rv3(x2, y2, z2); rv3(x3, y3, z3); REnd();
}
static void mdl_tri(float x0, float y0, float z0, float x1, float y1, float z1, float x2, float y2, float z2, u16 col, float nx, float ny, float nz)
{
    RB(0); mdl_mat(col); RBegin(GL_TRIANGLES); rn3(nx, ny, nz); rv3(x0, y0, z0); rv3(x1, y1, z1); rv3(x2, y2, z2); REnd();
}
static void mdl_box(float x0, float y0, float z0, float x1, float y1, float z1, u16 col)
{
    mdl_quad(x0, y1, z0, x0, y1, z1, x1, y1, z1, x1, y1, z0, col, 0, 1, 0);
    mdl_quad(x0, y0, z1, x1, y0, z1, x1, y1, z1, x0, y1, z1, col, 0, 0, 1);
    mdl_quad(x0, y0, z0, x0, y1, z0, x1, y1, z0, x1, y0, z0, col, 0, 0, -1);
    mdl_quad(x0, y0, z1, x0, y0, z0, x0, y1, z0, x0, y1, z1, col, -1, 0, 0);
    mdl_quad(x1, y0, z0, x1, y0, z1, x1, y1, z1, x1, y1, z0, col, 1, 0, 0);
    mdl_quad(x0, y0, z0, x1, y0, z0, x1, y0, z1, x0, y0, z1, col, 0, -1, 0);
}
static void mdl_boxm(float x0, float y0, float z0, float x1, float y1, float z1, u16 col)   // box with any corner order
{
    float t; if (x0 > x1) { t = x0; x0 = x1; x1 = t; } if (y0 > y1) { t = y0; y0 = y1; y1 = t; } if (z0 > z1) { t = z0; z0 = z1; z1 = t; }
    mdl_box(x0, y0, z0, x1, y1, z1, col);
}
static void mdl_wheel(float x, float y, float z, float sx, float r, float w, u16 ty, u16 hub)
{
    mdl_tube(x - sx * w * 0.5f, y, z, x + sx * w * 0.5f, y, z, r, r, 9, ty);
    mdl_tube(x + sx * w * 0.5f, y, z, x + sx * (w * 0.5f + 0.05f), y, z, r * 0.44f, r * 0.38f, 7, hub);
}
// 7 Land Rover (forward +z): chassis, bonnet with grille and lights, wings, cab with glass, canvas tilt, spare wheel, 4 wheels, bumper, whip aerial
static void mdl_rover(void)
{
    u16 ol = RGB15(13, 17, 10), ol2 = RGB15(8, 11, 7), cnv = RGB15(20, 19, 14), gl = RGB15(4, 7, 10), ty = RGB15(5, 5, 5), st = RGB15(15, 16, 17), lt = RGB15(31, 29, 21), rd = RGB15(24, 6, 4);
    mdl_boxm(-0.80f, 0.46f, -2.05f, 0.80f, 0.78f, 2.10f, ol2);
    mdl_boxm(-0.76f, 0.78f, 1.15f, 0.76f, 1.10f, 2.18f, ol);
    mdl_boxm(-0.70f, 1.10f, 1.50f, 0.70f, 1.14f, 2.14f, ol2);
    mdl_quad(-0.52f, 0.82f, 2.185f, 0.52f, 0.82f, 2.185f, 0.52f, 1.07f, 2.185f, -0.52f, 1.07f, 2.185f, ty, 0, 0, 1);
    for (int s = -1; s <= 1; s += 2) {
        mdl_tube(s * 0.58f, 0.97f, 2.16f, s * 0.58f, 0.97f, 2.23f, 0.115f, 0.115f, 8, lt);
        mdl_tube(s * 0.58f, 0.97f, 2.22f, s * 0.58f, 0.97f, 2.25f, 0.06f, 0.055f, 7, RGB15(31, 31, 31));
        mdl_boxm(s * 0.74f, 0.94f, 1.00f, s * 0.98f, 1.12f, 2.08f, ol);
        mdl_boxm(s * 0.64f, 0.92f, -2.16f, s * 0.80f, 1.04f, -2.08f, rd);
    }
    mdl_boxm(-0.93f, 0.58f, 2.18f, 0.93f, 0.72f, 2.30f, st);
    mdl_boxm(-0.80f, 0.78f, 0.22f, 0.80f, 1.58f, 1.15f, ol);
    mdl_quad(-0.72f, 1.14f, 1.155f, 0.72f, 1.14f, 1.155f, 0.72f, 1.54f, 1.155f, -0.72f, 1.54f, 1.155f, gl, 0, 0, 1);
    for (int s = -1; s <= 1; s += 2) mdl_quad(s * 0.806f, 1.14f, 0.98f, s * 0.806f, 1.14f, 0.32f, s * 0.806f, 1.52f, 0.32f, s * 0.806f, 1.52f, 0.98f, gl, s, 0, 0);
    mdl_boxm(-0.82f, 1.56f, -2.00f, 0.82f, 1.88f, 0.30f, cnv);
    for (int k = 0; k < 4; k++) { float hz = -1.8f + k * 0.7f; mdl_tube(-0.84f, 1.87f, hz, 0.84f, 1.87f, hz, 0.05f, 0.05f, 5, shade(cnv, 24)); }
    mdl_boxm(-0.82f, 0.78f, -2.12f, 0.82f, 1.56f, -2.00f, ol);
    mdl_tube(-0.05f, 1.16f, -2.10f, -0.05f, 1.16f, -2.27f, 0.34f, 0.34f, 9, ty);
    mdl_tube(-0.05f, 1.16f, -2.26f, -0.05f, 1.16f, -2.31f, 0.15f, 0.14f, 7, st);
    mdl_boxm(-0.90f, 0.54f, -2.26f, 0.90f, 0.68f, -2.12f, st);
    for (int sz = -1; sz <= 1; sz += 2) for (int s = -1; s <= 1; s += 2) {
        float wz = sz * 1.42f; mdl_wheel(s * 0.78f, 0.38f, wz, s, 0.38f, 0.26f, ty, st);
        mdl_boxm(s * 0.72f, 0.72f, wz - 0.52f, s * 1.03f, 0.94f, wz + 0.52f, ol2);
    }
    mdl_tube(-0.78f, 1.10f, 1.20f, -0.88f, 2.55f, 0.75f, 0.018f, 0.012f, 4, ty);
}
// 8 Alouette III (forward +z): skids, lathed fuselage, glazed canopy and nose, engine cowling, tail boom, fin, stabiliser, mast
static void mdl_heli(void)
{
    u16 ol = RGB15(13, 17, 10), ol2 = RGB15(8, 11, 7), gl = RGB15(4, 9, 14), dk = RGB15(5, 6, 5), st = RGB15(14, 15, 16);
    for (int s = -1; s <= 1; s += 2) { float x = s * 0.68f;
        mdl_tube(x, 0.08f, -1.25f, x, 0.08f, 1.05f, 0.065f, 0.065f, 6, dk);
        mdl_tube(x, 0.08f, 1.05f, x, 0.32f, 1.70f, 0.065f, 0.05f, 6, dk);
        mdl_tube(x, 0.08f, -0.55f, s * 0.40f, 0.72f, -0.55f, 0.045f, 0.045f, 5, dk);
        mdl_tube(x, 0.08f, 0.55f, s * 0.40f, 0.72f, 0.55f, 0.045f, 0.045f, 5, dk);
    }
    mdl_tube(0, 1.22f, -1.35f, 0, 1.25f, -0.35f, 0.32f, 0.62f, 10, ol2);
    mdl_tube(0, 1.25f, -0.35f, 0, 1.22f, 0.92f, 0.62f, 0.66f, 10, ol);
    mdl_tube(0, 1.56f, 0.05f, 0, 1.45f, 1.15f, 0.42f, 0.46f, 8, gl);
    mdl_tube(0, 1.20f, 0.92f, 0, 1.04f, 1.92f, 0.62f, 0.22f, 10, gl);
    mdl_tube(0, 1.04f, 1.92f, 0, 1.02f, 2.03f, 0.14f, 0.06f, 6, ol2);
    mdl_tube(0, 1.86f, -1.15f, 0, 1.86f, 0.15f, 0.30f, 0.34f, 8, ol2);
    mdl_tube(0, 1.30f, -1.35f, 0, 1.44f, -4.55f, 0.26f, 0.09f, 7, ol);
    mdl_boxm(-0.045f, 1.32f, -4.92f, 0.045f, 1.98f, -4.20f, ol2);
    mdl_boxm(-0.62f, 1.52f, -4.64f, 0.62f, 1.58f, -4.40f, ol2);
    mdl_tube(0, 1.95f, 0.05f, 0, 2.14f, 0.05f, 0.10f, 0.07f, 6, st);
    mdl_tube(0, 2.00f, 0.05f, 0, 2.12f, 0.05f, 0.17f, 0.17f, 8, dk);
}
// 9 rotor: three blades centred on the hub (spun by the matrix at draw time)
static void mdl_rotor(void)
{
    u16 dk = RGB15(6, 7, 6), tip = RGB15(25, 22, 9);
    for (int k = 0; k < 3; k++) { float a = k * 2.094395f, ca = cosf(a), sa = sinf(a), qx = -sa, qz = ca;
        float ax = ca * 0.32f, az = sa * 0.32f, bx = ca * 5.15f, bz = sa * 5.15f, cx = ca * 5.45f, cz = sa * 5.45f, w = 0.10f;
        mdl_quad(ax - qx * w, 0.0f, az - qz * w, ax + qx * w, 0.0f, az + qz * w, bx + qx * w, 0.0f, bz + qz * w, bx - qx * w, 0.0f, bz - qz * w, dk, 0, 1, 0);
        mdl_quad(bx - qx * w, 0.0f, bz - qz * w, bx + qx * w, 0.0f, bz + qz * w, cx + qx * w, 0.0f, cz + qz * w, cx - qx * w, 0.0f, cz - qz * w, tip, 0, 1, 0);
    }
}
// 10 river boat (forward +z): planked V hull with flared bow and gunwale rails, thwarts, cargo, outboard motor
static void mdl_boat(void)
{
    u16 hd = RGB15(8, 13, 10), hd2 = RGB15(12, 18, 13), rl = RGB15(13, 16, 12), dk = RGB15(4, 5, 5), st = RGB15(14, 15, 16);
    for (int s = -1; s <= 1; s += 2) {
        mdl_quad(s * 0.46f, 0.06f, -1.95f, s * 0.46f, 0.06f, 1.50f, s * 0.76f, 0.58f, 1.50f, s * 0.76f, 0.58f, -1.95f, hd, s * 0.9f, 0.4f, 0);
        mdl_tri(s * 0.46f, 0.06f, 1.50f, 0, 0.36f, 2.62f, s * 0.76f, 0.58f, 1.50f, hd, s * 0.55f, 0.3f, 0.75f);
        mdl_tube(s * 0.76f, 0.60f, -1.95f, s * 0.76f, 0.60f, 1.50f, 0.062f, 0.062f, 5, hd2);
        mdl_tube(s * 0.76f, 0.60f, 1.50f, 0, 0.58f, 2.55f, 0.062f, 0.045f, 5, hd2);
        mdl_tube(s * 0.79f, 0.57f, -1.90f, s * 0.79f, 0.57f, 1.45f, 0.035f, 0.035f, 4, shade(hd2, 26));
    }
    mdl_quad(-0.46f, 0.05f, -1.95f, 0.46f, 0.05f, -1.95f, 0.46f, 0.05f, 1.50f, -0.46f, 0.05f, 1.50f, hd2, 0, -1, 0);
    mdl_tri(-0.46f, 0.05f, 1.50f, 0.46f, 0.05f, 1.50f, 0, 0.35f, 2.62f, hd2, 0, -0.5f, 0.86f);
    mdl_tri(-0.46f, 0.06f, -1.95f, 0, 0.05f, -2.05f, 0.46f, 0.06f, -1.95f, hd, 0, 0, -1);
    mdl_boxm(-0.76f, 0.06f, -2.10f, 0.76f, 0.58f, -1.95f, hd);
    for (int k = 0; k < 3; k++) mdl_boxm(-0.68f, 0.38f, -1.45f + k * 1.05f, 0.68f, 0.43f, -1.12f + k * 1.05f, rl);
    mdl_tube(0.24f, 0.42f, 0.42f, 0.24f, 0.86f, 0.42f, 0.21f, 0.21f, 8, RGB15(8, 16, 27));
    mdl_boxm(-0.56f, 0.42f, 0.62f, -0.16f, 0.70f, 1.10f, RGB15(14, 12, 7));
    mdl_boxm(-0.16f, 0.54f, -2.44f, 0.16f, 1.00f, -2.06f, dk);
    mdl_tube(0, 0.58f, -2.30f, 0, 0.02f, -2.36f, 0.045f, 0.04f, 5, st);
    mdl_tube(0, 0.10f, -2.42f, 0, 0.10f, -2.50f, 0.14f, 0.05f, 6, st);
    mdl_tube(-0.58f, 0.42f, -1.75f, 0.58f, 0.42f, -1.75f, 0.02f, 0.02f, 4, rl);
}
// 11 horse body with saddle and kit, 12 one leg pivoting at the shoulder for a four-leg gallop cycle
static void mdl_horse(void)
{
    u16 hc = RGB15(14, 9, 5), hd = RGB15(6, 4, 2), bla = RGB15(13, 12, 7), sad = RGB15(17, 11, 6);
    mdl_tube(0, 1.16f, -0.80f, 0, 1.18f, -0.55f, 0.34f, 0.36f, 8, hc);
    mdl_tube(0, 1.18f, -0.55f, 0, 1.17f, 0.62f, 0.36f, 0.34f, 8, hc);
    mdl_tube(0, 1.15f, 0.62f, 0, 1.22f, 0.98f, 0.34f, 0.25f, 8, hc);
    mdl_tube(0, 1.30f, 0.88f, 0, 1.74f, 1.40f, 0.21f, 0.13f, 7, hc);
    mdl_tube(0, 1.74f, 1.40f, 0, 1.62f, 1.92f, 0.14f, 0.075f, 7, hd);
    mdl_tube(0, 1.62f, 1.92f, 0, 1.58f, 2.02f, 0.075f, 0.06f, 6, RGB15(4, 3, 2));
    for (int s = -1; s <= 1; s += 2) mdl_tube(s * 0.07f, 1.82f, 1.38f, s * 0.10f, 1.97f, 1.33f, 0.03f, 0.012f, 4, hd);
    mdl_tube(0, 1.84f, 1.06f, 0, 1.90f, 1.44f, 0.055f, 0.04f, 5, hd);
    mdl_tube(0, 1.36f, -0.86f, 0, 0.60f, -1.12f, 0.06f, 0.03f, 5, hd);
    mdl_boxm(-0.36f, 1.38f, -0.38f, 0.36f, 1.47f, 0.36f, bla);
    mdl_boxm(-0.25f, 1.47f, -0.14f, 0.25f, 1.57f, 0.22f, sad);
    for (int s = -1; s <= 1; s += 2) mdl_tube(s * 0.37f, 1.42f, 0.02f, s * 0.43f, 1.04f, 0.02f, 0.025f, 0.025f, 4, sad);
    mdl_boxm(-0.30f, 1.32f, -0.72f, 0.30f, 1.55f, -0.42f, RGB15(12, 11, 7));
}
static void mdl_leg(void)
{
    mdl_tube(0, 0, 0, 0, -0.50f, 0, 0.105f, 0.070f, 6, RGB15(13, 8, 4));
    mdl_tube(0, -0.50f, 0, 0, -0.96f, 0, 0.070f, 0.050f, 6, RGB15(6, 4, 2));
    mdl_tube(0, -0.96f, 0, 0, -1.05f, 0, 0.075f, 0.072f, 6, RGB15(5, 4, 3));
}
// 13 wagon: frame, planked body with ribs, curved canvas roof, bogies, buffers
static void mdl_wagon(void)
{
    u16 fr = RGB15(6, 7, 7), bd = RGB15(10, 12, 9), rf = RGB15(7, 9, 8), dk = RGB15(4, 5, 5), st = RGB15(12, 13, 14);
    mdl_boxm(-1.15f, 0.12f, -2.70f, 1.15f, 0.34f, 2.70f, fr);
    mdl_boxm(-1.12f, 0.34f, -2.55f, 1.12f, 1.70f, 2.55f, bd);
    for (int k = 0; k < 6; k++) { float z = -2.25f + k * 0.9f; mdl_boxm(-1.16f, 0.36f, z - 0.06f, 1.16f, 1.68f, z + 0.06f, shade(bd, 24)); }
    mdl_tube(0, 1.78f, -2.58f, 0, 1.78f, 2.58f, 0.74f, 0.74f, 10, rf);
    for (int k = 0; k < 4; k++) { float z = -1.95f + k * 1.3f; mdl_tube(0, 1.78f, z - 0.04f, 0, 1.78f, z + 0.04f, 0.77f, 0.77f, 10, shade(rf, 24)); }
    mdl_boxm(-1.14f, 0.40f, -2.60f, -1.09f, 1.66f, -0.10f, shade(bd, 26));
    mdl_boxm(1.09f, 0.40f, 0.10f, 1.14f, 1.66f, 2.60f, shade(bd, 26));
    for (int b = -1; b <= 1; b += 2) for (int s = -1; s <= 1; s += 2) for (int w = -1; w <= 1; w += 2) mdl_wheel(s * 0.86f, 0.36f, b * 1.78f + w * 0.42f, s, 0.36f, 0.16f, dk, st);
    for (int s = -1; s <= 1; s += 2) { mdl_tube(s * 0.72f, 0.62f, 2.68f, s * 0.72f, 0.62f, 2.88f, 0.16f, 0.16f, 8, dk); mdl_tube(s * 0.72f, 0.62f, -2.88f, s * 0.72f, 0.62f, -2.68f, 0.16f, 0.16f, 8, dk); }
}
// 14 locomotive (forward +z): frame, lathed boiler with bands, smokebox, chimney, dome, cab with glass, buffer beam, wheels and coupling rods, coal bunker
static void mdl_loco(void)
{
    u16 bk = RGB15(6, 9, 9), bk2 = RGB15(9, 12, 12), dk = RGB15(4, 5, 5), st = RGB15(13, 14, 15), rd = RGB15(22, 7, 4), gl = RGB15(4, 7, 10);
    mdl_boxm(-1.12f, 0.14f, -2.85f, 1.12f, 0.42f, 2.85f, dk);
    mdl_tube(0, 1.18f, -0.35f, 0, 1.18f, 2.42f, 0.86f, 0.86f, 12, bk);
    mdl_tube(0, 1.18f, 2.42f, 0, 1.18f, 2.58f, 0.86f, 0.80f, 12, bk2);
    mdl_tube(0, 1.18f, 2.56f, 0, 1.18f, 2.66f, 0.34f, 0.30f, 8, dk);
    for (int k = 0; k < 4; k++) mdl_tube(0, 1.18f, -0.20f + k * 0.68f, 0, 1.18f, -0.04f + k * 0.68f, 0.885f, 0.885f, 12, shade(bk, 24));
    mdl_tube(0, 1.94f, 1.86f, 0, 2.56f, 1.86f, 0.20f, 0.17f, 8, dk);
    mdl_tube(0, 2.50f, 1.86f, 0, 2.63f, 1.86f, 0.25f, 0.23f, 8, dk);
    mdl_tube(0, 1.90f, 0.70f, 0, 2.24f, 0.70f, 0.30f, 0.22f, 8, bk2);
    mdl_tube(0, 1.95f, 1.25f, 0, 2.15f, 1.25f, 0.09f, 0.07f, 6, st);
    mdl_boxm(-1.16f, 0.42f, -1.95f, 1.16f, 2.20f, -0.25f, bk2);
    mdl_boxm(-1.25f, 2.20f, -2.06f, 1.25f, 2.35f, -0.18f, dk);
    for (int s = -1; s <= 1; s += 2) mdl_quad(s * 1.166f, 1.45f, -1.70f, s * 1.166f, 1.45f, -0.55f, s * 1.166f, 1.98f, -0.55f, s * 1.166f, 1.98f, -1.70f, gl, s, 0, 0);
    mdl_quad(-0.85f, 1.45f, -0.245f, 0.85f, 1.45f, -0.245f, 0.85f, 1.98f, -0.245f, -0.85f, 1.98f, -0.245f, gl, 0, 0, 1);
    mdl_boxm(-1.05f, 0.42f, 2.62f, 1.05f, 0.86f, 2.76f, rd);
    for (int s = -1; s <= 1; s += 2) mdl_tube(s * 0.72f, 0.60f, 2.74f, s * 0.72f, 0.60f, 2.95f, 0.17f, 0.17f, 8, dk);
    for (int w = 0; w < 3; w++) for (int s = -1; s <= 1; s += 2) mdl_wheel(s * 0.88f, 0.46f, 0.35f + w * 0.82f, s, 0.46f, 0.18f, dk, st);
    for (int s = -1; s <= 1; s += 2) mdl_tube(s * 1.06f, 0.38f, 0.16f, s * 1.06f, 0.38f, 2.02f, 0.045f, 0.045f, 5, st);
    mdl_boxm(-1.10f, 0.42f, -2.80f, 1.10f, 1.45f, -1.95f, bk);
    mdl_boxm(-0.95f, 1.45f, -2.70f, 0.95f, 1.64f, -2.00f, RGB15(3, 3, 3));
}
// 15 bridge span: deck slab and a steel through-truss on both sides (chords, verticals, zig-zag diagonals, top cross-bracing)
static void mdl_bridge(void)
{
    u16 grd = RGB15(8, 10, 12), grd2 = RGB15(12, 15, 17), dk = RGB15(4, 5, 6);
    mdl_boxm(-1.85f, 0.0f, -3.0f, 1.85f, 0.30f, 3.0f, grd);
    for (int s = -1; s <= 1; s += 2) { float x = s * 1.78f;
        mdl_tube(x, 1.62f, -3.02f, x, 1.62f, 3.02f, 0.11f, 0.11f, 5, grd2);
        mdl_tube(x, 0.30f, -3.02f, x, 0.30f, 3.02f, 0.12f, 0.12f, 5, grd2);
        for (int k = -3; k <= 3; k++) mdl_tube(x, 0.30f, k * 1.0f, x, 1.62f, k * 1.0f, 0.075f, 0.075f, 4, grd2);
        for (int k = -3; k < 3; k++) { float ya = (k & 1) ? 1.62f : 0.30f, yb = (k & 1) ? 0.30f : 1.62f; mdl_tube(x, ya, k * 1.0f, x, yb, (k + 1) * 1.0f, 0.055f, 0.055f, 4, dk); }
    }
    for (int k = -3; k <= 3; k += 2) mdl_tube(-1.78f, 1.62f, k * 1.0f, 1.78f, 1.62f, k * 1.0f, 0.07f, 0.07f, 4, grd2);
}
static void mdl_leaf(float cx, float cz, float y, float r, float h, int seed)
{
    mdl_band(cx, cz, y, r * 0.40f, y + h * 0.30f, r * 0.92f, 9, RGB15(8, 13, 6), -1, 0, 0, 0, 0.12f, seed);
    mdl_band(cx, cz, y + h * 0.30f, r * 0.92f, y + h * 0.72f, r * 0.74f, 9, RGB15(11, 17, 8), -1, 0, 0, 0, 0.14f, seed + 5);
    mdl_band(cx, cz, y + h * 0.72f, r * 0.74f, y + h, 0.10f, 9, RGB15(15, 22, 11), -1, 0, 0, 0, 0.10f, seed + 9);
}
static void build_models(void)
{
    rec_pool(mdl_pool, MDL_POOL_W); mdl_pool_used = 0;
    // 0 acacia: leaning trunk, three forks, layered umbrella canopy
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    mdl_tube(0.0f, 0.0f, 0.0f, 0.30f, 2.85f, 0.10f, 0.34f, 0.22f, 6, RGB15(11, 8, 5));
    mdl_tube(0.30f, 2.85f, 0.10f, 1.70f, 3.65f, 0.55f, 0.18f, 0.09f, 5, RGB15(14, 10, 6));
    mdl_tube(0.30f, 2.85f, 0.10f, -1.45f, 3.60f, -0.50f, 0.18f, 0.09f, 5, RGB15(14, 10, 6));
    mdl_tube(0.30f, 2.85f, 0.10f, 0.15f, 3.80f, 1.25f, 0.15f, 0.08f, 5, RGB15(13, 9, 6));
    mdl_leaf(0.0f, 0.0f, 3.25f, 3.35f, 1.45f, 2); mdl_leaf(1.65f, 0.65f, 3.05f, 1.95f, 1.0f, 7);
    mdl_leaf(-1.55f, -0.45f, 3.10f, 2.05f, 1.05f, 12); mdl_leaf(0.35f, -1.5f, 3.2f, 1.7f, 0.9f, 17);
    mdl_dl[0] = rec_end();
    // 1 round hut: granite plinth, mud wall, doorway, flared thatch roof
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    mdl_band(0, 0, 0.0f, 2.56f, 0.34f, 2.50f, 10, RGB15(24, 24, 22), 0, 3, 0, 380, 0, 0);
    mdl_band(0, 0, 0.34f, 2.48f, 2.28f, 2.24f, 10, RGB15(31, 31, 31), 3, 2, 0, 1500, 0, 0);
    mdl_band(0, 0, 2.20f, 2.30f, 2.34f, 2.28f, 10, RGB15(10, 9, 7), -1, 0, 0, 0, 0, 0);
    mdl_quad(-0.55f, 0.06f, 2.415f, 0.55f, 0.06f, 2.415f, 0.55f, 1.90f, 2.335f, -0.55f, 1.90f, 2.335f, RGB15(3, 2, 2), 0, 0, 1);
    { u16 dr = RGB15(9, 7, 5), dr2 = RGB15(15, 11, 7);       // door frame, two shuttered windows, roof finial and eave poles
      mdl_tube(-0.60f, 0.06f, 2.44f, -0.60f, 1.98f, 2.35f, 0.075f, 0.07f, 5, dr);
      mdl_tube(0.60f, 0.06f, 2.44f, 0.60f, 1.98f, 2.35f, 0.075f, 0.07f, 5, dr);
      mdl_tube(-0.70f, 2.02f, 2.35f, 0.70f, 2.02f, 2.35f, 0.075f, 0.075f, 5, dr2);
      mdl_box(-0.68f, 0.0f, 2.28f, 0.68f, 0.10f, 2.66f, RGB15(17, 17, 16));
      mdl_quad(2.385f, 1.22f, -0.34f, 2.385f, 1.22f, 0.34f, 2.385f, 1.78f, 0.34f, 2.385f, 1.78f, -0.34f, RGB15(4, 5, 5), 1, 0, 0);
      mdl_quad(-2.385f, 1.22f, 0.34f, -2.385f, 1.22f, -0.34f, -2.385f, 1.78f, -0.34f, -2.385f, 1.78f, 0.34f, RGB15(4, 5, 5), -1, 0, 0);
      mdl_box(2.30f, 1.16f, -0.42f, 2.43f, 1.23f, 0.42f, dr2); mdl_box(2.30f, 1.77f, -0.42f, 2.43f, 1.84f, 0.42f, dr2);
      mdl_box(-2.43f, 1.16f, -0.42f, -2.30f, 1.23f, 0.42f, dr2); mdl_box(-2.43f, 1.77f, -0.42f, -2.30f, 1.84f, 0.42f, dr2);
      mdl_tube(0.0f, 3.88f, 0.0f, 0.0f, 4.26f, 0.0f, 0.10f, 0.03f, 5, RGB15(17, 13, 7));
      for (int k = 0; k < 5; k++) { float a = k * 1.2566f + 0.3f; mdl_tube(sinf(a) * 2.62f, 2.21f, cosf(a) * 2.62f, sinf(a) * 3.16f, 2.12f, cosf(a) * 3.16f, 0.06f, 0.045f, 4, RGB15(10, 7, 4)); } }
    mdl_band(0, 0, 2.20f, 3.05f, 2.72f, 2.50f, 10, RGB15(31, 31, 31), 1, 3, 0, 800, 0.035f, 3);
    mdl_band(0, 0, 2.72f, 2.50f, 3.32f, 1.55f, 10, RGB15(31, 31, 31), 1, 2, 800, 1550, 0.025f, 5);
    mdl_band(0, 0, 3.32f, 1.55f, 3.92f, 0.06f, 10, RGB15(31, 31, 31), 1, 1, 1550, 2048, 0, 0);
    mdl_dl[1] = rec_end();
    // 2 A-frame tent: canvas panels, gables, dark opening, ridge pole
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    mdl_quad(-2.5f, 0.05f, -2.0f, -2.5f, 0.05f, 2.0f, 0.0f, 2.55f, 2.0f, 0.0f, 2.55f, -2.0f, RGB15(16, 15, 12), -0.72f, 0.69f, 0);
    mdl_quad(2.5f, 0.05f, 2.0f, 2.5f, 0.05f, -2.0f, 0.0f, 2.55f, -2.0f, 0.0f, 2.55f, 2.0f, RGB15(21, 20, 16), 0.72f, 0.69f, 0);
    mdl_tri(-2.5f, 0.05f, 2.0f, 2.5f, 0.05f, 2.0f, 0.0f, 2.55f, 2.0f, RGB15(18, 17, 14), 0, 0, 1);
    mdl_tri(2.5f, 0.05f, -2.0f, -2.5f, 0.05f, -2.0f, 0.0f, 2.55f, -2.0f, RGB15(14, 13, 11), 0, 0, -1);
    mdl_tri(-1.05f, 0.05f, 2.015f, 1.05f, 0.05f, 2.015f, 0.0f, 2.15f, 2.015f, RGB15(3, 2, 2), 0, 0, 1);
    mdl_tube(0.0f, 2.57f, -2.05f, 0.0f, 2.57f, 2.05f, 0.05f, 0.05f, 4, RGB15(13, 10, 7));
    { u16 rp = RGB15(19, 18, 15), pg = RGB15(8, 7, 6);        // guy ropes, pegs, rolled canvas door flap
      for (int sx = -1; sx <= 1; sx += 2) {
          mdl_tube(sx * 2.48f, 0.07f, 2.0f, sx * 3.08f, 0.04f, 2.72f, 0.022f, 0.018f, 2, rp);
          mdl_tube(sx * 2.48f, 0.07f, -2.0f, sx * 3.08f, 0.04f, -2.72f, 0.022f, 0.018f, 2, rp);
          mdl_tube(sx * 2.48f, 0.07f, 0.0f, sx * 3.04f, 0.04f, 0.0f, 0.022f, 0.018f, 2, rp);
          mdl_box(sx * 3.02f, 0.0f, 2.68f, sx * 3.14f, 0.15f, 2.78f, pg);
          mdl_box(sx * 3.02f, 0.0f, -2.78f, sx * 3.14f, 0.15f, -2.68f, pg);
          mdl_box(sx * 2.99f, 0.0f, -0.05f, sx * 3.09f, 0.14f, 0.05f, pg); }
      mdl_quad(-1.05f, 0.07f, 2.045f, 1.05f, 0.07f, 2.045f, 0.75f, 1.05f, 2.045f, -0.75f, 1.05f, 2.045f, RGB15(23, 22, 17), 0, 0, 1); }
    mdl_dl[2] = rec_end();
    // 3 kopje rock: two jittered faceted domes
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    mdl_band(0, 0, 0.0f, 1.75f, 0.55f, 1.70f, 8, RGB15(13, 12, 11), -1, 0, 0, 0, 0.20f, 1);
    mdl_band(0, 0, 0.55f, 1.70f, 1.05f, 1.25f, 8, RGB15(16, 15, 13), -1, 0, 0, 0, 0.24f, 4);
    mdl_band(0, 0, 1.05f, 1.25f, 1.55f, 0.06f, 8, RGB15(19, 18, 16), -1, 0, 0, 0, 0.10f, 8);
    mdl_band(0.95f, -0.55f, 0.0f, 1.05f, 0.62f, 0.62f, 7, RGB15(14, 13, 11), -1, 0, 0, 0, 0.25f, 11);
    mdl_band(0.95f, -0.55f, 0.62f, 0.62f, 0.92f, 0.05f, 7, RGB15(18, 17, 15), -1, 0, 0, 0, 0.12f, 14);
    mdl_dl[3] = rec_end();
    // 4 watchtower: four braced legs, timber platform and rail, thatch pyramid roof
    { rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      static const float lx[4] = { -1.15f, 1.15f, 1.15f, -1.15f }, lz[4] = { -1.15f, -1.15f, 1.15f, 1.15f };
      u16 wd = RGB15(15, 12, 8), wd2 = RGB15(11, 9, 6), wd3 = RGB15(13, 10, 7);
      for (int k = 0; k < 4; k++) mdl_tube(lx[k], 0.0f, lz[k], lx[k] * 0.72f, 3.35f, lz[k] * 0.72f, 0.12f, 0.09f, 5, wd);
      for (int k = 0; k < 4; k++) { int n = (k + 1) & 3;
          mdl_tube(lx[k], 0.35f, lz[k], lx[n] * 0.74f, 3.10f, lz[n] * 0.74f, 0.05f, 0.045f, 4, wd2);
          mdl_tube(lx[n], 0.35f, lz[n], lx[k] * 0.74f, 3.10f, lz[k] * 0.74f, 0.05f, 0.045f, 4, wd2);
          mdl_tube(lx[k] * 0.99f, 1.55f, lz[k] * 0.99f, lx[n] * 0.87f, 1.55f, lz[n] * 0.87f, 0.05f, 0.05f, 4, wd2); }
      mdl_box(-1.55f, 3.35f, -1.55f, 1.55f, 3.55f, 1.55f, wd3);
      for (int k = 0; k < 4; k++) { int n = (k + 1) & 3;
          mdl_tube(lx[k] * 0.86f, 3.55f, lz[k] * 0.86f, lx[k] * 0.86f, 4.45f, lz[k] * 0.86f, 0.07f, 0.06f, 4, wd);
          mdl_tube(lx[k] * 0.86f, 4.42f, lz[k] * 0.86f, lx[n] * 0.86f, 4.42f, lz[n] * 0.86f, 0.055f, 0.055f, 4, wd);
          mdl_tube(lx[k] * 0.86f, 3.95f, lz[k] * 0.86f, lx[n] * 0.86f, 3.95f, lz[n] * 0.86f, 0.045f, 0.045f, 4, wd2); }
      for (int sx = -1; sx <= 1; sx += 2) mdl_tube(sx * 0.34f, 0.04f, -2.05f, sx * 0.34f, 3.35f, -1.50f, 0.055f, 0.055f, 4, wd);
      for (int k = 0; k < 9; k++) { float t0 = k / 9.0f, y0 = 0.25f + t0 * 3.0f, z0 = -2.05f + t0 * 0.55f; mdl_tube(-0.34f, y0, z0, 0.34f, y0, z0, 0.04f, 0.04f, 4, wd2); }
      mdl_box(-0.30f, 4.16f, -1.0f, 0.30f, 4.44f, -0.68f, RGB15(6, 7, 8));
      mdl_band(0, 0, 4.55f, 2.38f, 5.80f, 0.06f, 4, RGB15(31, 31, 31), 1, 1, 0, 2048, 0.02f, 2);
      mdl_dl[4] = rec_end(); }
    // 5 truck: chassis, bonnet, cab with glass, cargo bed with canvas load, five wheels
    { rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      u16 ol = RGB15(12, 14, 9), ol2 = RGB15(9, 11, 7), ty = RGB15(5, 5, 5), st = RGB15(13, 14, 16), gl = RGB15(4, 6, 8), cv = RGB15(18, 17, 13);
      mdl_box(-0.95f, 0.55f, -2.55f, 0.95f, 1.15f, 2.55f, ol2);
      mdl_box(-0.92f, 1.15f, 1.25f, 0.92f, 2.08f, 2.05f, ol);
      mdl_box(-0.86f, 1.15f, 2.05f, 0.86f, 1.70f, 2.60f, ol);
      mdl_quad(-0.78f, 1.42f, 2.06f, 0.78f, 1.42f, 2.06f, 0.78f, 1.98f, 2.06f, -0.78f, 1.98f, 2.06f, gl, 0, 0, 1);
      mdl_quad(0.925f, 1.45f, 1.45f, 0.925f, 1.45f, 2.0f, 0.925f, 1.92f, 2.0f, 0.925f, 1.92f, 1.45f, gl, 1, 0, 0);
      mdl_quad(-0.925f, 1.45f, 2.0f, -0.925f, 1.45f, 1.45f, -0.925f, 1.92f, 1.45f, -0.925f, 1.92f, 2.0f, gl, -1, 0, 0);
      mdl_quad(-0.7f, 1.2f, 2.61f, 0.7f, 1.2f, 2.61f, 0.7f, 1.62f, 2.61f, -0.7f, 1.62f, 2.61f, st, 0, 0, 1);
      mdl_box(-0.98f, 1.15f, -2.6f, 0.98f, 1.45f, 1.25f, ol2);
      mdl_box(-0.98f, 1.45f, -2.6f, -0.86f, 1.80f, 1.25f, ol);
      mdl_box(0.86f, 1.45f, -2.6f, 0.98f, 1.80f, 1.25f, ol);
      mdl_box(-0.98f, 1.45f, -2.6f, 0.98f, 1.80f, -2.46f, ol);
      mdl_box(-0.82f, 1.78f, -2.45f, 0.82f, 2.22f, 0.90f, cv);
      for (int sz = -1; sz <= 1; sz += 2) for (int sx = -1; sx <= 1; sx += 2) {
          mdl_tube(sx * 0.80f, 0.45f, sz * 1.65f, sx * 1.12f, 0.45f, sz * 1.65f, 0.46f, 0.46f, 8, ty);
          mdl_box(sx * 1.1f, 0.27f, sz * 1.65f - 0.2f, sx * 1.15f, 0.63f, sz * 1.65f + 0.2f, ty); }
      mdl_dl[5] = rec_end(); }
    // 6 bush: three low thorn clumps
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    mdl_band(0, 0, 0.0f, 1.0f, 0.42f, 0.86f, 7, RGB15(10, 15, 7), -1, 0, 0, 0, 0.18f, 1);
    mdl_band(0, 0, 0.42f, 0.86f, 0.88f, 0.06f, 7, RGB15(13, 19, 9), -1, 0, 0, 0, 0.10f, 4);
    mdl_band(0.72f, 0.35f, 0.0f, 0.62f, 0.30f, 0.55f, 6, RGB15(9, 14, 6), -1, 0, 0, 0, 0.2f, 7);
    mdl_band(0.72f, 0.35f, 0.30f, 0.55f, 0.62f, 0.05f, 6, RGB15(12, 18, 8), -1, 0, 0, 0, 0.1f, 9);
    mdl_band(-0.55f, -0.42f, 0.0f, 0.60f, 0.52f, 0.05f, 6, RGB15(11, 16, 7), -1, 0, 0, 0, 0.15f, 12);
    mdl_dl[6] = rec_end();
    // 16 flagpole: concrete step, steel pole, finial (the waving flag cloth is drawn live each frame)
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    mdl_boxm(-0.42f, 0.0f, -0.42f, 0.42f, 0.22f, 0.42f, RGB15(18, 18, 16));
    mdl_tube(0.0f, 0.22f, 0.0f, 0.0f, 6.2f, 0.0f, 0.075f, 0.045f, 5, RGB15(21, 22, 23));
    mdl_tube(0.0f, 6.20f, 0.0f, 0.0f, 6.44f, 0.0f, 0.10f, 0.05f, 5, RGB15(25, 21, 10));
    mdl_dl[16] = rec_end();
    // 17 radio mast: tapering four-leg lattice with cross braces, dipole, red beacon and a small radio box
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    { u16 mt = RGB15(18, 19, 20), mt2 = RGB15(11, 12, 13), rb = RGB15(26, 6, 4);
      static const float mx[4] = { -0.62f, 0.62f, 0.62f, -0.62f }, mz[4] = { -0.62f, -0.62f, 0.62f, 0.62f };
      for (int k = 0; k < 4; k++) mdl_tube(mx[k], 0.0f, mz[k], mx[k] * 0.16f, 9.0f, mz[k] * 0.16f, 0.07f, 0.035f, 4, mt);
      for (int lv = 0; lv < 6; lv++) { float y = 1.2f + lv * 1.45f, k = 1.0f - (y / 9.0f) * 0.84f;
          for (int s = 0; s < 4; s++) { int n = (s + 1) & 3; mdl_tube(mx[s] * k, y, mz[s] * k, mx[n] * k, y, mz[n] * k, 0.035f, 0.035f, 3, mt2);
              if (lv & 1) mdl_tube(mx[s] * k, y, mz[s] * k, mx[n] * k, y + 1.3f, mz[n] * k, 0.022f, 0.022f, 3, mt2); } }
      mdl_tube(-1.15f, 7.4f, 0.0f, 1.15f, 7.4f, 0.0f, 0.03f, 0.03f, 3, mt);
      mdl_tube(0.0f, 8.35f, 0.0f, 0.0f, 9.15f, 0.0f, 0.045f, 0.02f, 4, mt);
      mdl_box(-0.11f, 9.10f, -0.11f, 0.11f, 9.32f, 0.11f, rb);
      mdl_box(-0.58f, 0.0f, -0.58f, 0.58f, 0.28f, 0.58f, RGB15(16, 16, 15));
      mdl_boxm(-0.62f, 2.6f, -0.32f, -0.34f, 3.34f, 0.0f, RGB15(13, 14, 12)); }
    mdl_dl[17] = rec_end();
    // 18 camp gate arch: stone-footed timber posts, cross beam, sign board over the track, corrugated hood and hanging lantern
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    { u16 wd = RGB15(15, 11, 7), wd2 = RGB15(10, 8, 5), st = RGB15(17, 17, 16), ir = RGB15(19, 18, 15), sg = RGB15(22, 18, 10);
      for (int sx = -1; sx <= 1; sx += 2) {
          mdl_boxm(sx * 2.86f - 0.42f, 0.0f, -0.42f, sx * 2.86f + 0.42f, 0.55f, 0.42f, st);
          mdl_tube(sx * 2.86f, 0.55f, 0.0f, sx * 2.86f, 3.80f, 0.0f, 0.23f, 0.19f, 6, wd);
          mdl_tube(sx * 2.86f - 0.55f, 3.32f, 0.0f, sx * 2.86f, 2.82f, 0.0f, 0.07f, 0.06f, 4, wd2); }
      mdl_boxm(-3.35f, 3.62f, -0.20f, 3.35f, 4.05f, 0.20f, wd);
      mdl_boxm(-2.55f, 3.15f, 0.03f, 2.55f, 3.62f, 0.10f, sg);
      mdl_quad(-2.45f, 3.24f, 0.115f, 2.45f, 3.24f, 0.115f, 2.45f, 3.52f, 0.115f, -2.45f, 3.52f, 0.115f, RGB15(8, 7, 5), 0, 0, 1);
      mdl_boxm(-3.55f, 4.05f, -0.42f, 3.55f, 4.14f, 0.42f, ir);
      mdl_boxm(-3.10f, 4.14f, -0.28f, 3.10f, 4.22f, 0.28f, RGB15(13, 13, 12));
      mdl_tube(-2.86f, 3.0f, 0.30f, -2.86f, 3.0f, 0.62f, 0.045f, 0.045f, 4, wd2);
      mdl_boxm(-3.10f, 2.72f, 0.42f, -2.72f, 3.12f, 0.72f, RGB15(27, 20, 8)); }
    mdl_dl[18] = rec_end();
    // 19 fuel drums: five oil drums stacked in a small dump
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    { u16 dm = RGB15(12, 15, 10), dm2 = RGB15(17, 18, 15), dm3 = RGB15(11, 9, 7), rb = RGB15(21, 7, 5);
      static const float dx[5] = { -0.62f, 0.0f, 0.62f, -0.31f, 0.31f }, dz[5] = { 0.0f, 0.0f, 0.0f, -0.54f, -0.54f };
      for (int k = 0; k < 5; k++) { u16 dc = k == 1 ? rb : k == 3 ? dm2 : k == 4 ? dm3 : dm;
          mdl_tube(dx[k], 0.0f, dz[k], dx[k], 0.88f, dz[k], 0.29f, 0.29f, 8, dc);
          mdl_tube(dx[k], 0.30f, dz[k], dx[k], 0.34f, dz[k], 0.305f, 0.305f, 8, shade(dc | BIT(15), 22));
          mdl_tube(dx[k], 0.58f, dz[k], dx[k], 0.62f, dz[k], 0.305f, 0.305f, 8, shade(dc | BIT(15), 22));
          mdl_disc(dx[k], 0.885f, dz[k], 0.28f, 8, shade(dc | BIT(15), 26), -1); } }
    mdl_dl[19] = rec_end();
    // 20 campfire: stone ring, crossed logs, ash bed and embers (live flames and smoke are drawn each frame)
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
    { u16 st = RGB15(13, 12, 11), st2 = RGB15(18, 17, 15), lg = RGB15(11, 8, 5), lg2 = RGB15(16, 12, 7), ash = RGB15(7, 6, 5), em = RGB15(26, 10, 3);
      for (int k = 0; k < 7; k++) { float a = k * 0.8976f, sx = sinf(a) * 0.62f, sz = cosf(a) * 0.62f;
          mdl_tube(sx, 0.0f, sz, sx, 0.22f + 0.05f * (k & 1), sz, 0.15f, 0.12f, 5, k & 1 ? st : st2); }
      mdl_tube(-0.42f, 0.09f, -0.16f, 0.40f, 0.12f, 0.18f, 0.075f, 0.07f, 5, lg);
      mdl_tube(-0.18f, 0.16f, 0.40f, 0.16f, 0.14f, -0.42f, 0.07f, 0.065f, 5, lg2);
      mdl_tube(-0.36f, 0.22f, 0.22f, 0.34f, 0.20f, -0.20f, 0.06f, 0.055f, 5, lg);
      mdl_disc(0.0f, 0.045f, 0.0f, 0.50f, 9, ash, -1);
      mdl_disc(0.0f, 0.065f, 0.0f, 0.26f, 8, em, -1); }
    mdl_dl[20] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_rover(); mdl_dl[VM_ROVER] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_heli(); mdl_dl[VM_HELI] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_rotor(); mdl_dl[VM_ROTOR] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_boat(); mdl_dl[VM_BOAT] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_horse(); mdl_dl[VM_HORSE] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_leg(); mdl_dl[VM_LEG] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_wagon(); mdl_dl[VM_WAGON] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_loco(); mdl_dl[VM_LOCO] = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1); mdl_bridge(); mdl_dl[VM_BRIDGE] = rec_end();
    // far LODs (30 m out): two to six primitives per landmark with the same silhouette and main colours as the lit model
    { u16 wd = RGB15(15, 11, 7), th = RGB15(30, 26, 17);
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      mdl_band(0, 0, 0.0f, 2.52f, 2.24f, 2.24f, 5, RGB15(23, 21, 16), -1, 0, 0, 0, 0, 0);
      mdl_band(0, 0, 2.20f, 3.05f, 3.92f, 0.06f, 5, th, -1, 0, 0, 0, 0, 0);
      mdl_far[1] = rec_end();    // round hut: mud wall and thatch roof
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      mdl_quad(-2.5f, 0.05f, -2.0f, -2.5f, 0.05f, 2.0f, 0.0f, 2.55f, 2.0f, 0.0f, 2.55f, -2.0f, RGB15(16, 15, 12), -0.72f, 0.69f, 0);
      mdl_quad(2.5f, 0.05f, 2.0f, 2.5f, 0.05f, -2.0f, 0.0f, 2.55f, -2.0f, 0.0f, 2.55f, 2.0f, RGB15(21, 20, 16), 0.72f, 0.69f, 0);
      mdl_tri(-2.5f, 0.05f, 2.0f, 2.5f, 0.05f, 2.0f, 0.0f, 2.55f, 2.0f, RGB15(18, 17, 14), 0, 0, 1);
      mdl_tri(2.5f, 0.05f, -2.0f, -2.5f, 0.05f, -2.0f, 0.0f, 2.55f, -2.0f, RGB15(14, 13, 11), 0, 0, -1);
      mdl_far[2] = rec_end();    // A-frame tent panels and gables
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      mdl_band(0, 0, 0.0f, 1.75f, 0.70f, 1.50f, 5, RGB15(14, 13, 12), -1, 0, 0, 0, 0.20f, 1);
      mdl_band(0, 0, 0.70f, 1.50f, 1.55f, 0.06f, 5, RGB15(18, 17, 15), -1, 0, 0, 0, 0.10f, 8);
      mdl_far[3] = rec_end();    // kopje rock
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      { static const float lx[4] = { -1.15f, 1.15f, 1.15f, -1.15f }, lz[4] = { -1.15f, -1.15f, 1.15f, 1.15f };
        for (int k = 0; k < 4; k++) mdl_tube(lx[k], 0.0f, lz[k], lx[k] * 0.72f, 3.35f, lz[k] * 0.72f, 0.12f, 0.09f, 3, wd);
        mdl_box(-1.55f, 3.35f, -1.55f, 1.55f, 3.55f, 1.55f, RGB15(13, 10, 7));
        mdl_band(0, 0, 3.55f, 2.38f, 5.80f, 0.06f, 4, th, -1, 0, 0, 2048, 0.02f, 2); }
      mdl_far[4] = rec_end();    // watchtower: legs, platform and roof
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      { u16 ol = RGB15(12, 14, 9), ol2 = RGB15(9, 11, 7), ty = RGB15(5, 5, 5);
        mdl_box(-0.95f, 0.55f, -2.55f, 0.95f, 1.15f, 2.55f, ol2);
        mdl_box(-0.92f, 1.15f, 1.25f, 0.92f, 2.08f, 2.05f, ol);
        mdl_box(-0.98f, 1.15f, -2.6f, 0.98f, 1.80f, 1.25f, ol);
        mdl_box(-0.82f, 1.78f, -2.45f, 0.82f, 2.22f, 0.90f, RGB15(18, 17, 13));
        for (int sz = -1; sz <= 1; sz += 2) mdl_tube(-0.85f, 0.45f, sz * 1.65f, 0.85f, 0.45f, sz * 1.65f, 0.46f, 0.46f, 4, ty); }
      mdl_far[5] = rec_end();    // truck: chassis, cab, bed and wheels
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      mdl_tube(0.0f, 0.22f, 0.0f, 0.0f, 6.2f, 0.0f, 0.075f, 0.05f, 3, RGB15(21, 22, 23));
      mdl_far[16] = rec_end();   // flagpole
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      mdl_tube(0.0f, 0.0f, 0.0f, 0.0f, 9.2f, 0.0f, 0.11f, 0.04f, 3, RGB15(18, 19, 20));
      mdl_far[17] = rec_end();   // radio mast
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      for (int sx = -1; sx <= 1; sx += 2) mdl_tube(sx * 2.86f, 0.0f, 0.0f, sx * 2.86f, 4.0f, 0.0f, 0.22f, 0.20f, 4, wd);
      mdl_box(-3.35f, 3.62f, -0.20f, 3.35f, 4.05f, 0.20f, wd);
      mdl_box(-3.55f, 4.05f, -0.42f, 3.55f, 4.14f, 0.42f, RGB15(19, 18, 15));
      mdl_far[18] = rec_end();   // camp gate arch
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      mdl_band(0, 0, 0.0f, 0.62f, 0.88f, 0.60f, 5, RGB15(13, 15, 10), -1, 0, 0, 0, 0, 0);
      mdl_far[19] = rec_end();   // fuel drums
      rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1);
      mdl_disc(0, 0.12f, 0, 0.60f, 5, RGB15(15, 12, 9), -1);
      mdl_far[20] = rec_end();   // campfire ring
    }
    rec_pool(rhod_pool, RHOD_POOL_W); glBindTexture(0, 0);
}
static void draw_soldiers_lit(float ffx, float ffz, float crx, float crz)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1 | POLY_ID(1));
    for (int i = 0; i < nen; i++) {                       // fallen soldiers: the real lit soldier model lying on the ground
        const En *n = &en[i]; if (n->alive || !n->dt) continue;
        float dx = n->x - px, dz = n->z - pz, d2 = dx * dx + dz * dz;
        if (d2 > 40.0f * 40.0f) continue; if (d2 > 4.0f && dx * ffx + dz * ffz < -1.2f) continue;
        int ty = n->type < 4 ? n->type : 2; float sc = ET[n->type].scale / 100.0f; if (sc < 0.6f) sc = 0.6f;
        int lod = d2 < 3.0f * 3.0f ? 0 : d2 < 7.0f * 7.0f ? 1 : 2;
        float fall = n->dt / 16.0f; if (fall > 1.0f) fall = 1.0f;   // drops backward onto the ground over 16 frames
        glPushMatrix(); glTranslatef(n->x * SC, (n->y + 0.24f * fall) * SC, n->z * SC); glRotateY(180.0f - n->yaw * 57.29578f); glRotateX(-90.0f * fall); glScalef(sc, sc, sc);
        glPushMatrix(); glTranslatef(-0.112f * SC, 0.88f * SC, 0.0f); glRotateX(14.0f * fall); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[ty][lod][SMP_LEG]); glPopMatrix(1);
        glPushMatrix(); glTranslatef(0.112f * SC, 0.88f * SC, 0.0f); glRotateX(-10.0f * fall); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[ty][lod][SMP_LEG]); glPopMatrix(1);
        glCallList(sdl[ty][lod][SMP_TORSO]);
        if (sdl[ty][lod][SMP_ARM]) { glPushMatrix(); glTranslatef(0.255f * SC, 1.40f * SC, 0.0f); glRotateX(18.0f * fall); glTranslatef(-0.255f * SC, -1.40f * SC, 0.0f); glCallList(sdl[ty][lod][SMP_ARM]); glPopMatrix(1); }
        glCallList(sdl[ty][lod][SMP_HEAD]);
        glPopMatrix(1);
    }
    for (int i = 0; i < nen; i++) {
        const En *n = &en[i]; if (!n->alive) continue;
        float dx = n->x - px, dz = n->z - pz, d2 = dx * dx + dz * dz;
        if (d2 > 44.0f * 44.0f) continue; if (d2 > 2.25f && dx * ffx + dz * ffz < -1.2f) continue;
            const Et *t = &ET[n->type]; int ty = n->type < 4 ? n->type : 2;
            float sc = t->scale / 100.0f; if (sc < 0.6f) sc = 0.6f;
            if (d2 >= 7.0f * 7.0f) continue;               // far fighters use the pre-rendered sprite billboards below
            int lod = d2 < 2.0f * 2.0f ? 0 : 1;
        float armA = 6.0f + 15.0f * n->aim + fast_sinf(n->anim) * 5.0f * (1.0f - n->aim) + (n->burst > 0 ? 4.0f : 0.0f);   // degrees about the shoulders: rifle low at the hip, up to the shoulder on a target
        float yawd = n->yaw * 57.29578f, sw = fast_sinf(n->anim) * 24.0f;
        glPushMatrix();
        glTranslatef(n->x * SC, (n->y + 0.018f * fabsf(fast_sinf(n->anim))) * SC, n->z * SC);
        glRotateY(180.0f - yawd);
        glScalef(sc, sc, sc);
        glPushMatrix(); glTranslatef(-0.112f * SC, 0.88f * SC, 0.0f); glRotateX(sw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[ty][lod][SMP_LEG]); glPopMatrix(1);
        glPushMatrix(); glTranslatef(0.112f * SC, 0.88f * SC, 0.0f); glRotateX(-sw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[ty][lod][SMP_LEG]); glPopMatrix(1);
        glCallList(sdl[ty][lod][SMP_TORSO]);
        if (sdl[ty][lod][SMP_ARM]) { glPushMatrix(); glTranslatef(0.255f * SC, 1.40f * SC, 0.0f); glRotateX(-armA); glTranslatef(-0.255f * SC, -1.40f * SC, 0.0f); glCallList(sdl[ty][lod][SMP_ARM]); glPopMatrix(1); }
        glCallList(sdl[ty][lod][SMP_HEAD]);
        glPopMatrix(1);
    }
    if (mode == M_RHOD && state == ST_PLAY && rhod_cur == 0) {   // two C Squadron sentries at the landing zone (squad presence like Defiance/CORE openings)
        static const float fgx[2] = { -2.9f, 3.1f }, fgz[2] = { 35.2f, 33.4f }, fgy[2] = { 3.05f, -3.05f };
        for (int k = 0; k < 2; k++) { float x = fgx[k], z = fgz[k], dx = x - px, dz = z - pz, d2 = dx * dx + dz * dz;
            if (d2 > 44.0f * 44.0f) continue; if (d2 > 2.25f && dx * ffx + dz * ffz < -1.2f) continue;
            float y = floor_at(x, z, py + 2.0f, 0.4f); if (y < py - 3.0f || y > py + 3.0f) y = py;
            int lod = d2 < 2.0f * 2.0f ? 0 : d2 < 7.0f * 7.0f ? 1 : 2;
            static const float sw2[8] = { -3.0f, 0.0f, 3.0f, 5.0f, 3.0f, 0.0f, -3.0f, -5.0f };
            float sa = 9.0f + fast_sinf(frames * 0.05f + k * 1.7f) * 4.0f, ssw = sw2[(int)((frames >> 3) & 7)];   // sentry: slow rifle sway and weight shift
            glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(180.0f - fgy[k] * 57.29578f);
            glPushMatrix(); glTranslatef(-0.112f * SC, 0.88f * SC, 0.0f); glRotateX(ssw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[4][lod][SMP_LEG]); glPopMatrix(1);
            glPushMatrix(); glTranslatef(0.112f * SC, 0.88f * SC, 0.0f); glRotateX(-ssw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[4][lod][SMP_LEG]); glPopMatrix(1);
            glCallList(sdl[4][lod][SMP_TORSO]);
            if (sdl[4][lod][SMP_ARM]) { glPushMatrix(); glTranslatef(0.255f * SC, 1.40f * SC, 0.0f); glRotateX(-sa); glTranslatef(-0.255f * SC, -1.40f * SC, 0.0f); glCallList(sdl[4][lod][SMP_ARM]); glPopMatrix(1); }
            glCallList(sdl[4][lod][SMP_HEAD]);
            glPopMatrix(1); }
    }
    if (mode == M_RHOD && state == ST_PLAY) {                   // C Squadron SAS squadmates following the player (palette 4 lathe model)
        for (int k = 0; k < rhod_nsq; k++) { const RhSq *q = &rsq[k];
            float dx = q->x - px, dz = q->z - pz, d2 = dx * dx + dz * dz; if (d2 > 44.0f * 44.0f) continue;
            int lod = d2 < 2.0f * 2.0f ? 0 : d2 < 7.0f * 7.0f ? 1 : 2;
            float sw = fast_sinf(q->anim * 2.4f + k * 1.3f) * 20.0f, sa = 11.0f + q->aim * 58.0f;
            glPushMatrix(); glTranslatef(q->x * SC, q->y * SC, q->z * SC); glRotateY(180.0f - q->yaw * 57.29578f);
            glPushMatrix(); glTranslatef(-0.112f * SC, 0.88f * SC, 0.0f); glRotateX(sw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[4][lod][SMP_LEG]); glPopMatrix(1);
            glPushMatrix(); glTranslatef(0.112f * SC, 0.88f * SC, 0.0f); glRotateX(-sw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[4][lod][SMP_LEG]); glPopMatrix(1);
            glCallList(sdl[4][lod][SMP_TORSO]);
            if (sdl[4][lod][SMP_ARM]) { glPushMatrix(); glTranslatef(0.255f * SC, 1.40f * SC, 0.0f); glRotateX(-sa); glTranslatef(-0.255f * SC, -1.40f * SC, 0.0f); glCallList(sdl[4][lod][SMP_ARM]); glPopMatrix(1); }
            glCallList(sdl[4][lod][SMP_HEAD]);
            glPopMatrix(1);
        }
    }
    if (rSprT[0]) {                                          // far fighters: pre-rendered 2D sprite cut-outs (64x128 RSPR), camera-facing
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue;
            float dx = n->x - px, dz = n->z - pz, d2 = dx * dx + dz * dz;
            if (d2 < 7.0f * 7.0f || d2 > 70.0f * 70.0f) continue; if (dx * ffx + dz * ffz < -1.2f) continue;
            int ty = n->type < 4 ? n->type : 2; if (!rSprT[ty]) continue;
            float sc = ET[n->type].scale / 100.0f; if (sc < 0.6f) sc = 0.6f;
            float hw = 0.46f * sc, h = 1.86f * sc, y0 = n->y, bobf = (n->anim != 0.0f) ? fast_sinf(n->anim * 2.0f) * 0.02f * sc : 0.0f;
            glBindTexture(0, rSprT[ty]);
            glColor(n->hurt > 0 ? RGB15(31, 22, 16) | BIT(15) : RGB15(30, 29, 25) | BIT(15));
            glBegin(GL_QUADS);
            glTexCoord2t16(0, 0); glVertex3v16(floattov16((n->x - crx * hw) * SC), floattov16((y0 + h + bobf) * SC), floattov16((n->z - crz * hw) * SC));
            glTexCoord2t16(2048, 0); glVertex3v16(floattov16((n->x + crx * hw) * SC), floattov16((y0 + h + bobf) * SC), floattov16((n->z + crz * hw) * SC));
            glTexCoord2t16(2048, 2048); glVertex3v16(floattov16((n->x + crx * hw) * SC), floattov16((y0 + bobf) * SC), floattov16((n->z + crz * hw) * SC));
            glTexCoord2t16(0, 2048); glVertex3v16(floattov16((n->x - crx * hw) * SC), floattov16((y0 + bobf) * SC), floattov16((n->z - crz * hw) * SC));
            glEnd();
        }
        glBindTexture(0, 0);
    }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBindTexture(0, 0);
    glBegin(GL_QUADS);
    for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive || n->burst <= 0) continue;
        float dx = n->x - px, dz = n->z - pz; if (dx * dx + dz * dz > 44.0f * 44.0f) continue;
        float ar = (6.0f + 15.0f * n->aim + (n->burst > 0 ? 4.0f : 0.0f)) * 0.0174533f, asn = sinf(ar), acn = cosf(ar), fwd = sinf(n->yaw), fwz = -cosf(n->yaw), mf = 0.30f * asn + 0.94f * acn, mx = n->x + fwd * mf, mz = n->z + fwz * mf, my = n->y + 1.40f - 0.30f * acn + 0.94f * asn;   // muzzle of the raised rifle
        float r = 0.15f;
        glColor(RGB15(31, 28, 12) | BIT(15));
        glVertex3v16(floattov16((mx - crx * r) * SC), floattov16((my - r) * SC), floattov16((mz - crz * r) * SC));
        glVertex3v16(floattov16((mx + crx * r) * SC), floattov16((my - r) * SC), floattov16((mz + crz * r) * SC));
        glVertex3v16(floattov16((mx + crx * r) * SC), floattov16((my + r) * SC), floattov16((mz + crz * r) * SC));
        glVertex3v16(floattov16((mx - crx * r) * SC), floattov16((my + r) * SC), floattov16((mz - crz * r) * SC));
        r = 0.065f; glColor(RGB15(31, 31, 24) | BIT(15));
        glVertex3v16(floattov16((mx - crx * r) * SC), floattov16((my - r) * SC), floattov16((mz - crz * r) * SC));
        glVertex3v16(floattov16((mx + crx * r) * SC), floattov16((my - r) * SC), floattov16((mz + crz * r) * SC));
        glVertex3v16(floattov16((mx + crx * r) * SC), floattov16((my + r) * SC), floattov16((mz + crz * r) * SC));
        glVertex3v16(floattov16((mx - crx * r) * SC), floattov16((my + r) * SC), floattov16((mz - crz * r) * SC));
    }
    glEnd();
    if (mode == M_RHOD && state == ST_PLAY) {                  // red/gold threat diamonds over alerted enemies that can see the player
        glBindTexture(0, 0); glBegin(GL_QUADS);
        for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive || !n->st) continue;
            float dx = n->x - px, dz = n->z - pz; if (dx * dx + dz * dz > 46.0f * 46.0f || !n->los) continue;
            float x = n->x, y = n->y + 2.22f, z = n->z, s = 0.13f; if (n->burst > 0) { y = n->y + 2.34f; s = 0.18f; }
            glColor(n->burst > 0 ? RGB15(31, 27, 10) | BIT(15) : RGB15(31, 6, 6) | BIT(15));
            glVertex3v16(floattov16(x * SC), floattov16((y + s) * SC), floattov16(z * SC));
            glVertex3v16(floattov16((x - crx * s * 0.85f) * SC), floattov16((y - s * 0.2f) * SC), floattov16((z - crz * s * 0.85f) * SC));
            glVertex3v16(floattov16(x * SC), floattov16((y - s * 1.2f) * SC), floattov16(z * SC));
            glVertex3v16(floattov16((x + crx * s * 0.85f) * SC), floattov16((y - s * 0.2f) * SC), floattov16((z + crz * s * 0.85f) * SC));
        }
        glEnd();
    }
}
// ---------------------------------------------------------------- action intro effects (ST_INTRO only)
static void rfx_bill(float x, float y, float z, float r, float rx, float rz, float ux, float uy, float uz, u16 col, int al)    // camera-facing square
{
    glPolyFmt(POLY_ALPHA(al) | POLY_CULL_NONE | POLY_ID(1)); glColor(col); glBegin(GL_QUADS);
    glVertex3v16(floattov16((x - rx * r - ux * r) * SC), floattov16((y - uy * r) * SC), floattov16((z - rz * r - uz * r) * SC));
    glVertex3v16(floattov16((x + rx * r - ux * r) * SC), floattov16((y - uy * r) * SC), floattov16((z + rz * r - uz * r) * SC));
    glVertex3v16(floattov16((x + rx * r + ux * r) * SC), floattov16((y + uy * r) * SC), floattov16((z + rz * r + uz * r) * SC));
    glVertex3v16(floattov16((x - rx * r + ux * r) * SC), floattov16((y + uy * r) * SC), floattov16((z - rz * r + uz * r) * SC));
    glEnd();
}
static void rfx_disc(float x, float y, float z, float r, float rx, float rz, float ux, float uy, float uz, u16 col)    // camera-facing 8-sided fan (table trig: no libm calls in the hot path)
{
    static const float c8[8] = { 1.0f, 0.70711f, 0.0f, -0.70711f, -1.0f, -0.70711f, 0.0f, 0.70711f }, s8[8] = { 0.0f, 0.70711f, 1.0f, 0.70711f, 0.0f, -0.70711f, -1.0f, -0.70711f };
    glBegin(GL_TRIANGLES); glColor(col);
    for (int q = 0; q < 8; q++) { int q1 = (q + 1) & 7;
        glVertex3v16(floattov16(x * SC), floattov16(y * SC), floattov16(z * SC));
        glVertex3v16(floattov16((x + (rx * c8[q] + ux * s8[q]) * r) * SC), floattov16((y + uy * s8[q] * r) * SC), floattov16((z + (rz * c8[q] + uz * s8[q]) * r) * SC));
        glVertex3v16(floattov16((x + (rx * c8[q1] + ux * s8[q1]) * r) * SC), floattov16((y + uy * s8[q1] * r) * SC), floattov16((z + (rz * c8[q1] + uz * s8[q1]) * r) * SC)); }
    glEnd();
}
static void rfx_streak(float ax, float ay, float az, float bx, float by, float bz, float w, u16 col, float eex, float eey, float eez)    // world-space tracer streak, billboarded to the lens
{
    float dx = bx - ax, dy = by - ay, dz = bz - az, mx = (ax + bx) * 0.5f - eex, my = (ay + by) * 0.5f - eey, mz = (az + bz) * 0.5f - eez;
    float sx = dy * mz - dz * my, sy = dz * mx - dx * mz, sz = dx * my - dy * mx, sl = sqrtf(sx * sx + sy * sy + sz * sz); if (sl < 1e-4f) return; sx = sx / sl * w; sy = sy / sl * w; sz = sz / sl * w;
    glColor(col);
    glVertex3v16(floattov16((ax - sx) * SC), floattov16((ay - sy) * SC), floattov16((az - sz) * SC));
    glVertex3v16(floattov16((ax + sx) * SC), floattov16((ay + sy) * SC), floattov16((az + sz) * SC));
    glVertex3v16(floattov16((bx + sx) * SC), floattov16((by + sy) * SC), floattov16((bz + sz) * SC));
    glVertex3v16(floattov16((bx - sx) * SC), floattov16((by - sy) * SC), floattov16((bz - sz) * SC));
}
static const float rf_s16[16] = { 0.0f, 0.38268f, 0.70711f, 0.92388f, 1.0f, 0.92388f, 0.70711f, 0.38268f, 0.0f, -0.38268f, -0.70711f, -0.92388f, -1.0f, -0.92388f, -0.70711f, -0.38268f };
static void rfx_fire(float x, float y, float z, float r, float k, float rx, float rz, float ux, float uy, float uz)    // fireball that grows and dies, plus a rising smoke column
{
    float cyf = y + r * 0.35f;
    if (k < 0.62f) { float fk = k / 0.62f; int al = (int)(30.0f - 22.0f * fk); if (al < 4) al = 4;
        glPolyFmt(POLY_ALPHA(al) | POLY_CULL_NONE | POLY_ID(1));
        rfx_disc(x, cyf, z, r * (0.50f + 0.50f * fk), rx, rz, ux, uy, uz, fk < 0.30f ? RGB15(31, 17, 5) | BIT(15) : RGB15(31, 8, 2) | BIT(15));
        if (fk < 0.72f) { int a2 = (int)(31.0f - 12.0f * fk); glPolyFmt(POLY_ALPHA(a2) | POLY_CULL_NONE | POLY_ID(1)); rfx_disc(x, cyf, z, r * (0.16f + 0.18f * fk), rx, rz, ux, uy, uz, RGB15(31, 26, 11) | BIT(15)); } }
    for (int pass = 0; pass < 2; pass++) { int al = pass ? (int)(22.0f - 16.0f * k) : (int)(15.0f - 12.0f * k); if (al < 2) al = 2;
        glPolyFmt(POLY_ALPHA(al) | POLY_CULL_NONE | POLY_ID(1));
        for (int p = pass; p < 8; p += 2) { float ph = k * 1.20f + p * 0.15f; if (ph > 1.45f) continue; int qa = (int)(ph * 19.0f) & 15;
            float sx = x + ph * 2.4f + rf_s16[(qa + p * 3) & 15] * 0.45f, sy = y + 0.8f + ph * r * 2.4f, sz = z - ph * 1.2f + rf_s16[(qa + p * 5 + 4) & 15] * 0.4f;
            rfx_disc(sx, sy, sz, r * (0.24f + 0.46f * ph) * (pass ? 0.72f : 1.0f), rx, rz, ux, uy, uz, pass ? (ph < 0.45f ? RGB15(14, 13, 12) | BIT(15) : RGB15(21, 20, 18) | BIT(15)) : RGB15(8, 8, 8) | BIT(15)); } }
}
static void rfx_heli(float x, float y, float z, float yaw, float spin)    // Alouette III gunship: lit mesh body and a spinning three-blade rotor
{
    glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(180.0f - yaw * 57.29578f);
    glCallList(mdl_dl[VM_HELI]);
    glPushMatrix(); glTranslatef(0.0f, 2.16f * SC, 0.05f * SC); glRotateY(spin); glCallList(mdl_dl[VM_ROTOR]); glPopMatrix(1);
    glPopMatrix(1);
}
static void rfx_rider(float x, float z, float yaw, float phase, float swing, float aim, int firing, int lod)    // mounted SAS trooper on the horse model, firing from the saddle
{
    float y = floor_at(x, z, 24.0f, 0.5f);
    glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(180.0f - yaw * 57.29578f);
    glCallList(mdl_dl[VM_HORSE]);
    { float g = sinf(phase) * swing * 57.29578f; static const float lxz[4][2] = { { -0.22f, 0.72f }, { 0.22f, 0.72f }, { -0.22f, -0.70f }, { 0.22f, -0.70f } }; static const float sg[4] = { 1.0f, -1.0f, -1.0f, 1.0f };
      for (int k = 0; k < 4; k++) { glPushMatrix(); glTranslatef(lxz[k][0] * SC, 1.06f * SC, lxz[k][1] * SC); glRotateX(g * sg[k]); glCallList(mdl_dl[VM_LEG]); glPopMatrix(1); } }
    glPushMatrix(); glTranslatef(0.0f, 0.70f * SC, 0.0f);
    glCallList(sdl[4][lod][SMP_TORSO]);
    glPushMatrix(); glTranslatef(0.255f * SC, 1.40f * SC, 0.0f); glRotateX(-(52.0f + 22.0f * aim + (firing ? 4.0f : 0.0f))); glTranslatef(-0.255f * SC, -1.40f * SC, 0.0f); glCallList(sdl[4][lod][SMP_ARM]); glPopMatrix(1);
    glCallList(sdl[4][lod][SMP_HEAD]);
    glPopMatrix(1);
    glPopMatrix(1);
}
static void rfx_soldier(float x, float z, float yaw, float aim, float anim, int firing)    // C Squadron SAS trooper (palette 4 lathe model) at a world spot
{
    float y = floor_at(x, z, 24.0f, 0.5f), dx = x - px, dz = z - pz, d2 = dx * dx + dz * dz; if (d2 > 60.0f * 60.0f) return;
    int lod = d2 < 7.0f * 7.0f ? 0 : 1;
    float armA = 9.0f + 52.0f * aim + sinf(anim) * 5.0f * (1.0f - aim) + (firing ? 4.0f : 0.0f), sw = sinf(anim) * 26.0f;
    glPushMatrix(); glTranslatef(x * SC, (y + 0.018f * fabsf(sinf(anim))) * SC, z * SC); glRotateY(180.0f - yaw * 57.29578f);
    glPushMatrix(); glTranslatef(-0.112f * SC, 0.88f * SC, 0.0f); glRotateX(sw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[4][lod][SMP_LEG]); glPopMatrix(1);
    glPushMatrix(); glTranslatef(0.112f * SC, 0.88f * SC, 0.0f); glRotateX(-sw); glTranslatef(0.0f, -0.88f * SC, 0.0f); glCallList(sdl[4][lod][SMP_LEG]); glPopMatrix(1);
    glCallList(sdl[4][lod][SMP_TORSO]);
    if (sdl[4][lod][SMP_ARM]) { glPushMatrix(); glTranslatef(0.255f * SC, 1.40f * SC, 0.0f); glRotateX(-armA); glTranslatef(-0.255f * SC, -1.40f * SC, 0.0f); glCallList(sdl[4][lod][SMP_ARM]); glPopMatrix(1); }
    glCallList(sdl[4][lod][SMP_HEAD]);
    glPopMatrix(1);
}
static void rhod_intro_fx(int ie, float eex, float eey, float eez, float rx, float rz, float ux, float uy, float uz)
{
    float fe = (float)ie;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1 | POLY_ID(1)); glColor(RGB15(31, 31, 31) | BIT(15)); glBindTexture(0, 0);
    // 1. Alouette III gunships: K-car lead and wingman, the strafing pass and the climb over the burning camp
    for (int h = 0; h < 4; h++) { if (!rfx_heli_on(h, fe)) continue; float hx, hy, hz, hyw; rfx_heli_pos(h, fe, &hx, &hy, &hz, &hyw);
        float ddx = hx - eex, ddz = hz - eez; if (ddx * ddx + ddz * ddz > 78.0f * 78.0f) continue;
        rfx_heli(hx, hy, hz, hyw, (float)((frames * 34 + h * 120) & 1023) * 0.3515625f); }
    // 2. mounted SAS troopers: the flank ride in shot 2 and the charge past the lens in the finale
    for (int g = 0; g < 2; g++) {
        int n = g ? 2 : 4; float t0 = g ? (float)RI_S4 - 2.0f : (float)RI_S2 - 4.0f, t1 = g ? (float)(RI_END + 16) : (float)(RI_S3 + 10);
        if (fe < t0 || fe > t1) continue;
        for (int i = 0; i < n; i++) { float x, z, yw; rfx_rider_pos(g, i, fe, &x, &z, &yw);
            float ph = fe * 0.66f + i * 1.7f; int lob = ((ie + i * 5) % 18) < 7;
            rfx_rider(x, z, yw, ph, 0.62f, 1.0f, lob, 1); } }
    // 3. dismounted troopers in the gate fight
    if (fe >= RI_S3 && fe < RI_S4) { float pr = (fe - RI_S3) / (float)(RI_S4 - RI_S3);
        for (int i = 0; i < 4; i++) { const RhFg *f = &rfx_fg4[i]; float x = f->x0 + (f->x1 - f->x0) * pr, z = f->z0 + (f->z1 - f->z0) * pr;
            rfx_soldier(x, z, atan2f(f->tx - x, -(f->tz - z)), 1.0f, fe * 0.24f + i * 1.9f, ((ie + f->ph) % 24) < 8); } }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBindTexture(0, 0); glDisable(GL_FOG);
    // 4. rockets riding the gunships' fire onto the camp
    { static const s16 rk_t[8] = { 26, 36, 46, 56, 478, 484, 494, 508 }; static const s8 rk_h[8] = { 0, 1, 0, 1, 3, 3, 3, 3 }; static const s8 rk_b[8] = { 0, 1, 2, 3, 14, 15, 16, 17 };
      glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBegin(GL_QUADS);
      for (int r = 0; r < 8; r++) { if (rk_b[r] >= rfx_nfb) continue; int t = rk_t[r], bt = rfx_fb[rk_b[r]].t; if (ie < t || ie > bt) continue;
          float jx, jy, jz, jyaw; rfx_heli_pos(rk_h[r], (float)t, &jx, &jy, &jz, &jyaw);
          float tx2 = rfx_fb[rk_b[r]].x, tz2 = rfx_fb[rk_b[r]].z, f = (float)(ie - t) / (float)(bt - t);
          float fdx = sinf(jyaw), fdz = -cosf(jyaw), ax = jx + fdx * 1.4f, az = jz + fdz * 1.4f, ay = jy - 0.55f;
          float hx = ax + (tx2 - ax) * f, hy = ay + (0.5f - ay) * f, hz = az + (tz2 - az) * f, f2 = f - 0.24f; if (f2 < 0) f2 = 0;
          float lx = ax + (tx2 - ax) * f2, ly = ay + (0.5f - ay) * f2, lz = az + (tz2 - az) * f2;
          rfx_streak(lx, ly, lz, hx, hy, hz, 0.12f, RGB15(31, 24, 10) | BIT(15), eex, eey, eez);
          rfx_streak(lx, ly, lz, hx, hy, hz, 0.05f, RGB15(31, 31, 24) | BIT(15), eex, eey, eez); }
      glEnd();
    }
    // 5. door-gun bursts from the gunships, friendly rifles from the saddle and the ground, enemy return fire
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBegin(GL_QUADS);
    for (int h = 0; h < 4; h++) { int on = h < 2 ? (ie >= 14 && ie < 128) : h == 2 ? (ie >= 338 && ie < 478) : (ie >= 482 && ie < RI_END - 6); if (!on || ((ie + h * 2) % 5) >= 2) continue;
        float hx, hy, hz, hyw; rfx_heli_pos(h, fe, &hx, &hy, &hz, &hyw);
        int gx = (int)(fmodf(fe * 0.37f + h * 1.9f, 1.0f) * 16384.0f) & 7;
        static const s8 tgx[8] = { -6, 2, 8, -9, 5, 0, 10, -3 }, tgz[8] = { -4, 2, -6, 3, 5, -2, 1, 6 };
        float tx2 = rfx_gx + rfx_rx * tgx[gx] + sinf(fe * 0.9f + h) * 1.2f, tz2 = rfx_gz + rfx_rz * tgx[gx] + cosf(fe * 0.8f + h) * 1.2f;
        float ty2 = 0.5f + 1.0f * fabsf(sinf(fe * 0.6f + h));
        float fx2 = sinf(hyw), fz2 = -cosf(hyw);
        rfx_streak(hx + fx2 * 1.2f, hy - 0.72f, hz + fz2 * 1.2f, tx2, ty2, tz2, 0.05f, RGB15(31, 27, 12) | BIT(15), eex, eey, eez); }
    for (int g = 0; g < 2; g++) { int n = g ? 2 : 4; float t0 = g ? (float)RI_S4 : (float)RI_S2, t1 = g ? (float)(RI_END + 10) : (float)(RI_S3 + 4); if (fe < t0 || fe >= t1) continue;
        int gg[4]; rhod_fx_near(rfx_gx, rfx_gz, gg, 4);
        for (int i = 0; i < n; i++) { int ph = ((ie + i * 5) % 18); if (ph >= 7) continue;
            float x, z, yw; rfx_rider_pos(g, i, fe, &x, &z, &yw);
            float mx = x + sinf(yw) * 1.25f, mz = z - cosf(yw) * 1.25f, my = floor_at(x, z, 24.0f, 0.5f) + 2.02f;
            int ti = gg[i & 3] >= 0 ? gg[i & 3] : 0; if (!nen) ti = -1;
            float tx2 = ti >= 0 ? en[ti].x : rfx_gx, ty2 = ti >= 0 ? en[ti].y + 1.2f : 1.2f, tz2 = ti >= 0 ? en[ti].z : rfx_gz;
            rfx_streak(mx, my, mz, tx2, ty2, tz2, 0.05f, RGB15(31, 28, 13) | BIT(15), eex, eey, eez); } }
    if (ie >= RI_S3 && ie < RI_S4) { float pr = (ie - RI_S3) / (float)(RI_S4 - RI_S3);
        for (int i = 0; i < 4; i++) { if (((ie + rfx_fg4[i].ph) % 24) >= 8 || ((ie + i) & 1)) continue;
            const RhFg *f = &rfx_fg4[i]; float x = f->x0 + (f->x1 - f->x0) * pr, z = f->z0 + (f->z1 - f->z0) * pr, yw = atan2f(f->tx - x, -(f->tz - z));
            float mx = x + sinf(yw) * 1.02f, mz = z - cosf(yw) * 1.02f, my = floor_at(x, z, 24.0f, 0.5f) + 1.42f;
            float tx2 = f->tx + sinf(ie * 1.7f + i * 2.1f) * 0.8f, tz2 = f->tz + cosf(ie * 1.3f + i * 1.3f) * 0.8f, ty2 = 0.7f + 0.7f * fabsf(sinf(ie * 0.9f + i));
            rfx_streak(mx, my, mz, tx2, ty2, tz2, 0.05f, RGB15(31, 28, 13) | BIT(15), eex, eey, eez); } }
    { float t0 = (float)RI_S2 + 10.0f, t1 = (float)RI_S3 + 70.0f; if (fe >= t0 && fe < t1) {
        int gg[4]; rhod_fx_near(rfx_gx, rfx_gz, gg, 4);
        for (int k = 0; k < 4; k++) { int gi = gg[k]; if (gi < 0 || ((ie + k * 7) % 30) >= 12 || ((ie + k) & 1)) continue;
            float esx = -14.0f + k * 4.0f, esz = rfx_gd - 14.0f + k * 0.8f, ex2 = rfx_px(esx, esz) + sinf(fe * 0.12f + k) * 1.2f, ez2 = rfx_pz(esx, esz), ey2 = 1.0f + 0.6f * fabsf(sinf(fe * 0.09f + k * 2.0f));
            rfx_streak(en[gi].x, en[gi].y + 1.38f, en[gi].z, ex2, ey2, ez2, 0.05f, RGB15(31, 12, 5) | BIT(15), eex, eey, eez); } } }
    glEnd();
    // 6. muzzle flashes at the riders' rifles and the dismounted troopers
    for (int g = 0; g < 2; g++) { int n = g ? 2 : 4; float t0 = g ? (float)RI_S4 : (float)RI_S2, t1 = g ? (float)(RI_END + 10) : (float)(RI_S3 + 4); if (fe < t0 || fe >= t1) continue;
        for (int i = 0; i < n; i++) { if (((ie + i * 5) % 18) >= 7) continue; if (!fr_room(3u, 9u)) continue;
            float x, z, yw; rfx_rider_pos(g, i, fe, &x, &z, &yw);
            float mx = x + sinf(yw) * 1.3f, mz = z - cosf(yw) * 1.3f, my = floor_at(x, z, 24.0f, 0.5f) + 2.04f;
            rfx_bill(mx, my, mz, 0.30f + 0.06f * ((ie + i) & 1), rx, rz, ux, uy, uz, RGB15(31, 24, 8) | BIT(15), 30);
            rfx_bill(mx, my, mz, 0.12f, rx, rz, ux, uy, uz, RGB15(31, 31, 22) | BIT(15), 31); } }
    if (ie >= RI_S3 && ie < RI_S4) { float pr = (ie - RI_S3) / (float)(RI_S4 - RI_S3);
        for (int i = 0; i < 4; i++) { if (((ie + rfx_fg4[i].ph) % 24) >= 8) continue; if (!fr_room(3u, 9u)) continue;
            const RhFg *f = &rfx_fg4[i]; float x = f->x0 + (f->x1 - f->x0) * pr, z = f->z0 + (f->z1 - f->z0) * pr, yw = atan2f(f->tx - x, -(f->tz - z));
            float mx = x + sinf(yw) * 1.02f, mz = z - cosf(yw) * 1.02f, my = floor_at(x, z, 24.0f, 0.5f) + 1.42f;
            rfx_bill(mx, my, mz, 0.22f + 0.05f * ((ie + i) & 1), rx, rz, ux, uy, uz, RGB15(31, 26, 10) | BIT(15), 28);
            rfx_bill(mx, my, mz, 0.09f, rx, rz, ux, uy, uz, RGB15(31, 31, 24) | BIT(15), 31); } }
    // 7. fireballs and smoke columns
    for (int b = 0; b < rfx_nfb; b++) { int d = ie - rfx_fb[b].t; if (d < 0 || d >= 50) continue; if (!fr_room(48u, 300u)) continue;
        rfx_fire(rfx_fb[b].x, 0.30f, rfx_fb[b].z, rfx_fb[b].r, d / 50.0f, rx, rz, ux, uy, uz); }
    glEnable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
}
// Prebuilt soldier mesh: quads in model space (1 m = 256 units, same as the world v16 scale; w = leg stride weight)
enum { SW_SKIN = 0, SW_TROU, SW_TUNIC, SW_BOOT, SW_WEB, SW_HAT, SW_STEEL, SW_WOOD };
typedef struct { s16 x, y, z; s8 w; u8 sw; } MV;
typedef struct { MV v[4]; u8 sw, fac; } MF;
#define MFMAX 190
static MF smesh[3][MFMAX]; static int smesh_n[3], sm_lod;
static u8 mfac(float nx, float ny, float nz)
{
    float d = nx * -0.35f + ny * 0.78f + nz * 0.52f; int f = 24 + (int)(d * 9.0f); if (f < 16) f = 16; if (f > 31) f = 31; return (u8)f;
}
static MV mv(float x, float y, float z, int sw, int w) { MV m; m.x = (s16)(x * 256.0f); m.y = (s16)(y * 256.0f); m.z = (s16)(z * 256.0f); m.w = (s8)w; m.sw = (u8)sw; return m; }
static void mf_add(MV a, MV b, MV c, MV d, u8 sw, float nx, float ny, float nz)
{
    int L = sm_lod; if (smesh_n[L] >= MFMAX) return; MF *f = &smesh[L][smesh_n[L]++];
    f->v[0] = a; f->v[1] = b; f->v[2] = c; f->v[3] = d; f->sw = sw; f->fac = mfac(nx, ny, nz);
}
static void m_prism(float cx, float cz, float y0, float y1, float r0, float r1, int n, int sw, int w0, int w1)
{
    for (int i = 0; i < n; i++) {
        float a0 = i * 6.2831853f / n, a1 = (i + 1) * 6.2831853f / n, am = (a0 + a1) * 0.5f, s0 = sinf(a0), c0 = cosf(a0), s1 = sinf(a1), c1 = cosf(a1);
        mf_add(mv(cx + s0 * r0, y0, cz + c0 * r0, sw, w0), mv(cx + s1 * r0, y0, cz + c1 * r0, sw, w0), mv(cx + s1 * r1, y1, cz + c1 * r1, sw, w1), mv(cx + s0 * r1, y1, cz + c0 * r1, sw, w1), sw, sinf(am), 0.0f, cosf(am));
    }
}
static void m_tube(float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1, int n, int sw)
{
    float ux = x1 - x0, uy = y1 - y0, uz = z1 - z0, l = sqrtf(ux * ux + uy * uy + uz * uz); if (l < 1e-4f) return; ux /= l; uy /= l; uz /= l;
    float sx = 0, sy = 1, sz = 0; if (fabsf(uy) > 0.9f) { sx = 1; sy = 0; }
    float px = uy * sz - uz * sy, py = uz * sx - ux * sz, pz = ux * sy - uy * sx, pl = sqrtf(px * px + py * py + pz * pz); if (pl < 1e-5f) return; px /= pl; py /= pl; pz /= pl;
    float qx = uy * pz - uz * py, qy = uz * px - ux * pz, qz = ux * py - uy * px;
    for (int i = 0; i < n; i++) {
        float a0 = i * 6.2831853f / n, a1 = (i + 1) * 6.2831853f / n, am = (a0 + a1) * 0.5f;
        float ca0 = cosf(a0), sa0 = sinf(a0), ca1 = cosf(a1), sa1 = sinf(a1), cam = cosf(am), sam = sinf(am);
        float d0x = px * ca0 + qx * sa0, d0y = py * ca0 + qy * sa0, d0z = pz * ca0 + qz * sa0;
        float d1x = px * ca1 + qx * sa1, d1y = py * ca1 + qy * sa1, d1z = pz * ca1 + qz * sa1;
        mf_add(mv(x0 + d0x * r0, y0 + d0y * r0, z0 + d0z * r0, sw, 0), mv(x0 + d1x * r0, y0 + d1y * r0, z0 + d1z * r0, sw, 0), mv(x1 + d1x * r1, y1 + d1y * r1, z1 + d1z * r1, sw, 0), mv(x1 + d0x * r1, y1 + d0y * r1, z1 + d0z * r1, sw, 0), sw, px * cam + qx * sam, py * cam + qy * sam, pz * cam + qz * sam);
    }
}
static void build_soldiers(void)
{
    for (sm_lod = 0; sm_lod < 3; sm_lod++) { smesh_n[sm_lod] = 0;
        int ns = sm_lod == 0 ? 5 : 4, nt = sm_lod == 0 ? 4 : sm_lod == 1 ? 3 : 0;
        if (sm_lod < 2) {
            for (int sd = -1; sd <= 1; sd += 2) {
                int w = sd > 0 ? 120 : -120;
                m_prism(sd * 0.115f, 0.0f, 0.02f, 0.80f, 0.085f, 0.105f, ns, SW_TROU, w, 0);
                if (sm_lod == 0) m_prism(sd * 0.115f, 0.035f, 0.0f, 0.15f, 0.092f, 0.10f, ns, SW_BOOT, w, w);
            }
            m_prism(0.0f, 0.0f, 0.80f, 1.42f, 0.20f, 0.245f, ns, SW_TUNIC, 0, 0);
            if (sm_lod == 0) {
                m_prism(0.0f, 0.0f, 0.775f, 0.855f, 0.228f, 0.228f, 5, SW_WEB, 0, 0);
                m_prism(-0.10f, 0.21f, 0.98f, 1.16f, 0.055f, 0.055f, 4, SW_WEB, 0, 0);
                m_prism(0.10f, 0.21f, 0.98f, 1.16f, 0.055f, 0.055f, 4, SW_WEB, 0, 0);
                m_prism(0.0f, 0.0f, 1.34f, 1.46f, 0.07f, 0.075f, 5, SW_SKIN, 0, 0);
            }
            if (sm_lod < 2) m_prism(0.0f, -0.245f, 0.92f, 1.30f, 0.13f, 0.12f, 4, SW_WEB, 0, 0);
            m_prism(0.0f, 0.0f, 1.42f, 1.64f, 0.135f, 0.145f, ns, SW_SKIN, 0, 0);
            m_prism(0.0f, 0.0f, 1.60f, 1.645f, 0.34f, 0.15f, ns + 2, SW_HAT, 0, 0);
            m_prism(0.0f, 0.0f, 1.63f, 1.78f, 0.155f, 0.10f, ns, SW_HAT, 0, 0);
            m_tube(0.23f, 1.32f, 0.0f, 0.29f, 1.08f, 0.10f, 0.065f, 0.055f, nt, SW_TUNIC);
            m_tube(0.29f, 1.08f, 0.10f, 0.16f, 1.03f, 0.27f, 0.052f, 0.045f, nt, SW_SKIN);
            m_tube(-0.23f, 1.32f, 0.0f, -0.20f, 1.06f, 0.20f, 0.065f, 0.055f, nt, SW_TUNIC);
            m_tube(-0.20f, 1.06f, 0.20f, -0.02f, 1.06f, 0.46f, 0.052f, 0.045f, nt, SW_SKIN);
            m_tube(0.17f, 1.05f, 0.12f, 0.16f, 1.07f, 0.30f, 0.035f, 0.03f, nt, SW_WOOD);
            m_tube(0.16f, 1.07f, 0.30f, 0.14f, 1.10f, 0.92f, 0.022f, 0.016f, nt, SW_STEEL);
            if (sm_lod == 0) m_tube(0.16f, 1.09f, 0.34f, 0.15f, 0.86f, 0.38f, 0.03f, 0.025f, 4, SW_STEEL);
        } else {
            m_prism(0.0f, 0.0f, 0.02f, 0.82f, 0.15f, 0.20f, 4, SW_TROU, 0, 0);
            m_prism(0.0f, 0.0f, 0.80f, 1.42f, 0.21f, 0.25f, 4, SW_TUNIC, 0, 0);
            m_prism(0.0f, 0.0f, 1.42f, 1.65f, 0.14f, 0.145f, 4, SW_SKIN, 0, 0);
            m_prism(0.0f, 0.0f, 1.60f, 1.66f, 0.34f, 0.16f, 5, SW_HAT, 0, 0);
            m_tube(0.17f, 1.05f, 0.12f, 0.15f, 1.10f, 0.88f, 0.03f, 0.02f, 3, SW_STEEL);
        }
    }
    for (int k = 0; k < 24; k++) { float a0 = k * 0.2617994f, a1 = (k + 1) * 0.2617994f;      // smooth profiles so neighbouring segments meet
        float h0 = 12.0f + 4.5f * sinf(a0 * 3.0f + 0.6f) + 2.5f * sinf(a0 * 7.0f + 1.9f) + 1.5f * sinf(a0 * 13.0f + 0.3f);
        float h1 = 12.0f + 4.5f * sinf(a1 * 3.0f + 0.6f) + 2.5f * sinf(a1 * 7.0f + 1.9f) + 1.5f * sinf(a1 * 13.0f + 0.3f);
        float s0 = sinf(a0), c0 = cosf(a0), s1 = sinf(a1), c1 = cosf(a1); const float R0 = 92.0f, R1 = 82.0f, R2 = 72.0f, R3 = 61.0f; s16 *rv = ridge_v[k];
        rv[0] = floattov16((s0 * R0) * SC); rv[1] = floattov16(-3.0f * SC); rv[2] = floattov16((-c0 * R0) * SC);
        rv[3] = floattov16((s1 * R0) * SC); rv[4] = floattov16(-3.0f * SC); rv[5] = floattov16((-c1 * R0) * SC);
        rv[6] = floattov16((s1 * R1) * SC); rv[7] = floattov16(h1 * 0.32f * SC); rv[8] = floattov16((-c1 * R1) * SC);
        rv[9] = floattov16((s0 * R1) * SC); rv[10] = floattov16(h0 * 0.32f * SC); rv[11] = floattov16((-c0 * R1) * SC);
        rv[12] = floattov16((s1 * R2) * SC); rv[13] = floattov16(h1 * 0.68f * SC); rv[14] = floattov16((-c1 * R2) * SC);
        rv[15] = floattov16((s0 * R2) * SC); rv[16] = floattov16(h0 * 0.68f * SC); rv[17] = floattov16((-c0 * R2) * SC);
        rv[18] = floattov16((s1 * R3) * SC); rv[19] = floattov16(h1 * SC); rv[20] = floattov16((-c1 * R3) * SC);
        rv[21] = floattov16((s0 * R3) * SC); rv[22] = floattov16(h0 * SC); rv[23] = floattov16((-c0 * R3) * SC);
        float m0 = 24.0f + 7.5f * sinf(a0 * 2.0f + 1.3f) + 4.0f * sinf(a0 * 5.0f + 0.2f) + 2.5f * sinf(a0 * 9.0f + 2.0f);     // far range behind the hills
        float m1 = 24.0f + 7.5f * sinf(a1 * 2.0f + 1.3f) + 4.0f * sinf(a1 * 5.0f + 0.2f) + 2.5f * sinf(a1 * 9.0f + 2.0f);
        s16 *mv = mtn_v[k]; const float M0 = 124.0f, M1 = 115.0f, M2 = 105.0f;
        mv[0] = floattov16((s0 * M0) * SC); mv[1] = floattov16(-4.0f * SC); mv[2] = floattov16((-c0 * M0) * SC);
        mv[3] = floattov16((s1 * M0) * SC); mv[4] = floattov16(-4.0f * SC); mv[5] = floattov16((-c1 * M0) * SC);
        mv[6] = floattov16((s1 * M1) * SC); mv[7] = floattov16(m1 * 0.55f * SC); mv[8] = floattov16((-c1 * M1) * SC);
        mv[9] = floattov16((s0 * M1) * SC); mv[10] = floattov16(m0 * 0.55f * SC); mv[11] = floattov16((-c0 * M1) * SC);
        mv[12] = floattov16((s1 * M2) * SC); mv[13] = floattov16(m1 * SC); mv[14] = floattov16((-c1 * M2) * SC);
        mv[15] = floattov16((s0 * M2) * SC); mv[16] = floattov16(m0 * SC); mv[17] = floattov16((-c0 * M2) * SC); }
}
static int sd_prep(const En *n, float cfx, float cfz, int *ox, int *oy, int *oz, int *cy, int *sy, int *scl, int *stride, int *lod)
{
    float dx = n->x - px, dz = n->z - pz, d2 = dx * dx + dz * dz;
    if (d2 > 34.0f * 34.0f) return 0; if (d2 > 2.25f && dx * cfx + dz * cfz < -1.2f) return 0;
    const Et *t = &ET[n->type]; *lod = d2 < 4.5f * 4.5f ? 0 : d2 < 12.0f * 12.0f ? 1 : 2;
    float sc = t->scale / 100.0f; if (sc < 0.6f) sc = 0.6f;
    *ox = (int)(n->x * 256.0f); *oy = (int)(n->y * 256.0f); *oz = (int)(n->z * 256.0f);
    *cy = (int)(cosf(n->yaw) * 4096.0f); *sy = (int)(sinf(n->yaw) * 4096.0f); *scl = (int)(sc * 4096.0f);
    *stride = (int)(sinf(n->anim) * 0.22f * 256.0f * sc);
    return 1;
}
static void sd_vert(v16 *X, v16 *Y, v16 *Z, int lx, int ly, int lz, int ox, int oy, int oz, int cy, int sy, int scl, int stride, int w)
{
    lz += (stride * w) >> 7;
    int rx = (lx * cy + lz * sy) >> 12, rz = (-lx * sy - lz * cy) >> 12;
    *X = (v16)(ox + ((rx * scl) >> 12)); *Y = (v16)(oy + ((ly * scl) >> 12)); *Z = (v16)(oz + ((rz * scl) >> 12));
}
static void draw_soldiers(float cfx, float cfz, float crx, float crz)
{
    int anyface = 0;
    glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_QUADS);
    for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue; int ox, oy, oz, cy, sy, scl, stride, lod;
        if (!sd_prep(n, cfx, cfz, &ox, &oy, &oz, &cy, &sy, &scl, &stride, &lod)) continue; if (lod < 2) anyface = 1;
        u16 base = ET[n->type].col | BIT(15); u16 pal[8];
        pal[SW_SKIN] = RGB15(23, 15, 10) | BIT(15); pal[SW_TROU] = shade(base, 20); pal[SW_TUNIC] = shade(base, 30); pal[SW_BOOT] = RGB15(9, 6, 4) | BIT(15);
        pal[SW_WEB] = RGB15(15, 13, 9) | BIT(15); pal[SW_HAT] = shade(base, 25); pal[SW_STEEL] = RGB15(9, 10, 11) | BIT(15); pal[SW_WOOD] = RGB15(12, 7, 4) | BIT(15);
        if (n->hurt > 0) for (int k = 0; k < 8; k++) pal[k] = RGB15(31, 25, 17) | BIT(15);
        const MF *m = smesh[lod]; int cnt = smesh_n[lod];
        for (int f = 0; f < cnt; f++) { const MF *q = &m[f]; glColor(shade(pal[q->sw & 7], q->fac));
            for (int k = 0; k < 4; k++) { v16 X, Y, Z; sd_vert(&X, &Y, &Z, q->v[k].x, q->v[k].y, q->v[k].z, ox, oy, oz, cy, sy, scl, stride, q->v[k].w); glVertex3v16(X, Y, Z); } }
        if (n->burst > 0 && lod < 2) {                       // muzzle flash at the enemy rifle
            v16 X, Y, Z; sd_vert(&X, &Y, &Z, 36, 287, 244, ox, oy, oz, cy, sy, scl, 0, 0); int r = 20, r2 = 9;
            u16 fc = RGB15(31, 28, 12) | BIT(15); glColor(fc);
            glVertex3v16((v16)(X - (int)(crx * r)), (v16)(Y - r), (v16)(Z - (int)(crz * r))); glVertex3v16((v16)(X + (int)(crx * r)), (v16)(Y - r), (v16)(Z + (int)(crz * r)));
            glVertex3v16((v16)(X + (int)(crx * r)), (v16)(Y + r), (v16)(Z + (int)(crz * r))); glVertex3v16((v16)(X - (int)(crx * r)), (v16)(Y + r), (v16)(Z - (int)(crz * r)));
            glColor(RGB15(31, 31, 24) | BIT(15));
            glVertex3v16((v16)(X - (int)(crx * r2)), (v16)(Y - r2), (v16)(Z - (int)(crz * r2))); glVertex3v16((v16)(X + (int)(crx * r2)), (v16)(Y - r2), (v16)(Z + (int)(crz * r2)));
            glVertex3v16((v16)(X + (int)(crx * r2)), (v16)(Y + r2), (v16)(Z + (int)(crz * r2))); glVertex3v16((v16)(X - (int)(crx * r2)), (v16)(Y + r2), (v16)(Z - (int)(crz * r2)));
        }
    }
    glEnd();
    if (anyface) {                                           // pixel-art face cards on the head front (near and middle distance)
        glBindTexture(0, faceTex); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glColor(RGB15(31, 31, 31) | BIT(15));
        glBegin(GL_QUADS);
        for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue; int ox, oy, oz, cy, sy, scl, stride, lod;
            if (!sd_prep(n, cfx, cfz, &ox, &oy, &oz, &cy, &sy, &scl, &stride, &lod) || lod >= 2) continue;
            v16 X0, Y0, Z0, X1, Y1, Z1, X2, Y2, Z2, X3, Y3, Z3;
            sd_vert(&X0, &Y0, &Z0, -21, 421, 40, ox, oy, oz, cy, sy, scl, 0, 0);
            sd_vert(&X1, &Y1, &Z1, 21, 421, 40, ox, oy, oz, cy, sy, scl, 0, 0);
            sd_vert(&X2, &Y2, &Z2, 21, 373, 40, ox, oy, oz, cy, sy, scl, 0, 0);
            sd_vert(&X3, &Y3, &Z3, -21, 373, 40, ox, oy, oz, cy, sy, scl, 0, 0);
            glTexCoord2t16(0, 0); glVertex3v16(X0, Y0, Z0); glTexCoord2t16(512, 0); glVertex3v16(X1, Y1, Z1);
            glTexCoord2t16(512, 512); glVertex3v16(X2, Y2, Z2); glTexCoord2t16(0, 512); glVertex3v16(X3, Y3, Z3);
        }
        glEnd(); glBindTexture(0, 0);
    }
}
// ---------------------------------------------------------------- first-person rifle viewmodel (pre-rendered 128x128 RSPR weapon art)
static void overlay_quad(float x0, float y0, float x1, float y1, u16 c);
static void overlay_qz(float x0, float y0, float x1, float y1, u16 c, float z);
static void draw_knife_swing(void)    // melee: combat knife cut-out swung across the view with a pale slash arc
{
    float t = (18 - rhod_melee) / 18.0f; if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
    float ang = 0.85f - t * 2.55f, cx = 0.058f - t * 0.115f, cy = -0.040f + 0.055f * sinf(t * 3.14159f);
    float hs = 0.058f, z = -0.106f, ca = cosf(ang), sa = sinf(ang);
    glDisable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2));
    int tex = tKnifeCut ? tKnifeCut : tBushCut;
    if (tex) {
        glBindTexture(0, tex); glColor(RGB15(31, 31, 31) | BIT(15));
        glBegin(GL_QUADS);
        glTexCoord2t16(0, 0); glVertex3v16(floattov16(cx - hs * ca + hs * sa), floattov16(cy + hs * sa + hs * ca), floattov16(z));
        glTexCoord2t16(2048, 0); glVertex3v16(floattov16(cx + hs * ca + hs * sa), floattov16(cy - hs * sa + hs * ca), floattov16(z));
        glTexCoord2t16(2048, 2048); glVertex3v16(floattov16(cx + hs * ca - hs * sa), floattov16(cy - hs * sa - hs * ca), floattov16(z));
        glTexCoord2t16(0, 2048); glVertex3v16(floattov16(cx - hs * ca - hs * sa), floattov16(cy + hs * sa - hs * ca), floattov16(z));
        glEnd(); glBindTexture(0, 0);
    }
    if (t > 0.15f && t < 0.8f) {              // slash arc trail fading along the swing
        float k = sinf((t - 0.15f) / 0.65f * 3.14159f), r0 = 0.050f, r1 = 0.095f, wd = 0.0055f * k + 0.001f;
        glPolyFmt(POLY_ALPHA(30) | POLY_CULL_NONE | POLY_ID(2));
        glBegin(GL_QUADS);
        for (int i = 0; i < 5; i++) {
            float a0 = 0.70f - (i * 0.20f) - t * 0.5f, a1 = a0 - 0.18f, al = i / 5.0f;
            u16 sc = al < 0.35f ? RGB15(31, 31, 26) | BIT(15) : al < 0.7f ? RGB15(27, 28, 24) | BIT(15) : RGB15(20, 21, 19) | BIT(15);
            glColor(sc);
            glVertex3v16(floattov16(0.018f + cosf(a0) * r0), floattov16(-0.012f + sinf(a0) * r0), floattov16(-0.105f));
            glVertex3v16(floattov16(0.018f + cosf(a0) * (r1 - wd)), floattov16(-0.012f + sinf(a0) * (r1 - wd)), floattov16(-0.105f));
            glVertex3v16(floattov16(0.018f + cosf(a1) * (r1 - wd)), floattov16(-0.012f + sinf(a1) * (r1 - wd)), floattov16(-0.105f));
            glVertex3v16(floattov16(0.018f + cosf(a1) * r0), floattov16(-0.012f + sinf(a1) * r0), floattov16(-0.105f));
        }
        glEnd();
    }
    glEnable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2));
}
static void draw_gun(void)
{
    if (rhod_melee > 0) { draw_knife_swing(); return; }
    int wi = wsel >= 0 && wsel < 4 ? wsel : 0; if (!rSprT[4 + wi]) return;
    float ads = rhod_ads / 100.0f, rld = reload > 0 ? sinf((1.0f - reload / (float)(rhod_reload_t ? rhod_reload_t : 1)) * 3.14159f) : 0;
    float mel = rhod_melee > 0 ? sinf((18 - rhod_melee) / 18.0f * 3.14159f) : 0, wb = (1.0f - ads) * (onground ? 1.0f : 0.3f);
    float ox = sinf(bob) * 0.0012f * wb - 0.034f * ads - mel * 0.034f + rld * 0.003f + sinf(frames * 0.045f) * 0.0005f * ads;
    float oy = cosf(bob * 0.5f) * 0.0010f * wb + 0.002f * ads - mel * 0.006f + rhod_recoil * 0.00035f - rld * 0.018f - (rhod_raise > 0 ? rhod_raise / 20.0f * 0.055f : 0.0f) + cosf(frames * 0.045f) * 0.0004f * ads;
    float sz = 0.082f * (1.0f + 0.22f * ads), x1 = 0.095f + ox, x0 = x1 - sz, y0 = -0.0805f + oy + 0.004f * ads, y1 = y0 + sz, z = -0.108f + 0.006f * ads;   // aim down sights: rifle draws in, swells and settles centred with a slow breathing sway
    int rp = reload > 0 && rhod_reload_t > 0 ? reload * 100 / rhod_reload_t : 100;
    int gtex = (rp > 14 && rp < 90 && rSprT[8 + wi]) ? rSprT[8 + wi] : rSprT[4 + wi];     // second reload frame: weapon dipped, fresh magazine in hand
    glDisable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2));
    glBindTexture(0, gtex); glColor(RGB15(31, 31, 31) | BIT(15));
    glBegin(GL_QUADS);
    glTexCoord2t16(0, 0); glVertex3v16(floattov16(x0), floattov16(y1), floattov16(z));
    glTexCoord2t16(2048, 0); glVertex3v16(floattov16(x1), floattov16(y1), floattov16(z));
    glTexCoord2t16(2048, 2048); glVertex3v16(floattov16(x1), floattov16(y0), floattov16(z));
    glTexCoord2t16(0, 2048); glVertex3v16(floattov16(x0), floattov16(y0), floattov16(z));
    glEnd(); glBindTexture(0, 0);
    if (cdw > 0 && reload == 0 && rhod_raise == 0 && rhod_melee == 0) {      // small muzzle flash star at the barrel tip of the art
        float k = cdw > 3 ? 1.0f : (float)cdw / 3.0f, mx = x0 + 0.07f * sz, my = y1 - 0.10f * sz;
        glBegin(GL_QUADS);
        overlay_qz(mx - 0.0042f * k, my - 0.0013f * k, mx + 0.0042f * k, my + 0.0013f * k, RGB15(31, 23, 9) | BIT(15), -0.099f);
        overlay_qz(mx - 0.0013f * k, my - 0.0060f * k, mx + 0.0013f * k, my + 0.0060f * k, RGB15(31, 23, 9) | BIT(15), -0.099f);
        overlay_qz(mx - 0.0022f * k, my - 0.0022f * k, mx + 0.0022f * k, my + 0.0022f * k, RGB15(31, 31, 24) | BIT(15), -0.0985f);
        glEnd();
    }
    glEnable(GL_FOG);
}
static void corpse(const En *n)    // a fallen soldier lying on the ground beside a dropped rifle
{
    float x = n->x, y = n->y, z = n->z, a = n->yaw, c = cosf(a), s = sinf(a), sc = ET[n->type].scale / 100.0f; if (sc < 0.6f) sc = 0.6f;
    u16 body = ET[n->type].col | BIT(15), trou = shade(body, 16), skin = RGB15(24, 18, 14) | BIT(15), dark = RGB15(4, 4, 3) | BIT(15), stl = RGB15(6, 7, 8) | BIT(15);
    qbox(x + s * 0.20f * sc, y + 0.04f, z - c * 0.20f * sc, 0.20f * sc, 0.26f * sc, 0.34f * sc, a, body);            // torso
    qbox(x + s * 0.66f * sc, y + 0.03f, z - c * 0.66f * sc, 0.10f * sc, 0.20f * sc, 0.11f * sc, a, skin);            // head
    qbox(x + s * 0.72f * sc, y + 0.03f, z - c * 0.72f * sc, 0.19f * sc, 0.05f * sc, 0.19f * sc, a, shade(body, 22)); // bush hat
    for (int sd = -1; sd <= 1; sd += 2) {
        qbox(x - s * 0.50f * sc + c * sd * 0.12f * sc, y + 0.03f, z + c * 0.50f * sc + s * sd * 0.12f * sc, 0.085f * sc, 0.16f * sc, 0.34f * sc, a + sd * 0.16f, trou);
        qbox(x - s * 0.84f * sc + c * sd * 0.14f * sc, y + 0.03f, z + c * 0.84f * sc + s * sd * 0.14f * sc, 0.085f * sc, 0.15f * sc, 0.05f * sc, a, dark);
    }
    qbox(x + s * 0.20f * sc + c * 0.32f * sc, y + 0.03f, z - c * 0.20f * sc + s * 0.32f * sc, 0.035f * sc, 0.06f * sc, 0.42f * sc, a + 0.45f, stl);  // dropped rifle
}

// ---------------------------------------------------------------- render
static void overlay_quad(float x0, float y0, float x1, float y1, u16 c)    // camera-space HUD quad at z = -0.1 (GL units)
{
    glColor(c); glVertex3v16(floattov16(x0), floattov16(y0), floattov16(-0.1f)); glVertex3v16(floattov16(x1), floattov16(y0), floattov16(-0.1f)); glVertex3v16(floattov16(x1), floattov16(y1), floattov16(-0.1f)); glVertex3v16(floattov16(x0), floattov16(y1), floattov16(-0.1f));
}
static void overlay_qz(float x0, float y0, float x1, float y1, u16 c, float z)
{
    glColor(c); glVertex3v16(floattov16(x0), floattov16(y0), floattov16(z)); glVertex3v16(floattov16(x1), floattov16(y0), floattov16(z)); glVertex3v16(floattov16(x1), floattov16(y1), floattov16(z)); glVertex3v16(floattov16(x0), floattov16(y1), floattov16(z));
}
static void overlay_tick(float cx, float cy, float ang, float r0, float r1, float w, u16 c, float z)    // diagonal tick quad in camera space
{
    float dx = cosf(ang), dy = sinf(ang), nx = -dy * w, ny = dx * w;
    glColor(c);
    glVertex3v16(floattov16(cx + dx * r0 - nx), floattov16(cy + dy * r0 - ny), floattov16(z));
    glVertex3v16(floattov16(cx + dx * r0 + nx), floattov16(cy + dy * r0 + ny), floattov16(z));
    glVertex3v16(floattov16(cx + dx * r1 + nx), floattov16(cy + dy * r1 + ny), floattov16(z));
    glVertex3v16(floattov16(cx + dx * r1 - nx), floattov16(cy + dy * r1 - ny), floattov16(z));
}
static u16 sky_now(void)                                    // a day cycle only when the rules ask for one
{
    if (!ruleDay) return sky0;
    float ph = (float)(frames % (ruleDay * 60)) / (float)(ruleDay * 60), day = 0.5f + 0.5f * cosf(ph * 6.2831853f), k = 0.3f + 0.7f * day;
    return RGB15((int)((sky0 & 31) * k), (int)(((sky0 >> 5) & 31) * k), (int)(((sky0 >> 10) & 31) * k)) | BIT(15);
}
static int rhod_twarm(void)                                 // warm sky (dusk) or cool sky (day, night): the same test the sky bands, clouds and sun use
{ u16 s = sky_now(); return ((int)(s & 31) - (int)((s >> 10) & 31)) >= 5; }
static u16 rc_sky(u16 wc, u16 cc)                           // terrain colour: warm dusk colour as authored, or cool day colour scaled by sky brightness (dim night skies darken the land)
{ u16 s = sky_now(); int r = s & 31, g = (s >> 5) & 31, b = (s >> 10) & 31;
    if (r - b >= 5) return wc | BIT(15);
    int lum = r + g + b; if (lum > 58) lum = 58; if (lum < 24) lum = 24;
    int cr = ((cc & 31) * lum + 29) / 58, cg = (((cc >> 5) & 31) * lum + 29) / 58, cb = (((cc >> 10) & 31) * lum + 29) / 58;
    return RGB15(cr > 31 ? 31 : cr, cg > 31 ? 31 : cg, cb > 31 ? 31 : cb) | BIT(15); }
static void blob_shadow(float x, float y, float z, float r, u16 c)     // flat dark ground ellipse under a figure (integer ring, prebuilt offsets)
{
    if (!fr_room(6, 18)) return;
    static const short bc[7] = { 4096, 2048, -2048, -4096, -2048, 2048, 4096 }, bs[7] = { 0, 3547, 3547, 0, -3547, -3547, 0 };
    int fx0 = floattov16(x * SC), fy = floattov16(y * SC), fz0 = floattov16(z * SC), fr = floattov16(r * SC);
    glColor(c);
    for (int i = 0; i < 6; i++) { glVertex3v16((v16)fx0, (v16)fy, (v16)fz0);
        glVertex3v16((v16)(fx0 + ((bc[i] * fr) >> 12)), (v16)fy, (v16)(fz0 + ((bs[i] * fr) >> 12)));
        glVertex3v16((v16)(fx0 + ((bc[i + 1] * fr) >> 12)), (v16)fy, (v16)(fz0 + ((bs[i + 1] * fr) >> 12))); }
}
static void rhod_track_init(void)    // worn dirt track: from the mission start along the objective points
{
    if (trk_cur == rhod_cur) return; trk_cur = rhod_cur; trk_n = 0;
    const RhM *m = rhod_m(rhod_cur); if (!m) return;
    trk[trk_n][0] = m->sx / 8.0f; trk[trk_n][1] = m->sz / 8.0f; trk_n++;
    const RhO *oo = (const RhO *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent));
    for (int i = 0; i < m->nobj && trk_n < 4; i++) { trk[trk_n][0] = oo[i].x / 8.0f; trk[trk_n][1] = oo[i].z / 8.0f; trk_n++; }
}
static float rhod_track_d2(float x, float z)
{
    float best = 1e9f;
    for (int i = 0; i + 1 < trk_n; i++) { float ax = trk[i][0], az = trk[i][1], bx = trk[i + 1][0], bz = trk[i + 1][1], dx = bx - ax, dz = bz - az, l2 = dx * dx + dz * dz; if (l2 < 0.01f) continue;
        float t = ((x - ax) * dx + (z - az) * dz) / l2; if (t < 0) t = 0; if (t > 1) t = 1; float qx = ax + dx * t - x, qz = az + dz * t - z, d2 = qx * qx + qz * qz; if (d2 < best) best = d2; }
    return best;
}
static int rhod_on_track(float x, float z) { return rhod_track_d2(x, z) < 1.2f; }
#define GTS 20
static u8 g_md[GTS][GTS], g_col[GTS][GTS]; static v16 g_x0[GTS], g_x1[GTS], g_z0[GTS], g_z1[GTS];
static const u16 g_pal_w[3] = { RGB15(24, 20, 13), RGB15(21, 22, 13), RGB15(25, 21, 15) };   // dusk: sun-baked earth, dry grass, far plain
static const u16 g_pal_c[3] = { RGB15(19, 21, 18), RGB15(14, 22, 11), RGB15(17, 23, 17) };   // day: pale dry earth, green grass, hazy far plain
static void ground_tiles_init(void)    // classify the 6 m ground tiles once per mission (track / worn patch / base) and prebuild their vertices
{
    const float TL = 8.0f;
    for (int j = 0; j < GTS; j++) { int tz2 = j - 10; float z0 = tz2 * TL; g_z0[j] = floattov16(z0 * SC); g_z1[j] = floattov16((z0 + TL) * SC);
        for (int i = 0; i < GTS; i++) { int tx2 = i - 10; float x0 = tx2 * TL; if (j == 0) { g_x0[i] = floattov16(x0 * SC); g_x1[i] = floattov16((x0 + TL) * SC); }
            float tcx = x0 + TL * 0.5f, tcz = z0 + TL * 0.5f;
            unsigned hh = (unsigned)(tx2 * 73856093u) ^ (unsigned)(tz2 * 19349663u); hh ^= hh >> 13; hh *= 0x5bd1e995u; hh ^= hh >> 15;
            float td2 = rhod_track_d2(tcx, tcz);
            int trk = td2 < 17.0f || (td2 < 49.0f && ((hh >> 3) & 7) < 2);      // earth worn 4 m either side of the track with a ragged edge; the rest is grass tiles
            g_md[j][i] = (u8)(trk ? 0 : 1);
            g_col[j][i] = (u8)(trk ? 0 : (((hh >> 5) & 3) == 0 ? 1 : 2));
        }
    }
}
static float ter_h(float r, float a)    // rolling relief in the outer band beyond the cliffs: zero at 56 m and at 110 m
{
    float t = (r - 56.0f) * (1.0f / 54.0f); if (t < 0) t = 0; if (t > 1) t = 1;
    float env = sinf(t * 3.14159265f); env *= env;
    float h = 3.2f + 1.9f * sinf(a * 2.0f + 0.5f) + 1.2f * sinf(a * 5.0f + 1.7f) + 0.7f * sinf(r * 0.23f + a * 9.0f);
    if (h < 0.2f) h = 0.2f;
    return h * env;
}
static void rhod_scatter_init(void)    // grass tufts, low shrubs and stones, placed once per mission away from buildings, water and the track
{
    if (sc_cur == rhod_cur) return; sc_cur = rhod_cur; sc_n = 0; rhod_track_init(); ground_tiles_init();
    const RhM *m = rhod_m(rhod_cur); if (!m) return; float sx0 = m->sx / 8.0f, sz0 = m->sz / 8.0f;
    for (int gz = -16; gz < 16; gz++) for (int gx = -16; gx < 16; gx++) {
        unsigned hh = (unsigned)(gx * 73856093u) ^ (unsigned)(gz * 19349663u); hh ^= hh >> 13; hh *= 0x5bd1e995u; hh ^= hh >> 15; hh *= 2654435761u; hh ^= hh >> 16;
        int pick = (hh >> 16) & 255, ty = pick < 42 ? 0 : pick < 62 ? 3 : pick < 80 ? 1 : pick < 89 ? 2 : -1; if (ty < 0) continue;
        float x = (gx + ((hh & 255) / 255.0f)) * 3.0f, z = (gz + (((hh >> 8) & 255) / 255.0f)) * 3.0f;
        float dx = x - sx0, dz = z - sz0; if (dx * dx + dz * dz < 6.25f) continue;
        if (rhod_track_d2(x, z) < 17.0f) continue;
        int in = 0;
        for (int b = 0; b < nb; b++) { const Cb *c = &cb[b]; if (x < c->x0 - 0.2f || x > c->x1 + 0.2f || z < c->z0 - 0.2f || z > c->z1 + 0.2f) continue;
            if (c->y1 > 0.03f) { in = 1; break; }      // buildings and authored ground slabs (road, camp, riverbed) stay clear of scrub
            u16 cc = c->c[0]; if (((cc >> 10) & 31) > (cc & 31) + 2) { in = 1; break; } }
        if (in || sc_n >= 620) continue;
        sc_x[sc_n] = x; sc_z[sc_n] = z; sc_t[sc_n] = (u8)ty; sc_s[sc_n] = 0.75f + (((hh >> 24) & 15) / 15.0f) * 0.6f; sc_n++;
    }
}
// ---- static C Squadron world, recorded once per mission (ICW / Tony Soprano method): ground chunks, building
// cells (8x8 cells of 16 m), ridge hills and rocks live in display lists, so a frame only calls the lists near
// the player and the GPU does every transform and texture lookup.
#define BCS 8
static const u32 *dl_far, *dl_terr, *dl_ridge, *dl_mtn, *dl_rocks, *dl_rchunk[64], *dl_gchunk[16], *dl_cell[BCS * BCS];
static void rec_tuft(float x, float z, float s, int i)    // dry grass tuft: five blades fanning out, crossed directions, sunlit tips
{
    for (int k = 0; k < 4; k++) { float a = k * 0.785398f + (i & 7) * 0.13f, ca = cosf(a), sa = sinf(a), w = 0.085f * s, h = (0.28f + 0.07f * ((i + k) & 3)) * s, lx = sa * 0.13f * s * (k & 1 ? 1.0f : 0.5f), lz = ca * 0.13f * s * (k & 1 ? 1.0f : 0.5f);
        RC((k & 1) ? rc_sky(RGB15(25, 23, 12), RGB15(23, 25, 14)) : rc_sky(RGB15(15, 19, 10), RGB15(11, 19, 11)));
        RV(floattov16((x - ca * w) * SC), 2, floattov16((z - sa * w) * SC));
        RV(floattov16((x + ca * w) * SC), 2, floattov16((z + sa * w) * SC));
        RV(floattov16((x + lx) * SC), floattov16(h * SC), floattov16((z + lz) * SC)); }
}
static void rec_clump(float x, float z, float s, int i)    // taller dry grass clump with golden seed heads
{
    for (int k = 0; k < 7; k++) { float a = k * 0.8976f + (i & 7) * 0.21f, ca = cosf(a), sa = sinf(a), w = 0.07f * s, h = (0.36f + 0.06f * ((i + k) & 3)) * s;
        float lx = sa * 0.15f * s * (k & 1 ? 1.0f : 0.6f), lz = ca * 0.15f * s * (k & 1 ? 1.0f : 0.6f);
        RC((k & 1) ? rc_sky(RGB15(21, 22, 12), RGB15(19, 24, 13)) : rc_sky(RGB15(14, 18, 10), RGB15(10, 18, 10)));
        RV(floattov16((x - ca * w) * SC), 2, floattov16((z - sa * w) * SC));
        RV(floattov16((x + ca * w) * SC), 2, floattov16((z + sa * w) * SC));
        RV(floattov16((x + lx) * SC), floattov16(h * SC), floattov16((z + lz) * SC));
        RC(rc_sky(RGB15(27, 23, 11), RGB15(25, 25, 14)));
        float tx = x + lx * 0.94f, tz = z + lz * 0.94f, ty = h * 0.94f;
        RV(floattov16((tx - 0.035f * s) * SC), floattov16(ty * SC), floattov16(tz * SC));
        RV(floattov16(tx * SC), floattov16((ty + 0.10f * s) * SC), floattov16(tz * SC));
        RV(floattov16((tx + 0.035f * s) * SC), floattov16(ty * SC), floattov16(tz * SC)); }
}
static void rec_shrub(float x, float z, float s, int i)    // low scrub bush: six flat sides from a wide skirt up to a narrower waist
{
    const int NS = 6; float a0 = (i & 7) * 0.4f;
    for (int f = 0; f < NS; f++) { float b0 = a0 + f * 6.2831853f / NS, b1 = a0 + (f + 1) * 6.2831853f / NS;
        float s0 = sinf(b0), c0 = cosf(b0), s1 = sinf(b1), c1 = cosf(b1);
        RC((f & 1) ? rc_sky(RGB15(13, 18, 10), RGB15(11, 20, 12)) : rc_sky(RGB15(10, 15, 9), RGB15(8, 17, 11)));
        RV(floattov16((x + s0 * 0.50f * s) * SC), 2, floattov16((z + c0 * 0.50f * s) * SC));
        RV(floattov16((x + s1 * 0.50f * s) * SC), 2, floattov16((z + c1 * 0.50f * s) * SC));
        RV(floattov16((x + s1 * 0.40f * s) * SC), floattov16(0.34f * s * SC), floattov16((z + c1 * 0.40f * s) * SC));
        RV(floattov16((x + s0 * 0.40f * s) * SC), floattov16(0.34f * s * SC), floattov16((z + c0 * 0.40f * s) * SC)); }
}
static void rec_shrub_top(float x, float z, float s, int i)    // the domed top of the scrub bush
{
    const int NS = 6; float a0 = (i & 7) * 0.4f;
    for (int f = 0; f < NS; f++) { float b0 = a0 + f * 6.2831853f / NS, b1 = a0 + (f + 1) * 6.2831853f / NS;
        float s0 = sinf(b0), c0 = cosf(b0), s1 = sinf(b1), c1 = cosf(b1);
        RC((f & 1) ? rc_sky(RGB15(15, 20, 11), RGB15(13, 22, 13)) : rc_sky(RGB15(12, 17, 10), RGB15(10, 19, 12)));
        RV(floattov16((x + s0 * 0.40f * s) * SC), floattov16(0.34f * s * SC), floattov16((z + c0 * 0.40f * s) * SC));
        RV(floattov16((x + s1 * 0.40f * s) * SC), floattov16(0.34f * s * SC), floattov16((z + c1 * 0.40f * s) * SC));
        RV(floattov16((x + 0.04f * s) * SC), floattov16(0.80f * s * SC), floattov16((z - 0.03f * s) * SC)); }
}
static float dl_rx[64], dl_rz[64];
static float dl_gx[16], dl_gz[16], dl_cx0[BCS * BCS], dl_cx1[BCS * BCS], dl_cz0[BCS * BCS], dl_cz1[BCS * BCS];
static int dl_built;
static void rhod_world_lists(void)
{
    if (dl_cur == rhod_cur && dl_built) return;
    dl_cur = rhod_cur; rec_pool(rhod_pool, RHOD_POOL_W); rhod_pool_used = 0; fr_ndlc = 0;
    int gt = 3, et = 4; if (rTexN < 5) { gt = ((H->ground >> 5) & 31) > (H->ground & 31) ? 4 : 3; if (gt >= rTexN) gt = 0; } if (et >= rTexN) et = gt;      // pass 0 = worn earth, pass 1 = grass
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); RBegin(GL_QUADS);
    { v16 g = floattov16(7.4f), gy = floattov16(-0.004f); RC(rc_sky(g_pal_w[2], g_pal_c[2])); RV(-g, gy, -g); RV(-g, gy, g); RV(g, gy, g); RV(g, gy, -g); }
    REnd(); dl_far = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); RB(rTexN > 0 ? rTexT[et] : 0); RBegin(GL_QUADS);
    { static const float TR[6] = { 56.0f, 65.0f, 75.0f, 86.0f, 97.0f, 110.0f }; const int NSEG = 20;      // rolling foothills from the cliffs out to the far plain
      for (int bnd = 0; bnd < 5; bnd++) {
          RC(rTexN > 0 ? rc_sky(g_pal_w[bnd & 1], g_pal_c[bnd & 1]) : (bnd & 1 ? rc_sky(RGB15(20, 22, 15), RGB15(15, 21, 14)) : rc_sky(RGB15(22, 24, 17), RGB15(18, 23, 17))));
          for (int k = 0; k < NSEG; k++) { float a0 = k * 6.2831853f / NSEG, a1 = (k + 1) * 6.2831853f / NSEG;
              float r0 = TR[bnd], r1 = TR[bnd + 1], s0 = sinf(a0), c0 = cosf(a0), s1 = sinf(a1), c1 = cosf(a1);
              float y00 = ter_h(r0, a0), y10 = ter_h(r1, a0), y11 = ter_h(r1, a1), y01 = ter_h(r0, a1);
              int rep0 = (int)(r0 * 0.7854f + 0.5f), rep1 = (int)(r1 * 0.7854f + 0.5f); if (rep0 < 1) rep0 = 1; if (rep1 < 1) rep1 = 1;      // whole repeats around the ring
              RT((int)(a0 * rep0 * 325.9493f), (int)(r0 * 256.0f)); RV(floattov16(s0 * r0 * SC), floattov16(y00 * SC), floattov16(-c0 * r0 * SC));
              RT((int)(a0 * rep1 * 325.9493f), (int)(r1 * 256.0f)); RV(floattov16(s0 * r1 * SC), floattov16(y10 * SC), floattov16(-c0 * r1 * SC));
              RT((int)(a1 * rep1 * 325.9493f), (int)(r1 * 256.0f)); RV(floattov16(s1 * r1 * SC), floattov16(y11 * SC), floattov16(-c1 * r1 * SC));
              RT((int)(a1 * rep0 * 325.9493f), (int)(r0 * 256.0f)); RV(floattov16(s1 * r0 * SC), floattov16(y01 * SC), floattov16(-c1 * r0 * SC)); }
      } }
    REnd(); dl_terr = rec_end();
    for (int cj = 0; cj < 4; cj++) for (int ci = 0; ci < 4; ci++) {
        int ci2 = cj * 4 + ci; rec_begin();
        if (rTexN > 0) {
            for (int pass = 0; pass < 2; pass++) {
                RB(pass == 0 ? rTexT[gt] : rTexT[et]); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); RBegin(GL_QUADS);
                for (int j = cj * 5; j < cj * 5 + 5; j++) for (int i = ci * 5; i < ci * 5 + 5; i++) { if (g_md[j][i] != pass) continue;
                    RC(rc_sky(g_pal_w[g_col[j][i]], g_pal_c[g_col[j][i]]));
                    RT(0, 0); RV(g_x0[i], 2, g_z0[j]); RT(0, 2048); RV(g_x0[i], 2, g_z1[j]); RT(2048, 2048); RV(g_x1[i], 2, g_z1[j]); RT(2048, 0); RV(g_x1[i], 2, g_z0[j]); }
                REnd();
            }
        } else { RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); RBegin(GL_QUADS); RC(groundc);
            v16 gx0 = floattov16(((ci * 5 - 10) * 8) * SC), gx1 = floattov16(((ci * 5 - 5) * 8) * SC), gz0 = floattov16(((cj * 5 - 10) * 8) * SC), gz1 = floattov16(((cj * 5 - 5) * 8) * SC);
            RV(gx0, 2, gz0); RV(gx0, 2, gz1); RV(gx1, 2, gz1); RV(gx1, 2, gz0); REnd(); }
        dl_gchunk[ci2] = rec_end();
        dl_gx[ci2] = ((ci * 5 + 2.5f) - 10.0f) * 8.0f; dl_gz[ci2] = ((cj * 5 + 2.5f) - 10.0f) * 8.0f;
    }
    for (int cz = 0; cz < BCS; cz++) for (int cx = 0; cx < BCS; cx++) {
        int cell = cz * BCS + cx; float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        int wx0 = cx * 16 - 64, wx1 = wx0 + 16, wz0 = cz * 16 - 64, wz1 = wz0 + 16;
        int any = 0; for (int i = 0; i < nb; i++) { float bx = (cb[i].x0 + cb[i].x1) * 0.5f, bz = (cb[i].z0 + cb[i].z1) * 0.5f; if (bx >= wx0 && bx < wx1 && bz >= wz0 && bz < wz1) { any = 1; break; } }
        if (!any) { dl_cell[cell] = 0; continue; }
        rec_begin();
        int npass = rTexN > 0 ? rTexN + 1 : 1;
        for (int pass = 0; pass < npass; pass++) {
            int textured = rTexN > 0 && pass < rTexN;
            if (textured) RB(rTexT[pass]);
            RFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(0)); RBegin(GL_QUADS);
            if (textured) RC(RGB15(31, 31, 31) | BIT(15));
            for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->nodraw) continue;
                float bx = (c->x0 + c->x1) * 0.5f, bz = (c->z0 + c->z1) * 0.5f;
                if (bx < wx0 || bx >= wx1 || bz < wz0 || bz >= wz1) continue;
                if (rTexN > 5 && c->tex == 5) continue;      // water boxes are drawn live each frame so the river surface scrolls
                if (textured ? c->tex != pass : (c->tex < rTexN)) continue;
                if (c->x0 < x0) x0 = c->x0; if (c->x1 > x1) x1 = c->x1; if (c->z0 < z0) z0 = c->z0; if (c->z1 > z1) z1 = c->z1;
                for (int f = 0; f < 5; f++) {
                    if (!textured) RC(c->c[f]);
                    for (int k = 0; k < 4; k++) { int cx2 = FC[f][k][0], cyk = FC[f][k][1], cz2 = FC[f][k][2];
                        if (textured) RT(c->tu[f][k] << 4, c->tv[f][k] << 4);
                        RV(c->X[cx2], c->Y[cyk], c->Z[cz2]); }
                }
            }
            REnd();
        }
        dl_cell[cell] = rec_end(); dl_cx0[cell] = x0; dl_cx1[cell] = x1; dl_cz0[cell] = z0; dl_cz1[cell] = z1;
    }
        rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); RBegin(GL_QUADS);
    for (int k = 0; k < 24; k++) { const s16 *rv = ridge_v[k];      // rolling hills close to the map edge, lit on the crest and shaded down the far slope
        RC(k & 1 ? rc_sky(RGB15(29, 26, 18), RGB15(24, 27, 19)) : rc_sky(RGB15(26, 24, 17), RGB15(22, 25, 18)));
        RV(rv[21], rv[22], rv[23]); RV(rv[18], rv[19], rv[20]); RV(rv[12], rv[13], rv[14]); RV(rv[15], rv[16], rv[17]);
        RC(k & 1 ? rc_sky(RGB15(23, 22, 15), RGB15(18, 22, 16)) : rc_sky(RGB15(21, 21, 15), RGB15(17, 21, 15)));
        RV(rv[15], rv[16], rv[17]); RV(rv[12], rv[13], rv[14]); RV(rv[6], rv[7], rv[8]); RV(rv[9], rv[10], rv[11]);
        RC(rc_sky(RGB15(16, 17, 14), RGB15(13, 17, 15)));
        RV(rv[9], rv[10], rv[11]); RV(rv[6], rv[7], rv[8]); RV(rv[3], rv[4], rv[5]); RV(rv[0], rv[1], rv[2]);
    }
    REnd(); dl_ridge = rec_end();
    rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); RBegin(GL_QUADS);
    for (int k = 0; k < 24; k++) { const s16 *mv = mtn_v[k];      // far blue range in the haze behind the hills
        RC(k & 1 ? rc_sky(RGB15(23, 18, 22), RGB15(20, 22, 27)) : rc_sky(RGB15(21, 17, 21), RGB15(18, 20, 25)));
        RV(mv[15], mv[16], mv[17]); RV(mv[12], mv[13], mv[14]); RV(mv[6], mv[7], mv[8]); RV(mv[9], mv[10], mv[11]);
        RC(rc_sky(RGB15(15, 12, 17), RGB15(14, 16, 22)));
        RV(mv[9], mv[10], mv[11]); RV(mv[6], mv[7], mv[8]); RV(mv[3], mv[4], mv[5]); RV(mv[0], mv[1], mv[2]);
    }
    REnd(); dl_mtn = rec_end();
    for (int c = 0; c < 64; c++) { int ci = c & 7, cj = c >> 3; float rx0 = -64.0f + ci * 16.0f, rz0 = -64.0f + cj * 16.0f;
        rec_begin(); RFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); RBegin(GL_QUADS);
        for (int i = 0; i < sc_n; i++) { float x = sc_x[i], z = sc_z[i]; if (x < rx0 || x >= rx0 + 16.0f || z < rz0 || z >= rz0 + 16.0f) continue; float s = sc_s[i];
            if (sc_t[i] == 2) { qbox(x, 0.03f, z, 0.34f * s, 0.30f * s, 0.27f * s, 0.4f + i * 0.2f, rc_sky(RGB15(15, 14, 13), RGB15(15, 16, 17)));
                qbox(x + 0.10f * s, 0.30f * s, z - 0.05f * s, 0.21f * s, 0.22f * s, 0.17f * s, 0.9f + i * 0.2f, rc_sky(RGB15(19, 18, 16), RGB15(19, 20, 21))); }
            else if (sc_t[i] == 1) rec_shrub(x, z, s, i); }
        REnd(); RBegin(GL_TRIANGLES);
        for (int i = 0; i < sc_n; i++) { float x = sc_x[i], z = sc_z[i]; if (x < rx0 || x >= rx0 + 16.0f || z < rz0 || z >= rz0 + 16.0f) continue;
            if (sc_t[i] == 0) rec_tuft(x, z, sc_s[i], i); else if (sc_t[i] == 3) rec_clump(x, z, sc_s[i], i); else if (sc_t[i] == 1) rec_shrub_top(x, z, sc_s[i], i); }
        REnd(); dl_rchunk[c] = rec_end(); dl_rx[c] = rx0 + 8.0f; dl_rz[c] = rz0 + 8.0f; }
    dl_rocks = 0;
    glBindTexture(0, 0); dl_built = 1;
}
static void draw_water(void)    // river/lake boxes: top face plus sides with a UV scroll so the water flows each frame
{
    if (rTexN <= 5 || !rTexT[5]) return;
    int scroll = (int)(frames * 5.0f) & 0xFFFF;
    glBindTexture(0, rTexT[5]); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); glColor(RGB15(29, 31, 31) | BIT(15));
    glBegin(GL_QUADS);
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->nodraw || c->tex != 5) continue;
        float mx = (c->x0 + c->x1) * 0.5f, mz = (c->z0 + c->z1) * 0.5f, dx = mx - px, dz = mz - pz;
        if (dx * dx + dz * dz > 62.0f * 62.0f) continue;
        if (!fr_room(5u, 20u)) continue;
        for (int f = 0; f < 5; f++) {
            for (int k = 0; k < 4; k++) {
                RT(((c->tu[f][k] << 4) + scroll) & 0xFFFF, ((c->tv[f][k] << 4) - (scroll >> 1)) & 0xFFFF);
                RV(c->X[FC[f][k][0]], c->Y[FC[f][k][1]], c->Z[FC[f][k][2]]);
            }
        }
    }
    glEnd(); glBindTexture(0, 0);
}
static void build_topfont(void)    // 256x64 4bpp atlas: the 5x7 HUD font at 2x (10x14 glyphs in 16x16 cells, 16 per row) for crisp top-screen text
{
    memset(topfont_buf, 0, sizeof topfont_buf); topfont_buf[0] = 'P'; topfont_buf[1] = 'T'; topfont_buf[2] = 4; topfont_buf[3] = 0;
    u16 *pal = (u16 *)(topfont_buf + 4); pal[0] = 0; pal[1] = RGB15(31, 31, 31) | BIT(15);
    u8 *px = topfont_buf + 4 + 32;
    for (int c = 0; c < 64; c++) { const u8 *g = F5[F5MAP[c]]; int ox = (c & 15) * 16, oy = (c >> 4) * 16;
        for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++) if (g[j] & (16 >> i)) for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) {
            int x = ox + i * 2 + dx, y = oy + j * 2 + dy; px[(y * 256 + x) >> 1] |= (u8)(1 << ((x & 1) * 4)); } }
    DC_FlushRange(topfont_buf, sizeof topfont_buf);
    tTopFont = up_pt(topfont_buf, 256, 64, 1);
}

// ---- top-screen pixel layout: 1 px = 0.0445/96 world units at the HUD depth. top_text(x, y, s, sc, col) draws from a
// top-left pixel on the 256x192 top screen; sc 1.0 = 10x14 glyphs, 0.55 = the 5x7 HUD size, 11 px advance per char.
#define TOPPX (0.0445f / 96.0f)
static void top_px(float x, float y, float w, float h, u16 c, float z) { overlay_qz((x - 128.0f) * TOPPX, (96.0f - y - h) * TOPPX, (x + w - 128.0f) * TOPPX, (96.0f - y) * TOPPX, c, z); }
static int top_w(const char *s, float sc) { int n = (int)strlen(s); return n > 0 ? (int)((n * 11.0f - 1.0f) * sc + 0.5f) : 0; }
static void top_text(float sx, float sy, const char *s, float sc, u16 col)
{
    glBindTexture(0, tTopFont); glColor(col); glBegin(GL_QUADS);
    sy = (float)(int)(sy + 0.5f);       // snap glyphs to screen pixels so the 2x atlas keeps every stroke crisp at half scale
    for (; *s; s++, sx += 11.0f * sc) { int ch = (u8)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch < 32 || ch > 95) continue; int ci = ch - 32; if (!F5MAP[ci]) continue;
        int cx = ci & 15, cy = ci >> 4, u0 = (cx * 16) << 4, v0 = (cy * 16) << 4, u1 = u0 + (10 << 4), v1 = v0 + (14 << 4);
        float gx = (float)(int)(sx + 0.5f);
        float x0 = (gx - 128.0f) * TOPPX, x1 = x0 + 10.0f * sc * TOPPX, y1 = (96.0f - sy) * TOPPX, y0 = y1 - 14.0f * sc * TOPPX;
        glTexCoord2t16(u0, v0); glVertex3v16(floattov16(x0), floattov16(y1), floattov16(-0.099f));
        glTexCoord2t16(u1, v0); glVertex3v16(floattov16(x1), floattov16(y1), floattov16(-0.099f));
        glTexCoord2t16(u1, v1); glVertex3v16(floattov16(x1), floattov16(y0), floattov16(-0.099f));
        glTexCoord2t16(u0, v1); glVertex3v16(floattov16(x0), floattov16(y0), floattov16(-0.099f));
    }
    glEnd();
}
static void top_text_c(float cx, float sy, const char *s, float sc, u16 col) { top_text(cx - top_w(s, sc) * 0.5f, sy, s, sc, col); }
static int top_wrap(char lines[][28], const char *s, int maxch, int maxlines)   // split text into up to maxlines lines of maxch characters at word breaks
{
    int n = (int)strlen(s), pos = 0, nl = 0;
    while (pos < n && nl < maxlines) {
        int take = n - pos;
        if (take > maxch) { take = maxch; while (take > 0 && s[pos + take] != ' ') take--; if (take <= 0) { take = maxch; while (pos + take < n && s[pos + take] != ' ') take++; if (take > maxch) take = maxch; } }
        int k = 0; for (; k < take && k < maxch; k++) { char ch = s[pos + k]; if (ch >= 'a' && ch <= 'z') ch -= 32; lines[nl][k] = ch; }
        while (k > 0 && lines[nl][k - 1] == ' ') k--; lines[nl][k] = 0;
        pos += take; while (pos < n && s[pos] == ' ') pos++;
        if (k > 0) nl++;
    }
    return nl;
}
static void top_card(float x, float y, float w, float h, u16 accent)    // smoked-glass card: translucent body, olive frame, accent bar
{
    u16 edge = RGB15(17, 21, 16) | BIT(15), body = RGB15(4, 7, 5) | BIT(15);
    glPolyFmt(POLY_ALPHA(18) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS); top_px(x, y, w, h, body, -0.0993f); glEnd();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS);
    top_px(x - 1, y - 1, w + 2, 1, edge, -0.0994f); top_px(x - 1, y + h, w + 2, 1, edge, -0.0994f);
    top_px(x - 1, y, 1, h, edge, -0.0994f); top_px(x + w, y, 1, h, edge, -0.0994f);
    top_px(x, y, 3, h, accent, -0.0992f); top_px(x + 3, y, w - 3, 1, shade(accent, 22), -0.0992f);
    top_px(x + w - 6, y + h - 3, 6, 3, shade(accent, 18), -0.0992f);
    glEnd();
}
static void top_tutorial(const char *l1, const char *l2, int step)    // mission-1 field note card with a two-step progress pip row
{
    u16 gold = RGB15(28, 23, 8) | BIT(15), wh = RGB15(31, 30, 28) | BIT(15), grn = RGB15(18, 31, 14) | BIT(15), dim = RGB15(9, 12, 9) | BIT(15);
    char tag[24]; int n = 0; const char *t = "FIELD NOTE "; for (; *t; t++) tag[n++] = *t; tag[n++] = (char)('1' + step); tag[n++] = '/'; tag[n++] = '2'; tag[n] = 0;
    int w1 = top_w(l1, 0.8f), w2 = l2 ? top_w(l2, 0.8f) : 0, wt = top_w(tag, 0.8f) + 26, cw = w1 > w2 ? w1 : w2; if (wt > cw) cw = wt;
    float x = 6.0f, y = 6.0f, w = (float)cw + 15.0f, h = l2 ? 41.0f : 28.0f;
    top_card(x, y, w, h, gold);
    glBegin(GL_QUADS);
    for (int i = 0; i < 2; i++) top_px(x + w - 18 + i * 6, y + 4, 4, 5, i < step ? grn : i == step ? (((frames >> 4) & 1) ? gold : wh) : dim, -0.0992f);
    glEnd();
    top_text(x + 7, y + 2, tag, 0.8f, gold);
    top_text(x + 7, y + 15, l1, 0.8f, wh);
    if (l2) top_text(x + 7, y + 28, l2, 0.8f, gold);
}
static void top_hint(const char *tag, const char *msg)    // compact field-note band at the top of the view: tag row and one short line
{
    u16 gold = RGB15(28, 23, 8) | BIT(15), wh = RGB15(31, 30, 28) | BIT(15), body = RGB15(3, 5, 4) | BIT(15), edge = RGB15(17, 21, 16) | BIT(15);
    float sc = 0.8f; int wm = top_w(msg, 0.8f); if (wm > 230) { sc = 0.8f * 230.0f / (float)wm; wm = 230; }   // shrink long hints so the whole line fits the 244 px band
    int wt = top_w(tag, 0.8f) + 10, w = (wm > wt ? wm : wt) + 16; if (w > 244) w = 244;
    float x = 128.0f - w * 0.5f, y = 3.0f;
    glPolyFmt(POLY_ALPHA(22) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS); top_px(x, y, (float)w, 25.0f, body, -0.0993f); glEnd();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS); top_px(x, y, (float)w, 1.0f, edge, -0.0994f); top_px(x, y + 24.0f, (float)w, 1.0f, edge, -0.0994f); top_px(x, y, 2.0f, 25.0f, gold, -0.0992f); glEnd();
    top_text(x + 7.0f, y + 1.0f, tag, 0.8f, gold);
    top_text(x + 7.0f, y + 12.0f, msg, sc, wh);
}
static void top_logo(void)    // large title logo over the live 3D title backdrop
{
    u16 gold = RGB15(28, 23, 8) | BIT(15), wh = RGB15(31, 30, 28) | BIT(15), bgrn = RGB15(18, 31, 14) | BIT(15), dim = RGB15(22, 22, 18) | BIT(15), body = RGB15(2, 4, 3) | BIT(15), edge = RGB15(18, 22, 17) | BIT(15);
    glPolyFmt(POLY_ALPHA(17) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS); top_px(18.0f, 4.0f, 220.0f, 80.0f, body, -0.0993f); glEnd();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS);
    top_px(18.0f, 4.0f, 220.0f, 1.0f, edge, -0.0994f); top_px(18.0f, 83.0f, 220.0f, 1.0f, edge, -0.0994f); top_px(18.0f, 4.0f, 2.0f, 80.0f, gold, -0.0992f); top_px(236.0f, 4.0f, 2.0f, 80.0f, gold, -0.0992f);
    top_px(36.0f, 49.0f, 184.0f, 1.0f, edge, -0.0992f); top_px(72.0f, 66.0f, 112.0f, 1.0f, RGB15(10, 16, 10) | BIT(15), -0.0992f); glEnd();
    top_text_c(128.0f, 8.0f, "BATTLE FOR", 0.9f, gold);
    top_text_c(128.0f, 20.0f, "RHODESIA", 1.9f, wh);
    top_text_c(128.0f, 51.0f, "C SQUADRON", 1.0f, bgrn);
    top_text_c(128.0f, 68.0f, "BUSH WAR 1972-1980", 0.8f, dim);
}
static void top_objective(const char *txt)    // slim objective strip: one fitted line, progress pips at the right edge
{
    u16 gold = RGB15(28, 23, 8) | BIT(15), wh = RGB15(31, 30, 28) | BIT(15), grn = RGB15(18, 31, 14) | BIT(15), dim = RGB15(10, 13, 10) | BIT(15), body = RGB15(3, 5, 4) | BIT(15), edge = RGB15(17, 21, 16) | BIT(15);
    int np = rhod_nobj > 12 ? 12 : rhod_nobj; if (np < 1) np = 1;
    char line[1][28]; top_wrap(line, txt, 27, 1);
    float y = rhod_tut < 2 ? 31.0f : 4.0f, x = 4.0f, w = 248.0f, h = 16.0f;
    glPolyFmt(POLY_ALPHA(20) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS); top_px(x, y, w, h, body, -0.0993f); glEnd();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS); top_px(x, y, 2.0f, h, gold, -0.0992f); top_px(x, y + h - 1.0f, w, 1.0f, edge, -0.0994f);
    for (int i = 0; i < np; i++) { u16 pc = i < rhod_obj ? grn : i == rhod_obj ? (((frames >> 4) & 1) ? gold : wh) : dim; top_px(246.0f - (np - 1 - i) * 5.0f, y + 6.0f, 3.0f, 3.0f, pc, -0.0992f); }
    glEnd();
    { float osc = 0.8f; int ol = (int)strlen(line[0]); if (ol > 22 && np < 8) osc = 0.66f; else if (ol > 22) osc = 0.72f;
      top_text(x + 6.0f, y + 2.0f, line[0], osc, wh); }
}
static void top_subtitle(const char *who, const char *line)    // letterboxed radio subtitle at the bottom of the 3D view: never covers a touch control
{
    u16 gold = RGB15(28, 23, 8) | BIT(15), wh = RGB15(31, 30, 28) | BIT(15), edge = RGB15(17, 21, 16) | BIT(15), body = RGB15(3, 5, 4) | BIT(15);
    char full[64], lines[2][28]; int n = 0;
    for (const char *p = who; *p && n < 14; p++) { char ch = *p; full[n++] = (ch >= 'a' && ch <= 'z') ? ch - 32 : ch; }
    full[n++] = ':'; full[n++] = ' ';
    for (const char *p = line; *p && n < 58; p++) { char ch = *p; full[n++] = (ch >= 'a' && ch <= 'z') ? ch - 32 : ch; }
    while (n > 0 && full[n - 1] == ' ') n--; full[n] = 0;
    int nl = top_wrap(lines, full, 26, 2); if (nl < 1) return;
    float x = 4.0f, w = 248.0f, h = nl * 12.0f + 5.0f, y = 190.0f - h - 4.0f;
    glPolyFmt(POLY_ALPHA(19) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS); top_px(x, y, w, h, body, -0.0993f); glEnd();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS);
    top_px(x, y, w, 1, edge, -0.0994f); top_px(x, y + h - 1, w, 1, edge, -0.0994f); top_px(x, y, 2, h, gold, -0.0992f);
    glEnd();
    int plen = (int)strlen(who) + 2, l0 = (int)strlen(lines[0]); if (plen > l0) plen = l0;
    char pre[20]; int k = 0; for (; k < plen && k < 19; k++) pre[k] = lines[0][k]; pre[k] = 0;
    top_text(x + 7, y + 3, pre, 0.8f, gold);
    if (l0 > plen) top_text(x + 7 + (float)plen * 8.8f, y + 3, lines[0] + plen, 0.8f, wh);
    if (nl > 1) top_text(x + 7, y + 15, lines[1], 0.8f, wh);
}
static int on_road_slab(float x, float z)
{
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->nodraw) continue; if (x < c->x0 || x > c->x1 || z < c->z0 || z > c->z1) continue; if (c->y0 > 0.02f || c->y1 < 0.035f || c->y1 > 0.2f) continue; return 1; }
    return 0;
}
static void draw_tracks(void)    // twin tyre ruts pressed into the authored road slabs along the patrol track
{
    if (trk_n < 2) return;
    glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0)); glColor(RGB15(12, 9, 6) | BIT(15));
    glBegin(GL_QUADS);
    for (int i = 0; i + 1 < trk_n; i++) {
        float ax = trk[i][0], az = trk[i][1], bx = trk[i + 1][0], bz = trk[i + 1][1], dx = bx - ax, dz = bz - az, L = sqrtf(dx * dx + dz * dz);
        if (L < 0.5f) continue; float nx = -dz / L, nz = dx / L;
        int steps = (int)(L / 1.5f) + 1;
        for (int s2 = 0; s2 < steps; s2++) { float t0 = (float)s2 / steps, t1 = (float)(s2 + 1) / steps;
            if (!on_road_slab(ax + dx * (t0 + t1) * 0.5f, az + dz * (t0 + t1) * 0.5f)) continue;
            for (int side = -1; side <= 1; side += 2) {
                if (!fr_room(1u, 4u)) break;
                float ox = nx * 0.56f * side, oz = nz * 0.56f * side, hw = 0.13f;
                float x0 = ax + dx * t0 + ox, z0 = az + dz * t0 + oz, x1 = ax + dx * t1 + ox, z1 = az + dz * t1 + oz;
                glVertex3v16(floattov16((x0 - nx * hw) * SC), floattov16(0.072f * SC), floattov16((z0 - nz * hw) * SC));
                glVertex3v16(floattov16((x1 - nx * hw) * SC), floattov16(0.072f * SC), floattov16((z1 - nz * hw) * SC));
                glVertex3v16(floattov16((x1 + nx * hw) * SC), floattov16(0.072f * SC), floattov16((z1 + nz * hw) * SC));
                glVertex3v16(floattov16((x0 + nx * hw) * SC), floattov16(0.072f * SC), floattov16((z0 + nz * hw) * SC));
            }
        }
    }
    glEnd();
}
static void rhod_fade_draw(void)    // black screen fade: deploy fade-out and the short fade-in after a screen change
{
    int a = 0; if (rhod_fade > 0) a = (12 - rhod_fade) * 31 / 12; int a2 = rhod_fadein * 31 / 14; if (a2 > a) a = a2; if (a <= 0) return; if (a > 31) a = 31;
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(a) | POLY_CULL_NONE | POLY_ID(3));
    glBegin(GL_QUADS); overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, RGB15(0, 0, 0) | BIT(15)); glEnd(); glEnable(GL_FOG);
}
static int rhod_cull(float dx, float dz, float rad, float fx, float fz, float rx, float rz)    // horizontal sphere test against the view cone; 1 = off screen
{
    float df = dx * fx + dz * fz, dr = dx * rx + dz * rz;
    if (df < -rad) return 1;
    if (dr > df * 0.66f + rad) return 1;
    if (dr < -df * 0.66f - rad) return 1;
    return 0;
}
static void render(void)
{
    fr_begin();
    if (state == ST_INTRO) fr_cap(1150u, 3300u);
    u16 skyc = sky_now(); glClearColor(0, 0, 0, 31); if (mode == M_RHOD) { for (int e = 0; e < 8; e++) if (rhod_hitk[e] > 0) rhod_hitk[e]--; if (rhod_cur >= 0) { rhod_track_init(); rhod_scatter_init(); } } glClearColor(skyc & 31, (skyc >> 5) & 31, (skyc >> 10) & 31, 31); glClearPolyID(63); glClearDepth(0x7FFF);
    if (mode == M_RHOD) { glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(48.0f - rhod_ads * 0.08f, 256.0f / 192.0f, 0.05f, state == ST_INTRO ? 22.0f : 96.0f);
        { int fr = (skyc & 31) + 3, fg2 = ((skyc >> 5) & 31) + 2, fb = ((skyc >> 10) & 31) + 4; if (fr > 31) fr = 31; if (fg2 > 31) fg2 = 31; if (fb > 31) fb = 31;
          for (int fi = 0; fi < 32; fi++) { int fd = fi * 127 / 21; if (fd > 127) fd = 127; glFogDensity(fi, fd); } } }
    if (mode == M_RHOD) glEnable(GL_TEXTURE_2D);
    if (mode == M_RHOD && state == ST_COMIC) {                   // comic-panel briefing: black page, white frame behind the active panel, three crops of the mission art
        rhod_art_tex(rhod_art_idx);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glBindTexture(0, tArt); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        glDisable(GL_TEXTURE_2D); glBegin(GL_QUADS);
        glColor(RGB15(0, 0, 0) | BIT(15));
        glVertex3v16(floattov16(-0.097f), floattov16(0.073f), floattov16(-0.1f)); glVertex3v16(floattov16(0.097f), floattov16(0.073f), floattov16(-0.1f));
        glVertex3v16(floattov16(0.097f), floattov16(-0.073f), floattov16(-0.1f)); glVertex3v16(floattov16(-0.097f), floattov16(-0.073f), floattov16(-0.1f));
        { float x0 = -0.0915f, y0 = 0.006f, x1 = -0.003f, y1 = 0.0678f; u16 fg = RGB15(29, 29, 27) | BIT(15);
          if (rhod_cm_panel == 1) { x0 = 0.003f; x1 = 0.0915f; } else if (rhod_cm_panel == 2) { x0 = -0.094f; x1 = 0.094f; y0 = -0.0678f; y1 = -0.003f; }
          glColor(fg); glVertex3v16(floattov16(x0 - 0.0028f), floattov16(y1 + 0.0028f), floattov16(-0.1f)); glVertex3v16(floattov16(x1 + 0.0028f), floattov16(y1 + 0.0028f), floattov16(-0.1f));
          glVertex3v16(floattov16(x1 + 0.0028f), floattov16(y0 - 0.0028f), floattov16(-0.1f)); glVertex3v16(floattov16(x0 - 0.0028f), floattov16(y0 - 0.0028f), floattov16(-0.1f)); }
        glEnd(); glEnable(GL_TEXTURE_2D); glBegin(GL_QUADS);
        for (int pn = 3 - 1; pn >= 0; pn--) {
            float x0, y0, x1, y1; int u0, v0, u1, v1;
            if (pn == 0) { x0 = -0.0915f; y0 = 0.006f; x1 = -0.003f; y1 = 0.0678f; u0 = 0; v0 = 16; u1 = 256; v1 = 195; }
            else if (pn == 1) { x0 = 0.003f; y0 = 0.006f; x1 = 0.0915f; y1 = 0.0678f; u0 = 0; v0 = 0; u1 = 256; v1 = 179; }
            else { x0 = -0.0915f; y0 = -0.0678f; x1 = 0.0915f; y1 = -0.003f; u0 = 0; v0 = 100; u1 = 256; v1 = 191; }
            glColor((pn == rhod_cm_panel ? RGB15(31, 31, 31) : RGB15(13, 13, 12)) | BIT(15));
            glTexCoord2t16(inttot16(u0), inttot16(v0)); glVertex3v16(floattov16(x0), floattov16(y1), floattov16(-0.1f));
            glTexCoord2t16(inttot16(u1), inttot16(v0)); glVertex3v16(floattov16(x1), floattov16(y1), floattov16(-0.1f));
            glTexCoord2t16(inttot16(u1), inttot16(v1)); glVertex3v16(floattov16(x1), floattov16(y0), floattov16(-0.1f));
            glTexCoord2t16(inttot16(u0), inttot16(v1)); glVertex3v16(floattov16(x0), floattov16(y0), floattov16(-0.1f));
        }
        glEnd(); glBindTexture(0, 0); fr_end(); glFlush(0); return;
    }
    if (mode == M_RHOD && state != ST_PLAY && state != ST_INTRO && state != ST_TITLE) {   // loading, archive and debrief art screens: the picture drifts slowly inside a 224 x 168 window
        rhod_art_tex(rhod_art_idx);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG);   // the live 3D title leaves fog on; an art quad drawn with fog fades to the fog colour
        glEnable(GL_TEXTURE_2D); glBindTexture(0, tArt); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        int pu = 16 + (int)(sinf(frames * 0.009f) * 11.0f), pv = 12 + (int)(cosf(frames * 0.007f) * 8.0f);
        glBegin(GL_QUADS); glColor(RGB15(31, 31, 31) | BIT(15));
        glTexCoord2t16(inttot16(pu), inttot16(pv)); glVertex3v16(floattov16(-0.0594f), floattov16(0.0445f), floattov16(-0.1f));
        glTexCoord2t16(inttot16(pu + 224), inttot16(pv)); glVertex3v16(floattov16(0.0594f), floattov16(0.0445f), floattov16(-0.1f));
        glTexCoord2t16(inttot16(pu + 224), inttot16(pv + 168)); glVertex3v16(floattov16(0.0594f), floattov16(-0.0445f), floattov16(-0.1f));
        glTexCoord2t16(inttot16(pu), inttot16(pv + 168)); glVertex3v16(floattov16(-0.0594f), floattov16(-0.0445f), floattov16(-0.1f));
        glEnd(); glBindTexture(0, 0); rhod_fade_draw(); fr_end(); glFlush(0); return;
    }
    int hide = (mode == M_RHOD && state != ST_PLAY) || (mode == M_RHOD && rhod_cut_t > 0);
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pit), sp = sinf(pit); float ex = px, ey = py + EYE + (mode == M_RHOD ? veh_eye - rhod_crouch_amt * 0.5f : 0.0f), ez = pz;
    float fx = sy * cp, fy = sp, fz = -cy * cp;
    if (tp) { ex -= fx * 4.2f; ey -= fy * 4.2f - 0.6f; ez -= fz * 4.2f; ex += cy * 0.7f; ez += sy * 0.7f; if (ey < 0.3f) ey = 0.3f; }   // over the shoulder
    if (mode == M_RHOD && rhod_cut_t > 0) {                      // scripted camera: sweep around the beat point or pull up from the LZ
        float tx = rhod_cut_x, tz = rhod_cut_z;
        if (tx == 0 && tz == 0) { int oi = rhod_obj < rhod_nobj ? rhod_obj : rhod_nobj - 1; const RhO *eo = rhod_o(oi); if (eo) { tx = eo->x / 8.0f; tz = eo->z / 8.0f; } else { tx = px; tz = pz; } }
        float pr = 1.0f - (float)rhod_cut_t / (float)(rhod_cut_dur ? rhod_cut_dur : 1);
        float ddx = tx - px, ddz = tz - pz, dl = sqrtf(ddx * ddx + ddz * ddz); if (dl < 0.5f) dl = 0.5f;
        float ay = atan2f(ddx, -ddz) + (rhod_cut_cam == 1 ? pr * 1.3f : 0.0f);
        float back = rhod_cut_cam == 2 ? 1.5f + pr * 5.0f : rhod_cut_cam == 3 ? 1.2f : 0.0f, up = rhod_cut_cam == 2 ? 1.0f + pr * 5.0f : rhod_cut_cam == 3 ? 1.7f : 1.8f + pr * 2.2f;
        ex = tx - sinf(ay) * (dl + back); ez = tz + cosf(ay) * (dl + back); ey = py + EYE + up;
        yaw = ay; pit = rhod_cut_cam == 3 ? -0.06f : -0.32f - (rhod_cut_cam == 2 ? pr * 0.25f : 0.0f);
        cy = cosf(yaw); sy = sinf(yaw); cp = cosf(pit); sp = sinf(pit); fx = sy * cp; fy = sp; fz = -cy * cp;
    }
    if (mode == M_RHOD && state == ST_INTRO) {                   // cinematic opening: K-car gunships run in, the horse troopers charge, the gate fight, the fuel dump blows, push-in to the player's eyes
        float ie = (float)(rhod_intro_dur - rhod_intro_t); if (ie < 0) ie = 0;
        float iyaw = yaw, ipit = -0.02f;
        if (ie < (float)RI_S2) {                                 // shot 1: chase camera behind the lead gunship as the two K-cars run in on the camp
            float pr = ie / (float)RI_S2, hx, hy, hz, hyaw; rfx_heli_pos(0, ie, &hx, &hy, &hz, &hyaw);
            float cxx = 4.6f + pr * 2.0f, cff = rfx_gd - 43.0f + pr * 17.0f; ex = rfx_px(cxx, cff); ez = rfx_pz(cxx, cff); ey = py + 9.4f - pr * 1.0f;
            float lx = hx * 0.58f + rfx_gx * 0.42f, lz = hz * 0.58f + rfx_gz * 0.42f, ly = hy * 0.58f + 2.7f;
            float ddx = lx - ex, ddz = lz - ez, dl = sqrtf(ddx * ddx + ddz * ddz); iyaw = atan2f(ddx, -ddz); ipit = atan2f(ly - ey, dl > 0.1f ? dl : 0.1f);
        } else if (ie < (float)RI_S3) {                          // shot 2: low tracking camera running beside the mounted SAS troopers
            float pr = (ie - (float)RI_S2) / (float)(RI_S3 - RI_S2), qx, qz, qy; rfx_rider_pos(0, 1, ie, &qx, &qz, &qy);
            float cxx = 4.5f + pr * 1.5f, cff = rfx_gd - 17.0f + pr * 10.0f; ex = rfx_px(cxx, cff); ez = rfx_pz(cxx, cff); ey = py + 2.0f + 0.10f * sinf(ie * 0.31f);
            float lx = qx * 0.80f + rfx_gx * 0.20f, lz = qz * 0.80f + rfx_gz * 0.20f;
            float ddx = lx - ex, ddz = lz - ez, dl = sqrtf(ddx * ddx + ddz * ddz); iyaw = atan2f(ddx, -ddz); ipit = atan2f(1.5f - ey, dl > 0.1f ? dl : 0.1f);
        } else if (ie < (float)RI_S4) {                          // shot 3: close on the two nearest sentries, filmed from the approach during the gate fight
            float pr = (ie - (float)RI_S3) / (float)(RI_S4 - RI_S3), cs = -1.6f - pr * 0.6f, cf = rfx_gd - 11.0f - pr * 1.6f; int s2[2]; rhod_fx_near(rfx_gx, rfx_gz, s2, 2);
            ex = rfx_px(cs, cf); ez = rfx_pz(cs, cf); ey = py + 1.55f;
            float lx = s2[0] >= 0 ? en[s2[0]].x : rfx_gx, lz = s2[0] >= 0 ? en[s2[0]].z : rfx_gz, ddx = lx - ex, ddz = lz - ez, dl = sqrtf(ddx * ddx + ddz * ddz);
            iyaw = atan2f(ddx, -ddz); ipit = atan2f(1.05f - ey, dl > 0.1f ? dl : 0.1f);
        } else if (ie < (float)RI_S5) {                          // shot 4: high wide behind the charging troopers as the camp and fuel dump go up
            float pr = (ie - (float)RI_S4) / (float)(RI_S5 - RI_S4);
            float cxx = -13.0f + pr * 3.0f, cff = rfx_gd - 30.0f + pr * 2.5f; ex = rfx_px(cxx, cff); ez = rfx_pz(cxx, cff); ey = py + 7.6f - pr * 0.5f;
            float lx = rfx_cx, lz = rfx_cz, ddx = lx - ex, ddz = lz - ez, dl = sqrtf(ddx * ddx + ddz * ddz);
            iyaw = atan2f(ddx, -ddz); ipit = atan2f(1.4f - ey, dl > 0.1f ? dl : 0.1f) + 0.05f;
        } else {                                                 // shot 5: push in behind the player and settle into the first-person eye line
            float pr = (ie - (float)RI_S5) / (float)(RI_END - RI_S5); if (pr > 1) pr = 1; float k = 1.0f - pr, gy = atan2f(rfx_gx - px, -(rfx_gz - pz));
            ex = px; ez = pz + k * 4.2f; ey = py + 2.35f - pr * 0.73f;
            float sy0 = atan2f(rfx_gx + rfx_rx * 4.0f - px, -(rfx_gz + rfx_rz * 4.0f - pz));
            iyaw = sy0 * k + gy * pr; ipit = -0.04f + pr * 0.04f;
        }
        cy = cosf(iyaw); sy = sinf(iyaw); cp = cosf(ipit); sp = sinf(ipit); fx = sy * cp; fy = sp; fz = -cy * cp;
    }
    if (mode == M_RHOD && rhod_shake > 0.001f) { ex += sinf(frames * 2.3f) * rhod_shake; ey += cosf(frames * 3.1f) * rhod_shake * 0.7f; }
    float rx = cy, rz = sy, ux = -sy * sp, uy = cp, uz = cy * sp;      // right, up
    float vfx = sy, vfz = -cy, vrx = cy, vrz = sy;                       // horizontal forward and right for the view-cone test
    if (mode == M_RHOD) {                                        // banded sky, sun and clouds: camera-space backdrop at the far plane
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        int sr = skyc & 31, sg = (skyc >> 5) & 31, sb = (skyc >> 10) & 31, warm = (sr - sb) >= 5; const float SZ = -7.0f; const int NB = 7;
        glBegin(GL_QUADS);
        for (int b = 0; b < NB; b++) { float t0 = -1.0f + 2.0f * b / NB, t1 = -1.0f + 2.0f * (b + 1) / NB, k = (float)b / (NB - 1);
            float rr = sr * (1.0f - 0.40f * k) + 1.5f * k, gg = sg * (1.0f - 0.46f * k) + 1.0f * k, bb = sb * (1.0f - 0.20f * k) + 7.0f * k;      // horizon keeps the sky colour, zenith cools to dusk violet or deep day blue
            if (rr > 31) rr = 31; if (gg > 31) gg = 31; if (bb > 31) bb = 31;
            glColor(RGB15((int)rr, (int)gg, (int)bb) | BIT(15));
            glVertex3v16(floattov16(-5.4f), floattov16(t0 * 7.0f), floattov16(SZ)); glVertex3v16(floattov16(5.4f), floattov16(t0 * 7.0f), floattov16(SZ));
            glVertex3v16(floattov16(5.4f), floattov16(t1 * 7.0f), floattov16(SZ)); glVertex3v16(floattov16(-5.4f), floattov16(t1 * 7.0f), floattov16(SZ)); }
        glEnd();
        { static const s16 cl[8][3] = { { 30, 10, 110 }, { 75, 12, 95 }, { 120, 8, 115 }, { 165, 11, 100 }, { 210, 9, 110 }, { 250, 12, 92 }, { 300, 8, 115 }, { 345, 10, 100 } };      // bearing, elevation (deg), width
          for (int i = 0; i < 8; i++) { float b = cl[i][0] * 0.0174533f, e = cl[i][1] * 0.0174533f, ce = cosf(e);
              float dx = sinf(b) * ce, dy = sinf(e), dz = -cosf(b) * ce, dep = dx * fx + dy * fy + dz * fz; if (dep < 0.2f) continue;
              float cxp = -SZ * (dx * rx + dz * rz) / dep, cyp = -SZ * (dx * ux + dy * uy + dz * uz) / dep;
              if (cxp < -4.6f || cxp > 4.6f || cyp < -3.8f || cyp > 4.6f) continue;
              float w = cl[i][2] * 0.0065f / dep, h = w * 0.26f; if (w > 1.7f) w = 1.7f;
              for (int lump = 0; lump < 3; lump++) { float lx = cxp + (lump - 1) * w * 0.62f, ly = cyp + (lump == 1 ? h * 0.28f : 0.0f), lr = lump == 1 ? w : w * 0.72f, lh = lump == 1 ? h : h * 0.72f;
                  glColor(warm ? (lump == 1 ? RGB15(31, 21, 13) | BIT(15) : RGB15(23, 14, 16) | BIT(15)) : (lump == 1 ? RGB15(30, 27, 23) | BIT(15) : RGB15(24, 22, 20) | BIT(15)));
                  glBegin(GL_TRIANGLES);
                  for (int q = 0; q < 8; q++) { float a0 = q * 0.785398f, a1 = (q + 1) * 0.785398f;
                      float x0 = lx + cosf(a0) * lr, y0 = ly + sinf(a0) * lh, x1 = lx + cosf(a1) * lr, y1 = ly + sinf(a1) * lh;
                      glVertex3v16(floattov16(lx), floattov16(ly), floattov16(SZ + 0.05f));
                      glVertex3v16(floattov16(x0), floattov16(y0), floattov16(SZ + 0.05f));
                      glVertex3v16(floattov16(x1), floattov16(y1), floattov16(SZ + 0.05f)); }
                  glEnd(); } } }
        { float sxd = 0.337f, syd = 0.165f, szd = -0.926f, dep = sxd * fx + syd * fy + szd * fz;      // sun: warm disc with a pale ring
          if (dep > 0.25f) { float sxp = -SZ * (sxd * rx + szd * rz) / dep, syp = -SZ * (sxd * ux + syd * uy + szd * uz) / dep;
              if (sxp > -5.0f && sxp < 5.0f && syp > -4.0f && syp < 4.2f)
                  for (int pass = 0; pass < (warm ? 4 : 2); pass++) { float rad = warm ? (pass == 0 ? 1.22f : pass == 1 ? 0.80f : pass == 2 ? 0.46f : 0.24f) : (pass ? 0.30f : 0.66f);
                      glColor(warm ? (pass == 3 ? RGB15(31, 30, 23) | BIT(15) : pass == 2 ? RGB15(31, 25, 13) | BIT(15) : pass == 1 ? RGB15(31, 20, 10) | BIT(15) : RGB15(28, 16, 8) | BIT(15)) : (pass ? RGB15(31, 29, 21) | BIT(15) : RGB15(25, 28, 29) | BIT(15)));
                      glBegin(GL_TRIANGLES);
                      for (int q = 0; q < 10; q++) { float a0 = q * 0.6283185f, a1 = (q + 1) * 0.6283185f;
                          glVertex3v16(floattov16(sxp), floattov16(syp), floattov16(SZ + 0.06f));
                          glVertex3v16(floattov16(sxp + cosf(a0) * rad), floattov16(syp + sinf(a0) * rad), floattov16(SZ + 0.06f));
                          glVertex3v16(floattov16(sxp + cosf(a1) * rad), floattov16(syp + sinf(a1) * rad), floattov16(SZ + 0.06f)); }
                      glEnd(); } } }
        glEnable(GL_FOG);
    }
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(ex * SC, ey * SC, ez * SC, (ex + fx) * SC, (ey + fy) * SC, (ez + fz) * SC, 0.0f, 1.0f, 0.0f);
    glDisable(GL_OUTLINE);
    lights_on();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(1));
    if (mode == M_RHOD) {                                       // static world: GPU display lists (ICW / Tony Soprano method), visible chunks and cells
        float ccx = px, ccz = pz, cr_h = 74.0f, cr_c = 78.0f;
        int intro = state == ST_INTRO;
        if (intro) {                                             // intro cameras sit away from the player: cull around the lens and keep the camp action in view
            float ie = (float)(rhod_intro_dur - rhod_intro_t); if (ie < 0) ie = 0;
            ccx = ex; ccz = ez; cr_h = 40.0f; cr_c = 22.0f;
            if (ie >= (float)RI_S4 && ie < (float)RI_S5) { cr_h = 50.0f; cr_c = 36.0f; }
        } else fr_allow(760u, 2600u);                            // the whole visible map of structures and ground gets its own share of the frame budget
        rhod_world_lists();
        glCallList(dl_far); glCallList(dl_terr);
        glBindTexture(0, 0);
        draw_water();
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(0)); glColor(RGB15(31, 31, 31) | BIT(15));
        draw_tracks();
        if (intro) {
            for (int c = 0; c < 16; c++) {
                float dx = dl_gx[c] - ccx, dz = dl_gz[c] - ccz;
                if (dx * dx + dz * dz > cr_h * cr_h) continue;
                if (dx * fx + dz * fz < -26.0f) continue;
                glCallList(dl_gchunk[c]);
            }
            for (int c = 0; c < BCS * BCS; c++) {
                if (!dl_cell[c]) continue;
                float dx = ccx < dl_cx0[c] ? dl_cx0[c] - ccx : ccx > dl_cx1[c] ? ccx - dl_cx1[c] : 0.0f;
                float dz = ccz < dl_cz0[c] ? dl_cz0[c] - ccz : ccz > dl_cz1[c] ? ccz - dl_cz1[c] : 0.0f;
                if (dx * dx + dz * dz > cr_c * cr_c) continue;
                glCallList(dl_cell[c]);
            }
        } else {                                                 // structures first (nearest first), then the ground tiles: the budget only ever drops the farthest
            int ord[BCS * BCS], n = 0; float dd[BCS * BCS];
            for (int c = 0; c < BCS * BCS; c++) {
                if (!dl_cell[c]) continue;
                float mx = (dl_cx0[c] + dl_cx1[c]) * 0.5f - ccx, mz = (dl_cz0[c] + dl_cz1[c]) * 0.5f - ccz;
                float ex2 = (dl_cx1[c] - dl_cx0[c]) * 0.5f, ez2 = (dl_cz1[c] - dl_cz0[c]) * 0.5f, rad = sqrtf(ex2 * ex2 + ez2 * ez2);
                float d = sqrtf(mx * mx + mz * mz);
                if (d - rad > cr_c) continue;
                if (rad < 30.0f && rhod_cull(mx, mz, rad, vfx, vfz, vrx, vrz)) continue;
                ord[n] = c; dd[n] = d < rad ? 0.0f : d - rad; n++;
            }
            for (int i = 1; i < n; i++) { int c = ord[i], j = i - 1; float d = dd[i]; while (j >= 0 && dd[j] > d) { ord[j + 1] = ord[j]; dd[j + 1] = dd[j]; j--; } ord[j + 1] = c; dd[j + 1] = d; }
            for (int i = 0; i < n; i++) glCallList(dl_cell[ord[i]]);
            n = 0;
            for (int c = 0; c < 16; c++) {
                float dx = dl_gx[c] - ccx, dz = dl_gz[c] - ccz, d = sqrtf(dx * dx + dz * dz);
                if (d > cr_h) continue;
                if (rhod_cull(dx, dz, 26.0f, vfx, vfz, vrx, vrz)) continue;
                ord[n] = c; dd[n] = d; n++;
            }
            for (int i = 1; i < n; i++) { int c = ord[i], j = i - 1; float d = dd[i]; while (j >= 0 && dd[j] > d) { ord[j + 1] = ord[j]; dd[j + 1] = dd[j]; j--; } ord[j + 1] = c; dd[j + 1] = d; }
            for (int i = 0; i < n; i++) glCallList(dl_gchunk[ord[i]]);
        }
        glBindTexture(0, 0);
    } else {
        glBegin(GL_QUADS);                                           // ground and horizon
        float G = (H->half / 8.0f + 200) * SC; v16 g = floattov16(G > 7.9f ? 7.9f : G);
        v16 gy = tLand ? floattov16(-0.012f) : 0; glColor(groundc); glVertex3v16(-g, gy, -g); glVertex3v16(-g, gy, g); glVertex3v16(g, gy, g); glVertex3v16(g, gy, -g);
        for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; float dx = (c->x0 + c->x1) * .5f - px, dz = (c->z0 + c->z1) * .5f - pz; float rr = (c->x1 - c->x0 + c->z1 - c->z0) * .5f; float dd = dx * dx + dz * dz; if (dd > 95 * 95) continue; if (dd > rr * rr && dx * fx + dz * fz < -rr * 0.7f) continue; draw_cb(c, 0); }
        glEnd();
    }
    if (mode == M_RHOD) {                                        // hill rings, far mountains, real 3D scenery props (acacias, huts, tents, rocks, towers, trucks) and ground scatter
        if (state == ST_INTRO) fr_cap(700u, 2100u); else fr_allow(380u, 1150u);
        { int intro = state == ST_INTRO;
          glCallList(dl_ridge); glCallList(dl_mtn);
          int pn = 0; const u8 *pp = rhod_props(rhod_cur, &pn);
          for (int i = 0; i < pn; i++) {              // cut-out acacias and bushes: two crossed quads each, visible across the whole map
              int t = pp[i * 8]; if (t != 0 && t != 6) continue;
              if (!(t == 0 ? tTreeCut : tBushCut)) continue;
              float x = (s16)(pp[i * 8 + 2] | (pp[i * 8 + 3] << 8)) / 8.0f, z = (s16)(pp[i * 8 + 4] | (pp[i * 8 + 5] << 8)) / 8.0f;
              float s = (pp[i * 8 + 6] | (pp[i * 8 + 7] << 8)) / 256.0f; if (s < 0.2f) s = 1.0f;
              float dx = x - px, dz = z - pz, rad = (t == 0 ? 4.6f : 3.4f) * s;
              float cmax = intro ? 70.0f : 76.0f;
              if (dx * dx + dz * dz > cmax * cmax) continue;
              if (dx * dx + dz * dz > rad * rad) { if (intro ? (dx * fx + dz * fz < -rad) : rhod_cull(dx, dz, rad, vfx, vfz, vrx, vrz)) continue; }
              if (t == 0 || t == 6) {                 // pre-rendered cut-out foliage: crossed colour-key quads, 3 for acacia, 2 for bush
                  float hw = (t == 0 ? 2.05f : 1.05f) * s, hh = (t == 0 ? 4.9f : 1.45f) * s;
                  int tex = t == 0 ? tTreeCut : tBushCut, np = 2; if (!tex) continue;
                  if (!fr_room((u32)np * 4u + 4u, (u32)np * 16u + 16u)) continue;
                  glPushMatrix(); glTranslatef(x * SC, 0.0f, z * SC); glScalef(s, s, s);
                  glBindTexture(0, tex); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
                  glColor(t == 0 ? rc_sky(RGB15(26, 25, 19), RGB15(21, 27, 20)) : rc_sky(RGB15(27, 26, 20), RGB15(22, 28, 21)));
                  for (int k = 0; k < np; k++) {
                      glPushMatrix(); glRotateY(pp[i * 8 + 1] * 360.0f / 256.0f + k * (t == 0 ? 60.0f : 90.0f));
                      glBegin(GL_QUADS);
                      glTexCoord2t16(0, 0); glVertex3v16(floattov16(-hw * SC), floattov16(hh * SC), 0);
                      glTexCoord2t16(2048, 0); glVertex3v16(floattov16(hw * SC), floattov16(hh * SC), 0);
                      glTexCoord2t16(2048, 2048); glVertex3v16(floattov16(hw * SC), 0, 0);
                      glTexCoord2t16(0, 2048); glVertex3v16(floattov16(-hw * SC), 0, 0);
                      glEnd(); glPopMatrix(1);
                  }
                  glPopMatrix(1); glBindTexture(0, 0); continue;
              }
          }
          { int ord[170], n = 0; float dd[170];      // landmark models: nearest first, full model inside 30 m, small far LOD out to 74 m
            for (int i = 0; i < pn && i < 170; i++) { int t = pp[i * 8]; if (t <= 0 || t == 6 || t > 11) continue;
                int slot = t == 7 ? 16 : t == 8 ? 17 : t == 9 ? 18 : t == 10 ? 19 : t == 11 ? 20 : t;
                if (!mdl_dl[slot]) continue;
                float x = (s16)(pp[i * 8 + 2] | (pp[i * 8 + 3] << 8)) / 8.0f, z = (s16)(pp[i * 8 + 4] | (pp[i * 8 + 5] << 8)) / 8.0f;
                float s = (pp[i * 8 + 6] | (pp[i * 8 + 7] << 8)) / 256.0f; if (s < 0.2f) s = 1.0f;
                float dx = x - px, dz = z - pz, rad = (t == 1 ? 4.6f : t == 8 ? 7.5f : t == 9 ? 6.0f : t == 7 ? 5.5f : t == 11 ? 3.0f : 3.4f) * s;
                float d2 = dx * dx + dz * dz, cmax = intro ? 26.0f : 74.0f;
                if (d2 > cmax * cmax) continue;
                if (d2 > rad * rad) { if (intro ? (dx * fx + dz * fz < -rad) : rhod_cull(dx, dz, rad, vfx, vfz, vrx, vrz)) continue; }
                ord[n] = i; dd[n] = d2; n++;
            }
            for (int i = 1; i < n; i++) { int c = ord[i], j = i - 1; float d = dd[i]; while (j >= 0 && dd[j] > d) { ord[j + 1] = ord[j]; dd[j + 1] = dd[j]; j--; } ord[j + 1] = c; dd[j + 1] = d; }
            for (int k = 0; k < n; k++) { int i = ord[k], t = pp[i * 8];
              int slot = t == 7 ? 16 : t == 8 ? 17 : t == 9 ? 18 : t == 10 ? 19 : t == 11 ? 20 : t;
              float x = (s16)(pp[i * 8 + 2] | (pp[i * 8 + 3] << 8)) / 8.0f, z = (s16)(pp[i * 8 + 4] | (pp[i * 8 + 5] << 8)) / 8.0f;
              float s = (pp[i * 8 + 6] | (pp[i * 8 + 7] << 8)) / 256.0f; if (s < 0.2f) s = 1.0f;
              const u32 *dl = (!intro && dd[k] > 30.0f * 30.0f && mdl_far[slot]) ? mdl_far[slot] : mdl_dl[slot];
              glPushMatrix(); glTranslatef(x * SC, 0.0f, z * SC); glRotateY(pp[i * 8 + 1] * 360.0f / 256.0f); glScalef(s, s, s);
              u32 p0 = fr_p, v0 = fr_v; glCallList(dl); int drew = (fr_p != p0 || fr_v != v0 || !fr_on);
              glPopMatrix(1);
              if (!drew) continue;
              if (t == 7 && dd[k] < 42.0f * 42.0f && fr_room(14u, 52u)) {   // waving flag cloth on the flagpole
                  glBindTexture(0, 0); glDisable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
                  glPushMatrix(); glTranslatef(x * SC, 0.0f, z * SC); glRotateY(pp[i * 8 + 1] * 360.0f / 256.0f); glScalef(s, s, s);
                  for (int seg = 0; seg < 4; seg++) {
                      float u0 = seg * 0.36f, u1 = u0 + 0.36f, xa = 0.09f + u0, xb = 0.09f + u1;
                      float v0 = sinf(frames * 0.16f + seg * 1.4f) * 0.13f * (seg + 1) / 4.0f, v1 = sinf(frames * 0.16f + (seg + 1) * 1.4f) * 0.13f * (seg + 1) / 4.0f;
                      for (int band = 0; band < 3; band++) {
                          u16 col = band == 1 ? RGB15(30, 29, 25) | BIT(15) : (band == 0 ? RGB15(8, 20, 10) | BIT(15) : RGB15(10, 24, 12) | BIT(15));
                          float ya = 5.00f + band * 0.30f, yb = ya + 0.30f; glColor(col);
                          glBegin(GL_QUADS);
                          glVertex3v16(floattov16(xa * SC), floattov16(ya * SC), floattov16(v0 * SC));
                          glVertex3v16(floattov16(xb * SC), floattov16(ya * SC), floattov16(v1 * SC));
                          glVertex3v16(floattov16(xb * SC), floattov16(yb * SC), floattov16(v1 * SC));
                          glVertex3v16(floattov16(xa * SC), floattov16(yb * SC), floattov16(v0 * SC));
                          glEnd();
                      }
                  }
                  glPopMatrix(1); glEnable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
              }
              if (t == 11 && dd[k] < 36.0f * 36.0f && fr_room(18u, 72u)) {   // campfire: flickering crossed flame quads, rising smoke puffs and a warm ground glow
                  float fl = 0.86f + 0.14f * sinf(frames * 0.47f + x * 1.3f), fh = 0.78f * fl, fw = 0.26f * fl;
                  glBindTexture(0, 0); glDisable(GL_FOG);
                  glPolyFmt(POLY_ALPHA(24) | POLY_CULL_NONE | POLY_ID(2));
                  glBegin(GL_QUADS);
                  for (int r = 0; r < 2; r++) {
                      float ax = r ? rx : -rz, az = r ? rz : rx, w = fw * (r ? 0.8f : 1.0f), tipx = x + sinf(frames * 0.31f + r) * 0.10f, tipz = z + cosf(frames * 0.27f + r) * 0.10f;
                      glColor(RGB15(31, 12, 3) | BIT(15));
                      glVertex3v16(floattov16((x - ax * w) * SC), floattov16(0.12f * SC), floattov16((z - az * w) * SC));
                      glVertex3v16(floattov16((x + ax * w) * SC), floattov16(0.12f * SC), floattov16((z + az * w) * SC));
                      glVertex3v16(floattov16((tipx + ax * w * 0.25f) * SC), floattov16((0.14f + fh) * SC), floattov16((tipz + az * w * 0.25f) * SC));
                      glVertex3v16(floattov16((tipx - ax * w * 0.25f) * SC), floattov16((0.14f + fh) * SC), floattov16((tipz - az * w * 0.25f) * SC));
                  }
                  glEnd();
                  glPolyFmt(POLY_ALPHA(28) | POLY_CULL_NONE | POLY_ID(2));
                  glBegin(GL_QUADS);
                  for (int r = 0; r < 2; r++) {
                      float ax = r ? rx : -rz, az = r ? rz : rx, w = fw * 0.52f, h = fh * 0.62f, tipx = x + sinf(frames * 0.4f + r) * 0.06f, tipz = z + cosf(frames * 0.33f + r) * 0.06f;
                      glColor(RGB15(31, 26, 9) | BIT(15));
                      glVertex3v16(floattov16((x - ax * w) * SC), floattov16(0.14f * SC), floattov16((z - az * w) * SC));
                      glVertex3v16(floattov16((x + ax * w) * SC), floattov16(0.14f * SC), floattov16((z + az * w) * SC));
                      glVertex3v16(floattov16((tipx + ax * w * 0.2f) * SC), floattov16((0.16f + h) * SC), floattov16((tipz + az * w * 0.2f) * SC));
                      glVertex3v16(floattov16((tipx - ax * w * 0.2f) * SC), floattov16((0.16f + h) * SC), floattov16((tipz - az * w * 0.2f) * SC));
                  }
                  glEnd();
                  glPolyFmt(POLY_ALPHA(14) | POLY_CULL_NONE | POLY_ID(2));
                  glBegin(GL_QUADS);
                  for (int pf = 0; pf < 6; pf++) {
                      float ph = frames * 0.010f + pf / 6.0f + x * 0.13f; ph -= (int)ph;
                      float sy2 = 1.05f + ph * 3.6f, sw2 = 0.26f + ph * 0.80f, sx2 = x + sinf(ph * 4.2f + pf * 1.7f) * 0.36f + ph * 0.85f, sz2 = z + cosf(ph * 3.6f + pf * 1.1f) * 0.30f - ph * 0.35f;
                      u16 sc2 = ph < 0.45f ? RGB15(19, 18, 16) | BIT(15) : RGB15(27, 26, 24) | BIT(15); glColor(sc2);
                      glVertex3v16(floattov16((sx2 - rx * sw2) * SC), floattov16(sy2 * SC), floattov16((sz2 - rz * sw2) * SC));
                      glVertex3v16(floattov16((sx2 + rx * sw2) * SC), floattov16(sy2 * SC), floattov16((sz2 + rz * sw2) * SC));
                      glVertex3v16(floattov16((sx2 + rx * sw2 * 0.8f) * SC), floattov16((sy2 + sw2 * 0.9f) * SC), floattov16((sz2 + rz * sw2 * 0.8f) * SC));
                      glVertex3v16(floattov16((sx2 - rx * sw2 * 0.8f) * SC), floattov16((sy2 + sw2 * 0.9f) * SC), floattov16((sz2 - rz * sw2 * 0.8f) * SC));
                  }
                  glEnd();
                  glEnable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
              }
            } }
        }
        if (state == ST_INTRO) fr_cap(760u, 2300u); else fr_allow(140u, 460u);
        if (state != ST_INTRO) {   // drifting dust motes in the sunlit air around the player and a few birds circling high over the bush
            glBindTexture(0, 0); glDisable(GL_FOG);
            glPolyFmt(POLY_ALPHA(12) | POLY_CULL_NONE | POLY_ID(2));
            if (fr_room(88u, 352u)) { glBegin(GL_QUADS);
            for (int d = 0; d < 22; d++) {
                float ph = frames * 0.0038f * (d & 1 ? 1.0f : -0.8f);
                float mx = px + sinf(d * 1.31f + ph) * (2.2f + (d % 5) * 0.85f), mz = pz + cosf(d * 0.93f + ph * 1.3f) * (2.2f + (d % 6) * 0.75f);
                float my = 0.35f + (fmodf(d * 0.37f + frames * 0.0042f, 1.0f)) * 2.7f, mw = 0.024f + (d % 3) * 0.012f;
                glColor((d % 4 == 0 ? RGB15(31, 29, 22) : RGB15(27, 24, 17)) | BIT(15));
                glVertex3v16(floattov16((mx - rx * mw) * SC), floattov16((my - mw) * SC), floattov16((mz - rz * mw) * SC));
                glVertex3v16(floattov16((mx + rx * mw) * SC), floattov16((my - mw) * SC), floattov16((mz + rz * mw) * SC));
                glVertex3v16(floattov16((mx + rx * mw) * SC), floattov16((my + mw) * SC), floattov16((mz + rz * mw) * SC));
                glVertex3v16(floattov16((mx - rx * mw) * SC), floattov16((my + mw) * SC), floattov16((mz - rz * mw) * SC));
            }
            glEnd(); }
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
            if (fr_room(12u, 36u)) { glBegin(GL_TRIANGLES);
            for (int bd = 0; bd < 6; bd++) {
                float ba = frames * (0.0036f + bd * 0.0007f) + bd * 1.7f, brd = 14.0f + (bd % 3) * 3.5f;
                float bx = -2.0f + sinf(ba) * brd, bz = -10.0f + cosf(ba) * brd, by = 10.5f + (bd % 4) * 1.1f;
                float fwx = cosf(ba), fwz = -sinf(ba), sdx = sinf(ba), sdz = cosf(ba);
                float flap = sinf(frames * 0.24f + bd * 1.3f) * 0.38f - 0.06f;
                float nx = bx + fwx * 0.80f, nz = bz + fwz * 0.80f, tx = bx - fwx * 0.40f, tz = bz - fwz * 0.40f;
                glColor(RGB15(7, 7, 8) | BIT(15));
                glVertex3v16(floattov16(nx * SC), floattov16(by * SC), floattov16(nz * SC));
                glVertex3v16(floattov16((bx - fwx * 0.12f + sdx * 1.25f) * SC), floattov16((by + flap) * SC), floattov16((bz - fwz * 0.12f + sdz * 1.25f) * SC));
                glVertex3v16(floattov16(tx * SC), floattov16(by * SC), floattov16(tz * SC));
                glVertex3v16(floattov16(nx * SC), floattov16(by * SC), floattov16(nz * SC));
                glVertex3v16(floattov16(tx * SC), floattov16(by * SC), floattov16(tz * SC));
                glVertex3v16(floattov16((bx - fwx * 0.12f - sdx * 1.25f) * SC), floattov16((by + flap) * SC), floattov16((bz - fwz * 0.12f - sdz * 1.25f) * SC));
            }
            glEnd(); }
            glEnable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        }
        for (int r = 0; r < rail_n; r++) { float dx = rl_x[r] - px, dz = rl_z[r] - pz; if (dx * dx + dz * dz > 74 * 74) continue; rail_draw(r); }
        for (int v = 0; v < veh_n; v++) { if (v == veh_in - 1) continue; float dx = vh_x[v] - px, dz = vh_z[v] - pz; if (dx * dx + dz * dz > 74 * 74) continue; veh_draw(v); }
        glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glColor(RGB15(31, 31, 31) | BIT(15));
        if (state != ST_INTRO) fr_allow(220u, 700u);
        { int best = -1; float bd = 1e9f; for (int c = 0; c < 64; c++) { if (!dl_rchunk[c]) continue; float dx = dl_rx[c] - px, dz = dl_rz[c] - pz, d2 = dx * dx + dz * dz; if (d2 < 24.0f * 24.0f && d2 < bd) { bd = d2; best = c; } }
          for (int k = -1; k < 64; k++) { int c = k < 0 ? best : k; if (c < 0 || !dl_rchunk[c] || (k >= 0 && c == best)) continue; float dx = dl_rx[c] - px, dz = dl_rz[c] - pz, d2 = dx * dx + dz * dz; if (d2 > 22.0f * 22.0f) continue; if (d2 > 6.0f * 6.0f && dx * fx + dz * fz < -3.0f) continue; glCallList(dl_rchunk[c]); } }
    }
    if (useTex && mode != M_RHOD) {                                                // shared asset library: tiled land type, skyline ring, building facades
        const u16 W15 = RGB15(31, 31, 31) | BIT(15); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        if (tLand) {
            glBindTexture(0, tLand); glBegin(GL_QUADS); glColor(W15); const float TL = 12; int ix = (int)floorf(px / TL), iz = (int)floorf(pz / TL);
            for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { float x0 = (ix + i) * TL, z0 = (iz + j) * TL, x1 = x0 + TL, z1 = z0 + TL;
                glTexCoord2t16(inttot16(0), inttot16(0)); glVertex3v16(floattov16(x0 * SC), 0, floattov16(z0 * SC)); glTexCoord2t16(inttot16(0), inttot16(128)); glVertex3v16(floattov16(x0 * SC), 0, floattov16(z1 * SC));
                glTexCoord2t16(inttot16(128), inttot16(128)); glVertex3v16(floattov16(x1 * SC), 0, floattov16(z1 * SC)); glTexCoord2t16(inttot16(128), inttot16(0)); glVertex3v16(floattov16(x1 * SC), 0, floattov16(z0 * SC)); }
            glEnd();
        }
        if (tSky) {
            glBindTexture(0, tSky); glBegin(GL_QUADS); glColor(W15); const float RR = 110;
            for (int k = 0; k < 8; k++) { float a0 = k * 0.785398f, a1 = (k + 1) * 0.785398f; int ua = (k & 1) ? 64 : 0, ub = ua + 64;
                float x0 = ex + RR * sinf(a0), z0 = ez - RR * cosf(a0), x1 = ex + RR * sinf(a1), z1 = ez - RR * cosf(a1);
                glTexCoord2t16(inttot16(ua), inttot16(64)); glVertex3v16(floattov16(x0 * SC), floattov16(-2 * SC), floattov16(z0 * SC)); glTexCoord2t16(inttot16(ub), inttot16(64)); glVertex3v16(floattov16(x1 * SC), floattov16(-2 * SC), floattov16(z1 * SC));
                glTexCoord2t16(inttot16(ub), inttot16(0)); glVertex3v16(floattov16(x1 * SC), floattov16(50 * SC), floattov16(z1 * SC)); glTexCoord2t16(inttot16(ua), inttot16(0)); glVertex3v16(floattov16(x0 * SC), floattov16(50 * SC), floattov16(z0 * SC)); }
            glEnd();
        }
        if (tWall) {
            glBindTexture(0, tWall); glBegin(GL_QUADS);
            for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (!c->tall) continue; float dx = (c->x0 + c->x1) * .5f - px, dz = (c->z0 + c->z1) * .5f - pz; if (dx * dx + dz * dz > 95 * 95) continue;
                for (int f = 1; f <= 4; f++) { float wd = (f <= 2) ? c->x1 - c->x0 : c->z1 - c->z0, ht = c->y1 - c->y0; int sw = (int)(wd * 16), sv = (int)(ht * 16); if (sw > 2000) sw = 2000; if (sv > 2000) sv = 2000;
                    glColor(shade(W15, LV[f])); for (int k = 0; k < 4; k++) { glTexCoord2t16(inttot16(FC[f][k][f <= 2 ? 0 : 2] * sw), inttot16((1 - FC[f][k][1]) * sv)); glVertex3v16(c->X[FC[f][k][0]], c->Y[FC[f][k][1]], c->Z[FC[f][k][2]]); } } }
            glEnd();
        }
        glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(1));
    }
    if (state == ST_INTRO) fr_cap(840u, 2550u); else fr_allow(150u, 450u);
    if (mode == M_RHOD) {                                        // dark blob shadows: enemies and pickups are grounded
        glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBegin(GL_TRIANGLES);
        u16 shc = RGB15(3, 2, 1) | BIT(15);
        for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue; float dx = n->x - px, dz = n->z - pz; if (dx * dx + dz * dz > 80 * 80) continue; float sc = ET[n->type].scale / 100.0f; if (sc < 0.6f) sc = 0.6f; blob_shadow(n->x, n->y + 0.035f, n->z, 0.52f * sc, shc); }
        for (int i = 0; i < npk; i++) { const Pk *k = &pk[i]; if (k->taken) continue; blob_shadow(k->x, 0.035f, k->z, 0.34f, shc); }
        for (int v = 0; v < veh_n; v++) { if (v == veh_in - 1) continue; blob_shadow(vh_x[v], vh_y[v] + 0.05f, vh_z[v], vh_t[v] == 0 ? 1.85f : vh_t[v] == 3 ? 1.05f : 1.7f, shc); }
        for (int r = 0; r < rail_n; r++) if (rl_t[r] >= 2) blob_shadow(rl_x[r], rl_y[r] + 0.05f, rl_z[r], 3.0f, shc);
        { int pn = 0; const u8 *pp = rhod_props(rhod_cur, &pn);         // contact shadows under scenery props
          for (int i = 0; i < pn; i++) { int t = pp[i * 8]; float x = (s16)(pp[i * 8 + 2] | (pp[i * 8 + 3] << 8)) / 8.0f, z = (s16)(pp[i * 8 + 4] | (pp[i * 8 + 5] << 8)) / 8.0f, s = (pp[i * 8 + 6] | (pp[i * 8 + 7] << 8)) / 256.0f; if (s < 0.2f) s = 1.0f;
              float dx = x - px, dz = z - pz; if (dx * dx + dz * dz > 12.0f * 12.0f) continue;
              float r = t == 0 ? 1.35f : t == 6 ? 0.80f : t == 1 ? 2.75f : t == 2 ? 2.35f : t == 3 ? 1.65f : t == 4 ? 2.05f : t == 5 ? 2.05f : t == 7 ? 0.55f : t == 8 ? 0.95f : t == 9 ? 1.85f : t == 10 ? 0.85f : 1.0f;
              blob_shadow(x, 0.052f, z, r * s, (t == 8 || t == 7) ? RGB15(11, 10, 9) | BIT(15) : shc); } }
        glEnd();
    }
    if (mode == M_RHOD) {                                        // worn dirt aprons around buildings, tents, towers, the gate arch and fuel drums
        glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(14) | POLY_CULL_NONE | POLY_ID(1)); glBegin(GL_TRIANGLES);
        int pn = 0; const u8 *pp = rhod_props(rhod_cur, &pn);
        for (int i = 0; i < pn; i++) { int t = pp[i * 8]; if (t < 1 || t > 10 || t == 3 || t == 6 || t == 7) continue;
            float x = (s16)(pp[i * 8 + 2] | (pp[i * 8 + 3] << 8)) / 8.0f, z = (s16)(pp[i * 8 + 4] | (pp[i * 8 + 5] << 8)) / 8.0f, s = (pp[i * 8 + 6] | (pp[i * 8 + 7] << 8)) / 256.0f; if (s < 0.2f) s = 1.0f;
            float dx = x - px, dz = z - pz; if (dx * dx + dz * dz > 10.0f * 10.0f) continue;
            float r = t == 1 ? 3.35f : t == 2 ? 2.75f : t == 4 ? 2.35f : t == 5 ? 2.45f : t == 9 ? 2.6f : t == 8 ? 1.6f : 1.2f;
            blob_shadow(x, 0.070f, z, r * s, RGB15(15, 12, 7) | BIT(15)); }
        glEnd(); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    }
    glBindTexture(0, 0);   // untextured figures, gun and HUD quads (disable would drop the world textures on this driver)
    glBegin(GL_QUADS);
    if (mode != M_RHOD) for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue; const Et *t = &ET[n->type]; float dx = n->x - px, dz = n->z - pz; if (dx * dx + dz * dz > 65 * 65) continue; if (dx * fx + dz * fz < -3) continue; u16 col = n->hurt > 0 ? RGB15(31, 28, 20) | BIT(15) : t->col | BIT(15); person(n->x, n->y, n->z, n->yaw, t->scale / 100.0f, col, RGB15(24, 18, 14) | BIT(15), n->anim, n->burst > 0 ? 1.4f : n->st ? 0.9f : 0.0f); }
    for (int i = 0; i < npk; i++) { const Pk *k = &pk[i]; if (k->taken) continue; float ddx = k->x - px, ddz = k->z - pz; if (ddx * ddx + ddz * ddz > 28.0f * 28.0f || ddx * fx + ddz * fz < -1.5f) continue; if (!fr_room(12, 48)) continue; float a = frames * 0.07f + i; u16 c = k->type == 4 ? RGB15(31, 27, 6) | BIT(15) : k->type == 5 ? RGB15(8, 28, 8) | BIT(15) : k->type == 6 ? RGB15(8, 16, 28) | BIT(15) : RGB15(28, 20, 8) | BIT(15); float bo = sinf(frames * 0.05f + i) * 0.15f; qbox(k->x, k->y + bo, k->z, 0.38f, 0.76f, 0.38f, a, c); qbox(k->x, k->y + bo + 0.19f, k->z, 0.38f, 0.38f, 0.38f, a + 0.78f, shade(c, 28)); }
    for (int i = 0; i < ne0; i++) if (E0[i].type == 8 && fr_room(30, 312)) person(E0[i].x / 8.0f, floor_at(E0[i].x / 8.0f, E0[i].z / 8.0f, 20, .4f), E0[i].z / 8.0f, 0.5f + i, 1, RGB15(10, 16, 24) | BIT(15), RGB15(24, 18, 14) | BIT(15), 0, 0);
    if (tp) person(px, py, pz, yaw, 1, RGB15(8, 14, 26) | BIT(15), RGB15(26, 20, 16) | BIT(15), bob, 0);
    if (mode != M_SAND && (H->ex || H->ez)) { float a = frames * 0.03f; qbox(H->ex / 8.0f, floor_at(H->ex / 8.0f, H->ez / 8.0f, 20, 1), H->ez / 8.0f, 1.6f, 0.15f, 1.6f, a, RGB15(10, 28, 10) | BIT(15)); }
    if (mode == M_RHOD) for (int e = 0; e < 8; e++) if (rhod_hitk[e] > 0) { float k = rhod_hitk[e] / 9.0f, rr = rhod_hitc[e] ? 0.06f + 0.07f * (1 - k) : 0.10f + 0.26f * (1 - k), hh = rhod_hitc[e] ? rr : 0.16f + 0.36f * (1 - k);
        u16 pc = rhod_hitc[e] ? RGB15(31, 28, 12) | BIT(15) : RGB15(23, 17, 11) | BIT(15); float x = rhod_hitx[e], y = rhod_hity[e] + hh * 0.5f, z = rhod_hitz[e]; float xl = x - cy * rr, zl = z - sy * rr, xr = x + cy * rr, zr = z + sy * rr;
        glColor(shade(pc, (int)(8 + 24 * k))); glVertex3v16(floattov16(xl * SC), floattov16((y - hh * 0.5f) * SC), floattov16(zl * SC)); glVertex3v16(floattov16(xr * SC), floattov16((y - hh * 0.5f) * SC), floattov16(zr * SC)); glVertex3v16(floattov16(xr * SC), floattov16((y + hh * 0.5f) * SC), floattov16(zr * SC)); glVertex3v16(floattov16(xl * SC), floattov16((y + hh * 0.5f) * SC), floattov16(zl * SC)); }
    if (mode == M_RHOD && state == ST_PLAY) for (int g = 0; g < 4; g++) if (rhod_gr_live[g]) { u16 gc2 = ((frames >> 2) & 1) ? RGB15(31, 10, 4) | BIT(15) : RGB15(31, 26, 8) | BIT(15); qbox(rhod_gr[g].x, rhod_gr[g].y - 1.36f, rhod_gr[g].z, 0.17f, 0.17f, 0.17f, frames * 0.25f, gc2); }
    glEnd();
    if (mode == M_RHOD && rhod_boom_t > 0) {                   // blast: layered camera-facing fireball and smoke that fade out, not screen-filling boxes
        float bk = 1.0f - rhod_boom_t / 30.0f; if (bk < 0) bk = 0; if (bk > 1) bk = 1;
        float vr = rhod_br * 0.42f; if (vr > 2.2f) vr = 2.2f; if (vr < 0.8f) vr = 0.8f;
        float r = vr * (0.35f + 0.5f * bk), my = 0.45f + 0.9f * bk;
        float dc = sqrtf((px - rhod_bx) * (px - rhod_bx) + (pz - rhod_bz) * (pz - rhod_bz)), rmax = dc * 0.55f; if (rmax < 0.3f) rmax = 0.3f; if (r > rmax) r = rmax;      // keep the fireball in front of the camera, never wrapping around it
        glDisable(GL_FOG);
        for (int ly = 0; ly < 3; ly++) {
            float lr = ly == 0 ? r : ly == 1 ? r * 0.68f : r * 0.34f;
            u16 lc = ly == 0 ? (bk < 0.5f ? RGB15(18, 15, 12) | BIT(15) : RGB15(9, 8, 8) | BIT(15)) : ly == 1 ? (bk < 0.45f ? RGB15(31, 14, 4) | BIT(15) : RGB15(15, 8, 5) | BIT(15)) : (bk < 0.35f ? RGB15(31, 29, 16) | BIT(15) : RGB15(31, 18, 6) | BIT(15));
            int al = ly == 0 ? (int)(18 - 12 * bk) : ly == 1 ? (int)(26 - 15 * bk) : (int)(31 - 18 * bk); if (al < 3) al = 3;
            glPolyFmt(POLY_ALPHA(al) | POLY_CULL_NONE | POLY_ID(1));
            glBegin(GL_TRIANGLES); glColor(lc);
            for (int q = 0; q < 10; q++) { float a0 = q * 0.6283185f, a1 = (q + 1) * 0.6283185f;
                glVertex3v16(floattov16(rhod_bx * SC), floattov16(my * SC), floattov16(rhod_bz * SC));
                glVertex3v16(floattov16((rhod_bx + (rx * cosf(a0) + ux * sinf(a0)) * lr) * SC), floattov16((my + uy * sinf(a0) * lr) * SC), floattov16((rhod_bz + (rz * cosf(a0) + uz * sinf(a0)) * lr) * SC));
                glVertex3v16(floattov16((rhod_bx + (rx * cosf(a1) + ux * sinf(a1)) * lr) * SC), floattov16((my + uy * sinf(a1) * lr) * SC), floattov16((rhod_bz + (rz * cosf(a1) + uz * sinf(a1)) * lr) * SC)); }
            glEnd();
        }
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glEnable(GL_FOG);
    }
    if (state == ST_INTRO) fr_cap(1150u, 3300u); else fr_allow(420u, 1300u);
    if (mode == M_RHOD) {
        lights_on();
        glEnable(GL_OUTLINE);
        draw_soldiers_lit(fx, fz, cy, sy);
        glDisable(GL_OUTLINE);
        glBindTexture(0, 0);
        fr_cap(FR_PLIM, FR_VLIM);
        if (state == ST_PLAY) {                               // enemy tracer rounds: bright streaks from the shooter toward the player, with a muzzle bloom at the source
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBegin(GL_QUADS);
            for (int ti = 0; ti < 10; ti++) { RhTr *tr = &rhod_tr[ti]; if (tr->t <= 0) continue;
                float pr = 1.0f - (float)tr->t / 5.0f, s0 = pr * tr->d - 1.2f, s1 = s0 + 1.5f; if (s0 < 0.8f) { s1 -= 0.8f - s0; s0 = 0.8f; } if (s1 < s0 + 0.25f) continue;
                float ax = tr->x + tr->dx * s0, az = tr->z + tr->dz * s0, bx = tr->x + tr->dx * s1, bz = tr->z + tr->dz * s1, w = 0.045f;
                glColor(RGB15(31, 30, 18) | BIT(15));
                glVertex3v16(floattov16((ax - rx * w) * SC), floattov16(tr->y * SC), floattov16((az - rz * w) * SC));
                glVertex3v16(floattov16((ax + rx * w) * SC), floattov16(tr->y * SC), floattov16((az + rz * w) * SC));
                glVertex3v16(floattov16((bx + rx * w) * SC), floattov16(tr->y * SC), floattov16((bz + rz * w) * SC));
                glVertex3v16(floattov16((bx - rx * w) * SC), floattov16(tr->y * SC), floattov16((bz - rz * w) * SC));
                if (tr->t >= 4) {
                    float fs = 0.16f; glColor(RGB15(31, 26, 10) | BIT(15));
                    glVertex3v16(floattov16((tr->x - (rx + ux) * fs) * SC), floattov16((tr->y - uy * fs) * SC), floattov16((tr->z - (rz + uz) * fs) * SC));
                    glVertex3v16(floattov16((tr->x + (rx - ux) * fs) * SC), floattov16((tr->y - uy * fs) * SC), floattov16((tr->z + (rz - uz) * fs) * SC));
                    glVertex3v16(floattov16((tr->x + (rx + ux) * fs) * SC), floattov16((tr->y + uy * fs) * SC), floattov16((tr->z + (rz + uz) * fs) * SC));
                    glVertex3v16(floattov16((tr->x - (rx - ux) * fs) * SC), floattov16((tr->y + uy * fs) * SC), floattov16((tr->z - (rz - uz) * fs) * SC));
                }
            }
            glEnd();
        }
        if (state == ST_INTRO) { fr_cap(FR_PLIM - 100u, FR_VLIM - 600u); rhod_intro_fx(rhod_intro_dur - rhod_intro_t, ex, ey, ez, rx, rz, ux, uy, uz); fr_cap(FR_PLIM, FR_VLIM); }
    }
    if (mode == M_RHOD && state == ST_INTRO) {                   // letterbox captions: location/title in the top bar, narration in the bottom bar
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(3)); glBindTexture(0, 0);
        float ie = (float)(rhod_intro_dur - rhod_intro_t); if (ie < 0) ie = 0;
        const RhM *m = rhod_m(rhod_intro_i); char capT[96], capB[128]; rhod_intro_text((int)ie, m, capT, sizeof capT, capB, sizeof capB);
        u16 twh = RGB15(30, 30, 28) | BIT(15), tgold = RGB15(28, 23, 9) | BIT(15);
        { char cl[2][28]; int nl = top_wrap(cl, capT, 27, 2); for (int i = 0; i < nl; i++) top_text_c(128.0f, (nl > 1 ? 2.0f : 3.0f) + i * 11.0f, cl[i], 0.7f, tgold); }
        { char cl[2][28]; int nl = top_wrap(cl, capB, 27, 2); for (int i = 0; i < nl; i++) top_text_c(128.0f, (nl > 1 ? 166.0f : 179.0f) + i * 11.0f, cl[i], 0.7f, twh); }
        glBindTexture(0, 0); glEnable(GL_FOG);
    }
    if (mode == M_RHOD && (state == ST_PLAY || state == ST_TITLE) && rhod_cut_t == 0) {   // subtle dark screen-edge vignette for depth
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(7) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS);
        overlay_qz(-0.1f, 0.080f, 0.1f, 0.1f, RGB15(0, 0, 0) | BIT(15), -0.0998f);
        overlay_qz(-0.1f, -0.1f, 0.1f, -0.080f, RGB15(0, 0, 0) | BIT(15), -0.0998f);
        overlay_qz(-0.1f, -0.1f, -0.078f, 0.1f, RGB15(0, 0, 0) | BIT(15), -0.0998f);
        overlay_qz(0.078f, -0.1f, 0.1f, 0.1f, RGB15(0, 0, 0) | BIT(15), -0.0998f);
        glEnd(); glEnable(GL_FOG);
    }
    if (mode == M_RHOD && state == ST_TITLE) {                          // large title logo over the live 3D backdrop
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glBindTexture(0, 0);
        top_logo();
        glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glEnable(GL_FOG);
    }
    if (mode == M_RHOD && state == ST_PLAY && rhod_cut_t == 0) {   // top-screen cards: field note band, slim objective strip, radio/banner subtitle
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glBindTexture(0, 0);
        if (rhod_tut == 0) top_hint("FIELD NOTE 1/2", "HOLD UP TO WALK, L/R TO TURN");
        else if (rhod_tut == 1) { char tl[44]; sprintf(tl, "%s FIRE, %s AIM, DRAG TO LOOK", rhod_btn_name[rhod_kc[0]], rhod_btn_name[rhod_kc[1]]); top_hint("FIELD NOTE 2/2", tl); }
        { const RhO *to = rhod_o(rhod_obj); if (to && rhod_obj < rhod_nobj) top_objective(to->text); }
        if (rhod_rt > 0) top_subtitle(rhod_who_name[rhod_rwho & 3], rhod_rtext);
        else if (rhod_pause == 0 && rhod_banner > 0 && rhod_banner_s[0]) top_subtitle("WEAPON", rhod_banner_s);
        glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glEnable(GL_FOG);
    }
    if (mode == M_RHOD && state == ST_PLAY && rhod_cut_t == 0 && rhod_hurt_t > 0) {   // red tick at the screen edge toward the shooter
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glBindTexture(0, 0); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(3));
        float ang = atan2f(rhod_hurt_x - px, -(rhod_hurt_z - pz)) - yaw;
        float dxs = sinf(ang), dys = -cosf(ang), cx2 = 128.0f + dxs * 86.0f, cy2 = 96.0f + dys * 64.0f;
        float wx = (cx2 - 128.0f) * TOPPX, wy = (96.0f - cy2) * TOPPX, pxh = -dys * 6.0f * TOPPX, pyh = -dxs * 6.0f * TOPPX, txx = dxs * 16.0f * TOPPX, tyy = -dys * 16.0f * TOPPX, zz = -0.0994f;
        glColor(rhod_hurt_t > 16 ? RGB15(31, 4, 4) | BIT(15) : RGB15(31, 22, 8) | BIT(15));
        glBegin(GL_QUADS);
        glVertex3v16(floattov16(wx - pxh), floattov16(wy - pyh), floattov16(zz));
        glVertex3v16(floattov16(wx + pxh), floattov16(wy + pyh), floattov16(zz));
        glVertex3v16(floattov16(wx + pxh + txx), floattov16(wy + pyh + tyy), floattov16(zz));
        glVertex3v16(floattov16(wx - pxh + txx), floattov16(wy - pyh + tyy), floattov16(zz));
        glEnd(); glBindTexture(0, 0); glEnable(GL_FOG);
    }
    // viewmodel + HUD in camera space
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS);
    if (!tp && mode != M_SAND && nw && !hide && mode != M_RHOD) { float rc = cdw > 0 ? 0.004f : 0; float gx = 0.036f, gy = -0.04f, gz = -0.12f + rc; u16 gc = RGB15(6, 6, 7) | BIT(15); overlay_quad(gx - .004f, gy, gx + .004f, gy + .026f, gc); glColor(shade(gc, 28)); glVertex3v16(floattov16(gx - .004f), floattov16(gy + .026f), floattov16(gz)); glVertex3v16(floattov16(gx + .004f), floattov16(gy + .026f), floattov16(gz)); glVertex3v16(floattov16(gx + .004f), floattov16(gy + .026f), floattov16(gz - .05f)); glVertex3v16(floattov16(gx - .004f), floattov16(gy + .026f), floattov16(gz - .05f)); }
    if (!hide) { u16 cc = hitm ? RGB15(31, 8, 8) | BIT(15) : RGB15(28, 31, 28) | BIT(15); float o = 0.004f - rhod_ads * 0.000015f + rhod_recoil * 0.00028f, l = 0.008f, w = 0.0008f; overlay_quad(-o - l, -w, -o, w, cc); overlay_quad(o, -w, o + l, w, cc); overlay_quad(-w, o, w, o + l, cc); overlay_quad(-w, -o - l, w, -o, cc);
        if (mode == M_RHOD && (hitm > 0 || rhod_killm > 0)) {          // hit confirm: red X ticks; kill confirm: larger gold X with a white core
            float a0 = 0.0085f, a1 = rhod_killm ? 0.0220f : 0.0165f, tw = rhod_killm ? 0.0015f : 0.0011f;
            u16 mc = rhod_killm ? RGB15(31, 24, 6) | BIT(15) : RGB15(31, 9, 9) | BIT(15);
            for (int k = 0; k < 4; k++) overlay_tick(0.0f, 0.0f, 0.785398f + k * 1.570796f, a0, a1, tw, mc, -0.0986f);
            if (rhod_killm > 0) for (int k = 0; k < 4; k++) overlay_tick(0.0f, 0.0f, 0.785398f + k * 1.570796f, a0 + 0.002f, a1 - 0.004f, tw * 0.45f, RGB15(31, 30, 24) | BIT(15), -0.0984f);
        } }
    if (mode != M_SAND && !hide) { float hw = 0.07f * hp / (maxhp ? maxhp : 1); overlay_quad(-0.088f, -0.066f, -0.088f + 0.07f, -0.062f, RGB15(6, 2, 2) | BIT(15)); overlay_quad(-0.088f, -0.066f, -0.088f + hw, -0.062f, RGB15(26, 5, 5) | BIT(15)); if (maxsh) { float sw = 0.07f * sh / maxsh; overlay_quad(-0.088f, -0.060f, -0.088f + sw, -0.057f, RGB15(8, 18, 28) | BIT(15)); } }
    else if (!hide) for (int i = 0; i < hp; i++) overlay_quad(-0.088f + i * 0.011f, -0.066f, -0.080f + i * 0.011f, -0.058f, RGB15(28, 6, 6) | BIT(15));
    glEnd();
    if (mode == M_RHOD && !tp && rhod_cut_t == 0) draw_gun();
    if (hurtf > 0) { int ha = 9 + hurtf; if (ha > 30) ha = 30; glPolyFmt(POLY_ALPHA(ha) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); u16 rv = RGB15(31, 0, 0) | BIT(15);
        if (mode == M_RHOD) { overlay_quad(-0.1f, 0.066f, 0.1f, 0.1f, rv); overlay_quad(-0.1f, -0.1f, 0.1f, -0.066f, rv); overlay_quad(-0.1f, -0.1f, -0.060f, 0.1f, rv); overlay_quad(0.060f, -0.1f, 0.1f, 0.1f, rv); }
        else overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, rv); glEnd(); }
    if (mode == M_RHOD && state == ST_PLAY && hp > 0 && hp * 3 < maxhp * 2 && rhod_cut_t == 0) {   // low health: slow red edge pulse
        glPolyFmt(POLY_ALPHA(5 + (int)((frames >> 4) & 5)) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); u16 rv2 = RGB15(31, 2, 2) | BIT(15);
        overlay_quad(-0.1f, 0.070f, 0.1f, 0.1f, rv2); overlay_quad(-0.1f, -0.1f, 0.1f, -0.070f, rv2); overlay_quad(-0.1f, -0.1f, -0.064f, 0.1f, rv2); overlay_quad(0.064f, -0.1f, 0.1f, 0.1f, rv2); glEnd(); }
    if (mode == M_RHOD && rhod_flash > 0) { glPolyFmt(POLY_ALPHA(rhod_flash) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, RGB15(31, 22, 8) | BIT(15)); glEnd(); }
    if (mode == M_RHOD && state == ST_INTRO) {
        float ie = (float)(rhod_intro_dur - rhod_intro_t), fd = 0.0f;
        { const RhM *mb = rhod_m(rhod_intro_i); char ct[96], cb[128], tl[2][28], bl[2][28]; rhod_intro_text((int)ie, mb, ct, sizeof ct, cb, sizeof cb);
          int nlt = top_wrap(tl, ct, 27, 2), nlb = top_wrap(bl, cb, 27, 2); float hT = (nlt > 1 ? 0.0121f : 0.0066f), hB = (nlb > 1 ? 0.0121f : 0.0066f);
          glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS);
          overlay_qz(-0.1f, 0.0445f - hT, 0.1f, 0.0445f, RGB15(0, 0, 0) | BIT(15), -0.0995f);
          overlay_qz(-0.1f, -0.0445f, 0.1f, -0.0445f + hB, RGB15(0, 0, 0) | BIT(15), -0.0995f); glEnd(); }
        if (ie < 18.0f) fd = 1.0f - ie / 18.0f;
        static const float cutf[4] = { 140.0f, 330.0f, 480.0f, 540.0f };
        for (int k = 0; k < 4; k++) { float dd = fabsf(ie - cutf[k]); if (dd < 5.0f) { float a = 1.0f - dd / 5.0f; if (a > fd) fd = a; } }
        if (ie > (float)rhod_intro_dur - 16.0f) { float a = (ie - ((float)rhod_intro_dur - 16.0f)) / 16.0f; if (a > fd) fd = a; }
        if (fd > 0.02f) { int al = (int)(fd * 31.0f); if (al < 1) al = 1; if (al > 31) al = 31; glPolyFmt(POLY_ALPHA(al) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, RGB15(0, 0, 0) | BIT(15)); glEnd(); }
    }
    rhod_fade_draw();
    fr_end();
    glFlush(0);
}

int main(int argc, char **argv)
{
    defaultExceptionHandler(); powerOn(POWER_ALL_2D | POWER_3D_CORE); lcdMainOnTop(); videoSetMode(MODE_0_3D); videoSetModeSub(MODE_5_2D); vramSetBankA(VRAM_A_TEXTURE); vramSetBankB(VRAM_B_TEXTURE); vramSetBankD(VRAM_D_TEXTURE); vramSetBankF(VRAM_F_TEX_PALETTE); vramSetBankG(VRAM_G_TEX_PALETTE); vramSetBankC(VRAM_C_SUB_BG);   // 3 texture banks (A, B, D) and 2 palette banks (F, G): the art card + world tiles + sprites + faces need more than 256 KB
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); botv = bgGetGfxPtr(bg); glInit(); for (int i = 0; i < 8; i++) glSetOutlineColor(i, RGB15(3, 2, 5)); glEnable(GL_ANTIALIAS); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(70, 256.0f / 192.0f, 0.01f, 12.0f);
    load_world();
    { const u8 *aS = aset_tex(nr_gamedata, ASET_SKY), *aL = aset_tex(nr_gamedata, ASET_LAND), *aW = aset_tex(nr_gamedata, ASET_WALL);   // shared asset library
      if ((aS || aL || aW) && mode != M_RHOD) { glEnable(GL_TEXTURE_2D); if (aS) tSky = up_tex(aS, 128, 64); if (aL) tLand = up_tex(aL, 64, 64); if (aW) tWall = up_tex(aW, 64, 64); glBindTexture(0, 0); useTex = 1; } }
    // NOTAREAL splash: 150 frames on the other game types; the campaign starts its title after about 1.25 s and A/START/touch skips
    dmaCopy(splash_bin, botv, 256 * 192 * 2);
    { int sf = mode == M_RHOD ? 75 : 150; for (int i = 0; i < sf; i++) { swiWaitForVBlank(); snd_input(); if (mode == M_RHOD && i > 3) { scanKeys(); if (keysDown() & (KEY_A | KEY_START | KEY_TOUCH)) break; } } }
    inv_path(argc, argv); saveOk = savePath[0] && fatInitDefault();     // <rom>.sav next to the ROM (BlocksDS save_data pattern)
    { int k = 0; for (; k < 250 && savePath[k]; k++) remapPath[k] = savePath[k]; remapPath[k] = 0; char *d = strrchr(remapPath, '.'); if (d) strcpy(d, ".remap"); rhod_bind_load(); }
    { int k = 0; for (; k < 250 && savePath[k]; k++) profPath[k] = savePath[k]; profPath[k] = 0; char *d = strrchr(profPath, '.'); if (d) strcpy(d, ".prof"); rhod_prof_load(); }
    if (!tLand && mode != M_RHOD) { glEnable(GL_TEXTURE_2D); tLand = up_tex(default_land(groundc), 64, 64); glBindTexture(0, 0); useTex = 1; }   // no ASET land: built-in tiled floor
    if (mode == M_RHOD) {                                      // C Squadron: upload the pre-rendered art tiles, weapon viewmodels and generated look textures once
        glEnable(GL_TEXTURE_2D);
        for (int i = 0; i < rTexN && i < 8; i++) { const u8 *pt = seq_blob(rTexP, i); if (pt) rTexT[i] = up_pt(pt, 128, 128, 0); }
        for (int i = 0; i < rSprN && i < 16; i++) { const u8 *pt = seq_blob(rSprP, i); if (pt) rSprT[i] = up_pt(pt, i < 4 ? 64 : 128, i < 4 ? 128 : 128, 1); }
        glBindTexture(0, 0); setup_look_tex(); build_soldiers(); build_soldier_dl(); build_models(); build_topfont(); tArt = 0; rhod_art_loaded = -1;
    }
    if (mode == M_RHOD) rhod_title_load(); else new_game(); snd_master(70);   // the studio splash goes straight to the title screen
    TIMER_DATA(0) = 0; TIMER_CR(0) = TIMER_ENABLE | ClockDivider_64;   // 523657 Hz frame timer for the FPS readout
    u16 tprev = TIMER_DATA(0); int perf_sum = 0, perf_n = 0;
    for (;;)
    {
        { u16 tn = TIMER_DATA(0); perf_sum += (u16)(tn - tprev); tprev = tn; if (++perf_n >= 16) { perf_fps = perf_sum > 0 ? 523657 * 16 / perf_sum : 0; perf_sum = 0; perf_n = 0; } }
        snd_input(); frames++; sfx_tick();
        if (mode == M_RHOD) {
            if (rhod_fade > 0 && --rhod_fade == 0 && rhod_fade_to >= 0) { int idx = rhod_fade_to; rhod_fade_to = -1; rhod_begin_load(idx); rhod_fadein = 14; }   // deploy fade-out finished: open the briefing card
            if (rhod_fadein > 0) rhod_fadein--;
            if (state == ST_WIN || state == ST_DEAD) rhod_end_t++; else rhod_end_t = 0;
            rhod_audio_step();
            if (state == ST_TITLE) rhod_title_step();
            else if (state == ST_COMIC) rhod_comic_step();
            else if (state == ST_ARCH) rhod_arch_step();
            else if (state == ST_LOAD) rhod_load_step();
            else if (state == ST_INTRO) rhod_intro_step();
            else if (state != ST_PLAY) rhod_debrief_step();
            else {
                if (rhod_kdown & KEY_START) { rhod_pause = !rhod_pause; rhod_pause_sel = 0; rhod_remap = 0; sfx_blip(rhod_pause ? 800 : 900, 0); }
                else if (rhod_pause) rhod_pause_step();
                else { step_player(); if (!state && !inv.open) { if (mode == M_RHOD) veh_step(); if (!(mode == M_RHOD && rhod_cut_t > 0)) { step_enemies(); if (mode == M_RHOD) rhod_squad_step(); } rhod_update(); if (mode == M_RHOD && state == ST_PLAY) { rhod_crouch_amt += ((rhod_crouch ? 1.0f : 0.0f) - rhod_crouch_amt) * 0.18f; if (rhod_cp_t > 0) rhod_cp_t--; if (rhod_obj != rcp.obj) { rhod_cp_save(); rhod_cp_t = 80; } } } }
            }
            { static int hud_state = -1, hud_sl, hud_ovk = 0; int per = state == ST_PLAY ? 12 : (state == ST_TITLE || state == ST_WIN) ? 4 : 20;
              int ovk = 0;
              if (state == ST_PLAY) {
                  if (rhod_pause) ovk = 1 + rhod_pause_sel * 8 + rhod_remap * 1000 + rhod_remap_sel * 64 + rhod_turns * 16 + ((frames >> 3) & 1) * 4000;
                  else if (rhod_qte_t > 0) ovk = 2 + ((frames >> 2) & 7) * 16 + rhod_qte_stage * 128 + (rhod_qte_t / 8) * 1000;
              }
              if (state == ST_PLAY && !ovk) { int sl = hud_sl; hud_slice = sl; hud_sl = (hud_sl + 1) % 7; rhod_hud(); hud_slice = -1; hud_state = state; hud_ovk = 0; hud_fl_pend = sl; }
              else if (state != ST_PLAY ? ((frames % per) == 0 || state != hud_state || rhod_kdown) : (ovk != hud_ovk || state != hud_state)) { rhod_hud(); hud_state = state; hud_ovk = ovk; hud_dirty = 1; hud_fl_pend = -1; } }   // play HUD is drawn in 7 small slices, one per frame; overlays/menus redraw whole only when they change
        } else { step_player(); if (!state && !inv.open) step_enemies(); hud_bottom(); }
        render();
        scanKeys(); { u32 hh = keysHeld(); rhod_kdown = hh & ~rhod_kprev; rhod_kprev = hh; perf_show = (hh & KEY_SELECT) != 0; } swiWaitForVBlank(); if (mode != M_RHOD || hud_dirty) { dmaCopy(botb, botv, sizeof botb); hud_dirty = 0; } else if (hud_fl_pend >= 0) { hud_flush_slice(hud_fl_pend); hud_fl_pend = -1; }   // bottom screen: whole copy on menus, one small band copy per play HUD slice
    }
}
