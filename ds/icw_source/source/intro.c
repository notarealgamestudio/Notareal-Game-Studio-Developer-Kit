// Boot sequence: the studio logo, then a two-screen cinematic - a wrestler is thrown down through the gap
// between the screens, pinned on the bottom screen, and the start menu crashes down on top of them.
#include "icw.h"
#include <string.h>
#include "studio_logo_bin.h"
#include "menu_0_bin.h"
#include "font_big_bin.h"
#include "font_ui_bin.h"

static int skip(void) { input_scan(); return (keys_down() & (KEY_START | KEY_A | KEY_TOUCH)) != 0; }
static void stance(Pose *p) { memset(p, 0, sizeof *p); p->torso = 10; p->head = -8; p->py = -0.05f; p->sh[0] = 45; p->sh[1] = 40; p->roll[0] = p->roll[1] = 18; p->el[0] = 95; p->el[1] = 100; p->hip[0] = 14; p->hip[1] = -6; p->kn[0] = 18; p->kn[1] = 20; p->hroll[0] = p->hroll[1] = 7; }
static void lift(Pose *p) { memset(p, 0, sizeof *p); p->torso = -10; p->head = -20; p->sh[0] = p->sh[1] = 170; p->roll[0] = p->roll[1] = 14; p->el[0] = p->el[1] = 20; p->kn[0] = p->kn[1] = 20; p->py = -0.06f; }
static void stiff(Pose *p) { memset(p, 0, sizeof *p); p->sh[0] = p->sh[1] = 60; p->roll[0] = p->roll[1] = 30; p->el[0] = p->el[1] = 30; p->hip[0] = p->hip[1] = 10; p->hroll[0] = p->hroll[1] = 8; }

static void debris(int t, float y0)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(9)); glBindTexture(0, 0);
    for (int i = 0; i < 14; i++) {
        float a = i * 1.7f, r = 0.3f + (i % 5) * 0.22f + (t < 40 ? t : 40) * 0.012f, y = y0 - t * (0.05f + (i % 4) * 0.02f) + (i % 3) * 0.4f, s = 0.04f + (i % 3) * 0.035f;
        if (y < MAT_Y + 0.02f) y = MAT_Y + 0.02f;
        int g = 196 + (i % 3) * 18;                                   // drywall chunks: off-white plaster
        box(cosf(a) * r - s, y, sinf(a) * r - s * 0.7f, cosf(a) * r + s, y + s * 0.5f, sinf(a) * r + s * 0.7f, g, g - 4, g - 12);
    }
}

