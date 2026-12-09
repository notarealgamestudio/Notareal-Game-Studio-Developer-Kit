#pragma bank 255
/* Dirt Road Brawler 2 - the fight itself: frame data, physics, hits, blocks, throws, projectiles.
 *
 * Design notes (from the public documentation of Street Fighter II / Alpha and Mortal Kombat II / 3):
 *  - every attack has startup, active and recovery frames; it can only hit during the active ones
 *  - hits freeze both fighters for a few frames ("hit stop") and push the victim back; a cornered victim
 *    pushes the attacker away instead
 *  - normal attacks that connect (hit or block) can be cancelled into a special; light attacks chain
 *  - hold away to block: standing blocks jump-ins (overheads), crouching blocks low attacks
 *  - specials do chip damage through a block; throws cannot be blocked
 *  - damage stuns; too much stun in a short time leaves you dizzy
 *  - Mortal Kombat: the crouching heavy punch is a launching uppercut, falling opponents can be juggled
 *    (three times), a run (double tap forward)
 *  - Alpha: a super meter filled by attacking and being hit, a back dash with a moment of invulnerability */

#include <gb/gb.h>
#include <stdint.h>

#include "scenes/brawl.h"
#include "scenes/brawl_gen.h"

#define F_LOW 0x0001
#define F_HIGH 0x0002
#define F_KD 0x0004
#define F_LAUNCH 0x0008
#define F_PROJ 0x0010
#define F_SPEC 0x0020
#define F_INV 0x0040
#define F_MULTI 0x0080
#define F_THROW 0x0100
#define F_CANCEL 0x0200
#define F_CHAIN 0x0400
#define F_AIR 0x0800
#define F_ARMOR 0x1000
#define F_LOWPRO 0x2000
#define F_SUPER 0x4000
#define F_HEAVY 0x8000

typedef struct {
    uint8_t p0, p1, p2;
    uint8_t su, ac, re;
    uint8_t dmg, hs, bs, push;
    int8_t rx;
    uint8_t rw;
    int8_t ylo;
    uint8_t yhi;
    uint16_t fl;
    int8_t vx, vy;
} mv_t;

