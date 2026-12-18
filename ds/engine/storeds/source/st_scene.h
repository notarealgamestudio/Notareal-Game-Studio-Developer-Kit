/* st_scene.h - builds one frame of the town with the renderer in st_gfx.h: sky, floor, then every wall, house, prop, car and person sorted far to near,
 * then lamp/headlight glow. Included AFTER store_game.h (it needs the people, cars and look tables). */
typedef struct { float z; short type, a, b, c; float x, y; } Item;
enum { IT_BWALL, IT_BSIGN, IT_HOUSE, IT_TREE, IT_PROP, IT_BOX, IT_FENCE, IT_CAR, IT_PED, IT_PLAYER, IT_NAMED, IT_FX };
#define MAX_ITEMS 700
static Item items[MAX_ITEMS]; static int n_items;
static void add_item(int type, int a, int b, int c, float x, float y, float z_x, float z_z)
{   /* z_x,z_z: world point whose view depth is the sort key */
    if (n_items >= MAX_ITEMS) return; float dx = z_x - camx, dz = z_z - camz; Item *it = &items[n_items++]; it->z = dx * Fx + dz * Fz; it->type = (short)type; it->a = (short)a; it->b = (short)b; it->c = (short)c; it->x = x; it->y = y;
}

/* ---------- buildings ---------- */
#define HG 3.9f      /* ground-floor band height (m) */
#define HU 3.4f      /* one upper floor */
static int bld_floors(const bld_t *b) { int n = (int)((b->height - HG) / HU + 0.5f); return n < 0 ? 0 : n; }
static float bld_top(const bld_t *b) { return HG + bld_floors(b) * HU; }
static void draw_bwall(int bi, int side, int cell)
{
    const bld_t *b = &blds[bi]; int f = b->fac; float x0 = b->x * CS, z0 = b->y * CS, x1 = x0 + b->w * CS, z1 = z0 + b->h * CS, top = bld_top(b); int nf = bld_floors(b);
    float ax, az, bx, bz; int len = (side == 0 || side == 1) ? b->w : b->h;
    /* piece spans cell `cell` along the wall; A->B runs so that A is on the viewer's left */
    if (side == 0) { float c0 = x0 + cell * CS; ax = c0 + CS; az = z1; bx = c0; bz = z1; }                  /* south, normal +z */
    else if (side == 1) { float c0 = x0 + cell * CS; ax = c0; az = z0; bx = c0 + CS; bz = z0; }          /* north */
    else if (side == 2) { float c0 = z0 + cell * CS; ax = x0; az = c0 + CS; bx = x0; bz = c0; }            /* west */
    else { float c0 = z0 + cell * CS; ax = x1; az = c0; bx = x1; bz = c0 + CS; }                           /* east */
    int shade = side == 0 ? 0 : (side == 1 ? 2 : 1); const U8 *ug = art_fac_u_i + f * (FW * FUH); const U16 *up = art_fac_u_p + f * 256; const U8 *um = art_fac_um + f * (FW * FUH / 4);
    if (side == 0)
    {   int di = bld_door(b); int dcell = di >= 0 ? doors[di].x - b->x : -1; int isd = cell == dcell;
        wall(ax, az, bx, bz, 0, HG, isd ? art_fac_d_i + f * (FW * FGH) : art_fac_g_i + f * (FW * FGH), isd ? art_fac_d_p + f * 256 : art_fac_g_p + f * 256, FW, FGH, 0, 1, 0, 1, shade, isd ? art_fac_dm + f * (FW * FGH / 4) : art_fac_gm + f * (FW * FGH / 4), 0);
        for (int k = 0; k < nf; k++) wall(ax, az, bx, bz, HG + k * HU, HG + (k + 1) * HU, ug, up, FW, FUH, 0, 1, 0, 1, shade, um, 0);
    }
    else { int m = (int)(top / HU + 0.5f); if (m < 1) m = 1; float hh = top / m; for (int k = 0; k < m; k++) wall(ax, az, bx, bz, k * hh, (k + 1) * hh, ug, up, FW, FUH, 0, 1, 0, 1, shade, um, 0); }
    (void)len;
    if (cell == 0 && side == 0) { /* parapet / cornice cap over the whole front */ }
}
static void draw_bsign(int bi)
{
    const bld_t *b = &blds[bi]; int f = b->fac; if (f == 0) return; float zf = (b->y + b->h) * CS + 0.14f; float cx = (b->x + b->w * 0.5f) * CS; float Ws = (b->w - 1) * CS; if (Ws > 8.5f) Ws = 8.5f; if (Ws < 5.0f) Ws = 5.0f; float hs = Ws * SGH / SGW; float y0 = HG + 0.15f;
    wall(cx + Ws * 0.5f, zf, cx - Ws * 0.5f, zf, y0, y0 + hs, art_fac_sign_i + f * (SGW * SGH), art_fac_sign_p + f * 256, SGW, SGH, 0, 1, 0, 1, 0, art_sign_m + f * (SGW * SGH / 4), 0);
}
/* ---------- houses ---------- */
static void draw_house(int hi)
{
    int hx = houses[hi][0], hy = houses[hi][1]; float x0 = hx * CS, z0 = hy * CS, x1 = x0 + 2 * CS, z1 = z0 + 2 * CS, xc = (x0 + x1) * 0.5f, zc = (z0 + z1) * 0.5f; int v = (hx * 3 + hy * 5) & 3; const float EH = 3.4f, RH = 5.3f;
    const U8 *fr = art_house_front_i + v * (256 * 80), *sd = art_house_side_i + v * (128 * 80), *bk = art_house_back_i + v * (128 * 80); const U16 *frp = art_house_front_p + v * 256, *sdp = art_house_side_p + v * 256, *bkp = art_house_back_p + v * 256;
    /* walls (back-face culling inside wall() picks the visible ones) */
    wall(xc, z1, x0, z1, 0, EH, fr, frp, 256, 80, 0.5f, 1.0f, 0, 1, 0, 0, 0); wall(x1, z1, xc, z1, 0, EH, fr, frp, 256, 80, 0, 0.5f, 0, 1, 0, 0, 0);      /* south: A on the viewer's left */
    wall(x0, z0, xc, z0, 0, EH, bk, bkp, 128, 80, 0, 1, 0, 1, 2, 0, 0); wall(xc, z0, x1, z0, 0, EH, bk, bkp, 128, 80, 0, 1, 0, 1, 2, 0, 0);               /* north */
    wall(x0, z1, x0, zc, 0, EH, sd, sdp, 128, 80, 0, 1, 0, 1, 1, 0, 0); wall(x0, zc, x0, z0, 0, EH, bk, bkp, 128, 80, 0, 1, 0, 1, 1, 0, 0);               /* west */
    wall(x1, z0, x1, zc, 0, EH, sd, sdp, 128, 80, 0, 1, 0, 1, 1, 0, 0); wall(x1, zc, x1, z1, 0, EH, bk, bkp, 128, 80, 0, 1, 0, 1, 1, 0, 0);               /* east */
    /* gable roof */
    const U8 *rf = art_house_roof_i + (v & 1) * 4096; const U16 *rfp = art_house_roof_p + (v & 1) * 256; P3 p[4]; float u[4] = { 0, 3, 3, 0 }, w[4] = { 0, 0, 2, 2 };
    p[0] = (P3){ x0 - 0.6f, EH - 0.1f, z1 + 0.7f }; p[1] = (P3){ x1 + 0.6f, EH - 0.1f, z1 + 0.7f }; p[2] = (P3){ x1 + 0.6f, RH, zc }; p[3] = (P3){ x0 - 0.6f, RH, zc }; tpoly(p, u, w, 4, rf, rfp, 64, 64, 1);
    p[0] = (P3){ x0 - 0.6f, RH, zc }; p[1] = (P3){ x1 + 0.6f, RH, zc }; p[2] = (P3){ x1 + 0.6f, EH - 0.1f, z0 - 0.7f }; p[3] = (P3){ x0 - 0.6f, EH - 0.1f, z0 - 0.7f }; tpoly(p, u, w, 4, rf, rfp, 64, 64, 2);
    { P3 t[3]; float tu[3] = { 0, 1, 0.5f }, tv[3] = { 0.7f, 0.7f, 0.0f };
      t[0] = (P3){ x0, EH, z1 }; t[1] = (P3){ x0, EH, z0 }; t[2] = (P3){ x0, RH, zc }; tpoly(t, tu, tv, 3, sd, sdp, 128, 80, 1); t[0] = (P3){ x1, EH, z0 }; t[1] = (P3){ x1, EH, z1 }; t[2] = (P3){ x1, RH, zc }; tpoly(t, tu, tv, 3, sd, sdp, 128, 80, 1); }
    /* chimney */
    { float cxx = x0 + 3.0f, czz = zc - 1.2f; wall(cxx + 0.5f, czz + 0.5f, cxx - 0.5f, czz + 0.5f, 4.0f, 6.4f, art_tex_dumpster_i, art_tex_dumpster_p, 64, 64, 0, 1, 0, 1, 2, 0, 0); }
}
static void draw_box(float cx, float cz, float hx, float hz, float h, const U8 *tex, const U16 *pal, int pieces_z)
{
    wall(cx + hx, cz + hz, cx - hx, cz + hz, 0, h, tex, pal, 64, 64, 0, 1, 0, 1, 0, 0, 0); wall(cx - hx, cz - hz, cx + hx, cz - hz, 0, h, tex, pal, 64, 64, 0, 1, 0, 1, 2, 0, 0);
    for (int i = 0; i < pieces_z; i++)
    {   float za = cz - hz + (2 * hz) * i / pieces_z, zb = cz - hz + (2 * hz) * (i + 1) / pieces_z; wall(cx + hx, za, cx + hx, zb, 0, h, tex, pal, 64, 64, 0, 1, 0, 1, 1, 0, 0); wall(cx - hx, zb, cx - hx, za, 0, h, tex, pal, 64, 64, 0, 1, 0, 1, 1, 0, 0); }
    P3 p[4] = { { cx - hx, h, cz + hz }, { cx + hx, h, cz + hz }, { cx + hx, h, cz - hz }, { cx - hx, h, cz - hz } }; float u[4] = { 0, 1, 1, 0 }, v[4] = { 0, 0, 1, 1 }; tpoly(p, u, v, 4, tex, pal, 64, 64, 0);
}

