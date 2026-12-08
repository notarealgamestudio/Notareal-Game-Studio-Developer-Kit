// NOTAREAL Game Studio - DS basketball engine (port of kit/nrarcade.js A.basketball).
// 2-on-2 street basketball on the top screen: dribble, pass, shoot with a charge meter, turbo dunks,
// steals and blocks, 24-second shot clock, 90-second game and overtime. First to 11 wins.
// The game clock and the shot clock count SECONDS at 60 frames each, so the BKST section's clockStart and
// shotClockLen are real seconds: a 90-second game lasts 90 seconds, not 90 frames.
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
#define FPS 60                 /* one second of play: the clocks are in frames, the BKST data in seconds */
#define OT_SECONDS 20          /* overtime length in seconds */
#define SHOT_FRAMES 40         /* a shot is in the air for this many frames (two thirds of a second) */

typedef struct { float x, y, vx, vy; int team, cool, charge, jump; } Pl;
/* flight: 0 = in someone's hands or loose on the floor, 1 = a shot that will rim out, 2 = a shot that is going in.
 * A shot carries its own start and target so the arc can be drawn from the shooter to the rim. */
typedef struct { float x, y, z, vz, vx, vy, sx, sy, tx, ty; int holder, flight, pts, shooter, live, f, poss; } Ball;

static Pl pl[4];
static Ball ball;
static int score[2], tsec, shot, phase /*0 play 1 won*/, winner, flavour;
static int tframe;              /* frames since the last whole second */
static int ctl;                 /* the team-mate you steer (0 or 1): the man with the ball, else the nearest */
static u16 colA, colB, courtc, linec;
static char title[25], nameA[13], nameB[13];
/* Park-Miller in 32-bit integers: the old float version overflowed the float mantissa after three
 * draws, so rndf() returned numbers far above 1 and no shot or steal could ever succeed. */
static u32 rsi = 0x1D2B;
static float rndf(void) { rsi = rsi * 1664525u + 1013904223u; return (float)(rsi >> 8) * (1.0f / 16777216.0f); }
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
/* kick-off spots: team 0 defends the left end and attacks the right hoop, team 1 the other way round,
 * so nobody starts on the wrong half of the court */
