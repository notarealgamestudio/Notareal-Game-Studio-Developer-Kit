// Somari Maker - level model + all procedural art (tiles, enemies, bosses, the two hero stand-ins).
// Everything is drawn with rect/disc at any size, so the 16px game view and the 12px editor view share one routine.
#pragma once

#define LW 160
#define LH 12
#define NSLOT 8

enum { T_AIR, T_GROUND, T_BRICK, T_HARD, T_QCOIN, T_QGROW, T_QSHOOT, T_QSTAR, T_SPIKE, T_SPRING, T_COIN, T_GOAL, T_START, T_ONEWAY, T_USED, T_NT };
enum { O_NONE, O_WALK, O_SHELL, O_FLY, O_SPIKER, O_BHOP, O_BTHR, O_BCHG, O_BFLM, O_NO };
enum { TH_MEADOW, TH_CAVERN, TH_SKY, TH_FORT, TH_N };

typedef struct { u8 used, theme, cleared, pad; char name[12]; u8 t[LH][LW], o[LH][LW]; } Slot;

typedef struct { u16 sky1, sky2, gnd, gtop, brk, brkl, hard, hardhi, far1, far2; const char *name; } Theme;
static const Theme TH[TH_N] = {
    { CRGB(10, 22, 31), CRGB(22, 29, 31), CRGB(18, 11, 4), CRGB(8, 24, 6), CRGB(25, 12, 6), CRGB(12, 5, 2), CRGB(16, 16, 20), CRGB(26, 26, 30), CRGB(10, 22, 12), CRGB(7, 17, 9), "MEADOW" },
    { CRGB(2, 2, 7), CRGB(5, 3, 11), CRGB(8, 8, 14), CRGB(16, 22, 28), CRGB(14, 8, 18), CRGB(6, 3, 9), CRGB(10, 10, 16), CRGB(18, 18, 26), CRGB(6, 5, 12), CRGB(4, 3, 9), "CAVERN" },
    { CRGB(4, 14, 30), CRGB(20, 27, 31), CRGB(28, 28, 31), CRGB(31, 31, 31), CRGB(30, 22, 12), CRGB(22, 14, 6), CRGB(22, 26, 31), CRGB(31, 31, 31), CRGB(26, 29, 31), CRGB(22, 26, 31), "SKY" },
    { CRGB(8, 1, 1), CRGB(20, 5, 2), CRGB(9, 6, 6), CRGB(16, 10, 8), CRGB(18, 6, 4), CRGB(8, 2, 2), CRGB(11, 11, 12), CRGB(20, 20, 22), CRGB(12, 3, 2), CRGB(8, 2, 2), "FORTRESS" },
};
static int reveal;   // 1 in the editor: START marker and the secret contents of ? blocks are visible

// ---- palette items: what the bottom screen offers
enum { K_TILE, K_OBJ, K_ERASE, K_HAND };
typedef struct { u8 kind, id; const char *name; } Item;
#define NITEM 23
static const Item ITEMS[NITEM] = {
    { K_TILE, T_GROUND, "GROUND" }, { K_TILE, T_BRICK, "BRICK" }, { K_TILE, T_HARD, "HARD BLOCK" }, { K_TILE, T_ONEWAY, "ONE-WAY LEDGE" },
    { K_TILE, T_QCOIN, "? BLOCK: COIN" }, { K_TILE, T_QGROW, "? BLOCK: GROW" }, { K_TILE, T_QSHOOT, "? BLOCK: BOLT" }, { K_TILE, T_QSTAR, "? BLOCK: STAR" },
    { K_TILE, T_SPIKE, "SPIKES" }, { K_TILE, T_SPRING, "SPRING" }, { K_TILE, T_COIN, "COIN" }, { K_TILE, T_START, "START" },
    { K_TILE, T_GOAL, "GOAL FLAG" }, { K_OBJ, O_WALK, "WALKER" }, { K_OBJ, O_SHELL, "SHELLBACK" }, { K_OBJ, O_FLY, "SWOOPER" },
    { K_OBJ, O_SPIKER, "SPIKER" }, { K_OBJ, O_BHOP, "BOSS: HOPPER" }, { K_OBJ, O_BTHR, "BOSS: THROWER" }, { K_OBJ, O_BCHG, "BOSS: CHARGER" },
    { K_OBJ, O_BFLM, "BOSS: FLAMER" }, { K_ERASE, 0, "ERASER" }, { K_HAND, 0, "HAND: MOVE" },
};

