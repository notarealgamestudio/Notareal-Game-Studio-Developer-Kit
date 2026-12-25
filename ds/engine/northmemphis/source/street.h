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
int street_story_input(u32 kd);
void street_story_draw(u16 *fb);
void street_satchel_draw(u16 *fb);
#endif
