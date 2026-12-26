// Friendship Bracelets (DS) - the soundtrack: lo-fi bedroom pop and hyperpop, one song per district.
// Every sound is original and made on the console: the drum kit, the chord and bass loops -> the bell are
// rendered once at boot on the ARM9 into signed 8-bit PCM and played through the ARM7 mailbox on channels
// 0-10 (channels 12-14 stay free for the sound effects), the same way the ICW town engine plays samples.
// No sample data is stored in the ROM.
//
// The songs:
//   0 TOWN SQUARE      lo-fi bedroom pop   84 BPM  warm keys, soft kit, vinyl crackle, round sub bass
//   1 SHOPPING STREET  hyperpop           150 BPM  punchy kick + clap, supersaw stabs, pitched-up lead, sparkle
//   2 GALLERIES        lo-fi bedroom pop   76 BPM  dusty kit, rhodes chords, gentle keys melody
//   3 BOUTIQUES        hyperpop           156 BPM  fast hats, supersaw stabs, high lead, bright arps
//   4 SEASIDE          bedroom pop         96 BPM  shaker groove, major-seventh keys, sunny hook
//   5 HISTORY QUARTER  lo-fi bedroom pop   72 BPM  slow tape kit, music-box bell melody
//   6 MALL HALL        hyperpop           160 BPM  the fastest one: clap, stabs, high lead, sparkle arps
//   7 GEM ROW          pop / lo-fi blend  100 BPM  warm chords, vocal-like lead, glassy bell arps, crackle
#include "fb.h"
#include "fs_data.h"
#include "../../../shared/mailbox.h"
#include <string.h>

#define MT_SR 22050
#define MT_LN 256                         // samples in every loop wavetable (256 divides 2^32: exact phases)

static int16_t mt_lut[256];
static int16_t mt_hz[128];
static void mt_init(void)
{
    // 256-entry sine (Bhaskara's integer approximation), identical on host and on the DS
    for (int i = 0; i < 256; i++) {
        int x = i < 128 ? i : i - 128, u = x * (128 - x);
        int s = (int)((int64_t)32767 * 16 * u / (81920 - 4 * u));
        mt_lut[i] = (int16_t)(i < 128 ? s : -s);
    }
    for (int m = 0; m < 128; m++) mt_hz[m] = (int16_t)(int)(440.0f * powf(2.0f, (m - 69) / 12.0f) + 0.5f);
}
static inline int mt_osc(uint32_t ph) { return mt_lut[ph >> 24]; }
static inline int mt_sat(int v) { return v > 127 ? 127 : v < -128 ? -128 : v; }
typedef struct { uint32_t s; } MtRng;
static inline int mt_noise(MtRng *r) { r->s ^= r->s << 13; r->s ^= r->s >> 17; r->s ^= r->s << 5; return (int)(int16_t)(r->s >> 8); }   // full-scale white noise (32767 scale)
static inline uint32_t mt_inc(int fq8) { return (uint32_t)(((uint64_t)fq8 * 194783ull) >> 8); }

// note-off helpers: 32768 * (1 - 1/T) for an exponential decay of about T samples
#define DECAY(T) (32768 - (32768 + (T) / 2) / (T))

// ---------------------------------------------------------------- the synthesised instruments
enum { D_KSOFT, D_KPOP, D_SSOFT, D_SCLAP, D_HMUF, D_HBRT, D_OPEN, D_RIM, D_SHAKE, D_BELL, D_VINYL, D_N };
static int8_t b_ksoft[6616] ALIGN(32), b_kpop[4852] ALIGN(32), b_ssoft[3528] ALIGN(32), b_sclap[4412] ALIGN(32);
static int8_t b_hmuf[1104] ALIGN(32), b_hbrt[1104] ALIGN(32), b_open[3088] ALIGN(32), b_rim[884] ALIGN(32);
static int8_t b_shake[1764] ALIGN(32), b_bell[11024] ALIGN(32), b_vinyl[2048] ALIGN(32);
typedef struct { int8_t *p; uint16_t n; } MtSmp;
static MtSmp drum[D_N];
// trigger levels and pans per one-shot
static const uint8_t D_VOL[D_N] = { 118, 122, 100, 106, 42, 52, 50, 62, 46, 96, 34 };
static const uint8_t D_PAN[D_N] = { 64, 64, 64, 64, 84, 80, 44, 54, 92, 74, 64 };

