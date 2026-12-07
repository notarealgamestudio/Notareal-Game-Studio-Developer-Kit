/* N64 front end for RICHMOND 64: 320x240 5551 framebuffer, joypad + stick, a square-wave engine, gunshots and blips.
 * The world is rendered at 160x120 and doubled; the HUD and text draw at full size. */
#define RG_N64_5551 1
#define RG_FB32 1
#include <libdragon.h>
#include <string.h>
#include "notareal_splash.h"
#include "nr_present32.h"
#include "../source/richmond.c"

static int bf, bl; static unsigned bph, bph2, lfsr = 1; static int nz;
static float eng_rpm, eng_thr;
void h_blip(int hz, int ch) { (void)ch; bf = hz; bl = 7; }
int h_save_read(void *b, int n) { if (eeprom_present() == EEPROM_NONE) return 0; eeprom_read_bytes((uint8_t *)b, 0, n); return 1; }
void h_save_write(const void *b, int n) { if (eeprom_present() != EEPROM_NONE) eeprom_write_bytes((const uint8_t *)b, 0, n); }
void h_shot(int big) { nz = big ? 13 : 6; }
void h_engine(float rpm, float thr) { eng_rpm = rpm; eng_thr = thr; }
static void snd_fill(void)
{
    if (!audio_can_write()) return;
    short *b = audio_write_begin();
    int n = audio_get_buffer_length();
    unsigned step = (unsigned)(160.0f + eng_rpm * 520.0f + eng_thr * 120.0f);
    int vol = eng_rpm > 0.02f ? (int)(700.0f + eng_thr * 900.0f) : 0;
    for (int i = 0; i < n; i++) {
        int s = 0;
        bph += step * 65536u / 32000u;
        if (vol) s += ((bph & 0xFFFF) < 32768 ? 1 : -1) * vol;
        if (bl) { bph2 += (unsigned)bf * 65536u / 32000u; s += ((bph2 & 0xFFFF) < 32768 ? 1 : -1) * 1500; }
        if (nz) { lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u); s += (lfsr & 1 ? 1 : -1) * nz * 220; }
        if (s > 32000) s = 32000;
        if (s < -32000) s = -32000;
        b[i * 2] = b[i * 2 + 1] = (short)s;
    }
    audio_write_end();
    if (bl) bl--;
    if (nz) nz--;
}
static joypad_inputs_t pad_in; static joypad_buttons_t pad_h;
unsigned h_keys(void)
{
    unsigned r = 0;
    joypad_poll();
    pad_h = joypad_get_buttons_held(JOYPAD_PORT_1);
    pad_in = joypad_get_inputs(JOYPAD_PORT_1);
    if (pad_h.d_up || pad_in.stick_y > 40) r |= K_UP;
    if (pad_h.d_down || pad_in.stick_y < -40) r |= K_DOWN;
    if (pad_h.d_left || pad_in.stick_x < -40) r |= K_LEFT;
    if (pad_h.d_right || pad_in.stick_x > 40) r |= K_RIGHT;
    if (pad_h.z) r |= K_FIRE;
    if (pad_h.a) r |= K_KICK;
    if (pad_h.b) r |= K_RELOAD;
    if (pad_h.r) r |= K_ACT;
    if (pad_h.l) r |= K_SPRINT;
    if (pad_h.c_up) r |= K_WEAP;
    if (pad_h.c_down) r |= K_EXIT;
    if (pad_h.c_left || pad_h.c_right) r |= K_CAM;
    if (pad_h.start) r |= K_START;
    return r;
}
void h_stick(int *sx, int *sy)
{
    int x = pad_in.stick_x, y = pad_in.stick_y;
    if (x > -9 && x < 9) x = 0;
    if (y > -9 && y < 9) y = 0;
    if (pad_h.d_up || pad_h.d_down || pad_h.d_left || pad_h.d_right) { x = 0; y = 0; }
    *sx = x * 100 / 80; *sy = y * 100 / 80;
}
int h_steps(void)
{
    static uint32_t last;
    uint32_t now = get_ticks(), dt = now - last;
    if (!last) last = now;
    last = now;
    int n = (int)((dt + TICKS_PER_SECOND / 120) / (TICKS_PER_SECOND / 60));
    if (n < 1) n = 1; if (n > 3) n = 3;
    return n;
}
static surface_t *cur_surf;
pix_t *h_frame(void) { cur_surf = display_get(); return (pix_t *)cur_surf->buffer; }
void h_present(const pix_t *buf)
{
    (void)buf;
    data_cache_hit_writeback(cur_surf->buffer, cur_surf->stride * cur_surf->height);
    display_show(cur_surf);
    snd_fill();
}
int main(void)
{
    debug_init_isviewer();
    debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    joypad_init();
    audio_init(32000, 4);
    notareal_splash_cpu();
    rich_run();
    return 0;
}
