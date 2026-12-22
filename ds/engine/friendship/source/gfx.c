// Friendship Bracelets (DS) - 3D helpers taken from the ICW engine (ds/icw_source/source/arena.c):
// texture uploaders (16-bit, runtime-paletted and 16-colour facade maps), the untextured shaded box,
// the display-list recorder and small PSG sound effects.
#include "fb.h"

u32 frame;
int tex_fail;                                       // count of uploads that found no VRAM (debug)

// Textures are 16-bit, or paletted ('PT' header, 4/8 bpp) to save texture VRAM.
int load_tex(const void *data, int w, int h, int repeat)
{
    int id;
    glGenTextures(1, &id);
    BIND(id);
    int wrap = TEXGEN_TEXCOORD | (repeat ? (GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T) : 0), ok;
    const u8 *b = data;
    if (b[0] == 'P' && b[1] == 'T') {
        int bpp = b[2], n = bpp == 8 ? 256 : 16;
        if (b[3] & 1) wrap |= GL_TEXTURE_COLOR0_TRANSPARENT;
        ok = glTexImage2D(0, 0, bpp == 8 ? GL_RGB256 : GL_RGB16, w, h, 0, wrap, b + 4 + n * 2);
        glColorTableEXT(0, 0, n, 0, 0, (const u16 *)(b + 4));
    } else ok = glTexImage2D(0, 0, GL_RGBA, w, h, 0, wrap, data);
    if (!ok) tex_fail++;
    return id;
}

// Upload a runtime-painted 16-bit texture as 8-bit paletted when it has <= 256 colours (half the VRAM).
int load_tex_pal(const u16 *px, int w, int h, int repeat)
{
    static u16 pal[256] ALIGN(4);
    static u8 idx[64 * 64] ALIGN(4);
    if (w * h > (int)sizeof idx) return load_tex(px, w, h, repeat);
    int n = 0;
    for (int i = 0; i < w * h; i++) {
        u16 c = px[i] | BIT(15); int k = 0;
        while (k < n && pal[k] != c) k++;
        if (k == n) { if (n == 256) return load_tex(px, w, h, repeat); pal[n++] = c; }
        idx[i] = k;
    }
    int id;
    glGenTextures(1, &id);
    BIND(id);
    DC_FlushRange(idx, sizeof idx); DC_FlushRange(pal, sizeof pal);
    if (!glTexImage2D(0, 0, GL_RGB256, w, h, 0, TEXGEN_TEXCOORD | (repeat ? (GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T) : 0), idx)) tex_fail++;
    glColorTableEXT(0, 0, 256, 0, 0, pal);
    return id;
}

void poly(int alpha, int id) { PFMT(POLY_ALPHA(alpha) | POLY_CULL_NONE | POLY_ID(id)); }

// Untextured box with simple face shading.
void box(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b)
{
    BIND(0);
    BEGIN(GL_QUADS);
    C(r, g, b);           V(x0, y1, z0); V(x1, y1, z0); V(x1, y1, z1); V(x0, y1, z1);   // top
    C(r*3/4, g*3/4, b*3/4); V(x0, y0, z1); V(x1, y0, z1); V(x1, y1, z1); V(x0, y1, z1); // front
    V(x0, y0, z0); V(x1, y0, z0); V(x1, y1, z0); V(x0, y1, z0);                         // back
    C(r*3/5, g*3/5, b*3/5); V(x0, y0, z0); V(x0, y0, z1); V(x0, y1, z1); V(x0, y1, z0); // sides
    V(x1, y0, z0); V(x1, y0, z1); V(x1, y1, z1); V(x1, y1, z0);
    END();
}

// ---- display-list pool (ICW arena.c)
u32 *g_rec;
u32 g_reclen, g_room;
u8 g_trunc;
static const u32 CHAR_WORDS = 60000;
static u32 char_pool[60000], char_used;
u32 town_geom_pool[24000];
static u32 town_used;
static u32 *cur_pool = char_pool, *cur_used = &char_used;
static u32 cur_cap = 60000;
/* NULL selects the big pool used by character models; town_geom_pool (passed in) is the square's static geometry. */
void rec_pool(u32 *buf, u32 words)
{
    if (buf && words) { cur_pool = buf; cur_used = buf == town_geom_pool ? &town_used : &char_used; cur_cap = words; }
    else { cur_pool = char_pool; cur_used = &char_used; cur_cap = CHAR_WORDS; }
}
/* A list never writes past the end of its pool. When the pool is full the list is dropped and an empty
 * one is handed back (glCallList sends no commands for it), so the game can lose a model but not its memory. */
static const u32 empty_dl[1] = { 0 };
void rec_begin(void) { g_rec = cur_pool + *cur_used; g_reclen = 1; g_trunc = 0; g_room = *cur_used < cur_cap ? cur_cap - *cur_used : 0; }
const u32 *rec_end(void)
{
    const u32 *l = empty_dl;
    if (!g_trunc && g_room > 0) { g_rec[0] = g_reclen - 1; l = g_rec; *cur_used += g_reclen; }
    g_rec = NULL; g_trunc = 0; g_room = 0;
    return l;
}

// ---- small sound effects over the ARM7 mailbox (channels 12-14, the music engine's are not used yet)
void sfx(int kind)
{
    switch (kind) {
    case SFX_STEP: snd_play_noise(700, 14, 64); break;
    case SFX_UI:   snd_play_psg(1, 620, 26, 64); break;
    case SFX_OK:   snd_play_psg(2, 880, 30, 64); break;
    case SFX_BELL: snd_play_psg(1, 330, 28, 64); break;
    default: break;
    }
}
void sfx_tick(void) {}
