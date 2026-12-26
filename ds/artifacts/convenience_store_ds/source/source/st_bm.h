/* CONVENIENCE STORE DS - DS build of the shared bmac64 software rasteriser (maths, camera, z-buffered polygons, cuboids, 8x8 text).
 * The old 160x120 room renderer still uses this file; the 3D town uses st_gfx.h. Output: 256x192 RGB555 in fb[]. */
#ifndef ST_BM_H
#define ST_BM_H
#include <stdint.h>
#include <string.h>
typedef uint8_t u8; typedef int16_t s16; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
#define SW 256
#define SH 192
#define WW 160            /* the 3D world is drawn at 160x120 and doubled to 320x240; HUD and text are drawn at full size on top */
#define WH 120
#define FOCW 125.0f
#define PI_F 3.14159265f
static float f_abs(float x) { return x < 0 ? -x : x; }
static float f_sin(float x)
{
    const float TP = 6.2831853f; x -= TP * (float)(int)(x / TP); if (x > PI_F) x -= TP; if (x < -PI_F) x += TP;
    float y = 1.27323954f * x - 0.405284735f * x * f_abs(x); return 0.225f * (y * f_abs(y) - y) + y;
}
static float f_cos(float x) { return f_sin(x + 1.57079633f); }
static float f_sqrt(float x)
{
    if (x <= 0) return 0; union { float f; u32 i; } u; u.f = x; u.i = 0x5f3759dfu - (u.i >> 1); float y = u.f;
    y = y * (1.5f - 0.5f * x * y * y); y = y * (1.5f - 0.5f * x * y * y); y = y * (1.5f - 0.5f * x * y * y); return x * y;
}
static float f_atan2(float y, float x)
{
    float ax = f_abs(x), ay = f_abs(y), mx = ax > ay ? ax : ay, mn = ax > ay ? ay : ax; if (mx == 0) return 0;
    float a = mn / mx, s = a * a, r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = 1.57079637f - r; if (x < 0) r = 3.14159274f - r; if (y < 0) r = -r; return r;
}
static float f_wrap(float a) { while (a > PI_F) a -= 2 * PI_F; while (a < -PI_F) a += 2 * PI_F; return a; }
static float f_min(float a, float b) { return a < b ? a : b; }
static float f_max(float a, float b) { return a > b ? a : b; }
static float f_clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static unsigned rng_s = 12345u;
static unsigned rnd(void) { rng_s = rng_s * 1664525u + 1013904223u; return rng_s >> 8; }
static float rndf(void) { return (rnd() & 0xFFFF) / 65536.0f; }          /* 0..1 */
static int rndi(int n) { return n <= 0 ? 0 : (int)(rnd() % (unsigned)n); }

typedef struct __attribute__((aligned(8))) { float x, y, z, w_; } V3;   /* 16 bytes, 8-aligned: a 12-byte float triple passed by value was moved with ldl/ldr/lwu, which the RG DS Plus core's ARM recompiler mistranslates (it crashed Bmac, Get Away Drivers, Richmond 64) */
static inline __attribute__((always_inline)) V3 v3(float x, float y, float z) { V3 r = { x, y, z }; return r; }
#ifdef BM_N64_5551   /* the N64 framebuffer format: no conversion needed when the frame is copied out */
#define RGB15(r, g, b) ((u16)(((r) << 11) | ((g) << 6) | ((b) << 1) | 1))
#define DIM_MASK 0x7BDE
#define DIM4_MASK 0x39CE
#define DIM4_ALPHA 0x00010001u
#else
/* DS RGB555 with bit 15 set: same pixel format as the other DS engines (maker2d/godsim/bmac64); the DS bitmap mode
 * and the headless probe renderer treat bit-15-clear pixels as black. */
#define RGB15(r, g, b) ((u16)(0x8000u | (r) | ((g) << 5) | ((b) << 10)))
#define DIM_MASK 0x3DEF
#define DIM4_MASK 0x1CE7
#define DIM4_ALPHA 0x80008000u
#endif

