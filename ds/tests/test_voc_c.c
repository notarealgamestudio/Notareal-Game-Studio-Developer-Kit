/* Host tests for the DS vocal take codec (engine/sigil/source/voc.h): 4-bit IMA-ADPCM in 1024-sample seek blocks.
 * Build: cc -std=c99 -Wall -Wextra -Werror -I ds/engine/sigil/source ds/tests/test_voc_c.c -o /tmp/t_voc_c
 */
#include <stdio.h>
#include <string.h>
#include "voc.h"

static int pass, fail;
static void ck(const char *n, int c) { if (c) pass++; else { fail++; printf("FAIL %s\n", n); } }

static uint8_t enc[VOC_MAXBYTES + 64], enc2[VOC_MAXBYTES + 64];
static int8_t pcm[VOC_MAXSAMP + 64], dec[VOC_MAXSAMP + 64];

int main(void)
{
    /* 60 seconds at 6 kHz = 360,000 samples -> 352 blocks -> 181,632 bytes (spec sheet says 180,000 bytes of pure ADPCM) */
    ck("rate table is 6k/4k/8k/3k", VOC_RATE[0] == 6000 && VOC_RATE[1] == 4000 && VOC_RATE[2] == 8000 && VOC_RATE[3] == 3000);
    ck("a 60s 6 kHz take fits a 190 KB slot", 60 * 6000 <= VOC_MAXSAMP && (60 * 6000 + VOC_BLOCK - 1) / VOC_BLOCK * VOC_BBYTES <= VOC_SLOT_MAX);
    ck("slot math: 352 blocks = 181,632 bytes", (60 * 6000 + VOC_BLOCK - 1) / VOC_BLOCK == 352 && 352 * VOC_BBYTES == 181632);

    /* a 6 kHz sine at 220 Hz, amplitude 100 */
    for (int i = 0; i < 6000; i++) {
        int v = (i * 220 % 6000) * 256 / 6000;
        int s = (int)(100.0 * (v < 128 ? v : 256 - v) / 128.0) - 50;
        pcm[i] = (int8_t)s;
    }
    VocEnc e; voc_enc_init(&e, enc, (int)sizeof enc);
    int fed = voc_enc_feed(&e, pcm, 6000);
    ck("feed takes every sample", fed == 6000 && e.nsamples == 6000);
    int len = voc_enc_finish(&e);
    ck("finish pads the last block", len == 6 * VOC_BBYTES && e.nblocks == 6 && e.len == len);
    ck("block header is the state before the block", (int16_t)(uint16_t)(enc[0] | enc[1] << 8) == (int)(int8_t)pcm[0] * 256 && enc[2] == 16 && enc[3] == 0);
    int dn = voc_decode(enc, len, dec, (int)sizeof dec);
    ck("decode returns every padded sample", dn == 6 * VOC_BLOCK);
    {   int maxe = 0, sum = 0;
        for (int i = 0; i < 6000; i++) { int d = dec[i] - pcm[i]; if (d < 0) d = -d; if (d > maxe) maxe = d; sum += d; }
        printf("  decode error: max %d, mean %.1f (8-bit units)\n", maxe, (double)sum / 6000.0);
        ck("the decoded sine stays within 32/127 of the source", maxe <= 32);
        ck("the decoded sine has the right energy (mean error small)", sum / 6000 <= 8);
    }

    /* the stream is smaller than 8-bit PCM and a 60 s 6 kHz take fits one slot */
    ck("ADPCM is about half the size of 8-bit PCM", len * 2 <= 6000 + VOC_BLOCK * VOC_BBYTES / VOC_BLOCK);
    {   VocEnc big; voc_enc_init(&big, enc2, (int)sizeof enc2);
        for (int i = 0; i < 60 * 6000; i++) pcm[i] = (int8_t)((i * 37) & 127);
        int take = voc_enc_feed(&big, pcm, 60 * 6000);
        int blen = voc_enc_finish(&big);
        ck("a full 60 s 6 kHz take encodes into the slot", take == 60 * 6000 && blen == 352 * VOC_BBYTES && blen <= VOC_SLOT_MAX && big.nsamples == 360000);
    }

    /* blocks are independent: decoding block 2 alone gives the same samples as decoding all blocks */
    {   int8_t one[VOC_BLOCK], all[VOC_BLOCK * 6];
        voc_decode(enc + 2 * VOC_BBYTES, VOC_BBYTES, one, VOC_BLOCK);
        voc_decode(enc, len, all, (int)sizeof all);
        ck("a single block decodes on its own (seeking works)", !memcmp(one, all + 2 * VOC_BLOCK, VOC_BLOCK));
    }

    /* silence stays silent and a full-scale square wave stays inside the 8-bit range */
    {   memset(pcm, 0, 4096); VocEnc z; voc_enc_init(&z, enc, 4096); voc_enc_feed(&z, pcm, 4096); int zl = voc_enc_finish(&z);
        int zn = voc_decode(enc, zl, dec, (int)sizeof dec); int peak = 0;
        for (int i = 0; i < zn; i++) { int v = dec[i] < 0 ? -dec[i] : dec[i]; if (v > peak) peak = v; }
        ck("silence encodes to near silence", zn == 4096 && peak <= 2); }
    {   for (int i = 0; i < 4096; i++) pcm[i] = (int8_t)((i / 8) & 1 ? 127 : -128);
        VocEnc q; voc_enc_init(&q, enc, 4096); voc_enc_feed(&q, pcm, 4096); int ql = voc_enc_finish(&q);
        int qn = voc_decode(enc, ql, dec, (int)sizeof dec); int hi = 0, lo = 0;
        for (int i = 0; i < qn; i++) { if (dec[i] > hi) hi = dec[i]; if (dec[i] < lo) lo = dec[i]; }
        ck("full-scale square wave decodes in range and keeps its shape", qn == 4096 && hi > 80 && lo < -80 && dec[500] < -80 && dec[508] > 80); }

    /* truncation and capacity limits */
    {   VocEnc t; voc_enc_init(&t, enc2, 600); int n = voc_enc_feed(&t, pcm, 4096);
        ck("a small output buffer stops cleanly with overflow", voc_enc_finish(&t) == -1 && t.overflow && n >= 0 && t.len == VOC_BBYTES); }
    ck("decode ignores a partial block tail", voc_decode(enc, VOC_BBYTES + 100, dec, (int)sizeof dec) == VOC_BLOCK);

    printf("%d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
