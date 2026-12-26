// Friendship Bracelets DS visual effects.
//
// Screen layout (main engine, mode 5):
//   BG2  512x256 8bpp affine bitmap at 0x06000000 : pre-rendered sky panorama (fx_sky.bin), themed per hour/district
//   BG0  the 3D layer, priority 2                  : toon-shaded world, ink outlines, shadow volumes, fog, env spheres
//   BG1  8bpp text overlay, priority 1             : pre-rendered glint tiles (fx_shim.bin) warped per scanline by the HBlank IRQ
//   OBJ  foreground particles (fx_spr.bin)         : sparkles and petals over everything
// Note BG1 screen map sits at 0x0600F800, the last 2 KB of the sky bitmap (sky rows 248..255 are unused).
#include <string.h>
#include <math.h>
#include "fb.h"
#include "fs_data.h"
#include "fx_sky_bin.h"
#include "fx_pal_bin.h"
#include "fx_shim_bin.h"
#include "fx_env_bin.h"
#include "fx_spr_bin.h"

#define FX_SKY_MAIN   ((vu16 *)0x06000000)
#define FX_SHIM_TILES ((vu16 *)0x06020000)
#define FX_SHIM_MAP   ((vu16 *)0x0600F800)

int fx_toon_tex = 0;                  // replaced by the real id in fx_init
const s8 fx_sin[64] = { 0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 118, 122, 125, 127,
                        127, 127, 125, 122, 118, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
                        0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -118, -122, -125, -127,
                        -127, -127, -125, -122, -118, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12 };
static int env_tex = 0;
static u16 toon_pal[256] ALIGN(4);
static u8 toon_texels[64 * 64] ALIGN(4);
static u16 fog_tab[32] ALIGN(4);
static u16 hdma_tbl[2][288] ALIGN(4);
static u16 hdma_stage[192] ALIGN(4);
static int hdma_pend = 0;
static int hdma_on = 0;
static int oam_dirty = 0, spr_loaded = 0;
static int cap_on = 0;
static int sky_last_th = -1;

// ---------------------------------------------------------------------------------------------------- data
// toon palette constants for blocks FX_C_HEDGE.. (FX_BLDGS blocks come from fs_data)
static const u8 fx_const_rgb[FX_C_MAX - FX_C_HEDGE][3] = {
    { 46, 106, 54}, {110, 74, 58}, { 60, 62, 74}, { 66, 68, 80}, {250, 238, 176}, {150, 200, 226}, {160, 208, 232},
    {250, 214, 100}, {196, 190, 180}, {200, 196, 188}, {210, 206, 198}, { 90, 170, 225}, {180, 220, 240},
    { 96, 66, 40}, { 48, 110, 46}, { 66, 132, 56}, {244, 140, 180}, {156, 116, 74}, {140, 100, 62}, { 70, 70, 78},
    {246, 236, 220}, {150, 110, 96}, {250, 236, 240}, {236, 200, 214}, {250, 250, 246}, {250, 214, 90},
    { 62, 46, 78}, { 96, 72, 116}, {128, 96, 150}
};

// sky theme keys per time band: 0 day, 1 sunset, 2 dusk, 3 night, 4 dawn  (horizon, low, mid, zenith; 0..31)
static const u8 fx_theme_sky[5][4][3] = {
    { {31, 28, 22}, {27, 25, 31}, {15, 20, 31}, { 6, 11, 30} },
    { {31, 26, 16}, {31, 19, 25}, {19, 13, 31}, { 7,  9, 29} },
    { {31, 17, 24}, {25, 12, 30}, {11,  8, 27}, { 4,  4, 15} },
    { {13, 14, 31}, { 8,  9, 25}, { 4,  5, 15}, { 1,  2,  9} },
    { {31, 23, 25}, {30, 19, 30}, {18, 15, 31}, { 8, 10, 28} }
};
static const u8 fx_theme_misc[5][15] = {   // cloud hi, cloud lo, sun core, sun halo, hill base (RGB triplets)
    {31, 31, 31, 24, 22, 30, 31, 31, 26, 31, 29, 18, 20, 18, 28},
    {31, 31, 31, 17, 13, 26, 31, 31, 29, 30, 22, 18, 18, 16, 27},
    {29, 24, 30, 12,  9, 22, 31, 27, 28, 30, 16, 22, 13, 11, 22},
    {15, 16, 26,  6,  7, 16, 24, 27, 31, 12, 14, 28,  8,  8, 17},
    {31, 29, 28, 18, 14, 28, 31, 30, 29, 31, 22, 22, 16, 14, 25}
};
static const s8 fx_dist_tint[8][3] = {
    {0, 0, 0}, {2, 0, -1}, {0, 1, -1}, {-1, 0, 2}, {1, -1, 1}, {-1, 1, 0}, {1, 1, -1}, {-1, 0, 2}
};

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// HBlank handler: per scanline warp of the BG1 glint overlay (runs on every visible line while the overlay is on).
static void fx_hblank(void)
{
    if (!hdma_on) return;
    int y = REG_VCOUNT;
    if (y < 192) REG_BG1HOFS = hdma_tbl[0][y];
}

