/* PlayStation .STR movie playback for Mr. Domino 2: MDEC video decoded on the console and CD-XA
 * audio played by the CD drive.  Adapted from PSn00bSDK 0.24's examples/mdec/strvideo (C) 2022-2023
 * spicyjpeg (MPL licensed): the sector handler reassembles each frame, DecDCTvlcStart turns the
 * bitstream into MDEC run-length codes, the MDEC decodes 16-pixel slices that a DMA callback copies
 * into the active 320x240 framebuffer (VRAM 0,0 / 0,240, the game's own two buffers). */
#include <stdint.h>
#include <string.h>
#include <psxetc.h>
#include <psxapi.h>
#include <psxgpu.h>
#include <psxcd.h>
#include <psxpress.h>
#include <hwregs_c.h>
#include "movie.h"

#define MV_W 320
#define MV_H 240
#define BLOCK_SIZE 16
#define SKIP_GUARD 20        /* frames shown before a button may skip (no accidental skip from the title press) */

/* A non-audio .STR sector: 32-byte header, then 2016 bytes of frame bitstream. */
typedef struct {
    uint16_t magic;          /* 0x0160 */
    uint16_t type;           /* 0x8001 for MDEC video */
    uint16_t sector_id;      /* chunk number in the frame (0 = first) */
    uint16_t sector_count;   /* chunks in the frame */
    uint32_t frame_id;
    uint32_t bs_length;
    uint16_t width, height;
    uint8_t  bs_header[8];
    uint32_t _reserved;
} STR_Header;

typedef struct {
    uint16_t width, height;
    uint32_t bs_data[0x2000];     /* bitstream read from the disc */
    uint32_t mdec_data[0x8000];   /* run-length codes fed to the MDEC */
} StreamBuffer;

typedef struct {
    StreamBuffer frames[2];
    uint32_t slices[2][BLOCK_SIZE * MV_H / 2];
    STR_Header sector_header;
    RECT slice_pos;
    DISPENV disp[2];
    int frame_id, sector_count, dropped_frames;
    int frame_width;
    int fb_active;
    int frames_shown;
    int result;                   /* 0 = end of film, 1 = skipped */
    volatile int stop;
    volatile int8_t sector_pending, frame_ready, cur_frame, cur_slice, ready_idx;
    volatile int eof;             /* end-of-film sentinel seen (tools/make_movies.py appends it after the last frame) */
    int (*skip_cb)(void);
} MovieWork;

static MovieWork *mv;

/* Read one sector's STR header and append its payload to the frame being assembled.  Runs from the
 * CD data-ready interrupt (or from the MDEC DMA callback when the MDEC is busy). */
static void mv_sector_handler(void) {
    StreamBuffer *frame;

    if (!mv || mv->stop) return;
    CdGetSector(&mv->sector_header, sizeof(STR_Header) / 4);
    /* End marker appended by tools/make_movies.py: hand over the last complete frame and stop. */
    if (mv->sector_header.magic == 0xC0DE) {
        if (mv->frame_id >= 0) {
            if (mv->sector_count) mv->dropped_frames++;
            else if (!mv->frame_ready) { mv->ready_idx = mv->cur_frame; mv->frame_ready = 1; }
        }
        mv->eof = 1;
        return;
    }
    /* The drive reports XA audio sectors as data ready too (the callback buffer holds their ADPCM payload, not an
     * STR header).  The CD hardware plays them itself, so they are just ignored here. */
    if (mv->sector_header.magic != 0x0160) return;
    if (mv->sector_header.type != 0x8001) return;         /* not a video sector */
    if ((int)mv->sector_header.frame_id < mv->frame_id) { mv->eof = 1; return; }

    if ((int)mv->sector_header.frame_id > mv->frame_id) {
        /* The previous frame is complete once a new frame starts. */
        if (mv->frame_id >= 0) {
            if (mv->sector_count) mv->dropped_frames++;
            else if (!mv->frame_ready) { mv->ready_idx = mv->cur_frame; mv->frame_ready = 1; }
        }
        mv->frame_id = (int)mv->sector_header.frame_id;
        mv->sector_count = mv->sector_header.sector_count;
        mv->cur_frame ^= 1;
        frame = &mv->frames[mv->cur_frame];
        frame->width = (mv->sector_header.width + 15) & 0xfff0;
        frame->height = (mv->sector_header.height + 15) & 0xfff0;
    }
    mv->sector_count--;
    CdGetSector(&(mv->frames[mv->cur_frame].bs_data[2016 / 4 * mv->sector_header.sector_id]), 2016 / 4);
}

