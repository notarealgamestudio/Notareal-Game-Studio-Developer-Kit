/* NOTAREAL Cruise 64: the race simulation (no graphics, no console code, so a host test can run whole races).
 * Cars live in track space: s = metres along the road, d = metres right of the centre line. Jumps, flips, traffic, rivals, wrecks, checkpoints. */
#ifndef RACE_H
#define RACE_H
#include "crz.h"
#include "scen.h"

enum { EV_WRECK = 8192, EV_CRASH = 1, EV_CHECK = 2, EV_FLIP = 4, EV_NITRO = 8, EV_BUMP = 16, EV_LAND = 32, EV_SCRAPE = 64, EV_PERFECT = 128, EV_GO = 256, EV_TICK = 512, EV_FINISH = 1024, EV_NEAR = 2048, EV_LAUNCH = 4096 };
enum { RS_COUNT, RS_RACE, RS_DONE, RS_TIMEUP };
#define GRAV 24.0f

typedef struct {
    float s, d, v, vd, y, vy, yaw, pitch, roll, flip_p, flip_r, nitro, crash_t, inv_t, skid, steer_vis, lap_dist;
    float th, slip, vd_last, scrape;                   /* th: direction of travel relative to the road (rad); yaw: where the nose points; slip = yaw - th */
    u8 car, color, human, air, finished, crashed, brake_light, nitro_on; int finish_order; float finish_time;
    float gy_prev;                      /* previous road vertical speed, for crest launches */
    int flips;
    u8 wreck; float spin, stall, impact, wdir;   /* wreck: crashed into something solid (spin out, then recover on the spot); stall: seconds the engine is dead after a wreck */
} Racer;
typedef struct { float s, d, v; u8 kind, color; float len, wid; } Traffic;
typedef struct { float steer, accel, brake, nitro, drift, flip_p, flip_r; } Drive;

typedef struct {
    const CrGame *G; const CrStage *st; Track *T;
    Racer r[CR_RACERS]; Traffic tr[CR_TRAFFIC]; int ntr;
    int state; float t_state, time_left, elapsed; int next_check; int nfinished;
    unsigned events; unsigned rng;
    float score; int trick_pts; char msg[40]; float msg_t; int place; float stunt_t;
    int difficulty;
} Race;

static unsigned race_rnd(Race *R) { R->rng ^= R->rng << 13; R->rng ^= R->rng >> 17; R->rng ^= R->rng << 5; return R->rng; }
static float race_rf(Race *R) { return (race_rnd(R) & 0xffff) / 65535.0f; }
static float fclampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static void race_msg(Race *R, const char *m, float t) { strncpy(R->msg, m, 39); R->msg[39] = 0; R->msg_t = t; }

static float car_vtop(const CrCar *c) { return c->top * 2.0f * 0.447f; }
static float lane_x(const Race *R, int lane) { float w = R->st->width; return (lane - 1.5f) * (w * 0.5f - 1.0f) * 0.62f; }  /* four lanes */

static float race_progress(const Race *R, int i) { return R->r[i].finished ? 1e6f - R->r[i].finish_order * 10.0f : R->r[i].s; }
static int race_rank(const Race *R, int i) { int rk = 1; float p = race_progress(R, i); for (int k = 0; k < CR_RACERS; k++) if (k != i && race_progress(R, k) > p) rk++; return rk; }

