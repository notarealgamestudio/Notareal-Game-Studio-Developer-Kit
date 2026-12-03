/* NOTAREAL N64 framebuffer diagnostic. Shows the same test picture through different ways of getting pixels to the screen,
 * so a photo of each mode on the target device shows which paths display correctly. START = next mode, B = previous.
 * The mode number and its name are drawn big in the picture. Not a game. */
#include <libdragon.h>
#include <string.h>
#include <stdio.h>
#include "../../w3soft/source/font_data.h"
typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
#define W 320
#define H 240
static u16 back[W * H] __attribute__((aligned(64)));
enum { M_DIRECT16, M_DIRECT64, M_COPY3, M_COPY2, M_UNCACHED, M_32BPP, M_FILTER, M_COUNT };
static const char *NAME[M_COUNT] = { "DIRECT U16 3BUF", "DIRECT U64 3BUF", "COPY U16 3BUF", "COPY U16 2BUF", "UNCACHED 3BUF", "32BPP 2BUF", "RESAMPLE 16BPP" };
static int mode = -1, frame;
static void setmode(int m)
{
    if (mode >= 0) display_close();
    mode = m;
    bitdepth_t d = m == M_32BPP ? DEPTH_32_BPP : DEPTH_16_BPP; int bufs = (m == M_COPY2 || m == M_32BPP) ? 2 : 3;
    display_init(RESOLUTION_320x240, d, bufs, GAMMA_NONE, m == M_FILTER ? FILTERS_RESAMPLE : FILTERS_DISABLED);
}
#define RGB(r, g, b) ((u16)(((r) << 11) | ((g) << 6) | ((b) << 1) | 1))
static void txt(u16 *fb, int x, int y, const char *s, u16 c, int sc)
{
    for (; *s; s++, x += 8 * sc) { int ch = (unsigned char)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const unsigned char *g = font_bin + (ch - 32) * 64;
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) for (int a = 0; a < sc; a++) for (int b = 0; b < sc; b++) { int px = x + i * sc + a, py = y + j * sc + b; if ((unsigned)px < W && (unsigned)py < H) fb[py * W + px] = c; } }
}
/* the picture: colour bars + a moving bar (tearing/stale data), checker + labels, and a "dim panel" over a gradient (read-modify-write) */
static void picture(u16 *fb, int m)
{
    static const u16 bars[8] = { RGB(31,31,31), RGB(31,31,0), RGB(0,31,31), RGB(0,31,0), RGB(31,0,31), RGB(31,0,0), RGB(0,0,31), RGB(0,0,0) };
    for (int y = 0; y < 60; y++) for (int x = 0; x < W; x++) fb[y * W + x] = bars[x / 40];
    int mx = (frame * 3) % W; for (int y = 0; y < 60; y++) for (int x = mx; x < mx + 6 && x < W; x++) fb[y * W + x] = RGB(31, 31, 31) ^ 0xFFFE;
    for (int y = 60; y < 140; y++) for (int x = 0; x < W; x++) fb[y * W + x] = (((x >> 4) + (y >> 4)) & 1) ? RGB(24, 12, 4) : RGB(4, 12, 24);
    for (int y = 140; y < H; y++) for (int x = 0; x < W; x++) fb[y * W + x] = RGB(x * 31 / W, (y - 140) * 31 / 100, 31 - x * 31 / W);
    /* dim panel on the right half of the gradient: quarter brightness, two pixels per 32-bit read-modify-write, like the game HUD */
    for (int y = 160; y < 230; y++) { u32 *p = (u32 *)(fb + y * W + 160); for (int i = 0; i < 80; i++) p[i] = ((p[i] >> 2) & (0x39CEu * 0x10001u)) | 0x00010001u; }
    char b[48]; snprintf(b, sizeof b, "MODE %d/%d", m + 1, M_COUNT); txt(fb, 8, 66, b, RGB(31, 31, 31), 2); txt(fb, 8, 86, NAME[m], RGB(31, 31, 8), 2);
    snprintf(b, sizeof b, "FRAME %d", frame); txt(fb, 8, 112, b, RGB(31, 31, 31), 1); txt(fb, 8, 124, "START NEXT  B PREV", RGB(31, 31, 31), 1);
    txt(fb, 8, 146, "LEFT HALF PLAIN", RGB(31, 31, 31), 1); txt(fb, 168, 146, "RIGHT HALF DIM", RGB(31, 31, 31), 1);
}
static void present(void)
{
    surface_t *d = display_get(); int pitch = d->stride / (mode == M_32BPP ? 4 : 2);
    if (mode == M_DIRECT16) picture((u16 *)d->buffer, mode);   /* the picture is drawn straight into the display buffer */
    else if (mode == M_DIRECT64)
    {   picture(back, mode);   /* then written to the display buffer with 64-bit stores, as the Bmac upscale does */
        for (int y = 0; y < H; y++) { const u32 *s = (const u32 *)(back + y * W); u64 *o = (u64 *)((unsigned char *)d->buffer + y * d->stride); for (int x = 0; x < W / 4; x++) o[x] = ((u64)s[x * 2] << 32) | (u64)s[x * 2 + 1]; } }
    else if (mode == M_32BPP)
    {   picture(back, mode); u32 *o = (u32 *)d->buffer;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u16 c = back[y * W + x]; u32 r = (c >> 11) & 31, g = (c >> 6) & 31, bl = (c >> 1) & 31; o[y * pitch + x] = (((r << 3) | (r >> 2)) << 24) | (((g << 3) | (g >> 2)) << 16) | (((bl << 3) | (bl >> 2)) << 8) | 0xFF; } }
    else
    {   picture(back, mode); u16 *o = (u16 *)(mode == M_UNCACHED ? UncachedAddr(d->buffer) : d->buffer);   /* the old engines' path: plain 16-bit copy */
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) o[y * pitch + x] = back[y * W + x]; }
    if (mode != M_UNCACHED) data_cache_hit_writeback(d->buffer, d->stride * d->height);
    display_show(d);
}
int main(void)
{
    joypad_init(); setmode(M_COPY3);
    for (;;)
    {   joypad_poll(); joypad_buttons_t p = joypad_get_buttons_pressed(JOYPAD_PORT_1);
        if (p.start) setmode((mode + 1) % M_COUNT); else if (p.b) setmode((mode + M_COUNT - 1) % M_COUNT);
        present(); frame++;
    }
}
