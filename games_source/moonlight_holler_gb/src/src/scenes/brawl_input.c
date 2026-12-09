#pragma bank 255
/* Dirt Road Brawler 2 - joypad reading (motions, charges, tap/hold strength) and the CPU fighters.
 *
 * Two buttons, as in Street Fighter II on the Game Boy: A punches, B kicks; a quick tap is a light attack,
 * holding the button a moment longer makes it a heavy one.  Special moves are read the moment the button
 * goes down, from the last few directions pressed (a little lenient, so the d-pad is forgiving). */

#include <gb/gb.h>
#include <stdint.h>

#include "rt/rt.h"
#include "scenes/brawl.h"

#define HOLD 7     /* frames held = heavy */
#define HIST 12
#define CHARGE 36

#define MO_QCF 1
#define MO_QCB 2
#define MO_DP 3
#define MO_HCF 4
#define MO_CBF 5
#define MO_CDU 6
#define BT_P 0
#define BT_K 1

/* special 1, 2, 3, super: motion and button, per fighter kind */
static const uint8_t mo_kind[5][4] = {
    {MO_QCF, MO_DP, MO_QCB, 0}, {MO_QCB, MO_DP, MO_QCF, 0}, {MO_HCF, MO_CBF, MO_QCF, 0},
    {MO_CBF, MO_CDU, MO_QCF, 0}, {MO_QCF, MO_DP, MO_QCF, 0}};
static const uint8_t mo_btn[5][4] = {
    {BT_P, BT_P, BT_K, BT_P}, {BT_K, BT_K, BT_K, BT_K}, {BT_P, BT_P, BT_K, BT_P},
    {BT_P, BT_K, BT_K, BT_P}, {BT_P, BT_P, BT_K, BT_P}};

typedef struct {
    uint8_t d[HIST], t[HIST];
    uint8_t n, last, clock;
    uint8_t ht[2], used[2];
    uint8_t buf, age;
    uint8_t cb, cbg, cd, cdg;
    uint8_t tap6, tap4, rel6, rel4, prevk;
} in_t;

static in_t ins[2];

void in_reset(void) BANKED {
    uint8_t i, k;
    for (i = 0; i < 2; i++) {
        in_t *s = &ins[i];
        for (k = 0; k < HIST; k++) {
            s->d[k] = 5;
            s->t[k] = 0;
        }
        s->n = 0;
        s->last = 5;
        s->clock = 0;
        s->ht[0] = s->ht[1] = 0;
        s->used[0] = s->used[1] = 1;
        s->buf = M_NONE;
        s->age = 0;
        s->cb = s->cbg = s->cd = s->cdg = 0;
        s->tap6 = s->tap4 = s->rel6 = s->rel4 = 0;
    }
}

static uint8_t numpad(uint8_t keys, uint8_t face) {
    uint8_t fwd = face ? J_RIGHT : J_LEFT;
    uint8_t back = face ? J_LEFT : J_RIGHT;
    uint8_t h = (keys & fwd) ? 2 : ((keys & back) ? 0 : 1);
    if (keys & J_UP) return (uint8_t)(7 + h);
    if (keys & J_DOWN) return (uint8_t)(1 + h);
    return (uint8_t)(4 + h);
}

/* does the recent history contain the sequence (each step later than the last), all within `win` frames,
   ending no more than 6 frames ago?  0 in the pattern = optional step skipped */
static uint8_t seq(const in_t *s, const uint8_t *pat, uint8_t len, uint8_t win) {
    uint8_t k = len, idx = s->n, seen = 0, first_t = 0;
    uint8_t start = s->clock;
    while (k) {
        uint8_t want = pat[k - 1];
        uint8_t found = 0;
        while (seen < HIST) {
            uint8_t j;
            idx = (uint8_t)(idx ? idx - 1 : HIST - 1);
            j = idx;
            seen++;
            if ((uint8_t)(start - s->t[j]) > win) return 0;
            if (k == len && (uint8_t)(start - s->t[j]) > 8 && s->d[j] != want) return 0;
            if (s->d[j] == want) {
                found = 1;
                first_t = s->t[j];
                break;
            }
        }
        if (!found) return 0;
        k--;
    }
    (void)first_t;
    return 1;
}

static const uint8_t p_qcf[] = {2, 3, 6};
static const uint8_t p_qcf2[] = {2, 6};
static const uint8_t p_qcb[] = {2, 1, 4};
static const uint8_t p_qcb2[] = {2, 4};
static const uint8_t p_dp[] = {6, 2, 3};
static const uint8_t p_dp2[] = {6, 3, 2, 3};
static const uint8_t p_hcf[] = {4, 2, 6};
static const uint8_t p_hcf2[] = {4, 1, 3, 6};
static const uint8_t p_super[] = {2, 6, 2, 6};
static const uint8_t p_super2[] = {2, 3, 6, 2, 3, 6};

