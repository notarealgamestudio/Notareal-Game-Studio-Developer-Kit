/* st_fx.h - crash effects for CONVENIENCE STORE 64: sparks, glass, smoke, dust and debris.
 * The sprites are built here at boot (no art files) and drawn with the same sprite path as the people and cars, so they
 * fog, tint and scale with the world. Used by the car, pedestrian and player collisions in store_game.h. */
#ifndef ST_FX_H
#define ST_FX_H
#define FX_N 64
enum { FX_SPARK, FX_GLASS, FX_SMOKE, FX_DUST, FX_CHUNK, FX_NSPR };
typedef struct { float x, y, z, vx, vy, vz, life, max_life, size; unsigned char spr, flip; } Fxp;
static Fxp fx[FX_N];
static U8 fx_px[FX_NSPR][16 * 16];
static U8 fx_col[FX_NSPR][16][3];
static int fx_ready;

static U8 fx_ix(int region, int shade) { if (shade < 0) shade = 0; if (shade > 15) shade = 15; return (U8)((region << 4) | shade); }
static void fx_init(void)
{
    static const U8 pal[FX_NSPR][3][3] = {
        { { 31, 27, 9 }, { 31, 31, 26 }, { 31, 12, 3 } },        /* spark: gold, white hot, orange */
        { { 26, 29, 31 }, { 31, 31, 31 }, { 13, 19, 26 } },      /* glass: pale blue, white, dark blue */
        { { 17, 17, 19 }, { 24, 24, 26 }, { 9, 9, 11 } },        /* smoke: grey */
        { { 20, 16, 11 }, { 25, 21, 15 }, { 12, 10, 7 } },       /* dust: tan */
        { { 10, 10, 11 }, { 15, 15, 17 }, { 4, 4, 5 } }          /* chunk: dark debris */
    };
    for (int s = 0; s < FX_NSPR; s++) for (int r = 0; r < 16; r++) for (int c = 0; c < 3; c++) fx_col[s][r][c] = (r >= 1 && r <= 3) ? pal[s][r - 1][c] : 0;
    memset(fx_px, 0, sizeof fx_px);
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++)
    {   int dx = x - 7, dy = y - 7, adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy, man = adx + ady, m = dx * dx + dy * dy;
        /* spark: a four-armed star with a white core */
        if (man <= 2) fx_px[FX_SPARK][y * 16 + x] = fx_ix(2, 14 - man);
        else if ((adx <= 1 && ady <= 6) || (ady <= 1 && adx <= 6)) fx_px[FX_SPARK][y * 16 + x] = fx_ix(man < 5 ? 2 : 1, 12 - man);
        /* glass: five shards */
        {   static const signed char gx[5] = { -4, 3, 0, -2, 4 }, gy[5] = { -3, -4, 2, 4, 2 };
            for (int s = 0; s < 5; s++) { int ex = dx - gx[s], ey = dy - gy[s], em = (ex < 0 ? -ex : ex) + (ey < 0 ? -ey : ey); if (em <= 1) fx_px[FX_GLASS][y * 16 + x] = fx_ix(em ? 1 : 2, 12 - em * 3); } }
        /* smoke: a ragged puff, lighter on top */
        if (m <= 34 && !(((x * 7 + y * 11) & 7) == 3 && m > 18)) fx_px[FX_SMOKE][y * 16 + x] = fx_ix(dy < -1 ? 2 : 1, 13 - (m >> 2));
        /* dust: a ragged ring */
        if (m <= 40 && m >= 12 && ((x * 5 + y * 3) & 3) != 0) fx_px[FX_DUST][y * 16 + x] = fx_ix(m < 22 ? 2 : 1, 13 - (m >> 2));
        /* chunk: three bits of bodywork */
        if ((adx <= 2 && ady <= 1) || (dx >= 2 && dx <= 5 && dy >= 2 && dy <= 4) || (dx <= -2 && dx >= -5 && dy >= 1 && dy <= 3)) fx_px[FX_CHUNK][y * 16 + x] = fx_ix(1, 12 - (m >> 2));
    }
    memset(fx, 0, sizeof fx);
    fx_ready = 1;
}
static void fx_clear(void) { memset(fx, 0, sizeof fx); }
static int fx_alive(void) { int n = 0; for (int i = 0; i < FX_N; i++) if (fx[i].life > 0) n++; return n; }
static int fx_free(void) { for (int i = 0; i < FX_N; i++) if (fx[i].life <= 0) return i; return -1; }
static void fx_one(int kind, float x, float y, float z, float spd, float up)
{
    int i = fx_free(); if (i < 0) return; Fxp *p = &fx[i];
    float a = rndf() * 6.2832f, v = spd * (0.4f + 0.6f * rndf());
    p->x = x; p->y = y; p->z = z;
    if (kind == FX_SMOKE || kind == FX_DUST)
    {   p->vx = f_cos(a) * v * 0.35f; p->vz = f_sin(a) * v * 0.35f; p->vy = up * (0.4f + 0.5f * rndf()); p->size = 0.45f + 0.35f * rndf(); p->life = p->max_life = 0.75f + 0.7f * rndf(); }
    else
    {   p->vx = f_cos(a) * v; p->vz = f_sin(a) * v; p->vy = up * (0.45f + 0.9f * rndf()); p->size = (kind == FX_GLASS ? 0.16f : kind == FX_CHUNK ? 0.2f : 0.28f) * (0.7f + 0.7f * rndf()); p->life = p->max_life = 0.45f + 0.45f * rndf(); }
    p->spr = (unsigned char)kind; p->flip = (unsigned char)rndi(2);
}
static void fx_burst(int kind, float x, float y, float z, int n, float spd, float up) { for (int i = 0; i < n; i++) fx_one(kind, x, y, z, spd, up); }
static void fx_sparks(float x, float y, float z, int n) { fx_burst(FX_SPARK, x, y, z, n, 7.0f, 4.5f); fx_burst(FX_CHUNK, x, y, z, n / 3 + 1, 5.0f, 3.0f); }
static void fx_crash(float x, float y, float z, int n)
{   fx_burst(FX_SPARK, x, y, z, n, 8.0f, 4.5f); fx_burst(FX_GLASS, x, y, z, n / 2 + 1, 4.5f, 3.5f); fx_burst(FX_CHUNK, x, y, z, n / 3 + 1, 5.5f, 3.0f); fx_burst(FX_SMOKE, x, y, z, n / 4 + 1, 1.2f, 1.0f); fx_burst(FX_DUST, x, 0.1f, z, n / 3 + 1, 2.2f, 1.4f); }
static void fx_update(void)
{
    if (!fx_ready) fx_init();
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < FX_N; i++)
    {   Fxp *p = &fx[i]; if (p->life <= 0) continue; p->life -= dt;
        int hard = p->spr == FX_SPARK || p->spr == FX_GLASS || p->spr == FX_CHUNK;
        if (hard) p->vy -= 20.0f * dt;
        else { p->vy += 1.5f * dt; p->vx *= 1.0f - 1.6f * dt; p->vz *= 1.0f - 1.6f * dt; p->size += 0.75f * dt; }
        p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt;
        if (hard && p->y < 0.03f) { p->y = 0.03f; p->vy = -p->vy * 0.32f; p->vx *= 0.5f; p->vz *= 0.5f; p->life -= 0.5f * dt; }
        if (p->life < 0) p->life = 0;
    }
}
#ifdef STORE_DS_GL
/* DS hardware-3D build: every particle is a small lit chip drawn through the 3D layer (no sprite rasteriser). */
static void fx_draw(const Fxp *p)
{
    if (p->life <= 0) return; float k = p->life / p->max_life; if (k > 1) k = 1;
    float size = p->size;
    if (p->spr == FX_SMOKE || p->spr == FX_DUST) size *= 1.75f - 0.75f * k;
    else if (k < 0.4f) size *= 0.55f + 0.45f * k / 0.4f;
    float d = dist3(p->x, p->y, p->z); if (d > 55.0f) return;
    const U8 *c = k > 0.6f ? fx_col[p->spr][2] : k > 0.25f ? fx_col[p->spr][1] : fx_col[p->spr][0];
    float s = size * 0.5f; if (s < 0.04f) s = 0.04f;
    if (p->spr == FX_SPARK || p->spr == FX_GLASS) { abox(p->x, p->y, p->z, s, s, s, c[0], c[1], c[2]); return; }
    abox(p->x, p->y + s, p->z, s, s * 0.9f, s, c[0], c[1], c[2]);
}
#else
/* One small lit palette per effect type and fog level (3 colours x 16 shades), cached like the people and car palettes.
 * Cheaper than build_lut(): 48 entries, not 240, which matters when a crash puts 30 sprites on screen. */
