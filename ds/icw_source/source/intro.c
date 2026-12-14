// Boot: the studio mark on the top screen, then the ring. Two men walk in, tie up, one is thrown into the ropes,
// takes a clothesline, is lifted and thrown down through the gap between the screens, lands flat on the bottom
// screen, gets covered, and the count goes up on the top screen. Then the start menu crashes down on them.
//
// This keeps the shape the owner asked for (the two-screen fall) and rebuilds the wrestling itself: every beat is a
// keyed pose pair with an eased blend, so a body settles instead of snapping, and each beat has its own sound and
// camera. A, START or the touch screen skip from the first frame.
#include "icw.h"
#include <string.h>
#include "studio_logop_bin.h"
#include "menu_0_bin.h"
#include "font_big_bin.h"
#include "font_ui_bin.h"

static int skip(void) { input_scan(); return (keys_down() & (KEY_START | KEY_A | KEY_TOUCH)) != 0; }
/* smoothstep: 0 and 1 with no sudden start or stop, which is what made the first version read as mechanical */
static float ease(float t) { if (t < 0) t = 0; if (t > 1) t = 1; return t * t * (3.0f - 2.0f * t); }
static int cl(int v) { return v < 0 ? 0 : v > 31 ? 31 : v; }
static float lerpf(float a, float b, float k) { return a + (b - a) * k; }

/* ---------------------------------------------------------------- the poses */
static void stance(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->torso = 10; p->head = -8; p->py = -0.05f; p->sh[0] = 45; p->sh[1] = 40;
    p->roll[0] = p->roll[1] = 18; p->el[0] = 95; p->el[1] = 100;
    p->hip[0] = 14; p->hip[1] = -6; p->kn[0] = 18; p->kn[1] = 20; p->hroll[0] = p->hroll[1] = 7;
}
/* walking in: the arms swing against the legs and the shoulders roll */
static void walk(Pose *p, float ph)
{
    memset(p, 0, sizeof *p);
    float s = sinf(ph);
    p->torso = 4; p->head = -6;
    p->hip[0] = 26 * s; p->hip[1] = -26 * s;
    p->kn[0] = (s < 0 ? -s * 30 : 5); p->kn[1] = (s > 0 ? s * 30 : 5);
    p->sh[0] = 26 - 20 * s; p->sh[1] = 26 + 20 * s;
    p->roll[0] = p->roll[1] = 24; p->el[0] = p->el[1] = 26;
    p->bank = 2 * s; p->py = -0.03f * fabsf(s);
}
static void tieup(Pose *p, float ph)
{
    stance(p);
    p->torso = 26; p->head = -14; p->py = -0.10f;
    p->sh[0] = 98 + sinf(ph) * 3; p->sh[1] = 92 - sinf(ph) * 3;
    p->roll[0] = p->roll[1] = 30; p->el[0] = p->el[1] = 32;
    p->hip[0] = 18; p->hip[1] = -2; p->kn[0] = 24; p->kn[1] = 22;
}
/* the shove: he leans back on his heels with both arms out */
static void shoved(Pose *p, float k)
{
    stance(p);
    p->torso = -20 * k; p->head = -22 * k;
    p->sh[0] = p->sh[1] = lerpf(60, 20, k); p->roll[0] = p->roll[1] = 62;
    p->el[0] = p->el[1] = 30; p->hip[0] = -8 * k; p->hip[1] = 12 * k;
    p->py = -0.10f * k;
}
/* the clothesline arm, all the way through */
static void swing(Pose *p, float k)
{
    stance(p);
    p->torso = lerpf(-10, 16, k); p->head = -6;
    p->sh[1] = lerpf(120, 66, k); p->roll[1] = lerpf(-40, 60, k); p->el[1] = 22;
    p->sh[0] = 34; p->roll[0] = 20; p->el[0] = 70;
    p->hip[1] = 16 * k; p->kn[1] = 20;
}
/* taking it: the head snaps and the body follows */
static void taken(Pose *p, float k)
{
    stance(p);
    p->torso = -28 * k; p->head = -34 * k; p->bank = 14 * k; p->twist = -26 * k;
    p->sh[0] = 40; p->sh[1] = 78; p->roll[0] = 74; p->roll[1] = 60;
    p->el[0] = 18; p->el[1] = 26; p->kn[0] = 8; p->kn[1] = 26; p->py = -0.08f * k;
}
static void lift(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->torso = -10; p->head = -20; p->sh[0] = p->sh[1] = 170;
    p->roll[0] = p->roll[1] = 14; p->el[0] = p->el[1] = 20;
    p->kn[0] = p->kn[1] = 20; p->py = -0.06f;
}
static void held(Pose *p, float k)
{
    memset(p, 0, sizeof *p);
    p->body = -88 * k; p->head = -12;
    p->sh[0] = p->sh[1] = lerpf(40, 90, k); p->roll[0] = p->roll[1] = 46;
    p->el[0] = p->el[1] = 40; p->kn[0] = 26; p->kn[1] = 30;
    p->py = -MAT_Y + 0.55f * k;
}
static void flat(Pose *p, float breathe)
{
    memset(p, 0, sizeof *p);
    p->body = -90; p->py = -MAT_Y + 0.10f; p->head = 10;
    p->sh[0] = 20; p->sh[1] = 38; p->roll[0] = 58; p->roll[1] = 46;
    p->kn[0] = 10; p->kn[1] = 22 + breathe * 8;
    p->torso = breathe * 3;
}
static void cover(Pose *p, float k)
{
    memset(p, 0, sizeof *p);
    p->body = -66 * k; p->py = -MAT_Y + 0.30f * k; p->head = -16;
    p->sh[0] = 120; p->sh[1] = 60; p->roll[0] = 30; p->roll[1] = 60;
    p->el[0] = 24; p->el[1] = 30; p->kn[0] = 20; p->kn[1] = 34;
}

