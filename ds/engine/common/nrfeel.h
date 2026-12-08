/* nrfeel.h - shared game-feel library for every Notareal engine (WP-7.2).
 * Header-only, integer-free of hardware: plain C99 + floats, so it builds for DS, N64, PSX and the host tests.
 * Call each piece once per drawn frame (60 Hz ticks): hitstop, shake, spring camera, particles, wipe.
 *
 *   Feel f; feel_init(&f);
 *   feel_hit(&f, 4, 0.15f);              // hit: freeze 4 ticks, shake 0.15 units
 *   if (!feel_frozen(&f)) game_step();   // simulation pauses during hit-stop, drawing and the shake keep going
 *   feel_tick(&f);
 *   cam_x = spring_step(&f.camx, target_x);  // camera eases to its target without overshoot
 *   feel_shake_xy(&f, &ox, &oy);         // add to the camera or screen offset
 */
#ifndef NRFEEL_H
#define NRFEEL_H
#include <math.h>
#include <string.h>

typedef struct { float pos, vel; } Spring;                 /* critically damped follower */
static inline float spring_step(Spring *s, float target)
{
    const float k = 0.10f, d = 0.60f;                    /* settles in ~23 ticks with under 0.1% overshoot (swept offline) */
    s->vel = (s->vel + (target - s->pos) * k) * d; s->pos += s->vel; return s->pos;
}
typedef struct { float x, y, z, vx, vy, vz; int life, col; } Particle;
#define FEEL_NPART 48
typedef struct {
    int stop;                  /* ticks of hit-stop left */
    float shake, shake_decay;  /* amplitude and its per-tick multiplier */
    unsigned rng;
    Spring camx, camy, camz;
    Particle p[FEEL_NPART]; int pn;
    int wipe, wipe_len, wipe_dir;   /* screen wipe: dir +1 closing, -1 opening, 0 idle */
} Feel;
static inline void feel_init(Feel *f) { memset(f, 0, sizeof *f); f->rng = 0x1234567u; f->shake_decay = 0.85f; }
static inline unsigned feel_rand(Feel *f) { f->rng = f->rng * 1664525u + 1013904223u; return f->rng >> 8; }
static inline void feel_hit(Feel *f, int stop_ticks, float shake_amp)
{
    if (stop_ticks > f->stop) f->stop = stop_ticks > 12 ? 12 : stop_ticks;   /* never freeze long enough to feel like a hang */
    if (shake_amp > f->shake) f->shake = shake_amp;
}
static inline int feel_frozen(const Feel *f) { return f->stop > 0; }
static inline void feel_shake_xy(Feel *f, float *ox, float *oy)
{
    if (f->shake < 0.002f) { *ox = *oy = 0; return; }
    *ox = ((int)(feel_rand(f) & 255) - 128) / 128.0f * f->shake; *oy = ((int)(feel_rand(f) & 255) - 128) / 128.0f * f->shake;
}
static inline void feel_burst(Feel *f, float x, float y, float z, int n, float speed, int life, int col)
{
    for (int i = 0; i < n; i++) {
        Particle *q = f->pn < FEEL_NPART ? &f->p[f->pn++] : &f->p[feel_rand(f) % FEEL_NPART];   /* a full pool recycles a random one: never fails, never allocates */
        q->x = x; q->y = y; q->z = z; q->life = life; q->col = col;
        q->vx = ((int)(feel_rand(f) & 255) - 128) / 128.0f * speed; q->vy = (feel_rand(f) & 255) / 255.0f * speed; q->vz = ((int)(feel_rand(f) & 255) - 128) / 128.0f * speed;
    }
}
static inline void feel_wipe(Feel *f, int dir, int len) { f->wipe_dir = dir; f->wipe_len = len < 1 ? 1 : len; f->wipe = dir > 0 ? 0 : f->wipe_len; }
static inline float feel_wipe_amount(const Feel *f) { return (float)f->wipe / f->wipe_len; }   /* 0 clear .. 1 covered */
static inline void feel_tick(Feel *f)
{
    if (f->stop > 0) f->stop--;
    f->shake *= f->shake_decay;
    for (int i = 0; i < f->pn; ) {
        Particle *q = &f->p[i];
        if (--q->life <= 0) { *q = f->p[--f->pn]; continue; }
        q->x += q->vx; q->y += q->vy; q->z += q->vz; q->vy -= 0.02f; i++;
    }
    if (f->wipe_dir > 0 && f->wipe < f->wipe_len) f->wipe++;
    else if (f->wipe_dir < 0 && f->wipe > 0) f->wipe--;
}
#endif