static void formation(int withBall)
{
    for (int i = 0; i < 4; i++) {
        Pl *p = &pl[i]; int t = i >> 1, k = i & 1;
        p->x = (float)(t ? 198 + k * 26 : 58 - k * 26);
        p->y = (float)(HOOP_Y + (k ? 26 : -26));
        p->vx = p->vy = 0; p->team = t; p->cool = p->charge = p->jump = 0;
    }
    memset(&ball, 0, sizeof ball);
    ball.holder = withBall * 2; ball.live = 1;
    ball.x = pl[ball.holder].x; ball.y = pl[ball.holder].y;
}
static void reset(void)
{
    memset(score, 0, sizeof score); tsec = CLOCK_START; shot = SHOT_CLOCK * FPS; tframe = 0;
    phase = 0; winner = 0; flavour = 0; ctl = 0;
    formation(0);
}
/* possession changes hands; the shot clock resets, like a rebound or a steal */
static void turnover(int to, int why) { ball.holder = to * 2; ball.flight = 0; ball.live = 1; ball.z = 0; ball.vx = ball.vy = ball.vz = 0; ball.x = pl[ball.holder].x; ball.y = pl[ball.holder].y; shot = SHOT_CLOCK * FPS; if (why) flavour = why; }
static void bucket(int pts, int by)
{
    int t = pl[by].team; score[t] += pts; flavour = pts >= 3 ? 9 : 8;
    shot = SHOT_CLOCK * FPS;
    formation(1 - t);                       /* the other team takes the ball in after a make */
    if (score[t] >= WIN_SCORE) { phase = 1; winner = t; }
}
static void shoot(int i, int charge, int dunk)
{
    Pl *p = &pl[i]; int hoop = p->team == 0 ? HOOP_L : HOOP_R, d2 = dist2(p->x, p->y, hoop, HOOP_Y);
    int d = 0; while (d * d < d2) d++;      /* the distance the shot is taken from */
    float pct = 1.05f - d / 220.0f; if (pct < 0.05f) pct = 0.05f;
    pct *= 0.45f + 0.55f * (charge / 45.0f);
    ball.holder = -1; ball.live = 1; ball.shooter = i; ball.pts = d > 118 ? 3 : 2;
    if (dunk) { ball.pts = 2; pct = 0.85f; }
    ball.sx = p->x; ball.sy = p->y; ball.tx = (float)hoop; ball.ty = (float)HOOP_Y;
    ball.x = p->x; ball.y = p->y; ball.z = 20.0f; ball.f = 0; ball.vx = ball.vy = ball.vz = 0;
    ball.flight = rndf() < pct ? 2 : 1;     /* 2 = going in, 1 = it rims out; the arc is the same, so a block still stops it */
    flavour = dunk ? 3 : 0;
}
static void pickup(void)
{
    if (ball.flight || ball.z > 14.0f) return;      /* in the air, or still up on the rim: nobody can grab it yet */
    int best = -1, bd = 1 << 20;
    for (int i = 0; i < 4; i++) { int d = dist2(pl[i].x, pl[i].y, ball.x, ball.y); if (d < bd) { bd = d; best = i; } }
    if (best >= 0 && bd < 100 && pl[best].cool <= 0) {
        int t = pl[best].team;
        ball.holder = best; ball.flight = 0; ball.z = 0; ball.vx = ball.vy = ball.vz = 0;
        if (t != ball.poss) { ball.poss = t; shot = SHOT_CLOCK * FPS; }   /* a change of hands resets the shot clock */
    }
}
static void move_pl(int i, int l, int r, int u, int d, int turbo)
{
    Pl *p = &pl[i]; float sp = turbo ? 2.35f : 1.5f;     /* pixels per frame: about 90 / 140 pixels a second */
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
    Pl *p = &pl[ctl];
    int h = ball.holder;
    move_pl(ctl, kh & KEY_LEFT, kh & KEY_RIGHT, kh & KEY_UP, kh & KEY_DOWN, kh & KEY_X);
    if (h == ctl) {
        if (kh & KEY_A) { if (p->charge < 45) p->charge++; }
        else if (p->charge) {
            int hoop = p->team == 0 ? HOOP_L : HOOP_R;
            int dunk = (kh & KEY_X) && dist2(p->x, p->y, hoop, HOOP_Y) < 784 && p->charge > 12;
            shoot(ctl, p->charge, dunk); p->charge = 0;
        }
        if (kd & KEY_B) { int m = ctl ^ 1; ball.holder = m; ball.x = pl[m].x; ball.y = pl[m].y; ball.z = 0; flavour = 1; }  /* pass to the teammate */
    } else {
        p->charge = 0;
        if (h >= 0 && pl[h].team != p->team) {                    /* defending: steal it */
            if ((kd & KEY_B) && dist2(p->x, p->y, pl[h].x, pl[h].y) < 144) {
                if (rndf() < 0.4f) { ball.holder = ctl; ball.x = p->x; ball.y = p->y; ball.z = 0; shot = SHOT_CLOCK * FPS; flavour = 2; }
                else { p->cool = 12; flavour = 4; }                /* the steal missed */
            }
        } else if (h >= 0 && (kd & KEY_B)) {                       /* your team-mate has it: call for the ball */
            ball.holder = ctl; ball.x = p->x; ball.y = p->y; ball.z = 0; flavour = 1;
        } else if (h < 0 && (kd & KEY_B) && dist2(p->x, p->y, ball.x, ball.y) < 900) {
            ball.holder = ctl; ball.x = p->x; ball.y = p->y; ball.z = 0;
        }
        if (kd & KEY_A) p->jump = 12;                              /* jump to block */
    }
}
static void cpu(int i)
{
    Pl *p = &pl[i]; int hoop = p->team == 0 ? HOOP_L : HOOP_R, guard = 1 - p->team;
    if (ball.holder == i) {
        float dx = hoop - p->x;
        if ((dx > 2) != (dx < -2)) { if (dx > 2) p->x += 1.5f; else if (dx < -2) p->x -= 1.5f; }
        if (dist2(p->x, p->y, hoop, HOOP_Y) > 1600) { if (p->y < HOOP_Y) p->y += 0.9f; else if (p->y > HOOP_Y) p->y -= 0.9f; }
        if (shot < 6 * FPS || (dist2(p->x, p->y, hoop, HOOP_Y) < 4900 && rndf() < 0.004f) || (dist2(p->x, p->y, hoop, HOOP_Y) < 1600 && rndf() < 0.008f))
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
    /* who you steer: the man with the ball, or your team-mate closest to it */
    ctl = 0;
    if (ball.holder == 0 || ball.holder == 1) ctl = ball.holder;
    else if (dist2(pl[1].x, pl[1].y, ball.x, ball.y) < dist2(pl[0].x, pl[0].y, ball.x, ball.y)) ctl = 1;
    for (int i = 0; i < 2; i++) if (ball.holder != i) pl[i].charge = 0;
    human();
    for (int i = 1; i < 4; i++) if (i != ctl) cpu(i);
    for (int i = 0; i < 4; i++) if (pl[i].jump > 0) pl[i].jump--;
    /* the clocks: 60 frames to a second, so a 90-second game lasts 90 seconds and the shot clock 24 */
    if (++tframe >= FPS) {
        tframe = 0;
        if (tsec > 0) tsec--;
        if (tsec <= 0) {
            if (score[0] == score[1]) { tsec = OT_SECONDS; flavour = 7; }      /* overtime */
            else { phase = 1; winner = score[0] > score[1]; }
        }
    }
    if (--shot <= 0) {
        shot = SHOT_CLOCK * FPS;
        if (ball.holder >= 0) turnover(1 - pl[ball.holder].team, 6);            /* shot clock violation */
    }
    if (ball.holder >= 0) {
        Pl *h = &pl[ball.holder];
        ball.x = h->x; ball.y = h->y; ball.z = 4.0f + (h->jump ? 8.0f : 0);
        ball.flight = 0; ball.vx = ball.vy = ball.vz = 0;
    } else if (ball.flight) {
        /* the shot is an arc from the shooter to the rim, so it arrives at the hoop instead of landing anywhere */
        ball.f++;
        float u = (float)ball.f / (float)SHOT_FRAMES; if (u > 1.0f) u = 1.0f;
        ball.x = ball.sx + (ball.tx - ball.sx) * u;
        ball.y = ball.sy + (ball.ty - ball.sy) * u;
        ball.z = 20.0f + 176.0f * u * (1.0f - u);
        if (ball.f < 12)
            for (int i = 0; i < 4; i++)
                if (pl[i].team != pl[ball.shooter].team && pl[i].jump > 0 && dist2(pl[i].x, pl[i].y, ball.x, ball.y) < 420) {
                    ball.flight = 0; ball.z = 10.0f; ball.vz = 0.0f;
                    ball.vx = (rndf() - 0.5f) * 3.0f; ball.vy = 2.0f; flavour = 5;   /* blocked */
                    break;
                }
        if (ball.flight && ball.f >= SHOT_FRAMES) {
            if (ball.flight == 2) { int by = ball.shooter, pts = ball.pts; bucket(pts, by); return; }
            /* a miss comes off the rim and the ball is live */
            ball.flight = 0; ball.z = 12.0f; ball.vz = 1.8f;
            ball.vx = (rndf() - 0.5f) * 3.0f;
            ball.vy = pl[ball.shooter].team ? -1.8f : 1.8f;      /* out toward the middle of the court */
        }
    } else if (ball.holder < 0) {
        /* loose ball: it bounces, slows down, and whoever gets there first picks it up */
        ball.x += ball.vx; ball.y += ball.vy; ball.z += ball.vz; ball.vz -= 0.35f;
        if (ball.z < 2.0f) { ball.z = 2.0f; ball.vz = ball.vz < -0.8f ? -ball.vz * 0.45f : 0.0f; ball.vx *= 0.9f; ball.vy *= 0.9f; }
        if (ball.x < 10.0f) { ball.x = 10.0f; ball.vx = -ball.vx * 0.6f; }
        if (ball.x > W - 10.0f) { ball.x = W - 10.0f; ball.vx = -ball.vx * 0.6f; }
        if (ball.y < TOP + 6.0f) { ball.y = TOP + 6.0f; ball.vy = -ball.vy * 0.6f; }
        if (ball.y > TOP + FLOOR_H - 6.0f) { ball.y = TOP + FLOOR_H - 6.0f; ball.vy = -ball.vy * 0.6f; }
        pickup();
    }
}
static const u16 RIMC = RGB15(30, 11, 2) | BIT(15), SKINC = RGB15(26, 20, 14) | BIT(15), HAIRC = RGB15(9, 7, 6) | BIT(15);
static const u16 OUTLC = RGB15(4, 4, 6) | BIT(15), SHOEC = RGB15(12, 12, 16) | BIT(15), TRIMC = RGB15(30, 30, 32) | BIT(15);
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
/* The figure is 26 pixels tall and reads as a person, not a box: hair, a face with eyes, a jersey with
 * a dark outline and a light trim stripe, shorts, two separated legs and two shoes. Every part is a rect
 * or a disc on the same framebuffer, so the whole squad costs one pass. */
static void draw_player(int i)
{
    Pl *p = &pl[i];
    u16 kit = p->team ? colB : colA;
    int x = (int)p->x, y = (int)p->y - (p->jump ? 3 + (p->jump >> 1) : 0);
    if (y - 26 < TOP + 2) y = TOP + 26;                    /* keep the head under the HUD, never in the air */
    disc(x, (int)p->y + 1, 5, RGB15(6, 5, 4) | BIT(15));    /* the shadow stays on the floor while he jumps */
    /* legs and shoes */
    rect(x - 3, y - 6, 2, 4, SKINC); rect(x + 1, y - 6, 2, 4, SKINC);
    rect(x - 4, y - 2, 3, 2, SHOEC); rect(x + 1, y - 2, 3, 2, SHOEC);
    /* shorts, with a darker waistband so they read as shorts and not a block */
    rect(x - 4, y - 12, 3, 7, kit); rect(x + 1, y - 12, 3, 7, kit);
    rect(x - 4, y - 12, 8, 1, OUTLC);
    /* the jersey, out-lined, with a light trim stripe across the chest */
    rect(x - 4, y - 18, 9, 7, kit);
    rect(x - 4, y - 18, 9, 1, OUTLC);
    rect(x - 4, y - 14, 9, 1, TRIMC);
    /* arms at his sides, or up when he jumps to block or dunk */
    if (p->jump > 0) { rect(x - 6, y - 26, 2, 9, SKINC); rect(x + 5, y - 26, 2, 9, SKINC); }
    else { rect(x - 6, y - 17, 2, 8, SKINC); rect(x + 5, y - 17, 2, 8, SKINC); }
    /* neck, head, hair, eyes */
    rect(x - 1, y - 19, 2, 2, SKINC);
    disc(x, y - 23, 3, SKINC);
    rect(x - 3, y - 22, 7, 2, SKINC);
    rect(x - 3, y - 26, 7, 3, HAIRC);
    px(x - 2, y - 22, OUTLC); px(x + 2, y - 22, OUTLC);
    if (ball.holder == i) rect(x - 1, y - 10, 2, 4, TRIMC);   /* the ball at his hip */
    if (i == ctl) rect(x - 5, y + 2, 11, 1, TRIMC);           /* the marker under the man you steer */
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
    for (int i = 0; i < 4; i++) draw_player(i);
    if (ball.holder >= 0 || ball.flight) disc((int)ball.x, (int)ball.y - (int)ball.z / 3, ball.flight ? 3 : 2, RGB15(31, 18, 4) | BIT(15));
    /* HUD */
    rect(0, 0, W, TOP - 6, RGB15(3, 3, 5) | BIT(15));
    char s[40]; snprintf(s, sizeof s, "%s %d", nameA, score[0]); text(4, 3, s, colA);
    snprintf(s, sizeof s, "%d %s", score[1], nameB); text(W - 4 - (int)strlen(s) * 4, 3, s, colB);
    int left = tsec > 0 ? tsec : 0;
    snprintf(s, sizeof s, "%d:%02d", left / 60, left % 60); text(104, 3, s, 0xFFFF);
    int sc = (shot + FPS - 1) / FPS; if (sc < 0) sc = 0;
    snprintf(s, sizeof s, "%d", sc); text(144, 3, s, sc <= 5 ? RGB15(31, 8, 8) | BIT(15) : 0xFFFF);
    rect(4, 12, 248, 1, RGB15(12, 12, 16) | BIT(15));
    text(4, 16, title, RGB15(20, 20, 26) | BIT(15));
    if (pl[ctl].charge) rect(4, 22, pl[ctl].charge * 3, 3, RGB15(31, 26, 6) | BIT(15));
    if (flavour) {
        const char *f = flavour == 1 ? "PASS" : flavour == 2 ? "STEAL" : flavour == 3 ? "DUNK!" :
            flavour == 4 ? "STEAL MISSED" : flavour == 5 ? "BLOCKED!" : flavour == 6 ? "SHOT CLOCK" :
            flavour == 7 ? "OVERTIME!" : flavour == 8 ? "BUCKET!" : "THREE!";
        ctext(TOP + FLOOR_H - 12, f, RGB15(31, 28, 12) | BIT(15)); flavour = 0;
    }
    if (phase) {
        char m[48], line[48]; rect(0, 76, W, 40, RGB15(0, 0, 0) | BIT(15));
        snprintf(m, sizeof m, "%s WIN", winner ? nameB : nameA);
        snprintf(line, sizeof line, "%d - %d", winner ? score[1] : score[0], winner ? score[0] : score[1]);
        ctext(84, m, RGB15(31, 28, 10) | BIT(15));
        ctext(94, line, 0xFFFF);
        ctext(104, "START: PLAY AGAIN", 0xFFFF);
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
    load(); nrp_panel(title, NRP_LINES, 4, "START: NEW GAME WHEN OVER"); reset(); rsi += REG_VCOUNT & 15;
    for (;;) {
        wait_frame();
        if (phase && (kd & KEY_START)) reset();
        update(); draw();
    }
}