/* ---------- sprites for people and cars ---------- */
static void build_lut(const U8 (*cols)[3], int fl, U32 emissive)
{
    unsigned h = 0; for (int i = 0; i < 48; i++) h = h * 31 + ((const U8 *)cols)[i]; h = (h + fl * 7 + emissive * 13) % 24; LutEnt *e = &lutc[h]; lut_cur = e->lut;
    if (e->ser == lu_serial && e->fl == fl && e->emi == emissive && !memcmp(e->cols, cols, 48)) return;
    memcpy(e->cols, cols, 48); e->fl = fl; e->emi = emissive; e->ser = lu_serial;

    float ff = fl / 15.0f; if (fl >= 15) ff = 1.0f;
    for (int r = 1; r < 16; r++)
    {   int em = (emissive >> r) & 1;
        for (int s = 0; s < 16; s++)
        {   float f = 0.30f + 0.95f * s / 15.0f; float cr = cols[r][0] * f, cg = cols[r][1] * f, cb = cols[r][2] * f;
            if (em) { f = 0.75f + 0.35f * s / 15.0f; cr = cols[r][0] * f; cg = cols[r][1] * f; cb = cols[r][2] * f; } else { cr *= Lr_; cg *= Lg_; cb *= Lb_; }
            int ri = (int)(cr + (FOGr - cr) * ff + 0.5f), gi = (int)(cg + (FOGg - cg) * ff + 0.5f), bi = (int)(cb + (FOGb - cb) * ff + 0.5f);
            LUTS[r * 16 + s] = HC(ri > 31 ? 31 : ri < 0 ? 0 : ri, gi > 31 ? 31 : gi < 0 ? 0 : gi, bi > 31 ? 31 : bi < 0 ? 0 : bi); }
    }
}
static int dir8(float yaw, int *flip, int mirror)       /* sprite view index from the entity's facing; mirror: cars (9 views + flip) */
{
    float d = yaw - cam_yaw, psi = d - 3.14159265f; while (psi > 3.14159265f) psi -= 6.2831853f; while (psi < -3.14159265f) psi += 6.2831853f;
    if (mirror) { *flip = psi < 0; float a = f_abs(psi); int k = (int)(a / 0.39269908f + 0.5f); return k > 8 ? 8 : k; }
    if (psi < 0) psi += 6.2831853f; int k = (int)(psi / 0.78539816f + 0.5f); return k & 7;
}
static void person_sprite(float x, float z, float yaw, float walk, float speed, const Look *lk, int down)
{
    float zz = (x - camx) * Fx + (z - camz) * Fz; if (zz < 0.6f || zz > 125) return; int fl = fog_lv(zz); const unsigned char *sk = SKIN[lk->skin & 3]; U8 cols[16][3]; memset(cols, 0, sizeof cols);
    cols[1][0] = sk[0]; cols[1][1] = sk[1]; cols[1][2] = sk[2]; cols[2][0] = lk->sr; cols[2][1] = lk->sg; cols[2][2] = lk->sb; cols[3][0] = lk->pr; cols[3][1] = lk->pg; cols[3][2] = lk->pb; cols[4][0] = lk->hr; cols[4][1] = lk->hg; cols[4][2] = lk->hb;
    cols[5][0] = 4; cols[5][1] = 3; cols[5][2] = 3; cols[6][0] = 2; cols[6][1] = 2; cols[6][2] = 3; cols[7][0] = 20; cols[7][1] = 20; cols[7][2] = 20; build_lut((const U8 (*)[3])cols, fl, 0);
    int flip; int k = dir8(yaw, &flip, 0); int frame = down ? 5 : (speed > 0.01f ? 1 + (((int)(walk / 1.5707963f + 0.5f)) & 3) : 0); float xs = (lk->extra & 4) ? 1.25f : 1.0f; int ay = down ? PEO_LIE_AY : PEO_AY;
    const U8 *body = art_people + (k * 6 + frame) * (PEO_W * PEO_H); spr_idx(body, PEO_W, PEO_H, PEO_W / 2, ay, x, 0, z, PEO_PPM, 0, LUTS, xs);
    if (down) return;
    if (lk->style == 0) spr_idx(art_hair0 + k * (OV_W * OV_H), OV_W, OV_H, PEO_W / 2 - OV_X0, ay, x, 0, z, PEO_PPM, 0, LUTS, xs);
    else if (lk->style == 1) spr_idx(art_hair1 + k * (OV_W * OV_H), OV_W, OV_H, PEO_W / 2 - OV_X0, ay, x, 0, z, PEO_PPM, 0, LUTS, xs);
    else if (lk->style == 3) spr_idx(art_hair3 + k * (OV_W * OV_H), OV_W, OV_H, PEO_W / 2 - OV_X0, ay, x, 0, z, PEO_PPM, 0, LUTS, xs);
    if (lk->extra & 1) spr_idx(art_beard + k * (OV_W * OV_H), OV_W, OV_H, PEO_W / 2 - OV_X0, ay, x, 0, z, PEO_PPM, 0, LUTS, xs);
    if (lk->extra & 2) spr_idx(art_glass + k * (OV_W * OV_H), OV_W, OV_H, PEO_W / 2 - OV_X0, ay, x, 0, z, PEO_PPM, 0, LUTS, xs);
}
static void car_sprite(const Car *c)
{
    float zz = (c->x - camx) * Fx + (c->z - camz) * Fz; if (zz < 1.0f || zz > 130) return; int fl = fog_lv(zz); U8 cols[16][3]; memset(cols, 0, sizeof cols); int night = night_f > 0.3f;
    int r = CARCOL[c->color][0], g = CARCOL[c->color][1], b = CARCOL[c->color][2]; if (c->cop) { r = 3; g = 3; b = 5; }
    cols[1][0] = r; cols[1][1] = g; cols[1][2] = b; cols[2][0] = 5; cols[2][1] = 9; cols[2][2] = 14; cols[3][0] = 3; cols[3][1] = 3; cols[3][2] = 4; cols[4][0] = 22; cols[4][1] = 22; cols[4][2] = 24;
    cols[5][0] = night ? 31 : 27; cols[5][1] = night ? 30 : 27; cols[5][2] = night ? 22 : 20; cols[6][0] = (c->speed < -0.5f || (night)) ? 27 : 16; cols[6][1] = 3; cols[6][2] = 3; cols[7][0] = 3; cols[7][1] = 3; cols[7][2] = 5; cols[8][0] = 27; cols[8][1] = 27; cols[8][2] = 28;
    int ph = (frames >> 3) & 1; cols[9][0] = ph ? 31 : 9; cols[9][1] = 2; cols[9][2] = 2; cols[10][0] = 2; cols[10][1] = ph ? 8 : 4; cols[10][2] = ph ? 12 : 31; build_lut((const U8 (*)[3])cols, fl, (1u << 5) | (1u << 6) | (1u << 9) | (1u << 10));
    int flip; int k = dir8(PI_H / 2 - c->a, &flip, 1); const U8 *src = (c->cop ? art_car_cop : (c->kindc ? art_car_pickup : art_car_sedan)) + k * (CAR_W * CAR_H);
    spr_idx(src, CAR_W, CAR_H, CAR_W / 2, CAR_AY, c->x, c->hop, c->z, c->kindc && !c->cop ? CAR_PPM * 0.96f : CAR_PPM, flip, LUTS, 1.0f);
}

