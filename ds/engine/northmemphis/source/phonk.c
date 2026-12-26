// MEMPHIS SIGIL: NORTH MEMPHIS - the soundtrack of the block (phonk.c).
// The world used to play the wrestling game's house tunes. It now plays Memphis phonk made out of the SAME
// instrument bank as the Crypt Studio: the 808 kick, snare, hats and cowbell (synth.h), the 808 bass and the
// twelve Crypt Keys voices (keys.h), rendered once by studio.c and shared with it. One track for the title,
// one for each of the four North Memphis districts.
//
// The radio in the START menu swaps the district track for the track the player made in the Crypt Studio
// (studio.c keeps it in P), so the music the player builds is the music the street and the car play.
#include "icw.h"
#include <string.h>
#include "synth.h"

#define PS 16
#define PR 255
typedef struct {
    const char *name;
    uint16_t bpm;
    uint8_t swing, kit, melv, meloct, bassdec;   // bassdec: frames the 808 bass holds (short/mid/long)
    uint8_t hit[8][PS];                          // velocities; row 7 fires the 808 bass, rows 0-6 come from the kit
    int8_t bn[PS];                               // 808 bass note, semitones from the root
    uint8_t mel[PS];                             // melody note 0..24 above meloct, or PR = rest
} Phonk;

static const uint8_t ROWPAN[8] = { 64, 64, 80, 40, 90, 100, 30, 64 };

// The five tracks. Each is a 16-step bar at phonk tempo (68-96 BPM) with swing, syncopated 808 kick and long
// 808 bass, a dark minor Crypt Keys phrase and a cowbell hook where the kit has one.
static const Phonk SONGS[] = {
    {   // 0 - title and fallback: NORTH MEMPHIS
        "NORTH MEMPHIS", 86, 3, 0, 2, 4, 21,
        { { 127,0,0,96,0,0,0,104,0,0,118,0,0,0,90,0 },       /* 808 kick */
          { 0,0,0,0,104,0,0,0,0,0,0,0,118,0,0,0 },           /* snare */
          { 0,0,0,0,0,0,0,0,0,0,0,0,70,0,0,0 },              /* clap */
          { 40,28,40,28,40,28,40,28,40,28,40,28,40,28,40,28 }, /* closed hat */
          { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,80,0 },              /* open hat */
          { 0,0,0,0,0,0,84,0,0,0,0,90,0,0,0,0 },             /* cowbell */
          { 0,0,0,0,0,0,0,0,0,70,0,0,0,0,0,0 } },            /* rim */
        { 0,0,0,0, 0,0,0,7, 0,0,5,0, 0,0,3,0 },
        { 12,PR,PR,15, PR,19,PR,PR, 17,PR,PR,12, PR,PR,19,PR }
    },
    {   // 1 - SMOKEY CITY (Jackson and Chelsea, the Crypt Studio block)
        "SMOKEY CITY", 78, 4, 0, 5, 4, 21,
        { { 127,0,80,0,0,0,110,0,118,0,0,100,0,0,90,0 },
          { 0,0,0,0,90,0,0,0,0,0,0,0,118,0,0,45 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,84,0,0,0 },
          { 34,20,62,20,62,20,34,20,34,20,62,20,62,20,34,20 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,86 },
          { 0,0,0,88,0,0,0,80,0,0,92,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,0,66,0,0 } },
        { 0,0,0,0, 0,0,0,0, 5,0,0,7, 0,0,3,0 },
        { PR,12,PR,PR, 15,PR,PR,12, PR,PR,19,PR, 17,PR,PR,PR }
    },
    {   // 2 - FRAYSER (motels and the tape room, cassette kit)
        "FRAYSER", 84, 2, 1, 8, 4, 14,
        { { 127,0,0,0,100,0,0,92,0,0,118,0,0,88,0,0 },
          { 0,0,0,0,118,0,0,0,0,0,0,0,108,0,0,50 },
          { 0,0,0,0,70,0,0,0,0,0,0,0,0,0,0,0 },
          { 30,50,30,50,30,50,30,50,30,50,30,50,30,50,30,50 },
          { 0,0,0,0,0,0,76,0,0,0,0,0,0,0,84,0 },
          { 0,0,0,0,0,0,0,72,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,70,0,0,0,0,0,0 } },
        { 0,0,0,0, 0,0,0,3, 0,0,5,0, 0,0,0,0 },
        { 19,PR,PR,17, PR,15,PR,PR, 12,PR,PR,15, PR,17,PR,PR }
    },
    {   // 3 - RALEIGH (Austin Peay Highway, the northside kit)
        "RALEIGH", 94, 3, 2, 4, 4, 22,
        { { 127,0,0,96,0,0,118,0,0,0,104,0,112,0,0,0 },
          { 0,0,0,0,112,0,0,0,0,0,0,0,120,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,76,0,0,0 },
          { 36,26,36,26,36,26,36,26,36,26,36,26,36,26,36,26 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,80,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,86,0,0,0,0,80,0,0,0,92,0,0,0,70 } },
        { 0,0,0,0, 0,0,7,0, 0,0,5,0, 0,0,0,0 },
        { 12,PR,15,PR, PR,17,PR,19, PR,PR,15,PR, 12,PR,PR,PR }
    },
    {   // 4 - HYDE PARK (the river end, slow and deep)
        "HYDE PARK", 70, 5, 3, 6, 5, 22,
        { { 127,0,0,0,0,0,0,0,112,0,0,86,0,0,70,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,104,0,0,0 },
          { 0,0,0,0,56,0,0,0,0,0,0,0,72,0,0,0 },
          { 24,18,52,18,52,18,24,18,24,18,52,18,52,18,24,18 },
          { 0,0,0,0,0,0,70,0,0,0,0,0,0,0,64,0 },
          { 0,0,78,0,0,0,0,0,0,0,84,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } },
        { 0,0,0,0, 0,0,0,0, 3,0,0,5, 0,0,0,0 },
        { 24,PR,PR,PR, 22,PR,PR,19, PR,PR,PR,17, PR,19,PR,PR }
    },
};
#define PHONK_N ((int)(sizeof SONGS / sizeof SONGS[0]))

