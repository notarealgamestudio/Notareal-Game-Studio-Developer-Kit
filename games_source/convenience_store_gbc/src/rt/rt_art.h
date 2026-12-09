/* Built with love and passion on retroable.dev */

#ifndef RT_ART_H
#define RT_ART_H
#include <gb/metasprites.h>
#include <stdint.h>

#include "rt/rt_api.h"

#define RT_ART_DX 4
#define RT_ART_DY 7

typedef struct {
    const metasprite_t *const *frames;
    uint8_t count;
    uint8_t base;
    uint8_t up;
    uint8_t cols;
    uint8_t bands;
    uint8_t sprites;
    int8_t hit_x, hit_y;
    uint8_t hit_w, hit_h;
} rt_art_t;

#define RT_ART_STEP 8

extern const rt_art_t rt_art[RT_KINDS];
void rt_art_load(void);

#ifdef RT_ART_LEVEL
typedef struct {
    uint8_t cells;
    uint8_t wall[4], wall_attr[4];
    uint8_t floor[4], floor_attr[4];
    uint8_t checkpoint[4], checkpoint_attr[4];
    uint8_t has_floor, has_checkpoint;
} rt_art_level_t;
extern const rt_art_level_t rt_art_level;
void rt_art_level_load(void);
#endif

#ifdef RT_ART_SCREENS
#define RT_SCREEN_TITLE 1
#define RT_SCREEN_STORY 2
#define RT_SCREEN_VICTORY 3
#define RT_SCREEN_GAME_OVER 4
uint8_t rt_art_screen(uint8_t which);
#endif
#endif
