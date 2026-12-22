// Friendship Bracelets (DS) - base engine header. Derived from the ICW town engine (ds/icw_source/source/icw.h):
// the display-list recorder, the 3D character rig, the bitmap text layer and the sound/input mailbox wrappers.
#ifndef FB_H
#define FB_H
#include <nds.h>

// ---- sound (ds/engine/arm7 mailbox, snd.c)
void snd_enable(void);
int snd_play_sample(const void *data, int fmt, u32 bytes, int hz, int vol, int pan, int loop, int lp);
int snd_play_psg(int duty, int hz, int vol, int pan);
int snd_play_noise(int hz, int vol, int pan);
void snd_kill(int ch);
void snd_master(int vol);
void snd_input(void);
#define soundEnable() snd_enable()
#define soundPlaySample(d, f, n, hz, v, p, l, lp) snd_play_sample((d), (f), (n), (hz), (v), (p), (l), (lp))
#define soundPlayPSG(duty, hz, v, p) snd_play_psg((duty), (hz), (v), (p))
#define soundPlayNoise(hz, v, p) snd_play_noise((hz), (v), (p))
#define soundKill(ch) snd_kill(ch)
#include <math.h>

// World units are metres; DS vertices top out near +/-8, so geometry is scaled by 1/4.
#define SC 0.25f
#define MAT_Y 1.2f
#define HALF 3.0f

// Display-list recorder: while g_rec is set, the draw helpers append packed GPU commands instead of
// sending them, so static geometry is converted from floats once and replayed with glCallList().
extern u32 *g_rec;
extern u32 g_reclen;
extern u32 g_room;      // words left in the pool for the list being recorded
extern u8 g_trunc;      // a word did not fit: the list is dropped, never written past the pool
static inline void RW(u32 w) { if (g_rec) { if (g_reclen < g_room) g_rec[g_reclen++] = w; else g_trunc = 1; } }
static inline void REC(u32 cmd, u32 p) { RW(cmd); RW(p); }
static inline void V(float x, float y, float z)
{
    v16 X = floattov16(x * SC), Y = floattov16(y * SC), Z = floattov16(z * SC);
    if (g_rec) { RW(0x23); RW((u16)X | ((u32)(u16)Y << 16)); RW((u16)Z); }
    else glVertex3v16(X, Y, Z);
}
static inline void T(int u, int v)
{
    if (g_rec) REC(0x22, (u16)inttot16(u) | ((u32)(u16)inttot16(v) << 16));
    else glTexCoord2t16(inttot16(u), inttot16(v));
}
static inline void C(int r, int g, int b)
{
    r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; b = b > 255 ? 255 : b;
    if (g_rec) REC(0x20, RGB15(r >> 3, g >> 3, b >> 3));
    else glColor3b(r, g, b);
}
static inline void NRM(u32 n) { if (g_rec) REC(0x21, n); else glNormal(n); }
static inline void BEGIN(int type) { if (g_rec) REC(0x40, type); else glBegin(type); }
static inline void END(void) { if (g_rec) RW(0x41); else glEnd(); }
static inline void BIND(int id)
{
    glBindTexture(0, id);
    if (g_rec) {
        REC(0x2A, glGetTexParameter());
        int pal = 0;                                  // palette base too: paletted textures need their own
        if (id && glGetColorTableParameterEXT(0, GL_COLOR_TABLE_FORMAT_EXT, &pal) && pal >= 0) REC(0x2B, pal);
    }
}
static inline void PFMT(u32 v) { if (g_rec) REC(0x29, v); else glPolyFmt(v); }
static inline void DIFAMB(u16 dif, u16 amb) { if (g_rec) REC(0x30, dif | ((u32)amb << 16)); else { glMaterialf(GL_DIFFUSE, dif); glMaterialf(GL_AMBIENT, amb); } }
void rec_begin(void);
void rec_pool(u32 *buf, u32 words);   // words = size of buf; NULL = back to the shared pool
#define REC_WORDS(a) ((u32)(sizeof(a) / sizeof((a)[0])))
extern u32 town_geom_pool[24000];     // static square geometry pool
const u32 *rec_end(void);

extern u32 frame;
int load_tex(const void *data, int w, int h, int repeat);
int load_tex_pal(const u16 *px, int w, int h, int repeat);
extern int tex_fail;
void poly(int alpha, int id);
void box(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b);

// ---- characters (body.c from ICW wrestler.c, chars.c face painter)
typedef struct {
    float px, py, pz;          // pelvis offset from the standing position (m)
    float body, torso, head;   // body pitch (lying), torso lean, head nod (deg; + = forward)
    float sh[2], roll[2], el[2];   // shoulder forward raise, arm out, elbow bend  [0]=left [1]=right
    float hip[2], hroll[2], kn[2]; // hip forward raise, leg out, knee bend
    float twist, hipy, bank;       // torso twist over the hips, whole-body turn about the pelvis, sideways roll (deg)
} Pose;
typedef struct {
    u16 skin, hair, hair2, top, pants, boots, accent;
    float build;        // width scale: 1 normal, <1 skinny, >1 heavy
    float height;       // overall scale
    u8 hairstyle;       // 0 short, 1 mohawk+long back, 2 long, 3 ponytail
    u8 goatee, overalls, stripes, fem, face2x, vest, sleeveless;
    u8 club;
    int faceTex;        // cylindrical head texture (0 = none)
    const u32 *dl[24];  // baked body-part display lists (near, far, lean street)
} Look;
enum { HAIR_SHORT, HAIR_MOHAWK, HAIR_LONG, HAIR_PONY, HAIR_BUN, HAIR_BALD, HAIR_MULLET, HAIR_CURLY };
void draw_wrestler(const Look *lk, float x, float z, float yaw, const Pose *p, int polyid);
void lights_on(void);
void build_look(Look *lk);
void build_look2(Look *lk, int lodonly);
extern int wr_lod;
void npc_look(Look *lk, int sex, int skin, int hair, int hairc, int eyes, int beard, int top, int pants, int boots, float height, float build);
void fb_chars_init(void);
extern Look fb_player_look, fb_maya_look;

// ---- UI text and input (ui.c from ICW)
extern u16 ui_back[256 * 192];
void ui_flip(u16 *dst);
void blit_pal8(u16 *dst, const void *bin);
void input_scan(void);
u32 keys_down(void);
u32 keys_held(void);
void touch_get(touchPosition *t);
int text_width(const u8 *font, const char *s);
void draw_text(u16 *fb, const u8 *font, int x, int y, const char *s, u16 col);
void draw_text_c(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col);
void draw_text_fit(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col, int maxw);
void fill_rect(u16 *fb, int x0, int y0, int x1, int y1, u16 col);
enum { SFX_HIT, SFX_SLAM, SFX_BELL, SFX_COUNT, SFX_CROWD, SFX_UI, SFX_OK, SFX_COIN, SFX_STEP, SFX_TRICK, SFX_LAND, SFX_BAIL,
       SFX_HIT_LT, SFX_HIT_HV, SFX_HIT_FIN };
void sfx(int kind);
void sfx_tick(void);

// ---- world (world.c)
void square_begin(void);
void square_attract_top(void);
void world_run(u16 *sub, int from_title);
extern int fb_clock_min, fb_day_no;
#endif
