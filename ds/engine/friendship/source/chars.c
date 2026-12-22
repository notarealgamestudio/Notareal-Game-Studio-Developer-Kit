// Friendship Bracelets (DS) - characters: the face painter and look builder from the ICW creator
// (ds/icw_source/source/caw.c), with the Friendship Square player and Maya set up at boot.
#include "fb.h"
#include <string.h>
#include <stdio.h>

#define CC8(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)
typedef struct { u8 r, g, b; } C3;

static const C3 SKIN[9] = { {250,220,200}, {238,196,170}, {226,180,150}, {200,150,110}, {164,112,80}, {140,96,66}, {110,70,48}, {80,52,36}, {168,96,64} };
static const C3 HAIRC[8] = { {18,14,14}, {46,32,26}, {100,64,40}, {150,70,40}, {220,180,110}, {170,140,90}, {150,150,150}, {72,136,240} };
static const C3 EYES[5] = { {90,60,30}, {40,24,16}, {70,110,170}, {70,120,70}, {130,100,50} };
static const C3 GEAR[10] = { {200,36,44}, {40,80,180}, {30,40,80}, {40,130,60}, {28,28,32}, {236,236,236}, {230,190,40}, {120,60,160}, {220,110,30}, {120,120,130} };

Look fb_player_look, fb_maya_look;

// ---------------------------------------------------------------- face painter (ICW caw.c)
static u8 face_hi[128 * 128 * 3];
static u16 face_tex[64 * 64];

static void px3(int x, int y, C3 c)
{
    x &= 127;
    if (y < 0 || y > 127) return;
    u8 *p = &face_hi[(y * 128 + x) * 3];
    p[0] = c.r; p[1] = c.g; p[2] = c.b;
}
static void ell(float x0, float y0, float x1, float y1, C3 c)
{
    float cx = (x0 + x1), cy = (y0 + y1), rx = (x1 - x0), ry = (y1 - y0);
    if (rx <= 0 || ry <= 0) return;
    for (int y = (int)(y0 * 2); y <= (int)(y1 * 2); y++)
        for (int x = (int)(x0 * 2); x <= (int)(x1 * 2); x++) {
            float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
            if (dx * dx + dy * dy <= 1) px3(x, y, c);
        }
}
static void rect(float x0, float y0, float x1, float y1, C3 c)
{
    for (int y = (int)(y0 * 2); y < (int)(y1 * 2); y++)
        for (int x = (int)(x0 * 2); x < (int)(x1 * 2); x++) px3(x, y, c);
}
static C3 mul(C3 c, int k) { C3 o = { (u8)(c.r * k / 100 > 255 ? 255 : c.r * k / 100), (u8)(c.g * k / 100 > 255 ? 255 : c.g * k / 100),
                                     (u8)(c.b * k / 100 > 255 ? 255 : c.b * k / 100) }; return o; }

#include "face_light.h"
static unsigned hsh(int x, int y) { unsigned h = x * 374761393u + y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static void shade_face(C3 hair, int hairless)
{
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++) {
            u8 *p = &face_hi[(y * 128 + x) * 3]; int ti = (y >> 1) * 64 + (x >> 1);
            int is_hair = !hairless && p[0] == hair.r && p[1] == hair.g && p[2] == hair.b;
            int nz = (int)(hsh(x, y) & 255) - 128, L;
            if (is_hair) { int st = hsh(x >> 1, y / 6) & 255; L = 230 + st * 51 / 255 + nz / 20; }
            else L = FACE_L[ti] + 128 + nz / 6;
            int r = p[0] * L / 255, g = p[1] * L / 255, b = p[2] * L / 255;
            if (!is_hair) { int ch = FACE_C[ti]; r += 9 * ch / 255; g -= 3 * ch / 255; b -= 3 * ch / 255; }
            p[0] = r < 0 ? 0 : r > 255 ? 255 : r; p[1] = g < 0 ? 0 : g > 255 ? 255 : g; p[2] = b < 0 ? 0 : b > 255 ? 255 : b;
        }
}

