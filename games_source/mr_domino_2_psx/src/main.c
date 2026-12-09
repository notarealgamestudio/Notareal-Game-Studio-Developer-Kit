/* NO ONE CAN STOP MR. DOMINO 2 - fan sequel (owner's personal project, NOTAREAL Game Studio).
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
#include <stdarg.h>
#include <inline_c.h>
#include "sintab.h"
#include "tracks.h"

#define SW 320
#define SH 240
#define OT_LEN 1024
#define PKT_LEN (120 * 1024)
#define BARRIER() __asm__ volatile("" ::: "memory")
static inline int SIN(int a) { return SINTAB[a & 4095]; }
static inline int COS(int a) { return SINTAB[(a + 1024) & 4095]; }

extern const uint8_t floor_bin[], props_bin[], chars_bin[], heights_bin[];
extern const uint8_t anim_1_bin[], anim_2_bin[], anim_3_bin[], anim_4_bin[], anim_5_bin[];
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
/* each of the original's five characters has its own mesh and its own animation file (CHARA/DOMINO0n.DMN) */
static void load_character_anim(int c) {
    static const uint8_t *const ANIM[5] = {anim_1_bin, anim_2_bin, anim_3_bin, anim_4_bin, anim_5_bin};
    load_anim(ANIM[c >= 0 && c < 5 ? c : 0]);
}