static uint8_t motion(const in_t *s, uint8_t mo) {
    switch (mo) {
    case MO_QCF: return seq(s, p_qcf, 3, 18) || seq(s, p_qcf2, 2, 12);
    case MO_QCB: return seq(s, p_qcb, 3, 18) || seq(s, p_qcb2, 2, 12);
    case MO_DP: return seq(s, p_dp, 3, 18) || seq(s, p_dp2, 4, 18);
    case MO_HCF: return seq(s, p_hcf, 3, 24) || seq(s, p_hcf2, 4, 24);
    case MO_CBF: return s->cbg && (s->last == 6 || s->last == 3 || s->last == 9);
    case MO_CDU: return s->cdg && s->last >= 7;
    }
    return 0;
}

static uint8_t special_for(const in_t *s, uint8_t kind, uint8_t btn, uint8_t meter) {
    uint8_t n;
    if (meter >= BF_METER && mo_btn[kind][3] == btn && (seq(s, p_super, 4, 36) || seq(s, p_super2, 6, 40))) {
        return CMD_SUPER;
    }
    /* the uppercut motion ends where a fireball motion does, so check it first */
    for (n = 0; n < 3; n++) {
        if (mo_btn[kind][n] == btn && mo_kind[kind][n] == MO_DP && motion(s, MO_DP)) return (uint8_t)(CMD_SP1 + n);
    }
    for (n = 0; n < 3; n++) {
        if (mo_btn[kind][n] == btn && (mo_kind[kind][n] == MO_HCF || mo_kind[kind][n] >= MO_CBF) &&
            motion(s, mo_kind[kind][n])) return (uint8_t)(CMD_SP1 + n);
    }
    for (n = 0; n < 3; n++) {
        if (mo_btn[kind][n] == btn && motion(s, mo_kind[kind][n])) return (uint8_t)(CMD_SP1 + n);
    }
    return M_NONE;
}

void in_human(uint8_t i, uint8_t keys) BANKED {
    in_t *s = &ins[i];
    bf_t *f = &bf[i];
    uint8_t dir = numpad(keys, f->face);
    uint8_t b, issued = M_NONE;
    s->clock++;
    if (f->cmd == CMD_USED) {
        s->buf = M_NONE;
    }
    if (dir != s->last) {
        /* double taps: forward-neutral-forward runs, back-neutral-back hops away */
        if (dir == 6 && s->rel6 && (uint8_t)(s->clock - s->rel6) < 10) issued = CMD_DASHF;
        if (dir == 4 && s->rel4 && (uint8_t)(s->clock - s->rel4) < 10) issued = CMD_DASHB;
        if (s->last == 6 && dir == 5) s->rel6 = s->clock;
        else if (dir != 5 && dir != 6) s->rel6 = 0;
        if (s->last == 4 && dir == 5) s->rel4 = s->clock;
        else if (dir != 5 && dir != 4) s->rel4 = 0;
        s->d[s->n] = dir;
        s->t[s->n] = s->clock;
        s->n = (uint8_t)(s->n + 1 == HIST ? 0 : s->n + 1);
        s->last = dir;
    }
    /* charge: hold back (or down) a while; the charge is kept for a few frames after letting go */
    if (dir == 4 || dir == 1 || dir == 7) {
        if (s->cb < 255) s->cb++;
        if (s->cb >= CHARGE) s->cbg = 10;
    } else {
        s->cb = 0;
        if (s->cbg) s->cbg--;
    }
    if (dir <= 3) {
        if (s->cd < 255) s->cd++;
        if (s->cd >= CHARGE) s->cdg = 10;
    } else {
        s->cd = 0;
        if (s->cdg) s->cdg--;
    }
    f->dir = dir;
    f->pad = keys;
    s->prevk = keys;
    if (f->st == S_DIZZY) {
        /* mash to shake it off */
        if ((keys & ~s->prevk) & (J_A | J_B | J_LEFT | J_RIGHT)) {
            if (f->tmr > 3) f->tmr = (uint8_t)(f->tmr - 3);
        }
        s->prevk = keys;
        return;
    }
    for (b = 0; b < 2; b++) {
        uint8_t mask = b ? J_B : J_A;
        if (keys & mask) {
            if (!s->ht[b]) {
                /* just pressed: a special? */
                uint8_t sp = special_for(s, f->kind, b, f->meter);
                s->used[b] = 0;
                if (sp != M_NONE) {
                    issued = sp;
                    s->used[b] = 1;
                }
            }
            if (s->ht[b] < 255) s->ht[b]++;
            if (s->ht[b] == HOLD && !s->used[b]) {
                issued = b ? M_HK : M_HP;
                s->used[b] = 1;
            }
        } else {
            if (s->ht[b] && !s->used[b]) {
                issued = b ? M_LK : M_LP;
            }
            s->ht[b] = 0;
            s->used[b] = 1;
        }
    }
    /* a small buffer: a command waits up to 8 frames for the fighter to be able to do it */
    if (issued != M_NONE) {
        s->buf = issued;
        s->age = 0;
    } else if (s->buf != M_NONE && ++s->age > 8) {
        s->buf = M_NONE;
    }
    f->cmd = s->buf;
}

