#ifndef DANCES_H
#define DANCES_H
/* Memphis nightlife dance poses, shared by the street (world.c) and the clubs (rooms.c).
 * Every pose is a Pose from icw.h: shoulders sh[2], arm roll[2], elbows el[2], hips hip[2],
 * knee bend kn[2], hip roll hroll[2], torso lean, head nod, twist, hipy and bank.
 * style: 0 JOOK (buck jump footwork), 1 MIAMI BOUNCE (deep bounce, hands on knees),
 *        2 REGGAETON (perreo: bent knees, hip roll), 3 EXOTIC (slow strip-club sway). */
#include <string.h>
#include <math.h>

static inline void dance_zero(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->py = -MAT_Y;
}

/* Memphis jook / buck jump: quick alternating knee lift, loose arms, shoulder dips. */
static inline void dance_jook(Pose *p, float t)
{
    dance_zero(p);
    float a = sinf(t), b = sinf(t * 2.0f + 0.6f), c = cosf(t);
    float lift0 = a > 0 ? a : 0, lift1 = a < 0 ? -a : 0;
    p->py = -MAT_Y - 0.025f - 0.045f * fabsf(a);
    p->torso = 6.0f + 8.0f * b;
    p->head = -4.0f - 6.0f * b;
    p->twist = 20.0f * a; p->hipy = 10.0f * c; p->bank = 7.0f * a;
    p->sh[0] = 50.0f + 70.0f * a; p->sh[1] = 50.0f - 70.0f * a;
    p->roll[0] = p->roll[1] = 28.0f + 12.0f * b;
    p->el[0] = p->el[1] = 52.0f + 30.0f * fabsf(a);
    p->hip[0] = 10.0f + 34.0f * lift0; p->hip[1] = 10.0f + 34.0f * lift1;
    p->kn[0] = 16.0f + 42.0f * lift1; p->kn[1] = 16.0f + 42.0f * lift0;
    p->hroll[0] = p->hroll[1] = 7.0f;
}

/* Miami bounce: knees together, hands on the knees, the whole body drops on the beat. */
static inline void dance_bounce(Pose *p, float t)
{
    dance_zero(p);
    float a = sinf(t), dip = 0.5f - 0.5f * cosf(t), s2 = sinf(t * 2.0f);
    p->py = -MAT_Y - 0.05f - 0.12f * dip;
    p->torso = 22.0f + 8.0f * a;
    p->head = -12.0f - 4.0f * a;
    p->twist = 12.0f * s2; p->hipy = 14.0f * s2; p->bank = 5.0f * a;
    p->hip[0] = p->hip[1] = 42.0f + 16.0f * dip;
    p->kn[0] = p->kn[1] = 62.0f + 30.0f * dip;
    p->hroll[0] = p->hroll[1] = 10.0f + 7.0f * a;
    p->sh[0] = p->sh[1] = 56.0f + 16.0f * dip;
    p->roll[0] = p->roll[1] = 20.0f + 6.0f * a;
    p->el[0] = p->el[1] = 34.0f + 18.0f * dip;
}

/* Reggaeton / perreo: bent knees, hands braced on the thighs, hips rolling in a circle. */
static inline void dance_reggaeton(Pose *p, float t)
{
    dance_zero(p);
    float a = sinf(t), s2 = sinf(t * 2.0f), c2 = cosf(t * 2.0f);
    p->py = -MAT_Y - 0.07f - 0.055f * (0.5f + 0.5f * a);
    p->torso = 34.0f + 8.0f * a;
    p->head = -20.0f - 3.0f * a;
    p->twist = 18.0f * s2; p->hipy = 24.0f * s2; p->bank = 8.0f * c2;
    p->hip[0] = 36.0f + 16.0f * a; p->hip[1] = 36.0f - 16.0f * a;
    p->kn[0] = p->kn[1] = 58.0f + 14.0f * c2;
    p->hroll[0] = p->hroll[1] = 13.0f + 8.0f * s2;
    p->sh[0] = p->sh[1] = 44.0f;
    p->roll[0] = p->roll[1] = 24.0f + 8.0f * c2;
    p->el[0] = p->el[1] = 30.0f;
}