static const mv_t moves[M_COUNT] = {
    /* LP  */ {PO_IDLE1, PO_LP, PO_LP, 3, 3, 7, 5, 14, 10, 22, 6, 15, 26, 40, F_CANCEL | F_CHAIN, 0, 0},
    /* HP  */ {PO_WIND, PO_HP, PO_HP, 6, 4, 15, 11, 19, 14, 30, 8, 17, 24, 40, F_CANCEL | F_HEAVY, 4, 0},
    /* LK  */ {PO_IDLE1, PO_LK, PO_LK, 4, 3, 9, 6, 15, 11, 22, 4, 17, 10, 28, F_CANCEL | F_CHAIN, 0, 0},
    /* HK  */ {PO_LK, PO_HK, PO_HK, 8, 5, 16, 13, 21, 15, 32, 6, 20, 22, 42, F_HEAVY, 0, 0},
    /* CLP */ {PO_CROUCH, PO_CLP, PO_CLP, 3, 3, 7, 4, 13, 10, 18, 6, 15, 14, 26, F_CANCEL | F_CHAIN, 0, 0},
    /* CHP */ {PO_CROUCH, PO_CHP, PO_CHP, 5, 5, 19, 12, 0, 14, 20, 0, 15, 20, 56, F_CANCEL | F_LAUNCH | F_KD | F_HEAVY, 0, 0},
    /* CLK */ {PO_CROUCH, PO_CLK, PO_CLK, 4, 3, 9, 5, 14, 10, 18, 6, 17, 0, 10, F_LOW | F_CANCEL | F_CHAIN, 0, 0},
    /* CHK */ {PO_CROUCH, PO_CHK, PO_CHK, 7, 4, 19, 11, 0, 14, 22, 4, 23, 0, 8, F_LOW | F_KD | F_CANCEL | F_HEAVY, 0, 0},
    /* JLP */ {PO_JUMP, PO_JP, PO_JP, 4, 10, 0, 6, 15, 10, 16, 2, 15, 4, 28, F_HIGH | F_AIR, 0, 0},
    /* JHP */ {PO_JUMP, PO_JP, PO_JP, 6, 6, 0, 11, 20, 14, 20, 2, 17, 4, 30, F_HIGH | F_AIR | F_HEAVY, 0, 0},
    /* JLK */ {PO_JUMP, PO_JK, PO_JK, 4, 12, 0, 6, 15, 10, 16, 2, 17, -2, 18, F_HIGH | F_AIR, 0, 0},
    /* JHK */ {PO_JUMP, PO_JK, PO_JK, 6, 7, 0, 12, 20, 14, 20, 2, 21, -4, 18, F_HIGH | F_AIR | F_HEAVY, 0, 0},
    /* THR */ {PO_GRAB, PO_GRAB, PO_GRAB, 2, 2, 22, 18, 0, 0, 0, 0, 0, 0, 0, F_THROW | F_KD, 0, 0},
    /* Duke: Corn Toss, Haymaker, Hay Hook, Harvest Moon */
    {PO_WIND, PO_SP1, PO_SP1, 10, 2, 26, 10, 16, 12, 24, 0, 0, 0, 0, F_PROJ | F_SPEC, 0, 0},
    {PO_WIND, PO_SP2, PO_SP2, 3, 12, 20, 16, 0, 14, 20, 0, 17, 20, 60, F_INV | F_LAUNCH | F_KD | F_SPEC, 12, 64},
    {PO_CROUCH, PO_SP3, PO_SP3, 8, 10, 14, 12, 18, 13, 24, 4, 17, 14, 36, F_HIGH | F_SPEC, 40, 28},
    {PO_WIND, PO_SP1, PO_SP1, 6, 2, 30, 7, 14, 10, 16, 0, 0, 0, 0, F_PROJ | F_SPEC | F_SUPER | F_INV, 0, 0},
    /* Mae: Twister, Swallow Kick, Hundred Hoof, Thunder Hooves */
    {PO_CROUCH, PO_SP3, PO_SP3, 6, 24, 14, 5, 14, 10, 14, -18, 38, 14, 32, F_MULTI | F_SPEC, 28, 20},
    {PO_CROUCH, PO_SP2, PO_SP2, 3, 10, 22, 15, 0, 14, 20, 0, 17, 20, 60, F_INV | F_LAUNCH | F_KD | F_SPEC, 8, 72},
    {PO_LK, PO_HK, PO_LK, 5, 24, 14, 3, 12, 9, 10, 4, 21, 16, 36, F_MULTI | F_SPEC, 0, 0},
    {PO_CROUCH, PO_SP3, PO_SP3, 4, 40, 18, 4, 14, 10, 12, -18, 38, 8, 36, F_MULTI | F_SPEC | F_SUPER | F_INV, 36, 0},
    /* Bubba: Hog Tie, Barrel Roll, Belly Bump, Hog Wild */
    {PO_WIND, PO_GRAB, PO_GRAB, 4, 3, 30, 26, 0, 0, 0, 0, 0, 0, 0, F_THROW | F_SPEC | F_KD, 0, 0},
    {PO_CROUCH, PO_SP2, PO_SP2, 6, 28, 16, 14, 0, 14, 24, 0, 19, 0, 22, F_KD | F_SPEC | F_LOWPRO, 44, 0},
    {PO_WIND, PO_SP3, PO_SP3, 9, 6, 18, 12, 20, 14, 48, 0, 19, 14, 38, F_SPEC | F_ARMOR, 30, 0},
    {PO_RUN, PO_GRAB, PO_GRAB, 6, 24, 24, 40, 0, 0, 0, 0, 0, 0, 0, F_THROW | F_SPEC | F_SUPER | F_KD | F_INV, 40, 0},
    /* Lulu: Bee Line, Kite Kick, Sting Slide, Swarm */
    {PO_WIND, PO_SP1, PO_SP1, 8, 2, 20, 9, 15, 11, 22, 0, 0, 0, 0, F_PROJ | F_SPEC, 0, 0},
    {PO_CROUCH, PO_SP2, PO_SP2, 2, 10, 24, 16, 0, 14, 20, -4, 23, 16, 60, F_INV | F_LAUNCH | F_KD | F_SPEC, 6, 72},
    {PO_CROUCH, PO_SP3, PO_SP3, 6, 14, 16, 11, 0, 14, 20, 6, 21, 0, 10, F_LOW | F_KD | F_SPEC | F_LOWPRO, 48, 0},
    {PO_WIND, PO_SP1, PO_SP1, 6, 2, 28, 6, 14, 10, 16, 0, 0, 0, 0, F_PROJ | F_SPEC | F_SUPER | F_INV, 0, 0},
    /* Big Jim: Jug Toss, Moonshine Uppercut, Shoulder Charge, Jug Volley */
    {PO_WIND, PO_SP1, PO_SP1, 10, 2, 24, 13, 18, 12, 24, 0, 0, 0, 0, F_PROJ | F_SPEC, 0, 0},
    {PO_WIND, PO_SP2, PO_SP2, 3, 12, 20, 18, 0, 14, 20, 0, 17, 20, 60, F_INV | F_LAUNCH | F_KD | F_SPEC, 12, 64},
    {PO_RUN, PO_SP3, PO_SP3, 8, 16, 16, 14, 0, 14, 30, 4, 19, 10, 40, F_KD | F_SPEC | F_ARMOR, 48, 0},
    {PO_WIND, PO_SP1, PO_SP1, 6, 2, 30, 7, 14, 10, 16, 0, 0, 0, 0, F_PROJ | F_SPEC | F_SUPER | F_INV, 0, 0},
};

/* per fighter kind: Duke, Mae, Bubba, Lulu, Big Jim */
static const uint8_t walk_f[5] = {20, 24, 15, 21, 18};
static const uint8_t walk_b[5] = {16, 20, 12, 17, 14};
static const uint8_t run_v[5] = {40, 46, 34, 42, 38};
static const uint8_t jump_x[5] = {26, 30, 20, 26, 24};
static const uint8_t jump_y[5] = {80, 84, 74, 82, 78};
static const uint8_t half_w[5] = {9, 8, 11, 8, 10};
static const uint8_t dmg_mul[5] = {16, 16, 18, 15, 19}; /* sixteenths */
static const int8_t su_adj[5] = {0, -1, 1, 0, 0};
static const uint8_t throw_r[5] = {26, 24, 32, 24, 28};
/* projectiles: tile, speed (1/16 px a frame), hits - for special 1 and the super */
static const uint8_t pj_tile[5][2] = {{FX_CORN0, FX_MOON0}, {0, 0}, {0, 0}, {FX_BEE0, FX_BEE0}, {FX_JUG0, FX_MOON0}};
static const uint8_t pj_speed[5][2] = {{36, 40}, {0, 0}, {0, 0}, {44, 30}, {32, 40}};
static const uint8_t pj_hits[5][2] = {{1, 5}, {0, 0}, {0, 0}, {1, 5}, {1, 5}};

