/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

static uint8_t moved_x;
static uint8_t moved_y;

void rt_follow_reset(void) {
    moved_x = 0;
    moved_y = 0;
}

static void shift(int8_t dx, int8_t dy) {
    rt_actor_t *actor;
    for (actor = rt_actors; actor != rt_actors + RT_ACTORS; actor++) {
        if (actor->kind != RT_NONE) {
            actor->x = (uint8_t)(actor->x - dx);
            actor->y = (uint8_t)(actor->y - dy);
        }
    }
    rt_view_scroll(dx, dy);
}

void rt_follow_update(void) {
    rt_actor_t *player = rt_player();
    uint8_t right = (uint8_t)(160 - rt_follow.margin_x);
    uint8_t left = (uint8_t)(8 + rt_follow.margin_x);
    uint8_t bottom = (uint8_t)(152 - rt_follow.margin_y);
    uint8_t top = (uint8_t)(16 + rt_follow.margin_y);
    uint8_t by;
    int8_t dx = 0;
    int8_t dy = 0;
    if (!player) {
        return;
    }
    if (player->x > right && moved_x < rt_follow.range_x) {
        by = (uint8_t)(player->x - right);
        if (by > (uint8_t)(rt_follow.range_x - moved_x)) {
            by = (uint8_t)(rt_follow.range_x - moved_x);
        }
        moved_x = (uint8_t)(moved_x + by);
        dx = (int8_t)by;
    } else if (player->x < left && moved_x) {
        by = (uint8_t)(left - player->x);
        if (by > moved_x) {
            by = moved_x;
        }
        moved_x = (uint8_t)(moved_x - by);
        dx = (int8_t)(-(int8_t)by);
    }
    if (player->y > bottom && moved_y < rt_follow.range_y) {
        by = (uint8_t)(player->y - bottom);
        if (by > (uint8_t)(rt_follow.range_y - moved_y)) {
            by = (uint8_t)(rt_follow.range_y - moved_y);
        }
        moved_y = (uint8_t)(moved_y + by);
        dy = (int8_t)by;
    } else if (player->y < top && moved_y) {
        by = (uint8_t)(top - player->y);
        if (by > moved_y) {
            by = moved_y;
        }
        moved_y = (uint8_t)(moved_y - by);
        dy = (int8_t)(-(int8_t)by);
    }
    if (dx || dy) {
        shift(dx, dy);
    }
}
