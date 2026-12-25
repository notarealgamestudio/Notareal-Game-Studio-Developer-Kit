/* Host harness for No One Can Stop Mr. Domino 2 (PlayStation, PSn00bSDK): compiles the WHOLE engine against the
 * stand-in psx headers in ds/tests/host/psx and stand-in asset blobs in the exporter's own formats, then plays the
 * game on this machine.  So the original-style front end (title, menu, OPTION, SELECT CHARACTER / NUMBER / SPEED,
 * stage card), the run-lay-chain rules, pause, results and the host build itself are all checked without a PSX,
 * the owner's disc or a toolchain.
 *   cc -std=gnu99 -O1 -w -I ds/tests/host/psx -o domino2 ds/tests/domino2_host_dump.c ds/tests/domino2_host_assets.c
 * Every check prints PASS or FAIL and the last line says how many failed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define main domino2_rom_main
#include "../../games_source/mr_domino_2_psx/src/main.c"
#undef main

/* ---------------------------------------------------------------- stand-in assets ---- */
/* ds/tests/domino2_host_assets.c defines them in the exporter's formats and fills them; it is a separate
 * translation unit so the compiler cannot fold the engine's const reads back to the initial zeros. */
void domino2_build_assets(void);
static const int CH_NV[5] = {90, 120, 98, 88, 120};   /* the disc's vertex counts, C13.TMD entries 0-4 */

/* ---------------------------------------------------------------- CD stand-in ---- */
/* On a PlayStation the stage assets are files on the disc, read by cd_load(); here the same disc names map to the
 * stand-in blobs of ds/tests/domino2_host_assets.c, so every stage loads through the same code path. */
extern const unsigned char floor_bin[16], floor2_bin[16], props_bin[8192], props2_bin[16384];
extern const unsigned char s1_0_bin[4], s1_1_bin[4], s1_2_bin[4], s1_y256_bin[4], pal_bin[4];
extern const unsigned char s2_0_bin[4], s2_1_bin[4], s2_2_bin[4], s2_3_bin[4], s2_4_bin[4], s2_y256_bin[4], pal2_bin[4];
extern const unsigned char floor3_bin[16], props3_bin[32768];
extern const unsigned char s3_0_bin[4], s3_1_bin[4], s3_2_bin[4], s3_3_bin[4], s3_4_bin[4], s3_y256_bin[4], pal3_bin[4];
static void *host_cd_asset(const char *name, int *size) {
    static const struct { const char *n; const void *p; int sz; } T[] = {
        {"FLR1.BIN", floor_bin, sizeof floor_bin}, {"PRP1.BIN", props_bin, sizeof props_bin},
        {"S10.BIN", s1_0_bin, sizeof s1_0_bin}, {"S11.BIN", s1_1_bin, sizeof s1_1_bin}, {"S12.BIN", s1_2_bin, sizeof s1_2_bin},
        {"S1Y.BIN", s1_y256_bin, sizeof s1_y256_bin}, {"PAL1.BIN", pal_bin, sizeof pal_bin},
        {"FLR2.BIN", floor2_bin, sizeof floor2_bin}, {"PRP2.BIN", props2_bin, sizeof props2_bin},
        {"S20.BIN", s2_0_bin, sizeof s2_0_bin}, {"S21.BIN", s2_1_bin, sizeof s2_1_bin}, {"S22.BIN", s2_2_bin, sizeof s2_2_bin},
        {"S23.BIN", s2_3_bin, sizeof s2_3_bin}, {"S24.BIN", s2_4_bin, sizeof s2_4_bin}, {"S2Y.BIN", s2_y256_bin, sizeof s2_y256_bin},
        {"PAL2.BIN", pal2_bin, sizeof pal2_bin},
        {"FLR3.BIN", floor3_bin, sizeof floor3_bin}, {"PRP3.BIN", props3_bin, sizeof props3_bin},
        {"S30.BIN", s3_0_bin, sizeof s3_0_bin}, {"S31.BIN", s3_1_bin, sizeof s3_1_bin}, {"S32.BIN", s3_2_bin, sizeof s3_2_bin},
        {"S33.BIN", s3_3_bin, sizeof s3_3_bin}, {"S34.BIN", s3_4_bin, sizeof s3_4_bin}, {"S3Y.BIN", s3_y256_bin, sizeof s3_y256_bin},
        {"PAL3.BIN", pal3_bin, sizeof pal3_bin},
    };
    for (int i = 0; i < (int)(sizeof T / sizeof T[0]); i++)
        if (!strcmp(T[i].n, name)) { *size = T[i].sz; return (void *)T[i].p; }
    return 0;
}

