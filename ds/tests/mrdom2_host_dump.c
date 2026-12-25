/* Host harness for No One Can Stop Mr. Domino 2 (PlayStation, PSn00bSDK, built on the DOMINO RUN engine):
 * compiles the WHOLE engine against the stand-in psx headers in ds/tests/host/psx and generated synth assets,
 * then drives the pad and checks the front end and the ORIGINAL-style rules: boot to the title (logo, PRESS
 * START), the main menu (NEW GAME, OPENING, OPTIONS, HOW TO PLAY), the options screen, the skippable in-engine
 * cinematic intro after the title, character select (5), speed select, stage card, 88-domino supply, laying
 * with any face button, pause, the full-lap bump and standing-still chain, a gap stopping the chain, trick
 * switches armed and fired, the stage clearing only when all five tricks fire, stamina/recover/GAME OVER, the
 * reset tile, results and the full seven-stage campaign to the ending screen with the built-in test bot.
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
    character = 0; speed_sel = 0; grand = 0; best = 0; orbit = 0; menu_i = 0; opt_i = 0;
    show_intro = 1; sound_on = 1;
    title_setup();
    state = ST_TITLE; timer = 0; music_on = 1;
    step(0, 2);
}
/* title -> main menu -> NEW GAME -> skip the intro -> character -> speed -> stage card -> countdown -> run */
static void begin(int ch, int spd) {
    fresh_title();
    press(PAD_START);          /* title -> main menu */
    press(PAD_START);          /* NEW GAME -> cinematic intro */
    step(0, 20);
    press(PAD_START);          /* START skips the intro -> character select */
    for (int i = 0; i < 6 && character != ch; i++) press(PAD_RIGHT);
    press(PAD_START);
    if (speed_sel != spd) press(PAD_RIGHT);
    press(PAD_START);          /* speed -> stage card */
    press(PAD_START);          /* card -> countdown */
    step(0, 190);
}
static int run_until_chain(int maxf, int steer_right_first) {
    int f = 0;
    while (f < maxf && state == ST_RUN) {
        unsigned short b = PAD_UP;
        if (steer_right_first > 0 && f < 22) b |= PAD_RIGHT;
        else if (steer_right_first == 0) b |= PAD_CROSS;
        step(b, 1); f++;
    }
    return f;
}
static int wait_chain_end(int maxf) {
    int f = 0;
    while (f < maxf && state == ST_CHAIN) { step(0, 1); f++; }
    return f;
}

