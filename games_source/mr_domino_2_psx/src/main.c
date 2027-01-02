/* NO ONE CAN STOP MR. DOMINO 2 - (owner's personal project, NOTAREAL Game Studio).
 * PlayStation (PSn00bSDK).  Uses the original game's models/animation/textures ripped from the
 * owner's own disc by tools/export_assets.py (never committed).  World: 1 unit ~ 1 original unit,
 * Y up, 4096 = 1.0 / 360 deg.  Every stage has its own floor slab with kerbs, scenery, trick gadgets,
 * textures and palette (tools/gen_stage_art.py makes them; stage 1 is the QUICK MART).  The five real
 * characters with their own meshes and animations plus AIDOM, the chrome domino made by AI (tools/make_aidom.py;
 * unlocked together with the hidden stage 8 BATTLEFIELD when Pierre and D-M-?0 are unlocked), real dominoes, and
 * an original-style front end: NOTAREAL splash,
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
#include <psxetc.h>
#include <hwregs_c.h>
#include <stdarg.h>
#include <inline_c.h>
#include "sintab.h"
#include "tracks.h"
#include "se.h"
#include "save.h"
#include "movie.h"
#include "notareal_psx.h"

#define SW 320
#define SH 240
#define OT_LEN 1024
#define NCHAR 6
#define PKT_LEN (120 * 1024)
#define BARRIER() __asm__ volatile("" ::: "memory")
static inline int SIN(int a) { return SINTAB[a & 4095]; }
static inline int COS(int a) { return SINTAB[(a + 1024) & 4095]; }
/* heading (same 0..4095 scale as the track yaw: +X = 0, +Z = 1024) of the vector (dx, dz) */
static int ang_to(int dx, int dz) {
    int ax = dx < 0 ? -dx : dx, ay = dz < 0 ? -dz : dz, t;
    if (ax == 0 && ay == 0) return 0;
    if (ax >= ay) t = (ay * 512) / ax; else t = 1024 - (ax * 512) / ay;   /* 512 = 45 degrees: diagonals are 512 steps */
    if (dx < 0) t = 2048 - t;
    if (dz < 0) t = -t;
    return t & 4095;
}

extern const uint8_t chars_bin[], heights_bin[];
extern const uint8_t anim_1_bin[], anim_2_bin[], anim_3_bin[], anim_4_bin[], anim_5_bin[], anim_6_bin[];
extern const uint8_t splash_bin[];
extern const uint8_t titlebg_bin[];   /* our own 320x240 title picture (tools/make_title.py), shown like the splash */
extern const uint8_t titlespr_bin[], noticespr_bin[];   /* crisp 2D Mr. Domino sprites (tools/make_hero_sprite.py) */
extern const uint8_t char_tex_bin[];
extern const uint8_t aidom_bin[], aidom_tex_bin[];   /* AIDOM's mesh and his own 256x224 4bpp sheet (tools/make_aidom.py) */
extern const uint8_t tiles_bin[];      /* the original floor-tile CLUTs (STAGE01 palette row 25, tiles.bin) */
extern const uint8_t font_bin[];       /* B1: the screen font atlas (tools/make_font.py), one 256x256 4bpp page */
extern const uint8_t se_bank_bin[];

/* Stage assets (floor tiles, props, texture pages, palettes) are files on the disc, not in the EXE: with three
 * stages the EXE would pass the console's 2 MB of RAM.  Each kind has one buffer that every stage reuses. */
/* One pool for the stage files (stage 4's C05.TMD is 283 KB, stage 6's C06.TMD 232 KB) and, while a
 * pre-rendered movie plays, for the movie player's frame buffers (movie.c): no stage is loaded then. */
