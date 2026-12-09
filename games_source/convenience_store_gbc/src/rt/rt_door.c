/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

static uint8_t opened;

void rt_door_update(void) {
    rt_actor_t *player = rt_player();
    uint8_t dx;
    uint8_t dy;
    if (!player || rt_paused() || opened || !rt_pressed(rt_bindings.fire)) {
        return;
    }
    dx = player->x > rt_door.x ? (uint8_t)(player->x - rt_door.x) : (uint8_t)(rt_door.x - player->x);
    dy = player->y > rt_door.y ? (uint8_t)(player->y - rt_door.y) : (uint8_t)(rt_door.y - player->y);
    if (dx < 12 && dy < 12) {
        opened = 1;
        rt_events |= RT_EV_CHECKPOINT;
        rt_score_add(1);
    }
}