/* ---------- beacon for the current story beat ---------- */
static void marker_draw(void)
{
    float tx, tz; if (!beat_target(&tx, &tz)) return; float sx0, sy0, z0, sx1, sy1, z1; if (!proj_pt(tx, 0, tz, &sx0, &sy0, &z0) || !proj_pt(tx, 14, tz, &sx1, &sy1, &z1)) return; if (z0 > 150) return;
    int pulse = 18 + (int)(6 * f_sin(frames * 0.1f)); int top = (int)sy1 < 0 ? 0 : (int)sy1;
    for (int y = top; y < (int)sy0 && y < VH; y++) { int a = 5 + (int)((y - top) * 7 / (sy0 - top + 1)); for (int dx = -1; dx <= 1; dx++) add_px((int)sx0 + dx, y, a * (dx == 0 ? 2 : 1), a * (dx == 0 ? 2 : 1) * 3 / 4, 0); }
    glow_disc((int)sx0, (int)sy0, (int)(2.4f * EYE_FOC / z0), (int)(0.7f * EYE_FOC / z0) + 1, pulse, pulse * 3 / 4, 2, 26);
    glow_disc((int)sx1, (int)sy1, (int)(0.9f * EYE_FOC / z1) + 2, (int)(0.9f * EYE_FOC / z1) + 2, 31, 26, 4, 24);
}
static int lamp_list[64][2]; static int n_lamps;

