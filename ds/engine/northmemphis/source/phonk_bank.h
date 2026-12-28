// MEMPHIS SIGIL: NORTH MEMPHIS - the phonk pattern bank (phonk_bank.h).
// Pure data + a small builder, no hardware calls, so ds/tests/test_phonk_c.c can check it on the host and
// ds/tests/phonk_render.c can render it without the DS.
//
// Memphis phonk shape used here: 138-156 BPM with a half-time backbeat (snare + clap on step 8 of each 16), so
// the loop feels slow and heavy under fast hats. Eight drum patterns, seven 808 bass lines with slides, eight
// pitched 808 cowbell hooks, eight Crypt Keys hooks (dark minor piano, detuned bells, haunted organ, vinyl keys,
// fog pad, chapel choir). Every song is 16 blocks of 2 bars (32 bars) built from those banks: intro, hook A,
// verse, hook B, break, build and fill. Each district has its own key, tempo, snare pitch, cowbell riff and
// piano/bell riff.
//
// Drum rows: 0 kick, 1 snare, 2 clap, 3 closed hat, 4 open hat, 5 cowbell stab, 6 rim. Row 7 is the 808 bass
// (bass bank). Notes: bass is semitones above A1; cowbell is semitones above C4; keys is semitones above C3.
#pragma once
#include <stdint.h>
#include <string.h>

#define PH_STEPS 32                       // steps per block: two 16-step bars
#define PH_BARS 16                        // blocks per song: 32 bars
#define PH_REST 255                       // no pattern / rest in the cowbell and keys banks
#define PH_NDRUM 8
#define PH_NBASS 7
#define PH_NCOW 8
#define PH_NKEYS 8
#define PH_NSONG 5

typedef struct { uint8_t drum, bass, cow, key; } PhBlk;
typedef struct {
    const char *name;
    uint16_t bpm;                         // 138..156, half-time feel
    uint8_t swing;                        // 96 PPQ ticks of swing on the odd 16ths
    int8_t trans;                         // transpose in semitones for bass, cowbell and keys together
    int8_t snr;                           // snare pitch in semitones below the clean sample (-5..0 = dirtier, longer)
    PhBlk blk[PH_BARS];
} PhSong;

typedef struct {
    uint8_t dvel[PH_NDRUM][8][PH_STEPS];  // drum velocities, rows 0..6 used (row 7 is the bass bank)
    uint8_t droll[PH_NDRUM][PH_STEPS];    // hat roll on a step: 0 none, 1 one extra, 2 two extra, 3 three extra, 4 four extra
    uint8_t bvel[PH_NBASS][PH_STEPS];
    uint8_t bslide[PH_NBASS][PH_STEPS];   // 1 = 808 slide from the previous note pitch into this note
    int8_t bnote[PH_NBASS][PH_STEPS];
    uint8_t cnote[PH_NCOW][PH_STEPS];     // cowbell melody, PH_REST = rest
    uint8_t knote[PH_NKEYS][PH_STEPS];    // Crypt Keys melody, PH_REST = rest
    uint8_t kvoice[PH_NKEYS];             // Crypt Keys voice per hook (0 MINOR PIANO .. 11 FUNK CLAV)
    uint8_t kvol[PH_NKEYS];               // channel level 0..127 per hook
    uint8_t khold[PH_NKEYS];              // frames each note rings before the channel is stopped
} PhBank;

#define PH_ST(a) (a), (int)(sizeof(a) / sizeof((a)[0]))

