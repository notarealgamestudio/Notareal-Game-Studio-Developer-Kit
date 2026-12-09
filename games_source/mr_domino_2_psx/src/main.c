/* MR. DOMINO 2 - fan sequel slice (owner's personal project, NOTAREAL Game Studio).
 * PlayStation (PSn00bSDK).  Uses the original game's models/animation/textures ripped from the
 * owner's own disc by tools/export_assets.py (never committed).  World: 1 unit ~ 1 original unit,
 * Y up, 4096 = 1.0 / 360 deg.  Stage 1 floor + props, Mr. Domino with his real animation,
 * and a chain of dominoes to topple. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <psxgpu.h>
#include <psxgte.h>
#include <psxapi.h>
#include <psxpad.h>
#include <inline_c.h>
#include "sintab.h"

#define SW 320
#define SH 240
#define OT_LEN 1024
#define PKT_LEN (120 * 1024)
#define BARRIER() __asm__ volatile("" ::: "memory")
static inline int SIN(int a) { return SINTAB[a & 4095]; }
static inline int COS(int a) { return SINTAB[(a + 1024) & 4095]; }

extern const uint8_t floor_bin[], props_bin[], chars_bin[], anim_1_bin[];
extern const uint8_t s1_0_bin[], s1_1_bin[], s1_2_bin[], s1_y256_bin[], pal_bin[], char_tex_bin[];

typedef struct { uint16_t nv, np; int16_t cx, cy, cz, r; } OHDR;
typedef struct { uint8_t quad, tex; uint16_t idx[4]; uint8_t uv[8]; uint16_t tsb, clut; uint8_t rgb[3], pad[3]; } PRIM;
typedef struct { const OHDR *h; const SVECTOR *v; const PRIM *p; } OBJ;
#define MAXOBJ 100
static OBJ floorO[MAXOBJ], propO[MAXOBJ], charO[8];
static int nfloor, nprop, nchar;
static void load_model(const uint8_t *d, OBJ *o, int *n) {
    uint32_t cnt = *(const uint32_t *)d; d += 4; *n = cnt;
    for (uint32_t i = 0; i < cnt && i < MAXOBJ; i++) {
        o[i].h = (const OHDR *)d; d += sizeof(OHDR);
        o[i].v = (const SVECTOR *)d; d += o[i].h->nv * 8;
        o[i].p = (const PRIM *)d; d += o[i].h->np * sizeof(PRIM);
    }
}
/* animation clips */
static const uint8_t *clipf[16]; static int clipn[16], nclip, clipnv[16];
static void load_anim(const uint8_t *d) {
    nclip = *(const uint16_t *)d; d += 2;
    for (int i = 0; i < nclip && i < 16; i++) {
        clipn[i] = ((const uint16_t *)d)[0]; clipnv[i] = ((const uint16_t *)d)[1]; d += 4;
        clipf[i] = d; d += clipn[i] * clipnv[i] * 6;
    }
}

/* ---------------------------------------------------------------- display */
typedef struct { DISPENV disp; DRAWENV draw; uint32_t ot[OT_LEN]; uint8_t p[PKT_LEN]; } DB;
static DB db[2]; static int dba; static uint8_t *nextpri, *pktend;
static void init_display(void) {
    SetDefDispEnv(&db[0].disp, 0, 0, SW, SH); SetDefDrawEnv(&db[0].draw, 0, 240, SW, SH);
    SetDefDispEnv(&db[1].disp, 0, 240, SW, SH); SetDefDrawEnv(&db[1].draw, 0, 0, SW, SH);
    for (int i = 0; i < 2; i++) { setRGB0(&db[i].draw, 34, 22, 14); db[i].draw.isbg = 1; db[i].draw.dtd = 1; }
    dba = 0; nextpri = db[0].p; pktend = db[0].p + PKT_LEN - 64;
    ClearOTagR(db[0].ot, OT_LEN); ClearOTagR(db[1].ot, OT_LEN); PutDrawEnv(&db[0].draw);
}
static void flip(void) {
    DrawSync(0); VSync(0);
    PutDispEnv(&db[dba].disp); PutDrawEnv(&db[dba].draw); SetDispMask(1);
    DrawOTag(db[dba].ot + OT_LEN - 1);
    dba ^= 1; nextpri = db[dba].p; pktend = db[dba].p + PKT_LEN - 64; ClearOTagR(db[dba].ot, OT_LEN);
}

