// NOTAREAL Game Studio - DS job-sim engine.
// 'ODD JOBS': ten days of shift work in a small town. Every morning a board offers four jobs -
// dishes at the diner, shelf stacking at the shop, the paper round, pizza delivery. Pick one, play
// its task with the buttons or the stylus, and get paid by how well you did. Energy drains per shift
// (an exhausted worker earns less), rent falls due every third day, and sleeping a day off refills
// energy at the cost of that day. After the last day the run scores and names an ending.
// Data: the optional "JOBS" section of the NRGDATA1 block (title, days, rent, pay rates, energy
// costs, colours, the four job names). Without it the engine plays with its defaults, so a bare ROM is
// still a finished game.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "nrg.h"
#include "../../../shared/nr_panel.h"

extern const unsigned char nr_gamedata[];

static const NrgHeader *H;
static const u8 *sec(const char *id, u32 *size)
{
    for (u32 i = 0; i < H->count; i++)
        if (!memcmp(H->sec[i].id, id, 4)) {
            if (size) *size = H->sec[i].size;
            return (const u8 *)H + H->sec[i].off;
        }
    if (size) *size = 0;
    return 0;
}

/* ---- screen ---- */
#define W 256
#define HGT 192
static u16 *fb;
static u16 buf[W * HGT];
static u32 kd, kh;
static int tx, ty, down;
static void input(void)
{
    touchPosition t;
    scanKeys(); kd = keysDown(); kh = keysHeld();
    touchRead(&t); tx = t.px; ty = t.py; down = (kh & KEY_TOUCH) != 0;
}
static void wait_frame(void) { swiWaitForVBlank(); dmaCopy(buf, fb, W * HGT * 2); nrp_mirror(buf); input(); }
static void px(int x, int y, u16 c) { if ((unsigned)x < W && (unsigned)y < HGT) buf[y * W + x] = c; }
static void rect(int x, int y, int w, int h, u16 c)
{
    int x0 = x < 0 ? 0 : x, x1 = x + w > W ? W : x + w, y0 = y < 0 ? 0 : y, y1 = y + h > HGT ? HGT : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) buf[j * W + i] = c;
}
static void disc(int cx, int cy, int r, u16 c)
{
    for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r) px(cx + x, cy + y, c);
}
/* 3x5 digits and the letters the HUD needs, so the engine carries no font asset */
static const char *GLY[37] = {
    "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001001001001", "111101111101111", "111101111001111",
    "010101111101101", "110101110101110", "011100100100011", "110101101101110", "111100110100111",
    "111100110100100", "011100101101011", "101101111101101", "111010010010111", "001001001101111",
    "101101110101101", "100100100100111", "101111111101101", "101111111111101", "010101101101010",
    "111101111100100", "010101101111011", "111101110101101", "011100010001110", "111010010010010",
    "101101101101111", "101101101010010", "101101111111101", "101101010101101", "101101010010010",
    "111001010100111", " " /* space */ };
static void text(int x, int y, const char *s, u16 c)
{
    for (; *s; s++, x += 4) {
        char ch = *s; int g;
        if (ch == ' ') continue;
        if (ch >= '0' && ch <= '9') g = ch - '0';
        else if (ch >= 'A' && ch <= 'Z') g = 10 + ch - 'A';
        else if (ch >= 'a' && ch <= 'z') g = 10 + ch - 'a';
        else if (ch == '-') { rect(x, y + 2, 3, 1, c); continue; }
        else if (ch == ':') { px(x + 1, y + 1, c); px(x + 1, y + 3, c); continue; }
        else if (ch == '/') { px(x + 2, y, c); px(x + 1, y + 2, c); px(x, y + 4, c); continue; }
        else if (ch == '.') { px(x + 1, y + 4, c); continue; }
        else if (ch == '!') { px(x + 1, y, c); px(x + 1, y + 1, c); px(x + 1, y + 2, c); px(x + 1, y + 4, c); continue; }
        else continue;
        const char *b = GLY[g];
        for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (b[j * 3 + i] == '1') px(x + i, y + j, c);
    }
}
static void ctext(int y, const char *s, u16 c) { text((W - (int)strlen(s) * 4) / 2, y, s, c); }

