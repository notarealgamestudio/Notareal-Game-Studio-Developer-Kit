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
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x0, y0, x1, y1, x2, y2, x3, y3; unsigned char r1, g1, b1, r2, g2, b2, r3, g3, b3; } POLY_G4;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x0, y0, x1, y1, w, h; } TILE;
typedef struct { short vx, vy; } DVECTOR;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x0, y0, x1, y1, x2, y2; } POLY_F3;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code;
                 short x0, y0, u0, v0, clut, x1, y1, u1, v1, tpage, x2, y2, u2, v2, pad2, x3, y3, u3, v3, pad3; } POLY_FT4;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code;
                 short x0, y0, u0, v0, clut, x1, y1, u1, v1, tpage, x2, y2, u2, v2, pad2; } POLY_FT3;

typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x, y, u0, v0, clut; } SPRT_8;

typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { short m[3][3]; int t[3]; } MATRIX;

typedef struct { unsigned char stat, type; unsigned short btn; unsigned char ls_x; } PADTYPE;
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
static void DrawOTag(void *p) { (void)p; if (host_hud[0]) { memcpy(host_last_hud, host_hud, sizeof host_last_hud); host_hud[0] = 0; } }
static void ClearOTagR(unsigned int *ot, int n) { memset(ot, 0, (size_t)n * 4); }
static void addPrim(void *ot, void *p) { (void)ot; (void)p; host_ot_prims++; }
static void LoadImage(RECT *r, unsigned int *d) { (void)r; (void)d; }
static void SetDefDispEnv(DISPENV *e, int x, int y, int w, int h) { memset(e, 0, sizeof *e); e->disp.x = (short)x; e->disp.y = (short)y; e->disp.w = (unsigned short)w; e->disp.h = (unsigned short)h; }
static void SetDefDrawEnv(DRAWENV *e, int x, int y, int w, int h) { memset(e, 0, sizeof *e); e->clip.x = (short)x; e->clip.y = (short)y; e->clip.w = (unsigned short)w; e->clip.h = (unsigned short)h; }
#define setRGB0(p, r, g, b) do { (p)->r0 = (unsigned char)(r); (p)->g0 = (unsigned char)(g); (p)->b0 = (unsigned char)(b); } while (0)
#define setPolyF4(p) memset((p), 0, sizeof(POLY_F4))
#define setPolyG4(p) memset((p), 0, sizeof(POLY_G4))
#define setTile(p) memset((p), 0, sizeof(TILE))
#define setSemiTrans(p, v) do { (void)(p); (void)(v); } while (0)
#define setXY0(p, a, b) do { (p)->x0 = (short)(a); (p)->y0 = (short)(b); } while (0)
#define setWH(p, a, b) do { (p)->w = (short)(a); (p)->h = (short)(b); } while (0)
#define setXY4(p, a, b, c, d, e, f, g, h) do { (p)->x0 = (short)(a); (p)->y0 = (short)(b); (p)->x1 = (short)(c); (p)->y1 = (short)(d); \
    (p)->x2 = (short)(e); (p)->y2 = (short)(f); (p)->x3 = (short)(g); (p)->y3 = (short)(h); } while (0)
#define setRGB1(p, r, g, b) do { (p)->r1 = (unsigned char)(r); (p)->g1 = (unsigned char)(g); (p)->b1 = (unsigned char)(b); } while (0)
#define setRGB2(p, r, g, b) do { (p)->r2 = (unsigned char)(r); (p)->g2 = (unsigned char)(g); (p)->b2 = (unsigned char)(b); } while (0)
#define setRGB3(p, r, g, b) do { (p)->r3 = (unsigned char)(r); (p)->g3 = (unsigned char)(g); (p)->b3 = (unsigned char)(b); } while (0)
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
static void gte_nclip(void) { }
static void gte_stopz(int *z) { *z = 1; }
static void gte_stsz(int *z) { *z = 100; }
static void gte_stsz3(int *a, int *b, int *c) { *a = 100; *b = 100; *c = 100; }
static void gte_stsxy(void *xy) { short *p = (short *)xy; p[0] = 120; p[1] = 110; }
static void gte_stsxy3(short *a, short *b, short *c) { a[0] = 100; a[1] = 100; b[0] = 150; b[1] = 100; c[0] = 100; c[1] = 150; }

/* ---- pad: the test writes the raw pad words, the engine's own read_pad() decodes them ---- */
static void InitPAD(void *a, int la, void *b, int lb) { (void)a; (void)la; (void)b; (void)lb; }
static void StartPAD(void) { }
static void ChangeClearPAD(int v) { (void)v; }

/* ---- SPU: stand-in registers and no-op sound calls (the engine only needs the calls to compile) ---- */
#define SPU_TRANSFER_BY_DMA 0
#define SPU_TRANSFER_WAIT 1
#define SPU_MASTER_VOL_L host_spu_master_l
#define SPU_MASTER_VOL_R host_spu_master_r
#define SPU_CH_FREQ(ch) host_spu_freq[(ch) & 31]
#define SPU_CH_ADDR(ch) host_spu_addr[(ch) & 31]
#define SPU_CH_VOL_L(ch) host_spu_vol_l[(ch) & 31]
#define SPU_CH_VOL_R(ch) host_spu_vol_r[(ch) & 31]
#define SPU_CH_ADSR1(ch) host_spu_adsr1[(ch) & 31]
#define SPU_CH_ADSR2(ch) host_spu_adsr2[(ch) & 31]
static unsigned short host_spu_cd_l, host_spu_cd_r, host_spu_master_l, host_spu_master_r, host_spu_freq[32], host_spu_addr[32], host_spu_vol_l[32], host_spu_vol_r[32], host_spu_adsr1[32], host_spu_adsr2[32];
#define SPU_CD_VOL_L host_spu_cd_l
#define SPU_CD_VOL_R host_spu_cd_r
#define SpuSetCommonCDVolume(left, right) (SPU_CD_VOL_L = (left), SPU_CD_VOL_R = (right))
static void SpuInit(void) { }
static void SpuSetTransferMode(int m) { (void)m; }
static void SpuSetTransferStartAddr(int a) { (void)a; }
static int host_spu_keyon_n, host_spu_keyoff_n, host_spu_write_n;
static void SpuSetCommonMasterVolume(short l, short r) { host_spu_master_l = (unsigned short)l; host_spu_master_r = (unsigned short)r; }
static void SpuWrite(const void *d, int n) { (void)d; host_spu_write_n += n; }
static void SpuIsTransferCompleted(int m) { (void)m; }
static void SpuSetKey(int on, int mask) { (void)mask; if (on) host_spu_keyon_n++; else host_spu_keyoff_n++; }
static int getSPUAddr(int a) { return a; }
static int getSPUSampleRate(int r) { return r; }