enum { L_KEYS, L_PAD, L_SAW, L_VOX, L_SUB, L_N };
static int8_t loops[L_N][MT_LN] ALIGN(32);
// harmonic weights (0..100) of each loop wavetable: warm rhodes keys, soft pad, bright supersaw, vocal-like
// lead, round sub bass. A loop repeats at 22050/256 = 86.13 Hz, so it is a 256-sample band-limited cycle whose
// pitch is set by the playback rate (play_hz = note_hz * 256).
static const uint8_t H_KEYS[] = { 100, 55, 22, 34, 10, 16, 6, 10, 4, 5, 2, 3 };
static const uint8_t H_PAD[]  = { 100, 70, 52, 40, 30, 24, 19, 15, 12, 10, 8, 7, 6, 5, 4, 4 };
static const uint8_t H_SAW[]  = { 100, 62, 46, 37, 31, 27, 24, 21, 19, 17, 16, 15, 14, 13, 12, 11, 10, 10, 9, 9, 8, 8, 7, 7 };
static const uint8_t H_VOX[]  = { 100, 90, 72, 58, 40, 26, 16, 10, 7, 5, 4, 3, 2, 2, 1, 1 };
static const uint8_t H_SUB[]  = { 100, 36, 13, 5, 2, 1 };

static void render_loop(int id, const uint8_t *amp, int hn)
{
    int tmp[MT_LN], mx = 1;
    uint32_t inc[24];
    for (int h = 0; h < hn; h++) inc[h] = (uint32_t)(((uint64_t)(h + 1) << 32) / MT_LN);   // exact: MT_LN divides 2^32
    for (int i = 0; i < MT_LN; i++) {
        int v = 0;
        for (int h = 0; h < hn; h++) v += (amp[h] * (mt_osc(inc[h] * (uint32_t)i) >> 8));
        tmp[i] = v;
        if (v > mx) mx = v;
        if (-v > mx) mx = -v;
    }
    for (int i = 0; i < MT_LN; i++) loops[id][i] = (int8_t)(tmp[i] * 104 / mx);
}

