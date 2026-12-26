/* NO ONE CAN STOP MR. DOMINO 2 - fan sequel (owner's personal project, NOTAREAL Game Studio).
 * PlayStation (PSn00bSDK), built on the DOMINO RUN engine (games_source/domino_run_psx).
 * Seven stages, five characters, SLOW/FAST speed, run the loop, lay a continuous line of
 * dominoes, steer them onto TRICK pads, dodge the crowd, jump obstacles, grab domino crates -
 * and stay ahead of the chain.  Integer / fixed point only (no FPU on the PS1).
 * 1 m = 128 units, 4096 = 1.0, 4096 = 360 deg.
 * Stage themes 2-7 follow docs/MR_DOMINO_2_PLAN.md (proposals until the owner picks). */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <psxgpu.h>
#include <psxgte.h>
#include <psxapi.h>
#include <psxpad.h>
#include <psxspu.h>
#include <inline_c.h>
#include <hwregs_c.h>
#include "notareal_psx.h"
#include "sintab.h"
#include "track.h"
#include "sounds.h"

#define SW 320
#define SH 240
#define OT_LEN 512
#define PKT_LEN (110 * 1024)
#define MU 128                      /* units per metre */
#define NEARZ 40
#define FOG0 (12 * MU)
#define FOG1 (27 * MU)
#define VIEWD (27 * MU)

/* PSn00bSDK GTE load macros read memory through a pointer but don't declare it,
   so GCC may not have stored a local struct yet: force the stores first. */
#define BARRIER() __asm__ volatile("" ::: "memory")
static inline int SIN(int a) { return SINTAB[a & 4095]; }
static inline int COS(int a) { return SINTAB[(a + 1024) & 4095]; }
static uint32_t rng = 12345;
static int rnd(int n) { rng = rng * 1103515245 + 12345; return (int)((rng >> 16) % (unsigned)n); }

/* ------------------------------------------------------------ display */
typedef struct { DISPENV disp; DRAWENV draw; uint32_t ot[OT_LEN]; uint8_t p[PKT_LEN]; } DB;
static DB db[2];
static int dba;
static uint8_t *nextpri, *pktend;
static int prim_overflow;
extern const uint32_t nr_splash[];

static void init_display(void) {
    SetDefDispEnv(&db[0].disp, 0, 0, SW, SH);
    SetDefDrawEnv(&db[0].draw, 0, 240, SW, SH);
    SetDefDispEnv(&db[1].disp, 0, 240, SW, SH);
    SetDefDrawEnv(&db[1].draw, 0, 0, SW, SH);
    for (int i = 0; i < 2; i++) { setRGB0(&db[i].draw, 200, 196, 186); db[i].draw.isbg = 1; db[i].draw.dtd = 1; }
    dba = 0; nextpri = db[0].p; pktend = db[0].p + PKT_LEN - 64;
    ClearOTagR(db[0].ot, OT_LEN); ClearOTagR(db[1].ot, OT_LEN);
    PutDrawEnv(&db[0].draw);
}
static void flip(void) {
    DrawSync(0);
    VSync(0);
    PutDispEnv(&db[dba].disp);
    PutDrawEnv(&db[dba].draw);
    SetDispMask(1);
    DrawOTag(db[dba].ot + OT_LEN - 1);
    dba ^= 1;
    nextpri = db[dba].p; pktend = db[dba].p + PKT_LEN - 64;
    ClearOTagR(db[dba].ot, OT_LEN);
}
static inline int room(int n) { if (nextpri + n >= pktend) { prim_overflow = 1; return 0; } return 1; }

/* ------------------------------------------------------------ camera / GTE */
static int camx, camy, camz, camyaw;
static int fwdx, fwdz;               /* camera forward (4096) for culling */
static int fogr = 200, fogg = 196, fogb = 186;
static const int PITCH_S = 1731, PITCH_C = 3712;   /* ~25 degrees */

static void set_camera(int x, int y, int z, int yaw) {
    camx = x; camy = y; camz = z; camyaw = yaw & 4095;
    int s = SIN(yaw), c = COS(yaw);
    fwdx = c; fwdz = s;
    MATRIX m;
    m.m[0][0] = s;  m.m[0][1] = 0;        m.m[0][2] = -c;
    m.m[1][0] = -(c * PITCH_S >> 12); m.m[1][1] = -PITCH_C; m.m[1][2] = -(s * PITCH_S >> 12);
    m.m[2][0] = c * PITCH_C >> 12;   m.m[2][1] = -PITCH_S; m.m[2][2] = s * PITCH_C >> 12;
    m.t[0] = -((m.m[0][0] * x + m.m[0][1] * y + m.m[0][2] * z) >> 12);
    m.t[1] = -((m.m[1][0] * x + m.m[1][1] * y + m.m[1][2] * z) >> 12);
    m.t[2] = -((m.m[2][0] * x + m.m[2][1] * y + m.m[2][2] * z) >> 12);
    BARRIER();
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
}
/* quick view-space depth of a world point (for culling / LOD) */
static inline int view_depth(int x, int z) { return ((x - camx) * fwdx + (z - camz) * fwdz) >> 12; }
static inline int in_view(int x, int z, int r) {
    int d = view_depth(x, z);
    if (d < -r || d > VIEWD + r) return 0;
    int side = ((x - camx) * fwdz - (z - camz) * fwdx) >> 12;
    if (side < 0) side = -side;
    return side < d + d / 4 + r + 2 * MU;
}
static inline void fog(int *r, int *g, int *b, int z) {
    if (z <= FOG0) return;
    int t = z >= FOG1 ? 256 : (z - FOG0) * 256 / (FOG1 - FOG0);
    *r += ((fogr - *r) * t) >> 8; *g += ((fogg - *g) * t) >> 8; *b += ((fogb - *b) * t) >> 8;
}

/* ------------------------------------------------------------ stages (7) */
/* Theme 1 is Domino Run's Quick Mart; themes 2-7 are the proposals in docs/MR_DOMINO_2_PLAN.md
   (toy store, diner kitchen, video arcade, beach boardwalk, train station, domino factory). */
typedef struct {
    const char *name, *blurb;
    int wall[3], fog[3];
    int flA[3], flB[3];
    int tr[3], tr2[3], edge[3];
    const char *gadname[5];
    int transpose;
} stage_t;
#define NSTAGE 7
static const stage_t STAGES[NSTAGE] = {
    {"QUICK MART", "OPEN ALL NIGHT",
     {120, 150, 170}, {200, 196, 186}, {226, 226, 218}, {208, 208, 200},
     {196, 120, 64}, {186, 112, 64}, {250, 220, 40},
     {"SODA TOWER", "REGISTER JACKPOT", "CART RUN", "SLUSHIE GEYSER", "FIREWORKS"}, 0},
    {"TOY STORE", "EVERYTHING IS GIANT",
     {130, 170, 215}, {238, 228, 204}, {236, 220, 176}, {220, 202, 156},
     {214, 64, 64}, {198, 52, 52}, {250, 214, 60},
     {"BLOCK TOWER", "WIND-UP MARCH", "TRAIN SET LOOP", "BUBBLE POP", "TOY FIREWORKS"}, 2},
    {"DINER KITCHEN", "ORDER UP!",
     {150, 160, 165}, {214, 222, 224}, {232, 236, 234}, {190, 216, 214},
     {206, 56, 48}, {190, 44, 38}, {250, 236, 214},
     {"PLATE STACK", "TOASTER POP", "KETCHUP SQUIRT", "MILKSHAKE FOUNTAIN", "FLAMBE"}, 4},
    {"VIDEO ARCADE", "INSERT COIN",
     {18, 8, 46}, {26, 18, 48}, {54, 40, 84}, {40, 30, 66},
     {40, 180, 220}, {30, 150, 190}, {250, 80, 200},
     {"PINBALL FLIPPER", "CLAW MACHINE", "DANCE PAD", "HIGH SCORE", "PARTY LIGHTS"}, 7},
    {"BEACH BOARDWALK", "SUNNY SIDE UP",
     {120, 185, 232}, {154, 214, 238}, {234, 214, 160}, {222, 200, 146},
     {170, 120, 70}, {150, 102, 56}, {240, 230, 200},
     {"SANDCASTLE WAVE", "BEACH BALL BOUNCE", "FERRIS WHEEL", "KITE FLIGHT", "BOARDWALK FIREWORKS"}, 5},
    {"TRAIN STATION", "ALL ABOARD",
     {148, 158, 168}, {192, 192, 184}, {202, 198, 188}, {186, 182, 172},
     {230, 190, 40}, {214, 174, 30}, {90, 90, 96},
     {"TURNSTILE SPIN", "DEPARTURE BOARD", "TICKET STAMP", "MODEL LOCOMOTIVE", "STEAM WHISTLE"}, -2},
    {"DOMINO FACTORY", "WHERE EVERY DOMINO IS BORN",
     {74, 64, 54}, {62, 56, 50}, {100, 92, 82}, {86, 78, 70},
     {150, 150, 160}, {130, 130, 140}, {250, 200, 50},
     {"CONVEYOR BELT", "STAMPING PRESS", "MOTHER DOMINO", "PAINT DIP", "GIANT TOPPLE"}, -5},
};
static const stage_t *ST = &STAGES[0];
static int stage_i, character, speed_sel;
static int menu_i, opt_i, intro_t, intro_next, show_intro = 1;
static const char *const CNAME[5] = {"MR. DOMINO", "MISS DOMINO", "BRUCE", "PIERRE", "DAM?"};
static const int CCOL[5][3] = {{246, 242, 232}, {250, 214, 226}, {70, 120, 220}, {80, 170, 104}, {150, 96, 200}};
static const int CHAT[5][3] = {{214, 52, 44}, {236, 110, 170}, {250, 200, 60}, {250, 220, 120}, {250, 120, 60}};
/* the original's SELECT NUMBER: the number of dots on the top and bottom halves of the back (0-9) */
static const uint8_t CDEF[5][2] = {{2, 5}, {5, 2}, {6, 6}, {1, 1}, {9, 9}};
static int dot_top = 2, dot_bot = 5, dot_sel;
static int intro_seen;
static const char *const CTAG[5] = {
    "THE HERO - NORMAL SPEED", "SKIPS ALONG - NORMAL SPEED", "VERY FAST - HARD TO HANDLE",
    "VERY SLOW - STEADY HANDS", "UNKNOWN - THE HIDDEN FIFTH"
};
static const char *const CEND[5][2] = {
    {"MR. DOMINO JUMPS OFF THE ROOF AND LANDS", "AS A PLAIN DOMINO. A GIRL PICKS HIM UP."},
    {"MISS DOMINO RUNS INTO A WALL. MR. DOMINO", "FOLLOWS, AND THEY LIE SIDE BY SIDE."},
    {"BRUCE RACES OFF INTO THE NIGHT, STILL", "TRYING TO OUTRUN THE CHAIN."},
    {"PIERRE TAKES THE SLOW ROAD HOME, AND", "EVERY DOMINO WAITS FOR HIM."},
    {"DAM? WAS NEVER ON THE GUEST LIST...", "BUT THE DOMINOES STILL FALL FOR HIM."}
};

/* draw one world-space quad in Z order (TL, TR, BL, BR as seen from its front). cull: 1 = backface cull */
static int quad(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, int r, int g, int b, int cull, int bias) {
    if (!room(sizeof(POLY_F4))) return 0;
    POLY_F4 *p = (POLY_F4 *)nextpri;
    int z0, z1, z2, z3, nc;
    BARRIER();
    gte_ldv3(v0, v1, v2);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&nc);
    if (cull && nc <= 0) return 0;
    gte_stsz3(&z0, &z1, &z2);
    if (z0 < NEARZ || z1 < NEARZ || z2 < NEARZ) return 0;
    gte_stsxy3(&p->x0, &p->x1, &p->x2);
    gte_ldv0(v3);
    gte_rtps();
    gte_stsz(&z3);
    if (z3 < NEARZ) return 0;
    gte_stsxy(&p->x3);
    int minx = p->x0, maxx = p->x0, miny = p->y0, maxy = p->y0;
    short xs[3] = {p->x1, p->x2, p->x3}, ys[3] = {p->y1, p->y2, p->y3};
    for (int i = 0; i < 3; i++) { if (xs[i] < minx) minx = xs[i]; if (xs[i] > maxx) maxx = xs[i]; if (ys[i] < miny) miny = ys[i]; if (ys[i] > maxy) maxy = ys[i]; }
    if (maxx < 0 || minx >= SW || maxy < 0 || miny >= SH) return 0;
    if (maxx - minx > 1000 || maxy - miny > 500) return 0;
    int za = (z0 + z1 + z2 + z3) >> 2;
    fog(&r, &g, &b, za);
    setPolyF4(p);
    setRGB0(p, r, g, b);
    int ot = (za >> 3) + bias;
    if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    addPrim(db[dba].ot + ot, p);
    nextpri += sizeof(POLY_F4);
    return 1;
}

/* oriented box. (cx,cz) centre of base, by = base height, ang = heading (t axis), T along t, W along n, H up.
   tilt: rotation (4096/turn) about an n-axis through (t=piv, h=0): positive tips forward.
   col: base colour; faces are shaded from it. */
