#include <libdragon.h>
#include "notareal_splash.h"

DEFINE_RSP_UCODE(rsp_nrcheck);

/* Returns true if the emulator runs custom RSP code (needed by rdpq/GL). */
bool notareal_rsp_works(void)
{
    volatile uint32_t *dmem = (volatile uint32_t *)0xA4000000;
    rsp_init();
    rsp_load(&rsp_nrcheck);
    dmem[0x100/4] = 0;
    for (int i = 0xFC0/4; i < 0x1000/4; i++) dmem[i] = 0;   // OSTask area = 0 so HLE plugins see "no task"
    rsp_run_async();
    for (int spin = 0; spin < 2000000; spin++) {
        if (dmem[0x100/4] == 0x4E524B54) return true;
        if ((*SP_STATUS & SP_STATUS_HALTED) && spin > 1000) break;
    }
    return dmem[0x100/4] == 0x4E524B54;
}

/* CPU-only screen (works with any plugin): logo + how to fix the core settings. Never returns. */
void notareal_rsp_help_screen(void)
{
    sprite_t *logo = sprite_load("rom:/nr_logo.sprite");
    joypad_init();
    while (1) {
        surface_t *d = display_get();
        graphics_fill_screen(d, 0);
        graphics_draw_sprite(d, (display_get_width() - logo->width) / 2, 0, logo);
        graphics_set_color(0xFFFFFFFF, 0);
        int y = 172;   /* 40 columns x 6 lines fit under the 170px logo */
        graphics_draw_text(d, 4, y,      "Set RetroArch > Quick Menu > Core Opts:");
        graphics_draw_text(d, 4, y + 11, "ParaLLEl N64:");
        graphics_draw_text(d, 4, y + 22, " CPU Core   = Cached Interpreter");
        graphics_draw_text(d, 4, y + 33, " RSP Plugin = parallel (or cxd4)");
        graphics_draw_text(d, 4, y + 44, " GFX Plugin = angrylion");
        graphics_draw_text(d, 4, y + 55, "Then close content and start again.");
        data_cache_hit_writeback(d->buffer, d->stride * d->height);   /* CPU-drawn: flush to RDRAM or VI shows stale memory */
        display_show(d);
    }
}


void notareal_boot_check(void)
{
    if (!notareal_rsp_works()) notareal_rsp_help_screen();
}

void notareal_splash(void)
{
    sprite_t *s = sprite_load("rom:/nr_logo.sprite");
    int w = display_get_width(), h = display_get_height();
    for (int f = 0; f < 150; f++) {
        surface_t *d = display_get();
        rdpq_attach_clear(d, NULL);
        rdpq_set_mode_copy(false);
        rdpq_sprite_blit(s, (w - s->width) / 2, (h - s->height) / 2, NULL);
        rdpq_detach_show();
        joypad_poll();
        joypad_buttons_t p = joypad_get_buttons_pressed(JOYPAD_PORT_1);
        if (f > 45 && (p.start || p.a)) break;
    }
    rspq_wait();
    sprite_free(s);
}

/* CPU blit of the RGBA16 logo into either a 16-bit or a 32-bit display surface. graphics_draw_sprite left the 32-bit
   surfaces black on the stock core (every ROM sat on a black screen until START), so the copy is done by hand. */
static void nr_blit_logo(surface_t *d, int x0, int y0, sprite_t *s)
{
    surface_t px = sprite_get_pixels(s); int w = s->width, h = s->height, dw = display_get_width(), dh = display_get_height();
    int d32 = surface_get_format(d) == FMT_RGBA32;
    for (int y = 0; y < h; y++) { int dy = y0 + y; if (dy < 0 || dy >= dh) continue; const uint16_t *src = (const uint16_t *)((const uint8_t *)px.buffer + y * px.stride);
        for (int x = 0; x < w; x++) { int dx = x0 + x; if (dx < 0 || dx >= dw) continue; uint16_t c = src[x]; if (!(c & 1)) continue;
            if (d32) { uint32_t r = (c >> 11) & 31, g = (c >> 6) & 31, b = (c >> 1) & 31; ((uint32_t *)((uint8_t *)d->buffer + dy * d->stride))[dx] = (((r << 3) | (r >> 2)) << 24) | (((g << 3) | (g >> 2)) << 16) | (((b << 3) | (b >> 2)) << 8) | 0xFF; }
            else ((uint16_t *)((uint8_t *)d->buffer + dy * d->stride))[dx] = c; } }
}

/* CPU-only logo splash: works with every core/plugin combination (no RSP/RDP).
   Use this in "CPU mode" games that must run on stock handheld settings. */
void notareal_splash_cpu(void)
{
    sprite_t *s = sprite_load("rom:/nr_logo.sprite");
    int w = display_get_width(), h = display_get_height();
    for (int f = 0; f < 150; f++) {
        surface_t *d = display_get();
        if (f < 3) {   /* paint the logo into every display buffer once; later frames only flip, so the splash costs no CPU and never delays the game */
            graphics_fill_screen(d, 0);
            nr_blit_logo(d, (w - s->width) / 2, (h - s->height) / 2, s);
            data_cache_hit_writeback(d->buffer, d->stride * d->height);   /* CPU-drawn: flush to RDRAM or VI shows stale memory */
        }
        display_show(d);
        joypad_poll();
        joypad_buttons_t p = joypad_get_buttons_pressed(JOYPAD_PORT_1);
        if (f > 45 && (p.start || p.a)) break;
    }
    sprite_free(s);
}
