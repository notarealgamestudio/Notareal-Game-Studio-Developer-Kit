/* st_gl_scene.h - one frame of the Lakewood town on the DS 3D hardware (libnds GL), included after store_game.h.
 * Camera placement is the same third-person follow camera as the old st_scene.h; the drawing is new:
 * textured ground atlas cells, gable-roofed houses, box buildings with textured storefronts, signs and lit
 * windows at night, 3D props/trees, the existing draw_person/car_draw cuboid models, 3D crash particles and the
 * story beacon. Far geometry fades into the sky colour with the DS fog unit (see gl_fog_setup in st_gl.h). */
#define GL_HG 3.9f      /* ground-floor storefront band height (m) */

/* ground tile ids, same order as the painted tiles in store_art.h (0..15 = atlas A, 16..21 = atlas B) */
enum { GT_GRASS, GT_GRASS2, GT_FLOWERS, GT_SIDEWALK, GT_ROAD_HN, GT_ROAD_HS, GT_ROAD_VW, GT_ROAD_VE,
       GT_PLAIN_HN, GT_PLAIN_HS, GT_PLAIN_VW, GT_PLAIN_VE, GT_ROAD_X, GT_CROSS_H, GT_CROSS_V, GT_PARKING,
       GT_PARKING_LINE, GT_WATER0, GT_WATER1, GT_SAND, GT_RAIL, GT_DIRT };

static unsigned g_hashu(int cx, int cy)
{
    unsigned h = (unsigned)(cx * 374761393 + cy * 668265263);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static int ground_gt(int gk, int cx, int cy)
{
    switch (gk)
    {
    case T_GRASS: return (g_hashu(cx, cy) & 7) < 3 ? GT_GRASS2 : GT_GRASS;
    case T_GRASS2: return GT_GRASS2;
    case T_FLOWERS: return GT_FLOWERS;
    case T_SIDEWALK: return GT_SIDEWALK;
    case T_ROAD_HN: return (cx & 1) ? GT_ROAD_HN : GT_PLAIN_HN;
    case T_ROAD_HS: return (cx & 1) ? GT_ROAD_HS : GT_PLAIN_HS;
    case T_ROAD_VW: return (cy & 1) ? GT_ROAD_VW : GT_PLAIN_VW;
    case T_ROAD_VE: return (cy & 1) ? GT_ROAD_VE : GT_PLAIN_VE;
    case T_ROAD_X: return GT_ROAD_X;
    case T_CROSS_H: return GT_CROSS_H;
    case T_CROSS_V: return GT_CROSS_V;
    case T_PARKING: return (cx & 1) ? GT_PARKING : GT_PARKING_LINE;
    case T_WATER: return ((cx + cy + ((frames >> 5) & 1)) & 1) ? GT_WATER1 : GT_WATER0;
    case T_SAND: return GT_SAND;
    case T_RAIL: return GT_RAIL;
    case T_DIRT: return GT_DIRT;
    }
    return GT_GRASS;
}
/* day/night tint for textured surfaces (white by day, cooler and darker at night) */
static void g_day_tint(int *r, int *g, int *b)
{
    float rr = 1.0f - 0.60f * night_f, gg = 1.0f - 0.54f * night_f, bb = 1.0f - 0.40f * night_f;
    *r = (int)(rr * 31.0f + 0.5f); *g = (int)(gg * 31.0f + 0.5f); *b = (int)(bb * 31.0f + 0.5f);
    if (*r > 31) *r = 31; if (*g > 31) *g = 31; if (*b > 31) *b = 31;
}

/* ---------- ground: textured 6 m cells from the two atlases, collected once (frustum culled) and drawn camera-relative ---------- */
static void gl_ground(void)
{
    int tr, tg, tb; g_day_tint(&tr, &tg, &tb);
    int pcx = (int)floori(camx / CS), pcy = (int)floori(camz / CS);
    int x0 = pcx - G_VIEW_CELLS, x1 = pcx + G_VIEW_CELLS, y0 = pcy - G_VIEW_CELLS, y1 = pcy + G_VIEW_CELLS;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 >= WORLD_W) x1 = WORLD_W - 1; if (y1 >= WORLD_H) y1 = WORLD_H - 1;
    /* every visible cell vertex stays inside the 64 m v16 range around the camera (57 m + 4.3 m cell corner) */
    float vr2 = 57.0f * 57.0f;
    static float gx[460], gz[460]; static short gg[460]; static signed char gy[460]; int nv = 0;
    for (int cy = y0; cy <= y1; cy++) for (int cx = x0; cx <= x1; cx++)
    {
        int k = world_grid[cy][cx]; if (k == T_BUILDING || k == T_HOUSE) continue;
        float wx = cx * CS, wz = cy * CS;
        float mx = wx + 3.0f - camx, mz = wz + 3.0f - camz;
        if (mx * mx + mz * mz > vr2) continue;
        float fw = mx * Fx + mz * Fz; if (fw < -6.0f || fw > 60.0f) continue;
        float rt = mx * Rx + mz * Rz, lm = 7.0f + (fw > 0 ? fw * 0.72f : 0);
        if (rt > lm || rt < -lm) continue;
        if (nv >= 460) break;
        int gk = k;
        if (k >= GROUND_KINDS) gk = (k == T_LAMP || k == T_BENCH || k == T_MISC) ? T_SIDEWALK : (k == T_STAND ? T_PARKING : T_GRASS);
        gx[nv] = wx; gz[nv] = wz; gg[nv] = (short)ground_gt(gk, cx, cy); gy[nv] = (gk == T_WATER) ? -1 : 0; nv++;
    }
    for (int pass = 0; pass < 2; pass++)
    {
        g_bind(pass == 0 ? gtex_ga : gtex_gb);
        glBegin(GL_QUADS);
        g_rgb(tr, tg, tb);
        for (int i = 0; i < nv; i++)
        {
            int g = gg[i]; if ((g < 16) != (pass == 0)) continue;
            int ti = pass == 0 ? g : g - 16;
            float u0 = (float)((ti & 3) * 64), v0 = (float)((ti >> 2) * 64);
            float x = gx[i], z = gz[i], y = gy[i] ? -0.30f : 0.0f;
            gt(u0, v0 + 64); gv0(x, y, z);
            gt(u0, v0); gv0(x, y, z + CS);
            gt(u0 + 64, v0); gv0(x + CS, y, z + CS);
            gt(u0 + 64, v0 + 64); gv0(x + CS, y, z);
        }
        glEnd();
    }
}