static void box(int cx, int by, int cz, int ang, int T, int W, int H, int tilt, int piv, int r, int g, int b, int detail) {
    int tx = COS(ang), tz = SIN(ang), nx = -SIN(ang), nz = COS(ang);
    int cs = COS(tilt), sn = SIN(tilt);
    SVECTOR v[8];
    for (int i = 0; i < 8; i++) {
        int t = (i & 1) ? T / 2 : -T / 2, n = (i & 2) ? W / 2 : -W / 2, h = (i & 4) ? H : 0;
        if (tilt) { int dt = t - piv; int t2 = piv + ((dt * cs + h * sn) >> 12); int h2 = ((-dt * sn) + h * cs) >> 12; t = t2; h = h2; }
        v[i].vx = cx + ((t * tx + n * nx) >> 12);
        v[i].vz = cz + ((t * tz + n * nz) >> 12);
        v[i].vy = by + h;
    }
    quad(&v[7], &v[5], &v[6], &v[4], r * 9 / 8 > 255 ? 255 : r * 9 / 8, g * 9 / 8 > 255 ? 255 : g * 9 / 8, b * 9 / 8 > 255 ? 255 : b * 9 / 8, 1, 0);   /* top */
    quad(&v[6], &v[4], &v[2], &v[0], r * 7 / 8, g * 7 / 8, b * 7 / 8, 1, 0);  /* back (-t) */
    quad(&v[5], &v[7], &v[1], &v[3], r * 6 / 8, g * 6 / 8, b * 6 / 8, 1, 0);  /* front (+t) */
    quad(&v[7], &v[6], &v[3], &v[2], r * 5 / 8, g * 5 / 8, b * 5 / 8, 1, 0);  /* left (+n) */
    quad(&v[4], &v[5], &v[0], &v[1], r, g, b, 1, 0);                          /* right (-n) */
    (void)detail;
}

/* screen-space square particle at a world point */
static void particle(int x, int y, int z, int size, int r, int g, int b) {
    if (!room(sizeof(TILE))) return;
    SVECTOR v = {x, y, z, 0}; int sz; DVECTOR sxy;
    BARRIER();
    gte_ldv0(&v); gte_rtps(); gte_stsz(&sz);
    if (sz < NEARZ) return;
    gte_stsxy(&sxy);
    int w = size * 180 / sz; if (w < 2) w = 2; if (w > 28) w = 28;
    if (sxy.vx < -w || sxy.vx > SW || sxy.vy < -w || sxy.vy > SH) return;
    TILE *t = (TILE *)nextpri; setTile(t);
    fog(&r, &g, &b, sz);
    setRGB0(t, r, g, b); setXY0(t, sxy.vx - w / 2, sxy.vy - w / 2); setWH(t, w, w);
    int ot = (sz >> 3) - 1; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    addPrim(db[dba].ot + ot, t); nextpri += sizeof(TILE);
}

/* backdrop: gradient wall above the horizon (floor colour is the clear colour) */
static void backdrop(void) {
    if (!room(sizeof(POLY_G4))) return;
    POLY_G4 *p = (POLY_G4 *)nextpri; setPolyG4(p);
    setXY4(p, 0, 0, SW, 0, 0, 38, SW, 38);
    setRGB0(p, ST->wall[0], ST->wall[1], ST->wall[2]); setRGB1(p, ST->wall[0], ST->wall[1], ST->wall[2]);
    setRGB2(p, fogr, fogg, fogb); setRGB3(p, fogr, fogg, fogb);
    addPrim(db[dba].ot + OT_LEN - 1, p); nextpri += sizeof(POLY_G4);
}

/* ------------------------------------------------------------ track helpers */
static int wrap_s(int s) { while (s < 0) s += TRACK_LEN; while (s >= TRACK_LEN) s -= TRACK_LEN; return s; }
static int sdiff(int a, int b) { int d = wrap_s(a - b); if (d > TRACK_LEN / 2) d -= TRACK_LEN; return d; }
/* s in units (0..TRACK_LEN), returns world x,z and heading */
static void track_at(int s, int *x, int *z, int *a) {
    while (s < 0) s += TRACK_LEN;
    while (s >= TRACK_LEN) s -= TRACK_LEN;
    int i = s / TRACK_STEP, f = s % TRACK_STEP;
    *x = TRACK_X[i] + (TRACK_X[i + 1] - TRACK_X[i]) * f / TRACK_STEP;
    *z = TRACK_Z[i] + (TRACK_Z[i + 1] - TRACK_Z[i]) * f / TRACK_STEP;
    int a0 = TRACK_A[i], a1 = TRACK_A[i + 1], da = ((a1 - a0 + 2048) & 4095) - 2048;
    *a = (a0 + da * f / TRACK_STEP) & 4095;
}
static void track_pos(int s, int lat, int *x, int *z, int *a) {
    int tx, tz, ta; track_at(s, &tx, &tz, &ta);
    *x = tx + ((-SIN(ta) * lat) >> 12); *z = tz + ((COS(ta) * lat) >> 12); *a = ta;
}
static int isqrt(int v) { int r = 0, b = 1 << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }

/* ------------------------------------------------------------ sound */
#define SPU_BASE 0x1010
static int a_square, a_tri, a_clack, a_noise, a_thud, spu_next = SPU_BASE;
static int upload(const void *d, int size) {
    int addr = spu_next; size = (size + 63) & ~63;
    SpuSetTransferMode(SPU_TRANSFER_BY_DMA); SpuSetTransferStartAddr(addr);
    SpuWrite((const uint32_t *)d, size); SpuIsTransferCompleted(SPU_TRANSFER_WAIT);
    spu_next += size; return addr;
}
static int voice_off_at[24];
static int frame_no;
static int sound_on = 1;
static void voice(int ch, int addr, int pitch, int vol, int frames) {
    if (!sound_on) return;
    SpuSetKey(0, 1 << ch);
    SPU_CH_FREQ(ch) = pitch; SPU_CH_ADDR(ch) = getSPUAddr(addr);
    SPU_CH_VOL_L(ch) = vol; SPU_CH_VOL_R(ch) = vol;
    SPU_CH_ADSR1(ch) = 0x00ff; SPU_CH_ADSR2(ch) = 0x0000;
    SpuSetKey(1, 1 << ch);
    voice_off_at[ch] = frames ? frame_no + frames : 0;
}
static int sfx_ch = 6;
static void sfx(int addr, int pitch, int vol) { voice(sfx_ch, addr, pitch, vol, 0); sfx_ch = sfx_ch >= 21 ? 6 : sfx_ch + 1; }
static void beep(int note, int frames, int vol) { voice(22, a_tri, NOTE_PITCH[note], vol, frames); }
static void chime(void) { voice(23, a_tri, NOTE_PITCH[88], 0x2400, 10); voice(22, a_tri, NOTE_PITCH[93], 0x2000, 16); }

/* music: 64 steps of 16ths */
static const uint8_t M_BASS[64] = {
    41,0,53,0,41,0,53,0, 46,0,58,0,46,0,58,0, 43,0,55,0,43,0,55,0, 48,0,60,0,48,0,47,0,
    41,0,53,0,41,0,53,0, 46,0,58,0,46,0,58,0, 43,0,55,0,48,0,60,0, 41,0,41,0,43,0,45,0};
static const uint8_t M_LEAD[64] = {
    72,0,0,74,0,77,0,0, 74,0,72,0,70,0,0,0, 67,0,70,0,72,0,74,0, 76,0,0,0,74,0,72,0,
    72,0,0,74,0,77,0,0, 79,0,77,0,74,0,72,0, 70,0,72,0,74,0,76,0, 77,0,0,0,0,0,0,0};
static const uint8_t M_DRUM[16] = {1,0,2,0, 1,0,2,1, 1,0,2,0, 1,1,2,0};
static int music_on, mstep, mtick;
static void music_tick(void) {
    for (int ch = 0; ch < 24; ch++) if (voice_off_at[ch] && frame_no >= voice_off_at[ch]) { SpuSetKey(0, 1 << ch); voice_off_at[ch] = 0; }
    if (!music_on) return;
    if (++mtick < 7) return;
    mtick = 0;
    int st = mstep & 63;
    int tr = ST->transpose;
    if (M_BASS[st]) { int n = M_BASS[st] - 12 + tr; if (n < 0) n = 0; if (n > 127) n = 127; voice(0, a_square, NOTE_PITCH[n], 0x1000, 5); }
    if (M_LEAD[st]) { int n = M_LEAD[st] + tr; if (n < 0) n = 0; if (n > 127) n = 127; voice(1, a_tri, NOTE_PITCH[n], 0x1800, 12); }
    int d = M_DRUM[st & 15];
    if (d == 1) voice(2, a_noise, getSPUSampleRate(30000), 0x0900, 0);
    if (d == 2) voice(3, a_thud, getSPUSampleRate(22050), 0x2000, 0);
    mstep++;
}
static void init_sound(void) {
    SpuInit();
    a_square = upload(SND_SQUARE, sizeof(SND_SQUARE)); a_tri = upload(SND_TRI, sizeof(SND_TRI));
    a_clack = upload(SND_CLACK, sizeof(SND_CLACK)); a_noise = upload(SND_NOISE, sizeof(SND_NOISE)); a_thud = upload(SND_THUD, sizeof(SND_THUD));
    SPU_MASTER_VOL_L = 0x3fff; SPU_MASTER_VOL_R = 0x3fff;
}

/* ------------------------------------------------------------ game data */
#define SPACING 51                    /* 0.4 m between dominoes */
#define MAXGAP (SPACING * 17 / 10)
#define MAXD 360
#define D_H 82
#define D_W 46
#define D_T 15
#define FALL_MAX 760                  /* ~67 degrees: resting on the next one */
#define FALL_NEXT 260                 /* angle at which it knocks the next one */
typedef struct { int us; short s, lat, x, z, a, tilt, state, trick; } dom_t;   /* state 0 stand 1 falling 2 down; us = unwrapped distance along the laps */
static dom_t dom[MAXD];
static int ndom, chain_i, chain_on, chain_done, chain_len;
static int supply, laps;
static int stam;                      /* stamina: drains while running, body darkens; 0 = GAME OVER */
#define STAM_MAX 3600                 /* 60 seconds of running without a recover tile */

enum { G_SODA, G_REGISTER, G_CART, G_SLUSHIE, G_FIREWORKS, NGAD };
#define GNAME(g) (ST->gadname[(g)])
typedef struct { int s, lat, prop_lat, armed, dom_i, fired, t; } gad_t;
static gad_t gad[NGAD] = {
    {14 * MU, -110, -390, 0, -1, 0, 0},
    {35 * MU,  100, -400, 0, -1, 0, 0},
    {56 * MU,    0,  470, 0, -1, 0, 0},
    {79 * MU, -110, -400, 0, -1, 0, 0},
    {101 * MU, 110,  400, 0, -1, 0, 0},
};
typedef struct { int s, lat, taken; } crate_t;
#define NCRATE 4
static crate_t crate[NCRATE] = {{24 * MU, 120, 0}, {46 * MU, -120, 0}, {68 * MU, 120, 0}, {90 * MU, -110, 0}};
/* floor tiles as in the original: recover (full stamina) and reset (wipe standing dominoes) */
typedef struct { int s, lat; } tile_t;
#define NRECOVER 2
static const tile_t RECOVER[NRECOVER] = {{26 * MU, 140}, {88 * MU, -140}};
#define NRESET 1
static const tile_t RESET_T[NRESET] = {{62 * MU, 190}};
static int reset_cool;
typedef struct { int s, lat; } sign_t;
#define NSIGN 3
static const sign_t SIGNS[NSIGN] = {{30 * MU, 60}, {64 * MU, -100}, {95 * MU, 0}};
typedef struct { int s, amp, spd, ph; uint8_t shirt[3], skin[3], pants[3]; } shopper_t;
#define NSHOP 7
static shopper_t shop[NSHOP];
static const int SHOP_S[NSHOP] = {9, 20, 41, 61, 73, 86, 108};

/* debris (soda cans, cart) and particles */
typedef struct { int x, y, z, vx, vy, vz, life, r, g, b, size, isbox; } part_t;
#define MAXP 200
static part_t parts[MAXP];
static void spawn(int x, int y, int z, int vx, int vy, int vz, int life, int r, int g, int b, int size, int isbox) {
    for (int i = 0; i < MAXP; i++) if (parts[i].life <= 0) {
        part_t *p = &parts[i]; p->x = x << 4; p->y = y << 4; p->z = z << 4; p->vx = vx; p->vy = vy; p->vz = vz;
        p->life = life; p->r = r; p->g = g; p->b = b; p->size = size; p->isbox = isbox; return;
    }
}
static void burst(int x, int y, int z, int n, int spd, int r, int g, int b) {
    for (int i = 0; i < n; i++) { int a = rnd(4096), e = 600 + rnd(1400);
        spawn(x, y, z, (COS(a) * COS(e) >> 12) * spd >> 7, (SIN(e) * spd) >> 7, (SIN(a) * COS(e) >> 12) * spd >> 7, 40 + rnd(40), r, g, b, 40, 0); }
}

/* player */
static int ps16, plat, pjump, pjv, pdown, pinv, prun, pfin, pspeed;
static int score, tricks, toppled, state, timer, msg_t, fail_reason, best, grand, paused_from;
static char msg[40];
enum { ST_TITLE, ST_MENU, ST_SELECT, ST_NUMBER, ST_SPEED, ST_CARD, ST_COUNT, ST_RUN, ST_CHAIN, ST_RESULT, ST_FAIL, ST_PAUSE, ST_ENDING, ST_INTRO, ST_OPTIONS, ST_HOWTO, ST_RANKING };
#define PS (ps16 >> 4)
#define START_S (5 * MU)
#define FINISH_S (TRACK_LEN - 2 * MU)   /* start is at 5 m, so the camera never sits on the goal */

static void say(const char *s, int t) { strncpy(msg, s, 39); msg[39] = 0; msg_t = t; }