/* The MDEC's two tables, exactly as PSn00bSDK's DecDCTReset(0) would upload them (default quantisation tables and
 * the IDCT matrix).  They are uploaded here by hand because DecDCTReset(0)'s own upload silently does nothing on
 * pcsx_rearmed (the core never raises the MDEC busy flag for the table commands, so the second DMA write is
 * dropped): without the quantisation table every block then decodes to flat grey.  Each upload is followed by a
 * wait for the DMA channel to finish, so the two commands cannot run into each other on any emulator. */
#define MV_S0 0x5a82
#define MV_S1 0x7d8a
#define MV_S2 0x7641
#define MV_S3 0x6a6d
#define MV_S4 0x5a82
#define MV_S5 0x471c
#define MV_S6 0x30fb
#define MV_S7 0x18f8
static const DECDCTENV mv_mdec_env = {
    .iq_y = {
         2, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
        27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
        29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
        35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83
    },
    .iq_c = {
         2, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
        27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
        29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
        35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83
    },
    .dct = {
        MV_S0,  MV_S0,  MV_S0,  MV_S0,  MV_S0,  MV_S0,  MV_S0,  MV_S0,
        MV_S1,  MV_S3,  MV_S5,  MV_S7, -MV_S7, -MV_S5, -MV_S3, -MV_S1,
        MV_S2,  MV_S6, -MV_S6, -MV_S2, -MV_S2, -MV_S6,  MV_S6,  MV_S2,
        MV_S3, -MV_S7, -MV_S1, -MV_S5,  MV_S5,  MV_S1,  MV_S7, -MV_S3,
        MV_S4, -MV_S4, -MV_S4,  MV_S4,  MV_S4, -MV_S4, -MV_S4,  MV_S4,
        MV_S5, -MV_S1,  MV_S7,  MV_S3, -MV_S3, -MV_S7,  MV_S1, -MV_S5,
        MV_S6, -MV_S2,  MV_S2, -MV_S6, -MV_S6,  MV_S2, -MV_S2,  MV_S6,
        MV_S7, -MV_S5,  MV_S3, -MV_S1,  MV_S1, -MV_S3,  MV_S5, -MV_S7
    }
};
static void mv_dma0_wait(void) {
    for (int i = 0; i < 0x100000; i++) if (!(DMA_CHCR(0) & 0x01000000)) break;
}
static void mv_mdec_setup(void) {
    DecDCTReset(1);
    mv_dma0_wait(); DecDCTinSync(0);
    MDEC0 = 0x60000000;                                  /* upload the IDCT matrix */
    DecDCTinRaw((const uint32_t *)mv_mdec_env.dct, 32);
    mv_dma0_wait(); DecDCTinSync(0);
    MDEC0 = 0x40000001;                                  /* upload the quantisation tables */
    DecDCTinRaw((const uint32_t *)mv_mdec_env.iq_y, 32);
    mv_dma0_wait(); DecDCTinSync(0);
}

static void mv_cd_event_handler(CdlIntrResult event, uint8_t *payload) {
    (void)payload;
    if (event != CdlDataReady || !mv || mv->stop) return;
    if (DecDCTinSync(1)) mv->sector_pending = 1;          /* MDEC busy: defer (the DMA channels conflict) */
    else mv_sector_handler();
}

static StreamBuffer *mv_next_frame(void) {
    while (!mv->frame_ready && !mv->eof) __asm__ volatile("");
    if (!mv->frame_ready) return 0;                       /* end of film, no complete frame left */
    mv->frame_ready = 0;
    return &mv->frames[mv->ready_idx];
}

int movie_work_size(void) { return (int)sizeof(MovieWork); }

