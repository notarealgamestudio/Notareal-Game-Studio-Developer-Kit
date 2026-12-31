// MEMPHIS SIGIL: NORTH MEMPHIS - the phonk soundtrack of the block (phonk.c).
// The world used to play the wrestling game's house tunes. It now plays 90s Memphis phonk built from the same
// 808 instrument bank as the Crypt Studio (synth.h: 808 kick, snare, clap, closed and open hats, cowbell, rim,
// 808 bass; keys.h: Crypt Keys voices), rendered once for the street through a tape pass (drive, soft-clip knee,
// warm roll-off, 12-bit grit) and shared out of phonk_bank.h as 32-bar songs.
//
// What makes it phonk and not a hip-hop loop: 138-156 BPM with the snare and clap on step 8 of 16 (half-time
// feel), a pitched 808 cowbell hook in a minor key with a tape slapback, fast closed-hat rolls on selected
// steps (8th, triplet, 32nd and 64th bursts), long 808 bass notes that slide (pitch glide) into the next note,
// a dark Crypt Keys hook (detuned minor piano, detuned bells, haunted organ, cracked vinyl keys) on channel 8,
// a low choir or fog pad in the breaks and a tape-hiss bed. Each district has its own key, tempo, dirtier snare
// pitch, cowbell riff and piano/bell riff. A song is 16 two-bar blocks (32 bars): intro, hook A, verse, hook B,
// break, build and fill; a different riff and key per district.
//
// Mix: channels 0-6 drums, 7 the 808 bass, 8 the Crypt Keys hook, 9 the pitched 808 cowbell, 10 the cowbell
// slapback, 15 tape hiss. Channels 11-14 stay free for the game's sound effects (snd.c).
//
// The radio in the START menu swaps the district track for the track the player made in the Crypt Studio
// (studio.c keeps it in P), so the music the player builds is the music the street plays.
//
// On the host, build with -DPHONK_HOST and include ds/tests/phonk_host_shim.h (see ds/tests/phonk_render.c):
// the same bank, tape pass and sequencer then render to a WAV file without the DS.
#ifdef PHONK_HOST
#include "phonk_host_shim.h"
#else
#include "icw.h"
#endif
#include <string.h>
#include "synth.h"
#include "phonk_bank.h"

static PhBank BK;
static int pbooted;
static int8_t pwav[80000] __attribute__((aligned(32)));      // tape-coloured phonk drum and bass bank
static int8_t pkey[20][128] __attribute__((aligned(32)));    // tape-coloured Crypt Keys cycles for the hook
static int pwoff[SY_N];
static const uint8_t ROW_SND[8] = { S_KICK808, S_SNARE, S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_RIM, S_BASS808 };
static const uint8_t ROWPAN[8] = { 64, 64, 78, 42, 88, 100, 30, 64 };
static const uint8_t ROWMUL[8] = { 44, 66, 56, 36, 42, 38, 36, 0 };   // per-row level trim out of 100 (snare/clap punch through)
#define BASSMUL 46
#define COWVOL 78                 // the pitched 808 cowbell is the lead voice
#define ECHOVOL1 28
#define ECHOVOL2 18
#define HISSVOL 22

// tape hiss / dub-cassette bed: rendered once on the ARM9 (2048-sample loop), played on channel 15
#define HISS_N 2048
static int8_t hiss[HISS_N] __attribute__((aligned(32)));

static const PhSong *cur;
static int on, want = -1, radio;      // want: the track the place asked for; radio: play the player's own track (P)
static int step, acc;
static int bass_idle = 1000, bass_prev_hz;
static int slide_from, slide_to, slide_n;
static int khold_left, kwob_t, kwob_base;      // keys note hold and the tape-wobble pitch LFO
static int roll_left, roll_acc, roll_gap, roll_vel;
static int ech_t[2], ech_hz[2];

static void hiss_boot(void)
{
    SyRng r = { 0x9A9E5EEDu }; int lp = 0;
    for (int i = 0; i < HISS_N; i++) {
        int nz = sy_noise(&r);                         // full-scale white noise
        lp += (nz - lp) >> 2;                          // warm rolled-off hiss
        int v = lp / 4;
        if ((sy_noise(&r) & 255) < 3) v += sy_noise(&r) / 5;   // sparse tape crackle
        v >>= 8;
        if (v > 127) v = 127;
        if (v < -128) v = -128;
        hiss[i] = (int8_t)v;
    }
    DC_FlushRange(hiss, sizeof hiss);
}

