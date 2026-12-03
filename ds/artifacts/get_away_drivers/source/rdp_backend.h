/* NOTAREAL Cruise 64: hardware drawing backend (N64 RDP through libdragon's rdpq). The renderer in render.h decides what to draw and in what
 * order; this file turns polygons, sprites, rectangles and text into RDP commands: perspective-correct filtered textures, per-vertex haze,
 * alpha-blended shadows and glow. The software backend in render_soft.h does the same job on the CPU for the host screenshot test. */
#ifndef RDP_BACKEND_H
#define RDP_BACKEND_H
#include <libdragon.h>

typedef struct { float x, y, sw, tw, iw, r, g, b, a; } CV;
enum { RM_NONE, RM_TEX, RM_SHADE, RM_ALPHA, RM_SPR, RM_RECT, RM_TEXT, RM_BLIT };
static int rmode = RM_NONE, tmem_key = -1; static u16 fogc_set = 0xFFFF; static uint32_t prim_cur = 0xFFFFFFFFu;
static float fogf(float z);
static void rdp_frame_reset(void) { rmode = RM_NONE; tmem_key = -1; fogc_set = 0xFFFF; prim_cur = 0xFFFFFFFFu; }
static inline color_t col16(u16 c, int a) { color_t k; k.r = (uint8_t)((c & 31) * 255 / 31); k.g = (uint8_t)(((c >> 5) & 31) * 255 / 31); k.b = (uint8_t)(((c >> 10) & 31) * 255 / 31); k.a = (uint8_t)a; return k; }
static void rdp_fog_color(void) { if (FOGC != fogc_set) { fogc_set = FOGC; rdpq_set_fog_color(col16(FOGC, 255)); } }
static void rdp_mode(int m) {
    if (m == rmode) return; rmode = m; prim_cur = 0xFFFFFFFFu; tmem_key = -1;
    switch (m) {
    case RM_TEX: rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_TEX_SHADE); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_persp(true); rdpq_mode_fog(RDPQ_FOG_STANDARD); break;
    case RM_SHADE: rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_fog(RDPQ_FOG_STANDARD); break;
    case RM_ALPHA: rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); break;
    case RM_SPR: rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_TEX_SHADE); rdpq_mode_filter(FILTER_POINT); rdpq_mode_persp(true); rdpq_mode_alphacompare(1); rdpq_mode_fog(RDPQ_FOG_STANDARD); break;
    case RM_RECT: rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); break;
    case RM_TEXT: rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, ZERO, PRIM, ZERO), (ZERO, ZERO, ZERO, TEX0))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_filter(FILTER_POINT); break;
    case RM_BLIT: rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_TEX); rdpq_mode_filter(FILTER_POINT); rdpq_mode_alphacompare(1); break;
    }
}
static void rdp_prim(u16 c, int a) { color_t k = col16(c, a); uint32_t key = ((uint32_t)k.r << 24) | ((uint32_t)k.g << 16) | ((uint32_t)k.b << 8) | k.a; if (key != prim_cur) { prim_cur = key; rdpq_set_prim_color(k); } }

