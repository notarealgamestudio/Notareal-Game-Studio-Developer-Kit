/* Pre-rendered PlayStation .STR movies (MDEC video + CD-XA audio) from the disc folder \MOV.
 *
 * movie.c adapts PSn00bSDK's mdec/strvideo example: the CD drive streams the .STR file in real-time
 * mode, the CPU decompresses each frame's bitstream (DecDCTvlcStart), the MDEC decodes it and its
 * slices are copied into the game's two VRAM framebuffers.  The player needs a RAM work area for its
 * two frame buffers; main.c lends it the stage asset pool, which is dead while a movie runs. */
#ifndef NR_MOVIE_H
#define NR_MOVIE_H

/* 1 if \MOV\<file> is on the disc, else 0 (the engine then keeps its in-engine scene) */
int movie_has(const char *file);

/* Play \MOV\<file>.  skip_cb is asked once per shown frame (after a short guard) and returns 1 to
 * stop; pass 0 for no skipping.  work/work_len is the scratch pool (must hold movie_work_size()).
 * Returns 0 when the film played to its end, 1 when it was skipped, -1 when it could not start. */
int movie_play(const char *file, int (*skip_cb)(void), void *work, int work_len);

/* bytes of scratch pool movie_play() needs */
int movie_work_size(void);

#endif