static void race_init(Race *R, const CrGame *G, Track *T, int stage, int playerCar, int color, int difficulty, unsigned seed) {
    memset(R, 0, sizeof *R); R->G = G; R->st = &G->stages[stage]; R->T = T; R->rng = seed ? seed : 1; R->difficulty = difficulty;
    track_build(T, R->st);
    const CrStage *st = R->st;
    int pcar = playerCar; int pos = 5; /* the player starts in the middle of the pack */
    for (int i = 0; i < CR_RACERS; i++) {
        Racer *r = &R->r[i]; int row = i / 2, col = i & 1;
        r->s = (CR_LEADIN * CR_DS - 6.0f) - row * 9.0f; if (r->s < 4) r->s = 4; r->d = (col ? 1.0f : -1.0f) * (st->width * 0.22f);
        if (i == pos) { r->human = 1; r->car = (u8)pcar; r->color = (u8)color; }
        else { int k = i; r->car = (u8)((k == 0 ? st->rival : (st->rival + k * 3 + (st->seed & 7)) % G->ncars)); r->color = (u8)((i + st->seed) & 3); }
        r->nitro = 1.0f; r->finish_order = 0; r->gy_prev = 0; r->y = 0;
    }
    /* the grid sits at the start straight; row 0 is the front */
    R->state = RS_COUNT; R->t_state = 3.2f; R->time_left = (float)st->time0 * (difficulty == 0 ? 1.2f : difficulty == 2 ? 0.92f : 1.0f);
    R->next_check = 0;
    /* traffic: spread over the road, none on the grid */
    int dens = st->traffic; R->ntr = dens * 26 / 9; if (R->ntr > CR_TRAFFIC) R->ntr = CR_TRAFFIC;
    for (int i = 0; i < R->ntr; i++) {
        Traffic *t = &R->tr[i]; t->s = 140.0f + race_rf(R) * (T->length - 200.0f); t->d = lane_x(R, (int)(race_rnd(R) & 3)); t->v = 22.0f + race_rf(R) * 18.0f;
        t->kind = (u8)(race_rnd(R) % 4); t->color = (u8)(race_rnd(R) & 7); t->len = t->kind == 2 ? 7.5f : 4.4f; t->wid = t->kind == 2 ? 2.3f : 1.9f;
    }
}

static void racer_crash(Race *R, Racer *r) {          /* falls, bad landings, AI wrecks: the car is put back on the road afterwards */
    if (r->crashed || r->inv_t > 0) return;
    r->crashed = 1; r->wreck = 0; r->crash_t = 2.0f; r->nitro_on = 0;
    if (r->human) { R->events |= EV_CRASH; race_msg(R, "WRECKED!", 1.6f); }
}
/* the player hit something solid (rock face, wall, tree, lamp, traffic) hard enough to wreck: the car spins and tumbles where it hit, loses
 * most of its speed, then the engine is dead for a moment and you must steer and drive it back onto the road.  impact = closing speed (m/s). */
static void racer_wreck(Race *R, Racer *r, float impact, float away, int head) {      /* away = +1/-1: the side of the road that is clear of what you hit */
    if (r->crashed || r->inv_t > 0) return;
    r->crashed = 1; r->wreck = 1; r->nitro_on = 0; r->impact = impact; r->crash_t = fclampf(0.9f + impact * 0.05f, 1.2f, 2.4f);
    r->wdir = away >= 0 ? 1.0f : -1.0f; r->spin = r->wdir * fclampf(3.0f + impact * 0.18f, 3.5f, 8.0f);
    r->vd = r->wdir * fminf(impact * 0.25f, 6.0f);                                                    /* thrown clear of the obstacle */
    r->v *= head ? 0.08f : 0.45f; r->th = 0;                                                          /* head-on: the car stops dead against the obstacle */
    if (r->human) { R->events |= EV_CRASH | EV_WRECK; race_msg(R, impact > 22.0f ? "TOTALED!" : "WRECKED!", 1.6f); }
}

