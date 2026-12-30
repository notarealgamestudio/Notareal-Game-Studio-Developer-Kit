// Host test for ds/engine/northmemphis/source/tape_dsp.c: the lo-fi tape chain warps more as FEAR rises (MS-22).
// The check is numeric (noise floor, pitch drift, dropouts), not a claim about how it sounds.
// Build: gcc -O2 -o /tmp/test_tape_dsp ds/tests/test_tape_dsp.c -lm && /tmp/test_tape_dsp
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../engine/northmemphis/source/tape_dsp.c"

static int fails;
#define CHECK(c, msg) do { if (c) printf("ok   %s\n", msg); else { printf("FAIL %s\n", msg); fails++; } } while (0)

static long zero_cross(const short *b, int n)
{
    long c = 0;
    for (int i = 1; i < n; i++) if (b[i - 1] <= 0 && b[i] > 0) c++;
    return c;
}

int main(void)
{
    TapeDsp p0, p5, mid; tape_dsp_params(0, &p0); tape_dsp_params(5, &p5); tape_dsp_params(3, &mid);
    CHECK(p0.hiss < mid.hiss && mid.hiss < p5.hiss, "hiss rises with FEAR (10 -> 55 -> 85 %)");
    CHECK(p0.wow < mid.wow && mid.wow < p5.wow, "wow rises with FEAR (0 -> 12 -> 25 permille)");
    CHECK(p0.dropouts == 0 && mid.dropouts == 2 && p5.dropouts == 6, "dropouts rise with FEAR (0 -> 2 -> 6 per min)");
    CHECK(p0.pitch == 0 && p5.pitch == -5, "pitch drops to -5 semitones at FEAR 5");
    CHECK(p0.crush == 8 && p5.crush == 6, "bit crush drops to 6 bits at FEAR 5");

    int n = 60 * TAPE_SR;                                  /* one minute at 8 kHz */
    short *a = malloc((size_t)n * sizeof(short)), *b = malloc((size_t)n * sizeof(short)), *clean = malloc((size_t)n * sizeof(short));
    if (!a || !b || !clean) return 2;
    for (int i = 0; i < n; i++) clean[i] = (short)(12000.0 * sin(2.0 * 3.14159265358979 * 220.0 * i / TAPE_SR));
    memcpy(a, clean, (size_t)n * sizeof(short)); memcpy(b, clean, (size_t)n * sizeof(short));
    unsigned s0 = 12345u, s5 = 12345u;
    int d0 = tape_dsp_run(a, n, &p0, &s0);
    int d5 = tape_dsp_run(b, n, &p5, &s5);
    CHECK(d0 == 0, "FEAR 0 leaves the channel whole");
    CHECK(d5 >= 5 && d5 <= 7, "FEAR 5 drops the channel about 6 times in a minute");

    double e0 = 0, e5 = 0;
    for (int i = 0; i < n; i++) {
        double x0 = (double)a[i] - clean[i], x5 = (double)b[i] - clean[i];
        e0 += x0 * x0; e5 += x5 * x5;
    }
    double rms0 = sqrt(e0 / n), rms5 = sqrt(e5 / n);
    printf("     noise floor rms: FEAR 0 %.0f, FEAR 5 %.0f\n", rms0, rms5);
    CHECK(rms5 > rms0 * 3.0, "FEAR 5 noise floor is much higher than FEAR 0");

    CHECK(zero_cross(a, n) == zero_cross(clean, n), "FEAR 0 keeps the track pitch");
    /* pitch drift: the FEAR 5 resampler and wow, with hiss and dropout off so the tone's cycles can be counted */
    TapeDsp q5 = p5; q5.hiss = 0; q5.crush = 8; q5.dropouts = 0;
    short *c = malloc((size_t)n * sizeof(short));
    if (!c) return 2;
    memcpy(c, clean, (size_t)n * sizeof(short));
    unsigned s5b = 12345u;
    tape_dsp_run(c, n, &q5, &s5b);
    long z0 = zero_cross(clean, n), z5 = zero_cross(c, n);
    printf("     cycles in a minute: clean %ld, FEAR 5 pitch+wow %ld\n", z0, z5);
    CHECK(z5 < z0 * 0.85, "FEAR 5 pitch drifts down (screwed tape)");
    free(c);

    free(a); free(b); free(clean);
    printf(fails ? "FAILED %d\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