#ifdef BM_FB32   /* N64 handheld cores mis-decode 16-bit framebuffers: the screen is 32-bit RGBA, the world stays 16-bit (see n64/nr_present32.h) */
typedef u32 pix_t;
#define TOPIX(c) nr_px32(c)
#else
typedef u16 pix_t;
#define TOPIX(c) (c)
#endif
static pix_t *fb;                /* final 320x240 frame: the display buffer itself on N64, a static array on the PC host */
static u16 wb[WW * WH];          /* world frame */
static u16 zb[WW * WH];          /* world depth */
static void upscale(void)
{
    /* DS: wb is the old room renderer's 160x120 buffer; stretch it to the 256x192 screen (nearest neighbour). */
    for (int y = 0; y < SH; y++) { const u16 *s = wb + (y * WH / SH) * WW; u16 *d = fb + y * SW; for (int x = 0; x < SW; x++) d[x] = s[x * WW / SW]; }
}

/* ---------- camera ---------- */
#define FOC 250.0f
#define NEARZ 0.25f
static float camx, camy, camz, Rx, Rz, Ux, Uy, Uz, Fx, Fy, Fz;
#ifndef STORE_DS_GL   /* the GL build declares its own cam_set (sets the projection and view matrix too) in st_gl.h */
static void cam_set(float x, float y, float z, float yaw, float pitch)
{
    float sy = f_sin(yaw), cy = f_cos(yaw), sp = f_sin(pitch), cp = f_cos(pitch);
    camx = x; camy = y; camz = z; Fx = sy * cp; Fy = sp; Fz = cy * cp; Rx = cy; Rz = -sy; Ux = -sy * sp; Uy = cp; Uz = -cy * sp;
}
#endif
/* ---------- fog / colour mixing ---------- */
static int FOG_R, FOG_G, FOG_B; static float FOGK = 0.012f; static float LIGHT_AMB = 0.55f;
static u16 shade_col(int r, int g, int b, float k, float dist)   /* k = light 0..1.3, dist = camera distance */
{
    float f = dist * FOGK; if (f < 0.12f) f = 0; else { f = (f - 0.12f) / 0.88f; if (f > 1) f = 1; f = f * f; }
    int rr = (int)(r * k), gg = (int)(g * k), bb = (int)(b * k); if (rr > 31) rr = 31; if (gg > 31) gg = 31; if (bb > 31) bb = 31;
    rr += (int)((FOG_R - rr) * f); gg += (int)((FOG_G - gg) * f); bb += (int)((FOG_B - bb) * f);
    return RGB15(rr, gg, bb);
}
/* ---------- polygon rasteriser: convex polygon, 16-bit 1/z buffer. All the per-pixel and per-row work is integer (the N64's FPU is slow):
 * 1/z is a plane over the screen, so it is set up once per polygon and stepped with integer adds. ---------- */
