/* Last Daydream V: game rules.
 * Turn-based, party versus up to four foes, in the style of the early 8-bit console RPGs:
 * everyone picks a command, then the round plays out in speed order. */

#pragma bank 255

#include <stdint.h>
#include <string.h>

#include "ldv/ldv_data.h"
#include "ldv/ldv_defs.h"
#include "ldv/ldv_rules.h"

ldv_game_t ldv_g;

static uint16_t rng_state = 0xACE1;

#define LDV_START_MAP 1
#define LDV_START_X 7
#define LDV_START_Y 14

/* ---------- random numbers ---------- */

void ldv_seed(uint16_t s) BANKED {
    rng_state = s ? s : 0xACE1;
}

static uint8_t rnd8(void) {
    rng_state ^= (uint16_t)(rng_state << 7);
    rng_state ^= (uint16_t)(rng_state >> 9);
    rng_state ^= (uint16_t)(rng_state << 8);
    return (uint8_t)(rng_state >> 4);
}

uint8_t ldv_rand(uint8_t n) BANKED {
    if (n < 2) {
        return 0;
    }
    return (uint8_t)(((uint16_t)rnd8() * n) >> 8);
}

static uint8_t chance(uint8_t percent) {
    return ldv_rand(100) < percent;
}

static uint16_t spread(uint16_t base) {
    return (uint16_t)(base + ldv_rand((uint8_t)(base / 2 + 1)));
}

/* Final Fantasy's physical roll: a random value from the attack power to twice it */
static uint16_t ff_roll(uint16_t base) {
    if (base > 254) base = 254;
    return (uint16_t)(base + ldv_rand((uint8_t)(base + 1)));
}

/* FF1 "hit %": a skill that grows each level, fastest for fighters (+3/level), slowest for mages (+1) */
static uint8_t hit_skill(const ldv_member_t *m) {
    static const uint8_t grow[N_JOBS] = {3, 2, 2, 2, 1, 1};
    static const uint8_t base[N_JOBS] = {10, 5, 5, 5, 5, 5};
    return (uint8_t)(base[m->job] + grow[m->job] * m->lv);
}

/* FF1: chance to land each blow = (168 + hit % - evade) out of 200 */
static uint8_t ff_hit_pct(int16_t hit, int16_t evade) {
    int16_t p = (int16_t)((168 + hit - evade) / 2);
    if (p < 5) p = 5;
    if (p > 99) p = 99;
    return (uint8_t)p;
}

/* ---------- flags ---------- */

uint8_t ldv_flag_get(uint8_t f) BANKED {
    return (uint8_t)((ldv_g.flags[f >> 3] >> (f & 7)) & 1);
}

void ldv_flag_set(uint8_t f) BANKED {
    ldv_g.flags[f >> 3] |= (uint8_t)(1 << (f & 7));
}

/* ---------- party ---------- */

/* charges for a spell tier begin when this caster class learns its first spell of that tier
 * (they used to start at fixed levels 1/5/10, so mages got charges for tiers they had no spell in yet) */
static uint8_t first_level(uint8_t caster, uint8_t spell_level) {
    uint8_t i, best = 255;
    ldv_spell_t s;
    for (i = 0; i < N_SPELLS; i++) {
        ldv_spell_get(i, &s);
        if (s.level == spell_level && (s.mask & (1 << caster)) && s.learn < best) best = s.learn;
    }
    if (best == 255) return 255;
    return (uint8_t)(best + (caster == C_RED ? 2 : 0));
}

uint8_t ldv_spell_known(const ldv_member_t *m, uint8_t spell) BANKED {
    ldv_job_t j;
    ldv_spell_t s;
    ldv_job_get(m->job, &j);
    if (j.caster == C_NONE) {
        return 0;
    }
    ldv_spell_get(spell, &s);
    if (!(s.mask & (1 << j.caster))) {
        return 0;
    }
    return m->lv >= (uint8_t)(s.learn + (j.caster == C_RED ? 2 : 0));
}

