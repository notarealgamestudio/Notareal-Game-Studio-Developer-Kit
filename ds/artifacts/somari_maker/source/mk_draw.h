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
static void glyph(int x, int y, int ch, u16 c) { if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) return; const u8 *g = font_bin + (ch - 32) * 64; if (x >= 0 && x <= 246 && y >= 0 && y <= 182) { u16 *d = &fb[y * 256 + x]; for (int j = 0; j < 8; j++, d += 256) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { d[i + 257] = 0x8000; d[i] = c; } return; } for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { px(x + i + 1, y + j + 1, 0x8000); px(x + i, y + j, c); } }   // bold glyph + drop shadow: readable on any background
static void glyph_o(int x, int y, int ch, u16 c) { if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) return; const u8 *g = font_bin + (ch - 32) * 64; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { px(x + i - 1, y + j, 0x8000); px(x + i + 1, y + j, 0x8000); px(x + i, y + j - 1, 0x8000); px(x + i, y + j + 1, 0x8000); px(x + i + 1, y + j + 1, 0x8000); } for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) px(x + i, y + j, c); }
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) glyph(x, y, *s, c); }
static void texto(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) glyph_o(x, y, *s, c); }   // full outline (headings, HUD over busy art)
static void textc(int cx, int y, const char *s, u16 c) { text(cx - (int)strlen(s) * 4, y, s, c); }
static void disc(int cx, int cy, int r, u16 c) { int rr = r * r + r / 2, w = 0; if (cx + r < 0 || cx - r > 255 || cy + r < 0 || cy - r > 191) return; for (int j = -r; j <= 0; j++) { while ((w + 1) * (w + 1) + j * j <= rr) w++; rect(cx - w, cy + j, 2 * w + 1, 1, c); if (j) rect(cx - w, cy - j, 2 * w + 1, 1, c); } }   // one span per row (same pixels as the old per-pixel test), off-screen discs cost nothing
static void ring(int cx, int cy, int r, u16 c) { for (int a = 0; a < 64; a++) px(cx + ((cosLerp(a * 512) * r) >> 12), cy + ((sinLerp(a * 512) * r) >> 12), c); }
static u16 mix(u16 a, u16 b, int t, int n) { int r = ((a & 31) * (n - t) + (b & 31) * t) / n, g = (((a >> 5) & 31) * (n - t) + ((b >> 5) & 31) * t) / n, bl = (((a >> 10) & 31) * (n - t) + ((b >> 10) & 31) * t) / n; return RGB(r, g, bl); }
static void grad(int y0, int y1, u16 ca, u16 cb) { for (int y = y0; y < y1; y++) { u16 c = mix(ca, cb, y - y0, y1 - y0); u32 w = (u32)c | ((u32)c << 16); u32 *row = (u32 *)&fb[y * 256]; for (int x = 0; x < 128; x++) row[x] = w; } }   // 32-bit stores: half the writes of the old per-pixel loop

// ---- indexed-sprite blitters (atlas art: 8-bit palette index, 0 = transparent). pal = 128 RGB555 entries for the current theme+style.
static const u16 *cur_pal;
static inline u16 gold_mix(u16 c) { return (u16)((((c & 0x7BDE) >> 1) + ((C_GOLD & 0x7BDE) >> 1)) | 0x8000); }
static void blit(const u8 *s, int sw, int sh, int x, int y, int flip, int mode)
{
    const u16 *pal = cur_pal; int x0 = 0, x1 = sw, y0 = 0, y1 = sh; if (x < 0) x0 = -x; if (y < 0) y0 = -y; if (x + sw > 256) x1 = 256 - x; if (y + sh > 192) y1 = 192 - y;
    for (int j = y0; j < y1; j++) { const u8 *r = s + j * sw; u16 *d = &fb[(y + j) * 256 + x];
        if (!flip) { for (int i = x0; i < x1; i++) { int v = r[i]; if (v) { u16 c = pal[v]; d[i] = mode ? gold_mix(c) : c; } } }
        else for (int i = x0; i < x1; i++) { int v = r[sw - 1 - i]; if (v) { u16 c = pal[v]; d[i] = mode ? gold_mix(c) : c; } } }
}
static void blit_op(const u8 *s, int sw, int sh, int x, int y)   // fully opaque tile: no transparency test
{
    const u16 *pal = cur_pal; if (x < 0 || y < 0 || x + sw > 256 || y + sh > 192) { blit(s, sw, sh, x, y, 0, 0); return; }
    for (int j = 0; j < sh; j++) { const u8 *r = s + j * sw; u16 *d = &fb[(y + j) * 256 + x]; for (int i = 0; i < sw; i++) d[i] = pal[r[i]]; }
}
static void blit_sc(const u8 *s, int sw, int sh, int x, int y, int dw, int dh, int flip)   // nearest-neighbour scaled (editor zoom levels)
{
    const u16 *pal = cur_pal;
    for (int j = 0; j < dh; j++) { int yy = y + j; if ((unsigned)yy >= 192) continue; const u8 *r = s + (j * sh / dh) * sw;
        for (int i = 0; i < dw; i++) { int xx = x + i; if ((unsigned)xx >= 256) continue; int sx = i * sw / dw; int v = r[flip ? sw - 1 - sx : sx]; if (v) fb[yy * 256 + xx] = pal[v]; } }
}
static void blit_rgb(const u16 *s, int sw, int sh, int x, int y)   // 15-bit art (logo, user hero frames), bit15 or non-zero = opaque
{
    for (int j = 0; j < sh; j++) { int yy = y + j; if ((unsigned)yy >= 192) continue; for (int i = 0; i < sw; i++) { int xx = x + i; u16 c = s[j * sw + i]; if (c && (unsigned)xx < 256) fb[yy * 256 + xx] = c; } }
}
