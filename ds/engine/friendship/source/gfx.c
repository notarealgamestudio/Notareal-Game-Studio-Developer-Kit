// Friendship Bracelets (DS) - 3D helpers taken from the ICW engine (ds/icw_source/source/arena.c):
// texture uploaders, the untextured shaded box, the display-list recorder pools, small PSG sound effects
// and a short PSG tune per district.
#include "fb.h"
#include "fs_data.h"
#include <string.h>

u32 frame;
int tex_fail;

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

void free_tex(int id)
{
    if (id > 0) glDeleteTextures(1, &id);
}

void poly(int alpha, int id) { PFMT(POLY_ALPHA(alpha) | POLY_CULL_NONE | POLY_ID(id)); }
void poly_toon(int id) { PFMT(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(id) | POLY_TOON_HIGHLIGHT); }
void poly_fog(int id) { PFMT(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(id) | POLY_FOG); }

// Cel-shaded box: one flat colour block of the toon atlas (fx_toon_tex), 3 band values chosen by face orientation.
// Bind the atlas with BIND(fx_toon_tex) and call poly_toon(id) before using it.
void tbox(float x0, float y0, float z0, float x1, float y1, float z1, int block)
{
    int tu = (block & 15) * 4 + 2, tv = (block >> 4) * 4 + 2;
    if (block < 0 || block > 255) { block = FX_C_WHITE; tu = (block & 15) * 4 + 2; tv = (block >> 4) * 4 + 2; }
    BEGIN(GL_QUADS);
    C(255, 0, 0);   T(tu, tv); V(x0, y1, z0); T(tu, tv); V(x1, y1, z0); T(tu, tv); V(x1, y1, z1); T(tu, tv); V(x0, y1, z1);;     // top   (band 31)
    C(184, 0, 0);   T(tu, tv); V(x0, y0, z1); T(tu, tv); V(x1, y0, z1); T(tu, tv); V(x1, y1, z1); T(tu, tv); V(x0, y1, z1);;     // front (band 23)
    C(184, 0, 0);   T(tu, tv); V(x0, y0, z0); T(tu, tv); V(x1, y0, z0); T(tu, tv); V(x1, y1, z0); T(tu, tv); V(x0, y1, z0);;     // back
    C(112, 0, 0);   T(tu, tv); V(x0, y0, z0); T(tu, tv); V(x0, y0, z1); T(tu, tv); V(x0, y1, z1); T(tu, tv); V(x0, y1, z0);;     // sides (band 14)
    C(112, 0, 0);   T(tu, tv); V(x1, y0, z0); T(tu, tv); V(x1, y0, z1); T(tu, tv); V(x1, y1, z1); T(tu, tv); V(x1, y1, z0);;
    END();
}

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

// ---- display-list pools (ICW arena.c)
u32 *g_rec;
u32 g_reclen, g_room;
u8 g_trunc;
static const u32 CHAR_WORDS = 60000;
static u32 char_pool[60000], char_used;
u32 town_geom_pool[48000]; static u32 town_used;
u32 preview_pool[9000]; static u32 preview_used;
u32 bench_pool[4096]; static u32 bench_used;
static u32 *cur_pool = char_pool, *cur_used = &char_used;
static u32 cur_cap = 60000;
/* NULL selects the big pool used by character models; another pool is used for district geometry, the creator
 * preview and the bracelet bench preview, each of which is reset (reused from the start) when it is rebuilt. */
