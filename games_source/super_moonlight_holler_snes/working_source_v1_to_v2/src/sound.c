/* Super Moonlight Holler - sound effects and music (the SPC700 side is audio/driver.s) */
#include <snes.h>
#include "game.h"

extern u16 snd_qn, snd_qc[8], snd_qa[8], snd_qb[8];
void snd_boot(void);
void snd_flush(void);

u16 mus_cur;

static void snd_q(u16 c, u16 a, u16 b) {
    u16 n = snd_qn;
    u16 i;
    if (n >= 8) return;
    for (i = 0; i < n; i++) {
        if (snd_qc[i] == c) {
            if (snd_qa[i] == a) return;     /* the same sound twice in one frame */
        }
    }
    snd_qc[n] = c;
    snd_qa[n] = a;
    snd_qb[n] = b;
    snd_qn = n + 1;
}

void sound_init(void) {
    snd_boot();
    mus_cur = 0xFFFF;
}

void sfx(u16 id) {
    snd_q(1, id, 0);
}

/* a sound from the left (pan 1) or the right (pan 2) */
void sfx_pan(u16 id, u16 pan) {
    snd_q(1, id, pan);
}

void music(u16 id) {
    if (id == mus_cur) return;
    mus_cur = id;
    snd_q(2, id, 0);
}

void music_stop(void) {
    mus_cur = 0xFFFF;
    snd_q(3, 0, 0);
}

/* each place has its own music; every building plays the quiet indoor tune, except Austin's Quik Stop */
static const u8 area_music[AREA_COUNT] = {
    MUS_FARM, MUS_INDOOR, MUS_INDOOR, MUS_INDOOR, MUS_MEADOW, MUS_TOWN, MUS_LAKE, MUS_INDOOR, MUS_QUIKSTOP,
    MUS_INDOOR, MUS_INDOOR, MUS_INDOOR, MUS_INDOOR, MUS_INDOOR, MUS_INDOOR, MUS_INDOOR, MUS_INDOOR, MUS_MINE,
    MUS_BUSSTOP, MUS_MOUNTAIN, MUS_BEACH, MUS_DESERT, MUS_INDOOR, MUS_INDOOR, MUS_BRAWLER,
    MUS_TOWN, MUS_INDOOR, MUS_QUIKSTOP, MUS_MINE};

void music_for_area(u16 a) {
    music(area_music[a]);
}

void sound_frame(void) {
    if (snd_qn) snd_flush();
}
