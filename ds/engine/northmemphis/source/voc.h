// Copied unchanged from ds/engine/sigil/source for the Crypt Studio in ds/engine/northmemphis.
// MEMPHIS SIGIL vocal take codec: 4-bit IMA-ADPCM in 1024-sample seek blocks. Pure C, no hardware calls, host-tested.
// Each block is 516 bytes: int16 predictor, u8 step index, u8 pad, then 512 bytes of nibbles (low nibble = first sample).
// The header stores the predictor and step index at the START of the block, so every block decodes on its own
// (seeking, trimming and reversing by block are cheap). A 60-second 6 kHz take is 352 blocks = 181,632 bytes;
// the same take as 8-bit PCM would be 360,000 bytes.
#pragma once
#include <stdint.h>
#include <string.h>

#define VOC_RATES 4
static const uint16_t VOC_RATE[VOC_RATES] = { 6000, 4000, 8000, 3000 };   // vocal_rate_mode 0..3
#define VOC_MAXSEC 60
#define VOC_BLOCK 1024
#define VOC_ABLOCK 512
#define VOC_BBYTES (4 + VOC_ABLOCK)
#define VOC_SLOT_MAX 190000                                          // bytes of encoded audio that fit one save slot
#define VOC_MAXBLOCKS (VOC_SLOT_MAX / VOC_BBYTES)                    // 368 blocks = 376,832 samples
#define VOC_MAXBYTES (VOC_MAXBLOCKS * VOC_BBYTES)                    // 189,888 bytes
#define VOC_MAXSAMP (VOC_MAXBLOCKS * VOC_BLOCK)

static const int16_t VOC_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};
static const int8_t VOC_INDEX[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };

static inline int voc_ima_enc(int16_t *pred, int8_t *idx, int s)
{
    int step = VOC_STEP[*idx], diff = s - *pred, code = 0, delta = step >> 3;
    if (diff < 0) { code = 8; diff = -diff; }
    if (diff >= step) { code |= 4; diff -= step; delta += step; }
    if (diff >= (step >> 1)) { code |= 2; diff -= step >> 1; delta += step >> 1; }
    if (diff >= (step >> 2)) { code |= 1; delta += step >> 2; }
    int p = *pred + ((code & 8) ? -delta : delta);
    if (p > 32767) p = 32767; else if (p < -32768) p = -32768;
    *pred = (int16_t)p;
    int ix = *idx + VOC_INDEX[code & 7];
    if (ix < 0) ix = 0; else if (ix > 88) ix = 88;
    *idx = (int8_t)ix;
    return code;
}

static inline int voc_ima_dec(int16_t *pred, int8_t *idx, int code)
{
    int step = VOC_STEP[*idx], delta = step >> 3;
    if (code & 4) delta += step;
    if (code & 2) delta += step >> 1;
    if (code & 1) delta += step >> 2;
    int p = *pred + ((code & 8) ? -delta : delta);
    if (p > 32767) p = 32767; else if (p < -32768) p = -32768;
    *pred = (int16_t)p;
    int ix = *idx + VOC_INDEX[code & 7];
    if (ix < 0) ix = 0; else if (ix > 88) ix = 88;
    *idx = (int8_t)ix;
    return p;
}

// Streaming encoder: feed signed 8-bit samples, it emits a 516-byte block whenever 1024 samples are full.
typedef struct {
    uint8_t *out;
    int cap, len, nblocks, overflow, fill;
    int16_t pred;
    int8_t idx;
    int8_t buf[VOC_BLOCK];
    uint32_t nsamples;
} VocEnc;

static void voc_enc_init(VocEnc *e, uint8_t *out, int cap)
{
    memset(e, 0, sizeof *e);
    e->out = out; e->cap = cap;
    e->pred = 0; e->idx = 0;
}

static void voc_enc_emit(VocEnc *e)
{
    if (e->overflow) { e->fill = 0; return; }
    if (e->len + VOC_BBYTES > e->cap) { e->overflow = 1; e->fill = 0; return; }
    if (e->nblocks == 0 && e->pred == 0 && e->idx == 0) { e->pred = (int16_t)((int)e->buf[0] << 8); e->idx = 16; }   // start on the first sample, no big-step overshoot
    uint8_t *b = e->out + e->len;
    b[0] = (uint8_t)(e->pred & 255); b[1] = (uint8_t)((uint16_t)e->pred >> 8); b[2] = (uint8_t)e->idx; b[3] = 0;
    for (int i = 0; i < VOC_BLOCK; i += 2)
    {
        int lo = voc_ima_enc(&e->pred, &e->idx, (int)e->buf[i] << 8);
        int hi = voc_ima_enc(&e->pred, &e->idx, (int)e->buf[i + 1] << 8);
        b[4 + (i >> 1)] = (uint8_t)(lo | (hi << 4));
    }
    e->len += VOC_BBYTES; e->nblocks++;
}

// returns how many samples were taken (all of them unless the output buffer is full)
static int voc_enc_feed(VocEnc *e, const int8_t *pcm, int n)
{
    int k = 0;
    while (k < n && !e->overflow)
    {
        int room = VOC_BLOCK - e->fill, take = n - k;
        if (take > room) take = room;
        memcpy(e->buf + e->fill, pcm + k, (size_t)take);
        e->fill += take; k += take; e->nsamples += (uint32_t)take;
        if (e->fill == VOC_BLOCK) { voc_enc_emit(e); e->fill = 0; }
    }
    return k;
}

// pad the last partial block with silence and emit it; returns bytes written, or -1 if the buffer overflowed
static int voc_enc_finish(VocEnc *e)
{
    if (e->fill > 0 && !e->overflow)
    {
        memset(e->buf + e->fill, 0, (size_t)(VOC_BLOCK - e->fill) * sizeof e->buf[0]);
        e->fill = VOC_BLOCK;
        voc_enc_emit(e);
        e->fill = 0;
    }
    return e->overflow ? -1 : e->len;
}

// decode whole blocks; returns samples written (capped at max)
static int voc_decode(const uint8_t *in, int len, int8_t *out, int max)
{
    int nblocks = len / VOC_BBYTES, o = 0;
    for (int b = 0; b < nblocks; b++)
    {
        const uint8_t *p = in + b * VOC_BBYTES;
        int16_t pred = (int16_t)(uint16_t)(p[0] | p[1] << 8);
        int8_t idx = (int8_t)p[2];
        if (idx < 0) idx = 0; else if (idx > 88) idx = 88;
        for (int i = 0; i < VOC_ABLOCK; i++)
        {
            uint8_t v = p[4 + i];
            int a = voc_ima_dec(&pred, &idx, v & 15) >> 8;
            int c = voc_ima_dec(&pred, &idx, v >> 4) >> 8;
            if (a > 127) a = 127; else if (a < -128) a = -128;
            if (c > 127) c = 127; else if (c < -128) c = -128;
            if (o < max) out[o++] = (int8_t)a;
            if (o < max) out[o++] = (int8_t)c;
        }
    }
    return o;
}
