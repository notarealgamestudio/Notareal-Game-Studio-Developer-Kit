/* Bank-0 helpers: the only code that switches ROM banks to reach generated data. No #pragma bank here. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/gen_gfx.h"
#include "lw/gen_maps.h"
#include "lw/gen_splash.h"
#include "lw/gen_logo.h"
#include "lw/gen_canvas.h"
#include "lw/gen_abraxas.h"
#include "lw/gen_title.h"
#include "lw/lw.h"

BANKREF_EXTERN(gfx_city_a)
BANKREF_EXTERN(lw_maps)
BANKREF_EXTERN(splash_tiles)

uint8_t map_w, map_h, map_id, map_doors;
uint16_t map_first_door;
lw_door_t door_hit;
uint8_t meta_tiles[META_COUNT * 4];
uint8_t meta_attrs[META_COUNT * 4];
uint8_t meta_flags[META_COUNT];
static const uint8_t *map_cells;
uint8_t splash_blank_tile, splash_blank_attr;

void far_copy(uint8_t bank, const void *src, void *dst, uint16_t n) NONBANKED {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(bank);
    memcpy(dst, src, n);
    SWITCH_ROM(save);
}

void far_map_use(uint8_t map) NONBANKED {
    uint8_t save = CURRENT_BANK;
    uint8_t i;
    const lw_mapinfo_t *m;
    SWITCH_ROM(BANK(lw_maps));
    m = &lw_maps[map];
    map_id = map;
    map_cells = m->cells;
    map_w = m->w;
    map_h = m->h;
    map_doors = m->door_count;
    map_first_door = m->first_door;
    (void)i;
    SWITCH_ROM(save);
}

/* the door at (mx, my) on the current map, copied into door_hit; returns 1 if there is one.
 * Doors are read straight from ROM (the city maps have ~50 each, too many to keep in RAM). */
uint8_t far_door_find(uint8_t mx, uint8_t my) NONBANKED {
    uint8_t save = CURRENT_BANK, i, found = 0;
    const lw_door_t *d;
    SWITCH_ROM(BANK(lw_maps));
    d = &lw_doors[map_first_door];
    for (i = 0; i < map_doors; i++, d++) {
        if (d->x == mx && d->y == my) {
            door_hit = *d;
            found = 1;
            break;
        }
    }
    SWITCH_ROM(save);
    return found;
}

/* metatile id at (mx, my); outside the map reads as metatile 0 flagged solid by the caller */
uint8_t far_cell(uint8_t mx, uint8_t my) NONBANKED {
    uint8_t save, v;
    if (mx >= map_w || my >= map_h) {
        return 0xFF;
    }
    save = CURRENT_BANK;
    SWITCH_ROM(BANK(lw_maps));
    v = map_cells[(uint16_t)my * map_w + mx];
    SWITCH_ROM(save);
    return v;
}

/* all world graphics: city tiles (VRAM0 BG 0..A-1, VRAM1 BG 128..), UI font (VRAM1 BG 0..), sprites, palettes */
void far_load_gfx(void) NONBANKED {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(gfx_city_a));
    VBK_REG = 0;
    set_bkg_data(0, CITY_TILES_A > 128 ? 128 : CITY_TILES_A, gfx_city_a);
#if CITY_TILES_A > 128
    set_bkg_data(128, CITY_TILES_A - 128, gfx_city_a + 128 * 16);
#endif
    set_sprite_data(0, SPR_TILE_COUNT, gfx_sprites);
    VBK_REG = 1;
#if CITY_TILES_B > 0
    set_bkg_data(128, CITY_TILES_B, gfx_city_b);
#endif
    set_bkg_data(0, UI_TILE_COUNT, gfx_ui);
    VBK_REG = 0;
    set_bkg_palette(0, 8, gfx_bg_pals);
    set_sprite_palette(0, 8, gfx_spr_pals);
    memcpy(meta_tiles, gfx_meta_tiles, sizeof(meta_tiles));
    memcpy(meta_attrs, gfx_meta_attrs, sizeof(meta_attrs));
    memcpy(meta_flags, gfx_meta_flags, sizeof(meta_flags));
    SWITCH_ROM(save);
}

/* NOTAREAL Game Studio logo (full screen). Palettes are faded in/out by logo_run(), so load them black. */
void far_logo_load(void) NONBANKED {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(logo_tiles));
    VBK_REG = 0;
    set_bkg_data(0, LOGO_TILES > 128 ? 128 : LOGO_TILES, logo_tiles);
#if LOGO_TILES > 128
    set_bkg_data(128, LOGO_TILES - 128, logo_tiles + 128 * 16);
