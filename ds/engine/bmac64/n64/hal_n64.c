/* N64 front end for BMAC GOES TO WAR: 320x240 16bpp, joypad + analog stick, two square voices and a noise burst.
 * The frame is rendered in the console's native 5551 format (BM_N64_5551) and copied to the display with no conversion. */
#define BM_N64_5551 1
#define BM_FB32 1
#include <libdragon.h>
#include <string.h>
#include "notareal_splash.h"
#include "nr_present32.h"
#ifdef BM_SHOWFPS
static unsigned bm_ticks(void) { return get_ticks(); }
#endif
/* the studio's data block lives in nrg_data.c (its own file so the compiler cannot fold the empty block away) */
extern const unsigned char nr_gamedata[];
#define BM_GAMEDATA_CAP (64 * 1024)
#define BM_GAMEDATA nr_gamedata
#include "../source/bmac.c"
static int bf[2], bl[2], nz; static uint32_t bph[2], lfsr = 1; static uint32_t last_tick;
void h_blip(int hz, int ch) { bf[ch & 1] = hz; bl[ch & 1] = 7; }
void h_shot(int big) { nz = big ? 12 : 6; }
static void snd_fill(void)
{
    if (!audio_can_write()) return;
    short *b = audio_write_begin(); int n = audio_get_buffer_length(), i, v;
    for (i = 0; i < n; i++)
    {   int s = 0;
        for (v = 0; v < 2; v++) if (bl[v]) { bph[v] += (uint32_t)bf[v] * 65536u / 32000u; s += ((bph[v] & 0xFFFF) < 32768 ? 1 : -1) * 1800; }
        if (nz) { lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u); s += (lfsr & 1 ? 1 : -1) * nz * 200; }
        b[i * 2] = b[i * 2 + 1] = (short)s;
    }
    audio_write_end();
    for (v = 0; v < 2; v++) if (bl[v]) bl[v]--;
    if (nz) nz--;
}
/* The stick is kept as two plain ints, not as a copy of libdragon's joypad_inputs_t. That struct is packed, so
 * assigning the whole of it makes GCC copy 12 bytes with LDL/LDR (and store them with SDL/SDR), which the stock
 * ARM64 recompiler in the RG DS Plus ParaLLEl N64 core breaks on. Read the two bytes it needs instead. */
static int pad_sx, pad_sy; static joypad_buttons_t pad_h;
unsigned h_keys(void)
{
    unsigned r = 0; joypad_poll(); pad_h = joypad_get_buttons_held(JOYPAD_PORT_1);
    { joypad_inputs_t in = joypad_get_inputs(JOYPAD_PORT_1); pad_sx = in.stick_x; pad_sy = in.stick_y; }
    /* the stick walks (K_UP/DOWN/LEFT/RIGHT) and the d-pad LOOKS, like the right stick of a modern shooter. The two are
     * separate controls on purpose: the view must never be built from the walk. */
    if (pad_sy > 40) r |= K_UP; if (pad_sy < -40) r |= K_DOWN;
    if (pad_sx < -40) r |= K_LEFT; if (pad_sx > 40) r |= K_RIGHT;
    if (pad_h.d_up) r |= K_LU; if (pad_h.d_down) r |= K_LD; if (pad_h.d_left) r |= K_LL; if (pad_h.d_right) r |= K_LR;
    if (pad_h.c_left) r |= K_SL; if (pad_h.c_right) r |= K_SR; if (pad_h.z) r |= K_FIRE; if (pad_h.a) r |= K_KICK; if (pad_h.b) r |= K_RELOAD;
    if (pad_h.r) r |= K_GREN; if (pad_h.l) r |= K_ABIL; if (pad_h.c_up) r |= K_WEAP; if (pad_h.c_down) r |= K_USE; if (pad_h.start) r |= K_START;
    return r;
}
void h_stick(int *sx, int *sy)
{
    int x = pad_sx, y = pad_sy; if (x > -9 && x < 9) x = 0; if (y > -9 && y < 9) y = 0;
    *sx = x * 100 / 80; *sy = y * 100 / 80;
}
int h_steps(void)
{
    uint32_t now = get_ticks(), dt = now - last_tick; last_tick = now; int n = (int)((dt + TICKS_PER_SECOND / 120) / (TICKS_PER_SECOND / 60)); if (n < 1) n = 1; if (n > 3) n = 3; return n;
}
#ifdef BM_SHOWFPS
static uint32_t fps_t0; static int fps_n;
#endif
/* 32-bit display (the handheld core mis-decodes 16-bit framebuffers, see nr_present32.h): the game draws straight into the 32-bit surface
 * (the 160x120 world is converted while it is doubled; HUD and text write 32-bit pixels). */
static surface_t *cur_surf;
pix_t *h_frame(void) { cur_surf = display_get(); return (pix_t *)cur_surf->buffer; }
void h_present(const pix_t *buf)
{
#ifdef BM_SHOWFPS
    fps_n++; { uint32_t now = get_ticks(); if (now - fps_t0 >= TICKS_PER_SECOND) { bm_fps = fps_n; fps_n = 0; fps_t0 = now; } }
#endif
    (void)buf; data_cache_hit_writeback(cur_surf->buffer, cur_surf->stride * cur_surf->height);
    display_show(cur_surf); snd_fill();
}
int main(void)
{
    debug_init_isviewer(); debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    joypad_init(); audio_init(32000, 4);
    notareal_splash_cpu();          /* every Notareal ROM opens on the logo */
    last_tick = get_ticks();
    bm_run();
    return 0;
}
