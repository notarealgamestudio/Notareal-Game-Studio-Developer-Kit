/* Last Daydream V: window text and menus (ldv_ui.c), field menus (ldv_menu.c) */
#ifndef LDV_UI_H
#define LDV_UI_H
#include <stdint.h>
#ifdef __SDCC
#include <gb/gb.h>
#endif

extern uint8_t lu_top;
void lu_open(uint8_t top) BANKED;
void lu_close(void) BANKED;
void lu_print(uint8_t x, uint8_t y) BANKED;
void lu_wait(void) BANKED;
void lu_pause(uint8_t frames) BANKED;
void lu_message(void) BANKED;
void lu_note(void) BANKED;
uint8_t lu_menu(uint8_t x, uint8_t y) BANKED;
void lu_num(char *s, uint16_t v) BANKED;
void lu_numw(char *s, uint16_t v, uint8_t w) BANKED;

/* ldv_menu.c */
extern uint8_t lm_request;
uint8_t lm_main(void) BANKED;              /* START menu on the field; returns 1 = save, 2 = quit */
void lm_shop(uint8_t map, uint8_t tile) BANKED;
uint8_t lm_inn(uint16_t price) BANKED;     /* 1 = rested */
void lm_status(void) BANKED;
void lm_member_name(uint8_t i) BANKED;     /* ui_text = "FIGHTER" etc. */

#endif
