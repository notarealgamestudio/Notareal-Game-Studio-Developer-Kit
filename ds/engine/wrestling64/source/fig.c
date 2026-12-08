/* Jointed wrestlers: skeleton, move clips, held-opponent choreography and the prism body builder. See fig.h. */
#include <math.h>
#include <string.h>
#include "fig.h"

#define PI 3.14159265f
#define D2R 0.01745329f
typedef struct { float m[9]; } M3;
static inline __attribute__((always_inline)) M3 m_rx(float a) { float c = cosf(a), s = sinf(a); return (M3){ { 1, 0, 0, 0, c, -s, 0, s, c } }; }   /* + leans +y toward +z */
static inline __attribute__((always_inline)) M3 m_ry(float a) { float c = cosf(a), s = sinf(a); return (M3){ { c, 0, s, 0, 1, 0, -s, 0, c } }; }
static inline __attribute__((always_inline)) M3 m_rz(float a) { float c = cosf(a), s = sinf(a); return (M3){ { c, -s, 0, s, c, 0, 0, 0, 1 } }; }
static inline __attribute__((always_inline)) M3 m_mul(M3 a, M3 b) { M3 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i * 3 + j] = a.m[i * 3] * b.m[j] + a.m[i * 3 + 1] * b.m[3 + j] + a.m[i * 3 + 2] * b.m[6 + j]; return r; }
static inline __attribute__((always_inline)) FV m_app(M3 a, FV v) { return (FV){ a.m[0] * v.x + a.m[1] * v.y + a.m[2] * v.z, a.m[3] * v.x + a.m[4] * v.y + a.m[5] * v.z, a.m[6] * v.x + a.m[7] * v.y + a.m[8] * v.z }; }
static inline __attribute__((always_inline)) FV v_add(FV a, FV b) { return (FV){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline __attribute__((always_inline)) FV v_sub(FV a, FV b) { return (FV){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline __attribute__((always_inline)) FV v_mul(FV a, float k) { return (FV){ a.x * k, a.y * k, a.z * k }; }
static inline __attribute__((always_inline)) float v_dot(FV a, FV b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline __attribute__((always_inline)) FV v_cross(FV a, FV b) { return (FV){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline __attribute__((always_inline)) FV v_norm(FV a) { float l = sqrtf(v_dot(a, a)); return l < 1e-6f ? (FV){ 0, 1, 0 } : v_mul(a, 1 / l); }

static float sm(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
static void blend(float *o, const float *a, const float *b, float t, int n) { for (int i = 0; i < n; i++) o[i] = a[i] + (b[i] - a[i]) * t; }
#define NP ((int)(sizeof(FigPose) / sizeof(float)))
#define NR ((int)(sizeof(FigRel) / sizeof(float)))
static void pose_blend(FigPose *o, const FigPose *a, const FigPose *b, float t) { blend((float *)o, (const float *)a, (const float *)b, t, NP); }

/* A person on guard: fists up, knees soft. Every clip is written as a change from this. */
#define G .lean = 8, .sh = { 38, 38 }, .roll = { 16, 16 }, .el = { 98, 98 }, .hip = { 14, -10 }, .knee = { 18, 12 }, .spread = 16
static const FigPose GUARD = { G };

/* ---------------------------------------------------------------- the move families */
enum { A_JAB, A_CHOP, A_BOOT, A_DROP, A_CLOTH, A_SPEAR, A_SUPLEX, A_SLAM, A_DDT, A_PBOMB, A_PILE, A_BSUP, A_NECK,
       A_ELBOW, A_LEGD, A_STOMP, A_SPLASH, A_MOON, A_STUN, A_SLEEP, A_WHIP, A_WIZ, A_COUNT };
static const unsigned char ARCH_OF[WR_MOVE_TOTAL] = { A_JAB, A_CHOP, A_BOOT, A_DROP, A_CLOTH, A_SPEAR, A_SUPLEX, A_SLAM, A_DDT, A_PBOMB,
    A_PILE, A_BSUP, A_NECK, A_ELBOW, A_LEGD, A_STOMP, A_SPLASH, A_MOON, A_STUN, A_PILE, A_PBOMB, A_SLEEP, A_WHIP, A_WIZ,
    /* engine-only weak grapples: headlock takedown, arm wrench, snap mare, hip toss, knee lift, headbutt, elbow smash, leg lock */
    A_SLAM, A_WHIP, A_SLAM, A_SLAM, A_JAB, A_JAB, A_CHOP, A_SLEEP };
int fig_archetype(int mv) { return mv >= 0 && mv < WR_MOVE_TOTAL ? ARCH_OF[mv] : 0; }
int fig_archetype_count(void) { return A_COUNT; }

typedef struct { FigPose a[3]; FigPose d[3]; FigRel r[3]; int pair; } Arch;
/* a[] are the attacker at mid wind-up, at the moment of contact (end of start-up) and at the end of the active frames;
 * d[] and r[] are the held opponent at the same three moments (grapples only). */
static const Arch ARCH[A_COUNT] = {
 [A_JAB] = { .a = { { G, .twist = 16, .sh = { 30, 38 }, .el = { 135, 98 }, .lean = 4 },
                    { G, .twist = -24, .sh = { 88, 38 }, .roll = { 4, 16 }, .el = { 6, 98 }, .lean = 15, .hip = { 26, -18 }, .knee = { 28, 12 } },
                    { G, .twist = -22, .sh = { 84, 38 }, .el = { 14, 98 }, .lean = 14, .hip = { 24, -16 }, .knee = { 26, 12 } } } },
 [A_CHOP] = { .a = { { G, .twist = 30, .sh = { 135, 38 }, .roll = { 75, 16 }, .el = { 40, 98 }, .lean = 4 },
                     { G, .twist = -32, .sh = { 78, 38 }, .roll = { -10, 16 }, .el = { 8, 98 }, .lean = 14, .hip = { 22, -14 } },
                     { G, .twist = -30, .sh = { 70, 38 }, .roll = { -16, 16 }, .el = { 10, 98 }, .lean = 12 } } },
 [A_BOOT] = { .a = { { G, .lean = -8, .hip = { 62, -6 }, .knee = { 105, 14 }, .sh = { 50, 50 }, .roll = { 40, 40 } },
                     { G, .lean = -20, .hip = { 88, -8 }, .knee = { 4, 18 }, .sh = { 70, 70 }, .roll = { 52, 52 }, .el = { 20, 20 } },
                     { G, .lean = -16, .hip = { 82, -8 }, .knee = { 8, 18 }, .sh = { 66, 66 }, .roll = { 50, 50 } } } },
 [A_DROP] = { .a = { { G, .lean = 26, .ry = 0.1f, .knee = { 55, 55 }, .sh = { 20, 20 }, .roll = { 50, 50 } },
                     { G, .lean = 0, .flip = -72, .ry = 0.8f, .hip = { 92, 84 }, .knee = { 6, 8 }, .sh = { 25, 25 }, .roll = { 60, 60 }, .el = { 10, 10 }, .spread = 8 },
                     { G, .flip = -40, .ry = 0.35f, .hip = { 70, 66 }, .knee = { 20, 24 }, .sh = { 30, 30 }, .roll = { 60, 60 } } } },
 [A_CLOTH] = { .a = { { G, .lean = 14, .sh = { 45, 40 }, .roll = { 30, 16 }, .hip = { 30, -26 }, .knee = { 40, 10 } },
                      { G, .lean = 24, .sh = { 92, 40 }, .roll = { 86, 16 }, .el = { 4, 98 }, .hip = { 44, -36 }, .knee = { 30, 12 } },
                      { G, .lean = 30, .sh = { 92, 60 }, .roll = { 88, 30 }, .el = { 4, 90 }, .hip = { 40, -34 } } } },
 [A_SPEAR] = { .a = { { G, .lean = 34, .sh = { 20, 20 }, .roll = { 14, 14 }, .hip = { 42, -26 }, .knee = { 38, 12 } },
                      { G, .lean = 64, .sh = { 12, 12 }, .el = { 40, 40 }, .hip = { 54, -32 }, .knee = { 20, 10 }, .roll = { 8, 8 } },
                      { G, .lean = 72, .sh = { 12, 12 }, .el = { 50, 50 }, .hip = { 58, -34 } } } },
 [A_SUPLEX] = { .pair = 1,
    .a = { { G, .lean = 24, .sh = { 60, 60 }, .roll = { 8, 8 }, .el = { 110, 110 }, .hip = { 24, -8 }, .knee = { 40, 30 } },
           { G, .lean = -8, .sh = { 150, 150 }, .roll = { 6, 6 }, .el = { 60, 60 }, .hip = { 6, 2 }, .knee = { 10, 8 } },
           { G, .lean = -20, .flip = -26, .sh = { 120, 120 }, .el = { 70, 70 }, .hip = { 16, 0 }, .knee = { 26, 30 }, .ry = 0.0f } },
    .d = { { .lean = 38, .head = 20, .sh = { 20, 20 }, .roll = { 28, 28 }, .el = { 50, 50 }, .knee = { 18, 18 } },
           { .lean = 6, .head = 10, .sh = { 150, 150 }, .roll = { 30, 30 }, .el = { 50, 50 }, .hip = { 10, 6 }, .knee = { 40, 30 } },
           { .sh = { 60, 70 }, .roll = { 50, 50 }, .el = { 20, 20 }, .hip = { 10, -6 }, .knee = { 14, 14 } } },
    .r = { { 1, 0.1f, 0, 0.55f, 0, 0, 0 }, { 1, 0.1f, 1.2f, 0.3f, 0, 150, 0 }, { 0, 0, 0, 0, 0, 270, 0 } } },
 [A_SLAM] = { .pair = 1,
    .a = { { G, .lean = 12, .sh = { 70, 70 }, .roll = { 10, 10 }, .el = { 90, 90 }, .knee = { 30, 26 } },
           { G, .lean = -6, .sh = { 170, 170 }, .roll = { 10, 10 }, .el = { 20, 20 }, .knee = { 12, 10 }, .hip = { 4, 2 } },
           { G, .lean = 34, .sh = { 70, 70 }, .el = { 70, 70 }, .knee = { 30, 26 }, .hip = { 30, -4 } } },
    .d = { { .lean = 30, .sh = { 40, 40 }, .roll = { 20, 20 }, .el = { 60, 60 }, .knee = { 16, 16 } },
           { .sh = { 100, 100 }, .roll = { 40, 40 }, .el = { 20, 20 }, .hip = { 70, 60 }, .knee = { 10, 10 } },
           { .sh = { 40, 50 }, .roll = { 50, 50 }, .el = { 10, 10 }, .knee = { 6, 6 } } },
    .r = { { 1, 0.0f, 0.1f, 0.45f, 0, -40, 0 }, { 1, 0.0f, 2.1f, 0.15f, 0, -90, 0 }, { 0, 0, 0, 0, 0, -88, 0 } } },
 [A_DDT] = { .pair = 1,
    .a = { { G, .lean = 30, .sh = { 70, 70 }, .roll = { 8, 8 }, .el = { 110, 110 }, .knee = { 40, 30 } },
           { G, .lean = 40, .sh = { 76, 80 }, .el = { 100, 100 }, .knee = { 48, 36 } },
           { G, .lean = 16, .flip = -10, .sh = { 40, 40 }, .el = { 70, 70 }, .knee = { 60, 40 }, .hip = { 40, -10 } } },
    .d = { { .lean = 60, .head = 20, .sh = { 20, 30 }, .el = { 40, 40 }, .knee = { 20, 20 } },
           { .lean = 70, .head = 25, .sh = { 10, 20 }, .el = { 30, 30 }, .knee = { 24, 24 } },
           { .lean = 6, .sh = { -10, -10 }, .roll = { 30, 30 }, .knee = { 6, 6 } } },
    .r = { { 1, 0, 0, 0.5f, 0, 0, 0 }, { 1, 0, 0, 0.5f, 0, 0, 0 }, { 0, 0, 0, 0, 0, 88, 0 } } },
 [A_PBOMB] = { .pair = 1,
    .a = { { G, .lean = 34, .sh = { 40, 40 }, .roll = { 8, 8 }, .el = { 90, 90 }, .knee = { 70, 60 }, .hip = { 52, 24 } },
           { G, .lean = -4, .sh = { 150, 150 }, .roll = { 6, 6 }, .el = { 20, 20 }, .knee = { 12, 10 } },
           { G, .lean = 44, .sh = { 40, 40 }, .el = { 70, 70 }, .knee = { 60, 50 }, .hip = { 56, 30 } } },
    .d = { { .lean = 40, .head = 20, .sh = { 40, 40 }, .el = { 70, 70 }, .knee = { 20, 20 } },
           { .lean = 0, .sh = { 60, 60 }, .roll = { 60, 60 }, .el = { 30, 30 }, .hip = { 100, 90 }, .knee = { 20, 18 } },
           { .sh = { 50, 50 }, .roll = { 60, 60 }, .el = { 10, 10 }, .hip = { 10, 6 }, .knee = { 6, 6 } } },
    .r = { { 1, 0, 0.1f, 0.5f, 0, 20, 0 }, { 1, 0.2f, 2.2f, 0.15f, 0, -80, 0 }, { 0, 0, 0, 0, 0, -88, 0 } } },
 [A_PILE] = { .pair = 1,
    .a = { { G, .lean = 38, .sh = { 60, 60 }, .el = { 100, 100 }, .knee = { 50, 44 }, .hip = { 30, 0 } },
           { G, .lean = 26, .sh = { 70, 70 }, .el = { 90, 90 }, .knee = { 30, 26 } },
           { G, .lean = 52, .sh = { 60, 60 }, .el = { 90, 90 }, .knee = { 70, 60 }, .hip = { 56, 20 } } },
    .d = { { .lean = 60, .head = 20, .sh = { 20, 20 }, .el = { 40, 40 }, .knee = { 20, 20 } },
           { .sh = { 30, 30 }, .roll = { 20, 20 }, .hip = { 10, 10 }, .knee = { 6, 6 } },
           { .sh = { 40, 40 }, .roll = { 40, 40 }, .hip = { 10, 6 } } },
    .r = { { 1, 0, 0.0f, 0.45f, 0, 40, 0 }, { 1, 0, 1.7f, 0.25f, 0, 180, 0 }, { 0, 0, 0, 0, 0, -88, 0 } } },
 [A_BSUP] = { .pair = 1,
    .a = { { G, .lean = 20, .sh = { 70, 70 }, .el = { 110, 110 }, .knee = { 40, 30 } },
           { G, .lean = -10, .sh = { 140, 140 }, .el = { 60, 60 }, .knee = { 14, 10 } },
           { G, .lean = -34, .flip = -24, .sh = { 100, 100 }, .el = { 70, 70 }, .knee = { 24, 24 } } },
    .d = { { .lean = 4, .sh = { 40, 40 }, .roll = { 30, 30 }, .el = { 30, 30 } },
           { .sh = { 140, 140 }, .roll = { 30, 30 }, .hip = { 20, 10 }, .knee = { 30, 20 } },
           { .sh = { 60, 70 }, .roll = { 50, 50 }, .knee = { 10, 10 } } },
    .r = { { 1, 0, 0, 0.5f, 180, 0, 0 }, { 1, 0, 1.3f, 0.3f, 180, -140, 0 }, { 0, 0, 0, 0, 0, -88, 0 } } },
 [A_NECK] = { .pair = 1,
    .a = { { G, .lean = 20, .sh = { 70, 70 }, .el = { 110, 110 }, .knee = { 30, 24 } },
           { G, .lean = 6, .sh = { 120, 100 }, .el = { 60, 80 }, .knee = { 18, 14 } },
           { G, .lean = 8, .sh = { 70, 70 }, .el = { 80, 80 }, .knee = { 30, 26 } } },
    .d = { { .lean = 30, .head = 20, .sh = { 20, 20 }, .el = { 60, 60 } },
           { .lean = -20, .head = 30, .sh = { 100, 70 }, .roll = { 60, 60 }, .hip = { 30, 20 }, .knee = { 30, 30 } },
           { .sh = { 40, 40 }, .roll = { 50, 50 } } },
    .r = { { 1, 0, 0, 0.5f, 0, 0, 0 }, { 1, 0, 0.9f, 0.4f, 0, -70, 0 }, { 0, 0, 0, 0, 0, -88, 0 } } },
 [A_ELBOW] = { .a = { { G, .lean = 4, .ry = 0.35f, .sh = { 170, 40 }, .el = { 120, 98 }, .knee = { 40, 36 } },
                      { G, .lean = 62, .ry = 0.2f, .sh = { 70, 60 }, .el = { 150, 98 }, .knee = { 70, 50 }, .hip = { 50, 20 } },
                      { G, .lean = 72, .ry = 0.0f, .sh = { 60, 60 }, .el = { 140, 98 }, .knee = { 80, 60 }, .hip = { 56, 24 } } } },
 [A_LEGD] = { .a = { { G, .lean = -8, .ry = 0.45f, .sh = { 100, 100 }, .roll = { 50, 50 }, .hip = { 40, 10 }, .knee = { 40, 40 } },
                     { G, .lean = -30, .flip = -40, .ry = 0.45f, .sh = { 70, 70 }, .roll = { 60, 60 }, .hip = { 70, 20 }, .knee = { 4, 40 } },
                     { G, .lean = -34, .flip = -60, .ry = 0.1f, .sh = { 40, 40 }, .roll = { 60, 60 }, .hip = { 70, 20 }, .knee = { 4, 30 } } } },
 [A_STOMP] = { .a = { { G, .lean = -4, .hip = { 74, -8 }, .knee = { 86, 14 }, .sh = { 50, 50 }, .roll = { 40, 40 } },
                      { G, .lean = 12, .hip = { 38, -8 }, .knee = { 10, 24 }, .sh = { 30, 30 }, .roll = { 30, 30 } },
                      { G, .lean = 12, .hip = { 30, -8 }, .knee = { 12, 24 } } } },
 [A_SPLASH] = { .a = { { G, .lean = 20, .ry = 1.45f, .sh = { 120, 120 }, .roll = { 70, 70 }, .knee = { 40, 40 } },
                       { G, .flip = 70, .ry = 1.05f, .sh = { 170, 170 }, .roll = { 80, 80 }, .el = { 6, 6 }, .hip = { 10, 10 }, .knee = { 10, 10 }, .spread = 20 },
                       { G, .flip = 86, .ry = 0.1f, .sh = { 170, 170 }, .roll = { 70, 70 }, .el = { 8, 8 }, .hip = { 6, 6 }, .knee = { 8, 8 }, .spread = 24 } } },
 [A_MOON] = { .a = { { G, .lean = -10, .ry = 1.45f, .sh = { 150, 150 }, .roll = { 50, 50 }, .knee = { 50, 50 } },
                     { G, .flip = -200, .ry = 1.9f, .sh = { 120, 120 }, .roll = { 20, 20 }, .el = { 90, 90 }, .hip = { 100, 100 }, .knee = { 110, 110 }, .spread = 6 },
                     { G, .flip = -272, .ry = 0.1f, .sh = { 160, 160 }, .roll = { 60, 60 }, .el = { 10, 10 }, .hip = { 6, 6 }, .knee = { 10, 10 }, .spread = 20 } } },
 [A_STUN] = { .pair = 1,
    .a = { { G, .lean = 14, .sh = { 70, 90 }, .roll = { 10, 60 }, .el = { 80, 60 }, .knee = { 30, 20 } },
           { G, .lean = 6, .sh = { 100, 130 }, .roll = { 10, 20 }, .el = { 100, 20 }, .knee = { 20, 14 } },
           { G, .lean = 4, .sh = { 60, 70 }, .el = { 90, 90 } } },
    .d = { { .lean = 40, .head = 20, .sh = { 30, 30 }, .el = { 60, 60 }, .knee = { 20, 20 } },
           { .lean = -26, .head = -30, .sh = { 10, 20 }, .roll = { 30, 30 }, .knee = { 20, 20 } },
           { .lean = -10, .head = -20, .sh = { 20, 20 }, .roll = { 50, 50 }, .knee = { 10, 10 } } },
    .r = { { 1, 0, 0, 0.55f, 0, 0, 0 }, { 1, 0, 0, 0.5f, 0, -20, 0 }, { 0, 0, 0, 0, 0, -88, 0 } } },
 [A_SLEEP] = { .pair = 1,
    .a = { { G, .lean = 14, .sh = { 100, 80 }, .roll = { 10, -20 }, .el = { 120, 100 }, .knee = { 24, 20 } },
           { G, .lean = 20, .sh = { 100, 80 }, .roll = { 10, -22 }, .el = { 130, 110 }, .knee = { 36, 30 } },
           { G, .lean = 22, .sh = { 100, 80 }, .roll = { 10, -22 }, .el = { 130, 110 }, .knee = { 40, 30 } } },
    .d = { { .lean = 8, .sh = { 50, 40 }, .roll = { 30, 30 }, .el = { 60, 60 } },
           { .lean = 20, .head = 20, .sh = { 70, 50 }, .roll = { 40, 40 }, .el = { 90, 90 }, .knee = { 30, 20 } },
           { .lean = 28, .head = 30, .sh = { 60, 50 }, .roll = { 40, 40 }, .el = { 80, 80 }, .knee = { 40, 30 } } },
    .r = { { 1, 0, 0, 0.55f, 180, 0, 0 }, { 1, 0, 0, 0.55f, 180, 0, 0 }, { 1, 0, 0, 0.55f, 180, 0, 0 } } },
 [A_WHIP] = { .pair = 1,
    .a = { { G, .lean = 16, .sh = { 60, 60 }, .el = { 110, 110 }, .twist = 10 },
           { G, .lean = 8, .twist = -30, .sh = { 100, 40 }, .roll = { 20, 16 }, .el = { 40, 98 }, .hip = { 20, -10 } },
           { G, .lean = 4, .twist = -34, .sh = { 100, 40 }, .roll = { 30, 16 }, .el = { 20, 98 } } },
    .d = { { .lean = 20, .sh = { 40, 40 }, .roll = { 30, 30 }, .el = { 60, 60 } },
           { .lean = 14, .sh = { 20, 30 }, .roll = { 40, 40 }, .hip = { 30, -30 }, .knee = { 20, 40 } },
           { .lean = 10, .sh = { 20, 40 }, .roll = { 30, 40 }, .hip = { 20, -20 } } },
    .r = { { 1, 0.1f, 0, 0.5f, 0, 0, 0 }, { 1, 0.9f, 0, 0.4f, 90, 0, 0 }, { 1, 2.2f, 0, 0.2f, 90, 0, 0 } } },
 [A_WIZ] = { .a = { { G, .lean = 6, .hip = { 70, -8 }, .knee = { 96, 20 }, .sh = { 50, 50 }, .roll = { 40, 40 } },
                    { G, .lean = -4, .ry = 0.3f, .hip = { 100, 20 }, .knee = { 100, 50 }, .sh = { 40, 140 }, .roll = { 50, 30 }, .el = { 60, 50 } },
                    { G, .lean = 10, .ry = 0.1f, .hip = { 40, 4 }, .knee = { 40, 24 } } } },
};

/* ---------------------------------------------------------------- sampling */
static void sample_keys(const FigPose *k, float t, float su, float act, float dur, FigPose *o) {
    float t1 = su * 0.5f, t2 = su, t3 = su + act; if (t1 < 1) t1 = 1; if (t2 <= t1) t2 = t1 + 1; if (t3 <= t2) t3 = t2 + 1; if (dur <= t3) dur = t3 + 1;
    if (t <= t1) pose_blend(o, &GUARD, &k[0], sm(t / t1));
    else if (t <= t2) pose_blend(o, &k[0], &k[1], sm((t - t1) / (t2 - t1)));
    else if (t <= t3) pose_blend(o, &k[1], &k[2], sm((t - t2) / (t3 - t2)));
    else pose_blend(o, &k[2], &GUARD, sm((t - t3) / (dur - t3)));
}
void fig_move_pose(int arch, const WrMove *mv, int t, FigPose *out) {
    if (arch < 0 || arch >= A_COUNT || !mv) { *out = GUARD; return; }
    sample_keys(ARCH[arch].a, (float)t, mv->startup, mv->active, mv->startup + mv->active + mv->recovery, out);
}
void fig_rel_pose(int arch, const WrMove *mv, int t, FigRel *rel, FigPose *def) {
    static const FigPose STAND = { .lean = 4, .sh = { 20, 20 }, .roll = { 10, 10 }, .el = { 30, 30 } };
    static const FigRel R0 = { 0 };
    float su = mv->startup, act = mv->active, ft = (float)t;
    float t1 = su * 0.5f, t2 = su, t3 = su + act; if (t1 < 1) t1 = 1; if (t2 <= t1) t2 = t1 + 1; if (t3 <= t2) t3 = t2 + 1;
    const Arch *A = &ARCH[arch]; const FigRel *r = A->r; const FigPose *d = A->d;
    FigRel base = R0; base.w = 1; base.dz = 0.0f;
    FigRel from; FigPose pf;
    if (ft <= t1) { from = R0; pf = STAND; blend((float *)rel, (const float *)&from, (const float *)&r[0], sm(ft / t1), NR); pose_blend(def, &pf, &d[0], sm(ft / t1)); }
    else if (ft <= t2) { blend((float *)rel, (const float *)&r[0], (const float *)&r[1], sm((ft - t1) / (t2 - t1)), NR); pose_blend(def, &d[0], &d[1], sm((ft - t1) / (t2 - t1))); }
    else { float u = sm((ft - t2) / (t3 - t2)); blend((float *)rel, (const float *)&r[1], (const float *)&r[2], u, NR); pose_blend(def, &d[1], &d[2], u); }
    /* the rel blend mixes w too, which fades the pull-in toward the sim spot on landing */
}

/* ---------------------------------------------------------------- per-state poses */
static void lying(FigPose *p, int prone, float breath) {
    memset(p, 0, sizeof *p);
    p->flip = prone ? 88.0f : -88.0f;
    p->sh[0] = prone ? 150 : 30; p->sh[1] = prone ? 150 : 40; p->roll[0] = p->roll[1] = prone ? 20 : 36;
    p->el[0] = p->el[1] = prone ? 40 : 14; p->hip[0] = 4; p->hip[1] = -2; p->knee[0] = 10 + breath; p->knee[1] = 4; p->spread = 22; p->head = prone ? -40 : 6;
}
static void getup_pose(FigPose *p, int prone, float u) {
    FigPose a, b, c; lying(&a, prone, 0);
    b = GUARD; b.lean = 55; b.hip[0] = b.hip[1] = 80; b.knee[0] = b.knee[1] = 110; b.sh[0] = b.sh[1] = 60; b.el[0] = b.el[1] = 40; b.roll[0] = b.roll[1] = 30;
    c = b; c.flip = 0; c.lean = 35; c.hip[0] = 62; c.hip[1] = 40; c.knee[0] = 100; c.knee[1] = 70;
    FigPose m1 = b; m1.flip = prone ? 50.0f : -50.0f;
    if (u < 0.4f) pose_blend(p, &a, &m1, sm(u / 0.4f));
    else if (u < 0.75f) pose_blend(p, &m1, &c, sm((u - 0.4f) / 0.35f));
    else pose_blend(p, &c, &GUARD, sm((u - 0.75f) / 0.25f));
}

void fig_state(const WrMatch *m, int who, FigState *o) {
    const WrFighter *f = &m->f[who];
    memset(o, 0, sizeof *o); o->pose = GUARD;
    float fr = (float)m->frames, t = (float)f->t, br = sinf((fr + who * 17) * 0.09f);
    FigPose *p = &o->pose;
    switch (f->state) {
    case FS_IDLE: case FS_BLOCK:
        p->lean += br * 1.5f; p->sh[0] += br * 2; p->sh[1] += br * 2; p->knee[0] += br * 2; p->twist = br * 2;
        if (f->state == FS_BLOCK) { p->sh[0] = p->sh[1] = 108; p->roll[0] = p->roll[1] = 8; p->el[0] = p->el[1] = 128; p->lean = 14; p->head = 14; }
        break;
    case FS_WALK: case FS_RUN: case FS_WHIP: {
        int run = f->state != FS_WALK; float ph = fr * (run ? 0.42f : 0.26f), s = sinf(ph), c = cosf(ph), amp = run ? 52.0f : 26.0f;
        p->lean = run ? 18 : 8; p->hip[0] = amp * s; p->hip[1] = -amp * s; p->knee[0] = 14 + (run ? 70 : 30) * (c > 0 ? c : 0); p->knee[1] = 14 + (run ? 70 : 30) * (c < 0 ? -c : 0);
        p->sh[0] = 38 - (run ? 40 : 14) * s; p->sh[1] = 38 + (run ? 40 : 14) * s; p->el[0] = p->el[1] = run ? 95 : 98; p->twist = 5 * s; p->spread = 8; break; }
    case FS_STRIKE: case FS_GRAPPLE: {
        const WrMove *mv = wr_move(f->move); int a = fig_archetype(f->move);
        fig_move_pose(a, mv, f->t, p); if (mv) o->mouth = (f->t >= mv->startup - 2 && f->t < mv->startup + mv->active + 6) ? 1.0f : 0;
        if (a == A_SPLASH || a == A_MOON || a == A_DROP || a == A_SPEAR || a == A_CLOTH) o->oy = 0;
        break; }
    case FS_HELD: {
        const WrFighter *at = f->last_hit_by >= 0 ? &m->f[f->last_hit_by] : 0;
        if (at && (at->state == FS_GRAPPLE || at->state == FS_STRIKE)) {
            const WrMove *mv = wr_move(at->move); int a = fig_archetype(at->move);
            if (mv && ARCH[a].pair) {
                FigRel r; fig_rel_pose(a, mv, at->t, &r, p);
                float ay = at->yaw, fx = sinf(ay), fz = -cosf(ay), rx = cosf(ay), rz = sinf(ay);
                float tx = at->x + fx * r.dz + rx * r.dx, tz = at->z + fz * r.dz + rz * r.dx;
                o->ox = (tx - f->x) * r.w; o->oz = (tz - f->z) * r.w; o->oy = r.dy;
                /* the face-to-face yaw: the defender faces the attacker unless the move turns them away */
                { float want = ay + PI + r.yaw * D2R, d = want - f->yaw; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; o->yaw_off = d * (r.w > 0.5f ? 1.0f : r.w * 2.0f); }
                o->pitch = r.pitch * D2R; o->bank = r.bank * D2R; o->mouth = 1; break;
            }
        }
        p->lean = 20; p->head = 20; p->el[0] = p->el[1] = 50; break; }
    case FS_HIT: {
        float u = f->dur > 0 ? t / f->dur : 1, k = 1 - sm(u), sh = f->hit_flash > 0 ? 1.0f : 0.0f;
        p->lean = -16 * k + 8; p->head = -22 * k; p->twist = 14 * k * (who & 1 ? 1 : -1); p->sh[0] = 20 + 40 * k; p->sh[1] = 10 + 50 * k; p->roll[0] = p->roll[1] = 30 + 20 * k;
        p->hip[0] = 16 * k; p->hip[1] = -12 * k; p->knee[0] = 24; p->knee[1] = 20; o->mouth = 1; o->eyes_shut = sh > 0; break; }
    case FS_DOWN: case FS_PINNED: case FS_LOSE: {
        FigPose l; lying(&l, f->prone, 3 * br);
        float u = f->dn_blend > 0 ? sm(t / f->dn_blend) : 1.0f;
        if (f->state != FS_DOWN) u = 1;
        if (u < 1) { FigPose hit = GUARD; hit.lean = -26; hit.head = -30; hit.sh[0] = 60; hit.sh[1] = 80; hit.roll[0] = hit.roll[1] = 50; pose_blend(p, &hit, &l, u); o->oy = 0; }
        else *p = l;
        if (f->state == FS_PINNED) { float k = f->pin_mash > 0 ? 1 : 0; p->sh[1] += 30 * k * sinf(fr * 0.8f); p->hip[0] += 20 * k * sinf(fr * 0.7f); p->flip += 4 * k * sinf(fr * 0.9f); }
        o->eyes_shut = f->hp < f->max_hp / 4; break; }
    case FS_GETUP: getup_pose(p, f->prone, f->dur > 0 ? t / f->dur : 1); break;
    case FS_PIN: p->lean = 70; p->sh[0] = p->sh[1] = 100; p->roll[0] = p->roll[1] = 12; p->el[0] = p->el[1] = 14; p->hip[0] = 70; p->hip[1] = 52; p->knee[0] = 100; p->knee[1] = 120; p->head = 10; break;
    case FS_TAUNT: {
        float u = f->dur > 0 ? t / f->dur : 0, ph = u * PI * 4, s = sinf(ph);
        switch (m->roster[who].taunt % 3) {
        case 0: p->sh[0] = p->sh[1] = 150; p->roll[0] = p->roll[1] = 60; p->el[0] = p->el[1] = 40 + 20 * s; p->lean = -8; p->head = -14; break;     /* arms up, crowd */
        case 1: p->sh[0] = 80; p->roll[0] = 4; p->el[0] = 10; p->sh[1] = 44; p->lean = 4; p->twist = -10 + 6 * s; p->head = 6; break;                      /* point at him */
        default: p->sh[0] = p->sh[1] = 60; p->roll[0] = p->roll[1] = 80; p->el[0] = p->el[1] = 70; p->lean = -4 + 4 * s; p->hip[0] = 12 * s; p->hip[1] = -12 * s; p->head = -8; break; /* flex */
        }
        o->mouth = 1; break; }
    case FS_CLIMB: { float ph = fr * 0.2f, s = sinf(ph); p->sh[0] = 170 + 8 * s; p->sh[1] = 170 - 8 * s; p->roll[0] = p->roll[1] = 20; p->el[0] = 20; p->el[1] = 20; p->hip[0] = 50 * s; p->hip[1] = -50 * s; p->knee[0] = 70 * (s > 0 ? s : 0); p->knee[1] = 70 * (s < 0 ? -s : 0); p->lean = 8; o->oy = f->climb_t * 0.0075f; break; }
    case FS_LOCK: case FS_LOCKED: {   /* AKI tie-up: collar-and-elbow, both leaning in; from behind, a waist lock */
        float pull = sinf(fr * 0.35f + who) * 3.0f;
        int back = f->state == FS_LOCK ? f->lock_back : 0;
        for (int j = 0; j < m->n; j++) if (f->state == FS_LOCKED && m->f[j].state == FS_LOCK && m->f[j].target == who) back = m->f[j].lock_back;
        if (back && f->state == FS_LOCKED) { p->lean = 12; p->sh[0] = p->sh[1] = 24; p->el[0] = p->el[1] = 40; p->head = 8; o->mouth = 1; break; }
        if (back) { p->lean = 22; p->sh[0] = p->sh[1] = 50; p->roll[0] = p->roll[1] = 8; p->el[0] = p->el[1] = 36; p->head = 6; break; }
        p->lean = 22 + pull; p->head = 10; p->sh[0] = 72; p->roll[0] = 10; p->el[0] = 30; p->sh[1] = 60; p->roll[1] = 18; p->el[1] = 56;
        p->hip[0] = 26; p->hip[1] = -18; p->knee[0] = 24; p->knee[1] = 16; p->spread = 22; p->twist = pull;
        if (f->state == FS_LOCKED) o->mouth = 1;
        break; }
    case FS_DAZED: {                  /* groggy: arms down, swaying on the spot */
        float s1 = sinf(fr * 0.11f + who), s2 = sinf(fr * 0.07f + who * 2);
        p->lean = 10 + 6 * s1; p->twist = 10 * s2; p->head = 26 + 6 * s1; p->sh[0] = 14; p->sh[1] = 18; p->el[0] = 24; p->el[1] = 18;
        p->hip[0] = 8 * s2; p->hip[1] = -8 * s2; p->knee[0] = 26; p->knee[1] = 20; o->eyes_shut = (m->frames / 20 + who) % 3 == 0; break; }
    case FS_WIN: { float s = sinf(fr * 0.12f); p->sh[0] = p->sh[1] = 165; p->roll[0] = p->roll[1] = 34 + 6 * s; p->el[0] = p->el[1] = 14; p->lean = -6; p->head = -12; o->mouth = 1; break; }
    case FS_SUB: case FS_SUBHELD: {
        const WrFighter *at = f->state == FS_SUB ? f : (m->dom_a >= 0 ? &m->f[m->dom_a] : f);
        const WrMove *mv = wr_move(at->move); int a = fig_archetype(at->move);
        float strain = sinf(fr * 0.7f) * (m->dom_meter > 50 ? 1.0f : 0.6f);
        if (f->state == FS_SUB) { fig_move_pose(a, mv, mv ? mv->startup + mv->active : 0, p); p->lean += 2 * strain; p->twist += 3 * strain; }
        else {
            FigRel r; fig_rel_pose(a, mv, mv ? mv->startup + mv->active : 0, &r, p);
            float ay = at->yaw, fx = sinf(ay), fz = -cosf(ay), rx = cosf(ay), rz = sinf(ay);
            float tx = at->x + fx * r.dz + rx * r.dx, tz = at->z + fz * r.dz + rz * r.dx;
            o->ox = tx - f->x; o->oz = tz - f->z; o->oy = r.dy;
            { float want = ay + PI + r.yaw * D2R, d = want - f->yaw; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; o->yaw_off = d; }
            float weak = (100 - m->dom_meter) * 0.01f; p->knee[0] += 30 * (1 - weak); p->knee[1] += 26 * (1 - weak); p->sh[0] += 20 * strain; p->sh[1] -= 20 * strain; p->lean += 14 * (1 - weak);
            o->mouth = 1; o->eyes_shut = m->dom_meter > 70;
        }
        break; }
    default: break;
    }
    if (f->state == FS_STRIKE && f->t > 0) { /* a punch should not leave the feet where a wind-up put them */ }
}

/* ---------------------------------------------------------------- body */
#define MAXPART 96
typedef struct { FV v[2][12]; int n; int cap; unsigned short col; float depth; unsigned char shade; const unsigned short *tex; int tw, th; } Part;
static Part parts[MAXPART]; static int np;
static unsigned short shade_c(unsigned short c) { return (unsigned short)(0x8000 | (((c & 31) * 3 / 4) & 31) | ((((c >> 5) & 31) * 3 / 4) << 5) | ((((c >> 10) & 31) * 3 / 4) << 10)); }
static unsigned short mix(unsigned short a, unsigned short b, int t /*0..32*/) {
    int ar = a & 31, ag = (a >> 5) & 31, ab = (a >> 10) & 31, br = b & 31, bg = (b >> 5) & 31, bb = (b >> 10) & 31;
    return (unsigned short)(((ar + (br - ar) * t / 32) & 31) | (((ag + (bg - ag) * t / 32) & 31) << 5) | (((ab + (bb - ab) * t / 32) & 31) << 10) | 0x8000);
}
/* A prism from a to b with elliptical ends (u, v are the unit axes of the cross-section; rax/raz at a, rbx/rbz at b) */
static inline __attribute__((always_inline)) void prism(FV a, FV b, FV u, FV v, float rax, float raz, float rbx, float rbz, int n, int cap, unsigned short col) {
    if (np >= MAXPART) return;
    Part *p = &parts[np++]; p->n = n; p->cap = cap; p->col = col; p->tex = 0;
    for (int i = 0; i < n; i++) {
        float ang = (i + 0.5f) * 2 * PI / n, c = cosf(ang), s = sinf(ang);
        p->v[0][i] = v_add(a, v_add(v_mul(u, c * rax), v_mul(v, s * raz)));
        p->v[1][i] = v_add(b, v_add(v_mul(u, c * rbx), v_mul(v, s * rbz)));
    }
}
/* sides of a limb and of the big body prisms: 10 at full detail, 8 and 6 at the two lower levels (fig_detail) */
int fig_detail = 2;
static int fig_sides = 10;
static inline __attribute__((always_inline)) void limb(FV a, FV b, float ra, float rb, int cap, unsigned short col) {
    FV ax = v_norm(v_sub(b, a)), t = fabsf(ax.y) < 0.9f ? (FV){ 0, 1, 0 } : (FV){ 1, 0, 0 };
    FV u = v_norm(v_cross(ax, t)), v = v_cross(ax, u);
    prism(v_sub(a, v_mul(ax, ra * 0.5f)), v_add(b, v_mul(ax, rb * 0.5f)), u, v, ra, ra, rb, rb, fig_sides, cap, col);
}

FigEmitTex fig_tex_hook; FigEmitGou fig_gou_hook;
typedef struct { FV q[4]; float uv[4][2]; const unsigned short *tex; int w, h, lit; } TexQ;   /* a textured quad built in body space, emitted after the part it sits on */
static TexQ tq[24]; static int ntq, tq_after;
static const float UA = 0.30f, FA = 0.27f, TH = 0.42f, SH = 0.41f;
static inline __attribute__((always_inline)) FV ldir(M3 R, float sh, float roll, float side) { M3 r = m_mul(R, m_mul(m_rz(side * roll * D2R), m_rx(sh * D2R))); return m_app(r, (FV){ 0, -1, 0 }); }

void fig_draw(const FigLook *lk, const FigWear *wr, const FigState *st, float wx, float wz, float yaw,
              const float cam[3], FigEmit emit, void *ud) {
    np = 0;
    const int NS = fig_detail >= 2 ? 10 : fig_detail == 1 ? 8 : 6; fig_sides = NS;
    const int TX = fig_detail >= 2;      /* face and clothing images only at full detail */
    const FigPose *P = &st->pose; float sc = lk->height * 0.96f, bulk = lk->bulk, fem = lk->female ? 1.0f : 0.0f;
    unsigned short skin = lk->skin;
    int sw = wr ? wr->sweat : 0; if (sw > 100) sw = 100;
    unsigned short skin_s = mix(skin, 0x7fff, sw * 7 / 100);                              /* sweat: skin gets lighter and glossier */
    unsigned short bruise_c = 0x8000 | (14 << 10) | (4 << 5) | 17;
    unsigned short sk_head = wr ? mix(skin_s, bruise_c, wr->bruise[WR_HEAD] > 30 ? (wr->bruise[WR_HEAD] - 30) * 18 / 70 : 0) : skin_s;
    unsigned short sk_body = wr ? mix(skin_s, bruise_c, wr->bruise[WR_BODY] > 30 ? (wr->bruise[WR_BODY] - 30) * 18 / 70 : 0) : skin_s;
    unsigned short sk_arm = wr ? mix(skin_s, bruise_c, wr->bruise[WR_ARM] > 30 ? (wr->bruise[WR_ARM] - 30) * 18 / 70 : 0) : skin_s;
    unsigned short sk_leg = wr ? mix(skin_s, bruise_c, wr->bruise[WR_LEG] > 30 ? (wr->bruise[WR_LEG] - 30) * 18 / 70 : 0) : skin_s;
    int tear = wr ? wr->tear : 0;
    M3 Rb = m_mul(m_rx(P->flip * D2R), m_rz(P->bank * D2R));
    M3 Rt = m_mul(Rb, m_mul(m_ry(P->twist * D2R), m_rx(P->lean * D2R)));
    M3 Rh = m_mul(Rt, m_mul(m_ry(P->turn * D2R), m_rx(P->head * D2R)));
    FV X = { 1, 0, 0 }, Y = { 0, 1, 0 }, Z = { 0, 0, 1 };
    float mu = lk->muscle > 0 ? lk->muscle : 1.0f;
    float shw = (0.225f + 0.02f * (bulk - 1)) * (1 - 0.12f * fem) * sc * bulk * (0.74f + 0.26f * mu), chw = shw * 0.9f;
    float hipw = (0.088f + 0.012f * fem) * sc;
    /* pelvis (trunks or shorts) */
    FV O = { 0, 0, 0 };
    FV pa = m_app(Rb, (FV){ 0, -0.19f * sc, 0 }), pb = m_app(Rb, (FV){ 0, 0.14f * sc, 0 });
    prism(pa, pb, m_app(Rb, X), m_app(Rb, Z), (0.18f + 0.02f * fem) * sc * (0.94f + 0.06f * bulk), 0.11f * sc, (0.165f + 0.01f * fem) * sc * (0.92f + 0.05f * bulk), 0.105f * sc, NS, 0, lk->pants);
    if (lk->trunkimg && fig_tex_hook && np > 0) { parts[np - 1].tex = lk->trunkimg; parts[np - 1].tw = SHIRT_W; parts[np - 1].th = SHIRT_H; }
    /* belt/accent line */
    prism(m_app(Rb, (FV){ 0, 0.12f * sc, 0 }), m_app(Rb, (FV){ 0, 0.15f * sc, 0 }), m_app(Rb, X), m_app(Rb, Z), 0.168f * sc * (0.92f + 0.05f * bulk), 0.108f * sc, 0.168f * sc * (0.92f + 0.05f * bulk), 0.108f * sc, 8, 0, lk->accent);
    FV W = pb;                                           /* waist */
    FV ax = m_app(Rt, X), az = m_app(Rt, Z);
    FV a1 = v_add(W, m_app(Rt, (FV){ 0, 0.24f * sc, 0 }));
    prism(W, a1, ax, az, (0.135f + 0.012f * mu) * sc * (0.95f + 0.05f * bulk) * (1 - 0.08f * fem), 0.1f * sc, (0.15f + 0.012f * mu) * sc * (0.95f + 0.05f * bulk) * (1 - 0.08f * fem), 0.108f * sc, NS, 0, sk_body);
    FV a2 = v_add(a1, m_app(Rt, (FV){ 0, 0.33f * sc, 0 }));
    float chest_rz = (0.118f + 0.01f * bulk + 0.012f * (mu - 1)) * sc;
    ntq = 0; tq_after = np;   /* the chest prism is the next part: textured quads for it are emitted right after it */
    prism(a1, a2, ax, az, 0.165f * sc * (0.95f + 0.05f * bulk), chest_rz, chw * (1.0f + 0.04f * bulk), chest_rz * 0.98f, NS, 1, lk->topkind && !lk->female ? lk->top : sk_body);
    /* pecs, lats and traps: the muscle that gives the body its shape (the male build; women keep a smoother line) */
    { unsigned short mc = lk->topkind && !lk->female ? lk->top : sk_body; float mk = (1 - 0.55f * fem) * mu;
      for (int s = -1; s <= 1; s += 2) {
        if (fem > 0) { FV bc = v_add(a1, m_app(Rt, (FV){ s * 0.062f * sc, 0.2f * sc, chest_rz * 0.8f })); limb(bc, v_add(bc, v_mul(az, 0.055f * sc)), 0.066f * sc, 0.05f * sc, 1, sk_body); }   /* bust */
        FV c = v_add(a1, m_app(Rt, (FV){ s * 0.075f * sc, 0.22f * sc, chest_rz * 0.78f }));
        prism(c, v_add(c, v_mul(az, 0.05f * sc * mk)), ax, m_app(Rt, Y), 0.086f * sc * (0.8f + 0.2f * mk), 0.062f * sc * (0.8f + 0.2f * mk), 0.07f * sc, 0.05f * sc, NS, 1, mc);
        FV l0 = v_add(a1, m_app(Rt, (FV){ s * (chw * 0.78f), 0.25f * sc, -chest_rz * 0.1f })), l1 = v_add(a1, m_app(Rt, (FV){ s * (0.13f + 0.01f * mk) * sc, 0.02f * sc, -chest_rz * 0.1f }));
        limb(l0, l1, 0.07f * sc * (0.8f + 0.25f * mk), 0.05f * sc, 0, mc);
      } }
    /* tops: a bra-style top on women, a vest or tank on men (torn higher / shorter as the match goes on) */
    if (lk->topkind && !(lk->shirtimg && fig_tex_hook && TX)) {
        float hem = tear > 40 ? 0.34f + (tear - 40) * 0.0035f : 0.0f;                 /* torn: the hem rises, never past the chest */
        if (lk->female) {
            FV b0 = v_add(a1, m_app(Rt, (FV){ 0, 0.14f * sc, 0 })), b1 = v_add(a1, m_app(Rt, (FV){ 0, (0.255f - hem * 0.1f) * sc, 0 }));
            prism(b0, b1, ax, az, 0.168f * sc * (0.95f + 0.05f * bulk), chest_rz * 1.04f, 0.174f * sc * (0.95f + 0.05f * bulk), chest_rz * 1.05f, 8, 0, lk->top);
            for (int s = -1; s <= 1; s += 2) {
                FV c = v_add(a1, m_app(Rt, (FV){ s * 0.062f * sc, 0.205f * sc, chest_rz * 0.92f }));
                limb(c, v_add(c, m_app(Rt, (FV){ 0, 0, 0.045f * sc })), 0.058f * sc, 0.045f * sc, 1, lk->top);
            }
        } else {
            FV b0 = v_add(a1, m_app(Rt, (FV){ 0, (0.06f + hem * 0.25f) * sc, 0 }));
            prism(b0, a2, ax, az, 0.17f * sc * (0.95f + 0.05f * bulk), chest_rz * 1.04f, chw * 1.04f, chest_rz * 1.02f, 8, 0, lk->top);
        }
    }
    if (lk->shirtimg && fig_tex_hook && TX) {            /* clothing image: strips following the chest ellipse, each a textured quad */
        const int NS = 8; float x_r = chw * (1.0f + 0.04f * bulk) * 1.015f, z_r = chest_rz * 0.98f * 1.03f;
        { float pf = chest_rz * 0.78f + 0.05f * sc * (1 - 0.55f * fem) * mu + 0.012f * sc; if (fem > 0) { float bf = chest_rz * 0.8f + 0.075f * sc; if (bf > pf) pf = bf; } if (pf > z_r) z_r = pf; }   /* clear of the pecs */
        for (int side = 0; side < 2; side++) for (int k = 0; k < NS; k++) {
            float t0 = -0.85f + 1.7f * k / NS, t1 = -0.85f + 1.7f * (k + 1) / NS, sg = side ? -1.0f : 1.0f;
            float xa = x_r * sinf(t0), za = sg * z_r * cosf(t0), xb = x_r * sinf(t1), zb = sg * z_r * cosf(t1), yt = 0.34f * sc, yb = 0.04f * sc;
            FV q[4] = { v_add(a1, m_app(Rt, (FV){ xa, yt, za })), v_add(a1, m_app(Rt, (FV){ xb, yt, zb })), v_add(a1, m_app(Rt, (FV){ xb, yb, zb })), v_add(a1, m_app(Rt, (FV){ xa, yb, za })) };
            float u0 = (float)k / NS, u1 = (float)(k + 1) / NS; if (side) { u0 = 1 - u0; u1 = 1 - u1; }
            float uvq[4][2] = { { u0, 0 }, { u1, 0 }, { u1, 1 }, { u0, 1 } };
            if (ntq < 24) { TexQ *t = &tq[ntq++]; for (int z = 0; z < 4; z++) { t->q[z] = q[z]; t->uv[z][0] = uvq[z][0]; t->uv[z][1] = uvq[z][1]; } t->tex = lk->shirtimg; t->w = SHIRT_W; t->h = SHIRT_H; t->lit = 27; }
        }
    } else
    if (lk->pkind) {                                     /* printed art: a flat slab in the print colour on the chest (and back) */
        for (int side = 0; side < (lk->pkind == 3 ? 2 : 1); side++) {
            float zz = side ? -chest_rz * 1.0f : chest_rz * 1.0f; FV c = v_add(a1, m_app(Rt, (FV){ 0, 0.2f * sc, zz })); FV dz = v_mul(az, side ? -0.012f * sc : 0.012f * sc);
            if (lk->pkind == 2) prism(c, v_add(c, dz), ax, m_app(Rt, Y), 0.165f * sc, 0.022f * sc, 0.165f * sc, 0.022f * sc, 4, 1, lk->pcol);
            else { prism(c, v_add(c, dz), ax, m_app(Rt, Y), 0.075f * sc, 0.06f * sc, 0.075f * sc, 0.06f * sc, 4, 1, lk->pcol); prism(v_add(c, v_mul(m_app(Rt, Y), -0.012f * sc)), v_add(v_add(c, v_mul(m_app(Rt, Y), -0.012f * sc)), dz), ax, m_app(Rt, Y), 0.04f * sc, 0.018f * sc, 0.04f * sc, 0.018f * sc, 4, 1, shade_c(lk->pcol)); }
        }
    }
    FV nb = v_add(a2, m_app(Rt, (FV){ 0, 0.07f * sc, 0 }));
    limb(a2, nb, 0.07f * sc * (0.85f + 0.2f * mu), 0.058f * sc * (0.9f + 0.15f * mu), 0, sk_head);
    for (int s = -1; s <= 1; s += 2) limb(v_add(a2, m_app(Rt, (FV){ s * 0.035f * sc, -0.025f * sc, 0 })), v_add(a2, m_app(Rt, (FV){ s * (shw * 0.9f), -0.045f * sc, 0 })), 0.05f * sc * (0.8f + 0.25f * mu), 0.062f * sc * (0.85f + 0.2f * mu), 0, (lk->topkind && !lk->female && tear < 60) ? lk->top : sk_body);   /* trapezius */
    /* head: skull, jaw, face, hair */
    FV hc0 = v_add(nb, m_app(Rh, (FV){ 0, 0.015f * sc, 0 })), hc1 = v_add(nb, m_app(Rh, (FV){ 0, 0.235f * sc, 0 }));
    FV hx = m_app(Rh, X), hz = m_app(Rh, Z);
    float hwid = (0.112f - 0.008f * fem) * sc, hdep = (0.122f - 0.006f * fem) * sc;
    { FV hm = v_add(hc0, v_mul(v_sub(hc1, hc0), 0.45f));                       /* an ovoid skull: jaw up to the widest point, then the crown */
      prism(hc0, hm, hx, hz, hwid * 0.62f, hdep * 0.7f, hwid * 1.0f, hdep * 1.0f, 12, 1, sk_head);
      prism(hm, hc1, hx, hz, hwid * 1.0f, hdep * 1.0f, hwid * 0.7f, hdep * 0.74f, 12, 1, sk_head); }
    { FV hy0 = m_app(Rh, Y); float fm = 1.0f - 0.1f * fem;                       /* nose, brow ridge, chin and ears so the head has a real profile */
      FV nz0 = v_add(v_add(hc0, v_mul(hy0, 0.118f * sc)), v_mul(hz, hdep * 0.86f));
      limb(nz0, v_add(v_add(nz0, v_mul(hz, 0.05f * sc * fm)), v_mul(hy0, -0.045f * sc)), 0.018f * sc, 0.03f * sc, 1, sk_head);
      FV bz0 = v_add(v_add(hc0, v_mul(hy0, 0.15f * sc)), v_mul(hz, hdep * 0.8f));
      prism(v_sub(bz0, v_mul(hx, hwid * 0.8f)), v_add(bz0, v_mul(hx, hwid * 0.8f)), hz, hy0, 0.026f * sc, 0.02f * sc, 0.026f * sc, 0.02f * sc, 6, 1, sk_head);
      FV cz0 = v_add(v_add(hc0, v_mul(hy0, 0.018f * sc)), v_mul(hz, hdep * 0.55f));
      limb(v_sub(cz0, v_mul(hx, 0.02f * sc)), v_add(cz0, v_mul(hx, 0.02f * sc)), 0.034f * sc * fm, 0.034f * sc * fm, 1, sk_head);
      for (int e = -1; e <= 1; e += 2) { FV ez = v_add(v_add(hc0, v_mul(hy0, 0.115f * sc)), v_mul(hx, e * hwid * 0.95f)); limb(ez, v_add(ez, v_mul(hx, e * 0.008f * sc)), 0.016f * sc, 0.012f * sc, 1, sk_head); } }
    FV facec = v_add(v_add(hc0, m_app(Rh, (FV){ 0, 0.125f * sc, 0 })), v_mul(hz, hdep * 0.94f));
    /* hair */
    {
        FV hy = m_app(Rh, Y); unsigned short hc = lk->hair; int st2 = lk->hairstyle;
        FV top0 = v_add(hc0, v_mul(hy, 0.165f * sc)), top1 = v_add(hc1, v_mul(hy, 0.025f * sc));
        if (st2 != 5) {
            float k = st2 == 7 ? 1.22f : 1.06f;
            prism(v_sub(top0, v_mul(hz, 0.012f * sc)), top1, hx, hz, hwid * k, hdep * k, hwid * 0.9f * k, hdep * 0.92f * k, 8, 1, hc);
        }
        if (st2 == 1) { FV b = v_add(top1, v_mul(hy, 0.01f * sc)); prism(v_sub(b, v_mul(hz, hdep * 0.9f)), v_add(b, v_mul(hz, hdep * 0.85f)), hx, hy, 0.016f * sc, 0.0f, 0.016f * sc, 0.05f * sc, 4, 1, hc); }
        if (st2 == 2 || st2 == 6) {
            float len = st2 == 2 ? 0.38f : 0.2f;
            FV b0 = v_add(v_add(hc0, v_mul(hy, 0.17f * sc)), v_mul(hz, -hdep * 0.82f));
            prism(b0, v_add(b0, v_mul(hy, -len * sc)), hx, hz, hwid * 1.02f, 0.03f * sc, hwid * (st2 == 2 ? 1.1f : 0.8f), 0.04f * sc, 6, 1, hc);
        }
        if (st2 == 3) { FV b0 = v_add(v_add(hc0, v_mul(hy, 0.2f * sc)), v_mul(hz, -hdep * 0.8f)); limb(b0, v_add(v_add(b0, v_mul(hz, -0.1f * sc)), v_mul(hy, -0.22f * sc)), 0.035f * sc, 0.028f * sc, 1, hc); }
        if (st2 == 4) { FV b0 = v_add(v_add(hc0, v_mul(hy, 0.27f * sc)), v_mul(hz, -hdep * 0.5f)); limb(b0, v_add(b0, v_mul(hy, 0.05f * sc)), 0.06f * sc, 0.05f * sc, 1, hc); }
    }
    /* arms */
    FV shoulder[2];
    for (int s = 0; s < 2; s++) {
        float side = s == 0 ? 1.0f : -1.0f;
        shoulder[s] = v_add(a2, m_app(Rt, (FV){ side * shw, -0.06f * sc, 0 }));
        FV d1 = ldir(Rt, P->sh[s], P->roll[s], side);
        float ur = (0.062f + 0.012f * (bulk - 1) + 0.01f * (1 - fem)) * sc * (1 - 0.1f * fem);
        FV e = v_add(shoulder[s], v_mul(d1, UA * sc));
        M3 Ra = m_mul(Rt, m_mul(m_rz(side * P->roll[s] * D2R), m_rx(P->sh[s] * D2R)));
        FV d2 = m_app(m_mul(Ra, m_rx(P->el[s] * D2R)), (FV){ 0, -1, 0 });
        FV h = v_add(e, v_mul(d2, FA * sc));
        unsigned short ac = sk_arm;
        { FV bm = v_add(shoulder[s], v_mul(d1, UA * 0.5f * sc)); float bk = 0.8f + 0.36f * mu;
          limb(shoulder[s], bm, ur * 1.12f * bk, ur * 1.3f * bk, 0, ac); limb(bm, e, ur * 1.3f * bk, ur * 0.9f, 0, ac); }
        limb(v_sub(shoulder[s], v_mul(d1, 0.02f * sc)), v_add(shoulder[s], v_mul(d1, 0.05f * sc)), ur * 1.28f, ur * 1.28f, 1, (lk->topkind && !lk->female && tear < 60) ? lk->top : ac);   /* shoulder cap / sleeve */
        { FV fm = v_add(e, v_mul(d2, FA * 0.36f * sc)); float fk = 0.86f + 0.24f * mu;
          limb(e, fm, ur * 0.9f, ur * 0.98f * fk, 0, ac); limb(fm, h, ur * 0.98f * fk, ur * 0.62f, 0, ac); }
        FV hd = v_add(h, v_mul(d2, 0.085f * sc));
        limb(h, hd, 0.047f * sc, 0.04f * sc, 1, ac);
        if (lk->female) limb(v_sub(h, v_mul(d2, 0.04f * sc)), v_add(h, v_mul(d2, 0.01f * sc)), ur * 0.8f, ur * 0.8f, 1, lk->accent);   /* wrist tape */
    }
    /* legs */
    for (int s = 0; s < 2; s++) {
        float side = s == 0 ? 1.0f : -1.0f;
        FV hp = m_app(Rb, (FV){ side * hipw, -0.05f * sc, 0 });
        M3 Rl = m_mul(Rb, m_mul(m_rz(side * P->spread * 0.5f * D2R), m_rx(P->hip[s] * D2R)));
        FV d1 = m_app(Rl, (FV){ 0, -1, 0 });
        float tr = (0.079f + 0.014f * (bulk - 1)) * sc * (1 - 0.04f * fem);
        FV k = v_add(hp, v_mul(d1, TH * sc));
        FV d2 = m_app(m_mul(Rl, m_rx(-P->knee[s] * D2R)), (FV){ 0, -1, 0 });
        FV an = v_add(k, v_mul(d2, SH * sc));
        unsigned short lc = (lk->pants == lk->boots) ? sk_leg : sk_leg;
        { float qk = 0.85f + 0.3f * mu; FV tm = v_add(hp, v_mul(d1, TH * 0.42f * sc)), cm = v_add(k, v_mul(d2, SH * 0.3f * sc));
          limb(hp, tm, tr * 0.95f, tr * 1.35f * qk, 0, lc); limb(tm, k, tr * 1.4f * qk, tr * 0.82f, 0, lc);
          limb(k, cm, tr * 0.8f, tr * 0.98f * (0.92f + 0.1f * mu), 0, lc); limb(cm, an, tr * 0.98f * (0.92f + 0.1f * mu), tr * 0.55f, 0, lc); }
        limb(v_sub(k, v_mul(d2, 0.03f * sc)), v_add(k, v_mul(d1, 0.0f)), tr * 0.88f, tr * 0.88f, 1, lk->accent);                                   /* knee pad */
        FV fd = m_app(Rb, Z); FV ft = v_add(an, v_mul(fd, 0.17f * sc));
        FV boot_top = v_add(an, v_mul(d2, 0.14f * sc));
        limb(boot_top, v_add(an, v_mul(d2, -0.0f)), 0.062f * sc, 0.066f * sc, 0, lk->boots);
        FV ft0 = v_sub(an, v_mul(m_app(Rb, Y), 0.04f * sc));
        prism(ft0, ft, m_app(Rb, X), m_app(Rb, Y), 0.062f * sc, 0.05f * sc, 0.055f * sc, 0.04f * sc, 6, 1, lk->boots);
    }
    /* put the lowest point on the mat (plus the pose's own height), then to world */
    float miny = 1e9f;
    for (int i = 0; i < np; i++) for (int j = 0; j < parts[i].n; j++) { if (parts[i].v[0][j].y < miny) miny = parts[i].v[0][j].y; if (parts[i].v[1][j].y < miny) miny = parts[i].v[1][j].y; }
    float lift = -miny + P->ry + st->oy + 0.2f;      /* the mat top is at y = 0.2 */
    float cy = cosf(yaw + st->yaw_off + P->spin * D2R), sy = sinf(yaw + st->yaw_off + P->spin * D2R);
    float px = wx + st->ox, pz = wz + st->oz;
    /* the held-opponent pitch/bank spin the whole body about its centre before the lift */
    M3 Rw = m_mul(m_rx(st->pitch), m_rz(st->bank));
    for (int i = 0; i < np; i++) for (int s = 0; s < 2; s++) for (int j = 0; j < parts[i].n; j++) {
        FV v = parts[i].v[s][j];
        v = m_app(Rw, v);
        parts[i].v[s][j] = (FV){ px + v.x * cy + v.z * sy, v.y + lift, pz - v.x * sy + v.z * cy };   /* x right, z forward -> world (forward = (sin, -cos)) */
    }
    /* the Rw spin may push the lowest point under the mat: lift again */
    if (st->pitch != 0 || st->bank != 0) {
        float m2 = 1e9f; for (int i = 0; i < np; i++) for (int s = 0; s < 2; s++) for (int j = 0; j < parts[i].n; j++) if (parts[i].v[s][j].y < m2) m2 = parts[i].v[s][j].y;
        float need = (0.2f + P->ry + st->oy) - m2; if (st->oy > 0.2f || need > 0) for (int i = 0; i < np; i++) for (int s = 0; s < 2; s++) for (int j = 0; j < parts[i].n; j++) parts[i].v[s][j].y += need;
    }
    (void)O; (void)X; (void)Y; (void)Z;
    /* painter's order: far parts first */
    int order[MAXPART];
    for (int i = 0; i < np; i++) {
        FV c = { 0, 0, 0 }; for (int j = 0; j < parts[i].n; j++) { c = v_add(c, v_add(parts[i].v[0][j], parts[i].v[1][j])); }
        c = v_mul(c, 1.0f / (2 * parts[i].n)); parts[i].depth = (c.x - cam[0]) * (c.x - cam[0]) + (c.y - cam[1]) * (c.y - cam[1]) + (c.z - cam[2]) * (c.z - cam[2]);
        order[i] = i;
    }
    for (int i = 1; i < np; i++) { int k = order[i], j = i; while (j > 0 && parts[order[j - 1]].depth < parts[k].depth) { order[j] = order[j - 1]; j--; } order[j] = k; }
    int tq_at = -1; for (int oi = 0; oi < np; oi++) if (order[oi] >= tq_after && order[oi] <= tq_after + 4) tq_at = oi;   /* the clothing image goes on after the last of the chest, pec and lat parts */
    FV L = v_norm((FV){ -0.35f, 0.85f, 0.55f });
    for (int oi = 0; oi < np; oi++) {
        Part *p = &parts[order[oi]]; int n = p->n;
        FV c0 = { 0, 0, 0 }, c1 = { 0, 0, 0 };
        for (int j = 0; j < n; j++) { c0 = v_add(c0, p->v[0][j]); c1 = v_add(c1, p->v[1][j]); }
        c0 = v_mul(c0, 1.0f / n); c1 = v_mul(c1, 1.0f / n); FV mid = v_mul(v_add(c0, c1), 0.5f);
        int smooth = n >= 8 && (fig_tex_hook != 0 || fig_gou_hook != 0); int ltv[2][12];
        if (smooth) for (int e = 0; e < 2; e++) { FV cc = e ? c1 : c0; for (int j = 0; j < n; j++) {   /* one radial-normal light value per ring vertex, shared by its neighbouring faces */
            FV nv = v_norm(v_sub(p->v[e][j], cc)); float lm = v_dot(nv, L); if (lm < 0) lm = 0; int sh = 11 + (int)(21 * lm); ltv[e][j] = sh > 31 ? 31 : sh; } }
        for (int j = 0; j < n; j++) {
            int k = (j + 1) % n; FV q[4] = { p->v[0][j], p->v[0][k], p->v[1][k], p->v[1][j] };
            FV fc = v_mul(v_add(v_add(q[0], q[1]), v_add(q[2], q[3])), 0.25f);
            FV nrm = v_cross(v_sub(q[1], q[0]), v_sub(q[3], q[0]));      /* not normalised: only its sign matters for the cull */
            if (v_dot(nrm, v_sub(fc, mid)) < 0) nrm = v_mul(nrm, -1);
            if (v_dot(nrm, (FV){ cam[0] - fc.x, cam[1] - fc.y, cam[2] - fc.z }) <= 0) continue;
            if (p->tex && fig_tex_hook && n >= 8) {      /* textured part (trunks): u runs round the part with the front at u = 0.5, v runs down it */
                FV ve[4] = { p->v[0][j], p->v[0][k], p->v[1][k], p->v[1][j] }, ce[4] = { c0, c0, c1, c1 }; int lt[4]; float uv4[4][2];
                float ua = (float)j / n + 0.25f, ub = (float)(j + 1) / n + 0.25f; static const int ring[4] = { 0, 0, 1, 1 };
                float uu[4] = { ua, ub, ub, ua };
                lt[0] = ltv[0][j]; lt[1] = ltv[0][k]; lt[2] = ltv[1][k]; lt[3] = ltv[1][j]; for (int z = 0; z < 4; z++) { uv4[z][0] = uu[z]; uv4[z][1] = ring[z] ? 0.0f : 1.0f; }
                fig_tex_hook(q, (const float (*)[2])uv4, lt, 4, p->tex, p->tw, p->th, ud); continue;
            }
            if (fig_gou_hook && n >= 8) {                /* rounded limb: shade each vertex by its own radial normal so the form reads smooth */
                int lt[4]; FV ve[4] = { p->v[0][j], p->v[0][k], p->v[1][k], p->v[1][j] }; FV ce[4] = { c0, c0, c1, c1 };
                lt[0] = ltv[0][j]; lt[1] = ltv[0][k]; lt[2] = ltv[1][k]; lt[3] = ltv[1][j]; (void)ve; (void)ce;
                fig_gou_hook(q, lt, 4, p->col, ud); continue;
            }
            nrm = v_norm(nrm); float lam = v_dot(nrm, L); if (lam < 0) lam = 0;
            int shd = 13 + (int)(17 * lam); if (shd > 31) shd = 31;
            int r = ((p->col & 31) * shd) >> 5, g = (((p->col >> 5) & 31) * shd) >> 5, b = (((p->col >> 10) & 31) * shd) >> 5;
            emit(q, 4, (unsigned short)(r | (g << 5) | (b << 10) | 0x8000), ud);
        }
        if (p->cap) for (int e = 0; e < 2; e++) {
            FV *vv = p->v[e], cc = e ? c1 : c0; FV nrm = v_norm(v_cross(v_sub(vv[1], vv[0]), v_sub(vv[2], vv[0])));
            if (v_dot(nrm, v_sub(cc, mid)) < 0) nrm = v_mul(nrm, -1);
            if (v_dot(nrm, (FV){ cam[0] - cc.x, cam[1] - cc.y, cam[2] - cc.z }) <= 0) continue;
            float lam = v_dot(nrm, L); if (lam < 0) lam = 0; int shd = 13 + (int)(17 * lam);
            int r = ((p->col & 31) * shd) >> 5, g = (((p->col >> 5) & 31) * shd) >> 5, b = (((p->col >> 10) & 31) * shd) >> 5;
            emit(vv, n, (unsigned short)(r | (g << 5) | (b << 10) | 0x8000), ud);
        }
        if (oi == tq_at) for (int t = 0; t < ntq; t++) {    /* clothing image quads: same body-to-world transform as the parts */
            FV w4[4]; for (int z = 0; z < 4; z++) { FV l = m_app(Rw, tq[t].q[z]); w4[z] = (FV){ px + l.x * cy + l.z * sy, l.y + lift, pz - l.x * sy + l.z * cy }; }
            { int lt4[4] = { tq[t].lit, tq[t].lit, tq[t].lit, tq[t].lit }; fig_tex_hook(w4, (const float (*)[2])tq[t].uv, lt4, 4, tq[t].tex, tq[t].w, tq[t].h, ud); }
        }
    }
    /* face: eyes, brows, mouth, drawn last on the head's front when it faces the camera */
    {
        FV hy = m_app(Rh, Y), hxx = m_app(Rh, X), hzz = m_app(Rh, Z);
        FV fcw; { FV l = v_add(facec, (FV){ 0, 0, 0 }); M3 Rw2 = Rw; l = m_app(Rw2, l); fcw = (FV){ px + l.x * cy + l.z * sy, l.y + lift, pz - l.x * sy + l.z * cy }; }
        FV nz = m_app(Rw, hzz); nz = (FV){ nz.x * cy + nz.z * sy, nz.y, -nz.x * sy + nz.z * cy };
        FV hxw = m_app(Rw, hxx); hxw = (FV){ hxw.x * cy + hxw.z * sy, hxw.y, -hxw.x * sy + hxw.z * cy };
        FV hyw = m_app(Rw, hy); hyw = (FV){ hyw.x * cy + hyw.z * sy, hyw.y, -hyw.x * sy + hyw.z * cy };
        if (v_dot(nz, (FV){ cam[0] - fcw.x, cam[1] - fcw.y, cam[2] - fcw.z }) > 0.05f) {
            int plain = !lk->faceimg || !TX;             /* mid/low detail draws the painted eyes and mouth instead of the face image */
            if (!plain && fig_tex_hook) {                /* the face image wrapped round the front of the skull: 7 columns x 2 rows that follow the head's profile */
                enum { FC = 7, FR = 2 }; const float smax = 0.95f; int ft = lk->facetw ? lk->facetw : FACE_W;
                float ytop = 0.178f * sc, ybot = 0.006f * sc, ymid = 0.095f * sc;
                for (int r = 0; r < FR; r++) for (int c = 0; c < FC; c++) {
                    float s0 = -smax + 2 * smax * c / FC, s1 = -smax + 2 * smax * (c + 1) / FC, sm = (s0 + s1) * 0.5f;
                    float t0 = asinf(s0), t1 = asinf(s1), tm = asinf(sm);
                    FV nb2 = v_add(v_mul(hx, sinf(tm)), v_mul(hz, cosf(tm))); nb2 = m_app(Rw, nb2); nb2 = (FV){ nb2.x * cy + nb2.z * sy, nb2.y, -nb2.x * sy + nb2.z * cy };
                    if (v_dot(nb2, (FV){ cam[0] - fcw.x, cam[1] - fcw.y, cam[2] - fcw.z }) <= 0.02f) continue;
                    float ys[2] = { r ? ymid : ytop, r ? ybot : ymid }, as[2] = { t0, t1 }; FV q[4]; static const float uvs[2] = { 0, 1 };
                    for (int k = 0; k < 4; k++) {
                        int cx2 = (k == 1 || k == 2), ry = (k >= 2); float y = ys[ry], tt = as[cx2], t = y / (0.22f * sc);
                        float kw, kd; if (t < 0.45f) { kw = 0.62f + 0.38f * (t / 0.45f); kd = 0.7f + 0.3f * (t / 0.45f); } else { kw = 1.0f - 0.3f * ((t - 0.45f) / 0.55f); kd = 1.0f - 0.26f * ((t - 0.45f) / 0.55f); }
                        FV l = v_add(v_add(hc0, v_mul(hy, y)), v_add(v_mul(hx, hwid * kw * 1.035f * sinf(tt)), v_mul(hz, hdep * kd * 1.035f * cosf(tt)))); l = m_app(Rw, l);
                        q[k] = (FV){ px + l.x * cy + l.z * sy, l.y + lift, pz - l.x * sy + l.z * cy };
                    }
                    float u0 = (s0 / smax + 1) * 0.5f * (1 - 2 * 0.02f) + 0.02f, u1 = (s1 / smax + 1) * 0.5f * (1 - 2 * 0.02f) + 0.02f;
                    float v0 = r ? 0.5f : 0.0f, v1 = r ? 1.0f : 0.5f; float uvq[4][2] = { { u0, v0 }, { u1, v0 }, { u1, v1 }, { u0, v1 } }; (void)uvs;
                    int lt = 31 - (int)(fabsf(sm) * 7), lt4[4] = { lt, lt, lt, lt };
                    fig_tex_hook(q, uvq, lt4, 4, lk->faceimg, ft, ft, ud);
                }
            } else if (!plain) {                         /* host sheet fallback: one small quad per image pixel */
                float pw = 0.15f * sc / FACE_W, ph = 0.17f * sc / FACE_H; FV o0 = v_add(v_add(fcw, v_mul(hxw, -0.075f * sc)), v_mul(hyw, 0.075f * sc));
                for (int py = 0; py < FACE_H; py++) for (int pxl = 0; pxl < FACE_W; pxl++) {
                    unsigned short c = lk->faceimg[py * FACE_W + pxl]; if (!c) continue;
                    FV a = v_add(v_add(o0, v_mul(hxw, pxl * pw)), v_mul(hyw, -py * ph));
                    FV q[4] = { a, v_add(a, v_mul(hxw, pw * 1.05f)), v_add(v_add(a, v_mul(hxw, pw * 1.05f)), v_mul(hyw, -ph * 1.05f)), v_add(a, v_mul(hyw, -ph * 1.05f)) };
                    emit(q, 4, (unsigned short)(c | 0x8000), ud);
                }
            }
            float u = 0.0f; (void)u;
            if (plain) for (int s = -1; s <= 1; s += 2) {
                FV e = v_add(v_add(fcw, v_mul(hxw, s * 0.037f * sc)), v_mul(hyw, 0.012f * sc)); float w = 0.018f * sc, h = st->eyes_shut ? 0.005f * sc : 0.014f * sc;
                FV q[4] = { v_add(v_add(e, v_mul(hxw, -w)), v_mul(hyw, -h)), v_add(v_add(e, v_mul(hxw, w)), v_mul(hyw, -h)), v_add(v_add(e, v_mul(hxw, w)), v_mul(hyw, h)), v_add(v_add(e, v_mul(hxw, -w)), v_mul(hyw, h)) };
                emit(q, 4, 0x8000 | 3 | (2 << 5) | (2 << 10), ud);
                FV bq = v_add(e, v_mul(hyw, 0.034f * sc)); FV q2[4] = { v_add(v_add(bq, v_mul(hxw, -w * 1.3f)), v_mul(hyw, -0.004f * sc)), v_add(v_add(bq, v_mul(hxw, w * 1.3f)), v_mul(hyw, -0.004f * sc)), v_add(v_add(bq, v_mul(hxw, w * 1.3f)), v_mul(hyw, 0.007f * sc)), v_add(v_add(bq, v_mul(hxw, -w * 1.3f)), v_mul(hyw, 0.007f * sc)) };
                emit(q2, 4, lk->hair & 0x7bde ? (unsigned short)(lk->hair) : 0x8000, ud);
            }
            if (plain) { FV mc = v_add(fcw, v_mul(hyw, -0.06f * sc)); float w = (0.03f + 0.01f * st->mouth) * sc, h = (0.006f + 0.018f * st->mouth) * sc;
              FV q[4] = { v_add(v_add(mc, v_mul(hxw, -w)), v_mul(hyw, -h)), v_add(v_add(mc, v_mul(hxw, w)), v_mul(hyw, -h)), v_add(v_add(mc, v_mul(hxw, w)), v_mul(hyw, h)), v_add(v_add(mc, v_mul(hxw, -w)), v_mul(hyw, h)) };
              emit(q, 4, lk->female ? (unsigned short)(0x8000 | 24 | (4 << 5) | (6 << 10)) : (unsigned short)(0x8000 | 14 | (3 << 5) | (3 << 10)), ud); }
        }
    }
    (void)shoulder; (void)ax; (void)az;
}
