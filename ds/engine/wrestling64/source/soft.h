/* Software rasteriser shared by the N64 front end and the host figure-sheet test (ds/tests/fig_sheet.c): a 320x240
 * 15-bit framebuffer, a pinhole camera, a clipped flat-shaded polygon filler and the oriented box/segment helpers. */
#ifndef SOFT_H
#define SOFT_H
#include <math.h>
#include <string.h>
#include <stdint.h>
#ifndef WR64_H
typedef uint16_t u16;
#endif
#define SW 320
#define SH 240
#define FOC 255.0f
#define NEARZ 0.18f

static u16 fb[SW * SH] __attribute__((aligned(16)));
static const u16 C_BLACK = 0x0001, C_WHITE = 0x7fff;
static u16 rgb(int r, int g, int b) { return (u16)((r & 31) | ((g & 31) << 5) | ((b & 31) << 10) | 0x8000); }
static u16 shade(u16 c, int f) {
    int r = ((c & 31) * f) >> 5, g = (((c >> 5) & 31) * f) >> 5, b = (((c >> 10) & 31) * f) >> 5;
    return rgb(r, g, b);
}
typedef struct { float x, y, z; } V3;
/* depth buffer (1/z, bigger = nearer) used only while the wrestlers are drawn, so limbs and torsos overlap correctly without a painter's sort */
static float zbuf[SW * SH]; static int zmode;
static void zclear(void) { memset(zbuf, 0, sizeof zbuf); }
static float camx, camy, camz, cyaw, cpit;
static float Rx, Ry, Rz, Ux, Uy, Uz, Fx, Fy, Fz;
static void camera_basis(void) {
    float cy = cosf(cyaw), sy = sinf(cyaw), cp = cosf(cpit), sp = sinf(cpit);
    Fx = sy * cp; Fy = sp; Fz = -cy * cp;
    Rx = cy; Ry = 0; Rz = sy;
    Ux = -sy * sp; Uy = cp; Uz = cy * sp;
}
static int project(V3 p, int *sx, int *sy, float *z) {
    float dx = p.x - camx, dy = p.y - camy, dz = p.z - camz;
    float x = dx * Rx + dy * Ry + dz * Rz;
    float y = dx * Ux + dy * Uy + dz * Uz;
    float zz = dx * Fx + dy * Fy + dz * Fz;
    if (zz < NEARZ) return 0;
    *sx = SW / 2 + (int)(x * FOC / zz);
    *sy = SH / 2 - (int)(y * FOC / zz);
    *z = zz; return 1;
}
static void fill_poly(V3 *p, int n, u16 col) {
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
    static int lo[SH], hi[SH];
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
        u16 *row = fb + y * SW; for (int x = a; x <= b; x++) row[x] = col;
    }
}
/* A textured convex polygon: p[i] world positions with uv[i] = {u, v} (u wraps) into a tw x th RGB555 texture (0 = clear),
 * lit[i] (0..31) the light at each vertex.  Clipped to the near plane carrying u/v/lit, then filled with perspective-correct
 * interpolation (u/z, v/z, 1/z) and Gouraud light. */
