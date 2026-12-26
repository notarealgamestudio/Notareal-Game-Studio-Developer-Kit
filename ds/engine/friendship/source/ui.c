// Bitmap-font text for the 16-bit bottom screen (atlases made by tools/gen_m1_assets.py).
#include "fb.h"
#include <stdio.h>

// atlas: [H,0,0,0] then 95 x {u16 width, u16 offset} then 8-bit coverage pixels
int text_width(const u8 *font, const char *s)
{
    int w = 0;
    for (; *s; s++) {
        int c = (u8)*s; if (c < 32 || c > 126) c = '?';
        w += ((const u16 *)(font + 4))[(c - 32) * 2] - 1;
    }
    return w;
}

void draw_text(u16 *fb, const u8 *font, int x, int y, const char *s, u16 col)
{
    int H = font[0];
    const u16 *tab = (const u16 *)(font + 4);
    const u8 *pix = font + 4 + 95 * 4;
    int cr = col & 31, cg = (col >> 5) & 31, cb = (col >> 10) & 31;
    int yy0 = y < 0 ? -y : 0, yy1 = y + H > 192 ? 192 - y : H;
    if (yy1 <= yy0) return;
    for (; *s; s++) {
        int c = (u8)*s; if (c < 32 || c > 126) c = '?';
        int w = tab[(c - 32) * 2], off = tab[(c - 32) * 2 + 1];
        int xa = x < 0 ? 0 : x, xb = x + w > 256 ? 256 : x + w;
        if (xb > xa) {
            for (int yy = yy0; yy < yy1; yy++) {
                const u8 *src = pix + off + yy * w;
                u16 *dst = &fb[(y + yy) * 256];
                for (int px = xa; px < xb; px++) {
                    int a = src[px - x];
                    if (a < 24) continue;
                    u16 *d = &dst[px];
                    int dr = *d & 31, dg = (*d >> 5) & 31, db = (*d >> 10) & 31;
                    dr += ((cr - dr) * a) >> 8; dg += ((cg - dg) * a) >> 8; db += ((cb - db) * a) >> 8;
                    *d = RGB15(dr, dg, db) | BIT(15);
                }
            }
        }
        x += w - 1;
    }
}

void draw_text_c(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col)
{
    draw_text(fb, font, cx - text_width(font, s) / 2, y, s, col);
}

// Centred text that is squeezed sideways until it fits maxw, so a long name is never cut off.
void draw_text_fit(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col, int maxw)
{
    int tw = text_width(font, s);
    if (tw <= maxw || tw <= 0) { draw_text_c(fb, font, cx, y, s, col); return; }
    int H = font[0];
    const u16 *tab = (const u16 *)(font + 4);
    const u8 *pix = font + 4 + 95 * 4;
    int cr = col & 31, cg = (col >> 5) & 31, cb = (col >> 10) & 31;
    int pen = 0, total = 0;                       // total: the drawn width with the 1 px gaps
    for (const char *p = s; *p; p++) { int c = (u8)*p; if (c < 32 || c > 126) c = '?'; int adv = tab[(c - 32) * 2] - 1; total += adv > 0 ? adv : 1; }
    if (total <= 0) return;
    int x0 = cx - maxw / 2;
    for (const char *p = s; *p; p++) {
        int c = (u8)*p; if (c < 32 || c > 126) c = '?';
        int gw = tab[(c - 32) * 2], off = tab[(c - 32) * 2 + 1], adv = gw - 1;
        if (adv < 1) adv = 1;
        int d0 = pen * maxw / total, d1 = (pen + adv) * maxw / total;
        for (int d = d0; d < d1; d++) {
            int sx = d * total / maxw - pen;
            if (sx < 0) sx = 0;
            if (sx >= gw) sx = gw - 1;
            int px = x0 + d;
            if (px < 0 || px >= 256) continue;
            for (int yy = 0; yy < H; yy++) {
                int py = y + yy;
                if (py < 0 || py >= 192) continue;
                int a = pix[off + yy * gw + sx];
                if (a < 24) continue;
                u16 *q = &fb[py * 256 + px];
                int dr = *q & 31, dg = (*q >> 5) & 31, db = (*q >> 10) & 31;
                dr += ((cr - dr) * a) >> 8; dg += ((cg - dg) * a) >> 8; db += ((cb - db) * a) >> 8;
                *q = RGB15(dr, dg, db) | BIT(15);
            }
        }
        pen += adv;
    }
}

