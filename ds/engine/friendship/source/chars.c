// Friendship Bracelets (DS) - characters: cute painted faces (big bright eyes, lashes, blush, lipstick,
// glitter, glasses) and the look builder. The base is the ICW creator face painter (ds/icw_source/source/caw.c);
// the face and the outfits are redrawn softer and more feminine for this game.
#include "fb.h"
#include "fs_data.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define CC8(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)
typedef struct { u8 r, g, b; } C3;

static const C3 SKIN[9] = { {250,220,200}, {238,196,170}, {226,180,150}, {200,150,110}, {164,112,80}, {140,96,66}, {110,70,48}, {80,52,36}, {168,96,64} };
static const C3 HAIRC[8] = { {24,18,14}, {70,44,28}, {150,110,60}, {40,40,44}, {120,50,30}, {190,190,195}, {200,70,140}, {60,90,200} };
static const C3 EYES[5] = { {110,70,38}, {48,28,20}, {70,120,190}, {70,130,80}, {140,104,52} };
static const C3 LIPCOL[5] = { {216,128,138}, {234,104,132}, {228,48,70}, {246,132,184}, {156,74,104} };

Look fb_player_look;
int fb_face_slots;
static int face_ids[48], nface_ids;
static u8 face_hi[64 * 64 * 3];
// Direct 16-bit face texture (8 KB): no palette at all. DS texture palette RAM is only 2 KB, so the old 256-colour
// paletted faces and material atlases ran out after four looks and every look after that showed another look's
// colours. 13 faces + the toon atlas + env map + ground tiles still fit the 128 KB texture bank.
static u16 face_tex[64 * 64] ALIGN(4);
static int preview_face = -1, preview_mat = -1;

// ---------------------------------------------------------------- face painter (64x64, drawn straight into the texture)
static void px3(int x, int y, C3 c)
{
    x &= 63;
    if (y < 0 || y > 63) return;
    u8 *p = &face_hi[(y * 64 + x) * 3];
    p[0] = c.r; p[1] = c.g; p[2] = c.b;
}
static void ell(float x0, float y0, float x1, float y1, C3 c)
{
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f, rx = (x1 - x0) * 0.5f, ry = (y1 - y0) * 0.5f;
    if (rx <= 0 || ry <= 0) return;
    int ya = (int)y0, yb = (int)y1 + 1, xa = (int)x0, xb = (int)x1 + 1;
    for (int y = ya; y < yb; y++)
        for (int x = xa; x < xb; x++) {
            float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
            if (dx * dx + dy * dy <= 1) px3(x, y, c);
        }
}
static void ring_ell(float x0, float y0, float x1, float y1, float th, C3 c)
{
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f, rx = (x1 - x0) * 0.5f, ry = (y1 - y0) * 0.5f;
    if (rx <= 0 || ry <= 0) return;
    int ya = (int)y0, yb = (int)y1 + 1, xa = (int)x0, xb = (int)x1 + 1;
    for (int y = ya; y < yb; y++)
        for (int x = xa; x < xb; x++) {
            float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry, d = dx * dx + dy * dy;
            if (d <= 1 && d >= (1 - th) * (1 - th)) px3(x, y, c);
        }
}
static void rect(float x0, float y0, float x1, float y1, C3 c)
{
    int ya = (int)y0, yb = (int)y1, xa = (int)x0, xb = (int)x1;
    for (int y = ya; y < yb; y++)
        for (int x = xa; x < xb; x++) px3(x, y, c);
}
static C3 mul(C3 c, int k)
{
    int r = c.r * k / 100, g = c.g * k / 100, b = c.b * k / 100;
    C3 o = { (u8)(r > 255 ? 255 : r), (u8)(g > 255 ? 255 : g), (u8)(b > 255 ? 255 : b) };
    return o;
}
static C3 mixc(C3 a, C3 b, int k)
{
    C3 o = { (u8)((a.r * (100 - k) + b.r * k) / 100), (u8)((a.g * (100 - k) + b.g * k) / 100), (u8)((a.b * (100 - k) + b.b * k) / 100) };
    return o;
}