/* ---- palette, sound, helpers ---- */
static u16 colA, colB, colBg, colInk, colCard, colOk, colBad;
static int iab(int v) { return v < 0 ? -v : v; }
static int clamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static u32 rs = 1;
static int rnd(int n) { rs = rs * 1664525u + 1013904223u; return (int)((rs >> 9) % (u32)(n > 0 ? n : 1)); }
static void beep(int hz, int ms) { soundPlayPSG(DutyCycle_50, (u16)hz, 40, 64); (void)ms; }

/* ---- the game data (the "JOBS" section) ---- */
// 0 title[24] | 24 days | 25 start energy | 26 rent (u16) | 28 pay[4] | 32 energy cost[4]
// 36 colour A (u16) | 38 colour B (u16) | 40 four 8-byte job names
static char title[25];
static char jn[4][9];
static int days, rent, pay[4], ecos[4];
static int startEnergy;
static void load(void)
{
    static const char dn[4][9] = { "DISHES", "SHELVES", "PAPERS", "PIZZA" };
    static const int dp[4] = { 14, 22, 18, 28 }, de[4] = { 10, 22, 16, 26 };
    u32 sz = 0; const u8 *p = sec("JOBS", &sz);
    strcpy(title, "ODD JOBS"); days = 10; rent = 45; startEnergy = 100;
    for (int i = 0; i < 4; i++) { strcpy(jn[i], dn[i]); pay[i] = dp[i]; ecos[i] = de[i]; }
    colA = RGB15(26, 17, 8) | BIT(15); colB = RGB15(9, 17, 22) | BIT(15);
    colBg = RGB15(24, 22, 20) | BIT(15); colInk = RGB15(4, 4, 6) | BIT(15);
    colCard = RGB15(30, 28, 26) | BIT(15); colOk = RGB15(12, 26, 12) | BIT(15); colBad = RGB15(30, 8, 8) | BIT(15);
    if (p && sz >= 72) {
        memcpy(title, p, 24); title[24] = 0;
        if (p[24]) days = p[24];
        if (p[25]) startEnergy = p[25];
        if (p[26] | p[27] << 8) rent = p[26] | p[27] << 8;
        for (int i = 0; i < 4; i++) {
            if (p[28 + i]) pay[i] = p[28 + i];
            if (p[32 + i]) ecos[i] = p[32 + i];
            memcpy(jn[i], p + 40 + i * 8, 8); jn[i][8] = 0;
        }
        colA = (u16)(p[36] | p[37] << 8) | BIT(15);
        colB = (u16)(p[38] | p[39] << 8) | BIT(15);
    }
    days = clamp(days, 3, 30); startEnergy = clamp(startEnergy, 40, 100);
    rent = clamp(rent, 1, 400);
    for (int i = 0; i < 4; i++) { pay[i] = clamp(pay[i], 1, 200); ecos[i] = clamp(ecos[i], 1, 60); }
}

/* ---- run state ---- */
enum { PH_BOARD, PH_SHIFT, PH_RESULT, PH_END };
enum { J_DISH, J_SHELF, J_PAPER, J_PIZZA };
enum { E_BOARD_HEAD, E_STEADY, E_REGULAR, E_EVICTED, E_LABOURER };
static struct {
    int day, energy, money, sel, phase, kind, quality, paid, score, ending, msgT;
    const char *msg;
} g;
typedef struct {
    int round, rounds, t, st, hits, miss;
    int a, b, c, d;
    int px, py, vx, vy;
    int hx[10], hy[10], got[10];
} Shift;
static Shift s;