static void reset_level(void) {
    ndom = 0; chain_i = 0; chain_on = 0; chain_done = 0; chain_len = 0; supply = 88; laps = 0; stam = STAM_MAX; reset_cool = 0;
    ps16 = START_S << 4; plat = 0; pjump = 0; pjv = 0; pdown = 0; pinv = 0; prun = 0; pfin = 0;
    score = 0; tricks = 0; toppled = 0; msg_t = 0; fail_reason = 0;
    for (int i = 0; i < NGAD; i++) { gad[i].armed = 0; gad[i].dom_i = -1; gad[i].fired = 0; gad[i].t = 0; }
    for (int i = 0; i < NCRATE; i++) crate[i].taken = 0;
    for (int i = 0; i < MAXP; i++) parts[i].life = 0;
    rng = 777;
    for (int i = 0; i < NSHOP; i++) {
        shop[i].s = SHOP_S[i] * MU; shop[i].amp = 200 + rnd(110); shop[i].spd = 9 + rnd(9); shop[i].ph = rnd(4096);
        static const uint8_t SK[5][3] = {{240, 205, 180}, {210, 160, 120}, {160, 110, 75}, {110, 72, 50}, {80, 55, 40}};
        static const uint8_t SHIRTS[6][3] = {{200, 50, 50}, {50, 90, 190}, {60, 150, 80}, {230, 190, 50}, {130, 70, 160}, {240, 240, 240}};
        memcpy(shop[i].skin, SK[rnd(5)], 3); memcpy(shop[i].shirt, SHIRTS[rnd(6)], 3);
        shop[i].pants[0] = 40 + rnd(40); shop[i].pants[1] = 50 + rnd(30); shop[i].pants[2] = 80 + rnd(60);
    }
}
static void load_stage(int i) {
    if (i < 0 || i >= NSTAGE) i = 0;
    stage_i = i; ST = &STAGES[i];
    fogr = ST->fog[0]; fogg = ST->fog[1]; fogb = ST->fog[2];
    setRGB0(&db[0].draw, ST->wall[0], ST->wall[1], ST->wall[2]);
    setRGB0(&db[1].draw, ST->wall[0], ST->wall[1], ST->wall[2]);
    reset_level();
}
static void place_domino(void) {
    if (ndom >= MAXD || supply <= 0) return;
    dom_t *d = &dom[ndom];
    int s = wrap_s(PS), x, z, a; track_pos(s, plat, &x, &z, &a);
    d->us = PS; d->s = s; d->lat = plat; d->x = x; d->z = z; d->a = a; d->tilt = 0; d->state = 0; d->trick = -1;
    for (int g = 0; g < NGAD; g++) if (!gad[g].armed && !gad[g].fired) {
        int ds = sdiff(s, gad[g].s), dl = plat - gad[g].lat;
        if (ds > -40 && ds < 40 && dl > -55 && dl < 55) {
            gad[g].armed = 1; gad[g].dom_i = ndom; d->trick = g;
            char b[40]; sprintf(b, "TRICK SET: %s", GNAME(g)); say(b, 70); chime();
        }
    }
    ndom++; supply--;
}
static void fire_gadget(int g) {
    gad[g].fired = 1; gad[g].t = 0; tricks++; score += 1000;
    char b[40]; sprintf(b, "%s! +1000", GNAME(g)); say(b, 90);
    int x, z, a; track_pos(gad[g].s, gad[g].prop_lat, &x, &z, &a);
    switch (g) {
    case G_SODA:
        for (int i = 0; i < 10; i++) spawn(x, 20 + (i % 4) * 32, z, (rnd(160) - 80), 80 + rnd(80), (rnd(160) - 80), 160, 210, 30 + rnd(30), 40, 30, 1);
        sfx(a_noise, getSPUSampleRate(22050), 0x3000); break;
    case G_REGISTER: burst(x, 140, z, 40, 70, 255, 210, 40); for (int k = 0; k < 3; k++) beep(84 + k * 4, 6, 0x2400); break;
    case G_CART: sfx(a_thud, getSPUSampleRate(11025), 0x3000); break;
    case G_SLUSHIE: sfx(a_noise, getSPUSampleRate(16000), 0x3000); break;
    case G_FIREWORKS: for (int k = 0; k < 3; k++) spawn(x + (k - 1) * 60, 150, z, 0, 230 + k * 20, 0, 60, 255, 255, 200, 16, 0); sfx(a_noise, getSPUSampleRate(44100), 0x3000); break;
    }
}

/* ------------------------------------------------------------ input */
static uint8_t pad_buff[2][34];
static uint16_t btn, btn_prev;
static int stick_x;
static void read_pad(void) {
    PADTYPE *p = (PADTYPE *)pad_buff[0];
    btn_prev = btn; btn = 0; stick_x = 0;
    if (p->stat == 0 && (p->type == 4 || p->type == 5 || p->type == 7)) {
        btn = ~p->btn;
        if (p->type == 5 || p->type == 7) { int lx = p->ls_x - 128; if (lx > 40 || lx < -40) stick_x = lx; }
    }
}
#define HELD(b) (btn & (b))
#define PRESSED(b) ((btn & (b)) && !(btn_prev & (b)))