static void mv_path(char *p, const char *file) {
    int i = 0;
    p[i++] = '\\'; p[i++] = 'M'; p[i++] = 'O'; p[i++] = 'V'; p[i++] = '\\';
    for (int k = 0; file[k] && i < 20; k++) p[i++] = file[k];
    p[i] = 0;
}

int movie_has(const char *file) {
    char p[24]; CdlFILE f;
    mv_path(p, file);
    return CdSearchFile(&f, p) != 0;
}

int movie_play(const char *file, int (*skip_cb)(void), void *work, int work_len) {
    CdlFILE cf;
    char p[24];
    uint8_t mode;
    StreamBuffer *frame;
    VLC_Context vlc_ctx;

    if (!work || work_len < (int)sizeof(MovieWork)) return -1;
    mv_path(p, file);
    if (!CdSearchFile(&cf, p)) return -1;

    mv = (MovieWork *)work;
    memset(mv, 0, sizeof(MovieWork));
    mv->skip_cb = skip_cb;
    SetDefDispEnv(&mv->disp[0], 0, 0, MV_W, MV_H);
    SetDefDispEnv(&mv->disp[1], 0, MV_H, MV_W, MV_H);

    EnterCriticalSection();
    CdReadyCallback(&mv_cd_event_handler);
    ExitCriticalSection();

    mv_mdec_setup();
    DecDCTvlcCopyTableV3((VLC_TableV3 *)0x1f800000);      /* faster decompressor (scratchpad) */

    mv->frame_id = -1;
    mv->cur_frame = 0;
    mv->cur_slice = 0;
    mv->frame_ready = 0;
    mv->ready_idx = 0;
    mv->eof = 0;
    mv->result = 0;

    CdSync(0, 0);
    mode = CdlModeRT | CdlModeSpeed;                      /* real-time read at 2x; the drive plays the XA audio */
    CdControl(CdlSetmode, &mode, 0);
    CdControl(CdlReadS, &(cf.pos), 0);

    /* Wait for the first frame to be buffered, then show it. */
    if (!mv_next_frame()) goto done;

    for (;;) {
        frame = mv_next_frame();
        if (!frame) break;

        if (DecDCTvlcStart(&vlc_ctx, frame->mdec_data, (int)(sizeof(frame->mdec_data) / 4), frame->bs_data))
            continue;                                      /* bad frame: wait for the next one */

        VSync(0);
        DecDCTinSync(0);
        DecDCToutSync(0);

        mv->fb_active ^= 1;
        PutDispEnv(&mv->disp[mv->fb_active]);
        SetDispMask(1);
        DrawSync(0);

        if (mv->frames_shown >= SKIP_GUARD && mv->skip_cb && mv->skip_cb()) { mv->result = 1; break; }
        mv->frames_shown++;

        DecDCTin(frame->mdec_data, DECDCT_MODE_16BPP);
        mv->slice_pos.x = 0;
        mv->slice_pos.y = mv->fb_active ? MV_H : 0;
        mv->slice_pos.w = BLOCK_SIZE;
        mv->slice_pos.h = (short)frame->height;
        mv->frame_width = frame->width;
        /* decode one 16-pixel slice at a time: wait for it, copy it into the framebuffer, start the next */
        for (int sx = 0; sx < mv->frame_width; sx += BLOCK_SIZE) {
            if (mv->sector_pending) { mv_sector_handler(); mv->sector_pending = 0; }
            DecDCTout(mv->slices[mv->cur_slice], BLOCK_SIZE * mv->slice_pos.h / 2);
            DecDCToutSync(0);
            LoadImage(&mv->slice_pos, (uint32_t *)mv->slices[mv->cur_slice]);
            mv->cur_slice ^= 1;
            mv->slice_pos.x += BLOCK_SIZE;
        }
        DrawSync(0);
    }

done:
    mv->stop = 1;
    EnterCriticalSection();
    CdReadyCallback(0);
    ExitCriticalSection();
    CdControlB(CdlPause, 0, 0);
    DecDCTinSync(0);
    DecDCToutSync(0);
    DrawSync(0);
    VSync(0);

    {
        int r = mv->result;
        mv = 0;
        return r;
    }
}