bf_t bf[2];
pj_t pj[2];
fx_t fx[2];
uint8_t br_hitstop, br_flash, br_cam, br_shake, br_last_hit, br_frame, br_sound, br_finish, br_hoedown, br_train;

#define GRAV 4
#define X16(px) ((int16_t)(px) << 4)
#define STAGE_L X16(14)
#define STAGE_R X16(242)
#define MAX_GAP X16(132)

static int16_t absd(int16_t v) {
    return v < 0 ? (int16_t)-v : v;
}

static int8_t fdir(const bf_t *f) {
    return f->face ? 1 : -1;
}

void core_reset(uint8_t round) BANKED {
    uint8_t i;
    for (i = 0; i < 2; i++) {
        bf_t *f = &bf[i];
        f->x = X16(i ? 168 : 88);
        f->y = f->vx = f->vy = 0;
        f->face = i ? 0 : 1;
        f->st = S_FROZEN;
        f->mv = M_NONE;
        f->mt = f->tmr = 0;
        f->hp = BF_HP;
        if (!round) {
            f->meter = 0;
            f->wins = 0;
        }
        f->stun = f->stun_cool = f->hits_done = f->multi = f->combo = f->juggle = f->soft = f->dizzied = 0;
        f->pose = PO_IDLE0;
        f->inv = f->crouch = f->air_used = 0;
        f->dir = 5;
        f->cmd = M_NONE;
        f->combo_dmg = f->shake = f->armor_hits = f->chain = f->jdir = f->guard = 0;
        pj[i].life = 0;
        fx[i].t = 0;
    }
    br_hitstop = br_flash = br_shake = 0;
    br_finish = br_hoedown = 0;
}

void core_force(uint8_t i, uint8_t st) BANKED {
    bf_t *f = &bf[i];
    f->st = st;
    f->mv = M_NONE;
    f->tmr = st == S_DIZZY ? 240 : 0;
    f->vx = 0;
}

uint8_t core_can_act(uint8_t i) BANKED {
    uint8_t s = bf[i].st;
    return s == S_IDLE || s == S_RUN;
}

static const mv_t *cur(const bf_t *f) {
    return &moves[f->mv];
}

uint8_t core_move_kind(uint8_t i) BANKED {
    const bf_t *f = &bf[i];
    if (f->mv == M_NONE || (f->st != S_MOVE && f->st != S_AIR)) {
        return 0;
    }
    if (cur(f)->fl & F_SUPER) return 3;
    return (cur(f)->fl & F_SPEC) ? 2 : 1;
}

uint8_t core_move_low(uint8_t i) BANKED {
    const bf_t *f = &bf[i];
    return f->mv != M_NONE && (cur(f)->fl & F_LOW) ? 1 : 0;
}

/* 1 while the attack is in its startup or active frames */
uint8_t core_move_active(uint8_t i) BANKED {
    const bf_t *f = &bf[i];
    const mv_t *m;
    if (f->mv == M_NONE || (f->st != S_MOVE && f->st != S_AIR)) {
        return 0;
    }
    m = cur(f);
    return f->mt < (uint8_t)(m->su + m->ac) ? 1 : 0;
}

static void spark(int16_t x, uint8_t y, uint8_t tile) {
    fx_t *e = fx[0].t <= fx[1].t ? &fx[0] : &fx[1];
    e->x = x;
    e->y = y;
    e->gfx = tile;
    e->t = 12;
}

static uint8_t start_move(bf_t *f, uint8_t id) {
    const mv_t *m = &moves[id];
    uint8_t side = (uint8_t)(f - bf);
    if ((m->fl & F_PROJ) && pj[side].life) {
        return 0; /* one projectile at a time */
    }
    if (m->fl & F_SUPER) {
        if (f->meter < BF_METER) {
            return 0;
        }
        f->meter = 0;
        br_flash = 24; /* the screen freezes and flashes for a moment, as in Alpha */
        br_sound |= 16;
    }
    f->mv = id;
    f->mt = 0;
    f->hits_done = 0;
    f->multi = 0;
    f->armor_hits = 0;
    f->st = (m->fl & F_AIR) ? S_AIR : S_MOVE;
    f->inv = (m->fl & F_INV) ? (uint8_t)(m->su + 4) : 0;
    if (m->fl & F_HEAVY) {
        br_sound |= 8;
    }
    return 1;
}

static uint8_t startup(const bf_t *f) {
    const mv_t *m = cur(f);
    int8_t s = (int8_t)m->su;
    if (!(m->fl & (F_SPEC | F_AIR))) {
        s = (int8_t)(s + su_adj[f->kind]);
        if (s < 2) s = 2;
    }
    return (uint8_t)s;
}

static uint8_t is_light(uint8_t id) {
    return id == M_LP || id == M_LK || id == M_CLP || id == M_CLK;
}