/* one physics step for any racer; `in` is the human's input or the AI's decision */
static void racer_step(Race *R, Racer *r, const Drive *in, float dt) {
    const Track *T = R->T; const CrCar *C = &R->G->cars[r->car];
    float vtop = car_vtop(C), w, curve, slope; int flags, scen;
    track_at(T, r->s, 0, 0, 0, 0, &curve, &slope, &w, &flags, &scen);
    if (r->crashed) {
        r->crash_t -= dt;
        if (r->wreck) {                        /* tumbling: keeps sliding, spinning and rolling, friction eats the speed */
            r->v *= (1.0f - 1.6f * dt); r->vd *= (1.0f - 1.2f * dt); r->spin *= (1.0f - 0.9f * dt);
            r->yaw += r->spin * dt; r->roll += r->spin * 0.9f * dt * (r->impact > 14.0f ? 1.0f : 0.0f); r->pitch += 2.2f * dt * (r->impact > 22.0f ? 1.0f : 0.0f);
            r->s += r->v * dt; r->d += r->vd * dt; r->y = fmaxf(0.0f, 0.5f * sinf(fclampf(r->crash_t, 0, 1.0f) * 3.14f)) * fminf(1.0f, r->impact / 20.0f);
            if (R->st && (R->T->p[(int)(r->s / CR_DS) < 0 ? 0 : (int)(r->s / CR_DS)].flags & (F_WALLS | F_TUNNEL | F_BRIDGE))) { float hw = w * 0.5f + 0.4f; if (r->d > hw) { r->d = hw; r->vd = 0; } if (r->d < -hw) { r->d = -hw; r->vd = 0; } }
            if (r->crash_t <= 0) {              /* stopped: nose points off to one side, engine stalled, no control until it restarts */
                r->crashed = 0; r->wreck = 0; r->inv_t = 0.9f; r->stall = (0.9f + r->impact * 0.015f) * R->st->stallPct * 0.01f; r->v *= 0.3f; r->vd = 0; r->roll = r->pitch = r->flip_p = r->flip_r = 0; r->y = 0; r->vy = 0; r->air = 0; r->th = 0; r->slip = 0; r->vd_last = 0;
                float a = fmodf(r->yaw, 6.2832f); if (a > 3.1416f) a -= 6.2832f; if (a < -3.1416f) a += 6.2832f; r->yaw = r->wdir * fclampf(fabsf(a), 0.45f, 0.95f);       /* the nose points toward the clear side: steer and drive off */
                if (r->human) race_msg(R, "RECOVER - HOLD A", 2.2f);
            }
            return;
        }
        r->v *= (1.0f - 1.9f * dt); r->vd *= (1.0f - 1.5f * dt);
        r->roll += 7.0f * dt * (r->steer_vis >= 0 ? 1.0f : -1.0f); r->pitch += 4.0f * dt;
        r->s += r->v * dt; r->d += r->vd * dt; r->y = fmaxf(0.0f, 0.9f * sinf(fclampf(r->crash_t, 0, 2.0f) * 3.14f * 0.5f));
        if (r->crash_t <= 0) {      /* respawn on the road */
            r->crashed = 0; r->inv_t = 1.8f; r->v = 6.0f; r->vd = 0; r->roll = r->pitch = r->flip_p = r->flip_r = 0; r->y = 0; r->vy = 0; r->air = 0; r->yaw = r->th = r->slip = 0;
            float best = 0, bd = 1e9f; for (int l = 0; l < 4; l++) { float ld = lane_x(R, l), m = 0; for (int i = 0; i < R->ntr; i++) if (fabsf(R->tr[i].s - r->s) < 14 && fabsf(R->tr[i].d - ld) < 2.5f) m = 1; if (!m && fabsf(ld - r->d) < bd) { bd = fabsf(ld - r->d); best = ld; } }
            r->d = best; r->s = r->s + 3.0f;
        }
        return;
    }
    if (r->inv_t > 0) r->inv_t -= dt;
    if (r->stall > 0) r->stall -= dt;
    float half = w * 0.5f;
    /* ---- longitudinal ---- */
    float acc = 5.0f + C->accel * 0.14f, topn = vtop;
    r->nitro_on = 0;
    if (in->nitro > 0.5f && r->nitro > 0.02f && !r->air) { r->nitro_on = 1; r->nitro -= 0.3f * dt; topn = vtop * 1.22f; acc *= 1.9f; if (r->human) R->events |= EV_NITRO; }
    float a = 0;
    if (in->accel > 0.1f && r->stall <= 0) a = acc * (1.0f - fclampf(r->v / topn, 0, 1.2f)) * in->accel;      /* a stalled engine gives nothing */
    r->brake_light = in->brake > 0.1f;
    if (in->brake > 0.1f) a -= (18.0f + C->grip * 0.12f) * in->brake;
    a -= 0.00005f * r->v * r->v * 2.0f;                                     /* aero drag */
    a -= slope * GRAV * 0.7f * (r->air ? 0.0f : 1.0f);                       /* climbing slows, descending speeds */
    int off = fabsf(r->d) > half;
    if (off && !r->air) { float lim = vtop * 0.42f; if (r->v > lim) a -= 20.0f; }
    if (r->v > topn) a -= 12.0f;
    r->v += a * dt; if (r->v < 0) r->v = 0;
    /* ---- lateral: a heading model, not a sideways slider ----------------------------------------------------------------------
     * yaw = where the nose points relative to the road, th = where the car is actually travelling relative to the road.
     * Steering sets the yaw rate (full lock turns fast when slow and gently when fast, capped by the tyres' lateral grip amax);
     * the road itself rotates under the car at curve*v; the tyres drag the travel direction toward the nose (grip kg), and when the
     * grip demand tops amax the car understeers/slides (th lags yaw, speed bleeds). Drift lowers kg and lets the nose swing round.
     * Sideways speed is v*sin(th), so turning is a real rotation at every speed. */
    float wet = (R->st->weather == WX_RAIN || R->st->weather == WX_STORM) ? 0.82f : (R->st->weather == WX_SNOW ? 0.72f : 1.0f);
    int drifting = in->drift > 0.5f && r->v > 18.0f && !r->air;
    int offroad = off && !r->air;
    float amax = (20.0f + C->grip * 0.16f) * wet * (C->weight > 70 ? 0.95f : 1.0f); if (drifting) amax *= 1.30f; if (offroad) amax *= 0.7f;
    float kg = (drifting ? 1.7f : offroad ? 3.2f : 7.5f) * (wet > 0.9f ? 1.0f : 0.8f);
    float vv = fmaxf(r->v, 3.0f);
    r->steer_vis = r->steer_vis + (in->steer - r->steer_vis) * fminf(1.0f, dt * (drifting ? 7.0f : 10.0f));
    if (r->air) { r->th += (0.0f - r->th) * fminf(1.0f, dt * 0.2f); r->yaw += (0.0f - r->yaw) * fminf(1.0f, dt * 0.6f); r->vd = r->v * sinf(r->th); }
    else {
        if (fabsf(r->vd - r->vd_last) > 0.01f) r->th = atan2f(r->vd, fmaxf(r->v, 1.0f));    /* a collision or respawn edited vd: take it back as an angle */
        float wmax = fminf(1.7f, amax * 0.9f / vv) * (drifting ? 1.25f : 1.0f);
        float omega = r->steer_vis * wmax * fclampf(r->v / 6.0f, 0.0f, 1.0f);
        float align = (1.0f - fabsf(r->steer_vis)) * (drifting ? 0.5f : 1.4f);                 /* the nose settles back toward the road */
        r->yaw += (omega - curve * r->v - align * r->yaw) * dt;
        r->yaw = fclampf(r->yaw, -1.0f, 1.0f);
        float lat = kg * (r->yaw - r->th) * vv; lat = fclampf(lat, -amax, amax);               /* tyre force, capped by grip */
        r->th += (lat / vv - curve * r->v) * dt;
        r->th = fclampf(r->th, -1.2f, 1.2f);
        r->slip = r->yaw - r->th;
        r->vd = r->v * sinf(r->th);
        float skidamt = fabsf(r->slip);
        r->skid = (drifting || skidamt > 0.22f) ? fminf(1.0f, r->skid + dt * 3.0f) : fmaxf(0.0f, r->skid - dt * 2.5f);
        if (r->v > 5) { r->v -= fabsf(sinf(r->slip)) * r->v * (drifting ? 0.5f : 1.6f) * dt; if (r->v < 0) r->v = 0; }   /* sliding bleeds speed */
    }
    r->s += r->v * dt * cosf(r->th); r->d += r->vd * dt;
    r->vd = r->v * sinf(r->th); r->vd_last = r->vd;
    if (r->scrape > 0) r->scrape -= dt;
    /* ---- walls, cliff faces, water edges and solid scenery ----
     * hard edges (barriers, tunnel and bridge walls, rock faces) wreck the player when hit steeply or fast; shallow hits scrape along them.
     * The edge of a cliff-over-water stretch drops the car into the water (put back on the road).  Trees, rocks, lamps, signs and buildings
     * come from the same generator the renderer draws (scen.h), so everything you can see at the roadside is really there.
     * Every other roadside (sparse trees, billboards, buildings, lamps) is an edge too: a two metre grass shoulder, then a bank the car
     * cannot drive through. Before this the car could leave the road by 15 m on those stretches and drive through the hills and the sea
     * with no crash and no way back, because only rock faces and water had a boundary.
     * A rock face is geometry and the water edge is a hole in the world, so both bound the car on every stage: the stage's `solid` rule
     * only decides whether the roadside PROPS collide. There is no roadside width left that the car can drive down. */
    {   int ip = (int)(r->s / CR_DS); if (ip < 0) ip = 0; if (ip > T->n - 2) ip = T->n - 2; const TrSample *sm = &T->p[ip]; float wp = R->st->wreckPct * 0.01f;
        int hardw = (flags & (F_WALLS | F_TUNNEL | F_BRIDGE)) != 0;
        for (int sd = -1; sd <= 1; sd += 2) {
            int sc = sd < 0 ? (sm->scen & 15) : (sm->scen >> 4); float wl = half + 2.0f; int hard = 0, fall = 0, verge = 0;
            if (hardw) { wl = half + ((flags & F_BRIDGE) ? 0.3f : 0.4f); hard = 1; }
            else if (sc == 4) { wl = half + 1.1f; hard = 1; }          /* a rock face is geometry, not a prop: solid whatever the stage's scenery rule says */
            else if (sc == 5) { wl = half + 2.8f; fall = 1; }          /* shoulder, then the drop to the water: splash and respawn */
            else { wl = half + 2.0f; hard = 1; verge = 1; }            /* any other roadside: grass shoulder, then a bank */
            float beyond = sd * r->d;
            if (beyond <= wl) continue;
            if (fall) { if (r->human && !r->air) { racer_crash(R, r); if (r->crashed) race_msg(R, "SPLASH!", 1.6f); } else r->d = sd * wl; continue; }
            float closing = sd * r->vd; r->d = sd * wl;
            if (hard && r->human && R->st->wreckPct && (closing * wp > 9.5f || (r->v > 24.0f && closing * wp > 7.0f))) {
                racer_wreck(R, r, fmaxf(closing * 1.4f, closing + r->v * 0.12f), -(float)sd, 0);
                if (verge && r->crashed) race_msg(R, "OFF THE TRACK!", 1.6f);       /* nothing but grass out there: wreck, then recover on the road */
                continue;
            }
            if (closing > 0) { r->vd = -r->vd * 0.35f; r->yaw *= 0.5f; r->th = -r->th * 0.35f; }
            r->v *= (1.0f - 0.9f * dt * 6.0f); r->scrape = 0.3f; R->events |= r->human ? EV_SCRAPE : 0;
        }
        if (r->human && R->st->solid && !r->air && r->v > 0.5f) {
            unsigned seed = R->st->seed * 7u + 3u;
            for (int i = ip - 1; i <= ip + 2; i++) { if (i < 0 || i >= T->n) continue;
                for (int sd = -1; sd <= 1; sd += 2) { ScObj ob[6]; int no = scen_objs(&T->p[i], i, sd, R->st->theme, seed, ob);
                    for (int k = 0; k < no; k++) {
                        float rad = sp_radius(ob[k].sp, ob[k].scale); if (rad <= 0.0f) continue;
                        float ds = r->s - ob[k].s, dd = r->d - ob[k].d, px = rad + 2.0f - fabsf(ds), py = rad + 0.95f - fabsf(dd);
                        if (px <= 0 || py <= 0) continue;
                        float closing = px < py ? r->v * cosf(r->th) : fabsf(r->vd);      /* speed into the face you actually hit: head-on = forward speed, side-swipe = sideways speed */
                        if (R->st->wreckPct && closing * wp > 9.0f) racer_wreck(R, r, closing, dd >= 0 ? 1.0f : -1.0f, px < py);
                        else { r->v *= 0.5f; R->events |= r->human ? EV_BUMP : 0; }
                        if (px < py) { r->s += ds >= 0 ? px + 0.05f : -(px + 0.05f); } else { r->d += dd >= 0 ? py + 0.05f : -(py + 0.05f); r->vd = dd >= 0 ? fabsf(r->vd) * 0.3f : -fabsf(r->vd) * 0.3f; }
                    } } }
        }
    }
    /* ---- vertical: crests and ramps launch the car, flips score ---- */
    float gy = track_y(T, r->s), gyv = slope * r->v;
    int gap = (flags & F_GAP) != 0;
    if (!r->air) {
        r->y = 0; float drop = r->gy_prev - gyv;
        if ((drop > GRAV * dt * 2.2f && r->v > 28.0f) || gap) {
            r->air = 1; r->vy = r->gy_prev * (gap ? 1.0f : 1.0f); r->y = 0; r->flip_p = r->flip_r = 0; r->flips = 0; if (r->human) { R->events |= EV_LAUNCH; R->stunt_t = 0; }
        }
        r->gy_prev = gyv; r->pitch += ((-atanf(slope)) - r->pitch) * fminf(1.0f, dt * 8.0f); r->roll *= (1.0f - fminf(1.0f, dt * 8.0f));
    }
    if (r->air) {
        r->vy -= GRAV * dt; r->y += r->vy * dt; r->gy_prev = gyv;
        float wy = r->y;                        /* height above the road surface under the car */
        if (r->human) { r->flip_p += in->flip_p * 6.0f * dt; r->flip_r += in->flip_r * 7.0f * dt; r->pitch = r->flip_p; r->roll = r->flip_r; R->stunt_t += dt; }
        else { r->pitch += (-atanf(slope) - r->pitch) * fminf(1.0f, dt * 3.0f); }
        r->flips = (int)(fabsf(r->flip_p) / 6.2832f + 0.35f) + (int)(fabsf(r->flip_r) / 6.2832f + 0.35f);
        if (wy <= 0 && !gap) {                  /* touchdown */
            r->air = 0; float pa = fmodf(fabsf(r->flip_p), 6.2832f), ra = fmodf(fabsf(r->flip_r), 6.2832f);
            if (pa > 3.1416f) pa = 6.2832f - pa; if (ra > 3.1416f) ra = 6.2832f - ra;
            int ok = pa < 0.95f && ra < 0.95f;
            if (r->human) {
                R->events |= EV_LAND;
                if (!ok && (fabsf(r->flip_p) > 0.9f || fabsf(r->flip_r) > 0.9f)) racer_crash(R, r);
                else if (r->flips > 0) { int pts = r->flips * 500 + (r->flips > 1 ? 500 : 0); R->score += pts; R->trick_pts = pts; R->time_left += r->flips * 1.5f; r->nitro = fminf(1.0f, r->nitro + 0.25f * r->flips); R->events |= EV_PERFECT; char b[40]; strcpy(b, r->flips > 1 ? "DOUBLE FLIP! +3 SEC" : "FLIP! +1.5 SEC"); race_msg(R, b, 1.8f); }
            }
            r->y = 0; r->vy = 0; r->flip_p = r->flip_r = 0; r->pitch = 0; r->roll = 0; r->gy_prev = gyv;
            if (!ok && !r->human && r->v > 10) r->v *= 0.8f;
        } else if (wy < -9.0f) {                /* fell down a gap */
            if (!r->crashed) { racer_crash(R, r); if (!r->human) { r->crashed = 1; r->crash_t = 1.5f; } }
            r->air = 0; r->y = 0; r->vy = 0;
        }
    }
    (void)gy;
}

