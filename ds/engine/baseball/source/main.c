// NOTAREAL Game Studio - DS baseball engine (port of kit/nrarcade.js A.baseball).
// 2-on-2 street baseball on the top screen: pitch with a charge meter, swing against the CPU
// pitcher, run the bases and steal, three innings and most runs wins.
// Data: the optional "BLLG" section of the NRGDATA1 block (title, team name, innings, pitch speed,
// timing window, difficulty, four colours); without it the engine plays Sandlot Sluggers with its
// defaults, so a bare ROM is still a finished game.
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
static void input(void) { scanKeys(); kd = keysDown(); kh = keysHeld(); }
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

/* ---- data ---- */
static char title[25], team[13];
static int innings, pspd, twind, diff;
static u16 colA, colB, dirtc, linec, grassc, skyc, wallc;

static void load(void)
{
    u32 sz = 0; const u8 *p = sec("BLLG", &sz);
    memset(title, 0, sizeof title); memset(team, 0, sizeof team);
    strcpy(title, "SANDLOT SLUGGERS"); strcpy(team, "RIVALS");
    innings = 3; pspd = 50; twind = 50; diff = 5;
    colA = RGB15(31, 20, 6) | BIT(15); colB = RGB15(8, 24, 31) | BIT(15);
    dirtc = RGB15(22, 14, 9) | BIT(15); linec = RGB15(28, 26, 22) | BIT(15);
    grassc = RGB15(7, 20, 9) | BIT(15); skyc = RGB15(10, 20, 34) | BIT(15); wallc = RGB15(16, 12, 8) | BIT(15);
    if (p && sz >= 48) {
        memcpy(title, p, 24); memcpy(team, p + 24, 12);
        if (p[36] >= 1 && p[36] <= 9) innings = p[36];
        if (p[37]) pspd = p[37];
        twind = p[38]; diff = p[39];
        colA = (u16)(p[40] | p[41] << 8) | BIT(15); colB = (u16)(p[42] | p[43] << 8) | BIT(15);
        dirtc = (u16)(p[44] | p[45] << 8) | BIT(15); linec = (u16)(p[46] | p[47] << 8) | BIT(15);
    }
    title[24] = 0; team[12] = 0;
    if (diff < 1) diff = 5;
    if (diff > 10) diff = 10;
    if (twind < 1) twind = 50;
    if (twind > 100) twind = 100;
}

/* ---- state ---- */
#define ST_WAIT 0
#define ST_PITCH 1
#define ST_GAP 2
#define ST_OVER 3
#define PLATE_Y 176
#define BAT_Y 158
#define PITCH_Y 118
#define ZONE_W 46

static int inning, half, outs, bases, score[2], balls, strikes, state, t, msgT, over, win, flyT, decided, newBatter;
static float charge, aim, ballq, ballvx, ballvy, bx, by;
static char msg[32];
static u32 rs = 2463534242u;

static int rnd(int n) { rs = rs * 1103515245u + 12345u; return (int)((rs >> 16) % (u32)(n > 0 ? n : 1)); }
static int iabs(int v) { return v < 0 ? -v : v; }
static void say(const char *m, int n) { int i; for (i = 0; i < 31 && m[i]; i++) msg[i] = m[i]; msg[i] = 0; msgT = n; }

static void reset(void)
{
    inning = 1; half = 0; outs = 0; bases = 0; score[0] = score[1] = 0;
    balls = strikes = 0; state = ST_WAIT; t = 0; msgT = 0; over = 0; win = 0; flyT = 0; newBatter = 0; decided = 0;
    charge = 0; aim = 128; bx = 128; by = PITCH_Y;
    say("PLAY BALL", 90);
}

static int in_zone(void) { return bx > (float)(128 - ZONE_W / 2) && bx < (float)(128 + ZONE_W / 2); }

static void launch_pitch(int cpu)
{
    bx = 128.0f; by = (float)PITCH_Y;
    if (cpu) {
        float tgt = 128.0f + (float)(rnd(56) - 28);
        ballq = (float)(48 + rnd(30));
        ballvy = 1.6f + (float)pspd / 45.0f;
        ballvx = (tgt - 128.0f) / 22.0f;
    } else {
        ballq = 100.0f - (float)iabs((int)charge - 30) * 2.2f;
        if (ballq < 0) ballq = 0;
        ballvy = 1.4f + (float)pspd / 50.0f + (100.0f - ballq) / 70.0f;
        ballvx = (aim - 128.0f) / 22.0f;
    }
    state = ST_PITCH; decided = 0;
}

