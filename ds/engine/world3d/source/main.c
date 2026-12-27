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
typedef struct { u8 trig, who, cam, act, dur, pad[3]; s16 x, z; u16 r, pad2; char text[40]; } RhS;   // 56 bytes, cutscene / radio beat
typedef char rhs_size_check[(sizeof(RhS) == 56) ? 1 : -1];
typedef struct { s16 p1x, p1z, p2x, p2z, cx, cz; u8 role, squad, pad[2]; } RhA;   // 16 bytes, enemy AI: patrol P1/P2, cover point, role, squad
typedef char rha_size_check[(sizeof(RhA) == 16) ? 1 : -1];

// ---------------------------------------------------------------- world
#define SC (1.0f / 16.0f)
#define MAXB 300
#define MAXE 64
static const Hd *H; static const Bx *B; static const Ent *E0; static const Wp *W; static const Et *ET; static int nb, ne0, nw, nety;
typedef struct { v16 X[2], Y[2], Z[2]; u16 c[6]; float x0, y0, z0, x1, y1, z1, h0, h1; u8 ramp, axis, tall, tex; } Cb;
static Cb cb[MAXB];
// uniform 8 m grid over the map (-64..64 m) so collision, floor and line-of-sight checks touch only nearby boxes
#define GCELL 8.0f
#define GN 16
static u32 gbits[GN * GN][(MAXB + 31) / 32];
typedef struct { float x, y, z, yaw, anim, hurt; int type, hp, sh, st, cd, burst, losc, los, alive; float hx, hz, p1x, p1z, p2x, p2z, cx, cz, lx, lz; int wpn, wt, role, squad, atcover, share, lost; int dt; } En;
static En en[MAXE]; static int nen;
typedef struct { float x, y, z; int type, taken; } Pk;
static Pk pk[MAXE]; static int npk;
static u16 shade(u16 c, int f) { int r = (c & 31) * f >> 5, g = ((c >> 5) & 31) * f >> 5, b = ((c >> 10) & 31) * f >> 5; return RGB15(r, g, b) | BIT(15); }
static const int LV[6] = { 32, 27, 22, 29, 24, 14 };
static void make_box(Cb *o, const Bx *b)
{
    o->x0 = b->x0 / 8.0f; o->y0 = b->y0 / 8.0f; o->z0 = b->z0 / 8.0f; o->x1 = b->x1 / 8.0f; o->y1 = b->y1 / 8.0f; o->z1 = b->z1 / 8.0f;
    o->ramp = b->kind == 2; o->tall = (b->kind != 2) && (o->y1 - o->y0) >= 4.0f; o->axis = b->axis; o->h0 = b->h0 / 8.0f; o->h1 = b->h1 / 8.0f;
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
// ---- C Squadron pre-rendered art: RART screens (256x192 8bpp), RSPR sprites (64x128 4bpp, colour 0 clear), RTEX tiles (64x64 4bpp)
static const u8 *rArtP, *rSprP, *rTexP; static unsigned rArtS, rSprS, rTexS; static int rArtN, rSprN, rTexN;
static int tArt, rTexT[8], rSprT[8], rhod_art_loaded = -1;
static const u8 *seq_blob(const u8 *base, int idx)
{
    if (!base || base[0] != 1 || idx < 0 || idx >= base[1]) return 0;
    unsigned o = 8;
    for (int i = 0; i < base[1]; i++) { unsigned l = base[o] | base[o + 1] << 8; o += 2; if (i == idx) return base + o; o += l; }
    return 0;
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
    const u8 *pt = seq_blob(rArtP, idx); if (!pt) return;
    if (tArt) { glDeleteTextures(1, &tArt); tArt = 0; }
    glGenTextures(1, &tArt); glBindTexture(0, tArt);
    static u8 abuf[4 + 512 + 65536];
    memcpy(abuf, pt, 4 + 512); memset(abuf + 4 + 512, 0, 65536);
    memcpy(abuf + 4 + 512, pt + 4 + 512, 256 * 192);
    glTexImage2D(0, 0, GL_RGB256, 256, 256, 0, TEXGEN_TEXCOORD, abuf + 4 + 512);
    glColorTableEXT(0, 0, 256, 0, 0, abuf + 4);
    rhod_art_loaded = idx; glBindTexture(0, 0);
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
// ---- Battle for Rhodesia: C Squadron campaign state
static const RhM *RM; static const Wp *W0; static const Et *ET0;
static int rhod_n, rhod_cur, rhod_obj, rhod_nobj, rhod_hold, rhod_unlocked = 1, rhod_sel, rhod_strikes, rhod_kills, rhod_done[15], rhod_tag[MAXE], rhod_enemyPct = 100, rhod_hp0 = 100, rhod_time, rhod_shots, rhod_hits, rhod_stealth, rhod_w0, rhod_w1, rhod_flash, rhod_air_t, rhod_bonus;
static u32 rhod_kprev, rhod_kdown; static int rhod_remap, rhod_remap_sel; static u8 rhod_kc[6] = { 5, 4, 0, 1, 2, 3 }; static unsigned rhod_kb[6] = { KEY_R, KEY_L, KEY_A, KEY_B, KEY_X, KEY_Y }; static char remapPath[256];
static const u32 rhod_btn_mask[6] = { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R }; static const char *rhod_btn_name[6] = { "A", "B", "X", "Y", "L", "R" }; static const char *rhod_act_name[6] = { "FIRE", "AIM", "RELOAD", "USE", "WEAPON", "KNIFE" };
static int rhod_pause, rhod_pause_sel, rhod_load_i, rhod_load_t, rhod_art_idx;
static int rhod_sf[12], rhod_q[16], rhod_qh, rhod_qt, rhod_rt, rhod_rwho, rhod_cut_t, rhod_cut_dur, rhod_cut_cam, rhod_ext, rhod_contact, rhod_obj_prev;
static float rhod_cut_x, rhod_cut_z; static char rhod_rtext[44];
static int rhod_ads, rhod_melee, rhod_raise, rhod_banner, rhod_recoil, rhod_reload_t; static char rhod_banner_s[16];
static int rhod_pf, rhod_pa, rhod_pk, rhod_pr;   // touch buttons held this frame (pressed glow in the HUD)
// (look mode shares the AIM button: hold it and the D-pad aims, release it and the D-pad moves and strafes)
static int rhod_intro_i, rhod_intro_t, rhod_intro_dur = 200, rhod_diff = 1, rhod_run_medal, rhod_newbest, rhod_gr_cd, rhod_gr_on;
static int rhod_cm_t, rhod_cm_panel, rhod_arch_i, rhod_qte_t, rhod_qte_stage, rhod_qte_next, rhod_title_t;   // comic-panel briefing, historical archive, quick-time touch moments, frames on the title
static u16 rhod_best[15]; static u8 rhod_medal[15]; static float rhod_shake, rhod_kick; static struct { float x, y, z, t; } rhod_gr[4]; static int rhod_gr_live[4];
static char profPath[256];
static const char *rhod_diff_name[3] = { "RECRUIT", "REGULAR", "VETERAN" }; static const char *rhod_medal_name[4] = { "NONE", "BRONZE", "SILVER", "GOLD" };
static float rhod_airx, rhod_airz, rhod_boom_t, rhod_bx, rhod_bz, rhod_br;
static float rhod_hitx[8], rhod_hity[8], rhod_hitz[8]; static u8 rhod_hitk[8], rhod_hitc[8];   // bullet impact puffs: life and kind (0 dust, 1 spark)
static float trk[4][2]; static int trk_n, trk_cur = -1; static int sc_n, sc_cur = -1; static float sc_x[128], sc_z[128], sc_s[128]; static u8 sc_t[128];   // patrol track and terrain scatter
// drivable mounts (mission entities 8-11): Land Rover, Alouette III, river boat, horse; static railway pieces (12 track, 13 bridge, 14 wagon, 15 locomotive)
#define MAXV 6
static float vh_x[MAXV], vh_y[MAXV], vh_z[MAXV], vh_yaw[MAXV]; static u8 vh_t[MAXV]; static int veh_n, veh_in, veh_near; static float veh_spd, veh_eye;
static const char *veh_name[4] = { "LAND ROVER", "ALOUETTE III", "RIVER BOAT", "HORSE" };
#define MAXR 32
static float rl_x[MAXR], rl_y[MAXR], rl_z[MAXR], rl_yaw[MAXR]; static u8 rl_t[MAXR]; static int rail_n;
static void rhod_call_strike(void); static void rhod_next(void); static void rhod_start(int i); static void rhod_setup(int i); static void rhod_intro_begin(int i); static void rhod_intro_step(void); static void rhod_prof_save(void); static void rhod_prof_load(void); static void rhod_begin_load(int i); static void rhod_load_step(void); static void rhod_pause_step(void); static void rhod_title_load(void); static void rhod_title_step(void); static void rhod_debrief_step(void); static void rhod_update(void); static void rhod_hud(void); static void rhod_banner_set(void); static void rhod_comic_step(void); static void rhod_arch_step(void); static void rhod_load_start(void); static void rhod_arch_open(int i);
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
// Short one-shot effects. The ARM7 PSG/noise channels ring until they are stopped, so every effect has a
// lifetime in frames (then it is cut) and a modest volume. Ch 12/13 tones, 14 player shots, 15 enemy shots.
static u8 sfx_life[4];
static void sfx_cut(int ch, int frames) { int i = ch - 12; if (i >= 0 && i < 4) sfx_life[i] = (u8)(frames > 0 ? frames : 1); }
static void sfx_tick(void) { for (int i = 0; i < 4; i++) if (sfx_life[i] && --sfx_life[i] == 0) snd_stop(12 + i); }
static void sfx_tone(int ch, int duty, int hz, int vol, int frames) { snd_psg_ch(ch, duty, hz, vol, 64); sfx_cut(ch, frames); }
static void sfx_noise(int ch, int hz, int vol, int frames) { snd_noise_ch(ch, hz, vol, 64); sfx_cut(ch, frames); }
static void sfx_shot(int big) { sfx_noise(14, big ? 9000 : 13000, 58, big ? 6 : 4); }
static void sfx_eshot(void) { sfx_noise(15, 17000, 16, 3); }
static void sfx_blip(int hz, int ch) { sfx_tone(12 + (ch & 1), 2, hz, 17, 3); }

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
        const u32 *bm = gbits[gz * GN + gx];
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
        const u32 *bm = gbits[gz * GN + gx];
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
    grid_build();
    W0 = W; ET0 = ET; RM = 0; rhod_n = 0; rhod_unlocked = 1; memset(rhod_done, 0, sizeof rhod_done); rhod_enemyPct = 100; rhod_hp0 = H->hp ? H->hp : 100;
    rArtP = rSprP = rTexP = 0; rArtS = rSprS = rTexS = 0; rArtN = rSprN = rTexN = 0;
    if (h->used && h->count < 32 && H->mode == 6) for (unsigned i = 0; i < h->count; i++) {
        const u8 *sp = nr_gamedata + h->sec[i].off; unsigned ss = h->sec[i].size;
        if (!memcmp(h->sec[i].id, "RHOD", 4)) { if (ss >= 8 && sp[0] == 1 && sp[1] > 0) { RM = (const RhM *)(sp + 8); rhod_n = sp[1] > 15 ? 15 : sp[1]; rhod_enemyPct = sp[2] ? sp[2] : 100; { const RhM *m0 = (const RhM *)RM; unsigned bm = (unsigned)m0->time | (((unsigned)m0->pad2 & 0xff) << 16); for (int k = 0; k < 6; k++) { unsigned c = (bm >> (k * 3)) & 7; rhod_kc[k] = (u8)(c < 6 ? c : 0); rhod_kb[k] = rhod_btn_mask[rhod_kc[k]]; } } } }
        else if (!memcmp(h->sec[i].id, "RART", 4) && ss >= 8 && sp[0] == 1) { rArtP = sp; rArtS = ss; rArtN = sp[1] > 16 ? 16 : sp[1]; }
        else if (!memcmp(h->sec[i].id, "RSPR", 4) && ss >= 8 && sp[0] == 1) { rSprP = sp; rSprS = ss; rSprN = sp[1] > 8 ? 8 : sp[1]; }
        else if (!memcmp(h->sec[i].id, "RTEX", 4) && ss >= 8 && sp[0] == 1) { rTexP = sp; rTexS = ss; rTexN = sp[1] > 8 ? 8 : sp[1]; }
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
#define C_BLK RGB15(1, 1, 3) | BIT(15)
static void px2(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) fbp[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c)      // clipped row fill (no per-pixel bounds check: the HUD redraws every frame)
{
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > 256) w = 256 - x; if (y + h > 192) h = 192 - y; if (w <= 0 || h <= 0) return;
    for (int j = y; j < y + h; j++) { u16 *p = fbp + j * 256 + x; for (int i = 0; i < w; i++) p[i] = c; }
}
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { px2(x + i + 1, y + j + 1, 0x8000); px2(x + i, y + j, c); } } }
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
    for (; *s; s++, x += 4) { const char *g = g3(*s); for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g[j * 3 + i] == '#') { px2(x + i + 1, y + j + 1, 0x8000); px2(x + i, y + j, c); } }
}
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
    if (mode == M_RHOD) { d = rhod_diff == 0 ? (d * 3 + 2) / 5 : rhod_diff == 2 ? (d * 3 + 1) / 2 : d; if (d < 1) d = 1; if (rhod_shake < 0.07f) rhod_shake = 0.07f; }   // difficulty scales incoming damage
    if (mode == M_SAND) { hp--; if (hp <= 0) state = 2; say("OUCH"); return; }
    if (sh > 0) { sh -= d; if (sh < 0) { hp += sh; sh = 0; } } else hp -= d; if (hp <= 0) { hp = 0; state = 2; say("YOU DIED"); }
}
static void hurt_enemy(int i, int dmg)
{
    En *n = &en[i]; if (!n->alive) return;
    if (n->sh > 0) { n->sh -= dmg; if (n->sh < 0) { n->hp += n->sh; n->sh = 0; } } else n->hp -= dmg;
    n->hurt = 8; n->st = 2; hitm = 8;
    if (mode == M_RHOD) { for (int j = 0; j < nen; j++) { En *m2 = &en[j]; if (m2 == n || !m2->alive || m2->st || m2->squad != n->squad) continue; float ax = m2->x - n->x, az = m2->z - n->z; if (ax * ax + az * az < 26 * 26) { m2->st = 1; m2->share = 0; } } }
    if (n->hp <= 0) { n->alive = 0; n->dt = 1; kills++; score += ET[n->type].score; say("TARGET DOWN"); if (mode == M_RHOD) { rhod_kills++;
            if (n->role == 1) { for (int j = 0; j < nen; j++) { En *m2 = &en[j]; if (m2 == n || !m2->alive || m2->squad != n->squad) continue; m2->role = 1; m2->atcover = 0; m2->st = 2; m2->share = 1; break; } } }
        if (ruleStep) { honorA += ruleStep; if (honorA > 100) honorA = 100; if (honorA < -100) honorA = -100; }
        if (frand() * 100.0f < (float)ruleLoot && npk < MAXE) { Pk *k = &pk[npk++]; k->x = n->x; k->y = n->y + .3f; k->z = n->z; k->type = frand() < .5f ? 5 : 6; k->taken = 0; } }
}
static void rhod_banner_set(void) { rhod_raise = 20; rhod_banner = 90; if (W && wsel < nw) { memcpy(rhod_banner_s, W[wsel].name, 12); rhod_banner_s[12] = 0; } }
static void fire(void)
{
    if (!nw || state) return; const Wp *w = &W[wsel]; if (cdw > 0 || reload > 0) return; if (mag[wsel] <= 0) { if (res[wsel] > 0) reload = w->reload; return; }
    mag[wsel]--; cdw = w->rate; sfx_shot(w->pellets > 1);
    if (mode == M_RHOD) { rhod_recoil = 12; if (rhod_flash < 5) rhod_flash = 5; float k = 1.0f - rhod_ads * 0.006f; float rk = (0.0055f + frand() * 0.0045f) * k; pit += rk; rhod_kick += rk; yaw += (frand() - 0.5f) * 0.009f * k; if (pit > 1.2f) pit = 1.2f; rhod_shake += 0.009f; if (rhod_shake > 0.05f) rhod_shake = 0.05f; }
    if (mode == M_RHOD) { rhod_shots++; float ar = wsel == 3 ? 6.0f : 24.0f; for (int i = 0; i < nen; i++) { En *n = &en[i]; if (!n->alive || n->st) continue; float ddx = n->x - px, ddz = n->z - pz; if (ddx * ddx + ddz * ddz < ar * ar) { n->st = 2; if (n->cd < 20) n->cd = 20; } } } float fx = sinf(yaw) * cosf(pit), fy = sinf(pit), fz = -cosf(yaw) * cosf(pit), ex = px, ey = py + EYE, ez = pz;
    for (int p = 0; p < w->pellets; p++)
    {   float ax = fx, ay = fy, az = fz;   // shots go exactly where the crosshair points (no aim assist)
        float sp = w->spread / 1000.0f * (mode == M_RHOD ? (1.5f - rhod_ads * 0.009f) : 3.0f), dx = ax + (frand() - .5f) * sp, dy = ay + (frand() - .5f) * sp, dz = az + (frand() - .5f) * sp, l = sqrtf(dx * dx + dy * dy + dz * dz); dx /= l; dy /= l; dz /= l;
        float wt = world_ray(ex, ey, ez, dx, dy, dz, 90), bt = wt; int hit = -1;
        for (int i = 0; i < nen; i++) { if (!en[i].alive) continue; float rx = en[i].x - ex, ry = en[i].y + 1.0f - ey, rz = en[i].z - ez, t = rx * dx + ry * dy + rz * dz; if (t < 0 || t > bt) continue; float qx = ex + dx * t - en[i].x, qy = ey + dy * t - (en[i].y + 1.0f), qz = ez + dz * t - en[i].z; float r = 0.6f * ET[en[i].type].scale / 100.0f; if (qx * qx + qz * qz + qy * qy * 0.5f < r * r) { bt = t; hit = i; } }
        if (hit >= 0) { hurt_enemy(hit, w->dmg); if (mode == M_RHOD) rhod_hits++; }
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
    int lookmode = td && !drv && mode == M_RHOD && ((kh & rhod_kb[1]) || btnAim);   // hold AIM: D-pad looks instead of moving
    static int tbKnifePrev, tbReloadPrev;   // latch on the held touch zone, not the pen-down frame (the first pen frame can still carry stale coordinates)
    int tKnife = td && ((kh | kd) & KEY_TOUCH) && t.px >= 4 && t.px <= 60 && t.py >= 124 && t.py <= 158;
    int tReload = td && ((kh | kd) & KEY_TOUCH) && t.px >= 196 && t.px <= 252 && t.py >= 102 && t.py <= 158;
    int btnKnife = tKnife && !tbKnifePrev; tbKnifePrev = tKnife;
    int btnReload = tReload && !tbReloadPrev; tbReloadPrev = tReload;
    int airTap = td && rhod_strikes > 0 && (kh & KEY_TOUCH) && t.px >= 64 && t.px <= 192 && t.py >= 168 && t.py <= 188;
    int anyBtn = td && (kh & KEY_TOUCH) && ((t.px >= 4 && t.px <= 60 && t.py >= 42 && t.py <= 158) || (t.px >= 196 && t.px <= 252 && t.py >= 42 && t.py <= 158));
    if (kh & KEY_TOUCH) { if (airTap) { if (kd & KEY_TOUCH) rhod_call_strike(); lx = ly = -1; } else if (anyBtn) { lx = ly = -1; } else { if (lx >= 0) { float lk = 1.0f - rhod_ads * 0.0035f; yaw += (t.px - lx) * 0.012f * lk; pit -= (t.py - ly) * 0.010f * lk; } lx = t.px; ly = t.py; } } else lx = ly = -1;
    if (mode == M_RHOD) { rhod_pf = btnFire; rhod_pa = btnAim; rhod_pk = tKnife; rhod_pr = tReload; }
    if (mode != M_RHOD) { if (!drv && (kh & KEY_LEFT)) yaw -= 0.045f; if (!drv && (kh & KEY_RIGHT)) yaw += 0.045f; if (kh & KEY_L) yaw -= 0.03f; if (kh & KEY_R) yaw += 0.03f; }
    if (mode == M_RHOD) { int wa = td && ((kh & rhod_kb[1]) || btnAim) && reload == 0 && rhod_melee == 0; if (wa && rhod_ads < 100) { rhod_ads += 14; if (rhod_ads > 100) rhod_ads = 100; } else if (!wa && rhod_ads > 0) { rhod_ads -= 14; if (rhod_ads < 0) rhod_ads = 0; } }
    if (kh & (mode == M_RHOD ? rhod_kb[2] : KEY_X) && mode != M_SAND) { if (reload == 0 && mag[wsel] < W[wsel].mag && res[wsel] > 0) { reload = W[wsel].reload; rhod_reload_t = reload; } }
    if (btnReload) { if (reload == 0 && mag[wsel] < W[wsel].mag && res[wsel] > 0) { reload = W[wsel].reload; rhod_reload_t = reload; sfx_blip(600, 0); } }
    if (td && (btnKnife || (kd & (mode == M_RHOD ? rhod_kb[5] : KEY_Y))) && rhod_melee == 0) { rhod_melee = 18; rhod_ads = 0; sfx_blip(900, 1); }
    if (mode != M_RHOD && (kd & KEY_Y)) tp ^= 1;
    if (((kd & KEY_SELECT) || (mode == M_RHOD && (kd & rhod_kb[4]))) && nw > 1) { if (mode == M_RHOD) { wsel = (wsel == rhod_w0 && rhod_w1 != rhod_w0) ? rhod_w1 : rhod_w0; cdw = 0; reload = 0; rhod_melee = 0; rhod_ads = 0; rhod_raise = 12; rhod_banner_set(); sfx_blip(1000, 0); } else { wsel = (wsel + 1) % (nw > 4 ? 4 : nw); cdw = 10; reload = 0; } }
    if (pit > 1.2f) pit = 1.2f; if (pit < -1.2f) pit = -1.2f;
    if (state) { if (kd & KEY_A) new_game(); return; }
    if (lookmode) { if (kh & KEY_LEFT) yaw -= 0.038f; if (kh & KEY_RIGHT) yaw += 0.038f; if (kh & KEY_UP) pit += 0.022f; if (kh & KEY_DOWN) pit -= 0.022f;
        if (pit > 1.2f) pit = 1.2f; if (pit < -1.2f) pit = -1.2f; }
    float f = 0, r = 0; if (!drv && !lookmode) { if (kh & KEY_UP) f += 1; if (kh & KEY_DOWN) f -= 1; if (mode == M_RHOD) { if (kh & KEY_RIGHT) r += 1; if (kh & KEY_LEFT) r -= 1; } }
    float sp = RUN * (mode == M_SAND ? 1.0f : 0.8f), dt = 1.0f / 60.0f; float mx = sinf(yaw) * f * sp * dt, mz = -cosf(yaw) * f * sp * dt;
    if (mode == M_RHOD && r != 0) { mx += cosf(yaw) * r * sp * dt; mz += sinf(yaw) * r * sp * dt; }
    if (f != 0 && r != 0) { mx *= 0.7071f; mz *= 0.7071f; }
    if ((kh & KEY_UP) && (kh & KEY_DOWN)) { mx = 0; mz = 0; }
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
    if ((kd & KEY_A) && onground && !drv) {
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
    if ((f || r) && onground) bob += 0.2f;
    if (cdw > 0) cdw--; if (reload > 0 && --reload == 0) { int n = W[wsel].mag - mag[wsel]; if (n > res[wsel]) n = res[wsel]; mag[wsel] += n; res[wsel] -= n; sfx_blip(500, 0); }
    if (mode != M_SAND) { if (mode == M_RHOD && W && nw) { int fh = (kh & rhod_kb[0]) || btnFire, fe = (kd & rhod_kb[0]) || ((btnFire && (kd & KEY_TOUCH)) != 0); if (rhod_melee == 0 && rhod_raise == 0 && (W[wsel].autof ? fh : fe)) fire(); } else if (W && nw && ((kh & KEY_B) && (W[wsel].autof || (kd & KEY_B)))) fire(); }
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
        if (d > 60) n->los = 0;
        if (mode == M_RHOD) {
            if (n->los) { n->lx = px; n->lz = pz; n->lost = 0; } else if (n->st && n->lost < 900) n->lost++;
            if (n->st && !n->share) { n->share = 1;                     // squad behaviour: alerted member wakes squad mates within 26 m
                for (int j = 0; j < nen; j++) { En *m2 = &en[j]; if (j == i || !m2->alive || m2->st || m2->squad != n->squad) continue; float sx = m2->x - n->x, sz = m2->z - n->z; if (sx * sx + sz * sz < 26 * 26) { m2->st = 1; m2->share = 1; } } }
        }
        if (n->st == 0 && n->los) { float det = 32.0f; if (mode == M_RHOD) det = rhod_stealth ? 13.0f : 21.0f; if (d < det) n->st = 1; }
        if (n->st == 0) {
            if (mode == M_RHOD && (n->p1x != 0 || n->p1z != 0)) {          // patrol route: spawn -> P1 -> P2 -> P1 ...
                float tx = n->wpn == 0 ? n->p1x : n->wpn == 1 ? n->p2x : n->hx, tz = n->wpn == 0 ? n->p1z : n->wpn == 1 ? n->p2z : n->hz;
                if (n->wpn == 1 && n->p2x == 0 && n->p2z == 0) { tx = n->hx; tz = n->hz; }
                float vx = tx - n->x, vz = tz - n->z, vd = sqrtf(vx * vx + vz * vz);
                if (vd < 0.55f) { if (n->wt > 0) { n->wt--; n->yaw += 0.025f; } else { n->wt = 80; n->wpn = n->wpn == 0 ? ((n->p2x != 0 || n->p2z != 0) ? 1 : 2) : n->wpn == 1 ? 0 : 0; } n->anim += 0.02f; }
                else { float sp2 = t->spd / 10.0f / 60.0f * 0.45f, mx2 = vx / vd * sp2, mz2 = vz / vd * sp2;
                    if (!blocked(n->x + mx2, n->z, n->y, 1.7f, 0.45f)) n->x += mx2; if (!blocked(n->x, n->z + mz2, n->y, 1.7f, 0.45f)) n->z += mz2;
                    n->yaw += (atan2f(vx, -vz) - n->yaw) * 0.15f; n->y = floor_at(n->x, n->z, n->y + 1, 0.4f); n->anim += 0.18f; }
            } else n->anim += 0.02f;
            continue;
        }
        if (n->st == 2 && d > 70) n->st = 1;
        float want = t->range > 3 ? t->range * 0.6f : 1.2f; n->yaw += (wy - n->yaw) * 0.18f; if (n->yaw - wy > 3.14f) n->yaw -= 6.28f; if (n->yaw - wy < -3.14f) n->yaw += 6.28f;
        float sp = t->spd / 10.0f / 60.0f; int mv = 0;
        if (mode == M_RHOD) {                                              // alerted: cover, leader flank, marksman fallback, last-known search
            float tx = n->x, tz = n->z; int has = 0, searching = 0;
            if (n->role == 2 && d < 7.0f && n->los) { tx = n->x - dx / (d > 0.01f ? d : 1.0f) * 4.0f; tz = n->z - dz / (d > 0.01f ? d : 1.0f) * 4.0f; has = 1; n->atcover = 0; }
            else if (n->role == 1) { float fwx = sinf(yaw), fwz = -cosf(yaw), side = ((i + n->squad) & 1) ? 1.0f : -1.0f; tx = px + fwz * 4.5f * side + fwx * 2.5f; tz = pz - fwx * 4.5f * side + fwz * 2.5f; has = 1; }
            else if (n->cx != 0 || n->cz != 0) { tx = n->cx; tz = n->cz; has = 1; }
            if (n->role == 0 && !n->los && n->lost > 110 && (n->lx != 0 || n->lz != 0) && ((n->lx - n->x) * (n->lx - n->x) + (n->lz - n->z) * (n->lz - n->z)) > 1.0f) { tx = n->lx; tz = n->lz; has = 1; searching = 1; }
            if (has) {
                float cdx = tx - n->x, cdz = tz - n->z, cdl = sqrtf(cdx * cdx + cdz * cdz);
                int moveit = n->role == 1 ? (d > want * 0.85f && cdl > 0.6f) : searching ? (cdl > 0.6f) : (!n->atcover && cdl > 0.45f);
                if (n->role == 2 && n->atcover && !searching && d >= 7.0f) moveit = 0;
                if (moveit) { float sp2 = sp * (n->role == 1 ? 0.85f : searching ? 0.6f : 1.2f), il = cdl > 0.01f ? cdl : 1.0f, mx = cdx / il * sp2, mz = cdz / il * sp2;
                    if (!blocked(n->x + mx, n->z, n->y, 1.7f, 0.45f)) { n->x += mx; mv = 1; } if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; }
                    if (!mv) { float s2 = sinf(n->yaw + 1.5f) * sp2, c2 = -cosf(n->yaw + 1.5f) * sp2; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; mv = 1; } }
                } else if (n->role != 1 && !searching) n->atcover = 1;
            }
        } else if (d > want || !n->los) { float mx = sinf(n->yaw) * sp, mz = -cosf(n->yaw) * sp; if (!blocked(n->x + mx, n->z, n->y, 1.7f, 0.45f)) { n->x += mx; mv = 1; } else if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; } if (!blocked(n->x, n->z + mz, n->y, 1.7f, 0.45f)) { n->z += mz; mv = 1; }
            if (!mv) { float s2 = sinf(n->yaw + 1.5f) * sp, c2 = -cosf(n->yaw + 1.5f) * sp; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; } } }
        else if (t->range > 3) { float s2 = sinf(n->yaw + 1.57f) * sp * 0.6f, c2 = -cosf(n->yaw + 1.57f) * sp * 0.6f; if (!blocked(n->x + s2, n->z + c2, n->y, 1.7f, 0.45f)) { n->x += s2; n->z += c2; mv = 1; } }
        n->y = floor_at(n->x, n->z, n->y + 1, 0.4f); if (mv) n->anim += 0.25f;
        if (n->cd > 0) n->cd--; if (n->burst > 0 && (frames & 3) == 0 && n->los) { n->burst--; sfx_eshot(); { float ch = 0.52f - d * 0.016f - t->acc * 0.012f; if (n->role == 2) ch += 0.08f; if (n->atcover) ch -= 0.06f; if (mode == M_RHOD) ch += rhod_diff == 0 ? -0.10f : rhod_diff == 2 ? 0.09f : 0.0f; if (ch < 0.06f) ch = 0.06f; if (frand() < ch) damage_player(t->dmg); } }
        else if (n->cd == 0 && n->los && d < (t->range > 3 ? t->range : 1.8f) + 8) { if (t->range > 3) { n->burst = t->burst; n->cd = t->cd; } else if (d < 1.8f) { damage_player(t->dmg); n->cd = t->cd; } }
        if (mode == M_RHOD && n->st && n->los && n->role != 2 && d > 7.0f && d < 28.0f && rhod_gr_cd <= 0) { for (int g = 0; g < 4; g++) if (!rhod_gr_live[g]) { rhod_gr_live[g] = 1; rhod_gr[g].x = n->x; rhod_gr[g].y = n->y + 1.4f; rhod_gr[g].z = n->z; rhod_gr[g].t = 95.0f; rhod_gr_cd = rhod_diff == 2 ? 150 : rhod_diff == 0 ? 420 : 280; sfx_blip(600, 1); break; } }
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
    state = ST_WIN; rhod_obj = rhod_nobj; say("MISSION COMPLETE"); sfx_blip(2000, 0);
    int nx = rhod_cur + 2; if (nx > rhod_n) nx = rhod_n; if (nx > rhod_unlocked) rhod_unlocked = nx;
    if (rhod_cur < 10) rhod_done[rhod_cur] = 1;
    int secs = rhod_time / 60, bonus = 300; if (secs < 150) bonus += (150 - secs) * 4; if (rhod_shots > 0) bonus += (rhod_hits * 200 / rhod_shots) * 2; bonus += rhod_strikes * 100;
    rhod_bonus = bonus; score += bonus;
    if (rhod_diff == 2) score += score / 4; else if (rhod_diff == 0) score -= score / 5;   // difficulty score factor
    { int acc = rhod_shots ? rhod_hits * 100 / rhod_shots : 0, par = rhod_nobj * 50 + 40, good = (secs <= par) + (acc >= 50);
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
        rhod_rwho = s->who & 3; rhod_rt = s->dur ? s->dur : 150;
        if (s->act == 1) rhod_blast((float)s->x, (float)s->z, s->r ? (float)s->r : 8.0f, 40);
        else if (s->act == 2) rhod_ext = 1;
        else if (s->act == 3) { for (int k = 0; k < nen; k++) if (en[k].alive) { en[k].st = 2; en[k].share = 1; } rhod_contact = 1; }
        else if (s->act == 4) rhod_blast((float)s->x, (float)s->z, s->r ? (float)s->r : 12.0f, 55);
        else if (s->act == 5) { hp = maxhp; for (int w = 0; w < nw; w++) res[w] += W[w].mag; say("RESUPPLIED"); }
        if (s->cam > 0) { rhod_cut_dur = s->dur ? s->dur : 150; rhod_cut_t = rhod_cut_dur; rhod_cut_cam = s->cam; rhod_cut_x = (float)s->x; rhod_cut_z = (float)s->z; }
        break;
    }
    if (rhod_ext && rhod_cut_t == 0 && rhod_rt == 0 && rhod_qh >= rhod_qt) { rhod_ext = 0; rhod_win_now(); }
}
static void rhod_call_strike(void)
{
    return;   // air support and other side features are switched off while the core shooter is rebuilt
    if (mode != M_RHOD || state != ST_PLAY || rhod_strikes <= 0 || rhod_air_t > 0) return;
    const RhO *o = rhod_o(rhod_obj); float tx = px + sinf(yaw) * 10.0f, tz = pz - cosf(yaw) * 10.0f;
    if (o) { tx = o->x / 8.0f; tz = o->z / 8.0f; }
    rhod_airx = tx; rhod_airz = tz; rhod_air_t = 75; rhod_strikes--; say("AIR STRIKE CALLED"); sfx_blip(1500, 1);
}
static void rhod_free_spot(float *fx, float *fz, float fy)
{
    if (!blocked(*fx, *fz, fy, 1.7f, 0.45f)) return;
    for (int r = 1; r <= 3; r++) for (int k = 0; k < 8; k++) { float a = k * 0.785398f, nx = *fx + cosf(a) * 0.8f * r, nz = *fz + sinf(a) * 0.8f * r; if (!blocked(nx, nz, fy, 1.7f, 0.45f)) { *fx = nx; *fz = nz; return; } }
    *fx = *fz = 0;
}
static void rhod_setup(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_cur = i; rhod_obj = 0; rhod_hold = 0; rhod_time = 0; rhod_shots = rhod_hits = rhod_kills = 0; rhod_bonus = 0; rhod_remap = 0;
    rhod_strikes = m->airstrikes; rhod_stealth = (m->flags & 1) != 0; rhod_air_t = 0; rhod_flash = 0; rhod_boom_t = 0; rhod_pause = 0; rhod_pause_sel = 0; rhod_ads = 0; rhod_melee = 0; rhod_recoil = 0; rhod_raise = 20; rhod_banner = 90; rhod_reload_t = 0;
    rhod_art_idx = (u8)m->pad[0] < rArtN ? (int)(u8)m->pad[0] : 0; rhod_art_tex(rhod_art_idx);
    rhod_mission(i);
    px = m->sx / 8.0f; pz = m->sz / 8.0f; yaw = m->syaw * 0.0174533f; pit = 0; py = floor_at(px, pz, 50, 0.4f); vy = 0; onground = 1; bob = 0; tp = 0; spd = 0; jt = lj = jchain = 0;
    maxhp = H->hp; hp = maxhp; sh = 0; maxsh = 0; hurtf = msgt = hitm = cdw = reload = 0;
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
            for (int oi = 0; oi < rhod_nobj; oi++) { const RhO *o = rhod_o(oi); if (o->kind == 3) { float ox = o->x / 8.0f - n->x, oz = o->z / 8.0f - n->z, rr = o->radius / 8.0f; if (ox * ox + oz * oz <= rr * rr) rhod_tag[nen] = 1; } }
            nen++;
        } else if (e->type >= 12 && e->type <= 15 && rail_n < MAXR) {        // static rail piece or train: heading in flags, y = base height
            int ri = rail_n++; rl_t[ri] = (u8)(e->type - 12); rl_x[ri] = e->x / 8.0f; rl_z[ri] = e->z / 8.0f; rl_yaw[ri] = (e->flags & 255) * 0.0245437f; rl_y[ri] = e->y / 8.0f;
        } else if (e->type >= 8 && e->type <= 11 && veh_n < MAXV) {          // parked vehicle or horse: heading in flags
            int vi = veh_n++; vh_t[vi] = (u8)(e->type - 8); vh_x[vi] = e->x / 8.0f; vh_z[vi] = e->z / 8.0f; vh_yaw[vi] = (e->flags & 255) * 0.0245437f;
            if (vh_t[vi] == 2) vh_y[vi] = 0.14f; else { float fx = vh_x[vi], fz = vh_z[vi]; if (blocked(fx, fz, 0.1f, 1.4f, 1.0f)) rhod_free_spot(&fx, &fz, 0.1f); vh_x[vi] = fx; vh_z[vi] = fz; vh_y[vi] = floor_at(fx, fz, 0.25f, 0.8f); }
        } else if ((e->type == 5 || e->type == 6) && npk < MAXE) { Pk *k2 = &pk[npk++]; k2->x = e->x / 8.0f; k2->y = e->y / 8.0f; k2->z = e->z / 8.0f; k2->type = e->type; k2->taken = 0; }
    }
    inv_reset(); inv.open = 0; rhod_run_medal = 0; rhod_newbest = 0; rhod_gr_cd = 240; rhod_shake = 0; rhod_kick = 0; rhod_qte_t = 0; rhod_qte_stage = 0; rhod_qte_next = 0;
    for (int g = 0; g < 4; g++) { rhod_gr_live[g] = 0; rhod_gr[g].x = rhod_gr[g].y = rhod_gr[g].z = rhod_gr[g].t = 0; }
    memset(rhod_hitk, 0, 8); trk_cur = -1; sc_cur = -1;
}
static void rhod_start(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_setup(i); state = ST_PLAY; rhod_next(); say(m->code); rhod_obj_prev = rhod_obj; rhod_script_trig(0);
}
static void rhod_title_load(void)
{
    if (!RM) return;
    if (rhod_sel < 0) rhod_sel = 0; if (rhod_sel >= rhod_n) rhod_sel = rhod_n - 1;
    rhod_mission(rhod_sel); nen = npk = 0; rhod_obj = 0; rhod_hold = 0; rhod_boom_t = 0; rhod_flash = 0; rhod_air_t = 0;
    px = chd.sx / 8.0f; pz = chd.sz / 8.0f; yaw = chd.yaw * 0.0174533f; pit = -0.02f; py = floor_at(px, pz, 50, 0.4f); vy = 0; onground = 1; tp = 0; rhod_title_t = 0; veh_n = 0; veh_in = 0; veh_eye = 0; rail_n = 0; state = ST_TITLE;
    rhod_art_idx = 0; rhod_art_tex(0);
}
// C.O.R.E.-style loading/briefing card: the mission's pre-rendered art on the top screen and its map on the HUD screen
static void rhod_load_start(void) { rhod_load_t = 140; state = ST_LOAD; }
static void rhod_begin_load(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_load_i = i; rhod_cm_t = 0; rhod_cm_panel = 0; rhod_pause = 0; rhod_cur = i;   // comic briefing and archive are off for now: go straight to the loading card
    rhod_art_idx = (u8)m->pad[0] < rArtN ? (int)(u8)m->pad[0] : 0; rhod_art_tex(rhod_art_idx);
    rhod_load_start(); sfx_blip(1300, 0);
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
static void rhod_arch_open(int i)
{
    rhod_arch_i = i < 0 ? 0 : i >= rhod_n ? rhod_n - 1 : i; state = ST_ARCH; rhod_arch_art(); sfx_blip(1000, 0);
}
static void rhod_arch_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t);
    if (kd & (KEY_B | KEY_START)) { sfx_blip(700, 0); rhod_title_load(); return; }
    int d = 0;
    if (kd & KEY_LEFT) d = -1; if (kd & KEY_RIGHT) d = 1;
    if (kd & KEY_TOUCH) { if (t.px < 64 && t.py >= 40 && t.py < 150) d = -1; else if (t.px >= 192 && t.py >= 40 && t.py < 150) d = 1; else if (t.py >= 174) { sfx_blip(700, 0); rhod_title_load(); return; } }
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
    u32 kd = rhod_kdown;
    if (rhod_load_t > 0) rhod_load_t--;
    int skip = rhod_load_t < 120 && (kd & (KEY_A | KEY_START | KEY_TOUCH));
    if (rhod_load_t <= 0 || skip) { sfx_blip(1400, 0); rhod_intro_begin(rhod_load_i); }
}
// Cinematic mission insert: the map is loaded and the camera starts high and wide, then glides down into the player's eyes
static void rhod_intro_begin(int i)
{
    const RhM *m = rhod_m(i); if (!m) return;
    rhod_intro_i = i; rhod_intro_t = 200; rhod_intro_dur = 200; rhod_setup(i); state = ST_INTRO; rhod_cur = i;
    rhod_art_idx = (u8)m->pad[0] < rArtN ? (int)(u8)m->pad[0] : 0;
    sfx_blip(1100, 0);
}
static void rhod_intro_step(void)
{
    u32 kd = rhod_kdown;
    if (rhod_intro_t > 0) rhod_intro_t--;
    int skip = rhod_intro_t < rhod_intro_dur - 12 && (kd & (KEY_A | KEY_B | KEY_START | KEY_TOUCH));
    if (rhod_intro_t <= 0 || skip) {
        const RhM *m = rhod_m(rhod_intro_i);
        pit = 0;   // the insert camera looks down; the player must start at eye level
        state = ST_PLAY; rhod_next(); say(m ? m->code : ""); rhod_obj_prev = rhod_obj; rhod_script_trig(0); sfx_blip(1400, 0);
    }
}
static void rhod_bind_default(void) { static const u8 dk[6] = { 5, 4, 0, 1, 2, 3 }; for (int i = 0; i < 6; i++) { rhod_kc[i] = dk[i]; rhod_kb[i] = rhod_btn_mask[dk[i]]; } }
static void rhod_bind_save(void)
{
    if (!saveOk || !remapPath[0]) return; FILE *f = fopen(remapPath, "wb"); if (!f) return; fwrite(rhod_kc, 1, 6, f); fclose(f);
}
static void rhod_bind_load(void)
{
    if (!remapPath[0]) return; FILE *f = fopen(remapPath, "rb"); if (!f) return; u8 b[6];
    if (fread(b, 1, 6, f) == 6) { int ok = 1; for (int i = 0; i < 6; i++) if (b[i] > 5) ok = 0; if (ok) for (int i = 0; i < 6; i++) { rhod_kc[i] = b[i]; rhod_kb[i] = rhod_btn_mask[b[i]]; } }
    fclose(f);
}
static void rhod_pause_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t);   // main already scanned keys this frame; scanning again would clear keysDown()
    if (rhod_remap) {
        if (kd & KEY_UP) { rhod_remap_sel = (rhod_remap_sel + 5) % 6; sfx_blip(700, 0); }
        if (kd & KEY_DOWN) { rhod_remap_sel = (rhod_remap_sel + 1) % 6; sfx_blip(700, 0); }
        int cyc = 0;
        if (kd & KEY_LEFT) cyc = -1; if (kd & KEY_RIGHT) cyc = 1; if (kd & KEY_A) cyc = 1;
        if (kd & KEY_X) { rhod_bind_default(); rhod_bind_save(); sfx_blip(900, 0); }
        if ((kd & KEY_TOUCH) && t.py >= 54 && t.py < 54 + 6 * 15) { int row = (t.py - 54) / 15; if (row >= 0 && row < 6) { rhod_remap_sel = row; cyc = 1; } }
        if (cyc) { int cur = rhod_kc[rhod_remap_sel], c = (cur + cyc + 6) % 6;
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
static void rhod_title_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t); rhod_title_t++;
    if (kd & (KEY_UP | KEY_L)) { rhod_sel = (rhod_sel + rhod_n - 1) % rhod_n; sfx_blip(700, 0); rhod_title_load(); }
    if (kd & (KEY_DOWN | KEY_R)) { rhod_sel = (rhod_sel + 1) % rhod_n; sfx_blip(700, 0); rhod_title_load(); }
    if (kd & KEY_SELECT) { rhod_diff = (rhod_diff + 1) % 3; sfx_blip(1000, 0); rhod_prof_save(); }
    if (kd & KEY_TOUCH) {
        if (t.py >= 37 && t.py < 46 && t.px >= 100) { rhod_diff = (rhod_diff + 1) % 3; sfx_blip(1000, 0); rhod_prof_save(); return; }
        if (t.py >= 179 && t.py < 191 && t.px >= 168 && t.px < 250) { if (rhod_sel < rhod_unlocked) { rhod_begin_load(rhod_sel); return; } }
        if (rhod_n && t.py >= 47 && t.py < 47 + 5 * 14) {
            int row = (t.py - 47) / 14, col = t.px >= 169 ? 2 : t.px >= 87 ? 1 : 0, idx = row * 3 + col;
            if (idx < rhod_n) { if (idx == rhod_sel && idx < rhod_unlocked) { rhod_begin_load(rhod_sel); return; } rhod_sel = idx; sfx_blip(700, 0); rhod_title_load(); }
        }
    }
    if ((kd & (KEY_A | KEY_START)) && rhod_sel < rhod_unlocked) { rhod_begin_load(rhod_sel); return; }
    if (state == ST_TITLE) yaw += 0.0035f;
}
static void rhod_debrief_step(void)
{
    u32 kd = rhod_kdown; touchPosition t; touchRead(&t); int win = state == ST_WIN;
    int actA = (kd & (KEY_A | KEY_START)) != 0, actB = (kd & KEY_B) != 0;
    if (kd & KEY_TOUCH) { if (t.px < 128) actB = 1; else actA = 1; }
    if (actB) { rhod_sel = rhod_cur; sfx_blip(700, 0); rhod_title_load(); return; }
    if (!actA) return;
    if (!win) { sfx_blip(1100, 0); rhod_begin_load(rhod_cur); return; }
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
    if (rhod_banner > 0) rhod_banner--; if (rhod_raise > 0) rhod_raise--; if (rhod_recoil > 0) rhod_recoil--;
    rhod_qte_t = 0;   // quick-time touch prompts are off for now
    if (reload > rhod_reload_t) rhod_reload_t = reload;
    if (rhod_melee > 0) { if (rhod_melee == 12) { float fxx = sinf(yaw), fzz = -cosf(yaw); int any = 0; for (int i = 0; i < nen; i++) { En *nn = &en[i]; if (!nn->alive) continue; float dx2 = nn->x - px, dz2 = nn->z - pz, d2 = sqrtf(dx2 * dx2 + dz2 * dz2); if (d2 < 2.6f && (dx2 * fxx + dz2 * fzz) / (d2 > 0.01f ? d2 : 1.0f) > 0.25f) { nn->st = 2; if (nn->cd < 20) nn->cd = 20; hurt_enemy(i, 60 + (int)(frand() * 30.0f)); any = 1; } } say(any ? "KNIFE KILL" : "KNIFE"); sfx_blip(1400, 1); } rhod_melee--; }
    rhod_time++; if (rhod_flash > 0) rhod_flash--; if (rhod_boom_t > 0) rhod_boom_t -= 1.0f;
    if (rhod_shake > 0) { rhod_shake -= 0.005f; if (rhod_shake < 0) rhod_shake = 0; }
    if (rhod_kick > 0) { float rk2 = rhod_kick < 0.0038f ? rhod_kick : 0.0038f; pit -= rk2; rhod_kick -= rk2; if (pit < -1.2f) pit = -1.2f; }   // recoil settles back down
    if (rhod_gr_cd > 0) rhod_gr_cd--; rhod_gr_on = 0;
    for (int g = 0; g < 4; g++) { if (!rhod_gr_live[g]) continue; rhod_gr_on = 1;
        float gx = rhod_gr[g].x, gz = rhod_gr[g].z, tx = px - gx, tz = pz - gz, tl = sqrtf(tx * tx + tz * tz);
        if (tl > 0.9f) { float nx2 = gx + tx / tl * 0.11f, nz2 = gz + tz / tl * 0.11f; if (!blocked(nx2, nz2, rhod_gr[g].y - 1.35f, 1.0f, 0.2f)) { rhod_gr[g].x = nx2; rhod_gr[g].z = nz2; gx = nx2; gz = nz2; } }
        rhod_gr[g].t -= 1.0f;
        if (rhod_gr[g].t <= 0) { rhod_gr_live[g] = 0; rhod_gr_on = 0; for (int g2 = 0; g2 < 4; g2++) if (rhod_gr_live[g2]) rhod_gr_on = 1;
            float pd = sqrtf((px - gx) * (px - gx) + (pz - gz) * (pz - gz)); rhod_blast(gx, gz, 4.0f, 45);
            if (pd < 5.5f) damage_player(pd < 2.0f ? 16 : pd < 3.6f ? 10 : 5); if (rhod_shake < 0.09f) rhod_shake = 0.09f; } }
    if (rhod_air_t > 0 && --rhod_air_t == 0) { rhod_blast(rhod_airx, rhod_airz, 12.0f, 55); say("AIR STRIKE"); rhod_next(); }
    if (rhod_obj != rhod_obj_prev) { rhod_obj_prev = rhod_obj; rhod_script_trig(1); }
    if (rhod_nobj > 0) rhod_script_trig(2);
    rhod_script_trig(5); if (rhod_kills > 0) rhod_script_trig(6); if (rhod_obj >= rhod_nobj) rhod_script_trig(7);
    if (!rhod_contact) { for (int ci = 0; ci < nen; ci++) if (en[ci].alive && en[ci].st) { rhod_contact = 1; rhod_script_trig(3); for (int wj = 0; wj < nen; wj++) { En *e2 = &en[wj]; if (!e2->alive || e2->st) continue; float ax = e2->x - px, az = e2->z - pz; if (ax * ax + az * az < 28 * 28) e2->st = 1; } break; } }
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
static void veh_draw(int v)
{
    float vx = vh_x[v], vy = vh_y[v], vz = vh_z[v], a = vh_yaw[v]; u16 oc = RGB15(11, 16, 8) | BIT(15), dk = RGB15(4, 6, 4) | BIT(15), gl = RGB15(6, 10, 13) | BIT(15);
    if (vh_t[v] == 0) {                                   // Land Rover: wheels, hull, cab, windscreen, spare wheel
        for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) veh_body(vx, vy, vz, a, sx * 0.82f, sz * 1.20f, 0.0f, 0.16f, 0.62f, 0.36f, dk);
        veh_body(vx, vy, vz, a, 0, 0, 0.52f, 0.84f, 0.52f, 1.92f, oc);
        veh_body(vx, vy, vz, a, 0, -0.35f, 1.04f, 0.80f, 0.52f, 0.98f, shade(oc, 24));
        veh_body(vx, vy, vz, a, 0, 1.05f, 1.02f, 0.70f, 0.34f, 0.42f, gl);
        veh_body(vx, vy, vz, a, 0, -1.98f, 0.70f, 0.14f, 0.62f, 0.34f, dk);
    } else if (vh_t[v] == 1) {                            // Alouette III: cabin, cockpit glass, tail boom, fin, skids, spinning rotor
        veh_body(vx, vy, vz, a, 0, 0, 0.52f, 0.64f, 1.02f, 1.22f, oc);
        veh_body(vx, vy, vz, a, 0, 1.02f, 0.86f, 0.52f, 0.62f, 0.42f, gl);
        veh_body(vx, vy, vz, a, 0, -2.55f, 1.10f, 0.12f, 0.18f, 1.95f, oc);
        veh_body(vx, vy, vz, a, 0, -4.35f, 1.10f, 0.05f, 0.86f, 0.26f, shade(oc, 26));
        for (int sx = -1; sx <= 1; sx += 2) veh_body(vx, vy, vz, a, sx * 0.66f, 0, 0.0f, 0.05f, 0.50f, 1.10f, dk);
        qbox(vx, vy + 1.72f, vz, 2.05f, 0.05f, 0.10f, frames * 0.9f, dk); qbox(vx, vy + 1.72f, vz, 0.10f, 0.05f, 2.05f, frames * 0.9f, dk);
    } else if (vh_t[v] == 3) {                            // horse with a mounted trooper (the rider is left out while the player is in the saddle)
        u16 hc = RGB15(13, 8, 4) | BIT(15), hd = RGB15(6, 4, 2) | BIT(15), bla = RGB15(11, 12, 6) | BIT(15), kh = RGB15(11, 15, 8) | BIT(15), sk = RGB15(24, 17, 12) | BIT(15);
        float g = sinf(frames * 0.55f) * (0.08f + 0.20f * fabsf(veh_spd) / 11.2f);
        veh_body(vx, vy, vz, a, 0, 0.0f, 0.92f, 0.33f, 0.46f, 0.86f, hc);          // barrel
        veh_body(vx, vy, vz, a, 0, -0.80f, 0.98f, 0.35f, 0.46f, 0.32f, hc);         // rump
        veh_body(vx, vy, vz, a, 0, 0.78f, 0.98f, 0.32f, 0.50f, 0.34f, hc);          // chest
        veh_body(vx, vy, vz, a, 0, 0.0f, 1.38f, 0.38f, 0.06f, 0.50f, bla);          // saddle blanket
        veh_body(vx, vy, vz, a, 0, 1.12f, 1.36f, 0.15f, 0.44f, 0.26f, hc);          // neck
        veh_body(vx, vy, vz, a, 0, 1.58f, 1.70f, 0.12f, 0.20f, 0.34f, hd);          // head
        veh_body(vx, vy, vz, a, 0, 1.06f, 1.76f, 0.04f, 0.20f, 0.30f, hd);          // mane
        veh_body(vx, vy, vz, a, 0, -1.14f, 1.00f, 0.05f, 0.56f, 0.07f, hd);         // tail
        for (int sx = -1; sx <= 1; sx += 2) {
            veh_body(vx, vy, vz, a, sx * 0.22f, 0.70f + (sx > 0 ? g : -g), 0.0f, 0.07f, 0.96f, 0.09f, hd);     // front legs swing in opposition
            veh_body(vx, vy, vz, a, sx * 0.22f, -0.72f + (sx > 0 ? -g : g), 0.0f, 0.075f, 0.98f, 0.10f, hd);  // hind legs
        }
        if (veh_in != v + 1) {                                // trooper in the saddle
            veh_body(vx, vy, vz, a, 0, -0.05f, 1.44f, 0.21f, 0.56f, 0.14f, kh);     // torso
            veh_body(vx, vy, vz, a, 0.28f, -0.05f, 1.48f, 0.07f, 0.42f, 0.09f, kh); veh_body(vx, vy, vz, a, -0.28f, -0.05f, 1.48f, 0.07f, 0.42f, 0.09f, kh);
            veh_body(vx, vy, vz, a, 0, 0.02f, 1.66f, 0.07f, 0.48f, 0.24f, kh);      // thighs
            veh_body(vx, vy, vz, a, 0, -0.05f, 2.00f, 0.12f, 0.22f, 0.12f, sk);     // head
            veh_body(vx, vy, vz, a, 0, -0.05f, 2.20f, 0.23f, 0.07f, 0.23f, shade(kh, 22));   // slouch hat
            veh_body(vx, vy, vz, a, 0.30f, 0.06f, 1.62f, 0.04f, 0.92f, 0.05f, dk);  // rifle
        }
    } else {                                              // river boat: hull, bow, gunwale, outboard motor
        veh_body(vx, vy, vz, a, 0, -0.2f, 0.0f, 0.62f, 0.40f, 1.95f, RGB15(7, 12, 9) | BIT(15));
        veh_body(vx, vy, vz, a, 0, 1.95f, 0.0f, 0.34f, 0.46f, 0.62f, RGB15(8, 14, 10) | BIT(15));
        veh_body(vx, vy, vz, a, 0, 0.0f, 0.40f, 0.68f, 0.08f, 2.15f, RGB15(12, 18, 12) | BIT(15));
        veh_body(vx, vy, vz, a, 0, -2.35f, 0.25f, 0.22f, 0.46f, 0.26f, dk);
    }
}
// static railway pieces: girder bridge span (13) or ballasted track (12) 6 m long; train wagon (14) and locomotive (15) standing on the line
static void rail_draw(int r)
{
    float x = rl_x[r], y = rl_y[r], z = rl_z[r], a = rl_yaw[r]; int t = rl_t[r];
    u16 bal = RGB15(12, 11, 9) | BIT(15), slp = RGB15(6, 4, 3) | BIT(15), stl = RGB15(17, 18, 19) | BIT(15), grd = RGB15(7, 9, 11) | BIT(15), dks = RGB15(4, 5, 6) | BIT(15);
    if (t <= 1) {
        float ry = y;
        if (t == 1) {                                      // girder bridge span under the rails
            veh_body(x, y, z, a, 0, 0, 0.0f, 1.85f, 0.34f, 3.0f, grd);
            for (int sx = -1; sx <= 1; sx += 2) { veh_body(x, y, z, a, sx * 1.76f, 0, 0.34f, 0.09f, 1.15f, 3.0f, dks); veh_body(x, y, z, a, sx * 1.76f, 0, 1.49f, 0.15f, 0.10f, 3.0f, grd); }
            ry = y + 0.34f;
        } else veh_body(x, y, z, a, 0, 0, 0.0f, 1.30f, 0.20f, 3.0f, bal);
        for (int i = 0; i < 7; i++) veh_body(x, ry, z, a, 0, -2.5f + i * 0.8333f, 0.06f, 0.95f, 0.22f, 0.17f, slp);       // sleepers (chunky: the DS w-buffer drops very thin boxes)
        for (int sx = -1; sx <= 1; sx += 2) veh_body(x, ry, z, a, sx * 0.56f, 0, 0.10f, 0.075f, 0.34f, 3.0f, stl);   // rails
    } else if (t == 2) {                                   // wagon: frame, body, roof, bogies, buffers
        veh_body(x, y, z, a, 0, 0, 0.10f, 1.15f, 0.18f, 2.70f, dks);
        veh_body(x, y, z, a, 0, 0, 0.28f, 1.18f, 1.32f, 2.60f, RGB15(8, 10, 8) | BIT(15));
        veh_body(x, y, z, a, 0, 0, 1.60f, 1.22f, 0.12f, 2.64f, RGB15(6, 8, 7) | BIT(15));
        for (int sz = -1; sz <= 1; sz += 2) for (int sx = -1; sx <= 1; sx += 2) veh_body(x, y, z, a, sx * 0.86f, sz * 1.85f, 0.0f, 0.14f, 0.36f, 0.34f, dks);
        veh_body(x, y, z, a, 0, -2.74f, 0.55f, 0.16f, 0.28f, 0.08f, dks); veh_body(x, y, z, a, 0, 2.74f, 0.55f, 0.16f, 0.28f, 0.08f, dks);
    } else {                                               // locomotive: frame, hood, cab, roof, funnel, buffer beam, bogies
        veh_body(x, y, z, a, 0, 0, 0.10f, 1.18f, 0.20f, 2.85f, dks);
        veh_body(x, y, z, a, 0, 0.75f, 0.30f, 1.10f, 1.15f, 1.75f, RGB15(6, 8, 8) | BIT(15));
        veh_body(x, y, z, a, 0, -1.70f, 0.30f, 1.14f, 1.95f, 0.95f, RGB15(8, 10, 10) | BIT(15));
        veh_body(x, y, z, a, 0, -1.70f, 2.25f, 1.20f, 0.10f, 1.05f, RGB15(4, 5, 5) | BIT(15));
        veh_body(x, y, z, a, 0, 0.55f, 1.45f, 0.16f, 0.42f, 0.16f, dks);
        veh_body(x, y, z, a, 0, 2.90f, 0.52f, 0.32f, 0.34f, 0.08f, stl);
        veh_body(x, y, z, a, 0, 2.86f, 0.26f, 0.98f, 0.26f, 0.06f, dks);
        for (int sz = -1; sz <= 1; sz += 2) for (int sx = -1; sx <= 1; sx += 2) veh_body(x, y, z, a, sx * 0.86f, sz * 1.95f, 0.0f, 14 * 0.01f, 0.34f, 0.36f, dks);
    }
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
            int v = veh_near; veh_in = v + 1; veh_spd = 0; veh_eye = vh_t[v] == 0 ? 0.24f : vh_t[v] == 1 ? -0.07f : vh_t[v] == 3 ? 0.62f : -0.32f;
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
        veh_in = 0; veh_eye = 0; veh_spd = 0; px = fx; pz = fz; py = floor_at(fx, fz, 50.0f, 0.4f); vy = 0; onground = 1; say("ON FOOT"); sfx_blip(800, 0); return;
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
// HUD drawing helpers: metal frames, round radar, vertical C.O.R.E.-style health and ammo tubes
static void hframe(int x, int y, int w, int h, u16 line) { rect(x, y, w, 1, line); rect(x, y + h - 1, w, 1, line); rect(x, y, 1, h, line); rect(x + w - 1, y, 1, h, line); }
static void disc(int cx, int cy, int r, u16 c) { for (int y = -r; y <= r; y++) { int w = (int)sqrtf((float)(r * r - y * y)); rect(cx - w, cy + y, w * 2 + 1, 1, c); } }
static void ringc(int cx, int cy, int r, u16 c)
{
    static float tc[96], ts[96]; static int ready;
    if (!ready) { for (int i = 0; i < 96; i++) { tc[i] = cosf(i * 6.2831853f / 96); ts[i] = sinf(i * 6.2831853f / 96); } ready = 1; }
    for (int i = 0; i < 96; i++) px2(cx + (int)(tc[i] * r + 0.5f), cy + (int)(ts[i] * r + 0.5f), c);
}
static void vtube(int x, int y, int w, int h, int v, int mx, u16 c) { rect(x, y, w, h, RGB15(1, 2, 2) | BIT(15)); if (mx > 0) { int f = h * (v < 0 ? 0 : v > mx ? mx : v) / mx; rect(x, y + h - f, w, f, c); rect(x + 1, y + h - f, 2, f, shade(c, 28)); } hframe(x - 1, y - 1, w + 2, h + 2, RGB15(9, 10, 8) | BIT(15)); }
// HUD icons drawn from pixels/rects: cartridge, crosshair, knife, reload arrows, aircraft
static void icon_bullet(int cx, int cy, u16 c, u16 tip)
{
    rect(cx - 2, cy - 11, 5, 2, tip); rect(cx - 4, cy - 9, 9, 2, tip); rect(cx - 5, cy - 7, 11, 2, tip);
    rect(cx - 6, cy - 5, 13, 12, c); rect(cx - 4, cy - 3, 2, 8, shade(c, 26)); rect(cx - 7, cy + 7, 15, 3, shade(c, 22));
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
    int r = 7;
    for (int i = 0; i < 24; i++) { float a = 3.35f + i * 0.105f; px2(cx + (int)(cosf(a) * r), cy + (int)(sinf(a) * r), c); }
    for (int i = 0; i < 24; i++) { float a = 0.20f + i * 0.105f; px2(cx + (int)(cosf(a) * r), cy + (int)(sinf(a) * r), c); }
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
    for (int y = y0; y <= y1; y++) { int dy = y - cy, half = (int)sqrtf((float)(r * r - dy * dy)); int a = x0 < cx - half ? cx - half : x0, b = x1 > cx + half ? cx + half : x1; if (b >= a) rect(a, y, b - a + 1, 1, c); }
}
static void hud_back(u16 panel, u16 gridc) { rect(0, 0, 256, 192, panel); for (int y = 24; y < 192; y += 16) rect(0, y, 256, 1, gridc); for (int x = 16; x < 256; x += 32) rect(x, 0, 1, 192, gridc); }
static void hflag(int x, int y, int w)
{
    int h = w / 2, bw = w / 3;
    rect(x, y, bw, h, RGB15(2, 17, 8) | BIT(15)); rect(x + bw, y, w - 2 * bw, h, RGB15(30, 30, 28) | BIT(15)); rect(x + 2 * bw, y, w - 2 * bw, h, RGB15(2, 17, 8) | BIT(15));
    if (h >= 9) { int cx = x + w / 2, cy = y + h / 2; rect(cx - 2, cy - 2, 4, 4, RGB15(31, 24, 4) | BIT(15)); rect(cx - 1, cy - 3, 2, 1, RGB15(31, 24, 4) | BIT(15)); px2(cx - 3, cy, RGB15(9, 6, 4) | BIT(15)); px2(cx - 3, cy + 1, RGB15(9, 6, 4) | BIT(15)); px2(cx + 3, cy, RGB15(9, 6, 4) | BIT(15)); px2(cx + 3, cy + 1, RGB15(9, 6, 4) | BIT(15)); }
}
static void rhod_hud(void)
{
    fbp = botb; char b[64], ls[9][31];
    const u16 gold = RGB15(26, 22, 8) | BIT(15), wh = RGB15(30, 30, 28) | BIT(15), gr = RGB15(17, 17, 15) | BIT(15), dim = RGB15(21, 21, 18) | BIT(15), red = RGB15(29, 6, 6) | BIT(15), grn = RGB15(12, 26, 10) | BIT(15), bgrn = RGB15(18, 31, 14) | BIT(15), org = RGB15(31, 17, 4) | BIT(15), metal = RGB15(17, 18, 13) | BIT(15), dmetal = RGB15(9, 10, 8) | BIT(15), panel = RGB15(4, 5, 4) | BIT(15), gridc = RGB15(3, 5, 3) | BIT(15);
    if (state == ST_TITLE) {
        // Designed mission-select panel: banner with flag and C Squadron shield, a 3 x 5 grid of operation plates
        // (number tab, padlock glyph for locked missions, highlight and arrow for the selected plate), a dossier
        // with a live mini-map of the selected mission and a DEPLOY button.
        const u16 plate = RGB15(7, 9, 7) | BIT(15), selbg = RGB15(12, 19, 11) | BIT(15), lkbg = RGB15(4, 5, 4) | BIT(15);
        const u16 steel = RGB15(13, 14, 11) | BIT(15), lkline = RGB15(9, 10, 8) | BIT(15), dkred = RGB15(13, 4, 4) | BIT(15);
        const u16 head = RGB15(6, 8, 6) | BIT(15), dhead = RGB15(3, 5, 4) | BIT(15), dgrid = RGB15(5, 10, 6) | BIT(15);
        rect(0, 0, 256, 192, panel);
        for (int d = -192; d < 256; d += 16) for (int y2 = 0; y2 < 192; y2++) { int x2 = d + y2; if ((unsigned)x2 < 256) px2(x2, y2, RGB15(5, 7, 5) | BIT(15)); }
        rect(0, 0, 256, 36, head); rect(0, 0, 256, 1, metal); rect(0, 35, 256, 1, metal); rect(0, 34, 256, 1, RGB15(3, 4, 3) | BIT(15));
        rect(40, 4, 162, 28, dhead); rect(40, 4, 162, 1, RGB15(9, 12, 9) | BIT(15)); rect(40, 31, 162, 1, RGB15(9, 12, 9) | BIT(15));
        hflag(6, 5, 28); rect(6, 21, 28, 1, metal); rect(6, 23, 9, 2, RGB15(2, 17, 8) | BIT(15)); rect(17, 23, 6, 2, wh); rect(25, 23, 9, 2, RGB15(2, 17, 8) | BIT(15));
        { int bx = 226, by = 5, bw = 24; rect(bx, by, bw, 20, RGB15(4, 10, 6) | BIT(15)); rect(bx, by, bw, 1, gold); rect(bx, by, 1, 20, gold); rect(bx + bw - 1, by, 1, 20, gold);
          for (int i = 0; i < 7; i++) { int w = bw - 2 - i * 3; if (w < 2) w = 2; rect(bx + (bw - w) / 2, by + 20 + i, w, 1, gold); }
          text(bx + 8, by + 4, "C", gold); rect(bx + 5, by + 14, 14, 1, bgrn); rect(bx + 8, by + 16, 8, 1, grn); }
        text(44, 6, "BATTLE FOR RHODESIA", gold);
        text(44, 17, "C SQUADRON", bgrn); text(128, 17, "1972-1980", dim);
        text(44, 26, "RHODESIAN BUSH WAR", gr);
        text(6, 38, "OPERATIONS", gr); sprintf(b, "DIFF %s (SEL)", rhod_diff_name[rhod_diff % 3]); text(252 - (int)strlen(b) * 8, 38, b, rhod_diff == 2 ? red : rhod_diff == 0 ? grn : gold); rect(6, 46, 244, 1, metal);
        for (int i = 0; i < rhod_n && i < 15; i++) {
            const RhM *m = rhod_m(i); if (!m) continue;
            int col = i % 3, row = i / 3, x = 5 + col * 82, y = 47 + row * 14, un = i < rhod_unlocked, on = i == rhod_sel;
            rect(x, y, 82, 13, on ? selbg : un ? plate : lkbg); hframe(x, y, 82, 13, on ? gold : un ? steel : lkline);
            { int cl = rhod_medal[i] > 0; rect(x + 2, y + 2, 2, 9, on ? bgrn : cl ? gold : un ? grn : dkred); }
            if (un) { sprintf(b, "%02d", i + 1); text(x + 5, y + 2, b, on ? bgrn : gr); }
            else { int lx = x + 5, ly = y + 2; rect(lx + 1, ly, 5, 1, dkred); rect(lx, ly + 1, 2, 3, dkred); rect(lx + 5, ly + 1, 2, 3, dkred); rect(lx, ly + 4, 7, 6, red); rect(lx + 3, ly + 6, 1, 2, lkbg); }
            { const char *cd = m->code; if (cd[0] == 'O' && cd[1] == 'P' && cd[2] == ' ') cd += 3; char nb[9]; int k = 0; for (; k < 7 && cd[k]; k++) nb[k] = cd[k]; nb[k] = 0; text(x + 23, y + 2, nb, on ? bgrn : rhod_medal[i] > 0 ? gold : un ? wh : dim); }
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
            int nl = rhod_wrapw(m->brief, 23, ls, 2); for (int i = 0; i < nl; i++) text(tx, 150 + i * 9, ls[i], wh);
        }
        rect(0, 177, 256, 1, metal); rect(0, 178, 256, 14, head);
        if (rhod_medal[rhod_sel] > 0) { sprintf(b, "BEST %d %s", rhod_best[rhod_sel], rhod_medal_name[rhod_medal[rhod_sel] & 3]); sfont(6, 184, b, gold); }
        else sfont(6, 184, "D-PAD/TAP: PICK", gr);
        if (rhod_sel < rhod_unlocked) { rect(168, 179, 82, 12, RGB15(8, 16, 9) | BIT(15)); rect(168, 179, 82, 1, bgrn); rect(168, 179, 1, 12, bgrn); rect(249, 179, 1, 12, bgrn); rect(168, 190, 82, 1, bgrn); rect(168, 179, 3, 12, bgrn); text(177, 181, "A: DEPLOY", wh); }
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
        if (m) { int nl = rhod_wrapw(m->brief, 15, ls, 3); for (int i = 0; i < nl; i++) text(tx, 54 + i * 10, ls[i], wh); }
        sfont(tx, 108, "OPERATION BRIEF", gr);
        { int pw2 = 112 * (140 - rhod_load_t) / 140; if (pw2 > 110) pw2 = 110; if (pw2 < 0) pw2 = 0; rect(tx, 144, 112, 10, RGB15(2, 4, 3) | BIT(15)); hframe(tx, 144, 112, 10, metal); rect(tx + 1, 145, pw2, 8, bgrn); }
        rect(6, 170, 244, 1, metal); text(8, 175, "A/START: SKIP", gr); text(176, 175, "MAP BELOW", dim);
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
            { char meta[48]; snprintf(meta, sizeof meta, "%s - %s", m->place, m->date); sfont(10, 40, meta, gr); }
            rect(8, 48, 240, 1, metal);
            if (rhod_arch_i < rhod_unlocked) { int nl = rhod_wrap(m->note, ls, 9); for (int i = 0; i < nl && 54 + i * 10 < 146; i++) text(10, 54 + i * 10, ls[i], wh); }
            else { int lx = 122, ly = 74; rect(lx + 3, ly, 10, 3, red); rect(lx, ly + 3, 4, 8, red); rect(lx + 9, ly + 3, 4, 8, red); rect(lx, ly + 8, 13, 10, red); rect(lx + 5, ly + 11, 3, 4, panel); sfont(104, 100, "LOCKED", red); sfont(58, 110, "CLEAR EARLIER OPERATIONS TO UNLOCK", gr); }
            sfont(6, 92, "<", dim); sfont(246, 92, ">", dim);
        }
        rect(6, 146, 244, 1, metal);
        sfont(8, 150, "FICTIONALISED HISTORY - NO ENDORSEMENT. RHODESIA WAS AN", dim);
        sfont(8, 158, "UNRECOGNISED WHITE-MINORITY STATE. ZIMBABWE INDEPENDENT 1980.", dim);
        sfont(8, 166, "CASUALTY CLAIMS ARE DISPUTED.", dim);
        sfont(8, 180, "LEFT/RIGHT: PAGE   B: BACK", gr); sfont(164, 180, "TAP SIDES: PAGE", gr);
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
        if (m) { text(10, 118, m->code, gold); text(10 + (int)strlen(m->code) * 8 + 10, 118, m->name, wh); sfont(10, 132, m->place, gr); sfont(252 - (int)strlen(m->date) * 4, 132, m->date, gr); }
        for (int i = 0; i < 3; i++) { int px2_ = 112 + i * 12, on = i == rhod_cm_panel; rect(px2_, 146, 8, 8, on ? gold : dmetal); hframe(px2_, 146, 8, 8, on ? gold : metal); }
        rect(6, 162, 244, 1, metal);
        sfont(8, 170, "A / TAP: NEXT PANEL", gr); sfont(156, 170, "START: SKIP", gr);
        { int pw = 200 * (rhod_cm_t > 90 ? 90 : rhod_cm_t) / 90; rect(28, 184, 200, 2, RGB15(9, 10, 8) | BIT(15)); rect(28, 184, pw, 2, bgrn); }
        return;
    }
    if (state == ST_WIN || state == ST_DEAD) {
        hud_back(panel, gridc); hframe(0, 0, 256, 192, metal); hframe(2, 2, 252, 188, RGB15(7, 8, 6) | BIT(15));
        int win = state == ST_WIN; const RhM *m = rhod_m(rhod_cur);
        rect(6, 6, 244, 16, win ? RGB15(8, 12, 7) | BIT(15) : RGB15(14, 5, 5) | BIT(15)); hframe(6, 6, 244, 16, win ? bgrn : red);
        text(12, 10, win ? "MISSION COMPLETE" : "KILLED IN ACTION", win ? bgrn : red); if (m) text(160, 10, m->code, gold);
        if (m) { text(8, 28, m->name, wh); text(8, 38, m->place, gr); int dx = 252 - (int)strlen(m->date) * 8; text(dx < 120 ? 120 : dx, 38, m->date, gr); }
        sprintf(b, "TIME %d:%02d", (rhod_time / 60) / 60, (rhod_time / 60) % 60); text(8, 52, b, wh);
        sprintf(b, "HOSTILES DOWN %d", rhod_kills); text(8, 62, b, wh);
        sprintf(b, "ACCURACY %d%%", rhod_shots ? rhod_hits * 100 / rhod_shots : 0); text(8, 72, b, wh);
        sprintf(b, "BONUS %d", rhod_bonus); text(8, 82, b, gold); sprintf(b, "SCORE %d", score); text(120, 82, b, gold);
        if (win) { u16 mc = rhod_run_medal == 3 ? gold : rhod_run_medal == 2 ? RGB15(24, 24, 24) | BIT(15) : RGB15(26, 13, 6) | BIT(15);
            sprintf(b, "MEDAL %s", rhod_medal_name[rhod_run_medal & 3]); text(8, 92, b, mc);
            if (rhod_newbest) text(120, 92, "NEW BEST!", gold); else { sprintf(b, "BEST %d", rhod_best[rhod_cur >= 0 && rhod_cur < 15 ? rhod_cur : 0]); text(120, 92, b, gr); }
            rect(222, 44, 12, 8, mc); rect(224, 52, 8, 4, mc); disc(228, 64, 10, mc); disc(228, 64, 6, RGB15(10, 12, 8) | BIT(15)); }
        text(8, 104, "HISTORICAL NOTE", gr);
        if (m) { int nl = rhod_wrap(m->note, ls, 7); for (int i = 0; i < nl && 114 + i * 10 < 170; i++) text(8, 114 + i * 10, ls[i], dim); }
        rect(6, 172, 244, 1, metal);
        if (win) text(8, 176, rhod_cur + 1 < rhod_n ? "A NEXT MISSION   B MISSIONS" : "A TITLE   B MISSIONS", bgrn);
        else text(8, 176, "A RETRY   B MISSIONS", bgrn);
        text(8, 184, "TAP LEFT: BACK TAP RIGHT: NEXT", gr); return;
    }
    if (state == ST_INTRO) {
        const RhM *m = rhod_m(rhod_intro_i);
        hud_back(panel, gridc); hframe(0, 0, 256, 192, metal); hframe(2, 2, 252, 188, RGB15(7, 8, 6) | BIT(15));
        rect(6, 6, 244, 16, RGB15(8, 12, 7) | BIT(15)); hframe(6, 6, 244, 16, gold);
        if (m) { text(12, 10, m->code, gold); text(12 + (int)strlen(m->code) * 8 + 12, 10, m->name, wh); text(8, 30, m->place, gr); text(252 - (int)strlen(m->date) * 8, 30, m->date, gr); }
        rect(6, 42, 244, 1, metal);
        { const char *line = "GET READY."; int foes = 0;
          if (m) { for (int i = 0; i < 12 && i < m->pad[1]; i++) { const RhS *s = rhod_s(i); if (s && s->trig == 0 && s->text[0]) { line = s->text; break; } }
              { const Ent *es = (const Ent *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx)); for (int i = 0; i < m->nent; i++) if (es[i].type <= 3) foes++; } }
          text(8, 50, "COMMAND // RADIO", gold);
          int nl = rhod_wrapw(line, 28, ls, 3), show = (rhod_intro_dur - rhod_intro_t) / 2, cnt = 0;
          for (int i = 0; i < nl; i++) { char tmp[31]; int L = (int)strlen(ls[i]); for (int k = 0; k < L && k < 30; k++) tmp[k] = (cnt + k < show) ? ls[i][k] : ' '; tmp[L] = 0; text(12, 64 + i * 11, tmp, wh); cnt += L; }
          sprintf(b, "OBJECTIVES %d", m ? m->nobj : 0); text(8, 112, b, gr); sprintf(b, "HOSTILES %d", foes); text(120, 112, b, gr);
          text(8, 128, "DIFFICULTY", gr); text(108, 128, rhod_diff_name[rhod_diff % 3], rhod_diff == 2 ? red : rhod_diff == 0 ? grn : gold);
          sfont(8, 146, "STYLUS OR HOLD AIM + D-PAD: LOOK   R: FIRE", dim); sfont(8, 156, "A: RELOAD  B: USE  Y: KNIFE  X: SWITCH GUN  START: PAUSE", dim);
        }
        rect(6, 170, 244, 1, metal); text(8, 175, "A/START: SKIP", gr); text(168, 175, "INSERTING...", ((frames >> 4) & 1) ? bgrn : gr);
        { int pw = 200 * (rhod_intro_dur - rhod_intro_t) / (rhod_intro_dur ? rhod_intro_dur : 1); rect(28, 186, 200, 2, RGB15(9, 10, 8) | BIT(15)); rect(28, 186, pw, 2, bgrn); }
        return;
    }
    const RhM *m = rhod_m(rhod_cur); const RhO *o = rhod_o(rhod_obj);
    hud_back(panel, gridc); hframe(0, 0, 256, 192, metal);
    { int alertN = 0; for (int i = 0; i < nen; i++) if (en[i].alive && en[i].st) alertN++;
      float dist = 0; if (o) { float dx = px - o->x / 8.0f, dz = pz - o->z / 8.0f; dist = sqrtf(dx * dx + dz * dz); }
      char cntb[20]; sprintf(cntb, "%d/%d %dM", rhod_obj + 1, rhod_nobj, (int)(dist + 0.5f)); int cw = swidth(cntb);
      // zone 1: slim objective bar, one small-font line, never clipped or wrapped
      rect(4, 2, 248, 14, RGB15(2, 5, 3) | BIT(15)); hframe(4, 2, 248, 14, metal); rect(4, 2, 3, 14, gold);
      { const char *ot = o ? o->text : ""; int mx = (244 - cw - 10) / 4, L = (int)strlen(ot); if (L > mx) L = mx; char ob[64]; int k = 0; for (; k < L && k < 60; k++) ob[k] = ot[k]; while (k > 0 && ob[k - 1] == ' ') k--; ob[k] = 0; sfont(11, 6, ob, wh); }
      sfont(250 - cw, 6, cntb, gold);
      // zone 2: weapon plates with gun silhouettes; the mission code is printed once, top right
      { int sl[2] = { rhod_w0, rhod_w1 }, ns = rhod_w1 == rhod_w0 ? 1 : 2;
        for (int s = 0; s < ns; s++) { int w = 78, x = 4 + s * 82, y = 19, on = wsel == sl[s]; rect(x, y, w, 14, on ? RGB15(8, 13, 8) | BIT(15) : dmetal); hframe(x, y, w, 14, on ? bgrn : metal); if (on) rect(x, y, 3, 14, bgrn);
          gun_icon(x + 7, y + 3, sl[s], on ? bgrn : gr); if (sl[s] < nw) sfont(x + 36, y + 5, W[sl[s]].name, on ? bgrn : gr); } }
      if (m) sfont(252 - (int)strlen(m->code) * 4, 24, m->code, gold);
      // zone 3: big touch buttons with icons and a pressed glow
      { u16 fb = rhod_pf ? RGB15(14, 25, 11) | BIT(15) : dmetal; rect(4, 42, 56, 78, fb); hframe(4, 42, 56, 78, rhod_pf ? bgrn : metal); if (rhod_pf) hframe(5, 43, 54, 76, grn);
        disc(32, 70, 18, rhod_pf ? RGB15(18, 30, 14) | BIT(15) : RGB15(6, 10, 6) | BIT(15)); ringc(32, 70, 18, rhod_pf ? bgrn : grn);
        icon_bullet(32, 66, rhod_pf ? wh : bgrn, rhod_pf ? gold : grn); sfont(24, 104, "FIRE", rhod_pf ? wh : bgrn); }
      { u16 kb = rhod_pk ? RGB15(14, 25, 11) | BIT(15) : dmetal; rect(4, 124, 56, 34, kb); hframe(4, 124, 56, 34, rhod_pk ? bgrn : metal);
        icon_knife(31, 136, rhod_pk ? wh : wh, rhod_pk ? gold : gr); sfont(20, 149, "KNIFE", rhod_pk ? gold : wh); }
      { u16 ab = rhod_pa ? RGB15(14, 25, 11) | BIT(15) : dmetal; rect(196, 42, 56, 56, ab); hframe(196, 42, 56, 56, rhod_pa ? bgrn : metal);
        icon_cross(224, 62, 11, rhod_pa ? wh : bgrn); sfont(218, 84, "AIM", rhod_pa ? gold : bgrn); }
      { u16 rb = rhod_pr ? RGB15(14, 25, 11) | BIT(15) : reload > 0 ? RGB15(10, 18, 9) | BIT(15) : dmetal; rect(196, 102, 56, 56, rb); hframe(196, 102, 56, 56, rhod_pr || reload > 0 ? bgrn : metal);
        icon_reload(224, 122, reload > 0 ? bgrn : gr); sfont(210, 140, "RELOAD", reload > 0 ? bgrn : gr); sfont(214, 148, "X/TAP", dim); }
      // pipes: HP green / amber / red; ammo amber below a quarter, red when empty
      { int hr = maxhp ? hp * 100 / maxhp : 0; u16 hc = hr > 50 ? RGB15(10, 28, 8) | BIT(15) : hr > 25 ? gold : red;
        rect(62, 42, 16, 98, dmetal); hframe(62, 42, 16, 98, metal); sfont(65, 45, "HP", hr > 25 ? grn : red);
        vtube(65, 56, 10, 64, hp, maxhp ? maxhp : 1, hc); sprintf(b, "%d", hp < 0 ? 0 : hp); text(63, 124, b, hr > 25 ? wh : red); }
      { int mm = W[wsel].mag ? W[wsel].mag : 1, low = mag[wsel] * 4 < mm, empt = mag[wsel] <= 0; u16 ac = empt ? red : low ? gold : org;
        rect(170, 42, 24, 98, dmetal); hframe(170, 42, 24, 98, metal); sfont(175, 45, "AMMO", low ? gold : org);
        vtube(176, 56, 12, 54, mag[wsel], mm, ac); sprintf(b, "%d", mag[wsel]); text(172, 114, b, empt ? red : low ? gold : wh); rect(171, 126, 22, 1, metal);
        sfont(172, 129, "RES", gr); sprintf(b, "%d", res[wsel]); sfont(172, 137, b, gr); }
      // centre radar (kept)
      { int cx = 128, cy = 92, rr = 36; float k = rr / 40.0f;
        disc(cx, cy, rr, RGB15(2, 5, 2) | BIT(15)); ringc(cx, cy, rr, grn); ringc(cx, cy, rr / 2, RGB15(6, 12, 7) | BIT(15));
        rect(cx - rr, cy, rr * 2 + 1, 1, RGB15(5, 10, 6) | BIT(15)); rect(cx, cy - rr, 1, rr * 2 + 1, RGB15(5, 10, 6) | BIT(15));
        float sw = rhod_time * 0.05f; for (int i = 3; i < rr; i += 2) px2(cx + (int)(cosf(sw) * i), cy + (int)(sinf(sw) * i), RGB15(10, 22, 10) | BIT(15));
        for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->y1 <= 0.3f) continue; float bx0 = (c->x0 - px) * k, bx1 = (c->x1 - px) * k, bz0 = (c->z0 - pz) * k, bz1 = (c->z1 - pz) * k; if (bx1 < -rr || bx0 > rr || bz1 < -rr || bz0 > rr) continue; mapclip(cx, cy, rr - 1, cx + (int)bx0, cy + (int)bz0, cx + (int)bx1, cy + (int)bz1, c->y1 > 2.0f ? RGB15(6, 13, 7) | BIT(15) : RGB15(9, 17, 9) | BIT(15)); }
        for (int i = 0; i < rhod_nobj; i++) { const RhO *oo = rhod_o(i); if (!oo) continue; float dx = oo->x / 8.0f - px, dz = oo->z / 8.0f - pz; if (dx * dx + dz * dz > 40 * 40) continue; int ox = cx + (int)(dx * k), oz = cy + (int)(dz * k); u16 c = i < rhod_obj ? gr : i == rhod_obj ? (((frames >> 4) & 1) ? gold : wh) : dim; rect(ox - 1, oz - 1, 3, 3, c); }
        for (int i = 0; i < npk; i++) if (!pk[i].taken) { float dx = pk[i].x - px, dz = pk[i].z - pz; if (dx * dx + dz * dz > 40 * 40) continue; rect(cx + (int)(dx * k), cy + (int)(dz * k), 2, 2, pk[i].type == 5 ? bgrn : RGB15(8, 18, 30) | BIT(15)); }
        for (int v = 0; v < veh_n; v++) if (veh_in != v + 1) { float dx = vh_x[v] - px, dz = vh_z[v] - pz; if (dx * dx + dz * dz > 40 * 40) continue; int ox = cx + (int)(dx * k), oz = cy + (int)(dz * k); hframe(ox - 2, oz - 2, 5, 5, RGB15(12, 28, 30) | BIT(15)); }
        for (int i = 0; i < nen; i++) if (en[i].alive) { float dx = en[i].x - px, dz = en[i].z - pz; if (dx * dx + dz * dz > 40 * 40) continue; int ex = cx + (int)(dx * k), ez = cy + (int)(dz * k); rect(ex - 1, ez - 1, en[i].st ? 3 : 2, en[i].st ? 3 : 2, en[i].st ? RGB15(31, 7, 7) | BIT(15) : RGB15(18, 6, 6) | BIT(15)); }
        rect(cx - 1, cy - 1, 3, 3, wh); for (int i = 1; i < 6; i++) px2(cx + (int)(sinf(yaw) * i), cy - (int)(cosf(yaw) * i), i > 3 ? RGB15(18, 18, 16) | BIT(15) : wh); }
      // under the radar: state, score, the objective action or the last message
      { const char *st = rhod_stealth ? (alertN ? "ALERT" : "STEALTH") : (alertN ? "CONTACT" : "CLEAR"); u16 sc2 = alertN ? red : (rhod_stealth ? grn : gr);
        rect(94, 132, 4, 5, sc2); sfont(101, 132, st, sc2); }
      if (state == ST_PLAY && veh_in) { int vt = vh_t[veh_in - 1]; rect(62, 142, 132, 18, RGB15(4, 7, 4) | BIT(15)); hframe(62, 142, 132, 18, ((frames >> 4) & 1) ? gold : bgrn); sprintf(b, "%s  B: %s", veh_name[vt], vt == 3 ? "DISMOUNT" : "EXIT"); sfont(62 + (132 - swidth(b)) / 2, 148, b, gold); }
      else if (state == ST_PLAY && veh_near >= 0) { int vt = vh_t[veh_near]; rect(62, 142, 132, 18, RGB15(4, 7, 4) | BIT(15)); hframe(62, 142, 132, 18, ((frames >> 4) & 1) ? gold : bgrn); sprintf(b, vt == 3 ? "A: MOUNT  HORSE" : "A: DRIVE  %s", veh_name[vt]); sfont(62 + (132 - swidth(b)) / 2, 148, b, bgrn); }
      else if (o && (o->kind == 1 || o->kind == 2)) { int need = o->hold > 0 ? o->hold * 6 : 60; float rr = o->radius / 8.0f + 0.5f; float dx = px - o->x / 8.0f, dz = pz - o->z / 8.0f; int near = dx * dx + dz * dz <= rr * rr;
        sfont(66, 144, near ? (o->kind == 1 ? "HOLD B: PLANT" : "HOLD B: MARK") : "MOVE TO MARKER", near && rhod_hold ? gold : gr); bar(66, 154, 60, rhod_hold, need, gold); }
      else if (msgt > 0) { char mb[40]; int k = 0; for (; k < 40 && msg[k]; k++) mb[k] = msg[k]; while (k > 0 && mb[k - 1] == ' ') k--; mb[k] = 0; sfont(66, 146, mb, gold); }
      // zone 4: context bar with an aircraft icon; greyed with no strikes, lit and pulsing when ready, orange when inbound
      { int on = rhod_strikes > 0, inb = rhod_air_t > 0; rect(64, 168, 128, 20, on ? RGB15(7, 9, 5) | BIT(15) : dmetal);
        hframe(64, 168, 128, 20, inb ? RGB15(31, 14, 6) | BIT(15) : on ? (((frames >> 4) & 1) ? gold : bgrn) : metal);
        icon_plane(79, 178, inb ? RGB15(31, 16, 6) | BIT(15) : on ? gold : RGB15(8, 9, 8) | BIT(15));
        if (inb) { sfont(94, 171, "INBOUND", ((frames >> 2) & 1) ? RGB15(31, 16, 6) | BIT(15) : gold); sfont(94, 179, "AIRCRAFT ON CALL", dim); }
        else if (on) { sprintf(b, "AIRSTRIKE x%d", rhod_strikes); sfont(94, 174, b, ((frames >> 4) & 1) ? gold : wh); }
        else sfont(94, 174, "NO AIR SUPPORT", dim); }
      sprintf(b, "KILLS %d", rhod_kills); sfont(198, 170, b, dim); sprintf(b, "SCORE %d", score); sfont(198, 180, b, dim);
    }
    if (rhod_gr_on) { rect(88, 127, 80, 11, RGB15(16, 4, 4) | BIT(15)); hframe(88, 127, 80, 11, ((frames >> 2) & 1) ? red : gold); sfont(100, 130, "GRENADE!", ((frames >> 2) & 1) ? gold : red); }
    if (rhod_qte_t > 0 && state == ST_PLAY) {                              // quick-time touch prompt over the radar
        int cx = 128, cy = 94, pul = ((frames >> 2) & 7) < 4;
        disc(cx, cy, 32, RGB15(2, 4, 3) | BIT(15)); ringc(cx, cy, 32, pul ? gold : bgrn); ringc(cx, cy, pul ? 22 : 26, bgrn); ringc(cx, cy, 12, gold); disc(cx, cy, pul ? 6 : 9, gold);
        { const char *ql = rhod_qte_stage == 0 ? "TAP: DIVE!" : "TAP: MARK!"; int qw = swidth(ql); rect(cx - qw / 2 - 4, cy + 36, qw + 8, 11, RGB15(3, 5, 3) | BIT(15)); hframe(cx - qw / 2 - 4, cy + 36, qw + 8, 11, gold); sfont(cx - qw / 2, cy + 39, ql, wh); }
        rect(cx - 30, cy + 50, 60, 4, RGB15(6, 8, 6) | BIT(15)); rect(cx - 30, cy + 50, 60 * (rhod_qte_t > 150 ? 150 : rhod_qte_t) / 150, 4, rhod_qte_t > 45 ? gold : red);
    }
    if (rhod_rt > 0) { int nl = rhod_wrapw(rhod_rtext, 28, ls, 2); rect(4, 138, 248, 30, panel); hframe(4, 138, 248, 30, gold); text(8, 141, rhod_who_name[rhod_rwho & 3], gold); for (int i = 0; i < nl; i++) text(12, 150 + i * 9, ls[i], wh); }
    if (rhod_pause == 0 && rhod_banner > 0 && rhod_banner_s[0]) { int L = (int)strlen(rhod_banner_s), bx = 128 - L * 4 - 6; rect(bx, 38, L * 8 + 12, 14, RGB15(3, 5, 3) | BIT(15)); hframe(bx, 38, L * 8 + 12, 14, gold); text(bx + 6, 41, rhod_banner_s, gold); }
    if (rhod_pause) {
        rect(24, 32, 208, 142, RGB15(3, 5, 3) | BIT(15)); hframe(24, 32, 208, 142, bgrn); hframe(26, 34, 204, 138, metal);
        if (rhod_remap) {
            text(100, 40, "CONTROLS", bgrn);
            for (int i = 0; i < 6; i++) { int y = 56 + i * 15; if (i == rhod_remap_sel) { rect(36, y - 2, 184, 12, RGB15(10, 14, 9) | BIT(15)); rect(36, y - 2, 3, 12, bgrn); }
                sprintf(b, "%s  < %s >", rhod_act_name[i], rhod_btn_name[rhod_kc[i]]); text(48, y, b, i == rhod_remap_sel ? bgrn : wh); }
            text(34, 152, "UP/DOWN ACTION  L/R CHANGE", gr); text(34, 161, "A CHANGE  B DONE  X DEFAULTS", gr);
        } else {
            text(110, 40, "PAUSED", bgrn);
            const char *rows[4] = { "RESUME", "CONTROLS", "RESTART MISSION", "MISSION SELECT" };
            for (int i = 0; i < 4; i++) { int y = 56 + i * 15; if (i == rhod_pause_sel) { rect(38, y - 2, 180, 12, RGB15(10, 14, 9) | BIT(15)); rect(38, y - 2, 3, 12, bgrn); } text(50, y, rows[i], i == rhod_pause_sel ? bgrn : wh); }
            sprintf(b, "%s AIM  %s FIRE  %s LOAD", rhod_btn_name[rhod_kc[1]], rhod_btn_name[rhod_kc[0]], rhod_btn_name[rhod_kc[2]]); text(38, 124, b, dim);
            sprintf(b, "%s GUN  %s USE  %s KNIFE", rhod_btn_name[rhod_kc[4]], rhod_btn_name[rhod_kc[3]], rhod_btn_name[rhod_kc[5]]); text(38, 132, b, dim);
            text(44, 144, "A SELECT  B RESUME  TAP ROW", gr);
        }
    }
}

