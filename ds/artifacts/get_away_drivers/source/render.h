/* NOTAREAL Cruise 64: the renderer. A 3D chase camera over a real track mesh: textured road, kerbs, barriers, cliffs, water, tunnels and bridges
 * are projected quads drawn back to front with the cars and roadside sprites interleaved per segment (so crests hide what is behind them), with
 * distance haze, a lit sky with sun, stars and clouds, two skyline layers, weather, lit loft-built cars with glass, lights and shadows, and the HUD.
 * Software rasteriser into a 320x240 15-bit buffer; no console code in here so a host program can render frames for the screenshot test. */
#ifndef RENDER_H
#define RENDER_H
#include "crz.h"
#define WR64_H 1
/* the scene is drawn smaller than the screen and scaled up (fewer pixels to fill); the HUD and menus always draw at full size.
 * The size is a player choice on the options screen (scene size), so one build gives the fast look and the sharp look. */
#define SOFT_DYN 1
static int RDIV = 2;   /* 3 = 106x80 (fastest), 2 = 160x120 (middle), 1 = 320x240 (sharpest); set by main.c from the options screen */
static int rSW = 320, rSH = 240; static float rFOC = 255.0f;
#define SW rSW
#define SH rSH
#define FOC rFOC
static u16 fb_full[320 * 240] __attribute__((aligned(16))), fb_half[320 * 240] __attribute__((aligned(16)));
static u16 *fb = fb_full;
#include "../../wrestling64/source/soft.h"
#include "art.h"
#include "race.h"
#include "../../w3soft/source/font_data.h"

#ifdef CR_PROF
unsigned PROFV[16]; static unsigned prof_t0;
#define PROF_NOW() get_ticks()
#define PROF_ADD(i, v) (PROFV[i] += (v))
#define PROF_BEGIN() (prof_t0 = get_ticks())
#define PROF_END(i) (PROFV[i] += get_ticks() - prof_t0, prof_t0 = get_ticks())
#else
#define PROF_NOW() 0
#define PROF_ADD(i, v) ((void)0)
#define PROF_BEGIN() ((void)0)
#define PROF_END(i) ((void)0)
#endif
/* ---------- small helpers ---------- */
/* ceilf/floorf are slow library calls on the N64 CPU; these two are a convert and a compare */
static inline int ceili(float x) { int i = (int)x; return i + (x > (float)i); }
static inline int floori(float x) { int i = (int)x; return i - (x < (float)i); }
static int FOGLUT_R[17], FOGLUT_G[17], FOGLUT_B[17];
static u16 FOGC; static int HOR_ROW; static int DRAWSEG = 64, QLOD = 0;   /* QLOD 0..3: how early the road drops detail and goes flat-coloured; the main loop raises it when frames run long */ static unsigned FRAMEN;
static float fogk(void) { return ENV.fogk; }
static int fog_level(float z) { float f = z * ENV.fogk; if (f < 0.18f) return 0; f = (f - 0.18f) / 0.82f; if (f > 1) f = 1; return (int)(f * f * 16.0f + 0.5f); }
static u16 fogmix(u16 c, int f) { if (!f) return c; return (u16)((cr_(c) + (((cr_(FOGC) - cr_(c)) * f) >> 4)) | ((cg_(c) + (((cg_(FOGC) - cg_(c)) * f) >> 4)) << 5) | ((cb_(c) + (((cb_(FOGC) - cb_(c)) * f) >> 4)) << 10) | 0x8000); }
typedef struct { float x, y, z, u, v; } TV;
static inline __attribute__((always_inline)) V3 v3(float x, float y, float z) { V3 r = { x, y, z }; return r; }
#ifdef CR_RDP
#include "rdp_backend.h"
#else
static void put(int x, int y, u16 c) { if ((unsigned)x < SW && (unsigned)y < SH) fb[y * SW + x] = c; }
static void box(int x, int y, int w, int h, u16 c) { for (int j = y < 0 ? 0 : y; j < y + h && j < SH; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < SW; i++) fb[j * SW + i] = c; }
static void dim_box(int x, int y, int w, int h) { for (int j = y < 0 ? 0 : y; j < y + h && j < SH; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < SW; i++) { u16 c = fb[j * SW + i]; fb[j * SW + i] = (u16)(((c >> 1) & 0x3DEF) | 0x8000); } }
static void txt(int x, int y, const char *s, u16 c, int sc) {
    for (; *s; s++, x += 8 * sc) { int ch = (unsigned char)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const unsigned char *g = font_bin + (ch - 32) * 64;
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) { int gv = g[j * 8 + i]; if (!gv) continue; u16 pc = gv == 255 ? c : art_rgb(1, 1, 4); for (int a = 0; a < sc; a++) for (int b = 0; b < sc; b++) put(x + i * sc + a, y + j * sc + b, pc); } }
}
#endif
static void txt_sh(int x, int y, const char *s, u16 c, int sc) { txt(x, y, s, c, sc); }
static void txt_c(int cx, int y, const char *s, u16 c, int sc) { txt_sh(cx - (int)strlen(s) * 4 * sc, y, s, c, sc); }