static inline int solid_t(int t) { return t == T_GROUND || t == T_BRICK || t == T_HARD || (t >= T_QCOIN && t <= T_QSTAR) || t == T_USED || t == T_SPRING; }

static void draw_tile(int id, int x, int y, int s, int th, int anim)
{
    const Theme *T = &TH[th]; int h2 = s / 2, q = s / 4;
    switch (id)
    {
    case T_GROUND: rect(x, y, s, s, T->gnd); rect(x, y, s, q + 1, T->gtop); px(x + q, y + h2 + 1, T->brkl); px(x + s - q - 1, y + h2 + q, T->brkl); px(x + h2, y + s - 2, T->brkl); break;
    case T_BRICK: rect(x, y, s, s, T->brk); rect(x, y + h2, s, 1, T->brkl); rect(x, y, s, 1, T->brkl); rect(x + q, y, 1, h2, T->brkl); rect(x + s - q - 1, y + h2, 1, h2, T->brkl); break;
    case T_HARD: rect(x, y, s, s, T->hard); frame(x, y, s, s, T->hardhi); rect(x + 2, y + 2, 2, 2, T->hardhi); rect(x + s - 4, y + s - 4, 2, 2, T->brkl); break;
    case T_QCOIN: case T_QGROW: case T_QSHOOT: case T_QSTAR:
    {
        u16 b = CRGB(28, 20, 3), d = CRGB(18, 10, 1);
        if (reveal) { static const u16 tint[4] = { CRGB(28, 20, 3), CRGB(30, 10, 4), CRGB(6, 24, 30), CRGB(26, 8, 28) }; b = tint[id - T_QCOIN]; }
        rect(x, y, s, s, b); frame(x, y, s, s, d); rect(x + 1, y + 1, 2, 1, C_WHITE);
        glyph(x + (s - 8) / 2, y + (s - 8) / 2, (reveal && id != T_QCOIN) ? "?GBS"[id - T_QCOIN] : '?', d); break;
    }
    case T_USED: rect(x, y, s, s, CRGB(11, 7, 3)); frame(x, y, s, s, CRGB(6, 4, 1)); break;
    case T_SPIKE: { int p = s / 2 > 3 ? s / 2 : 4; for (int xx = 0; xx < s; xx++) { int t2 = xx % p, hh = (t2 < p / 2 ? t2 : p - 1 - t2) * 2 + 2; if (hh > s - 2) hh = s - 2; rect(x + xx, y + s - hh, 1, hh, CRGB(24, 24, 28)); } rect(x, y + s - 2, s, 2, CRGB(12, 12, 15)); break; }
    case T_SPRING: rect(x + 1, y + s - 3, s - 2, 3, CRGB(12, 12, 14)); rect(x + 3, y + q, s - 6, 1, CRGB(28, 4, 4)); rect(x + 3, y + q + 3, s - 6, 1, CRGB(28, 4, 4)); rect(x + 3, y + q + 6 > y + s - 4 ? y + s - 4 : y + q + 6, s - 6, 1, CRGB(28, 4, 4)); rect(x + 1, y + q - 2, s - 2, 2, CRGB(30, 8, 8)); break;
    case T_COIN: disc(x + h2, y + h2, s / 3, CRGB(31, 25, 4)); disc(x + h2, y + h2, s / 6, CRGB(24, 17, 1)); break;
    case T_GOAL: rect(x + h2 - 1, y, 2, s, CRGB(28, 28, 28)); rect(x + h2 + 1, y + 1, s / 3 + 2, q + 1, CRGB(30, 4, 4)); rect(x + h2 - 2, y, 4, 2, C_GOLD); break;
    case T_START: if (reveal) { frame(x, y, s, s, C_GRN); glyph(x + (s - 8) / 2, y + (s - 8) / 2, 'S', C_GRN); } break;
    case T_ONEWAY: rect(x, y, s, q, CRGB(22, 17, 8)); rect(x, y + q, s, 1, CRGB(10, 7, 2)); for (int i = 1; i < s; i += 4) px(x + i, y + 1, CRGB(30, 26, 14)); break;
    }
    (void)anim;
}

