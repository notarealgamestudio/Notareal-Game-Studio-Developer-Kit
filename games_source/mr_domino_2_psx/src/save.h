/* NO ONE CAN STOP MR. DOMINO 2 - save data block (one 8 KB memory-card block).
 * Header-only so the engine and the host harness use the same code.
 * Layout v5 (all little-endian, fixed offsets, no struct padding):
 *   0..3  "DMN2" magic     4 version       5 pad
 *   6 stage  7 character  8 speed  9 lay mode
 *  10 bgm   11 se   12 voice  13 continues
 *  14..19 unlocked[6]      20..27 best_rank[8] (signed, -1 = no rank yet)
 *  28..59 stage_best[8] (u32 each)
 *  60..62 player name (3 letters / symbols, the NAME ENTRY! high-score name)
 *  63 pad
 *  64..67 pad (zero)
 *  68..72 button assign[5]: LAY (0 = any face, 1..4 = CROSS, CIRCLE, SQUARE, TRIANGLE), SPEED UP, SLOW DOWN,
 *        STEER LEFT, STEER RIGHT (each 0..7 = UP, DOWN, LEFT, RIGHT, CROSS, CIRCLE, SQUARE, TRIANGLE)
 *  73..75 pad
 *  76..107 TIME ATTACK best times[8] (u32 frames at 60 Hz, 0 = no time yet)
 *  108..111 checksum (sum of bytes 0..107, u32)
 * Version 4 blocks (checksum at 64..67 over bytes 0..63) load with the default button assign and no TIME ATTACK
 * times; version 3 blocks (name not saved; checksum at 60..63 over bytes 0..59) and version 2 blocks (five
 * characters unlocked[5], seven stages) still load: the name is then the default YOU and the sixth character and
 * the bonus stage stay locked for a version 2 block.  The rest of the 8 KB block is zero (the card layer fills
 * each 128-byte frame's XOR byte). */
#ifndef NR_SAVE_H
#define NR_SAVE_H
#include <stdint.h>
#include <string.h>

#define SAVE_BLOCK_SIZE 8192
#define SAVE_BLOB_LEN 112
#define SAVE_CHARS 6
#define SAVE_STAGES 8
#define SAVE_ACTIONS 5
#define SAVE_VERSION 5

typedef struct {
    uint8_t stage, character, speed, lay;      /* stage to resume from (the stage card opens there) */
    uint8_t bgm, se, voice, continues;
    uint8_t unlocked[SAVE_CHARS];
    int8_t best_rank[SAVE_STAGES];
    uint32_t stage_best[SAVE_STAGES];
    uint8_t name[3];                           /* the player's NAME ENTRY! name, e.g. "ACE" */
    uint8_t btn[SAVE_ACTIONS];                 /* BUTTON ASSIGN: LAY, UP, DOWN, LEFT, RIGHT */
    uint32_t ta_best[SAVE_STAGES];             /* TIME ATTACK best clear time in frames (0 = none) */
} save_data_t;

static void save_default(save_data_t *s) {
    memset(s, 0, sizeof *s);
    s->speed = 0; s->lay = 0; s->bgm = 8; s->se = 8; s->voice = 8; s->continues = 0;
    s->unlocked[0] = 1; s->unlocked[1] = 1;
    s->name[0] = 'Y'; s->name[1] = 'O'; s->name[2] = 'U';
    s->btn[0] = 0; s->btn[1] = 0; s->btn[2] = 1; s->btn[3] = 2; s->btn[4] = 3;   /* lay = any face, UP, DOWN, LEFT, RIGHT */
    for (int i = 0; i < SAVE_STAGES; i++) { s->best_rank[i] = -1; s->stage_best[i] = 0; s->ta_best[i] = 0; }
}

static uint32_t save_sum(const uint8_t *b, int n) {
    uint32_t s = 0;
    for (int i = 0; i < n; i++) s += b[i];
    return s;
}

static void save_pack(const save_data_t *s, uint8_t blk[SAVE_BLOCK_SIZE]) {
    memset(blk, 0, SAVE_BLOCK_SIZE);
    blk[0] = 'D'; blk[1] = 'M'; blk[2] = 'N'; blk[3] = '2';
    blk[4] = SAVE_VERSION; blk[5] = 0;
    blk[6] = s->stage; blk[7] = s->character; blk[8] = s->speed; blk[9] = s->lay;
    blk[10] = s->bgm; blk[11] = s->se; blk[12] = s->voice; blk[13] = s->continues;
    for (int i = 0; i < SAVE_CHARS; i++) blk[14 + i] = s->unlocked[i];
    for (int i = 0; i < SAVE_STAGES; i++) blk[20 + i] = (uint8_t)s->best_rank[i];
    for (int i = 0; i < SAVE_STAGES; i++) {
        uint32_t v = s->stage_best[i];
        blk[28 + i * 4] = (uint8_t)(v & 255); blk[29 + i * 4] = (uint8_t)((v >> 8) & 255);
        blk[30 + i * 4] = (uint8_t)((v >> 16) & 255); blk[31 + i * 4] = (uint8_t)((v >> 24) & 255);
    }
    blk[60] = s->name[0]; blk[61] = s->name[1]; blk[62] = s->name[2]; blk[63] = 0;
    for (int i = 0; i < SAVE_ACTIONS; i++) blk[68 + i] = s->btn[i];
    for (int i = 0; i < SAVE_STAGES; i++) {
        uint32_t v = s->ta_best[i];
        blk[76 + i * 4] = (uint8_t)(v & 255); blk[77 + i * 4] = (uint8_t)((v >> 8) & 255);
        blk[78 + i * 4] = (uint8_t)((v >> 16) & 255); blk[79 + i * 4] = (uint8_t)((v >> 24) & 255);
    }
    uint32_t sum = save_sum(blk, 108);
    blk[108] = (uint8_t)(sum & 255); blk[109] = (uint8_t)((sum >> 8) & 255);
    blk[110] = (uint8_t)((sum >> 16) & 255); blk[111] = (uint8_t)((sum >> 24) & 255);
}

