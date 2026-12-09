/* HOST STAND-IN for GBDK's <gb/gb.h>: just enough of the API for the PC test harness.
 * Never shipped in the ROM; the real build uses GBDK's headers. */
#ifndef HOST_GB_H
#define HOST_GB_H
#include <stdint.h>
#include <string.h>

#define BANKED
#define NONBANKED
#define BANKREF(x)
#define BANKREF_EXTERN(x)
#define BANK(x) 1
#define CURRENT_BANK 1
#define SWITCH_ROM(b) ((void)(b))
#define SWITCH_RAM(b) ((void)(b))
#define ENABLE_RAM ((void)0)
#define DISABLE_RAM ((void)0)
extern uint8_t _current_bank;

#define J_RIGHT 0x01
#define J_LEFT 0x02
#define J_UP 0x04
#define J_DOWN 0x08
#define J_A 0x10
#define J_B 0x20
#define J_SELECT 0x40
#define J_START 0x80

#define DMG_TYPE 0x01
#define CGB_TYPE 0x11
extern uint8_t _cpu;
extern volatile uint16_t sys_time;

extern uint8_t LCDC_REG, STAT_REG, SCX_REG, SCY_REG, WX_REG, WY_REG, LY_REG, BGP_REG, OBP0_REG, OBP1_REG, VBK_REG;
extern uint8_t NR10_REG, NR11_REG, NR12_REG, NR13_REG, NR14_REG, NR21_REG, NR22_REG, NR23_REG, NR24_REG;
extern uint8_t NR30_REG, NR31_REG, NR32_REG, NR33_REG, NR34_REG, NR41_REG, NR42_REG, NR43_REG, NR44_REG;
extern uint8_t NR50_REG, NR51_REG, NR52_REG;

#define DISPLAY_ON (LCDC_REG |= 0x80)
#define DISPLAY_OFF (LCDC_REG &= 0x7F)
#define SHOW_BKG (LCDC_REG |= 0x01)
#define HIDE_BKG (LCDC_REG &= 0xFE)
#define SHOW_SPRITES (LCDC_REG |= 0x02)
#define HIDE_SPRITES (LCDC_REG &= 0xFD)
#define SPRITES_8x16 (LCDC_REG |= 0x04)
#define SPRITES_8x8 (LCDC_REG &= 0xFB)
#define SHOW_WIN (LCDC_REG |= 0x20)
#define HIDE_WIN (LCDC_REG &= 0xDF)

typedef struct OAM_item_t {
    uint8_t y, x, tile, prop;
} OAM_item_t;
extern OAM_item_t shadow_OAM[40];

#define S_PALETTE 0x10
#define S_FLIPX 0x20
#define S_FLIPY 0x40
#define S_PRIORITY 0x80

uint8_t joypad(void);
void wait_vbl_done(void);
#define vsync wait_vbl_done
void delay(uint16_t ms);
void set_bkg_data(uint8_t first, uint8_t n, const uint8_t *data);
void set_sprite_data(uint8_t first, uint8_t n, const uint8_t *data);
void set_bkg_tiles(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *tiles);
void set_win_tiles(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *tiles);
uint8_t *set_bkg_tile_xy(uint8_t x, uint8_t y, uint8_t t);
uint8_t *set_win_tile_xy(uint8_t x, uint8_t y, uint8_t t);
void fill_bkg_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t tile);
void fill_win_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t tile);
void move_bkg(uint8_t x, uint8_t y);
void move_win(uint8_t x, uint8_t y);
void disable_interrupts(void);
void enable_interrupts(void);

/* sound engine bits (music runs from VBlank on hardware; the harness never calls it) */
extern uint8_t AUD3WAVE[16];
#define CRITICAL
typedef void (*int_handler)(void);
void add_VBL(int_handler h);
#endif
/* more of the API used by the retroable runtime */
void scroll_bkg(int8_t x, int8_t y);
void move_sprite(uint8_t nb, uint8_t x, uint8_t y);
void set_sprite_tile(uint8_t nb, uint8_t tile);
void set_sprite_prop(uint8_t nb, uint8_t prop);
void hide_sprite(uint8_t nb);
