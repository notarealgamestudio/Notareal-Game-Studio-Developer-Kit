// w3car.h - CONVENIENCE STORE 64 vehicles (N64 / PlayStation software engine).
// The cars are the NOTAREAL Cruise 64 cars: the same six body styles (CarDim table and the 8-ring loft from cruise64/source/render.h) and the
// same roster names and paints (kit/nrcruise64.js), drawn through this engine's fill_poly. Parked cars come from entity type 18 in the W3DW
// data; the traffic and the player's drivable cars are driven here.
//   entity 18: flags bits0-3 roster index, bits4-5 paint, bit6 drivable; x,z in metres*8; y = heading in tenths of a radian * 8 (0 faces -z, 15.7 faces +x).
// Included from w3store.h (after the store statics) so it can use fill_poly, camx.., shade, s_night, ssay and the sound hooks.
typedef struct { float L, W, ride, Hb, Hr, zf, wsl, zr, rws, wheel, wing; } CarDim;
static const CarDim CD[6] = {
    { 4.9f, 1.95f, 0.22f, 0.86f, 1.30f, 0.45f, 1.0f, -1.1f, 0.9f, 0.36f, 0.0f },   // muscle
    { 4.4f, 1.80f, 0.20f, 0.80f, 1.26f, 0.70f, 1.1f, -0.7f, 1.0f, 0.34f, 0.0f },   // coupe
    { 4.5f, 2.00f, 0.15f, 0.62f, 1.08f, 0.95f, 1.5f, -0.55f, 1.4f, 0.35f, 0.3f },  // supercar
    { 4.3f, 1.90f, 0.46f, 1.28f, 1.82f, 0.90f, 0.5f, -1.7f, 0.3f, 0.48f, 0.0f },   // off-road
    { 4.6f, 2.05f, 0.13f, 0.58f, 1.02f, 1.00f, 1.6f, -0.4f, 1.5f, 0.35f, 1.0f },   // hypercar
    { 4.8f, 1.85f, 0.24f, 0.88f, 1.42f, 0.80f, 0.9f, -1.9f, 0.35f, 0.34f, 0.0f }   // wagon
};
typedef struct { float z, yb, yk, yt, wb, wk, wt; } Ring;
typedef struct { const char *name; u8 style, top; u16 col[4]; } CarSpec;
#define P5(r, g, b) ((r) | ((g) << 5) | ((b) << 10) | BIT(15))
static const CarSpec ROSTER[10] = {
    { "STALLION 69", 0, 96, { P5(26, 3, 3), P5(3, 8, 24), P5(28, 24, 2), P5(26, 26, 26) } },
    { "FALCON GT", 1, 100, { P5(3, 16, 28), P5(28, 28, 28), P5(26, 5, 3), P5(4, 4, 6) } },
    { "VORTEX RS", 2, 108, { P5(28, 3, 3), P5(28, 24, 3), P5(5, 24, 8), P5(8, 8, 10) } },
    { "TEMPEST 4X4", 3, 88, { P5(2, 14, 4), P5(26, 14, 2), P5(26, 26, 26), P5(4, 6, 20) } },
    { "AURORA S", 2, 112, { P5(26, 26, 3), P5(28, 8, 18), P5(3, 22, 26), P5(28, 28, 28) } },
    { "ROCKET LANCER", 1, 104, { P5(8, 12, 28), P5(28, 4, 4), P5(28, 28, 28), P5(12, 12, 14) } },
    { "PIONEER WAGON", 5, 84, { P5(20, 14, 6), P5(4, 14, 10), P5(26, 26, 22), P5(10, 10, 14) } },
    { "PHANTOM X", 4, 118, { P5(6, 6, 8), P5(26, 26, 28), P5(20, 3, 3), P5(3, 12, 24) } },
    { "BLACK COMET", 4, 124, { P5(2, 2, 3), P5(12, 2, 20), P5(2, 14, 14), P5(28, 20, 2) } },
    { "SOLAR FLARE", 2, 128, { P5(31, 22, 2), P5(31, 6, 2), P5(31, 31, 28), P5(2, 20, 31) } }
};
/* handling per roster car, taken from the city-driving handling table (kit/nrphys.js): {accel, brake, grip, steerDeg} of the matching car:
   Stallion 69=stallion, Falcon GT=sentinel, Vortex RS=banshee, Tempest 4x4=patriot, Aurora S=cheetah, Rocket Lancer=stinger,
   Pioneer Wagon=moonbeam, Phantom X=infernus, Black Comet=cheetah, Solar Flare=cheetah. Stallion (23, 8.17, 0.8, 35) is the reference feel. */