void ldv_recalc(ldv_member_t *m, uint8_t full) BANKED {
    ldv_job_t j;
    uint8_t i;
    uint16_t mhp;
    uint8_t lv1 = (uint8_t)(m->lv - 1);
    ldv_job_get(m->job, &j);
    m->str = (uint8_t)(j.base[0] + (lv1 * j.gain[0]) / 4);
    m->agl = (uint8_t)(j.base[1] + (lv1 * j.gain[1]) / 4);
    m->intl = (uint8_t)(j.base[2] + (lv1 * j.gain[2]) / 4);
    m->vit = (uint8_t)(j.base[3] + (lv1 * j.gain[3]) / 4);
    mhp = (uint16_t)(j.hp0 + lv1 * j.hpg + ((uint16_t)m->vit * m->lv) / 8);
    if (mhp > 999) {
        mhp = 999;
    }
    m->mhp = mhp;
    for (i = 0; i < 3; i++) {
        uint8_t first = first_level(j.caster, (uint8_t)(i + 1));
        uint8_t cap = j.caster == C_RED ? 6 : 9;
        uint8_t step = j.caster == C_RED ? 3 : 2;
        uint8_t n = 0;
        if (j.caster != C_NONE && first != 255 && m->lv >= first) {
            n = (uint8_t)(2 + (m->lv - first) / step);
            if (n > cap) {
                n = cap;
            }
        }
        m->mmax[i] = n;
    }
    if (full) {
        m->hp = m->mhp;
        for (i = 0; i < 3; i++) {
            m->mp[i] = m->mmax[i];
        }
    } else {
        if (m->hp > m->mhp) {
            m->hp = m->mhp;
        }
        for (i = 0; i < 3; i++) {
            if (m->mp[i] > m->mmax[i]) {
                m->mp[i] = m->mmax[i];
            }
        }
    }
}

void ldv_new_game(const uint8_t *job_ids) BANKED {
    static const uint8_t start_wpn[N_JOBS] = {2, 1, 0, 1, 5, 5};
    static const uint8_t start_arm[N_JOBS] = {1, 0, 0, 2, 2, 2};
    uint8_t i;
    memset(&ldv_g, 0, sizeof(ldv_g));
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        m->job = job_ids[i];
        m->lv = 1;
        m->wpn = start_wpn[m->job];
        m->arm = start_arm[m->job];
        ldv_recalc(m, 1);
    }
    ldv_g.gold = 120;
    ldv_g.items[I_POTION] = 3;
    ldv_g.map = LDV_START_MAP;
    ldv_g.x = LDV_START_X;
    ldv_g.y = LDV_START_Y;
    ldv_g.home_map = LDV_START_MAP;
    ldv_g.home_x = LDV_START_X;
    ldv_g.home_y = LDV_START_Y;
}

uint8_t ldv_party_atk(const ldv_member_t *m) BANKED {
    ldv_weapon_t w;
    int16_t a;
    ldv_wpn_get(m->wpn, &w);
    a = (int16_t)(w.atk + m->str / 2 + m->lv / 2);
    if (m->job == J_MONK && m->wpn == 0) {
        a += (int16_t)(m->lv + 6);
    }
    return a > 250 ? 250 : (uint8_t)a;
}

uint8_t ldv_party_def(const ldv_member_t *m) BANKED {
    ldv_armor_t a;
    ldv_arm_get(m->arm, &a);
    return (uint8_t)(a.def + m->vit / 4 + m->lv / 4);
}

uint8_t ldv_party_hits(const ldv_member_t *m) BANKED {
    uint8_t h = (uint8_t)(1 + hit_skill(m) / 32);       /* FF1: one extra blow per 32 hit % */
    if (m->job == J_MONK && m->wpn == 0) {
        h = (uint8_t)(h * 2);                           /* FF1 black belts strike twice as often bare-handed */
    }
    return h > 4 ? 4 : h;
}

uint8_t ldv_can_equip(uint8_t member, uint8_t is_armor, uint8_t id) BANKED {
    uint8_t bit = (uint8_t)(1 << ldv_g.m[member].job);
    if (is_armor) {
        ldv_armor_t a;
        ldv_arm_get(id, &a);
        return (a.jobs & bit) != 0;
    } else {
        ldv_weapon_t w;
        ldv_wpn_get(id, &w);
        return (w.jobs & bit) != 0;
    }
}

uint8_t ldv_gain_exp(ldv_member_t *m, uint16_t exp) BANKED {
    uint8_t gained = 0;
    uint8_t i;
    if ((m->status & ST_KO) || m->lv >= LDV_MAX_LV) {
        return 0;
    }
    if ((uint32_t)m->exp + exp > 65000u) {
        m->exp = 65000u;
    } else {
        m->exp = (uint16_t)(m->exp + exp);
    }
    while (m->lv < LDV_MAX_LV && m->exp >= ldv_exp_need((uint8_t)(m->lv + 1))) {
        uint16_t old_hp = m->mhp;
        uint8_t old_mp[3];
        for (i = 0; i < 3; i++) {
            old_mp[i] = m->mmax[i];
        }
        m->lv++;
        ldv_recalc(m, 0);
        m->hp = (uint16_t)(m->hp + (m->mhp - old_hp));
        for (i = 0; i < 3; i++) {
            m->mp[i] = (uint8_t)(m->mp[i] + (m->mmax[i] - old_mp[i]));
        }
        gained++;
    }
    return gained;
}

