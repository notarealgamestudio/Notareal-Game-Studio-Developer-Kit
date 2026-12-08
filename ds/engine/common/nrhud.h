/* nrhud.h - the shared HUD vocabulary for every Notareal game (WP-7.4).
 * One set of HUD pieces (meter, label, timer, combo, banner, prompt) laid out in a console's SAFE AREA, so every game reads the same.
 * Header-only; you give it two drawing callbacks (fill a rect, draw 8x8 text) and it does the layout.
 *
 *   Hud h; hud_init(&h, HUD_DS, rectfn, textfn, user);
 *   hud_meter(&h, HUD_TL, "HEALTH", hp, 100, HUD_GREEN);   // top-left meter with a label
 *   hud_timer(&h, secs);  hud_combo(&h, pts, n);  hud_banner(&h, "BAIL!");
 *
 * Rules the layout enforces (so a game cannot drift): text is 8x8 UPPER CASE, never scaled past 2x; a 2 px dark outline sits behind every label
 * for readability on any background; every element stays inside the safe area (TV overscan on N64/PSX, bezel on DS); labels are short
 * (max 12 chars, longer ones are cut, not wrapped). */
#ifndef NRHUD_H
#define NRHUD_H
#include <string.h>
#include <stdio.h>

typedef enum { HUD_DS, HUD_N64, HUD_PSX, HUD_SNES, HUD_N_CONSOLES } HudConsole;
typedef enum { HUD_TL, HUD_TR, HUD_BL, HUD_BR, HUD_TC, HUD_BC } HudAnchor;
typedef enum { HUD_WHITE = 0xFFFF, HUD_GREEN = 0x4ECA, HUD_RED = 0xF9A6, HUD_YELLOW = 0xFFE0, HUD_BLUE = 0x5DFF, HUD_BACK = 0x2108 } HudColor;   /* RGB565 */
typedef void (*HudRect)(void *user, int x, int y, int w, int h, unsigned short col);
typedef void (*HudText)(void *user, int x, int y, const char *s, unsigned short col);
typedef struct { int w, h, safe; } HudScreen;
static const HudScreen HUD_SCREENS[HUD_N_CONSOLES] = { { 256, 192, 6 }, { 320, 240, 16 }, { 320, 240, 14 }, { 256, 224, 8 } };   /* DS, N64, PSX, SNES */
typedef struct { HudConsole con; HudRect rect; HudText text; void *user; int lines[6]; } Hud;   /* lines[a] = rows already used at an anchor, so pieces stack */

