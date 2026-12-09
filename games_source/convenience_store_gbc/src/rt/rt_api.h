/* Built with love and passion on retroable.dev */

#ifndef RT_API_H
#define RT_API_H
#include <stdint.h>

#include "rt/rt_version.h"

#define RT_ACTORS 16

#define RT_NONE 0
#define RT_PLAYER 1
#define RT_ENEMY 2
#define RT_SHOT 3
#define RT_PICKUP 4
#define RT_NPC 5
#define RT_KINDS 6

#define RT_RIGHT 0x01
#define RT_LEFT 0x02
#define RT_UP 0x04
#define RT_DOWN 0x08
#define RT_A 0x10
#define RT_B 0x20
#define RT_SELECT 0x40
#define RT_START 0x80

#define RT_GROUNDED 0x01

#define RT_EV_FIRE 0x01
#define RT_EV_KILL 0x02
#define RT_EV_HURT 0x04
#define RT_EV_DEAD 0x08
#define RT_EV_SPAWN 0x10
#define RT_EV_PICKUP 0x20
#define RT_EV_CHECKPOINT 0x40
#define RT_EV_TALK 0x80

typedef struct rt_actor {
    uint8_t kind;
    uint8_t x;
    uint8_t y;
    int8_t vx;
    int8_t vy;
    uint8_t hp;
    uint8_t timer;
    uint8_t tile;
    uint8_t flags;
    uint8_t phase;
} rt_actor_t;

extern rt_actor_t rt_actors[RT_ACTORS];
extern uint8_t rt_events;
extern uint8_t rt_picked;
extern uint8_t rt_view_x;
extern uint8_t rt_view_y;

void rt_input_set(uint8_t keys);
uint8_t rt_down(uint8_t buttons);
uint8_t rt_pressed(uint8_t buttons);
uint8_t rt_frame(void);
uint8_t rt_random(void);

rt_actor_t *rt_spawn_actor(uint8_t kind, uint8_t x, uint8_t y, uint8_t tile);
void rt_kill(rt_actor_t *actor);
rt_actor_t *rt_player(void);
uint8_t rt_count(uint8_t kind);
rt_actor_t *rt_next(uint8_t kind, rt_actor_t *from);
void rt_view_scroll(int8_t dx, int8_t dy);

void rt_damage_player(uint8_t amount);
uint8_t rt_health(void);
void rt_add_kill(void);

void rt_note(uint8_t value);
#endif
