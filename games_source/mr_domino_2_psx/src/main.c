/* NO ONE CAN STOP MR. DOMINO - owner's personal project, NOTAREAL Game Studio.
 * PlayStation (PSn00bSDK).  Uses the original game's models/animation/textures ripped from the
 * owner's own disc by tools/export_assets.py (never committed).  World: 1 unit ~ 1 original unit,
 * Y up, 4096 = 1.0 / 360 deg.  Stage 1 (Phat Tony's Casino) floor + props, the five real characters with
 * their own meshes and animations, real dominoes, and an original-style front end: NOTAREAL splash,
 * title, START / RESTART X0 / OPTION menu, OPTION, SELECT CHARACTER, SELECT NUMBER, SELECT SPEED. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <psxgpu.h>
#include <psxgte.h>
#include <psxapi.h>
#include <psxpad.h>
#include <psxcd.h>
#include <psxspu.h>
#include <stdarg.h>
#include <inline_c.h>
#include "sintab.h"
#include "tracks.h"
#include "se.h"
#include "save.h"
#include "notareal_psx.h"

#define SW 320
#define SH 240
#define OT_LEN 1024
#define PKT_LEN (120 * 1024)
#define BARRIER() __asm__ volatile("" ::: "memory")
static inline int SIN(int a) { return SINTAB[a & 4095]; }
static inline int COS(int a) { return SINTAB[(a + 1024) & 4095]; }

extern const uint8_t chars_bin[], heights_bin[];
extern const uint8_t anim_1_bin[], anim_2_bin[], anim_3_bin[], anim_4_bin[], anim_5_bin[];
extern const uint8_t splash_bin[];
extern const uint8_t char_tex_bin[];
extern const uint8_t se_bank_bin[];

/* Stage assets (floor tiles, props, texture pages, palettes) are files on the disc, not in the EXE: with three
 * stages the EXE would pass the console's 2 MB of RAM.  Each kind has one buffer that every stage reuses. */
static uint8_t floorbuf[288 * 1024], propsbuf[200 * 1024], texbuf[64 * 1024];   /* stage 4's C04.TMD is 283 KB, stage 6's C06.TMD 232 KB */
static int cd_load(const char *name, void *dst) {
    char p[24]; int i = 0;
    p[i++] = '\\';
    for (int k = 0; name[k] && i < 20; k++) p[i++] = name[k];
    p[i] = 0;
    CdlFILE f;
    if (!CdSearchFile(&f, p)) return 0;
    CdControl(CdlSetloc, &f.pos, 0);
    if (!CdRead((f.size + 2047) >> 11, (uint32_t *)dst, CdlModeSpeed)) return 0;
    return CdReadSync(0, 0) == 0;
}

typedef struct { uint16_t nv, np; int16_t cx, cy, cz, r; } OHDR;
typedef struct { uint8_t quad, tex; uint16_t idx[4]; uint8_t uv[8]; uint16_t tsb, clut; uint8_t rgb[3], pad[3]; } PRIM;
typedef struct { const OHDR *h; const SVECTOR *v; const PRIM *p; } OBJ;
#define MAXOBJ 320                /* stage 3's prop file O03.TMD has 296 objects */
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
static int tsb_ov = -1, clut_ov = -1, rgb_ov = -1;   /* texture and colour override for characters (rgb_ov: stamina darkening) */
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
                p->tpage = tsb_ov >= 0 ? tsb_ov : pr->tsb; p->clut = clut_ov >= 0 ? clut_ov : pr->clut; { if (rgb_ov >= 0) setRGB0(p, rgb_ov, rgb_ov, rgb_ov); else setRGB0(p, pr->rgb[0], pr->rgb[1], pr->rgb[2]); }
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
                p->tpage = tsb_ov >= 0 ? tsb_ov : pr->tsb; p->clut = clut_ov >= 0 ? clut_ov : pr->clut; { if (rgb_ov >= 0) setRGB0(p, rgb_ov, rgb_ov, rgb_ov); else setRGB0(p, pr->rgb[0], pr->rgb[1], pr->rgb[2]); }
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
#define CHAR_CLUT_X 832           /* the character's grey ramp and the domino body palette live at (832,480/481) in every stage */
static void load_vram(void) {
    static uint16_t ramp[16];
    for (int i = 0; i < 16; i++) { int g = i * 31 / 15; ramp[i] = (g << 10) | (g << 5) | g; if (i == 0) ramp[i] = 0x0421; }
    upload(ramp, CHAR_CLUT_X, 480, 16, 1);
    /* domino body = white with dark pips (the original swaps this palette in at run time) */
    static uint16_t dpal[16];
    for (int i = 0; i < 16; i++) { int g = (i == 9 || i >= 10) ? 30 : (i * 3); dpal[i] = (g << 10) | (g << 5) | g; } dpal[0] = 0x0421;
    upload(dpal, CHAR_CLUT_X, 481, 16, 1);
}

/* ---------------------------------------------------------------- pad */
static uint8_t pad_buff[2][34]; static uint16_t btn, btn_prev;
static void read_pad(void) {
    PADTYPE *p = (PADTYPE *)pad_buff[0]; btn_prev = btn; btn = 0;
    if (p->stat == 0 && (p->type == 4 || p->type == 5 || p->type == 7)) btn = ~p->btn;
}
#define HELD(b) (btn & (b))
#define PRESSED(b) ((btn & (b)) && !(btn_prev & (b)))

/* ---------------------------------------------------------------- course, floor height, stages */
/* one trick switch: name, course position, gadget prop index, dominoes it gives back, 1 = required to clear the stage */
typedef struct { const char *name; int s, lat, prop, refund, required; int armed, dom_i, fired, t; } gad_t;
/* floor tiles of a stage: the original's four common kinds, the hint tile that links one trick's chain to the next,
 * and the three more kinds decoded from the stage 1 board cells: stall (original kind 3), drag (kind 14) and goal
 * (kind 15, the original's lap end; our lap rule is the domino bump, so a goal tile is a marker only) */
typedef struct { int s, lat, kind, used; } tile_t;
enum { TK_RECOVER, TK_RESET, TK_ACCEL, TK_DECEL, TK_HINT, TK_STALL, TK_DRAG, TK_GOAL };
/* static stage scenery (from the stage overlay's prop list): world x, y, z, yaw in 4096ths of a turn, model, variant */
typedef struct { short x, y, z, yaw; unsigned char model, variant; } scen_t;
typedef struct {
    const char *name, *sub, *blurb1, *blurb2;       /* stage card text */
    const short *tx, *tz, *ta, *ty;                 /* course arrays; ty != 0: feet height comes from the course */
    const short *lane_l, *lane_r;                   /* walkable lane range at each course sample (the floor edges) */
    int ns, len;
    const char *floor, *props;                      /* CD files: floor tiles and props (models from the disc) */
    const char *tex[5]; int ntex;                   /* CD files: texture pages at VRAM x = 320 + 128 * i, y = 0 */
    const char *y256; int y256_x;                   /* CD file: page at VRAM y = 256 (x = y256_x) */
    int char_x, char_y, char_tp;                    /* where the character sheet goes, and its tpage number */
    const char *pal;                                /* CD file: CLUT rect, 704 x 32 at (64,480) */
    const gad_t *gad; const tile_t *tile;
    int ngad, ntile, need;                          /* switches on the stage, floor tiles, and how many required tricks clear it */
    int pdom, ppad, gside;                          /* props: domino, trick pad, and how far the gadget prop stands to the side */
    int supply0;                                    /* dominoes he starts the stage with */
    int dom_dy;                                     /* height offset of the domino prop (its model may start above/below its origin) */
    const scen_t *scen; int nscen;                  /* static scenery from the stage overlay: prop list with world positions */
} stage_t;
#include "stages.h"
/* the stage being played: normally &CS->, or the level the creator built on a pre-made track */
static const stage_t *CS;
static stage_t work;
/* LEVEL CREATOR (unlocked when all six levels are cleared): four pre-made tracks, each with its level's animated
 * objects; the player places up to CREATOR_MAX obstacles and START plays the level */
#define CREATOR_TRACKS 4
#define CREATOR_MAX 8
#define CREATOR_STEP 64
static int cr_open, cr_home, cr_track, cr_cur, cr_obj, cr_lane, cr_n, creator_play, cr_msg_t;
static struct { int s, lat, prop; const char *name; } cr_obs[CREATOR_MAX];
static gad_t cr_gad[CREATOR_MAX];
static char cr_msg[40];
/* the course intruder (the original's "jama" obstacle): one per stage patrols a stretch of lane and makes Dom
 * stumble for a second when he runs into it.  The prop is the stage's own domino prop for now.
 * The patrol is the original's, measured from its RAM (stage 1): it starts idle at the high end, wakes when Dom
 * leaves his start cell, then walks 100-unit legs in 7 steps of 100/7 units (one step every 2 frames, 14 frames
 * a leg) between waypoints 100 units apart.  At each waypoint it waits at least 16 frames and until Dom has
 * entered a new 200-unit board cell; it turns around at lo and hi.  The position is kept in 1/14 units: a leg
 * is 1400 and a step 200.  Stages 2-6 use our own lo..hi stretch on the same walk. */
#define OBS_HIT 55
#define REEL_LEN 60
#define OBS_LEG14 1400
#define OBS_STEP14 200
static int obs_pos14, obs_dir, obs_walk, obs_step, obs_hold, obs_cell, obs_newcell, obs_active, reel_t;
static int stage;                 /* 0 = Quick Mart, 1 = ICW Arena, 2 = the mall, 3 = Moonlight Holler Farm, 4 = the military base, 5 = the White House */
static int char_tsb = 13;         /* tpage of the character sheet in the loaded stage */
static void track_at(int s, int *x, int *z, int *a) {
    const stage_t *st = CS;
    while (s < 0) s += st->len; while (s >= st->len) s -= st->len;
    int i = s / TRACK_STEP, f = s % TRACK_STEP;
    *x = st->tx[i] + (st->tx[i + 1] - st->tx[i]) * f / TRACK_STEP;
    *z = st->tz[i] + (st->tz[i + 1] - st->tz[i]) * f / TRACK_STEP;
    int a0 = st->ta[i], a1 = st->ta[i + 1], da = ((a1 - a0 + 2048) & 4095) - 2048;
    *a = (a0 + da * f / TRACK_STEP) & 4095;
}
static void track_pos(int s, int lat, int *x, int *z, int *a) {   /* lat > 0 = left of travel */
    int tx, tz, ta; track_at(s, &tx, &tz, &ta);
    *x = tx + ((SIN(ta) * lat) >> 12); *z = tz - ((COS(ta) * lat) >> 12); *a = ta;
}
static const int16_t *HG; static int HX0, HZ0, HC, HNX, HNZ;
static int floor_y(int x, int z) {            /* stage 1: height grid from the floor tiles */
    if (!HG) return 0;
    int gx = (x - HX0) / HC, gz = (z - HZ0) / HC;
    if (gx < 0 || gz < 0 || gx >= HNX || gz >= HNZ) return 0;
    int h = HG[gz * HNX + gx]; return h < -1000 ? 0 : h;
}
static int track_y(int s) {                   /* stages 2 and 3: the climbing course carries its own feet height */
    const stage_t *st = CS;
    if (!st->ty) return 0;
    while (s < 0) s += st->len; while (s >= st->len) s -= st->len;
    int i = s / TRACK_STEP, f = s % TRACK_STEP, y0 = st->ty[i], y1 = st->ty[i + 1];
    return y0 + (y1 - y0) * f / TRACK_STEP;
}
static int ground_y(int s, int lat) {         /* feet height on the course at s, lat in the current stage */
    const stage_t *st = CS;
    if (st->ty) return track_y(s);
    int x, z, a; track_pos(s, lat, &x, &z, &a);
    return floor_y(x, z);
}

/* ---------------------------------------------------------------- game state */
/* Rules follow the original game (manual, FAQ and the disc played in an emulator), not Domino Run:
 *   - Dom runs round a closed course on his own; LEFT/RIGHT steers, UP/DOWN is speed, a face button held lays
 *     dominoes behind him from a limited stock (88 / 130 / 140).  There is no finish line and no timer.
 *   - After a full lap he must bump the FIRST standing domino (be in its lane when he comes round).  He stands
 *     still while the line falls.  A gap stops the chain; fallen dominoes are gone, standing ones stay.
 *   - A falling domino presses the trick switch it was laid on: the trick fires, lights a trick lamp, gives
 *     dominoes back and scores; tricks fired in one chain double, triple and so on.  All required tricks lit = clear.
 *   - Stamina drains while he runs and his body darkens; zero = GAME OVER.  Recover tiles refill it, Reset tiles
 *     wipe the line and the tricks, Accel/Decel tiles change his speed for a while.  Speed scores or costs points.
 */
#define SPACING 60                /* distance between laid dominoes */
#define MAXGAP 150                /* a neighbour further than this is a real gap and stops the chain */
#define MAXD 480
#define FALL_MAX 900              /* a domino is flat at this lean (of 4096) */
#define FALL_NEXT 460             /* the next domino starts at this lean: about 7 frames a domino */
#define CHAIN_GROW 46             /* lean added a frame by the falling domino's foot */
#define CHAIN_DIV 10              /* and it speeds up as it leans: + tilt / this */
#define LAT_MAX 380
#define PICK_ALONG 70             /* how close (along the course) a domino must be laid to a trick switch */
#define PICK_SIDE 130             /* how far to the side of the switch it can still be */
#define SPD_SLOW 200              /* 16ths of a unit a frame: the select screen's SLOW */
#define SPD_FAST 280              /* FAST */
#define TRICK_BONUS 70            /* default dominoes a fired trick gives back (each switch carries its own refund) */
#define HINT_LINK 9000            /* how far ahead (up to about half a loop) a hint tile links the chain across a gap */
#define STAM_MAX 4800             /* frames of running before the stamina runs out (80 seconds) */
#define BUMP_LAT 90               /* how close to the first domino's lane Dom must be to bump it */
#define TILE_LONG 45              /* half the reach of a floor tile along the course */
#define TILE_SIDE 55              /* half its reach to the side */
#define TILE_TIME 150             /* frames an accel or decel tile works */
#define DRAG_TIME 45              /* frames a drag tile (original kind 14) holds: 30% speed */
#define DRAG_PCT 30               /* speed left while dragged */
#define STALL_TIME 50             /* frames a stall tile (original kind 3) stops Dom */
#define STALL_COOL 40             /* frames before a stall tile can fire again */
/* the walkable lane [lo, hi] of stage st at course position s: the floor's own edges (stages/stageNN.json "lane") */
static void lane_at(const stage_t *st, int s, int *lo, int *hi) {
    if (!st->lane_l || !st->lane_r) { *lo = -LAT_MAX; *hi = LAT_MAX; return; }
    while (s < 0) s += st->len; while (s >= st->len) s -= st->len;
    int i = s / TRACK_STEP, f = s % TRACK_STEP;
    *lo = st->lane_l[i] + (st->lane_l[i + 1] - st->lane_l[i]) * f / TRACK_STEP;
    *hi = st->lane_r[i] + (st->lane_r[i + 1] - st->lane_r[i]) * f / TRACK_STEP;
    if (*hi - *lo < 40) { *lo = -20; *hi = 20; }
}
typedef struct { int us; short s, lat, x, y, z, a, tilt, state, trick; } dom_t;   /* us = absolute distance run when laid; state 0 stand, 1 falling, 2 down */
static dom_t dom[MAXD];
static int ndom, chain_i, chain_on, chain_len, chain_tricks, supply, cleared, stam, fast_t, slow_t, drag_t, drag_hold, stall_t, stall_cool, pt_speed, reset_cool;
enum { ST_TITLE, ST_MENU, ST_OPTIONS, ST_RANKING, ST_HOWTO, ST_SELECT, ST_NUMBER, ST_SPEED, ST_CARD,
       ST_COUNT, ST_RUN, ST_CHAIN, ST_CUT, ST_RESULT, ST_FAIL, ST_PAUSE, ST_INTRO, ST_SOUND, ST_MEMCARD, ST_END,
       ST_CREATE, ST_CEDIT };
