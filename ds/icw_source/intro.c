// Boot sequence: the studio logo, then a two-screen cinematic - a wrestler is thrown down through the gap
// between the screens, pinned on the bottom screen, and the start menu crashes down on top of them.
#include "icw.h"
#include "motion.h"
#include <string.h>
#include "studio_logo_bin.h"
#include "menu_0_bin.h"
#include "font_big_bin.h"
#include "font_ui_bin.h"

static int skip(void) { input_scan(); return (keys_down() & (KEY_START | KEY_A | KEY_TOUCH)) != 0; }
static void stance(Pose *p) { memset(p, 0, sizeof *p); p->torso = 10; p->head = -8; p->py = -0.05f; p->sh[0] = 45; p->sh[1] = 40; p->roll[0] = p->roll[1] = 18; p->el[0] = 95; p->el[1] = 100; p->hip[0] = 14; p->hip[1] = -6; p->kn[0] = 18; p->kn[1] = 20; p->hroll[0] = p->hroll[1] = 7; }
static void lift(Pose *p) { memset(p, 0, sizeof *p); p->torso = -10; p->head = -20; p->sh[0] = p->sh[1] = 170; p->roll[0] = p->roll[1] = 14; p->el[0] = p->el[1] = 20; p->kn[0] = p->kn[1] = 20; p->py = -0.06f; }
static void stiff(Pose *p) { memset(p, 0, sizeof *p); p->sh[0] = p->sh[1] = 60; p->roll[0] = p->roll[1] = 30; p->el[0] = p->el[1] = 30; p->hip[0] = p->hip[1] = 10; p->hroll[0] = p->hroll[1] = 8; }


/* ---------------------------------------------------------------- the opening fight
 * A scripted brawl on the real physics: Steve blindsides Python with a running clothesline, Python flips through the air and
 * bounces off the mat, gets up dazed, is whipped into the ropes and rebounds into a flying dropkick that throws him up through
 * the ceiling. The 3D moves to the bottom screen as he comes crashing back down, and Steve covers him. Slow motion, camera shake,
 * dust and plaster on every hard hit. Limbs are driven by the motion layer, so heads whip and arms flail from inertia. */