/* translate an input command into a move id for this fighter's stance; M_NONE if it cannot be done */
static uint8_t resolve(bf_t *f, bf_t *o, uint8_t cmd) {
    uint8_t crouch = f->dir <= 3;
    if (cmd >= CMD_SP1 && cmd <= CMD_SUPER) {
        return (uint8_t)(M_SPEC + f->kind * 4 + (cmd - CMD_SP1));
    }
    if (cmd > M_THROW) {
        return M_NONE;
    }
    if (cmd == M_THROW || (cmd == M_HP && (f->dir == 4 || f->dir == 6))) {
        if (o->y == 0 && absd(o->x - f->x) < X16(throw_r[f->kind]) && !o->inv &&
            (o->st == S_IDLE || o->st == S_MOVE || o->st == S_RUN || o->st == S_LAND || o->st == S_DIZZY)) {
            return M_THROW;
        }
        if (cmd == M_THROW) cmd = M_HP;
    }
    if (crouch && cmd <= M_HK) {
        return (uint8_t)(cmd + 4);
    }
    return cmd;
}

static void land_check(bf_t *f, bf_t *o) {
    if (f->y <= 0 && f->vy <= 0) {
        f->y = 0;
        f->vy = 0;
        f->vx = 0;
        f->air_used = 0;
        f->mv = M_NONE;
        f->st = S_LAND;
        f->tmr = 3;
        f->face = o->x > f->x;
    }
}

static void hurtbox(const bf_t *f, int16_t *lo, int16_t *hi) {
    int16_t y = f->y >> 4;
    *lo = y;
    if (f->st == S_DOWN || (f->st == S_KO && f->y == 0)) {
        *hi = -1; /* cannot be hit */
        return;
    }
    if (f->st == S_FALL || f->st == S_KO) {
        *hi = y + 22;
    } else if (f->y > 0) {
        *hi = y + 38;
    } else if (f->mv != M_NONE && (cur(f)->fl & F_LOWPRO) && f->st == S_MOVE) {
        *hi = 20;
    } else {
        *hi = f->crouch ? 28 : 44;
    }
}

static void add_meter(bf_t *f, uint8_t n) {
    uint8_t v = (uint8_t)(f->meter + n);
    f->meter = v > BF_METER ? BF_METER : v;
}

/* f hits o.  proj: from a projectile (no hit stop on the thrower) */
static void apply_hit(bf_t *f, bf_t *o, const mv_t *m, uint8_t dmg, uint8_t proj, int16_t sx, uint8_t sy) {
    uint8_t away = o->x > f->x ? J_RIGHT : J_LEFT;
    uint8_t can_block = (o->st == S_IDLE || o->st == S_BLOCK || o->st == S_LAND) && o->y == 0 && (o->pad & away) &&
                        !(m->fl & F_THROW) && !br_finish;
    uint8_t low_guard = (o->pad & J_DOWN) ? 1 : 0;
    int8_t pushdir = o->x > f->x ? 1 : -1;
    uint8_t stop;
    if (can_block && (m->fl & F_LOW) && !low_guard) can_block = 0;
    if (can_block && (m->fl & F_HIGH) && low_guard) can_block = 0;
    if (br_train == 2) can_block = 1; /* training dummy set to block */
    if (can_block) {
        o->st = S_BLOCK;
        o->tmr = m->bs;
        o->crouch = low_guard;
        o->vx = (int16_t)(pushdir * (int16_t)m->push);
        o->mv = M_NONE;
        if (m->fl & F_SPEC) {
            uint8_t chip = (uint8_t)(dmg >> 2);
            if (!chip) chip = 1;
            o->hp = o->hp > chip ? (uint8_t)(o->hp - chip) : 0;
        }
        add_meter(f, 1);
        add_meter(o, 2);
        spark(sx, sy, FX_BLOCK);
        br_sound |= 4;
        if (!proj) br_hitstop = 6;
        if (o->hp == 0) goto ko;
        return;
    }
    /* armour: a heavy move in its startup soaks up one hit */
    if (o->st == S_MOVE && o->mv != M_NONE && (cur(o)->fl & F_ARMOR) && o->mt < cur(o)->su && !o->armor_hits) {
        o->armor_hits = 1;
        o->hp = o->hp > (uint8_t)(dmg >> 1) ? (uint8_t)(o->hp - (dmg >> 1)) : 0;
        spark(sx, sy, FX_HIT1);
        br_sound |= 4;
        br_hitstop = 8;
        if (o->hp == 0) goto ko;
        return;
    }
    /* combos: count the hits, scale the damage down a little as the combo grows */
    if (o->st == S_HIT || o->st == S_FALL || o->st == S_HELD) {
        if (o->combo < 99) o->combo++;
    } else {
        o->combo = 1;
        o->combo_dmg = 0;
    }
    if (o->combo >= 6) dmg = (uint8_t)(dmg >> 1);
    else if (o->combo >= 3) dmg = (uint8_t)(dmg - (dmg >> 2));
    if (!dmg) dmg = 1;
    if (br_train) {
        if (o->hp <= dmg) o->hp = BF_HP;
    }
    o->hp = o->hp > dmg ? (uint8_t)(o->hp - dmg) : 0;
    o->combo_dmg = (uint8_t)(o->combo_dmg + dmg > 250 ? 250 : o->combo_dmg + dmg);
    br_last_hit = (uint8_t)(f - bf);
    add_meter(f, (uint8_t)((dmg >> 1) + 1));
    add_meter(o, (uint8_t)(dmg >> 2));
    o->stun = (uint8_t)(o->stun + dmg > 250 ? 250 : o->stun + dmg);
    o->stun_cool = 100;
    if (o->stun >= STUN_MAX && !o->dizzied && !br_train) {
        o->dizzied = 1; /* dizzy once this hitstun or knockdown ends */
    }
    o->mv = M_NONE;
    o->inv = 0;
    o->shake = 8;
    stop = (m->fl & F_HEAVY) || (m->fl & F_SPEC) ? 11 : 7;
    if (!proj) br_hitstop = stop;
    spark(sx, sy, (m->fl & (F_HEAVY | F_SPEC)) ? FX_HIT0 : FX_HIT1);
    br_sound |= (m->fl & (F_HEAVY | F_SPEC)) ? 2 : 1;
    if (br_finish) {
        /* "Finish 'em": a special move on the dazed loser sends them flying over the moon */
        if (m->fl & F_SPEC) {
            br_hoedown = 1;
            o->st = S_KO;
            o->vy = 150;
            o->vx = (int16_t)(pushdir * 20);
            o->y = 16;
            br_shake = 30;
            return;
        }
    }
    if (o->hp == 0) goto ko;
    if ((m->fl & (F_KD | F_LAUNCH | F_THROW)) || o->y > 0 || o->st == S_FALL) {
        if (o->st == S_FALL && o->juggle >= 3) {
            o->vy = 0; /* juggle limit reached: just drop */
        } else {
            o->vy = (m->fl & F_LAUNCH) ? 76 : (o->y > 0 ? 40 : 48);
        }
        o->soft = !(m->fl & (F_KD | F_LAUNCH | F_THROW)) && o->juggle == 0;
        o->juggle++;
        o->st = S_FALL;
        o->vx = (int16_t)(pushdir * ((m->fl & F_LAUNCH) ? 8 : 22));
        if (o->y == 0) o->y = 2;
        if (m->fl & F_HEAVY || m->fl & F_SPEC) br_shake = 8;
    } else {
        o->st = S_HIT;
        o->tmr = m->hs;
        o->crouch = o->dir <= 3;
        o->vx = (int16_t)(pushdir * (int16_t)m->push);
    }
    return;
ko:
    o->st = S_KO;
    o->mv = M_NONE;
    o->vy = 70;
    o->vx = (int16_t)(pushdir * 22);
    if (o->y == 0) o->y = 2;
    br_hitstop = 40;
    br_shake = 16;
}