static void paint_face(int sex, int skin, int hair, int hairc, int eyes, int beard)
{
    C3 sk = SKIN[skin], hrc = HAIRC[hairc], iris = EYES[eyes >= 0 && eyes < 5 ? eyes : 0];
    C3 shade = mul(sk, 82), light = mul(sk, 106), dark = mul(sk, 62);
    C3 lip = { (u8)(sk.r * 80 / 100 + 30 > 255 ? 255 : sk.r * 80 / 100 + 30), (u8)(sk.g * 62 / 100), (u8)(sk.b * 62 / 100) };
    if (sex) lip = mul((C3){ (u8)(sk.r * 85 / 100 + 40 > 255 ? 255 : sk.r * 85 / 100 + 40), (u8)(sk.g * 55 / 100), (u8)(sk.b * 60 / 100) }, 100);
    for (int i = 0; i < 128 * 128; i++) { face_hi[i * 3] = sk.r; face_hi[i * 3 + 1] = sk.g; face_hi[i * 3 + 2] = sk.b; }
    ell(22, 28, 42, 50, light);
    rect(0, 56, 64, 64, shade);
    ell(26, 50, 38, 60, sk);
    for (int e = 0; e < 2; e++) { float eu = e ? 48 : 16; ell(eu - 3, 26, eu + 3, 40, shade); ell(eu - 1.6f, 29, eu + 1.6f, 37, dark); }
    if (!sex && beard == 4) { ell(20, 36, 44, 63, hrc); ell(27, 41, 37, 47.5f, sk); }
    for (int e = 0; e < 2; e++) {
        float ex = e ? 37.5f : 26.5f;
        ell(ex - 3.4f, 28.9f, ex + 3.4f, 31.6f, mul(sk, 45));
        ell(ex - 3.2f, 29.6f, ex + 3.2f, 33.5f, (C3){ 240, 236, 228 });
        ell(ex - 1.7f, 29.7f, ex + 1.7f, 33.4f, iris);
        ell(ex - 0.8f, 30.6f, ex + 0.8f, 32.4f, (C3){ 10, 8, 8 });
        ell(ex - 0.3f, 30.4f, ex + 0.5f, 31.2f, (C3){ 255, 255, 255 });
        for (int k = -4; k <= 4; k++) {
            float t = k / 4.0f, bx = ex + 3.6f * t, by = 27.4f - 1.1f * (1 - t * t);
            float th = sex ? 0.45f : 0.7f;
            ell(bx - 0.8f, by - th, bx + 0.8f, by + th, (!sex && beard == 4) || hair == HAIR_BALD ? mul(hrc, 100) : hrc);
        }
    }
    ell(31, 31, 33, 40, light);
    ell(33, 33, 34, 40, shade);
    ell(29.8f, 39.2f, 31.4f, 40.8f, mul(sk, 60)); ell(32.6f, 39.2f, 34.2f, 40.8f, mul(sk, 60));
    ell(29, 42.4f, 35, 44.6f, mul(lip, 90));
    ell(28, 43.4f, 36, 47, lip);
    rect(28.2f, 43.9f, 35.8f, 44.5f, mul(lip, 50));
    if (beard == 1 || beard == 4) {
        u32 r = 12345;
        C3 st = mul(hrc, 100); st.r = (st.r + sk.r) / 2; st.g = (st.g + sk.g) / 2; st.b = (st.b + sk.b) / 2;
        for (int i = 0; i < 900; i++) {
            r = r * 1103515245 + 12345; float u = 19 + ((r >> 8) & 1023) / 1023.0f * 26;
            r = r * 1103515245 + 12345; float v = 40 + ((r >> 8) & 1023) / 1023.0f * 20;
            if (fabsf(u - 32) < 13 - (v - 40) * 0.2f && !(u > 28 && u < 36 && v > 42 && v < 47.5f)) px3((int)(u * 2), (int)(v * 2), st);
        }
    }
    if (beard == 2) { rect(30.2f, 48.5f, 33.8f, 56, hrc); rect(28.4f, 41.6f, 35.6f, 42.6f, hrc); }
    if (beard == 3) rect(28.4f, 41.4f, 35.6f, 42.8f, hrc);
    if (sex) { ell(22, 36, 27, 40, mul(lip, 104)); ell(37, 36, 42, 40, mul(lip, 104)); ell(22, 36, 27, 40, light); }
    switch (hair) {
    case HAIR_MOHAWK:
        rect(0, 0, 64, 22, mul(sk, 70)); rect(26, 0, 38, 24, hrc); rect(0, 0, 8, 64, hrc); rect(56, 0, 64, 64, hrc); break;
    case HAIR_SHORT:
        rect(0, 0, 64, 21, hrc); ell(20, 14, 44, 28, sk); rect(0, 0, 14, 44, hrc); rect(50, 0, 64, 44, hrc); rect(0, 0, 64, 17, hrc); break;
    case HAIR_LONG: case HAIR_PONY:
        rect(0, 0, 64, 22, hrc); ell(21, 15, 43, 29, sk); rect(0, 0, 20, 64, hrc); rect(44, 0, 64, 64, hrc); rect(0, 0, 64, 17, hrc); break;
    case HAIR_BUN:
        rect(0, 0, 64, 22, hrc); ell(20, 16, 44, 30, sk); rect(0, 0, 16, 40, hrc); rect(48, 0, 64, 40, hrc); rect(0, 0, 64, 18, hrc); break;
    default:
        ell(26, 3, 38, 12, light); break;
    }
    shade_face(hrc, hair == HAIR_BALD);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            int r = 0, g = 0, b = 0;
            for (int k = 0; k < 4; k++) {
                const u8 *p = &face_hi[(((y * 2 + (k >> 1)) * 128) + x * 2 + (k & 1)) * 3];
                r += p[0]; g += p[1]; b += p[2];
            }
            face_tex[y * 64 + x] = RGB15(r >> 5, g >> 5, b >> 5) | BIT(15);
        }
}

