/* AKI-inspired match rules: spirit, reversals, limb damage, pins, rope
 * breaks and the match types that fit the N64 engine. No rendering here. */
#include "wr64.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

static const WrMove MOVES[WR_MOVE_TOTAL] = {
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
    /* engine-only: the weak-grapple set every wrestler has from an AKI tie-up (A tap, then A or B with a direction) */
    { "Headlock Takedown", WR_GRAPPLE,    7, 12, 4, 16, 15, WR_HEAD,  6, 45, 1, 0 },
    { "Arm Wrench",     WR_GRAPPLE,       5, 10, 4, 14, 15, WR_ARM,   5, 50, 0, 0 },
    { "Snap Mare",      WR_GRAPPLE,       6, 11, 4, 16, 15, WR_BODY,  5, 45, 1, 0 },
    { "Hip Toss",       WR_GRAPPLE,       8, 12, 4, 18, 15, WR_BODY,  6, 40, 1, 0 },
    { "Knee Lift",      WR_GRAPPLE,       6,  8, 3, 12, 15, WR_BODY,  5, 55, 0, 0 },
    { "Headbutt",       WR_GRAPPLE,       7,  9, 3, 12, 15, WR_HEAD,  5, 50, 0, 0 },
    { "Elbow Smash",    WR_GRAPPLE,       5,  7, 3, 10, 15, WR_HEAD,  4, 60, 0, 0 },
    { "Leg Lock",       WR_SUBMISSION,    6, 16,10, 26, 22, WR_LEG,   7, 30, 0, 0 },
};
enum { MV_HEADLOCK = 24, MV_ARMWRENCH, MV_SNAPMARE, MV_HIPTOSS, MV_KNEELIFT, MV_HEADBUTT, MV_ELBOW, MV_LEGLOCK };
#define MV_STOMP 15
#define MV_SLAM 7
#define MV_WHIP 22