void intro_run(u16 *sub)
{
    // --- studio logo on the top screen
    dmaCopy(studio_logo_bin, sub, 256 * 192 * 2);
    lcdSwap();
    glClearColor(0, 0, 0, 31);
    for (int i = 0; i < 170; i++) { glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glFlush(0); swiWaitForVBlank(); if (i > 20 && skip()) break; if (i == 10) sfx(SFX_COIN); }
    lcdSwap();
    for (int y = 0; y < 192; y++) fill_rect(sub, 0, y, 256, y + 1, 0);
    glClearColor(4, 4, 8, 31);

    const Look *a = cast_look(C_STEVE), *b = cast_look(C_VIPER);
    Pose pa, pb, t0, t1;
    int skipped = 0;
    bgm_start(0);
    // --- top screen: the lock-up, the lift, the throw
    for (int t = 0; t < 230 && !skipped; t++) {
        frame++;
        if (skip()) skipped = 1;
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float ca = 0.12f + t * 0.002f;                  // stays clear of the corner post
        gluLookAt(sinf(ca) * 4.4f * SC, (MAT_Y + 2.2f + t * 0.003f) * SC, cosf(ca) * 4.4f * SC, 0, (MAT_Y + 1.25f) * SC, 0, 0, 1, 0);
        draw_scene();
        lights_on();
        float k = t < 60 ? 0 : t < 110 ? (t - 60) / 50.0f : 1;
        stance(&t0); lift(&t1); pose_lerp(&pa, &t0, &t1, k);
        stance(&t0); stiff(&t1); pose_lerp(&pb, &t0, &t1, k);
        pb.body = -90 * k; pb.py = 0.95f * k; pb.pz = 0.5f * k;
        float bx = 0.35f, by = 0;
        if (t >= 170) { float f = (t - 170) / 60.0f; pb.py = 0.95f + f * 0.6f - f * f * 5.0f; pb.pz = 0.5f + f * 3.5f; pb.body = -90 - f * 200; by = 0; t1 = pa; stance(&t0); pose_lerp(&pa, &t1, &t0, f * 2); pa.torso = 40 * (f < 0.5f ? f * 2 : 1); }
        if (t == 170) sfx(SFX_CROWD);
        draw_wrestler(a, -0.35f, 0, 90, &pa, 2);
        draw_wrestler(b, bx, by, -90, &pb, 3);
        glFlush(0);
        swiWaitForVBlank();
    }
    // --- he comes through the gap: the 3D moves to the bottom screen
    if (!skipped) {
        lcdSwap();
        sfx(SFX_SLAM); sfx(SFX_HIT);
        for (int y = 0; y < 192; y++) fill_rect(sub, 0, y, 256, y + 1, RGB15(1, 1, 3));
        for (int i = 0; i < 26; i++) {                                // the broken edge, on the top screen now
            int x = i * 10, h = 150 + ((i * 37) % 40);
            fill_rect(sub, x, h, x + 10, 192, RGB15(9, 9, 11)); fill_rect(sub, x + 2, h - 6, x + 6, h, RGB15(9, 9, 11));
        }
        draw_text_c(sub, font_ui_bin, 128, 64, "INTERNATIONAL CHAMPIONS WRESTLING", RGB15(31, 31, 31));
        draw_text_c(sub, font_big_bin, 128, 84, "INDIE PROMOTION", RGB15(31, 24, 6));
        for (int t = 0; t < 250 && !skipped; t++) {
            frame++;
            if (skip()) skipped = 1;
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            gluLookAt(2.6f * SC, (MAT_Y + 2.6f) * SC, 3.4f * SC, 0, (MAT_Y + 0.4f) * SC, 0, 0, 1, 0);
            draw_scene();
            lights_on();
            // Viper drops in from above and lands flat; Steve follows and covers him
            float fy = t < 30 ? 4.0f * (1 - t / 30.0f) * (1 - t / 30.0f) + 0 : 0;
            memset(&pb, 0, sizeof pb); pb.body = -90; pb.py = -0.92f + (t < 30 ? 4.0f * (1 - (t / 30.0f) * (t / 30.0f)) : 0);
            pb.sh[0] = 20; pb.sh[1] = 35; pb.roll[0] = 55; pb.roll[1] = 45; pb.kn[1] = 24 + (t > 90 ? sinf(t * 0.3f) * 14 : 0); pb.head = 10;
            (void)fy;
            if (t == 30) { sfx(SFX_SLAM); sfx(SFX_CROWD); }
            draw_wrestler(b, 0, 0, 0, &pb, 3);
            if (t > 40) {
                float f = t < 70 ? (t - 40) / 30.0f : 1;
                memset(&pa, 0, sizeof pa);
                pa.body = 84 * f; pa.py = 3.5f * (1 - f) * (1 - f) - 0.70f * f; pa.head = -30; pa.sh[0] = pa.sh[1] = 85; pa.roll[0] = pa.roll[1] = 35; pa.el[0] = pa.el[1] = 25; pa.kn[0] = pa.kn[1] = 25; pa.hroll[0] = pa.hroll[1] = 14;
                if (t == 70) sfx(SFX_SLAM);
                draw_wrestler(a, -0.4f, -0.3f, 90, &pa, 2);
            }
            debris(t, MAT_Y + 4.0f);
            glFlush(0);
            swiWaitForVBlank();
            for (int c = 0; c < 3; c++) if (t == 110 + c * 40) {       // the count, on the top screen
                fill_rect(sub, 96, 110, 160, 146, RGB15(1, 1, 3));
                char s[2] = { '1' + c, 0 };
                draw_text_c(sub, font_big_bin, 128, 118, s, RGB15(31, 31, 31));
                sfx(SFX_COUNT);
            }
        }
        lcdSwap();
    }
    // --- the start menu crashes down onto the bottom screen
    sfx(SFX_BELL);
    const u16 *menu = (const u16 *)menu_0_bin;
    static const s16 DROP[14] = { -192, -150, -104, -56, 0, -22, -34, -22, 0, -8, -12, -6, 0, 0 };
    for (int i = 0; i < 14; i++) {
        int off = DROP[i];
        for (int y = 0; y < 192; y++) {
            int sy = y - off;
            if (sy >= 0 && sy < 192) memcpy(ui_back + y * 256, menu + sy * 256, 512); else for (int x = 0; x < 256; x++) ui_back[y * 256 + x] = BIT(15);
        }
        if (i == 4) { sfx(SFX_SLAM); sfx(SFX_CROWD); }
        if (i == 8) sfx(SFX_HIT);
        for (int f = 0; f < 2; f++) { glMatrixMode(GL_MODELVIEW); glLoadIdentity(); gluLookAt(6 * SC, 5 * SC, 8 * SC, 0, 1.4f * SC, 0, 0, 1, 0); draw_scene(); glFlush(0); swiWaitForVBlank(); if (f == 0) ui_flip(sub); }
    }
}