// pattern bank indices used by the songs
enum { PH_D_INTRO, PH_D_HOOK, PH_D_HOOK2, PH_D_VERSE, PH_D_BREAK, PH_D_FILL, PH_D_SPARSE, PH_D_BUILD };  // drums
enum { PH_BA_HOOK, PH_BA_HOOK2, PH_BA_VERSE, PH_BA_BREAK, PH_BA_DRIVE, PH_BA_SLIDE, PH_BA_STOMP };     // 808 bass
enum { PH_CN_HOOK, PH_CN_HOOK2, PH_CN_VERSE, PH_CN_BELLS, PH_CN_SMOKE, PH_CN_FRAY, PH_CN_RALEIGH, PH_CN_HYDE };
enum { PH_K_PAD, PH_K_PIANO_A, PH_K_PIANO_B, PH_K_BELLS_A, PH_K_BELLS_B, PH_K_ORGAN, PH_K_VINYL, PH_K_CHOIR };

// ---------------------------------------------------------------- drum step lists {step, velocity}
static const uint8_t PH_NONE[][2] = { { 0, 0 } };
static const uint8_t PH_DK_HOOK[][2]  = { {0,120},{6,104},{11,88},{14,74},{16,120},{22,104},{26,88},{30,74} };
static const uint8_t PH_DS_HOOK[][2]  = { {8,116},{15,44},{24,116} };
static const uint8_t PH_DC_HOOK[][2]  = { {8,96},{24,100} };
static const uint8_t PH_DO_HOOK[][2]  = { {14,84},{30,88} };
static const uint8_t PH_DB_HOOK[][2]  = { {4,86},{12,88},{20,86},{28,96} };
static const uint8_t PH_DR_HOOK[][2]  = { {11,70},{15,58},{27,70},{31,62} };
static const uint8_t PH_DL_HOOK[][2]  = { {7,1},{15,1},{23,2},{30,3} };

static const uint8_t PH_DK_HOOK2[][2] = { {0,120},{3,88},{6,104},{11,96},{14,76},{16,120},{19,88},{22,104},{26,96},{30,112} };
static const uint8_t PH_DS_HOOK2[][2] = { {8,116},{15,46},{24,116},{31,62} };
static const uint8_t PH_DC_HOOK2[][2] = { {8,96},{24,100} };
static const uint8_t PH_DO_HOOK2[][2] = { {6,78},{14,86},{22,78},{30,88} };
static const uint8_t PH_DB_HOOK2[][2] = { {2,72},{6,94},{10,72},{14,86},{18,72},{22,94},{26,72},{30,86} };
static const uint8_t PH_DR_HOOK2[][2] = { {11,66},{15,58},{27,66},{31,60} };
static const uint8_t PH_DL_HOOK2[][2] = { {7,2},{15,1},{23,3},{31,3} };

static const uint8_t PH_DK_VERSE[][2] = { {0,120},{8,92},{11,84},{16,120},{24,92},{27,84} };
static const uint8_t PH_DS_VERSE[][2] = { {7,40},{8,112},{23,42},{24,112} };
static const uint8_t PH_DC_VERSE[][2] = { {8,84},{24,88} };
static const uint8_t PH_DO_VERSE[][2] = { {14,76},{30,80} };
static const uint8_t PH_DR_VERSE[][2] = { {4,62},{12,62},{20,62},{28,62} };
static const uint8_t PH_DL_VERSE[][2] = { {15,1},{31,2} };

static const uint8_t PH_DK_BREAK[][2] = { {0,120},{10,92},{16,120},{26,100} };
static const uint8_t PH_DS_BREAK[][2] = { {24,106} };
static const uint8_t PH_DR_BREAK[][2] = { {6,70},{14,70},{22,70},{30,78} };
static const uint8_t PH_DL_BREAK[][2] = { {14,2},{30,3} };

static const uint8_t PH_DK_INTRO[][2] = { {0,118},{16,118} };
static const uint8_t PH_DS_INTRO[][2] = { {24,104} };
static const uint8_t PH_DO_INTRO[][2] = { {14,72},{30,82} };
static const uint8_t PH_DR_INTRO[][2] = { {8,70},{22,70} };
static const uint8_t PH_DL_INTRO[][2] = { {31,4} };

