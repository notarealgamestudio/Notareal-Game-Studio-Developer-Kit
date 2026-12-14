// Legend Of Stevie - the music. A 32-step sequencer (two bars of 4/4 in sixteenths) driving the DS PSG channels and
// the noise channel through the ARM7 mailbox. No sample bank: every sound is a square wave, a detuned pair or noise.
//
// The sound is the owner's brief: grime / industrial in the style of Wolverine: Adamantium Rage (SNES, 1994, music by
// Dylan Beale) - a staccato square bass pushed forward on a detuned second channel, short string-stab chords, thin
// "eski" bleeps, and gated noise drums, all raw and a little too loud.
//
// Channels: 8 bass, 9 bass detuned, 10 and 11 a two-note stab chord, 12 bleep, 13 kick, 14 noise (snare and hats).
// Every note is gated to its step, so the bass stays staccato and the drums do not ring.
#include <nds.h>
#include "music.h"
#include "snd.h"

#define CH_BASS  8
#define CH_BASS2 9
#define CH_STAB1 10
#define CH_STAB2 11
#define CH_BLEEP 12
#define CH_KICK  13
#define CH_NOISE 14
#define STEPS    32

// ---------------------------------------------------------------- notes
// MIDI note numbers, 69 = A4 = 440 Hz. 0 in a pattern is a rest.
static const float SEMI[12] =
{
    1.000000f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f,
    1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f,
};
static float note_hz(int midi)
{
    int s = (midi - 69) % 12, o = (midi - 69) / 12;
    if (s < 0) { s += 12; o--; }
    float f = 440.0f * SEMI[s];
    while (o > 0) { f *= 2.0f; o--; }
    while (o < 0) { f *= 0.5f; o++; }
    return f;
}

// ---------------------------------------------------------------- patterns
// GRIME: 145 BPM, A minor. The bass is the tune: A-C-G-E with the fifth pushed off the beat, the way a grime
// instrumental answers a vocal. The stab is a bare A minor third, short and hard.
static const u8 G_BASS[STEPS] =
{
    33, 0, 33, 0,  36, 0, 33, 0,   33, 0, 31, 0,  33, 0, 0, 0,
    33, 0, 33, 0,  36, 0, 38, 0,   40, 0, 36, 0,  33, 0, 0, 0,
};
static const u8 G_STAB[STEPS] =
{
    0, 0, 0, 0,  57, 0, 0, 0,   0, 0, 0, 0,  60, 0, 0, 0,
    0, 0, 0, 0,  57, 0, 0, 0,   0, 0, 0, 0,  55, 0, 0, 0,
};
static const u8 G_BLEEP[STEPS] =
{
    0, 0, 0, 0,  0, 0, 81, 0,   0, 0, 0, 0,  0, 0, 76, 0,
    0, 0, 0, 0,  0, 0, 81, 0,   0, 0, 79, 0,  0, 0, 0, 0,
};
static const u8 G_KICK[STEPS] =
{
    1, 0, 0, 1,  0, 0, 1, 0,   0, 0, 1, 0,  0, 0, 1, 0,
    1, 0, 0, 1,  0, 0, 1, 0,   0, 0, 1, 0,  1, 0, 0, 1,
};
static const u8 G_SNARE[STEPS] =
{
    0, 0, 0, 0,  1, 0, 0, 0,   0, 0, 0, 0,  1, 0, 0, 0,
    0, 0, 0, 0,  1, 0, 0, 0,   0, 0, 0, 0,  1, 0, 0, 1,
};
static const u8 G_HAT[STEPS] =
{
    2, 0, 1, 0,  2, 0, 1, 0,   2, 0, 1, 0,  2, 0, 1, 1,
    2, 0, 1, 0,  2, 0, 1, 0,   2, 0, 1, 0,  2, 0, 2, 0,
};

