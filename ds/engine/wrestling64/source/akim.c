/* AKI music player. See akim.h for the format; this file is the four-voice mixer. */
#include "akim.h"
#include <string.h>

#define AKIM_VOICES 4

typedef struct {
    const unsigned char *start, *p, *end;
    int wait;            /* ticks left on the current note */
    int note;            /* MIDI number, -1 for a rest */
    int wave, vol, pan, env;
    int level;           /* envelope level, 0..255 */
    int env_tick;
    int loop_pos;        /* loop marker, relative to start; -1 until the first loop_start */
    int loop_left;       /* 0xFF loops forever */
    unsigned phase, inc;
    unsigned lfsr;
} AkiVoice;

static AkiVoice V[AKIM_VOICES];
static int NVOICES;
static int PLAYING;
static int BPM;
static int RATE = 28800;
static const unsigned char *ENVS;
static int NENVS;
static char SONGID[5];
static const char *ERROR = "";

/* MIDI 60..71 (C4..B4) as 16.16 phase steps at 28,800 Hz; every other note is an octave shift of these. */
static const unsigned INC12[12] = {
    595, 631, 668, 708, 750, 795, 842, 892, 945, 1002, 1061, 1124
};
static unsigned note_inc(int note, int rate) {
    int oct = note / 12 - 5, i = note % 12;
    unsigned inc = INC12[i & 11];
    if (oct > 0) inc <<= oct; else if (oct < 0) inc >>= -oct;
    return inc * 28800u / (unsigned)(rate > 0 ? rate : 28800);
}

/* Read from the track until a note or rest starts. Handles the commands in place, including the loop jump. */
static int voice_next(AkiVoice *v) {
    for (;;) {
        if (v->p >= v->end) {
            if (v->loop_pos >= 0 && v->loop_left != 0) {
                v->p = v->start + v->loop_pos;
                if (v->loop_left != 0xFF) v->loop_left--;
                continue;
            }
            v->note = -1; v->level = 0; v->wait = 0;
            return 0;
        }
        unsigned c = *v->p++;
        if (c < 0x80) {
            unsigned len = *v->p++;
            if (len & 0x80) len = ((len & 0x7F) << 8) | *v->p++;
            if (!len) len = 1;
            v->note = (c == 0x60) ? -1 : (int)c;
            v->wait = (int)len;
            v->env_tick = 0;
            v->phase = 0;
            if (v->note >= 0) v->inc = note_inc(v->note, RATE);
            return 1;
        }
        switch (c) {
        case 0x80: v->p = v->end; break;
        case 0x81: v->wave = *v->p++; break;
        case 0x8B: v->p += 2; break;                      /* fixed_length: the writer never emits it */
        case 0x90: v->env = *v->p++; break;
        case 0x95: {
            unsigned n = *v->p++;
            if (v->loop_pos < 0) { v->loop_pos = (int)(v->p - v->start); v->loop_left = (int)n; }
            else if (v->loop_left != 0) {
                v->p = v->start + v->loop_pos;
                if (v->loop_left != 0xFF) v->loop_left--;
            } else v->loop_pos = -1;
            break;
        }
        case 0x9C: v->pan = (*v->p++) >> 1; break;
        case 0xA6: v->vol = *v->p++; break;
        default: v->p = v->end; break;                    /* unknown command: end the track cleanly */
        }
    }
}

/* The seven-byte envelope: rate, start, attack, peak, decay, sustain, release. The game code scales a 1024-step
 * clock by (1024 / rate); at our 60 Hz tick a note is a few dozen ticks, so this player reads the envelope values as
 * ticks and the rate as a 0..255 speed (255 is full speed, 128 half), which is the same curve with the units that
 * make it audible: attack 3 is a twentieth of a second. Three phases, as the player's curve has. */
static void voice_level(AkiVoice *v) {
    const unsigned char *e = ENVS + (v->env % (NENVS ? NENVS : 1)) * 7;
    int rate = e[0] ? e[0] : 255, start = e[1], attack = e[2], peak = e[3], decay = e[4], sustain = e[5];
    int t = (v->env_tick * rate) >> 8;
    int lvl;
    if (v->note < 0) { v->level = 0; return; }
    if (attack <= 0) lvl = peak;
    else if (t < attack) lvl = start + (peak - start) * t / attack;
    else if (t < attack + decay) lvl = peak + (sustain - peak) * (t - attack) / (decay ? decay : 1);
    else lvl = sustain;
    v->level = lvl < 0 ? 0 : lvl > 255 ? 255 : lvl;
}