static const uint8_t PH_DK_FILL[][2]  = { {0,120},{6,104},{12,96},{16,120},{22,104},{26,100} };
static const uint8_t PH_DS_FILL[][2]  = { {8,112},{20,82},{22,86},{24,116} };
static const uint8_t PH_DC_FILL[][2]  = { {8,90},{24,100} };
static const uint8_t PH_DO_FILL[][2]  = { {14,86},{30,94} };
static const uint8_t PH_DL_FILL[][2]  = { {14,2},{20,1},{22,2},{28,3},{30,4} };

// breakdown groove: kick and rim only, 8th hats, no backbeat snare
static const uint8_t PH_DK_SPARSE[][2] = { {0,112},{10,92},{16,112},{26,96} };
static const uint8_t PH_DR_SPARSE[][2] = { {4,66},{12,66},{20,66},{28,72} };
static const uint8_t PH_DL_SPARSE[][2] = { {15,2},{31,3} };

// build: backbeat snare with ghost hits and a rising hat roll into the drop
static const uint8_t PH_DK_BUILD[][2] = { {0,120},{8,100},{16,120},{24,104} };
static const uint8_t PH_DS_BUILD[][2] = { {8,100},{24,112},{28,70},{30,84} };
static const uint8_t PH_DC_BUILD[][2] = { {8,86},{24,100} };
static const uint8_t PH_DO_BUILD[][2] = { {6,76},{14,86},{22,82},{30,90} };
static const uint8_t PH_DR_BUILD[][2] = { {4,60},{12,64} };
static const uint8_t PH_DL_BUILD[][2] = { {15,2},{19,2},{23,3},{27,3},{30,4} };

// ---------------------------------------------------------------- 808 bass step lists {step, semitones above A1, slide}
static const uint8_t PH_BS_HOOK[][3] = {
    {0,0,0},{6,0,0},{10,3,1},{14,0,0},
    {16,0,0},{22,0,0},{26,5,1},{28,3,1},{30,0,1} };
static const uint8_t PH_BS_HOOK2[][3] = {
    {0,0,0},{4,0,0},{7,3,1},{10,5,1},{12,3,1},{14,0,0},
    {16,0,0},{20,0,0},{23,3,1},{26,7,1},{28,5,1},{30,3,1} };
static const uint8_t PH_BS_VERSE[][3] = {
    {0,0,0},{8,0,0},{11,3,1},{14,0,0},
    {16,0,0},{24,0,0},{27,5,1},{30,3,1} };
static const uint8_t PH_BS_BREAK[][3] = {
    {0,0,0},{12,3,1},{16,0,0},{24,0,0},{26,5,1},{30,0,1} };
static const uint8_t PH_BS_DRIVE[][3] = {
    {0,0,0},{2,0,0},{4,3,1},{6,0,0},{8,0,0},{10,5,1},{12,3,1},{14,0,0},
    {16,0,0},{18,0,0},{20,3,1},{22,0,0},{24,0,0},{26,7,1},{28,5,1},{30,3,1} };
static const uint8_t PH_BS_SLIDE[][3] = {
    {0,0,0},{6,0,0},{9,3,1},{12,5,1},{14,3,1},
    {16,0,0},{22,0,0},{26,7,1},{28,5,1},{30,3,1} };
static const uint8_t PH_BS_STOMP[][3] = {
    {0,0,0},{3,0,0},{8,3,1},{12,0,1},
    {16,0,0},{20,5,1},{24,7,1},{28,3,1},{30,0,1} };

// ---------------------------------------------------------------- pitched 808 cowbell hooks {step, semitones above C4}
// A minor / C major white-key riffs; PH_SONGS[].trans moves each song to its own minor key.
static const uint8_t PH_CW_HOOK[][2] = {
    {0,12},{3,19},{6,17},{8,16},{11,12},{14,14},
    {16,12},{19,19},{22,21},{24,19},{26,17},{28,16},{30,12} };
static const uint8_t PH_CW_HOOK2[][2] = {
    {0,17},{2,19},{3,21},{6,19},{8,17},{11,16},{14,12},
    {16,17},{18,19},{19,21},{22,24},{24,21},{26,19},{28,17},{30,16} };