void fill_rect(u16 *fb, int x0, int y0, int x1, int y1, u16 col)
{
    // Clamp once and fill each row with aligned 32-bit stores: the menus fill a full 256x192 screen per redraw and
    // the old per-pixel bounds check made the creator, HUD and lists take a big part of the frame.
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > 256) x1 = 256; if (y1 > 192) y1 = 192;
    if (x1 <= x0 || y1 <= y0) return;
    u16 c = col | BIT(15);
    u32 c2 = c | ((u32)c << 16);
    for (int y = y0; y < y1; y++) {
        u16 *row = &fb[y * 256];
        int x = x0;
        if (x & 1) row[x++] = c;
        u32 *w = (u32 *)&row[x];
        int nw = (x1 - x) >> 1;
        for (int k = 0; k < nw; k++) w[k] = c2;
        if ((x1 - x) & 1) row[x1 - 1] = c;
    }
}

// ---------------------------------------------------------------- on-screen keyboard
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include <string.h>

// four key rows: letters, then digits, then SPACE / DEL / OK. All of it fits the 256x192 bottom screen.
static const char *KROWS[4] = { "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ.-'!", "0123456789" };
#define KB_Y0 57
#define KB_PITCH 23
#define KB_KEYH 21
#define KB_BOTY (KB_Y0 + 4 * KB_PITCH)

static void kb_draw(u16 *fb, const char *buf)
{
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 24, 3 + y / 48, 7 + y / 20));
    for (int y = 0; y < 22; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(25 - y / 2, 3, 5));
    fill_rect(fb, 0, 22, 256, 24, RGB15(29, 23, 7));
    draw_text_c(fb, font_big_bin, 128, 2, "ENTER NICKNAME", RGB15(31, 31, 31));
    fill_rect(fb, 8, 27, 248, 51, RGB15(1, 1, 3));
    fill_rect(fb, 8, 50, 248, 51, RGB15(29, 23, 7));
    draw_text_c(fb, font_big_bin, 128, 30, buf, RGB15(31, 27, 10));
    if ((frame >> 4) & 1) { int w = text_width(font_big_bin, buf); fill_rect(fb, 128 + w / 2 + 2, 32, 128 + w / 2 + 4, 48, RGB15(31, 31, 31)); }
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 10; c++) {
            int x0 = 8 + c * 24, y0 = KB_Y0 + r * KB_PITCH;
            fill_rect(fb, x0 + 1, y0, x0 + 23, y0 + KB_KEYH, RGB15(9, 9, 16));
            fill_rect(fb, x0 + 1, y0, x0 + 23, y0 + 1, RGB15(16, 17, 26));
            char s[2] = { KROWS[r][c], 0 };
            draw_text_c(fb, font_ui_bin, x0 + 12, y0 + 5, s, RGB15(31, 31, 31));
        }
    int y0 = KB_BOTY;
    fill_rect(fb, 9, y0, 127, y0 + KB_KEYH, RGB15(9, 9, 16)); draw_text_c(fb, font_ui_bin, 68, y0 + 5, "SPACE", RGB15(31, 31, 31));
    fill_rect(fb, 129, y0, 183, y0 + KB_KEYH, RGB15(14, 6, 6)); draw_text_c(fb, font_ui_bin, 156, y0 + 5, "DEL", RGB15(31, 31, 31));
    fill_rect(fb, 185, y0, 247, y0 + KB_KEYH, RGB15(25, 18, 3)); draw_text_c(fb, font_ui_bin, 216, y0 + 5, "OK", RGB15(31, 31, 31));
    draw_text_c(fb, font_ui_bin, 128, 177, "TAP THE KEYS. OK WHEN DONE.", RGB15(20, 21, 27));
}

int keyboard(u16 *fb, char *name, int maxlen, void (*top)(void))
{
    char buf[24];
    strncpy(buf, name, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    int n = strlen(buf), fresh = 1;
    kb_draw(fb, buf);
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        int changed = (frame & 15) == 0;
        if (kd & KEY_B) return 0;
        if (kd & KEY_START) break;
        if (kd & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            int x = tp.px, y = tp.py;
            if (y >= KB_Y0 && y < KB_BOTY && x >= 8 && x < 248) {
                int r = (y - KB_Y0) / KB_PITCH, c = (x - 8) / 24;
                if (r < 4 && c < 10) {
                    if (fresh) { n = 0; buf[0] = 0; }
                    if (n < maxlen) { buf[n++] = KROWS[r][c]; buf[n] = 0; }
                }
            } else if (y >= KB_BOTY && y < KB_BOTY + KB_KEYH) {
                if (x < 128) { if (n < maxlen && n > 0 && buf[n - 1] != ' ') { buf[n++] = ' '; buf[n] = 0; } }
                else if (x < 184) { if (n > 0) buf[--n] = 0; }
                else break;
            }
            changed = 1; fresh = 0;
        }
        if (changed) { kb_draw(fb, buf); ui_flip(fb_sub); }
        top();
        swiWaitForVBlank();
    }
    while (n > 0 && buf[n - 1] == ' ') buf[--n] = 0;
    if (n == 0) return 0;
    strcpy(name, buf);
    return 1;
}

#include "../../../shared/mailbox.h"

