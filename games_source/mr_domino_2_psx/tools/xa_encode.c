/*
 * xa_encode: WAV (37800 Hz, 16-bit stereo PCM) -> PlayStation CD-XA ADPCM sectors (2336 bytes per sector).
 *
 * The ADPCM encoder below is adapted from libpsxav (psxavenc) by Adrian "asie" Siekierka, Ben "GreaseMonkey"
 * Russell and spicyjpeg (zlib licence, https://github.com/spicyjpeg/psxavenc).  Output is the 2336-byte sector
 * form that mkpsxiso's <file type="mixed"> expects: 8-byte XA subheader (file, channel, submode 0x64 =
 * audio + Form2 + real-time, coding 0x01 = stereo 37800 Hz 4-bit) + 18 sound groups of 128 bytes (2016 stereo
 * samples = 53.33 ms of audio) + 20 zero bytes + EDC.
 *
 * usage: xa_encode <in.wav> <out.xa> <file_no> <chan_no>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define SHIFT_RANGE 12
#define ADPCM_FILTER_COUNT 4

static const int16_t filter_k1[ADPCM_FILTER_COUNT] = { 0, 60, 115, 98 };
static const int16_t filter_k2[ADPCM_FILTER_COUNT] = { 0, 0, -52, -55 };

typedef struct {
    int qerr;
    uint64_t mse;
    int prev1, prev2;
} chan_state_t;

typedef struct {
    chan_state_t left, right;
} enc_state_t;

static int find_min_shift(const chan_state_t *state, const int16_t *samples, int sample_limit,
                          int pitch, int filter) {
    int prev1 = state->prev1, prev2 = state->prev2;
    int k1 = filter_k1[filter], k2 = filter_k2[filter];
    int right_shift = 0;
    int32_t s_min = 0, s_max = 0;
    for (int i = 0; i < 28; i++) {
        int32_t raw_sample = (i >= sample_limit) ? 0 : samples[i * pitch];
        int32_t previous_values = (k1 * prev1 + k2 * prev2 + (1 << 5)) >> 6;
        int32_t sample = raw_sample - previous_values;
        if (sample < s_min) s_min = sample;
        if (sample > s_max) s_max = sample;
        prev2 = prev1;
        prev1 = raw_sample;
    }
    while (right_shift < SHIFT_RANGE && (s_max >> right_shift) > (+0x7FFF >> SHIFT_RANGE)) right_shift++;
    while (right_shift < SHIFT_RANGE && (s_min >> right_shift) < (-0x8000 >> SHIFT_RANGE)) right_shift++;
    return SHIFT_RANGE - right_shift;
}

static uint8_t attempt_to_encode(chan_state_t *outstate, const chan_state_t *instate,
                                 const int16_t *samples, int sample_limit, int pitch,
                                 uint8_t *data, int data_shift, int data_pitch,
                                 int filter, int sample_shift) {
    uint8_t sample_mask = 0x0F;      /* 4-bit: 0xFFFF >> 12 */
    uint8_t nondata_mask = (uint8_t)~(sample_mask << data_shift);
    int min_shift = sample_shift;
    int k1 = filter_k1[filter], k2 = filter_k2[filter];
    uint8_t hdr = (uint8_t)((min_shift & 0x0F) | (filter << 4));

    if (outstate != instate) memcpy(outstate, instate, sizeof(*outstate));
    outstate->mse = 0;

    for (int i = 0; i < 28; i++) {
        int32_t sample = ((i >= sample_limit) ? 0 : samples[i * pitch]) + outstate->qerr;
        int32_t previous_values = (k1 * outstate->prev1 + k2 * outstate->prev2 + (1 << 5)) >> 6;
        int32_t sample_enc = sample - previous_values;
        sample_enc <<= min_shift;
        sample_enc += (1 << (SHIFT_RANGE - 1));
        sample_enc >>= SHIFT_RANGE;
        if (sample_enc < (-0x8000 >> SHIFT_RANGE)) sample_enc = -0x8000 >> SHIFT_RANGE;
        if (sample_enc > (+0x7FFF >> SHIFT_RANGE)) sample_enc = +0x7FFF >> SHIFT_RANGE;
        sample_enc &= sample_mask;

        int32_t sample_dec = (int16_t)((sample_enc & sample_mask) << SHIFT_RANGE);
        sample_dec >>= min_shift;
        sample_dec += previous_values;
        if (sample_dec > +0x7FFF) sample_dec = +0x7FFF;
        if (sample_dec < -0x8000) sample_dec = -0x8000;
        int64_t sample_error = (int64_t)sample_dec - sample;

        data[i * data_pitch] = (uint8_t)((data[i * data_pitch] & nondata_mask) | (sample_enc << data_shift));
        outstate->mse += (uint64_t)sample_error * (uint64_t)sample_error;

        outstate->prev2 = outstate->prev1;
        outstate->prev1 = sample_dec;
    }
    return hdr;
}

static uint8_t encode(chan_state_t *state, const int16_t *samples, int sample_limit, int pitch,
                      uint8_t *data, int data_shift, int data_pitch) {
    chan_state_t proposed;
    uint64_t best_mse = ((uint64_t)1 << 50);
    int best_filter = 0, best_sample_shift = 0;

    for (int filter = 0; filter < ADPCM_FILTER_COUNT; filter++) {
        int true_min_shift = find_min_shift(state, samples, sample_limit, pitch, filter);
        int min_shift = true_min_shift - 1, max_shift = true_min_shift + 1;
        if (min_shift < 0) min_shift = 0;
        if (max_shift > SHIFT_RANGE) max_shift = SHIFT_RANGE;
        for (int sample_shift = min_shift; sample_shift <= max_shift; sample_shift++) {
            attempt_to_encode(&proposed, state, samples, sample_limit, pitch,
                              data, data_shift, data_pitch, filter, sample_shift);
            if (best_mse > proposed.mse) {
                best_mse = proposed.mse;
                best_filter = filter;
                best_sample_shift = sample_shift;
            }
        }
    }
    return attempt_to_encode(state, state, samples, sample_limit, pitch,
                             data, data_shift, data_pitch, best_filter, best_sample_shift);
}