static uint8_t stagebuf[288 * 1024 + 200 * 1024 + 64 * 1024];
#define floorbuf (stagebuf)
#define propsbuf (stagebuf + 288 * 1024)
#define texbuf   (stagebuf + (288 + 200) * 1024)
static void bgm_hold(void), bgm_resume(void);   /* music: stop the SPU stream around a disc data read (defined below) */
static int cd_load(const char *name, void *dst) {
    char p[24]; int i = 0;
    p[i++] = '\\';
    for (int k = 0; name[k] && i < 20; k++) p[i++] = name[k];
    p[i] = 0;
    CdlFILE f; int r = 0;
    bgm_hold();                                    /* the drive can not stream XA audio and read data at once */
    if (CdSearchFile(&f, p)) {
        CdControl(CdlSetloc, &f.pos, 0);
        if (CdRead((f.size + 2047) >> 11, (uint32_t *)dst, CdlModeSpeed)) r = CdReadSync(0, 0) == 0;
    }
    bgm_resume();                                  /* the next frame's bgm_tick() starts the track for the new state */
    return r;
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
static const uint8_t *clipf[16]; static int clipn[16], nclip, clipnv[16], anim_cur = -1;
static void load_anim(const uint8_t *d) {
    nclip = *(const uint16_t *)d; d += 2;
    for (int i = 0; i < nclip && i < 16; i++) {
        clipn[i] = ((const uint16_t *)d)[0]; clipnv[i] = ((const uint16_t *)d)[1]; d += 4;
        clipf[i] = d; d += clipn[i] * clipnv[i] * 6;
    }
}
/* each of the original's five characters has its own mesh and its own animation file (CHARA/DOMINO0n.DMN) */
static void load_character_anim(int c) {
    static const uint8_t *const ANIM[NCHAR] = {anim_1_bin, anim_2_bin, anim_3_bin, anim_4_bin, anim_5_bin, anim_6_bin};
    anim_cur = c >= 0 && c < NCHAR ? c : 0;
    load_anim(ANIM[anim_cur]);
}

/* ---------------------------------------------------------------- display */
typedef struct { DISPENV disp; DRAWENV draw; uint32_t ot[OT_LEN]; uint8_t p[PKT_LEN]; } DB;
static DB db[2]; static int dba; static uint8_t *nextpri, *pktend;
static int title_bg_on;        /* 1 while the title picture is loaded in both framebuffers (no background clear) */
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
static int cam_s, cam_c, cam_ps, cam_pc;   /* cached camera yaw/pitch trig for the view cull */
static int chase_yaw = -1;                 /* smoothed chase camera yaw (4096 = 360); -1 = snap on next frame */
static const int PITCH_S = 1731, PITCH_C = 3712;
static void set_camera_p(int x, int y, int z, int yaw, int pitch) {
    camx = x; camy = y; camz = z; camyaw = yaw & 4095;
    if (pitch < 5) pitch = 5; if (pitch > 60) pitch = 60;
    int pa = pitch * 4096 / 360, ps = SIN(pa), pc = COS(pa);
    int s = SIN(yaw), c = COS(yaw);
    cam_s = s; cam_c = c; cam_ps = ps; cam_pc = pc;
    CM.m[0][0] = s;  CM.m[0][1] = 0;        CM.m[0][2] = -c;
    CM.m[1][0] = -(c * ps >> 12); CM.m[1][1] = -pc; CM.m[1][2] = -(s * ps >> 12);
    CM.m[2][0] = c * pc >> 12;    CM.m[2][1] = -ps; CM.m[2][2] = s * pc >> 12;
}
static void set_camera(int x, int y, int z, int yaw) { set_camera_p(x, y, z, yaw, 25); }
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
static int char_back_clean;   /* remap the heroes' baked back pip tiles to plain white (draw_back_pips draws the number); AIDOM keeps his own chrome back */
static void draw_obj(const OBJ *o, const SVECTOR *vtx, int zbias) {
    const PRIM *pr = o->p; const SVECTOR *v = vtx ? vtx : o->v;
    for (int i = 0; i < o->h->np; i++, pr++) {
        if (nextpri + 64 >= pktend) return;
        int z0, z1, z2, z3 = 0, za;
        /* the characters' baked back tiles (the 1, the 9 and their divider: u >= 128) are remapped to the plain
         * white texel at (160, 2) while char_back_clean is set, so the back is clean for draw_back_pips() */
        int uv[8];
        { int n = pr->quad ? 4 : 3; for (int k = 0; k < n * 2; k++) uv[k] = pr->uv[k];
          if (char_back_clean) for (int k = 0; k < n * 2; k += 2) if (uv[k] >= 128) { uv[k] = 160; uv[k + 1] = 2; } }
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
            if (mxx < 0 || mnx >= SW || mxy < 0 || mny >= SH || mxx - mnx > 1000 || mxy - mny > 880) continue;
            za = (z0 + z1 + z2 + z3) >> 2;
            if (pr->tex) { setPolyFT4(p); setUV4(p, uv[0], uv[1], uv[2], uv[3], uv[4], uv[5], uv[6], uv[7]);
                p->tpage = tsb_ov >= 0 ? tsb_ov : pr->tsb; p->clut = clut_ov >= 0 ? clut_ov : pr->clut; { if (rgb_ov >= 0) setRGB0(p, rgb_ov, rgb_ov, rgb_ov); else setRGB0(p, pr->rgb[0], pr->rgb[1], pr->rgb[2]); }
                int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
                addPrim(db[dba].ot + ot, p); nextpri += sizeof(POLY_FT4);
            } else { /* flat colour quad: two triangles (the GPU's flat quad primitive draws as a parallelogram on a
                 * screen-space quad, so a 4-point quad leaves a sawtooth gap; triangles never do) */
                short x0 = p->x0, y0 = p->y0, x1 = p->x1, y1 = p->y1, x2 = p->x2, y2 = p->y2, x3 = p->x3, y3 = p->y3;
                int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
                POLY_F3 *t1 = (POLY_F3 *)nextpri; setPolyF3(t1); setRGB0(t1, pr->rgb[0], pr->rgb[1], pr->rgb[2]);
                t1->x0 = x0; t1->y0 = y0; t1->x1 = x1; t1->y1 = y1; t1->x2 = x2; t1->y2 = y2;
                addPrim(db[dba].ot + ot, t1); nextpri += sizeof(POLY_F3);
                if (nextpri + 64 >= pktend) return;
                POLY_F3 *t2 = (POLY_F3 *)nextpri; setPolyF3(t2); setRGB0(t2, pr->rgb[0], pr->rgb[1], pr->rgb[2]);
                t2->x0 = x0; t2->y0 = y0; t2->x1 = x2; t2->y1 = y2; t2->x2 = x3; t2->y2 = y3;
                addPrim(db[dba].ot + ot, t2); nextpri += sizeof(POLY_F3); }
        } else {
            POLY_FT3 *p = (POLY_FT3 *)nextpri;
            gte_stsxy3(&p->x0, &p->x1, &p->x2);
            int mnx = p->x0, mxx = p->x0, mny = p->y0, mxy = p->y0;
            short xs[2] = {p->x1, p->x2}, ys[2] = {p->y1, p->y2};
            for (int k = 0; k < 2; k++) { if (xs[k] < mnx) mnx = xs[k]; if (xs[k] > mxx) mxx = xs[k]; if (ys[k] < mny) mny = ys[k]; if (ys[k] > mxy) mxy = ys[k]; }
            if (mxx < 0 || mnx >= SW || mxy < 0 || mny >= SH || mxx - mnx > 1000 || mxy - mny > 880) continue;
            za = (z0 + z1 + z2) / 3;
            if (pr->tex) { setPolyFT3(p); setUV3(p, uv[0], uv[1], uv[2], uv[3], uv[4], uv[5]);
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
#define TILES_CLUT_X 864          /* the original tile sprites' 5 gradient CLUTs (tiles.bin) live at (864,480): recover,
                                   * reset, accel, decel, hint */
#define TILES_CLUT(i) ((480 << 6) | ((TILES_CLUT_X / 16) + (i)))
#define TILES_TPAGE 14            /* tile sprites = right half of the character sheet page (STAGE13/B1305) */
#define AIDOM_CLUT_X 768          /* AIDOM's chrome CLUT at (768, 480): the free column right after the stage palette */
#define AIDOM_TPAGE 29            /* AIDOM's own sheet at (832, 256) = tpage 13 | (1 << 4): the free half under the heroes' sheet */
#define AIDOM_CLUT ((480 << 6) | (AIDOM_CLUT_X / 16))
#define FONT_CLUT_X 784           /* B1: the screen font's eight 16-colour CLUTs at (784..912, 482) */
#define FONT_CLUT_Y 482
static void load_vram(void) {
    static uint16_t ramp[16];
    for (int i = 0; i < 16; i++) { int g = i * 31 / 15; ramp[i] = (g << 10) | (g << 5) | g; if (i == 0) ramp[i] = 0x0421; }
    upload(ramp, CHAR_CLUT_X, 480, 16, 1);
    /* domino body = white with dark pips (the original swaps this palette in at run time) */
    static uint16_t dpal[16];
    for (int i = 0; i < 16; i++) { int g = (i == 9 || i >= 10) ? 30 : (i * 3); dpal[i] = (g << 10) | (g << 5) | g; } dpal[0] = 0x0421;
    upload(dpal, CHAR_CLUT_X, 481, 16, 1);
    /* pre-placed green domino CLUT (the original stands green dominoes on its boards): same layout as dpal,
     * body indices 9..15 bright green, the field 1..8 dark green, index 0 transparent.  Free spot (768, 481). */
    static uint16_t gpal[16];
    for (int i = 0; i < 16; i++) {
        int r5, g5, b5;
        if (i >= 9) { r5 = 8; g5 = 27; b5 = 10; }
        else { r5 = 2 + i / 3; g5 = 8 + i; b5 = 3 + i / 3; }
        gpal[i] = (uint16_t)((b5 << 10) | (g5 << 5) | r5);
    }
    gpal[0] = 0x0421;
    upload(gpal, 768, 481, 16, 1);
    /* the character sheet at its fixed VRAM spot (832,0), tpage 13 in every stage: the opening cinema draws the
     * heroes with it before any stage is read from the disc */
    upload(char_tex_bin, 832, 0, 128, 224);
    upload(tiles_bin, TILES_CLUT_X, 480, 80, 1);     /* the original tile sprites' palettes (5 x 16 colours) */
    /* AIDOM (tools/make_aidom.py): his 16-colour chrome CLUT at (768, 480) and his own sheet at (832, 256).  The
     * chrome ramp must match CHROME in tools/make_aidom.py. */
    {
        static const uint8_t chrome[16][3] = {
            {0, 0, 0}, {22, 26, 36}, {42, 50, 68}, {64, 76, 102}, {88, 104, 136}, {114, 134, 170}, {142, 164, 200},
            {172, 194, 228}, {204, 222, 248}, {250, 252, 255}, {10, 12, 18}, {90, 220, 255}, {30, 130, 210},
            {255, 196, 64}, {236, 244, 252}, {255, 255, 255} };
        static uint16_t ap[16];
        for (int i = 0; i < 16; i++)
            ap[i] = (uint16_t)(((chrome[i][2] >> 3) << 10) | ((chrome[i][1] >> 3) << 5) | (chrome[i][0] >> 3));   /* PSX 15-bit: 0bbbbbgggggrrrrr */
        upload(ap, AIDOM_CLUT_X, 480, 16, 1);
        upload(aidom_tex_bin, 832, 256, 64, 224);          /* 256 px wide 4bpp = 64 halfwords a row */
    }
    /* B1: the screen font atlas at VRAM (960, 0) (256x256 4bpp page, tpage 15: the free column right of the
     * character sheet; the framebuffers own x 0..319 and the stage pages x 320..959) and its eight 16-colour CLUTs
     * at (784, 482)..(912, 482): white, gold, red, green, blue, cyan, pink, grey (each with a shade and an outline). */
    {
        static const uint8_t fc[8][2][3] = {
            {{250, 248, 240}, {196, 194, 188}}, {{255, 222, 80}, {200, 158, 50}}, {{246, 86, 76}, {186, 50, 54}},
            {{120, 230, 130}, {70, 168, 94}}, {{110, 156, 250}, {68, 106, 200}}, {{120, 214, 250}, {68, 158, 206}},
            {{250, 120, 190}, {194, 72, 148}}, {{150, 156, 176}, {100, 106, 130}} };
        static uint16_t fcl[8 * 16];
        for (int c = 0; c < 8; c++) {
            for (int i = 0; i < 16; i++) fcl[c * 16 + i] = 0;
            const uint8_t *a = fc[c][0], *b = fc[c][1];
            fcl[c * 16 + 1] = (uint16_t)(((a[2] >> 3) << 10) | ((a[1] >> 3) << 5) | (a[0] >> 3));
            fcl[c * 16 + 2] = (uint16_t)(((b[2] >> 3) << 10) | ((b[1] >> 3) << 5) | (b[0] >> 3));
            fcl[c * 16 + 3] = (uint16_t)((2 << 10) | (2 << 5) | 2);
        }
        upload(fcl, FONT_CLUT_X, FONT_CLUT_Y, 128, 1);
        upload(font_bin, 960, 0, 64, 256);
    }
}

/* ---------------------------------------------------------------- pad */
static uint8_t pad_buff[2][34]; static uint16_t btn, btn_prev, pad_real;
static void read_pad(void) {
    PADTYPE *p = (PADTYPE *)pad_buff[0]; btn_prev = btn; btn = 0;
    if (p->stat == 0 && (p->type == 4 || p->type == 5 || p->type == 7)) btn = ~p->btn;
    pad_real = btn;               /* the real pad; the attract demo overwrites btn with its own script */
}
#define HELD(b) (btn & (b))
#define PRESSED(b) ((btn & (b)) && !(btn_prev & (b)))
/* a movie is skipped by START or any face button (asked once per film frame by movie_play, after SKIP_GUARD frames;
 * held, not just newly pressed, because read_pad() is not called while the film loops and the title press can leave
 * a stale button state behind) */
static int movie_skip_now(void) {
    read_pad();
    return (btn & (PAD_START | PAD_CROSS | PAD_CIRCLE | PAD_SQUARE | PAD_TRIANGLE)) != 0;
}

/* ---------------------------------------------------------------- course, floor height, stages */
/* how a trick gadget moves in its cutscene (the stage JSON "fx" field, editor dropdown; fa/fb are its own
 * distance/height and turns/hold): a pop/hop, a topple, a spin, a slide along the course, a burst, a rise and drop
 * back, a swing, a shake, a forward flip, a press down, a sideways roll or a pour.  Names chosen so a trick can do
 * what its name says (TOASTER POP hops, BLENDER SPIN spins, STAMPING PRESS presses...).  The cutscene also fires
 * the reaction along the course to the next marked spot and knocks that row down. */
enum { FX_HOP, FX_TOPPLE, FX_SPIN, FX_SLIDE, FX_BURST, FX_RISE, FX_SWING, FX_SHAKE, FX_FLIP, FX_PRESS, FX_ROLL, FX_POUR };
/* one trick switch: name, course position, gadget prop index, dominoes it gives back, 1 = required to clear the
 * stage, route (0 = main loop), its cutscene motion (fx, fa, fb) and its score value per chain link */
typedef struct { const char *name; int s, lat, prop, refund, required, route, fx, val, fa, fb; int itsb, iclut, iu0, iv0, iu1, iv1;
                 int armed, dom_i, fired, t; } gad_t;   /* "icon": the gadget's picture printed on its trick tile */
/* floor tiles of a stage: the original's common kinds, the hint tile that links one trick's chain to the next, the
 * three kinds decoded from the stage 1 board cells (stall = original kind 3, drag = kind 14, goal = kind 15, the
 * original's lap end; our lap rule is the domino bump, so a goal tile is a marker only) and the three stage 6 kinds
 * decoded from STAGE06.BIN: jump (kind 6, leaps to to_s/to_lat), drop (kind 7, slides to to_s and lowers to the
 * ground height there) and drain (kind 8, climbs and moves on to the next part).  to_s/to_lat are for those kinds. */
typedef struct { int s, lat, kind, route, to_s, to_lat, used; } tile_t;
enum { TK_RECOVER, TK_RESET, TK_ACCEL, TK_DECEL, TK_HINT, TK_STALL, TK_DRAG, TK_GOAL, TK_JUMP, TK_DROP, TK_DRAIN };
/* static stage scenery (from the stage overlay's prop list): world x, y, z, yaw in 4096ths of a turn, model, variant */
typedef struct { short x, y, z, yaw; unsigned char model, variant; } scen_t;
/* the course intruder (the original's "jama" obstacle): patrol ends lo..hi on the course (100-unit waypoints), lane lat */
typedef struct { int lo, hi, lat; } obs_def_t;
/* one alternate route of a part: an open course that leaves the main loop at fork_s and comes back at join_s.
 * side (+1 = left lane, -1 = right lane) picks it at the fork.  Its switches and floor tiles sit at indices
 * gad0.. / tile0.. in the part tables and carry the matching route number (0 = main loop, k+1 = branch k). */
typedef struct {
    const short *tx, *tz, *ta, *ty;
    int ns, len;
    int fork_s, join_s, side;
    int gad0, ngad, tile0, ntile;
    const track_corner_t *corner; int ncorner;   /* 45-degree corner chamfers (tracks.h) */
} br_t;
/* the sequel's own stage rule (each stage or part has one): a freezer cold lane (Quick Mart), a lift shelf (Toy
 * Store), a kitchen spill (Diner), a mirrored screen (Arcade), the high tide (Boardwalk), the station timetable
 * (Train Station), the factory conveyor (Domino Factory) or the play-room toy volley (BATTLEFIELD). */
enum { RULE_NONE, RULE_FREEZER, RULE_LIFT, RULE_SPILL, RULE_MIRROR, RULE_TIDE, RULE_TIMETABLE, RULE_CONVEYOR, RULE_PLAYROOM };
/* one part of a stage: its own course, switches, floor tiles, required count, lane width and intruder.  Stage 6
 * plays its three parts (sewer, street, rooftop) in order; stages 1-5 have one part. */
typedef struct {
    const short *tx, *tz, *ta, *ty;
    int ns, len;
    const gad_t *gad; const tile_t *tile;
    int ngad, ntile, need;
    int lane;
    obs_def_t obs;
    const br_t *br; int nbr;
    const short (*cam)[6]; int ncam;              /* camera rail anchors {s, back, height, pitch, yaw_off, side} */
    int rule, rs, rlen;                           /* the stage rule and its distance (spatial) or timer period (frames) */
    const track_corner_t *corner; int ncorner;    /* 45-degree corner chamfers of the main loop (tracks.h) */
} part_t;
typedef struct {
    const char *name, *sub, *blurb1, *blurb2;       /* stage card text */
    const char *story;                              /* the one-line story thread shown on the stage card */
    const short *tx, *tz, *ta, *ty;                 /* course arrays; ty != 0: feet height comes from the course */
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
    const scen_t *scen; int nscen;                  /* static scenery from the stage overlay: prop list with world positions (Y up) */
    int lane;                                       /* half width Dom can steer to either side of the centre line (LAT_MAX when the JSON has no lane) */
    const part_t *parts; int nparts;                /* the parts played in order (part 0 is also in the flat fields above) */
    int demo;                                       /* 1 = this stage plays in the title attract demo rotation */
    int music;                                      /* CD track 2..8 the editor picked for this stage, 0 = the engine's own mapping */
} stage_t;
#include "stages.h"
/* the course intruder (the original's "jama" obstacle): one per stage patrols a stretch of lane.  As in the
 * original, a hit never stops or kills Dom: he reels for a second (stumble clip, no laying, no steering) and is
 * shoved into the adjacent lane, so the line he was laying breaks and the intruder never blocks the course.
 * The patrol is the original's, measured from its RAM (stage 1): it starts idle at the high end, wakes when Dom
 * leaves his start cell, then walks 100-unit legs in 7 steps of 100/7 units (one step every 2 frames, 14 frames
 * a leg) between waypoints 100 units apart.  At each waypoint it waits at least 16 frames and until Dom has
 * entered a new 200-unit board cell; it turns around at lo and hi.  The position is kept in 1/14 units: a leg
 * is 1400 and a step 200.  Stages 2-6 use our own lo..hi stretch on the same walk. */
#define OBS_HIT 55
#define REEL_LEN 60
#define SHOVE_STEP 12             /* units a frame he slides sideways into the adjacent lane after a hit (100 in 9 frames) */
#define OBS_LEG14 1400
#define OBS_STEP14 200
static int obs_pos14, obs_dir, obs_walk, obs_step, obs_hold, obs_cell, obs_newcell, obs_active, reel_t, reel_lat;
static int stage;                 /* 0 = Quick Mart, 1 = Toy Store, 2 = Diner Kitchen, 3 = Video Arcade, 4 = Beach Boardwalk, 5 = Train Station, 6 = Domino Factory, 7 = BATTLEFIELD (bonus) */
static int part;                  /* part of the loaded stage in play (0 for stages 1-6; 0..2 for stage 7) */
static const part_t *cp;          /* the part in play: course, switches, floor tiles, lane, intruder */
static int route;                 /* 0 = the part's main loop, k+1 = branch k of the part (a fork choice) */
static int phase0;                /* main loop position = wrap(PS - phase0, main length) */
static int fork_us;               /* PS when the current branch was entered */
static int char_tsb = 13;         /* tpage of the character sheet in the loaded stage */
#define FORK_SIDE 50              /* lateral offset on the branch side that picks a branch at its fork */
static const br_t *cur_br(void) { return (cp && route > 0 && route <= cp->nbr) ? &cp->br[route - 1] : 0; }
static int route_len(int r) {
    const part_t *st = cp ? cp : &STAGES[stage].parts[0];
    const br_t *b = (r > 0 && r <= st->nbr) ? &st->br[r - 1] : 0;
    return b ? b->len : st->len;
}
static int wrap_r(int r, int v) { int L = route_len(r); if (L <= 0) return 0; v %= L; if (v < 0) v += L; return v; }
static int sdiff_r(int r, int a, int b) { int L = route_len(r), d = a - b; while (d > L / 2) d -= L; while (d < -L / 2) d += L; return d; }
static int main_s(int us) { return wrap_r(0, us - phase0); }
static int cur_s(int us) {                     /* course position in the route in play */
    const br_t *b = cur_br();
    if (!b) return main_s(us);
    int s = us - fork_us; if (s < 0) s = 0; if (s > b->len) s = b->len;
    return s;
}
static void track_at_r(int r, int s, int *x, int *z, int *a) {
    const part_t *st = cp ? cp : &STAGES[stage].parts[0];
    const br_t *b = (r > 0 && r <= st->nbr) ? &st->br[r - 1] : 0;
    const short *tx = b ? b->tx : st->tx, *tz = b ? b->tz : st->tz, *ta = b ? b->ta : st->ta;
    int L = b ? b->len : st->len;
    if (b) { if (s < 0) s = 0; if (L > 0 && s >= L) s = L - 1; }
    else { while (s < 0) s += L; while (s >= L) s -= L; }
    int i = s / TRACK_STEP, f = s % TRACK_STEP;
    *x = tx[i] + (tx[i + 1] - tx[i]) * f / TRACK_STEP;
    *z = tz[i] + (tz[i + 1] - tz[i]) * f / TRACK_STEP;
    int a0 = ta[i], a1 = ta[i + 1], da = ((a1 - a0 + 2048) & 4095) - 2048;
    *a = (a0 + da * f / TRACK_STEP) & 4095;
}
static void track_at(int s, int *x, int *z, int *a) { track_at_r(route, s, x, z, a); }
/* The original's corners, measured on the retail disc in an emulator: the walker turns a corner on a 45-degree
 * diagonal run of 100-unit cells (4 cells at the centre lane, a longer run in the outside lane, a shorter one
 * inside), the heading steps by 45 degrees and the diagonal speed is the normal world speed.  Every grid corner
 * C in tracks.h carries a chamfer from A = C - k*e1 + lat*n1 to B = C + k*e2 + lat*n2 (e1/e2 = the headings in
 * and out, n = the lateral unit vector of track_pos); inside [C-k, C+k] the point is interpolated linearly on
 * A-B and heads along the diagonal.  track_pos is continuous in s and lat at both ends, so the lane offset
 * turns with the corner instead of snapping round it. */
static const track_corner_t *route_corners(int r, int *n) {
    const part_t *st = cp ? cp : &STAGES[stage].parts[0];
    const br_t *b = (r > 0 && r <= st->nbr) ? &st->br[r - 1] : 0;
    if (b) { *n = b->ncorner; return b->corner; }
    *n = st->ncorner; return st->corner;
}
/* the corner whose chamfer zone holds s on route r, with *ds = signed distance from the corner (-k..k) */
static const track_corner_t *corner_at_r(int r, int s, int *ds) {
    int n = 0; const track_corner_t *c = route_corners(r, &n);
    if (!c || n <= 0) return 0;
    int L = route_len(r), closed = r == 0;
    for (int i = 0; i < n; i++) {
        int d = s - c[i].s;
        if (closed) { int h = L / 2; d %= L; if (d > h) d -= L; else if (d < -h) d += L; }
        if (d >= -c[i].k && d <= c[i].k) { *ds = d; return &c[i]; }
    }
    return 0;
}
/* the grid chamfer: A = C - k*e1 + lat*n1 to B = C + k*e2 + lat*n2 (needed for the board's diagonal cells) */
static void corner_grid(const track_corner_t *c, int lat, int *ax, int *az, int *bx, int *bz) {
    int k = c->k;
    int e1x = COS(c->a_in), e1z = SIN(c->a_in), e2x = COS(c->a_out), e2z = SIN(c->a_out);
    int n1x = SIN(c->a_in), n1z = -COS(c->a_in), n2x = SIN(c->a_out), n2z = -COS(c->a_out);
    *ax = c->x - ((e1x * k) >> 12) + ((n1x * lat) >> 12);
    *az = c->z - ((e1z * k) >> 12) + ((n1z * lat) >> 12);
    *bx = c->x + ((e2x * k) >> 12) + ((n2x * lat) >> 12);
    *bz = c->z + ((e2z * k) >> 12) + ((n2z * lat) >> 12);
}
/* the true chamfer ends for route r: the straight track at both ends of the zone (exact grid points on the
 * main loops; a branch fork/join snaps to the nearest loop sample and its first/last leg leans a few units,
 * so take the real track there and the chamfer joins the straight for every lane) */
static void corner_end_r(int r, const track_corner_t *c, int lat, int *ax, int *az, int *bx, int *bz) {
    int p1x, p1z, t1, p2x, p2z, t2;
    track_at_r(r, c->s - c->k, &p1x, &p1z, &t1);
    track_at_r(r, c->s + c->k, &p2x, &p2z, &t2);
    *ax = p1x + ((SIN(t1) * lat) >> 12); *az = p1z - ((COS(t1) * lat) >> 12);
    *bx = p2x + ((SIN(t2) * lat) >> 12); *bz = p2z - ((COS(t2) * lat) >> 12);
}
static void track_pos_r(int r, int s, int lat, int *x, int *z, int *a) {   /* lat > 0 = left of travel */
    int ds; const track_corner_t *c = corner_at_r(r, s, &ds);
    if (c) {
        int ax, az, bx, bz; corner_end_r(r, c, lat, &ax, &az, &bx, &bz);
        int k2 = 2 * c->k;
        *x = ax + (bx - ax) * (ds + c->k) / k2;
        *z = az + (bz - az) * (ds + c->k) / k2;
        *a = ang_to(bx - ax, bz - az);
        return;
    }
    int tx, tz, ta; track_at_r(r, s, &tx, &tz, &ta);
    *x = tx + ((SIN(ta) * lat) >> 12); *z = tz - ((COS(ta) * lat) >> 12); *a = ta;
}
/* 4096 = world speed on a straight run.  In a chamfer the s span 2k maps to the diagonal length (k +/- lat)*sqrt2,
 * so s has to advance by 1/q to keep the world speed (q = |B-A| / 2k); 5793 = 4096 * sqrt2. */
static int track_speed_scale_r(int r, int s, int lat) {
    int ds; const track_corner_t *c = corner_at_r(r, s, &ds);
    if (!c) return 4096;
    int ax, az, bx, bz; corner_end_r(r, c, lat, &ax, &az, &bx, &bz);
    int dx = bx - ax; if (dx < 0) dx = -dx;
    int dz = bz - az; if (dz < 0) dz = -dz;
    int m = (dx + dz) / 2;
    if (m < 1) return 4096;
    return c->k * 5793 / m;
}
static void track_pos(int s, int lat, int *x, int *z, int *a) { track_pos_r(route, s, lat, x, z, a); }
static const int16_t *HG; static int HX0, HZ0, HC, HNX, HNZ;
static int floor_y(int x, int z) {            /* stage 1: height grid from the floor tiles */
    if (!HG) return 0;
    int gx = (x - HX0) / HC, gz = (z - HZ0) / HC;
    if (gx < 0 || gz < 0 || gx >= HNX || gz >= HNZ) return 0;
    int h = HG[gz * HNX + gx]; return h < -1000 ? 0 : h;
}
static int track_y_r(int r, int s) {          /* the route carries its own feet height */
    const part_t *st = cp ? cp : &STAGES[stage].parts[0];
    const br_t *b = (r > 0 && r <= st->nbr) ? &st->br[r - 1] : 0;
    const short *ty = b ? b->ty : st->ty; if (!ty) return 0;
    int L = b ? b->len : st->len;
    if (b) { if (s < 0) s = 0; if (L > 0 && s >= L) s = L - 1; }
    else { while (s < 0) s += L; while (s >= L) s -= L; }
    int i = s / TRACK_STEP, f = s % TRACK_STEP, y0 = ty[i], y1 = ty[i + 1];
    return y0 + (y1 - y0) * f / TRACK_STEP;
}
static int track_y(int s) { return track_y_r(route, s); }
static int ground_y_r(int r, int s, int lat) { /* feet height on route r at s, lat */
    const part_t *st = cp ? cp : &STAGES[stage].parts[0];
    const br_t *b = (r > 0 && r <= st->nbr) ? &st->br[r - 1] : 0;
    if (b ? b->ty : st->ty) return track_y_r(r, s);
    int x, z, a; track_pos_r(r, s, lat, &x, &z, &a);
    return floor_y(x, z);
}
static int ground_y(int s, int lat) { return ground_y_r(route, s, lat); }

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
#define SPACING 100               /* distance between laid dominoes: one 100-unit cell (as measured on the original) */
#define MAXGAP 180                /* run distance between two neighbouring laid dominoes at which a real gap starts and stops the chain (holding lay lays every cell, so a real gap is a cell without a held lay; about 150 measured with steering, a 15-frame pause at fast speed is 247) */
#define MAXD 512                /* room for a stage stock up to 500 (the editor's limit) and the line in play */
#define FALL_MAX 900              /* a domino is flat at this lean (of 4096) */
#define FALL_NEXT 460             /* the next domino starts at this lean: about 7 frames a domino */
#define CHAIN_GROW 46             /* lean added a frame by the falling domino's foot */
#define CHAIN_DIV 10              /* and it speeds up as it leans: + tilt / this */
#define LAT_MAX 380
#define LANE_DEF 300              /* default half width of the walking lane: three 100-unit columns to either side */
#define PICK_ALONG 70             /* how close (along the course) a domino must be laid to a trick switch */
#define PICK_SIDE 130             /* how far to the side of the switch it can still be */
#define CELL 100                  /* the original's cell grid: dominoes stand on 100-unit cells */
#define RAIL_OFF 0                /* the dominoes stand in the walker's own lane, right behind him, as in the original */
#define PAD_ALONG 150             /* a domino in the pad's cell is within one cell along the course of the pad */
#define PAD_SIDE 230              /* the pad sits one column off the rail, so the reach is about two cells */
#define SPD_SLOW 120              /* 16ths of a unit a frame: 7.5 units a frame (measured original normal speed) */
#define SPD_FAST 264              /* 16.5 units a frame (the original's fast/accel speed) */
#define SPD_DECEL 60              /* 3.75 units a frame: the decel tile halves the normal speed */
#define TRICK_BONUS 70            /* default dominoes a fired trick gives back (each switch carries its own refund) */
#define STAM_MAX 6000             /* frames of running before the day ends (100 seconds, the original's stage 1 SLOW day) */
#define DAY_FAST_PCT 65           /* the original's FAST day is about 65% of SLOW (measured 3900 vs 5900 frames on stage 1) */
#define HURRY_UP 1000             /* frames left when the original's HURRY UP warning starts to flash (measured ~1000) */
#define SCORE_MAX 999999          /* the original's score_add clamps the score to 000F423F (999,999) */
#define BUMP_LAT 160              /* how close to the first domino's lane Dom must be to bump it (the first domino stands in his own lane column) */
#define BUMP_ALONG 48             /* how close to the first domino's spot along its route Dom must be to bump it */
#define TILE_LONG 70              /* half the reach of a floor tile along the course */
#define TILE_SIDE 75              /* half its reach to the side: side tiles sit one cell (100) beside the rail, so you must steer onto them or round them */
#define TILE_TIME 150             /* frames a decel tile changes the speed (measured about 120 on the original) */
#define ACCEL_TIME 40             /* frames an accel tile forces fast speed and fast score: the original sets 20 ticks of the fast score state (0x800b2e98 = 20 at 0x80019b24 kind 1), 20 ticks of 2 frames = 40 frames, 20 x 3 = 60 points */
#define DRAG_TIME 45              /* frames a drag tile (original kind 14) holds: 30% speed */
#define DRAG_PCT 30               /* speed left while dragged */
#define STALL_TIME 50             /* frames a stall tile (original kind 3) stops Dom */
#define STALL_COOL 40             /* frames before a stall tile can fire again */
#define DROP_SLIDE 6              /* stage 6 kind 7: slide 100 units over 6 frames, wait 8, lower 16 */
#define DROP_WAIT 8
#define DROP_FALL 16
#define DRAIN_MOVE 20             /* stage 6 kind 8: 20 frames to the drain centre, then 60 frames up 400 */
#define DRAIN_RISE 60
#define DRAIN_LIFT 400
/* us = absolute distance run when laid; state 0 stand, 1 falling, 2 down; hit = the chain head has already scored
 * and checked this domino (a cutscene can knock a row over before the chain head reaches it) */
typedef struct { int us, uw; short s, lat, x, y, z, a, tilt, state, trick, route, hit; } dom_t;
static dom_t dom[MAXD];
static int ndom, chain_i, chain_on, chain_len, chain_tricks, supply, cleared, stam, fast_t, slow_t, drag_t, drag_hold, stall_t, stall_cool, pt_speed, reset_cool;
enum { ST_TITLE, ST_MENU, ST_OPTIONS, ST_RANKING, ST_HOWTO, ST_SELECT, ST_NUMBER, ST_SPEED, ST_CARD,
       ST_RUN, ST_CHAIN, ST_CUT, ST_RESULT, ST_FAIL, ST_PAUSE, ST_INTRO, ST_SOUND, ST_MEMCARD, ST_ENDING, ST_NAME, ST_NOTICE };
static int state, timer, frame_no, score, tricks, best, grand, total, fail_reason, menu_i, opt_i, howto_page;
static int continues;        /* continues left; the menu shows them as RESTART Xn and GAME OVER spends one */
#define CONTINUES_NEW 5          /* the original's PAUSE screen shows RESTART X5 */
static int stage_best[NSTAGE], best_rank[NSTAGE];   /* per-stage best score and best rank index (-1 = none yet) */
static int clear_rank, clear_rank_was;              /* rank reached by the last clear, and the old best before it */
static int name_new;                                 /* the clear beat the stage's old best: the results offer NAME ENTRY! */
static unsigned char player_name[3] = {'Y', 'O', 'U'};   /* the high-score name (3 glyphs), saved; the ranking's YOU row shows it */
static int name_i;                                   /* NAME ENTRY: the slot being edited */
#define NAME_SET " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?-:'"   /* every glyph the block font has, plus space */
static int pop_t, pop_x, pop_y, pop_z, pop_bonus, pop_mul;   /* the floating trick score ("500", "1000X2") over the falling row */
static int hurry_done;       /* the HURRY UP cue has played in this run */
static int unlocked[NCHAR], campaign_done;          /* character unlock flags; campaign_done = the Domino Factory is down */
static int lay_mode;         /* BUTTON ASSIGN: 0 = any face button, 1..4 = CROSS, CIRCLE, SQUARE, TRIANGLE */
static int btn_a[5];         /* BUTTON ASSIGN: LAY (0..4 as lay_mode), SPEED UP, SLOW DOWN, STEER LEFT, STEER RIGHT
                              * (each 0..7 = UP, DOWN, LEFT, RIGHT, CROSS, CIRCLE, SQUARE, TRIANGLE) */
static const unsigned short BID[8] = { PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_CROSS, PAD_CIRCLE, PAD_SQUARE, PAD_TRIANGLE };
static const char *const BNAME[8] = { "UP", "DOWN", "LEFT", "RIGHT", "CROSS", "CIRCLE", "SQUARE", "TRIANGLE" };
static const char *const ANAME[5] = { "LAY", "SPEED UP", "SLOW DOWN", "STEER LEFT", "STEER RIGHT" };
static int assign_i;         /* BUTTON ASSIGN: the row picked on page 1 */
static int time_attack, ta_t, ta_new;   /* TIME ATTACK (sequel-only mode): on, frames taken this run, new record flag */
static int ta_best[NSTAGE];  /* TIME ATTACK best clear time per stage in frames (0 = none), saved */
static int tile_hit_t[NTILE];   /* frames left of a floor tile's trigger flash */
static int bgm_fade;         /* GAME OVER music fade frames (0..45) */
static int lat_v;            /* sideways slide speed on the Diner spill rule */
static int offer_ta;         /* TIME ATTACK has been earned (a stage cleared, saved or this session) */
static int last_rule_msg;    /* the rule cue currently on screen (for the fade of the popup) */
static int have_save;        /* a save is loaded on the memory card: CONTINUE shows on the menu */
static int run_intro_t;      /* frames since the run or part started: the READY/GO banners show only at its start */
static int banner_t;         /* centred message frames left (tile triggers, bump hint) */
static char banner_txt[32];
static int banner_r, banner_g, banner_b;
static int bump_hint_cool;   /* frames before the bump hint can show again */
static int pause_i;          /* pause menu row as on the original's PAUSE screen: 0 RESTART Xn, 1 RETIRE, 2 EXIT (resume) */
static int pause_confirm;    /* pause ARE YOU SURE? question is showing (RESTART and RETIRE ask first) */
static int pause_yes;        /* the picked answer of ARE YOU SURE?: 0 NO (first, as on the original), 1 YES */
static int fail_sel;         /* GAME OVER CONTINUE? row: 0 YES, 1 NO */
#define PAUSE_ROWS 3
static int intro_done;       /* the opening cinematic plays once per boot, after the title */
static int attract, attract_t;   /* title attract demo: on while the demo run plays, and its frame count */
static int intro_ret;        /* 0 = the opening returns to the menu, 1 = it was replayed from OPTION -> OPENING */
static int rank_top, rank_stage, sound_i, sound_bgm = 8, sound_se = 8, sound_voice = 8;   /* OPTION: ranking scroll + stage, SOUND MIXING */
static int cut_g, cut_t, cut_from, cut_link;   /* trick cutscene: fired switch, frame, head it fired from, next marked domino */
static int cut_pay;                             /* the fired trick's payout, added when its cutscene ends (as in the original) */
#define CUT_LEN 30           /* one gadget shot, about 1 s at 30 fps (original pad-1 cutscene: 30 game frames) */
#define CUT_CUT 22           /* frame the close-up camera starts easing back to the chase view */
#define POP_TIME 45          /* value popup frames; it stays up while the chain and Dom go on (original: ~45 frames) */
typedef struct { const char *n; int s, me; } rank_t;
static int character;        /* 0-5: the five original heroes and AIDOM (5) */
static int speed_sel;        /* 0 = SLOW, 1 = FAST */
static int paused_from;      /* the state START paused out of */
static int dot_top, dot_bot, dot_sel;   /* SELECT NUMBER: the two halves of the domino and the picked half */
static const int CDEF[NCHAR][2] = {{2, 5}, {3, 4}, {6, 6}, {1, 1}, {9, 9}, {1, 0}};   /* defaults: Mr. 2/5, Miss 3/4; AIDOM reads 1 and 0 */
static const char *const CNAME[NCHAR] = {"MR. DOMINO", "MISS DOMINO", "BRUCE", "PIERRE", "DAM?0", "AIDOM"};
static const char *const CTAG[NCHAR] = {"THE HERO - SURE AND STEADY", "THE STAR - QUICK AND LIGHT", "THE BRUTE - HEAVY HANDS",
                                        "THE ACE - COOL HEAD", "THE MYSTERY - NO ONE KNOWS", "THE MACHINE - NEVER TIRES, HALF REFUNDS"};
/* each character's own arrow colour on the select screens, as the original (Mr. green, Miss pink); AIDOM: chrome cyan */
static const int CTHM[NCHAR][3] = {{123, 170, 139}, {205, 137, 139}, {176, 134, 226}, {226, 162, 92}, {238, 212, 96}, {120, 200, 235}};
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
static int ps16, plat, py, pyaw, pframe, ptick, run_w16;
#define PS (ps16 >> 4)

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

/* the main menu rows: START / CONTINUE (once a save is loaded) / RESTART Xn / TIME ATTACK (once a stage is cleared) / OPTION */
static int ta_open(void);
static int menu_count(void) { int n = 3; if (have_save) n++; if (ta_open()) n++; return n; }
static int menu_kind(int i) {
    int k = 0;
    if (i == k++) return 0;
    if (have_save) { if (i == k++) return 1; }
    if (i == k++) return 2;
    if (ta_open()) { if (i == k++) return 4; }
    return 3;
}
static int menu_dim(int i) { return menu_kind(i) == 2 && continues <= 0; }
static void menu_next(int dir) {
    int n = menu_count();
    for (int k = 0; k < n; k++) { menu_i = (menu_i + dir + n) % n; if (!menu_dim(menu_i)) break; }
}
static const char *const LAYNAME[5] = {"ANY FACE", "CROSS", "CIRCLE", "SQUARE", "TRIANGLE"};
/* SELECT CHARACTER: LEFT/RIGHT skip the locked characters (Bruce, Pierre, D-M-?0 and AIDOM until they are unlocked) */
static void char_next(int dir) {
    for (int k = 0; k < NCHAR; k++) { character = (character + dir + NCHAR) % NCHAR; if (unlocked[character]) break; }
    load_character_anim(character);
}

/* gadgets and floor tiles of the loaded stage (see the stage table above) */
static gad_t gad[MAXGAD];
/* one side rule for gadget placement, effects, roll direction and the cutscene camera: positive-lat pads stand
 * on the + side, zero/negative pads on the - side (so the camera and the drawn prop always agree) */
static int gad_side(int g) { return gad[g].lat > 0 ? 1 : -1; }
static int gad_lat(int g) { return gad[g].lat + gad_side(g) * STAGES[stage].gside; }
static tile_t tiles[NTILE];
static int tilefx;                /* active stage 6 tile motion: 0 none, 1 jump (kind 6), 2 drop (kind 7), 3 drain (kind 8) */
static int fx_t, fx_ds, fx_us0, fx_l0, fx_l1, fx_s1, fx_y0, fx_y1, fx_lift, fx_dur;
static int wrap_s(int v) { return wrap_r(route, v); }
static int sdiff(int a, int b) { return sdiff_r(route, a, b); }
/* the hint tile under a point, or -1: a domino standing on a hint tile links one trick's chain to the next */
static int hint_at(int r, int s, int lat) {
    for (int i = 0; i < cp->ntile; i++) if (tiles[i].kind == TK_HINT && tiles[i].route == r) {
        int ds = sdiff_r(r, s, tiles[i].s), dl = lat - tiles[i].lat;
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
/* the five BUTTON ASSIGN actions: 0 LAY, 1 SPEED UP, 2 SLOW DOWN, 3 STEER LEFT, 4 STEER RIGHT */
static int act_held(int a) {
    if (a == 0) return lay_held();
    return HELD(BID[btn_a[a] >= 0 && btn_a[a] < 8 ? btn_a[a] : a - 1]);
}
static int speed_up_held(void) { return act_held(1); }
static int slow_down_held(void) { return act_held(2); }
static int steer_left_held(void) { return act_held(3); }
static int steer_right_held(void) { return act_held(4); }
/* TIME ATTACK has been earned once any stage has a best score (a stage was cleared, this session or loaded) */
static int ta_open(void) {
    if (offer_ta || campaign_done) return 1;
    for (int i = 0; i < NSTAGE; i++) if (stage_best[i] > 0) return 1;
    return 0;
}


/* ---------------------------------------------------------------- music (SPU ADPCM streamed from the data track) */
/* The owner's seven songs are raw PlayStation SPU ADPCM chunks in MOV/MUSIC.VAG inside the data track
 * (tools/make_music.py + tools/vag_encode.c): 4096 bytes left + 4096 bytes right per 7168-sample chunk =
 * 4 CD sectors = 0.16254 s at 44100 Hz, the last block of every chunk flagged 0x03.  The game only uses
 * ordinary CdRead calls (2x speed data reads) and the SPU, never CD Audio or CD-XA decoding, so the music
 * plays on handhelds and cores that disable both.  A 64 KB RAM ring holds eight chunks; the SPU interrupt
 * drains it into two 8 KB SPU buffers at 0x30000 (double buffer: the voice loops to the fresh buffer).
 * Voices 20 (left) and 21 (right) play the stream; the SE bank uses voices 0..15.  The SOUND MIXING BGM bar
 * sets the voice volumes; GAME OVER fades them over 45 frames.  bgm_hold() stops the stream around a disc
 * data read or a film (movie.c uses CD-XA for the films); the next bgm_tick() restarts the wanted song.
 * The results screen keeps the song of the stage that just ended (same BGM id).  bgm.h carries the song
 * lengths and the sector offsets inside MOV/MUSIC.VAG. */
#define BGM_NONE (-1)
enum { BGM_TITLE, BGM_MENU, BGM_ST0, BGM_ST1, BGM_ST2, BGM_ST3, BGM_ST4, BGM_ST5, BGM_ST6, BGM_ST7 };
#include "bgm.h"
#define BGM_FILE "\\MOV\\MUSIC.VAG"
#define BGM_RING_CHUNKS 8
#define BGM_CHUNK_BYTES (BGM_VAG_CHUNK * 2)         /* 8192 bytes: 4096 left + 4096 right */
#define BGM_CHUNK_SECT 4                             /* one chunk = 4 CD sectors */
#define BGM_SPU_BASE 0x30000                         /* 2 x 8 KB SPU double buffer (above the SE bank) */
#define BGM_DUMMY_ADDR 0x1000                        /* SPU silence block (psxspu's dummy sample) */
#define BGM_VOICE_L 20
#define BGM_VOICE_R 21
#define BGM_VOICE_MASK ((1 << BGM_VOICE_L) | (1 << BGM_VOICE_R))
static uint8_t bgm_ring[BGM_RING_CHUNKS * BGM_CHUNK_BYTES] __attribute__((aligned(4)));
static int bgm_ready, bgm_init_tries, bgm_cur = BGM_NONE, bgm_t0, bgm_vol_applied = -1;
static CdlFILE bgm_file;
static int bgm_lba;                                  /* first sector of MOV/MUSIC.VAG */
static int bgm_active, bgm_started;                  /* stream wanted / SPU voices playing */
static volatile int bgm_filled, bgm_played;          /* chunks produced by CD / consumed by the SPU IRQ */
static volatile int bgm_db;                          /* SPU double buffer (0 = first 8 KB, 1 = second) */
static volatile int bgm_reading, bgm_read_sec, bgm_read_chunks, bgm_read_song;
static int bgm_next_sect;                            /* next sector inside the song (wraps at BGM_SECT) */
static int bgm_underrun;

static void bgm_dma_done(void) { SPU_CTRL |= 1 << 6; }

/* SPU IRQ: the voice reached the start of the freshly filled buffer; move the next ring chunk to the other
 * 8 KB buffer, point the voices' loop addresses at it and set the next IRQ address to its start. */
static void bgm_spu_irq(void) {
    SPU_CTRL &= ~(1 << 6);                           /* acknowledge: SPU IRQ can only be cleared this way */
    if (!bgm_active) return;
    if (bgm_filled == bgm_played) { bgm_underrun++; SPU_CTRL |= 1 << 6; return; }   /* underrun: keep looping */
    const uint8_t *ptr = bgm_ring + (bgm_played % BGM_RING_CHUNKS) * BGM_CHUNK_BYTES;
    bgm_played++;
    bgm_db ^= 1;
    unsigned int addr = BGM_SPU_BASE + (bgm_db ? BGM_CHUNK_BYTES : 0);
    SPU_IRQ_ADDR = getSPUAddr(addr + 16);            /* one block into the new buffer (avoids the key-on IRQ in pcsx_rearmed when this equals the loop address) */
    SPU_CH_LOOP_ADDR(BGM_VOICE_L) = getSPUAddr(addr);
    SPU_CH_LOOP_ADDR(BGM_VOICE_R) = getSPUAddr(addr + BGM_VAG_CHUNK);
    SpuSetTransferStartAddr(addr);
    SpuWrite((const uint32_t *)ptr, BGM_CHUNK_BYTES);   /* DMA completes -> bgm_dma_done() re-enables the IRQ */
}

static void bgm_spu_init(void) {
    /* park every voice on the silent dummy sample so no unused voice can trigger the SPU IRQ, then hook the
     * SPU interrupt and its DMA completion */
    SpuSetKey(0, 0x00ffffff);
    for (int i = 0; i < 24; i++) { SPU_CH_ADDR(i) = getSPUAddr(BGM_DUMMY_ADDR); SPU_CH_FREQ(i) = 0x1000; }
    SpuSetKey(1, 0x00ffffff);
    SPU_CTRL &= ~(1 << 6);
    SPU_CH_VOL_L(BGM_VOICE_L) = 0; SPU_CH_VOL_R(BGM_VOICE_L) = 0;
    SPU_CH_VOL_L(BGM_VOICE_R) = 0; SPU_CH_VOL_R(BGM_VOICE_R) = 0;
    InterruptCallback(IRQ_SPU, bgm_spu_irq);
    DMACallback(DMA_SPU, bgm_dma_done);
}

/* written by the CD read callback (exception context) */
static void bgm_read_done(CdlIntrResult event, uint8_t *payload) {
    (void)payload;
    if (event == CdlDiskError || !bgm_active || bgm_read_song != bgm_cur) { bgm_reading = 0; return; }
    bgm_filled += bgm_read_chunks;
    bgm_next_sect += bgm_read_sec;
    if (bgm_next_sect >= BGM_SECT[bgm_cur]) bgm_next_sect = 0;   /* song loops from the top */
    bgm_reading = 0;
}

/* start one asynchronous data read into the RAM ring (up to 24 sectors = 6 chunks) */
static void bgm_feed(void) {
    if (!bgm_ready || !bgm_active || bgm_reading) return;
    int free = BGM_RING_CHUNKS - (bgm_filled - bgm_played);
    if (free < 2) return;
    int n = free > 6 ? 6 : free;
    int contig = BGM_RING_CHUNKS - (bgm_filled % BGM_RING_CHUNKS);
    if (n > contig) n = contig;
    int left = (BGM_SECT[bgm_cur] - bgm_next_sect) / BGM_CHUNK_SECT;
    if (n > left) n = left;
    if (n <= 0) return;
    CdlLOC pos;
    CdIntToPos(bgm_lba + BGM_OFF[bgm_cur] + bgm_next_sect, &pos);
    CdControl(CdlSetloc, &pos, 0);
    bgm_read_chunks = n; bgm_read_sec = n * BGM_CHUNK_SECT; bgm_read_song = bgm_cur;
    bgm_reading = 1;
    uint8_t *dst = bgm_ring + (bgm_filled % BGM_RING_CHUNKS) * BGM_CHUNK_BYTES;
    CdReadCallback(&bgm_read_done);
    if (!CdRead(n * BGM_CHUNK_SECT, (uint32_t *)dst, CdlModeSpeed)) bgm_reading = 0;
}

static void bgm_set_volume(int v) {
    if (v < 0) v = 0; if (v > 0x3FFF) v = 0x3FFF;
    SPU_CH_VOL_L(BGM_VOICE_L) = (unsigned short)v; SPU_CH_VOL_R(BGM_VOICE_L) = 0;
    SPU_CH_VOL_L(BGM_VOICE_R) = 0; SPU_CH_VOL_R(BGM_VOICE_R) = (unsigned short)v;
}
static void bgm_apply_vol(void) {
    if (bgm_cur == BGM_NONE) return;
    int v = sound_bgm * 0x3FFF / 10;
    if (state == ST_FAIL) v = v * (45 - bgm_fade) / 45;
    if (v != bgm_vol_applied) { bgm_vol_applied = v; bgm_set_volume(v); }
}

/* park the music voices on the silent dummy sample (so they never trigger the SPU IRQ while stopped) */
static void bgm_park(void) {
    SpuSetKey(0, BGM_VOICE_MASK);
    SPU_CH_ADDR(BGM_VOICE_L) = getSPUAddr(BGM_DUMMY_ADDR);
    SPU_CH_ADDR(BGM_VOICE_R) = getSPUAddr(BGM_DUMMY_ADDR);
    SpuSetKey(1, BGM_VOICE_MASK);
}

static void bgm_stop(void) {
    bgm_active = 0; bgm_started = 0;
    SPU_CTRL &= ~(1 << 6);
    if (bgm_reading) { bgm_reading = 0; CdReadBreak(); CdReadSync(0, 0); }
    CdReadCallback(0);
    bgm_set_volume(0);
    bgm_park();
    bgm_cur = BGM_NONE; bgm_vol_applied = -1;
}

static void bgm_init(void) {
    bgm_ready = CdSearchFile(&bgm_file, BGM_FILE) ? 1 : 0;
    if (bgm_ready) bgm_lba = CdPosToInt(&bgm_file.pos);
}
static void bgm_start(int id) {
    if (!bgm_ready) return;
    if (id < 0 || id >= BGM_N) { if (bgm_cur != BGM_NONE) bgm_stop(); return; }
    if (bgm_cur != BGM_NONE) bgm_stop();
    bgm_cur = id; bgm_t0 = frame_no; bgm_next_sect = 0;
    bgm_filled = bgm_played = 0; bgm_db = 0; bgm_active = 1; bgm_started = 0;
    bgm_reading = 0; bgm_underrun = 0; bgm_vol_applied = -1;
    SPU_CTRL &= ~(1 << 6);
}
static void bgm_hold(void) { if (bgm_cur != BGM_NONE) bgm_stop(); }
static void bgm_resume(void) { }                     /* the next bgm_tick() restarts the wanted song */
/* the BGM id that plays song tr (2..8), or -1: lets a stage's editor-picked "music" song override the default */
static int bgm_for_track(int tr) { for (int i = 0; i < BGM_N; i++) if (BGM_TRACK[i] == tr) return i; return -1; }
static int bgm_want(void) {
    switch (state) {
    case ST_TITLE: case ST_INTRO: case ST_ENDING: return BGM_TITLE;   /* "12 - C4" */
    case ST_FAIL: return BGM_NONE;                  /* the music stops when GAME OVER comes up */
    case ST_RESULT: case ST_NAME: case ST_CARD: case ST_RUN: case ST_CHAIN: case ST_CUT: case ST_PAUSE: {
        int si = stage >= 0 && stage < NSTAGE ? stage : 0;
        if (STAGES[si].music >= 2 && STAGES[si].music <= 8) { int b = bgm_for_track(STAGES[si].music); if (b >= 0) return b; }   /* editor's music mapping */
        return BGM_ST0 + si;
    }
    default: return BGM_MENU;                       /* menu, OPTION, ranking, how to play, select screens, card, memory card, sound */
    }
}
static void bgm_playback_start(void) {
    SPU_CTRL &= ~(1 << 6);
    /* chunk 0 -> SPU buffer 1, chunk 1 -> SPU buffer 0 (same order as PSn00bSDK's cdstream example: the
     * voices start on chunk 0 in buffer 1 and loop to chunk 1 in buffer 0, where the SPU IRQ fires to load
     * chunk 2 into buffer 1 and so on) */
    {
        const uint8_t *ptr = bgm_ring + (bgm_played % BGM_RING_CHUNKS) * BGM_CHUNK_BYTES;
        bgm_played++;
        SpuSetTransferStartAddr(BGM_SPU_BASE + BGM_CHUNK_BYTES);
        SpuWrite((const uint32_t *)ptr, BGM_CHUNK_BYTES);
    }
    SpuIsTransferCompleted(SPU_TRANSFER_WAIT);
    /* configure the voices on chunk 0 (buffer 1) and load chunk 1 into buffer 0; the voices are keyed on
     * right after the SpuWrite call so the IRQ stays off until bgm_dma_done() enables it (same order as the
     * cdstream example, so no IRQ fires at key-on) */
    SPU_CTRL &= ~(1 << 6);
    bgm_db = 0;
    unsigned int play = BGM_SPU_BASE + BGM_CHUNK_BYTES;
    SPU_IRQ_ADDR = getSPUAddr(BGM_SPU_BASE + 16);    /* one block into buffer 0 */
    SpuSetKey(0, BGM_VOICE_MASK);
    SPU_CH_ADDR(BGM_VOICE_L) = getSPUAddr(play);
    SPU_CH_ADDR(BGM_VOICE_R) = getSPUAddr(play + BGM_VAG_CHUNK);
    SPU_CH_LOOP_ADDR(BGM_VOICE_L) = getSPUAddr(BGM_SPU_BASE);
    SPU_CH_LOOP_ADDR(BGM_VOICE_R) = getSPUAddr(BGM_SPU_BASE + BGM_VAG_CHUNK);
    SPU_CH_FREQ(BGM_VOICE_L) = getSPUSampleRate(BGM_VAG_RATE);
    SPU_CH_FREQ(BGM_VOICE_R) = getSPUSampleRate(BGM_VAG_RATE);
    SPU_CH_ADSR1(BGM_VOICE_L) = 0x00ff; SPU_CH_ADSR2(BGM_VOICE_L) = 0x0000;
    SPU_CH_ADSR1(BGM_VOICE_R) = 0x00ff; SPU_CH_ADSR2(BGM_VOICE_R) = 0x0000;
    bgm_vol_applied = -1; bgm_apply_vol();
    {
        const uint8_t *ptr = bgm_ring + (bgm_played % BGM_RING_CHUNKS) * BGM_CHUNK_BYTES;
        bgm_played++;
        SpuSetTransferStartAddr(BGM_SPU_BASE);
        SpuWrite((const uint32_t *)ptr, BGM_CHUNK_BYTES);
    }
    SpuSetKey(1, BGM_VOICE_MASK);
    bgm_started = 1;
}

static void bgm_tick(void) {
    if (!bgm_ready) {
        /* find MOV/MUSIC.VAG once the title is on screen (the CD spin-up must not hold up the logo frame) */
        if (frame_no < 4 || bgm_init_tries) return;
        bgm_init_tries = 1; bgm_init();
        if (!bgm_ready) return;
    }
    if (state == ST_FAIL) {                       /* GAME OVER: fade the voices down over 45 frames, then stop */
        if (bgm_cur != BGM_NONE) {
            if (bgm_fade < 45) bgm_fade++;
            bgm_apply_vol();
            if (bgm_fade >= 45) bgm_stop();
        }
        return;
    }
    if (bgm_fade) bgm_fade = 0;
    { int want = bgm_want();
      if (want != bgm_cur) { if (bgm_cur != BGM_NONE) bgm_stop(); if (want == BGM_NONE) return; bgm_start(want); } }
    if (bgm_cur == BGM_NONE) return;
    bgm_apply_vol();
    bgm_feed();
    if (!bgm_started && (bgm_filled - bgm_played) >= 2) bgm_playback_start();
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

/* the original's cell grid: every switch pad and special floor tile is snapped to whole 100-unit cells so each
 * one covers exactly one floor cell, lined up with the lanes the dominoes stand on */
static int cell_s(int s) { return ((s + CELL / 2) / CELL) * CELL; }
static int cell_lat(int lat) {
    if (lat > LAT_MAX) lat = LAT_MAX; if (lat < -LAT_MAX) lat = -LAT_MAX;
    return (lat >= 0 ? ((lat + CELL / 2) / CELL) : -((-lat + CELL / 2) / CELL)) * CELL;
}
/* the 100-unit board cell a route point sits on: on the rounded loops and branches it is the track point itself
 * (x, z and heading from track_pos_r, with no world-grid snap), so the board cells follow the curve smoothly and
 * every 100-unit s row is its own cell.  A legacy unfilleted grid waypoint loop with chamfer tables still maps
 * its corner zone onto the diagonal cell row between A and B.  Needs lat a multiple of 100 for a chamfer. */
static void board_cell_r(int r, int s, int lat, int *x, int *z, int *a) {
    int ds; const track_corner_t *c = corner_at_r(r, s, &ds);
    if (c && (lat % 100) == 0 && (c->x % 100) == 0 && (c->z % 100) == 0 && (c->k % 100) == 0) {
        int ax, az, bx, bz; corner_grid(c, lat, &ax, &az, &bx, &bz);
        if (bx != ax && bz != az) {
            int k2 = 2 * c->k;
            int px = ax + (bx - ax) * (ds + c->k) / k2, pz = az + (bz - az) * (ds + c->k) / k2;
            int sx = bx > ax ? 1 : -1, sz = bz > az ? 1 : -1;
            int u = (px - ax) * sx + (pz - az) * sz;          /* 200 per diagonal cell step */
            int j = u >= 0 ? (u + 100) / 200 : -((-u + 100) / 200);
            *x = ax + j * 100 * sx; *z = az + j * 100 * sz; *a = ang_to(bx - ax, bz - az);
            return;
        }
    }
    int ss = s;
    if (r == 0) ss = wrap_r(0, ss);
    else { int L = route_len(r); if (ss < 0) ss = 0; if (ss > L) ss = L; }
    track_pos_r(r, ss, lat, x, z, a);
}
static void snap_part(void) {
    for (int g = 0; g < cp->ngad && g < MAXGAD; g++) { gad[g].s = cell_s(gad[g].s); gad[g].lat = cell_lat(gad[g].lat); }
    for (int i = 0; i < cp->ntile; i++) {
        tiles[i].s = cell_s(tiles[i].s); tiles[i].lat = cell_lat(tiles[i].lat);
        if (tiles[i].to_s || tiles[i].to_lat) { tiles[i].to_s = cell_s(tiles[i].to_s); tiles[i].to_lat = cell_lat(tiles[i].to_lat); }
    }
}
/* load one stage: its texture pages, palette, floor tiles, props, course heights, trick pads and floor tiles */
static void load_stage(int n) {
    if (n < 0 || n >= NSTAGE) n = 0;
    const stage_t *st = &STAGES[n];
    stage = n; best = stage_best[n];
    part = 0; cp = &st->parts[0]; route = 0; phase0 = 0; fork_us = 0;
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
    for (int g = 0; g < cp->ngad && g < MAXGAD; g++) gad[g] = cp->gad[g];
    for (int i = 0; i < cp->ntile; i++) tiles[i] = cp->tile[i];
    snap_part();
}

static int req_done;          /* required tricks fired in this part */
static int stam_acc;          /* stamina drain accumulator (characters drain at different rates) */
/* start the part in play: load its switches and floor tiles fresh, back to its start line.  Score, domino
 * stock and stamina stay as they are, so a cleared part hands them to the next part. */
static void start_part(void) {
    cp = &STAGES[stage].parts[part];
    route = 0; phase0 = 0; fork_us = 0;
    ndom = 0; chain_i = 0; chain_on = 0; chain_len = 0; chain_tricks = 0; cleared = 0;
    ps16 = 300 << 4; plat = 0; pframe = 0; run_w16 = 0;
    fast_t = slow_t = drag_t = drag_hold = stall_t = stall_cool = 0; pt_speed = 0; reset_cool = 0;
    tilefx = 0; fx_t = 0; lat_v = 0; last_rule_msg = 0;
    banner_t = 0; bump_hint_cool = 0; run_intro_t = 0; memset(tile_hit_t, 0, sizeof tile_hit_t);
    req_done = 0;
    obs_pos14 = cp->obs.hi * 14; obs_dir = -1; obs_walk = 0; obs_step = 0; obs_hold = 0; obs_cell = 0;
    obs_newcell = 0; obs_active = 0; reel_t = 0; reel_lat = 0;
    for (int g = 0; g < cp->ngad; g++) { gad[g] = cp->gad[g]; gad[g].armed = 0; gad[g].dom_i = -1; gad[g].fired = 0; gad[g].t = 0; }
    for (int i = 0; i < cp->ntile; i++) tiles[i] = cp->tile[i];
    snap_part();
    int ps = cur_s(PS); int x, z, a; track_pos(ps, 0, &x, &z, &a); py = ground_y(ps, 0); pyaw = (1024 - a) & 4095;
    chase_yaw = -1;
}
/* the day's length: the original's FAST start has a shorter day than SLOW (measured: 2640 time units at SLOW, about
 * 1735 at FAST, ticking about one unit every two frames) */
static int day_max(void) { return speed_sel ? STAM_MAX * DAY_FAST_PCT / 100 : STAM_MAX; }
/* every score change goes through here: the original's score_add never lets the score go below zero and clamps it
 * at 999,999 (0x8002272c: add, clamp to 0 on negative, clamp to 000F423F on overflow) */
static void score_add(int d) {
    score += d;
    if (score < 0) score = 0; else if (score > SCORE_MAX) score = SCORE_MAX;
}
/* a short centred message in play (floor tile triggers and the bump hint); the HUD draws it while banner_t > 0 */
static void banner_set(const char *s, int r, int g, int b, int t) {
    int i = 0; for (; s[i] && i < (int)sizeof banner_txt - 1; i++) banner_txt[i] = s[i];
    banner_txt[i] = 0; banner_r = r; banner_g = g; banner_b = b; banner_t = t;
}
static void reset_level(void) {
    part = 0; cp = &STAGES[stage].parts[0];
    supply = STAGES[stage].supply0;
    stam = day_max(); stam_acc = 0;
    score = 0; tricks = 0; fail_reason = 0; pause_i = 0; pause_confirm = 0; pause_yes = 0; name_new = 0; pop_t = 0; cut_pay = 0; hurry_done = 0;
    ta_new = 0; if (time_attack) ta_t = 0;
    banner_t = 0;
    chase_yaw = -1;
    start_part();
}
/* the rail a domino stands on: the walker's own lane column on the 100-unit cell grid, so the row is laid
 * straight behind him along the path he walks (checked on the original disc: the trail ends at his feet). */
static int rail_lat(int lat) {
    int rl = cell_lat(lat) + RAIL_OFF;
    if (rl > LAT_MAX) rl = LAT_MAX; if (rl < -LAT_MAX) rl = -LAT_MAX;
    return rl;
}
static void place_cell(int ps, int rl) {
    if (ndom >= MAXD || supply <= 0) return;
    dom_t *d = &dom[ndom]; int x, z, a;
    /* one domino at a 100-unit cell centre on the rounded track, in the walker's own lane column, right behind him.
     * A domino near a switch pad arms that pad; the pad fires when the falling row reaches it.  A legacy chamfer
     * corner still places the domino on the nearest cell of its diagonal row. */
    board_cell_r(route, ps, rl, &x, &z, &a);
    d->us = PS; d->uw = run_w16; d->s = (short)ps; d->lat = rl; d->x = x; d->z = z; d->y = ground_y(ps, rl); d->a = a; d->tilt = 0; d->state = 0; d->trick = -1; d->route = (short)route; d->hit = 0;
    /* no arming at lay time: a pad is "set" only while a standing domino is in its cell (see update_pads) */
    ndom++; supply--; se_play(SE_LAY);
}
static void place_domino(void) { place_cell(cell_s(cur_s(PS)), rail_lat(plat)); }
/* offsets of a board cell (x, z) from a pad, measured on the board: along = distance along the pad's route
 * direction (world units, 1 cell = 100) and *dl = the lane difference in lane units (100 per column).  On a
 * corner diagonal the cell rows sit 100/sqrt2 apart across the lane, so the sideways part is scaled back by
 * sqrt2 (5793/4096).  Inside a chamfer the same cell has several s values, so pads match dominoes by cell. */
static int pad_cell_ds(const gad_t *g, int x, int z, int *dl) {
    int px, pz, pa; board_cell_r(g->route, g->s, g->lat, &px, &pz, &pa);
    int dx = x - px, dz = z - pz;
    int along = (dx * COS(pa) + dz * SIN(pa)) >> 12;
    int side = (dx * SIN(pa) - dz * COS(pa)) >> 12;
    if (COS(pa) != 0 && SIN(pa) != 0) side = side * 5793 / 4096;
    *dl = side;
    return along;
}
/* the pad under a domino: the pad cell is the pad's own cell, and the domino on the rail one column beside the
 * lane is within one cell along the course and about one cell beside the rail. */
static int trick_at(const dom_t *d) {
    for (int g = 0; g < cp->ngad; g++) if (!gad[g].fired && gad[g].route == d->route) {
        int ds = sdiff_r(d->route, d->s, gad[g].s), dl = d->lat - gad[g].lat;
        if (ds > -PAD_ALONG && ds < PAD_ALONG && dl > -PAD_SIDE && dl < PAD_SIDE) return g;
        {                                   /* also match on the board cells (diagonal corner rows) */
            int sl, sa = pad_cell_ds(&gad[g], d->x, d->z, &sl);
            if (sa > -PAD_ALONG && sa < PAD_ALONG && sl > -PAD_SIDE && sl < PAD_SIDE) return g;
        }
    }
    return -1;
}
/* a standing domino in the pad's cell: the pad shows as set.  It is not a lay-time flag: it is read from the
 * standing dominoes every frame, so a pad whose domino is gone is open again. */
static int pad_has_domino(const gad_t *g) {
    for (int i = 0; i < ndom; i++) {
        const dom_t *d = &dom[i];
        if (d->state != 0 || d->route != g->route) continue;
        int ds = sdiff_r(g->route, d->s, g->s), dl = d->lat - g->lat;
        if (ds > -PAD_ALONG && ds < PAD_ALONG && dl > -PAD_SIDE && dl < PAD_SIDE) return 1;
        {
            int sl, sa = pad_cell_ds(g, d->x, d->z, &sl);
            if (sa > -PAD_ALONG && sa < PAD_ALONG && sl > -PAD_SIDE && sl < PAD_SIDE) return 1;
        }
    }
    return 0;
}
static void update_pads(void) {
    for (int g = 0; g < cp->ngad; g++) gad[g].armed = gad[g].fired ? 0 : pad_has_domino(&gad[g]);
}
/* character unlocks, as in the original: Bruce for beating the game, Pierre for County on every stage + beating it,
 * D-M-?0 for U.S. on every stage + beating it (deep dive §3).  The sequel's own rule: with Pierre and D-M-?0
 * unlocked (so all four of Mr. Domino, Miss Domino, Pierre and D-M-?0 are there) the chrome domino AIDOM and the
 * hidden stage 8 BATTLEFIELD open.  The rank checks look only at the seven campaign stages. */
#define CAMPAIGN_STAGES 7         /* stages 1-7; stage 8 (index 7) is the bonus BATTLEFIELD and needs no rank */
static int bonus_open(void) { return unlocked[3] && unlocked[4] && unlocked[5]; }
static void unlock_check(void) {
    if (!campaign_done) return;
    if (character == 0 || character == 1) unlocked[2] = 1;   /* Bruce answers only when Mr. or Miss Domino clears the campaign */
    int cty = 1, us = 1;
    for (int i = 0; i < CAMPAIGN_STAGES && i < NSTAGE; i++) { if (best_rank[i] < 2) cty = 0; if (best_rank[i] < 4) us = 0; }
    if (cty) unlocked[3] = 1;
    if (us) unlocked[4] = 1;
    if (unlocked[3] && unlocked[4]) unlocked[5] = 1;
}
/* the stage after s, or -1 for the ending: the campaign runs stages 1..6, then the Domino Factory (index 6); after
 * the factory the bonus BATTLEFIELD (index NSTAGE - 1) comes next when it is open, otherwise the ending; after the
 * BATTLEFIELD the ending comes. */
static int next_stage_after(int s) {
    if (s + 1 < NSTAGE - 1) return s + 1;
    if (s == NSTAGE - 2) return bonus_open() ? NSTAGE - 1 : -1;
    return -1;
}
/* leave the results screen: on to the next stage card, or the ending after the last stage (the bonus BATTLEFIELD
 * comes before the ending when it is open); the stage score joins the running total */
static void result_advance(void) {
    total += score;
    { int nxt = next_stage_after(stage);
      if (nxt >= 0) { load_stage(nxt); reset_level(); state = ST_CARD; timer = 0; }
      else { reset_level(); state = ST_ENDING; timer = 0; } }
}
/* the stage's intruder (jama) is one of the other heroes: an unlocked character that is not the one in play,
 * picked by stage number (with Mr. and Miss Domino unlocked the Quick Mart's intruder is Miss Domino) */
static int intruder_who(void) {
    int list[NCHAR], n = 0;
    for (int c = 0; c < NCHAR; c++) if (c != character && unlocked[c]) list[n++] = c;
    if (n == 0) return character == 0 ? 1 : 0;
    return list[(stage < 0 ? 0 : stage) % n];
}
/* the chain has ended: fallen dominoes are gone, standing ones (beyond a gap) stay for the next lap */
static void chain_end(void) {
    int w = 0;
    for (int i = 0; i < ndom; i++) if (dom[i].state != 2) dom[w++] = dom[i];
    ndom = w; chain_on = 0; chain_i = 0; chain_len = 0; chain_tricks = 0;
    if (cleared) {                              /* all required tricks are lit: this part is clear */
        int behind = 0; for (int i = 0; i < ndom; i++) if (dom[i].state == 0) behind++;
        score_add(2000 - behind * 10);                              /* clear bonus, less the dominoes left standing */
        if (part + 1 < STAGES[stage].nparts) {  /* a multi-part stage goes on to its next part at once */
            part++;
            start_part();
            state = ST_RUN; timer = 0; se_play(SE_CLEAR);
        } else {
            int jing = SE_CLEAR;
            if (!attract) {                     /* the attract demo does not touch best scores, ranks or unlocks */
                if (score > stage_best[stage]) { stage_best[stage] = score; name_new = 1; }
                if (stage_best[stage] > best) best = stage_best[stage];
                offer_ta = 1;                   /* clearing any stage earns TIME ATTACK */
                clear_rank = rank_for(stage, score);
                clear_rank_was = best_rank[stage];
                if (clear_rank > best_rank[stage]) best_rank[stage] = clear_rank;
                if (stage == NSTAGE - 2) { campaign_done = 1; unlock_check(); }   /* the factory is down: the campaign is beaten */
                if (time_attack) {              /* TIME ATTACK keeps the clock, not the high-score name */
                    ta_new = 0;
                    if (ta_t > 0 && (ta_best[stage] == 0 || ta_t < ta_best[stage])) { ta_best[stage] = ta_t; ta_new = 1; }
                    name_new = 0;
                }
                if (clear_rank > clear_rank_was && clear_rank_was >= 0) jing = SE_RANK;   /* a new best rank gets its own jingle */
            }
            state = ST_RESULT; timer = 0; se_play(jing);
        }
    } else { state = ST_RUN; timer = 0; }   /* run_intro_t is past its start beat: READY/GO do not replay here */
}
/* a domino that marks a chain spot: it arms a trick switch (one of the flashing place tiles) or it stands on a
 * hint tile.  The original's chain runs switch -> hint -> switch; the trick cutscene reaction and a gap link
 * both carry the chain to the next standing marked domino. */
/* the hint tile under a domino: same s/lat reach as the pure route test, or the same board cell (a diagonal
 * corner cell holds two 100-unit s rows, so a domino and its hint tile can sit in one cell with s values up to
 * 100 apart) */
static int hint_at_dom(const dom_t *d) {
    int i = hint_at(d->route, d->s, d->lat);
    if (i >= 0) return i;
    for (i = 0; i < cp->ntile; i++) if (tiles[i].kind == TK_HINT && tiles[i].route == d->route) {
        int tx, tz, ta;
        board_cell_r(tiles[i].route, tiles[i].s, tiles[i].lat, &tx, &tz, &ta);
        if (d->x == tx && d->z == tz) return i;
    }
    return -1;
}
static int dom_marked(const dom_t *d) {
    return d->trick >= 0 || trick_at(d) >= 0 || hint_at_dom(d) >= 0;
}
/* a gap between two neighbouring laid dominoes stops the chain.  The distance is the run distance between the two
 * lays (dom[].uw), not the straight line across the floor and not the route cell: at fast speed the laying rule
 * skips a cell now and then and the walker may change lane or take a branch at the same time, and that is still
 * one line.  dom[].uw is the world odometer (run_w16) when the domino was laid, so it stays in order across a
 * branch join and under the stage 6 tile moves, and it is not compressed by the corner chamfer. */
static int dom_gap(const dom_t *a, const dom_t *b) {
    return b->uw - a->uw > MAXGAP * 16;   /* run distance in the world (16ths), not in corner-compressed s */
}
/* the next standing marked domino after domino `from`, in the order the player laid them.  A cutscene reaction
 * or a hint tile lands there; -1 when no marked domino is still standing ahead. */
static int chain_link(int from) {
    for (int j = from + 1; j < ndom; j++)   /* a domino the chain has not reached yet (even one already flat in a knocked row) */
        if (!dom[j].hit && dom_marked(&dom[j])) return j;
    return -1;
}
/* the chain reaction topples the standing dominoes it skips over on its way to the next marked spot */
static void knock_between(int from, int to) {
    for (int j = from + 1; j < to; j++) if (dom[j].state == 0) {
        dom[j].state = 1; dom[j].hit = 1; chain_len++;
        score_add(10 + (chain_len > 60 ? 60 : chain_len));
    }
}
/* the trick cutscene ends (or is skipped): the view returns to Dom, the value pops up, and the chain carries
 * on at once.  The reaction knocks the skipped dominoes flat and hands the chain to the next marked spot; the
 * next row falls in the normal view (no fake second shot and no pause for the popup). */
static void cut_finish(void) {
    /* the original pays the trick and pops its value when the cutscene ends and the view is back on the course */
    if (cut_pay > 0) { score_add(cut_pay); cut_pay = 0; }
    pop_t = POP_TIME;
    if (cut_link >= 0 && cut_link < ndom) {
        knock_between(cut_from, cut_link);
        chain_i = cut_link;
    }
    cut_link = -1;
    chase_yaw = -1;                                  /* the view returns behind Dom on the pad */
    state = ST_CHAIN; timer = 0;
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
        if (d->state == 0 || !d->hit) {                           /* the chain head: score it once */
            if (d->state == 0) d->state = 1;
            d->hit = 1; chain_len++; se_play(SE_CHAIN0 + ((chain_len >> 1) > 15 ? 15 : (chain_len >> 1)));   /* the chain climbs the scale */
            score_add(10 + (chain_len > 60 ? 60 : chain_len));        /* domino power gauge: a longer run scores more a piece */
        }
        { int gi = d->trick >= 0 ? d->trick : trick_at(d);
          /* the original fires the event when the falling cell reaches its threshold, not when the chain first
           * touches the pad: the domino leans for FALL_NEXT frames, then the gadget reacts and the camera goes in */
          if (gi >= 0 && !gad[gi].fired && d->tilt >= FALL_NEXT) {
                gad_t *g = &gad[gi]; g->fired = 1; g->t = 0; tricks++; chain_tricks++;
                if (g->required) req_done++;
                /* the original's pad payout (overlay stubs at 0x800c2034: "j common; addiu s1,K"): the trick's own
                 * value K is doubled when the run is in FAST mode (0x800a5248 != 0), times its link in the chain, and
                 * paid when the cutscene ends with "K" or "KXlink" popping up over the pad. */
                { int base = g->val * (speed_sel ? 2 : 1);
                  cut_pay = base * chain_tricks;
                  pop_bonus = base; pop_mul = chain_tricks; pop_t = 0; }
                { int ppx, ppz, ppa; track_pos_r(g->route, g->s, g->lat, &ppx, &ppz, &ppa);
                  pop_x = ppx; pop_y = ground_y_r(g->route, g->s, g->lat) + 210; pop_z = ppz; }
                supply += (character == NCHAR - 1) ? g->refund / 2 : g->refund;   /* each trick gives its own refund; AIDOM gets half */
                if (req_done >= cp->need) cleared = 1;
                cut_g = gi; cut_t = 0; cut_from = chain_i; cut_link = chain_link(chain_i);
                state = ST_CUT; timer = 0;                            /* the gadget reacts in its own cutscene */
                se_play(SE_TRICK);
                return;
          } }
        if (d->tilt >= FALL_NEXT) {
            if (chain_i + 1 < ndom) {
                dom_t *n = &dom[chain_i + 1];
                if (dom_gap(d, n)) {
                    /* a gap stops the chain - unless a marked domino (a flashing switch pad or a hint tile) is
                     * still standing ahead: the reaction carries the chain across to it */
                    int link = chain_link(chain_i);
                    if (link >= 0) { knock_between(chain_i, link); chain_i = link; }
                    else done = 1;
                } else chain_i++;
            } else done = 1;
        }
    }
    if (done) {
        int falling = 0; for (int i = 0; i < ndom; i++) if (dom[i].state == 1) { falling = 1; break; }
        if (!falling) chain_end();
    }
}
/* the stage 6 tile motions, decoded from the overlay handlers: kind 6 jump (0x800ccd48/0x800cce68), kind 7
 * drop (0x800cd170/0x800cd1b4) and kind 8 drain (0x800cda20/0x800cda94).  They stall the controls and move the
 * walker without the normal run update. */
static void start_tile_fx(int i, int ps, int lat0) {
    tile_t *t = &tiles[i];
    if (t->kind == TK_JUMP) {                  /* 500..1500 world units, 100*f3/30 frames, lift f3*32 */
        int x0, z0, a0, x1, z1, a1;
        track_pos_r(route, ps, lat0, &x0, &z0, &a0);
        track_pos_r(route, t->to_s, t->to_lat, &x1, &z1, &a1);
        int dx = x1 - x0; if (dx < 0) dx = -dx;
        int dz = z1 - z0; if (dz < 0) dz = -dz;
        int d = dx > dz ? dx : dz;
        int f3 = (d + 50) / 100; if (f3 < 1) f3 = 1;
        int ds = t->to_s - ps; if (ds <= 0) ds += cp->len;
        fx_ds = ds; fx_us0 = ps16; fx_l0 = lat0; fx_l1 = t->to_lat; fx_s1 = t->to_s;
        fx_y0 = py; fx_lift = f3 * 32; fx_dur = 100 * f3 / 30; if (fx_dur < 1) fx_dur = 1;
        fx_t = 0; tilefx = 1;
    } else if (t->kind == TK_DROP) {           /* kind 7: 6 frames slide, 8 wait, 16 fall with cosine ease */
        int ds = t->to_s - ps; if (ds < 0) ds = 0;
        fx_ds = ds; fx_us0 = ps16; fx_l0 = lat0; fx_l1 = t->to_lat; fx_s1 = t->to_s;
        fx_y0 = py; fx_y1 = ground_y_r(route, t->to_s, t->to_lat);
        fx_t = 0; tilefx = 2;
    } else {                                    /* kind 8: 20 frames to the centre, then 60 frames climb 400 */
        fx_l0 = lat0; fx_l1 = t->to_lat; fx_y0 = py;
        fx_t = 0; tilefx = 3;
    }
}
static void update_tile_fx(void) {
    fx_t++;
    if (tilefx == 1) {
        if (fx_t >= fx_dur) {
            ps16 = fx_us0 + (fx_ds << 4); plat = fx_l1; py = ground_y_r(route, fx_s1, fx_l1);
            run_w16 += fx_ds << 4;                 /* the jump covers fx_ds of course: the world odometer moves too */
            tilefx = 0; return;
        }
        ps16 = fx_us0 + (((fx_ds << 4) * fx_t) / fx_dur);
        plat = fx_l0 + ((fx_l1 - fx_l0) * fx_t) / fx_dur;
        int ang = (fx_t << 11) / fx_dur;
        py = fx_y0 + ((fx_lift * SIN(ang)) >> 12);
    } else if (tilefx == 2) {
        if (fx_t <= DROP_SLIDE) {
            ps16 = fx_us0 + (((fx_ds << 4) * fx_t) / DROP_SLIDE);
            plat = fx_l0 + ((fx_l1 - fx_l0) * fx_t) / DROP_SLIDE;
            py = fx_y0;
        } else if (fx_t <= DROP_SLIDE + DROP_WAIT) {
            ps16 = fx_us0 + (fx_ds << 4); plat = fx_l1; py = fx_y0;
        } else if (fx_t <= DROP_SLIDE + DROP_WAIT + DROP_FALL) {
            int k = fx_t - DROP_SLIDE - DROP_WAIT - 1;
            ps16 = fx_us0 + (fx_ds << 4); plat = fx_l1;
            py = fx_y1 + (((fx_y0 - fx_y1) * COS(k * 64)) >> 12);
        } else {
            ps16 = fx_us0 + (fx_ds << 4); plat = fx_l1; py = fx_y1;
            run_w16 += fx_ds << 4;                 /* the drop covers fx_ds of course: the world odometer moves too */
            tilefx = 0;
        }
    } else if (tilefx == 3) {
        if (fx_t <= DRAIN_MOVE) {
            plat = fx_l0 + ((fx_l1 - fx_l0) * fx_t) / DRAIN_MOVE;
            py = fx_y0;
        } else if (fx_t <= DRAIN_MOVE + DRAIN_RISE) {
            int k = fx_t - DRAIN_MOVE;
            plat = fx_l1; py = fx_y0 + DRAIN_LIFT * k / DRAIN_RISE;
        } else {
            tilefx = 0; plat = fx_l1; py = fx_y0 + DRAIN_LIFT;
            if (part + 1 < STAGES[stage].nparts) {
                part++; start_part(); state = ST_RUN; timer = 0; se_play(SE_CLEAR);
            }
        }
    }
}
static void update_run(void) {
    const int L = cp->len;
    if (tilefx) { update_tile_fx(); return; }
    if (stall_t > 0) { stall_t--; return; }     /* stood still on a stall tile (original kind 3) */
    int reeling = reel_t > 0; if (reeling) reel_t--;   /* stumbled into the intruder: he reels, keeps running, cannot steer or lay */
    static const int spd_mul[NCHAR] = {100, 100, 108, 85, 120, 125};   /* character speed: Mr/Miss, Bruce +8%, Pierre -15%, D-M-?0 +20%, AIDOM +25% */
    /* the sequel's own stage rule: which zone is under Dom (spatial rules) or which timer window is open */
    int mps = main_s(PS);
    int inzone = 0, lift = 0;
    if (route == 0 && cp->rlen > 0 && cp->rule != RULE_NONE) {
        int ds = mps - cp->rs; if (ds < 0) ds += L;
        inzone = ds >= 0 && ds < cp->rlen;
        if (inzone && cp->rule == RULE_LIFT) {
            int edge = 420;
            if (ds < edge) lift = 200 * ds / edge;
            else if (ds > cp->rlen - edge) lift = 200 * (cp->rlen - ds) / edge;
            else lift = 200;                        /* the shelf plateau carries Dom 200 units up */
            if (lift < 0) lift = 0;
        }
    }
    int rule_now = 0;
    if (cp->rule == RULE_FREEZER && inzone) rule_now = 1;
    else if (cp->rule == RULE_LIFT && inzone) rule_now = 2;
    else if (cp->rule == RULE_SPILL && inzone) rule_now = 3;
    else if (cp->rule == RULE_CONVEYOR && inzone) rule_now = 4;
    else if (cp->rule == RULE_MIRROR) { if ((frame_no / 300) & 1) rule_now = 5; }
    else if (cp->rule == RULE_TIDE && cp->rlen > 0 && (frame_no % cp->rlen) < 120) rule_now = 6;
    else if (cp->rule == RULE_TIMETABLE && cp->rlen > 0 && (frame_no % cp->rlen) < cp->rlen / 3) rule_now = 7;
    else if (cp->rule == RULE_PLAYROOM && cp->rlen > 0 && (frame_no % cp->rlen) < 60) rule_now = 8;
    last_rule_msg = rule_now;
    int spd = speed_sel ? SPD_FAST : SPD_SLOW;              /* 16ths of a unit per frame */
    if (speed_up_held()) spd = SPD_FAST; if (slow_down_held()) spd = SPD_SLOW;
    spd = spd * spd_mul[character >= 0 && character < NCHAR ? character : 0] / 100;
    int accel_t = fast_t;                                    /* accel-tile ticks left at the start of the frame: 40 frames pay 20 ticks of 3 = 60 (the original's 0x800b2e98 = 20) */
    if (slow_t > 0) { slow_t--; if (!speed_up_held()) spd = SPD_DECEL; }
    else if (fast_t > 0) { fast_t--; if (!slow_down_held()) spd = SPD_FAST; }
    if (drag_t > 0) { drag_t--; spd = spd * DRAG_PCT / 100; }   /* drag tile: 30% of the speed for a moment */
    if (cp->rule == RULE_FREEZER && rule_now == 1) spd = spd * 60 / 100;     /* cold lane: slow and tiring */
    if (cp->rule == RULE_TIDE && rule_now == 6) spd = spd * 80 / 100;         /* high tide: wading */
    if (cp->rule == RULE_CONVEYOR && rule_now == 4) spd = spd * 125 / 100;    /* conveyor: faster floor */
    if (lift > 0) spd = spd * 115 / 100;                                     /* lift shelf: climbing */
    int old_s = cur_s(PS);
    run_w16 += spd;                                     /* world run distance: spd is the real world speed */
    ps16 += spd * track_speed_scale_r(route, old_s, plat) / 4096;   /* corner chamfer: s speeds up/slows to keep the world speed */
    if (route == 0) {                                  /* at a fork, a lane on the branch side takes the branch */
        int ns = main_s(PS), adv = ns - old_s; if (adv < 0) adv += L;
        for (int k = 0; k < cp->nbr; k++) {
            const br_t *b = &cp->br[k];
            if (plat * b->side <= FORK_SIDE) continue;
            int df = b->fork_s - old_s; if (df < 0) df += L;
            if (df <= adv) {
                int over = adv - df; if (over > b->len) over = b->len;
                route = k + 1; fork_us = PS - over;
                break;
            }
        }
    } else {                                           /* the branch ends: back onto the main loop at its join */
        const br_t *b = cur_br();
        int ls = PS - fork_us;
        if (b && ls >= b->len) {
            int over = ls - b->len;
            phase0 = PS - (b->join_s + over);
            route = 0; fork_us = 0;
        }
    }
    int ps = cur_s(PS);
    int lm = cp->lane > 0 && cp->lane < LAT_MAX ? cp->lane : LANE_DEF;
    if (reeling) {                                /* reeled by the intruder: no steering, shoved into the lane beside it */
        int d = reel_lat - plat;
        if (d > SHOVE_STEP) plat += SHOVE_STEP; else if (d < -SHOVE_STEP) plat -= SHOVE_STEP; else plat = reel_lat;
    } else if (cp->rule == RULE_SPILL && rule_now == 3) {
        /* kitchen spill: slippery steering - sideways speed builds up while steering and coasts when released */
        if (steer_left_held()) lat_v -= 3; else if (steer_right_held()) lat_v += 3;
        if (lat_v > 14) lat_v = 14; if (lat_v < -14) lat_v = -14;
        if (!steer_left_held() && !steer_right_held()) { if (lat_v > 0) lat_v--; else if (lat_v < 0) lat_v++; }
        plat += lat_v;
    } else if (cp->rule == RULE_TIDE && rule_now == 6) {
        /* high tide: the water pushes Dom back toward the centre lane; steering has no bite */
        if (plat > 10) plat -= 10; else if (plat < -10) plat += 10; else plat = 0;
        lat_v = 0;
    } else {
        int sl = steer_left_held(), sr = steer_right_held();
        if (cp->rule == RULE_MIRROR && rule_now == 5) { int tmp = sl; sl = sr; sr = tmp; }   /* mirrored arcade screen */
        if (sl) plat -= 7; if (sr) plat += 7;   /* +lat is screen RIGHT: LEFT takes Dom left */
        lat_v = 0;
    }
    if (plat > lm) plat = lm; if (plat < -lm) plat = -lm;
    if (cp->rule == RULE_PLAYROOM && cp->rlen > 0 && (frame_no % cp->rlen) == 0 && route == 0 && !reeling) {
        /* play-room toy volley: a toy dart sweeps one lane; a hit only rebounds Dom into the next lane */
        int dl = ((frame_no / cp->rlen) & 1) ? 100 : -100;
        if (plat > dl - 130 && plat < dl + 130) {
            reel_t = 30; reel_lat = plat < dl ? dl - 200 : dl + 200;
            if (reel_lat > lm) reel_lat = lm; if (reel_lat < -lm) reel_lat = -lm;
            if (!attract) se_play(SE_BUMP);
        }
    }
    /* the intruder patrols its stretch of main lane; running into it makes Dom reel and shoves him into the lane
     * beside it (the original's hit: no death, no block, the line being laid breaks) */
    if (route == 0) {
        const obs_def_t *od = &cp->obs;
        int cell = ps / 200;                                  /* Dom's board cell coordinate (200-unit cells) */
        if (cell != obs_cell) { obs_cell = cell; obs_newcell = 1; }
        if (!obs_active) {
            if (ps >= 200) { obs_active = 1; obs_walk = 1; obs_step = 0; obs_newcell = 0; obs_dir = -1; }
        } else if (obs_walk) {
            obs_step++;
            if ((obs_step & 1) == 0) obs_pos14 += obs_dir * OBS_STEP14;
            if (cp->rule == RULE_TIMETABLE && cp->rlen > 0 && (frame_no % cp->rlen) < cp->rlen / 3) obs_pos14 += obs_dir * OBS_STEP14;   /* express due */
            if (obs_step >= 14) { obs_walk = 0; obs_hold = 0; }
        } else if (++obs_hold >= 16 && obs_newcell) {
            obs_newcell = 0; obs_hold = 0; obs_walk = 1; obs_step = 0;
            if (obs_dir < 0 && obs_pos14 <= od->lo * 14) obs_dir = 1;
            else if (obs_dir > 0 && obs_pos14 >= od->hi * 14) obs_dir = -1;
        }
        { int os = wrap_r(0, (obs_pos14 + 7) / 14), dl = plat - od->lat, ds = sdiff_r(0, ps, os);
          if (!reeling && ds > -OBS_HIT && ds < OBS_HIT && dl > -OBS_HIT && dl < OBS_HIT) {
              /* the free lane beside the intruder's: the one further from it, ties away from Dom's side */
              int ca = cell_lat(od->lat - CELL), cb = cell_lat(od->lat + CELL), nl;
              if (ca < -lm) ca = -lm; if (cb > lm) cb = lm;
              int da = od->lat - ca; if (da < 0) da = -da;
              int db = cb - od->lat; if (db < 0) db = -db;
              if (da > db) nl = ca; else if (db > da) nl = cb; else nl = plat < od->lat ? ca : cb;
              if (nl > lm) nl = lm; if (nl < -lm) nl = -lm;
              reel_t = REEL_LEN; reel_lat = nl; se_play(SE_BUMP);
          } }
    }
    /* the original's speed score (measured on the disc, stage 1): holding UP earns 1 point every 2 frames, holding
     * DOWN loses 1 every 2 frames, and at normal speed the score does not change.  The accel and decel floor tiles
     * put him in the same fast or slow state.  The SLOW/FAST start choice and a character's own speed trait do not
     * change the score by themselves (the FAST start only has a shorter day). */
    { int fastq = speed_up_held() || accel_t > 0;
      int slowq = !fastq && (slow_down_held() || slow_t > 0);
      if (fastq || slowq) { if (++pt_speed >= 2) { pt_speed = 0; score_add(fastq ? (accel_t > 0 ? 3 : 1) : -1); } }   /* an accel tile pays 3 a step */
      else pt_speed = 0; }
    /* a face button held lays dominoes behind him (all four unless BUTTON ASSIGN picked one); not while he reels */
    if (lay_held() && !reeling) {
        /* holding the lay button puts one domino in every 100-unit floor cell, in the walker's own lane column
         * right behind him, at any speed.  There is no frame throttle: when running fast the cell changes about
         * every 6 frames and every cell still gets its domino, so the row never skips a tile. */
        int rl = rail_lat(plat), cs = cell_s(ps), place = 1;
        if (cp->rule == RULE_CONVEYOR && rule_now == 4) cs = wrap_r(route, cs + CELL);   /* the belt carries a new domino one cell on */
        int nx, nz, na; board_cell_r(route, cs, rl, &nx, &nz, &na);
        if (ndom && dom[ndom - 1].route == route && dom[ndom - 1].lat == rl && dom[ndom - 1].s == (short)cs) place = 0;
        /* on a rounded loop two s values can share a board cell near the wrap: one domino per cell */
        if (place && ndom && dom[ndom - 1].route == route && dom[ndom - 1].x == nx && dom[ndom - 1].z == nz) place = 0;
        if (place) place_cell(cs, rl);
    }
    if (++ptick >= 3) { ptick = 0; pframe++; }
    /* floor tiles */
    int on_drag = 0;
    for (int i = 0; i < cp->ntile; i++) {
        if (tiles[i].route != route) continue;
        int ds = sdiff_r(route, ps, tiles[i].s), dl = plat - tiles[i].lat;
        if (ds <= -TILE_LONG || ds >= TILE_LONG || dl <= -TILE_SIDE || dl >= TILE_SIDE) continue;
        switch (tiles[i].kind) {
        case TK_RECOVER: if (!tiles[i].used) { tiles[i].used = 1; stam = day_max(); stam_acc = 0; tile_hit_t[i] = 18;
            if (!attract) { banner_set("STAMINA FULL!", 120, 236, 140, 50); se_play(SE_OK); } } break;
        case TK_RESET: if (reset_cool == 0) {
            ndom = 0; chain_len = 0; tricks = 0; req_done = 0; cleared = 0; reset_cool = 90; tile_hit_t[i] = 24;
            for (int g = 0; g < cp->ngad; g++) { gad[g].armed = 0; gad[g].dom_i = -1; gad[g].fired = 0; gad[g].t = 0; }
            if (!attract) { banner_set("LINE RESET!", 250, 130, 210, 60); se_play(SE_FAIL); }
        } break;
        case TK_ACCEL: if (fast_t == 0 && slow_t == 0) { fast_t = ACCEL_TIME; tile_hit_t[i] = 18; if (!attract) { banner_set("SPEED UP!", 120, 200, 255, 40); se_play(SE_OK); } } break;   /* accel tile: the original's short forced fast burst; the +3 a tick is the whole score */
        case TK_DECEL: if (slow_t == 0 && fast_t == 0) { slow_t = TILE_TIME; tile_hit_t[i] = 18; if (!attract) { banner_set("SLOW DOWN!", 255, 176, 80, 45); se_play(SE_OK); } } break;
        case TK_DRAG: on_drag = 1; if (!drag_hold) drag_t = DRAG_TIME; break;
        case TK_STALL: if (stall_cool == 0) { stall_t = STALL_TIME; stall_cool = STALL_TIME + STALL_COOL; } break;
        case TK_GOAL: break;                     /* the original's lap end: a marker, our lap end is the domino bump */
        case TK_JUMP: if (!tilefx) start_tile_fx(i, ps, plat); break;
        case TK_DROP: if (!tilefx) start_tile_fx(i, ps, plat); break;
        case TK_DRAIN: if (!tilefx) start_tile_fx(i, ps, plat); break;
        }
    }
    drag_hold = on_drag;
    if (reset_cool > 0) reset_cool--;
    if (bump_hint_cool > 0) bump_hint_cool--;
    if (stall_cool > 0) stall_cool--;
    /* stamina drains while he runs; zero is GAME OVER.  Each character has his or her own breath (per 100 frames). */
    if (character != NCHAR - 1) {                 /* AIDOM never tires: his day gauge never drains */
        static const int stam_mul[NCHAR] = {100, 105, 95, 150, 90, 80};
        stam_acc += stam_mul[character >= 0 && character < NCHAR ? character : 0];
        if (rule_now == 1) stam_acc += 100;       /* the freezer cold lane drains twice as fast */
        while (stam_acc >= 100) { stam_acc -= 100; if (stam > 0) stam--; }
    }
    if (!hurry_done && stam <= HURRY_UP && stam > 0) { hurry_done = 1; if (!attract) se_play(SE_HURRY); }   /* HURRY UP cue */
    if (stam <= 0) { state = ST_FAIL; fail_reason = 1; timer = 0; fail_sel = 0; se_play(SE_FAIL); return; }
    if (supply <= 0 && ndom == 0 && !cleared) { state = ST_FAIL; fail_reason = 2; timer = 0; fail_sel = 0; se_play(SE_FAIL); return; }
    update_pads();
    /* a full lap back to the first standing domino: he must be back at its spot on its route and in its lane to
     * bump it, then the line falls.  The check uses the first domino's own route and position, not a fixed main-loop
     * length: a branch can be shorter or longer than the main arc it replaces, and following it still brings Dom
     * round to the first domino on the next lap. */
    if (ndom > 0 && dom[0].state == 0 && PS - dom[0].us >= L / 2 && route == dom[0].route) {
        /* distance along the course from the first domino's board cell to Dom, measured in the world (one cell
         * along a diagonal corner is 200 s units at the centre lane, so an s compare would fire a cell early) */
        int wx, wz, wa; track_pos(ps, plat, &wx, &wz, &wa);
        int bx = wx - dom[0].x, bz = wz - dom[0].z;
        int ds = (bx * COS(wa) + bz * SIN(wa)) >> 12; if (ds < 0) ds = -ds;        /* along the course */
        int dc = (bx * SIN(wa) - bz * COS(wa)) >> 12; if (dc < 0) dc = -dc;        /* across: rejects another leg or loop side */
        int dl = plat - dom[0].lat; if (dl < 0) dl = -dl;
        if (ds <= BUMP_ALONG && dc <= BUMP_LAT && dl <= BUMP_LAT) {
            chain_on = 1; chain_i = 0; chain_len = 0; chain_tricks = 0; cut_pay = 0; state = ST_CHAIN; timer = 0;
            se_play(SE_BUMP);
        } else if (ds <= 90 && dc <= 400 && dl > BUMP_LAT && bump_hint_cool == 0) {
            /* he came round to the first domino in another lane: say what to do (this pass does not bump the line) */
            bump_hint_cool = 200; if (!attract) banner_set("STEER INTO THE LINE!", 255, 226, 90, 60);
        }
    }
    for (int g = 0; g < cp->ngad; g++) if (gad[g].fired) gad[g].t++;
    int x, z, a; track_pos(ps, plat, &x, &z, &a);
    int ty = ground_y(ps, plat) + lift; py += (ty - py) / 3;
    /* back to the camera, smile forward */
    int want = (1024 - a) & 4095;
    int diff = ((want - pyaw + 2048) & 4095) - 2048; pyaw = (pyaw + diff / 3) & 4095;
}

/* ---------------------------------------------------------------- original-style front end: block letters, tiles, mat */
/* is there room in this frame's packet buffer for n more bytes? */
static inline int room(int n) { return nextpri + n < pktend; }
/* 2D tiles are collected and added to the ordering table in reverse: the first one drawn is the first one
   added to the bucket, so the first call ends up at the bottom and the last call on top. */
#define MAXUI 4500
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
/* a crisp 2D flat-tile sprite packed by tools/make_hero_sprite.py (from the real playable Mr. Domino model
 * render): uint16 count, then count records of 8 bytes (x, y, w, h, r, g, b, pad).  Drawn in call order like
 * rect(), so the first tile is at the bottom. */
static void draw_spr(const uint8_t *bin, int ox, int oy) {
    int n = bin[0] | (bin[1] << 8);
    for (int i = 0; i < n; i++) {
        const uint8_t *p = bin + 2 + i * 8;
        ui_tile(ox + p[0], oy + p[1], p[2], p[3], p[4], p[5], p[6], 0);
    }
}
/* B1: textured glyph quads from the font atlas (tpage 15, VRAM (960, 0)); the CLUTs at (784, 482) give 8 colours */
#define FONT_TPAGE 15
#define FONT_CLUT(col) ((FONT_CLUT_Y << 6) | ((FONT_CLUT_X / 16) + (col)))
static int font_col(int r, int g, int b) {
    static const uint8_t FC[8][3] = {
        {250, 248, 240}, {255, 222, 80}, {246, 86, 76}, {120, 230, 130}, {110, 156, 250}, {120, 214, 250}, {250, 120, 190}, {150, 156, 176} };
    int best = 0, bd = 1 << 30;
    for (int i = 0; i < 8; i++) {
        int dr = r - FC[i][0], dg = g - FC[i][1], db = b - FC[i][2], d = dr * dr + dg * dg + db * db;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
static void ui_font(int x, int y, int w, int h, int u, int v, int uw, int vh, int col) {
    if (w <= 0 || h <= 0 || nui >= MAXUI || !room(sizeof(POLY_FT4))) return;
    POLY_FT4 *p = (POLY_FT4 *)nextpri; setPolyFT4(p);
    /* the UV fields are 8-bit: a cell that ends at texel 256 (the last column / last row of the 256x256 page) must
     * stop at 255, or u+uw wraps to 0 and the quad samples the whole page backwards */
    int u1 = u + uw; if (u1 > 255) u1 = 255;
    int v1 = v + vh; if (v1 > 255) v1 = 255;
    setXY4(p, x, y, x + w, y, x, y + h, x + w, y + h);
    setUV4(p, u, v, u1, v, u, v1, u1, v1);
    p->tpage = FONT_TPAGE; p->clut = FONT_CLUT(col);
    setRGB0(p, 128, 128, 128);
    nextpri += sizeof(POLY_FT4); ui_p[nui++] = (TILE *)p;
}
static const uint8_t GFONT[43][7] = {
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
    {4,4,8,0,0,0,0}, {1,1,2,2,4,8,8}
};
static const char GFONT_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?-:'/";
static int glyph_index(char c) {
    if (c == ' ') return -1;              /* a space is no glyph: strchr would find the end of the table */
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    const char *p = strchr(GFONT_CHARS, c);
    return p ? (int)(p - GFONT_CHARS) : -1;
}
/* B1: body text is now a textured glyph from the atlas's small italic face (rows at y 64..112); pass 0 is unused
 * because the dark outline is baked into the atlas */
static void big_glyph(int x, int y, int sc, int gi, int pass, int r, int g, int b) {
    if (pass == 0 || gi < 0) return;
    ui_font(x - sc, y - sc, 8 * sc, 8 * sc, (gi & 15) * 16, 64 + (gi >> 4) * 16, 16, 16, font_col(r, g, b));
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
/* the original's front-end lettering: heavy slightly italic "bubble" letters with a thick outline, a drop shadow,
 * a bright top row and a darker bottom row, built from the same 5x7 glyphs so every screen keeps its words */
static int bub_w(const char *s, int sc) { return (int)strlen(s) * 7 * sc + sc; }
/* B1: heading bubble letters are textured glyphs from the atlas's heavy rounded italic face (rows at y 0..60) */
static void bub_glyph(int x, int y, int sc, int gi, int pass, int r, int g, int b) {
    if (pass == 0 || gi < 0) return;
    ui_font(x - sc, y - sc, 8 * sc, 10 * sc, (gi & 15) * 16, (gi >> 4) * 20, 16, 20, font_col(r, g, b));
}
static int bub_text(int x, int y, int sc, const char *s, int r, int g, int b) {
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0, cx = x; s[i]; i++, cx += 7 * sc) {
            int gi = glyph_index(s[i]); if (gi >= 0) bub_glyph(cx, y, sc, gi, pass, r, g, b);
        }
    return x + bub_w(s, sc);
}
static void bub_text_c(int y, int sc, const char *s, int r, int g, int b) {
    bub_text((SW - bub_w(s, sc)) / 2, y, sc, s, r, g, b);
}
/* small italic lowercase for the HUD word "points" (the original prints it in small italic lower case) */
static const uint8_t LG[6][7] = {
    {0,0,30,17,30,16,16}, {0,0,14,17,17,17,14}, {4,0,12,4,4,4,14},
    {0,0,22,21,17,17,17}, {8,8,28,8,8,8,6}, {0,0,15,16,14,1,30}
};
static const char LG_CHARS[] = "points";
static int lower_w(const char *s, int sc) { return (int)strlen(s) * (5 * sc + 1) - 1; }
static void lower_text(int x, int y, int sc, const char *s, int r, int g, int b) {
    for (int i = 0; s[i]; i++) {
        const char *p = strchr(LG_CHARS, s[i]); if (!p) continue;
        int gi = (int)(p - LG_CHARS), bx = x + i * (5 * sc + 1);
        for (int ry = 0; ry < 7; ry++) {
            int rx = 0, sh = ((6 - ry) * sc) / 2;
            while (rx < 5) {
                while (rx < 5 && !(LG[gi][ry] & (16 >> rx))) rx++;
                int st = rx; while (rx < 5 && (LG[gi][ry] & (16 >> rx))) rx++;
                if (rx > st) {
                    rect(bx + st * sc + sh + 1, y + ry * sc + 1, (rx - st) * sc, sc, 18, 14, 24);
                    rect(bx + st * sc + sh, y + ry * sc, (rx - st) * sc, sc, r, g, b);
                }
            }
        }
    }
}
/* round controller button glyphs for the bottom hint line: ^ triangle, * cross, # square, @ circle */
static void btn_sym(int x, int y, int kind, int r, int g, int b) {
    if (kind == 0) {                    /* triangle */
        rect(x + 3, y, 3, 2, r, g, b);
        for (int i = 0; i < 4; i++) { rect(x + 3 - i, y + 2 + i * 2, 2, 2, r, g, b); rect(x + 4 + i, y + 2 + i * 2, 2, 2, r, g, b); }
        rect(x, y + 8, 9, 2, r, g, b);
    } else if (kind == 1) {             /* cross */
        for (int i = 0; i < 5; i++) { rect(x + i * 2, y + i * 2, 2, 2, r, g, b); rect(x + 8 - i * 2, y + i * 2, 2, 2, r, g, b); }
    } else if (kind == 2) {             /* square */
        rect(x, y, 9, 2, r, g, b); rect(x, y + 8, 9, 2, r, g, b); rect(x, y, 2, 10, r, g, b); rect(x + 7, y, 2, 10, r, g, b);
    } else {                            /* circle */
        rect(x + 2, y, 5, 2, r, g, b); rect(x + 2, y + 8, 5, 2, r, g, b);
        rect(x, y + 2, 2, 6, r, g, b); rect(x + 7, y + 2, 2, 6, r, g, b);
        rect(x + 1, y + 1, 1, 1, r, g, b); rect(x + 7, y + 1, 1, 1, r, g, b); rect(x + 1, y + 8, 1, 1, r, g, b); rect(x + 7, y + 8, 1, 1, r, g, b);
    }
}
/* the bottom hint line keeps the original's crisp 5x7 pixel letters (B1: the 5x7 face stays for small body text;
 * the 8 px atlas body glyphs need a 6 px pitch and would crowd each other at hint size) */
static void hint_glyph(int x, int y, int gi, int pass, int r, int g, int b) {
    int ox = pass ? 0 : 1, oy = pass ? 0 : 1;
    for (int ry = 0; ry < 7; ry++) {
        int rx = 0;
        while (rx < 5) {
            while (rx < 5 && !(GFONT[gi][ry] & (16 >> rx))) rx++;
            int st = rx; while (rx < 5 && (GFONT[gi][ry] & (16 >> rx))) rx++;
            if (rx > st) rect(x + st + ox, y + ry + oy, rx - st, 1, r, g, b);
        }
    }
}
static void glyph_hint(int y, int r, int g, int b, const char *s) {
    int w = 0;
    for (const char *p = s; *p; p++) w += (*p == '^' || *p == '*' || *p == '#' || *p == '@') ? 13 : 6;
    int x0 = (SW - w) / 2;
    for (int pass = 0; pass < 2; pass++) {
        int x = x0;                               /* each pass walks the line from the left again */
        for (const char *p = s; *p; p++) {
            if (*p == '^' || *p == '*' || *p == '#' || *p == '@') {
                int kind = *p == '^' ? 0 : *p == '*' ? 1 : *p == '#' ? 2 : 3;
                if (pass == 0) btn_sym(x + 1, y + 1, kind, 18, 14, 24);
                else btn_sym(x, y, kind, r, g, b);
                x += 13;
            } else {
                int gi = glyph_index(*p);
                if (gi >= 0) hint_glyph(x, y, gi, pass, pass ? r : 18, pass ? g : 14, pass ? b : 24);
                x += 6;
            }
        }
    }
}
/* torn beige paper band (top/bottom edges are ragged) and the dark dimmed dialog grammar */
static void torn_band(int y, int h, int r, int g, int b) {
    for (int i = 0; i < 40; i++) {
        int x = i * 8, top = y + ((i * 7 + 1) % 3), bot = y + h - ((i * 5 + 2) % 3);
        rect(x, top, 8, bot - top, r, g, b);
    }
    for (int i = 0; i < 20; i++) {
        if (i & 1) rect(i * 16 + 3, y - 3, 9, 3, r, g, b); else rect(i * 16 + 5, y + h, 8, 3, r, g, b);
    }
    for (int i = 0; i < 40; i++) rect(i * 8 + 1, y + h - 4, 6, 2, r * 84 / 100, g * 84 / 100, b * 84 / 100);
    rect(0, y + h + 2, SW, 2, 16, 14, 20);
}
static void dialog_bg(void) {
    ui_tile(0, 0, SW, SH, 8, 8, 16, 1);
    torn_band(0, 28, 208, 190, 150);
    torn_band(212, 28, 208, 190, 150);
}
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
/* condensed bold outlined lettering for the title logo: scx = letter width, scy = letter height, ol = outline
 * thickness.  Two passes per glyph row: a dark outline-and-shadow behind, then the fill. */
static void big_glyph2(int x, int y, int scx, int scy, int gi, int pass, int ol, int r, int g, int b) {
    for (int ry = 0; ry < 7; ry++) {
        int rx = 0;
        while (rx < 5) {
            while (rx < 5 && !(GFONT[gi][ry] & (16 >> rx))) rx++;
            int st = rx; while (rx < 5 && (GFONT[gi][ry] & (16 >> rx))) rx++;
            if (rx > st) {
                int px = x + st * scx, py = y + ry * scy, w = (rx - st) * scx;
                if (pass == 0) rect(px - ol + 1, py - ol + 2, w + 2 * ol, scy + 2 * ol, 14, 12, 20);
                else rect(px, py, w, scy, r, g, b);
            }
        }
    }
}
static int big_text2(int x, int y, int scx, int scy, int ol, const char *s, int r, int g, int b) {
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0, cx = x; s[i]; i++, cx += 6 * scx) {
            int gi = glyph_index(s[i]); if (gi >= 0) big_glyph2(cx, y, scx, scy, gi, pass, ol, r, g, b);
        }
    return x + (int)strlen(s) * 6 * scx - scx;
}
static int big_w2(const char *s, int scx) { return (int)strlen(s) * 6 * scx - scx; }
/* a rounded rectangle of tiles (used by the title's die-cut sticker) */
static void round_rect(int x, int y, int w, int h, int r, int g, int b) {
    int rad = w / 6;
    rect(x + rad, y, w - 2 * rad, h, r, g, b);
    rect(x, y + rad, w, h - 2 * rad, r, g, b);
}
/* the title logo: NO ONE CAN STOP / MR. DOMINO in heavy white letters with a dark outline, as in the original;
 * the domino badge at the right is used by the opening cinematic's logo card (the title and menu use the drawn
 * title picture titlebg.bin instead) */
static void logo_tile(int x, int y, int w, int h, int kind);
static void front_logo(int badge) {
    big_text2(16, 22, 2, 3, 2, "NO ONE CAN STOP", 250, 248, 240);
    big_text2(198, 22, 2, 3, 2, "2", 255, 206, 64);
    big_text2(16, 54, 2, 4, 2, "MR.", 250, 248, 240);
    big_text2(56, 50, 4, 5, 3, "DOMINO", 250, 248, 240);
    if (badge) {
        /* torn paper sticker with the domino tile (no blue badge frame) */
        for (int i = 0; i < 10; i++) rect(236 + i * 8, 15 + ((i * 3) & 3), 8, 78 - ((i * 5) & 3), 226, 208, 168);
        rect(238, 18, 76, 70, 240, 226, 190);
        rect(242, 22, 68, 62, 246, 238, 218);
        rect(236, 84, 34, 10, 190, 162, 120);
        logo_tile(254, 28, 44, 50, 0);
    }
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
/* The chosen number lives on the character's back, as in the original.  The model's baked back tiles (one pip,
 * the divider and nine pips) are remapped to plain white in draw_obj; here the pips are drawn on the back plane
 * of the model (z = -15; the characters are flat dominoes, back face at z = -14) in the object's current GTE
 * matrix, so they show from behind in SELECT NUMBER, in the run, in the intro and in the ending.
 * PIPM = the original's die faces 0-9, read off the original's own SELECT NUMBER screen with every digit
 * (bit 3*row+col, row 0 = top): 2 top-right + bottom-left, 3 main diagonal, 4 corners, 5 corners + centre,
 * 6 two columns, 7 two columns + centre, 8 ring, 9 all nine.  The grid is in model units, measured so the back
 * camera in draw_select_scene puts the pips on the original's screen grid (columns 143/160/176, top rows
 * 85/98/112, divider 130, bottom rows 148/164/179). */
static const uint16_t PIPM[10] = {0x000, 0x010, 0x044, 0x111, 0x145, 0x155, 0x16d, 0x17d, 0x1ef, 0x1ff};
static const int PIPX[3] = {-18, 0, 18};
static const int PIPYT[3] = {173, 159, 144}, PIPYB[3] = {102, 82, 62};
#define PIP_Z (-15)
/* The animation clips sway and twist the back (Bruce's run frame swings the back about 40 model units sideways and
 * 40 deep, Mr. Domino's run bobs it 10 to 19 units up), so the pips follow the posed back face: each pip point
 * takes the inverse-distance weighted delta of the four nearest back-face vertices of the current pose, less the
 * same delta in the stand pose (clip 0, frame 0) the pip grid was measured in, so the still SELECT screens keep
 * the grid measured against the original.  back_pose() is called with the posed vertices after every clip. */
#define BACKP_MAX 128
static int backp_n;
static short backp_x[BACKP_MAX], backp_y[BACKP_MAX], backp_dx[BACKP_MAX], backp_dy[BACKP_MAX], backp_dz[BACKP_MAX];
static void back_pose(const OBJ *ch, const SVECTOR *pv) {
    const SVECTOR *b = ch->v;
    int nvm = ch->h->nv, i, zmin = 0;
    const int16_t *sd = 0;
    if (nclip > 0 && clipn[0] > 0 && clipnv[0] == nvm) sd = (const int16_t *)clipf[0];
    for (i = 0; i < nvm && i < 128; i++) if (b[i].vz < zmin) zmin = b[i].vz;   /* the back face = the lowest z */
    backp_n = 0;
    for (i = 0; i < nvm && i < 128 && backp_n < BACKP_MAX; i++) {
        if (b[i].vz != zmin) continue;
        int k = backp_n++, dx = pv[i].vx - b[i].vx, dy = pv[i].vy - b[i].vy, dz = pv[i].vz - b[i].vz;
        if (sd) { dx -= sd[i * 3]; dy -= sd[i * 3 + 1]; dz -= sd[i * 3 + 2]; }
        backp_x[k] = b[i].vx; backp_y[k] = b[i].vy;
        backp_dx[k] = (short)dx; backp_dy[k] = (short)dy; backp_dz[k] = (short)dz;
    }
}
/* Bruce's horns are sharp points on his flat front/back face, but the 28-unit-thick cut-out shows the flat
 * side wall at each tip under the tilted camera, so the ends read as round stubs at 320x240.  Taper the horn
 * tips in depth and pull the two tip vertices up and in a little so the points show; the original mesh data
 * and the other characters stay unchanged. */
static void shape_bruce_horns(const OBJ *ch, SVECTOR *pv) {
    const SVECTOR *b = ch->v;
    static const uint8_t outer[4] = {13, 19, 48, 49}, mid[4] = {14, 23, 54, 55}, tip[4] = {20, 21, 50, 51};
    int i;
    if (ch->h->nv < 58 || b[20].vx != -8 || b[20].vy != 178 || b[20].vz != 14 || b[21].vz != -14 ||
        b[50].vx != 8 || b[50].vy != 178 || b[50].vz != -14) return;
    for (i = 0; i < 4; i++) {
        pv[outer[i]].vz = (short)((pv[outer[i]].vz * 5) / 7);      /* 14 -> 10: the horn narrows toward its point */
        pv[mid[i]].vz = (short)(pv[mid[i]].vz / 2);                /* 14 -> 7 */
        pv[tip[i]].vz = (short)(pv[tip[i]].vz / 7);                /* 14 -> 2: a real point in depth too */
    }
    for (i = 0; i < 2; i++) { pv[tip[i]].vx += 3; pv[tip[i]].vy += 5; }    /* (-8,178) -> (-5,183) */
    for (i = 2; i < 4; i++) { pv[tip[i]].vx -= 3; pv[tip[i]].vy += 5; }    /* ( 8,178) -> ( 5,183) */
}
static void back_delta(int x, int y, int *dx, int *dy, int *dz) {
    int best[4] = {-1, -1, -1, -1}, bd[4] = {0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff};
    long sx = 0, sy = 0, sz = 0, sw = 0;
    *dx = *dy = *dz = 0;
    for (int i = 0; i < backp_n; i++) {
        int ex = backp_x[i] - x, ey = backp_y[i] - y, d2 = ex * ex + ey * ey;
        for (int k = 0; k < 4; k++) if (d2 < bd[k]) {
            for (int j = 3; j > k; j--) { bd[j] = bd[j - 1]; best[j] = best[j - 1]; }
            bd[k] = d2; best[k] = i; break;
        }
    }
    for (int k = 0; k < 4; k++) if (best[k] >= 0) {
        long w = (1 << 20) / (bd[k] + 200);
        sx += w * backp_dx[best[k]]; sy += w * backp_dy[best[k]]; sz += w * backp_dz[best[k]]; sw += w;
    }
    if (sw) { *dx = (int)(sx / sw); *dy = (int)(sy / sw); *dz = (int)(sz / sw); }
}
/* project a point of the character's back plane with the current object matrix; 0 when behind the near clip.
 * The model's local +z faces the FRONT camera, so the back face is at z = -14 and the pip plane is z = -15
 * (1 unit behind the back, toward the camera that sees the back: SELECT NUMBER, and the run from behind). */
static int back_proj_d(int x, int y, int dx, int dy, int dz, short *sx, short *sy) {
    SVECTOR v; int z = 0; struct { short x, y; } s;
    v.vx = (short)(x + dx); v.vy = (short)(y + dy); v.vz = (short)(PIP_Z + dz); v.pad = 0;
    BARRIER(); gte_ldv0(&v); gte_rtps(); gte_stsz(&z);
    if (z < 30) return 0;
    gte_stsxy(&s); *sx = s.x; *sy = s.y;
    return z;
}
static int back_proj(int x, int y, short *sx, short *sy) {
    int dx, dy, dz; back_delta(x, y, &dx, &dy, &dz);
    return back_proj_d(x, y, dx, dy, dz, sx, sy);
}
/* a flat filled disc on the back plane: a 12-gon fan of triangles.  zbias moves it nearer (negative) or further
 * (positive) in the ordering table; the pip's dark core uses -2 so it always draws over the grey ball. */
static void back_disc(int cx, int cy, int rx, int ry, int zbias, int r, int g, int b) {
    short x0, y0, px, py; int dx, dy, dz;
    back_delta(cx, cy, &dx, &dy, &dz);              /* once per pip: every ring point uses the pip centre's delta */
    int zc = back_proj_d(cx, cy, dx, dy, dz, &x0, &y0); if (!zc) return;
    if (!back_proj_d(cx + rx, cy, dx, dy, dz, &px, &py)) return;
    int ot = (zc >> 2) - 33 + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 4) ot = OT_LEN - 4;
    for (int k = 0; k < 12; k++) {
        short x1, y1;
        if (!back_proj_d(cx + ((rx * COS((k + 1) * 341)) >> 12), cy + ((ry * SIN((k + 1) * 341)) >> 12), dx, dy, dz, &x1, &y1)) continue;
        if (nextpri + 64 >= pktend) return;
        POLY_F3 *t = (POLY_F3 *)nextpri; setPolyF3(t); setRGB0(t, r, g, b);
        t->x0 = x0; t->y0 = y0; t->x1 = px; t->y1 = py; t->x2 = x1; t->y2 = y1;
        addPrim(db[dba].ot + ot, t); nextpri += sizeof(POLY_F3);
        px = x1; py = y1;
    }
}
/* a flat bar on the back plane (the divider): two triangles */
static void back_bar(int xa, int xb, int ya, int yb, int r, int g, int b) {
    short ax, ay, bx, by, cx, cy, dx, dy; int ddx, ddy, ddz;
    back_delta((xa + xb) / 2, (ya + yb) / 2, &ddx, &ddy, &ddz);
    int z = back_proj_d(xa, ya, ddx, ddy, ddz, &ax, &ay);
    if (!z || !back_proj_d(xb, ya, ddx, ddy, ddz, &bx, &by) || !back_proj_d(xb, yb, ddx, ddy, ddz, &cx, &cy) || !back_proj_d(xa, yb, ddx, ddy, ddz, &dx, &dy)) return;
    int ot = (z >> 2) - 33; if (ot < 1) ot = 1; if (ot >= OT_LEN - 4) ot = OT_LEN - 4;
    if (nextpri + 64 >= pktend) return;
    POLY_F3 *t1 = (POLY_F3 *)nextpri; setPolyF3(t1); setRGB0(t1, r, g, b);
    t1->x0 = ax; t1->y0 = ay; t1->x1 = bx; t1->y1 = by; t1->x2 = cx; t1->y2 = cy;
    addPrim(db[dba].ot + ot, t1); nextpri += sizeof(POLY_F3);
    if (nextpri + 64 >= pktend) return;
    POLY_F3 *t2 = (POLY_F3 *)nextpri; setPolyF3(t2); setRGB0(t2, r, g, b);
    t2->x0 = ax; t2->y0 = ay; t2->x1 = cx; t2->y1 = cy; t2->x2 = dx; t2->y2 = dy;
    addPrim(db[dba].ot + ot, t2); nextpri += sizeof(POLY_F3);
}
/* the two halves' numbers on the back plane, and the divider bar between them.  The original's pips are shaded
 * balls, ~14 x 12 px: a mid-grey ball with a near-black core pushed up and to the right (read off the original's
 * SELECT NUMBER screen: grey ~120, core ~20).  bright = 128 is the normal shade; the run lowers it with stamina,
 * as for the body. */
static int pips_low_only;   /* the figure is seen from the front (title, opening film): only the belly number shows, the face stays clean as on the original's title */
static void draw_back_pips(int top, int bot, int bright) {
    if (bright < 0) bright = 0; if (bright > 128) bright = 128;
    int sr = 118 * bright / 128 + 12, sg = 116 * bright / 128 + 12, sb = 118 * bright / 128 + 12;   /* grey ball */
    int dr = 14 * bright / 128 + 4, dg = 12 * bright / 128 + 4, db = 14 * bright / 128 + 4;         /* dark core */
    for (int hf = pips_low_only ? 1 : 0; hf < 2; hf++) {
        int n = hf ? bot : top; if (n < 0 || n > 9) n = 0;
        const int *rows = hf ? PIPYB : PIPYT;
        for (int i = 0; i < 9; i++) if (PIPM[n] & (1 << i)) {
            int cx = PIPX[i % 3], cy = rows[i / 3];
            back_disc(cx, cy, 7, 6, 0, sr, sg, sb);
            back_disc(cx + 2, cy - 1, 5, 5, -2, dr, dg, db);
        }
    }
    if (!pips_low_only) back_bar(-28, 28, 121, 124, dr, dg, db);
}

/* ---------------------------------------------------------------- drawing */
#define DOMCLUT ((481 << 6) | (CHAR_CLUT_X / 16))
#define DOMCLUT_GRN ((481 << 6) | (768 / 16))   /* the green pre-placed domino palette uploaded at (768,481) */
#define VIEWD 3400
static SVECTOR pose[128];
/* screen-space view cull: a sphere of radius r around (x, z) near the player's floor height is tested against
 * the real camera cone (horizontal 64 degree FOV with a small margin, vertical 0..240 with margin, near and far
 * planes), so the closer chase camera only passes the floor cells, board cells, props and dominoes in frame. */
static int visible(int x, int z, int r) {
    int dx = x - camx, dz = z - camz;
    int fwdH = (dx * cam_c + dz * cam_s) >> 12;
    int side = (dx * cam_s - dz * cam_c) >> 12;
    int dy = py - camy;
    int depth = ((fwdH * cam_pc) >> 12) - ((dy * cam_ps) >> 12);
    if (depth < r + 40 || depth > 1700 + r) return 0;
    int lim = (depth * 2) / 3 + r;
    if (side > lim || side < -lim) return 0;
    int down = -((fwdH * cam_ps) >> 12) - ((dy * cam_pc) >> 12);
    int vlim = depth / 2 + r;
    if (down > vlim || down < -vlim) return 0;
    return 1;
}
/* the clip the player's character draws: the stumble clip while the intruder makes him reel, the result pose on
 * the results and name screens, the stand clip while the line falls, else the run */
static int player_clip(void) {
    if (reel_t > 0 && state == ST_RUN) return 4;
    if (state == ST_RESULT || state == ST_NAME) return nclip > 0 ? nclip - 1 : 0;
    return state == ST_CHAIN ? 0 : 1;
}
/* the chosen character, with the original's own mesh and his own animation clip */
static void draw_character(int clip, int frame, int yaw_add) {
    const OBJ *ch = &charO[character >= 0 && character < NCHAR ? character : 0];
    int aid = character == NCHAR - 1;                /* AIDOM: his own sheet (tpage 29) and his chrome CLUT */
    int nvm = ch->h->nv;
    for (int i = 0; i < nvm && i < 128; i++) pose[i] = ch->v[i];
    if (nclip > 0) {
        int c = clip; if (c < 0 || c >= nclip) c = 0;
        int n = clipn[c], nv = clipnv[c];
        if (n > 0 && nv == nvm) {     /* a clip of another width would tear the mesh: skip it */
            int f = frame % n; if (f < 0) f = 0;
            const int16_t *d = (const int16_t *)(clipf[c] + f * nv * 6);
            for (int i = 0; i < nvm && i < 128 && i < nv; i++) {
                pose[i].vx += d[i * 3]; pose[i].vy += d[i * 3 + 1]; pose[i].vz += d[i * 3 + 2];
            }
        }
    }
    back_pose(ch, pose);
    if (character == 2) shape_bruce_horns(ch, pose);
    int x, z, a; track_pos(cur_s(PS), plat, &x, &z, &a);
    set_object(x, py, z, (pyaw + yaw_add) & 4095, 0);
    rgb_ov = 128;
    if ((state == ST_RUN || state == ST_CHAIN || state == ST_FAIL) && stam < STAM_MAX) {
        int t = 40 + 88 * stam / STAM_MAX; if (t < 128) rgb_ov = t;       /* his body darkens as stamina drains */
    }
    if (aid) { tsb_ov = AIDOM_TPAGE; clut_ov = AIDOM_CLUT; }
    else { tsb_ov = char_tsb; clut_ov = (480 << 6) | (CHAR_CLUT_X / 16); }
    char_back_clean = !aid;     /* AIDOM keeps his own chrome back tile; the heroes' baked pip tiles go plain white */
    draw_obj(ch, pose, -30);
    char_back_clean = 0;
    draw_back_pips(dot_top, dot_bot, rgb_ov);
    tsb_ov = -1; clut_ov = -1; rgb_ov = -1;
}
/* floor layer stacking: ordering-table index = (screen z >> 2) + zbias, and the table draws the HIGH buckets first,
 * so a LOWER zbias draws in front.  The floor slab draws at ZB_FLOOR (60); the board's dark seam cells at 4 and its
 * square tiles at ZB_BAND (-4); the rule zone and the domino shadows at -6; the gold arrowhead's dark underlay at
 * ZB_ARROW (-7) and its bright gold one step in front at ZB_ARROW - 1 (-8); pads and floor tiles at -8 .. -12. */
#define ZB_FLOOR 60
#define ZB_BAND -4
#define ZB_ARROW (-7)        /* lane arrowheads: in front of the board, rule zone and shadows */
/* a flat coloured rectangle on the floor: local offsets (dx, dz) from the centre and half extents (hx, hz), in the
 * frame of the track at (x, z). */
static void draw_floor_quad(int x, int y, int z, int yaw, int dx, int dz, int hx, int hz, int r, int g, int b, int zbias) {
    if (nextpri + 64 >= pktend) return;
    SVECTOR v[4];
    v[0].vx = dx - hx; v[0].vy = 0; v[0].vz = dz - hz; v[1].vx = dx + hx; v[1].vy = 0; v[1].vz = dz - hz;
    v[2].vx = dx + hx; v[2].vy = 0; v[2].vz = dz + hz; v[3].vx = dx - hx; v[3].vy = 0; v[3].vz = dz + hz;
    for (int i = 0; i < 4; i++) v[i].pad = 0;
    set_object(x, y, z, yaw, 0);
    int z0, z1, z2, z3;
    BARRIER();
    gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_stsz3(&z0, &z1, &z2);
    if (z0 < 30 || z1 < 30 || z2 < 30) return;
    /* each SXY register is one 32-bit word (x in the low half, y in the high half), so store them in pairs */
    struct { short x, y; } sxy[4];
    BARRIER();
    gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);
    gte_ldv0(&v[3]); gte_rtps(); gte_stsz(&z3);
    if (z3 < 30) return;
    gte_stsxy(&sxy[3]);
    int za = (z0 + z1 + z2 + z3) >> 2;
    int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    /* two triangles: a flat quad primitive would draw as a parallelogram and leave gaps */
    POLY_F3 *t1 = (POLY_F3 *)nextpri; setPolyF3(t1); setRGB0(t1, r, g, b);
    t1->x0 = sxy[0].x; t1->y0 = sxy[0].y; t1->x1 = sxy[1].x; t1->y1 = sxy[1].y; t1->x2 = sxy[2].x; t1->y2 = sxy[2].y;
    addPrim(db[dba].ot + ot, t1); nextpri += sizeof(POLY_F3);
    if (nextpri + 64 >= pktend) return;
    POLY_F3 *t2 = (POLY_F3 *)nextpri; setPolyF3(t2); setRGB0(t2, r, g, b);
    t2->x0 = sxy[0].x; t2->y0 = sxy[0].y; t2->x1 = sxy[2].x; t2->y1 = sxy[2].y; t2->x2 = sxy[3].x; t2->y2 = sxy[3].y;
    addPrim(db[dba].ot + ot, t2); nextpri += sizeof(POLY_F3);
}
/* the same coloured floor quad with the object matrix already set (local offsets from the object origin): the
 * board cell draws its seam, tile and printed detail with one set_object() instead of one per quad */
static void floor_quad_m(int dx, int dz, int hx, int hz, int r, int g, int b, int zbias) {
    if (nextpri + 64 >= pktend) return;
    SVECTOR v[4];
    v[0].vx = dx - hx; v[0].vy = 0; v[0].vz = dz - hz; v[1].vx = dx + hx; v[1].vy = 0; v[1].vz = dz - hz;
    v[2].vx = dx + hx; v[2].vy = 0; v[2].vz = dz + hz; v[3].vx = dx - hx; v[3].vy = 0; v[3].vz = dz + hz;
    for (int i = 0; i < 4; i++) v[i].pad = 0;
    int z0, z1, z2, z3;
    BARRIER();
    gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_stsz3(&z0, &z1, &z2);
    if (z0 < 30 || z1 < 30 || z2 < 30) return;
    struct { short x, y; } sxy[4];
    BARRIER();
    gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);
    gte_ldv0(&v[3]); gte_rtps(); gte_stsz(&z3);
    if (z3 < 30) return;
    gte_stsxy(&sxy[3]);
    int za = (z0 + z1 + z2 + z3) >> 2;
    int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    POLY_F3 *t1 = (POLY_F3 *)nextpri; setPolyF3(t1); setRGB0(t1, r, g, b);
    t1->x0 = sxy[0].x; t1->y0 = sxy[0].y; t1->x1 = sxy[1].x; t1->y1 = sxy[1].y; t1->x2 = sxy[2].x; t1->y2 = sxy[2].y;
    addPrim(db[dba].ot + ot, t1); nextpri += sizeof(POLY_F3);
    if (nextpri + 64 >= pktend) return;
    POLY_F3 *t2 = (POLY_F3 *)nextpri; setPolyF3(t2); setRGB0(t2, r, g, b);
    t2->x0 = sxy[0].x; t2->y0 = sxy[0].y; t2->x1 = sxy[2].x; t2->y1 = sxy[2].y; t2->x2 = sxy[3].x; t2->y2 = sxy[3].y;
    addPrim(db[dba].ot + ot, t2); nextpri += sizeof(POLY_F3);
}
/* the same flat floor quad from four WORLD corners (x0,z0)-(x1,z1)-(x2,z2)-(x3,z3) in cyclic order.  The gold
 * direction arrowhead uses this for its flat triangles on the snapped cells.  A degenerate corner (two corners
 * equal) gives a triangle from one of the two halves. */
static void draw_floor_quadw(int y, int x0, int z0, int x1, int z1, int x2, int z2, int x3, int z3, int r, int g, int b, int zbias) {
    if (nextpri + 64 >= pktend) return;
    SVECTOR v[4];
    v[0].vx = x0; v[0].vy = 0; v[0].vz = z0; v[1].vx = x1; v[1].vy = 0; v[1].vz = z1;
    v[2].vx = x2; v[2].vy = 0; v[2].vz = z2; v[3].vx = x3; v[3].vy = 0; v[3].vz = z3;
    for (int i = 0; i < 4; i++) v[i].pad = 0;
    set_object(0, y, 0, 0, 0);
    int z0_, z1_, z2_, z3_;
    BARRIER();
    gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_stsz3(&z0_, &z1_, &z2_);
    if (z0_ < 30 || z1_ < 30 || z2_ < 30) return;
    struct { short x, y; } sxy[4];
    BARRIER();
    gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);
    gte_ldv0(&v[3]); gte_rtps(); gte_stsz(&z3_);
    if (z3_ < 30) return;
    gte_stsxy(&sxy[3]);
    int za = (z0_ + z1_ + z2_ + z3_) >> 2;
    int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    POLY_F3 *t1 = (POLY_F3 *)nextpri; setPolyF3(t1); setRGB0(t1, r, g, b);
    t1->x0 = sxy[0].x; t1->y0 = sxy[0].y; t1->x1 = sxy[1].x; t1->y1 = sxy[1].y; t1->x2 = sxy[2].x; t1->y2 = sxy[2].y;
    addPrim(db[dba].ot + ot, t1); nextpri += sizeof(POLY_F3);
    if (nextpri + 64 >= pktend) return;
    POLY_F3 *t2 = (POLY_F3 *)nextpri; setPolyF3(t2); setRGB0(t2, r, g, b);
    t2->x0 = sxy[0].x; t2->y0 = sxy[0].y; t2->x1 = sxy[2].x; t2->y1 = sxy[2].y; t2->x2 = sxy[3].x; t2->y2 = sxy[3].y;
    addPrim(db[dba].ot + ot, t2); nextpri += sizeof(POLY_F3);
}
static void draw_floor_tile(int x, int y, int z, int yaw, int r, int g, int b, int size, int zbias) {
    draw_floor_quad(x, y, z, yaw, 0, 0, size / 2, size / 2, r, g, b, zbias);
}
/* a camera-facing diamond (flat quad in the view plane) over a domino-place spot */
static void draw_diamond(int x, int y, int z, int hs, int r, int g, int b) {
    if (nextpri + 64 >= pktend) return;
    SVECTOR v[4];
    v[0].vx = -hs; v[0].vy = 0;   v[0].vz = 0;
    v[1].vx = 0;   v[1].vy = hs;  v[1].vz = 0;
    v[2].vx = hs;  v[2].vy = 0;   v[2].vz = 0;
    v[3].vx = 0;   v[3].vy = -hs; v[3].vz = 0;
    for (int i = 0; i < 4; i++) v[i].pad = 0;
    set_object(x, y, z, (1024 - camyaw) & 4095, 0);      /* faces the camera from any angle */
    int z0, z1, z2, z3;
    BARRIER();
    gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_stsz3(&z0, &z1, &z2);
    if (z0 < 30 || z1 < 30 || z2 < 30) return;
    struct { short x, y; } sxy[4];
    BARRIER();
    gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);
    gte_ldv0(&v[3]); gte_rtps(); gte_stsz(&z3);
    if (z3 < 30) return;
    gte_stsxy(&sxy[3]);
    int za = (z0 + z1 + z2 + z3) >> 2;
    int ot = (za >> 2) - 20; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    /* two triangles: a flat quad primitive would draw as a parallelogram and skew the diamond */
    POLY_F3 *t1 = (POLY_F3 *)nextpri; setPolyF3(t1); setRGB0(t1, r, g, b);
    t1->x0 = sxy[0].x; t1->y0 = sxy[0].y; t1->x1 = sxy[1].x; t1->y1 = sxy[1].y; t1->x2 = sxy[2].x; t1->y2 = sxy[2].y;
    addPrim(db[dba].ot + ot, t1); nextpri += sizeof(POLY_F3);
    if (nextpri + 64 >= pktend) return;
    POLY_F3 *t2 = (POLY_F3 *)nextpri; setPolyF3(t2); setRGB0(t2, r, g, b);
    t2->x0 = sxy[0].x; t2->y0 = sxy[0].y; t2->x1 = sxy[2].x; t2->y1 = sxy[2].y; t2->x2 = sxy[3].x; t2->y2 = sxy[3].y;
    addPrim(db[dba].ot + ot, t2); nextpri += sizeof(POLY_F3);
}
/* the biggest textured face of a prop: its uv rect, tpage and clut.  Used to print the picture of the gadget on
 * the trick tile that triggers it (the original's trick tiles show what they affect). */
static int prop_face(const OBJ *o, int *u0, int *v0, int *u1, int *v1, int *tsb, int *clut) {
    const PRIM *bp = 0; int best = -1, a0 = 0, b0 = 0, a1 = 0, b1 = 0;
    for (int i = 0; i < o->h->np; i++) {
        const PRIM *pr = &o->p[i];
        if (!pr->tex) continue;
        int mn0 = 255, mx0 = 0, mn1 = 255, mx1 = 0, n = pr->quad ? 4 : 3;
        for (int k = 0; k < n; k++) {
            int u = pr->uv[k * 2], v = pr->uv[k * 2 + 1];
            if (u < mn0) mn0 = u; if (u > mx0) mx0 = u; if (v < mn1) mn1 = v; if (v > mx1) mx1 = v;
        }
        int area = (mx0 - mn0) * (mx1 - mn1);
        if (area > best) { best = area; bp = pr; a0 = mn0; a1 = mx0; b0 = mn1; b1 = mx1; }
    }
    if (best <= 0 || !bp) return 0;
    *u0 = a0; *v0 = b0; *u1 = a1; *v1 = b1; *tsb = bp->tsb; *clut = bp->clut;
    return 1;
}
/* a textured flat quad on the floor (two triangles, same reason as draw_floor_quad): half extents hx across and hz
 * along the tile, uv rect (u0,v0)-(u1,v1) from page tsb with clut; bright 128 = the texture's own colours */
static void draw_floor_tex(int x, int y, int z, int yaw, int u0, int v0, int u1, int v1, int hx, int hz,
                           int tsb, int clut, int bright, int zbias) {
    if (nextpri + 128 >= pktend) return;
    SVECTOR v[4];
    v[0].vx = -hx; v[0].vy = 0; v[0].vz = -hz;
    v[1].vx = hx;  v[1].vy = 0; v[1].vz = -hz;
    v[2].vx = hx;  v[2].vy = 0; v[2].vz = hz;
    v[3].vx = -hx; v[3].vy = 0; v[3].vz = hz;
    for (int i = 0; i < 4; i++) v[i].pad = 0;
    set_object(x, y, z, yaw, 0);
    int z0, z1, z2, z3;
    BARRIER();
    gte_ldv3(&v[0], &v[1], &v[2]); gte_rtpt(); gte_stsz3(&z0, &z1, &z2);
    if (z0 < 30 || z1 < 30 || z2 < 30) return;
    struct { short x, y; } sxy[4];
    BARRIER();
    gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);
    gte_ldv0(&v[3]); gte_rtps(); gte_stsz(&z3);
    if (z3 < 30) return;
    gte_stsxy(&sxy[3]);
    int za = (z0 + z1 + z2 + z3) >> 2;
    int ot = (za >> 2) + zbias; if (ot < 1) ot = 1; if (ot >= OT_LEN - 2) ot = OT_LEN - 3;
    POLY_FT3 *t1 = (POLY_FT3 *)nextpri; setPolyFT3(t1);
    t1->x0 = sxy[0].x; t1->y0 = sxy[0].y; t1->x1 = sxy[1].x; t1->y1 = sxy[1].y; t1->x2 = sxy[2].x; t1->y2 = sxy[2].y;
    setUV3(t1, u0, v0, u1, v0, u1, v1);
    t1->tpage = tsb; t1->clut = clut; setRGB0(t1, bright, bright, bright);
    addPrim(db[dba].ot + ot, t1); nextpri += sizeof(POLY_FT3);
    if (nextpri + 128 >= pktend) return;
    POLY_FT3 *t2 = (POLY_FT3 *)nextpri; setPolyFT3(t2);
    t2->x0 = sxy[0].x; t2->y0 = sxy[0].y; t2->x1 = sxy[2].x; t2->y1 = sxy[2].y; t2->x2 = sxy[3].x; t2->y2 = sxy[3].y;
    setUV3(t2, u0, v0, u1, v1, u0, v1);
    t2->tpage = tsb; t2->clut = clut; setRGB0(t2, bright, bright, bright);
    addPrim(db[dba].ot + ot, t2); nextpri += sizeof(POLY_FT3);
}
/* the select screens show the real 3D character alone on the mat, framed as the original frames them (the camera
 * pitches down 25 degrees; distance and height are set from the original's screenshots):
 *   mode 0  SELECT CHARACTER, front view: feet y ~200, head ~77 (the original's figure)
 *   mode 1  SELECT NUMBER, back view: closer, figure y 59..213, so the back pips land on the original's grid
 *   mode 2  SELECT SPEED, front view like the original, small above SLOW / FAST: figure y 85..166 */
#define SEL_D 365
#define SEL_H 305
#define SELB_D 292
#define SELB_H 265
#define SELS_D 578
#define SELS_H 386
static void draw_select_scene(int mode) {
    int D = mode == 1 ? SELB_D : (mode == 2 ? SELS_D : SEL_D);
    int H = mode == 1 ? SELB_H : (mode == 2 ? SELS_H : SEL_H);
    int x, z, a; track_pos(cur_s(PS), plat, &x, &z, &a);
    int fwdx = COS(a), fwdz = SIN(a), cx, cz, cyaw;
    if (mode != 1) { cx = x + ((fwdx * D) >> 12); cz = z + ((fwdz * D) >> 12); cyaw = (a + 2048) & 4095; }
    else { cx = x - ((fwdx * D) >> 12); cz = z - ((fwdz * D) >> 12); cyaw = a; }
    set_camera(cx, py + H, cz, cyaw);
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
static int hero_pips = 1;   /* 0 while the intruder hero is drawn: only the player's character shows the number pips */
/* one of the five real characters standing alone in front of the cinematic backdrop.  Each hero uses his or her
 * own animation file: the clips morph the character's own vertex count (90 Mr, 120 Miss/DAM, 98 Bruce, 88 Pierre),
 * so Mr. Domino's 90-vertex clip on another mesh would tear it apart. */
/* the title screen's Mr. Domino: a crisp 2D flat-tile sprite (titlespr_bin, tools/make_hero_sprite.py) made
 * from the real playable character's own model render (tools/title_char.png): white body, curled quiff, face,
 * divider, five pips, arms and legs, 67 x 88 px at (32, 112), feet just above the PRESS line.  The old title
 * drew the tiny live 3D model instead, which the owner said read as a crude pixel drawing of a domino. */
static void draw_hero(int who, int x, int y, int z, int yaw, int clip, int frame) {
    int idx = who < 0 || who >= NCHAR ? 0 : who;
    const OBJ *ch = &charO[idx];
    int nvm = ch->h->nv;
    for (int i = 0; i < nvm && i < 128; i++) pose[i] = ch->v[i];
    int prev = anim_cur;
    load_character_anim(idx);
    if (nclip > 0) {
        int c = clip; if (c < 0 || c >= nclip) c = 0;
        int n = clipn[c], nv = clipnv[c];
        if (n > 0 && nv == nvm) {     /* a clip of another width would tear the mesh: skip it */
            int f = frame % n; if (f < 0) f = 0;
            const int16_t *d = (const int16_t *)(clipf[c] + f * nv * 6);
            for (int i = 0; i < nvm && i < 128 && i < nv; i++) {
                pose[i].vx += d[i * 3]; pose[i].vy += d[i * 3 + 1]; pose[i].vz += d[i * 3 + 2];
            }
        }
    }
    back_pose(ch, pose);       /* the stand delta comes from this hero's own clip data, before the anim is restored */
    if (idx == 2) shape_bruce_horns(ch, pose);
    load_character_anim(prev);
    set_object(x, y, z, yaw & 4095, 0);
    if (idx == NCHAR - 1) { tsb_ov = AIDOM_TPAGE; clut_ov = AIDOM_CLUT; }
    else { tsb_ov = char_tsb; clut_ov = (480 << 6) | (CHAR_CLUT_X / 16); }
    char_back_clean = idx != NCHAR - 1;   /* AIDOM's own back art stays; the heroes' baked pip tiles go plain white */
    draw_obj(ch, pose, 0);
    char_back_clean = 0;
    pips_low_only = (yaw & 4095) < 1024;  /* front view (title 804, opening film 640-880): belly number only, no dots on the face */
    if (hero_pips) draw_back_pips(idx == character ? dot_top : CDEF[idx][0], idx == character ? dot_bot : CDEF[idx][1], 128);
    pips_low_only = 0;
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
    front_logo(1);
    if ((t >> 4) & 1) big_text_c(160, 2, "GET READY!", 255, 222, 80);
    else big_text_c(160, 2, "GET READY!", 255, 120, 96);
}
/* ---------------------------------------------------------------- the ending and the staff roll (after stage 7) */
/* The original closes the game with one ending film per character (the rooftop finale and the character's tag) and a
 * STAFF roll.  This engine has no movie decoder, so the finale plays in-engine: the mother domino falls, the chain
 * runs through all seven stages, the played character gets his or her tag over their own colour, then a credit crawl
 * rolls up under the stars.  START skips: once to the staff roll, once more to the title. */
#define END_TAG 420           /* frames of the ending before the staff roll */
#define STAFF_GAP 22          /* pixels between two credit lines */
static const char *const STAFF[] = {   /* a leading '*' makes the line gold; "" is a blank line */
    "*NO ONE CAN STOP MR. DOMINO 2", "",
    "*GAME DESIGN AND PROGRAMMING", "NOTAREAL GAME STUDIO", "",
    "*ORIGINAL GAME", "NO ONE CAN STOP MR. DOMINO", "1998", "",
    "*CAST", "MR. DOMINO   MISS DOMINO", "BRUCE   PIERRE   DAM?0", "AIDOM   THE CHROME ONE", "",
    "*MUSIC", "THE OWNER'S SEVEN SONGS PLAY FROM THE SPU", "",
    "*STAGE RULES", "ONE RULE FOR EVERY STAGE", "FREEZER, LIFT, SPILL, MIRROR, TIDE,", "TIMETABLE, CONVEYOR, TOY VOLLEY", "",
    "*STAGE ART", "THE SEVEN NEW STAGES", "AND THE TOY-SOLDIER PLAY ROOM", "",
    "*SOUND EFFECTS", "THE ORIGINAL GAME'S SE BANK", "",
    "*THANK YOU FOR PLAYING!", "THE LINE CAME BACK FROM THE BONEYARD", "AND REACHED THE MOTHER DOMINO.", "ALL SEVEN STAGES ARE CLEAR.", "SEE YOU IN THE NEXT CHAIN!", "",
};
#define STAFF_N ((int)(sizeof(STAFF) / sizeof(STAFF[0])))
#define STAFF_SPAN (SH + 36 + (STAFF_N - 1) * STAFF_GAP)   /* frames from the first line to the last line off the top */
static void ending_render(void) {
    int t = timer < 0 ? 0 : timer;
    if (t < 170) {
        /* the mother domino falls in the dark factory and the hero walks out */
        int u = t;
        for (int y = 0; y < SH; y += 8) {
            int k = y * 255 / SH;
            bg_tile(0, y, SW, 8, 10 + k * 44 / 255, 12 + k * 34 / 255, 34 + k * 70 / 255);
        }
        bg_tile(0, 180, SW, 60, 30, 26, 36);
        for (int i = 0; i < 20; i++) bg_tile(i * 16, 178, 8, 6, 224, 182, 44);
        bg_flush();
        set_camera(0, 250, -360, 1024);
        draw_hero(character, 0, 0, 260 - u * 300 / 170, 1024 + 40, 0, 0);
        if (t >= 8) big_text_c(16, 2, "THE MOTHER DOMINO FALLS!", 250, 248, 240);
        if (t >= 30) big_text_c(44, 1, "BACK FROM THE BONEYARD, THE LINE RETURNS", 250, 248, 240);
        if (t >= 50) big_text_c(56, 1, "AND REACHES THE MOTHER DOMINO.", 255, 222, 80);
        if (t >= 72) big_text_c(78, 1, "THE CHAIN RUNS THROUGH", 255, 222, 80);
        if (t >= 60) big_text_c(62, 1, "ALL SEVEN STAGES!", 255, 222, 80);
        if (t >= 96) big_text_c(96, 1, "THE CITY IS SAFE...", 250, 248, 240);
        if (t >= 126) big_text_c(112, 1, "FOR NOW!", 250, 248, 240);
        if (frame_no & 32) big_text_c(224, 1, "START  SKIP", 255, 226, 90);
        return;
    }
    if (t < END_TAG) {
        /* the character's own tag over his or her colour */
        int u = t - 170, w = character < 0 || character >= NCHAR ? 0 : character;
        static const int EC[NCHAR][3] = {{140, 44, 36}, {20, 90, 104}, {70, 40, 116}, {126, 66, 28}, {28, 58, 40}, {24, 48, 78}};
        for (int y = 0; y < SH; y += 8) {
            int k = y * 255 / SH;
            bg_tile(0, y, SW, 8, EC[w][0] + k * 40 / 255, EC[w][1] + k * 40 / 255, EC[w][2] + k * 46 / 255);
        }
        bg_tile(0, 190, SW, 50, 16, 18, 34);
        bg_flush();
        set_camera(0, 258, -380, 1024);
        draw_hero(w, 0, 0, 0, 1024 + 330 + u / 2, 0, 0);
        big_text_c(10, 1, "CONGRATULATIONS!", 255, 222, 80);
        if (u > 150 && (frame_no & 16)) big_text_c(30, 2, "THE END", 250, 248, 240);
        big_text_c(196, 2, CNAME[w], 250, 248, 240);
        big_text_c(222, 1, CTAG[w], 250, 248, 240);
        return;
    }
    {
        /* the staff roll: a credit crawl under the stars */
        int u = t - END_TAG;
        for (int y = 0; y < SH; y += 8) {
            int k = y * 255 / SH;
            bg_tile(0, y, SW, 8, 6 + k * 14 / 255, 8 + k * 18 / 255, 26 + k * 36 / 255);
        }
        for (int i = 0; i < 26; i++) {
            int sx = (i * 53 + 17) % (SW - 2), sy = (i * 37 + 11) % (SH - 36);
            if ((((frame_no >> 3) + i * 5) & 7) < 5) bg_tile(sx, sy, 2, 2, 170 + (i & 1) * 60, 180, 235);
        }
        bg_flush();
        for (int i = 0; i < STAFF_N; i++) {
            const char *s = STAFF[i]; int gold = 0, y;
            if (!s[0]) continue;
            if (s[0] == '*') { gold = 1; s++; }
            y = SH + 24 + i * STAFF_GAP - u;
            if (y <= -8 || y >= SH) continue;
            big_text((SW - big_w(s, 1)) / 2, y, 1, s, gold ? 255 : 250, gold ? 222 : 248, gold ? 80 : 240);
        }
        rect(0, 222, SW, 18, 8, 8, 20);
        if (frame_no & 32) big_text_c(226, 1, "START  SKIP", 255, 226, 90);
    }
}
/* fill the save block from the live game state, and restore the game state from a loaded save */
static void save_fill(save_data_t *s) {
    save_default(s);
    s->stage = (uint8_t)(stage >= 0 && stage < NSTAGE ? stage : 0);
    s->character = (uint8_t)character; s->speed = (uint8_t)speed_sel; s->lay = (uint8_t)lay_mode;
    s->bgm = (uint8_t)sound_bgm; s->se = (uint8_t)sound_se; s->voice = (uint8_t)sound_voice;
    s->continues = (uint8_t)continues;
    s->btn[0] = (uint8_t)lay_mode; for (int i = 1; i < SAVE_ACTIONS; i++) s->btn[i] = (uint8_t)btn_a[i];
    for (int i = 0; i < NCHAR; i++) s->unlocked[i] = (uint8_t)unlocked[i];
    for (int i = 0; i < NSTAGE; i++) { s->best_rank[i] = (int8_t)best_rank[i]; s->stage_best[i] = (uint32_t)stage_best[i]; s->ta_best[i] = (uint32_t)ta_best[i]; }
    for (int i = 0; i < 3; i++) s->name[i] = player_name[i];
}
static void save_apply(const save_data_t *s) {
    for (int i = 0; i < NCHAR; i++) unlocked[i] = s->unlocked[i] ? 1 : 0;
    unlocked[0] = 1; unlocked[1] = 1;        /* Mr. and Miss Domino are always there */
    if (unlocked[3] && unlocked[4]) unlocked[5] = 1;   /* Pierre and D-M-?0 there: AIDOM and the BATTLEFIELD are open */
    if (!bonus_open()) unlocked[5] = 0;
    character = (s->character < NCHAR && unlocked[s->character]) ? s->character : 0;
    speed_sel = s->speed ? 1 : 0; lay_mode = s->lay <= 4 ? s->lay : 0;
    btn_a[0] = lay_mode; for (int i = 1; i < SAVE_ACTIONS; i++) btn_a[i] = s->btn[i] <= 7 ? s->btn[i] : i - 1;
    sound_bgm = s->bgm <= 10 ? s->bgm : 8; sound_se = s->se <= 10 ? s->se : 8; sound_voice = s->voice <= 10 ? s->voice : 8;
    continues = s->continues;
    for (int i = 0; i < NSTAGE; i++) { best_rank[i] = s->best_rank[i]; stage_best[i] = s->stage_best[i]; ta_best[i] = (int)s->ta_best[i]; }
    offer_ta = 0;
    for (int i = 0; i < 3; i++) player_name[i] = s->name[i] ? s->name[i] : ' ';
    total = 0;
    { int st = s->stage < NSTAGE ? s->stage : 0; if (st == NSTAGE - 1 && !bonus_open()) st = 0; load_stage(st); }
    load_character_anim(character);
    reset_level();
    have_save = 1;
}
/* the trick cutscene's effect shapes: a flash pad, a small fan of four sparks and a ring of four gold sparks
 * on the reacting gadget.  One short shot: the earlier second shot, reaction trail and large spark counts
 * doubled the cutscene time and pushed the frame rate below 30 fps. */
static void draw_cut_fx(void) {
    if (state != ST_CUT || cut_g < 0 || cut_g >= cp->ngad || cut_t >= CUT_CUT) return;
    static const uint8_t FXCOL[NSTAGE][3] = {
        {250, 214, 64}, {230, 70, 60}, {250, 214, 64}, {236, 60, 180}, {240, 160, 80}, {186, 200, 80}, {250, 200, 40},
        {210, 196, 104} };
    int si = stage < 0 ? 0 : (stage >= NSTAGE ? NSTAGE - 1 : stage);
    int r0 = FXCOL[si][0], g0 = FXCOL[si][1], b0 = FXCOL[si][2];
    int g = cut_g, gr = gad[g].route, t = cut_t < CUT_CUT ? cut_t : CUT_CUT - 1;
    int glat = gad_lat(g);
    int gx, gz, ga; track_pos_r(gr, gad[g].s + 40, glat, &gx, &gz, &ga);
    int gy = ground_y_r(gr, gad[g].s + 40, glat);
    int sz = 260 + (t % 28) * 12, f = 14 - (t % 28) / 4; if (f < 4) f = 4;
    draw_floor_tile(gx, gy + 6, gz, (1024 - ga) & 4095, (r0 * f) >> 4, (g0 * f) >> 4, (b0 * f) >> 4, sz, -8);
    for (int k = 0; k < 4; k++) {                     /* fan of four sparks: bright core, stage colour rim */
        int ang = (k * 1024 + 180) & 4095, v = 180 + (k & 1) * 90;
        int u = t - 4; if (u < 0) u = 0; if (u > 20) u = 20;
        int px = gx + ((COS(ang) * v) >> 12) * u / 14, pz = gz + ((SIN(ang) * v) >> 12) * u / 14;
        int py = gy + 60 + u * 10 - u * u / 9; if (py < gy + 10) py = gy + 10;
        int hs = 30 - u / 4; if (hs < 6) hs = 6;
        draw_diamond(px, py, pz, hs, r0, g0, b0);
        draw_diamond(px, py, pz, hs / 2, 255, 255, 255);
    }
    for (int k = 0; k < 4; k++) {                     /* ring of four gold sparks circling the pad */
        int ang = (k * 1024 + t * 40) & 4095;
        int px = gx + ((COS(ang) * 150) >> 12), pz = gz + ((SIN(ang) * 150) >> 12);
        int py = gy + 40 + ((SIN((ang * 2 + t * 90) & 4095) * 30) >> 12);
        draw_diamond(px, py, pz, 18, 255, 214, 72);
        draw_diamond(px, py, pz, 8, 255, 250, 200);
    }
}
/* B5: the trick pads are painted in the stage's own floor materials (painted tiles, not white debug pads) */
static const int PADMAT[NSTAGE][3] = {
    {206, 190, 150}, {246, 206, 86}, {196, 84, 72}, {92, 64, 170}, {226, 186, 128}, {86, 146, 100}, {120, 110, 96}, {92, 150, 96}
};
/* ---- the grid board (the original's floor-cell board) -------------------------------------------------- */
/* The original's course is a board of 100 x 100 unit square cells on the world grid (tools/overlay_dis.py:
 * CELL = 100; shots/orig_events/orig_play_band_8300.png, orig_play_lay_8600.png, stage1_lap_2.png); every
 * walkable cell is a separate square tile in a two-tone checker, so the player can count the cells and see
 * exactly where each domino will stand.  Each stage has its own tile material, as the original's rooms do:
 * gold wood planks, a blue/white chessboard in a wood frame, a red rug with gold trim, a green numbered
 * board, arcade neon, beach sand, station steel, factory iron, the battlefield field, concrete slabs and
 * glazed floor tiles.  The Quick Mart (stage 1) repeats the original stage 1's boards in turn round the
 * room: wood planks, chessboard, red rug, green numbered board (quarter of the main loop each).
 * The board is the lane (up to 3 cells each side) plus one outer ring cell each side where the stage's
 * objects stand (the original's chess pieces and dice sit on the board's outer squares). */
typedef struct { unsigned char seam[3], lite[3], dark[3], det[3], style; } bmat_t;
static const bmat_t BMAT[11] = {
    {{44,28,12},{236,196,108},{148,98,40},{112,68,26},0},      /* 0 gold wood planks (grain lines) */
    {{84,54,28},{244,246,250},{28,54,172},{196,200,214},1},    /* 1 blue/white chessboard in a wood frame */
    {{88,56,20},{230,78,86},{138,26,52},{246,206,94},2},       /* 2 red rug with gold trim */
    {{16,52,28},{86,178,98},{28,88,50},{250,224,90},3},        /* 3 green numbered board (corner pips) */
    {{14,12,38},{124,116,252},{42,36,130},{196,192,255},4},    /* 4 arcade neon */
    {{96,68,36},{246,216,150},{166,126,70},{150,112,60},5},    /* 5 beach sand (ripple lines) */
    {{36,38,50},{184,190,206},{82,88,108},{230,234,242},6},    /* 6 station steel (rivets) */
    {{30,24,14},{198,168,70},{94,72,28},{52,42,22},7},         /* 7 factory iron (hazard edges) */
    {{28,40,20},{160,192,102},{58,92,44},{206,216,150},8},     /* 8 battlefield field */
    {{56,54,50},{214,210,200},{128,124,116},{96,92,86},9},     /* 9 concrete slabs (aggregate specks) */
    {{40,48,54},{240,240,226},{60,138,152},{182,214,220},10},  /* 10 glazed tile floor (highlight edge) */
};
static int board_mat(int r, int s, int L) {
    if (stage <= 0) {
        if (r > 0) return 0;                 /* branches: the wood planks */
        int q = L > 0 ? (s * 4) / L : 0; if (q > 3) q = 3;
        return q;                            /* 0 wood, 1 chessboard, 2 red rug, 3 green numbered board */
    }
    static const signed char BM[NSTAGE] = {0, 10, 1, 4, 0, 9, 7, 8};
    int si = stage; if (si < 0) si = 0; if (si >= NSTAGE) si = NSTAGE - 1;
    return BM[si];
}
static void board_quad(int r, int s, int lat, int y, int hs, int hl, int cr, int cg, int cb, int zbias) {
    int x0, z0, x1, z1, x2, z2, x3, z3, a;
    track_pos_r(r, s - hs, lat - hl, &x0, &z0, &a);
    track_pos_r(r, s + hs, lat - hl, &x1, &z1, &a);
    track_pos_r(r, s + hs, lat + hl, &x2, &z2, &a);
    track_pos_r(r, s - hs, lat + hl, &x3, &z3, &a);
    draw_floor_quadw(y, x0, z0, x1, z1, x2, z2, x3, z3, cr, cg, cb, zbias);
}
static void draw_board_cell(int r, int s, int lat, int mat, int parity) {
    if (mat < 0) mat = 0; if (mat > 10) mat = 10;
    const bmat_t *m = &BMAT[mat];
    int f = parity & 1;
    const unsigned char *tc = f ? m->dark : m->lite;
    const unsigned char *d = m->det;
    int cx, cz, ca; track_pos_r(r, s, lat, &cx, &cz, &ca);
    int y = ground_y_r(r, s, lat) + 3;
    /* the dark seam cell and the square tile are curved quads between the cell edges: they follow the rounded
     * track with no gaps and no overlaps, so every cell is still one clear square the player can count */
    board_quad(r, s, lat, y, 50, 50, m->seam[0], m->seam[1], m->seam[2], 4);
    board_quad(r, s, lat, y, 44, 44, tc[0], tc[1], tc[2], ZB_BAND);
    /* printed surface detail in the cell's own frame (yaw aligns local z with the way the track runs) */
    set_object(cx, y, cz, (1024 - ca) & 4095, 0);
    switch (m->style) {
    case 0:   /* wood: two grain lines */
        floor_quad_m(0, -20, 40, 2, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(6, 16, 24, 2, d[0], d[1], d[2], ZB_BAND);
        break;
    case 2:   /* rug: gold woven trim on two edges */
        floor_quad_m(0, -43, 44, 3, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(-43, 0, 3, 44, d[0], d[1], d[2], ZB_BAND);
        break;
    case 3:   /* numbered board: a corner pip (gold on dark cells, dark green on light cells) */
        if (f) floor_quad_m(27, 27, 6, 6, d[0], d[1], d[2], ZB_BAND);
        else floor_quad_m(27, 27, 6, 6, 26, 84, 44, ZB_BAND);
        break;
    case 5:   /* sand: two ripple lines */
        floor_quad_m(0, -14, 36, 2, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(0, 14, 36, 2, d[0], d[1], d[2], ZB_BAND);
        break;
    case 6:   /* steel plates: four rivets */
        floor_quad_m(-32, -32, 4, 4, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(32, -32, 4, 4, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(-32, 32, 4, 4, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(32, 32, 4, 4, d[0], d[1], d[2], ZB_BAND);
        break;
    case 7:   /* iron: dark hazard strips on two edges */
        floor_quad_m(0, -40, 44, 4, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(-40, 0, 4, 44, d[0], d[1], d[2], ZB_BAND);
        break;
    case 8:   /* field: a small dark tuft on light cells */
        if (!f) floor_quad_m(0, 0, 8, 8, d[0], d[1], d[2], ZB_BAND);
        break;
    case 9:   /* concrete slabs: three small aggregate specks */
        floor_quad_m(-25, -20, 3, 3, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(20, 24, 3, 3, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(25, -9, 2, 2, d[0], d[1], d[2], ZB_BAND);
        break;
    case 10:  /* glazed tiles: a pale highlight along two edges */
        floor_quad_m(0, -38, 38, 2, d[0], d[1], d[2], ZB_BAND);
        floor_quad_m(-38, 0, 2, 38, d[0], d[1], d[2], ZB_BAND);
        break;
    default: break;
    }
}
/* a plain curved tile patch between s0 and s1 (no printed detail): used to finish the last open-branch cell so
 * the branch board reaches its join with no uncovered strip */
static void draw_board_span(int r, int s0, int s1, int lat, int mat, int parity) {
    if (mat < 0) mat = 0; if (mat > 10) mat = 10;
    if (s1 <= s0) return;
    const bmat_t *m = &BMAT[mat];
    const unsigned char *tc = (parity & 1) ? m->dark : m->lite;
    int sm = (s0 + s1) / 2, hs = (s1 - s0) / 2;
    if (hs < 1) return;
    int y = ground_y_r(r, sm, lat) + 3;
    board_quad(r, sm, lat, y, hs, 50, m->seam[0], m->seam[1], m->seam[2], 4);
    board_quad(r, sm, lat, y, hs, 44, tc[0], tc[1], tc[2], ZB_BAND);
}
/* the whole lane board: every lane column (the lane plus one outer ring cell each side, lat = m*100) walked in
 * 100-unit steps along the route.  Each cell is a curved quad between its s and lat edges (draw_board_cell), so
 * the checker strip follows the rounded track smoothly with no gaps, no doubled cells and one clear square per
 * 100-unit step; on a legacy chamfer corner the test is still the diagonal cell row.  Branches are drawn first
 * and the main loop last, so the main loop's full 100-unit cell owns each fork/join cell; every open branch
 * cell covers its part of the branch and a short end cap finishes any remainder up to the join. */
static void draw_board(void) {
    for (int pass = 0; pass < 2; pass++) {
        int r0 = pass == 0 ? 1 : 0, r1 = pass == 0 ? cp->nbr : 0;
        for (int r = r0; r <= r1; r++) {
            int L = route_len(r);
            if (L < 100) continue;
            int hw = cp->lane > 60 && cp->lane < LAT_MAX - 40 ? cp->lane : LANE_DEF;
            int nc = hw / 100 + 1; if (nc < 2) nc = 2; if (nc > 4) nc = 4;   /* lane columns + the outer ring cell */
            for (int m = -nc; m <= nc; m++) {
                int last_s = 0;
                for (int s = 0; s < L; s += 100) {
                    int x, z, a; track_pos_r(r, s, m * 100, &x, &z, &a);
                    last_s = s;
                    if (!visible(x, z, 90)) continue;
                    draw_board_cell(r, s, m * 100, board_mat(r, s, L), (s / 100 + m) & 1);
                }
                if (r > 0) {
                    int e = last_s + 50;
                    if (e < L) {
                        int cx, cz, ca, sm = (e + L) / 2;
                        track_pos_r(r, sm, m * 100, &cx, &cz, &ca);
                        if (visible(cx, cz, 90))
                            draw_board_span(r, e, L, m * 100, board_mat(r, last_s, L), (last_s / 100 + m) & 1);
                    }
                }
            }
        }
    }
}
/* the gold direction marker: a small plain gold kite lying flat on the lane cell ahead of Mr. Domino,
 * pointing from that cell to the next cell on his route.  The original shows a small gold kite with a darker
 * folded half and no outline flat on the floor ahead of him (shots/orig_events/orig_play_band_8300.png,
 * orig_play_band_9500.png); drawing it as an arrowhead, and the cell it sits on, are this build's reading
 * (docs/MR_DOMINO_ORIGINAL_BOARD_AND_TILES.md).  The vector points from the cell ahead to the next one, so the
 * head follows the rounded track exactly. */
static void draw_dir_arrow(int x, int y, int z, int dx, int dz) {
    if (dx == 0 && dz == 0) return;
    int ang = ang_to(dx, dz), ux = COS(ang), uz = SIN(ang);   /* unit direction in 4096ths */
    int px = -uz, pz = ux;                                      /* sideways unit vector */
    const int tip = 34, back = -26, side = 28, notch = -7;
    int yy = y + 6;
    int tX = x + ((ux * tip) >> 12), tZ = z + ((uz * tip) >> 12);
    int lX = x + ((ux * back) >> 12) + ((px * side) >> 12), lZ = z + ((uz * back) >> 12) + ((pz * side) >> 12);
    int rX = x + ((ux * back) >> 12) - ((px * side) >> 12), rZ = z + ((uz * back) >> 12) - ((pz * side) >> 12);
    int nX = x + ((ux * notch) >> 12), nZ = z + ((uz * notch) >> 12);
    draw_floor_quadw(yy, tX, tZ, lX, lZ, nX, nZ, tX, tZ, 252, 214, 64, ZB_ARROW);
    draw_floor_quadw(yy, tX, tZ, nX, nZ, rX, rZ, tX, tZ, 206, 158, 36, ZB_ARROW);   /* darker folded half */
}
static void draw_world(void) {
    set_object(0, 0, 0, 0, 0);
    /* the course board: a checkerboard of 100-unit square cells (the original's floor-cell board), on the main
     * loop and on every branch (a branch shares the main lane's fork and join cells, so the grid is one board) */
    draw_board();
    /* the gold direction arrowhead on the lane cell ahead of the player */
    if (state == ST_RUN) {
        int ps = cur_s(PS), al = rail_lat(plat), ar = route, as = cell_s(ps) + 200;
        if (ar > 0) {                                  /* open branch: past its end the arrow continues on the main loop after the join */
            int bl = route_len(ar);
            if (as >= bl) { as = cp->br[ar - 1].join_s + (as - bl); ar = 0; }
            as = wrap_r(ar, as);
        } else as = wrap_r(ar, as);
        int ax, az, aa; board_cell_r(ar, as, al, &ax, &az, &aa);
        int bx = ax, bz = az, fnd = 0;
        for (int dn = 100; dn <= 300 && !fnd; dn += 100) {   /* the next cell ahead (diagonal rows can repeat a cell) */
            int ns = ar > 0 ? (as + dn >= route_len(ar) ? route_len(ar) - 1 : as + dn) : wrap_r(ar, as + dn);
            board_cell_r(ar, ns, al, &bx, &bz, &aa);
            if (bx != ax || bz != az) fnd = 1;
        }
        draw_dir_arrow(ax, ground_y_r(ar, as, al), az, bx - ax, bz - az);
    }
    /* the stage rule's floor zone (freezer, lift, spill, conveyor): the square cells of the zone in a tinted
     * two-tone checker, so the zone still reads as one cell grid */
    {
        static const int RC[4][3] = {{58, 96, 150}, {150, 120, 54}, {110, 72, 150}, {140, 112, 40}};
        int ci = cp->rule == RULE_FREEZER ? 0 : cp->rule == RULE_LIFT ? 1 : cp->rule == RULE_SPILL ? 2 : cp->rule == RULE_CONVEYOR ? 3 : -1;
        if (ci >= 0 && cp->rlen >= 100) {
            int L = cp->len;
            int hw = cp->lane > 60 && cp->lane < LAT_MAX ? cp->lane : LANE_DEF;
            int nc = hw / 100; if (nc < 1) nc = 1; if (nc > 3) nc = 3;
            for (int m = -nc; m <= nc; m++) {
                for (int s = 0; s < L - 50; s += 100) {
                    int ds = s - cp->rs; if (ds < 0) ds += L;
                    if (ds >= cp->rlen) continue;
                    int cx, cz, ca; track_pos_r(0, s, m * 100, &cx, &cz, &ca);
                    if (!visible(cx, cz, 80)) continue;
                    /* the zone keeps the board's checker parity, in two strong tones of its colour, and its
                     * cells follow the rounded track like the board cells so the path stays clear */
                    int f = ((s / 100 + m) & 1) ? 4 : 8;
                    board_quad(0, s, m * 100, ground_y_r(0, s, m * 100) + 4, 44, 44,
                               (RC[ci][0] * f) >> 3, (RC[ci][1] * f) >> 3, (RC[ci][2] * f) >> 3, -6);
                }
            }
        }
    }
    set_object(0, 0, 0, 0, 0);   /* put the world back before the floor */
    /* the floor slab at ZB_FLOOR (60): well behind the board cells (seam 4, tile -4), the rule zone and the
     * shadows (-6) and the pads and markers (-8 .. -12); props, dominoes and the character (0, 0, -30) stay in
     * front of it. */
    for (int i = 0; i < nfloor; i++) { const OHDR *h = floorO[i].h; if (visible(h->cx, h->cz, h->r - 100)) draw_obj(&floorO[i], 0, ZB_FLOOR); }
    /* dominoes: pips face the way he runs (not at the player), and they fall the way he ran */
    for (int i = 0; i < ndom && state != ST_CUT; i++) {
        dom_t *d = &dom[i]; if (!visible(d->x, d->z, 120)) continue;
        int tilt = d->tilt;
        if (d->state != 2) draw_floor_tile(d->x, d->y + 3, d->z, (1024 - d->a) & 4095, 58, 44, 26, 50, -6);   /* small soft foot shadow: it no longer covers the whole cell tile */
        set_object(d->x, d->y + STAGES[stage].dom_dy, d->z, (1024 - d->a) & 4095, tilt);   /* pips face the way he runs: the player sees their backs */
        clut_ov = DOMCLUT; draw_obj(&propO[STAGES[stage].pdom], 0, 0); clut_ov = -1;
    }
    /* the original's pre-placed green dominoes: a short row standing on the board's outer ring at the start
     * (decorative; the player's own white dominoes are the ones that fall) */
    if (state != ST_TITLE && state != ST_CARD) {
        int hw = cp->lane > 60 && cp->lane < LAT_MAX - 40 ? cp->lane : LANE_DEF;
        int gl = cell_lat(-(hw + 100));
        for (int k = 0; k < 4; k++) {
            int gs = 100 + k * 100, gx, gz, ga;
            board_cell_r(0, gs, gl, &gx, &gz, &ga);
            if (!visible(gx, gz, 140)) continue;
            int gy = ground_y_r(0, gs, gl);
            draw_floor_tile(gx, gy + 3, gz, (1024 - ga) & 4095, 30, 40, 24, 50, -6);
            set_object(gx, gy + STAGES[stage].dom_dy, gz, (1024 - ga) & 4095, 0);
            clut_ov = DOMCLUT_GRN; draw_obj(&propO[STAGES[stage].pdom], 0, 0); clut_ov = -1;
        }
    }
    /* domino-place pads (flashing marker + chevron tile prop) and the trick gadget beside each one */
    for (int g = 0; g < cp->ngad; g++) {
        if (state == ST_CUT && g != cut_g) continue;   /* close-up: only the reacting gadget, no surrounding clutter */
        int gr = gad[g].route;
        int x, z, a; board_cell_r(gr, gad[g].s, gad[g].lat, &x, &z, &a);
        if (!visible(x, z, 200)) continue;
        int y = ground_y_r(gr, gad[g].s, gad[g].lat);
        int yawp = (1024 - a) & 4095;   /* the pad square and its picture follow the rounded cell's direction */
        /* the switch tile: one flat printed square cell like the original's floor switches: a plain state
         * colour square with the gadget's own picture on it (no rim, no ring, no floating gem) */
        {
            int cr, cg, cb;
            if (gad[g].fired) { cr = 96; cg = 92; cb = 100; }
            else if (gad[g].armed) { cr = 70; cg = 240; cb = 100; }
            else if (gad[g].required) { cr = 255; cg = 64; cb = 48; }
            else { cr = 70; cg = 210; cb = 255; }
            int lit = gad[g].fired ? 6 : 8;
            draw_floor_quad(x, y + 5, z, yawp, 0, 0, 44, 44, (cr * lit) >> 3, (cg * lit) >> 3, (cb * lit) >> 3, -9);
            {
                int u0, v0, u1, v1, ptsb, pclut, dim = gad[g].fired ? 112 : 128;
                if (gad[g].itsb) {
                    draw_floor_tex(x, y + 6, z, yawp, gad[g].iu0, gad[g].iv0, gad[g].iu1, gad[g].iv1, 36, 36,
                                   gad[g].itsb, gad[g].iclut, dim, -11);
                } else if (prop_face(&propO[gad[g].prop], &u0, &v0, &u1, &v1, &ptsb, &pclut)) {
                    int du = u1 - u0 + 1, dv = v1 - v0 + 1, w = 76, h = 76;
                    if (du > 0 && dv > 0) { h = 76 * dv / du; if (h > 76) { h = 76; w = 76 * du / dv; } }
                    if (w < 24) w = 24; if (h < 24) h = 24;
                    draw_floor_tex(x, y + 6, z, yawp, u0, v0, u1, v1, w / 2, h / 2, ptsb, pclut, dim, -11);
                }
            }
        }
        /* the gadget's cutscene reaction (stage JSON "fx"): its own move instead of the old generic hop */
        int hop = 0, spin = 0, tilt = 0, adv = 0, latadv = 0;
        if (gad[g].fired && state == ST_CUT && g == cut_g) {
            int t = cut_t * 64 / CUT_LEN, fx = gad[g].fx, a = gad[g].fa, b2 = gad[g].fb;   /* fit the 64-frame reaction into the 30-frame shot */
            if (fx == FX_TOPPLE) { int d = a > 0 ? a : 1150; tilt = t * t * d / (48 * 48); if (tilt > d) tilt = d; hop = tilt > 500 ? (tilt - 500) / 9 : 0; }
            else if (fx == FX_SPIN) { int tr = b2 > 0 ? b2 : 8; spin = (t * tr * 68) & 4095; hop = (SIN((t & 31) * 128) * (a > 0 ? a : 40)) >> 12; if (hop < 0) hop = -hop; }
            else if (fx == FX_SLIDE) { int d = a > 0 ? a : 420; adv = t * d / 96; hop = (SIN((t & 15) * 256) * 30) >> 12; if (hop < 0) hop = -hop; tilt = (t * 5) & 255; }
            else if (fx == FX_BURST) { int u = t < 52 ? t : 52; hop = (SIN(u * 512 / 52) * (a > 0 ? a : 360)) >> 12; if (hop < 0) hop = 0; spin = (t * (b2 > 0 ? b2 : 4) * 64) & 4095; }
            else if (fx == FX_RISE) { int h = a > 0 ? a : 300, hold = b2 > 0 ? b2 : 40; hop = t < 60 ? t * h / 60 : (t < 60 + hold ? h : h - (t - 60 - hold) * h / 34); if (hop < 0) hop = 0; spin = (t * 20) & 4095; }
            else if (fx == FX_SWING) { int amp = a > 0 ? a : 520, sp = b2 > 0 ? b2 : 6; tilt = (SIN(t * sp * 11) * amp) >> 12; hop = (SIN(t * 80) * 20) >> 12; if (hop < 0) hop = -hop; }
            else if (fx == FX_SHAKE) { int amp = a > 0 ? a : 18, cyc = b2 > 0 ? b2 : 6; spin = ((SIN(t * cyc * 30) * amp * 4) >> 12) & 4095; hop = ((t & 1) && t < 70) ? amp + 6 : 0; }
            else if (fx == FX_FLIP) { int h = a > 0 ? a : 320, cyc = b2 > 0 ? b2 : 48; hop = (SIN((t % cyc) * 4096 / cyc) * h) >> 12; if (hop < 0) hop = 0; tilt = (t * 4096 / cyc) & 4095; }
            else if (fx == FX_PRESS) { int d = a > 0 ? a : 90, hold = b2 > 0 ? b2 : 16; hop = t < hold ? -d * t / hold : (t < hold + 18 ? -d + (t - hold) * d / 18 : 0); }
            else if (fx == FX_ROLL) { int d = a > 0 ? a : 300; latadv = -gad_side(g) * t * d / 96; tilt = (t * 64) & 4095; }
            else if (fx == FX_POUR) { int ang = a > 0 ? a : 560, hold = b2 > 0 ? b2 : 24; tilt = t < 18 ? t * ang / 18 : (t < 18 + hold ? ang : ang - (t - 18 - hold) * ang / 30); if (tilt < 0) tilt = 0; }
            else { int ph = t % 56; hop = (SIN(ph * 512 / 56) * (a > 0 ? a : 300)) >> 12; if (hop < 0) hop = 0; spin = (t * (b2 > 0 ? b2 : 2) * 20) & 4095; }
        }
        int glat = gad_lat(g) + latadv;
        int gx, gz, ga; track_pos_r(gr, gad[g].s + 40 + adv, glat, &gx, &gz, &ga);
        const OBJ *gp = &propO[gad[g].prop];
        int glift = 0; for (int k = 0; k < gp->h->nv; k++) if (gp->v[k].vy < glift) glift = gp->v[k].vy;   /* rest the model's base on the floor */
        set_object(gx, ground_y_r(gr, gad[g].s + 40 + adv, glat) - glift + hop, gz, spin, tilt); draw_obj(gp, 0, 0);
    }
    /* the stage's intruder (jama): one of the other heroes (an unlocked character not in play), running along its
     * stretch of lane with that hero's own mesh, texture and run clip, as the original's unselected-character jama */
    {
        const obs_def_t *od = &cp->obs; int os = wrap_r(0, (obs_pos14 + 7) / 14), ox, oz, oa;
        track_pos_r(0, os, od->lat, &ox, &oz, &oa);
        if (visible(ox, oz, 200)) {
            int yaw = (((1024 - oa) & 4095) + (obs_dir < 0 ? 2048 : 0)) & 4095;
            hero_pips = 0;
            draw_hero(intruder_who(), ox, ground_y_r(0, os, od->lat), oz, yaw, 1, frame_no >> 2);
            hero_pips = 1;
        }
    }
    /* stage floor tiles: the original's sprites (sheet = char_tex right half, tpage 14, with the original's own
     * gradient CLUTs from tiles.bin) for every kind the original has: mint cross = RECOVER (vanishes when used),
     * pink diamond R = RESET, blue chevrons = ACCEL, orange zigzag = DECEL, red target = HINT.  The other decoded
     * kinds have no original sprite and keep a plain colour pad.  Every tile sits in a pulsing rim of its own colour
     * with a bobbing gem over it so it reads on any floor, and flashes white when it fires. */
    for (int i = 0; i < cp->ntile && state != ST_CUT; i++) {
        if (tiles[i].kind == TK_RECOVER && tiles[i].used) continue;
        int tr = tiles[i].route;
        int x, z, a; board_cell_r(tr, tiles[i].s, tiles[i].lat, &x, &z, &a);
        if (!visible(x, z, 160)) continue;
        int kind = tiles[i].kind, on = (frame_no >> 3) & 1;
        int ty = ground_y_r(tr, tiles[i].s, tiles[i].lat), yw = (1024 - a) & 4095;
        int tc[3] = { 120, 236, 140 };
        if (kind == TK_RESET) { tc[0] = 250; tc[1] = 110; tc[2] = 200; }
        else if (kind == TK_ACCEL) { tc[0] = 96; tc[1] = 176; tc[2] = 255; }
        else if (kind == TK_DECEL) { tc[0] = 255; tc[1] = 160; tc[2] = 70; }
        else if (kind == TK_HINT) { tc[0] = 250; tc[1] = 226; tc[2] = 90; }
        else if (kind == TK_STALL) { tc[0] = 180; tc[1] = 180; tc[2] = 196; }
        else if (kind == TK_DRAG) { tc[0] = 250; tc[1] = 190; tc[2] = 60; }
        else if (kind == TK_GOAL) { tc[0] = 240; tc[1] = 240; tc[2] = 240; }
        else if (kind == TK_JUMP) { tc[0] = 90; tc[1] = 220; tc[2] = 110; }
        else if (kind == TK_DROP) { tc[0] = 180; tc[1] = 90; tc[2] = 240; }
        else if (kind == TK_DRAIN) { tc[0] = 100; tc[1] = 190; tc[2] = 240; }
        /* flat printed tile sprites directly on the cell (the original's floor tiles are decals on the board,
         * with no frame, ring or floating gem); a white flash behind the sprite when it fires */
        if (tile_hit_t[i] > 0) draw_floor_quad(x, ty + 4, z, yw, 0, 0, 44, 44, 255, 255, 255, -10);
        if (kind == TK_RECOVER) draw_floor_tex(x, ty + 5, z, yw, 128, 32, 159, 63, 40, 40, TILES_TPAGE, TILES_CLUT(0), 128, -11);
        else if (kind == TK_RESET) draw_floor_tex(x, ty + 5, z, yw, 32, 0, 63, 31, 40, 40, TILES_TPAGE, TILES_CLUT(1), 128, -11);
        else if (kind == TK_ACCEL) draw_floor_tex(x, ty + 5, z, yw, 0, 32, 31, 63, 40, 40, TILES_TPAGE, TILES_CLUT(2), on ? 128 : 112, -11);
        else if (kind == TK_DECEL) draw_floor_tex(x, ty + 5, z, yw, 96, 32, 127, 63, 40, 40, TILES_TPAGE, TILES_CLUT(3), on ? 128 : 112, -11);
        else if (kind == TK_HINT) draw_floor_tex(x, ty + 5, z, yw, 224, 64, 255, 95, 40, 40, TILES_TPAGE, TILES_CLUT(4), on ? 128 : 112, -11);
        else {
            draw_floor_quad(x, ty + 5, z, yw, 0, 0, 38, 38, tc[0], tc[1], tc[2], -11);
            draw_floor_quad(x, ty + 5, z, yw, 0, 0, 24, 24, 250, 250, 245, -11);
            draw_floor_quad(x, ty + 5, z, yw, 0, 0, 10, 10, tc[0], tc[1], tc[2], -11);
        }
    }
    /* static scenery: the stage overlay's prop list (world x, y, z, model index and angle) */
    for (int i = 0; i < STAGES[stage].nscen; i++) {
        const scen_t *sc = &STAGES[stage].scen[i];
        if (sc->model >= nprop || !visible(sc->x, sc->z, 220)) continue;
        set_object(sc->x, sc->y, sc->z, sc->yaw, 0); draw_obj(&propO[sc->model], 0, 0);
    }
    draw_cut_fx();
    if (state != ST_CUT) draw_character(player_clip(), state == ST_RUN ? (reel_t > 0 ? (REEL_LEN - reel_t) >> 2 : pframe) : 0, 0);
}

/* ---------------------------------------------------------------- HUD + front-end screens (block letters) */
/* a filled disc of 1-pixel-high tiles, for the round trick lamps */
static void ui_disc(int cx, int cy, int r, int cr, int cg, int cb) {
    /* two-pixel-high bands: the same disc with half the 2D tiles, so the HUD fits the 30 fps frame budget */
    for (int dy = -r; dy <= r; dy += 2) {
        int v = r * r - dy * dy, hw = r; while (hw * hw > v) hw--;
        int h = dy == r ? 1 : 2;
        rect(cx - hw, cy + dy, hw * 2 + 1, h, cr, cg, cb);
    }
}
/* project a world point to the screen with the camera that is set (0 when it is behind the camera or too close) */
static int world_to_screen(int x, int y, int z, int *sx, int *sy) {
    SVECTOR v; struct { short x, y; } s; int sz;
    v.vx = (short)x; v.vy = (short)y; v.vz = (short)z; v.pad = 0;
    set_object(0, 0, 0, 0, 0);
    BARRIER(); gte_ldv0(&v); gte_rtps(); gte_stsz(&sz);
    if (sz < 30) return 0;
    gte_stsxy(&s);
    *sx = s.x; *sy = s.y;
    return 1;
}
/* the player's 3-glyph high-score name (NAME ENTRY!), shown on the ranking's YOU row and saved */
static const char *name_str(void) {
    static char nb[4];
    nb[0] = (char)player_name[0]; nb[1] = (char)player_name[1]; nb[2] = (char)player_name[2]; nb[3] = 0;
    return nb;
}
/* TIME ATTACK clock text: frames at 60 Hz as M:SS.CC */
static void ta_str(char *b, int f) {
    if (f < 0) f = 0;
    sprintf(b, "TIME %d:%02d.%02d", f / 3600, (f / 60) % 60, (f % 60) *100 / 60);
}
/* the original's HUD in play, icons and numbers only (40th build look): green gem over the chain-link stamina
 * pole and the round silver trigger beads top left, orange score with the small word "points" top right, domino
 * tile + yellow triangle + pieces left bottom right.  The stage rule cue, ACCEL popup, TIME ATTACK clock and the
 * optional mini-map are this build's additions. */
static void hud_lamp(int cx, int cy, int r, int r_, int g_, int b_, int lit) {
    ui_disc(cx, cy, r + 1, 16, 18, 26);
    ui_disc(cx, cy, r, 156, 160, 168);
    rect(cx - r + 2, cy - r + 2, 2, 2, 228, 232, 240);
    if (lit) {
        ui_disc(cx, cy, r - 2, r_, g_, b_);
        ui_disc(cx, cy, r - 4, r_ + (255 - r_) / 2, g_ + (255 - g_) / 2, b_ + (255 - b_) / 2);
        rect(cx - 2, cy - 2, 2, 2, 255, 250, 220);
    } else {
        ui_disc(cx, cy, r - 2, 62, 66, 78);
        ui_disc(cx, cy, r - 3, 118, 122, 134);
        ui_disc(cx, cy, r - 4, 34, 36, 48);
    }
}
/* ---------------------------------------------------------------- course mini-map */
/* A small fixed map of the main loop in the bottom-left corner: the course outline, the start line, the
 * required trick pads and the player's own dot with a short cyan arrow pointing the way he is heading.  The
 * chase camera turns with every bend and the old route zigzagged, so the owner could not tell which way the
 * course went; the map is a fixed picture of the loop that does not turn. */
#define MAP_X 6
#define MAP_Y 174
#define MAP_W 76
#define MAP_H 58
static const part_t *map_cp;
static int map_n, map_x0, map_z0, map_sc, map_ox, map_oy;
static short map_px[80], map_py[80];
static int map_rawx[80], map_rawz[80];
static void map_build(void) {
    map_cp = cp; map_n = 0;
    if (!cp || cp->len <= 0) return;
    int L = cp->len, step = L < 9000 ? 100 : 200, n = 0;
    for (int s = 0; s < L && n < 70; s += step) {
        int x, z, a; track_pos_r(0, s, 0, &x, &z, &a);
        map_rawx[n] = x; map_rawz[n] = z; n++;
    }
    map_n = n;
    int x0 = 32767, x1 = -32767, z0 = 32767, z1 = -32767;
    for (int i = 0; i < n; i++) {
        if (map_rawx[i] < x0) x0 = map_rawx[i]; if (map_rawx[i] > x1) x1 = map_rawx[i];
        if (map_rawz[i] < z0) z0 = map_rawz[i]; if (map_rawz[i] > z1) z1 = map_rawz[i];
    }
    int dx = x1 - x0; if (dx < 1) dx = 1;
    int dz = z1 - z0; if (dz < 1) dz = 1;
    int mw = MAP_W - 10, mh = MAP_H - 10;
    int sc = (mw << 8) / dx, sc2 = (mh << 8) / dz; if (sc2 < sc) sc = sc2;
    map_x0 = x0; map_z0 = z0; map_sc = sc;
    map_ox = MAP_X + 5 + (mw - ((dx * sc) >> 8)) / 2;
    map_oy = MAP_Y + 5 + (mh - ((dz * sc) >> 8)) / 2;
    for (int i = 0; i < n; i++) {
        map_px[i] = (short)(map_ox + (((map_rawx[i] - x0) * sc) >> 8));
        map_py[i] = (short)(map_oy + (((map_rawz[i] - z0) * sc) >> 8));
    }
}
static int map_pt(int wx, int wz, int *px, int *py) {
    if (!map_sc) return 0;
    *px = map_ox + (((wx - map_x0) * map_sc) >> 8);
    *py = map_oy + (((wz - map_z0) * map_sc) >> 8);
    return 1;
}
static void map_line(int xa, int ya, int xb, int yb, int w, int r, int g, int b) {
    int dx = xb - xa, dy = yb - ya;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    int n = ax > ay ? ax : ay; if (n < 1) n = 1;
    for (int i = 0; i <= n; i++) rect(xa + dx * i / n, ya + dy * i / n, w, w, r, g, b);
}
static void map_dot(int px, int py, int r, int g, int b) {
    rect(px - 3, py - 3, 7, 7, 10, 12, 22);
    rect(px - 2, py - 2, 5, 5, r, g, b);
}
static void map_draw(void) {
    if (!cp || cp->len <= 0) return;
    if (map_cp != cp) map_build();
    if (map_n < 2) return;
    panel(MAP_X, MAP_Y, MAP_W, MAP_H);
    ui_tile(MAP_X, MAP_Y, MAP_W, 1, 80, 92, 128, 0); ui_tile(MAP_X, MAP_Y + MAP_H - 1, MAP_W, 1, 80, 92, 128, 0);
    ui_tile(MAP_X, MAP_Y, 1, MAP_H, 80, 92, 128, 0); ui_tile(MAP_X + MAP_W - 1, MAP_Y, 1, MAP_H, 80, 92, 128, 0);
    for (int i = 0; i < map_n; i++) { int j = (i + 1) % map_n; map_line(map_px[i], map_py[i], map_px[j], map_py[j], 3, 36, 30, 22); }
    for (int i = 0; i < map_n; i++) { int j = (i + 1) % map_n; map_line(map_px[i], map_py[i], map_px[j], map_py[j], 2, 248, 208, 92); }
    rect(map_px[0] - 2, map_py[0] - 2, 5, 5, 250, 250, 250);        /* the start line */
    for (int g = 0; g < cp->ngad && g < 12; g++) {                  /* required trick pads: red, orange armed, green fired */
        if (!gad[g].required || gad[g].route != 0) continue;
        int x, z, a, px, py; track_pos_r(0, gad[g].s, gad[g].lat, &x, &z, &a);
        if (!map_pt(x, z, &px, &py)) continue;
        int cr = 250, cg = 66, cb = 56;
        if (gad[g].fired) { cr = 96; cg = 236; cb = 120; } else if (gad[g].armed) { cr = 250; cg = 170; cb = 60; }
        map_dot(px, py, cr, cg, cb);
    }
    if (state == ST_RUN || state == ST_CHAIN || state == ST_CUT) {  /* the player and his heading */
        int ps = cur_s(PS), x, z, a, px, py;
        track_pos_r(route, ps, plat, &x, &z, &a);
        if (map_pt(x, z, &px, &py)) {
            int fx = COS(a), fz = SIN(a);
            int fl = fx < 0 ? -fx : fx, fa = fz < 0 ? -fz : fz; if (fa > fl) fl = fa;
            if (fl > 0) { fx = fx * 6 / fl; fz = fz * 6 / fl; }
            map_line(px, py, px + fx, py + fz, 2, 90, 226, 255);
            rect(px + fx - 2, py + fz - 2, 5, 5, 90, 226, 255);
            rect(px - 3, py - 3, 7, 7, 10, 12, 22);
            rect(px - 2, py - 2, 5, 5, 255, 255, 255);
        }
    }
}
static int map_on;        /* course mini-map overlay: off by default (the original shows none); OPTION toggles it */
static void hud_play(void) {
    char b[24];
    /* the original's in-play HUD, icons and numbers only: a green gem over a vertical string of grey links and
     * a row of round silver trigger beads top left, the orange score with the small italic word "points" top
     * right, the domino tile + yellow triangle + pieces left bottom right.  No panels and no POWER bar; the
     * stage rule cue, ACCEL popup, TIME ATTACK clock and the optional mini-map are this build's additions. */
    /* DAY LINKS: green gem over seven chain links, lit from the top by the stamina left (the last two red) */
    ui_disc(14, 17, 8, 16, 18, 26);
    ui_disc(14, 17, 7, 146, 150, 158);
    ui_disc(14, 17, 6, 46, 196, 104);
    ui_disc(13, 16, 4, 96, 236, 140);
    rect(10, 13, 3, 3, 236, 255, 224);
    {
        int dm = day_max(); if (dm < 1) dm = 1;
        int lit = (stam * 7 + dm - 1) / dm; if (lit < 0) lit = 0; if (lit > 7) lit = 7;
        for (int k = 0; k < 7; k++) {
            int y = 29 + k * 8, on = k < lit;
            int r = 48, gg = 50, bb = 62;
            if (on) { if (lit <= 2) { r = 250; gg = 84; bb = 66; } else if (lit <= 4) { r = 250; gg = 170; bb = 70; } else { r = 160; gg = 164; bb = 176; } }
            rect(8, y, 13, 9, 10, 10, 18);                                     /* dark gap between the links */
            rect(9, y + 1, 11, 7, r, gg, bb);                                 /* the link body */
            rect(10, y + 1, 9, 2, on ? 214 : 96, on ? 218 : 100, on ? 228 : 112);   /* top highlight */
            rect(12, y + 3, 5, 3, 10, 10, 18);                                /* the hole of the link */
        }
    }
    /* one round silver bead for each REQUIRED trick only (optional tricks stay on the course), as in the original */
    { int k = 0;
      for (int g = 0; g < cp->ngad && g < 12; g++) {
        if (!gad[g].required) continue;
        int cx = 36 + k * 15, cy = 21;
        if (gad[g].fired) hud_lamp(cx, cy, 6, 255, 220, 70, 1);
        else if (gad[g].armed) hud_lamp(cx, cy, 6, 246, 140, 52, 1);
        else hud_lamp(cx, cy, 6, 76, 80, 96, 0);
        k++;
      }
    }
    sprintf(b, "%d", score);                             /* score, top right in orange, with the italic word points */
    { int sw = big_w(b, 2), pw = lower_w("points", 1);
      big_text(SW - 8 - pw - 4 - sw, 7, 2, b, 252, 150, 54);
      lower_text(SW - 8 - pw, 15, 1, "points", 252, 176, 84); }
    sprintf(b, "%d", supply);                            /* domino piece counter, bottom right in yellow */
    { int dw = big_w(b, 2), x = SW - 8 - dw, cy = SH - 15;
      big_text(x, SH - 24, 2, b, 250, 232, 96);
      rect(x - 10, cy - 1, 2, 2, 240, 220, 80); rect(x - 8, cy - 3, 2, 6, 240, 220, 80); rect(x - 6, cy - 5, 2, 10, 240, 220, 80);
      int ix = x - 14 - 12;
      rect(ix - 1, SH - 27, 14, 20, 16, 14, 24);
      rect(ix, SH - 26, 12, 18, 244, 240, 230);
      rect(ix + 2, SH - 18, 8, 2, 30, 28, 36);
      rect(ix + 3, SH - 23, 2, 2, 30, 28, 36); rect(ix + 7, SH - 23, 2, 2, 30, 28, 36);
      rect(ix + 2, SH - 15, 2, 2, 30, 28, 36); rect(ix + 5, SH - 15, 2, 2, 30, 28, 36); rect(ix + 8, SH - 15, 2, 2, 30, 28, 36);
    }
    /* the trick's name banner is gone: the original cutscene shows only the gadget, with no title text */
    if (last_rule_msg) {                              /* the stage rule's own cue line */
        static const char *const RN[9] = { "", "FREEZER LANE! COLD AND SLOW", "LIFT SHELF!", "KITCHEN SPILL! SLIPPERY", "SCREEN FLIPPED!", "HIGH TIDE!", "EXPRESS TRAIN DUE!", "CONVEYOR! MOVES THE LINE", "TOY VOLLEY!" };
        static const int RCOL[9][3] = { {0,0,0}, {120,200,255}, {255,220,90}, {200,140,255}, {255,120,220}, {90,220,255}, {255,150,90}, {255,206,80}, {160,240,140} };
        int rm = last_rule_msg; if (rm >= 1 && rm <= 8) big_text(36, 92, 1, RN[rm], RCOL[rm][0], RCOL[rm][1], RCOL[rm][2]);
    }
    if (time_attack) { ta_str(b, ta_t); big_text(36, 100, 1, b, 250, 240, 150); }
    if (map_on) map_draw();
}
static void split_title(const char *s, char *l1, char *l2) {
    int n = (int)strlen(s), best = -1, bd = 99;
    for (int i = 1; i < n; i++) if (s[i] == ' ') { int d = i > n / 2 ? i - n / 2 : n / 2 - i; if (d < bd) { bd = d; best = i; } }
    if (best < 0) { strcpy(l1, s); l2[0] = 0; return; }
    memcpy(l1, s, best); l1[best] = 0; strcpy(l2, s + best + 1);
}
static void hud(void) {
    char b[96];
    int playing = state == ST_RUN || state == ST_CHAIN || state == ST_CUT;   /* B2: no HUD on PAUSE or the stage card */
    if (playing) hud_play();
    switch (state) {
    case ST_TITLE: {
        bub_text_c(209, 1, "PRESS ANY BUTTON!!", 236, 60, 56);     /* B6: moved below the live hero's feet (y 207), clear of the credit line */
        if (best) { sprintf(b, "BEST %d", best); bub_text(246, 227, 1, b, 255, 226, 90); }
        break;
    }
    case ST_MENU: {
        /* the start menu sits on the same title picture as the title (no second logo screen), with the menu
         * lines on the green band at the original's rows and no figure, as in the original */
        int n = menu_count();
        int sp = n >= 5 ? 17 : (n >= 4 ? 21 : 26), y0 = n >= 5 ? 126 : (n >= 4 ? 130 : 138);
        for (int i = 0; i < n; i++) {
            int kind = menu_kind(i), on = i == menu_i, dim = menu_dim(i);
            int y = y0 + i * sp; char lb[24];
            if (kind == 0) strcpy(lb, "START"); else if (kind == 1) strcpy(lb, "CONTINUE");
            else if (kind == 2) sprintf(lb, "RESTART X%d", continues); else if (kind == 4) strcpy(lb, "TIME ATTACK"); else strcpy(lb, "OPTION");
            int r, g, bb;
            if (on) { if (kind == 0) { r = 255; g = 96; bb = 96; } else if (kind == 1) { r = 120; g = 230; bb = 160; } else if (kind == 4) { r = 255; g = 214; bb = 96; } else if (kind == 2) { r = 210; g = 210; bb = 220; } else { r = 110; g = 156; bb = 250; } }
            else if (dim) { r = 104; g = 100; bb = 100; }
            else if (kind == 4) { r = 150; g = 132; bb = 80; }
            else { r = 96; g = 96; bb = 104; }
            int x = (SW - bub_w(lb, 2)) / 2;
            bub_text(x, y, 2, lb, r, g, bb);
            if (on) { diamond(x - 16, y + 8, r, g, bb); diamond(x + bub_w(lb, 2) + 12, y + 8, r, g, bb); }
        }
        /* no bottom hint line on the menu, as in the original */
        break;
    }
    case ST_OPTIONS: {
        static const char *IT[6] = {"SCORE RANKING", "SOUND MIXING", "BUTTON ASSIGN", "MEMORY CARD", "MINI-MAP  OFF", "OPENING"};
        static const int OC[6][3] = {{150, 220, 120}, {255, 222, 80}, {255, 150, 60}, {250, 100, 100}, {120, 220, 255}, {200, 180, 250}};
        bub_text_c(10, 2, "OPTION", 96, 180, 250);
        for (int i = 0; i < 6; i++) {
            int y = 60 + i * 24, on = i == opt_i;
            const char *lab = (i == 4 && map_on) ? "MINI-MAP  ON" : IT[i];
            if (on) {
                int x = (SW - bub_w(lab, 2)) / 2;
                bub_text(x, y, 2, lab, OC[i][0], OC[i][1], OC[i][2]);
                diamond(x - 16, y + 8, OC[i][0], OC[i][1], OC[i][2]); diamond(x + bub_w(lab, 2) + 12, y + 8, OC[i][0], OC[i][1], OC[i][2]);
            } else bub_text_c(y, 2, lab, 92, 96, 110);
        }
        glyph_hint(222, 244, 248, 235, "^ * # OK   @ EXIT");
        break;
    }
    case ST_RANKING: {
        rank_t re[11];
        for (int i = 0; i < 10; i++) { re[i].n = RIVAL_NAME[rank_stage][i]; re[i].s = RIVAL_SCORE[rank_stage][i]; re[i].me = 0; }
        re[10].n = name_str(); re[10].s = stage_best[rank_stage]; re[10].me = 1;
        for (int i = 1; i < 11; i++) { int j = i; while (j > 0 && re[j].s > re[j - 1].s) { rank_t t2 = re[j]; re[j] = re[j - 1]; re[j - 1] = t2; j--; } }
        sprintf(b, "STAGE %d RANKING", rank_stage + 1); bub_text_c(8, 2, b, 150, 220, 120);
        for (int k = 0; k < 3; k++) {
            int i = rank_top + k; if (i > 10) break;
            int y = 48 + k * 46;
            sprintf(b, "%d", i + 1); big_text(26, y, 2, b, 250, 248, 240);
            big_text(78, y + 2, 2, re[i].n, re[i].me ? 255 : 120, re[i].me ? 222 : 200, re[i].me ? 80 : 240);
            sprintf(b, "%d", re[i].s); big_text(212, y + 2, 2, b, 250, 110, 100);
            big_text(212 + big_w(b, 2) + 4, y + 10, 1, "PTS", 190, 200, 225);
            for (int d = 0; d < 4; d++) diamond(90 + d * 14, y + 26, 200 - d * 26, 150 + d * 10, 90 + d * 26);
        }
        arrow_r(300, 80, 250, 248, 240); if (rank_top > 0) arrow_l(14, 80, 250, 248, 240);
        glyph_hint(222, 244, 248, 235, "UP/DOWN SCROLL  LEFT/RIGHT STAGE  @ EXIT");
        break;
    }
    case ST_SOUND: {
        static const char *SN[2] = {"BGM", "SE"};          /* B9: the two real rows; VOICE was a placeholder */
        int *lv[2] = {&sound_bgm, &sound_se};
        bub_text_c(10, 2, "SOUND MIXING", 255, 222, 80);
        for (int i = 0; i < 2; i++) {
            int y = 76 + i * 46, on = i == sound_i;
            bub_text(40, y, 2, SN[i], on ? 255 : 120, on ? 222 : 126, on ? 80 : 150);
            for (int k = 0; k < 10; k++) {
                int f = k < *lv[i];
                rect(130 + k * 14, y + 2, 10, 14, f ? (on ? 255 : 150) : 40, f ? (on ? 222 : 160) : 44, f ? (on ? 80 : 190) : 56);
            }
            sprintf(b, "%d", *lv[i]); big_text(282, y + 2, 1, b, 240, 240, 235);
            if (on) diamond(22, y + 9, 255, 222, 80);
        }
        big_text_c(180, 1, "AUDIO TRACKS PLAY FROM THE CD.", 200, 205, 230);
        glyph_hint(206, 205, 235, 210, "LEFT/RIGHT LEVEL   UP/DOWN ROW");
        glyph_hint(222, 244, 248, 235, "@ EXIT");
        break;
    }
    case ST_MEMCARD:
        dialog_bg();
        bub_text_c(40, 2, "MEMORY CARD", 250, 110, 100);
        if (!mc_card) {
            big_text_c(84, 1, "NO MEMORY CARD EXISTS", 240, 240, 235);
            big_text_c(98, 1, "IN MEMORY CARD SLOT 1", 240, 240, 235);
            glyph_hint(170, 255, 226, 90, "@ EXIT");
        } else if (mc_confirm) {
            big_text_c(66, 1, "CARD 1", 190, 200, 235);
            bub_text_c(92, 2, "ARE YOU SURE", 255, 222, 80);
            {
                int yes = mc_confirm == 1;
                bub_text(96, 124, 2, "YES", yes ? 120 : 90, yes ? 230 : 96, yes ? 160 : 110);
                bub_text(200, 124, 2, "NO", !yes ? 255 : 90, !yes ? 110 : 96, !yes ? 96 : 110);
            }
            glyph_hint(176, 205, 235, 210, "LEFT/RIGHT PICK   ^ * # OK   @ EXIT");
        } else if (!mc_fmt) {
            big_text_c(66, 1, "CARD 1", 190, 200, 235);
            big_text_c(92, 1, "UNFORMATTED MEMORY CARD", 240, 240, 235);
            bub_text_c(120, 2, "FORMAT", 255, 222, 80);
            diamond((SW - bub_w("FORMAT", 2)) / 2 - 16, 130, 255, 222, 80); diamond((SW + bub_w("FORMAT", 2)) / 2 + 12, 130, 255, 222, 80);
            glyph_hint(196, 244, 248, 235, "^ * # OK   @ EXIT");
        } else {
            big_text_c(68, 1, "CARD 1", 190, 200, 235);
            if (!mc_file) big_text_c(86, 1, "NO DATA EXISTS IN THE MEMORY CARD", 190, 200, 235);
            else big_text_c(86, 1, "DATA EXISTS ON MEMORY CARD", 190, 200, 235);
            {
                int ac = mc_action_count();
                for (int i = 0; i < ac; i++) {
                    int kind = mc_action_kind(i), on = i == mc_sel, y = 108 + i * 24;
                    const char *l = kind == 0 ? "SAVE" : kind == 1 ? "LOAD" : kind == 2 ? "OVER WRITE" : "FORMAT";
                    int r = 110, g = 156, bb = 250;
                    if (kind == 0) { r = 150; g = 220; bb = 120; } else if (kind == 1) { r = 255; g = 222; bb = 80; } else if (kind == 3) { r = 250; g = 110; bb = 100; }
                    int x = (SW - bub_w(l, 2)) / 2;
                    bub_text(x, y, 2, l, on ? r : 96, on ? g : 96, on ? bb : 104);
                    if (on) { diamond(x - 16, y + 8, r, g, bb); diamond(x + bub_w(l, 2) + 12, y + 8, r, g, bb); }
                }
            }
            glyph_hint(200, 205, 235, 210, "UP/DOWN PICK   ^ * # OK   @ EXIT");
        }
        if (mc_msg_t > 0) big_text_c(168, 1, mc_msg, 255, 226, 90);
        break;
    case ST_CUT: break;
    case ST_HOWTO: {
        static const char *const L2[5] = {
            "FIRE EVERY REQUIRED TRICK TO CLEAR",
            "HOLD UP SCORES POINTS - DOWN LOSES THEM",
            "EACH STAGE HAS ITS OWN RULE",
            "RECOVER TILES REFILL STAMINA",
            "HINT TILES LINK ONE TRICK TO THE NEXT" };
        dialog_bg();
        bub_text_c(34, 2, howto_page ? "HOW TO PLAY" : "BUTTON ASSIGN", 255, 222, 80);
        if (!howto_page) {
            /* A6: five rows (LAY, SPEED UP, SLOW DOWN, STEER LEFT, STEER RIGHT), each assignable to any button */
            for (int i = 0; i < 5; i++) {
                int on = i == assign_i, y = 58 + i * 21;
                const char *val = i == 0 ? LAYNAME[lay_mode >= 0 && lay_mode <= 4 ? lay_mode : 0]
                                         : BNAME[btn_a[i] >= 0 && btn_a[i] < 8 ? btn_a[i] : i - 1];
                if (on) { arrow_l(44, y + 4, 255, 222, 64); arrow_r(274, y + 4, 255, 222, 64); }
                big_text(64, y, 1, ANAME[i], on ? 255 : 170, on ? 226 : 176, on ? 90 : 190);
                big_text(204, y, 1, val, on ? 250 : 170, on ? 248 : 176, on ? 240 : 190);
            }
            big_text_c(164, 1, "PAGE 1 OF 2", 150, 160, 190);
            glyph_hint(178, 205, 235, 210, "UP/DOWN ROW  LEFT/RIGHT CHANGE");
            if (frame_no & 32) glyph_hint(198, 255, 222, 80, "^ * # HOW TO PLAY   @ EXIT");
        } else {
            for (int i = 0; i < 5; i++) big_text_c(70 + i * 16, 1, L2[i], 232, 232, 226);
            big_text_c(162, 1, "PAGE 2 OF 2", 150, 160, 190);
            if (frame_no & 32) glyph_hint(186, 255, 222, 80, "^ * # BUTTON ASSIGN   @ EXIT");
        }
        break;
    }
    case ST_SELECT:
        bub_text_c(8, 2, "SELECT CHARACTER", 255, 200, 62);
        arrow_l(76, 120, CTHM[character][0], CTHM[character][1], CTHM[character][2]); arrow_r(244, 120, CTHM[character][0], CTHM[character][1], CTHM[character][2]);
        big_text_c(186, 2, CNAME[character], 22, 44, 116);
        big_text_c(207, 1, CTAG[character], 244, 248, 235);
        glyph_hint(224, 244, 248, 235, "LEFT/RIGHT PICK   ^ * # OK   @ EXIT");
        break;
    case ST_NUMBER:
        bub_text_c(8, 2, "SELECT NUMBER", 96, 180, 250);
        { int ar = CTHM[character][0], ag = CTHM[character][1], ab = CTHM[character][2], ay = dot_sel ? 150 : 100;
          arrow_l(82, ay, ar, ag, ab); arrow_r(238, ay, ar, ag, ab); }
        glyph_hint(224, 244, 248, 235, "LEFT/RIGHT DOTS  UP/DOWN HALF  ^ * # OK  @ EXIT");
        break;
    case ST_SPEED:
        bub_text_c(8, 2, "SELECT SPEED", 250, 110, 96);
        bub_text((SW - bub_w("SLOW", 2)) / 2 - 80, 184, 2, "SLOW", speed_sel == 0 ? 255 : 120, speed_sel == 0 ? 222 : 126, speed_sel == 0 ? 64 : 150);
        bub_text((SW - bub_w("FAST", 2)) / 2 + 80, 184, 2, "FAST", speed_sel == 1 ? 255 : 120, speed_sel == 1 ? 222 : 126, speed_sel == 1 ? 64 : 150);
        if (speed_sel == 0) diamond((SW - bub_w("SLOW", 2)) / 2 - 94, 192, 255, 222, 64); else diamond((SW - bub_w("FAST", 2)) / 2 + 66, 192, 255, 222, 64);
        glyph_hint(224, 244, 248, 235, "LEFT/RIGHT PICK   ^ * # OK   @ EXIT");
        break;
    case ST_CARD: {
        const stage_t *st = &STAGES[stage];
        char l1[32], l2[32]; split_title(st->name, l1, l2);
        if (timer < 48) {
            /* B2 loading beat: the live darkened course behind torn beige bands, big green NOW LOADING!! */
            ui_tile(0, 0, SW, SH, 8, 8, 18, 1);
            torn_band(0, 22, 208, 190, 150);
            torn_band(218, 22, 208, 190, 150);
            bub_text_c(40, 2, "NOW LOADING!!", 120, 230, 130);
            if (frame_no & 16) big_text_c(90, 1, "MR. DOMINO 2", 236, 236, 226);
            if (stage > 0 && frame_no & 16) big_text_c(198, 1, "THE SEQUEL - NOW LOADING", 236, 236, 226);
            break;
        }
        ui_tile(0, 0, SW, SH, 8, 8, 18, 1);
        torn_band(0, 22, 208, 190, 150);
        torn_band(218, 22, 208, 190, 150);
        if (l2[0]) {
            int sc = (strlen(l1) > 11 || strlen(l2) > 11) ? 2 : 3;
            int y = sc == 3 ? 34 : 46;
            bub_text_c(y, sc, l1, 120, 230, 130);
            bub_text_c(y + (sc == 3 ? 34 : 26), sc, l2, 250, 248, 240);
        } else {
            bub_text_c(40, 3, l1, 120, 230, 130);
            bub_text_c(74, 2, st->sub, 250, 248, 240);
        }
        sprintf(b, "STAGE %d  %s", stage + 1, st->sub); big_text_c(112, 1, b, 236, 236, 226);
        sprintf(b, "%s  NUMBER %d AND %d  %s", CNAME[character], dot_top, dot_bot, speed_sel ? "FAST" : "SLOW");
        big_text_c(124, 1, b, 240, 240, 232);
        if (time_attack) {                         /* TIME ATTACK card: the best clock stands in for the story line */
            if (ta_best[stage] > 0) sprintf(b, "TIME ATTACK  BEST %d:%02d.%02d", ta_best[stage] / 3600, (ta_best[stage] / 60) % 60, (ta_best[stage] % 60) * 100 / 60);
            else strcpy(b, "TIME ATTACK  NO RECORD YET");
            big_text_c(138, 1, b, 255, 226, 90);
        } else big_text_c(138, 1, st->story, 255, 226, 90);   /* C1: the story thread, one line per stage */
        big_text_c(152, 1, st->blurb1, 220, 224, 232);
        big_text_c(164, 1, st->blurb2, 220, 224, 232);
        if (frame_no & 32) bub_text_c(178, 2, "PRESS START", 250, 248, 240);
        glyph_hint(226, 240, 240, 232, "^ * # OK   @ EXIT");
        break;
    }
    case ST_PAUSE: {
        char pb[20];
        dialog_bg();
        if (pause_confirm) {
            bub_text_c(64, 2, "ARE YOU SURE?", 255, 222, 80);
            bub_text(108, 112, 2, "YES", pause_yes ? 255 : 160, pause_yes ? 226 : 160, pause_yes ? 90 : 170);
            bub_text(192, 112, 2, "NO", !pause_yes ? 255 : 160, !pause_yes ? 226 : 160, !pause_yes ? 90 : 170);
            if (pause_yes) diamond(92, 120, 255, 222, 80); else diamond(220, 120, 255, 222, 80);
            glyph_hint(160, 240, 240, 235, "^ * # OK   @ EXIT");
            break;
        }
        bub_text_c(44, 3, "PAUSE!", 255, 222, 80);
        for (int i = 0; i < PAUSE_ROWS; i++) {
            if (i == 0) sprintf(pb, "RESTART X%d", continues);
            const char *lb = i == 0 ? pb : (i == 1 ? "RETIRE" : "EXIT");
            int y = 94 + i * 24, on = i == pause_i, dimr = i == 0 && continues <= 0;
            int r = on ? 255 : 150, g = on ? 226 : 160, bb = on ? 90 : 190;
            if (dimr) { r = 92; g = 88; bb = 80; }           /* A9: no restarts left: RESTART X0 is dim and cannot be picked */
            int x = (SW - bub_w(lb, 2)) / 2;
            bub_text(x, y, 2, lb, r, g, bb);
            if (on && !dimr) { diamond(x - 16, y + 8, 255, 222, 80); diamond(x + bub_w(lb, 2) + 12, y + 8, 255, 222, 80); }
        }
        glyph_hint(178, 240, 240, 235, "UP/DOWN PICK   ^ * # OK   @ EXIT");
        break;
    }
    case ST_RESULT: {
        int nxt = next_stage_after(stage);
        dialog_bg();
        bub_text_c(32, 2, nxt >= 0 ? "CLEAR STAGE!!" : "ALL STAGES CLEAR!!", 255, 216, 80);
        sprintf(b, "PLACE  %s", CORD[placing(score) - 1]); big_text_c(58, 1, b, 240, 240, 232);
        sprintf(b, "TRICKS  %d/%d", req_done, cp->need); big_text_c(70, 1, b, 240, 240, 232);
        { int behind = 0; for (int i = 0; i < ndom; i++) if (dom[i].state == 0) behind++;
          sprintf(b, "DOMINOES LEFT BEHIND  %d", behind); }
        big_text_c(82, 1, b, 240, 240, 232);
        sprintf(b, "NUMBERS LEFT  %d", supply); big_text_c(94, 1, b, 240, 240, 232);
        if (clear_rank >= 0) {
            /* the original's own phrase choice (ROM table 0x80073480: 0 = "IN THE" for every rank except EARTH,
             * 1 = "ON THE" for EARTH): YOU ARE THE BEST + IN THE/ON THE + the rank word */
            sprintf(b, "YOU ARE THE BEST %s THE %s", clear_rank == 6 ? "ON" : "IN", RANKWORD[clear_rank]);
            big_text_c(108, 1, b, 255, 226, 90);
        }
        if (clear_rank >= 0 && clear_rank > clear_rank_was) {
            sprintf(b, "RANK IN THE %s", RANKWORD[clear_rank]);
            big_text_c(120, 1, b, 140, 240, 160);
        }
        if (time_attack) {                        /* TIME ATTACK result: the clock and its record, no NAME ENTRY */
            ta_str(b, ta_t); bub_text_c(136, 2, b, 255, 226, 90);
            if (ta_best[stage] > 0) { sprintf(b, "BEST %d:%02d.%02d", ta_best[stage] / 3600, (ta_best[stage] / 60) % 60, (ta_best[stage] % 60) * 100 / 60); bub_text_c(160, 2, b, 236, 236, 226); }
            if (ta_new && (frame_no & 32)) big_text_c(184, 1, "NEW RECORD!", 140, 240, 160);
            if ((frame_no & 32) && timer > 60) bub_text_c(192, 1, "PRESS START", 250, 248, 240);
        } else {
            sprintf(b, "FINAL  %d", score); bub_text_c(136, 2, b, 255, 226, 90);
            if (nxt >= 0) { sprintf(b, "NEXT  STAGE %d", nxt + 1); bub_text_c(160, 2, b, 236, 236, 226); }
            else { sprintf(b, "TOTAL  %d", total + score); bub_text_c(160, 2, b, 236, 236, 226); }
            if (name_new && (frame_no & 32)) big_text_c(184, 1, "NAME ENTRY!", 140, 240, 160);
            if ((frame_no & 32) && timer > 60) bub_text_c(190, 1, "PRESS START", 250, 248, 240);
        }
        break;
    }
    case ST_NOTICE: {
        /* B7: a short boot notice between the studio splash and the title (about 30 frames, any button skips) */
        dialog_bg();
        draw_spr(noticespr_bin, 137, 124);   /* Mr. Domino (real model render), not a drawn domino block */
        bub_text_c(40, 2, "MEMORY CARD", 150, 220, 120);
        big_text_c(82, 1, "SLOT 1 CHECKED.", 240, 240, 232);
        big_text_c(98, 1, "SAVE OR LOAD YOUR RECORD ANY TIME", 240, 240, 232);
        big_text_c(112, 1, "IN OPTION - MEMORY CARD.", 240, 240, 232);
        if (frame_no & 32) bub_text_c(196, 1, "PRESS ANY BUTTON!!", 236, 60, 56);
        break;
    }
    case ST_NAME: {
        dialog_bg();
        bub_text_c(52, 2, "NAME ENTRY!", 140, 240, 160);
        for (int i = 0; i < 3; i++) {
            int bx = 90 + i * 46, by = 92, on = i == name_i;
            rect(bx - 2, by - 2, 36, 50, on ? 255 : 96, on ? 222 : 104, on ? 96 : 130);
            rect(bx, by, 32, 46, 18, 20, 38);
            { char cb[2]; cb[0] = (char)player_name[i]; cb[1] = 0; big_text(bx + 8, by + 10, 3, cb, 250, 248, 240); }
            if (on) { diamond(bx + 15, by - 12, 255, 222, 96); arrow_l(bx - 16, by + 17, 255, 222, 96); arrow_r(bx + 40, by + 17, 255, 222, 96); }
        }
        glyph_hint(160, 240, 240, 235, "LEFT/RIGHT LETTER  UP/DOWN SLOT");
        glyph_hint(178, 244, 248, 235, "^ * # @ OK");
        break;
    }
    case ST_FAIL:
        dialog_bg();
        bub_text_c(38, 3, "GAME OVER!!", 255, 110, 96);
        big_text_c(76, 1, fail_reason == 1 ? "OUT OF STAMINA! HE BECAME A DOMINO" : "OUT OF DOMINOES!", 240, 240, 235);
        bub_text_c(94, 2, "CONTINUE?", 236, 236, 226);
        {
            int ys = fail_sel ? 160 : 255, gs = fail_sel ? 160 : 226, bs = fail_sel ? 170 : 90;
            int yn = fail_sel ? 255 : 160, gn = fail_sel ? 226 : 160, bn = fail_sel ? 90 : 170;
            bub_text(112, 122, 2, "YES", ys, gs, bs); bub_text(188, 122, 2, "NO", yn, gn, bn);
            if (!fail_sel) diamond(96, 130, 255, 222, 80); else diamond(224, 130, 255, 222, 80);
        }
        glyph_hint(156, 240, 240, 235, "^ * # OK   @ EXIT");
        sprintf(b, "RESTART X%d", continues); big_text_c(174, 1, b, 170, 180, 205);
        break;
    }
    if (state == ST_RUN && run_intro_t < 50) bub_text_c(46, 3, "READY", 255, 226, 90);
    if (state == ST_RUN && run_intro_t >= 50 && run_intro_t < 82) bub_text_c(46, 3, "GO!!", 255, 226, 90);
    if (banner_t > 0 && (state == ST_RUN || state == ST_CHAIN || state == ST_CUT) && (banner_t > 8 || (frame_no & 4)))
        bub_text_c(88, 2, banner_txt, banner_r, banner_g, banner_b);
    if ((state == ST_RUN || state == ST_CHAIN) && stam <= HURRY_UP && (frame_no & 16))
        bub_text_c(64, 2, "HURRY UP", 110, 170, 255);
    if (state == ST_CUT && cut_t < 5) ui_tile(0, 0, SW, SH, 255, 255, 255, 1);   /* white flash when a trick fires */
    if (pop_t > 0) {
        int sx, sy;
        if (world_to_screen(pop_x, pop_y + (POP_TIME - pop_t) / 2, pop_z, &sx, &sy) && (pop_t > 10 || (frame_no & 2))) {
            char pb[16]; int w;
            if (pop_mul > 1) sprintf(pb, "%dX%d", pop_bonus, pop_mul); else sprintf(pb, "%d", pop_bonus);
            w = bub_w(pb, 2);
            sx -= w / 2;
            if (sx < 8) sx = 8; if (sx > SW - 8 - w) sx = SW - 8 - w;
            if (sy < 16) sy = 16; if (sy > SH - 34) sy = SH - 34;
            bub_text(sx, sy - 8, 2, pb, 255, 232, 110);
        }
    }
}

/* ---------------------------------------------------------------- title attract demo */
/* The original's title plays demo runs after a while without input.  Here the demo is a real run played by itself:
 * the lay button is held from the GO, so the line lays along lane 0, the demo steers round any reset tile that sits
 * near lane 0, the trick gadgets fire and their chain runs, and STAGE CLEAR ends it.  The demo rotates through the
 * stages whose JSON has "demo": true (stages 1-7; the hidden BATTLEFIELD never demos) and through the unlocked
 * characters, one step per demo.  Any pad button returns to the title at once (that press does not count as a press
 * on the title).  It starts after ATTRACT_IDLE frames of an untouched title and stops at ATTRACT_LEN. */
#define ATTRACT_IDLE 600
#define ATTRACT_LEN 5400
static int attract_seq, attract_char0, attract_char_saved;
static void attract_start(void) {
    int pick = 0, chw = character, nd = 0, nu = 0, k;
    for (int i = 0; i < NSTAGE; i++) if (STAGES[i].demo) nd++;
    if (nd > 0) { k = attract_seq % nd; for (int i = 0; i < NSTAGE; i++) if (STAGES[i].demo) { if (k == 0) { pick = i; break; } k--; } }
    for (int i = 0; i < NCHAR; i++) if (unlocked[i]) nu++;
    if (nu > 0) { k = attract_seq % nu; for (int i = 0; i < NCHAR; i++) if (unlocked[i]) { if (k == 0) { chw = i; break; } k--; } }
    if (!attract_char_saved) { attract_char0 = character; attract_char_saved = 1; }
    character = chw;
    load_stage(pick); reset_level(); load_character_anim(character);
    state = ST_RUN; timer = 0; attract = 1; attract_t = 0; attract_seq++;
}
static void attract_stop(void) {
    attract = 0;
    if (attract_char_saved) { character = attract_char0; attract_char_saved = 0; }
    reset_level(); load_character_anim(character); state = ST_TITLE; timer = 0;
}
static void attract_tick(void) {
    if (!attract) return;
    if (pad_real) {
        attract_stop();
        btn = pad_real; btn_prev = pad_real; se_play(SE_BACK);
        return;
    }
    attract_t++;
    if (state == ST_RESULT || state == ST_FAIL || state == ST_PAUSE || attract_t > ATTRACT_LEN) { attract_stop(); return; }
    btn = (state == ST_RUN || state == ST_CHAIN || state == ST_CUT) ? (lay_mode == 2 ? PAD_CIRCLE : lay_mode == 3 ? PAD_SQUARE : lay_mode == 4 ? PAD_TRIANGLE : PAD_CROSS) : 0;
    if (state == ST_RUN) {                       /* keep to lane 0, steering round the reset tiles near it */
        int ps = cur_s(PS), tgt = 0;
        for (int i = 0; i < cp->ntile; i++) if (tiles[i].route == route && tiles[i].kind == TK_RESET) {
            int ds = sdiff_r(route, tiles[i].s, ps);
            if (ds > -60 && ds < 420 && tiles[i].lat > -230 && tiles[i].lat < 230) tgt = tiles[i].lat >= 0 ? -150 : 150;
        }
        if (plat < tgt - 6) btn |= PAD_RIGHT; else if (plat > tgt + 6) btn |= PAD_LEFT;
    }
    btn_prev = btn;
}

/* camera course phase: on a branch, map branch-local s from fork_s to join_s on the main loop so the rail
 * anchors blend continuously through the fork and the join (no camera pop when the route changes) */
static int cam_s_r(int r, int s) {
    const part_t *st = cp ? cp : &STAGES[stage].parts[0];
    const br_t *b = (r > 0 && r <= st->nbr) ? &st->br[r - 1] : 0;
    if (!b || b->len <= 0) return s;
    return b->fork_s + (int)((long long)s * (b->join_s - b->fork_s) / b->len);
}

/* camera rail: blend the part's anchors [s, back, height, pitch, yaw_offset, side] around the loop at course
 * position fs; falls back to the original-look chase view (670 back, 650 high, pitch 32, yaw 32, side 170: Dom
 * about 50 px tall and nearly upright in the lower left) when a part has no anchors */
static void rail_cam(int fs, int *back, int *hgt, int *pitch, int *yaw_off, int *side) {
    *back = 670; *hgt = 650; *pitch = 32; *yaw_off = 32; *side = 170;
    if (!cp->cam || cp->ncam < 1 || cp->len <= 0) return;
    int n = cp->ncam, L = cp->len;
    int s = fs % L; if (s < 0) s += L;
    if (n == 1) {
        *back = cp->cam[0][1]; *hgt = cp->cam[0][2]; *pitch = cp->cam[0][3]; *yaw_off = cp->cam[0][4]; *side = cp->cam[0][5];
        return;
    }
    int i = n - 1;
    for (int k = 0; k < n; k++) if (cp->cam[k][0] <= s) i = k;
    int j = (i + 1) % n;
    int s0 = cp->cam[i][0], s1 = cp->cam[j][0]; if (j == 0) s1 += L;
    int sp = s; if (sp < s0) sp += L;
    int d = s1 - s0, t = d > 0 ? ((sp - s0) << 8) / d : 0;
    if (t < 0) t = 0; if (t > 256) t = 256;
    *back = cp->cam[i][1] + ((cp->cam[j][1] - cp->cam[i][1]) * t >> 8);
    *hgt = cp->cam[i][2] + ((cp->cam[j][2] - cp->cam[i][2]) * t >> 8);
    *pitch = cp->cam[i][3] + ((cp->cam[j][3] - cp->cam[i][3]) * t >> 8);
    *yaw_off = cp->cam[i][4] + ((cp->cam[j][4] - cp->cam[i][4]) * t >> 8);
    *side = cp->cam[i][5] + ((cp->cam[j][5] - cp->cam[i][5]) * t >> 8);
}

/* ---------------------------------------------------------------- one frame */
static void game_frame(void) {
    frame_no++; read_pad(); attract_tick(); timer++; if (mc_msg_t > 0) mc_msg_t--; if (pop_t > 0) pop_t--; if (banner_t > 0) banner_t--; se_tick();
    if (state == ST_RUN) run_intro_t++;
    if (cp) for (int i = 0; i < cp->ntile; i++) if (tile_hit_t[i] > 0) tile_hit_t[i]--;   /* also during the chain and its cutscenes */
    bgm_tick();
    /* the original's front-end buttons (measured on the disc): CROSS, SQUARE, TRIANGLE and START are OK; CIRCLE
     * (and SELECT here) is EXIT.  Running is different: all four face buttons lay dominoes while held. */
    int confirm = PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_START);
    int uiexit = PRESSED(PAD_CIRCLE) || PRESSED(PAD_SELECT);
    switch (state) {
    case ST_NOTICE:                               /* B7 boot memory-card notice: 30 frames, any button skips */
        if (timer >= 30 || (timer > 8 && (confirm || uiexit || PRESSED(PAD_UP) || PRESSED(PAD_DOWN) || PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT)))) {
            state = ST_TITLE; timer = 0;
        }
        break;
    case ST_TITLE:
        if (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE)) {
            if (!intro_done) { intro_done = 1; state = ST_INTRO; timer = 0; }     /* the opening cinematic, once a boot */
            else { state = ST_MENU; menu_i = 0; timer = 0; }
            se_play(SE_OK);
        } else if (timer >= ATTRACT_IDLE) attract_start();     /* idle title: the attract demo plays */
        break;
    case ST_INTRO:
        /* the pre-rendered opening film (OPENING.STR, MDEC + XA) plays once; if the disc has none, the
         * in-engine opening cinema below plays instead */
        if (timer == 1 && movie_has("OPENING.STR")) {
            bgm_hold();                                    /* the film has its own XA audio, no music stream at the same time */
            if (movie_play("OPENING.STR", movie_skip_now, stagebuf, (int)sizeof stagebuf) >= 0) {
                state = intro_ret ? ST_OPTIONS : ST_MENU; if (!intro_ret) menu_i = 0; intro_ret = 0; timer = 0;
                break;
            }
            timer = 2;                                     /* film failed to start: play the in-engine opening */
        }
        if (timer > 8 && (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE))) {
            state = intro_ret ? ST_OPTIONS : ST_MENU; if (!intro_ret) menu_i = 0; intro_ret = 0; timer = 0;
        } else if (timer >= INTRO_LEN) {
            state = intro_ret ? ST_OPTIONS : ST_MENU; if (!intro_ret) menu_i = 0; intro_ret = 0; timer = 0;
        }
        break;
    case ST_ENDING:
        /* the played character's own ending film then the staff roll: ENDINGn.STR (n = 0 Mr. Domino, 1 Miss
         * Domino, 2 Bruce, 3 Pierre, 4 D-M-?0, 5 AIDOM) -> STAFF.STR; skipping the ending film goes straight
         * to the staff roll.  If ENDINGn.STR or STAFF.STR is not on the disc, the in-engine ending and staff
         * roll below play instead. */
        if (timer == 1) {
            static const char *const ENDF[NCHAR] = {"ENDING0.STR", "ENDING1.STR", "ENDING2.STR", "ENDING3.STR", "ENDING4.STR", "ENDING5.STR"};
            int w = (character >= 0 && character < NCHAR) ? character : 0, r;
            if (movie_has(ENDF[w]) && movie_has("STAFF.STR")) {
                bgm_hold();
                r = movie_play(ENDF[w], movie_skip_now, stagebuf, (int)sizeof stagebuf);
                if (r >= 0) {
                    movie_play("STAFF.STR", movie_skip_now, stagebuf, (int)sizeof stagebuf);
                    total = 0; reset_level(); state = ST_TITLE; timer = 0;
                    break;
                }
                timer = 2;                                 /* film failed to start: play the in-engine ending */
            }
        }
        if (timer > 30 && (PRESSED(PAD_START) || PRESSED(PAD_CROSS) || PRESSED(PAD_CIRCLE) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE))) {
            se_play(SE_OK);
            if (timer < END_TAG) timer = END_TAG;                       /* first press: on to the staff roll */
            else { total = 0; reset_level(); state = ST_TITLE; timer = 0; }   /* second press (or the end): back to the title */
        } else if (timer >= END_TAG + STAFF_SPAN) { total = 0; reset_level(); state = ST_TITLE; timer = 0; }
        break;
    case ST_MENU:
        if (PRESSED(PAD_UP)) { menu_next(-1); se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { menu_next(1); se_play(SE_MOVE); }
        if (uiexit) { state = ST_TITLE; timer = 0; se_play(SE_BACK); }
        else if (confirm) {
            se_play(SE_OK);
            int kind = menu_kind(menu_i);
            if (kind == 0) { time_attack = 0; total = 0; continues = CONTINUES_NEW; campaign_done = 0; load_stage(0); reset_level(); load_character_anim(character); state = ST_SELECT; timer = 0; }
            else if (kind == 1) {                    /* CONTINUE: the card save opens on its stage card */
                save_data_t sv; uint8_t blk[SAVE_BLOCK_SIZE]; int r = mc_load_data(blk);
                if (r == 0 && save_unpack(&sv, blk)) { time_attack = 0; save_apply(&sv); state = ST_CARD; timer = 0; }
                else { mc_sel = 0; mc_confirm = 0; mc_refresh(); state = ST_MEMCARD; timer = 0; }
            }
            else if (kind == 2) { time_attack = 0; total = 0; load_stage(0); reset_level(); load_character_anim(character); state = ST_SELECT; timer = 0; }
            else if (kind == 4) {                    /* TIME ATTACK (sequel-only): race the clock on any stage you have cleared */
                time_attack = 1; ta_t = 0; ta_new = 0; total = 0; continues = CONTINUES_NEW; campaign_done = 0;
                load_stage(0); reset_level(); load_character_anim(character); state = ST_SELECT; timer = 0;
            }
            else { state = ST_OPTIONS; opt_i = 0; timer = 0; }
        }
        break;
    case ST_OPTIONS:
        if (PRESSED(PAD_UP)) { opt_i = (opt_i + 5) % 6; se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { opt_i = (opt_i + 1) % 6; se_play(SE_MOVE); }
        if (uiexit || PRESSED(PAD_START)) { state = ST_MENU; menu_i = 0; timer = 0; se_play(SE_BACK); }
        else if (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE)) {
            se_play(SE_OK);
            if (opt_i == 0) { rank_top = 0; rank_stage = 0; state = ST_RANKING; timer = 0; }
            else if (opt_i == 1) { sound_i = 0; state = ST_SOUND; timer = 0; }
            else if (opt_i == 2) { state = ST_HOWTO; howto_page = 0; assign_i = 0; timer = 0; }
            else if (opt_i == 3) { mc_sel = 0; mc_confirm = 0; mc_refresh(); state = ST_MEMCARD; timer = 0; }
            else if (opt_i == 4) map_on = !map_on;                    /* MINI-MAP: off (like the original) or on */
            else { intro_ret = 1; state = ST_INTRO; timer = 0; }      /* OPENING: replay the opening cinema */
        }
        break;
    case ST_RANKING:
        if (PRESSED(PAD_UP)) { rank_top = rank_top > 0 ? rank_top - 1 : 8; se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { rank_top = rank_top < 8 ? rank_top + 1 : 0; se_play(SE_MOVE); }
        if (PRESSED(PAD_LEFT)) { rank_stage = (rank_stage + NSTAGE - 1) % NSTAGE; rank_top = 0; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { rank_stage = (rank_stage + 1) % NSTAGE; rank_top = 0; se_play(SE_MOVE); }
        if (timer > 8 && (confirm || uiexit)) { state = ST_OPTIONS; timer = 0; se_play(SE_BACK); }
        break;
    case ST_SOUND: {
        static int *lv[2] = {&sound_bgm, &sound_se};
        if (PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { sound_i = (sound_i + 1) % 2; se_play(SE_MOVE); }
        if (PRESSED(PAD_LEFT) && *lv[sound_i] > 0) { (*lv[sound_i])--; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT) && *lv[sound_i] < 10) { (*lv[sound_i])++; se_play(SE_LAY); }   /* a short tick to hear the level */
        if (uiexit || PRESSED(PAD_START)) { state = ST_OPTIONS; timer = 0; se_play(SE_BACK); }
        break;
    }
    case ST_MEMCARD:
        if (mc_confirm) {
            if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT)) { mc_confirm = mc_confirm == 1 ? 2 : 1; se_play(SE_MOVE); }
            if (uiexit) { mc_confirm = 0; timer = 0; se_play(SE_BACK); }
            else if (confirm) {
                if (mc_confirm == 1) mc_do(mc_action_kind(mc_sel));      /* YES: format the card */
                mc_confirm = 0; timer = 0; se_play(SE_OK);
            }
        } else if (timer > 8 && (uiexit || PRESSED(PAD_START))) {
            state = ST_OPTIONS; timer = 0; se_play(SE_BACK);
        } else if (PRESSED(PAD_UP) && mc_sel > 0) { mc_sel--; se_play(SE_MOVE); }
        else if (PRESSED(PAD_DOWN) && mc_sel + 1 < mc_action_count()) { mc_sel++; se_play(SE_MOVE); }
        else if ((PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE)) && mc_action_count() > 0) {
            int kind = mc_action_kind(mc_sel);
            if (kind == 3) { mc_confirm = 1; timer = 0; se_play(SE_OK); }
            else { mc_do(kind); se_play(SE_OK); }
        }
        break;
    case ST_HOWTO:
        if (!howto_page && PRESSED(PAD_UP)) { assign_i = (assign_i + 4) % 5; se_play(SE_MOVE); }
        else if (!howto_page && PRESSED(PAD_DOWN)) { assign_i = (assign_i + 1) % 5; se_play(SE_MOVE); }
        else if (!howto_page && PRESSED(PAD_LEFT)) { if (assign_i == 0) { lay_mode = (lay_mode + 4) % 5; btn_a[0] = lay_mode; } else btn_a[assign_i] = (btn_a[assign_i] + 7) % 8; se_play(SE_MOVE); }
        else if (!howto_page && PRESSED(PAD_RIGHT)) { if (assign_i == 0) { lay_mode = (lay_mode + 1) % 5; btn_a[0] = lay_mode; } else btn_a[assign_i] = (btn_a[assign_i] + 1) % 8; se_play(SE_MOVE); }
        else if (timer > 8 && (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE))) { howto_page ^= 1; timer = 0; se_play(SE_MOVE); }
        else if (timer > 8 && (uiexit || PRESSED(PAD_START))) { state = ST_OPTIONS; timer = 0; se_play(SE_BACK); }
        break;
    case ST_SELECT:
        if (PRESSED(PAD_LEFT)) { char_next(-1); se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { char_next(1); se_play(SE_MOVE); }
        if (uiexit) { state = ST_MENU; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_OK); dot_top = CDEF[character][0]; dot_bot = CDEF[character][1]; dot_sel = 0; state = ST_NUMBER; timer = 0; }
        break;
    case ST_NUMBER:
        if (PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { dot_sel ^= 1; se_play(SE_MOVE); }
        if (PRESSED(PAD_LEFT)) { int *d = dot_sel ? &dot_bot : &dot_top; *d = (*d + 9) % 10; se_play(SE_MOVE); }
        if (PRESSED(PAD_RIGHT)) { int *d = dot_sel ? &dot_bot : &dot_top; *d = (*d + 1) % 10; se_play(SE_MOVE); }
        if (uiexit) { state = ST_SELECT; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_OK); state = ST_SPEED; timer = 0; }
        break;
    case ST_SPEED:
        if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT) || PRESSED(PAD_UP) || PRESSED(PAD_DOWN)) { speed_sel ^= 1; se_play(SE_MOVE); }
        if (uiexit) { state = ST_NUMBER; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_OK); reset_level(); state = ST_CARD; timer = 0; }
        break;
    case ST_CARD:
        if (uiexit) { state = ST_SPEED; timer = 0; se_play(SE_BACK); }
        else if (confirm) { se_play(SE_READY); reset_level(); state = ST_RUN; timer = 0; }   /* the run starts at once: READY, then GO!! */
        break;
    case ST_RUN:
        if (PRESSED(PAD_START)) { paused_from = state; state = ST_PAUSE; timer = 0; pause_i = continues <= 0 ? 1 : 0; pause_confirm = 0; pause_yes = 0; se_play(SE_OK); break; }
        if (run_intro_t == 50 && !attract) se_play(SE_GO);     /* GO!! when the READY beat ends */
        if (time_attack) ta_t++;
        update_run();
        break;
    case ST_CHAIN:
        if (PRESSED(PAD_START)) { paused_from = state; state = ST_PAUSE; timer = 0; pause_i = continues <= 0 ? 1 : 0; pause_confirm = 0; pause_yes = 0; se_play(SE_OK); break; }
        if (time_attack) ta_t++;
        update_chain();
        for (int g = 0; g < cp->ngad; g++) if (gad[g].fired) gad[g].t++;
        break;
    case ST_CUT:                                          /* the trick cutscene holds the chain while it plays */
        cut_t++;
        if (time_attack) ta_t++;
        for (int g = 0; g < cp->ngad; g++) if (gad[g].fired) gad[g].t++;
        /* START skips (not a face button: a player may still hold a lay button as the cutscene begins) */
        if (cut_t >= CUT_LEN || (cut_t > 10 && PRESSED(PAD_START))) cut_finish();
        break;
    case ST_PAUSE:
        if (pause_confirm) {                             /* the original's ARE YOU SURE? YES / NO */
            if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT)) { pause_yes ^= 1; se_play(SE_MOVE); }
            if (uiexit) { pause_confirm = 0; se_play(SE_BACK); }                 /* CIRCLE exits the question, back to the rows */
            else if (confirm) {
                pause_confirm = 0; se_play(SE_OK);
                if (pause_yes) {
                    if (pause_i == 0) { if (continues > 0) continues--; reset_level(); state = ST_CARD; timer = 0; }   /* RESTART: spends one restart, like the original */
                    else { reset_level(); state = ST_TITLE; timer = 0; }                                               /* RETIRE: back to the title */
                    pause_i = 0;
                }
            }
            break;
        }
        if (PRESSED(PAD_UP)) { do { pause_i = (pause_i + PAUSE_ROWS - 1) % PAUSE_ROWS; } while (pause_i == 0 && continues <= 0); se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { do { pause_i = (pause_i + 1) % PAUSE_ROWS; } while (pause_i == 0 && continues <= 0); se_play(SE_MOVE); }
        if (PRESSED(PAD_START) || uiexit) { state = paused_from; timer = 0; pause_i = 0; se_play(SE_OK); }   /* START or CIRCLE resumes the run */
        else if (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE)) {
            if (pause_i == 2) { se_play(SE_OK); state = paused_from; timer = 0; pause_i = 0; }   /* EXIT resumes the run at once */
            else if (pause_i == 0 && continues <= 0) { se_play(SE_BACK); }                        /* A9: RESTART X0 is dim and does nothing */
            else { se_play(SE_OK); pause_confirm = 1; pause_yes = 0; }                             /* RESTART / RETIRE ask ARE YOU SURE? first */
        }
        break;
    case ST_RESULT:
        grand = total + score;                 /* last game's running total, for the ranking screen */
        if (timer > 60 && confirm) {
            se_play(SE_OK);
            if (time_attack) { time_attack = 0; reset_level(); state = ST_TITLE; timer = 0; break; }              /* TIME ATTACK ends at its result */
            if (name_new) { name_new = 0; name_i = 0; state = ST_NAME; timer = 0; se_play(SE_NAME); break; }   /* new best: NAME ENTRY! first */
            result_advance();                  /* next stage card, or the ending after the last stage (bonus first if open) */
        }
        break;
    case ST_NAME:
        grand = total + score;
        if (PRESSED(PAD_UP)) { name_i = (name_i + 2) % 3; se_play(SE_MOVE); }
        if (PRESSED(PAD_DOWN)) { name_i = (name_i + 1) % 3; se_play(SE_MOVE); }
        if (PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT)) {
            const char *p = strchr(NAME_SET, (char)player_name[name_i]);
            int k = p ? (int)(p - NAME_SET) : 0, n = (int)strlen(NAME_SET);
            k = PRESSED(PAD_RIGHT) ? (k + 1) % n : (k + n - 1) % n;
            player_name[name_i] = (unsigned char)NAME_SET[k]; se_play(SE_MOVE);
        }
        if (confirm) { se_play(SE_OK); result_advance(); }
        break;
    case ST_FAIL:
        if (continues <= 0) fail_sel = 1;                                   /* no restarts left: only NO */
        if (timer > 40 && PRESSED(PAD_LEFT)) { fail_sel = 0; se_play(SE_MOVE); }
        if (timer > 40 && PRESSED(PAD_RIGHT)) { fail_sel = 1; se_play(SE_MOVE); }
        if (timer > 40 && (PRESSED(PAD_CROSS) || PRESSED(PAD_SQUARE) || PRESSED(PAD_TRIANGLE) || PRESSED(PAD_START))) {
            if (fail_sel == 0 && continues > 0) { continues--; reset_level(); state = ST_CARD; timer = 0; se_play(SE_OK); }   /* YES: another try, one restart spent */
            else { reset_level(); state = ST_TITLE; timer = 0; se_play(SE_BACK); }                                          /* NO: back to the title */
        } else if (timer > 40 && uiexit) { reset_level(); state = ST_TITLE; timer = 0; se_play(SE_BACK); }                   /* the original's CIRCLE = EXIT: back to the title */
        break;
    }
    if (state == ST_TITLE || state == ST_MENU || state == ST_OPTIONS || state == ST_RANKING || state == ST_HOWTO
        || state == ST_SELECT || state == ST_NUMBER || state == ST_SPEED
        || state == ST_INTRO || state == ST_SOUND || state == ST_MEMCARD || state == ST_ENDING || state == ST_NOTICE) {
        /* one title screen, as in the original: the title and the start menu are the same drawn board.  The
         * picture goes into both framebuffers when either screen opens; the title adds the live playable
         * character and PRESS ANY BUTTON!!, the menu adds only the menu lines. */
        int title_pic = state == ST_TITLE || state == ST_MENU;
        if (title_pic) {
            if (title_bg_on != state + 1) {
                RECT tr = {0, 0, SW, SH};
                DrawSync(0);
                LoadImage(&tr, (const uint32_t *)titlebg_bin); tr.y = 240; LoadImage(&tr, (const uint32_t *)titlebg_bin);
                DrawSync(0);
                title_bg_on = state + 1;
            }
        } else title_bg_on = 0;
        setRGB0(&db[dba].draw, 170, 146, 108);
        db[0].draw.isbg = db[1].draw.isbg = !title_pic;   /* keep the title picture: the GPU must not clear it */
        if (title_pic) {
            if (state == ST_TITLE) draw_spr(titlespr_bin, 32, 112);   /* crisp Mr. Domino on the title board */
            hud();
        } else if (state == ST_INTRO) intro_render();
        else if (state == ST_ENDING) ending_render();
        else {
            mat_bg(state == ST_MENU ? 0 : 1);
            if (state == ST_SELECT || state == ST_NUMBER || state == ST_SPEED) draw_select_scene(state == ST_NUMBER ? 1 : (state == ST_SPEED ? 2 : 0));
            hud();
        }
        ui_flush();
        flip();
        return;
    }
    title_bg_on = 0;                        /* any 3D frame overwrites the title picture: the title must reload it */
    setRGB0(&db[dba].draw, 34, 22, 14);     /* the 3D stages clear to the dark room void (the front end left the mat tan) */
    {
        int fr = route, fs = cur_s(PS), flat = plat;
        /* only the result view frames the chain head; play, chain fall and the cutscene stay on Dom, as in the original */
        if (state == ST_RESULT && chain_i >= 0 && chain_i < ndom) { fs = dom[chain_i].s; fr = dom[chain_i].route; }
        if (state == ST_CARD) {
            /* loading / stage card: an angled live view of the start of the real course (no orbit through the
             * props); the load beat sits a little higher and turns slowly toward the card view */
            int wx, wz, wa; track_pos_r(0, fs, 0, &wx, &wz, &wa);
            int ld = timer < 48;
            int yaw = (wa + (ld ? 360 + timer * 4 : 220)) & 4095;
            int back = ld ? 580 : 520, hh = ld ? 380 : 430;
            set_camera_p(wx - ((COS(yaw) * back) >> 12), py + hh, wz - ((SIN(yaw) * back) >> 12), yaw, 27);
        } else if (state == ST_CUT) {
            /* the trick cutscene, single shot: aim the camera straight at the reacting gadget on the pad's own
             * side, from outside it looking back across the board.  The distance eases in for 8 frames, holds,
             * then eases back to 420 on the last frame, matching the original's one smooth push-in and out. */
            int g = (cut_g < 0 || cut_g >= cp->ngad) ? 0 : cut_g;
            int gr = gad[g].route, gsign = gad_side(g);
            int glat = gad_lat(g);
            int gsx = gad[g].s + 40;
            int gx, gz, ga;
            track_pos_r(gr, gsx, glat, &gx, &gz, &ga);
            /* the 28-degree diagonal sits on the gadget's own side of the lane (camera outside, board behind
             * the gadget); the camera is placed directly behind the aim ray so the gadget is always centred */
            int cyaw = (ga + gsign * 28 * 4096 / 360) & 4095;
            int ease = cut_t < 8 ? cut_t : (cut_t > CUT_LEN - 9 ? CUT_LEN - 1 - cut_t : 8);
            if (ease < 0) ease = 0; if (ease > 8) ease = 8;
            int dist = 420 - ease * 10;    /* 420 -> 340 -> 420: tight on the gadget, like the original, and fewer far props */
            int pitch = 36;
            int ty = ground_y_r(gr, gsx, glat) + 80;
            set_camera_p(gx - ((COS(cyaw) * dist) >> 12), ty + dist * 73 / 100,
                         gz - ((SIN(cyaw) * dist) >> 12), cyaw, pitch);
        } else {
            /* chase camera: a close, flatter original-look view behind and to the side of Dom.  The rail's room
             * anchors vary back 660..700, height 500..650, pitch 31..33, yaw 8..32 and side -105..170 around
             * the loop, so Dom sits lower-left on the wood and chessboard, near centre on the rug and upper-right
             * on the green numbered board.  The camera follows Dom (not the falling domino chain), turns smoothly
             * into bends, and the side offset moves the frame across him as in the original's room cameras. */
            int wx, wz, wa; track_pos_r(fr, fs, flat, &wx, &wz, &wa);
            { int back, hgt, pitch, yoff, side; rail_cam(cam_s_r(fr, fs), &back, &hgt, &pitch, &yoff, &side);
              int wy = (wa + yoff * 4096 / 360) & 4095;
              if (chase_yaw < 0) chase_yaw = wy;
              else { int d = (wy - chase_yaw) & 4095; if (d > 2048) d -= 4096; chase_yaw = (chase_yaw + d / 3) & 4095; }
              int cy = chase_yaw;
              int cx = wx + ((SIN(cy) * side) >> 12), cz = wz - ((COS(cy) * side) >> 12);
              set_camera_p(cx - ((COS(cy) * back) >> 12), py + hgt,
                           cz - ((SIN(cy) * back) >> 12), cy, pitch); }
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
    init_display();                                        /* buffers first: the logo stays up while the rest loads */
    notareal_psx_splash((const uint32_t *)splash_bin);     /* the studio rule: every game opens on the NOTAREAL logo */
    InitGeom();
    gte_SetGeomOffset(SW / 2, SH / 2);
    gte_SetGeomScreen(300);
    InitPAD(pad_buff[0], 34, pad_buff[1], 34); StartPAD(); ChangeClearPAD(0);
    load_vram();                                   /* character and domino palettes and the character sheet, shared by every stage */
    se_init();                                     /* the original's sound-effect bank goes into SPU RAM */
    bgm_spu_init();                                /* park unused voices, hook the SPU IRQ/DMA handlers */
    load_model(chars_bin, charO, &nchar);
    { int na = 0; load_model(aidom_bin, &charO[NCHAR - 1], &na); }   /* AIDOM's own mesh (tools/make_aidom.py) in charO[5] */
    load_character_anim(0);
    /* stage 1 is read from the disc when the player starts from the menu, not here: the title (pure 2D) must come
     * up right after the logo, and a 2-3 s disc read here left a dark screen between the two */
    character = 0; speed_sel = 0; best = 0; grand = 0; total = 0; menu_i = 0; opt_i = 0; dot_sel = 0; dot_top = 2; dot_bot = 5;
    continues = 0;     intro_done = 0; intro_ret = 0; rank_top = 0; rank_stage = 0; sound_i = 0; sound_bgm = 8; sound_se = 8; sound_voice = 8; cut_g = 0; cut_t = 0; howto_page = 0;
    for (int i = 0; i < 5; i++) btn_a[i] = i ? i - 1 : 0; lay_mode = 0; assign_i = 0;   /* any face, UP, DOWN, LEFT, RIGHT */
    time_attack = 0; ta_t = 0; ta_new = 0; bgm_fade = 0; lat_v = 0; offer_ta = 0; last_rule_msg = 0;
    for (int i = 0; i < NSTAGE; i++) ta_best[i] = 0;
    attract = 0; attract_t = 0;
    have_save = 0; lay_mode = 0; pause_i = 0; pause_confirm = 0; pause_yes = 0; campaign_done = 0; clear_rank = -1; clear_rank_was = -1;
    name_new = 0; name_i = 0; pop_t = 0; player_name[0] = 'Y'; player_name[1] = 'O'; player_name[2] = 'U';
    for (int i = 0; i < NCHAR; i++) unlocked[i] = 0; unlocked[0] = 1; unlocked[1] = 1;
    for (int i = 0; i < NSTAGE; i++) { stage_best[i] = 0; best_rank[i] = -1; }
    mc_sel = 0; mc_confirm = 0; mc_msg_t = 0;
    reset_level(); state = ST_NOTICE; timer = 0;
}

int main(int argc, const char **argv) {
    (void)argc; (void)argv;
    game_init();
    while (1) game_frame();
    return 0;
}
