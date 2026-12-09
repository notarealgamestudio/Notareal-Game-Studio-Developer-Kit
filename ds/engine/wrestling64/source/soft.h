/* Software rasteriser shared by the N64 front end and the host figure-sheet test (ds/tests/fig_sheet.c): a 320x240
 * 15-bit framebuffer, a pinhole camera, a clipped flat-shaded polygon filler and the oriented box/segment helpers. */
#ifndef SOFT_H
#define SOFT_H
#include <math.h>
#include <string.h>
#include <stdint.h>
#ifndef WR64_H
typedef uint16_t u16;
typedef uint32_t u32;
#endif
#define SWMAX 320
#define SHMAX 240
#ifndef SOFT_DYN                 /* Cruise 64 renders its scene at half size and defines SW/SH/FOC/fb itself */
#define SW 320
#define SH 240
#define FOC 255.0f
static u16 fb[SWMAX * SHMAX] __attribute__((aligned(16)));
#endif
#define NEARZ 0.18f

static const u16 C_BLACK = 0x0001, C_WHITE = 0x7fff;
static u16 rgb(int r, int g, int b) { return (u16)((r & 31) | ((g & 31) << 5) | ((b & 31) << 10) | 0x8000); }
static u16 shade(u16 c, int f) {
    int r = ((c & 31) * f) >> 5, g = (((c >> 5) & 31) * f) >> 5, b = (((c >> 10) & 31) * f) >> 5;
    return rgb(r, g, b);
}
typedef struct __attribute__((aligned(8))) { float x, y, z, w_; } V3;   /* 16 bytes, 8-aligned: a 12-byte float triple passed by value was moved with ldl/ldr/lwu, which the RG DS Plus core's ARM recompiler mistranslates (it crashed Bmac, Get Away Drivers, Richmond 64) */
/* depth buffer (1/z, bigger = nearer) used only while the wrestlers are drawn, so limbs and torsos overlap correctly without a painter's sort */
static uint32_t zbuf[SWMAX * SHMAX]; static int zmode;
static int zy0 = SHMAX, zy1 = -1;   /* rows the depth buffer has been written on since the last clear */
static void zclear(void) { if (zy1 >= zy0) memset(zbuf + zy0 * SW, 0, (size_t)(zy1 - zy0 + 1) * SW * sizeof zbuf[0]); zy0 = SHMAX; zy1 = -1; }
/* floorf/ceilf are library calls (~80 cycles each on the VR4300); these are a convert and a compare */
static inline int ifloor(float x) { int i = (int)x; return i - (x < (float)i); }
static inline int iceil(float x) { int i = (int)x; return i + (x > (float)i); }
static float camx, camy, camz, cyaw, cpit;
static float Rx, Ry, Rz, Ux, Uy, Uz, Fx, Fy, Fz;
static void camera_basis(void) {
    float cy = cosf(cyaw), sy = sinf(cyaw), cp = cosf(cpit), sp = sinf(cpit);
    Fx = sy * cp; Fy = sp; Fz = -cy * cp;
    Rx = cy; Ry = 0; Rz = sy;
    Ux = -sy * sp; Uy = cp; Uz = cy * sp;
}
static inline __attribute__((always_inline)) int project(V3 p, int *sx, int *sy, float *z) {
    float dx = p.x - camx, dy = p.y - camy, dz = p.z - camz;
    float x = dx * Rx + dy * Ry + dz * Rz;
    float y = dx * Ux + dy * Uy + dz * Uz;
    float zz = dx * Fx + dy * Fy + dz * Fz;
    if (zz < NEARZ) return 0;
    *sx = SW / 2 + (int)(x * FOC / zz);
    *sy = SH / 2 - (int)(y * FOC / zz);
    *z = zz; return 1;
}
static void fill_poly_raw(V3 *p, int n, u16 col) {
    V3 q[26]; int m = 0;
    for (int i = 0; i < n; i++) {
        V3 a = p[i], b = p[(i + 1) % n];
        float az = (a.x - camx) * Fx + (a.y - camy) * Fy + (a.z - camz) * Fz;
        float bz = (b.x - camx) * Fx + (b.y - camy) * Fy + (b.z - camz) * Fz;
        int ina = az >= NEARZ, inb = bz >= NEARZ;
        if (ina) q[m++] = a;
        if (ina != inb) {
            float t = (NEARZ - az) / (bz - az);
            q[m].x = a.x + (b.x - a.x) * t; q[m].y = a.y + (b.y - a.y) * t; q[m].z = a.z + (b.z - a.z) * t; m++;
        }
    }
    if (m < 3) return;
    int xs[26], ys[26]; float zz;
    for (int i = 0; i < m; i++) if (!project(q[i], &xs[i], &ys[i], &zz)) return;
    int miny = 9999, maxy = -9999;
    for (int i = 0; i < m; i++) { if (ys[i] < miny) miny = ys[i]; if (ys[i] > maxy) maxy = ys[i]; }
    if (maxy < 0 || miny >= SH) return;
    if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    static int lo[SHMAX], hi[SHMAX];
    for (int y = miny; y <= maxy; y++) { lo[y] = 9999; hi[y] = -9999; }
    for (int i = 0; i < m; i++) {
        int a = xs[i], b = ys[i], c = xs[(i + 1) % m], d = ys[(i + 1) % m];
        if (b == d) { if (b >= miny && b <= maxy) { if (a < lo[b]) lo[b] = a; if (c > hi[b]) hi[b] = c; } continue; }
        if (b > d) { int t = a; a = c; c = t; t = b; b = d; d = t; }
        int slope = ((c - a) << 8) / (d - b), xx = (a << 8) + 128, ys0 = b < miny ? miny : b, ys1 = d > maxy ? maxy : d;
        xx += slope * (ys0 - b);
        for (int y = ys0; y <= ys1; y++, xx += slope) {
            int x = xx >> 8; if (x < lo[y]) lo[y] = x; if (x > hi[y]) hi[y] = x;
        }
    }
    for (int y = miny; y <= maxy; y++) {
        int a = lo[y], b = hi[y]; if (a > b) continue; if (a < 0) a = 0; if (b >= SW) b = SW - 1;
        u16 *row = fb + y * SW;
        for (int x = a; x <= b; x++) row[x] = col;
    }
}
/* A textured convex polygon: p[i] world positions with uv[i] = {u, v} (u wraps) into a tw x th RGB555 texture (0 = clear),
 * lit[i] (0..31) the light at each vertex.  Clipped to the near plane carrying u/v/lit, then filled with perspective-correct
 * interpolation (u/z, v/z, 1/z) and Gouraud light. */
