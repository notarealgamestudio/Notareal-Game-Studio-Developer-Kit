/* Built with love and passion on retroable.dev */

#ifndef RT_H
#define RT_H
#include "rt/rt_api.h"

typedef struct {
    uint8_t min_x, max_x, min_y, max_y, speed;
} rt_shmup_t;

typedef struct {
    uint8_t min_x, max_x, min_y, max_y, speed;
} rt_topdown_t;

typedef struct {
    uint8_t min_x, max_x, floor_y, speed, gravity_q4, jump_q4;
    uint8_t jump, button, frames, rise, top_y, fall, air, hold, duck;
} rt_platformer_t;

typedef struct {
    uint8_t tile, speed, cooldown, max_live, offset_x, offset_y, dir, aim;
} rt_projectile_t;

typedef struct {
    uint8_t tile, every, per_wave, max_alive, start_x, path, speed_q4, waves;
} rt_spawn_t;

typedef struct {
    uint8_t size;
} rt_collide_t;

typedef struct {
    uint8_t invuln, touch_damage, lethal;
} rt_health_t;

typedef struct {
    uint8_t speed_x_q4, speed_y_q4;
} rt_camera_t;

typedef struct {
    uint8_t edge, paint, tile, pickup_tile, enemy_tile, npc_tile;
} rt_level_cfg_t;

typedef struct {
    uint8_t size;
} rt_pickup_cfg_t;

typedef struct {
    uint8_t size;
} rt_checkpoint_cfg_t;

typedef struct {
    uint8_t slots, max_count;
} rt_inventory_cfg_t;

typedef struct {
    uint8_t row, font_tile, wait, reach;
} rt_dialogue_cfg_t;

typedef struct {
    uint8_t margin_x, margin_y, range_x, range_y;
} rt_follow_t;

typedef struct {
    uint8_t section, cols, rows, stride;
    const uint8_t *bits;
} rt_level_t;

#define RT_OBJ_PICKUP 1
#define RT_OBJ_CHECKPOINT 2
#define RT_OBJ_ENEMY 3
#define RT_OBJ_NPC 4
typedef struct {
    uint8_t section, kind, x, y, value, item;
} rt_object_t;

typedef struct {
    uint8_t first, count;
} rt_dialogue_t;

extern const rt_shmup_t rt_shmup;
extern const rt_topdown_t rt_topdown;
extern const rt_platformer_t rt_platformer;
extern const rt_projectile_t rt_projectile;
extern const rt_spawn_t rt_spawn;
extern const rt_collide_t rt_collide;
extern const rt_health_t rt_health_cfg;
extern const rt_camera_t rt_camera;
extern const rt_level_cfg_t rt_level_cfg;
extern const rt_pickup_cfg_t rt_pickup_cfg;
extern const rt_checkpoint_cfg_t rt_checkpoint_cfg;
extern const rt_inventory_cfg_t rt_inventory_cfg;
extern const rt_dialogue_cfg_t rt_dialogue_cfg;
extern const rt_follow_t rt_follow;

extern const rt_level_t rt_levels[];
extern const uint8_t rt_level_count;
extern const rt_object_t rt_objects[];
extern const uint8_t rt_object_count;
extern const char *const rt_pages[];
extern const rt_dialogue_t rt_dialogues[];
extern const uint8_t rt_dialogue_count;

typedef void (*rt_hook_t)(void);
typedef void (*rt_actor_hook_t)(rt_actor_t *actor);
extern const rt_hook_t rt_enter_hooks[];
extern const uint8_t rt_enter_hook_count;
extern const rt_hook_t rt_frame_hooks[];
extern const uint8_t rt_frame_hook_count;
extern const rt_actor_hook_t rt_enemy_hooks[];
extern const uint8_t rt_enemy_hook_count;
extern const rt_actor_hook_t rt_player_hooks[];
extern const uint8_t rt_player_hook_count;

typedef struct {
    uint8_t shots, kills, hits, spawned, on_screen, live_shots;
} rt_stats_t;
extern rt_stats_t rt_stats;

