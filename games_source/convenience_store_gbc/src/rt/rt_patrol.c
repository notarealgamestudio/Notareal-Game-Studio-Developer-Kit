/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

void rt_patrol_update(void) {
    rt_actor_t *enemy;
    if (rt_paused()) {
        return;
    }
    for (enemy = rt_actors; enemy != rt_actors + RT_ACTORS; enemy++) {
        if (enemy->kind != RT_ENEMY) {
            continue;
        }
        if (!enemy->vx) {
            enemy->vx = (int8_t)rt_patrol.speed;
        }
        enemy->x = (uint8_t)(enemy->x + enemy->vx);
        if (enemy->x < 16 || enemy->x > 152 || rt_solid(enemy->x, enemy->y)) {
            enemy->vx = (int8_t)(-enemy->vx);
            enemy->x = (uint8_t)(enemy->x + enemy->vx);
        }
    }
}