static int state, timer, frame_no, score, tricks, best, grand, total, fail_reason, menu_i, opt_i, howto_page;
static int continues;        /* continues left; the menu shows them as RESTART Xn and GAME OVER spends one */
#define CONTINUES_NEW 3
static int stage_best[NSTAGE], best_rank[NSTAGE];   /* per-stage best score and best rank index (-1 = none yet) */
static int clear_rank, clear_rank_was;              /* rank reached by the last clear, and the old best before it */
static int unlocked[5], campaign_done;              /* character unlock flags; set when the last stage is cleared */
static int lay_mode;         /* BUTTON ASSIGN: 0 = any face button, 1..4 = CROSS, CIRCLE, SQUARE, TRIANGLE */
static int have_save;        /* a save is loaded on the memory card: CONTINUE shows on the menu */
static int pause_i;          /* pause menu row: 0 RESUME, 1 RESTART, 2 RETIRE */
#define PAUSE_ROWS 3
static int intro_done;       /* the opening cinematic plays once per boot, after the title */
static int intro_ret;        /* 0 = the opening returns to the menu, 1 = it was replayed from OPTION -> OPENING */
static int rank_top, rank_stage, sound_i, sound_bgm = 8, sound_se = 8, sound_voice = 8;   /* OPTION: ranking scroll + stage, SOUND MIXING */
static int cut_g, cut_t;     /* the little trick cutscene: which switch fired, and its frame */
#define CUT_LEN 110          /* how long a trick cutscene holds the chain */
typedef struct { const char *n; int s, me; } rank_t;
static int character;        /* 0-4: the five characters of the original's select screen */
static int speed_sel;        /* 0 = SLOW, 1 = FAST */
static int paused_from;      /* the state START paused out of */
static int dot_top, dot_bot, dot_sel;   /* SELECT NUMBER: the two halves of the domino and the picked half */
static const int CDEF[5][2] = {{2, 5}, {5, 2}, {6, 6}, {1, 1}, {9, 9}};
static const char *const CNAME[5] = {"MR. DOMINO", "MISS DOMINO", "BRUCE", "PIERRE", "DAM?0"};
static const char *const CTAG[5] = {"THE HERO - SURE AND STEADY", "THE STAR - QUICK AND LIGHT", "THE BRUTE - HEAVY HANDS",
                                    "THE ACE - COOL HEAD", "THE MYSTERY - NO ONE KNOWS"};
static const char *const CORD[10] = {"1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH", "9TH", "10TH"};
/* the original's rank ladder (deep dive §2.1): RANKWORD and RANK_THR (6 x 8, decoded from the ROM at 0x800734C4)
 * come from stages.h (generated from the stage JSON).  rank_for() returns 0 (TOWN) .. 7 (UNIVERSE) or -1. */
static int rank_for(int st, int s) {
    int r = -1;
    for (int i = 0; i < 8; i++) if (s >= RANK_THR[st][i]) r = i;
    return r;
}
/* the default rival tables (RIVAL_SCORE from the ROM's 0x80072598, RIVAL_NAME: the first six names are the ones the
 * original's ranking screen shows for stage 1, the rest are ours) come from stages.h (generated from the stage JSON). */
/* placing on the results screen: 1 + the rivals of this stage that scored more than us */
static int placing(int s) {
    int p = 1;
    for (int i = 0; i < 10; i++) if (RIVAL_SCORE[stage][i] > s) p++;
    return p > 10 ? 10 : p;
}
static int ps16, plat, py, pyaw, pframe, ptick;
#define PS (ps16 >> 4)
static char msg[40]; static int msg_t;
static void say(const char *s, int t) { strncpy(msg, s, 39); msg[39] = 0; msg_t = t; }

/* ---------------------------------------------------------------- memory card (one 8 KB block file) and the menu rows
 * The card is read and written through its own 128-byte sectors so the same code runs on the console's BIOS card
 * driver and on the host harness's in-memory card.  File "BASLUS-DOMINO2": a free or used directory frame at sector
 * 1..15 (state 0x51, size 0x2000, name at +10, XOR checksum at +127) and 64 data sectors at block*64. */
#define MC_NAME "BASLUS-DOMINO2"
#define MC_SECTORS 1024
static uint8_t mc_xor(const uint8_t *b) { uint8_t x = 0; for (int i = 0; i < 127; i++) x ^= b[i]; return x; }
#ifdef NR_HOST
static uint8_t host_card[MC_SECTORS][128];
static int host_card_exists = 1, host_card_reads, host_card_writes;
static int mc_read_sector(int sec, uint8_t *b) {
    if (!host_card_exists || sec < 0 || sec >= MC_SECTORS) return -1;
    memcpy(b, host_card[sec], 128); host_card_reads++; return 0;
}
static int mc_write_sector(int sec, uint8_t *b) {
    if (!host_card_exists || sec < 0 || sec >= MC_SECTORS) return -1;
    memcpy(host_card[sec], b, 128); host_card_writes++; return 0;
}
static int mc_present(void) { return host_card_exists; }
#else
static int mc_drv_on;
static void mc_boot(void) { if (!mc_drv_on) { InitCARD(1); StartCARD(); _bu_init(); mc_drv_on = 1; } }
static int mc_read_sector(int sec, uint8_t *b) {
    mc_boot();
    if (sec < 0 || sec >= MC_SECTORS) return -1;
    if (!_card_read(0, sec, b)) return -1;
    _card_wait(0);
    return 0;
}
static int mc_write_sector(int sec, uint8_t *b) {
    mc_boot();
    if (sec < 0 || sec >= MC_SECTORS) return -1;
    b[127] = mc_xor(b);
    if (!_card_write(0, sec, b)) return -1;
    _card_wait(0);
    return 0;
}
static int mc_present(void) { mc_boot(); return _card_info(0) != 0; }
#endif
static void save_fill(save_data_t *s);
static void save_apply(const save_data_t *s);
static int mc_is_formatted(void) {
    uint8_t b[128];
    if (mc_read_sector(0, b)) return 0;
    return b[0] == 'M' && b[1] == 'C' && b[127] == mc_xor(b);
}
/* the block (1..15) that holds our file, or 0; *free_blk gets the first free block (0 = none) */
static int mc_find_block(int *free_blk) {
    uint8_t b[128]; int f = 0;
    if (free_blk) *free_blk = 0;
    for (int s = 1; s <= 15; s++) {
        if (mc_read_sector(s, b)) return -1;
        if (b[0] == 0x51 && b[4] == 0x00 && b[5] == 0x20 && strncmp((const char *)(b + 10), MC_NAME, 20) == 0) {
            if (free_blk) *free_blk = f;
            return s;
        }
        if (!f && (b[0] == 0xA0 || (b[0] >= 0xA1 && b[0] <= 0xA3))) f = s;
    }
    if (free_blk) *free_blk = f;
    return 0;
}
static int mc_has_file(void) { return mc_find_block(0) > 0; }
static int mc_format(void) {
    uint8_t b[128];
    memset(b, 0, 128); b[0] = 'M'; b[1] = 'C'; b[127] = mc_xor(b);
    if (mc_write_sector(0, b)) return -1;
    for (int s = 1; s <= 15; s++) {
        memset(b, 0, 128); b[0] = 0xA0; b[8] = 0xFF; b[9] = 0xFF; b[127] = mc_xor(b);
        if (mc_write_sector(s, b)) return -1;
    }
    for (int s = 16; s <= 35; s++) {
        memset(b, 0, 128); b[0] = b[1] = b[2] = b[3] = 0xFF; b[8] = b[9] = 0xFF; b[127] = mc_xor(b);
        if (mc_write_sector(s, b)) return -1;
    }
    for (int s = 36; s <= 62; s++) { memset(b, 0, 128); if (mc_write_sector(s, b)) return -1; }
    memset(b, 0, 128); b[0] = 'M'; b[1] = 'C'; b[127] = mc_xor(b);
    if (mc_write_sector(63, b)) return -1;
    return 0;
}
static int mc_save_data(const uint8_t *blk) {    /* 0 ok, -1 no card / unformatted, -3 no empty block */
    if (!mc_present() || !mc_is_formatted()) return -1;
    int free_blk = 0, b = mc_find_block(&free_blk);
    if (b < 0) return -1;
    if (b == 0) b = free_blk;
    if (b == 0) return -3;
    uint8_t d[128];
    memset(d, 0, 128);
    d[0] = 0x51; d[5] = 0x20; d[8] = 0xFF; d[9] = 0xFF;
    strncpy((char *)(d + 10), MC_NAME, 20);
    d[127] = mc_xor(d);
    for (int s = 0; s < 64; s++) {
        uint8_t f[128]; memcpy(f, blk + s * 128, 128); f[127] = mc_xor(f);
        if (mc_write_sector(b * 64 + s, f)) return -1;
    }
    if (mc_write_sector(b, d)) return -1;       /* the directory entry goes down last: the file appears when complete */
    return 0;
}
static int mc_load_data(uint8_t *blk) {          /* 0 ok, -1 no card, -4 unformatted, -2 no data */
    if (!mc_present()) return -1;
    if (!mc_is_formatted()) return -4;
    int b = mc_find_block(0);
    if (b < 0) return -1;
    if (b == 0) return -2;
    for (int s = 0; s < 64; s++) {
        uint8_t f[128];
        if (mc_read_sector(b * 64 + s, f)) return -1;
        memcpy(blk + s * 128, f, 128);
    }
    return 0;
}
static int mc_sel, mc_confirm, mc_msg_t, mc_card, mc_fmt, mc_file;
static char mc_msg[40] = "";
/* memory card screen rows: 0 SAVE, 1 LOAD, 2 OVER WRITE, 3 FORMAT */
static int mc_action_count(void) {
    if (!mc_card) return 0;
    if (!mc_fmt) return 1;
    return mc_file ? 3 : 2;
}
static int mc_action_kind(int i) {
    if (!mc_fmt) return 3;
    if (!mc_file) return i == 0 ? 0 : 3;
    return i == 0 ? 1 : i == 1 ? 2 : 3;
}
static void mc_refresh(void) {
    uint8_t b[128];
    mc_card = mc_present() ? 1 : 0;
    /* the BIOS presence probe can fail right after raw sector writes on some drivers; a card header that still
     * reads back means the card is there */
    if (!mc_card && mc_read_sector(0, b) == 0 && b[0] == 'M' && b[1] == 'C') mc_card = 1;
    mc_fmt = mc_card && mc_is_formatted();
    mc_file = mc_fmt && mc_has_file();
    if (mc_sel >= mc_action_count()) mc_sel = 0;
}
static void mc_do(int kind) {
    if (kind == 3) {
        int r = mc_format();
        strcpy(mc_msg, r ? "FORMAT ERROR" : "NOW FORMATTING..."); mc_msg_t = 90;
    } else if (kind == 0 || kind == 2) {
        save_data_t s; uint8_t blk[SAVE_BLOCK_SIZE]; save_fill(&s); save_pack(&s, blk);
        int r = mc_save_data(blk);
        strcpy(mc_msg, r ? "SAVE ERROR" : "NOW SAVING..."); mc_msg_t = 90;
    } else {
        uint8_t blk[SAVE_BLOCK_SIZE]; save_data_t s; int r = mc_load_data(blk);
        if (r == 0 && save_unpack(&s, blk)) { save_apply(&s); strcpy(mc_msg, "LOAD COMPLETE"); }
        else strcpy(mc_msg, "NO DATA EXISTS IN THE MEMORY CARD");
        mc_msg_t = 90;
    }
    mc_refresh();
}

/* the main menu rows: START / CONTINUE (once a save is loaded) / RESTART Xn / LEVEL CREATOR (once the six levels
 * are cleared) / OPTION */
static int menu_count(void) { return 3 + (have_save ? 1 : 0) + (cr_open ? 1 : 0); }
static int menu_kind(int i) {
    if (have_save) { if (i == 0) return 0; if (i == 1) return 1; if (i == 2) return 2; i -= 3; }
    else { if (i == 0) return 0; if (i == 1) return 2; i -= 2; }
    if (cr_open) { if (i == 0) return 4; i--; }
    return 3;
}
static int menu_dim(int i) { return menu_kind(i) == 2 && continues <= 0; }
static void menu_next(int dir) {
    int n = menu_count();
    for (int k = 0; k < n; k++) { menu_i = (menu_i + dir + n) % n; if (!menu_dim(menu_i)) break; }
}
static const char *const LAYNAME[5] = {"ANY FACE", "CROSS", "CIRCLE", "SQUARE", "TRIANGLE"};
/* SELECT CHARACTER: LEFT/RIGHT skip the locked characters (Bruce, Pierre, D-M-?0 until they are unlocked) */
static void char_next(int dir) {
    for (int k = 0; k < 5; k++) { character = (character + dir + 5) % 5; if (unlocked[character]) break; }
    load_character_anim(character);
}

/* gadgets and floor tiles of the loaded stage (see the stage table above) */
static gad_t gad[MAXGAD];
static tile_t tiles[NTILE];
static int wrap_s(int v) { int L = CS->len; v %= L; if (v < 0) v += L; return v; }
static int sdiff(int a, int b) { int L = CS->len, d = a - b; while (d > L / 2) d -= L; while (d < -L / 2) d += L; return d; }
/* the hint tile under a point, or -1: a domino standing on a hint tile links one trick's chain to the next */
static int hint_at(int s, int lat) {
    for (int i = 0; i < CS->ntile; i++) if (tiles[i].kind == TK_HINT) {
        int ds = sdiff(s, tiles[i].s), dl = lat - tiles[i].lat;
        if (ds > -TILE_LONG && ds < TILE_LONG && dl > -TILE_SIDE && dl < TILE_SIDE) return i;
    }
    return -1;
}
/* which buttons lay dominoes: every face button by default, or the one chosen in BUTTON ASSIGN */
static int lay_held(void) {
    switch (lay_mode) {
    case 1: return HELD(PAD_CROSS);
    case 2: return HELD(PAD_CIRCLE);
    case 3: return HELD(PAD_SQUARE);
    case 4: return HELD(PAD_TRIANGLE);
    default: return HELD(PAD_CROSS) || HELD(PAD_CIRCLE) || HELD(PAD_SQUARE) || HELD(PAD_TRIANGLE);
    }
}


/* ---------------------------------------------------------------- sound effects */
/* The original's own stage sound effects: STAGE04's VAB bank (programs 3..16 are the common SE instruments that
 * every stage bank carries) and the SE sequences in its SET file.  tools/make_se.py writes se.h (the sequence events
 * and tone envelopes, numbers only) and build_assets_local/se_bank.bin (the VAG samples, which CMake puts in the
 * EXE as se_bank_bin).  se_init() uploads the bank to SPU RAM once at boot; se_play() starts one sequence on the
 * game's 60 Hz frame clock and se_tick() runs it.  The SOUND MIXING "SE" level scales every effect. */
