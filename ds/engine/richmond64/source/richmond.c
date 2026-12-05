/* RICHMOND 64 - a getaway driver in a 1 km x 1 km low-poly Richmond, Kentucky.
 * One translation unit: a platform file (n64/hal_n64.c, source/host.c) includes this.
 *
 * What is in here:
 *   - the city: 16 x 16 blocks of downtown, EKU campus, Miller Park, the river and the industrial east (city.h)
 *   - the car: the heading/travel-angle handling model from Get Away Drivers (separate nose `hdg` and travel `tr`,
 *     tyre force capped by lateral grip, handbrake drift, speed lost in a slide, head-on impact -> tumble,
 *     stall, recover). On foot everything is walk/shoot.
 *   - the guns: Bmac Goes to War's hitscan model - magazine/reserve/reload, spread, pellets, an auto-aim cone,
 *     tracers, muzzle flash, sparks, crews that spot you, chase and shoot back, cars you can run over.
 *   - five jobs: pick the crew up on a corner, get them across town before the clock runs out.
 *
 * Everything worth changing (districts, cars, guns, crews, jobs, text) is a table in rich_data.h.
 * Fixed 60 Hz logic; the world renders at 160x120 and is doubled to 320x240 (the HUD draws at full size).
 * No libm: the same file builds for N64 and for the PC host harness. */
#include "rich_data.h"
#include "rgfx.h"
#include "city.h"
#include <stdio.h>

/* ---------------- platform layer ---------------- */
pix_t *h_frame(void);                 /* buffer to draw the next frame into (320x240) */
void h_present(const pix_t *buf);     /* show it (waits for vblank on N64) */
int h_steps(void);                    /* 60 Hz ticks since the last frame, 1..3 */
unsigned h_keys(void);                /* K_* bits held */
void h_stick(int *sx, int *sy);       /* -100..100, 0,0 when the pad has no stick */
void h_blip(int hz, int ch);
void h_shot(int big);
void h_engine(float rpm, float thr);  /* engine voice: rpm 0..1.2, throttle 0..1 */
#define K_UP 1
#define K_DOWN 2
#define K_LEFT 4
#define K_RIGHT 8
#define K_FIRE 16
#define K_KICK 32
#define K_RELOAD 64
#define K_ACT 128
#define K_SPRINT 256
#define K_WEAP 512
#define K_EXIT 1024
#define K_START 2048
#define K_CAM 4096

/* ---------------- game state ---------------- */
enum { M_TITLE, M_STORY, M_PLAY, M_PAUSE, M_CLEAR, M_OVER, M_WIN };
enum { PH_PICKUP, PH_DROP };

typedef struct { float x, z, y, hdg, ph, walk, shf; int hp, sh, shdelay, wep, own, mag[W_COUNT], res[W_COUNT]; int reload, firecd, flash, sprint, sprintcd, hurt, dead; } Player;
typedef struct { float x, z, hdg, tr, v, steer, y, pitch, roll, slip, skid, spd; int hp, stall, crash; float crash_t, spin; int drivable, smoke, hit_flash; } Car;
typedef struct { float x, z, hdg, v; int axis, lane, dir, body, on; float imp; } Traffic;
typedef struct { float x, z, y, hdg, ph, walk, hp, kx, kz, fall; int type, st, t, cd, flash, tele, pose; } Enemy;
enum { ES_IDLE, ES_ALERT, ES_DOWN, ES_DEAD };
typedef struct { float x, y, z, vx, vy, vz; int t; unsigned char r, g, b; float s; } Pt;
typedef struct { V3 p0, p1; int t; unsigned char cr, cg, cb; } Tr;

static Player P;
static Car CAR;
static Traffic TRAF[TRAFFIC_N];
static Enemy EN[MAX_ENEMIES]; static int nen;
static Pt PT[64]; static int npt;
static Tr TR[16]; static int ntr;
static float MARK_X, MARK_Z;
static int G_mode, G_job, G_phase, G_ticks, G_score, G_kills, G_msg_t, G_banner_t, G_endt;
static const char *G_msg = ""; static int G_msg_col;
static char G_banner[56];
static float G_clock, G_press, G_win_t;
static int G_driving, G_horns, G_seed = 4321u;
static int G_keys, G_pressed;
static int P_prev_keys;
#ifdef RICH_KEYS_DEBUG
static unsigned RICH_LAST_PRESS, RICH_PRESS_COUNT, RICH_LAST_MODE = 99, RICH_MODE_COUNT, RICH_MK_CALLS;
#endif
static float P_engine, P_thr;
static int G_shots, G_hits;
static float G_target_dist;

static float rndf2(void) { return (rnd() & 0xFFFF) / 65536.0f; }
static void say(const char *s, int col) { G_msg = s; G_msg_t = 190; G_msg_col = col; }
static void banner(const char *s) { snprintf(G_banner, sizeof G_banner, "%s", s); G_banner_t = 150; }

static void parts_spark(float x, float y, float z, int n, int r, int g, int b)
{
    for (int i = 0; i < n; i++) {
        if (npt >= 64) npt = 0; Pt *q = &PT[npt++];
        q->x = x; q->y = y; q->z = z;
        q->vx = (rndf2() - 0.5f) * 5.0f; q->vy = rndf2() * 4.0f; q->vz = (rndf2() - 0.5f) * 5.0f;
        q->t = 12 + rndi(10); q->r = (unsigned char)r; q->g = (unsigned char)g; q->b = (unsigned char)b; q->s = 0.06f + rndf2() * 0.05f;
    }
}
static void parts_smoke(float x, float y, float z, int n, int grey)
{
    for (int i = 0; i < n; i++) {
        if (npt >= 64) npt = 0; Pt *q = &PT[npt++];
        q->x = x + (rndf2() - 0.5f); q->y = y; q->z = z + (rndf2() - 0.5f);
        q->vx = (rndf2() - 0.5f) * 1.2f; q->vy = 1.0f + rndf2(); q->vz = (rndf2() - 0.5f) * 1.2f;
        q->t = 26 + rndi(18); q->r = q->g = q->b = (unsigned char)grey; q->s = 0.22f + rndf2() * 0.2f;
    }
}
static void add_tracer(V3 a, V3 b, int r, int g, int bl, int t)
{
    static int n; Tr *q = &TR[n++ % 16]; q->p0 = a; q->p1 = b; q->t = t; q->cr = (unsigned char)r; q->cg = (unsigned char)g; q->cb = (unsigned char)bl;
}