/* Exotic / strip-club sway: slow hip roll, arms up in the hair, back arch on the turn. */
static inline void dance_exotic(Pose *p, float t)
{
    dance_zero(p);
    float a = sinf(t), c = cosf(t), s2 = sinf(t * 2.0f);
    p->py = -MAT_Y - 0.025f - 0.035f * fabsf(a);
    p->torso = 4.0f + 9.0f * a;
    p->head = -8.0f - 6.0f * a;
    p->twist = 24.0f * a; p->hipy = 28.0f * s2; p->bank = 10.0f * c;
    p->sh[0] = 140.0f + 20.0f * a; p->sh[1] = 118.0f - 20.0f * a;
    p->roll[0] = p->roll[1] = 24.0f;
    p->el[0] = 106.0f + 20.0f * s2; p->el[1] = 92.0f - 20.0f * s2;
    p->hip[0] = 10.0f + 18.0f * a; p->hip[1] = 10.0f - 18.0f * a;
    p->kn[0] = 20.0f + 10.0f * fabsf(a); p->kn[1] = 20.0f + 10.0f * fabsf(c);
    p->hroll[0] = p->hroll[1] = 8.0f;
}

/* Pole work: one hand high on the pole, the other arm out, hips circle the bar and one leg lifts. */
static inline void dance_pole(Pose *p, float t)
{
    dance_zero(p);
    float a = sinf(t), c = cosf(t), s2 = sinf(t * 0.5f);
    float lift = a > 0 ? a : 0;
    p->torso = 16.0f + 10.0f * c;
    p->head = -10.0f + 5.0f * a;
    p->twist = 30.0f * s2; p->hipy = 38.0f * s2; p->bank = 14.0f * c;
    p->sh[1] = 172.0f; p->roll[1] = 6.0f; p->el[1] = 6.0f;        /* right hand high on the bar */
    p->sh[0] = 38.0f + 44.0f * a; p->roll[0] = 52.0f; p->el[0] = 76.0f + 28.0f * c;
    p->hip[0] = 16.0f + 28.0f * lift; p->hip[1] = 14.0f + 10.0f * (a < 0 ? -a : 0);
    p->kn[0] = 24.0f + 30.0f * lift; p->kn[1] = 22.0f + 12.0f * c;
    p->hroll[0] = p->hroll[1] = 10.0f + 6.0f * a;
    p->py = -MAT_Y - 0.04f + 0.05f * fabsf(a);
}

/* Street hooker idle: weight on one hip, hand on the hip, slow look up and down the road. */
static inline void dance_hooker(Pose *p, float t)
{
    dance_zero(p);
    float a = sinf(t * 0.55f), b = sinf(t * 0.31f + 1.0f);
    p->torso = 4.0f + 2.5f * a;
    p->head = -4.0f + 8.0f * b;
    p->twist = 12.0f + 10.0f * a; p->hipy = 18.0f + 6.0f * a; p->bank = 6.0f + 3.0f * a;
    p->sh[0] = 24.0f + 5.0f * a; p->roll[0] = 44.0f; p->el[0] = 104.0f;     /* left hand on hip */
    p->sh[1] = 14.0f + 8.0f * b; p->roll[1] = 12.0f; p->el[1] = 24.0f;
    p->hip[0] = 8.0f; p->hip[1] = -4.0f; p->kn[0] = 10.0f; p->kn[1] = 18.0f;
    p->py = -MAT_Y - 0.012f * fabsf(a);
}

static inline void dance_pose(Pose *p, int style, float t)
{
    style %= 4;
    if (style == 0) dance_jook(p, t);
    else if (style == 1) dance_bounce(p, t);
    else if (style == 2) dance_reggaeton(p, t);
    else dance_exotic(p, t);
}
#endif
