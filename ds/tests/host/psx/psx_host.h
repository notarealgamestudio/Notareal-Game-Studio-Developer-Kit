/* Host stand-ins for the PlayStation libraries a PSn00bSDK engine uses, so the engine compiles AND its rules run on
 * this PC.  There is no GTE and no GPU: the geometry maths returns fixed on-screen corners, the drawing packets land
 * in ordinary memory, FntPrint text is kept for the test, and VSync counts frames.  See ds/tests/domino2_host_dump.c.
 * This is a test double for a PlayStation, never for shipping code. */
#ifndef NR_HOST_PSX_H
#define NR_HOST_PSX_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

typedef struct { short x, y; unsigned short w, h; } RECT;
typedef struct { RECT disp, screen; } DISPENV;
typedef struct { unsigned int pad; RECT clip; short ofs[2]; RECT tw; unsigned int tpage, dtd, isbg; unsigned char r0, g0, b0; } DRAWENV;

typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; } P_TAG;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x0, y0, x1, y1, x2, y2, x3, y3; } POLY_F4;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x0, y0, x1, y1, x2, y2; } POLY_F3;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code;
                 short x0, y0, u0, v0, clut, x1, y1, u1, v1, tpage, x2, y2, u2, v2, pad2, x3, y3, u3, v3, pad3; } POLY_FT4;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code;
                 short x0, y0, u0, v0, clut, x1, y1, u1, v1, tpage, x2, y2, u2, v2, pad2; } POLY_FT3;

typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x, y, u0, v0, clut; } SPRT_8;

typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { short m[3][3]; int t[3]; } MATRIX;

typedef struct { unsigned char stat, type; unsigned short btn; } PADTYPE;
#define PAD_SELECT 0x0001
#define PAD_L3 0x0002
#define PAD_R3 0x0004
#define PAD_START 0x0008
#define PAD_UP 0x0010
#define PAD_RIGHT 0x0020
#define PAD_DOWN 0x0040
#define PAD_LEFT 0x0080
#define PAD_L2 0x0100
#define PAD_R2 0x0200
#define PAD_L1 0x0400
#define PAD_R1 0x0800
#define PAD_TRIANGLE 0x1000
#define PAD_CIRCLE 0x2000
#define PAD_CROSS 0x4000
#define PAD_SQUARE 0x8000

/* ---- the HUD text of the last frame, kept for the test ---- */
static char host_hud[8192];
static char host_last_hud[8192];

/* ---- graphics: no-ops that keep the same shapes and count the frames ---- */
static long host_vsync_count;
static long host_ot_prims;
static void ResetGraph(int m) { (void)m; }
static void InitGeom(void) { }
static void DrawSync(int m) { (void)m; }
static void VSync(int m) { (void)m; host_vsync_count++; }
static void PutDispEnv(void *e) { (void)e; }
static void PutDrawEnv(void *e) { (void)e; }
static void SetDispMask(int m) { (void)m; }
/* every frame ends here, so this is where the collected HUD text becomes the frame's text for the test */
static void DrawOTag(void *p) { (void)p; memcpy(host_last_hud, host_hud, sizeof host_last_hud); host_hud[0] = 0; }
static void ClearOTagR(unsigned int *ot, int n) { memset(ot, 0, (size_t)n * 4); }
static void addPrim(void *ot, void *p) { (void)ot; (void)p; host_ot_prims++; }
static void LoadImage(RECT *r, unsigned int *d) { (void)r; (void)d; }
static void SetDefDispEnv(DISPENV *e, int x, int y, int w, int h) { memset(e, 0, sizeof *e); e->disp.x = (short)x; e->disp.y = (short)y; e->disp.w = (unsigned short)w; e->disp.h = (unsigned short)h; }
static void SetDefDrawEnv(DRAWENV *e, int x, int y, int w, int h) { memset(e, 0, sizeof *e); e->clip.x = (short)x; e->clip.y = (short)y; e->clip.w = (unsigned short)w; e->clip.h = (unsigned short)h; }
#define setRGB0(p, r, g, b) do { (p)->r0 = (unsigned char)(r); (p)->g0 = (unsigned char)(g); (p)->b0 = (unsigned char)(b); } while (0)
#define setPolyF4(p) memset((p), 0, sizeof(POLY_F4))
#define setPolyF3(p) memset((p), 0, sizeof(POLY_F3))
#define setPolyFT4(p) memset((p), 0, sizeof(POLY_FT4))
#define setPolyFT3(p) memset((p), 0, sizeof(POLY_FT3))
#define setUV4(p, a, b, c, d, e, f, g, h) do { (p)->u0 = (short)(a); (p)->v0 = (short)(b); (p)->u1 = (short)(c); (p)->v1 = (short)(d); \
    (p)->u2 = (short)(e); (p)->v2 = (short)(f); (p)->u3 = (short)(g); (p)->v3 = (short)(h); } while (0)