#include "face_light.h"
static unsigned hsh(int x, int y) { unsigned h = x * 374761393u + y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static void shade_face(C3 hair, int hairless)
{
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            u8 *p = &face_hi[(y * 64 + x) * 3]; int ti = y * 64 + x;
            int is_hair = !hairless && p[0] == hair.r && p[1] == hair.g && p[2] == hair.b;
            int nz = (int)(hsh(x, y) & 255) - 128, L;
            if (is_hair) { int st = hsh(x >> 1, y / 6) & 255; L = 232 + st * 48 / 255 + nz / 24; }
            else L = FACE_L[ti] + 128 + nz / 8;
            int r = p[0] * L / 255, g = p[1] * L / 255, b = p[2] * L / 255;
            if (!is_hair) { int ch = FACE_C[ti]; r += 9 * ch / 255; g -= 2 * ch / 255; b -= 2 * ch / 255; }
            p[0] = r < 0 ? 0 : r > 255 ? 255 : r; p[1] = g < 0 ? 0 : g > 255 ? 255 : g; p[2] = b < 0 ? 0 : b > 255 ? 255 : b;
        }
}

static void paint_face(int female, int skin, int hair, int hairc, int eyes, int makeup, int glasses, int seed)
{
    if (skin < 0 || skin > 8) skin = 2;
    if (hairc < 0 || hairc > 7) hairc = 0;
    C3 sk = SKIN[skin], hrc = HAIRC[hairc], iris = EYES[eyes >= 0 && eyes < 5 ? eyes : 0];
    C3 shade = mul(sk, 84), light = mul(sk, 105), dark = mul(sk, 58);
    C3 lip = LIPCOL[makeup % 5];
    C3 blushc = { (u8)(sk.r * 74 / 100 + 70 > 255 ? 255 : sk.r * 74 / 100 + 70), (u8)(sk.g * 58 / 100 + 34), (u8)(sk.b * 60 / 100 + 38) };
    C3 linec = { 30, 18, 22 };
    for (int i = 0; i < 64 * 64; i++) { face_hi[i * 3] = sk.r; face_hi[i * 3 + 1] = sk.g; face_hi[i * 3 + 2] = sk.b; }
    // hair painted first: the fringe and side locks frame the face, then the features go on top
    C3 hrc2 = mul(hrc, 108);
    switch (hair) {
    case HAIR_SHORT:
        rect(0, 0, 64, 20, hrc); ell(20, 13, 44, 27, sk); rect(0, 0, 13, 44, hrc); rect(51, 0, 64, 44, hrc); rect(0, 0, 64, 15, hrc);
        ell(27, 12, 44, 19, hrc2); break;
    case HAIR_LONG: case HAIR_WAVY: case HAIR_PONY:
        rect(0, 0, 64, 21, hrc); ell(21, 14, 43, 28, sk); rect(0, 0, 20, 64, hrc); rect(44, 0, 64, 64, hrc); rect(0, 0, 64, 15, hrc);
        ell(24, 12, 40, 20, hrc2);
        if (hair == HAIR_WAVY) { for (int i = 0; i < 6; i++) { ell(1 + i * 0.2f, 18 + i * 7.0f, 9, 24 + i * 7.0f, mul(hrc, 116)); ell(55, 18 + i * 7.0f, 63, 24 + i * 7.0f, mul(hrc, 116)); } }
        if (hair == HAIR_PONY) { rect(29, 0, 35, 8, mul(hrc, 80)); }
        break;
    case HAIR_BUN:
        rect(0, 0, 64, 21, hrc); ell(20, 15, 44, 29, sk); rect(0, 0, 15, 40, hrc); rect(49, 0, 64, 40, hrc); rect(0, 0, 64, 16, hrc);
        ell(27, 12, 40, 18, hrc2); break;
    case HAIR_BOB:
        rect(0, 0, 64, 22, hrc); ell(20, 13, 44, 27, sk); rect(0, 0, 15, 52, hrc); rect(49, 0, 64, 52, hrc); rect(0, 0, 64, 14, hrc);
        ell(18, 46, 27, 56, hrc); ell(37, 46, 46, 56, hrc); ell(25, 11, 41, 19, hrc2); break;
    case HAIR_CURLY:
        rect(0, 0, 64, 20, hrc); ell(21, 14, 43, 27, sk); rect(0, 0, 13, 42, hrc); rect(51, 0, 64, 42, hrc);
        for (int i = 0; i < 22; i++) { unsigned h = hsh(i + seed, 17 + i); float u = 4 + (h & 255) / 255.0f * 56, v = 2 + ((h >> 8) & 255) / 255.0f * 20; ell(u - 2.6f, v - 2.6f, u + 2.6f, v + 2.6f, (i & 1) ? hrc2 : hrc); }
        break;
    case HAIR_BRAIDS:
        rect(0, 0, 64, 21, hrc); ell(21, 14, 43, 27, sk); rect(0, 0, 64, 15, hrc); ell(25, 12, 41, 19, hrc2);
        for (int i = 0; i < 7; i++) { ell(6, 20 + i * 6.0f, 16, 26 + i * 6.0f, (i & 1) ? hrc2 : hrc); ell(48, 20 + i * 6.0f, 58, 26 + i * 6.0f, (i & 1) ? hrc : hrc2); }
        break;
    case HAIR_TWIN:
        rect(0, 0, 64, 21, hrc); ell(21, 14, 43, 27, sk); rect(0, 0, 64, 15, hrc); ell(25, 12, 41, 19, hrc2);
        ell(0, 20, 10, 44, hrc); ell(54, 20, 64, 44, hrc); ell(2, 34, 11, 62, hrc); ell(53, 34, 62, 62, hrc);
        ell(4, 22, 8, 26, (C3){ 246, 160, 200 }); ell(56, 22, 60, 26, (C3){ 246, 160, 200 }); break;
    case HAIR_PIXIE:
        rect(0, 0, 64, 19, hrc); ell(19, 14, 45, 26, sk); rect(0, 0, 10, 32, hrc); rect(54, 0, 64, 32, hrc); rect(0, 0, 64, 13, hrc);
        ell(34, 8, 48, 16, hrc2); break;
    case HAIR_MOHAWK:
        rect(0, 0, 64, 22, mul(sk, 72)); rect(26, 0, 38, 24, hrc); rect(0, 0, 8, 64, hrc); rect(56, 0, 64, 64, hrc); break;
    default: break;
    }
    ell(23, 25, 41, 49, light);                                     // soft forehead and cheeks
    ell(28.2f, 46, 35.8f, 54, light);                               // softer chin
    rect(0, 58, 64, 64, shade);
    ell(20.5f, 36.0f, 28.0f, 41.2f, blushc);                        // blush
    ell(36.0f, 36.0f, 43.5f, 41.2f, blushc);
    // small button nose with highlight
    ell(31.4f, 32.6f, 32.8f, 39.4f, light);
    ell(32.8f, 33.4f, 33.8f, 39.4f, shade);
    ell(30.0f, 39.0f, 31.2f, 40.3f, mul(sk, 68)); ell(32.4f, 39.0f, 33.6f, 40.3f, mul(sk, 68));

    for (int e = 0; e < 2; e++) {
        float ex = e ? 38.0f : 26.0f, ey = 31.3f;
        C3 iris2 = mixc(iris, (C3){ 250, 240, 235 }, 42);
        if (makeup == MK_SMOKY) ell(ex - 4.3f, 26.8f, ex + 4.3f, 31.4f, (C3){ 74, 62, 92 });
        if (makeup == MK_GLITTER) ell(ex - 4.1f, 27.2f, ex + 4.1f, 30.8f, (C3){ 244, 176, 214 });
        if (makeup == MK_BOLD) ell(ex - 3.8f, 27.4f, ex + 3.8f, 30.4f, mixc(blushc, lip, 35));
        ell(ex - 3.6f, 28.7f, ex + 3.6f, 34.2f, (C3){ 248, 244, 240 });   // almond eye white
        ell(ex - 2.4f, 29.1f, ex + 2.4f, 34.3f, iris);                     // iris
        ell(ex - 1.9f, 31.4f, ex + 1.9f, 34.3f, iris2);                    // lighter lower iris
        ell(ex - 1.25f, 30.2f, ex + 1.25f, 33.0f, (C3){ 14, 10, 12 });     // pupil
        ell(ex - 1.55f, 29.5f, ex - 0.35f, 30.95f, (C3){ 255, 255, 255 });// big sparkle
        ell(ex + 0.55f, 32.1f, ex + 1.15f, 32.9f, (C3){ 240, 235, 235 }); // small sparkle
        // upper lash line with an outer flick
        for (int k = -5; k <= 5; k++) {
            float t = k / 5.0f, lx = ex + 3.9f * t, ly = 28.25f - 1.05f * (1 - t * t);
            float th = (female ? 0.5f : 0.4f) + 0.2f * (1 - t * t);
            ell(lx - 0.65f, ly - th, lx + 0.65f, ly + th, linec);
        }
        if (female) {
            float sg = e ? 1.0f : -1.0f;
            ell(ex + sg * 3.5f - 0.6f, 28.0f, ex + sg * 5.6f + 0.6f, 29.1f, linec);
            ell(ex + sg * 3.2f - 0.5f, 29.5f, ex + sg * 5.0f + 0.5f, 30.3f, linec);
            ell(ex + sg * 2.6f - 0.45f, 30.6f, ex + sg * 4.2f + 0.45f, 31.2f, linec);
        }
        // lower lash line, eyelid crease, eyebrow
        for (int k = -3; k <= 3; k++) { float t = k / 3.0f, lx = ex + 3.2f * t, ly = 34.75f - 0.35f * (1 - t * t); ell(lx - 0.5f, ly - 0.22f, lx + 0.5f, ly + 0.22f, mul(sk, 70)); }
        for (int k = -4; k <= 4; k++) { float t = k / 4.0f, lx = ex + 3.4f * t, ly = 27.0f - 1.0f * (1 - t * t); ell(lx - 0.42f, ly - 0.22f, lx + 0.42f, ly + 0.22f, mul(sk, 78)); }
        for (int k = -5; k <= 5; k++) {
            float t = k / 5.0f, bx = ex + 4.0f * t, by = 25.4f - (female ? 1.45f : 0.95f) * (1 - t * t);
            float th = female ? 0.36f : 0.5f;
            ell(bx - 0.55f, by - th, bx + 0.55f, by + th, mul(hrc, 96));
        }
    }
    // lips: fuller, with a soft cupid's bow and a gloss highlight
    ell(28.6f, 42.5f, 31.8f, 44.2f, mul(lip, 94)); ell(32.2f, 42.5f, 35.4f, 44.2f, mul(lip, 94));
    ell(28.0f, 43.4f, 36.0f, 47.5f, lip);
    ell(29.6f, 43.0f, 31.6f, 43.9f, mul(lip, 126)); ell(32.4f, 43.0f, 34.4f, 43.9f, mul(lip, 126));
    rect(29.2f, 44.3f, 34.8f, 44.75f, mul(lip, 52));
    ell(31.0f, 45.4f, 33.2f, 46.3f, mul(lip, 150));
    // glitter sparkles and beauty mark
    if (makeup == MK_GLITTER) {
        for (int i = 0; i < 26; i++) {
            unsigned h = hsh(i + seed * 7, 91 + i);
            float u = 20 + (h & 255) / 255.0f * 24, v = (i & 1) ? 34 + ((h >> 8) & 63) / 63.0f * 5 : 26 + ((h >> 8) & 63) / 63.0f * 4;
            C3 sp = (i % 3) ? (C3){ 255, 250, 255 } : (C3){ 255, 206, 232 };
            ell(u - 0.35f, v - 0.35f, u + 0.35f, v + 0.35f, sp);
        }
    }
    if (female && (seed & 3) == 1) ell(35.6f, 37.0f, 36.2f, 37.6f, mul(hrc, 80));
    // glasses: soft dark frames with a faint lens glint
    if (glasses) {
        C3 fr = { 46, 38, 56 };
        ring_ell(20.6f, 27.6f, 31.2f, 36.4f, 0.82f, fr); ring_ell(32.8f, 27.6f, 43.4f, 36.4f, 0.82f, fr);
        rect(30.8f, 30.4f, 33.2f, 31.3f, fr);
        rect(19.6f, 30.0f, 21.0f, 30.9f, fr); rect(43.0f, 30.0f, 44.4f, 30.9f, fr);
        ell(22.4f, 29.2f, 24.6f, 30.0f, (C3){ 220, 228, 240 }); ell(34.6f, 29.2f, 36.8f, 30.0f, (C3){ 220, 228, 240 });
    }
    shade_face(hrc, hair == HAIR_BALD);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            const u8 *p = &face_hi[(y * 64 + x) * 3];
            face_tex[y * 64 + x] = RGB15(p[0] >> 3, p[1] >> 3, p[2] >> 3) | BIT(15);
        }
}

