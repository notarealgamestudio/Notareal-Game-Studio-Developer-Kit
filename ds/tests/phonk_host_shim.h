// Host shim for compiling ds/engine/northmemphis/source/phonk.c outside the DS (see ds/tests/phonk_render.c).
// The engine source switches to this header with -DPHONK_HOST; the renderer implements the sound calls with a
// small 16-channel software mixer so the real engine code (bank, tape pass, sequencer, slides, echoes) runs
// on the host and writes a WAV preview.
#pragma once
#include <stdint.h>
#include <stddef.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t s32;
#define DC_FlushRange(a, b) ((void)0)
void snd_sample_ch(int ch, const void *data, u32 bytes, int fmt, int hz, int vol, int pan, int loop);
void snd_stop(int ch);
void snd_pitch(int ch, int hz);
void snd_vol(int ch, int vol);
void snd_master(int vol);
void studio_boot(void);
const int8_t *studio_key(int i);
int studio_note_hz(int midi);
void studio_radio_start(void);
void studio_radio_stop(void);
void studio_radio_tick(void);
