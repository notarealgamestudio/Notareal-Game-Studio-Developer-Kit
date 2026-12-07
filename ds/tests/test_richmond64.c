/* Host regression test for RICHMOND 64 (ds/engine/richmond64). No console needed: the same richmond.c the ROM uses runs here
 * with a fake platform layer. Build and run:
 *   cc -std=gnu99 -O1 -w -I ds/engine/richmond64/source ds/tests/test_richmond64.c -o /tmp/t_richmond && /tmp/t_richmond
 * It checks the 1 km city, the car's engine/steering/wreck model, the guns, the crews, and that the five jobs can be finished. */
#define RICH_TEST 1
#include "../engine/richmond64/source/host.c"
#include <assert.h>
#include <unistd.h>

static int fails;
#define CK(c, ...) do { if (!(c)) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static void hold(unsigned keys) { G_keys = keys; G_pressed = 0; }
static void press(unsigned keys) { G_keys = keys; G_pressed = keys; }
static void step(int n) { for (int i = 0; i < n; i++) { tick(); G_pressed = 0; } }
/* ---- the data block: build one into RICH_SLOT exactly the way kit/nrrichmond64.js wrap() does ---- */
static void put32(unsigned char *p, int o, unsigned v) { p[o] = v & 255; p[o + 1] = (v >> 8) & 255; p[o + 2] = (v >> 16) & 255; p[o + 3] = (v >> 24) & 255; }
static void build_block(const unsigned char *s1, int n1, const unsigned char *s2, int n2)
{
    memset(RICH_SLOT, 0, sizeof RICH_SLOT);
    memcpy(RICH_SLOT, "NRGDATA1", 8);
    put32(RICH_SLOT, 8, 65536);
    int off = (20 + 24 + 15) & ~15, off1 = off;
    off = (off + n1 + 15) & ~15;
    int off2 = off, total = off + n2;
    put32(RICH_SLOT, 12, (unsigned)total); put32(RICH_SLOT, 16, 2);
    memcpy(RICH_SLOT + 20, "RG64", 4); put32(RICH_SLOT, 24, (unsigned)off1); put32(RICH_SLOT, 28, (unsigned)n1);
    memcpy(RICH_SLOT + 32, "RGST", 4); put32(RICH_SLOT, 36, (unsigned)off2); put32(RICH_SLOT, 40, (unsigned)n2);
    memcpy(RICH_SLOT + off1, s1, (size_t)n1);
    memcpy(RICH_SLOT + off2, s2, (size_t)n2);
}
static void stock_slot(void)
{
    memset(RICH_SLOT, 0, sizeof RICH_SLOT);
    memcpy(RICH_SLOT, "NRGDATA1", 8);
    put32(RICH_SLOT, 8, 65536);
}
static void no_nan(const char *where)
{
    CK(CAR.x == CAR.x && CAR.z == CAR.z && CAR.v == CAR.v && CAR.hdg == CAR.hdg && CAR.tr == CAR.tr, "%s: car values are numbers", where);
    CK(P.x == P.x && P.z == P.z && P.hp >= 0, "%s: player values are numbers (%d hp)", where, P.hp);
    CK(CAR.x > -50 && CAR.x < CITY_SPAN + 50 && CAR.z > -50 && CAR.z < CITY_SPAN + 50, "%s: car stays in the city", where);
}
/* point the car at the marker and hold the throttle: the harness bot, in one call */
/* one pedestrian on its own, the player parked well away from it and no traffic: the street tests pin the crowd down */
static void lone_ped(float px, float pz)
{
    game_init();
    R_PED_N = 1;
    G_mode = M_PLAY; start_job(0);
    G_driving = 0;
    P.x = px; P.z = pz; P.hp = P_HP;
    for (int i = 0; i < TRAFFIC_MAX; i++) TRAF[i].on = 0;
    memset(COPS, 0, sizeof COPS);
    G_heat = 0; G_shot_t = -1000;
    for (int i = 1; i < PED_MAX; i++) PED[i].st = PED_NONE;
}
static void drive(int n)
{
    for (int i = 0; i < n; i++) {
        float dx = MARK_X - CAR.x, dz = MARK_Z - CAR.z;
        float err = f_wrap(f_atan2(dx, dz) - CAR.hdg);
        host_stick_x = (int)f_clamp(-err * 110.0f, -100.0f, 100.0f);
        host_stick_y = 100;
        G_keys = K_FIRE;
        if (f_abs(err) > 1.1f && f_abs(CAR.v) > 12.0f) G_keys |= K_KICK;
        G_pressed = 0;
        tick();
    }
}

