#include "motion.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#define NJ ((int)(sizeof(Pose) / sizeof(float)))
// joint index -> chain depth 0..3 (core, upper limb, lower limb, extremity). Pose layout: px py pz body torso head sh[2] roll[2] el[2] hip[2] hroll[2] kn[2]
static const unsigned char DEPTH[] = { 0, 0, 0, 0, 0, 2, 1, 1, 1, 1, 2, 2, 1, 1, 1, 1, 2, 2, 0, 0, 0 };
#define NJB 18
static const float DEG_S = 30.0f;               // library speeds are degrees per animation frame at 30 fps
static float rnd1(void) { return (rand() & 255) / 127.5f - 1.0f; }
float cam_shake;
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
void motion_reset(Motion *m) { memset(m, 0, sizeof *m); }
void motion_hit(Motion *m, float force)
{
    if (m->mass > 0.2f) force /= sqrtf(m->mass);              // heavier bodies whip less
    m->impact = force;
    // arms and head whip away from the blow, torso folds: the real clips peak fastest on the extremities.
    // The random kick is deliberately small: it is the difference between a sell and a body that waves in the air.
    for (int i = 5; i < NJB; i++) m->v[i] += rnd1() * force * (DEPTH[i] >= 2 ? 105.0f : 55.0f);
    m->v[4] += force * 70.0f; m->v[2] += rnd1() * force * 0.4f;
}
void motion_fall(Motion *m, float height, float speed)
{
    m->by = height; m->bv = -speed; m->impact = 1.0f; m->limp = 1.0f;     // knocked down: limbs go slack
    m->fallspd = speed;
    for (int i = 6; i < NJB; i++) m->v[i] += rnd1() * 220.0f;   // limbs flail on the way down
}
void motion_step(Motion *m, const Pose *tg, int cls, Pose *out)
{
    const float *t = (const float *)tg; float *c = m->cur; float dt = 1.0f / 60.0f;
    if (!m->init) { memcpy(c, t, sizeof(Pose)); m->init = 1; }
    if (cls < 0 || cls >= MC_N) cls = MC_IDLE;
    const MotCls *k = &MOTLIB[cls];
    if (cls != m->lastcls) { m->lastcls = cls; m->clst = 0; } else m->clst++;
    // speed limit: the fastest limb in real clips of this class (x1.8 headroom); stiffness grows with the class's speed
    float vmax = k->peak * DEG_S * 1.8f;
    /* An attack has to show its own keypose. A move is a short list of poses (wind-up, contact, follow-through); if the
     * springs are soft the limb is still on its way to the punch when the pose has already gone back to stance, and the
     * wrestler reads as waving his arms. Attack classes track their target hard and do not overshoot, so the wind-up is
     * held, the contact pose is reached and the follow-through is where the pose list puts it. Idle, hit and fall stay
     * loose, because those are supposed to flop. */
    int atk = (cls == MC_STRIKE || cls == MC_KICK || cls == MC_GRAPPLE || cls == MC_THROW || cls == MC_AERIAL || cls == MC_WHIP || cls == MC_PIN);
    float track = atk ? 2.6f : 1.0f;
    // anticipation/active/recovery: motion eases in until the class's peak moment, then releases (profile from the clips)
    float ph = (float)m->clst / (k->frames > 1 ? k->frames * 2.0f : 60.0f); if (ph > 1) ph = 1;
    int bin = (int)(ph * 7.99f); float act = 0.6f + k->prof[bin] * 6.0f; if (act > 2.2f) act = 2.2f;
    /* A fall is a rigid body tipping over: gravity accelerates the body angle (slowly at first, faster as it passes the tipping point),
     * the pelvis follows the geometry of a body pivoting about its feet, and the mat gives a bounce, not a stop. */
    int fallmode = m->phys && cls == MC_FALL && fabsf(t[3]) > 25.0f;
    if (fallmode) {
        float tgt = t[3], dir = tgt > 0 ? 1.0f : -1.0f, ang = c[3];
        if (!m->falling) { m->falling = 1; m->bumps = 0; if (fabsf(m->bpv) < 30.0f) m->bpv = dir * (50.0f + 130.0f * m->fallspd); }
        float prog = clampf(fabsf(ang) / fabsf(tgt), 0.0f, 1.0f);
        m->bpv += dir * (240.0f + 1500.0f * sinf(prog * 1.5708f)) * dt;
        ang += m->bpv * dt;
        if (dir * (ang - tgt) >= 0 && dir * m->bpv > 0) {                                  // the back hits the mat
            float vin = fabsf(m->bpv); ang = tgt;
            if (vin > 70.0f && m->bumps < 3) {
                m->bpv = -dir * vin * 0.24f; m->bumps++; m->impact = 1.0f;
                m->squat = fmaxf(m->squat, clampf(vin / 420.0f, 0.2f, 1.0f));
                for (int i = 6; i < NJB; i++) m->v[i] += rnd1() * vin * 0.9f;                 // limbs whip and splay on contact
                m->v[5] += dir * vin * 0.6f;                                                  // head snaps back
                m->ovz += (dir < 0 ? -1.0f : 1.0f) * vin * 0.004f;                            // and the body skids
                cam_shake = fmaxf(cam_shake, clampf(vin / 520.0f, 0.0f, 1.0f));
            } else m->bpv = 0;
        }
        c[3] = ang; m->v[3] = m->bpv;
        float pr = clampf(fabsf(ang) / fabsf(tgt), 0.0f, 1.0f);
        c[1] = t[1] * pr; m->v[1] = 0;                                                        // pelvis lowers with the tilt, never ahead of it
        c[2] = t[2] + dir * 0.42f * sinf(pr * 3.14159f); m->v[2] = 0;                         // and steps back / forward as he goes over
    } else if (m->falling) { m->falling = 0; m->bpv = 0; }
    for (int i = 0; i < NJ; i++) {
        if (fallmode && (i == 1 || i == 2 || i == 3)) continue;
        int d = DEPTH[i];
        // stiffness falls down the chain (hips/torso lead, hands lag) using the class's measured joint timing
        float w0 = (i < 3 ? 16.0f : 13.0f) * (1.0f - 0.10f * d) * (0.7f + 0.3f * act) * track;
        if (m->phys) { float ms = m->mass > 0.2f ? m->mass : 1.0f; w0 /= sqrtf(sqrtf(ms)); w0 *= (1.0f - 0.72f * m->limp) * (1.0f - 0.25f * m->tired); }   // heavy / limp / tired = slower springs
        float zeta = atk ? 0.92f : cls == MC_IDLE ? 0.95f : 0.72f;   // attacks arrive on the pose; loose classes still overshoot
        if (m->phys && m->limp > 0.05f && i >= 6 && i < NJB) zeta *= 0.55f;   // slack limbs swing on
        float a = w0 * w0 * (t[i] - c[i]) - 2 * zeta * w0 * m->v[i];
        m->v[i] += a * dt;
        float lim = (i < 3) ? 6.0f : vmax; if (m->v[i] > lim) m->v[i] = lim; if (m->v[i] < -lim) m->v[i] = -lim;
        c[i] += m->v[i] * dt;
    }
    /* inertia: the head and limbs lag behind the trunk's rotation and the pelvis's vertical motion, so a whip, a jump or a slam pulls them the way a body would */
    if (m->phys && m->pinit) {
        float bw = (c[3] - m->pbody) * 60.0f, ba = clampf((bw - m->pbw) * 60.0f, -4000.0f, 4000.0f);
        float py = c[1] + m->by, vy = (py - m->ppy) * 60.0f, ay = clampf((vy - m->pvy) * 60.0f, -60.0f, 60.0f);
        m->pbw = bw; m->pvy = vy; m->ppy = py;
        float g = 1.0f - 0.6f * m->limp * 0.0f;
        m->v[5] -= ba * dt * 0.55f * g;                                    // head
        for (int s2 = 0; s2 < 2; s2++) { m->v[6 + s2] -= ba * dt * 0.35f; m->v[8 + s2] += clampf(fabsf(bw) * 0.05f, 0.0f, 12.0f) * (s2 ? 1 : 1); m->v[6 + s2] += ay * dt * 20.0f; m->v[12 + s2] -= ay * dt * 7.0f; m->v[16 + s2] += clampf(ay, -40.0f, 40.0f) * dt * 9.0f; }
    }
    m->pbody = c[3]; if (!m->pinit) { m->pinit = 1; m->ppy = c[1]; m->pvy = 0; m->pbw = 0; }
    // the whole body staggers and slides: a spring on the root (loose while he is down, snappy standing) plus friction on the skid
    {
        float w = cls == MC_FALL ? 2.0f : 9.0f, z = cls == MC_FALL ? 1.2f : 0.38f;
        m->ovx += (-w * w * m->ox - 2 * z * w * m->ovx) * dt; m->ovz += (-w * w * m->oz - 2 * z * w * m->ovz) * dt; m->ovyaw += (-w * w * m->oyaw - 2 * z * w * m->ovyaw) * dt;
        m->ox += m->ovx * dt; m->oz += m->ovz * dt; m->oyaw += m->ovyaw * dt;
        m->ox = clampf(m->ox, -0.9f, 0.9f); m->oz = clampf(m->oz, -1.2f, 1.2f); m->oyaw = clampf(m->oyaw, -70.0f, 70.0f);
    }
    // ballistic drop with bounce (gravity, restitution ~0.28 from the slam/bump clips' vertical-speed ratio)
    if (m->by > 0 || m->bv != 0) {
        m->bv -= 9.8f * dt; m->by += m->bv * dt;
        if (m->by < 0) { m->by = 0; if (m->bv < -0.9f) { m->squat = fminf(1.0f, -m->bv * 0.35f); m->bv = -m->bv * 0.28f; for (int i = 6; i < NJB; i++) m->v[i] += rnd1() * 90.0f; } else m->bv = 0; }
    }
    memcpy(out, c, sizeof(Pose));
    out->py += m->by;
    out->px += m->ox; out->pz += m->oz; out->hipy += m->oyaw;
    if (m->phys && m->impact > 0.2f && !fallmode && !atk) { float k = m->impact; out->torso += k * 5.0f * sinf(frame * 1.7f); }   // the trunk shudders for a few frames after a blow
    if (m->phys) {
        // momentum lean and bank, landing squat, fatigue slouch, head counter-rotates so the eyes stay level
        out->torso += m->lean + m->tired * 9.0f; out->bank += m->bank; out->hipy += m->bank * 0.4f; out->head += m->tired * 8.0f - (m->lean + out->torso * 0.0f) * 0.4f;
        float sq = m->squat; if (sq > 0.01f) { out->kn[0] += sq * 38.0f; out->kn[1] += sq * 38.0f; out->hip[0] += sq * 18.0f; out->hip[1] += sq * 18.0f; out->torso += sq * 14.0f; out->py -= sq * 0.10f; }
        out->sh[0] -= m->lean * 0.5f; out->sh[1] -= m->lean * 0.5f;                              // arms trail the torso
        m->squat *= 0.90f; if (cls != MC_FALL && m->limp > 0) { m->limp -= 0.012f; if (m->limp < 0) m->limp = 0; }
        if (cls == MC_FALL && m->by <= 0 && m->limp < 0.35f) m->limp = 0.35f;                    // stays loose while down
    }
    // alive on his feet: bounce on the toes, guard hands drifting, head checking the opponent
    if (m->phys && (cls == MC_IDLE || cls == MC_TAUNT) && m->limp < 0.2f) {
        float bf = frame * 0.17f + m->mass * 3.0f, bb = sinf(bf), bs = sinf(bf * 0.5f + 1.0f);
        out->py += bb * 0.010f; out->kn[0] += bb * 3.0f; out->kn[1] -= bb * 3.0f; out->hip[0] += bb * 2.0f; out->hip[1] -= bb * 2.0f;
        out->sh[0] += bs * 4.0f; out->sh[1] -= bs * 4.0f; out->el[0] += bb * 4.0f; out->el[1] -= bb * 4.0f; out->head += sinf(bf * 0.31f) * 2.5f; out->twist += bs * 2.0f;
    }
    // weight shift: breathing and balance sway while standing
    if (cls == MC_IDLE) { out->torso += sinf(frame * 0.05f) * 0.8f; out->px += sinf(frame * 0.03f) * 0.004f; }
    if (m->impact > 0) m->impact -= 0.04f; else m->impact = 0;
    cam_shake *= 0.9f; if (cam_shake < 0.01f) cam_shake = 0;
}