static int quality_pay(int kind, int q) { int v = pay[kind] * (55 + q * 45 / 100) / 100; return v < 1 ? 1 : v; }
static int run_score(void) { return g.score + g.money; }
static int ending(void)
{
    if (g.money >= rent * 5 && run_score() >= 400) return E_BOARD_HEAD;
    if (g.money >= rent * 3) return E_STEADY;
    if (g.money >= rent) return E_REGULAR;
    return E_LABOURER;
}
static void new_run(void)
{
    memset(&g, 0, sizeof g);
    memset(&s, 0, sizeof s);
    g.day = 1; g.energy = startEnergy; g.money = 10; g.phase = PH_BOARD; g.sel = 0;
}
static void finish_shift(void)
{
    int q = s.rounds ? (s.hits * 100) / s.rounds : 0;
    q -= s.miss * 6;
    if (g.energy < 20) q = q * 3 / 4;                 /* tired hands are sloppy */
    q = clamp(q, 0, 100);
    g.quality = q; g.paid = quality_pay(g.kind, q);
    g.money += g.paid; g.score += g.paid + q / 10;
    g.phase = PH_RESULT; g.msgT = 0;
    beep(1200, 120);
}
static void roll_day(void)
{
    g.day++;
    if (g.day > days) { g.phase = PH_END; g.ending = ending(); return; }
    if (g.day % 3 == 0) {
        if (g.money >= rent) { g.money -= rent; g.msg = "RENT PAID"; g.msgT = 110; }
        else { g.ending = E_EVICTED; g.phase = PH_END; return; }
    }
    if (g.phase != PH_END) g.phase = PH_BOARD;
}

