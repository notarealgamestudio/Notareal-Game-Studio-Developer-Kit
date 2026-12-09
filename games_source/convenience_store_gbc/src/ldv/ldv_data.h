/* Last Daydream V: data accessors (all BANKED, copy out of ROM into RAM). */

#ifndef LDV_DATA_H
#define LDV_DATA_H
#include "ldv/ldv_defs.h"

void ldv_job_get(uint8_t id, ldv_job_t *out) BANKED;
void ldv_wpn_get(uint8_t id, ldv_weapon_t *out) BANKED;
void ldv_arm_get(uint8_t id, ldv_armor_t *out) BANKED;
void ldv_item_get(uint8_t id, ldv_item_t *out) BANKED;
void ldv_spell_get(uint8_t id, ldv_spell_t *out) BANKED;
void ldv_mon_get(uint8_t id, ldv_mon_t *out) BANKED;
void ldv_form_get(uint8_t id, ldv_form_t *out) BANKED;
uint8_t ldv_zone_form(uint8_t zone, uint8_t roll) BANKED;
uint16_t ldv_exp_need(uint8_t lv) BANKED;
uint8_t ldv_shop_get(uint8_t map, uint8_t tile, uint8_t *list) BANKED;
void ldv_text_get(uint8_t id, char *buf) BANKED;
void ldv_map_get(uint8_t id, ldv_mapinfo_t *out) BANKED;
uint8_t ldv_map_tile(uint8_t map, uint8_t x, uint8_t y) BANKED;
uint8_t ldv_world_zone(uint8_t x, uint8_t y) BANKED;
uint8_t ldv_warp_at(uint8_t map, uint8_t x, uint8_t y, ldv_warp_t *out) BANKED;
uint8_t ldv_chest_at(uint8_t map, uint8_t x, uint8_t y, ldv_chest_t *out) BANKED;
uint8_t ldv_npc_at(uint8_t map, uint8_t x, uint8_t y, ldv_npc_t *out) BANKED;
uint8_t ldv_boss_at(uint8_t map, uint8_t x, uint8_t y, ldv_boss_t *out) BANKED;
uint8_t ldv_exit_point(uint8_t map, uint8_t *x, uint8_t *y) BANKED;
uint8_t ldv_flag_cells(uint8_t map, uint8_t *xs, uint8_t *ys, uint8_t *flags, uint8_t *kinds) BANKED;

#endif
