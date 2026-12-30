// Host test for ds/engine/northmemphis/source/death_sfx.h: the eight death sounds (MS-28).
// Build: gcc -O2 -o /tmp/test_death ds/tests/test_death.c && /tmp/test_death
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../engine/northmemphis/source/death_sfx.h"

static int fails;
#define CHECK(c, msg) do { if (c) printf("ok   %s\n", msg); else { printf("FAIL %s\n", msg); fails++; } } while (0)

static int16_t buf[DSFX_N][DSFX_LEN];
static int8_t q[DSFX_N][DSFX_LEN];
static int peak[DSFX_N], active[DSFX_N], rms[DSFX_N], zc[DSFX_N];

int main(void)
{
    CHECK(DSFX_N == 8 && DSFX_LEN == 8000 && DSFX_HZ == 8000, "8 death sounds, 1 s at 8 kHz");
    for (int k = 0; k < DSFX_N; k++) {
        dsfx_render(k, buf[k], DSFX_LEN);
        int pk = 0, act = 0, z = 0;
        double e = 0;
        for (int i = 0; i < DSFX_LEN; i++) {
            int a = buf[k][i] < 0 ? -buf[k][i] : buf[k][i];
            if (a > pk) pk = a;
            int v = buf[k][i] >> 8; if (v > 127) v = 127; if (v < -128) v = -128;
            q[k][i] = (int8_t)v;
            int av = v < 0 ? -v : v;
            if (av > 6) act = i + 1;
            if (i && ((v < 0) != (q[k][i - 1] < 0))) z++;
            e += (double)v * v;
        }
        peak[k] = pk; active[k] = act; rms[k] = (int)sqrt(e / DSFX_LEN); zc[k] = z;
        printf("  %d %-6s peak %5d active %4d rms %3d zc %4d\n", k, DSFX_NAME[k], pk, act, rms[k], z);
        char m[64];
        snprintf(m, sizeof m, "%s renders at a usable level (peak %d, %d samples)", DSFX_NAME[k], pk, act);
        CHECK(pk >= 6000 && pk <= 30000 && act > 1000 && rms[k] > 8, m);
    }
    for (int k = 0; k < DSFX_N; k++) {
        int16_t b2[DSFX_LEN];
        dsfx_render(k, b2, DSFX_LEN);
        char m[64]; snprintf(m, sizeof m, "%s is deterministic", DSFX_NAME[k]);
        CHECK(memcmp(buf[k], b2, sizeof b2) == 0, m);
    }
    /* every pair differs clearly in its 8-bit waveform or in its pitch range */
    int minpair = 1 << 30, worst_a = 0, worst_b = 0, same = 0;
    for (int a = 0; a < DSFX_N; a++) for (int b = a + 1; b < DSFX_N; b++) {
        long d = 0;
        for (int i = 0; i < DSFX_LEN; i++) { int x = q[a][i] - q[b][i]; d += x < 0 ? -x : x; }
        int md = (int)(d / DSFX_LEN);
        int zr = zc[a] > zc[b] ? zc[a] * 10 / (zc[b] ? zc[b] : 1) : zc[b] * 10 / (zc[a] ? zc[a] : 1);
        if (md < 14 && zr < 20) { same++; printf("  close pair %s/%s: mean diff %d, zc ratio %d/10\n", DSFX_NAME[a], DSFX_NAME[b], md, zr); }
        if (md < minpair) { minpair = md; worst_a = a; worst_b = b; }
    }
    char pm[96]; snprintf(pm, sizeof pm, "all 8 death sounds are distinct (closest waveform pair %s/%s, mean diff %d)", DSFX_NAME[worst_a], DSFX_NAME[worst_b], minpair);
    CHECK(same == 0 && minpair >= 6, pm);
    int zmin = 1 << 30, zmax = 0, amin = 1 << 30, amax = 0;
    for (int k = 0; k < DSFX_N; k++) { if (zc[k] < zmin) zmin = zc[k]; if (zc[k] > zmax) zmax = zc[k]; if (active[k] < amin) amin = active[k]; if (active[k] > amax) amax = active[k]; }
    printf("  zc range %d..%d, active range %d..%d\n", zmin, zmax, amin, amax);
    CHECK(zmax > zmin * 3 && amax > amin * 3, "the bank spans low and high voices and short and long deaths");
    CHECK(active[5] < 1400 && active[4] > 7000, "YELP is short and WAIL runs most of the second");

    printf(fails ? "FAILED %d\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