uint8_t ldv_alive_count(void) BANKED {
    uint8_t i, n = 0;
    for (i = 0; i < LDV_PARTY; i++) {
        if (!(ldv_g.m[i].status & ST_KO)) {
            n++;
        }
    }
    return n;
}

/* ---------- helpers for events ---------- */

static void ev_clear(ldv_event_t *ev, uint8_t kind, uint8_t actor, uint8_t arg) {
    memset(ev, 0, sizeof(*ev));
    ev->kind = kind;
    ev->actor = actor;
    ev->arg = arg;
}

static uint8_t pick_party(void) {
    uint8_t alive[LDV_PARTY];
    uint8_t n = 0, i;
    for (i = 0; i < LDV_PARTY; i++) {
        if (!(ldv_g.m[i].status & ST_KO)) {
            alive[n++] = i;
        }
    }
    return n ? alive[ldv_rand(n)] : 0;
}

/* heal one member; returns amount healed */
static uint16_t heal_member(ldv_member_t *m, uint16_t amount) {
    uint16_t room = (uint16_t)(m->mhp - m->hp);
    if (amount > room) {
        amount = room;
    }
    m->hp = (uint16_t)(m->hp + amount);
    return amount;
}

/* damage one party member; returns 1 if it dropped to zero */
static uint8_t hurt_member(ldv_member_t *m, uint16_t dmg) {
    m->status &= (uint8_t)~ST_SLEEP;
    if (dmg >= m->hp) {
        m->hp = 0;
        m->status = ST_KO;
        return 1;
    }
    m->hp = (uint16_t)(m->hp - dmg);
    return 0;
}

/* ---------- items and spells ---------- */

uint8_t ldv_use_item(uint8_t item, uint8_t who, ldv_event_t *ev) BANKED {
    ldv_item_t it;
    ldv_member_t *m = &ldv_g.m[who];
    uint16_t v;
    ldv_item_get(item, &it);
    if (ev) {
        ev_clear(ev, EV_ITEM, 0, item);
        ev->ntar = 1;
        ev->tar[0] = who;
    }
    if (ldv_g.items[item] == 0) {
        if (ev) {
            ev->flag[0] = EF_NOEFFECT;
        }
        return 0;
    }
    switch (it.kind) {
    case IK_HEAL:
        if ((m->status & ST_KO) || m->hp >= m->mhp) {
            if (ev) {
                ev->flag[0] = EF_NOEFFECT;
            }
            return 0;
        }
        v = heal_member(m, it.pow);
        if (ev) {
            ev->val[0] = v;
            ev->flag[0] = EF_HEAL;
        }
        break;
    case IK_CURE:
        if ((m->status & ST_KO) || !(m->status & (ST_POISON | ST_SLEEP | ST_MUTE))) {
            if (ev) {
                ev->flag[0] = EF_NOEFFECT;
            }
            return 0;
        }
        m->status &= (uint8_t)~(ST_POISON | ST_SLEEP | ST_MUTE);
        break;
    case IK_RAISE:
        if (!(m->status & ST_KO)) {
            if (ev) {
                ev->flag[0] = EF_NOEFFECT;
            }
            return 0;
        }
        m->status = 0;
        m->hp = (uint16_t)(m->mhp / 4 + 1);
        if (ev) {
            ev->val[0] = m->hp;
            ev->flag[0] = EF_HEAL;
        }
        break;
    default:
        return 0;
    }
    ldv_g.items[item]--;
    return 1;
}

static uint8_t foe_alive(const ldv_battle_t *b, uint8_t i) {
    return i < b->nfoe && b->foe[i].hp > 0;
}

static void damage_foe(ldv_battle_t *b, uint8_t i, uint16_t dmg, uint8_t *flag) {
    ldv_foe_t *f = &b->foe[i];
    f->status &= (uint8_t)~ST_SLEEP;
    if (dmg >= f->hp) {
        f->hp = 0;
        f->status = ST_KO;
        *flag |= EF_KILL;
    } else {
        f->hp = (uint16_t)(f->hp - dmg);
    }
}