// the phonk tape pass: drive into the tape, soft-clip knee, warm roll-off and 12-bit grit on every drum and
// the 808 bass (the same idea as the studio tape deck, but fixed so the street keeps its own sound)
static void ptone(int8_t *d, int n)
{
    int y = 0;
    for (int k = 0; k < n; k++) {
        int v = d[k] * 21 / 16;
        if (v > 98) v = 98 + (v - 98) / 3; else if (v < -98) v = -98 + (v + 98) / 3;
        y += ((v - y) * 204) >> 8;
        v = y & ~1;
        d[k] = (int8_t)(v > 127 ? 127 : v < -128 ? -128 : v);
    }
}

// the same tape character for the looped Crypt Keys cycles: 2 passes over the 128-sample cycle so the filter
// and the drive settle before the samples that get played
static void ptone_cycle(int8_t *dst, const int8_t *src, int n)
{
    int y = 0;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < n; i++) {
            int v = src[i] * 19 / 16;
            if (v > 86) v = 86 + (v - 86) / 3; else if (v < -86) v = -86 + (v + 86) / 3;
            y += ((v - y) * 226) >> 8;              // gentle top roll-off, keeps the tines and the piano attack
            if (pass) { int o = y & ~1; dst[i] = (int8_t)(o > 127 ? 127 : o < -128 ? -128 : o); }
        }
}

static void pboot(void)
{
    if (pbooted) return;
    pbooted = 1;
    studio_boot();                                      // Crypt Keys bank and studio samples ready (idempotent)
    phonk_bank_build(&BK);
    int off = 0;
    for (int i = 0; i < S_RISER; i++) {              // MS-29: the block bank keeps the 12 drum/bass sounds; S_RISER is a studio FX
        pwoff[i] = off;
        int n = sy_render(i, pwav + off);
        ptone(pwav + off, n);
        off += (n + 3) & ~3;
    }
    for (int v = 0; v < 20; v++) ptone_cycle(pkey[v], studio_key(v), 128);
    DC_FlushRange(pwav, sizeof pwav);
    DC_FlushRange(pkey, sizeof pkey);
    hiss_boot();
}

static void drum_fire(int row, int vel)
{
    int id = ROW_SND[row];
    if (row == 3) snd_stop(4);                          // closed hat chokes the open hat
    int hz = SY_HZ;
    if (row == 1 && cur && cur->snr) {                  // pitched-down snare: dirtier and longer, like a dubbed tape
        hz = sy_rate(cur->snr);
        if (hz < 6000) hz = 6000;
    }
    snd_sample_ch(row, pwav + pwoff[id], (u32)(SY_LEN[id] & ~3), 0, hz, vel * ROWMUL[row] / 100, ROWPAN[row], 0);
}

static void song_stop(void)
{
    on = 0; cur = 0; slide_n = 0; khold_left = 0; kwob_t = 0; roll_left = 0;
    bass_idle = 1000; bass_prev_hz = 0; ech_t[0] = ech_t[1] = 0;
    for (int c = 0; c < 16; c++) snd_stop(c);
}

static void song_step(int need)
{
    const PhBlk *b = &cur->blk[(step >> 5) & (PH_BARS - 1)];
    int i = step & (PH_STEPS - 1);
    if (b->drum != PH_REST) {
        int d = b->drum;
        for (int r = 0; r < 7; r++) { int v = BK.dvel[d][r][i]; if (v) drum_fire(r, v); }
        int rl = BK.droll[d][i];
        if (rl) {                                       // fast closed-hat roll inside this step
            roll_left = rl; roll_acc = 0; roll_gap = need / (rl + 1); if (roll_gap < 1) roll_gap = 1;
            int hv = BK.dvel[d][3][i] ? BK.dvel[d][3][i] : 74;
            roll_vel = hv * ROWMUL[3] / 100;
        }
    }
    if (b->bass != PH_REST) {
        int v = BK.bvel[b->bass][i];
        if (v) {
            int hz = sy_rate(BK.bnote[b->bass][i] + cur->trans);
            v = v * BASSMUL / 100;
            if (BK.bslide[b->bass][i] && bass_idle < 44) {          // 808 slide: glide from the last note pitch
                slide_from = bass_prev_hz ? bass_prev_hz : hz;
                slide_to = hz; slide_n = 5;
                snd_sample_ch(7, pwav + pwoff[S_BASS808], SY_LEN[S_BASS808] & ~3, 0, slide_from, v, ROWPAN[7], 0);
            } else {
                slide_n = 0;
                snd_sample_ch(7, pwav + pwoff[S_BASS808], SY_LEN[S_BASS808] & ~3, 0, hz, v, ROWPAN[7], 0);
            }
            bass_prev_hz = hz; bass_idle = 0;
        }
    }
    if (b->cow != PH_REST) {
        int n = BK.cnote[b->cow][i];
        if (n != PH_REST) {                             // pitched 808 cowbell hook, one octave down (the fat 808 register) with a tape slapback on ch 10
            int hz = sy_rate(n - 12 + cur->trans);
            if (hz < 220) hz = 220;
            snd_sample_ch(9, pwav + pwoff[S_COWBELL], SY_LEN[S_COWBELL] & ~3, 0, hz, COWVOL, 74, 0);
            ech_hz[0] = ech_hz[1] = hz; ech_t[0] = 4; ech_t[1] = 8;
        }
    }
    if (b->key != PH_REST) {
        int n = BK.knote[b->key][i];
        if (n != PH_REST) {                             // dark Crypt Keys hook on channel 8, held with a tape wobble
            int midi = 48 + n + cur->trans;
            kwob_base = studio_note_hz(midi); kwob_t = 0;
            snd_sample_ch(8, pkey[BK.kvoice[b->key]], 128, 0, kwob_base, BK.kvol[b->key], 64, 1);
            khold_left = BK.khold[b->key];
        }
    }
}