#define PMARK(i) ((void)0)
static void scene_render(void)
{
    PMARK(0);
    if (!gfx_ready) gfx_init();
    float lx, lz, shx = 0, shy = 0, shz = 0;
    if (shake_t > 0) { float k = shake_t * shake_t; shx = f_sin(frames * 3.3f) * 0.22f * k; shy = f_sin(frames * 4.7f) * 0.10f * k; shz = f_cos(frames * 2.1f) * 0.22f * k; }
    if (view_first && !title_mode && room < 0)
    {   /* first person: the camera sits at the player's eyes (in a car: the driver's seat) and looks where they face */
        float ey = in_car >= 0 ? 1.25f : 1.7f, fw = in_car >= 0 ? 0.3f : 0.25f; hide_player = 1;
        lx = p_x + f_sin(cam_yaw) * fw; lz = p_z + f_cos(cam_yaw) * fw; cam_set(lx + shx, ey + shy, lz + shz, cam_yaw, -0.03f);
    }
    else {
    float cb = CAM_BACK + (in_car >= 0 ? 2.0f : 0); while (cb > 1.5f && blocked(p_x - f_sin(cam_yaw) * cb, p_z - f_cos(cam_yaw) * cb, 0.5f)) cb -= 0.5f; hide_player = cb < 2.6f && in_car < 0;
    lx = p_x - f_sin(cam_yaw) * cb; lz = p_z - f_cos(cam_yaw) * cb; cam_set(lx + shx, CAM_UP * (0.55f + 0.45f * cb / CAM_BACK) + (in_car >= 0 ? 0.6f : 0) + shy, lz + shz, cam_yaw, -0.24f);
    }
    light_update(); { float cp = f_sqrt(Fx * Fx + Fz * Fz); YH = VH / 2 + EYE_FOC * (Fy / cp); } night_on_ = night_f > 0.25f;
    PMARK(1); draw_sky_new(cam_yaw); PMARK(2); draw_floor(); PMARK(3);
    int pcx = (int)floori(lx / CS), pcy = (int)floori(lz / CS), x0 = pcx - VIEW_CELLS, x1 = pcx + VIEW_CELLS, y0 = pcy - VIEW_CELLS, y1 = pcy + VIEW_CELLS; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 >= WORLD_W) x1 = WORLD_W - 1; if (y1 >= WORLD_H) y1 = WORLD_H - 1;
    float vr2 = (VIEW_CELLS * CS) * (VIEW_CELLS * CS); n_items = 0; n_lamps = 0;
    /* ground-level lighting that must sit under everything: lamp pools, headlight pools */
    { int fx16 = (int)(Fx * 16.0f), fz16 = (int)(Fz * 16.0f), rx16 = (int)(Rx * 16.0f), rz16 = (int)(Rz * 16.0f), lx16 = (int)(lx * 16.0f), lz16 = (int)(lz * 16.0f), cs16 = (int)(CS * 16.0f), vr2f = (int)(vr2 * 256.0f);
    for (int cy = y0; cy <= y1; cy++)
    {   int pz16 = cy * cs16 + (cs16 >> 1), dz16 = pz16 - lz16;
        for (int cx = x0; cx <= x1; cx++)
        {   int k = world_grid[cy][cx]; if (k < T_TREE || k == T_BUILDING || k == T_HOUSE) continue;
            int px16 = cx * cs16 + (cs16 >> 1), dx16 = px16 - lx16;
            int fw256 = dx16 * fx16 + dz16 * fz16;
            if ((fw256 >> 4) < -cs16) continue;
            if (dx16 * dx16 + dz16 * dz16 > vr2f) continue;
            if (fw256 > 0) { int lat = dx16 * rx16 + dz16 * rz16, lim = (fw256 >> 2) * 3 + 1024; if (lat > lim || lat < -lim) continue; }
            float px = px16 * (1.0f / 16.0f), pz = pz16 * (1.0f / 16.0f);
        switch (k)
        {   case T_TREE: add_item(IT_TREE, cx, cy, 0, px + (((cx * 5 + cy * 3) & 3) - 1.5f) * 0.4f, pz + (((cx * 3 + cy * 7) & 3) - 1.5f) * 0.4f, px, pz); break;
            case T_BUSH: add_item(IT_PROP, PS_BUSH, 0, 0, px, pz, px, pz); break;
            case T_BENCH: add_item(IT_PROP, PS_BENCH, 0, 0, px, pz, px, pz); break;
            case T_STAND: add_item(IT_PROP, PS_STAND, 0, 0, px, pz, px, pz); break;
            case T_LAMP: add_item(IT_PROP, PS_LAMP, 0, 0, px, pz, px, pz); if (night_f > 0.25f && n_lamps < 64) { lamp_list[n_lamps][0] = cx; lamp_list[n_lamps++][1] = cy; float a = night_f > 0.8f ? 1.0f : night_f * 1.25f; glow_world(px + 0.2f, 0.05f, pz, 6.0f, (int)(19 * a), (int)(15 * a), (int)(7 * a), 30, 0.30f); } break;
            case T_FENCE: add_item(IT_FENCE, cx, cy, 0, px, pz, px, pz); break;
            case T_BARRIER: add_item(IT_BOX, 0, cx, cy, px, pz, px, pz); break;
            case T_MISC: add_item(IT_BOX, 1, cx, cy, px, pz, px, pz); break;
        }
    } } }
    for (int i = 0; i < MAX_CARS; i++) if (cars[i].active) { const Car *c = &cars[i]; if (night_f > 0.25f || c->cop) { float s = f_sin(PI_H / 2 - c->a), co = f_cos(PI_H / 2 - c->a); glow_world(c->x + s * 7.0f, 0.05f, c->z + co * 7.0f, 6.0f, 17, 16, 11, 26, 0.35f); } }
    /* shadows */
    if (in_car < 0) shadow_quad(p_x, p_z, 0.45f, 0.35f, p_yaw, 1); for (int i = 0; i < MAX_PEDS; i++) if (peds[i].active) shadow_quad(peds[i].x, peds[i].z, 0.45f, 0.35f, PI_H / 2 - peds[i].a, 1);
    for (int i = 0; i < MAX_CARS; i++) if (cars[i].active) shadow_quad(cars[i].x, cars[i].z, 1.05f, 2.2f, PI_H / 2 - cars[i].a, 2);
    for (int cy = y0; cy <= y1; cy++) for (int cx = x0; cx <= x1; cx++) { int k = world_grid[cy][cx]; if (k == T_TREE) { float px = (cx + 0.5f) * CS, pz = (cy + 0.5f) * CS; shadow_quad(px + 0.6f, pz + 0.4f, 1.3f, 1.0f, 0, 1); } }
    /* buildings: one item per wall cell on every wall that faces the camera */
    for (int bi = 0; bi < BLD_N; bi++)
    {   const bld_t *b = &blds[bi]; float bx0 = b->x * CS, bz0 = b->y * CS, bx1 = bx0 + b->w * CS, bz1 = bz0 + b->h * CS; float ccx = (bx0 + bx1) * 0.5f - lx, ccz = (bz0 + bz1) * 0.5f - lz; if (ccx * ccx + ccz * ccz > 135.0f * 135.0f) continue;
        for (int side = 0; side < 4; side++)
        {   int vis = side == 0 ? camz > bz1 : side == 1 ? camz < bz0 : side == 2 ? camx < bx0 : camx > bx1; if (!vis) continue; int len = side < 2 ? b->w : b->h;
            for (int c = 0; c < len; c++) { float mx, mz; if (side == 0) { mx = bx0 + (c + 0.5f) * CS; mz = bz1; } else if (side == 1) { mx = bx0 + (c + 0.5f) * CS; mz = bz0; } else if (side == 2) { mx = bx0; mz = bz0 + (c + 0.5f) * CS; } else { mx = bx1; mz = bz0 + (c + 0.5f) * CS; }
                float ddx = mx - lx, ddz = mz - lz; if (ddx * Fx + ddz * Fz < -3.0f) continue; if (ddx * Rx + ddz * Rz > 0.95f * (ddx * Fx + ddz * Fz) + 9.0f) continue; if (ddx * Rx + ddz * Rz < -0.95f * (ddx * Fx + ddz * Fz) - 9.0f) continue; add_item(IT_BWALL, bi, side, c, 0, 0, mx, mz); }
            if (side == 0) add_item(IT_BSIGN, bi, 0, 0, 0, 0, (bx0 + bx1) * 0.5f, bz1 + 0.4f); }
    }
    for (int i = 0; i < HOUSE_N; i++) { float cx = houses[i][0] * CS + CS, cz = houses[i][1] * CS + CS, dx = cx - lx, dz = cz - lz; if (dx * dx + dz * dz > 110.0f * 110.0f) continue;
        float fw = dx * Fx + dz * Fz, lat = dx * Rx + dz * Rz; if (fw < -6.0f || lat > 0.9f * fw + 14.0f || lat < -0.9f * fw - 14.0f) continue; add_item(IT_HOUSE, i, 0, 0, 0, 0, cx, cz); }
    for (int i = 0; i < MAX_CARS; i++) if (cars[i].active && !(view_first && i == in_car) && dist3(cars[i].x, 1, cars[i].z) < 120) add_item(IT_CAR, i, 0, 0, 0, 0, cars[i].x, cars[i].z);
    for (int i = 0; i < MAX_PEDS; i++) if (peds[i].active && dist3(peds[i].x, 1, peds[i].z) < 100) add_item(IT_PED, i, 0, 0, 0, 0, peds[i].x, peds[i].z);
    add_item(IT_NAMED, 0, 0, 0, 0, 0, (SPOT_STEVE_X + 0.5f) * CS, (SPOT_STEVE_Y + 0.5f) * CS); add_item(IT_NAMED, 1, 0, 0, 0, 0, (SPOT_MH_STAND_X + 0.5f) * CS, (SPOT_MH_STAND_Y + 1.6f) * CS);
    if (in_car < 0 && !title_mode && !hide_player) add_item(IT_PLAYER, 0, 0, 0, 0, 0, p_x, p_z);
    for (int i = 0; i < FX_N; i++) if (fx[i].life > 0) add_item(IT_FX, i, 0, 0, 0, 0, fx[i].x, fx[i].z);
    PMARK(4);
    /* sort far to near (shell sort: stable enough, no allocation) */
    for (int gap = n_items / 2; gap > 0; gap /= 2) for (int i = gap; i < n_items; i++) { Item t = items[i]; int j = i; while (j >= gap && items[j - gap].z < t.z) { items[j] = items[j - gap]; j -= gap; } items[j] = t; }
    PMARK(5);
    for (int i = 0; i < n_items; i++)
    {   const Item *it = &items[i];
        switch (it->type)
        {   case IT_BWALL: draw_bwall(it->a, it->b, it->c); break;
            case IT_BSIGN: draw_bsign(it->a); break;
            case IT_HOUSE: draw_house(it->a); break;
            case IT_TREE: { int cx = it->a, cy = it->b; unsigned h = hashu(cx, cy); int var = (h & 7) < 4 ? PS_TREE_FIR : (h & 7) < 7 ? PS_TREE_OAK : PS_TREE_MAPLE; float sc = 0.85f + ((cx + cy) & 3) * 0.1f; float zz = (it->x - camx) * Fx + (it->y - camz) * Fz; (void)zz;
                spr_col(art_prop_px + art_prop[var].off, art_prop[var].w, art_prop[var].h, art_prop[var].ay, it->x, 0, it->y, art_prop[var].ppm / sc, 0); } break;
            case IT_PROP: { int id = it->a; spr_col(art_prop_px + art_prop[id].off, art_prop[id].w, art_prop[id].h, art_prop[id].ay, it->x, 0, it->y, art_prop[id].ppm, 0); } break;
            case IT_BOX: if (it->a == 0) draw_box(it->x, it->y, 1.0f, CS * 0.5f, 1.0f, art_tex_barrier_i, art_tex_barrier_p, 1); else draw_box(it->x, it->y, 1.0f, 0.6f, 1.5f, art_tex_dumpster_i, art_tex_dumpster_p, 1); break;
            case IT_FENCE: wall(it->x + CS * 0.5f, it->y, it->x - CS * 0.5f, it->y, 0, 2.0f, art_tex_fence_i, art_tex_fence_p, 64, 64, 0, 1, 0, 1, 1, 0, WF_BOTH | WF_ALPHA); break;
            case IT_CAR: car_sprite(&cars[it->a]); break;
            case IT_PED: { const Ped *p = &peds[it->a]; float jx = p->cower > 0 ? f_sin(frames * 0.9f) * 0.06f : 0, jz = p->cower > 0 ? f_cos(frames * 1.3f) * 0.06f : 0;   /* a cowering body trembles */
                person_sprite(p->x + jx, p->z + jz, PI_H / 2 - p->a, p->anim, p->speed, &p->look, p->down); } break;
            case IT_NAMED: if (it->a == 0) person_sprite(it->x * 0 + (SPOT_STEVE_X + 0.5f) * CS, (SPOT_STEVE_Y + 0.5f) * CS, PI_H / 2, 0, 0, named_look("STEVE"), 0); else person_sprite((SPOT_MH_STAND_X + 0.5f) * CS, (SPOT_MH_STAND_Y + 1.6f) * CS, -PI_H / 2 + PI_H, 0, 0, named_look("REBECCA"), 0); break;
            case IT_PLAYER: person_sprite(p_x, p_z, p_yaw, p_walk, p_speed, &L_AUSTIN, p_down > 0); break;
            case IT_FX: fx_draw(&fx[it->a]); break;
        }
    }
    PMARK(6);
    /* glow pass: lamp bulbs, headlights, tail lights, sun glare, story beacon, vignette */
    for (int i = 0; i < n_lamps; i++) { float px = (lamp_list[i][0] + 0.5f) * CS + 0.62f, pz = (lamp_list[i][1] + 0.5f) * CS; float a = night_f > 0.8f ? 1.0f : night_f * 1.25f; glow_world(px, 5.55f, pz, 1.7f, (int)(24 * a), (int)(19 * a), (int)(9 * a), 30, 1.0f); }
    for (int i = 0; i < MAX_CARS; i++) if (cars[i].active)
    {   const Car *c = &cars[i]; float yw = PI_H / 2 - c->a, s = f_sin(yw), co = f_cos(yw), rx = co, rz = -s;
        if (night_f > 0.25f) for (int sgn = -1; sgn <= 1; sgn += 2) glow_world(c->x + s * 2.2f + rx * sgn * 0.62f, 0.7f, c->z + co * 2.2f + rz * sgn * 0.62f, 0.9f, 22, 21, 14, 28, 1.0f);
        for (int sgn = -1; sgn <= 1; sgn += 2) glow_world(c->x - s * 2.2f + rx * sgn * 0.62f, 0.7f, c->z - co * 2.2f + rz * sgn * 0.62f, 0.5f, 22, 2, 2, c->speed < -0.5f || night_f > 0.25f ? 24 : 8, 1.0f);
        if (c->cop) { int ph = (frames >> 3) & 1; glow_world(c->x - s * 0.2f - rx * 0.3f, 1.8f, c->z - co * 0.2f - rz * 0.3f, 2.2f, ph ? 28 : 4, 0, 0, 26, 1.0f); glow_world(c->x - s * 0.2f + rx * 0.3f, 1.8f, c->z - co * 0.2f + rz * 0.3f, 2.2f, 0, ph ? 2 : 6, ph ? 8 : 28, 26, 1.0f); }
    }
    if (sun_vis && night_f < 0.5f) { int cr = dusk_f > 0.2f ? 26 : 22, cg = dusk_f > 0.2f ? 15 : 22, cb = dusk_f > 0.2f ? 6 : 14; glow_disc((int)sun_sx, (int)sun_sy, 30, 30, cr, cg, cb, 20); }
    marker_draw();
#ifndef BM_RDPBLIT
    vignette(0);          /* on the N64 the vignette is drawn by the RDP (h_world_blit) */
#endif
    PMARK(7);
    poly_count = n_items; world_to_fb(); PMARK(8);
}