// ---------------------------------------------------------------- 3D first-person rifle and fallen soldiers (camera / world space, metres)
static void gbox(float x0, float y0, float z0, float x1, float y1, float z1, u16 col)    // shaded box in camera space (X right, Y up, -Z forward)
{
    v16 ax = floattov16(x0 * SC), bx = floattov16(x1 * SC), ay = floattov16(y0 * SC), by = floattov16(y1 * SC), az = floattov16(z0 * SC), bz = floattov16(z1 * SC);
    glColor(shade(col, 30)); glVertex3v16(ax, by, az); glVertex3v16(bx, by, az); glVertex3v16(bx, by, bz); glVertex3v16(ax, by, bz);
    glColor(col); glVertex3v16(ax, ay, bz); glVertex3v16(bx, ay, bz); glVertex3v16(bx, by, bz); glVertex3v16(ax, by, bz);
    glColor(shade(col, 22)); glVertex3v16(bx, ay, az); glVertex3v16(ax, ay, az); glVertex3v16(ax, by, az); glVertex3v16(bx, by, az);
    glColor(shade(col, 20)); glVertex3v16(ax, ay, az); glVertex3v16(ax, ay, bz); glVertex3v16(ax, by, bz); glVertex3v16(ax, by, az);
    glColor(shade(col, 26)); glVertex3v16(bx, ay, bz); glVertex3v16(bx, ay, az); glVertex3v16(bx, by, az); glVertex3v16(bx, by, bz);
}
static void draw_gun(void)    // FN FAL-pattern rifle held in both hands: stock, receiver, grip, magazine, handguard, barrel, sights, hands and sleeves
{
    float ads = rhod_ads / 100.0f, rld = reload > 0 ? sinf((1.0f - reload / (float)(rhod_reload_t ? rhod_reload_t : 1)) * 3.14159f) : 0;
    float mel = rhod_melee > 0 ? sinf((18 - rhod_melee) / 18.0f * 3.14159f) : 0, wb = (1.0f - ads) * (onground ? 1.0f : 0.3f);
    float ox = -0.132f * ads + sinf(bob) * 0.006f * wb - mel * 0.15f + rld * 0.02f;
    float oy = 0.046f * ads + cosf(bob * 0.5f) * 0.004f * wb - (rhod_raise > 0 ? rhod_raise / 20.0f * 0.24f : 0.0f) + rhod_recoil * 0.0012f - rld * 0.16f;
    float oz = rhod_recoil * 0.0026f - mel * 0.04f;
    u16 wood = RGB15(13, 8, 4) | BIT(15), wood2 = RGB15(10, 6, 3) | BIT(15), stl = RGB15(7, 8, 9) | BIT(15), stl2 = RGB15(11, 12, 13) | BIT(15), skin = RGB15(25, 18, 13) | BIT(15), olv = RGB15(11, 13, 7) | BIT(15);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS);