/* ---- CD-ROM: the test's host_cd_file(name, &size) gives the stand-in blob for a disc file ---- */
typedef struct { unsigned char minute, second, sector, track; } CdlLOC;
typedef struct { CdlLOC pos; char name[16]; int size; } CdlFILE;
typedef struct { unsigned char file, chan; unsigned short pad; } CdlFILTER;
typedef struct { unsigned char track, index, track_minute, track_second, track_sector, minute, second, sector; } CdlLOCINFOP;
typedef int CdlCommand;
#define CdlNop 0x01
#define CdlSetloc 0x02
#define CdlPlay 0x03
#define CdlPause 0x09
#define CdlSetfilter 0x0d
#define CdlSetmode 0x0e
#define CdlReadS 0x1b
#define CdlGetlocP 0x11
#define CdlModeDA 0x01
#define CdlModeAP 0x02
#define CdlModeSF 0x08
#define CdlModeRT 0x40
#define CdlModeSpeed 0x80
#define CdlStatPlay 0x80
/* what the engine asked the drive: last command, filter channel, mode, stream starts, play state, CD-DA track */
static int host_cd_cmd, host_cd_chan = -1, host_cd_mode, host_cd_reads, host_cd_play, host_cd_track, host_cd_plays, host_cd_nops;
static int host_cd_noplay;   /* 1: the drive never reports the play bit (like some emulators) */
static int host_cd_pos;      /* drive position (LBA) answered by CdlGetlocP; the test sets it to reach the song's end */
static unsigned char host_bcd(int v) { return (unsigned char)(((v / 10) << 4) | (v % 10)); }
static int host_unbcd(unsigned char v) { return (v >> 4) * 10 + (v & 15); }
static int CdPosToInt(const CdlLOC *p) { return (host_unbcd(p->minute) * 60 + host_unbcd(p->second)) * 75 + host_unbcd(p->sector); }
static CdlLOC *CdIntToPos(int i, CdlLOC *p) {
    p->minute = host_bcd(i / 75 / 60); p->second = host_bcd((i / 75) % 60); p->sector = host_bcd(i % 75); p->track = 0;
    return p;
}
static int CdControl(CdlCommand cmd, const void *param, unsigned char *res) {
    host_cd_cmd = cmd;
    if (cmd == CdlSetmode && param) host_cd_mode = *(const unsigned char *)param;
    if (cmd == CdlSetfilter && param) host_cd_chan = ((const CdlFILTER *)param)->chan;
    if (cmd == CdlPlay && param) { host_cd_plays++; host_cd_track = *(const unsigned char *)param; host_cd_play = 1; }
    if (cmd == CdlReadS) { host_cd_reads++; host_cd_play = 1; }
    if (cmd == CdlPause) host_cd_play = 0;
    if (cmd == CdlNop) { host_cd_nops++; if (res) res[0] = (unsigned char)(0x02 | ((host_cd_play && !host_cd_noplay) ? CdlStatPlay : 0)); }
    if (cmd == CdlGetlocP && res) {
        CdlLOCINFOP *p = (CdlLOCINFOP *)res; int lba = host_cd_pos;
        memset(p, 0, sizeof *p);
        p->track = 1; p->index = 1;
        p->minute = host_bcd(lba / 75 / 60); p->second = host_bcd((lba / 75) % 60); p->sector = host_bcd(lba % 75);
    }
    return 1;
}
static int CdControlB(CdlCommand cmd, const void *param, unsigned char *res) { return CdControl(cmd, param, res); }
static int CdControlF(CdlCommand cmd, const void *param) { return CdControl(cmd, param, 0); }
static int CdStatus(void) { return host_cd_play ? CdlStatPlay : 0; }
static void *(*host_cd_file)(const char *name, int *size);
static const void *host_cd_data; static int host_cd_left;
static int CdInit(void) { return 1; }
static CdlFILE *CdSearchFile(CdlFILE *f, const char *name) {
    int sz = 0; void *d = 0;
    if (name && name[0] == '\\') name++;
    if (host_cd_file) d = host_cd_file(name, &sz);
    if (!d) return 0;
    host_cd_data = d; host_cd_left = sz;
    memset(f, 0, sizeof *f); f->size = sz;
    return f;
}
static int CdRead(int sectors, unsigned int *buf, int mode) {
    int n = sectors * 2048; (void)mode;
    if (n > host_cd_left) n = host_cd_left;
    if (host_cd_data && buf) memcpy(buf, host_cd_data, (size_t)n);
    host_cd_data = 0; host_cd_left = 0;
    return 1;
}
static int CdReadSync(int mode, unsigned char *res) { (void)mode; (void)res; return 0; }
#endif
#define NR_HOST 1
