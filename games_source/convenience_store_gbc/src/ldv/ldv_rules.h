/* Last Daydream V: game rules (stats, damage, battle turns, items, spells).  No hardware calls. */

#ifndef LDV_RULES_H
#define LDV_RULES_H
#include "ldv/ldv_defs.h"

void ldv_seed(uint16_t s) BANKED;
uint8_t ldv_rand(uint8_t n) BANKED;

uint8_t ldv_flag_get(uint8_t f) BANKED;
void ldv_flag_set(uint8_t f) BANKED;

void ldv_new_game(const uint8_t *job_ids) BANKED;
void ldv_recalc(ldv_member_t *m, uint8_t full) BANKED;
uint8_t ldv_spell_known(const ldv_member_t *m, uint8_t spell) BANKED;
uint8_t ldv_gain_exp(ldv_member_t *m, uint16_t exp) BANKED;
uint8_t ldv_party_atk(const ldv_member_t *m) BANKED;
uint8_t ldv_party_def(const ldv_member_t *m) BANKED;
uint8_t ldv_party_hits(const ldv_member_t *m) BANKED;
uint8_t ldv_can_equip(uint8_t member, uint8_t is_armor, uint8_t id) BANKED;

uint8_t ldv_use_item(uint8_t item, uint8_t who, ldv_event_t *ev) BANKED;
uint8_t ldv_cast(uint8_t actor, uint8_t spell, uint8_t target, ldv_battle_t *b, ldv_event_t *ev) BANKED;
void ldv_inn_rest(void) BANKED;
void ldv_tent_rest(void) BANKED;
uint8_t ldv_step_poison(void) BANKED;
void ldv_defeat_penalty(void) BANKED;

void ldv_battle_start(ldv_battle_t *b, uint8_t form, uint8_t allow_surprise) BANKED;
uint8_t ldv_battle_state(const ldv_battle_t *b) BANKED;
void ldv_build_order(ldv_battle_t *b) BANKED;
uint8_t ldv_run_action(ldv_battle_t *b, uint8_t who, ldv_event_t *ev) BANKED;
uint8_t ldv_poison_tick(uint8_t member, ldv_event_t *ev) BANKED;
void ldv_wake_tick(ldv_battle_t *b) BANKED;
void ldv_foe_round_done(ldv_battle_t *b) BANKED;
uint8_t ldv_first_foe(const ldv_battle_t *b) BANKED;
void ldv_rewards(ldv_battle_t *b, uint16_t *exp_each, uint16_t *gold, uint8_t *levelups) BANKED;
void ldv_after_battle(void) BANKED;
uint8_t ldv_alive_count(void) BANKED;

#endif
