/* Built with love and passion on retroable.dev */

#ifndef SHARED_STYLE_H
#define SHARED_STYLE_H
#include <gb/cgb.h>
#include <stdint.h>
void style_boot(void);
void style_paint(void);
void style_fill(uint8_t tile);
void style_screen(const uint8_t *map, const uint8_t *attr, const palette_color_t *bg, const palette_color_t *spr);
void style_win_row(uint8_t y, uint8_t tile);
uint8_t style_fig(uint8_t slot, uint8_t x, uint8_t y, uint8_t tile, uint8_t top, uint8_t bottom);
uint8_t style_icon(uint8_t slot, uint8_t x, uint8_t y, uint8_t tile, uint8_t pal);
void style_hide(uint8_t slot);
void style_text(uint8_t x, uint8_t y, const char *text, uint8_t width);
void style_number(uint8_t x, uint8_t y, uint16_t value, uint8_t digits);
void style_bar(uint8_t x, uint8_t y, uint8_t value);
void style_anim(uint8_t first, uint8_t count, const uint8_t *data);
void style_pals(uint8_t bg_first, uint8_t bg_count, const palette_color_t *bg, uint8_t spr_first,
                const palette_color_t *spr);
#endif
