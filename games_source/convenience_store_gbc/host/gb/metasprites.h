/* HOST STAND-IN for GBDK's <gb/metasprites.h> */
#ifndef HOST_METASPRITES_H
#define HOST_METASPRITES_H
#include <gb/gb.h>
typedef struct metasprite_t {
    int8_t dy, dx;
    uint8_t dtile, props;
} metasprite_t;
#define metasprite_end -128
#define METASPR_ITEM(dy, dx, dt, a) {(dy), (dx), (dt), (a)}
#define METASPR_TERM {metasprite_end, 0, 0, 0}
uint8_t move_metasprite_ex(const metasprite_t *ms, uint8_t base_tile, uint8_t base_prop, uint8_t base_sprite, uint8_t x, uint8_t y);
#endif