uint8_t ldv_cast(uint8_t actor, uint8_t spell, uint8_t target, ldv_battle_t *b, ldv_event_t *ev) BANKED {
    ldv_member_t *m = &ldv_g.m[actor];
    ldv_spell_t s;
    ldv_event_t local;
    uint8_t i, n;
    if (!ev) {
        ev = &local;
    }
    ldv_spell_get(spell, &s);
    ev_clear(ev, EV_SPELL, actor, spell);
    if ((m->status & (ST_KO | ST_MUTE | ST_SLEEP)) || m->mp[s.level - 1] == 0 || !ldv_spell_known(m, spell)) {
        ev->ntar = 1;
        ev->tar[0] = target;
        ev->flag[0] = EF_NOEFFECT;
        return 0;
    }
    m->mp[s.level - 1]--;
    switch (s.target) {
    case TG_FOE:
    case TG_ALLFOE:
        if (!b) {
            return 0;
        }
        if (s.target == TG_FOE) {
            if (!foe_alive(b, target)) {
                target = ldv_first_foe(b);
            }
            ev->ntar = 1;
            ev->tar[0] = target;
        } else {
            for (i = 0; i < b->nfoe; i++) {
                if (foe_alive(b, i)) {
                    ev->tar[ev->ntar++] = i;
                }
            }
        }
        for (n = 0; n < ev->ntar; n++) {
            uint8_t t = ev->tar[n];
            uint8_t fl = 0;
            if (s.kind == SK_DMG) {
                uint16_t d = (uint16_t)(spread(s.pow) + m->intl / 2);
                if (b->mon[t].weak & s.elem) {
                    d = (uint16_t)(d * 2);
                    fl |= EF_WEAK;
                } else if (b->mon[t].resist & s.elem) {
                    d = (uint16_t)(d / 2);
                    fl |= EF_RESIST;
                }
                if (s.elem == EL_HOLY && !(b->mon[t].flags & MF_UNDEAD)) {
                    d = (uint16_t)(d * 3 / 4);
                }
                ev->val[n] = d;
                damage_foe(b, t, d, &fl);
            } else if (s.kind == SK_SLEEP) {
                if ((b->mon[t].flags & MF_BOSS) || !chance(70)) {
                    fl |= EF_NOEFFECT;
                } else {
                    b->foe[t].status |= ST_SLEEP;
                    fl |= EF_STATUS;
                }
            }
            ev->flag[n] = fl;
        }
        break;
    default: /* ally spells */
        if (s.target == TG_ALLALLY) {
            for (i = 0; i < LDV_PARTY; i++) {
                if (!(ldv_g.m[i].status & ST_KO)) {
                    ev->tar[ev->ntar++] = i;
                }
            }
        } else {
            ev->ntar = 1;
            ev->tar[0] = target;
        }
        for (n = 0; n < ev->ntar; n++) {
            ldv_member_t *t = &ldv_g.m[ev->tar[n]];
            uint8_t fl = 0;
            if (s.kind == SK_HEAL || s.kind == SK_HEALALL) {
                if (t->status & ST_KO) {
                    fl = EF_NOEFFECT;
                } else {
                    ev->val[n] = heal_member(t, (uint16_t)(spread(s.pow) + m->intl / 2));
                    fl = EF_HEAL;
                }
            } else if (s.kind == SK_CURE) {
                if ((t->status & ST_KO) || !(t->status & (ST_POISON | ST_SLEEP | ST_MUTE))) {
                    fl = EF_NOEFFECT;
                } else {
                    t->status &= (uint8_t) ~(ST_POISON | ST_SLEEP | ST_MUTE);
                    fl = EF_STATUS;
                }
            } else if (s.kind == SK_RAISE) {
                if (!(t->status & ST_KO)) {
                    fl = EF_NOEFFECT;
                } else {
                    t->status = 0;
                    t->hp = (uint16_t)(t->mhp / 4 + 1);
                    ev->val[n] = t->hp;
                    fl = EF_HEAL;
                }
            }
            ev->flag[n] = fl;
        }
        break;
    }
    return 1;
}

/* ---------- resting and penalties ---------- */

void ldv_inn_rest(void) BANKED {
    uint8_t i;
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        m->status = 0;
        ldv_recalc(m, 1);
    }
}

void ldv_tent_rest(void) BANKED {
    ldv_inn_rest();
}

/* one step on the map: poison nibbles at the party, never fatal.  returns 1 when anyone took damage */
uint8_t ldv_step_poison(void) BANKED {
    uint8_t i, hit = 0;
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        if ((m->status & ST_POISON) && !(m->status & ST_KO) && m->hp > 1) {
            m->hp--;
            hit = 1;
        }
    }
    return hit;
}