#endif
    set_bkg_tiles(0, 0, 20, 18, logo_map);
    VBK_REG = 1;
    set_bkg_tiles(0, 0, 20, 18, logo_attr);
    VBK_REG = 0;
    SWITCH_ROM(save);
}
void far_logo_pals(uint8_t level) NONBANKED {          /* level 0 (black) .. 8 (full colour) */
    uint8_t save = CURRENT_BANK, i;
    uint16_t p[32];
    SWITCH_ROM(BANK(logo_tiles));
    for (i = 0; i < 32; i++) {
        uint16_t c = logo_pals[i];
        uint16_t r = (c & 31) * level / 8, g = ((c >> 5) & 31) * level / 8, b = ((c >> 10) & 31) * level / 8;
        p[i] = r | (g << 5) | (b << 10);
    }
    SWITCH_ROM(save);
    set_bkg_palette(0, 8, p);
}

void far_splash_load(void) NONBANKED {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(splash_tiles));
    VBK_REG = 0;
    set_bkg_data(0, SPLASH_TILES > 128 ? 128 : SPLASH_TILES, splash_tiles);
#if SPLASH_TILES > 128
    set_bkg_data(128, SPLASH_TILES - 128, splash_tiles + 128 * 16);
#endif
    set_bkg_tiles(0, 0, 20, 18, splash_map);
    VBK_REG = 1;
    set_bkg_tiles(0, 0, 20, 18, splash_attr);
    VBK_REG = 0;
    set_bkg_palette(0, 8, splash_pals);
    splash_blank_tile = splash_map[17 * 20];
    splash_blank_attr = splash_attr[17 * 20];
    SWITCH_ROM(save);
}

/* endgame pictures: 1 = the estate-sale canvas, 2 = Abraxas. Palette 7 stays the UI font so text can go on top. */
void far_picture_load(uint8_t which) NONBANKED {
    uint8_t save = CURRENT_BANK;
    const uint8_t *t, *m, *a;
    const uint16_t *p;
    uint8_t n;
    if (which == 1) {
        SWITCH_ROM(BANK(canvas_tiles));
        t = canvas_tiles; m = canvas_map; a = canvas_attr; p = canvas_pals; n = CANVAS_TILES;
    } else {
        SWITCH_ROM(BANK(abraxas_tiles));
        t = abraxas_tiles; m = abraxas_map; a = abraxas_attr; p = abraxas_pals; n = ABRAXAS_TILES;
    }
    VBK_REG = 0;
    set_bkg_data(0, n > 128 ? 128 : n, t);
    if (n > 128) set_bkg_data(128, (uint8_t)(n - 128), t + 128 * 16);
    set_bkg_tiles(0, 0, 20, 18, m);
    VBK_REG = 1;
    set_bkg_tiles(0, 0, 20, 18, a);
    VBK_REG = 0;
    set_bkg_palette(0, 7, p);
    SWITCH_ROM(save);
}

/* font/UI tiles (VRAM1 BG 0..), UI palette 7, all sprites and sprite palettes; used by full-screen menus */
void far_load_ui(void) NONBANKED {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(gfx_city_a));
    VBK_REG = 1;
    set_bkg_data(0, UI_TILE_COUNT, gfx_ui);
    VBK_REG = 0;
    set_sprite_data(0, SPR_TILE_COUNT, gfx_sprites);
    set_bkg_palette(7, 1, gfx_bg_pals + 28);
    set_sprite_palette(0, 8, gfx_spr_pals);
    SWITCH_ROM(save);
}

/* the Quick Mart at night: VRAM0 BG tiles, map, attrs and BG palettes 0-6 */
void far_title_load(void) NONBANKED {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(title_tiles));
    VBK_REG = 0;
    set_bkg_data(0, TITLE_TILES > 128 ? 128 : TITLE_TILES, title_tiles);
#if TITLE_TILES > 128
    set_bkg_data(128, TITLE_TILES - 128, title_tiles + 128 * 16);
#endif
    set_bkg_tiles(0, 0, 20, 18, title_map);
    VBK_REG = 1;
    set_bkg_tiles(0, 0, 20, 18, title_attr);
    VBK_REG = 0;
    set_bkg_palette(0, 7, title_pals);
    SWITCH_ROM(save);
}

/* put one world BG palette back after a glitch */
void far_restore_pal(uint8_t n) NONBANKED {
    uint8_t save = CURRENT_BANK;
    SWITCH_ROM(BANK(gfx_city_a));
    set_bkg_palette(n, 1, gfx_bg_pals + n * 4);
    SWITCH_ROM(save);
}