static void next_pitch(void) { state = ST_WAIT; t = 0; decided = 0; bx = 128.0f; by = (float)PITCH_Y; }

static void add_runs(int n) { if (n <= 0) return; score[half] += n; say(n > 1 ? "RUNS SCORE!" : "RUN SCORES", 80); }

static void after_play(void) { state = ST_GAP; t = 0; }

static void do_hit(int kind)   /* 1 single, 2 double, 3 triple, 4 home run */
{
    int runs = 0;
    if (kind == 1) { runs = (bases & 4) ? 1 : 0; bases = ((bases & 3) << 1) | 1; }
    else if (kind == 2) { runs = ((bases >> 1) & 1) + ((bases >> 2) & 1); bases = ((bases & 1) ? 4 : 0) | 2; }
    else if (kind == 3) { runs = ((bases & 1) ? 1 : 0) + ((bases & 2) ? 1 : 0) + ((bases & 4) ? 1 : 0); bases = 4; }
    else { runs = ((bases & 1) ? 1 : 0) + ((bases & 2) ? 1 : 0) + ((bases & 4) ? 1 : 0) + 1; bases = 0; }
    newBatter = 1;
    add_runs(runs);
    after_play();
}

static void walk(void)
{
    int runs = 0;
    if (!(bases & 1)) bases |= 1;
    else if (!(bases & 2)) bases |= 3;
    else if (!(bases & 4)) bases |= 7;
    else runs = 1;
    newBatter = 1;
    say("WALK", 70);
    add_runs(runs);
    after_play();
}

static void foul(void)
{
    if (strikes < 2) strikes++;
    say("FOUL BALL", 60);
    after_play();
}

static void call_strike(int swinging)
{
    if (strikes < 3) strikes++;
    say(swinging ? "SWING AND MISS" : "STRIKE", 70);
    if (strikes >= 3) { outs++; newBatter = 1; say(swinging ? "STRIKEOUT" : "CALLED OUT", 90); }
    after_play();
}

static void call_ball(void)
{
    balls++;
    say("BALL", 60);
    if (balls >= 4) { walk(); return; }
    after_play();
}

/* contact 0..100: 100 is a perfectly timed swing in the middle of the zone */
static int contact(float px_, float py_)
{
    int dy = iabs((int)(py_ - (float)BAT_Y));
    int dx = iabs((int)(px_ - 128.0f));
    int c = 100 - dy * 3 - dx;
    if (!in_zone()) c -= 34;
    if (py_ < (float)(BAT_Y - 24)) c -= 22;      /* swung far too early */
    c += (twind - 50) / 12;
    if (kh & KEY_UP) c += 7;
    if (kh & KEY_DOWN) c -= 7;
    if (c < 0) c = 0;
    if (c > 100) c = 100;
    return c;
}

static void human_swing(void)
{
    int c = contact(bx, by);
    if (c >= 78) { say("HOME RUN!", 100); do_hit(4); }
    else if (c >= 56) { say("DOUBLE!", 90); do_hit(2); }
    else if (c >= 32) { say("BASE HIT", 80); do_hit(1); }
    else if (c >= 14) { foul(); }
    else { call_strike(1); }
    if (c >= 32) { bx = 128.0f + (float)(rnd(61) - 30); by = (float)BAT_Y; ballvy = -6.0f; ballvx = (float)(rnd(21) - 10) / 6.0f; flyT = 26; }
}

static void cpu_swing(void)
{
    int c = (int)((100.0f - ballq) * (float)(20 + rnd(70)) / 100.0f);
    if (c >= 78) { say("CPU HOME RUN", 90); do_hit(4); }
    else if (c >= 56) { say("CPU DOUBLE", 80); do_hit(2); }
    else if (c >= 30) { say("CPU HIT", 70); do_hit(1); }
    else if (c >= 12) { foul(); }
    else { call_strike(1); }
    if (c >= 30) { bx = 128.0f + (float)(rnd(41) - 20); by = (float)BAT_Y; ballvy = -6.0f; ballvx = (float)(rnd(21) - 10) / 8.0f; flyT = 26; }
}