void ldv_defeat_penalty(void) BANKED {
    uint8_t i;
    ldv_g.gold = (uint16_t)(ldv_g.gold / 2);
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        m->status = 0;
        m->hp = (uint16_t)(m->mhp / 2 + 1);
    }
    ldv_g.map = ldv_g.home_map;
    ldv_g.x = ldv_g.home_x;
    ldv_g.y = ldv_g.home_y;
}

/* ---------- battle ---------- */

void ldv_battle_start(ldv_battle_t *b, uint8_t form, uint8_t allow_surprise) BANKED {
    ldv_form_t f;
    uint8_t i;
    memset(b, 0, sizeof(*b));
    b->form = form;
    ldv_form_get(form, &f);
    b->flags = f.flags;
    for (i = 0; i < LDV_MAX_FOES; i++) {
        if (f.m[i] != 0xFF) {
            uint8_t k = b->nfoe++;
            ldv_mon_get(f.m[i], &b->mon[k]);
            b->foe[k].id = f.m[i];
            b->foe[k].hp = b->mon[k].hp;
            b->foe[k].status = 0;
        }
    }
    if (allow_surprise && !(b->flags & BF_NORUN)) {
        uint8_t r = ldv_rand(16);
        if (r == 0) {
            b->flags |= BF_FIRST;
        } else if (r <= 2) {
            b->flags |= BF_AMBUSH;
        }
    }
}

uint8_t ldv_battle_state(const ldv_battle_t *b) BANKED {
    uint8_t i, foes = 0;
    if (b->flags & BF_ESCAPED) {
        return 3;
    }
    for (i = 0; i < b->nfoe; i++) {
        if (b->foe[i].hp > 0) {
            foes++;
        }
    }
    if (foes == 0) {
        return 1;
    }
    if (ldv_alive_count() == 0) {
        return 2;
    }
    return 0;
}

uint8_t ldv_first_foe(const ldv_battle_t *b) BANKED {
    uint8_t i;
    for (i = 0; i < b->nfoe; i++) {
        if (b->foe[i].hp > 0) {
            return i;
        }
    }
    return 0;
}

/* order[] holds 0..3 for party members and 4..7 for foes, fastest first */
void ldv_build_order(ldv_battle_t *b) BANKED {
    uint8_t key[LDV_ORDER_MAX];
    uint8_t i, j, n = 0;
    uint8_t ids[LDV_ORDER_MAX];
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        if (b->cmd[i] != CMD_NONE && !(m->status & (ST_KO | ST_SLEEP))) {
            uint16_t k = (uint16_t)(m->agl + ldv_rand(16));
            if (b->cmd[i] == CMD_ITEM) {
                k += 40;
            }
            if (b->cmd[i] == CMD_RUN) {
                k = 250;
            }
            key[n] = k > 250 ? 250 : (uint8_t)k;
            ids[n++] = i;
        }
    }
    if (!(b->flags & BF_FIRST)) {
        for (i = 0; i < b->nfoe; i++) {
            if (b->foe[i].hp > 0) {
                key[n] = (uint8_t)(b->mon[i].agl + ldv_rand(16));
                ids[n++] = (uint8_t)(4 + i);
                /* desperation (FF VI style): a boss under a quarter of its HP acts twice a round */
                if ((b->mon[i].flags & MF_BOSS) && b->foe[i].hp < b->mon[i].hp / 4 && n < LDV_ORDER_MAX) {
                    key[n] = (uint8_t)(b->mon[i].agl / 2 + ldv_rand(16));
                    ids[n++] = (uint8_t)(4 + i);
                }
            }
        }
    }
    for (i = 1; i < n; i++) {
        uint8_t k = key[i], id = ids[i];
        j = i;
        while (j > 0 && key[j - 1] < k) {
            key[j] = key[j - 1];
            ids[j] = ids[j - 1];
            j--;
        }
        key[j] = k;
        ids[j] = id;
    }
    for (i = 0; i < n; i++) {
        b->order[i] = ids[i];
    }
    b->ocount = n;
    b->opos = 0;
}