/* ---------------- the city's people ---------------- */
static void enemy_spawn(int type, float x, float z)
{
    if (nen >= MAX_ENEMIES) return;
    Enemy *e = &EN[nen++];
    memset(e, 0, sizeof *e);
    e->x = x; e->z = z; e->hdg = rndf2() * 6.2831853f; e->type = type; e->hp = (float)ETYPES[type].hp;
    e->st = ES_IDLE; e->cd = 30 + rndi(60); e->ph = rndf2() * 6.0f;
}
static int enemy_alive(void) { int n = 0; for (int i = 0; i < nen; i++) if (EN[i].st != ES_DEAD) n++; return n; }
static void enemy_hurt(Enemy *e, float dmg, float kx, float kz)
{
    if (e->st == ES_DEAD) return;
    e->hp -= dmg; e->flash = 6; e->st = e->st == ES_IDLE ? ES_ALERT : e->st;
    e->kx += kx * 3.0f; e->kz += kz * 3.0f; h_blip(240, 1);
    if (e->hp <= 0) {
        e->st = ES_DEAD; e->t = 0; e->fall = 0; G_kills++; G_score += KILL_SCORE;
        parts_spark(e->x, 1.1f, e->z, 6, 26, 4, 4);
        { int roll = rndi(100);
          if (roll < 45) { P.res[P.wep] += WEAPONS[P.wep].mag; say("PICKED UP AMMO", 2); }
          else if (roll < 60 && P.hp < P_HP) { P.hp += 20; if (P.hp > P_HP) P.hp = P_HP; say("PATCHED UP", 2); } }
        if (G_kills == 1) say("CREW: ONE DOWN. KEEP MOVING!", 2);
    }
}
static void spawn_wave(void)
{
    const JobDef *j = &JOBS[G_job];
    int want = j->enemies, alive = enemy_alive();
    if (alive >= MAX_ENEMIES - 2) return;
    if (G_ticks % 45) return;
    for (int tries = 0; tries < 24 && alive < want; tries++) {
        float ang = rndf2() * 6.2831853f, d = 34.0f + rndf2() * 34.0f;
        float x = P.x + f_sin(ang) * d, z = P.z + f_cos(ang) * d;
        if (x < CELL || z < CELL || x > CITY_SPAN - CELL || z > CITY_SPAN - CELL) continue;
        if (city_hit(x, z, 1.0f)) continue;
        int roll = rndi(100);
        int type = roll < 62 ? E_THUG : roll < 88 ? E_HEAVY : E_SNIPER;
        enemy_spawn(type, x, z);
        alive++;
    }
}
static void enemy_shoot(Enemy *e, float tx, float tz, int at_car)
{
    const EType *T = &ETYPES[e->type];
    float dx = tx - e->x, dz = tz - e->z, d = f_sqrt(dx * dx + dz * dz);
    if (d < 0.2f) return;
    V3 mz = v3(e->x + f_sin(e->hdg) * 0.6f, 1.35f * T->scale, e->z + f_cos(e->hdg) * 0.6f);
    e->pose = 4; h_shot(0);
    for (int p = 0; p < T->pellets; p++) {
        float chance = T->acc * (1.0f - 0.4f * d / T->range);
        int hit = rndf2() < chance;
        V3 end = hit ? v3(tx, 1.2f, tz) : v3(tx + (rndf2() - 0.5f) * 4.0f, 0.8f + rndf2() * 1.6f, tz + (rndf2() - 0.5f) * 4.0f);
        add_tracer(mz, end, 31, 24, 8, 3);
        if (hit) {
            if (at_car) { CAR.hp -= T->dmg; CAR.hit_flash = 4; if (CAR.hp < CAR_SMOKE_HP && !CAR.smoke) { CAR.smoke = 1; say("CREW: THE CAR'S SMOKING!", 1); } }
            else {
                P.shdelay = SHIELD_DELAY; P.hurt = 14; h_blip(150, 1);
                int dmg = T->dmg;
                if (P.sh > 0) { int a = dmg < P.sh ? dmg : P.sh; P.sh -= a; dmg -= a; }
                P.hp -= dmg; if (P.hp <= 0) { P.hp = 0; P.dead = 1; }
            }
            parts_spark(end.x, end.y, end.z, 2, 28, 22, 8);
        }
    }
}
static void enemy_update(Enemy *e, int idx)
{
    const EType *T = &ETYPES[e->type];
    if (e->flash > 0) e->flash--;
    if (e->cd > 0) e->cd--;
    if (e->pose > 0) e->pose--;
    if (e->kx != 0 || e->kz != 0) {
        city_move(&e->x, &e->z, e->kx * 0.016f, e->kz * 0.016f, P_RADIUS);
        e->kx *= 0.82f; e->kz *= 0.82f;
        if (f_abs(e->kx) < 0.02f) e->kx = 0;
        if (f_abs(e->kz) < 0.02f) e->kz = 0;
    }
    if (e->st == ES_DEAD) { e->t++; e->fall = f_min(1.45f, e->fall + 0.12f); return; }
    if (e->st == ES_DOWN) { e->fall = f_min(1.45f, e->fall + 0.14f); if (--e->t <= 0) e->st = ES_ALERT; return; }
    e->fall = f_max(0.0f, e->fall - 0.12f);
    float tx = G_driving ? CAR.x : P.x, tz = G_driving ? CAR.z : P.z;
    float dx = tx - e->x, dz = tz - e->z, d = f_sqrt(dx * dx + dz * dz);
    int sight = city_los(e->x, e->z, tx, tz);
    float ta = f_atan2(dx, dz);
    if (e->st == ES_IDLE) {
        if (d < 26.0f && sight) { e->st = ES_ALERT; if ((idx & 3) == 0) say(STORY_RADIO[1], 3); }
        else { e->hdg += 0.012f * (((idx * 7 + G_ticks / 90) & 1) ? 1.0f : -1.0f); return; }
    }
    e->hdg += f_clamp(f_wrap(ta - e->hdg), -0.11f, 0.11f);
    int facing = f_abs(f_wrap(ta - e->hdg)) < 0.45f;
    float spd = T->speed * 0.0166f;
    if (d > T->range * 0.72f || !sight) {
        /* walk straight at the target; city_move slides them around corners */
        city_move(&e->x, &e->z, f_sin(ta) * spd, f_cos(ta) * spd, P_RADIUS);
        e->ph += spd * 6.0f; e->walk = f_min(1.0f, e->walk + 0.1f);
    } else if (d < 4.0f) {
        city_move(&e->x, &e->z, -f_sin(ta) * spd * 0.7f, -f_cos(ta) * spd * 0.7f, P_RADIUS);
        e->ph += spd * 5.0f; e->walk = f_min(1.0f, e->walk + 0.1f);
    } else {
        e->walk = f_max(0.0f, e->walk - 0.08f);
        if (e->cd <= 0 && facing && d < T->range) { enemy_shoot(e, tx, tz, G_driving); e->cd = T->rate + rndi(12); }
    }
    (void)spd;
}

/* ---------------- player ---------------- */
static int gun_has_ammo(void) { return P.wep >= 0 && P.wep < W_COUNT && P.mag[P.wep] > 0; }
static void player_reload(void)
{
    if (P.wep < 0 || P.reload > 0) return;
    const WeaponDef *w = &WEAPONS[P.wep];
    if (P.mag[P.wep] >= w->mag || P.res[P.wep] <= 0) return;
    P.reload = w->reload;
}
static void player_fire(void)
{
    if (P.wep < 0 || P.wep >= W_COUNT) return;
    const WeaponDef *w = &WEAPONS[P.wep];
    if (P.mag[P.wep] <= 0) { player_reload(); return; }
    P.mag[P.wep]--; P.firecd = w->rate; P.flash = 3; G_shots++;
    h_shot(w->dmg > 2.2f ? 1 : 0);
    float base = P.hdg, best = AUTOAIM;
    for (int i = 0; i < nen; i++) {
        Enemy *e = &EN[i]; if (e->st == ES_DEAD) continue;
        float dx = e->x - P.x, dz = e->z - P.z, d = f_sqrt(dx * dx + dz * dz), a = f_wrap(f_atan2(dx, dz) - P.hdg);
        if (f_abs(a) < best && d < w->range && city_los(P.x, P.z, e->x, e->z)) { best = f_abs(a); base = P.hdg + a; }
    }
    V3 mz = v3(P.x + f_sin(P.hdg) * 0.8f, 1.4f, P.z + f_cos(P.hdg) * 0.8f);
    for (int p = 0; p < w->pellets; p++) {
        float yw = base + (rndf2() - 0.5f) * 2.0f * w->spread, dx = f_sin(yw), dz = f_cos(yw);
        float wd = city_ray(P.x, P.z, dx, dz, w->range), bt = wd; int bi = -1;
        for (int i = 0; i < nen; i++) {
            Enemy *e = &EN[i]; if (e->st == ES_DEAD) continue;
            float rx = e->x - P.x, rz = e->z - P.z, t = rx * dx + rz * dz;
            if (t < 0 || t > bt) continue;
            float perp = f_abs(rx * dz - rz * dx);
            if (perp < 0.55f * ETYPES[e->type].scale) { bt = t; bi = i; }
        }
        V3 ep = v3(P.x + dx * bt, 1.3f, P.z + dz * bt);
        add_tracer(mz, ep, 31, 29, 14, 2);
        if (bi >= 0) { enemy_hurt(&EN[bi], w->dmg, dx, dz); G_hits++; }
        else if (bt < w->range) { parts_spark(ep.x, 1.2f, ep.z, 3, 24, 24, 22); }
    }
    /* the shots wake the block up */
    for (int i = 0; i < nen; i++) {
        Enemy *e = &EN[i];
        if (e->st != ES_IDLE) continue;
        float dx = e->x - P.x, dz = e->z - P.z;
        if (dx * dx + dz * dz < 30.0f * 30.0f) e->st = ES_ALERT;
    }
}
static void player_update(void)
{
    const WeaponDef *w = P.wep >= 0 ? &WEAPONS[P.wep] : 0;
    int sx = 0, sy = 0;
    if (P.sprintcd > 0) P.sprintcd--;
    if (P.sprint > 0) { if (--P.sprint == 0) P.sprintcd = SPRINT_COOL; }
    if ((G_pressed & K_SPRINT) && P.sprint == 0 && P.sprintcd == 0) { P.sprint = SPRINT_TICKS; h_blip(500, 1); }
    float fwd = (G_keys & K_UP ? 1.0f : 0) - (G_keys & K_DOWN ? 1.0f : 0);
    float turn = (G_keys & K_RIGHT ? 1.0f : 0) - (G_keys & K_LEFT ? 1.0f : 0);
    h_stick(&sx, &sy);
    if (sx || sy) {
        fwd = sy / 80.0f; turn = sx / 80.0f;
        if (f_abs(fwd) < 0.12f) fwd = 0; if (f_abs(turn) < 0.12f) turn = 0;
    }
    float speed = (P.sprint > 0 ? P_SPRINT : P_SPEED) * (P.reload > 0 ? 0.92f : 1.0f);
    P.hdg += turn * 0.048f;
    float mv = fwd >= 0 ? fwd : fwd * 0.6f;
    float ox = P.x, oz = P.z;
    city_move(&P.x, &P.z, f_sin(P.hdg) * mv * speed * 0.0166f, f_cos(P.hdg) * mv * speed * 0.0166f, P_RADIUS);
    float dm = f_sqrt((P.x - ox) * (P.x - ox) + (P.z - oz) * (P.z - oz));
    P.ph += dm * 32.0f;
    P.walk = dm > 0.004f ? f_min(1.0f, P.walk + 0.14f) : f_max(0.0f, P.walk - 0.12f);
    if (P.firecd > 0) P.firecd--;
    if (P.flash > 0) P.flash--;
    if (P.hurt > 0) P.hurt--;
    if (P.shdelay > 0) P.shdelay--;
    else if (P.sh < P_SHIELD) { float f = P.shf + SHIELD_RATE * 0.0166f * 60.0f; while (f >= 1.0f) { f -= 1.0f; if (P.sh < P_SHIELD) P.sh++; } P.shf = f; }
    if (G_pressed & K_WEAP) {
        for (int k = 1; k <= W_COUNT; k++) { int n = (P.wep + k) % W_COUNT; if (P.mag[n] > 0 || P.res[n] > 0) { P.wep = n; break; } }
        P.reload = 0; P.firecd = 8; h_blip(620, 0);
    }
    if (P.reload > 0) {
        if (--P.reload == 0 && w) {
            int need = w->mag - P.mag[P.wep], take = need < P.res[P.wep] ? need : P.res[P.wep];
            P.mag[P.wep] += take; P.res[P.wep] -= take;
        }
    } else if (w) {
        if (G_pressed & K_RELOAD) player_reload();
        int trig = w->autofire ? (G_keys & K_FIRE) : (G_pressed & K_FIRE);
        if (trig && P.firecd == 0) player_fire();
    }
    if (G_pressed & K_ACT) {
        float dx = CAR.x - P.x, dz = CAR.z - P.z;
        if (dx * dx + dz * dz < ENTER_DIST * ENTER_DIST && CAR.hp > 0) {
            G_driving = 1; CAR.stall = 0; h_blip(880, 0); say("CREW: LET'S RIDE.", 2);
        }
    }
}

