# Audio standard for Notareal DS games (WP-7.3, first part)

Written from what broke and what worked. Everything here was checked by spectrum analysis of the emulator's audio, **never by ear**.

## Channels (DS)
- Hardware channels 0-7: sampled sounds. 8-13: PSG square waves (music voices). 14-15: noise (ambience, drums).
- The ARM7 mailbox accepts PSG commands only on 8-13 and noise only on 14-15. A command to another channel is silently ignored (this made the old Moonlight blip mute).
- A PSG channel plays an 8-step wave, so the pitch is the sample rate divided by 8: program notes as `snd_t(hz * 8)`. Forgetting the factor puts every tune three octaves low.
- MB_VOL re-levels a running channel (use it for fades and ambience swells).

## Budget per scene
- Music: up to 3 PSG voices (melody, bass, pad) on 8-10. Effects: 11-13 and the sample channels. Ambience: noise 15 at low volume.
- Keep ambience quiet: volume under a third of the music's, so the music never has to fight it.

## Per scene
Every showpiece game gives each scene its own music: title, menu, play, results/credits. Silence is a decision, not a gap.

## Verifying without ears
`SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=/tmp/a.raw` while the emulator runs; read the raw s16 stereo stream (32768 Hz) and take an FFT. Check the pitches match the tune and nothing clips.

## Owner audio import
Not built. Planned path: import a WAV or MIDI through the kit's audio import, convert to the sample channels or a PSG note table, and mark the scene "owner audio, not heard by ear".