#define setUV3(p, a, b, c, d, e, f) do { (p)->u0 = (short)(a); (p)->v0 = (short)(b); (p)->u1 = (short)(c); (p)->v1 = (short)(d); \
    (p)->u2 = (short)(e); (p)->v2 = (short)(f); } while (0)

/* ---- text: FntPrint and FntSort lines are collected; DrawOTag keeps the frame's lines for the test ---- */
static void FntLoad(int x, int y) { (void)x; (void)y; }
static void FntOpen(int x, int y, int w, int h, int isbg, int n) { (void)x; (void)y; (void)w; (void)h; (void)isbg; (void)n; }
static void FntFlush(int id) { (void)id; memcpy(host_last_hud, host_hud, sizeof host_last_hud); host_hud[0] = 0; }
static void FntPrint(int id, const char *fmt, ...) {
    va_list ap; size_t n = strlen(host_hud); (void)id;
    va_start(ap, fmt); vsnprintf(host_hud + n, sizeof host_hud - n, fmt, ap); va_end(ap);
}
/* FntSort puts a line of text into the frame's ordering table; here the line is collected for the test instead */
static void *FntSort(unsigned int *ot, void *pri, int x, int y, const char *text) {
    size_t n = strlen(host_hud); (void)ot; (void)x; (void)y;
    if (n + strlen(text) + 2 < sizeof host_hud) { snprintf(host_hud + n, sizeof host_hud - n, "%s\n", text); }
    return pri;
}

/* ---- GTE: rotates nothing, but gives every vertex an on-screen corner and a depth, so packet building runs ---- */
static void gte_SetGeomOffset(int x, int y) { (void)x; (void)y; }
static void gte_SetGeomScreen(int h) { (void)h; }
static void gte_SetRotMatrix(const MATRIX *m) { (void)m; }
static void gte_SetTransMatrix(const MATRIX *m) { (void)m; }
static void gte_ldv0(const SVECTOR *v) { (void)v; }
static void gte_ldv1(const SVECTOR *v) { (void)v; }
static void gte_ldv2(const SVECTOR *v) { (void)v; }
static void gte_ldv3(const SVECTOR *a, const SVECTOR *b, const SVECTOR *c) { (void)a; (void)b; (void)c; }
static void gte_rtps(void) { }
static void gte_rtpt(void) { }
static void gte_nop(void) { }
static void gte_stsz(int *z) { *z = 100; }
static void gte_stsz3(int *a, int *b, int *c) { *a = 100; *b = 100; *c = 100; }
static void gte_stsxy(short *xy) { xy[0] = 120; xy[1] = 110; }
static void gte_stsxy3(short *a, short *b, short *c) { a[0] = 100; a[1] = 100; b[0] = 150; b[1] = 100; c[0] = 100; c[1] = 150; }

/* ---- pad: the test writes the raw pad words, the engine's own read_pad() decodes them ---- */
static void InitPAD(void *a, int la, void *b, int lb) { (void)a; (void)la; (void)b; (void)lb; }
static void StartPAD(void) { }
static void ChangeClearPAD(int v) { (void)v; }

#endif