/* ---------- props and trees: camera-relative boxes (world metres, no matrix pushes), frustum culled ---------- */
static void gl_prop_tree(float x, float z, float hs)
{
    g_boxl0(x - 0.22f, 0, z - 0.22f, x + 0.22f, 2.8f * hs, z + 0.22f, 12, 9, 5);
    g_boxl0(x - 1.25f, 2.3f * hs, z - 1.25f, x + 1.25f, 4.3f * hs, z + 1.25f, 5, 15, 6);
    g_boxl0(x - 0.85f, 4.2f * hs, z - 0.85f, x + 0.85f, 5.6f * hs, z + 0.85f, 6, 18, 7);
}
static void gl_prop_at(int k, int cx, int cy)
{
    float x = (cx + 0.5f) * CS, z = (cy + 0.5f) * CS;
    float dx = x - camx, dz = z - camz;
    if (dx * dx + dz * dz > 54.0f * 54.0f) return;
    float fw = dx * Fx + dz * Fz; if (fw < -8.0f || fw > 54.0f) return;
    float rt = dx * Rx + dz * Rz, lm = 7.0f + (fw > 0 ? fw * 0.75f : 0);
    if (rt > lm || rt < -lm) return;
    float a = x - CS * 0.5f, b = x + CS * 0.5f, c0 = z - CS * 0.5f, c1 = z + CS * 0.5f;
    switch (k)
    {
    case T_TREE: gl_prop_tree(x + (((cx * 5 + cy * 3) & 3) - 1.5f) * 0.4f, z + (((cx * 3 + cy * 7) & 3) - 1.5f) * 0.4f, 0.85f + ((cx + cy) & 3) * 0.12f); break;
    case T_BUSH:
        g_boxl0(x - 0.8f, 0, z - 0.8f, x + 0.8f, 1.0f, z + 0.8f, 5, 13, 5); g_boxl0(x - 0.55f, 1.0f, z - 0.55f, x + 0.55f, 1.5f, z + 0.55f, 6, 16, 6);
        break;
    case T_FENCE:
        g_boxl0(a, 0.35f, z - 0.07f, b, 0.55f, z + 0.07f, 17, 17, 18);
        g_boxl0(a, 0.95f, z - 0.07f, b, 1.15f, z + 0.07f, 17, 17, 18);
        g_boxl0(a + 0.1f, 0, z - 0.1f, a + 0.3f, 1.5f, z + 0.1f, 21, 21, 22);
        g_boxl0(b - 0.3f, 0, z - 0.1f, b - 0.1f, 1.5f, z + 0.1f, 21, 21, 22);
        break;
    case T_BARRIER:
        g_boxl0(x - 1.0f, 0, c0, x + 1.0f, 1.0f, c1, 22, 22, 21);
        g_boxl0(x - 1.0f, 0.9f, c0 - 0.02f, x + 1.0f, 1.15f, c1 + 0.02f, 28, 18, 4);
        break;
    case T_BENCH:
        g_boxl0(x - 1.2f, 0.40f, z - 0.4f, x + 1.2f, 0.54f, z + 0.4f, 16, 10, 6);
        g_boxl0(x - 1.2f, 0.6f, z - 0.45f, x + 1.2f, 1.05f, z - 0.35f, 16, 10, 6);
        g_boxl0(x - 1.05f, 0, z - 0.3f, x - 0.95f, 0.4f, z + 0.3f, 8, 8, 9);
        g_boxl0(x + 0.95f, 0, z - 0.3f, x + 1.05f, 0.4f, z + 0.3f, 8, 8, 9);
        break;
    case T_LAMP:
        {   int nt = night_amt() > 0.35f;
            g_boxl0(x - 0.12f, 0, z - 0.12f, x + 0.12f, 5.5f, z + 0.12f, 9, 9, 11);
            g_boxl0(x - 0.45f, 5.5f, z - 0.45f, x + 0.45f, 5.85f, z + 0.45f, nt ? 31 : 28, nt ? 28 : 26, nt ? 18 : 18);
        } break;
    case T_STAND:
        g_boxl0(x - 2.0f, 0, z - 1.0f, x + 2.0f, 1.0f, z + 1.0f, 17, 11, 6);
        g_boxl0(x - 1.8f, 1.0f, z - 0.8f, x + 1.8f, 1.24f, z + 0.8f, 9, 19, 6);
        g_boxl0(x - 2.1f, 2.6f, z - 1.2f, x + 2.1f, 2.8f, z + 1.2f, 26, 6, 6);
        g_boxl0(x - 1.98f, 0, z - 0.1f, x - 1.82f, 2.6f, z + 0.1f, 15, 11, 6);
        g_boxl0(x + 1.82f, 0, z - 0.1f, x + 1.98f, 2.6f, z + 0.1f, 15, 11, 6);
        break;
    case T_MISC:
        g_boxl0(x - 1.0f, 0, z - 0.6f, x + 1.0f, 2.0f, z + 0.6f, 23, 19, 6);
        g_boxl0(x - 1.05f, 2.0f, z - 0.65f, x + 1.05f, 2.2f, z + 0.65f, 18, 15, 5);
        break;
    }
}

