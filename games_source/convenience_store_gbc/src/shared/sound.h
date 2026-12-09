/* Built with love and passion on retroable.dev */

#ifndef SHARED_SOUND_H
#define SHARED_SOUND_H
#include <stdint.h>
extern uint8_t sound_music_on, sound_sfx_on;   /* Options menu */
void sound_boot(void);
void sound_music(uint8_t frame);
void sound_effect(void);
void sound_chime(void);
void sound_song(uint8_t id);     /* SONG_TITLE, SONG_STORE, SONG_GYM, SONG_CITY (lw/gen_music.h) */
#endif
