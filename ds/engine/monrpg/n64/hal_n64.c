/* Nintendo 64 HAL (libdragon): 320x240 16bpp framebuffer, the shared soft renderer, analogue pad/d-pad. */
#include <libdragon.h>
#include <string.h>
#include "../../../../n64/notareal_splash.h"
#include "../../../../n64/nr_present32.h"
#include "../source/mon.h"
#include "../source/softfb.h"

static u8 vnote[2], vvol[2];
static u32 ph[2];

void hal_init(void) {
    dfs_init(DFS_DEFAULT_LOCATION);   /* the logo sprite lives in the ROM filesystem; without this the splash asserts "File not found: rom:/nr_logo.sprite" */
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    joypad_init();
    audio_init(32000, 4);
    notareal_splash_cpu();            /* every Notareal ROM opens on the logo */
}
void hal_clear(u8 c) { sf_clear(c); }
void hal_rect(i16 x, i16 y, i16 w, i16 h, u8 c) { sf_rect(x, y, w, h, c); }
void hal_creature(i16 x, i16 y, i16 w, u8 shape, u8 tint, u8 flip) { sf_creature(x, y, w, shape, tint, flip); }
static void snd_fill(void) {
    int i, v, n;
    short *b;
    if (!audio_can_write()) return;
    b = audio_write_begin(); n = audio_get_buffer_length();
    for (i = 0; i < n; i++) {
        int s = 0;
        for (v = 0; v < 2; v++) if (vnote[v]) {
            u32 f = 440u * (u32)(1u << ((vnote[v] - 57) / 12)) / (u32)(1u << ((57 - vnote[v]) % 12));
            ph[v] += f * 65536u / 32000u;
            s += ((ph[v] & 0xFFFF) < 32768 ? 1 : -1) * vvol[v] * 70;
        }
        b[i * 2] = b[i * 2 + 1] = (short)s;
    }
    audio_write_end();
}
void hal_frame(void) {
    surface_t *d = display_get(); uint32_t *dst = (uint32_t *)d->buffer; int stride = d->stride / 4, x, y;   /* 32-bit display, see nr_present32.h */
    for (y = 0; y < HAL_SCR_H; y++) {
        uint32_t *row = dst + y * stride; const u8 *src = FB + y * HAL_SCR_W;
        for (x = 0; x < HAL_SCR_W; x++) row[x] = nr_px32(PAL16[src[x]]);
    }
    data_cache_hit_writeback(d->buffer, d->stride * d->height);
    display_show(d);
    snd_fill();
}
u8 hal_pad(void) {
    u8 r = 0;
    joypad_poll();
    joypad_buttons_t h = joypad_get_buttons_held(JOYPAD_PORT_1);
    if (h.d_right || h.c_right) r |= P_R;
    if (h.d_left || h.c_left) r |= P_L;
    if (h.d_down || h.c_down) r |= P_D;
    if (h.d_up || h.c_up) r |= P_U;
    if (h.a) r |= P_A;
    if (h.b || h.z) r |= P_B;
    if (h.start) r |= P_START;
    return r;
}
void hal_sound(u8 voice, u8 note, u8 vol) { if (voice < 2) { vnote[voice] = note; vvol[voice] = vol; } }
int hal_save(const void *data, int n) { (void)data; (void)n; return 0; }
int hal_load(void *data, int n) { (void)data; (void)n; return 0; }