/* ---------------- the car ---------------- */
static void car_wreck(float impact)
{
    if (CAR.crash) return;
    CAR.crash = 1; CAR.crash_t = f_clamp(0.9f + impact * 0.05f, 1.2f, 2.2f);
    CAR.spin = (rndf2() < 0.5f ? -1.0f : 1.0f) * f_clamp(2.5f + impact * 0.12f, 2.5f, 6.0f);
    CAR.v *= 0.25f; CAR.stall = 0;
    h_shot(1); parts_spark(CAR.x, 1.0f, CAR.z, 10, 30, 22, 8);
    say(impact > 18.0f ? "CREW: YOU TOTALED IT!" : "CREW: WATCH THE WALLS!", 1);
}
static void car_update(void)
{
    const CarDef *C = &CARS[0];
    float dt = 0.0166f;
    if (CAR.crash) {
        CAR.crash_t -= dt;
        CAR.v *= (1.0f - 1.3f * dt);
        CAR.hdg += CAR.spin * dt;
        CAR.roll += CAR.spin * 0.7f * dt;
        CAR.pitch += 1.6f * dt;
        CAR.x += f_sin(CAR.tr) * CAR.v * dt; CAR.z += f_cos(CAR.tr) * CAR.v * dt;
        if (CAR.crash_t <= 0) {
            CAR.crash = 0; CAR.roll = CAR.pitch = 0; CAR.stall = (int)(STALL_TIME * 60.0f);
            CAR.tr = CAR.hdg; CAR.v *= 0.4f;
            say("HOLD A TO RESTART THE ENGINE", 3);
        }
        return;
    }
    int six = 0, siy = 0;
    h_stick(&six, &siy);
    float steer_in = 0.0f;
    if (G_keys & K_LEFT) steer_in = -1.0f; else if (G_keys & K_RIGHT) steer_in = 1.0f;
    if (six) steer_in = f_clamp(six / 62.0f, -1.0f, 1.0f);
    if (f_abs(steer_in) < 0.06f) steer_in = 0.0f;
    CAR.steer += (steer_in - CAR.steer) * f_min(1.0f, dt * 9.0f);
    float throttle = (G_keys & K_FIRE) ? 1.0f : 0.0f;      /* Z = throttle */
    float brake = (G_keys & K_KICK) ? 1.0f : 0.0f;         /* A = brake / reverse */
    int drift = (G_keys & K_ACT) ? 1 : 0;                  /* R = handbrake */
    if (CAR.stall > 0) { CAR.stall--; throttle = 0; }
    int ti = cell_i(CAR.x), tj = cell_j(CAR.z);
    int ct = city_cell(ti, tj);
    int offroad = (ct == CT_GRASS || ct == CT_PARK || ct == CT_LOT || ct == CT_WALK);
    float vtop = C->vtop * (offroad ? 0.58f : 1.0f);
    /* ---- longitudinal ---- */
    float a = 0;
    if (throttle > 0 && CAR.stall <= 0) a += C->accel * (1.0f - f_clamp(CAR.v / vtop, 0.0f, 1.4f)) * throttle;
    if (brake > 0) {
        if (CAR.v > 0.4f) a -= C->brake * brake;
        else if (CAR.v > -9.0f) a -= 5.5f * brake;          /* reverse */
    }
    a -= 0.7f;                                              /* rolling resistance */
    a -= 0.0016f * CAR.v * f_abs(CAR.v);                    /* aero */
    if (offroad) a -= 3.0f * f_clamp(f_abs(CAR.v) / 8.0f, 0.0f, 1.0f);
    CAR.v += a * dt;
    if (CAR.v < -9.0f) CAR.v = -9.0f;
    /* ---- lateral: nose (hdg) and travel (tr) are separate ---- */
    float vv = f_max(f_abs(CAR.v), 3.0f);
    float amax = C->amax * (offroad ? OFFROAD_AMAX : ROAD_AMAX) * (drift ? 1.30f : 1.0f);
    float kg = drift ? DRIFT_GRIP : (offroad ? OFFROAD_GRIP : ROAD_GRIP);
    float dirn = CAR.v >= 0 ? 1.0f : -1.0f;
    float wmax = f_min(1.9f, amax * 0.9f / vv) * (drift ? 1.28f : 1.0f);
    CAR.hdg += CAR.steer * wmax * dirn * dt;
    float slip = f_wrap(CAR.hdg - CAR.tr);
    if (drift || f_abs(CAR.steer) < 0.5f) CAR.hdg -= (1.0f - f_abs(CAR.steer)) * slip * (drift ? 0.9f : 2.4f) * dt;
    slip = f_wrap(CAR.hdg - CAR.tr);
    float lat = f_clamp(kg * slip * vv, -amax, amax);
    CAR.tr += (lat / vv) * dt;
    CAR.tr = f_wrap(CAR.tr);
    CAR.slip = f_wrap(CAR.hdg - CAR.tr);
    if (f_abs(CAR.v) > 4.0f) CAR.v -= f_abs(f_sin(CAR.slip)) * f_abs(CAR.v) * SLIDE_BLEED * dt;
    CAR.skid = (drift || f_abs(CAR.slip) > 0.22f) ? f_min(1.0f, CAR.skid + dt * 3.0f) : f_max(0.0f, CAR.skid - dt * 2.5f);
    /* ---- move, and take the hit if there is a building in the way ---- */
    float vx = f_sin(CAR.tr) * CAR.v, vz = f_cos(CAR.tr) * CAR.v;
    float nx = CAR.x + vx * dt, nz = CAR.z + vz * dt;
    float impact = 0;
    int hitx = city_hit(nx, CAR.z, CAR_RADIUS), hitz = city_hit(CAR.x, nz, CAR_RADIUS);
    if (!hitx) CAR.x = nx; else impact = f_max(impact, f_abs(vx));
    if (!hitz) CAR.z = nz; else impact = f_max(impact, f_abs(vz));
    if (hitx || hitz) {
        if (impact > WRECK_IMPACT) car_wreck(impact);
        else {
            CAR.v *= 1.0f - f_min(0.75f, impact * 0.05f);
            CAR.tr += (hitx ? (vx > 0 ? -1.0f : 1.0f) : (vz > 0 ? -1.0f : 1.0f)) * 0.10f;
            parts_spark(CAR.x + f_sin(CAR.tr) * 1.6f, 0.8f, CAR.z + f_cos(CAR.tr) * 1.6f, 2, 30, 26, 12);
            if (impact > 1.0f) h_blip(180, 1);
        }
    }
    if (CAR.x < 2.0f) { CAR.x = 2.0f; CAR.v *= 0.8f; }
    if (CAR.z < 2.0f) { CAR.z = 2.0f; CAR.v *= 0.8f; }
    if (CAR.x > CITY_SPAN - 2.0f) { CAR.x = CITY_SPAN - 2.0f; CAR.v *= 0.8f; }
    if (CAR.z > CITY_SPAN - 2.0f) { CAR.z = CITY_SPAN - 2.0f; CAR.v *= 0.8f; }
    /* ---- body roll/pitch for the look of the thing ---- */
    float tgt_roll = -CAR.slip * 0.22f + CAR.steer * 0.045f;
    float tgt_pitch = f_clamp(-a * 0.006f, -0.06f, 0.06f);
    CAR.roll += (tgt_roll - CAR.roll) * f_min(1.0f, dt * 7.0f);
    CAR.pitch += (tgt_pitch - CAR.pitch) * f_min(1.0f, dt * 6.0f);
    CAR.spd = f_abs(CAR.v);
    P_engine = f_clamp(f_abs(CAR.v) / (C->vtop * 0.72f), 0.05f, 1.2f);
    P_thr = throttle;
    if (CAR.skid > 0.5f && f_abs(CAR.v) > 6.0f) parts_smoke(CAR.x - f_sin(CAR.tr) * 2.0f, 0.25f, CAR.z - f_cos(CAR.tr) * 2.0f, 1, 22);
    if (CAR.hp < CAR_SMOKE_HP && (G_ticks & 3) == 0) parts_smoke(CAR.x + f_sin(CAR.hdg) * 1.4f, 1.1f, CAR.z + f_cos(CAR.hdg) * 1.4f, 1, 14);
    if (CAR.hp < 0) CAR.hp = 0;
    if (CAR.hp == 0 && CAR.drivable) {
        CAR.drivable = 0; say("THE CAR IS DEAD. FINISH ON FOOT.", 1);
        if (G_driving) { G_driving = 0; P.x = CAR.x + 2.4f; P.z = CAR.z; P.hdg = CAR.hdg; }
    }
    if (G_pressed & K_EXIT) {
        if (f_abs(CAR.v) < 2.5f) {
            G_driving = 0; P.x = CAR.x + 2.6f; P.z = CAR.z + 1.0f; P.hdg = CAR.hdg;
            if (city_hit(P.x, P.z, P_RADIUS)) { P.x = CAR.x - 2.6f; P.z = CAR.z; }
            P_engine = 0;
            say("CREW: ON FOOT THEN.", 2);
        }
    }
    /* run over the crew that is standing in the road */
    if (CAR.spd > 6.0f) {
        for (int i = 0; i < nen; i++) {
            Enemy *e = &EN[i]; if (e->st == ES_DEAD) continue;
            float dx = e->x - CAR.x, dz = e->z - CAR.z;
            float d2 = dx * dx + dz * dz;
            if (d2 < 5.2f) { enemy_hurt(e, CAR.spd * 0.9f, f_sin(CAR.tr) * 2.0f, f_cos(CAR.tr) * 2.0f); CAR.v *= 0.93f; h_shot(0); }
        }
    }
}

