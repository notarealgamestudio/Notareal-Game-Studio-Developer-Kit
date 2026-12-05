/* NOTAREAL N64: 32-bit screen output for every game.
 *
 * WHY: on the target handheld (RG DS Plus, stock RetroArch ParaLLEl N64) a 16-bit (RGBA5551) framebuffer written by the CPU is decoded wrongly:
 * flat 0/31 colours look right but gradients, dimmed areas and anything with in-between values turn into saturated stripes and blocks.
 * Photographed with engine/fbtest (mode 3 wrong, mode 6 = 32 bit right). The 32-bit framebuffer displays correctly.
 * So every game keeps rendering into its own 16-bit colour buffer (cheap, 5551 or BGR555) and converts it to a 32-bit display surface here.
 *
 * USE: display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
 *      then each frame: nr_present32_5551(buf)  (buf = 320x240 u16, RGBA5551)  or  nr_present32_bgr555(buf)  (bit0-4 red, 5-9 green, 10-14 blue)
 * The conversion is two 256-entry lookups per pixel (5 bits expanded to 8 with bit replication, so white is 255). */
#ifndef NR_PRESENT32_H
#define NR_PRESENT32_H
#include <libdragon.h>
#include <stdint.h>
static uint32_t nr_thi[256], nr_tlo[256]; static int nr_tinit;
static void nr_present32_tables(void)
{
    for (int v = 0; v < 256; v++)
    {   uint32_t R = v >> 3, gh = v & 7, r8 = (R << 3) | (R >> 2);                     /* high byte of 5551: rrrrrggg */
        nr_thi[v] = (r8 << 24) | ((((gh << 5) | gh) & 255u) << 16);
        uint32_t gl = v >> 6, B = (v >> 1) & 31, b8 = (B << 3) | (B >> 2);              /* low byte: ggbbbbba */
        nr_tlo[v] = ((gl << 3) << 16) | (b8 << 8) | 0xFFu; }
    nr_tinit = 1;
}
/* 320x240 RGBA5551 -> display (display must be 320x240 DEPTH_32_BPP) */
static inline void nr_present32_5551(const uint16_t *src)
{
    if (!nr_tinit) nr_present32_tables();
    surface_t *d = display_get(); uint32_t *o = (uint32_t *)d->buffer; int pitch = d->stride / 4;
    for (int y = 0; y < 240; y++) { const uint16_t *s = src + y * 320; uint32_t *r = o + y * pitch; for (int x = 0; x < 320; x++) { uint32_t c = s[x]; r[x] = nr_thi[c >> 8] | nr_tlo[c & 255]; } }
    data_cache_hit_writeback(d->buffer, d->stride * d->height); display_show(d);
}
/* same for the kit's older BGR555 buffers */
static inline void nr_present32_bgr555(const uint16_t *src)
{
    if (!nr_tinit) nr_present32_tables();
    surface_t *d = display_get(); uint32_t *o = (uint32_t *)d->buffer; int pitch = d->stride / 4;
    for (int y = 0; y < 240; y++) { const uint16_t *s = src + y * 320; uint32_t *r = o + y * pitch; for (int x = 0; x < 320; x++) { uint32_t c = s[x], q = ((c & 31) << 11) | (((c >> 5) & 31) << 6) | (((c >> 10) & 31) << 1); r[x] = nr_thi[q >> 8] | nr_tlo[q & 255]; } }
    data_cache_hit_writeback(d->buffer, d->stride * d->height); display_show(d);
}
/* BGR555 with one 32768-entry table (128 KB): a load, a lookup and a store per pixel instead of about fourteen operations.
 * Opt-in because the table costs RAM and a one-off build; the CPU-drawn games with heavy per-frame work use it. */
static uint32_t nr_lut15[32768]; static int nr_lut15_ok;
static inline void nr_present32_bgr555_lut(const uint16_t *src)
{
    if (!nr_tinit) nr_present32_tables();
    if (!nr_lut15_ok) { for (uint32_t c = 0; c < 32768; c++) { uint32_t q = ((c & 31) << 11) | (((c >> 5) & 31) << 6) | (((c >> 10) & 31) << 1); nr_lut15[c] = nr_thi[q >> 8] | nr_tlo[q & 255]; } nr_lut15_ok = 1; }
    surface_t *d = display_get(); uint32_t *o = (uint32_t *)d->buffer; int pitch = d->stride / 4;
    for (int y = 0; y < 240; y++) { const uint16_t *s = src + y * 320; uint32_t *r = o + y * pitch; for (int x = 0; x < 320; x += 4) { r[x] = nr_lut15[s[x] & 0x7fff]; r[x + 1] = nr_lut15[s[x + 1] & 0x7fff]; r[x + 2] = nr_lut15[s[x + 2] & 0x7fff]; r[x + 3] = nr_lut15[s[x + 3] & 0x7fff]; } }
    data_cache_hit_writeback(d->buffer, d->stride * d->height); display_show(d);
}
/* one pixel (5551) -> 32-bit, for callers that fill the surface themselves */
static inline uint32_t nr_px32(uint16_t c) { if (!nr_tinit) nr_present32_tables(); return nr_thi[c >> 8] | nr_tlo[c & 255]; }
#endif