static void song_tick(void)
{
    if (bass_idle < 1000) bass_idle++;
    if (slide_n > 0) {                                  // move the 808 pitch along the glide
        slide_n--;
        int hz = slide_from + (slide_to - slide_from) * (5 - slide_n) / 5;
        snd_pitch(7, hz);
    }
    if (khold_left > 0) {
        if (--khold_left == 0) snd_stop(8);
        else if ((khold_left & 1) == 0) {               // worn-tape wobble: triangle pitch LFO about +-1.5%
            kwob_t += 2;
            int wob = (kwob_t & 31) - 16;
            snd_pitch(8, kwob_base + kwob_base * wob / 1050);
        }
    }
    for (int e = 0; e < 2; e++)
        if (ech_t[e] > 0 && --ech_t[e] == 0)
            snd_sample_ch(10, pwav + pwoff[S_COWBELL], SY_LEN[S_COWBELL] & ~3, 0, ech_hz[e], e ? ECHOVOL2 : ECHOVOL1, e ? 92 : 46, 0);
    if (!on || !cur) return;
    if (roll_left > 0) {
        roll_acc += cur->bpm;
        while (roll_left > 0 && roll_acc >= roll_gap) { roll_acc -= roll_gap; drum_fire(3, roll_vel * 3 / 4); roll_left--; }
    }
    acc += cur->bpm;
    int sw = cur->swing * 900 / 24;                     // straight grid swing, same maths as the studio
    int need = 900 + ((step & 1) ? -sw : sw);
    if (acc < need) return;
    acc -= need;
    step = (step + 1) & (PH_BARS * PH_STEPS - 1);
    song_step(need);
}

static void song_start(int which)
{
    if (which < 0) which = 0;
    which %= PH_NSONG;
    if (on && cur == &PH_SONGS[which]) return;          // the same track keeps playing
    pboot();
    song_stop();
    cur = &PH_SONGS[which]; on = 1; step = PH_BARS * PH_STEPS - 1; acc = 899;
    snd_sample_ch(15, hiss, HISS_N, 0, SY_HZ, HISSVOL, 64, 1);     // tape hiss bed
}

// ---------------------------------------------------------------- the world music API (world.c, icw.h)
// bgm_start(which): 0 title, 1..4 the four districts (DIST[].bgm). With the radio on the player's Crypt
// Studio track plays instead and the place track waits until the radio is switched off.
void bgm_start(int which)
{
    if (which < 0) which = 0;
    which %= PH_NSONG;
    want = which;
    if (radio) { studio_radio_start(); return; }
    song_start(which);
}
void bgm_stop(void)
{
    want = -1;
    if (on) song_stop();
    if (radio) studio_radio_stop();
}
int bgm_now(void)
{
    if (radio) return 100;
    return on && cur ? (int)(cur - PH_SONGS) : -1;
}
// called every frame from sfx_tick (input_scan)
void phonk_tick(void)
{
    if (radio) { studio_radio_tick(); return; }
    song_tick();
}
// the radio in the START menu: your Crypt Studio track on the street and in the pickup
void phonk_radio(int to)
{
    to = to ? 1 : 0;
    if (to == radio) return;
    radio = to;
    if (radio) {
        if (on) song_stop();
        if (!want) want = 1;
        studio_radio_start();
    } else {
        studio_radio_stop();
        if (want >= 0) song_start(want);
    }
}
int phonk_radio_on(void) { return radio; }