/* ------------------------------------------------------------ drawing the world */
static void draw_floor(void) {
    /* 2 m checker tiles around the camera */
    int cx = camx / (2 * MU), cz = camz / (2 * MU);
    for (int tz = cz - 14; tz <= cz + 14; tz++) for (int tx = cx - 14; tx <= cx + 14; tx++) {
        int x0 = tx * 2 * MU, z0 = tz * 2 * MU;
        if (x0 < -30 * MU || x0 >= 30 * MU || z0 < -20 * MU || z0 >= 20 * MU) continue;
        if (!in_view(x0 + MU, z0 + MU, 2 * MU)) continue;
        SVECTOR a = {x0, 0, z0 + 2 * MU}, b = {x0 + 2 * MU, 0, z0 + 2 * MU}, c = {x0, 0, z0}, d = {x0 + 2 * MU, 0, z0};
        const int *fc = ((tx ^ tz) & 1) ? ST->flA : ST->flB;
        quad(&a, &b, &c, &d, fc[0], fc[1], fc[2], 0, 6);
    }
}
static void draw_track(int s_from, int s_to) {
    for (int s = s_from; s < s_to; s += MU) {
        int x0, z0, a0, x1, z1, a1;
        track_at(s, &x0, &z0, &a0); track_at(s + MU, &x1, &z1, &a1);
        if (!in_view(x0, z0, 3 * MU)) continue;
        int n0x = -SIN(a0), n0z = COS(a0), n1x = -SIN(a1), n1z = COS(a1);
        static const int E[4] = {-250, -228, 228, 250};
        for (int k = 0; k < 3; k++) {
            int la = E[k], lb = E[k + 1];
            SVECTOR p0 = {x1 + (n1x * lb >> 12), 0, z1 + (n1z * lb >> 12)}, p1 = {x1 + (n1x * la >> 12), 0, z1 + (n1z * la >> 12)};
            SVECTOR p2 = {x0 + (n0x * lb >> 12), 0, z0 + (n0z * lb >> 12)}, p3 = {x0 + (n0x * la >> 12), 0, z0 + (n0z * la >> 12)};
            int stripe = ((s / MU) & 1);
            if (k == 1) {
                const int *tc = stripe ? ST->tr : ST->tr2;
                quad(&p0, &p1, &p2, &p3, tc[0], tc[1], tc[2], 0, 3);
            } else quad(&p0, &p1, &p2, &p3, ST->edge[0], ST->edge[1], ST->edge[2], 0, 2);
        }
    }
    /* start / finish line */
    int x, z, a; track_at(FINISH_S + MU / 2, &x, &z, &a);
    if (in_view(x, z, 3 * MU)) box(x, 0, z, a, 24, 500, 2, 0, 0, 250, 250, 250, 0);
}
typedef struct { short x0, z0, x1, z1, h; uint8_t r, g, b, kind; } fix_t;
#define FX(x0, z0, x1, z1, h, r, g, b, k) {(x0) * MU / 2, (z0) * MU / 2, (x1) * MU / 2, (z1) * MU / 2, (h) * MU / 10, r, g, b, k}
static const fix_t FIX_1[] = {
    /* store walls */
    FX(-60, -40, 60, -38, 40, 150, 170, 190, 0), FX(-60, 38, 60, 40, 40, 170, 160, 150, 0),
    FX(-60, -38, -58, 38, 40, 170, 160, 150, 0), FX(58, -38, 60, 38, 40, 170, 160, 150, 0),
    /* centre aisles (inside the loop) */
    FX(-24, -13, 24, -11, 18, 120, 90, 60, 1), FX(-24, -1, 24, 1, 18, 120, 90, 60, 1), FX(-24, 11, 24, 13, 18, 120, 90, 60, 1),
    /* coolers on the back wall */
    FX(-50, 33, -10, 37, 22, 70, 130, 180, 2), FX(10, 33, 50, 37, 22, 70, 130, 180, 2),
    /* snack racks near the windows */
    FX(-44, -35, -14, -33, 14, 200, 70, 50, 1), FX(14, -35, 44, -33, 14, 200, 70, 50, 1),
    /* checkout counters (right side) */
    FX(48, -20, 52, -8, 9, 190, 40, 40, 0), FX(48, 6, 52, 18, 9, 190, 40, 40, 0),
    /* end caps inside */
    FX(-30, -6, -28, 6, 15, 60, 150, 90, 1), FX(28, -6, 30, 6, 15, 230, 180, 40, 1),
};
/* themed fixtures: block boxes (kind 0), three-band shelves (kind 1), coolers/cabinets (kind 2) */
static const fix_t FIX_2[] = {
    FX(-60, -40, 60, -38, 40, 210, 70, 70, 0), FX(-60, 38, 60, 40, 40, 60, 100, 200, 0),
    FX(-60, -38, -58, 38, 40, 230, 190, 60, 0), FX(58, -38, 60, 38, 40, 60, 160, 90, 0),
    FX(-26, -14, -8, -4, 22, 230, 190, 60, 1), FX(8, 4, 26, 14, 22, 200, 70, 70, 1),
    FX(-22, 6, -10, 16, 16, 70, 120, 210, 0), FX(10, -16, 22, -6, 16, 60, 160, 90, 0),
    FX(-2, -2, 2, 2, 30, 250, 250, 250, 0),
};
static const fix_t FIX_3[] = {
    FX(-60, -40, 60, -38, 40, 180, 190, 195, 0), FX(-60, 38, 60, 40, 40, 200, 60, 50, 0),
    FX(-60, -38, -58, 38, 40, 200, 60, 50, 0), FX(58, -38, 60, 38, 40, 180, 190, 195, 0),
    FX(-26, -14, -6, -6, 18, 210, 60, 48, 0), FX(8, 8, 26, 16, 18, 210, 60, 48, 0),
    FX(-24, 8, -10, 16, 22, 170, 180, 190, 2), FX(10, -16, 24, -8, 22, 230, 230, 235, 0),
    FX(-4, -3, 4, 3, 12, 235, 225, 190, 1),
};
static const fix_t FIX_4[] = {
    FX(-60, -40, 60, -38, 40, 34, 26, 70, 0), FX(-60, 38, 60, 40, 40, 24, 18, 56, 0),
    FX(-60, -38, -58, 38, 40, 70, 40, 120, 0), FX(58, -38, 60, 38, 40, 70, 40, 120, 0),
    FX(-27, -15, -15, -9, 26, 40, 190, 220, 2), FX(-11, -15, 1, -9, 26, 240, 70, 190, 2),
    FX(5, -15, 17, -9, 26, 250, 200, 50, 2), FX(-27, 9, -15, 15, 26, 60, 220, 130, 2),
    FX(-11, 9, 1, 15, 26, 240, 100, 60, 2), FX(5, 9, 17, 15, 26, 80, 130, 240, 2),
    FX(-3, -2, 3, 2, 20, 250, 80, 200, 0),
};
static const fix_t FIX_5[] = {
    FX(-60, -40, 60, -38, 16, 232, 214, 160, 0), FX(-60, 38, 60, 40, 16, 232, 214, 160, 0),
    FX(-30, -10, -18, -4, 24, 200, 90, 70, 1), FX(18, -10, 30, -4, 24, 70, 150, 200, 1),
    FX(-26, 5, -16, 12, 18, 250, 230, 190, 0), FX(16, 5, 26, 12, 18, 250, 230, 190, 0),
    FX(-3, -3, 3, 3, 34, 240, 220, 170, 0),
};
static const fix_t FIX_6[] = {
    FX(-60, -40, 60, -38, 44, 170, 160, 150, 0), FX(-60, 38, 60, 40, 44, 150, 150, 160, 0),
    FX(-60, -38, -58, 38, 44, 150, 150, 160, 0), FX(58, -38, 60, 38, 44, 170, 160, 150, 0),
    FX(-28, -15, -10, -10, 16, 190, 120, 70, 0), FX(10, 10, 28, 15, 16, 190, 120, 70, 0),
    FX(-20, 6, -2, 12, 26, 60, 70, 90, 2), FX(4, -14, 20, -8, 18, 230, 190, 40, 0),
    FX(-2, -2, 2, 2, 28, 90, 90, 96, 0),
};
static const fix_t FIX_7[] = {
    FX(-60, -40, 60, -38, 44, 80, 72, 64, 0), FX(-60, 38, 60, 40, 44, 70, 62, 56, 0),
    FX(-60, -38, -58, 38, 44, 70, 62, 56, 0), FX(58, -38, 60, 38, 44, 80, 72, 64, 0),
    FX(-28, -16, -8, -10, 22, 150, 150, 160, 0), FX(8, -16, 28, -10, 22, 150, 150, 160, 0),
    FX(-28, 10, -8, 16, 22, 150, 150, 160, 0), FX(8, 10, 28, 16, 22, 150, 150, 160, 0),
    FX(-12, 9, -4, 14, 30, 250, 200, 50, 1), FX(4, 9, 12, 14, 30, 250, 200, 50, 1),
    FX(-2, -2, 2, 2, 44, 250, 250, 240, 0),
};
static const fix_t *stage_fix(int s, int *n) {
    static const fix_t *const T[NSTAGE] = {FIX_1, FIX_2, FIX_3, FIX_4, FIX_5, FIX_6, FIX_7};
    static const int N[NSTAGE] = {
        (int)(sizeof(FIX_1) / sizeof(FIX_1[0])), (int)(sizeof(FIX_2) / sizeof(FIX_2[0])),
        (int)(sizeof(FIX_3) / sizeof(FIX_3[0])), (int)(sizeof(FIX_4) / sizeof(FIX_4[0])),
        (int)(sizeof(FIX_5) / sizeof(FIX_5[0])), (int)(sizeof(FIX_6) / sizeof(FIX_6[0])),
        (int)(sizeof(FIX_7) / sizeof(FIX_7[0]))};
    if (s < 0 || s >= NSTAGE) s = 0;
    *n = N[s]; return T[s];
}
static void draw_fixtures(void) {
    int nf; const fix_t *fx = stage_fix(stage_i, &nf);
    for (int i = 0; i < nf; i++) {
        const fix_t *f = &fx[i];
        int cx = (f->x0 + f->x1) / 2, cz = (f->z0 + f->z1) / 2;
        int hw = (f->x1 - f->x0) / 2, hd = (f->z1 - f->z0) / 2;
        int rad = hw > hd ? hw : hd;
        if (!in_view(cx, cz, rad)) continue;
        if (f->kind == 1) {
            /* shelves: three bands of products, top band lighter */
            box(cx, 0, cz, 0, f->x1 - f->x0, f->z1 - f->z0, f->h / 3, 0, 0, f->r, f->g, f->b, 0);
            box(cx, f->h / 3, cz, 0, f->x1 - f->x0 - 6, f->z1 - f->z0 - 6, f->h / 3, 0, 0, 220, 200, 70, 0);
            box(cx, 2 * f->h / 3, cz, 0, f->x1 - f->x0 - 6, f->z1 - f->z0 - 6, f->h / 3, 0, 0, 80, 160, 220, 0);
        } else box(cx, 0, cz, 0, f->x1 - f->x0, f->z1 - f->z0, f->h, 0, 0, f->r, f->g, f->b, 0);
    }
}
static void draw_dominoes(void) {
    for (int i = 0; i < ndom; i++) {
        dom_t *d = &dom[i];
        if (!in_view(d->x, d->z, MU)) continue;
        int r = 245, g = 242, b = 232;
        if (d->trick >= 0) { r = 255; g = 205; b = 40; }
        box(d->x, 0, d->z, d->a, D_T, D_W, D_H, d->tilt, D_T / 2, r, g, b, 0);
        /* pips on the back face, close range only */
        if (!d->tilt && view_depth(d->x, d->z) < 9 * MU) {
            int tx = COS(d->a), tz = SIN(d->a), nx = -SIN(d->a), nz = COS(d->a);
            int bt = -D_T / 2 - 1;
            static const short PIPS[5][2] = {{0, 62}, {-12, 70}, {12, 54}, {-12, 24}, {12, 24}};
            for (int k = 0; k < 5; k++) {
                int pn = PIPS[k][0], ph = PIPS[k][1], s = 4;
                SVECTOR q[4];
                for (int c = 0; c < 4; c++) {
                    int n = pn + ((c & 1) ? -s : s), h = ph + ((c & 2) ? -s : s);
                    q[c].vx = d->x + ((bt * tx + n * nx) >> 12); q[c].vz = d->z + ((bt * tz + n * nz) >> 12); q[c].vy = h;
                }
                quad(&q[0], &q[1], &q[2], &q[3], 20, 20, 20, 1, -1);
            }
            SVECTOR l[4];
            for (int c = 0; c < 4; c++) { int n = (c & 1) ? -20 : 20, h = (c & 2) ? 40 : 43;
                l[c].vx = d->x + ((bt * tx + n * nx) >> 12); l[c].vz = d->z + ((bt * tz + n * nz) >> 12); l[c].vy = h; }
            quad(&l[0], &l[1], &l[2], &l[3], 20, 20, 20, 1, -1);
        }
    }
}
/* DOM: our domino. White body, dark face or back dots, red sneakers. */
static void draw_dom(int x, int z, int a, int hop, int phase, int down, int cheer, int show_face) {
    int tilt = down ? -(down > 900 ? 900 : down) : 0;
    int sw = (SIN(phase) * 14) >> 12;
    int tx = COS(a), tz = SIN(a), nx = -SIN(a), nz = COS(a);
#define AT(t, n, X, Z) do { X = x + (((t) * tx + (n) * nx) >> 12); Z = z + (((t) * tz + (n) * nz) >> 12); } while (0)
    int lx, lz;
    if (!down) {
        /* legs + sneakers */
        AT(sw, 13, lx, lz); box(lx, hop + 8, lz, a, 14, 14, 34, 0, 0, 30, 30, 34, 0); box(lx + ((tx * 4) >> 12), hop, lz + ((tz * 4) >> 12), a, 22, 14, 9, 0, 0, 220, 40, 40, 0);
        AT(-sw, -13, lx, lz); box(lx, hop + 8, lz, a, 14, 14, 34, 0, 0, 30, 30, 34, 0); box(lx + ((tx * 4) >> 12), hop, lz + ((tz * 4) >> 12), a, 22, 14, 9, 0, 0, 220, 40, 40, 0);
        /* arms */
        int ah = cheer ? 150 : 86;
        AT(-sw, 40, lx, lz); box(lx, hop + ah, lz, a, 12, 11, 50, 0, 0, 40, 40, 44, 0);
        AT(sw, -40, lx, lz); box(lx, hop + ah, lz, a, 12, 11, 50, 0, 0, 40, 40, 44, 0);
    }
    int by = down ? 4 : hop + 40;
    int dim = 55 + stam * 45 / STAM_MAX; if (dim > 100) dim = 100;
    box(x, by, z, a, 24, 68, 132, tilt, -12, CCOL[character][0] * dim / 100, CCOL[character][1] * dim / 100, CCOL[character][2] * dim / 100, 0);   /* body, darker as stamina drains */
    if (!down) {
        box(x, by + 131, z, a, 18, 48, 7, 0, 0, CHAT[character][0] * dim / 100, CHAT[character][1] * dim / 100, CHAT[character][2] * dim / 100, 0);   /* small cap on top of the head */
        if (!show_face) {
            /* the chosen numbers on the back: dots on the top and bottom halves (0-9, like the original's SELECT NUMBER) */
            static const uint16_t PATT[10] = {0, 16, 257, 273, 325, 341, 365, 381, 0, 511};
            int bt = -13;
            for (int half = 0; half < 2; half++) {
                int d = half ? dot_bot : dot_top;
                int hc = by + (half ? 33 : 99);
                for (int k = 0; k < (d == 8 ? 8 : 9); k++) {
                    int n, h;
                    if (d == 8) { n = ((k & 1) ? 1 : -1) * 13; h = hc + 22 - (k >> 1) * 15; }
                    else if (PATT[d] & (1 << k)) { n = ((k % 3) - 1) * 17; h = hc + (1 - (k / 3)) * 15; }
                    else continue;
                    n = -n;   /* seen from behind the n axis is mirrored */
                    SVECTOR q[4];
                    for (int c = 0; c < 4; c++) { int nn = n + ((c & 1) ? -6 : 6), hh = h + ((c & 2) ? -6 : 6);
                        q[c].vx = x + ((bt * tx + nn * nx) >> 12); q[c].vz = z + ((bt * tz + nn * nz) >> 12); q[c].vy = hh; }
                    quad(&q[0], &q[1], &q[2], &q[3], 25, 25, 32, 1, -14);
                }
            }
            SVECTOR l[4]; for (int c = 0; c < 4; c++) { int n = (c & 1) ? -28 : 28, h = by + ((c & 2) ? 63 : 67);
                l[c].vx = x + ((bt * tx + n * nx) >> 12); l[c].vz = z + ((bt * tz + n * nz) >> 12); l[c].vy = h; } quad(&l[0], &l[1], &l[2], &l[3], 25, 25, 32, 1, -14);
        } else {
            /* face on the front: two dark eyes and a smile */
            int ft = 13;
            static const short E[3][4] = {{-16, 96, 8, 4}, {16, 96, 8, 4}, {0, 78, 14, 3}};
            for (int k = 0; k < 3; k++) { SVECTOR q[4]; int s = E[k][2], sy = E[k][3];
                for (int c = 0; c < 4; c++) { int n = E[k][0] + ((c & 1) ? s : -s), h = by + E[k][1] + ((c & 2) ? -sy : sy);
                    q[c].vx = x + ((ft * tx + n * nx) >> 12); q[c].vz = z + ((ft * tz + n * nz) >> 12); q[c].vy = h; }
                quad(&q[0], &q[1], &q[2], &q[3], 25, 25, 32, 1, -14); }
        }
    }
#undef AT
}
static void draw_shopper(int i) {
    shopper_t *p = &shop[i];
    int lat = (SIN(p->ph) * p->amp) >> 12;
    int x, z, a; track_pos(p->s, lat, &x, &z, &a);
    if (!in_view(x, z, MU)) return;
    int dir = (COS(p->ph) >= 0) ? 1024 : -1024;   /* walking across the track */
    int fa = (a + dir) & 4095;
    int sw = (SIN(p->ph * 8) * 10) >> 12;
    int tx = COS(fa), tz = SIN(fa), nx = -SIN(fa), nz = COS(fa);
    box(x + ((sw * tx + 10 * nx) >> 12), 0, z + ((sw * tz + 10 * nz) >> 12), fa, 12, 12, 70, 0, 0, p->pants[0], p->pants[1], p->pants[2], 0);
    box(x + ((-sw * tx - 10 * nx) >> 12), 0, z + ((-sw * tz - 10 * nz) >> 12), fa, 12, 12, 70, 0, 0, p->pants[0], p->pants[1], p->pants[2], 0);
    box(x, 70, z, fa, 26, 44, 70, 0, 0, p->shirt[0], p->shirt[1], p->shirt[2], 0);
    box(x, 142, z, fa, 26, 26, 30, 0, 0, p->skin[0], p->skin[1], p->skin[2], 0);
    box(x, 168, z, fa, 28, 28, 8, 0, 0, 50, 35, 25, 0);
}
static void draw_props(void) {
    int x, z, a;
    for (int i = 0; i < NSIGN; i++) {
        track_pos(SIGNS[i].s, SIGNS[i].lat, &x, &z, &a);
        if (in_view(x, z, MU)) { box(x, 0, z, a, 30, 50, 60, 0, 0, 250, 220, 30, 0); box(x, 60, z, a, 10, 40, 6, 0, 0, 30, 30, 30, 0); }
    }
    for (int i = 0; i < NCRATE; i++) if (!crate[i].taken) {
        track_pos(crate[i].s, crate[i].lat, &x, &z, &a);
        if (in_view(x, z, MU)) { int bob = (SIN(frame_no * 40) * 8) >> 12; box(x, 10 + bob, z, (a + frame_no * 12) & 4095, 60, 60, 50, 0, 0, 170, 110, 50, 0);
            box(x, 60 + bob, z, (a + frame_no * 12) & 4095, 40, 40, 6, 0, 0, 250, 250, 250, 0); }
    }
    for (int i = 0; i < NRECOVER; i++) {
        track_pos(RECOVER[i].s, RECOVER[i].lat, &x, &z, &a);
        if (in_view(x, z, MU)) {
            int pul = (SIN(frame_no * 70) * 30) >> 12;
            box(x, 0, z, a, 90, 90, 2, 0, 0, 40, 190 + pul, 90, 0);
            box(x, 0, z, a, 26, 90, 4, 0, 0, 240, 250, 240, 0);
            box(x, 0, z, a, 90, 26, 4, 0, 0, 240, 250, 240, 0);
        }
    }
    for (int i = 0; i < NRESET; i++) {
        track_pos(RESET_T[i].s, RESET_T[i].lat, &x, &z, &a);
        if (in_view(x, z, MU)) {
            int pul = (SIN(frame_no * 90) * 40) >> 12;
            box(x, 0, z, a, 90, 90, 2, 0, 0, 240, 180 + pul, 40, 0);
            box(x, 0, z, a, 50, 50, 4, 0, 0, 40, 40, 40, 0);
        }
    }
    for (int g = 0; g < NGAD; g++) {
        gad_t *G = &gad[g];
        /* trick pad */
        track_pos(G->s, G->lat, &x, &z, &a);
        if (in_view(x, z, MU)) {
            int pul = (SIN(frame_no * 80) * 40) >> 12;
            if (G->fired) box(x, 0, z, a, 80, 110, 2, 0, 0, 120, 120, 120, 0);
            else if (G->armed) box(x, 0, z, a, 80, 110, 2, 0, 0, 60, 230, 90, 0);
            else box(x, 0, z, a, 80, 110, 2, 0, 0, 40, 180 + pul, 230, 0);
        }
        track_pos(G->s, G->prop_lat, &x, &z, &a);
        if (!in_view(x, z, 2 * MU)) continue;
        switch (g) {
        case G_SODA:
            box(x, 0, z, a, 120, 120, 16, 0, 0, 90, 90, 100, 0);
            if (!G->fired) { for (int row = 0; row < 4; row++) for (int k = 0; k <= 3 - row; k++) {
                int n = (k * 2 - (3 - row)) * 15; int px = x + ((-SIN(a) * n) >> 12), pz = z + ((COS(a) * n) >> 12);
                box(px, 16 + row * 30, pz, a, 28, 28, 28, 0, 0, 210, 40 + row * 15, 40, 0); } }
            break;
        case G_REGISTER:
            box(x, 0, z, a, 90, 180, 90, 0, 0, 190, 40, 40, 0);
            box(x, 90, z, a, 50, 60, 40, 0, 0, 60, 60, 66, 0);
            box(x, 130, z, a, 10, 50, 26, 0, 0, G->fired ? 255 : 40, G->fired ? 220 : 200, 60, 0);
            break;
        case G_CART: {
            int cl = G->prop_lat;
            if (G->fired) { cl = G->prop_lat - G->t * 9; if (cl < -560) cl = -560; }
            track_pos(G->s, cl, &x, &z, &a);
            box(x, 14, z, a + 1024, 90, 60, 60, 0, 0, 170, 175, 185, 0);
            box(x, 74, z, a + 1024, 92, 62, 4, 0, 0, 220, 60, 60, 0);
            break; }
        case G_SLUSHIE:
            box(x, 0, z, a, 80, 120, 110, 0, 0, 230, 230, 235, 0);
            box(x + ((-SIN(a) * 28) >> 12), 110, z + ((COS(a) * 28) >> 12), a, 40, 40, 50, 0, 0, 60, 120, 240, 0);
            box(x + ((SIN(a) * 28) >> 12), 110, z - ((COS(a) * 28) >> 12), a, 40, 40, 50, 0, 0, 230, 50, 60, 0);
            break;
        case G_FIREWORKS:
            box(x, 0, z, a, 80, 140, 70, 0, 0, 40, 60, 160, 0);
            if (!G->fired) for (int k = -1; k <= 1; k++) box(x + ((-SIN(a) * k * 40) >> 12), 70, z + ((COS(a) * k * 40) >> 12), a, 12, 12, 50, 0, 0, 230, 60, 60, 0);
            break;
        }
    }
    /* goal: big golden domino at the finish */
    track_pos(FINISH_S + MU, 0, &x, &z, &a);
    if (state != ST_TITLE && state != ST_SELECT && state != ST_SPEED && state != ST_CARD && state != ST_COUNT && state != ST_ENDING && in_view(x, z, 2 * MU)) box(x, 0, z, a, 30, 160, 260, state == ST_RESULT ? 700 : 0, 15, 255, 200, 40, 0);
}
static void draw_particles(void) {
    for (int i = 0; i < MAXP; i++) {
        part_t *p = &parts[i];
        if (p->life <= 0) continue;
        if (p->isbox) box(p->x >> 4, p->y >> 4, p->z >> 4, (i * 300 + p->life * 40) & 4095, 26, 26, 26, 0, 0, p->r, p->g, p->b, 0);
        else particle(p->x >> 4, p->y >> 4, p->z >> 4, p->size, p->r, p->g, p->b);
    }
}
static void update_particles(void) {
    for (int i = 0; i < MAXP; i++) {
        part_t *p = &parts[i];
        if (p->life <= 0) continue;
        p->x += p->vx; p->y += p->vy; p->z += p->vz; p->vy -= 5;
        if (p->y < 0) { p->y = 0; p->vy = -p->vy / 2; p->vx = p->vx * 3 / 4; p->vz = p->vz * 3 / 4; }
        p->life--;
        /* firework rockets burst when they peak */
        if (!p->isbox && p->size == 16 && p->vy <= 0) {
            static const uint8_t C[4][3] = {{255, 80, 80}, {80, 200, 255}, {255, 230, 80}, {150, 255, 120}};
            int k = rnd(4); burst(p->x >> 4, p->y >> 4, p->z >> 4, 36, 60, C[k][0], C[k][1], C[k][2]); p->life = 0;
            sfx(a_thud, getSPUSampleRate(30000), 0x2800);
        }
    }
}

