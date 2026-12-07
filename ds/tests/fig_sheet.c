/* Renders the jointed figures to a PPM contact sheet on the host: `fig_sheet out.ppm [sheet]`. Sheet 0: solo states.
 * Sheet 1: held-opponent moves at three moments each. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wr64.h"
#include "soft.h"
#include "fig.h"
#include "assets.h"

static void emit(const FV *p, int n, unsigned short col, void *ud) { (void)ud; V3 q[26]; for (int i = 0; i < n && i < 26; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; if (zmode) { int l32[26]; for (int i = 0; i < n && i < 26; i++) l32[i] = 32; fill_poly_gouraud(q, l32, n, col); } else fill_poly(q, n, col); }
#define PI_F 3.14159265f
static WrMatch M;
static unsigned short TESTFACE[FACE_W*FACE_H], TESTSHIRT[SHIRT_W*SHIRT_H];
static void emit_gou(const FV *p, const int *lit, int n, unsigned short col, void *ud) { (void)ud; V3 q[26]; for (int i = 0; i < n && i < 26; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; fill_poly_gouraud(q, lit, n, col); }
static void emit_tex(const FV *p, const float (*uv)[2], const int *lit, int n, const unsigned short *tex, int tw, int th, void *ud) { (void)ud; V3 q[26]; for (int i = 0; i < n && i < 26; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; fill_poly_tex(q, uv, lit, n, tex, tw, th); }
static FigLook look(int fem, int variant) {
    FigLook l; memset(&l, 0, sizeof l);
    l.skin = fem ? 0xD2FD : 0xB637; l.hair = variant ? 0xCA31 : 0x8843; l.top = fem ? 0x8000 | 28 | (4 << 5) | (10 << 10) : 0x8000 | 6 | (12 << 5) | (26 << 10);
    l.pants = fem ? 0x8000 | 26 | (4 << 5) | (8 << 10) : 0x8000 | 24 | (4 << 5) | (6 << 10); l.boots = 0x8000 | 3 | (3 << 5) | (4 << 10); l.accent = 0x8000 | 30 | (24 << 5) | (6 << 10);
    l.hairstyle = fem ? 2 : variant; l.female = fem; l.topkind = fem ? 1 : 0; l.bulk = fem ? 0.95f : 1.2f; l.height = fem ? 0.95f : 1.02f;
    { static unsigned short SHT[2][1024], TRK[2][1024]; unsigned short pal[8] = { 0, fem ? 0x8000 | 28 | (4 << 5) | (10 << 10) : 0x8000 | 6 | (12 << 5) | (26 << 10), 0x8000 | 28 | (22 << 5) | (6 << 10), 0, 0x7fff, 0x8421, 0x8000 | 28 | (22 << 5) | (6 << 10), 0 };
      pal[3] = shade(pal[1], 14); int sd = variant ? 1 : 8, td = variant ? 6 : 2;
      for (int i = 0; i < 1024; i++) { unsigned v = WR_SHIRTS[(fem ? 9 : sd) * 1024 + i]; SHT[fem][i] = v ? shade(pal[v >> 5], v & 31) : 0; v = WR_TRUNKS[td * 1024 + i]; TRK[fem][i] = v ? shade(pal[v >> 5], v & 31) : 0; }
      l.shirtimg = SHT[fem]; l.trunkimg = TRK[fem]; l.faceimg = WR_FACES + ((variant ? 2 : 3) * WR_NFACE_STYLE + (fem ? 8 : (variant ? 2 : 4))) * (WR_FACE_N * WR_FACE_N); l.facetw = WR_FACE_N; }
    l.topkind = 1; l.muscle = variant ? 1.6f : 1.2f; l.pkind = 0; l.pcol = 0x8000|28|(3<<5)|(3<<10);
    return l;
}
static void clear(int x0, int y0, int w, int h) { for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (x < SW && y < SH) fb[y * SW + x] = 0x8000 | (6 << 10) | (4 << 5) | 4; }
static void ground(void) { obox(0, 0.1f, 0, 3, 0.1f, 2, 0, 0, 0x8000 | 8 | (18 << 5) | (28 << 10)); }
static void setcam(float x, float y, float z, float look) { camx = x; camy = y; camz = z; cyaw = 0; cpit = look; camera_basis(); }
static void draw(int who) {
    if (!getenv("NOZ")) { static int cnt; (void)cnt; }
    FigState st; fig_state(&M, who, &st);
    FigLook l = look(who & 1, who);
    FigWear w = { 40, { 0, 0, 0, 0 }, 0 };
    float cam[3] = { camx, camy, camz };
    zmode = getenv("NOZ") ? 0 : 1;
    fig_draw(&l, &w, &st, M.f[who].x, M.f[who].z, M.f[who].yaw, cam, emit, 0);
    zmode = 0;
}
static void begin(void) {
    zclear();
    memset(&M, 0, sizeof M); M.n = 2; M.dom_a = M.dom_d = -1;
    for (int i = 0; i < 2; i++) { M.f[i].hp = M.f[i].max_hp = 100; M.roster[i].taunt = i; M.f[i].id = i; M.f[i].state = FS_IDLE; M.f[i].yaw = 0; }
}

static void save(const char *p) {
    FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { unsigned short c = fb[i]; fputc((c & 31) * 8, f); fputc(((c >> 5) & 31) * 8, f); fputc(((c >> 10) & 31) * 8, f); }
    fclose(f);
}
int main(int argc, char **argv) {
    int sheet = argc > 2 ? atoi(argv[2]) : 0;
    clear(0, 0, SW, SH);
    fig_tex_hook = emit_tex; fig_gou_hook = emit_gou;
    if (sheet == 99) {   /* close-up of the head and chest: textured face and shirt */
        begin(); M.frames = 30; M.f[0].x = -0.35f; M.f[1].x = 0.35f; M.f[0].yaw = 0; M.f[1].yaw = 0.5f;
        clear(0, 0, SW, SH); ground(); setcam(0, 1.55f, 2.1f, 0.0f);
        draw(0); draw(1); save(argv[1]); return 0;
    }
    if (sheet == 98) {   /* both fighters, full body, at roughly the match camera */
        begin(); M.frames = 30; M.f[0].x = -0.7f; M.f[1].x = 0.7f; M.f[0].yaw = 0.5f; M.f[1].yaw = -0.5f;
        clear(0, 0, SW, SH); ground(); setcam(0, 2.6f, 5.2f, -0.25f); draw(0); draw(1); save(argv[1]); return 0;
    }
    if (sheet == 97) {   /* the AKI states: tie-up face to face, waist lock from behind, groggy, whipped into the ropes */
        static unsigned short scratch[SW * SH]; memcpy(scratch, fb, sizeof fb);
        for (int k = 0; k < 4; k++) {
            begin(); M.frames = 30 + k * 7;
            if (k < 2) { M.f[0].x = -0.45f; M.f[1].x = 0.45f; M.f[0].yaw = PI_F / 2; M.f[1].yaw = k ? PI_F / 2 : -PI_F / 2;
                M.f[0].state = FS_LOCK; M.f[0].target = 1; M.f[0].lock_back = k; M.f[1].state = FS_LOCKED; }
            else if (k == 2) { M.f[0].state = FS_DAZED; M.f[0].x = 0; M.f[1].x = 9; }
            else { M.f[0].state = FS_WHIP; M.f[0].x = 0; M.f[0].yaw = PI_F / 2; M.f[1].x = 9; }
            clear(0, 0, SW, SH); ground(); setcam(0, 1.1f, 5.0f, 0.0f); draw(0); if (k < 2) draw(1);
            for (int y = 0; y < SH; y++) for (int x = 0; x < 80; x++) scratch[y * SW + k * 80 + x] = fb[y * SW + SW / 2 - 40 + x];
        }
        memcpy(fb, scratch, sizeof fb); save(argv[1]); return 0;
    }
    if (sheet == 0) {
        struct { int st, mv, t; int who; } C[10] = {
            { FS_IDLE, 0, 0, 0 }, { FS_WALK, 0, 0, 0 }, { FS_RUN, 0, 0, 0 }, { FS_STRIKE, 0, 6, 0 }, { FS_STRIKE, 2, 14, 0 },
            { FS_STRIKE, 3, 14, 0 }, { FS_TAUNT, 0, 20, 0 }, { FS_DOWN, 0, 20, 0 }, { FS_GETUP, 0, 12, 0 }, { FS_TAUNT, 0, 20, 1 } };
        for (int i = 0; i < 10; i++) {
            int cx = (i % 5) * 64, cy = (i / 5) * 120;
            begin(); M.frames = 40 + i * 3;
            M.f[0].state = C[i].st; M.f[0].move = C[i].mv; M.f[0].t = C[i].t; M.f[0].dur = 28; M.f[0].x = M.f[0].z = 0;
            if (C[i].who) { M.f[1] = M.f[0]; M.f[1].id = 1; M.f[0].state = FS_IDLE; }
            /* one figure per cell: a camera that frames the cell by shifting the view */
            setcam(0, 1.1f, 7.5f, 0.0f);
            /* render into a scratch then blit the cell */
            static unsigned short scratch[SW * SH]; memcpy(scratch, fb, sizeof fb); clear(0, 0, SW, SH); ground();
            draw(C[i].who);
            for (int y = 0; y < 120; y++) for (int x = 0; x < 64; x++) { int sx = SW / 2 - 32 + x, sy = SH / 2 - 50 + y; if (sx >= 0 && sx < SW && sy >= 0 && sy < SH) scratch[(cy + y) * SW + cx + x] = fb[sy * SW + sx]; }
            memcpy(fb, scratch, sizeof fb);
        }
    } else {
        static const int MV[8] = { 6, 7, 8, 9, 11, 12, 18, 21 };
        int i = sheet - 2; static unsigned short scratch[SW * SH];
        for (int ph = 0; ph < 3; ph++) {
            begin(); M.frames = 30; const WrMove *mv = wr_move(MV[i]);
            M.f[0].x = -0.75f; M.f[1].x = 0.75f; M.f[0].yaw = PI_F / 2; M.f[1].yaw = -PI_F / 2;
            int tt = ph == 0 ? mv->startup / 2 : ph == 1 ? mv->startup : mv->startup + mv->active;
            M.f[0].state = FS_GRAPPLE; M.f[0].move = MV[i]; M.f[0].t = tt; M.f[0].dur = mv->startup + mv->active + mv->recovery;
            M.f[1].state = FS_HELD; M.f[1].last_hit_by = 0;
            if (MV[i] == 21) { M.f[0].state = FS_SUB; M.f[1].state = FS_SUBHELD; M.dom_a = 0; M.dom_d = 1; M.dom_meter = 60; }
            clear(0, 0, SW, SH); ground(); setcam(0, 1.1f, 6.0f, 0.0f);
            draw(0); draw(1);
            for (int y = 0; y < SH; y++) for (int x = 0; x < 106; x++) scratch[y * SW + ph * 106 + x] = fb[y * SW + 107 + x];
        }
        memcpy(fb, scratch, sizeof fb);
    }
    save(argv[1]); return 0;
}