/* ---------------------------------------------------------------- the picture */
/* a soft shadow on the canvas: a dark flat box, two sizes, so a body reads as standing on the mat */
static void shadow(float x, float z, float r)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(11)); glBindTexture(0, 0);
    box(x - r, MAT_Y + 0.015f, z - r * 0.8f, x + r, MAT_Y + 0.02f, z + r * 0.8f, 18, 16, 22);
    box(x - r * 0.6f, MAT_Y + 0.022f, z - r * 0.5f, x + r * 0.6f, MAT_Y + 0.026f, z + r * 0.5f, 10, 9, 13);
}
/* camera flashes in the crowd: four white sparks that blink on their own clocks */
static void crowd_flash(int t)
{
    static const float FX[4] = { -3.4f, 3.2f, -2.2f, 4.0f }, FZ[4] = { 3.6f, 3.2f, 5.4f, 5.8f }, FY[4] = { 2.2f, 2.6f, 3.0f, 2.4f };
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(12)); glBindTexture(0, 0);
    for (int i = 0; i < 4; i++) {
        int ph = (t + i * 37) % 90;
        if (ph > 5) continue;
        float s = 0.05f + 0.02f * (ph % 3);
        box(FX[i] - s, FY[i] - s, FZ[i] - s, FX[i] + s, FY[i] + s, FZ[i] + s, 31, 30, 28);
    }
}
/* the broken edge of the top screen, drawn on the top screen once the picture has moved to the bottom: shards,
 * not a comb, so it reads as the canvas being punched through */
static void shards(u16 *fb)
{
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(1, 1, 3));
    for (int i = 0; i < 22; i++) {
        int x = i * 12 + ((i * 7) % 5), w = 9, h = 148 + ((i * 41) % 30);
        fill_rect(fb, x, h, x + w, 192, RGB15(8, 8, 10));
    }
    /* a few pale lines running up from the break, like plaster cracks */
    for (int i = 0; i < 9; i++) {
        int x = 14 + i * 27;
        for (int k = 0; k < 18; k++) {
            int yy = 146 - k - ((i * 13) % 9);
            fill_rect(fb, x + (k % 4), yy, x + (k % 4) + 1, yy + 1, RGB15(15, 14, 17));
        }
    }
}
static void title_card(u16 *fb)
{
    draw_text_c(fb, font_ui_bin, 128, 60, "INTERNATIONAL CHAMPIONS WRESTLING", RGB15(31, 31, 31));
    draw_text_c(fb, font_big_bin, 128, 80, "INDIE PROMOTION", RGB15(31, 24, 6));
    fill_rect(fb, 76, 96, 180, 97, RGB15(31, 22, 6));
    draw_text_c(fb, font_ui_bin, 128, 102, "LAKEWOOD, WASHINGTON", RGB15(17, 18, 22));
}
static void count_text(u16 *fb, int n)
{
    fill_rect(fb, 100, 108, 156, 142, RGB15(1, 1, 3));
    fill_rect(fb, 100, 108, 156, 110, RGB15(29, 23, 7));
    char s[2] = { (char)('0' + n), 0 };
    draw_text_c(fb, font_big_bin, 128, 116, s, RGB15(31, 27, 10));
}