/* ---------- painted sky: gradient dome bands, cloud billboards and Mount Rainier, drawn without fog ---------- */
static float g_ang_diff(float a, float b)
{
    float d = a - b;
    while (d > 3.1415927f) d -= 6.2831853f;
    while (d < -3.1415927f) d += 6.2831853f;
    return d;
}
static float g_rainier_h(float t)
{
    float a = 1.0f - f_abs((t - 0.08f) / 0.92f); if (a <= 0.02f) return 0.0f;
    float h = 46.0f * a * (0.58f + 0.42f * a);
    h += a * (2.2f * f_sin(t * 9.0f + 0.6f) + 1.4f * f_sin(t * 23.0f + 1.7f));
    return h > 1.0f ? h : 1.0f;
}
#define G_SKY_R 140.0f
static void gl_sky(void)
{
    float hyaw = f_atan2(Fx, Fz), half_fov = 0.576f;       /* horizontal half field of view (52 deg vertical, 4:3) */
    int br[6], bg[6], bb[6]; float yb[6];
    static const float ELEV[6] = { -6.0f, 0.0f, 4.0f, 9.0f, 15.0f, 24.0f };
    for (int i = 0; i < 6; i++)
    {
        float t = ELEV[i] / 24.0f; if (t < 0) t = 0; if (t > 1) t = 1; t = t * t * (3.0f - 2.0f * t);
        br[i] = g_comb(FOG_R, sk[0], t); bg[i] = g_comb(FOG_G, sk[1], t); bb[i] = g_comb(FOG_B, sk[2], t);
        float s = f_sin(ELEV[i] * 0.0174533f), c = f_cos(ELEV[i] * 0.0174533f);
        yb[i] = camy + G_SKY_R * s / c;
    }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));     /* sky: no fog */
    /* sky wall: 12 chord segments of a 140 m cylinder around the camera, bands from below the horizon up to 24 deg */
    float hw = G_SKY_R * 0.267949f;
    for (int s = 0; s < 12; s++)
    {
        float a = s * 0.5235988f + 0.2617994f;
        if (f_abs(g_ang_diff(a, hyaw)) > half_fov + 0.36f) continue;
        float dx = f_sin(a), dz = f_cos(a), tx = f_cos(a) * hw, tz = -f_sin(a) * hw;
        glPushMatrix();
        glTranslatef(dx * G_SKY_R * GSC, (30.0f - camy) * GSC, dz * G_SKY_R * GSC);
        glBegin(GL_QUADS);
        for (int i = 0; i < 5; i++)
        {
            g_rgb(br[i + 1], bg[i + 1], bb[i + 1]); gv(-tx, yb[i + 1] - 30.0f, -tz); gv(tx, yb[i + 1] - 30.0f, tz);
            g_rgb(br[i], bg[i], bb[i]); gv(tx, yb[i] - 30.0f, tz); gv(-tx, yb[i] - 30.0f, -tz);
        }
        glEnd();
        glPopMatrix(1);
    }
    /* clouds: 10 flat billboards at 116 m, shaded underside, pink at dusk, grey-blue at night */
    if (night_f < 0.85f)
    {
        float df = dusk_f, nk = 1.0f - 0.55f * night_f;
        int c0r = g_comb(31, 31, df), c0g = g_comb(31, 20, df), c0b = g_comb(31, 16, df);
        int c1r = g_comb(27, 30, df), c1g = g_comb(28, 18, df), c1b = g_comb(30, 16, df);
        int c2r = g_comb(21, 22, df), c2g = g_comb(23, 14, df), c2b = g_comb(28, 18, df);
        c0r = (int)(c0r * nk); c0g = (int)(c0g * nk); c0b = (int)(c0b * nk + 4 * night_f);
        c1r = (int)(c1r * nk); c1g = (int)(c1g * nk); c1b = (int)(c1b * nk + 4 * night_f);
        c2r = (int)(c2r * nk); c2g = (int)(c2g * nk); c2b = (int)(c2b * nk + 4 * night_f);
        const float RC = 116.0f;
        for (int c = 0; c < 10; c++)
        {
            float ca = c * 0.6283f + 0.42f, cw = 24.0f + (float)((c * 11) % 22);
            if (f_abs(g_ang_diff(ca, hyaw)) > half_fov + cw * 0.5f / RC + 0.12f) continue;
            float ce = (5.0f + (float)((c * 17 + 3) % 11)) * 0.0174533f, ch = cw * 0.42f;
            float cyw = camy + RC * f_sin(ce) / f_cos(ce);
            float rx = f_cos(ca) * cw * 0.5f, rz = -f_sin(ca) * cw * 0.5f;
            glPushMatrix();
            glTranslatef(f_sin(ca) * RC * GSC, (cyw - camy) * GSC, f_cos(ca) * RC * GSC);
            glBegin(GL_QUADS);
            /* underside */
            g_rgb(c2r, c2g, c2b);
            gv(-rx, -0.50f * ch, -rz); gv(rx, -0.50f * ch, rz); gv(rx, -0.10f * ch, rz); gv(-rx, -0.10f * ch, -rz);
            /* middle bank */
            g_rgb(c1r, c1g, c1b);
            gv(-rx * 0.80f, -0.16f * ch, -rz * 0.80f); gv(rx * 0.80f, -0.16f * ch, rz * 0.80f); gv(rx * 0.80f, 0.24f * ch, rz * 0.80f); gv(-rx * 0.80f, 0.24f * ch, -rz * 0.80f);
            /* sunlit top */
            g_rgb(c0r, c0g, c0b);
            gv(-rx * 0.46f, 0.16f * ch, -rz * 0.46f); gv(rx * 0.46f, 0.16f * ch, rz * 0.46f); gv(rx * 0.46f, 0.50f * ch, rz * 0.46f); gv(-rx * 0.46f, 0.50f * ch, -rz * 0.46f);
            glEnd();
            glPopMatrix(1);
        }
    }
    /* Mount Rainier: snow-capped silhouette 130 m away at world azimuth 0.9 rad */
    {
        float ma = 0.9f;
        if (f_abs(g_ang_diff(ma, hyaw)) < half_fov + 0.58f)
        {
            const float MR = 130.0f, MW = 60.0f;
            float dirx = f_sin(ma), dirz = f_cos(ma), tgx = f_cos(ma), tgz = -f_sin(ma);
            int rk_r = (int)(11 + (4 - 11) * night_f), rk_g = (int)(14 + (5 - 14) * night_f), rk_b = (int)(22 + (12 - 22) * night_f);
            int sn_r = (int)(30 + (12 - 30) * night_f), sn_g = (int)(30 + (13 - 30) * night_f), sn_b = (int)(31 + (18 - 31) * night_f);
            int lo_r = g_comb(rk_r, FOG_R, 0.72f), lo_g = g_comb(rk_g, FOG_G, 0.72f), lo_b = g_comb(rk_b, FOG_B, 0.72f);
            int hi_r = g_comb(rk_r, FOG_R, 0.40f), hi_g = g_comb(rk_g, FOG_G, 0.40f), hi_b = g_comb(rk_b, FOG_B, 0.40f);
            int sf_r = g_comb(sn_r, FOG_R, 0.30f), sf_g = g_comb(sn_g, FOG_G, 0.30f), sf_b = g_comb(sn_b, FOG_B, 0.30f);
            glPushMatrix();
            glTranslatef(dirx * MR * GSC, -camy * GSC, dirz * MR * GSC);
            glBegin(GL_QUADS);
            for (int i = 0; i < 16; i++)
            {
                float t0 = -1.0f + i * 0.125f, t1 = t0 + 0.125f;
                float h0 = g_rainier_h(t0), h1 = g_rainier_h(t1);
                float x0 = t0 * MW, x1 = t1 * MW;
                float line = 19.0f + 3.0f * f_sin(t0 * 13.0f);
                int t0r = h0 > line ? sf_r : hi_r, t0g = h0 > line ? sf_g : hi_g, t0b = h0 > line ? sf_b : hi_b;
                int t1r = h1 > 19.0f + 3.0f * f_sin(t1 * 13.0f) ? sf_r : hi_r, t1g = h1 > 19.0f + 3.0f * f_sin(t1 * 13.0f) ? sf_g : hi_g, t1b = h1 > 19.0f + 3.0f * f_sin(t1 * 13.0f) ? sf_b : hi_b;
                g_rgb(lo_r, lo_g, lo_b);
                gv(x0 * tgx, -4.0f, x0 * tgz); gv(x1 * tgx, -4.0f, x1 * tgz);
                g_rgb(t1r, t1g, t1b); gv(x1 * tgx, h1, x1 * tgz);
                g_rgb(t0r, t0g, t0b); gv(x0 * tgx, h0, x0 * tgz);
            }
            glEnd();
            glPopMatrix(1);
        }
    }
    gl_polyfmt(31);
}