// ---------------------------------------------------------------------------------------------------- per-frame tick
// Call right after swiWaitForVBlank(): re-arms the BG1 HDMA table for the new frame and pushes the OAM shadow
// to hardware during VBlank. (A plain call is used instead of a VBlank IRQ handler.)
void fx_tick(void)
{
    if (hdma_pend) {
        for (int y = 0; y < 192; y++) hdma_tbl[0][y] = hdma_stage[y];   // safe: this runs during VBlank
        hdma_pend = 0;
    }
    if (oam_dirty) { oamUpdate(&oamMain); oam_dirty = 0; }
}

// ---------------------------------------------------------------------------------------------------- init
static void fx_norm_layers(void)
{
    REG_BG2CNT = 0x8083;                               // 512x256 8bpp bitmap, priority 3
    REG_BG1CNT = 1 | (8 << 2) | (31 << 8) | BIT(7);    // tiles at 0x06020000, map at 0x0600F800, 8bpp, priority 1
    REG_BG0CNT = 2;                                    // 3D layer priority 2
    REG_BG2PA = 0x100; REG_BG2PD = 0x100; REG_BG2PB = 0; REG_BG2PC = 0;
    REG_BG2X = 0; REG_BG2Y = 0; REG_BG1HOFS = 0; REG_BG1VOFS = 0;
}

void fx_layers_reload(void)
{
    // VRAM writes from the ARM9 must be 16 or 32 bit wide (byte stores to VRAM are ignored)
    const u8 *src = (const u8 *)fx_sky_bin;
    int n = 512 * 248 / 2;
    for (int i = 0; i < n; i++)
        FX_SKY_MAIN[i] = (u16)(src[i * 2] | (src[i * 2 + 1] << 8));
    src = (const u8 *)fx_shim_bin;
    for (int i = 0; i < 4096 / 2; i++)
        FX_SHIM_TILES[i] = (u16)(src[i * 2] | (src[i * 2 + 1] << 8));
    src = (const u8 *)fx_shim_bin + 4096;
    for (int i = 0; i < 1024; i++)
        FX_SHIM_MAP[i] = (u16)(src[i * 2] | (src[i * 2 + 1] << 8));
    src = (const u8 *)fx_pal_bin;
    for (int i = 0; i < 256; i++)
        BG_PALETTE[i] = (u16)(src[i * 2] | (src[i * 2 + 1] << 8));
    sky_last_th = -1;
}