static void fill_poly_tex_raw(const V3 *p, const float (*uv)[2], const int *lit, int n, const u16 *tex, int tw, int th) {
    float q[26][6]; int m = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n; V3 a = p[i], b = p[j];
        float az = (a.x - camx) * Fx + (a.y - camy) * Fy + (a.z - camz) * Fz, bz = (b.x - camx) * Fx + (b.y - camy) * Fy + (b.z - camz) * Fz;
        int ina = az >= NEARZ, inb = bz >= NEARZ;
        if (ina) { q[m][0] = a.x; q[m][1] = a.y; q[m][2] = a.z; q[m][3] = uv[i][0]; q[m][4] = uv[i][1]; q[m][5] = (float)lit[i]; m++; }
        if (ina != inb && m < 25) { float t = (NEARZ - az) / (bz - az);
            q[m][0] = a.x + (b.x - a.x) * t; q[m][1] = a.y + (b.y - a.y) * t; q[m][2] = a.z + (b.z - a.z) * t; q[m][3] = uv[i][0] + (uv[j][0] - uv[i][0]) * t; q[m][4] = uv[i][1] + (uv[j][1] - uv[i][1]) * t; q[m][5] = lit[i] + (lit[j] - lit[i]) * t; m++; }
    }
    if (m < 3) return;
    float sx[26], sy[26], iz[26], uz[26], vz[26], lz[26];
    for (int i = 0; i < m; i++) {
        float dx = q[i][0] - camx, dy = q[i][1] - camy, dz = q[i][2] - camz;
        float x = dx * Rx + dy * Ry + dz * Rz, y = dx * Ux + dy * Uy + dz * Uz, z = dx * Fx + dy * Fy + dz * Fz;
        sx[i] = SW / 2 + x * FOC / z; sy[i] = SH / 2 - y * FOC / z; iz[i] = 1.0f / z; uz[i] = q[i][3] * iz[i]; vz[i] = q[i][4] * iz[i]; lz[i] = q[i][5];
    }
    float fy0 = 1e9f, fy1 = -1e9f; for (int i = 0; i < m; i++) { if (sy[i] < fy0) fy0 = sy[i]; if (sy[i] > fy1) fy1 = sy[i]; }
    int miny = iceil(fy0), maxy = ifloor(fy1); if (maxy < 0 || miny >= SH) return; if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    if (zmode) { if (miny < zy0) zy0 = miny; if (maxy > zy1) zy1 = maxy; }
    for (int y = miny; y <= maxy; y++) {
        float yc = y + 0.5f, xl = 1e9f, xr = -1e9f, al[4] = { 0, 0, 0, 0 }, ar[4] = { 0, 0, 0, 0 };
        for (int i = 0; i < m; i++) {
            int j = (i + 1) % m; float y0 = sy[i], y1 = sy[j]; if ((y0 <= yc && y1 > yc) || (y1 <= yc && y0 > yc)) {
                float t = (yc - y0) / (y1 - y0), xx = sx[i] + (sx[j] - sx[i]) * t, a0 = iz[i] + (iz[j] - iz[i]) * t, a1 = uz[i] + (uz[j] - uz[i]) * t, a2 = vz[i] + (vz[j] - vz[i]) * t, a3 = lz[i] + (lz[j] - lz[i]) * t;
                if (xx < xl) { xl = xx; al[0] = a0; al[1] = a1; al[2] = a2; al[3] = a3; } if (xx > xr) { xr = xx; ar[0] = a0; ar[1] = a1; ar[2] = a2; ar[3] = a3; }
            }
        }
        if (xr < xl) continue; int xa = iceil(xl - 0.5f), xb = ifloor(xr - 0.5f); if (xa < 0) xa = 0; if (xb >= SW) xb = SW - 1;
        float span = xr - xl; if (span < 0.001f) span = 0.001f; u16 *row = fb + y * SW;
        {   /* perspective-correct every 8 pixels (2 divides), then pure integer stepping: no per-pixel divide, float->int or modulo */
            float dt = 1.0f / span, t0 = (xa + 0.5f - xl) * dt;
            float i0a = al[0] + (ar[0] - al[0]) * t0, ua = al[1] + (ar[1] - al[1]) * t0, va = al[2] + (ar[2] - al[2]) * t0;
            float di = (ar[0] - al[0]) * dt, du = (ar[1] - al[1]) * dt, dv = (ar[2] - al[2]) * dt;
            int lf = (int)((al[3] + (ar[3] - al[3]) * t0) * 256.0f), dlf = (int)((ar[3] - al[3]) * dt * 256.0f);
            const int TWF = tw << 16; const float TW16 = (float)tw * 65536.0f, TH16 = (float)th * 65536.0f;
            float rz = 1.0f / i0a, uA = ua * rz, vA = va * rz;
            const float ZS = 16777216.0f * 16.0f; int dzf = (int)(di * ZS);
            for (int x = xa; x <= xb; ) {
                int xe = x + 8; if (xe > xb + 1) xe = xb + 1; int cnt = xe - x;
                float ie = i0a + di * cnt, ue = ua + du * cnt, ve = va + dv * cnt, rze = 1.0f / ie, uB = ue * rze, vB = ve * rze, icnt = 1.0f / (float)cnt;
                float uw = uA - (float)(int)uA; if (uw < 0) uw += 1.0f;
                int fu = (int)(uw * TW16), fv = (int)(vA * TH16), sfu = (int)((uB - uA) * icnt * TW16), sfv = (int)((vB - vA) * icnt * TH16);
                uint32_t zf = (uint32_t)(i0a * ZS);
                if (fu >= TWF) fu -= TWF; if (fu < 0) fu += TWF;
                /* Unlit fill (every vertex at full light): the texture is already the colour to show, so the
                 * per-pixel light multiply disappears. The arena, crowd and ring textures are pre-shaded for
                 * their light and go through here; the wrestlers' own shading is not affected. */
                if (!zmode && dlf == 0 && (lf >> 8) >= 32) {
                    for (; x < xe; x++, fu += sfu, fv += sfv) {
                        if (fu >= TWF) fu -= TWF; else if (fu < 0) fu += TWF;
                        int ty = fv >> 16; if (ty < 0) ty = 0; else if (ty >= th) ty = th - 1;
                        u16 c = tex[ty * tw + (fu >> 16)]; if (c) row[x] = (u16)(c | 0x8000);
                    }
                } else if (zmode) {
                    for (; x < xe; x++, fu += sfu, fv += sfv, lf += dlf, zf += dzf) {
                        if (fu >= TWF) fu -= TWF; else if (fu < 0) fu += TWF;
                        int ty = fv >> 16; if (ty < 0) ty = 0; else if (ty >= th) ty = th - 1;
                        u16 c = tex[ty * tw + (fu >> 16)]; if (!c) continue;
                        uint32_t *zp = zbuf + y * SW + x; uint32_t zo = *zp; if (zf < zo - (zo >> 8)) continue; *zp = zf;
                        int lt = lf >> 8; if (lt < 0) lt = 0; else if (lt > 31) lt = 31;
                        u32 rb = ((c & 0x7C1Fu) * lt >> 5) & 0x7C1Fu, g = ((c & 0x03E0u) * lt >> 5) & 0x03E0u; row[x] = (u16)(0x8000u | rb | g);
                    }
                } else {
                    for (; x < xe; x++, fu += sfu, fv += sfv, lf += dlf) {
                        if (fu >= TWF) fu -= TWF; else if (fu < 0) fu += TWF;
                        int ty = fv >> 16; if (ty < 0) ty = 0; else if (ty >= th) ty = th - 1;
                        u16 c = tex[ty * tw + (fu >> 16)]; if (!c) continue;
                        int lt = lf >> 8; if (lt < 0) lt = 0; else if (lt > 31) lt = 31;
                        u32 rb = ((c & 0x7C1Fu) * lt >> 5) & 0x7C1Fu, g = ((c & 0x03E0u) * lt >> 5) & 0x03E0u; row[x] = (u16)(0x8000u | rb | g);
                    }
                }
                i0a = ie; ua = ue; va = ve; uA = uB; vA = vB;
            }
        }
    }
}
/* A smooth-shaded convex polygon: lit[i] (0..31) at each vertex is interpolated across it, so rounded limbs shade smoothly instead of in flat facets. */
static void fill_poly_gouraud_raw(const V3 *p, const int *lit, int n, u16 col) {
    float q[26][4]; int m = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n; V3 a = p[i], b = p[j];
        float az = (a.x - camx) * Fx + (a.y - camy) * Fy + (a.z - camz) * Fz, bz = (b.x - camx) * Fx + (b.y - camy) * Fy + (b.z - camz) * Fz;
        int ina = az >= NEARZ, inb = bz >= NEARZ;
        if (ina) { q[m][0] = a.x; q[m][1] = a.y; q[m][2] = a.z; q[m][3] = (float)lit[i]; m++; }
        if (ina != inb && m < 25) { float t = (NEARZ - az) / (bz - az); q[m][0] = a.x + (b.x - a.x) * t; q[m][1] = a.y + (b.y - a.y) * t; q[m][2] = a.z + (b.z - a.z) * t; q[m][3] = lit[i] + (lit[j] - lit[i]) * t; m++; }
    }
    if (m < 3) return;
    float sx[26], sy[26], sl[26], siz[26];
    for (int i = 0; i < m; i++) {
        float dx = q[i][0] - camx, dy = q[i][1] - camy, dz = q[i][2] - camz;
        float x = dx * Rx + dy * Ry + dz * Rz, y = dx * Ux + dy * Uy + dz * Uz, z = dx * Fx + dy * Fy + dz * Fz;
        sx[i] = SW / 2 + x * FOC / z; sy[i] = SH / 2 - y * FOC / z; sl[i] = q[i][3]; siz[i] = 1.0f / z;
    }
    float fy0 = 1e9f, fy1 = -1e9f; for (int i = 0; i < m; i++) { if (sy[i] < fy0) fy0 = sy[i]; if (sy[i] > fy1) fy1 = sy[i]; }
    int miny = iceil(fy0), maxy = ifloor(fy1); if (maxy < 0 || miny >= SH) return; if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    if (zmode) { if (miny < zy0) zy0 = miny; if (maxy > zy1) zy1 = maxy; }
    for (int y = miny; y <= maxy; y++) {
        float yc = y + 0.5f, xl = 1e9f, xr = -1e9f, ll = 0, lr = 0, zl = 0, zr = 0;
        for (int i = 0; i < m; i++) { int j = (i + 1) % m; float y0 = sy[i], y1 = sy[j];
            if ((y0 <= yc && y1 > yc) || (y1 <= yc && y0 > yc)) { float t = (yc - y0) / (y1 - y0), xx = sx[i] + (sx[j] - sx[i]) * t, l = sl[i] + (sl[j] - sl[i]) * t, iz = siz[i] + (siz[j] - siz[i]) * t;
                if (xx < xl) { xl = xx; ll = l; zl = iz; } if (xx > xr) { xr = xx; lr = l; zr = iz; } } }
        if (xr < xl) continue; int xa = iceil(xl - 0.5f), xb = ifloor(xr - 0.5f); if (xa < 0) xa = 0; if (xb >= SW) xb = SW - 1;
        float span = xr - xl; if (span < 0.001f) span = 0.001f; u16 *row = fb + y * SW;
        { float dt = 1.0f / span, t = (xa + 0.5f - xl) * dt; int lf = (int)((ll + (lr - ll) * t) * 256.0f), dlf = (int)((lr - ll) * dt * 256.0f);
          const float ZS = 16777216.0f * 16.0f; uint32_t zf = (uint32_t)((zl + (zr - zl) * t) * ZS); int dzf = (int)((zr - zl) * dt * ZS);
          uint32_t *zr0 = zbuf + y * SW;
          for (int x = xa; x <= xb; x++, lf += dlf, zf += dzf) {
            if (zmode) { uint32_t zo = zr0[x]; if (zf < zo - (zo >> 8)) continue; zr0[x] = zf; }
            int li = lf >> 8; if (li < 0) li = 0; else if (li > 32) li = 32;
            u32 rb = ((col & 0x7C1Fu) * li >> 5) & 0x7C1Fu, g = ((col & 0x03E0u) * li >> 5) & 0x03E0u; row[x] = (u16)(0x8000u | rb | g); } }
    }
}
static void fill_poly(V3 *p, int n, u16 col) { fill_poly_raw(p, n, col); }
static void fill_poly_tex(const V3 *p, const float (*uv)[2], const int *lit, int n, const u16 *tex, int tw, int th) { fill_poly_tex_raw(p, uv, lit, n, tex, tw, th); }
static void fill_poly_gouraud(const V3 *p, const int *lit, int n, u16 col) { fill_poly_gouraud_raw(p, lit, n, col); }
static void obox(float cx, float cy, float cz, float hx, float hy, float hz, float yaw, float tilt, u16 col) {
    V3 v[8]; float cyw = cosf(yaw), syw = sinf(yaw), ct = cosf(tilt), st = sinf(tilt);
    for (int i = 0; i < 8; i++) {
        float x = (i & 1) ? hx : -hx, y = (i & 4) ? hy : -hy, z = (i & 2) ? hz : -hz;
        float yy = y * ct - z * st, zz = y * st + z * ct;
        float xx = x * cyw + zz * syw, z2 = -x * syw + zz * cyw;
        v[i].x = cx + xx; v[i].y = cy + yy; v[i].z = cz + z2;
    }
    static const int F[6][4] = { { 4, 5, 7, 6 }, { 0, 2, 3, 1 }, { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 6, 7, 3 }, { 0, 1, 5, 4 } };
    static const int L[6] = { 30, 18, 26, 22, 16, 28 };
    float mx = cx - camx, my = cy - camy, mz = cz - camz;   /* box centre relative to the eye */
    for (int f = 0; f < 6; f++) {
        V3 q[4]; for (int k = 0; k < 4; k++) q[k] = v[F[f][k]];
        /* back-face cull: a face of a convex box that points away from the eye is always hidden behind the near faces */
        float e1x = q[1].x - q[0].x, e1y = q[1].y - q[0].y, e1z = q[1].z - q[0].z, e2x = q[3].x - q[0].x, e2y = q[3].y - q[0].y, e2z = q[3].z - q[0].z;
        float nx = e1y * e2z - e1z * e2y, ny = e1z * e2x - e1x * e2z, nz = e1x * e2y - e1y * e2x;
        float fcx = (q[0].x + q[2].x) * .5f - cx, fcy = (q[0].y + q[2].y) * .5f - cy, fcz = (q[0].z + q[2].z) * .5f - cz;   /* outward direction */
        if (nx * fcx + ny * fcy + nz * fcz < 0) { nx = -nx; ny = -ny; nz = -nz; }
        /* eye relative to the face centre: (cam - face) = -(mx..) - fc */
        if (nx * (-mx - fcx) + ny * (-my - fcy) + nz * (-mz - fcz) <= 0) continue;
        fill_poly(q, 4, shade(col, L[f]));
    }
}
static void seg(float x0, float y0, float z0, float x1, float y1, float z1, float th, u16 col) {
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
    float len = sqrtf(dx * dx + dy * dy + dz * dz); if (len < 0.01f) return;
    float yaw = atan2f(dx, -dz), tilt = atan2f(dy, sqrtf(dx * dx + dz * dz));
    obox((x0 + x1) * .5f, (y0 + y1) * .5f, (z0 + z1) * .5f, th, len * .5f, th, yaw, tilt, col);
}

#endif
