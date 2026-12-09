#ifndef SHARED_MUSIC_H
#define SHARED_MUSIC_H
#include <gb/gb.h>
#include <stdint.h>

/* song numbers (same order as tools/music.py) */
#define SONG_FARM 0
#define SONG_NIGHT 1
#define SONG_VILLAGE 2
#define SONG_LAKE 3
#define SONG_CAVE 4
#define SONG_LOUNGE 5
#define SONG_NONE 255

void music_play(uint8_t id) BANKED;   /* starts a song (does nothing if it is already playing) */
void music_tick(void) BANKED;         /* once per video frame */
void music_volume(uint8_t level);     /* 0 (off) .. 4 */
extern volatile uint8_t sfx_hold[4];  /* frames during which a sound effect owns a channel */
extern uint8_t music_level;
#endif