#define SE_BASE 0x4000
#define SE_VOICES 16
static int se_ready, se_song = -1, se_pos, se_first, se_n, se_frame, se_rr;
static unsigned char se_von[SE_VOICES], se_vsong[SE_VOICES], se_vch[SE_VOICES];
static unsigned short se_vpitch[SE_VOICES];
static void se_key_off(int v) { SpuSetKey(0, 1 << v); se_von[v] = 0; }
static void se_init(void) {
    SpuInit();
    SpuSetTransferMode(SPU_TRANSFER_BY_DMA);
    SpuSetTransferStartAddr(SE_BASE);
    SpuWrite((const uint32_t *)se_bank_bin, SE_BANK_LEN);
    SpuIsTransferCompleted(SPU_TRANSFER_WAIT);
    SpuSetCommonMasterVolume(0x3FFF, 0x3FFF);
    se_ready = 1;
}
static void se_play(int id) {
    if (!se_ready || id < 0 || id >= SE_NSONG) return;
    for (int v = 0; v < SE_VOICES; v++) if (se_von[v] && se_vsong[v] != id) se_key_off(v);
    se_song = id; se_pos = 0; se_frame = 0; se_first = SE_SONG[id].first; se_n = SE_SONG[id].n;
}
static void se_tick(void) {
    if (!se_ready || se_song < 0) return;
    while (se_pos < se_n && SE_EV[se_first + se_pos].t <= se_frame) {
        const se_ev_t *e = &SE_EV[se_first + se_pos++];
        if (e->op) {                                    /* key on: the next SPU voice, round robin */
            int v = se_rr; se_rr = (se_rr + 1) % SE_VOICES;
            const se_smp_t *s = &SE_SMP[e->smp];
            int vol = e->vol * sound_se * 127 / 10; if (vol > 0x3FFF) vol = 0x3FFF;
            if (se_von[v]) se_key_off(v);
            SPU_CH_ADSR1(v) = s->adsr1; SPU_CH_ADSR2(v) = s->adsr2;
            SPU_CH_ADDR(v) = getSPUAddr(SE_BASE + s->off); SPU_CH_FREQ(v) = e->pitch;
            SPU_CH_VOL_L(v) = (uint16_t)vol; SPU_CH_VOL_R(v) = (uint16_t)vol;
            BARRIER(); SpuSetKey(1, 1 << v);
            se_von[v] = 1; se_vsong[v] = (unsigned char)se_song; se_vch[v] = e->ch; se_vpitch[v] = e->pitch;
        } else {                                        /* key off: the voice of this sequence with the same pitch */
            for (int v = 0; v < SE_VOICES; v++)
                if (se_von[v] && se_vsong[v] == se_song && se_vch[v] == e->ch && se_vpitch[v] == e->pitch) { se_key_off(v); break; }
        }
    }
    se_frame++;
    if (se_pos >= se_n) se_song = -1;
}

/* load one stage: its texture pages, palette, floor tiles, props, course heights, trick pads and floor tiles */
static void load_stage(int n) {
    if (n < 0 || n >= NSTAGE) n = 0;
    const stage_t *st = &STAGES[n];
    stage = n; CS = st; best = stage_best[n];
    for (int i = 0; i < st->ntex; i++) if (cd_load(st->tex[i], texbuf)) upload(texbuf, 320 + 128 * i, 0, 128, 256);
    if (cd_load(st->y256, texbuf)) upload(texbuf, st->y256_x, 256, 128, 224);
    if (cd_load(st->pal, texbuf)) upload(texbuf, 64, 480, 704, 32);
    upload(char_tex_bin, st->char_x, st->char_y, 128, 224);   /* character sheet = STAGE13/B1305: 512x224 4bpp */
    char_tsb = st->char_tp;
    nfloor = 0; nprop = 0;
    if (cd_load(st->floor, floorbuf)) load_model(floorbuf, floorO, &nfloor);
    if (cd_load(st->props, propsbuf)) load_model(propsbuf, propO, &nprop);
    HG = 0; HNX = 0; HNZ = 0;
    if (!st->ty) { const int16_t *h = (const int16_t *)heights_bin; HX0 = h[0]; HZ0 = h[1]; HC = h[2]; HNX = h[3]; HNZ = h[4]; HG = h + 5; }
    for (int g = 0; g < st->ngad && g < MAXGAD; g++) gad[g] = st->gad[g];
    for (int i = 0; i < st->ntile; i++) tiles[i] = st->tile[i];
}

static int req_done;          /* required tricks fired in this run */
static int stam_acc;          /* stamina drain accumulator (characters drain at different rates) */
static void reset_level(void) {
    ndom = 0; chain_i = 0; chain_on = 0; chain_len = 0; chain_tricks = 0; cleared = 0;
    supply = CS->supply0;
    ps16 = 300 << 4; plat = 0; pframe = 0;
    stam = STAM_MAX; stam_acc = 0; fast_t = slow_t = drag_t = drag_hold = stall_t = stall_cool = 0; pt_speed = 0; reset_cool = 0;
    score = 0; tricks = 0; req_done = 0; msg_t = 0; fail_reason = 0; pause_i = 0;
    obs_pos14 = OBS[stage].hi * 14; obs_dir = -1; obs_walk = 0; obs_step = 0; obs_hold = 0; obs_cell = 0;
    obs_newcell = 0; obs_active = 0; reel_t = 0;
    for (int g = 0; g < CS->ngad; g++) { gad[g].armed = 0; gad[g].dom_i = -1; gad[g].fired = 0; gad[g].t = 0; }
    for (int i = 0; i < CS->ntile; i++) tiles[i] = CS->tile[i];
    int x, z, a; track_pos(PS, 0, &x, &z, &a); py = ground_y(PS, 0); pyaw = (1024 - a) & 4095;
}
/* ---------------------------------------------------------------- level creator logic */
static void cr_set_msg(const char *s) { strncpy(cr_msg, s, 39); cr_msg[39] = 0; cr_msg_t = 90; }
static void cr_track_pos(int tr, int s, int lat, int *x, int *z) {
    const stage_t *st = &STAGES[tr];
    while (s < 0) s += st->len; while (s >= st->len) s -= st->len;
    int i = s / TRACK_STEP, f = s % TRACK_STEP;
    int tx = st->tx[i] + (st->tx[i + 1] - st->tx[i]) * f / TRACK_STEP;
    int tz = st->tz[i] + (st->tz[i + 1] - st->tz[i]) * f / TRACK_STEP;
    int a0 = st->ta[i], a1 = st->ta[i + 1], da = ((a1 - a0 + 2048) & 4095) - 2048, a = (a0 + da * f / TRACK_STEP) & 4095;
    *x = tx + ((SIN(a) * lat) >> 12); *z = tz - ((COS(a) * lat) >> 12);
}
/* lateral position of lane 0 (left), 1 (centre) or 2 (right) at course position s of pre-made track tr */
static int cr_lane_lat(int tr, int s, int lane) {
    int lo, hi; lane_at(&STAGES[tr], s, &lo, &hi);
    static const int P[3] = {15, 50, 85};
    return lo + (hi - lo) * P[lane < 0 || lane > 2 ? 1 : lane] / 100;
}
/* build the player's level on the chosen track and open its stage card */
static void creator_start(void) {
    load_stage(cr_track);                    /* the track's own floor, props, textures and scenery */
    work = STAGES[cr_track];                 /* copy the table row, then swap in the player's obstacles */
    for (int i = 0; i < cr_n; i++) {
        gad_t *g = &cr_gad[i];
        memset(g, 0, sizeof *g);
        g->name = cr_obs[i].name; g->s = cr_obs[i].s; g->lat = cr_obs[i].lat; g->prop = cr_obs[i].prop;
        g->refund = 70; g->required = 1; g->dom_i = -1;
    }
    work.gad = cr_gad; work.ngad = cr_n; work.need = cr_n;
    work.name = "YOUR LEVEL"; work.sub = STAGES[cr_track].name;
    work.blurb1 = "YOUR OWN OBSTACLES ON THIS TRACK.";
    work.blurb2 = "HIT EVERY OBSTACLE TO CLEAR YOUR LEVEL.";
    CS = &work; stage = cr_track;
    for (int g = 0; g < work.ngad; g++) gad[g] = cr_gad[g];
    creator_play = 1;
    reset_level(); state = ST_CARD; timer = 0; se_play(SE_OK);
}

static void place_domino(void) {
    if (ndom >= MAXD || supply <= 0) return;
    dom_t *d = &dom[ndom]; int x, z, a; track_pos(PS, plat, &x, &z, &a);
    int ps = wrap_s(PS);
    d->us = PS; d->s = (short)ps; d->lat = plat; d->x = x; d->z = z; d->y = ground_y(PS, plat); d->a = a; d->tilt = 0; d->state = 0; d->trick = -1;
    for (int g = 0; g < CS->ngad; g++) if (!gad[g].armed && !gad[g].fired) {
        int ds = sdiff(ps, gad[g].s), dl = plat - gad[g].lat;
        if (ds > -PICK_ALONG && ds < PICK_ALONG && dl > -PICK_SIDE && dl < PICK_SIDE) { gad[g].armed = 1; gad[g].dom_i = ndom; d->trick = g; char b[40]; sprintf(b, "TRICK SET: %s", gad[g].name); say(b, 70); }
    }
    ndom++; supply--; se_play(d->trick >= 0 ? SE_ARM : SE_LAY);
}
/* character unlocks, as in the original: Bruce for beating the game, Pierre for County on every stage + beating it,
 * D-M-?0 for U.S. on every stage + beating it (deep dive §3). */
