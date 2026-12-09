/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <stdint.h>

#include "rt/rt.h"

#if defined(__has_include)
#if __has_include("gen/art.h")
#include "gen/art.h"
#endif
#endif

static const uint8_t wall[16] = {
    0xFF, 0xFF, 0x81, 0xFF, 0xBD, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xBD, 0xC3, 0x81, 0xFF, 0xFF, 0xFF,
};

static const rt_level_t *level;
static uint8_t section_now;
static uint8_t cols;
static uint8_t rows;
static const uint8_t *bits;
static uint8_t row_at[32];
static const uint8_t mask[8] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};

const rt_level_t *rt_level(void) {
    return level;
}

uint8_t rt_level_section(void) {
    return section_now;
}

uint8_t rt_cell_solid(uint8_t col, uint8_t row) {
    if (!level) {
        return 0;
    }
    if (col >= cols || row >= rows) {
        return rt_level_cfg.edge;
    }
    return (uint8_t)(bits[(uint8_t)(row_at[row] + (col >> 3))] & mask[col & 7]);
}

#pragma save
#pragma opt_code_speed
uint8_t rt_solid(uint8_t x, uint8_t y) {
    uint8_t col;
    uint8_t row;
    if (!level) {
        return 0;
    }
    col = (uint8_t)((uint8_t)(x - 8 + rt_view_x) >> 3);
    row = (uint8_t)((uint8_t)(y - 16 + rt_view_y) >> 3);
    if (col >= cols || row >= rows) {
        return rt_level_cfg.edge;
    }
    return (uint8_t)(bits[(uint8_t)(row_at[row] + (col >> 3))] & mask[col & 7]);
}
#pragma restore

#ifdef RT_ART_LEVEL
static void put(uint8_t col, uint8_t row, const uint8_t *tiles, const uint8_t *attrs) {
    uint8_t quarter = 0;
    if (rt_art_level.cells == 2) {
        quarter = (uint8_t)(((row & 1) << 1) | (col & 1));
    }
#ifdef RT_ART_CGB
    VBK_REG = 1;
    set_bkg_tile_xy(col, row, attrs[quarter]);
    VBK_REG = 0;
#else
    (void)attrs;
#endif
    set_bkg_tile_xy(col, row, tiles[quarter]);
}

static void paint(void) {
    uint8_t row;
    uint8_t col;
    uint8_t i;
    (void)wall;
    for (row = 0; row < level->rows; row++) {
        for (col = 0; col < level->cols; col++) {
            if (rt_cell_solid(col, row)) {
                put(col, row, rt_art_level.wall, rt_art_level.wall_attr);
            } else if (rt_art_level.has_floor) {
                put(col, row, rt_art_level.floor, rt_art_level.floor_attr);
            }
        }
    }
    if (!rt_art_level.has_checkpoint) {
        return;
    }
    for (i = 0; i < rt_object_count; i++) {
        if (rt_objects[i].section == section_now && rt_objects[i].kind == RT_OBJ_CHECKPOINT) {
            put(rt_objects[i].x, rt_objects[i].y, rt_art_level.checkpoint, rt_art_level.checkpoint_attr);
        }
    }
}
#else
static void paint(void) {
    uint8_t row;
    uint8_t col;
    set_bkg_data(rt_level_cfg.tile, 1, wall);
    for (row = 0; row < level->rows; row++) {
        for (col = 0; col < level->cols; col++) {
            if (rt_cell_solid(col, row)) {
                set_bkg_tile_xy(col, row, rt_level_cfg.tile);
            }
        }
    }
}
#endif

static void place(const rt_object_t *object) {
    rt_actor_t *actor;
    uint8_t x = (uint8_t)((uint8_t)(object->x << 3) + 8 - rt_view_x);
    uint8_t y = (uint8_t)((uint8_t)(object->y << 3) + 16 - rt_view_y);
    if (object->kind == RT_OBJ_PICKUP) {
        actor = rt_spawn_actor(RT_PICKUP, x, y, rt_level_cfg.pickup_tile);
    } else if (object->kind == RT_OBJ_ENEMY) {
        actor = rt_spawn_actor(RT_ENEMY, x, y, rt_level_cfg.enemy_tile);
    } else if (object->kind == RT_OBJ_NPC) {
        actor = rt_spawn_actor(RT_NPC, x, y, rt_level_cfg.npc_tile);
    } else {
        return;
    }
    if (actor) {
        actor->hp = object->value;
        actor->timer = object->item;
    }
}

void rt_level_use(uint8_t section) {
    uint8_t i;
    level = 0;
    section_now = section;
    for (i = 0; i < rt_level_count; i++) {
        if (rt_levels[i].section == section) {
            level = &rt_levels[i];
            break;
        }
    }
    if (level) {
        cols = level->cols;
        rows = level->rows;
        bits = level->bits;
        for (i = 0; i < rows; i++) {
            row_at[i] = (uint8_t)(i * level->stride);
        }
        if (rt_level_cfg.paint) {
            paint();
        }
    }
    for (i = 0; i < rt_object_count; i++) {
        if (rt_objects[i].section == section) {
            place(&rt_objects[i]);
        }
    }
}