void fx_init(void)
{
    // --- main engine layers: 3D between the sky bitmap (back) and the glint overlay + sprites (front)
    videoSetMode(MODE_5_3D | DISPLAY_SPR_ACTIVE | DISPLAY_BG2_ACTIVE | DISPLAY_BG1_ACTIVE);
    fx_norm_layers();
    fx_layers_reload();

     // --- toon atlas: 64x64 RGB256, 4x4 px blocks, block k at texel centre ((k&15)*4+2, (k>>4)*4+2)
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++)
            toon_texels[y * 64 + x] = (u8)((y >> 2) * 16 + (x >> 2));
    for (int i = 0; i < 256; i++) toon_pal[i] = 0;
    for (int i = 0; i < 54; i++) {
        toon_pal[i * 2] = RGB15(FB_BLDGS[i].r >> 3, FB_BLDGS[i].g >> 3, FB_BLDGS[i].b >> 3);
        toon_pal[i * 2 + 1] = RGB15(FB_BLDGS[i].rr >> 3, FB_BLDGS[i].rg >> 3, FB_BLDGS[i].rb >> 3);
    }
    for (int i = FX_C_HEDGE; i < FX_C_MAX; i++)
        toon_pal[i] = RGB15(fx_const_rgb[i - FX_C_HEDGE][0] >> 3, fx_const_rgb[i - FX_C_HEDGE][1] >> 3,
                            fx_const_rgb[i - FX_C_HEDGE][2] >> 3);
    glGenTextures(1, &fx_toon_tex);
    glBindTexture(0, fx_toon_tex);
    glTexImage2D(0, 0, GL_RGB256, 64, 64, 0, TEXGEN_TEXCOORD, toon_texels);
    glColorTableEXT(0, 0, 256, 0, 0, toon_pal);

    // --- toon ramp: 0..11 shadow, 12..23 mid, 24..31 light (multiplier only: colour comes from the texture)
    {
        static u16 ramp[32] ALIGN(4);
        for (int i = 0; i < 32; i++) {
            if (i < 12) ramp[i] = RGB15(14, 12, 19);
            else if (i < 24) ramp[i] = RGB15(22, 21, 27);
            else ramp[i] = RGB15(31, 30, 31);
        }
        DC_FlushRange(ramp, sizeof(ramp));
        glSetToonTable(ramp);
        glDisable(GL_TOON_HIGHLIGHT);  // DISP3DCNT bit 1 = 0: toon table lookup (1 would be highlight mode)
    }

    // --- spherical environment map (matcap) for chrome / glass reflections
    glGenTextures(1, &env_tex);
    glBindTexture(0, env_tex);
    glTexImage2D(0, 0, GL_RGBA, TEXTURE_SIZE_64, TEXTURE_SIZE_64, 0,
                 TEXGEN_NORMAL | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T, fx_env_bin);
    glBindTexture(0, fx_toon_tex);

    // --- fog: W-buffered depth (w = distance in DS units * 8): start 20 (=2.5 units), full at ~58 (=7.25 units)
    glFogShift(9);
    glFogOffset(18);
    for (int i = 0; i < 32; i++) {
        int v = (i - 1) * 7;
        fog_tab[i] = (u16)(v < 0 ? 0 : (v > 127 ? 127 : v));
        glFogDensity(i, fog_tab[i]);           // boundary[0] = 20 (2.5 DS units = 10 m), full fog at boundary[18] = 56 (28 m)
    }
    glEnable(GL_FOG);

    // --- foreground particle sprites: 16 colour palette + two 16x16 sprites (8 tiles 1D_32 mapping)
    oamInit(&oamMain, SpriteMapping_1D_32, false);
    {
        const u8 *s = (const u8 *)fx_spr_bin;
        for (int i = 0; i < 8; i++)   // 16 colour entries = 8 packed 32 bit writes (u16 stores would only fill the even entries)
            ((vu32 *)SPRITE_PALETTE)[i] = s[i * 4] | (s[i * 4 + 1] << 8) | (s[i * 4 + 2] << 16) | ((u32)s[i * 4 + 3] << 24);
        s += 32;
        for (int i = 0; i < 64; i++) {
            u32 w = s[i * 4] | (s[i * 4 + 1] << 8) | (s[i * 4 + 2] << 16) | ((u32)s[i * 4 + 3] << 24);
            ((vu32 *)SPRITE_GFX)[i] = w;
        }
    }
    for (int i = 0; i < 24; i++) oamSetHidden(&oamMain, i, true);
    oamUpdate(&oamMain);
    spr_loaded = 1;

    // --- HBlank IRQ: rewrites BG1HOFS from the warp table on every scanline (per line offset, 192 lines/frame).
    // (A repeat DMA cannot be used here: libnds's glCallList uploads the display lists with DMA and waits for
    // every DMA channel to be idle, so a permanently running HBlank DMA would stall it.)
    for (int y = 0; y < 288; y++) hdma_tbl[0][y] = 0;
    irqSet(IRQ_HBLANK, fx_hblank);
    irqEnable(IRQ_HBLANK);

    // --- edge colours: 0 ink, 1 pulse gold, 2 prompt glow, 3 env rim, 4 pink, rest ink
    for (int i = 0; i < 8; i++) glSetOutlineColor(i, RGB15(2, 1, 4));
    glSetOutlineColor(0, RGB15(2, 1, 4));
    glSetOutlineColor(3, RGB15(20, 16, 28));
    glSetOutlineColor(4, RGB15(31, 14, 24));

}