#define GB(x0, y0, z0, x1, y1, z1, c) gbox(x0 + ox, y0 + oy, z0 + oz, x1 + ox, y1 + oy, z1 + oz, c)
    GB(0.135f, -0.250f, -0.38f, 0.215f, -0.170f, -0.14f, wood);       // butt stock
    GB(0.105f, -0.190f, -0.62f, 0.200f, -0.120f, -0.38f, stl);        // receiver
    GB(0.120f, -0.275f, -0.455f, 0.170f, -0.190f, -0.40f, wood2);     // pistol grip
    GB(0.110f, -0.300f, -0.585f, 0.170f, -0.190f, -0.515f, stl2);     // magazine
    GB(0.098f, -0.180f, -0.82f, 0.190f, -0.120f, -0.62f, wood);       // handguard
    GB(0.122f, -0.160f, -1.04f, 0.152f, -0.135f, -0.82f, stl2);       // barrel
    GB(0.126f, -0.135f, -1.00f, 0.148f, -0.095f, -0.97f, stl);        // front sight
    GB(0.128f, -0.120f, -0.54f, 0.158f, -0.078f, -0.44f, stl2);       // carry handle
    GB(0.118f, -0.240f, -0.445f, 0.176f, -0.185f, -0.395f, skin);     // right hand on the grip
    GB(0.150f, -0.300f, -0.34f, 0.210f, -0.220f, -0.22f, olv);        // right sleeve
    GB(0.100f, -0.230f, -0.76f, 0.185f, -0.175f, -0.68f, skin);       // left hand under the handguard
    GB(0.135f, -0.330f, -0.62f, 0.225f, -0.245f, -0.44f, olv);        // left sleeve
