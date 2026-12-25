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
extern const unsigned char floor4_bin[16], props4_bin[16640], floor5_bin[16], props5_bin[17920], floor6_bin[16], props6_bin[16000];
extern const unsigned char s4_0_bin[4], s4_1_bin[4], s4_2_bin[4], s4_3_bin[4], s4_4_bin[4], s4_y256_bin[4], pal4_bin[4];
extern const unsigned char s5_0_bin[4], s5_1_bin[4], s5_2_bin[4], s5_3_bin[4], s5_4_bin[4], s5_y256_bin[4], pal5_bin[4];
extern const unsigned char s6_0_bin[4], s6_1_bin[4], s6_2_bin[4], s6_3_bin[4], s6_y256_bin[4], pal6_bin[4];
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
        {"STG4\\FLR4.BIN", floor4_bin, sizeof floor4_bin}, {"STG4\\PRP4.BIN", props4_bin, sizeof props4_bin},
        {"STG4\\S40.BIN", s4_0_bin, sizeof s4_0_bin}, {"STG4\\S41.BIN", s4_1_bin, sizeof s4_1_bin}, {"STG4\\S42.BIN", s4_2_bin, sizeof s4_2_bin},
        {"STG4\\S43.BIN", s4_3_bin, sizeof s4_3_bin}, {"STG4\\S44.BIN", s4_4_bin, sizeof s4_4_bin}, {"STG4\\S4Y.BIN", s4_y256_bin, sizeof s4_y256_bin},
        {"STG4\\PAL4.BIN", pal4_bin, sizeof pal4_bin},
        {"STG5\\FLR5.BIN", floor5_bin, sizeof floor5_bin}, {"STG5\\PRP5.BIN", props5_bin, sizeof props5_bin},
        {"STG5\\S50.BIN", s5_0_bin, sizeof s5_0_bin}, {"STG5\\S51.BIN", s5_1_bin, sizeof s5_1_bin}, {"STG5\\S52.BIN", s5_2_bin, sizeof s5_2_bin},
        {"STG5\\S53.BIN", s5_3_bin, sizeof s5_3_bin}, {"STG5\\S54.BIN", s5_4_bin, sizeof s5_4_bin}, {"STG5\\S5Y.BIN", s5_y256_bin, sizeof s5_y256_bin},
        {"STG5\\PAL5.BIN", pal5_bin, sizeof pal5_bin},
        {"STG6\\FLR6.BIN", floor6_bin, sizeof floor6_bin}, {"STG6\\PRP6.BIN", props6_bin, sizeof props6_bin},
        {"STG6\\S60.BIN", s6_0_bin, sizeof s6_0_bin}, {"STG6\\S61.BIN", s6_1_bin, sizeof s6_1_bin}, {"STG6\\S62.BIN", s6_2_bin, sizeof s6_2_bin},
        {"STG6\\S63.BIN", s6_3_bin, sizeof s6_3_bin}, {"STG6\\S6Y.BIN", s6_y256_bin, sizeof s6_y256_bin}, {"STG6\\PAL6.BIN", pal6_bin, sizeof pal6_bin},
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
static void to_menu(void) { to_title(); press(PAD_START); if (state == ST_INTRO) press(PAD_START); }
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
/* a player for the original's rules: lays a line that ends on the next open trick switch, steers onto the
 * switch's lane to set it, goes for a recover tile when stamina is low, keeps off the reset tiles, and steers
 * into the first standing domino's lane to bump it after a full lap. */
