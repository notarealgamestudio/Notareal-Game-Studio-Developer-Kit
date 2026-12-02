/* AKI-inspired match rules: spirit, reversals, limb damage, pins, rope
 * breaks and the match types that fit the N64 engine. No rendering here. */
#include "wr64.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

static const WrMove MOVES[WR_MOVE_COUNT] = {
    { "Jab",            WR_STRIKE_WEAK,   4,  5, 3,  8, 14, WR_HEAD,  4, 55, 0, 0 },
    { "Knife Chop",     WR_STRIKE_WEAK,   6,  7, 3, 10, 15, WR_HEAD,  5, 50, 0, 0 },
    { "Big Boot",       WR_STRIKE_STRONG,11, 13, 4, 16, 18, WR_HEAD,  8, 35, 1, 0 },
    { "Dropkick",       WR_STRIKE_STRONG,12, 14, 4, 18, 18, WR_BODY,  9, 40, 1, 0 },
    { "Clothesline",    WR_RUN,          13, 12, 4, 16, 19, WR_HEAD, 10, 30, 1, 0 },
    { "Spear",          WR_RUN,          16, 16, 5, 22, 20, WR_BODY, 12, 25, 1, 0 },
    { "Snap Suplex",    WR_GRAPPLE,      15, 18, 5, 26, 15, WR_BODY, 11, 30, 1, 0 },
    { "Body Slam",      WR_GRAPPLE,      13, 16, 5, 24, 15, WR_BODY, 10, 35, 1, 0 },
    { "DDT",            WR_GRAPPLE,      17, 15, 4, 24, 14, WR_HEAD, 12, 28, 1, 1 },
    { "Powerbomb",      WR_GRAPPLE,      21, 24, 6, 34, 15, WR_BODY, 14, 18, 1, 0 },
    { "Piledriver",     WR_GRAPPLE,      22, 26, 6, 36, 14, WR_HEAD, 14, 16, 1, 0 },
    { "Back Suplex",    WR_BACK,         18, 20, 5, 28, 15, WR_BODY, 12, 22, 1, 0 },
    { "Neckbreaker",    WR_GRAPPLE,      16, 16, 4, 26, 15, WR_HEAD, 11, 30, 1, 0 },
    { "Elbow Drop",     WR_GROUND,        9, 12, 4, 20, 22, WR_BODY,  8, 45, 0, 0 },
    { "Leg Drop",       WR_GROUND,       10, 13, 4, 20, 22, WR_LEG,   8, 45, 0, 0 },
    { "Stomp",          WR_GROUND,        5,  7, 3, 10, 18, WR_LEG,   5, 60, 0, 0 },
    { "Top Rope Splash",WR_TOP,          20, 26, 7, 30, 30, WR_BODY, 15, 15, 1, 0 },
    { "Moonsault",      WR_TOP,          23, 28, 7, 32, 30, WR_BODY, 16, 12, 1, 0 },
    { "Stunner",        WR_FINISHER,     30, 16, 5, 30, 16, WR_HEAD,  0,  8, 1, 0 },
    { "Jabroni Driver", WR_FINISHER,     34, 22, 6, 34, 15, WR_HEAD,  0,  6, 1, 0 },
    { "The Sixth Seal", WR_FINISHER,     36, 26, 7, 38, 18, WR_BODY,  0,  5, 1, 0 },
    { "Sleeper Hold",   WR_SUBMISSION,    8, 18,12, 30, 15, WR_HEAD,  8, 25, 0, 0 },
    { "Irish Whip",     WR_GRAPPLE,       0,  8, 3, 12, 16, WR_BODY,  3, 55, 0, 0 },
    { "Shining Wizard", WR_RUN,          17, 14, 4, 20, 20, WR_HEAD, 12, 25, 1, 0 },
};

const WrMove *wr_move(int index) {
    return (index >= 0 && index < WR_MOVE_COUNT) ? &MOVES[index] : 0;
}
int wr_move_count(void) { return WR_MOVE_COUNT; }

const char *wr_match_name(int type) {
    static const char *const N[] = {
        "SINGLES", "NO DISQUALIFICATION", "2 OUT OF 3 FALLS", "TRIPLE THREAT",
        "FATAL 4-WAY", "LAST MAN STANDING", "IRON MAN", "CAGE ESCAPE", "TLC", "EXPLODING BARBED WIRE"
    };
    return (type >= 0 && type < WR_MATCH_TYPES) ? N[type] : "SINGLES";
}
const char *wr_part_name(int p) {
    static const char *const N[] = { "HEAD", "BODY", "ARM", "LEG" };
    return (p >= 0 && p < 4) ? N[p] : "BODY";
}
const char *wr_state_name(int s) {
    static const char *const N[] = { "IDLE", "WALK", "RUN", "STRIKE", "GRAPPLE",
        "HELD", "HIT", "DOWN", "GETUP", "PIN", "PINNED", "BLOCK", "TAUNT",
        "CLIMB", "WIN", "LOSE" };
    return (s >= 0 && s <= FS_LOSE) ? N[s] : "?";
}