static void unlock_check(void) {
    if (!campaign_done) return;
    unlocked[2] = 1;
    int cty = 1, us = 1;
    for (int i = 0; i < NSTAGE; i++) { if (best_rank[i] < 2) cty = 0; if (best_rank[i] < 4) us = 0; }
    if (cty) unlocked[3] = 1;
    if (us) unlocked[4] = 1;
}
/* the chain has ended: fallen dominoes are gone, standing ones (beyond a gap) stay for the next lap */
static void chain_end(void) {
    int w = 0;
    for (int i = 0; i < ndom; i++) if (dom[i].state != 2) dom[w++] = dom[i];
    ndom = w; chain_on = 0; chain_i = 0; chain_len = 0; chain_tricks = 0;
    if (cleared) {                              /* all required tricks are lit: the stage is clear */
        int behind = 0; for (int i = 0; i < ndom; i++) if (dom[i].state == 0) behind++;
        score += 2000 - behind * 10; if (score < 0) score = 0;      /* clear bonus, less the dominoes left standing */
        if (creator_play) {                     /* a creator level: no records, no campaign progress, no ending */
            clear_rank = -1; clear_rank_was = -1;
        } else {
            if (score > stage_best[stage]) stage_best[stage] = score;
            if (stage_best[stage] > best) best = stage_best[stage];
            clear_rank = rank_for(stage, score);
            clear_rank_was = best_rank[stage];
            if (clear_rank > best_rank[stage]) best_rank[stage] = clear_rank;
            if (stage == NSTAGE - 1) { campaign_done = 1; cr_open = 1; unlock_check(); }   /* all six cleared: the creator opens */
        }
        state = ST_RESULT; timer = 0; say(creator_play ? "YOUR LEVEL CLEAR!" : "STAGE CLEAR!", 120); se_play(SE_CLEAR);
    } else { state = ST_RUN; timer = 0; }
}
static void update_chain(void) {
    if (!chain_on) return;
    for (int i = 0; i < ndom; i++) {          /* every domino behind the head keeps falling to flat */
        dom_t *e = &dom[i];
        if (e->state == 1) { e->tilt += CHAIN_GROW + e->tilt / CHAIN_DIV; if (e->tilt >= FALL_MAX) { e->tilt = FALL_MAX; e->state = 2; } }
    }
    int done = 0;
    if (chain_i >= ndom) done = 1;
    else {
        dom_t *d = &dom[chain_i];
        if (d->state == 0) {
            d->state = 1; chain_len++; se_play(SE_CHAIN0 + ((chain_len >> 1) > 15 ? 15 : (chain_len >> 1)));   /* the chain climbs the scale */
            score += 10 + (chain_len > 60 ? 60 : chain_len);          /* domino power gauge: a longer run scores more a piece */
            if (d->trick >= 0) {                                      /* the falling domino presses the trick switch */
                gad_t *g = &gad[d->trick]; g->fired = 1; g->t = 0; tricks++; chain_tricks++;
                if (g->required) req_done++;
                score += 500 * chain_tricks;                          /* tricks in one chain double, triple... */
                supply += g->refund;                                  /* each trick gives its own number of dominoes back */
                if (req_done >= CS->need) cleared = 1;
                cut_g = d->trick; cut_t = 0; state = ST_CUT; timer = 0;   /* the trick reacts: a little cutscene */
                se_play(SE_TRICK);
                return;
            }
        }
        if (d->tilt >= FALL_NEXT) {
            if (chain_i + 1 < ndom) {
                dom_t *n = &dom[chain_i + 1]; int dx = n->x - d->x, dz = n->z - d->z;
                if (dx * dx + dz * dz > MAXGAP * MAXGAP) {
                    /* a gap stops the chain - unless a standing domino on a hint tile lies just ahead: the hint
                     * tile links the chain across the gap, so the next trick fires in the same chain */
                    int link = -1;
                    for (int j = chain_i + 1; j < ndom; j++) if (dom[j].state == 0) {
                        int hs = sdiff(dom[j].s, d->s);
                        if (hs > 0 && hs <= HINT_LINK && hint_at(dom[j].s, dom[j].lat) >= 0) { link = j; break; }
                    }
                    if (link >= 0) { chain_i = link; say("HINT! THE CHAIN LINKS ON", 90); }
                    else { done = 1; say("GAP! THE CHAIN STOPPED", 90); }
                } else chain_i++;
            } else done = 1;
        }
    }
    if (done) {
        int falling = 0; for (int i = 0; i < ndom; i++) if (dom[i].state == 1) { falling = 1; break; }
        if (!falling) chain_end();
    }
}
static void update_run(void) {
    const int L = CS->len;
    if (stall_t > 0) { stall_t--; return; }     /* stood still on a stall tile (original kind 3) */
    if (reel_t > 0) { reel_t--; return; }          /* stumbled into the intruder: he reels for a second and lays nothing */
    static const int spd_mul[5] = {100, 100, 108, 85, 120};   /* character speed: Mr/Miss, Bruce +8%, Pierre -15%, D-M-?0 +20% */
    int spd = speed_sel ? SPD_FAST : SPD_SLOW;              /* 16ths of a unit per frame */
    if (HELD(PAD_UP)) spd = SPD_FAST; if (HELD(PAD_DOWN)) spd = SPD_SLOW;
    spd = spd * spd_mul[character >= 0 && character < 5 ? character : 0] / 100;
    if (slow_t > 0) { slow_t--; if (!HELD(PAD_UP)) spd = SPD_SLOW; }
    else if (fast_t > 0) { fast_t--; if (!HELD(PAD_DOWN)) spd = SPD_FAST; }
    if (drag_t > 0) { drag_t--; spd = spd * DRAG_PCT / 100; }   /* drag tile: 30% of the speed for a moment */
    ps16 += spd;
    int ps = wrap_s(PS);
    if (HELD(PAD_LEFT)) plat += 7; if (HELD(PAD_RIGHT)) plat -= 7;
    { int llo, lhi; lane_at(CS, ps, &llo, &lhi); if (plat < llo) plat = llo; if (plat > lhi) plat = lhi; }
    /* the intruder patrols its stretch of lane; running into it makes Dom stumble (no death) */
    {
        const obs_def_t *od = &OBS[stage];
        int cell = ps / 200;                                  /* Dom's board cell coordinate (200-unit cells) */
        if (cell != obs_cell) { obs_cell = cell; obs_newcell = 1; }
        if (!obs_active) {
            if (ps >= 200) { obs_active = 1; obs_walk = 1; obs_step = 0; obs_newcell = 0; obs_dir = -1; }
        } else if (obs_walk) {
            obs_step++;
            if ((obs_step & 1) == 0) obs_pos14 += obs_dir * OBS_STEP14;
            if (obs_step >= 14) { obs_walk = 0; obs_hold = 0; }
        } else if (++obs_hold >= 16 && obs_newcell) {
            obs_newcell = 0; obs_hold = 0; obs_walk = 1; obs_step = 0;
            if (obs_dir < 0 && obs_pos14 <= od->lo * 14) obs_dir = 1;
            else if (obs_dir > 0 && obs_pos14 >= od->hi * 14) obs_dir = -1;
        }
        { int os = wrap_s((obs_pos14 + 7) / 14), dl = plat - od->lat, ds = sdiff(ps, os);
          if (ds > -OBS_HIT && ds < OBS_HIT && dl > -OBS_HIT && dl < OBS_HIT) {
              reel_t = REEL_LEN; say("INTRUDER! DOM STUMBLED", 60); se_play(SE_BUMP);
          } }
    }
    /* running fast earns points, slowing down loses them */
    if (spd >= SPD_FAST) { if (++pt_speed >= 4) { pt_speed = 0; score += 1; } }
    else { if (++pt_speed >= 16) { pt_speed = 0; if (score > 0) score--; } }
    /* a face button held lays dominoes behind him (all four unless BUTTON ASSIGN picked one) */
    if (lay_held()) {
        int last = ndom ? dom[ndom - 1].us : -9999;
        if (PS - last >= SPACING) place_domino();
        if (supply <= 0 && (frame_no & 31) == 0) say("OUT OF DOMINOES!", 40);
    }
    if (++ptick >= 3) { ptick = 0; pframe++; }
    /* floor tiles */
    int on_drag = 0;
    for (int i = 0; i < CS->ntile; i++) {
        int ds = sdiff(ps, tiles[i].s), dl = plat - tiles[i].lat;
        if (ds <= -TILE_LONG || ds >= TILE_LONG || dl <= -TILE_SIDE || dl >= TILE_SIDE) continue;
        switch (tiles[i].kind) {
        case TK_RECOVER: if (!tiles[i].used) { tiles[i].used = 1; stam = STAM_MAX; stam_acc = 0; say("STAMINA FULL!", 60); } break;
        case TK_RESET: if (reset_cool == 0) {
            ndom = 0; chain_len = 0; tricks = 0; req_done = 0; cleared = 0; reset_cool = 90;
            for (int g = 0; g < CS->ngad; g++) { gad[g].armed = 0; gad[g].dom_i = -1; gad[g].fired = 0; gad[g].t = 0; }
            say("RESET! LINE AND TRICKS CLEARED", 90);
        } break;
        case TK_ACCEL: if (fast_t == 0 && slow_t == 0) { fast_t = TILE_TIME; say("SPEED UP!", 40); } break;
        case TK_DECEL: if (slow_t == 0 && fast_t == 0) { slow_t = TILE_TIME; say("SLOW DOWN!", 40); } break;
        case TK_DRAG: on_drag = 1; if (!drag_hold) { drag_t = DRAG_TIME; say("DRAGGED!", 40); } break;
        case TK_STALL: if (stall_cool == 0) { stall_t = STALL_TIME; stall_cool = STALL_TIME + STALL_COOL; say("STOPPED!", 40); } break;
        case TK_GOAL: break;                     /* the original's lap end: a marker, our lap end is the domino bump */
        }
    }
    drag_hold = on_drag;
    if (reset_cool > 0) reset_cool--;
    if (stall_cool > 0) stall_cool--;
    /* stamina drains while he runs; zero is GAME OVER.  Each character has his or her own breath (per 100 frames). */
    {
        static const int stam_mul[5] = {100, 105, 95, 150, 90};
        stam_acc += stam_mul[character >= 0 && character < 5 ? character : 0];
        while (stam_acc >= 100) { stam_acc -= 100; if (stam > 0) stam--; }
    }
    if (stam <= 0) { state = ST_FAIL; fail_reason = 1; timer = 0; say("GAME OVER", 120); se_play(SE_FAIL); return; }
    if (supply <= 0 && ndom == 0 && !cleared) { state = ST_FAIL; fail_reason = 2; timer = 0; se_play(SE_FAIL); return; }
    /* a full lap back to the first standing domino: he must be in its lane to bump it, then the line falls */
    if (ndom > 0 && dom[0].state == 0 && PS >= dom[0].us + L) {
        int dl = plat - dom[0].lat; if (dl < 0) dl = -dl;
        if (dl <= BUMP_LAT) {
            chain_on = 1; chain_i = 0; chain_len = 0; chain_tricks = 0; state = ST_CHAIN; timer = 0;
            say("BUMP! WATCH THE CHAIN...", 120); se_play(SE_BUMP);
        }
    }
    for (int g = 0; g < CS->ngad; g++) if (gad[g].fired) gad[g].t++;
    int x, z, a; track_pos(PS, plat, &x, &z, &a);
    int ty = ground_y(PS, plat); py += (ty - py) / 3;
    /* back to the camera, smile forward */
    int want = (1024 - a) & 4095;
    int diff = ((want - pyaw + 2048) & 4095) - 2048; pyaw = (pyaw + diff / 3) & 4095;
}

/* ---------------------------------------------------------------- original-style front end: block letters, tiles, mat */
/* is there room in this frame's packet buffer for n more bytes? */
static inline int room(int n) { return nextpri + n < pktend; }
/* 2D tiles are collected and added to the ordering table in reverse: the first one drawn is the first one
   added to the bucket, so the first call ends up at the bottom and the last call on top. */