// Build a complete Look from palette indices (ICW caw.c npc_look_p).
void npc_look(Look *lk, int sex, int skin, int hair, int hairc, int eyes, int beard, int top, int pants, int boots, float height, float build)
{
    if (skin < 0 || skin > 8) skin = 1;
    if (hairc < 0 || hairc > 7) hairc = 0;
    if (eyes < 0 || eyes > 4) eyes = 0;
    if (top < 0 || top > 9) top = 0;
    if (pants < 0 || pants > 9) pants = 2;
    if (boots < 0 || boots > 9) boots = 4;
    paint_face(sex, skin, hair, hairc, eyes, beard);
    C3 sk = SKIN[skin], hr = HAIRC[hairc], tp = GEAR[top], pn = GEAR[pants], bt = GEAR[boots];
    memset(lk, 0, sizeof *lk);
    lk->skin = CC8(sk.r, sk.g, sk.b); lk->hair = lk->hair2 = CC8(hr.r, hr.g, hr.b);
    lk->top = CC8(tp.r, tp.g, tp.b); lk->pants = CC8(pn.r, pn.g, pn.b); lk->boots = CC8(bt.r, bt.g, bt.b);
    lk->accent = lk->top;
    lk->fem = sex; lk->hairstyle = hair; lk->height = height; lk->build = build;
    DC_FlushRange(face_tex, sizeof face_tex);
    lk->faceTex = load_tex_pal(face_tex, 64, 64, 1);
    build_look2(lk, 1);
}

// The Friendship Square pair: the player (a bracelet maker) and Maya Flores (Beadheads, from nrlife_data.js).
void fb_chars_init(void)
{
    npc_look(&fb_player_look, 1, 1, HAIR_PONY, 2, 0, 0, 1, 2, 5, 0.96f, 0.92f);   // teal top, navy jeans, white sneakers, brown ponytail
    npc_look(&fb_maya_look, 1, 3, HAIR_CURLY, 1, 1, 0, 6, 3, 5, 0.95f, 0.95f);    // gold top, green skirt, dark curls, tan skin
}
