/* music_ds.h - DS PSG arrangements of the five CS64 songs.
 * It reads the SAME event tables as the N64 mixer (store_songs.h, generated from the N64 compositions), so the
 * bass, lead, harmony and percussion follow the original tunes and tempos. The tones play on the DS PSG channels
 * 8-11 and the drums on the noise channel 14; sound effects use 12-13 (see main.c). */
#pragma once
#include "store_songs.h"

void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_stop(int ch);

static int mus_cur = -1, mus_step, mus_acc, mus_spf_q8;
static int mus_until[4], mus_noise_until;
static int mus_note_count;
static int mus_last_inst;

static int note_hz(int note)
{
    static const float R[12] = { 1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.33484f, 1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f };
    if (note <= 0) return 0;
    int oct = note / 12 - 1; if (oct < 0) oct = 0; if (oct > 7) oct = 7;
    return (int)(16.3516f * R[note % 12] * (float)(1 << oct));
}
/* 0 drums, 1 bass, 2 lead, 3 harmony. Instrument ids follow MINST[] in store_songs.h. */
static int inst_class(int inst)
{
    switch (inst)
    {
    case 2: case 3: case 4: case 5: case 6: case 7:
    case 13: case 14: case 15: case 16: case 17: case 21: case 22: case 23: return 0;
    case 12: case 19: return 1;
    case 0: case 8: case 10: case 18: case 20: return 2;
    default: return 3;              /* tanpura, rhodes, pad */
    }
}
static void mus_stop_all(void)
{
    for (int i = 0; i < 4; i++) { snd_stop(8 + i); mus_until[i] = 0; }
    snd_stop(14); mus_noise_until = 0;
}
static void drum_play(int inst, int vel)
{
    int hz = 600, dur = 2, vol = 45;
    switch (inst)
    {
    case 2: hz = 320; break; case 3: hz = 430; break; case 4: hz = 260; break;
    case 5: hz = 380; break; case 6: hz = 300; break; case 7: hz = 460; break;
    case 13: case 21: hz = 190; dur = 3; vol = 62; break;
    case 14: case 22: hz = 760; dur = 2; vol = 50; break;
    case 15: hz = 2100; dur = 1; vol = 34; break;
    case 16: hz = 1700; dur = 2; vol = 34; break;
    case 17: hz = 1050; dur = 1; vol = 42; break;
    case 23: hz = 1300; dur = 3; vol = 46; break;
    }
    vol = vol * vel / 110; if (vol > 90) vol = 90; if (vol < 8) vol = 8;
    snd_noise_ch(14, hz, vol, 64); mus_noise_until = mus_step + dur;
    mus_note_count++;
}
static void mus_step_events(void)
{
    if (mus_cur < 0) return;
    const SongDef *sg = &SONGS[mus_cur];
    for (int i = 0; i < 4; i++) if (mus_until[i] && mus_step >= mus_until[i]) { snd_stop(8 + i); mus_until[i] = 0; }
    if (mus_noise_until && mus_step >= mus_noise_until) { snd_stop(14); mus_noise_until = 0; }
    for (int i = 0; i < sg->n; i++)
    {   const MEv *e = &sg->ev[i]; if (e->step != mus_step) continue;
        int cl = inst_class(e->inst);
        if (cl == 0) { drum_play(e->inst, e->vel); continue; }
        int hw = -1; for (int k = 0; k < 4; k++) if (!mus_until[k]) { hw = k; break; }
        if (hw < 0) { int best = 0; for (int k = 1; k < 4; k++) if (mus_until[k] < mus_until[best]) best = k; hw = best; }
        int hz = note_hz(e->note); if (hz < 36 || hz > 6000) continue;
        int duty = 2, vol = 40, pan = 64;
        if (cl == 1) { duty = 3; vol = 62; pan = 58; }
        else if (cl == 2) { duty = e->inst == 8 ? 1 : e->inst == 0 ? 4 : 2; vol = 44; pan = 68; }
        else { duty = 1; vol = 28; pan = 60; }
        int dur = e->len; if (dur < 1) dur = 1; if (dur > 16) dur = 16;
        vol = vol * e->vel / 100 + 8; if (vol > 110) vol = 110; if (vol < 10) vol = 10;
        snd_psg_ch(8 + hw, duty, hz, vol, pan);
        mus_until[hw] = mus_step + dur;
        mus_note_count++; mus_last_inst = e->inst;
    }
}
static void mus_set(int id)
{
    if (id < 0 || id >= NSONGS) id = 0;
    if (id == mus_cur) return;
    mus_stop_all(); mus_cur = id; mus_step = 0; mus_acc = 0;
    float f = 900.0f / (float)SONGS[id].bpm;      /* frames (1/60 s) per 16th step */
    mus_spf_q8 = (int)(f * 256.0f + 0.5f); if (mus_spf_q8 < 1) mus_spf_q8 = 1;
    mus_step_events();
}
static void mus_tick(int vbls)
{
    if (mus_cur < 0) return;
    mus_acc += vbls * 256;
    int guard = 0;
    while (mus_acc >= mus_spf_q8 && guard++ < 8)
    {   mus_acc -= mus_spf_q8; mus_step++;
        if (mus_step >= SONGS[mus_cur].steps) mus_step = 0;
        mus_step_events();
    }
}