#define MAXUI 3600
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
static const uint8_t GFONT[42][7] = {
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
    {0,0,0,0,0,12,12}, {4,4,4,4,4,0,4}, {14,17,1,2,4,0,4}, {0,0,0,31,0,0,0}, {0,12,12,0,12,12,0},
    {4,4,8,0,0,0,0}
};
static const char GFONT_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?-:'";
static int glyph_index(char c) {
    if (c == ' ') return -1;              /* a space is no glyph: strchr would find the end of the table */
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
/* the title logo: NO ONE CAN STOP / MR. DOMINO 2 with the domino badge at the top right, as in the original */
static void logo_tile(int x, int y, int w, int h, int kind);
static void front_logo(void) {
    big_text(12, 10, 2, "NO ONE CAN STOP", 250, 248, 240);
    big_text(12, 34, 2, "MR.", 250, 248, 240);
    big_text(48, 28, 4, "DOMINO", 250, 248, 240);
    big_text(200, 28, 4, "2", 250, 248, 240);
    rect(232, 6, 84, 90, 16, 12, 30);
    rect(235, 9, 78, 84, 24, 110, 200);
    rect(238, 12, 72, 78, 246, 244, 236);
    logo_tile(246, 18, 56, 66, 0);
    rect(246, 90, 56, 3, 16, 12, 30);
}
/* a white domino tile with a dark border, divider and pips (kind 0: 2 over 3, kind 1: 3 over 2) */
static void logo_tile(int x, int y, int w, int h, int kind) {
    rect(x - 3, y - 3, w + 6, h + 6, 16, 12, 30);
    rect(x, y, w, h, 244, 240, 230);
    rect(x + 4, y + h / 2 - 1, w - 8, 2, 30, 30, 38);
    int ps = w / 5; if (ps < 6) ps = 6;
    int x1 = x + w / 4, x2 = x + w * 3 / 4, xm = x + w / 2;
    int y1 = y + h / 4, y2 = y + h * 3 / 4;
    rect(x1 - ps / 2, y1 - ps / 2, ps, ps, 28, 28, 36); rect(x2 - ps / 2, y1 - ps / 2, ps, ps, 28, 28, 36);
    if (kind == 1) {
        rect(x1 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36); rect(xm - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36); rect(x2 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36);
    } else {
        rect(x1 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36); rect(x2 - ps / 2, y2 - ps / 2, ps, ps, 28, 28, 36);
    }
}
/* a die face (0-9 pips) in a 3x3 grid for the SELECT NUMBER overlay on the character's back */
static void pip_dot(int x, int y) {
    rect(x - 2, y - 2, 4, 4, 28, 26, 32); rect(x - 1, y - 3, 2, 6, 28, 26, 32); rect(x - 3, y - 1, 6, 2, 28, 26, 32);
}
static void draw_pips(int cx, int cy, int n) {
    static const uint16_t M[10] = {0, 0x010, 0x044, 0x054, 0x155, 0x157, 0x16d, 0x15d, 0x1ef, 0x1ff};
    uint16_t m = M[n < 0 || n > 9 ? 0 : n];
    for (int i = 0; i < 9; i++) if (m & (1 << i)) pip_dot(cx + ((i % 3) - 1) * 11, cy + ((i / 3) - 1) * 8);
}

/* ---------------------------------------------------------------- drawing */
#define DOMCLUT ((481 << 6) | (CHAR_CLUT_X / 16))
#define VIEWD 3400
static SVECTOR pose[128];
static int visible(int x, int z, int r) {
    int s = SIN(camyaw), c = COS(camyaw), dx = x - camx, dz = z - camz;
    int d = (dx * c + dz * s) >> 12, side = (dx * s - dz * c) >> 12; if (side < 0) side = -side;
    return !(d < -r || d > VIEWD + r || side > d + d / 2 + r + 300);
}
/* the chosen character, with the original's own mesh and his own animation clip */
static void draw_character(int clip, int frame, int yaw_add) {
    const OBJ *ch = &charO[character < nchar ? character : 0];
    int nvm = ch->h->nv;
    for (int i = 0; i < nvm && i < 128; i++) pose[i] = ch->v[i];
    if (nclip > 0) {
        int c = clip; if (c < 0 || c >= nclip) c = 0;
        int n = clipn[c], nv = clipnv[c];
        if (n > 0) {
            int f = frame % n; if (f < 0) f = 0;
            const int16_t *d = (const int16_t *)(clipf[c] + f * nv * 6);
            for (int i = 0; i < nvm && i < 128 && i < nv; i++) {
                pose[i].vx += d[i * 3]; pose[i].vy += d[i * 3 + 1]; pose[i].vz += d[i * 3 + 2];
            }
        }
    }
    int x, z, a; track_pos(PS, plat, &x, &z, &a);
    set_object(x, py, z, (pyaw + yaw_add) & 4095, 0);
    rgb_ov = 128;
    if ((state == ST_RUN || state == ST_CHAIN || state == ST_FAIL) && stam < STAM_MAX) {
        int t = 40 + 88 * stam / STAM_MAX; if (t < 128) rgb_ov = t;       /* his body darkens as stamina drains */
    }
    tsb_ov = char_tsb; clut_ov = (480 << 6) | (CHAR_CLUT_X / 16);
    draw_obj(ch, pose, -30);
    tsb_ov = -1; clut_ov = -1; rgb_ov = -1;
}
/* a flat coloured square on the floor for a stage tile (the disc's floor tiles carry no usable positions for these) */
static void draw_floor_tile(int x, int y, int z, int yaw, int r, int g, int b, int size) {
    if (nextpri + 64 >= pktend) return;
    SVECTOR v[4]; int hs = size / 2;
    v[0].vx = -hs; v[0].vy = 0; v[0].vz = -hs; v[1].vx = hs; v[1].vy = 0; v[1].vz = -hs;
    v[2].vx = hs; v[2].vy = 0; v[2].vz = hs; v[3].vx = -hs; v[3].vy = 0; v[3].vz = hs;
    for (int i = 0; i < 4; i++) v[i].pad = 0;
    set_object(x, y, z, yaw, 0);
    int z0, z1, z2, z3;
    BARRIER();
    gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_stsz3(&z0, &z1, &z2);
    if (z0 < 30 || z1 < 30 || z2 < 30) return;
    POLY_F4 *p = (POLY_F4 *)nextpri;
    setPolyF4(p);
    gte_stsxy3(&p->x0, &p->x1, &p->x2);
    gte_ldv0(&v[3]); gte_rtps(); gte_stsz(&z3);
    if (z3 < 30) return;
    gte_stsxy(&p->x3);
    setRGB0(p, r, g, b);
    int za = (z0 + z1 + z2 + z3) >> 2;
    int ot = (za >> 2) + 3; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    addPrim(db[dba].ot + ot, p); nextpri += sizeof(POLY_F4);
}
/* the select screens show the real 3D character alone on the mat: front view for SELECT CHARACTER, back view for
 * SELECT NUMBER and SELECT SPEED.  The camera pitches down 25 degrees, so its height is set to put the feet at
 * screen y ~176 and the head at ~64 (camera distance 440, height 295 above the floor). */
#define SEL_D 440
#define SEL_H 295
static void draw_select_scene(int back) {
    int x, z, a; track_pos(PS, plat, &x, &z, &a);
    int fwdx = COS(a), fwdz = SIN(a), cx, cz, cyaw;
    if (!back) { cx = x + ((fwdx * SEL_D) >> 12); cz = z + ((fwdz * SEL_D) >> 12); cyaw = (a + 2048) & 4095; }
    else { cx = x - ((fwdx * SEL_D) >> 12); cz = z - ((fwdz * SEL_D) >> 12); cyaw = a; }
    set_camera(cx, py + SEL_H, cz, cyaw);
    draw_character(0, 0, 0);
}
/* ---------------------------------------------------------------- the opening cinematic (after the title, as in the original)
 * The original plays its opening movie before the menu: the "NO ONE CAN STOP Mr. DOMINO!!!!!! / NOW LOADING!!" card pops
 * up word by word, rings of light grow into a white flash, Mr. Domino rises out of the mist into a blue sky, then stands
 * on green hills at dusk, the other four heroes each get a shot over their own colour, and the logo closes it.  This
 * engine has no movie decoder, so the same shots are played with the real character meshes in front of 2D backdrops. */
static void intro_ring(int cx, int cy, int r, int th, int cr, int cg, int cb) {
    if (r <= th + 2) return;
    bg_tile(cx - r, cy - r, 2 * r, th, cr, cg, cb); bg_tile(cx - r, cy + r - th, 2 * r, th, cr, cg, cb);
    bg_tile(cx - r, cy - r + th, th, 2 * r - 2 * th, cr, cg, cb); bg_tile(cx + r - th, cy - r + th, th, 2 * r - 2 * th, cr, cg, cb);
}
/* one of the five real characters standing alone in front of the cinematic backdrop */
static void draw_hero(int who, int x, int y, int z, int yaw, int clip, int frame) {
    const OBJ *ch = &charO[who < 0 || who >= nchar ? 0 : who];
    int nvm = ch->h->nv;
    for (int i = 0; i < nvm && i < 128; i++) pose[i] = ch->v[i];
    if (nclip > 0) {
        int c = clip; if (c < 0 || c >= nclip) c = 0;
        int n = clipn[c], nv = clipnv[c];
        if (n > 0) {
            int f = frame % n; if (f < 0) f = 0;
            const int16_t *d = (const int16_t *)(clipf[c] + f * nv * 6);
            for (int i = 0; i < nvm && i < 128 && i < nv; i++) {
                pose[i].vx += d[i * 3]; pose[i].vy += d[i * 3 + 1]; pose[i].vz += d[i * 3 + 2];
            }
        }
    }
    set_object(x, y, z, yaw & 4095, 0);
    tsb_ov = char_tsb; clut_ov = (480 << 6) | (CHAR_CLUT_X / 16);
    draw_obj(ch, pose, 0);
    tsb_ov = -1; clut_ov = -1;
}
#define INTRO_LEN 910
static void intro_render(void) {
    int t = timer < 0 ? 0 : timer;
    if (t < 150) {
        /* the original's loading card: NO / ONE / CAN / STOP ... MR. DOMINO!!!!!! / NOW LOADING!! on beige */
        bg_tile(0, 0, SW, SH, 198, 180, 136);
        for (int i = 0; i < 40; i++) bg_tile(i * 8, 150 + ((i & 1) ? 3 : -3), 8, 3, 40, 36, 34);
        bg_flush();
        static const char *W[4] = {"NO", "ONE", "CAN", "STOP"}; static const int WX[4] = {30, 92, 152, 214};
        for (int i = 0; i < 4; i++) if (t >= 4 + i * 12) big_text(WX[i], 24, 3, W[i], 250, 248, 240);
        if (t >= 54) big_text_c(68, 4, "MR. DOMINO 2!", 250, 248, 240);
        if (t >= 64) big_text_c(112, 2, "BACK FROM THE BONEYARD", 250, 248, 240);
        if (t >= 74 && (t < 98 || (t & 16))) big_text_c(170, 2, "NOW LOADING!!", 250, 248, 240);
        return;
    }
    if (t < 330) {
        /* rings of light open in the dark and grow into a white flash */
        int u = t - 150;
        if (u > 120) bg_tile(0, 0, SW, SH, 255, 255, 255);
        bg_tile(0, 0, SW, SH, 8, 14, 44);
        int g = 26 + u / 2; if (g > 150) g = 150;
        bg_tile(160 - g, 120 - g, 2 * g, 2 * g, 246, 240, 255);
        for (int k = 0; k < 6; k++) {
            int rr = 24 + ((u * 2 + k * 44) % 270), br = 110 + 100 * k / 5;
            intro_ring(160, 120, rr, 9, br, br, 255);
        }
        bg_flush();
        return;
    }
    if (t < 500) {
        /* Mr. Domino rises out of the white mist into a blue sky */
        int u = t - 330, n = 170;
        for (int y = 0; y < SH; y += 8) {
            int k = y * 255 / SH;
            bg_tile(0, y, SW, 8, 18 + k * 50 / 255, 66 + k * 60 / 255, 170 + k * 40 / 255);
        }
        for (int i = 0; i < 8; i++) bg_tile(0, 152 + i * 11, SW, 12, 246, 248, 255);
        for (int i = 0; i < 10; i++) bg_tile(20 + i * 30 + ((u / 3 + i * 13) % 14), 140 + (i & 1) * 8, 30, 10, 246, 248, 255);
        bg_flush();
        set_camera(0, 247, -330, 1024);
        draw_hero(0, 0, -170 + u * 180 / n, 0, 640 + u * 240 / n, 0, 0);
        return;
    }
    if (t < 670) {
        /* Mr. Domino on green hills under a dusk sky */
        int u = t - 500;
        for (int y = 0; y < 120; y += 8) {
            int k = y * 255 / 120;
            bg_tile(0, y, SW, 8, 22 + k * 160 / 255, 36 + k * 96 / 255, 118 - k * 24 / 255);
        }
        bg_tile(0, 120, SW, 16, 250, 168, 92);
        bg_tile(0, 136, SW, 104, 44, 116, 64);
        bg_tile(0, 150, 130, 90, 58, 138, 78); bg_tile(196, 146, 124, 94, 54, 130, 74);
        bg_tile(64, 166, 190, 74, 70, 150, 86);
        bg_flush();
        set_camera(0, 250, -360, 1024);
        draw_hero(0, 0, 0, 0, 1024 + 300 + u / 2, 0, 0);
        return;
    }
    if (t < 790) {
        /* the other four heroes, each over their own colour, with their name */
        int u = t - 670, who = 1 + u / 30, ph = u % 30;
        if (who > 4) who = 4;
        static const int C[4][3] = {{20, 90, 104}, {70, 40, 116}, {126, 66, 28}, {28, 58, 40}};
        for (int y = 0; y < SH; y += 8) {
            int k = y * 255 / SH;
            bg_tile(0, y, SW, 8, C[who - 1][0] + k * 46 / 255, C[who - 1][1] + k * 46 / 255, C[who - 1][2] + k * 52 / 255);
        }
        bg_tile(0, 198, SW, 42, 18, 20, 38);
        bg_flush();
        set_camera(0, 260, -380, 1024);
        draw_hero(who, 0, 0, 0, 1024 + 330 + ph / 3, 0, 0);
        big_text_c(208, 2, CNAME[who], 250, 248, 240);
        return;
    }
    /* the logo card */
    mat_bg(0);
    front_logo();
    if ((t >> 4) & 1) big_text_c(160, 2, "GET READY!", 255, 222, 80);
    else big_text_c(160, 2, "GET READY!", 255, 120, 96);
}
/* the ending: the White House is cleared, so Mr. Domino stands in the Oval Office as president */
#define END_LEN 900
static void end_render(void) {
    /* cream walls, gold curtains, two daylit windows, the seal in the blue carpet */
    bg_tile(0, 0, SW, SH, 236, 228, 206);
    bg_tile(0, 0, SW, 18, 214, 202, 174);
    bg_tile(0, 18, SW, 4, 246, 242, 230);
    bg_tile(0, 150, SW, 90, 34, 48, 92);
    bg_tile(0, 150, SW, 4, 220, 200, 150);
    bg_tile(0, 0, 32, 152, 206, 168, 64); bg_tile(288, 0, 32, 152, 206, 168, 64);
    for (int i = 0; i < 5; i++) { bg_tile(5 + i * 6, 0, 3, 152, 168, 130, 44); bg_tile(292 + i * 6, 0, 3, 152, 168, 130, 44); }
    bg_tile(40, 26, 32, 52, 186, 214, 236); bg_tile(248, 26, 32, 52, 186, 214, 236);
    bg_tile(55, 26, 2, 52, 120, 146, 170); bg_tile(263, 26, 2, 52, 120, 146, 170);
    for (int r = 24; r > 0; r -= 4) bg_tile(58 - r, 108 - r, 2 * r, 2 * r, r > 14 ? 46 : 58, r > 14 ? 62 : 74, r > 14 ? 112 : 124);
    bg_tile(52, 102, 12, 12, 236, 228, 206);
    bg_tile(120, 34, 80, 118, 34, 48, 92);          /* the dark panel behind the president */
    bg_tile(116, 34, 3, 118, 206, 168, 64); bg_tile(201, 34, 3, 118, 206, 168, 64);
    bg_tile(206, 150, 84, 5, 120, 82, 48);          /* the desk in front of him */
    bg_flush();
    set_camera(0, 240, -500, 1024);
    draw_hero(0, 0, -30, 0, 1024 + 330, 0, 0);
}
/* fill the save block from the live game state, and restore the game state from a loaded save */
static void save_fill(save_data_t *s) {
    save_default(s);
    s->stage = (uint8_t)(stage >= 0 && stage < NSTAGE ? stage : 0);
    s->character = (uint8_t)character; s->speed = (uint8_t)speed_sel; s->lay = (uint8_t)lay_mode;
    s->bgm = (uint8_t)sound_bgm; s->se = (uint8_t)sound_se; s->voice = (uint8_t)sound_voice;
    s->continues = (uint8_t)continues; s->creator = (uint8_t)cr_open;
    for (int i = 0; i < 5; i++) s->unlocked[i] = (uint8_t)unlocked[i];
    for (int i = 0; i < NSTAGE; i++) { s->best_rank[i] = (int8_t)best_rank[i]; s->stage_best[i] = (uint32_t)stage_best[i]; }
}
static void save_apply(const save_data_t *s) {
    for (int i = 0; i < 5; i++) unlocked[i] = s->unlocked[i] ? 1 : 0;
    unlocked[0] = 1; unlocked[1] = 1;        /* Mr. and Miss Domino are always there */
    character = (s->character < 5 && unlocked[s->character]) ? s->character : 0;
    speed_sel = s->speed ? 1 : 0; lay_mode = s->lay <= 4 ? s->lay : 0;
    sound_bgm = s->bgm <= 10 ? s->bgm : 8; sound_se = s->se <= 10 ? s->se : 8; sound_voice = s->voice <= 10 ? s->voice : 8;
    continues = s->continues;
    cr_open = s->creator ? 1 : 0;
    for (int i = 0; i < NSTAGE; i++) { best_rank[i] = s->best_rank[i]; stage_best[i] = s->stage_best[i]; }
    total = 0;
    load_stage(s->stage < NSTAGE ? s->stage : 0);
    load_character_anim(character);
    reset_level();
    have_save = 1;
}
static void draw_world(void) {
    set_object(0, 0, 0, 0, 0);
    for (int i = 0; i < nfloor; i++) { const OHDR *h = floorO[i].h; if (visible(h->cx, h->cz, h->r)) draw_obj(&floorO[i], 0, 14); }
    /* dominoes: pips face the way he runs (not at the player), and they fall the way he ran */
    for (int i = 0; i < ndom; i++) {
        dom_t *d = &dom[i]; if (!visible(d->x, d->z, 120)) continue;
        set_object(d->x, d->y + CS->dom_dy, d->z, (1024 - d->a) & 4095, d->tilt);   /* pips face the way he runs: the player sees their backs */
        clut_ov = DOMCLUT; draw_obj(&propO[CS->pdom], 0, 0); clut_ov = -1;
    }
    /* trick pads (flat chevron tile prop) and gadget props */
    for (int g = 0; g < CS->ngad; g++) {
        int x, z, a; track_pos(gad[g].s, gad[g].lat, &x, &z, &a); if (!visible(x, z, 200)) continue;
        int y = ground_y(gad[g].s, gad[g].lat);
        set_object(x, y + 2, z, (1024 - a) & 4095, 0); draw_obj(&propO[CS->ppad], 0, 4);
        int hop = 0, spin = 0;
        if (gad[g].fired && gad[g].t < CUT_LEN) {
            int ht = gad[g].t < 60 ? gad[g].t : 120 - gad[g].t; if (ht < 0) ht = 0;
            hop = (SIN(ht * 40) * 230) >> 12; if (hop < 0) hop = -hop;
            spin = gad[g].t * 130;
        }
        int glat = gad[g].lat + (gad[g].lat > 0 ? CS->gside : -CS->gside);
        int gx, gz, ga; track_pos(gad[g].s + 40, glat, &gx, &gz, &ga);
        set_object(gx, ground_y(gad[g].s + 40, glat) + 50 + hop, gz, spin, spin / 2); draw_obj(&propO[gad[g].prop], 0, 0);
    }
    /* the stage's intruder (jama): the stage's domino prop, bouncing along its stretch of lane */
    {
        const obs_def_t *od = &OBS[stage]; int os = wrap_s((obs_pos14 + 7) / 14), ox, oz, oa;
        track_pos(os, od->lat, &ox, &oz, &oa);
        if (visible(ox, oz, 200)) {
            int hop = (SIN((frame_no & 63) * 64) * 40) >> 12; if (hop < 0) hop = -hop;
            set_object(ox, ground_y(os, od->lat) + 40 + hop, oz, (frame_no * 90) & 4095, (frame_no * 45) & 4095);
            draw_obj(&propO[CS->pdom], 0, 0);
        }
    }
    /* stage floor tiles: recover = white, reset = yellow, accel = flashing blue, decel = flashing red, hint = cyan,
     * stall = flashing grey (original kind 3), drag = flashing gold (kind 14), goal = white strip (kind 15) */
    for (int i = 0; i < CS->ntile; i++) {
        if (tiles[i].kind == TK_RECOVER && tiles[i].used) continue;
        int x, z, a; track_pos(tiles[i].s, tiles[i].lat, &x, &z, &a); if (!visible(x, z, 120)) continue;
        int r, g, b, on = (frame_no >> 3) & 1;
        if (tiles[i].kind == TK_RECOVER) { r = 246; g = 242; b = 232; }
        else if (tiles[i].kind == TK_RESET) { r = 250; g = 205; b = 60; }
        else if (tiles[i].kind == TK_ACCEL) { r = on ? 70 : 36; g = on ? 130 : 70; b = on ? 250 : 140; }
        else if (tiles[i].kind == TK_HINT) { r = on ? 90 : 50; g = on ? 220 : 180; b = 230; }
        else if (tiles[i].kind == TK_STALL) { r = on ? 200 : 120; g = on ? 200 : 120; b = on ? 200 : 120; }
        else if (tiles[i].kind == TK_DRAG) { r = on ? 250 : 150; g = on ? 225 : 120; b = on ? 70 : 20; }
        else if (tiles[i].kind == TK_GOAL) { r = on ? 250 : 190; g = on ? 250 : 190; b = on ? 250 : 190; }
        else { r = on ? 240 : 130; g = on ? 90 : 50; b = on ? 70 : 40; }
        draw_floor_tile(x, ground_y(tiles[i].s, tiles[i].lat) + 3, z, (1024 - a) & 4095, r, g, b, 90);
    }
    /* static scenery: the stage overlay's prop list (world x, y, z, model index and angle) */
    for (int i = 0; i < CS->nscen; i++) {
        const scen_t *sc = &CS->scen[i];
        if (sc->model >= nprop || !visible(sc->x, sc->z, 220)) continue;
        set_object(sc->x, sc->y, sc->z, sc->yaw, 0); draw_obj(&propO[sc->model], 0, 0);
    }
    draw_character(state == ST_RESULT ? 6 : (state == ST_CHAIN ? 0 : 1), (state == ST_RUN || state == ST_COUNT) ? pframe : 0, 0);
}

/* ---------------------------------------------------------------- level creator screens: 2D map of the track */
static int cr_mx, cr_my, cr_ms, cr_x0, cr_z0;   /* map origin on screen, pixels per 1000 world units, world min x/z */
static void cr_map_setup(void) {
    const stage_t *st = &STAGES[cr_track];
    int x0 = st->tx[0], x1 = x0, z0 = st->tz[0], z1 = z0;
    for (int i = 1; i < st->ns; i++) {
        if (st->tx[i] < x0) x0 = st->tx[i]; if (st->tx[i] > x1) x1 = st->tx[i];
        if (st->tz[i] < z0) z0 = st->tz[i]; if (st->tz[i] > z1) z1 = st->tz[i];
    }
    int w = x1 - x0 ? x1 - x0 : 1, h = z1 - z0 ? z1 - z0 : 1;
    int sx = (272 - 10) * 1000 / w, sy = (112 - 10) * 1000 / h;
    cr_ms = sx < sy ? sx : sy; cr_x0 = x0; cr_z0 = z0;
    cr_mx = 20 + (272 - w * cr_ms / 1000) / 2;
    cr_my = 36 + (112 - h * cr_ms / 1000) / 2;
}
static void cr_map_xy(int x, int z, int *px, int *py) {
    *px = cr_mx + (x - cr_x0) * cr_ms / 1000; *py = cr_my + (z - cr_z0) * cr_ms / 1000;
}
static void cr_map_line(int x0, int z0, int x1, int z1, int r, int g, int b) {
    int px0, py0, px1, py1; cr_map_xy(x0, z0, &px0, &py0); cr_map_xy(x1, z1, &px1, &py1);
    int dx = px1 - px0, dy = py1 - py0; if (dx < 0) dx = -dx; if (dy < 0) dy = -dy;
    int n = dx > dy ? dx : dy; if (n < 1) n = 1;
    int lx = -999, ly = -999;
    for (int i = 0; i <= n; i += 2) {
        int px = px0 + (px1 - px0) * i / n, py = py0 + (py1 - py0) * i / n;
        if (px == lx && py == ly) continue;
        rect(px - 1, py - 1, 3, 3, r, g, b); lx = px; ly = py;
    }
}
static int cr_sdist(const stage_t *st, int a, int b) { int d = a - b; if (d < 0) d = -d; if (d > st->len / 2) d = st->len - d; return d; }
static void cr_draw_map(void) {
    const stage_t *st = &STAGES[cr_track];
    cr_map_setup();
    panel(16, 30, 288, 126);
    for (int i = 0; i < st->ns; i += 2) {
        int j = i + 2; if (j > st->ns) j = st->ns;
        cr_map_line(st->tx[i], st->tz[i], st->tx[j], st->tz[j], 205, 208, 222);
    }
    { int px, py; cr_map_xy(st->tx[0], st->tz[0], &px, &py); rect(px - 3, py - 3, 7, 7, 70, 230, 110); }   /* start */
    for (int i = 0; i < cr_n; i++) {
        int x, z, px, py; cr_track_pos(cr_track, cr_obs[i].s, cr_obs[i].lat, &x, &z); cr_map_xy(x, z, &px, &py);
        int on = cr_sdist(st, cr_obs[i].s, cr_cur) <= CREATOR_STEP;
        rect(px - 4, py - 4, 9, 9, 20, 20, 30);
        rect(px - 3, py - 3, 7, 7, 255, on ? ((frame_no & 8) ? 240 : 150) : 190, on ? 60 : 40);
    }
    { int x, z, px, py, lat = cr_lane_lat(cr_track, cr_cur, cr_lane);
      cr_track_pos(cr_track, cr_cur, lat, &x, &z); cr_map_xy(x, z, &px, &py);
      rect(px - 4, py - 4, 9, 9, 20, 30, 46);
      rect(px - 3, py - 3, 7, 7, (frame_no & 16) ? 70 : 230, (frame_no & 16) ? 220 : 240, 250); }
}

/* ---------------------------------------------------------------- HUD + front-end screens (block letters) */
static void hud(void) {
    char b[64];
    int playing = state == ST_COUNT || state == ST_RUN || state == ST_CHAIN || state == ST_CUT || state == ST_PAUSE
               || state == ST_RESULT || state == ST_FAIL;
    if (playing) {
        sprintf(b, "PTS %d", score); big_text(6, 6, 1, b, 250, 248, 240);
        sprintf(b, "DOM %d", supply); big_text(SW - 6 - big_w(b, 1), 6, 1, b, 250, 248, 240);
        if (state == ST_RUN || state == ST_CHAIN || state == ST_CUT || state == ST_COUNT || state == ST_PAUSE || state == ST_RESULT) {
            sprintf(b, "STAGE %d", stage + 1); big_text_c(6, 1, b, 200, 210, 230);
            for (int g = 0; g < CS->ngad; g++) {   /* trick lamp: gold = required fired, pale blue = extra fired, amber = armed, dark = open */
                int r = 60, gg = 66, b2 = 86;
                if (gad[g].fired) { if (gad[g].required) { r = 255; gg = 220; b2 = 70; } else { r = 150; gg = 210; b2 = 240; } }
                else if (gad[g].armed) { r = 230; gg = 140; b2 = 50; }
                rect(6 + g * 14, 20, 10, 8, 20, 22, 34); rect(7 + g * 14, 21, 8, 6, r, gg, b2);
            }
            rect(6, 32, 62, 6, 20, 22, 34);            /* domino power gauge: the dominoes that fell in one run */
            if (chain_len > 0) { int w = chain_len > 60 ? 60 : chain_len; rect(7, 33, w, 4, 255, 200, 60); }
        }
    }
    switch (state) {
    case ST_TITLE:
        front_logo();
        big_text_c(112, 2, "BACK FROM THE BONEYARD", 255, 222, 80);
        if (frame_no & 32) big_text_c(150, 2, "PRESS ANY BUTTON!", 255, 222, 80);
        big_text_c(196, 1, "NOTAREAL GAME STUDIO", 244, 248, 236);
        if (best) { sprintf(b, "BEST %d", best); big_text_c(206, 1, b, 244, 248, 236); }
        break;
    case ST_MENU: {
        front_logo();
        int n = menu_count();
        for (int i = 0; i < n; i++) {
            int kind = menu_kind(i), on = i == menu_i, dim = menu_dim(i);
            int y = 98 + i * 22; char lb[24];
            if (kind == 0) strcpy(lb, "START"); else if (kind == 1) strcpy(lb, "CONTINUE");
            else if (kind == 2) sprintf(lb, "RESTART X%d", continues);
            else if (kind == 4) strcpy(lb, "LEVEL CREATOR"); else strcpy(lb, "OPTION");
            int r, g, bb;
            if (on) { if (kind == 0) { r = 255; g = 96; bb = 96; } else if (kind == 1) { r = 120; g = 230; bb = 160; } else if (kind == 2) { r = 210; g = 210; bb = 220; } else if (kind == 4) { r = 255; g = 170; bb = 60; } else { r = 110; g = 156; bb = 250; } }
            else if (dim) { r = 104; g = 100; bb = 100; }
            else { r = 96; g = 96; bb = 104; }
            int x = (SW - big_w(lb, 2)) / 2;
            big_text(x, y, 2, lb, r, g, bb);
            if (on) { diamond(x - 16, y + 8, r, g, bb); diamond(x + big_w(lb, 2) + 16, y + 8, r, g, bb); }
        }
        big_text_c(214, 1, "UP/DOWN PICK   X OR START OK", 60, 84, 64);
        break;
    }
    case ST_OPTIONS: {
        static const char *IT[5] = {"SCORE RANKING", "SOUND MIXING", "BUTTON ASSIGN", "MEMORY CARD", "OPENING"};
        static const int OC[5][3] = {{150, 220, 120}, {255, 222, 80}, {255, 150, 60}, {250, 100, 100}, {200, 180, 250}};
        big_text_c(10, 2, "OPTION", 96, 180, 250);
        for (int i = 0; i < 5; i++) {
            int y = 70 + i * 24, on = i == opt_i;
            if (on) {
                int x = (SW - big_w(IT[i], 2)) / 2;
                big_text(x, y, 2, IT[i], OC[i][0], OC[i][1], OC[i][2]);
                diamond(x - 16, y + 8, OC[i][0], OC[i][1], OC[i][2]); diamond(x + big_w(IT[i], 2) + 16, y + 8, OC[i][0], OC[i][1], OC[i][2]);
            } else big_text_c(y, 2, IT[i], 92, 96, 110);
        }
        big_text_c(212, 1, "X  OK     TRIANGLE  BACK", 60, 84, 64);
        break;
    }
    case ST_RANKING: {
        /* the original's stage ranking screen: the stage's 10 default rivals plus YOU, three rows shown and scrolled */
        rank_t re[11];
        for (int i = 0; i < 10; i++) { re[i].n = RIVAL_NAME[rank_stage][i]; re[i].s = RIVAL_SCORE[rank_stage][i]; re[i].me = 0; }
        re[10].n = "YOU"; re[10].s = stage_best[rank_stage]; re[10].me = 1;
        for (int i = 1; i < 11; i++) { int j = i; while (j > 0 && re[j].s > re[j - 1].s) { rank_t t2 = re[j]; re[j] = re[j - 1]; re[j - 1] = t2; j--; } }
        sprintf(b, "STAGE %d RANKING", rank_stage + 1); big_text_c(10, 2, b, 150, 220, 120);
        for (int k = 0; k < 3; k++) {
            int i = rank_top + k; if (i > 10) break;
            int y = 50 + k * 46;
            sprintf(b, "%d", i + 1); big_text(26, y, 2, b, 250, 248, 240);
            big_text(78, y + 2, 2, re[i].n, re[i].me ? 255 : 120, re[i].me ? 222 : 200, re[i].me ? 80 : 240);
            sprintf(b, "%d", re[i].s); big_text(212, y + 2, 2, b, 250, 110, 100);
            big_text(212 + big_w(b, 2) + 4, y + 10, 1, "PTS", 190, 200, 225);
            for (int d = 0; d < 4; d++) diamond(90 + d * 14, y + 26, 200 - d * 26, 150 + d * 10, 90 + d * 26);
        }
        arrow_r(300, 80, 250, 248, 240); if (rank_top > 0) arrow_l(14, 80, 250, 248, 240);
        big_text_c(214, 1, "UP/DOWN SCROLL   LEFT/RIGHT STAGE   X  EXIT", 60, 84, 64);
        break;
    }
    case ST_SOUND: {
        static const char *SN[3] = {"BGM", "SE", "VOICE"};
        int *lv[3] = {&sound_bgm, &sound_se, &sound_voice};
        big_text_c(10, 2, "SOUND MIXING", 255, 222, 80);
        for (int i = 0; i < 3; i++) {
            int y = 64 + i * 38, on = i == sound_i;
            big_text(40, y, 2, SN[i], on ? 255 : 120, on ? 222 : 126, on ? 80 : 150);
            for (int k = 0; k < 10; k++) {
                int f = k < *lv[i];
                rect(130 + k * 14, y + 2, 10, 14, f ? (on ? 255 : 150) : 40, f ? (on ? 222 : 160) : 44, f ? (on ? 80 : 190) : 56);
            }
            sprintf(b, "%d", *lv[i]); big_text(282, y + 2, 1, b, 240, 240, 235);
            if (on) diamond(22, y + 9, 255, 222, 80);
        }
        big_text_c(192, 1, "LEFT/RIGHT  LEVEL     UP/DOWN  ROW", 205, 235, 210);
        big_text_c(212, 1, "TRIANGLE  BACK", 60, 84, 64);
        break;
    }
    case ST_MEMCARD:
        panel(20, 30, 280, 190);
        big_text_c(42, 2, "MEMORY CARD", 250, 110, 100);
        if (!mc_card) {
            big_text_c(84, 1, "NO MEMORY CARD EXISTS", 240, 240, 235);
            big_text_c(98, 1, "IN MEMORY CARD SLOT 1", 240, 240, 235);
            if (frame_no & 32) big_text_c(168, 1, "TRIANGLE  BACK", 255, 222, 80);
        } else if (mc_confirm) {
            big_text_c(64, 1, "CARD 1", 190, 200, 235);
            big_text_c(92, 2, "ARE YOU SURE", 255, 222, 80);
            {
                int yes = mc_confirm == 1;
                big_text(96, 124, 2, "YES", yes ? 120 : 90, yes ? 230 : 96, yes ? 160 : 110);
                big_text(200, 124, 2, "NO", !yes ? 255 : 90, !yes ? 110 : 96, !yes ? 96 : 110);
            }
            big_text_c(170, 1, "LEFT/RIGHT PICK   X OK   TRIANGLE BACK", 205, 235, 210);
        } else if (!mc_fmt) {
            big_text_c(64, 1, "CARD 1", 190, 200, 235);
            big_text_c(92, 1, "UNFORMATTED MEMORY CARD", 240, 240, 235);
            big_text_c(124, 2, "FORMAT", 255, 222, 80);
            diamond((SW - big_w("FORMAT", 2)) / 2 - 16, 132, 255, 222, 80); diamond((SW + big_w("FORMAT", 2)) / 2 + 16, 132, 255, 222, 80);
            big_text_c(196, 1, "X  OK     TRIANGLE  BACK", 205, 235, 210);
        } else {
            big_text_c(64, 1, "CARD 1", 190, 200, 235);
            if (!mc_file) big_text_c(82, 1, "NO DATA EXISTS IN THE MEMORY CARD", 190, 200, 235);
            else big_text_c(82, 1, "DATA EXISTS ON MEMORY CARD", 190, 200, 235);
            {
                int ac = mc_action_count();
                for (int i = 0; i < ac; i++) {
                    int kind = mc_action_kind(i), on = i == mc_sel, y = 106 + i * 24;
                    const char *l = kind == 0 ? "SAVE" : kind == 1 ? "LOAD" : kind == 2 ? "OVER WRITE" : "FORMAT";
                    int r = 110, g = 156, bb = 250;
                    if (kind == 0) { r = 150; g = 220; bb = 120; } else if (kind == 1) { r = 255; g = 222; bb = 80; } else if (kind == 3) { r = 250; g = 110; bb = 100; }
                    int x = (SW - big_w(l, 2)) / 2;
                    big_text(x, y, 2, l, on ? r : 96, on ? g : 96, on ? bb : 104);
                    if (on) { diamond(x - 16, y + 8, r, g, bb); diamond(x + big_w(l, 2) + 16, y + 8, r, g, bb); }
                }
            }
            big_text_c(196, 1, "UP/DOWN PICK   X  OK     TRIANGLE  BACK", 205, 235, 210);
        }
        if (mc_msg_t > 0) big_text_c(170, 1, mc_msg, 255, 226, 90);
        break;
    case ST_CUT: {
        char tb[40];
        sprintf(tb, "%s!", (cut_g >= 0 && cut_g < CS->ngad) ? gad[cut_g].name : "");
        big_text(12, 30, 2, tb, 255, 226, 90);
        sprintf(tb, "+%d", 500 * chain_tricks);
        big_text(SW - 12 - big_w(tb, 2), 30, 2, tb, 250, 248, 240);
        big_text_c(210, 1, "THE FALLING DOMINOES SET OFF THE TRICK!", 250, 248, 240);
        if (cut_t > 10 && (frame_no & 32)) big_text_c(224, 1, "X OR START  SKIP", 255, 226, 90);
        break;
    }
    case ST_HOWTO: {
        static const char *const L[5] = {
            "HOLD A FACE BUTTON TO LAY DOMINOES",
            "LEFT / RIGHT  STEER",
            "UP / DOWN  SPEED",
            "A FULL LAP: BUMP THE FIRST DOMINO",
            "FALLING DOMINOES SET THE TRICK SWITCHES" };
        static const char *const L2[5] = {
            "FIRE EVERY REQUIRED TRICK TO CLEAR",
            "FAST SCORES POINTS - SLOW LOSES THEM",
            "RECOVER TILES REFILL STAMINA",
            "RESET TILES CLEAR LINE AND TRICKS",
            "HINT TILES LINK ONE TRICK TO THE NEXT" };
        panel(20, 30, 280, 190);
        big_text_c(38, 2, howto_page ? "HOW TO PLAY" : "BUTTON ASSIGN", 255, 222, 80);
        if (!howto_page) {
            char lb[40];
            sprintf(lb, "LAY DOMINOES: %s", LAYNAME[(lay_mode >= 0 && lay_mode <= 4) ? lay_mode : 0]);
            big_text_c(62, 1, lb, 255, 226, 90);
            arrow_l(60, 68, 255, 222, 64); arrow_r(260, 68, 255, 222, 64);
            big_text_c(84, 1, "LEFT/RIGHT CHANGES THE LAY BUTTON", 190, 200, 225);
            for (int i = 0; i < 5; i++) big_text_c(108 + i * 13, 1, L[i], 232, 232, 226);
            big_text_c(176, 1, "PAGE 1 OF 2", 150, 160, 190);
            if (frame_no & 32) big_text_c(192, 1, "X  HOW TO PLAY    START  BACK", 255, 222, 80);
        } else {
            for (int i = 0; i < 5; i++) big_text_c(68 + i * 14, 1, L2[i], 232, 232, 226);
            big_text_c(148, 1, "PAGE 2 OF 2", 150, 160, 190);
            if (frame_no & 32) big_text_c(170, 1, "X  BUTTON ASSIGN    START  BACK", 255, 222, 80);
        }
        break;
    }
    case ST_SELECT:
        big_text_c(8, 2, "SELECT CHARACTER", 255, 200, 62);
        arrow_l(76, 120, 255, 222, 64); arrow_r(244, 120, 255, 222, 64);
        big_text_c(188, 2, CNAME[character], 22, 44, 116);
        big_text_c(208, 1, CTAG[character], 244, 248, 235);
        big_text_c(224, 1, "LEFT/RIGHT PICK   X OR START OK", 205, 235, 210);
        break;
    case ST_NUMBER:
        big_text_c(8, 2, "SELECT NUMBER", 96, 180, 250);
        /* the pips are painted over the body of the real model: first a white patch that hides the pips the
         * texture already has on his back, then the divider and the chosen number's pips */
        rect(139, 113, 42, 46, 242, 242, 236);
        draw_pips(160, 123, dot_top); draw_pips(160, 150, dot_bot);
        rect(160 - 17, 136, 34, 2, 34, 30, 36);
        arrow_l(62, 123, dot_sel == 0 ? 255 : 110, dot_sel == 0 ? 222 : 120, dot_sel == 0 ? 64 : 100);
        arrow_r(258, 123, dot_sel == 0 ? 255 : 110, dot_sel == 0 ? 222 : 120, dot_sel == 0 ? 64 : 100);
        arrow_l(62, 150, dot_sel == 1 ? 255 : 110, dot_sel == 1 ? 222 : 120, dot_sel == 1 ? 64 : 100);
        arrow_r(258, 150, dot_sel == 1 ? 255 : 110, dot_sel == 1 ? 222 : 120, dot_sel == 1 ? 64 : 100);
        big_text_c(207, 1, "UP/DOWN PICK HALF   LEFT/RIGHT PICK DOTS", 244, 248, 235);
        big_text_c(222, 1, "X OR START OK    TRIANGLE BACK", 205, 235, 210);
        break;
    case ST_SPEED:
        big_text_c(8, 2, "SELECT SPEED", 250, 110, 96);
        big_text(66, 188, 2, "SLOW", speed_sel == 0 ? 255 : 120, speed_sel == 0 ? 222 : 126, speed_sel == 0 ? 64 : 150);
        big_text(214, 188, 2, "FAST", speed_sel == 1 ? 255 : 120, speed_sel == 1 ? 222 : 126, speed_sel == 1 ? 64 : 150);
        if (speed_sel == 0) diamond(52, 196, 255, 222, 64); else diamond(200, 196, 255, 222, 64);
        big_text_c(208, 1, "LEFT/RIGHT PICK   X OR START OK", 244, 248, 235);
        big_text_c(223, 1, "TRIANGLE BACK", 205, 235, 210);
        break;
    case ST_CARD: {
        const stage_t *st = CS;
        panel(16, 36, 288, 172);
        big_text_c(46, 2, st->name, 255, 216, 80);
        sprintf(b, "STAGE %d - %s", stage + 1, st->sub);
        big_text_c(72, 1, b, 236, 236, 226);
        big_text_c(86, 1, st->blurb1, 186, 196, 225);
        big_text_c(98, 1, st->blurb2, 186, 196, 225);
        sprintf(b, "CHARACTER  %s", CNAME[character]); big_text(40, 122, 1, b, 240, 240, 232);
        sprintf(b, "NUMBER  %d AND %d", dot_top, dot_bot); big_text(40, 136, 1, b, 240, 240, 232);
        sprintf(b, "SPEED  %s", speed_sel ? "FAST" : "SLOW"); big_text(40, 150, 1, b, 240, 240, 232);
        if (frame_no & 32) big_text_c(176, 2, "PRESS START", 250, 248, 240);
        break;
    }
    case ST_PAUSE: {
        static const char *const PT[PAUSE_ROWS] = {"RESUME", "RESTART", "RETIRE"};
        panel(50, 78, 220, 98);
        big_text_c(86, 2, "PAUSED", 255, 222, 80);
        for (int i = 0; i < PAUSE_ROWS; i++) {
            int y = 112 + i * 14, on = i == pause_i;
            int x = (SW - big_w(PT[i], 1)) / 2;
            big_text(x, y, 1, PT[i], on ? 255 : 150, on ? 226 : 160, on ? 90 : 190);
            if (on) { diamond(x - 12, y + 4, 255, 222, 80); diamond(x + big_w(PT[i], 1) + 12, y + 4, 255, 222, 80); }
        }
        big_text_c(160, 1, "UP/DOWN PICK   X  OK   START  RESUME", 240, 240, 235);
        break;
    }
    case ST_COUNT: {
        int n = 3 - timer / 60; if (n < 1) n = 1;
        sprintf(b, "%d", n);
        big_text_c(86, 5, b, 255, 226, 90);
        break;
    }
    case ST_RESULT:
        panel(12, 20, 296, 200);
        big_text_c(30, 2, creator_play ? "YOUR LEVEL CLEAR!" : (stage + 1 < NSTAGE ? "STAGE CLEAR!" : "ALL STAGES CLEAR!"), 255, 216, 80);
        if (creator_play) big_text_c(54, 1, "MADE IN THE LEVEL CREATOR", 240, 240, 232);
        else { sprintf(b, "PLACE  %s", CORD[placing(score) - 1]); big_text_c(54, 1, b, 240, 240, 232); }
        sprintf(b, "TRICKS  %d/%d", req_done, CS->need); big_text_c(65, 1, b, 240, 240, 232);
        { int behind = 0; for (int i = 0; i < ndom; i++) if (dom[i].state == 0) behind++;     /* laid but not knocked over */
          sprintf(b, "DOMINOES LEFT BEHIND  %d", behind); }
        big_text_c(76, 1, b, 240, 240, 232);
        sprintf(b, "NUMBERS LEFT  %d", supply); big_text_c(87, 1, b, 240, 240, 232);
        if (clear_rank >= 0) {
            sprintf(b, "YOU ARE THE BEST %s THE %s", clear_rank >= 5 ? "ON" : "IN", RANKWORD[clear_rank]);
            big_text_c(101, 1, b, 255, 226, 90);
        }
        if (clear_rank >= 0 && clear_rank > clear_rank_was) {
            sprintf(b, "RANK IN THE %s", RANKWORD[clear_rank]);
            big_text_c(113, 1, b, 140, 240, 160);
        }
        sprintf(b, "FINAL  %d", score); big_text_c(128, 2, b, 255, 226, 90);
        if (creator_play) big_text_c(158, 1, "BACK TO THE LEVEL CREATOR", 255, 226, 90);
        else if (stage + 1 < NSTAGE) { sprintf(b, "NEXT  STAGE %d", stage + 2); big_text_c(150, 2, b, 236, 236, 226); }
        else { sprintf(b, "TOTAL  %d", total + score); big_text_c(146, 2, b, 236, 236, 226);
               big_text_c(166, 1, "THE OVAL OFFICE AWAITS", 255, 226, 90); }
        if ((frame_no & 32) && timer > 60) big_text_c(184, 2, "PRESS START", 250, 248, 240);
        break;
    case ST_END:
        big_text_c(8, 2, "THE WHITE HOUSE", 255, 216, 80);
        big_text_c(30, 1, "MR. DOMINO IS PRESIDENT", 34, 48, 92);
        big_text_c(176, 2, "PRESIDENT DOMINO", 255, 226, 90);
        big_text_c(198, 1, "BACK FROM THE BONEYARD", 255, 226, 90);
        if (frame_no & 32) big_text_c(216, 1, "PRESS START  THANK YOU FOR PLAYING", 250, 248, 240);
        break;
    case ST_CREATE:
        big_text_c(8, 2, "LEVEL CREATOR", 255, 216, 80);
        big_text_c(34, 1, "MAKE YOUR OWN LEVEL", 236, 236, 226);
        big_text_c(64, 2, STAGES[cr_home].name, 120, 230, 180);
        sprintf(b, "TRACK %d OF %d   OBJECTS %d", cr_home + 1, CREATOR_TRACKS, STAGES[cr_home].ngad);
        big_text_c(92, 1, b, 240, 240, 232);
        arrow_l(24, 72, 255, 222, 64); arrow_r(292, 72, 255, 222, 64);
        big_text_c(120, 1, "FOUR PRE-MADE TRACKS. EACH CARRIES ITS", 190, 200, 225);
        big_text_c(132, 1, "LEVEL'S OBJECTS THAT ANIMATE WHEN HIT.", 190, 200, 225);
        if (frame_no & 32) big_text_c(160, 2, "X  EDIT THIS TRACK", 255, 222, 80);
        big_text_c(196, 1, "LEFT/RIGHT PICK TRACK", 250, 248, 240);
        big_text_c(212, 1, "TRIANGLE  BACK", 170, 180, 205);
        break;
    case ST_CEDIT: {
        const stage_t *st = &STAGES[cr_track];
        cr_draw_map();
        big_text(20, 6, 1, "LEVEL CREATOR", 255, 216, 80);
        sprintf(b, "TRACK %d OF %d", cr_track + 1, CREATOR_TRACKS); big_text(SW - 20 - big_w(b, 1), 6, 1, b, 236, 236, 226);
        big_text_c(18, 1, st->name, 236, 236, 226);
        sprintf(b, "OBJ %d OF %d  %s", cr_obj + 1, st->ngad, st->gad[cr_obj].name);
        big_text(20, 158, 1, b, 255, 226, 90);
        sprintf(b, "SPOT %d OF %d  LANE %s", cr_cur, st->len, cr_lane == 0 ? "LEFT" : cr_lane == 2 ? "RIGHT" : "CENTRE");
        big_text(20, 170, 1, b, 236, 236, 226);
        big_text(20, 182, 1, "X  PLACE OR REMOVE    SQUARE  LANE", 232, 232, 226);
        big_text(20, 194, 1, "UP/DOWN  MOVE    LEFT/RIGHT  OBJECT", 232, 232, 226);
        sprintf(b, "OBSTACLES %d OF %d", cr_n, CREATOR_MAX);
        big_text(20, 206, 1, b, cr_n ? 140 : 220, cr_n ? 240 : 180, cr_n ? 160 : 140);
        if (cr_msg_t > 0) big_text(SW - 20 - big_w(cr_msg, 1), 206, 1, cr_msg, 255, 226, 90);
        else if (frame_no & 32) big_text(SW - 20 - big_w("START  PLAY", 1), 206, 1, "START  PLAY", 255, 222, 80);
        big_text_c(224, 1, "TRIANGLE  BACK", 150, 160, 190);
        break;
    }
    case ST_FAIL:
        panel(20, 84, 280, 92);
        big_text_c(92, 2, "GAME OVER", 255, 110, 96);
        big_text_c(120, 1, fail_reason == 1 ? "OUT OF STAMINA! HE BECAME A DOMINO" : "OUT OF DOMINOES!", 240, 240, 235);
        if (timer > 60 && (frame_no & 32)) big_text_c(144, 2, "PRESS START", 250, 248, 240);
        sprintf(b, "RESTART X%d   START RETRY   SELECT TITLE", continues); big_text_c(166, 1, b, 170, 180, 205);
        break;
    }
    if (msg_t > 0 && playing && state != ST_PAUSE) {
        int sc = (int)strlen(msg) > 24 ? 1 : 2;
        big_text_c(42, sc, msg, 255, 226, 90);
    }
    if (state == ST_RUN && !ndom && (frame_no & 16)) big_text_c(206, 1, "HOLD ANY FACE BUTTON TO LAY", 250, 248, 240);
}

/* ---------------------------------------------------------------- one frame */
static void game_frame(void) {
    frame_no++; read_pad(); timer++; if (msg_t > 0) msg_t--; if (mc_msg_t > 0) mc_msg_t--; if (cr_msg_t > 0) cr_msg_t--; se_tick();
    int confirm = PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_START);
    switch (state) {
    case ST_TITLE:
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE)) {
            if (!intro_done) { intro_done = 1; state = ST_INTRO; timer = 0; }     /* the opening cinematic, once a boot */
            else { state = ST_MENU; menu_i = 0; timer = 0; }
            se_play(SE_OK);
        }
        break;
    case ST_INTRO:
        if (timer > 8 && (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE))) {
            state = intro_ret ? ST_OPTIONS : ST_MENU; if (!intro_ret) menu_i = 0; intro_ret = 0; timer = 0;
        } else if (timer >= INTRO_LEN) {
            state = intro_ret ? ST_OPTIONS : ST_MENU; if (!intro_ret) menu_i = 0; intro_ret = 0; timer = 0;
        }
        break;
    case ST_MENU:
        if (PRESSED(PAD_UP)) { menu_next(-1); se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { menu_next(1); se_play(SE_MOVE); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_TITLE; timer = 0; se_play(SE_BACK); }
        else if (confirm) {
            se_play(SE_OK);
            int kind = menu_kind(menu_i);
            if (kind == 0) { total = 0; continues = CONTINUES_NEW; campaign_done = 0; load_stage(0); reset_level(); load_character_anim(character); state = ST_SELECT; timer = 0; }
            else if (kind == 1) {                    /* CONTINUE: the card save opens on its stage card */
                save_data_t sv; uint8_t blk[SAVE_BLOCK_SIZE]; int r = mc_load_data(blk);
                if (r == 0 && save_unpack(&sv, blk)) { save_apply(&sv); state = ST_CARD; timer = 0; }
                else { mc_sel = 0; mc_confirm = 0; mc_refresh(); state = ST_MEMCARD; timer = 0; }
            }
            else if (kind == 2) { total = 0; load_stage(0); reset_level(); load_character_anim(character); state = ST_SELECT; timer = 0; }
            else if (kind == 4) { state = ST_CREATE; timer = 0; }
            else { state = ST_OPTIONS; opt_i = 0; timer = 0; }
        }
        break;
    case ST_OPTIONS:
        if (PRESSED(PAD_UP)) { opt_i = (opt_i + 4) % 5; se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { opt_i = (opt_i + 1) % 5; se_play(SE_MOVE); }
        if (PRESSED(PAD_START) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_MENU; menu_i = 0; timer = 0; se_play(SE_BACK); }
        else if (PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE)) {
            se_play(SE_OK);
            if (opt_i == 0) { rank_top = 0; rank_stage = 0; state = ST_RANKING; timer = 0; }
            else if (opt_i == 1) { sound_i = 0; state = ST_SOUND; timer = 0; }
            else if (opt_i == 2) { state = ST_HOWTO; howto_page = 0; timer = 0; }
            else if (opt_i == 3) { mc_sel = 0; mc_confirm = 0; mc_refresh(); state = ST_MEMCARD; timer = 0; }
            else { intro_ret = 1; state = ST_INTRO; timer = 0; }      /* OPENING: replay the opening cinema */
        }
        break;
    case ST_RANKING:
        if (PRESSED(PAD_UP)) { rank_top = rank_top > 0 ? rank_top - 1 : 8; se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { rank_top = rank_top < 8 ? rank_top + 1 : 0; se_play(SE_MOVE); }
        if (PRESSED(PAD_LEFT)) { rank_stage = (rank_stage + NSTAGE - 1) % NSTAGE; rank_top = 0; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { rank_stage = (rank_stage + 1) % NSTAGE; rank_top = 0; se_play(SE_MOVE); }
        if (timer > 8 && (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_SELECT))) { state = ST_OPTIONS; timer = 0; se_play(SE_BACK); }
        break;
    case ST_SOUND: {
        static int *lv[3] = {&sound_bgm, &sound_se, &sound_voice};
        if (PRESSED(PAD_UP)) { sound_i = (sound_i + 2) % 3; se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { sound_i = (sound_i + 1) % 3; se_play(SE_MOVE); }
        if (PRESSED(PAD_LEFT) && *lv[sound_i] > 0) { (*lv[sound_i])--; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT) && *lv[sound_i] < 10) { (*lv[sound_i])++; se_play(SE_LAY); }   /* a short tick to hear the level */
        if (PRESSED(PAD_START) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_OPTIONS; timer = 0; se_play(SE_BACK); }
        break;
    }
    case ST_MEMCARD:
        if (mc_confirm) {
            if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT)) { mc_confirm = mc_confirm == 1 ? 2 : 1; se_play(SE_MOVE); }
            if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { mc_confirm = 0; timer = 0; se_play(SE_BACK); }
            else if (PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_START)) {
                if (mc_confirm == 1) mc_do(mc_action_kind(mc_sel));      /* YES: format the card */
                mc_confirm = 0; timer = 0; se_play(SE_OK);
            }
        } else if (timer > 8 && (PRESSED(PAD_START) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT))) {
            state = ST_OPTIONS; timer = 0; se_play(SE_BACK);
        } else if (PRESSED(PAD_UP) && mc_sel > 0) { mc_sel--; se_play(SE_MOVE); }
        else if (PRESSED(PAD_DOWN) && mc_sel + 1 < mc_action_count()) { mc_sel++; se_play(SE_MOVE); }
        else if ((PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE)) && mc_action_count() > 0) {
            int kind = mc_action_kind(mc_sel);
            if (kind == 3) { mc_confirm = 1; timer = 0; se_play(SE_OK); }
            else { mc_do(kind); se_play(SE_OK); }
        }
        break;
    case ST_HOWTO:
        if (!howto_page && PRESSED(PAD_LEFT)) { lay_mode = (lay_mode + 4) % 5; se_play(SE_MOVE); }
        else if (!howto_page && PRESSED(PAD_RIGHT)) { lay_mode = (lay_mode + 1) % 5; se_play(SE_MOVE); }
        else if (timer > 8 && (PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE))) { howto_page ^= 1; timer = 0; se_play(SE_MOVE); }
        else if (timer > 8 && (PRESSED(PAD_START) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT))) { state = ST_OPTIONS; timer = 0; se_play(SE_BACK); }
        break;
    case ST_SELECT:
        if (PRESSED(PAD_LEFT)) { char_next(-1); se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { char_next(1); se_play(SE_MOVE); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_MENU; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_OK); dot_top = CDEF[character][0]; dot_bot = CDEF[character][1]; dot_sel = 0; state = ST_NUMBER; timer = 0; }
        break;
    case ST_NUMBER:
        if (PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { dot_sel ^= 1; se_play(SE_MOVE); }
        if (PRESSED(PAD_LEFT)) { int *d = dot_sel ? &dot_bot : &dot_top; *d = (*d + 9) % 10; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { int *d = dot_sel ? &dot_bot : &dot_top; *d = (*d + 1) % 10; se_play(SE_MOVE); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_SELECT; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_OK); state = ST_SPEED; timer = 0; }
        break;
    case ST_SPEED:
        if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT) || PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { speed_sel ^= 1; se_play(SE_MOVE); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_NUMBER; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_OK); reset_level(); state = ST_CARD; timer = 0; }
        break;
    case ST_CARD:
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_SPEED; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_OK); reset_level(); state = ST_COUNT; timer = 0; }
        break;
    case ST_COUNT:
        if (timer == 1 || timer == 61 || timer == 121) se_play(SE_COUNT);
        if (timer >= 180) { state = ST_RUN; timer = 0; se_play(SE_GO); }
        break;
    case ST_RUN:
        if (PRESSED(PAD_START)) { paused_from = state; state = ST_PAUSE; timer = 0; se_play(SE_OK); break; }
        update_run();
        break;
    case ST_CHAIN:
        if (PRESSED(PAD_START)) { paused_from = state; state = ST_PAUSE; timer = 0; pause_i = 0; se_play(SE_OK); break; }
        update_chain();
        for (int g = 0; g < CS->ngad; g++) if (gad[g].fired) gad[g].t++;
        break;
    case ST_CUT:                                          /* the little trick cutscene holds the chain while it plays */
        cut_t++;
        for (int g = 0; g < CS->ngad; g++) if (gad[g].fired) gad[g].t++;
        if (cut_t >= CUT_LEN || (cut_t > 10 && (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE)))) { state = ST_CHAIN; timer = 0; }
        break;
    case ST_PAUSE:
        if (PRESSED(PAD_UP)) { pause_i = (pause_i + PAUSE_ROWS - 1) % PAUSE_ROWS; se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { pause_i = (pause_i + 1) % PAUSE_ROWS; se_play(SE_MOVE); }
        if (PRESSED(PAD_START)) { state = paused_from; timer = 0; pause_i = 0; se_play(SE_OK); }
        else if (PRESSED(PAD_SELECT)) { reset_level(); state = ST_TITLE; timer = 0; se_play(SE_BACK); }
        else if (PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE)) {
            se_play(SE_OK);
            if (pause_i == 0) { state = paused_from; timer = 0; }
            else if (pause_i == 1) { reset_level(); state = ST_CARD; timer = 0; }     /* RESTART this stage */
            else if (creator_play) { creator_play = 0; CS = &STAGES[cr_track]; state = ST_CEDIT; timer = 0; }   /* back to the editor */
            else { reset_level(); state = ST_TITLE; timer = 0; }                     /* RETIRE */
            pause_i = 0;
        }
        break;
    case ST_RESULT:
        grand = total + score;                 /* last game's running total, for the ranking screen */
        if (timer > 60 && PRESSED(PAD_START)) {
            se_play(SE_OK);
            if (creator_play) { creator_play = 0; CS = &STAGES[cr_track]; state = ST_CEDIT; timer = 0; break; }
            total += score;
            if (stage + 1 < NSTAGE) { load_stage(stage + 1); reset_level(); state = ST_CARD; timer = 0; }   /* on to the next stage */
            else { grand = total; total = 0; state = ST_END; timer = 0; }                                   /* the White House is done: the ending */
        }
        break;
    case ST_CREATE:
        if (PRESSED(PAD_LEFT)) { cr_home = (cr_home + CREATOR_TRACKS - 1) % CREATOR_TRACKS; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { cr_home = (cr_home + 1) % CREATOR_TRACKS; se_play(SE_MOVE); }
        if (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT)) { state = ST_MENU; menu_i = 0; timer = 0; se_play(SE_BACK); }
        else if (PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_START)) {
            if (cr_home != cr_track) cr_n = 0;    /* a different track: start a fresh level */
            cr_track = cr_home; cr_cur = 0; cr_obj = 0; cr_lane = 1; cr_msg_t = 0;
            state = ST_CEDIT; timer = 0; se_play(SE_OK);
        }
        break;
    case ST_CEDIT: {
        const stage_t *st = &STAGES[cr_track];
        int L = st->len, ng = st->ngad;
        if (HELD(PAD_UP)) cr_cur = (cr_cur + CREATOR_STEP / 2) % L;
        if (HELD(PAD_DOWN)) cr_cur = (cr_cur - CREATOR_STEP / 2 + L) % L;
        if (PRESSED(PAD_LEFT)) { cr_obj = (cr_obj + ng - 1) % ng; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { cr_obj = (cr_obj + 1) % ng; se_play(SE_MOVE); }
        if (PRESSED(PAD_SQUARE)) { cr_lane = (cr_lane + 1) % 3; se_play(SE_MOVE); }
        if (PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE)) {
            int hit = -1, lat = cr_lane_lat(cr_track, cr_cur, cr_lane);
            for (int i = 0; i < cr_n; i++) if (cr_sdist(st, cr_obs[i].s, cr_cur) <= CREATOR_STEP / 2) hit = i;
            if (hit >= 0) {
                for (int i = hit; i + 1 < cr_n; i++) cr_obs[i] = cr_obs[i + 1];
                cr_n--; cr_set_msg("REMOVED ONE OBSTACLE"); se_play(SE_BACK);
            } else if (cr_n >= CREATOR_MAX) { cr_set_msg("FULL: 8 OBSTACLES"); se_play(SE_FAIL); }
            else {
                cr_obs[cr_n].s = cr_cur; cr_obs[cr_n].lat = lat;
                cr_obs[cr_n].prop = st->gad[cr_obj].prop; cr_obs[cr_n].name = st->gad[cr_obj].name;
                cr_n++; cr_set_msg("PLACED ONE OBSTACLE"); se_play(SE_ARM);
            }
        }
        if (PRESSED(PAD_START)) {
            if (cr_n <= 0) { cr_set_msg("PLACE ONE OBSTACLE FIRST"); se_play(SE_FAIL); }
            else creator_start();
        } else if (timer > 6 && (PRESSED(PAD_TRIANGLE) || PRESSED(PAD_SELECT))) { state = ST_CREATE; timer = 0; se_play(SE_BACK); }
        break;
    }
    case ST_END:
        if (timer > 20 && (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE))) {
            reset_level(); state = ST_TITLE; timer = 0; se_play(SE_BACK);
        }
        break;
    case ST_FAIL:
        if (timer > 60 && PRESSED(PAD_START)) {
            if (creator_play) { reset_level(); state = ST_CARD; timer = 0; se_play(SE_OK); }                 /* creator level: retry free */
            else if (continues > 0) { continues--; reset_level(); state = ST_CARD; timer = 0; se_play(SE_OK); }   /* another try: one continue spent */
            else { reset_level(); state = ST_TITLE; timer = 0; se_play(SE_BACK); }                           /* no continues left: back to the title */
        } else if (timer > 60 && PRESSED(PAD_SELECT)) {
            if (creator_play) { creator_play = 0; CS = &STAGES[cr_track]; state = ST_CEDIT; timer = 0; }
            else { reset_level(); state = ST_TITLE; timer = 0; }
            se_play(SE_BACK);
        }
        break;
    }
    if (state == ST_TITLE || state == ST_MENU || state == ST_OPTIONS || state == ST_RANKING || state == ST_HOWTO
        || state == ST_SELECT || state == ST_NUMBER || state == ST_SPEED || state == ST_CARD
        || state == ST_INTRO || state == ST_SOUND || state == ST_MEMCARD || state == ST_END
        || state == ST_CREATE || state == ST_CEDIT) {
        setRGB0(&db[dba].draw, 170, 146, 108);
        if (state == ST_INTRO) intro_render();
        else if (state == ST_END) { end_render(); hud(); }
        else {
            mat_bg(state == ST_TITLE || state == ST_MENU ? 0 : 1);
            if (state == ST_SELECT || state == ST_NUMBER || state == ST_SPEED) draw_select_scene(state != ST_SELECT);
            hud();
        }
        ui_flush();
        flip();
        return;
    }
    {
        int fs = PS;
        if ((state == ST_CHAIN || state == ST_RESULT) && chain_i >= 0 && chain_i < ndom) fs = dom[chain_i].us;
        if (state == ST_CUT) {
            /* the little trick cutscene: the camera closes in on the switch and its gadget while it reacts */
            int g = (cut_g < 0 || cut_g >= CS->ngad) ? 0 : cut_g;
            int glat = gad[g].lat + (gad[g].lat > 0 ? CS->gside : -CS->gside);
            int cs = gad[g].s + 40 - 480 + cut_t * 2, cl = glat + (cut_t - CUT_LEN / 2) / 8;
            int cx, cz, ca; track_pos(cs, cl, &cx, &cz, &ca);
            set_camera(cx, ground_y(gad[g].s, gad[g].lat) + 500, cz, ca);
        } else {
            int cx, cz, ca; track_pos(fs - 860, plat * 6 / 10, &cx, &cz, &ca);
            set_camera(cx, ground_y(fs - 860, 0) + 600, cz, ca);
        }
    }
    draw_world();
    hud();
    ui_flush();
    flip();
}

