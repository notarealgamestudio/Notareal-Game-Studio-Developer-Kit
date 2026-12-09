/* HOST STAND-IN for GBDK's <gb/cgb.h>. */
#ifndef HOST_CGB_H
#define HOST_CGB_H
#include <gb/gb.h>
typedef uint16_t palette_color_t;
#define RGB(r, g, b) ((uint16_t)((r) | ((g) << 5) | ((b) << 10)))
void set_bkg_palette(uint8_t first, uint8_t n, const palette_color_t *pal);
void set_sprite_palette(uint8_t first, uint8_t n, const palette_color_t *pal);
void cpu_fast(void);
void cpu_slow(void);
void set_sprite_palette_entry(uint8_t pal, uint8_t idx, palette_color_t c);
void set_bkg_palette_entry(uint8_t pal, uint8_t idx, palette_color_t c);
#endif
