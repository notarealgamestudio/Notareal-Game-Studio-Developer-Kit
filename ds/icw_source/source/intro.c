// The opening: a five-shot presentation inside the arena, built from the game's own models instead of one
// long lock-up. It borrows the language of the three games the owner named: WWF WrestleMania 2000's ramp
// walk, pyro and name plate; the open-world establishing shot and slow dolly of GTA V; and the calm title
// card of The Sims 4. Every shot is skippable from the first frame with A, START or the touch screen, so
// the pad is never held and the menu is one button away.
#include "icw.h"
#include <string.h>
#include "menu_0_bin.h"
#include "belt_world_bin.h"
#include "font_big_bin.h"
#include "font_ui_bin.h"

static void scan(void) { input_scan(); }
static int skip(void) { return (keys_down() & (KEY_START | KEY_A | KEY_TOUCH)) != 0; }
static float ease(float t) { if (t < 0) t = 0; if (t > 1) t = 1; return t * t * (3 - 2 * t); }
static int clamp31(int v) { return v < 0 ? 0 : v > 31 ? 31 : v; }

/* ---- the letterbox and the captions ------------------------------------------------------------ */
static void bars(u16 *fb)
{
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(1 + y / 70, 1, 2 + y / 54));
    fill_rect(fb, 0, 0, 256, 17, 0);
    fill_rect(fb, 0, 175, 256, 192, 0);
}
/* a name plate, the way a television lower third sits: a dark card, a gold edge, a name and a line */
static void plate(u16 *fb, const char *big, const char *small, int t)
{
    if (t < 14) return;
    int a = t > 24 ? 31 : (t - 14) * 31 / 10;
    int x = 10, y = 124;
    fill_rect(fb, x, y, x + 172, y + 36, 0);
    fill_rect(fb, x, y, x + 172, y + 1, RGB15(a, a * 3 / 4, 0));
    fill_rect(fb, x, y, x + 3, y + 36, RGB15(a, a * 3 / 4, 0));
    draw_text(fb, font_big_bin, x + 9, y + 3, big, RGB15(a, a, a));
    draw_text(fb, font_ui_bin, x + 10, y + 23, small, RGB15(a * 2 / 3, a * 2 / 3, a * 3 / 4));
}
/* a caption that fades up: 2D has no alpha, so the colour walks up from black */
static void caption(u16 *fb, const char *s, int y, int v, int big)
{
    v = clamp31(v);
    if (v <= 0) return;
    if (big) draw_text_c(fb, font_big_bin, 128, y, s, RGB15(v, v, v));
    else draw_text_c(fb, font_ui_bin, 128, y, s, RGB15(v, v, v));
}
static void hint(u16 *fb) { draw_text(fb, font_ui_bin, 190, 181, "START TO SKIP", RGB15(13, 13, 16)); }

/* ---- the poses the entrance needs -------------------------------------------------------------- */
/* The pelvis sits at MAT_Y + py for every pose, so -MAT_Y is a man standing on the floor: the value the
 * rooms use. One over that body pitch puts him on his back. */
