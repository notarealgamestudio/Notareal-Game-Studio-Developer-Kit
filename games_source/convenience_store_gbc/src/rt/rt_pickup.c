/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

uint8_t rt_pickups;

void rt_pickup_reset(void) {
    rt_pickups = 0;
}

void rt_pickup_update(void) {
    uint8_t span = (uint8_t)(rt_pickup_cfg.size - 1);
    uint8_t width = (uint8_t)(rt_pickup_cfg.size * 2 - 1);
    uint8_t px;
    uint8_t py;
    uint8_t add;
    rt_actor_t *item;
    rt_actor_t *player = rt_player();
    if (!player || !rt_count(RT_PICKUP)) {
        return;
    }
    px = (uint8_t)(player->x + span);
    py = (uint8_t)(player->y + span);
    for (item = rt_actors; item != rt_actors + RT_ACTORS; item++) {
        if (item->kind != RT_PICKUP || (uint8_t)(px - item->x) >= width || (uint8_t)(py - item->y) >= width) {
            continue;
        }
        add = item->hp ? item->hp : 1;
        rt_pickups = (uint8_t)(rt_pickups > (uint8_t)(255 - add) ? 255 : rt_pickups + add);
        if (item->timer) {
            rt_picked = item->timer;
        }
        rt_kill(item);
        rt_events |= RT_EV_PICKUP;
    }
}