/* ---------------------------------------------------------------- camera + object matrices */
typedef struct { int m[3][3]; } M3;
static M3 CM; static int camx, camy, camz, camyaw;
static const int PITCH_S = 1731, PITCH_C = 3712;
static void set_camera(int x, int y, int z, int yaw) {
    camx = x; camy = y; camz = z; camyaw = yaw & 4095;
    int s = SIN(yaw), c = COS(yaw);
    CM.m[0][0] = s;  CM.m[0][1] = 0;        CM.m[0][2] = -c;
    CM.m[1][0] = -(c * PITCH_S >> 12); CM.m[1][1] = -PITCH_C; CM.m[1][2] = -(s * PITCH_S >> 12);
    CM.m[2][0] = c * PITCH_C >> 12;   CM.m[2][1] = -PITCH_S; CM.m[2][2] = s * PITCH_C >> 12;
}
/* object = R(yaw about Y) * R(tilt about X);  GTE gets CM*obj and CM*(pos-cam) */
static void set_object(int px, int py, int pz, int yaw, int tilt) {
    int sy = SIN(yaw), cy = COS(yaw), st = SIN(tilt), ct = COS(tilt);
    int O[3][3];   /* Ry * Rx */
    O[0][0] = cy;  O[0][1] = (sy * st) >> 12;  O[0][2] = (sy * ct) >> 12;
    O[1][0] = 0;   O[1][1] = ct;               O[1][2] = -st;
    O[2][0] = -sy; O[2][1] = (cy * st) >> 12;  O[2][2] = (cy * ct) >> 12;
    MATRIX m;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++)
        m.m[i][j] = (CM.m[i][0] * O[0][j] + CM.m[i][1] * O[1][j] + CM.m[i][2] * O[2][j]) >> 12;
    int dx = px - camx, dy = py - camy, dz = pz - camz;
    for (int i = 0; i < 3; i++) m.t[i] = (CM.m[i][0] * dx + CM.m[i][1] * dy + CM.m[i][2] * dz) >> 12;
    BARRIER(); gte_SetRotMatrix(&m); gte_SetTransMatrix(&m);
}
static inline int view_depth(int x, int z) {
    int s = SIN(camyaw), c = COS(camyaw); return ((x - camx) * c + (z - camz) * s) >> 12;
}