typedef struct { float x, z, yaw, y, vx, vy, vz, ang, spin; int fly, cls; Pose tg; Motion mo; const Look *lk; int id; } Act;
static void act_init(Act *a, const Look *lk, int id, float x, float z, float yaw)
{
    memset(a, 0, sizeof *a); a->lk = lk; a->id = id; a->x = x; a->z = z; a->yaw = yaw; motion_reset(&a->mo); a->cls = MC_IDLE; stance(&a->tg);
}
static void act_draw(Act *a)
{
    Pose o;
    motion_phys(&a->mo, a->x, a->z, a->yaw, a->lk->build * a->lk->height * a->lk->height, 0);
    motion_step(&a->mo, &a->tg, a->cls, &o);
    if (a->fly) { o.py = a->y; o.body = a->ang; o.px = o.pz = 0; }
    draw_wrestler(a->lk, a->x, a->z, a->yaw, &o, a->id);
}
static void p_run(Pose *p, float ph, float lean)
{
    float s = sinf(ph); memset(p, 0, sizeof *p);
    p->torso = lean; p->head = -lean * 0.6f; p->py = -0.06f + 0.03f * fabsf(s);
    p->sh[0] = 60 * s; p->sh[1] = -60 * s; p->el[0] = p->el[1] = 95; p->roll[0] = p->roll[1] = 10;
    p->hip[0] = 55 * s; p->hip[1] = -55 * s; p->kn[0] = 20 + 55 * fmaxf(0, -s); p->kn[1] = 20 + 55 * fmaxf(0, s); p->twist = -s * 8;
}
static void p_lariat(Pose *p) { stance(p); p->torso = 18; p->sh[1] = 88; p->roll[1] = 74; p->el[1] = 0; p->hip[0] = 32; p->kn[0] = 30; p->hip[1] = -20; p->pz = 0.25f; p->twist = 24; p->sh[0] = 40; }
static void p_taunt(Pose *p) { memset(p, 0, sizeof *p); p->head = -18; p->torso = -6; p->sh[0] = p->sh[1] = 170; p->roll[0] = p->roll[1] = 24; p->el[0] = p->el[1] = 10; p->hroll[0] = p->hroll[1] = 10; }
static void p_lying(Pose *p) { memset(p, 0, sizeof *p); p->body = -90; p->py = -0.92f; p->head = 10; p->sh[0] = 20; p->sh[1] = 35; p->roll[0] = 55; p->roll[1] = 45; p->el[0] = 20; p->el[1] = 10; p->hip[0] = 5; p->hip[1] = 10; p->hroll[0] = 14; p->hroll[1] = 10; p->kn[0] = 10; p->kn[1] = 24; }
static void p_sit(Pose *p) { memset(p, 0, sizeof *p); p->py = -0.90f; p->torso = 10; p->sh[0] = p->sh[1] = 10; p->roll[0] = p->roll[1] = 30; p->el[0] = p->el[1] = 20; p->hip[0] = 88; p->hip[1] = 80; p->kn[0] = 10; p->kn[1] = 30; }
static void p_kneel(Pose *p) { memset(p, 0, sizeof *p); p->py = -0.46f; p->torso = 18; p->head = -10; p->sh[0] = 30; p->sh[1] = 20; p->roll[0] = p->roll[1] = 20; p->el[0] = p->el[1] = 40; p->hip[0] = 90; p->hip[1] = -15; p->kn[0] = 90; p->kn[1] = 105; }
static void p_groggy(Pose *p, float t)
{
    memset(p, 0, sizeof *p); p->torso = 30 + 6 * sinf(t * 0.2f); p->head = -26; p->py = -0.14f; p->sh[0] = 14; p->sh[1] = 24; p->roll[0] = p->roll[1] = 26; p->el[0] = p->el[1] = 30;
    p->hip[0] = 26; p->hip[1] = 10; p->kn[0] = 42; p->kn[1] = 36; p->bank = 4 * sinf(t * 0.13f); p->twist = 6 * sinf(t * 0.17f);
}
static void p_dropkick(Pose *p) { memset(p, 0, sizeof *p); p->torso = -18; p->head = 14; p->sh[0] = 30; p->sh[1] = 20; p->roll[0] = p->roll[1] = 55; p->el[0] = p->el[1] = 25; p->hip[0] = 84; p->hip[1] = 92; p->kn[0] = 10; p->kn[1] = 6; }
static void p_cover(Pose *p) { memset(p, 0, sizeof *p); p->body = 84; p->py = -0.70f; p->head = -30; p->sh[0] = p->sh[1] = 85; p->roll[0] = p->roll[1] = 35; p->el[0] = p->el[1] = 25; p->hip[0] = p->hip[1] = -8; p->kn[0] = p->kn[1] = 25; p->hroll[0] = p->hroll[1] = 14; }
static void p_lock(Pose *p) { stance(p); p->torso = 24; p->head = 4; p->sh[0] = p->sh[1] = 78; p->roll[0] = p->roll[1] = 8; p->el[0] = p->el[1] = 62; p->py = -0.08f; }
static void p_whip(Pose *p) { stance(p); p->torso = -14; p->twist = -30; p->sh[1] = 100; p->roll[1] = 10; p->el[1] = 20; p->sh[0] = 40; p->hip[0] = -20; p->kn[0] = 40; p->hip[1] = 30; p->py = -0.1f; }