// ---------------------------------------------------------------- cel material atlas (16x16, 2x2 px blocks, 16 colours)
// One 16-colour, 4 bpp texture (32 bytes of palette) per look: the 13 looks of a full district fit the 2 KB palette RAM.
extern u16 look_mat[16];
extern int look_mat_tex;
void look_mat_setup(const Look *lk);
static u8 mat_texels[16 * 16 / 2] ALIGN(4);
static void mat_atlas_for(Look *lk)
{
    static int built;
    if (!built) {
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                int k = ((y >> 1) & 1) * 8 + (x >> 1);       // blocks 0..7 on rows 0-1, 8..15 on rows 2-3
                int i = y * 16 + x;
                if (i & 1) mat_texels[i >> 1] |= (u8)(k << 4); else mat_texels[i >> 1] = (u8)k;
            }
        built = 1;
    }
    look_mat_setup(lk);
    u16 mpal[16] ALIGN(4);
    for (int i = 0; i < 16; i++) mpal[i] = look_mat[i];
    DC_FlushRange(mat_texels, sizeof mat_texels); DC_FlushRange(mpal, sizeof mpal);
    int id;
    glGenTextures(1, &id);
    glBindTexture(0, id);
    glTexImage2D(0, 0, GL_RGB16, 16, 16, 0, TEXGEN_TEXCOORD, mat_texels);
    glColorTableEXT(0, 0, 16, 0, 0, mpal);
    lk->matTex = id; look_mat_tex = id;
    if (nface_ids < 48) face_ids[nface_ids++] = id;
}

