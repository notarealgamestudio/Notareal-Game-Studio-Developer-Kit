/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

uint8_t rt_score;
uint8_t rt_lives;
uint8_t rt_timer;

static uint8_t paused;
static uint8_t cue;
static uint8_t armed;
static uint8_t hurt;

void rt_rules_reset(void) {
    rt_score = 0;
    rt_lives = rt_lives_cfg.start;
    rt_timer = rt_timer_cfg.seconds;
    paused = 0;
    cue = 0;
    armed = 0;
    hurt = 0;
}

void rt_score_add(uint8_t amount) {
    uint8_t room;
    if (!amount) {
        return;
    }
    room = (uint8_t)(255 - rt_score);
    rt_score = amount > room ? 255 : (uint8_t)(rt_score + amount);
    if (rt_cue_cfg.on_score) {
        cue = 1;
    }
}

uint8_t rt_paused(void) {
    return paused;
}

void rt_rules_begin(void) {
    if (!armed) {
        armed = 1;
        return;
    }
    if (rt_pause_cfg.enabled && rt_pressed(rt_bindings.pause)) {
        paused = paused ? 0 : 1;
        cue = 1;
    }
    if (paused || !rt_timer_cfg.seconds || !rt_timer) {
        return;
    }
    if ((rt_frame() % 60) == 0) {
        rt_timer--;
    }
}

uint8_t rt_cue_take(void) {
    uint8_t had = cue;
    cue = 0;
    return had;
}

void rt_hazard_update(void) {
    rt_actor_t *player = rt_player();
    rt_actor_t *enemy;
    if (!player || paused) {
        return;
    }
    if (rt_hazard_cfg.mode == 0) {
        if (player->y > rt_hazard_cfg.pit_y) {
            rt_events |= RT_EV_HURT;
        }
        return;
    }
    for (enemy = rt_actors; enemy != rt_actors + RT_ACTORS; enemy++) {
        if (enemy->kind == RT_ENEMY && rt_near(player, enemy, 8)) {
            if (!hurt) {
                hurt = 1;
                rt_events |= RT_EV_HURT;
                if (rt_lives) {
                    rt_lives--;
                }
            }
            return;
        }
    }
    hurt = 0;
}

uint8_t rt_goal_reached(void) {
    rt_actor_t *player = rt_player();
    if (!player || paused) {
        return 0;
    }
    return player->x >= rt_goal_cfg.x;
}
