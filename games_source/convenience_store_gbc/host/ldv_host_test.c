/* Host-side tests for Last Daydream V rules.
 * Build:  gcc -std=c99 -O1 -Wall -Wextra -Wno-unknown-pragmas -Isrc test/ldv_host_test.c \
 *             src/ldv/ldv_data.c src/ldv/ldv_rules.c -o /tmp/ldv_test
 * Usage:  /tmp/ldv_test grind | dungeon | all */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ldv/ldv_data.h"
#include "ldv/ldv_defs.h"
#include "ldv/ldv_rules.h"

static uint8_t potions_used;

static uint8_t lowest_ally(void) {
    uint8_t i, best = 0;
    uint16_t bp = 9999;
    for (i = 0; i < LDV_PARTY; i++) {
        if (ldv_g.m[i].status & ST_KO) {
            continue;
        }
        if ((uint16_t)(ldv_g.m[i].hp * 100 / ldv_g.m[i].mhp) < bp) {
            bp = (uint16_t)(ldv_g.m[i].hp * 100 / ldv_g.m[i].mhp);
            best = i;
        }
    }
    return best;
}

static uint8_t pct(uint8_t i) {
    return (uint8_t)(ldv_g.m[i].hp * 100 / ldv_g.m[i].mhp);
}

static uint8_t can(uint8_t i, uint8_t sp) {
    ldv_spell_t s;
    ldv_member_t *m = &ldv_g.m[i];
    ldv_spell_get(sp, &s);
    return ldv_spell_known(m, sp) && m->mp[s.level - 1] > 0 && !(m->status & (ST_MUTE | ST_SLEEP | ST_KO));
}

static uint8_t strongest_foe(ldv_battle_t *b) {
    uint8_t i, best = ldv_first_foe(b);
    for (i = 0; i < b->nfoe; i++) {
        if (b->foe[i].hp > b->foe[best].hp) {
            best = i;
        }
    }
    return best;
}

static uint8_t weakest_foe(ldv_battle_t *b) {
    uint8_t i, best = ldv_first_foe(b);
    for (i = 0; i < b->nfoe; i++) {
        if (b->foe[i].hp > 0 && b->foe[i].hp < b->foe[best].hp) {
            best = i;
        }
    }
    return best;
}

static void choose(ldv_battle_t *b, uint8_t i) {
    ldv_member_t *m = &ldv_g.m[i];
    uint8_t j, injured = 0, dead = 0, undead = 0;
    if (m->status & (ST_KO | ST_SLEEP)) {
        b->cmd[i] = CMD_NONE;
        return;
    }
    for (j = 0; j < LDV_PARTY; j++) {
        if (ldv_g.m[j].status & ST_KO) {
            dead++;
        } else if (pct(j) < 55) {
            injured++;
        }
    }
    for (j = 0; j < b->nfoe; j++) {
        if (b->foe[j].hp > 0 && (b->mon[j].flags & MF_UNDEAD)) {
            undead++;
        }
    }
    b->cmd[i] = CMD_FIGHT;
    b->ctgt[i] = weakest_foe(b);
    /* emergency potion */
    if (pct(i) < 30 && ldv_g.items[I_HIPOT] > 0) {
        b->cmd[i] = CMD_ITEM;
        b->carg[i] = I_HIPOT;
        b->ctgt[i] = i;
        potions_used++;
        return;
    }
    if (pct(i) < 30 && ldv_g.items[I_POTION] > 0) {
        b->cmd[i] = CMD_ITEM;
        b->carg[i] = I_POTION;
        b->ctgt[i] = i;
        potions_used++;
        return;
    }
    if (m->job == J_WHITEMAGE || m->job == J_REDMAGE) {
        if (dead && can(i, 7)) {
            for (j = 0; j < LDV_PARTY; j++) {
                if (ldv_g.m[j].status & ST_KO) {
                    b->cmd[i] = CMD_MAGIC;
                    b->carg[i] = 7;
                    b->ctgt[i] = j;
                    return;
                }
            }
        }
        if (injured >= 2 && can(i, 8)) {
            b->cmd[i] = CMD_MAGIC;
            b->carg[i] = 8;
            return;
        }
        if (injured) {
            uint8_t sp = can(i, 4) ? 4 : (can(i, 1) ? 1 : 255);
            if (sp != 255) {
                b->cmd[i] = CMD_MAGIC;
                b->carg[i] = sp;
                b->ctgt[i] = lowest_ally();
                return;
            }
        }
        if (undead && can(i, 9)) {
            b->cmd[i] = CMD_MAGIC;
            b->carg[i] = 9;
            b->ctgt[i] = strongest_foe(b);
            return;
        }
    }
    if (m->job == J_BLACKMAGE || m->job == J_REDMAGE) {
        uint8_t alive = 0;
        for (j = 0; j < b->nfoe; j++) {
            alive += b->foe[j].hp > 0;
        }
        if (alive >= 2 && can(i, 3)) {
            b->cmd[i] = CMD_MAGIC;
            b->carg[i] = 3;
            return;
        }
        if (can(i, 6)) {
            b->cmd[i] = CMD_MAGIC;
            b->carg[i] = 6;
            b->ctgt[i] = strongest_foe(b);
            return;
        }
        if (can(i, 0)) {
            b->cmd[i] = CMD_MAGIC;
            b->carg[i] = 0;
            b->ctgt[i] = strongest_foe(b);
            return;
        }
    }
}

