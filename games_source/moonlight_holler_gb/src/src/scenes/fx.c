#pragma bank 255
/* Weather and night life drawn with spare sprites: rain streaks, snowflakes, summer fireflies. */
#include <gb/gb.h>
#include <stdint.h>

#include "art.h"
#include "game.h"
#include "rt/rt.h"

#define FX_FIRST 34
#define FX_N 6
static uint8_t fx_x[FX_N], fx_y[FX_N], last_mode = 255;

void fx_sprites(void) BANKED {
    uint8_t i, mode = 0;
    OAM_item_t *o;
    if (area == AREA_FARM || area == AREA_LAKE || area == AREA_VILLAGE) {
        if (rain) {
            mode = weather == WX_SNOW ? 2 : 1;
        } else if (weather == WX_SNOW) {
            mode = 2;
        } else if (night && cal_season() == 1) {
            mode = 3;
        }
    }
    if (mode != last_mode) {
        last_mode = mode;
        for (i = 0; i < FX_N; i++) {
            fx_x[i] = (uint8_t)(12 + rt_random() % 140);
            fx_y[i] = (uint8_t)(rt_random() % 110);
            shadow_OAM[FX_FIRST + i].y = 0;
        }
    }
    if (!mode) {
        return;
    }
    for (i = 0; i < FX_N; i++) {
        o = &shadow_OAM[FX_FIRST + i];
        switch (mode) {
        case 1:
            fx_y[i] = (uint8_t)(fx_y[i] + 5);
            fx_x[i] = (uint8_t)(fx_x[i] - 1);
            if (fx_y[i] > 112) {
                fx_y[i] = 0;
                fx_x[i] = (uint8_t)(12 + rt_random() % 150);
            }
            o->tile = SP_RAIN;
            o->prop = 4;
            break;
        case 2:
            if (frame & 1) {
                fx_y[i]++;
            }
            if (((frame >> 4) + i) & 1) {
                fx_x[i]++;
            } else {
                fx_x[i]--;
            }
            if (fx_y[i] > 112) {
                fx_y[i] = 0;
                fx_x[i] = (uint8_t)(12 + rt_random() % 150);
            }
            o->tile = SP_FLAKE;
            o->prop = 4;
            break;
        default:
            if (!(frame & 7)) {
                fx_x[i] = (uint8_t)(fx_x[i] + (int8_t)(rt_random() % 3) - 1);
                fx_y[i] = (uint8_t)(fx_y[i] + (int8_t)(rt_random() % 3) - 1);
                if (fx_y[i] > 112) fx_y[i] = 100;
            }
            o->tile = SP_FIREFLY;
            o->prop = 3;
            break;
        }
        o->x = fx_x[i];
        o->y = (uint8_t)(mode == 3 && (((frame >> 4) + i) % 3 == 0) ? 0 : fx_y[i] + 16);
    }
}