/* ---------- textured polygon ---------- */
static u16 TEX_AVG[16];
#ifndef EXP_FLAT
#define EXP_FLAT 0
#endif
#ifndef CR_RDP
static void tex_poly(const TV *in, int n, const Tex *t, int fog) {
    TV q[10]; int m = 0; unsigned tp0 = PROF_NOW();
    for (int i = 0; i < n; i++) {
        TV a = in[i], b = in[(i + 1) % n];
        float az = (a.x - camx) * Fx + (a.y - camy) * Fy + (a.z - camz) * Fz, bz = (b.x - camx) * Fx + (b.y - camy) * Fy + (b.z - camz) * Fz;
        int ina = az >= NEARZ, inb = bz >= NEARZ;
        if (ina) q[m++] = a;
        if (ina != inb && m < 10) { float k = (NEARZ - az) / (bz - az); q[m].x = a.x + (b.x - a.x) * k; q[m].y = a.y + (b.y - a.y) * k; q[m].z = a.z + (b.z - a.z) * k; q[m].u = a.u + (b.u - a.u) * k; q[m].v = a.v + (b.v - a.v) * k; m++; }
    }
    if (m < 3) return;
#ifdef CR_PROF
    PROFV[10]++;
#endif
    unsigned tp1 = PROF_NOW(); PROF_ADD(13, tp1 - tp0);
    float sx[10], sy[10]; int miny = 9999, maxy = -9999;
    for (int i = 0; i < m; i++) {
        float dx = q[i].x - camx, dy = q[i].y - camy, dz = q[i].z - camz;
        float x = dx * Rx + dz * Rz, y = dx * Ux + dy * Uy + dz * Uz, zz = dx * Fx + dy * Fy + dz * Fz; float iz = FOC / zz;
        sx[i] = SW / 2 + x * iz; sy[i] = SH / 2 - y * iz; int yi = (int)sy[i]; if (yi < miny) miny = yi; if (yi > maxy) maxy = yi;
    }
    if (maxy < 0 || miny >= SH) return; if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    static float lx[SHMAX], lu[SHMAX], lv[SHMAX], hx[SHMAX], hu[SHMAX], hv[SHMAX];
    for (int y = miny; y <= maxy; y++) { lx[y] = 1e9f; hx[y] = -1e9f; }
    for (int i = 0; i < m; i++) {
        int j = (i + 1) % m; float x0 = sx[i], y0 = sy[i], x1 = sx[j], y1 = sy[j], u0 = q[i].u, v0 = q[i].v, u1 = q[j].u, v1 = q[j].v;
        if (y0 == y1) continue; if (y0 > y1) { float tf; tf = x0; x0 = x1; x1 = tf; tf = y0; y0 = y1; y1 = tf; tf = u0; u0 = u1; u1 = tf; tf = v0; v0 = v1; v1 = tf; }
        int ya = ceili(y0), yb = floori(y1); if (ya < miny) ya = miny; if (yb > maxy) yb = maxy; float inv = 1.0f / (y1 - y0);
        for (int y = ya; y <= yb; y++) { float k = (y - y0) * inv, x = x0 + (x1 - x0) * k, u = u0 + (u1 - u0) * k, v = v0 + (v1 - v0) * k;
            if (x < lx[y]) { lx[y] = x; lu[y] = u; lv[y] = v; } if (x > hx[y]) { hx[y] = x; hu[y] = u; hv[y] = v; } }
    }
    unsigned tp2 = PROF_NOW(); PROF_ADD(14, tp2 - tp1);
    const u16 *tp = t->px;
    if (fog >= 9 - 2 * QLOD) {   /* flat, fogged poly: no texture coordinates needed, so skip all the per-span float work */
        u16 fc = fogmix(t->avg_c, fog); u32 f2 = ((u32)fc << 16) | fc;
        for (int y = miny; y <= maxy; y++) { if (lx[y] > hx[y]) continue; int xa = ceili(lx[y]), xb = floori(hx[y]); if (xa < 0) xa = 0; if (xb >= SW) xb = SW - 1; if (xb < xa) continue;
            u16 *p = fb + y * SW + xa; int n = xb - xa + 1;
            if (xa & 1) { *p++ = fc; n--; } u32 *w = (u32 *)p; for (int k = n >> 1; k > 0; k--) *w++ = f2; if (n & 1) *(u16 *)w = fc; }
        PROF_ADD(15, PROF_NOW() - tp2); return; }
    for (int y = miny; y <= maxy; y++) {
        if (lx[y] > hx[y]) continue; int xa = ceili(lx[y]), xb = floori(hx[y]); if (xb < xa) continue; float span = hx[y] - lx[y]; if (span < 0.001f) span = 0.001f; float ispan = 1.0f / span;
        int u = (int)(lu[y] * 65536.0f), v = (int)(lv[y] * 65536.0f), du = (int)((hu[y] - lu[y]) * ispan * 65536.0f), dv = (int)((hv[y] - lv[y]) * ispan * 65536.0f);
        float pre = xa - lx[y]; u += (int)(du * pre); v += (int)(dv * pre);
        if (xa < 0) { u += du * (-xa); v += dv * (-xa); xa = 0; } if (xb >= SW) xb = SW - 1; if (xb < xa) continue;
        u16 *row = fb + y * SW + xa; int cnt = xb - xa + 1;
#ifdef CR_PROF
        PROFV[11] += cnt; PROFV[12]++;
#endif
        if (QLOD >= 2 && cnt >= 6 && fog < 9 - 2 * QLOD) {   /* heavy frames: sample every second pixel and store two at once (half the texture and fog work) */
            int fr = cr_(FOGC), fg = cg_(FOGC), fb2 = cb_(FOGC); u16 *p = row; int n = cnt;
            if ((xa & 1)) { u16 c = tp[((v >> 16) & 63) * 64 + ((u >> 16) & 63)]; if (fog) { int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31; c = (u16)((r + (((fr - r) * fog) >> 4)) | ((g + (((fg - g) * fog) >> 4)) << 5) | ((b + (((fb2 - b) * fog) >> 4)) << 10) | 0x8000); } *p++ = c; n--; u += du; v += dv; }
            u32 *w = (u32 *)p; int du2 = du * 2, dv2 = dv * 2;
            for (int k = n >> 1; k > 0; k--) { u16 c = tp[((v >> 16) & 63) * 64 + ((u >> 16) & 63)]; u += du2; v += dv2;
                if (fog) { int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31; c = (u16)((r + (((fr - r) * fog) >> 4)) | ((g + (((fg - g) * fog) >> 4)) << 5) | ((b + (((fb2 - b) * fog) >> 4)) << 10) | 0x8000); }
                *w++ = ((u32)c << 16) | c; }
            if (n & 1) { *(u16 *)w = tp[((v >> 16) & 63) * 64 + ((u >> 16) & 63)]; } }
        else if (fog >= 9 - 2 * QLOD) { u16 fc = fogmix(t->avg_c, fog); u16 *p = row; int n = cnt; if ((xa & 1) && n) { *p++ = fc; n--; } u32 f2 = ((u32)fc << 16) | fc; u32 *w = (u32 *)p; for (int k = n >> 1; k > 0; k--) *w++ = f2; if (n & 1) *(u16 *)w = fc; }
        else if (!fog) { for (int i = 0; i < cnt; i++) { row[i] = tp[((v >> 16) & 63) * 64 + ((u >> 16) & 63)]; u += du; v += dv; } }
        else { int fr = cr_(FOGC), fg = cg_(FOGC), fb2 = cb_(FOGC);
            for (int i = 0; i < cnt; i++) { u16 c = tp[((v >> 16) & 63) * 64 + ((u >> 16) & 63)]; int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
                row[i] = (u16)((r + (((fr - r) * fog) >> 4)) | ((g + (((fg - g) * fog) >> 4)) << 5) | ((b + (((fb2 - b) * fog) >> 4)) << 10) | 0x8000); u += du; v += dv; } }
    }
    PROF_ADD(15, PROF_NOW() - tp2);
}
#endif
/* quad with subdivision near the camera (affine texturing needs it) */
#ifdef CR_RDP
#define TQ_DEPTH 0   /* the RDP corrects perspective itself */
#else
#define TQ_DEPTH 1
#endif
static float tv_z(const TV *a) { return (a->x - camx) * Fx + (a->y - camy) * Fy + (a->z - camz) * Fz; }
static void tquad_r(TV a, TV b, TV c, TV d, const Tex *t, int depth) {
    float za = tv_z(&a), zb = tv_z(&b), zc = tv_z(&c), zd = tv_z(&d); float zmin = fminf(fminf(za, zb), fminf(zc, zd)), zmax = fmaxf(fmaxf(za, zb), fmaxf(zc, zd));
    if (zmax < NEARZ) return;
    float ext = fmaxf(fabsf(a.x - c.x) + fabsf(a.z - c.z), fabsf(b.x - d.x) + fabsf(b.z - d.z));
    if (depth > 0 && zmin < 26.0f && ext > 5.0f) {
        TV ab = { (a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2, (a.u + b.u) / 2, (a.v + b.v) / 2 }, cd = { (c.x + d.x) / 2, (c.y + d.y) / 2, (c.z + d.z) / 2, (c.u + d.u) / 2, (c.v + d.v) / 2 };
        TV bc = { (b.x + c.x) / 2, (b.y + c.y) / 2, (b.z + c.z) / 2, (b.u + c.u) / 2, (b.v + c.v) / 2 }, da = { (d.x + a.x) / 2, (d.y + a.y) / 2, (d.z + a.z) / 2, (d.u + a.u) / 2, (d.v + a.v) / 2 };
        TV m = { (ab.x + cd.x) / 2, (ab.y + cd.y) / 2, (ab.z + cd.z) / 2, (ab.u + cd.u) / 2, (ab.v + cd.v) / 2 };
        tquad_r(a, ab, m, da, t, depth - 1); tquad_r(ab, b, bc, m, t, depth - 1); tquad_r(m, bc, c, cd, t, depth - 1); tquad_r(da, m, cd, d, t, depth - 1); return;
    }
    TV p[4] = { a, b, c, d }; tex_poly(p, 4, t, fog_level((za + zb + zc + zd) * 0.25f));
}
static void tquad(TV a, TV b, TV c, TV d, const Tex *t) {
    /* keep texture coordinates small: the texture tiles every 64 texels, and 16.16 fixed point overflows on a long road */
    float mu = fminf(fminf(a.u, b.u), fminf(c.u, d.u)), mv = fminf(fminf(a.v, b.v), fminf(c.v, d.v)); mu = floorf(mu / 64.0f) * 64.0f; mv = floorf(mv / 64.0f) * 64.0f;
    a.u -= mu; b.u -= mu; c.u -= mu; d.u -= mu; a.v -= mv; b.v -= mv; c.v -= mv; d.v -= mv; tquad_r(a, b, c, d, t, TQ_DEPTH);
}

/* ---------- flat polygons with modes (solid, shadow, smoke) ---------- */
#ifndef CR_RDP
static void flat_poly(V3 *p, int n, u16 col, int mode, int fog) {
    V3 q[10]; int m = 0;
    for (int i = 0; i < n; i++) { V3 a = p[i], b = p[(i + 1) % n]; float az = (a.x - camx) * Fx + (a.y - camy) * Fy + (a.z - camz) * Fz, bz = (b.x - camx) * Fx + (b.y - camy) * Fy + (b.z - camz) * Fz; int ina = az >= NEARZ, inb = bz >= NEARZ;
        if (ina) q[m++] = a; if (ina != inb && m < 10) { float k = (NEARZ - az) / (bz - az); q[m].x = a.x + (b.x - a.x) * k; q[m].y = a.y + (b.y - a.y) * k; q[m].z = a.z + (b.z - a.z) * k; m++; } }
    if (m < 3) return; int xs[10], ys[10]; float zz; int miny = 9999, maxy = -9999;
    for (int i = 0; i < m; i++) { if (!project(q[i], &xs[i], &ys[i], &zz)) return; if (ys[i] < miny) miny = ys[i]; if (ys[i] > maxy) maxy = ys[i]; }
    if (maxy < 0 || miny >= SH) return; if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    static int lo[SHMAX], hi[SHMAX]; for (int y = miny; y <= maxy; y++) { lo[y] = 9999; hi[y] = -9999; }
    for (int i = 0; i < m; i++) { int a = xs[i], b = ys[i], c = xs[(i + 1) % m], d = ys[(i + 1) % m];
        if (b == d) { if (b >= miny && b <= maxy) { if (a < lo[b]) lo[b] = a; if (c < lo[b]) lo[b] = c; if (a > hi[b]) hi[b] = a; if (c > hi[b]) hi[b] = c; } continue; }
        if (b > d) { int t = a; a = c; c = t; t = b; b = d; d = t; } int slope = ((c - a) << 8) / (d - b), xx = (a << 8) + 128, y0 = b < miny ? miny : b, y1 = d > maxy ? maxy : d; xx += slope * (y0 - b);
        for (int y = y0; y <= y1; y++, xx += slope) { int x = xx >> 8; if (x < lo[y]) lo[y] = x; if (x > hi[y]) hi[y] = x; } }
    u16 fc = fogmix(col, fog);
    for (int y = miny; y <= maxy; y++) { int a = lo[y], b = hi[y]; if (a > b) continue; if (a < 0) a = 0; if (b >= SW) b = SW - 1; u16 *row = fb + y * SW;
        if (mode == 0) for (int x = a; x <= b; x++) row[x] = fc;
        else if (mode == 1) for (int x = a; x <= b; x++) row[x] = (u16)(((row[x] >> 1) & 0x3DEF) | 0x8000);
        else for (int x = a; x <= b; x++) { u16 c = row[x]; row[x] = (u16)((((c >> 1) & 0x3DEF) + ((fc >> 1) & 0x3DEF)) | 0x8000); } }
}
#endif

/* ---------- world helpers ---------- */
static void wpos(const Track *T, float s, float d, float *x, float *y, float *z) {
    /* no trig per vertex: the heading's cos/sin are stored per track sample and blended */
    float f = s * (1.0f / CR_DS); int i = (int)f; if (f < 0) { i = 0; f = 0; } if (i > T->n - 2) { i = T->n - 2; f = (float)i + 1; } f -= (float)i;
    const TrSample *a = &T->p[i], *b = &T->p[i + 1]; float ch = a->ch + (b->ch - a->ch) * f, sh = a->sh + (b->sh - a->sh) * f, cv = a->curve + (b->curve - a->curve) * f;
    *x = a->x + (b->x - a->x) * f + ch * d; *z = a->z + (b->z - a->z) * f + sh * d; *y = a->y + (b->y - a->y) * f - d * cv * 8.0f;
}
static TV tvw(const Track *T, float s, float d, float up, float u, float v) { TV t; wpos(T, s, d, &t.x, &t.y, &t.z); t.y += up; t.u = u; t.v = v; return t; }

#include "glow.h"
#ifdef CR_RDP   /* the hardware path has no CPU glow pass yet */
static int SUN_X, SUN_Y, SUN_VIS;
static inline void glow_world(V3 p, float radius_m, u16 col, int strength, float squash) { (void)p; (void)radius_m; (void)col; (void)strength; (void)squash; }
static inline void glow_under(V3 c, float w, u16 paint, int nitro) { (void)c; (void)w; (void)paint; (void)nitro; }
static void sun_post(const Race *R) { (void)R; }
static void spark_fx(const Race *R) { (void)R; }
#endif
/* ---------- sky ---------- */
#ifndef CR_RDP
static void draw_sky(float yaw, int hor) {
    HOR_ROW = hor; FOGC = ENV.haze;
    int top = hor < 0 ? 0 : hor > SH ? SH : hor;
    for (int y = 0; y < top; y++) { int f = y * 32 / (hor > 8 ? hor : 8); u16 c = f < 20 ? art_mix(ENV.skyTop, ENV.skyMid, f * 32 / 20) : art_mix(ENV.skyMid, ENV.skyHor, (f - 20) * 32 / 12); u16 *row = fb + y * SW; for (int x = 0; x < SW; x++) row[x] = c; }
    float ang0 = yaw * (SKYW / 6.2831853f);
    if (ENV.stars && ENV.weather != WX_STORM) for (int i = 0; i < 140; i++) { float a = (float)(hs2(i, 1) % SKYW); float dx = a - fmodf(ang0 + SKYW * 4, SKYW); if (dx > SKYW / 2) dx -= SKYW; if (dx < -SKYW / 2) dx += SKYW; int x = SW / 2 + (int)(dx * 1.565f * SW / 320); int y = hor - 6 - (int)(hs2(i, 2) % (unsigned)(hor > 12 ? hor - 10 : 10)); if (ENV.weather == WX_RAIN) continue; if (x >= 0 && x < SW && y >= 0 && y < hor) put(x, y, (hs2(i, 3) & 3) ? art_rgb(18, 18, 22) : art_rgb(30, 30, 31)); }
    /* sun / moon with glow */
    { float dx = (float)ENV.sunx - fmodf(ang0 + SKYW * 4, SKYW); if (dx > SKYW / 2) dx -= SKYW; if (dx < -SKYW / 2) dx += SKYW; int K = 320 / SW; int sx = SW / 2 + (int)(dx * 1.565f * SW / 320), sy = hor - (ENV.sunh * 2 + 8) / K; int rad = (ENV.night ? 10 : ENV.tod == TOD_SUNSET ? 19 : 12) / K; SUN_X = sx; SUN_Y = sy; SUN_VIS = sx > -80 && sx < SW + 80 && ENV.weather != WX_STORM && ENV.weather != WX_SNOW && ENV.weather != WX_FOG;
      if (ENV.weather != WX_STORM && ENV.weather != WX_SNOW && ENV.weather != WX_FOG && sx > -60 && sx < SW + 60) for (int y = -64 / K; y <= 64 / K; y++) for (int x = -64 / K; x <= 64 / K; x++) { int px2 = sx + x, py2 = sy + y; if (px2 < 0 || px2 >= SW || py2 < 0 || py2 >= hor) continue; int d2 = x * x + y * y; u16 c = fb[py2 * SW + px2];
          if (d2 <= rad * rad) { if (ENV.tod == TOD_SUNSET && y > rad / 8 && ((y + rad) % 5) < (y * 3 / rad + 1) && y * 3 > rad) { /* retro slits cut into the lower half of the sunset disc */ fb[py2 * SW + px2] = art_mix(c, ENV.sunc, 6); } else fb[py2 * SW + px2] = ENV.night ? art_rgb(29, 29, 27) : ENV.sunc; } else if (d2 < 4096 / (K * K)) { int g = (4096 / (K * K) - d2) * (ENV.night ? 5 : 13) / (4096 / (K * K)); g = g * g / (ENV.night ? 5 : 13); fb[py2 * SW + px2] = art_mix(c, ENV.night ? art_rgb(14, 15, 24) : ENV.sunc, g); } } }
    /* clouds and the two skyline layers, scrolled by heading */
    for (int layer = 0; layer < 3; layer++) {
        const u16 *s = layer == 0 ? ART_CLOUD : layer == 1 ? ART_SKY_FAR : ART_SKY_NEAR; int K = 320 / SW; int h = layer == 0 ? 24 : 64; int base = layer == 0 ? hor - 70 / K : hor + 1; float mul = layer == 0 ? 0.6f : layer == 1 ? 0.97f : 1.0f;
        for (int x = 0; x < SW; x++) { float a = ang0 * mul + (x - SW / 2) * (SKYW / 6.2831853f / FOC); int u = ((int)floorf(a) % SKYW + SKYW) % SKYW; int y0 = base - h / K + 1 + (layer == 0 ? 20 / K : 0); for (int j = (SKY_TOP[layer][u] + K - 1) / K * K; j < h; j += K) { u16 c = s[j * SKYW + u]; int y = y0 + j / K; if (!c || y < 0) continue; if (y >= SH) break; fb[y * SW + x] = c; } }
    }
    for (int y = top; y < SH; y++) { u16 *row = fb + y * SW; for (int x = 0; x < SW; x++) row[x] = ENV.haze; }
}
#endif

/* ---------- sprites ---------- */
#ifndef CR_RDP
static void draw_sprite(int id, float wx, float wy, float wz, float scale, int flip) {
    const Spr *sp = &ART_SPR[id]; V3 p = v3(wx, wy, wz); int sx, sy; float z; if (!project(p, &sx, &sy, &z)) return; if (z > ENV.fogseg * CR_DS * 1.05f) return;
    float hpx = sp->world_h * scale * FOC / z, wpx = hpx * sp->aspect; int dh = (int)hpx, dw = (int)wpx; if (dh < 2 || dw < 1) return; if (dh > 900) dh = 900; if (dw > 900) dw = 900;
    int x0 = sx - dw / 2, y0 = sy - dh; if (x0 >= SW || x0 + dw <= 0 || y0 >= SH || sy <= 0) return; int fog = fog_level(z);
    int stepu = (sp->w << 16) / dw, stepv = (sp->h << 16) / dh; int ya = y0 < 0 ? 0 : y0, yb = sy > SH ? SH : sy; int xa = x0 < 0 ? 0 : x0, xb = x0 + dw > SW ? SW : x0 + dw;
    int v = stepv * (ya - y0);
    for (int y = ya; y < yb; y++, v += stepv) { const u16 *src = sp->px + (v >> 16) * sp->w; int u = stepu * (xa - x0); u16 *row = fb + y * SW;
        for (int x = xa; x < xb; x++, u += stepu) { int uu = flip ? (sp->w - 1 - (u >> 16)) : (u >> 16); u16 c = src[uu]; if (c) row[x] = fog ? fogmix(c, fog) : c; } }
}
#endif

/* ---------- cars: lofted bodies with glass, lights, wheels and a shadow ---------- */
typedef struct { float L, W, ride, Hb, Hr, zf, wsl, zr, rws, wheel, wing; } CarDim;
static const CarDim CARDIM[6] = {
    { 4.9f, 1.95f, 0.22f, 0.86f, 1.30f, 0.45f, 1.0f, -1.1f, 0.9f, 0.36f, 0.0f },   /* muscle */
    { 4.4f, 1.80f, 0.20f, 0.80f, 1.26f, 0.70f, 1.1f, -0.7f, 1.0f, 0.34f, 0.0f },   /* coupe */
    { 4.5f, 2.00f, 0.15f, 0.62f, 1.08f, 0.95f, 1.5f, -0.55f, 1.4f, 0.35f, 0.3f },  /* supercar */
    { 4.3f, 1.90f, 0.46f, 1.28f, 1.82f, 0.90f, 0.5f, -1.7f, 0.3f, 0.48f, 0.0f },   /* off-road */
    { 4.6f, 2.05f, 0.13f, 0.58f, 1.02f, 1.00f, 1.6f, -0.4f, 1.5f, 0.35f, 1.0f },   /* hypercar */
    { 4.8f, 1.85f, 0.24f, 0.88f, 1.42f, 0.80f, 0.9f, -1.9f, 0.35f, 0.34f, 0.0f }   /* wagon */
};
typedef struct { float z, yb, yk, yt, wb, wk, wt; } Ring;
static float car_px, car_py, car_pz, car_cy, car_sy, car_cp, car_sp, car_cr, car_sr;
static inline __attribute__((always_inline)) V3 car_xf(float x, float y, float z) {
    float x1 = x * car_cr - y * car_sr, y1 = x * car_sr + y * car_cr; float y2 = y1 * car_cp + z * car_sp, z2 = -y1 * car_sp + z * car_cp;
    V3 w; w.x = car_px + car_cy * x1 + car_sy * z2; w.z = car_pz + car_sy * x1 - car_cy * z2; w.y = car_py + y2; return w;
}
static float LIGHT_X = 0.38f, LIGHT_Y = 0.82f, LIGHT_Z = 0.42f;
static u16 shade_face(u16 base, V3 *p, int gloss, int fog) {
    float ax = p[1].x - p[0].x, ay = p[1].y - p[0].y, az = p[1].z - p[0].z, bx = p[2].x - p[0].x, by = p[2].y - p[0].y, bz = p[2].z - p[0].z;
    float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx; float l = sqrtf(nx * nx + ny * ny + nz * nz); if (l < 1e-6f) return base; nx /= l; ny /= l; nz /= l;
    /* orient toward the camera */ float cx = camx - p[0].x, cy = camy - p[0].y, cz = camz - p[0].z; if (nx * cx + ny * cy + nz * cz < 0) { nx = -nx; ny = -ny; nz = -nz; }
    float dl = nx * LIGHT_X + ny * LIGHT_Y + nz * LIGHT_Z; if (dl < 0) dl = 0; int amb = (ENV.ambR + ENV.ambG + ENV.ambB) / 3; int f = 12 + (int)(dl * 24.0f) + (ny > 0.5f ? 4 : 0); if (ENV.night) f = 10 + (int)(dl * 16);
    u16 c = art_rgb(cr_(base) * f / 24 * ENV.ambR / 32, cg_(base) * f / 24 * ENV.ambG / 32, cb_(base) * f / 24 * ENV.ambB / 32); (void)amb;
    if (gloss && dl > 0.86f && ny > 0.4f) c = art_mix(c, 0x7fff, (int)((dl - 0.86f) * 160)); return fogmix(c, fog);
}
/* draw one quad of a car part; `centre` orients the normal outward so winding never matters */
static inline __attribute__((always_inline)) void cq(V3 a, V3 b, V3 c, V3 d, V3 centre, u16 col, int gloss, int fog) {
    V3 p[4] = { a, b, c, d };
    float ax = b.x - a.x, ay = b.y - a.y, az = b.z - a.z, bx = c.x - a.x, by = c.y - a.y, bz = c.z - a.z; float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
    float mx = (a.x + b.x + c.x + d.x) * 0.25f, my = (a.y + b.y + c.y + d.y) * 0.25f, mz = (a.z + b.z + c.z + d.z) * 0.25f;
    if (nx * (mx - centre.x) + ny * (my - centre.y) + nz * (mz - centre.z) < 0) { nx = -nx; ny = -ny; nz = -nz; }
    if (nx * (camx - mx) + ny * (camy - my) + nz * (camz - mz) <= 0) return;      /* back face */
    V3 q[4] = { a, b, c, d }; u16 shaded = shade_face(col, q, gloss, fog); flat_poly(p, 4, shaded, 0, 0);
}
static void build_rings(int style, Ring *r) {
    const CarDim *d = &CARDIM[style]; float L = d->L * 0.5f, W = d->W * 0.5f, rd = d->ride;
    Ring t[8] = { { L, rd, d->Hb * 0.62f, d->Hb * 0.72f, W * 0.92f, W * 0.94f, W * 0.84f }, { L * 0.78f, rd, d->Hb * 0.78f, d->Hb * 0.9f, W, W, W * 0.86f }, { d->zf, rd, d->Hb, d->Hb, W, W, W * 0.9f },
                  { d->zf - d->wsl, rd, d->Hb, d->Hr, W, W, W * 0.66f }, { d->zr, rd, d->Hb, d->Hr, W, W, W * 0.64f }, { d->zr - d->rws, rd, d->Hb, d->Hb * 0.98f, W, W, W * 0.86f },
                  { -L * 0.88f, rd, d->Hb * 0.92f, d->Hb * 0.97f, W, W, W * 0.88f }, { -L, rd, d->Hb * 0.7f, d->Hb * 0.84f, W * 0.94f, W * 0.95f, W * 0.86f } };
    memcpy(r, t, sizeof t);
}
/* smooth the 8-ring loft into 15 rings (Catmull-Rom through every ring) so the bonnet, roof and tail curve instead of being flat facets; only used on the nearest cars */
static void smooth_rings(const Ring *r, Ring *o) {
    for (int i = 0; i < 8; i++) {
        o[i * 2] = r[i]; if (i == 7) break;
        const Ring *p0 = &r[i > 0 ? i - 1 : 0], *p1 = &r[i], *p2 = &r[i + 1], *p3 = &r[i < 6 ? i + 2 : 7]; Ring m;
        #define CR(f) (0.5f * (2 * p1->f + (-p0->f + p2->f) * 0.5f * 1.0f + (2 * p0->f - 5 * p1->f + 4 * p2->f - p3->f) * 0.125f * 1.0f + (-p0->f + 3 * p1->f - 3 * p2->f + p3->f) * 0.0625f))
        m.z = (p1->z + p2->z) * 0.5f; m.yb = (p1->yb + p2->yb) * 0.5f; m.yk = CR(yk); m.yt = CR(yt); m.wb = (p1->wb + p2->wb) * 0.5f; m.wk = CR(wk); m.wt = CR(wt);
        #undef CR
        if (m.yt < m.yk) m.yt = m.yk; o[i * 2 + 1] = m;
    }
}
/* the four wheels, painter-ordered: the far side is drawn before the body (so the body hides it), the near side after (so tyre and rim stand proud of the body side) */
static void car_wheels(const CarDim *d, int fog, float steer, int nearpass, float lat) {
    /* wheels: eight-sided tyres with a dark sidewall ring, a bright alloy rim with spokes and a hub, plus a dark arch cut into the body above each wheel */
    for (int k = 0; k < 4; k++) { float wx = (k & 1 ? 1 : -1) * (d->W * 0.5f - 0.02f), wz = (k & 2 ? -1 : 1) * d->L * 0.31f, rr = d->wheel * 1.12f, ww = 0.26f;
        if ((wx > 0) != (lat > 0) ? nearpass : !nearpass) continue; float sgn = wx < 0 ? -1.0f : 1.0f, xo = wx + sgn * 0.02f, xi = xo - sgn * ww, wy = rr; V3 wc = car_xf(wx - sgn * 0.1f, wy, wz);
        u16 tyre = art_rgb(2, 2, 3), wall = art_rgb(4, 4, 5), rim = art_rgb(22, 22, 24), rimd = art_rgb(11, 11, 13), hubc = art_rgb(28, 28, 30);
        if (nearpass) { float ax = sgn * (d->W * 0.5f + 0.012f), z0 = wz - rr * 1.15f, z1 = wz + rr * 1.15f, ya = d->ride + 0.04f, yb = wy + rr * 1.12f, ym = wy + rr * 0.9f; u16 arch = art_rgb(1, 1, 2);
          cq(car_xf(ax, ya, z0), car_xf(ax, ya, z1), car_xf(ax, ym, z1 - rr * 0.35f), car_xf(ax, ym, z0 + rr * 0.35f), car_xf(0, wy, wz), arch, 0, fog);
          cq(car_xf(ax, ym, z0 + rr * 0.35f), car_xf(ax, ym, z1 - rr * 0.35f), car_xf(ax, yb, z1 - rr * 0.7f), car_xf(ax, yb, z0 + rr * 0.7f), car_xf(0, wy, wz), arch, 0, fog); } 
        float cs = cosf(steer * 0.5f), sn = sinf(steer * 0.5f); (void)cs; (void)sn;
        for (int j = 0; j < 8; j++) { float a0 = j * 0.785398f + 0.3927f, a1 = a0 + 0.785398f; float y0 = wy + cosf(a0) * rr, z0 = wz + sinf(a0) * rr, y1 = wy + cosf(a1) * rr, z1 = wz + sinf(a1) * rr;
            cq(car_xf(xi, y0, z0), car_xf(xo, y0, z0), car_xf(xo, y1, z1), car_xf(xi, y1, z1), wc, tyre, 0, fog);                                     /* tread */
            float r1 = rr * 0.80f, r2 = rr * 0.42f, ya = wy + cosf(a0) * r1, za = wz + sinf(a0) * r1, yb = wy + cosf(a1) * r1, zb = wz + sinf(a1) * r1;
            cq(car_xf(xo, y0, z0), car_xf(xo, y1, z1), car_xf(xo, yb, zb), car_xf(xo, ya, za), wc, wall, 0, fog);                                     /* sidewall */
            float yc = wy + cosf(a0) * r2, zc = wz + sinf(a0) * r2, yd = wy + cosf(a1) * r2, zd = wz + sinf(a1) * r2; float xr = xo + sgn * 0.004f;
            cq(car_xf(xr, ya, za), car_xf(xr, yb, zb), car_xf(xr, yd, zd), car_xf(xr, yc, zc), wc, (j & 1) ? rim : rimd, 1, fog);                       /* rim, alternating = spokes */
            cq(car_xf(xr, yc, zc), car_xf(xr, yd, zd), car_xf(xr, wy, wz), car_xf(xr, wy, wz), wc, hubc, 1, fog); }                                   /* hub */
(void)steer; }
}
static void draw_car_model(int style, u16 paint, int braking, int nitro, int lod, int fog, float steer) {
    const CarDim *d = &CARDIM[style]; Ring r0[8], r[15]; build_rings(style, r0); V3 C = car_xf(0, d->Hb * 0.6f, 0); const int sm = lod == 0; if (sm) smooth_rings(r0, r); else memcpy(r, r0, sizeof r0);
    u16 glass = art_rgb(3, 6, 10), trim = art_rgb(4, 4, 5);
    if (lod < 2) glow_under(car_xf(0, 0.05f, 0), d->W * 0.55f, paint, nitro);
    float lat = (camx - car_px) * car_cy + (camz - car_pz) * car_sy; if (lod == 0) car_wheels(d, fog, steer, 0, lat);
    /* the loft */
    static const int SEG2[3][2] = { { 0, 2 }, { 2, 4 }, { 4, 7 } };   /* far away: three loft segments instead of seven */
    for (int si = 0; si < (lod == 2 ? 3 : sm ? 14 : 7); si++) {
        int i = sm ? si >> 1 : si, ib = si + 1; if (lod == 2) { i = SEG2[si][0]; ib = SEG2[si][1]; }
        Ring *a = sm ? &r[si] : &r[i], *b = sm ? &r[si + 1] : &r[ib]; int cab = lod == 2 ? si == 1 : (i >= 2 && i <= 4);
        V3 tl0 = car_xf(-a->wt, a->yt, a->z), tr0 = car_xf(a->wt, a->yt, a->z), tl1 = car_xf(-b->wt, b->yt, b->z), tr1 = car_xf(b->wt, b->yt, b->z);
        V3 kl0 = car_xf(-a->wk, a->yk, a->z), kr0 = car_xf(a->wk, a->yk, a->z), kl1 = car_xf(-b->wk, b->yk, b->z), kr1 = car_xf(b->wk, b->yk, b->z);
        V3 bl0 = car_xf(-a->wb, a->yb, a->z), br0 = car_xf(a->wb, a->yb, a->z), bl1 = car_xf(-b->wb, b->yb, b->z), br1 = car_xf(b->wb, b->yb, b->z);
        int windshield = lod < 2 && (i == 2), rear = lod < 2 && (i == 4), roof = lod < 2 ? (i == 3) : si == 1;
        cq(tl0, tr0, tr1, tl1, C, (windshield || rear) ? glass : paint, 1, fog);
        if (lod < 2 && !windshield && !rear && (i <= 1 || i >= 5 || roof)) { /* racing stripe down bonnet, roof and boot */
            float sw0 = a->wt * 0.2f, sw1 = b->wt * 0.2f; u16 stripe = art_mix(paint, art_rgb(31, 31, 31), 22);
            cq(car_xf(-sw0, a->yt + 0.006f, a->z), car_xf(sw0, a->yt + 0.006f, a->z), car_xf(sw1, b->yt + 0.006f, b->z), car_xf(-sw1, b->yt + 0.006f, b->z), C, stripe, 1, fog); }
        if (cab) { cq(kl0, tl0, tl1, kl1, C, glass, 1, fog); cq(kr0, tr0, tr1, kr1, C, glass, 1, fog); } else { cq(kl0, tl0, tl1, kl1, C, paint, 1, fog); cq(kr0, tr0, tr1, kr1, C, paint, 1, fog); }
        cq(bl0, kl0, kl1, bl1, C, paint, 1, fog); cq(br0, kr0, kr1, br1, C, paint, 1, fog);
        if (lod == 0 && i != 0 && i != 6) { /* side crease and sill trim */ V3 s0 = car_xf(-a->wb - 0.005f, a->yb + 0.05f, a->z), s1 = car_xf(-a->wb - 0.005f, a->yb + 0.16f, a->z), s2 = car_xf(-b->wb - 0.005f, b->yb + 0.16f, b->z), s3 = car_xf(-b->wb - 0.005f, b->yb + 0.05f, b->z); cq(s0, s1, s2, s3, C, trim, 0, fog);
            s0 = car_xf(a->wb + 0.005f, a->yb + 0.05f, a->z); s1 = car_xf(a->wb + 0.005f, a->yb + 0.16f, a->z); s2 = car_xf(b->wb + 0.005f, b->yb + 0.16f, b->z); s3 = car_xf(b->wb + 0.005f, b->yb + 0.05f, b->z); cq(s0, s1, s2, s3, C, trim, 0, fog); }
    }
    if (lod == 0) car_wheels(d, fog, steer, 1, lat);
    /* front and rear caps with lights */
    { Ring *f = &r[0], *b = &r[sm ? 14 : 7]; V3 fb0 = car_xf(-f->wb, f->yb, f->z), fb1 = car_xf(f->wb, f->yb, f->z), ft1 = car_xf(f->wt, f->yt, f->z), ft0 = car_xf(-f->wt, f->yt, f->z); cq(fb0, fb1, ft1, ft0, C, paint, 1, fog);
      V3 bb0 = car_xf(-b->wb, b->yb, b->z), bb1 = car_xf(b->wb, b->yb, b->z), bt1 = car_xf(b->wt, b->yt, b->z), bt0 = car_xf(-b->wt, b->yt, b->z); cq(bb0, bb1, bt1, bt0, C, paint, 1, fog);
      u16 tail = braking ? art_rgb(31, 4, 3) : art_rgb(19, 2, 2), head = art_rgb(31, 30, 22); float hy0 = f->yb + (f->yt - f->yb) * 0.45f, hy1 = f->yb + (f->yt - f->yb) * 0.85f, ty0 = b->yb + (b->yt - b->yb) * 0.4f, ty1 = b->yb + (b->yt - b->yb) * 0.88f;
      for (int s = -1; s <= 1; s += 2) { float x0 = s * f->wb * 0.52f, x1 = s * f->wb * 0.9f; cq(car_xf(x0, hy0, f->z + 0.01f), car_xf(x1, hy0, f->z + 0.01f), car_xf(x1, hy1, f->z + 0.01f), car_xf(x0, hy1, f->z + 0.01f), C, head, 0, fog);
          float t0 = s * b->wb * 0.5f, t1 = s * b->wb * 0.92f; cq(car_xf(t0, ty0, b->z - 0.01f), car_xf(t1, ty0, b->z - 0.01f), car_xf(t1, ty1, b->z - 0.01f), car_xf(t0, ty1, b->z - 0.01f), C, tail, 0, fog); }
      if (lod < 2) { /* dark grille and lower intake on the nose */ float gz = f->z + 0.012f; cq(car_xf(-f->wb * 0.4f, f->yb + (f->yt - f->yb) * 0.12f, gz), car_xf(f->wb * 0.4f, f->yb + (f->yt - f->yb) * 0.12f, gz), car_xf(f->wb * 0.4f, f->yb + (f->yt - f->yb) * 0.4f, gz), car_xf(-f->wb * 0.4f, f->yb + (f->yt - f->yb) * 0.4f, gz), C, art_rgb(2, 2, 3), 0, fog); }
      if (lod == 0) { cq(car_xf(-0.28f, ty0, b->z - 0.012f), car_xf(0.28f, ty0, b->z - 0.012f), car_xf(0.28f, ty0 + 0.14f, b->z - 0.012f), car_xf(-0.28f, ty0 + 0.14f, b->z - 0.012f), C, art_rgb(28, 28, 24), 0, fog);
          if (ENV.night) { /* head and tail light glow on the road */ V3 g0 = car_xf(-0.8f, 0.02f, f->z + 0.3f), g1 = car_xf(0.8f, 0.02f, f->z + 0.3f), g2 = car_xf(1.1f, 0.02f, f->z + 9.0f), g3 = car_xf(-1.1f, 0.02f, f->z + 9.0f); V3 pp[4] = { g0, g1, g2, g3 }; flat_poly(pp, 4, art_rgb(31, 30, 20), 2, fog); } } }
    /* wing, exhaust, nitro flame */
    if (lod == 0 && d->wing > 0) { float zz = -d->L * 0.46f, yy = d->Hb + d->wing * 0.34f, w = d->W * 0.46f; for (int s = -1; s <= 1; s += 2) cq(car_xf(s * w * 0.8f, d->Hb * 0.9f, zz), car_xf(s * w * 0.8f + s * 0.03f, yy, zz), car_xf(s * w * 0.8f + s * 0.03f, yy, zz + 0.2f), car_xf(s * w * 0.8f, d->Hb * 0.9f, zz + 0.2f), C, trim, 0, fog);
        cq(car_xf(-w, yy, zz - 0.2f), car_xf(w, yy, zz - 0.2f), car_xf(w, yy + 0.04f, zz + 0.25f), car_xf(-w, yy + 0.04f, zz + 0.25f), C, paint, 1, fog); }
    if (nitro) { float zz = -d->L * 0.5f - 0.05f; for (int s = -1; s <= 1; s += 2) { float fl = 1.4f + (float)(FRAMEN & 3) * 0.4f; V3 pp[3] = { car_xf(s * 0.45f - 0.14f, 0.38f, zz), car_xf(s * 0.45f + 0.14f, 0.38f, zz), car_xf(s * 0.45f, 0.38f, zz - fl) }; flat_poly(pp, 3, (FRAMEN & 1) ? art_rgb(31, 20, 4) : art_rgb(10, 18, 31), 0, 0); V3 p2[3] = { car_xf(s * 0.45f - 0.07f, 0.38f, zz), car_xf(s * 0.45f + 0.07f, 0.38f, zz), car_xf(s * 0.45f, 0.38f, zz - fl * 0.6f) }; flat_poly(p2, 3, art_rgb(31, 30, 24), 0, 0); } }
    if (lod < 2) { /* light bloom: tail lights glow red (hotter when braking), headlights white at night or in tunnels */
        Ring *bb = &r[sm ? 14 : 7], *ff = &r[0]; float ty = bb->yb + (bb->yt - bb->yb) * 0.64f, hy = ff->yb + (ff->yt - ff->yb) * 0.65f;
        for (int s = -1; s <= 1; s += 2) { glow_world(car_xf(s * bb->wb * 0.7f, ty, bb->z - 0.05f), braking ? 1.5f : 0.7f, art_rgb(31, 5, 3), braking ? 30 : 11, 1.0f);
            if (ENV.night) glow_world(car_xf(s * ff->wb * 0.7f, hy, ff->z + 0.05f), 1.3f, art_rgb(31, 30, 22), 20, 1.0f); } }
}
/* the semi-truck for traffic: cab and long trailer */
static void draw_truck(u16 paint, int fog) {
    u16 trailer = art_rgb(24, 24, 25); V3 C = car_xf(0, 2.0f, 0);
    float xs[2] = { -1.1f, 1.1f }; V3 P[8]; static const int F[6][4] = { { 4, 5, 7, 6 }, { 0, 2, 3, 1 }, { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 6, 7, 3 }, { 0, 1, 5, 4 } };
    for (int part = 0; part < 2; part++) { float z0 = part ? 0.6f : -7.5f, z1 = part ? 3.7f : 0.2f, y0 = part ? 0.5f : 0.9f, y1 = part ? 2.6f : 3.5f; for (int i = 0; i < 8; i++) P[i] = car_xf(xs[i & 1], (i & 4) ? y1 : y0, (i & 2) ? z1 : z0);
        for (int f = 0; f < 6; f++) cq(P[F[f][0]], P[F[f][1]], P[F[f][2]], P[F[f][3]], C, part ? paint : trailer, 1, fog); }
    cq(car_xf(-0.9f, 1.9f, 3.71f), car_xf(0.9f, 1.9f, 3.71f), car_xf(0.9f, 2.4f, 3.71f), car_xf(-0.9f, 2.4f, 3.71f), C, art_rgb(3, 6, 10), 1, fog);
    for (int k = 0; k < 6; k++) { float wz = k < 2 ? 2.8f : -5.5f + (k - 2) * 1.0f; for (int s = -1; s <= 1; s += 2) { float wx = s * 1.1f; V3 a = car_xf(wx, 0.0f, wz - 0.5f), b = car_xf(wx, 0.0f, wz + 0.5f), c2 = car_xf(wx, 1.0f, wz + 0.5f), d2 = car_xf(wx, 1.0f, wz - 0.5f); cq(a, b, c2, d2, car_xf(0, 0.5f, wz), art_rgb(2, 2, 3), 0, fog); } }
    u16 tail = art_rgb(22, 3, 3); for (int s = -1; s <= 1; s += 2) cq(car_xf(s * 0.9f, 0.7f, -7.52f), car_xf(s * 0.5f, 0.7f, -7.52f), car_xf(s * 0.5f, 1.0f, -7.52f), car_xf(s * 0.9f, 1.0f, -7.52f), C, tail, 0, fog);
}
static void car_frame(float x, float y, float z, float heading, float pitch, float roll) {
    car_px = x; car_py = y; car_pz = z; car_cy = cosf(heading); car_sy = sinf(heading); car_cp = cosf(pitch); car_sp = sinf(pitch); car_cr = cosf(roll); car_sr = sinf(roll);
    
}
/* draw any car at track position; kind: 0 racer/traffic car of `style`, 1 truck */
static void draw_vehicle(const Track *T, float s, float d, float yoff, float yaw_off, float pitch, float roll, int style, u16 paint, int braking, int nitro, int kind, int skid, float steer) {
    float x, y, z, h, cv, sl; track_at(T, s, &x, &y, &z, &h, &cv, &sl, 0, 0, 0); float wx, wy, wz; wpos(T, s, d, &wx, &wy, &wz);
    float zc = (wx - camx) * Fx + (wy - camy) * Fy + (wz - camz) * Fz; if (zc < 0.5f || zc > ENV.fogseg * CR_DS || zc > 120.0f - 22.0f * QLOD) return; int fog = fog_level(zc);
    /* shadow stays on the road */
    { float hh = h + yaw_off; float c2 = cosf(hh), s2 = sinf(hh); float L = kind ? 4.2f : CARDIM[style].L * 0.55f, W = kind ? 1.3f : CARDIM[style].W * 0.55f; float lift = yoff * 0.0f; V3 sp[4]; float sh = 0.05f + lift;
      float ox[4] = { -W, W, W, -W }, oz[4] = { L, L, -L, -L }; if (kind) { oz[0] = oz[1] = 3.8f; oz[2] = oz[3] = -7.4f; }
      for (int i = 0; i < 4; i++) sp[i] = v3(wx + c2 * ox[i] + s2 * oz[i], wy + sh, wz + s2 * ox[i] - c2 * oz[i]); flat_poly(sp, 4, 0, 1, 0); }
    car_frame(wx, wy + yoff, wz, h + yaw_off, pitch - atanf(sl) * 0.0f, roll);
    /* road pitch follows the slope */ car_sp = sinf(pitch + atanf(sl)); car_cp = cosf(pitch + atanf(sl));
    int lod = zc < (QLOD > 1 ? 9.0f : 13.0f - 3.0f * QLOD) ? 0 : zc < (30.0f - 5.0f * QLOD) ? 1 : 2;
    if (skid && zc < 60) { for (int s2 = -1; s2 <= 1; s2 += 2) { float px = wx + cosf(h + yaw_off) * s2 * 0.8f - sinf(h + yaw_off) * 2.0f, pz = wz + sinf(h + yaw_off) * s2 * 0.8f + cosf(h + yaw_off) * 2.0f; (void)px; (void)pz;
        V3 q[4]; float rr = 0.5f + (float)((FRAMEN + s2 * 3) & 3) * 0.2f; float bx = wx - sinf(h + yaw_off) * (CARDIM[style].L * 0.5f + 0.6f) + cosf(h + yaw_off) * s2 * 0.8f, bz = wz + cosf(h + yaw_off) * (CARDIM[style].L * 0.5f + 0.6f) + sinf(h + yaw_off) * s2 * 0.8f; bx = wx + sinf(h + yaw_off) * (-CARDIM[style].L * 0.5f - 0.6f) + cosf(h + yaw_off) * s2 * 0.8f; bz = wz - cosf(h + yaw_off) * (-CARDIM[style].L * 0.5f - 0.6f) + sinf(h + yaw_off) * s2 * 0.8f;
        q[0] = v3(bx - rr, wy + 0.3f, bz); q[1] = v3(bx, wy + 0.3f + rr * 0.9f, bz); q[2] = v3(bx + rr, wy + 0.3f, bz); q[3] = v3(bx, wy + 0.2f, bz + 0.2f); flat_poly(q, 4, art_rgb(26, 26, 27), 2, fog); } }   /* smoke first: the car body hides it from behind */
    if (kind) draw_truck(paint, fog); else draw_car_model(style, paint, braking, nitro, lod, fog, steer);

}

/* ---------- scenery ---------- */
static void place_sprite(const Track *T, int idx, float d, int sp, float scale) {
    float s = idx * CR_DS + (hs2(idx, (unsigned)(d * 3)) % 40) * 0.1f; float x, y, z; wpos(T, s, d, &x, &y, &z); draw_sprite(sp, x, y, z, scale, hs2(idx, 7) & 1);
}
static void scenery(const Track *T, int i, int side) {
    ScObj o[6]; int n = scen_objs(&T->p[i], i, side, ENV.theme, art_seed, o);
    for (int k = 0; k < n; k++) { float x, y, z; wpos(T, o[k].s, o[k].d, &x, &y, &z); draw_sprite(o[k].sp, x, y, z, o[k].scale, hs2((unsigned)i, 7) & 1); }
}

/* ---------- the road, one segment at a time ---------- */
/* a strip between lateral offsets d0..d1 and heights y0..y1 over segment s0..s1; u runs with d (and height), v with distance along the road */
static void strip(const Track *T, float s0, float s1, float d0, float d1, float y0, float y1, int tex, float us, float uy, float vs) {
    tquad(tvw(T, s0, d0, y0, d0 * us + y0 * uy, s0 * vs), tvw(T, s1, d0, y0, d0 * us + y0 * uy, s1 * vs), tvw(T, s1, d1, y1, d1 * us + y1 * uy, s1 * vs), tvw(T, s0, d1, y1, d1 * us + y1 * uy, s0 * vs), &ART_TEX[tex]);
}
/* a vertical face along the road at lateral offset d from height y0 to y1; u along the road, v up the face */
static void face(const Track *T, float s0, float s1, float d, float y0, float y1, int tex, float us, float vs) {
    tquad(tvw(T, s0, d, y0, s0 * us, y0 * vs), tvw(T, s1, d, y0, s1 * us, y0 * vs), tvw(T, s1, d, y1, s1 * us, y1 * vs), tvw(T, s0, d, y1, s0 * us, y1 * vs), &ART_TEX[tex]);
}
/* step > 1 draws a run of segments as one (far away), dropping the fine detail */
static void draw_segment(const Track *T, int i, float wtime, int step) {
    if (i < 0 || i + 1 >= T->n) return; int e = i + step; if (e > T->n - 1) e = T->n - 1; const TrSample *a = &T->p[i], *b = &T->p[e]; float s0 = i * CR_DS, s1 = e * CR_DS;
    int fl = 0; for (int k = i; k <= e; k++) fl |= T->p[k].flags; float half = a->w * 0.5f; int scL = a->scen & 15, scR = a->scen >> 4; int th = ENV.theme;
    if (fl & F_GAP) { strip(T, s0, s1, -70, 70, -14.0f, -14.0f, ENV.theme == TH_COAST || ENV.theme == TH_NEON ? TX_WATER : TX_ROCK, 3, 0, 3); return; }
    int skipg = 0; if (step >= 2 && !(fl & (F_BRIDGE | F_TUNNEL | F_GAP))) { TV mid = tvw(T, (s0 + s1) * 0.5f, 0, 0, 0, 0); if (fog_level(tv_z(&mid)) >= 13 - QLOD * 2) skipg = 1; }   /* far ground is haze-coloured anyway: skip its strips */
    if (!skipg && !(fl & F_BRIDGE) && !(fl & F_TUNNEL)) for (int side = -1; side <= 1; side += 2) {
        int sc = side < 0 ? scL : scR; float e = half, sg = (float)side;
        if (sc == 4) {                      /* cliff: shoulder, rock face, plateau */
            float ht = 14.0f; strip(T, s0, s1, sg * e, sg * (e + 1.0f), 0, 0, TX_GROUND2, 8, 0, 8);
            tquad(tvw(T, s0, sg * (e + 1.0f), 0, s0 * 5, ht * 4), tvw(T, s1, sg * (e + 1.0f), 0, s1 * 5, ht * 4), tvw(T, s1, sg * (e + 5.0f), ht, s1 * 5, 0), tvw(T, s0, sg * (e + 5.0f), ht, s0 * 5, 0), &ART_TEX[TX_ROCK]);
            strip(T, s0, s1, sg * (e + 5.0f), sg * (e + 75.0f), ht, ht, TX_GROUND2, 8, 0, 8);
        } else if (sc == 5) {               /* shoulder, steep drop to water */
            float dp = (th == TH_CITY || th == TH_NEON) ? 10.0f : 7.0f; strip(T, s0, s1, sg * e, sg * (e + 2.2f), 0, 0, TX_GROUND2, 8, 0, 8);
            tquad(tvw(T, s0, sg * (e + 2.2f), 0, s0 * 5, 0), tvw(T, s1, sg * (e + 2.2f), 0, s1 * 5, 0), tvw(T, s1, sg * (e + 6.0f), -dp, s1 * 5, dp * 4), tvw(T, s0, sg * (e + 6.0f), -dp, s0 * 5, dp * 4), &ART_TEX[TX_ROCK]);
            float wu = wtime * 40.0f; (void)wu; strip(T, s0, s1, sg * (e + 6.0f), sg * (e + 100.0f), -dp, -dp, TX_WATER, 3, 0, 3);
        } else {
            float sw = (th == TH_CITY || th == TH_NEON) ? 4.0f : 0.0f;
            if (sw > 0) { strip(T, s0, s1, sg * e, sg * (e + sw), 0.12f, 0.12f, TX_SIDEWALK, 8, 0, 8); e += sw; }
            else if (step == 1) { strip(T, s0, s1, sg * e, sg * (e + 6.0f), 0, 0, TX_GROUND2, 8, 0, 8); e += 6.0f; }
            strip(T, s0, s1, sg * e, sg * (e + 80.0f), 0, 0, TX_GROUND, 6, 0, 6);
        }
    }
    /* the road surface: u spans the 64-texel width, v is eight texels per metre */
    tquad(tvw(T, s0, -half, 0.02f, 0, s0 * 8), tvw(T, s1, -half, 0.02f, 0, s1 * 8), tvw(T, s1, half, 0.02f, 63.5f, s1 * 8), tvw(T, s0, half, 0.02f, 63.5f, s0 * 8), &ART_TEX[TX_ROAD]);
    if (step == 1 && fabsf(a->curve) > 0.0035f && !(fl & (F_WALLS | F_TUNNEL))) for (int side = -1; side <= 1; side += 2) strip(T, s0, s1, side * half, side * (half + 0.9f), 0.03f, 0.03f, TX_KERB, 8, 0, 8);
    if (fl & (F_WALLS | F_BRIDGE)) for (int side = -1; side <= 1; side += 2) { float hgt = (fl & F_BRIDGE) ? 1.2f : 1.0f; face(T, s0, s1, side * (half + 0.2f), 0, hgt, TX_WALL, 6, 48.0f / hgt * 0.5f);
        strip(T, s0, s1, side * (half + 0.2f), side * (half + 0.8f), hgt, hgt, TX_WALL, 8, 0, 6); }
    if (fl & F_BRIDGE) for (int side = -1; side <= 1; side += 2) face(T, s0, s1, side * (half + 0.8f), -2.0f, 0, TX_WALL, 6, 16);
    if (fl & F_TUNNEL) { for (int side = -1; side <= 1; side += 2) face(T, s0, s1, side * (half + 0.6f), 0, 7.0f, TX_TUNNEL, 6, 6);
        strip(T, s0, s1, -half - 0.6f, half + 0.6f, 7.0f, 7.0f, TX_TUNNEL, 4, 0, 6); }
    /* the far side of a gap: a cliff face dropping from the landing road */
    if (i > 0 && (T->p[i - 1].flags & F_GAP) && step == 1) tquad(tvw(T, s0, -half, 0.02f, 0, 0), tvw(T, s0, half, 0.02f, 63, 0), tvw(T, s0, half, -14.0f, 63, 63), tvw(T, s0, -half, -14.0f, 0, 63), &ART_TEX[TX_WALL]);
}

/* ---------- camera ---------- */
typedef struct { float x, y, z, yaw, pitch, shake; int mode; } Cam;
static Cam CAMS; static int CAM_INIT;
static void cam_update(const Race *R, int mode, float dt) {
    const Racer *p = &R->r[race_human(R)]; const Track *T = R->T; float speed = p->v; float cd = mode == 1 ? 5.0f + speed * 0.012f : 7.6f + speed * 0.028f, ch = mode == 1 ? 1.9f : 2.5f;
    float cs = p->s - cd; if (cs < 0) cs = 0; float cx, cy, cz, tx, ty, tz;
    if (mode == 2) { wpos(T, p->s + 1.6f, p->d, &cx, &cy, &cz); cy += 1.05f + p->y; wpos(T, p->s + 24.0f, p->d * 0.95f, &tx, &ty, &tz); ty += 0.9f; }
    else { wpos(T, cs, p->d * 0.78f, &cx, &cy, &cz); cy += ch + p->y * 0.5f; wpos(T, p->s + 18.0f + speed * 0.12f, p->d * 0.9f, &tx, &ty, &tz); ty += 1.0f + p->y * 0.3f; }
    float dx = tx - cx, dz = tz - cz, dy = ty - cy; float yaw = atan2f(dx, -dz) + (mode == 2 || p->crashed ? 0.0f : p->yaw * 0.30f), pit = atan2f(dy, sqrtf(dx * dx + dz * dz)); if (pit > 0.5f) pit = 0.5f; if (pit < -0.5f) pit = -0.5f;
    if (!CAM_INIT) { CAMS.x = cx; CAMS.y = cy; CAMS.z = cz; CAMS.yaw = yaw; CAMS.pitch = pit; CAM_INIT = 1; }
    float k = fminf(1.0f, dt * 12.0f); float dyaw = yaw - CAMS.yaw; while (dyaw > 3.14159f) dyaw -= 6.28318f; while (dyaw < -3.14159f) dyaw += 6.28318f;
    CAMS.x += (cx - CAMS.x) * fminf(1.0f, dt * 18.0f); CAMS.y += (cy - CAMS.y) * k; CAMS.z += (cz - CAMS.z) * fminf(1.0f, dt * 18.0f); CAMS.yaw += dyaw * fminf(1.0f, dt * 9.0f); CAMS.pitch += (pit - CAMS.pitch) * k; CAMS.mode = mode;
    float sh = 0; if (fabsf(p->d) > R->st->width * 0.5f && p->v > 10) sh = 0.05f; if (p->crashed) sh = p->wreck ? 0.22f : 0.12f;
    float jx = sh ? ((int)(hs2(FRAMEN, 1) & 15) - 7) * sh * 0.05f : 0, jy = sh ? ((int)(hs2(FRAMEN, 2) & 15) - 7) * sh * 0.05f : 0;
    camx = CAMS.x + jx; camy = CAMS.y + jy; camz = CAMS.z; cyaw = CAMS.yaw; cpit = CAMS.pitch; camera_basis();
}

#ifndef CR_RDP
/* sparks when the player's car grinds along a wall: a short fan of hot specks thrown back from the wall side of the car */
static void spark_fx(const Race *R) {
    const Racer *p = &R->r[race_human(R)]; if (p->scrape <= 0 || p->v < 8) return;
    float x, y, z; wpos(R->T, p->s, p->d, &x, &y, &z); int sx, sy; float zz; if (!project(v3(x, y + 0.6f, z), &sx, &sy, &zz)) return;
    int side = p->d > 0 ? 1 : -1; int n = 10 + (int)(p->v / 8);
    for (int i = 0; i < n; i++) { unsigned h = hs2(i, FRAMEN * 5 + 9); int life = (int)(h & 7); int px = sx + side * (6 + life * 3 + (int)((h >> 3) & 7)), py = sy - 2 - (int)((h >> 6) & 7) + life * life / 3;
        if (px >= 0 && px < SW && py >= 0 && py < SH) { fb[py * SW + px] = life < 4 ? art_rgb(31, 30, 18) : art_rgb(31, 20, 4); if (px + 1 < SW) fb[py * SW + px + 1] = art_rgb(31, 24, 8); } }
}
#endif
#ifndef CR_RDP
static void weather_fx(const Race *R) {
    int w = R->st->weather; float sp = R->r[race_human(R)].v;
    if (w == WX_RAIN || w == WX_STORM) for (int i = 0; i < (w == WX_STORM ? 90 : 55); i++) { unsigned h = hs2(i, FRAMEN * 7 + 3); int x = (int)(h % SW), y = (int)((h >> 9) % SH); int len = 5 + (h >> 20) % 6; u16 c = ENV.night ? art_rgb(14, 15, 20) : art_rgb(19, 20, 24); for (int k = 0; k < len; k++) put(x - k / 3, y + k, c); }
    if (w == WX_SNOW) for (int i = 0; i < 70; i++) { unsigned h = hs2(i, 11); int x = (int)((h + FRAMEN * (1 + (h >> 28)) / 2 + (int)(sinf((FRAMEN + i * 5) * 0.07f) * 3)) % SW), y = (int)(((h >> 8) + FRAMEN * (2 + (h >> 29))) % SH); put(x, y, art_rgb(30, 30, 31)); put(x + 1, y, art_rgb(26, 26, 29)); }
    if (w == WX_STORM && (FRAMEN % 190) < 3) for (int y = 0; y < HOR_ROW && y < SH; y++) for (int x = 0; x < SW; x += 1) { u16 c = fb[y * SW + x]; fb[y * SW + x] = art_mix(c, 0x7fff, 18); }
    if (sp > 60) { /* speed lines at the edges */ int n = (int)((sp - 60) / 6); for (int i = 0; i < n; i++) { unsigned h = hs2(i, FRAMEN * 13 + 1); int side = (h & 1) ? 1 : -1; int x = 160 + side * (110 + (int)((h >> 4) % 50)), y = HOR_ROW + 5 + (int)((h >> 12) % 100); for (int k = 0; k < 10; k++) { int xx = x + side * k * 2, yy = y + k; if (xx >= 0 && xx < SW && yy < SH) fb[yy * SW + xx] = art_mix(fb[yy * SW + xx], 0x7fff, 9); } } }
}
#endif

/* ---------- the whole frame ---------- */
typedef struct { int kind; int idx; float s; } Drawable;
/* ---------- skid marks: dark strips left on the road where the human car slides, kept for the next few seconds of driving ---------- */
#define NMARKS 96
static struct { float s, d; } marks[NMARKS]; static int mark_w, mark_n;
static void marks_add(const Racer *r) {
    if (r->skid < 0.4f || r->air || r->crashed) return; if (FRAMEN & 1) return;
    for (int k = -1; k <= 1; k += 2) { marks[mark_w].s = r->s - 1.4f; marks[mark_w].d = r->d + k * 0.8f; mark_w = (mark_w + 1) % NMARKS; if (mark_n < NMARKS) mark_n++; }
}
static void marks_draw(const Track *T, int seg) {
    for (int i = 0; i < mark_n; i++) { if ((int)(marks[i].s / CR_DS) != seg) continue;
        float x, y, z, h, cv, sl; track_at(T, marks[i].s, &x, &y, &z, &h, &cv, &sl, 0, 0, 0); float wx, wy, wz; wpos(T, marks[i].s, marks[i].d, &wx, &wy, &wz);
        float zc = (wx - camx) * Fx + (wy - camy) * Fy + (wz - camz) * Fz; if (zc < 0.5f || zc > 70.0f) continue;
        float c = cosf(h), sn = sinf(h); V3 q[4]; float W = 0.3f, L = 1.6f;   /* same axes as the car shadow: forward is (sin h, -cos h) */
        float ox[4] = { -W, W, W, -W }, oz[4] = { L, L, -L, -L };
        for (int j = 0; j < 4; j++) q[j] = v3(wx + c * ox[j] + sn * oz[j], wy + 0.04f, wz + sn * ox[j] - c * oz[j]);
        flat_poly(q, 4, art_rgb(4, 4, 5), 0, fog_level(zc)); }
}
static void render_scene(const Race *R, int cammode, float dt) {
    FRAMEN++; const Track *T = R->T; int hp = race_human(R); const Racer *pl = &R->r[hp]; cam_update(R, cammode, dt); marks_add(pl);
    PROF_BEGIN(); int hor = SH / 2 + (int)(tanf(cpit) * FOC); draw_sky(cyaw, hor); PROF_END(0);
    int ci = (int)(fmaxf(0.0f, (cammode == 2 ? pl->s : pl->s - 8.0f)) / CR_DS), far = ci + DRAWSEG; if (far > T->n - 2) far = T->n - 2;
    /* gather vehicles by segment */
    static Drawable dl[CR_RACERS + CR_TRAFFIC]; int nd = 0;
    for (int i = 0; i < CR_RACERS; i++) { if (cammode == 2 && i == hp) continue; dl[nd].kind = 0; dl[nd].idx = i; dl[nd].s = R->r[i].s; nd++; }
    for (int k = 0; k < R->ntr; k++) { float s = R->tr[k].s; if (s > pl->s - 30 && s < (far + 2) * CR_DS) { dl[nd].kind = 1; dl[nd].idx = k; dl[nd].s = s; nd++; } }
    for (int a = 1; a < nd; a++) { Drawable t = dl[a]; int b = a - 1; while (b >= 0 && dl[b].s < t.s) { dl[b + 1] = dl[b]; b--; } dl[b + 1] = t; }   /* far to near */
    int di = 0; float wt = (float)FRAMEN * 0.03f;
    /* level of detail: runs of 4 segments far away, 2 in the middle distance, single segments near the car */
    int z1 = ((ci + 16 - 4 * QLOD) / 2) * 2, z2 = ((ci + 40 - 9 * QLOD) / 4) * 4; if (z2 < z1) z2 = z1; int g = far - far % 4 + 3; (void)g;
    for (int gi = far; gi >= ci - 2; ) {
        int step = gi >= z2 ? 4 : gi >= z1 ? 2 : 1; int g0 = gi - gi % step; if (g0 < 0) g0 = 0; int g1 = g0 + step - 1; if (g1 > far) g1 = far; if (step > 1 && g0 < ((step == 4) ? z2 : z1)) { g0 = (step == 4) ? z2 : z1; }
        if (gi < 0) break; PROF_BEGIN(); draw_segment(T, g0, wt, step); PROF_END(1);
        for (int i = gi; i >= g0; i--) { scenery(T, i, -1); scenery(T, i, 1); PROF_END(2);
        marks_draw(T, i);
        while (di < nd && dl[di].s >= i * CR_DS) {
            const Drawable *q = &dl[di++];
            if (q->kind == 0) { const Racer *r = &R->r[q->idx]; const CrCar *C = &R->G->cars[r->car]; if (r->inv_t > 0 && ((FRAMEN >> 1) & 1) && r->human) continue;
                draw_vehicle(T, r->s, r->d, r->y, r->yaw, r->pitch, r->roll, C->style, C->colors[r->color & 3], r->brake_light, r->nitro_on, 0, r->skid > 0.4f, r->steer_vis); }
            else { const Traffic *t = &R->tr[q->idx]; static const u16 pal[8] = { 0x8000 | 20 | (3 << 5) | (3 << 10), 0x8000 | 3 | (5 << 5) | (18 << 10), 0x8000 | 25 | (24 << 5) | (3 << 10), 0x8000 | 24 | (24 << 5) | (24 << 10), 0x8000 | 4 | (14 << 5) | (6 << 10), 0x8000 | 7 | (7 << 5) | (9 << 10), 0x8000 | 18 | (6 << 5) | (22 << 10), 0x8000 | 28 | (14 << 5) | (2 << 10) };
                int styles[4] = { ST_COUPE, ST_WAGON, ST_COUPE, ST_OFFROAD }; draw_vehicle(T, t->s, t->d, 0, 0, 0, 0, styles[t->kind & 3], pal[t->color & 7], 0, 0, t->kind == 2, 0, 0); }
        } PROF_END(3); }
        gi = g0 - 1;
    }
    while (di < nd) { /* anything nearer than the last segment drawn */ const Drawable *q = &dl[di++]; if (q->kind == 0) { const Racer *r = &R->r[q->idx]; const CrCar *C = &R->G->cars[r->car]; draw_vehicle(T, r->s, r->d, r->y, r->yaw, r->pitch, r->roll, C->style, C->colors[r->color & 3], r->brake_light, r->nitro_on, 0, r->skid > 0.4f, r->steer_vis); } }
    PROF_BEGIN(); sun_post(R); weather_fx(R); spark_fx(R); PROF_END(4);
}

static void render_frame(const Race *R, int cammode, float dt) {
#ifdef CR_RDP
    render_scene(R, cammode, dt);
#else
    int dv = RDIV < 1 ? 1 : RDIV > 3 ? 3 : RDIV;
    if (dv == 1) { fb = fb_full; render_scene(R, cammode, dt); return; }   /* 320x240: the scene draws straight into the screen buffer */
    rSW = 320 / dv; rSH = 240 / dv; rFOC = 255.0f / dv; fb = fb_half; memset(fb_half, 0, (size_t)rSW * rSH * sizeof(u16));
    render_scene(R, cammode, dt);
    { const int W = rSW, H = rSH; const u16 *src = fb_half; u16 *dst = fb_full;
      for (int y = 0; y < H; y++, src += W) { u16 *r0 = dst + y * dv * 320; int o = 0;
        for (int x = 0; x < W; x++) { u16 c = src[x]; for (int k = 0; k < dv; k++) r0[o++] = c; }
        for (int k = o; k < 320; k++) r0[k] = src[W - 1];
        for (int k = 1; k < dv; k++) memcpy(r0 + k * 320, r0, 320 * sizeof(u16)); } }
    rSW = 320; rSH = 240; rFOC = 255.0f; fb = fb_full;
#endif
}

/* ---------- HUD (Cruis'n World layout) ---------- */
/* big slanted outlined text built from the 8x8 font; sc = pixel size */
static void txt_it(int x, int y, const char *s, u16 c, u16 oc, int sc) {
    for (; *s; s++, x += 7 * sc) { int ch = (unsigned char)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const unsigned char *g = font_bin + (ch - 32) * 64;
        for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) { if (!g[j * 8 + i]) continue; int sx = x + i * sc + (7 - j) * sc / 3, sy = y + j * sc;
            if (pass == 0) box(sx - 1, sy - 1, sc + 2, sc + 2, oc); else box(sx, sy, sc, sc, c); } }
}
static int txt_w(const char *s, int sc) { return (int)strlen(s) * 7 * sc; }
static void plate(int x, int y, int w, int h) { dim_box(x, y, w, h); box(x, y, w, 1, art_rgb(31, 26, 4)); box(x, y + h - 1, w, 1, art_rgb(14, 10, 2)); }
static void hud(const Race *R, int units, int cammode) {
    const Racer *p = &R->r[race_human(R)]; (void)cammode; char b[48]; float mph = p->v / 0.447f; int spd = units ? (int)(mph * 1.609f) : (int)mph;
    u16 WH = art_rgb(31, 31, 31), YL = art_rgb(31, 28, 4), RD = art_rgb(31, 5, 3), BK = art_rgb(1, 1, 3), LB = art_rgb(22, 26, 31);
    /* ELAPSED plate (top-left) */
    { int el = (int)R->elapsed; plate(6, 6, 86, 26); txt(10, 9, "ELAPSED", LB, 1); snprintf(b, sizeof b, "%d:%02d", el / 60, el % 60); txt_it(12, 18, b, WH, BK, 2); snprintf(b, sizeof b, "%d", (int)R->score); txt(62, 22, b, YL, 1); }
    /* TIME countdown (top-centre) */
    { int tl = (int)ceilf(R->time_left); u16 tc = (R->time_left < 10 && (FRAMEN & 8)) ? RD : YL; snprintf(b, sizeof b, "%d", tl); txt_it(160 - txt_w(b, 4) / 2, 6, b, tc, BK, 4); txt_c(160, 40, "TIME", LB, 1); }
    /* place (top-right, big red slanted) */
    { static const char *sfx[] = { "th", "st", "nd", "rd" }; int pl = R->place < 1 ? 1 : R->place; int k = (pl % 100 >= 11 && pl % 100 <= 13) ? 0 : (pl % 10 >= 1 && pl % 10 <= 3 ? pl % 10 : 0);
      snprintf(b, sizeof b, "%d", pl); int w = txt_w(b, 5); txt_it(314 - w - txt_w(sfx[k], 2), 6, b, pl <= 3 ? YL : RD, BK, 5); txt_it(314 - txt_w(sfx[k], 2), 12, sfx[k], WH, BK, 2); snprintf(b, sizeof b, "OF %d", CR_RACERS); txt(282, 48, b, LB, 1); }
    /* MPH (bottom-left) */
    { plate(6, 196, 78, 38); snprintf(b, sizeof b, "%d", spd > 999 ? 999 : spd); txt_it(12, 200, b, WH, BK, 3); txt(12, 224, units ? "KPH" : "MPH", LB, 1);
      for (int i = 0; i < 6; i++) box(46 + i * 6, 225, 5, 6, i < (int)(p->nitro * 6 + 0.5f) ? ((FRAMEN & 4) && p->nitro_on ? art_rgb(31, 31, 20) : art_rgb(8, 22, 31)) : art_rgb(5, 6, 9)); }
    /* RPM arc + gear (bottom-right) */
    { int cx = 282, cy = 222, rr = 26; float top = car_vtop(&R->G->cars[p->car]) * 1.22f; float ratio = fclampf(p->v / top, 0, 1); int gear = 1 + (int)(ratio * 4.99f); float within = ratio * 5.0f - (gear - 1); float rpm = fclampf(0.35f + within * 0.65f, 0, 1); if (R->state == RS_COUNT) rpm = 0.3f + 0.1f * ((FRAMEN >> 1) & 1);
      dim_box(cx - 34, cy - 34, 68, 46);
      for (int i = 0; i <= 28; i++) { float a = 3.14159f * (1.0f - i / 28.0f); int x = cx + (int)(cosf(a) * rr), y = cy - (int)(sinf(a) * rr); u16 c = i < 18 ? art_rgb(6, 28, 8) : i < 24 ? art_rgb(30, 26, 4) : RD; if (i > (int)(rpm * 28)) c = art_rgb(7, 7, 9); box(x - 1, y - 1, 3, 3, c); }
      { float a = 3.14159f * (1.0f - rpm); for (int k = 4; k < rr - 4; k++) put(cx + (int)(cosf(a) * k), cy - (int)(sinf(a) * k), WH); }
      snprintf(b, sizeof b, "%d", gear); txt_c(cx, cy - 12, b, YL, 2); txt_c(cx, cy + 2, "AUTO", LB, 1); }
    /* minimap strip (right, vertical) */
    { int x0 = 306, y0 = 62, h = 100; float len = R->T->finish * CR_DS; box(x0 - 3, y0 - 4, 10, h + 8, art_rgb(3, 3, 6)); box(x0, y0, 4, h, art_rgb(10, 10, 12)); box(x0 + 1, y0, 2, h, art_rgb(18, 18, 20));
      for (int c = 0; c < R->T->ncheck; c++) box(x0 - 2, y0 + h - (int)(R->T->check[c] * CR_DS / len * h), 8, 1, art_rgb(8, 24, 10));
      for (int i = 0; i < CR_RACERS; i++) { int y = y0 + h - (int)(fclampf(R->r[i].s / len, 0, 1) * h); if (!R->r[i].human) box(x0, y - 1, 4, 3, art_rgb(24, 6, 5)); }
      { int y = y0 + h - (int)(fclampf(p->s / len, 0, 1) * h); box(x0 - 2, y - 2, 8, 5, YL); box(x0 - 1, y - 1, 6, 3, BK); } }
    /* message / stage card */
    { /* wrong way: the nose points back along the road, or the car is travelling against the race direction */
        const Racer *pw = &R->r[race_human(R)]; if (R->state == RS_RACE && !pw->air && !pw->crashed && pw->stall <= 0 && (fabsf(pw->yaw) > 1.45f || fabsf(pw->th) > 1.45f) && pw->v > 4.0f && ((FRAMEN >> 3) & 1)) txt_it(160 - txt_w("WRONG WAY", 2) / 2, 84, "WRONG WAY", art_rgb(31, 6, 4), BK, 2); }
    if (R->msg_t > 0 && R->state != RS_COUNT) txt_it(160 - txt_w(R->msg, 2) / 2, 62, R->msg, YL, BK, 2);
    /* start gantry: four lights + SET banner */
    if (R->state == RS_COUNT) { int n = (int)ceilf(R->t_state); int lit = n >= 3 ? 1 : n == 2 ? 2 : n == 1 ? 3 : 4; const char *w = n >= 3 ? "READY" : n == 2 ? "SET" : "GO";
      box(112, 58, 96, 22, art_rgb(4, 4, 6)); box(112, 58, 96, 1, art_rgb(20, 20, 22));
      for (int i = 0; i < 4; i++) { u16 c = i >= lit ? art_rgb(6, 6, 8) : (i < 3 ? RD : art_rgb(6, 31, 8)); if (lit == 4) c = art_rgb(6, 31, 8); box(120 + i * 22, 62, 14, 14, art_rgb(2, 2, 3)); box(122 + i * 22, 64, 10, 10, c); }
      txt_it(160 - txt_w(w, 4) / 2, 88, w, n == 1 ? YL : RD, BK, 4);
      if (R->t_state > 2.2f && R->st) { const char *nm = R->st->name; txt_it(160 - txt_w(nm, 2) / 2, 130, nm, WH, BK, 2); } }
    if (R->state == RS_RACE && p->air && p->y > 1.0f) { if (p->flips > 0) snprintf(b, sizeof b, "AIR  FLIPS %d", p->flips); else snprintf(b, sizeof b, "AIR"); txt_it(160 - txt_w(b, 2) / 2, 100, b, WH, BK, 2); }
}
#endif
