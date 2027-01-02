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

/* ---------------------------------------------------------------- movie stand-in ---- */
/* The host has no CD video or MDEC.  By default there are no films on the host disc (movie_has = 0), so the engine
 * keeps its in-engine opening, ending and staff roll.  The movie checks set host_movie_has = 1 and record the
 * files movie_play() was asked for; host_movie_ret is 0 for a film that played to its end and 1 for one skipped. */
static int host_movie_has, host_movie_ret;
static char host_movie_log[512];
static void host_movie_reset(int has, int ret) { host_movie_has = has; host_movie_ret = ret; host_movie_log[0] = 0; }
int movie_has(const char *file) { (void)file; return host_movie_has; }
int movie_play(const char *file, int (*skip_cb)(void), void *work, int work_len) {
    int n = (int)strlen(host_movie_log);
    (void)skip_cb; (void)work; (void)work_len;
    if (n + (int)strlen(file) + 2 < (int)sizeof host_movie_log) { strcat(host_movie_log, file); strcat(host_movie_log, ";"); }
    return host_movie_ret;
}

/* ---------------------------------------------------------------- stand-in assets ---- */
/* ds/tests/domino2_host_assets.c defines them in the exporter's formats and fills them; it is a separate
 * translation unit so the compiler cannot fold the engine's const reads back to the initial zeros. */
void domino2_build_assets(void);
static const int CH_NV[6] = {90, 120, 98, 88, 120, 92};   /* the disc's vertex counts (C13.TMD entries 0-4) and AIDOM's own mesh */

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
extern const unsigned char floor7_bin[16], props7_bin[16384];
extern const unsigned char s7_0_bin[4], s7_1_bin[4], s7_2_bin[4], s7_3_bin[4], s7_y256_bin[4], pal7_bin[4];
extern const unsigned char aidom_bin[8192], aidom_tex_bin[32768], anim_6_bin[8192];
extern const unsigned char floor8_bin[16], props8_bin[16384];
extern const unsigned char s8_0_bin[4], s8_1_bin[4], s8_2_bin[4], s8_3_bin[4], s8_y256_bin[4], pal8_bin[4];
static const unsigned char vag_stub[16384];   /* MOV/MUSIC.VAG stand-in (two zero chunks; the host drive serves data reads) */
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
        {"STG6\\FLR7.BIN", floor7_bin, sizeof floor7_bin}, {"STG6\\PRP7.BIN", props7_bin, sizeof props7_bin},
        {"STG6\\S70.BIN", s7_0_bin, sizeof s7_0_bin}, {"STG6\\S71.BIN", s7_1_bin, sizeof s7_1_bin}, {"STG6\\S72.BIN", s7_2_bin, sizeof s7_2_bin},
        {"STG6\\S73.BIN", s7_3_bin, sizeof s7_3_bin}, {"STG6\\S7Y.BIN", s7_y256_bin, sizeof s7_y256_bin}, {"STG6\\PAL7.BIN", pal7_bin, sizeof pal7_bin},
        {"STG8\\FLR8.BIN", floor8_bin, sizeof floor8_bin}, {"STG8\\PRP8.BIN", props8_bin, sizeof props8_bin},
        {"STG8\\S80.BIN", s8_0_bin, sizeof s8_0_bin}, {"STG8\\S81.BIN", s8_1_bin, sizeof s8_1_bin}, {"STG8\\S82.BIN", s8_2_bin, sizeof s8_2_bin},
        {"STG8\\S83.BIN", s8_3_bin, sizeof s8_3_bin}, {"STG8\\S8Y.BIN", s8_y256_bin, sizeof s8_y256_bin}, {"STG8\\PAL8.BIN", pal8_bin, sizeof pal8_bin},
        {"MOV\\MUSIC.VAG", &vag_stub, sizeof vag_stub},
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
/* press START on the results screen and confirm NAME ENTRY! (a new best score asks for the name first) */
static void leave_results(void) { step(0, 70); press(PAD_START); if (state == ST_NAME) press(PAD_START); }

/* back to a fresh title screen, then walk the front end the way a player does: title -> menu -> START ->
 * SELECT CHARACTER -> SELECT NUMBER -> SELECT SPEED -> stage card -> run. */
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
    press(PAD_START);                                  /* stage card -> run at once */
}
/* another stage's data in the same run (stage 2 carries all five tile kinds; stage 1's tiles are its decoded original ones) */
static void stage_data(int n) { load_stage(n); reset_level(); }
/* a player for the original's rules: lays a line that ends on the next open trick switch, steers onto the
 * switch's lane to set it, goes for a recover tile when stamina is low, keeps off the reset tiles, steers into a
 * branch that still holds an open switch, and steers into the first standing domino's lane to bump it after a lap. */
