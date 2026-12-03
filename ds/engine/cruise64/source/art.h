/* NOTAREAL Cruise 64: procedural art. Every texture, sprite and skyline is drawn in code at stage load, lit for the stage's time of day and
 * weather, so the ROM needs no art files and every look below is an editable function. Pixels are 15-bit BGR with bit 15 set; 0 = transparent. */
#ifndef ART_H
#define ART_H
#include "crz.h"
#include <stdlib.h>

#define TEXN 64
typedef struct { u16 px[TEXN * TEXN]; u16 avg_c; } Tex;
enum { TX_ROAD, TX_GROUND, TX_GROUND2, TX_ROCK, TX_WATER, TX_WALL, TX_KERB, TX_SIDEWALK, TX_TUNNEL, TX_FACADE, TX_COUNT };
typedef struct { u16 *px; int w, h; float world_h, aspect; } Spr;
enum { SP_PALM, SP_CACTUS, SP_PINE, SP_SNOWPINE, SP_OAK, SP_BUSH, SP_ROCK, SP_LAMP, SP_BILLBOARD, SP_SILO, SP_CHALET, SP_NEON, SP_TOWER_A, SP_TOWER_B, SP_TOWER_C, SP_SHOP, SP_DUNE, SP_CORN, SP_PYRAMID, SP_WINDMILL, SP_COUNT };
#define SKYW 1024
typedef struct {
    u16 skyTop, skyMid, skyHor, haze, sunc, ground_far; int ambR, ambG, ambB; int night, stars, fogseg, sunx, sunh; float fogk;
    int theme, tod, weather;
} Env;

static Tex ART_TEX[TX_COUNT];
static Spr ART_SPR[SP_COUNT];
static u16 ART_SKY_FAR[SKYW * 64], ART_SKY_NEAR[SKYW * 64], ART_CLOUD[SKYW * 24];
static u16 ART_SPRMEM[SP_COUNT * 64 * 96];
static Env ENV;
static unsigned art_seed = 1;

