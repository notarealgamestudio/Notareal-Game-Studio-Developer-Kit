/* vag_encode: 44100 Hz stereo 16-bit PCM WAV -> PlayStation SPU ADPCM stream for CD streaming.
 *
 * Output layout (raw, no VAG file header; src/bgm.h carries the offsets and sizes):
 *   for every chunk:  4096 bytes left channel (256 blocks of 16 bytes)
 *                     4096 bytes right channel
 * One chunk is 8192 bytes = 4 CD sectors = 256 * 28 = 7168 samples per channel (0.16254 s at 44100 Hz).
 * The last block of every chunk carries flag 0x03 (loop end + loop repeat) so the SPU voice jumps to
 * its loop address at the end of the double buffer; all other blocks have flag 0.
 *
 * SPU ADPCM block: byte 0 = (filter << 4) | shift, byte 1 = flags, bytes 2..15 = 28 4-bit samples,
 * low nibble first.  Decoding: p = (h1 * f0 + h2 * f1 + 32) >> 6; s = clamp(p + ((int16)(nib << 12) >> shift)).
 * Usage: vag_encode <input.wav> <output.vag> [--quiet]
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BLOCK_SAMPLES 28
#define BLOCK_BYTES 16
#define CHUNK_BLOCKS 256
#define CHUNK_CH_BYTES (CHUNK_BLOCKS * BLOCK_BYTES)   /* 4096 */
#define CHUNK_BYTES (CHUNK_CH_BYTES * 2)              /* 8192 */
#define CHUNK_SAMPLES (CHUNK_BLOCKS * BLOCK_SAMPLES)  /* 7168 */

static const int F0[5] = { 0, 60, 115, 98, 122 };
static const int F1[5] = { 0, 0, -52, -55, -60 };

static int clamp16(int v) { return v < -32768 ? -32768 : (v > 32767 ? 32767 : v); }

typedef struct { int h1, h2; } Hist;

/* Encode one 28-sample block with a fixed filter and shift; returns squared error and the block bytes. */
static uint64_t try_block(const int16_t *src, Hist init, int filter, int shift,
                          uint8_t *out, Hist *final) {
    int h1 = init.h1, h2 = init.h2;
    int f0 = F0[filter], f1 = F1[filter];
    int incmul = 1 << (12 - shift);   /* (nibble << 12) >> shift == nibble << (12 - shift) */
    uint8_t nib[BLOCK_SAMPLES];
    uint64_t err = 0;
    for (int i = 0; i < BLOCK_SAMPLES; i++) {
        int target = src[i];
        int p = (h1 * f0 + h2 * f1 + 32) >> 6;
        int res = target - p;
        int v = ((res << shift) + 2048) >> 12;
        if (v > 7) v = 7; else if (v < -8) v = -8;
        int dec = clamp16(p + v * incmul);
        int d = dec - target;
        err += (uint64_t)((int64_t)d * d);
        nib[i] = (uint8_t)(v & 15);
        h2 = h1; h1 = dec;
    }
    out[0] = (uint8_t)((filter << 4) | shift);
    out[1] = 0;
    for (int i = 0; i < 14; i++) out[2 + i] = (uint8_t)(nib[i * 2] | (nib[i * 2 + 1] << 4));
    final->h1 = h1; final->h2 = h2;
    return err;
}

static int enc_block(const int16_t *src, Hist *hist, uint8_t *out, int loop_flag) {
    uint64_t best_err = ~(uint64_t)0;
    Hist best_final = *hist;
    uint8_t best[BLOCK_BYTES];
    for (int f = 0; f < 5; f++) {
        /* Estimate the residual size with the target samples as history to pick the shift. */
        int h1 = hist->h1, h2 = hist->h2;
        int maxabs = 0;
        for (int i = 0; i < BLOCK_SAMPLES; i++) {
            int p = (h1 * F0[f] + h2 * F1[f] + 32) >> 6;
            int r = src[i] - p; if (r < 0) r = -r;
            if (r > maxabs) maxabs = r;
            h2 = h1; h1 = src[i];
        }
        int sh = 12;
        while (sh > 0 && ((int64_t)maxabs << sh) > 30720) sh--;
        for (int k = 0; k < 2; k++) {
            int s = sh - k; if (s < 0) continue;
            uint8_t tmp[BLOCK_BYTES]; Hist fin;
            uint64_t e = try_block(src, *hist, f, s, tmp, &fin);
            if (e < best_err) { best_err = e; memcpy(best, tmp, BLOCK_BYTES); best_final = fin; }
        }
    }
    best[1] = loop_flag ? 0x03 : 0x00;
    memcpy(out, best, BLOCK_BYTES);
    *hist = best_final;
    return (int)best_err;
}