static const uint8_t PH_CW_VERSE[][2] = {
    {0,14},{6,12},{10,9},{14,12},
    {16,14},{20,16},{24,17},{28,14} };
static const uint8_t PH_CW_BELLS[][2] = {
    {0,24},{3,21},{6,19},{9,17},{12,19},{15,21},
    {16,24},{19,21},{22,19},{25,17},{28,16},{30,14} };
static const uint8_t PH_CW_SMOKE[][2] = {                 // slow two-note call, Frayser
    {0,12},{4,19},{6,17},{12,12},{16,12},{20,19},{22,17},{26,16},{28,14} };
static const uint8_t PH_CW_FRAY[][2] = {                  // descending roll, Frayser hook answer
    {0,21},{2,19},{4,17},{7,16},{8,14},{11,12},{12,9},
    {16,21},{18,19},{20,17},{23,16},{24,14},{26,12},{28,9},{30,12} };
static const uint8_t PH_CW_RALEIGH[][2] = {               // fast driving 16ths, Raleigh
    {0,19},{1,19},{3,21},{5,17},{6,19},{8,16},{9,16},{11,19},{13,21},{14,24},
    {16,19},{18,21},{20,17},{22,19},{24,16},{26,19},{28,21},{30,24} };
static const uint8_t PH_CW_HYDE[][2] = {                  // slow spaced octave leaps, Hyde Park
    {0,21},{3,21},{8,19},{14,17},{16,21},{19,21},{24,24},{28,21},{30,19} };

// ---------------------------------------------------------------- Crypt Keys rhythm hooks {step, semitones above C3}
// voice 0 MINOR PIANO, voice 4 DETUNED BELLS, voice 1 HAUNTED ORGAN, voice 9 VINYL KEYS,
// voice 10 FOG PAD, voice 6 CHAPEL CHOIR (see keys.h KEY_HARM rows)
static const uint8_t PH_KN_PAD[][2]    = { {0,9},{8,12},{16,9},{24,7} };                      // A3 C4 A3 G3
static const uint8_t PH_KN_PIANO_A[][2] = {                                                   // creeping A minor piano hook
    {0,21},{2,24},{4,28},{7,26},{8,24},{10,23},{12,21},{14,19},
    {16,17},{18,21},{20,24},{23,26},{24,23},{26,21},{28,19},{30,21} };
static const uint8_t PH_KN_PIANO_B[][2] = {                                                   // low register piano run
    {0,9},{3,12},{6,16},{8,14},{10,12},{12,11},{14,9},
    {16,7},{18,9},{20,12},{23,16},{24,14},{26,12},{28,11},{30,9} };
static const uint8_t PH_KN_BELLS_A[][2] = {                                                   // detuned bells, high answer
    {0,24},{3,28},{6,26},{8,24},{11,21},{14,24},
    {16,23},{19,26},{22,28},{24,26},{27,23},{30,21} };
static const uint8_t PH_KN_BELLS_B[][2] = {                                                   // descending bell run
    {0,28},{2,26},{4,24},{6,21},{8,19},{10,21},{12,24},
    {16,26},{18,28},{20,29},{22,28},{24,26},{26,24},{28,21},{30,24} };
static const uint8_t PH_KN_ORGAN[][2] = {                                                     // haunted organ riff
    {0,9},{6,12},{8,16},{14,12},{16,9},{22,12},{24,14},{30,12} };
static const uint8_t PH_KN_VINYL[][2] = {                                                     // cracked vinyl keys
    {0,21},{6,24},{10,26},{14,24},{16,21},{22,19},{26,17},{30,19} };
static const uint8_t PH_KN_CHOIR[][2] = { {0,9},{8,12},{16,16},{24,12} };                     // chapel choir A C E C