static void stand(Pose *p, float ph)
{
    memset(p, 0, sizeof *p);
    p->torso = 6 + sinf(ph) * 1.5f; p->head = -6; p->sh[0] = 34; p->sh[1] = 30;
    p->roll[0] = p->roll[1] = 26; p->el[0] = 70; p->el[1] = 76;
    p->hip[0] = 8; p->hip[1] = -4; p->kn[0] = 12; p->kn[1] = 14; p->py = -MAT_Y;
}
static void arms_wide(Pose *p, float ph)
{
    stand(p, ph);
    p->torso = -4; p->head = -16;
    p->sh[0] = p->sh[1] = 14; p->roll[0] = p->roll[1] = 72; p->el[0] = p->el[1] = 14;
}
static void taunt(Pose *p, float ph)
{
    arms_wide(p, ph);
    p->sh[0] = 150 + sinf(ph) * 12; p->sh[1] = 150 - sinf(ph) * 12;
    p->roll[0] = p->roll[1] = 26; p->el[0] = p->el[1] = 22; p->head = -20;
}
static void walk_pose(Pose *p, float ph, float amp)
{
    stand(p, ph);
    float s = sinf(ph);
    p->hip[0] += 26 * s * amp; p->hip[1] -= 26 * s * amp;
    p->kn[0] += (s < 0 ? -s * 32 : 5) * amp; p->kn[1] += (s > 0 ? s * 32 : 5) * amp;
    p->sh[0] = 20 - 14 * s * amp; p->sh[1] = 20 + 14 * s * amp;
    p->roll[0] = p->roll[1] = 34; p->el[0] = p->el[1] = 24;
    p->torso = 3; p->py -= fabsf(s) * 0.03f * amp;
}
static void lockup(Pose *p, float ph)
{
    stand(p, ph);
    p->torso = 24; p->head = -10;
    p->sh[0] = p->sh[1] = 96; p->roll[0] = p->roll[1] = 28; p->el[0] = p->el[1] = 34;
    p->hip[0] = 16; p->hip[1] = -4; p->kn[0] = p->kn[1] = 22; p->py -= 0.06f;
}
static void strain(Pose *p, float ph, float k)
{
    stand(p, ph);
    p->torso = -18 * k; p->head = -8;
    p->sh[0] = p->sh[1] = 104; p->roll[0] = p->roll[1] = 26; p->el[0] = p->el[1] = 30;
    p->kn[0] = p->kn[1] = 16 + 12 * k;
    p->py -= 0.10f * k;
}
static void lifted(Pose *p, float k)
{
    memset(p, 0, sizeof *p);
    p->body = -84 * k; p->head = -14 * k;
    p->sh[0] = p->sh[1] = 46; p->roll[0] = p->roll[1] = 40; p->el[0] = p->el[1] = 46;
    p->hip[0] = p->hip[1] = 8; p->kn[0] = p->kn[1] = 20;
    p->py = -MAT_Y + 0.62f * k;
}
static void down(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->body = -88; p->py = -MAT_Y + 0.12f; p->head = 8;
    p->sh[0] = 26; p->sh[1] = 40; p->roll[0] = 58; p->roll[1] = 48; p->kn[0] = 12; p->kn[1] = 26;
}
/* the pyro: two columns on the stage, each a rising stack of bright boxes that burns out */
static void pyro(float z, float t)
{
    if (t < 0 || t > 1) return;
    poly(t < 0.55f ? 31 : (int)(31 * (1.0f - t) * 2), 9);
    for (int side = 0; side < 2; side++) {
        float x = side ? 2.3f : -2.3f;
        for (int i = 0; i < 7; i++) {
            float k = ease(t * 1.4f - i * 0.06f);
            if (k <= 0) continue;
            float y = 0.95f + k * (2.0f + i * 0.24f), s = 0.11f - i * 0.008f;
            int c = 255 - i * 24;
            box(x - s, y, z - s, x + s, y + s * 3.2f, z + s, c, (int)(c * 0.86f), (int)(c * 0.32f));
        }
    }
    poly(31, 0);
}