/* ---------- shops and offices: brick box walls + roof slab, textured storefront bays, door, upper windows, sign ---------- */
static void gl_building(int bi)
{
    const bld_t *b = &blds[bi]; int f = b->fac;
    float x0 = b->x * CS, z0 = b->y * CS, w = b->w * CS, d = b->h * CS, h = b->height;
    float cx = x0 + w * 0.5f, cz = z0 + d * 0.5f;
    float ddx = cx - camx, ddz = cz - camz;
    if (ddx * ddx + ddz * ddz > 128.0f * 128.0f) return;
    float rad = (w + d) * 0.5f + 2.0f;
    float bfw = ddx * Fx + ddz * Fz;
    if (bfw < -rad) return;
    float brt = ddx * Rx + ddz * Rz, blm = rad + 6.0f + (bfw > 0 ? bfw * 0.75f : 0);
    if (brt > blm || brt < -blm) return;
    float hx = w * 0.5f, hz = d * 0.5f;
    int cr = FAC_COL[f][0] / 8, cg = FAC_COL[f][1] / 8, cb = FAC_COL[f][2] / 8;
    int rr = FAC_ROOF[f][0] / 8, rg = FAC_ROOF[f][1] / 8, rb = FAC_ROOF[f][2] / 8;
    glPushMatrix();
    glTranslatef((cx - camx) * GSC, -camy * GSC, (cz - camz) * GSC);
    /* brick side/back walls in the building colour (neutral brick texture, 2 m per repeat) */
    {   float wu = w * 32.0f, du = d * 32.0f, vh = h * 32.0f;
        g_bind(gtex_wall);
        glBegin(GL_QUADS);
        g_rgb((int)(cr * 9 / 10 * G_AMB), (int)(cg * 9 / 10 * G_AMB), (int)(cb * 9 / 10 * G_AMB));   /* north */
        gt(0, vh); gv(hx, 0, -hz); gt(wu, vh); gv(-hx, 0, -hz); gt(wu, 0); gv(-hx, h, -hz); gt(0, 0); gv(hx, h, -hz);
        g_rgb((int)(cr * 8 / 10 * G_AMB), (int)(cg * 8 / 10 * G_AMB), (int)(cb * 8 / 10 * G_AMB));   /* west */
        gt(0, vh); gv(-hx, 0, -hz); gt(du, vh); gv(-hx, 0, hz); gt(du, 0); gv(-hx, h, hz); gt(0, 0); gv(-hx, h, -hz);
        g_rgb((int)(cr * 9 / 10 * G_AMB), (int)(cg * 9 / 10 * G_AMB), (int)(cb * 9 / 10 * G_AMB));   /* east */
        gt(0, vh); gv(hx, 0, hz); gt(du, vh); gv(hx, 0, -hz); gt(du, 0); gv(hx, h, -hz); gt(0, 0); gv(hx, h, hz);
        g_rgb((int)(cr * G_AMB), (int)(cg * G_AMB), (int)(cb * G_AMB));                               /* south, behind the facade bays */
        gt(0, vh); gv(-hx, 0, hz); gt(wu, vh); gv(hx, 0, hz); gt(wu, 0); gv(hx, h, hz); gt(0, 0); gv(-hx, h, hz);
        glEnd();
    }
    g_boxl(-hx - 0.25f, h, -hz - 0.25f, hx + 0.25f, h + 0.35f, hz + 0.25f, rr, rg, rb);
    /* storefront: one facade texture bay per 6 m cell on the south face */
    int tr, tg, tb; g_day_tint(&tr, &tg, &tb);
    g_bind(gtex_fac[f]);
    glBegin(GL_QUADS);
    g_rgb(tr, tg, tb);
    for (int i = 0; i < b->w; i++)
    {
        float a = (x0 + i * CS) - cx, e = a + CS;
        gt(0, 64); gv(a, 0, hz + 0.06f);
        gt(128, 64); gv(e, 0, hz + 0.06f);
        gt(128, 0); gv(e, GL_HG, hz + 0.06f);
        gt(0, 0); gv(a, GL_HG, hz + 0.06f);
    }
    glEnd();
    /* dark doorway where the player can enter (and lit windows upstairs) */
    g_bind(0);
    int di = bld_door(b);
    float dxl = di >= 0 ? (doors[di].x + 0.5f) * CS - cx : 0;
    int rows = (int)((h - 4.2f) / 3.4f + 0.2f); if (rows > 3) rows = 3;
    glBegin(GL_QUADS);
    if (di >= 0)
    {
        g_rgb((int)(3 * G_AMB), (int)(3 * G_AMB), (int)(5 * G_AMB));
        gv(dxl - 0.95f, 0, hz + 0.09f); gv(dxl + 0.95f, 0, hz + 0.09f); gv(dxl + 0.95f, 2.5f, hz + 0.09f); gv(dxl - 0.95f, 2.5f, hz + 0.09f);
        g_rgb((int)(26 * G_AMB), (int)(22 * G_AMB), (int)(10 * G_AMB));
        gv(dxl - 1.05f, 2.5f, hz + 0.09f); gv(dxl + 1.05f, 2.5f, hz + 0.09f); gv(dxl + 1.05f, 2.68f, hz + 0.09f); gv(dxl - 1.05f, 2.68f, hz + 0.09f);
    }
    if (rows > 0)
    {
        int wr = night_f > 0.4f ? 29 : 15, wg = night_f > 0.4f ? 26 : 22, wb2 = night_f > 0.4f ? 14 : 28;
        g_rgb((int)(wr * G_AMB), (int)(wg * G_AMB), (int)(wb2 * G_AMB));
        int nwin = b->w * 2; float cw = w / nwin;
        for (int r = 0; r < rows; r++)
        {
            float wy0 = 4.5f + r * 3.4f, wy1 = wy0 + 1.5f; if (wy1 > h - 0.3f) break;
            for (int i = 0; i < nwin; i++)
            {
                float a = -hx + (i + 0.5f) * cw - cw * 0.32f, e = a + cw * 0.64f;
                gv(a, wy0, hz + 0.07f); gv(e, wy0, hz + 0.07f); gv(e, wy1, hz + 0.07f); gv(a, wy1, hz + 0.07f);
            }
        }
    }
    glEnd();
    if (f >= 1)
    {
        float Ws = (b->w - 1) * CS; if (Ws > 8.5f) Ws = 8.5f; if (Ws < 5.0f) Ws = 5.0f;
        float hs = Ws * 0.25f, y0s = GL_HG + 0.20f;
        g_bind(gtex_sign[f]);
        glBegin(GL_QUADS);
        g_rgb(tr, tg, tb);
        gt(0, 32); gv(-Ws * 0.5f, y0s, hz + 0.13f);
        gt(128, 32); gv(Ws * 0.5f, y0s, hz + 0.13f);
        gt(128, 0); gv(Ws * 0.5f, y0s + hs, hz + 0.13f);
        gt(0, 0); gv(-Ws * 0.5f, y0s + hs, hz + 0.13f);
        glEnd();
    }
    glPopMatrix(1);
}