/* party attack on one foe */
static void party_attack(ldv_battle_t *b, uint8_t actor, uint8_t target, ldv_event_t *ev) {
    ldv_member_t *m = &ldv_g.m[actor];
    ldv_weapon_t w;
    uint8_t hits = ldv_party_hits(m);
    uint8_t atk = ldv_party_atk(m);
    uint8_t h;
    uint8_t landed = 0;
    uint16_t total = 0;
    uint8_t flag = 0;
    int16_t p;
    ldv_wpn_get(m->wpn, &w);
    ev_clear(ev, EV_ATTACK, actor, 0);
    ev->ntar = 1;
    ev->tar[0] = target;
    ev->hits = hits;
    p = ff_hit_pct((int16_t)(hit_skill(m) + w.hit), (int16_t)b->mon[target].agl);
    for (h = 0; h < hits; h++) {
        if (b->foe[target].hp == 0) {
            break;
        }
        if ((b->foe[target].status & ST_SLEEP) || chance((uint8_t)p)) {
            int16_t d = (int16_t)(ff_roll(atk) - b->mon[target].def);
            uint8_t fl = 0;
            if (d < 1) {
                d = 1;
            }
            if (ldv_rand(24) == 0) {
                d = (int16_t)(d * 2);
                flag |= EF_CRIT;
            }
            total = (uint16_t)(total + d);
            landed++;
            damage_foe(b, target, (uint16_t)d, &fl);
            flag |= fl;
        }
    }
    ev->val[0] = total;
    ev->arg = landed;
    if (landed == 0) {
        flag |= EF_MISS;
    }
    ev->flag[0] = flag;
}

/* a foe physical blow against one party member; returns damage dealt (0 on miss) */
static uint16_t foe_blow(const ldv_mon_t *mon, ldv_member_t *t, uint8_t mult, uint8_t *flag) {
    /* FF1: party evade is 48 + agility */
    int16_t p = ff_hit_pct((int16_t)mon->hit, (int16_t)(48 + t->agl));
    int16_t d;
    if (t->status & ST_SLEEP) {
        p = 100;
    }
    if (!chance((uint8_t)p)) {
        *flag |= EF_MISS;
        return 0;
    }
    d = (int16_t)(ff_roll((uint16_t)(mon->atk * mult)) - ldv_party_def(t) / 2);
    if ((mon->flags & MF_BOSS) && ldv_rand(16) == 0) {
        d = (int16_t)(d * 2);                                /* bosses can land critical blows */
        *flag |= EF_CRIT;
    }
    if (d < 1) {
        d = 1;
    }
    if (hurt_member(t, (uint16_t)d)) {
        *flag |= EF_KILL;
    }
    return (uint16_t)d;
}