// ---------------------------------------------------------------------------------------------------- sky theme
static u16 mix15(const int a[3], const int b[3], int f)   // f = 0..256
{
    int r = (a[0] * (256 - f) + b[0] * f) >> 8;
    int g = (a[1] * (256 - f) + b[1] * f) >> 8;
    int bl = (a[2] * (256 - f) + b[2] * f) >> 8;
    return RGB15(clampi(r, 0, 31), clampi(g, 0, 31), clampi(bl, 0, 31));
}

void fx_set_sky(int district, int hour)
{
    int th = (hour < 5 || hour >= 22) ? 3 : hour < 7 ? 4 : hour < 17 ? 0 : hour < 19 ? 1 : 2;
    if (th == sky_last_th) return;
    sky_last_th = th;
    int d = district & 7;
    int key[4][3];
    for (int k = 0; k < 4; k++)
        for (int c = 0; c < 3; c++)
            key[k][c] = clampi(fx_theme_sky[th][k][c] + fx_dist_tint[d][c], 0, 31);
    for (int i = 0; i < 48; i++) {
        int t = i * 3;                      // 0..141 over three segments
        int seg = t / 48, f = (t % 48) * 256 / 48;
        if (seg > 2) { seg = 2; f = 256; }
        BG_PALETTE[i] = mix15(key[seg], key[seg + 1], f);
    }
    const u8 *m = fx_theme_misc[th];
    for (int i = 0; i < 8; i++) {
        int f = i * 256 / 7;
        BG_PALETTE[48 + i] = mix15((const int[]){m[0], m[1], m[2]}, (const int[]){m[3], m[4], m[5]}, f);
    }
    BG_PALETTE[56] = RGB15(m[9] >> 1, m[10] >> 1, m[11] >> 1);       // halo edge
    BG_PALETTE[57] = mix15((const int[]){m[9], m[10], m[11]}, (const int[]){m[6], m[7], m[8]}, 128);
    BG_PALETTE[58] = RGB15(m[6] * 15 >> 5, m[7] * 15 >> 5, m[8] * 15 >> 5);   // disc rim
    BG_PALETTE[59] = RGB15(m[6], m[7], m[8]);                        // disc core
    for (int i = 0; i < 4; i++) {
        int mul = 256 - i * 60;             // hills 100%, 76%, 53%, 29%
        BG_PALETTE[60 + i] = RGB15(clampi((m[12] * mul >> 8) + fx_dist_tint[d][0], 0, 31),
                                   clampi((m[13] * mul >> 8) + fx_dist_tint[d][1], 0, 31),
                                   clampi((m[14] * mul >> 8) + fx_dist_tint[d][2], 0, 31));
    }
    // fog colour = horizon band, slightly warmed toward the low band
    glFogColor(clampi((key[0][0] * 2 + key[1][0]) / 3, 0, 31), clampi((key[0][1] * 2 + key[1][1]) / 3, 0, 31),
               clampi((key[0][2] * 2 + key[1][2]) / 3, 0, 31), 31);
}

void fx_sky_scroll(int x)
{
    REG_BG2X = (u32)((x & 511) << 8);
    REG_BG2Y = 0;
}

void fx_sky_clear(void)
{
    int th = sky_last_th < 0 ? 1 : sky_last_th;
    const u8 *k = fx_theme_sky[th][2];
    glClearColor(clampi(k[0], 0, 31), clampi(k[1], 0, 31), clampi(k[2], 0, 31), 31);
}