/* draw every prim of an object with the current GTE matrices.  vtx overrides o->v (animation). */
static int tsb_ov = -1, clut_ov = -1;   /* texture override for characters */
static void draw_obj(const OBJ *o, const SVECTOR *vtx, int zbias) {
    const PRIM *pr = o->p; const SVECTOR *v = vtx ? vtx : o->v;
    for (int i = 0; i < o->h->np; i++, pr++) {
        if (nextpri + 64 >= pktend) return;
        int z0, z1, z2, z3 = 0, za;
        BARRIER();
        gte_ldv3(&v[pr->idx[0]], &v[pr->idx[1]], &v[pr->idx[2]]);
        gte_rtpt();
        gte_stsz3(&z0, &z1, &z2);
        if (z0 < 30 || z1 < 30 || z2 < 30) continue;
        if (pr->quad) {
            POLY_FT4 *p = (POLY_FT4 *)nextpri;
            gte_stsxy3(&p->x0, &p->x1, &p->x2);
            gte_ldv0(&v[pr->idx[3]]); gte_rtps(); gte_stsz(&z3);
            if (z3 < 30) continue;
            gte_stsxy(&p->x3);
            int mnx = p->x0, mxx = p->x0, mny = p->y0, mxy = p->y0;
            short xs[3] = {p->x1, p->x2, p->x3}, ys[3] = {p->y1, p->y2, p->y3};
            for (int k = 0; k < 3; k++) { if (xs[k] < mnx) mnx = xs[k]; if (xs[k] > mxx) mxx = xs[k]; if (ys[k] < mny) mny = ys[k]; if (ys[k] > mxy) mxy = ys[k]; }
            if (mxx < 0 || mnx >= SW || mxy < 0 || mny >= SH || mxx - mnx > 600 || mxy - mny > 400) continue;
            za = (z0 + z1 + z2 + z3) >> 2;
            if (pr->tex) { setPolyFT4(p); setUV4(p, pr->uv[0], pr->uv[1], pr->uv[2], pr->uv[3], pr->uv[4], pr->uv[5], pr->uv[6], pr->uv[7]);
                p->tpage = tsb_ov >= 0 ? tsb_ov : pr->tsb; p->clut = clut_ov >= 0 ? clut_ov : pr->clut; setRGB0(p, 128, 128, 128);
                int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
                addPrim(db[dba].ot + ot, p); nextpri += sizeof(POLY_FT4);
            } else { POLY_F4 *f = (POLY_F4 *)p; /* same x/y fields; recopy */
                short x0 = p->x0, y0 = p->y0, x1 = p->x1, y1 = p->y1, x2 = p->x2, y2 = p->y2, x3 = p->x3, y3 = p->y3;
                setPolyF4(f); f->x0 = x0; f->y0 = y0; f->x1 = x1; f->y1 = y1; f->x2 = x2; f->y2 = y2; f->x3 = x3; f->y3 = y3;
                setRGB0(f, pr->rgb[0], pr->rgb[1], pr->rgb[2]);
                int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
                addPrim(db[dba].ot + ot, f); nextpri += sizeof(POLY_F4); }
        } else {
            POLY_FT3 *p = (POLY_FT3 *)nextpri;
            gte_stsxy3(&p->x0, &p->x1, &p->x2);
            int mnx = p->x0, mxx = p->x0, mny = p->y0, mxy = p->y0;
            short xs[2] = {p->x1, p->x2}, ys[2] = {p->y1, p->y2};
            for (int k = 0; k < 2; k++) { if (xs[k] < mnx) mnx = xs[k]; if (xs[k] > mxx) mxx = xs[k]; if (ys[k] < mny) mny = ys[k]; if (ys[k] > mxy) mxy = ys[k]; }
            if (mxx < 0 || mnx >= SW || mxy < 0 || mny >= SH || mxx - mnx > 600 || mxy - mny > 400) continue;
            za = (z0 + z1 + z2) / 3;
            if (pr->tex) { setPolyFT3(p); setUV3(p, pr->uv[0], pr->uv[1], pr->uv[2], pr->uv[3], pr->uv[4], pr->uv[5]);
                p->tpage = tsb_ov >= 0 ? tsb_ov : pr->tsb; p->clut = clut_ov >= 0 ? clut_ov : pr->clut; setRGB0(p, 128, 128, 128);
                int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
                addPrim(db[dba].ot + ot, p); nextpri += sizeof(POLY_FT3);
            } else { POLY_F3 *f = (POLY_F3 *)p;
                short x0 = p->x0, y0 = p->y0, x1 = p->x1, y1 = p->y1, x2 = p->x2, y2 = p->y2;
                setPolyF3(f); f->x0 = x0; f->y0 = y0; f->x1 = x1; f->y1 = y1; f->x2 = x2; f->y2 = y2;
                setRGB0(f, pr->rgb[0], pr->rgb[1], pr->rgb[2]);
                int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
                addPrim(db[dba].ot + ot, f); nextpri += sizeof(POLY_F3); }
        }
    }
}

/* ---------------------------------------------------------------- VRAM */
static void upload(const void *d, int x, int y, int w, int h) { RECT r = {x, y, w, h}; LoadImage(&r, (uint32_t *)d); DrawSync(0); }
#define CHAR_PAGE_X 832
static void load_vram(void) {
    upload(s1_0_bin, 320, 0, 128, 256); upload(s1_1_bin, 448, 0, 128, 256); upload(s1_2_bin, 576, 0, 128, 256);
    upload(s1_y256_bin, 320, 256, 128, 224);
    upload(pal_bin, 64, 480, 704, 32);
    upload(char_tex_bin, CHAR_PAGE_X, 0, 128, 224);          /* character sheet = STAGE13/B1305: 512x224 4bpp (smile head, pip belly, other faces) */
    static uint16_t ramp[16];
    for (int i = 0; i < 16; i++) { int g = i * 31 / 15; ramp[i] = (g << 10) | (g << 5) | g; if (i == 0) ramp[i] = 0x0421; }
    upload(ramp, CHAR_PAGE_X, 480, 16, 1);
    /* domino body = white with dark pips (the original swaps this palette in at run time) */
    static uint16_t dpal[16];
    for (int i = 0; i < 16; i++) { int g = (i == 9 || i >= 10) ? 30 : (i * 3); dpal[i] = (g << 10) | (g << 5) | g; } dpal[0] = 0x0421;
    upload(dpal, CHAR_PAGE_X, 481, 16, 1);
}