/* ---------- colour and noise ---------- */
static u16 art_rgb(int r, int g, int b) { if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0; if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31; return (u16)(r | (g << 5) | (b << 10) | 0x8000); }
static int cr_(u16 c) { return c & 31; } static int cg_(u16 c) { return (c >> 5) & 31; } static int cb_(u16 c) { return (c >> 10) & 31; }
static u16 art_mix(u16 a, u16 b, int f) { return art_rgb((cr_(a) * (32 - f) + cr_(b) * f) >> 5, (cg_(a) * (32 - f) + cg_(b) * f) >> 5, (cb_(a) * (32 - f) + cb_(b) * f) >> 5); }
/* lit colour: ambient (and tint) of the stage applied to 0..31 channels */
static u16 lit(int r, int g, int b) { return art_rgb(r * ENV.ambR / 32, g * ENV.ambG / 32, b * ENV.ambB / 32); }
static u16 litc(u16 c, int f) { return art_rgb(cr_(c) * ENV.ambR / 32 * f / 32, cg_(c) * ENV.ambG / 32 * f / 32, cb_(c) * ENV.ambB / 32 * f / 32); }
static unsigned hs2(unsigned x, unsigned y) { unsigned h = x * 374761393u + y * 668265263u + art_seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float vnoise(float x, float y) {
    int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = (hs2(xi, yi) & 1023) / 1023.0f, b = (hs2(xi + 1, yi) & 1023) / 1023.0f, c = (hs2(xi, yi + 1) & 1023) / 1023.0f, d = (hs2(xi + 1, yi + 1) & 1023) / 1023.0f;
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float fbm(float x, float y) { return vnoise(x, y) * 0.55f + vnoise(x * 2.1f, y * 2.1f) * 0.3f + vnoise(x * 4.3f, y * 4.3f) * 0.15f; }
/* tileable noise: sample on a torus of period p */
static float tnoise(int x, int y, int p, float sc) {
    float fx = (float)x / p, fy = (float)y / p; float a = vnoise(fx * sc, fy * sc), b = vnoise((fx - 1) * sc, fy * sc), c = vnoise(fx * sc, (fy - 1) * sc), d = vnoise((fx - 1) * sc, (fy - 1) * sc);
    return a * (1 - fx) * (1 - fy) + b * fx * (1 - fy) + c * (1 - fx) * fy + d * fx * fy;
}

/* ---------- environment for a stage ---------- */
static void env_setup(const CrStage *st) {
    Env *e = &ENV; memset(e, 0, sizeof *e); e->theme = st->theme; e->tod = st->tod; e->weather = st->weather; art_seed = st->seed * 7u + 3u;
    switch (st->tod) {
    case TOD_DAY: e->skyTop = art_rgb(5, 12, 27); e->skyMid = art_rgb(10, 19, 30); e->skyHor = art_rgb(21, 27, 31); e->haze = art_rgb(20, 25, 30); e->sunc = art_rgb(31, 31, 26); e->ambR = e->ambG = e->ambB = 32; e->sunx = 640; e->sunh = 40; break;
    case TOD_SUNSET: e->skyTop = art_rgb(4, 5, 15); e->skyMid = art_rgb(18, 8, 14); e->skyHor = art_rgb(31, 17, 5); e->haze = art_rgb(27, 15, 10); e->sunc = art_rgb(31, 24, 9); e->ambR = 32; e->ambG = 25; e->ambB = 19; e->sunx = 300; e->sunh = 15; break;
    case TOD_NIGHT: e->skyTop = art_rgb(1, 1, 6); e->skyMid = art_rgb(2, 3, 10); e->skyHor = art_rgb(7, 7, 15); e->haze = art_rgb(5, 5, 12); e->sunc = art_rgb(27, 28, 31); e->ambR = 14; e->ambG = 16; e->ambB = 26; e->night = 1; e->stars = 1; e->sunx = 760; e->sunh = 34; break;
    default: e->skyTop = art_rgb(6, 8, 20); e->skyMid = art_rgb(18, 14, 22); e->skyHor = art_rgb(30, 21, 16); e->haze = art_rgb(25, 19, 18); e->sunc = art_rgb(31, 27, 14); e->ambR = 29; e->ambG = 26; e->ambB = 26; e->sunx = 420; e->sunh = 12; break;
    }
    e->fogseg = 62;
    if (st->weather == WX_RAIN || st->weather == WX_STORM) { u16 g = e->night ? art_rgb(4, 5, 8) : art_rgb(12, 13, 16); e->skyTop = art_mix(e->skyTop, g, 22); e->skyMid = art_mix(e->skyMid, g, 22); e->skyHor = art_mix(e->skyHor, g, 20); e->haze = art_mix(e->haze, g, 20); e->ambR = e->ambR * 24 / 32; e->ambG = e->ambG * 25 / 32; e->ambB = e->ambB * 27 / 32; e->fogseg = 52; if (st->weather == WX_STORM) { e->skyTop = art_mix(e->skyTop, art_rgb(2, 2, 4), 12); e->fogseg = 44; } }
    if (st->weather == WX_SNOW) { u16 w = art_rgb(22, 24, 27); e->skyTop = art_mix(e->skyTop, w, 14); e->skyMid = art_mix(e->skyMid, w, 18); e->skyHor = art_mix(e->skyHor, w, 22); e->haze = art_mix(e->haze, w, 24); e->fogseg = 46; }
    if (st->weather == WX_FOG) { e->haze = art_mix(e->haze, art_rgb(22, 23, 24), 22); e->fogseg = 30; }
    e->ground_far = e->haze; e->fogk = 1.0f / (e->fogseg * CR_DS);
}

/* ---------- textures ---------- */
static void tx_fill(Tex *t, int r, int g, int b, int var, float sc, int detail) {
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
        float n = tnoise(x, y, TEXN, sc) - 0.5f; int sp = (int)(hs2(x, y) & 7) - 3; int d = (int)(n * var) + (detail ? sp * detail / 4 : 0);
        t->px[y * TEXN + x] = lit(r + d, g + d, b + d);
    }
}
static void art_textures(const CrStage *st) {
    int th = st->theme, wet = st->weather == WX_RAIN || st->weather == WX_STORM || th == TH_NEON;
    /* road: asphalt with edge lines and dashed lane lines; u across (four lanes), v along 8 m */
    Tex *t = &ART_TEX[TX_ROAD];
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
        float n = tnoise(x, y, TEXN, 12) - 0.5f; float n2 = tnoise(x * 3, y * 2, TEXN, 6) - 0.5f; int sp = (int)(hs2(x, y) & 7) - 3; int base = th == TH_SAHARA ? 16 : 14; int d = (int)(n * 5 + n2 * 3) + (wet ? 0 : sp / 4);
        int lane = (x * 4 / TEXN); int lx = x - lane * 16; float tire = (lx > 3 && lx < 7) || (lx > 9 && lx < 12) ? 1.0f : 0.0f;
        int patch = tnoise(x, y, TEXN, 2) > 0.74f ? 1 : 0;                       /* repaired asphalt patches */
        int crack = ((hs2(x >> 1, y >> 2) & 63) == 0) && !tire;                  /* hairline cracks */
        int rr = base + d - (int)(tire * 2.0f) + patch * 2, gg = rr, bb = base + (th == TH_SAHARA || th == TH_DESERT ? 1 : 3) + d - (int)(tire * 2.0f) + patch;   /* cool bluish asphalt under warm light: the Neon Dusk grade */
        if (crack) { rr -= 5; gg -= 5; bb -= 4; }
        if (wet) { float sh = tnoise(x * 2, y, TEXN, 3); int s2 = (int)(sh * 9); rr = 7 + d / 2 + s2 / 2; gg = 7 + d / 2 + s2 / 2; bb = 9 + d / 2 + s2; }
        u16 c = lit(rr, gg, bb);
        int edge = (x < 3 || x > TEXN - 4), dash = (x == 15 || x == 16 || x == 31 + 17 - 1 || x == 47 || x == 48 || x == 32) && ((y & 31) < 17);
        if (x == 32 || x == 31) dash = 0;
        if (edge) c = lit(31, 31, 29); else if (dash) c = lit(31, 31, 29);
        if ((x == 30 || x == 33) && !edge) c = lit(wet ? 22 : 29, wet ? 19 : 24, 3);   /* double yellow centre */
        if (edge && x < 3 && x == 2) c = lit(20, 20, 19);                              /* soft inner edge of the line */
        if (wet && (x == 15 || x == 47) && ((hs2(y, 3) & 3) == 0)) c = lit(12, 13, 20);
        t->px[y * TEXN + x] = c;
    }
    /* ground types */
    int gr[8][3] = { { 11, 18, 6 }, { 24, 17, 9 }, { 26, 27, 29 }, { 9, 17, 5 }, { 14, 14, 15 }, { 8, 17, 6 }, { 6, 6, 8 }, { 27, 21, 11 } }, g2[8][3] = { { 22, 20, 12 }, { 17, 11, 6 }, { 12, 12, 13 }, { 20, 18, 7 }, { 9, 9, 10 }, { 22, 24, 26 }, { 5, 5, 7 }, { 21, 15, 8 } };
    tx_fill(&ART_TEX[TX_GROUND], gr[th][0], gr[th][1], gr[th][2], 6, 5, 2);
    tx_fill(&ART_TEX[TX_GROUND2], g2[th][0], g2[th][1], g2[th][2], 7, 7, 2);
    if (th == TH_DESERT || th == TH_SAHARA) { for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) { float w = sinf((x + tnoise(x, y, TEXN, 3) * 14) * 0.45f + y * 0.22f); int d = (int)(w * 2); Tex *g = &ART_TEX[TX_GROUND]; u16 c = g->px[y * TEXN + x]; g->px[y * TEXN + x] = art_rgb(cr_(c) + d, cg_(c) + d, cb_(c) + d); } }
    if (th == TH_PLAINS) { t = &ART_TEX[TX_GROUND]; for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) if ((x >> 2) & 1) { u16 c = t->px[y * TEXN + x]; t->px[y * TEXN + x] = art_mix(c, lit(24, 21, 5), 12); } }
    if (th == TH_COAST || th == TH_DESERT || th == TH_SAHARA) { t = &ART_TEX[TX_GROUND2]; for (int i = 0; i < 90; i++) { int x = hs2(i, 1) & 63, y = hs2(i, 2) & 63; t->px[y * TEXN + x] = lit(th == TH_COAST ? 24 : 29, th == TH_COAST ? 22 : 24, th == TH_COAST ? 14 : 16); } }
    /* cliff rock with strata */
    t = &ART_TEX[TX_ROCK];
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
        float n = tnoise(x, y, TEXN, 4) - 0.5f; float st2 = tnoise(x / 2, y * 2, TEXN, 2) - 0.5f; int d = (int)(n * 14 + st2 * 9);
        int cr = th == TH_DESERT || th == TH_SAHARA ? 22 : th == TH_COAST ? 18 : 13, cg2 = th == TH_DESERT || th == TH_SAHARA ? 13 : th == TH_COAST ? 13 : 13, cb2 = th == TH_DESERT || th == TH_SAHARA ? 8 : th == TH_COAST ? 9 : 14;
        if (th == TH_MOUNTAIN || th == TH_ALPS) { if (y < 22 + (int)(n * 14)) { cr = 27; cg2 = 28; cb2 = 30; } }
        { int band = (int)(sinf(y * 0.55f + tnoise(x, y, TEXN, 3) * 5.0f) * 3.0f); /* painted strata: warm ochre bands against cooler shadow bands */ t->px[y * TEXN + x] = lit(cr + d + band, cg2 + d + band / 2, cb2 + d - band / 2); }
    }
    /* water with ripples (u scrolls in the renderer) */
    t = &ART_TEX[TX_WATER];
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
        float n = tnoise(x, y, TEXN, 8) - 0.5f; int d = (int)(n * 10); int hl = ((hs2(x / 3, y) & 15) == 0) ? 9 : 0;
        int r0 = th == TH_NEON || th == TH_CITY ? 3 : 3, g0 = th == TH_ALPS ? 15 : 12, b0 = th == TH_ALPS ? 20 : 22;
        t->px[y * TEXN + x] = lit(r0 + d / 2 + hl, g0 + d + hl, b0 + d + hl);
    }
    /* barrier / wall, kerb, sidewalk */
    t = &ART_TEX[TX_WALL];
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) { int d = (int)((tnoise(x, y, TEXN, 8) - 0.5f) * 8) + (int)(hs2(x, y) & 3); int band = (y > 26 && y < 36) ? -3 : 0; if ((x & 31) == 0) band -= 5; t->px[y * TEXN + x] = lit(17 + d + band, 17 + d + band, 17 + d + band); }
    for (int y = 0; y < 4; y++) for (int x = 0; x < TEXN; x++) t->px[y * TEXN + x] = lit(26, 26, 26);
    for (int y = 10; y < 22; y++) for (int x = 0; x < TEXN; x++) t->px[y * TEXN + x] = ((x >> 3) & 1) ? lit(26, 4, 3) : lit(26, 26, 26);
    t = &ART_TEX[TX_KERB]; for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) t->px[y * TEXN + x] = ((y >> 3) & 1) ? lit(28, 4, 3) : lit(28, 28, 28);
    t = &ART_TEX[TX_SIDEWALK]; for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) { int d = (int)(hs2(x, y) & 3); int j = ((x & 15) == 0 || (y & 15) == 0) ? -3 : 0; t->px[y * TEXN + x] = lit(15 + d + j, 15 + d + j, 16 + d + j); }
    /* tunnel wall: tiled concrete with a lamp strip */
    t = &ART_TEX[TX_TUNNEL];
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) { int d = (int)((tnoise(x, y, TEXN, 6) - 0.5f) * 8) + (int)(hs2(x, y) & 3); int j = ((x & 31) == 0) ? -4 : 0; t->px[y * TEXN + x] = lit(14 + d + j, 14 + d + j, 13 + d + j); if (y > 4 && y < 9) t->px[y * TEXN + x] = (x & 15) < 10 ? art_rgb(31, 29, 20) : lit(14, 14, 13); }
    /* building facade: window grid, lit at night */
    t = &ART_TEX[TX_FACADE];
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
        int wx = x & 7, wy = y & 7; int win = wx > 1 && wx < 6 && wy > 1 && wy < 6; int d = (int)(hs2(x >> 3, y >> 3) & 7);
        if (win) { if (ENV.night) { int on = (hs2(x >> 3, y >> 3) & 3) != 0; t->px[y * TEXN + x] = on ? art_rgb(28, 25 - (d & 3), 12 + (d & 3)) : lit(3, 4, 7); } else t->px[y * TEXN + x] = lit(8 + d / 2 + (6 - wy) * 2, 14 + d / 2 + (6 - wy) * 2, 22 + (6 - wy)); }
        else t->px[y * TEXN + x] = lit(th == TH_NEON ? 7 : 15 + d, th == TH_NEON ? 7 : 14 + d, th == TH_NEON ? 11 : 15 + d);
    }
}