// ---------------------------------------------------------------------------------------------------- shimmer + HDMA
void fx_shimmer(int enable, int frame, int yscroll)
{
    if (!enable) {
        hdma_on = 0;
        REG_DISPCNT &= ~DISPLAY_BG1_ACTIVE;
        return;
    }
    REG_DISPCNT |= DISPLAY_BG1_ACTIVE;
    REG_BG1VOFS = (u16)(yscroll & 255);
    // Integer sine table (1/64 turn, 16.16 phase): the two waves cost 384 table lookups instead of 384 sinf() calls
    // on the 67 MHz ARM9 (soft-float), which was a large slice of the frame in town and in the creator.
    u32 f1 = (u32)frame * 60082u, f2 = (u32)frame * (0u - 86785u);
    for (int y = 0; y < 192; y++) {
        int s1 = fx_sin[((f1 + (u32)y * 113489u) >> 16) & 63];
        int s2 = fx_sin[((f2 + (u32)y * 273708u) >> 16) & 63];
        hdma_stage[y] = (u16)(((6 * s1 + 3 * s2 + 1081) >> 7) & 255);   // horizontal shift per scanline
    }
    hdma_on = 1;
    hdma_pend = 1;
}

// ---------------------------------------------------------------------------------------------------- particles
void fx_particles(int count, int frame)
{
    if (!spr_loaded) return;
    if (count > 24) count = 24;
    for (int i = 0; i < 24; i++) {
        if (i >= count) { oamSetHidden(&oamMain, i, true); continue; }
        int sp = 1 + (i % 3);
        int wx = (fx_sin[(((u32)frame * 23365u + (u32)i * 1134890u) >> 16) & 63] * 9) >> 7;
        int wy = (fx_sin[(((u32)frame * 33379u + (u32)i * 667580u) >> 16) & 63] * 5) >> 7;
        int x = (i * 73 + frame * sp + wx) % 288;
        if (x < 0) x += 288;
        x -= 16;
        int y = (i * 47 + frame * (1 + (i & 1)) + wy) % 224;
        if (y < 0) y += 224;
        y -= 16;
        int petal = (i % 5) == 4;
        oamSet(&oamMain, i, x, y, 0, 0, SpriteSize_16x16, SpriteColorFormat_16Color,
               (u16 *)((u8 *)SPRITE_GFX + (petal ? 128 : 0)), -1, false, false, false, (i >> 1) & 1, false);
    }
    oam_dirty = 1;
}

// ---------------------------------------------------------------------------------------------------- edge colours
void fx_edge_colors(int frame)
{
    int g1 = 20 + ((10 * fx_sin[((u32)frame * 146868u >> 16) & 63]) >> 7);        // pulsing gold (poly ids 8..15)
    int b2 = 18 + ((6 * fx_sin[((u32)frame * 206950u >> 16) & 63]) >> 7);          // prompt glow (ids 16..23)
    glSetOutlineColor(1, RGB15(31, g1, 2));
    glSetOutlineColor(2, RGB15(31, 22 + (b2 >> 1), b2));
}

// ---------------------------------------------------------------------------------------------------- env mapping
void fx_env_sphere(float x, float y, float z, float rad, int spin)
{
    static const s16 envpts[7][3] = {
        {0, 64, 0}, {57, 20, 0}, {35, -52, 0}, {-35, -52, 0}, {-57, 20, 0}, {20, 20, 55}, {-20, 20, -55}
    };
    static const u8 envidx[6][3] = { {0, 1, 5}, {1, 2, 5}, {2, 3, 5}, {3, 4, 5}, {4, 0, 5}, {1, 0, 6} };
    if (!env_tex) return;
    float k = rad * SC / 64.0f;
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    {
        GLvector ts = { 64 << 16, -64 << 16, 1 << 16 };
        glScalev(&ts);
    }
    glRotateY((float)spin);
    glMatrixMode(GL_MODELVIEW);
    glColor3b(255, 255, 255);
    glBindTexture(0, env_tex);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(FX_ID_ENV));
    glMaterialf(GL_EMISSION, RGB15(31, 31, 31));
    glPushMatrix();
    glTranslatef(x * SC, y * SC, z * SC);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 3; j++) {
            const s16 *p = envpts[envidx[i][j]];
            glNormal3f(p[0] / 64.0f, p[1] / 64.0f, p[2] / 64.0f);
            glVertex3f(p[0] * k, p[1] * k, p[2] * k);
        }
    }
    glEnd();
    glPopMatrix(1);
    glMaterialf(GL_EMISSION, RGB15(1, 1, 2));
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glBindTexture(0, 0);
}

