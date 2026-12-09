/* Built with love and passion on retroable.dev */

#ifndef SHARED_PLAYER_H
#define SHARED_PLAYER_H
#include <stdint.h>
#define PLAYER_TILE 0
#define CELL_X(c) ((uint8_t)((c) * 8 + 8))
#define CELL_Y(r) ((uint8_t)((r) * 8 + 16))
extern uint8_t player_x;
extern uint8_t player_y;
extern uint8_t player_step;
void player_place(uint8_t x, uint8_t y);
void player_grid(const uint8_t *bits);
uint8_t player_solid(uint8_t x, uint8_t y);
void player_update(void);
void player_move(uint8_t x, uint8_t y);
uint8_t player_near(uint8_t col, uint8_t row);
#endif