void intro_run(u16 *sub)
{
    u16 *fb;
    const Look *a = cast_look(C_STEVE), *b = cast_look(C_VIPER);
    Pose pa, pb;
    int skipped = 0;
    glClearColor(0, 0, 0, 31);
    for (int i = 0; i < 192; i++) fill_rect(sub, 0, i, 256, i + 1, 0);
    ui_flip(sub);
    bgm_start(0);

    /* ---- 1: the room, from the back of the house -------------------------------------------------
     * GTA V opens an area with a wide, slow move before it shows you a person. The ring, the lights and
     * the crowd first, then the place and the time. */
    for (int t = 0; t < 110 && !skipped; t++) {
        frame++;
        scan();
        if (t > 2 && skip()) { skipped = 1; break; }
        float k = ease(t / 110.0f);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt((7.4f - 1.6f * k) * SC, (5.6f - 0.5f * k) * SC, (8.6f - 1.5f * k) * SC,
                  0, (1.5f + 0.1f * k) * SC, -0.8f * SC, 0, 1, 0);
        draw_scene();
        glFlush(0);
        fb = ui_back;
        bars(fb);
        caption(fb, "LAKEWOOD, WASHINGTON", 38, (t - 20) * 31 / 24, 1);
        caption(fb, "SATURDAY  -  DOORS AT SEVEN", 62, (t - 34) * 31 / 24, 0);
        caption(fb, "ICW  INDIE PROMOTION", 152, (t - 62) * 31 / 26, 0);
        draw_text_c(fb, font_ui_bin, 128, 4, "A NOTAREAL GAME STUDIO PRODUCTION", RGB15(16, 16, 19));
        hint(fb);
        ui_flip(sub);
    }

    /* ---- 2: the walk to the ring --------------------------------------------------------------
     * WrestleMania 2000's best idea: the star walks the ramp to his own music with the pyro going off
     * behind him, and the camera goes backwards in front of him. The plate names him on the way. */
    for (int t = 0; t < 190 && !skipped; t++) {
        frame++;
        scan();
        if (skip()) { skipped = 1; break; }
        float k = ease(t / 190.0f);
        float wz = -6.5f + 2.1f * k;
        walk_pose(&pa, t * 0.20f, 1.0f);
        float pyro_t = (t > 34 && t < 150) ? (t - 34) / 116.0f : -1.0f;
        if (t == 34) sfx(SFX_CROWD);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt((3.15f - 1.0f * k) * SC, 1.50f * SC, (wz + 0.65f) * SC,
                  0, 1.15f * SC, wz * SC, 0, 1, 0);
        draw_scene();
        lights_on();
        draw_wrestler(a, 0, wz, 180, &pa, 2);
        pyro(-8.2f, pyro_t);
        glFlush(0);
        fb = ui_back;
        bars(fb);
        plate(fb, "STEVE", "THE PEOPLE'S CHAMPION", t);
        caption(fb, "THE MAIN EVENT", 30, (t - 60) * 31 / 30, 0);
        hint(fb);
        ui_flip(sub);
    }

    /* ---- 3: through the ropes ---------------------------------------------------------------- */
    for (int t = 0; t < 130 && !skipped; t++) {
        frame++;
        scan();
        if (skip()) { skipped = 1; break; }
        float k = ease(t / 130.0f);
        float cwz = 1.95f - 1.35f * ease(t / 50.0f);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt((0.95f - 0.35f * k) * SC, (1.86f + 0.06f * k) * SC, (3.95f + 0.15f * k) * SC,
                  0, 1.05f * SC, 0.05f * SC, 0, 1, 0);
        draw_scene();
        lights_on();
        if (t < 50) walk_pose(&pa, t * 0.20f, 1.0f); else { stand(&pa, t * 0.1f); pa.torso = 4; }
        draw_wrestler(a, -0.55f, cwz, 200, &pa, 2);
        taunt(&pb, t * 0.08f);
        draw_wrestler(b, 0.55f, -0.35f, 160, &pb, 3);
        glFlush(0);
        fb = ui_back;
        bars(fb);
        plate(fb, "VIPER", "UNBEATEN IN THIS BUILDING", t);
        hint(fb);
        ui_flip(sub);
    }

    /* ---- 4: the slam ------------------------------------------------------------------------ */
    for (int t = 0; t < 130 && !skipped; t++) {
        frame++;
        scan();
        if (skip()) { skipped = 1; break; }
        float k = ease(t / 130.0f);
        float shake = 0, lift = 0;
        if (t < 30) { lockup(&pa, t * 0.1f); lockup(&pb, t * 0.1f); }
        else if (t < 74) { lift = ease((t - 30) / 44.0f); strain(&pa, t * 0.1f, lift); lifted(&pb, lift); }
        else if (t < 100) {
            float f = ease((t - 74) / 26.0f);
            lift = 1.0f - f;
            stand(&pa, t * 0.1f); pa.torso = 20 * f;
            lifted(&pb, lift);
            shake = (1.0f - f) * 0.05f;
        } else { taunt(&pa, t * 0.10f); down(&pb); }
        if (t == 30) sfx(SFX_HIT);
        if (t == 74) { sfx(SFX_SLAM); sfx(SFX_CROWD); }
        float focus = (t < 74) ? 0.95f + 0.55f * lift : 0.85f;
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt((1.15f + 0.4f * k + shake) * SC, (1.95f + shake * 2) * SC, (4.15f - 0.3f * k) * SC,
                  0, focus * SC, 0.1f * SC, 0, 1, 0);
        draw_scene();
        lights_on();
        draw_wrestler(a, -0.35f, 0.14f, 92, &pa, 2);
        draw_wrestler(b, 0.30f, -0.02f, -88, &pb, 3);
        glFlush(0);
        fb = ui_back;
        bars(fb);
        if (t > 92) caption(fb, "AND THE CROWD IS ON ITS FEET", 140, (t - 92) * 31 / 26, 0);
        hint(fb);
        ui_flip(sub);
    }

    /* ---- 5: the title ----------------------------------------------------------------------- */
    for (int t = 0; t < 140 && !skipped; t++) {
        frame++;
        scan();
        if (skip()) { skipped = 1; break; }
        float k = ease(t / 140.0f);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt((1.6f + 0.9f * k) * SC, (2.4f + 2.6f * k) * SC, (5.0f + 2.8f * k) * SC,
                  0, 1.2f * SC, (-1.0f - 0.6f * k) * SC, 0, 1, 0);
        draw_scene();
        lights_on();
        if (t < 90) { arms_wide(&pa, t * 0.1f); pa.head = -14; draw_wrestler(a, -0.35f, 0, 92, &pa, 2); down(&pb); draw_wrestler(b, 0.30f, 0, -88, &pb, 3); }
        glFlush(0);
        fb = ui_back;
        bars(fb);
        if (t > 20) {
            int v = clamp31((t - 20) * 31 / 26);
            const u16 *art = (const u16 *)belt_world_bin;
            for (int y = 0; y < 64; y++)
                for (int x = 0; x < 208; x++) {
                    u16 px = art[y * 208 + x];
                    if (px) fb[(30 + y) * 256 + 24 + x] = (u16)(((px & 31) * v / 31) | ((((px >> 5) & 31) * v / 31) << 5) | ((((px >> 10) & 31) * v / 31) << 10) | BIT(15));
                }
            caption(fb, "INDIE PROMOTION", 104, v, 1);
            caption(fb, "INTERNATIONAL CHAMPIONS WRESTLING", 128, v * 3 / 4, 0);
            caption(fb, "A: START", 156, (t - 74) * 31 / 26, 0);
        }
        hint(fb);
        ui_flip(sub);
    }
    lcdSwap();

    /* ---- the menu comes down ----------------------------------------------------------------- */
    if (!skipped) {
        sfx(SFX_BELL);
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
    }
}