static unsigned short bot_pad(void) {
    if (state != ST_RUN) return 0;
    int r = route, ps = cur_s(PS), tgt = 0, lay = 0, recover = 0, avoid = 0, take = 0;
    if (stam < day_max() * 2 / 3) {                  /* recover tile on this route: the next unused one, a little ahead */
        int best = 1800;
        for (int i = 0; i < cp->ntile; i++) if (tiles[i].route == r && tiles[i].kind == TK_RECOVER && !tiles[i].used) {
            int ds = sdiff_r(r, tiles[i].s, ps); if (ds >= -20 && ds < best) { best = ds; tgt = tiles[i].lat; recover = 1; }
        }
    }
    if (!recover) {                                  /* keep off the reset tiles */
        for (int i = 0; i < cp->ntile; i++) if (tiles[i].route == r && tiles[i].kind == TK_RESET) {
            int ds = sdiff_r(r, tiles[i].s, ps);
            /* keep clear of the reset tile until well past it: the dominoes are laid in the walker's own lane now, so
             * steering straight back to a lane-0 pad right after the tile would drive over it */
            if (ds >= -140 && ds < 560 && plat - tiles[i].lat < 130 && tiles[i].lat - plat < 130) { tgt = tiles[i].lat >= 0 ? -100 : 100; avoid = 1; }
        }
    }
    if (!recover && !avoid && r == 0) {              /* a branch with an open switch: steer to its side before the fork */
        int lm = cp->lane > 120 ? cp->lane - 40 : cp->lane;
        for (int k = 0; k < cp->nbr; k++) {
            const br_t *b = &cp->br[k]; int open = 0;
            for (int g = b->gad0; g < b->gad0 + b->ngad; g++) if (!gad[g].armed && !gad[g].fired) open = 1;
            if (!open && ndom > 0 && dom[0].state == 0 && dom[0].route == k + 1) open = 1;   /* the first line sits on this branch: go back to bump it */
            if (!open) continue;
            int ds = b->fork_s - ps; if (ds < 0) ds += cp->len;
            if (ds < 900) { tgt = b->side * lm; take = 1; }
        }
    }
    if (!recover && !avoid && !take) {
        int best = 1500, found = 0;                  /* steer to an open switch on this route, lay the last stretch before it */
        for (int g = 0; g < cp->ngad; g++) if (gad[g].route == r && !gad[g].armed && !gad[g].fired) {
            int ds = sdiff_r(r, gad[g].s, ps); if (ds >= 0 && ds < best) { best = ds; tgt = gad[g].lat - RAIL_OFF; found = 1; lay = ds < 950; }
        }
        if (!lay) {                                  /* a domino may land just past the switch; keep laying for that */
            for (int g = 0; g < cp->ngad; g++) if (gad[g].route == r && !gad[g].armed && !gad[g].fired) {
                int ds = sdiff_r(r, gad[g].s, ps); if (ds <= 0 && ds > PAD_ALONG) { lay = 1; tgt = gad[g].lat - RAIL_OFF; found = 1; }
            }
        }
        if (!found && ndom > 0) {                  /* come round into the lane beside the first standing domino on this route (a branch may hold the very first line) */
            int di;
            for (di = 0; di < ndom; di++) if (dom[di].state == 0 && dom[di].route == r) { tgt = dom[di].lat - RAIL_OFF; break; }
        }
    }
    if (!recover && !avoid && !take && r == 0) {     /* not this branch: keep the lane off its side at a fork */
        int lm = cp->lane > 120 ? cp->lane - 40 : cp->lane;
        for (int k = 0; k < cp->nbr; k++) {
            const br_t *b = &cp->br[k];
            int ds = b->fork_s - ps; if (ds < 0) ds += cp->len;
            if (ds >= 700 || tgt * b->side <= 0) continue;
            int before = 0;                          /* an open main switch lies before the fork: take it first */
            for (int g = 0; g < cp->ngad; g++) if (gad[g].route == 0 && !gad[g].armed && !gad[g].fired) {
                int dg = sdiff_r(0, gad[g].s, ps); if (dg >= 0 && dg < ds) before = 1;
            }
            if (!before) tgt = -b->side * (lm / 2);
        }
    }
    unsigned short held = lay ? PAD_CROSS : 0;
    {   /* A3: the bot plays by the stage's rule like a player watching the rule cue: on the flipped arcade screen
         * (RULE_MIRROR) LEFT and RIGHT are swapped, in the high tide (RULE_TIDE) the water steers, and on a
         * kitchen spill (RULE_SPILL) a steering tap builds sideways speed that coasts */
        int want_r = plat < tgt - 6, want_l = plat > tgt + 6;
        int nr = frame_no + 1;
        if (cp->rule == RULE_MIRROR) { if ((nr / 300) & 1) { int t = want_r; want_r = want_l; want_l = t; } }
        else if (cp->rule == RULE_TIDE && cp->rlen > 0) { if ((nr % cp->rlen) < 120) want_r = want_l = 0; }
        else if (cp->rule == RULE_SPILL && last_rule_msg == 3) {
            if (plat < tgt - 35) want_r = 1; else if (plat > tgt + 35) want_l = 1; else { want_r = 0; want_l = 0; }
        }
        if (want_r) held |= PAD_RIGHT; else if (want_l) held |= PAD_LEFT;   /* +lat is screen right */
    }
    return held;
}
static int bot_play(int max) {
    int f = 0;
    while (f < max && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
    return f;
}
/* the core loop as the owner describes it: one domino on every flashing trick pad of the main loop, in course
 * order, then one lap bump - the cutscene reactions must chain every trick in one go. */
static int lay_main_pads(void) {
    int n = 0, used[MAXGAD];
    for (int g = 0; g < cp->ngad; g++) used[g] = gad[g].route != 0;
    for (;;) {
        int best = -1;
        for (int g = 0; g < cp->ngad; g++) if (!used[g] && (best < 0 || gad[g].s < gad[best].s)) best = g;
        if (best < 0) break;
        used[best] = 1; n++;
        for (int k = 0; k < 2 && !gad[best].armed; k++) {
            reel_t = 0; stall_t = 0; tilefx = 0; drag_t = 0; fast_t = 0; slow_t = 0;
            route = 0; fork_us = 0; plat = gad[best].lat - RAIL_OFF;
            ps16 = (gad[best].s - 12 - k * 18) << 4;
            step(PAD_CROSS, 2);
        }
    }
    return n;
}
/* run the lap bump in the first domino's lane and hold on until the whole chain (cutscenes and all) is done;
 * returns the frame count, 0 if the bump did not start a chain */
static int run_full_chain(int *maxtricks, int *saw_clear, int *req_at_clear) {
    int f = 0;
    *maxtricks = 0; *saw_clear = 0; *req_at_clear = 0;
    stam = STAM_MAX; route = 0; fork_us = 0; plat = dom[0].lat - RAIL_OFF;
    ps16 = (dom[0].us + cp->len - 60) << 4;
    while (f < 600 && state == ST_RUN && !chain_on) { step(0, 1); f++; }
    if (!chain_on) return 0;
    f = 0;
    while (f < 12000 && (state == ST_CHAIN || state == ST_CUT)) {
        step(0, 1); f++;
        if (chain_tricks > *maxtricks) *maxtricks = chain_tricks;
        if (cleared) { *saw_clear = 1; *req_at_clear = req_done; }
    }
    return f;
}
/* one-shot lap: the player holds a lay button the whole lap and keeps to lane 0, only steering round the reset
 * tiles that sit near lane 0.  Every switch pad of the main loop is within PAD_SIDE of the lane-0 rail, so the
 * one continuous line arms them all.  The lap ends when Dom comes round and bumps the first domino (chain_on).
 * Returns the number of dominoes the lap took. */
static unsigned short lane0_pad(void) {
    /* the one-shot lap line holds the centre lane: plat 0 puts the domino row at lat 100.  It steps one column
     * aside for a reset tile in the centre lane (the row then runs at lat 0, a diagonal 141 step the chain
     * reaches); no branch is picked from the centre lane. */
    int tgt = 0;
    for (int i = 0; i < cp->ntile; i++) if (tiles[i].route == route && tiles[i].kind == TK_RESET) {
        int ds = sdiff_r(route, tiles[i].s, cur_s(PS));
        if (ds > -60 && ds < 420 && plat - tiles[i].lat < 130 && tiles[i].lat - plat < 130) tgt = tiles[i].lat >= 0 ? -100 : 100;
    }
    unsigned short held = PAD_CROSS;
    if (plat < tgt - 6) held |= PAD_RIGHT; else if (plat > tgt + 6) held |= PAD_LEFT;   /* +lat is screen RIGHT */
    return held;
}
static int lap_lay(void) {
    int f = 0, n0 = ndom;
    plat = 0;
    while (f < 8000 && state == ST_RUN && !chain_on) { step(lane0_pad(), 1); f++; }
    return ndom - n0;
}
/* play the chain out from the lap bump to its end; returns the frame count */
static int finish_chain(int *maxtricks, int *saw_clear, int *req_at_clear) {
    int f = 0;
    *maxtricks = 0; *saw_clear = 0; *req_at_clear = 0;
    while (f < 12000 && (state == ST_CHAIN || state == ST_CUT)) {
        step(0, 1); f++;
        if (chain_tricks > *maxtricks) *maxtricks = chain_tricks;
        if (cleared) { *saw_clear = 1; *req_at_clear = req_done; }
    }
    return f;
}
/* the first stretch of the main loop between s = lo and s = hi that is clear of floor tiles (a tile reaches +-70 along
 * the course and +-60 to the side; the margin is generous so measured speed and steering runs do not touch one) */
static int free_s_in(int lo, int hi) {
    const part_t *pp = cp;
    if (lo < 300) lo = 300;
    if (hi > pp->len - 300) hi = pp->len - 300;
    for (int s = lo; s <= hi; s += 25) {
        int ok = 1;
        for (int i = 0; i < pp->ntile && ok; i++) {
            if (tiles[i].route != 0) continue;
            int d = sdiff_r(0, tiles[i].s, s);
            if (d > -260 && d < 260 && tiles[i].lat > -200 && tiles[i].lat < 200) ok = 0;
        }
        if (ok) return s;
    }
    return -1;
}
/* trigger a stage directly from the host (no front end) and stand Dom on the course */
static void warp_stage(int s) {
    load_stage(s); reset_level(); state = ST_RUN; timer = 0; route = 0; fork_us = 0;
    reel_t = 0; stall_t = 0; tilefx = 0; drag_t = 0; fast_t = 0; slow_t = 0;
    ps16 = 0; plat = 0; stam = STAM_MAX;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    domino2_build_assets();
    host_cd_file = host_cd_asset;
    game_init();

    /* ---- 1. boot: the memory-card notice (B7), then the title screen ---- */
    step(0, 10);
    chk(state == ST_NOTICE, "the boot memory-card notice shows first, after the NOTAREAL splash");
    step(0, 22);
    step(0, 22);
    chk(state == ST_TITLE, "the game boots to the title screen after the boot notice (about 30 frames)");
    { reset_level(); state = ST_NOTICE; timer = 0; step(0, 9); press(PAD_START);
      chk(state == ST_TITLE, "any button skips the boot notice to the title after a moment"); }
    chk(nchar == 5, "all five characters load from the character file");
    chk(NCHAR == 6 && charO[5].h && charO[5].h->nv == CH_NV[5], "AIDOM, the sixth character, loads his own 92-vertex mesh (built-in aidom.bin)");
    chk(!strcmp(CNAME[5], "AIDOM") && CDEF[5][0] == 1 && CDEF[5][1] == 0 && CTHM[5][2] > CTHM[5][0], "AIDOM is in the select tables: his name, the 1-0 number and his chrome-cyan theme colour");
    chk(frame_no > 0 && nui == 0, "the 2D tile queue is emptied every frame");

    /* ---- the opening cinematic, once a boot, after the title (the original plays its opening before the menu) ---- */
    step(0, 40);
    press(PAD_START);
    chk(host_ot_prims > 0, "the renderer emits primitives on the host");
    chk(state == ST_INTRO && intro_done, "any button on the title opens the opening cinematic");
    {
        int t0 = timer, f = 0;
        while (f < 6) { step(0, 30); f++; if (state != ST_INTRO) break; }
        chk(state == ST_INTRO && timer > t0, "the opening cinematic plays on its own, shot after shot");
    }
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "START skips the opening cinematic to the menu");

    /* ---- 2. the menu (START / RESTART X0 / OPTION) and the original's OPTION screens ---- */
    press(PAD_CIRCLE);
    chk(state == ST_TITLE, "CIRCLE (the original's exit button) on the menu goes back to the title");
    press(PAD_START);
    press(PAD_CIRCLE);
    chk(state == ST_TITLE, "the title goes straight to the menu after the opening, and CIRCLE exits the menu back to the title");
    press(PAD_START); press(PAD_TRIANGLE);
    chk(state == ST_SELECT, "TRIANGLE is an OK button on the menu (the original's OK group: X, square, triangle, START)");
    press(PAD_CIRCLE);
    chk(state == ST_MENU, "CIRCLE is the exit button on SELECT CHARACTER");
    press(PAD_CIRCLE);
    chk(state == ST_TITLE, "CIRCLE on the menu goes back to the title");
    continues = 0;                                     /* the menu OK above started a new game; back to the fresh boot state */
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
    press(PAD_CIRCLE);
    chk(state == ST_OPTIONS, "CIRCLE (exit) leaves the sound mixer");
    press(PAD_DOWN);
    press(PAD_TRIANGLE);
    chk(state == ST_HOWTO && howto_page == 0, "TRIANGLE (an OK button) on BUTTON ASSIGN opens the button pages");
    step(0, 14); press(PAD_CIRCLE);
    chk(state == ST_OPTIONS, "CIRCLE (exit) leaves the button pages");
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
    step(0, 14); press(PAD_CIRCLE);
    chk(state == ST_OPTIONS, "CIRCLE leaves the ranking screen");
    press(PAD_UP);
    chk(opt_i == 5, "UP from SCORE RANKING wraps to the new OPENING row");
    press(PAD_CROSS);
    chk(state == ST_INTRO && timer < 20, "X on OPENING replays the opening cinema");
    step(0, 12); press(PAD_START);
    chk(state == ST_OPTIONS && opt_i == 5, "skipping the opening from OPTION goes back to OPTION");
    press(PAD_CROSS);
    chk(state == ST_INTRO, "OPENING can be replayed again after the first viewing");
    step(0, INTRO_LEN + 4);
    chk(state == ST_OPTIONS && opt_i == 5, "the opening returns to OPTION when it runs out");
    press(PAD_UP);
    chk(opt_i == 4 && !map_on, "UP moves to the MINI-MAP row, which starts OFF as in the original");
    press(PAD_CROSS);
    chk(opt_i == 4 && map_on, "X on MINI-MAP turns the optional course map ON");
    press(PAD_CROSS);
    chk(opt_i == 4 && !map_on, "X again turns the mini-map back OFF");
    press(PAD_DOWN);
    chk(opt_i == 5, "DOWN from MINI-MAP moves to OPENING");
    press(PAD_DOWN);
    chk(opt_i == 0, "DOWN from OPENING wraps back to SCORE RANKING");
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "START on OPTION returns to the menu with START selected");

    /* ---- 3. SELECT CHARACTER: only Mr. and Miss Domino start unlocked; LEFT/RIGHT skip the locked three ---- */
    to_select();
    chk(state == ST_SELECT, "START on the menu opens SELECT CHARACTER");
    chk(camy == py + SEL_H, "the select screen frames the real 3D character on the mat");
    chk(unlocked[0] && unlocked[1] && !unlocked[2] && !unlocked[3] && !unlocked[4] && !unlocked[5], "only Mr. and Miss Domino start unlocked (AIDOM too: he stays locked)");
    press(PAD_RIGHT);
    chk(character == 1, "right picks the next unlocked character");
    press(PAD_RIGHT);
    chk(character == 0, "locked characters are skipped: right from Miss Domino wraps to Mr. Domino");
    press(PAD_LEFT);
    chk(character == 1, "left from Mr. Domino picks Miss Domino");
    press(PAD_LEFT);
    chk(character == 0, "left skips the locked characters back to Mr. Domino");
    unlocked[2] = unlocked[3] = unlocked[4] = 1;       /* unlock the other three heroes for the mesh and play tests */
    press(PAD_RIGHT);
    chk(character == 1, "with the five heroes unlocked right picks the next character");
    press(PAD_RIGHT);
    chk(character == 2, "and the next one is Bruce");
    press(PAD_LEFT);
    chk(character == 1, "left goes back");
    press(PAD_LEFT);
    chk(character == 0, "back on Mr. Domino");
    press(PAD_LEFT);
    chk(character == 4, "with AIDOM locked left from Mr. Domino skips him and picks D-M-?0, the fifth character");
    press(PAD_RIGHT);
    chk(character == 0, "right from D-M-?0 skips the locked AIDOM and wraps to Mr. Domino");
    unlocked[5] = 1;                                   /* the four heroes are in: AIDOM joins the select screen */
    press(PAD_LEFT);
    chk(character == 5, "left from Mr. Domino wraps to AIDOM now that he is unlocked");
    press(PAD_RIGHT);
    chk(character == 0, "right from AIDOM wraps back to Mr. Domino");
    {
        int meshes = 1, anims = 1, names = 1;
        for (int c = 0; c < NCHAR; c++) {
            for (int i = 0; i < 6 && character != c; i++) press(PAD_RIGHT);
            step(0, 2);
            if (charO[c].h->nv != CH_NV[c]) meshes = 0;
            /* the clip's morphing vertex count must equal that character's own mesh (Miss Domino 120, not 90) */
            if (nclip < 1 || clipnv[0] != CH_NV[c]) anims = 0;
            if (CNAME[c][0] == 0) names = 0;
        }
        chk(meshes, "each character selects its own real mesh");
        chk(anims, "each character loads its own animation file");
        chk(names, "each character has a name for the select screen");
    }
    for (int i = 0; i < 6 && character != 0; i++) press(PAD_RIGHT);
    press(PAD_CIRCLE);
    chk(state == ST_MENU, "CIRCLE on SELECT CHARACTER goes back to the menu");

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
    press(PAD_CIRCLE);
    chk(state == ST_SELECT, "CIRCLE on SELECT NUMBER goes back to the character");

    /* ---- 5. SELECT SPEED and the stage card ---- */
    begin(0, 0);
    chk(state == ST_RUN && speed_sel == 0, "the SLOW selection reaches the run through the stage card at once");
    chk(supply == 88, "stage 1 starts with the original's 88 dominoes: stock pressure (a whole-lap line needs more)");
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
    press(PAD_CIRCLE);
    chk(state == ST_SPEED, "CIRCLE on the stage card goes back to SELECT SPEED");

    /* ---- 6. the original's run: Dom runs by himself, steers, speeds up, slows down and lays while a face button is held ---- */
    begin(0, 0);
    plat = -100; step(0, 12);                       /* a clear lane: off the centre drag tile and off the side reset tiles */
    {
        int p0;
        p0 = ps16; step(0, 10);
        chk(ps16 > p0 && state == ST_RUN, "Dom runs on his own - no button is needed to keep going");
        chk(plat == -100, "Dom keeps his lane when no direction is held");
        p0 = plat; step(PAD_LEFT, 4); chk(plat < p0, "LEFT moves Dom left across the course");
        p0 = plat; step(PAD_RIGHT, 8); chk(plat > p0, "RIGHT moves him back the other way");
        { int a0 = ps16; step(PAD_UP, 5); int fast = ps16 - a0; step(0, 10); a0 = ps16; step(PAD_DOWN, 5); int slow = ps16 - a0;
          chk(fast > slow, "UP speeds Dom up and DOWN slows him down"); }
    }
    /* the original's speed score (measured on the disc): UP earns 1 point every 2 frames, DOWN loses 1 every 2
     * frames, normal speed is flat, the score never goes below 0 and stops at 999,999 */
    begin(0, 0);
    plat = -200; step(0, 20);
    chk(score == 0, "at normal speed with no throttle the score does not change");
    begin(0, 0);
    plat = -200; step(PAD_UP, 20);
    chk(score == 10, "holding UP earns 1 point every 2 frames");
    begin(0, 0);
    plat = -200; score = 20; step(PAD_DOWN, 20);
    chk(score == 10, "holding DOWN loses 1 point every 2 frames");
    begin(0, 0);
    plat = -200; score = 0; step(PAD_DOWN, 20);
    chk(score == 0, "the score never goes below zero");
    begin(0, 0);
    plat = -200; score = SCORE_MAX - 5; step(PAD_UP, 20);
    chk(score == SCORE_MAX, "the score is capped at the original's 999,999");
    score = 0;
    begin(0, 0);
    plat = -300; step(0, 50);
    step(PAD_SQUARE, 90);
    chk(ndom > 3, "holding a face button lays dominoes behind him on the 100-unit cell grid");
    chk(dom[0].lat == rail_lat(plat) && (dom[0].s % CELL) == 0 && (dom[1].s - dom[0].s == CELL),
        "the line is one domino per 100-unit cell, in the walker's own lane column right behind him");
    chk(supply == STAGES[0].supply0 - ndom, "each domino laid takes one from the counter");
    chk(state == ST_RUN && tricks == 0, "there is no finish line: reaching the end of the course is not a clear");
    begin(0, 0);
    plat = -300; step(0, 50);
    step(PAD_CROSS, 20); { int n_rel = ndom; step(0, 30);
    chk(n_rel >= 2 && ndom == n_rel, "letting go of the button stops the line: no more dominoes are laid"); }

    /* ---- 7. a full lap, then bumping the first domino starts the chain; Dom stands still while it falls ---- */
    begin(0, 0);
    plat = 0; step(0, 12);                  /* the centre lane is clear: no side tile, no intruder reach, no branch */
    {
        int f = 0, p0;
        step(PAD_CROSS, 70);                        /* a short line at the start, clear lane */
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
        step(PAD_CROSS, 60);                        /* first line */
        step(0, 40);                                /* no button: the gap */
        step(PAD_CROSS, 60);                        /* second line */
        total_dom = ndom;
        chk(total_dom >= 6, "two separate lines are laid with a gap between them");
        while (f < 3000 && state != ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_CHAIN, "the full lap starts the chain at the first domino");
        f = 0; while (f < 600 && state == ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_RUN, "the chain stops at the gap and the run goes on - no game over");
        chk(ndom > 0 && ndom < total_dom, "the fallen line is gone and the line beyond the gap stays standing");
        chk(state == ST_RUN && run_intro_t >= 82, "the READY/GO banners do not replay when the chain ends without a clear");
    }

    /* ---- 9. stamina drains, the recover tile refills it, zero is GAME OVER and START retries the stage ---- */
    begin(0, 0);
    { int s0 = stam; ps16 = 0; plat = 0; step(0, 50); chk(stam < s0, "stamina drains while Dom runs"); }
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
    chk(continues == 4, "the retry spends one of the five continues");
    press(PAD_START);
    chk(state == ST_RUN && stam >= STAM_MAX - 30 && ndom == 0 && score == 0, "the retry starts the same stage fresh");
    press(PAD_START);
    press(PAD_DOWN);
    press(PAD_CROSS);
    press(PAD_LEFT);
    press(PAD_CROSS);
    chk(state == ST_TITLE, "pause RETIRE asks ARE YOU SURE? and YES returns to the title");
    press(PAD_START);
    chk(state == ST_MENU && menu_i == 0, "the title goes straight to the menu now that the opening has played");
    press(PAD_DOWN);
    chk(menu_i == 1, "with continues left the RESTART row is selectable");
    press(PAD_START);
    chk(state == ST_SELECT && continues == 4, "START on RESTART opens SELECT CHARACTER and keeps the continues");
    press(PAD_CIRCLE);
    chk(state == ST_MENU, "CIRCLE on SELECT CHARACTER goes back to the menu");

    /* ---- 10. the reset tile wipes the line and the tricks but keeps the score ---- */
    begin(0, 0);
    {
        int sc, ri = -1;
        stage_data(1);
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_RESET && tiles[i].route == 0) { ri = i; break; }
        step(PAD_CROSS, 70);
        chk(ndom >= 5, "a line is laid before the reset tile");
        sc = score;
        ps16 = (tiles[ri].s - 30) << 4; plat = tiles[ri].lat;       /* just before the reset tile in its lane */
        step(0, 12);
        chk(ndom == 0 && tricks == 0 && cleared == 0, "the reset tile clears the placed dominoes and the tricks");
        chk(score >= sc && supply < STAGES[stage].supply0, "the reset tile keeps the score, and the dominoes it wiped stay spent");
        chk(tiles[ri].lat == 100, "the reset tile sits in the lane one cell beside the rail (lat 100), inside the walker's lane");
        chk(banner_t > 0 && !strcmp(banner_txt, "LINE RESET!"), "the reset tile answers with a LINE RESET! banner");
        stage_data(1); step(PAD_CROSS, 70);
        { int ndb = ndom;
          ps16 = (tiles[ri].s - 30) << 4; plat = 0;                 /* centre lane: beside the tile, no reset */
          step(0, 12);
          chk(ndom == ndb && ndom >= 5, "the reset tile does not fire for a rider in the centre lane (it sits one cell aside)"); }
        stage_data(0);
    }

    /* ---- 10b. a fast line with lane changes is still one line: the gap is measured along the run ---- */
    begin(0, 0);
    {
        int f, gaps = 0;
        for (f = 0; f < 300 && state == ST_RUN; f++) {
            unsigned short pad = PAD_CROSS | PAD_UP;
            int ph = (f / 90) % 4;
            if (ph == 0) pad |= PAD_RIGHT; else if (ph == 2) pad |= PAD_LEFT;
            step(pad, 1);
        }
        for (int i = 1; i < ndom; i++) if (dom_gap(&dom[i - 1], &dom[i])) gaps++;
        chk(ndom >= 12, "a fast run with lane changes lays a line");
        chk(gaps == 0, "the fast line with lane changes has no false gap (a cell skipped at fast speed is still one line)");
    }
    /* a real gap at fast speed still stops the chain: 15 frames without laying is 247 units */
    begin(0, 0); drag_t = drag_hold = 0;
    {
        int gaps2 = 0;
        step(PAD_CROSS | PAD_UP, 70);
        step(PAD_UP, 15);
        step(PAD_CROSS | PAD_UP, 70);
        for (int i = 1; i < ndom; i++) if (dom_gap(&dom[i - 1], &dom[i])) gaps2++;
        chk(ndom >= 12 && gaps2 == 1, "a 15-frame lay pause at fast speed (247 units) is one real gap: the chain stops there");
    }
    /* pause and resume keeps the run going: READY/GO do not replay */
    begin(0, 0); drag_t = drag_hold = 0;
    {
        step(0, 120);
        press(PAD_START);
        chk(state == ST_PAUSE, "START pauses the run");
        press(PAD_START);
        chk(state == ST_RUN && run_intro_t >= 82, "resuming from pause goes on with no READY/GO replay");
    }

    /* ---- 10c. coming round to the first domino in another lane shows the bump hint and does not bump ---- */
    begin(0, 0);
    {
        int f, saw = 0;
        step(PAD_CROSS, 40);
        { int n0 = ndom;
          chk(n0 >= 3, "a short line is laid for the bump hint check");
          ps16 = (dom[0].us + cp->len - 400) << 4; plat = 200;     /* one lane over from the first domino's lane 0 */
          for (f = 0; f < 100; f++) { step(0, 1); if (banner_t > 0 && !strcmp(banner_txt, "STEER INTO THE LINE!")) saw = 1; }
          chk(saw && state == ST_RUN && ndom == n0, "coming round in another lane shows STEER INTO THE LINE! and the line stays standing"); }
        stage_data(0);
    }
    /* the bump in the right lane does not show that hint */
    begin(0, 0);
    {
        int f, saw = 0;
        step(PAD_CROSS, 40);
        for (f = 0; f < 2500 && state == ST_RUN; f++) { step(0, 1); if (banner_t > 0 && !strcmp(banner_txt, "STEER INTO THE LINE!")) saw = 1; }
        chk(state == ST_CHAIN && !saw, "a bump in the first domino's own lane starts the chain with no steer hint");
        for (f = 0; f < 9000 && (state == ST_CHAIN || state == ST_CUT); f++) step(0, 1);
    }

    /* ---- 11. acceler and deceler tiles change the speed for a while ---- */
    begin(0, 0);
    drag_t = drag_hold = 0;                         /* the drag tile at the start lane is not part of this check */
    {
        int a0, d_tile = -1, f = 0, sc_tile = score;
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_ACCEL) { d_tile = i; break; }
        ps16 = (tiles[d_tile].s - 30) << 4; plat = tiles[d_tile].lat;
        step(0, 12);
        chk(fast_t > 0, "the acceleration tile speeds Dom up for a while");
        a0 = ps16; { int sc0 = score; step(0, 10);
          chk(ps16 - a0 == 10 * SPD_FAST, "while it works he runs at fast speed without the button");
          chk(score - sc0 >= 12, "the acceleration tile pays a speed bonus (3 points every 2 frames) while it works"); }
        step(0, 40);
        chk(fast_t == 0, "the acceleration burst is short: 40 frames, the original's 20 ticks (0x800b2e98 = 20)");
        chk(score - sc_tile == 60, "the whole burst pays the original's 20 ticks of 3 (60 points), with no lump bonus");
    }
    begin(0, 0);
    {
        int d_tile = -1;
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_DECEL) { d_tile = i; break; }
        ps16 = (tiles[d_tile].s - 30) << 4; plat = tiles[d_tile].lat;
        step(0, 12);
        chk(slow_t > 0, "the deceleration tile slows Dom down for a while");
    }

    /* ---- 11b. new stage 1 tile list: 3 recover, 2 reset, 1 accel, 1 decel and the centre-stack hint ---- */
    begin(0, 0);
    {
        int nr = 0, nrs = 0, na = 0, nd = 0, nh = 0, hb = 0;
        for (int i = 0; i < STAGES[stage].ntile; i++) {
            if (tiles[i].kind == TK_RECOVER) nr++; else if (tiles[i].kind == TK_RESET) nrs++;
            else if (tiles[i].kind == TK_ACCEL) na++; else if (tiles[i].kind == TK_DECEL) nd++;
            else if (tiles[i].kind == TK_HINT) { nh++; if (tiles[i].route == 1) hb++; }
        }
        chk(STAGES[stage].ntile == 10 && nr == 3 && nrs == 2 && na == 1 && nd == 1 && nh == 3 && nh - hb == 2,
            "the library holds 10 tiles: 3 recover, 2 reset, 1 accel, 1 decel and 3 hints (1 branch, 2 on the main loop)");
        chk(hb == 1 && STAGES[stage].parts[0].nbr == 1 && STAGES[stage].parts[0].br[0].ntile == 1,
            "the library hint tile sits on the single centre-stack detour branch");
    }

    /* ---- 12. a domino laid on a trick switch arms it; the falling chain presses it and it fires ---- */
    begin(0, 0);
    {
        int f = 0, sup0 = supply;
        while (f < 3200 && !gad[0].fired && state != ST_FAIL) { step(bot_pad(), 1); f++; }   /* the short accel burst (40 frames) makes the lap a little longer than before */
        chk(gad[0].armed || gad[0].fired, "a domino laid on the trick switch arms it");
        chk(gad[0].fired && tricks == 1, "the falling line presses the switch and fires the trick");
        chk(state == ST_CUT && cut_g == 0, "the fired trick cuts to its own little cutscene");
        chk(pop_t == 0, "no trick popup is shown while the cutscene holds the camera on the gadget (as in the original)");
        chk(CUT_LEN == 30 && CUT_CUT == 22 && POP_TIME == 45, "the cutscene is one 30-frame shot and the popup lasts 45 frames (original timing)");
        chk(supply == sup0 - ndom + gad[0].refund, "the fired trick gives its own refund back");
        { int f2 = 0, sc = score, early = 0;
          while (f2 < 400 && state == ST_CUT) { step(0, 1); f2++; if (state == ST_CUT && score != sc) early = 1; }
          chk(state == ST_CHAIN && f2 >= CUT_LEN - 2 && f2 <= CUT_LEN + 2, "the trick cutscene plays its 30 frames and hands the chain on");
          chk(!early, "no trick points are added while the cutscene plays (the original pays when it ends)");
          chk(pop_t > 0 && pop_bonus == gad[0].val && pop_mul == 1, "when the view returns the trick's own value pops up over the pad");
          chk(score - sc >= gad[0].val, "the trick pays its own value at the end of its cutscene"); }
    }
    begin(0, 0);
    {
        int f = 0, sc = 0, v = gad[0].val;
        while (f < 3200 && !gad[0].fired && state != ST_FAIL) { step(bot_pad(), 1); f++; }   /* the short accel burst (40 frames) makes the lap a little longer than before */
        chk(state == ST_CUT, "a trick cutscene starts the moment the switch fires");
        step(0, 12);
        sc = score; step(PAD_START, 1);
        chk(state == ST_CHAIN, "START skips the trick cutscene and the chain goes on");
        chk(pop_t > 0 && pop_bonus == v && pop_mul == 1 && score - sc >= v,
            "a skipped cutscene still pays the trick and pops its own value over the course");
        step(0, 2);
    }

    /* ---- 12b. cell rule: a pad is set only while a standing domino is in its cell ---- */
    begin(0, 0);
    {
        int g = 0;
        for (int k = 0; k < cp->ngad; k++) if (gad[k].route == 0) { g = k; break; }
        reel_t = 0; stall_t = 0; tilefx = 0; drag_t = 0; fast_t = 0; slow_t = 0; route = 0; fork_us = 0;
        plat = gad[g].lat - RAIL_OFF;
        ps16 = (gad[g].s - 300) << 4;
        step(PAD_CROSS, 1); step(0, 2);
        chk(ndom == 1 && !gad[g].armed, "pad cell rule: a domino before the pad cell does not set the pad");
        { dom_t t; int ta; memset(&t, 0, sizeof t); t.route = (short)gad[g].route; t.s = (short)gad[g].s;
          t.lat = gad[g].lat + 300; board_cell_r(t.route, t.s, t.lat, &t.x, &t.z, &ta); t.state = 0;
          chk(trick_at(&t) < 0, "pad cell rule: a domino 300 beside the pad cell does not reach the pad");
          t.lat = gad[g].lat; chk(trick_at(&t) == g, "pad cell rule: a domino in the pad cell reaches the pad"); }
        plat = gad[g].lat - RAIL_OFF;
        ps16 = (gad[g].s - 12) << 4;
        step(PAD_CROSS, 1); step(0, 2);
        chk(ndom == 2 && gad[g].armed, "pad cell rule: a domino standing in the pad cell sets the pad");
        chk(gad[g].fired == 0 && tricks == 0, "pad cell rule: a set pad waits for a falling domino to reach its cell");
    }

    /* ---- 13. the seven new stages: clear every one in order; the final factory has three parts ---- */
    {
        int t1 = 0, t2 = 0, f, s;
        static const char *const TITLE[8] = {"QUICK MART", "TOY STORE", "DINER KITCHEN", "VIDEO ARCADE", "BEACH BOARDWALK", "TRAIN STATION", "DOMINO FACTORY", "BATTLEFIELD"};
        static const int SUP[8] = {88, 112, 126, 132, 140, 150, 150, 130};
        begin(0, 0);
        chk(strcmp(STAGES[0].name, TITLE[0]) == 0 && supply == SUP[0], "the new campaign starts at the Quick Mart with its planned supply");
        chk(STAGES[0].ngad == 7 && STAGES[0].need == 5, "The Quick Mart has five required tricks and two optional switches");
        for (s = 0; s < 7; s++) {
            if (s > 0) {
                chk(state == ST_CARD && stage == s, "the previous results open the next stage card");
                chk(total == t2, "the stage score is kept in the running total");
                chk(strcmp(STAGES[stage].name, TITLE[s]) == 0, "the stage card shows the next new stage's title");
                press(PAD_START);
                chk(state == ST_RUN, "the stage card starts the run at once, with no countdown");
                chk(supply == SUP[s], "the stage starts its run with the planned supply");
            }
            if (s < 6) {
                frame_no = 360;                     /* fixed timetable phase: the bot's one-lap clear must not depend on earlier tests' frame count */
                f = 0;
                while (f < 60000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
                chk(state == ST_RESULT && stage == s, "the bot clears this new stage");
                chk(req_done == STAGES[s].parts[0].need && ndom == 0, "the stage clears with its required tricks fired and every line down");
                chk(tricks == STAGES[s].ngad, "every switch of the stage, including optional ones, fired");
                if (s == 0) { t1 = score; chk(score > 0 && best >= score, "the stage scores points and the best score follows"); }
                t2 = total + score;
                if (s > 0) chk(t2 > t1, "the running total grows with the stage");
                leave_results();
            } else {
                chk(STAGES[6].nparts == 3, "the Domino Factory is a three-part final stage");
                chk(cp == &STAGES[6].parts[0] && cp->ngad == 5 && cp->need == 5, "the conveyor hall has five required tricks");
                f = 0; while (f < 30000 && part == 0 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
                chk(state == ST_RUN && part == 1 && cp == &STAGES[6].parts[1], "clearing the conveyor hall moves on to the press hall");
                chk(req_done == 0 && cp->ngad == 5 && cp->need == 5, "the press hall loads a fresh required count and five tricks");
                f = 0; while (f < 30000 && part == 1 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
                chk(state == ST_RUN && part == 2 && cp == &STAGES[6].parts[2], "clearing the press hall moves on to the mother-domino chamber");
                chk(req_done == 0 && cp->ngad == 4 && cp->need == 4, "the mother-domino chamber has four required tricks");
                f = 0; while (f < 30000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
                chk(state == ST_RESULT && stage == 6, "firing the mother-domino tricks gives ALL STAGES CLEAR");
                chk(tricks == 14 && req_done == STAGES[6].parts[2].need && ndom == 0, "the final stage clears with all fourteen tricks fired");
                t2 = total + score;
                chk(t2 > t1, "the total after the factory adds all seven stages");
                leave_results();
                chk(state == ST_CARD && stage == 7 && strcmp(STAGES[7].name, TITLE[7]) == 0,
                    "with Pierre and D-M-?0 unlocked the factory's results open the hidden stage 8 card: BATTLEFIELD");
                press(PAD_START);
                chk(state == ST_RUN && stage == 7 && supply == SUP[7], "the BATTLEFIELD card starts the bonus run at once with its 130 dominoes");
                f = 0; while (f < 60000 && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
                chk(state == ST_RESULT && stage == 7 && req_done == STAGES[7].parts[0].need && ndom == 0 && tricks == STAGES[7].ngad,
                    "the bot clears the BATTLEFIELD: all six required tricks and both optional ones fire and every line is down");
                t2 = total + score;
                chk(t2 > t1, "the bonus stage adds to the running total");
                leave_results();
                chk(state == ST_ENDING && grand == t2, "START on the BATTLEFIELD results keeps the total and opens the ending");
                step(0, 40); press(PAD_START);
                press(PAD_START);
                chk(state == ST_TITLE && grand == t2 && total == 0, "skipping the ending and the staff roll goes back to the title with the total kept");
            }
        }
    }

    /* ---- 13b. alternate routes: library detour, toy store shelf climb, arcade corner cut and raised loop,
     * boardwalk sand ramp, station footbridge.  Every branch leaves and rejoins on the main tangent, the way
     * the original's fork nodes split and merge, and the optional switches sit on the side routes. ---- */
    {
        int f;
        const part_t *p1 = &STAGES[0].parts[0], *p2 = &STAGES[1].parts[0], *p4 = &STAGES[3].parts[0];
        const part_t *p5 = &STAGES[4].parts[0], *p6 = &STAGES[5].parts[0];
        chk(p1->nbr == 1 && p2->nbr == 1 && p4->nbr == 2 && p5->nbr == 1 && p6->nbr == 1 && STAGES[2].parts[0].nbr == 0
            && STAGES[6].parts[0].nbr == 0 && STAGES[6].parts[1].nbr == 0 && STAGES[6].parts[2].nbr == 0 && STAGES[7].parts[0].nbr == 0,
            "the original-stage fork shape is kept: library, toy store, boardwalk and station each have one alternate route, the arcade has two, and the diner, factory and battlefield stay single rings");
        chk(p1->br[0].len > 1000 && p1->br[0].ntile == 1 && p1->br[0].ngad == 0 && p2->br[0].ngad == 1 && p2->br[0].ntile == 1
            && p2->br[0].len > 1000 && p4->br[0].len > 1000 && p4->br[0].ngad == 1 && p4->br[0].ntile == 0 && p4->br[0].side == 1
            && p4->br[1].len > 3000 && p4->br[1].ngad == 1 && p4->br[1].ntile == 0 && p4->br[1].side == -1
            && p5->br[0].len > 1000 && p5->br[0].ngad == 2 && p5->br[0].ntile == 0 && p5->br[0].side == -1
            && p6->br[0].len > 1000 && p6->br[0].ngad == 2 && p6->br[0].ntile == 0,
            "each branch has its own track, fork/join, steering side and switches: arcade corner cut, arcade raised loop, boardwalk ramp and station footbridge");
        chk(p4->gad[p4->br[0].gad0].route == 1 && !p4->gad[p4->br[0].gad0].required && strcmp(p4->gad[p4->br[0].gad0].name, "CHANGE MACHINE") == 0
            && p4->gad[p4->br[1].gad0].route == 2 && !p4->gad[p4->br[1].gad0].required && strcmp(p4->gad[p4->br[1].gad0].name, "JOYSTICK") == 0
            && p5->ngad == 9 && p5->need == 7 && p5->gad[p5->br[0].gad0].route == 1 && !p5->gad[p5->br[0].gad0].required
            && p5->gad[p5->br[0].gad0 + 1].route == 1 && !p5->gad[p5->br[0].gad0 + 1].required
            && p6->ngad == 10 && p6->need == 8 && p6->gad[p6->br[0].gad0].route == 1 && !p6->gad[p6->br[0].gad0].required
            && p6->gad[p6->br[0].gad0 + 1].route == 1 && !p6->gad[p6->br[0].gad0 + 1].required,
            "the optional switches sit on the forks like the original's bonus routes: arcade corner cut (CHANGE MACHINE) and raised loop (JOYSTICK), boardwalk ramp (HOT DOG STAND, LIFEGUARD CHAIR), station footbridge (PORTER BELL, STEAM VENT); every required switch stays on the main ring");
        chk(p4->br[1].ty && p4->br[1].ty[p4->br[1].ns / 2] > 300 && p4->br[1].ty[0] == 0 && p4->br[1].ty[p4->br[1].ns - 1] == 0
            && p4->br[0].ty && p4->br[0].ty[p4->br[0].ns / 2] == 0
            && p5->br[0].ty && p5->br[0].ty[p5->br[0].ns / 2] > 200 && p5->br[0].ty[0] == 0 && p5->br[0].ty[p5->br[0].ns - 1] == 0
            && p6->br[0].ty && p6->br[0].ty[p6->br[0].ns / 2] > 200 && p6->br[0].ty[0] == 0 && p6->br[0].ty[p6->br[0].ns - 1] == 0,
            "the arcade high-score loop is a raised deck at 420 (the original's raised park deck), the corner cut stays flat, and the boardwalk ramp and station footbridge climb and return to floor level");
        /* every fork and join is tangent to the main loop and every branch sample turns gently, like the original's
         * same-point lane forks: a branch never snaps Dom's heading at the fork or at the join */
        {
            int s, p, k, nbr = 0, bad = 0, sharp = 0, angbad = 0, sidebad = 0;
            for (s = 0; s < NSTAGE; s++) {
                const stage_t *sg = &STAGES[s];
                for (p = 0; p < sg->nparts; p++) {
                    const part_t *pt = &sg->parts[p]; int mns = pt->ns;
                    for (k = 0; k < pt->nbr; k++) {
                        const br_t *b = &pt->br[k]; int fi = b->fork_s / TRACK_STEP, ji = b->join_s / TRACK_STEP, i, da;
                        nbr++;
                        if (fi < 0 || fi >= mns || ji < 0 || ji >= mns) { bad++; continue; }
                        if (b->tx[0] != pt->tx[fi] || b->tz[0] != pt->tz[fi]
                            || b->tx[b->ns - 1] != pt->tx[ji] || b->tz[b->ns - 1] != pt->tz[ji]) bad++;
                        {
                            int ma = ang_to(pt->tx[(fi + 1) % mns] - pt->tx[(fi - 1 + mns) % mns], pt->tz[(fi + 1) % mns] - pt->tz[(fi - 1 + mns) % mns]);
                            int ba = ang_to(b->tx[1] - b->tx[0], b->tz[1] - b->tz[0]);
                            da = ((ma - ba + 2048) & 4095) - 2048; if (da < 0) da = -da; if (da > 96) bad++;
                        }
                        {
                            int ma = ang_to(pt->tx[(ji + 1) % mns] - pt->tx[(ji - 1 + mns) % mns], pt->tz[(ji + 1) % mns] - pt->tz[(ji - 1 + mns) % mns]);
                            int ba = ang_to(b->tx[b->ns - 1] - b->tx[b->ns - 2], b->tz[b->ns - 1] - b->tz[b->ns - 2]);
                            da = ((ma - ba + 2048) & 4095) - 2048; if (da < 0) da = -da; if (da > 96) bad++;
                        }
                        for (i = 1; i < b->ns; i++) {
                            da = ((b->ta[i] - b->ta[i - 1] + 2048) & 4095) - 2048; if (da < 0) da = -da;
                            if (da > 180) sharp++;      /* one 32-unit sample never turns more than about 16 degrees */
                            if (b->ty && b->ty[i] - b->ty[i - 1] > 80) angbad++;   /* the branch floor has no vertical step */
                        }
                        {   /* the branch midpoint must lie on the side its steering field tells the player to take */
                            int bi = b->ns / 2, mi = 0, q;
                            long long md = (1LL << 60), lat;
                            for (q = 0; q < mns; q++) {
                                long long dx = b->tx[bi] - pt->tx[q], dz = b->tz[bi] - pt->tz[q];
                                long long d2 = dx * dx + dz * dz;
                                if (d2 < md) { md = d2; mi = q; }
                            }
                            {
                                int ma = ang_to(pt->tx[(mi + 1) % mns] - pt->tx[(mi + mns - 1) % mns],
                                                pt->tz[(mi + 1) % mns] - pt->tz[(mi + mns - 1) % mns]);
                                lat = ((long long)(b->tx[bi] - pt->tx[mi]) * SIN(ma)
                                     - (long long)(b->tz[bi] - pt->tz[mi]) * COS(ma)) / 4096;
                            }
                            if ((lat > 50 && b->side < 0) || (lat < -50 && b->side > 0) || (lat > -50 && lat < 50)) sidebad++;
                        }
                    }
                }
            }
            chk(nbr == 6, "six alternate routes are checked (library, toy store, two arcade, boardwalk, station)");
            chk(bad == 0, "every branch starts and ends on the exact main-loop sample and leaves and rejoins on the main heading (within 8 degrees), the way the original's fork nodes split and merge");
            chk(sharp == 0 && angbad == 0, "every branch sample turns gently (under 16 degrees per 32 units) and every branch climb is a smooth ramp with no vertical step");
            chk(sidebad == 0, "every branch lies on the side its steering field tells the player to take from the main loop");
        }
        /* library detour: steering away keeps the main ring, steering to its side takes the branch */
        load_stage(0); reset_level(); state = ST_RUN; timer = 0;
        { const br_t *b = &p1->br[0]; int start = b->fork_s > 800 ? b->fork_s - 800 : 0;
          unsigned short away = b->side > 0 ? PAD_LEFT : PAD_RIGHT, toward = b->side > 0 ? PAD_RIGHT : PAD_LEFT;
          ps16 = start << 4; plat = 0; route = 0;
          f = 0; while (f < 1500 && state == ST_RUN && cur_s(PS) < b->fork_s + 160) { step(away, 1); f++; }
          chk(route == 0 && cur_s(PS) > b->fork_s, "steering off the branch side keeps Dom on the main library ring");
          load_stage(0); reset_level(); state = ST_RUN; timer = 0; ps16 = start << 4; plat = 0; route = 0;
          f = 0; while (f < 1500 && state == ST_RUN && route == 0) { step(toward, 1); f++; }
          chk(route == 1 && cur_s(PS) >= 0 && cur_s(PS) < b->len, "steering to the branch side takes the centre-stack detour");
          f = 0; while (f < 5000 && state == ST_RUN && route != 0) { step(0, 1); f++; }
          chk(route == 0 && sdiff_r(0, cur_s(PS), b->join_s) >= 0 && sdiff_r(0, cur_s(PS), b->join_s) < 400,
              "the centre-stack detour rejoins the main ring at its join");
        }
        /* toy store shelf climb: the optional high road rises to 600 */
        load_stage(1); reset_level(); state = ST_RUN; timer = 0;
        { const br_t *b = &p2->br[0]; int start = b->fork_s > 700 ? b->fork_s - 700 : 0;
          unsigned short to = b->side > 0 ? PAD_RIGHT : PAD_LEFT;
          ps16 = start << 4; plat = 0; route = 0;
          f = 0; while (f < 2000 && state == ST_RUN && route == 0) { step(to, 1); f++; }
          f = 0; while (f < 3000 && state == ST_RUN && route == 1 && cur_s(PS) < b->len / 2) { step(0, 1); f++; }
          chk(route == 1 && py > 400, "the toy store shelf climb takes the high road above the shop floor");
          f = 0; while (f < 5000 && state == ST_RUN && route != 0) { step(0, 1); f++; }
          chk(route == 0 && sdiff_r(0, cur_s(PS), b->join_s) >= 0 && sdiff_r(0, cur_s(PS), b->join_s) < 400,
              "the shelf climb rejoins the shop floor at its join");
        }
    }

    /* ---- 13c. the core loop: the trick cutscene reaction knocks the next row down at the next flashing pad,
     * the combo pays double each trick, and one bump chains every trick of every stage (all three factory parts) ---- */
    {
        int f, s, p;
        /* stage 1: two pads, one cutscene reaction: the first cutscene targets the second pad */
        begin(0, 0);
        {
            int idx[2] = {-1, -1}, g0;
            for (g0 = 0; g0 < cp->ngad; g0++) if (gad[g0].route == 0) {
                if (idx[0] < 0 || gad[g0].s < gad[idx[0]].s) { idx[1] = idx[0]; idx[0] = g0; }
                else if (idx[1] < 0 || gad[g0].s < gad[idx[1]].s) idx[1] = g0;
            }
            for (p = 0; p < 2; p++) {
                reel_t = stall_t = tilefx = 0; plat = gad[idx[p]].lat - RAIL_OFF;
                ps16 = (gad[idx[p]].s - 12) << 4;
                step(PAD_CROSS, 2);
            }
            chk(gad[idx[0]].armed && gad[idx[1]].armed, "a domino laid on each flashing pad arms its trick");
            {
                int s0 = score, mt = 0, sc = 0, rq = 0, f2 = 0;
                stam = STAM_MAX; route = 0; fork_us = 0; plat = dom[0].lat - RAIL_OFF;
                ps16 = (dom[0].us + cp->len - 60) << 4;
                while (f2 < 600 && state == ST_RUN && !chain_on) { step(0, 1); f2++; }
                chk(chain_on, "the lap bump starts the chain");
                f2 = 0; while (f2 < 400 && state != ST_CUT) { step(0, 1); f2++; }
                chk(state == ST_CUT && cut_g == idx[0] && cut_t < 30, "the first falling domino fires its trick and its cutscene starts");
                chk(cut_link >= 0 && cut_link < ndom && trick_at(&dom[cut_link]) == idx[1] && dom[cut_link].state == 0,
                    "the trick cutscene targets the next standing domino on a flashing pad");
                step(0, CUT_CUT - cut_t - 2);
                chk(state == ST_CUT && cut_t >= CUT_CUT - 3 && cut_t < CUT_CUT, "the cutscene holds its single close-up until the camera starts easing back");
                step(0, 6);
                chk(state == ST_CUT && cut_t >= CUT_CUT && dom[cut_link].state == 0 && dom[cut_link].tilt == 0,
                    "there is no second shot and no fake row fall: the next row stays standing during the cutscene");
                f2 = 0; while (f2 < 400 && state == ST_CUT) { step(0, 1); f2++; }
                chk(state == ST_CHAIN, "the first cutscene ends by itself and hands the chain on");
                step(0, 2);
                chk(state == ST_CHAIN && cut_g == idx[0] && pop_t > 0 && pop_bonus == gad[idx[0]].val && pop_mul == 1,
                    "the view returns to the course at once and the first trick's value pops up while the chain goes on");
                f2 = 0; while (f2 < 200 && state == ST_CHAIN) { step(0, 1); f2++; }
                chk(state == ST_CUT && cut_g == idx[1] && chain_tricks == 2 && f2 >= 4 && f2 <= 16,
                    "the next row falls in the normal view and fires the next trick about 8 frames later in the same chain");
                { int v0 = gad[idx[0]].val, v1 = gad[idx[1]].val;
                  chk(v0 > 0 && v1 > 0 && score - s0 >= v0, "the first trick of the combo paid its own value when its cutscene ended");
                  chk(pop_t == 0 && pop_bonus == v1 && pop_mul == 2,
                      "the second trick of the combo is booked as its own value with the X2 chain link, its popup held for the cutscene");
                  f2 = 0; while (f2 < 400 && state == ST_CUT) { step(0, 1); f2++; }
                  chk(state == ST_CHAIN, "the second trick's cutscene ends by itself");
                  chk(score - s0 >= v0 + 2 * v1, "the combo pays the first trick's value then twice the second trick's value");
                  chk(pop_t > 0 && pop_bonus == v1 && pop_mul == 2, "the second trick of the combo pops its own value with the X2 chain link (vX2)"); }
                f2 = 0; while (f2 < 1200 && (state == ST_CHAIN || state == ST_CUT)) { step(0, 1); f2++; }
                chk(state == ST_RUN && ndom == 0, "the chain ends with both trick lines down (the stage needs more, so the run goes on)");
                (void)mt; (void)sc; (void)rq;
            }
        }
        /* a link target the previous cutscene's row already flattened (state 2, not yet hit): the cutscene still
         * holds the view on the fired pad for its popup and the chain then walks on to that domino */
        warp_stage(7);
        {
            int g0, f2, s3[MAXGAD], n3 = 0;
            for (g0 = 0; g0 < cp->ngad; g0++) if (gad[g0].route == 0) {
                int k = n3++;
                while (k > 0 && gad[g0].s < gad[s3[k - 1]].s) { s3[k] = s3[k - 1]; k--; }
                s3[k] = g0;
            }
            chk(n3 >= 3, "the BATTLEFIELD holds at least three main pads for the flattened-row chain check");
            supply = 500; route = 0; fork_us = 0; plat = 0;
            for (int sp = 600; sp <= 3100; sp += 100) { ps16 = (sp - 50) << 4; place_cell(sp, rail_lat(0)); }
            update_pads();
            chk(gad[s3[0]].armed && gad[s3[1]].armed && gad[s3[2]].armed,
                "a straight line down the lane arms the first three BATTLEFIELD pads (two of them ahead of the first gap link)");
            stam = STAM_MAX; plat = dom[0].lat - RAIL_OFF; ps16 = (dom[0].us + cp->len - 60) << 4;
            f2 = 0; while (f2 < 600 && state == ST_RUN && !chain_on) { step(0, 1); f2++; }
            chk(chain_on, "the bump starts the line");
            f2 = 0; while (f2 < 400 && state != ST_CUT) { step(0, 1); f2++; }
            chk(state == ST_CUT && cut_g == s3[0], "the first domino on the line fires the first pad's trick");
            f2 = 0; while (f2 < 400 && state == ST_CUT) { step(0, 1); f2++; }
            chk(state == ST_CHAIN && pop_t > 0 && pop_bonus == gad[s3[0]].val && pop_mul == 1,
                "the first cutscene ends with the view on its pad and its own value popping up");
            f2 = 0; while (f2 < 200 && state == ST_CHAIN) { step(0, 1); f2++; }
            chk(state == ST_CUT && cut_g == s3[1] && chain_tricks == 2 && f2 >= 4 && f2 <= 16,
                "the next row falls in the normal view and fires the second pad's trick about 8 frames later");
            f2 = 0; while (f2 < 400 && state == ST_CUT) { step(0, 1); f2++; }
            chk(state == ST_CHAIN && pop_t > 0 && pop_bonus == gad[s3[1]].val && pop_mul == 2,
                "the second cutscene ends in the normal view with no hold: its X2 value pops up while the chain goes on");
            f2 = 0; while (f2 < 200 && state == ST_CHAIN) { step(0, 1); f2++; }
            chk(state == ST_CUT && cut_g == s3[2] && chain_tricks == 3 && f2 >= 4 && f2 <= 16,
                "the chain then drops the third row and fires the third trick about 8 frames later in the same chain");
            f2 = 0; while (f2 < 1200 && (state == ST_CHAIN || state == ST_CUT)) { step(0, 1); f2++; }
            chk(state == ST_RUN, "the flattened-row chain ends and the run goes on (the stage still needs more tricks)");
        }
        /* every stage and every part: one domino on each main flashing pad, one bump, every required trick fires */
        for (s = 0; s < NSTAGE; s++) {
            warp_stage(s);
            for (p = 0; p < STAGES[s].nparts; p++) {
                int n = 0, g0, armed = 0, laid, mt, sc, rq, bonus;
                char nm[144];
                for (g0 = 0; g0 < cp->ngad; g0++) if (gad[g0].route == 0) n++;
                chk(cp == &STAGES[s].parts[p] && state == ST_RUN, "the stage is running its expected part");
                laid = lay_main_pads();
                for (g0 = 0; g0 < cp->ngad; g0++) if (gad[g0].route == 0 && gad[g0].armed) armed++;
                chk(laid == n && armed == n, "one domino on every main flashing pad arms every main trick");
                bonus = score;
                f = run_full_chain(&mt, &sc, &rq);
                bonus = score - bonus;
                sprintf(nm, "stage %d part %d: one bump and its cutscenes chain all %d main tricks (%d frames)", s + 1, p + 1, n, f);
                chk(mt == n && rq >= cp->need, nm);
                { int ev = 0, ord = 0, u2[MAXGAD], q;
                  for (q = 0; q < cp->ngad && q < MAXGAD; q++) u2[q] = gad[q].route != 0;
                  for (;;) { int b = -1; for (q = 0; q < cp->ngad && q < MAXGAD; q++) if (!u2[q] && (b < 0 || gad[q].s < gad[b].s)) b = q;
                             if (b < 0) break; u2[b] = 1; ord++; ev += gad[b].val * ord; }
                  sprintf(nm, "stage %d part %d: the full combo pays the sum of value x chain link (%d or more, got %d)", s + 1, p + 1, ev, bonus);
                  chk(bonus >= ev, nm); }
                chk(ndom == 0, "every domino laid for the one-bump chain is down");
                if (p + 1 < STAGES[s].nparts) chk(state == ST_RUN && part == p + 1, "clearing the part moves on to the next part");
                else chk(state == ST_RESULT && stage == s, "the last part's one-bump chain clears the stage");
            }
        }
    }

    /* ---- 13e. rounded board: every main loop and branch is a smooth rounded track with no chamfer tables.
     * Every 100-unit board row is its own cell on the curve (cell centre == track_pos, no world-grid snap),
     * consecutive cells are 100 units apart and distinct, and the heading turns by a small angle per cell
     * instead of snapping 45 or 90 degrees.  The gold kite marker points from each cell to the next cell ahead.
     * Board materials stay: stage 1 reads through its four original boards, every other stage has one. ---- */
    {
        int rows = 0, bad = 0, dup = 0, sharp = 0, turns = 0, arrow_bad = 0, arrow_n = 0;
        int loops = 0, nc_bad = 0, stepbad = 0, wrapbad = 0;
        for (int s = 0; s < NSTAGE; s++) {
            load_stage(s); reset_level();
            for (int p = 0; p < STAGES[s].nparts; p++) {
                if (p > 0) { part = p; start_part(); }
                for (int r = 0; r <= cp->nbr; r++) {
                    int n = 0; route_corners(r, &n); if (n != 0) nc_bad++;
                    int L = route_len(r); if (L < 200) continue;
                    if (r == 0) {
                        loops++;
                        if (L % 100 != 0) nc_bad++;                    /* whole cells tile the loop with no seam */
                    }
                    int px = 0, pz = 0, have = 0;
                    for (int a = 0; a < L; a += 100) {
                        int ns = r > 0 ? (a + 100 >= L ? L - 1 : a + 100) : wrap_r(r, a + 100);
                        int x0, z0, a0, x1, z1, a1, tx, tz, ta;
                        board_cell_r(r, a, 0, &x0, &z0, &a0);
                        board_cell_r(r, ns, 0, &x1, &z1, &a1);
                        track_pos_r(r, a, 0, &tx, &tz, &ta);
                        rows++;
                        /* every cell centre (branch fork and join cells too) follows the curve exactly */
                        if (x0 != tx || z0 != tz) bad++;
                        if (r == 0 || (a >= 100 && a <= L - 200)) {
                            int dx = x1 - x0, dz = z1 - z0, d2 = dx * dx + dz * dz;
                            if (d2 < 90 * 90 || d2 > 110 * 110) stepbad++;     /* one 100-unit cell step */
                            int da = ((a1 - a0 + 2048) & 4095) - 2048; if (da < 0) da = -da;
                            if (da > 384) sharp++;                            /* no 45/90-degree cell snap: a cell turns at most 34 degrees (45 deg = 512) */
                            if (da > 4) turns++;
                        } else {
                            int dx = x1 - x0, dz = z1 - z0; if (dx * dx + dz * dz > 110 * 110) stepbad++;
                        }
                        if (have && x0 == px && z0 == pz) dup++;           /* rows never share a cell */
                        if (r == 0) {
                            /* the gold kite marker: the cell-to-cell step ahead is the track's own direction */
                            int qx, qz, qa; track_pos_r(r, wrap_r(r, a + 50), 0, &qx, &qz, &qa);
                            int mdx = x1 - x0, mdz = z1 - z0;
                            if (mdx != 0 || mdz != 0) {
                                int ang = ang_to(mdx, mdz), da = ((ang - qa + 2048) & 4095) - 2048;
                                if (da < 0) da = -da;
                                arrow_n++;
                                if (da > 350) arrow_bad++;                 /* arrow follows the rounded curve */
                            } else arrow_bad++;
                        }
                        px = x0; pz = z0; have = 1;
                    }
                    if (r == 0) {
                        int x0, z0, x1, z1, a0, a1;
                        board_cell_r(0, 0, 0, &x0, &z0, &a0);
                        board_cell_r(0, wrap_r(0, L - 100), 0, &x1, &z1, &a1);
                        if (x0 == x1 && z0 == z1) wrapbad++;               /* last row and first row are distinct cells */
                    }
                }
            }
        }
        chk(loops >= 10 && nc_bad == 0, "no chamfer tables remain on any loop or branch and every loop length is a multiple of 100 (cells tile the loop)");
        chk(rows > 1400 && bad == 0 && stepbad == 0, "every 100-unit board row follows the rounded track: its centre is the track point and each step is one 100-unit cell");
        chk(dup == 0 && wrapbad == 0 && sharp == 0 && turns >= 100, "rounded board cells are distinct and follow the curve (heading turns a little per cell; no 45 or 90 degree snap)");
        chk(arrow_bad == 0 && arrow_n > 1200, "the gold kite marker points along the rounded track from every cell to the next cell ahead");
        {
            load_stage(0); reset_level();
            { int L = cp->len;
              chk(board_mat(0, L / 8, L) == 0 && board_mat(0, L * 3 / 8, L) == 1 &&
                  board_mat(0, L * 5 / 8, L) == 2 && board_mat(0, L * 7 / 8, L) == 3 && board_mat(1, L / 2, L) == 0,
                  "the Quick Mart board turns through the original's four boards (wood, chessboard, rug, numbered) and its branch is wood"); }
            { int ok = 1; static const int BM[8] = {0, 10, 1, 4, 0, 9, 7, 8};
              for (int n = 0; n < NSTAGE; n++) { load_stage(n); reset_level(); if (board_mat(0, 500, cp->len) != BM[n]) ok = 0; }
              chk(ok, "every other stage has a single board material (toy tile floor, diner chessboard, arcade neon, beach wood planks, train concrete, factory iron, field)"); }
            { int ok = 1;
              for (int i = 0; i < 11; i++) {
                  int dl = (BMAT[i].lite[0] + BMAT[i].lite[1] + BMAT[i].lite[2]) - (BMAT[i].dark[0] + BMAT[i].dark[1] + BMAT[i].dark[2]);
                  if (dl < 120) ok = 0;
              }
              chk(ok, "every board material has a strong light/dark checker pair, so each walkable cell reads as its own square"); }
        }
    }

    /* branch boards: cells are drawn at s = 0, 100, ... while s < L; the last cell plus the end cap
     * (draw_board_span from last+50 to L) must close the branch with no gap wider than one half cell */
    {
        int badcov = 0, nbrd = 0;
        for (int s = 0; s < NSTAGE; s++) {
            load_stage(s); reset_level();
            for (int p = 0; p < STAGES[s].nparts; p++) {
                if (p > 0) { part = p; start_part(); }
                for (int r = 1; r <= cp->nbr; r++) {
                    int L = route_len(r), last = 0, cnt = 0, first = -1, cover, rem;
                    if (L < 100) continue;
                    nbrd++;
                    for (int a = 0; a < L; a += 100) { if (first < 0) first = a; last = a; cnt++; }
                    cover = last + 50; if (cover > L) cover = L;
                    rem = L - cover;
                    if (first != 0 || cnt < 2 || last >= L || rem < 0 || rem > 50) badcov++;
                }
            }
        }
        chk(nbrd >= 4 && badcov == 0, "every open branch board covers its whole length to the join (cells run from the fork to the last cell and the end cap closes the rest, at most half a cell)");
    }

    /* ---- 13f. smooth loop turns: all tracks are rounded (no 45-degree corner chamfer tables).  The heading
     * turns a small amount every 32-unit sample while running a loop (the old chamfer snapped 45 degrees in one
     * sample), the loop closes on one full turn, branches fork and join smoothly, and Dom runs through the Quick
     * Mart's old corner zone with no impossible step and no sudden direction change. ---- */
    {
        int loops = 0, bad = 0, smoothbad = 0, openbad = 0, netbad = 0;
        for (int s = 0; s < NSTAGE; s++) {
            load_stage(s); reset_level();
            for (int p = 0; p < STAGES[s].nparts; p++) {
                if (p > 0) { part = p; start_part(); }
                for (int r = 0; r <= cp->nbr; r++) {
                    int n = 0; route_corners(r, &n); if (n != 0) bad++;
                    int L = route_len(r), steps = L / 32;
                    if (r == 0 && L % 100 != 0) bad++;
                    int net = 0, maxda = 0, prev_a = 0;
                    for (int i = 0; i <= steps; i++) {
                        int x, z, a; track_pos_r(r, r > 0 ? (i * 32 >= L ? L - 1 : i * 32) : wrap_r(r, i * 32), 0, &x, &z, &a);
                        if (i > 0) {
                            int da = ((a - prev_a + 2048) & 4095) - 2048;
                            int ad = da < 0 ? -da : da;
                            if (r == 0) { net += da; if (i < steps && ad > maxda) maxda = ad; }
                            else if (i > 1 && i < steps && ad > maxda) maxda = ad;
                        }
                        prev_a = a;
                    }
                    if (r == 0) {
                        loops++;
                        int an = net < 0 ? -net : net;
                        if (an < 4032 || an > 4160) netbad++;          /* one closed full turn: 4096 units = 360 deg */
                        if (maxda > 100) smoothbad++;                    /* at most ~9 degrees per 32-unit sample (old: 45 deg) */
                    } else {
                        if (maxda > 130) openbad++;
                        /* branch merges back onto the main loop with no sideways jump */
                        const br_t *br = &cp->br[r - 1];
                        int bx, bz, ba, mx, mz, ma;
                        track_pos_r(r, br->len, 0, &bx, &bz, &ba); track_pos_r(0, br->join_s, 0, &mx, &mz, &ma);
                        { int dx = bx - mx, dz = bz - mz; if (dx < 0) dx = -dx; if (dz < 0) dz = -dz; if (dx > 24 || dz > 24) openbad++; }
                        track_pos_r(r, 0, 0, &bx, &bz, &ba); track_pos_r(0, br->fork_s, 0, &mx, &mz, &ma);
                        { int dx = bx - mx, dz = bz - mz; if (dx < 0) dx = -dx; if (dz < 0) dz = -dz; if (dx > 24 || dz > 24) openbad++; }
                    }
                }
            }
        }
        chk(loops >= 10 && bad == 0, "every loop and branch is a rounded track with no corner chamfer table, and every loop length is a multiple of 100");
        chk(netbad == 0 && smoothbad == 0 && openbad == 0, "the rounded loops turn smoothly: each 32-unit loop sample turns at most 9 degrees (branches at most 12), every loop closes on one full turn, and branches fork and join with no sideways jump");
        load_stage(0); reset_level(); state = ST_RUN; timer = 0; drag_t = fast_t = slow_t = stall_t = reel_t = tilefx = 0;
        ps16 = 3000 << 4; plat = -200; route = 0; fork_us = 0;
        {
            int f, px = 0, pz = 0, pa = 0, have = 0, maxstep = 0, maxda = 0, sharpf = 0, reached = 0, turned = 0;
            for (f = 0; f < 240 && state == ST_RUN; f++) {
                step(PAD_LEFT, 1);
                int ss = cur_s(PS), x, z, a; track_pos_r(0, ss, plat, &x, &z, &a);
                if (ss > 4200) reached = 1;
                if (have) {
                    int dx = x - px, dz = z - pz; if (dx < 0) dx = -dx; if (dz < 0) dz = -dz;
                    int d2 = dx > dz ? dx : dz; if (d2 > maxstep) maxstep = d2;
                    int da = ((a - pa + 2048) & 4095) - 2048; if (da < 0) da = -da;
                    if (da > maxda) maxda = da;
                    if (da > 100) sharpf++;                            /* a sudden 45/90 degree direction snap */
                    if (da > 2) turned++;
                }
                px = x; pz = z; pa = a; have = 1;
            }
            chk(reached && maxstep <= 11, "running the Quick Mart's old corner zone moves Dom a normal run step every frame (no impossible sideways jump; old build: ~44 units a frame)");
            chk(turned >= 80 && sharpf == 0 && maxda <= 16, "the Quick Mart turn is smooth and seamless: the heading changes a little each frame, with no 45-degree snap and no sudden direction change");
        }
        load_stage(0); reset_level(); to_title();
    }

    /* ---- 13g. curved gameplay cells: a domino placed on a hint tile's curved cell marks the hint, the lap bump
     * fires in the first domino's own cell, and a jump or drop tile moves the world odometer with Dom so dom_gap
     * still sees the travel. ---- */
    {
        int hints = 0, hintbad = 0, hintn = 0;
        for (int s = 0; s < NSTAGE; s++) {
            load_stage(s); reset_level();
            for (int p = 0; p < STAGES[s].nparts; p++) {
                if (p > 0) { part = p; start_part(); }
                for (int ti = 0; ti < cp->ntile; ti++) if (tiles[ti].kind == TK_HINT) {
                    int save_route = route, save_nd = ndom, save_sup = supply;
                    route = tiles[ti].route;
                    place_cell(tiles[ti].s, rail_lat(tiles[ti].lat));
                    if (ndom != save_nd + 1) hintbad++;
                    else {
                        dom_t *d = &dom[ndom - 1];
                        int tx, tz, ta; board_cell_r(route, tiles[ti].s, rail_lat(tiles[ti].lat), &tx, &tz, &ta);
                        if (d->x != tx || d->z != tz) hintbad++;
                        if (hint_at_dom(d) != ti) hintbad++;
                        if (hint_at(d->route, d->s, d->lat) >= 0) hintn++;
                        hints++;
                    }
                    ndom = save_nd; supply = save_sup; route = save_route;
                }
            }
        }
        chk(hints >= 20 && hintbad == 0, "every hint tile on every stage, part and branch is marked by a domino placed in its curved cell");
        chk(hintn >= 20, "hint tile matching finds the hint through the route cell on the rounded track");
    }
    {
        load_stage(0); reset_level(); state = ST_RUN; timer = 0;
        drag_t = fast_t = slow_t = stall_t = reel_t = tilefx = 0; route = 0; fork_us = 0; plat = 0;
        ps16 = 3460 << 4;                              /* 40 units behind the first domino in its own cell */
        place_cell(3500, rail_lat(0));
        int n0 = ndom, cx0 = n0 ? dom[0].x : 0, cz0 = n0 ? dom[0].z : 0, ttx, ttz, tta;
        board_cell_r(0, 3500, rail_lat(0), &ttx, &ttz, &tta);
        chk(n0 == 1 && cx0 == ttx && cz0 == ttz && dom[0].s == 3500,
            "bump setup: the domino laid at s=3500 sits in the curved cell centred on the track at s=3500");
        if (n0 == 1) {
            dom[0].us = PS - (cp->len / 2) - 1;         /* past half a lap: the bump rule is active */
            int f, bumped = 0, bump_ds = -1;
            for (f = 0; f < 80 && state == ST_RUN; f++) {
                step(0, 1);
                if (state == ST_CHAIN || chain_on) {
                    int ss = cur_s(PS), wx, wz, wa; track_pos(ss, plat, &wx, &wz, &wa);
                    bump_ds = ((wx - dom[0].x) * COS(wa) + (wz - dom[0].z) * SIN(wa)) >> 12;
                    if (bump_ds < 0) bump_ds = -bump_ds;
                    bumped = 1; break;
                }
            }
            { char bb[200]; sprintf(bb, "lap bump: the first domino bumps in its own curved board cell (world along %d of its centre, limit %d, frames %d)", bump_ds, BUMP_ALONG, f);
              chk(bumped && bump_ds <= BUMP_ALONG, bb); }
        }
    }
    {
        load_stage(0); reset_level(); state = ST_RUN; timer = 0;
        drag_t = fast_t = slow_t = stall_t = reel_t = 0; route = 0; phase0 = 0; fork_us = 0; plat = 0;
        { tile_t save = tiles[0];
          /* jump 600 forward: the 96 world units that a 600 s jump covers must move the world odometer too */
          tiles[0] = save; tiles[0].kind = TK_JUMP; tiles[0].to_s = 5600; tiles[0].to_lat = 0;
          ps16 = 5000 << 4; run_w16 = 0; tilefx = 0;
          start_tile_fx(0, PS, plat);
          int f = 0; while (tilefx && f < 200) { step(0, 1); f++; }
          chk(tilefx == 0 && PS == 5600 && run_w16 == 600 * 16,
              "jump tile: the 600-unit jump moves Dom to s=5600 and adds 600 world units to run_w16 (dom_gap sees the jump)");
          /* drop 800 forward: the slide travel also moves the world odometer */
          tiles[0] = save; tiles[0].kind = TK_DROP; tiles[0].to_s = 5800; tiles[0].to_lat = 0;
          ps16 = 5000 << 4; run_w16 = 0; tilefx = 0; state = ST_RUN; timer = 0; plat = 0;
          start_tile_fx(0, PS, plat);
          f = 0; while (tilefx && f < 200) { step(0, 1); f++; }
          chk(tilefx == 0 && PS == 5800 && run_w16 == 800 * 16,
              "drop tile: the 800-unit slide moves Dom to s=5800 and adds 800 world units to run_w16 (dom_gap sees the drop)");
          tiles[0] = save;
        }
        load_stage(0); reset_level(); to_title();
    }

    /* ---- 13h. laying while running: holding UP + lay (fast) lays one domino in every 100-unit floor cell
     * passed, with no skipped cell.  The old build throttled laying to one every 8 frames and skipped cells at
     * fast speed.  The test walks a clean stretch of the Quick Mart's main loop, records every cell the walker
     * passes, and checks the laid row is exactly that run of consecutive cells. ---- */
    {
        load_stage(0); reset_level(); state = ST_RUN; timer = 0; route = 0; fork_us = 0; plat = 0;
        drag_t = fast_t = slow_t = stall_t = reel_t = tilefx = 0; obs_active = 0; obs_hold = 1;
        supply = 4000; ndom = 0;
        ps16 = 11500 << 4;
        int f, cells[64], ncell = 0, lastcs = -1, skips = 0, laybad = 0, maxstep = 0, pxs = cur_s(PS);
        for (f = 0; f < 100 && state == ST_RUN; f++) {
            step(PAD_UP | PAD_CROSS, 1);
            int ss = cur_s(PS), cs = cell_s(ss);
            if (ss > pxs && ss - pxs > maxstep) maxstep = ss - pxs;
            if (ss < pxs - 1000) break;                /* wrapped the loop: stop this stretch */
            pxs = ss;
            if (cs != lastcs) {
                if (lastcs >= 0 && cs != lastcs + 100) skips++;   /* the walker never skips a 100-unit cell at this speed */
                if (ncell < 64) cells[ncell++] = cs;
                lastcs = cs;
            }
        }
        for (int i = 0; i < ncell; i++) {
            int found = 0;
            for (int k = 0; k < ndom; k++) if (dom[k].s == cells[i]) { found = 1; break; }
            if (!found) laybad++;
        }
        for (int k = 0; k < ndom; k++) {
            int found = 0;
            for (int i = 0; i < ncell; i++) if (cells[i] == dom[k].s) { found = 1; break; }
            if (!found) laybad++;
        }
        { char bb[200]; sprintf(bb, "holding UP + lay at fast speed lays one domino in every 100-unit cell passed: %d cells, %d dominoes, %d cell skips, %d missing/extra", ncell, ndom, skips, laybad);
          chk(maxstep >= 15 && ncell >= 15 && skips == 0 && laybad == 0 && ndom == ncell, bb); }
        chk(maxstep <= 20, "fast run covers under two 100-unit cells a frame, so every cell is visited in order");
        chk(ndom > 0 && dom[0].s == cells[0] && dom[ndom - 1].s == cells[ncell - 1], "the laid row starts and ends in the walker's own cells (no cell skipped at the start or end)");
        load_stage(0); reset_level(); to_title();
    }

    /* ---- 13d. the sequel's economy (A1): each stage's stock sits in the original's 88..150 range and a whole-lap
     * line costs more than the stock on stages 1-6, so a stage takes more than one pass; every trick refunds its
     * own number of dominoes; two hint tiles sit on the main loop; the bot's clears in section 13 use the real stock ---- */
    for (int s = 0; s < NSTAGE; s++) {
        warp_stage(s);
        for (int p = 0; p < STAGES[s].nparts; p++) {
            int sup0 = STAGES[s].supply0, need, g0, n = 0, rf = 0, mt = 0, sc = 0, rq = 0, hmain = 0;
            char nm[200];
            for (g0 = 0; g0 < cp->ngad; g0++) if (gad[g0].route == 0) { n++; rf += gad[g0].refund; }
            for (g0 = 0; g0 < cp->ntile; g0++) if (tiles[g0].route == 0 && tiles[g0].kind == TK_HINT) hmain++;
            if (p > 0) { part = p; start_part(); }
            chk(state == ST_RUN && part == p, "the economy checks run on the expected part");
            supply = 4000;                           /* measure the lap with an unlimited stock first */
            need = lap_lay();
            chk(chain_on && state == ST_CHAIN, "a full lap of continuous laying ends by bumping the first domino");
            chk(sup0 >= 88 && sup0 <= 150, "the stage's stock is in the original's 88..150 range");
            if (s < 6) {
                sprintf(nm, "stage %d part %d: a whole-lap line needs %d dominoes and the stock is only %d: stock pressure (A1)", s + 1, p + 1, need, sup0);
                chk(sup0 < need, nm);
            } else {
                sprintf(nm, "stage %d part %d: the short loop takes %d dominoes a lap, inside the stock of %d", s + 1, p + 1, need, sup0);
                chk(need > 20 && need <= sup0, nm);
            }
            sprintf(nm, "stage %d part %d: the %d main tricks refund %d dominoes in all, each switch its own number (16..46)", s + 1, p + 1, n, rf);
            chk(rf >= n * 24 && rf <= n * 46, nm);
            sprintf(nm, "stage %d part %d: %d hint tiles sit on the main loop of the part (A1)", s + 1, p + 1, hmain);
            chk(hmain >= 2, nm);
            finish_chain(&mt, &sc, &rq);
        }
    }

    /* ---- 14. FAST is faster and its day is the original's shorter day; the speed score comes from UP and DOWN,
     * not from the SLOW/FAST start choice ---- */
    {
        int slowf, fastf, slow_score, fast_score;
        begin(0, 0); slowf = bot_play(20000);
        chk(state == ST_RESULT, "the bot clears stage 1 at SLOW");
        slow_score = score;
        begin(0, 1);
        chk(state == ST_RUN && speed_sel == 1, "the FAST selection reaches the run");
        chk(stam <= STAM_MAX * DAY_FAST_PCT / 100 + 5, "the FAST start has the original's shorter day (about 65% of the SLOW day)");
        plat = -200; { int s0 = score; step(PAD_UP, 20); chk(score == s0 + 10, "holding UP in a FAST run earns the same 1 point every 2 frames"); }
        fastf = bot_play(20000);
        chk(state == ST_RESULT, "the bot clears stage 1 at FAST too");
        chk(fastf < slowf, "FAST clears in fewer frames than SLOW");
        fast_score = score;
        chk(fast_score > 0 && slow_score > 0, "both clears score");
        begin(0, 0);
        plat = -200; step(0, 20);
        chk(score == 0, "normal speed with no throttle scores nothing: the FAST mode itself adds no points");
        ps16 = 0;
    }
    /* the original's FAST speed mode doubles a trick's value before its chain link (0x800a5248 != 0): the pool-table
     * 150 paid "300" and the card house 200 paid "400" then "400X2" (= 800) in the original's own attract reel */
    begin(0, 1);
    {
        int f = 0, v = gad[0].val;
        while (f < 3200 && !gad[0].fired && state != ST_FAIL) { step(bot_pad(), 1); f++; }   /* the short accel burst (40 frames) makes the lap a little longer than before */
        chk(gad[0].fired && state == ST_CUT, "a FAST run fires the first trick the same way");
        { int sc = score, early = 0;
          f = 0; while (f < 400 && state == ST_CUT) { step(0, 1); f++; if (state == ST_CUT && score != sc) early = 1; }
          chk(state == ST_CHAIN, "the trick cutscene ends by itself in the FAST run too");
          chk(!early, "at FAST nothing is paid while the cutscene plays either");
          chk(pop_t > 0 && pop_bonus == 2 * v && pop_mul == 1, "at FAST the popup shows twice the trick's SLOW value (K doubled, as in the original)");
          chk(score - sc >= 2 * v, "at FAST the trick pays twice its SLOW value at the end of its cutscene"); }
    }
    begin(0, 0);
    /* ---- 15. START pauses; CIRCLE or START resumes; EXIT resumes at once; RESTART and RETIRE ask ARE YOU SURE? ---- */
    begin(0, 0);
    step(PAD_CROSS, 30);
    press(PAD_START);
    chk(state == ST_PAUSE, "START during the run pauses the game");
    { int ps = ps16; step(0, 10); chk(ps16 == ps, "nothing moves while paused"); }
    press(PAD_START);
    chk(state == ST_RUN, "START again resumes the run");
    press(PAD_START);
    press(PAD_CIRCLE);
    chk(state == ST_RUN, "CIRCLE (the original's exit button) on the pause screen resumes the run");
    press(PAD_START);
    press(PAD_DOWN);
    chk(pause_i == 1, "DOWN picks RETIRE on the pause screen");
    press(PAD_DOWN);
    chk(pause_i == 2, "DOWN again picks EXIT");
    press(PAD_CROSS);
    chk(state == ST_RUN, "OK on EXIT resumes the run at once, without a question");
    press(PAD_START);
    press(PAD_CROSS);
    chk(state == ST_PAUSE && pause_confirm && !pause_yes, "OK on RESTART asks ARE YOU SURE? with NO picked first");
    press(PAD_CROSS);
    chk(state == ST_PAUSE && !pause_confirm && pause_i == 0, "NO on ARE YOU SURE? goes back to the pause rows");
    press(PAD_CROSS);
    press(PAD_LEFT);
    chk(pause_confirm && pause_yes, "LEFT picks YES");
    press(PAD_CIRCLE);
    chk(state == ST_PAUSE && !pause_confirm, "CIRCLE cancels ARE YOU SURE? back to the pause rows");
    { int c0 = continues; press(PAD_CROSS); press(PAD_LEFT); press(PAD_CROSS);
      chk(state == ST_CARD && continues == c0 - 1, "YES on RESTART opens the stage card and spends one restart, like the original"); }
    begin(0, 0);
    press(PAD_START);
    press(PAD_DOWN);
    press(PAD_CROSS);
    press(PAD_LEFT);
    press(PAD_CROSS);
    chk(state == ST_TITLE, "YES on RETIRE returns to the title");

    /* ---- 16. sound effects: the original's SE bank goes into SPU RAM, and game events key SPU voices ---- */
    {
        int k0;
        chk(se_ready && host_spu_bank_write_n == SE_BANK_LEN, "the sound-effect bank is uploaded to SPU RAM at boot (bank at SPU 0x4000)");
        chk(SE_NSONG == 31 && SE_NEV > 100 && SE_NSMP > 0, "the sound-effect tables hold the 27 original SE sequences plus the READY, HURRY UP, RANK and NAME ENTRY cues");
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
        chk(host_spu_keyon_n > k0 && se_song == SE_READY, "confirming the stage card plays the READY cue and keys a voice");
        k0 = host_spu_keyon_n;
        step(0, 60);
        chk(host_spu_keyon_n > k0, "the GO cue keys a voice when the READY beat ends");
        /* HURRY UP cue: once, when the day runs low */
        warp_stage(0); stam = HURRY_UP + 3; k0 = host_spu_keyon_n;
        step(0, 10);
        chk(hurry_done && se_song == SE_HURRY && host_spu_keyon_n > k0, "the HURRY UP cue plays once when the day runs low");
        se_song = -1; step(0, 10);
        chk(se_song < 0, "HURRY UP does not start again in the same run");
        /* a new best rank gets its own jingle, and NAME ENTRY! opens with its own jingle */
        best_rank[0] = 0; stage_best[0] = 0; begin(0, 0); bot_play(20000);
        chk(state == ST_RESULT && name_new && se_song == SE_RANK, "a new best rank on the results plays the rank jingle");
        step(0, 70); press(PAD_START);
        chk(state == ST_NAME && se_song == SE_NAME, "NAME ENTRY! opens with its own jingle");
        to_title();
    }

    /* ---- 17. new stage trick counts, names and the planned rank ladder ---- */
    {
        chk(STAGES[0].ngad == 7 && STAGES[0].need == 5, "The Quick Mart has five required tricks and two optional switches");
        chk(STAGES[1].ngad == 8 && STAGES[1].need == 6, "The Toy Store has six required tricks and two optional switches");
        chk(STAGES[2].ngad == 9 && STAGES[2].need == 7, "The Diner Kitchen has seven required tricks and two optional switches");
        chk(STAGES[3].ngad == 9 && STAGES[3].need == 7, "The Video Arcade has seven required tricks and two optional switches");
        chk(STAGES[4].ngad == 9 && STAGES[4].need == 7, "The Beach Boardwalk has seven required tricks and two optional switches");
        chk(STAGES[5].ngad == 10 && STAGES[5].need == 8, "The Train Station has eight required tricks and two optional switches");
        chk(STAGES[6].nparts == 3 && STAGES[6].parts[0].ngad == 5 && STAGES[6].parts[1].ngad == 5 && STAGES[6].parts[2].ngad == 4
            && STAGES[6].parts[0].need == 5 && STAGES[6].parts[1].need == 5 && STAGES[6].parts[2].need == 4,
            "The Domino Factory plays three parts (conveyor, press, mother domino) with 5+5+4 tricks");
        chk(strcmp(STAGES[0].name, "QUICK MART") == 0 && strcmp(STAGES[1].name, "TOY STORE") == 0
            && strcmp(STAGES[4].name, "BEACH BOARDWALK") == 0 && strcmp(STAGES[6].name, "DOMINO FACTORY") == 0,
            "the seven stage cards carry the new stage titles");
        chk(strcmp(STAGES[0].gad[1].name, "REGISTER JACKPOT") == 0 && strcmp(STAGES[3].gad[6].name, "HIGH-SCORE BOARD") == 0
            && strcmp(STAGES[6].parts[2].gad[3].name, "MOTHER DOMINO") == 0,
            "every switch has its own new trick name");
        chk(RIVAL_SCORE[0][0] == 5000 && RIVAL_SCORE[0][9] == 1100 && RIVAL_SCORE[5][0] == 6500, "each new stage has its ten rival scores (the disc's table scaled up by stage difficulty, A5)");
        chk(STAGES[7].ngad == 8 && STAGES[7].need == 6 && STAGES[7].nparts == 1 && STAGES[7].supply0 == 130,
            "the hidden BATTLEFIELD is one loop with eight switches (six required) and 130 dominoes");
        chk(strcmp(STAGES[7].name, "BATTLEFIELD") == 0 && !strcmp(RIVAL_NAME[7][0], "TEDDY") && !strcmp(RIVAL_NAME[7][9], "BALL") && RIVAL_SCORE[7][0] == 6300 && RIVAL_SCORE[7][9] == 1390,
            "the hidden stage card reads BATTLEFIELD, with its ten play-room rivals and scores");
        chk(!strcmp(RIVAL_NAME[0][0], "SODA") && !strcmp(RIVAL_NAME[3][0], "PIXEL") && !strcmp(RIVAL_NAME[6][9], "MOLD"),
            "the rival names come from the new stage JSON, one row a stage");
        chk(STAGES[0].gad[5].required == 0 && STAGES[0].gad[6].required == 0 && STAGES[1].parts[0].gad[0].required == 1
            && STAGES[1].parts[0].gad[7].required == 0 && STAGES[1].parts[0].gad[7].route == 1,
            "the generated switch tables keep their names, required flags and alternate-route switch");
        chk(rank_for(0, 499) == -1 && rank_for(0, 500) == 0 && rank_for(0, 1200) == 1, "stage 1 starts at 500 (TOWN) and 1200 (CITY)");
        { int ok = 1; for (int s = 0; s < NSTAGE; s++) { if (rank_for(s, RANK_THR[s][0] - 1) != -1) ok = 0;
            for (int r = 0; r < 8; r++) if (rank_for(s, RANK_THR[s][r]) != r) ok = 0; if (rank_for(s, 999999) != 7) ok = 0; }
          chk(ok, "every stage's eight planned rank thresholds map to TOWN..UNIVERSE"); }
        chk(rank_for(0, 9000) == 4 && strcmp(RANKWORD[4], "U.S.") == 0, "9000 on stage 1 is U.S.");
        chk(rank_for(1, 25900) == 7 && rank_for(4, 32150) == 7 && rank_for(6, 31200) == 7 && rank_for(0, 24000) == 7 && rank_for(0, 23999) == 6,
            "the top thresholds of the stages are tuned to the new economy (UNIVERSE sits above a normal clear, A10)");
    }
    {
        int s0 = stage; stage = 0;
        chk(placing(6000) == 1 && placing(5000) == 1 && placing(4999) == 2 && placing(1200) == 10 && placing(0) == 10,
            "placing comes from the stage's ten rival scores");
        stage = 1;
        chk(placing(RIVAL_SCORE[1][0]) == 1 && placing(RIVAL_SCORE[1][0] - 1) == 2 && RIVAL_SCORE[1][0] != RIVAL_SCORE[0][0],
            "stage 2 placing uses stage 2's own rivals: 1st place must be earned");
        stage = s0;
    }

    /* ---- 18. the results screen: rank, NUMBERS LEFT and the best rank per stage ---- */
    {
        int f;
        begin(0, 0);
        stage_best[0] = 0; best_rank[0] = -1; clear_rank = -1; clear_rank_was = -1;
        f = bot_play(20000);
        chk(state == ST_RESULT && stage == 0, "the bot clears stage 1 again for the rank checks");
        chk(clear_rank == rank_for(0, score), "the clear sets the rank from the final score");
        chk(clear_rank >= 0 && best_rank[0] == clear_rank, "the stage's best rank follows the clear");
        chk(clear_rank_was == -1 && clear_rank > clear_rank_was, "the first rank on a stage is a new best (RANK IN)");
        chk(supply > 0, "NUMBERS LEFT is the dominoes left in stock");
        chk(score == (int)stage_best[0] && score > 0, "the stage's best score is kept per stage");
        chk(name_new, "a new best score offers NAME ENTRY! on the results screen");
        leave_results();
        chk(state == ST_CARD && stage == 1, "START moves on to the stage 2 card after the rank clear");
    }

    /* ---- 19. hint tiles link the chain across a gap ---- */
    {
        int f = 0, hi = -1;
        begin(0, 0);
        stage_data(2);
        for (int i = 0; i < STAGES[stage].ntile; i++) if (tiles[i].kind == TK_HINT && tiles[i].route == 0) { hi = i; break; }
        chk(hi >= 0, "the diner kitchen has a main-route hint tile");
        ps16 = (tiles[hi].s - 4000) << 4; plat = 0;
        step(PAD_CROSS, 1);
        chk(ndom == 1, "a single domino is laid on the course before the hint");
        ps16 = (tiles[hi].s - 10) << 4; plat = tiles[hi].lat - RAIL_OFF;   /* the domino lands on the hint cell */
        step(PAD_SQUARE, 1);
        { char hb[200]; sprintf(hb, "the second domino stands on the hint tile, far ahead (ndom=%d d1 s=%d lat=%d hi=%d ts=%d tlat=%d at=%d)", ndom, ndom > 1 ? dom[1].s : 0, ndom > 1 ? dom[1].lat : 0, hi, tiles[hi].s, tiles[hi].lat, ndom > 1 ? hint_at_dom(&dom[1]) : -9);
          chk(ndom == 2 && hint_at_dom(&dom[1]) == hi, hb); }
        ps16 = (tiles[hi].s - 4000) << 4; plat = dom[0].lat - RAIL_OFF;
        while (f < 4000 && state != ST_CHAIN) { step(0, 1); f++; }
        chk(state == ST_CHAIN || state == ST_CUT, "the lap starts the chain at the first domino");
        f = 0; while (f < 1200 && (state == ST_CHAIN || state == ST_CUT)) { step(0, 1); f++; }
        chk(state == ST_RUN && ndom == 0 && score > 0, "the hint tile links the chain across the gap and both dominoes fall");
        stage_data(0);
    }

    /* ---- 20. continues: three per new game, a retry spends one, none left goes to the title ---- */
    {
        begin(0, 0);
        chk(continues == CONTINUES_NEW && CONTINUES_NEW == 5, "a new game starts with five continues");
        continues = 0;
        stam = 2; step(0, 6);
        chk(state == ST_FAIL, "zero stamina is GAME OVER with no continues left");
        step(0, 70); press(PAD_START);
        chk(state == ST_TITLE, "START on GAME OVER with no continues goes to the title");
    }

    /* ---- 21. character traits and unlocks ---- */
    {
        int a, b;
        for (int i = 0; i < NCHAR; i++) unlocked[i] = 1;
        begin(0, 0);
        a = ps16; step(0, 20); a = ps16 - a;        /* Mr. Domino: 100% speed */
        begin(2, 0);                                 /* Bruce: +8% */
        b = ps16; step(0, 20); b = ps16 - b;
        chk(b > a, "Bruce runs faster than Mr. Domino");
        begin(3, 0);                                 /* Pierre: -15% */
        b = ps16; step(0, 20); b = ps16 - b;
        chk(b < a, "Pierre runs slower than Mr. Domino");
        begin(3, 0); plat = -200; step(PAD_UP, 20);
        chk(score == 10, "Pierre's slower stride does not change the speed score: UP still earns 1 point every 2 frames");
        begin(0, 0);
        { ps16 = 0; plat = 0; int s0 = stam; step(0, 40); a = s0 - stam; }
        begin(3, 0);
        { ps16 = 0; plat = 0; int s0 = stam; step(0, 40); b = s0 - stam; }
        chk(b > a && a > 0, "Pierre's breath runs out faster than Mr. Domino's");
        begin(5, 0);                                 /* AIDOM: the fastest hero, with the longest breath */
        b = ps16; step(0, 20); b = ps16 - b;
        chk(b > a * 125 / 100 - 1, "AIDOM is the fastest character: +25% on Mr. Domino's speed");
        begin(0, 0);
        { ps16 = 0; plat = 0; int s0 = stam; step(0, 40); a = s0 - stam; }
        begin(5, 0);
        { ps16 = 0; plat = 0; int s0 = stam; step(0, 40); b = s0 - stam; }
        chk(a > 0 && b == 0 && stam == day_max(), "AIDOM never tires: his day gauge does not drain at all (A6)");
        { int f = 0; while (f < 3000 && state != ST_CUT && state != ST_RESULT && state != ST_FAIL) { step(bot_pad(), 1); f++; }
          chk(state == ST_CUT && tricks == 1 && cut_g >= 0 && supply == STAGES[0].supply0 - ndom + gad[cut_g].refund / 2,
              "AIDOM gets half the domino refund of the other heroes (A6)"); }
        campaign_done = 0; for (int i = 0; i < NCHAR; i++) unlocked[i] = 0;
        for (int i = 0; i < NSTAGE; i++) best_rank[i] = 4;
        unlock_check();
        chk(!unlocked[2] && !unlocked[3] && !unlocked[4] && !unlocked[5] && !bonus_open(), "no unlocks before the game is beaten (AIDOM and the BATTLEFIELD closed too)");
        campaign_done = 1; best_rank[0] = 0;
        character = 2; unlocked[2] = 0; unlock_check();
        chk(!unlocked[2], "Bruce does not answer when a character other than Mr. or Miss Domino beats the game (A9)");
        character = 5; unlocked[2] = 0; unlock_check();
        chk(!unlocked[2], "Bruce does not answer to AIDOM either (A9)");
        character = 0; unlock_check();
        chk(unlocked[2] && !unlocked[3] && !unlocked[4] && !unlocked[5] && !bonus_open(), "beating the game with Mr. Domino unlocks Bruce; Pierre, D-M-?0, AIDOM and the BATTLEFIELD still wait");
        for (int i = 0; i < NSTAGE; i++) best_rank[i] = 2; unlock_check();
        chk(unlocked[3] && !unlocked[4] && !unlocked[5] && !bonus_open(), "County on every stage unlocks Pierre; D-M-?0, AIDOM and the BATTLEFIELD stay locked");
        for (int i = 0; i < NSTAGE; i++) best_rank[i] = 4; best_rank[7] = -1; unlock_check();
        chk(unlocked[4] && unlocked[5] && bonus_open(), "U.S. on the campaign stages unlocks D-M-?0, and with Pierre and D-M-?0 unlocked AIDOM and the BATTLEFIELD open (stage 8 needs no rank of its own)");
        campaign_done = 0; unlock_check();
        chk(unlocked[5] && bonus_open(), "AIDOM and the BATTLEFIELD stay open once unlocked");
        for (int i = 0; i < NCHAR; i++) unlocked[i] = 1;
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
        /* rows 2..5: SPEED UP, SLOW DOWN, STEER LEFT and STEER RIGHT are remappable too (A9: five rows) */
        btn_a[0] = 0;
        to_options();
        for (int i = 0; i < 4 && opt_i != 2; i++) press(PAD_DOWN);
        press(PAD_CROSS);
        step(0, 12);
        chk(state == ST_HOWTO && howto_page == 0 && assign_i == 0 && btn_a[0] == 0 && btn_a[1] == 0 && btn_a[2] == 1 && btn_a[3] == 2 && btn_a[4] == 3,
            "BUTTON ASSIGN lists all five actions: LAY (any face), UP, DOWN, LEFT, RIGHT");
        press(PAD_DOWN);
        chk(assign_i == 1, "DOWN picks the SPEED UP row");
        press(PAD_RIGHT); press(PAD_RIGHT); press(PAD_RIGHT); press(PAD_RIGHT);
        chk(btn_a[1] == 4, "RIGHT cycles SPEED UP onto CROSS");
        press(PAD_DOWN); press(PAD_LEFT);
        chk(btn_a[2] == 0, "DOWN picks SLOW DOWN and LEFT cycles it onto UP");
        press(PAD_DOWN); press(PAD_RIGHT); press(PAD_LEFT);
        chk(btn_a[3] == 2, "STEER LEFT cycles right and back to SQUARE");
        press(PAD_DOWN); press(PAD_LEFT); press(PAD_RIGHT);
        chk(btn_a[4] == 3, "STEER RIGHT cycles left and back to TRIANGLE");
        press(PAD_CIRCLE);
        chk(state == ST_OPTIONS, "CIRCLE leaves the button assignment page");
        lay_mode = 2; btn_a[0] = 2; btn_a[1] = 4; btn_a[2] = 1; btn_a[3] = 2; btn_a[4] = 3;
        begin(0, 0);
        chk(state == ST_RUN, "a remapped control set starts a run");
        plat = -200; { int nd0 = ndom; step(PAD_CROSS, 20);
          chk(score == 10 && ndom == nd0, "with SPEED UP on CROSS and LAY on CIRCLE, CROSS earns the speed bonus (1 a step) and lays nothing");
          step(PAD_CIRCLE, 20);
          chk(ndom > nd0, "CIRCLE lays dominoes"); }
        lay_mode = 0; btn_a[0] = 0; btn_a[1] = 0; btn_a[2] = 1; btn_a[3] = 2; btn_a[4] = 3;
    }

    /* ---- 23. the save block, the memory-card file and the FORMAT / SAVE / LOAD menu ---- */
    {
        save_data_t sv, out; uint8_t blk[SAVE_BLOCK_SIZE];
        memset(&sv, 0, sizeof sv); sv.stage = 3; sv.character = 2; sv.speed = 1; sv.lay = 4; sv.bgm = 6; sv.se = 7; sv.voice = 5;
        sv.continues = 2; sv.unlocked[2] = 1; sv.unlocked[5] = 1; sv.best_rank[0] = 4; sv.best_rank[6] = -1; sv.best_rank[7] = 5;
        sv.stage_best[0] = 12345; sv.stage_best[4] = 28000; sv.stage_best[6] = 33333; sv.stage_best[7] = 44444;
        sv.btn[0] = 3; sv.btn[1] = 5; sv.btn[2] = 2; sv.btn[3] = 6; sv.btn[4] = 7;
        sv.ta_best[0] = 4200; sv.ta_best[7] = 9180;
        save_pack(&sv, blk);
        sv.name[0] = 'A'; sv.name[1] = 'C'; sv.name[2] = 'E';
        save_pack(&sv, blk);
        chk(blk[0] == 'D' && blk[1] == 'M' && blk[2] == 'N' && blk[3] == '2' && blk[4] == 5, "the save block carries the DMN2 header and version 5 (button assign and TIME ATTACK times)");
        { uint32_t sum = 0; for (int i = 0; i < 108; i++) sum += blk[i];
          chk((uint32_t)blk[108] == (sum & 255) && (uint32_t)blk[109] == ((sum >> 8) & 255) && (uint32_t)blk[110] == ((sum >> 16) & 255) && (uint32_t)blk[111] == ((sum >> 24) & 255),
              "the version 5 checksum at byte 108 covers the first 108 bytes"); }
        chk(blk[60] == 'A' && blk[61] == 'C' && blk[62] == 'E', "the save block carries the 3-glyph high-score name");
        chk(blk[68] == 3 && blk[69] == 5 && blk[72] == 7 && blk[76] == 4200 % 256 && blk[104] == (int)((9180 >> 0) & 255),
            "the button assign bytes (68..72) and the TIME ATTACK times (76..107) sit at their fixed offsets");
        chk(save_unpack(&out, blk) && out.stage == 3 && out.character == 2 && out.speed == 1 && out.lay == 4 &&
            out.bgm == 6 && out.se == 7 && out.voice == 5 && out.continues == 2 && out.unlocked[2] == 1 && out.unlocked[5] == 1 &&
            out.best_rank[0] == 4 && out.best_rank[3] == 0 && out.best_rank[7] == 5 && out.stage_best[0] == 12345 &&
            out.stage_best[4] == 28000 && out.stage_best[6] == 33333 && out.stage_best[7] == 44444 &&
            out.btn[0] == 3 && out.btn[1] == 5 && out.btn[2] == 2 && out.btn[3] == 6 && out.btn[4] == 7 &&
            out.ta_best[0] == 4200 && out.ta_best[7] == 9180 && out.name[0] == 'A' && out.name[1] == 'C' && out.name[2] == 'E',
            "the save block round-trips every field (including AIDOM's unlock, stage 8's rank and best score, the name, buttons and times)");
        blk[25] ^= 1;
        chk(!save_unpack(&out, blk), "a changed byte fails the save checksum");
        {   /* an old version 2 block (five characters, seven stages) still loads */
            save_data_t o3; uint8_t v2[SAVE_BLOCK_SIZE]; memset(v2, 0, sizeof v2);
            v2[0] = 'D'; v2[1] = 'M'; v2[2] = 'N'; v2[3] = '2'; v2[4] = 2; v2[6] = 3; v2[7] = 2; v2[8] = 1; v2[10] = 8; v2[11] = 8; v2[12] = 8;
            v2[14 + 2] = 1; v2[14 + 3] = 1; v2[14 + 4] = 1; v2[19 + 0] = 4; v2[19 + 6] = (uint8_t)-1;
            v2[26 + 0] = 0x39; v2[27 + 0] = 0x30;         /* stage 1 best 12345 */
            uint32_t sum = 0; for (int i = 0; i < 60; i++) sum += v2[i];
            v2[60] = sum & 255; v2[61] = (sum >> 8) & 255; v2[62] = (sum >> 16) & 255; v2[63] = (sum >> 24) & 255;
            chk(save_unpack(&o3, v2) && o3.stage == 3 && o3.character == 2 && o3.unlocked[4] == 1 && o3.unlocked[5] == 0 &&
                o3.best_rank[0] == 4 && o3.best_rank[6] == -1 && o3.best_rank[7] == -1 && o3.stage_best[0] == 12345 && o3.stage_best[7] == 0 && o3.speed == 1,
                "an old version 2 save still loads: five characters, seven stages, AIDOM and the BATTLEFIELD locked");
        }
        {   /* an old version 4 block (name, no buttons / times) still loads with the default controls and no times */
            save_data_t o4; uint8_t v4[SAVE_BLOCK_SIZE]; memset(v4, 0, sizeof v4);
            v4[0] = 'D'; v4[1] = 'M'; v4[2] = 'N'; v4[3] = '2'; v4[4] = 4; v4[6] = 2; v4[7] = 1; v4[8] = 1; v4[10] = 8; v4[11] = 8; v4[12] = 8;
            v4[14] = 1; v4[15] = 1; v4[20] = 4; for (int i = 1; i < 8; i++) v4[20 + i] = (uint8_t)-1;
            v4[28] = 0x39; v4[29] = 0x30; v4[60] = 'A'; v4[61] = 'C'; v4[62] = 'E';
            uint32_t sum = 0; for (int i = 0; i < 64; i++) sum += v4[i];
            v4[64] = (uint8_t)(sum & 255); v4[65] = (uint8_t)((sum >> 8) & 255); v4[66] = (uint8_t)((sum >> 16) & 255); v4[67] = (uint8_t)((sum >> 24) & 255);
            chk(save_unpack(&o4, v4) && o4.stage == 2 && o4.character == 1 && o4.name[0] == 'A' && o4.stage_best[0] == 12345 &&
                o4.btn[0] == 0 && o4.btn[1] == 0 && o4.btn[2] == 1 && o4.btn[3] == 2 && o4.btn[4] == 3 && o4.ta_best[0] == 0 &&
                o4.ta_best[7] == 0 && o4.best_rank[0] == 4 && o4.best_rank[6] == -1,
                "an old version 4 save still loads: default buttons (any-face, UP, DOWN, LEFT, RIGHT) and no TIME ATTACK times");
        }
        {   /* a save that names the bonus stage or AIDOM without the unlock is brought back to a legal state */
            save_data_t s5; memset(&s5, 0, sizeof s5); save_default(&s5); s5.stage = 7; s5.character = 5; s5.unlocked[5] = 1;
            save_apply(&s5);
            chk(stage == 0 && character == 0 && !unlocked[5] && !bonus_open(), "a save on the BATTLEFIELD with AIDOM, without the four heroes, falls back to stage 1 and Mr. Domino");
            save_default(&s5); s5.stage = 7; s5.character = 5; for (int i = 0; i < NCHAR; i++) s5.unlocked[i] = 1; s5.best_rank[7] = 3; s5.stage_best[7] = 5150;
            save_apply(&s5);
            chk(stage == 7 && character == 5 && bonus_open() && charO[5].h->nv == CH_NV[5] && clipnv[0] == CH_NV[5] && best_rank[7] == 3 && stage_best[7] == 5150,
                "a save with everything unlocked resumes on the BATTLEFIELD with AIDOM selected and his own clips loaded");
            have_save = 0; character = 0; load_stage(0); reset_level(); load_character_anim(0);
        }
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
        chk(state == ST_MENU && menu_count() == 5 && menu_kind(1) == 1 && menu_kind(2) == 2 && menu_kind(3) == 4 && menu_kind(4) == 3,
            "with a save loaded the menu shows CONTINUE, and TIME ATTACK after it (a stage best is on the card)");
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

    /* ---- 23b. static scenery: the seven new stages carry their scaled prop sets ---- */
    {
        static const int NSC[8] = {128, 128, 128, 128, 128, 128, 109, 87};   /* tools/gen_stage_art.py: room scenery + the board-edge objects (capped at the 128 scenery limit) */
        int ok = 1;
        for (int n = 0; n < NSTAGE; n++) if (STAGES[n].nscen != NSC[n]) ok = 0;
        chk(ok, "each new stage carries its own room scenery plus the board-edge objects (128, 128, 128, 128, 128, 128, 109 and the play-room BATTLEFIELD's 87)");
        chk(STAGES[0].scen[0].model >= 2 && STAGES[0].scen[0].variant == 0 && STAGES[0].scen[0].y == 0,
            "the Quick Mart places its own scenery models (not the domino or pad) on the flat floor");
        chk(STAGES[5].scen[0].model >= 2 && STAGES[5].scen[0].y == 0 && STAGES[6].nscen > 0 && STAGES[6].scen[0].model >=2 && STAGES[6].scen[0].y == 0,
            "the train station and factory place their own scenery models on the flat floor");
        for (int n = 0; n < NSTAGE; n++) {
            load_stage(n); reset_level();
            { const scen_t *sc = STAGES[n].scen; int all = 1;
              for (int i = 0; i < STAGES[n].nscen; i++) if (sc[i].model >= nprop || sc[i].yaw >= 4096) all = 0;
              chk(all, "every scenery model index is a model of the stage's prop file and every yaw fits 4096 units"); }
            load_stage(n); reset_level(); begin(0, 0); step(0, 40);
            chk(state == ST_RUN, "stage run starts and draws its scenery without a fault");
        }
        load_stage(0); reset_level();
        begin(0, 0); step(0, 40);
        chk(state == ST_RUN && STAGES[0].nscen == 128, "the Quick Mart run draws its scenery (room props and the board-edge objects) without a fault");
    }

    /* ---- 24. obstacle intruders: the patrol walks its stretch of lane and a hit makes Dom reel, not die ---- */
    {
        int p0;
        for (int i = 0; i < NCHAR; i++) unlocked[i] = 1;
        load_stage(0); reset_level();
        chk(OBS[0].lo == 4800 && OBS[0].hi == 6400 && OBS[0].lat == 100, "the Quick Mart has its intruder patrol on the middle stretch of the main ring");
        chk(obs_pos14 == OBS[0].hi * 14 && !obs_active, "the intruder waits at the high end of its stretch until Dom leaves the start cell");
        begin(0, 0);
        { int s0 = obs_pos14; step(0, 60); chk(ps16 > (200 << 4) && obs_pos14 != s0, "the intruder patrols its stretch of lane once Dom runs on"); }
        ps16 = ((obs_pos14 + 7) / 14) << 4; plat = OBS[0].lat;            /* stand right on the intruder */
        step(0, 1);
        chk(reel_t > 0 && state == ST_RUN, "running into the intruder makes Dom stumble, not die");
        chk(player_clip() == 4, "he shows his stumble clip while he reels");
        { int t0 = reel_t, pb0 = ps16;
          step(0, 8);
          chk(ps16 > pb0, "he keeps running while he reels (the hit does not stop him)");
          chk(plat != OBS[0].lat, "the hit shoves him sideways out of the intruder's lane");
          chk(reel_t < t0, "the hit does not arm again while he is still reeling");
          step(0, 8);
          chk((plat - OBS[0].lat >= CELL) || (OBS[0].lat - plat >= CELL), "the shove carries him a cell clear of the intruder's lane");
          chk(rail_lat(plat) != rail_lat(OBS[0].lat), "the shove changes his domino lane, so the line he was laying breaks"); }
        step(0, REEL_LEN);
        chk(reel_t == 0, "the stumble wears off after a second");
        p0 = ps16; step(0, 5);
        chk(ps16 > p0, "then Dom runs on");
        /* in the intruder's lane with no steering held, he runs through the patrol: one reel, then past it */
        reel_t = 0; ps16 = (((obs_pos14 + 7) / 14) - 200) << 4; plat = OBS[0].lat;
        { int hits = 0, last = 0, shove = 0, start = ps16, f;
          for (f = 0; f < 160 && state == ST_RUN; f++) {
              step(0, 1);
              if (reel_t > last) hits++;
              last = reel_t;
              if (plat != OBS[0].lat) shove = 1;
          }
          chk(state == ST_RUN && hits == 1, "a run through the intruder's lane gets reeled once, not trapped");
          chk(shove && ps16 > start + 1500, "he is shoved aside and runs on past the intruder"); }
        /* the intruder is one of the other heroes, as the original's unselected-character jama */
        stage = 0; character = 0; load_character_anim(0);
        chk(intruder_who() == 1, "with Mr. Domino in play the Quick Mart intruder is Miss Domino");
        { int ok = 1; for (int s = 0; s < NSTAGE; s++) for (int c = 0; c < NCHAR; c++) {
              stage = s; character = c; int w = intruder_who();
              if (w == c || w < 0 || w >= NCHAR || !unlocked[w]) ok = 0; }
          chk(ok, "the intruder is always another unlocked hero, never the one in play"); }
        stage = 0; character = 0; load_character_anim(0);
        hero_pips = 0;
        { int f = 0; begin(0, 0); while (f < 200 && state != ST_FAIL) { step(bot_pad(), 1); f++; } }
        chk(state == ST_RUN || state == ST_CHAIN || state == ST_CUT, "the run draws the intruder hero with the stage's scenery");
        hero_pips = 1;
        stage = 0; plat = 0; ps16 = 300 << 4; reel_t = 0;
    }

    /* ---- 25. music: SPU ADPCM stream from MOV/MUSIC.VAG, the song per screen, its loop, the voice volumes ---- */
    {
        int r0, k0, w0;
        to_title();
        step(0, 2);
        chk(bgm_ready && bgm_cur == BGM_TITLE && bgm_started && host_spu_key[20] && host_spu_key[21],
            "the title screen streams the title song (12 - C4) on the SPU music voices 20/21");
        chk(host_cd_reads > 0 && host_cd_read_mode == CdlModeSpeed && !host_cd_play && host_cd_plays == 0,
            "the song is read with ordinary 2x data reads (CdRead speed mode), not CD Audio or CD-XA streaming");
        chk(host_spu_freq[20] == getSPUSampleRate(BGM_VAG_RATE) && host_spu_freq[21] == getSPUSampleRate(BGM_VAG_RATE)
            && host_spu_loop[20] >= (BGM_SPU_BASE >> 3) && host_spu_loop[21] >= (BGM_SPU_BASE >> 3),
            "the music voices play 44100 Hz stereo ADPCM from the SPU double buffer");
        chk(bgm_filled - bgm_played >= 2 && host_spu_write_n >= SE_BANK_LEN + BGM_CHUNK_BYTES * 2,
            "the stream fills the RAM ring and writes whole ADPCM chunks into SPU RAM (both buffers)");
        to_menu();
        step(0, 1);
        chk(bgm_cur == BGM_MENU && BGM_TRACK[BGM_MENU] == 8 && bgm_started, "the menu plays 12 - C4 too (song 8)");
        bgm_next_sect = BGM_SECT[bgm_cur] - BGM_CHUNK_SECT; bgm_filled = bgm_played = 0;
        step(0, 1);
        chk(bgm_next_sect == 0 && bgm_filled == 1 && bgm_cur == BGM_MENU, "when the stream reaches the end of the song it loops back to the top");
        step(0, 1);
        chk(bgm_filled >= 2, "the ring refills from the top of the song after the wrap");
        w0 = host_spu_write_n;
        { int n = 0; while (bgm_filled - bgm_played > 0 && n < 12) { bgm_spu_irq(); n++; } }
        chk(bgm_played > 0 && host_spu_write_n > w0 && host_spu_loop[21] - host_spu_loop[20] == (BGM_VAG_CHUNK >> 3)
            && (host_spu_loop[20] == (BGM_SPU_BASE >> 3) || host_spu_loop[20] == ((BGM_SPU_BASE + BGM_CHUNK_BYTES) >> 3)),
            "each SPU IRQ moves the next chunk into the SPU double buffer and sets the right voice loop offsets");
        step(0, 2);
        chk(bgm_filled - bgm_played >= 2, "the stream refills the RAM ring from the disc after the SPU drains it");
        load_stage(0); reset_level(); state = ST_RUN; timer = 0; step(0, 2);
        chk(bgm_cur == BGM_ST0 && BGM_TRACK[BGM_ST0] == 2, "a run in the Quick Mart plays the stage 1 song (song 2)");
        r0 = host_cd_reads; state = ST_RESULT; step(0, 2);
        chk(bgm_cur == BGM_ST0 && host_cd_reads >= r0, "the results screen keeps the song of the stage that just ended");
        load_stage(1); reset_level(); state = ST_RUN; timer = 0; step(0, 2);
        chk(bgm_cur == BGM_ST1 && BGM_TRACK[BGM_ST1] == 6, "stage 2 (Toy Store) has its own song: the B9 remap plays song 6");
        load_stage(5); reset_level(); state = ST_RUN; timer = 0; step(0, 2);
        chk(bgm_cur == BGM_ST5 && BGM_TRACK[BGM_ST5] == 7, "stage 6 has its own song: song 7");
        load_stage(6); reset_level(); state = ST_RUN; timer = 0; step(0, 2);
        chk(bgm_cur == BGM_ST6 && BGM_TRACK[BGM_ST6] == 8, "a run in the Domino Factory (last stage) plays 12 - C4 (song 8)");
        load_stage(7); reset_level(); state = ST_RUN; timer = 0; step(0, 2);
        chk(bgm_cur == BGM_ST7 && BGM_TRACK[BGM_ST7] == 2, "a run in the hidden BATTLEFIELD plays its own song (song 2, B9 remap)");
        state = ST_FAIL; step(0, 2);
        chk(bgm_cur == BGM_ST7 && host_spu_vol_l[20] > 0 && host_spu_vol_l[20] < 8 * 0x3FFF / 10,
            "GAME OVER fades the music down instead of a hard cut (B9)");
        step(0, 50);
        chk(bgm_cur == BGM_NONE && !bgm_started && host_spu_addr[20] == (BGM_DUMMY_ADDR >> 3) && host_spu_addr[21] == (BGM_DUMMY_ADDR >> 3),
            "after the 45-frame fade the music voices are parked on the silent dummy block and the music is off");
        state = ST_TITLE; sound_bgm = 5; step(0, 2);
        chk(host_spu_vol_l[20] == 5 * 0x3FFF / 10 && host_spu_vol_r[21] == 5 * 0x3FFF / 10 && host_spu_vol_r[20] == 0 && host_spu_vol_l[21] == 0,
            "the SOUND MIXING BGM bar sets the left/right music voice volumes");
        sound_bgm = 8;
        to_title();
        chk(host_spu_vol_l[20] == 8 * 0x3FFF / 10 && host_spu_vol_r[21] == 8 * 0x3FFF / 10, "the BGM volume follows the bar back up");
    }

    /* ---- 26. ending and staff roll after the last stage ---- */
    {
        for (int i = 0; i < NCHAR; i++) unlocked[i] = 1;
        unlocked[5] = 0;                               /* bonus closed: the factory is the last stage */
        to_title();
        load_stage(NSTAGE - 2); reset_level(); state = ST_RESULT; timer = 0; score = 1234; total = 5000; step(0, 62);
        chk(state == ST_RESULT, "the last stage's STAGE CLEAR screen waits for START");
        press(PAD_START);
        chk(state == ST_ENDING && timer < END_TAG, "with the bonus stage closed START on the factory's clear screen opens the ending");
        chk(grand == 6234, "the ending keeps the last running total (5000 + 1234) as the final score");
        chk(bgm_cur == BGM_TITLE && BGM_TRACK[bgm_cur] == 8, "the ending plays 12 - C4 (song 8)");
        step(0, 200);
        chk(state == ST_ENDING && timer >= 200, "the ending plays on its own (falling domino shot, then the character tag)");
        press(PAD_START);
        chk(state == ST_ENDING && timer >= END_TAG, "START skips the ending to the staff roll");
        step(0, 300);
        chk(state == ST_ENDING, "the staff roll keeps rolling on its own");
        press(PAD_START);
        chk(state == ST_TITLE && total == 0, "START on the staff roll returns to the title with the running total cleared");
        state = ST_ENDING; timer = END_TAG + STAFF_SPAN - 3; step(0, 10);
        chk(state == ST_TITLE, "the staff roll ends by itself at the title");
        for (int w = 0; w < NCHAR; w++) { character = w; state = ST_ENDING; timer = 200; step(0, 3); chk(state == ST_ENDING, "the ending tag draws for each of the six characters, AIDOM included"); }
        character = 0;
        /* bonus open: the factory's clear screen opens the BATTLEFIELD card first, and the BATTLEFIELD's clear screen the ending */
        for (int i = 0; i < NCHAR; i++) unlocked[i] = 1;
        to_title();
        load_stage(NSTAGE - 2); reset_level(); state = ST_RESULT; timer = 0; score = 100; total = 5000; step(0, 62); press(PAD_START);
        chk(state == ST_CARD && stage == 7 && !strcmp(STAGES[7].name, "BATTLEFIELD"), "with the bonus open START on the factory's clear screen opens the BATTLEFIELD card first");
        state = ST_RESULT; timer = 0; load_stage(NSTAGE - 1); reset_level(); score = 1234; total = 5000; step(0, 62); press(PAD_START);
        chk(state == ST_ENDING && grand == 6234, "START on the BATTLEFIELD's clear screen opens the ending with the running total kept");
        to_title();
    }

    /* ---- 27. title attract demo: real run, rotating demo stages and unlocked characters ---- */
    {
        chk(STAGES[7].demo == 0 && STAGES[0].demo && STAGES[1].demo && STAGES[2].demo && STAGES[3].demo
            && STAGES[4].demo && STAGES[5].demo && STAGES[6].demo,
            "stages 1-7 are in the title demo rotation; the hidden BATTLEFIELD is not");
        attract_seq = 0;
        to_title();
        step(0, ATTRACT_IDLE - 5);
        chk(!attract && state == ST_TITLE, "the title stays on the title until its idle time is up");
        step(0, 12);
        chk(attract && state == ST_RUN && stage == 0, "an untouched title starts the attract demo on the Quick Mart after its idle time");
        chk(bgm_cur == BGM_ST0 && BGM_TRACK[bgm_cur] == 2, "the attract demo plays the stage 1 song (song 2)");
        step(0, 300);
        chk(attract && (state == ST_RUN || state == ST_CHAIN || state == ST_CUT) && ndom > 1, "the demo plays a real run and lays dominoes by itself");
        press(PAD_START);
        chk(!attract && state == ST_TITLE, "any pad button leaves the attract demo and returns to the title");
        chk(bgm_cur == BGM_TITLE && BGM_TRACK[bgm_cur] == 8, "the title song comes back after the demo (song 8)");
        attract = 1; attract_t = ATTRACT_LEN + 1; state = ST_RUN; timer = 0; step(0, 1);
        chk(!attract && state == ST_TITLE, "the attract demo returns to the title when its time is up");
        {
            int nd = 0, nu = 0, want_s = 0, want_c = 0, k, c0 = character;
            for (int i = 0; i < NSTAGE; i++) if (STAGES[i].demo) nd++;
            for (int i = 0; i < NCHAR; i++) if (unlocked[i]) nu++;
            k = 1 % nd; for (int i = 0; i < NSTAGE; i++) if (STAGES[i].demo) { if (k == 0) { want_s = i; break; } k--; }
            k = 1 % nu; for (int i = 0; i < NCHAR; i++) if (unlocked[i]) { if (k == 0) { want_c = i; break; } k--; }
            attract_seq = 1; to_title(); step(0, ATTRACT_IDLE + 12);
            chk(attract && stage == want_s && stage != 0 && character == want_c && STAGES[stage].demo,
                "the next attract demo rotates to the next demo stage and the next unlocked character");
            press(PAD_START);
            chk(!attract && state == ST_TITLE && character == c0, "leaving the demo restores the player's chosen character");
        }
        {   /* the demo keeps to lane 0 and steers round a reset tile near it */
            int ti = -1; load_stage(0); reset_level(); state = ST_RUN; timer = 0; attract = 1; attract_t = 0;
            for (int i = 0; i < cp->ntile; i++) if (tiles[i].route == 0 && tiles[i].kind == TK_RESET && tiles[i].lat > -230 && tiles[i].lat < 230) { ti = i; break; }
            chk(ti >= 0, "stage 1 has a reset tile near lane 0 for the demo to steer round");
            if (ti >= 0) {
                ps16 = (tiles[ti].s - 120) * 16; plat = 0; pad_real = 0; btn = 0; attract_tick();
                chk(btn & (tiles[ti].lat >= 0 ? PAD_LEFT : PAD_RIGHT), "the attract demo steers round a reset tile near lane 0");
            }
            attract = 0; attract_char_saved = 0; to_title();
        }
        to_title();
    }

    /* ---- 28. NAME ENTRY! on a new best: 3 glyphs, the ranking shows the name, the save keeps it ---- */
    {
        save_data_t sv, out; uint8_t blk[SAVE_BLOCK_SIZE];
        char nb[4];
        lay_mode = 0; character = 0;                /* the save test above left the TRIANGLE lay button loaded */
        begin(0, 0);
        chk(!name_new, "a run in progress has no NAME ENTRY pending");
        stage_best[0] = 0; best_rank[0] = -1; clear_rank = -1; clear_rank_was = -1;
        bot_play(20000);
        chk(state == ST_RESULT && name_new, "a new best score arms NAME ENTRY! on the results");
        step(0, 70); press(PAD_START);
        chk(state == ST_NAME && name_i == 0, "START on a new best opens NAME ENTRY with the first slot picked");
        chk(se_song == SE_NAME, "NAME ENTRY! plays its own jingle when it opens");
        chk(player_name[0] == 'Y' && player_name[1] == 'O' && player_name[2] == 'U', "the name starts on the default YOU");
        press(PAD_RIGHT);
        chk(player_name[0] == 'Z', "RIGHT goes to the next glyph");
        for (int i = 0; i < 26; i++) press(PAD_LEFT);
        chk(player_name[0] == ' ', "LEFT steps back down the alphabet to the space before A");
        press(PAD_LEFT);
        chk(player_name[0] == '\'', "the picker wraps to its last symbol");
        press(PAD_RIGHT); press(PAD_RIGHT);
        chk(player_name[0] == 'A', "from the last symbol RIGHT comes round to the space, then A");
        press(PAD_DOWN);
        chk(name_i == 1, "DOWN moves the cursor to the second slot");
        press(PAD_DOWN); press(PAD_DOWN);
        chk(name_i == 0, "DOWN from the third slot wraps to the first");
        press(PAD_UP);
        chk(name_i == 2, "UP from the first slot wraps to the third");
        { int k = 0, n = (int)strlen(NAME_SET), ok = 1;
          for (k = 0; k < n; k++) if (glyph_index(NAME_SET[k]) < 0 && NAME_SET[k] != ' ') ok = 0;
          chk(ok && n == 43, "the picker offers the space and all 42 glyphs the font draws"); }
        player_name[0] = 'A'; player_name[1] = 'C'; player_name[2] = 'E';
        press(PAD_START);
        chk(state == ST_CARD && stage == 1, "X or START confirms the name and moves on to the next stage card");
        chk(grand == (int)stage_best[0], "the confirmed name keeps the running total for the ranking");
        chk(!strcmp(name_str(), "ACE"), "the ranking's YOU row shows the entered name");
        nb[0] = name_str()[0]; nb[1] = name_str()[1]; nb[2] = name_str()[2]; nb[3] = 0;
        chk(!strcmp(nb, "ACE"), "the recorded high-score name reads back ACE");
        save_default(&sv); sv.stage = 1; sv.character = 0; sv.name[0] = 'A'; sv.name[1] = 'C'; sv.name[2] = 'E';
        save_pack(&sv, blk);
        chk(save_unpack(&out, blk) && out.name[0] == 'A' && out.name[1] == 'C' && out.name[2] == 'E', "the name round-trips in the save block");
        blk[61] ^= 1;
        chk(!save_unpack(&out, blk), "a changed name byte fails the save checksum");
        {   /* an old version 3 block still loads: its name is the default YOU */
            save_data_t o3; uint8_t v3[SAVE_BLOCK_SIZE]; memset(v3, 0, sizeof v3);
            v3[0] = 'D'; v3[1] = 'M'; v3[2] = 'N'; v3[3] = '2'; v3[4] = 3; v3[6] = 3; v3[7] = 2; v3[8] = 1; v3[10] = 8; v3[11] = 8; v3[12] = 8;
            v3[14] = 1; v3[15] = 1; v3[20 + 0] = 4; for (int i = 1; i < 8; i++) v3[20 + i] = (uint8_t)-1;
            v3[28] = 0x39; v3[29] = 0x30;
            uint32_t sum = 0; for (int i = 0; i < 60; i++) sum += v3[i];
            v3[60] = sum & 255; v3[61] = (sum >> 8) & 255; v3[62] = (sum >> 16) & 255; v3[63] = (sum >> 24) & 255;
            chk(save_unpack(&o3, v3) && o3.stage == 3 && o3.best_rank[0] == 4 && o3.stage_best[0] == 12345 &&
                o3.name[0] == 'Y' && o3.name[1] == 'O' && o3.name[2] == 'U', "an old version 3 save still loads: its checksum is at 60 and the name is the default YOU");
        }
        save_default(&sv); sv.name[0] = 'Z'; sv.name[1] = 'E'; sv.name[2] = 'D';
        save_apply(&sv);
        chk(player_name[0] == 'Z' && player_name[1] == 'E' && player_name[2] == 'D' && !strcmp(name_str(), "ZED"), "loading a save brings the high-score name back");
        player_name[0] = 'Y'; player_name[1] = 'O'; player_name[2] = 'U'; character = 0; load_stage(0); reset_level(); load_character_anim(0);
    }

    /* ---- 29. camera rail: room views, stage cadence and the stage-1 room flash ---- */
    {
        int sx = 0, sy = 0;
        load_stage(0); reset_level();
        chk(STAGES[0].nscen > 0, "stage 1 carries its scenery props");
        chk(STAGES[0].parts[0].ncam == 8 && STAGES[3].parts[0].ncam == 24 && STAGES[6].parts[2].ncam >= 2,
            "stage 1 has 8 room anchors and stage 4 has 24, like the original; every part carries a camera rail");
        { int b0 = 0, h0 = 0, p0 = 0, y0 = 0, s0 = 0; rail_cam(0, &b0, &h0, &p0, &y0, &s0);
          chk(b0 >= 640 && b0 <= 700 && h0 >= 620 && h0 <= 680 && p0 >= 31 && p0 <= 34 && y0 >= 30 && y0 <= 34 && s0 >= 150 && s0 <= 180,
              "the camera rail starts on the original lower-left wood view (back ~670, height ~650, pitch ~32, yaw ~32, side ~170)"); }
        {   /* on every stretch of the loop the rail keeps its bounds and frames Dom head to feet fully on screen */
            int L = cp->len, ok = 1, mins = 9999, maxs = -9999, minfx = 9999, maxfx = -9999;
            for (int ss = 0; ss < L; ss += 25) {
                int b0 = 0, h0 = 0, p0 = 0, y0 = 0, sd0 = 0, wx, wz, wa;
                rail_cam(ss, &b0, &h0, &p0, &y0, &sd0);
                track_pos_r(0, ss, 0, &wx, &wz, &wa);
                int cy = (wa + y0 * 4096 / 360) & 4095;
                int cx = wx + ((SIN(cy) * sd0) >> 12), cz = wz - ((COS(cy) * sd0) >> 12);
                int camx0 = cx - ((COS(cy) * b0) >> 12), camz0 = cz - ((SIN(cy) * b0) >> 12);
                set_camera_p(camx0, h0, camz0, cy, p0);
                int dx = wx - camx0, dz = wz - camz0, dy = 0 - h0, dy2 = 180 - h0;
                int side = (CM.m[0][0]*dx + CM.m[0][1]*dy + CM.m[0][2]*dz) >> 12;
                int down = (CM.m[1][0]*dx + CM.m[1][1]*dy + CM.m[1][2]*dz) >> 12;
                int depth = (CM.m[2][0]*dx + CM.m[2][1]*dy + CM.m[2][2]*dz) >> 12;
                int fx = 160 + 300 * side / depth, fy = 120 + 300 * down / depth;
                int down2 = (CM.m[1][0]*dx + CM.m[1][1]*dy2 + CM.m[1][2]*dz) >> 12;
                int depth2 = (CM.m[2][0]*dx + CM.m[2][1]*dy2 + CM.m[2][2]*dz) >> 12;
                int hy = 120 + 300 * down2 / depth2;
                if (b0 < 630 || b0 > 720 || h0 < 480 || h0 > 680 || p0 < 30 || p0 > 34 || y0 < 6 || y0 > 34 || sd0 < -120 || sd0 > 180) ok = 0;
                if (depth < 650 || depth2 < 650 || fx < 12 || fx > 300 || fy < 110 || fy > 228 || hy < 20 || hy > fy - 30) ok = 0;
                if (sd0 < mins) mins = sd0; if (sd0 > maxs) maxs = sd0;
                if (fx < minfx) minfx = fx; if (fx > maxfx) maxfx = fx;
            }
            chk(ok, "on every stretch of the loop the rail keeps its bounds and frames Dom head to feet fully on screen");
            chk(mins <= -80 && maxs >= 150 && minfx <= 115 && maxfx >= 185,
                "the rail sweeps the room views: lower-left wood and chessboard, centre rug and upper-right green board");
        }
        {   /* branch camera continuity: branch-local s maps onto the main rail from fork_s to join_s, so the
             * view at the fork and at the join is identical to the main loop and moves gently along the branch */
            int save_stage = stage, save_part = part; const part_t *save_cp = cp;
            int ss, pp, kk, nbr = 0, cbad = 0, csmooth = 0;
            for (ss = 0; ss < NSTAGE; ss++) {
                const stage_t *sg = &STAGES[ss];
                for (pp = 0; pp < sg->nparts; pp++) {
                    part = pp; cp = &sg->parts[pp];
                    for (kk = 0; kk < cp->nbr; kk++) {
                        const br_t *b = &cp->br[kk]; int s0, have = 0, pb = 0, ph = 0, ppitch = 0, py = 0, psd = 0;
                        int bm, hm, pm, ym, sm, bb, hb, pb2, yb, sb2;
                        nbr++;
                        if (cam_s_r(kk + 1, 0) != b->fork_s || cam_s_r(kk + 1, b->len) != b->join_s) cbad++;
                        rail_cam(b->fork_s, &bm, &hm, &pm, &ym, &sm);
                        rail_cam(cam_s_r(kk + 1, 0), &bb, &hb, &pb2, &yb, &sb2);
                        if (bb != bm || hb != hm || pb2 != pm || yb != ym || sb2 != sm) cbad++;
                        rail_cam(b->join_s, &bm, &hm, &pm, &ym, &sm);
                        rail_cam(cam_s_r(kk + 1, b->len), &bb, &hb, &pb2, &yb, &sb2);
                        if (bb != bm || hb != hm || pb2 != pm || yb != ym || sb2 != sm) cbad++;
                        for (s0 = 0; s0 <= b->len; s0 += 32) {
                            int b0, h0, p0, y0, sd0, db, dh, dp, dy, dsd;
                            rail_cam(cam_s_r(kk + 1, s0), &b0, &h0, &p0, &y0, &sd0);
                            if (have) {
                                db = b0 - pb; if (db < 0) db = -db; dh = h0 - ph; if (dh < 0) dh = -dh;
                                dp = p0 - ppitch; if (dp < 0) dp = -dp; dy = y0 - py; if (dy < 0) dy = -dy;
                                dsd = sd0 - psd; if (dsd < 0) dsd = -dsd;
                                if (db > 40 || dh > 40 || dp > 6 || dy > 10 || dsd > 60) csmooth++;
                            }
                            pb = b0; ph = h0; ppitch = p0; py = y0; psd = sd0; have = 1;
                        }
                    }
                }
            }
            stage = save_stage; part = save_part; cp = save_cp;
            chk(nbr == 6 && cbad == 0 && csmooth == 0,
                "camera rail continuity through every branch fork and join: the branch view matches the main loop at both ends and moves smoothly along the branch (no camera pop)");
        }
        state = ST_RUN; timer = 0; step(0, 2);
        {   /* the player is framed at the start as in the original: lower left, about 50 px tall, feet near y=184 */
            int x, z, a; track_pos(cur_s(PS), plat, &x, &z, &a);
            int dx = x - camx, dy = 0 - camy, dz = z - camz;
            int side = (CM.m[0][0]*dx + CM.m[0][1]*dy + CM.m[0][2]*dz) >> 12;
            int down = (CM.m[1][0]*dx + CM.m[1][1]*dy + CM.m[1][2]*dz) >> 12;
            int depth = (CM.m[2][0]*dx + CM.m[2][1]*dy + CM.m[2][2]*dz) >> 12;
            int fx = 160 + 300 * side / depth, fy = 120 + 300 * down / depth;
            int dy2 = 180 - camy;
            int down2 = (CM.m[1][0]*dx + CM.m[1][1]*dy2 + CM.m[1][2]*dz) >> 12;
            int depth2 = (CM.m[2][0]*dx + CM.m[2][1]*dy2 + CM.m[2][2]*dz) >> 12;
            int hy = 120 + 300 * down2 / depth2;
            chk(depth >= 850 && depth <= 990 && fx >= 95 && fx <= 118 && fy >= 175 && fy <= 195 && fy - hy >= 42 && fy - hy <= 60,
                "the chase view puts Dom in the lower left of the frame, about 50 px tall with his feet near y=184");
        }
        begin(0, 0);
        {   /* crossing stage 1's room boundary: the view turns and moves smoothly, with no flash and no sudden
             * camera snap to a new direction */
            int L = cp->len, prevx = 0, prevz = 0, prevyaw = 0, have = 0, maxcam = 0, maxyaw = 0, snap = 0, f;
            ps16 = ((L / 4 - 200) << 4); chase_yaw = -1;
            step(0, 1);
            for (f = 0; f < 90 && state == ST_RUN; f++) {
                step(0, 1);
                if (have) {
                    int dx = camx - prevx, dz = camz - prevz; if (dx < 0) dx = -dx; if (dz < 0) dz = -dz;
                    int d = dx > dz ? dx : dz; if (d > maxcam) maxcam = d;
                    int da = ((camyaw - prevyaw + 2048) & 4095) - 2048; if (da < 0) da = -da;
                    if (da > maxyaw) maxyaw = da;
                    if (da > 120) snap++;
                }
                prevx = camx; prevyaw = camyaw; prevz = camz; have = 1;
            }
            chk(maxcam <= 40 && maxyaw <= 24 && snap == 0, "crossing stage 1's room boundary moves and turns the camera smoothly (no flash, no sudden view or direction change)");
        }
        chk(world_to_screen(0, 0, 0, &sx, &sy), "the floating score projects a world point to the screen");
        to_title();
    }

    /* ---- 29b. every trick pad's cutscene camera aims at its drawn gadget (including centre-lane pads) ---- */
    {
        int bad = 0, tested = 0, zero_ok = 0, worstdx = 0, worstdy = 0;
        for (int n = 0; n < NSTAGE; n++) {
            for (int pi = 0; pi < STAGES[n].nparts; pi++) {
                load_stage(n); part = pi; start_part();
                for (int g = 0; g < cp->ngad; g++) {
                    int gr = gad[g].route, gsx = gad[g].s + 40, glat = gad_lat(g);
                    int gx, gz, ga; track_pos_r(gr, gsx, glat, &gx, &gz, &ga);
                    int gy = ground_y_r(gr, gsx, glat) + 80;
                    state = ST_CUT; cut_g = g; cut_t = 12; cut_link = -1; cut_from = -1; cut_pay = 0; timer = 0;
                    pad_hold(0); game_frame();
                    /* the host GTE stub returns fixed coordinates, so project with the camera matrix as the
                     * existing chase-view check does (fx = 160 + 300*side/depth, fy = 120 + 300*down/depth) */
                    int dx0 = gx - camx, dy0 = gy - camy, dz0 = gz - camz;
                    int side = (CM.m[0][0]*dx0 + CM.m[0][1]*dy0 + CM.m[0][2]*dz0) >> 12;
                    int down = (CM.m[1][0]*dx0 + CM.m[1][1]*dy0 + CM.m[1][2]*dz0) >> 12;
                    int depth = (CM.m[2][0]*dx0 + CM.m[2][1]*dy0 + CM.m[2][2]*dz0) >> 12;
                    if (state != ST_CUT || depth < 400 || depth > 440) bad++;   /* 340 horizontal at pitch 36 is ~421 view depth */
                    else {
                        int sx = 160 + 300 * side / depth, sy = 120 + 300 * down / depth;
                        int dx = sx - 160, dy = sy - 120;
                        if (dx < 0) dx = -dx; if (dy < 0) dy = -dy;
                        if (dx > 3 || dy > 3) bad++;
                        if (dx > worstdx) worstdx = dx; if (dy > worstdy) worstdy = dy;
                    }
                    if (gad[g].lat == 0) { if (gad_lat(g) == -STAGES[n].gside) zero_ok++; else bad++; }
                    tested++;
                }
            }
        }
        chk(tested > 50 && bad == 0, "every trick pad's cutscene camera puts its reacting gadget centre screen");
        chk(worstdx <= 3 && worstdy <= 3, "the cutscene aim is centred within 3 pixels on every stage pad");
        chk(zero_ok > 0, "centre-lane pads place their gadget on the - side, matching the drawn prop");
        load_stage(0); reset_level(); to_title();
    }

    /* ---- 30. pre-rendered movies: OPENING.STR, ENDINGn.STR -> STAFF.STR (one ending film per character), and the in-engine fallback ---- */
    {
        for (int i = 0; i < NCHAR; i++) unlocked[i] = 1;
        host_movie_reset(1, 0);                        /* films present, play to their end */
        to_title(); intro_done = 0;
        press(PAD_START);
        chk(state == ST_MENU && !strcmp(host_movie_log, "OPENING.STR;"), "START on the title plays OPENING.STR and goes on to the menu");
        chk(bgm_cur == BGM_MENU && bgm_started, "the menu music starts after the film (the film's own XA audio stops)");

        to_title(); intro_done = 0; host_movie_reset(1, 1);      /* skipped */
        press(PAD_START);
        chk(state == ST_MENU && !strcmp(host_movie_log, "OPENING.STR;"), "a skipped opening film also goes on to the menu");

        to_title(); intro_done = 1; to_options(); opt_i = 5; host_movie_reset(1, 0);
        press(PAD_CROSS);
        chk(state == ST_OPTIONS && !strcmp(host_movie_log, "OPENING.STR;"), "OPTION OPENING replays the film and returns to OPTION");

        host_movie_reset(1, 0); character = 3;
        load_stage(NSTAGE - 2); reset_level(); state = ST_ENDING; timer = 0; total = 5000; score = 1234; step(0, 1);
        chk(state == ST_TITLE && total == 0 && !strcmp(host_movie_log, "ENDING3.STR;STAFF.STR;"),
            "the ending plays the played character's own film (ENDING3.STR for Pierre) and STAFF.STR, then returns to the title");

        host_movie_reset(1, 1);                        /* skipped ending film: straight to the staff roll */
        state = ST_ENDING; timer = 0; step(0, 1);
        chk(state == ST_TITLE && !strcmp(host_movie_log, "ENDING3.STR;STAFF.STR;"), "skipping the ending film goes straight to the staff roll film");

        for (int w = 0; w < NCHAR; w++) {
            char want[64]; host_movie_reset(1, 0); character = w; state = ST_ENDING; timer = 0; step(0, 1);
            sprintf(want, "ENDING%d.STR;STAFF.STR;", w);
            chk(state == ST_TITLE && !strcmp(host_movie_log, want), "each of the six characters gets his or her own ending film (ENDING0..ENDING5)");
        }

        host_movie_reset(0, 0); character = 0; state = ST_ENDING; timer = 0; step(0, 5);
        chk(state == ST_ENDING && timer >= 5 && host_movie_log[0] == 0, "without the films on the disc the in-engine ending plays (fallback)");
        host_movie_reset(0, 0); to_title(); intro_done = 0;
        press(PAD_START);
        chk(state == ST_INTRO && host_movie_log[0] == 0, "without OPENING.STR on the disc the in-engine opening plays (fallback)");
        host_movie_reset(0, 0);
        to_title();
    }

    /* ---- 31. the number pips follow the animated back face: zero delta in the stand pose, the clip's own
     * delta in the run (the host stand-in clips move 2 units per frame in x; the shipped clips swing Bruce's
     * back about 40 units sideways and 40 deep, which the emulator shots in shots/bruce_emu/ show) ---- */
    {
        int dx, dy, dz;
        load_stage(0); reset_level(); character = 0; load_character_anim(0);
        draw_character(0, 0, 0);                      /* stand clip frame 0: the grid the select screens were measured in */
        chk(backp_n > 0, "the character mesh has a back face for the pips (its lowest-z vertices)");
        back_delta(PIPX[1], PIPYT[0], &dx, &dy, &dz);
        chk(dx == 0 && dy == 0 && dz == 0, "in the stand pose the pips carry no offset from the measured grid");
        draw_character(1, 0, 0);                      /* run clip frame 0 */
        back_delta(PIPX[1], PIPYT[0], &dx, &dy, &dz);
        chk(dx == 0, "run clip frame 0 of the host stand-in has no offset yet");
        draw_character(1, 1, 0);                      /* run clip frame 1 */
        back_delta(PIPX[1], PIPYT[0], &dx, &dy, &dz);
        chk(dx == 2, "in the run pose the pips take the back face's own movement (host stand-in clip: 2 units on frame 1)");
        character = 2; load_character_anim(2);       /* Bruce's mesh (98 vertices) */
        draw_character(0, 0, 0);
        back_delta(PIPX[1], PIPYT[0], &dx, &dy, &dz);
        chk(dx == 0 && dy == 0 && dz == 0, "Bruce's stand pose also carries no offset");
        draw_character(1, 1, 0);
        back_delta(PIPX[1], PIPYT[0], &dx, &dy, &dz);
        chk(dx == 2, "Bruce's run frame carries his pips with the back too");
        character = 0; load_stage(0); reset_level(); load_character_anim(0);
        to_title();
    }

    /* ---- 32. nothing blocks Dom completely; alternate routes rejoin before the start line, and following
     * the same branch path every lap still brings him round to bump the first domino on the next lap ---- */
    {
        int f;
        /* steering hard into the lane edge while laying never stops him: the rail always carries him on */
        warp_stage(0); supply = 4000;
        { int ps0 = PS, stayed = 1;
          for (f = 0; f < 900 && state == ST_RUN; f++) { int p0 = PS; step(PAD_RIGHT | PAD_CROSS, 1); if (PS <= p0) stayed = 0; }
          chk(state == ST_RUN && stayed && PS > ps0 + 6000, "holding into the lane edge and laying never stops or blocks Dom: every frame moves him on");
        }
        /* running straight into the intruder reels and shoves him, but never holds him in place */
        warp_stage(0); supply = 4000; step(0, 5);
        { int stayed = 1, bumped = 0, start = (((obs_pos14 + 7) / 14) - 200) << 4;
          ps16 = start; plat = OBS[0].lat;
          for (f = 0; f < 160 && state == ST_RUN; f++) { int p0 = PS; step(0, 1); if (PS <= p0) stayed = 0; if (reel_t > 0) bumped = 1; }
          chk(state == ST_RUN && stayed && bumped && ps16 > start + 1500, "the intruder only reels and shoves Dom: he keeps running forward every frame");
        }
        /* every branch forks before its join without crossing the start line, so the main loop keeps its start */
        for (int s = 0; s < NSTAGE; s++) {
            const part_t *p = &STAGES[s].parts[0];
            for (int k = 0; k < p->nbr; k++) {
                const br_t *b = &p->br[k];
                char nm[224];
                sprintf(nm, "stage %d branch %d forks at s=%d and rejoins at s=%d after the start line, so its main arc keeps the start", s + 1, k + 1, b->fork_s, b->join_s);
                chk(b->fork_s > 0 && b->fork_s < b->join_s, nm);
            }
        }
        /* follow the same branch path every lap: the branch is taken once, Dom comes round to the first domino
         * on the main loop and bumps it before the fork comes round again */
        for (int s = 0; s < NSTAGE; s++) {
            const part_t *p = &STAGES[s].parts[0];
            for (int k = 0; k < p->nbr; k++) {
                const br_t *b = &p->br[k];
                int entries = 0, was_branch = 0, bump_ok, ds_bump = 9999;
                char nm[224];
                warp_stage(s); supply = 4000;
                if (cp->rule == RULE_TIDE && cp->rlen > 0) {      /* line the fork up with a dry stretch of the tide cycle */
                    int ft = b->fork_s * 16 / 120, n = (frame_no + ft) / cp->rlen + 1;
                    frame_no = n * cp->rlen + 300 - ft;
                }
                for (f = 0; f < 12000 && state == ST_RUN && !chain_on; f++) {
                    int ps = cur_s(PS), tgt = 0;
                    if (route == 0) {
                        int ds = b->fork_s - ps; if (ds < 0) ds += cp->len;
                        int dd = ndom > 0 ? sdiff_r(0, dom[0].s, ps) : 0;
                        if (ds < 700 && ndom > 0 && (dd < -BUMP_ALONG || dd > 700)) tgt = b->side * 100;
                    }
                    unsigned short pad = PAD_CROSS;
                    { int wr = plat < tgt - 6, wl = plat > tgt + 6;
                      if (cp->rule == RULE_MIRROR && (((frame_no + 1) / 300) & 1)) { int t = wr; wr = wl; wl = t; }
                      if (wr) pad |= PAD_RIGHT; else if (wl) pad |= PAD_LEFT; }
                    if (cp->rule == RULE_PLAYROOM && cp->rlen > 0 && (frame_no + 1) % cp->rlen == 0) frame_no++;   /* keep the play-room toy dart volley out of this branch-geometry check */
                    step(pad, 1);
                    if (route == k + 1) { if (!was_branch) entries++; was_branch = 1; }
                    else was_branch = 0;
                }
                if (chain_on && route == dom[0].route) {
                    /* the bump fires in the first domino's board cell: measure the world distance along its heading */
                    int ss = cur_s(PS), wx, wz, wa; track_pos(ss, plat, &wx, &wz, &wa);
                    int bx = wx - dom[0].x, bz = wz - dom[0].z;
                    int ds = (bx * COS(wa) + bz * SIN(wa)) >> 12; if (ds < 0) ds = -ds;
                    int dc = (bx * SIN(wa) - bz * COS(wa)) >> 12; if (dc < 0) dc = -dc;
                    ds_bump = dc <= BUMP_LAT ? ds : 9999;
                }
                bump_ok = chain_on && state == ST_CHAIN && entries == 1 && dom[0].route == 0 && ds_bump <= BUMP_ALONG;
                sprintf(nm, "stage %d branch %d: following the branch path each lap takes it once and bumps the first domino on the main loop before the next fork (%d entries, bump at s=%d vs first at s=%d lat=%d plat=%d)", s + 1, k + 1, entries, chain_on ? cur_s(PS) : -1, dom[0].s, ndom ? dom[0].lat : 0, plat);
                chk(bump_ok, nm);
            }
        }
        load_stage(0); reset_level(); state = ST_TITLE; timer = 0;
    }

    /* ---- 33. the sequel's stage rules (A3): one rule per stage, each with its own effect on the run ---- */
    {
        character = 0; speed_sel = 0; attract = 0;
        chk(STAGES[0].parts[0].rule == RULE_FREEZER && STAGES[1].parts[0].rule == RULE_LIFT && STAGES[2].parts[0].rule == RULE_SPILL
            && STAGES[3].parts[0].rule == RULE_MIRROR && STAGES[4].parts[0].rule == RULE_TIDE && STAGES[5].parts[0].rule == RULE_TIMETABLE
            && STAGES[6].parts[0].rule == RULE_CONVEYOR && STAGES[6].parts[1].rule == RULE_CONVEYOR && STAGES[6].parts[2].rule == RULE_CONVEYOR
            && STAGES[7].parts[0].rule == RULE_PLAYROOM,
            "every stage carries its own rule: cold lane, lift shelf, kitchen spill, mirror arcade, tide, express intruder, conveyor belt, play-room volley");
        /* RULE_FREEZER (Quick Mart): inside the cold zone Dom runs at 60% speed and his day drains twice as fast */
        warp_stage(0);
        { int rs = cp->rs, m0, mv, dr;
          int outside = rs - 500; if (outside < 100) outside += cp->len;
          ps16 = outside << 4; plat = 0; drag_t = 0; step(0, 1); m0 = ps16; step(0, 10); mv = (ps16 - m0) / 10;
          chk(last_rule_msg == 0 && mv == 120, "outside the cold zone Dom runs at the normal 120 sixteenths a frame");
          ps16 = (rs + 400) << 4; plat = 0; step(0, 1); m0 = ps16; step(0, 10); mv = (ps16 - m0) / 10;
          stam = 5000; stam_acc = 0; { int s1 = stam; step(0, 20); dr = s1 - stam; }
          chk(last_rule_msg == 1 && mv == 72, "RULE_FREEZER: in the Quick Mart cold lane Dom runs at 60% speed");
          chk(dr >= 38 && dr <= 42, "RULE_FREEZER: the cold drains his day twice as fast (about 2 a frame)"); }
        /* RULE_LIFT (Toy Store): the lift shelf carries Dom up and he climbs it at 115% speed */
        warp_stage(1);
        { int rs = cp->rs, rl = cp->rlen, s = rs + 480, m0, mv;
          while (s < rs + rl - 560) { int ok = 1;
              for (int i = 0; i < cp->ntile; i++) { int d = sdiff_r(0, tiles[i].s, s); if (tiles[i].route == 0 && d > -300 && d < 300 && tiles[i].lat == 0) ok = 0; }
              if (ok) break; s += 40; }
          ps16 = s << 4; plat = 0; drag_t = 0; step(0, 1); m0 = ps16; step(0, 10); mv = (ps16 - m0) / 10;
          step(0, 6);
          chk(last_rule_msg == 2 && mv == 138, "RULE_LIFT: on the lift shelf Dom climbs at 115% speed");
          chk(py >= 150, "RULE_LIFT: the shelf carries him up (his height follows the lift, up to 200 units)"); }
        /* RULE_SPILL (Diner Kitchen): a kitchen spill is slippery - sideways speed builds up and coasts when let go */
        warp_stage(2);
        { ps16 = 12000 << 4; plat = 0; drag_t = 0; step(PAD_RIGHT, 10);
          { int p1 = plat; step(0, 5);
            chk(last_rule_msg == 3 && p1 > 0 && plat > p1 + 20, "RULE_SPILL: Dom keeps sliding after the stick is released (slippery lane)"); } }
        /* RULE_MIRROR (Video Arcade): the screen flips every 300 frames and LEFT and RIGHT swap with it */
        warp_stage(3);
        { ps16 = 1800 << 4; plat = 0; drag_t = 0; frame_no = 299; step(PAD_LEFT, 4);
          chk(last_rule_msg == 5 && plat > 0, "RULE_MIRROR: while the arcade screen is flipped LEFT steers right");
          frame_no = 599; plat = 0; step(PAD_LEFT, 4);
          chk(last_rule_msg == 0 && plat < 0, "RULE_MIRROR: when the screen flips back LEFT steers left again"); }
        /* RULE_TIDE (Beach Boardwalk): in the 120-frame high tide the water pushes Dom back to the centre lane */
        warp_stage(4);
        { ps16 = 1800 << 4; plat = 200; drag_t = 0; frame_no = (frame_no / cp->rlen + 1) * cp->rlen - 1;
          step(0, 11);
          chk(last_rule_msg == 6 && plat <= 100 && plat >= 80, "RULE_TIDE: the high tide pushes Dom 10 units a frame back toward the centre lane");
          frame_no = (frame_no / cp->rlen + 1) * cp->rlen + 200 - 1; step(0, 1);
          chk(last_rule_msg == 0, "RULE_TIDE: outside the 120-frame tide window the boardwalk is normal"); }
        /* RULE_TIMETABLE (Train Station): the intruder's train is due in the first third of each 720-frame timetable */
        warp_stage(5);
        { int d_exp, d_norm; ps16 = 1800 << 4; plat = 0; drag_t = 0;
          frame_no = (frame_no / cp->rlen + 1) * cp->rlen - 1;
          obs_active = 1; obs_walk = 1; obs_step = 0; obs_hold = 0; obs_newcell = 0; obs_dir = -1; obs_pos14 = OBS[5].hi * 14;
          step(0, 4); d_exp = OBS[5].hi * 14 - obs_pos14;
          obs_step = 0; obs_walk = 1; obs_hold = 0; obs_pos14 = OBS[5].hi * 14;
          frame_no = (frame_no / cp->rlen + 1) * cp->rlen + 300 - 1;
          step(0, 4); d_norm = OBS[5].hi * 14 - obs_pos14;
          chk(d_norm > 0 && d_exp >= d_norm * 2, "RULE_TIMETABLE: when the express is due the intruder covers the stretch twice as fast");
          frame_no = (frame_no / cp->rlen + 1) * cp->rlen - 1; obs_step = 0; obs_walk = 1; obs_hold = 0; obs_pos14 = OBS[5].hi * 14;
          step(0, 1); chk(last_rule_msg == 7, "RULE_TIMETABLE: the express window is live at the top of the timetable"); }
        /* RULE_CONVEYOR (Domino Factory): the belt carries Dom at 125% speed and lands a new domino one cell on */
        warp_stage(6);
        { int m0, mv;
          ps16 = (cp->rs + 400) << 4; plat = 0; drag_t = 0; step(0, 1); m0 = ps16; step(0, 8); mv = (ps16 - m0) / 8;
          chk(last_rule_msg == 4 && mv == 150, "RULE_CONVEYOR: on the belt Dom runs at 125% speed");
          warp_stage(6); ps16 = (cp->rs + 400) << 4; plat = 0; drag_t = 0; step(PAD_CROSS, 1);
          chk(ndom == 1 && last_rule_msg == 4 && dom[0].s == wrap_r(0, cell_s(cur_s(PS)) + CELL),
              "RULE_CONVEYOR: a domino laid on the moving belt lands one cell further on"); }
        /* RULE_PLAYROOM (BATTLEFIELD): a toy dart volley sweeps one lane every 520 frames and only rebounds Dom */
        warp_stage(7);
        { ps16 = 3400 << 4; plat = 0; drag_t = 0; frame_no = (frame_no / cp->rlen + 1) * cp->rlen - 1;
          step(0, 1);
          chk(last_rule_msg == 8 && reel_t > 0 && state == ST_RUN, "RULE_PLAYROOM: a toy dart volley rebounds Dom (he reels, he does not die)");
          chk(supply == STAGES[7].supply0 && tricks == 0 && ndom == 0, "RULE_PLAYROOM: the volley costs no dominoes, tricks or life");
          reel_t = 0; }
        character = 0; load_stage(0); reset_level();
    }

    /* ---- 34. TIME ATTACK (A7): earned by the first clear, clocks the run, saves its best time per stage ---- */
    {
        have_save = 0; offer_ta = 0; campaign_done = 0; name_new = 0;
        for (int i = 0; i < NSTAGE; i++) stage_best[i] = 0;
        ta_best[0] = 0;
        to_menu();
        chk(menu_count() == 3 && menu_kind(2) == 3 && !ta_open(), "before any clear the menu has no TIME ATTACK row");
        stage_best[0] = 5000;
        to_menu();
        chk(ta_open() && menu_count() == 4 && menu_kind(2) == 4 && menu_kind(3) == 3, "after a clear the menu offers TIME ATTACK (row kind 4)");
        for (int i = 0; i < 5 && menu_kind(menu_i) != 4; i++) press(PAD_DOWN);
        press(PAD_START);
        chk(state == ST_SELECT && time_attack == 1, "TIME ATTACK opens SELECT CHARACTER like a normal run");
        press(PAD_START); press(PAD_START); press(PAD_START); press(PAD_START);
        chk(state == ST_RUN && time_attack == 1, "TIME ATTACK plays SELECT CHARACTER / NUMBER / SPEED and the stage card, then starts the run");
        { int t0 = ta_t; step(0, 30); chk(ta_t - t0 == 30, "the TIME ATTACK clock counts the run's frames"); }
        { int f = bot_play(30000);
          chk(state == ST_RESULT && time_attack == 1 && f > 0, "the bot clears the TIME ATTACK run"); }
        chk(ta_best[0] == (uint32_t)ta_t && ta_best[0] > 0 && ta_new == 1 && !name_new, "clearing TIME ATTACK records the best time and skips NAME ENTRY");
        step(0, 70); press(PAD_START);
        chk(state == ST_TITLE && time_attack == 0, "START on the TIME ATTACK result returns to the title and leaves the clock mode");
        { save_data_t sv, o; uint8_t blk[SAVE_BLOCK_SIZE]; save_fill(&sv); save_pack(&sv, blk);
          chk(sv.ta_best[0] == (uint32_t)ta_best[0] && save_unpack(&o, blk) && o.ta_best[0] == (uint32_t)ta_best[0],
              "the TIME ATTACK best time is saved in the block and round-trips"); }
        offer_ta = 0; campaign_done = 0; time_attack = 0;
        for (int i = 0; i < NSTAGE; i++) { stage_best[i] = 0; ta_best[i] = 0; }
        to_title();
    }

    /* ---- 35. the sequel's identity data (C1, C2, C3, B1, A2, A4): story lines, per-trick values, refunds and
     * motions, the play-room BATTLEFIELD, AIDOM's tagline and the font atlas ---- */
    {
        int story_ok = 1, uniq_story = 1, ntr = 0, nfx = 0, fx_seen[12] = {0}, vals_ok = 1;
        int vmin = 999, vmax = 0, rmin = 999, rmax = 0;
        for (int s = 0; s < NSTAGE; s++) {
            if (!STAGES[s].story || !STAGES[s].story[0]) story_ok = 0;
            for (int s2 = 0; s2 < s; s2++) if (STAGES[s].story && STAGES[s2].story && !strcmp(STAGES[s].story, STAGES[s2].story)) uniq_story = 0;
            for (int pp2 = 0; pp2 < STAGES[s].nparts; pp2++) {
                const part_t *pt = &STAGES[s].parts[pp2];
                for (int k = 0; k < pt->ngad; k++) {
                    const gad_t *gg = &pt->gad[k]; ntr++;
                    if (gg->fx >= 0 && gg->fx < 12) fx_seen[gg->fx] = 1;
                    if (gg->val < vmin) vmin = gg->val; if (gg->val > vmax) vmax = gg->val;
                    if (gg->val != 100 && gg->val != 120 && gg->val != 150 && gg->val != 200 && gg->val != 250) vals_ok = 0;
                    if (gg->refund < rmin) rmin = gg->refund; if (gg->refund > rmax) rmax = gg->refund;
                }
            }
        }
        for (int k = 0; k < 12; k++) nfx += fx_seen[k];
        chk(story_ok && uniq_story, "every stage card carries its own story line (C1)");
        chk(strstr(STAGES[7].story, "BONEYARD") != 0 && strstr(STAGES[6].story, "MOTHER DOMINO") != 0 && strstr(STAGES[5].story, "MIDNIGHT") != 0,
            "the story thread runs from the factory's Mother Domino to the play room and the way back from the BONEYARD (C1)");
        chk(strcmp(STAGES[7].gad[0].name, "CUSHION FORT") == 0 && strcmp(STAGES[7].gad[7].name, "PENCIL CUP") == 0 && STAGES[7].gad[7].required == 0,
            "BATTLEFIELD's tricks are named for the play room (CUSHION FORT .. PENCIL CUP) (C3)");
        chk(!strcmp(RIVAL_NAME[7][0], "TEDDY") && !strcmp(RIVAL_NAME[7][9], "BALL"), "the BATTLEFIELD rivals are play-room names too (C3)");
        chk(ntr > 60 && vals_ok && vmin == 100 && vmax == 250, "every trick carries its own value from 100 / 120 / 150 / 200 / 250 (A2)");
        chk(rmin == 16 && rmax == 46 && rmin < rmax, "trick refunds are per switch (16..46 dominoes), not a flat number (A1)");
        chk(nfx >= 10 && fx_seen[FX_HOP] && fx_seen[FX_TOPPLE] && fx_seen[FX_SPIN] && fx_seen[FX_SLIDE] && fx_seen[FX_BURST] && fx_seen[FX_RISE]
            && fx_seen[FX_SWING] && fx_seen[FX_SHAKE] && fx_seen[FX_FLIP] && fx_seen[FX_PRESS] && fx_seen[FX_ROLL],
            "the trick cutscenes use the expanded motion set beyond hop, topple and spin (A4)");
        chk(STAGES[0].gad[0].fx == FX_TOPPLE && STAGES[2].gad[2].fx == FX_FLIP && STAGES[2].gad[7].fx == FX_ROLL && STAGES[2].gad[8].fx == FX_PRESS,
            "each trick names its own motion: PANCAKE FLIP flips, MOP BUCKET rolls, EGG CRACK presses");
        chk(strstr(CTAG[5], "NEVER TIRES") != 0 && strstr(CTAG[5], "HALF REFUNDS") != 0, "AIDOM's tagline states his own rules, not an AI joke (C2/A6)");
        chk(font_col(250, 248, 240) == 0 && font_col(255, 222, 80) == 1 && font_col(246, 86, 76) == 2 && font_col(120, 230, 130) == 3,
            "the font atlas palette maps text colours to the right CLUTs (B1)");
        chk(FONT_CLUT(0) == ((482 << 6) | 49) && FONT_CLUT(7) == ((482 << 6) | 56) && FONT_TPAGE == 15,
            "the eight font CLUTs sit at VRAM (784, 482)..(912, 482) and the atlas page is tpage 15 (VRAM 960, 0, free of the framebuffers and stage pages) (B1)");
    }

    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
