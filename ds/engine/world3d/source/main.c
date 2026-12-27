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
// Capability stamp: the kit's tools and the bag test read this out of the ROM. A ROM without NRCAPS1
// predates the inventory, which is how a stale build is told apart from a broken one. Bump the bits
// when a feature lands. 0x01 bag, 0x02 save file, 0x04 stylus select, 0x08 save record v2.
__attribute__((used)) static const unsigned char NR_CAPS[9] = { 'N', 'R', 'C', 'A', 'P', 'S', '1', 0x0F, 2 };
void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_stop(int ch);
void snd_master(int vol);
void snd_input(void);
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

// ---------------------------------------------------------------- world
#define SC (1.0f / 16.0f)
#define MAXB 300
#define MAXE 64
static const Hd *H; static const Bx *B; static const Ent *E0; static const Wp *W; static const Et *ET; static int nb, ne0, nw, nety;
typedef struct { v16 X[2], Y[2], Z[2]; u16 c[6]; float x0, y0, z0, x1, y1, z1, h0, h1; u8 ramp, axis, tall; } Cb;
static Cb cb[MAXB];
typedef struct { float x, y, z, yaw, anim, hurt; int type, hp, sh, st, cd, burst, losc, los, alive; } En;
static En en[MAXE]; static int nen;
typedef struct { float x, y, z; int type, taken; } Pk;
static Pk pk[MAXE]; static int npk;
static u16 shade(u16 c, int f) { int r = (c & 31) * f >> 5, g = ((c >> 5) & 31) * f >> 5, b = ((c >> 10) & 31) * f >> 5; return RGB15(r, g, b) | BIT(15); }
static const int LV[6] = { 32, 27, 22, 29, 24, 14 };
static void make_box(Cb *o, const Bx *b)
{
    o->x0 = b->x0 / 8.0f; o->y0 = b->y0 / 8.0f; o->z0 = b->z0 / 8.0f; o->x1 = b->x1 / 8.0f; o->y1 = b->y1 / 8.0f; o->z1 = b->z1 / 8.0f;
    o->ramp = b->kind == 2; o->tall = (b->kind != 2) && (o->y1 - o->y0) >= 4.0f; o->axis = b->axis; o->h0 = b->h0 / 8.0f; o->h1 = b->h1 / 8.0f;
    o->X[0] = floattov16(o->x0 * SC); o->X[1] = floattov16(o->x1 * SC); o->Y[0] = floattov16(o->y0 * SC); o->Y[1] = floattov16(o->y1 * SC); o->Z[0] = floattov16(o->z0 * SC); o->Z[1] = floattov16(o->z1 * SC);
    u16 c = b->col, t = b->top ? b->top : b->col; for (int f = 0; f < 6; f++) o->c[f] = shade(f == 0 ? t : c, LV[f]);
}
static const u8 FC[6][4][3] = { { { 0, 1, 0 }, { 0, 1, 1 }, { 1, 1, 1 }, { 1, 1, 0 } }, { { 0, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 1, 1 } }, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 } },
    { { 1, 0, 1 }, { 1, 0, 0 }, { 1, 1, 0 }, { 1, 1, 1 } }, { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 0, 1, 0 } }, { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 } } };
// ---- shared asset library (ASET): skyline ring, tiled ground, building facades. Textures are uploaded once; no ASET = the flat-colour look.
static int tSky, tLand, tWall, useTex;
static int up_tex(const u8 *b, int w, int h)
{
    int id; glGenTextures(1, &id); glBindTexture(0, id); int bpp = b[2], n = bpp == 8 ? 256 : 16;
    glTexImage2D(0, 0, bpp == 8 ? GL_RGB256 : GL_RGB16, w, h, 0, TEXGEN_TEXCOORD | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T, b + 4 + n * 2);
    glColorTableEXT(0, 0, n, 0, 0, (const u16 *)(b + 4)); return id;
}
static void draw_cb(const Cb *o, int faces)
{
    for (int f = 0; f < 6; f++) { if (o->tall && tWall && f >= 1 && f <= 4) continue; if (f == 5 && !(faces & 1)) continue; glColor(o->c[f]); for (int k = 0; k < 4; k++) glVertex3v16(o->X[FC[f][k][0]], o->Y[FC[f][k][1]], o->Z[FC[f][k][2]]); }
}
// a rotated box in world metres (people, pickups): 5 faces, colour shaded per face
static void qbox(float cx, float y0, float cz, float hx, float h, float hz, float yaw, u16 col)
{
    float s = sinf(yaw), c = cosf(yaw); v16 xs[8], ys[8], zs[8];
    for (int i = 0; i < 8; i++) { float lx = (i & 1 ? hx : -hx), lz = (i & 2 ? hz : -hz), ly = i & 4 ? h : 0; xs[i] = floattov16((cx + lx * c + lz * s) * SC); zs[i] = floattov16((cz - lx * s + lz * c) * SC); ys[i] = floattov16((y0 + ly) * SC); }
    static const u8 Q[6][4] = { { 4, 6, 7, 5 }, { 2, 3, 7, 6 }, { 1, 0, 4, 5 }, { 3, 1, 5, 7 }, { 0, 2, 6, 4 }, { 0, 1, 3, 2 } };
    for (int f = 0; f < 6; f++) { glColor(shade(col, LV[f])); for (int k = 0; k < 4; k++) glVertex3v16(xs[Q[f][k]], ys[Q[f][k]], zs[Q[f][k]]); }
}
static void person(float x, float y, float z, float yaw, float sc, u16 body, u16 skin, float anim, float armup)
{
    float sw = sinf(anim) * 0.5f; float c = cosf(yaw), s = sinf(yaw);
    qbox(x + c * 0.13f * sc + 0, y, z - s * 0.13f * sc, 0.09f * sc, 0.78f * sc, 0.1f * sc, yaw + sw * 0.4f, shade(body, 20));
    qbox(x - c * 0.13f * sc, y, z + s * 0.13f * sc, 0.09f * sc, 0.78f * sc, 0.1f * sc, yaw - sw * 0.4f, shade(body, 20));
    qbox(x, y + 0.78f * sc, z, 0.24f * sc, 0.62f * sc, 0.13f * sc, yaw, body);
    qbox(x, y + 1.42f * sc, z, 0.13f * sc, 0.26f * sc, 0.13f * sc, yaw, skin);
    qbox(x + c * 0.34f * sc, y + 0.82f * sc + armup * 0.35f * sc, z - s * 0.34f * sc, 0.06f * sc, 0.5f * sc, 0.07f * sc, yaw, shade(body, 28));
    qbox(x - c * 0.34f * sc, y + 0.82f * sc + armup * 0.2f * sc, z + s * 0.34f * sc, 0.06f * sc, 0.5f * sc, 0.07f * sc, yaw, shade(body, 28));
}