/* ---------------- traffic ---------------- */
static void traffic_place(Traffic *t, int near)
{
    float px = G_driving ? CAR.x : P.x, pz = G_driving ? CAR.z : P.z;
    t->axis = rndi(2);
    t->dir = rndi(2) ? 1 : -1;
    int lane = rndi(CW / BLOCK_PERIOD) * BLOCK_PERIOD;
    t->lane = lane;
    t->v = TRAFFIC_SPEED * (0.8f + rndf2() * 0.5f);
    t->body = rndi(6);
    t->imp = 0;
    if (t->axis == 0) {
        t->x = px + (near ? (rndf2() - 0.5f) * 160.0f : (rndf2() - 0.5f) * 300.0f);
        t->z = (lane + 0.5f) * CELL + (t->dir > 0 ? 2.4f : -2.4f);
        t->hdg = t->dir > 0 ? 1.5707963f : -1.5707963f;
    } else {
        t->z = pz + (near ? (rndf2() - 0.5f) * 160.0f : (rndf2() - 0.5f) * 300.0f);
        t->x = (lane + 0.5f) * CELL + (t->dir > 0 ? -2.4f : 2.4f);
        t->hdg = t->dir > 0 ? 0.0f : 3.1415927f;
    }
    if (t->x < 4 || t->z < 4 || t->x > CITY_SPAN - 4 || t->z > CITY_SPAN - 4) traffic_place(t, 0);
    t->on = 1;
}
static void traffic_update(void)
{
    for (int i = 0; i < TRAFFIC_N; i++) {
        Traffic *t = &TRAF[i];
        if (!t->on) continue;
        float dx = 0, dz = 0;
        if (t->axis == 0) dx = t->dir * t->v * 0.0166f; else dz = t->dir * t->v * 0.0166f;
        t->x += dx; t->z += dz;
        float px = G_driving ? CAR.x : P.x, pz = G_driving ? CAR.z : P.z;
        if (t->x < 2 || t->z < 2 || t->x > CITY_SPAN - 2 || t->z > CITY_SPAN - 2 || f_abs(t->x - px) > 190 || f_abs(t->z - pz) > 190) traffic_place(t, 0);
        /* bump the player's car */
        if (G_driving) {
            float bx = t->x - CAR.x, bz = t->z - CAR.z;
            if (bx * bx + bz * bz < 5.5f) {
                float closing = f_abs(CAR.v) + t->v * 0.4f;
                CAR.x -= f_sin(CAR.tr) * 0.25f; CAR.z -= f_cos(CAR.tr) * 0.25f;
                t->x += f_sin(t->hdg) * 0.5f; t->z += f_cos(t->hdg) * 0.5f;
                CAR.hp -= (int)(closing * 1.4f);
                CAR.v *= 0.7f; t->v *= 0.6f;
                h_shot(1); parts_spark(t->x, 1.0f, t->z, 6, 30, 24, 10);
                if (closing > 12.0f) car_wreck(closing * 0.8f);
            }
        }
    }
}

/* ---------------- jobs ---------------- */
static void start_job(int j)
{
    G_job = j; G_phase = PH_PICKUP; G_clock = (float)JOBS[j].seconds; G_endt = 0; nen = 0; npt = 0; ntr = 0; G_kills = 0;
    memset(EN, 0, sizeof EN); memset(PT, 0, sizeof PT); memset(TR, 0, sizeof TR);
    float x, z;
    /* start on a street corner near the pickup */
    city_spot(JOBS[j].px - BLOCK_PERIOD, JOBS[j].pz, &x, &z);
    P.x = x; P.z = z; P.y = 0; P.hdg = 0.0f; P.ph = 0; P.walk = 0;
    P.hp = P_HP; P.sh = P_SHIELD; P.shdelay = 0; P.shf = 0; P.dead = 0;
    /* the crew brings a better gun each run: pistol, SMG, rifle, shotgun */
    { int load = G_job; if (load >= W_COUNT) load = W_COUNT - 1;
      for (int k = 0; k < W_COUNT; k++) { P.mag[k] = k <= load ? WEAPONS[k].mag : 0; P.res[k] = k <= load ? WEAPONS[k].reserve : 0; }
      P.wep = load; }
    G_press = 0;
    P.reload = 0; P.sprint = 0; P.sprintcd = 0; P.dead = 0; P.hurt = 0;
    /* the car waits at the kerb behind you */
    CAR.hp = CAR_HP; CAR.v = 0; CAR.tr = CAR.hdg = 0.0f; CAR.x = P.x + 5.0f; CAR.z = P.z;
    if (city_hit(CAR.x, CAR.z, CAR_RADIUS + 0.5f)) { CAR.x = P.x - 5.0f; if (city_hit(CAR.x, CAR.z, CAR_RADIUS + 0.5f)) CAR.x = P.x; }
    CAR.stall = 0; CAR.crash = 0; CAR.crash_t = 0; CAR.roll = CAR.pitch = 0; CAR.smoke = 0; CAR.drivable = 1; CAR.skid = 0; CAR.steer = 0; CAR.slip = 0;
    G_driving = 0;
    city_spot(JOBS[j].px, JOBS[j].pz, &MARK_X, &MARK_Z);
    for (int i = 0; i < TRAFFIC_N; i++) traffic_place(&TRAF[i], 1);
    G_seed += 7919u;
    banner(JOBS[j].name);
    say(STORY_RADIO[0], 2);
}
static void job_tick(void)
{
    G_clock -= 0.0166f;
    if (G_clock <= 0) { G_clock = 0; G_mode = M_OVER; G_endt = 0; say("OUT OF TIME.", 1); return; }
    float px = G_driving ? CAR.x : P.x, pz = G_driving ? CAR.z : P.z;
    float dx = MARK_X - px, dz = MARK_Z - pz;
    G_target_dist = f_sqrt(dx * dx + dz * dz);
    if (G_phase == PH_PICKUP) {
        if (G_target_dist < MARKER_PICKUP) {
            G_phase = PH_DROP;
            city_spot(JOBS[G_job].dx, JOBS[G_job].dz, &MARK_X, &MARK_Z);
            say("CREW: WE'RE IN! GO!", 2); h_blip(900, 0); G_shots = 0;
            banner("GET THEM TO THE DROP");
            for (int i = 0; i < 3; i++) spawn_wave();
        }
    } else {
        float spd = G_driving ? CAR.spd : 0.0f;
        if (G_target_dist < MARKER_DROP && (!G_driving || spd < 3.0f)) {
            G_press += 0.0166f;
            if (G_press > RESCUE_TIME) {
                G_press = 0;
                G_score += JOB_BONUS + (int)G_clock * 5;
                G_mode = M_CLEAR; G_endt = 0;
                h_blip(1200, 0);
            }
        } else G_press = 0;
    }
    if (P.dead) { G_mode = M_OVER; G_endt = 0; say("YOU WENT DOWN.", 1); }
    spawn_wave();
}

/* ---------------- one 60 Hz tick ---------------- */
static void tick(void)
{
    G_ticks++;
    if (G_msg_t > 0) G_msg_t--;
    if (G_banner_t > 0) G_banner_t--;
    if (G_mode != M_PLAY) return;
    if (G_driving) car_update(); else player_update();
    traffic_update();
    for (int i = 0; i < nen; i++) enemy_update(&EN[i], i);
    /* effects */
    for (int i = 0; i < 64; i++) if (PT[i].t > 0) {
        PT[i].x += PT[i].vx * 0.0166f; PT[i].y += PT[i].vy * 0.0166f; PT[i].z += PT[i].vz * 0.0166f;
        PT[i].vy -= 9.0f * 0.0166f; if (PT[i].y < 0.05f) { PT[i].y = 0.05f; PT[i].vy = 0; PT[i].vx *= 0.8f; PT[i].vz *= 0.8f; }
        PT[i].t--;
    }
    for (int i = 0; i < 16; i++) if (TR[i].t > 0) TR[i].t--;
    job_tick();
    /* the player's own gun flashes make the car's engine sound a little louder */
    if (!G_driving) { P_engine *= 0.9f; P_thr = 0; }
}

/* ================================================================================
 *  RENDERING
 * ============================================================================== */

