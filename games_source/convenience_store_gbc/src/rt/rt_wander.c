/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

void rt_wander_update(void) {
    rt_actor_t *npc;
    if (rt_paused() || !rt_wander.speed) {
        return;
    }
    for (npc = rt_actors; npc != rt_actors + RT_ACTORS; npc++) {
        if (npc->kind != RT_NPC) {
            continue;
        }
        if (!npc->vx) {
            npc->vx = (int8_t)rt_wander.speed;
        }
        npc->x = (uint8_t)(npc->x + npc->vx);
        if (npc->x < 16 || npc->x > 152) {
            npc->vx = (int8_t)(-npc->vx);
            npc->x = (uint8_t)(npc->x + npc->vx);
        }
    }
}
