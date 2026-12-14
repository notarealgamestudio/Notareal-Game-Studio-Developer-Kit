// ARM9 side of the sound link to the custom ARM7 (shared/mailbox.h). Every call posts one command into the ring and
// returns at once; the ARM7 polls the ring and writes the DS sound registers. Channels 8-13 are PSG, 14 is noise.
#pragma once

void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_vol(int ch, int vol);
void snd_stop(int ch);
void snd_master(int vol);
int  snd_posts(void);          // commands posted so far, for the panel
