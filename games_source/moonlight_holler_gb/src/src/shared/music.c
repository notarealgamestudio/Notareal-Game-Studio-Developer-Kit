#pragma bank 255
/*
 * The music player: four note streams (see tools/music.py) played on the Game Boy's four sound channels.
 *   stream 0 -> channel 1 (comping)    stream 1 -> channel 2 (melody)
 *   stream 2 -> channel 3 (bass)       stream 3 -> channel 4 (brushes)
 * Every note is an envelope that fades out by itself, so nothing can ever be left ringing.
 */
#include <gb/gb.h>
#include <stdint.h>

#include "shared/music.h"
#include "songs.h"

static uint8_t cur = SONG_NONE;
static const uint8_t *ptr[4];
static uint8_t left[4];
static uint8_t tick_left;
static uint8_t parity;
static uint8_t bass_age;
static uint8_t bass_alive;

/* one soft, almost-sine cycle for the bass */
static const uint8_t wave[16] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10};

static void wave_load(void) {
    uint8_t i;
    NR30_REG = 0x00;
    for (i = 0; i < 16; i++) {
        *((volatile uint8_t *)(0xFF30 + i)) = wave[i];
    }
    NR30_REG = 0x80;
}

static void silence(void) {
    NR12_REG = 0x08;
    NR22_REG = 0x08;
    NR32_REG = 0x00;
    NR42_REG = 0x08;
}

void music_play(uint8_t id) BANKED {
    uint8_t c;
    if (id == cur) {
        return;
    }
    cur = id;
    silence();
    if (id >= SONG_COUNT) {
        cur = SONG_NONE;
        return;
    }
    wave_load();
    for (c = 0; c < 4; c++) {
        ptr[c] = song_streams[id][c];
        left[c] = 1;
    }
    parity = 1;
    tick_left = 1;
    bass_alive = 0;
}

static void note_on(uint8_t ch, uint8_t n) {
    uint8_t soft = (uint8_t)(n & 0x80);
    uint8_t note = (uint8_t)(n & 0x7F);
    uint16_t f;
    if (!n) {
        return;
    }
    if (ch == 3) {
        if (!sfx_hold[3]) {
            NR41_REG = 0x00;
            NR42_REG = soft ? 0x21 : 0x31;
            NR43_REG = 0x21;
            NR44_REG = 0x80;
        }
        return;
    }
    if (note < FREQ_LO) {
        return;
    }
    if (ch == 2) {
        f = freq_tab[note + 12 - FREQ_LO];
        NR32_REG = 0x40;
        NR33_REG = (uint8_t)f;
        NR34_REG = (uint8_t)(0x80 | (f >> 8));
        bass_age = 0;
        bass_alive = 1;
        return;
    }
    f = freq_tab[note - FREQ_LO];
    if (ch == 0) {
        if (!sfx_hold[0]) {
            NR10_REG = 0x00;
            NR11_REG = 0x40;
            NR12_REG = soft ? 0x32 : 0x72;
            NR13_REG = (uint8_t)f;
            NR14_REG = (uint8_t)(0x80 | (f >> 8));
        }
    } else {
        NR21_REG = 0x80;
        NR22_REG = soft ? 0x33 : 0x84;
        NR23_REG = (uint8_t)f;
        NR24_REG = (uint8_t)(0x80 | (f >> 8));
    }
}

static void next_event(uint8_t ch) {
    const uint8_t *p;
    uint8_t n;
    for (;;) {
        p = ptr[ch];
        n = p[0];
        if (n == 0xFE) {
            ptr[ch] = song_streams[cur][ch];
            continue;
        }
        if (n == 0xFF) {
            left[ch] = 255;
            return;
        }
        ptr[ch] = p + 2;
        left[ch] = p[1];
        note_on(ch, n);
        if (ch == 2 && !n) {
            NR32_REG = 0x00;
            bass_alive = 0;
        }
        return;
    }
}

void music_tick(void) BANKED {
    uint8_t c;
    if (cur == SONG_NONE) {
        return;
    }
    /* the bass is a wave channel with no envelope: fade it by hand */
    if (bass_alive) {
        bass_age++;
        if (bass_age == 8) {
            NR32_REG = 0x60;
        } else if (bass_age == 18) {
            NR32_REG = 0x00;
            bass_alive = 0;
        }
    }
    if (--tick_left) {
        return;
    }
    parity ^= 1;
    tick_left = song_tempo[cur][parity];
    for (c = 0; c < 4; c++) {
        if (left[c] == 255) {
            continue;
        }
        if (--left[c] == 0) {
            next_event(c);
        }
    }
}
