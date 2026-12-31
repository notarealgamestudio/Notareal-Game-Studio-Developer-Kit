// MS-29: "Phonk House 132" template, cowbell hooks, 808 bass grooves and the vinyl noise bed.
// Built from the GareBear99/Phonk_Producer_Toolkit (template: 132 BPM, F minor, kick 4-on-the-floor, clap on beats 2 and 4,
// 1/8 hats, 808 bass, cowbell lead, FX riser, vinyl texture; structure Intro/Drums/Bass/Cowbell Lead/Drop/Variation/Drop/Outro).
// No audio or MIDI file from the pack is copied: the sounds are this engine's own integer voices (synth.h S_RISER, 808 cowbell
// melody layer, 808 bass) and the note lists below are the pack's public cowbell melodies and bass grooves.
// Pure C, no hardware calls, so the template is host-tested and mirrored byte for byte in ds/kit/nrsigil.js.
#pragma once
#include "msig.h"
#include "synth.h"

#define PHK_HOOKS 3
#define PHK_GROOVES 2
#define PHK_CHAIN_N 8
#define PHK_VINYL_N 4096
#define PHK_ROOT 29                       // F1: the pack's key is F minor

// row order:   kick     clap   snare  chat   ohat   cowbell riser  808 bass
static const uint8_t PHK_SND[8] = { S_KICK808, S_CLAP, S_SNARE, S_CHAT, S_OHAT, S_COWBELL, S_RISER, S_BASS808 };
static const uint8_t PHK_VOL[8] = { 122, 108, 96, 82, 86, 88, 96, 118 };
// chain A A B C C D C E = Intro, Drums, Bass, Cowbell Lead, Drop, Variation, Drop, Outro (the pack's 8-part structure)
static const uint8_t PHK_CHAIN[PHK_CHAIN_N] = { 0, 0, 1, 2, 2, 3, 2, 4 };

// cowbell melodies from MIDI/Cowbell_Melodies/melodies.json, written as 16-step hooks. Notes are melody-layer semitones
// above the C4 base (F=17, G=19, Ab=20, C=24); at P.meloct = 4 they sound F5/G5/Ab5/C6, the F minor pitch set (C phrygian lock).
// Hooks 1 and 2 are straight 8th notes; hook 3 (F Ab G F) adds syncopated 16th pickups on steps 5 and 15.
static const char *const PHK_HOOK_NAME[PHK_HOOKS] = { "F F G Ab", "F G Ab C", "F Ab G F" };
static const uint8_t PHK_HOOK_NOTE[PHK_HOOKS][16] = {
    { 17, 255, 17, 255, 19, 255, 20, 255, 17, 255, 17, 255, 19, 255, 20, 255 },
    { 17, 255, 19, 255, 20, 255, 24, 255, 17, 255, 19, 255, 20, 255, 24, 255 },
    { 17, 255, 20, 255, 255, 19, 255, 255, 17, 255, 17, 255, 20, 255, 19, 17 }
};
// 808 bass grooves from MIDI/Bass_Grooves/grooves.json, played on steps 0, 4, 8, 12 (semitones above P.bassnote: F=0, G=2, Ab=3, C=7)
static const char *const PHK_GROOVE_NAME[PHK_GROOVES] = { "F F F C", "F G Ab F" };
static const int8_t PHK_BASS_NOTE[PHK_GROOVES][4] = { { 0, 0, 0, 7 }, { 0, 2, 3, 0 } };

static void phk_apply_hook(Proj *P, int p, int h)
{
    if (p < 0 || p >= MS_PATS) p = 0;
    if (h < 0 || h >= PHK_HOOKS) h = 0;
    for (int s = 0; s < MS_STEPS; s++) P->mel[p][s] = s < 16 ? PHK_HOOK_NOTE[h][s] : MS_MEL_REST;
}
static void phk_apply_bass(Proj *P, int p, int g)
{
    if (p < 0 || p >= MS_PATS) p = 0;
    if (g < 0 || g >= PHK_GROOVES) g = 0;
    memset(P->pat[p][7], 0, MS_STEPS);
    memset(P->note[p], 0, MS_STEPS);
    static const uint8_t vel[4] = { 118, 108, 108, 112 };
    for (int k = 0; k < 4; k++) { int s = k * 4; P->pat[p][7][s] = vel[k]; P->note[p][s] = (uint8_t)PHK_BASS_NOTE[g][k]; }
}

