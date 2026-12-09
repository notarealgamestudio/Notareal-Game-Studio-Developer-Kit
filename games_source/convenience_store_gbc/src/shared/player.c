/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <stdint.h>

#include "rt/rt.h"
#include "shared/player.h"

uint8_t player_x;
uint8_t player_y;
uint8_t player_step;
static const uint8_t *grid;

void player_place(uint8_t x, uint8_t y) {
    rt_spawn_actor(RT_PLAYER, x, y, PLAYER_TILE);
    player_x = x;
    player_y = y;
}

void player_grid(const uint8_t *bits) {
    grid = bits;
}

uint8_t player_solid(uint8_t x, uint8_t y) {
    uint8_t col = (uint8_t)((uint8_t)(x - 8) >> 3);
    uint8_t row = (uint8_t)((uint8_t)(y - 16) >> 3);
    if (col >= 20 || row >= 18) {
        return 1;
    }
    return (uint8_t)(grid[(uint8_t)(row * 3 + (col >> 3))] & (0x80 >> (col & 7)));
}

void player_update(void) {
    rt_actor_t *hero = rt_player();
    if (!hero) {
        return;
    }
    rt_move_topdown(hero, player_solid);
    if (hero->x != player_x || hero->y != player_y) {
        player_step++;
    }
    player_x = hero->x;
    player_y = hero->y;
}

void player_move(uint8_t x, uint8_t y) {
    rt_actor_t *hero = rt_player();
    if (hero) {
        hero->x = x;
        hero->y = y;
    }
    player_x = x;
    player_y = y;
}

uint8_t player_near(uint8_t col, uint8_t row) {
    uint8_t cx = (uint8_t)((uint8_t)(player_x - 4) >> 3);
    uint8_t cy = (uint8_t)((uint8_t)(player_y - 12) >> 3);
    return (uint8_t)(cx + 1 - col) < 3 && (uint8_t)(cy + 1 - row) < 3;
}