void intro_run(u16 *sub)
{
    /* ---- the studio mark, on the TOP screen (the sub picture is moved up for it, then back) */
    blit_pal8(sub, studio_logop_bin);
    lcdSwap();
    glClearColor(0, 0, 0, 31);
    for (int i = 0; i < 120; i++) {
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glFlush(0); swiWaitForVBlank();
        if (i > 18 && skip()) break;
        if (i == 8) sfx(SFX_COIN);
    }
    lcdSwap();
    for (int y = 0; y < 192; y++) fill_rect(sub, 0, y, 256, y + 1, 0);
    glClearColor(4, 4, 8, 31);

    const Look *a = cast_look(C_STEVE), *b = cast_look(C_VIPER);
    Pose pa, pb, p0, p1;
    int skipped = 0;
    bgm_start(0);

    /* ---- ACT 1, on the top screen: walk in, tie up, shove, clothesline, the lift, the throw ---------------- */
    for (int t = 0; t < 250 && !skipped; t++) {
        frame++;
        if (skip()) skipped = 1;
        float shake = 0;
        if (t >= 148 && t < 156) shake = (156 - t) * 0.012f;             /* the clothesline lands */
        if (t >= 236) shake = (t - 236) * 0.010f;                        /* the throw */
        float camz = 4.8f - ease(t / 120.0f) * 1.1f;
        if (t > 165) camz = 3.7f + ease((t - 165) / 60.0f) * 2.0f;       /* pull back under the throw */
        float camy = MAT_Y + 2.0f + ease(t / 200.0f) * 0.5f;
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt(sinf(0.10f + t * 0.0015f) * camz * SC + shake, camy * SC, cosf(0.10f + t * 0.0015f) * camz * SC,
                  0, (MAT_Y + 1.15f) * SC, 0, 0, 1, 0);
        draw_scene();
        lights_on();
        crowd_flash(t);

        float ax = -2.3f, az = 1.1f, bx = 2.3f, bz = -0.9f;
        /* 0-45: both walk to the middle */
        float wk = ease(t / 45.0f);
        ax = lerpf(-2.3f, -0.30f, wk); az = lerpf(1.1f, 0.18f, wk);
        bx = lerpf(2.3f, 0.30f, wk); bz = lerpf(-0.9f, -0.18f, wk);
        if (t < 45) { walk(&pa, t * 0.30f); walk(&pb, t * 0.30f + 3.14f); }
        /* 45-95: the collar and elbow, rocking */
        else if (t < 95) { tieup(&pa, t * 0.25f); tieup(&pb, t * 0.25f + 1.0f); }
        /* 95-125: Viper shoves him off */
        else if (t < 125) {
            float k = ease((t - 95) / 20.0f);
            shoved(&pa, k); az = 0.18f + 0.75f * k;
            p1 = pb; tieup(&p0, 0); pose_lerp(&pb, &p1, &p0, 0.3f);
        }
        /* 125-165: Steve comes back and clotheslines him */
        else if (t < 165) {
            float k = ease((t - 125) / 24.0f);
            swing(&pa, k); az = lerpf(0.93f, 0.20f, k);
            if (t > 148) { taken(&pb, ease((t - 148) / 14.0f)); bz = -0.18f - 0.55f * ease((t - 148) / 16.0f); }
            else tieup(&pb, t * 0.2f);
        }
        /* 165-236: the lift */
        else {
            float k = ease((t - 165) / 55.0f);
            lift(&pa); pa.torso = -10 - 12 * k; pa.sh[0] = pa.sh[1] = 150 + 20 * k; pa.py = -0.06f - 0.12f * k;
            held(&pb, k); bx = 0.30f; bz = -0.18f;
        }
        /* 236-250: the throw: he goes up and over the camera */
        if (t >= 236) {
            float f = ease((t - 236) / 14.0f);
            pb.py = 0.55f + f * 2.6f; pb.pz = f * 1.9f; pb.body = -88 - f * 90;
            pa.torso = 26 * f;
        }
        if (t == 148) { sfx(SFX_HIT); sfx(SFX_CROWD); }
        shadow(ax, az, 0.44f); shadow(bx + pb.pz * 0.2f, bz - pb.pz * 0.2f, 0.40f);
        draw_wrestler(a, ax, az, 90, &pa, 2);
        draw_wrestler(b, bx, bz, -90, &pb, 3);
        glFlush(0);
        swiWaitForVBlank();
    }

    /* ---- ACT 2, on the bottom screen: he comes through the gap and lands on the canvas -------------------- */
    if (!skipped) {
        lcdSwap();                                     /* 3D on the bottom panel, the broken edge on the top */
        sfx(SFX_CROWD);
        shards(ui_back);
        title_card(ui_back);
        ui_flip(sub);
        int counted = 0;
        for (int t = 0; t < 210 && !skipped; t++) {
            frame++;
            if (skip()) skipped = 1;
            float shake = t == 24 ? 0.30f : 0;
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            gluLookAt((2.5f + t * 0.002f) * SC, (MAT_Y + 2.4f) * SC + shake * SC, (3.5f - t * 0.001f) * SC,
                      0, (MAT_Y + 0.45f) * SC, 0, 0, 1, 0);
            draw_scene();
            lights_on();
            /* Viper falls out of the top screen and flattens on the canvas at t 24 */
            float land = ease(t / 24.0f);
            if (t < 24) { flat(&pb, 0); pb.py = -MAT_Y + 0.10f + 3.4f * (1 - land) * (1 - land); }
            else flat(&pb, sinf((t - 24) * 0.25f));
            /* Steve follows him down at t 60 and covers him */
            if (t >= 60) {
                float k = ease((t - 60) / 26.0f);
                cover(&pa, k);
                pa.py = -MAT_Y + 0.30f * k + 2.6f * (1 - k) * (1 - k);
            }
            if (t == 24) { sfx(SFX_SLAM); sfx(SFX_HIT); }
            if (t == 60) sfx(SFX_SLAM);
            shadow(0, 0, 0.55f);
            if (t >= 60) draw_wrestler(a, 0, -0.2f, 90, &pa, 2);
            draw_wrestler(b, 0, 0, 0, &pb, 3);
            glFlush(0);
            swiWaitForVBlank();
            /* the count, on the top screen: 1, 2, 3. It goes into the same back buffer as the broken edge, so the
             * next flip does not wipe it. */
            if (counted == 0 && t == 104) { counted = 1; count_text(ui_back, 1); sfx(SFX_COUNT); ui_flip(sub); }
            if (counted == 1 && t == 134) { counted = 2; count_text(ui_back, counted); sfx(SFX_COUNT); ui_flip(sub); }
            if (counted == 2 && t == 164) { counted = 3; count_text(ui_back, counted); sfx(SFX_COUNT); sfx(SFX_BELL); ui_flip(sub); }
        }
        lcdSwap();                                     /* the picture goes back to the top screen */
    }

    /* ---- the start menu crashes down onto the bottom screen ---------------------------------------------- */
    if (!skipped) sfx(SFX_BELL);
    const u16 *menu = (const u16 *)menu_0_bin;
    static const s16 DROP[14] = { -192, -150, -104, -56, 0, -22, -34, -22, 0, -8, -12, -6, 0, 0 };
    for (int i = 0; i < 14; i++) {
        int off = DROP[i];
        for (int y = 0; y < 192; y++) {
            int sy = y - off;
            if (sy >= 0 && sy < 192) memcpy(ui_back + y * 256, menu + sy * 256, 512);
            else for (int x = 0; x < 256; x++) ui_back[y * 256 + x] = BIT(15);
        }
        if (i == 4) { sfx(SFX_SLAM); sfx(SFX_CROWD); }
        if (i == 8) sfx(SFX_HIT);
        for (int f = 0; f < 2; f++) {
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            gluLookAt(6 * SC, 5 * SC, 8 * SC, 0, 1.4f * SC, 0, 0, 1, 0);
            draw_scene(); glFlush(0); swiWaitForVBlank();
            if (f == 0) ui_flip(sub);
        }
    }
    (void)cl;
}
