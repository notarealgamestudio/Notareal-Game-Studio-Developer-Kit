// NOTAREAL Game Studio - DS 3D wrestling game. The roster (WRCF section of the data block) comes from the dev kit's editor; the match engine is the ICW one.
#include <nds.h>
#include <math.h>
#include <string.h>
#include "tex_mat_bin.h"
#include "tex_apron_bin.h"
#include "tex_crowd_bin.h"
#include "tex_floor_bin.h"
#include "aset.h"
#include "tex_tron_bin.h"
#include "splash_bin.h"
#include "icw.h"
typedef struct { char id[4]; unsigned off, size; } NrgSection;
typedef struct { char magic[8]; unsigned capacity, used, count; NrgSection sec[]; } NrgHeader;
#include "font_ui_bin.h"
#include "font_big_bin.h"
extern const unsigned char nr_gamedata[];
static u16 *sub;
// Character select on the bottom screen while the arena keeps running on top.
static void camera(int mode);
static void top_orbit(void)
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    camera(1);
    draw_scene();
    glFlush(0);
}
static int pick_match_type(void)
{
    static const char *const DESC[MT_COUNT] = {
        "ONE FALL. PINFALL WINS. ROPE BREAKS.",
        "ANYTHING GOES. NO ROPE BREAKS.",
        "FIRST TO WIN TWO PINFALLS.",
        "PIN HIM, OR CLIMB OUT (X AT THE WALL).",
        "NO PINS. KEEP HIM DOWN FOR A 10 COUNT." };
    int cur = 0, dirty = 1;
    while (1) {
        if (dirty) {
            dirty = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 2 + y / 60, 6 + y / 26));
            for (int y = 0; y < 24; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(25 - y / 2, 3, 5));
            fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
            draw_text_c(fb, font_big_bin, 128, 3, "SINGLE MATCH", RGB15(31, 31, 31));
            for (int i = 0; i < MT_COUNT; i++) {
                int y0 = 32 + i * 27;
                u16 bg = i == cur ? RGB15(30, 22, 5) : RGB15(8, 9, 17), ed = i == cur ? RGB15(31, 30, 20) : RGB15(15, 16, 24);
                fill_rect(fb, 8, y0, 248, y0 + 24, ed); fill_rect(fb, 9, y0 + 1, 247, y0 + 23, bg);
                draw_text(fb, font_big_bin, 16, y0 + 4, MATCH_TYPE_NAME[i], i == cur ? RGB15(6, 3, 0) : RGB15(31, 31, 31));
            }
            fill_rect(fb, 0, 168, 256, 192, RGB15(2, 2, 5)); fill_rect(fb, 0, 168, 256, 169, RGB15(29, 23, 7));
            draw_text_c(fb, font_ui_bin, 128, 171, DESC[cur], RGB15(31, 28, 12));
            draw_text(fb, font_ui_bin, 6, 181, "TAP, OR D-PAD + A      B: BACK", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        input_scan();
        u32 k = keys_down();
        if (k & KEY_B) return -1;
        if (k & (KEY_A | KEY_START)) return cur;
        if (k & KEY_DOWN) { cur = (cur + 1) % MT_COUNT; dirty = 1; }
        if (k & KEY_UP) { cur = (cur + MT_COUNT - 1) % MT_COUNT; dirty = 1; }
        if (k & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            if (tp.px >= 8 && tp.px < 248 && tp.py >= 32 && tp.py < 32 + MT_COUNT * 27) {
                int i = (tp.py - 32) / 27;
                if (i == cur) return cur;           // second tap on the highlighted row starts it
                cur = i; dirty = 1;
            }
        }
        frame++;
        top_orbit();
        swiWaitForVBlank();
    }
}