const WrMove *wr_move(int index) {
    return (index >= 0 && index < WR_MOVE_TOTAL) ? &MOVES[index] : 0;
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
/* AKI spirit: dealing moves and taunting raise it, taking moves lowers it. At the top it becomes SPECIAL! for ten seconds
 * (finisher ready, better reversals, a little tougher); further momentum stretches it, then it falls back to 70. */
static void spirit_add(WrMatch *m, WrFighter *f, int v) {
    if (f->special_t > 0) { if (v > 0) { f->special_t += v * 4; if (f->special_t > 900) f->special_t = 900; } return; }
    f->spirit += v; if (f->spirit < 0) f->spirit = 0;
    if (f->spirit >= 100) { char b[48]; f->spirit = 100; f->special_t = 600; snprintf(b, sizeof b, "%s - SPECIAL!", m->roster[f->id].name); say(m, b); }
}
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
static int is_pair(const WrMove *M) { return M->type == WR_GRAPPLE || M->type == WR_BACK || M->type == WR_SUBMISSION || M->type == WR_FINISHER; }
static void begin_move(WrMatch *m, int who, int mv) {
    WrFighter *a = &m->f[who], *t = &m->f[a->target];
    const WrMove *M = wr_move(mv); if (!M) return;
    if (distf(a, t) > M->range / 10.0f + 0.35f) return;
    face(a, t->x, t->z);
    a->move = mv; a->hit_done = 0;
    set_state(a, is_pair(M) ? FS_GRAPPLE : FS_STRIKE, M->startup + M->active + M->recovery);
    if (M->type == WR_FINISHER) { a->special_t = 0; a->spirit = 35; m->camera_mode = 2; m->camera_t = 90; say(m, M->name); }
    if (is_pair(M)) {
        if (is_standing(t) && t->state != FS_BLOCK && t->state != FS_CLIMB) { set_state(t, FS_HELD, M->startup + M->active); t->last_hit_by = who; }
    }
    if (M->type == WR_RUN) a->state = FS_STRIKE;
}

static void end_dom(WrMatch *m, int escaped);
static int pin_threshold(const WrFighter *f) { int dmg = f->max_hp > 0 ? (f->max_hp - f->hp) * 100 / f->max_hp : 0; return 8 + dmg * 14 / 100 + (100 - f->spirit) / 25; }   /* mashes needed in three seconds: more the more beaten he is */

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
                f->hp = f->max_hp; f->spirit = 15; f->special_t = 0; f->limb[0] = f->limb[1] = f->limb[2] = f->limb[3] = 0;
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
    /* AKI reversals are timed: R pressed in the last 12 frames before the blow lands. The move's own reversal rating,
     * the defender's technique and spirit (and SPECIAL) decide whether the timing turns into a counter. */
    if (d->state != FS_DOWN && d->state != FS_HELD && d->state != FS_LOCKED && d->rev_frame && m->frames + 1 - d->rev_frame <= 12 && who != d->id) {
        const WrMove *AM = wr_move(a->move);
        int chance = (AM ? AM->reversal : 30) + d->technique / 4 + d->spirit / 6 + (d->special_t > 0 ? 25 : 0) - a->technique / 8 + m->difficulty * (d->human ? 0 : 4);
        if ((int)(wr_rand() % 100u) < chance) reversed = 1;
        d->rev_frame = 0;
    }
    if (reversed && !finisher) {
        set_state(a, FS_HIT, 22); a->hit_flash = 10; a->last_hit_by = d->id;
        set_state(d, FS_IDLE, 1); spirit_add(m, d, 8); spirit_add(m, a, -6);
        say(m, "REVERSED!"); m->camera_mode = 2; m->camera_t = 30; return;
    }
    int atk = 50 + a->strength, def = 50 + d->endurance;
    int real = dmg * atk * 55 / (def * 100);   /* AKI pacing: a match runs minutes, not seconds (a tie-up exchange lands every few seconds) */
    if (a->chair > 0 && !finisher) {            /* TLC: a chair shot */
        real += 16; knock = 1; a->chair--; name = a->chair ? "CHAIR SHOT!" : "CHAIR BREAKS!"; part = WR_HEAD;
    }
    if (m->type == WR_CAGE && (fabsf(d->x) > 4.3f || fabsf(d->z) > 4.3f) && knock) { real += 8; name = "INTO THE CAGE!"; }
    if (m->type == WR_BARB && (fabsf(d->x) > 4.2f || fabsf(d->z) > 4.2f)) {     /* thrown into the wire */
        real += 11; d->limb[WR_ARM] += 14; d->limb[WR_BODY] += 10; d->sweat += 8; name = "BARBED WIRE!"; knock = 1;
    }
    if (d->blocking && d->state != FS_HELD) real = real * 28 / 100;
    if (d->special_t > 0) real = real * 85 / 100;
    if (m->rules & 8) real = real * (100 + d->limb[part] / 3) / 100;
    if (real < 1) real = 1;
    d->hp -= real; if (d->hp < 0) d->hp = 0;
    d->limb[part] += real / 2; if (d->limb[part] > 100) d->limb[part] = 100;
    if (d->state == FS_SUBHELD || d->state == FS_SUB) end_dom(m, 0);
    d->hit_flash = 10; d->last_hit_by = who; a->sweat += 2; d->sweat += 3;
    spirit_add(m, a, 3 + a->spirit_gain / 25 + real / 5); spirit_add(m, d, -(2 + real / 4));
    if (d->hp == 0) knock = 1;
    if (d->state == FS_CLIMB) { knock = 1; d->climbing = 0; }          /* knocked off the ladder or cage wall */
    if (m->type == WR_TLC && knock) for (int k = 0; k < WR_MAX_OBJ; k++) {
        WrObj *o = &m->obj[k];
        if (o->kind == WR_OBJ_TABLE && fabsf(o->x - d->x) < 1.3f && fabsf(o->z - d->z) < 1.0f) {
            o->kind = WR_OBJ_NONE; d->hp -= 16; if (d->hp < 0) d->hp = 0; d->limb[WR_BODY] += 22; d->sweat += 10;
            name = "THROUGH THE TABLE!"; m->hit_stop = 10; break;
        }
    }
    if (!knock && !finisher && (d->state == FS_HELD || d->state == FS_LOCKED || is_standing(d)) && d->hp > 0) {
        /* weak grapples and strikes leave the victim on his feet: a stagger, or groggy (a free grapple) after a hard one */
        if (real >= 9 || (d->hp < d->max_hp / 3 && rr(100) < 40)) { set_state(d, FS_DAZED, 60 + real * 2); d->blocking = 0; }
        else set_state(d, FS_HIT, 18 + d->limb[WR_HEAD] / 20);
        m->hit_stop = 3; if (name) say(m, name); return;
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
    if (d->state == FS_SUBHELD) { set_state(d, FS_IDLE, 1); if (escaped) spirit_add(m, d, 10); }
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
    if ((m->dom_t % 10) == 0) m->dom_meter += d->limb[m->dom_part] / 30 + (d->hp < d->max_hp / 4 ? 3 : 0);   /* a worn-down limb, a beaten man: he taps */
    if ((m->dom_t % 20) == 0) { d->hp -= 1; if (d->hp < 0) d->hp = 0; d->limb[m->dom_part] += 1; d->sweat += 1; spirit_add(m, a, 1); m->hit_stop = 0; }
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
        if (a->move == MV_WHIP) {                          /* a whip from the roster's slot: send him into the ropes */
            if (t->state == FS_HELD || is_standing(t)) { float dx = sinf(a->yaw), dz = -cosf(a->yaw); set_state(t, FS_WHIP, 1); t->whip_t = 0; t->whip_dx = dx; t->whip_dz = dz; t->whip_bounced = 0; t->whip_by = who; say(m, "IRISH WHIP"); }
            return;
        }
        int ranged = M->type == WR_TOP || M->type == WR_RUN || M->type == WR_GROUND;
        if (distf(a, t) <= M->range / 10.0f + (ranged ? 0.8f : 0.3f)) {
            if (M->type == WR_SUBMISSION && m->type != WR_TLC && m->dom_a < 0) { m->dom_part = M->part; begin_dom(m, who, a->target); return; }   /* standing holds and ground holds (leg lock on a downed man) */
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

/* ---------------------------------------------------------------- AKI tie-up
 * Tap A: a weak grapple (collar-and-elbow). Hold A: a strong grapple. Once locked up the winner has about a second to pick
 * the move with A or B and a direction (weak set, or the wrestler's own strong moves; from behind, his back grapple; with
 * SPECIAL, B in a strong grapple is the finisher; Z whips him into the ropes). The man caught in it can press R early to
 * reverse the tie-up. Do nothing and he breaks free. */
#define LOCK_WINDOW 54
static void start_lock(WrMatch *m, int who, int strong) {
    WrFighter *a = &m->f[who];
    if (a->target < 0) return;
    WrFighter *t = &m->f[a->target];
    if (!is_standing(t) || distf(a, t) > 1.75f) return;
    if (t->state == FS_HELD || t->state == FS_LOCK || t->state == FS_LOCKED || t->state == FS_CLIMB || t->state == FS_WHIP || t->state == FS_SUB || t->state == FS_SUBHELD) return;
    if ((t->state == FS_STRIKE || t->state == FS_GRAPPLE) && t->t < 6) return;      /* he is already moving: no hold to take */
    int back = facing_dot(t, a) < -0.3f;                  /* he has his back to us */
    face(a, t->x, t->z);
    float fx = sinf(a->yaw), fz = -cosf(a->yaw);
    t->x = a->x + fx * 0.9f; t->z = a->z + fz * 0.9f;
    t->yaw = back ? a->yaw : a->yaw + 3.14159265f;
    {   /* a tie-up on the ropes walks back toward the middle, so the throw (and the pin after it) is not on the ropes */
        float lim = 3.9f, ex = 0, ez = 0;
        float mx = fabsf(a->x) > fabsf(t->x) ? a->x : t->x, mz = fabsf(a->z) > fabsf(t->z) ? a->z : t->z;
        if (mx > lim) ex = lim - mx; else if (mx < -lim) ex = -lim - mx;
        if (mz > lim) ez = lim - mz; else if (mz < -lim) ez = -lim - mz;
        if (fabsf(a->x) < 5.35f && fabsf(a->z) < 5.35f) { a->x += ex; a->z += ez; t->x += ex; t->z += ez; }
    }
    set_state(a, FS_LOCK, LOCK_WINDOW); a->lock_t = 0; a->lock_strong = strong || t->state == FS_DAZED; a->lock_back = back;
    set_state(t, FS_LOCKED, LOCK_WINDOW); t->lock_t = 0; t->last_hit_by = who; t->blocking = 0;
}
static void start_whip(WrMatch *m, int who, int x, int y) {
    WrFighter *a = &m->f[who], *t = &m->f[a->target];
    float dx = x / 100.0f, dz = -y / 100.0f, l = sqrtf(dx * dx + dz * dz);
    if (l < 0.2f) { dx = sinf(a->yaw); dz = -cosf(a->yaw); } else { dx /= l; dz /= l; }
    set_state(a, FS_IDLE, 1); set_state(t, FS_WHIP, 1);
    t->whip_t = 0; t->whip_dx = dx; t->whip_dz = dz; t->whip_bounced = 0; t->whip_by = who; t->yaw = atan2f(dx, -dz);
    spirit_add(m, a, 2); say(m, "IRISH WHIP");
}
static void step_whip(WrMatch *m, int who) {
    WrFighter *f = &m->f[who];
    f->whip_t++;
    f->x += f->whip_dx * 0.075f; f->z += f->whip_dz * 0.075f;
    if (!f->whip_bounced && (fabsf(f->x) > 4.55f || fabsf(f->z) > 4.55f)) {      /* off the ropes and back */
        f->whip_bounced = f->whip_t; f->whip_dx = -f->whip_dx; f->whip_dz = -f->whip_dz; f->yaw = atan2f(f->whip_dx, -f->whip_dz);
    }
    f->x = clampf(f->x, -4.9f, 4.9f); f->z = clampf(f->z, -4.9f, 4.9f);
    /* he runs back across the ring; the far ropes, or about two seconds, stop him */
    if (f->whip_t > 240 || (f->whip_bounced && f->whip_t - f->whip_bounced > 20 && (fabsf(f->x) > 4.55f || fabsf(f->z) > 4.55f))) set_state(f, FS_IDLE, 1);
}
/* the move a locked-up wrestler picks: A or B, with the stick */
static int lock_move(WrMatch *m, WrFighter *a, const WrInput *in, int useb) {
    const WrWrestler *w = &m->roster[a->id];
    int ax = in->x < 0 ? -in->x : in->x, ay = in->y < 0 ? -in->y : in->y, dir = (ax < 30 && ay < 30) ? 0 : ax > ay ? (in->x > 0 ? 4 : 3) : (in->y > 0 ? 1 : 2);
    int mv;
    if (a->lock_back) mv = useb ? MV_ELBOW : w->moves[6];
    else if (a->lock_strong) {
        if (useb) mv = a->special_t > 0 ? (w->finisher < WR_MOVE_COUNT ? w->finisher : 18) : w->moves[11];
        else mv = w->moves[2 + (dir == 0 ? 0 : dir == 1 ? 1 : dir == 2 ? 0 : dir == 3 ? 2 : 3)];
    } else {
        static const int WA[5] = { MV_HEADLOCK, MV_HIPTOSS, MV_SNAPMARE, MV_ARMWRENCH, MV_ARMWRENCH };
        static const int WB[5] = { MV_KNEELIFT, MV_HEADBUTT, MV_ELBOW, MV_ELBOW, MV_ELBOW };
        mv = useb ? WB[dir] : WA[dir];
    }
    if (mv >= WR_MOVE_TOTAL || (mv >= WR_MOVE_COUNT && mv < MV_HEADLOCK)) mv = a->lock_strong ? 7 : MV_HEADLOCK;
    if (mv == MV_WHIP) mv = a->lock_strong ? 7 : MV_HEADLOCK;
    return mv;
}
static void step_lock(WrMatch *m, int who) {
    WrFighter *a = &m->f[who];
    WrFighter *t = a->target >= 0 ? &m->f[a->target] : 0;
    if (!t || t->state != FS_LOCKED) { set_state(a, FS_IDLE, 1); return; }
    a->lock_t++; a->t = a->lock_t;
    if (a->lock_t > LOCK_WINDOW) {                         /* he waited too long: shoved off */
        set_state(t, FS_IDLE, 1); set_state(a, FS_HIT, 12); say(m, "BROKE THE HOLD");
    }
}
/* a downed opponent: is the attacker nearer his head or his feet? (lying, his head is behind where he faced) */
static int at_head(const WrFighter *a, const WrFighter *t) {
    float hx = t->x - sinf(t->yaw) * 0.8f, hz = t->z + cosf(t->yaw) * 0.8f, fx = t->x + sinf(t->yaw) * 0.8f, fz = t->z - cosf(t->yaw) * 0.8f;
    float dh = (a->x - hx) * (a->x - hx) + (a->z - hz) * (a->z - hz), df = (a->x - fx) * (a->x - fx) + (a->z - fz) * (a->z - fz);
    return dh <= df;
}

static void step_human(WrMatch *m, int who, const WrInput *in) {
    WrFighter *f = &m->f[who];
    if (f->frozen || f->state == FS_LOSE || f->state == FS_WIN) return;
    if (in->z_edge) f->rev_frame = m->frames + 1;
    if (f->state == FS_SUB || f->state == FS_SUBHELD || f->state == FS_PINNED) {
        if (in->a && !f->prev_a) f->pin_mash++;
        if (in->b && !f->prev_b) f->pin_mash++;
        f->prev_a = in->a; f->prev_b = in->b;
        return;
    }
    if (f->state == FS_DOWN) {
        if (in->a || in->b) { if (f->t > 30) set_state(f, FS_GETUP, 20); }
        return;
    }
    if (f->state == FS_LOCKED) {                          /* caught: one early R can turn the tie-up around */
        int at = -1; for (int j = 0; j < m->n; j++) if (m->f[j].state == FS_LOCK && m->f[j].target == who) at = j;
        if (at < 0) { set_state(f, FS_IDLE, 1); return; }
        WrFighter *a = &m->f[at];
        if (in->z_edge && f->lock_t == 0 && a->lock_t <= 20) {
            f->lock_t = -1;                               /* one try per tie-up */
            int chance = 25 + f->technique / 3 + (f->spirit - a->spirit) / 4 + (f->special_t > 0 ? 30 : 0) - (a->lock_strong ? 15 : 0);
            if ((int)(wr_rand() % 100u) < chance) {
                set_state(f, FS_LOCK, LOCK_WINDOW); f->lock_t = 0; f->lock_strong = 0; f->lock_back = 0; f->target = at;
                set_state(a, FS_LOCKED, LOCK_WINDOW); a->lock_t = -1;
                spirit_add(m, f, 6); spirit_add(m, a, -4); say(m, "REVERSAL!"); m->camera_mode = 2; m->camera_t = 24;
            }
        }
        return;
    }
    if (f->state == FS_LOCK) {
        if (f->lock_t < 4) return;
        WrFighter *t = &m->f[f->target];
        if (in->run && !in->a && !in->b && !f->lock_strong && !f->lock_back) { start_whip(m, who, in->x, in->y); return; }
        if (in->a || in->b) {
            int mv = lock_move(m, f, in, in->b && !in->a);
            const WrMove *M = wr_move(mv);
            set_state(f, FS_IDLE, 1);
            if (M && !(M->type == WR_GRAPPLE || M->type == WR_BACK || M->type == WR_SUBMISSION || M->type == WR_FINISHER)) set_state(t, FS_IDLE, 1);
            else set_state(t, FS_IDLE, 1);
            begin_move(m, who, mv);
        }
        return;
    }
    if (f->state == FS_PIN || f->state == FS_GRAPPLE || f->state == FS_STRIKE || f->state == FS_HIT || f->state == FS_GETUP || f->state == FS_WHIP || f->state == FS_DAZED) { f->ah = f->bh = 0; return; }
    f->blocking = in->z && can_act(f);
    if (in->z_edge) { f->reversing = 14; f->reversal_t = 38 + f->technique / 2 + m->difficulty * 4; }
    if (f->reversing > 0) f->reversing--;
    if (in->start) return;
    if (in->pin) { begin_pin(m, who); return; }
    if (in->climb && m->type == WR_TLC) { if (can_act(f)) tlc_use(m, who); return; }
    if (in->climb && fabsf(f->x) > 4.2f && fabsf(f->z) > 4.2f) {
        f->climbing = who; set_state(f, FS_CLIMB, 1); f->climb_t = 0; say(m, "CLIMB!"); return;
    }
    if (in->taunt && can_act(f)) { set_state(f, FS_TAUNT, 40); spirit_add(m, f, f->special_t > 0 ? 8 : 10); return; }
    f->target = pick_target(m, who);
    if (f->target < 0) return;
    WrFighter *t = &m->f[f->target];
    const WrWrestler *w = &m->roster[f->id];
    if (can_act(f) && (in->a || in->b)) {
        float d = distf(f, t);
        /* immediate actions: a downed man, a running attack, a whipped man coming back off the ropes */
        if (t->state == FS_DOWN && d <= 2.3f) {
            int corner = fabsf(f->x) > 4.1f && fabsf(f->z) > 4.1f;
            if (in->b) { begin_move(m, who, corner ? (w->moves[8] < WR_MOVE_COUNT ? w->moves[8] : 16) : MV_STOMP); return; }
            int ropes = fabsf(t->x) > 4.4f || fabsf(t->z) > 4.4f;
            if ((at_head(f, t) || ropes) && !in->x && !in->y && d <= 1.8f) {   /* A at the head (or anywhere by the ropes): pull him up into a tie-up */
                set_state(t, FS_DAZED, 40); face(f, t->x, t->z); start_lock(m, who, 0); if (f->state == FS_LOCK) say(m, "PULLED UP"); return;
            }
            begin_move(m, who, at_head(f, t) ? (w->moves[7] < WR_MOVE_COUNT ? w->moves[7] : 13) : MV_LEGLOCK); return;
        }
        if (t->state == FS_WHIP && t->whip_bounced && d <= 2.4f) {
            set_state(t, FS_IDLE, 1); begin_move(m, who, in->b ? (w->moves[10] < WR_MOVE_COUNT ? w->moves[10] : 4) : MV_SLAM); return;
        }
        if (f->state == FS_RUN || (in->run && (in->x || in->y))) { begin_move(m, who, w->moves[10] < WR_MOVE_COUNT ? w->moves[10] : 4); return; }
        if (in->a) f->ah = 1;
        if (in->b) f->bh = 1;
    }
    /* tap or hold: A = grapple, B = strike. A release before 10 frames is the weak one; held to 10 it is the strong one. */
    if (f->ah > 0) {
        if (in->a_held && f->ah < 10) f->ah++;
        if (f->ah >= 10) { f->ah = 0; start_lock(m, who, 1); return; }
        if (!in->a_held) { f->ah = 0; start_lock(m, who, 0); return; }
    }
    if (f->bh > 0) {
        if (in->b_held && f->bh < 10) f->bh++;
        if (f->bh >= 10) { f->bh = 0; begin_move(m, who, w->moves[1] < WR_MOVE_COUNT ? w->moves[1] : 2); return; }
        if (!in->b_held) { f->bh = 0; begin_move(m, who, w->moves[0] < WR_MOVE_COUNT ? w->moves[0] : 0); return; }
    }
    if (f->ah > 0 || f->bh > 0) return;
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
    if (f->state == FS_PINNED) {        /* AKI: a beaten wrestler kicks out slower; damage and low spirit decide the pin */
        int dmg = f->max_hp > 0 ? (f->max_hp - f->hp) * 100 / f->max_hp : 0;
        int every = 2 + dmg * dmg * 14 / 10000 + (100 - f->spirit) / 40 - m->difficulty; if (every < 2) every = 2;
        out->a = ((m->frames + who) % every) == 0;
        return;
    }
    if (f->state == FS_SUB || f->state == FS_SUBHELD) {       /* mash rate rises with CPU level and falls with a long hold */
        int every = 7 - m->difficulty * 2 - (f->state == FS_SUB ? f->technique / 60 : f->endurance / 60); if (every < 2) every = 2;
        out->a = ((m->frames + who) % every) == 0 && rr(100) < 70 + m->difficulty * 10;
        return;
    }
    if (f->state == FS_DOWN) { if (f->t > 45 && ((m->frames + who) & 15) == 0) out->a = 1; return; }
    if (f->state == FS_PIN || f->state == FS_WIN || f->state == FS_LOSE) return;
    if (f->ai_hold > 0) { f->ai_hold--; out->a_held = 1; return; }          /* still holding A for a strong grapple */
    if (f->ai_hold < 0) { f->ai_hold++; out->b_held = 1; return; }          /* holding B for a strong strike */
    if (f->state == FS_LOCKED) {                                             /* caught: try to reverse early */
        for (int j = 0; j < m->n; j++) if (m->f[j].state == FS_LOCK && m->f[j].target == who && m->f[j].lock_t > 2 && m->f[j].lock_t < 18 && f->lock_t == 0 && rr(100) < 4 + m->difficulty * 3) out->z_edge = 1;
        return;
    }
    if (f->state == FS_LOCK) {                                               /* locked up: pick a move after a beat */
        if (f->lock_t < 8 + (who * 5 + m->frames) % 10) return;
        int r = rr(100);
        if (f->lock_strong && f->special_t > 0) { out->b = 1; return; }
        if (!f->lock_strong && !f->lock_back && r < 18) { out->run = 1; out->x = (rr(3) - 1) * 100; out->y = out->x ? 0 : 100; return; }
        if (r < 70) out->a = 1; else out->b = 1;
        { int d = rr(5); out->x = d == 3 ? -100 : d == 4 ? 100 : 0; out->y = d == 1 ? 100 : d == 2 ? -100 : 0; }
        return;
    }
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
    if (d > 14 && !(t->state == FS_DOWN && d <= 17)) {                     /* close in to grappling range */
        out->y = 100; out->run = (d > 30 && rr(100) < 28);
        out->x = (rr(3) - 1) * 6;
        if (rr(100) < 2) out->taunt = 1;
        return;
    }
    if (t->state == FS_WHIP && t->whip_bounced && d <= 24) { if (rr(100) < 60) out->b = 1; else out->a = 1; return; }
    if (d <= 15 && can_act(f) && is_standing(t) && t->state != FS_WHIP) {
        int style = m->roster[f->id].ai_style, r = rr(100);
        if (f->special_t > 0 || t->state == FS_DAZED || r < (style == 2 || style == 4 ? 30 : 14)) { out->a = 1; out->a_held = 1; f->ai_hold = 10; return; }   /* strong grapple */
        if (r < (style == 2 ? 75 : 45)) { out->a = 1; return; }                                                                                        /* weak grapple */
        if (r < (style == 1 ? 80 : 62)) { out->b = 1; out->b_held = 1; f->ai_hold = -10; return; }                                                     /* strong strike */
        out->b = 1; return;                                                                                                                           /* weak strike */
    }
    if (d <= 17) {
        if (t->state == FS_DOWN) {
            int ropes = fabsf(t->x) > 4.4f || fabsf(t->z) > 4.4f;              /* by the ropes a pin gets broken: pull him up instead */
            if (m->type != WR_LMS && !ropes && rr(100) < 55) { out->pin = 1; return; }
            if (ropes) { out->a = 1; return; }
            out->b = rr(100) < 60; out->a = !out->b;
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
        if (f->special_t > 0 && --f->special_t == 0) f->spirit = 70;          /* SPECIAL wears off */
        if (f->state == FS_DAZED && ++f->t >= f->dur) set_state(f, FS_IDLE, 1);
        if (f->state == FS_LOCK) step_lock(m, i);
        if (f->state == FS_WHIP) step_whip(m, i);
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
