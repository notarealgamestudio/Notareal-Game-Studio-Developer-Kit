// Drawing helpers shared with the other 256x192 software-framebuffer DS engines (copied from godsim/main.c).
#pragma once
#define RGB(r, g, b) (RGB15(r, g, b) | BIT(15))
#define CRGB(r, g, b) ((u16)((r) | ((g) << 5) | ((b) << 10) | (1 << 15)))   // compile-time colour for static tables
#define C_BG RGB(2, 2, 6)
#define C_BTN RGB(5, 5, 11)
#define C_BTNH RGB(11, 11, 20)
#define C_ACC RGB(12, 24, 31)
#define C_GOLD RGB(30, 25, 8)
#define C_WHITE RGB(31, 31, 31)
#define C_GREY RGB(15, 15, 19)
#define C_RED RGB(30, 6, 6)
#define C_GRN RGB(8, 28, 12)
static u16 topb[256 * 192], botb[256 * 192]; static u16 *topv, *botv, *fb; static int ctopvram;
static inline void px(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) fb[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) { if (w < 0) { x += w; w = -w; } if (h < 0) { y += h; h = -h; } if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > 256) w = 256 - x; if (y + h > 192) h = 192 - y; if (w <= 0 || h <= 0) return; u32 cw = (u32)c | ((u32)c << 16); for (int j = y; j < y + h; j++) { u16 *d = &fb[j * 256 + x]; int n = w; if ((uintptr_t)d & 2) { *d++ = c; n--; } u32 *q = (u32 *)d; for (int i = 0; i < (n >> 1); i++) q[i] = cw; if (n & 1) d[n - 1] = c; } }   // clipped once, then 32-bit row writes
static void frame(int x, int y, int w, int h, u16 c) { for (int i = x; i < x + w; i++) { px(i, y, c); px(i, y + h - 1, c); } for (int j = y; j < y + h; j++) { px(x, j, c); px(x + w - 1, j, c); } }
static void glyph(int x, int y, int ch, u16 c) { if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) return; const u8 *g = font_bin + (ch - 32) * 64; if (x >= 0 && x <= 248 && y >= 0 && y <= 184) { u16 *d = &fb[y * 256 + x]; for (int j = 0; j < 8; j++, d += 256) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) d[i] = c; return; } for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) px(x + i, y + j, c); }
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) glyph(x, y, *s, c); }
static void textc(int cx, int y, const char *s, u16 c) { text(cx - (int)strlen(s) * 4, y, s, c); }
static void disc(int cx, int cy, int r, u16 c) { int rr = r * r + r / 2, w = 0; if (cx + r < 0 || cx - r > 255 || cy + r < 0 || cy - r > 191) return; for (int j = -r; j <= 0; j++) { while ((w + 1) * (w + 1) + j * j <= rr) w++; rect(cx - w, cy + j, 2 * w + 1, 1, c); if (j) rect(cx - w, cy - j, 2 * w + 1, 1, c); } }   // one span per row (same pixels as the old per-pixel test), off-screen discs cost nothing
static void ring(int cx, int cy, int r, u16 c) { for (int a = 0; a < 64; a++) px(cx + ((cosLerp(a * 512) * r) >> 12), cy + ((sinLerp(a * 512) * r) >> 12), c); }
static u16 mix(u16 a, u16 b, int t, int n) { int r = ((a & 31) * (n - t) + (b & 31) * t) / n, g = (((a >> 5) & 31) * (n - t) + ((b >> 5) & 31) * t) / n, bl = (((a >> 10) & 31) * (n - t) + ((b >> 10) & 31) * t) / n; return RGB(r, g, bl); }
static void grad(int y0, int y1, u16 ca, u16 cb) { for (int y = y0; y < y1; y++) { u16 c = mix(ca, cb, y - y0, y1 - y0); u32 w = (u32)c | ((u32)c << 16); u32 *row = (u32 *)&fb[y * 256]; for (int x = 0; x < 128; x++) row[x] = w; } }   // 32-bit stores: half the writes of the old per-pixel loop