typedef struct { unsigned char spr, fl; unsigned ser; U16 lut[256]; } FxLut;
static FxLut fxc[16];
static U16 *fx_lut(int spr, int fl)
{
    unsigned h = (unsigned)(spr * 31 + fl * 7) & 15; FxLut *e = &fxc[h];
    if (e->spr == spr && e->fl == fl && e->ser == lu_serial) return e->lut;
    e->spr = (unsigned char)spr; e->fl = (unsigned char)fl; e->ser = lu_serial;
    const U16 *LR = LUr[0][fl], *LG = LUg[0][fl], *LB = LUb[0][fl];
    memset(e->lut, 0, sizeof e->lut);
    for (int r = 1; r <= 3; r++) for (int s = 0; s < 16; s++) { const U8 *c = fx_col[spr][r]; e->lut[(r << 4) | s] = (U16)(LR[c[0]] | LG[c[1]] | LB[c[2]]); }
    return e->lut;
}
static void fx_draw(const Fxp *p)
{
    if (p->life <= 0) return; float k = p->life / p->max_life; if (k > 1) k = 1;
    float size = p->size;
    if (p->spr == FX_SMOKE || p->spr == FX_DUST) size *= 1.75f - 0.75f * k;      /* smoke and dust grow as they rise */
    else if (k < 0.4f) size *= 0.55f + 0.45f * k / 0.4f;                          /* sparks and glass shrink as they die */
    spr_idx(fx_px[p->spr], 16, 16, 8, 8, p->x, p->y, p->z, 16.0f / size, p->flip, fx_lut(p->spr, fog_lv(dist3(p->x, p->y, p->z))), 1.0f);
}
#endif /* STORE_DS_GL */
#endif