/* attack box of f in pixels (x0..x1 in stage pixels, y0..y1 heights) */
static uint8_t overlap(const bf_t *f, const bf_t *o, const mv_t *m) {
    int16_t fx0, fx1, y0, y1, lo, hi, ox0, ox1;
    int16_t x = f->x >> 4;
    int16_t base = f->y >> 4;
    if (f->face) {
        fx0 = x + m->rx;
        fx1 = fx0 + m->rw;
    } else {
        fx1 = x - m->rx;
        fx0 = fx1 - m->rw;
    }
    y0 = base + m->ylo;
    y1 = base + m->yhi;
    hurtbox(o, &lo, &hi);
    if (hi < 0) return 0;
    ox0 = (o->x >> 4) - half_w[o->kind];
    ox1 = (o->x >> 4) + half_w[o->kind];
    return fx1 >= ox0 && fx0 <= ox1 && y1 >= lo && y0 <= hi;
}

static void do_throw(bf_t *f, bf_t *o, const mv_t *m) {
    uint8_t dmg = (uint8_t)((uint16_t)m->dmg * dmg_mul[f->kind] >> 4);
    if (br_finish && f->mv == M_THROW) return;
    o->st = S_HELD;
    apply_hit(f, o, m, dmg, 0, o->x, 30);
    if (o->st == S_KO) {
        return;
    }
    o->st = S_FALL;
    o->soft = 0;
    if (f->mv == M_THROW) {
        /* thrown over the shoulder: they land behind */
        o->x = (int16_t)(f->x - fdir(f) * X16(14));
        o->vx = (int16_t)(-fdir(f) * 28);
        o->vy = 56;
        o->y = 24;
    } else {
        /* Bubba's grabs: lifted and slammed down in front */
        o->vx = (int16_t)(fdir(f) * 14);
        o->vy = 72;
        o->y = 24;
        br_shake = 14;
    }
    f->hits_done = 1;
}

