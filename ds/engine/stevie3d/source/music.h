// The music of Legend Of Stevie: a step sequencer for the DS PSG and noise channels.
// The brief is grime / industrial in the style of Wolverine: Adamantium Rage (SNES, 1994, Dylan Beale): a staccato
// square bass, detuned on a second channel for width, short string-stab chords, thin "eski" bleeps and gated noise
// drums. Everything is generated in code, so the ROM needs no sample bank.
#pragma once

// Rows the tune page edits. MUS_TRACK 0 = auto (explore track while Ash walks, the fight track near an enemy).
enum { MUS_ON, MUS_TRACK, MUS_BPM, MUS_MASTER, MUS_BASS, MUS_STAB, MUS_BLEEP, MUS_DRUMS, MUS_N };

void music_init(void);
void music_tick(float dt);
void music_restart(void);
void music_fight(int near);              // 1 while an enemy is close, so the auto track changes
void music_set(int i, float v);
float music_get(int i);
const char *music_row(int i);
const char *music_track_name(void);
int music_bar(void);
int music_step(void);
int music_playing(void);