// BOSS: 168 BPM, E minor, chromatic and harder: the bass walks a semitone, the stab is a tritone, the bleep is a thin
// high E. This is the track that plays while an enemy is on Ash.
static const u8 B_BASS[STEPS] =
{
    28, 0, 28, 0,  29, 0, 28, 0,   28, 0, 34, 0,  33, 0, 31, 0,
    28, 0, 28, 0,  29, 0, 31, 0,   34, 0, 33, 0,  29, 0, 28, 0,
};
static const u8 B_STAB[STEPS] =
{
    52, 0, 0, 0,  0, 0, 52, 0,   0, 0, 53, 0,  0, 0, 0, 0,
    52, 0, 0, 0,  0, 0, 58, 0,   0, 0, 57, 0,  0, 0, 0, 0,
};
static const u8 B_BLEEP[STEPS] =
{
    0, 0, 0, 88,  0, 0, 0, 0,   0, 0, 0, 0,  88, 0, 0, 0,
    0, 0, 91, 0,  0, 0, 0, 0,   0, 0, 0, 0,  0, 88, 0, 0,
};
static const u8 B_KICK[STEPS] =
{
    1, 0, 1, 0,  0, 1, 0, 1,   1, 0, 1, 0,  0, 1, 0, 0,
    1, 0, 1, 0,  0, 1, 0, 1,   1, 0, 0, 1,  0, 1, 1, 0,
};
static const u8 B_SNARE[STEPS] =
{
    0, 0, 0, 0,  1, 0, 0, 0,   0, 0, 0, 0,  1, 0, 0, 0,
    0, 0, 0, 0,  1, 0, 0, 0,   0, 0, 0, 0,  1, 0, 0, 1,
};
static const u8 B_HAT[STEPS] =
{
    2, 1, 1, 1,  2, 1, 1, 1,   2, 1, 1, 1,  2, 1, 1, 1,
    2, 1, 1, 1,  2, 1, 1, 1,   2, 1, 1, 1,  2, 1, 2, 1,
};

typedef struct
{
    const char *name;
    float bpm;
    const u8 *bass, *stab, *bleep, *kick, *snare, *hat;
} Track;
static const Track TR[2] =
{
    { "GRIME", 145.0f, G_BASS, G_STAB, G_BLEEP, G_KICK, G_SNARE, G_HAT },
    { "BOSS",  168.0f, B_BASS, B_STAB, B_BLEEP, B_KICK, B_SNARE, B_HAT },
};

// ---------------------------------------------------------------- state
static int enabled = 1, trackRow = 0;          // 0 = auto, 1 = GRIME, 2 = BOSS
static int bpm = 145, master = 118;
static int volBass = 108, volStab = 80, volBleep = 74, volDrums = 112;
static int cur, fightNow, step, bars;
static float stepT, spb;
static int gate[16];                          // steps left on each channel's note

static void stop_all(void)
{
    for (int c = 8; c <= 14; c++) snd_stop(c);
    for (int c = 0; c < 16; c++) gate[c] = 0;
}
static int spb_bpm(void) { return bpm > 40 ? bpm : 40; }

void music_init(void)
{
    music_restart();
}
void music_restart(void)
{
    stop_all();
    step = 0; bars = 0; stepT = 0.0f;
    cur = trackRow == 0 ? (fightNow ? 1 : 0) : (trackRow - 1);
    spb = 60.0f / (float)spb_bpm() / 4.0f;
    snd_master(enabled ? master : 0);
}
void music_fight(int near)
{
    near = near ? 1 : 0;
    if (near == fightNow) return;
    fightNow = near;
    if (trackRow == 0) music_restart();       // the auto track changes with the fight
}