/* ---------------------------------------------------------------- game state */
static uint8_t pad_buff[2][34]; static uint16_t btn, btn_prev;
static void read_pad(void) {
    PADTYPE *p = (PADTYPE *)pad_buff[0]; btn_prev = btn; btn = 0;
    if (p->stat == 0 && (p->type == 4 || p->type == 5 || p->type == 7)) btn = ~p->btn;
}
#define HELD(b) (btn & (b))
#define PRESSED(b) ((btn & (b)) && !(btn_prev & (b)))

#define ND 14
typedef struct { int x, z, yaw, tilt, vel, state; } DOM;     /* state 0 standing, 1 falling, 2 down */
static DOM dom[ND]; static int ndown, score;
static int px, pz, pyaw, pmove, pclip, pframe, ptick;
static int camyaw_t;
#define DOM_OBJ 11
#define DOMCLUT ((481 << 6) | (CHAR_PAGE_X / 16))
static void reset(void) {
    px = 560; pz = 2450; pyaw = 1024; pclip = 0; pframe = 0; score = 0; ndown = 0; camyaw_t = 3800;
    for (int i = 0; i < ND; i++) { dom[i].x = 500 + 0; dom[i].z = 2150 - 0; dom[i].yaw = 0; dom[i].tilt = 0; dom[i].vel = 0; dom[i].state = 0; }
    /* a gently curving line along the bottom of the ring track; each domino faces the next */
    for (int i = 0; i < ND; i++) { dom[i].x = 700 + i * 60; dom[i].z = 2450; dom[i].yaw = 3072;   /* pip face (+z) toward the player; falls toward +x via negative tilt */ }
}
static void update(void) {
    int ax = 0, az = 0;
    if (HELD(PAD_L1)) camyaw_t += 40; if (HELD(PAD_R1)) camyaw_t -= 40;
    int s = SIN(camyaw_t), c = COS(camyaw_t);
    int fx = c, fz = s, rx = s, rz = -c;              /* camera forward / right */
    if (HELD(PAD_UP)) { ax += fx; az += fz; } if (HELD(PAD_DOWN)) { ax -= fx; az -= fz; }
    if (HELD(PAD_RIGHT)) { ax += rx; az += rz; } if (HELD(PAD_LEFT)) { ax -= rx; az -= rz; }
    pmove = (ax || az);
    if (pmove) {
        int sp = HELD(PAD_CIRCLE) ? 14 : 8;
        int nx = px + ((ax * sp) >> 12) / (ax && az ? 1 : 1), nz = pz + ((az * sp) >> 12);
        /* normalise roughly: diagonals use sum of two unit vectors */
        int l = (ax && az) ? 5800 : 4096; nx = px + (ax * sp) / l; nz = pz + (az * sp) / l;
        int blocked = 0;
        for (int i = 0; i < ND; i++) if (dom[i].state == 0) { int dx = nx - dom[i].x, dz = nz - dom[i].z; if (dx * dx + dz * dz < 45 * 45) blocked = 1; }
        if (!blocked) { px = nx; pz = nz; }
        /* face the move direction: yaw so that model +z... model faces +Z at yaw 0 */
        int target = 0; { int a = ax, b = az; /* atan2 via table search */
            int best = 0, bd = -999999; for (int t = 0; t < 4096; t += 32) { int d = (SIN(t) * a + COS(t) * b) >> 12; if (d > bd) { bd = d; best = t; } } target = best; }
        int diff = ((target - pyaw + 2048) & 4095) - 2048; pyaw = (pyaw + diff / 4) & 4095;
        if (++ptick >= 3) { ptick = 0; pframe++; }
    } else pframe = 0;
    if (PRESSED(PAD_L2) && nclip) { pclip = (pclip + 1) % nclip; pframe = 0; }
    /* push: X near the first domino starts the chain */
    if (PRESSED(PAD_CROSS) && dom[0].state == 0) { int dx = px - dom[0].x, dz = pz - dom[0].z; if (dx * dx + dz * dz < 170 * 170) { dom[0].state = 1; dom[0].vel = 6; } }
    for (int i = 0; i < ND; i++) if (dom[i].state == 1) {
        dom[i].vel += 3; dom[i].tilt += dom[i].vel;
        if (i + 1 < ND && dom[i + 1].state == 0 && dom[i].tilt > 250) { dom[i + 1].state = 1; dom[i + 1].vel = dom[i].vel / 2 + 4; score += 40; }
        if (dom[i].tilt >= 980) { dom[i].tilt = 980; dom[i].state = 2; ndown++; if (i == ND - 1) score += 40; }
    }
    int cyaw = camyaw_t;
    set_camera(px - ((COS(cyaw) * 650) >> 12), 520, pz - ((SIN(cyaw) * 650) >> 12), cyaw);
}