typedef struct { float x, y, z, vx, vy, vz; int life; u8 g; } Pt;
static Pt pts[48];
static void burst(float x, float y, float z, int n, float sp, float up, int plaster)
{
    for (int i = 0; i < n; i++) for (int k = 0; k < 48; k++) if (pts[k].life <= 0) {
        float a = i * 2.399f + k, r = sp * (0.4f + (i % 5) * 0.15f);
        pts[k] = (Pt){ x, y, z, cosf(a) * r, up * (0.5f + (i % 4) * 0.3f), sinf(a) * r, 50 + (i % 5) * 10, (u8)(plaster ? 190 + (i % 3) * 20 : 150 + (i % 4) * 18) }; break; }
}
static void parts(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(9)); glBindTexture(0, 0);
    for (int k = 0; k < 48; k++) if (pts[k].life > 0) {
        Pt *q = &pts[k]; q->life--; q->vy -= 0.01f; q->x += q->vx * 0.02f; q->y += q->vy * 0.02f * 1.0f; q->z += q->vz * 0.02f;
        float fl = MAT_Y + 0.03f; if (q->y < fl) { q->y = fl; q->vy = -q->vy * 0.3f; q->vx *= 0.7f; q->vz *= 0.7f; }
        float s = 0.03f + (k % 3) * 0.025f;
        box(q->x - s, q->y, q->z - s, q->x + s, q->y + s * 1.4f, q->z + s, q->g, q->g - 6, q->g - 14);
    }
}
static float cam_ex, cam_ey, cam_ez, cam_tx, cam_ty, cam_tz;
static void cam_look(float ex, float ey, float ez, float tx, float ty, float tz, float ease)
{
    cam_ex += (ex - cam_ex) * ease; cam_ey += (ey - cam_ey) * ease; cam_ez += (ez - cam_ez) * ease;
    cam_tx += (tx - cam_tx) * ease; cam_ty += (ty - cam_ty) * ease; cam_tz += (tz - cam_tz) * ease;
    float j = cam_shake * 0.16f, a = frame * 2.1f;                   // hard hits shake the camera
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt((cam_ex + sinf(a) * j) * SC, (cam_ey + cosf(a * 1.7f) * j) * SC, (cam_ez + sinf(a * 0.7f) * j) * SC, (cam_tx + sinf(a * 1.3f) * j * 0.4f) * SC, cam_ty * SC, cam_tz * SC, 0, 1, 0);
}
static float smooth(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
// ballistic body: advances height, position and tumble; returns 1 on each touchdown. The tumble is timed so he lands flat on his back.
static int fly_step(Act *a, float dt)
{
    a->vy -= 9.8f * dt; a->y += a->vy * dt; a->x += a->vx * dt; a->z += a->vz * dt; a->ang += a->spin * dt;
    if (a->y <= -0.92f && a->vy < 0) { a->y = -0.92f; return 1; }
    return 0;
}
static void launch(Act *a, float vx, float vy, float vz, float turns_deg)
{
    a->fly = 1; a->y = 0; a->vx = vx; a->vy = vy; a->vz = vz; a->ang = 0;
    float T = (vy + sqrtf(vy * vy + 2 * 9.8f * 0.92f)) / 9.8f; a->spin = turns_deg / T;
    motion_fall(&a->mo, 0, 0); a->mo.fallspd = 0;                    // limbs go slack and flail
    for (int i = 6; i < 18; i++) a->mo.v[i] += ((i * 37) % 11 - 5) * 70.0f;
}
// 1 = skipped. Stages: 0 sprint + clothesline, 1 aftermath and Python rises, 2 lock-up, 3 whip, 4 rope rebound, 5 dropkick run-up,
// 6 dropkick and launch, 7 Python in orbit while Steve recovers, 8 crash and cover, 9 the count.
static int action(u16 *sub)
{
    Act S, P; act_init(&S, cast_look(C_STEVE), 2, -2.4f, 0.1f, 90); act_init(&P, cast_look(C_PYTHON), 3, 0.9f, -0.1f, 90);
    memset(pts, 0, sizeof pts);
    int st = 0, ts = 0, swapped = 0, bnc = 0, hold = 0, ds = 0, tl = 0; float vS = 0, x0 = 0;
    cam_ex = -1.2f; cam_ey = MAT_Y + 1.1f; cam_ez = 4.8f; cam_tx = -0.5f; cam_ty = MAT_Y + 1.0f; cam_tz = 0;
    for (int t = 0; t < 1400; t++) {
        int tt = t - ts, rep = 1, td = 0;
        // ---------------- scripting
        if (st == 0) {                                                    // Python taunts the crowd, Steve sprints in from behind and clotheslines him
            if (t < 40) { p_taunt(&P.tg); P.cls = MC_TAUNT; } else { stance(&P.tg); P.cls = MC_DODGE; P.yaw = 90 - 180 * smooth((t - 40) / 24.0f); }
            if (t < 16) { stance(&S.tg); S.cls = MC_IDLE; }
            else if (t < 66) { float u = (t - 16) / 50.0f; S.x = -2.4f + 2.55f * u * u; p_run(&S.tg, t * 0.62f, 10 + 16 * u); S.cls = MC_RUN; vS = 5.0f * u; if (t >= 58) { p_lariat(&S.tg); S.cls = MC_STRIKE; } }
            else {
                if (t == 66) { sfx(SFX_HIT); sfx(SFX_CROWD); cam_shake = 1.0f; hold = 10; burst(P.x, MAT_Y + 1.2f, P.z, 8, 1.0f, 1.2f, 0); launch(&P, 0.8f, 3.6f, 0.15f, -450.0f); P.cls = MC_FALL; bnc = 0; }
                S.x += vS * 0.017f; vS *= 0.93f; if (t == 92) { p_taunt(&S.tg); S.cls = MC_TAUNT; sfx(SFX_CROWD); }
            }
        }
        if (P.fly) {                                                      // Python tumbling, landing, bouncing, skidding
            td = fly_step(&P, 1.0f / 60.0f);
            if (td) {
                bnc++; sfx(SFX_SLAM); cam_shake = 1.0f; hold = hold > 5 ? hold : 5; burst(P.x, MAT_Y + 0.05f, P.z, 14, 1.6f, 1.5f, 0); tl = t;
                for (int i = 6; i < 18; i++) P.mo.v[i] += ((i * 53) % 13 - 6) * 60.0f;
                if (P.vy < -2.0f && bnc < 3) { P.vy = -P.vy * 0.32f; P.vx *= 0.5f; P.ang = P.ang < -440 ? -450 : P.ang; P.spin = 0; }
                else { P.fly = 0; P.mo.cur[3] = -90; P.mo.cur[1] = -0.92f; P.mo.v[3] = P.mo.v[1] = 0; p_lying(&P.tg); P.cls = MC_GETUP; if (st == 0) { st = 1; ts = t; } else if (st == 7) { st = 8; ts = t; } }
            }
            if (!P.fly || P.y < -0.5f) { P.x += P.vx * 0.0f; }
        }
        if (st == 1) {                                                    // he rises, one limb at a time; Steve soaks up the crowd then walks over
            float u = (tt - 14) / 56.0f; Pose a, b;
            if (tt >= 14) { if (u < 0.3f) { p_lying(&a); p_sit(&b); pose_lerp(&P.tg, &a, &b, u / 0.3f); } else if (u < 0.6f) { p_sit(&a); p_kneel(&b); pose_lerp(&P.tg, &a, &b, (u - 0.3f) / 0.3f); } else { p_kneel(&a); p_groggy(&b, t); pose_lerp(&P.tg, &a, &b, (u - 0.6f) / 0.4f); } P.cls = MC_GETUP; P.yaw = -90; }
            if (tt >= 20) { float w = smooth((tt - 20) / 56.0f); if (tt == 20) x0 = S.x; S.x = x0 + (P.x - 0.85f - x0) * w; stance(&S.tg); S.cls = MC_DODGE; }
            if (tt >= 76) { st = 2; ts = t; }
        } else if (st == 2) {                                             // collar-and-elbow tie-up
            p_lock(&S.tg); S.cls = MC_GRAPPLE; p_lock(&P.tg); P.cls = MC_GRAPPLE; P.yaw = -90; S.yaw = 90;
            if (tt == 0) sfx(SFX_COUNT);
            if (tt >= 26) { st = 3; ts = t; x0 = P.x; sfx(SFX_UI); }
        } else if (st == 3) {                                             // the whip: Python sprints for the far ropes
            float u = tt / 42.0f; p_whip(&S.tg); S.cls = MC_THROW; P.x = x0 + (-2.85f - x0) * smooth(u); p_run(&P.tg, t * 0.6f, 24); P.cls = MC_RUN; P.yaw = -90;
            if (tt >= 42) { st = 4; ts = t; x0 = P.x; sfx(SFX_HIT); cam_shake = 0.8f; hold = 6; motion_hit_dir(&P.mo, 1.0f, -1, 0, P.yaw); burst(P.x, MAT_Y + 1.0f, P.z, 6, 1.0f, 1.0f, 0); stance(&S.tg); S.cls = MC_DODGE; }
        } else if (st == 4) {                                             // he rebounds off the ropes, dazed and staggering back across the ring
            float u = tt / 50.0f; P.x = x0 + (-0.55f - x0) * smooth(u); P.yaw = 90; p_groggy(&P.tg, t * 1.4f); P.cls = MC_STRIKE; P.tg.torso = -12; P.tg.head = -20;
            S.yaw = -90; S.x += (0.35f - S.x) * 0.05f; stance(&S.tg); S.cls = MC_DODGE;
            if (tt >= 30) { p_run(&S.tg, t * 0.7f, 22); S.cls = MC_RUN; S.x -= 0.03f; }
            if (tt >= 42) { st = 5; ts = t; }
        } else if (st == 5) {                                             // Steve leaves his feet
            S.fly = 1; S.y = -0.05f; S.vy = 2.1f; S.vx = -5.4f; S.vz = 0; S.ang = 0; S.spin = 0; p_dropkick(&S.tg); S.cls = MC_AERIAL; sfx(SFX_UI); st = 6; ts = t; ds = 0;
        } else if (st == 6) {                                             // boots to the chest
            S.vy -= 9.8f / 60.0f; S.y += S.vy / 60.0f; S.x += S.vx / 60.0f; S.ang -= 12.0f; if (S.ang < -78) S.ang = -78;
            if (S.x - P.x < 0.72f || tt > 20) {
                sfx(SFX_SLAM); sfx(SFX_HIT); sfx(SFX_CROWD); cam_shake = 1.0f; hold = 14; burst(P.x, MAT_Y + 1.1f, P.z, 12, 1.3f, 1.6f, 0);
                launch(&P, -0.25f, 11.0f, 0.0f, -810.0f); P.cls = MC_FALL; bnc = 0; S.vx *= 0.15f; S.vy = 0.5f; st = 7; ts = t; ds = 0;
            }
        } else if (st == 7 || st == 8) {                                  // Steve drops flat on his back, gets up, stares at the hole in the ceiling
            if (ds == 0) {
                S.vy -= 9.8f / 60.0f; S.y += S.vy / 60.0f; S.x += S.vx / 60.0f; S.vx *= 0.97f; S.ang = -78 - 12 * smooth((-0.2f - S.y) * 2);
                if (S.y <= -0.92f) { S.y = -0.92f; S.ang = -90; S.fly = 0; S.mo.cur[3] = -90; S.mo.cur[1] = -0.92f; p_lying(&S.tg); S.cls = MC_GETUP; ds = 1; sfx(SFX_SLAM); cam_shake = 0.6f; burst(S.x, MAT_Y + 0.05f, S.z, 8, 1.0f, 1.0f, 0); x0 = (float)t; }
            } else if (ds == 1) {
                int u = t - (int)x0; Pose a, b;
                if (u < 30) { p_lying(&a); p_sit(&b); pose_lerp(&S.tg, &a, &b, u / 30.0f); }
                else if (u < 70) { p_sit(&a); stance(&b); pose_lerp(&S.tg, &a, &b, (u - 30) / 40.0f); S.cls = MC_GETUP; }
                else { stance(&S.tg); S.tg.head = -40; S.tg.sh[0] = S.tg.sh[1] = 20; S.cls = MC_TAUNT; S.yaw = 90; S.x += (0.4f - S.x) * 0.03f; }
            }
            if (st == 8 && !swapped) { swapped = 1; }
        }
        if (st == 8 && ds != 9) {                                         // Python has landed: Steve dives in for the cover
            if (tt > 26 && ds != 5) { ds = 5; S.fly = 1; S.y = -0.1f; S.vy = 2.8f; S.vx = (P.x + 0.55f - S.x) / 0.62f; S.vz = (0.35f - S.z) / 0.62f; S.ang = 0; S.spin = 84.0f / 0.62f; S.yaw = 90; p_cover(&S.tg); S.cls = MC_AERIAL; }
            if (ds == 5 && fly_step(&S, 1.0f / 60.0f)) { ds = 9; sfx(SFX_SLAM); cam_shake = 0.8f; S.fly = 0; S.mo.cur[3] = 84; S.mo.cur[1] = -0.70f; S.mo.v[3] = S.mo.v[1] = 0; p_cover(&S.tg); S.cls = MC_PIN; burst(S.x, MAT_Y + 0.05f, S.z, 10, 1.2f, 1.2f, 0); st = 9; ts = t; }
        }
        // ---------------- cameras
        float mx = (S.x + P.x) * 0.5f;
        if (!swapped) {
            if (st == 0 && t < 60) cam_look(-1.2f + t * 0.012f, MAT_Y + 1.1f, 4.6f - t * 0.01f, mx, MAT_Y + 1.0f, 0, 0.1f);
            else if (st == 0) cam_look(0.2f, MAT_Y + 1.7f, 4.9f, fminf(P.x, 1.6f), MAT_Y + 0.8f + fmaxf(P.y, 0) * 0.5f, 0, 0.09f);
            else if (st <= 5) cam_look(-0.5f + mx * 0.3f, MAT_Y + 1.9f, 5.4f, mx, MAT_Y + 1.0f, 0, 0.05f);
            else if (st == 6) cam_look(0.9f, MAT_Y + 1.7f, 4.8f, (S.x + P.x) * 0.5f, MAT_Y + 1.0f, 0, 0.08f);
            else { float ty = P.y > 0 ? (P.y < 3.6f ? P.y : 3.6f) : 0; cam_look(0.2f, MAT_Y + 1.8f, 6.2f, P.x * 0.4f, MAT_Y + 1.0f + ty * 0.6f, 0, 0.06f); }
            if (st == 7 && P.fly && P.vy < 0 && P.y < 4.6f && P.y > 1.0f) {   // through the gap: the 3D moves to the bottom screen as he comes crashing back down
                swapped = 1; lcdSwap(); sfx(SFX_CROWD);
                for (int y = 0; y < 192; y++) fill_rect(sub, 0, y, 256, y + 1, RGB15(1, 1, 3));
                for (int i = 0; i < 26; i++) { int x = i * 10, h = 150 + ((i * 37) % 40); fill_rect(sub, x, h, x + 10, 192, RGB15(9, 9, 11)); fill_rect(sub, x + 2, h - 6, x + 6, h, RGB15(9, 9, 11)); }
                draw_text_c(sub, font_ui_bin, 128, 64, "INTERNATIONAL CHAMPIONS WRESTLING", RGB15(31, 31, 31));
                draw_text_c(sub, font_big_bin, 128, 84, "INDIE PROMOTION", RGB15(31, 24, 6));
                cam_ex = 2.6f; cam_ey = MAT_Y + 2.8f; cam_ez = 3.9f; cam_tx = 0; cam_ty = MAT_Y + 1.4f; cam_tz = 0;
            }
        } else {
            cam_look(2.6f, MAT_Y + (st >= 8 ? 2.4f : 2.8f), 3.9f, P.x * 0.5f, MAT_Y + (st >= 8 ? 0.5f : 1.5f), 0, 0.12f);
            if (P.fly && P.y > 1.0f && !(t & 3)) burst(P.x, MAT_Y + 3.6f, P.z, 1, 0.4f, 0.0f, 1);                 // plaster raining off the hole
        }
        // ---------------- draw (slow motion on the big hits: each simulated frame is shown three times)
        if (hold > 0) { rep = 3; hold--; }
        for (int r = 0; r < rep; r++) {
            frame++;
            if (skip()) { if (swapped) lcdSwap(); return 1; }
            draw_scene(); lights_on();
            act_draw(&S); act_draw(&P);
            parts();
            glFlush(0); swiWaitForVBlank();
            if (st == 9 && r == 0) for (int c = 0; c < 3; c++) if (tt == 30 + c * 44) {                              // the count, on the top screen
                fill_rect(sub, 96, 110, 160, 146, RGB15(1, 1, 3)); char s2[2] = { '1' + c, 0 }; draw_text_c(sub, font_big_bin, 128, 118, s2, RGB15(31, 31, 31)); sfx(SFX_COUNT); }
        }
        if (st == 9 && tt > 30 + 2 * 44 + 44) break;
    }
    if (swapped) lcdSwap();
    (void)tl;
    return 0;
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
    bgm_start(4);
    action(sub);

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