static void fill_poly_tex(const V3 *p, const float (*uv)[2], const int *lit, int n, const u16 *tex, int tw, int th) {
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
    int miny = (int)ceilf(fy0), maxy = (int)floorf(fy1); if (maxy < 0 || miny >= SH) return; if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    for (int y = miny; y <= maxy; y++) {
        float yc = y + 0.5f, xl = 1e9f, xr = -1e9f, al[4] = { 0, 0, 0, 0 }, ar[4] = { 0, 0, 0, 0 };
        for (int i = 0; i < m; i++) {
            int j = (i + 1) % m; float y0 = sy[i], y1 = sy[j]; if ((y0 <= yc && y1 > yc) || (y1 <= yc && y0 > yc)) {
                float t = (yc - y0) / (y1 - y0), xx = sx[i] + (sx[j] - sx[i]) * t, a0 = iz[i] + (iz[j] - iz[i]) * t, a1 = uz[i] + (uz[j] - uz[i]) * t, a2 = vz[i] + (vz[j] - vz[i]) * t, a3 = lz[i] + (lz[j] - lz[i]) * t;
                if (xx < xl) { xl = xx; al[0] = a0; al[1] = a1; al[2] = a2; al[3] = a3; } if (xx > xr) { xr = xx; ar[0] = a0; ar[1] = a1; ar[2] = a2; ar[3] = a3; }
            }
        }
        if (xr < xl) continue; int xa = (int)ceilf(xl - 0.5f), xb = (int)floorf(xr - 0.5f); if (xa < 0) xa = 0; if (xb >= SW) xb = SW - 1;
        float span = xr - xl; if (span < 0.001f) span = 0.001f; u16 *row = fb + y * SW;
        for (int x = xa; x <= xb; x++) {
            float t = (x + 0.5f - xl) / span, i0 = al[0] + (ar[0] - al[0]) * t, u = (al[1] + (ar[1] - al[1]) * t) / i0, v = (al[2] + (ar[2] - al[2]) * t) / i0; int lt = (int)(al[3] + (ar[3] - al[3]) * t);
            int tx = (int)floorf(u * tw) % tw, ty = (int)floorf(v * th); if (tx < 0) tx += tw; if (ty < 0) ty = 0; if (ty >= th) ty = th - 1;
            u16 c = tex[ty * tw + tx]; if (c) { if (zmode) { int zi = y * SW + x; if (i0 < zbuf[zi] * 0.997f) continue; zbuf[zi] = i0; } if (lt < 0) lt = 0; if (lt > 31) lt = 31; row[x] = shade(c, lt); }
        }
    }
}
/* A smooth-shaded convex polygon: lit[i] (0..31) at each vertex is interpolated across it, so rounded limbs shade smoothly instead of in flat facets. */
static void fill_poly_gouraud(const V3 *p, const int *lit, int n, u16 col) {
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
    int miny = (int)ceilf(fy0), maxy = (int)floorf(fy1); if (maxy < 0 || miny >= SH) return; if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    for (int y = miny; y <= maxy; y++) {
        float yc = y + 0.5f, xl = 1e9f, xr = -1e9f, ll = 0, lr = 0, zl = 0, zr = 0;
        for (int i = 0; i < m; i++) { int j = (i + 1) % m; float y0 = sy[i], y1 = sy[j];
            if ((y0 <= yc && y1 > yc) || (y1 <= yc && y0 > yc)) { float t = (yc - y0) / (y1 - y0), xx = sx[i] + (sx[j] - sx[i]) * t, l = sl[i] + (sl[j] - sl[i]) * t, iz = siz[i] + (siz[j] - siz[i]) * t;
                if (xx < xl) { xl = xx; ll = l; zl = iz; } if (xx > xr) { xr = xx; lr = l; zr = iz; } } }
        if (xr < xl) continue; int xa = (int)ceilf(xl - 0.5f), xb = (int)floorf(xr - 0.5f); if (xa < 0) xa = 0; if (xb >= SW) xb = SW - 1;
        float span = xr - xl; if (span < 0.001f) span = 0.001f; u16 *row = fb + y * SW;
        for (int x = xa; x <= xb; x++) { float t = (x + 0.5f - xl) / span; int l = (int)(ll + (lr - ll) * t); if (l < 0) l = 0; if (l > 32) l = 32;
            if (zmode) { int zi = y * SW + x; float iz = zl + (zr - zl) * t; if (iz < zbuf[zi] * 0.997f) continue; zbuf[zi] = iz; }
            row[x] = shade(col, l); }
    }
}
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
    for (int f = 0; f < 6; f++) {
        V3 q[4]; for (int k = 0; k < 4; k++) q[k] = v[F[f][k]];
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