/* ---- mini-tasks ---- */
static void box_reset(void) { s.a = 22 + rnd(W - 74); s.vy = 2 + s.hits / 3; s.t = 0; s.b = 0; }
static void start_shift(int kind)
{
    g.kind = kind; g.phase = PH_SHIFT;
    g.energy = clamp(g.energy - ecos[kind], 0, 100);
    memset(&s, 0, sizeof s);
    if (kind == J_DISH) { s.rounds = 8; s.st = 0; s.c = 3 + (100 - g.energy) / 25; }
    else if (kind == J_SHELF) { s.rounds = 14; s.px = W / 2 - 14; box_reset(); }
    else if (kind == J_PAPER) {
        s.rounds = 10;
        for (int i = 0; i < 10; i++) { s.hx[i] = 200 + i * 400; s.got[i] = 0; }
    } else {
        s.rounds = 6; s.px = 128; s.py = 104; s.t = 2200; s.b = 0;
        s.hx[0] = 40; s.hy[0] = 46; s.hx[1] = 196; s.hy[1] = 46; s.hx[2] = 118; s.hy[2] = 96;
        s.hx[3] = 40; s.hy[3] = 150; s.hx[4] = 196; s.hy[4] = 150; s.hx[5] = 232; s.hy[5] = 96;
        for (int i = 0; i < 6; i++) s.got[i] = 0;
    }
    beep(900, 80);
}
static void dishes_step(void)
{
    if (s.st == 2) { if (++s.t > 22) { s.round++; s.st = 0; s.t = 0; if (s.round >= s.rounds) finish_shift(); } return; }
    if (s.st == 0) {
        if (++s.t > 30) { s.st = 1; s.t = 0; s.a = 0; }
        return;
    }
    s.a += s.c;
    int zw = 26 + g.energy / 8;                        /* a steady hand has a wider window */
    int press = (kd & KEY_A) || (down && iab(tx - (s.a * W / 255)) < 10);
    if (press) {
        if (iab(s.a - 128) <= zw) {
            s.hits += iab(s.a - 128) <= zw / 3 ? 2 : 1;
            beep(iab(s.a - 128) <= zw / 3 ? 1600 : 1200, 60);
        } else { s.miss++; beep(300, 110); }
        s.st = 2; s.t = 0;
    } else if (s.a >= 255) { s.miss++; s.st = 2; s.t = 0; beep(300, 110); }
}
static void shelves_step(void)
{
    if (down) s.px = clamp(tx - 14, 0, W - 28);
    else {
        if (kh & KEY_LEFT) s.px -= 5;
        if (kh & KEY_RIGHT) s.px += 5;
        s.px = clamp(s.px, 0, W - 28);
    }
    s.t += s.vy;
    s.b = 26 + s.t / 2;
    if (s.b >= 140) {
        if (iab((s.a + 10) - (s.px + 14)) <= 18) { s.hits++; beep(1300, 50); }
        else { s.miss++; beep(300, 110); }
        s.round++;
        if (s.round >= s.rounds) { finish_shift(); return; }
        box_reset();
    }
}
static void papers_step(void)
{
    s.a += 4 + (100 - g.energy) / 80;
    if ((kd & KEY_A) || (kd & KEY_TOUCH)) {
        int hit = 0;
        for (int i = 0; i < s.rounds; i++)
            if (!s.got[i] && iab(s.hx[i] - s.a) < 26) { s.got[i] = 1; s.hits++; hit = 1; break; }
        beep(hit ? 1400 : 300, hit ? 50 : 90);
    }
    for (int i = 0; i < s.rounds; i++)
        if (!s.got[i] && s.a > s.hx[i] + 40) { s.got[i] = 2; s.miss++; beep(300, 90); }
    if (s.a > s.hx[s.rounds - 1] + 210) finish_shift();
}
static void pizza_step(void)
{
    if (down) { s.px += (tx - s.px) / 4; s.py += (ty - s.py) / 4; }
    else {
        int sp = 3;
        if (kh & KEY_LEFT) s.px -= sp;
        if (kh & KEY_RIGHT) s.px += sp;
        if (kh & KEY_UP) s.py -= sp;
        if (kh & KEY_DOWN) s.py += sp;
    }
    s.px = clamp(s.px, 10, W - 10); s.py = clamp(s.py, 34, 180);
    s.t--;
    if (s.b > 0) s.b--;
    if ((kd & KEY_A) && s.b == 0) {
        for (int i = 0; i < s.rounds; i++)
            if (!s.got[i] && iab(s.hx[i] - s.px) < 26 && iab(s.hy[i] - s.py) < 26) {
                s.got[i] = 1; s.hits++; s.b = 8; beep(1400, 60); break;
            }
    }
    /* traffic: three vans cruise the main street; a hit spills the pizza for a moment */
    for (int i = 0; i < 3; i++) {
        int vx = 96 + i * 32, vy = (int)((s.t / 3 + i * 61) % 150) + 32;
        rect(vx - 7, vy - 10, 14, 20, RGB15(28, 28, 30) | BIT(15));
        if (iab(s.px - vx) < 12 && iab(s.py - vy) < 14 && s.b == 0) { s.b = 45; beep(300, 120); }
    }
    if (s.hits >= s.rounds) { finish_shift(); return; }
    if (s.t <= 0) {
        for (int i = 0; i < s.rounds; i++) if (!s.got[i]) { s.got[i] = 2; s.miss++; }
        finish_shift();
    }
}
static void shift_step(void)
{
    if (g.kind == J_DISH) dishes_step();
    else if (g.kind == J_SHELF) shelves_step();
    else if (g.kind == J_PAPER) papers_step();
    else pizza_step();
}