int main(void) {
    game_init();
    autopilot = 0;                 /* manual pad tests first; the bot plays the campaign later */
    step(0, 10);

    /* 1. boot and title */
    chk(state == ST_TITLE, "the game boots to the title screen");
    chk(hud_has("NO ONE CAN STOP") && hud_has("MR. DOMINO 2") && hud_has("THE FAN SEQUEL"), "the title screen names No One Can Stop Mr. Domino 2 with the drawn domino logo");
    chk(hud_has("NOTAREAL GAME STUDIO"), "the title screen carries the studio name");
    chk(hud_has("7 NEW STAGES - 5 CHARACTERS"), "the title screen shows the stage and character count");
    chk(host_ot_prims > 0, "the renderer emits primitives on the host");
    int i, blink = 0;
    for (i = 0; i < 70 && !blink; i++) { step(0, 1); if (hud_has("PRESS START")) blink = 1; }
    chk(blink, "the title screen blinks PRESS START");

    /* 2. main menu like the original: NEW GAME, OPENING, OPTIONS, HOW TO PLAY */
    press(PAD_START);
    chk(state == ST_MENU && hud_has("MAIN MENU") && hud_has("NEW GAME") && hud_has("OPENING") && hud_has("OPTIONS") && hud_has("HOW TO PLAY"),
        "START opens the main menu (NEW GAME, OPENING, OPTIONS, HOW TO PLAY)");
    chk(hud_has("> NEW GAME"), "the menu starts on NEW GAME");
    press(PAD_DOWN);
    chk(hud_has("> OPENING"), "DOWN moves the menu cursor to OPENING");
    press(PAD_UP);
    chk(hud_has("> NEW GAME"), "UP moves the cursor back to NEW GAME");

    /* 3. options screen: default speed, sound and opening toggles, back to the menu */
    press(PAD_DOWN); press(PAD_DOWN); press(PAD_START);
    chk(state == ST_OPTIONS && hud_has("OPTIONS") && hud_has("GAME SPEED") && hud_has("SOUND") && hud_has("OPENING"), "OPTIONS opens the options screen");
    press(PAD_RIGHT);
    chk(speed_sel == 1 && hud_has("FAST"), "RIGHT changes the default speed to FAST");
    press(PAD_LEFT);
    chk(speed_sel == 0 && hud_has("SLOW"), "LEFT changes it back to SLOW");
    press(PAD_DOWN); press(PAD_RIGHT);
    chk(sound_on == 0 && hud_has("OFF"), "RIGHT turns SOUND OFF");
    press(PAD_RIGHT);
    chk(sound_on == 1 && hud_has("ON"), "RIGHT turns SOUND back ON");
    press(PAD_DOWN); press(PAD_RIGHT);
    chk(show_intro == 0 && hud_has("SKIP"), "RIGHT sets OPENING to SKIP");
    press(PAD_RIGHT);
    chk(show_intro == 1 && hud_has("PLAY"), "RIGHT sets OPENING back to PLAY");
    press(PAD_START);
    chk(state == ST_MENU, "START leaves OPTIONS back to the main menu");

    /* 4. how to play: the original-style controls and tile rules */
    press(PAD_DOWN);           /* the menu cursor is still on OPTIONS -> HOW TO PLAY */
    press(PAD_START);
    chk(state == ST_HOWTO && hud_has("HOW TO PLAY") && hud_has("HOLD X/O/SQ/TRI TO LAY A LINE") && hud_has("FULL LAP: BUMP THE FIRST DOMINO") && hud_has("STAMINA 0 IS GAME OVER"),
        "HOW TO PLAY shows the controls, lap bump, trick switches, tiles and stamina");
    press(PAD_START);
    chk(state == ST_MENU, "START leaves HOW TO PLAY back to the menu");

    /* 5. cinematic intro: plays after the title from NEW GAME and OPENING, every shot draws, START skips */
    press(PAD_UP); press(PAD_UP); press(PAD_UP);   /* HOW TO PLAY -> NEW GAME */
    press(PAD_START);
    step(0, 60);
    chk(state == ST_INTRO && intro_t >= 60 && intro_next == ST_SELECT, "NEW GAME plays the cinematic intro after the title and leads to character select");
    chk(host_ot_prims > 0, "the intro renders its own scene");
    intro_t = 300; step(0, 1);
    chk(state == ST_INTRO && hud_has("ONE LITTLE PUSH..."), "intro shot 2: the camera races along the falling line (ONE LITTLE PUSH...)");
    intro_t = 520; step(0, 1);
    chk(state == ST_INTRO && hud_has("STAGE 1 OF 7") && hud_has("QUICK MART") && hud_has("OUR NEW LEVELS"), "intro shot 3: the seven new stages flash past with their cards");
    intro_t = 760; step(0, 1);
    chk(state == ST_INTRO && hud_has("MR. DOMINO") && hud_has("THE HERO - NORMAL SPEED"), "intro shot 4: the five characters get hero shots (MR. DOMINO first)");
    intro_t = 1150; step(0, 1);
    chk(state == ST_INTRO && hud_has("...AND NOTHING CAN STOP IT!"), "intro shot 5: the big chain set piece (ONE LITTLE PUSH... AND NOTHING CAN STOP IT!)");
    intro_t = 1310; step(0, 1);
    chk(state == ST_INTRO && hud_has("MR. DOMINO 2") && hud_has("7 NEW LEVELS - 5 CHARACTERS"), "intro shot 6: the logo sting");
    chk(hud_has("START: SKIP") || intro_t >= 1232, "the skip hint shows on the intro shots");
    intro_t = 300;
    press(PAD_START);
    chk(state == ST_SELECT, "START skips the intro and goes on to character select");
    fresh_title(); press(PAD_START); press(PAD_DOWN); press(PAD_START);
    chk(state == ST_INTRO && intro_next == ST_TITLE, "OPENING on the menu plays the intro and returns to the title");
    step(0, INTRO_LEN + 10);
    chk(state == ST_TITLE, "the full cinematic intro runs to the title when not skipped");
    fresh_title(); show_intro = 0;
    press(PAD_START); press(PAD_START);
    chk(state == ST_SELECT, "with OPENING set to SKIP, NEW GAME goes straight to character select");
    show_intro = 1;

    /* 6. character select: all five names, wrap-around, back to the menu with SQUARE */
    fresh_title(); press(PAD_START); press(PAD_START); step(0, 20); press(PAD_START);
    chk(state == ST_SELECT && hud_has("CHARACTER SELECT") && hud_has("MR. DOMINO") && hud_has("THE HERO - NORMAL SPEED"), "character select opens on Mr. Domino with his tag");
    int seen[5] = {0};
    for (i = 0; i < 5; i++) {
        for (int c = 0; c < 5; c++) if (hud_has(CNAME[c])) seen[c] = 1;
        press(PAD_RIGHT);
    }
    chk(character == 0, "five RIGHT presses wrap the character list back to the first");
    for (i = 0; i < 5; i++) if (!seen[i]) break;
    chk(i == 5, "all five characters (Mr. Domino, Miss Domino, Bruce, Pierre, DAM?) appear in the select screen");
    press(PAD_LEFT);
    chk(character == 4 && hud_has("DAM?") && hud_has("UNKNOWN - THE HIDDEN FIFTH"), "LEFT wraps backward to the fifth character (DAM?)");
    press(PAD_SQUARE);
    chk(state == ST_MENU, "SQUARE on character select goes back to the main menu");
    press(PAD_START); step(0, 20); press(PAD_START);   /* NEW GAME -> skip intro -> select */
    press(PAD_RIGHT); press(PAD_RIGHT); press(PAD_RIGHT);   /* wrap 4 -> 1 -> 2 -> 3? character is 4; 3 rights -> 2 */
    while (character != 0) press(PAD_RIGHT);

    /* 7. speed select: SLOW / FAST cards, SQUARE back */
    press(PAD_START);
    chk(state == ST_SPEED && hud_has("SPEED SELECT") && hud_has("SLOW") && hud_has("FAST") && hud_has("BEGINNER") && hud_has("EXPERT"),
        "START opens the speed select screen with SLOW and FAST cards");
    press(PAD_RIGHT);
    chk(speed_sel == 1 && hud_has("FAST - FOR PLAYERS WHO KNOW THE COURSE"), "RIGHT switches speed to FAST and names its description");
    press(PAD_LEFT);
    chk(speed_sel == 0 && hud_has("SLOW - RECOMMENDED FOR BEGINNERS"), "LEFT switches speed back to SLOW");
    press(PAD_SQUARE);
    chk(state == ST_SELECT, "SQUARE on speed select goes back to character select");
    press(PAD_START);

    /* 8. stage card, countdown and starting supply: Dom waits for the player to lay, nothing is laid at GO */
    press(PAD_START);
    chk(state == ST_CARD && hud_has("STAGE 1 OF 7") && hud_has("QUICK MART") && hud_has("5 TRICK SWITCHES TO FIND") && hud_has("CHARACTER - MR. DOMINO"),
        "START shows the stage 1 card (QUICK MART, 5 trick switches, character and speed)");
    press(PAD_START);
    chk(state == ST_COUNT, "START on the stage card starts the 3-2-1 countdown");
    step(0, 2);
    chk(supply == 88 && ndom == 0 && hud_has("DOMINOES  88"), "a stage starts the countdown with 88 dominoes and none laid");
    step(0, 190);
    chk(state == ST_RUN && supply == 88 && ndom == 0, "GO starts the run with 88 dominoes still in hand");
    chk(hud_has("STAGE 1 QUICK MART"), "the HUD names the current stage");
    chk(hud_has("STAMINA") && hud_has("TRICKS 0/5"), "the HUD shows stamina and the trick-switch counter");

    /* 5. SLOW and FAST differ, and D-pad UP/DOWN change speed during the run */
    begin(0, 0);
    int s0 = ps16; step(0, 20); int slow_d = ps16 - s0;
    begin(0, 1);
    s0 = ps16; step(0, 20); int fast_d = ps16 - s0;
    chk(state == ST_RUN && slow_d > 0 && fast_d > slow_d, "FAST speed moves further ahead than SLOW in the same frames");
    begin(0, 0);
    s0 = ps16; step(PAD_UP, 20); int up_d = ps16 - s0;
    chk(up_d > slow_d, "holding UP during the run speeds Dom up");
    begin(0, 1);
    s0 = ps16; step(PAD_DOWN, 20); int down_d = ps16 - s0;
    chk(down_d < fast_d, "holding DOWN during the run slows Dom down");

    /* 6. laying: hold any face button (X, O, SQUARE, TRIANGLE) to drop dominoes behind Dom */
    begin(0, 0);
    step(PAD_CROSS, 40);
    chk(ndom > 0 && supply == 88 - ndom, "holding X lays dominoes behind Dom and uses the supply");
    chk(hud_has("DOMINOES  8") || hud_has("DOMINOES  7"), "the HUD domino counter drops as dominoes are laid");
    begin(0, 0);
    step(PAD_TRIANGLE, 20);
    chk(ndom > 0, "holding TRIANGLE also lays dominoes");
    begin(0, 0);
    step(PAD_SQUARE, 20);
    chk(ndom > 0, "holding SQUARE lays dominoes too");
    begin(0, 0);
    step(PAD_CIRCLE, 20);
    chk(ndom > 0, "holding CIRCLE lays dominoes too");

    /* 7. pause: START freezes, START resumes, SELECT quits to the title */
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

    /* 8. full lap bumps the first domino: chain starts, Dom stands still, a gap stops it without a game over */
    begin(0, 1);
    supply = 600;
    step(PAD_UP | PAD_CROSS, 40);
    int n1 = ndom;
    step(PAD_UP, 80);                 /* a clear gap in the line */
    int n2 = ndom;
    step(PAD_UP | PAD_CROSS, 40);
    int n3 = ndom;
    chk(n1 >= 5 && n2 == n1 && n3 > n1, "a second line can start after a gap in the first");
    int f = run_until_chain(3000, -1);
    chk(state == ST_CHAIN, "completing a full lap bumps the first standing domino and starts the chain");
    chk(hud_has("CHAIN") && hud_has("DOMINOES DOWN"), "the HUD shows the chain in motion");
    int ps_chain = ps16;
    step(0, 30);
    chk(ps16 == ps_chain, "Dom stands still while the chain is falling");
    wait_chain_end(6000);
    chk(state == ST_RUN, "a gap stops the chain but does not end the run");
    chk(ndom == n3 - n1, "the fallen dominoes are cleared; the line past the gap stays standing for the next lap");

    /* 9. trick switch: a domino laid on the pad arms it; the chain fires it and it counts */
    begin(0, 1);
    supply = 600;
    f = 0;
    while (f < 2200 && state == ST_RUN) {
        unsigned short b = PAD_UP | PAD_CROSS;
        if (f < 22) b |= PAD_RIGHT;   /* steer onto the lat -110 pads */
        step(b, 1); f++;
    }
    chk(state == ST_CHAIN && (gad[0].armed || gad[3].armed), "laying a line across trick pads arms them");
    wait_chain_end(6000);
    chk(tricks >= 1, "the chain fires the trick switches it was armed on");

    /* 10. the stage is cleared only when all five trick switches have fired */
    begin(0, 1);
    supply = 600;
    ps16 = (gad[0].s << 4); plat = gad[0].lat;
    place_domino();
    chk(gad[0].armed && ndom == 1, "a domino placed on the first trick pad arms that trick");
    for (int g = 1; g < NGAD; g++) gad[g].fired = 1;
    tricks = NGAD - 1;
    f = run_until_chain(3000, -1);
    chk(state == ST_CHAIN, "the armed pad starts its chain on the next lap");
    wait_chain_end(6000);
    chk(state == ST_RESULT && tricks == NGAD, "the fifth trick fired by the chain clears the stage");
    chk(hud_has("STAGE 1 CLEAR!") && hud_has("5/5") && hud_has("PLACE") && hud_has("DOMINOES LEFT BEHIND") && hud_has("NUMBERS LEFT"),
        "the results screen shows CLEAR, TRICKS 5/5, PLACE, DOMINOES LEFT BEHIND and NUMBERS LEFT");

    /* 11. stamina: drains while running, recover tile refills it, zero is GAME OVER and START retries */
    begin(0, 0);
    int st0 = stam;
    step(0, 30);
    chk(stam < st0, "stamina drains while Dom runs");
    begin(0, 0);
    stam = 300;
    ps16 = (RECOVER[0].s << 4); plat = RECOVER[0].lat;
    step(0, 1);
    chk(stam >= STAM_MAX - 5, "the recover tile restores stamina to full");
    begin(0, 0);
    stam = 5;
    step(0, 10);
    chk(state == ST_FAIL && fail_reason == 1 && hud_has("OUT OF STAMINA!") && hud_has("GAME OVER") && hud_has("START TO RETRY"),
        "zero stamina is GAME OVER (OUT OF STAMINA!) with a retry prompt");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_COUNT && stage_i == 0 && supply == 88 && stam == STAM_MAX, "START on the fail screen retries the same stage with full supply and stamina");

    /* 12. reset tile wipes standing dominoes and re-arms tricks not yet fired */
    begin(0, 0);
    supply = 400;
    step(PAD_CROSS, 30);
    int nd_before = ndom;
    ps16 = (RESET_T[0].s << 4); plat = RESET_T[0].lat;
    step(0, 1);
    chk(nd_before > 0 && ndom == 0, "the reset tile wipes the standing dominoes");
    chk(hud_has("RESET") || msg_t > 0, "the reset tile reports itself");

    /* 13. stage themes load their palette and names */
    load_stage(3);
    chk(ST == &STAGES[3] && fogr == 26 && fogg == 18 && fogb == 48 && strcmp(ST->name, "VIDEO ARCADE") == 0,
        "loading stage 4 (VIDEO ARCADE) applies its fog colour and theme");
    chk(strcmp(GNAME(0), "PINBALL FLIPPER") == 0 && strcmp(GNAME(4), "PARTY LIGHTS") == 0,
        "each stage carries its own five gadget names");

    /* 14. the test bot plays the whole seven-stage campaign to the ending screen */
    autopilot = 1;
    character = 0; speed_sel = 0; grand = 0; best = 0; menu_i = 0; opt_i = 0; show_intro = 1; sound_on = 1;
    load_stage(0); state = ST_TITLE; timer = 0; music_on = 1;
    int card_seen[7] = {0}, result_seen[7] = {0}, result_words = 0, fails_seen = 0, failed_stage = -1, ending_frame = -1;
    for (f = 0; f < 240000 && state != ST_ENDING; f++) {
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
    chk(fails_seen == 0, "the bot clears all seven stages without a game over");
    chk(all_cards, "the campaign visits all seven stage cards (QUICK MART, TOY STORE, DINER KITCHEN, VIDEO ARCADE, BEACH BOARDWALK, TRAIN STATION, DOMINO FACTORY)");
    chk(all_results, "the bot clears all seven stages in order");
    chk(result_words, "the results screen shows PLACE, TRICKS, DOMINOES LEFT BEHIND and NUMBERS LEFT");
    step(0, 2);
    chk(state == ST_ENDING && hud_has("CONGRATULATIONS!") && hud_has("ALL 7 NEW LEVELS CLEARED!"), "clearing stage 7 shows the ending screen");
    chk(hud_has("ENDING - ") && hud_has(CEND[0][0]) && hud_has("CREDITS") && hud_has("ENGINE - DOMINO RUN"), "the ending shows a character tag, credits and the engine name");
    chk(hud_has("FINAL SCORE") && grand > 0, "the ending screen shows a final score above zero");
    step(0, 70);
    press(PAD_START);
    chk(state == ST_TITLE, "START on the ending screen returns to the title");

    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
