// North Memphis death sound bank (MS-28): eight original death effects, one per master/crew (masters.h order).
// Pure integer maths, no hardware calls, so the same file runs on the DS and in ds/tests/test_death.c.
// 8000 Hz signed 16-bit output (+-30000); the street converts it to 8-bit PCM and the studio uses it as a
// recorded sample. Mirrored in ds/kit/nrsigil.js (S.death) for the editor preview.
#pragma once
#include <stdint.h>
#define DSFX_N 8
#define DSFX_HZ 8000
#define DSFX_LEN 8000          // 1.0 s at 8 kHz
static const char *const DSFX_NAME[DSFX_N] = {
    "GRUNT", "SCREAM", "GURGLE", "COUGH", "WAIL", "YELP", "THUD", "GASP"
};
static const char *const DSFX_SHORT[DSFX_N] = {
    "GRUNT", "SCREM", "GRGL", "COUGH", "WAIL", "YELP", "THUD", "GASP"
};

static int16_t dx_lut[256];
static int dx_lut_ok;
static void dx_init(void)
{
    if (dx_lut_ok) return;
    dx_lut_ok = 1;
    for (int i = 0; i < 256; i++) {          // Bhaskara sine, same integer form as synth.h
        int x = i < 128 ? i : i - 128, u = x * (128 - x);
        int s = (int)((int64_t)32767 * 16 * u / (81920 - 4 * u));
        dx_lut[i] = (int16_t)(i < 128 ? s : -s);
    }
}
static inline int dx_sin(uint32_t ph) { return dx_lut[ph >> 24]; }
static inline uint32_t dx_inc(int hz)
{
    if (hz < 1) hz = 1;
    return (uint32_t)(((uint64_t)(uint32_t)hz << 32) / DSFX_HZ);
}
static inline int dx_saw(uint32_t ph) { return (int)(ph >> 16) - 32768; }
static inline int dx_noise(uint32_t *s)
{
    *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5;
    return (int)(int16_t)(*s >> 8);
}
static inline int dx_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int dx_active(int id)
{
    switch (id) { case 0: return 3400; case 1: return 6600; case 2: return 6000; case 3: return 2200;
                  case 4: return DSFX_LEN; case 5: return 1300; case 6: return 4200; default: return 7400; }
}

