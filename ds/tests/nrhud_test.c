#include <stdio.h>
#include <string.h>
#include "../engine/common/nrhud.h"
static int fails, minx, miny, maxx, maxy, ntext, nrect; static char last[32];
static void rf(void *u, int x, int y, int w, int h, unsigned short c) { (void)u; (void)c; nrect++; if (x < minx) minx = x; if (y < miny) miny = y; if (x + w > maxx) maxx = x + w; if (y + h > maxy) maxy = y + h; }
static void tf(void *u, int x, int y, const char *s, unsigned short c) { (void)u; (void)c; ntext++; strncpy(last, s, 31); int w = (int)strlen(s) * 8; if (x < minx) minx = x; if (y < miny) miny = y; if (x + w > maxx) maxx = x + w; if (y + 8 > maxy) maxy = y + 8; }
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s\n", m); fails++; } else printf("PASS %s\n", m); } while (0)
int main(void)
{
    for (int c = 0; c < HUD_N_CONSOLES; c++) {
        Hud h; hud_init(&h, (HudConsole)c, rf, tf, 0); minx = miny = 9999; maxx = maxy = 0;
        for (int a = 0; a < 6; a++) { hud_meter(&h, (HudAnchor)a, "SPECIAL", 50, 100, HUD_GREEN); hud_meter(&h, (HudAnchor)a, "A VERY LONG LABEL", 100, 100, HUD_RED); }
        hud_timer(&h, 125); hud_combo(&h, 1200, 4); hud_banner(&h, "BAIL!");
        const HudScreen *s = &HUD_SCREENS[c];
        char m[64]; snprintf(m, sizeof m, "console %d: everything stays inside the safe area", c);
        CHECK(minx >= s->safe - 1 && miny >= s->safe - 1 && maxx <= s->w - s->safe + 1 && maxy <= s->h - s->safe + 1, m);
    }
    Hud h; hud_init(&h, HUD_DS, rf, tf, 0); hud_label(&h, 10, 10, "A VERY LONG LABEL HERE", HUD_WHITE); CHECK(strlen(last) == 12, "long labels are cut to 12 characters");
    hud_label(&h, 10, 10, "hello", HUD_WHITE); CHECK(strcmp(last, "HELLO") == 0, "labels are upper case");
    ntext = 0; hud_label(&h, 10, 10, "X", HUD_WHITE); CHECK(ntext == 5, "every label has a 4-way outline plus the text");
    int x1, y1, x2, y2; hud_init(&h, HUD_N64, rf, tf, 0); hud_place(&h, HUD_TL, 100, &x1, &y1); hud_place(&h, HUD_TL, 100, &x2, &y2);
    CHECK(x1 == x2 && y2 == y1 + hud_row_h(), "pieces at one anchor stack downward");
    hud_place(&h, HUD_BL, 100, &x1, &y1); hud_place(&h, HUD_BL, 100, &x2, &y2); CHECK(y2 == y1 - hud_row_h(), "bottom anchors stack upward");
    hud_frame_begin(&h); hud_place(&h, HUD_TL, 100, &x1, &y1); CHECK(y1 == HUD_SCREENS[HUD_N64].safe, "a new frame starts at the top again");
    printf("%d failed\n", fails); return fails != 0;
}
