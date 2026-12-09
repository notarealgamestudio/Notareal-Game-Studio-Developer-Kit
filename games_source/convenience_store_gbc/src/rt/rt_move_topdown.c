/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

typedef uint8_t (*rt_solid_t)(uint8_t x, uint8_t y);

static uint8_t column(rt_solid_t solid, uint8_t x, uint8_t y) {
    return solid(x, y) || solid(x, (uint8_t)(y + 7));
}

static uint8_t row(rt_solid_t solid, uint8_t x, uint8_t y) {
    return solid(x, y) || solid((uint8_t)(x + 7), y);
}

void rt_move_topdown(rt_actor_t *actor, uint8_t (*solid)(uint8_t x, uint8_t y)) {
    uint8_t i;
    uint8_t step;
    uint8_t next;
    if (!actor) {
        return;
    }
    for (step = 0; step < rt_topdown.speed; step++) {
        if (rt_down(RT_RIGHT) && actor->x < rt_topdown.max_x) {
            next = (uint8_t)(actor->x + 1);
            if (!solid || !column(solid, (uint8_t)(next + 7), actor->y)) {
                actor->x = next;
            }
        } else if (rt_down(RT_LEFT) && actor->x > rt_topdown.min_x) {
            next = (uint8_t)(actor->x - 1);
            if (!solid || !column(solid, next, actor->y)) {
                actor->x = next;
            }
        }
        if (rt_down(RT_DOWN) && actor->y < rt_topdown.max_y) {
            next = (uint8_t)(actor->y + 1);
            if (!solid || !row(solid, actor->x, (uint8_t)(next + 7))) {
                actor->y = next;
            }
        } else if (rt_down(RT_UP) && actor->y > rt_topdown.min_y) {
            next = (uint8_t)(actor->y - 1);
            if (!solid || !row(solid, actor->x, next)) {
                actor->y = next;
            }
        }
    }
    for (i = 0; i < rt_player_hook_count; i++) {
        rt_player_hooks[i](actor);
    }
}