static void end_half(void)
{
    outs = 0; bases = 0; balls = strikes = 0; newBatter = 0; flyT = 0; decided = 0;
    bx = 128.0f; by = (float)PITCH_Y; charge = 0; aim = 128.0f;
    if (half == 0) { half = 1; say("CHANGE SIDES", 100); }
    else { half = 0; inning++; say(inning <= innings ? "NEW INNING" : "BALLGAME", 100); }
    if (inning > innings) {
        if (score[0] == score[1]) { innings++; say("EXTRA INNINGS", 140); }
        else { over = 1; win = score[0] > score[1]; state = ST_OVER; return; }
    }
    state = ST_WAIT; t = 0;
}

static void update(void)
{
    if (msgT > 0) msgT--;
    if (over) { if (kd & KEY_START) reset(); return; }
    if (flyT > 0) { bx += ballvx; by += ballvy; ballvy += 0.35f; flyT--; }

    switch (state) {
    case ST_WAIT:
        t++;
        if (half == 0) {                                  /* the CPU pitches to you */
            if (t > 34) launch_pitch(1);
            if ((kd & KEY_B) && (bases & 1) && outs < 3) {
                if (rnd(100) < 52 + diff * 2) { bases = (bases & 6) | 2; say("STOLEN BASE", 70); }
                else { outs++; say("CAUGHT STEALING", 80); if (outs >= 3) end_half(); }
            }
        } else {                                          /* you pitch */
            if (kh & KEY_LEFT) aim -= 1.2f;
            if (kh & KEY_RIGHT) aim += 1.2f;
            if (aim < 96.0f) aim = 96.0f;
            if (aim > 160.0f) aim = 160.0f;
            if (kh & KEY_A) { if (charge < 60.0f) charge += 1.4f; }
            else if (charge > 0.0f) { launch_pitch(0); charge = 0; }
            if (charge >= 60.0f) { launch_pitch(0); charge = 0; }   /* a full meter releases on its own */
        }
        break;
    case ST_PITCH:
        bx += ballvx; by += ballvy;
        if (half == 0) {
            if (kd & KEY_A) human_swing();
            else if (by >= (float)PLATE_Y) {
                if (in_zone()) call_strike(0); else call_ball();
            }
        } else {
            if (!decided && by >= (float)(BAT_Y - 18)) {
                int chase;
                decided = 1;
                chase = in_zone() ? 30 + diff * 6 : 6 + diff * 3;
                chase -= (int)(ballq / 5.0f);
                if (chase < 2) chase = 2;
                if (rnd(100) < chase) cpu_swing();
            }
            if (state == ST_PITCH && by >= (float)PLATE_Y) {
                if (in_zone()) call_strike(0); else call_ball();
            }
        }
        break;
    case ST_GAP:
        t++;
        if (t > 38) {
            if (outs >= 3) end_half();
            else { if (newBatter) { newBatter = 0; balls = strikes = 0; } next_pitch(); }
        }
        break;
    default: break;
    }
}

/* ---- drawing ---- */
static void draw_field(void)
{
    rect(0, 0, W, 64, skyc);
    rect(0, 56, W, 10, wallc);
    for (int i = 0; i < 16; i++) rect(i * 16, 57, 16, 1, RGB15(8, 6, 4) | BIT(15));
    rect(0, 64, W, HGT - 64, grassc);
    for (int i = 0; i < 9; i++) rect(0, 74 + i * 14, W, 1, RGB15(9, 26, 11) | BIT(15));
    disc(128, 122, 20, dirtc);
    rect(122, 96, 13, 3, RGB15(30, 30, 28) | BIT(15));       /* the rubber */
    rect(102, 146, 16, 26, RGB15(26, 17, 11) | BIT(15));     /* the batter's box */
    disc(128, 170, 8, RGB15(31, 29, 24) | BIT(15));           /* the plate */
}

static void draw_zone(void)
{
    int x0 = 128 - ZONE_W / 2;
    rect(x0, 140, ZONE_W, 1, RGB15(26, 26, 32) | BIT(15));
    rect(x0, 174, ZONE_W, 1, RGB15(26, 26, 32) | BIT(15));
    rect(x0, 140, 1, 35, RGB15(26, 26, 32) | BIT(15));
    rect(x0 + ZONE_W - 1, 140, 1, 35, RGB15(26, 26, 32) | BIT(15));
}

static void draw_guy(int x, int y, u16 c, int bat)
{
    rect(x - 4, y - 13, 9, 13, c);
    rect(x - 3, y - 21, 7, 7, RGB15(26, 20, 15) | BIT(15));
    rect(x - 6, y - 12, 2, 7, c);
    rect(x + 5, y - 12, 2, 7, c);
    if (bat) { rect(x + 5, y - 20, 2, 12, RGB15(24, 16, 8) | BIT(15)); rect(x + 6, y - 21, 4, 3, RGB15(28, 22, 12) | BIT(15)); }
}

