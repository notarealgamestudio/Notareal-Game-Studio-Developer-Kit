/* Host regression test for the AKI song player (source/akim.c). Build and run:
 *   cc -std=c99 -I ds/engine/wrestling64/source ds/tests/test_akim.c \
 *      ds/engine/wrestling64/source/akim.c -lm -o /tmp/test_akim && /tmp/test_akim
 *
 * The fixture is a real AKIM section in the format kit/nrwrestling64.js writes: one song, one track, the commands a
 * theme opens with (wave, envelope, pan, volume), a stretch of notes and either an endless loop or a stop. */
#include "akim.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static unsigned char bank[8192];
static unsigned n;
static void put(unsigned b) { bank[n++] = (unsigned char)b; }
static void put32(unsigned v) { put(v & 255); put((v >> 8) & 255); put((v >> 16) & 255); put((v >> 24) & 255); }

/* loop: 1 opens and closes the track with loop_start 0xFF (the endless shape); 0 ends it with stop. */
static unsigned build(int loop) {
    n = 0;
    for (const char *m = "AKIM"; *m; m++) put(*m);
    put(1); put(0); put(1); put(0);                       /* version, -, one song, - */
    for (const char *m = "TEST"; *m; m++) put(*m);
    unsigned entry = n; put32(0); put32(0);               /* offset and size, filled below */
    unsigned song_at = n;
    for (const char *m = "SONG"; *m; m++) put(*m);
    put(1); put(120); put(1); put(1);                     /* version, bpm, one track, one envelope */
    const unsigned char env[7] = { 255, 0, 2, 210, 10, 120, 70 };
    for (int i = 0; i < 7; i++) put(env[i]);
    unsigned table_at = n; put(0); put(0);
    unsigned track_at = n;
    put(0x81); put(0); put(0x90); put(0); put(0x9C); put(0x80); put(0xA6); put(200);
    if (loop) { put(0x95); put(0xFF); }
    for (int i = 0; i < 8; i++) { put(60 + (i % 4) * 2); put(30); }   /* C4 D4 E4 F4, 30 ticks = an eighth at 120 bpm */
    if (loop) { put(0x95); put(0xFF); } else put(0x80);
    unsigned song_len = n - song_at;
    bank[table_at] = (unsigned char)((track_at - song_at) & 255);
    bank[table_at + 1] = (unsigned char)((track_at - song_at) >> 8);
    for (int i = 0; i < 4; i++) bank[entry + i] = (unsigned char)((song_at >> (8 * i)) & 255);
    for (int i = 0; i < 4; i++) bank[entry + 4 + i] = (unsigned char)((song_len >> (8 * i)) & 255);
    return n;
}

static int render_second(int ticks, int *peak) {
    short buf[480 * 2];
    double sum = 0;
    *peak = 0;
    for (int f = 0; f < ticks; f++) {
        akim_tick();
        memset(buf, 0, sizeof buf);
        akim_render(buf, 480, 28800);
        for (int i = 0; i < 960; i++) {
            int v = buf[i] < 0 ? -buf[i] : buf[i];
            if (v > *peak) *peak = v;
            sum += (double)v * v;
        }
    }
    return (int)sqrt(sum / (double)(ticks * 960));
}

int main(void) {
    unsigned len = build(1);
    assert(akim_start(bank, len, "TEST") == 0);
    assert(akim_playing());
    assert(strcmp(akim_song_id(), "TEST") == 0);
    assert(akim_song_bpm() == 120);
    int peak = 0, rms = render_second(60, &peak);
    assert(peak > 200);
    assert(rms > 40);
    /* the endless loop keeps the song alive long past the notes it holds */
    for (int f = 0; f < 900; f++) akim_tick();
    assert(akim_playing());

    /* a track that ends in stop finishes */
    len = build(0);
    assert(akim_start(bank, len, "TEST") == 0);
    peak = 0;
    render_second(60, &peak);
    assert(peak > 200);
    for (int f = 0; f < 600; f++) akim_tick();
    assert(!akim_playing());

    /* a ROM without a music bank simply has no music, and says so */
    assert(akim_start((const unsigned char *)"nope", 4, "TEST") != 0);
    assert(strlen(akim_last_error()) > 0);

    printf("test_akim: OK (peak %d)\n", peak);
    return 0;
}