/* ---------- sprites ---------- */
static u16 *sp_cur; static int sp_w, sp_h;
static void sp_px(int x, int y, u16 c) { if ((unsigned)x < (unsigned)sp_w && (unsigned)y < (unsigned)sp_h) sp_cur[y * sp_w + x] = c; }
static void sp_rect(int x0, int y0, int x1, int y1, u16 c) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) sp_px(x, y, c); }
static void sp_disc(int cx, int cy, int r, int cr, int cg, int cb, int var) {   /* shaded foliage ball: lit from the top left */
    for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { if (x * x + y * y > r * r) continue; float lx = (float)x / r, ly = (float)y / r; float l = 0.62f - 0.34f * lx - 0.42f * ly; int nz = (int)(hs2(cx + x, cy + y) & 7) - 3; int f = (int)(l * 26) + nz * var / 3; sp_px(cx + x, cy + y, lit(cr * f / 18, cg * f / 18, cb * f / 18)); }
}
static void sp_tri(int ax, int ay, int bx, int by, int cx, int cy, int cr, int cg, int cb, int var) {
    int miny = ay < by ? (ay < cy ? ay : cy) : (by < cy ? by : cy), maxy = ay > by ? (ay > cy ? ay : cy) : (by > cy ? by : cy);
    for (int y = miny; y <= maxy; y++) for (int x = 0; x < sp_w; x++) {
        int d1 = (x - bx) * (ay - by) - (ax - bx) * (y - by), d2 = (x - cx) * (by - cy) - (bx - cx) * (y - cy), d3 = (x - ax) * (cy - ay) - (cx - ax) * (y - ay);
        int neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0; if (neg && pos) continue;
        int nz = (int)(hs2(x, y) & 7) - 3; int f = 24 + (x < (ax + bx + cx) / 3 ? 5 : -4) + nz * var / 3; sp_px(x, y, lit(cr * f / 24, cg * f / 24, cb * f / 24));
    }
}
static void sp_line(int x0, int y0, int x1, int y1, int th, u16 c) {
    int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0); if (n < 1) n = 1;
    for (int i = 0; i <= n; i++) { int x = x0 + (x1 - x0) * i / n, y = y0 + (y1 - y0) * i / n; for (int a = -th / 2; a <= th / 2; a++) for (int b = -th / 2; b <= th / 2; b++) sp_px(x + a, y + b, c); }
}
static void sp_begin(int id, int w, int h, float world_h) {
    Spr *s = &ART_SPR[id]; s->px = ART_SPRMEM + id * 64 * 96; s->w = w; s->h = h; s->world_h = world_h; s->aspect = (float)w / h; sp_cur = s->px; sp_w = w; sp_h = h; memset(s->px, 0, w * h * 2);
}
static void sp_windows(int x0, int y0, int x1, int y1, int cw, int ch, int night_on) {
    for (int y = y0; y + ch <= y1; y += ch + 2) for (int x = x0; x + cw <= x1; x += cw + 2) {
        int h = (int)(hs2(x, y) & 7); u16 c = ENV.night ? ((h & 3) ? art_rgb(29, 26 - (h & 3), 11 + (h & 3) * 2) : lit(3, 4, 7)) : lit(8 + h, 14 + h, 21 + h / 2);
        if (night_on == 2 && (h & 1)) c = art_rgb(31, 8 + (h & 3) * 3, 20 + h);       /* neon tint */
        sp_rect(x, y, x + cw - 1, y + ch - 1, c);
    }
}
static void art_sprites(void) {
    int th = ENV.theme;
    /* palm: curved trunk, drooping fronds */
    sp_begin(SP_PALM, 48, 64, 10.0f);
    for (int i = 0; i < 40; i++) { int y = 63 - i, x = 24 + (int)(sinf(i * 0.07f) * 4); sp_rect(x - 1, y, x + 1, y, lit(14 - (i & 1), 9, 4)); }
    for (int k = 0; k < 7; k++) { float a = k * 0.9f - 2.7f; for (int i = 0; i < 20; i++) { float t = i / 19.0f; int x = 28 + (int)(cosf(a) * i * 1.2f), y = 24 + (int)(sinf(a * 0.4f) * i * 0.2f + t * t * 14); int sh = 6 + (int)((1 - t) * 6); sp_rect(x, y, x + 1, y + 1, lit(5 + sh / 3, 12 + sh, 4)); sp_px(x, y - 1, lit(8, 18, 6)); } }
    sp_disc(27, 26, 3, 10, 7, 3, 2);
    /* cactus: saguaro */
    sp_begin(SP_CACTUS, 40, 64, 5.5f);
    sp_rect(17, 10, 23, 63, lit(6, 15, 7)); sp_rect(18, 10, 19, 63, lit(9, 20, 10)); sp_rect(8, 28, 11, 44, lit(6, 15, 7)); sp_rect(8, 28, 16, 31, lit(6, 15, 7)); sp_rect(29, 20, 32, 38, lit(6, 15, 7)); sp_rect(24, 36, 32, 39, lit(6, 15, 7)); sp_rect(22, 12, 23, 63, lit(4, 11, 5));
    for (int i = 0; i < 40; i++) sp_px(hs2(i, 5) % 40, 10 + hs2(i, 6) % 53, lit(25, 25, 18));
    /* pine and snowy pine: stacked triangles */
    sp_begin(SP_PINE, 48, 64, 13.0f); sp_rect(22, 54, 25, 63, lit(10, 6, 3));
    for (int k = 0; k < 4; k++) sp_tri(24, 2 + k * 12, 24 - 21 + k * 3, 22 + k * 12, 24 + 21 - k * 3, 22 + k * 12, 3, 11, 5, 3);
    sp_begin(SP_SNOWPINE, 48, 64, 13.0f); sp_rect(22, 54, 25, 63, lit(10, 6, 3));
    for (int k = 0; k < 4; k++) { sp_tri(24, 2 + k * 12, 24 - 21 + k * 3, 22 + k * 12, 24 + 21 - k * 3, 22 + k * 12, 3, 10, 6, 3); sp_tri(24, 2 + k * 12, 24 - 12 + k * 2, 14 + k * 12, 24 + 12 - k * 2, 14 + k * 12, 28, 29, 31, 2); }
    /* oak and bush */
    sp_begin(SP_OAK, 56, 64, 9.0f); sp_rect(26, 38, 30, 63, lit(10, 7, 4)); sp_disc(28, 26, 20, 6, 15, 5, 3); sp_disc(16, 32, 12, 6, 14, 5, 3); sp_disc(40, 32, 12, 6, 14, 5, 3); sp_disc(28, 14, 13, 8, 17, 6, 3);
    sp_begin(SP_BUSH, 40, 24, 1.4f); sp_disc(12, 14, 9, 6, 14, 5, 3); sp_disc(26, 13, 10, 7, 15, 5, 3); sp_disc(19, 9, 8, 8, 17, 6, 3);
    sp_begin(SP_ROCK, 48, 32, 3.0f); for (int y = 0; y < 32; y++) for (int x = 0; x < 48; x++) { float dx = (x - 24) / 22.0f, dy = (y - 18) / 14.0f; if (dx * dx + dy * dy < 1 + ((int)(hs2(x / 4, y / 4) & 3) - 1) * 0.08f && y > 3) { int f = 20 + (int)((x < 24 ? 5 : -3)) + (int)(hs2(x, y) & 3); sp_px(x, y, th == TH_DESERT || th == TH_SAHARA ? lit(f + 2, f - 5, f - 11) : lit(f - 4, f - 4, f - 3)); } }
    /* street lamp */
    sp_begin(SP_LAMP, 24, 64, 8.0f); sp_rect(10, 8, 13, 63, lit(12, 12, 14)); sp_rect(10, 5, 21, 8, lit(12, 12, 14)); sp_rect(16, 8, 21, 11, ENV.night ? art_rgb(31, 30, 20) : lit(24, 24, 22));
    if (ENV.night) { for (int y = 6; y < 22; y++) for (int x = 12; x < 24; x++) if ((x - 19) * (x - 19) + (y - 10) * (y - 10) < 30 && !ART_SPR[SP_LAMP].px[y * 24 + x]) sp_px(x, y, art_rgb(15, 14, 9)); }
    /* roadside billboard with a beer ad */
    sp_begin(SP_BILLBOARD, 64, 48, 6.0f); sp_rect(9, 38, 11, 47, lit(10, 10, 12)); sp_rect(52, 38, 54, 47, lit(10, 10, 12)); sp_rect(2, 2, 61, 37, lit(5, 5, 6)); sp_rect(4, 4, 59, 35, th == TH_COAST ? lit(30, 14, 4) : th == TH_DESERT ? lit(4, 22, 29) : th == TH_NEON ? art_rgb(31, 6, 22) : lit(30, 28, 6));
    sp_rect(8, 10, 28, 30, lit(31, 31, 31)); sp_rect(34, 10, 54, 14, lit(5, 5, 6)); sp_rect(34, 18, 50, 20, lit(5, 5, 6)); sp_rect(34, 25, 54, 28, lit(28, 3, 3)); sp_disc(18, 20, 6, 28, 4, 4, 1);
    /* grain silo, chalet, neon sign, shop */
    sp_begin(SP_SILO, 40, 64, 14.0f); sp_rect(8, 14, 31, 63, lit(24, 24, 25)); for (int x = 8; x < 32; x += 4) sp_rect(x, 14, x, 63, lit(18, 18, 20)); sp_disc(20, 14, 12, 21, 21, 23, 1); sp_rect(8, 14, 31, 18, lit(24, 24, 25)); sp_rect(14, 50, 25, 63, lit(8, 5, 4));
    sp_begin(SP_CHALET, 64, 48, 7.0f); sp_rect(6, 22, 57, 47, lit(22, 14, 7)); for (int y = 22; y < 48; y += 3) sp_rect(6, y, 57, y, lit(16, 9, 4)); sp_tri(2, 24, 32, 3, 61, 24, 12, 8, 7, 2); sp_tri(2, 24, 32, 3, 32, 10, 24, 25, 27, 2); sp_rect(26, 32, 34, 47, lit(8, 5, 3)); sp_rect(12, 28, 20, 36, lit(26, 24, 12)); sp_rect(42, 28, 50, 36, lit(26, 24, 12));
    sp_begin(SP_NEON, 40, 64, 9.0f); sp_rect(3, 4, 36, 56, lit(4, 4, 6)); for (int k = 0; k < 4; k++) { u16 c = k & 1 ? art_rgb(31, 6, 20) : art_rgb(4, 28, 31); sp_rect(7, 8 + k * 12, 32, 12 + k * 12, c); sp_rect(8, 9 + k * 12, 31, 11 + k * 12, art_mix(c, 0x7fff | 0x8000, 14)); } sp_rect(18, 56, 21, 63, lit(8, 8, 10));
    /* towers: three skyscrapers with stepped crowns, windows and antenna */
    for (int v = 0; v < 3; v++) {
        int id = SP_TOWER_A + v, w = v == 1 ? 40 : 48, h = 96; sp_begin(id, w, h, v == 0 ? 52.0f : v == 1 ? 70.0f : 44.0f);
        int cr = v == 0 ? 12 : v == 1 ? 8 : 15, cg = v == 0 ? 14 : v == 1 ? 9 : 12, cb = v == 0 ? 18 : v == 1 ? 14 : 10; if (th == TH_NEON) { cr = 6; cg = 6; cb = 11; }
        sp_rect(4, 14, w - 5, h - 1, lit(cr, cg, cb)); sp_rect(w - 12, 14, w - 5, h - 1, lit(cr * 2 / 3, cg * 2 / 3, cb * 2 / 3));
        sp_windows(7, 18, w - 14, h - 3, 3, 4, th == TH_NEON ? 2 : 1);
        if (v == 0) { sp_rect(10, 6, w - 11, 13, lit(cr + 2, cg + 2, cb + 2)); sp_rect(16, 0, w - 17, 5, lit(cr + 3, cg + 3, cb + 3)); }
        if (v == 1) { sp_rect(12, 8, w - 13, 13, lit(cr + 2, cg + 2, cb + 2)); sp_rect(w / 2 - 1, 0, w / 2, 8, lit(14, 14, 16)); sp_px(w / 2, 0, art_rgb(31, 4, 4)); }
        if (v == 2) { sp_tri(4, 14, w / 2, 0, w - 5, 14, cr + 3, cg + 3, cb + 3, 1); }
        if (ENV.night && th != TH_NEON) { sp_px(w / 2, 1, art_rgb(31, 4, 4)); }
        if (th == TH_NEON) for (int y = 14; y < h; y += 24) { sp_rect(4, y, w - 5, y, art_rgb(4, 28, 31)); sp_rect(4, y + 1, w - 5, y + 1, art_rgb(31, 6, 20)); }
    }
    sp_begin(SP_SHOP, 64, 40, 8.0f); sp_rect(2, 6, 61, 39, lit(17, 12, 9)); sp_windows(5, 10, 58, 22, 6, 6, 1); sp_rect(2, 24, 61, 39, lit(11, 8, 7)); sp_rect(6, 26, 56, 37, ENV.night ? art_rgb(26, 22, 10) : lit(9, 15, 20)); sp_rect(2, 6, 61, 8, lit(26, 4, 3)); for (int x = 2; x < 62; x += 8) sp_rect(x, 6, x + 3, 8, lit(28, 28, 28));
    sp_begin(SP_DUNE, 64, 24, 4.0f); for (int x = 0; x < 64; x++) { int hh = (int)(14 + 8 * sinf(x * 0.09f + 1) * (1 - fabsf(x - 32) / 40.0f)); for (int y = 24 - hh; y < 24; y++) { int f = 22 + (x < 30 ? 4 : -3) + (int)(hs2(x, y) & 1); sp_px(x, y, lit(f + 4, f - 3, f - 11)); } }
    sp_begin(SP_CORN, 40, 40, 2.2f); for (int i = 0; i < 18; i++) { int x = 3 + (hs2(i, 1) % 34), y0 = 14 + (hs2(i, 2) % 10); sp_line(x, 39, x + (hs2(i, 3) % 5) - 2, y0, 2, lit(8 + (i & 3), 17, 4)); sp_disc(x, y0, 2, 24, 22, 6, 1); }
    sp_begin(SP_PYRAMID, 64, 48, 28.0f); for (int y = 0; y < 48; y++) { int hw = y * 31 / 47; for (int x = 32 - hw; x <= 32 + hw; x++) { int f = x < 32 ? 25 : 17; int n = (int)(hs2(x, y) & 3); if ((y % 6) == 0) f -= 3; sp_px(x, y, lit(f + 4 + n, f - 3 + n, f - 12 + n)); } }
    sp_begin(SP_WINDMILL, 40, 64, 14.0f); sp_tri(16, 20, 24, 63, 8, 63, 24, 24, 26, 1); sp_rect(18, 18, 22, 22, lit(10, 10, 12)); sp_line(20, 20, 4, 4, 2, lit(26, 26, 28)); sp_line(20, 20, 36, 36, 2, lit(26, 26, 28)); sp_line(20, 20, 36, 4, 2, lit(26, 26, 28)); sp_line(20, 20, 4, 36, 2, lit(26, 26, 28));
}

