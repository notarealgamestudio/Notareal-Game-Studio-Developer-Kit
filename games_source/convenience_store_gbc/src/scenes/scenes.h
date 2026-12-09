/* Built with love and passion on retroable.dev */

#ifndef SCENES_H
#define SCENES_H
#include <gb/gb.h>
#include <stdint.h>
#define SECTION_TOWN 2
void town_enter(void) BANKED;
uint8_t town_frame(uint8_t keys, uint8_t prev) BANKED;
#define SECTION_GYM 3
void gym_enter(void) BANKED;
uint8_t gym_frame(uint8_t keys, uint8_t prev) BANKED;
#define SECTION_DAYDREAM 4
void daydream_enter(void) BANKED;
uint8_t daydream_frame(uint8_t keys, uint8_t prev) BANKED;
#define SECTION_WORLD 5
#endif
