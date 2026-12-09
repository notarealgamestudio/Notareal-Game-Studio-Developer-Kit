/* Sound effects live here (always visible); the music player is in shared/music.c. */

#include <gb/gb.h>
#include <stdint.h>

#include "shared/music.h"
#include "shared/sound.h"

volatile uint8_t sfx_hold[4];
uint8_t music_level = 4;

void music_volume(uint8_t level) {
    static const uint8_t nr50[5] = {0x00, 0x22, 0x44, 0x55, 0x66};
    music_level = level > 4 ? 4 : level;
    NR50_REG = nr50[music_level];
}

void sound_boot(void) {
    NR52_REG = 0x80;
    NR51_REG = 0xFF;
    music_volume(4);
}

void sound_song(uint8_t id) {
    music_play(id);
}

void sound_music(uint8_t frame) {
    uint8_t i;
    (void)frame;
    for (i = 0; i < 4; i++) {
        if (sfx_hold[i]) {
            sfx_hold[i]--;
        }
    }
    music_tick();
}

/* every effect has an envelope that fades to silence by itself: a note can never be left ringing */
void sound_effect(void) {
    NR10_REG = 0x00;
    NR11_REG = 0x80;
    NR12_REG = 0x81;
    NR13_REG = 0x7D;
    NR14_REG = 0x87;
    sfx_hold[0] = 10;
}

void sound_chime(void) {
    NR10_REG = 0x00;
    NR11_REG = 0x80;
    NR12_REG = 0x92;
    NR13_REG = 0xC0;
    NR14_REG = 0x87;
    sfx_hold[0] = 22;
}

void sound_wheek(void) {
    NR10_REG = 0x16;
    NR11_REG = 0x40;
    NR12_REG = 0x92;
    NR13_REG = 0x80;
    NR14_REG = 0x87;
    sfx_hold[0] = 24;
}

void sound_hit(void) {
    NR41_REG = 0x00;
    NR42_REG = 0x92;
    NR43_REG = 0x55;
    NR44_REG = 0x80;
    sfx_hold[3] = 14;
}