// id: 0 GRUNT, 1 SCREAM, 2 GURGLE, 3 COUGH, 4 WAIL, 5 YELP, 6 THUD, 7 GASP
static void dsfx_render(int id, int16_t *o, int n)
{
    dx_init();
    if (id < 0 || id >= DSFX_N) id = 0;
    int active = dx_active(id);
    uint32_t ph = 0, ph2 = 0, vib = 0, rng = 0x9E3779B9u + (uint32_t)id * 2654435761u;
    int lp = 0, prev = 0;
    for (int i = 0; i < n; i++) {
        int v = 0, env = 256;
        if (i >= active) { o[i] = 0; continue; }
        switch (id) {
        case 0: {   /* GRUNT: low chest grunt, falls 125 -> 78 Hz, 0.43 s */
            int hz = 125 - i * 47 / active;
            ph += dx_inc(hz);
            int w = dx_saw(ph); lp += (w - lp) >> 2;
            vib += dx_inc(28);
            int nz = dx_noise(&rng);
            v = lp * 3 / 4 + (nz >> 3) * (80 + (dx_sin(vib) >> 9)) / 256;
            env = i < 50 ? i * 256 / 50 : 256 * (active - i) / (active - 50);
            break; }
        case 1: {   /* SCREAM: high cry, 520 -> 780 -> 430 Hz with vibrato, 0.83 s */
            int hz = i < 600 ? 520 + i * 260 / 600 : 780 - (i - 600) * 350 / (active - 600);
            vib += dx_inc(8);
            hz += (dx_sin(vib) * 10) >> 15;
            ph += dx_inc(hz);
            int a = dx_sin(ph), b = dx_sin(ph * 2), c = dx_saw(ph);
            v = a * 3 / 4 + b / 4 + c / 5;
            v += dx_noise(&rng) >> 4;
            env = i < 80 ? i * 256 / 80 : (i < 4800 ? 256 : 256 * (active - i) / (active - 4800));
            break; }
        case 2: {   /* GURGLE: low bubbling throat, 68 Hz through a noise gate, 0.75 s */
            ph += dx_inc(68);
            ph2 += dx_inc(172);
            int nz = dx_noise(&rng);
            lp += (nz - lp) >> 4;
            int g = dx_clamp((lp >> 8) + 128, 24, 255);
            v = dx_sin(ph) * 5 / 6;
            v = (v * g) >> 8;
            v += (dx_sin(ph2) * g >> 8) / 4;
            v += (nz >> 5) * (256 - g) / 1024;
            env = i < 60 ? i * 256 / 60 : 256 * (active - i) / (active - 60);
            break; }
        case 3: {   /* COUGH: three sharp wet coughs, 0.28 s */
            int a = -1, b = -1;
            if (i < 420) { a = 0; b = 420; }
            else if (i >= 760 && i < 1180) { a = 760; b = 1180; }
            else if (i >= 1580) { a = 1580; b = 2200; }
            if (a >= 0) {
                int nz = dx_noise(&rng);
                int hp = nz - prev; prev = nz;
                ph += dx_inc(108);
                int w = dx_saw(ph); lp += (w - lp) >> 1;
                int k = i - a, len = b - a;
                env = k < 14 ? k * 256 / 14 : 256 * (len - k) / len;
                v = hp / 3 + lp / 4;
            } else env = 0;
            break; }
        case 4: {   /* WAIL: long falling cry, 440 -> 170 Hz with slow vibrato, 1.0 s */
            int hz = 440 - i * 270 / active;
            vib += dx_inc(6);
            hz += (dx_sin(vib) * 16) >> 15;
            ph += dx_inc(hz);
            int s = dx_sin(ph), w = dx_saw(ph);
            lp += (w - lp) >> 3;
            v = s * 3 / 4 + lp / 3;
            v += dx_noise(&rng) >> 4;
            env = i < 350 ? i * 256 / 350 : (i < 1100 ? 256 : 256 * (active - i) / (active - 1100));
            break; }
        case 5: {   /* YELP: short high yelp, 980 -> 600 Hz, 0.16 s */
            int hz = 980 - i * 380 / active;
            ph += dx_inc(hz);
            v = (dx_sin(ph) + dx_sin(ph * 2) / 4) * 3 / 4;
            v += dx_noise(&rng) >> 5;
            env = i < 20 ? i * 256 / 20 : 256 * (active - i) / (active - 20);
            break; }
        case 6: {   /* THUD: short cry then the body hits the ground, 0.53 s */
            if (i < 700) {
                int hz = 300 - i * 160 / 700;
                ph += dx_inc(hz);
                v = dx_saw(ph) / 2 + dx_sin(ph) / 2;
                env = (i < 20 ? i * 256 / 20 : 256 * (700 - i) / 680) * 3 / 4;
            } else {
                int k = i - 700;
                int hz = 52 + (k < 300 ? (300 - k) / 10 : 0);
                ph += dx_inc(hz);
                int nz = dx_noise(&rng);
                lp += (nz - lp) >> 2;
                v = dx_sin(ph) * 3 / 4 + (lp >> 2);
                env = 256 * (active - i) / (active - 700);
                if (k < 120) env = env * k / 120;
            }
            break; }
        default: {  /* GASP: dry inhale then a fading exhale, 0.93 s */
            int nz = dx_noise(&rng);
            if (i < 2600) {
                int hp = nz - prev; prev = nz;
                v = hp / 3;
                env = i < 220 ? i * 256 / 220 : 256 * (2600 - i) / 2380;
            } else if (i < 3600) { env = 0; v = 0; }
            else {
                lp += (nz - lp) >> 2;
                ph += dx_inc(138);
                v = (lp >> 1) + dx_sin(ph) / 6;
                env = 256 * (active - i) / (active - 3600);
                if (i - 3600 < 100) env = env * (i - 3600) / 100;
            }
            break; }
        }
        if (env < 0) env = 0; if (env > 256) env = 256;
        int s = (v * env) >> 8;
        o[i] = (int16_t)dx_clamp(s, -30000, 30000);
    }
    for (int i = active < n ? active : n; i < n; i++) o[i] = 0;
}
