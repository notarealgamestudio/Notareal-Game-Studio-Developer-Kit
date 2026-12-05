// NOTAREAL Game Studio - DS basketball engine (port of kit/nrarcade.js A.basketball).
// 2-on-2 street basketball on the top screen: dribble, pass, shoot with a charge meter, turbo dunks,
// steals and blocks, 24-second shot clock, 90-second game and overtime. First to 11 wins.
// Data: the optional "BKST" section of the NRGDATA1 block (title + two team names, colours); without it
// the engine plays Street Hoops with its defaults, so a bare ROM is still a finished game.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "nrg.h"
#include "../../../shared/nr_panel.h"

extern const unsigned char nr_gamedata[];
void snd_input(void);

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
static void input(void) { snd_input(); scanKeys(); kd = keysDown(); kh = keysHeld(); }
static void wait_frame(void) { swiWaitForVBlank(); dmaCopy(buf, fb, W * HGT * 2); input(); }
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
        else continue;
        const char *b = GLY[g];
        for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (b[j * 3 + i] == '1') px(x + i, y + j, c);
    }
}
static void ctext(int y, const char *s, u16 c) { text((W - (int)strlen(s) * 4) / 2, y, s, c); }

/* ---- state ---- */
/* The court is a real top-down court: the lines are painted on the floor the players stand on, the two
 * hoops sit on the baselines in the middle of each end line, and the whole painted area is playable.
 * TOP leaves room for the HUD and for the players' heads when they are up against the near sideline. */
#define FLOOR_H 140
#define TOP 40
#define HOOP_Y (TOP + FLOOR_H / 2)
#define HOOP_R 18
#define HOOP_L 238
static int clockStart = 90, shotClockLen = 24, winPts = 11;   /* the BKST section can change these (bytes 56..58) */
#define CLOCK_START clockStart
#define SHOT_CLOCK shotClockLen
#define WIN_SCORE winPts

typedef struct { float x, y, vx, vy; int team, cool, charge, jump; } Pl;
typedef struct { float x, y, z, vz, vx, vy; int holder, flight, pts, shooter, live; } Ball;

