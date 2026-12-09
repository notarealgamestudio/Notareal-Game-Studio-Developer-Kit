/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

uint8_t rt_checkpoint_id;
uint8_t rt_checkpoint_section;
uint8_t rt_checkpoint_x;
uint8_t rt_checkpoint_y;

void rt_checkpoint_reset(void) {
    rt_actor_t *player = rt_player();
    rt_checkpoint_id = 0;
    rt_checkpoint_section = rt_level_section();
    rt_checkpoint_x = player ? (uint8_t)(player->x - 8 + rt_view_x) : 0;
    rt_checkpoint_y = player ? (uint8_t)(player->y - 16 + rt_view_y) : 0;
}

void rt_checkpoint_update(void) {
    uint8_t mx;
    uint8_t my;
    uint8_t ox;
    uint8_t oy;
    uint8_t id = 0;
    uint8_t span = (uint8_t)(rt_checkpoint_cfg.size - 1);
    uint8_t width = (uint8_t)(rt_checkpoint_cfg.size * 2 - 1);
    uint8_t section = rt_level_section();
    const rt_object_t *object = rt_objects;
    const rt_object_t *end = rt_objects + rt_object_count;
    rt_actor_t *player = rt_player();
    if (!player) {
        return;
    }
    mx = (uint8_t)(player->x - 8 + rt_view_x + span);
    my = (uint8_t)(player->y - 16 + rt_view_y + span);
    for (; object != end; object++) {
        id++;
        if (object->kind != RT_OBJ_CHECKPOINT || object->section != section) {
            continue;
        }
        ox = (uint8_t)(object->x << 3);
        oy = (uint8_t)(object->y << 3);
        if ((uint8_t)(mx - ox) >= width || (uint8_t)(my - oy) >= width) {
            continue;
        }
        if (rt_checkpoint_id != id) {
            rt_checkpoint_id = id;
            rt_checkpoint_section = section;
            rt_checkpoint_x = ox;
            rt_checkpoint_y = oy;
            rt_events |= RT_EV_CHECKPOINT;
        }
        return;
    }
}

void rt_respawn(void) {
    rt_actor_t *player = rt_player();
    if (!player) {
        return;
    }
    player->x = (uint8_t)(rt_checkpoint_x + 8 - rt_view_x);
    player->y = (uint8_t)(rt_checkpoint_y + 16 - rt_view_y);
    player->vy = 0;
    player->timer = 0;
    player->phase = 0;
}