static float G_cam_pitch;
static void draw_sky(void)
{
    int hy = WH / 2 + (int)(FOCW * f_sin(G_cam_pitch) / f_cos(G_cam_pitch));
    if (hy < 20) hy = 20;
    if (hy > WH - 4) hy = WH - 4;
    for (int y = 0; y < hy; y++) {
        float t = (float)y / (float)hy; t = t * t;
        int r = (int)(LOOK.sky0[0] + (LOOK.sky1[0] - LOOK.sky0[0]) * t);
        int g = (int)(LOOK.sky0[1] + (LOOK.sky1[1] - LOOK.sky0[1]) * t);
        int b = (int)(LOOK.sky0[2] + (LOOK.sky1[2] - LOOK.sky0[2]) * t);
        u16 c = RGB15(r, g, b);
        for (int x = 0; x < WW; x++) wb[y * WW + x] = c;
    }
    /* the sun sits low over the Bluegrass: one disc plus a soft halo */
    static const int SUNX = 74, SUNY = 44;
    for (int j = -10; j <= 10; j++) for (int i = -10; i <= 10; i++) {
        int x = SUNX + i, y = SUNY + j; if ((unsigned)x >= WW || (unsigned)y >= WH) continue;
        int d2 = i * i + j * j;
        if (d2 <= 36) wb[y * WW + x] = RGB15(31, 28, 16);
        else if (d2 <= 100) { int k = (d2 - 36) / 5; wb[y * WW + x] = RGB15(24 - k / 2, 14 - k / 3, 8); }
    }
    /* the ground below the horizon: one fogged colour per row, so the far end of the city is grass, not a black hole.
     * The street cells are drawn over the near rows afterwards. */
    for (int y = hy; y < WH; y++) {
        float dy = (float)(y - hy) + 0.5f;
        float d = f_min(220.0f, camy * FOCW / (dy > 0.5f ? dy : 0.5f));
        u16 c = shade_col(LOOK.grass[0], LOOK.grass[1], LOOK.grass[2], 1.0f, d);
        for (int x = 0; x < WW; x++) wb[y * WW + x] = c;
    }
    /* far-off hills: a dark band on the horizon, cheap and it gives the city a floor */
    for (int x = 0; x < WW; x++) {
        int h = 2 + (int)(1.6f + 1.4f * f_sin(x * 0.07f) + 0.8f * f_sin(x * 0.031f + 2.0f));
        if (h < 0) h = 0;
        for (int y = hy - h; y < hy; y++) if ((unsigned)y < WH) wb[y * WW + x] = RGB15(8, 9, 14);
    }
}
static u16 ground_colour(int i, int j, float d)
{
    int t = city_cell(i, j);
    int c[3];
    switch (t) {
    case CT_ROAD: c[0] = LOOK.road[0]; c[1] = LOOK.road[1]; c[2] = LOOK.road[2]; break;
    case CT_WALK: { int k = ((i + j) & 1) ? 0 : 1; c[0] = k ? LOOK.walkA[0] : LOOK.walkB[0]; c[1] = k ? LOOK.walkA[1] : LOOK.walkB[1]; c[2] = k ? LOOK.walkA[2] : LOOK.walkB[2]; } break;
    case CT_PARK: c[0] = LOOK.grass[0]; c[1] = LOOK.grass[1]; c[2] = LOOK.grass[2]; break;
    case CT_LOT: c[0] = LOOK.road[0] + 2; c[1] = LOOK.road[1] + 2; c[2] = LOOK.road[2] + 2; break;
    case CT_WATER: c[0] = LOOK.water[0]; c[1] = LOOK.water[1]; c[2] = LOOK.water[2]; break;
    case CT_GRASS: c[0] = LOOK.grass[0]; c[1] = LOOK.grass[1]; c[2] = LOOK.grass[2]; break;
    default: c[0] = LOOK.walkA[0]; c[1] = LOOK.walkA[1]; c[2] = LOOK.walkA[2]; break;
    }
    int k = 100 + (((i * 7 + j * 13) & 3) * 2);
    return shade_col(c[0] * k / 100, c[1] * k / 100, c[2] * k / 100, 1.0f, d);
}
static void draw_ground(void)
{
    float hl = f_sqrt(Fx * Fx + Fz * Fz) + 0.001f, fx = Fx / hl, fz = Fz / hl;
    int ci = cell_i(camx), cj = cell_j(camz);
    g_noz = 1;
    for (int j = cj - 9; j <= cj + 9; j++) for (int i = ci - 9; i <= ci + 9; i++) {
        if (i < 0 || j < 0 || i >= CW || j >= CH) continue;
        float x0 = i * CELL, z0 = j * CELL, x1 = x0 + CELL, z1 = z0 + CELL;
        float cx = x0 + CELL * 0.5f, cz = z0 + CELL * 0.5f;
        float dx = cx - camx, dz = cz - camz;
        float fw = dx * fx + dz * fz;
        float lat = dx * fz - dz * fx;
        if (fw < -CELL) continue;
        if (f_abs(lat) > fw * 0.95f + CELL * 2.0f) continue;
        float d = f_sqrt(dx * dx + dz * dz);
        if (d > 95.0f) continue;
        quad3(v3(x0, 0, z0), v3(x1, 0, z0), v3(x1, 0, z1), v3(x0, 0, z1), ground_colour(i, j, d));
        /* dashed lane markings on the streets */
        if (city_cell(i, j) == CT_ROAD && d < 55.0f) {
            int mi = i % BLOCK_PERIOD, mj = j % BLOCK_PERIOD;
            if ((mi == 0) && ((j & 1) == 0)) quad3(v3(cx - 0.18f, 0.03f, z0 + 1.2f), v3(cx + 0.18f, 0.03f, z0 + 1.2f), v3(cx + 0.18f, 0.03f, z1 - 1.2f), v3(cx - 0.18f, 0.03f, z1 - 1.2f), RGB15(LOOK.lane[0], LOOK.lane[1], LOOK.lane[2]));
            if ((mj == 0) && ((i & 1) == 0)) quad3(v3(x0 + 1.2f, 0.03f, cz - 0.18f), v3(x1 - 1.2f, 0.03f, cz - 0.18f), v3(x1 - 1.2f, 0.03f, cz + 0.18f), v3(x0 + 1.2f, 0.03f, cz + 0.18f), RGB15(LOOK.lane[0], LOOK.lane[1], LOOK.lane[2]));
        }
    }
    g_noz = 0;
}
/* one box with yaw, pitch and roll: the car body, traffic and debris */
static void obox(float cx, float cy, float cz, float yaw, float pitch, float roll, float hx, float hy, float hz, int r, int g, int b)
{
    float cr = f_cos(roll), sr = f_sin(roll), cp = f_cos(pitch), sp = f_sin(pitch), cyw = f_cos(yaw), syw = f_sin(yaw);
    V3 w[8];
    for (int i = 0; i < 8; i++) {
        float lx = (i & 1) ? hx : -hx, ly = (i & 2) ? hy : -hy, lz = (i & 4) ? hz : -hz;
        float x1 = lx * cr - ly * sr, y1 = lx * sr + ly * cr, z1 = lz;
        float y2 = y1 * cp - z1 * sp, z2 = y1 * sp + z1 * cp;
        w[i].x = cx + x1 * cyw + z2 * syw;
        w[i].y = cy + y2;
        w[i].z = cz - x1 * syw + z2 * cyw;
    }
    float d = dist3(cx, cy, cz);
    static const int F[6][4] = { { 4, 5, 7, 6 }, { 0, 2, 3, 1 }, { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 6, 7, 3 }, { 0, 1, 5, 4 } };
    static const float K[6] = { 1.0f, 0.55f, 0.86f, 0.78f, 0.95f, 0.78f };
    for (int f = 0; f < 6; f++) {
        const int *q = F[f];
        quad3(w[q[0]], w[q[1]], w[q[2]], w[q[3]], shade_col(r, g, b, K[f], d));
    }
}
static void draw_buildings(void)
{
    int ci = cell_i(camx), cj = cell_j(camz);
    int bi0 = (ci - 10) / BLOCK_PERIOD, bi1 = (ci + 10) / BLOCK_PERIOD;
    int bj0 = (cj - 10) / BLOCK_PERIOD, bj1 = (cj + 10) / BLOCK_PERIOD;
    for (int bj = bj0; bj <= bj1; bj++) for (int bi = bi0; bi <= bi1; bi++) {
        int i = bi * BLOCK_PERIOD + BLOCK_PERIOD / 2, j = bj * BLOCK_PERIOD + BLOCK_PERIOD / 2;
        if (!city_inside(i, j)) continue;
        if (city_cell(i, j) != CT_BLOCK) continue;
        float h = city_height(i, j);
        if (h <= 0.0f) continue;
        float cx = (bi * BLOCK_PERIOD + (BLOCK_PERIOD + 1) * 0.5f) * CELL;
        float cz = (bj * BLOCK_PERIOD + (BLOCK_PERIOD + 1) * 0.5f) * CELL;
        float half = (BLOCK_PERIOD - 3) * 0.5f * CELL;
        float d = f_sqrt((cx - camx) * (cx - camx) + (cz - camz) * (cz - camz));
        if (d > 118.0f) continue;
        if (d > 3.0f) {
            float hl = f_sqrt(Fx * Fx + Fz * Fz) + 0.001f, fx = Fx / hl, fz = Fz / hl;
            float dx = cx - camx, dz = cz - camz, fw = dx * fx + dz * fz, lat = dx * fz - dz * fx;
            if (fw < -half || f_abs(lat) > fw * 1.0f + half + 4.0f) continue;
        }
        int r, g, b;
        city_wall_colour(i, j, &r, &g, &b);
        /* one box per block: the N64 pays per polygon, so nothing else is drawn for a building */
        abox(cx, h * 0.5f, cz, half, h * 0.5f, half, r, g, b);
    }
}
static void draw_traffic(void)
{
    for (int i = 0; i < TRAFFIC_N; i++) {
        Traffic *t = &TRAF[i]; if (!t->on) continue;
        float d = dist3(t->x, 0.8f, t->z); if (d > 100.0f) continue;
        const int *c = TRAFFIC_BODY[t->body];
        obox(t->x, 0.75f, t->z, t->hdg, 0, 0, 0.95f, 0.55f, 2.2f, c[0], c[1], c[2]);
        if (d < 45.0f) obox(t->x - f_sin(t->hdg) * 0.25f, 1.42f, t->z - f_cos(t->hdg) * 0.25f, t->hdg, 0, 0, 0.85f, 0.38f, 1.15f, c[0] / 2 + 4, c[1] / 2 + 4, c[2] / 2 + 5);
    }
}
static void draw_car(void)
{
    const CarDef *C = &CARS[0];
    if (CAR.hp <= 0 && CAR.spd < 0.1f && !G_driving) { /* still draw it, dead */ }
    float d = dist3(CAR.x, 1.0f, CAR.z);
    if (d > 120.0f) return;
    int r = C->body[0], g = C->body[1], b = C->body[2];
    if (CAR.hit_flash > 0) { CAR.hit_flash--; r = 31; g = 31; b = 31; }
    obox(CAR.x, 0.72f, CAR.z, CAR.hdg, CAR.pitch, CAR.roll, 1.0f, 0.42f, 2.25f, r, g, b);
    obox(CAR.x - f_sin(CAR.hdg) * 0.15f, 1.30f, CAR.z - f_cos(CAR.hdg) * 0.15f, CAR.hdg, CAR.pitch, CAR.roll, 0.86f, 0.34f, 1.15f, C->roof[0], C->roof[1], C->roof[2]);
    /* bonnet and boot stripes in the trim colour, wheels as dark boxes */
    obox(CAR.x + f_sin(CAR.hdg) * 1.75f, 0.98f, CAR.z + f_cos(CAR.hdg) * 1.75f, CAR.hdg, CAR.pitch, CAR.roll, 0.35f, 0.03f, 0.42f, C->trim[0], C->trim[1], C->trim[2]);
    float fx = f_sin(CAR.hdg), fz = f_cos(CAR.hdg), rx = f_cos(CAR.hdg), rz = -f_sin(CAR.hdg);
    if (d < 40.0f) {
        /* headlights and tail lights, only when you can see them */
        obox(CAR.x + fx * 2.2f + rx * 0.62f, 0.82f, CAR.z + fz * 2.2f + rz * 0.62f, CAR.hdg, CAR.pitch, CAR.roll, 0.2f, 0.11f, 0.05f, 31, 29, 20);
        obox(CAR.x + fx * 2.2f - rx * 0.62f, 0.82f, CAR.z + fz * 2.2f - rz * 0.62f, CAR.hdg, CAR.pitch, CAR.roll, 0.2f, 0.11f, 0.05f, 31, 29, 20);
        obox(CAR.x - fx * 2.25f + rx * 0.62f, 0.82f, CAR.z - fz * 2.25f + rz * 0.62f, CAR.hdg, CAR.pitch, CAR.roll, 0.2f, 0.1f, 0.05f, 30, 3, 3);
        obox(CAR.x - fx * 2.25f - rx * 0.62f, 0.82f, CAR.z - fz * 2.25f - rz * 0.62f, CAR.hdg, CAR.pitch, CAR.roll, 0.2f, 0.1f, 0.05f, 30, 3, 3);
    }
    /* a shadow patch keeps it on the ground */
    g_noz = 0;
    quad3(v3(CAR.x - 1.2f, 0.04f, CAR.z - 2.3f), v3(CAR.x + 1.2f, 0.04f, CAR.z - 2.3f), v3(CAR.x + 1.2f, 0.04f, CAR.z + 2.3f), v3(CAR.x - 1.2f, 0.04f, CAR.z + 2.3f), shade_col(4, 4, 6, 1.0f, d));
}
/* a person out of five boxes, the Bmac Goes to War way */
static void draw_person(float x, float y, float z, float yaw, float ph, float walk, const int *body, const int *pants, const int *skin, const int *hair, float s, int pose, float fall, int flash, int gun)
{
    float d = dist3(x, y + 1, z);
    if (d > 78.0f) return;
    int lod = d > 26.0f;
    float sw = f_sin(ph) * 0.85f * walk;
    float oy = y + fall * 0.35f;
    int br = body[0], bg = body[1], bb = body[2];
    if (flash) { br += 13; bg += 13; bb += 13; if (br > 31) br = 31; if (bg > 31) bg = 31; if (bb > 31) bb = 31; }
    for (int sg = -1; sg <= 1; sg += 2) {
        float lp = sg < 0 ? sw : -sw;
        cuboid(x, oy, z, yaw, -fall, sg * 0.17f * s, 0.92f * s, 0, lp, 0, -0.46f * s, 0, 0.12f * s, 0.46f * s, 0.14f * s, pants[0], pants[1], pants[2]);
        if (!lod) cuboid(x, oy, z, yaw, -fall, sg * 0.42f * s, 1.52f * s, 0, -pose * 0.5f, 0, -0.34f * s, 0, 0.09f * s, 0.34f * s, 0.09f * s, br, bg, bb);
    }
    cuboid(x, oy, z, yaw, -fall, 0, 0, 0, 0, 0, 1.24f * s, 0, 0.31f * s, 0.33f * s, 0.17f * s, br, bg, bb);
    cuboid(x, oy, z, yaw, -fall, 0, 0, 0, 0, 0, 1.82f * s, 0, 0.15f * s, 0.16f * s, 0.15f * s, skin[0], skin[1], skin[2]);
    if (!lod) cuboid(x, oy, z, yaw, -fall, 0, 0, 0, 0, 0, 2.0f * s, 0, 0.17f * s, 0.08f * s, 0.17f * s, hair[0], hair[1], hair[2]);
    if (gun) cuboid(x, oy, z, yaw, -fall, 0.16f * s, 1.42f * s, 0.24f * s, 0, 0, 0, 0.36f * s, 0.05f * s, 0.06f * s, 0.34f * s, 5, 5, 6);
    if (!fall) quad3(v3(x - 0.5f, 0.05f, z - 0.5f), v3(x + 0.5f, 0.05f, z - 0.5f), v3(x + 0.5f, 0.05f, z + 0.5f), v3(x - 0.5f, 0.05f, z + 0.5f), shade_col(4, 4, 6, 1.0f, d));
}
static void draw_people(void)
{
    for (int i = 0; i < nen; i++) {
        Enemy *e = &EN[i];
        int flash = e->flash > 0;
        const EType *T = &ETYPES[e->type];
        float pose = e->pose > 0 ? 1.0f : 0.0f;
        draw_person(e->x, e->y, e->z, e->hdg, e->ph, e->walk, T->body, T->pants, T->skin, T->hair, T->scale, (int)pose, e->fall, flash, 1);
    }
}
static void draw_player(void)
{
    if (G_driving) return;
    static const int body[3] = { 20, 4, 6 }, pants[3] = { 8, 8, 12 }, skin[3] = { 24, 18, 13 }, hair[3] = { 3, 2, 2 };
    draw_person(P.x, P.y, P.z, P.hdg, P.ph, P.walk, body, pants, skin, hair, 1.0f, 0, 0, P.hurt > 6, 1);
    if (P.flash > 0) {
        float fx = P.x + f_sin(P.hdg) * 0.75f, fz = P.z + f_cos(P.hdg) * 0.75f;
        quad3(v3(fx, 1.45f, fz), v3(fx + 0.18f, 1.62f, fz), v3(fx + 0.36f, 1.45f, fz), v3(fx + 0.18f, 1.3f, fz), RGB15(31, 27, 10));
    }
}
static void draw_marker(void)
{
    float d = dist3(MARK_X, 0, MARK_Z);
    if (d > 260.0f) return;
    int pulse = (G_ticks / 8) & 1;
    int r = G_phase == PH_PICKUP ? (pulse ? 8 : 14) : (pulse ? 14 : 22);
    int g = G_phase == PH_PICKUP ? (pulse ? 31 : 26) : (pulse ? 26 : 20);
    int b = G_phase == PH_PICKUP ? 12 : 4;
    float R = 2.4f;
    quad3(v3(MARK_X - R, 0.05f, MARK_Z - R), v3(MARK_X + R, 0.05f, MARK_Z - R), v3(MARK_X + R, 0.05f, MARK_Z + R), v3(MARK_X - R, 0.05f, MARK_Z + R), shade_col(r / 2, g / 2, b / 2, 1.0f, d));
    for (int k = 0; k < 4; k++) {
        float px = MARK_X + ((k & 1) ? R : -R), pz = MARK_Z + ((k & 2) ? R : -R);
        abox(px, 1.5f, pz, 0.09f, 1.5f, 0.09f, r, g, b);
    }
    abox(MARK_X, 3.6f, MARK_Z, 0.06f, 3.6f, 0.06f, r, g, b);
    abox(MARK_X, 7.4f, MARK_Z, 0.55f, 0.55f, 0.55f, r, g, b);
}
static void draw_effects(void)
{
    for (int i = 0; i < 16; i++) {
        Tr *t = &TR[i]; if (t->t <= 0) continue;
        CV a = to_cam(t->p0), b = to_cam(t->p1);
        if (a.z < NEARZ || b.z < NEARZ) continue;
        float ax = WW / 2 + a.x * FOCW / a.z, ay = WH / 2 - a.y * FOCW / a.z;
        float bx = WW / 2 + b.x * FOCW / b.z, by = WH / 2 - b.y * FOCW / b.z;
        line2((int)ax, (int)ay, (int)bx, (int)by, RGB15(t->cr, t->cg, t->cb));
    }
    /* particles are single pixels: a box each was 64 polygons for sparks you can barely see */
    for (int i = 0; i < 64; i++) {
        Pt *p = &PT[i]; if (p->t <= 0) continue;
        CV c = to_cam(v3(p->x, p->y, p->z));
        if (c.z < NEARZ || c.z > 80.0f) continue;
        int x = WW / 2 + (int)(c.x * FOCW / c.z), y = WH / 2 - (int)(c.y * FOCW / c.z);
        if ((unsigned)x >= WW || (unsigned)y >= WH) continue;
        wb[y * WW + x] = RGB15(p->r, p->g, p->b);
    }
}
static void draw_world(void)
{
    /* the ground is drawn without a depth test, so its own pixels never write zb: the buffer has to be cleared
     * every frame or last frame's depths hide the whole city (this was a real bug: only the sky and road showed). */
    memset(zb, 0, sizeof zb);
    draw_sky();
    draw_ground();
    draw_buildings();
    draw_traffic();
    draw_car();
    draw_people();
    draw_player();
    draw_marker();
    draw_effects();
    upscale();
}