// Camera presets: hard cam sway, high wide, and a low ringside angle; the STORY button cycles them.
static void camera(int mode)
{
    float t = frame * 0.006f;
    float ex, ey, ez, tx = 0, ty = 1.4f, tz = 0;
    if (mode == 0) { ex = sinf(t) * 3.5f; ey = 4.4f; ez = 8.6f; }
    else if (mode == 1) { ex = sinf(t * 0.7f) * 9.0f; ey = 9.5f; ez = cosf(t * 0.7f) * 9.0f; }
    else { ex = 5.8f; ey = 1.6f; ez = 5.8f + sinf(t) * 1.0f; ty = 2.0f; }
    gluLookAt(ex * SC, ey * SC, ez * SC, tx * SC, ty * SC, tz * SC, 0, 1, 0);
}


// WRCF: u8 count, u8 matchType (0-4, 5 = ask), u8 pad[2], then count records of 40 bytes: name[16], sex, skin, hair, hairc, eyes, beard, top, pants, boots, height(x100), build(x100), fin, heel, theme preset, key, tempo
// Twelve roster slots (the select screen lays them out 6 x 2), twelve of the reference roster's identities. The first
// seven keep the order they always had, so a project's picture for slot 2 still lands on the same head; MONTE, SQUID,
// DR. VANE and THE THIEF fill 7-10, and slot 11 is ROOKIE, who has no art of his own (blank head, blank tile) until the
// dev kit's art pack gives him a face and a menu picture.
static const int SLOT[12] = { C_STEVE, C_AUSTIN, C_VIPER, C_JOE, C_MICHELLE, C_DANNY, C_REBECCA, C_MONTE, C_SQUID, C_VANE, C_THIEF, C_ROOKIE };
static int roster[12], nroster, fixed_type = 5;
extern int limb_on;   // match.c: body-part damage switch
extern int wr_floor, wr_topr, wr_topr_hit, wr_rev, wr_guard, wr_hitwin;   // match.c: TNA floor/dive and guard/reversal/hit windows
/* WTMG: six u16 (frames): floor time after a two-man move, top-rope dive length, frame the dive lands on, reversal window,
 * guard duration, strike hit window. The values are clamped to what the engine can play; without the section the TNA
 * Impact: Cross the Line timings (130, 130, 60) and guard 9/22/8 stand. */
static void load_timing(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata;
    if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "WTMG", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size;
        if (n >= 2) { int v = p[0] | (p[1] << 8); if (v >= 60 && v <= 255) wr_floor = v; }
        if (n >= 4) { int v = p[2] | (p[3] << 8); if (v >= 100 && v <= 250) wr_topr = v; }
        if (n >= 6) { int v = p[4] | (p[5] << 8); if (v >= 20 && v <= wr_topr - 70) wr_topr_hit = v; }
        if (n >= 8) { int v = p[6] | (p[7] << 8); if (v >= 1 && v <= 24) wr_rev = v; }
        if (n >= 10) { int v = p[8] | (p[9] << 8); if (v >= 5 && v <= 60) wr_guard = v; }
        if (n >= 12) { int v = p[10] | (p[11] << 8); if (v >= 1 && v <= 24) wr_hitwin = v; }
        if (wr_rev >= wr_guard) wr_rev = wr_guard - 1;
        if (wr_rev < 1) wr_rev = 1;
    }
}
// FACE: u8 count, 3 pad, then count records: u8 roster slot, 3 pad, 64x64 RGB555 (8192 bytes) - the face wrap that replaces the generated face
static u16 face_ov[12][64 * 64]; static int face_has[12];
static void load_faces(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata;
    if (H->used) for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "FACE", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size; int c = p[0]; if (c > 12) c = 12;
        for (int k = 0; k < c && 4 + (k + 1) * 8196 <= (int)n; k++) { const unsigned char *r = p + 4 + k * 8196; int s = r[0] & 15; if (s >= 12) continue; memcpy(face_ov[s], r + 4, 8192); face_has[s] = 1; }
    }
}
// PORT: u8 count, 3 pad, then count records: u8 roster slot, 3 pad, 46x46 RGB555 (4232 bytes) - the menu picture, for
// a wrestler whose select screen / HUD picture is not the face painted on the head
static void load_portraits(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata;
    if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "PORT", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size; int c = p[0]; if (c > 12) c = 12;
        for (int k = 0; k < c && 4 + (k + 1) * 4236 <= (int)n; k++) {
            const unsigned char *r = p + 4 + k * 4236; int s = r[0] & 15; if (s >= 12) continue;
            static u16 px[46 * 46];
            for (int q = 0; q < 46 * 46; q++) px[q] = r[4 + q * 2] | (r[5 + q * 2] << 8);
            cast_set_portrait(SLOT[s], px);
        }
    }
}
/* WRPR: one byte of TV presentation switches - bit 0 match card before the bell, 1 ring announcer voice, 2 commentary
 * bar, 3 crowd audio, 4 crowd chants. Without the section every switch is on. The pause OPTIONS page can also change
 * them live in a match. */