// kind: O_*; (x,y) = top-left of the s-sized box (for bosses the box is s*2 wide/tall in the game, passed as s here)
static void draw_obj(int ty, int x, int y, int s, int dir, int ph)
{
    int h2 = s / 2, q = s / 4, ex = dir >= 0 ? s * 5 / 8 : s * 1 / 8, f = (ph >> 3) & 1;
    switch (ty)
    {
    case O_WALK: disc(x + h2, y + s * 5 / 8, h2 - 1, CRGB(18, 10, 4)); rect(x + 1, y + s - 3, q + 1, 3 - f, CRGB(8, 4, 1)); rect(x + s - q - 2, y + s - 3 - f + 1, q + 1, 2 + f, CRGB(8, 4, 1)); rect(x + ex, y + q + 1, 3, 3, C_WHITE); px(x + ex + (dir >= 0), y + q + 2, 0x8000); break;
    case O_SHELL: disc(x + h2, y + s * 5 / 8, h2 - 1, CRGB(6, 22, 8)); disc(x + h2, y + s * 5 / 8, h2 - 4 > 0 ? h2 - 4 : 1, CRGB(10, 28, 12)); rect(dir >= 0 ? x + s - q - 1 : x, y + q, q + 1, q + 2, CRGB(28, 24, 10)); break;
    case O_FLY: disc(x + h2, y + h2 + 1, h2 - 2, CRGB(18, 6, 24)); rect(x + 1, y + (f ? 0 : q), q + 1, q, C_WHITE); rect(x + s - q - 2, y + (f ? 0 : q), q + 1, q, C_WHITE); rect(x + ex - 1, y + h2 - 1, 3, 3, C_WHITE); break;
    case O_SPIKER: disc(x + h2, y + s * 5 / 8, h2 - 1, CRGB(26, 4, 4)); for (int i = 0; i < 3; i++) { int sx = x + 2 + i * (s - 6) / 2; rect(sx, y + 1, 3, 3, C_WHITE); px(sx + 1, y, C_WHITE); } rect(x + ex, y + q + 2, 2, 2, C_GOLD); break;
    case O_BHOP: disc(x + h2, y + s * 11 / 16, h2 - 1, CRGB(6, 20, 8)); rect(x + 2, y + s * 11 / 16, s - 4, s / 4, CRGB(4, 14, 6)); disc(x + q + 1, y + q + 2, q, C_WHITE); disc(x + s - q - 2, y + q + 2, q, C_WHITE); px(x + q + 1, y + q + 2, 0x8000); px(x + s - q - 2, y + q + 2, 0x8000); rect(x + 2, y + s - 3, q + 2, 3, CRGB(3, 10, 4)); rect(x + s - q - 4, y + s - 3, q + 2, 3, CRGB(3, 10, 4)); break;
    case O_BTHR: rect(x + 2, y + q, s - 4, s - q - 2, CRGB(26, 14, 4)); disc(x + h2, y + q, q + 2, CRGB(28, 20, 10)); rect(dir >= 0 ? x + s - q : x, y - 1 + f * 2, q + 1, q + 1, CRGB(14, 14, 16)); rect(x + 3, y + s - 3, q + 1, 3, CRGB(10, 5, 1)); rect(x + s - q - 4, y + s - 3, q + 1, 3, CRGB(10, 5, 1)); rect(x + ex, y + q - 1, 3, 2, C_WHITE); break;
    case O_BCHG: rect(x + 1, y + q, s - 2, s - q - 2, CRGB(14, 14, 17)); rect(x + 1, y + q, s - 2, 3, CRGB(20, 20, 24)); rect(dir >= 0 ? x + s - 4 : x + 1, y + 1, 3, q, C_WHITE); rect(dir >= 0 ? x + 1 : x + s - 4, y + 1, 3, q, C_WHITE); rect(x + 2, y + s - 3, q + 1, 3, CRGB(8, 8, 10)); rect(x + s - q - 3, y + s - 3, q + 1, 3, CRGB(8, 8, 10)); rect(x + ex - 1, y + q + 3, 3, 3, CRGB(30, 5, 5)); break;
    case O_BFLM: rect(x + 2, y + q, s - 5, s - q - 2, CRGB(26, 6, 3)); disc(x + (dir >= 0 ? s * 3 / 4 : s / 4), y + q + 1, q + 1, CRGB(30, 10, 4)); rect(dir >= 0 ? x + s - 2 : x, y + q + 2, 3, 2, CRGB(31, 26, 6)); rect(x + 3, y + s - 3, q + 1, 3, CRGB(14, 3, 2)); rect(x + s - q - 4, y + s - 3, q + 1, 3, CRGB(14, 3, 2)); rect(dir >= 0 ? x : x + s - 3, y + s / 2, 3, 2, CRGB(31, 20, 4)); break;
    }
}

