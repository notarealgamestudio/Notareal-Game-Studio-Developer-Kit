// NOTAREAL Game Studio - DS 3D town life sim (kit/nr3d_life style game, built for the DS).
// TINY TOWN: five block buildings around one short street, drawn in perspective from behind your
// little walker. Walk to a door and go in: the bakery pays for a timing shift, the shop sells
// furniture, the cafe sells a rest, the plaza is a chat, and your own room is where you place what
// you bought. Seven days later the town scores itself: furniture placed, chats, shifts, money left.
// Data: the optional "L3DT" section of the NRGDATA1 block (title, days, walk speed, money, pay,
// rent, six furniture prices, four colours). Without it the engine plays with the defaults below,
// so a bare ROM is still a finished game.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "nrg.h"
#include "../../../shared/nr_panel.h"

extern const unsigned char nr_gamedata[];
void snd_input(void);
int snd_play_psg(int duty, int hz, int vol, int pan);   /* snd.c: sound over the ARM7 mailbox, not libnds FIFO */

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
static touchPosition tp;
static void input(void) { snd_input(); scanKeys(); kd = keysDown(); kh = keysHeld(); touchRead(&tp); }
static void wait_frame(void) { swiWaitForVBlank(); dmaCopy(buf, fb, W * HGT * 2); nrp_mirror(buf); input(); }
static void pset(int x, int y, u16 c) { if ((unsigned)x < W && (unsigned)y < HGT) buf[y * W + x] = c; }
static void rect(int x, int y, int w, int h, u16 c)
{
    int x0 = x < 0 ? 0 : x, x1 = x + w > W ? W : x + w, y0 = y < 0 ? 0 : y, y1 = y + h > HGT ? HGT : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) buf[j * W + i] = c;
}
static void disc(int cx, int cy, int r, u16 c)
{
    for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r) pset(cx + x, cy + y, c);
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
        else if (ch == ':') { pset(x + 1, y + 1, c); pset(x + 1, y + 3, c); continue; }
        else if (ch == '/') { pset(x + 2, y + 1, c); pset(x + 1, y + 3, c); continue; }
        else if (ch == '$') { rect(x, y + 1, 3, 1, c); rect(x + 1, y + 2, 1, 2, c); continue; }
        else continue;
        const char *b = GLY[g];
        for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (b[j * 3 + i] == '1') pset(x + i, y + j, c);
    }
}
static void ctext(int y, const char *s, u16 c) { text((W - (int)strlen(s) * 4) / 2, y, s, c); }

/* ---- sound ---- */
static void beep(int hz, int vol) { snd_play_psg(DutyCycle_50, hz, vol, 64); }
static void thud(void) { beep(160, 9); }

/* ---- world ---- */
#define HOR 78
#define FOCAL 118
#define EYE 64
#define BACK 130
#define STREET 110
#define ZEND 1400
#define NI 6
enum { K_BAKERY, K_SHOP, K_CAFE, K_PLAZA, K_HOME };
enum { M_WALK, M_SHOP, M_JOB, M_CAFE, M_PLAZA, M_ROOM, M_SLEEP, M_END };
enum { I_BED, I_TABLE, I_PLANT, I_RUG, I_LAMP, I_CHAIR };

static const char *INAME[NI] = { "BED", "TABLE", "PLANT", "RUG", "LAMP", "CHAIR" };
static const char *BNAME[5] = { "BAKERY", "SHOP", "CAFE", "PLAZA", "HOME" };
static const u16 FCOL[NI] = {
    RGB15(22, 10, 12) | BIT(15), RGB15(16, 12, 8) | BIT(15), RGB15(8, 22, 10) | BIT(15),
    RGB15(20, 8, 20) | BIT(15), RGB15(28, 24, 8) | BIT(15), RGB15(14, 18, 26) | BIT(15) };

typedef struct { int x, z, w, d, h; u16 c; int kind; } Bld;
static Bld bld[5];
static int px_, pz, energy, money, day, days, rent, pay, mode, near, jobs, talks, sel, cursor, rsel, step;
static int speed, startMoney;
static int price[NI];
static int own[NI], placed[NI];
static signed char room[40];
static u16 skyc, skyc2, roadc, roadc2, walkc, wallc, accc, doorc, glassc, shirtc, skinc;
static char town[25];
static int jobmark, jobdir, jobzone, jobround, jobhits, plazaLine, camx, camz;