// closed hat 16ths, light on the off-16ths and heavier on the beats; the step after an open hat stays open
static const uint8_t PH_HAT16[16] = { 88,32,54,32, 78,32,54,32, 84,32,54,32, 78,32,56,40 };
static void ph_hats(uint8_t *chat, const uint8_t *ohat, int mode)
{
    for (int s = 0; s < PH_STEPS; s++) {
        if (mode == 1 && (s & 1)) continue;                                  // 8ths only
        if (ohat[(s + PH_STEPS - 1) % PH_STEPS]) continue;                   // leave the step after an open hat open
        chat[s] = mode == 1 ? (uint8_t)(PH_HAT16[s & 15] * 3 / 4) : PH_HAT16[s & 15];
    }
}

static void ph_steps(uint8_t *row, const uint8_t (*st)[2], int n)
{
    for (int i = 0; i < n; i++) { int s = st[i][0]; if (s >= 0 && s < PH_STEPS) row[s] = st[i][1]; }
}
static void ph_rolls(uint8_t *row, const uint8_t (*st)[2], int n)
{
    for (int i = 0; i < n; i++) { int s = st[i][0]; if (s >= 0 && s < PH_STEPS && st[i][1] <= 4) row[s] = st[i][1]; }
}
static void ph_notes(uint8_t *dst, const uint8_t (*st)[2], int n)
{
    for (int i = 0; i < n; i++) { int s = st[i][0]; if (s >= 0 && s < PH_STEPS) dst[s] = st[i][1]; }
}
static void ph_bass(PhBank *B, int i, const uint8_t (*st)[3], int n)
{
    for (int k = 0; k < n; k++) {
        int s = st[k][0];
        if (s < 0 || s >= PH_STEPS) continue;
        B->bnote[i][s] = (int8_t)st[k][1];
        B->bslide[i][s] = st[k][2] ? 1 : 0;
        B->bvel[i][s] = (uint8_t)((s % 16 == 0) ? 118 : 102);                // downbeats hit harder
    }
}

#define PH_DRUM(i, hm, K, S, CL, O, BL, RM, RL) do { \
    ph_steps(B->dvel[i][0], PH_ST(K)); ph_steps(B->dvel[i][1], PH_ST(S)); ph_steps(B->dvel[i][2], PH_ST(CL)); \
    ph_steps(B->dvel[i][4], PH_ST(O)); ph_steps(B->dvel[i][5], PH_ST(BL)); ph_steps(B->dvel[i][6], PH_ST(RM)); \
    ph_rolls(B->droll[i], PH_ST(RL)); ph_hats(B->dvel[i][3], B->dvel[i][4], hm); } while (0)

#define PH_KEYS(i, voice, vol, hold, ST) do { \
    ph_notes(B->knote[i], PH_ST(ST)); B->kvoice[i] = (voice); B->kvol[i] = (vol); B->khold[i] = (hold); } while (0)

