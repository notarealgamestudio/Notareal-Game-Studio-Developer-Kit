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

    /* ---- solid roadside: cliffs, water edges, trees; wreck + recovery ---- */
    {   int cliffs = 0, wrecks = 0, recovered = 0, edges = 0, objs = 0;
        for (int st = 0; st < G.nstages; st++) {
            race_init(&R, &G, &T, st, 2, 0, 1, 99 + st); R.state = RS_RACE; int hp = race_human(&R);
            for (int i = CR_LEADIN + 4; i < T.n - 40; i += 7) {
                const TrSample *q = &T.p[i]; if (q->flags & (F_TUNNEL | F_BRIDGE | F_GAP | F_WALLS | F_RAMP)) continue;
                for (int sd = -1; sd <= 1; sd += 2) {
                    int sc = sd < 0 ? (q->scen & 15) : (q->scen >> 4); if (sc != 4 && sc != 5) continue;
                    int ok = 1; for (int k = 0; k < 14; k++) { const TrSample *z = &T.p[i + k]; if ((z->flags & (F_TUNNEL | F_BRIDGE | F_GAP | F_WALLS | F_RAMP)) || (sd < 0 ? (z->scen & 15) : (z->scen >> 4)) != sc) ok = 0; } if (!ok) continue;
                    race_init(&R, &G, &T, st, 2, 0, 1, 99 + st); R.state = RS_RACE; Racer *r = &R.r[hp]; r->s = i * CR_DS; r->d = 0; r->v = 38; r->inv_t = 0; r->th = 0; r->yaw = 0;
                    Drive d; memset(&d, 0, sizeof d); d.accel = 1; float half = T.p[i].w * 0.5f, maxd = 0; int wrecked = 0, fell = 0; float t = 0;
                    for (; t < 12.0f; t += 1 / 60.0f) {
                        d.steer = (t < 1.6f) ? sd * 0.75f : 0.0f; race_step(&R, &d, 1 / 60.0f); if (R.events & EV_WRECK) wrecked = 1; if (R.events & EV_CRASH && !(R.events & EV_WRECK)) fell = 1;
                        if (sd * r->d > maxd) maxd = sd * r->d;
                    }
                    if (sc == 4) { cliffs++; CHECK(maxd <= half + 1.2f || wrecked, "stage %d cliff at sample %d: car passed the rock face (d %.1f, half %.1f)", st, i, maxd, half); CHECK(maxd < half + 3.0f, "stage %d cliff at %d: inside the mountain (d %.1f)", st, i, maxd); }
                    else { edges++; CHECK(fell || maxd < half + 2.9f, "stage %d water edge %d: drove over the edge without falling (d %.1f)", st, i, maxd); }
                    if (wrecked) { wrecks++; if (r->v > 3.0f && !r->crashed) recovered++; CHECK(isfinite(r->s) && isfinite(r->yaw), "finite after wreck"); }
                    goto next_stage;
                }
            }
            next_stage:;
        }
        CHECK(cliffs >= 2, "test found cliff stretches (%d)", cliffs); CHECK(wrecks >= 1, "steering into a rock face at speed wrecks the car (%d)", wrecks); CHECK(recovered >= 1, "a wrecked car can recover and drive on (%d of %d)", recovered, wrecks);
        /* a tree or lamp dead ahead stops the player and wrecks at speed */
        for (int st = 0; st < G.nstages && !objs; st++) {
            race_init(&R, &G, &T, st, 2, 0, 1, 5 + st); unsigned seed = R.st->seed * 7u + 3u;
            for (int i = CR_LEADIN + 4; i < T.n - 30 && !objs; i++) { if (T.p[i].flags & (F_TUNNEL | F_BRIDGE | F_GAP)) continue;
                for (int sd = -1; sd <= 1 && !objs; sd += 2) { ScObj ob[6]; int n = scen_objs(&T.p[i], i, sd, R.st->theme, seed, ob);
                    for (int k = 0; k < n; k++) { float rad = sp_radius(ob[k].sp, ob[k].scale); if (rad < 0.3f || fabsf(ob[k].d) > T.p[i].w * 0.5f + 8.0f) continue; { int bad = 0; for (int q = -4; q <= 3; q++) { const TrSample *z = &T.p[i + q]; int scs = sd < 0 ? (z->scen & 15) : (z->scen >> 4); if (scs == 4 || scs == 5 || (z->flags & (F_WALLS | F_TUNNEL | F_BRIDGE | F_GAP | F_RAMP))) bad = 1; } if (bad) continue; }
                        race_init(&R, &G, &T, st, 2, 0, 1, 5 + st); R.state = RS_RACE; Racer *r = &R.r[race_human(&R)]; r->s = ob[k].s - 12.0f; r->d = ob[k].d; r->v = 33; r->th = 0; r->yaw = 0; r->inv_t = 0;
                        Drive d; memset(&d, 0, sizeof d); d.accel = 1; int wr = 0; float zmax = -1e9f;
                        for (int f = 0; f < 240; f++) { race_step(&R, &d, 1 / 60.0f); if (R.events & EV_WRECK) wr = 1; if (r->s > zmax) zmax = r->s; }
                        CHECK(wr, "stage %d object %d at d %.1f: hitting it at 33 m/s wrecks", st, ob[k].sp, ob[k].d); CHECK(zmax < ob[k].s + rad + 0.5f, "stage %d object %d: drove through it (s %.1f vs %.1f)", st, ob[k].sp, zmax, ob[k].s);
                        for (int f = 0; f < 600; f++) race_step(&R, &d, 1 / 60.0f);
                        printf("solid object %d (r %.1f): wreck ok, car moving again at %.1f m/s\n", ob[k].sp, rad, r->v); CHECK(r->v > 5.0f, "recovers and drives on after hitting a solid object"); objs = 1; break; } } } }
        CHECK(objs, "found a solid roadside object to test");
        printf("solid roadside: %d cliff runs, %d water-edge runs, wrecks %d, recovered %d\n", cliffs, edges, wrecks, recovered);
    }
    /* ---- editor rules: solid off, wreck sensitivity 0, stall length, defaults ---- */
    {   int done = 0; CHECK(G.stages[0].solid == 1 && G.stages[0].wreckPct == 100 && G.stages[0].stallPct == 100 && G.stages[0].musVol == 100, "rules default to standard");
        for (int st = 0; st < G.nstages && !done; st++) {
            race_init(&R, &G, &T, st, 2, 0, 1, 99 + st);
            for (int i = CR_LEADIN + 4; i < T.n - 40 && !done; i += 7) {
                const TrSample *q = &T.p[i]; if (q->flags & (F_TUNNEL | F_BRIDGE | F_GAP | F_WALLS | F_RAMP)) continue;
                for (int sd = -1; sd <= 1 && !done; sd += 2) {
                    int sc = sd < 0 ? (q->scen & 15) : (q->scen >> 4); if (sc != 4) continue;
                    int ok = 1; for (int k = 0; k < 14; k++) { const TrSample *z = &T.p[i + k]; if ((z->flags & (F_TUNNEL | F_BRIDGE | F_GAP | F_WALLS | F_RAMP)) || (sd < 0 ? (z->scen & 15) : (z->scen >> 4)) != sc) ok = 0; } if (!ok) continue;
                    float half = T.p[i].w * 0.5f; CrStage *cs = &G.stages[st];
                    for (int variant = 0; variant < 4; variant++) {
                        cs->solid = variant == 1 ? 0 : 1; cs->wreckPct = variant == 2 ? 0 : 100; cs->stallPct = variant == 3 ? 200 : 100;
                        race_init(&R, &G, &T, st, 2, 0, 1, 99 + st); R.state = RS_RACE; int hp = race_human(&R); Racer *r = &R.r[hp]; r->s = i * CR_DS; r->d = 0; r->v = 38; r->inv_t = 0; r->th = 0; r->yaw = 0;
                        Drive d; memset(&d, 0, sizeof d); d.accel = 1; float maxd = 0, stallmax = 0; int wrecked = 0;
                        for (float t = 0; t < 10.0f; t += 1 / 60.0f) { d.steer = (t < 1.6f) ? sd * 0.75f : 0.0f; race_step(&R, &d, 1 / 60.0f); if (R.events & EV_WRECK) wrecked = 1; if (sd * r->d > maxd) maxd = sd * r->d; if (r->stall > stallmax) stallmax = r->stall; }
                        if (variant == 0) { CHECK(wrecked, "standard rules: the cliff wrecks the car"); CHECK(stallmax > 0.9f && stallmax < 3.0f, "standard stall %.2f s", stallmax); }
                        if (variant == 1) CHECK(!wrecked && maxd > half + 3.0f, "solid off: drive through the mountain (d %.1f, half %.1f, wrecked %d)", maxd, half, wrecked);
                        if (variant == 2) CHECK(!wrecked && maxd <= half + 1.3f, "wreck sensitivity 0: bounce off, never wreck (d %.1f)", maxd);
                        if (variant == 3) CHECK(wrecked && stallmax > 1.8f, "stall 200%%: engine dead twice as long (%.2f s)", stallmax);
                    }
                    cs->solid = 1; cs->wreckPct = 100; cs->stallPct = 100; done = 1;
                } } }
        CHECK(done, "rules test found a cliff stretch"); printf("editor rules: solid off / wreck 0 / stall 200%% verified\n"); }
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
