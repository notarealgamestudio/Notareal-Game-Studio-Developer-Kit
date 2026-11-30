/* Game Boy Advance HAL: Mode 3 bitmap, the shared soft framebuffer, SRAM save, two pulse channels. */
#include "../source/mon.h"
#define HAL_SCR_W 240
#define HAL_SCR_H 160
#include "../source/softfb.h"
#define R16(a) (*(volatile u16 *)(a))
#define R8(a)  (*(volatile u8 *)(a))
#define DISPCNT R16(0x04000000)
#define VCOUNT  R16(0x04000006)
#define KEYIN   R16(0x04000130)

/* freestanding libc bits GCC emits for struct copies and zeroing */
void *memcpy(void *d, const void *s, unsigned int n) { u8 *a = (u8 *)d; const u8 *b = (const u8 *)s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned int n) { u8 *a = (u8 *)d; while (n--) *a++ = (u8)c; return d; }

void hal_init(void) { DISPCNT = 0x0403; }             /* mode 3, background 2 on */
void hal_clear(u8 c) { sf_clear(c); }
void hal_rect(i16 x, i16 y, i16 w, i16 h, u8 c) { sf_rect(x, y, w, h, c); }
void hal_creature(i16 x, i16 y, i16 w, u8 shape, u8 tint, u8 flip) { sf_creature(x, y, w, shape, tint, flip); }
static void vwait(void) { while (VCOUNT >= 160) ; while (VCOUNT < 160) ; }
void hal_frame(void) {
    u16 *dst = (u16 *)0x06000000;
    unsigned int i;
    vwait();
    for (i = 0; i < (unsigned int)HAL_SCR_W * HAL_SCR_H; i++) dst[i] = PAL16[FB[i]];
}
u8 hal_pad(void) {
    u16 k = (u16)~KEYIN; u8 r = 0;
    if (k & 1) r |= P_A; if (k & 2) r |= P_B; if (k & 8) r |= P_START;
    if (k & 16) r |= P_R; if (k & 32) r |= P_L; if (k & 64) r |= P_U; if (k & 128) r |= P_D;
    return r;
}
void hal_sound(u8 voice, u8 note, u8 vol) {
    static const u16 reg[24] = { 0x7FFF, 0x71F7, 0x6B8A, 0x6590, 0x6000, 0x5AC8, 0x55E8, 0x5160,
        0x4D2E, 0x494C, 0x45BA, 0x4274, 0x3F77, 0x3CBE, 0x3A3C, 0x37F6, 0x35ED, 0x341C, 0x3277, 0x30FD,
        0x2FA0, 0x2E67, 0x2D45, 0x2C3B };
    u16 f;
    (void)voice;
    if (!note || !vol) { R16(0x04000062) = 0; R16(0x04000064) = 0x8000; return; }
    f = reg[(note - 48) % 24];
    R16(0x04000062) = (u16)((vol << 12) | 0x80);
    R16(0x04000064) = (u16)(0x8000 | f);
}
/* 32 KB of cartridge SRAM: one save slot at the start */
int hal_save(const void *data, int n) {
    const u8 *p = (const u8 *)data; int i;
    if (n > 32768) return 0;
    for (i = 0; i < n; i++) R8(0x0E000000 + i) = p[i];
    return 1;
}
int hal_load(void *data, int n) {
    u8 *p = (u8 *)data; int i;
    if (n > 32768) return 0;
    if (R8(0x0E000000) == 0xFF) return 0;
    for (i = 0; i < n; i++) p[i] = R8(0x0E000000 + i);
    return 1;
}
