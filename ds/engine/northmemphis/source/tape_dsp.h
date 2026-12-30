#ifndef TAPE_DSP_H
#define TAPE_DSP_H
/* NORTH MEMPHIS - the lo-fi tape chain that makes the sound "haunted": sample-rate crush, bit crush,
 * hiss noise floor, wow (pitch wobble), dropouts (one side cuts out) and a screwed pitch.
 * FEAR 0..5 drives the chain (docs/plan/NORTH_MEMPHIS_REPLAN.md section 4a / 5).
 * Plain C, no NDS calls: ds/tests/test_tape_dsp.c builds it on the host.
 * Buffers are treated as 8 kHz mono int16 samples. */
#define TAPE_SR 8000
typedef struct { int hiss, wow, dropouts, pitch, crush; } TapeDsp;   /* hiss %, wow permille, dropouts per min, pitch semitones, bits */
void tape_dsp_params(int fear, TapeDsp *p);
int  tape_dsp_run(short *buf, int n, const TapeDsp *p, unsigned *state);   /* returns the dropout count */
#endif
