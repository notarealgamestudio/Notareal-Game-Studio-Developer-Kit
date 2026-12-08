// Somari Maker - tiny step sequencer: one 32-step melody + bass per theme on two PSG voices (voices 8/9; sfx use 12-15).
#pragma once
#define R_ 100
static const s8 MEL[8][32] = {
    { 0,4,7,12,7,4,7,R_, 5,9,12,17,12,9,12,R_, 7,11,14,19,14,11,14,R_, 12,7,4,7,0,R_,R_,R_ },          // meadow (C major, bouncy)
    { 9,R_,12,R_,16,R_,12,R_, 7,R_,11,R_,14,R_,11,R_, 5,R_,9,R_,12,R_,9,R_, 4,R_,7,R_,11,R_,R_,R_ },   // cavern (A minor, sparse)
    { 7,11,14,19,14,11,14,19, 9,12,16,21,16,12,16,21, 5,9,12,17,12,9,12,17, 7,11,14,19,23,19,14,11 },   // sky (G major arpeggios)
    { 2,R_,2,5,R_,5,9,R_, 2,R_,2,5,R_,5,10,R_, 0,R_,0,3,R_,3,7,R_, 2,R_,5,R_,9,R_,14,R_ },             // fortress (D minor, driving)
    { 0,R_,3,R_,6,R_,3,R_, 0,R_,3,R_,6,R_,9,R_, 1,R_,4,R_,7,R_,4,R_, 0,R_,R_,R_,6,R_,R_,R_ },           // haunt (diminished)
    { 4,R_,7,R_,11,R_,7,R_, 5,R_,9,R_,12,R_,9,R_, 7,R_,11,R_,14,R_,11,R_, 4,R_,7,R_,R_,R_,R_,R_ },     // underwater (calm)
    { 0,4,7,R_,4,7,12,R_, 5,9,12,R_,9,12,17,R_, 7,11,14,R_,11,14,19,R_, 12,R_,7,R_,4,R_,0,R_ },         // menu (cheerful)
    { 0,0,R_,0,3,R_,5,R_, 0,0,R_,0,6,R_,5,R_, 0,0,R_,0,3,R_,5,R_, 7,6,5,3,2,R_,0,R_ },                 // boss
};
static const s8 BASSR[8][4] = { { 0,5,7,0 }, { 9,5,4,9 }, { 7,9,5,7 }, { 2,2,0,2 }, { 0,0,1,0 }, { 4,5,7,4 }, { 0,5,7,0 }, { 0,0,0,3 } };
static const u8 STEPF[8] = { 9, 13, 7, 8, 12, 14, 9, 6 };
static const u8 MDUTY[8] = { 2, 3, 2, 4, 3, 1, 2, 4 };
static int mus_on = 1, mus_track = -1, mus_step, mus_t;
static int note_hz(int semi) { static const u16 NT[12] = { 131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247 }; int o = 0; while (semi < 0) { semi += 12; o--; } while (semi >= 12) { semi -= 12; o++; } int h = NT[semi]; return o >= 0 ? h << o : h >> -o; }
static void mus_set(int tr) { if (tr == mus_track) return; mus_track = tr; mus_step = 31; mus_t = 99; snd_stop(8); snd_stop(9); }
static void mus_off(void) { mus_track = -1; snd_stop(8); snd_stop(9); }
static void mus_tick(void)
{
    if (!mus_on || mus_track < 0) return;
    if (++mus_t >= STEPF[mus_track])
    {
        mus_t = 0; mus_step = (mus_step + 1) & 31; int n = MEL[mus_track][mus_step];
        if (n != R_) snd_psg_ch(8, MDUTY[mus_track], note_hz(n + 12), 34, 40); else snd_stop(8);
        if ((mus_step & 3) == 0) snd_psg_ch(9, 4, note_hz(BASSR[mus_track][mus_step >> 3]), 42, 88); else if ((mus_step & 3) == 2) snd_stop(9);
    }
}