// ---------------------------------------------------------------- look builder
static C3 col3(int i) { if (i < 0 || i >= FB_COLOR_N) i = 0; return (C3){ FB_COLORS[i].r, FB_COLORS[i].g, FB_COLORS[i].b }; }

void fb_look_build(Look *lk, const FbLookSpec *s)
{
    int skin = s->skin < 0 || s->skin > 8 ? 2 : s->skin;
    paint_face(s->female, skin, s->hair, s->hairc, s->eyes, s->makeup, s->glasses, s->seed);
    C3 sk = SKIN[skin], hr = HAIRC[s->hairc < 0 || s->hairc > 7 ? 0 : s->hairc];
    C3 tp = col3(s->shirt), pn = col3(s->pants), sh = col3(s->shoes);
    int acc = s->accent ? (s->accent - 1) % FB_COLOR_N : (s->outfit == OUT_ELEGANT ? 12 : s->shirt);   // white accent on elegant outfits
    C3 ac = col3(acc);
    memset(lk, 0, sizeof *lk);
    lk->skin = CC8(sk.r, sk.g, sk.b); lk->hair = lk->hair2 = CC8(hr.r, hr.g, hr.b);
    lk->top = CC8(tp.r, tp.g, tp.b); lk->pants = CC8(pn.r, pn.g, pn.b); lk->boots = CC8(sh.r, sh.g, sh.b);
    lk->accent = CC8(ac.r, ac.g, ac.b); lk->eyes = CC8(EYES[s->eyes % 5].r, EYES[s->eyes % 5].g, EYES[s->eyes % 5].b);
    lk->fem = s->female ? 1 : 0; lk->hairstyle = s->hair; lk->height = s->height; lk->build = s->build;
    lk->outfit = s->outfit; lk->makeup = s->makeup; lk->glasses = s->glasses ? 1 : 0;
    lk->nails = s->nails; lk->earrings = s->earrings; lk->longLashes = 1; lk->accessory = s->accessory;
    lk->wrist1 = s->wrist1; lk->wrist2 = s->wrist2;
    lk->sleeveless = (s->outfit == OUT_DRESS || s->outfit == OUT_ELEGANT || s->outfit == OUT_SKIRT) ? 1 : 0;
    DC_FlushRange(face_tex, sizeof face_tex);
    lk->faceTex = load_tex(face_tex, 64, 64, 1);
    if (nface_ids < 48) face_ids[nface_ids++] = lk->faceTex;
    fb_face_slots++;
    mat_atlas_for(lk);
    build_look2(lk, 1);
}

