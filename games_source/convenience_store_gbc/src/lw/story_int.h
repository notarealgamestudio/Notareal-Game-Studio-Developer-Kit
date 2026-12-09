/* private to the lw_story*.c / lw_ch*.c files: talk ids and the story functions shared between banks */
#ifndef STORY_INT_H
#define STORY_INT_H
#include <stdint.h>
#include <gb/gb.h>

#define T_STEVE 1
#define T_SHARMA 2
#define T_DOCTOR 3
#define T_PANDIT 4
#define T_MOM 5
#define T_LUNA 6
#define T_VANE 7
#define T_VAN 8
#define T_TEO 9
#define T_PRICE 10
#define T_DANI 11
#define T_RHETT 12
#define T_KEMI 13
#define T_GRAVE 14
#define T_BEN 15
#define T_SAMURAI 16
#define T_EXTRA 17
#define T_MARROW 18
#define T_OKAFOR 19
#define T_ANJALI 20
#define T_GUARD 21           /* 21-23: blacksite contractors */

#define MPOS(mx, my) ((uint16_t)(mx) * 16 + 8), ((uint16_t)(my) * 16 + 12)

void vane_session(void) BANKED;
void vane_talk(void) BANKED;
void vane_session2(void) BANKED;
uint8_t start_chapter2(void) BANKED;
void teo_talk(void) BANKED;
void price_talk(void) BANKED;
void dani_date(void) BANKED;
void dani_talk(void) BANKED;
uint8_t fly(uint8_t to_atlanta) BANKED;
void rhett_talk(void) BANKED;
void loft_desk(void) BANKED;
void loft_couch(void) BANKED;
uint8_t loft_escape(void) BANKED;
void justice(void) BANKED;
void steve_talk(void) BANKED;
void sharma_talk(void) BANKED;
void pandit_talk(void) BANKED;
void doctor_talk(void) BANKED;
/* st_choose copies its strings in the CALLER's bank (a banked function can't read another bank's const data) */
uint8_t st_menu(void) BANKED;
#define st_choose(title, items) (strcpy(ui_name, (title)), strcpy(ui_text, (items)), st_menu())
void st_restore(int8_t r) BANKED;
void st_backdrop(void) BANKED;
void st_buy_food(uint8_t price, uint8_t food, uint8_t energy, const char *done) BANKED;
#endif