/* ------------------------------------------------------------ HUD */
/* 2D tiles are collected and added to the ordering table in reverse: the first one drawn is the first one
   added to the bucket, so the first call ends up at the bottom and the last call on top. */
#define MAXUI 1100
static TILE *ui_p[MAXUI]; static int nui;
static void ui_tile(int x, int y, int w, int h, int r, int g, int b, int semi) {
    if (w <= 0 || h <= 0 || nui >= MAXUI || !room(sizeof(TILE))) return;
    TILE *t = (TILE *)nextpri; setTile(t); if (semi) setSemiTrans(t, 1);
    setRGB0(t, r, g, b); setXY0(t, x, y); setWH(t, w, h);
    nextpri += sizeof(TILE); ui_p[nui++] = t;
}
static void ui_flush(void) { for (int i = nui - 1; i >= 0; i--) addPrim(db[dba].ot, ui_p[i]); nui = 0; }
/* background tiles go to the far end of the ordering table so the 3D character draws in front of them */
#define MAXBG 160
static TILE *bg_p[MAXBG]; static int nbg;
static void bg_tile(int x, int y, int w, int h, int r, int g, int b) {
    if (w <= 0 || h <= 0 || nbg >= MAXBG || !room(sizeof(TILE))) return;
    TILE *t = (TILE *)nextpri; setTile(t); setRGB0(t, r, g, b); setXY0(t, x, y); setWH(t, w, h);
    nextpri += sizeof(TILE); bg_p[nbg++] = t;
}
static void bg_flush(void) { for (int i = nbg - 1; i >= 0; i--) addPrim(db[dba].ot + OT_LEN - 1, bg_p[i]); nbg = 0; }
/* 50% dark panel in front of the scene so text stays readable */
static void panel(int x, int y, int w, int h) { ui_tile(x, y, w, h, 10, 12, 30, 1); }
static void rect(int x, int y, int w, int h, int r, int g, int b) { ui_tile(x, y, w, h, r, g, b, 0); }
/* place a text line at pixel (x,y); the font is 8x8 starting at y=8 so rows and columns snap to 8 px.
   FntPrint appends to one buffer per frame, so this tracks the next free row and moves down from there. */