// Delete the faces of the last district and start the character display-list pool again.
void fb_chars_reset(void)
{
    for (int i = 0; i < nface_ids; i++) free_tex(face_ids[i]);
    nface_ids = 0; fb_face_slots = 0;
    if (preview_face > 0) { free_tex(preview_face); preview_face = -1; }
    if (preview_mat > 0) { free_tex(preview_mat); preview_mat = -1; }
    rec_pool_reset(NULL);
}

// Creator preview: one look rebuilt in the preview pool (the face texture of the last preview is replaced).
void fb_preview_look(Look *lk, const FbLookSpec *s)
{
    if (preview_face > 0) { free_tex(preview_face); preview_face = -1; }
    if (preview_mat > 0) { free_tex(preview_mat); preview_mat = -1; }
    rec_pool(preview_pool, REC_WORDS(preview_pool));
    rec_pool_reset(preview_pool);
    int before = nface_ids;
    fb_look_build(lk, s);
    rec_pool(NULL, 0);
    if (nface_ids >= before + 2) { preview_face = face_ids[nface_ids - 2]; preview_mat = face_ids[nface_ids - 1]; nface_ids -= 2; }
}

static FbLookSpec spec_of_npc(int i)
{
    const FbNpc *n = &FB_NPCS[i];
    FbLookSpec s;
    memset(&s, 0, sizeof s);
    s.female = n->female; s.skin = n->skin; s.hair = n->hair; s.hairc = n->hairc; s.eyes = n->eyes;
    s.seed = (u8)i;
    s.makeup = n->female ? (i % 4 == 0 ? MK_NONE : 1 + (i % 4)) : (i % 5 == 4 ? MK_SMOKY : MK_NONE);
    s.glasses = (i % 9) == 0;
    s.nails = n->female ? 1 + (i % 5) : 0;
    s.earrings = n->female ? 1 + (i % 4) : 0;
    s.outfit = n->female ? (i % 6) : ((i % 2) ? OUT_HOODIE : OUT_CASUAL);
    s.shirt = n->shirt; s.pants = n->pants; s.shoes = n->female ? (i % 3 == 0 ? 12 : 11) : 13;
    // A bright accent per person (bow or cap + waist band) so town people stand apart from each other, and their
    // own shirt/trousers from the editor still show.
    { static const u8 BRIGHT[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12 };
      int a = BRIGHT[(i * 5 + 2) % 12]; if (a == n->shirt || a == n->pants) a = BRIGHT[(i * 5 + 8) % 12];
      s.accent = (u8)(a + 1); }
    s.accessory = n->female ? 1 : 2;
    s.height = n->female ? 0.93f + (i % 5) * 0.015f : 0.97f + (i % 5) * 0.014f;
    s.build = n->female ? 0.90f + (i % 4) * 0.02f : 0.96f + (i % 3) * 0.03f;
    return s;
}

