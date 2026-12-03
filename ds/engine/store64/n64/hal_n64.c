/* N64 front end for BMAC GOES TO WAR: 320x240 16bpp, joypad + analog stick, two square voices and a noise burst.
 * The frame is rendered in the console's native 5551 format (BM_N64_5551) and copied to the display with no conversion. */
#define BM_N64_5551 1
#define BM_FB32 1
#define BM_RDPBLIT 1
#include <libdragon.h>
#include <string.h>
#include "notareal_splash.h"
#include "nr_present32.h"
#ifdef BM_SHOWFPS
static int bm_fps;
#endif
#include "../source/store.c"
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
static joypad_inputs_t pad_in; static joypad_buttons_t pad_h;
unsigned h_keys(void)
{
    unsigned r = 0; joypad_poll(); pad_h = joypad_get_buttons_held(JOYPAD_PORT_1); pad_in = joypad_get_inputs(JOYPAD_PORT_1);
    if (pad_h.d_up || pad_in.stick_y > 40) r |= K_UP; if (pad_h.d_down || pad_in.stick_y < -40) r |= K_DOWN;
    if (pad_h.d_left || pad_in.stick_x < -40) r |= K_LEFT; if (pad_h.d_right || pad_in.stick_x > 40) r |= K_RIGHT;
    if (pad_h.c_left) r |= K_SL; if (pad_h.c_right) r |= K_SR; if (pad_h.z) r |= K_FIRE; if (pad_h.a) r |= K_KICK; if (pad_h.b) r |= K_RELOAD;
    if (pad_h.r) r |= K_GREN; if (pad_h.l) r |= K_ABIL; if (pad_h.c_up) r |= K_WEAP; if (pad_h.c_down) r |= K_USE; if (pad_h.start) r |= K_START;
    return r;
}
void h_stick(int *sx, int *sy)
{
    int x = pad_in.stick_x, y = pad_in.stick_y; if (x > -9 && x < 9) x = 0; if (y > -9 && y < 9) y = 0;
    if (pad_h.d_up || pad_h.d_down || pad_h.d_left || pad_h.d_right) { x = 0; y = 0; }      /* the d-pad overrides the stick with full digital values */
    *sx = x * 100 / 80; *sy = y * 100 / 80;
}
void h_start(void) {}
int h_steps(void)
{
    uint32_t now = get_ticks(), dt = now - last_tick; last_tick = now; int n = (int)((dt + TICKS_PER_SECOND / 120) / (TICKS_PER_SECOND / 60)); if (n < 1) n = 1; if (n > 3) n = 3; return n;
}
#ifdef BM_SHOWFPS
static uint32_t fps_t0; static int fps_n;
#endif
/* 32-bit display (the handheld core mis-decodes 16-bit framebuffers, see nr_present32.h): the game draws straight into the 32-bit surface
 * (the 160x120 world is converted while it is doubled; HUD and text write 32-bit pixels). */
#ifdef BM_SHOWFPS
unsigned bm_prof[10]; unsigned bm_ticks(void) { return get_ticks(); }
static unsigned bm_shown[10]; static int bm_pn;
#endif
static surface_t *cur_surf;
/* Draw the CPU-rendered world (N64 RGBA5551) into the display with the RDP: no per-pixel CPU conversion. The CPU only touches the buffer again
 * after rdpq_detach_wait(), when it draws the HUD and text through the uncached alias. */