static int txt_row;
static void text_xy(int x, int y, const char *s) {
    char buf[200]; int n = 0;
    int want = (y - 8) / 8; if (want < 0) want = 0;
    if (want < txt_row) want = txt_row;
    while (txt_row < want && n < 170) { buf[n++] = '\n'; txt_row++; }
    int sp = x / 8; for (int i = 0; i < sp && n < 180; i++) buf[n++] = ' ';
    for (int i = 0; s[i] && n < 197; i++) buf[n++] = s[i];
    buf[n++] = '\n'; txt_row++;
    buf[n] = 0; FntPrint(-1, "%s", buf);
}
static void text_c(int y, const char *s) {
    int len = (int)strlen(s); if (len > 40) len = 40;
    text_xy((40 - len) * 4 & ~7, y, s);
}
/* chunky 5x7 block letters with a black outline, like the original's title and menu art */
static const uint8_t GFONT[41][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16}, {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
    {31,4,4,4,4,4,31}, {7,2,2,2,2,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17}, {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4}, {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
    {14,19,21,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2}, {31,16,30,1,1,17,14}, {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14},
    {0,0,0,0,0,12,12}, {4,4,4,4,4,0,4}, {14,17,1,2,4,0,4}, {0,0,0,31,0,0,0}, {0,12,12,0,12,12,0}
};
static const char GFONT_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?-:";
static int glyph_index(char c) {
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    const char *p = strchr(GFONT_CHARS, c);
    return p ? (int)(p - GFONT_CHARS) : -1;
}
static void big_glyph(int x, int y, int sc, int gi, int pass, int r, int g, int b) {
    for (int ry = 0; ry < 7; ry++) {
        int rx = 0;
        while (rx < 5) {
            while (rx < 5 && !(GFONT[gi][ry] & (16 >> rx))) rx++;
            int st = rx; while (rx < 5 && (GFONT[gi][ry] & (16 >> rx))) rx++;
            if (rx > st) {
                int px = x + st * sc, py = y + ry * sc, w = (rx - st) * sc;
                if (pass == 0) rect(px - 2, py - 2, w + 4, sc + 4, 0, 0, 0);
                else rect(px, py, w, sc, r, g, b);
            }
        }
    }
}
static int big_text(int x, int y, int sc, const char *s, int r, int g, int b) {
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0, cx = x; s[i]; i++, cx += 6 * sc) {
            int gi = glyph_index(s[i]); if (gi >= 0) big_glyph(cx, y, sc, gi, pass, r, g, b);
        }
    return x + (int)strlen(s) * 6 * sc - sc;
}
static int big_w(const char *s, int sc) { return (int)strlen(s) * 6 * sc - sc; }
static void big_text_c(int y, int sc, const char *s, int r, int g, int b) { big_text((SW - big_w(s, sc)) / 2, y, sc, s, r, g, b); }
static void diamond(int cx, int cy, int r, int g, int b) {
    rect(cx - 2, cy - 5, 4, 10, r, g, b); rect(cx - 4, cy - 3, 8, 6, r, g, b); rect(cx - 6, cy - 1, 12, 2, r, g, b);
}
static void arrow_l(int cx, int cy, int r, int g, int b) {
    for (int i = 0; i < 8; i++) rect(cx + i * 2, cy - i * 2, 2, i * 4 + 2, r, g, b);
}
static void arrow_r(int cx, int cy, int r, int g, int b) {
    for (int i = 0; i < 8; i++) rect(cx - 2 - i * 2, cy - i * 2, 2, i * 4 + 2, r, g, b);
}
/* the original's green zigzag mat: mode 0 = title/menu band, mode 1 = select screens (green bands top and bottom) */
static void mat_bg(int mode) {
    const int tr = 170, tg = 146, tb = 108, gr = 62, gg = 132, gb = 92;
    bg_tile(0, 0, SW, SH, tr, tg, tb);
    if (mode == 0) {
        bg_tile(0, 44, SW, 152, gr, gg, gb);
        for (int i = 0; i < 20; i++) {
            bg_tile(i * 16, i & 1 ? 36 : 40, 16, 8, gr, gg, gb);
            bg_tile(i * 16, i & 1 ? 192 : 196, 16, 8, gr, gg, gb);
        }
    } else {
        bg_tile(0, 0, SW, 38, gr, gg, gb);
        bg_tile(0, 202, SW, 38, gr, gg, gb);
        for (int i = 0; i < 20; i++) {
            bg_tile(i * 16, 38, 16, i & 1 ? 10 : 4, gr, gg, gb);
            bg_tile(i * 16, i & 1 ? 192 : 198, 16, i & 1 ? 10 : 4, gr, gg, gb);
        }
    }
    bg_flush();
}
/* the title logo: NO ONE CAN STOP / MR. DOMINO and the blue domino badge at the top right */
static void front_logo(void) {
    big_text(12, 12, 2, "NO ONE CAN STOP", 250, 248, 240);
    big_text(12, 38, 2, "MR.", 250, 248, 240);
    big_text(48, 32, 4, "DOMINO", 250, 248, 240);
    rect(228, 6, 90, 88, 24, 110, 200);
    rect(231, 9, 84, 82, 248, 248, 242);
    rect(234, 12, 78, 4, 24, 110, 200);
    text_xy(240, 16, "NO ONE");
    text_xy(240, 24, "CAN STOP");
    text_xy(236, 40, "MR. DOMINO");
    text_xy(240, 56, "2");
}
/* a white domino tile with a dark border, divider and pips (kind 0: 2 over 3, kind 1: 3 over 2) */
static void logo_tile(int x, int y, int w, int h, int kind) {
    rect(x - 3, y - 3, w + 6, h + 6, 16, 12, 30);
    rect(x, y, w, h, 244, 240, 230);
    rect(x + 4, y + h / 2 - 1, w - 8, 2, 30, 30, 38);
    int ps = w / 5; if (ps < 6) ps = 6;
    int x1 = x + w / 4, x2 = x + w * 3 / 4, xm = x + w / 2;
    int y1 = y + h / 4, y2 = y + h * 3 / 4;
    if (kind == 1) {
        for (int i = 0; i < 3; i++) rect((i == 0 ? x1 : i == 1 ? xm : x2) - ps / 2, y1 - ps / 2, ps, ps, 28, 28, 36);
        rect(x1 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36); rect(x2 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36);
    } else {
        rect(x1 - ps / 2, y1 - ps / 2, ps, ps, 28, 28, 36); rect(x2 - ps / 2, y1 - ps / 2, ps, ps, 28, 28, 36);
        rect(x1 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36); rect(xm - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36); rect(x2 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36);
    }
}
/* title attract scene: a fan of standing dominoes on the Quick Mart floor with Dom at the start */
static void title_setup(void) {
    load_stage(0);
    ndom = 0;
    for (int i = 0; i < 18; i++) {
        int s = wrap_s(8 * MU + i * (SPACING + 10));
        int lat = i >= 14 ? 0 : ((i & 1) ? 80 : -80);
        int x, z, a; track_pos(s, lat, &x, &z, &a);
        dom_t *d = &dom[ndom++];
        d->us = s; d->s = s; d->lat = lat; d->x = x; d->z = z; d->a = a; d->tilt = 0; d->state = 0; d->trick = -1;
    }
    character = 0; stam = STAM_MAX; plat = 0; pdown = 0;
}
/* ------------------------------------------------------------ cinematic intro (after the title, skippable) */
#define INTRO_LEN 1560
static void intro_prepare_dom(void) {
    ndom = 0;
    for (int i = 0; i < 130; i++) {
        int s = wrap_s(6 * MU + i * SPACING);
        int x, z, a; track_pos(s, 0, &x, &z, &a);
        dom_t *d = &dom[ndom++];
        d->us = s; d->s = s; d->lat = 0; d->x = x; d->z = z; d->a = a; d->tilt = 0; d->state = 0; d->trick = -1;
    }
}
static void intro_begin(int next) {
    intro_t = 0; intro_next = next; state = ST_INTRO; timer = 0; music_on = 1; mstep = 0;
    character = 0; stam = STAM_MAX; intro_prepare_dom();
    beep(60, 12, 0x2800);
}
static void intro_end(void) {
    intro_t = 0; timer = 0; music_on = 1; intro_seen = 1;
    if (intro_next == ST_SELECT) { load_stage(0); state = ST_SELECT; }
    else { title_setup(); state = ST_TITLE; }
    beep(72, 8, 0x2800);
}
static void update_intro(void) {
    intro_t++;
    if (intro_t == 110) sfx(a_thud, getSPUSampleRate(11025), 0x3000);
    if (intro_t == 256 || intro_t == 496 || intro_t == 752 || intro_t == 1032 || intro_t == 1232) chime();
    if (intro_t > 256 && intro_t < 752 && (intro_t & 3) == 0) sfx(a_clack, getSPUSampleRate(20000 + rnd(6000)), 0x1200);
    if (intro_t >= 1032 && intro_t < 1232 && (intro_t & 1) == 0) sfx(a_clack, getSPUSampleRate(18000 + rnd(6000)), 0x1400);
    if (intro_t >= 1290 && (intro_t & 15) == 0) chime();
    if (intro_t > 15 && (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_SELECT))) { intro_end(); return; }
    if (intro_t >= INTRO_LEN) intro_end();
}
static void intro_draw(void) {
    int t = intro_t;
    if (t < 256) {
        /* shot 1: a dark table, one giant domino tips over and lands */
        setRGB0(&db[dba].draw, 10, 4, 8);
        fogr = 10; fogg = 4; fogb = 8;
        set_camera(0, 200 - t / 10, -560 + t, 1024);
        box(0, -30, 160, 0, 1100, 760, 30, 0, 0, 96, 28, 34, 0);
        int tilt = t < 80 ? 0 : (t < 120 ? (t - 80) * (FALL_MAX / 40) : FALL_MAX);
        box(-60, 0, 80, 0, 26, 110, 220, tilt, 13, 245, 240, 230, 0);
        int t2 = t > 190 ? (t - 190) * 22 : 0; if (t2 > FALL_MAX) t2 = FALL_MAX;
        box(170, 0, 80, 0, 26, 110, 220, t2, 13, 245, 240, 230, 0);
        if (t == 120) burst(-60, 20, 80, 14, 40, 230, 220, 200);
        draw_particles();
        rect(0, 0, SW, 20, 0, 0, 0); rect(0, 220, SW, 20, 0, 0, 0);
        text_xy(232, 4, "START: SKIP");
        text_c(225, t < 110 ? "NOTAREAL GAME STUDIO PRESENTS" : t < 190 ? "ONE DOMINO..." : "...CHANGES EVERYTHING");
    } else if (t < 496) {
        /* shot 2: a low camera races along a falling line through Quick Mart */
        int lt = t - 256;
        ST = &STAGES[0]; stage_i = 0;
        fogr = ST->fog[0]; fogg = ST->fog[1]; fogb = ST->fog[2];
        setRGB0(&db[dba].draw, ST->wall[0], ST->wall[1], ST->wall[2]);
        int base = 8 * MU + lt * (18 * MU) / 240;
        int front_s = base - 2 * MU;
        for (int i = 0; i < ndom; i++) {
            int ti = (front_s - dom[i].s) * 45;
            if (ti < 0) ti = 0; if (ti > FALL_MAX) ti = FALL_MAX;
            dom[i].tilt = ti; dom[i].state = ti <= 0 ? 0 : (ti >= FALL_MAX ? 2 : 1);
        }
        int cx, cz, ca, hx, hz, ha;
        track_pos(base - 460, 0, &cx, &cz, &ca);
        track_at(base - 80, &hx, &hz, &ha);
        set_camera(cx, 175, cz, ha);
        backdrop(); draw_floor();
        draw_track(base - 5 * MU, base + 26 * MU);
        draw_fixtures();
        draw_dominoes();
        draw_particles();
        rect(0, 0, SW, 20, 0, 0, 0); rect(0, 220, SW, 20, 0, 0, 0);
        text_xy(232, 4, "START: SKIP");
        text_c(225, lt < 120 ? "ONE LITTLE PUSH..." : "...SENDS A CHAIN ACROSS THE WORLD");
    } else if (t < 752) {
        /* shot 3: the seven new stages flash past, each with its card */
        int lt = t - 496; int k = lt / 36; if (k > 6) k = 6; int ft = lt - k * 36;
        ST = &STAGES[k]; stage_i = k;
        fogr = ST->fog[0]; fogg = ST->fog[1]; fogb = ST->fog[2];
        setRGB0(&db[dba].draw, ST->wall[0], ST->wall[1], ST->wall[2]);
        int base = wrap_s(8 * MU + (k * 3 + ft) * MU / 3);
        int cx, cz, ca, hx, hz, ha;
        track_pos(base - 420, 0, &cx, &cz, &ca);
        track_at(base - 60, &hx, &hz, &ha);
        set_camera(cx, 210, cz, ha);
        backdrop(); draw_floor();
        draw_track(base - 5 * MU, base + 26 * MU);
        if (base + 26 * MU > TRACK_LEN) draw_track(0, base + 26 * MU - TRACK_LEN);
        draw_fixtures();
        track_pos(base + 2 * MU, 0, &hx, &hz, &ha);
        box(hx, 0, hz, ha, 26, 100, 200, (ft & 16) ? 300 : 0, 13, 250, 220, 70, 0);
        draw_particles();
        rect(0, 0, SW, 20, 0, 0, 0); rect(0, 220, SW, 20, 0, 0, 0);
        rect(48, 66, 224, 60, 14, 12, 34);
        char b[40]; sprintf(b, "STAGE %d OF %d", k + 1, NSTAGE);
        text_c(76, b); text_c(92, ST->name); text_c(108, ST->blurb); text_c(225, "OUR NEW LEVELS");
        text_xy(232, 4, "START: SKIP");
    } else if (t < 1032) {
        /* shot 4: the five characters each get a hero shot */
        int lt = t - 752; int k = lt / 56; if (k > 4) k = 4; int ft = lt - k * 56;
        character = k; ST = &STAGES[k]; stage_i = k;
        fogr = 18; fogg = 14; fogb = 34;
        setRGB0(&db[dba].draw, 18, 14, 34);
        int ang = k * 600 + ft * 9;
        int ox = (COS(ang) * 330) >> 12, oz = (SIN(ang) * 330) >> 12;
        set_camera(ox, 150, oz, (ang + 2048) & 4095);
        backdrop(); draw_floor();
        box(0, 0, 0, 0, 240, 240, 4, 0, 0, 250, 224, 110, 0);
        for (int j = 0; j < 8; j++) {
            int ti = (ft - j * 4) * 70; if (ti < 0) ti = 0; if (ti > FALL_MAX) ti = FALL_MAX;
            box(-330 + j * 62, 0, -190, 0, 16, 48, 96, ti, 8, 245, 240, 230, 0);
        }
        draw_dom(0, 0, ang, 0, ft * 50, 0, 0, 1);
        draw_particles();
        rect(0, 0, SW, 20, 0, 0, 0); rect(0, 178, SW, 42, 0, 0, 0);
        text_xy(232, 4, "START: SKIP");
        text_c(185, CNAME[k]); text_c(197, CTAG[k]); text_c(209, "STARRING IN 7 NEW LEVELS");
    } else if (t < 1232) {
        /* shot 5: the big chain set piece */
        int lt = t - 1032;
        setRGB0(&db[dba].draw, 16, 6, 10);
        fogr = 16; fogg = 6; fogb = 10;
        set_camera(0, 290 - lt / 6, -900 + lt * 2, 1024);
        box(0, -20, 120, 0, 2200, 1000, 20, 0, 0, 82, 24, 30, 0);
        int front = 5 + lt * 34 / 120; if (front > 33) front = 33;
        for (int i = 0; i < 34; i++) {
            int ti = i < front ? FALL_MAX : (i == front ? (lt % 4) * 130 : 0);
            box(-560 + i * 34, 0, 0, 0, 16, 70, 150, ti, 8, 245, 240, 230, 0);
        }
        if ((lt % 5) == 0) burst(-560 + front * 34, 30, 0, 5, 35, 255, 214, 70);
        draw_particles();
        rect(0, 0, SW, 20, 0, 0, 0); rect(0, 220, SW, 20, 0, 0, 0);
        text_xy(232, 4, "START: SKIP");
        if (lt > 40) text_c(54, "ONE LITTLE PUSH...");
        if (lt > 95) text_c(70, "...AND NOTHING CAN STOP IT!");
        text_c(225, "THE DOMINO EFFECT - 7 NEW LEVELS");
    } else {
        /* shot 6: the logo sting */
        int lt = t - 1232;
        rect(0, 0, SW, SH, 12, 8, 22);
        rect(0, 38, SW, 2, 250, 200, 60); rect(0, 148, SW, 2, 250, 200, 60);
        int drop = lt < 30 ? (30 - lt) * 10 : 0;
        logo_tile(76, 46 - drop, 60, 96, 0);
        logo_tile(144, 46 - drop, 60, 96, 1);
        text_c(166, "NO ONE CAN STOP");
        text_c(180, "MR. DOMINO 2");
        if (lt > 60) text_c(198, "7 NEW LEVELS - 5 CHARACTERS");
        if (lt > 120 && (frame_no & 32)) text_c(216, "PRESS START");
    }
}
static const char *placing(int sc) { return sc >= 9500 ? "1ST" : sc >= 7500 ? "2ND" : sc >= 5500 ? "3RD" : "4TH"; }
static void hud(void) {
    if (state == ST_TITLE || state == ST_MENU) {
        front_logo();
        if (state == ST_TITLE) {
            if (frame_no & 32) big_text_c(162, 2, "PRESS ANY BUTTON!", 214, 44, 36);
            text_c(224, "FAN SEQUEL - NOTAREAL GAME STUDIO");
            text_c(234, "BASED ON THE 1998 ARTDINK GAME");
            return;
        }
        static const int MY[3] = {98, 130, 162};
        static const char *const MT[3] = {"START", "RESTART X0", "OPTION"};
        for (int i = 0; i < 3; i++) {
            int sel = i == menu_i && i != 1;
            int cr = 150, cg = 150, cb = 150;
            if (sel) { cr = 212; cg = 46; cb = 38; }
            else if (i == 1) { cr = 96; cg = 90; cb = 76; }
            int w = big_w(MT[i], 2), x = (SW - w) / 2;
            big_text(x, MY[i], 2, MT[i], cr, cg, cb);
            if (sel) { diamond(x - 16, MY[i] + 9, 212, 46, 38); diamond(x + w + 16, MY[i] + 9, 212, 46, 38); }
        }
        return;
    }
    if (state == ST_OPTIONS) {
        big_text_c(14, 2, "OPTION", 240, 204, 86);
        panel(36, 46, 248, 150);
        static const char *const OL[6] = {"MEMORY CARD", "SCORE RANKING", "SOUND MIXING", "OPENING", "CONTROLS", "EXIT"};
        for (int i = 0; i < 6; i++) {
            char b[64];
            const char *v = "";
            if (i == 0) v = "   NO CARD";
            else if (i == 2) v = sound_on ? "   ON" : "   OFF";
            else if (i == 3) v = show_intro ? "   PLAY" : "   SKIP";
            sprintf(b, "%c %-13s%s", opt_i == i ? '>' : ' ', OL[i], v);
            text_xy(48, 56 + i * 16, b);
        }
        text_c(208, "UP/DOWN SELECT  LEFT/RIGHT CHANGE");
        text_c(224, "X ACTIVATE   START BACK");
        return;
    }
    if (state == ST_RANKING) {
        big_text_c(14, 2, "SCORE RANKING", 240, 204, 86);
        panel(40, 56, 240, 128);
        char b[64];
        text_xy(56, 72, "  RANK  SCORE");
        if (best > 0) { sprintf(b, "    1   %d  (BEST STAGE)", best); text_xy(56, 96, b); }
        else text_xy(56, 96, "  NO SCORES YET");
        sprintf(b, "    -   %d  (LAST GAME)", grand); text_xy(56, 120, b);
        text_c(220, "START BACK");
        return;
    }
    if (state == ST_HOWTO) {
        big_text_c(10, 2, "CONTROLS", 240, 204, 86);
        panel(12, 32, 296, 180);
        static const char *const HL[11] = {
            "HOLD X/O/SQ/TRI TO LAY A LINE",
            "UP/DOWN SPEED  LEFT/RIGHT STEER",
            "FULL LAP: BUMP THE FIRST DOMINO",
            "DOM STANDS STILL WHILE IT FALLS",
            "A GAP STOPS THE CHAIN, NOT THE RUN",
            "LAY A DOMINO ON A TRICK PAD TO ARM IT",
            "FIRE ALL 5 TRICK SWITCHES TO CLEAR",
            "BRIGHT PADS = TRICK SWITCHES",
            "GREEN CROSS = RECOVER STAMINA",
            "BLACK/YELLOW = RESET (CLEARS LINE)",
            "STAMINA 0 IS GAME OVER"
        };
        for (int i = 0; i < 11; i++) text_xy(20, 48 + i * 16, HL[i]);
        text_c(224, "START BACK");
        return;
    }
    if (state == ST_SELECT) {
        big_text_c(14, 2, "SELECT CHARACTER", 240, 204, 86);
        arrow_l(96, 118, 60, 160, 88);
        arrow_r(SW - 96, 118, 60, 160, 88);
        big_text_c(196, 2, CNAME[character], 96, 208, 116);
        text_c(216, CTAG[character]);
        text_c(230, "CIRCLE/X/SQUARE OK   TRIANGLE EXIT");
        return;
    }
    if (state == ST_NUMBER) {
        big_text_c(14, 2, "SELECT NUMBER", 140, 190, 240);
        int ay = dot_sel ? 161 : 112;
        arrow_l(96, ay, 60, 160, 88);
        arrow_r(SW - 96, ay, 60, 160, 88);
        text_c(212, "UP/DOWN: PICK HALF  LEFT/RIGHT: DOTS");
        text_c(228, "CIRCLE/X/SQUARE OK   TRIANGLE EXIT");
        return;
    }
    if (state == ST_SPEED) {
        big_text_c(14, 2, "SELECT SPEED", 226, 76, 54);
        int y = 188, sc = 2;
        int ws = big_w("SLOW", sc), wf = big_w("FAST", sc);
        int xs = 86 - ws / 2, xf = 234 - wf / 2;
        if (!speed_sel) {
            big_text(xs, y, sc, "SLOW", 236, 70, 52); big_text(xf, y, sc, "FAST", 130, 130, 130);
            diamond(xs - 16, y + 9, 236, 70, 52); diamond(xs + ws + 16, y + 9, 236, 70, 52);
        } else {
            big_text(xs, y, sc, "SLOW", 130, 130, 130); big_text(xf, y, sc, "FAST", 236, 70, 52);
            diamond(xf - 16, y + 9, 236, 70, 52); diamond(xf + wf + 16, y + 9, 236, 70, 52);
        }
        text_c(212, "LEFT/RIGHT CHANGE   CIRCLE/X/SQUARE OK");
        text_c(228, "TRIANGLE EXIT TO SELECT NUMBER");
        return;
    }
    if (state == ST_CARD) {
        rect(12, 28, 296, 180, 14, 12, 34);
        rect(12, 28, 296, 3, 250, 206, 60); rect(12, 205, 296, 3, 250, 206, 60);
        char b[64];
        sprintf(b, "STAGE %d OF %d", stage_i + 1, NSTAGE); text_c(40, b);
        text_c(60, ST->name);
        text_c(76, ST->blurb);
        text_c(100, "A GIANT PLACE AT GIANT SCALE");
        text_c(116, "5 TRICK SWITCHES TO FIND");
        sprintf(b, "CHARACTER - %s", CNAME[character]); text_c(140, b);
        sprintf(b, "NUMBER - %d AND %d", dot_top, dot_bot); text_c(156, b);
        sprintf(b, "SPEED - %s", speed_sel ? "FAST" : "SLOW"); text_c(172, b);
        if (frame_no & 32) text_c(192, "PRESS START");
        return;
    }
    if (state == ST_ENDING) {
        rect(12, 12, 296, 216, 14, 12, 34);
        rect(12, 12, 296, 3, 250, 206, 60); rect(12, 225, 296, 3, 250, 206, 60);
        char b[64];
        text_c(24, "CONGRATULATIONS!");
        text_c(40, "ALL 7 NEW LEVELS CLEARED!");
        sprintf(b, "ENDING - %s", CNAME[character]); text_c(62, b);
        text_c(78, CEND[character][0]);
        text_c(90, CEND[character][1]);
        sprintf(b, "FINAL SCORE %d", grand); text_c(112, b);
        sprintf(b, "BEST STAGE SCORE %d", best); text_c(124, b);
        sprintf(b, "NUMBER - %d AND %d", dot_top, dot_bot); text_c(136, b);
        text_c(152, "CREDITS");
        text_c(160, "GAME - NOTAREAL GAME STUDIO");
        text_c(172, "ENGINE - DOMINO RUN");
        text_c(184, "7 NEW LEVELS - QUICK MART AND 6 WORLDS");
        text_c(196, "A FAN SEQUEL - FOR PERSONAL USE");
        if (frame_no & 32) text_c(212, "PRESS START");
        return;
    }
    if (state == ST_PAUSE) {
        panel(80, 80, 160, 80);
        text_c(96, "PAUSED");
        text_c(120, "START  RESUME");
        text_c(136, "SELECT TITLE");
        return;
    }
    char tb[8], stb[13];
    for (int g = 0; g < NGAD; g++) tb[g] = gad[g].fired ? '#' : gad[g].armed ? '*' : '.';
    tb[NGAD] = 0;
    for (int k = 0; k < 12; k++) stb[k] = (stam * 12 / STAM_MAX > k) ? '#' : '.';
    stb[12] = 0;
    if (state != ST_RESULT && state != ST_FAIL) {
        FntPrint(-1, " STAGE %d %s\n", stage_i + 1, ST->name);
        FntPrint(-1, " DOMINOES %3d   SCORE %6d\n", supply, score);
        FntPrint(-1, " STAMINA %s %3d%%\n", stb, stam * 100 / STAM_MAX);
        FntPrint(-1, " TRICKS %d/%d  %s\n", tricks, NGAD, tb);
        if (state == ST_CHAIN) FntPrint(-1, " CHAIN %d DOMINOES DOWN!\n", chain_len);
        else if (state == ST_COUNT) FntPrint(-1, " GET READY...\n");
        else if (!ndom) FntPrint(-1, " LAP %d - HOLD X TO LAY A LINE\n", laps + 1);
        else FntPrint(-1, " LAP %d - FULL LAP BUMPS THE LINE\n", laps + 1);
    }
    if (state == ST_COUNT) {
        int n = 3 - timer / 60;
        FntPrint(-1, "\n\n\n\n\n\n                 %s\n", n > 0 ? (n == 3 ? "3" : n == 2 ? "2" : "1") : "GO!");
    }
    if (msg_t > 0) { char pad[24]; int n = 20 - (int)strlen(msg) / 2; if (n < 0) n = 0; memset(pad, ' ', n); pad[n] = 0; FntPrint(-1, "\n\n\n\n\n%s%s\n", pad, msg); }
    panel(0, 0, SW, 42);
    if (state == ST_FAIL) panel(16, 96, 288, 64);
    if (state == ST_RESULT) panel(24, 40, 272, 160);
    if (state == ST_FAIL) {
        FntPrint(-1, "\n\n\n\n\n\n\n\n");
        FntPrint(-1, fail_reason == 1 ? "        OUT OF STAMINA!\n" : "         OUT OF DOMINOES!\n");
        FntPrint(-1, "        GAME OVER\n");
        FntPrint(-1, "        START TO RETRY\n");
        FntPrint(-1, "        SELECT FOR TITLE\n");
    }
    if (state == ST_RESULT) {
        int ci = 0; for (int k = 0; k < NCRATE; k++) ci += crate[k].taken;
        FntPrint(-1, "\n\n          STAGE %d CLEAR!\n\n", stage_i + 1);
        FntPrint(-1, "      PLACE              %s\n", placing(score));
        FntPrint(-1, "      TRICKS           %d/%d\n", tricks, NGAD);
        FntPrint(-1, "      DOMINOES LEFT BEHIND %3d\n", supply);
        FntPrint(-1, "      NUMBERS LEFT       %d\n", NCRATE - ci);
        FntPrint(-1, "      SCORE         %7d\n\n", score);
        if (frame_no & 32) FntPrint(-1, "          PRESS START\n");
    }
}