/* ---- AI ---- */
static void ai_drive(Race *R, int i, Drive *out, float dt) {
    Racer *r = &R->r[i]; const CrCar *C = &R->G->cars[r->car]; const CrStage *st = R->st; const Track *T = R->T;
    float vtop = car_vtop(C), human_s = 0; for (int k = 0; k < CR_RACERS; k++) if (R->r[k].human) human_s = R->r[k].s;
    float skill = st->rivalSpeed * 0.01f * (i == 0 ? 1.06f : 0.9f - 0.012f * i) + (R->difficulty - 1) * 0.05f;
    float rub = 0; if (r->s < human_s - 60) rub = 0.07f; else if (r->s > human_s + 160) rub = -0.10f; else if (r->s > human_s + 80) rub = -0.04f;
    float vt = vtop * (skill + rub);
    /* look ahead for corners */
    float curve, w; track_at(T, r->s + r->v * 0.8f, 0, 0, 0, 0, &curve, 0, &w, 0, 0);
    float corner = fabsf(curve); float vc = corner > 0.0004f ? sqrtf((20.0f + C->grip * 0.16f) * 0.78f / corner) : 999.0f; if (vt > vc) vt = vc;
    /* pick a lane away from slow cars ahead */
    float target = lane_x(R, (i * 3 + st->seed) & 3); float best = 1e9f;
    for (int l = 0; l < 4; l++) {
        float ld = lane_x(R, l), pen = fabsf(ld - r->d) * 0.6f;
        for (int k = 0; k < R->ntr; k++) { float ds = R->tr[k].s - r->s; if (ds > -6 && ds < 55 && fabsf(R->tr[k].d - ld) < 2.4f) pen += 80.0f - ds; }
        for (int k = 0; k < CR_RACERS; k++) if (k != i) { float ds = R->r[k].s - r->s; if (ds > -6 && ds < 30 && fabsf(R->r[k].d - ld) < 2.4f) pen += 40.0f - ds; }
        if (pen < best) { best = pen; target = ld; }
    }
    /* heading controller: aim the travel direction at the lane, hold the nose against the road's turn, keep the tyres inside grip */
    float amaxa = (20.0f + C->grip * 0.16f) * (C->weight > 70 ? 0.95f : 1.0f) * ((st->weather == WX_RAIN || st->weather == WX_STORM) ? 0.82f : (st->weather == WX_SNOW ? 0.72f : 1.0f));
    float vva = fmaxf(r->v, 3.0f), wmaxa = fminf(1.7f, amaxa * 0.9f / vva) * fclampf(r->v / 6.0f, 0.15f, 1.0f);
    float cnow; track_at(T, r->s, 0, 0, 0, 0, &cnow, 0, 0, 0, 0);
    float th_des = fclampf((target - r->d) * 1.1f / vva, -0.35f, 0.35f);
    float steer = (cnow * r->v + 1.4f * r->yaw + 5.0f * (th_des - r->yaw) - 1.2f * (r->th - th_des)) / wmaxa;
    out->steer = fclampf(steer, -1, 1); out->drift = 0; out->flip_p = out->flip_r = 0;
    out->accel = r->v < vt ? 1.0f : 0.0f; out->brake = r->v > vt * 1.12f ? 0.6f : 0.0f;
    out->nitro = (r->nitro > 0.2f && r->v > vtop * 0.8f && (race_rnd(R) & 255) < 3) ? 1.0f : 0.0f;
    (void)dt;
}