static void foe_act(ldv_battle_t *b, uint8_t j, ldv_event_t *ev) {
    const ldv_mon_t *mon = &b->mon[j];
    ldv_foe_t *fo = &b->foe[j];
    uint8_t act;
    uint8_t i, t;
    /* Boss scripts, in the manner of FF IV/VI bosses: below half HP the boss turns serious, and every
     * third turn it gathers power, telegraphing a party-wide blow on its next turn (time to heal). */
    if (mon->flags & MF_BOSS) {
        fo->turn++;
        if (fo->charge) {
            act = E_QUAKE;
            fo->charge = 0;
        } else if (fo->hp < mon->hp / 2 && (fo->turn % 3) == 0) {
            act = E_CHARGE;
            fo->charge = 1;
        } else {
            act = mon->ai[ldv_rand(4)];
            if (fo->hp < mon->hp / 2 && act == E_ATTACK) act = E_DOUBLE;
        }
    } else {
        act = mon->ai[ldv_rand(4)];
    }
    if (act == E_HEAL && b->foe[j].hp >= mon->hp) {
        act = E_ATTACK;
    }
    switch (act) {
    case E_ATTACK:
    case E_DOUBLE:
    case E_CRUSH: {
        uint8_t hits = act == E_DOUBLE ? 2 : 1;
        uint8_t mult = act == E_CRUSH ? 2 : 1;
        uint8_t h, fl = 0;
        uint16_t total = 0;
        t = pick_party();
        ev_clear(ev, EV_FOE_ATTACK, j, act);
        ev->ntar = 1;
        ev->tar[0] = t;
        ev->hits = hits;
        for (h = 0; h < hits; h++) {
            if (ldv_g.m[t].status & ST_KO) {
                break;
            }
            total = (uint16_t)(total + foe_blow(mon, &ldv_g.m[t], mult, &fl));
        }
        if (total > 0) {
            fl &= (uint8_t)~EF_MISS;
        }
        ev->val[0] = total;
        ev->flag[0] = fl;
        break;
    }
    case E_POISON:
    case E_MUTE: {
        uint8_t fl = 0;
        t = pick_party();
        ev_clear(ev, EV_FOE_SKILL, j, act);
        ev->ntar = 1;
        ev->tar[0] = t;
        ev->val[0] = foe_blow(mon, &ldv_g.m[t], 1, &fl);
        if (!(fl & EF_MISS) && !(fl & EF_KILL) && chance(60)) {
            ldv_g.m[t].status |= act == E_POISON ? ST_POISON : ST_MUTE;
            fl |= EF_STATUS;
        }
        ev->flag[0] = fl;
        break;
    }
    case E_CHARGE:
        ev_clear(ev, EV_FOE_SKILL, j, act);   /* "<boss> gathers power..." */
        break;
    case E_SLEEP:
    case E_CUT:
    case E_QUAKE:
    case E_FIRE:
    case E_ICE:
        ev_clear(ev, EV_FOE_SKILL, j, act);
        for (i = 0; i < LDV_PARTY; i++) {
            ldv_member_t *m = &ldv_g.m[i];
            uint8_t fl = 0;
            uint16_t d = 0;
            if (m->status & ST_KO) {
                continue;
            }
            if (act == E_SLEEP) {
                if (chance(50)) {
                    m->status |= ST_SLEEP;
                    fl |= EF_STATUS;
                } else {
                    fl |= EF_NOEFFECT;
                }
            } else {
                int16_t v = act == E_QUAKE
                    ? (int16_t)(ff_roll((uint16_t)(mon->atk + mon->atk / 2)) - ldv_party_def(m) / 2)
                    : (int16_t)(spread((uint16_t)(act == E_CUT ? mon->atk : mon->atk * 3 / 4 + 4)) - m->intl / 4);
                if (v < 1) {
                    v = 1;
                }
                d = (uint16_t)v;
                if (hurt_member(m, d)) {
                    fl |= EF_KILL;
                } else if (act == E_CUT && chance(30)) {
                    m->status |= ST_SLEEP;
                    fl |= EF_STATUS;
                }
            }
            ev->tar[ev->ntar] = i;
            ev->val[ev->ntar] = d;
            ev->flag[ev->ntar] = fl;
            ev->ntar++;
        }
        break;
    case E_BOLT: {
        uint8_t fl = 0;
        int16_t v;
        t = pick_party();
        ev_clear(ev, EV_FOE_SKILL, j, act);
        ev->ntar = 1;
        ev->tar[0] = t;
        v = (int16_t)(spread((uint16_t)(mon->atk * 2)) - ldv_g.m[t].intl / 3);
        if (v < 1) {
            v = 1;
        }
        ev->val[0] = (uint16_t)v;
        if (hurt_member(&ldv_g.m[t], (uint16_t)v)) {
            fl |= EF_KILL;
        }
        ev->flag[0] = fl;
        break;
    }
    case E_DRAIN: {
        uint8_t fl = 0;
        uint16_t d;
        t = pick_party();
        ev_clear(ev, EV_FOE_SKILL, j, act);
        ev->ntar = 1;
        ev->tar[0] = t;
        d = (uint16_t)(spread(mon->atk) / 2 + 1);
        if (d > ldv_g.m[t].hp) {
            d = ldv_g.m[t].hp;
        }
        ev->val[0] = d;
        ev->val[1] = d;
        if (hurt_member(&ldv_g.m[t], d)) {
            fl |= EF_KILL;
        }
        ev->flag[0] = fl;
        if ((uint32_t)b->foe[j].hp + d > mon->hp) {
            b->foe[j].hp = mon->hp;
        } else {
            b->foe[j].hp = (uint16_t)(b->foe[j].hp + d);
        }
        break;
    }
    case E_HEAL: {
        uint16_t amt = (uint16_t)(mon->hp / 4);
        ev_clear(ev, EV_FOE_SKILL, j, act);
        if ((uint32_t)b->foe[j].hp + amt > mon->hp) {
            amt = (uint16_t)(mon->hp - b->foe[j].hp);
        }
        b->foe[j].hp = (uint16_t)(b->foe[j].hp + amt);
        ev->val[0] = amt;
        break;
    }
    default:
        ev_clear(ev, EV_SKIP, j, 0);
        break;
    }
}

