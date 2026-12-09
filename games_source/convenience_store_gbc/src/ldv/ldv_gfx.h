/* Last Daydream V: graphics layer (ldv_gfx.c) */
#ifndef LDV_GFX_H
#define LDV_GFX_H
#include <stdint.h>
#ifdef __SDCC
#include <gb/gb.h>
#endif

void lg_field_load(uint8_t variant, uint8_t job) BANKED;
void lg_cell(uint8_t bx, uint8_t by, uint8_t mt) BANKED;
void lg_leader(uint8_t x, uint8_t y, uint8_t dir, uint8_t frame) BANKED;
void lg_leader_hide(void) BANKED;
void lg_cursor(uint8_t x, uint8_t y) BANKED;
void lg_hide_all(void) BANKED;

void lg_battle_load(const uint8_t *figs, const uint8_t *pals, uint8_t nfoe, uint8_t variant, const uint8_t *jobs) BANKED;
void lg_foe_show(uint8_t i, uint8_t mode) BANKED;
uint8_t lg_foe_x(uint8_t i) BANKED;
uint8_t lg_foe_y(uint8_t i) BANKED;
void lg_party(uint8_t i, uint8_t dx, uint8_t frame, uint8_t visible) BANKED;
void lg_bcursor(uint8_t x, uint8_t y) BANKED;
void lg_spark(uint8_t x, uint8_t y) BANKED;
void lg_flash_backdrop(uint8_t on) BANKED;

#endif