static int ceili(float x) { int i = (int)x; return i + (x > (float)i); }
static int floori(float x) { int i = (int)x; return i - (x < (float)i); }
#ifndef STORE_DS_GL
#define ZK 12000.0f
#define ZKK (ZK * 4096.0f)
static int poly_count; static unsigned px_count, row_count; static int g_noz; /* g_noz: skip the depth test (ground tiles are drawn first and nothing is below them) */
typedef struct __attribute__((aligned(8))) { float x, y, z, w_; } CV;   /* 16 bytes, 8-aligned: a 12-byte float triple passed by value was moved with ldl/ldr/lwu, which the RG DS Plus core's ARM recompiler mistranslates (it crashed Bmac, Get Away Drivers, Richmond 64) */                       /* a point in camera space */
static void poly2(const float *sx, const float *sy, const float *iz, int n, u16 col)
{
    float ax = sx[1] - sx[0], ay = sy[1] - sy[0], bx = sx[2] - sx[0], by = sy[2] - sy[0], det = ax * by - ay * bx;
    if (det > -0.4f && det < 0.4f) { if (n < 4) return; ax = sx[2] - sx[0]; ay = sy[2] - sy[0]; bx = sx[3] - sx[0]; by = sy[3] - sy[0]; det = ax * by - ay * bx; if (det > -0.4f && det < 0.4f) return; }
    float miny = sy[0], maxy = sy[0], minx = sx[0], maxx = sx[0]; for (int i = 1; i < n; i++) { if (sy[i] < miny) miny = sy[i]; if (sy[i] > maxy) maxy = sy[i]; if (sx[i] < minx) minx = sx[i]; if (sx[i] > maxx) maxx = sx[i]; }
    if (maxx < 0.0f || minx >= (float)WW) return; /* PERF: entirely off-screen sideways */
    int y0 = ceili(miny - 0.5f), y1 = ceili(maxy - 0.5f) - 1; if (y0 < 0) y0 = 0; if (y1 >= WH) y1 = WH - 1; if (y1 < y0) return;
    poly_count++;
    static int lx[WH], hx[WH];
    for (int y = y0; y <= y1; y++) { lx[y] = 0x40000000; hx[y] = -0x40000000; }
    for (int i = 0; i < n; i++)
    {
        int j = i + 1 == n ? 0 : i + 1; float x0 = sx[i], y0f = sy[i], x1 = sx[j], y1f = sy[j]; if (y0f == y1f) continue; if (y0f > y1f) { float t = x0; x0 = x1; x1 = t; t = y0f; y0f = y1f; y1f = t; }
        int ya = ceili(y0f - 0.5f), yb = ceili(y1f - 0.5f) - 1; if (ya < y0) ya = y0; if (yb > y1) yb = y1; if (yb < ya) continue;
        float dxdy = (x1 - x0) / (y1f - y0f); int dx = (int)(dxdy * 65536.0f), x = (int)((x0 + dxdy * (ya + 0.5f - y0f)) * 65536.0f);
        for (int y = ya; y <= yb; y++, x += dx) { if (x < lx[y]) lx[y] = x; if (x > hx[y]) hx[y] = x; }
    }
    float inv = 1.0f / det, dzdx = ((iz[1] - iz[0]) * by - (iz[2] - iz[0]) * ay) * inv, dzdy = ((iz[2] - iz[0]) * ax - (iz[1] - iz[0]) * bx) * inv;
    int GX = (int)(dzdx * ZKK), GY = (int)(dzdy * ZKK);
    u32 B = (u32)(int)((iz[0] + dzdx * (0.5f - sx[0]) + dzdy * (0.5f - sy[0])) * ZKK);
    for (int y = y0; y <= y1; y++)
    {
        if (lx[y] > hx[y]) continue; int xa = (lx[y] + 32767) >> 16, xb = ((hx[y] + 32767) >> 16) - 1; if (xa < 0) xa = 0; if (xb >= WW) xb = WW - 1; if (xb < xa) continue;
        u32 z = B + (u32)GY * (u32)y + (u32)GX * (u32)xa; u16 *row = wb + y * WW, *zr = zb + y * WW;
#ifdef BM_SHOWFPS
        px_count += xb - xa + 1; row_count++;
#endif
        if (g_noz) { for (int x = xa; x <= xb; x++) row[x] = col; continue; }
        for (int x = xa; x <= xb; x++, z += (u32)GX) { int zz = (int)z >> 12; if (zz > zr[x]) { zr[x] = (u16)(zz > 65535 ? 65535 : zz); row[x] = col; } }
    }
}
/* clip a camera-space polygon to the near plane, project it and draw it */
static void poly_cam(const CV *in, int n, u16 col)
{
    CV q[10]; int m = 0;
    for (int i = 0; i < n; i++)
    {
        CV a = in[i], b = in[i + 1 == n ? 0 : i + 1]; int ina = a.z >= NEARZ, inb = b.z >= NEARZ;
        if (ina) q[m++] = a;
        if (ina != inb && m < 10) { float k = (NEARZ - a.z) / (b.z - a.z); q[m].x = a.x + (b.x - a.x) * k; q[m].y = a.y + (b.y - a.y) * k; q[m].z = NEARZ; m++; }
    }
    if (m < 3) return;
    float sx[10], sy[10], iz[10];
    for (int i = 0; i < m; i++) { float inv = 1.0f / q[i].z; iz[i] = inv; sx[i] = WW / 2 + q[i].x * FOCW * inv; sy[i] = WH / 2 - q[i].y * FOCW * inv; }
    poly2(sx, sy, iz, m, col);
}
static inline __attribute__((always_inline)) CV to_cam(V3 p) { float dx = p.x - camx, dy = p.y - camy, dz = p.z - camz; CV c = { dx * Rx + dz * Rz, dx * Ux + dy * Uy + dz * Uz, dx * Fx + dy * Fy + dz * Fz }; return c; }
static void poly3(const V3 *in, int n, u16 col) { CV c[10]; for (int i = 0; i < n && i < 10; i++) c[i] = to_cam(in[i]); poly_cam(c, n, col); }
static inline __attribute__((always_inline)) void quad3(V3 a, V3 b, V3 c, V3 d, u16 col) { V3 p[4] = { a, b, c, d }; poly3(p, 4, col); }
#endif /* !STORE_DS_GL */
static float dist3(float x, float y, float z) { float dx = x - camx, dy = y - camy, dz = z - camz; return f_sqrt(dx * dx + dy * dy + dz * dz); }
#ifndef STORE_DS_GL
/* ---------- cuboids with a limb pitch, a body pitch and a yaw (so a person is a handful of boxes) ----------
 * Fast path: the centre and the three half-axes are moved into camera space once; the corners are then just sums, only the visible
 * faces are shaded and drawn, and each corner is projected at most once. */
