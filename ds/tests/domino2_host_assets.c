/* Stand-in asset blobs for the Mr. Domino 2 host harness, in the formats tools/export_assets.py writes.
 * They live in this separate translation unit on purpose: the engine declares its asset arrays const, so a compiler
 * that can see the writes would fold the reads back to zeros.  On a PlayStation these symbols are the real files the
 * owner's disc export makes; the harness writes them into .data instead, which is where a test may write.
 * See ds/tests/domino2_host_dump.c. */
#include <stdint.h>
#include <string.h>

#define BLOB __attribute__((section(".data"), used))
#define NCH 5
#define NPROP 40
#define NPROP2 96
#define NPROP3 296
#define NPROP4 165            /* STAGE04/O04.TMD */
#define NPROP5 177            /* STAGE05/O05.TMD */
#define NPROP6 159            /* STAGE06/O06.TMD */
#define NPROP8 19             /* stage 8 (BATTLEFIELD) prop file: 19 objects */
#define AIDOM_NV 92           /* AIDOM's mesh, tools/make_aidom.py */
#define SE_LEN_ONLY
#include "../../games_source/mr_domino_2_psx/src/se.h"
#undef SE_LEN_ONLY
#define ANIM_CLIPS 3
#define ANIM_FRAMES 2

const unsigned char floor_bin[16] BLOB = {0};
const unsigned char props_bin[8192] BLOB = {0};
const unsigned char chars_bin[8192] BLOB = {0};
const unsigned char anim_1_bin[8192] BLOB = {0};
const unsigned char anim_2_bin[8192] BLOB = {0};
const unsigned char anim_3_bin[8192] BLOB = {0};
const unsigned char anim_4_bin[8192] BLOB = {0};
const unsigned char anim_5_bin[8192] BLOB = {0};
const unsigned char heights_bin[8192] BLOB = {0};
const unsigned char s1_0_bin[4] BLOB = {0}, s1_1_bin[4] BLOB = {0}, s1_2_bin[4] BLOB = {0}, s1_y256_bin[4] BLOB = {0};
const unsigned char pal_bin[4] BLOB = {0}, char_tex_bin[4] BLOB = {0};
const unsigned char tiles_bin[160] BLOB = {0};   /* the original tile sprites' 5 CLUTs (tiles.bin) */
const unsigned char font_bin[32768] BLOB = {0};  /* B1: the 256x256 4bpp screen font atlas (font.bin) */
const unsigned char splash_bin[4] BLOB = {0};
const unsigned char titlebg_bin[4] BLOB = {0};   /* the title picture is only loaded into VRAM on the console */
const unsigned char titlespr_bin[4] BLOB = {0};  /* empty 2D sprite: count 0 (real sprite is in the disc build) */
const unsigned char noticespr_bin[4] BLOB = {0}; /* empty 2D sprite: count 0 (real sprite is in the disc build) */
const unsigned char se_bank_bin[SE_BANK_LEN] BLOB = {0};   /* the engine only uploads it to the SPU on the console */
const unsigned char floor2_bin[16] BLOB = {0};
const unsigned char props2_bin[16384] BLOB = {0};
const unsigned char s2_0_bin[4] BLOB = {0}, s2_1_bin[4] BLOB = {0}, s2_2_bin[4] BLOB = {0}, s2_3_bin[4] BLOB = {0},
                    s2_4_bin[4] BLOB = {0}, s2_y256_bin[4] BLOB = {0}, pal2_bin[4] BLOB = {0};
const unsigned char floor3_bin[16] BLOB = {0};
const unsigned char props3_bin[32768] BLOB = {0};
const unsigned char s3_0_bin[4] BLOB = {0}, s3_1_bin[4] BLOB = {0}, s3_2_bin[4] BLOB = {0}, s3_3_bin[4] BLOB = {0},
                    s3_4_bin[4] BLOB = {0}, s3_y256_bin[4] BLOB = {0}, pal3_bin[4] BLOB = {0};
