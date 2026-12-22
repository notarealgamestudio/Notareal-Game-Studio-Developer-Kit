// Copied unchanged from ds/engine/sigil/source for the Crypt Studio in ds/engine/hollow.
// MEMPHIS SIGIL project format ".msig" v3 (little endian). Pure C, no hardware calls, so the same code is unit-tested on the host.
//   "MSIG" u16 version u16 payload_size | payload | u32 crc32 (of everything before it)
//   payload (v3): name[16] u16 bpm u8 swing u8 master u8 npat u8 chainlen chain[16] u8 songmode u8 bassnote snd[8] pitch[8] vol[8]
//                 u8 tape u8 bassv | npat x ( pat[8][32] note[32] ) | u8 kit u8 melv u8 meloct | npat x mel[32]
//
// v1 and v2 files still load: v1 has no tape/bassv, v2 has them, and both stop after the drum patterns.
// v3 appends the melody layer and the drum kit, so an old save keeps playing exactly as it did.
#pragma once
#include <stdint.h>
#include <string.h>
#define MS_VER 3
#define MS_ROWS 8
#define MS_STEPS 32
#define MS_PATS 5
#define MS_MEL 25          // melody notes are 0..24 semitones above the melody octave base
#define MS_MEL_REST 255
#define MS_KITS 4
typedef struct {
    char name[16];
    uint16_t bpm;
    uint8_t swing, master, npat, chainlen, chain[16], songmode, bassnote;
    uint8_t snd[MS_ROWS];
    int8_t pitch[MS_ROWS];
    uint8_t vol[MS_ROWS];
    uint8_t tape, bassv;
    uint8_t kit, melv, meloct;      // v3: drum kit, melody voice (0..11), melody octave (2..5)
    uint8_t pat[MS_PATS][MS_ROWS][MS_STEPS];
    uint8_t note[MS_PATS][MS_STEPS];
    uint8_t mel[MS_PATS][MS_STEPS];
} Proj;
// payload sizes, one per version
#define MS_PAY_V1 1504
#define MS_PAY_V2 1506
#define MS_PAY_V3 1669
#define MS_SIZE_V1 (8 + MS_PAY_V1 + 4)
#define MS_SIZE_V2 (8 + MS_PAY_V2 + 4)
#define MS_SIZE (8 + MS_PAY_V3 + 4)
static inline uint32_t ms_crc(const uint8_t *p, int n) { uint32_t c = 0xFFFFFFFFu; for (int i = 0; i < n; i++) { c ^= p[i]; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1))); } return ~c; }
static inline int ms_pack(const Proj *P, uint8_t *b)
{
    int o = 0; b[o++] = 'M'; b[o++] = 'S'; b[o++] = 'I'; b[o++] = 'G'; b[o++] = MS_VER; b[o++] = 0; int sz = o; o += 2;
    memcpy(b + o, P->name, 16); o += 16; b[o++] = P->bpm & 255; b[o++] = P->bpm >> 8; b[o++] = P->swing; b[o++] = P->master; b[o++] = P->npat; b[o++] = P->chainlen;
    memcpy(b + o, P->chain, 16); o += 16; b[o++] = P->songmode; b[o++] = P->bassnote; memcpy(b + o, P->snd, 8); o += 8; for (int i = 0; i < 8; i++) b[o++] = (uint8_t)P->pitch[i]; memcpy(b + o, P->vol, 8); o += 8;
    b[o++] = P->tape; b[o++] = P->bassv;
    for (int p = 0; p < MS_PATS; p++) { memcpy(b + o, P->pat[p], MS_ROWS * MS_STEPS); o += MS_ROWS * MS_STEPS; memcpy(b + o, P->note[p], MS_STEPS); o += MS_STEPS; }
    b[o++] = P->kit; b[o++] = P->melv; b[o++] = P->meloct;
    for (int p = 0; p < MS_PATS; p++) { memcpy(b + o, P->mel[p], MS_STEPS); o += MS_STEPS; }
    int pay = o - (sz + 2); b[sz] = pay & 255; b[sz + 1] = pay >> 8; uint32_t c = ms_crc(b, o); b[o++] = c; b[o++] = c >> 8; b[o++] = c >> 16; b[o++] = c >> 24; return o;
}
// returns 0 ok, 1 too short, 2 bad magic, 3 version not supported, 4 bad crc, 5 size mismatch / out of range
static inline int ms_unpack(Proj *P, const uint8_t *b, int n)
{
    int ver, pay, o, want;
    uint32_t c, s;
    if (n < 12) return 1;
    if (memcmp(b, "MSIG", 4)) return 2;
    ver = b[4] | b[5] << 8;
    if (ver < 1 || ver > MS_VER) return 3;
    pay = b[6] | b[7] << 8;
    if (n < 8 + pay + 4) return 1;
    c = ms_crc(b, 8 + pay);
    s = b[8 + pay] | b[9 + pay] << 8 | b[10 + pay] << 16 | (uint32_t)b[11 + pay] << 24;
    if (c != s) return 4;
    want = ver == 1 ? MS_PAY_V1 : ver == 2 ? MS_PAY_V2 : MS_PAY_V3;
    if (pay != want) return 5;
    o = 8;
    memcpy(P->name, b + o, 16); P->name[15] = 0; o += 16;
    P->bpm = b[o] | b[o + 1] << 8; o += 2;
    P->swing = b[o++]; P->master = b[o++]; P->npat = b[o++]; P->chainlen = b[o++];
    memcpy(P->chain, b + o, 16); o += 16;
    P->songmode = b[o++]; P->bassnote = b[o++];
    memcpy(P->snd, b + o, 8); o += 8;
    for (int i = 0; i < 8; i++) P->pitch[i] = (int8_t)b[o++];
    memcpy(P->vol, b + o, 8); o += 8;
    if (ver >= 2) { P->tape = b[o++]; P->bassv = b[o++]; }
    else { P->tape = 0; P->bassv = 0xFF; }
    for (int p = 0; p < MS_PATS; p++)
    {
        memcpy(P->pat[p], b + o, MS_ROWS * MS_STEPS); o += MS_ROWS * MS_STEPS;
        memcpy(P->note[p], b + o, MS_STEPS); o += MS_STEPS;
    }
    P->kit = 0; P->melv = 0; P->meloct = 4; memset(P->mel, MS_MEL_REST, sizeof P->mel);
    if (ver >= 3)
    {
        P->kit = b[o++]; P->melv = b[o++]; P->meloct = b[o++];
        for (int p = 0; p < MS_PATS; p++) { memcpy(P->mel[p], b + o, MS_STEPS); o += MS_STEPS; }
    }
    if (P->bpm < 40 || P->bpm > 240 || P->npat > MS_PATS || P->chainlen > 16) return 5;
    if (P->kit >= MS_KITS) P->kit = 0;
    if (P->melv > 11) P->melv = 0;
    if (P->meloct < 2 || P->meloct > 5) P->meloct = 4;
    for (int p = 0; p < MS_PATS; p++) for (int i = 0; i < MS_STEPS; i++) if (P->mel[p][i] >= MS_MEL && P->mel[p][i] != MS_MEL_REST) P->mel[p][i] = MS_MEL_REST;
    return 0;
}