static void phonk_bank_build(PhBank *B)
{
    memset(B, 0, sizeof *B);
    memset(B->cnote, PH_REST, sizeof B->cnote);
    memset(B->knote, PH_REST, sizeof B->knote);

    PH_DRUM(PH_D_INTRO,  0, PH_DK_INTRO,  PH_DS_INTRO,  PH_NONE,      PH_DO_INTRO,  PH_NONE,      PH_DR_INTRO,  PH_DL_INTRO);
    PH_DRUM(PH_D_HOOK,   0, PH_DK_HOOK,   PH_DS_HOOK,   PH_DC_HOOK,   PH_DO_HOOK,   PH_DB_HOOK,   PH_DR_HOOK,   PH_DL_HOOK);
    PH_DRUM(PH_D_HOOK2,  0, PH_DK_HOOK2,  PH_DS_HOOK2,  PH_DC_HOOK2,  PH_DO_HOOK2,  PH_DB_HOOK2,  PH_DR_HOOK2,  PH_DL_HOOK2);
    PH_DRUM(PH_D_VERSE,  0, PH_DK_VERSE,  PH_DS_VERSE,  PH_DC_VERSE,  PH_DO_VERSE,  PH_NONE,      PH_DR_VERSE,  PH_DL_VERSE);
    PH_DRUM(PH_D_BREAK,  1, PH_DK_BREAK,  PH_DS_BREAK,  PH_NONE,      PH_NONE,      PH_NONE,      PH_DR_BREAK,  PH_DL_BREAK);
    PH_DRUM(PH_D_FILL,   0, PH_DK_FILL,   PH_DS_FILL,   PH_DC_FILL,   PH_DO_FILL,   PH_NONE,      PH_NONE,      PH_DL_FILL);
    PH_DRUM(PH_D_SPARSE, 1, PH_DK_SPARSE, PH_NONE,      PH_NONE,      PH_NONE,      PH_NONE,      PH_DR_SPARSE, PH_DL_SPARSE);
    PH_DRUM(PH_D_BUILD,  0, PH_DK_BUILD,  PH_DS_BUILD,  PH_DC_BUILD,  PH_DO_BUILD,  PH_NONE,      PH_DR_BUILD,  PH_DL_BUILD);

    ph_bass(B, PH_BA_HOOK,  PH_ST(PH_BS_HOOK));
    ph_bass(B, PH_BA_HOOK2, PH_ST(PH_BS_HOOK2));
    ph_bass(B, PH_BA_VERSE, PH_ST(PH_BS_VERSE));
    ph_bass(B, PH_BA_BREAK, PH_ST(PH_BS_BREAK));
    ph_bass(B, PH_BA_DRIVE, PH_ST(PH_BS_DRIVE));
    ph_bass(B, PH_BA_SLIDE, PH_ST(PH_BS_SLIDE));
    ph_bass(B, PH_BA_STOMP, PH_ST(PH_BS_STOMP));

    ph_notes(B->cnote[PH_CN_HOOK],    PH_ST(PH_CW_HOOK));
    ph_notes(B->cnote[PH_CN_HOOK2],   PH_ST(PH_CW_HOOK2));
    ph_notes(B->cnote[PH_CN_VERSE],   PH_ST(PH_CW_VERSE));
    ph_notes(B->cnote[PH_CN_BELLS],   PH_ST(PH_CW_BELLS));
    ph_notes(B->cnote[PH_CN_SMOKE],   PH_ST(PH_CW_SMOKE));
    ph_notes(B->cnote[PH_CN_FRAY],    PH_ST(PH_CW_FRAY));
    ph_notes(B->cnote[PH_CN_RALEIGH], PH_ST(PH_CW_RALEIGH));
    ph_notes(B->cnote[PH_CN_HYDE],    PH_ST(PH_CW_HYDE));

    PH_KEYS(PH_K_PAD,     10, 38, 48, PH_KN_PAD);        // FOG PAD, long notes
    PH_KEYS(PH_K_PIANO_A,  0, 58, 18, PH_KN_PIANO_A);    // MINOR PIANO hooks (the dark lead loop)
    PH_KEYS(PH_K_PIANO_B,  0, 52, 17, PH_KN_PIANO_B);
    PH_KEYS(PH_K_BELLS_A,  4, 52, 22, PH_KN_BELLS_A);    // DETUNED BELLS
    PH_KEYS(PH_K_BELLS_B,  4, 52, 20, PH_KN_BELLS_B);
    PH_KEYS(PH_K_ORGAN,    1, 46, 28, PH_KN_ORGAN);      // HAUNTED ORGAN
    PH_KEYS(PH_K_VINYL,    9, 54, 20, PH_KN_VINYL);      // VINYL KEYS
    PH_KEYS(PH_K_CHOIR,    6, 38, 44, PH_KN_CHOIR);      // CHAPEL CHOIR pad
}

#define PH_BLK(d, b, c, k) { (uint8_t)(d), (uint8_t)(b), (uint8_t)(c), (uint8_t)(k) }