int akim_start(const unsigned char *bank, unsigned len, const char *id) {
    akim_stop();
    SONGID[0] = 0;
    if (!bank || len < 20 || memcmp(bank, "AKIM", 4) != 0) { ERROR = "no AKIM section"; return -1; }
    unsigned nsongs = bank[6];
    const unsigned char *song = 0, *songend = 0;
    for (unsigned i = 0; i < nsongs; i++) {
        const unsigned char *e = bank + 8 + i * 12;
        if (e + 12 > bank + len) break;
        if (memcmp(e, id, 4) != 0) continue;
        unsigned off = (unsigned)e[4] | ((unsigned)e[5] << 8) | ((unsigned)e[6] << 16) | ((unsigned)e[7] << 24);
        unsigned size = (unsigned)e[8] | ((unsigned)e[9] << 8) | ((unsigned)e[10] << 16) | ((unsigned)e[11] << 24);
        if (off + size > len || size < 12) { ERROR = "song outside the section"; return -1; }
        song = bank + off; songend = song + size;
        break;
    }
    if (!song || memcmp(song, "SONG", 4) != 0) { ERROR = "song not found"; return -1; }
    if (song[4] != 1) { ERROR = "song version not 1"; return -1; }
    BPM = song[5];
    NVOICES = song[6] > AKIM_VOICES ? AKIM_VOICES : song[6];
    NENVS = song[7];
    ENVS = song + 8;
    const unsigned char *table = ENVS + NENVS * 7;
    if (table + NVOICES * 2 > songend) { ERROR = "song table outside the song"; NVOICES = 0; return -1; }
    memset(V, 0, sizeof V);
    for (int i = 0; i < NVOICES; i++) {
        AkiVoice *v = &V[i];
        unsigned off = (unsigned)table[i * 2] | ((unsigned)table[i * 2 + 1] << 8);
        unsigned end = i + 1 < NVOICES ? ((unsigned)table[(i + 1) * 2] | ((unsigned)table[(i + 1) * 2 + 1] << 8)) : (unsigned)(songend - song);
        if (off >= (unsigned)(songend - song) || end > (unsigned)(songend - song) || end <= off) { v->end = v->start = 0; continue; }
        v->start = v->p = song + off; v->end = song + end;
        v->loop_pos = -1; v->vol = 255; v->pan = 64; v->wave = 0; v->env = 0;
        v->note = -1; v->lfsr = 0x1234567u ^ (unsigned)i;
    }
    for (int i = 0; i < 4; i++) memcpy(SONGID + i, id + i, 1);
    SONGID[4] = 0;
    PLAYING = 1;
    ERROR = "";
    return 0;
}

void akim_stop(void) {
    PLAYING = 0; NVOICES = 0;
    memset(V, 0, sizeof V);
}

int akim_playing(void) { return PLAYING; }
const char *akim_last_error(void) { return ERROR; }
const char *akim_song_id(void) { return SONGID; }
int akim_song_bpm(void) { return BPM; }

void akim_tick(void) {
    if (!PLAYING) return;
    int live = 0;
    for (int i = 0; i < NVOICES; i++) {
        AkiVoice *v = &V[i];
        if (!v->start) continue;
        if (v->wait > 0) v->wait--;
        if (v->wait <= 0) voice_next(v);
        if (v->note >= 0 || v->wait > 0) live = 1;
        v->env_tick++;
        voice_level(v);
    }
    if (!live) PLAYING = 0;
}

void akim_render(short *stereo, int frames, int rate) {
    RATE = rate > 0 ? rate : 28800;
    if (!PLAYING || !stereo) return;
    for (int i = 0; i < frames; i++) {
        int l = 0, r = 0;
        for (int k = 0; k < NVOICES; k++) {
            AkiVoice *v = &V[k];
            if (v->note < 0 || v->wait <= 0 || v->level <= 0) continue;
            v->phase += v->inc;
            int s;
            switch (v->wave & 3) {
            case 0: s = ((v->phase >> 8) & 0xFFFF) < 0x4000 ? 1400 : -1400; break;              /* 25% pulse */
            case 1: { int t = (int)((v->phase >> 8) & 0xFFFF); s = (t < 0x8000 ? t : 0xFFFF - t) - 0x4000; s >>= 3; break; }
            case 2: s = (int)((v->phase >> 8) & 0xFF) * 12 - 1536; break;                       /* saw */
            default: v->lfsr = (v->lfsr >> 1) ^ (-(v->lfsr & 1u) & 0xB400u); s = (v->lfsr & 1) ? 900 : -900; break;
            }
            int a = (s * v->level * v->vol) >> 15;   /* master gain: the song sits under the effects */
            int pan = v->pan & 127;
            l += a * (128 - pan) >> 7;
            r += a * pan >> 7;
        }
        int ol = stereo[i * 2] + l, or_ = stereo[i * 2 + 1] + r;
        stereo[i * 2] = (short)(ol < -32768 ? -32768 : ol > 32767 ? 32767 : ol);
        stereo[i * 2 + 1] = (short)(or_ < -32768 ? -32768 : or_ > 32767 ? 32767 : or_);
    }
}