/* ---------------- camera ---------------- */
static void camera_update(float dt)
{
    static float cyaw, cpit, lx, ly, lz, init;
    float tx = G_driving ? CAR.x : P.x, tz = G_driving ? CAR.z : P.z;
    float hdg = G_driving ? CAR.hdg : P.hdg;
    if (!init) { cyaw = hdg; lx = tx; ly = 2.0f; lz = tz; init = 1; }
    /* smooth follow: track the target, and swing the camera toward the nose when there is one */
    float want_yaw = hdg + (G_driving ? CAR.slip * 0.6f : 0.0f);
    float k = f_min(1.0f, dt * (G_driving ? 4.0f : 9.0f));
    cyaw += f_wrap(want_yaw - cyaw) * k;
    float spd = G_driving ? f_abs(CAR.v) : 0.0f;
    float dist = G_driving ? (CAM_DIST + spd * 0.045f) : (CAM_DIST * 0.72f);
    float height = G_driving ? (CAM_H + spd * 0.02f) : (CAM_H * 0.75f);
    lx += (tx - lx) * f_min(1.0f, dt * 14.0f);
    lz += (tz - lz) * f_min(1.0f, dt * 14.0f);
    ly += ((G_driving ? 1.4f : 1.5f) - ly) * f_min(1.0f, dt * 6.0f);
    float cx = lx - f_sin(cyaw) * dist, cz = lz - f_cos(cyaw) * dist;
    /* do not put the camera inside a building */
    for (int i = 0; i < 6; i++) {
        if (!city_hit(cx, cz, 0.6f)) break;
        cx = lx - f_sin(cyaw) * dist * (1.0f - (i + 1) * 0.14f);
        cz = lz - f_cos(cyaw) * dist * (1.0f - (i + 1) * 0.14f);
        height += 0.35f;
    }
    cpit = G_driving ? -0.055f - spd * 0.0008f : -0.06f;
    G_cam_pitch = cpit;
    cam_set(cx, height, cz, cyaw, cpit);
    (void)camx; (void)camy; (void)camz;
}

