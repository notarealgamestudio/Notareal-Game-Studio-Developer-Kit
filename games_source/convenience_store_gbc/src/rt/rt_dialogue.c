/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <stdint.h>

#include "rt/rt.h"

#define BOX_ROWS 4
#define BOX_COLS 20

static uint8_t loaded;
static uint8_t open;
static uint8_t page;
static uint8_t last;
static uint8_t wait;

uint8_t rt_dialogue_open(void) {
    return open;
}

static void clear(void) {
    uint8_t row[BOX_COLS];
    uint8_t i;
    for (i = 0; i < BOX_COLS; i++) {
        row[i] = rt_dialogue_cfg.font_tile;
    }
    for (i = 0; i < BOX_ROWS; i++) {
        set_win_tiles(0, i, BOX_COLS, 1, row);
    }
}

static void show(void) {
    const char *text = rt_pages[page];
    uint8_t line = 0;
    clear();
    while (*text && line < 3) {
        rt_text_window(1, line, text, rt_dialogue_cfg.font_tile);
        while (*text && *text != '\n') {
            text++;
        }
        if (*text == '\n') {
            text++;
        }
        line++;
    }
    if (page < last) {
        rt_text_window(18, 3, "-", rt_dialogue_cfg.font_tile);
    }
    wait = rt_dialogue_cfg.wait;
}

void rt_dialogue_reset(void) {
    open = 0;
    wait = 0;
    loaded = 0;
    HIDE_WIN;
}

uint8_t rt_dialogue_start(uint8_t index) {
    if (index >= rt_dialogue_count || rt_dialogues[index].count == 0) {
        return 0;
    }
    if (!loaded) {
        rt_text_load(rt_dialogue_cfg.font_tile);
        loaded = 1;
    }
    page = rt_dialogues[index].first;
    last = (uint8_t)(page + rt_dialogues[index].count - 1);
    open = 1;
    show();
    move_win(7, (uint8_t)(rt_dialogue_cfg.row << 3));
    SHOW_WIN;
    rt_events |= RT_EV_TALK;
    return 1;
}

uint8_t rt_dialogue_update(void) {
    if (!open) {
        if (wait) {
            wait--;
        }
        return 0;
    }
    if (wait) {
        wait--;
        return 1;
    }
    if (rt_pressed(rt_bindings.fire)) {
        if (page < last) {
            page++;
            show();
        } else {
            open = 0;
            wait = rt_dialogue_cfg.wait;
            HIDE_WIN;
        }
    }
    return open;
}

uint8_t rt_dialogue_talk(void) {
    rt_actor_t *other;
    rt_actor_t *player = rt_player();
    uint8_t reach = rt_dialogue_cfg.reach;
    uint8_t width = (uint8_t)(reach * 2 - 1);
    uint8_t px;
    uint8_t py;
    if (open || wait || !player || !rt_pressed(rt_bindings.fire)) {
        return 0;
    }
    px = (uint8_t)(player->x + reach - 1);
    py = (uint8_t)(player->y + reach - 1);
    for (other = rt_actors; other != rt_actors + RT_ACTORS; other++) {
        if (other->kind == RT_NPC && (uint8_t)(px - other->x) < width && (uint8_t)(py - other->y) < width) {
            return rt_dialogue_start(other->hp);
        }
    }
    return 0;
}