/* returns 1 win, 0 loss, 2 escaped */
static uint8_t fight(uint8_t form) {
    ldv_battle_t b;
    ldv_event_t ev;
    uint8_t round, i, k;
    ldv_battle_start(&b, form, 0);
    for (round = 0; round < 60; round++) {
        for (i = 0; i < LDV_PARTY; i++) {
            choose(&b, i);
        }
        ldv_build_order(&b);
        for (k = 0; k < b.ocount; k++) {
            if (ldv_battle_state(&b) != 0) {
                break;
            }
            ldv_run_action(&b, b.order[k], &ev);
        }
        if (ldv_battle_state(&b) != 0) {
            break;
        }
        for (i = 0; i < LDV_PARTY; i++) {
            ldv_poison_tick(i, &ev);
        }
        ldv_wake_tick(&b);
        ldv_foe_round_done(&b);
    }
    {
        uint8_t st = ldv_battle_state(&b);
        if (st == 1) {
            uint16_t e, g;
            uint8_t lv[4];
            ldv_rewards(&b, &e, &g, lv);
            ldv_after_battle();
            return 1;
        }
        ldv_after_battle();
        return st == 3 ? 2 : 0;
    }
}

static void between(void) {
    /* healers and potions patch the party up between battles */
    uint8_t i, tries;
    for (tries = 0; tries < 12; tries++) {
        uint8_t low = lowest_ally();
        uint8_t done = 0;
        if (ldv_g.m[low].status & ST_POISON) {
            ldv_g.m[low].status &= (uint8_t)~ST_POISON;
        }
        for (i = 0; i < LDV_PARTY && !done; i++) {
            if (pct(low) < 70 && can(i, 4)) {
                ldv_cast(i, 4, low, NULL, NULL);
                done = 1;
            } else if (pct(low) < 70 && can(i, 1)) {
                ldv_cast(i, 1, low, NULL, NULL);
                done = 1;
            }
        }
        if (!done && pct(low) < 45 && ldv_g.items[I_POTION] > 0) {
            ldv_use_item(I_POTION, low, NULL);
            potions_used++;
            done = 1;
        }
        if (!done) {
            break;
        }
    }
    for (i = 0; i < LDV_PARTY; i++) {
        if (ldv_g.m[i].status & ST_KO) {
            if (ldv_g.items[I_REVIVE] > 0) {
                ldv_use_item(I_REVIVE, i, NULL);
            } else {
                ldv_g.m[i].status = 0;
                ldv_g.m[i].hp = 1;
            }
        }
    }
}

/* equipment tiers, one row per job: weapon, armor */
static const uint8_t tier_gear[4][N_JOBS][2] = {
    {{2, 1}, {1, 0}, {0, 0}, {1, 2}, {5, 2}, {5, 2}},     /* start */
    {{4, 3}, {3, 4}, {7, 4}, {2, 2}, {9, 2}, {10, 2}},    /* Dreamton / Frostholm shops */
    {{6, 5}, {3, 4}, {7, 8}, {4, 6}, {9, 6}, {10, 6}},    /* mid dungeons */
    {{8, 7}, {11, 8}, {7, 8}, {8, 6}, {9, 6}, {10, 6}},   /* castle gear */
};

static void setup(const uint8_t *jobs, uint8_t lv, uint8_t tier) {
    uint8_t i;
    ldv_new_game(jobs);
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        m->lv = lv;
        m->exp = ldv_exp_need(lv);
        m->wpn = tier_gear[tier][m->job][0];
        m->arm = tier_gear[tier][m->job][1];
        ldv_recalc(m, 1);
    }
    ldv_g.items[I_POTION] = 12;
    ldv_g.items[I_HIPOT] = 4;
    ldv_g.items[I_REVIVE] = 2;
}

static const uint8_t comps[3][4] = {
    {J_FIGHTER, J_MONK, J_WHITEMAGE, J_BLACKMAGE},
    {J_FIGHTER, J_THIEF, J_REDMAGE, J_WHITEMAGE},
    {J_FIGHTER, J_FIGHTER, J_WHITEMAGE, J_BLACKMAGE},
};

