/* AKI music: the sng sequence format and a four-voice player.
 *
 * The bytes are the format AKI's N64 wrestling games use (see kit/nrwrestling64.js for the writer and
 * https://martymonero.com/blog/aki-n64-wrestling-music-format for the format itself):
 *
 *   byte < 0x80          a note (MIDI number, 0x60 rest), then its length
 *        length           1 byte under 0x80, else 15 bits over two bytes, high byte first with bit 7 set
 *   byte 0x80 .. 0xAC    a command: 0x80 stop, 0x81 wave n, 0x8B fixed_length, 0x90 envelope n,
 *                        0x95 loop_start c, 0x9C pan p (p >> 1), 0xA6 volume v
 *
 * A song lives in an AKIM section of the game-data block; the section holds a small table of songs, so the engine
 * can switch from the menu tune to a wrestler's entrance theme. This file has no libdragon dependency: the host
 * tests in ds/tests/test_akim.c link it directly.
 */
#ifndef AKIM_H
#define AKIM_H

/* Start the song `id` (four characters, e.g. "MENU") from an AKIM section. Returns 0 on success, -1 if the section
 * is missing or the song is malformed; akim_last_error() says which. Rendering rate is set on the first render. */
int akim_start(const unsigned char *bank, unsigned len, const char *id);
void akim_stop(void);
int akim_playing(void);
const char *akim_last_error(void);
/* The player is stepped once per video frame, sixty times a second, as the AKI player is. */
void akim_tick(void);
/* Adds the song to an interleaved stereo buffer of `frames` samples; the engine mixes its effects over it. */
void akim_render(short *stereo, int frames, int rate);
/* The song the engine is playing: its id and beats per minute, for the HUD. */
const char *akim_song_id(void);
int akim_song_bpm(void);

#endif