static const unsigned char BOXF[6][4] = { { 1, 3, 7, 5 }, { 0, 2, 6, 4 }, { 2, 3, 7, 6 }, { 0, 1, 5, 4 }, { 4, 5, 7, 6 }, { 0, 1, 3, 2 } };
static void cuboid(float ox, float oy, float oz, float yaw, float bpitch, float px, float py, float pz, float lpitch, float cx, float cy, float cz, float hx, float hy, float hz, int r, int g, int b)
{
    static float c_y = 1e9f, c_ys, c_yc, c_b = 1e9f, c_bs, c_bc, c_l = 1e9f, c_ls, c_lc;
    if (yaw != c_y) { c_y = yaw; c_ys = f_sin(yaw); c_yc = f_cos(yaw); } if (bpitch != c_b) { c_b = bpitch; c_bs = f_sin(bpitch); c_bc = f_cos(bpitch); }
    if (lpitch != c_l) { c_l = lpitch; if (lpitch == 0) { c_ls = 0; c_lc = 1; } else { c_ls = f_sin(lpitch); c_lc = f_cos(lpitch); } }
    float ls = c_ls, lc = c_lc, bs = c_bs, bc = c_bc, ys = c_ys, yc = c_yc;
    /* centre in world space: limb rotation about its pivot, then body pitch, then yaw */
    float x1 = cx, y1 = cy * lc - cz * ls + py, z1 = cy * ls + cz * lc + pz; x1 += px;
    float y2 = y1 * bc - z1 * bs, z2 = y1 * bs + z1 * bc;
    float wcx = ox + x1 * yc + z2 * ys, wcy = oy + y2, wcz = oz - x1 * ys + z2 * yc;
    float dx = wcx - camx, dy = wcy - camy, dz = wcz - camz;
    CV C = { dx * Rx + dz * Rz, dx * Ux + dy * Uy + dz * Uz, dx * Fx + dy * Fy + dz * Fz };
    if (C.z < -3.0f || C.z > 90.0f) return;
    { float R = hx + hy + hz, zl = C.z + R; /* PERF: bounding-sphere reject against the view cone before any axis/vertex work */
      if (C.x > zl * 0.70f + R || C.x < -(zl * 0.70f + R) || C.y > zl * 0.56f + R || C.y < -(zl * 0.56f + R)) return; }
    /* unit axes in world space (pitch angle = limb + body, then yaw) */
    float ts = ls * bc + lc * bs, tc = lc * bc - ls * bs;
    V3 ex = { yc, 0, -ys }, ey = { ts * ys, tc, ts * yc }, ez = { tc * ys, -ts, tc * yc };
    CV E[3]; V3 *ax3[3] = { &ex, &ey, &ez }; float hh[3] = { hx, hy, hz };
    for (int k = 0; k < 3; k++) { V3 *a = ax3[k]; E[k].x = a->x * Rx + a->z * Rz; E[k].y = a->x * Ux + a->y * Uy + a->z * Uz; E[k].z = a->x * Fx + a->y * Fy + a->z * Fz; }
    float s[3] = { -(C.x * E[0].x + C.y * E[0].y + C.z * E[0].z), -(C.x * E[1].x + C.y * E[1].y + C.z * E[1].z), -(C.x * E[2].x + C.y * E[2].y + C.z * E[2].z) };
    float lt[3] = { ex.x * 0.35f + ex.y * 0.8f + ex.z * 0.3f, ey.x * 0.35f + ey.y * 0.8f + ey.z * 0.3f, ez.x * 0.35f + ez.y * 0.8f + ez.z * 0.3f };
    CV V[8]; float psx[8], psy[8], piz[8]; int proj[8] = { 0 }, nearbad = 0;
    for (int i = 0; i < 8; i++)
    {
        float sx_ = (i & 1) ? hx : -hx, sy_ = (i & 2) ? hy : -hy, sz_ = (i & 4) ? hz : -hz;
        V[i].x = C.x + E[0].x * sx_ + E[1].x * sy_ + E[2].x * sz_; V[i].y = C.y + E[0].y * sx_ + E[1].y * sy_ + E[2].y * sz_; V[i].z = C.z + E[0].z * sx_ + E[1].z * sy_ + E[2].z * sz_;
        if (V[i].z < NEARZ) nearbad = 1;
    }
    for (int f = 0; f < 6; f++)
    {
        int ax = f >> 1, pos = !(f & 1); float sd = s[ax], h = hh[ax];
        if (pos ? !(sd > h) : !(sd < -h)) continue;
        float nd = pos ? lt[ax] : -lt[ax], ny = (ax == 1) ? (pos ? ey.y : -ey.y) : (ax == 0 ? (pos ? ex.y : -ex.y) : (pos ? ez.y : -ez.y));
        float k = LIGHT_AMB + 0.55f * (nd > 0 ? nd : 0) - (ny < -0.5f ? 0.25f : 0);
        u16 col = shade_col(r, g, b, k, C.z > 0 ? C.z : 0);
        const unsigned char *fi = BOXF[f];
        if (nearbad) { CV q[4] = { V[fi[0]], V[fi[1]], V[fi[2]], V[fi[3]] }; poly_cam(q, 4, col); continue; }
        float fx[4], fy[4], fz[4];
        for (int i = 0; i < 4; i++) { int v = fi[i]; if (!proj[v]) { float inv = 1.0f / V[v].z; piz[v] = inv; psx[v] = WW / 2 + V[v].x * FOCW * inv; psy[v] = WH / 2 - V[v].y * FOCW * inv; proj[v] = 1; } fx[i] = psx[v]; fy[i] = psy[v]; fz[i] = piz[v]; }
        poly2(fx, fy, fz, 4, col);
    }
}
/* axis aligned box, centre + half sizes (props, pickups, particles) */
static void abox(float x, float y, float z, float hx, float hy, float hz, int r, int g, int b)
{ cuboid(x, y, z, 0, 0, 0, 0, 0, 0, 0, 0, 0, hx, hy, hz, r, g, b); }