/* ---------- art in RDP formats ---------- */
static u16 TEXR[TX_COUNT][64 * 32] __attribute__((aligned(64))); static surface_t TEXS[TX_COUNT]; static float TEXU[TX_COUNT], TEXV[TX_COUNT];
static u16 SPRR[SP_COUNT * 64 * 96] __attribute__((aligned(64))); static surface_t SPRS[SP_COUNT];
#define SKYWP SKYW
static u16 SKYR[3][SKYWP * 64] __attribute__((aligned(64))); static surface_t SKYS[3];
static uint8_t FONTR[96 * 8 * 8 / 2] __attribute__((aligned(64))); static surface_t FONTS; static int font_ready;
static inline u16 to5551(u16 c) { return c ? (u16)(((c & 31) << 11) | (((c >> 5) & 31) << 6) | (((c >> 10) & 31) << 1) | 1) : 0; }
static void rdp_art_hook(void) {
    for (int t = 0; t < TX_COUNT; t++) {
        int w = t == TX_ROAD ? 64 : 32, h = 32; const u16 *src = ART_TEX[t].px;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int r = 0, g = 0, b = 0, n = 0;
            for (int j = 0; j < 2; j++) for (int i = 0; i < (w == 64 ? 1 : 2); i++) { u16 c = src[(y * 2 + j) * 64 + x * (64 / w) + i]; r += c & 31; g += (c >> 5) & 31; b += (c >> 10) & 31; n++; }
            TEXR[t][y * w + x] = (u16)(((r / n) << 11) | ((g / n) << 6) | ((b / n) << 1) | 1);
        }
        TEXS[t] = surface_make(TEXR[t], FMT_RGBA16, w, h, w * 2); TEXU[t] = w / 64.0f; TEXV[t] = h / 64.0f;
    }
    for (int i = 0; i < SP_COUNT; i++) { const Spr *s = &ART_SPR[i]; u16 *d = SPRR + i * 64 * 96; for (int k = 0; k < s->w * s->h; k++) d[k] = to5551(s->px[k]); SPRS[i] = surface_make(d, FMT_RGBA16, s->w, s->h, s->w * 2); }
    for (int l = 0; l < 3; l++) { const u16 *s = l == 0 ? ART_CLOUD : l == 1 ? ART_SKY_FAR : ART_SKY_NEAR; int h = l == 0 ? 24 : 64; for (int y = 0; y < h; y++) for (int x = 0; x < SKYWP; x++) SKYR[l][y * SKYWP + x] = to5551(s[y * SKYW + (x % SKYW)]); SKYS[l] = surface_make(SKYR[l], FMT_RGBA16, SKYWP, h, SKYWP * 2); }
}
static void rdp_font_init(void) {
    for (int ch = 0; ch < 96; ch++) { const unsigned char *g = font_bin + ch * 64;
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { int gv = g[y * 8 + x]; int nib = gv == 255 ? 0xF : gv ? 0x1 : 0; int px = ch * 8 + x; uint8_t *p = &FONTR[(y * 768 + px) / 2]; if (px & 1) *p = (uint8_t)((*p & 0xF0) | nib); else *p = (uint8_t)((*p & 0x0F) | (nib << 4)); } }
    FONTS = surface_make(FONTR, FMT_IA4, 768, 8, 384); font_ready = 1;
}
static void rdp_bind_tex(int id) { if (tmem_key == id) return; tmem_key = id; rdpq_tex_upload(TILE0, &TEXS[id], &(rdpq_texparms_t){ .s = { .repeats = REPEAT_INFINITE }, .t = { .repeats = REPEAT_INFINITE } }); }