static uint32_t rd32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <input.wav> <output.vag> [--quiet]\n", argv[0]); return 1; }
    int quiet = argc > 3 && !strcmp(argv[3], "--quiet");
    FILE *fi = fopen(argv[1], "rb");
    if (!fi) { fprintf(stderr, "vag_encode: cannot open %s\n", argv[1]); return 1; }
    fseek(fi, 0, SEEK_END); long fsz = ftell(fi); fseek(fi, 0, SEEK_SET);
    uint8_t *in = malloc((size_t)fsz);
    if (!in || fread(in, 1, (size_t)fsz, fi) != (size_t)fsz) { fprintf(stderr, "vag_encode: read error\n"); fclose(fi); return 1; }
    fclose(fi);
    if (fsz < 44 || memcmp(in, "RIFF", 4) || memcmp(in + 8, "WAVE", 4)) { fprintf(stderr, "vag_encode: not a WAV file\n"); return 1; }
    int ch = 0, rate = 0, bits = 0; const uint8_t *data = 0; long dlen = 0;
    for (long p = 12; p + 8 <= fsz;) {
        long clen = (long)rd32(in + p + 4);
        if (!memcmp(in + p, "fmt ", 4) && clen >= 16) {
            int fmt = in[p + 8] | (in[p + 9] << 8);
            ch = in[p + 10] | (in[p + 11] << 8);
            rate = (int)rd32(in + p + 12);
            bits = in[p + 22] | (in[p + 23] << 8);
            if (fmt != 1) { fprintf(stderr, "vag_encode: not PCM WAV\n"); return 1; }
        } else if (!memcmp(in + p, "data", 4)) {
            dlen = clen; if (p + 8 + dlen > fsz) dlen = fsz - (p + 8);
            data = in + p + 8; break;
        }
        p += 8 + clen + (clen & 1);
    }
    if (!data || ch != 2 || bits != 16 || rate != 44100) {
        fprintf(stderr, "vag_encode: need 44100 Hz stereo 16-bit PCM WAV (got %d Hz %d ch %d bit)\n", rate, ch, bits);
        return 1;
    }
    long frames = dlen / 4;
    const int16_t *pcm = (const int16_t *)data;   /* interleaved L,R (little-endian host) */
    long chunks = (frames + CHUNK_SAMPLES - 1) / CHUNK_SAMPLES;
    FILE *fo = fopen(argv[2], "wb");
    if (!fo) { fprintf(stderr, "vag_encode: cannot write %s\n", argv[2]); return 1; }
    uint8_t *obuf = malloc(CHUNK_BYTES);
    if (!obuf) return 1;
    Hist hist[2] = { { 0, 0 }, { 0, 0 } };
    double total_err = 0; long long total_n = 0;
    int16_t block[BLOCK_SAMPLES];
    for (long c = 0; c < chunks; c++) {
        for (int cc = 0; cc < 2; cc++) {
            uint8_t *dst = obuf + cc * CHUNK_CH_BYTES;
            for (int b = 0; b < CHUNK_BLOCKS; b++) {
                long s0 = c * CHUNK_SAMPLES + (long)b * BLOCK_SAMPLES;
                for (int i = 0; i < BLOCK_SAMPLES; i++) {
                    long fr = s0 + i;
                    block[i] = fr < frames ? pcm[fr * 2 + cc] : 0;
                }
                int e = enc_block(block, &hist[cc], dst + b * BLOCK_BYTES, b == CHUNK_BLOCKS - 1);
                /* estimate SNR from the first channel only, against the source block */
                if (cc == 0 && !quiet) { total_err += e; total_n += (long long)BLOCK_SAMPLES; }
            }
        }
        if (fwrite(obuf, 1, CHUNK_BYTES, fo) != CHUNK_BYTES) { fprintf(stderr, "vag_encode: write error\n"); return 1; }
    }
    fclose(fo);
    if (!quiet) {
        double mse = total_n ? total_err / total_n : 0;
        double sig = 0; long n = frames < (long)total_n ? frames : (long)total_n;
        for (long i = 0; i < n; i++) { double v = pcm[i * 2]; sig += v * v; }
        double snr = (mse > 0 && sig > 0) ? 10.0 * (__builtin_log10((sig / n) / mse)) : 99.0;
        fprintf(stderr, "vag_encode: %s -> %ld chunks, %ld bytes, %ld frames, L SNR %.1f dB\n",
                argv[1], chunks, chunks * CHUNK_BYTES, frames, snr);
    }
    free(obuf); free(in);
    return 0;
}