/* ---------- houses: shaded box, gable roof, textured front ---------- */
static void gl_house(int hi)
{
    int hx = houses[hi][0], hy = houses[hi][1];
    float x0 = hx * CS, z0 = hy * CS, x1 = x0 + 2 * CS, z1 = z0 + 2 * CS, cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f;
    float dx = cx - camx, dz = cz - camz;
    if (dx * dx + dz * dz > 112.0f * 112.0f) return;
    float hfw = dx * Fx + dz * Fz; if (hfw < -10.0f) return;
    float hrt = dx * Rx + dz * Rz, hlm = 12.0f + (hfw > 0 ? hfw * 0.75f : 0);
    if (hrt > hlm || hrt < -hlm) return;
    float hw = CS - 0.4f, hd = CS - 0.4f, EH = 3.4f, RH = 5.4f;
    int v = (hx * 3 + hy * 5) & 3;
    static const unsigned char HW[4][3] = { { 200, 190, 160 }, { 150, 170, 190 }, { 190, 150, 140 }, { 170, 190, 160 } };
    glPushMatrix();
    glTranslatef((cx - camx) * GSC, -camy * GSC, (cz - camz) * GSC);
    /* clapboard siding walls in the house colour (neutral siding texture, 2 m per repeat) */
    {   int sr = HW[v][0] / 8, sg = HW[v][1] / 8, sb = HW[v][2] / 8;
        float wu = hw * 64.0f, du = hd * 64.0f, vh = EH * 32.0f;
        g_bind(gtex_siding);
        glBegin(GL_QUADS);
        g_rgb((int)(sr * 9 / 10 * G_AMB), (int)(sg * 9 / 10 * G_AMB), (int)(sb * 9 / 10 * G_AMB));   /* north */
        gt(0, vh); gv(hw, 0, -hd); gt(wu, vh); gv(-hw, 0, -hd); gt(wu, 0); gv(-hw, EH, -hd); gt(0, 0); gv(hw, EH, -hd);
        g_rgb((int)(sr * 8 / 10 * G_AMB), (int)(sg * 8 / 10 * G_AMB), (int)(sb * 8 / 10 * G_AMB));   /* west */
        gt(0, vh); gv(-hw, 0, -hd); gt(du, vh); gv(-hw, 0, hd); gt(du, 0); gv(-hw, EH, hd); gt(0, 0); gv(-hw, EH, -hd);
        g_rgb((int)(sr * 9 / 10 * G_AMB), (int)(sg * 9 / 10 * G_AMB), (int)(sb * 9 / 10 * G_AMB));   /* east */
        gt(0, vh); gv(hw, 0, hd); gt(du, vh); gv(hw, 0, -hd); gt(du, 0); gv(hw, EH, -hd); gt(0, 0); gv(hw, EH, hd);
        g_rgb((int)(sr * G_AMB), (int)(sg * G_AMB), (int)(sb * G_AMB));                               /* south, behind the house front */
        gt(0, vh); gv(-hw, 0, hd); gt(wu, vh); gv(hw, 0, hd); gt(wu, 0); gv(hw, EH, hd); gt(0, 0); gv(-hw, EH, hd);
        glEnd();
    }
    /* gable roof: two slopes along x, ridge over z = 0 at height RH */
    g_bind(0);
    {
        int rr = 11, rg = 8, rb = 6; float ox2 = hw + 0.5f, oz2 = hd + 0.6f;
        glBegin(GL_QUADS);
        g_rgb((int)(rr * G_AMB), (int)(rg * G_AMB), (int)(rb * G_AMB));
        gv(-ox2, EH, oz2); gv(ox2, EH, oz2); gv(ox2, RH, 0); gv(-ox2, RH, 0);
        gv(ox2, EH, -oz2); gv(-ox2, EH, -oz2); gv(-ox2, RH, 0); gv(ox2, RH, 0);
        g_rgb((int)(rr * 0.85f * G_AMB), (int)(rg * 0.85f * G_AMB), (int)(rb * 0.85f * G_AMB));
        gv(-ox2, EH, -oz2); gv(-ox2, EH, oz2); gv(-ox2, EH, oz2); gv(-ox2, RH, 0);
        gv(ox2, EH, oz2); gv(ox2, EH, -oz2); gv(ox2, EH, -oz2); gv(ox2, RH, 0);
        glEnd();
    }
    {
        int tr, tg, tb; g_day_tint(&tr, &tg, &tb);
        g_bind(gtex_house[v]);
        glBegin(GL_QUADS);
        g_rgb(tr, tg, tb);
        gt(0, 64); gv(-hw, 0, hd + 0.05f);
        gt(128, 64); gv(hw, 0, hd + 0.05f);
        gt(128, 0); gv(hw, EH, hd + 0.05f);
        gt(0, 0); gv(-hw, EH, hd + 0.05f);
        glEnd();
    }
    glPopMatrix(1);
}