static void game_init(void) {
    ResetGraph(0);
    CdInit();                                              /* stage assets are read from the disc at stage load */
    notareal_psx_splash((const uint32_t *)splash_bin);     /* the studio rule: every game opens on the NOTAREAL logo */
    init_display();
    InitGeom();
    gte_SetGeomOffset(SW / 2, SH / 2);
    gte_SetGeomScreen(300);
    InitPAD(pad_buff[0], 34, pad_buff[1], 34); StartPAD(); ChangeClearPAD(0);
    load_vram();                                   /* character and domino palettes, shared by every stage */
    se_init();                                     /* the original's sound-effect bank goes into SPU RAM */
    load_model(chars_bin, charO, &nchar);
    load_character_anim(0);
    load_stage(0);                                 /* the Quick Mart first */
    character = 0; speed_sel = 0; best = 0; grand = 0; total = 0; menu_i = 0; opt_i = 0; dot_sel = 0;
    continues = 0; intro_done = 0; intro_ret = 0; rank_top = 0; rank_stage = 0; sound_i = 0; sound_bgm = 8; sound_se = 8; sound_voice = 8; cut_g = 0; cut_t = 0; howto_page = 0;
    have_save = 0; lay_mode = 0; pause_i = 0; campaign_done = 0; clear_rank = -1; clear_rank_was = -1;
    cr_open = 0; cr_home = 0; cr_track = 0; cr_cur = 0; cr_obj = 0; cr_lane = 1; cr_n = 0; creator_play = 0; cr_msg_t = 0; cr_msg[0] = 0;
    unlocked[0] = 1; unlocked[1] = 1; unlocked[2] = unlocked[3] = unlocked[4] = 0;
    for (int i = 0; i < NSTAGE; i++) { stage_best[i] = 0; best_rank[i] = -1; }
    mc_sel = 0; mc_confirm = 0; mc_msg_t = 0;
    reset_level(); state = ST_TITLE; timer = 0;
}

int main(int argc, const char **argv) {
    (void)argc; (void)argv;
    game_init();
    while (1) game_frame();
    return 0;
}