/* ------------------------------------------------------------ update */
/* The chain starts when Dom completes a full lap and bumps the first standing domino. */
static void start_chain(void) {
    chain_on = 1; chain_done = 0; chain_i = 0; chain_len = 0; state = ST_CHAIN; timer = 0;
    say("BUMP! WATCH THE CHAIN...", 120);
    sfx(a_thud, getSPUSampleRate(11025), 0x3000);
    for (int i = 0; i < ndom; i++) { dom[i].state = 0; dom[i].tilt = 0; }
}
static void chain_finish(void) {
    /* fallen dominoes are gone; standing ones (beyond a gap) stay for the next lap */
    int w = 0;
    for (int i = 0; i < ndom; i++) if (dom[i].state != 2) dom[w++] = dom[i];
    ndom = w; chain_on = 0; chain_done = 0; chain_i = 0;
    if (tricks >= NGAD) {
        state = ST_RESULT; timer = 0; score += 2000 + 3000;  /* all tricks in one chain bonus */
        grand += score; if (score > best) best = score;
        int x, z, a; track_pos(FINISH_S + MU, 0, &x, &z, &a);
        for (int k = 0; k < 4; k++) spawn(x + (k - 2) * 60, 120, z, 0, 240 + k * 15, 0, 60, 255, 255, 200, 16, 0);
        say("STAGE CLEAR!", 120); chime();
    } else {
        state = ST_RUN; timer = 0;
        say("CHAIN STOPPED - LAY ANOTHER LINE", 80);
    }
}
static void update_chain(void) {
    if (!chain_on) return;
    for (int i = 0; i < ndom; i++) {          /* every falling domino keeps going to flat */
        dom_t *e = &dom[i];
        if (e->state == 1) { e->tilt += 42 + e->tilt / 12; if (e->tilt >= FALL_MAX) { e->tilt = FALL_MAX; e->state = 2; } }
    }
    if (!chain_done) {
        if (chain_i >= ndom) chain_done = 1;
        else {
            dom_t *d = &dom[chain_i];
            if (d->state == 0) {
                d->state = 1; toppled++; chain_len++;
                score += 10 + (chain_len > 60 ? 60 : chain_len);      /* longer chain, more points a domino */
                if (d->trick >= 0 && !gad[d->trick].fired) fire_gadget(d->trick);
                if (frame_no & 1) sfx(a_clack, getSPUSampleRate(20000 + rnd(8000)), 0x1800);
            }
            if (d->tilt >= FALL_NEXT) {
                if (chain_i + 1 < ndom) {
                    dom_t *n = &dom[chain_i + 1];
                    int dx = n->x - d->x, dz = n->z - d->z;
                    if (dx * dx + dz * dz > MAXGAP * MAXGAP) { chain_done = 1; say("GAP! THE CHAIN STOPPED", 90); }
                    else chain_i++;
                } else chain_done = 1;
            }
        }
    }
    if (chain_done) {
        int falling = 0; for (int i = 0; i < ndom; i++) if (dom[i].state == 1) { falling = 1; break; }
        if (!falling) chain_finish();
    }
}
#ifdef NR_AUTOTEST
/* test bot: steers onto trick switches, crates and (when low) recover tiles, dodges the crowd, lays a full lap */
static int autopilot = 1;
static void bot(void) {
    btn_prev = btn; btn = PAD_CROSS; stick_x = 0;
    if (state == ST_INTRO) { if (intro_t > 20 && (frame_no & 31) == 0) btn |= PAD_START; return; }
    if (state == ST_SELECT || state == ST_NUMBER || state == ST_SPEED || state == ST_CARD || state == ST_MENU) { if ((frame_no & 31) == 0) btn |= PAD_START; return; }
    if (state == ST_TITLE || state == ST_RESULT || state == ST_FAIL || state == ST_ENDING || state == ST_OPTIONS || state == ST_HOWTO || state == ST_RANKING) { if ((frame_no & 63) == 0) btn |= PAD_START; return; }
    if (state == ST_PAUSE) { if ((frame_no & 31) == 0) btn |= PAD_START; return; }
    if (state != ST_RUN) return;
    btn |= PAD_UP;
    int sx = wrap_s(PS), target = 0, best_d = 99999;
    for (int g = 0; g < NGAD; g++) if (!gad[g].armed && !gad[g].fired) { int d = wrap_s(gad[g].s - sx); if (d > 0 && d < 6 * MU && d < best_d) { best_d = d; target = gad[g].lat; } }
    if (stam < STAM_MAX / 2) for (int k = 0; k < NRECOVER; k++) { int d = wrap_s(RECOVER[k].s - sx); if (d > 0 && d < 5 * MU && d < best_d) { best_d = d; target = RECOVER[k].lat; } }
    for (int k = 0; k < NCRATE; k++) if (!crate[k].taken) { int d = wrap_s(crate[k].s - sx); if (d > 0 && d < 5 * MU && d < best_d) { best_d = d; target = crate[k].lat; } }
    for (int i = 0; i < NSHOP; i++) { int d = sdiff(shop[i].s, sx); if (d > -40 && d < 2 * MU) { int lat = (SIN(shop[i].ph) * shop[i].amp) >> 12; target = lat > 0 ? lat - 140 : lat + 140; if (target > 220) target = 220; if (target < -220) target = -220; } }
    if (plat < target - 6) btn |= PAD_LEFT; else if (plat > target + 6) btn |= PAD_RIGHT;
}
#endif
static void update_run(void) {
    if (pinv > 0) pinv--;
    if (pdown) {
        pdown += 60;
        if (pdown > 900 + 60 * 40) { pdown = 0; pinv = 70; }
    } else {
        /* D-pad UP = fast, DOWN = slow (the speed screen sets the starting speed); no jump, no dash */
        int fast = speed_sel;
        if (HELD(PAD_UP)) fast = 1;
        if (HELD(PAD_DOWN)) fast = 0;
        int spd = fast ? 180 : 145;
        ps16 += spd; prun += spd > 160 ? 260 : 200;
        laps = PS > START_S ? (PS - START_S) / TRACK_LEN : 0;
        int steer = 0;
        if (HELD(PAD_LEFT) || stick_x < 0) steer = 1;      /* left = +n */
        if (HELD(PAD_RIGHT) || stick_x > 0) steer = -1;
        plat += steer * 5;
        if (plat > 225) plat = 225; if (plat < -225) plat = -225;
        /* any face button lays dominoes behind Dom while held */
        if (HELD(PAD_CROSS) || HELD(PAD_CIRCLE) || HELD(PAD_SQUARE) || HELD(PAD_TRIANGLE)) {
            int last = ndom ? dom[ndom - 1].us : -9999;
            if (PS - last >= SPACING) place_domino();
            if (supply <= 0 && (frame_no & 31) == 0) say("OUT OF DOMINOES! GRAB A BOX", 40);
        }
        int sx = wrap_s(PS);
        /* recover tiles: stamina back to full */
        for (int i = 0; i < NRECOVER; i++) {
            int ds = sdiff(sx, RECOVER[i].s), dl = plat - RECOVER[i].lat;
            if (ds > -40 && ds < 40 && dl > -60 && dl < 60 && stam < STAM_MAX) { stam = STAM_MAX; say("STAMINA FULL!", 60); chime(); }
        }
        /* reset tile: wipes standing dominoes and arms of tricks not yet fired */
        if (reset_cool > 0) reset_cool--;
        for (int i = 0; i < NRESET; i++) {
            int ds = sdiff(sx, RESET_T[i].s), dl = plat - RESET_T[i].lat;
            if (ds > -40 && ds < 40 && dl > -50 && dl < 50 && reset_cool == 0) {
                ndom = 0; chain_on = 0; chain_done = 0; chain_i = 0; reset_cool = 90;
                for (int g = 0; g < NGAD; g++) if (gad[g].armed && !gad[g].fired) { gad[g].armed = 0; gad[g].dom_i = -1; }
                say("RESET! DOMINOES CLEARED", 80); sfx(a_noise, getSPUSampleRate(12000), 0x2800);
            }
        }
        for (int i = 0; i < NCRATE; i++) if (!crate[i].taken) {
            int ds = sdiff(sx, crate[i].s), dl = plat - crate[i].lat;
            if (ds > -40 && ds < 40 && dl > -55 && dl < 55) { crate[i].taken = 1; supply += 60; say("DOMINO BOX +60", 60); chime(); }
        }
        if (!pdown && !pinv) {
            for (int i = 0; i < NSHOP; i++) {
                int lat = (SIN(shop[i].ph) * shop[i].amp) >> 12;
                int ds = sdiff(sx, shop[i].s), dl = plat - lat;
                if (ds > -36 && ds < 36 && dl > -44 && dl < 44) { pdown = 1; say("OOF! WATCH OUT", 60); sfx(a_thud, getSPUSampleRate(14000), 0x3fff); break; }
            }
        }
        /* stamina drains while running; zero is GAME OVER */
        if (stam > 0) stam--;
        if (stam <= 0) {
            state = ST_FAIL; fail_reason = 1; timer = 0; music_on = 0;
            say("GAME OVER", 120); sfx(a_thud, getSPUSampleRate(8000), 0x3fff);
            return;
        }
        if (supply <= 0 && ndom == 0) {
            state = ST_FAIL; fail_reason = 2; timer = 0; music_on = 0;
            sfx(a_thud, getSPUSampleRate(8000), 0x3fff);
            return;
        }
        /* a full lap back to the first standing domino bumps it and starts the chain */
        if (ndom > 0 && dom[0].state == 0 && PS >= dom[0].us + TRACK_LEN) start_chain();
    }
    for (int i = 0; i < NSHOP; i++) shop[i].ph = (shop[i].ph + shop[i].spd) & 4095;
    for (int g = 0; g < NGAD; g++) if (gad[g].fired) {
        gad[g].t++;
        int x, z, a; track_pos(gad[g].s, gad[g].prop_lat, &x, &z, &a);
        if (g == G_SLUSHIE && gad[g].t < 90 && (gad[g].t & 1)) spawn(x, 160, z, rnd(60) - 30, 150 + rnd(60), rnd(60) - 30, 60, rnd(2) ? 60 : 230, rnd(2) ? 120 : 50, rnd(2) ? 240 : 60, 40, 0);
    }
}