void rec_pool(u32 *buf, u32 words)
{
    if (buf && words) {
        cur_pool = buf; cur_cap = words;
        cur_used = buf == town_geom_pool ? &town_used : buf == preview_pool ? &preview_used : buf == bench_pool ? &bench_used : &char_used;
    } else { cur_pool = char_pool; cur_used = &char_used; cur_cap = CHAR_WORDS; }
}
void rec_pool_reset(u32 *buf)
{
    if (!buf) char_used = 0;
    else if (buf == town_geom_pool) town_used = 0;
    else if (buf == preview_pool) preview_used = 0;
    else if (buf == bench_pool) bench_used = 0;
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

// ---- sound effects (PSG + noise over the ARM7 mailbox)
void sfx(int kind)
{
    switch (kind) {
    case SFX_STEP:  snd_play_noise(700, 12, 64); break;
    case SFX_UI:    snd_play_psg(1, 620, 24, 64); break;
    case SFX_OK:    snd_play_psg(2, 880, 28, 64); break;
    case SFX_BELL:  snd_play_psg(1, 330, 26, 64); break;
    case SFX_COIN: case SFX_CASH: snd_play_psg(0, 1320, 26, 64); break;
    case SFX_HAPPY: snd_play_psg(2, 660, 26, 64); snd_play_psg(2, 990, 26, 64); break;
    case SFX_SAD:   snd_play_psg(1, 220, 24, 64); break;
    case SFX_CRAFT: snd_play_psg(0, 520, 26, 64); snd_play_psg(1, 780, 24, 64); break;
    default: break;
    }
}

// ---- district music: a short looping PSG tune per district music name (lead + bass, channels 10 and 11)
extern void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
int fb_music_tune = -1;
static int m_step, m_timer, m_lead_ch = 10, m_bass_ch = 11;
typedef struct { u8 lead[32]; u8 bass[16]; u16 tempo; } FbTune;
// note = MIDI number, 0 = rest. 8 tunes keyed by the district "music" field: town, retail, arts, fashion, boardwalk, oldtown, mall, row.
static const FbTune TUNES[] = {
    { { 76, 79, 84, 79, 76, 79, 81, 79, 76, 79, 84, 86, 84, 81, 79, 76, 74, 76, 79, 76, 74, 76, 74, 72, 74, 76, 79, 84, 81, 79, 76, 0 },
      { 48, 0, 55, 0, 52, 0, 55, 0, 45, 0, 52, 0, 48, 0, 55, 0 }, 14 },                                       // town: bright plaza jingle
    { { 72, 72, 76, 79, 76, 72, 74, 76, 79, 79, 76, 74, 72, 74, 76, 72, 69, 72, 76, 74, 72, 69, 72, 74, 76, 79, 81, 79, 76, 74, 72, 0 },
      { 40, 0, 47, 0, 45, 0, 47, 0, 40, 0, 43, 0, 45, 0, 47, 0 }, 13 },                                       // retail: bouncy shop loop
    { { 69, 73, 76, 81, 76, 73, 69, 73, 76, 81, 84, 81, 76, 73, 71, 74, 79, 83, 79, 74, 71, 74, 76, 79, 81, 84, 81, 79, 76, 73, 69, 0 },
      { 45, 0, 52, 0, 49, 0, 52, 0, 43, 0, 50, 0, 45, 0, 52, 0 }, 16 },                                       // arts: airy minor waltz
    { { 74, 78, 81, 86, 81, 78, 74, 78, 81, 86, 88, 86, 81, 78, 76, 79, 83, 86, 83, 79, 76, 79, 81, 83, 86, 88, 86, 83, 81, 78, 74, 0 },
      { 50, 0, 57, 0, 54, 0, 57, 0, 48, 0, 55, 0, 50, 0, 57, 0 }, 15 },                                       // fashion: sleek high riff
    { { 79, 76, 72, 76, 79, 81, 84, 81, 79, 76, 72, 76, 74, 76, 79, 84, 81, 79, 76, 72, 74, 76, 79, 76, 72, 74, 76, 79, 76, 74, 72, 0 },
      { 44, 0, 51, 0, 48, 0, 51, 0, 41, 0, 48, 0, 44, 0, 51, 0 }, 14 },                                       // boardwalk: sunny surf tune
    { { 64, 67, 72, 67, 64, 67, 69, 67, 64, 67, 72, 74, 72, 69, 67, 64, 62, 64, 67, 64, 62, 64, 62, 60, 62, 64, 67, 72, 69, 67, 64, 0 },
      { 41, 0, 48, 0, 45, 0, 48, 0, 38, 0, 45, 0, 41, 0, 48, 0 }, 18 },                                       // oldtown: gentle music-box
    { { 77, 81, 84, 81, 77, 81, 79, 81, 84, 88, 86, 84, 81, 79, 77, 74, 77, 81, 84, 81, 77, 81, 79, 76, 79, 81, 84, 81, 79, 77, 74, 0 },
      { 46, 0, 53, 0, 50, 0, 53, 0, 43, 0, 50, 0, 46, 0, 53, 0 }, 13 },                                       // mall: bright indoor arcade pop
    { { 75, 79, 82, 87, 82, 79, 75, 79, 82, 87, 89, 87, 82, 79, 77, 80, 84, 87, 84, 80, 77, 80, 82, 84, 87, 89, 87, 84, 82, 79, 75, 0 },
      { 51, 0, 58, 0, 55, 0, 58, 0, 49, 0, 56, 0, 51, 0, 58, 0 }, 16 }                                        // row: late-night luxury lounge
};
static int tune_for(const char *name)
{
    if (!strcmp(name, "retail")) return 1;
    if (!strcmp(name, "arts")) return 2;
    if (!strcmp(name, "fashion")) return 3;
    if (!strcmp(name, "boardwalk")) return 4;
    if (!strcmp(name, "oldtown")) return 5;
    if (!strcmp(name, "mall")) return 6;
    if (!strcmp(name, "row")) return 7;
    return 0;
}
static int midi_hz(int n) { return (int)(440.0f * powf(2.0f, (n - 69) / 12.0f) + 0.5f); }
void fb_music(int tune)
{
    if (tune <= 0) { fb_music_tune = -1; return; }
    fb_music_tune = 0;
    // tune comes in as the district index: pick by that district's music name
    if (tune >= 1 && tune <= FB_DISTRICT_N) fb_music_tune = tune_for(FB_DISTRICTS[tune - 1].music);
    m_step = 0; m_timer = 0;
}
void fb_music_tick(void)
{
    if (fb_music_tune < 0) return;
    if (++m_timer < TUNES[fb_music_tune].tempo) return;
    m_timer = 0;
    const FbTune *t = &TUNES[fb_music_tune];
    int li = m_step & 31, bi = (m_step >> 1) & 15;
    if (t->lead[li]) snd_psg_ch(m_lead_ch, 2, midi_hz(t->lead[li]), 12, 64); else snd_psg_ch(m_lead_ch, 2, 0, 0, 64);
    if ((m_step & 1) == 0) { if (t->bass[bi]) snd_psg_ch(m_bass_ch, 1, midi_hz(t->bass[bi]), 16, 64); else snd_psg_ch(m_bass_ch, 1, 0, 0, 64); }
    m_step++;
}
void sfx_tick(void) { fb_music_tick(); }
