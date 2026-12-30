// NORTH MEMPHIS - the lo-fi tape chain (hiss, wobble, crush, dropouts, screwed pitch). See tape_dsp.h.
// The output is built in a scratch buffer and copied back, so the resampler reads the original signal.
#include "tape_dsp.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

static const int HISS[6] = { 10, 25, 40, 55, 70, 85 };
static const int WOW[6] = { 0, 4, 8, 12, 18, 25 };          /* per-mille of the sample rate */
static const int DROP[6] = { 0, 0, 1, 2, 4, 6 };            /* dropouts per minute */
static const int PITCH[6] = { 0, -1, -2, -3, -4, -5 };      /* semitones */
static const int CRUSH[6] = { 8, 8, 7, 7, 6, 6 };           /* output bits */

void tape_dsp_params(int fear, TapeDsp *p)
{
    if (!p) return;
    if (fear < 0) fear = 0; if (fear > 5) fear = 5;
    p->hiss = HISS[fear]; p->wow = WOW[fear]; p->dropouts = DROP[fear];
    p->pitch = PITCH[fear]; p->crush = CRUSH[fear];
}

static unsigned lcg(unsigned *s)
{
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

#define TAPE_SCRATCH 16384
#define TAPE_DROP_LEN 600
static short scratch[TAPE_SCRATCH];

int tape_dsp_run(short *buf, int n, const TapeDsp *p, unsigned *state)
{
    if (!buf || n <= 0 || !p) return 0;
    unsigned s = state ? *state : 0x2545F491u;
    if (!s) s = 1;

    int bits = p->crush; if (bits < 4) bits = 4; if (bits > 8) bits = 8;
    int q = 1 << (16 - bits);
    int hold = bits <= 6 ? 3 : bits == 7 ? 2 : 1;
    int hiss = p->hiss; if (hiss < 0) hiss = 0; if (hiss > 100) hiss = 100;

    double step = p->pitch ? pow(2.0, (double)p->pitch / 12.0) : 1.0;   /* -5 st reads slower: lower */
    double wowdepth = (double)p->wow * TAPE_SR / 1000.0;
    double phase = 0.0, wstep = 2.0 * 3.14159265358979 * 0.7 / TAPE_SR;

    int per = p->dropouts > 0 ? (60 * TAPE_SR) / p->dropouts : 0;
    long drop_at = per ? per / 2 : -1;
    int drops = 0;
    int held = 0, held_slot = -1;

    short *outp = scratch, *allocd = 0;
    if (n > TAPE_SCRATCH) {
        allocd = (short *)malloc((size_t)n * sizeof(short));
        if (!allocd) return 0;
        outp = allocd;
    }

    for (int i = 0; i < n; i++) {
        int v;
        if (step == 1.0 && wowdepth <= 0.0) {
            v = buf[i];
        } else {
            double sp = (double)i * step + (wowdepth > 0.0 ? sin(phase) * wowdepth : 0.0);
            int i0 = (int)sp;
            double fr = sp - (double)i0;
            if (i0 < 0) { i0 = 0; fr = 0.0; }
            if (i0 >= n - 1) { i0 = n - 2; if (i0 < 0) i0 = 0; fr = 0.0; }
            int i1 = i0 + 1 < n ? i0 + 1 : i0;
            int a = buf[i0], b = buf[i1];
            v = (int)((double)a + ((double)b - (double)a) * fr);
            if (wowdepth > 0.0) phase += wstep * step;
        }
        int slot = hold > 0 ? i / hold : i;
        if (slot == held_slot) v = held; else { held = v; held_slot = slot; }
        if (q > 1) v = (v / q) * q;
        if (hiss) v += ((int)(lcg(&s) % 2001u) - 1000) * hiss / 55;
        if (drop_at >= 0 && i >= drop_at && i < drop_at + TAPE_DROP_LEN) {
            v = (int)(lcg(&s) % 2001u) - 1000;           /* one channel cuts out to a thin hiss */
            if (i == drop_at) drops++;
        } else if (drop_at >= 0 && i >= drop_at + TAPE_DROP_LEN) {
            drop_at += per;
        }
        if (v > 32767) v = 32767; if (v < -32768) v = -32768;
        outp[i] = (short)v;
    }
    memcpy(buf, outp, (size_t)n * sizeof(short));
    if (allocd) free(allocd);
    if (state) *state = s;
    return drops;
}
