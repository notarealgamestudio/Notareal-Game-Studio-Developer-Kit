/* mon.h - portable HAL contract for the monster-RPG engine (Hollow Chorus).
 *
 * One game core (mon.c) runs on Game Boy Color, Game Boy Advance, Nintendo DS, Nintendo 64 and
 * PlayStation. Each platform folder supplies these functions and the game-data block as `NRD`.
 * The core owns every rule (walking, encounters, catching, battles, crests, gates, story) so the five
 * ports cannot drift apart.
 */
#ifndef MON_H
#define MON_H
typedef unsigned char u8;
typedef signed char i8;
typedef unsigned short u16;
typedef signed short i16;
typedef unsigned long u32;
typedef signed long i32;

#define P_R 1
#define P_L 2
#define P_D 4
#define P_U 8
#define P_A 16
#define P_B 32
#define P_START 64

#ifndef HAL_SCR_W
#define HAL_SCR_W 160
#endif
#ifndef HAL_SCR_H
#define HAL_SCR_H 144
#endif

/* screen */
void hal_init(void);
void hal_frame(void);                 /* present the frame, wait for vblank, poll input */
#ifdef HAL_BOTTOM
/* The DS second screen: the party panel. Only the DS HAL implements these. */
void hal_bottom_clear(u8 c);
void hal_bottom_rect(i16 x, i16 y, i16 w, i16 h, u8 c);
#endif
u8   hal_pad(void);                   /* P_* bits for this frame */
void hal_clear(u8 col);
void hal_rect(i16 x, i16 y, i16 w, i16 h, u8 col);
void hal_creature(i16 x, i16 y, i16 w, u8 shape, u8 tint, u8 flip);  /* procedural monster, w px wide */
void hal_sound(u8 voice, u8 note, u8 vol);
int  hal_save(const void *data, int n);   /* 1 when the platform stored it */
int  hal_load(void *data, int n);

/* The packed NRGDATA1 / NRMDATA1 block, patched by the studio. */
extern const u8 NRD[];
#endif