// ---------------------------------------------------------------- state
enum { M_SAND, M_WAR, M_WASTE, M_RHOD };
enum { ST_PLAY = 0, ST_WIN = 1, ST_DEAD = 2, ST_TITLE = 3 };
static int mode, goal, score, frames, state, stars, kills, killsNeeded, tleft, msgt, hitm, flashd, tp, runi;
// ---- Battle for Rhodesia: C Squadron campaign state
static const RhM *RM; static const Wp *W0; static const Et *ET0;
static int rhod_n, rhod_cur, rhod_obj, rhod_nobj, rhod_hold, rhod_unlocked = 1, rhod_sel, rhod_strikes, rhod_kills, rhod_done[10], rhod_tag[MAXE], rhod_enemyPct = 100, rhod_hp0 = 100, rhod_time, rhod_shots, rhod_hits, rhod_stealth, rhod_w0, rhod_w1, rhod_flash, rhod_air_t, rhod_bonus;
static float rhod_airx, rhod_airz, rhod_boom_t, rhod_bx, rhod_bz, rhod_br;
static void rhod_call_strike(void); static void rhod_next(void); static void rhod_start(int i); static void rhod_title_load(void); static void rhod_title_step(void); static void rhod_debrief_step(void); static void rhod_update(void); static void rhod_hud(void);
static float spd, jt; static int plat, jchain, lj, hitwall;   // 3D platformer movement (header res bit 1): momentum, jump chain, long jump
static float px, py, pz, vy, yaw, pit, bob; static int onground, hp, sh, maxhp, maxsh, wsel, cdw, reload, hurtf, rundown;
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
static void sfx_shot(int big) { snd_noise_ch(14, big ? 5000 : 9000, 100, 64); }
static void sfx_blip(int hz, int ch) { snd_psg_ch(12 + (ch & 1), 4, hz, 90, 64); }