static void attack_frame(bf_t *f, bf_t *o) {
    const mv_t *m = cur(f);
    uint8_t su = startup(f);
    uint8_t side = (uint8_t)(f - bf);
    if (f->mt < su || f->mt >= (uint8_t)(su + m->ac)) {
        return;
    }
    if (m->fl & F_PROJ) {
        if (f->mt == su) {
            pj_t *p = &pj[side];
            uint8_t sup = (m->fl & F_SUPER) ? 1 : 0;
            p->x = (int16_t)(f->x + fdir(f) * X16(16));
            p->y = 30;
            p->vx = (int8_t)(fdir(f) * (int8_t)pj_speed[f->kind][sup]);
            p->owner = side;
            p->gfx = pj_tile[f->kind][sup];
            p->life = 110;
            p->hits = pj_hits[f->kind][sup];
            p->dmg = (uint8_t)((uint16_t)m->dmg * dmg_mul[f->kind] >> 4);
            p->rehit = 0;
            br_sound |= 8;
        }
        return;
    }
    if (m->fl & F_THROW) {
        if (!f->hits_done && o->y == 0 && !o->inv && o->st != S_DOWN && o->st != S_KO && o->st != S_FALL &&
            absd(o->x - f->x) < X16(throw_r[f->kind] + 6)) {
            do_throw(f, o, m);
        }
        return;
    }
    if (m->fl & F_MULTI) {
        if (f->multi) {
            f->multi--;
            return;
        }
    } else if (f->hits_done) {
        return;
    }
    if (o->inv || !overlap(f, o, m)) {
        return;
    }
    {
        uint8_t dmg = (uint8_t)((uint16_t)m->dmg * dmg_mul[f->kind] >> 4);
        int16_t sx = (int16_t)(f->x + fdir(f) * X16(m->rx + m->rw - 4));
        uint8_t sy = (uint8_t)((f->y >> 4) + ((m->ylo + m->yhi) >> 1));
        if (m->fl & F_SPEC) dmg = m->dmg;
        apply_hit(f, o, m, dmg, 0, sx, sy);
        f->hits_done = 1;
        f->multi = 5;
        if (m->vx && (m->fl & F_SPEC) && !(m->fl & F_MULTI)) {
            f->vx = 0; /* dashing specials stop on contact */
        }
    }
}

