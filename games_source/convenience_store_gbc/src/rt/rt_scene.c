/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "rt/rt.h"

void rt_input_set(uint8_t keys);

volatile uint8_t rt_lines_peak;
volatile uint8_t rt_overruns;
volatile uint8_t rt_noted;
uint8_t rt_events;
uint8_t rt_picked;
uint8_t rt_view_x;
uint8_t rt_view_y;
rt_stats_t rt_stats;

#define SETTLE_FRAMES 3
#define FIRST_LINE 144
#define FRAME_LINES 154

static uint8_t frames;
static uint8_t settle;
static uint16_t last_vbl;
static uint8_t seed = 0x5A;

typedef struct {
    uint8_t first, count;
    const uint8_t *data;
} upload_t;

static upload_t uploads[RT_UPLOADS];
static uint8_t queued;

void rt_scene_enter(void) {
    uint8_t i;
    rt_actor_reset();
    memset(&rt_stats, 0, sizeof(rt_stats));
    rt_events = 0;
    rt_picked = 0;
    rt_view_x = 0;
    rt_view_y = 0;
    move_bkg(0, 0);
    frames = 0;
    queued = 0;
    settle = SETTLE_FRAMES;
    last_vbl = sys_time;
    for (i = 0; i < rt_enter_hook_count; i++) {
        rt_enter_hooks[i]();
    }
}

static void flush_uploads(void) {
    uint8_t budget = RT_UPLOAD_TILES;
    uint8_t i = 0;
    while (i < queued && budget) {
        upload_t *next = &uploads[i];
        uint8_t n = next->count < budget ? next->count : budget;
        set_sprite_data(next->first, n, next->data);
        budget -= n;
        next->first += n;
        next->count -= n;
        next->data += (uint16_t)n * 16;
        if (next->count == 0) {
            i++;
        }
    }
    if (i) {
        memmove(uploads, &uploads[i], (queued - i) * sizeof(upload_t));
        queued -= i;
    }
}

uint8_t rt_upload_sprite(uint8_t first, uint8_t count, const uint8_t *data) {
    if (queued >= RT_UPLOADS || count == 0) {
        return 0;
    }
    uploads[queued].first = first;
    uploads[queued].count = count;
    uploads[queued].data = data;
    queued++;
    return 1;
}

void rt_frame_begin(uint8_t keys) {
    uint16_t now = sys_time;
    if (settle) {
        settle--;
    } else if ((uint16_t)(now - last_vbl) > 1 && rt_overruns < 255) {
        rt_overruns++;
    }
    last_vbl = now;
    rt_input_set(keys);
    rt_events = 0;
    rt_picked = 0;
    flush_uploads();
}

void rt_frame_end(void) {
    uint8_t i;
    uint8_t line;
    uint8_t used;
    for (i = 0; i < rt_frame_hook_count; i++) {
        rt_frame_hooks[i]();
    }
    rt_actor_draw();
    line = LY_REG;
    used = line >= FIRST_LINE ? (uint8_t)(line - FIRST_LINE) : (uint8_t)(line + (FRAME_LINES - FIRST_LINE));
    if (!settle && used > rt_lines_peak) {
        rt_lines_peak = used;
    }
    frames++;
}

void rt_view_scroll(int8_t dx, int8_t dy) {
    if (dx || dy) {
        rt_view_x = (uint8_t)(rt_view_x + dx);
        rt_view_y = (uint8_t)(rt_view_y + dy);
        scroll_bkg(dx, dy);
    }
}

uint8_t rt_frame(void) {
    return frames;
}

uint8_t rt_random(void) {
    seed ^= (uint8_t)(seed << 3);
    seed ^= (uint8_t)(seed >> 5);
    seed ^= (uint8_t)(seed << 4);
    return seed;
}

void rt_note(uint8_t value) {
    rt_noted = value;
}