static SVECTOR pose[128];
static void draw_all(void) {
    set_object(0, 0, 0, 0, 0);
    int s = SIN(camyaw), c = COS(camyaw);
    for (int i = 0; i < nfloor; i++) {
        const OHDR *h = floorO[i].h;
        int dx = h->cx - camx, dz = h->cz - camz;
        int d = (dx * c + dz * s) >> 12, side = (dx * s - dz * c) >> 12; if (side < 0) side = -side;
        if (d < -h->r || d > 3400 + h->r || side > d + d / 2 + h->r + 400) continue;
        draw_obj(&floorO[i], 0, 14);
    }
    for (int i = 0; i < ND; i++) {
        int dx = dom[i].x - camx, dz = dom[i].z - camz; int d = (dx * c + dz * s) >> 12;
        if (d < -200 || d > 3400) continue;
        set_object(dom[i].x, 0, dom[i].z, dom[i].yaw, -dom[i].tilt);
        clut_ov = DOMCLUT; draw_obj(&propO[DOM_OBJ], 0, 0); clut_ov = -1;
    }
    /* Mr. Domino */
    if (nclip) {
        int n = clipn[pclip], nv = clipnv[pclip], f = pframe % n;
        const int16_t *d = (const int16_t *)(clipf[pclip] + f * nv * 6);
        const SVECTOR *b = charO[0].v;
        for (int i = 0; i < nv && i < 128; i++) { pose[i].vx = b[i].vx + d[i * 3]; pose[i].vy = b[i].vy + d[i * 3 + 1]; pose[i].vz = b[i].vz + d[i * 3 + 2]; pose[i].pad = 0; }
        set_object(px, 0, pz, pyaw, 0);
        tsb_ov = (CHAR_PAGE_X / 64); clut_ov = (480 << 6) | (CHAR_PAGE_X / 16);
        draw_obj(&charO[0], pose, -30);
        tsb_ov = -1; clut_ov = -1;
    }
}

int main(int argc, const char **argv) {
    ResetGraph(0);
    init_display();
    InitGeom();
    gte_SetGeomOffset(SW / 2, SH / 2);
    gte_SetGeomScreen(300);
    InitPAD(pad_buff[0], 34, pad_buff[1], 34); StartPAD(); ChangeClearPAD(0);
    load_vram();
    FntLoad(960, 0); FntOpen(8, 8, SW - 16, SH - 16, 0, 400);
    load_model(floor_bin, floorO, &nfloor); load_model(props_bin, propO, &nprop); load_model(chars_bin, charO, &nchar);
    load_anim(anim_1_bin);
    reset();
    int frame = 0;
    while (1) {
        frame++; read_pad();
        if (PRESSED(PAD_START)) reset();
        update();
        draw_all();
        FntPrint(-1, "MR. DOMINO 2   POINTS %d   DOWN %d/%d\n", score, ndown, ND);
        if (!(ndown) && (frame & 32)) FntPrint(-1, "\nWALK TO THE FIRST DOMINO AND PRESS X\n");
        if (ndown == ND) FntPrint(-1, "\nSTAGE CLEAR!  PRESS START\n");
        FntPrint(-1, "\nMOVE D-PAD  RUN O  CAM L1/R1  ANIM L2 (%d)\n", pclip);
        FntFlush(-1);
        flip();
    }
    return 0;
}