void h_world_blit(const void *px, int w, int h)
{
    data_cache_hit_writeback((void *)px, w * h * 2);
    surface_t src = surface_make((void *)px, FMT_RGBA16, w, h, w * 2);
    rdpq_attach(cur_surf, NULL);
    rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_TEX); rdpq_mode_filter(FILTER_BILINEAR);
    rdpq_tex_blit(&src, 0, 0, &(rdpq_blitparms_t){ .scale_x = 320.0f / w, .scale_y = 240.0f / h });
    /* vignette: black gradient strips with alpha, blended by the RDP (replaces the CPU pass: ~8 ms, and no banding) */
    rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    { const float a = 0.42f, wdt = 58.0f, ay = 0.30f, hy = 26.0f;
      float p0[6] = { 0, 0, 0, 0, 0, a }, p1[6] = { wdt, 0, 0, 0, 0, 0 }, p2[6] = { wdt, 240, 0, 0, 0, 0 }, p3[6] = { 0, 240, 0, 0, 0, a };
      rdpq_triangle(&TRIFMT_SHADE, p0, p1, p2); rdpq_triangle(&TRIFMT_SHADE, p0, p2, p3);
      float q0[6] = { 320, 0, 0, 0, 0, a }, q1[6] = { 320 - wdt, 0, 0, 0, 0, 0 }, q2[6] = { 320 - wdt, 240, 0, 0, 0, 0 }, q3[6] = { 320, 240, 0, 0, 0, a };
      rdpq_triangle(&TRIFMT_SHADE, q0, q1, q2); rdpq_triangle(&TRIFMT_SHADE, q0, q2, q3);
      float t0[6] = { 0, 0, 0, 0, 0, ay }, t1[6] = { 320, 0, 0, 0, 0, ay }, t2[6] = { 320, hy, 0, 0, 0, 0 }, t3[6] = { 0, hy, 0, 0, 0, 0 };
      rdpq_triangle(&TRIFMT_SHADE, t0, t1, t2); rdpq_triangle(&TRIFMT_SHADE, t0, t2, t3);
      float b0[6] = { 0, 240, 0, 0, 0, ay }, b1[6] = { 320, 240, 0, 0, 0, ay }, b2[6] = { 320, 240 - hy, 0, 0, 0, 0 }, b3[6] = { 0, 240 - hy, 0, 0, 0, 0 };
      rdpq_triangle(&TRIFMT_SHADE, b0, b1, b2); rdpq_triangle(&TRIFMT_SHADE, b0, b2, b3); }
    rdpq_detach_wait();
}
pix_t *h_frame(void)
{
#ifdef BM_SHOWFPS
    unsigned t0 = get_ticks(); cur_surf = display_get(); bm_prof[9] += get_ticks() - t0;
#else
    cur_surf = display_get();
#endif
    return (pix_t *)cur_surf->buffer;
}
void h_present(const pix_t *buf)
{
#ifdef BM_SHOWFPS
    fps_n++; { uint32_t now = get_ticks(); if (now - fps_t0 >= TICKS_PER_SECOND) { bm_fps = fps_n; fps_n = 0; fps_t0 = now; } }
#endif
#ifdef BM_SHOWFPS
    { char fb_[16]; itoa_(bm_fps, fb_); rect(150, 200, 170, 40, 0); txt(154, 202, fb_, RGB15(31, 31, 0), 2); { char hx[12]; itoa_((int)(((unsigned)cur_surf->buffer) >> 24), hx); txt(154, 228, hx, RGB15(0, 31, 31), 1); }
      { static unsigned cal; static int calc; if (!calc) { calc = 1; volatile unsigned acc = 0; unsigned t0 = get_ticks(); for (unsigned i = 0; i < 100000; i++) acc += i; cal = (get_ticks() - t0); } itoa_(cal, fb_); txt(200, 228, fb_, RGB15(31, 0, 31), 1); }
      bm_pn++; if (bm_pn >= 8) { for (int i = 0; i < 10; i++) { bm_shown[i] = bm_prof[i] / 8 / 46875; bm_prof[i] = 0; } bm_pn = 0; }
      for (int i = 0; i < 10; i++) { itoa_(bm_shown[i], fb_); txt(190 + (i % 5) * 26, 202 + (i / 5) * 14, fb_, RGB15(31, 31, 31), 1); } }
#endif
    (void)buf;      /* the display buffer is written through its uncached alias / by the RDP, so no cache writeback is needed */
    display_show(cur_surf); snd_fill();
}
int main(void)
{
    debug_init_isviewer(); debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    rdpq_init(); joypad_init(); audio_init(32000, 4);
    notareal_splash_cpu();          /* every Notareal ROM opens on the logo */
    last_tick = get_ticks();
    store_run();
    return 0;
}
