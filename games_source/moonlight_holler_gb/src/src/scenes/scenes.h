#ifndef SCENES_H
#define SCENES_H
#include <stdint.h>
#define SECTION_TOWN 2
void town_enter(void) BANKED;
uint8_t town_frame(uint8_t keys, uint8_t prev) BANKED;
#define SECTION_AIR_HOCKEY 3
void air_hockey_enter(void) BANKED;
uint8_t air_hockey_frame(uint8_t keys, uint8_t prev) BANKED;
#define SECTION_BRAWLER 4
void brawler_enter(void) BANKED;
uint8_t brawler_frame(uint8_t keys, uint8_t prev) BANKED;
uint8_t town_get_day(void) BANKED;
uint8_t town_get_happy(uint8_t species) BANKED; /* 0 = chickens, 1 = guinea pigs */
#define SECTION_BOOK 5
void book_enter(void) BANKED;
uint8_t book_frame(uint8_t keys, uint8_t prev) BANKED;
#define SECTION_MENU 6
void menu_enter(void) BANKED;
uint8_t menu_frame(uint8_t keys, uint8_t prev) BANKED;
uint8_t save_exists(void) BANKED;
uint8_t save_game(void) BANKED;
uint8_t save_load(void) BANKED;
#endif