/* ---------- clipped polygon emit ---------- */
#define GUARD_X0 (-300.0f)
#define GUARD_X1 (620.0f)
#define GUARD_Y0 (-300.0f)
#define GUARD_Y1 (540.0f)
static int clip_axis(const CV *in, int n, CV *out, int axis, float lim, int keep_ge) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        const CV *a = &in[i], *b = &in[(i + 1) % n]; float av = axis ? a->y : a->x, bv = axis ? b->y : b->x; int ina = keep_ge ? av >= lim : av <= lim, inb = keep_ge ? bv >= lim : bv <= lim;
        if (ina) out[m++] = *a;
        if (ina != inb && m < 20) { float k = (lim - av) / (bv - av); CV r; r.x = a->x + (b->x - a->x) * k; r.y = a->y + (b->y - a->y) * k; r.sw = a->sw + (b->sw - a->sw) * k; r.tw = a->tw + (b->tw - a->tw) * k; r.iw = a->iw + (b->iw - a->iw) * k;
            r.r = a->r + (b->r - a->r) * k; r.g = a->g + (b->g - a->g) * k; r.b = a->b + (b->b - a->b) * k; r.a = a->a + (b->a - a->a) * k; if (axis) r.y = lim; else r.x = lim; out[m++] = r; }
    }
    return m;
}
static int clip_guard(CV *v, int n, CV *tmp) {
    int minx = 1, maxx = 0; (void)minx; (void)maxx; int inside = 1; for (int i = 0; i < n; i++) if (v[i].x < GUARD_X0 || v[i].x > GUARD_X1 || v[i].y < GUARD_Y0 || v[i].y > GUARD_Y1) inside = 0;
    if (inside) return n; int m = clip_axis(v, n, tmp, 0, GUARD_X0, 1); if (m < 3) return 0; n = clip_axis(tmp, m, v, 0, GUARD_X1, 0); if (n < 3) return 0; m = clip_axis(v, n, tmp, 1, GUARD_Y0, 1); if (m < 3) return 0; n = clip_axis(tmp, m, v, 1, GUARD_Y1, 0); return n < 3 ? 0 : n;
}
static void emit_tex(CV *v, int n) {
    CV tmp[24]; n = clip_guard(v, n, tmp); if (n < 3) return;
    float a[24][9]; for (int i = 0; i < n; i++) { float iw = v[i].iw; a[i][0] = v[i].x; a[i][1] = v[i].y; a[i][2] = v[i].r; a[i][3] = v[i].g; a[i][4] = v[i].b; a[i][5] = v[i].a; a[i][6] = v[i].sw / iw; a[i][7] = v[i].tw / iw; a[i][8] = iw; }
    for (int i = 1; i + 1 < n; i++) { unsigned t0 = PROF_NOW(); rdpq_triangle(&TRIFMT_SHADE_TEX, a[0], a[i], a[i + 1]); PROF_ADD(11, PROF_NOW() - t0); PROF_ADD(10, 1); }
}
static void emit_shade(CV *v, int n) {
    CV tmp[24]; n = clip_guard(v, n, tmp); if (n < 3) return;
    float a[24][6]; for (int i = 0; i < n; i++) { a[i][0] = v[i].x; a[i][1] = v[i].y; a[i][2] = v[i].r; a[i][3] = v[i].g; a[i][4] = v[i].b; a[i][5] = v[i].a; }
    for (int i = 1; i + 1 < n; i++) { unsigned t0 = PROF_NOW(); rdpq_triangle(&TRIFMT_SHADE, a[0], a[i], a[i + 1]); PROF_ADD(12, PROF_NOW() - t0); PROF_ADD(13, 1); }
}
static void emit_fill(CV *v, int n) {
    CV tmp[24]; n = clip_guard(v, n, tmp); if (n < 3) return;
    float a[24][2]; for (int i = 0; i < n; i++) { a[i][0] = v[i].x; a[i][1] = v[i].y; }
    for (int i = 1; i + 1 < n; i++) rdpq_triangle(&TRIFMT_FILL, a[0], a[i], a[i + 1]);
}
static CV cvs(float x, float y, u16 c, float a) { CV v; memset(&v, 0, sizeof v); v.x = x; v.y = y; v.r = (c & 31) / 31.0f; v.g = ((c >> 5) & 31) / 31.0f; v.b = ((c >> 10) & 31) / 31.0f; v.a = a; return v; }

/* ---------- rectangles and text ---------- */
static void rect(int x, int y, int w, int h, u16 c, int a) {
    int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > SW) x1 = SW; if (y1 > SH) y1 = SH; if (x1 <= x || y1 <= y) return;
    rdp_mode(RM_RECT); rdp_prim(c, a); rdpq_fill_rectangle(x, y, x1, y1);
}
static void put(int x, int y, u16 c) { rect(x, y, 1, 1, c, 255); }
static void box(int x, int y, int w, int h, u16 c) { rect(x, y, w, h, c, 255); }
static void dim_box(int x, int y, int w, int h) { rect(x, y, w, h, 0x8001, 140); }
static void txt(int x, int y, const char *s, u16 c, int sc) {
    if (!font_ready) rdp_font_init(); rdp_mode(RM_TEXT); if (tmem_key != 99999) { tmem_key = 99999; rdpq_tex_upload(TILE0, &FONTS, NULL); } rdp_prim(c, 255);
    for (; *s; s++, x += 8 * sc) { int ch = (unsigned char)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; int gx = (ch - 32) * 8;
        if (x + 8 * sc <= 0 || x >= SW) continue; rdpq_texture_rectangle_scaled(TILE0, x, y, x + 8 * sc, y + 8 * sc, gx, 0, gx + 8, 8); }
}
static void grad(int y0, int y1, u16 top, u16 bot) {
    if (y1 <= y0) return; rdp_mode(RM_SHADE); CV v[4] = { cvs(0, (float)y0, top, 1), cvs(SW, (float)y0, top, 1), cvs(SW, (float)y1, bot, 1), cvs(0, (float)y1, bot, 1) }; emit_shade(v, 4);
}