static int clamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static u16 shade(u16 c, int p)
{
    int r = ((c >> 10) & 31) * p / 100, g = ((c >> 5) & 31) * p / 100, b = (c & 31) * p / 100;
    return RGB15(r, g, b) | BIT(15);
}

static void load(void)
{
    u32 sz = 0; const u8 *p = sec("L3DT", &sz);
    memset(town, 0, sizeof town);
    strcpy(town, "TINY TOWN");
    static const int DEFP[NI] = { 30, 18, 12, 10, 14, 16 };
    days = 7; speed = 384; money = 40; pay = 12; rent = 8;
    for (int i = 0; i < NI; i++) price[i] = DEFP[i];
    skyc = RGB15(12, 19, 27) | BIT(15); skyc2 = RGB15(21, 27, 31) | BIT(15);
    roadc = RGB15(11, 11, 13) | BIT(15); roadc2 = RGB15(14, 14, 17) | BIT(15);
    walkc = RGB15(20, 19, 17) | BIT(15); wallc = RGB15(26, 20, 14) | BIT(15);
    accc = RGB15(31, 22, 8) | BIT(15); doorc = RGB15(14, 9, 6) | BIT(15);
    glassc = RGB15(20, 26, 31) | BIT(15); shirtc = RGB15(31, 16, 10) | BIT(15);
    skinc = RGB15(31, 24, 18) | BIT(15);
    if (p && sz >= 44) {
        memcpy(town, p, 24);
        if (p[24] >= 1) days = p[24] > 30 ? 30 : p[24];
        if (p[25]) speed = p[25] * 256 / 10;
        money = p[26]; if (p[27]) pay = p[27]; rent = p[28];
        for (int i = 0; i < NI; i++) if (p[30 + i]) price[i] = p[30 + i];
        skyc = (p[36] | p[37] << 8) | BIT(15); roadc = (p[38] | p[39] << 8) | BIT(15);
        wallc = (p[40] | p[41] << 8) | BIT(15); accc = (p[42] | p[43] << 8) | BIT(15);
    }
    town[24] = 0;
    startMoney = money;
    doorc = shade(wallc, 42);
    roadc2 = shade(roadc, 130);
    walkc = shade(wallc, 78);
    skyc2 = shade(skyc, 165);
}
static void town_init(void)
{
    bld[0] = (Bld){ -300, 330, 380, 260, 300, RGB15(31, 26, 16) | BIT(15), K_BAKERY };
    bld[1] = (Bld){  300, 330, 380, 260, 340, RGB15(10, 17, 29) | BIT(15), K_SHOP };
    bld[2] = (Bld){ -300, 780, 380, 260, 280, RGB15(11, 23, 14) | BIT(15), K_CAFE };
    bld[3] = (Bld){  300, 780, 380, 260, 190, RGB15(27, 23, 10) | BIT(15), K_PLAZA };
    bld[4] = (Bld){    0, 1260, 460, 320, 340, shade(wallc, 110), K_HOME };
}
static void reset(void)
{
    px_ = 0; pz = 60; energy = 1000; money = startMoney; day = 1; mode = M_WALK;
    jobs = talks = step = 0; sel = cursor = rsel = near = -1; plazaLine = 0;
    jobround = jobhits = 0; jobmark = 0; jobdir = 1; jobzone = 80;
    memset(own, 0, sizeof own); memset(placed, 0, sizeof placed);
    memset(room, -1, sizeof room);
    for (int i = 0; i < NI; i++) room[i] = -1;
}

/* ---- projection ---- */
static void project(int wx, int wz, int *sx, int *sc)
{
    int d = wz - camz;
    if (d < 12) d = 12;
    *sc = FOCAL * 256 / d;
    *sx = W / 2 + ((wx - camx) * *sc >> 8);
}
static int sy_of(int wy, int sc) { return HOR + ((EYE - wy) * sc >> 8); }

