/* Host harness for No One Can Stop Mr. Domino 2 (PlayStation, PSn00bSDK, built on the DOMINO RUN engine):
 * compiles the WHOLE engine against the stand-in psx headers in ds/tests/host/psx and generated synth assets,
 * then drives the pad and checks the front end, speed select, pause, fail/retry, the seven-stage campaign with
 * the built-in test bot, the results wording and the ending screen.  It checks rules and screen flow, not the
 * console's pictures or sound.
 *   cc -std=gnu99 -O1 -w -DNR_AUTOTEST -I ds/tests/host/psx -I <assets> -I games_source/domino_run_psx/src \
 *      -o mrdom2 ds/tests/mrdom2_host_dump.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define main domino2_rom_main
#include "../../games_source/domino_run_psx/src/main.c"
#undef main

const uint32_t nr_splash[1] = {0};

static int fails, checks;
static void chk(int cond, const char *name) {
    checks++;
    printf("%s %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) fails++;
}
static void pad_hold(unsigned short held) {
    unsigned short raw = (unsigned short)~held;
    pad_buff[0][0] = 0; pad_buff[0][1] = 4;
    memcpy(pad_buff[0] + 2, &raw, 2);
}
static void step(unsigned short held, int n) { pad_hold(held); while (n-- > 0) game_frame(); }
static void press(unsigned short b) { step(b, 2); step(0, 2); }
static int hud_has(const char *s) { return strstr(host_last_hud, s) != NULL; }

static void fresh_title(void) {
    autopilot = 0;
    character = 0; speed_sel = 0; grand = 0; best = 0; orbit = 0;
    load_stage(0);
    state = ST_TITLE; timer = 0; music_on = 1;
    step(0, 2);
}
/* fresh title -> character -> speed -> stage card -> countdown -> run */
static void begin(int ch, int spd) {
    fresh_title();
    press(PAD_START);
    for (int i = 0; i < 6 && character != ch; i++) press(PAD_RIGHT);
    press(PAD_START);
    if (speed_sel != spd) press(PAD_RIGHT);
    press(PAD_START);          /* speed -> stage card */
    press(PAD_START);          /* card -> countdown */
    step(0, 190);
}