// ---------------------------------------------------------------------------------------------------- shadow volumes
void fx_shadow_begin(void)
{
    glPolyFmt(POLY_ALPHA(20) | POLY_CULL_NONE | POLY_ID(40));
}

void fx_shadow_person(float cx, float cz, float hw, float h)
{
    fx_shadow_box(cx, cz, hw, h, 1.25f * h, 1.0f * h, 0.80f * h);
}

// Convex hull of a box (8 points) and its extruded copy along the light direction (8 more). 1 bit stencil:
// pass 1 (cull front, ID 0, increment) then pass 2 (no culling, ID != 0, decrement) leave non-zero pixels only
// where the hull is in front of an opaque surface. glFlush(GL_TRANS_MANUALSORT) draws the two passes in order.
// The hull faces depend only on the box / extrusion shape, so they are found once per shape (float math is
// software on the ARM9) and cached as index triples: every frame only transforms 16 points and draws the faces.
// A triple is dropped when a coplanar earlier point exists: the box has 4 points per face, so the raw triple
// loop would emit every face four times and break the 1 bit stencil count.
typedef struct { float hw, h, ex, ey, ez; u8 f[96][3]; int nf; } FxHull;
static FxHull hull_cache[6];
static int hull_n;

void fx_shadow_box(float cx, float cz, float hw, float h, float ex, float ey, float ez)
{
    float px[16], py[16], pz[16];
    int n = 0;
    for (int a = 0; a < 2; a++)
        for (int b = 0; b < 2; b++)
            for (int c = 0; c < 2; c++) {
                px[n] = cx + (a ? hw : -hw); py[n] = b ? h : 0.0f; pz[n] = cz + (c ? hw : -hw); n++;
            }
    for (int i = 0; i < 8; i++) { px[8 + i] = px[i] + ex; py[8 + i] = py[i] - ey; pz[8 + i] = pz[i] + ez; }
    n = 16;
    int c = -1;
    for (int i = 0; i < hull_n; i++)
        if (hull_cache[i].hw == hw && hull_cache[i].h == h && hull_cache[i].ex == ex && hull_cache[i].ey == ey &&
            hull_cache[i].ez == ez) { c = i; break; }
    if (c < 0) {
        if (hull_n >= 6) hull_n = 5;
        c = hull_n++;
        FxHull *H = &hull_cache[c];
        H->hw = hw; H->h = h; H->ex = ex; H->ey = ey; H->ez = ez; H->nf = 0;
        // local copy of the hull shape at the origin (the cached indices only depend on the shape)
        float qx[16], qy[16], qz[16];
        for (int i = 0; i < 8; i++) { qx[i] = px[i] - cx; qy[i] = py[i]; qz[i] = pz[i] - cz; }
        for (int i = 0; i < 8; i++) { qx[8 + i] = qx[i] + ex; qy[8 + i] = qy[i] - ey; qz[8 + i] = qz[i] + ez; }
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                for (int k = j + 1; k < n; k++) {
                    float ax = qx[j] - qx[i], ay = qy[j] - qy[i], az = qz[j] - qz[i];
                    float bx = qx[k] - qx[i], by = qy[k] - qy[i], bz = qz[k] - qz[i];
                    float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
                    if (nx * nx + ny * ny + nz * nz < 1e-8f) continue;
                    int pos = 0, neg = 0;
                    for (int m = 0; m < n; m++) {
                        if (m == i || m == j || m == k) continue;
                        float d = (qx[m] - qx[i]) * nx + (qy[m] - qy[i]) * ny + (qz[m] - qz[i]) * nz;
                        if (d > 1e-4f) pos++;
                        if (d < -1e-4f) neg++;
                    }
                    if (pos && neg) continue;                         // not a supporting plane of the hull
                    int onplane = 0;
                    for (int m = 0; m < i; m++) {
                        float d = (qx[m] - qx[i]) * nx + (qy[m] - qy[i]) * ny + (qz[m] - qz[i]) * nz;
                        if (d > -1e-3f && d < 1e-3f) { onplane = 1; break; }
                    }
                    if (onplane || H->nf >= 96) continue;             // coplanar with an earlier point: already sent
                    H->f[H->nf][0] = (u8)i;
                    H->f[H->nf][1] = (u8)(neg ? j : k);               // flipped winding for the DS stencil
                    H->f[H->nf][2] = (u8)(neg ? k : j);
                    H->nf++;
                }
    }
    FxHull *H = &hull_cache[c];
    glColor3b(0, 0, 0);
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 0) glPolyFmt(POLY_ALPHA(14) | POLY_CULL_FRONT | POLY_ID(0) | POLY_SHADOW);
        else glPolyFmt(POLY_ALPHA(14) | POLY_CULL_NONE | POLY_ID(40) | POLY_SHADOW);
        glBegin(GL_TRIANGLES);
        for (int k = 0; k < H->nf; k++) {
            int i = H->f[k][0], a = H->f[k][1], b = H->f[k][2];
            glVertex3f(px[i] * SC, py[i] * SC, pz[i] * SC);
            glVertex3f(px[a] * SC, py[a] * SC, pz[a] * SC);
            glVertex3f(px[b] * SC, py[b] * SC, pz[b] * SC);
        }
        glEnd();
    }
    glColor3b(255, 255, 255);
}