/* ---- sky, ground, boxes ---- */
static void draw_sky(void)
{
    for (int y = 0; y < HOR; y++) rect(0, y, W, 1, y < HOR / 2 ? skyc : skyc2);
    for (int i = 0; i <= 14; i++) {
        int x = i * (W / 14), hh = 9 + (i * 7) % 14;
        rect(x, HOR - hh, W / 14 + 1, hh, shade(skyc2, 118));
    }
    rect(0, HOR - 1, W, 1, shade(skyc2, 150));
}
static void draw_ground(void)
{
    for (int y = HOR + 1; y < HGT; y++) {
        int dy = y - HOR, depth = EYE * FOCAL / dy;
        int wz = camz + depth;
        int sc = FOCAL * 256 / (depth < 12 ? 12 : depth);
        int l = W / 2 + ((-STREET - camx) * sc >> 8), r = W / 2 + ((STREET - camx) * sc >> 8);
        if (l < 0) l = 0;
        if (r > W) r = W;
        u16 road = (((wz / 90) & 1) ? roadc : roadc2);
        rect(0, y, l, 1, walkc);
        if (r > l) rect(l, y, r - l, 1, road);
        if (r < W) rect(r, y, W - r, 1, walkc);
    }
}
/* a rectangle on a face at constant x (the wall that looks at the street), u/h in percent */
static void face_rect(int xs, int z0, int z1, int u0, int u1, int h0, int h1, u16 c)
{
    int za = z0 + (z1 - z0) * u0 / 100, zb = z0 + (z1 - z0) * u1 / 100;
    int a, sa, b, sb;
    project(xs, za, &a, &sa);
    project(xs, zb, &b, &sb);
    if (za > zb) { int t = a; a = b; b = t; t = sa; sa = sb; sb = t; }
    if (a == b) { int yb = sy_of(h0, sa), yt = sy_of(h1, sa); rect(a, yt, 1, yb - yt, c); return; }
    for (int x = a; x < b; x++) {
        int t = (x - a) * 100 / (b - a);
        int s = sa + ((sb - sa) * t / 100);
        int yb = sy_of(h0, s), yt = sy_of(h1, s);
        rect(x, yt, 1, yb - yt, c);
    }
}
static void draw_building(const Bld *b)
{
    int z0 = b->z - b->d / 2, z1 = b->z + b->d / 2;
    int x0 = b->x - b->w / 2, x1 = b->x + b->w / 2;
    if (z1 <= camz + 12) return;
    if (b->kind == K_HOME) {
        if (z0 <= camz + 12) return;
        int a, sa, bb, sb;
        project(x0, z0, &a, &sa);
        project(x1, z0, &bb, &sb);
        int yt = sy_of(b->h, sa), yb = sy_of(0, sa);
        rect(a, yt, bb - a, yb - yt, b->c);
        rect(a, yt, bb - a, 3, shade(b->c, 55));
        int dw = 26 * sa / 256, dh = 52 * sa / 256;
        if (dw < 2) dw = 2;
        if (dh < 3) dh = 3;
        rect((a + bb) / 2 - dw / 2, yb - dh, dw, dh, doorc);
        for (int i = 0; i < 4; i++) {
            int ww = 14 * sa / 256, hh = 12 * sa / 256;
            if (ww < 2 || hh < 2) continue;
            rect(a + (bb - a) * (i * 2 + 1) / 8 - ww / 2, yt + (yb - yt) / 4, ww, hh, glassc);
        }
        return;
    }
    int xs = b->x < 0 ? x1 : x0;
    if (z0 < camz + 12) z0 = camz + 12;
    face_rect(xs, z0, z1, 0, 100, 0, b->h, b->c);
    face_rect(xs, z0, z1, 0, 100, 0, 7, shade(b->c, 58));
    face_rect(xs, z0, z1, 0, 100, b->h - 7, b->h, shade(b->c, 88));
    face_rect(xs, z0, z1, 43, 57, 0, 46, doorc);
    for (int i = 0; i < 3; i++) {
        face_rect(xs, z0, z1, 12 + i * 28, 24 + i * 28, 66, 118, glassc);
        face_rect(xs, z0, z1, 12 + i * 28, 24 + i * 28, 150, 202, glassc);
    }
}
static void draw_buildings(void)
{
    int order[5] = { 0, 1, 2, 3, 4 };
    for (int i = 0; i < 5; i++) for (int j = i + 1; j < 5; j++)
        if (bld[order[j]].z > bld[order[i]].z) { int t = order[i]; order[i] = order[j]; order[j] = t; }
    for (int i = 0; i < 5; i++) draw_building(&bld[order[i]]);
}
static void draw_walker(void)
{
    int x0 = px_ - 15, x1 = px_ + 15;
    if (pz <= camz + 12) return;
    int a, sa, b, sb;
    project(x0, pz, &a, &sa);
    project(x1, pz, &b, &sb);
    int yb = sy_of(0, sa), yt = sy_of(44, sa);
    int bob = (kh & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) ? ((step / 6) & 1) : 0;
    disc((a + b) / 2, yb, (b - a) / 2 > 2 ? (b - a) / 2 : 2, shade(roadc, 70));
    rect(a + 2, yt + bob, b - a - 4, yb - yt - 8, shirtc);
    int hw = (b - a) / 3;
    if (hw < 2) hw = 2;
    rect((a + b) / 2 - hw / 2, yt - hw + bob, hw, hw, skinc);
    rect((a + b) / 2 - hw / 2, yt - hw + bob, hw, 2, shade(wallc, 60));
}
static void hud(void)
{
    char s[48];
    rect(0, 0, W, 14, RGB15(2, 2, 4) | BIT(15));
    snprintf(s, sizeof s, "%s", town);
    text(4, 4, s, accc);
    snprintf(s, sizeof s, "DAY %d/%d", day, days);
    text(52, 4, s, RGB15(26, 26, 22) | BIT(15));
    snprintf(s, sizeof s, "$%d", money);
    text(W - 4 - (int)strlen(s) * 4, 4, s, RGB15(26, 30, 12) | BIT(15));
    rect(4, 185, 100, 4, RGB15(20, 20, 20) | BIT(15));
    int w = energy * 100 / 1000;
    rect(4, 185, w, 4, energy > 300 ? RGB15(10, 30, 10) | BIT(15) : RGB15(31, 8, 8) | BIT(15));
    text(108, 184, "ENERGY", RGB15(20, 22, 26) | BIT(15));
    if (near >= 0) {
        snprintf(s, sizeof s, "A: %s", BNAME[bld[near].kind]);
        ctext(160, s, RGB15(31, 30, 18) | BIT(15));
    } else {
        ctext(160, "WALK TO A DOOR", RGB15(30, 30, 34) | BIT(15));
    }
    if (near == 4) ctext(170, "START: SLEEP", RGB15(24, 26, 14) | BIT(15));
    rect(232, 16, 22, 168, RGB15(2, 3, 5) | BIT(15));
    for (int i = 0; i < 5; i++) {
        int y = 20 + bld[i].z * 160 / ZEND, x = 243 + bld[i].x / 40;
        rect(x - 3, y - 3, 6, 6, bld[i].c);
    }
    int y = 20 + pz * 160 / ZEND;
    rect(242, y - 1, 3, 3, RGB15(31, 31, 31) | BIT(15));
}
/* ---- panels ---- */
static void panel(int x, int y, int w, int h)
{
    rect(x + 2, y + 3, w, h, RGB15(0, 0, 0) | BIT(15));
    rect(x, y, w, h, RGB15(7, 9, 15) | BIT(15));
    rect(x, y, w, 1, accc);
    rect(x, y + h - 1, w, 1, shade(wallc, 90));
}
static void draw_shop(void)
{
    char s[48];
    panel(26, 22, 204, 148);
    ctext(28, "FURNITURE SHOP", accc);
    for (int i = 0; i < NI; i++) {
        int y = 46 + i * 15;
        if (i == sel) rect(34, y - 3, 188, 13, shade(wallc, 62));
        rect(38, y, 9, 9, FCOL[i]);
        snprintf(s, sizeof s, "%s", INAME[i]);
        text(52, y + 2, s, 0xFFFF);
        snprintf(s, sizeof s, "$%d  OWN %d", price[i], own[i] - placed[i]);
        text(188 - (int)strlen(s) * 4, y + 2, s, money >= price[i] ? RGB15(26, 30, 12) | BIT(15) : RGB15(31, 10, 10) | BIT(15));
    }
    ctext(144, "A BUY   B LEAVE", RGB15(22, 24, 28) | BIT(15));
    snprintf(s, sizeof s, "MONEY $%d", money);
    ctext(156, s, RGB15(26, 30, 12) | BIT(15));
}
static void draw_job(void)
{
    char s[48];
    panel(20, 30, 216, 130);
    ctext(36, "BAKERY SHIFT", accc);
    snprintf(s, sizeof s, "ROUND %d/6   $%d A SERVE", jobround + 1, pay);
    ctext(50, s, 0xFFFF);
    rect(48, 92, 160, 14, RGB15(4, 5, 8) | BIT(15));
    rect(48 + jobzone - 15, 92, 30, 14, RGB15(20, 30, 12) | BIT(15));
    rect(48 + jobmark, 86, 3, 26, RGB15(31, 26, 8) | BIT(15));
    snprintf(s, sizeof s, "SERVED %d", jobhits);
    ctext(120, s, RGB15(26, 30, 12) | BIT(15));
    ctext(140, "A TAP IN THE GREEN", RGB15(22, 24, 28) | BIT(15));
}
static void draw_cafe(void)
{
    char s[48];
    panel(28, 40, 200, 110);
    ctext(54, "THE CAFE", accc);
    ctext(72, "A: REST $10  +ENERGY", 0xFFFF);
    ctext(88, "B: LEAVE", RGB15(22, 24, 28) | BIT(15));
    snprintf(s, sizeof s, "MONEY $%d", money);
    ctext(110, s, RGB15(26, 30, 12) | BIT(15));
}
static void draw_plaza(void)
{
    static const char *L[3] = { "A NEIGHBOUR WAVES.", "YOU SWAP TOWN NEWS.", "THEY OWE YOU A FAVOUR." };
    panel(24, 52, 208, 86);
    ctext(66, "THE PLAZA", accc);
    for (int i = 0; i <= plazaLine && i < 3; i++) ctext(84 + i * 14, L[i], 0xFFFF);
    ctext(126, "A: TALK ON", RGB15(22, 24, 28) | BIT(15));
}
static void draw_room(void)
{
    char s[48];
    panel(18, 16, 220, 160);
    ctext(22, "YOUR ROOM", accc);
    for (int r = 0; r < 5; r++) for (int c = 0; c < 8; c++) {
        int x = 36 + c * 23, y = 40 + r * 20, it = room[r * 8 + c];
        rect(x, y, 22, 19, it < 0 ? RGB15(5, 6, 9) | BIT(15) : FCOL[it]);
        if (it >= 0) {
            rect(x + 1, y + 1, 20, 2, shade(FCOL[it], 140));
            snprintf(s, sizeof s, "%c", INAME[it][0]);
            text(x + 7, y + 6, s, 0xFFFF);
        }
        if (c == cursor % 8 && r == cursor / 8) {
            rect(x - 1, y - 1, 24, 21, RGB15(31, 28, 8) | BIT(15));
        }
    }
    snprintf(s, sizeof s, "PLACING %s   OWN %d", INAME[rsel], own[rsel] - placed[rsel]);
    text(36, 148, s, 0xFFFF);
    ctext(162, "A PLACE  B TAKE", RGB15(22, 24, 28) | BIT(15));
    ctext(172, "L/R PICK  START SLEEP", RGB15(24, 26, 14) | BIT(15));
}
static void draw_sleep(void)
{
    char s[48];
    panel(30, 40, 196, 110);
    ctext(54, "NIGHT", accc);
    snprintf(s, sizeof s, "DAY %d IS DONE", day);
    ctext(72, s, 0xFFFF);
    snprintf(s, sizeof s, "RENT $%d", rent);
    ctext(88, s, RGB15(31, 12, 12) | BIT(15));
    snprintf(s, sizeof s, "MONEY $%d", money);
    ctext(102, s, RGB15(26, 30, 12) | BIT(15));
    ctext(126, "A SLEEP   B WALK ON", RGB15(22, 24, 28) | BIT(15));
}
static int town_score(void)
{
    int s = money * 2 + talks * 40 + jobs * 25 + energy / 20;
    for (int i = 0; i < NI; i++) s += placed[i] * price[i];
    return s;
}
static void draw_end(void)
{
    char s[48];
    rect(0, 0, W, HGT, RGB15(3, 4, 8) | BIT(15));
    ctext(30, town, accc);
    ctext(44, "THE WEEK IS OVER", 0xFFFF);
    snprintf(s, sizeof s, "FURNITURE $%d", town_score() - (money * 2 + talks * 40 + jobs * 25 + energy / 20));
    ctext(66, s, RGB15(26, 26, 22) | BIT(15));
    snprintf(s, sizeof s, "TALKS %d   SHIFTS %d", talks, jobs);
    ctext(80, s, RGB15(26, 26, 22) | BIT(15));
    snprintf(s, sizeof s, "MONEY $%d", money);
    ctext(94, s, RGB15(26, 30, 12) | BIT(15));
    snprintf(s, sizeof s, "TOWN SCORE %d", town_score());
    ctext(116, s, RGB15(31, 30, 10) | BIT(15));
    ctext(146, "START: PLAY AGAIN", 0xFFFF);
}