static void grind(void) {
    uint8_t c;
    for (c = 0; c < 3; c++) {
        uint8_t reach[LDV_MAX_LV + 1];
        uint16_t battles = 0, losses = 0;
        uint8_t i, avg = 1, tier = 0;
        memset(reach, 0, sizeof(reach));
        ldv_seed((uint16_t)(1234 + c));
        ldv_new_game(comps[c]);
        ldv_g.items[I_POTION] = 12;
        while (avg < 20 && battles < 3000) {
            uint8_t zone;
            uint16_t sum = 0;
            for (i = 0; i < LDV_PARTY; i++) {
                sum = (uint16_t)(sum + ldv_g.m[i].lv);
            }
            avg = (uint8_t)(sum / LDV_PARTY);
            zone = avg < 4 ? 0 : avg < 7 ? 1 : avg < 9 ? 2 : avg < 11 ? 3 : avg < 13 ? 4 : avg < 15 ? 5 : avg < 17 ? 6 : 7;
            tier = avg < 4 ? 0 : avg < 11 ? 1 : avg < 15 ? 2 : 3;
            for (i = 0; i < LDV_PARTY; i++) {
                ldv_member_t *m = &ldv_g.m[i];
                m->wpn = tier_gear[tier][m->job][0];
                m->arm = tier_gear[tier][m->job][1];
            }
            if (!reach[avg]) {
                reach[avg] = 1;
                printf("  comp %u: avg level %2u after %4u battles (%u losses)\n", c, avg, battles, losses);
            }
            if (fight(ldv_zone_form(zone, ldv_rand(6))) == 0) {
                losses++;
                ldv_inn_rest();
            } else {
                between();
            }
            if (battles % 6 == 5) {
                ldv_inn_rest();
            }
            battles++;
        }
        printf("  comp %u done: %u battles, %u losses\n", c, battles, losses);
    }
}

static void dungeon(void) {
    static const struct { const char *name; uint8_t zone, boss, lvlo, lvhi, tier, enc; } d[5] = {
        {"WOOD   ", 1, 40, 4, 7, 0, 4},
        {"CAVE   ", 3, 41, 8, 11, 1, 5},
        {"CRYPT  ", 5, 42, 12, 15, 2, 5},
        {"CASTLE ", 6, 43, 15, 18, 2, 6},
        {"SET    ", 7, 44, 18, 20, 3, 6},
    };
    uint8_t di, c, lv;
    for (di = 0; di < 5; di++) {
        printf("%s boss form %u\n", d[di].name, d[di].boss);
        for (lv = d[di].lvlo; lv <= d[di].lvhi; lv++) {
            uint16_t wins[3] = {0, 0, 0};
            uint16_t used[3] = {0, 0, 0};
            const uint16_t trials = 200;
            for (c = 0; c < 3; c++) {
                uint16_t t;
                for (t = 0; t < trials; t++) {
                    uint8_t e, ok = 1;
                    setup(comps[c], lv, d[di].tier);
                    ldv_seed((uint16_t)(t * 37 + lv * 11 + c + di * 5 + 1));
                    potions_used = 0;
                    for (e = 0; e < d[di].enc && ok; e++) {
                        if (fight(ldv_zone_form(d[di].zone, ldv_rand(6))) == 0) {
                            ok = 0;
                        } else {
                            between();
                        }
                    }
                    if (ok) {
                        ldv_inn_rest();
                        ok = fight(d[di].boss) == 1;
                    }
                    wins[c] = (uint16_t)(wins[c] + ok);
                    used[c] = (uint16_t)(used[c] + potions_used);
                }
            }
            printf("  lv %2u: boss win%% A %3u  B %3u  C %3u   (potions/run %u %u %u)\n", lv, wins[0] * 100 / trials,
                   wins[1] * 100 / trials, wins[2] * 100 / trials, used[0] / trials, used[1] / trials, used[2] / trials);
        }
    }
}

static void checks(void) {
    ldv_member_t m;
    uint8_t i;
    int errors = 0;
    memset(&m, 0, sizeof(m));
    m.job = J_BLACKMAGE;
    m.lv = 1;
    ldv_recalc(&m, 1);
    if (m.mmax[0] != 2 || m.mmax[1] != 0) {
        printf("FAIL black mage L1 charges %u %u\n", m.mmax[0], m.mmax[1]);
        errors++;
    }
    m.lv = 20;
    ldv_recalc(&m, 1);
    if (m.mmax[2] == 0 || m.mmax[0] > 9) {
        printf("FAIL black mage L20 charges\n");
        errors++;
    }
    for (i = 0; i < N_MON; i++) {
        ldv_mon_t mon;
        ldv_mon_get(i, &mon);
        if (mon.hp == 0 || mon.name[0] == 0) {
            printf("FAIL monster %u empty\n", i);
            errors++;
        }
    }
    for (i = 0; i < N_FORM; i++) {
        ldv_form_t f;
        uint8_t k;
        ldv_form_get(i < 35 ? i : (uint8_t)(i > 39 ? i : 39), &f);
        for (k = 0; k < 4; k++) {
            if (f.m[k] != 0xFF && f.m[k] >= N_MON) {
                printf("FAIL form %u monster %u out of range\n", i, f.m[k]);
                errors++;
            }
        }
    }
    printf("checks: %d errors\n", errors);
}

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "all";
    checks();
    if (!strcmp(mode, "grind") || !strcmp(mode, "all")) {
        printf("GRIND\n");
        grind();
    }
    if (!strcmp(mode, "dungeon") || !strcmp(mode, "all")) {
        printf("DUNGEONS\n");
        dungeon();
    }
    return 0;
}
