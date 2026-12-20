/* skate64_rules.c - THPS rule checks against the real N64 skate step() (engine/skate64/source/skate64.c), run on the PC.
 * Built and run by tests/test_skate_thps.js. Each check prints "ok" or "FAIL" with a name. */
#include "../engine/skate64/source/skate64.c"
#include "../engine/skate64/source/nrg_data.c"
void h_present(const u16 *fb) { (void)fb; }
unsigned h_keys(void) { return 0; }
static unsigned char eep[64];
void h_save_read(void *p, int n) { for (int i = 0; i < n; i++) ((char *)p)[i] = eep[i]; }
void h_save_write(const void *p, int n) { for (int i = 0; i < n; i++) eep[i] = ((const char *)p)[i]; }
void h_blip(int hz, int ch) { (void)hz; (void)ch; }
void h_shot(int big) { (void)big; }
static int bad;
static void ck(const char *n, int c) { printf("%s %s\n", c ? "ok  " : "FAIL", n); if (!c) bad++; }
static unsigned prev;
static void tick(unsigned kh) { unsigned kd = kh & ~prev, ku = prev & ~kh; prev = kh; step(kh, kd, ku); }
static void fresh(void) { reset_run(); prev = 0; msg_t = 0; spd = 0.06f; }   /* the park spawn: flat ground, below ramp-launch speed */
static void land_from_vert(void) { air = 1; vert = 1; vturn_done = 1; sy = 0.05f; vy = -0.05f; spin = 0; bs = 0; air_t = 30; }
int main(void)
{
    load_cfg(); load_campaign(); load_coach(); car_load();
    /* 1. repeats decay 100/75/50/25 */
    fresh(); add_trick("KICKFLIP", 100); add_trick("KICKFLIP", 100); add_trick("KICKFLIP", 100); add_trick("KICKFLIP", 100); add_trick("KICKFLIP", 100);
    ck("a repeated trick scores 100%, 75%, 50%, then 25%", combo_pts == 100 + 75 + 50 + 25 + 25 && combo_n == 5);
    /* 2. special fills per trick, not on bank; an idle meter drains; a bail empties it */
    fresh(); add_trick("HEELFLIP", 100); ck("the special meter fills as tricks are done", special > 0 && score == 0);
    fresh(); special = 50; for (int i = 0; i < 200; i++) tick(KEY_DOWN); ck("an idle special meter drains slowly", special < 50 && special > 30);
    fresh(); special = 100; add_trick("OLLIE", 10); bail(); ck("a bail loses the combo and empties the special meter", special == 0 && combo_n == 0);
    /* 3. landing keeps the combo alive for a moment, then banks */
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; add_trick("KICKFLIP", 100); tick(0);
    ck("landing does not bank the combo at once", air == 0 && combo_n == 1 && score == 0);
    for (int i = 0; i < 20; i++) tick(0); ck("the combo banks after the landing window", combo_n == 0 && score == 100);
    /* 4. vert landing -> revert -> manual -> keeps going (the THPS link) */
    fresh(); land_from_vert(); add_trick("MELON", 100); tick(0); int lnd = air == 0;
    tick(KEY_R); int rev = combo_n == 3 && strstr(combo_str, "REVERT") != 0;
    for (int i = 0; i < 6; i++) tick(0);
    tick(KEY_L | KEY_UP); int man = manual != 0 && combo_n == 4;
    for (int i = 0; i < 15; i++) tick(KEY_L | KEY_UP);   /* short: holding UP the whole time tips the balance over */
    ck("vert landing then R gives a REVERT inside the same combo", lnd && rev);
    ck("revert into manual keeps the combo going", man && score == 0 && combo_n == 4);
    tick(0); for (int i = 0; i < 25; i++) tick(0); ck("stepping off the manual banks after the window", combo_n == 0 && score > 0);
    /* 5. revert only after a vert landing */
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; vert = 0; add_trick("OLLIE", 10); tick(0); tick(KEY_R);
    ck("no revert after a flat landing", strstr(combo_str, "REVERT") == 0);
    /* 6. manual into ollie carries on; a plain landing into ollie starts a new combo */
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; add_trick("KICKFLIP", 100); tick(0); tick(KEY_A); tick(0);
    ck("an ollie after a plain landing banks the old combo first", score == 100 && combo_n == 1);
    fresh(); tick(KEY_L | KEY_UP); for (int i = 0; i < 10; i++) tick(KEY_L | KEY_UP); tick(KEY_A); tick(0);
    ck("manual into ollie keeps the combo", score == 0 && combo_n == 2 && air);
    /* 7. landing mid-flip bails */
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; bs = 300; tick(0); ck("landing before the flip comes round bails", bail_t > 0);
    /* 8. landing sideways bails, landing a clean 180 keeps the heading */
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; spin = 90; tick(0); ck("landing sideways bails", bail_t > 0);
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; yaw = 0; spin = 180; tick(0); ck("a 180 lands (fakie) and scores 180 SPIN", bail_t == 0 && strstr(combo_str, "180 SPIN"));
    /* 9. grab variety and flip variety */
    fresh(); air = 1; sy = 3; vy = 0.1f; tick(KEY_Y | KEY_UP); ck("UP + grab is a NOSEGRAB", strstr(combo_str, "NOSEGRAB") != 0);
    fresh(); air = 1; sy = 3; vy = 0.1f; tick(KEY_B | KEY_DOWN | KEY_LEFT); ck("DOWN-LEFT + flip is a HARDFLIP", strstr(combo_str, "HARDFLIP") != 0);
    fresh(); tick(KEY_A); tick(KEY_A | KEY_UP); tick(KEY_UP); ck("UP on the ollie is a NOLLIE", strstr(combo_str, "NOLLIE") != 0);
    /* 10. specials: air, grind, manual */
    fresh(); special = 100; air = 1; sy = 3; vy = 0.1f; tick(KEY_Y); tick(KEY_Y | KEY_B); ck("full meter: grab + flip is the special", strstr(combo_str, "JABRONI DRIVER") && special < 60);
    fresh(); special = 100; tick(KEY_L | KEY_UP | KEY_Y); ck("full meter: grab + manual is a special manual", strstr(combo_str, "CASPER") && special < 50);   /* spent, then refilled a little by the special itself */
    /* 11. lip trick on the coping (if the park has quarter pipes) */
    fresh(); if (PK->qh > 0) { air = 1; vert = 1; sz = AZ - 2.2f; sx = 0; sy = PK->qh + 0.1f; vy = 0; tick(KEY_X); ck("Z at the coping in vert is a lip stall", grind >= 0 && gtype == 5);
        for (int i = 0; i < 10; i++) tick(KEY_X); tick(KEY_A); ck("A drops back in from the lip", grind < 0 && air && strstr(combo_str, "DROP IN")); }
    else ck("park 0 has quarter pipes for the lip test", 0);
    /* 11b. two flips in one air: the old guard would not allow a flip until the first had stopped turning */
    fresh(); air = 1; sy = 3; vy = 0.1f; for (int i = 0; i < 5; i++) tick(0); tick(KEY_B);
    for (int i = 0; i < 5; i++) tick(0); tick(KEY_B);
    ck("a second flip in the same air is a DOUBLE", combo_n == 2 && strstr(combo_str, "DOUBLE") != 0);
    /* 11c. Z drops back in from the lip, so holding it cannot stick the board to the coping */
    fresh(); if (PK->qh > 0) { air = 1; vert = 1; sz = AZ - 2.2f; sx = 0; sy = PK->qh + 0.1f; vy = 0; tick(KEY_X); int got = grind >= 0;
        tick(0); tick(KEY_X); ck("Z drops back in from the lip", got && grind < 0 && air && vert); }
    /* 12. wall ride */
    fresh(); air = 1; vert = 0; sy = 1.0f; vy = 0.05f; sx = AX - 0.85f; yaw = 90; spd = 0.12f; tick(KEY_X); ck("Z into the side wall in the air is a WALL RIDE", wr_t > 0 && strstr(combo_str, "WALL RIDE"));
    /* 13. time up waits for the landing */
    fresh(); timer = 2; air = 1; sy = 2.0f; vy = 0.05f; add_trick("KICKFLIP", 100); for (int i = 0; i < 5; i++) tick(0);
    int still = !finished; for (int i = 0; i < 200 && !finished; i++) tick(0);
    ck("time up waits for the combo in the air to land", still && finished && score > 0);
    /* 15. WP-7.160 movement rules */
    fresh(); for (int i = 0; i < 2; i++) tick(KEY_A); tick(0); float vy_short = vy;
    fresh(); for (int i = 0; i < 30; i++) tick(KEY_A); tick(0); float vy_long = vy;
    ck("a longer crouch gives a higher ollie", vy_long > vy_short + 0.015f && air);
    fresh(); for (int i = 0; i < 15; i++) tick(0); float spd_auto = spd;
    fresh(); for (int i = 0; i < 15; i++) tick(KEY_UP); ck("UP pushes faster than auto-roll", spd > spd_auto + 0.01f);
    fresh(); air = 1; sy = 3; vy = 0.1f; yaw = 0; tick(KEY_LEFT); tick(0); tick(KEY_LEFT);
    ck("double-tap LEFT in the air starts a quick 180", q180_t > 0);
    fresh(); air = 1; sy = 3; vy = 0.1f; bs = 100; tick(KEY_R); ck("R in the air levels the board faster", lv_t > 0 && fabsf(bs) < 80.0f);
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; yaw = 0; spin = 180; tick(0); ck("a 180 landing marks switch stance", sw == 1 && bail_t == 0);
    fresh(); sw = 1; add_trick("TEST", 100); ck("switch tricks score a 10% bonus", combo_pts == 110);
    fresh(); air = 1; sy = 3; air_t = 60; spin = 90; bail(); ck("a high-fall bail is longer than a low one", bail_tot == 77 && bail_getup == 35);
    fresh(); air = 1; sy = 0.05f; vy = -0.05f; xfer_spine = 1; xfer_done = 1; tick(0); ck("a spine transfer is paid on landing", strstr(combo_str, "SPINE TRANSFER") != 0);
    fresh(); tick(KEY_L | KEY_UP); for (int i = 0; i < 10; i++) tick(KEY_L | KEY_UP); float sman = spd; tick(KEY_L); for (int i = 0; i < 10; i++) tick(KEY_L); ck("manuals bleed a little speed", manual && spd < sman);
    /* 14. career: unlocks, best scores, skater, checksum, ending (the N64 Glorified Crew career, saved to EEPROM) */
    car_load(); ck("a fresh career has only level 1 open and no ending", car_unlocked() == 1 && !car_all_clear() && CAR.ending == 0);
    CAR.goals[0] = 2; CAR.hi[0] = 4321; skater_sel = 3; car_save(); memset(&CAR, 0, sizeof CAR); skater_sel = 0; car_load();
    ck("progress and the chosen skater survive a save and load", CAR.goals[0] == 2 && CAR.hi[0] == 4321 && skater_sel == 3 && car_unlocked() == 2);
    CAR.goals[1] = 1; CAR.goals[2] = 4; ck("each cleared level opens the next", car_unlocked() == 4);
    ck("level 4 is only open once 1 to 3 are cleared", (CAR.goals[2] = 0, car_unlocked() == 3));
    CAR.goals[2] = 1; CAR.goals[3] = 7; ck("all four cleared means the ending", car_all_clear());
    eep[8] ^= 0x55; car_load(); ck("a corrupt save is thrown away, not trusted", car_unlocked() == 1 && skater_sel == 0);
    printf("%s\n", bad ? "SOME FAILED" : "ALL OK"); return bad ? 1 : 0;
}