extern volatile uint8_t rt_lines_peak;
extern volatile uint8_t rt_overruns;
extern volatile uint8_t rt_noted;

void rt_scene_enter(void);
void rt_frame_begin(uint8_t keys);
void rt_frame_end(void);

void rt_actor_reset(void);
void rt_actor_draw(void);

void rt_move_shmup(rt_actor_t *actor);
void rt_move_topdown(rt_actor_t *actor, uint8_t (*solid)(uint8_t x, uint8_t y));
void rt_move_platformer(rt_actor_t *actor);
void rt_move_platformer_on(rt_actor_t *actor, uint8_t (*solid)(uint8_t x, uint8_t y));

void rt_projectile_reset(void);
void rt_projectile_update(rt_actor_t *from);
void rt_spawn_reset(void);
void rt_spawn_update(void);
void rt_enemy_update(void);
void rt_collide_update(void);
void rt_health_reset(uint8_t start);
void rt_health_update(void);
void rt_camera_reset(void);
void rt_camera_update(void);

void rt_level_use(uint8_t section);
uint8_t rt_level_section(void);
const rt_level_t *rt_level(void);
uint8_t rt_cell_solid(uint8_t col, uint8_t row);
uint8_t rt_solid(uint8_t x, uint8_t y);

extern uint8_t rt_pickups;
void rt_pickup_reset(void);
void rt_pickup_update(void);

extern uint8_t rt_checkpoint_id;
extern uint8_t rt_checkpoint_section;
extern uint8_t rt_checkpoint_x;
extern uint8_t rt_checkpoint_y;
void rt_checkpoint_reset(void);
void rt_checkpoint_update(void);
void rt_respawn(void);

#define RT_ITEMS 8
extern uint8_t rt_items;
extern uint8_t rt_item_counts[RT_ITEMS];
void rt_inventory_reset(void);
void rt_inventory_update(void);
void rt_give(uint8_t item, uint8_t count);
uint8_t rt_take(uint8_t item, uint8_t count);
uint8_t rt_has(uint8_t item);

void rt_dialogue_reset(void);
uint8_t rt_dialogue_start(uint8_t index);
uint8_t rt_dialogue_talk(void);
uint8_t rt_dialogue_update(void);
uint8_t rt_dialogue_open(void);

void rt_follow_reset(void);
void rt_follow_update(void);

#define RT_UPLOADS 4
#define RT_UPLOAD_TILES 8
uint8_t rt_upload_sprite(uint8_t first, uint8_t count, const uint8_t *data);

extern const uint8_t rt_digit_tiles[160];
void rt_text_number(uint8_t x, uint8_t y, uint8_t value, uint8_t zero_tile);
#define RT_FONT_TILES 66
extern const uint8_t rt_font_tiles[RT_FONT_TILES * 16];
uint8_t rt_glyph(char letter);
void rt_text_load(uint8_t first);
uint8_t rt_text_string(uint8_t x, uint8_t y, const char *text, uint8_t first);
uint8_t rt_text_window(uint8_t x, uint8_t y, const char *text, uint8_t first);

typedef struct rt_bindings {
    uint8_t left, right, up, down, jump, fire, pause;
} rt_bindings_t;
extern const rt_bindings_t rt_bindings;

typedef struct {
    uint8_t per;
} rt_score_cfg_t;
typedef struct {
    uint8_t start;
} rt_lives_cfg_t;
typedef struct {
    uint8_t seconds;
} rt_timer_cfg_t;
typedef struct {
    uint8_t enabled;
} rt_pause_cfg_t;
typedef struct {
    uint8_t x;
} rt_goal_cfg_t;
typedef struct {
    uint8_t mode;
    uint8_t pit_y;
} rt_hazard_cfg_t;
typedef struct {
    uint8_t on_score;
} rt_cue_cfg_t;
extern const rt_score_cfg_t rt_score_cfg;
extern const rt_lives_cfg_t rt_lives_cfg;
extern const rt_timer_cfg_t rt_timer_cfg;
extern const rt_pause_cfg_t rt_pause_cfg;
extern const rt_goal_cfg_t rt_goal_cfg;
extern const rt_hazard_cfg_t rt_hazard_cfg;
extern const rt_cue_cfg_t rt_cue_cfg;
extern uint8_t rt_score;
extern uint8_t rt_lives;
extern uint8_t rt_timer;
void rt_rules_reset(void);
void rt_rules_begin(void);
uint8_t rt_paused(void);
void rt_score_add(uint8_t amount);
uint8_t rt_cue_take(void);
void rt_hazard_update(void);
uint8_t rt_goal_reached(void);