/* ---------------------------------------------------------------- display */
typedef struct { DISPENV disp; DRAWENV draw; uint32_t ot[OT_LEN]; uint8_t p[PKT_LEN]; } DB;
static DB db[2]; static int dba; static uint8_t *nextpri, *pktend;
static void init_display(void) {
    /* Each buffer draws into and displays the same VRAM area, as PSn00bSDK's own example does. */
    SetDefDispEnv(&db[0].disp, 0, 0, SW, SH); SetDefDrawEnv(&db[0].draw, 0, 0, SW, SH);
    SetDefDispEnv(&db[1].disp, 0, 240, SW, SH); SetDefDrawEnv(&db[1].draw, 0, 240, SW, SH);
    for (int i = 0; i < 2; i++) { setRGB0(&db[i].draw, 34, 22, 14); db[i].draw.isbg = 1; db[i].draw.dtd = 1; }
    dba = 0; nextpri = db[0].p; pktend = db[0].p + PKT_LEN - 64;
    ClearOTagR(db[0].ot, OT_LEN); ClearOTagR(db[1].ot, OT_LEN); PutDrawEnv(&db[0].draw);
}
static void flip(void) {
    DrawSync(0); VSync(0);
    PutDrawEnv(&db[dba].draw);
    DrawOTag(db[dba].ot + OT_LEN - 1);             /* the world and, in bucket 0, the HUD text on top of it */
    PutDispEnv(&db[dba].disp); SetDispMask(1);     /* show that buffer from the next vblank */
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

/* ---------------------------------------------------------------- pad */
static uint8_t pad_buff[2][34]; static uint16_t btn, btn_prev;
static void read_pad(void) {
    PADTYPE *p = (PADTYPE *)pad_buff[0]; btn_prev = btn; btn = 0;
    if (p->stat == 0 && (p->type == 4 || p->type == 5 || p->type == 7)) btn = ~p->btn;
}
#define HELD(b) (btn & (b))
#define PRESSED(b) ((btn & (b)) && !(btn_prev & (b)))

/* ---------------------------------------------------------------- course + floor height */
static void track_at(int s, int *x, int *z, int *a) {
    while (s < 0) s += T1_LEN; while (s >= T1_LEN) s -= T1_LEN;
    int i = s / TRACK_STEP, f = s % TRACK_STEP;
    *x = T1_X[i] + (T1_X[i + 1] - T1_X[i]) * f / TRACK_STEP;
    *z = T1_Z[i] + (T1_Z[i + 1] - T1_Z[i]) * f / TRACK_STEP;
    int a0 = T1_A[i], a1 = T1_A[i + 1], da = ((a1 - a0 + 2048) & 4095) - 2048;
    *a = (a0 + da * f / TRACK_STEP) & 4095;
}
static void track_pos(int s, int lat, int *x, int *z, int *a) {   /* lat > 0 = left of travel */
    int tx, tz, ta; track_at(s, &tx, &tz, &ta);
    *x = tx + ((SIN(ta) * lat) >> 12); *z = tz - ((COS(ta) * lat) >> 12); *a = ta;
}
static const int16_t *HG; static int HX0, HZ0, HC, HNX, HNZ;
static int floor_y(int x, int z) {
    int gx = (x - HX0) / HC, gz = (z - HZ0) / HC;
    if (gx < 0 || gz < 0 || gx >= HNX || gz >= HNZ) return 0;
    int h = HG[gz * HNX + gx]; return h < -1000 ? 0 : h;
}

/* ---------------------------------------------------------------- game state */
#define SPACING 60                /* distance between laid dominoes */
#define MAXGAP 150                /* a neighbour further than this is a real gap and stops the chain */
#define MAXD 400
#define FALL_MAX 900              /* a domino is flat at this lean (of 4096) */
#define FALL_NEXT 460             /* the next domino starts at this lean: about 8 frames a domino */
#define CHAIN_GROW 46             /* lean added a frame by the falling domino's foot */
#define CHAIN_DIV 10              /* and it speeds up as it leans: + tilt / this */
#define CHAIN_FINALE_GROW 320     /* at the finish the line topples much faster, so the show does not drag */
#define LAT_MAX 380
#define PICK_ALONG 70             /* how close (along the course) a box or trick pad must be */
#define PICK_SIDE 150             /* how far to the side it can still be reached */
#define SPD_SLOW 200              /* 16ths of a unit a frame: the options screen's SLOW */
#define SPD_FAST 280              /* FAST */
#define SPD_DASH 60               /* Circle is a dash on top of either speed */
typedef struct { short s, lat, x, y, z, a, tilt, state, trick; } dom_t;   /* state 0 stand, 1 falling, 2 down */
static dom_t dom[MAXD];
static int ndom, chain_i, chain_on, chain_wait, supply;
enum { ST_TITLE, ST_SELECT, ST_SPEED, ST_COUNT, ST_RUN, ST_FINALE, ST_RESULT, ST_FAIL, ST_PAUSE };
static int state, timer, frame_no, score, tricks, best, fail_reason;
static int character;        /* 0-4: the five characters of the original's select screen */
static int speed_sel;        /* 0 = SLOW, 1 = FAST, as on the original's options screen */
static int paused_from;      /* the state START paused out of */
static const char *const CNAME[5] = {"MR. DOMINO", "MISS DOMINO", "BRUCE", "PIERRE", "DAM?"};
static const char *const CORD[10] = {"1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH", "9TH", "10TH"};
/* placing on the results screen, from the final points (no original table is decoded yet) */
static int placing(int s) {
    if (s >= 7000) return 1; if (s >= 6000) return 2; if (s >= 5000) return 3; if (s >= 4500) return 4;
    if (s >= 4000) return 5; if (s >= 2500) return 6; if (s >= 1500) return 7; if (s >= 1000) return 8;
    if (s >= 500) return 9; return 10;
}
static int ps16, plat, pfin, pcaught, py, pyaw, pframe, ptick, laps;
#define PS (ps16 >> 4)
#define FINISH_S (T1_LEN - 200)
static char msg[40]; static int msg_t;
static void say(const char *s, int t) { strncpy(msg, s, 39); msg[39] = 0; msg_t = t; }

/* gadgets: a trick pad on the course; a domino laid on it arms the gadget, the chain fires it */
#define NGAD 4
static const char *GNAME[NGAD] = {"DICE ROLL", "CHIP TOWER", "LUCKY DICE", "HIGH ROLLER"};
typedef struct { int s, lat, prop, armed, dom_i, fired, t; } gad_t;
static gad_t gad[NGAD] = {{1600, 200, 6}, {5200, -220, 30}, {9000, 180, 7}, {12800, -200, 8}};
/* domino boxes: +30 dominoes */
#define NBOX 7
typedef struct { int s, lat, taken; } box_t;
static box_t boxes[NBOX] = {{1200, 0}, {3200, -120}, {5400, 120}, {7400, 0}, {9600, -120}, {11800, 120}, {13600, 0}};

static void reset_level(void) {
    ndom = 0; chain_i = 0; chain_on = 0; chain_wait = 0; supply = 88;
    ps16 = 300 << 4; plat = 0; pfin = 0; pcaught = 0; pframe = 0; laps = 0;
    score = 0; tricks = 0; msg_t = 0; fail_reason = 0;
    for (int g = 0; g < NGAD; g++) { gad[g].armed = 0; gad[g].dom_i = -1; gad[g].fired = 0; gad[g].t = 0; }
    for (int i = 0; i < NBOX; i++) boxes[i].taken = 0;
    int x, z, a; track_pos(PS, 0, &x, &z, &a); py = floor_y(x, z); pyaw = (1024 - a) & 4095;
}
static void place_domino(void) {
    if (ndom >= MAXD || supply <= 0) return;
    dom_t *d = &dom[ndom]; int x, z, a; track_pos(PS, plat, &x, &z, &a);
    d->s = PS; d->lat = plat; d->x = x; d->z = z; d->y = floor_y(x, z); d->a = a; d->tilt = 0; d->state = 0; d->trick = -1;
    for (int g = 0; g < NGAD; g++) if (!gad[g].armed && !gad[g].fired) {
        int ds = PS - gad[g].s, dl = plat - gad[g].lat;
        if (ds > -PICK_ALONG && ds < PICK_ALONG && dl > -PICK_SIDE && dl < PICK_SIDE) { gad[g].armed = 1; gad[g].dom_i = ndom; d->trick = g; char b[40]; sprintf(b, "TRICK SET: %s", GNAME[g]); say(b, 70); }
    }
    ndom++; supply--;
}
static void update_chain(void) {
    if (!chain_on || chain_i >= ndom) return;
    int grow = (state == ST_FINALE) ? CHAIN_FINALE_GROW : CHAIN_GROW;
    for (int i = 0; i < ndom; i++) {          /* every domino behind the head keeps falling to flat */
        dom_t *e = &dom[i];
        if (e->state == 1) { e->tilt += grow + e->tilt / CHAIN_DIV; if (e->tilt >= FALL_MAX) { e->tilt = FALL_MAX; e->state = 2; } }
    }
    dom_t *d = &dom[chain_i];
    if (d->state == 0) {
        d->state = 1; score += 10;
        if (d->trick >= 0) { gad_t *g = &gad[d->trick]; g->fired = 1; g->t = 0; tricks++; score += 500; char b[40]; sprintf(b, "%s! +500", GNAME[d->trick]); say(b, 80); }
    }
    if (d->tilt >= FALL_NEXT) {
        if (chain_i + 1 < ndom) {
            dom_t *n = &dom[chain_i + 1]; int dx = n->x - d->x, dz = n->z - d->z;
            if (dx * dx + dz * dz > MAXGAP * MAXGAP) { if (state == ST_RUN || state == ST_FINALE) { state = ST_FAIL; fail_reason = 2; timer = 0; } return; }
            chain_i++;
        } else if (state == ST_RUN) {
            /* the chain has reached the last domino laid: it caught him, he stopped laying, or he has none left */
            int close = (PS - d->s) < 2 * SPACING;
            state = ST_FAIL; timer = 0;
            fail_reason = close ? 1 : (supply <= 0 ? 3 : 4);
        } else if (state == ST_FINALE) {
            state = ST_RESULT; timer = 0; score += 2000 + (tricks == NGAD ? 3000 : 0); if (score > best) best = score;
            say("GOAL!", 120);
        }
    }
}
static void update_run(void) {
    if (!pfin) {
        int spd = (speed_sel ? SPD_FAST : SPD_SLOW) + (HELD(PAD_CIRCLE) ? SPD_DASH : 0);   /* 16ths of a unit per frame */
        ps16 += spd;
        if (HELD(PAD_LEFT)) plat += 7; if (HELD(PAD_RIGHT)) plat -= 7;
        if (plat > LAT_MAX) plat = LAT_MAX; if (plat < -LAT_MAX) plat = -LAT_MAX;
        if (HELD(PAD_CROSS)) {
            int last = ndom ? dom[ndom - 1].s : -9999;
            if (PS - last >= SPACING) place_domino();
            if (supply <= 0 && (frame_no & 31) == 0) say("GRAB A BOX!", 40);
        }
        if (++ptick >= 3) { ptick = 0; pframe++; }
        if (PS >= FINISH_S) {
            pfin = 1; state = ST_FINALE; say("FINISH! WATCH THE CHAIN...", 120);
            if (!chain_on) chain_on = 1;
        }
    }
    for (int i = 0; i < NBOX; i++) if (!boxes[i].taken) {
        int ds = PS - boxes[i].s, dl = plat - boxes[i].lat;
        if (ds > -PICK_ALONG && ds < PICK_ALONG && dl > -PICK_SIDE && dl < PICK_SIDE) { boxes[i].taken = 1; supply += 40; say("+40 DOMINOES", 60); }
    }
    if (!chain_on && ++chain_wait > 150 && ndom) { chain_on = 1; say("HERE COMES THE CHAIN!", 60); }
    update_chain();
    for (int g = 0; g < NGAD; g++) if (gad[g].fired) gad[g].t++;
    int x, z, a; track_pos(PS, plat, &x, &z, &a);
    int ty = floor_y(x, z); py += (ty - py) / 3;
    int want = (1024 - a) & 4095,   /* back to the camera, smile forward */ diff = ((want - pyaw + 2048) & 4095) - 2048; pyaw = (pyaw + diff / 3) & 4095;
}

/* ---------------------------------------------------------------- drawing */
#define DOM_OBJ 11
#define DOMCLUT ((481 << 6) | (CHAR_PAGE_X / 16))
#define VIEWD 3400
static SVECTOR pose[128];
static int visible(int x, int z, int r) {
    int s = SIN(camyaw), c = COS(camyaw), dx = x - camx, dz = z - camz;
    int d = (dx * c + dz * s) >> 12, side = (dx * s - dz * c) >> 12; if (side < 0) side = -side;
    return !(d < -r || d > VIEWD + r || side > d + d / 2 + r + 300);
}
static void draw_world(void) {
    set_object(0, 0, 0, 0, 0);
    for (int i = 0; i < nfloor; i++) { const OHDR *h = floorO[i].h; if (visible(h->cx, h->cz, h->r)) draw_obj(&floorO[i], 0, 14); }
    /* dominoes: pip face toward the runner, fall the way he ran */
    for (int i = 0; i < ndom; i++) {
        dom_t *d = &dom[i]; if (!visible(d->x, d->z, 120)) continue;
        set_object(d->x, d->y, d->z, (3072 - d->a) & 4095, -d->tilt);
        clut_ov = DOMCLUT; draw_obj(&propO[DOM_OBJ], 0, 0); clut_ov = -1;
    }
    /* trick pads (flat chevron tile prop) and gadget props */
    for (int g = 0; g < NGAD; g++) {
        int x, z, a; track_pos(gad[g].s, gad[g].lat, &x, &z, &a); if (!visible(x, z, 200)) continue;
        int y = floor_y(x, z);
        set_object(x, y + 2, z, (1024 - a) & 4095, 0); draw_obj(&propO[5], 0, 4);
        int hop = 0, spin = 0;
        if (gad[g].fired && gad[g].t < 60) { hop = (SIN(gad[g].t * 34) * 160) >> 12; if (hop < 0) hop = -hop; spin = gad[g].t * 90; }
        int gx, gz, ga; track_pos(gad[g].s + 40, gad[g].lat + (gad[g].lat > 0 ? 220 : -220), &gx, &gz, &ga);
        set_object(gx, floor_y(gx, gz) + 50 + hop, gz, spin, spin / 2); draw_obj(&propO[gad[g].prop], 0, 0);
    }
    for (int i = 0; i < NBOX; i++) if (!boxes[i].taken) {
        int x, z, a; track_pos(boxes[i].s, boxes[i].lat, &x, &z, &a); if (!visible(x, z, 120)) continue;
        set_object(x, floor_y(x, z) + 20 + ((SIN(frame_no * 40) * 12) >> 12), z, frame_no * 30, 1024);
        clut_ov = DOMCLUT; draw_obj(&propO[DOM_OBJ], 0, 0); clut_ov = -1;
    }
    /* the chosen character, with his own mesh and animation */
    if (nclip) {
        const OBJ *ch = &charO[character < nchar ? character : 0];
        int nvm = ch->h->nv;
        int c = pfin || state == ST_RESULT ? 6 : 1; if (c >= nclip) c = 0;
        int n = clipn[c], nv = clipnv[c], f = (state == ST_RUN || state == ST_COUNT) ? pframe % n : 0;
        const int16_t *d = (const int16_t *)(clipf[c] + f * nv * 6);
        /* the animation clips have 90 vertices; the characters with more keep their rest position on the rest */
        for (int i = 0; i < nvm && i < 128; i++) {
            pose[i] = ch->v[i];
            if (i < nv) { pose[i].vx += d[i * 3]; pose[i].vy += d[i * 3 + 1]; pose[i].vz += d[i * 3 + 2]; }
        }
        int x, z, a; track_pos(PS, plat, &x, &z, &a);
        set_object(x, py, z, pyaw, state == ST_FAIL && fail_reason == 1 ? 900 : 0);
        tsb_ov = (CHAR_PAGE_X / 64); clut_ov = (480 << 6) | (CHAR_PAGE_X / 16);
        draw_obj(ch, pose, -30);
        tsb_ov = -1; clut_ov = -1;
    }
}
/* HUD text goes into the frame's ordering table with FntSort, the way PSn00bSDK's own example does it: text flushed
 * with FntFlush ignores the buffer's clip area and lands in the wrong framebuffer.  Bucket 0 is drawn last, so the
 * text sits on top of the world.  x is in pixels, y is the top of the 8-pixel line. */
static void hud_at(int x, int y, const char *fmt, ...) {
    char b[96];
    va_list ap;
    if (nextpri + 32 * sizeof(SPRT_8) + 128 >= pktend) return;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    nextpri = (uint8_t *)FntSort(db[dba].ot, nextpri, x, y, b);
}
/* PSn00bSDK's debug font is 16 pixels wide per character (8x8 glyphs at 2x), so a line holds 20 characters on a
 * 320-wide screen.  Centring on 8 pixels a character pushed every line off both edges. */
#define FONT_W 16
#define HUD_COLS (SW / FONT_W)
static void hud_mid(int y, const char *fmt, ...) {
    char b[96];
    va_list ap;
    if (nextpri + 32 * sizeof(SPRT_8) + 128 >= pktend) return;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    nextpri = (uint8_t *)FntSort(db[dba].ot, nextpri, (SW - (int)strlen(b) * FONT_W) / 2, y, b);
}
static void hud(void) {
    static const char *FAIL[5] = {"", "THE CHAIN CAUGHT YOU!", "THE CHAIN BROKE!", "OUT OF DOMINOES!", "THE CHAIN STOPPED!"};
    int playing = state == ST_COUNT || state == ST_RUN || state == ST_FINALE || state == ST_PAUSE
               || state == ST_RESULT || state == ST_FAIL;
    if (playing) { hud_at(8, 8, "PTS %6d", score); hud_at(SW - 8 * FONT_W, 8, "DOM %3d", supply); }
    if (state == ST_TITLE) {
        hud_mid(56, "NO ONE CAN STOP");
        hud_mid(80, "MR. DOMINO 2");
        hud_mid(104, "PHAT TONY'S CASINO");
        if (frame_no & 32) hud_mid(128, "PRESS START");
        hud_mid(152, "X LAY  L/R STEER");
        hud_mid(176, "O DASH");
        if (best) hud_mid(200, "BEST %d", best);
    } else if (state == ST_SELECT) {
        hud_mid(72, "CHOOSE YOUR DOMINO");
        hud_mid(112, "< %s >", CNAME[character]);
        hud_mid(168, "PAD PICK  START GO");
    } else if (state == ST_SPEED) {
        hud_mid(96, "SPEED  %s", speed_sel ? "FAST" : "SLOW");
        hud_mid(168, "PAD PICK  START GO");
    } else if (state == ST_PAUSE) {
        hud_mid(104, "PAUSED");
        hud_mid(136, "START RESUME");
    } else if (state == ST_COUNT) hud_mid(112, "%d", 3 - timer / 60);
    else if (state == ST_RESULT) {
        hud_mid(64, "STAGE CLEAR!");
        hud_mid(80, "PLACE %s", CORD[placing(score) - 1]);
        hud_mid(96, "TRICKS %d/%d", tricks, NGAD);
        hud_mid(112, "LEFT %d", supply);
        hud_mid(136, "FINAL %d", score);
        hud_mid(160, "PRESS START");
    } else if (state == ST_FAIL) {
        hud_mid(104, "%s", FAIL[fail_reason]);
        hud_mid(136, "PRESS START");
    }
    if (msg_t > 0 && state != ST_TITLE) hud_mid(40, "%s", msg);
    if (state == ST_RUN && !ndom && (frame_no & 32)) hud_mid(200, "HOLD X TO LAY");
}

/* ---------------------------------------------------------------- one frame */
static int orbit;
static void game_frame(void) {
    frame_no++; read_pad(); timer++; if (msg_t > 0) msg_t--;
    switch (state) {
    case ST_TITLE:
        orbit += 8;
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS)) { state = ST_SELECT; timer = 0; }
        break;
    case ST_SELECT:
        if (PRESSED(PAD_LEFT)) { character = (character + 4) % 5; load_character_anim(character); }
        if (PRESSED(PAD_RIGHT)) { character = (character + 1) % 5; load_character_anim(character); }
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS)) { state = ST_SPEED; timer = 0; }
        break;
    case ST_SPEED:
        if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT)) speed_sel ^= 1;
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS)) { reset_level(); state = ST_COUNT; timer = 0; }
        break;
    case ST_COUNT:
        if (timer >= 180) { state = ST_RUN; timer = 0; }
        break;
    case ST_RUN:
    case ST_FINALE:
        if (PRESSED(PAD_START)) { paused_from = state; state = ST_PAUSE; timer = 0; break; }
        update_run();
        break;
    case ST_PAUSE:
        if (PRESSED(PAD_START)) { state = paused_from; timer = 0; }
        break;
    case ST_RESULT:
    case ST_FAIL:
        update_chain();
        if (timer > 60 && PRESSED(PAD_START)) { state = ST_TITLE; timer = 0; reset_level(); }
        break;
    }
    int x, z, a; track_pos(PS, plat, &x, &z, &a);
    if (state == ST_TITLE) set_camera(x - ((COS(orbit) * 700) >> 12), py + 520, z - ((SIN(orbit) * 700) >> 12), orbit);
    else {
        int fs = PS;
        if ((state == ST_FINALE || state == ST_RESULT) && chain_i < ndom) fs = dom[chain_i].s;
        int cx, cz, ca; track_pos(fs - 700, plat * 6 / 10, &cx, &cz, &ca);
        int hx, hz, ha; track_at(fs - 100, &hx, &hz, &ha);
        set_camera(cx, floor_y(cx, cz) + 560, cz, ha);
    }
    draw_world();
    hud();
    flip();          /* flip draws the frame and then the HUD text into the same buffer */
}

static void game_init(void) {
    ResetGraph(0);
    init_display();
    InitGeom();
    gte_SetGeomOffset(SW / 2, SH / 2);
    gte_SetGeomScreen(300);
    InitPAD(pad_buff[0], 34, pad_buff[1], 34); StartPAD(); ChangeClearPAD(0);
    load_vram();
    FntLoad(960, 0);                       /* the debug font texture, used by FntSort in hud() */
    load_model(floor_bin, floorO, &nfloor); load_model(props_bin, propO, &nprop); load_model(chars_bin, charO, &nchar);
    load_character_anim(0);
    { const int16_t *h = (const int16_t *)heights_bin; HX0 = h[0]; HZ0 = h[1]; HC = h[2]; HNX = h[3]; HNZ = h[4]; HG = h + 5; }
    reset_level(); state = ST_TITLE;
}

int main(int argc, const char **argv) {
    (void)argc; (void)argv;
    game_init();
    while (1) game_frame();
    return 0;
}