/* the fighter's own step */
static void step(bf_t *f, bf_t *o) {
    const mv_t *m;
    uint8_t id;
    int8_t d = fdir(f);
    if (f->inv) f->inv--;
    if (f->shake) f->shake--;
    if (f->stun_cool) {
        f->stun_cool--;
    } else if (f->stun && (br_frame & 3) == 0) {
        f->stun--;
    }
    switch (f->st) {
    case S_FROZEN:
    case S_WIN:
        f->cmd = M_NONE;
        return;
    case S_RUN:
        if (f->dir != 6 && f->dir != 3 && f->dir != 9) {
            f->st = S_IDLE;
            break;
        }
        /* fall through: attacks from a run */
    case S_IDLE:
    case S_LAND:
        if (f->st == S_LAND) {
            if (f->tmr) {
                f->tmr--;
                break;
            }
            f->st = S_IDLE;
        }
        f->face = o->x > f->x;
        d = fdir(f);
        if (f->cmd != M_NONE && f->cmd != CMD_USED) {
            if (f->cmd == CMD_DASHF) {
                f->st = S_RUN;
                f->cmd = CMD_USED;
            } else if (f->cmd == CMD_DASHB) {
                f->st = S_DASH;
                f->vx = (int16_t)(-d * 44);
                f->vy = 26;
                f->y = 1;
                f->inv = 8;
                f->cmd = CMD_USED;
                break;
            } else {
                id = resolve(f, o, f->cmd);
                if (id != M_NONE && start_move(f, id)) {
                    f->cmd = CMD_USED;
                    f->crouch = id >= M_CLP && id <= M_CHK;
                    if (f->st == S_RUN) f->vx = (int16_t)(d * 16);
                    break;
                }
            }
        }
        if (f->st == S_RUN) {
            f->x += d * (int16_t)run_v[f->kind];
            f->crouch = 0;
            break;
        }
        f->crouch = f->dir <= 3;
        f->guard = 0;
        if (f->dir >= 7) {
            f->st = S_JUMPSQ;
            f->tmr = 3;
            f->jdir = f->dir;
        } else if (f->dir == 6) {
            f->x += d * (int16_t)walk_f[f->kind];
        } else if (f->dir == 4 || f->dir == 1) {
            /* holding away: if something is coming, stand your ground and guard */
            if ((core_move_active((uint8_t)(o - bf)) || pj[o - bf].life) && absd(o->x - f->x) < X16(90)) {
                f->guard = 1;
            } else if (f->dir == 4) {
                f->x -= d * (int16_t)walk_b[f->kind];
            }
        }
        break;
    case S_JUMPSQ:
        if (f->tmr) {
            f->tmr--;
            break;
        }
        f->st = S_AIR;
        f->mv = M_NONE;
        f->vy = jump_y[f->kind];
        f->vx = f->jdir == 9 ? (int16_t)(d * jump_x[f->kind]) : (f->jdir == 7 ? (int16_t)(-d * jump_x[f->kind]) : 0);
        f->y = 1;
        f->air_used = 0;
        break;
    case S_AIR:
        if (f->cmd != M_NONE && f->cmd != CMD_USED && !f->air_used && f->cmd <= M_HK) {
            if (start_move(f, (uint8_t)(f->cmd + M_JLP))) {
                f->air_used = 1;
                f->cmd = CMD_USED;
            }
            f->st = S_AIR;
        }
        if (f->mv != M_NONE) {
            attack_frame(f, o);
            if (f->mt < 250) f->mt++;
        }
        f->x += f->vx;
        f->y += f->vy;
        f->vy -= GRAV;
        land_check(f, o);
        break;
    case S_DASH:
        f->x += f->vx;
        f->y += f->vy;
        f->vy -= GRAV + 2;
        if (f->y <= 0) {
            f->y = 0;
            f->vy = 0;
            f->vx = 0;
            f->st = S_LAND;
            f->tmr = 4;
        }
        break;
    case S_MOVE:
        m = cur(f);
        /* cancels: a normal that connected can be cancelled into a special (or a light into a light/heavy);
           a special that connected can be cancelled into the super */
        if (f->cmd != M_NONE && f->cmd != CMD_USED && f->hits_done) {
            uint8_t want = resolve(f, o, f->cmd);
            uint8_t ok = 0;
            if (want != M_NONE) {
                const mv_t *w = &moves[want];
                if ((m->fl & F_CANCEL) && (w->fl & F_SPEC)) ok = 1;
                else if ((m->fl & F_CHAIN) && !(w->fl & (F_SPEC | F_THROW)) && f->chain < 3 && want != f->mv) ok = 1;
                else if ((m->fl & F_SPEC) && !(m->fl & F_SUPER) && (w->fl & F_SUPER)) ok = 1;
                if ((m->fl & F_CHAIN) && is_light(want) && f->chain < 3) ok = 1;
            }
            if (ok && start_move(f, want)) {
                f->cmd = CMD_USED;
                f->chain++;
                f->crouch = want >= M_CLP && want <= M_CHK;
                break;
            }
        }
        attack_frame(f, o);
        {
            uint8_t su = startup(f);
            if (f->mt < (uint8_t)(su + m->ac)) {
                if (m->vx) f->x += d * (int16_t)m->vx;
            }
            if (f->mt == su && m->vy) {
                f->vy = m->vy;
                f->y = 1;
            }
            if (f->y > 0 || f->vy > 0) {
                f->y += f->vy;
                f->vy -= GRAV;
                if (f->y <= 0) {
                    f->y = 0;
                    f->vy = 0;
                    if (f->mt >= (uint8_t)(su + m->ac)) {
                        f->st = S_LAND;
                        f->tmr = 6;
                        f->mv = M_NONE;
                        f->chain = 0;
                        break;
                    }
                }
            }
            if (f->vx) {
                f->x += f->vx;
                f->vx = f->vx > 0 ? f->vx - 2 : f->vx + 2;
                if (f->vx > -2 && f->vx < 2) f->vx = 0;
            }
            f->mt++;
            if (f->mt >= (uint8_t)(su + m->ac + m->re) && f->y == 0) {
                f->mv = M_NONE;
                f->st = S_IDLE;
                f->chain = 0;
            }
        }
        break;
    case S_HIT:
    case S_BLOCK:
        if (f->vx) {
            int16_t old = f->x;
            f->x += f->vx;
            if (f->x < STAGE_L || f->x > STAGE_R) {
                /* pinned in the corner: the attacker gets pushed back instead */
                o->x -= f->x - old;
            }
            f->vx = (int16_t)(f->vx - (f->vx >> 2));
            if (f->vx > -3 && f->vx < 3) f->vx = 0;
        }
        if (f->tmr) {
            f->tmr--;
        } else {
            f->st = S_IDLE;
            f->combo = 0;
            if (f->dizzied == 1) {
                f->dizzied = 2;
                f->st = S_DIZZY;
                f->tmr = 150;
                f->stun = 0;
            }
        }
        break;
    case S_FALL:
    case S_KO:
        f->x += f->vx;
        f->y += f->vy;
        f->vy -= GRAV;
        if (f->y <= 0 && f->vy < 0) {
            f->y = 0;
            f->vy = 0;
            f->vx = 0;
            if (f->st == S_KO) {
                br_shake = 6;
                break;
            }
            f->juggle = 0;
            if (f->soft) {
                f->st = S_LAND;
                f->tmr = 6;
                f->combo = 0;
            } else {
                f->st = S_DOWN;
                f->tmr = 36;
                br_shake = 4;
            }
        }
        break;
    case S_DOWN:
        if (f->tmr) {
            f->tmr--;
        } else {
            f->st = S_IDLE;
            f->inv = 14; /* getting up is safe */
            f->combo = 0;
            f->face = o->x > f->x;
            if (f->dizzied == 1) {
                f->dizzied = 2;
                f->st = S_DIZZY;
                f->tmr = 150;
                f->stun = 0;
            }
        }
        break;
    case S_DIZZY:
        if (br_finish) break;
        if (f->tmr) {
            f->tmr--;
        } else {
            f->st = S_IDLE;
            f->combo = 0;
        }
        break;
    }
    if (f->cmd == CMD_USED) {
        /* keep: lets the input layer know it was taken */
    }
}

static void projectile(uint8_t i) {
    pj_t *p = &pj[i];
    bf_t *o = &bf[i ^ 1];
    int16_t lo, hi;
    if (!p->life) return;
    p->life--;
    p->x += p->vx;
    if (p->x < X16(4) || p->x > X16(252)) {
        p->life = 0;
        return;
    }
    if (p->rehit) {
        p->rehit--;
        return;
    }
    /* two projectiles cancel out (a super's extra hits win) */
    if (pj[i ^ 1].life && absd(pj[i ^ 1].x - p->x) < X16(12)) {
        uint8_t a = p->hits, b = pj[i ^ 1].hits;
        p->hits = a > b ? (uint8_t)(a - b) : 0;
        pj[i ^ 1].hits = b > a ? (uint8_t)(b - a) : 0;
        if (!p->hits) p->life = 0;
        if (!pj[i ^ 1].hits) pj[i ^ 1].life = 0;
        spark(p->x, 30, FX_HIT1);
        br_sound |= 4;
        return;
    }
    hurtbox(o, &lo, &hi);
    if (hi < 0 || o->inv) return;
    if (absd(o->x - p->x) < X16(half_w[o->kind] + 6) && hi >= (int16_t)(p->y - 6) && lo <= (int16_t)(p->y + 6)) {
        static const mv_t proj_mv = {0, 0, 0, 0, 0, 0, 0, 16, 12, 24, 0, 0, 0, 0, F_SPEC, 0, 0};
        apply_hit(&bf[i], o, &proj_mv, p->dmg, 1, p->x, p->y);
        if (p->hits > 1) {
            p->hits--;
            p->rehit = 6;
            p->vx = (int8_t)(p->vx >> 1) ? p->vx : p->vx;
        } else {
            p->life = 0;
        }
    }
}