uint8_t rt_near(const rt_actor_t *a, const rt_actor_t *b, uint8_t size);

typedef struct {
    uint8_t speed;
} rt_patrol_t;
typedef struct {
    uint8_t points;
} rt_stomp_t;
typedef struct {
    uint8_t value;
} rt_coin_t;
typedef struct {
    uint8_t points;
} rt_bump_t;
typedef struct {
    uint8_t speed;
    uint8_t wrap;
} rt_scroll_t;
typedef struct {
    uint8_t every;
    uint8_t max;
} rt_pace_t;
typedef struct {
    uint8_t x;
    uint8_t y;
} rt_door_t;
typedef struct {
    uint8_t speed;
} rt_wander_t;
typedef struct {
    uint8_t extra;
} rt_spread_t;
extern const rt_patrol_t rt_patrol;
extern const rt_stomp_t rt_stomp;
extern const rt_coin_t rt_coin;
extern const rt_bump_t rt_bump;
extern const rt_scroll_t rt_scroll;
extern const rt_pace_t rt_pace;
extern const rt_door_t rt_door;
extern const rt_wander_t rt_wander;
extern const rt_spread_t rt_spread;
void rt_patrol_update(void);
void rt_stomp_update(void);
void rt_coin_update(void);
void rt_bump_update(void);
void rt_scroll_update(void);
uint8_t rt_pace_extra(void);
void rt_door_update(void);
void rt_wander_update(void);
void rt_spread_update(rt_actor_t *from);

typedef struct {
    uint8_t drop_every;
    uint8_t drop_step;
    uint8_t soft_drop;
} rt_well_drop_t;
typedef struct {
    uint8_t min_x;
    uint8_t max_x;
} rt_well_slide_t;
typedef struct {
    uint8_t enabled;
} rt_well_rotate_t;
typedef struct {
    uint8_t delay;
} rt_well_lock_t;
typedef struct {
    uint8_t enabled;
} rt_well_clear_t;
typedef struct {
    uint8_t preview;
} rt_well_next_t;
typedef struct {
    uint8_t spawn_y;
} rt_well_spawn_t;
typedef struct {
    uint8_t speed;
} rt_path_creep_t;
typedef struct {
    uint8_t start;
    uint8_t y;
} rt_path_spawn_t;
typedef struct {
    uint8_t count;
} rt_path_wave_t;
typedef struct {
    uint8_t speed;
} rt_path_cursor_t;
typedef struct {
    uint8_t gap;
} rt_path_gap_t;
typedef struct {
    uint8_t enabled;
} rt_path_tower_t;
typedef struct {
    uint8_t points;
} rt_path_score_t;
extern const rt_well_drop_t rt_well_drop;
extern const rt_well_slide_t rt_well_slide;
extern const rt_well_rotate_t rt_well_rotate;
extern const rt_well_lock_t rt_well_lock;
extern const rt_well_clear_t rt_well_clear;
extern const rt_well_next_t rt_well_next;
extern const rt_well_spawn_t rt_well_spawn;
extern const rt_path_creep_t rt_path_creep;
extern const rt_path_spawn_t rt_path_spawn;
extern const rt_path_wave_t rt_path_wave;
extern const rt_path_cursor_t rt_path_cursor;
extern const rt_path_gap_t rt_path_gap;
extern const rt_path_tower_t rt_path_tower;
extern const rt_path_score_t rt_path_score;

#include "rt/rt_promoted.h"
#endif
