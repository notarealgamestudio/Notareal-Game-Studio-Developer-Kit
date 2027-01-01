#ifndef STREET_H
#define STREET_H
#include <nds.h>
/* Memphis Sigil: North Memphis - the sigil recipe street layer (street.c, econ.c, masters.h).
 * Kill or take a producer down, hold R on a fresh body to record a sample, press dubs at the TAPE LAB
 * PRESS desk, sell them on the corners, FEAR and the price rise, the MPD and the crews come. */
void street_init(void);
void street_enter_district(int district);
void street_update(u32 kd, u32 kh, float *px, float *pz, float *pyaw, int district, int can_act, int in_car,
                   int (*blocked)(float, float));
void street_draw_world(float px, float pz, float camx, float camz, float scy, float ccy);
void street_map_draw(u16 *fb, int district);
void street_hud_draw(u16 *fb, int district);
void street_objective_draw(u16 *fb);
/* the recipe HUD helpers (world.c) */
int  street_fear(int district);
int  street_district(void);
void street_heal(void);
int  street_rec_on(void);
int  street_near_body(void);
/* street progress saved in the save file (caw.c keeps this block in SaveData; 44 bytes) */
#define STREET_SAVE_BYTES 44
/* byte 0-1 hold recorded sound kinds; first-job and show-night flags live in byte 19 bits 4-7 (above the 2-bit ending) */
#define STREET_GANG_OFF 24        /* the saved district's two producers: 2 x 4 bytes (street.c) */
#define STREET_EXT_AT 40          /* 2 when the recipe block is in the save (world_car_save writes 41-43) */
#define STREET_CAR_OFF 41         /* car x, z (half metres, s8) and heading / 2, written by world_car_save (world.c) */
void street_new_game(void);
void street_save_state(u8 out[STREET_SAVE_BYTES]);
int street_state_present(const u8 in[STREET_SAVE_BYTES]);
void street_load_state(const u8 in[STREET_SAVE_BYTES]);
void street_restore_gang(void);
void street_block_info(const u8 in[STREET_SAVE_BYTES], int *chapter, int *done, int *tapes, int *district);
int street_resume_district(void);
int street_resume_place(float *px, float *pz, float *pyaw);
void street_place(float x, float z);
int street_mission_active(void);
int street_ambush(float px, float pz, int district);
int street_cop_stop(void);
int street_heat(void);
void street_heat_add(int n);            /* GTA-style crime: +n stars up to 5, resets the cool-off */
void street_heat_keep(void);            /* MPD in sight: the stars do not cool off */
int  street_gang_target(float px, float pz, float *x, float *z);   /* 1 leader, 5 crew, 0 none (skips captured masters) */
int  street_fresh_body(float px, float pz, float *x, float *z);   /* 1 while an unrecorded body is fresh; nearest spot written */
int street_story_step(void);       /* 0 kill, 1 record, 2 press, 3 sell, 4 all eight tapes */
int street_story_master(void);     /* next master 0..7, -1 when the ritual is complete */
int street_job_active(void);       /* first guided job is still in progress */
int street_hit_mark(void);         /* frames left on the hit marker, >0 means draw it */
int street_reload_pct(void);       /* 0 when not reloading, else 0..100 progress */
int street_club_shows(void);       /* bits 0 Crystal Palace, 1 The Palomino, 2 Juke Joint */
int street_hp(void);
int street_maxhp_val(void);
const char *street_weapon_status(char *out, int n);   /* 'PST 12/24' or 'RELOAD 45%' */
const char *street_weapon_short(void);
const char *street_club_show_complete(int venue);   /* staged show paid off: marks venue, raises FEAR, returns lead */
extern int first_job_done, payout_t, payout_cash, job_retry_t;
void street_payout_draw(u16 *fb);
void street_player_gun_draw(float px, float pz, float yaw);   /* the gun in the player's hand */
int  street_car_hit(float x, float z, float speed);   /* a moving car hurts the crew; returns how many were hit */
int  street_gunshot(float *x, float *z);   /* 1 while a gunshot was heard a moment ago; the spot is written */
enum { ST_GUARD, ST_CHASE, ST_ATTACK, ST_FLEE, ST_COWER, ST_N };   /* crew states (gang_state, probe reads them) */
extern float st_buy_x[7][2], st_buy_z[7][2];    /* the two corner buyers of each district */
extern int world_ending, final_night;           /* ending state saved by world.c / street.c */
int street_car_fire(float px, float pz, float yaw);
void street_hurt(int dmg);         /* foot police bullet: may drop HP, WASTED is handled by the caller */
int street_overlay(void);
void street_overlay_draw(u16 *fb);
int street_spot_pos(int d, float *x, float *z);
/* pimping quest: 6 street hookers, trust 0..2 each; trust 2 joins the crew. Saves in bytes 2-3. */
#define PIMP_GIRLS 6
extern const unsigned char pimp_hooker_fs[PIMP_GIRLS];
extern unsigned char hooker_trust[PIMP_GIRLS];
extern int pimp_jewel, pimp_suit, pimp_safe;   /* gifts bought by the crew; safe payouts in a row (0..3) */
int pimp_crew_count(void);
extern int st_rec_prog, st_rec_need, st_near_body;
extern int st_style;            /* player look 0..2 (world.c player_look) */
extern int st_busted;           /* BUSTED count (street.c), used by the pimping safe streak */
extern float st_pyaw;
#endif