/* ---- rules ---- */
static void enter(int i)
{
    beep(880, 10);
    switch (bld[i].kind) {
    case K_BAKERY: mode = M_JOB; jobround = jobhits = 0; jobmark = 0; jobdir = 1; jobzone = 60 + (step % 90); break;
    case K_SHOP: mode = M_SHOP; sel = 0; break;
    case K_CAFE: mode = M_CAFE; break;
    case K_PLAZA: mode = M_PLAZA; plazaLine = 0; talks++; break;
    default: mode = M_ROOM; break;
    }
}
static void step_walk(void)
{
    int mv = 0, ax = 0;
    if (kh & KEY_UP) mv = 1;
    if (kh & KEY_DOWN) mv = -1;
    if (kh & KEY_LEFT) ax = -1;
    if (kh & KEY_RIGHT) ax = 1;
    if (kh & KEY_TOUCH) {
        if (tp.py < HOR) mv = 1; else if (tp.py > HOR + 40) mv = -1;
        if (tp.px < 92) ax = -1; else if (tp.px > 164) ax = 1;
    }
    if (mv || ax) {
        pz += mv * speed >> 8;
        px_ += ax * (speed >> 1) >> 8;
        energy -= 2;
        if (energy < 0) energy = 0;
    }
    px_ = clamp(px_, -STREET + 24, STREET - 24);
    pz = clamp(pz, 20, 1060);
    near = -1;
    for (int i = 0; i < 5; i++) {
        Bld *b = &bld[i];
        int fz = b->z - b->d / 2 - 50;
        if (pz > fz - 80 && pz < fz + 90 && px_ > b->x - b->w / 2 - 34 && px_ < b->x + b->w / 2 + 34) near = i;
    }
    if (energy <= 0) { energy = 0; mode = M_SLEEP; }
    if (near >= 0 && (kd & KEY_A)) enter(near);
    if (near == 4 && (kd & KEY_START)) mode = M_SLEEP;
}
static void step_shop(void)
{
    if (kd & KEY_UP) { sel = (sel + NI - 1) % NI; beep(700, 6); }
    if (kd & KEY_DOWN) { sel = (sel + 1) % NI; beep(700, 6); }
    if (kd & KEY_TOUCH && tp.py > 40 && tp.py < 136) { sel = clamp((tp.py - 46) / 15, 0, NI - 1); beep(700, 6); }
    if (kd & KEY_A) {
        if (money >= price[sel]) { money -= price[sel]; own[sel]++; beep(1100, 12); }
        else thud();
    }
    if (kd & KEY_B || (kd & KEY_TOUCH && tp.py > 150)) { mode = M_WALK; thud(); }
}
static void step_job(void)
{
    jobmark += jobdir * 5;
    if (jobmark > 160) { jobmark = 160; jobdir = -1; }
    if (jobmark < 0) { jobmark = 0; jobdir = 1; }
    if (kd & KEY_A) {
        if (jobmark > jobzone - 16 && jobmark < jobzone + 16) {
            jobhits++; money += pay; beep(1200, 12);
            jobzone = 30 + (jobzone * 7 + 23) % 100;
        } else { thud(); }
        jobround++;
        if (jobround >= 6) { mode = M_WALK; jobs++; beep(900, 10); }
    }
    if (kd & KEY_B) { mode = M_WALK; jobs += jobhits > 3; thud(); }
}
static void step_cafe(void)
{
    if (kd & KEY_A) {
        if (money >= 10) { money -= 10; energy = clamp(energy + 400, 0, 1000); beep(1000, 12); }
        else thud();
    }
    if (kd & KEY_B) { mode = M_WALK; thud(); }
}
static void step_plaza(void)
{
    if (kd & KEY_A) {
        plazaLine++;
        beep(820, 8);
        if (plazaLine > 2) { mode = M_WALK; talks++; }
    }
    if (kd & KEY_B) { mode = M_WALK; thud(); }
}
static void step_room(void)
{
    if (kd & KEY_LEFT) { cursor = (cursor + 39) % 40; beep(620, 5); }
    if (kd & KEY_RIGHT) { cursor = (cursor + 1) % 40; beep(620, 5); }
    if (kd & KEY_UP) { cursor = (cursor + 32) % 40; beep(620, 5); }
    if (kd & KEY_DOWN) { cursor = (cursor + 8) % 40; beep(620, 5); }
    if (kd & KEY_TOUCH) {
        int c = (tp.px - 36) / 23, r = (tp.py - 40) / 20;
        if (c >= 0 && c < 8 && r >= 0 && r < 5) { cursor = r * 8 + c; beep(620, 5); }
    }
    if (kd & KEY_L) { rsel = (rsel + NI - 1) % NI; beep(760, 6); }
    if (kd & KEY_R) { rsel = (rsel + 1) % NI; beep(760, 6); }
    if (kd & KEY_A) {
        if (room[cursor] < 0 && own[rsel] - placed[rsel] > 0) {
            room[cursor] = (signed char)rsel; placed[rsel]++; beep(1040, 10);
        } else thud();
    }
    if (kd & KEY_B) {
        int it = room[cursor];
        if (it >= 0) { room[cursor] = -1; placed[it]--; beep(520, 8); }
        else thud();
    }
    if (kd & KEY_START) { mode = M_SLEEP; thud(); }
}
static void step_sleep(void)
{
    if (kd & KEY_B) { mode = M_WALK; thud(); return; }
    if (kd & KEY_A) {
        int take = money < rent ? money : rent;
        money -= take;
        day++;
        energy = 1000;
        beep(600, 10);
        if (day > days) mode = M_END; else { mode = M_WALK; pz = 60; px_ = 0; }
    }
}
static void update(void)
{
    step++;
    switch (mode) {
    case M_WALK: step_walk(); break;
    case M_SHOP: step_shop(); break;
    case M_JOB: step_job(); break;
    case M_CAFE: step_cafe(); break;
    case M_PLAZA: step_plaza(); break;
    case M_ROOM: step_room(); break;
    case M_SLEEP: step_sleep(); break;
    default:
        if (kd & KEY_START) reset();
        break;
    }
}
static void draw(void)
{
    camx = px_; camz = pz - BACK;
    if (mode == M_END) { draw_end(); return; }
    draw_sky(); draw_ground(); draw_buildings(); draw_walker();
    if (mode == M_WALK) { hud(); return; }
    rect(0, 0, W, HGT, RGB15(1, 2, 4) | BIT(15));
    switch (mode) {
    case M_SHOP: draw_shop(); break;
    case M_JOB: draw_job(); break;
    case M_CAFE: draw_cafe(); break;
    case M_PLAZA: draw_plaza(); break;
    case M_ROOM: draw_room(); break;
    default: draw_sleep(); break;
    }
}
int main(void)
{
    defaultExceptionHandler();
    H = (const NrgHeader *)nr_gamedata;
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    fb = (u16 *)bgGetGfxPtr(bg);
    nrp_init();
    setBackdropColorSub(RGB15(2, 3, 8));
    soundEnable();
    load();
    town_init();
    reset();
    for (;;) {
        wait_frame();
        update();
        draw();
    }
}
