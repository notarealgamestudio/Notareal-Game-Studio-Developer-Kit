/* glow.h: the "Neon Dusk" look of Get Away Drivers. Every effect here is additive light painted on the finished frame
 * (or under/over a car), so it costs a few thousand pixel writes and changes nothing in the simulation.
 *   glow_add      saturating additive write of one 15-bit pixel
 *   glow_disc     soft round bloom at a screen point (headlights, tail lights, sun)
 *   glow_world    the same, placed from a world position and sized in metres
 *   glow_under    coloured under-car light pool on the road (team colour, brighter with nitro)
 *   sun_post      sun streak on the road, lens ghosts along the sun->centre line, and a corner vignette
 * Tune the numbers in GL_* below; Joy: keep all light effects additive so they stack without hiding the scene. */
#ifndef CR_RDP
static int SUN_X, SUN_Y, SUN_VIS;
#define GL_SUN_STREAK 26      /* strength of the sun/moon column reflected in the road (0 turns it off) */
#define GL_VIGNETTE   7       /* corner darkening, 0..16 */
#define GL_GHOSTS     1       /* lens ghosts when the sun is in view */
static inline void glow_add(int x, int y, int r, int g, int b) {
    if ((unsigned)x >= (unsigned)SW || (unsigned)y >= (unsigned)SH) return; u16 c = fb[y * SW + x];
    int cr = (c & 31) + r, cg = ((c >> 5) & 31) + g, cb = ((c >> 10) & 31) + b; if (cr > 31) cr = 31; if (cg > 31) cg = 31; if (cb > 31) cb = 31; fb[y * SW + x] = (u16)(cr | (cg << 5) | (cb << 10) | 0x8000);
}
/* soft disc: strength 0..32 at the middle, falling off with the square of the distance; ry scales the vertical radius */
static void glow_disc(int cx, int cy, int rx, int ry, u16 col, int strength) {
    if (rx < 1 || ry < 1 || rx > 160) return; int cr = col & 31, cg = (col >> 5) & 31, cb = (col >> 10) & 31;
    for (int y = -ry; y <= ry; y++) { int py = cy + y; if ((unsigned)py >= (unsigned)SH) continue; int yy = y * 256 / ry;
        for (int x = -rx; x <= rx; x++) { int xx = x * 256 / rx; int d2 = xx * xx + yy * yy; if (d2 >= 65536) continue; int f = (65536 - d2) >> 8; f = f * f >> 8; f = f * strength >> 5;   /* 0..256 *strength/32 */
            if (f <= 0) continue; glow_add(cx + x, py, (cr * f) >> 8, (cg * f) >> 8, (cb * f) >> 8); } }
}
static inline __attribute__((always_inline)) void glow_world(V3 p, float radius_m, u16 col, int strength, float squash) {
    int sx, sy; float zz; if (!project(p, &sx, &sy, &zz) || zz < 1.0f) return; int r = (int)(radius_m * FOC / zz); if (r < 2) return; if (r > 70) r = 70; glow_disc(sx, sy, r, (int)(r * squash) + 1, col, strength);
}
static inline __attribute__((always_inline)) void glow_under(V3 c, float w, u16 paint, int nitro) {
    u16 g = art_mix(paint, art_rgb(31, 31, 31), 6); glow_world(c, w * 2.1f, g, nitro ? 26 : 15, 0.28f);
}
static void sun_post(const Race *R) {
    const Racer *p = &R->r[race_human(R)];
    if (SUN_VIS && GL_GHOSTS && ENV.weather != WX_STORM && ENV.weather != WX_FOG && ENV.weather != WX_SNOW && SUN_Y > 0 && SUN_Y < SH) {
        /* lens ghosts along the line through the screen centre; brighter the closer the sun is to the middle of the view */
        int K = 320 / SW; int dx = SW / 2 - SUN_X, dy = SH / 2 - SUN_Y; int near = SW / 2 - (dx < 0 ? -dx : dx); if (near > 0) { int st = near * 6 / (SW / 2);
            for (int k = 1; k <= 3; k++) { int gx = SUN_X + dx * (k * 5) / 4 + dx / 3, gy = SUN_Y + dy * (k * 5) / 4 + dy / 3; u16 gc = k == 2 ? art_rgb(10, 22, 31) : art_rgb(31, 20, 8); glow_disc(gx, gy, (5 + k * 5) / K, (5 + k * 5) / K, gc, st + 2 - k); } }
    }
    if (GL_SUN_STREAK && SUN_VIS && (ENV.tod == TOD_SUNSET || ENV.tod == TOD_NIGHT || ENV.weather == WX_RAIN || ENV.weather == WX_STORM || ENV.tod == TOD_DAWN) && SUN_Y < HOR_ROW) {
        /* the sun's reflection: a column on the road that widens and breaks up towards the camera */
        u16 sc = ENV.night ? art_rgb(20, 22, 31) : ENV.sunc; int sr = sc & 31, sg = (sc >> 5) & 31, sb = (sc >> 10) & 31; int hy = HOR_ROW < 0 ? 0 : HOR_ROW;
        int K2 = 320 / SW; for (int y = hy + 1; y < SH - 40 / K2; y++) { int t = (y - hy) * K2; int w = (3 + t * 5 / 8) / K2; int fall = GL_SUN_STREAK - t * GL_SUN_STREAK / 150; if (fall <= 0) break;
            unsigned h = hs2((unsigned)y, FRAMEN / 3); int off = (int)(h % 7) - 3; int gap = (int)((h >> 5) & 3);
            for (int x = -w; x <= w; x++) { if (gap == 0 && (x & 3) == 0) continue; int f = fall * (w - (x < 0 ? -x : x)) / (w + 1) / 8; if (f <= 0) continue; glow_add(SUN_X + off + x, y, sr * f >> 5, sg * f >> 5, sb * f >> 5); } }
    }
#if GL_VIGNETTE
    { static unsigned char vt[48]; static int vi; if (!vi) { for (int i = 0; i < 48; i++) { int k = 47 - i; vt[i] = (unsigned char)(k * k * GL_VIGNETTE / (47 * 47) ); } vi = 1; }
      for (int y = 0; y < SH; y++) { u16 *row = fb + y * SW; int vy = y < 24 ? 24 - y : y > SH - 25 ? y - (SH - 25) : 0; (void)vy;
          int VW = SW * 3 / 20; for (int x = 0; x < VW; x++) { int k = vt[x * 48 / VW]; if (!k) continue; u16 c = row[x]; row[x] = (u16)(((c & 31) - ((c & 31) * k >> 5)) | ((((c >> 5) & 31) - (((c >> 5) & 31) * k >> 5)) << 5) | ((((c >> 10) & 31) - (((c >> 10) & 31) * k >> 5)) << 10) | 0x8000);
              c = row[SW - 1 - x]; row[SW - 1 - x] = (u16)(((c & 31) - ((c & 31) * k >> 5)) | ((((c >> 5) & 31) - (((c >> 5) & 31) * k >> 5)) << 5) | ((((c >> 10) & 31) - (((c >> 10) & 31) * k >> 5)) << 10) | 0x8000); } } }
#endif
    (void)p;
}
#endif
