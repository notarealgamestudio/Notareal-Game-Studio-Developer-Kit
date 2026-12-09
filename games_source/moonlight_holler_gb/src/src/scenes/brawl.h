/* Dirt Road Brawler 2 - shared state between the brawler files (all of it lives in RAM, so every bank can read it).
 *
 * Positions are in 1/16 pixel: x is the fighter's hip column in the 256-pixel-wide stage, y is the height of the
 * feet above the road (0 = standing).  "dir" is the joypad as a numpad digit seen from the fighter's side:
 * 6 = toward the way they face, 4 = away, 2 = down, 8 = up, 5 = nothing, 1/3/7/9 diagonals. */
#ifndef BRAWL_H
#define BRAWL_H
#include <gb/gb.h>
#include <stdint.h>

#define BF_HP 128
#define BF_METER 48
#define STUN_MAX 44

/* fighter states */
#define S_IDLE 0     /* standing, walking or crouching */
#define S_JUMPSQ 1   /* crouching for a jump */
#define S_AIR 2      /* jumping (may be doing an air attack) */
#define S_MOVE 3     /* ground attack or special */
#define S_HIT 4      /* hitstun */
#define S_BLOCK 5    /* blockstun */
#define S_FALL 6     /* knocked into the air */
#define S_DOWN 7     /* on the ground, getting up */
#define S_DIZZY 8
#define S_HELD 9     /* being thrown */
#define S_KO 10
#define S_WIN 11
#define S_RUN 12
#define S_LAND 13    /* landing recovery */
#define S_DASH 14    /* back dash hop */
#define S_FROZEN 15  /* round intro / outro */

/* move ids: 13 shared normals, then 4 per fighter kind (special 1, 2, 3, super) */
#define M_LP 0
#define M_HP 1
#define M_LK 2
#define M_HK 3
#define M_CLP 4
#define M_CHP 5
#define M_CLK 6
#define M_CHK 7
#define M_JLP 8
#define M_JHP 9
#define M_JLK 10
#define M_JHK 11
#define M_THROW 12
#define M_SPEC 13
#define M_COUNT (M_SPEC + 5 * 4)
#define M_NONE 255
#define CMD_SP1 100  /* input layer asks for special n; the core turns it into M_SPEC + kind*4 + n */
#define CMD_SP2 101
#define CMD_SP3 102
#define CMD_SUPER 103
#define CMD_DASHF 110
#define CMD_DASHB 111
#define CMD_USED 254

typedef struct {
    int16_t x, y, vx, vy;
    uint8_t kind, alt, face;  /* face: 1 = looking right */
    uint8_t st, mv, mt, tmr;
    uint8_t hp, meter, stun, stun_cool;
    uint8_t hits_done, multi, combo, juggle, soft, dizzied;
    uint8_t pose, inv, crouch, air_used;
    uint8_t dir, cmd, pad;      /* this frame's input */
    uint8_t wins, cpu, combo_dmg;
    uint8_t shake, armor_hits, chain, jdir, guard;
} bf_t;

typedef struct {
    int16_t x;
    int8_t vx;
    uint8_t y, owner, gfx, life, hits, dmg, rehit;
} pj_t;

typedef struct {
    int16_t x;
    uint8_t y, gfx, t;
} fx_t;

extern bf_t bf[2];
extern pj_t pj[2];
extern fx_t fx[2];
extern uint8_t br_hitstop, br_flash, br_cam, br_shake, br_last_hit, br_frame, br_finish, br_hoedown, br_train;
extern uint8_t br_sound; /* sound requests from the core: bit0 hit, bit1 heavy hit, bit2 block, bit3 whoosh, bit4 super */

/* core (brawl_core.c) */
void core_reset(uint8_t round) BANKED;
void core_step(void) BANKED;
uint8_t core_can_act(uint8_t i) BANKED;
void core_force(uint8_t i, uint8_t st) BANKED;
uint8_t core_move_kind(uint8_t i) BANKED; /* 0 none, 1 normal, 2 special, 3 super; for the AI */
uint8_t core_move_low(uint8_t i) BANKED;
uint8_t core_move_active(uint8_t i) BANKED;

/* input and CPU (brawl_input.c) */
void in_reset(void) BANKED;
void in_human(uint8_t i, uint8_t keys) BANKED;
void ai_think(uint8_t i, uint8_t level) BANKED;

/* drawing (brawl_gfx.c) */
void gfx_enter(void) BANKED;
void gfx_leave(void) BANKED;
void gfx_fight_screen(uint8_t night) BANKED;
void gfx_menu_screen(void) BANKED;
void gfx_fighters(void) BANKED;
void gfx_fighter_at(uint8_t i, uint8_t sx, uint8_t sy) BANKED;
void gfx_hide_from(uint8_t slot) BANKED;
void gfx_hud(uint8_t full, uint8_t timer, uint8_t combo_side) BANKED;
void gfx_set_pals(void) BANKED;
#endif