/* ---------------- CPU ---------------- */

typedef struct {
    uint8_t wait, hold_dir, hold_t, plan, plan_step, react, age;
} ai_t;
static ai_t ais[2];

static uint8_t chance(uint8_t pct) {
    return (uint8_t)((uint16_t)rt_random() * 100 >> 8) < pct;
}

static int16_t gap_px(void) {
    int16_t g = (bf[1].x - bf[0].x) >> 4;
    return g < 0 ? (int16_t)-g : g;
}

static const uint8_t has_proj[5] = {1, 0, 0, 1, 1};

/* plans: short strings of commands the CPU feeds in, one every few frames */
#define PL_NONE 0
#define PL_JAB3 1   /* LP, LP, special */
#define PL_LOWS 2   /* CLK, CLK, sweep */
#define PL_JUMPIN 3 /* jump forward, heavy kick, then a heavy punch on landing */

static void act(bf_t *f, uint8_t dir, uint8_t cmd, uint8_t hold) {
    ai_t *a = &ais[f - bf];
    a->hold_dir = dir;
    a->hold_t = hold;
    if (cmd != M_NONE) {
        f->cmd = cmd;
        a->age = 0;
    }
}

void ai_think(uint8_t i, uint8_t level) BANKED {
    bf_t *f = &bf[i];
    bf_t *o = &bf[i ^ 1];
    ai_t *a = &ais[i];
    int16_t g = gap_px();
    uint8_t lv = level > 5 ? 5 : level;
    uint8_t block_pct = (uint8_t)(18 + lv * 14);
    uint8_t think = (uint8_t)(14 - lv * 2);
    uint8_t away = f->face ? J_LEFT : J_RIGHT;
    uint8_t keys = 0;
    if (f->cmd == CMD_USED || ++a->age > 12) {
        f->cmd = M_NONE;
        a->age = 0;
    }

    if (br_train) {
        /* training dummy: stands still (or blocks everything when set to) */
        f->dir = br_train == 2 ? 4 : 5;
        f->pad = br_train == 2 ? away : 0;
        f->cmd = M_NONE;
        return;
    }
    if (f->st == S_DIZZY) {
        if (chance((uint8_t)(10 + lv * 8)) && f->tmr > 3) f->tmr -= 2;
        f->dir = 5;
        f->pad = 0;
        return;
    }
    /* reacting to danger: block what is coming (if quick enough), anti-air jump-ins */
    if (a->react) {
        a->react--;
    } else if (core_can_act(i) || f->st == S_BLOCK) {
        uint8_t danger = (core_move_active(i ^ 1) && g < 70) || (pj[i ^ 1].life && ((pj[i ^ 1].x > f->x) == (pj[i ^ 1].vx < 0)));
        if (o->y > 0 && g < 64 && (o->vx != 0) && f->y == 0 && core_can_act(i) && chance((uint8_t)(8 + lv * 12))) {
            /* anti-air */
            if (f->kind == 2) act(f, 3, M_HP, 6);      /* Bubba: crouching uppercut */
            else if (f->kind == 3 && chance(50)) act(f, 2, CMD_SP2, 6);
            else act(f, 5, chance(60) ? CMD_SP2 : M_HP, 4), f->dir = chance(50) ? 2 : 5;
            if (f->cmd == M_HP) a->hold_dir = 2;
            a->wait = (uint8_t)(10 + (rt_random() & 7));
        } else if (danger && chance(block_pct)) {
            act(f, core_move_low(i ^ 1) || (lv > 2 && chance(30)) ? 1 : 4, M_NONE, 14);
            a->wait = 6;
            a->react = 4;
        } else if (danger) {
            a->react = (uint8_t)(12 - lv * 2);
        }
    }
    if (a->hold_t) {
        a->hold_t--;
    } else {
        a->hold_dir = 5;
    }
    if (a->wait) {
        a->wait--;
    } else if (core_can_act(i)) {
        uint8_t r = rt_random();
        a->wait = (uint8_t)(think + (r & 7));
        if (f->meter >= BF_METER && chance((uint8_t)(20 + lv * 10))) {
            if (has_proj[f->kind] ? g > 40 : g < 44) {
                act(f, 5, CMD_SUPER, 0);
                goto out;
            }
        }
        if (o->st == S_DIZZY) {
            if (g > 24) act(f, 6, M_NONE, 8);
            else act(f, 5, chance(50) ? CMD_SP2 : M_HP, 0);
        } else if (o->st == S_DOWN) {
            act(f, chance(50) ? 6 : 4, M_NONE, 8);
        } else if (g > 96) {
            if (has_proj[f->kind] && chance(55)) act(f, 5, CMD_SP1, 0);
            else if (chance(30)) act(f, 6, CMD_DASHF, 2), a->hold_dir = 6, a->hold_t = 16;
            else act(f, 6, M_NONE, 14);
        } else if (g > 44) {
            if (has_proj[f->kind] && chance(30)) act(f, 5, CMD_SP1, 0);
            else if (chance(18 + lv * 4)) act(f, 9, M_NONE, 3), a->plan = PL_JUMPIN, a->plan_step = 0;
            else if (f->kind == 2 && chance(30)) act(f, 5, CMD_SP2, 0);           /* barrel roll */
            else if (f->kind == 3 && chance(25)) act(f, 5, CMD_SP3, 0);           /* sting slide */
            else if (f->kind == 4 && chance(25)) act(f, 5, CMD_SP3, 0);           /* shoulder charge */
            else if (chance(25)) act(f, 4, M_NONE, 10);
            else act(f, 6, M_NONE, 12);
        } else {
            uint8_t pick = (uint8_t)(r % 10);
            if (g < 24 && chance(10 + lv * 5)) act(f, 6, f->kind == 2 && chance(60) ? CMD_SP1 : M_THROW, 0);
            else if (pick < 3) act(f, 5, M_LP, 0), a->plan = PL_JAB3, a->plan_step = 0;
            else if (pick < 5) act(f, 2, M_LK, 4), a->plan = PL_LOWS, a->plan_step = 0;
            else if (pick < 6) act(f, 5, M_HK, 0);
            else if (pick < 7) act(f, 5, CMD_SP3, 0);
            else if (pick < 8) act(f, 4, M_NONE, 12);
            else act(f, 2, M_HK, 4);
        }
    } else if (a->plan && (f->st == S_MOVE || f->st == S_AIR || core_can_act(i))) {
        /* follow-ups land in the cancel window because the core keeps the command until it fits */
        if (a->plan == PL_JAB3) {
            if (f->st == S_MOVE && f->hits_done && f->mt > 3) {
                a->plan_step++;
                act(f, 5, a->plan_step < 2 ? M_LP : (chance(50) ? CMD_SP1 : M_HP), 0);
                if (a->plan_step >= 2) a->plan = PL_NONE;
            } else if (core_can_act(i)) {
                a->plan = PL_NONE;
            }
        } else if (a->plan == PL_LOWS) {
            if (f->st == S_MOVE && f->hits_done && f->mt > 3) {
                a->plan_step++;
                act(f, 2, a->plan_step < 2 ? M_LK : M_HK, 4);
                if (a->plan_step >= 2) a->plan = PL_NONE;
            } else if (core_can_act(i)) {
                a->plan = PL_NONE;
            }
        } else if (a->plan == PL_JUMPIN) {
            if (f->st == S_AIR && f->vy < 10 && !f->air_used) {
                act(f, 5, M_HK, 0);
            } else if (f->st == S_IDLE && a->plan_step == 0) {
                a->plan_step = 1;
                act(f, 5, M_HP, 0);
                a->plan = PL_NONE;
            }
        }
    }
out:
    /* turn the plan into joypad state, so blocking works the same as for a player */
    f->dir = a->hold_dir;
    if (f->dir == 4 || f->dir == 1 || f->dir == 7) keys |= away;
    if (f->dir == 6 || f->dir == 3 || f->dir == 9) keys |= (uint8_t)(away == J_LEFT ? J_RIGHT : J_LEFT);
    if (f->dir <= 3) keys |= J_DOWN;
    if (f->dir >= 7) keys |= J_UP;
    f->pad = keys;
}