static float ramp_h(const Cb *c, float x, float z)
{
    float t = c->axis == 2 ? (z - c->z0) / (c->z1 - c->z0) : (x - c->x0) / (c->x1 - c->x0); if (t < 0) t = 0; if (t > 1) t = 1; return c->y0 + c->h0 + (c->h1 - c->h0) * t;
}
// highest walkable surface under (x,z) that is not above 'ref + step'
static float floor_at(float x, float z, float ref, float r)
{
    float f = 0;
    for (int i = 0; i < nb; i++)
    {   const Cb *c = &cb[i]; if (x < c->x0 - r * 0.3f || x > c->x1 + r * 0.3f || z < c->z0 - r * 0.3f || z > c->z1 + r * 0.3f) continue;
        float top = c->ramp ? ramp_h(c, x, z) : c->y1; if (top <= ref + 0.62f && top > f) f = top;
    }
    return f;
}
static int blocked(float x, float z, float y, float h, float r)
{
    for (int i = 0; i < nb; i++)
    {   const Cb *c = &cb[i]; if (c->ramp) continue; if (x < c->x0 - r || x > c->x1 + r || z < c->z0 - r || z > c->z1 + r) continue;
        if (c->y1 > y + 0.6f && c->y0 < y + h) return 1;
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
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0, l = sqrtf(dx * dx + dy * dy + dz * dz); if (l < 0.1f) return 1;
    for (int i = 0; i < nb; i++) { float t = 1; if (seg_hits_box(&cb[i], x0, y0, z0, dx, dy, dz, &t) && t < 0.98f && cb[i].y1 > y0 - 0.5f) return 0; }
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
    if (kind == INV_USE_HEAL) { say("HEALTH"); sfx_blip(1100, 1); }
    else if (kind == INV_USE_AMMO) { if (nw > wsel) res[wsel] = ammo; say("AMMO"); sfx_blip(1200, 1); }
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
    W0 = W; ET0 = ET; RM = 0; rhod_n = 0; rhod_unlocked = 1; memset(rhod_done, 0, sizeof rhod_done); rhod_enemyPct = 100; rhod_hp0 = H->hp ? H->hp : 100;
    if (h->used && h->count < 32 && H->mode == 6) for (unsigned i = 0; i < h->count; i++) if (!memcmp(h->sec[i].id, "RHOD", 4)) { const u8 *rp = nr_gamedata + h->sec[i].off; unsigned rs = h->sec[i].size; if (rs >= 8 && rp[0] == 1 && rp[1] > 0) { RM = (const RhM *)(rp + 8); rhod_n = rp[1] > 10 ? 10 : rp[1]; rhod_enemyPct = rp[2] ? rp[2] : 100; } }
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
#define C_BLK RGB15(1, 1, 3) | BIT(15)
static void px2(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) fbp[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px2(i, j, c); }
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { px2(x + i + 1, y + j + 1, 0x8000); px2(x + i, y + j, c); } } }
static void bar(int x, int y, int w, int v, int mx, u16 c) { rect(x, y, w, 6, RGB15(4, 4, 6) | BIT(15)); if (mx > 0) rect(x, y, w * (v < 0 ? 0 : v > mx ? mx : v) / mx, 6, c); }
static void hud_bottom(void)
{
    fbp = botb; rect(0, 0, 256, 192, RGB15(2, 2, 5) | BIT(15)); char b[48]; u16 gold = RGB15(26, 22, 8) | BIT(15), wh = RGB15(28, 28, 28) | BIT(15), gr = RGB15(14, 14, 16) | BIT(15);
    text(6, 4, H->title, gold);
    const char *obj = mode == M_SAND ? "STARS" : mode == M_WAR ? "HOSTILES" : "RAIDERS"; int have = mode == M_SAND ? stars : kills, need = mode == M_SAND ? goal : killsNeeded;
    sprintf(b, "%s %d/%d", obj, have, need); text(6, 18, b, wh); sprintf(b, "SCORE %d", score); text(6, 30, b, gr);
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
    if (state) return; hurtf = 12;
    if (mode == M_SAND) { hp--; if (hp <= 0) state = 2; say("OUCH"); return; }
    if (sh > 0) { sh -= d; if (sh < 0) { hp += sh; sh = 0; } } else hp -= d; if (hp <= 0) { hp = 0; state = 2; say("YOU DIED"); }
}
static void hurt_enemy(int i, int dmg)
{
    En *n = &en[i]; if (!n->alive) return;
    if (n->sh > 0) { n->sh -= dmg; if (n->sh < 0) { n->hp += n->sh; n->sh = 0; } } else n->hp -= dmg;
    n->hurt = 8; n->st = 2; hitm = 8;
    if (n->hp <= 0) { n->alive = 0; kills++; score += ET[n->type].score; say("TARGET DOWN"); if (mode == M_RHOD) rhod_kills++;
        if (ruleStep) { honorA += ruleStep; if (honorA > 100) honorA = 100; if (honorA < -100) honorA = -100; }
        if (frand() * 100.0f < (float)ruleLoot && npk < MAXE) { Pk *k = &pk[npk++]; k->x = n->x; k->y = n->y + .3f; k->z = n->z; k->type = frand() < .5f ? 5 : 6; k->taken = 0; } }
}
static void fire(void)
{
    if (!nw || state) return; const Wp *w = &W[wsel]; if (cdw > 0 || reload > 0) return; if (mag[wsel] <= 0) { if (res[wsel] > 0) reload = w->reload; return; }
    mag[wsel]--; cdw = w->rate; sfx_shot(w->pellets > 1);
    if (mode == M_RHOD) { rhod_shots++; float ar = wsel == 3 ? 6.0f : 24.0f; for (int i = 0; i < nen; i++) { En *n = &en[i]; if (!n->alive || n->st) continue; float ddx = n->x - px, ddz = n->z - pz; if (ddx * ddx + ddz * ddz < ar * ar) { n->st = 2; if (n->cd < 20) n->cd = 20; } } } float fx = sinf(yaw) * cosf(pit), fy = sinf(pit), fz = -cosf(yaw) * cosf(pit), ex = px, ey = py + EYE, ez = pz;
    for (int p = 0; p < w->pellets; p++)
    {   float ax = fx, ay = fy, az = fz;   // aim assist (D-pad aiming is coarse): pull the shot toward an enemy that is nearly on the crosshair
        if (w->pellets == 1) { float bestc = 0.992f; for (int i = 0; i < nen; i++) { if (!en[i].alive) continue; float rx = en[i].x - ex, ry = en[i].y + 1.1f - ey, rz = en[i].z - ez, l2 = sqrtf(rx * rx + ry * ry + rz * rz); if (l2 < 1 || l2 > 70) continue; float cs2 = (rx * fx + ry * fy + rz * fz) / l2; if (cs2 > bestc && has_los(ex, ey, ez, en[i].x, en[i].y + 1.1f, en[i].z)) { bestc = cs2; ax = rx / l2; ay = ry / l2; az = rz / l2; } } }
        float sp = w->spread / 1000.0f * 3.0f, dx = ax + (frand() - .5f) * sp, dy = ay + (frand() - .5f) * sp, dz = az + (frand() - .5f) * sp, l = sqrtf(dx * dx + dy * dy + dz * dz); dx /= l; dy /= l; dz /= l;
        float wt = world_ray(ex, ey, ez, dx, dy, dz, 90), bt = wt; int hit = -1;
        for (int i = 0; i < nen; i++) { if (!en[i].alive) continue; float rx = en[i].x - ex, ry = en[i].y + 1.0f - ey, rz = en[i].z - ez, t = rx * dx + ry * dy + rz * dz; if (t < 0 || t > bt) continue; float qx = ex + dx * t - en[i].x, qy = ey + dy * t - (en[i].y + 1.0f), qz = ez + dz * t - en[i].z; float r = 0.6f * ET[en[i].type].scale / 100.0f; if (qx * qx + qz * qz + qy * qy * 0.5f < r * r) { bt = t; hit = i; } }
        if (hit >= 0) { hurt_enemy(hit, w->dmg); if (mode == M_RHOD) rhod_hits++; sfx_blip(1800, 0); }
    }
}
static void step_player(void)
{
    scanKeys(); u32 kh = keysHeld(), kd = keysDown(); touchPosition t; touchRead(&t); static int lx = -1, ly = -1;
    if (savewarn > 0) savewarn--;
    if (kd & KEY_START) { if (inv.open) { inv_close(&inv); inv_persist(); } else inv_open(&inv); return; }
    if (inv.open) {
        if (kd & KEY_DOWN) inv_move(&inv, 1); if (kd & KEY_UP) inv_move(&inv, -1);
        if (kd & KEY_A) inv_use_current();
        if (kh & KEY_TOUCH) { int row = (t.py - 52) / 9; if (t.py >= 50 && t.py < 130 && row >= 0 && row < INV_SLOTS) inv_select(&inv, row); }
        if (kd & KEY_B) { inv_close(&inv); inv_persist(); }
        return;
    }
    int airTap = mode == M_RHOD && state == ST_PLAY && rhod_strikes > 0 && t.px >= 144 && t.px <= 254 && t.py >= 104 && t.py <= 138;
    if (kh & KEY_TOUCH) { if (airTap) { if (kd & KEY_TOUCH) rhod_call_strike(); lx = ly = -1; } else { if (lx >= 0) { yaw += (t.px - lx) * 0.012f; pit -= (t.py - ly) * 0.010f; } lx = t.px; ly = t.py; } } else lx = ly = -1;
    if (kh & KEY_LEFT) yaw -= 0.045f; if (kh & KEY_RIGHT) yaw += 0.045f; if (kh & KEY_L) yaw -= 0.03f; if (kh & KEY_R) yaw += 0.03f;
    if (kh & KEY_X && mode != M_SAND) { if (reload == 0 && mag[wsel] < W[wsel].mag && res[wsel] > 0) reload = W[wsel].reload; }
    if (kd & KEY_Y) tp ^= 1; if (kd & KEY_SELECT && nw > 1) { if (mode == M_RHOD) wsel = (wsel == rhod_w0 && rhod_w1 != rhod_w0) ? rhod_w1 : rhod_w0; else wsel = (wsel + 1) % (nw > 4 ? 4 : nw); cdw = 10; reload = 0; }
    if (pit > 1.2f) pit = 1.2f; if (pit < -1.2f) pit = -1.2f;
    if (state) { if (kd & KEY_A) new_game(); return; }
    float f = 0, r = 0; if (kh & KEY_UP) f += 1; if (kh & KEY_DOWN) f -= 1; (void)r;
    float sp = RUN * (mode == M_SAND ? 1.0f : 0.8f), dt = 1.0f / 60.0f; float mx = sinf(yaw) * f * sp * dt, mz = -cosf(yaw) * f * sp * dt;
    if (kh & KEY_UP && kh & KEY_DOWN) mx = mz = 0;
    if (plat) {   // Mario-64 style: speed builds up and bleeds off, less control in the air, back-pedalling is slow
        float target = f > 0 ? sp : f < 0 ? -sp * 0.5f : 0, acc = (f ? sp * 0.06f : sp * 0.10f) * (onground ? 1.0f : 0.35f);
        if (!onground && lj) acc = 0;
        float dv = target - spd; spd += dv > acc ? acc : dv < -acc ? -acc : dv;
        mx = sinf(yaw) * spd * dt; mz = -cosf(yaw) * spd * dt;
    }
    float ny = py; hitwall = 0; if (!blocked(px + mx, pz, ny, 1.7f, RAD)) px += mx; else hitwall = 1; if (!blocked(px, pz + mz, ny, 1.7f, RAD)) pz += mz; else hitwall = 1;
    float half = H->half / 8.0f; if (half > 8) { if (px > half - 1) px = half - 1; if (px < -half + 1) px = -half + 1; if (pz > half - 1) pz = half - 1; if (pz < -half + 1) pz = -half + 1; }
    float fl = floor_at(px, pz, py, RAD); if (!onground || vy > 0) { /* airborne */ } else { if (fl > py) py = fl; }
    if (plat && onground) jt += 1;
    if ((kd & KEY_A) && onground) {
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
    if (f && onground) bob += 0.2f;
    if (cdw > 0) cdw--; if (reload > 0 && --reload == 0) { int n = W[wsel].mag - mag[wsel]; if (n > res[wsel]) n = res[wsel]; mag[wsel] += n; res[wsel] -= n; sfx_blip(500, 0); }
    if (mode != M_SAND) { if (W && nw && ((kh & KEY_B) && (W[wsel].autof || (kd & KEY_B)))) fire(); if (nw && !(W[wsel].autof) && (kh & KEY_B) == 0) { } }
    else if (kd & KEY_B) { /* sandbox: ground pound feel */ if (!onground) vy = plat ? -24 : -14; }
    for (int i = 0; i < npk; i++) { Pk *k = &pk[i]; if (k->taken) continue; float dx = k->x - px, dz = k->z - pz, dy = k->y - (py + 0.9f); if (dx * dx + dz * dz + dy * dy < 1.6f * 1.6f)
        { k->taken = 1; if (k->type == 4) { stars++; score += 500; say("STAR!"); sfx_blip(1500, 0); } else if (k->type == 5) { hp += 25; if (hp > maxhp) hp = maxhp; say("HEALTH"); sfx_blip(1100, 1); } else if (k->type == 6) { for (int q = 0; q < nw; q++) res[q] += W[q].mag; say("AMMO"); sfx_blip(1200, 1); } else if (k->type == 7) { score += 100; if (frand() < .5f) hp = hp + 10 > maxhp ? maxhp : hp + 10; say("LOOT"); sfx_blip(1300, 0); } } }
    if (mode != M_RHOD && (mode == M_SAND ? stars >= goal : killsNeeded > 0 ? kills >= killsNeeded && (!(H->ex || H->ez) || ((px - H->ex / 8.0f) * (px - H->ex / 8.0f) + (pz - H->ez / 8.0f) * (pz - H->ez / 8.0f) < 25)) : 0)) { state = 1; say("COMPLETE"); sfx_blip(2000, 0); }
    if (H->time && state == 0 && --tleft <= 0) { state = 2; say("TIME UP"); }
    if (hurtf > 0) hurtf--; if (hitm > 0) hitm--; if (msgt > 0) msgt--;
}
static void step_enemies(void)
{
    for (int i = 0; i < nen; i++)
    {   En *n = &en[i]; if (!n->alive) continue; const Et *t = &ET[n->type]; float dx = px - n->x, dz = pz - n->z, d = sqrtf(dx * dx + dz * dz); float wy = atan2f(dx, -dz); if (n->hurt > 0) n->hurt--;
        if (((frames + i * 3) & 7) == 0 && d < 60) n->los = has_los(n->x, n->y + 1.5f, n->z, px, py + 1.4f, pz);
        if (d > 60) { n->los = 0; }
        if (n->st == 0 && n->los) { float det = 32.0f; if (mode == M_RHOD) det = rhod_stealth ? 13.0f : 21.0f; if (d < det) n->st = 1; }
        if (n->st == 0) { n->anim += 0.02f; continue; }
        if (n->st == 2 && d > 70) n->st = 1;
        float want = t->range > 3 ? t->range * 0.6f : 1.2f; n->yaw += (wy - n->yaw) * 0.18f; if (n->yaw - wy > 3.14f) n->yaw -= 6.28f; if (n->yaw - wy < -3.14f) n->yaw += 6.28f;
        float sp = t->spd / 10.0f / 60.0f; int mv = 0;
        if (d > want || !n->los) { float mx = sinf(n->yaw) * sp, mz = -cosf(n->yaw) * sp; if (!blocked(n->x + mx, n->z, n->y, 1.7f, 0.45f)) { n->x += mx; mv = 1; } else if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; } if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; }
            if (!mv) { float s2 = sinf(n->yaw + 1.5f) * sp, c2 = -cosf(n->yaw + 1.5f) * sp; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; } } }
        else if (t->range > 3) { float s2 = sinf(n->yaw + 1.57f) * sp * 0.6f, c2 = -cosf(n->yaw + 1.57f) * sp * 0.6f; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; mv = 1; } }
        n->y = floor_at(n->x, n->z, n->y + 1, 0.4f); if (mv) n->anim += 0.25f;
        if (n->cd > 0) n->cd--; if (n->burst > 0 && (frames & 3) == 0 && n->los) { n->burst--; sfx_shot(0); { float ch = 0.52f - d * 0.016f - t->acc * 0.012f; if (ch < 0.06f) ch = 0.06f; if (frand() < ch) damage_player(t->dmg); } }
        else if (n->cd == 0 && n->los && d < (t->range > 3 ? t->range : 1.8f) + 8) { if (t->range > 3) { n->burst = t->burst; n->cd = t->cd; } else if (d < 1.8f) { damage_player(t->dmg); n->cd = t->cd; } }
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
    for (int k = 0; k < i; k++) { const RhM *m = (const RhM *)p; p += sizeof(RhM) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent) + (unsigned)m->nobj * sizeof(RhO); }
    return (const RhM *)p;
}
static const RhO *rhod_o(int i)
{
    const RhM *m = rhod_m(rhod_cur); if (!m || i < 0 || i >= rhod_nobj) return 0;
    return (const RhO *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent)) + i;
}
static void rhod_mission(int i)
{
    const RhM *m = rhod_m(i); if (!m) return; const Bx *bx = (const Bx *)(m + 1);
    memset(&chd, 0, sizeof chd); chd.mode = 1; chd.nbox = m->nbox > MAXB ? MAXB : m->nbox; chd.nweap = nw; chd.nety = nety;
    chd.sx = m->sx; chd.sz = m->sz; chd.yaw = m->syaw; chd.half = 62 * 8; chd.sky0 = m->sky; chd.sky1 = m->sky; chd.ground = m->ground;
    chd.ex = m->ex; chd.ez = m->ez; chd.hp = rhod_hp0; chd.run = 64; chd.jump = 90; chd.grav = 240;
    { int k = 0; for (; k < 15 && m->code[k]; k++) chd.title[k] = m->code[k]; chd.title[k] = 0; }
    H = &chd; B = cbox; nb = chd.nbox; for (int k = 0; k < nb; k++) { cbox[k] = bx[k]; make_box(&cb[k], &cbox[k]); }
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
static void rhod_call_strike(void)
{
    if (mode != M_RHOD || state != ST_PLAY || rhod_strikes <= 0 || rhod_air_t > 0) return;
    const RhO *o = rhod_o(rhod_obj); float tx = px + sinf(yaw) * 10.0f, tz = pz - cosf(yaw) * 10.0f;
    if (o) { tx = o->x / 8.0f; tz = o->z / 8.0f; }
    rhod_airx = tx; rhod_airz = tz; rhod_air_t = 75; rhod_strikes--; say("AIR STRIKE CALLED"); sfx_blip(1500, 1);
}
static void rhod_start(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_cur = i; rhod_obj = 0; rhod_hold = 0; rhod_time = 0; rhod_shots = rhod_hits = rhod_kills = 0; rhod_bonus = 0;
    rhod_strikes = m->airstrikes; rhod_stealth = (m->flags & 1) != 0; rhod_air_t = 0; rhod_flash = 0; rhod_boom_t = 0;
    rhod_mission(i);
    px = m->sx / 8.0f; pz = m->sz / 8.0f; yaw = m->syaw * 0.0174533f; pit = 0; py = floor_at(px, pz, 50, 0.4f); vy = 0; onground = 1; bob = 0; tp = 0; spd = 0; jt = lj = jchain = 0;
    maxhp = H->hp; hp = maxhp; sh = 0; maxsh = 0; hurtf = msgt = hitm = cdw = reload = 0;
    rhod_nobj = m->nobj > 12 ? 12 : m->nobj;
    rhod_w0 = m->wp0 < nw ? m->wp0 : 0; rhod_w1 = m->wp1 < nw ? m->wp1 : rhod_w0; wsel = rhod_w0;
    for (int w = 0; w < 4; w++) { mag[w] = w < nw ? W[w].mag : 0; res[w] = w < nw ? W[w].reserve : 0; }
    nen = npk = kills = score = 0; memset(rhod_tag, 0, sizeof rhod_tag);
    const Ent *es = (const Ent *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx)); int ne = m->nent > MAXE ? MAXE : m->nent;
    for (int k = 0; k < ne; k++) {
        const Ent *e = &es[k];
        if (e->type <= 3 && nen < MAXE) {
            En *n = &en[nen]; memset(n, 0, sizeof *n);
            n->x = e->x / 8.0f; n->z = e->z / 8.0f; n->y = floor_at(n->x, n->z, e->y / 8.0f + 1, 0.4f);
            n->type = e->type < nety ? e->type : 0; n->hp = ET[n->type].hp * rhod_enemyPct / 100; if (n->hp < 1) n->hp = 1; n->alive = 1; n->yaw = frand() * 6.28f; n->cd = 30 + rnd() % 60; n->st = (e->flags & 1) ? 1 : 0;
            rhod_tag[nen] = 0;
            for (int oi = 0; oi < rhod_nobj; oi++) { const RhO *o = rhod_o(oi); if (o->kind == 3) { float ox = o->x / 8.0f - n->x, oz = o->z / 8.0f - n->z, rr = o->radius / 8.0f; if (ox * ox + oz * oz <= rr * rr) rhod_tag[nen] = 1; } }
            nen++;
        } else if ((e->type == 5 || e->type == 6) && npk < MAXE) { Pk *k2 = &pk[npk++]; k2->x = e->x / 8.0f; k2->y = e->y / 8.0f; k2->z = e->z / 8.0f; k2->type = e->type; k2->taken = 0; }
    }
    inv_reset(); inv.open = 0; state = ST_PLAY; rhod_next(); say(m->code);
}
static void rhod_title_load(void)
{
    if (!RM) return;
    if (rhod_sel < 0) rhod_sel = 0; if (rhod_sel >= rhod_n) rhod_sel = rhod_n - 1;
    rhod_mission(rhod_sel); nen = npk = 0; rhod_obj = 0; rhod_hold = 0; rhod_boom_t = 0; rhod_flash = 0; rhod_air_t = 0;
    px = chd.sx / 8.0f; pz = chd.sz / 8.0f; yaw = chd.yaw * 0.0174533f; pit = -0.02f; py = floor_at(px, pz, 50, 0.4f); vy = 0; onground = 1; tp = 0; state = ST_TITLE;
}
static void rhod_title_step(void)
{
    scanKeys(); u32 kd = keysDown(); touchPosition t; touchRead(&t);
    if (kd & (KEY_UP | KEY_L)) { rhod_sel = (rhod_sel + rhod_n - 1) % rhod_n; sfx_blip(700, 0); rhod_title_load(); }
    if (kd & (KEY_DOWN | KEY_R)) { rhod_sel = (rhod_sel + 1) % rhod_n; sfx_blip(700, 0); rhod_title_load(); }
    if (kd & KEY_TOUCH) {
        if (rhod_n && t.px < 148 && t.py >= 34 && t.py < 34 + rhod_n * 16) {
            int row = (t.py - 34) / 16;
            if (row == rhod_sel && row < rhod_unlocked) { rhod_start(rhod_sel); sfx_blip(1400, 0); return; }
            rhod_sel = row; sfx_blip(700, 0); rhod_title_load();
        }
    }
    if ((kd & (KEY_A | KEY_START)) && rhod_sel < rhod_unlocked) { rhod_start(rhod_sel); sfx_blip(1400, 0); return; }
    if (state == ST_TITLE) yaw += 0.0035f;
}
static void rhod_debrief_step(void)
{
    scanKeys(); u32 kd = keysDown(); touchPosition t; touchRead(&t); int win = state == ST_WIN;
    int actA = (kd & (KEY_A | KEY_START)) != 0, actB = (kd & KEY_B) != 0;
    if (kd & KEY_TOUCH) { if (t.px < 128) actB = 1; else actA = 1; }
    if (actB) { rhod_sel = rhod_cur; sfx_blip(700, 0); rhod_title_load(); return; }
    if (!actA) return;
    if (!win) { sfx_blip(1100, 0); rhod_start(rhod_cur); return; }
    if (rhod_cur + 1 < rhod_n) { sfx_blip(1300, 0); rhod_start(rhod_cur + 1); }
    else { sfx_blip(1300, 0); rhod_sel = rhod_cur; rhod_title_load(); }
}
static void rhod_update(void)
{
    if (mode != M_RHOD || state != ST_PLAY) return;
    rhod_time++; if (rhod_flash > 0) rhod_flash--; if (rhod_boom_t > 0) rhod_boom_t -= 1.0f;
    if (rhod_air_t > 0 && --rhod_air_t == 0) { rhod_blast(rhod_airx, rhod_airz, 12.0f, 55); say("AIR STRIKE"); rhod_next(); }
    if (rhod_obj >= rhod_nobj) return;
    const RhO *o = rhod_o(rhod_obj); if (!o) return;
    float ox = o->x / 8.0f, oz = o->z / 8.0f, dx = px - ox, dz = pz - oz, d = sqrtf(dx * dx + dz * dz), rr = o->radius / 8.0f + 0.5f;
    if (o->kind == 0) { if (d <= rr) { rhod_obj++; rhod_hold = 0; say("POSITION REACHED"); sfx_blip(1000, 0); rhod_next(); } }
    else if (o->kind == 1 || o->kind == 2) {
        int need = o->hold > 0 ? o->hold * 6 : 60;
        if (d <= rr) {
            if (keysHeld() & KEY_A) {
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
            state = ST_WIN; rhod_obj = rhod_nobj; say("MISSION COMPLETE"); sfx_blip(2000, 0);
            int nx = rhod_cur + 2; if (nx > rhod_n) nx = rhod_n; if (nx > rhod_unlocked) rhod_unlocked = nx;
            if (rhod_cur < 10) rhod_done[rhod_cur] = 1;
            int secs = rhod_time / 60, bonus = 300; if (secs < 150) bonus += (150 - secs) * 4; if (rhod_shots > 0) bonus += (rhod_hits * 200 / rhod_shots) * 2; bonus += rhod_strikes * 100;
            rhod_bonus = bonus; score += bonus;
        }
    }
}
static int rhod_wrap(const char *s, char out[][31], int maxl)
{
    int l = 0, n = 0;
    while (*s && l < maxl) {
        while (*s == ' ') s++; if (!*s) break;
        int wl = 0; while (s[wl] && s[wl] != ' ') wl++;
        if (n > 0 && n + 1 + wl > 30) { out[l][n] = 0; l++; n = 0; if (l >= maxl) break; }
        if (n > 0) out[l][n++] = ' ';
        for (int k = 0; k < wl && n < 30; k++) out[l][n++] = s[k];
        s += wl;
    }
    if (l < maxl && n > 0) { out[l][n] = 0; l++; }
    return l;
}
static void rhod_hud(void)
{
    fbp = botb; rect(0, 0, 256, 192, RGB15(2, 2, 5) | BIT(15)); char b[64], ls[6][31];
    const u16 gold = RGB15(26, 22, 8) | BIT(15), wh = RGB15(28, 28, 28) | BIT(15), gr = RGB15(12, 12, 14) | BIT(15), dim = RGB15(18, 18, 20) | BIT(15), red = RGB15(28, 6, 6) | BIT(15), grn = RGB15(10, 26, 10) | BIT(15);
    if (state == ST_TITLE) {
        text(4, 4, "BATTLE FOR RHODESIA", gold); text(4, 14, "C SQUADRON", wh); text(4, 24, "RHODESIAN BUSH WAR 1972-1980", dim);
        for (int i = 0; i < rhod_n; i++) {
            const RhM *m = rhod_m(i); if (!m) continue; int y = 34 + i * 16, un = i < rhod_unlocked;
            if (i == rhod_sel) rect(2, y - 1, 144, 16, RGB15(10, 8, 4) | BIT(15));
            sprintf(b, "%s%.11s", i == rhod_sel ? "> " : "  ", m->code); text(4, y, b, i == rhod_sel ? gold : (un ? wh : dim));
            char nm[17]; memcpy(nm, m->name, 16); nm[16] = 0; text(12, y + 7, un ? nm : "LOCKED", un ? gr : red);
        }
        const RhM *m = rhod_m(rhod_sel);
        if (m) {
            text(4, 116, m->place, gold); text(4, 126, m->date, wh);
            int nl = rhod_wrap(m->brief, ls, 4); for (int i = 0; i < nl; i++) text(4, 138 + i * 10, ls[i], gr);
        }
        text(4, 181, rhod_sel < rhod_unlocked ? "UP/DOWN PICK  A OR TAP DEPLOY" : "LOCKED - CLEAR EARLIER MISSIONS", rhod_sel < rhod_unlocked ? wh : red);
        return;
    }
    if (state == ST_WIN || state == ST_DEAD) {
        int win = state == ST_WIN; const RhM *m = rhod_m(rhod_cur);
        text(4, 8, win ? "MISSION COMPLETE" : "KILLED IN ACTION", win ? gold : red);
        if (m) { text(4, 22, m->code, gold); int dx = 252 - (int)strlen(m->date) * 8; if (dx < 120) dx = 120; text(dx, 22, m->date, gr); text(4, 34, m->name, wh); text(4, 44, m->place, gr); }
        sprintf(b, "TIME %d:%02d", (rhod_time / 60) / 60, (rhod_time / 60) % 60); text(4, 58, b, wh);
        sprintf(b, "HOSTILES DOWN %d", rhod_kills); text(4, 68, b, wh);
        sprintf(b, "ACCURACY %d%%", rhod_shots ? rhod_hits * 100 / rhod_shots : 0); text(4, 78, b, wh);
        sprintf(b, "BONUS %d", rhod_bonus); text(4, 88, b, gold); sprintf(b, "SCORE %d", score); text(4, 98, b, gold);
        text(4, 110, "HISTORICAL NOTE", gr);
        if (m) { int nl = rhod_wrap(m->note, ls, 5); for (int i = 0; i < nl; i++) text(4, 120 + i * 10, ls[i], dim); }
        if (win) text(4, 172, rhod_cur + 1 < rhod_n ? "A NEXT MISSION   B MISSION SELECT" : "A TITLE   B MISSION SELECT", wh);
        else text(4, 172, "A RETRY   B MISSION SELECT", wh);
        text(4, 182, "TAP LEFT = BACK   TAP RIGHT = CONTINUE", gr); return;
    }
    const RhM *m = rhod_m(rhod_cur); const RhO *o = rhod_o(rhod_obj);
    if (m) text(4, 4, m->code, gold); sprintf(b, "OBJ %d/%d", rhod_obj + 1, rhod_nobj); text(92, 4, b, wh);
    if (o) { int nl = rhod_wrap(o->text, ls, 2); for (int i = 0; i < nl; i++) text(4, 14 + i * 10, ls[i], wh); }
    float dist = 0; if (o) { float dx = px - o->x / 8.0f, dz = pz - o->z / 8.0f; dist = sqrtf(dx * dx + dz * dz); }
    sprintf(b, "DIST %dM", (int)(dist + 0.5f)); text(4, 36, b, wh);
    int alert = 0; for (int i = 0; i < nen; i++) if (en[i].alive && en[i].st) alert++;
    if (rhod_stealth) text(96, 36, alert ? "ALERT " : "STEALTH", alert ? red : grn); else text(96, 36, alert ? "CONTACT" : "CLEAR", alert ? red : gr);
    if (alert) { sprintf(b, " %d", alert); text(96 + 56, 36, b, red); }
    text(4, 46, "HEALTH", gr); bar(4, 55, 132, hp, maxhp ? maxhp : 1, RGB15(26, 6, 6) | BIT(15));
    if (o && (o->kind == 1 || o->kind == 2)) {
        int need = o->hold > 0 ? o->hold * 6 : 60; float rr = o->radius / 8.0f + 0.5f;
        if (dist <= rr) { text(4, 65, o->kind == 1 ? "HOLD A TO PLANT" : "HOLD A TO DESIGNATE", rhod_hold ? gold : wh); }
        else text(4, 65, "MOVE TO THE MARKER", dim);
        bar(4, 75, 132, rhod_hold, need, gold);
    } else if (o && o->kind == 3) { text(4, 65, "ELIMINATE MARKED HOSTILES", wh); bar(4, 75, 132, 0, 1, gold); }
    else if (o && o->kind == 4) { text(4, 65, "REACH THE EXFIL POINT", wh); bar(4, 75, 132, 0, 1, grn); }
    else { text(4, 65, "A USE  B FIRE", dim); bar(4, 75, 132, 0, 1, gr); }
    { char wn[13]; memcpy(wn, W[wsel].name, 12); wn[12] = 0; text(4, 86, wn, wh); sprintf(b, "%d/%d", mag[wsel], res[wsel]); text(116, 86, b, reload ? gold : wh); }
    sprintf(b, "KILLS %d  SCORE %d", rhod_kills, score); text(4, 97, b, dim);
    if (msgt > 0) text(4, 108, msg, gold);
    text(4, 156, "A USE/PLANT/DESIGNATE  B FIRE", gr); text(4, 166, "X RELOAD  SELECT WEAPON", gr); text(4, 176, "D-PAD MOVE  L/R TURN  STYLUS LOOK", gr);
    // right: map, then the airstrike button (tap box x 144..254, y 104..138)
    int mx = 152, my = 4, ms = 100; rect(mx, my, ms, ms, RGB15(12, 12, 9) | BIT(15)); float half = 62.0f, k = ms / (half * 2);
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; int x0 = mx + (int)((c->x0 + half) * k), z0 = my + (int)((c->z0 + half) * k), w = (int)((c->x1 - c->x0) * k) + 1, d = (int)((c->z1 - c->z0) * k) + 1; if (x0 < mx) { w -= mx - x0; x0 = mx; } if (z0 < my) { d -= my - z0; z0 = my; } if (x0 + w > mx + ms) w = mx + ms - x0; if (z0 + d > my + ms) d = my + ms - z0; if (w > 0 && d > 0) rect(x0, z0, w, d, c->y1 > 1.4f ? RGB15(8, 8, 10) | BIT(15) : c->y1 > 0.2f ? RGB15(15, 13, 10) | BIT(15) : RGB15(17, 16, 13) | BIT(15)); }
    if (H->ex || H->ez) { int ex = mx + (int)((H->ex / 8.0f + half) * k), ez = my + (int)((H->ez / 8.0f + half) * k); rect(ex - 2, ez - 2, 5, 5, RGB15(4, 14, 4) | BIT(15)); rect(ex - 1, ez - 1, 3, 3, grn); }
    for (int i = 0; i < rhod_nobj; i++) { const RhO *oo = rhod_o(i); if (!oo) continue; int ox = mx + (int)((oo->x / 8.0f + half) * k), oz = my + (int)((oo->z / 8.0f + half) * k); u16 c = i < rhod_obj ? gr : i == rhod_obj ? (((frames >> 4) & 1) ? gold : wh) : dim; rect(ox - 1, oz - 1, 3, 3, c); }
    for (int i = 0; i < npk; i++) if (!pk[i].taken) { int kx = mx + (int)((pk[i].x + half) * k), kz = my + (int)((pk[i].z + half) * k); rect(kx, kz, 2, 2, pk[i].type == 5 ? grn : RGB15(8, 16, 28) | BIT(15)); }
    for (int i = 0; i < nen; i++) if (en[i].alive) { int ex = mx + (int)((en[i].x + half) * k), ez = my + (int)((en[i].z + half) * k); rect(ex - 1, ez - 1, 2, 2, en[i].st ? RGB15(31, 8, 8) | BIT(15) : RGB15(20, 8, 8) | BIT(15)); }
    { int ppx = mx + (int)((px + half) * k), ppz = my + (int)((pz + half) * k); rect(ppx - 1, ppz - 1, 3, 3, wh); for (int i = 1; i < 5; i++) px2(ppx + (int)(sinf(yaw) * i), ppz - (int)(cosf(yaw) * i), wh); }
    rect(152, 108, 100, 24, RGB15(8, 8, 10) | BIT(15)); rect(152, 108, 100, 1, gold); rect(152, 131, 100, 1, gold);
    if (rhod_air_t > 0) text(158, 116, "INBOUND...", RGB15(31, 14, 6) | BIT(15));
    else if (rhod_strikes > 0) { sprintf(b, "AIRSTRIKE x%d", rhod_strikes); text(158, 116, b, gold); }
    else text(158, 116, "NO AIR SUPPORT", dim);
    rect(154, 140, 4, 4, grn); text(162, 138, "EXFIL", gr); rect(154, 150, 4, 4, gold); text(162, 148, "TARGET", gr);
}

