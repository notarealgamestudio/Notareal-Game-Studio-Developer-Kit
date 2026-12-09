/* Last Daydream V: the front end's entry points (ldv_play.c, ldv_field.c, ldv_battle.c) */
#ifndef LDV_PLAY_H
#define LDV_PLAY_H
#include <stdint.h>
#ifdef __SDCC
#include <gb/gb.h>
#endif

#define LF_CONTINUE 0
#define LF_QUIT 1
#define LF_ENDING 2

/* ldv_play.c */
uint8_t ldv_play(void) BANKED;          /* the whole phone game; returns 1 if the Director was beaten */
void lp_save(void) BANKED;
void lp_game_over(void) BANKED;

/* ldv_field.c */
void lf_load(void) BANKED;
uint8_t lf_run(void) BANKED;

/* ldv_battle.c: returns 1 win, 2 lose, 3 escaped */
extern uint8_t lb_last;
uint8_t lb_run(uint8_t form, uint8_t boss, uint8_t variant) BANKED;

#endif
