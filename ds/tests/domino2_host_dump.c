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
/* hold the d-pad toward a lane until Dom is in it (the lane clamp can push him off a hard-set lat) */
static unsigned short steer_to(int lat) {
    unsigned short h = 0;
    if (plat < lat - 6) h |= PAD_LEFT; else if (plat > lat + 6) h |= PAD_RIGHT;
    return h;
}

/* back to a fresh title screen, then walk the front end the way a player does: title -> menu -> START ->
 * SELECT CHARACTER -> SELECT NUMBER -> SELECT SPEED -> stage card -> 3-2-1. */
static void to_title(void) { reset_level(); state = ST_TITLE; timer = 0; step(0, 2); }
static void to_menu(void) { to_title(); press(PAD_START); if (state == ST_INTRO) press(PAD_START); }
static void to_select(void) { to_menu(); press(PAD_START); }
static void to_options(void) { to_menu(); for (int i = 0; i < 6 && menu_kind(menu_i) != 3; i++) press(PAD_DOWN); press(PAD_START); }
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
/* another stage's data in the same run (stage 2 carries all five tile kinds; stage 1's tiles are its decoded original ones) */
static void stage_data(int n) { load_stage(n); reset_level(); }
/* a player for the original's rules: lays a line that ends on the next open trick switch, steers onto the
 * switch's lane to set it, goes for a recover tile when stamina is low, keeps off the reset tiles, and steers
 * into the first standing domino's lane to bump it after a full lap. */