/* ---- drawing ---- */
static void hud(void)
{
    char b[44];
    rect(0, 0, W, 26, colInk);
    snprintf(b, sizeof b, "DAY %d/%d", g.day, days);
    text(3, 3, b, 0xFFFF);
    snprintf(b, sizeof b, "$%d", g.money);
    text(66, 3, b, colOk);
    snprintf(b, sizeof b, "RENT %d", rent);
    text(112, 3, b, RGB15(26, 22, 10) | BIT(15));
    text(3, 12, "NRG", RGB15(20, 20, 20) | BIT(15));
    rect(23, 12, 60, 5, RGB15(40, 8, 8) | BIT(15));
    rect(23, 12, 60 * g.energy / 100, 5, g.energy < 25 ? colBad : RGB15(8, 28, 10) | BIT(15));
    snprintf(b, sizeof b, "%s", jn[g.kind]);
    text(W - 6 - (int)strlen(b) * 4, 3, b, colB);
    snprintf(b, sizeof b, "%d/%d", s.round, s.rounds);
    text(W - 6 - (int)strlen(b) * 4, 12, b, 0xFFFF);
    if (g.msg && g.msgT > 0) ctext(30, g.msg, RGB15(30, 26, 8) | BIT(15));
}
static void draw_board(void)
{
    char b[44];
    rect(0, 0, W, HGT, colBg);
    snprintf(b, sizeof b, "%s", title);
    ctext(10, b, colInk);
    snprintf(b, sizeof b, "DAY %d/%d   $%d   ENERGY %d", g.day, days, g.money, g.energy);
    ctext(20, b, RGB15(12, 10, 8) | BIT(15));
    for (int i = 0; i < 4; i++) {
        int x = 8 + (i % 2) * 124, y = 34 + (i / 2) * 58;
        rect(x, y, 116, 52, i == g.sel ? colA : colCard);
        if (i == g.sel) { rect(x, y, 116, 2, colInk); rect(x, y + 50, 116, 2, colInk); }
        text(x + 5, y + 6, jn[i], colInk);
        snprintf(b, sizeof b, "PAY %d", pay[i]);
        text(x + 5, y + 18, b, RGB15(8, 20, 10) | BIT(15));
        snprintf(b, sizeof b, "ENERGY -%d", ecos[i]);
        text(x + 5, y + 28, b, RGB15(24, 10, 8) | BIT(15));
        snprintf(b, sizeof b, "$%d - $%d", quality_pay(i, 0), quality_pay(i, 100));
        text(x + 5, y + 38, b, RGB15(14, 12, 10) | BIT(15));
    }
    ctext(HGT - 22, "A: WORK   START: REST", colInk);
    if (g.msgT > 0 && g.msg) ctext(HGT - 12, g.msg, colBad);
    else {
        int due = 3 - (g.day % 3 == 0 ? 0 : g.day % 3);
        snprintf(b, sizeof b, "NEXT RENT IN %d DAYS", due);
        ctext(HGT - 12, b, RGB15(12, 10, 8) | BIT(15));
    }
}
static void draw_dishes(void)
{
    char b[24];
    rect(0, 28, W, HGT - 28, RGB15(20, 20, 24) | BIT(15));
    rect(24, 60, W - 48, 74, RGB15(16, 16, 20) | BIT(15));
    int zw = 26 + g.energy / 8;
    disc(W / 2, 96, 40, RGB15(28, 28, 34) | BIT(15));
    disc(W / 2, 96, 32, RGB15(18, 18, 24) | BIT(15));
    for (int i = 0; i < s.round; i++) disc(30 + i * 12, 150, 5, RGB15(26, 24, 20) | BIT(15));
    snprintf(b, sizeof b, "PLATE %d", s.round + 1);
    ctext(40, b, 0xFFFF);
    if (s.st == 0) { ctext(150, "SCRUB ON A", RGB15(30, 26, 10) | BIT(15)); return; }
    rect(8, 170, W - 16, 12, RGB15(30, 30, 34) | BIT(15));
    rect(W / 2 - zw, 170, zw * 2, 12, RGB15(10, 30, 12) | BIT(15));
    rect(8 + (s.a * (W - 16)) / 255, 166, 3, 20, colBad);
}
static void draw_shelves(void)
{
    char b[24];
    rect(0, 28, W, HGT - 28, RGB15(22, 18, 14) | BIT(15));
    for (int i = 1; i < 4; i++) rect(0, 28 + i * 40, W, 2, RGB15(14, 12, 10) | BIT(15));
    rect(s.a, s.b, 20, 16, RGB15(30, 22, 10) | BIT(15));
    rect(s.a + 2, s.b + 2, 16, 3, RGB15(20, 14, 6) | BIT(15));
    rect(s.px, 150, 28, 12, colA);
    rect(s.px + 2, 154, 4, 4, colInk); rect(s.px + 22, 154, 4, 4, colInk);
    for (int i = 0; i < s.hits && i < 7; i++) rect(s.px + 5, 138 - i * 8, 18, 8, RGB15(26, 20, 10) | BIT(15));
    snprintf(b, sizeof b, "BOX %d", s.round + 1);
    text(4, 32, b, 0xFFFF);
    ctext(38, "CATCH EACH BOX", RGB15(30, 26, 10) | BIT(15));
}
static void draw_papers(void)
{
    char b[24];
    rect(0, 28, W, HGT - 28, RGB15(16, 22, 16) | BIT(15));      /* hedge row */
    rect(0, 96, W, 40, RGB15(26, 26, 26) | BIT(15));            /* the road */
    rect(0, 112, W, 2, RGB15(30, 30, 26) | BIT(15));
    for (int i = 0; i < s.rounds; i++) {
        int x = 128 + (s.hx[i] - s.a);
        if (x < -40 || x > W + 40) continue;
        rect(x - 22, 44, 44, 50, s.got[i] ? RGB15(14, 14, 16) | BIT(15) : RGB15(24, 18, 14) | BIT(15));
        rect(x - 8, 68, 16, 26, s.got[i] ? RGB15(6, 6, 8) | BIT(15) : colA);
        if (!s.got[i]) rect(x - 8, 68, 16, 2, colInk);
        snprintf(b, sizeof b, "%d", i + 1);
        text(x - 2, 40, b, 0xFFFF);
    }
    rect(W / 2 - 8, 118, 18, 10, colB);                          /* the bike */
    rect(W / 2 - 8, 118, 4, 10, colInk);
    disc(W / 2, 132, 4, colInk); disc(W / 2 + 10, 132, 4, colInk);
    snprintf(b, sizeof b, "PAPER %d", s.hits);
    text(4, 32, b, 0xFFFF);
    rect(8, 172, W - 16, 6, RGB15(8, 10, 8) | BIT(15));
    rect(8, 172, (W - 16) * clamp(s.hits + s.miss, 0, s.rounds) / s.rounds, 6, colB);
}
static void draw_pizza(void)
{
    char b[24];
    rect(0, 28, W, HGT - 28, RGB15(18, 18, 22) | BIT(15));
    rect(0, 100, W, 30, RGB15(26, 26, 30) | BIT(15));
    rect(100, 28, 22, HGT - 28, RGB15(26, 26, 30) | BIT(15));
    for (int i = 0; i < s.rounds; i++) {
        if (s.got[i]) continue;
        rect(s.hx[i] - 12, s.hy[i] - 12, 24, 24, colA);
        rect(s.hx[i] - 4, s.hy[i] - 4, 8, 8, colInk);
        snprintf(b, sizeof b, "%d", i + 1);
        text(s.hx[i] - 2, s.hy[i] - 20, b, 0xFFFF);
    }
    rect(s.px - 8, s.py - 6, 16, 12, colB);
    rect(s.px + 6, s.py - 3, 5, 6, RGB15(30, 26, 10) | BIT(15));
    if (s.b > 0) ctext(70, "SPILLED", colBad);
    rect(8, 172, W - 16, 6, RGB15(8, 10, 8) | BIT(15));
    rect(8, 172, (W - 16) * clamp(s.t, 0, 2200) / 2200, 6, colBad);
}
static void draw_shift(void)
{
    if (g.kind == J_DISH) draw_dishes();
    else if (g.kind == J_SHELF) draw_shelves();
    else if (g.kind == J_PAPER) draw_papers();
    else draw_pizza();
    hud();
}
static void draw_result(void)
{
    char b[44];
    rect(0, 0, W, HGT, colBg);
    ctext(22, "SHIFT OVER", colInk);
    rect(38, 44, W - 76, 12, RGB15(30, 30, 30) | BIT(15));
    rect(38, 44, (W - 76) * g.quality / 100, 12, g.quality > 55 ? colOk : colBad);
    snprintf(b, sizeof b, "QUALITY %d", g.quality);
    ctext(62, b, RGB15(12, 10, 8) | BIT(15));
    snprintf(b, sizeof b, "PAID $%d", g.paid);
    ctext(80, b, colInk);
    if (g.quality >= 90) ctext(96, "SPOTLESS - THE BOSS NOTICED", RGB15(10, 24, 10) | BIT(15));
    else if (g.quality < 40) ctext(96, "THE BOSS SAW THAT", colBad);
    snprintf(b, sizeof b, "SAVINGS $%d", g.money);
    ctext(112, b, RGB15(12, 10, 8) | BIT(15));
    ctext(138, "A: NEXT DAY", colInk);
    if (g.energy < 25) ctext(150, "YOU ARE RUNNING ON EMPTY", colBad);
}
static void draw_end(void)
{
    static const char *EN[5] = { "HEAD OF THE BOARD", "STEADY HANDS", "ODD JOB REGULAR", "EVICTED", "DAY LABOURER" };
    char b[48];
    rect(0, 0, W, HGT, colBg);
    disc(W / 2, 44, 24, g.ending == E_EVICTED ? colBad : colA);
    snprintf(b, sizeof b, "%s", EN[clamp(g.ending, 0, 4)]);
    ctext(78, b, colInk);
    if (g.ending == E_EVICTED) ctext(92, "THE RENT WENT UNPAID", RGB15(20, 8, 8) | BIT(15));
    else ctext(92, "TEN DAYS ON THE BOARD", RGB15(12, 10, 8) | BIT(15));
    snprintf(b, sizeof b, "MONEY $%d", g.money);
    ctext(110, b, RGB15(10, 22, 10) | BIT(15));
    snprintf(b, sizeof b, "SCORE %d", run_score());
    ctext(122, b, colInk);
    ctext(146, "START: PLAY AGAIN", RGB15(12, 10, 8) | BIT(15));
}

