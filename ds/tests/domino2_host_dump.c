/* Host harness for No One Can Stop Mr. Domino 2 (PlayStation, PSn00bSDK): compiles the WHOLE engine against the
 * stand-in psx headers in ds/tests/host/psx and stand-in asset blobs in the exporter's own formats, then plays the
 * game on this machine.  So the run-lay-chain rules, the five-character select, Slow/Fast, pause, results and the
 * host build itself are all checked without a PSX, the owner's disc or a toolchain.
 *   cc -std=gnu99 -O1 -w -I ds/tests/host/psx -o domino2 ds/tests/domino2_host_dump.c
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
static int hud_has(const char *s) { return strstr(host_last_hud, s) != NULL; }

/* back to a fresh title screen, then choose this character and speed, then run out the 3-2-1.
 * The screens are driven by the pad the same way a player drives them; the reset is there because a test must be
 * able to leave a run that is still going (START pauses during a run, it does not go back to the title). */
static void begin(int ch, int spd) {
    reset_level(); state = ST_TITLE; timer = 0;
    step(0, 2);
    press(PAD_START);                                  /* title -> character select */
    for (int i = 0; i < 6 && character != ch; i++) press(PAD_RIGHT);
    press(PAD_START);                                  /* character -> speed */
    if (speed_sel != spd) press(PAD_RIGHT);
    press(PAD_START);                                  /* speed -> countdown */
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
    game_init();

    /* ---- 1. boot: the title screen, in words and pictures ---- */
    step(0, 10);
    chk(state == ST_TITLE, "the game boots to the title screen");
    chk(hud_has("NO ONE CAN STOP") && hud_has("MR. DOMINO 2"), "the title screen names the game");
    chk(!hud_has("CASINO"), "the title screen does not borrow the first game's stage name");
    chk(hud_has("X LAY") && hud_has("L/R STEER") && hud_has("O DASH"), "the title screen shows the controls");
    chk(nchar == 5, "all five characters load from the character file");
    chk(host_ot_prims > 0, "the renderer emits primitives on the host");

    /* ---- 2. character select ---- */
    press(PAD_START);
    chk(state == ST_SELECT, "START on the title opens the character select");
    chk(hud_has("CHOOSE YOUR DOMINO") && hud_has("MR. DOMINO"), "the select screen names the character");
    press(PAD_RIGHT);
    chk(character == 1, "right picks the next character");
    press(PAD_LEFT);
    chk(character == 0, "left picks the previous character");
    press(PAD_LEFT);
    chk(character == 4, "left from the first character wraps to the fifth");
    press(PAD_RIGHT);
    chk(character == 0, "right from the fifth wraps back to the first");

    /* every character loads its own mesh and its own animation */
    {
        int meshes = 1, anims = 1, names = 1;
        for (int c = 0; c < 5; c++) {
            for (int i = 0; i < 6 && character != c; i++) press(PAD_RIGHT);
            step(0, 2);
            if (charO[c].h->nv != CH_NV[c]) meshes = 0;
            if (nclip < 1 || clipnv[0] != 90) anims = 0;
            if (!hud_has(CNAME[c])) names = 0;
        }
        chk(meshes, "each character selects its own mesh");
        chk(anims, "each character loads its own animation file");
        chk(names, "each character's name is on the select screen");
    }

    /* ---- 3. speed select ---- */
    press(PAD_START);
    chk(state == ST_SPEED, "START on the character select opens the speed screen");
    chk(hud_has("SPEED  SLOW"), "the speed screen starts on SLOW");
    press(PAD_RIGHT);
    chk(speed_sel == 1 && hud_has("SPEED  FAST"), "the speed screen switches to FAST");
    press(PAD_LEFT);
    chk(speed_sel == 0, "and back to SLOW");

    /* ---- 4. a full lap at SLOW: lay the whole way, the chain follows, the goal is reached ---- */
    int slow_frames;
    press(PAD_START);
    chk(state == ST_COUNT, "START on the speed screen starts the countdown");
    step(0, 190);
    chk(state == ST_RUN, "the countdown ends in the run");
    chk(hud_has("DOM") && hud_has(" 88"), "the run starts with the original's 88 dominoes");
    slow_frames = play(PAD_CROSS, 4000);
    chk(state == ST_RESULT, "a full lap with the button held reaches STAGE CLEAR");
    chk(ndom > 200 && ndom <= MAXD, "the lap lays a full line of dominoes");
    chk(score > 0, "the lap scores points");
    chk(tricks == 0, "a straight run fires no gadgets");
    chk(supply > 0, "the boxes on the line keep him in dominoes to the end");
    { int taken = 0; for (int i = 0; i < NBOX; i++) if (boxes[i].taken) taken++;
      chk(taken == NBOX, "every domino box on the line is picked up on the way round"); }
    chk(hud_has("STAGE CLEAR") && hud_has("PLACE ") && hud_has("LEFT ") && hud_has("FINAL "),
        "the results screen shows placing, dominoes left and the final points");
    step(0, 30);
    chk(all_flat(), "every domino of the line finishes flat behind the chain");
    chk(chain_i == ndom - 1, "the chain reaches the last domino laid");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_TITLE, "START on the results returns to the title");

    /* ---- 5. FAST gets round in fewer frames, and also clears ---- */
    {
        int fast_frames;
        begin(0, 1);
        chk(state == ST_RUN && speed_sel == 1, "the FAST selection reaches the run");
        fast_frames = play(PAD_CROSS, 4000);
        chk(state == ST_RESULT, "a full lap at FAST also reaches STAGE CLEAR");
        chk(fast_frames < slow_frames, "FAST finishes in fewer frames than SLOW");
    }

    /* ---- 6. pause ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);
    press(PAD_START);
    chk(state == ST_PAUSE, "START during the run pauses the game");
    { int ps = ps16; step(0, 10); chk(ps16 == ps, "nothing moves while paused"); }
    chk(hud_has("PAUSED"), "the pause screen says PAUSED");
    press(PAD_START);
    chk(state == ST_RUN, "START again resumes the run");

    /* ---- 7. a gap stops the chain ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);                       /* lay a few */
    step(0, 25);                               /* run on without laying */
    play_until_fail(PAD_CROSS, 600);           /* then lay again, far from the last domino */
    chk(state == ST_FAIL && fail_reason == 2, "a gap in the line stops the chain and fails the run");

    /* ---- 8. stopping the laying fails the run, and so does running out ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);
    play_until_fail(0, 600);
    chk(state == ST_FAIL && fail_reason == 4, "the chain reaching the end of the line stops the run");
    begin(0, 0);
    step(PAD_CROSS, 30);
    /* hold the counter at zero: the boxes on the course would otherwise refill it on the way */
    { int f = 0; while (f < 600 && state != ST_FAIL) { supply = 0; step(0, 1); f++; } }
    chk(state == ST_FAIL && fail_reason == 3, "with no dominoes left the run fails as out of dominoes");
    chk(hud_has("OUT OF DOMINOES!"), "the screen says out of dominoes");

    /* ---- 9. the chain reaching a runner who stopped just ahead is "caught" ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);
    { int f = 0; while (f < 600 && state != ST_FAIL) { supply = 0; ps16 = (dom[ndom - 1].s + 60) << 4; step(0, 1); f++; } }
    chk(state == ST_FAIL && fail_reason == 1, "the chain catching the runner fails as caught");

    /* ---- 10. trick pads arm a gadget and the chain fires it ---- */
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

    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
