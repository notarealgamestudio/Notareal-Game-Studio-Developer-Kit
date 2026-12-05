/* host/nds.h - a tiny stand-in for libnds, enough to compile and render the DS engines' 16-bit
 * framebuffer code on a normal PC (see basket_court_dump.c). Nothing here talks to a DS. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t s32;
typedef volatile uint16_t vu16;

#define BIT(n) (1u << (n))
#define RGB15(r, g, b) ((u16)((r) | ((g) << 5) | ((b) << 10)))
#define ARGB16(a, r, g, b) ((u16)((a) << 15 | (r) | ((g) << 5) | ((b) << 10)))

#define MODE_5_2D 0x10000
#define DISPLAY_BG0_ACTIVE (1 << 8)
#define DISPLAY_BG3_ACTIVE (1 << 11)
#define VRAM_A_MAIN_BG 1
#define VRAM_C_SUB_BG 3
#define BgType_Bmp16 0
#define BgSize_B16_256x256 0
#define BgSize_B16_512x256 1
#define BgSize_B16_256x512 2
#define BgSize_B16_512x512 3

#define KEY_A (1 << 0)
#define KEY_B (1 << 1)
#define KEY_SELECT (1 << 2)
#define KEY_START (1 << 3)
#define KEY_RIGHT (1 << 4)
#define KEY_LEFT (1 << 5)
#define KEY_UP (1 << 6)
#define KEY_DOWN (1 << 7)
#define KEY_R (1 << 8)
#define KEY_L (1 << 9)
#define KEY_X (1 << 10)
#define KEY_Y (1 << 11)
#define KEY_TOUCH (1 << 12)

static u16 host_vram[512 * 512];
static u16 host_vcount;
#define REG_VCOUNT host_vcount

static inline void defaultExceptionHandler(void) {}
static inline void videoSetMode(int m) { (void)m; }
static inline void videoSetModeSub(int m) { (void)m; }
static inline void vramSetBankA(int b) { (void)b; }
static inline void vramSetBankB(int b) { (void)b; }
static inline void vramSetBankC(int b) { (void)b; }
static inline void vramSetBankD(int b) { (void)b; }
static inline int bgInit(int n, int t, int s, int a, int b) { (void)t; (void)s; (void)a; (void)b; return n; }
static inline int bgInitSub(int n, int t, int s, int a, int b) { (void)t; (void)s; (void)a; (void)b; return n; }
static inline void *bgGetGfxPtr(int bg) { (void)bg; return host_vram; }
static inline void swiWaitForVBlank(void) {}
static inline void dmaCopy(const void *src, void *dst, u32 n)
{
    const u16 *s = (const u16 *)src; u16 *d = (u16 *)dst;
    for (u32 i = 0; i < n / 2; i++) d[i] = s[i];
}
static inline void scanKeys(void) {}
static inline u32 keysDown(void) { return 0; }
static inline u32 keysHeld(void) { return 0; }
static inline void touchRead(void *p) { (void)p; }