static u32 rng = 0x12345678u;
void wr_seed(u32 seed) { rng = seed ? seed : 1; }
u32 wr_rand(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static int rr(int n) { return n > 0 ? (int)(wr_rand() % (u32)n) : 0; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
/* brawling outside the ring is allowed in the standard match types; cage, ladder, last-man-standing and barbed-wire rings are closed */
static int ringout_ok(const WrMatch *m) { return m->type == WR_SINGLES || m->type == WR_NODQ || m->type == WR_FALLS || m->type == WR_TRIPLE || m->type == WR_FATAL || m->type == WR_IRONMAN; }
static int outside_ring(const WrFighter *f) { return fabsf(f->x) > 5.35f || fabsf(f->z) > 5.35f; }
static float distf(const WrFighter *a, const WrFighter *b) { float dx = a->x - b->x, dz = a->z - b->z; return sqrtf(dx * dx + dz * dz); }
static void say(WrMatch *m, const char *s) { strncpy(m->msg, s, sizeof m->msg - 1); m->msg[sizeof m->msg - 1] = 0; m->msg_t = 110; }

static void set_state(WrFighter *f, int s, int dur) { f->state = s; f->t = 0; f->dur = dur; }
static int can_act(const WrFighter *f) { return f->state == FS_IDLE || f->state == FS_WALK || f->state == FS_RUN || f->state == FS_BLOCK; }
static int is_down(const WrFighter *f) { return f->state == FS_DOWN || f->state == FS_PINNED || f->state == FS_GETUP; }
static int is_standing(const WrFighter *f) { return !is_down(f) && f->state != FS_WIN && f->state != FS_LOSE; }
static float facing_dot(const WrFighter *a, const WrFighter *b) {
    float dx = b->x - a->x, dz = b->z - a->z, l = sqrtf(dx * dx + dz * dz);
    if (l < 0.001f) return 1;
    return (sinf(a->yaw) * dx - cosf(a->yaw) * dz) / l;
}
static void face(WrFighter *f, float x, float z) { f->yaw = atan2f(x - f->x, -(z - f->z)); }

static int pick_target(WrMatch *m, int who) {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < m->n; i++) if (i != who && m->f[i].state != FS_LOSE && m->f[i].state != FS_WIN) {
        float d = distf(&m->f[who], &m->f[i]);
        if (m->f[i].state == FS_DOWN) d += 1.5f;   /* prefer standing opponents unless close */
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

const WrHeader *g_wr_header;
static int slot_for(WrMatch *m, WrFighter *a, WrFighter *t, const WrInput *in) {
    const WrWrestler *w = &m->roster[a->id];
    int slot = 0;
    if (t->state == FS_DOWN) {
        int corner = fabsf(a->x) > 4.1f && fabsf(a->z) > 4.1f;
        if (corner && in->b) slot = 8;
        else slot = 7;
    } else if (a->state == FS_RUN || (in->run && (in->x || in->y))) {
        slot = 10;
    } else if (distf(a, t) <= 1.55f) {
        if (a->spirit >= 100 && in->b) slot = 9;
        else if (facing_dot(a, t) < -0.28f) slot = 6;
        else if (in->b) {
            int ax = in->x < 0 ? -in->x : in->x, ay = in->y < 0 ? -in->y : in->y;
            slot = 2 + (ax > ay ? (in->x > 0 ? 5 : 4) : (in->y > 0 ? 3 : 2));
        } else slot = 0;
    } else {
        slot = in->run ? 10 : (in->b ? 1 : 0);
    }
    int mv = w->moves[slot];
    if (slot == 9 && w->finisher < WR_MOVE_COUNT) mv = w->finisher;
    if (mv >= WR_MOVE_COUNT) mv = slot == 1 ? 2 : 0;
    return mv;
}

static int is_pair(const WrMove *M) { return M->type == WR_GRAPPLE || M->type == WR_BACK || M->type == WR_SUBMISSION || M->type == WR_FINISHER; }
static void begin_move(WrMatch *m, int who, int mv) {
    WrFighter *a = &m->f[who], *t = &m->f[a->target];
    const WrMove *M = wr_move(mv); if (!M) return;
    if (distf(a, t) > M->range / 10.0f + 0.35f) return;
    face(a, t->x, t->z);
    a->move = mv; a->hit_done = 0;
    set_state(a, is_pair(M) ? FS_GRAPPLE : FS_STRIKE, M->startup + M->active + M->recovery);
    if (M->type == WR_FINISHER) { a->spirit = 0; m->camera_mode = 2; m->camera_t = 90; say(m, M->name); }
    if (is_pair(M)) {
        if (is_standing(t) && t->state != FS_BLOCK && t->state != FS_CLIMB) { set_state(t, FS_HELD, M->startup + M->active); t->last_hit_by = who; }
    }
    if (M->type == WR_RUN) a->state = FS_STRIKE;
}

static void end_dom(WrMatch *m, int escaped);
static int pin_threshold(const WrFighter *f) { return 9 + (100 - f->hp) / 12 + (100 - f->spirit) / 25; }

static void award_fall(WrMatch *m, int who) {
    m->falls[who]++;
    m->last_fall_by = who;
    if (m->type == WR_FALLS || m->type == WR_IRONMAN) {
        if (m->type == WR_FALLS && m->falls[who] >= 2) {
            m->over = 1; m->winner = who; m->state = 2; set_state(&m->f[who], FS_WIN, 1);
        } else {
            say(m, m->type == WR_IRONMAN ? "FALL!" : "1 FALL EACH - KEEP GOING");
            for (int i = 0; i < m->n; i++) {
                WrFighter *f = &m->f[i];
                f->hp = f->max_hp; f->spirit = 15; f->limb[0] = f->limb[1] = f->limb[2] = f->limb[3] = 0;
                f->state = FS_IDLE; f->t = 0; f->wins = m->falls[i];
            }
            m->f[0].x = -1.4f; m->f[0].z = 0; m->f[1].x = 1.4f; m->f[1].z = 0;
            m->pinner = m->pinned = -1; m->pin_t = m->pin_count = 0;
        }
        return;
    }
    m->over = 1; m->winner = who; m->state = 2;
    for (int i = 0; i < m->n; i++) set_state(&m->f[i], i == who ? FS_WIN : FS_LOSE, 1);
    say(m, "WINNER");
}

static void apply_hit(WrMatch *m, int who, int dmg, int part, int knock, const char *name, int finisher) {
    WrFighter *a = &m->f[who], *d = &m->f[a->target];
    int reversed = 0;
    if (d->state != FS_DOWN && d->state != FS_HELD && d->reversing > 0 &&
        who != d->id) {
        int chance = d->reversal_t + d->technique / 3;
        if ((int)(wr_rand() % 100u) < chance) reversed = 1;
    }
    if (reversed && !finisher) {
        set_state(a, FS_HIT, 22); a->hit_flash = 10; a->last_hit_by = d->id;
        set_state(d, FS_IDLE, 1); d->spirit += 7; if (d->spirit > 100) d->spirit = 100;
        say(m, "REVERSED!"); m->camera_mode = 2; m->camera_t = 30; return;
    }
    int atk = 50 + a->strength, def = 50 + d->endurance;
    int real = dmg * atk / def;
    if (a->chair > 0 && !finisher) {            /* TLC: a chair shot */
        real += 16; knock = 1; a->chair--; name = a->chair ? "CHAIR SHOT!" : "CHAIR BREAKS!"; part = WR_HEAD;
    }
    if (m->type == WR_CAGE && (fabsf(d->x) > 4.3f || fabsf(d->z) > 4.3f) && knock) { real += 8; name = "INTO THE CAGE!"; }
    if (m->type == WR_BARB && (fabsf(d->x) > 4.2f || fabsf(d->z) > 4.2f)) {     /* thrown into the wire */
        real += 11; d->limb[WR_ARM] += 14; d->limb[WR_BODY] += 10; d->sweat += 8; name = "BARBED WIRE!"; knock = 1;
    }
    if (d->blocking && d->state != FS_HELD) real = real * 28 / 100;
    if (m->rules & 8) real = real * (100 + d->limb[part] / 3) / 100;
    if (real < 1) real = 1;
    d->hp -= real; if (d->hp < 0) d->hp = 0;
    d->limb[part] += real / 2; if (d->limb[part] > 100) d->limb[part] = 100;
    if (d->state == FS_SUBHELD || d->state == FS_SUB) end_dom(m, 0);
    d->hit_flash = 10; d->last_hit_by = who; a->sweat += 2; d->sweat += 3;
    a->spirit += 3 + a->spirit_gain / 25; if (a->spirit > 100) a->spirit = 100;
    d->spirit += 1; if (d->spirit > 100) d->spirit = 100;
    if (d->hp == 0) knock = 1;
    if (d->state == FS_CLIMB) { knock = 1; d->climbing = 0; }          /* knocked off the ladder or cage wall */
    if (m->type == WR_TLC && knock) for (int k = 0; k < WR_MAX_OBJ; k++) {
        WrObj *o = &m->obj[k];
        if (o->kind == WR_OBJ_TABLE && fabsf(o->x - d->x) < 1.3f && fabsf(o->z - d->z) < 1.0f) {
            o->kind = WR_OBJ_NONE; d->hp -= 16; if (d->hp < 0) d->hp = 0; d->limb[WR_BODY] += 22; d->sweat += 10;
            name = "THROUGH THE TABLE!"; m->hit_stop = 10; break;
        }
    }
    if (knock || d->state == FS_HELD) {
        d->dn_blend = d->state == FS_HELD ? 0 : 10; d->prone = a->move >= 0 && a->move < WR_MOVE_COUNT ? MOVES[a->move].prone : 0;
        set_state(d, FS_DOWN, 1); d->down_t = 0; d->getup_at = 90 + (100 - d->hp) / 2 + d->limb[WR_LEG] / 3;
        if (d->hp == 0) d->getup_at = 150;
        d->blocking = 0;
    } else set_state(d, FS_HIT, 18 + d->limb[WR_HEAD] / 20);
    m->hit_stop = finisher ? 9 : 3;
    if (finisher) { m->camera_mode = 2; m->camera_t = 80; }
    if (name) say(m, name);
}

/* ---- the submission struggle. The holder mashes to tighten, the held wrestler mashes to break free. */
static void begin_dom(WrMatch *m, int atk, int def) {
    WrFighter *a = &m->f[atk], *d = &m->f[def];
    m->dom_a = atk; m->dom_d = def; m->dom_t = 0;
    m->dom_meter = 44 + a->technique / 8 - d->endurance / 12 + (100 - d->hp) / 8; if (m->dom_meter > 70) m->dom_meter = 70; if (m->dom_meter < 30) m->dom_meter = 30;
    set_state(a, FS_SUB, 1); set_state(d, FS_SUBHELD, 1); a->pin_mash = d->pin_mash = 0; a->hit_done = 1;
    say(m, "SUBMISSION! MASH A + B");
}
static void end_dom(WrMatch *m, int escaped) {
    if (m->dom_a < 0) return;
    WrFighter *a = &m->f[m->dom_a], *d = &m->f[m->dom_d];
    if (a->state == FS_SUB) set_state(a, escaped ? FS_HIT : FS_IDLE, escaped ? 20 : 1);
    if (d->state == FS_SUBHELD) { set_state(d, FS_IDLE, 1); if (escaped) { d->spirit += 10; if (d->spirit > 100) d->spirit = 100; } }
    m->dom_a = m->dom_d = -1; m->dom_meter = 0;
}
static void step_dom(WrMatch *m) {
    if (m->dom_a < 0) return;
    WrFighter *a = &m->f[m->dom_a], *d = &m->f[m->dom_d];
    if (a->state != FS_SUB || d->state != FS_SUBHELD) { end_dom(m, 0); return; }
    m->dom_t++;
    int up = a->pin_mash * (4 + a->technique / 40), down = d->pin_mash * (4 + d->endurance / 50 + d->spirit / 40);
    a->pin_mash = d->pin_mash = 0;
    m->dom_meter += up - down; m->dom_meter += (a->hp > d->hp) ? 0 : -0;
    if ((m->dom_t % 6) == 0) m->dom_meter -= 1;                         /* the hold slowly gives */
    if ((m->dom_t % 20) == 0) { d->hp -= 1; if (d->hp < 0) d->hp = 0; d->limb[WR_HEAD] += 1; d->sweat += 1; a->spirit += 1; if (a->spirit > 100) a->spirit = 100; m->hit_stop = 0; }
    if ((m->rules & 1) && m->type != WR_NODQ && m->type != WR_BARB && (fabsf(d->x) > 4.3f || fabsf(d->z) > 4.3f) && m->dom_t > 40) { say(m, "ROPE BREAK!"); end_dom(m, 1); return; }
    if (m->dom_meter >= 100) { WrFighter *t = d; int who = m->dom_a; say(m, "TAP OUT!"); end_dom(m, 0); set_state(t, FS_DOWN, 1); t->dn_blend = 10; t->prone = 0; t->down_t = 0; t->getup_at = 180; award_fall(m, who); return; }
    if (m->dom_meter <= 0 || m->dom_t > 60 * 9) { say(m, "ESCAPED!"); end_dom(m, 1); }
}
static void step_move(WrMatch *m, int who) {
    WrFighter *a = &m->f[who], *t = &m->f[a->target];
    const WrMove *M = wr_move(a->move); if (!M) { set_state(a, FS_IDLE, 1); return; }
    a->t++;
    int hit_at = is_pair(M) ? M->startup + M->active : M->startup;      /* a throw lands when it finishes, a strike when it connects */
    if (!a->hit_done && a->t >= hit_at) {
        a->hit_done = 1;
        int ranged = M->type == WR_TOP || M->type == WR_RUN || M->type == WR_GROUND;
        if (distf(a, t) <= M->range / 10.0f + (ranged ? 0.8f : 0.3f)) {
            if (M->type == WR_SUBMISSION && m->type != WR_TLC && t->state != FS_DOWN && m->dom_a < 0) { begin_dom(m, who, a->target); return; }
            apply_hit(m, who, M->dmg, M->part, M->knockdown, M->name, M->type == WR_FINISHER);
        } else if (M->type == WR_RUN) say(m, "MISSED");
    }
    if (a->t >= a->dur) {
        if (a->state == FS_CLIMB) return;
        set_state(a, FS_IDLE, 1);
    }
}

/* TLC: C-left near a chair picks it up, near the ladder starts a climb for the belt */
static int tlc_use(WrMatch *m, int who) {
    WrFighter *f = &m->f[who];
    for (int k = 0; k < WR_MAX_OBJ; k++) {
        WrObj *o = &m->obj[k]; float dx = o->x - f->x, dz = o->z - f->z, dd = sqrtf(dx * dx + dz * dz);
        if (o->kind == WR_OBJ_CHAIR && dd < 1.1f && !f->chair) { o->kind = WR_OBJ_NONE; f->chair = 3; say(m, "GOT A CHAIR!"); return 1; }
        if (o->kind == WR_OBJ_LADDER && dd < 1.5f && !m->belt) {
            for (int j = 0; j < m->n; j++) if (m->f[j].state == FS_CLIMB) return 0;
            f->x = o->x + 0.0f; f->z = o->z + 0.9f; f->yaw = 0; f->climbing = who + 1;
            set_state(f, FS_CLIMB, 1); f->climb_t = 0; say(m, "CLIMBING FOR THE BELT!"); return 1;
        }
    }
    return 0;
}

static void begin_pin(WrMatch *m, int who) {
    WrFighter *a = &m->f[who], *t = &m->f[a->target];
    /* A cage is escape-only and Last Man Standing is decided by the ten count. */
    if (m->type == WR_CAGE || m->type == WR_LMS || m->type == WR_TLC) return;
    if (t->state != FS_DOWN || distf(a, t) > 1.75f) return;
    a->state = FS_PIN; a->t = 0; a->dur = 1;
    t->state = FS_PINNED; t->t = 0; t->pin_mash = 0; t->pin_count = 0;
    m->pinner = who; m->pinned = a->target; m->pin_t = 0; m->pin_count = 0;
    face(a, t->x, t->z); say(m, "PIN!");
}
static void break_pin(WrMatch *m, const char *why) {
    if (m->pinner >= 0) set_state(&m->f[m->pinner], FS_IDLE, 1);
    if (m->pinned >= 0) set_state(&m->f[m->pinned], FS_DOWN, 1);
    m->pinner = m->pinned = -1; m->pin_t = m->pin_count = 0;
    say(m, why);
}

static void process_pin(WrMatch *m) {
    if (m->pinner < 0 || m->pinned < 0) return;
    WrFighter *p = &m->f[m->pinner], *d = &m->f[m->pinned];
    if (p->state != FS_PIN || d->state != FS_PINNED) { m->pinner = m->pinned = -1; return; }
    m->pin_t++;
    if (m->pin_t % 60 == 0) {
        m->pin_count++;
        if (m->pin_count >= 3) {
            int w = m->pinner;
            m->pinner = m->pinned = -1;
            award_fall(m, w);
            return;
        }
    }
    /* rope break: the bottom rope is only a small band, so being close to it counts. */
    int rope = (fabsf(d->x) > 4.55f || fabsf(d->z) > 4.55f);
    if (rope && (m->rules & 1) && m->type != WR_BARB && m->pin_t > 18) { break_pin(m, "ROPE BREAK!"); return; }
    if (d->pin_mash >= pin_threshold(d)) { break_pin(m, "KICK OUT!"); return; }
    for (int i = 0; i < m->n; i++) if (i != m->pinner && i != m->pinned && is_standing(&m->f[i])) {
        if (distf(&m->f[i], d) < 1.7f) {
            set_state(&m->f[i], FS_HIT, 10);
            break_pin(m, "PIN BROKEN!");
            return;
        }
    }
    if (m->type == WR_LMS) { /* no pins in last man standing */ }
}

static void step_down(WrMatch *m, int who) {
    WrFighter *f = &m->f[who];
    f->t++; f->down_t++;
    if (m->type == WR_LMS && f->down_t == 600) { award_fall(m, f->last_hit_by >= 0 ? f->last_hit_by : 0); return; }
    if (f->t >= f->getup_at && f->state == FS_DOWN) set_state(f, FS_GETUP, 28);
    if (f->state == FS_GETUP && f->t >= 28) set_state(f, FS_IDLE, 1);
}

static void step_human(WrMatch *m, int who, const WrInput *in) {
    WrFighter *f = &m->f[who];
    if (f->frozen || f->state == FS_LOSE || f->state == FS_WIN) return;
    if (f->state == FS_SUB || f->state == FS_SUBHELD) {
        if (in->a && !f->prev_a) f->pin_mash++;
        if (in->b && !f->prev_b) f->pin_mash++;
        f->prev_a = in->a; f->prev_b = in->b;
        return;
    }
    if (f->state == FS_PINNED) {
        if (in->a && !f->prev_a) f->pin_mash++;
        if (in->b && !f->prev_b) f->pin_mash++;
        f->prev_a = in->a; f->prev_b = in->b;
        return;
    }
    if (f->state == FS_DOWN) {
        if (in->a || in->b) { if (f->t > 30) set_state(f, FS_GETUP, 20); }
        return;
    }
    if (f->state == FS_PIN || f->state == FS_GRAPPLE || f->state == FS_STRIKE || f->state == FS_HIT || f->state == FS_GETUP) return;
    f->blocking = in->z && can_act(f);
    if (in->z_edge) { f->reversing = 14; f->reversal_t = 38 + f->technique / 2 + m->difficulty * 4; }
    if (f->reversing > 0) f->reversing--;
    if (in->start) return;
    if (in->pin) { begin_pin(m, who); return; }
    if (in->climb && m->type == WR_TLC) { if (can_act(f)) tlc_use(m, who); return; }
    if (in->climb && fabsf(f->x) > 4.2f && fabsf(f->z) > 4.2f) {
        f->climbing = who; set_state(f, FS_CLIMB, 1); f->climb_t = 0; say(m, "CLIMB!"); return;
    }
    if (in->taunt && can_act(f)) { set_state(f, FS_TAUNT, 40); f->spirit += 12; if (f->spirit > 100) f->spirit = 100; return; }
    f->target = pick_target(m, who);
    if (f->target < 0) return;
    WrFighter *t = &m->f[f->target];
    if (can_act(f) && (in->a || in->b)) {
        int mv = slot_for(m, f, t, in);
        begin_move(m, who, mv);
        return;
    }
    float mag = sqrtf((float)in->x * in->x + (float)in->y * in->y);
    if (mag > 12 && can_act(f)) {
        float sp = (2.4f + m->roster[f->id].speed / 45.0f) * (in->run ? 1.8f : 1.0f) * (1.0f - f->limb[WR_LEG] / 320.0f);
        if (mag > 100) mag = 100;
        float dx = in->x / 100.0f, dz = -in->y / 100.0f;
        { float lim = ringout_ok(m) ? 7.6f : 5.1f; f->x = clampf(f->x + dx * sp * 0.018f, -lim, lim); f->z = clampf(f->z + dz * sp * 0.018f, -lim, ringout_ok(m) ? 7.9f : 5.1f); }
        if (distf(f, t) < 2.0f) face(f, t->x, t->z); else f->yaw = atan2f(dx, -dz);
        f->state = in->run ? FS_RUN : FS_WALK; f->t = 0;
    } else if (can_act(f)) { f->state = FS_IDLE; }
}

void wr_ai(WrMatch *m, int who, WrInput *out) {
    memset(out, 0, sizeof *out);
    WrFighter *f = &m->f[who];
    if (f->state == FS_PINNED) {
        out->a = out->b = ((m->frames + who) & 3) == 0;
        return;
    }
    if (f->state == FS_SUB || f->state == FS_SUBHELD) {       /* mash rate rises with CPU level and falls with a long hold */
        int every = 7 - m->difficulty * 2 - (f->state == FS_SUB ? f->technique / 60 : f->endurance / 60); if (every < 2) every = 2;
        out->a = ((m->frames + who) % every) == 0 && rr(100) < 70 + m->difficulty * 10;
        return;
    }
    if (f->state == FS_DOWN) { if (f->t > 45 && ((m->frames + who) & 15) == 0) out->a = 1; return; }
    if (f->state == FS_PIN || f->state == FS_WIN || f->state == FS_LOSE) return;
    if (f->target < 0 || !is_standing(&m->f[f->target]) || m->f[f->target].state == FS_LOSE) f->target = pick_target(m, who);
    if (m->type == WR_BARB && m->boom_t < 100 && m->boom_side >= 0) {     /* get off the armed edge */
        float edge = m->boom_side == 0 ? f->x + 5.0f : m->boom_side == 1 ? 5.0f - f->x : m->boom_side == 2 ? f->z + 5.0f : 5.0f - f->z;
        if (edge < 2.2f && can_act(f)) {
            out->x = m->boom_side == 0 ? 100 : m->boom_side == 1 ? -100 : 0; out->y = m->boom_side == 2 ? -100 : m->boom_side == 3 ? 100 : 0; out->run = 1;
            return;
        }
    }
    if (m->type == WR_TLC && can_act(f) && f->target >= 0 && !m->belt) {
        const WrObj *want = 0; float bd = 1e9f; int ladder = 0;
        int hunt = m->f[f->target].state == FS_DOWN || m->f[f->target].state == FS_HIT || f->hp + 8 >= m->f[f->target].hp;
        for (int k = 0; k < WR_MAX_OBJ; k++) {
            const WrObj *o = &m->obj[k]; float dx = o->x - f->x, dz = o->z - f->z, dd = sqrtf(dx * dx + dz * dz);
            if (o->kind == WR_OBJ_CHAIR && !f->chair && dd < 4.5f && dd < bd) { bd = dd; want = o; ladder = 0; }
            if (o->kind == WR_OBJ_LADDER && hunt && (f->chair || !want)) { bd = dd; want = o; ladder = 1; }
        }
        if (want && (ladder ? hunt : 1)) {
            float dx = want->x - f->x, dz = want->z - f->z, dd = sqrtf(dx * dx + dz * dz);
            if (dd < (ladder ? 1.3f : 0.9f)) { out->climb = 1; return; }
            out->x = (int)(dx / dd * 100); out->y = (int)(-dz / dd * 100); out->run = dd > 2.5f; return;
        }
    }
    if (m->type == WR_CAGE && can_act(f)) {
        /* No pins in a cage: the AI walks to the nearest corner and climbs. */
        if (fabsf(f->x) > 4.0f && fabsf(f->z) > 4.0f) { out->climb = 1; return; }
        out->x = f->x >= 0 ? 100 : -100;
        out->y = f->z >= 0 ? 100 : -100;
        return;
    }
    if (can_act(f) && ringout_ok(m) && f->out_t > 60 * 4 && (m->rules & 2)) { float dx = -f->x, dz = -f->z, dd = sqrtf(dx * dx + dz * dz) + 0.001f; out->x = (int)(dx / dd * 100); out->y = (int)(-dz / dd * 100); out->run = 1; return; }
    if (f->target < 0) return;
    WrFighter *t = &m->f[f->target];
    int d = (int)(distf(f, t) * 10);
    int reaction = 76 + m->difficulty * 8 - f->difficulty * 5;
    if (t->state == FS_STRIKE || t->state == FS_GRAPPLE) {
        if (rr(100) > reaction) out->z = 1;
        if (rr(100) < 18 + m->difficulty * 8) out->z_edge = 1;
    }
    if (d > 18) {
        out->y = 100; out->run = (d > 30 && rr(100) < 28);
        out->x = (rr(3) - 1) * 6;
        if (rr(100) < 2) out->taunt = 1;
        return;
    }
    if (d <= 17) {
        if (f->spirit >= 100 && rr(100) < 55) { out->b = 1; return; }
        if (t->state == FS_DOWN) {
            if (m->type != WR_LMS && rr(100) < 55) { out->pin = 1; return; }
            out->b = rr(100) < 35; out->a = !out->b;
            return;
        }
        int style = m->roster[f->id].ai_style;
        if (style == 1 || style == 4) out->a = rr(100) < 55, out->b = !out->a;
        else if (style == 2) out->b = 1;
        else if (style == 3 && rr(100) < 35) { out->run = 1; out->y = 100; }
        else { out->a = rr(100) < 45; out->b = !out->a; }
        out->x = rr(5) - 2; out->y = rr(5) - 2;
        if (rr(100) < 8) out->pin = 1;
    }
}

void wr_step(WrMatch *m, WrInput *in, int input_count) {
    if (m->state == 0) {
        m->timer--;
        if (m->timer <= 0) {
            m->state = 1;
            m->timer = (m->hdr.time_minutes ? m->hdr.time_minutes : 5) * 60 * 60;
            m->bell_t = 45; say(m, "BELL");
        }
        return;
    }
    if (m->state == 2) return;
    m->frames++;
    if (m->hit_stop > 0) { m->hit_stop--; return; }
    if (m->msg_t > 0) m->msg_t--;
    if (m->bell_t > 0) m->bell_t--;
    if (m->camera_t > 0) m->camera_t--; else m->camera_mode = 0;
    if (m->timer > 0) m->timer--;
    if (m->timer == 0) {
        if (m->type == WR_IRONMAN) {
            int best = 0, tie = 0;
            for (int i = 1; i < m->n; i++) {
                if (m->falls[i] > m->falls[best]) { best = i; tie = 0; }
                else if (m->falls[i] == m->falls[best]) tie = 1;
            }
            m->over = 1; m->winner = tie ? -1 : best; m->state = 2;
            say(m, tie ? "TIME - DRAW" : "TIME - MOST FALLS WINS");
        } else { m->over = 1; m->winner = -1; m->state = 2; say(m, "TIME LIMIT DRAW"); }
        return;
    }
    if (m->boom_fire > 0) m->boom_fire--;
    if (m->type == WR_BARB && m->state == 1) {
        if (--m->boom_t == 90) { m->boom_side = rr(4); say(m, "THE RING EDGE IS ARMED!"); }
        if (m->boom_t <= 0) {
            int sd = m->boom_side < 0 ? 0 : m->boom_side;
            for (int i = 0; i < m->n; i++) {
                WrFighter *f = &m->f[i];
                float edge = sd == 0 ? f->x + 5.0f : sd == 1 ? 5.0f - f->x : sd == 2 ? f->z + 5.0f : 5.0f - f->z;
                if (edge < 1.5f && f->state != FS_LOSE && f->state != FS_WIN) {
                    f->hp -= 24; if (f->hp < 0) f->hp = 0;
                    f->limb[WR_BODY] += 14; f->limb[WR_LEG] += 10; f->sweat += 20; f->hit_flash = 14;
                    if (f->state == FS_PINNED) f->pin_count = 0;
                    set_state(f, FS_DOWN, 1); f->down_t = 0; f->prone = 0; f->dn_blend = 4; f->getup_at = 120 + (100 - f->hp) / 2;
                }
            }
            m->boom_fire = 40; m->boom_t = 700 + rr(300); m->hit_stop = 8; say(m, "EXPLOSION!");
            m->boom_side = sd;
        }
    }
    for (int i = 0; i < m->n; i++) {
        WrFighter *f = &m->f[i];
        if (f->hit_flash > 0) f->hit_flash--;
        if (f->state == FS_CLIMB) {
            f->climb_t++;
            if (m->type == WR_TLC) {
                if (f->climb_t >= 210) { m->belt = 1; m->over = 1; m->winner = i; m->state = 2; say(m, "THE BELT IS RETRIEVED!"); return; }
                continue;
            }
            if (f->climb_t >= 180) { m->over = 1; m->winner = i; m->state = 2; say(m, "ESCAPED THE CAGE!"); return; }
            continue;
        }
        if (f->state == FS_TAUNT && ++f->t >= f->dur) set_state(f, FS_IDLE, 1);
        if (f->state == FS_HIT && ++f->t >= f->dur) set_state(f, FS_IDLE, 1);
        if (f->state == FS_DOWN || f->state == FS_GETUP) step_down(m, i);
        if (f->state == FS_STRIKE || f->state == FS_GRAPPLE) step_move(m, i);
        if (f->state == FS_PIN) f->t++;
        if (f->human) step_human(m, i, input_count > 0 ? &in[0] : &(WrInput){0});
        else { WrInput ai; wr_ai(m, i, &ai); step_human(m, i, &ai); }
    }
    if (ringout_ok(m) && (m->rules & 2) && m->type != WR_NODQ) {
        for (int i = 0; i < m->n; i++) {
            WrFighter *f = &m->f[i];
            if (f->state == FS_LOSE || f->state == FS_WIN) continue;
            if (outside_ring(f)) {
                f->out_t++;
                if (f->out_t % 60 == 0) { char b[48]; snprintf(b, sizeof b, "%s COUNT %d", m->roster[f->id].name, f->out_t / 60); say(m, b); }
                if (f->out_t >= 60 * 10) {
                    if (m->n == 2) { int w = 1 - i; m->over = 1; m->winner = w; m->state = 2; set_state(&m->f[w], FS_WIN, 1); set_state(f, FS_LOSE, 1); say(m, "COUNT OUT!"); return; }
                    f->x = clampf(f->x, -4.4f, 4.4f); f->z = clampf(f->z, -4.4f, 4.4f); f->hp -= 10; if (f->hp < 1) f->hp = 1; f->out_t = 0; say(m, "DRAGGED BACK IN");
                }
            } else if (f->out_t > 0) f->out_t -= f->out_t > 4 ? 4 : f->out_t;
        }
    }
    step_dom(m);
    process_pin(m);
    if (m->over) m->state = 2;
}

int wr_begin(WrMatch *m, const WrHeader *h, const WrWrestler *roster, int roster_count,
             const int *picks, int pick_count) {
    if (!m || !h || !picks || pick_count < 2 || pick_count > WR_MAX_FIGHTERS) return 0;
    memset(m, 0, sizeof *m);
    m->hdr = *h; m->n = pick_count; m->type = h->match_type;
    m->rules = h->rules; m->arena = h->arena; m->difficulty = h->difficulty;
    m->timer = (h->time_minutes ? h->time_minutes : 5) * 60 * 60;
    m->state = 0; m->timer = 120; m->pin_count = 0; m->pinner = m->pinned = -1;
    m->camera_mode = 0; m->dom_a = m->dom_d = -1;
    wr_seed(0x4e52574bu + (u32)h->wrestler_count * 977u + (u32)pick_count);
    for (int i = 0; i < pick_count; i++) {
        int id = picks[i] % (roster_count > 0 ? roster_count : 1);
        m->roster[i] = roster[id];
        WrFighter *f = &m->f[i];
        f->id = i; f->hp = f->max_hp = 100 + roster[id].endurance / 2;
        f->spirit = 12; f->limb[0] = f->limb[1] = f->limb[2] = f->limb[3] = 0;
        f->state = FS_IDLE; f->target = -1; f->human = i == 0;
        f->difficulty = h->difficulty; f->ai_style = roster[id].ai_style;
        f->strength = roster[id].strength; f->speed = roster[id].speed;
        f->endurance = roster[id].endurance; f->technique = roster[id].technique;
        f->spirit_gain = roster[id].spirit_gain;
        f->yaw = i & 1 ? -1.5707963f : 1.5707963f;
        if (pick_count == 2) { f->x = i ? 1.3f : -1.3f; f->z = 0; }
        else if (pick_count == 3) { f->x = i == 0 ? 0 : (i == 1 ? -2.6f : 2.6f); f->z = i == 0 ? -2.0f : 2.2f; }
        else { f->x = (i & 1) ? 2.7f : -2.7f; f->z = (i & 2) ? 2.7f : -2.7f; }
    }
    m->f[0].target = 1; m->f[0].human = 1;
    m->f[1].target = 0;
    if (m->n > 2) for (int i = 2; i < m->n; i++) m->f[i].target = 0;
    m->camera_mode = 0;
    if (m->type == WR_TLC) {
        static const struct { int k; float x, z; } P[] = { { WR_OBJ_LADDER, 0, 0 }, { WR_OBJ_TABLE, -3.2f, -3.3f }, { WR_OBJ_TABLE, 3.2f, 3.3f },
            { WR_OBJ_CHAIR, -3.6f, 3.0f }, { WR_OBJ_CHAIR, 3.6f, -3.0f }, { WR_OBJ_CHAIR, 0, 3.8f }, { WR_OBJ_CHAIR, 0, -3.8f } };
        for (int k = 0; k < 7; k++) { m->obj[k].kind = P[k].k; m->obj[k].x = P[k].x; m->obj[k].z = P[k].z; m->obj[k].hp = 1; }
    }
    m->boom_t = 780; m->boom_side = -1;
    return 1;
}
