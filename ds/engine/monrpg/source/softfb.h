/* softfb.h - the shared software framebuffer every monster-RPG port draws into.
 *
 * The core paints 8-bit palette pixels; each platform converts FB to its own 15/16-bit screen in
 * hal_frame(). Keeping this here means the DS, N64 and PlayStation builds draw identical picture, and
 * the Game Boy Color build uses the same code through its tile blitter.
 */
#ifndef SOFTFB_H
#define SOFTFB_H
#if defined(__arm__)
static u8 FB[HAL_SCR_W * HAL_SCR_H] __attribute__((section(".ewram"), aligned(4)));
#else
static u8 FB[HAL_SCR_W * HAL_SCR_H];
#endif
/* 0 black, 1 deep shadow, 2 red, 3 green, 4 blue, 5 ice, 6 tan, 7 white, 8 purple, 9 gold */
static const u16 PAL16[10] = { 0x0000, 0x0844, 0x6145, 0x1ACA, 0x1598, 0x4B7D, 0x628E, 0x7FFF, 0x3533, 0x772A };
static const u8 TINTB[16] = { 6, 2, 4, 4, 3, 5, 8, 3, 1, 9, 6, 6, 6, 9, 5, 6 };
static const u8 TINTA[16] = { 7, 9, 3, 5, 4, 7, 7, 5, 8, 7, 8, 3, 2, 2, 7, 5 };

static void sf_clear(u8 c) { unsigned int i; for (i = 0; i < (unsigned int)HAL_SCR_W * HAL_SCR_H; i++) FB[i] = c; }
static void sf_rect(i16 x, i16 y, i16 w, i16 h, u8 c) {
    i16 i, j;
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w = (i16)(w + x); x = 0; }
    if (y < 0) { h = (i16)(h + y); y = 0; }
    if (x + w > HAL_SCR_W) w = (i16)(HAL_SCR_W - x);
    if (y + h > HAL_SCR_H) h = (i16)(HAL_SCR_H - y);
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) FB[(y + j) * HAL_SCR_W + x + i] = c;
}
/* one procedural monster: body plan from `shape`, four colours from `tint`. No art files needed, so all
 * 151 species draw on every console and a user's new species gets a look immediately. */
static void sf_creature(i16 x, i16 y, i16 w, u8 shape, u8 tint, u8 flip) {
    u8 bc = TINTB[tint & 15], ac = TINTA[tint & 15];
    i16 h = (i16)(w * 3 / 4), cx = (i16)(x + w / 2), by = (i16)(y + h), i;
    (void)flip;
    sf_rect((i16)(x + w / 8), (i16)(by + 2), (i16)(w * 3 / 4), 2, 1);
    if (shape == 4) {
        for (i = 0; i < 3; i++) sf_rect((i16)(x + w / 6), (i16)(y + i * h / 4), (i16)(w * 2 / 3 - (i & 1 ? w / 8 : 0)), (i16)(h / 4 + 2), (i & 1 ? ac : bc));
    } else if (shape == 8) {
        for (i = 0; i < h; i++) {
            i16 ww = (i16)((i < h / 2 ? i : h - i) * w / (h / 2 + 1));
            if (ww > 0) sf_rect((i16)(cx - ww / 2), (i16)(y + i), ww, 1, (i & 3) ? bc : ac);
        }
    } else {
        i16 bw = w;
        if (shape == 1 || shape == 7) bw = (i16)(w + w / 4);
        for (i = 0; i < h; i++) {
            i16 t = (i16)((i < h / 2 ? i : h - i) * 2);
            i16 ww = (i16)(bw - (i16)((i32)t * bw / (h + 2)) / 2);
            if (ww < 2) ww = 2;
            sf_rect((i16)(cx - ww / 2), (i16)(y + i), ww, 1, bc);
        }
        sf_rect((i16)(cx - w / 5), (i16)(y + h / 8), (i16)(w * 2 / 5), (i16)(h / 2), bc);
        {
            i16 ex = (i16)(cx - w / 6), ey = (i16)(y + h / 4);
            sf_rect(ex, ey, 2, 2, 7); sf_rect((i16)(ex + w / 4), ey, 2, 2, 7);
            sf_rect((i16)(ex + 1), ey, 1, 1, 0); sf_rect((i16)(ex + w / 4 + 1), ey, 1, 1, 0);
        }
        if (shape == 2) { sf_rect((i16)(x + w / 8), (i16)(y + h / 4), (i16)(w / 5), (i16)(h / 2), ac); sf_rect((i16)(x + w - w / 8 - w / 5), (i16)(y + h / 4), (i16)(w / 5), (i16)(h / 2), ac); }
        if (shape == 3) for (i = 0; i < 3; i++) sf_rect((i16)(x + w / 4 * i), (i16)(by - 2), (i16)(w / 8), 3, ac);
        if (shape == 5 || shape == 9) sf_rect((i16)(cx - w / 3), (i16)(by - h / 6), (i16)(w * 2 / 3), (i16)(h / 6), ac);
        if (shape == 7) { sf_rect((i16)(x - 2), (i16)(y + h / 3), 4, (i16)(h / 3), ac); sf_rect((i16)(x + w - 2), (i16)(y + h / 3), 4, (i16)(h / 3), ac); }
        if (shape == 9) { sf_rect((i16)(cx - w / 4), (i16)(y + h / 6), (i16)(w / 2), (i16)(h / 3), 1); sf_rect((i16)(cx - w / 8), (i16)(y + h / 4), 2, 2, 2); sf_rect((i16)(cx + w / 8 - 2), (i16)(y + h / 4), 2, 2, 2); }
        if (shape == 6) sf_rect((i16)(x + w / 3), by, (i16)(w / 3), 3, ac);
    }
}
#endif