static void race_collide(Race *R) {
    for (int i = 0; i < CR_RACERS; i++) {
        Racer *a = &R->r[i]; if (a->crashed || a->inv_t > 0 || a->air || a->finished) continue;
        for (int k = 0; k < R->ntr; k++) {
            Traffic *t = &R->tr[k]; float ds = t->s - a->s, dd = t->d - a->d;
            if (fabsf(ds) < (t->len + 4.4f) * 0.5f && fabsf(dd) < (t->wid + 1.9f) * 0.5f) {
                float rv = a->v - t->v;
                if (ds > 0 && rv > 9.0f) { if (a->human) racer_wreck(R, a, rv, dd > 0 ? -1.0f : 1.0f, 1); else racer_crash(R, a); t->v *= 1.15f; }
                else { a->v = fminf(a->v, t->v * 0.95f); a->vd += (dd > 0 ? -2.5f : 2.5f); if (a->human) R->events |= EV_BUMP; }
            } else if (a->human && fabsf(ds) < 6.0f && fabsf(dd) < 2.6f && fabsf(dd) >= (t->wid + 1.9f) * 0.5f && a->v - t->v > 15.0f && ds < 2.0f && ds > -2.0f) { R->events |= EV_NEAR; a->nitro = fminf(1.0f, a->nitro + 0.004f); }
        }
        for (int k = i + 1; k < CR_RACERS; k++) {
            Racer *b = &R->r[k]; if (b->crashed || b->inv_t > 0 || b->air || b->finished) continue;
            float ds = b->s - a->s, dd = b->d - a->d;
            if (fabsf(ds) < 4.2f && fabsf(dd) < 1.9f) {
                float tmp = a->vd; a->vd = b->vd * 0.5f + (dd > 0 ? -2.0f : 2.0f); b->vd = tmp * 0.5f + (dd > 0 ? 2.0f : -2.0f);
                if (fabsf(ds) > 1.5f) { if (ds > 0) a->v *= 0.97f; else b->v *= 0.97f; }
                if (a->human || b->human) R->events |= EV_BUMP;
            }
        }
    }
}