void fb_player_look_refresh(void)
{
    FbLookSpec s;
    memset(&s, 0, sizeof s);
    s.female = 1; s.skin = G.hero_skin; s.hair = G.hero_hair; s.hairc = G.hero_hairc; s.eyes = G.hero_eyes;
    s.makeup = G.hero_makeup; s.glasses = G.hero_glasses; s.nails = G.hero_nails; s.earrings = G.hero_earrings;
    s.outfit = G.hero_outfit; s.shirt = G.hero_shirt; s.pants = G.hero_pants; s.shoes = G.hero_shoes;
    s.height = FB_HO_HEIGHT_LO + (FB_HO_HEIGHT_HI - FB_HO_HEIGHT_LO) * (G.hero_height % 6) / 5.0f;
    s.build = 0.86f + (G.hero_build % 6) * 0.05f;
    s.seed = 3;
    fb_look_build(&fb_player_look, &s);
}

void fb_hero_look_build(void) { fb_player_look_refresh(); }

// Build a look for person `i` and (optionally) the bracelet they wear: the first two bead colours of the
// gifted design show as bands on the right wrist.
void fb_npc_look_with_rel(int i, Look *lk)
{
    FbLookSpec s = spec_of_npc(i);
    const FbRel *r = &G.rel[i];
    if (r->worn && r->worn <= G.ndesigns) {
        const FbDesign *d = &G.designs[r->worn - 1];
        u8 a = 255, b = 255;
        for (int k = 0; k < FB_MAX_SLOTS; k++) {
            if (d->slots[k] == 255) continue;
            const FbComp *c = &FB_COMPS[d->slots[k]];
            if (c->kind == CK_CORD) continue;
            if (a == 255) a = d->slots[k]; else if (b == 255) { b = d->slots[k]; break; }
        }
        if (a != 255) { s.wrist1 = CC8(FB_COMPS[a].r, FB_COMPS[a].g, FB_COMPS[a].b); if (b == 255) b = a; s.wrist2 = CC8(FB_COMPS[b].r, FB_COMPS[b].g, FB_COMPS[b].b); }
    }
    fb_look_build(lk, &s);
}