static void pose(bf_t *f, bf_t *o) {
    uint8_t p = PO_IDLE0;
    const mv_t *m;
    switch (f->st) {
    case S_FROZEN:
    case S_IDLE:
        if (f->guard) {
            p = f->crouch ? PO_CBLOCK : PO_BLOCK;
        } else if (f->crouch) {
            p = PO_CROUCH;
        } else if (f->dir == 6 || f->dir == 4) {
            static const uint8_t walk[4] = {PO_WALK0, PO_IDLE0, PO_WALK1, PO_IDLE1};
            p = walk[(br_frame >> 3) & 3];
        } else {
            p = (br_frame & 32) ? PO_IDLE1 : PO_IDLE0;
        }
        break;
    case S_RUN:
        p = (br_frame & 4) ? PO_RUN : PO_WALK0;
        break;
    case S_JUMPSQ:
    case S_LAND:
        p = PO_CROUCH;
        break;
    case S_AIR:
    case S_DASH:
        p = PO_JUMP;
        if (f->mv != M_NONE) {
            m = cur(f);
            p = f->mt < startup(f) ? m->p0 : m->p1;
            if (f->mt >= (uint8_t)(startup(f) + m->ac)) p = PO_JUMP;
        }
        break;
    case S_MOVE:
        m = cur(f);
        if (f->mt < startup(f)) p = m->p0;
        else if (f->mt < (uint8_t)(startup(f) + m->ac)) p = m->p1;
        else p = m->p2;
        if (f->mv == M_SPEC + 1 * 4 + 2 && (br_frame & 4)) p = PO_LK; /* Hundred Hoof flurry */
        break;
    case S_HIT:
        p = f->crouch ? PO_CHURT : PO_HURT;
        break;
    case S_BLOCK:
        p = f->crouch ? PO_CBLOCK : PO_BLOCK;
        break;
    case S_FALL:
    case S_HELD:
        p = PO_FALL;
        break;
    case S_KO:
        p = f->y ? PO_FALL : PO_DOWN;
        break;
    case S_DOWN:
        p = f->tmr > 8 ? PO_DOWN : PO_CROUCH;
        break;
    case S_DIZZY:
        p = PO_DIZZY;
        break;
    case S_WIN:
        p = (br_frame & 16) ? PO_WIN : PO_IDLE1;
        break;
    }
    (void)o;
    f->pose = p;
}

static void clamp(int16_t *x) {
    if (*x < STAGE_L) *x = STAGE_L;
    if (*x > STAGE_R) *x = STAGE_R;
}

void core_step(void) BANKED {
    bf_t *a = &bf[0];
    bf_t *b = &bf[1];
    int16_t ax = a->x, bx = b->x, gap, need;
    uint8_t i;
    br_frame++;
    if (br_flash) {
        br_flash--;
        pose(a, b);
        pose(b, a);
        return;
    }
    if (br_hitstop) {
        br_hitstop--;
        return;
    }
    for (i = 0; i < 2; i++) {
        if (fx[i].t) fx[i].t--;
    }
    step(a, b);
    step(b, a);
    projectile(0);
    projectile(1);
    /* bodies do not pass through each other on the ground */
    need = X16(half_w[a->kind] + half_w[b->kind]);
    gap = b->x - a->x;
    if (absd(gap) < need && a->y < X16(30) && b->y < X16(30) && a->st != S_DOWN && b->st != S_DOWN &&
        a->st != S_KO && b->st != S_KO) {
        int16_t push = (int16_t)((need - absd(gap)) >> 1) + 1;
        if (gap >= 0) {
            a->x -= push;
            b->x += push;
        } else {
            a->x += push;
            b->x -= push;
        }
    }
    clamp(&a->x);
    clamp(&b->x);
    /* both must stay on screen */
    gap = absd(b->x - a->x);
    if (gap > MAX_GAP) {
        if (absd(a->x - bx) > absd(ax - bx)) a->x = ax;
        if (absd(b->x - a->x) > MAX_GAP) b->x = bx;
        if (absd(b->x - a->x) > MAX_GAP) {
            if (a->x < b->x) b->x = a->x + MAX_GAP;
            else b->x = a->x - MAX_GAP;
        }
    }
    clamp(&a->x);
    clamp(&b->x);
    pose(a, b);
    pose(b, a);
    {
        int16_t mid = ((a->x >> 4) + (b->x >> 4)) >> 1;
        mid -= 80;
        if (mid < 0) mid = 0;
        if (mid > 96) mid = 96;
        br_cam = (uint8_t)mid;
    }
}