static void render_kick(int8_t *o, int n, int f_lo, int f_hi, int tau_f, int tau_a, int click, int drive)
{
    uint32_t ph = 0; int env = 32768, envf = 32768; MtRng r = { 0x9E3779B9u + (uint32_t)n };
    for (int i = 0; i < n; i++) {
        int fq = (f_lo << 8) + (int)((int64_t)envf * ((f_hi - f_lo) << 8) >> 15);
        ph += mt_inc(fq);
        int v = (int)((int64_t)mt_osc(ph) * env >> 15);
        if (i < 24 && click) v += mt_noise(&r) * click / 16 * (24 - i) / 24;
        v = v * drive / 16;
        envf = envf * DECAY(tau_f) >> 15;
        env = env * DECAY(tau_a) >> 15;
        if (i > n - 320) v = v * (n - i) / 320;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}
static void render_snare(int8_t *o, int n, int tone_hz, int tau_t, int tau_n, int tau_a, int mix)
{
    uint32_t ph = 0; int env = 32768, en = 32768; MtRng r = { 0x51C0FFEEu + (uint32_t)n }; int lp = 0;
    for (int i = 0; i < n; i++) {
        ph += mt_inc(tone_hz << 8);
        int t = (int)((int64_t)mt_osc(ph) * env >> 15);
        int nz = mt_noise(&r);
        lp += (nz - lp) >> 1;
        int v = (t * mix >> 4) + ((int)((int64_t)lp * en >> 15) * (16 - mix) >> 4) * 3 / 4;
        env = env * DECAY(tau_t) >> 15;
        en = en * DECAY(tau_n) >> 15;
        if (i > n - 160) v = v * (n - i) / 160;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}
static void render_clap(int8_t *o, int n)
{
    MtRng r = { 0xC1A9F00Du }; int env = 32768, prev = 0;
    for (int i = 0; i < n; i++) {
        int nz = mt_noise(&r), hp = nz - prev; prev = nz;
        int ms = i * 1000 / MT_SR, g = 0;
        if (ms < 7 || (ms >= 13 && ms < 21) || (ms >= 29 && ms < 40)) g = 32768;
        else if (ms >= 40) { g = env; env = env * DECAY(900) >> 15; }
        int v = (int)((int64_t)hp * g >> 15) * 3 / 2;
        if (i > n - 200) v = v * (n - i) / 200;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}
static void render_hat(int8_t *o, int n, int tau, int pass, int lp_shift)
{
    int env = 32768, prev = 0, lp = 0; MtRng r = { 0x0BADCAFEu + (uint32_t)n };
    for (int i = 0; i < n; i++) {
        int nz = mt_noise(&r);
        int x = pass ? nz - prev : nz; prev = nz;          // pass=1: high-passed bright hat, pass=0: noise
        if (lp_shift) { lp += (x - lp) >> lp_shift; x = lp; }
        int v = (int)((int64_t)x * env >> 15);
        env = env * DECAY(tau) >> 15;
        if (i > n - 80) v = v * (n - i) / 80;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}
static void render_rim(int8_t *o, int n)
{
    uint32_t p1 = 0, p2 = 0; int env = 32768; MtRng r = { 0x71A5EEDu };
    for (int i = 0; i < n; i++) {
        p1 += mt_inc(830 << 8); p2 += mt_inc(1760 << 8);
        int v = (int)(((int64_t)(mt_osc(p1) + mt_osc(p2)) * env >> 15)) / 2;
        if (i < 12) v += mt_noise(&r) * (12 - i) / (12 * 16);
        env = env * DECAY(110) >> 15;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}
static void render_shaker(int8_t *o, int n)
{
    int env = 32768, prev = 0, lp = 0; MtRng r = { 0x5AA5E5u };
    for (int i = 0; i < n; i++) {
        int nz = mt_noise(&r), hp = nz - prev; prev = nz;
        lp += (hp - lp) >> 1;
        int v = (int)((int64_t)lp * env >> 15) * 3 / 2;
        if (i < 220) v = v * i / 220;                       // soft swish attack
        env = env * DECAY(420) >> 15;
        if (i > n - 120) v = v * (n - i) / 120;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}
// bell one-shot rendered at C6 (1046.5 Hz): four inharmonic partials, long glassy decay
static void render_bell(int8_t *o, int n)
{
    static const int F[5] = { 1046, 2093, 2886, 5652, 9344 };
    static const int A[5] = { 10000, 4200, 3300, 2100, 1300 };
    static const int T[5] = { 1600, 950, 640, 270, 130 };
    uint32_t ph[5] = { 0 }; int env[5] = { 32768, 32768, 32768, 32768, 32768 };
    for (int i = 0; i < n; i++) {
        int v = 0;
        for (int k = 0; k < 5; k++) {
            ph[k] += mt_inc(F[k] << 8);
            v += (int)((int64_t)(A[k] * (mt_osc(ph[k]) >> 15)) * env[k] >> 15);
            env[k] = env[k] * DECAY(T[k]) >> 15;
        }
        if (i < 40) v = v * i / 40;
        if (i > n - 400) v = v * (n - i) / 400;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}
// vinyl crackle + surface hiss loop (low-level noise; a noise loop needs no seam smoothing)
static void render_vinyl(int8_t *o, int n)
{
    MtRng r = { 0x71A1C7E5u }; int lp = 0;
    for (int i = 0; i < n; i++) {
        int nz = mt_noise(&r);
        lp += (nz - lp) >> 2;                               // warm surface hiss
        int v = lp / 3;
        int q = mt_noise(&r) & 63;
        if (q < 2) v += mt_noise(&r) / 2;                   // crackle pops
        else if (q == 2) v += mt_noise(&r) / 4;
        o[i] = (int8_t)mt_sat(v >> 8);
    }
}

static void boot_drums(void)
{
    render_kick(b_ksoft, sizeof b_ksoft, 44, 96, 330, 2100, 9, 15);
    render_kick(b_kpop, sizeof b_kpop, 46, 170, 190, 1000, 14, 25);
    render_snare(b_ssoft, sizeof b_ssoft, 168, 420, 900, 800, 6);
    render_clap(b_sclap, sizeof b_sclap);
    render_hat(b_hmuf, sizeof b_hmuf, 190, 0, 2);            // muffled lo-fi closed hat
    render_hat(b_hbrt, sizeof b_hbrt, 130, 1, 0);            // bright closed hat
    render_hat(b_open, sizeof b_open, 1150, 1, 0);           // open hat
    render_rim(b_rim, sizeof b_rim);
    render_shaker(b_shake, sizeof b_shake);
    render_bell(b_bell, sizeof b_bell);
    render_vinyl(b_vinyl, sizeof b_vinyl);
    MtSmp *d = drum;
    d[D_KSOFT].p = b_ksoft; d[D_KSOFT].n = sizeof b_ksoft;
    d[D_KPOP].p = b_kpop;   d[D_KPOP].n = sizeof b_kpop;
    d[D_SSOFT].p = b_ssoft; d[D_SSOFT].n = sizeof b_ssoft;
    d[D_SCLAP].p = b_sclap; d[D_SCLAP].n = sizeof b_sclap;
    d[D_HMUF].p = b_hmuf;   d[D_HMUF].n = sizeof b_hmuf;
    d[D_HBRT].p = b_hbrt;   d[D_HBRT].n = sizeof b_hbrt;
    d[D_OPEN].p = b_open;   d[D_OPEN].n = sizeof b_open;
    d[D_RIM].p = b_rim;     d[D_RIM].n = sizeof b_rim;
    d[D_SHAKE].p = b_shake; d[D_SHAKE].n = sizeof b_shake;
    d[D_BELL].p = b_bell;   d[D_BELL].n = sizeof b_bell;
    d[D_VINYL].p = b_vinyl; d[D_VINYL].n = sizeof b_vinyl;
    for (int i = 0; i < D_N; i++) DC_FlushRange(drum[i].p, drum[i].n);
}

// ---------------------------------------------------------------- songs
#define _ 255                       // rest in a melody
#define CHD(root, type) ((root) | ((type) << 4))
enum { CT_MAJ, CT_MIN, CT_MAJ7, CT_MIN7, CT_DOM7 };
enum { CV_KEYS, CV_SAW, CV_PAD };     // chord voices: warm keys, bright supersaw, soft pad
enum { LV_VOX, LV_KEYS, LV_BELL };    // lead voices: pitched-up vocal loop, keys loop, bell one-shot

typedef struct {
    const char *name;
    uint16_t bpm;
    uint8_t swing;                    // 0..8 (in 1/24 of a 16th step, the way the phonk swing works)
    uint8_t prog[4];                  // one chord per bar: CHD(root semitone, CT_*)
    uint8_t kick, snr, hat, prc;      // drum sample ids (D_*)
    const char *pk, *ps, *ph, *pp;    // 32-step drum patterns, 2 bars, 'x' = hit
    const char *bass;                 // 32-step bass pattern: r root, o octave, f fifth, l low fifth, '.' rest
    const char *stab;                 // 16-step chord pattern
    uint8_t chord_voice, chord_hold;  // CV_* and how many steps a chord rings
    uint8_t lead_base, lead_voice, lead_hold;   // melody base MIDI note, LV_*, loop hold in steps
    const uint8_t *lead;              // 32 steps, 255 = rest, offsets from lead_base
    const char *arp;                  // 32-step bell arpeggio pattern
    uint8_t vinyl;                    // vinyl crackle level (0 = none)
} FbSong;

static const uint8_t M_TOWN[] = {
    7, _, _, 4, _, 0, _, _, 7, _, 9, _, 7, _, 4, _,
    2, _, _, 0, _, 2, _, _, 4, _, 7, _, _, 4, _, _
};
static const uint8_t M_RETAIL[] = {
    0, _, 4, _, 7, _, 4, 2, 0, _, 7, _, 9, _, 7, _,
    4, _, 2, _, 0, _, 2, 4, 7, _, 9, _, 11, _, 7, _
};
static const uint8_t M_ARTS[] = {
    7, _, _, 8, _, 7, _, 5, 7, _, _, 3, _, 2, _, _,
    0, _, _, 3, _, 5, _, _, 7, _, 8, _, 7, _, 5, _
};
static const uint8_t M_FASHION[] = {
    0, _, 3, _, 5, _, 3, _, 7, _, 5, _, 8, _, 7, _,
    5, _, 3, _, 0, _, 3, 5, 7, _, 8, _, 10, _, 7, _
};
static const uint8_t M_BOARD[] = {
    7, _, 5, _, 4, _, 2, _, 0, _, 2, _, 4, _, 7, _,
    9, _, 7, _, 5, _, 4, _, 2, _, 4, _, 7, _, _, _
};
static const uint8_t M_OLDTOWN[] = {
    7, _, 5, _, 4, _, 5, _, 7, _, 8, _, 7, _, 5, _,
    4, _, 2, _, 0, _, 2, _, 4, _, 5, _, 0, _, _, _
};
static const uint8_t M_MALL[] = {
    0, _, 4, _, 7, _, 4, _, 5, _, 7, _, 9, _, 7, _,
    4, _, 2, _, 0, _, 2, 4, 5, _, 7, _, 11, _, 9, _
};
static const uint8_t M_ROW[] = {
    7, _, 9, _, 7, _, 5, _, 4, _, 5, _, 7, _, _, _,
    9, _, 11, _, 9, _, 7, _, 5, _, 4, _, 2, _, 0, _
};

static const FbSong SONGS[] = {
    {   // 0 - TOWN SQUARE: lo-fi bedroom pop, C major: Cmaj7 Am7 Fmaj7 G7
        "TOWN SQUARE", 84, 4,
        { CHD(0, CT_MAJ7), CHD(9, CT_MIN7), CHD(5, CT_MAJ7), CHD(7, CT_DOM7) },
        D_KSOFT, D_SSOFT, D_HMUF, D_RIM,
        "x.......x.x.....x.......x.......",
        "....x.......x.......x.......x..x",
        "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.",
        "........x...............x.......",
        "r...r...f...r...r...r...f...o...",
        "x...............", CV_KEYS, 12,
        72, LV_KEYS, 4, M_TOWN,
        "x.......x.......x.......x.......", 34
    },
    {   // 1 - SHOPPING STREET: hyperpop, G major: G Em C D
        "SHOPPING STREET", 150, 1,
        { CHD(7, CT_MAJ), CHD(4, CT_MIN), CHD(0, CT_MAJ), CHD(2, CT_MAJ) },
        D_KPOP, D_SCLAP, D_HBRT, D_OPEN,
        "x..x..x...x..x..x..x..x...x..x..",
        "....x.......x.......x.......x...",
        "x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.xx",
        "......x.......x.......x.......x.",
        "r.r.o.r.r.r.f.r.r.r.o.r.r.r.f.o.",
        "x...x.....x...x.", CV_SAW, 2,
        79, LV_VOX, 3, M_RETAIL,
        "x.xxx.x.x.xxx.x.x.xxx.x.x.xxx.x.", 0
    },
    {   // 2 - GALLERIES: lo-fi bedroom pop, D minor: Dm7 Bbmaj7 Fmaj7 Am7
        "GALLERIES", 76, 5,
        { CHD(2, CT_MIN7), CHD(10, CT_MAJ7), CHD(5, CT_MAJ7), CHD(9, CT_MIN7) },
        D_KSOFT, D_SSOFT, D_HMUF, D_RIM,
        "x.......x.......x.......x...x...",
        "....x.......x.......x.......x...",
        "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.",
        "..x.......x.......x.......x.....",
        "r...r.....f...r.r...r.....f...o.",
        "x...............", CV_KEYS, 12,
        74, LV_KEYS, 4, M_ARTS,
        "x...x...x...x...x...x...x...x...", 40
    },
    {   // 3 - BOUTIQUES: hyperpop, A minor: Am F C G
        "BOUTIQUES", 156, 1,
        { CHD(9, CT_MIN), CHD(5, CT_MAJ), CHD(0, CT_MAJ), CHD(7, CT_MAJ) },
        D_KPOP, D_SCLAP, D_HBRT, D_OPEN,
        "x..x..x.x..x..x.x..x..x.x..x..x.",
        "....x.......x.......x.......x..x",
        "xx.xxx.xxx.xxx.xxx.xxx.xxx.xxx.x",
        "......x.......x.......x.......x.",
        "r.r.r.o.r.r.f.r.r.r.r.o.r.r.f.f.",
        "x.....x.....x...", CV_SAW, 2,
        81, LV_VOX, 3, M_FASHION,
        "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", 0
    },
    {   // 4 - SEASIDE: bedroom pop, G major: Gmaj7 Em7 Cmaj7 D7
        "SEASIDE", 96, 3,
        { CHD(7, CT_MAJ7), CHD(4, CT_MIN7), CHD(0, CT_MAJ7), CHD(2, CT_DOM7) },
        D_KSOFT, D_SSOFT, D_HMUF, D_SHAKE,
        "x.......x.x.....x.......x.x.....",
        "....x.......x.......x.......x...",
        "..x...x...x...x...x...x...x...x.",
        "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.",
        "r...r.o.r...f...r...r.o.r...f.f.",
        "x.......x.......", CV_KEYS, 7,
        79, LV_KEYS, 4, M_BOARD,
        "x...x...x...x...x...x...x...x...", 30
    },
    {   // 5 - HISTORY QUARTER: lo-fi bedroom pop, A minor: Am7 Fmaj7 Cmaj7 Em7
        "HISTORY QUARTER", 72, 5,
        { CHD(9, CT_MIN7), CHD(5, CT_MAJ7), CHD(0, CT_MAJ7), CHD(4, CT_MIN7) },
        D_KSOFT, D_SSOFT, D_HMUF, D_RIM,
        "x.......x.x.....x.......x.......",
        "....x.......x.......x.......x...",
        "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.",
        "............x...............x...",
        "r...r...r...f...r...r...r...f.o.",
        "x...............", CV_KEYS, 13,
        81, LV_BELL, 1, M_OLDTOWN,
        "x.......x.......x.......x.......", 44
    },
    {   // 6 - MALL HALL: hyperpop, D major: D A Bm G
        "MALL HALL", 160, 0,
        { CHD(2, CT_MAJ), CHD(9, CT_MAJ), CHD(11, CT_MIN), CHD(7, CT_MAJ) },
        D_KPOP, D_SCLAP, D_HBRT, D_OPEN,
        "x..x..x...x..x..x..x..x...x.x..x",
        "....x.......x.......x.......x...",
        "x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.xx",
        "......x.......x.......x.......x.",
        "r.r.o.r.r.r.f.r.r.r.o.r.r.r.f.o.",
        "x...x.....x...x.", CV_SAW, 2,
        86, LV_VOX, 3, M_MALL,
        "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", 0
    },
    {   // 7 - GEM ROW: pop / lo-fi blend, E flat major: Ebmaj7 Cm7 Abmaj7 Bb7
        "GEM ROW", 100, 3,
        { CHD(3, CT_MAJ7), CHD(0, CT_MIN7), CHD(8, CT_MAJ7), CHD(10, CT_DOM7) },
        D_KSOFT, D_SSOFT, D_HBRT, D_SHAKE,
        "x.......x.x.....x.......x.x.....",
        "....x.......x.......x.......x...",
        "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.",
        "..x...x...x...x...x...x...x...x.",
        "r...r.o.r...f...r...r.o.r...f.o.",
        "x.......x.......", CV_KEYS, 7,
        75, LV_VOX, 3, M_ROW,
        "x...x.x.x...x.x.x...x.x.x...x.x.", 28
    },
};
#define SONG_N ((int)(sizeof SONGS / sizeof SONGS[0]))

// ---------------------------------------------------------------- the sequencer
#define CH_KICK 0
#define CH_SNR 1
#define CH_HAT 2
#define CH_PRC 3
#define CH_BASS 4
#define CH_C0 5
#define CH_C1 6
#define CH_C2 7
#define CH_LEAD 8
#define CH_ARP 9
#define CH_VINYL 10

int fb_music_tune = -1;
static int on, step, acc, bass_t, chord_t, lead_t, arp_i, booted, vinyl_on;

static int tune_for(const char *name)
{
    if (!strcmp(name, "retail")) return 1;
    if (!strcmp(name, "arts")) return 2;
    if (!strcmp(name, "fashion")) return 3;
    if (!strcmp(name, "boardwalk")) return 4;
    if (!strcmp(name, "oldtown")) return 5;
    if (!strcmp(name, "mall")) return 6;
    if (!strcmp(name, "row")) return 7;
    return 0;
}
static void stop_music(void)
{
    for (int c = 0; c <= CH_VINYL; c++) snd_stop(c);
    bass_t = chord_t = lead_t = 0; vinyl_on = 0;
}
static void hit_drum(int ch, int id, int vel, int pan)
{
    const MtSmp *d = &drum[id];
    snd_sample_ch(ch, d->p, d->n, 0, MT_SR, vel, pan, 0);
}
static void play_bell(int ch, int midi, int vel, int pan)
{
    int hz = (int)((float)mt_hz[midi] * ((float)MT_SR / 1046.5f) + 0.5f);
    snd_sample_ch(ch, b_bell, sizeof b_bell, 0, hz, vel, pan, 0);
}
static void chord_fire(const FbSong *g, int bar)
{
    static const int8_t IV[5][4] = { { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 4, 7, 10 } };
    int cid = g->prog[bar & 3], root = cid & 15, ty = cid >> 4;
    if (ty > CT_DOM7) ty = CT_MAJ;
    int base = g->chord_voice == CV_SAW ? 60 + root : 48 + root;
    int n0, n1, n2;
    if (g->chord_voice == CV_SAW) { n0 = base + IV[ty][0]; n1 = base + IV[ty][1]; n2 = base + IV[ty][2]; }
    else { n0 = base + IV[ty][1]; n1 = base + IV[ty][2]; n2 = base + IV[ty][3]; }
    int lid = g->chord_voice == CV_SAW ? L_SAW : g->chord_voice == CV_PAD ? L_PAD : L_KEYS;
    int vol = g->chord_voice == CV_SAW ? 44 : 54;
    snd_sample_ch(CH_C0, loops[lid], MT_LN, 0, mt_hz[n0] * MT_LN, vol, 30, 1);
    snd_sample_ch(CH_C1, loops[lid], MT_LN, 0, mt_hz[n1] * MT_LN, vol, 64, 1);
    snd_sample_ch(CH_C2, loops[lid], MT_LN, 0, mt_hz[n2] * MT_LN, vol, 98, 1);
    chord_t = g->chord_hold;
}
static void song_step(void)
{
    const FbSong *g = &SONGS[fb_music_tune];
    int s = step, b32 = s & 31, b16 = s & 15, bar = (s >> 4) & 3;
    if (bass_t > 0 && --bass_t == 0) snd_stop(CH_BASS);
    if (chord_t > 0 && --chord_t == 0) { snd_stop(CH_C0); snd_stop(CH_C1); snd_stop(CH_C2); }
    if (lead_t > 0 && --lead_t == 0) snd_stop(CH_LEAD);
    // drums
    if (g->kick != 0xFF && g->pk[b32] == 'x') hit_drum(CH_KICK, g->kick, D_VOL[g->kick], D_PAN[g->kick]);
    if (g->snr != 0xFF && g->ps[b32] == 'x') hit_drum(CH_SNR, g->snr, D_VOL[g->snr], D_PAN[g->snr]);
    if (g->hat != 0xFF && g->ph[b32] == 'x') { int v = D_VOL[g->hat]; if (b16 & 1) v = v * 4 / 5; hit_drum(CH_HAT, g->hat, v, D_PAN[g->hat]); }
    if (g->prc != 0xFF && g->pp[b32] == 'x') hit_drum(CH_PRC, g->prc, D_VOL[g->prc], D_PAN[g->prc]);
    // bass (soundfont-style sub loop; hold a step longer than the 8th so sparse patterns ring)
    char bc = g->bass[b32];
    if (bc != '.') {
        int off = bc == 'o' ? 12 : bc == 'f' ? 7 : bc == 'l' ? -5 : 0;
        int root = g->prog[bar & 3] & 15;
        int m = 36 + root + off;
        if (m < 24) m += 12;
        if (m > 59) m -= 12;
        snd_sample_ch(CH_BASS, loops[L_SUB], MT_LN, 0, mt_hz[m] * MT_LN, 98, 64, 1);
        bass_t = 3;
    }
    // chords
    if (g->stab[b16] == 'x') chord_fire(g, bar);
    // lead melody
    int ln = g->lead[b32];
    if (ln != _) {
        int m = g->lead_base + ln;
        if (g->lead_voice == LV_BELL) { play_bell(CH_LEAD, m, 92, 76); lead_t = 0; }
        else {
            int lid = g->lead_voice == LV_KEYS ? L_KEYS : L_VOX;
            snd_sample_ch(CH_LEAD, loops[lid], MT_LN, 0, mt_hz[m] * MT_LN, g->lead_voice == LV_KEYS ? 88 : 90, 78, 1);
            lead_t = g->lead_hold;
        }
    }
    // bell arpeggio over the chord tones
    if (g->arp[b32] == 'x') {
        static const int8_t AI[5][4] = { { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 4, 7, 10 } };
        int cid = g->prog[bar & 3], root = cid & 15, ty = cid >> 4;
        if (ty > CT_DOM7) ty = CT_MAJ;
        int m = 48 + root + AI[ty][(arp_i++) & 3] + 24;
        if (m > 108) m -= 12;
        play_bell(CH_ARP, m, 58, (arp_i & 1) ? 34 : 94);
    }
}
static void song_tick(void)
{
    if (!on || fb_music_tune < 0) return;
    const FbSong *g = &SONGS[fb_music_tune];
    if (g->vinyl && !vinyl_on && MAILBOX->magic == MB_MAGIC_ARM7) {   // vinyl crackle bed; wait until the ARM7 is up
        snd_sample_ch(CH_VINYL, b_vinyl, sizeof b_vinyl, 0, MT_SR, g->vinyl, 64, 1);
        vinyl_on = 1;
    }
    acc += g->bpm;
    int sw = g->swing * 900 / 24;                     // same swing maths as the phonk sequencer
    int need = 900 + ((step & 1) ? -sw : sw);
    if (acc < need) return;
    acc -= need;
    step = (step + 1) & 63;
    song_step();
}

// ---------------------------------------------------------------- public API (fb.h; called from world.c / main.c)
void fb_music_boot(void)
{
    if (booted) return;
    booted = 1;
    mt_init();
    boot_drums();
    render_loop(L_KEYS, H_KEYS, sizeof H_KEYS);
    render_loop(L_PAD, H_PAD, sizeof H_PAD);
    render_loop(L_SAW, H_SAW, sizeof H_SAW);
    render_loop(L_VOX, H_VOX, sizeof H_VOX);
    render_loop(L_SUB, H_SUB, sizeof H_SUB);
    DC_FlushRange(loops, sizeof loops);
}
// tune comes in as district index + 1 (1..FB_DISTRICT_N); picks the district's "music" song (title uses 1 = town).
void fb_music(int tune)
{
    if (tune <= 0) { on = 0; fb_music_tune = -1; stop_music(); return; }
    int t = 0;
    if (tune >= 1 && tune <= FB_DISTRICT_N) t = tune_for(FB_DISTRICTS[tune - 1].music);
    if (t < 0 || t >= SONG_N) t = 0;
    if (on && fb_music_tune == t) return;            // the same song keeps playing
    stop_music();
    fb_music_tune = t;
    on = 1; step = 63; acc = 899; arp_i = 0;
}
void fb_music_tick(void) { song_tick(); }
// called every frame by input_scan (ui.c) before the frame's input is read
void sfx_tick(void) { fb_music_tick(); }