/* ------------------------------------------------------------ main */
static int orbit;
static void game_frame(void) {
    frame_no++;
    txt_row = 0;
    read_pad();
#ifdef NR_AUTOTEST
    if (autopilot) { uint16_t keep = btn_prev; bot(); btn_prev = keep; }
#endif
    music_tick();
    if (msg_t > 0) msg_t--;
    timer++;
    switch (state) {
    case ST_TITLE:
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE)) { state = ST_MENU; menu_i = 0; timer = 0; beep(72, 8, 0x2800); }
        break;
    case ST_MENU:
        if (PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { menu_i = menu_i == 0 ? 2 : 0; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_TITLE; timer = 0; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE)) {
            if (menu_i == 0) {
                if (show_intro && !intro_seen) intro_begin(ST_SELECT);
                else { load_stage(0); state = ST_SELECT; timer = 0; }
            } else if (menu_i == 2) { state = ST_OPTIONS; opt_i = 0; timer = 0; }
            beep(72, 8, 0x2800);
        }
        break;
    case ST_OPTIONS:
        if (PRESSED(PAD_UP)) { opt_i = (opt_i + 5) % 6; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_DOWN)) { opt_i = (opt_i + 1) % 6; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT)) {
            if (opt_i == 2) { sound_on = !sound_on; if (sound_on) beep(72, 6, 0x2400); }
            else if (opt_i == 3) show_intro = !show_intro;
            beep(72, 6, 0x2400);
        }
        if (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE)) {
            if (opt_i == 2) sound_on = !sound_on;
            else if (opt_i == 3) show_intro = !show_intro;
            else if (opt_i == 1) { state = ST_RANKING; timer = 0; }
            else if (opt_i == 4) { state = ST_HOWTO; timer = 0; }
            else if (opt_i == 5) { state = ST_MENU; timer = 0; }
            beep(72, 6, 0x2400);
        }
        if (PRESSED(PAD_START) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_MENU; timer = 0; beep(72, 6, 0x2400); }
        break;
    case ST_RANKING:
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_OPTIONS; timer = 0; beep(72, 6, 0x2400); }
        break;
    case ST_HOWTO:
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_SELECT)) { state = ST_OPTIONS; timer = 0; beep(72, 6, 0x2400); }
        break;
    case ST_INTRO:
        update_intro();
        break;
    case ST_SELECT:
        if (PRESSED(PAD_LEFT)) { character = (character + 4) % 5; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_RIGHT)) { character = (character + 1) % 5; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_MENU; timer = 0; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE)) {
            dot_top = CDEF[character][0]; dot_bot = CDEF[character][1]; dot_sel = 0;
            state = ST_NUMBER; timer = 0; beep(72, 8, 0x2800);
        }
        break;
    case ST_NUMBER:
        if (PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { dot_sel ^= 1; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_LEFT)) { int *d = dot_sel ? &dot_bot : &dot_top; *d = (*d + 9) % 10; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_RIGHT)) { int *d = dot_sel ? &dot_bot : &dot_top; *d = (*d + 1) % 10; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_SELECT; timer = 0; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE)) { state = ST_SPEED; timer = 0; beep(72, 8, 0x2800); }
        break;
    case ST_SPEED:
        if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT) || PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { speed_sel ^= 1; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_NUMBER; timer = 0; beep(72, 6, 0x2400); }
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE)) { grand = 0; load_stage(0); state = ST_CARD; timer = 0; music_on = 0; beep(72, 8, 0x2800); }
        break;
    case ST_CARD:
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS)) { reset_level(); state = ST_COUNT; timer = 0; music_on = 0; beep(72, 8, 0x2800); }
        break;
    case ST_COUNT:
        if (timer % 60 == 0 && timer < 180) beep(72, 8, 0x2800);
        if (timer >= 180) { state = ST_RUN; timer = 0; beep(84, 20, 0x3000); music_on = 1; mstep = 0; }
        break;
    case ST_RUN:
        if (PRESSED(PAD_START)) { paused_from = state; state = ST_PAUSE; timer = 0; music_on = 0; beep(72, 8, 0x2800); break; }
        update_run();
        break;
    case ST_CHAIN:
        if (PRESSED(PAD_START)) { paused_from = state; state = ST_PAUSE; timer = 0; music_on = 0; beep(72, 8, 0x2800); break; }
        update_chain();
        break;
    case ST_PAUSE:
        if (PRESSED(PAD_START)) { state = paused_from; timer = 0; music_on = 1; beep(72, 8, 0x2800); }
        else if (PRESSED(PAD_SELECT)) { title_setup(); state = ST_TITLE; timer = 0; music_on = 1; }
        break;
    case ST_RESULT:
        if (timer > 60 && PRESSED(PAD_START)) {
            if (stage_i + 1 < NSTAGE) { load_stage(stage_i + 1); state = ST_CARD; timer = 0; music_on = 0; }
            else { state = ST_ENDING; timer = 0; music_on = 1; }
            beep(72, 8, 0x2800);
        }
        break;
    case ST_FAIL:
        if (pdown && pdown < 900) pdown += 60;
        if (timer > 60 && PRESSED(PAD_START)) { reset_level(); state = ST_COUNT; timer = 0; music_on = 0; beep(72, 8, 0x2800); }
        else if (timer > 60 && PRESSED(PAD_SELECT)) { title_setup(); state = ST_TITLE; timer = 0; music_on = 1; }
        break;
    case ST_ENDING:
        if (timer > 60 && PRESSED(PAD_START)) { title_setup(); state = ST_TITLE; timer = 0; music_on = 1; }
        break;
    }
    update_particles();
    if (state == ST_INTRO) { intro_draw(); ui_flush(); FntFlush(-1); flip(); return; }
    /* the front end screens: the original's zigzag mat, the white domino and the big block-letter titles */
    if (state == ST_TITLE || state == ST_MENU || state == ST_SELECT || state == ST_NUMBER || state == ST_SPEED || state == ST_OPTIONS || state == ST_HOWTO || state == ST_RANKING) {
        mat_bg(state == ST_TITLE || state == ST_MENU ? 0 : 1);
        setRGB0(&db[dba].draw, 170, 146, 108);
        if (state != ST_MENU && state != ST_OPTIONS && state != ST_HOWTO && state != ST_RANKING) {
            /* the camera looks down 25 degrees, so it sits high to centre the domino: camh = height_at_centre + 0.4663 * dist */
            int face = state == ST_TITLE || state == ST_SELECT;
            int dist = state == ST_TITLE ? 300 : state == ST_SPEED ? 260 : 220;
            int camh = state == ST_TITLE ? 296 : state == ST_SPEED ? 210 : 191;
            int bounce = (SIN(frame_no * 80) * 6) >> 12; if (bounce < 0) bounce = -bounce;
            set_camera(face ? dist : -dist, camh, 0, face ? 2048 : 0);
            draw_dom(0, 0, 0, bounce, frame_no * 20, 0, 0, face);
        }
        hud();
        ui_flush();
        FntFlush(-1);
        flip();
        return;
    }

    /* camera */
    int ws = wrap_s(PS);
    int px, pz, pa; track_pos(ws, plat, &px, &pz, &pa);
    int menu = state == ST_CARD || state == ST_ENDING;
    if (menu) {
        orbit += 4;
        int rad = state == ST_SELECT ? 300 : (state == ST_TITLE || state == ST_MENU) ? 420 : 380;
        int chh = state == ST_SELECT ? 150 : (state == ST_TITLE || state == ST_MENU) ? 190 : 175;
        int ox = px + ((COS(orbit) * rad) >> 12), oz = pz + ((SIN(orbit) * rad) >> 12);
        set_camera(ox, chh, oz, (orbit + 2048) & 4095);
    } else {
        int fs = ws, flat = plat;
        if (state == ST_CHAIN && chain_i < ndom) { fs = dom[chain_i].s; flat = dom[chain_i].lat; }
        if (state == ST_RESULT) { fs = FINISH_S - MU; flat = 0; }
        int cx, cz, ca, hx, hz, ha;
        track_pos(fs - 560, flat * 6 / 10, &cx, &cz, &ca);
        track_at(fs - MU, &hx, &hz, &ha);
        set_camera(cx, 400, cz, ha);
    }
    /* draw */
    backdrop();
    draw_floor();
    int base = menu ? ws : ((state == ST_CHAIN && chain_i < ndom) ? dom[chain_i].s : ws);
    draw_track(base - 6 * MU, base + 26 * MU);
    if (base + 26 * MU > TRACK_LEN) draw_track(0, base + 26 * MU - TRACK_LEN);
    draw_fixtures();
    draw_props();
    draw_dominoes();
    for (int i = 0; i < NSHOP; i++) draw_shopper(i);
    draw_dom(px, pz, pa, 0, prun, pdown, state == ST_RESULT, menu);
    draw_particles();
    hud();
    ui_flush();
    FntFlush(-1);
    flip();
}
static void game_init(void) {
    ResetGraph(0);
    notareal_psx_splash(nr_splash);       /* every Notareal ROM opens on the logo */
    init_display();
    InitGeom();
    gte_SetGeomOffset(SW / 2, SH / 2);
    gte_SetGeomScreen(180);
    InitPAD(pad_buff[0], 34, pad_buff[1], 34);
    StartPAD();
    ChangeClearPAD(0);
    init_sound();
    FntLoad(960, 0);
    FntOpen(0, 8, SW, SH - 8, 0, 1200);
    character = 0; speed_sel = 0; grand = 0; best = 0; orbit = 0; menu_i = 0; opt_i = 0;
    show_intro = 1; sound_on = 1; intro_seen = 0; dot_sel = 0; txt_row = 0;
    dot_top = CDEF[0][0]; dot_bot = CDEF[0][1];
    title_setup();
    state = ST_TITLE; music_on = 1;
}
int main(int argc, const char **argv) {
    (void)argc; (void)argv;
    game_init();
    while (1) game_frame();
    return 0;
}