// ---------------------------------------------------------------- the five songs: title + one per district
// 0 title/fallback, 1 Smokey City, 2 Frayser, 3 Raleigh, 4 Hyde Park. 16 blocks of 2 bars (32 bars) each,
// half-time at 138-156 BPM, a different minor key, snare pitch, cowbell riff and Crypt Keys riff per district.
static const PhSong PH_SONGS[PH_NSONG] = {
    { "NORTH MEMPHIS", 144, 2, 0, -2, {
        PH_BLK(PH_D_INTRO,  PH_BA_BREAK, PH_REST,       PH_K_PAD),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK,    PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK,    PH_K_PIANO_A),
        PH_BLK(PH_D_VERSE,  PH_BA_VERSE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_HOOK2,   PH_K_ORGAN),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK,    PH_K_PIANO_A),
        PH_BLK(PH_D_SPARSE, PH_BA_BREAK, PH_REST,       PH_K_PAD),
        PH_BLK(PH_D_BUILD,  PH_BA_DRIVE, PH_CN_SMOKE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_BELLS,   PH_K_BELLS_A),
        PH_BLK(PH_D_VERSE,  PH_BA_SLIDE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK,    PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_HOOK2,   PH_K_BELLS_B),
        PH_BLK(PH_D_BREAK,  PH_BA_BREAK, PH_REST,       PH_K_CHOIR),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK2, PH_CN_HOOK,    PH_K_VINYL),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_BELLS,   PH_K_BELLS_A),
        PH_BLK(PH_D_FILL,   PH_BA_DRIVE, PH_CN_HOOK2,   PH_K_PIANO_A) } },
    { "SMOKEY CITY", 146, 2, 3, -3, {
        PH_BLK(PH_D_INTRO,  PH_BA_BREAK, PH_REST,       PH_K_CHOIR),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK2,   PH_K_BELLS_A),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_HOOK2,   PH_K_PIANO_A),
        PH_BLK(PH_D_VERSE,  PH_BA_VERSE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK,    PH_K_ORGAN),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_BELLS,   PH_K_BELLS_A),
        PH_BLK(PH_D_SPARSE, PH_BA_BREAK, PH_REST,       PH_K_VINYL),
        PH_BLK(PH_D_BUILD,  PH_BA_DRIVE, PH_CN_SMOKE,   PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK,    PH_K_ORGAN),
        PH_BLK(PH_D_VERSE,  PH_BA_SLIDE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_HOOK2,   PH_K_BELLS_B),
        PH_BLK(PH_D_BREAK,  PH_BA_BREAK, PH_REST,       PH_K_CHOIR),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK2,   PH_K_BELLS_A),
        PH_BLK(PH_D_VERSE,  PH_BA_STOMP, PH_CN_SMOKE,   PH_K_PAD),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_BELLS,   PH_K_PIANO_A),
        PH_BLK(PH_D_FILL,   PH_BA_DRIVE, PH_CN_HOOK,    PH_K_BELLS_A) } },
    { "FRAYSER", 140, 3, -2, -1, {
        PH_BLK(PH_D_INTRO,  PH_BA_BREAK, PH_REST,       PH_K_PAD),
        PH_BLK(PH_D_HOOK,   PH_BA_STOMP, PH_CN_SMOKE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_SLIDE, PH_CN_FRAY,    PH_K_BELLS_A),
        PH_BLK(PH_D_VERSE,  PH_BA_VERSE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_SMOKE,   PH_K_ORGAN),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_FRAY,    PH_K_BELLS_B),
        PH_BLK(PH_D_BREAK,  PH_BA_BREAK, PH_REST,       PH_K_VINYL),
        PH_BLK(PH_D_BUILD,  PH_BA_DRIVE, PH_CN_HOOK2,   PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK,   PH_BA_STOMP, PH_CN_SMOKE,   PH_K_PIANO_B),
        PH_BLK(PH_D_VERSE,  PH_BA_SLIDE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_FRAY,    PH_K_BELLS_A),
        PH_BLK(PH_D_SPARSE, PH_BA_BREAK, PH_REST,       PH_K_CHOIR),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_SMOKE,   PH_K_ORGAN),
        PH_BLK(PH_D_HOOK2,  PH_BA_SLIDE, PH_CN_BELLS,   PH_K_BELLS_B),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK2, PH_CN_HOOK,    PH_K_PIANO_A),
        PH_BLK(PH_D_FILL,   PH_BA_DRIVE, PH_CN_FRAY,    PH_K_PIANO_A) } },
    { "RALEIGH", 150, 1, 5, -4, {
        PH_BLK(PH_D_INTRO,  PH_BA_DRIVE, PH_REST,       PH_K_ORGAN),
        PH_BLK(PH_D_HOOK,   PH_BA_DRIVE, PH_CN_RALEIGH, PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK2,  PH_BA_DRIVE, PH_CN_RALEIGH, PH_K_BELLS_A),
        PH_BLK(PH_D_VERSE,  PH_BA_SLIDE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_RALEIGH, PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_HOOK2,   PH_K_ORGAN),
        PH_BLK(PH_D_SPARSE, PH_BA_BREAK, PH_REST,       PH_K_PAD),
        PH_BLK(PH_D_BUILD,  PH_BA_DRIVE, PH_CN_RALEIGH, PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_HOOK,    PH_K_PIANO_A),
        PH_BLK(PH_D_VERSE,  PH_BA_DRIVE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_DRIVE, PH_CN_RALEIGH, PH_K_BELLS_A),
        PH_BLK(PH_D_BREAK,  PH_BA_BREAK, PH_REST,       PH_K_VINYL),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_RALEIGH, PH_K_ORGAN),
        PH_BLK(PH_D_HOOK2,  PH_BA_SLIDE, PH_CN_FRAY,    PH_K_BELLS_B),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK2, PH_CN_HOOK2,   PH_K_PIANO_A),
        PH_BLK(PH_D_FILL,   PH_BA_DRIVE, PH_CN_RALEIGH, PH_K_BELLS_A) } },
    { "HYDE PARK", 138, 4, -4, -2, {
        PH_BLK(PH_D_INTRO,  PH_BA_BREAK, PH_REST,       PH_K_CHOIR),
        PH_BLK(PH_D_HOOK,   PH_BA_STOMP, PH_CN_HYDE,    PH_K_ORGAN),
        PH_BLK(PH_D_HOOK2,  PH_BA_SLIDE, PH_CN_HYDE,    PH_K_BELLS_A),
        PH_BLK(PH_D_VERSE,  PH_BA_VERSE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_SMOKE,   PH_K_PAD),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_HYDE,    PH_K_BELLS_B),
        PH_BLK(PH_D_BREAK,  PH_BA_BREAK, PH_REST,       PH_K_CHOIR),
        PH_BLK(PH_D_BUILD,  PH_BA_DRIVE, PH_CN_SMOKE,   PH_K_PIANO_A),
        PH_BLK(PH_D_HOOK,   PH_BA_STOMP, PH_CN_HYDE,    PH_K_ORGAN),
        PH_BLK(PH_D_VERSE,  PH_BA_SLIDE, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_HOOK2, PH_CN_HYDE,    PH_K_BELLS_A),
        PH_BLK(PH_D_SPARSE, PH_BA_BREAK, PH_REST,       PH_K_VINYL),
        PH_BLK(PH_D_HOOK,   PH_BA_HOOK,  PH_CN_BELLS,   PH_K_ORGAN),
        PH_BLK(PH_D_VERSE,  PH_BA_STOMP, PH_CN_VERSE,   PH_K_PIANO_B),
        PH_BLK(PH_D_HOOK2,  PH_BA_SLIDE, PH_CN_HYDE,    PH_K_BELLS_B),
        PH_BLK(PH_D_FILL,   PH_BA_DRIVE, PH_CN_SMOKE,   PH_K_PIANO_A) } },
};