static const Phonk *cur;
static int on, step, acc, bass_t, mel_t;
static int want = -1, radio;      // want: the track the place asked for; radio: play the player's own track (P)

static void song_stop(void)
{
    on = 0; cur = NULL; bass_t = 0; mel_t = 0;
    for (int c = 0; c < 15; c++) snd_stop(c);
}

static void song_hit(int row, int vel, int semis)
{
    int len; const int8_t *d;
    if (row == 7) {                                            // the 808 bass: the same sample the studio row 7 uses
        int hz = sy_rate(semis);
        d = studio_drum(S_BASS808, &len);
        snd_sample_ch(7, d, (u32)len, 0, hz, vel, ROWPAN[7], 0);
        bass_t = cur->bassdec;
        return;
    }
    int s = studio_kit_snd(cur->kit)[row];
    d = studio_drum(s, &len);
    snd_sample_ch(row, d, (u32)len, 0, sy_rate(0), vel, ROWPAN[row], 0);
    if (row == 3) snd_stop(4);                                 // closed hat chokes the open hat
}

static void song_step(void)
{
    for (int r = 0; r < 8; r++) {
        int v = cur->hit[r][step];
        if (!v) continue;
        if (r == 7) v = v * 115 / 127;                         // leave headroom for the melody and the SFX
        song_hit(r, v, r == 7 ? cur->bn[step] : 0);
    }
    int m = cur->mel[step];
    if (m != PR) {                                             // Crypt Keys voice, looped until mel_t runs out
        int midi = 12 * (cur->meloct + 1) + m;
        snd_sample_ch(9, studio_key(cur->melv), 128, 0, studio_note_hz(midi), 100, 74, 1);
        mel_t = 18;
    }
}

static void song_start(int which)
{
    if (which < 0) which = 0;
    which %= PHONK_N;
    if (on && cur == &SONGS[which]) return;                    // the same track keeps playing
    song_stop();
    cur = &SONGS[which]; on = 1; step = 15; acc = 899;
}

static void song_tick(void)
{
    if (bass_t > 0 && --bass_t == 0) snd_stop(7);
    if (mel_t > 0 && --mel_t == 0) snd_stop(9);
    if (!on || !cur) return;
    acc += cur->bpm;
    int sw = cur->swing * 900 / 24;                            // straight grid swing, same maths as the studio
    int need = 900 + ((step & 1) ? -sw : sw);
    if (acc < need) return;
    acc -= need;
    step = (step + 1) & 15;
    song_step();
}

// ---------------------------------------------------------------- the world music API (world.c, icw.h)
// bgm_start(which): 0 title, 1..4 the four districts (DIST[].bgm). With the radio on the player's Crypt
// Studio track plays instead and the place track waits until the radio is switched off.
void bgm_start(int which)
{
    if (which < 0) which = 0;
    which %= PHONK_N;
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
    return on && cur ? (int)(cur - SONGS) : -1;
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
