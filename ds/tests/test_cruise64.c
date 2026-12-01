/* Host test for the Cruise 64 simulation: parse the compiled-in default game, build every stage, run complete races with a bot in the
 * player's seat and check that races finish, nothing goes NaN, jumps/checkpoints/crashes happen, and the data parser rejects junk.
 * cc -std=gnu99 -O1 -Wall -Wextra -Werror -I ../engine/cruise64/source test_cruise64.c -lm && ./a.out */
#include <stdio.h>
#include <stdlib.h>
#include "race.h"
#include "crz_default.h"
static CrGame G; static Track T; static Race R;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)
int main(void) {
    CHECK(crz_parse(&G, CRZ_DEF_CR64, sizeof CRZ_DEF_CR64, CRZ_DEF_CRST, sizeof CRZ_DEF_CRST), "default data parses");
    CHECK(G.ncars == 10 && G.nstages == 8, "10 cars, 8 stages (%d, %d)", G.ncars, G.nstages);
    CHECK(strcmp(G.stages[7].name, "Sahara Finale") == 0, "stage names");
    CHECK(strlen(G.intro[0]) > 40 && strlen(G.outro[7]) > 40, "story text present");
    u8 bad[64]; memcpy(bad, CRZ_DEF_CR64, 64); bad[0] = 'X'; CHECK(!crz_parse(&G, bad, 64, 0, 0), "junk rejected");
    CHECK(!crz_parse(&G, CRZ_DEF_CR64, 40, 0, 0), "truncated data rejected");
    CHECK(crz_parse(&G, CRZ_DEF_CR64, sizeof CRZ_DEF_CR64, CRZ_DEF_CRST, sizeof CRZ_DEF_CRST), "reparse");
    int totalJumps = 0, totalChecks = 0, totalCrashes = 0;
    for (int s = 0; s < G.nstages; s++) {
        race_init(&R, &G, &T, s, 2, 0, 1, 1234 + s);
        CHECK(T.n > 300 && T.n < CR_MAXS, "stage %d samples %d", s, T.n);
        CHECK(T.ncheck >= 3, "stage %d has checkpoints", s);
        int hp = race_human(&R), jumps = 0, wasair = 0, crashes = 0, checks = 0; float t = 0;
        while (R.state != RS_DONE && R.state != RS_TIMEUP && t < 400) {
            Drive d; ai_drive(&R, hp, &d, 1 / 60.0f); d.nitro = 0; Race *r = &R;
            race_step(r, &d, 1 / 60.0f); t += 1 / 60.0f;
            if (R.r[hp].air && !wasair) jumps++; wasair = R.r[hp].air; if (R.events & EV_CRASH) crashes++; if (R.events & EV_CHECK) checks++;
            for (int i = 0; i < CR_RACERS; i++) { Racer *q = &R.r[i]; CHECK(isfinite(q->s) && isfinite(q->d) && isfinite(q->v) && isfinite(q->y), "stage %d racer %d finite", s, i); CHECK(fabsf(q->d) < 60 && q->v < 200, "racer %d sane d=%.1f v=%.1f", i, q->d, q->v); }
        }
        printf("stage %d %-22s len %5.0fm  race %5.1fs  place %d  jumps %d  checkpoints %d  crashes %d  state %d\n", s, G.stages[s].name, T.length, R.elapsed, R.place, jumps, checks, crashes, R.state);
        CHECK(R.state == RS_DONE, "stage %d bot finished the race before time ran out (state %d, time left %.1f)", s, R.state, R.time_left);
        CHECK(R.elapsed > T.length / 130.0f && R.elapsed < T.length / 18.0f, "stage %d plausible time %.1f", s, R.elapsed);
        totalJumps += jumps; totalChecks += checks; totalCrashes += crashes;
    }
    CHECK(totalJumps >= 8, "ramps launch cars (%d)", totalJumps);
    CHECK(totalChecks >= 20, "checkpoints award time (%d)", totalChecks);
    /* a human who never presses anything must run out the clock, not finish */
    race_init(&R, &G, &T, 0, 0, 0, 1, 7); float t = 0; Drive none; memset(&none, 0, sizeof none);
    while (R.state != RS_TIMEUP && t < 300) { race_step(&R, &none, 1 / 60.0f); t += 1 / 60.0f; }
    CHECK(R.state == RS_TIMEUP, "idle player times out");
    /* flips: launch a car off the first ramp with the stick held back and check scoring or a crash is decided */
    race_init(&R, &G, &T, 0, 2, 0, 1, 9); int hp = race_human(&R); int flipscore = 0, rampcrash = 0; t = 0;
    while (R.state != RS_DONE && t < 120) {
        Drive d; ai_drive(&R, hp, &d, 1 / 60.0f); if (R.r[hp].air) d.flip_p = 1.0f; race_step(&R, &d, 1 / 60.0f); t += 1 / 60.0f;
        if (R.events & EV_PERFECT) flipscore++; if (R.events & EV_CRASH) rampcrash++;
    }
    printf("flip test: scored %d, crashed %d, trick points %.0f\n", flipscore, rampcrash, R.score);
    CHECK(flipscore + rampcrash >= 1, "a held flip either scores or wrecks");
    printf("cruise64 sim ok: %d jumps, %d checkpoints, %d crashes over 8 stages\n", totalJumps, totalChecks, totalCrashes);
    return 0;
}