/* ---------------------------------------------------------------- pad + frame helpers ---- */
static int fails;
static void chk(int cond, const char *name) {
    printf("%s %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) fails++;
}
static void pad_hold(unsigned short held) {
    unsigned short raw = (unsigned short)~held;
    pad_buff[0][0] = 0; pad_buff[0][1] = 4;          /* stat 0, digital pad type 4 */
    memcpy(pad_buff[0] + 2, &raw, 2);
}
static void step(unsigned short held, int n) { pad_hold(held); while (n-- > 0) game_frame(); }
static void press(unsigned short b) { step(b, 2); step(0, 2); }

/* back to a fresh title screen, then walk the front end the way a player does: title -> menu -> START ->
 * SELECT CHARACTER -> SELECT NUMBER -> SELECT SPEED -> stage card -> 3-2-1. */
static void to_title(void) { reset_level(); state = ST_TITLE; timer = 0; step(0, 2); }
static void to_menu(void) { to_title(); press(PAD_START); }
static void to_select(void) { to_menu(); press(PAD_START); }
static void to_number(void) { to_select(); press(PAD_START); }
static void to_speed(void) { to_number(); press(PAD_START); }
static void begin(int ch, int spd) {
    to_select();
    for (int i = 0; i < 6 && character != ch; i++) press(PAD_RIGHT);
    press(PAD_START);                                  /* character -> number */
    press(PAD_START);                                  /* number -> speed */
    if (speed_sel != spd) press(PAD_RIGHT);
    press(PAD_START);                                  /* speed -> stage card */
    press(PAD_START);                                  /* stage card -> countdown */
    step(0, 190);
}
/* hold the given buttons and play until the run ends; returns the frames played */
static int play(unsigned short held, int max) {
    int f = 0;
    while (f < max && state != ST_RESULT && state != ST_FAIL) { step(held, 1); f++; }
    return f;
}
static int all_flat(void) {
    for (int i = 0; i < ndom; i++) if (dom[i].state != 2) return 0;
    return 1;
}
/* hold the buttons and play until the run fails; returns the frames played */
static int play_until_fail(unsigned short held, int max) {
    int f = 0;
    while (f < max && state != ST_FAIL) { step(held, 1); f++; }
    return f;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    domino2_build_assets();
    host_cd_file = host_cd_asset;
    game_init();

    /* ---- 1. boot: the title screen ---- */
    step(0, 10);
    chk(state == ST_TITLE, "the game boots to the title screen");
    chk(nchar == 5, "all five characters load from the character file");
    chk(host_ot_prims > 0, "the renderer emits primitives on the host");
    chk(frame_no > 0 && nui == 0, "the 2D tile queue is emptied every frame");

    /* ---- 2. title -> menu -> OPTION ---- */
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "any button on the title opens the menu on START");
    press(PAD_TRIANGLE);
    chk(state == ST_TITLE, "TRIANGLE on the menu goes back to the title");
    press(PAD_START);
    press(PAD_DOWN);
    chk(menu_i == 2, "DOWN on the menu moves to OPTION");
    press(PAD_DOWN);
    chk(menu_i == 0, "DOWN on the menu wraps back to START");
    press(PAD_DOWN);
    press(PAD_START);
    chk(state == ST_OPTIONS && opt_i == 0, "START on OPTION opens the OPTION screen");
    press(PAD_DOWN);
    chk(opt_i == 1, "DOWN moves through the OPTION rows");
    press(PAD_CROSS);
    chk(state == ST_RANKING, "X on SCORE RANKING opens the ranking screen");
    step(0, 14); press(PAD_START);
    chk(state == ST_OPTIONS, "any button leaves the ranking screen");
    press(PAD_DOWN);
    press(PAD_CROSS);
    chk(state == ST_HOWTO && howto_page == 0, "X on CONTROLS opens the controls pages");
    step(0, 14); press(PAD_CROSS);
    chk(howto_page == 1, "X flips to the second controls page");
    step(0, 14); press(PAD_START);
    chk(state == ST_OPTIONS, "START leaves the controls pages");
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "START on OPTION returns to the menu with START selected");

    /* ---- 3. SELECT CHARACTER ---- */
    to_select();
    chk(state == ST_SELECT, "START on the menu opens SELECT CHARACTER");
    chk(camy == py + SEL_H, "the select screen frames the real 3D character on the mat");
    press(PAD_RIGHT);
    chk(character == 1, "right picks the next character");
    press(PAD_LEFT);
    chk(character == 0, "left picks the previous character");
    press(PAD_LEFT);
    chk(character == 4, "left from the first character wraps to the fifth");
    press(PAD_RIGHT);
    chk(character == 0, "right from the fifth wraps back to the first");
    {
        int meshes = 1, anims = 1, names = 1;
        for (int c = 0; c < 5; c++) {
            for (int i = 0; i < 6 && character != c; i++) press(PAD_RIGHT);
            step(0, 2);
            if (charO[c].h->nv != CH_NV[c]) meshes = 0;
            if (nclip < 1 || clipnv[0] != 90) anims = 0;
            if (CNAME[c][0] == 0) names = 0;
        }
        chk(meshes, "each character selects its own real mesh");
        chk(anims, "each character loads its own animation file");
        chk(names, "each character has a name for the select screen");
    }
    for (int i = 0; i < 6 && character != 0; i++) press(PAD_RIGHT);
    press(PAD_TRIANGLE);
    chk(state == ST_MENU, "TRIANGLE on SELECT CHARACTER goes back to the menu");

    /* ---- 4. SELECT NUMBER ---- */
    to_number();
    chk(state == ST_NUMBER, "START on the character opens SELECT NUMBER");
    chk(dot_top == 2 && dot_bot == 5 && dot_sel == 0, "SELECT NUMBER starts on the original's 2 and 5, top half picked");
    press(PAD_RIGHT);
    chk(dot_top == 3, "right adds a pip to the picked half");
    press(PAD_DOWN);
    chk(dot_sel == 1, "DOWN picks the bottom half");
    press(PAD_RIGHT);
    chk(dot_bot == 6, "right adds a pip to the bottom half");
    press(PAD_LEFT);
    chk(dot_bot == 5, "left takes a pip away");
    press(PAD_LEFT); press(PAD_LEFT); press(PAD_LEFT); press(PAD_LEFT); press(PAD_LEFT);
    chk(dot_bot == 0, "the pip count stops at zero");
    press(PAD_LEFT);
    chk(dot_bot == 9, "left from zero wraps to nine");
    press(PAD_TRIANGLE);
    chk(state == ST_SELECT, "TRIANGLE on SELECT NUMBER goes back to the character");

    /* ---- 5. SELECT SPEED ---- */
    begin(0, 0);
    chk(state == ST_RUN && speed_sel == 0, "the SLOW selection reaches the run through the stage card and 3-2-1");
    chk(supply == 88, "the run starts with the original's 88 dominoes");
    chk(py == py && ndom == 0 && chain_on == 0, "a fresh run has no dominoes laid and the chain idle");
    to_speed();
    chk(state == ST_SPEED, "START on the number opens SELECT SPEED");
    press(PAD_RIGHT);
    chk(speed_sel == 1, "right switches the speed screen to FAST");
    press(PAD_LEFT);
    chk(speed_sel == 0, "and left back to SLOW");
    press(PAD_CROSS);
    chk(state == ST_CARD, "X on the speed screen opens the stage card");
    press(PAD_TRIANGLE);
    chk(state == ST_SPEED, "TRIANGLE on the stage card goes back to SELECT SPEED");

    /* ---- 6. a full lap at SLOW: lay the whole way with SQUARE, the chain follows, the goal is reached ---- */
    int slow_frames;
    begin(0, 0);
    slow_frames = play(PAD_SQUARE, 4000);
    chk(state == ST_RESULT, "a full lap laying with any face button (SQUARE) reaches STAGE CLEAR");
    chk(ndom > 200 && ndom <= MAXD, "the lap lays a full line of dominoes");
    chk(score > 0 && best >= score, "the lap scores points and the best score follows");
    chk(tricks == 0, "a straight run fires no gadgets");
    chk(supply > 0, "the boxes on the line keep him in dominoes to the end");
    { int taken = 0; for (int i = 0; i < NBOX; i++) if (boxes[i].taken) taken++;
      chk(taken == NBOX, "every domino box on the line is picked up on the way round"); }
    step(0, 30);
    chk(all_flat(), "every domino of the line finishes flat behind the chain");
    chk(chain_i == ndom - 1, "the chain reaches the last domino laid");
    chk(grand == score, "the final score is kept for the ranking screen");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_CARD && stage == 1, "START on the results opens the stage 2 card");

    /* ---- 7. FAST gets round in fewer frames, and also clears ---- */
    {
        int fast_frames;
        begin(0, 1);
        chk(state == ST_RUN && speed_sel == 1, "the FAST selection reaches the run");
        fast_frames = play(PAD_CIRCLE, 4000);
        chk(state == ST_RESULT, "a full lap at FAST also reaches STAGE CLEAR");
        chk(fast_frames < slow_frames, "FAST finishes in fewer frames than SLOW");
    }

    /* ---- 8. pause ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);
    press(PAD_START);
    chk(state == ST_PAUSE, "START during the run pauses the game");
    { int ps = ps16; step(0, 10); chk(ps16 == ps, "nothing moves while paused"); }
    press(PAD_START);
    chk(state == ST_RUN, "START again resumes the run");
    press(PAD_START);
    press(PAD_SELECT);
    chk(state == ST_TITLE, "SELECT on the pause screen returns to the title");

    /* ---- 9. a gap stops the chain ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);                       /* lay a few */
    step(0, 25);                               /* run on without laying */
    play_until_fail(PAD_CROSS, 600);           /* then lay again, far from the last domino */
    chk(state == ST_FAIL && fail_reason == 2, "a gap in the line stops the chain and fails the run");

    /* ---- 10. stopping the laying fails the run, and so does running out ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);
    play_until_fail(0, 600);
    chk(state == ST_FAIL && fail_reason == 4, "the chain reaching the end of the line stops the run");
    begin(0, 0);
    step(PAD_CROSS, 30);
    /* hold the counter at zero: the boxes on the course would otherwise refill it on the way */
    { int f = 0; while (f < 600 && state != ST_FAIL) { supply = 0; step(0, 1); f++; } }
    chk(state == ST_FAIL && fail_reason == 3, "with no dominoes left the run fails as out of dominoes");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_TITLE, "START on the fail screen returns to the title");

    /* ---- 11. the chain reaching a runner who stopped just ahead is "caught" ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);
    { int f = 0; while (f < 600 && state != ST_FAIL) { supply = 0; ps16 = (dom[ndom - 1].s + 60) << 4; step(0, 1); f++; } }
    chk(state == ST_FAIL && fail_reason == 1, "the chain catching the runner fails as caught");

    /* ---- 12. trick pads arm a gadget and the chain fires it ---- */
    begin(0, 0);
    {
        int f = 0, armed = 0, fired = 0;
        while (f < 900 && state != ST_RESULT && state != ST_FAIL) {
            unsigned short held = PAD_CROSS;
            if (plat < 194) held |= PAD_LEFT; else if (plat > 206) held |= PAD_RIGHT;
            step(held, 1); f++;
            if (gad[0].armed) armed = 1;
            if (gad[0].fired) { fired = 1; break; }
        }
        chk(armed, "driving over a trick pad arms its gadget");
        chk(fired && tricks >= 1, "the chain over the pad fires the gadget and scores it");
    }

    /* ---- 13. stage 1 leads into stage 2, stage 2 into stage 3, and stage 3 back to the title ---- */
    {
        int t1, t2, maxy = 0, f = 0;
        begin(0, 0);
        play(PAD_CROSS, 4000);
        chk(state == ST_RESULT && stage == 0, "stage 1 ends on the STAGE CLEAR screen");
        t1 = score;
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 1, "START on the stage 1 results opens the stage 2 card");
        chk(total == t1 && t1 > 0, "the stage 1 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "SNACK AND CANDY SHOP") == 0, "the stage 2 card shows the snack and candy shop");
        chk(strcmp(STAGES[stage].blurb1, STAGES[0].blurb1) != 0, "the stage 2 card has its own text");
        chk(STAGES[stage].len > STAGES[0].len, "the stage 2 course is longer than stage 1");
        press(PAD_START);
        chk(state == ST_COUNT, "the stage 2 card starts the countdown");
        step(0, 190);
        chk(state == ST_RUN && dom[0].y >= 0, "stage 2 reaches the run");
        f = 0;
        while (f < 6000 && state != ST_RESULT && state != ST_FAIL) {
            step(PAD_CROSS, 1); f++;
            if (py > maxy) maxy = py;
        }
        chk(state == ST_RESULT && stage == 1, "a full lap of stage 2 reaches STAGE CLEAR");
        step(0, 40);
        chk(maxy >= 1100, "the stage 2 runner climbs the ramps up to the top shelf");
        chk(ndom >= 340, "stage 2 takes a full line of dominoes round the long course");
        chk(all_flat(), "the stage 2 chain knocks down every domino");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 2 adds both stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 2, "START on the stage 2 results opens the stage 3 card");
        chk(total == t2, "the stage 2 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "GRANDPA'S IN THE HOUSE") == 0, "the stage 3 card shows grandpa's house");
        chk(strcmp(STAGES[stage].blurb1, STAGES[1].blurb1) != 0, "the stage 3 card has its own text");
        chk(STAGES[stage].len > STAGES[1].len, "the stage 3 course is longer than stage 2");
        chk(nprop == 296, "stage 3 loads all 296 of its own props from O03.TMD");
        press(PAD_START);
        chk(state == ST_COUNT, "the stage 3 card starts the countdown");
        step(0, 190);
        chk(state == ST_RUN, "stage 3 reaches the run");
        maxy = 0; f = 0;
        while (f < 7000 && state != ST_RESULT && state != ST_FAIL) {
            step(PAD_CROSS, 1); f++;
            if (py > maxy) maxy = py;
        }
        chk(state == ST_RESULT && stage == 2, "a full lap of stage 3 reaches ALL STAGES CLEAR");
        step(0, 40);
        chk(maxy >= 190, "the stage 3 runner climbs the stairs to the raised room floor");
        chk(ndom >= 380, "stage 3 takes a full line of dominoes round its course");
        chk(all_flat(), "the stage 3 chain knocks down every domino");
        chk(tricks >= 1, "stage 3 fires at least one of its own gadgets on a straight run");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 3 adds all three stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_TITLE && grand == t2 && total == 0, "START on the final results keeps the total for the ranking and returns to the title");
    }

    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