static void phk_build(Proj *P)
{
    memset(P, 0, sizeof *P);
    memcpy(P->name, "PHONK HOUSE 132", 15);
    P->bpm = 132; P->swing = 0; P->master = 112; P->npat = MS_PATS; P->chainlen = PHK_CHAIN_N;
    memcpy(P->chain, PHK_CHAIN, PHK_CHAIN_N);
    P->songmode = 1; P->bassnote = PHK_ROOT;
    memcpy(P->snd, PHK_SND, 8); memcpy(P->vol, PHK_VOL, 8);
    P->tape = 1; P->bassv = 0xFF; P->kit = 0; P->melv = 0; P->meloct = 4;
    P->vocal_slot = 255; P->vocal_rate_mode = 0; P->vocal_trim_start = 0; P->vocal_trim_end = 600;
    P->vocal_pitch = 0; P->vocal_flags = 0; P->grid_mode = 0; P->grit_mode = 0; P->screwed_speed = 0;
    memset(P->mel, MS_MEL_REST, sizeof P->mel);

    // A (intro) and B/C/D share the toolkit drums: kick on every beat, clap on 2 and 4, 1/8 closed hats, open hat at step 14.
    for (int p = 0; p < 4; p++) {
        P->pat[p][0][0] = 127; P->pat[p][0][4] = 112; P->pat[p][0][8] = 112; P->pat[p][0][12] = 112;
        P->pat[p][1][4] = 112; P->pat[p][1][12] = 112;
        P->pat[p][3][0] = 86; P->pat[p][3][2] = 62; P->pat[p][3][4] = 86; P->pat[p][3][6] = 62;
        P->pat[p][3][8] = 86; P->pat[p][3][10] = 62; P->pat[p][3][12] = 86;
        P->pat[p][4][14] = 88;
    }
    P->pat[1][2][15] = 52;                                        // B (bass): snare ghost before the lead
    // C (cowbell lead / drop) and D (variation): 16th hat pickups, snare ghosts; D adds a snare fill.
    for (int p = 2; p < 4; p++) { P->pat[p][3][3] = 44; P->pat[p][3][11] = 44; P->pat[p][2][7] = 54; P->pat[p][2][15] = 64; }
    P->pat[3][2][13] = 46; P->pat[3][2][14] = 58; P->pat[3][2][15] = 72;
    // E (outro): softer kick and clap, no snare, 1/8 hats and the open hat.
    P->pat[4][0][0] = 127; P->pat[4][0][4] = 108; P->pat[4][0][8] = 112; P->pat[4][0][12] = 108;
    P->pat[4][1][4] = 90; P->pat[4][1][12] = 90;
    P->pat[4][3][0] = 80; P->pat[4][3][2] = 56; P->pat[4][3][4] = 80; P->pat[4][3][6] = 56;
    P->pat[4][3][8] = 80; P->pat[4][3][10] = 56; P->pat[4][3][12] = 80;
    P->pat[4][4][14] = 82;
    // FX riser (row 6): second-half build at step 8 in Bass, Variation and Outro, peaking on the next downbeat.
    P->pat[1][6][8] = 96; P->pat[3][6][8] = 96; P->pat[4][6][8] = 92;
    // 808 bass (row 7): F F F C in B, C and E; F G Ab F in D. E is softer.
    phk_apply_bass(P, 1, 0); phk_apply_bass(P, 2, 0); phk_apply_bass(P, 3, 1); phk_apply_bass(P, 4, 0);
    { static const uint8_t eb[4] = { 112, 102, 102, 106 }; for (int k = 0; k < 4; k++) P->pat[4][7][k * 4] = eb[k]; }
    // Cowbell lead on the melody layer: F F G Ab (C), F G Ab C (D), F Ab G F (E).
    phk_apply_hook(P, 2, 0); phk_apply_hook(P, 3, 1); phk_apply_hook(P, 4, 2);
}

// Vinyl texture: a 4096-sample (0.186 s) 22.05 kHz int8 loop of dark surface hiss with sparse crackle pops and dust ticks.
// It plays on the free studio channel 15 (MIX VINYL toggle) and is mirrored in nrsigil.js S.vinyl() for the WAV export.
static void phk_vinyl_render(int8_t *o)
{
    SyRng r = { 0xC4A7C10u }; int lp = 0;
    for (int i = 0; i < PHK_VINYL_N; i++) {
        int nz = sy_noise(&r);
        lp += (nz - lp) >> 3;
        int v = lp;
        if ((sy_noise(&r) & 1023) < 9) v += sy_noise(&r) / 2;      // crackle pops, about 1 in 114 samples
        if ((sy_noise(&r) & 255) < 3) v += sy_noise(&r) / 4;       // fine dust ticks
        v /= 256;
        if (v > 127) v = 127;
        if (v < -128) v = -128;
        o[i] = (int8_t)v;
    }
}