void fx_shadow_end(void)
{
    glColor3b(255, 255, 255);
}

// ---------------------------------------------------------------------------------------------------- prompt beacon
void fx_beacon(float x, float y, float z, int frame)
{
    glBindTexture(0, fx_toon_tex);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(FX_ID_PROMPT) | POLY_TOON_HIGHLIGHT);
    glPushMatrix();
    glTranslatef(x * SC, (y + 0.10f + 0.05f * (fx_sin[((u32)frame * 80110u >> 16) & 63] / 127.0f)) * SC, z * SC);
    glRotateY((float)frame * 3.0f);
    glScalef(0.055f, 0.075f, 0.055f);
    {
        static const s8 d[6][3] = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };
        static const u8 tri[8][3] = { {2,0,4}, {2,4,1}, {2,1,5}, {2,5,0}, {3,4,0}, {3,1,4}, {3,5,1}, {3,0,5} };
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < 8; i++) {
            if (i < 4) glColor3b(255, 0, 0); else glColor3b(180, 0, 0);   // light / mid toon band
            glTexCoord2t16(inttot16(10), inttot16(10));                    // FX_C_GOLD block
            for (int j = 0; j < 3; j++) {
                const s8 *p = d[tri[i][j]];
                glVertex3f(p[0], p[1], p[2]);
            }
        }
        glEnd();
    }
    glPopMatrix(1);
    glColor3b(255, 255, 255);
}

// ---------------------------------------------------------------------------------------------------- capture blur
int fx_capture_active(void) { return cap_on; }

void fx_capture_begin(u16 stage_col)
{
    if (cap_on) return;
    REG_DISPCAPCNT = 0;
    fx_shimmer(0, 0, 0);
    fx_particles(0, 0);
    vramSetBankD(VRAM_D_LCD);
    {
        vu32 *p = (vu32 *)0x06860000;
        u32 c = ((u32)stage_col << 16) | stage_col;
        for (int i = 0; i < 256 * 192 / 2; i++) p[i] = c;
    }
    videoSetMode(MODE_5_3D);
    REG_DISPCNT = (REG_DISPCNT & ~0x00030000u) | (2u << 16) | (3u << 18);    // VRAM display from block D (3 = VRAM D)
    REG_DISPCAPCNT = DCAP_BANK(DCAP_BANK_VRAM_D) | DCAP_SIZE(DCAP_SIZE_256x192) | DCAP_MODE(DCAP_MODE_BLEND) |
                     DCAP_SRC_A(DCAP_SRC_A_3DONLY) | DCAP_SRC_B(DCAP_SRC_B_VRAM) | DCAP_A(10) | DCAP_B(6);
    cap_on = 1;
}