static const float HND[10][4] = { { 23, 8.17f, 0.80f, 35 }, { 24, 10.17f, 0.91f, 30 }, { 33, 11.1f, 1.10f, 30 }, { 19, 8.17f, 0.92f, 30 }, { 30, 11.1f, 1.20f, 30 },
    { 30, 11.0f, 1.20f, 30 }, { 15, 5.5f, 0.90f, 30 }, { 25, 11.0f, 1.10f, 30 }, { 30, 11.1f, 1.20f, 30 }, { 30, 11.1f, 1.20f, 30 } };
#define MAXCARS 14
typedef struct { float x, z, yaw, v, steer; u8 spec, paint, drivable, traffic, brake; } Cr;
static Cr cr[MAXCARS]; static int ncr, drv = -1, car_hitcd; static float car_camd;
static float c_x, c_z, c_cy, c_sy;
static void cl_(float lx, float ly, float lz, float *o) { o[0] = c_x + c_cy * lx + c_sy * lz; o[1] = ly; o[2] = c_z + c_sy * lx - c_cy * lz; }
static void cproj(const float *p, int *o)
{
    int dx = (int)(p[0] * 8.0f) - camx, dy = (int)(p[1] * 8.0f) - camy, dz = (int)(p[2] * 8.0f) - camz;
    o[0] = (dx * Rx + dy * Ry + dz * Rz) >> 4; o[1] = (dx * Ux + dy * Uy + dz * Uz) >> 4; o[2] = (dx * Fx + dy * Fy + dz * Fz) >> 4;
}
// one quad of a car part: `ctr` orients the normal outward so winding never matters; back faces are skipped; flat light like Cruise's shade_face
static void cq(const float *a, const float *b, const float *c, const float *d, const float *ctr, u16 col, int gloss)
{
    float ax = b[0] - a[0], ay = b[1] - a[1], az = b[2] - a[2], bx = c[0] - a[0], by = c[1] - a[1], bz = c[2] - a[2];
    float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
    float mx = (a[0] + b[0] + c[0] + d[0]) * 0.25f, my = (a[1] + b[1] + c[1] + d[1]) * 0.25f, mz = (a[2] + b[2] + c[2] + d[2]) * 0.25f;
    if (nx * (mx - ctr[0]) + ny * (my - ctr[1]) + nz * (mz - ctr[2]) < 0) { nx = -nx; ny = -ny; nz = -nz; }
    if (nx * (camx / 8.0f - mx) + ny * (camy / 8.0f - my) + nz * (camz / 8.0f - mz) <= 0) return;
    float l = sqrtf(nx * nx + ny * ny + nz * nz); if (l < 1e-6f) return; nx /= l; ny /= l; nz /= l;
    float dl = nx * 0.38f + ny * 0.82f + nz * 0.42f; if (dl < 0) dl = 0;
    int f = 12 + (int)(dl * 24.0f) + (ny > 0.5f ? 4 : 0); if (mode == M_STORE) f = f * s_night / 32; if (f > 32) f = 32;
    u16 sc = shade(col, f);
    if (gloss && dl > 0.86f && ny > 0.4f) { int w = (int)((dl - 0.86f) * 160.0f); if (w > 20) w = 20; int r = (sc & 31) + (((31 - (sc & 31)) * w) >> 5), g = ((sc >> 5) & 31) + (((31 - ((sc >> 5) & 31)) * w) >> 5), bl = ((sc >> 10) & 31) + (((31 - ((sc >> 10) & 31)) * w) >> 5); sc = RGB15(r, g, bl) | BIT(15); }
    int q[12]; cproj(a, q); cproj(b, q + 3); cproj(c, q + 6); cproj(d, q + 9); fill_poly(q, 4, sc);
}
static void build_rings(int s, Ring *r)
{
    const CarDim *d = &CD[s]; float L = d->L * 0.5f, W = d->W * 0.5f, rd = d->ride;
    Ring t[8] = { { L, rd, d->Hb * 0.62f, d->Hb * 0.72f, W * 0.92f, W * 0.94f, W * 0.84f }, { L * 0.78f, rd, d->Hb * 0.78f, d->Hb * 0.9f, W, W, W * 0.86f }, { d->zf, rd, d->Hb, d->Hb, W, W, W * 0.9f },
                  { d->zf - d->wsl, rd, d->Hb, d->Hr, W, W, W * 0.66f }, { d->zr, rd, d->Hb, d->Hr, W, W, W * 0.64f }, { d->zr - d->rws, rd, d->Hb, d->Hb * 0.98f, W, W, W * 0.86f },
                  { -L * 0.88f, rd, d->Hb * 0.92f, d->Hb * 0.97f, W, W, W * 0.88f }, { -L, rd, d->Hb * 0.7f, d->Hb * 0.84f, W * 0.94f, W * 0.95f, W * 0.86f } };
    for (int i = 0; i < 8; i++) r[i] = t[i];
}
// wheels, far side first / near side after the body (painter order). Close cars get eight-sided tyres with a rim; far ones a flat dark disc.
static void car_wheels(const CarDim *d, int near_, int nearpass, float lat)
{
    const u16 tyre = RGB15(2, 2, 3) | BIT(15), wall = RGB15(4, 4, 5) | BIT(15), rim = RGB15(22, 22, 24) | BIT(15), rimd = RGB15(11, 11, 13) | BIT(15), hub = RGB15(28, 28, 30) | BIT(15);
    for (int k = 0; k < 4; k++)
    {   float wx = (k & 1 ? 1 : -1) * (d->W * 0.5f - 0.02f), wz = (k & 2 ? -1 : 1) * d->L * 0.31f, rr = d->wheel * 1.12f, ww = 0.26f;
        if ((wx > 0) != (lat > 0) ? nearpass : !nearpass) continue;
        float sgn = wx < 0 ? -1.0f : 1.0f, xo = wx + sgn * 0.02f, xi = xo - sgn * ww, wy = rr, wc[3]; cl_(wx - sgn * 0.1f, wy, wz, wc);
        int n = near_ ? 8 : 4; float da = 6.2831853f / n;
        for (int j = 0; j < n; j++)
        {   float a0 = j * da + da * 0.5f, a1 = a0 + da, y0 = wy + cosf(a0) * rr, z0 = wz + sinf(a0) * rr, y1 = wy + cosf(a1) * rr, z1 = wz + sinf(a1) * rr; float p0[3], p1[3], p2[3], p3[3];
            cl_(xi, y0, z0, p0); cl_(xo, y0, z0, p1); cl_(xo, y1, z1, p2); cl_(xi, y1, z1, p3); cq(p0, p1, p2, p3, wc, tyre, 0);
            if (!near_ || !nearpass) continue;
            float r1 = rr * 0.80f, r2 = rr * 0.42f, ya = wy + cosf(a0) * r1, za = wz + sinf(a0) * r1, yb = wy + cosf(a1) * r1, zb = wz + sinf(a1) * r1; float q0[3], q1[3], q2[3], q3[3];
            cl_(xo, y0, z0, q0); cl_(xo, y1, z1, q1); cl_(xo, yb, zb, q2); cl_(xo, ya, za, q3); cq(q0, q1, q2, q3, wc, wall, 0);
            float yc = wy + cosf(a0) * r2, zc = wz + sinf(a0) * r2, yd = wy + cosf(a1) * r2, zd = wz + sinf(a1) * r2, xr = xo + sgn * 0.004f; float s0[3], s1[3], s2[3], s3[3], hc[3];
            cl_(xr, ya, za, s0); cl_(xr, yb, zb, s1); cl_(xr, yd, zd, s2); cl_(xr, yc, zc, s3); cq(s0, s1, s2, s3, wc, (j & 1) ? rim : rimd, 1);
            cl_(xr, wy, wz, hc); cq(s3, s2, hc, hc, wc, hub, 1);
        }
    }
}
static void draw_car(const Cr *c, int braking)
{
    const CarSpec *sp = &ROSTER[c->spec]; const CarDim *d = &CD[sp->style]; Ring r[8]; build_rings(sp->style, r);
    c_x = c->x; c_z = c->z; c_cy = cosf(c->yaw); c_sy = sinf(c->yaw);
    float dx = c->x - camx / 8.0f, dz = c->z - camz / 8.0f; int near_ = dx * dx + dz * dz < 18.0f * 18.0f;
    u16 paint = sp->col[c->paint & 3], glass = RGB15(3, 6, 10) | BIT(15), trim = RGB15(4, 4, 5) | BIT(15); float C[3]; cl_(0, d->Hb * 0.6f, 0, C);
    float lat = (camx / 8.0f - c->x) * c_cy + (camz / 8.0f - c->z) * c_sy; car_wheels(d, near_, 0, lat);
    for (int i = 0; i < 7; i++)
    {   const Ring *a = &r[i], *b = &r[i + 1]; int cab = i >= 2 && i <= 4; float tl0[3], tr0[3], tl1[3], tr1[3], kl0[3], kr0[3], kl1[3], kr1[3], bl0[3], br0[3], bl1[3], br1[3];
        cl_(-a->wt, a->yt, a->z, tl0); cl_(a->wt, a->yt, a->z, tr0); cl_(-b->wt, b->yt, b->z, tl1); cl_(b->wt, b->yt, b->z, tr1);
        cl_(-a->wk, a->yk, a->z, kl0); cl_(a->wk, a->yk, a->z, kr0); cl_(-b->wk, b->yk, b->z, kl1); cl_(b->wk, b->yk, b->z, kr1);
        cl_(-a->wb, a->yb, a->z, bl0); cl_(a->wb, a->yb, a->z, br0); cl_(-b->wb, b->yb, b->z, bl1); cl_(b->wb, b->yb, b->z, br1);
        cq(tl0, tr0, tr1, tl1, C, (i == 2 || i == 4) ? glass : paint, 1);
        cq(kl0, tl0, tl1, kl1, C, cab ? glass : paint, 1); cq(kr0, tr0, tr1, kr1, C, cab ? glass : paint, 1);
        cq(bl0, kl0, kl1, bl1, C, paint, 1); cq(br0, kr0, kr1, br1, C, paint, 1);
        if (near_ && i != 0 && i != 6) { float s0[3], s1[3], s2[3], s3[3]; cl_(-a->wb - 0.005f, a->yb + 0.05f, a->z, s0); cl_(-a->wb - 0.005f, a->yb + 0.16f, a->z, s1); cl_(-b->wb - 0.005f, b->yb + 0.16f, b->z, s2); cl_(-b->wb - 0.005f, b->yb + 0.05f, b->z, s3); cq(s0, s1, s2, s3, C, trim, 0);
            cl_(a->wb + 0.005f, a->yb + 0.05f, a->z, s0); cl_(a->wb + 0.005f, a->yb + 0.16f, a->z, s1); cl_(b->wb + 0.005f, b->yb + 0.16f, b->z, s2); cl_(b->wb + 0.005f, b->yb + 0.05f, b->z, s3); cq(s0, s1, s2, s3, C, trim, 0); }
    }
    car_wheels(d, near_, 1, lat);
    {   const Ring *f = &r[0], *b = &r[7]; float p0[3], p1[3], p2[3], p3[3];
        cl_(-f->wb, f->yb, f->z, p0); cl_(f->wb, f->yb, f->z, p1); cl_(f->wt, f->yt, f->z, p2); cl_(-f->wt, f->yt, f->z, p3); cq(p0, p1, p2, p3, C, paint, 1);
        cl_(-b->wb, b->yb, b->z, p0); cl_(b->wb, b->yb, b->z, p1); cl_(b->wt, b->yt, b->z, p2); cl_(-b->wt, b->yt, b->z, p3); cq(p0, p1, p2, p3, C, paint, 1);
        u16 tail = braking ? (RGB15(31, 4, 3) | BIT(15)) : (RGB15(19, 2, 2) | BIT(15)), head = RGB15(31, 30, 22) | BIT(15);
        float hy0 = f->yb + (f->yt - f->yb) * 0.45f, hy1 = f->yb + (f->yt - f->yb) * 0.85f, ty0 = b->yb + (b->yt - b->yb) * 0.4f, ty1 = b->yb + (b->yt - b->yb) * 0.88f;
        for (int s = -1; s <= 1; s += 2)
        {   float x0 = s * f->wb * 0.52f, x1 = s * f->wb * 0.9f; cl_(x0, hy0, f->z + 0.01f, p0); cl_(x1, hy0, f->z + 0.01f, p1); cl_(x1, hy1, f->z + 0.01f, p2); cl_(x0, hy1, f->z + 0.01f, p3); cq(p0, p1, p2, p3, C, head, 0);
            float t0 = s * b->wb * 0.5f, t1 = s * b->wb * 0.92f; cl_(t0, ty0, b->z - 0.01f, p0); cl_(t1, ty0, b->z - 0.01f, p1); cl_(t1, ty1, b->z - 0.01f, p2); cl_(t0, ty1, b->z - 0.01f, p3); cq(p0, p1, p2, p3, C, tail, 0); }
        if (near_) { cl_(-0.28f, ty0, b->z - 0.012f, p0); cl_(0.28f, ty0, b->z - 0.012f, p1); cl_(0.28f, ty0 + 0.14f, b->z - 0.012f, p2); cl_(-0.28f, ty0 + 0.14f, b->z - 0.012f, p3); cq(p0, p1, p2, p3, C, RGB15(28, 28, 24) | BIT(15), 0); }
    }
    if (near_ && d->wing > 0) { float zz = -d->L * 0.46f, yy = d->Hb + d->wing * 0.34f, w = d->W * 0.46f, p0[3], p1[3], p2[3], p3[3];
        cl_(-w, yy, zz - 0.2f, p0); cl_(w, yy, zz - 0.2f, p1); cl_(w, yy + 0.04f, zz + 0.25f, p2); cl_(-w, yy + 0.04f, zz + 0.25f, p3); cq(p0, p1, p2, p3, C, paint, 1); }
}
// ---------------------------------------------------------------- placement, traffic, collision, driving
static void car_add(float x, float z, float yaw, int spec, int paint, int drivable, int traffic, float v)
{
    if (ncr >= MAXCARS) return; Cr *c = &cr[ncr++]; c->x = x; c->z = z; c->yaw = yaw; c->v = v; c->steer = 0; c->spec = (u8)spec; c->paint = (u8)paint; c->drivable = (u8)drivable; c->traffic = (u8)traffic; c->brake = 0;
}
static void cars_load(void)    // after store_load's entity pass: parked/drivable cars from entity 18, then the street traffic
{
    ncr = 0; drv = -1; car_hitcd = 0;
    for (int i = 0; i < ne0; i++) if (E0[i].type == 18) { int f = E0[i].flags; car_add(E0[i].x / 8.0f, E0[i].z / 8.0f, E0[i].y / 80.0f, (f & 15) > 9 ? 0 : (f & 15), (f >> 4) & 3, (f >> 6) & 1, 0, 0); }
    static const u8 TS[4] = { 2, 7, 3, 4 }; static const float TX[4] = { -20, 14, 22, -6 };      // Vortex RS, Phantom X, Tempest 4x4, Aurora S
    for (int k = 0; k < 4; k++) { int east = !(k & 1); car_add(TX[k], east ? -30.5f : -35.5f, east ? 1.5708f : -1.5708f, TS[k], k & 3, 0, 1, east ? 9.0f : -8.0f); }
}
static int car_hit_pt(const Cr *c, float x, float z, float r)    // is the point (x,z) inside this car's footprint grown by r?
{
    const CarDim *d = &CD[ROSTER[c->spec].style]; float dx = x - c->x, dz = z - c->z, cy = cosf(c->yaw), sy = sinf(c->yaw), lx = dx * cy + dz * sy, lz = -(dx * sy - dz * cy);
    return fabsf(lz) < d->L * 0.5f + r && fabsf(lx) < d->W * 0.5f + r;
}
static int car_blocks_foot(float x, float z) { for (int i = 0; i < ncr; i++) if (i != drv && car_hit_pt(&cr[i], x, z, 0.3f)) return 1; return 0; }
static int near_drivable(float x, float z) { int best = -1; float bd = 6.0f * 6.0f; for (int i = 0; i < ncr; i++) if (cr[i].drivable) { float d2 = fd2(x, z, cr[i].x, cr[i].z); if (d2 < bd) { bd = d2; best = i; } } return best; }
static int car_ground_blocked(const Cr *c, float x, float z)    // the street furniture and parked-car boxes in the data, plus the shop frontage and the arena edge
{
    const CarDim *d = &CD[ROSTER[c->spec].style]; float cy = cosf(c->yaw), sy = sinf(c->yaw), hl = d->L * 0.42f, hw = d->W * 0.42f;
    static const float PL[5][2] = { { 0, 0 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
    for (int k = 0; k < 5; k++) { float lx = PL[k][0] * hw, lz = PL[k][1] * hl, wx = x + cy * lx + sy * lz, wz = z + sy * lx - cy * lz;
        if (wx > 29.0f || wx < -29.0f || wz < -40.5f || wz > -12.2f) return 1; if (blocked(wx, wz, 0, 1.2f, 0.15f)) return 1; }
    return 0;
}
static void cars_step(void)
{
    if (car_hitcd > 0) car_hitcd--;
    for (int i = 0; i < ncr; i++)
    {   Cr *c = &cr[i]; if (i == drv) continue;
        if (c->traffic)
        {   c->x += c->v / 60.0f; if (c->v > 0 && c->x > 40.0f) c->x = -40.0f; if (c->v < 0 && c->x < -40.0f) c->x = 40.0f;
            if (drv < 0 && car_hitcd == 0 && car_hit_pt(c, px, pz, 0.4f)) { car_hitcd = 120; pz = -25.6f; ssay("BEEEP! WATCH WHERE YOU WALK!"); if (s_rep > 0) s_rep--; h_shot(1); }
            if (drv >= 0 && car_hitcd == 0 && fd2(c->x, c->z, cr[drv].x, cr[drv].z) < 14.0f && car_hit_pt(c, cr[drv].x, cr[drv].z, 1.0f)) { car_hitcd = 90; cr[drv].v *= -0.35f; ssay("WATCH THE TRAFFIC!"); h_shot(1); }
        }
    }
}
static void drive_step(void)
{
    u32 kh = w3_kh, kd = w3_kd; Cr *c = &cr[drv]; const CarSpec *sp = &ROSTER[c->spec]; float vmax = sp->top * 0.17f;
    if (kd & KEY_A) { if (fabsf(c->v) < 3.0f) { float cy = cosf(c->yaw), sy = sinf(c->yaw); px = c->x - cy * 2.1f; pz = c->z - sy * 2.1f; if (pz > -12.4f) pz = -12.4f; c->v = 0; c->brake = 0; drv = -1; cam_dist = car_camd; ssay("GOT OUT OF THE CAR"); return; } ssay("SLOW DOWN TO GET OUT"); }
    float acc = 0; c->brake = 0;
    const float *hn = HND[c->spec]; if (kh & KEY_UP) acc = hn[0] * 0.35f * (1.0f - fabsf(c->v) / (vmax * 1.05f)); else if (kh & KEY_DOWN) { if (c->v > 0.4f) { acc = -hn[1] * 1.96f; c->brake = 1; } else acc = -5.0f * (1.0f + c->v / 6.0f); }
    if (kh & KEY_B) { c->brake = 1; if (c->v > 0) { c->v -= 20.0f / 60.0f; if (c->v < 0) c->v = 0; } else { c->v += 20.0f / 60.0f; if (c->v > 0) c->v = 0; } }
    c->v += acc / 60.0f; c->v -= c->v * 0.35f / 60.0f; if (!(kh & (KEY_UP | KEY_DOWN)) && !(kh & KEY_B)) { if (c->v > 0) { c->v -= 2.2f / 60.0f; if (c->v < 0) c->v = 0; } else { c->v += 2.2f / 60.0f; if (c->v > 0) c->v = 0; } }
    if (c->v > vmax) c->v = vmax; if (c->v < -6.0f) c->v = -6.0f;
    float st = 0; if (kh & KEY_LEFT) st -= 1; if (kh & KEY_RIGHT) st += 1; c->steer += (st - c->steer) * 0.25f;
    { float sp2 = fabsf(c->v); float grip = sp2 / 5.0f; if (grip > 1) grip = 1; float rate = c->steer * 1.9f * (hn[3] / 35.0f) * (0.6f + 0.5f * hn[2]) / (1.0f + sp2 * 0.06f) * grip / 60.0f; c->yaw += c->v >= 0 ? rate : -rate; }
    if (c->yaw > 6.2832f) c->yaw -= 6.2832f; if (c->yaw < -6.2832f) c->yaw += 6.2832f;
    { float nx = c->x + sinf(c->yaw) * c->v / 60.0f, nz = c->z - cosf(c->yaw) * c->v / 60.0f;
      if (!car_ground_blocked(c, nx, nz)) { c->x = nx; c->z = nz; } else { if (fabsf(c->v) > 4.0f && car_hitcd == 0) { car_hitcd = 40; h_shot(1); ssay("CRASH!"); } c->v *= -0.3f; } }
    for (int i = 0; i < ncr; i++) if (i != drv && !cr[i].traffic && car_hit_pt(&cr[i], c->x + sinf(c->yaw) * 2.0f * (c->v >= 0 ? 1 : -1), c->z - cosf(c->yaw) * 2.0f * (c->v >= 0 ? 1 : -1), 0.2f)) { c->v *= -0.3f; c->x -= sinf(c->yaw) * 0.05f; c->z += cosf(c->yaw) * 0.05f; }
    px = c->x; pz = c->z; py = 0;
    { float want = c->yaw; float dy = want - yaw; while (dy > 3.14159f) dy -= 6.2832f; while (dy < -3.14159f) dy += 6.2832f; yaw += dy * 0.12f; pit = -0.13f; }
    prompt = "A: GET OUT   B: HANDBRAKE";
}