int main(void)
{
    setbuf(stdout, NULL);
    game_init();                       /* loads the built-in game data, which the city checks below need */

    /* ---------------- the game data block ---------------- */
    {
        CK(NDISTRICTS == 6 && W_COUNT == 4 && E_TYPES == 3 && NJOBS == 6,
            "defaults: %d districts, %d guns, %d crews, %d jobs", NDISTRICTS, W_COUNT, E_TYPES, NJOBS);
        CK((int)R_COP_N == 3 && R_COP_SPEED > 39.0f && R_COP_SPEED < 41.0f && (int)R_HEAT_START == 55,
            "police rules loaded (%d cars at %.0f m/s, shakedown starts at %.0f heat)", (int)R_COP_N, (double)R_COP_SPEED, (double)R_HEAT_START);
        CK(JOBS[5].kind == JOB_SHAKEDOWN && JOBS[0].kind == JOB_GETAWAY, "the run types loaded (run 6 is a shakedown)");
        CK(CARS[0].vtop > 43.0f && CARS[0].vtop < 45.0f, "the default car tops out at %.1f m/s", (double)CARS[0].vtop);
        CK(WEAPONS[3].pellets == 7, "the shotgun fires %d pellets", WEAPONS[3].pellets);
        CK(PROLOGUE_COUNT > 0 && STORY_PROLOGUE[0][0], "prologue text loaded (%d lines)", PROLOGUE_COUNT);
        CK(strcmp(STREET_EW[0], "MAIN ST") == 0 && NSTREETS == 10, "street names loaded (%s, %d)", STREET_EW[0], NSTREETS);
        CK(CAR_HP == 260 && WRECK_IMPACT > 7.0f && WRECK_IMPACT < 8.0f, "rules loaded (car hp %d, wreck impact %.1f)", CAR_HP, (double)WRECK_IMPACT);
        CK(RICH_TITLE[0] && JOBS[0].seconds == 210, "title and job clocks loaded (%s, %d s)", RICH_TITLE, JOBS[0].seconds);
        CK(CAST_COUNT == 11 && strcmp(CAST[0].name, "AUSTIN") == 0 && CAST[0].line[0],
            "the cast loaded (%d people, first is %s)", CAST_COUNT, CAST[0].name);
        CK(strcmp(YOU.name, "STEVE") == 0 && YOU.body[0] > 0, "you are %s", YOU.name);
        CK(JOBS[0].contact == 1 && JOBS[0].contact < CAST_COUNT, "the first run is briefed by %s", CAST[JOBS[0].contact].name);
        CK(RADIO_STATION[0] && TRACK_COUNT == 6, "the car radio loaded (%s, %d tracks)", RADIO_STATION, TRACK_COUNT);
        CK((int)R_PED_N == 10 && (int)R_STAR_HEAT == 20, "street rules loaded (%d people, %d heat a star)", (int)R_PED_N, (int)R_STAR_HEAT);
        CK((int)R_PED_TURN == 45 && (int)R_PED_GAP == 18 && R_PED_WAIT > 2.9f && R_PED_WAIT < 3.1f,
            "crossing rules loaded (%d%% turn corners, %d m gap, %.1f s at the kerb)", (int)R_PED_TURN, (int)R_PED_GAP, (double)R_PED_WAIT);
    }
    {
        /* a project's block changes a rule, a district name and a job clock, and the game picks all three up */
        static unsigned char p1[8192], p2[8192];
        int n1 = (int)sizeof RICH_DEF_RG64, n2 = (int)sizeof RICH_DEF_RGST;
        memcpy(p1, RICH_DEF_RG64, (size_t)n1); memcpy(p2, RICH_DEF_RGST, (size_t)n2);
        int o = 40 + p1[5] * 32 + p1[6] * 24 + p1[7] * 32 + p1[8] * 20 + 48 + p1[9] * 32;
        for (int i = 0; i < p1[10]; i++, o += 8) if (p1[o] == 1) { float v = 777.0f; memcpy(p1 + o + 4, &v, 4); break; }
        memcpy(p1 + 40, "TESTTOWN", 8); p1[48] = 0;
        { int jo = 40 + p1[5] * 32 + p1[6] * 24 + p1[7] * 32; p1[jo + 16] = 7; p1[jo + 17] = 1; }   /* 263 seconds */
        build_block(p1, n1, p2, n2);
        game_init();
        CK((int)R_CAR_HP == 777, "a patched block overrides a rule (car hp %d)", (int)R_CAR_HP);
        CK(strcmp(DISTRICTS[0].name, "TESTTOWN") == 0, "a patched block overrides a district name (%s)", DISTRICTS[0].name);
        CK(JOBS[0].seconds == 263, "a patched block overrides a job clock (%d s)", JOBS[0].seconds);
        CK(PROLOGUE_COUNT == 8, "the story section still loads (%d lines)", PROLOGUE_COUNT);
        /* junk must fall back to the built-in game, not read out of bounds */
        memcpy(RICH_SLOT, "NRGDATA2", 8); game_init();
        CK(NDISTRICTS == 6 && (int)R_CAR_HP == 260, "a bad magic falls back to the built-in game");
        memcpy(RICH_SLOT, "NRGDATA1", 8); put32(RICH_SLOT, 8, 65536); put32(RICH_SLOT, 12, 64); put32(RICH_SLOT, 16, 999);
        game_init();
        CK(NDISTRICTS == 6 && W_COUNT == 4, "an insane section count falls back to the built-in game");
        put32(RICH_SLOT, 16, 1); put32(RICH_SLOT, 20, 0); put32(RICH_SLOT, 24, 60000); put32(RICH_SLOT, 28, 60000);
        game_init();
        CK(NDISTRICTS == 6, "a section past the end of the slot falls back to the built-in game");
        stock_slot(); game_init();
        CK((int)R_CAR_HP == 260 && NDISTRICTS == 6, "the shipped template (empty slot) plays the built-in game");
    }

    /* ---------------- the city ---------------- */
    CK(CITY_SPAN == 1000.0f, "the city is one kilometre across (%.0f)", CITY_SPAN);
    CK(city_cell(12, 12) == CT_ROAD && city_cell(18, 24) == CT_ROAD, "streets on the grid");
    CK(city_cell(13, 13) == CT_WALK && city_cell(19, 25) == CT_WALK, "sidewalks beside the streets");
    {
        int road = 0, bldg = 0, grass = 0, water = 0, park = 0;
        for (int j = 0; j < CH; j++) for (int i = 0; i < CW; i++) {
            int t = city_cell(i, j);
            if (t == CT_ROAD) road++; else if (t == CT_BLOCK) bldg++; else if (t == CT_GRASS) grass++;
            else if (t == CT_WATER) water++; else if (t == CT_PARK) park++;
        }
        printf("city: %d road, %d building, %d park, %d grass, %d water cells\n", road, bldg, park, grass, water);
        CK(road > 2500, "a street grid (%d road cells)", road);
        CK(bldg > 1200, "a city of buildings (%d blocks)", bldg);
        CK(park > 100, "parks in the blocks (%d)", park);
        CK(water > 300, "the river (%d water cells)", water);
        CK(grass > 300, "grass at the campus and the edges (%d)", grass);
    }
    {
        /* downtown is tall, EKU is not, and the river is in the west */
        int tall = 0, low = 0;
        for (int j = 40; j < 60; j++) for (int i = 40; i < 60; i++) if (city_height(i, j) > 26.0f) tall++;
        for (int j = 6; j < 24; j++) for (int i = 12; i < 56; i++) if (city_height(i, j) > 0.0f && city_height(i, j) <= 18.0f) low++;
        CK(tall > 20, "downtown has a skyline (%d tall cells)", tall);
        CK(low > 40, "the campus stays low (%d low cells)", low);
        CK(city_cell(4, 50) == CT_WATER, "the Kentucky River is on the west edge");
        float sx, sz;
        city_spot(45, 45, &sx, &sz);
        CK(city_cell(cell_i(sx), cell_j(sz)) == CT_ROAD, "job corners land on street intersections");
        const char *ew, *ns;
        city_street_name(sx, sz, &ew, &ns);
        CK(ew && ns && ew[0] && ns[0], "streets have names (%s & %s)", ew ? ew : "?", ns ? ns : "?");
    }

    /* ---------------- the car: engine, top speed, steering ---------------- */
    game_init();
    G_mode = M_PLAY;
    start_job(0);
    G_driving = 1;
    CAR.x = 425.0f; CAR.z = 60.0f; CAR.hdg = CAR.tr = 0.0f; CAR.v = 0.0f;
    host_stick_x = host_stick_y = 0;
    hold(K_FIRE);
    step(360);                                   /* six seconds flat out */
    printf("car: after 6 s, speed %.1f m/s (%.0f mph)\n", CAR.v, CAR.v * 2.2369f);
    CK(CAR.v > 24.0f, "the car accelerates (%.1f m/s)", CAR.v);
    CK(CAR.v <= CARS[0].vtop + 0.5f, "it does not exceed its top speed (%.1f)", CAR.v);
    no_nan("acceleration");
    {
        float straight = CAR.hdg;
        host_stick_x = -62;
        hold(K_FIRE);
        step(40);
        CK(f_abs(f_wrap(CAR.hdg - straight)) > 0.10f, "steering turns the nose (%.2f rad)", f_wrap(CAR.hdg - straight));
        CK(f_abs(CAR.slip) > 0.001f, "the travel line lags the nose in a turn (slip %.3f)", CAR.slip);
        no_nan("steering");
        host_stick_x = 0;
        hold(0);
        step(120);
        CK(f_abs(CAR.slip) < 0.25f, "the car straightens up on its own (slip %.3f)", CAR.slip);
    }
    /* the handbrake lets the back step out */
    {
        CAR.x = 425.0f; CAR.z = 200.0f; CAR.hdg = CAR.tr = 0.0f; CAR.v = 16.0f; CAR.crash = 0;
        host_stick_x = -62;
        hold(K_FIRE | K_ACT);
        step(45);
        CK(CAR.skid > 0.2f, "the handbrake slides the tyres (skid %.2f)", CAR.skid);
        host_stick_x = 0; hold(0);
        no_nan("handbrake");
    }
    /* a head-on hit wrecks the car, and the engine comes back after the stall */
    {
        /* line the car up eight metres west of a real building and put your foot down */
        int bi = -1, bj = -1;
        for (int j = 20; j < CH - 4 && bi < 0; j++)
            for (int i = 20; i < CW - 4; i++)
                if (city_cell(i, j) == CT_BLOCK && !city_solid(i - 1, j) && !city_hit(i * CELL - 8.0f, (j + 0.5f) * CELL, CAR_RADIUS)) { bi = i; bj = j; break; }
        CK(bi > 0, "found a building to crash into at %d,%d", bi, bj);
        host_stick_x = 0; host_stick_y = 0;
        CAR.x = bi * CELL - 8.0f; CAR.z = (bj + 0.5f) * CELL; CAR.hdg = CAR.tr = 1.5707963f; CAR.v = 34.0f;
        CAR.crash = 0; CAR.stall = 0; CAR.hp = CAR_HP;
        int wrecked = 0;
        host_stick_x = 0; host_stick_y = 0; hold(K_FIRE);
        for (int i = 0; i < 240; i++) { tick(); if (CAR.crash) { wrecked = 1; break; } }
        CK(wrecked, "driving into a building at 34 m/s wrecks the car (v %.1f)", CAR.v);
        hold(0); step(200);
        CK(!CAR.crash, "the tumble ends");
        CK(CAR.v < 8.0f, "the wreck costs the car its speed (%.1f m/s)", CAR.v);
        CK(CAR.stall <= 0, "the stall runs out (%.0f ticks left)", (float)CAR.stall);
        hold(K_KICK); step(70);
        CK(CAR.v < -1.0f, "the car backs away from the wall (%.1f m/s)", CAR.v);
        hold(K_FIRE); step(70);
        CK(CAR.v > 1.0f, "and drives forward again (%.1f m/s)", CAR.v);
        no_nan("wreck");
    }

    /* ---------------- the guns ---------------- */
    game_init();
    G_mode = M_PLAY;
    G_driving = 0;
    start_job(2);                                 /* the rifle run */
    P.x = 425.0f; P.z = 200.0f; P.hdg = 0.0f; P.hp = P_HP; P.sh = P_SHIELD;
    P.wep = W_RIFLE; P.mag[W_RIFLE] = WEAPONS[W_RIFLE].mag; P.res[W_RIFLE] = 99; P.firecd = 0; P.reload = 0;
    nen = 0;
    enemy_spawn(E_THUG, 425.0f, 216.0f);
    EN[0].st = ES_ALERT;
    {
        float hp0 = EN[0].hp;
        for (int i = 0; i < 90; i++) { press(K_FIRE); tick(); }
        printf("guns: crew hp %.0f -> %.0f, shots fired %d, hits %d\n", hp0, EN[0].hp, G_shots, G_hits);
        CK(EN[0].hp < hp0 || EN[0].st == ES_DEAD, "firing hits a crew member in front of you (%.0f -> %.0f)", hp0, EN[0].hp);
        CK(G_shots > 0, "shots register");
        CK(P.mag[W_RIFLE] < WEAPONS[W_RIFLE].mag, "the magazine goes down (%d)", P.mag[W_RIFLE]);
    }
    /* a wall between you and the crew stops the bullets and the aim assist */
    {
        nen = 0; P.reload = 0; P.firecd = 0; P.mag[W_RIFLE] = 30;
        enemy_spawn(E_THUG, 405.0f, 200.0f);      /* in the street, to your left */
        float hp0 = EN[0].hp;
        P.hdg = 0.0f;
        for (int i = 0; i < 30; i++) { press(K_FIRE); tick(); }
        CK(EN[0].hp >= hp0, "a target beside you is not hit by shots down the street (%.0f -> %.0f)", hp0, EN[0].hp);
    }
    /* reload takes ammo out of the reserve */
    {
        P.wep = W_RIFLE; P.mag[W_RIFLE] = 0; P.res[W_RIFLE] = 60; P.reload = 0;
        press(K_RELOAD); tick();
        CK(P.reload > 0, "reload starts");
        step(WEAPONS[W_RIFLE].reload + 4);
        CK(P.mag[W_RIFLE] == WEAPONS[W_RIFLE].mag && P.res[W_RIFLE] < 60, "the magazine fills from the reserve (%d/%d)", P.mag[W_RIFLE], P.res[W_RIFLE]);
    }
    /* the crews shoot back */
    {
        nen = 0; P.hp = P_HP; P.sh = P_SHIELD; P.shdelay = 0;
        enemy_spawn(E_THUG, 425.0f, 214.0f);
        EN[0].cd = 0; EN[0].st = ES_ALERT;
        int before = P.hp + P.sh, hit = 0;
        for (int i = 0; i < 240; i++) { tick(); G_pressed = 0; if (P.hurt > 0) hit = 1; }
        CK(hit, "a crew member in the open shoots you (%d hp before)", before);
        CK(P.hp > 0, "one crew member does not delete your health bar");
    }

    /* ---------------- a car is a weapon ---------------- */
    {
        game_init(); G_mode = M_PLAY; start_job(0); G_driving = 1;
        CAR.x = 425.0f; CAR.z = 200.0f; CAR.hdg = CAR.tr = 0.0f; CAR.v = 20.0f; CAR.crash = 0;
        nen = 0; enemy_spawn(E_THUG, 425.0f, 206.0f);
        float hp0 = EN[0].hp;
        host_stick_x = 0; hold(K_FIRE); step(30);
        CK(EN[0].hp < hp0 || EN[0].st == ES_DEAD, "the car runs crew members over (%.0f -> %.0f)", hp0, EN[0].hp);
        no_nan("run over");
    }

    /* ---------------- the police ---------------- */
    {
        game_init(); G_mode = M_PLAY; start_job(1); G_driving = 1;
        CAR.x = 425.0f; CAR.z = 60.0f; CAR.hdg = CAR.tr = 0.0f; CAR.v = 0.0f;
        memset(COPS, 0, sizeof COPS); G_heat = 0; G_cop_msg = 0;
        host_stick_x = host_stick_y = 0; hold(0);
        step(90);
        CK(G_heat < 5.0f, "sitting still does not heat you up (heat %.1f)", (double)G_heat);
        hold(K_FIRE); step(300);                        /* flat out for five seconds */
        printf("police: heat after speeding %.0f at %.0f m/s, %d patrol cars\n", (double)G_heat, (double)CAR.v, cops_live());
        CK(G_heat > 8.0f, "speeding raises the heat (%.1f)", (double)G_heat);
        /* a body brings them running faster than a speeding ticket */
        G_heat = 0; nen = 0;
        enemy_spawn(E_THUG, CAR.x, CAR.z + 2.0f); EN[0].st = ES_ALERT;
        enemy_hurt(&EN[0], 999.0f, 0.0f, 1.0f);
        CK(G_heat >= R_HEAT_KILL - 0.1f, "running a crew member over brings the police (heat %.1f)", (double)G_heat);
        /* high heat puts patrol cars on the street and they come at you */
        game_init(); G_mode = M_PLAY; start_job(1); G_driving = 1;
        CAR.x = 425.0f; CAR.z = 200.0f; CAR.hdg = CAR.tr = 0.0f; CAR.v = 0.0f;
        memset(COPS, 0, sizeof COPS); G_heat = 92.0f; G_cop_t = 0; host_stick_x = host_stick_y = 0; hold(0);
        for (int i = 0; i < 120 && !cops_live(); i++) { tick(); G_pressed = 0; }
        CK(cops_live() > 0, "high heat puts %d patrol car(s) on the street", cops_live());
        {
            int ci = -1;
            for (int i = 0; i < COPS_MAX; i++) if (COPS[i].on) { ci = i; break; }
            CK(ci >= 0, "the patrol car has a slot");
            if (ci >= 0) {
                float d0 = f_sqrt((COPS[ci].x - CAR.x) * (COPS[ci].x - CAR.x) + (COPS[ci].z - CAR.z) * (COPS[ci].z - CAR.z));
                float hp0 = (float)CAR.hp;
                G_heat = 92.0f;
                for (int i = 0; i < 100; i++) { tick(); G_pressed = 0; }
                float d1 = f_sqrt((COPS[ci].x - CAR.x) * (COPS[ci].x - CAR.x) + (COPS[ci].z - CAR.z) * (COPS[ci].z - CAR.z));
                printf("police: closed from %.0f m to %.0f m, car health %.0f -> %d\n", (double)d0, (double)d1, (double)hp0, CAR.hp);
                CK(d1 < d0 || d0 < 8.0f, "the patrol car closes on you (%.0f m -> %.0f m)", (double)d0, (double)d1);
                (void)hp0;
            }
        }
        /* the ram, on a moving car */
        {
            game_init(); G_mode = M_PLAY; start_job(1); G_driving = 1;
            CAR.x = 425.0f; CAR.z = 300.0f; CAR.hdg = CAR.tr = 0.0f; CAR.v = 25.0f;
            memset(COPS, 0, sizeof COPS); G_heat = 90.0f;
            COPS[0].on = 1; COPS[0].hp = (int)R_COP_HP; COPS[0].x = CAR.x; COPS[0].z = CAR.z + 2.0f;
            COPS[0].hdg = 3.1415927f; COPS[0].v = 20.0f;
            CAR.hp = CAR_HP;
            int hp0 = CAR.hp;
            for (int i = 0; i < 20; i++) { tick(); G_pressed = 0; }
            printf("police: ram took the car from %d to %d health\n", hp0, CAR.hp);
            CK(CAR.hp < hp0, "a patrol car rams your car (%d -> %d health)", hp0, CAR.hp);
        }
        /* stopped with one on top of you: busted */
        game_init(); G_mode = M_PLAY; start_job(1); G_driving = 1;
        CAR.x = 425.0f; CAR.z = 200.0f; CAR.v = 0.0f;
        memset(COPS, 0, sizeof COPS); G_heat = 60.0f; hold(0);
        COPS[0].on = 1; COPS[0].hp = (int)R_COP_HP; COPS[0].x = CAR.x + 3.0f; COPS[0].z = CAR.z; COPS[0].hdg = 3.0f;
        { int guard = 0; while (G_mode == M_PLAY && guard++ < 500) { tick(); G_pressed = 0; } }
        printf("police: busted after standing still, mode %d\n", G_mode);
        CK(G_mode == M_OVER && G_busted, "a patrol car on a stopped car busts the run (mode %d)", G_mode);
        /* shooting one makes it break off */
        game_init(); G_mode = M_PLAY; start_job(1); G_driving = 0;
        P.x = 425.0f; P.z = 200.0f; P.hdg = 0.0f; P.wep = W_RIFLE; P.mag[W_RIFLE] = 30; P.res[W_RIFLE] = 99; P.firecd = 0; P.reload = 0;
        memset(COPS, 0, sizeof COPS); G_heat = 90.0f;
        COPS[0].on = 1; COPS[0].hp = 4; COPS[0].x = P.x; COPS[0].z = P.z + 9.0f;
        for (int i = 0; i < 40 && COPS[0].on; i++) { press(K_FIRE); tick(); }
        CK(!COPS[0].on, "a patrol car takes gunfire and breaks off (hp %d)", COPS[0].hp);
        no_nan("police");
    }

    /* ---------------- the street ---------------- */
    {
        game_init(); G_mode = M_PLAY; start_job(0);
        int walking = 0;
        for (int i = 0; i < PED_MAX; i++) if (PED[i].st == PED_WALK) walking++;
        printf("street: %d people walking, first at %.0f,%.0f cast %d\n", walking, (double)PED[0].x, (double)PED[0].z, PED[0].cast);
        CK(walking >= 6, "the sidewalks have people on them (%d)", walking);
        CK(city_cell(cell_i(PED[0].x), cell_j(PED[0].z)) == CT_WALK, "people start on the sidewalk");
        {
            float x0[PED_MAX], z0[PED_MAX];
            int moved = 0;
            for (int i = 0; i < PED_MAX; i++) { x0[i] = PED[i].x; z0[i] = PED[i].z; }
            hold(0); step(120);
            for (int i = 0; i < PED_MAX; i++) if (PED[i].st != PED_NONE && f_abs(PED[i].x - x0[i]) + f_abs(PED[i].z - z0[i]) > 0.4f) moved++;
            CK(moved >= 4, "the crowd walks the block (%d of %d moved)", moved, ped_cap());
        }
        /* at a kerb they stop, look down the cross street, and cross to the far sidewalk */
        {
            lone_ped(700.0f, 615.0f);
            R_PED_TURN = 0;
            {
                Ped *q = &PED[0];
                memset(q, 0, sizeof *q);
                q->x = 659.4f; q->z = 615.0f; q->axis = 0; q->dir = 1; q->lane = 61;
                q->st = PED_WALK; q->cast = 0; q->walk = 1.0f;
                tick(); G_pressed = 0;
                printf("street: at the kerb, state %d\n", q->st);
                CK(q->st == PED_WAIT, "a pedestrian stops at the kerb before the road (state %d)", q->st);
                { int guard = 0; while (q->st != PED_WALK && guard++ < 1200) { tick(); G_pressed = 0; } }
                printf("street: crossed to x %.1f (cell %d), state %d\n", (double)q->x, cell_i(q->x), q->st);
                CK(q->st == PED_WALK && cell_i(q->x) == 67 && q->axis == 0 && q->lane == 61,
                    "and crosses the street to the far sidewalk (x %.1f, cell %d)", (double)q->x, cell_i(q->x));
            }
        }
        /* with a car coming up the cross street they wait for the gap instead of walking out */
        {
            lone_ped(700.0f, 615.0f);
            R_PED_TURN = 0; R_PED_WAIT = 6.0f;
            {
                Ped *q = &PED[0];
                memset(q, 0, sizeof *q);
                q->x = 659.4f; q->z = 615.0f; q->axis = 0; q->dir = 1; q->lane = 61; q->st = PED_WALK; q->walk = 1.0f;
                TRAF[0].on = 1; TRAF[0].axis = 1; TRAF[0].lane = 66; TRAF[0].dir = 1;
                TRAF[0].x = 665.0f; TRAF[0].z = 603.0f; TRAF[0].v = 0.0f; TRAF[0].hp = 40;
                tick(); G_pressed = 0;
                tick(); G_pressed = 0;
                printf("street: kerb with a car coming, state %d at x %.1f\n", q->st, (double)q->x);
                CK(q->st == PED_WAIT && cell_i(q->x) == 65, "a car on the cross street keeps them on the kerb (state %d)", q->st);
                TRAF[0].on = 0;
                tick(); G_pressed = 0;
                CK(q->st == PED_CROSS, "with the street clear they cross (state %d)", q->st);
            }
        }
        /* a corner turns them onto the other side of the block - once per arrival, then they walk away */
        {
            lone_ped(700.0f, 615.0f);
            R_PED_TURN = 100;
            {
                Ped *q = &PED[0];
                memset(q, 0, sizeof *q);
                q->x = 675.0f; q->z = 615.0f; q->axis = 0; q->dir = 1; q->lane = 61;
                q->st = PED_WALK; q->walk = 1.0f; q->cci = -9999; q->ccj = -9999;
                tick(); G_pressed = 0;
                printf("street: corner turn -> axis %d lane %d dir %d\n", q->axis, q->lane, q->dir);
                CK(q->axis == 1 && q->lane == 67 && q->dir == 1,
                    "a corner turns the crowd onto the other side of the block (axis %d, lane %d, dir %d)", q->axis, q->lane, q->dir);
                /* the rule is 100%: if the roll repeated every tick inside the corner cell they would flip back and
                 * forth in place. They must hold the heading until they have walked out of that cell. */
                {
                    int ax = q->axis, ln = q->lane, dr = q->dir, flips = 0, ticks = 0;
                    float z0 = q->z;
                    while (cell_i(q->x) == 67 && cell_j(q->z) == 61 && ticks < 600) {
                        tick(); G_pressed = 0; ticks++;
                        if (q->axis != ax || q->lane != ln || q->dir != dr) flips++;
                    }
                    printf("street: left the corner after %d ticks, %d flips, now at %.1f,%.1f axis %d dir %d\n",
                           ticks, flips, (double)q->x, (double)q->z, q->axis, q->dir);
                    CK(flips == 0, "leaving a corner they keep walking instead of turning again (%d flips)", flips);
                    CK(cell_i(q->x) == 67 && cell_j(q->z) == 62 && q->z > z0 + 4.0f,
                        "and do walk out of the corner cell (z %.1f -> %.1f, cell %d)", (double)z0, (double)q->z, cell_j(q->z));
                }
            }
        }
        /* traffic gives way to someone already out in the crosswalk */
        {
            lone_ped(700.0f, 615.0f);
            R_PED_TURN = 0;
            {
                Ped *q = &PED[0];
                memset(q, 0, sizeof *q);
                q->x = 663.0f; q->z = 615.0f; q->axis = 0; q->dir = 1; q->lane = 61;
                q->st = PED_CROSS; q->tx = 675.0f; q->tz = 615.0f; q->walk = 1.0f;
                /* a car coming up that street from 40 m away, into the crosswalk */
                Traffic *t = &TRAF[0];
                memset(t, 0, sizeof *t);
                t->on = 1; t->axis = 1; t->lane = 66; t->dir = 1; t->hp = 40;
                t->x = 662.6f; t->z = 575.0f; t->v = t->vmax = 12.0f;
                float closest = 1e9f;
                int stopped = 0;
                for (int i = 0; i < 600; i++) {
                    tick(); G_pressed = 0;
                    float gap = q->z - t->z;
                    if (q->st == PED_CROSS && gap < closest) closest = gap;
                    if (q->st == PED_CROSS && t->v < 0.5f && gap > 0.0f) { stopped = 1; i = 600; }
                }
                printf("traffic: pedestrian in the crosswalk, car at %.2f m/s, %.1f m short\n", (double)t->v, (double)closest);
                CK(stopped, "traffic brakes for a pedestrian in the crosswalk (%.2f m/s)", (double)t->v);
                CK(closest > 1.5f, "and stops short of them (%.1f m)", (double)closest);
                /* with the crosswalk clear the same car runs at its own speed again */
                q->st = PED_WALK; q->x = 640.0f;
                t->z = 520.0f; t->v = 12.0f;
                for (int i = 0; i < 30; i++) { tick(); G_pressed = 0; }
                CK(t->v > 11.0f, "a car with a clear crosswalk keeps its speed (%.1f m/s)", (double)t->v);
            }
        }
        /* a car behind one that has stopped for the crossing queues up instead of driving through it */
        {
            lone_ped(700.0f, 615.0f);
            R_PED_TURN = 0;
            {
                Ped *q = &PED[0];
                memset(q, 0, sizeof *q);
                q->x = 663.0f; q->z = 615.0f; q->axis = 0; q->dir = 1; q->lane = 61;
                q->st = PED_CROSS; q->tx = 675.0f; q->tz = 615.0f; q->walk = 1.0f;
                Traffic *lead = &TRAF[0], *back = &TRAF[1];
                memset(lead, 0, sizeof *lead);
                lead->on = 1; lead->axis = 1; lead->lane = 66; lead->dir = 1; lead->hp = 40;
                /* the car in front is already stopped for the crossing (its own speed target is zero) */
                lead->x = 662.6f; lead->z = 599.0f; lead->v = lead->vmax = 0.0f;
                memset(back, 0, sizeof *back);
                back->on = 1; back->axis = 1; back->lane = 66; back->dir = 1; back->hp = 40;
                back->x = 662.6f; back->z = 540.0f; back->v = back->vmax = 12.0f;
                float closest = 1e9f;
                int halted = 0;
                for (int i = 0; i < 600 && !halted; i++) {
                    tick(); G_pressed = 0;
                    float gap = lead->z - back->z;
                    if (gap < closest) closest = gap;
                    if (back->v < 0.5f && back->z > 560.0f) halted = 1;   /* stopped behind the leader, not still rolling up */
                }
                printf("traffic: follower at %.2f m/s, %.1f m behind the stopped car, %.1f m short of the crossing\n",
                       (double)back->v, (double)closest, (double)(615.0f - back->z));
                CK(closest > R_CAR_LEN, "a car queues behind one stopped at the crossing instead of driving through it (%.1f m apart)", (double)closest);
                CK(halted && back->v < 0.5f, "and comes to a stop behind it (%.2f m/s)", (double)back->v);
                CK(back->z < 610.0f, "the queue forms before the crosswalk, not on it (z %.1f)", (double)back->z);
                /* the crossing clears and the car in front drives off: the queue pulls away again */
                q->st = PED_WALK; q->x = 640.0f; q->z = 615.0f; q->t = 0;
                lead->vmax = lead->v = 12.0f;
                for (int i = 0; i < 200; i++) { tick(); G_pressed = 0; }
                printf("traffic: with the crossing clear the queued car is at %.1f m/s\n", (double)back->v);
                CK(back->v > 5.0f, "the queue pulls away once the crossing is clear (%.1f m/s)", (double)back->v);
                /* and an empty lane is not braked for: no phantom queue */
                lead->on = 0;
                back->z = 540.0f; back->x = 662.6f; back->v = back->vmax = 12.0f;
                for (int i = 0; i < 60; i++) { tick(); G_pressed = 0; }
                printf("traffic: empty lane, car at %.1f m/s, z %.1f\n", (double)back->v, (double)back->z);
                CK(back->v > 11.0f && back->z > 550.0f, "a car with an empty lane keeps its speed (%.1f m/s, z %.1f)", (double)back->v, (double)back->z);
            }
        }
        /* a car at speed runs someone over, and the city counts it */
        {
            Ped *q = &PED[0];
            G_heat = 0; G_driving = 1;
            CAR.x = q->x; CAR.z = q->z + 1.4f; CAR.hdg = CAR.tr = 3.1415927f; CAR.v = 20.0f; CAR.spd = 20.0f;
            tick(); G_pressed = 0;
            printf("street: running a person over took the heat to %.0f\n", (double)G_heat);
            CK(q->st == PED_DOWN, "a car at speed puts a pedestrian down (state %d)", q->st);
            CK(G_heat > R_PED_HEAT - 2.0f, "a body on the sidewalk raises the heat (%.0f)", (double)G_heat);
        }
        /* and a bullet does the same, from the same hitscan line as the crews */
        {
            game_init(); G_mode = M_PLAY; start_job(0);
            Ped *q = &PED[0];
            P.x = q->x; P.z = q->z - 4.0f; P.hdg = 0.0f; P.hp = P_HP;
            P.wep = W_RIFLE; P.mag[W_RIFLE] = 30; P.res[W_RIFLE] = 99; P.firecd = 0; P.reload = 0;
            G_heat = 0; G_driving = 0; nen = 0; memset(COPS, 0, sizeof COPS);
            for (int i = 0; i < 30 && q->st != PED_DOWN; i++) { press(K_FIRE); tick(); }
            CK(q->st == PED_DOWN, "a bullet puts a pedestrian down (state %d)", q->st);
            CK(G_heat > R_PED_HEAT - 2.0f, "and the police hear about it (heat %.0f)", (double)G_heat);
        }
        /* the crowd runs from gunfire */
        {
            game_init(); G_mode = M_PLAY; start_job(0);
            int fled = 0;
            Ped *q = &PED[1];
            P.x = q->x; P.z = q->z - 8.0f; P.hdg = 3.1415927f;
            G_shot_t = G_ticks;
            for (int i = 0; i < 120 && !fled; i++) { tick(); G_pressed = 0; if (q->st == PED_FLEE) fled = 1; }
            CK(fled, "gunfire sends the street running (state %d)", q->st);
        }
    }

    /* ---------------- the mission intro ---------------- */
    {
        game_init();
        CK(G_mode == M_TITLE, "the game starts on the title");
        G_pressed = K_START; mode_keys();
        CK(G_mode == M_STORY, "title goes to the story (mode %d)", G_mode);
        G_pressed = K_START; mode_keys();
        CK(G_mode == M_BRIEF && G_brief_job == 0, "the story goes to the first briefing (mode %d, run %d)", G_mode, G_brief_job);
        G_pressed = K_START; mode_keys();
        CK(G_mode == M_PLAY && G_job == 0, "the briefing starts the run (mode %d, run %d)", G_mode, G_job);
        G_mode = M_CLEAR; G_pressed = K_FIRE; mode_keys();
        CK(G_mode == M_BRIEF && G_brief_job == 1, "clearing a run briefs the next one (mode %d, run %d)", G_mode, G_brief_job);
    }

    /* ---------------- a shakedown run ---------------- */
    {
        game_init(); G_mode = M_PLAY; start_job(5);
        printf("shakedown: phase %d, heat %.0f, cops %d\n", G_phase, (double)G_heat, cops_live());
        CK(G_phase == PH_SHAKE && G_heat >= R_HEAT_START - 0.1f, "a shakedown starts hot (heat %.0f)", (double)G_heat);
        CK(cops_live() > 0, "a shakedown starts with the police on you");
        hold(0); G_keys = 0; G_pressed = 0;
        for (int i = 0; i < 400 && G_mode == M_PLAY; i++) { G_heat = 0.0f; tick(); G_pressed = 0; }
        CK(G_mode == M_CLEAR, "cooling the heat clears a shakedown (mode %d)", G_mode);
        CK(G_score > 0, "a shakedown pays (score %d)", G_score);
    }

    /* ---------------- the runs, start to finish ---------------- */
    {
        game_init(); G_mode = M_PLAY; start_run();
        int clears = 0, guard = 0;
        while (G_mode != M_WIN && guard++ < 40000) {
            if (G_mode == M_CLEAR) {
                clears++;
                G_keys = K_FIRE; G_pressed = K_FIRE; mode_keys(); G_keys = 0; G_pressed = 0;
                continue;
            }
            if (G_mode == M_BRIEF) {
                G_keys = K_FIRE; G_pressed = K_FIRE; mode_keys(); G_keys = 0; G_pressed = 0;
                continue;
            }
            if (G_mode != M_PLAY) break;
            /* teleport onto the marker: this checks the goal logic, not the driving (that was checked above).
             * A shakedown has no marker, so its goal (heat at zero) is the thing to satisfy. */
            if (G_phase == PH_SHAKE) G_heat = 0.0f;
            else if (G_driving) { CAR.x = MARK_X; CAR.z = MARK_Z; CAR.v = 0; }
            else { P.x = MARK_X; P.z = MARK_Z; }
            G_keys = 0; G_pressed = 0;
            tick();
        }
        printf("jobs: %d of %d cleared, score %d, mode %d\n", clears, NJOBS, G_score, G_mode);
        CK(clears == NJOBS, "every job can be cleared (%d/%d)", clears, NJOBS);
        CK(G_mode == M_WIN, "the last job ends the game (mode %d)", G_mode);
        CK(G_score > 0, "clearing jobs scores");
    }

    /* ---------------- the clock and death ---------------- */
    {
        game_init(); G_mode = M_PLAY; start_job(0);
        G_clock = 0.05f; hold(0); step(10);
        CK(G_mode == M_OVER, "running out of time ends the run (mode %d)", G_mode);
        game_init(); G_mode = M_PLAY; start_job(0);
        P.hp = 0; P.dead = 1; hold(0); step(2);
        CK(G_mode == M_OVER, "going down ends the run (mode %d)", G_mode);
    }

    /* ---------------- the city survives a long random soak ---------------- */
    {
        game_init(); G_mode = M_PLAY; start_job(0);
        rng_s = 99u;
        for (int i = 0; i < 9000; i++) {
            if ((i % 90) == 0) { G_driving = !G_driving; if (G_driving) { CAR.x = P.x; CAR.z = P.z; CAR.hdg = CAR.tr = P.hdg; } else { P.x = CAR.x + 3.0f; P.z = CAR.z; P.hdg = CAR.hdg; } }
            host_stick_x = (int)(rnd() % 201) - 100;
            host_stick_y = 100;
            G_keys = (rnd() & 1) ? K_FIRE : 0; if (rnd() & 1) G_keys |= K_KICK; if ((rnd() & 3) == 0) G_keys |= K_ACT;
            G_pressed = (i % 37) == 0 ? K_WEAP : 0;
            tick();
            if (CAR.x != CAR.x || CAR.z != CAR.z) {
                printf("soak: first bad values at tick %d: car %.2f,%.2f v %.2f hdg %.2f tr %.2f drive %d slip %.3f\n",
                       i, CAR.x, CAR.z, CAR.v, CAR.hdg, CAR.tr, G_driving, CAR.slip);
                break;
            }
            if (i % 500 == 0) no_nan("soak");
        }
        no_nan("soak end");
        printf("soak: 9000 ticks, car at %.0f,%.0f v %.1f, player %d hp, %d crews\n", CAR.x, CAR.z, CAR.v, P.hp, enemy_alive());
    }

    /* save: a cleared run writes the next run and score; START on the title continues there, Z starts over and erases it */
    {
        char sv[] = "/tmp/rich_save_XXXXXX"; int fd = mkstemp(sv); if (fd >= 0) close(fd); setenv("RICH_SAVE", sv, 1);
        { RichSave z; memset(&z, 0, sizeof z); h_save_write(&z, sizeof z); }
        save_probe(); CK(!have_save, "an empty save is not a save");
        save_write(2, 777); have_save = 0; save_probe(); CK(have_save && save_rec.job == 2 && save_rec.score == 777, "the saved run and score read back");
        game_init(); CK(G_mode == M_TITLE && have_save, "the title sees the save");
        press(K_START); mode_keys(); G_pressed = 0; CK(G_mode == M_BRIEF && G_brief_job == 2 && G_score == 777, "START continues at the saved run with the saved score (mode %d job %d score %d)", G_mode, G_brief_job, G_score);
        game_init(); press(K_FIRE); mode_keys(); G_pressed = 0; CK(G_mode == M_STORY && !have_save, "Z starts a new game and erases the save");
        save_probe(); CK(!have_save, "the erase reached the save device");
        save_write(0, 500); save_probe(); CK(!have_save, "a finished game (next run 0) leaves nothing to continue");
        unlink(sv); unsetenv("RICH_SAVE");
    }
    printf(fails ? "test_richmond64: %d FAILURES\n" : "test_richmond64: OK\n", fails);
    return fails ? 1 : 0;
}
