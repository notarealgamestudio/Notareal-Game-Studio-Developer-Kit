/* host test for hud_draw_layout: prints "x y TEXT" for every main-colour text call, plus meters as "x y METER label v/max" */
#include <stdio.h>
#include "../engine/common/nrhud.h"
#include "hudlayout_gen.h"
static void rf(void *u, int x, int y, int w, int h, unsigned short c) { (void)u; (void)h; (void)c; if (w == 96 && h == 3 && c != HUD_BACK) printf("%d %d BAR %d\n", x - 2, y - 9, w * 0 + 0); }
static void tf(void *u, int x, int y, const char *s, unsigned short c) { (void)u; if (c != HUD_BACK) printf("%d %d %s\n", x, y, s); }
static int get(void *u, int src) { (void)u; static const int v[] = { 7, 100, 364, 75, 100, 125 }; return v[src]; }
int main(void) { Hud h; hud_init(&h, HUD_DS, rf, tf, 0); hud_draw_layout(&h, NR_HUDT, NR_HUDT_N, get, 0); return 0; }
