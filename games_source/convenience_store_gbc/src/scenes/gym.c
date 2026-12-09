/* Built with love and passion on retroable.dev */
#pragma bank 255

#include <gb/gb.h>
#include <stdint.h>

#include "art.h"
#include "probe.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/player.h"
#include "shared/sound.h"
#include "lw/gen_music.h"
#include "shared/style.h"

static const uint8_t gym_bits[54] = {
    0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0x80, 0x3C, 0x10, 0x80, 0x00, 0x10,
    0x8C, 0x03, 0x10, 0x8C, 0x03, 0x10, 0x80, 0x00, 0x10, 0x80, 0x00, 0x10, 0x80, 0x00, 0x10, 0x80, 0x00, 0x10,
    0x80, 0x00, 0x10, 0xFF, 0x9F, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xF0,
};

static uint8_t frame;
static uint8_t pose;
static rt_actor_t *ray;

static void report(void) {
    forge_tick++;
    forge_px = player_x;
    forge_py = player_y;
    forge_health = 3;
    forge_enemies = rt_count(RT_ENEMY);
    forge_shots = 0;
    forge_kills = rt_stats.kills;
    forge_objective = life.fitness;
}

static void draw_panel(void) {
    style_bar(8, 16, life.fitness);
    style_number(8, 17, life.lifts, 3);
}

static void work_out(uint8_t cost, uint8_t gain) {
    if (life.energy < cost) {
        life_msg("TIRED");
        return;
    }
    life.energy -= cost;
    life.fitness = life.fitness + gain > LIFE_MAX ? LIFE_MAX : life.fitness + gain;
    if (life.lifts < 255) {
        life.lifts++;
    }
    pose = 30;
    life_msg(gain > 1 ? "LIFT 2" : "JOG 1");
    sound_chime();
    draw_panel();
}

static void draw_all(void) {
    uint8_t slot;
    slot = style_fig(0, player_x, player_y, pose ? FIG_LIFT : (player_step & 8) ? FIG_WALK : FIG_AUSTIN, 0, 1);
    slot = style_fig(slot, ray->x, ray->y, FIG_RAY, 0, 1);
    style_hide(slot);
}

void gym_enter(void) BANKED {
    sound_song(SONG_GYM);
    life_init();
    rt_scene_enter();
    style_screen(gym_map, gym_attr, gym_bg_pal, spr_pal);
    player_grid(gym_bits);
    player_place(CELL_X(9), CELL_Y(11));
    ray = rt_spawn_actor(RT_NPC, CELL_X(12), CELL_Y(5), FIG_RAY);
    frame = 0;
    pose = 0;
    life_talking = 0;
    life_msg("GYM");
    life_hud();
    draw_panel();
    draw_all();
    report();
}

uint8_t gym_frame(uint8_t keys, uint8_t prev) BANKED {
    (void)prev;
    rt_frame_begin(keys);
    if (pose) {
        pose--;
    }
    if (!life_talk_update()) {
        if (!pose) {
            player_update();
        }
        if (rt_pressed(RT_A)) {
            if (rt_near(rt_player(), ray, 16)) {
                life_talk(2);
            } else if (player_near(4, 6) || player_near(5, 6) || player_near(4, 7) || player_near(5, 7)) {
                work_out(2, 2);
            } else if (player_near(14, 6) || player_near(15, 6) || player_near(14, 7) || player_near(15, 7)) {
                work_out(1, 1);
            }
        }
        if (rt_pressed(RT_B) || player_y >= CELL_Y(13)) {
            life.town_x = CELL_X(16);
            life.town_y = CELL_Y(10);
            return SECTION_TOWN;
        }
    }
    if (rt_pressed(RT_A)) {
        sound_effect();
    }
    life_tick(frame);
    sound_music(frame);
    frame++;
    rt_frame_end();
    draw_all();
    report();
    return SECTION_GYM;
}