const unsigned char floor4_bin[16] BLOB = {0};
const unsigned char props4_bin[16640] BLOB = {0};
const unsigned char s4_0_bin[4] BLOB = {0}, s4_1_bin[4] BLOB = {0}, s4_2_bin[4] BLOB = {0}, s4_3_bin[4] BLOB = {0},
                    s4_4_bin[4] BLOB = {0}, s4_y256_bin[4] BLOB = {0}, pal4_bin[4] BLOB = {0};
const unsigned char floor5_bin[16] BLOB = {0};
const unsigned char props5_bin[17920] BLOB = {0};
const unsigned char s5_0_bin[4] BLOB = {0}, s5_1_bin[4] BLOB = {0}, s5_2_bin[4] BLOB = {0}, s5_3_bin[4] BLOB = {0},
                    s5_4_bin[4] BLOB = {0}, s5_y256_bin[4] BLOB = {0}, pal5_bin[4] BLOB = {0};
const unsigned char floor6_bin[16] BLOB = {0};
const unsigned char props6_bin[16000] BLOB = {0};
const unsigned char s6_0_bin[4] BLOB = {0}, s6_1_bin[4] BLOB = {0}, s6_2_bin[4] BLOB = {0}, s6_3_bin[4] BLOB = {0},
                    s6_y256_bin[4] BLOB = {0}, pal6_bin[4] BLOB = {0};
const unsigned char floor7_bin[16] BLOB = {0};
const unsigned char props7_bin[16384] BLOB = {0};
const unsigned char s7_0_bin[4] BLOB = {0}, s7_1_bin[4] BLOB = {0}, s7_2_bin[4] BLOB = {0}, s7_3_bin[4] BLOB = {0},
                    s7_y256_bin[4] BLOB = {0}, pal7_bin[4] BLOB = {0};
const unsigned char aidom_bin[8192] BLOB = {0};
const unsigned char aidom_tex_bin[32768] BLOB = {0};
const unsigned char anim_6_bin[8192] BLOB = {0};
const unsigned char floor8_bin[16] BLOB = {0};
const unsigned char props8_bin[16384] BLOB = {0};
const unsigned char s8_0_bin[4] BLOB = {0}, s8_1_bin[4] BLOB = {0}, s8_2_bin[4] BLOB = {0}, s8_3_bin[4] BLOB = {0},
                    s8_y256_bin[4] BLOB = {0}, pal8_bin[4] BLOB = {0};

/* the disc's own vertex counts, STAGE13/C13.TMD entries 0-4 */
static const int ch_nv[NCH] = {90, 120, 98, 88, 120};
static const int aidom_nv[1] = {AIDOM_NV};
static const int prop_nv[NPROP] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4
};
static const int prop2_nv[NPROP2] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4
};
static const int prop3_nv[NPROP3] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4
};
static unsigned char scratch[40000];

static void put16(void *p, unsigned short v) { memcpy(p, &v, 2); }
static void put32(void *p, unsigned int v) { memcpy(p, &v, 4); }