/* ---------------- HUD ---------------- */
#define HUD(x, y, s, c, sc) txt(x, y, s, c, sc)
static void hud_bar(int x, int y, int w, int v, int vmax, u16 col, u16 back)
{
    rect(x, y, w, 5, back); if (v < 0) v = 0; if (v > vmax) v = vmax;
    rect(x, y, w * v / vmax, 5, col);
}
static void hud(void)
{
    char b[64];
    u16 white = RGB15(31, 31, 31), dim = RGB15(20, 22, 28), gold = RGB15(31, 29, 8), red = RGB15(31, 6, 4), green = RGB15(10, 31, 12), blue = RGB15(8, 20, 31);
    if (G_driving) {
        /* speedo, gear, rev bar */
        int mph = (int)(f_abs(CAR.v) * 2.2369f);
        dimrect(6, SH - 46, 132, 40);
        snprintf(b, sizeof b, "%d", mph); HUD(14, SH - 40, b, white, 3);
        HUD(14 + (int)strlen(b) * 24 + 4, SH - 26, "MPH", dim, 1);
        int gear = 1 + (int)(f_abs(CAR.v) / 9.0f); if (gear > 5) gear = 5; if (f_abs(CAR.v) < 0.4f) gear = 0;
        snprintf(b, sizeof b, "GEAR %d", gear); HUD(96, SH - 40, b, gold, 1);
        hud_bar(96, SH - 30, 36, (int)(P_engine * 100.0f), 120, P_engine > 1.0f ? red : green, RGB15(2, 2, 3));
        snprintf(b, sizeof b, "CAR %d%%", CAR.hp * 100 / CAR_HP); HUD(96, SH - 20, b, CAR.hp < CAR_SMOKE_HP ? red : dim, 1);
    } else {
        dimrect(6, SH - 46, 132, 40);
        HUD(12, SH - 44, "HEALTH", dim, 1);
        hud_bar(12, SH - 34, 110, P.hp, P_HP, P.hp < 30 ? red : green, RGB15(2, 2, 3));
        HUD(12, SH - 23, "VEST", dim, 1);
        hud_bar(12, SH - 13, 110, P.sh, P_SHIELD, blue, RGB15(2, 2, 3));
    }
    /* weapon + ammo on the right */
    dimrect(SW - 116, SH - 46, 110, 40);
    if (P.wep >= 0) {
        const WeaponDef *w = &WEAPONS[P.wep];
        HUD(SW - 110, SH - 44, w->name, white, 1);
        if (P.reload > 0) HUD(SW - 110, SH - 30, "RELOADING", gold, 1);
        else { snprintf(b, sizeof b, "%d / %d", P.mag[P.wep], P.res[P.wep]); HUD(SW - 110, SH - 30, b, P.mag[P.wep] ? white : red, 2); }
    }
    /* top left: what to do and where you are; top right: the clock and the money. One line each, no overlap. */
    if (G_phase == PH_PICKUP) snprintf(b, sizeof b, "GET THE CREW  %dM", (int)G_target_dist);
    else snprintf(b, sizeof b, "REACH THE DROP  %dM", (int)G_target_dist);
    HUD(8, 6, b, G_phase == PH_PICKUP ? green : gold, 1);
    {
        const char *ew, *ns; city_street_name(G_driving ? CAR.x : P.x, G_driving ? CAR.z : P.z, &ew, &ns);
        snprintf(b, sizeof b, "ON %.16s", ew); HUD(8, 18, b, dim, 1);
        (void)ns;
    }
    snprintf(b, sizeof b, "%.1f", G_clock); HUD(SW - 76, 6, b, G_clock < 20 ? red : white, 2);
    snprintf(b, sizeof b, "$%d", G_score); HUD(SW - 8 - (int)strlen(b) * 8, 26, b, gold, 1);
    /* an arrow pointing at the marker, around the middle of the screen */
    {
        float dx = MARK_X - (G_driving ? CAR.x : P.x), dz = MARK_Z - (G_driving ? CAR.z : P.z);
        float fx = f_sin(G_driving ? CAR.hdg : P.hdg), fz = f_cos(G_driving ? CAR.hdg : P.hdg);
        float fw = dx * fx + dz * fz, lt = dx * fz - dz * fx;
        float ang = f_atan2(lt, fw);
        int cx = SW / 2, cy = 96, R = 26;
        float a = ang - 1.5707963f;
        int ax = cx + (int)(f_cos(a) * R), ay = cy + (int)(f_sin(a) * R);
        line2(cx, cy, ax, ay, G_phase == PH_PICKUP ? green : gold);
        line2(cx, cy, cx + (int)(f_cos(a + 0.35f) * R * 0.6f), cy + (int)(f_sin(a + 0.35f) * R * 0.6f), G_phase == PH_PICKUP ? green : gold);
        line2(cx, cy, cx + (int)(f_cos(a - 0.35f) * R * 0.6f), cy + (int)(f_sin(a - 0.35f) * R * 0.6f), G_phase == PH_PICKUP ? green : gold);
    }
    /* crosshair while on foot */
    if (!G_driving) {
        int cx = SW / 2, cy = SH / 2;
        u16 c = RGB15(31, 31, 31);
        line2(cx - 5, cy, cx - 2, cy, c); line2(cx + 2, cy, cx + 5, cy, c);
        line2(cx, cy - 5, cx, cy - 2, c); line2(cx, cy + 2, cx, cy + 5, c);
    }
    if (G_banner_t > 0 && ((G_banner_t / 6) & 1)) txt_c(SW / 2, 40, G_banner, gold, 2);
    if (G_msg_t > 0) {
        dimrect(SW / 2 - 130, SH - 66, 260, 14);
        txt_c(SW / 2, SH - 62, G_msg, G_msg_col == 1 ? red : G_msg_col == 2 ? green : gold, 1);
    }
}