// ---------------------------------------------------------------- input layer
// On real hardware the touch position is not valid on the first frame the pen lands, so a "tap" is reported
// on the first frame of a touch that has a valid position; if the pen lifts before that, on release.
static touchPosition tap_pos;
static int tap_now, tap_fired, tap_was, tap_seen;
static u32 pad_xy_now, pad_xy_prev, pad_xy_down;

void input_scan(void)
{
    snd_input();
    scanKeys();
    {   /* X and Y sit in the ARM7's own keypad register, so libnds's ARM9 key state only has them when
         * the ARM7 fills it in. Read them straight from the mailbox every frame instead. */
        Mailbox *mb = MAILBOX;
        pad_xy_now = mb->magic == MB_MAGIC_ARM7 ? (mb->keyxy & (KEY_X | KEY_Y)) : 0;
    }
    pad_xy_down = pad_xy_now & ~pad_xy_prev; pad_xy_prev = pad_xy_now;
    sfx_tick();
    /* No beep on A, START or a tap. This used to play a 1320 Hz square on every press and a 880 Hz one on every tap,
     * so every menu pick, every level start and every line of dialogue chirped. The owner asked for it out. */
    tap_now = 0;
    {   /* The pen state comes from the mailbox, not from libnds's copy of it. The copy could hold a stale
         * position after the pen lifted, which kept the screen reported as touched and swallowed every tap after
         * the first one; the mailbox always tells the truth about the pen. */
        Mailbox *mb = MAILBOX;
        int pen = 0;
        touchPosition t = { 0 };
        if (mb->magic == MB_MAGIC_ARM7 && (mb->keyxy & KEY_TOUCH)) {
            t.rawx = mb->rawx; t.rawy = mb->rawy; t.px = mb->px; t.py = mb->py;
            pen = (t.px != 0 || t.py != 0) && t.px < 256 && t.py < 192;
        }
        if (pen) {
            tap_pos = t; tap_seen = 1;
            if (!tap_fired) { tap_fired = 1; tap_now = 1; }
            tap_was = 1;
        } else {
            if (tap_was && !tap_fired && tap_seen) tap_now = 1;
            tap_was = 0; tap_fired = 0; tap_seen = 0;
        }
    }
}

/* The ARM9's own key word cannot be trusted for X, Y, TOUCH and DEBUG in this build: measured in DeSmuME with no
 * key pressed, libnds reported 0x5c00 (X, Y, TOUCH, DEBUG all held), because the kit's ARM7 sends those buttons over
 * the mailbox instead. `kh & KEY_X` was therefore true on every frame, so the held-X rail catch ran all the time and
 * every vert air was grabbed by the coping on the way down. Only the ten buttons the ARM9 scans itself are taken from
 * libnds; X and Y come from the mailbox. */
#define KEYS_ARM9 0x03FFu      /* A B SELECT START RIGHT LEFT UP DOWN R L */
u32 keys_held(void) { return (keysHeld() & KEYS_ARM9) | pad_xy_now; }
u32 keys_down(void) { return (((keysDown() & KEYS_ARM9) | pad_xy_down) & ~KEY_TOUCH) | (tap_now ? KEY_TOUCH : 0); }
void touch_get(touchPosition *t) { *t = tap_pos; }


// Off-screen buffer for bottom-screen redraws (draw here, then ui_flip to the screen in one copy: no flicker).
u16 ui_back[256 * 192];
// DMA reads main RAM, not the CPU cache: flush first or the screen gets a stale mix of old and new pixels.
void ui_flip(u16 *dst) { DC_FlushRange(ui_back, sizeof ui_back); dmaCopyWords(3, ui_back, dst, sizeof ui_back); }
// Copy only a band of screen rows: the clock strip and map strip updates skip flushing and DMA of the rest.
void ui_flip_rows(u16 *dst, int y0, int y1)
{
    if (y0 < 0) y0 = 0; if (y1 > 192) y1 = 192;
    if (y1 <= y0) return;
    u32 off = (u32)y0 * 256, bytes = (u32)(y1 - y0) * 512;
    DC_FlushRange(&ui_back[off], bytes);
    dmaCopyWords(3, &ui_back[off], &dst[off], bytes);
}

/* A full screen of UI art, stored as a 256 colour palette and one index byte per pixel, so three screens cost
 * 48 KB each instead of 96 KB. The pixels land in the same 16-bit framebuffer the raw screens used. */
void blit_pal8(u16 *dst, const void *bin)
{
    const u16 *pal = (const u16 *)bin;
    const u8 *ix = (const u8 *)bin + 512;
    for (int i = 0; i < 256 * 192; i++) dst[i] = pal[ix[i]];
}

// Crop the face out of a 64x64 head texture as a 46x46 portrait.
void face_to_portrait(const u16 *tex, u16 *out)
{
    for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) out[y * 46 + x] = tex[(11 + y) * 64 + 17 + x * 30 / 46] | BIT(15);
}