/* One 128-byte sound group = 4 sub-blocks of 28 stereo frames: L and R nibbles share each data byte. */
static void encode_block_xa(const int16_t *pcm, int limit, uint8_t *data, enc_state_t *state) {
    data[0]  = encode(&state->left,  pcm,          limit,      2, data + 0x10, 0, 4);
    data[1]  = encode(&state->right, pcm + 1,      limit,      2, data + 0x10, 4, 4);
    data[2]  = encode(&state->left,  pcm + 56,     limit - 28, 2, data + 0x11, 0, 4);
    data[3]  = encode(&state->right, pcm + 57,     limit - 28, 2, data + 0x11, 4, 4);
    data[8]  = encode(&state->left,  pcm + 112,    limit - 56, 2, data + 0x12, 0, 4);
    data[9]  = encode(&state->right, pcm + 113,    limit - 56, 2, data + 0x12, 4, 4);
    data[10] = encode(&state->left,  pcm + 168,    limit - 84, 2, data + 0x13, 0, 4);
    data[11] = encode(&state->right, pcm + 169,    limit - 84, 2, data + 0x13, 4, 4);
}

static uint32_t edc_crc32(const uint8_t *data, int length) {
    uint32_t edc = 0;
    for (int i = 0; i < length; i++) {
        edc ^= data[i];
        for (int j = 0; j < 8; j++) edc = (edc >> 1) ^ (0xD8018001u * (edc & 1u));
    }
    return edc;
}

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

int main(int argc, char **argv) {
    if (argc != 5) { fprintf(stderr, "usage: xa_encode <in.wav> <out.xa> <file_no> <chan_no>\n"); return 1; }
    int file_no = atoi(argv[3]), chan_no = atoi(argv[4]);
    if (file_no < 0 || file_no > 255 || chan_no < 0 || chan_no > 31) { fprintf(stderr, "bad file/channel\n"); return 1; }

    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("in.wav"); return 1; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *w = malloc((size_t)sz);
    if (!w || fread(w, 1, (size_t)sz, f) != (size_t)sz) { fprintf(stderr, "read error\n"); return 1; }
    fclose(f);
    if (sz < 44 || memcmp(w, "RIFF", 4) || memcmp(w + 8, "WAVE", 4)) { fprintf(stderr, "not a WAV file\n"); return 1; }

    int fmt = 0, ch = 0, sr = 0, bps = 0;
    const uint8_t *data = NULL;
    uint32_t dlen = 0;
    long p = 12;
    while (p + 8 <= sz) {
        uint32_t cl = rd32(w + p + 4);
        if (!memcmp(w + p, "fmt ", 4) && cl >= 16) {
            fmt = rd16(w + p + 8); ch = rd16(w + p + 10); sr = (int)rd32(w + p + 12); bps = rd16(w + p + 22);
        } else if (!memcmp(w + p, "data", 4)) {
            data = w + p + 8;
            dlen = cl;
            if (p + 8 + (long)dlen > sz) dlen = (uint32_t)(sz - (p + 8));
            break;
        }
        p += 8 + (long)cl + (cl & 1);
    }
    if (!data || fmt != 1 || ch != 2 || sr != 37800 || bps != 16) {
        fprintf(stderr, "xa_encode: need 37800 Hz 16-bit stereo PCM WAV (got fmt %d ch %d sr %d bps %d)\n", fmt, ch, sr, bps);
        return 1;
    }

    int64_t frames = dlen / 4;
    const int16_t *pcm = (const int16_t *)data;
    FILE *o = fopen(argv[2], "wb");
    if (!o) { perror("out.xa"); return 1; }

    enc_state_t st;
    memset(&st, 0, sizeof(st));
    uint8_t sector[2336];
    int64_t sectors = 0;
    for (int64_t off = 0; off < frames; off += 2016) {
        memset(sector, 0, sizeof(sector));
        sector[0] = (uint8_t)file_no;
        sector[1] = (uint8_t)chan_no;
        sector[2] = 0x64;                 /* audio + Form2 + real-time */
        sector[3] = 0x01;                 /* stereo, 37800 Hz, 4-bit */
        memcpy(sector + 4, sector, 4);
        int64_t avail = frames - off;
        if (avail > 2016) avail = 2016;
        int limit = (int)avail * 2;
        for (int g = 0; g < 18; g++) {
            uint8_t *blk = sector + 8 + g * 128;
            encode_block_xa(pcm + (off + g * 112) * 2, limit - g * 224, blk, &st);
            memcpy(blk + 4, blk, 4);
            memcpy(blk + 12, blk + 8, 4);
        }
        uint32_t edc = edc_crc32(sector, 2332);
        sector[2332] = (uint8_t)edc;
        sector[2333] = (uint8_t)(edc >> 8);
        sector[2334] = (uint8_t)(edc >> 16);
        sector[2335] = (uint8_t)(edc >> 24);
        if (fwrite(sector, 1, 2336, o) != 2336) { fprintf(stderr, "write error\n"); return 1; }
        sectors++;
    }
    fclose(o);
    fprintf(stderr, "xa_encode: %s -> %s, %lld frames, %lld sectors (channel %d)\n",
            argv[1], argv[2], (long long)frames, (long long)sectors, chan_no);
    return 0;
}
