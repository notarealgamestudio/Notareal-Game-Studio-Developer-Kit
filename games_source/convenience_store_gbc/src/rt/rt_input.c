/* Built with love and passion on retroable.dev */

#include <stdint.h>

#include "rt/rt.h"

static uint8_t now;
static uint8_t before;

void rt_input_set(uint8_t keys) {
    before = now;
    now = keys;
}

uint8_t rt_down(uint8_t buttons) {
    return now & buttons;
}

uint8_t rt_pressed(uint8_t buttons) {
    return now & (uint8_t)~before & buttons;
}