// ---------------------------------------------------------------- render
static void overlay_quad(float x0, float y0, float x1, float y1, u16 c)    // camera-space HUD quad at z = -0.1 (GL units)
{
    glColor(c); glVertex3v16(floattov16(x0), floattov16(y0), floattov16(-0.1f)); glVertex3v16(floattov16(x1), floattov16(y0), floattov16(-0.1f)); glVertex3v16(floattov16(x1), floattov16(y1), floattov16(-0.1f)); glVertex3v16(floattov16(x0), floattov16(y1), floattov16(-0.1f));
}
static u16 sky_now(void)                                    // a day cycle only when the rules ask for one
{
    if (!ruleDay) return sky0;
    float ph = (float)(frames % (ruleDay * 60)) / (float)(ruleDay * 60), day = 0.5f + 0.5f * cosf(ph * 6.2831853f), k = 0.3f + 0.7f * day;
    return RGB15((int)((sky0 & 31) * k), (int)(((sky0 >> 5) & 31) * k), (int)(((sky0 >> 10) & 31) * k)) | BIT(15);
}
static void render(void)
{
    u16 skyc = sky_now(); glClearColor(0, 0, 0, 31); glClearColor(skyc & 31, (skyc >> 5) & 31, (skyc >> 10) & 31, 31); glClearPolyID(63); glClearDepth(0x7FFF);
    int hide = mode == M_RHOD && state != ST_PLAY;
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pit), sp = sinf(pit); float ex = px, ey = py + EYE, ez = pz;
    float fx = sy * cp, fy = sp, fz = -cy * cp;
    if (tp) { ex -= fx * 4.2f; ey -= fy * 4.2f - 0.6f; ez -= fz * 4.2f; ex += cy * 0.7f; ez += sy * 0.7f; if (ey < 0.3f) ey = 0.3f; }   // over the shoulder
    float rx = cy, rz = sy, ux = -sy * sp, uy = cp, uz = cy * sp;      // right, up
    // view matrix (column-major, GL units): rows = right, up, -forward
    m4x4 m; float ps[3] = { ex * SC, ey * SC, ez * SC };
    float R[3][3] = { { rx, 0, rz }, { -ux * -1 * -1, uy, -uz * -1 * -1 }, { -fx, -fy, -fz } };
    R[1][0] = ux; R[1][1] = uy; R[1][2] = uz;
    for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) m.m[c * 4 + r] = floattof32(R[r][c]);
    for (int r = 0; r < 3; r++) m.m[12 + r] = floattof32(-(R[r][0] * ps[0] + R[r][1] * ps[1] + R[r][2] * ps[2]));
    m.m[3] = m.m[7] = m.m[11] = 0; m.m[15] = floattof32(1);
    glMatrixMode(GL_MODELVIEW); glLoadMatrix4x4(&m);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(1));
    glBegin(GL_QUADS);                                           // ground and horizon
    float G = (H->half / 8.0f + 200) * SC; v16 g = floattov16(G > 7.9f ? 7.9f : G);
    v16 gy = tLand ? floattov16(-0.012f) : 0; glColor(groundc); glVertex3v16(-g, gy, -g); glVertex3v16(-g, gy, g); glVertex3v16(g, gy, g); glVertex3v16(g, gy, -g);
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; float dx = (c->x0 + c->x1) * .5f - px, dz = (c->z0 + c->z1) * .5f - pz; float rr = (c->x1 - c->x0 + c->z1 - c->z0) * .5f; float dd = dx * dx + dz * dz; if (dd > 95 * 95) continue; if (dd > rr * rr && dx * fx + dz * fz < -rr * 0.7f) continue; draw_cb(c, 0); }
    glEnd();
    if (useTex) {                                                // shared asset library: tiled land type, skyline ring, building facades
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
    glBegin(GL_QUADS);
    for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue; const Et *t = &ET[n->type]; float dx = n->x - px, dz = n->z - pz; if (dx * dx + dz * dz > 80 * 80) continue; if (dx * fx + dz * fz < -3) continue; u16 col = n->hurt > 0 ? RGB15(31, 28, 20) | BIT(15) : t->col | BIT(15); person(n->x, n->y, n->z, n->yaw, t->scale / 100.0f, col, RGB15(24, 18, 14) | BIT(15), n->anim, n->burst > 0 ? 1.4f : 0); }
    for (int i = 0; i < npk; i++) { const Pk *k = &pk[i]; if (k->taken) continue; float a = frames * 0.07f + i; u16 c = k->type == 4 ? RGB15(31, 27, 6) | BIT(15) : k->type == 5 ? RGB15(8, 28, 8) | BIT(15) : k->type == 6 ? RGB15(8, 16, 28) | BIT(15) : RGB15(28, 20, 8) | BIT(15); float bo = sinf(frames * 0.05f + i) * 0.15f; qbox(k->x, k->y + bo, k->z, 0.38f, 0.76f, 0.38f, a, c); qbox(k->x, k->y + bo + 0.19f, k->z, 0.38f, 0.38f, 0.38f, a + 0.78f, shade(c, 28)); }
    for (int i = 0; i < ne0; i++) if (E0[i].type == 8) person(E0[i].x / 8.0f, floor_at(E0[i].x / 8.0f, E0[i].z / 8.0f, 20, .4f), E0[i].z / 8.0f, 0.5f + i, 1, RGB15(10, 16, 24) | BIT(15), RGB15(24, 18, 14) | BIT(15), 0, 0);
    if (tp) person(px, py, pz, yaw, 1, RGB15(8, 14, 26) | BIT(15), RGB15(26, 20, 16) | BIT(15), bob, 0);
    if (mode != M_SAND && (H->ex || H->ez)) { float a = frames * 0.03f; qbox(H->ex / 8.0f, floor_at(H->ex / 8.0f, H->ez / 8.0f, 20, 1), H->ez / 8.0f, 1.6f, 0.15f, 1.6f, a, RGB15(10, 28, 10) | BIT(15)); }
    if (mode == M_RHOD && rhod_boom_t > 0) { float k = 1.0f - rhod_boom_t / 30.0f; if (k < 0) k = 0; if (k > 1) k = 1; float r = rhod_br * (0.35f + 0.65f * k), h = rhod_br * (1.2f - 0.7f * k); if (h < 0.6f) h = 0.6f; u16 fc = k < 0.4f ? RGB15(31, 26, 10) | BIT(15) : k < 0.7f ? RGB15(31, 14, 5) | BIT(15) : RGB15(14, 14, 14) | BIT(15); qbox(rhod_bx, 0.1f, rhod_bz, r * 0.6f, h, r * 0.6f, frames * 0.05f, fc); qbox(rhod_bx, 0.1f, rhod_bz, r, h * 0.35f, r, -frames * 0.03f, shade(fc, 24)); }
    glEnd();
    // viewmodel + HUD in camera space
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS);
    if (!tp && mode != M_SAND && nw && !hide) { float rc = cdw > 0 ? 0.004f : 0; float gx = 0.036f, gy = -0.04f, gz = -0.12f + rc; u16 gc = RGB15(6, 6, 7) | BIT(15); overlay_quad(gx - .004f, gy, gx + .004f, gy + .026f, gc); glColor(shade(gc, 28)); glVertex3v16(floattov16(gx - .004f), floattov16(gy + .026f), floattov16(gz)); glVertex3v16(floattov16(gx + .004f), floattov16(gy + .026f), floattov16(gz)); glVertex3v16(floattov16(gx + .004f), floattov16(gy + .026f), floattov16(gz - .05f)); glVertex3v16(floattov16(gx - .004f), floattov16(gy + .026f), floattov16(gz - .05f)); }
    if (!hide) { u16 cc = hitm ? RGB15(31, 8, 8) | BIT(15) : RGB15(28, 31, 28) | BIT(15); float o = 0.004f, l = 0.008f, w = 0.0008f; overlay_quad(-o - l, -w, -o, w, cc); overlay_quad(o, -w, o + l, w, cc); overlay_quad(-w, o, w, o + l, cc); overlay_quad(-w, -o - l, w, -o, cc); }
    if (mode != M_SAND && !hide) { float hw = 0.07f * hp / (maxhp ? maxhp : 1); overlay_quad(-0.088f, -0.066f, -0.088f + 0.07f, -0.062f, RGB15(6, 2, 2) | BIT(15)); overlay_quad(-0.088f, -0.066f, -0.088f + hw, -0.062f, RGB15(26, 5, 5) | BIT(15)); if (maxsh) { float sw = 0.07f * sh / maxsh; overlay_quad(-0.088f, -0.060f, -0.088f + sw, -0.057f, RGB15(8, 18, 28) | BIT(15)); } }
    else for (int i = 0; i < hp; i++) overlay_quad(-0.088f + i * 0.011f, -0.066f, -0.080f + i * 0.011f, -0.058f, RGB15(28, 6, 6) | BIT(15));
    glEnd();
    if (hurtf > 0) { glPolyFmt(POLY_ALPHA(6 + hurtf / 2) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, RGB15(31, 0, 0) | BIT(15)); glEnd(); }
    if (mode == M_RHOD && rhod_flash > 0) { glPolyFmt(POLY_ALPHA(rhod_flash) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, RGB15(31, 22, 8) | BIT(15)); glEnd(); }
    glFlush(0);
}