int main(void) {
    game_init();
    autopilot = 0;                 /* manual pad tests first; the bot plays the campaign later */
    step(0, 10);

    /* 1. boot and title */
    chk(state == ST_TITLE, "the game boots to the title screen");
    chk(hud_has("NO ONE CAN STOP") && hud_has("MR. DOMINO 2"), "the title screen names No One Can Stop Mr. Domino 2");
    chk(hud_has("NOTAREAL GAME STUDIO"), "the title screen carries the studio name");
    chk(hud_has("X LAY") && hud_has("SQUARE JUMP") && hud_has("START PAUSE"), "the title screen shows the controls");
    chk(host_ot_prims > 0, "the renderer emits primitives on the host");

    /* 2. character select: all five names, wrap-around */
    press(PAD_START);
    chk(state == ST_SELECT, "START opens the character select screen");
    chk(hud_has("CHARACTER SELECT") && hud_has("MR. DOMINO"), "character select opens on Mr. Domino");
    int seen[5] = {0}, i;
    for (i = 0; i < 5; i++) {
        for (int c = 0; c < 5; c++) if (hud_has(CNAME[c])) seen[c] = 1;
        press(PAD_RIGHT);
    }
    chk(character == 0, "five RIGHT presses wrap the character list back to the first");
    for (i = 0; i < 5; i++) if (!seen[i]) break;
    chk(i == 5, "all five characters (Mr. Domino, Miss Domino, Bruce, Pierre, DAM?) appear in the select screen");
    press(PAD_LEFT);
    chk(character == 4 && hud_has("DAM?"), "LEFT wraps backward to the fifth character");
    press(PAD_RIGHT);

    /* 3. speed select */
    press(PAD_START);
    chk(state == ST_SPEED, "START opens the speed select screen");
    chk(hud_has("SPEED SELECT") && hud_has("SLOW"), "speed select opens on SLOW");
    press(PAD_RIGHT);
    chk(speed_sel == 1 && hud_has("FAST"), "RIGHT switches speed to FAST");
    press(PAD_LEFT);
    chk(speed_sel == 0 && hud_has("SLOW"), "LEFT switches speed back to SLOW");

    /* 4. stage card, countdown and starting supply */
    press(PAD_START);
    chk(state == ST_CARD && hud_has("STAGE 1") && hud_has("QUICK MART"), "START shows the stage 1 card (QUICK MART)");
    press(PAD_START);
    chk(state == ST_COUNT, "START on the stage card starts the 3-2-1 countdown");
    step(0, 2);
    chk(supply == 88 && hud_has("DOMINOES  88"), "a stage starts the countdown with 88 dominoes on the HUD");
    step(0, 190);
    chk(state == ST_RUN, "the countdown lets the run start");
    chk(supply == 87, "the first domino is laid at GO (87 left of 88)");
    chk(hud_has("STAGE 1 QUICK MART"), "the HUD names the current stage");

    /* 5. SLOW and FAST differ, and FAST covers more ground */
    begin(0, 0);
    int s0 = ps16; step(0, 20); int slow_d = ps16 - s0;
    begin(0, 1);
    s0 = ps16; step(0, 20); int fast_d = ps16 - s0;
    chk(state == ST_RUN && slow_d > 0 && fast_d > slow_d, "FAST speed moves further ahead than SLOW in the same frames");

    /* 6. pause: START freezes, START resumes, SELECT quits to the title */
    begin(0, 0);
    step(PAD_CROSS, 20);
    press(PAD_START);
    chk(state == ST_PAUSE && hud_has("PAUSED"), "START during a run opens the pause screen");
    int ps_before = ps16;
    step(PAD_CROSS, 10);
    chk(state == ST_PAUSE && ps16 == ps_before, "the runner does not move while paused");
    press(PAD_START);
    chk(state == ST_RUN, "START on the pause screen resumes the run");
    press(PAD_START);
    press(PAD_SELECT);
    chk(state == ST_TITLE, "SELECT on the pause screen quits to the title");

    /* 7. fail reason: stop laying and the chain stops at the gap; START retries the stage */
    begin(0, 0);
    step(PAD_CROSS, 40);
    int f = 0;
    while (f < 1200 && state != ST_FAIL) { step(0, 1); f++; }
    chk(state == ST_FAIL && fail_reason == 2, "stopping mid-line leaves a gap and the chain stops");
    chk(hud_has("GAP IN THE LINE! CHAIN STOPPED") && hud_has("START TO RETRY"), "the fail screen names the reason and the retry button");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_COUNT && stage_i == 0 && supply == 88, "START on the fail screen retries the same stage with a full supply");

    /* 8. stage themes load their palette and names */
    load_stage(3);
    chk(ST == &STAGES[3] && fogr == 26 && fogg == 18 && fogb == 48 && strcmp(ST->name, "VIDEO ARCADE") == 0,
        "loading stage 4 (VIDEO ARCADE) applies its fog colour and theme");
    chk(strcmp(GNAME(0), "PINBALL FLIPPER") == 0 && strcmp(GNAME(4), "PARTY LIGHTS") == 0,
        "each stage carries its own five gadget names");

    /* 9. the test bot plays the whole seven-stage campaign to the ending screen */
    autopilot = 1;
    character = 0; speed_sel = 0; grand = 0; best = 0;
    load_stage(0); state = ST_TITLE; timer = 0; music_on = 1;
    int card_seen[7] = {0}, result_seen[7] = {0}, result_words = 0, fails_seen = 0, failed_stage = -1, ending_frame = -1;
    for (f = 0; f < 120000 && state != ST_ENDING; f++) {
        game_frame();
        if (state == ST_CARD && stage_i >= 0 && stage_i < 7) card_seen[stage_i] = 1;
        if (state == ST_RESULT) {
            if (stage_i >= 0 && stage_i < 7 && hud_has("STAGE") && hud_has("CLEAR!")) result_seen[stage_i] = 1;
            if (hud_has("DOMINOES LEFT BEHIND") && hud_has("NUMBERS LEFT") && hud_has("PLACE") && hud_has("TRICKS")) result_words = 1;
        }
        if (state == ST_FAIL) { fails_seen++; failed_stage = stage_i; }
    }
    ending_frame = f;
    int all_cards = 1, all_results = 1;
    for (i = 0; i < 7; i++) { if (!card_seen[i]) all_cards = 0; if (!result_seen[i]) all_results = 0; }
    printf("INFO bot: ending after %d frames, fails %d (last stage %d), grand %d\n", ending_frame, fails_seen, failed_stage, grand);
    chk(all_cards, "the campaign visits all seven stage cards (QUICK MART, TOY STORE, DINER KITCHEN, VIDEO ARCADE, BEACH BOARDWALK, TRAIN STATION, DOMINO FACTORY)");
    chk(all_results, "the bot clears all seven stages in order");
    chk(result_words, "the results screen shows PLACE, TRICKS, DOMINOES LEFT BEHIND and NUMBERS LEFT");
    step(0, 2);
    chk(state == ST_ENDING && hud_has("CONGRATULATIONS!") && hud_has("ALL 7 STAGES CLEARED!"), "clearing stage 7 shows the ending screen");
    chk(hud_has("FINAL SCORE") && grand > 0, "the ending screen shows a final score above zero");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_TITLE, "START on the ending screen returns to the title");

    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
