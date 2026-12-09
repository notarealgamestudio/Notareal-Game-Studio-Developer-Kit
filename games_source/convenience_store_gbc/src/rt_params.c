/* Built with love and passion on retroable.dev */

#include "rt/rt.h"

#if RT_VERSION_MAJOR != 1
#error "this game is built on runtime rt-1.2.0"
#endif

const rt_cue_cfg_t rt_cue_cfg = {.on_score = 1};
const rt_follow_t rt_follow = {.margin_x = 48, .margin_y = 40, .range_x = 96, .range_y = 112};
const rt_checkpoint_cfg_t rt_checkpoint_cfg = {.size = 8};
const rt_dialogue_cfg_t rt_dialogue_cfg = {.row = 14, .font_tile = 190, .wait = 6, .reach = 10};
const rt_door_t rt_door = {.x = 255, .y = 255};
const rt_patrol_t rt_patrol = {.speed = 1};
const rt_goal_cfg_t rt_goal_cfg = {.x = 248};
const rt_pause_cfg_t rt_pause_cfg = {.enabled = 1};
const rt_hazard_cfg_t rt_hazard_cfg = {.mode = 1, .pit_y = 200};
const rt_lives_cfg_t rt_lives_cfg = {.start = 3};
const rt_score_cfg_t rt_score_cfg = {.per = 1};
const rt_timer_cfg_t rt_timer_cfg = {.seconds = 0};
const rt_bindings_t rt_bindings = {.left = 2, .right = 1, .up = 4, .down = 8, .jump = 16, .fire = 16, .pause = 128};
const rt_level_cfg_t rt_level_cfg = {.edge = 0, .paint = 1, .tile = 200, .pickup_tile = 3, .enemy_tile = 2, .npc_tile = 1};
const rt_topdown_t rt_topdown = {.min_x = 16, .max_x = 152, .min_y = 24, .max_y = 136, .speed = 1};
const rt_wander_t rt_wander = {.speed = 0};
const rt_pickup_cfg_t rt_pickup_cfg = {.size = 8};

const rt_level_t rt_levels[] = {
    {0, 0, 0, 0, 0},
};
const uint8_t rt_level_count = 0;
const rt_object_t rt_objects[] = {
    {0, 0, 0, 0, 0, 0},
};
const uint8_t rt_object_count = 0;

const char *const rt_pages[] = {
    "",
};
const rt_dialogue_t rt_dialogues[] = {
    {0, 0},
};
const uint8_t rt_dialogue_count = 0;

const rt_hook_t rt_enter_hooks[] = {0};
const uint8_t rt_enter_hook_count = 0;
const rt_hook_t rt_frame_hooks[] = {0};
const uint8_t rt_frame_hook_count = 0;
const rt_actor_hook_t rt_enemy_hooks[] = {0};
const uint8_t rt_enemy_hook_count = 0;
const rt_actor_hook_t rt_player_hooks[] = {0};
const uint8_t rt_player_hook_count = 0;