static void draw_bases(void)
{
    static const int bx_[3] = { 216, 226, 236 }, by_[3] = { 16, 10, 16 };
    for (int i = 0; i < 3; i++) {
        u16 c = (bases & (1 << i)) ? linec : RGB15(10, 12, 18) | BIT(15);
        rect(bx_[i] - 2, by_[i] - 2, 5, 5, c);
    }
}

static void draw(void)
{
    draw_field();
    if (state == ST_PITCH || (state == ST_WAIT && half == 1)) draw_zone();
    draw_guy(128, 128, colB, 0);                         /* the pitcher */
    draw_guy(104, 176, colA, state != ST_OVER);          /* you, with the bat */
    if (state == ST_PITCH || flyT > 0) {
        u16 ballc = RGB15(31, 31, 31) | BIT(15);
        disc((int)bx, (int)by, 3, ballc);
        if (state == ST_PITCH) disc((int)bx, 178, 2, RGB15(6, 10, 6) | BIT(15));
    }
    if (state == ST_WAIT && half == 1) {
        int ax = (int)aim;
        rect(ax, 140, 1, 35, RGB15(31, 31, 20) | BIT(15));
        rect(ax - 3, 156, 7, 1, RGB15(31, 31, 20) | BIT(15));
        rect(4, 182, 62, 6, RGB15(8, 8, 12) | BIT(15));
        rect(4, 182, (int)charge * 2, 6, RGB15(31, 26, 6) | BIT(15));
        rect(62, 180, 2, 10, RGB15(20, 30, 20) | BIT(15));   /* the sweet spot: release here */
    }
    /* HUD */
    rect(0, 0, W, 26, RGB15(2, 3, 6) | BIT(15));
    {
        char s[48];
        snprintf(s, sizeof s, "YOU %d", score[0]); text(4, 3, s, colA);
        snprintf(s, sizeof s, "%d %s", score[1], team); text(W - 4 - (int)strlen(s) * 4, 3, s, colB);
        snprintf(s, sizeof s, "%s %d", half == 0 ? "TOP" : "BOT", inning > innings ? innings : inning);
        ctext(3, s, 0xFFFF);
        rect(4, 11, W - 8, 1, RGB15(12, 12, 18) | BIT(15));
        snprintf(s, sizeof s, "OUTS %d", outs); text(4, 14, s, 0xFFFF);
        snprintf(s, sizeof s, "%d-%d", balls, strikes); text(62, 14, s, RGB15(24, 24, 30) | BIT(15));
        draw_bases();
    }
    if (msgT > 0) {
        int n = (int)strlen(msg);
        rect(W / 2 - n * 2 - 4, 86, n * 4 + 8, 11, RGB15(0, 0, 0) | BIT(15));
        ctext(88, msg, RGB15(31, 28, 12) | BIT(15));
    }
    if (state == ST_WAIT) {
        const char *hint = (half == 0) ? "A SWING   B STEAL" : "A HOLD TO PITCH   L/R AIM";
        text(4, 30, hint, RGB15(18, 22, 18) | BIT(15));
    }
    if (over) {
        char s[48];
        rect(0, 76, W, 44, RGB15(0, 0, 0) | BIT(15));
        ctext(82, win ? "YOU WIN!" : "YOU LOSE", win ? RGB15(31, 28, 10) | BIT(15) : RGB15(31, 10, 10) | BIT(15));
        snprintf(s, sizeof s, "YOU %d - %d %s", score[0], score[1], team); ctext(94, s, 0xFFFF);
        ctext(106, "START: PLAY AGAIN", RGB15(18, 18, 22) | BIT(15));
    }
}

static const char *const NRP_LINES[] = { "PITCHING: LEFT RIGHT AIM", "HOLD A, RELEASE TO THROW", "B: PICK OFF A RUNNER ON FIRST", "BATTING: A SWINGS", "UP DOWN: MOVE THE BAT" };
int main(void)
{
    defaultExceptionHandler();
    H = (const NrgHeader *)nr_gamedata;
    videoSetMode(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    fb = (u16 *)bgGetGfxPtr(bg);
    nrp_init();
    load(); nrp_panel(title, NRP_LINES, 5, "START: NEW GAME WHEN OVER"); reset(); rs += (u32)(REG_VCOUNT & 15);
    for (;;) {
        wait_frame();
        update(); draw();
    }
}