/* runs the next queued action for combatant `who`; returns 0 when that combatant does nothing */
uint8_t ldv_run_action(ldv_battle_t *b, uint8_t who, ldv_event_t *ev) BANKED {
    if (who >= 4) {
        uint8_t j = (uint8_t)(who - 4);
        if (!foe_alive(b, j) || (b->foe[j].status & ST_SLEEP)) {
            return 0;
        }
        foe_act(b, j, ev);
        return 1;
    } else {
        ldv_member_t *m = &ldv_g.m[who];
        uint8_t target = b->ctgt[who];
        if (m->status & (ST_KO | ST_SLEEP)) {
            return 0;
        }
        switch (b->cmd[who]) {
        case CMD_FIGHT:
            if (!foe_alive(b, target)) {
                if (ldv_battle_state(b) != 0) {
                    return 0;
                }
                target = ldv_first_foe(b);
            }
            party_attack(b, who, target, ev);
            return 1;
        case CMD_MAGIC: {
            ldv_spell_t s;
            ldv_spell_get(b->carg[who], &s);
            if (s.target <= TG_ALLFOE && ldv_battle_state(b) != 0) {
                return 0;
            }
            ldv_cast(who, b->carg[who], target, b, ev);
            return 1;
        }
        case CMD_ITEM:
            ldv_use_item(b->carg[who], target, ev);
            ev->actor = who;
            return 1;
        case CMD_RUN: {
            uint8_t i;
            int16_t p = 45;
            ev_clear(ev, EV_RUN, who, 0);
            for (i = 0; i < b->nfoe; i++) {
                if (b->foe[i].hp > 0) {
                    p = (int16_t)(p - b->mon[i].agl / 6);
                }
            }
            p = (int16_t)(p + m->agl / 2 + m->lv);
            if (p < 10) {
                p = 10;
            }
            if (p > 90) {
                p = 90;
            }
            if ((b->flags & BF_NORUN) || !chance((uint8_t)p)) {
                ev->flag[0] = EF_MISS;
            } else {
                b->flags |= BF_ESCAPED;
            }
            return 1;
        }
        default:
            return 0;
        }
    }
}

uint8_t ldv_poison_tick(uint8_t member, ldv_event_t *ev) BANKED {
    ldv_member_t *m = &ldv_g.m[member];
    uint16_t d;
    if (!(m->status & ST_POISON) || (m->status & ST_KO)) {
        return 0;
    }
    d = (uint16_t)(m->mhp / 32 + 1);
    ev_clear(ev, EV_POISON, member, 0);
    ev->ntar = 1;
    ev->tar[0] = member;
    if (d >= m->hp) {
        d = (uint16_t)(m->hp - 1);
    }
    m->hp = (uint16_t)(m->hp - d);
    ev->val[0] = d;
    return d > 0;
}

void ldv_wake_tick(ldv_battle_t *b) BANKED {
    uint8_t i;
    for (i = 0; i < LDV_PARTY; i++) {
        if ((ldv_g.m[i].status & ST_SLEEP) && chance(45)) {
            ldv_g.m[i].status &= (uint8_t)~ST_SLEEP;
        }
    }
    for (i = 0; i < b->nfoe; i++) {
        if ((b->foe[i].status & ST_SLEEP) && chance(34)) {
            b->foe[i].status &= (uint8_t)~ST_SLEEP;
        }
    }
}

void ldv_foe_round_done(ldv_battle_t *b) BANKED {
    b->flags &= (uint8_t)~(BF_FIRST | BF_AMBUSH);
    memset(b->cmd, 0, sizeof(b->cmd));
}

void ldv_rewards(ldv_battle_t *b, uint16_t *exp_each, uint16_t *gold, uint8_t *levelups) BANKED {
    uint8_t i;
    uint16_t exp = 0, g = 0;
    uint8_t alive = ldv_alive_count();
    for (i = 0; i < b->nfoe; i++) {
        exp = (uint16_t)(exp + b->mon[i].exp);
        g = (uint16_t)(g + b->mon[i].gold);
    }
    b->tot_exp = exp;
    b->tot_gold = g;
    *exp_each = alive ? (uint16_t)(exp / alive) : 0;
    if (exp > 0 && *exp_each == 0) {
        *exp_each = 1;
    }
    *gold = g;
    if ((uint32_t)ldv_g.gold + g > LDV_GOLD_CAP) {
        ldv_g.gold = LDV_GOLD_CAP;
    } else {
        ldv_g.gold = (uint16_t)(ldv_g.gold + g);
    }
    for (i = 0; i < LDV_PARTY; i++) {
        levelups[i] = ldv_gain_exp(&ldv_g.m[i], *exp_each);
    }
}

void ldv_after_battle(void) BANKED {
    uint8_t i;
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_g.m[i].status &= (uint8_t) ~(ST_SLEEP | ST_MUTE);
    }
}