/* ---------- skyline strips (far hills / skyline behind, near layer in front) ---------- */
static void strip_clear(u16 *s, int h) { memset(s, 0, SKYW * h * 2); }
static void strip_col(u16 *s, int h, int x, int top, u16 c) { x = ((x % SKYW) + SKYW) % SKYW; for (int y = top < 0 ? 0 : top; y < h; y++) s[y * SKYW + x] = c; }
static void strip_ridge(u16 *s, int h, float base, float amp, float freq, float seed, int r, int g, int b, int snow, int jag) {
    for (int x = 0; x < SKYW; x++) {
        float fx = (float)x / SKYW; float n = vnoise(fx * freq * 8 + seed, seed) * 0.6f + vnoise(fx * freq * 20 + seed, 3 + seed) * 0.3f + vnoise(fx * freq * 50, 9 + seed) * 0.1f;
        if (jag) n = 1.0f - fabsf(n * 2 - 1); int top = (int)(base - n * amp);
        /* wrap-around: blend the seam */ float edge = fx < 0.06f ? fx / 0.06f : fx > 0.94f ? (1 - fx) / 0.06f : 1; top = (int)(base - (base - top) * (0.35f + 0.65f * edge));
        for (int y = top < 0 ? 0 : top; y < h; y++) { int depth = y - top; int f = 26 - depth / 3 + (int)(hs2(x, y) & 1); u16 c = lit(r * f / 24, g * f / 24, b * f / 24); if (snow && depth < snow + (int)(n * 8)) c = lit(27 - depth / 2, 28 - depth / 2, 31 - depth / 3); s[y * SKYW + x] = c; }
    }
}
static void strip_tower(u16 *s, int h, int x, int w, int top, int r, int g, int b, int neon) {
    for (int xx = x; xx < x + w; xx++) for (int y = top; y < h; y++) { int wx = (xx - x) & 3, wy = (y - top) & 3; int win = wx > 0 && wx < 3 && wy > 0 && wy < 3; u16 c = lit(r, g, b); if (xx == x + w - 1) c = lit(r * 2 / 3, g * 2 / 3, b * 2 / 3);
        if (win) { unsigned hv = hs2((xx - x) >> 2, (y - top) >> 2); if (ENV.night) c = (hv & 3) ? art_rgb(28, 25, 11) : lit(3, 4, 8); else c = lit(8 + (hv & 7), 14 + (hv & 7), 22); if (neon && (hv & 1)) c = art_rgb(31, 7, 21); }
        strip_col(s, h, xx, y, c); s[((y < h ? y : h - 1)) * SKYW + ((xx % SKYW + SKYW) % SKYW)] = c; }
}
static void art_skyline(const CrStage *st) {
    int th = st->theme; strip_clear(ART_SKY_FAR, 64); strip_clear(ART_SKY_NEAR, 64); strip_clear(ART_CLOUD, 24);
    u16 hz = ENV.haze; (void)hz;
    switch (th) {
    case TH_COAST: strip_ridge(ART_SKY_FAR, 64, 52, 22, 0.8f, 3, 10, 15, 22, 0, 0); strip_ridge(ART_SKY_NEAR, 64, 60, 9, 1.3f, 8, 8, 12, 7, 0, 0); break;
    case TH_DESERT: strip_ridge(ART_SKY_FAR, 64, 54, 24, 0.7f, 5, 22, 12, 8, 0, 1);
        for (int k = 0; k < 7; k++) { int x = 520 + k * 22, hh = 14 + (hs2(k, 7) % 30); strip_tower(ART_SKY_NEAR, 64, x, 10 + (k & 1) * 4, 60 - hh, 16, 14, 20, 1); }
        strip_ridge(ART_SKY_NEAR, 64, 63, 4, 1.5f, 12, 18, 11, 7, 0, 0); break;
    case TH_MOUNTAIN: strip_ridge(ART_SKY_FAR, 64, 56, 48, 0.55f, 7, 12, 14, 20, 20, 1); strip_ridge(ART_SKY_NEAR, 64, 60, 16, 1.0f, 13, 4, 9, 7, 6, 0); break;
    case TH_PLAINS: strip_ridge(ART_SKY_FAR, 64, 60, 6, 1.0f, 2, 8, 12, 8, 0, 0); for (int k = 0; k < 14; k++) strip_col(ART_SKY_NEAR, 64, 40 + k * 70, 56, lit(10, 8, 6)); strip_ridge(ART_SKY_NEAR, 64, 62, 3, 2.0f, 11, 7, 13, 5, 0, 0); break;
    case TH_CITY: for (int x = 0; x < SKYW; x += 8) { int w2 = 8 + (hs2(x, 3) % 14), hh = 14 + (hs2(x, 4) % 40); if ((hs2(x, 9) & 7) == 0) hh += 20; strip_tower(ART_SKY_FAR, 64, x, w2, 63 - hh, 7, 8, 13, 0); x += w2 / 2; }
        for (int x = 0; x < SKYW; x += 10) { int w2 = 10 + (hs2(x, 5) % 16), hh = 8 + (hs2(x, 6) % 30); strip_tower(ART_SKY_NEAR, 64, x, w2, 63 - hh, 10, 11, 16, 0); x += w2 / 3; }
        for (int y = 2; y < 40; y++) { int hw = (40 - y) / 4; for (int xx = 512 - hw; xx <= 512 + hw; xx++) strip_col(ART_SKY_NEAR, 64, xx, 63 - 54 + y, lit(13, 13, 18)); } break;
    case TH_ALPS: strip_ridge(ART_SKY_FAR, 64, 58, 54, 0.5f, 21, 13, 15, 22, 26, 1); strip_ridge(ART_SKY_NEAR, 64, 61, 14, 1.1f, 31, 6, 14, 6, 0, 0); break;
    case TH_NEON: for (int x = 0; x < SKYW; x += 8) { int w2 = 8 + (hs2(x, 13) % 12), hh = 18 + (hs2(x, 14) % 40); strip_tower(ART_SKY_FAR, 64, x, w2, 63 - hh, 6, 6, 11, (hs2(x, 15) & 3) == 0); x += w2 / 2; }
        for (int x = 0; x < SKYW; x += 11) { int w2 = 10 + (hs2(x, 16) % 14), hh = 10 + (hs2(x, 17) % 34); strip_tower(ART_SKY_NEAR, 64, x, w2, 63 - hh, 8, 7, 13, 1); x += w2 / 3; }
        for (int y = 0; y < 52; y++) { int hw = (52 - y) / 5 + 1; for (int xx = 300 - hw; xx <= 300 + hw; xx++) strip_col(ART_SKY_NEAR, 64, xx, 63 - 54 + y, ((y / 6) & 1) ? art_rgb(31, 5, 3) : art_rgb(31, 29, 28)); } break;
    default: strip_ridge(ART_SKY_FAR, 64, 56, 12, 0.9f, 14, 27, 20, 11, 0, 0);
        for (int k = 0; k < 3; k++) { int cx = 560 + k * 46, hh = 36 - k * 6; for (int y = 0; y < hh; y++) { int hw = y * 18 / hh; for (int xx = cx - hw; xx <= cx + hw; xx++) strip_col(ART_SKY_NEAR, 64, xx, 63 - hh + y, xx < cx ? lit(27, 20, 10) : lit(19, 13, 7)); } }
        strip_ridge(ART_SKY_NEAR, 64, 63, 5, 1.6f, 17, 26, 18, 9, 0, 0); break;
    }
    /* far layer sits in the haze */
    int hazef = th == TH_NEON || th == TH_CITY ? 10 : 14; for (int i = 0; i < SKYW * 64; i++) if (ART_SKY_FAR[i]) ART_SKY_FAR[i] = art_mix(ART_SKY_FAR[i], ENV.haze, hazef + (63 - i / SKYW) / 6);
    for (int i = 0; i < SKYW * 64; i++) if (ART_SKY_NEAR[i]) ART_SKY_NEAR[i] = art_mix(ART_SKY_NEAR[i], ENV.haze, 6);
    /* clouds: soft blobs, lit from the sun side */
    if (st->weather != WX_FOG) for (int y = 0; y < 24; y++) for (int x = 0; x < SKYW; x++) {
        float n = vnoise(x * 0.012f, y * 0.06f + 11) * 0.7f + vnoise(x * 0.04f, y * 0.14f + 5) * 0.3f; float th2 = (st->weather == WX_STORM || st->weather == WX_RAIN) ? 0.42f : st->weather == WX_SNOW ? 0.45f : 0.6f; float edge = (x < 60 ? x / 60.0f : x > SKYW - 60 ? (SKYW - x) / 60.0f : 1.0f);
        if (n * (0.5f + 0.5f * edge) > th2 && y > 2 + (int)(n * 4)) { int body = (int)((n - th2) * 90); int f = 18 + (y < 10 ? 8 : 0) + (body > 6 ? -4 : 0); u16 c = ENV.night ? lit(14 + f / 4, 15 + f / 4, 22 + f / 4) : lit(f + 5, f + 5, f + 8); if (ENV.tod == TOD_SUNSET || ENV.tod == TOD_DAWN) c = art_mix(c, ENV.skyHor, 14); if (st->weather == WX_STORM) c = lit(7 + f / 5, 7 + f / 5, 9 + f / 5); ART_CLOUD[y * SKYW + x] = c; }
    }
}
/* first non-empty row of each skyline column, so the sky blit skips the empty top of every strip */
static u8 SKY_TOP[3][SKYW];
static void art_sky_tops(void) { for (int l = 0; l < 3; l++) { const u16 *s = l == 0 ? ART_CLOUD : l == 1 ? ART_SKY_FAR : ART_SKY_NEAR; int h = l == 0 ? 24 : 64; for (int x = 0; x < SKYW; x++) { int j = 0; while (j < h && !s[j * SKYW + x]) j++; SKY_TOP[l][x] = (u8)j; } } }
static void art_tex_avgs(void) { for (int t = 0; t < TX_COUNT; t++) { int r = 0, g = 0, b = 0; for (int i = 0; i < TEXN * TEXN; i += 5) { u16 c = ART_TEX[t].px[i]; r += c & 31; g += (c >> 5) & 31; b += (c >> 10) & 31; } int n = (TEXN * TEXN + 4) / 5; ART_TEX[t].avg_c = (u16)((r / n) | ((g / n) << 5) | ((b / n) << 10) | 0x8000); } }
#ifdef CR_RDP
static void rdp_art_hook(void);
#endif
static void art_build(const CrStage *st) { env_setup(st); art_textures(st); art_tex_avgs(); art_sprites(); art_skyline(st); art_sky_tops();
#ifdef CR_RDP
    rdp_art_hook();
#endif
}
#endif
