#ifndef STREET_H
#define STREET_H
#include <nds.h>
/* Memphis Sigil: North Memphis - street campaign layer (street.c).
 * Hostile gangs, guns, occult talismans/rings/jewelry, the eight sigil tapes and the SIGIL CASE satchel. */
void street_init(void);
void street_enter_district(int district);
void street_update(u32 kd, u32 kh, float *px, float *pz, float *pyaw, int district, int can_act, int in_car,
                   int (*blocked)(float, float));
void street_draw_world(float px, float pz, float camx, float camz, float scy, float ccy);
void street_map_draw(u16 *fb, int district);
void street_hud_draw(u16 *fb, int district);
int street_satchel_open(void);
void street_objective_draw(u16 *fb);
/* the story campaign cards (prologue, chapter scene, chapter clear, ending) on the bottom screen */
int street_story_open(void);
int street_story_input(u32 kd, u32 kh);
void street_story_draw(u16 *fb);
void street_satchel_draw(u16 *fb);
/* street / mission progress saved in the save file (caw.c keeps this block in SaveData) */
#define STREET_SAVE_BYTES 44
#define STREET_GANG_OFF 24        /* the saved district's crew: 4 members x 4 bytes (street.c) */
#define STREET_EXT_AT 40          /* 1 when the gang and car bytes are in the block (0 in a 24-byte save) */
#define STREET_CAR_OFF 41         /* car x, z (half metres, s8) and heading / 2, written by world_car_save (world.c) */
void street_new_game(void);
void street_save_state(u8 out[STREET_SAVE_BYTES]);
int street_state_present(const u8 in[STREET_SAVE_BYTES]);   /* 0 for an old save that has no street block */
void street_load_state(const u8 in[STREET_SAVE_BYTES]);
void street_restore_gang(void);                           /* put the saved crew back after street_enter_district */
void street_block_info(const u8 in[STREET_SAVE_BYTES], int *chapter, int *done, int *tapes, int *district);   /* read-only, for the save screen */
int street_resume_district(void);                         /* saved district, or -1 for a fresh game */
int street_resume_place(float *px, float *pz, float *pyaw);
void street_place(float x, float z);                     /* keep the saved spot true after an exit or road trip */
int street_mission_active(void);                          /* 1 once a chapter is under way (crews hunt, events roll) */
int street_ambush(float px, float pz, int district);       /* move up to 3 of the crew onto the road around the player */
/* shops, the dice crate and the MPD, opened from world.c doors / props */
void street_shop(int type);                                /* 0 food ($8, full HP), 1 barber ($15, new look), 2 ammo ($20), 3 dub flip ($15) */
void street_dice(void);                                    /* five a point at the milk crate: $5 a roll */
int street_cop_stop(void);                                 /* heat 2+: the patrol stops you, $25 fine and the heat is off */
int street_state_dice_wins(void);
int street_heat(void);
/* MS-15: the night look, the GTA cards and the music tie-in */
int street_car_fire(float px, float pz, float yaw);        /* drive-by: R from the driver's seat aims at the nearest crew */
int street_overlay(void);                                  /* WASTED / BUSTED card is up: the street is frozen */
void street_overlay_draw(u16 *fb);                         /* draw that card on the bottom screen */
int street_spot_pos(int d, float *x, float *z);            /* chapter scene spot in district d, for the candles in world.c */
extern int st_samples;                                     /* Sigil samples taken from crew leaders for the TAPE LAB */
extern int st_style;                                       /* player look 0..2 (barber) */
extern int st_dice_wins;                                   /* dice rolls won, saved in byte 23 of the block */
extern int ms_end_choice;                                  /* 0 none, 1 the tapes burn, 2 keep them */
extern int st_busted;                                      /* times the MPD has run your name */
#endif