// ---------------------------------------------------------------- one step
static void psg_note(int ch, int duty, int midi, int vol, int pan, int gateSteps)
{
    if (midi <= 0 || vol <= 0) { snd_stop(ch); gate[ch] = 0; return; }
    snd_psg_ch(ch, duty, (int)(note_hz(midi) + 0.5f), vol, pan);
    gate[ch] = gateSteps;
}
static void noise_note(int hz, int vol, int pan, int gateSteps)
{
    snd_noise_ch(CH_NOISE, hz, vol, pan);
    gate[CH_NOISE] = gateSteps;
}
static void do_step(void)
{
    const Track *t = &TR[cur];
    int s = step;
    for (int c = 8; c <= 14; c++)            // every note lasts its gate, so the bass stays staccato
        if (gate[c] > 0 && --gate[c] == 0) snd_stop(c);

    int kick = t->kick[s], snare = t->snare[s], hat = t->hat[s];
    if (snare) noise_note(5200, volDrums, 64, 1);                 // gated snare: one step, no ring
    else if (hat) noise_note(hat > 1 ? 21000 : 15000, volDrums * (hat > 1 ? 55 : 34) / 100, 64, 1);
    if (kick) psg_note(CH_KICK, 4, 24, volDrums + 8, 64, 1);      // C1, short, with the low end of the noise gone

    int stab = t->stab[s];
    if (stab) { psg_note(CH_STAB1, 2, stab, volStab, 44, 1); psg_note(CH_STAB2, 2, stab + 3, volStab, 84, 1); }
    else { if (!gate[CH_STAB1]) snd_stop(CH_STAB1); if (!gate[CH_STAB2]) snd_stop(CH_STAB2); }

    int b = t->bass[s];
    if (b)
    {
        psg_note(CH_BASS, 4, b, volBass, 64, 1);
        // the same note about ten cents high on a second channel: the beating between them is the grime grit
        snd_psg_ch(CH_BASS2, 7, (int)(note_hz(b) * 1.0060f + 0.5f), volBass * 52 / 100, 52);
        gate[CH_BASS2] = 1;
    }
    else { if (!gate[CH_BASS]) snd_stop(CH_BASS); if (!gate[CH_BASS2]) snd_stop(CH_BASS2); }

    int bl = t->bleep[s];
    if (bl) psg_note(CH_BLEEP, 1, bl, volBleep, 100, 1);
    else if (!gate[CH_BLEEP]) snd_stop(CH_BLEEP);

    step++;
    if (step >= STEPS) { step = 0; bars++; }
}

void music_tick(float dt)
{
    if (!enabled) return;
    int want = trackRow == 0 ? (fightNow ? 1 : 0) : (trackRow - 1);
    if (want != cur) music_restart();
    spb = 60.0f / (float)spb_bpm() / 4.0f;
    stepT += dt;
    int guard = 0;
    while (stepT >= spb && guard++ < 4) { stepT -= spb; do_step(); }
}

// ---------------------------------------------------------------- the rows the tune page edits
void music_set(int i, float v)
{
    int n = (int)(v + 0.5f);
    switch (i)
    {
    case MUS_ON:     enabled = n ? 1 : 0; if (!enabled) stop_all(); snd_master(enabled ? master : 0); break;
    case MUS_TRACK:  trackRow = n < 0 ? 0 : (n > 2 ? 2 : n); music_restart(); break;
    case MUS_BPM:    bpm = n < 60 ? 60 : (n > 220 ? 220 : n); spb = 60.0f / (float)spb_bpm() / 4.0f; break;
    case MUS_MASTER: master = n < 0 ? 0 : (n > 127 ? 127 : n); snd_master(enabled ? master : 0); break;
    case MUS_BASS:   volBass = n < 0 ? 0 : (n > 127 ? 127 : n); break;
    case MUS_STAB:   volStab = n < 0 ? 0 : (n > 127 ? 127 : n); break;
    case MUS_BLEEP:  volBleep = n < 0 ? 0 : (n > 127 ? 127 : n); break;
    case MUS_DRUMS:  volDrums = n < 0 ? 0 : (n > 127 ? 127 : n); break;
    }
}
float music_get(int i)
{
    switch (i)
    {
    case MUS_ON: return (float)enabled;
    case MUS_TRACK: return (float)trackRow;
    case MUS_BPM: return (float)bpm;
    case MUS_MASTER: return (float)master;
    case MUS_BASS: return (float)volBass;
    case MUS_STAB: return (float)volStab;
    case MUS_BLEEP: return (float)volBleep;
    case MUS_DRUMS: return (float)volDrums;
    }
    return 0.0f;
}
const char *music_row(int i)
{
    switch (i)
    {
    case MUS_ON: return "MUSIC ON";
    case MUS_TRACK: return "MUSIC TRACK";
    case MUS_BPM: return "TEMPO";
    case MUS_MASTER: return "MUSIC VOLUME";
    case MUS_BASS: return "BASS VOLUME";
    case MUS_STAB: return "STAB VOLUME";
    case MUS_BLEEP: return "BLEEP VOLUME";
    case MUS_DRUMS: return "DRUM VOLUME";
    }
    return "";
}
const char *music_track_name(void) { return TR[cur].name; }
int music_bar(void) { return bars + 1; }
int music_step(void) { return step; }
int music_playing(void) { return enabled; }