/* ---------- full town frame ---------- */
static void scene_render(void)
{
    float lx, lz, shx = 0, shy = 0, shz = 0;
    if (shake_t > 0) { float k = shake_t * shake_t; shx = f_sin(frames * 3.3f) * 0.22f * k; shy = f_sin(frames * 4.7f) * 0.10f * k; shz = f_cos(frames * 2.1f) * 0.22f * k; }
    if (view_first && !title_mode && room < 0)
    {   /* first person: the camera sits at the player's eyes (in a car: the driver's seat) and looks where they face */
        float ey = in_car >= 0 ? 1.25f : 1.7f, fw = in_car >= 0 ? 0.3f : 0.25f; hide_player = 1;
        lx = p_x + f_sin(cam_yaw) * fw; lz = p_z + f_cos(cam_yaw) * fw; cam_set(lx + shx, ey + shy, lz + shz, cam_yaw, -0.03f);
    }
    else
    {
        float cb = CAM_BACK + (in_car >= 0 ? 2.0f : 0); while (cb > 1.5f && blocked(p_x - f_sin(cam_yaw) * cb, p_z - f_cos(cam_yaw) * cb, 0.5f)) cb -= 0.5f; hide_player = cb < 2.6f && in_car < 0;
        lx = p_x - f_sin(cam_yaw) * cb; lz = p_z - f_cos(cam_yaw) * cb; cam_set(lx + shx, CAM_UP * (0.55f + 0.45f * cb / CAM_BACK) + (in_car >= 0 ? 0.6f : 0) + shy, lz + shz, cam_yaw, -0.24f);
    }
    light_update();
    night_on_ = night_f > 0.25f;
    glClearColor(FOG_R > 31 ? 31 : FOG_R, FOG_G > 31 ? 31 : FOG_G, FOG_B > 31 ? 31 : FOG_B, 31);
    gl_polyfmt(31);
    gl_sky();
    unsigned pt0 = G_TNOW();
    gl_ground();
    dbg_pt_gr = (unsigned short)(G_TNOW() - pt0); pt0 = G_TNOW();
    /* props and trees */
    {   int pcx = (int)floori(camx / CS), pcy = (int)floori(camz / CS);
        int x0 = pcx - G_VIEW_CELLS, x1 = pcx + G_VIEW_CELLS, y0 = pcy - G_VIEW_CELLS, y1 = pcy + G_VIEW_CELLS;
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 >= WORLD_W) x1 = WORLD_W - 1; if (y1 >= WORLD_H) y1 = WORLD_H - 1;
        for (int cy = y0; cy <= y1; cy++) for (int cx = x0; cx <= x1; cx++) { int k = world_grid[cy][cx]; if (k >= T_TREE) gl_prop_at(k, cx, cy); }
    }
    dbg_pt_pr = (unsigned short)(G_TNOW() - pt0); pt0 = G_TNOW();
    for (int bi = 0; bi < BLD_N; bi++) gl_building(bi);
    for (int i = 0; i < HOUSE_N; i++) gl_house(i);
    dbg_pt_bl = (unsigned short)(G_TNOW() - pt0); pt0 = G_TNOW();
    /* ground shadows under actors, then cars, people and particles */
    if (in_car < 0 && !title_mode && !hide_player) shadow_at(p_x, p_z, 0.42f, 0.34f, p_yaw);
    for (int i = 0; i < MAX_PEDS; i++) if (peds[i].active) shadow_at(peds[i].x, peds[i].z, 0.42f, 0.34f, PI_H / 2 - peds[i].a);
    for (int i = 0; i < MAX_CARS; i++) if (cars[i].active && !(view_first && i == in_car) && dist3(cars[i].x, 1, cars[i].z) < 90) car_draw(&cars[i]);
    for (int i = 0; i < MAX_PEDS; i++) if (peds[i].active)
    {   const Ped *p = &peds[i]; float jx = p->cower > 0 ? f_sin(frames * 0.9f) * 0.06f : 0, jz = p->cower > 0 ? f_cos(frames * 1.3f) * 0.06f : 0;
        draw_person(p->x + jx, p->z + jz, PI_H / 2 - p->a, p->anim, p->speed, &p->look, p->down);
    }
    {   const Look *lk = named_look("STEVE"); if (lk) draw_person((SPOT_STEVE_X + 0.5f) * CS, (SPOT_STEVE_Y + 0.5f) * CS, PI_H / 2, 0, 0, lk, 0); }
    {   const Look *lk = named_look("REBECCA"); if (lk) draw_person((SPOT_MH_STAND_X + 0.5f) * CS, (SPOT_MH_STAND_Y + 1.6f) * CS, 0, 0, 0, lk, 0); }
    if (in_car < 0 && !title_mode && !hide_player) draw_person(p_x, p_z, p_yaw, p_walk, p_speed, &L_AUSTIN, p_down > 0);
    for (int i = 0; i < FX_N; i++) if (fx[i].life > 0) fx_draw(&fx[i]);
    if (!title_mode) world_marker();
    dbg_pt_ac = (unsigned short)(G_TNOW() - pt0);
}