void motion_phys(Motion *m, float x, float z, float yawdeg, float mass, float tired)
{
    if (mass > 0.2f) m->mass = mass; m->tired = tired < 0 ? 0 : tired > 1 ? 1 : tired;
    if (!m->phys) { m->phys = 1; m->prevx = x; m->prevz = z; m->prevyaw = yawdeg; m->vf = m->vs = m->lastvf = 0; return; }
    float yr = yawdeg * 0.0174533f, fx = sinf(yr), fz = cosf(yr);
    float dx = (x - m->prevx) * 60.0f, dz = (z - m->prevz) * 60.0f;                    // m/s
    float yd = yawdeg - m->prevyaw; while (yd > 180) yd -= 360; while (yd < -180) yd += 360;
    m->prevx = x; m->prevz = z; m->prevyaw = yawdeg;
    float vf = dx * fx + dz * fz, vs = dx * fz - dz * fx;
    m->vf += (vf - m->vf) * 0.25f; m->vs += (vs - m->vs) * 0.25f;
    float af = (m->vf - m->lastvf) * 60.0f; m->lastvf = m->vf;                         // m/s^2 along the facing
    float ms = m->mass > 0.2f ? m->mass : 1.0f, rootm = sqrtf(ms);
    float tl = m->vf * 1.6f + af * 0.9f * rootm; if (tl > 16) tl = 16; if (tl < -10) tl = -10;
    float tb = -yd * m->vf * 0.55f - m->vs * 2.0f; if (tb > 9) tb = 9; if (tb < -9) tb = -9;
    m->lean += (tl - m->lean) * 0.12f; m->bank += (tb - m->bank) * 0.12f;
    if (af < -7.0f && m->squat < 0.25f) m->squat = 0.25f;                                // hard brake: sink into the knees
}
void motion_hit_dir(Motion *m, float force, float bx, float bz, float yawdeg)
{
    float yr = yawdeg * 0.0174533f, fx = sinf(yr), fz = cosf(yr), L = sqrtf(bx * bx + bz * bz); if (L < 1e-4f) { motion_hit(m, force); return; }
    bx /= L; bz /= L; float bf = bx * fx + bz * fz, bs = bx * fz - bz * fx, ms = m->mass > 0.2f ? m->mass : 1.0f, k = force / sqrtf(ms);
    motion_hit(m, force * 0.6f);
    m->v[5] += bf * k * 300.0f;                       // head snaps along the blow
    m->v[4] += bf * k * 180.0f;                       // torso folds with it
    m->v[20] += bs * k * 150.0f;                      // sideways roll
    m->v[6] += bf * k * 220.0f; m->v[7] += bf * k * 220.0f;   // arms swing
    m->v[0] += bs * k * 1.2f; m->v[2] += bf * k * 1.2f;       // pelvis shoved
    m->ovz += bf * k * 1.7f; m->ovx += bs * k * 1.2f; m->ovyaw += bs * k * 260.0f;          // the whole body is shoved and twisted by the blow
    m->squat = fmaxf(m->squat, clampf(force * 0.35f, 0.0f, 0.5f));                           // knees buckle
    m->impact = fmaxf(m->impact, force);
    cam_shake = fmaxf(cam_shake, clampf(force * 0.35f, 0.0f, 0.5f));
    if (force > 0.7f) m->limp = fmaxf(m->limp, 0.5f);
}
