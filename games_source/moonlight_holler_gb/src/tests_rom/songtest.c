#include <gb/gb.h>
#include <stdint.h>
#include "shared/music.h"
#include "shared/sound.h"
#ifndef SONG
#define SONG 0
#endif
void main(void) {
    sound_boot();
    sound_song(SONG);
    while (1) {
        vsync();
        sound_music(0);
    }
}