// ---- hero stand-ins: original 16x16 art, 4 frames (idle, run1, run2, jump). The user's own art replaces them from the 'MKHR' data section.
static u16 hs[2][4][256];
static const char *HTOP[11] = {
    "....oooooooo....", "...obbbbbbbbo...", "..obbbbbbbbbbo..", "..obaaaaaaaabo..", "..oaakaaaakaao..", "..oaaaaaaaaaao..",
    "...oaaaccaaao...", "...ooccccccoo...", "..obbbbbbbbbbo..", ".oabbbbbbbbbbao.", ".oabbbbbbbbbbao." };
// hero B: pointed ears replace rows 0-1 (set in hero_build)
static const char *HLEG[4][5] = {
    { "..obbbbbbbbbbo..", "...obb....bbo...", "...occ....cco...", "...ooo....ooo...", "................" },
    { "...obbbbbbbbo...", "..obb......bbo..", ".occ........cco.", ".ooo.........oo.", "................" },
    { "...obbbbbbbbo...", "....obbbbbbo....", "....occ..cco....", "....ooo..ooo....", "................" },
    { "...obbbbbbbbo...", "..obbo....obbo..", "..occo....occo..", "...oo......oo...", "................" } };
static const u16 HPAL[2][3] = { { CRGB(28, 22, 16), CRGB(6, 22, 12), CRGB(30, 14, 4) }, { CRGB(30, 30, 28), CRGB(4, 22, 24), CRGB(24, 6, 26) } };   // a (face), b (outfit), c (accent)
static void hero_build(void)
{
    for (int h = 0; h < 2; h++) for (int f = 0; f < 4; f++) for (int r = 0; r < 16; r++) for (int c = 0; c < 16; c++)
    {
        char ch = r < 11 ? HTOP[r][c] : HLEG[f][r - 11][c];
        if (r == 0 && h == 1) ch = "..oo........oo.."[c]; else if (r == 1 && h == 1) ch = ".obbo.oooo.obbo."[c];
        u16 col = 0;
        switch (ch) { case 'o': col = CRGB(3, 3, 6); break; case 'a': col = HPAL[h][0]; break; case 'b': col = HPAL[h][1]; break; case 'c': col = HPAL[h][2]; break; case 'k': col = CRGB(2, 2, 4); break; }
        hs[h][f][r * 16 + c] = col;
    }
}
static void draw_hero(int x, int y, int w, int h, int fr, int hero, int flip, int blink)
{
    const u16 *s = hs[hero][fr];
    for (int dy = 0; dy < h; dy++) { int sy = dy * 16 / h; for (int dx = 0; dx < w; dx++) { int sx = dx * 16 / w; if (flip) sx = 15 - sx; u16 c = s[sy * 16 + sx]; if (c) { if (blink) c = mix(c, C_GOLD, 1, 2); px(x + dx, y + dy, c); } } }
}
