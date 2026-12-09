/* Built with love and passion on retroable.dev */

#ifndef SHARED_LIFE_H
#define SHARED_LIFE_H
#include <stdint.h>

#include "rt/rt.h"
#define CELL_X_START 16
#define CELL_Y_START 48
#define LIFE_MAX 24
typedef struct {
    uint16_t money;
    uint8_t hunger, energy, fitness, lifts;
    uint8_t boxes, price, rep, shirt;
    uint8_t friends[3];
    uint8_t town_x, town_y;
    uint8_t ready;
} life_t;
extern life_t life;
extern uint8_t life_talking;
void life_init(void);
uint8_t life_friends(void);
void life_hud(void);
void life_msg(const char *text);
void life_add(uint8_t amount);
uint8_t life_pay(uint8_t amount);
void life_rep(int8_t delta);
void life_tick(uint8_t frame);
void life_talk(uint8_t who);
uint8_t life_talk_update(void);
#endif