int main(int argc, char **argv)
{
    defaultExceptionHandler(); powerOn(POWER_ALL_2D | POWER_3D_CORE); lcdMainOnTop(); videoSetMode(MODE_0_3D); videoSetModeSub(MODE_5_2D); vramSetBankA(VRAM_A_TEXTURE); vramSetBankF(VRAM_F_TEX_PALETTE); vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); botv = bgGetGfxPtr(bg); glInit(); glEnable(GL_ANTIALIAS); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(70, 256.0f / 192.0f, 0.01f, 12.0f);
    load_world();
    { const u8 *aS = aset_tex(nr_gamedata, ASET_SKY), *aL = aset_tex(nr_gamedata, ASET_LAND), *aW = aset_tex(nr_gamedata, ASET_WALL);   // shared asset library
      if ((aS || aL || aW) && mode != M_RHOD) { glEnable(GL_TEXTURE_2D); if (aS) tSky = up_tex(aS, 128, 64); if (aL) tLand = up_tex(aL, 64, 64); if (aW) tWall = up_tex(aW, 64, 64); glBindTexture(0, 0); useTex = 1; } }
    // NOTAREAL splash: 150 frames on the other game types; the campaign starts its title after about 1.25 s and A/START/touch skips
    dmaCopy(splash_bin, botv, 256 * 192 * 2);
    { int sf = mode == M_RHOD ? 75 : 150; for (int i = 0; i < sf; i++) { swiWaitForVBlank(); snd_input(); if (mode == M_RHOD && i > 3) { scanKeys(); if (keysDown() & (KEY_A | KEY_START | KEY_TOUCH)) break; } } }
    inv_path(argc, argv); saveOk = savePath[0] && fatInitDefault();     // <rom>.sav next to the ROM (BlocksDS save_data pattern)
    if (!tLand && mode != M_RHOD) { glEnable(GL_TEXTURE_2D); tLand = up_tex(default_land(groundc), 64, 64); glBindTexture(0, 0); useTex = 1; }   // no ASET land: built-in tiled floor
    if (mode == M_RHOD) rhod_title_load(); else new_game(); snd_master(110);
    for (;;)
    {
        snd_input(); frames++;
        if (mode == M_RHOD) {
            if (state == ST_TITLE) rhod_title_step();
            else if (state != ST_PLAY) rhod_debrief_step();
            else { step_player(); if (!state && !inv.open) { step_enemies(); rhod_update(); } }
            rhod_hud();
        } else { step_player(); if (!state && !inv.open) step_enemies(); hud_bottom(); }   // the bag pauses the fight, not just the player
        render(); swiWaitForVBlank(); dmaCopy(botb, botv, sizeof botb);
    }
}