#undef GB
    if (cdw > 0 && reload == 0 && rhod_raise == 0 && rhod_melee == 0) {      // muzzle flash at the barrel tip
        float k = cdw > 3 ? 1.0f : (float)cdw / 3.0f, mx = 0.137f + ox, my = -0.148f + oy, mz = -1.05f + oz;
        gbox(mx - 0.04f * k, my - 0.035f * k, mz - 0.12f, mx + 0.04f * k, my + 0.035f * k, mz + 0.02f, RGB15(31, 26, 10) | BIT(15));
        gbox(mx - 0.018f * k, my - 0.018f * k, mz - 0.16f, mx + 0.018f * k, my + 0.018f * k, mz - 0.02f, RGB15(31, 31, 24) | BIT(15));
    }
    glEnd();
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
static u16 sky_now(void)                                    // a day cycle only when the rules ask for one
{
    if (!ruleDay) return sky0;
    float ph = (float)(frames % (ruleDay * 60)) / (float)(ruleDay * 60), day = 0.5f + 0.5f * cosf(ph * 6.2831853f), k = 0.3f + 0.7f * day;
    return RGB15((int)((sky0 & 31) * k), (int)(((sky0 >> 5) & 31) * k), (int)(((sky0 >> 10) & 31) * k)) | BIT(15);
}
static void blob_shadow(float x, float y, float z, float r, u16 c)     // flat dark ground ellipse under a figure
{
    float ax[9], az[9]; for (int i = 0; i <= 8; i++) { float a = i * 0.785398f; ax[i] = x + cosf(a) * r; az[i] = z + sinf(a) * r; }
    for (int i = 0; i < 8; i++) { glColor(c); glVertex3v16(floattov16(x * SC), floattov16(y * SC), floattov16(z * SC)); glVertex3v16(floattov16(ax[i] * SC), floattov16(y * SC), floattov16(az[i] * SC)); glVertex3v16(floattov16(ax[i + 1] * SC), floattov16(y * SC), floattov16(az[i + 1] * SC)); }
}
static void rhod_track_init(void)    // worn dirt track: from the mission start along the objective points
{
    if (trk_cur == rhod_cur) return; trk_cur = rhod_cur; trk_n = 0;
    const RhM *m = rhod_m(rhod_cur); if (!m) return;
    trk[trk_n][0] = m->sx / 8.0f; trk[trk_n][1] = m->sz / 8.0f; trk_n++;
    const RhO *oo = (const RhO *)((const u8 *)(m + 1) + (unsigned)m->nbox * sizeof(Bx) + (unsigned)m->nent * sizeof(Ent));
    for (int i = 0; i < m->nobj && trk_n < 4; i++) { trk[trk_n][0] = oo[i].x / 8.0f; trk[trk_n][1] = oo[i].z / 8.0f; trk_n++; }
}
static int rhod_on_track(float x, float z)
{
    for (int i = 0; i + 1 < trk_n; i++) { float ax = trk[i][0], az = trk[i][1], bx = trk[i + 1][0], bz = trk[i + 1][1], dx = bx - ax, dz = bz - az, l2 = dx * dx + dz * dz; if (l2 < 0.01f) continue;
        float t = ((x - ax) * dx + (z - az) * dz) / l2; if (t < 0) t = 0; if (t > 1) t = 1; float qx = ax + dx * t - x, qz = az + dz * t - z; if (qx * qx + qz * qz < 1.2f) return 1; }
    return 0;
}
static void rhod_scatter_init(void)    // grass tufts, stones and bushes, placed once per mission away from buildings and the track
{
    if (sc_cur == rhod_cur) return; sc_cur = rhod_cur; sc_n = 0; rhod_track_init();
    const RhM *m = rhod_m(rhod_cur); if (!m) return; float sx0 = m->sx / 8.0f, sz0 = m->sz / 8.0f;
    for (int i = 0; i < 120; i++) { unsigned hh = (unsigned)(i * 2654435761u + 12345u); hh ^= hh >> 13; hh *= 0x5bd1e995u; hh ^= hh >> 15;
        float x = ((hh & 1023) / 1023.0f - 0.5f) * 112.0f, z = (((hh >> 10) & 1023) / 1023.0f - 0.5f) * 112.0f; int t = (int)((hh >> 20) & 7); int ty = t < 4 ? 0 : t < 6 ? 1 : 2;
        float dx = x - sx0, dz = z - sz0; if (dx * dx + dz * dz < 9.0f) continue;
        int in = 0; for (int b = 0; b < nb; b++) { const Cb *c = &cb[b]; if (c->y1 < 0.6f) continue; if (x > c->x0 - 0.5f && x < c->x1 + 0.5f && z > c->z0 - 0.5f && z < c->z1 + 0.5f) { in = 1; break; } }
        if (in) continue; if (ty != 1 && rhod_on_track(x, z)) continue;
        sc_x[sc_n] = x; sc_z[sc_n] = z; sc_t[sc_n] = (u8)ty; sc_s[sc_n] = 0.7f + (((hh >> 24) & 15) / 15.0f) * 0.6f; sc_n++;
    }
}
static void render(void)
{
    u16 skyc = sky_now(); glClearColor(0, 0, 0, 31); if (mode == M_RHOD) { for (int e = 0; e < 8; e++) if (rhod_hitk[e] > 0) rhod_hitk[e]--; if (rhod_cur >= 0) { rhod_track_init(); rhod_scatter_init(); } } glClearColor(skyc & 31, (skyc >> 5) & 31, (skyc >> 10) & 31, 31); glClearPolyID(63); glClearDepth(0x7FFF);
    if (mode == M_RHOD) { glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(64.0f - rhod_ads * 0.20f, 256.0f / 192.0f, 0.01f, 12.0f);
        glEnable(GL_FOG); glFogColor(skyc & 31, (skyc >> 5) & 31, (skyc >> 10) & 31, 31); glFogShift(12); glFogOffset(0);
        for (int fi = 0; fi < 32; fi++) { int fd = fi < 9 ? 0 : (fi - 9) * 5; if (fd > 127) fd = 127; glFogDensity(fi, fd); } }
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
        glEnd(); glBindTexture(0, 0); glFlush(0); return;
    }
    if (mode == M_RHOD && state != ST_PLAY && state != ST_INTRO) {   // pre-rendered art screen: title, loading card and debrief show the 2D artwork full screen
        rhod_art_tex(rhod_art_idx);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glEnable(GL_TEXTURE_2D); glBindTexture(0, tArt); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        glBegin(GL_QUADS); glColor(RGB15(31, 31, 31) | BIT(15));
        glTexCoord2t16(inttot16(0), inttot16(0)); glVertex3v16(floattov16(-0.0945f), floattov16(0.0708f), floattov16(-0.1f));
        glTexCoord2t16(inttot16(256), inttot16(0)); glVertex3v16(floattov16(0.0945f), floattov16(0.0708f), floattov16(-0.1f));
        glTexCoord2t16(inttot16(256), inttot16(192)); glVertex3v16(floattov16(0.0945f), floattov16(-0.0708f), floattov16(-0.1f));
        glTexCoord2t16(inttot16(0), inttot16(192)); glVertex3v16(floattov16(-0.0945f), floattov16(-0.0708f), floattov16(-0.1f));
        glEnd(); glBindTexture(0, 0); glFlush(0); return;
    }
    if (mode == M_RHOD) {                                        // banded sky: fog colour at the horizon, deep blue at the top; drawn first, far plane
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_FOG); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        int sr = skyc & 31, sg = (skyc >> 5) & 31, sb = (skyc >> 10) & 31; const float SZ = -11.8f; const int NB = 8;
        glBegin(GL_QUADS);
        for (int b = 0; b < NB; b++) { float t0 = -1.0f + 2.0f * b / NB, t1 = -1.0f + 2.0f * (b + 1) / NB, k = (float)b / (NB - 1);
            float rr = sr * (1.0f - 0.45f * k), gg = sg * (1.0f - 0.22f * k) + 2.0f * k, bb = sb + (31.0f - sb) * 0.22f * k;
            if (rr > 31) rr = 31; if (gg > 31) gg = 31; if (bb > 31) bb = 31;
            glColor(RGB15((int)rr, (int)gg, (int)bb) | BIT(15));
            glVertex3v16(floattov16(-9.5f), floattov16(t0 * 8.5f), floattov16(SZ)); glVertex3v16(floattov16(9.5f), floattov16(t0 * 8.5f), floattov16(SZ));
            glVertex3v16(floattov16(9.5f), floattov16(t1 * 8.5f), floattov16(SZ)); glVertex3v16(floattov16(-9.5f), floattov16(t1 * 8.5f), floattov16(SZ)); }
        glEnd(); glEnable(GL_FOG);
    }
    int hide = (mode == M_RHOD && state != ST_PLAY) || (mode == M_RHOD && rhod_cut_t > 0);
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pit), sp = sinf(pit); float ex = px, ey = py + EYE + (mode == M_RHOD ? veh_eye : 0.0f), ez = pz;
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
    if (mode == M_RHOD && state == ST_INTRO) {                   // cinematic insert: wide high shot glides down into the first-person view
        float pr = 1.0f - (float)rhod_intro_t / (float)(rhod_intro_dur ? rhod_intro_dur : 1); if (pr < 0) pr = 0; if (pr > 1) pr = 1;
        float sm = pr * pr * (3.0f - 2.0f * pr), sf = 1.0f - sm;
        ex = px + cosf(yaw) * 7.0f * sf - sinf(yaw) * 16.0f * sf; ez = pz + sinf(yaw) * 7.0f * sf + cosf(yaw) * 16.0f * sf;
        ey = py + EYE + 12.5f * sf; float yw0 = yaw + 0.5f * sf; pit = -0.62f * sf;
        cy = cosf(yw0); sy = sinf(yw0); cp = cosf(pit); sp = sinf(pit); fx = sy * cp; fy = sp; fz = -cy * cp;
    }
    if (mode == M_RHOD && rhod_shake > 0.001f) { ex += sinf(frames * 2.3f) * rhod_shake; ey += cosf(frames * 3.1f) * rhod_shake * 0.7f; }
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
    if (mode == M_RHOD && rTexN > 0) {                          // pre-rendered look: tiled ground + every box with its tileable 64x64 texture
        int gt = ((H->ground >> 5) & 31) > (H->ground & 31) ? 4 : 3; if (gt >= rTexN) gt = 0;
        int et = gt == 3 ? 4 : 3; if (et >= rTexN) et = gt; int trk_t = 3 < rTexN ? 3 : 0;   // base ground, patch ground, packed-earth track
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
        const float TL = 6.0f; int ix = (int)floorf(px / TL), iz = (int)floorf(pz / TL);
        for (int pass = 0; pass < 3; pass++) { glBindTexture(0, rTexT[pass == 0 ? gt : pass == 1 ? et : trk_t]); glBegin(GL_QUADS);
            for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) { int tx2 = ix + i, tz2 = iz + j;
                float tcx = tx2 * TL + TL * 0.5f, tcz = tz2 * TL + TL * 0.5f, tdx = tcx - px, tdz = tcz - pz;
                if (tdx * fx + tdz * fz < -TL * 0.75f) continue;               // tile is behind the camera
                unsigned hh = (unsigned)(tx2 * 73856093u) ^ (unsigned)(tz2 * 19349663u); hh ^= hh >> 13; hh *= 0x5bd1e995u; hh ^= hh >> 15;
                float x0 = tx2 * TL, z0 = tz2 * TL, x1 = x0 + TL, z1 = z0 + TL;
                int md = rhod_on_track(tcx, tcz) ? 2 : ((hh & 15) < 4 ? 1 : 0); if (md != pass) continue;
                glColor(md == 2 ? RGB15(28, 26, 22) | BIT(15) : ((hh >> 5) & 3) == 0 ? RGB15(24, 25, 22) | BIT(15) : RGB15(27, 27, 25) | BIT(15));
                glTexCoord2t16(inttot16(0), inttot16(0)); glVertex3v16(floattov16(x0 * SC), floattov16(0.02f), floattov16(z0 * SC));
                glTexCoord2t16(inttot16(0), inttot16(64)); glVertex3v16(floattov16(x0 * SC), floattov16(0.02f), floattov16(z1 * SC));
                glTexCoord2t16(inttot16(64), inttot16(64)); glVertex3v16(floattov16(x1 * SC), floattov16(0.02f), floattov16(z1 * SC));
                glTexCoord2t16(inttot16(64), inttot16(0)); glVertex3v16(floattov16(x1 * SC), floattov16(0.02f), floattov16(z0 * SC)); }
            glEnd(); }
        glColor(RGB15(31, 31, 31) | BIT(15));
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(1));
        for (int t = 0; t < rTexN && t < 8; t++) { glBindTexture(0, rTexT[t]); glBegin(GL_QUADS); glColor(RGB15(31, 31, 31) | BIT(15));
            for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (c->tex != t) continue;
                float dx = (c->x0 + c->x1) * .5f - px, dz = (c->z0 + c->z1) * .5f - pz; float rr = (c->x1 - c->x0 + c->z1 - c->z0) * .5f, dd = dx * dx + dz * dz;
                if (dd > 95 * 95) continue; if (dd > rr * rr && dx * fx + dz * fz < -rr * 0.7f) continue;
                for (int f = 0; f < 5; f++) { if (c->ramp && f == 0) continue;
                    for (int k = 0; k < 4; k++) { int cx = FC[f][k][0], cyk = FC[f][k][1], cz = FC[f][k][2]; int tu, tv;
                        if (f == 0) { tu = 512 + (int)((cx ? c->x1 : c->x0) * 10.6667f); tv = 512 + (int)((cz ? c->z1 : c->z0) * 10.6667f); }
                        else { float hv = (f == 1 || f == 2) ? (cx ? c->x1 : c->x0) : (cz ? c->z1 : c->z0); float yy = cyk ? c->y1 : c->y0; tu = 512 + (int)(hv * 10.6667f); tv = (int)((c->y1 - yy) * 10.6667f); }
                        glTexCoord2t16(inttot16(tu), inttot16(tv)); glVertex3v16(c->X[cx], c->Y[cyk], c->Z[cz]); } }
            } glEnd(); }
        glBindTexture(0, 0);
    } else {
        glBegin(GL_QUADS);                                           // ground and horizon
        float G = (H->half / 8.0f + 200) * SC; v16 g = floattov16(G > 7.9f ? 7.9f : G);
        v16 gy = tLand ? floattov16(-0.012f) : 0; glColor(groundc); glVertex3v16(-g, gy, -g); glVertex3v16(-g, gy, g); glVertex3v16(g, gy, g); glVertex3v16(g, gy, -g);
        for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; float dx = (c->x0 + c->x1) * .5f - px, dz = (c->z0 + c->z1) * .5f - pz; float rr = (c->x1 - c->x0 + c->z1 - c->z0) * .5f; float dd = dx * dx + dz * dz; if (dd > 95 * 95) continue; if (dd > rr * rr && dx * fx + dz * fz < -rr * 0.7f) continue; draw_cb(c, 0); }
        glEnd();
    }
    if (mode == M_RHOD) {                                        // 3D ridge hills, 3D trees and rocks, grass tufts as camera-facing quads
        glDisable(GL_TEXTURE_2D); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBegin(GL_QUADS);
        for (int k = 0; k < 24; k++) { float a0 = k * 0.2617994f, a1 = (k + 1) * 0.2617994f; unsigned hh = (unsigned)(k * 2654435761u); hh ^= hh >> 15; hh *= 0x2c1b3c6du; hh ^= hh >> 12;
            float h0 = 6.0f + (hh & 7) + ((hh >> 4) & 3) * 1.8f, h1 = 6.0f + ((hh >> 8) & 7) + ((hh >> 12) & 3) * 1.8f;
            float s0 = sinf(a0), c0 = cosf(a0), s1 = sinf(a1), c1 = cosf(a1); const float R0 = 86.0f, R1 = 74.0f, R2 = 63.0f;
            glColor(RGB15(8, 11, 7) | BIT(15));                       // lower slope, dark earth
            glVertex3v16(floattov16((s0 * R0) * SC), floattov16(-2.0f * SC), floattov16((-c0 * R0) * SC));
            glVertex3v16(floattov16((s1 * R0) * SC), floattov16(-2.0f * SC), floattov16((-c1 * R0) * SC));
            glVertex3v16(floattov16((s1 * R1) * SC), floattov16(h1 * 0.55f * SC), floattov16((-c1 * R1) * SC));
            glVertex3v16(floattov16((s0 * R1) * SC), floattov16(h0 * 0.55f * SC), floattov16((-c0 * R1) * SC));
            glColor(k & 1 ? RGB15(11, 15, 9) | BIT(15) : RGB15(9, 13, 8) | BIT(15));   // upper slope, scrub
            glVertex3v16(floattov16((s0 * R1) * SC), floattov16(h0 * 0.55f * SC), floattov16((-c0 * R1) * SC));
            glVertex3v16(floattov16((s1 * R1) * SC), floattov16(h1 * 0.55f * SC), floattov16((-c1 * R1) * SC));
            glVertex3v16(floattov16((s1 * R2) * SC), floattov16(h1 * SC), floattov16((-c1 * R2) * SC));
            glVertex3v16(floattov16((s0 * R2) * SC), floattov16(h0 * SC), floattov16((-c0 * R2) * SC)); }
        for (int i = 0; i < sc_n; i++) { float ddx = sc_x[i] - px, ddz = sc_z[i] - pz, d2 = ddx * ddx + ddz * ddz; if (d2 > 40.0f * 40.0f) continue; if (ddx * fx + ddz * fz < -6.0f && d2 > 12.0f) continue;
            float x = sc_x[i], z = sc_z[i], s = sc_s[i], k = 1.0f - sqrtf(d2) / 48.0f; if (k < 0.25f) k = 0.25f;
            int st = sc_t[i];
            if (st == 2) {                                        // acacia-like tree: trunk and two canopy blocks
                qbox(x, 0.03f, z, 0.10f * s, 1.75f * s, 0.10f * s, 0.2f + i, RGB15(9, 6, 3) | BIT(15));
                qbox(x, 1.55f * s, z, 0.95f * s, 0.55f * s, 0.95f * s, 0.5f + i * 0.3f, RGB15(7, 12, 5) | BIT(15));
                qbox(x, 2.05f * s, z, 0.62f * s, 0.48f * s, 0.62f * s, 0.8f + i * 0.2f, RGB15(10, 15, 6) | BIT(15));
                continue; }
            if (st == 1) {                                        // rock: two stacked granite blocks
                qbox(x, 0.03f, z, 0.34f * s, 0.30f * s, 0.27f * s, 0.4f + i * 0.2f, RGB15(15, 14, 13) | BIT(15));
                qbox(x + 0.10f * s, 0.30f * s, z - 0.05f * s, 0.21f * s, 0.22f * s, 0.17f * s, 0.9f + i * 0.2f, RGB15(19, 18, 16) | BIT(15));
                continue; }
            float w = 0.26f * s, h = 0.44f * s;
            glColor(shade(RGB15(18, 16, 6) | BIT(15), (int)(30 * k)));
            float tw = w * 0.28f, xl = x - cy * w, zl = z - sy * w, xr = x + cy * w, zr = z + sy * w, txl = x - cy * tw, tzl = z - sy * tw, txr = x + cy * tw, tzr = z + sy * tw;
            glVertex3v16(floattov16(xl * SC), floattov16(0.03f), floattov16(zl * SC)); glVertex3v16(floattov16(xr * SC), floattov16(0.03f), floattov16(zr * SC));
            glVertex3v16(floattov16(txr * SC), floattov16(h * SC), floattov16(tzr * SC)); glVertex3v16(floattov16(txl * SC), floattov16(h * SC), floattov16(tzl * SC)); }
        glEnd(); glColor(RGB15(31, 31, 31) | BIT(15)); glEnable(GL_TEXTURE_2D);
    }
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
    if (mode == M_RHOD) {                                        // dark blob shadows: enemies and pickups are grounded
        glDisable(GL_TEXTURE_2D); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1)); glBegin(GL_TRIANGLES);
        u16 shc = RGB15(3, 2, 1) | BIT(15);
        for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue; float dx = n->x - px, dz = n->z - pz; if (dx * dx + dz * dz > 80 * 80) continue; float sc = ET[n->type].scale / 100.0f; if (sc < 0.6f) sc = 0.6f; blob_shadow(n->x, n->y + 0.035f, n->z, 0.52f * sc, shc); }
        for (int i = 0; i < npk; i++) { const Pk *k = &pk[i]; if (k->taken) continue; blob_shadow(k->x, 0.035f, k->z, 0.34f, shc); }
        for (int v = 0; v < veh_n; v++) { if (v == veh_in - 1) continue; blob_shadow(vh_x[v], vh_y[v] + 0.05f, vh_z[v], vh_t[v] == 0 ? 1.85f : vh_t[v] == 3 ? 1.05f : 1.7f, shc); }
        for (int r = 0; r < rail_n; r++) if (rl_t[r] >= 2) blob_shadow(rl_x[r], rl_y[r] + 0.05f, rl_z[r], 3.0f, shc);
        glEnd(); glEnable(GL_TEXTURE_2D);
    }
    glBindTexture(0, 0);   // untextured figures, gun and HUD quads (disable would drop the world textures on this driver)
    glBegin(GL_QUADS);
    if (mode == M_RHOD) for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (n->alive || !n->dt) continue; float ddx = n->x - px, ddz = n->z - pz; if (ddx * ddx + ddz * ddz > 60 * 60) continue; corpse(n); }
    for (int i = 0; i < nen; i++) { const En *n = &en[i]; if (!n->alive) continue; const Et *t = &ET[n->type]; float dx = n->x - px, dz = n->z - pz; if (dx * dx + dz * dz > 65 * 65) continue; if (dx * fx + dz * fz < -3) continue; u16 col = n->hurt > 0 ? RGB15(31, 28, 20) | BIT(15) : t->col | BIT(15); person(n->x, n->y, n->z, n->yaw, t->scale / 100.0f, col, RGB15(24, 18, 14) | BIT(15), n->anim, n->burst > 0 ? 1.4f : n->st ? 0.9f : 0.0f); }
    for (int i = 0; i < npk; i++) { const Pk *k = &pk[i]; if (k->taken) continue; float a = frames * 0.07f + i; u16 c = k->type == 4 ? RGB15(31, 27, 6) | BIT(15) : k->type == 5 ? RGB15(8, 28, 8) | BIT(15) : k->type == 6 ? RGB15(8, 16, 28) | BIT(15) : RGB15(28, 20, 8) | BIT(15); float bo = sinf(frames * 0.05f + i) * 0.15f; qbox(k->x, k->y + bo, k->z, 0.38f, 0.76f, 0.38f, a, c); qbox(k->x, k->y + bo + 0.19f, k->z, 0.38f, 0.38f, 0.38f, a + 0.78f, shade(c, 28)); }
    for (int i = 0; i < ne0; i++) if (E0[i].type == 8) person(E0[i].x / 8.0f, floor_at(E0[i].x / 8.0f, E0[i].z / 8.0f, 20, .4f), E0[i].z / 8.0f, 0.5f + i, 1, RGB15(10, 16, 24) | BIT(15), RGB15(24, 18, 14) | BIT(15), 0, 0);
    if (tp) person(px, py, pz, yaw, 1, RGB15(8, 14, 26) | BIT(15), RGB15(26, 20, 16) | BIT(15), bob, 0);
    if (mode == M_RHOD) { for (int r = 0; r < rail_n; r++) { float dx = rl_x[r] - px, dz = rl_z[r] - pz; if (dx * dx + dz * dz > 95 * 95) continue; rail_draw(r); } for (int v = 0; v < veh_n; v++) { if (v == veh_in - 1) continue; float dx = vh_x[v] - px, dz = vh_z[v] - pz; if (dx * dx + dz * dz > 80 * 80) continue; veh_draw(v); } }
    if (mode != M_SAND && (H->ex || H->ez)) { float a = frames * 0.03f; qbox(H->ex / 8.0f, floor_at(H->ex / 8.0f, H->ez / 8.0f, 20, 1), H->ez / 8.0f, 1.6f, 0.15f, 1.6f, a, RGB15(10, 28, 10) | BIT(15)); }
    if (mode == M_RHOD) for (int e = 0; e < 8; e++) if (rhod_hitk[e] > 0) { float k = rhod_hitk[e] / 9.0f, rr = rhod_hitc[e] ? 0.06f + 0.07f * (1 - k) : 0.10f + 0.26f * (1 - k), hh = rhod_hitc[e] ? rr : 0.16f + 0.36f * (1 - k);
        u16 pc = rhod_hitc[e] ? RGB15(31, 28, 12) | BIT(15) : RGB15(23, 17, 11) | BIT(15); float x = rhod_hitx[e], y = rhod_hity[e] + hh * 0.5f, z = rhod_hitz[e]; float xl = x - cy * rr, zl = z - sy * rr, xr = x + cy * rr, zr = z + sy * rr;
        glColor(shade(pc, (int)(8 + 24 * k))); glVertex3v16(floattov16(xl * SC), floattov16((y - hh * 0.5f) * SC), floattov16(zl * SC)); glVertex3v16(floattov16(xr * SC), floattov16((y - hh * 0.5f) * SC), floattov16(zr * SC)); glVertex3v16(floattov16(xr * SC), floattov16((y + hh * 0.5f) * SC), floattov16(zr * SC)); glVertex3v16(floattov16(xl * SC), floattov16((y + hh * 0.5f) * SC), floattov16(zl * SC)); }
    if (mode == M_RHOD && rhod_boom_t > 0) { float k = 1.0f - rhod_boom_t / 30.0f; if (k < 0) k = 0; if (k > 1) k = 1; float r = rhod_br * (0.35f + 0.65f * k), h = rhod_br * (1.2f - 0.7f * k); if (h < 0.6f) h = 0.6f; u16 fc = k < 0.4f ? RGB15(31, 26, 10) | BIT(15) : k < 0.7f ? RGB15(31, 14, 5) | BIT(15) : RGB15(14, 14, 14) | BIT(15); qbox(rhod_bx, 0.1f, rhod_bz, r * 0.6f, h, r * 0.6f, frames * 0.05f, fc); qbox(rhod_bx, 0.1f, rhod_bz, r, h * 0.35f, r, -frames * 0.03f, shade(fc, 24)); }
    if (mode == M_RHOD && state == ST_PLAY) for (int g = 0; g < 4; g++) if (rhod_gr_live[g]) { u16 gc2 = ((frames >> 2) & 1) ? RGB15(31, 10, 4) | BIT(15) : RGB15(31, 26, 8) | BIT(15); qbox(rhod_gr[g].x, rhod_gr[g].y - 1.36f, rhod_gr[g].z, 0.17f, 0.17f, 0.17f, frames * 0.25f, gc2); }
    glEnd();
    // viewmodel + HUD in camera space
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2)); glBegin(GL_QUADS);
    if (!tp && mode != M_SAND && nw && !hide && mode != M_RHOD) { float rc = cdw > 0 ? 0.004f : 0; float gx = 0.036f, gy = -0.04f, gz = -0.12f + rc; u16 gc = RGB15(6, 6, 7) | BIT(15); overlay_quad(gx - .004f, gy, gx + .004f, gy + .026f, gc); glColor(shade(gc, 28)); glVertex3v16(floattov16(gx - .004f), floattov16(gy + .026f), floattov16(gz)); glVertex3v16(floattov16(gx + .004f), floattov16(gy + .026f), floattov16(gz)); glVertex3v16(floattov16(gx + .004f), floattov16(gy + .026f), floattov16(gz - .05f)); glVertex3v16(floattov16(gx - .004f), floattov16(gy + .026f), floattov16(gz - .05f)); }
    if (!hide) { u16 cc = hitm ? RGB15(31, 8, 8) | BIT(15) : RGB15(28, 31, 28) | BIT(15); float o = 0.004f - rhod_ads * 0.000015f + rhod_recoil * 0.00028f, l = 0.008f, w = 0.0008f; overlay_quad(-o - l, -w, -o, w, cc); overlay_quad(o, -w, o + l, w, cc); overlay_quad(-w, o, w, o + l, cc); overlay_quad(-w, -o - l, w, -o, cc); }
    if (mode != M_SAND && !hide) { float hw = 0.07f * hp / (maxhp ? maxhp : 1); overlay_quad(-0.088f, -0.066f, -0.088f + 0.07f, -0.062f, RGB15(6, 2, 2) | BIT(15)); overlay_quad(-0.088f, -0.066f, -0.088f + hw, -0.062f, RGB15(26, 5, 5) | BIT(15)); if (maxsh) { float sw = 0.07f * sh / maxsh; overlay_quad(-0.088f, -0.060f, -0.088f + sw, -0.057f, RGB15(8, 18, 28) | BIT(15)); } }
    else if (!hide) for (int i = 0; i < hp; i++) overlay_quad(-0.088f + i * 0.011f, -0.066f, -0.080f + i * 0.011f, -0.058f, RGB15(28, 6, 6) | BIT(15));
    glEnd();
    if (mode == M_RHOD && !tp && rhod_cut_t == 0) draw_gun();
    if (hurtf > 0) { glPolyFmt(POLY_ALPHA(6 + hurtf / 2) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); u16 rv = RGB15(31, 0, 0) | BIT(15);
        if (mode == M_RHOD) { overlay_quad(-0.1f, 0.070f, 0.1f, 0.1f, rv); overlay_quad(-0.1f, -0.1f, 0.1f, -0.070f, rv); overlay_quad(-0.1f, -0.1f, -0.064f, 0.1f, rv); overlay_quad(0.064f, -0.1f, 0.1f, 0.1f, rv); }
        else overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, rv); glEnd(); }
    if (mode == M_RHOD && rhod_flash > 0) { glPolyFmt(POLY_ALPHA(rhod_flash) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); overlay_quad(-0.1f, -0.1f, 0.1f, 0.1f, RGB15(31, 22, 8) | BIT(15)); glEnd(); }
    if (mode == M_RHOD && state == ST_INTRO) { glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(3)); glBegin(GL_QUADS); overlay_quad(-0.097f, 0.052f, 0.097f, 0.073f, RGB15(0, 0, 0) | BIT(15)); overlay_quad(-0.097f, -0.073f, 0.097f, -0.052f, RGB15(0, 0, 0) | BIT(15)); glEnd(); }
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
    { int k = 0; for (; k < 250 && savePath[k]; k++) remapPath[k] = savePath[k]; remapPath[k] = 0; char *d = strrchr(remapPath, '.'); if (d) strcpy(d, ".remap"); rhod_bind_load(); }
    { int k = 0; for (; k < 250 && savePath[k]; k++) profPath[k] = savePath[k]; profPath[k] = 0; char *d = strrchr(profPath, '.'); if (d) strcpy(d, ".prof"); rhod_prof_load(); }
    if (!tLand && mode != M_RHOD) { glEnable(GL_TEXTURE_2D); tLand = up_tex(default_land(groundc), 64, 64); glBindTexture(0, 0); useTex = 1; }   // no ASET land: built-in tiled floor
    if (mode == M_RHOD) {                                      // C Squadron: upload the pre-rendered art tiles and sprites once
        glEnable(GL_TEXTURE_2D);
        for (int i = 0; i < rTexN && i < 8; i++) { const u8 *pt = seq_blob(rTexP, i); if (pt) rTexT[i] = up_pt(pt, 64, 64, 0); }
        glBindTexture(0, 0); tArt = 0; rhod_art_loaded = -1;
    }
    if (mode == M_RHOD) rhod_title_load(); else new_game(); snd_master(70);
    for (;;)
    {
        snd_input(); frames++; sfx_tick();
        if (mode == M_RHOD) {
            if (state == ST_TITLE) rhod_title_step();
            else if (state == ST_COMIC) rhod_comic_step();
            else if (state == ST_ARCH) rhod_arch_step();
            else if (state == ST_LOAD) rhod_load_step();
            else if (state == ST_INTRO) rhod_intro_step();
            else if (state != ST_PLAY) rhod_debrief_step();
            else {
                if (rhod_kdown & KEY_START) { rhod_pause = !rhod_pause; rhod_pause_sel = 0; rhod_remap = 0; sfx_blip(rhod_pause ? 800 : 900, 0); }
                else if (rhod_pause) rhod_pause_step();
                else { step_player(); if (!state && !inv.open) { if (mode == M_RHOD) veh_step(); if (!(mode == M_RHOD && rhod_cut_t > 0)) step_enemies(); rhod_update(); } }
            }
            rhod_hud();
        } else { step_player(); if (!state && !inv.open) step_enemies(); hud_bottom(); }   // the bag pauses the fight, not just the player
        render(); scanKeys(); { u32 hh = keysHeld(); rhod_kdown = hh & ~rhod_kprev; rhod_kprev = hh; } swiWaitForVBlank(); dmaCopy(botb, botv, sizeof botb);   // sample late in the frame: X/Y come from the ARM7 and are fresh by then
    }
}
