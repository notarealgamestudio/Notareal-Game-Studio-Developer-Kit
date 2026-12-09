/* Built with love and passion on retroable.dev */

#ifndef SHARED_SOUND_H
#define SHARED_SOUND_H
#include <stdint.h>
void sound_boot(void);
void sound_music(uint8_t frame); /* call once per frame */
void sound_song(uint8_t id);     /* choose the background music (SONG_... in shared/music.h) */
void sound_effect(void);
void sound_wheek(void);
void sound_hit(void);
void sound_chime(void);          /* a happy two-note "ding" for harvests and sales */
#endif
