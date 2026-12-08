/* host/snes.h - a tiny stand-in for PVSnesLib, enough to compile and inspect an SNES engine's own C on a PC
 * (see ../basket_snes_draw_dump.c). Nothing here talks to a console: every hardware call is recorded or ignored. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;

#define OBJ_SMALL 0
#define OBJ_LARGE 1
#define OBJ_SHOW 0
#define OBJ_HIDE 1
#define OBJ_SIZE16_L32 (3 << 5)
#define SC_32x32 0
#define BG_MODE1 1
#define BG3_MODE1_PRIORITY_HIGH 0
#define KEY_A (1u << 7)
#define KEY_B (1u << 15)
#define KEY_X (1u << 14)
#define KEY_Y (1u << 13)
#define KEY_START (1u << 12)
#define KEY_UP (1u << 11)
#define KEY_DOWN (1u << 10)
#define KEY_LEFT (1u << 9)
#define KEY_RIGHT (1u << 8)

/* every OAM write is recorded so a test can look at what the engine actually drew */
typedef struct { u16 id, x, y, tile, pal, flip, size, shown; } HostOam;
static HostOam host_oam[128];
static int host_oam_n;
static inline void host_oam_reset(void) { host_oam_n = 0; }
static inline void oamSet(u16 id, u16 x, u16 y, u8 priority, u8 hflip, u8 vflip, u16 tile, u8 pal)
{
    (void)priority; (void)vflip;
    if (host_oam_n < 128) host_oam[host_oam_n++] = (HostOam){ id, x, y, tile, pal, hflip, 0, 1 };
}
static inline void oamSetEx(u16 id, u16 size, u16 hide)
{
    for (int i = 0; i < host_oam_n; i++) if (host_oam[i].id == id) { host_oam[i].size = size; host_oam[i].shown = hide == OBJ_SHOW; }
}
static inline void oamSetVisible(u16 id, u16 hide)
{
    for (int i = 0; i < host_oam_n; i++) if (host_oam[i].id == id) host_oam[i].shown = hide == OBJ_SHOW;
}
static inline void oamUpdate(void) {}
static inline void oamInit(void) {}
static inline void oamInitGfxAttr(u16 addr, u16 size) { (void)addr; (void)size; }
static inline void WaitForVBlank(void) {}
static inline u16 padsCurrent(u16 pad) { (void)pad; return 0; }
static inline void setBrightness(u8 b) { (void)b; }
static inline void setScreenOn(void) {}
static inline void setMode(u8 m, u8 s) { (void)m; (void)s; }
static inline void consoleInit(void) {}
static inline void bgSetGfxPtr(u8 bg, u16 p) { (void)bg; (void)p; }
static inline void bgSetMapPtr(u8 bg, u16 p, u16 s) { (void)bg; (void)p; (void)s; }
static inline void bgSetScroll(u8 bg, u16 x, u16 y) { (void)bg; (void)x; (void)y; }
static inline void bgSetEnable(u8 bg) { (void)bg; }
static inline void bgSetDisable(u8 bg) { (void)bg; }
static inline void dmaCopyVram(u8 *src, u16 dst, u16 n) { (void)src; (void)dst; (void)n; }
static inline void dmaCopyCGram(u8 *src, u16 dst, u16 n) { (void)src; (void)dst; (void)n; }
