/* Built with love and passion on retroable.dev */
/* Sound: three-voice music converted from MIDI (tools/midi2gb.py), played from the VBlank interrupt so it keeps
 * time everywhere (menus, cards, dialogue), plus the two short sound effects.
 *   voice 0 lead -> pulse 2, voice 1 mid -> pulse 1 (sound effects borrow it briefly), voice 2 bass -> wave 3.
 * Song data lives in banked ROM; the interrupt switches to each voice's bank and back.
 */
#include <gb/gb.h>
#include <stdint.h>

#include "shared/sound.h"
#include "lw/gen_music.h"

uint8_t sound_music_on = 1;
uint8_t sound_sfx_on = 1;

/* pulse frequency register values for MIDI notes 24..107; the wave channel plays an octave lower for the same value */
static const uint16_t pitch[84] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 44, 157, 263, 363, 457,
    547, 631, 711, 786, 856, 923, 986, 1046, 1102, 1155, 1205, 1253, 1297, 1339, 1379, 1417, 1452,
    1486, 1517, 1547, 1575, 1602, 1627, 1650, 1673, 1694, 1714, 1732, 1750, 1767, 1783, 1798, 1812, 1825,
    1837, 1849, 1860, 1871, 1881, 1890, 1899, 1907, 1915, 1923, 1930, 1936, 1943, 1949, 1954, 1959, 1964,
    1969, 1974, 1978, 1982, 1985, 1989, 1992, 1995, 1998, 2001, 2004, 2006, 2009, 2011, 2013, 2015,
};

/* soft bass wave: a rounded triangle */
static const uint8_t wave[16] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
                                 0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10};

static const uint8_t *vp[3], *vstart[3];
static uint8_t vbank[3], vleft[3];
static volatile uint8_t cur_song = 0xFF;
static uint8_t sfx_hold;          /* frames left while a sound effect owns pulse 1 / noise */
static uint8_t was_on = 1;

static uint16_t note_value(uint8_t n) {
    if (n < 24) n = 24;
    if (n > 107) n = 107;
    return pitch[n - 24];
}

static void silence(uint8_t v) {
    if (v == 0) {
        NR22_REG = 0x00;
        NR24_REG = 0x80;
    } else if (v == 1) {
        if (sfx_hold) return;
        NR12_REG = 0x00;
        NR14_REG = 0x80;
    } else {
        NR32_REG = 0x00;
    }
}

static void play(uint8_t v, uint8_t n) {
    uint16_t x;
    if (!n) {
        silence(v);
        return;
    }
    if (v == 0) {
        x = note_value(n);
        NR21_REG = 0x80;                 /* 50% duty */
        NR22_REG = 0xB6;                 /* volume 11, slow fade */
        NR23_REG = (uint8_t)x;
        NR24_REG = (uint8_t)(0x80 | (x >> 8));
    } else if (v == 1) {
        if (sfx_hold) return;
        x = note_value(n);
        NR10_REG = 0x00;
        NR11_REG = 0x40;                 /* 25% duty */
        NR12_REG = 0x75;                 /* volume 7, fade */
        NR13_REG = (uint8_t)x;
        NR14_REG = (uint8_t)(0x80 | (x >> 8));
    } else {
        x = note_value((uint8_t)(n + 12));
        NR30_REG = 0x80;
        NR32_REG = 0x20;                 /* full volume */
        NR33_REG = (uint8_t)x;
        NR34_REG = (uint8_t)(0x80 | (x >> 8));
    }
}

/* VBlank: advance every voice */
static void music_tick(void) {
    uint8_t save, v, n;
    if (sfx_hold) sfx_hold--;
    if (!sound_music_on) {
        if (was_on) {
            was_on = 0;
            silence(0);
            silence(1);
            silence(2);
        }
        return;
    }
    was_on = 1;
    if (cur_song == 0xFF) return;
    save = _current_bank;
    for (v = 0; v < 3; v++) {
        if (!vp[v]) continue;
        if (--vleft[v]) continue;
        SWITCH_ROM(vbank[v]);
        n = *vp[v]++;
        if (n == 0xFF) {
            vp[v] = vstart[v];
            n = *vp[v]++;
        }
        vleft[v] = *vp[v]++;
        if (!vleft[v]) vleft[v] = 1;
        play(v, n);
    }
    SWITCH_ROM(save);
}

void sound_boot(void) {
    uint8_t i;
    NR52_REG = 0x80;
    NR50_REG = 0x77;
    NR51_REG = 0xFF;
    NR30_REG = 0x00;
    for (i = 0; i < 16; i++) (&AUD3WAVE[0])[i] = wave[i];
    CRITICAL {
        add_VBL(music_tick);
    }
}

/* start a song (no restart if it is already playing) */
void sound_song(uint8_t id) {
    uint8_t v;
    if (id == cur_song || id >= MUSIC_SONGS) return;
    CRITICAL {
        cur_song = 0xFF;
        for (v = 0; v < 3; v++) {
            vstart[v] = vp[v] = music_voice(id, v);
            vbank[v] = music_voice_bank;
            vleft[v] = 1;
            silence(v);
        }
        cur_song = id;
    }
}

/* kept for the old call sites: the interrupt now keeps time */
void sound_music(uint8_t frame) {
    (void)frame;
}

void sound_effect(void) {
    if (!sound_sfx_on) {
        return;
    }
    sfx_hold = 12;
    NR10_REG = 0x00;
    NR11_REG = 0x80 | 0x30;            /* length so it can't hang */
    NR12_REG = 0xA1;                   /* volume 10, fast fade */
    NR13_REG = 0x00;
    NR14_REG = 0xC7;                   /* length enabled */
    NR41_REG = 0x30;
    NR42_REG = 0x71;
    NR43_REG = 0x2F;
    NR44_REG = 0xC0;
}

void sound_chime(void) {
    if (!sound_sfx_on) {
        return;
    }
    sfx_hold = 20;
    NR10_REG = 0x15;
    NR11_REG = 0x80;
    NR12_REG = 0xC3;                   /* volume 12, fades out */
    NR13_REG = 0x80;
    NR14_REG = 0x87;
}