/* ---------- polygons ---------- */
static float fogf(float z) { float f = z * ENV.fogk; if (f < 0.18f) return 0; f = (f - 0.18f) / 0.82f; if (f > 1) f = 1; return f * f; }
static int near_clip(const TV *in, int n, TV *q) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        TV a = in[i], b = in[(i + 1) % n];
        float az = (a.x - camx) * Fx + (a.y - camy) * Fy + (a.z - camz) * Fz, bz = (b.x - camx) * Fx + (b.y - camy) * Fy + (b.z - camz) * Fz; int ina = az >= NEARZ, inb = bz >= NEARZ;
        if (ina) q[m++] = a;
        if (ina != inb && m < 10) { float k = (NEARZ - az) / (bz - az); q[m].x = a.x + (b.x - a.x) * k; q[m].y = a.y + (b.y - a.y) * k; q[m].z = a.z + (b.z - a.z) * k; q[m].u = a.u + (b.u - a.u) * k; q[m].v = a.v + (b.v - a.v) * k; m++; }
    }
    return m;
}
static void tex_poly(const TV *in, int n, const Tex *t, int fog) {
    (void)fog; TV q[12]; int m = near_clip(in, n, q); if (m < 3) return; int id = (int)(t - ART_TEX); CV v[12];
    for (int i = 0; i < m; i++) {
        float dx = q[i].x - camx, dy = q[i].y - camy, dz = q[i].z - camz; float x = dx * Rx + dz * Rz, y = dx * Ux + dy * Uy + dz * Uz, zz = dx * Fx + dy * Fy + dz * Fz; float iz = FOC / zz, iw = 1.0f / zz;
        v[i].x = SW / 2 + x * iz; v[i].y = SH / 2 - y * iz; v[i].iw = iw; v[i].sw = q[i].u * TEXU[id] * iw; v[i].tw = q[i].v * TEXV[id] * iw; v[i].r = v[i].g = v[i].b = 1.0f; v[i].a = 1.0f - fogf(zz);   /* standard fog: shade alpha 1 = clear, 0 = fully hazed */
    }
    rdp_mode(RM_TEX); rdp_fog_color(); rdp_bind_tex(id); emit_tex(v, m);
}
static void flat_poly(V3 *p, int n, u16 col, int mode, int fog) {
    (void)fog; TV in[10], q[12]; for (int i = 0; i < n && i < 10; i++) { in[i].x = p[i].x; in[i].y = p[i].y; in[i].z = p[i].z; in[i].u = in[i].v = 0; } int m = near_clip(in, n, q); if (m < 3) return; CV v[12];
    u16 c = mode == 1 ? 0x8001 : col; float a = mode == 0 ? 1.0f : mode == 1 ? 0.5f : 0.30f;
    for (int i = 0; i < m; i++) { float dx = q[i].x - camx, dy = q[i].y - camy, dz = q[i].z - camz; float x = dx * Rx + dz * Rz, y = dx * Ux + dy * Uy + dz * Uz, zz = dx * Fx + dy * Fy + dz * Fz; float iz = FOC / zz;
        v[i] = cvs(SW / 2 + x * iz, SH / 2 - y * iz, c, a); }
    if (mode == 0) { rdp_mode(RM_SHADE); rdp_fog_color(); emit_shade(v, m); } else { rdp_mode(RM_RECT); rdp_prim(c, (int)(a * 255)); emit_fill(v, m); }
}
static void draw_sprite(int id, float wx, float wy, float wz, float scale, int flip) {
    const Spr *sp = &ART_SPR[id]; V3 p = v3(wx, wy, wz); float dx = p.x - camx, dy = p.y - camy, dz = p.z - camz; float z = dx * Fx + dy * Fy + dz * Fz; if (z < NEARZ) return; if (z > ENV.fogseg * CR_DS * 1.05f) return;
    float x = dx * Rx + dz * Rz, y = dx * Ux + dy * Uy + dz * Uz; float iz = FOC / z; float sx = SW / 2 + x * iz, sy = SH / 2 - y * iz;
    float hpx = sp->world_h * scale * iz, wpx = hpx * sp->aspect; if (hpx < 2 || wpx < 1) return; if (hpx > 900) hpx = 900; if (wpx > 900) wpx = 900;
    float x0 = sx - wpx * 0.5f, x1 = x0 + wpx, y0 = sy - hpx, y1 = sy; if (x0 >= SW || x1 <= 0 || y0 >= SH || y1 <= 0) return;
    float fg = 1.0f - fogf(z); int rows = 4096 / (sp->w * 2); if (rows > sp->h) rows = sp->h; rdp_mode(RM_SPR); rdp_fog_color();
    for (int r0 = 0; r0 < sp->h; r0 += rows) {
        int rh = sp->h - r0 < rows ? sp->h - r0 : rows; int key = 1000 + id * 8 + r0 / rows;
        if (tmem_key != key) { tmem_key = key; surface_t sub = surface_make_sub(&SPRS[id], 0, r0, sp->w, rh); rdpq_tex_upload(TILE0, &sub, NULL); }
        float ya = y0 + hpx * r0 / sp->h, yb = y0 + hpx * (r0 + rh) / sp->h; float sa = flip ? (float)sp->w : 0.0f, sb = flip ? 0.0f : (float)sp->w; float iw = 1.0f / z;
        CV v[4]; v[0] = cvs(x0, ya, 0x7fff, fg); v[1] = cvs(x1, ya, 0x7fff, fg); v[2] = cvs(x1, yb, 0x7fff, fg); v[3] = cvs(x0, yb, 0x7fff, fg);
        v[0].sw = sa * iw; v[0].tw = 0; v[1].sw = sb * iw; v[1].tw = 0; v[2].sw = sb * iw; v[2].tw = rh * iw; v[3].sw = sa * iw; v[3].tw = rh * iw; for (int i = 0; i < 4; i++) v[i].iw = iw;
        emit_tex(v, 4);
    }
}
static void draw_sky(float yaw, int hor) {
    HOR_ROW = hor; FOGC = ENV.haze; int top = hor < 0 ? 0 : hor > SH ? SH : hor;
    if (top > 0) { int ym = top * 20 / 32; grad(0, ym, ENV.skyTop, ENV.skyMid); grad(ym, top, ENV.skyMid, ENV.skyHor); }
    float ang0 = yaw * (SKYW / 6.2831853f);
    if (ENV.stars && ENV.weather != WX_STORM && ENV.weather != WX_RAIN) for (int i = 0; i < 90; i++) { float a = (float)(hs2(i, 1) % SKYW); float dx = a - fmodf(ang0 + SKYW * 4, SKYW); if (dx > SKYW / 2) dx -= SKYW; if (dx < -SKYW / 2) dx += SKYW; int x = 160 + (int)(dx * 1.565f); int y = hor - 6 - (int)(hs2(i, 2) % (unsigned)(hor > 12 ? hor - 10 : 10)); if (x >= 0 && x < SW && y >= 0 && y < hor) rect(x, y, 1, 1, (hs2(i, 3) & 3) ? art_rgb(18, 18, 22) : art_rgb(30, 30, 31), 255); }
    { float dx = (float)ENV.sunx - fmodf(ang0 + SKYW * 4, SKYW); if (dx > SKYW / 2) dx -= SKYW; if (dx < -SKYW / 2) dx += SKYW; float sx = 160 + dx * 1.565f, sy = (float)(hor - ENV.sunh * 2 - 8);
      if (ENV.weather != WX_STORM && ENV.weather != WX_SNOW && ENV.weather != WX_FOG && sx > -60 && sx < SW + 60 && sy < hor + 30) {
        u16 gc = ENV.night ? art_rgb(14, 15, 24) : ENV.sunc, core = ENV.night ? art_rgb(29, 29, 27) : ENV.sunc; float ga = ENV.night ? 0.30f : 0.65f; rdp_mode(RM_ALPHA);
        for (int ring = 0; ring < 2; ring++) { float R0 = ring ? 22.0f : 44.0f; CV fan[18]; for (int k = 0; k < 17; k++) { float an = k * 6.2831853f / 16; fan[k] = cvs(sx + cosf(an) * R0, sy + sinf(an) * R0 * 0.9f, gc, 0.0f); } CV c0 = cvs(sx, sy, gc, ga * (ring ? 0.6f : 1.0f));
            for (int k = 0; k < 16; k++) { CV tri[3] = { c0, fan[k], fan[k + 1] }; emit_shade(tri, 3); } }
        float rr = ENV.night ? 9.0f : 10.0f; CV disc[16]; for (int k = 0; k < 16; k++) { float an = k * 6.2831853f / 16; disc[k] = cvs(sx + cosf(an) * rr, sy + sinf(an) * rr, core, 1.0f); } emit_shade(disc, 16); } }
    rdp_mode(RM_BLIT);
    for (int layer = 0; layer < 3; layer++) {
        int h = layer == 0 ? 24 : 64; float mul = layer == 0 ? 0.6f : layer == 1 ? 0.97f : 1.0f; int y0 = (layer == 0 ? hor - 73 : hor - 62); float tps = SKYW / 6.2831853f / FOC; const float sc = 1.0f / tps;
        int u0 = (((int)floorf(ang0 * mul - 160 * tps)) % SKYW + SKYW) % SKYW; int ua = u0 & ~3; int w = (int)(SW * tps) + 8;   /* TMEM loads need 8-byte aligned sources */
        int w1 = w < SKYW - ua ? w : SKYW - ua; int x1 = -(int)((u0 - ua) * sc);
        surface_t sub = surface_make_sub(&SKYS[layer], ua, 0, w1, h); rdpq_tex_blit(&sub, x1, y0, &(rdpq_blitparms_t){ .scale_x = sc });
        if (w1 < w) { surface_t sub2 = surface_make_sub(&SKYS[layer], 0, 0, w - w1, h); rdpq_tex_blit(&sub2, x1 + (int)(w1 * sc), y0, &(rdpq_blitparms_t){ .scale_x = sc }); }
        (void)h; tmem_key = -2;
    }
    if (top < SH) { rdp_mode(RM_RECT); rect(0, top, SW, SH - top, ENV.haze, 255); }
}
static void weather_fx(const Race *R) {
    int w = R->st->weather; float sp = R->r[race_human(R)].v;
    if (w == WX_RAIN || w == WX_STORM) for (int i = 0; i < (w == WX_STORM ? 70 : 45); i++) { unsigned h = hs2(i, FRAMEN * 7 + 3); int x = (int)(h % SW), y = (int)((h >> 9) % SH); int len = 5 + (h >> 20) % 6; u16 c = ENV.night ? art_rgb(14, 15, 20) : art_rgb(19, 20, 24); rect(x, y, 1, len / 2, c, 255); rect(x - 1, y + len / 2, 1, len - len / 2, c, 255); }
    if (w == WX_SNOW) for (int i = 0; i < 60; i++) { unsigned h = hs2(i, 11); int x = (int)((h + FRAMEN * (1 + (h >> 28)) / 2 + (int)(sinf((FRAMEN + i * 5) * 0.07f) * 3)) % SW), y = (int)(((h >> 8) + FRAMEN * (2 + (h >> 29))) % SH); rect(x, y, 2, 2, art_rgb(30, 30, 31), 255); }
    if (w == WX_STORM && (FRAMEN % 190) < 3) rect(0, 0, SW, HOR_ROW < SH ? HOR_ROW : SH, 0x7fff, 120);
    if (sp > 60) { int n = (int)((sp - 60) / 6); for (int i = 0; i < n; i++) { unsigned h = hs2(i, FRAMEN * 13 + 1); int side = (h & 1) ? 1 : -1; int x = 160 + side * (110 + (int)((h >> 4) % 50)), y = HOR_ROW + 5 + (int)((h >> 12) % 100); for (int k = 0; k < 10; k += 2) rect(x + side * k * 2, y + k, 3, 2, 0x7fff, 70); } }
}
#endif
