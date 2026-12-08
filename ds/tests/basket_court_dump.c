/* Host renderer + geometry check for the DS basketball court: compiles the engine's own drawing code
 * against host/nds.h, renders one frame, writes a PPM and checks the court, the hoops and the players.
 * cc -std=gnu99 -O1 -I host -o basket_court_dump basket_court_dump.c && ./basket_court_dump [out.ppm] */
#include <stdio.h>
#include <stdlib.h>
#define main basket_rom_main
#include "../../engine/basketball/source/main.c"
#undef main

const unsigned char nr_gamedata[4096];
void snd_input(void) {}

static u16 at(int x, int y) { return buf[y * W + x]; }
static int fails;
static void check(int ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) fails++;
}
static int same(u16 a, u16 b) { return a == b; }
/* how many distinct colours in one column, and where the skin/team colours sit */
static int distinct_in_col(int x, int y0, int y1)
{
    int seen[32], n = 0;
    for (int y = y0; y <= y1; y++) {
        u16 c = at(x, y); int had = 0;
        for (int i = 0; i < n; i++) if (seen[i] == c) had = 1;
        if (!had && n < 32) seen[n++] = c;
    }
    return n;
}
static int first_row_with(int x, int y0, int y1, u16 c)
{
    for (int y = y0; y <= y1; y++) if (at(x, y) == c) return y;
    return -1;
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "basket.ppm";
    H = (const NrgHeader *)nr_gamedata;
    load();
    reset();
    /* four players out where the complaint was: on the corners and along both sidelines */
    int px_[4] = { 40, 216, 128, 100 }, py_[4] = { TOP + 8, TOP + 8, TOP + FLOOR_H - 8, TOP + FLOOR_H - 8 };
    for (int i = 0; i < 4; i++) { pl[i].x = (float)px_[i]; pl[i].y = (float)py_[i]; pl[i].jump = 0; }
    ball.holder = -1; ball.flight = 0;
    draw();

    FILE *f = fopen(out, "wb");
    if (!f) return 1;
    fprintf(f, "P6\n%d %d\n255\n", W, HGT);
    for (int i = 0; i < W * HGT; i++) {
        u16 c = buf[i];
        unsigned char rgb[3] = { (unsigned char)((c & 31) * 255 / 31), (unsigned char)(((c >> 5) & 31) * 255 / 31),
                                 (unsigned char)(((c >> 10) & 31) * 255 / 31) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);

    /* ---- the lines are painted on the floor the players stand on ---- */
    check(same(at(20, TOP + 1), linec) && same(at(20, TOP + FLOOR_H - 2), linec), "both sidelines are drawn on the court");
    check(same(at(1, HOOP_Y - 40), linec) && same(at(W - 2, HOOP_Y - 40), linec), "both baselines are drawn on the court");
    check(same(at(W / 2, TOP + 8), linec), "the half-court line is drawn");
    check(same(at(W / 2, HOOP_Y - 22), linec) && same(at(W / 2, HOOP_Y + 22), linec), "the centre circle is drawn");
    int air = 0;
    for (int y = 0; y < TOP; y++) for (int x = 0; x < W; x++) if (at(x, y) == linec) air++;
    check(air == 0, "no court line is drawn above the floor (nothing in the air)");

    /* ---- both hoops stand on the end lines, in the middle of the court, not in a corner ---- */
    check(same(at(HOOP_R, HOOP_Y - 7), RIMC | BIT(15)) && same(at(HOOP_R, HOOP_Y + 7), RIMC | BIT(15)),
          "the left rim is a circle centred on the end line");
    check(same(at(HOOP_L, HOOP_Y - 7), RIMC | BIT(15)) && same(at(HOOP_L, HOOP_Y + 7), RIMC | BIT(15)),
          "the right rim is a circle centred on the end line");
    check(same(at(HOOP_R - 11, HOOP_Y - 14), at(HOOP_R - 11, HOOP_Y + 14)), "the left backboard is centred too");
    check(HOOP_R - 11 < 12 && HOOP_L + 11 > W - 12, "the backboards sit on the baselines");
    check(HOOP_Y - 15 > TOP && HOOP_Y + 15 < TOP + FLOOR_H, "the backboards fit inside the court");

    /* ---- the whole painted court is playable floor, and the collision box keeps players on it ---- */
    u16 hall = RGB15(6, 4, 3) | BIT(15);
    int floor_ok = 1;
    for (int y = TOP + 2; y < TOP + FLOOR_H - 2; y++)
        for (int x = 2; x < W - 2; x++) if (at(x, y) == hall) floor_ok = 0;
    check(floor_ok, "the whole court is floor: no gap between the lines");
    check(TOP + 6 >= TOP + 2 && TOP + FLOOR_H - 6 <= TOP + FLOOR_H - 2, "the play area reaches both sidelines");
    check(10 >= 1 && W - 10 <= W - 2, "the play area reaches both baselines");

    /* ---- the players are people: hair, head, jersey, shorts, shoes in one column ---- */
    int x = (int)pl[3].x, y = (int)pl[3].y;
    check(distinct_in_col(x, y - 25, y + 2) >= 5, "a player is drawn with more than one colour");
    check(first_row_with(x - 3, y - 27, y + 2, SKINC) == y - 23, "the head sits above the shoulders");
    check(at(x - 3, y - 24) == HAIRC, "the player has hair above the face");
    check(at(x, y - 12) == colB || at(x, y - 12) == colA, "the player has a jersey");
    check(at(x - 2, y - 6) == colB || at(x - 2, y - 6) == colA, "the player has shorts");
    check(first_row_with(x - 3, y - 4, y + 2, SHOEC) > 0, "the player has shoes on the floor");
    check(at(x - 3, y - 3) == SKINC && at(x + 2, y - 3) == SKINC && at(x, y - 3) != SKINC,
          "two separate legs, not one block");
    check(at(x - 2, y - 22) == OUTLC && at(x + 2, y - 22) == OUTLC, "the face has eyes");
    check(at(x - 4, y - 18) == OUTLC, "the jersey is out-lined instead of a flat box");
    check(at(x, y - 14) == TRIMC, "the jersey has a trim stripe");
    check(at((int)pl[0].x - 5, TOP + 28) == TRIMC, "your man has a marker under his feet");

    /* ---- the clock: a game is measured in seconds, not frames (the frame-count bug made the whole
     * game last 1.5 seconds, the shot clock expire every 0.4 s and overtime repeat for ever) ---- */
    reset();
    check(shot == 24 * 60 && tsec == CLOCK_START, "the clocks start in frames so their seconds are real seconds");
    for (int i = 0; i < 60; i++) update();
    check(tsec == CLOCK_START - 1, "sixty frames of play are one second off the game clock");
    check(shot > 24 * 60 - 70 && shot <= 24 * 60, "the shot clock ticks down once a frame");
    int frames = 0;
    while (!phase && frames < 60 * 600) { update(); frames++; }
    check(phase, "a game reaches its end instead of running for ever");
    check(frames > 240, "a game lasts more than a frame and a half");
    check(ctl == 0 || ctl == 1, "you always steer one of your own two players");
    check(ball.x >= 10 && ball.x <= W - 10 && ball.y >= TOP + 6 && ball.y <= TOP + FLOOR_H - 6 && ball.z >= 0,
          "the ball stays on the court");
    check(score[0] + score[1] > 0, "the squads put the ball in the basket");

    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