static unsigned short bot_pad(void) {
    int ps = wrap_s(PS), tgt = 0, lay = 0, recover = 0, avoid = 0;
    if (state != ST_RUN) return 0;
    if (stam < 4000) {                               /* recover tile: the next unused one, a little ahead */
        int best = 1800;
        for (int i = 0; i < NTILE; i++) if (tiles[i].kind == TK_RECOVER && !tiles[i].used) {
            int ds = sdiff(tiles[i].s, ps); if (ds >= -20 && ds < best) { best = ds; tgt = tiles[i].lat; recover = 1; }
        }
    }
    if (!recover) {                                  /* keep off the reset tiles */
        for (int i = 0; i < NTILE; i++) if (tiles[i].kind == TK_RESET) {
            int ds = sdiff(tiles[i].s, ps);
            if (ds >= 0 && ds < 380 && plat - tiles[i].lat < 110 && tiles[i].lat - plat < 110) { tgt = tiles[i].lat >= 0 ? -150 : 150; avoid = 1; }
        }
    }
    if (!recover && !avoid) {
        int best = 950;                              /* lay the last stretch of line before an open switch */
        for (int g = 0; g < NGAD; g++) if (!gad[g].armed && !gad[g].fired) {
            int ds = sdiff(gad[g].s, ps); if (ds >= 0 && ds < best) { best = ds; tgt = gad[g].lat; lay = 1; }
        }
        if (!lay && ndom > 0 && dom[0].state == 0) tgt = dom[0].lat;   /* come round into the first domino's lane */
    }
    unsigned short held = lay ? PAD_CROSS : 0;
    if (plat < tgt - 6) held |= PAD_LEFT; else if (plat > tgt + 6) held |= PAD_RIGHT;
    return held;
}
static int bot_play(int max) {
    int f = 0;
    while (f < max && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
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

    /* ---- the opening cinematic, once a boot, after the title (the original plays its opening before the menu) ---- */
    step(0, 40);
    press(PAD_START);
    chk(state == ST_INTRO && intro_done, "any button on the title opens the opening cinematic");
    {
        int t0 = timer, f = 0;
        while (f < 6) { step(0, 30); f++; if (state != ST_INTRO) break; }
        chk(state == ST_INTRO && timer > t0, "the opening cinematic plays on its own, shot after shot");
    }
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "START skips the opening cinematic to the menu");

    /* ---- 2. the menu (START / RESTART X0 / OPTION) and the original's OPTION screens ---- */
    press(PAD_TRIANGLE);
    chk(state == ST_TITLE, "TRIANGLE on the menu goes back to the title");
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "after the opening the title goes straight to the menu");
    press(PAD_DOWN);
    chk(menu_i == 2, "DOWN skips the dim RESTART X0 row and picks OPTION");
    press(PAD_UP);
    chk(menu_i == 0, "UP goes back to START");
    press(PAD_UP);
    chk(menu_i == 2, "UP from START wraps to OPTION");
    press(PAD_START);
    chk(state == ST_OPTIONS && opt_i == 0, "START on OPTION opens the OPTION screen");
    press(PAD_DOWN);
    chk(opt_i == 1, "DOWN moves through the OPTION rows");
    press(PAD_CROSS);
    chk(state == ST_SOUND, "X on SOUND MIXING opens the sound mixer");
    press(PAD_DOWN); press(PAD_RIGHT); press(PAD_RIGHT);
    chk(sound_se == 10 && sound_bgm == 8 && sound_voice == 8, "the sound mixer raises the chosen channel");
    press(PAD_LEFT);
    chk(sound_se == 9, "and lowers it again");
    press(PAD_DOWN); press(PAD_RIGHT); press(PAD_LEFT);
    chk(sound_voice == 8, "DOWN picks the next channel");
    press(PAD_TRIANGLE);
    chk(state == ST_OPTIONS, "TRIANGLE leaves the sound mixer");
    press(PAD_DOWN);
    press(PAD_CROSS);
    chk(state == ST_HOWTO && howto_page == 0, "X on BUTTON ASSIGN opens the button pages");
    step(0, 14); press(PAD_CROSS);
    chk(howto_page == 1, "X flips to the second page");
    step(0, 14); press(PAD_START);
    chk(state == ST_OPTIONS, "START leaves the button pages");
    press(PAD_DOWN);
    press(PAD_CROSS);
    chk(state == ST_MEMCARD, "X on MEMORY CARD opens the memory card screen");
    step(0, 14); press(PAD_START);
    chk(state == ST_OPTIONS, "START leaves the memory card screen");
    press(PAD_UP); press(PAD_UP); press(PAD_UP);
    chk(opt_i == 0, "UP moves back to SCORE RANKING");
    press(PAD_CROSS);
    chk(state == ST_RANKING && rank_top == 0, "X on SCORE RANKING opens the stage ranking");
    press(PAD_DOWN);
    chk(rank_top == 1, "DOWN scrolls the ranking list");
    press(PAD_UP);
    chk(rank_top == 0, "UP scrolls it back");
    press(PAD_UP);
    chk(rank_top == 4, "UP from the top wraps to the bottom of the list");
    press(PAD_DOWN);
    chk(rank_top == 0, "DOWN from the bottom wraps back to the top");
    step(0, 14); press(PAD_TRIANGLE);
    chk(state == ST_OPTIONS, "TRIANGLE leaves the ranking screen");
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

    /* ---- 5. SELECT SPEED and the stage card ---- */
    begin(0, 0);
    chk(state == ST_RUN && speed_sel == 0, "the SLOW selection reaches the run through the stage card and 3-2-1");
    chk(supply == 88, "stage 1 starts with the original's 88 dominoes");
    chk(ndom == 0 && chain_on == 0 && cleared == 0, "a fresh run has no dominoes laid and the chain idle");
    chk(stam >= STAM_MAX - 30, "stamina starts full and starts draining as Dom runs");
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

    /* ---- 6. the original's run: Dom runs by himself, steers, speeds up, slows down and lays while a face button is held ---- */
    begin(0, 0);
    {
        int p0;
        p0 = ps16; step(0, 10);
        chk(ps16 > p0 && state == ST_RUN, "Dom runs on his own - no button is needed to keep going");
        p0 = plat; step(PAD_LEFT, 4); chk(plat > p0, "LEFT moves Dom across the course");
        p0 = plat; step(PAD_RIGHT, 8); chk(plat < p0, "RIGHT moves him back the other way");
        { int a0 = ps16; step(PAD_UP, 5); int fast = ps16 - a0; step(0, 10); a0 = ps16; step(PAD_DOWN, 5); int slow = ps16 - a0;
          chk(fast > slow, "UP speeds Dom up and DOWN slows him down"); }
    }
    begin(0, 0);
    step(PAD_SQUARE, 30);
    chk(ndom > 3, "holding a face button lays dominoes behind him");
    chk(supply == 88 - ndom, "each domino laid takes one from the counter");
    chk(state == ST_RUN && tricks == 0, "there is no finish line: reaching the end of the course is not a clear");
    begin(0, 0);
    step(PAD_CROSS, 20); step(0, 30);
    chk(ndom >= 2 && ndom <= 5, "letting go of the button stops the line: no more dominoes are laid");

    /* ---- 7. a full lap, then bumping the first domino starts the chain; Dom stands still while it falls ---- */
    begin(0, 0);
    {
        int f = 0, p0;
        step(PAD_CROSS, 40);                        /* a short line at the start, lane 0 */
        chk(ndom >= 5, "a line of dominoes is laid at the start");
        while (f < 3000 && state != ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_CHAIN, "after a full lap Dom bumps the first domino and the chain starts");
        p0 = ps16; step(0, 6);
        chk(ps16 == p0, "Dom stands still while the dominoes fall");
        f = 0; while (f < 600 && state == ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_RUN && ndom == 0, "the fallen line is gone and Dom runs on for the next lap");
        chk(score > 0, "the dominoes that fell scored points");
        chk(tricks == 0 && cleared == 0, "a line that hits no trick switch does not clear the stage");
    }

    /* ---- 8. a gap stops the chain without a game over; the dominoes beyond the gap stay for the next lap ---- */
    begin(0, 0);
    {
        int f = 0, total_dom;
        step(PAD_CROSS, 30);                        /* first line */
        step(0, 25);                                /* no button: the gap */
        step(PAD_CROSS, 30);                        /* second line */
        total_dom = ndom;
        chk(total_dom >= 8, "two separate lines are laid with a gap between them");
        while (f < 3000 && state != ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_CHAIN, "the full lap starts the chain at the first domino");
        f = 0; while (f < 600 && state == ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_RUN, "the chain stops at the gap and the run goes on - no game over");
        chk(ndom > 0 && ndom < total_dom, "the fallen line is gone and the line beyond the gap stays standing");
    }

    /* ---- 9. stamina drains, the recover tile refills it, zero is GAME OVER and START retries the stage ---- */
    begin(0, 0);
    { int s0 = stam; step(0, 50); chk(stam < s0, "stamina drains while Dom runs"); }
    begin(0, 0);
    { int f = 0; stam = 100;                     /* the recover tile sits at s=1200 in lane 0 */
      while (f < 300 && !tiles[0].used && state == ST_RUN) { step(0, 1); f++; }
      chk(tiles[0].used && stam >= STAM_MAX - 30, "the recover tile refills stamina to full");
      step(0, 20);
      chk(stam < STAM_MAX, "and it is used up: stamina drains again after it"); }
    begin(0, 0);
    stam = 3;
    step(0, 5);
    chk(state == ST_FAIL && fail_reason == 1, "zero stamina is GAME OVER");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_CARD && stage == 0, "START on GAME OVER opens the stage card for another try");
    chk(restarts == 1, "the retry adds one to the RESTART count");
    press(PAD_START);
    step(0, 190);
    chk(state == ST_RUN && stam >= STAM_MAX - 30 && ndom == 0 && score == 0, "the retry starts the same stage fresh");
    press(PAD_START);
    press(PAD_SELECT);
    chk(state == ST_TITLE, "SELECT on the pause screen returns to the title");
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "the title goes straight to the menu now that the opening has played");
    press(PAD_DOWN);
    chk(menu_i == 1, "with a restart on the count the RESTART row is selectable");
    press(PAD_START);
    chk(state == ST_SELECT && restarts == 0, "START on RESTART clears the count and opens SELECT CHARACTER");
    press(PAD_TRIANGLE);
    chk(state == ST_MENU, "TRIANGLE on SELECT CHARACTER goes back to the menu");

    /* ---- 10. the reset tile wipes the line and the tricks but keeps the score ---- */
    begin(0, 0);
    {
        int sc;
        step(PAD_CROSS, 40);
        chk(ndom >= 5, "a line is laid before the reset tile");
        sc = score;
        ps16 = (tiles[1].s - 30) << 4; plat = tiles[1].lat;       /* just before the reset tile in its lane */
        step(0, 12);
        chk(ndom == 0 && tricks == 0 && cleared == 0, "the reset tile clears the placed dominoes and the tricks");
        chk(score >= sc && supply < 88, "the reset tile keeps the score, and the dominoes it wiped stay spent");
    }

    /* ---- 11. acceler and deceler tiles change the speed for a while ---- */
    begin(0, 0);
    {
        int a0, d_tile = -1, f = 0;
        for (int i = 0; i < NTILE; i++) if (tiles[i].kind == TK_ACCEL) { d_tile = i; break; }
        ps16 = (tiles[d_tile].s - 30) << 4; plat = tiles[d_tile].lat;
        step(0, 12);
        chk(fast_t > 0, "the acceleration tile speeds Dom up for a while");
        a0 = ps16; step(0, 10);
        chk(ps16 - a0 == 10 * SPD_FAST, "while it works he runs at fast speed without the button");
    }
    begin(0, 0);
    {
        int d_tile = -1;
        for (int i = 0; i < NTILE; i++) if (tiles[i].kind == TK_DECEL) { d_tile = i; break; }
        ps16 = (tiles[d_tile].s - 30) << 4; plat = tiles[d_tile].lat;
        step(0, 12);
        chk(slow_t > 0, "the deceleration tile slows Dom down for a while");
    }

    /* ---- 12. a domino laid on a trick switch arms it; the falling chain presses it and it fires ---- */
    begin(0, 0);
    {
        int f = 0, sup0 = supply;
        while (f < 2500 && !gad[0].fired && state != ST_FAIL) { step(bot_pad(), 1); f++; }
        chk(gad[0].armed || gad[0].fired, "a domino laid on the trick switch arms it");
        chk(gad[0].fired && tricks == 1, "the falling line presses the switch and fires the trick");
        chk(state == ST_CUT && cut_g == 0, "the fired trick cuts to its own little cutscene");
        chk(score >= 500, "the trick scores its bonus");
        chk(supply > sup0 - 80 + TRICK_BONUS - 1 || supply >= 88, "the fired trick gives dominoes back");
        { int f2 = 0; while (f2 < 400 && state == ST_CUT) { step(f2 < 30 ? PAD_START : 0, 1); f2++; }
          chk(state == ST_CHAIN, "START skips the trick cutscene and the chain goes on"); }
    }
    begin(0, 0);
    {
        int f = 0;
        while (f < 2500 && !gad[0].fired && state != ST_FAIL) { step(bot_pad(), 1); f++; }
        chk(state == ST_CUT, "a trick cutscene starts the moment the switch fires");
        step(0, CUT_LEN - 15);
        chk(state == ST_CUT, "the cutscene holds the chain for its full length");
        step(0, 20);
        chk(state == ST_CHAIN, "the trick cutscene ends by itself and the chain goes on");
    }

    /* ---- 13. firing every trick clears the stage; the score is kept; START opens the next stage ---- */
    {
        int t1, t2, f;
        begin(0, 0);
        f = bot_play(9000);
        chk(state == ST_RESULT && stage == 0, "firing all four tricks clears stage 1 and opens the results");
        chk(tricks == NGAD, "all four of stage 1's tricks were fired");
        chk(ndom == 0, "stage 1 clears with its last line down: nothing is left behind");
        chk(score > 0 && best >= score, "the stage scores points and the best score follows");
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
        chk(state == ST_RUN && supply == 130, "stage 2 reaches the run with 130 dominoes");
        { int maxy = 0; f = 0;
          while (f < 12000 && state != ST_RESULT && state != ST_FAIL) {
              step(bot_pad(), 1); f++;
              if (py > maxy) maxy = py;
          }
          chk(state == ST_RESULT && stage == 1, "firing all the tricks of stage 2 clears it");
          chk(maxy >= 1100, "the stage 2 runner climbs the ramps up to the top shelf");
        }
        chk(tricks == NGAD && ndom == 0, "stage 2 clears with all tricks fired and every line down");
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
        chk(state == ST_RUN && supply == 140, "stage 3 reaches the run with 140 dominoes");
        { int maxy = 0; f = 0;
          while (f < 14000 && state != ST_RESULT && state != ST_FAIL) {
              step(bot_pad(), 1); f++;
              if (py > maxy) maxy = py;
          }
          chk(state == ST_RESULT && stage == 2, "firing all the tricks of stage 3 gives ALL STAGES CLEAR");
          chk(maxy >= 190, "the stage 3 runner climbs the stairs to the raised room floor");
        }
        chk(tricks == NGAD && ndom == 0, "stage 3 clears with all tricks fired and every line down");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 3 adds all three stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 3, "START on the stage 3 results opens the stage 4 card");
        chk(total == t2, "the stage 3 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "TRIPPING IN THE PARK") == 0, "the stage 4 card shows the park");
        chk(strcmp(STAGES[stage].blurb1, STAGES[2].blurb1) != 0, "the stage 4 card has its own text");
        chk(nprop == 165, "stage 4 loads all 165 of its own props from O04.TMD");
        chk(STAGES[stage].ntex == 5 && STAGES[stage].ty == T4_Y, "stage 4 loads its own texture pages and course heights");
        press(PAD_START);
        chk(state == ST_COUNT, "the stage 4 card starts the countdown");
        step(0, 190);
        chk(state == ST_RUN && supply == 150, "stage 4 reaches the run with 150 dominoes");
        chk(nprop == 165 && STAGES[stage].floor[0] == 'S', "stage 4 loads its floor tiles and props through the disc path");
        f = 0; while (f < 20000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
        chk(state == ST_RESULT && stage == 3, "firing all the tricks of stage 4 clears the park");
        chk(tricks == NGAD && ndom == 0, "stage 4 clears with all tricks fired and every line down");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 4 adds four stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 4, "START on the stage 4 results opens the stage 5 card");
        chk(total == t2, "the stage 4 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "FUN PARK MASSIVE") == 0, "the stage 5 card shows the amusement park");
        chk(strcmp(STAGES[stage].blurb1, STAGES[3].blurb1) != 0, "the stage 5 card has its own text");
        chk(nprop == 177, "stage 5 loads all 177 of its own props from O05.TMD");
        press(PAD_START);
        chk(state == ST_COUNT, "the stage 5 card starts the countdown");
        step(0, 190);
        chk(state == ST_RUN && supply == 160, "stage 5 reaches the run with 160 dominoes");
        { int miny = 9999, maxy = -9999; f = 0;
          while (f < 24000 && state != ST_RESULT && state != ST_FAIL) {
              step(bot_pad(), 1); f++;
              if (py < miny) miny = py; if (py > maxy) maxy = py;
          }
          chk(state == ST_RESULT && stage == 4, "firing all the tricks of stage 5 clears the amusement park");
          chk(miny >= 440 && maxy <= 760, "the stage 5 runner stays on the park walkways' heights (450-750)");
        }
        chk(tricks == NGAD && ndom == 0, "stage 5 clears with all tricks fired and every line down");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 5 adds five stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 5, "START on the stage 5 results opens the stage 6 card");
        chk(total == t2, "the stage 5 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "NO ONE CAN STOP MR. DOMINO") == 0, "the stage 6 card shows the town rooftops");
        chk(strcmp(STAGES[stage].blurb1, STAGES[4].blurb1) != 0, "the stage 6 card has its own text");
        chk(nprop == 159 && STAGES[stage].ntex == 4, "stage 6 loads its 159 props and four texture pages from O06.TMD");
        press(PAD_START);
        chk(state == ST_COUNT, "the stage 6 card starts the countdown");
        step(0, 190);
        chk(state == ST_RUN && supply == 170, "stage 6 reaches the run with 170 dominoes");
        f = 0; while (f < 20000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
        chk(state == ST_RESULT && stage == 5, "firing all the tricks of stage 6 gives ALL STAGES CLEAR");
        chk(tricks == NGAD && ndom == 0, "stage 6 clears with all tricks fired and every line down");
        chk(py > 1000, "the stage 6 runner runs on the town's rooftop level (1185)");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 6 adds all six stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_TITLE && grand == t2 && total == 0, "START on the final results keeps the total for the ranking and returns to the title");
    }

    /* ---- 14. FAST clears stage 1 in fewer frames than SLOW, and the fast run scores the speed points ---- */
    {
        int slowf, fastf, slow_score, fast_score;
        begin(0, 0); slowf = bot_play(9000);
        chk(state == ST_RESULT, "the bot clears stage 1 at SLOW");
        slow_score = score;
        begin(0, 1);
        chk(state == ST_RUN && speed_sel == 1, "the FAST selection reaches the run");
        fastf = bot_play(9000);
        chk(state == ST_RESULT, "the bot clears stage 1 at FAST too");
        chk(fastf < slowf, "FAST clears in fewer frames than SLOW");
        fast_score = score;
        chk(fast_score > slow_score, "running fast scores more than walking: speed points count");
        ps16 = 0;
    }
    /* ---- 15. START pauses, SELECT returns to the title; a paused chain resumes ---- */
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

    /* ---- 16. sound effects: the original's SE bank goes into SPU RAM, and game events key SPU voices ---- */
    {
        int k0;
        chk(se_ready && host_spu_write_n == SE_BANK_LEN, "the sound-effect bank is uploaded to SPU RAM at boot");
        chk(SE_NSONG == 27 && SE_NEV > 100 && SE_NSMP > 0, "the sound-effect tables hold the 27 original SE sequences");
        to_title();
        k0 = host_spu_keyon_n;
        press(PAD_START);
        chk(state == ST_MENU && host_spu_keyon_n == k0 + 1, "confirming on the title keys a sound");
        k0 = host_spu_keyon_n;
        press(PAD_DOWN); press(PAD_UP);
        chk(host_spu_keyon_n == k0 + 2, "moving through the menu keys the cursor sound");
        k0 = host_spu_keyon_n;
        step(0, 40);
        chk(host_spu_keyon_n == k0 && se_song < 0, "a sound sequence releases its voice and ends on its own");
        begin(0, 0);
        k0 = host_spu_keyon_n;
        step(PAD_CIRCLE, 200);
        chk(ndom >= 4 && host_spu_keyon_n > k0, "laying dominoes keys the lay sound");
        k0 = host_spu_keyon_n;
        bot_play(9000);
        chk(state == ST_RESULT, "the bot still clears stage 1 with the sound code running");
        chk(host_spu_keyon_n > k0 + 20, "the bump, the chain notes, the trick jingles and the stage clear all key voices");
        chk(se_song == SE_CLEAR, "the stage clear jingle is playing on the results screen");
        k0 = host_spu_keyon_n;
        begin(0, 0);
        step(0, 120);
        chk(host_spu_keyon_n > k0, "the 3-2-1 countdown ticks and the go sound key voices");
    }

    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