/* ---------- tapered shapes (people): a ring of points at each end ----------
 * Same joint transform as cuboid (a limb rotates about the pivot in px/py/pz, then the body pitch, then yaw) but
 * the two ends can have different radii and the cross-section can have 4, 6 or 8 sides. That is what turns a stack
 * of cubes into an operator: rounded tapering limbs, a V-shaped chest, a domed helmet. Only camera-facing faces are
 * drawn (outward normal vs the vector to the camera), so a 6-sided limb costs about what a box did. */
#define BM_LX (-0.40f)     /* light direction (world space), used for flat shading of each facet */
#define BM_LY 0.80f
#define BM_LZ 0.45f
typedef struct { float ox, oy, oz, yaw, bpitch, px, py, pz, lpitch, cx, cy, cz; } Xf;
static void xf_set(Xf *X, float ox, float oy, float oz, float yaw, float bpitch)
{ X->ox = ox; X->oy = oy; X->oz = oz; X->yaw = yaw; X->bpitch = bpitch; X->px = X->py = X->pz = 0; X->lpitch = 0; X->cx = X->cy = X->cz = 0; }
static inline __attribute__((always_inline)) V3 xf_pt(const Xf *X, float lx, float ly, float lz, float ls, float lc, float bs, float bc, float ys, float yc)
{
    float x1 = X->cx + lx, y1 = X->cy + ly, z1 = X->cz + lz;
    float y2 = y1 * lc - z1 * ls, z2 = y1 * ls + z1 * lc;
    x1 += X->px; y2 += X->py; z2 += X->pz;
    float y3 = y2 * bc - z2 * bs, z3 = y2 * bs + z2 * bc;
    return v3(X->ox + x1 * yc + z3 * ys, X->oy + y3, X->oz - x1 * ys + z3 * yc);
}
/* one flat-shaded face: skip it when it faces away, light it from BM_L* */
static void face_n(const V3 *p, int n, int r, int g, int b)
{
    float ux = p[1].x - p[0].x, uy = p[1].y - p[0].y, uz = p[1].z - p[0].z;
    float vx = p[2].x - p[0].x, vy = p[2].y - p[0].y, vz = p[2].z - p[0].z;
    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    float cx_ = 0, cy_ = 0, cz_ = 0; for (int i = 0; i < n; i++) { cx_ += p[i].x; cy_ += p[i].y; cz_ += p[i].z; }
    float iv = 1.0f / (float)n; cx_ *= iv; cy_ *= iv; cz_ *= iv;
    if (nx * (cx_ - camx) + ny * (cy_ - camy) + nz * (cz_ - camz) >= 0) return;      /* back face */
    float nl = f_sqrt(nx * nx + ny * ny + nz * nz); if (nl < 0.0001f) return;
    float lit = (nx * BM_LX + ny * BM_LY + nz * BM_LZ) / nl;
    float k = LIGHT_AMB + 0.12f + 0.5f * (lit > 0 ? lit : 0) - (ny < -0.4f ? 0.12f : 0);   /* people read a touch brighter than props */
    CV q[10]; int m = n > 10 ? 10 : n;
    for (int i = 0; i < m; i++) q[i] = to_cam(p[i]);
    poly_cam(q, m, shade_col(r, g, b, k, dist3(cx_, cy_, cz_)));
}
static void shape(const Xf *X, int sides, float rot, int caps, float hy, float rx0, float rz0, float rx1, float rz1, int r, int g, int b)
{
    if (sides < 3) sides = 3; if (sides > 8) sides = 8;
    float ys = f_sin(X->yaw), yc = f_cos(X->yaw), bs = f_sin(X->bpitch), bc = f_cos(X->bpitch), ls = f_sin(X->lpitch), lc = f_cos(X->lpitch);
    V3 bot[8], top[8]; float st = 6.2831853f / (float)sides;
    for (int i = 0; i < sides; i++)
    {
        float a = rot + i * st, ca = f_cos(a), sa = f_sin(a);
        bot[i] = xf_pt(X, ca * rx0, -hy, sa * rz0, ls, lc, bs, bc, ys, yc);
        top[i] = xf_pt(X, ca * rx1, hy, sa * rz1, ls, lc, bs, bc, ys, yc);
    }
    for (int i = 0; i < sides; i++)
    {
        int j = i + 1 == sides ? 0 : i + 1; V3 q[4] = { bot[i], bot[j], top[j], top[i] };
        int jt = 9 + (i % 3);           /* slight facet variation so a round limb reads as round */
        face_n(q, 4, r * jt / 10, g * jt / 10, b * jt / 10);
    }
    if (caps)   /* PERF: limb ends are usually hidden by the body, so prisms skip the two caps */
    {
        V3 cb[8]; for (int i = 0; i < sides; i++) cb[i] = bot[sides - 1 - i];
        face_n(cb, sides, r, g, b);
        face_n(top, sides, r, g, b);
    }
}
/* tapered box (4 flat sides, different half-sizes at the two ends): torso, chest, helmet, boots, pouches */
static void tbox(const Xf *X, float hy, float bx, float bz, float tx, float tz, int r, int g, int b)
{ shape(X, 4, 0.7853982f, 1, hy, bx * 1.4142136f, bz * 1.4142136f, tx * 1.4142136f, tz * 1.4142136f, r, g, b); }
/* 6-sided tapered prism: arms, thighs, shins, necks. Reads as a rounded limb instead of a Minecraft block */
static void tprism(const Xf *X, float hy, float bx, float bz, float tx, float tz, int r, int g, int b)
{ shape(X, 6, 0.5235988f, 0, hy, bx, bz, tx, tz, r, g, b); }
#endif /* !STORE_DS_GL */
/* ---------- 2D drawing into the framebuffer ---------- */
#include "font_bin.h"
static void put(int x, int y, u16 c) { if ((unsigned)x < SW && (unsigned)y < SH) fb[y * SW + x] = TOPIX(c); }
static void rect(int x, int y, int w, int h, u16 c0)
{
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > SW ? SW : x + w, y1 = y + h > SH ? SH : y + h; if (x0 >= x1 || y0 >= y1) return;
    pix_t c = TOPIX(c0); u32 c2 = (u32)c | ((u32)c << 16);
    for (int j = y0; j < y1; j++) { pix_t *d = fb + j * SW; int i = x0; if (i & 1) d[i++] = c; for (; i + 1 < x1; i += 2) *(u32 *)(d + i) = c2; if (i < x1) d[i] = c; }
}
static void dimrect(int x, int y, int w, int h)    /* quarter brightness */
{
#ifdef BM_FB32
    int x0 = x < 0 ? 0 : x, x1 = x + w > SW ? SW : x + w, y0 = y < 0 ? 0 : y, y1 = y + h > SH ? SH : y + h;
    for (int j = y0; j < y1; j++) { u32 *p = fb + j * SW; for (int i = x0; i < x1; i++) p[i] = ((p[i] >> 2) & 0x3F3F3F00u) | 0xFFu; }
#else
    int x0 = x < 0 ? 0 : x, x1 = x + w > SW ? SW : x + w; x0 &= ~1; x1 = (x1 + 1) & ~1; if (x1 > SW) x1 = SW; int y0 = y < 0 ? 0 : y, y1 = y + h > SH ? SH : y + h;
    for (int j = y0; j < y1; j++) { u32 *p = (u32 *)(fb + j * SW + x0); for (int i = 0; i < (x1 - x0) / 2; i++) p[i] = ((p[i] >> 2) & (DIM4_MASK * 0x10001u)) | DIM4_ALPHA; }
#endif
}
static void txt(int x, int y, const char *s, u16 c0, int sc)
{
    pix_t c = TOPIX(c0), oc = TOPIX(RGB15(1, 1, 3)); u16 pcs = c0, pos = RGB15(1, 1, 3); (void)pcs; (void)pos;
    for (; *s; s++, x += 8 * sc)
    {
        int ch = (unsigned char)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue;
        const unsigned char *g = font_bin + (ch - 32) * 64;
        if (sc == 1 && x >= 0 && x + 8 <= SW && y >= 0 && y + 8 <= SH)
        { pix_t *d = fb + y * SW + x; for (int j = 0; j < 8; j++, d += SW, g += 8) { if (g[0]) d[0] = g[0] == 255 ? c : oc; if (g[1]) d[1] = g[1] == 255 ? c : oc; if (g[2]) d[2] = g[2] == 255 ? c : oc; if (g[3]) d[3] = g[3] == 255 ? c : oc; if (g[4]) d[4] = g[4] == 255 ? c : oc; if (g[5]) d[5] = g[5] == 255 ? c : oc; if (g[6]) d[6] = g[6] == 255 ? c : oc; if (g[7]) d[7] = g[7] == 255 ? c : oc; } continue; }
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) { int gv = g[j * 8 + i]; if (!gv) continue; pix_t pc = gv == 255 ? c : oc; for (int a = 0; a < sc; a++) for (int b = 0; b < sc; b++) { int px = x + i * sc + a, py = y + j * sc + b; if ((unsigned)px < SW && (unsigned)py < SH) fb[py * SW + px] = pc; } }
    }
}
static void txt_c(int cx, int y, const char *s, u16 c, int sc) { txt(cx - (int)strlen(s) * 4 * sc, y, s, c, sc); }
static char *itoa_(int v, char *buf) { char t[12]; int n = 0, neg = v < 0; if (neg) v = -v; do { t[n++] = '0' + v % 10; v /= 10; } while (v); char *p = buf; if (neg) *p++ = '-'; while (n) *p++ = t[--n]; *p = 0; return buf; }
static void line2(int x0, int y0, int x1, int y1, u16 c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx - dy;
    for (int n = 0; n < 400; n++) { put(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 > -dy) { e -= dy; x0 += sx; } if (e2 < dx) { e += dx; y0 += sy; } }
}
/* filled polygon in screen pixels (the HUD hands: gloves, sleeves and boots are octagons and tapered quads).
 * Convex shapes only, scanline from the top of the shape to the bottom, so it costs a few adds a row. */
static void fillpoly2(const int *xs, const int *ys, int n, u16 c0)
{
    pix_t c = TOPIX(c0);
    int y0 = ys[0], y1 = ys[0];
    for (int i = 1; i < n; i++) { if (ys[i] < y0) y0 = ys[i]; if (ys[i] > y1) y1 = ys[i]; }
    if (y0 < 0) y0 = 0; if (y1 >= SH) y1 = SH - 1;
    for (int y = y0; y <= y1; y++)
    {
        int lo = 0x7FFF, hi = -0x7FFF;
        for (int i = 0; i < n; i++)
        {
            int j = i + 1 == n ? 0 : i + 1, ya = ys[i], yb = ys[j];
            if (ya == yb) continue;
            if (y < (ya < yb ? ya : yb) || y > (ya > yb ? ya : yb)) continue;
            int x = xs[i] + (int)(((long)(xs[j] - xs[i]) * (y - ya)) / (yb - ya));
            if (x < lo) lo = x; if (x > hi) hi = x;
        }
        if (hi < lo) continue;
        if (lo < 0) lo = 0; if (hi >= SW) hi = SW - 1;
        pix_t *d = fb + y * SW;
        for (int x = lo; x <= hi; x++) d[x] = c;
    }
}
#endif