static void load_presentation(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata;
    if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "WRPR", 4) && H->sec[i].size >= 1) {
        const unsigned char p = nr_gamedata[H->sec[i].off];
        tv_card = p & 1; tv_announcer = (p >> 1) & 1; tv_commentary = (p >> 2) & 1; tv_crowd = (p >> 3) & 1; tv_chants = (p >> 4) & 1;
    }
}
static void load_roster(void)
{
    load_faces();
    const NrgHeader *H = (const NrgHeader *)nr_gamedata;
    if (H->used) for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "WRCF", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size;
        int c = p[0]; if (c > 12) c = 12; fixed_type = p[1];
        limb_on = (n > 2 && (p[2] & 1)) ? 1 : 0;   // rules byte: bit 0 = body-part damage
        for (int k = 0; k < c && 4 + (k + 1) * 40 <= (int)n; k++) { cast_define(SLOT[k], p + 4 + k * 40, face_has[k] ? face_ov[k] : 0); roster[nroster++] = SLOT[k]; }
    }
    if (nroster < 2) { nroster = 0; for (int k = 0; k < 12; k++) { roster[nroster++] = SLOT[k]; if (face_has[k]) cast_set_face(SLOT[k], face_ov[k]); } }   // empty template: the stock cast, with any art-pack face wraps
    load_timing();
    load_portraits();
    load_presentation();
}
static void start_match(void)
{
    int mt = fixed_type < MT_COUNT ? fixed_type : pick_match_type();
    if (mt < 0) return;
    int p = pick_cast(sub, "CHOOSE YOUR WRESTLER", roster, nroster, top_orbit);
    if (p < 0) return;
    int o = pick_cast(sub, "CHOOSE YOUR OPPONENT", roster, nroster, top_orbit);
    if (o < 0) return;
    if (o == p) o = roster[(p == roster[0]) ? 1 : 0];
    match_type = mt;
    match_run(sub, p, o);
}
int main(void)
{
    defaultExceptionHandler();
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankB(VRAM_B_TEXTURE);
    vramSetBankD(VRAM_D_TEXTURE);
    vramSetBankF(VRAM_F_TEX_PALETTE);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    sub = bgGetGfxPtr(bg);
    glInit();
    glEnable(GL_TEXTURE_2D | GL_ANTIALIAS | GL_BLEND | GL_OUTLINE);
    for (int i = 0; i < 8; i++) glSetOutlineColor(i, RGB15(3, 2, 5));
    glClearColor(4, 4, 8, 31);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    dmaCopy(splash_bin, sub, 256 * 192 * 2);
    for (int i = 0; i < 150; i++) swiWaitForVBlank();
    caw_init();
    tMat = load_tex(tex_mat_bin, 128, 128, 0);
    tApron = load_tex(tex_apron_bin, 256, 32, 0);
    { const unsigned char *as = aset_tex(nr_gamedata, ASET_SKY); tCrowd = load_tex(as ? (const void *)as : (const void *)tex_crowd_bin, 128, 64, 1); }
    { const unsigned char *as = aset_tex(nr_gamedata, ASET_LAND); tFloor = load_tex(as ? (const void *)as : (const void *)tex_floor_bin, 64, 64, 1); }
    tTron = load_tex(tex_tron_bin, 128, 64, 0);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48, 256.0 / 192.0, 0.05, 40);

    load_roster();
    while (1) start_match();
    return 0;
}