/* model.bin: u32 count, per object u16 nv, u16 np, s16 cx, cy, cz, r, verts s16[4]*nv, prim 28 B*np */
static int build_models(const unsigned char *b, const int *nvs, int nobj) {
    int o = 0, k;
    put32(b + o, (unsigned int)nobj); o += 4;
    for (int i = 0; i < nobj; i++) {
        int nv = nvs ? nvs[i] : 4;
        short hdr[4];
        put16(b + o, (unsigned short)nv); put16(b + o + 2, 2);
        o += 4;
        hdr[0] = 0; hdr[1] = 0; hdr[2] = 0; hdr[3] = 100;
        memcpy(b + o, hdr, 8); o += 8;
        for (int v = 0; v < nv; v++) {
            short p[4]; p[0] = (short)(v % 8 * 10 - 40); p[1] = (short)(v / 8 * 10 - 40); p[2] = 0; p[3] = 0;
            memcpy(b + o, p, 8); o += 8;
        }
        for (int q = 0; q < 2; q++) {
            /* PRIM: u8 quad, u8 tex, u16 idx[4], u8 uv[8], u16 tsb, u16 clut, u8 rgb[3], u8 pad[3] */
            unsigned char *pr = b + o;
            memset(pr, 0, 28);
            pr[0] = 1; pr[1] = 1;
            put16(pr + 2, 0); put16(pr + 4, 1); put16(pr + 6, 2); put16(pr + 8, (unsigned short)(nv > 3 ? 3 : 2));
            for (k = 0; k < 8; k++) pr[10 + k] = (unsigned char)(k * 8);
            pr[24] = 128; pr[25] = 128; pr[26] = 128;
            o += 28;
        }
    }
    return o;
}
/* anim_k.bin: u16 nclips, per clip u16 nframes, u16 nv, then frames of s16 dx, dy, dz * nv */
static int build_anim(unsigned char *b, int nv) {
    int o = 0;
    put16(b + o, ANIM_CLIPS); o += 2;
    for (int c = 0; c < ANIM_CLIPS; c++) {
        put16(b + o, ANIM_FRAMES); put16(b + o + 2, (unsigned short)nv); o += 4;
        for (int f = 0; f < ANIM_FRAMES; f++) for (int v = 0; v < nv; v++) {
            short d[3]; d[0] = (short)(f * 2); d[1] = (short)(v % 3); d[2] = 0;
            memcpy(b + o, d, 6); o += 6;
        }
    }
    return o;
}
static void fill(const unsigned char *dst, const unsigned char *src, int n) {
    memcpy((void *)(uintptr_t)dst, src, (size_t)n);
}

void domino2_build_assets(void);
void domino2_build_assets(void) {
    int n = build_models(scratch, ch_nv, NCH);
    fill(chars_bin, scratch, n);
    n = build_models(scratch, prop_nv, NPROP);            /* the domino (11), the trick pad (5), the gadget props */
    fill(props_bin, scratch, n);
    n = build_models(scratch, prop2_nv, NPROP2);          /* stage 2 floor (2 objects) and 96 props (O02.TMD), same stand-in shapes */
    fill(props2_bin, scratch, n);
    n = build_models(scratch, prop3_nv, NPROP3);          /* stage 3's 296 props (O03.TMD), same stand-in shapes */
    fill(props3_bin, scratch, n);
    n = build_models(scratch, 0, NPROP4);                 /* stages 4-6 prop files (O04/O05/O06.TMD) with stand-in shapes */
    fill(props4_bin, scratch, n);
    n = build_models(scratch, 0, NPROP5);
    fill(props5_bin, scratch, n);
    n = build_models(scratch, 0, NPROP6);
    fill(props6_bin, scratch, n);
    n = build_models(scratch, 0, 24);                     /* stage 7 (Domino Factory) has its own prop file: 24 objects */
    fill(props7_bin, scratch, n);
    for (int i = 0; i < 5; i++) {
        const unsigned char *dst = i == 0 ? anim_1_bin : i == 1 ? anim_2_bin : i == 2 ? anim_3_bin
                                   : i == 3 ? anim_4_bin : anim_5_bin;
        n = build_anim(scratch, ch_nv[i]);
        fill(dst, scratch, n);
    }
    n = build_models(scratch, aidom_nv, 1);               /* AIDOM's own mesh (92 vertices) */
    fill(aidom_bin, scratch, n);
    n = build_anim(scratch, AIDOM_NV);                    /* AIDOM's own clips, built for his mesh */
    fill(anim_6_bin, scratch, n);
    n = build_models(scratch, 0, NPROP8);                 /* stage 8 (BATTLEFIELD) prop file: 19 objects */
    fill(props8_bin, scratch, n);
    /* heights.bin: s16 X0, Z0, cell, NX, NZ then the grid.  A flat floor at 0 keeps the test about the rules. */
    short h[5] = {-3000, -3000, 100, 60, 60};
    memset(scratch, 0, sizeof h + 60 * 60 * 2);
    memcpy(scratch, h, sizeof h);
    fill(heights_bin, scratch, (int)(sizeof h + 60 * 60 * 2));
}