/* ---------------- screens ---------------- */
static void draw_title(void)
{
    /* live city behind the logo */
    static float demo_t;
    demo_t += 0.004f;
    float x = 45.0f * CELL, z = 45.0f * CELL;
    cam_set(x - f_sin(demo_t) * 26.0f, 12.0f, z - f_cos(demo_t) * 26.0f, demo_t, -0.04f);
    G_cam_pitch = -0.04f;
    memset(zb, 0, sizeof zb);
    draw_sky(); draw_ground(); draw_buildings();
    upscale();
    dimrect(0, 40, SW, 120);
    txt_c(SW / 2, 44, "RICHMOND 64", RGB15(31, 24, 6), 3);
    txt_c(SW / 2, 96, "GETAWAY IN THE BLUEGRASS", RGB15(24, 26, 31), 1);
    txt_c(SW / 2, 112, "FIVE RUNS. ONE CAR. ONE MILE.", RGB15(18, 20, 26), 1);
    if ((G_ticks / 24) & 1) txt_c(SW / 2, 170, "PRESS START", RGB15(31, 31, 31), 2);
    txt_c(SW / 2, 210, "A NOTAREAL GAME", RGB15(18, 20, 26), 1);
#ifdef RICH_KEYS_DEBUG
    { char kb[52]; snprintf(kb, sizeof kb, "M%d K%04X P%04X L%04X N%d MC%d MK%d J%d", G_mode, (unsigned)G_keys, (unsigned)P_prev_keys, RICH_LAST_PRESS, RICH_PRESS_COUNT, RICH_MODE_COUNT, RICH_MK_CALLS, G_job); txt_c(SW / 2, 140, kb, RGB15(31, 31, 31), 1); }
#endif
}
static void draw_story(void)
{
    rect(0, 0, SW, SH, RGB15(3, 4, 10));
    txt_c(SW / 2, 22, "RICHMOND, KENTUCKY", RGB15(31, 24, 6), 2);
    for (int i = 0; STORY_PROLOGUE[i]; i++) {
        if (!STORY_PROLOGUE[i][0]) continue;
        txt_c(SW / 2, 66 + i * 13, STORY_PROLOGUE[i], RGB15(28, 28, 30), 1);
    }
    if ((G_ticks / 20) & 1) txt_c(SW / 2, 210, "PRESS START", RGB15(31, 31, 31), 1);
}
static void draw_clear(void)
{
    char b[64];
    rect(0, 0, SW, SH, RGB15(3, 5, 10));
    txt_c(SW / 2, 40, "RUN COMPLETE", RGB15(31, 24, 6), 3);
    snprintf(b, sizeof b, "JOB %d OF %d", G_job + 1, NJOBS); txt_c(SW / 2, 84, b, RGB15(22, 24, 30), 1);
    snprintf(b, sizeof b, "TIME LEFT  %.1f", G_clock); txt_c(SW / 2, 102, b, RGB15(22, 24, 30), 1);
    snprintf(b, sizeof b, "SCORE  %d", G_score); txt_c(SW / 2, 118, b, RGB15(31, 29, 8), 2);
    txt_c(SW / 2, 160, G_job + 1 < NJOBS ? "A  NEXT RUN" : "A  FINISH", RGB15(28, 30, 31), 1);
}
static void draw_over(void)
{
    char b[64];
    rect(0, 0, SW, SH, RGB15(8, 2, 3));
    txt_c(SW / 2, 44, P.dead ? "YOU WENT DOWN" : "OUT OF TIME", RGB15(31, 8, 6), 3);
    snprintf(b, sizeof b, "RUN %d OF %d", G_job + 1, NJOBS); txt_c(SW / 2, 92, b, RGB15(22, 22, 26), 1);
    snprintf(b, sizeof b, "SCORE  %d", G_score); txt_c(SW / 2, 112, b, RGB15(28, 26, 10), 1);
    txt_c(SW / 2, 150, "A  TRY AGAIN", RGB15(28, 30, 31), 1);
}
static void draw_win(void)
{
    rect(0, 0, SW, SH, RGB15(3, 4, 9));
    txt_c(SW / 2, 26, "THE CITY IS QUIET", RGB15(31, 24, 6), 3);
    for (int i = 0; STORY_ENDING[i]; i++) {
        if (!STORY_ENDING[i][0]) continue;
        txt_c(SW / 2, 70 + i * 13, STORY_ENDING[i], RGB15(28, 28, 30), 1);
    }
    char b[40]; snprintf(b, sizeof b, "FINAL SCORE %d", G_score); txt_c(SW / 2, 190, b, RGB15(31, 29, 8), 2);
    if ((G_ticks / 20) & 1) txt_c(SW / 2, 214, "PRESS START", RGB15(24, 26, 31), 1);
}
static void draw_pause(void)
{
    dimrect(80, 80, 160, 76);
    txt_c(SW / 2, 90, "PAUSED", RGB15(31, 24, 6), 2);
    txt_c(SW / 2, 116, "START  RESUME", RGB15(26, 28, 31), 1);
    txt_c(SW / 2, 130, "A  RESTART RUN", RGB15(26, 28, 31), 1);
}

/* ---------------- front end ---------------- */
static void game_init(void)
{
    rng_s = 0x5211u; G_ticks = 0; G_mode = M_TITLE; G_score = 0; G_job = 0; G_driving = 0;
    FOG_R = LOOK.fog[0]; FOG_G = LOOK.fog[1]; FOG_B = LOOK.fog[2]; FOGK = LOOK.fogk;
    memset(&P, 0, sizeof P); memset(&CAR, 0, sizeof CAR); memset(EN, 0, sizeof EN); memset(PT, 0, sizeof PT); memset(TR, 0, sizeof TR);
    P.hp = P_HP; P.sh = P_SHIELD; P.wep = W_PISTOL; P.mag[W_PISTOL] = WEAPONS[W_PISTOL].mag; P.res[W_PISTOL] = WEAPONS[W_PISTOL].reserve;
    P.x = 45.0f * CELL; P.z = 45.0f * CELL; P.hdg = 0; CAR.x = P.x + 5.0f; CAR.z = P.z; CAR.hp = CAR_HP; CAR.drivable = 1;
    MARK_X = P.x; MARK_Z = P.z; nen = 0;
    for (int i = 0; i < TRAFFIC_N; i++) TRAF[i].on = 0;
}
static void start_run(void)
{
    G_score = 0;
    start_job(0);
    G_mode = M_PLAY;
}
/* menu / screen keys. The host test drives the same function, so a mode change is tested, not hand-waved. */
static void mode_keys(void)
{
#ifdef RICH_KEYS_DEBUG
    RICH_MK_CALLS++;
#endif
    if (G_mode == M_TITLE) { if (G_pressed & (K_START | K_FIRE)) { G_mode = M_STORY; G_ticks = 0; h_blip(880, 0); } }
    else if (G_mode == M_STORY) { if (G_pressed & (K_START | K_FIRE)) { start_run(); h_blip(880, 0); } }
    else if (G_mode == M_PLAY) {
        if (G_pressed & K_START) { G_mode = M_PAUSE; h_blip(620, 0); }
    }
    else if (G_mode == M_PAUSE) {
        if (G_pressed & K_START) G_mode = M_PLAY;
        if (G_pressed & K_FIRE) start_job(G_job), G_mode = M_PLAY;
    }
    else if (G_mode == M_CLEAR) {
        if (G_pressed & (K_START | K_FIRE)) {
            if (G_job + 1 < NJOBS) { start_job(G_job + 1); G_mode = M_PLAY; }
            else { G_mode = M_WIN; G_ticks = 0; }
            h_blip(880, 0);
        }
    }
    else if (G_mode == M_OVER) {
        if (G_pressed & (K_START | K_FIRE)) { start_job(G_job); G_mode = M_PLAY; h_blip(620, 0); }
    }
    else if (G_mode == M_WIN) { if (G_pressed & K_START) { G_mode = M_TITLE; G_ticks = 0; } }
}
static void frame_one(void)
{
    /* get the display buffer first (it waits for vblank), then the pad: reading the pad before the vblank wait
     * sees the state from the frame we are about to draw, which is a frame late on hardware. */
    fb = h_frame();
    /* logic: fixed 60 Hz ticks, however long the last frame took */
    G_keys = h_keys();
    int edge = G_keys & ~P_prev_keys;
    P_prev_keys = G_keys;
    G_pressed = edge;
#ifdef RICH_KEYS_DEBUG
    if (G_pressed) { RICH_LAST_PRESS = (unsigned)G_pressed; RICH_PRESS_COUNT++; }
    if (G_mode != RICH_LAST_MODE) { RICH_LAST_MODE = G_mode; RICH_MODE_COUNT++; }
#endif
    { int steps = h_steps(); for (int i = 0; i < steps; i++) { if (i) G_pressed = 0; tick(); } }
    /* the menus get the frame's edge back: the tick loop clears it after the first tick, and a slow frame runs two or three */
    G_pressed = edge;
    mode_keys();
    /* draw */
    camera_update(0.0166f);
    if (G_mode == M_TITLE) draw_title();
    else if (G_mode == M_STORY) draw_story();
    else if (G_mode == M_CLEAR) draw_clear();
    else if (G_mode == M_OVER) draw_over();
    else if (G_mode == M_WIN) draw_win();
    else {
        draw_world();
        hud();
        if (G_mode == M_PAUSE) draw_pause();
    }
    h_engine(G_driving ? P_engine : 0.0f, P_thr);
    h_present(fb);
}
static void rich_run(void)
{
    game_init();
    for (;;) frame_one();
}