static void step(void)
{
    if (g.msgT > 0) g.msgT--;
    if (g.phase == PH_BOARD) {
        if (kd & KEY_LEFT) g.sel = (g.sel + 3) % 4;
        if (kd & KEY_RIGHT) g.sel = (g.sel + 1) % 4;
        if (kd & (KEY_UP | KEY_DOWN)) g.sel = (g.sel + 2) % 4;
        if (kd & KEY_A) start_shift(g.sel);
        else if (kd & KEY_START) { g.energy = 100; g.score = g.score > 0 ? g.score - 5 : 0; roll_day(); beep(500, 120); }
    } else if (g.phase == PH_SHIFT) shift_step();
    else if (g.phase == PH_RESULT) { if (kd & KEY_A) roll_day(); }
    else if (g.phase == PH_END) { if (kd & KEY_START) new_run(); }
}
static void draw(void)
{
    if (g.phase == PH_BOARD) draw_board();
    else if (g.phase == PH_SHIFT) draw_shift();
    else if (g.phase == PH_RESULT) draw_result();
    else draw_end();
}

int main(void)
{
    defaultExceptionHandler();
    H = (const NrgHeader *)nr_gamedata;
    videoSetMode(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    fb = (u16 *)bgGetGfxPtr(bg);
    nrp_init();
    soundEnable();
    load(); new_run(); rs += (u32)(REG_VCOUNT & 15);
    for (;;) {
        wait_frame();
        step();
        draw();
    }
}
