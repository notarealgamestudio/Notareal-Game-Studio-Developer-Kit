// Copied unchanged from ds/engine/sigil/source for the Crypt Studio in ds/engine/northmemphis.
// MEMPHIS SIGIL Crypt Keys: 20 short looped waveforms (12 melody presets + 8 bass voices), pure integer maths,
// host-testable and mirrored in kit/nrsigil.js S.keys(). Each row of KEY_HARM is eight harmonic weights (0..100),
// or all zero for a filtered-noise voice.
#pragma once
#include <stdint.h>
#include "synth.h"
static const uint8_t KEY_HARM[20][8] = {
    { 100, 50, 30, 20, 10, 6, 3, 2 }, { 100, 80, 60, 0, 40, 0, 0, 20 }, { 100, 30, 60, 20, 25, 10, 10, 5 }, { 100, 70, 55, 45, 35, 25, 18, 10 }, { 100, 0, 0, 60, 0, 0, 45, 35 }, { 100, 40, 10, 0, 0, 0, 0, 0 },
    { 80, 100, 50, 30, 15, 0, 10, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0 }, { 100, 100, 0, 50, 0, 30, 0, 0 }, { 100, 15, 40, 5, 12, 0, 3, 0 }, { 100, 60, 0, 25, 0, 10, 0, 0 }, { 60, 100, 70, 90, 50, 40, 30, 20 },
    { 100, 0, 0, 0, 0, 0, 0, 0 }, { 100, 50, 33, 25, 20, 16, 14, 12 }, { 100, 60, 0, 0, 0, 0, 0, 0 }, { 100, 0, 50, 0, 30, 0, 20, 0 }, { 100, 0, 33, 0, 20, 0, 14, 0 }, { 100, 50, 33, 25, 20, 16, 14, 12 }, { 100, 70, 90, 40, 50, 20, 25, 10 }, { 100, 80, 70, 60, 50, 40, 40, 30 } };
static void keys_build(int8_t kw[20][128])
{
    SyRng r = { 0x51C0FFEEu };
    for (int v = 0; v < 20; v++)
    {   int sw = 0, mx = 1, tmp[128]; for (int h = 0; h < 8; h++) sw += KEY_HARM[v][h]; int lp = 0;
        for (int i = 0; i < 128; i++)
        {   int a = 0;
            if (sw) { for (int h = 0; h < 8; h++) if (KEY_HARM[v][h]) a += KEY_HARM[v][h] * (sy_osc((uint32_t)(i * (h + 1)) << 25) >> 4); a = a / sw; }
            else { int n = sy_noise(&r) >> 1; lp += (n - lp) >> 2; a = lp >> 1; }
            if (v == 17 || v == 19) a = a * 3;
            tmp[i] = a; if (a > mx) mx = a; if (-a > mx) mx = -a; }
        for (int i = 0; i < 128; i++) { int o = tmp[i] * 110 / mx; kw[v][i] = (int8_t)(o > 127 ? 127 : o < -128 ? -128 : o); }
    }
}