static void race_step(Race *R, const Drive *human_in, float dt) {
    const Track *T = R->T; R->events = 0;
    if (R->msg_t > 0) R->msg_t -= dt;
    if (R->state == RS_COUNT) {
        int before = (int)ceilf(R->t_state); R->t_state -= dt; int after = (int)ceilf(R->t_state);
        if (after != before && after >= 0) R->events |= EV_TICK;
        if (R->t_state <= 0) { R->state = RS_RACE; R->events |= EV_GO; race_msg(R, "GO!", 1.2f); }
        /* nobody rolls forward: keep wheels still, but the engines can rev (input carried through is ignored) */
        for (int i = 0; i < CR_RACERS; i++) { R->r[i].v = 0; }
        return;
    }
    if (R->state == RS_RACE) {
        R->elapsed += dt; R->time_left -= dt; if (R->time_left <= 0) { R->time_left = 0; R->state = RS_TIMEUP; race_msg(R, "TIME UP", 3.0f); }
    } else R->t_state += dt;
    for (int i = 0; i < CR_RACERS; i++) {
        Racer *r = &R->r[i]; Drive d; memset(&d, 0, sizeof d);
        if (r->finished && r->human) { d.accel = 0; d.brake = 0.7f; }
        else if (r->human) d = *human_in; else ai_drive(R, i, &d, dt);
        if (R->state == RS_TIMEUP && r->human) { d.accel = 0; d.brake = 0.5f; }
        racer_step(R, r, &d, dt);
        float line = (float)(T->finish - 0) * CR_DS;
        if (!r->finished && r->s >= line) {
            r->finished = 1; r->finish_order = ++R->nfinished; r->finish_time = R->elapsed;
            if (r->human) { R->place = r->finish_order; R->events |= EV_FINISH; R->state = RS_DONE; R->t_state = 0; }
        }
    }
    /* traffic */
    for (int k = 0; k < R->ntr; k++) {
        Traffic *t = &R->tr[k]; t->s += t->v * dt;
        float hs = 0; for (int i = 0; i < CR_RACERS; i++) if (R->r[i].human) hs = R->r[i].s;
        if (t->s < hs - 160.0f) { float ns = hs + 380.0f + race_rf(R) * 320.0f; if (ns < T->length + 80) { t->s = ns; t->d = lane_x(R, (int)(race_rnd(R) & 3)); t->v = 22.0f + race_rf(R) * 18.0f; t->kind = (u8)(race_rnd(R) % 4); t->color = (u8)(race_rnd(R) & 7); t->len = t->kind == 2 ? 7.5f : 4.4f; t->wid = t->kind == 2 ? 2.3f : 1.9f; } else t->s = 1e6f; }
    }
    if (R->state == RS_RACE) race_collide(R);
    /* checkpoints */
    for (int i = 0; i < CR_RACERS; i++) if (R->r[i].human && R->state == RS_RACE && R->next_check < T->ncheck && R->r[i].s >= T->check[R->next_check] * CR_DS) {
        float add = R->st->timeCheck * (R->difficulty == 0 ? 1.15f : R->difficulty == 2 ? 0.9f : 1.0f); R->time_left += add; R->next_check++; R->events |= EV_CHECK;
        char b[40]; snprintf(b, sizeof b, "CHECKPOINT +%d SEC", (int)(add + 0.5f)); race_msg(R, b, 2.0f);
    }
    int hp = 0; for (int i = 0; i < CR_RACERS; i++) if (R->r[i].human) hp = i;
    if (R->state == RS_RACE) R->place = race_rank(R, hp);
}

static int race_human(const Race *R) { for (int i = 0; i < CR_RACERS; i++) if (R->r[i].human) return i; return 0; }
#endif