/* 1 = good block, 0 = bad magic / version / checksum */
static int save_unpack(save_data_t *s, const uint8_t blk[SAVE_BLOCK_SIZE]) {
    if (blk[0] != 'D' || blk[1] != 'M' || blk[2] != 'N' || blk[3] != '2' ||
        (blk[4] != 5 && blk[4] != 4 && blk[4] != 3 && blk[4] != 2)) return 0;
    int ver = blk[4];
    int ck = ver == 5 ? 108 : (ver == 4 ? 64 : 60), cs = ck;
    uint32_t sum = (uint32_t)blk[cs] | ((uint32_t)blk[cs + 1] << 8) | ((uint32_t)blk[cs + 2] << 16) | ((uint32_t)blk[cs + 3] << 24);
    if (sum != save_sum(blk, ck)) return 0;
    memset(s, 0, sizeof *s);
    save_default(s);
    s->stage = blk[6] < SAVE_STAGES ? blk[6] : 0;
    s->character = blk[7] < SAVE_CHARS ? blk[7] : 0;
    s->speed = blk[8] ? 1 : 0; s->lay = blk[9] <= 4 ? blk[9] : 0;
    s->bgm = blk[10] <= 10 ? blk[10] : 8; s->se = blk[11] <= 10 ? blk[11] : 8; s->voice = blk[12] <= 10 ? blk[12] : 8;
    s->continues = blk[13] <= 9 ? blk[13] : 0;
    s->name[0] = 'Y'; s->name[1] = 'O'; s->name[2] = 'U';
    for (int i = 0; i < SAVE_STAGES; i++) s->best_rank[i] = -1;
    if (ver == 5) {
        for (int i = 0; i < SAVE_CHARS; i++) s->unlocked[i] = blk[14 + i] ? 1 : 0;
        for (int i = 0; i < SAVE_STAGES; i++) { int r = (signed char)blk[20 + i]; s->best_rank[i] = (int8_t)(r > 7 ? 7 : r); }
        for (int i = 0; i < SAVE_STAGES; i++)
            s->stage_best[i] = (uint32_t)blk[28 + i * 4] | ((uint32_t)blk[29 + i * 4] << 8) |
                               ((uint32_t)blk[30 + i * 4] << 16) | ((uint32_t)blk[31 + i * 4] << 24);
        for (int i = 0; i < 3; i++) s->name[i] = blk[60 + i] ? blk[60 + i] : ' ';
        for (int i = 0; i < SAVE_ACTIONS; i++) s->btn[i] = blk[68 + i] <= (i == 0 ? 4 : 7) ? blk[68 + i] : (uint8_t)(i == 0 ? 0 : i - 1);
        for (int i = 0; i < SAVE_STAGES; i++)
            s->ta_best[i] = (uint32_t)blk[76 + i * 4] | ((uint32_t)blk[77 + i * 4] << 8) |
                            ((uint32_t)blk[78 + i * 4] << 16) | ((uint32_t)blk[79 + i * 4] << 24);
    } else if (ver == 4) {
        for (int i = 0; i < SAVE_CHARS; i++) s->unlocked[i] = blk[14 + i] ? 1 : 0;
        for (int i = 0; i < SAVE_STAGES; i++) { int r = (signed char)blk[20 + i]; s->best_rank[i] = (int8_t)(r > 7 ? 7 : r); }
        for (int i = 0; i < SAVE_STAGES; i++)
            s->stage_best[i] = (uint32_t)blk[28 + i * 4] | ((uint32_t)blk[29 + i * 4] << 8) |
                               ((uint32_t)blk[30 + i * 4] << 16) | ((uint32_t)blk[31 + i * 4] << 24);
        for (int i = 0; i < 3; i++) s->name[i] = blk[60 + i] ? blk[60 + i] : ' ';
    } else if (ver == 3) {
        for (int i = 0; i < SAVE_CHARS; i++) s->unlocked[i] = blk[14 + i] ? 1 : 0;
        for (int i = 0; i < SAVE_STAGES; i++) { int r = (signed char)blk[20 + i]; s->best_rank[i] = (int8_t)(r > 7 ? 7 : r); }
        for (int i = 0; i < SAVE_STAGES; i++)
            s->stage_best[i] = (uint32_t)blk[28 + i * 4] | ((uint32_t)blk[29 + i * 4] << 8) |
                               ((uint32_t)blk[30 + i * 4] << 16) | ((uint32_t)blk[31 + i * 4] << 24);
    } else {                                   /* version 2: five characters, seven stages, 19..25 ranks, 26..53 bests */
        for (int i = 0; i < 5; i++) s->unlocked[i] = blk[14 + i] ? 1 : 0;
        for (int i = 0; i < 7; i++) { int r = (signed char)blk[19 + i]; s->best_rank[i] = (int8_t)(r > 7 ? 7 : r); }
        for (int i = 0; i < 7; i++)
            s->stage_best[i] = (uint32_t)blk[26 + i * 4] | ((uint32_t)blk[27 + i * 4] << 8) |
                               ((uint32_t)blk[28 + i * 4] << 16) | ((uint32_t)blk[29 + i * 4] << 24);
    }
    return 1;
}
#endif
