/* nrcapture.h - video capture mode for every Notareal game (WP-7.7).
 * Build with -DNR_CAPTURE (or call cap_enable) and the game: hides every debug/dev overlay (cap_debug_ok() is false), skips the
 * boot logo hold on request, and after IDLE_TICKS without a button press runs a 60 second ATTRACT LOOP: it plays a recorded input
 * script (cap_script) over and over, so a clip can be filmed without anyone holding the pad. Any real button press hands control back.
 *
 *   CapMode c; cap_init(&c, script, n);        // script = array of {tick, buttons}, ticks relative to the loop start
 *   unsigned keys = cap_tick(&c, real_keys);  // call once per frame with the real pad; use the returned keys for the game
 *   if (cap_debug_ok(&c)) draw_debug();       // false while capture mode is on
 *   if (cap_wants_reset(&c)) game_restart();  // true on the tick a new loop starts, so every loop begins the same
 */
#ifndef NRCAPTURE_H
#define NRCAPTURE_H
#define CAP_LOOP_TICKS 3600      /* 60 s at 60 Hz */
#define CAP_IDLE_TICKS 600       /* 10 s with no input starts the loop */
typedef struct { int tick; unsigned keys; } CapStep;
typedef struct { const CapStep *s; int n, enabled, idle, t, playing, reset, idx; unsigned cur; } CapMode;
static inline void cap_init(CapMode *c, const CapStep *script, int n)
{
    c->s = script; c->n = n; c->idle = c->t = c->playing = c->reset = c->idx = 0; c->cur = 0;
#ifdef NR_CAPTURE
    c->enabled = 1;
#else
    c->enabled = 0;
#endif
}
static inline void cap_enable(CapMode *c, int on) { c->enabled = on; c->idle = 0; c->playing = 0; }
static inline int cap_debug_ok(const CapMode *c) { return !c->enabled; }
static inline int cap_wants_reset(CapMode *c) { int r = c->reset; c->reset = 0; return r; }
static inline unsigned cap_tick(CapMode *c, unsigned real)
{
    if (!c->enabled || !c->n) return real;
    if (real) { c->idle = 0; c->playing = 0; return real; }            /* a real press always wins and ends the loop */
    if (!c->playing) {
        if (++c->idle < CAP_IDLE_TICKS) return 0;
        c->playing = 1; c->t = 0; c->idx = 0; c->cur = 0; c->reset = 1;
    }
    while (c->idx < c->n && c->s[c->idx].tick <= c->t) c->cur = c->s[c->idx++].keys;
    if (++c->t >= CAP_LOOP_TICKS) { c->t = 0; c->idx = 0; c->cur = 0; c->reset = 1; }   /* seamless restart */
    return c->cur;
}
#endif