static inline void hud_init(Hud *h, HudConsole c, HudRect r, HudText t, void *user) { memset(h, 0, sizeof *h); h->con = c; h->rect = r; h->text = t; h->user = user; }
static inline void hud_frame_begin(Hud *h) { memset(h->lines, 0, sizeof h->lines); }
static inline int hud_row_h(void) { return 14; }
/* where an element of width w goes at an anchor, stacking rows downward (or upward for bottom anchors) */
static inline void hud_place(Hud *h, HudAnchor a, int w, int *x, int *y)
{
    const HudScreen *s = &HUD_SCREENS[h->con]; int row = h->lines[a]++, hh = hud_row_h();
    switch (a) {
    case HUD_TL: *x = s->safe; break; case HUD_BL: *x = s->safe; break;
    case HUD_TR: case HUD_BR: *x = s->w - s->safe - w; break; default: *x = (s->w - w) / 2; break;
    }
    if (a == HUD_BL || a == HUD_BR || a == HUD_BC) *y = s->h - s->safe - hh * (row + 1); else *y = s->safe + hh * row;
}
static inline void hud_label(Hud *h, int x, int y, const char *s, unsigned short col)
{
    char b[16]; strncpy(b, s, 12); b[12] = 0;                      /* cut, never wrap */
    for (char *p = b; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
    h->text(h->user, x - 1, y, b, HUD_BACK); h->text(h->user, x + 1, y, b, HUD_BACK); h->text(h->user, x, y - 1, b, HUD_BACK); h->text(h->user, x, y + 1, b, HUD_BACK);   /* outline */
    h->text(h->user, x, y, b, col);
}
static inline int hud_text_w(const char *s) { int n = (int)strlen(s); return (n > 12 ? 12 : n) * 8; }
static inline void hud_meter(Hud *h, HudAnchor a, const char *label, int v, int vmax, unsigned short col)
{
    int w = 12 * 8 + 4, x, y; hud_place(h, a, w, &x, &y);
    if (vmax < 1) vmax = 1;
    if (v < 0) v = 0;
    if (v > vmax) v = vmax;
    hud_label(h, x, y, label, HUD_WHITE);
    h->rect(h->user, x + 2, y + 9, 12 * 8, 3, HUD_BACK); h->rect(h->user, x + 2, y + 9, (12 * 8) * v / vmax, 3, col);
}
static inline void hud_timer(Hud *h, int secs)
{
    char b[8]; if (secs < 0) secs = 0; snprintf(b, sizeof b, "%d:%02d", secs / 60, secs % 60);
    int x, y; hud_place(h, HUD_TC, hud_text_w(b), &x, &y); hud_label(h, x, y, b, secs <= 10 ? HUD_RED : HUD_WHITE);
}
static inline void hud_combo(Hud *h, int pts, int n)
{
    if (n < 1) return;
    char b[16];
    snprintf(b, sizeof b, "%dX%d", pts, n);
    int x, y; hud_place(h, HUD_TR, hud_text_w(b), &x, &y); hud_label(h, x, y, b, HUD_YELLOW);
}
static inline void hud_banner(Hud *h, const char *s)
{
    const HudScreen *sc = &HUD_SCREENS[h->con]; int x = (sc->w - hud_text_w(s)) / 2, y = sc->h / 3; hud_label(h, x, y, s, HUD_YELLOW);
}

/* ---- data-driven layout (WP-5.3): the studio's HUD editor writes a table of pieces; the game just calls hud_draw_layout each frame.
 * kind: 0 label (text), 1 value (text is a printf format with one %d, src = which number), 2 meter (text = label, src = value, src2 = max),
 * 3 timer (src = seconds), 4 clock (src = minutes of the day, shown 6:04AM). Anchors are HudAnchor. col is RGB565. */
typedef enum { HP_LABEL, HP_VALUE, HP_METER, HP_TIMER, HP_CLOCK } HudKind;
typedef struct { unsigned char kind, anchor, src, src2; unsigned short col; char text[14]; } HudPiece;
typedef int (*HudGet)(void *user, int src);
static inline void hud_draw_layout(Hud *h, const HudPiece *p, int n, HudGet get, void *user)
{
    hud_frame_begin(h);
    for (int i = 0; i < n; i++) {
        char b[24]; int x, y; const HudPiece *q = &p[i]; unsigned short col = q->col ? q->col : HUD_WHITE;
        switch (q->kind) {
        case HP_LABEL: hud_place(h, (HudAnchor)q->anchor, hud_text_w(q->text), &x, &y); hud_label(h, x, y, q->text, col); break;
        case HP_VALUE: snprintf(b, sizeof b, q->text, get(user, q->src)); hud_place(h, (HudAnchor)q->anchor, hud_text_w(b), &x, &y); hud_label(h, x, y, b, col); break;
        case HP_METER: { int v = get(user, q->src), m = get(user, q->src2); hud_meter(h, (HudAnchor)q->anchor, q->text, v, m, col); } break;
        case HP_TIMER: { int sec = get(user, q->src); if (sec < 0) sec = 0; snprintf(b, sizeof b, "%d:%02d", sec / 60, sec % 60); hud_place(h, (HudAnchor)q->anchor, hud_text_w(b), &x, &y); hud_label(h, x, y, b, sec <= 10 ? HUD_RED : col); } break;
        case HP_CLOCK: { int m = get(user, q->src), hr = (m / 60) % 24, mi = m % 60; int h12 = hr % 12 ? hr % 12 : 12; snprintf(b, sizeof b, "%d:%02d%s", h12, mi, hr >= 12 && hr < 24 ? "PM" : "AM"); hud_place(h, (HudAnchor)q->anchor, hud_text_w(b), &x, &y); hud_label(h, x, y, b, col); } break;
        }
    }
}
#endif
