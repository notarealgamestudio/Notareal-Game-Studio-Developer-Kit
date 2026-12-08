/* Host stand-in for <libdragon.h>, used only by ds/tests/wr64_frame_bench.c so the real N64 front end
 * (engine/wrestling64/source/main.c) compiles and can be timed on a PC. It is not a libdragon emulator:
 * the display is a malloc'd 32-bit surface, the pad is silent, audio is discarded and EEPROM is absent,
 * so what it measures is the CPU work of the frame (rasteriser, framebuffer passes, audio mixing), not
 * the N64's memory bandwidth or the RDP. Never shipped in a ROM: the ROM build does not have this
 * directory on its include path. */
#ifndef HOSTSTUB_LIBDRAGON_H
#define HOSTSTUB_LIBDRAGON_H
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* display */
typedef struct { void *buffer; int stride; int height; int width; } surface_t;
enum { RESOLUTION_320x240 = 0, DEPTH_32_BPP = 1, GAMMA_NONE = 0, FILTERS_DISABLED = 0 };
static surface_t host_surface;
static inline surface_t *display_get(void) {
    if (!host_surface.buffer) {
        host_surface.width = 320; host_surface.height = 240; host_surface.stride = 320 * 4;
        host_surface.buffer = calloc(320 * 240, 4);
    }
    return &host_surface;
}
static inline void display_show(surface_t *s) { (void)s; }
static inline void display_init(int a, int b, int c, int d, int e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
static inline void data_cache_hit_writeback(void *p, unsigned n) { (void)p; (void)n; }

/* filesystem, debug, timer */
static inline void dfs_init(int loc) { (void)loc; }
#define DFS_DEFAULT_LOCATION 0
static inline void debug_init_isviewer(void) {}
static inline void debug_init_usblog(void) {}
uint32_t get_ticks_ms(void);          /* supplied by the benchmark, which owns the fake clock */

/* joypad: a silent pad unless the benchmark sets host_pad */
typedef struct { int d_up, d_down, d_left, d_right, a, b, z, r, l, c_up, c_down, c_left, c_right, start; } joypad_buttons_t;
typedef struct { int stick_x, stick_y; } joypad_inputs_t;
#define JOYPAD_PORT_1 0
extern joypad_buttons_t host_held, host_pressed;
extern joypad_inputs_t host_inputs;
static inline void joypad_init(void) {}
static inline void joypad_poll(void) {}
static inline joypad_buttons_t joypad_get_buttons_held(int p) { (void)p; return host_held; }
static inline joypad_buttons_t joypad_get_buttons_pressed(int p) { (void)p; return host_pressed; }
static inline joypad_inputs_t joypad_get_inputs(int p) { (void)p; return host_inputs; }

/* audio: the mixer still runs, its bytes are thrown away */
#define EEPROM_NONE 0
static inline int audio_can_write(void) { return 1; }
static short host_audio[2 * 1024];
static inline short *audio_write_begin(void) { return host_audio; }
static inline int audio_get_buffer_length(void) { return 480; }   /* 28800 Hz / 60 */
static inline void audio_write_end(void) {}
static inline void audio_init(int hz, int ch) { (void)hz; (void)ch; }
static inline int eeprom_present(void) { return EEPROM_NONE; }
static inline void eeprom_read_bytes(void *p, int a, int b) { (void)p; (void)a; (void)b; }
static inline void eeprom_write_bytes(void *p, int a, int b) { (void)p; (void)a; (void)b; }

#endif
