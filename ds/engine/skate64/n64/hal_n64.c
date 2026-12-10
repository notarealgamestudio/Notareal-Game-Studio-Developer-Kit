/* N64 front end for the software 3D skate engine: 320x240 16bpp framebuffer, joypad, two voices and a noise burst. */
#include <libdragon.h>
#include <string.h>
#include "notareal_splash.h"
#include "nr_present32.h"
#include "../source/skate64.c"
static int bf[2], bl[2], nz; static uint32_t bph[2], lfsr = 1;
void h_blip(int hz, int ch) { while (hz > 700) hz >>= 1; bf[ch & 1] = hz; bl[ch & 1] = 6; }   /* quiet, low, fading: the old full-volume 1-2 kHz squares were the annoying beeps */
void h_shot(int big) { nz = big ? 14 : 8; }
static void snd_fill(void)
{
    if (!audio_can_write()) return;
    short *b = audio_write_begin(); int n = audio_get_buffer_length(), i, v;
    for (i = 0; i < n; i++)
    {   int s = 0;
        for (v = 0; v < 2; v++) if (bl[v]) { bph[v] += (uint32_t)bf[v] * 65536u / 32000u; s += ((bph[v] & 0xFFFF) < 32768 ? 1 : -1) * 260 * bl[v]; }
        if (nz) { lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u); s += (lfsr & 1 ? 1 : -1) * nz * 60; }
        b[i * 2] = b[i * 2 + 1] = (short)s;
    }
    audio_write_end();
    for (v = 0; v < 2; v++) if (bl[v]) bl[v]--;
    if (nz) nz--;
}
/* N64 pad -> engine keys: A ollie, B trick, Z grind, C-down manual, C-up grab, L brake, stick/D-pad steer. */
unsigned h_keys(void)
{
    unsigned r = 0; joypad_poll(); joypad_buttons_t h = joypad_get_buttons_held(JOYPAD_PORT_1); joypad_inputs_t in = joypad_get_inputs(JOYPAD_PORT_1);
    if (h.d_up || in.stick_y > 25) r |= KEY_UP; if (h.d_down || in.stick_y < -25) r |= KEY_DOWN;
    if (h.d_up) r |= KEY_DUP; if (h.d_down) r |= KEY_DDOWN;   /* the D-pad alone starts a manual (skate64.c) */
    if (h.d_left || h.c_left || in.stick_x < -25) r |= KEY_LEFT; if (h.d_right || h.c_right || in.stick_x > 25) r |= KEY_RIGHT;
    if (h.l || h.r) r |= KEY_R; if (h.a) r |= KEY_A; if (h.b) r |= KEY_B;   /* L or R: revert */
    if (h.z) r |= KEY_X; if (h.c_down) r |= KEY_L; if (h.c_up) r |= KEY_Y;   /* Z grind, C-down manual, C-up grab (matches the pause page) */
    if (h.start) r |= KEY_START;
    return r;
}
void h_present(const u16 *fb)
{
    nr_present32_bgr555_lut(fb); snd_fill();   /* 32-bit display: the handheld core mis-decodes 16-bit framebuffers (nr_present32.h) */
}
void h_save_read(void *p, int n) { if (eeprom_present() != EEPROM_NONE) eeprom_read_bytes((uint8_t *)p, 0, n); else memset(p, 0, n); }
void h_save_write(const void *p, int n) { if (eeprom_present() != EEPROM_NONE) eeprom_write_bytes((const uint8_t *)p, 0, n); }
int main(void)
{
    debug_init_isviewer(); debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    joypad_init(); audio_init(32000, 4);
    notareal_splash_cpu();          /* every Notareal ROM opens on the logo */
    sk_run();
    return 0;
}