void fx_capture_frame(void)
{
    if (cap_on) REG_DISPCAPCNT |= DCAP_ENABLE;    // captures the frame at the next line 0 (the one just flushed)
}

void fx_capture_end(void)
{
    if (!cap_on) return;
    REG_DISPCAPCNT = 0;
    cap_on = 0;
    REG_DISPCNT = (REG_DISPCNT & ~0x00030000u) | (1u << 16);
    vramSetBankD(VRAM_D_MAIN_BG_0x06000000);
    videoSetMode(MODE_5_3D | DISPLAY_SPR_ACTIVE | DISPLAY_BG2_ACTIVE | DISPLAY_BG1_ACTIVE);
    fx_norm_layers();
    fx_layers_reload();
}

// ---------------------------------------------------------------------------------------------------- dual screen panorama
// Same scheme as the libnds 3D_Both_Screens example: every frame renders the half for the screen that is the main
// LCD right now and captures it into the bank that LCD currently owns; the sub engine shows the other screen from
// the other bank (BG3 16-bit bitmap from bank C, or 12 64x64 bitmap sprites from bank D while D is SUB_SPRITE).
void fx_pano_enter(void)
{
    REG_DISPCAPCNT = 0;
    fx_shimmer(0, 0, 0);
    fx_particles(0, 0);
    videoSetMode(MODE_5_3D);      // main engine: 3D only (no sky bitmap, no overlay, no sprites)
    while (REG_DISPCAPCNT & DCAP_ENABLE) ;
    videoSetModeSub(MODE_5_2D | DISPLAY_SPR_ACTIVE);
    bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    oamInit(&oamSub, SpriteMapping_Bmp_2D_256, false);
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 4; x++) {
            int id = x + y * 4;
            oamSub.oamMemory[id].attribute[0] = ATTR0_BMP | ATTR0_SQUARE | (64 * y);
            oamSub.oamMemory[id].attribute[1] = ATTR1_SIZE_64 | (64 * x);
            oamSub.oamMemory[id].attribute[2] = ATTR2_ALPHA(1) | (8 * 32 * y) | (8 * x);
        }
    oamUpdate(&oamSub);
}

void fx_pano_frame(int top_main)
{
    while (REG_DISPCAPCNT & DCAP_ENABLE) ;
    if (top_main) {                  // render the upper half on the top screen, capture it into bank D
        lcdMainOnTop();
        vramSetBankD(VRAM_D_LCD);
        vramSetBankC(VRAM_C_SUB_BG);
        REG_DISPCAPCNT = DCAP_BANK(DCAP_BANK_VRAM_D) | DCAP_SIZE(DCAP_SIZE_256x192) | DCAP_MODE_A |
                         DCAP_SRC_A(DCAP_SRC_A_3DONLY) | DCAP_ENABLE;
    } else {                         // render the lower half on the bottom screen, capture it into bank C
        lcdMainOnBottom();
        vramSetBankC(VRAM_C_LCD);
        vramSetBankD(VRAM_D_SUB_SPRITE);
        REG_DISPCAPCNT = DCAP_BANK(DCAP_BANK_VRAM_C) | DCAP_SIZE(DCAP_SIZE_256x192) | DCAP_MODE_A |
                         DCAP_SRC_A(DCAP_SRC_A_3DONLY) | DCAP_ENABLE;
    }
}

void fx_pano_end(void)
{
    while (REG_DISPCAPCNT & DCAP_ENABLE) ;
    REG_DISPCAPCNT = 0;
    lcdMainOnTop();
    oamInit(&oamSub, SpriteMapping_1D_32, false);
    oamClear(&oamSub, 0, 128);
    oamUpdate(&oamSub);
    vramSetBankC(VRAM_C_SUB_BG);
    vramSetBankD(VRAM_D_MAIN_BG_0x06000000);
    videoSetModeSub(MODE_5_2D);
    bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    videoSetMode(MODE_5_3D | DISPLAY_SPR_ACTIVE | DISPLAY_BG2_ACTIVE | DISPLAY_BG1_ACTIVE);
    fx_norm_layers();
    fx_layers_reload();
}