static unsigned short bot_pad(void) {
    int ps = wrap_s(PS), tgt = 0, lay = 0, recover = 0, avoid = 0;
    if (state != ST_RUN) return 0;
    if (stam < 4000) {                               /* recover tile: the next unused one, a little ahead */
        int best = 1800;
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_RECOVER && !tiles[i].used) {
            int ds = sdiff(tiles[i].s, ps); if (ds >= -20 && ds < best) { best = ds; tgt = tiles[i].lat; recover = 1; }
        }
    }
    if (!recover) {                                  /* keep off the reset tiles */
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_RESET) {
            int ds = sdiff(tiles[i].s, ps);
            if (ds >= 0 && ds < 380 && plat - tiles[i].lat < 110 && tiles[i].lat - plat < 110) { tgt = tiles[i].lat >= 0 ? -150 : 150; avoid = 1; }
        }
    }
    if (!recover && !avoid) {
        int best = 950;                              /* lay the last stretch of line before an open switch */
        for (int g = 0; g < STAGES[stage].ngad; g++) if (!gad[g].armed && !gad[g].fired) {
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
    chk(rank_top == 8, "UP from the top wraps to the bottom of the list (11 entries, 3 rows)");
    press(PAD_DOWN);
    chk(rank_top == 0, "DOWN from the bottom wraps back to the top");
    press(PAD_RIGHT);
    chk(rank_stage == 1 && rank_top == 0, "RIGHT switches the ranking to stage 2");
    press(PAD_LEFT);
    chk(rank_stage == 0 && rank_top == 0, "LEFT switches it back to stage 1");
    step(0, 14); press(PAD_TRIANGLE);
    chk(state == ST_OPTIONS, "TRIANGLE leaves the ranking screen");
    press(PAD_UP);
    chk(opt_i == 4, "UP from SCORE RANKING wraps to the new OPENING row");
    press(PAD_CROSS);
    chk(state == ST_INTRO && timer < 20, "X on OPENING replays the opening cinema");
    step(0, 12); press(PAD_START);
    chk(state == ST_OPTIONS && opt_i == 4, "skipping the opening from OPTION goes back to OPTION");
    press(PAD_CROSS);
    chk(state == ST_INTRO, "OPENING can be replayed again after the first viewing");
    step(0, INTRO_LEN + 4);
    chk(state == ST_OPTIONS && opt_i == 4, "the opening returns to OPTION when it runs out");
    press(PAD_DOWN);
    chk(opt_i == 0, "DOWN from OPENING wraps back to SCORE RANKING");
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "START on OPTION returns to the menu with START selected");

    /* ---- 3. SELECT CHARACTER: only Mr. and Miss Domino start unlocked; LEFT/RIGHT skip the locked three ---- */
    to_select();
    chk(state == ST_SELECT, "START on the menu opens SELECT CHARACTER");
    chk(camy == py + SEL_H, "the select screen frames the real 3D character on the mat");
    chk(unlocked[0] && unlocked[1] && !unlocked[2] && !unlocked[3] && !unlocked[4], "only Mr. and Miss Domino start unlocked");
    press(PAD_RIGHT);
    chk(character == 1, "right picks the next unlocked character");
    press(PAD_RIGHT);
    chk(character == 0, "locked characters are skipped: right from Miss Domino wraps to Mr. Domino");
    press(PAD_LEFT);
    chk(character == 1, "left from Mr. Domino picks Miss Domino");
    press(PAD_LEFT);
    chk(character == 0, "left skips the locked characters back to Mr. Domino");
    unlocked[2] = unlocked[3] = unlocked[4] = 1;       /* unlock the other three for the mesh and play tests */
    press(PAD_RIGHT);
    chk(character == 1, "with all five unlocked right picks the next character");
    press(PAD_RIGHT);
    chk(character == 2, "and the next one is Bruce");
    press(PAD_LEFT);
    chk(character == 1, "left goes back");
    press(PAD_LEFT);
    chk(character == 0, "back on Mr. Domino");
    press(PAD_LEFT);
    chk(character == 4, "left from the first character wraps to the fifth now that it is unlocked");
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
    plat = -300; step(0, 50);                       /* the real stage 1 has a drag tile on the centre lane just past the start: run off it */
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
    plat = -300; step(0, 50);
    step(PAD_SQUARE, 30);
    chk(ndom > 3, "holding a face button lays dominoes behind him");
    chk(supply == 88 - ndom, "each domino laid takes one from the counter");
    chk(state == ST_RUN && tricks == 0, "there is no finish line: reaching the end of the course is not a clear");
    begin(0, 0);
    plat = -300; step(0, 50);
    step(PAD_CROSS, 20); step(0, 30);
    chk(ndom >= 2 && ndom <= 5, "letting go of the button stops the line: no more dominoes are laid");

    /* ---- 7. a full lap, then bumping the first domino starts the chain; Dom stands still while it falls ---- */
    begin(0, 0);
    plat = -300; step(0, 50);
    {
        int f = 0, p0;
        step(PAD_CROSS, 40);                        /* a short line at the start, clear lane */
        chk(ndom >= 5, "a line of dominoes is laid at the start");
        while (f < 3000 && state != ST_CHAIN) { step(ndom > 0 && dom[0].state == 0 ? steer_to(dom[0].lat) : 0, 1); f++; }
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
    { int f = 0; stam = 100;                     /* start just before the recover tile in its own lane */
      stage_data(1);
      ps16 = (tiles[0].s - 30) << 4; plat = tiles[0].lat;
      while (f < 60 && !tiles[0].used && state == ST_RUN) { step(0, 1); f++; }
      chk(tiles[0].used && stam >= STAM_MAX - 30, "the recover tile refills stamina to full");
      step(0, 20);
      chk(stam < STAM_MAX, "and it is used up: stamina drains again after it");
      stage_data(0); }
    begin(0, 0);
    stam = 3;
    step(0, 5);
    chk(state == ST_FAIL && fail_reason == 1, "zero stamina is GAME OVER");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_CARD && stage == 0, "START on GAME OVER opens the stage card for another try");
    chk(continues == 2, "the retry spends one of the three continues");
    press(PAD_START);
    step(0, 190);
    chk(state == ST_RUN && stam >= STAM_MAX - 30 && ndom == 0 && score == 0, "the retry starts the same stage fresh");
    press(PAD_START);
    press(PAD_SELECT);
    chk(state == ST_TITLE, "SELECT on the pause screen returns to the title");
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "the title goes straight to the menu now that the opening has played");
    press(PAD_DOWN);
    chk(menu_i == 1, "with continues left the RESTART row is selectable");
    press(PAD_START);
    chk(state == ST_SELECT && continues == 2, "START on RESTART opens SELECT CHARACTER and keeps the continues");
    press(PAD_TRIANGLE);
    chk(state == ST_MENU, "TRIANGLE on SELECT CHARACTER goes back to the menu");

    /* ---- 10. the reset tile wipes the line and the tricks but keeps the score ---- */
    begin(0, 0);
    {
        int sc;
        stage_data(1);
        step(PAD_CROSS, 40);
        chk(ndom >= 5, "a line is laid before the reset tile");
        sc = score;
        { int rt = 0; for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_RESET) { rt = i; break; }
          ps16 = (tiles[rt].s - 30) << 4; plat = tiles[rt].lat; }   /* just before the reset tile in its lane */
        step(0, 12);
        chk(ndom == 0 && tricks == 0 && cleared == 0, "the reset tile clears the placed dominoes and the tricks");
        chk(score >= sc && supply < STAGES[stage].supply0, "the reset tile keeps the score, and the dominoes it wiped stay spent");
        stage_data(0);
    }

    /* ---- 11. acceler and deceler tiles change the speed for a while ---- */
    begin(0, 0);
    drag_t = drag_hold = 0;                         /* the drag tile at the start lane is not part of this check */
    {
        int a0, d_tile = -1, f = 0;
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_ACCEL) { d_tile = i; break; }
        ps16 = (tiles[d_tile].s - 30) << 4; plat = tiles[d_tile].lat;
        step(0, 12);
        chk(fast_t > 0, "the acceleration tile speeds Dom up for a while");
        a0 = ps16; step(0, 10);
        chk(ps16 - a0 == 10 * SPD_FAST, "while it works he runs at fast speed without the button");
    }
    begin(0, 0);
    {
        int d_tile = -1;
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_DECEL) { d_tile = i; break; }
        ps16 = (tiles[d_tile].s - 30) << 4; plat = tiles[d_tile].lat;
        for (int f = 0; f < 12 && slow_t == 0; f++) step(steer_to(tiles[d_tile].lat), 1);
        chk(slow_t > 0, "the deceleration tile slows Dom down for a while");
    }

    /* ---- 11b. the real stage 1 tile list: all 30 board cells with their decoded kinds ---- */
    begin(0, 0);
    {
        int n1 = 0, n2 = 0, n3 = 0, n14 = 0, n15 = 0;
        for (int i = 0; i < STAGES[stage].ntile; i++) {
            if (tiles[i].kind == TK_ACCEL) n1++; else if (tiles[i].kind == TK_DECEL) n2++;
            else if (tiles[i].kind == TK_STALL) n3++; else if (tiles[i].kind == TK_DRAG) n14++;
            else if (tiles[i].kind == TK_GOAL) n15++;
        }
        chk(STAGES[stage].ntile == 12, "stage 1 holds 12 floor tiles");
        chk(n1 == 2 && n2 == 2 && n3 == 1 && n14 == 1 && n15 == 1, "the 12 tiles: 2 accel, 2 decel, 1 stall, 1 drag, 1 goal");
    }
    begin(0, 0);
    {                                               /* drag tile: 30% speed for a moment, then normal */
        int d_tile = -1, f = 0, a0;
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_DRAG) { d_tile = i; break; }
        ps16 = (tiles[d_tile].s - 30) << 4; plat = tiles[d_tile].lat;
        while (f < 20 && drag_t == 0 && state == ST_RUN) { step(0, 1); f++; }
        chk(drag_t > 0, "the drag tile slows Dom down for a moment");
        a0 = ps16; step(0, 10);
        chk(ps16 - a0 < 10 * SPD_SLOW && ps16 - a0 > 10 * SPD_SLOW * 25 / 100, "while dragged he runs at about 30% of the speed");
        step(0, 60);
        chk(drag_t == 0, "the drag wears off");
    }
    begin(0, 0);
    {                                               /* stall tile: stands still for 50 frames, then runs on; the line stays */
        int s_tile = -1, f = 0;
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_STALL) { s_tile = i; break; }
        ps16 = (tiles[s_tile].s - 40) << 4; plat = tiles[s_tile].lat;
        while (f < 30 && stall_t == 0 && state == ST_RUN) { step(steer_to(tiles[s_tile].lat), 1); f++; }
        chk(stall_t > 0, "the stall tile stops Dom");
        { int p0 = ps16; step(0, 20); chk(ps16 == p0, "he stands still while stalled"); }
        step(0, 50);
        { int p0 = ps16; step(0, 5); chk(ps16 > p0, "then he runs on at normal speed"); }
    }
    begin(0, 0);
    { int g = -1; for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_GOAL) { g = i; break; }
      chk(g >= 0, "stage 1 has a goal (lap end) marker tile");
      if (g >= 0) {
          int p0, sc0 = score, tr0 = tricks;
          ps16 = (tiles[g].s - 30) << 4; plat = tiles[g].lat;
          step(0, 12);
          p0 = ps16; step(0, 5);
          chk(ps16 > p0, "a goal tile is a marker only: he runs across it");
          chk(score >= sc0 && tricks == tr0 && state == ST_RUN, "a goal tile keeps the run, the score and the tricks");
      } }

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
        chk(state == ST_RESULT && stage == 0, "firing all five tricks clears stage 1 and opens the results");
        chk(tricks == STAGES[0].ngad && req_done == STAGES[0].need, "all five of stage 1's required tricks were fired");
        chk(ndom == 0, "stage 1 clears with its last line down: nothing is left behind");
        chk(score > 0 && best >= score, "the stage scores points and the best score follows");
        t1 = score;
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 1, "START on the stage 1 results opens the stage 2 card");
        chk(total == t1 && t1 > 0, "the stage 1 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "ICW ARENA") == 0, "the stage 2 card shows the ICW Arena");
        chk(strcmp(STAGES[stage].blurb1, STAGES[0].blurb1) != 0, "the stage 2 card has its own text");
        chk(STAGES[stage].len != STAGES[0].len, "the stage 2 course is its own lap");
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
          chk(maxy < 60, "the ICW arena lap runs flat on the arena floor");
        }
        chk(req_done == STAGES[1].need && ndom == 0, "stage 2 clears with all seven tricks fired and every line down");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 2 adds both stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 2, "START on the stage 2 results opens the stage 3 card");
        chk(total == t2, "the stage 2 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "THE GALLERIA MALL") == 0, "the stage 3 card shows the Galleria Mall");
        chk(strcmp(STAGES[stage].blurb1, STAGES[1].blurb1) != 0, "the stage 3 card has its own text");
        chk(STAGES[stage].len != STAGES[1].len, "the stage 3 course is its own lap");
        chk(nprop == 177, "stage 3 loads all 177 of its own props from O05.TMD");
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
          chk(maxy >= 450 && maxy <= 760, "the mall lap stays on its walkways (450 to 750)");
        }
        chk(req_done == STAGES[2].need && ndom == 0, "stage 3 clears with all five tricks fired and every line down");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 3 adds all three stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 3, "START on the stage 3 results opens the stage 4 card");
        chk(total == t2, "the stage 3 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "MOONLIGHT HOLLER FARM") == 0, "the stage 4 card shows Moonlight Holler Farm");
        chk(strcmp(STAGES[stage].blurb1, STAGES[2].blurb1) != 0, "the stage 4 card has its own text");
        chk(nprop == 165, "stage 4 loads all 165 of its own props from O04.TMD");
        chk(STAGES[stage].ntex == 5 && STAGES[stage].ty == T4_Y, "stage 4 loads its own texture pages and course heights");
        press(PAD_START);
        chk(state == ST_COUNT, "the stage 4 card starts the countdown");
        step(0, 190);
        chk(state == ST_RUN && supply == 150, "stage 4 reaches the run with 150 dominoes");
        chk(nprop == 165 && STAGES[stage].floor[0] == 'S', "stage 4 loads its floor tiles and props through the disc path");
        { int maxy = 0; f = 0; while (f < 20000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; if (py > maxy) maxy = py; }
          chk(state == ST_RESULT && stage == 3, "firing all the tricks of stage 4 clears the farm");
          chk(maxy <= 40, "the farm lap stays on the flat barnyard (15)"); }
        chk(req_done == STAGES[3].need && tricks == STAGES[3].ngad && ndom == 0, "stage 4 clears with its five required tricks and two optional ones fired, every line down");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 4 adds four stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 4, "START on the stage 4 results opens the stage 5 card");
        chk(total == t2, "the stage 4 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "MILITARY BASE") == 0, "the stage 5 card shows the Military Base");
        chk(strcmp(STAGES[stage].blurb1, STAGES[3].blurb1) != 0, "the stage 5 card has its own text");
        chk(nprop == 159, "stage 5 loads all 159 of its own props from O06.TMD");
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
          chk(py > 1000 && miny > 1000 && maxy < 1400, "the military base sits on the rooftop deck (1185)");
        }
        chk(req_done == STAGES[4].need && tricks == STAGES[4].ngad && ndom == 0, "stage 5 clears with its eight required tricks and two optional ones fired, every line down");
        t2 = total + score;
        chk(t2 > t1, "the total after stage 5 adds five stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_CARD && stage == 5, "START on the stage 5 results opens the stage 6 card");
        chk(total == t2, "the stage 5 score is kept in the running total");
        chk(strcmp(STAGES[stage].name, "THE WHITE HOUSE") == 0, "the stage 6 card shows the White House");
        chk(strcmp(STAGES[stage].blurb1, STAGES[4].blurb1) != 0, "the stage 6 card has its own text");
        chk(nprop == 296 && STAGES[stage].ntex == 5, "stage 6 loads its 296 props and five texture pages from O03.TMD");
        press(PAD_START);
        chk(state == ST_COUNT, "the stage 6 card starts the countdown");
        step(0, 190);
        chk(state == ST_RUN && supply == 170, "stage 6 reaches the run with 170 dominoes");
        { int maxy = 0; f = 0; while (f < 20000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; if (py > maxy) maxy = py; }
          chk(state == ST_RESULT && stage == 5, "firing all the tricks of stage 6 gives ALL STAGES CLEAR");
          chk(req_done == STAGES[5].need && ndom == 0, "stage 6 clears with all four Oval Office tricks fired and every line down");
          chk(maxy >= 190, "the White House lap climbs the stairs to the Oval Office (200)"); }
        t2 = total + score;
        chk(t2 > t1, "the total after stage 6 adds all six stages");
        step(0, 70);
        press(PAD_START);
        chk(state == ST_END, "START on the final results opens the Oval Office ending");
        step(0, 30); press(PAD_START);
        chk(state == ST_TITLE && grand == t2 && total == 0, "the ending keeps the total for the ranking and returns to the title");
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

    /* ---- 17. stage trick counts, names and the original's rank ladder ---- */
    {
        chk(STAGES[0].ngad == 5 && STAGES[0].need == 5, "stage 1 has the original's five required tricks");
        chk(STAGES[1].ngad == 7 && STAGES[1].need == 7, "stage 2 has seven required tricks");
        chk(STAGES[2].ngad == 5 && STAGES[2].need == 5, "stage 3 has five required tricks");
        chk(STAGES[3].ngad == 7 && STAGES[3].need == 5, "stage 4 has five required tricks and two optional switches");
        chk(STAGES[4].ngad == 10 && STAGES[4].need == 8, "stage 5 has eight required tricks and two optional switches");
        chk(STAGES[5].ngad == 4 && STAGES[5].need == 4, "stage 6 needs its four rooftop tricks");
        chk(strcmp(STAGES[1].name, "ICW ARENA") == 0, "stage 2 is the ICW Arena");
        chk(strcmp(STAGES[0].gad[1].name, "SLURPEE SPILL") == 0 && strcmp(STAGES[4].gad[9].name, "PARADE DECK") == 0,
            "every switch has its own name");
        chk(RIVAL_SCORE[0][0] == 5000 && RIVAL_SCORE[0][9] == 1200 && RIVAL_SCORE[4][0] == 18000, "the rival tables hold the ROM's default scores");
        chk(!strcmp(RIVAL_NAME[0][0], "CLERK") && !strcmp(RIVAL_NAME[3][9], "PIGLET") && !strcmp(RIVAL_NAME[5][9], "MAYOR"), "the rival names come from the stage JSON, one row a stage");
        chk(!strcmp(STAGES[4].gad[9].name, "PARADE DECK") && STAGES[3].gad[1].required == 1 && STAGES[3].gad[2].required == 0, "the generated switch tables keep their names and required flags");
        chk(rank_for(0, 999) == -1 && rank_for(0, 1000) == 0 && rank_for(0, 1800) == 1, "stage 1 starts at 1000 (TOWN) and 1800 (CITY)");
        { int ok = 1; for (int s = 0; s < NSTAGE; s++) { if (rank_for(s, RANK_THR[s][0] - 1) != -1) ok = 0;
            for (int r = 0; r < 8; r++) if (rank_for(s, RANK_THR[s][r]) != r) ok = 0; if (rank_for(s, 99999) != 7) ok = 0; }
          chk(ok, "every stage's eight rank thresholds map to TOWN..UNIVERSE"); }
        chk(rank_for(0, 8000) == 4 && strcmp(RANKWORD[4], "U.S.") == 0, "8000 on stage 1 is U.S.");
        chk(rank_for(1, 40000) == 7 && rank_for(4, 70000) == 7, "the top threshold of every stage is UNIVERSE");
    }
    {
        int s0 = stage; stage = 0;
        chk(placing(6000) == 1 && placing(5000) == 1 && placing(4999) == 2 && placing(1200) == 10 && placing(0) == 10,
            "placing comes from the stage's ten rival scores");
        stage = 1;
        chk(placing(7999) == 2 && placing(8000) == 1, "stage 2 placing uses stage 2's rivals");
        stage = s0;
    }

    /* ---- 18. the results screen: rank, NUMBERS LEFT and the best rank per stage ---- */
    {
        int f;
        begin(0, 0);
        stage_best[0] = 0; best_rank[0] = -1; clear_rank = -1; clear_rank_was = -1;
        f = bot_play(9000);
        chk(state == ST_RESULT && stage == 0, "the bot clears stage 1 again for the rank checks");
        chk(clear_rank == rank_for(0, score), "the clear sets the rank from the final score");
        chk(clear_rank >= 0 && best_rank[0] == clear_rank, "the stage's best rank follows the clear");
        chk(clear_rank_was == -1 && clear_rank > clear_rank_was, "the first rank on a stage is a new best (RANK IN)");
        chk(supply > 0, "NUMBERS LEFT is the dominoes left in stock");
        chk(score == (int)stage_best[0] && score > 0, "the stage's best score is kept per stage");
        step(0, 70); press(PAD_START);
        chk(state == ST_CARD && stage == 1, "START moves on to the stage 2 card after the rank clear");
    }

    /* ---- 19. hint tiles link the chain across a gap ---- */
    {
        int f = 0, hi = -1;
        begin(0, 0);
        stage_data(1);
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_HINT) { hi = i; break; }
        chk(hi >= 0, "stage 2 has a hint tile");
        step(PAD_CROSS, 1);
        chk(ndom == 1, "a single domino is laid at the start");
        ps16 = (tiles[hi].s - 10) << 4; plat = tiles[hi].lat;
        step(PAD_SQUARE, 1);
        chk(ndom == 2 && hint_at(dom[1].s, dom[1].lat) == hi, "the second domino stands on the hint tile, far ahead");
        ps16 = 300 << 4; plat = dom[0].lat;
        while (f < 2500 && state != ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_CHAIN || state == ST_CUT, "the lap starts the chain at the first domino");
        f = 0; while (f < 1200 && (state == ST_CHAIN || state == ST_CUT)) { step(0, 1); f++; }
        chk(state == ST_RUN && ndom == 0 && score > 0, "the hint tile links the chain across the gap and both dominoes fall");
        stage_data(0);
    }

    /* ---- 20. continues: three per new game, a retry spends one, none left goes to the title ---- */
    {
        begin(0, 0);
        chk(continues == CONTINUES_NEW, "a new game starts with three continues");
        continues = 0;
        stam = 2; step(0, 6);
        chk(state == ST_FAIL, "zero stamina is GAME OVER with no continues left");
        step(0, 70); press(PAD_START);
        chk(state == ST_TITLE, "START on GAME OVER with no continues goes to the title");
    }

    /* ---- 21. character traits and unlocks ---- */
    {
        int a, b;
        for (int i = 0; i < 5; i++) unlocked[i] = 1;
        begin(0, 0);
        a = ps16; step(0, 20); a = ps16 - a;        /* Mr. Domino: 100% speed */
        begin(2, 0);                                 /* Bruce: +8% */
        b = ps16; step(0, 20); b = ps16 - b;
        chk(b > a, "Bruce runs faster than Mr. Domino");
        begin(3, 0);                                 /* Pierre: -15% */
        b = ps16; step(0, 20); b = ps16 - b;
        chk(b < a, "Pierre runs slower than Mr. Domino");
        begin(0, 0);
        { int s0 = stam; step(0, 40); a = s0 - stam; }
        begin(3, 0);
        { int s0 = stam; step(0, 40); b = s0 - stam; }
        chk(b > a && a > 0, "Pierre's breath runs out faster than Mr. Domino's");
        campaign_done = 0; unlocked[2] = unlocked[3] = unlocked[4] = 0;
        for (int i = 0; i < NSTAGE; i++) best_rank[i] = 4;
        unlock_check();
        chk(!unlocked[2] && !unlocked[3] && !unlocked[4], "no unlocks before the game is beaten");
        campaign_done = 1; best_rank[0] = 0; unlock_check();
        chk(unlocked[2] && !unlocked[3] && !unlocked[4], "beating the game unlocks Bruce; Pierre and D-M-?0 still need their ranks");
        for (int i = 0; i < NSTAGE; i++) best_rank[i] = 2; unlock_check();
        chk(unlocked[3] && !unlocked[4], "County on every stage unlocks Pierre");
        for (int i = 0; i < NSTAGE; i++) best_rank[i] = 4; unlock_check();
        chk(unlocked[4], "U.S. on every stage unlocks D-M-?0");
        for (int i = 0; i < 5; i++) unlocked[i] = 1;
    }

    /* ---- 22. BUTTON ASSIGN: the lay button can be remapped and the game uses it ---- */
    {
        to_options();
        chk(state == ST_OPTIONS, "OPTION opens from the menu");
        for (int i = 0; i < 4 && opt_i != 2; i++) press(PAD_DOWN);
        press(PAD_CROSS);
        chk(state == ST_HOWTO && howto_page == 0 && lay_mode == 0, "X on BUTTON ASSIGN opens the assignment page");
        step(0, 12); press(PAD_RIGHT);
        chk(lay_mode == 1, "RIGHT changes the lay button to CROSS");
        press(PAD_LEFT);
        chk(lay_mode == 0, "LEFT changes it back to ANY FACE");
        press(PAD_LEFT);
        chk(lay_mode == 4, "LEFT from ANY FACE wraps to TRIANGLE");
        begin(0, 0);
        chk(lay_mode == 4 && state == ST_RUN, "the remap survives into the run");
        step(PAD_SQUARE, 40);
        chk(ndom == 0, "with TRIANGLE assigned, SQUARE does not lay dominoes");
        step(PAD_TRIANGLE, 40);
        chk(ndom > 0, "TRIANGLE lays dominoes");
        lay_mode = 0;
        begin(0, 0);
        step(PAD_SQUARE, 20);
        chk(ndom > 0, "back on ANY FACE, SQUARE lays dominoes again");
    }

    /* ---- 23. the save block, the memory-card file and the FORMAT / SAVE / LOAD menu ---- */
    {
        save_data_t sv, out; uint8_t blk[SAVE_BLOCK_SIZE];
        memset(&sv, 0, sizeof sv); sv.stage = 3; sv.character = 2; sv.speed = 1; sv.lay = 4; sv.bgm = 6; sv.se = 7; sv.voice = 5;
        sv.continues = 2; sv.unlocked[2] = 1; sv.best_rank[0] = 4; sv.best_rank[5] = -1; sv.stage_best[0] = 12345; sv.stage_best[4] = 28000;
        save_pack(&sv, blk);
        chk(blk[0] == 'D' && blk[1] == 'M' && blk[2] == 'N' && blk[3] == '2', "the save block carries the DMN2 header");
        chk(save_unpack(&out, blk) && out.stage == 3 && out.character == 2 && out.speed == 1 && out.lay == 4 &&
            out.bgm == 6 && out.se == 7 && out.voice == 5 && out.continues == 2 && out.unlocked[2] == 1 &&
            out.best_rank[0] == 4 && out.best_rank[3] == 0 && out.stage_best[0] == 12345 && out.stage_best[4] == 28000,
            "the save block round-trips every field");
        blk[25] ^= 1;
        chk(!save_unpack(&out, blk), "a changed byte fails the save checksum");
        memset(host_card, 0, sizeof host_card);           /* a blank, unformatted card */
        host_card_exists = 1; host_card_reads = host_card_writes = 0;
        chk(mc_present() && !mc_is_formatted() && mc_load_data(blk) == -4, "a blank card reads as unformatted");
        chk(mc_format() == 0 && mc_is_formatted() && !mc_has_file(), "FORMAT writes the MC header, the free directory and no file");
        chk(host_card[0][0] == 'M' && host_card[0][1] == 'C' && host_card[0][127] == mc_xor(host_card[0]), "the formatted card has a valid header frame");
        chk(host_card[1][0] == 0xA0 && host_card[1][8] == 0xFF && host_card[1][9] == 0xFF, "the directory frames are free (0xA0, next FFFF)");
        save_pack(&sv, blk);
        chk(mc_save_data(blk) == 0 && mc_has_file(), "SAVE writes the BASLUS-DOMINO2 block file into the directory");
        chk(host_card[1][0] == 0x51 && host_card[1][5] == 0x20 && strncmp((const char *)&host_card[1][10], "BASLUS-DOMINO2", 20) == 0,
            "the directory entry is in use (0x51), one 8 KB block, with the product name");
        chk(host_card[1][127] == mc_xor(host_card[1]), "the directory entry carries its XOR checksum");
        { int ok = 1; for (int s = 0; s < 64; s++) if (host_card[64 + s][127] != mc_xor(host_card[64 + s])) ok = 0;
          chk(ok, "every data sector of the file carries its XOR checksum"); }
        { uint8_t rd[SAVE_BLOCK_SIZE]; save_data_t o2;
          chk(mc_load_data(rd) == 0 && save_unpack(&o2, rd) && o2.stage == 3 && o2.stage_best[4] == 28000 && o2.best_rank[0] == 4,
              "LOAD reads the block file back and unpacks it"); }
        host_card_exists = 0;
        chk(!mc_present() && mc_save_data(blk) == -1 && mc_load_data(blk) == -1, "with no card in slot 1 the card calls fail cleanly");
        host_card_exists = 1;
    }
    {
        save_data_t sv; uint8_t blk[SAVE_BLOCK_SIZE];
        memset(host_card, 0, sizeof host_card); host_card_exists = 1;     /* a fresh, unformatted card for the menu walk */
        to_options();
        for (int i = 0; i < 4 && opt_i != 3; i++) press(PAD_DOWN);
        press(PAD_CROSS);
        chk(state == ST_MEMCARD && mc_card == 1 && mc_fmt == 0 && mc_action_kind(0) == 3, "MEMORY CARD on a blank card offers FORMAT");
        step(0, 12); press(PAD_CROSS);
        chk(mc_confirm == 1, "X on FORMAT asks ARE YOU SURE");
        press(PAD_RIGHT);
        chk(mc_confirm == 2, "RIGHT picks NO");
        press(PAD_LEFT);
        chk(mc_confirm == 1, "LEFT picks YES");
        press(PAD_CROSS);
        chk(mc_confirm == 0 && mc_fmt == 1 && mc_card == 1, "X on YES formats the card");
        step(0, 12);
        chk(mc_action_kind(0) == 0 && mc_action_kind(1) == 3, "after FORMAT the card offers SAVE and FORMAT");
        load_stage(2); reset_level();                    /* stand on stage 3 so the save remembers it */
        character = 2; speed_sel = 1; lay_mode = 4; sound_bgm = 6; continues = 2;
        best_rank[1] = 3; stage_best[1] = 7777; unlocked[2] = 1;
        press(PAD_CROSS);
        chk(mc_file == 1 && mc_action_kind(0) == 1 && mc_action_kind(1) == 2 && mc_action_kind(2) == 3, "X on SAVE writes the file: now LOAD, OVER WRITE, FORMAT");
        { int r = mc_load_data(blk);
          chk(r == 0 && save_unpack(&sv, blk) && sv.stage == 2 && sv.character == 2 && sv.speed == 1 && sv.lay == 4 && sv.bgm == 6 &&
              sv.continues == 2 && sv.best_rank[1] == 3 && sv.stage_best[1] == 7777, "the saved file holds the live settings and records"); }
        step(0, 12); press(PAD_DOWN);
        chk(mc_sel == 1 && mc_action_kind(1) == 2, "DOWN picks OVER WRITE");
        press(PAD_UP);
        chk(mc_sel == 0 && mc_action_kind(0) == 1, "UP picks LOAD");
        character = 0; speed_sel = 0; lay_mode = 0; sound_bgm = 8; continues = 0; best_rank[1] = -1; stage_best[1] = 0; have_save = 0;
        load_stage(0);
        press(PAD_CROSS);
        chk(character == 2 && speed_sel == 1 && lay_mode == 4 && sound_bgm == 6 && continues == 2 &&
            best_rank[1] == 3 && stage_best[1] == 7777, "X on LOAD restores the saved settings and records");
        chk(have_save == 1 && stage == 2 && state == ST_MEMCARD, "after LOAD the save is live, on its saved stage");
        step(0, 12); press(PAD_START);
        chk(state == ST_OPTIONS, "START leaves the memory card screen");
        press(PAD_START);
        chk(state == ST_MENU && menu_count() == 5 && menu_kind(1) == 1 && menu_kind(3) == 4,
            "with a save loaded the menu shows CONTINUE and (all six cleared) LEVEL CREATOR");
        press(PAD_DOWN);
        chk(menu_i == 1 && menu_kind(menu_i) == 1, "DOWN picks CONTINUE");
        press(PAD_START);
        chk(state == ST_CARD && stage == 2, "CONTINUE opens the saved stage's card");
    }
    {
        host_card_exists = 0;
        to_options();
        for (int i = 0; i < 4 && opt_i != 3; i++) press(PAD_DOWN);
        press(PAD_CROSS);
        chk(state == ST_MEMCARD && mc_card == 0 && mc_action_count() == 0, "with no card the memory card screen offers no action");
        step(0, 12); press(PAD_START);
        chk(state == ST_OPTIONS, "START leaves the empty memory card screen");
        host_card_exists = 1;
    }

    /* ---- 23b. static scenery: every stage carries its overlay's prop list ---- */
    {
        const scen_t *s = STAGES[0].scen;
        static const int NSC[6] = {31, 24, 33, 51, 34, 38};
        int ok = 1;
        for (int n = 0; n < 6; n++) if (STAGES[n].nscen != NSC[n]) ok = 0;
        chk(ok, "each stage carries its bundle's scenery props (31, 24, 33, 51, 34, 38)");
        chk(s[0].x == -2250 && s[0].y == 0 && s[0].z == -1050 && s[0].model == 2 && s[0].yaw == 0,
            "the first Quick Mart prop is the shop prop 1 (model 2 at -2250, -1050)");
        chk(s[30].x == 50 && s[30].y == -1200 && s[30].z == -3150 && s[30].model == 51 && s[30].yaw == 3072,
            "the last Quick Mart prop is the shop prop 31 (model 51, angle 270)");
        {
            const scen_t *s2 = STAGES[1].scen, *s3 = STAGES[2].scen, *s4 = STAGES[3].scen, *s5 = STAGES[4].scen, *s6 = STAGES[5].scen;
            chk(s2[0].x == -1550 && s2[0].y == -50 && s2[0].z == -450 && s2[0].model == 5 && s2[0].yaw == 0 && s2[23].model == 27 && s2[23].yaw == 2048,
                "the ICW Arena props are the casino props: model 5 at (-1550, -450), model 27 at the end");
            chk(s3[0].x == -350 && s3[0].y == -450 && s3[0].z == -950 && s3[0].model == 33 && s3[32].model == 17 && s3[32].yaw == 0,
                "the mall props are the fun-park props: model 33 at (-350, -950), model 17 at the end");
            chk(s4[0].x == -1750 && s4[0].z == 3250 && s4[0].model == 5 && s4[0].yaw == 0 && s4[50].model == 19 && s4[50].yaw == 2048,
                "the farm props are the park props: model 5 at (-1750, 3250), model 19 at the end");
            chk(s5[0].x == 850 && s5[0].y == 950 && s5[0].z == 450 && s5[0].model == 0 && s5[33].yaw == 1024,
                "the base props are the rooftop props (model 0, angles 0 to 270)");
            chk(s6[0].x == 50 && s6[0].z == -3650 && s6[0].model == 0 && s6[0].yaw == 1024 && s6[37].model == 19 && s6[37].yaw == 2048,
                "the White House props are the house props: model 0 at (50, -3650), model 19 at the end");
        }
        for (int n = 0; n < 6; n++) {
            load_stage(n); reset_level();
            { const scen_t *sc = STAGES[n].scen; int all = 1;
              for (int i = 0; i < STAGES[n].nscen; i++) if (sc[i].model >= nprop || sc[i].yaw >= 4096) all = 0;
              chk(all, "every scenery model index is a model of the stage's prop file and every yaw fits 4096 units"); }
            begin(0, 0); step(0, 40);          /* to_select() reloads stage 1 for the select mat; the run then starts here */
            load_stage(n); reset_level(); begin(0, 0); step(0, 40);
            chk(state == ST_RUN, "stage run starts and draws its scenery without a fault");
        }
        load_stage(0); reset_level();
        begin(0, 0); step(0, 40);
        chk(state == ST_RUN && STAGES[0].nscen == 31, "the stage 1 run draws its scenery without a fault");
    }

    /* ---- 24. obstacle intruders: the patrol walks its stretch of lane and a hit makes Dom reel, not die ---- */
    {
        int p0;
        for (int i = 0; i < 5; i++) unlocked[i] = 1;
        load_stage(0); reset_level();
        chk(OBS[0].lo == 8800 && OBS[0].hi == 10000 && OBS[0].lat == -230, "stage 1 has its own intruder patrol stretch");
        chk(obs_pos14 == OBS[0].hi * 14 && !obs_active, "the intruder waits at the high end of its stretch until Dom leaves the start cell");
        begin(0, 0);
        { int s0 = obs_pos14; step(0, 60); chk(ps16 > (200 << 4) && obs_pos14 != s0, "the intruder patrols its stretch of lane once Dom runs on"); }
        ps16 = ((obs_pos14 + 7) / 14) << 4; plat = OBS[0].lat;            /* stand right on the intruder */
        step(0, 1);
        chk(reel_t > 0 && state == ST_RUN, "running into the intruder makes Dom stumble, not die");
        plat = 0;                                     /* step out of its lane so the test does not hit it again */
        p0 = ps16;
        step(0, 20);
        chk(ps16 == p0 && state == ST_RUN, "while he reels he does not move");
        step(0, 60);
        chk(reel_t == 0, "the stumble wears off after a second");
        p0 = ps16; step(0, 5);
        chk(ps16 > p0, "then Dom runs on");
        stage = 0; plat = 0; ps16 = 300 << 4; reel_t = 0;
    }

    /* ---- 25. lane clamp: Dom cannot leave the track floor on any of the six levels ---- */
    {
        int ok = 1, ok2 = 1, ok3 = 1;
        for (int n = 0; n < NSTAGE; n++) {
            const stage_t *st = &STAGES[n];
            int lo, hi;
            load_stage(n); reset_level();
            for (int s = 0; s < CS->len; s++) {
                lane_at(CS, s, &lo, &hi);
                if (lo > 0 || hi < 0 || lo < -380 || hi > 380) ok = 0;   /* holds the centre line, within the floor cap */
            }
            state = ST_RUN; timer = 0;
            step(PAD_LEFT, 160);
            lane_at(CS, wrap_s(PS), &lo, &hi);
            if (plat != hi) ok2 = 0;                  /* LEFT steers to the positive side of the lane */
            step(PAD_RIGHT, 240);
            lane_at(CS, wrap_s(PS), &lo, &hi);
            if (plat != lo) ok2 = 0;
            /* every tile and every trick switch must be reachable from inside the lane */
            for (int i = 0; i < st->ntile; i++) {
                int hit = 0;
                for (int ds = -TILE_LONG + 1; ds < TILE_LONG && !hit; ds++) {
                    lane_at(st, st->tile[i].s + ds, &lo, &hi);
                    if (st->tile[i].lat > lo - TILE_SIDE && st->tile[i].lat < hi + TILE_SIDE) hit = 1;
                }
                if (!hit) ok3 = 0;
            }
            for (int g = 0; g < st->ngad; g++) {
                int hit = 0;
                for (int ds = -PICK_ALONG + 1; ds < PICK_ALONG && !hit; ds++) {
                    lane_at(st, st->gad[g].s + ds, &lo, &hi);
                    if (st->gad[g].lat > lo - PICK_SIDE && st->gad[g].lat < hi + PICK_SIDE) hit = 1;
                }
                if (!hit) ok3 = 0;
            }
        }
        chk(ok, "every level's lane holds the centre line and stays within the lateral cap at every course position");
        chk(ok2, "holding LEFT or RIGHT stops Dom at the edge of the track floor");
        chk(ok3, "every floor tile and trick switch can be reached from the track lane");
        load_stage(0); reset_level();
    }

    /* ---- 26. the LEVEL CREATOR: opens when all six levels are cleared, four tracks, place obstacles, play ---- */
    {
        int f;
        save_data_t sv; uint8_t blk[SAVE_BLOCK_SIZE];
        chk(cr_open == 1, "clearing the last level opens the LEVEL CREATOR");
        cr_open = 1; save_fill(&sv); save_pack(&sv, blk);
        { save_data_t o; cr_open = 0; chk(save_unpack(&o, blk) && o.creator == 1 && save_unpack(&o, blk), "the save block keeps the creator unlock");
          cr_open = 1; }
        cr_open = 0;
        to_title(); press(PAD_START); if (state == ST_INTRO) press(PAD_START);
        chk(state == ST_MENU && menu_kind(menu_count() - 2) != 4, "no LEVEL CREATOR row on the menu while it is locked");
        cr_open = 1;
        press(PAD_TRIANGLE); press(PAD_START); if (state == ST_INTRO) press(PAD_START);
        chk(state == ST_MENU && menu_kind(menu_count() - 2) == 4, "the menu shows LEVEL CREATOR once all six levels are cleared");
        for (int i = 0; i < 8 && menu_kind(menu_i) != 4; i++) press(PAD_DOWN);
        chk(menu_kind(menu_i) == 4, "DOWN picks the LEVEL CREATOR row");
        press(PAD_START);
        chk(state == ST_CREATE && cr_home == 0, "START on LEVEL CREATOR opens the creator with four pre-made tracks");
        {
            int ok = 1;
            for (int t = 0; t < CREATOR_TRACKS; t++) if (STAGES[t].ngad < 4 || STAGES[t].gad[0].prop < 0) ok = 0;
            chk(ok, "each of the four pre-made tracks carries its level's animated objects");
        }
        press(PAD_RIGHT);
        chk(cr_home == 1, "RIGHT picks the next pre-made track");
        press(PAD_LEFT);
        chk(cr_home == 0, "LEFT picks the previous one");
        press(PAD_CROSS);
        chk(state == ST_CEDIT && cr_track == 0 && cr_n == 0 && cr_lane == 1, "X opens the editor for the picked track");
        press(PAD_START);
        chk(state == ST_CEDIT, "START with no obstacle placed stays in the editor");
        cr_cur = 1200; cr_obj = 0; cr_lane = 1;
        press(PAD_UP);
        chk(cr_cur == 1200 + CREATOR_STEP, "UP moves the cursor along the track");
        press(PAD_RIGHT);
        chk(cr_obj == 1, "RIGHT picks the next object of the track");
        press(PAD_SQUARE);
        chk(cr_lane == 2, "SQUARE changes the lane side");
        press(PAD_SQUARE); press(PAD_SQUARE);
        chk(cr_lane == 1, "SQUARE cycles back through the three lanes");
        cr_cur = 1200; cr_obj = 0; cr_lane = 1;
        press(PAD_CROSS);
        chk(cr_n == 1 && cr_obs[0].s == 1200 && cr_obs[0].prop == STAGES[0].gad[0].prop &&
            strcmp(cr_obs[0].name, STAGES[0].gad[0].name) == 0, "X places the chosen animated object at the cursor");
        { int lo, hi; lane_at(&STAGES[0], 1200, &lo, &hi);
          chk(cr_obs[0].lat >= lo && cr_obs[0].lat <= hi, "the placed obstacle sits inside the track lane"); }
        press(PAD_CROSS);
        chk(cr_n == 0, "X on the same spot removes the obstacle");
        cr_cur = 700; press(PAD_CROSS);
        cr_cur = 900; press(PAD_SQUARE); press(PAD_SQUARE); press(PAD_CROSS);   /* lane LEFT */
        chk(cr_n == 2 && cr_obs[1].s == 900 && cr_obs[1].lat < cr_obs[0].lat, "two obstacles can be placed at different spots and lanes");
        chk(cr_obs[1].prop == STAGES[0].gad[0].prop, "each obstacle carries the chosen object");
        press(PAD_CROSS);
        chk(cr_n == 1, "a third X on a placed obstacle removes it again");
        press(PAD_CROSS);
        chk(cr_n == 2 && cr_obs[1].s == 900, "and places it back");
        press(PAD_START);
        chk(state == ST_CARD && creator_play == 1 && CS->ngad == 2 && CS->need == 2 && strcmp(CS->name, "YOUR LEVEL") == 0,
            "START builds the player's level and opens its stage card");
        chk(CS->gad[0].s == 700 && CS->gad[1].s == 900 && CS->gad[0].prop == STAGES[0].gad[0].prop &&
            CS->gad[0].required == 1, "the level uses the placed obstacles as its required switches");
        chk(strcmp(STAGES[0].name, "QUICK MART") == 0 && STAGES[0].ngad == 5 && STAGES[0].need == 5,
            "the pre-made stage table itself is not changed by the creator");
        press(PAD_TRIANGLE);
        chk(state == ST_CEDIT && creator_play == 0 && cr_n == 2, "TRIANGLE on the creator's card goes back to the editor");
        press(PAD_START);
        chk(state == ST_CARD && creator_play == 1, "START in the editor opens the creator's card again");
        press(PAD_START); step(0, 190);
        chk(state == ST_RUN && supply == STAGES[0].supply0, "the creator level runs with the track's own domino supply");
        lay_mode = 0;                                 /* the BUTTON ASSIGN test above left TRIANGLE as the lay button */
        f = 0; while (f < 24000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
        chk(state == ST_RESULT && req_done == 2 && tricks == 2 && clear_rank == -1,
            "the bot clears the creator level by firing both placed obstacles, with no rank");
        chk(creator_play == 1 && stage_best[0] != score, "the creator level writes no best score");
        step(0, 70); press(PAD_START);
        chk(state == ST_CEDIT && creator_play == 0 && cr_n == 2, "START on the result returns to the editor with the obstacles kept");
        step(0, 8); press(PAD_TRIANGLE);
        chk(state == ST_CREATE, "TRIANGLE in the editor goes back to the track list");
        press(PAD_TRIANGLE);
        chk(state == ST_MENU, "TRIANGLE on the track list goes back to the menu");
        load_stage(0); reset_level();
    }

    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