static Pl pl[4];
static Ball ball;
static int score[2], tsec, clock, shot, phase /*0 play 1 won*/, winner, flavour;
static u16 colA, colB, courtc, linec;
static char title[25], nameA[13], nameB[13];
static float rs = 7.0f;
static float rndf(void) { rs = rs * 16807.0f; if (rs > 2147483647.0f) rs -= 2147483647.0f; return rs / 2147483647.0f; }
static int dist2(float ax, float ay, float bx, float by) { float dx = ax - bx, dy = ay - by; return (int)(dx * dx + dy * dy); }
static void load(void)
{
    u32 sz = 0; const u8 *p = sec("BKST", &sz);
    memset(title, 0, sizeof title); memset(nameA, 0, sizeof nameA); memset(nameB, 0, sizeof nameB);
    strcpy(title, "STREET HOOPS"); strcpy(nameA, "YOU"); strcpy(nameB, "RIVALS");
    colA = RGB15(31, 20, 6) | BIT(15); colB = RGB15(8, 24, 31) | BIT(15);
    courtc = RGB15(18, 11, 7) | BIT(15); linec = RGB15(27, 24, 20) | BIT(15);
    if (p && sz >= 56) {
        memcpy(title, p, 24); memcpy(nameA, p + 24, 12); memcpy(nameB, p + 36, 12);
        if (sz >= 59) { if (p[56] >= 20) clockStart = p[56]; if (p[57] >= 8) shotClockLen = p[57]; if (p[58] >= 3) winPts = p[58]; }
        colA = (p[48] | p[49] << 8) | BIT(15); colB = (p[50] | p[51] << 8) | BIT(15);
        courtc = (p[52] | p[53] << 8) | BIT(15); linec = (p[54] | p[55] << 8) | BIT(15);
    }
    title[24] = 0; nameA[12] = nameB[12] = 0;
}
static void reset(void)
{
    memset(score, 0, sizeof score); tsec = clock = CLOCK_START; shot = SHOT_CLOCK; phase = 0; winner = 0; flavour = 0;
    for (int i = 0; i < 4; i++) {
        Pl *p = &pl[i]; int me = i & 1;
        p->x = me ? 88 + i * 6 : 156 + i * 6; p->y = HOOP_Y + (i & 2 ? 34 : -34);
        p->vx = p->vy = 0; p->team = i >> 1; p->cool = p->charge = p->jump = 0;
    }
    memset(&ball, 0, sizeof ball); ball.holder = 0; ball.x = pl[0].x; ball.y = pl[0].y; ball.live = 1;
}
/* possession changes hands; the shot clock resets, like a rebound or a steal */
static void turnover(int to, int why) { ball.holder = to * 2; ball.flight = 0; ball.live = 1; ball.x = pl[ball.holder].x; ball.y = pl[ball.holder].y; shot = SHOT_CLOCK; if (why) flavour = why; }
static void bucket(int pts, int by)
{
    int t = pl[by].team; score[t] += pts; shot = SHOT_CLOCK;
    ball.flight = 0; ball.z = 0; ball.holder = (1 - t) * 2; /* the other team takes the ball in */
    ball.x = pl[ball.holder].x = t == 0 ? 60 : 196; ball.y = pl[ball.holder].y = HOOP_Y;
    if (score[t] >= WIN_SCORE) { phase = 1; winner = t; }
}
static void shoot(int i, int charge, int dunk)
{
    Pl *p = &pl[i]; int hoop = p->team == 0 ? HOOP_L : HOOP_R, d2 = dist2(p->x, p->y, hoop, HOOP_Y);
    int d = 0; while (d * d < d2) d++;      /* the distance the shot is taken from */
    float pct = 1.05f - d / 220.0f; if (pct < 0.05f) pct = 0.05f;
    pct *= 0.45f + 0.55f * (charge / 45.0f);
    ball.holder = -1; ball.live = 1; ball.flight = 1; ball.shooter = i; ball.pts = d > 118 ? 3 : 2;
    if (dunk) { ball.pts = 2; pct = 0.85f; }
    ball.x = p->x; ball.y = p->y; ball.z = 18.0f;
    float dx = hoop - p->x, dy = HOOP_Y - p->y, len = 18.0f;
    ball.vx = dx / len; ball.vy = dy / len; ball.vz = 1.4f;
    if (rndf() < pct) ball.flight = 2;      /* 2 = this shot goes in; the arc is the same, so a block can still stop it */
    else { ball.flight = 1; ball.vz = 1.1f + rndf() * 0.8f; ball.vx *= 0.9f; ball.vy *= 0.9f; }
    flavour = dunk ? 3 : 0;
}
static void pickup(void)
{
    if (ball.flight > 0 && ball.z > 0) return;
    int best = -1, bd = 1 << 20;
    for (int i = 0; i < 4; i++) { int d = dist2(pl[i].x, pl[i].y, ball.x, ball.y); if (d < bd) { bd = d; best = i; } }
    if (best >= 0 && bd < 81 && pl[best].cool <= 0) { ball.holder = best; ball.flight = 0; ball.z = 0; shot = SHOT_CLOCK; if (flavour == 0) flavour = 0; }
}
static void move_pl(int i, int l, int r, int u, int d, int turbo)
{
    Pl *p = &pl[i]; float sp = (turbo ? 2.1f : 1.35f) / 60.0f;
    if (l) p->x -= sp;
    if (r) p->x += sp;
    if (u) p->y -= sp;
    if (d) p->y += sp;
    if (p->x < 10) p->x = 10;
    if (p->x > W - 10) p->x = W - 10;
    if (p->y < TOP + 6) p->y = TOP + 6;
    if (p->y > TOP + FLOOR_H - 6) p->y = TOP + FLOOR_H - 6;
}
static void human(void)
{
    Pl *p = &pl[0];
    move_pl(0, kh & KEY_LEFT, kh & KEY_RIGHT, kh & KEY_UP, kh & KEY_DOWN, kh & KEY_X);
    if (ball.holder == 0) {
        if (kh & KEY_A) { if (p->charge < 45) p->charge++; }
        else if (p->charge) {
            int dunk = (kh & KEY_X) && dist2(p->x, p->y, HOOP_L, HOOP_Y) < 784 && p->charge > 12;
            shoot(0, p->charge, dunk); p->charge = 0;
        }
        if (kd & KEY_B) { ball.holder = 1; ball.x = pl[1].x; ball.y = pl[1].y; flavour = 1; }         /* pass to the teammate */
    } else {
        p->charge = 0;
        int near = -1;
        for (int i = 2; i < 4; i++) if (ball.holder == i && dist2(p->x, p->y, pl[i].x, pl[i].y) < 121) near = i;
        if (near >= 0 && (kd & KEY_B) && rndf() < 0.38f) { ball.holder = 0; ball.x = p->x; ball.y = p->y; flavour = 2; }
        else if (near >= 0 && (kd & KEY_B)) flavour = 4;                                              /* the steal missed */
        if (kd & KEY_A) p->jump = 10;
    }
    if (p->jump > 0) p->jump--;
}
static void cpu(int i)
{
    Pl *p = &pl[i]; int hoop = p->team == 0 ? HOOP_L : HOOP_R, guard = 1 - p->team;
    if (ball.holder == i) {
        float dx = hoop - p->x;
        if ((dx > 2) != (dx < -2)) { if (dx > 2) p->x += 1.5f; else if (dx < -2) p->x -= 1.5f; }
        if (dist2(p->x, p->y, hoop, HOOP_Y) > 1600) { if (p->y < HOOP_Y) p->y += 0.9f; else if (p->y > HOOP_Y) p->y -= 0.9f; }
        if (shot < 6 || (dist2(p->x, p->y, hoop, HOOP_Y) < 4900 && rndf() < 0.05f) || (dist2(p->x, p->y, hoop, HOOP_Y) < 1600 && rndf() < 0.08f))
            shoot(i, 20 + (int)(rndf() * 25), 0);
    } else if (ball.holder < 0) {
        float dx = ball.x - p->x, dy = ball.y - p->y;
        p->x += dx > 2 ? 1.2f : dx < -2 ? -1.2f : 0; p->y += dy > 2 ? 1.2f : dy < -2 ? -1.2f : 0;
    } else if (pl[ball.holder].team != p->team && dist2(p->x, p->y, pl[ball.holder].x, pl[ball.holder].y) < 121 && rndf() < 0.01f) {
        ball.holder = i; ball.x = p->x; ball.y = p->y; flavour = 2;                               /* the CPU steals too */
    } else {
        float tx = guard ? HOOP_Y : 0, ty = HOOP_Y;
        tx = pl[guard].x; ty = pl[guard].y + (i & 1 ? 22 : -22);
        float dx = tx - p->x, dy = ty - p->y;
        p->x += dx > 3 ? 1.1f : dx < -3 ? -1.1f : 0; p->y += dy > 3 ? 1.1f : dy < -3 ? -1.1f : 0;
    }
    if (p->x < 10) p->x = 10;
    if (p->x > W - 10) p->x = W - 10;
    if (p->y < TOP + 6) p->y = TOP + 6;
    if (p->y > TOP + FLOOR_H - 6) p->y = TOP + FLOOR_H - 6;
}
static void update(void)
{
    if (phase) return;
    human(); cpu(1); cpu(2); cpu(3);
    if (ball.holder >= 0) { ball.x = pl[ball.holder].x; ball.y = pl[ball.holder].y; ball.z = pl[ball.holder].jump ? 8 : 0; }
    else if (ball.flight) {
        ball.x += ball.vx; ball.y += ball.vy; ball.z += ball.vz; ball.vz -= 0.12f;
        if (ball.flight == 2 && ball.z <= 0) { bucket(ball.pts, ball.shooter); return; }
        if (ball.z <= 0) { ball.z = 0; ball.flight = 0; }
        /* a defender can block a shot that is still in the air */
        for (int i = 0; i < 4; i++) if (pl[i].team != pl[ball.shooter].team && pl[i].jump > 0 && dist2(pl[i].x, pl[i].y, ball.x, ball.y) < 400) {
            ball.flight = 0; ball.z = 0; flavour = 5; break;
        }
        if (!ball.flight) ball.x += (rndf() - 0.5f) * 6;
    }
    if (ball.flight == 0 && ball.holder < 0) pickup();
    if (--shot <= 0) { turnover(1 - pl[ball.holder >= 0 ? ball.holder : 0].team, 6); shot = SHOT_CLOCK; }
    if (++tsec >= clock) {
        if (score[0] == score[1]) { clock += 30; flavour = 7; }        /* overtime */
        else { phase = 1; winner = score[0] > score[1]; }
    }
}
static const u16 RIMC = RGB15(30, 11, 2) | BIT(15), SKINC = RGB15(26, 20, 14) | BIT(15), HAIRC = RGB15(9, 7, 6) | BIT(15);
/* a hoop is a backboard on the baseline and a rim circle just inside it, centred on the end line (y = HOOP_Y) */
static void draw_hoop(int x, int dir)
{
    int bx = x + dir * 11;                       /* the backboard, a short bar on the baseline */
    rect(bx - 1, HOOP_Y - 15, 3, 30, RGB15(22, 22, 24) | BIT(15));
    rect(bx - 1, HOOP_Y - 5, 3, 10, RGB15(31, 31, 31) | BIT(15));       /* the square on the glass */
    disc(x, HOOP_Y, 7, RIMC | BIT(15));
    disc(x, HOOP_Y, 5, courtc);
}
/* a ring drawn on the floor: the outer disc in the line colour, the inside back in the floor colour */
static void ring(int cx, int cy, int r, u16 c)
{
    disc(cx, cy, r, c);
    disc(cx, cy, r - 1, courtc);
}
static void draw(void)
{
    rect(0, 0, W, HGT, RGB15(6, 4, 3) | BIT(15));                                   /* the hall around the court */
    rect(0, TOP, W, FLOOR_H, courtc);
    /* the court lines are painted on this floor: two sidelines, two baselines, the half-court line */
    rect(1, TOP + 1, W - 2, 1, linec); rect(1, TOP + FLOOR_H - 2, W - 2, 1, linec);
    rect(1, TOP + 1, 1, FLOOR_H - 3, linec); rect(W - 2, TOP + 1, 1, FLOOR_H - 3, linec);
    rect(W / 2 - 1, TOP + 2, 2, FLOOR_H - 4, linec);
    ring(W / 2, HOOP_Y, 18, linec);                                                  /* centre circle */
    for (int e = 0; e < 2; e++) {
        /* the key at each end, its free-throw circle, and the three-point arc around the hoop */
        int kx0 = e ? W - 48 : 2, kx1 = e ? W - 2 : 48;
        rect(kx0, HOOP_Y - 27, kx1 - kx0, 1, linec); rect(kx0, HOOP_Y + 27, kx1 - kx0, 1, linec);
        rect(e ? kx1 : kx0, HOOP_Y - 27, 1, 55, linec);
        ring(e ? kx0 : kx1, HOOP_Y, 17, linec);
        int prev = -1;
        for (int y = TOP + 3; y < TOP + FLOOR_H - 3; y++) {
            int dy = y - HOOP_Y, dx = 0;
            while (dx * dx + dy * dy < 64 * 64) dx++;
            int ax = e ? HOOP_L - dx : HOOP_R + dx;
            int lo = prev >= 0 && prev < ax ? prev : ax, hi = prev >= 0 && prev < ax ? ax : prev;
            for (int xx = lo; xx <= hi; xx++) if (xx > 2 && xx < W - 3) px(xx, y, linec);
            prev = ax;
        }
    }
    draw_hoop(HOOP_R, -1); draw_hoop(HOOP_L, 1);                                     /* both hoops on the baselines, centred */
    for (int i = 0; i < 4; i++) {
        Pl *p = &pl[i]; u16 c = p->team ? colB : colA;
        int x = (int)p->x, y = (int)p->y - (p->jump ? 3 + (p->jump >> 1) : 0);
        if (y - 22 < TOP + 2) y = TOP + 24;            /* keep the whole player on the floor, never in the air */
        disc(x, y + 1, 5, RGB15(6, 5, 4) | BIT(15));                                 /* shadow on the floor */
        rect(x - 3, y - 7, 3, 6, c); rect(x + 1, y - 7, 3, 6, c);                    /* shorts */
        rect(x - 3, y - 2, 3, 2, RGB15(30, 30, 34) | BIT(15));                        /* shoes */
        rect(x + 1, y - 2, 3, 2, RGB15(30, 30, 34) | BIT(15));
        rect(x - 4, y - 15, 9, 8, c);                                                /* jersey */
        rect(x - 6, y - 14, 2, 6, SKINC); rect(x + 5, y - 14, 2, 6, SKINC);           /* arms */
        rect(x - 3, y - 21, 7, 6, SKINC);                                            /* head */
        rect(x - 3, y - 22, 7, 2, HAIRC);                                            /* hair */
        if (ball.holder == i) rect(x - 1, y - 12, 2, 5, RGB15(31, 31, 31) | BIT(15));   /* the ball at his hip */
        if (i == 0) rect(x - 5, y + 2, 11, 1, RGB15(31, 31, 31) | BIT(15));            /* your marker */
    }
    if (ball.holder >= 0 || ball.flight) disc((int)ball.x, (int)ball.y - (int)ball.z / 3, ball.flight ? 3 : 2, RGB15(31, 18, 4) | BIT(15));
    /* HUD */
    rect(0, 0, W, TOP - 6, RGB15(3, 3, 5) | BIT(15));
    char s[40]; snprintf(s, sizeof s, "%s %d", nameA, score[0]); text(4, 3, s, colA);
    snprintf(s, sizeof s, "%d %s", score[1], nameB); text(W - 4 - (int)strlen(s) * 4, 3, s, colB);
    snprintf(s, sizeof s, "%02d", tsec < 10 ? tsec : tsec % 60); text(112, 3, s, 0xFFFF);
    snprintf(s, sizeof s, "%d", shot); text(136, 3, s, shot < 6 ? RGB15(31, 8, 8) | BIT(15) : 0xFFFF);
    rect(4, 12, 248, 1, RGB15(12, 12, 16) | BIT(15));
    text(4, 16, title, RGB15(20, 20, 26) | BIT(15));
    if (pl[0].charge) rect(4, 22, pl[0].charge * 3, 3, RGB15(31, 26, 6) | BIT(15));
    if (flavour) {
        const char *f = flavour == 1 ? "PASS" : flavour == 2 ? "STEAL" : flavour == 3 ? "DUNK!" :
            flavour == 4 ? "STEAL MISSED" : flavour == 5 ? "BLOCKED!" : flavour == 6 ? "SHOT CLOCK" : "OVERTIME!";
        ctext(TOP + FLOOR_H - 12, f, RGB15(31, 28, 12) | BIT(15)); flavour = 0;
    }
    if (phase) {
        char m[48]; rect(0, 76, W, 40, RGB15(0, 0, 0) | BIT(15));
        snprintf(m, sizeof m, "%s WIN %d-%d", nameA[0] == 'Y' && winner == 0 ? "YOU" : winner ? nameB : nameA, score[0], score[1]);
        snprintf(m, sizeof m, winner ? "%s WIN!" : "%s WIN!", winner ? nameB : nameA);
        ctext(84, m, RGB15(31, 28, 10) | BIT(15));
        ctext(98, "START: PLAY AGAIN", 0xFFFF);
    }
}
static const char *const NRP_LINES[] = { "D-PAD: MOVE", "X HELD: SPRINT, DUNK AT HOOP", "A: HOLD TO SHOOT, TAP TO JUMP", "B: PASS, OR STEAL ON DEFENCE" };
int main(void)
{
    defaultExceptionHandler();
    H = (const NrgHeader *)nr_gamedata;
    videoSetMode(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    fb = (u16 *)bgGetGfxPtr(bg);
    nrp_init();
    load(); nrp_panel(title, NRP_LINES, 4, "START: NEW GAME WHEN OVER"); reset(); rs += (float)(REG_VCOUNT & 15);
    for (;;) {
        wait_frame();
        if (phase && (kd & KEY_START)) reset();
        update(); draw();
    }
}
