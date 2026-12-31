// ICW match engine (milestone 2 prototype): Steve vs Viper, one fall.
// Move lengths follow the SvR 2009 timing bands in DESIGN.md (strikes ~40 frames, grapples ~130, getups ~70).
#include "icw.h"
#include "motion.h"
#include "../../shared/wrestle_moves.h"
#include "../../shared/wrestle_rules.h"
#include <stdlib.h>
#include <string.h>
#pragma GCC optimize("Os")   // the entrance and match code share EWRAM with the town and the arcade

#include "ban_clear_bin.h"
#include "ban_1_bin.h"
#include "ban_2_bin.h"
#include "ban_3_bin.h"
#include "ban_kick_bin.h"
#include "ban_fight_bin.h"
#include "theme_python_bin.h"
#include "ban_rake_bin.h"
#include "ban_finready_bin.h"
#include "ban_rope_bin.h"
#include "ban_distract_bin.h"
#include "hud_genp_bin.h"
#include "font_big_bin.h"
#include "font_ui_bin.h"

#ifndef MOVE_Z
#ifdef MOVE_TEST
#define MOVE_Z 0.0f
#else
#define MOVE_Z -7.0f
#endif
#endif
#ifndef SPIRIT0
#define SPIRIT0 20
#endif
#define R15(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)

// ---------------------------------------------------------------- looks (CAST_LOOKS.md)
// ---------------------------------------------------------------- poses
static Pose P_LYINGFD, P_KICK, P_LARIAT, P_CARRY, P_SLAM, P_STAND, P_STANCE, P_WIND, P_PUNCH, P_HIT, P_LOCK, P_LIFT, P_FALL, P_LYING, P_SIT, P_KNEEL,
    P_COVER, P_TAUNT, P_STIFF, P_REFKNEEL, P_CLIMB, P_JABW, P_JAB, P_HOOKW, P_HOOK, P_KNEEW, P_KNEE, P_ROUNDW, P_ROUND, P_STOMP, P_STOMPU, P_ELBU, P_ELBD, P_DROPK, P_BLOCK, P_BOOTW, P_BOOT, P_SPEARW, P_SPEAR, P_LEGD,
    P_SWINGW, P_SWING,   // No DQ weapon swing
    P_KICKW, P_LARIATW, P_SELLB, P_STAG, P_DROPKW,   // chambered kick, cocked lariat, body-shot sell, off-balance sell, dropkick crouch
    P_APRON, P_STEP, P_ROPEA, P_ROPEB;   // ring entry: the apron, the steps, and the two halves of the step between the ropes

static Pose mk(void) { Pose p; memset(&p, 0, sizeof p); return p; }
#define PAIR(a, l, r) do { (a)[0] = (l); (a)[1] = (r); } while (0)

static void init_poses(void)
{
    P_STAND = mk(); PAIR(P_STAND.sh, 8, 8); PAIR(P_STAND.roll, 10, 10); PAIR(P_STAND.el, 12, 12); PAIR(P_STAND.hroll, 4, 4); PAIR(P_STAND.kn, 4, 4);
    P_STANCE = mk(); P_STANCE.torso = 10; P_STANCE.head = -8; P_STANCE.py = -0.05f;
    PAIR(P_STANCE.sh, 45, 40); PAIR(P_STANCE.roll, 18, 18); PAIR(P_STANCE.el, 95, 100);
    PAIR(P_STANCE.hip, 14, -6); PAIR(P_STANCE.hroll, 7, 7); PAIR(P_STANCE.kn, 18, 20);
    P_WIND = P_STANCE; P_WIND.torso = 2; P_WIND.sh[1] = 20; P_WIND.el[1] = 125; P_WIND.roll[1] = 30;
    P_PUNCH = P_STANCE; P_PUNCH.torso = 20; P_PUNCH.sh[1] = 90; P_PUNCH.el[1] = 4; P_PUNCH.roll[1] = 6;
    P_PUNCH.hip[0] = 24; P_PUNCH.kn[0] = 26; P_PUNCH.pz = 0.12f;
    P_HIT = P_STANCE; P_HIT.torso = -20; P_HIT.head = -28; PAIR(P_HIT.sh, 20, 25); PAIR(P_HIT.roll, 38, 38);
    PAIR(P_HIT.el, 30, 30); P_HIT.pz = -0.18f;
    P_LOCK = P_STANCE; P_LOCK.torso = 24; P_LOCK.head = 4; PAIR(P_LOCK.sh, 78, 78); PAIR(P_LOCK.roll, 8, 8);
    PAIR(P_LOCK.el, 62, 62); P_LOCK.py = -0.08f;
    P_LIFT = mk(); P_LIFT.torso = -14; P_LIFT.head = -22; PAIR(P_LIFT.sh, 165, 165); PAIR(P_LIFT.roll, 14, 14);
    PAIR(P_LIFT.el, 40, 40); PAIR(P_LIFT.hip, -4, -4); PAIR(P_LIFT.kn, 20, 20); P_LIFT.py = -0.06f;
    P_FALL = mk(); P_FALL.body = -90; P_FALL.py = -0.90f; PAIR(P_FALL.sh, 150, 150); PAIR(P_FALL.el, 25, 25);
    PAIR(P_FALL.hip, 12, 12); PAIR(P_FALL.kn, 14, 14); PAIR(P_FALL.roll, 10, 10);
    P_LYING = mk(); P_LYING.body = -90; P_LYING.py = -0.92f; P_LYING.head = 10;
    PAIR(P_LYING.sh, 20, 35); PAIR(P_LYING.roll, 55, 45); PAIR(P_LYING.el, 20, 10);
    PAIR(P_LYING.hip, 5, 10); PAIR(P_LYING.hroll, 14, 10); PAIR(P_LYING.kn, 10, 24);
    P_SIT = mk(); P_SIT.py = -0.90f; P_SIT.torso = 10; PAIR(P_SIT.sh, 10, 10); PAIR(P_SIT.roll, 30, 30);
    PAIR(P_SIT.el, 20, 20); PAIR(P_SIT.hip, 88, 80); PAIR(P_SIT.kn, 10, 30);
    P_KNEEL = mk(); P_KNEEL.py = -0.46f; P_KNEEL.torso = 18; P_KNEEL.head = -10; PAIR(P_KNEEL.sh, 30, 20);
    PAIR(P_KNEEL.roll, 20, 20); PAIR(P_KNEEL.el, 40, 40); PAIR(P_KNEEL.hip, 90, -15); PAIR(P_KNEEL.kn, 90, 105);
    P_COVER = mk(); P_COVER.body = 84; P_COVER.py = -0.70f; P_COVER.head = -30; PAIR(P_COVER.sh, 85, 85);
    PAIR(P_COVER.roll, 35, 35); PAIR(P_COVER.el, 25, 25); PAIR(P_COVER.hip, -8, -8); PAIR(P_COVER.kn, 25, 25);
    PAIR(P_COVER.hroll, 14, 14);
    P_TAUNT = P_STAND; P_TAUNT.head = -18; P_TAUNT.torso = -6; PAIR(P_TAUNT.sh, 170, 170); PAIR(P_TAUNT.roll, 24, 24);
    PAIR(P_TAUNT.el, 10, 10); PAIR(P_TAUNT.hroll, 10, 10);
    P_STIFF = mk(); PAIR(P_STIFF.sh, 60, 60); PAIR(P_STIFF.roll, 30, 30); PAIR(P_STIFF.el, 30, 30);
    PAIR(P_STIFF.hip, 10, 10); PAIR(P_STIFF.hroll, 8, 8);
    P_REFKNEEL = P_KNEEL; P_REFKNEEL.torso = 42; P_REFKNEEL.head = 10; P_REFKNEEL.sh[1] = 160; P_REFKNEEL.el[1] = 10;
    P_CLIMB = P_STAND; PAIR(P_CLIMB.sh, 70, 70); PAIR(P_CLIMB.el, 50, 50); PAIR(P_CLIMB.hip, 60, 0); PAIR(P_CLIMB.kn, 70, 10);
    P_CLIMB.torso = 15;
    // ring entry, the way a wrestler really does it: up the steel steps, stand on the apron, put one hand on the top
    // rope, step the lead leg over the middle rope and duck the head and shoulders under the top rope.
    P_STEP = P_CLIMB;                                    // climbing the steps: knees high, both hands out for balance
    P_APRON = mk(); P_APRON.torso = 2; P_APRON.head = -6; P_APRON.py = -0.02f;
    PAIR(P_APRON.sh, 152, 26); PAIR(P_APRON.roll, 12, 10); PAIR(P_APRON.el, 24, 14);
    PAIR(P_APRON.hip, 6, -8); PAIR(P_APRON.kn, 8, 12);
    P_ROPEA = mk(); P_ROPEA.torso = 52; P_ROPEA.head = 18; P_ROPEA.py = -0.12f;   // lead leg over, head going under
    PAIR(P_ROPEA.sh, 156, 92); PAIR(P_ROPEA.roll, 14, 26); PAIR(P_ROPEA.el, 18, 44);
    PAIR(P_ROPEA.hip, -10, 92); PAIR(P_ROPEA.hroll, 6, 12); PAIR(P_ROPEA.kn, 14, 22);
    P_ROPEB = P_ROPEA; P_ROPEB.torso = 30; P_ROPEB.head = 10; P_ROPEB.py = -0.06f;  // body through, trailing leg coming over
    PAIR(P_ROPEB.hip, 58, 26); PAIR(P_ROPEB.kn, 46, 22);
    PAIR(P_ROPEB.sh, 120, 60); PAIR(P_ROPEB.el, 40, 60);
    P_KICK = P_STANCE; P_KICK.torso = -12; P_KICK.hip[1] = 100; P_KICK.kn[1] = 6; P_KICK.hip[0] = -6; P_KICK.kn[0] = 12;
    PAIR(P_KICK.sh, 35, 30); PAIR(P_KICK.roll, 45, 40); PAIR(P_KICK.el, 30, 30); P_KICK.pz = 0.1f;
    P_LARIAT = P_STANCE; P_LARIAT.torso = 16; P_LARIAT.sh[1] = 88; P_LARIAT.roll[1] = 70; P_LARIAT.el[1] = 0;
    P_LARIAT.hip[0] = 30; P_LARIAT.kn[0] = 30; P_LARIAT.hip[1] = -20; P_LARIAT.pz = 0.25f;
    P_CARRY = P_STANCE; P_CARRY.torso = -6; PAIR(P_CARRY.sh, 100, 100); PAIR(P_CARRY.el, 75, 75); PAIR(P_CARRY.roll, 10, 10);
    PAIR(P_CARRY.kn, 22, 22); P_CARRY.py = -0.08f;
    P_LYINGFD = P_LYING; P_LYINGFD.body = 90; P_LYINGFD.head = -15; PAIR(P_LYINGFD.sh, 150, 140); PAIR(P_LYINGFD.roll, 30, 30);
    P_SLAM = P_KNEEL; P_SLAM.torso = 55; P_SLAM.head = 20; PAIR(P_SLAM.sh, 95, 95); PAIR(P_SLAM.el, 20, 20);
    // strike chain: jab (right) -> hook (left) -> knee -> roundhouse; twist/hip-yaw/bank carry the weight through each blow
    P_JABW = P_STANCE; P_JABW.twist = 14; P_JABW.hipy = 8; P_JABW.sh[1] = 25; P_JABW.el[1] = 125; P_JABW.torso = 4;
    P_JAB = P_PUNCH; P_JAB.twist = -20; P_JAB.hipy = -12; P_JAB.bank = 3; P_JAB.pz = 0.20f; P_JAB.sh[0] = 30; P_JAB.el[0] = 120;
    P_HOOKW = P_STANCE; P_HOOKW.twist = -18; P_HOOKW.hipy = -10; P_HOOKW.sh[0] = 55; P_HOOKW.roll[0] = 100; P_HOOKW.el[0] = 100; P_HOOKW.torso = 6;
    P_HOOK = P_STANCE; P_HOOK.twist = 32; P_HOOK.hipy = 16; P_HOOK.bank = -5; P_HOOK.sh[0] = 96; P_HOOK.roll[0] = 78; P_HOOK.el[0] = 50;
    P_HOOK.torso = 20; P_HOOK.pz = 0.22f; P_HOOK.sh[1] = 40; P_HOOK.el[1] = 120; P_HOOK.hip[1] = -10;
    P_KNEEW = P_STANCE; P_KNEEW.torso = 14; PAIR(P_KNEEW.sh, 75, 75); PAIR(P_KNEEW.el, 85, 85); P_KNEEW.py = -0.1f; P_KNEEW.hip[1] = 8;
    P_KNEE = P_STANCE; P_KNEE.torso = -10; P_KNEE.hip[1] = 102; P_KNEE.kn[1] = 112; P_KNEE.hip[0] = -4; P_KNEE.kn[0] = 8; PAIR(P_KNEE.sh, 95, 95);
    PAIR(P_KNEE.el, 80, 80); P_KNEE.pz = 0.26f; P_KNEE.py = 0.06f; P_KNEE.head = -4;
    P_ROUNDW = P_STANCE; P_ROUNDW.twist = -48; P_ROUNDW.hipy = -30; P_ROUNDW.torso = 12; PAIR(P_ROUNDW.sh, 50, 50); PAIR(P_ROUNDW.roll, 50, 50);
    PAIR(P_ROUNDW.kn, 40, 40); P_ROUNDW.py = -0.1f;
    P_ROUND = P_STANCE; P_ROUND.twist = 62; P_ROUND.hipy = 40; P_ROUND.bank = -16; P_ROUND.torso = -16; P_ROUND.hip[1] = 96; P_ROUND.kn[1] = 14;
    P_ROUND.hip[0] = -4; P_ROUND.kn[0] = 24; PAIR(P_ROUND.sh, 40, 40); PAIR(P_ROUND.roll, 72, 64); P_ROUND.pz = 0.12f; P_ROUND.py = 0.04f;
    // ground game
    P_STOMPU = P_STANCE; P_STOMPU.hip[1] = 78; P_STOMPU.kn[1] = 84; P_STOMPU.torso = -4; PAIR(P_STOMPU.sh, 30, 30); P_STOMPU.py = 0.04f;
    P_STOMP = P_STANCE; P_STOMP.hip[1] = 30; P_STOMP.kn[1] = 34; P_STOMP.torso = 20; PAIR(P_STOMP.sh, 50, 50); P_STOMP.py = -0.14f; P_STOMP.pz = 0.18f;
    P_ELBU = P_STAND; PAIR(P_ELBU.sh, 168, 168); PAIR(P_ELBU.roll, 22, 22); PAIR(P_ELBU.hip, 10, 10); PAIR(P_ELBU.kn, 24, 24); P_ELBU.torso = -6; P_ELBU.py = 0.12f;
    P_ELBD = P_KNEEL; P_ELBD.torso = 62; P_ELBD.head = 24; P_ELBD.sh[1] = 60; P_ELBD.el[1] = 120; P_ELBD.roll[1] = 8; P_ELBD.sh[0] = 40; P_ELBD.py = -0.5f; P_ELBD.pz = 0.3f;
    P_DROPK = mk(); P_DROPK.body = -72; P_DROPK.py = 0.30f; P_DROPK.hip[1] = 88; P_DROPK.kn[1] = 8; P_DROPK.hip[0] = 20; P_DROPK.kn[0] = 40; PAIR(P_DROPK.sh, 60, 60); PAIR(P_DROPK.roll, 50, 50); PAIR(P_DROPK.el, 30, 30); P_DROPK.head = 10;
    P_BOOTW = P_STANCE; P_BOOTW.torso = -4; P_BOOTW.hip[1] = 45; P_BOOTW.kn[1] = 70; PAIR(P_BOOTW.sh, 40, 35);
    P_BOOT = P_KICK; P_BOOT.torso = -18; P_BOOT.hip[1] = 112; P_BOOT.kn[1] = 2; P_BOOT.hip[0] = -8; P_BOOT.pz = 0.12f;
    P_SPEARW = P_STANCE; P_SPEARW.torso = 30; P_SPEARW.py = -0.18f; PAIR(P_SPEARW.sh, 30, 30); PAIR(P_SPEARW.el, 110, 110); PAIR(P_SPEARW.hip, 40, 10); PAIR(P_SPEARW.kn, 50, 20);
    P_SPEAR = mk(); P_SPEAR.torso = 55; P_SPEAR.head = -30; P_SPEAR.py = -0.12f; P_SPEAR.pz = 0.3f; PAIR(P_SPEAR.sh, 80, 80); PAIR(P_SPEAR.el, 20, 20); PAIR(P_SPEAR.roll, 12, 12); PAIR(P_SPEAR.hip, 55, -25); PAIR(P_SPEAR.kn, 20, 40);
    P_LEGD = P_DROPK; P_LEGD.body = -84; P_LEGD.py = -0.42f; P_LEGD.hip[1] = 25; P_LEGD.kn[1] = 4; P_LEGD.hip[0] = 5; P_LEGD.kn[0] = 10;
    P_BLOCK = P_STANCE; P_BLOCK.torso = 14; P_BLOCK.head = 8; PAIR(P_BLOCK.sh, 125, 125); PAIR(P_BLOCK.el, 128, 128); PAIR(P_BLOCK.roll, 24, 24);
    PAIR(P_BLOCK.kn, 32, 34); PAIR(P_BLOCK.hip, 18, -12); P_BLOCK.py = -0.1f; P_BLOCK.pz = -0.06f;
    // weapon swing: both hands up over the shoulder, then down across the rival
    P_SWINGW = P_STANCE; P_SWINGW.torso = -8; P_SWINGW.head = -12; PAIR(P_SWINGW.sh, 150, 158);
    PAIR(P_SWINGW.roll, 16, 14); PAIR(P_SWINGW.el, 55, 50); P_SWINGW.pz = -0.08f;
    P_SWING = P_STANCE; P_SWING.torso = 28; P_SWING.head = 10; PAIR(P_SWING.sh, 70, 84);
    PAIR(P_SWING.roll, 30, 10); PAIR(P_SWING.el, 20, 12); P_SWING.hip[0] = 24; P_SWING.kn[0] = 26; P_SWING.pz = 0.22f;
    // ---- readable move shapes (2026-12-10): every strike now has a wind-up, a contact pose and a follow-through,
    // and the man taking it sells the blow where it landed instead of snapping to one generic flinch.
    P_KICKW = P_STANCE; P_KICKW.torso = 8; P_KICKW.head = -6;      // the knee comes up and the foot is cocked behind it
    P_KICKW.hip[1] = 64; P_KICKW.kn[1] = 98; P_KICKW.hip[0] = -4; P_KICKW.kn[0] = 12;
    PAIR(P_KICKW.sh, 42, 36); PAIR(P_KICKW.roll, 22, 18); PAIR(P_KICKW.el, 100, 104); P_KICKW.pz = -0.04f;
    P_LARIATW = P_STANCE; P_LARIATW.torso = -4; P_LARIATW.head = -4;    // the arm is cocked back and out, chest open
    P_LARIATW.sh[1] = 26; P_LARIATW.roll[1] = 96; P_LARIATW.el[1] = 68;
    P_LARIATW.sh[0] = 46; P_LARIATW.roll[0] = 16; P_LARIATW.el[0] = 96;
    P_LARIATW.twist = -22; P_LARIATW.hipy = -14; P_LARIATW.hip[0] = 18; P_LARIATW.kn[0] = 24;
    P_SELLB = P_STANCE; P_SELLB.torso = 34; P_SELLB.head = 20;  // doubled over a body shot, hands to the ribs
    PAIR(P_SELLB.sh, 24, 28); PAIR(P_SELLB.roll, 12, 10); PAIR(P_SELLB.el, 72, 76);
    PAIR(P_SELLB.hip, 6, -4); PAIR(P_SELLB.kn, 28, 32); P_SELLB.py = -0.12f; P_SELLB.pz = -0.12f;
    P_STAG = P_STANCE; P_STAG.torso = -14; P_STAG.head = -22;   // off balance: leaning back, arms wide, one leg back
    PAIR(P_STAG.sh, 56, 60); PAIR(P_STAG.roll, 70, 66); PAIR(P_STAG.el, 30, 34);
    P_STAG.bank = 8; P_STAG.hip[1] = 16; P_STAG.kn[1] = 22; P_STAG.hip[0] = -10; P_STAG.kn[0] = 16;
    P_STAG.py = -0.04f; P_STAG.pz = -0.14f;
    P_DROPKW = P_STANCE; P_DROPKW.torso = 22; P_DROPKW.head = -6;  // crouched, arms back, ready to launch
    P_DROPKW.py = -0.18f; P_DROPKW.hip[0] = 30; P_DROPKW.kn[0] = 54; P_DROPKW.hip[1] = 8; P_DROPKW.kn[1] = 34;
    PAIR(P_DROPKW.sh, 18, 18); PAIR(P_DROPKW.roll, 20, 20); PAIR(P_DROPKW.el, 44, 44); P_DROPKW.pz = -0.06f;
}

// ---------------------------------------------------------------- wrestler state
enum { S_IDLE, S_STRIKE, S_HIT, S_LOCK_A, S_LOCK_D, S_SUPLEX_A, S_SUPLEX_D, S_DOWN, S_GETUP, S_COVER, S_PINNED,
       S_TAUNT, S_ENTER, S_WIN, S_KICK, S_LARIAT, S_KNOCK, S_FIN_A, S_FIN_D, S_CLIMB, S_CHAIN, S_GROUND, S_DROP, S_BLOCK, S_BOOT, S_SPEAR, S_TOPR,
       S_SUB_A, S_SUB_D, S_SWING, S_TOSS, S_TOSSED };

typedef struct {
    const Look *look;
    int id, alive;     // cast id, and 1 while he is still in the match (Rumble Royale)
    float x, z, yaw;
    float walk, speed;
    int state, t, dur;
    int health, spirit, hp_max;   // hp_max is the most health he can get back, and it drops as he takes damage
    int recent, recent_t;         // damage taken lately: a flurry right before a cover is what makes it stick
    int cool;          // AI / move cooldown
    Pose pose;
    Motion mo; int mstate;   // motion layer (render-side follow-through)
    float base;        // vertical offset (negative = on the arena floor)
    int run, combo, fin_ready, rake, fin, facedown, wantpin;
    int cn, mv, fdmg, chit, hit_done;   // strike-chain step, grapple direction, move damage override, chain hits landed, blow already landed
    int pairmv;               // the two-man move in progress: 0 slam, 1 DDT, 2 neckbreaker, 3 belly suplex, 4 chokeslam
    int sell;                 // which way the last blow was taken: 0 a shot to the head, 1 to the body, 2 a heavy hit
    int sub, esc;             // submission hold (0 arm bar, 1 leg lock, 2 sleeper) and the escape meter
    int wep, wep_hits, wep_slot, bleed;   // No DQ weapon: 1 chair, 2 stick; how many blows it has taken; blood
    int was_fin;              // this S_FIN pair is a finisher (for the cutaway replay)
    float fx0, fz0, fy0;      // where the two-man move started, for the replay
    float tx, tz, ox, oz;     // top-rope dive: start and target on the mat
} W;

#define NR 4            // wrestlers in the ring at once in a Rumble Royale
static W w[NR];         // 0 = the player, 1..NR-1 = the computer
static W ref;

static float wrap180(float a) { while (a > 180) a -= 360; while (a < -180) a += 360; return a; }
static float dist(const W *a, const W *b) { float dx = a->x - b->x, dz = a->z - b->z; return sqrtf(dx * dx + dz * dz); }
static int widx(const W *a) { return (int)(a - w); }
// the man this wrestler is fighting: the nearest live rival, so the same move code works for two or four in the ring
static W *nearest_rival(const W *a)
{
    W *best = NULL; float bd = 1e9f;
    for (int i = 0; i < NR; i++) {
        if (&w[i] == a || !w[i].alive) continue;
        float d = dist(a, &w[i]);
        if (d < bd) { bd = d; best = &w[i]; }
    }
    return best;
}
static float face_to(const W *a, const W *b) { return atan2f(b->x - a->x, b->z - a->z) * 57.2958f; }
static void turn_to(W *a, float yaw, float rate)
{
    float d = wrap180(yaw - a->yaw);
    if (d > rate) d = rate;
    if (d < -rate) d = -rate;
    a->yaw = wrap180(a->yaw + d);
}
static void set_state(W *a, int s, int dur) { a->state = s; a->t = 0; a->dur = dur; a->hit_done = 0; }
static int standing(const W *a) { return a->state == S_IDLE || a->state == S_STRIKE || a->state == S_TAUNT || a->state == S_HIT || a->state == S_KICK || a->state == S_LARIAT || a->state == S_CHAIN || a->state == S_BLOCK || a->state == S_BOOT || a->state == S_SPEAR || a->state == S_SWING; }
static int attacking(const W *a) { return a->state == S_STRIKE || a->state == S_CHAIN || a->state == S_KICK || a->state == S_LARIAT || a->state == S_DROP || a->state == S_BOOT || a->state == S_SPEAR || a->state == S_SWING; }
static int in_dir;   // direction held when a button is pressed: 0 none, 1 up, 2 down, 3 left, 4 right
/* ---- one move book: ds/shared/wrestle_moves.h, generated from the kit's W.MOVES (31 moves, 7 types) ----
 * The match holds no move numbers of its own. A pad picks a row, and the row gives the name, the length, the frame
 * the blow lands on, the damage and the pair pose. Grapples read by B + a direction: 0 slam, 1 DDT, 2 neckbreaker,
 * 3 suplex, 4 chokeslam. A row the match has no pose for has pose -1. */
static const WrestleMove *wmv(int type, int input)
{
    const WrestleMove *m = wm_by_input(type, input);
    return m ? m : wm_nth(type, 0);
}
static int wdur(const WrestleMove *m) { return m ? m->frames : 20; }
static int whit(const WrestleMove *m) { return m && m->hit ? m->hit : wdur(m) / 2; }
/* TNA Impact DS strike hit window (docs/research/tna2010/CODE_AND_ANIM.md): a strike record's fields[15..16] hold the
 * frames in which the blow can land (AttackJabLeftHigh_03 13..17, AttackSideSnapKick_01 16..21, AttackChop_01 25..31);
 * the game tests the hit every frame of that window and lands it once. The median width of the 130 strike records is
 * 8 frames, so a strike now stays live for HIT_WIN frames from its hit frame instead of one frame. */
int wr_hitwin = 8, wr_rev = 9, wr_guard = 22;   // hit window, reversal window, guard duration (frames)
static int in_hitwin(int t, int hit) { return wr_in_hitwin(t, hit, wr_hitwin); }
static const char *const SUB_NAME[3] = { "ARM BAR", "LEG LOCK", "SLEEPER HOLD" };   // UP+B, LEFT/RIGHT+B, DOWN+B on a downed rival
#define PAIR_TAIL 14     // frames the giver of a two-man move stays in it after it lands (SvR 2010: giver clip median 20 frames, taker 121)
#define DOWN_BASE 130    // taker's floor time after a two-man move (TNA Impact DS: lying idle 75 frames + get-up 55 = 130)
#define TOPR_DUR 130     // top-rope dive: climb, pose, fly, land at TOPR_HIT, then 70 frames down (TNA AerialCrossBody clip 60 frames)
#define TOPR_HIT 60      // frame of the dive when it lands on the downed rival
#define SUB_TAP 240      // frames a hold can be kept before the ref calls for the bell (In + Cyc + Wrench + Cyc)
#define SUB_ESCAPE 60    // escape meter the defender has to fill by mashing
#define SUB_MASH 6       // what one press of A or B is worth
/* TNA Impact DS submission holds are five-phase clip pairs (docs/research/tna2010/CODE_AND_ANIM.md): In (lock it in),
 * Cyc (hold loop), Wrench (tighten), Out (release) and Win (tap-out ending). Measured pairs: Arm Breaker In 85-99/84-99,
 * Cyc 65/65, Wrench 136/136, Out 100/100, Win 250/199-204; Knee Bar 70/70, 71/71, no Wrench clip, 60/60, 130/130;
 * Standing Sleeper 65/65, 62/62, 50/50, 67/67, 140/139. ICW's three holds copy those frames; the knee bar has no
 * wrench clip in TNA, so its Wrench phase uses the cyc length. */
typedef struct { u16 in, cyc, wrench, out, win; } SubHold;
static const SubHold SUB_HOLD[3] = {
    { 90, 65, 136, 100, 250 },   // 0 arm bar  = TNA Arm Breaker (SubGrndArmBreaker*)
    { 70, 71,  70,  60, 130 },   // 1 leg lock = TNA Knee Bar (SubGrndKneeBar*)
    { 65, 62,  50,  67, 140 },   // 2 sleeper  = TNA Standing Sleeper (SubStandSleeper*)
};
static int sub_ph, sub_tot;      // hold phase: 0 In, 1 Cyc, 2 Wrench, 3 Out, 4 Win; and frames since the hold started
static void try_submit(W *a, W *d);
static int rope_near(const W *p);
static void toss_out(W *a, W *d);

// Blend through a list of keyposes at given frames.
static void keys(Pose *out, int t, int n, const int *fr, const Pose *const *ps)
{
    if (t <= fr[0]) { *out = *ps[0]; return; }
    for (int i = 0; i < n - 1; i++)
        if (t <= fr[i + 1]) { pose_lerp(out, ps[i], ps[i + 1], (t - fr[i]) / (float)(fr[i + 1] - fr[i])); return; }
    *out = *ps[n - 1];
}

// ---------------------------------------------------------------- paired moves: one move, two bodies
/* A move is drawn from a frame anchored on the attacker. Both men get a pose built for that moment and the man taking
 * the move is placed where the move puts him, so a slam has a body coming off the mat, a chokehold has a hand on a
 * throat, and the man in the hold is bent the way the hold bends him. */
static float ss(float k) { if (k < 0) k = 0; if (k > 1) k = 1; return k * k * (3 - 2 * k); }

static void place_def(W *a, W *d, float dist, float side, float yaw_off)
{
    float r = a->yaw / 57.2958f, fx = sinf(r), fz = cosf(r), rx = cosf(r), rz = -sinf(r);
    d->x = a->x + fx * dist + rx * side;
    d->z = a->z + fz * dist + rz * side;
    d->yaw = wrap180(a->yaw + yaw_off);
}

// The attacker's pose, the victim's pose, and where the victim stands, for every two-man move.
static void pair_frame(W *att, W *def, int t)
{
    int mv = att->pairmv;
    Pose pa = P_KNEEL, pd = P_LYING;
    float dist = 0.55f, side = 0;
    if (mv == 0) {                                       // body slam: lift him across the chest and drop him
        if (t < 26) {                                    // collar and elbow, hands on each other
            pa = mk(); pa.torso = 6; pa.py = -0.06f;
            pa.sh[0] = 62; pa.sh[1] = 58; pa.roll[0] = 22; pa.roll[1] = 26; pa.el[0] = 88; pa.el[1] = 92;
            pa.hip[0] = 16; pa.kn[0] = 22; pa.hip[1] = -4; pa.kn[1] = 16;
            pd = pa; pd.torso = 10; pd.sh[0] = 58; pd.sh[1] = 62; pd.head = 6;
            dist = 0.50f;
        } else if (t < 62) {                             // hook the leg and stand up: he comes off his feet
            float k = ss((t - 26) / 36.0f);
            pa = mk(); pa.torso = 6 - 16 * k; pa.py = -0.10f + 0.06f * k;
            pa.sh[0] = 70 + 70 * k; pa.sh[1] = 68 + 72 * k; pa.el[0] = 90 - 40 * k; pa.el[1] = 92 - 42 * k;
            pa.roll[0] = 20; pa.roll[1] = 20; pa.hip[0] = 26 - 10 * k; pa.kn[0] = 34 - 14 * k;
            pd = mk(); pd.body = -90 * k; pd.py = -0.04f + 0.70f * k;
            pd.sh[0] = 118; pd.sh[1] = 112; pd.el[0] = 42; pd.el[1] = 48; pd.roll[0] = 30; pd.roll[1] = 26;
            pd.hip[0] = 18; pd.hip[1] = 26; pd.kn[0] = 46; pd.kn[1] = 38; pd.head = -18;
            dist = 0.50f - 0.22f * k;
        } else if (t < 80) {                             // and down across the mat
            float k = ss((t - 62) / 18.0f);
            pa = mk(); pa.torso = -10 + 44 * k; pa.py = -0.04f - 0.10f * k;
            pa.sh[0] = 140 - 40 * k; pa.sh[1] = 140 - 40 * k; pa.el[0] = 50; pa.el[1] = 50;
            pa.hip[0] = 16; pa.kn[0] = 20; pa.hip[1] = 6; pa.kn[1] = 16;
            pd = mk(); pd.body = -90; pd.py = 0.66f - 1.58f * k; pd.pz = 0.06f;
            pd.sh[0] = 118; pd.sh[1] = 112; pd.el[0] = 42; pd.el[1] = 48; pd.roll[0] = 30; pd.roll[1] = 26;
            pd.hip[0] = 18; pd.hip[1] = 26; pd.kn[0] = 46; pd.kn[1] = 38; pd.head = -18;
            dist = 0.28f + 0.92f * k;
        } else {                                         // the slam is in: he kneels, the man stays down
            pa = mk(); pa.py = -0.44f; pa.torso = 44; pa.head = 16;
            pa.sh[0] = 60; pa.sh[1] = 64; pa.el[0] = 40; pa.el[1] = 44; pa.roll[0] = 20; pa.roll[1] = 18;
            pa.hip[0] = 92; pa.hip[1] = 6; pa.kn[0] = 92; pa.kn[1] = 70;
            pd = P_LYING; pd.head = 12;
            dist = 1.20f;
        }
    } else if (mv == 1) {                                // snap DDT: head under the arm, dropped on his head
        if (t < 20) {
            pa = mk(); pa.torso = 22; pa.head = 6; pa.py = -0.04f;
            pa.sh[1] = 108; pa.roll[1] = 34; pa.el[1] = 58;          // right arm around the head
            pa.sh[0] = 54; pa.roll[0] = 24; pa.el[0] = 96;
            pa.hip[0] = 14; pa.kn[0] = 20; pa.hip[1] = -4; pa.kn[1] = 12;
            pd = mk(); pd.torso = 54; pd.head = 24; pd.py = -0.28f;
            pd.sh[0] = 34; pd.sh[1] = 30; pd.el[0] = 66; pd.el[1] = 70; pd.roll[0] = 28; pd.roll[1] = 24;
            pd.hip[0] = 26; pd.kn[0] = 40; pd.hip[1] = 18; pd.kn[1] = 34;
            dist = 0.46f;
        } else if (t < 46) {                             // he sits down and drives the head into the canvas
            float k = ss((t - 20) / 26.0f), e = k * k;
            pa = mk(); pa.body = -96 * e; pa.py = -0.04f - 0.86f * e; pa.torso = 22 * (1 - k);
            pa.sh[1] = 106 - 20 * k; pa.roll[1] = 34; pa.el[1] = 56;
            pa.sh[0] = 54; pa.roll[0] = 24; pa.el[0] = 96; pa.hip[0] = 14; pa.kn[0] = 20;
            pa.head = 10 + 30 * k;
            pd = mk(); pd.body = 96 * e; pd.py = -0.28f - 0.62f * e; pd.torso = 54 * (1 - k);
            pd.head = 24 + 10 * k;
            pd.sh[0] = 44; pd.sh[1] = 40; pd.el[0] = 30; pd.el[1] = 26; pd.roll[0] = 40; pd.roll[1] = 44;
            pd.hip[0] = 20; pd.kn[0] = 36; pd.hip[1] = 14; pd.kn[1] = 30;
            dist = 0.46f + 0.30f * k;
        } else {
            pa = P_LYING; pa.head = 6;
            pd = P_LYINGFD; pd.head = -8;
            dist = 0.74f;
        }
    } else if (mv == 2 || mv == 5) {                     // neckbreaker: dropped across the shoulder
        if (t < 20) {
            pa = mk(); pa.torso = 26; pa.head = 4; pa.py = -0.04f;
            pa.sh[1] = 112; pa.roll[1] = 30; pa.el[1] = 62;
            pa.sh[0] = 64; pa.roll[0] = 18; pa.el[0] = 88;
            pa.hip[0] = 18; pa.kn[0] = 24; pa.hip[1] = -4; pa.kn[1] = 14;
            pd = mk(); pd.torso = 44; pd.head = 18; pd.py = -0.24f;
            pd.sh[0] = 46; pd.sh[1] = 40; pd.el[0] = 74; pd.el[1] = 70; pd.roll[0] = 26; pd.roll[1] = 30;
            pd.hip[0] = 22; pd.kn[0] = 34; pd.hip[1] = 12; pd.kn[1] = 28;
            dist = 0.48f;
        } else if (t < 46) {
            float k = ss((t - 20) / 26.0f), e = k * k;
            pa = mk(); pa.body = -92 * e; pa.py = -0.04f - 0.86f * e; pa.torso = 26 * (1 - k);
            pa.sh[1] = 112; pa.roll[1] = 30; pa.el[1] = 62; pa.sh[0] = 64; pa.el[0] = 88; pa.roll[0] = 18;
            pd = mk(); pd.body = -86 * e; pd.py = -0.24f - 0.66f * e; pd.torso = 44 * (1 - k);
            pd.head = 18 - 44 * k; pd.sh[0] = 52; pd.sh[1] = 48; pd.el[0] = 40; pd.el[1] = 44;
            pd.roll[0] = 44; pd.roll[1] = 40; pd.hip[0] = 18; pd.kn[0] = 30;
            dist = 0.48f - 0.20f * k;
        } else {
            pa = P_LYING;
            pd = P_LYING;
            dist = 0.30f;
        }
    } else if (mv == 4) {                                // chokeslam: hand on the throat, up, and flat
        if (t < 26) {
            pa = mk(); pa.torso = 8; pa.py = -0.04f;
            pa.sh[1] = 84; pa.roll[1] = 34; pa.el[1] = 18; pa.head = -6;
            pa.sh[0] = 40; pa.roll[0] = 22; pa.el[0] = 90;
            pa.hip[0] = 12; pa.kn[0] = 18;
            pd = mk(); pd.torso = -10; pd.head = -18; pd.py = -0.04f;
            pd.sh[0] = 92; pd.sh[1] = 88; pd.el[0] = 104; pd.el[1] = 110; pd.roll[0] = 22; pd.roll[1] = 18;
            pd.hip[0] = 10; pd.kn[0] = 18; pd.hip[1] = -6; pd.kn[1] = 14;
            dist = 0.52f;
        } else if (t < 70) {                             // off his feet, hands on the wrist, legs kicking
            float k = ss((t - 26) / 44.0f), kick = sinf(t * 0.45f);
            pa = mk(); pa.torso = 8; pa.py = -0.04f + 0.04f * k;
            pa.sh[1] = 88; pa.roll[1] = 32; pa.el[1] = 10;
            pa.sh[0] = 44; pa.roll[0] = 20; pa.el[0] = 88; pa.head = -8;
            pd = mk(); pd.body = -8 * k; pd.py = -0.04f + 0.90f * k; pd.head = -20;
            pd.sh[0] = 88 + kick * 10; pd.sh[1] = 84 - kick * 10; pd.el[0] = 108; pd.el[1] = 112;
            pd.roll[0] = 20; pd.roll[1] = 16;
            pd.hip[0] = 24 + kick * 16; pd.hip[1] = 18 - kick * 16;
            pd.kn[0] = 54 + kick * 14; pd.kn[1] = 46 - kick * 14;
            dist = 0.52f + 0.06f * k;
        } else if (t < 88) {                             // and driven flat into the mat
            float k = ss((t - 70) / 18.0f), e = k * k;
            pa = mk(); pa.torso = 8 + 26 * k; pa.py = -0.04f;
            pa.sh[1] = 88 - 40 * k; pa.roll[1] = 32; pa.el[1] = 10 + 20 * k;
            pa.sh[0] = 44; pa.el[0] = 88; pa.roll[0] = 20;
            pd = mk(); pd.body = -8 - 82 * e; pd.py = 0.86f - 1.76f * e; pd.head = -20;
            pd.sh[0] = 118; pd.sh[1] = 112; pd.el[0] = 36; pd.el[1] = 40; pd.roll[0] = 30; pd.roll[1] = 26;
            pd.hip[0] = 18; pd.hip[1] = 24; pd.kn[0] = 44; pd.kn[1] = 38;
            dist = 0.58f + 0.55f * k;
        } else {
            pa = mk(); pa.py = -0.44f; pa.torso = 40; pa.head = 14;
            pa.sh[0] = 56; pa.sh[1] = 60; pa.el[0] = 44; pa.el[1] = 46;
            pa.hip[0] = 92; pa.hip[1] = 6; pa.kn[0] = 92; pa.kn[1] = 70;
            pd = P_LYING; pd.head = 10;
            dist = 1.13f;
        }
    } else {                                             // belly-to-belly suplex: turned over in the air
        if (t < 30) {                                    // waist lock, chest to back
            pa = mk(); pa.torso = 16; pa.py = -0.06f;
            pa.sh[0] = 96; pa.sh[1] = 92; pa.roll[0] = 8; pa.roll[1] = 8; pa.el[0] = 62; pa.el[1] = 58;
            pa.hip[0] = 24; pa.kn[0] = 30; pa.hip[1] = 6; pa.kn[1] = 20;
            pd = mk(); pd.torso = 12; pd.py = -0.06f;
            pd.sh[0] = 88; pd.sh[1] = 92; pd.el[0] = 70; pd.el[1] = 66; pd.roll[0] = 10; pd.roll[1] = 10;
            pd.hip[0] = 20; pd.kn[0] = 26; pd.hip[1] = 4; pd.kn[1] = 18;
            dist = 0.44f;
        } else if (t < 58) {                             // lifted off his feet and turned over
            float k = ss((t - 30) / 28.0f);
            pa = mk(); pa.torso = 16 - 26 * k; pa.py = -0.06f + 0.02f * k;
            pa.sh[0] = 96; pa.sh[1] = 92; pa.el[0] = 58; pa.el[1] = 54; pa.roll[0] = 8; pa.roll[1] = 8;
            pa.hip[0] = 24 - 8 * k; pa.kn[0] = 30 - 8 * k; pa.hip[1] = 6; pa.kn[1] = 20;
            pd = mk(); pd.body = 20 + 130 * k; pd.py = -0.06f + 0.98f * k;
            pd.sh[0] = 118; pd.sh[1] = 114; pd.el[0] = 40; pd.el[1] = 44; pd.roll[0] = 30; pd.roll[1] = 26;
            pd.hip[0] = 16; pd.hip[1] = 22; pd.kn[0] = 42; pd.kn[1] = 36;
            dist = 0.44f - 0.28f * k;
        } else if (t < 86) {                             // over the top and onto his back
            float k = ss((t - 58) / 28.0f), e = k * k;
            pa = mk(); pa.torso = -10; pa.py = -0.04f;
            pa.sh[0] = 96; pa.sh[1] = 92; pa.el[0] = 58; pa.el[1] = 54;
            pa.hip[0] = 16; pa.kn[0] = 22;
            pd = mk(); pd.body = 150 + 120 * e; pd.py = 0.92f - 1.84f * e;
            pd.sh[0] = 118; pd.sh[1] = 114; pd.el[0] = 40; pd.el[1] = 44; pd.roll[0] = 30; pd.roll[1] = 26;
            pd.hip[0] = 16; pd.hip[1] = 22; pd.kn[0] = 42; pd.kn[1] = 36;
            dist = 0.16f + 1.09f * k;
        } else {
            pa = P_STANCE;
            pd = P_LYING;
            dist = 1.25f;
        }
    }
    att->pose = pa;
    def->pose = pd;
    // once the giver has left the move the taker sells the rest where he is, not carried by the giver's position
    if (att->state == S_FIN_A || att->state == S_SUPLEX_A) place_def(att, def, dist, side, 180);
}

// The three submission holds: the man in the hold is put where the hold puts him, and both bodies sell it.
static void hold_frame(W *a, W *d)
{
    float br = sinf(frame * 0.25f);
    Pose pa, pd;
    if (a->sub == 2) {                                   // sleeper hold: behind him, forearm under the chin
        pa = mk(); pa.py = -0.04f; pa.torso = 16; pa.head = 8;
        pa.sh[0] = 104; pa.roll[0] = 26; pa.el[0] = 52;          // left hand on the back of his head
        pa.sh[1] = 88 + br * 2; pa.roll[1] = 74; pa.el[1] = 4;    // right forearm across the throat
        pa.hip[0] = 12; pa.kn[0] = 16; pa.hip[1] = -6; pa.kn[1] = 10;
        pd = mk(); pd.py = -0.50f; pd.torso = 12; pd.head = -26; pd.body = -6;
        pd.sh[0] = 86 + br * 10; pd.sh[1] = 82 - br * 8;          // clawing at the arm
        pd.el[0] = 96; pd.el[1] = 104; pd.roll[0] = 18; pd.roll[1] = 22;
        pd.hip[0] = 96; pd.hip[1] = 88; pd.kn[0] = 118; pd.kn[1] = 112;
        pd.hroll[0] = 8; pd.hroll[1] = 8;
    } else if (a->sub == 0) {                            // arm bar: on his back, the arm pulled straight
        pa = mk(); pa.py = -0.44f; pa.torso = 34; pa.head = 10;
        pa.sh[0] = 84; pa.roll[0] = 30; pa.el[0] = 16;
        pa.sh[1] = 92; pa.roll[1] = 24; pa.el[1] = 22;
        pa.hip[0] = 92; pa.hip[1] = 10; pa.kn[0] = 92; pa.kn[1] = 70;
        pd = mk(); pd.body = -90; pd.py = -0.92f; pd.head = 16; pd.pz = 0.10f;
        pd.sh[1] = 16; pd.roll[1] = 88; pd.el[1] = 4;             // the held arm, out straight
        pd.sh[0] = 30 + br * 6; pd.roll[0] = 46; pd.el[0] = 60;
        pd.hip[0] = 12; pd.hip[1] = 22; pd.kn[0] = 16; pd.kn[1] = 30;
    } else {                                             // leg lock: the knee barred over the thigh
        pa = mk(); pa.py = -0.46f; pa.torso = 38; pa.head = 14;
        pa.sh[0] = 66; pa.sh[1] = 74; pa.el[0] = 34; pa.el[1] = 30; pa.roll[0] = 22; pa.roll[1] = 20;
        pa.hip[0] = 94; pa.hip[1] = 8; pa.kn[0] = 96; pa.kn[1] = 74;
        pd = mk(); pd.body = -90; pd.py = -0.92f; pd.head = 22; pd.pz = 0.08f;
        pd.hip[1] = 54 + br * 6; pd.kn[1] = 120; pd.hip[0] = 6; pd.kn[0] = 10;
        pd.sh[0] = 34; pd.sh[1] = 30; pd.el[0] = 78; pd.el[1] = 82; pd.roll[0] = 24; pd.roll[1] = 20;
    }
    if (sub_ph == 2) { pd.torso += 8; pd.head -= 8; }          // Wrench: he bends him a little further
    if (sub_ph == 4) { float tap = sinf(frame * 0.9f); pd.sh[0] = 30 + 50 * (tap > 0 ? tap : 0); pd.el[0] = 20; }   // Win: he slaps the mat
    if (sub_ph == 3) {                                         // Out: he lets go and stands back up; the other man is free
        pa = mk(); pa.py = -0.16f; pa.torso = 16; pa.head = -4;
        pa.sh[0] = 40; pa.sh[1] = 44; pa.el[0] = 60; pa.el[1] = 56; pa.roll[0] = 20; pa.roll[1] = 20;
        pa.hip[0] = 40; pa.kn[0] = 56; pa.hip[1] = 10; pa.kn[1] = 30;
        pd = a->sub == 2 ? P_KNEEL : P_LYING;
    }
    float k = (sub_ph == 0 || sub_ph == 3) ? 0.2f : 0.35f;
    pose_lerp(&a->pose, &a->pose, &pa, k);
    pose_lerp(&d->pose, &d->pose, &pd, k);
}

static void walk_pose(W *a)
{
    Pose p = P_STANCE;
    float s = sinf(a->walk), amp = a->speed > 0.005f ? 1.0f : 0.0f;
    p.hip[0] += 26 * s * amp; p.hip[1] -= 26 * s * amp;
    p.kn[0] += (s < 0 ? -s * 34 : 4) * amp; p.kn[1] += (s > 0 ? s * 34 : 4) * amp;
    p.sh[0] -= 14 * s * amp; p.sh[1] += 14 * s * amp;
    p.py += -fabsf(s) * 0.03f * amp + sinf(frame * 0.08f) * 0.008f;     // bob + breathing
    if (a->run && amp > 0) {
        p.torso += 14; p.hip[0] += 16 * s; p.hip[1] -= 16 * s; p.sh[0] -= 20 * s; p.sh[1] += 20 * s;
        p.el[0] = p.el[1] = 80; p.py -= fabsf(s) * 0.03f;
    }
    p.torso += sinf(frame * 0.08f) * 1.5f;
    if (a->wep) {                                      // weapon in the hand: the right arm stays up, so the chair or
        p.sh[0] = 126; p.roll[0] = 20; p.el[0] = 66;   // the stick rests over the shoulder and never sits in the body
        p.torso -= 3; p.twist += 4;
    }
    pose_lerp(&a->pose, &a->pose, &p, 0.35f);
}

// ---------------------------------------------------------------- taunts
// Every wrestler has his or her own taunt: a short loop of pose changes driven by the taunt timer.
static void taunt_pose(const W *a, Pose *o)
{
    float s = sinf(a->t * 0.15f), s2 = sinf(a->t * 0.075f);
    Pose p = P_STANCE;
    switch (a->id) {
    case C_STEVE:                            // both arms up in a V, swaying, a foot stamping
        p = P_TAUNT;
        p.sh[0] = p.sh[1] = 164 + 8 * s; p.roll[0] = 30; p.roll[1] = 38; p.el[0] = p.el[1] = 8;
        p.head = -22; p.bank = 6 * s; p.hipy = 8 * s; p.kn[1] = 18 + (s < 0 ? -s * 20 : 0);
        break;
    case C_AUSTIN:                           // double biceps, twisting side to side
        p.torso = -4; p.head = -10;
        p.sh[0] = p.sh[1] = 94; p.roll[0] = p.roll[1] = 66; p.el[0] = p.el[1] = 118;
        p.twist = 26 * s2; p.hipy = 14 * s2; p.kn[0] = p.kn[1] = 12;
        break;
    case C_VIPER:                            // one hand beckons, the other sits on the hip
        p.torso = 8; p.head = -8;
        p.sh[0] = 88 + 16 * s; p.roll[0] = 34; p.el[0] = 96 - 30 * s;
        p.sh[1] = 20; p.roll[1] = 46; p.el[1] = 110; p.twist = 8 * s2;
        break;
    case C_JOE:                              // headbang: fists down, chest to the knees
        p.torso = 30 + 26 * s; p.head = 16 + 16 * s;
        p.sh[0] = p.sh[1] = 40 - 18 * s; p.el[0] = p.el[1] = 30; p.roll[0] = p.roll[1] = 22;
        p.hip[0] = p.hip[1] = 20; p.kn[0] = p.kn[1] = 26; p.py = -0.10f - 0.05f * s;
        break;
    case C_MICHELLE:                         // hands on the hips, hip sway
        p.torso = -2; p.head = -12;
        p.sh[0] = p.sh[1] = 26; p.roll[0] = p.roll[1] = 58; p.el[0] = p.el[1] = 96;
        p.hipy = 16 * s; p.bank = 8 * s; p.hip[1] = 8 + 10 * s; p.kn[1] = 14;
        break;
    case C_DANNY:                            // beats his chest with alternating fists
        p.torso = 4;
        p.sh[0] = 62 + 40 * (s > 0 ? s : 0); p.el[0] = 30; p.roll[0] = 44;
        p.sh[1] = 62 + 40 * (s < 0 ? -s : 0); p.el[1] = 30; p.roll[1] = 44;
        p.head = -6; p.twist = 10 * s2; p.kn[0] = p.kn[1] = 16;
        break;
    case C_REBECCA:                          // claps over the head, then throws the arms wide
        p.sh[0] = p.sh[1] = 150; p.el[0] = p.el[1] = 10 + 40 * (0.5f - 0.5f * s);
        p.roll[0] = 10; p.roll[1] = 26; p.head = -16; p.bank = 4 * s2;
        break;
    case C_CLIFF:                            // points at the crowd, then a fist pump
        p.sh[0] = 104 + 30 * s; p.el[0] = 12; p.roll[0] = 16;
        p.sh[1] = 96 + 30 * s; p.el[1] = 16; p.roll[1] = 22;
        p.torso = -6; p.head = -12; p.py = 0.03f * (s > 0 ? s : 0);
        break;
    case C_SQUID:                            // windmills both arms
        p.sh[0] = 90 + 60 * s; p.el[0] = 20; p.roll[0] = 30 + 30 * s2;
        p.sh[1] = 90 - 60 * s; p.el[1] = 20; p.roll[1] = 30 - 30 * s2;
        p.head = -14; p.hip[1] = 10 + 8 * s; p.kn[1] = 20;
        break;
    case C_VANE:                             // slow bow with the arms folded on the chest
        p.torso = 42 + 10 * s2; p.head = 20;
        p.sh[0] = p.sh[1] = 40; p.roll[0] = p.roll[1] = 96; p.el[0] = p.el[1] = 120; p.py = -0.06f;
        break;
    case C_THIEF:                            // crouches and rubs his hands together
        p.torso = 34; p.head = -4;
        p.sh[0] = p.sh[1] = 56; p.el[0] = p.el[1] = 92 + 16 * s; p.roll[0] = p.roll[1] = 30;
        p.hip[0] = p.hip[1] = 36; p.kn[0] = p.kn[1] = 48; p.py = -0.22f;
        break;
    case C_MONTE:                            // hands on the hips, leans back and laughs
        p.torso = -14; p.head = -26 + 6 * s;
        p.sh[0] = p.sh[1] = 18; p.roll[0] = p.roll[1] = 70; p.el[0] = p.el[1] = 104;
        p.py = 0.02f; p.bank = 3 * s; p.twist = 4 * s2;
        break;
    case C_HEATHER:                          // dance: arms up, hips side to side
        p.sh[0] = p.sh[1] = 150; p.el[0] = p.el[1] = 30; p.roll[0] = 20 + 20 * s; p.roll[1] = 20 - 20 * s;
        p.hipy = 18 * s; p.bank = 10 * s; p.head = -8; p.kn[0] = 10 + 6 * s2;
        break;
    case C_DEX:                              // pose down: arms wide, then a front double biceps
        p.torso = -6;
        p.sh[0] = 92 + 10 * s; p.roll[0] = 30 + 60 * (0.5f + 0.5f * s2); p.el[0] = 40;
        p.sh[1] = 92 + 10 * s; p.roll[1] = 30 + 60 * (0.5f - 0.5f * s2); p.el[1] = 40;
        p.head = -10; p.kn[0] = p.kn[1] = 14;
        break;
    case C_CAW:                              // the player's own taunt follows the chosen finisher
        if (caw_fin == 1) {                  // fists up, shaking them
            p.sh[0] = p.sh[1] = 120; p.el[0] = p.el[1] = 100; p.roll[0] = p.roll[1] = 70;
            p.head = -14; p.torso = -4; p.twist = 10 * s;
        } else if (caw_fin == 2) {           // both arms out, like a snake
            p.sh[0] = p.sh[1] = 100; p.el[0] = p.el[1] = 8; p.roll[0] = p.roll[1] = 62;
            p.twist = 18 * s; p.hipy = 8 * s; p.head = -10;
        } else {                             // both arms up, slowly
            p.sh[0] = p.sh[1] = 158 + 10 * s; p.el[0] = p.el[1] = 12; p.roll[0] = 26; p.roll[1] = 34;
            p.head = -18; p.bank = 5 * s;
        }
        break;
    default:                                 // the referee and anyone else
        p = P_TAUNT; p.sh[0] = p.sh[1] = 168 + 6 * s; p.head = -18;
        break;
    }
    *o = p;
}

// ---------------------------------------------------------------- referee and the count
int skip_player_entrance;
static int pin_count, pin_kick, mash, match_over, banner_shown = -1, ban_timer, player_id, opp_id, ref_distracted, ref_timer, won;
static int hit_stop;            // frames the picture holds on a landing blow
static float cam_jolt;          // camera shake, set by thud(), decays in cam_follow()
static int dbg_stops, dbg_last;  // MOVE_TEST readout only
static int pin_esc, pin_mash_seen, pins_taken[NR];   // pin_esc: frames the man on the mat has left to kick out
static u16 *sub;
int match_type;                       // MT_SINGLES, MT_NODQ, MT_RUMBLE, MT_CAGE, MT_LMS (set by the caller)
/* Story matches ramp up: chapter 1 is a warm-up and chapter 8 is a main event. The story engine sets match_level to
 * the chapter index (0..7); -1 is a one-off match, which keeps the old balance (level 3, the middle of the curve). */
int match_level = -1;
int match_diff = 1;                                    // 0 easy, 1 normal, 2 hard: picked on the match screen
static int base_skill(void) { int l = match_level < 0 ? 2 : match_level; return l > 7 ? 7 : l; }   // a one-off starts a little below the story's middle
static int cpu_skill(void) { int l = base_skill() + (match_diff - 1) * 2; return l < 0 ? 0 : l > 7 ? 7 : l; }
/* Difficulty is the rival's sharpness and his rate of damage. A one-off match on NORMAL is 100% and skill 3, still
 * the story's middle; EASY is skill 1 and 88%, HARD is skill 5 and 112%. The chapter still ramps inside that. */
static int cpu_pct(void) { return 100 + (base_skill() - 3) * 5 + (match_diff - 1) * 12; }
const char *const MATCH_TYPE_NAME[MT_COUNT] = { "SINGLES", "NO DISQUALIFICATION", "RUMBLE ROYALE", "STEEL CAGE", "LAST MAN STANDING" };
static int falls[2], lms_count, lms_t, lms_down = -1, lms_mash, climb[2], win_idx, lms_downs[2];
static int exit_sx, exit_sg;          // the side the winner leaves the ring by, and which way
static void end_match(int winner_idx, const char *how);
static void rumble_clock(u16 *fb);

// ---------------------------------------------------------------- the three ICW titles
/* belt_holder[] and player_belts live in world.c and are saved by caw.c. A title changes hands only in a
 * singles match, and only between two wrestlers who are allowed to hold it: the Women's Title needs two
 * women, the World and Extreme Titles have no rule. */
static int title_belt;          // the belt on the line in this match, -1 for none
static int belt_ok(int b, int a, int c)
{
    if (b == BELT_WOMENS) return cast_fem(a) && cast_fem(c);
    return 1;
}
static int belt_on_line(int a, int c)
{
    for (int b = 0; b < BELT_COUNT; b++) {
        int h = belt_holder[b];
        if (h < 0) continue;
        if ((h == a || h == c) && belt_ok(b, a, c)) return b;
    }
    return -1;
}
static void reverse_lock(W *me, W *them);

static void banner(int id)
{
    static const u8 *bans[17] = { ban_clear_bin, ban_1_bin, ban_2_bin, ban_3_bin, ban_kick_bin, ban_clear_bin, ban_clear_bin, ban_fight_bin,
                                  ban_clear_bin, ban_clear_bin, ban_clear_bin, ban_clear_bin, ban_rake_bin, ban_finready_bin,
                                  ban_rope_bin, ban_distract_bin, ban_clear_bin };
    if (id >= 9 || id == 4) ban_timer = 80;
    if (id == banner_shown) return;
    banner_shown = id;
    const u16 *src = (const u16 *)bans[id];
    for (int y = 0; y < 56; y++)
        dmaCopy(src + y * 192, sub + (64 + y) * 256 + 32, 192 * 2);
}

static void bars(void)
{
    if (player_belts) {                                  // the gold you are carrying, printed under the bars
        char c[48]; strcpy(c, "CHAMPION: ");
        for (int b = 0; b < BELT_COUNT; b++)
            if (player_belts & BIT(b)) {
                if (c[10]) strcat(c, " + ");
                strcat(c, b == BELT_WOMENS ? "WOMEN'S" : b == BELT_EXTREME ? "EXTREME" : "WORLD");
            }
        fill_rect(sub, 4, 116, 252, 127, RGB15(2, 2, 6));   // between the move hints and the touch buttons
        draw_text_c(sub, font_ui_bin, 128, 118, c, RGB15(31, 26, 6));
    } else if (movein >= 0) {                            // the person in your corner, said in words too
        char c[48]; sprintf(c, "%s IS AT RINGSIDE", npc_name_at(movein));
        fill_rect(sub, 4, 116, 252, 127, RGB15(2, 2, 6));
        draw_text_c(sub, font_ui_bin, 128, 118, c, RGB15(26, 20, 31));
    }
#ifdef MOVE_TEST
    {   /* test readout: how many blows held the picture, and how hard the camera is ringing now */
        char d[40]; sprintf(d, "S%d J%d L%d FREEZE %d", dbg_stops, (int)(cam_jolt * 100), dbg_last, hit_stop);
        fill_rect(sub, 4, 106, 252, 126, RGB15(2, 2, 6));
        draw_text(sub, font_ui_bin, 8, 110, d, RGB15(31, 26, 6));
    }
#endif
    if (match_type == MT_RUMBLE) {                       // up to four fighters: one bar each, stacked left of the HUD
        for (int i = 0; i < NR; i++) {
            if (!w[i].alive) continue;
            int y0 = 33 + i * 8, hw = w[i].health * 62 / 100;
            for (int y = y0; y < y0 + 5; y++)
                for (int x = 0; x < 62; x++) {
                    u16 full = w[i].health > 60 ? RGB15(8, 28, 10) : w[i].health > 30 ? RGB15(31, 22, 4) : RGB15(31, 8, 6);
                    u16 c = x < hw ? full : RGB15(5, 1, 2);
                    if (y == y0 && x < hw) c = RGB15(31, 31, 24);
                    sub[y * 256 + 58 + x] = c | BIT(15);
                }
        }
        rumble_clock(sub);                               // countdown to the next man down the ramp
        return;
    }
    if (w[0].fin_ready) {
        fill_rect(sub, 56, 57, 128, 67, RGB15(26, 18, 4));
        draw_text_c(sub, font_ui_bin, 92, 58, "FINISHER READY", RGB15(31, 26, 8));
    }
    if (match_type != MT_RUMBLE) {                        // pause tab at the bottom-left corner
        fill_rect(sub, 4, 176, 58, 190, RGB15(12, 12, 20));
        draw_text_c(sub, font_ui_bin, 31, 178, "PAUSE", RGB15(26, 28, 31));
    }
    for (int i = 0; i < 2; i++) {
        int x0 = (i == 0 ? 4 : 130) + 54;
        int hw = w[i].health * 62 / 100, sw = w[i].spirit * 62 / 100;
        for (int y = 35; y < 43; y++)
            for (int x = 0; x < 62; x++) {
                u16 full = w[i].health > 60 ? RGB15(8, 28, 10) : w[i].health > 30 ? RGB15(31, 22, 4) : RGB15(31, 8, 6);
                u16 c = x < hw ? full : RGB15(5, 1, 2);
                if (y == 35 && x < hw) c = RGB15(31, 31, 24);
                sub[y * 256 + x0 + x] = c | BIT(15);
            }
        for (int y = 52; y < 55; y++)
            for (int x = 0; x < 62; x++)
                sub[y * 256 + x0 + x] = (x < sw ? RGB15(31, 26, 6) : RGB15(4, 3, 1)) | BIT(15);
    }
}

// ---------------------------------------------------------------- moves
/* Every hit lands at 60% of its listed damage, so a normal match is about 25 moves and 4-6 minutes, not ten moves.
 * Damage also lowers the health he can win back (Never below 64), and a man who is losing gains momentum: the
 * comeback is part of the rules, the way the AKI wrestling games do it. */
static void hurt(W *d, int dmg)
{
    if (d->hp_max <= 0) d->hp_max = 100;
    /* A wrestler who has had a couple of drinks hits harder: the town's beer is a buff in the ring. */
    if (d == &w[1] && drink_power() > 4) dmg = dmg * drink_power() / 4;
    /* The gym: every point of training (world.c's train_pts) lands harder, and a trained man also takes a little
     * less. This is the advantage the owner asked for, and it is the number the gym prints. */
    if (d == &w[1]) dmg += train_pts / 2;
    else if (d == &w[0]) { int g = train_pts / 4; dmg = dmg > g ? dmg - g : 1; }
    dmg = (dmg * 3 + 2) / 5;
    d->health -= dmg; if (d->health < 0) d->health = 0;
    d->recent += dmg; if (d->recent > 60) d->recent = 60;
    d->recent_t = 600;
    d->hp_max -= dmg / 4; if (d->hp_max < 64) d->hp_max = 64;
    if (d->spirit < 100) {
        d->spirit += d->health < 50 ? 2 : 1; if (d->spirit > 100) d->spirit = 100;
        if (d->spirit >= 100 && !d->fin_ready) { d->fin_ready = 1; if (d == &w[0]) banner(13); }
    }
}
static void gain(W *a, int n)
{
    a->spirit += n; if (a->spirit > 100) a->spirit = 100;
    if (a->spirit == 100 && !a->fin_ready) { a->fin_ready = 1; if (a == &w[0]) banner(13); }
}
static void banner_text(const char *s, u16 col)
{
    banner(0);
    banner_shown = 100;
    draw_text_c(sub, font_big_bin, 128, 84, s, col);
    ban_timer = 90;
}

static void comment(const char *txt, int hold);
static void tv_strip(void);
static int match_pause(void);
static void prematch_card(int player, int opp);
static void run_finisher_replay(void);

// ---------------------------------------------------------------- impact
/* A landing blow holds the picture for a few frames, shakes the camera and speaks in its own weight: a slap, a
 * smack, a thud, and a finisher that goes through the floor. The crowd answers the heavy ones by itself. */
static int crit_heat, crit_sell, crit_near, crit_big, crit_score, crit_rev;
static char crit_grade = 'C';
static const char *crit_line = "";
static int match_start;
int match_grade(void) { return crit_score; }
char match_grade_letter(void) { return crit_grade; }
static int weight_of(int dmg) { return dmg >= 16 ? 2 : dmg >= 9 ? 1 : 0; }
static void thud(int weight)
{
    if (weight >= 1) dbg_stops++;
    dbg_last = weight;
    crit_heat += 1 + weight * 3;                 /* the crowd remembers the big ones */
    if (weight >= 3) crit_big = 1;
    if (weight >= 3)      { hit_stop = 7; cam_jolt = fmaxf(cam_jolt, 0.95f); sfx(SFX_HIT_FIN); crowd_react(2);
                            comment((frame & 1) ? "OH! HE DROVE HIM THROUGH THE MAT!" : "WHAT A SHOT! THE WHOLE RING SHOOK!", 130); }
    else if (weight == 2) { hit_stop = 5; cam_jolt = fmaxf(cam_jolt, 0.65f); sfx(SFX_HIT_HV);  crowd_react(1);
                            comment((frame & 1) ? "HUGE SHOT! HE FELT THAT ONE!" : "RIGHT ON THE BUTTON!", 100); }
    else if (weight == 1) { hit_stop = 3; cam_jolt = fmaxf(cam_jolt, 0.30f); sfx(SFX_HIT);
                            if ((frame & 3) == 0) comment("GOOD SNAP ON THAT ONE!", 70); }
    else                  { hit_stop = 2; cam_jolt = fmaxf(cam_jolt, 0.12f); sfx(SFX_HIT_LT); }
}

// ---------------------------------------------------------------- weapons (No DQ only)
// A steel chair and a kendo stick lie near the ropes. X picks one up, A swings it. Three blows land and the object
// breaks and is gone for the rest of the match; the first blow drawns the rival.
static const char *const PROP_NAME[2] = { "STEEL CHAIR", "KENDO STICK" };
typedef struct { float x, z, yaw; int kind, state; } Prop;    // state: 0 on the mat, 1 in hand, 2 broken
static Prop props[4];
#define PROP_N 4
#define WEP_HITS 3

static void props_reset(void)
{
    static const float PX[PROP_N] = { 1.55f, -1.55f, 1.85f, -1.85f }, PZ[PROP_N] = { 1.65f, -1.65f, -1.55f, 1.55f };
    for (int i = 0; i < PROP_N; i++) props[i] = (Prop){ PX[i], PZ[i], i * 47.0f, i & 1, match_type == MT_NODQ ? 0 : 2 };
}
static int prop_near(const W *a)
{
    int best = -1; float bd = 0.9f;
    if (match_type != MT_NODQ) return -1;
    for (int i = 0; i < PROP_N; i++) if (!props[i].state) {
        float dx = props[i].x - a->x, dz = props[i].z - a->z, d = sqrtf(dx * dx + dz * dz);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
static void prop_take(W *a, int i)
{
    props[i].state = 1;
    a->wep = props[i].kind + 1; a->wep_hits = 0; a->wep_slot = i;
    char b[40]; strcpy(b, "PICKED UP THE "); strcat(b, PROP_NAME[props[i].kind]);
    banner_text(b, RGB15(31, 31, 31));
}
static void prop_break(W *a)
{
    if (a->wep_slot >= 0 && a->wep_slot < PROP_N) props[a->wep_slot].state = 2;   // gone for good
    a->wep = 0; a->wep_hits = 0;
}
static void prop_drop(W *a)                                                        // knocked over: it falls to the mat
{
    if (!a->wep) return;
    if (a->wep_slot >= 0 && a->wep_slot < PROP_N && props[a->wep_slot].state == 1) {
        props[a->wep_slot].state = 0; props[a->wep_slot].x = a->x; props[a->wep_slot].z = a->z; props[a->wep_slot].yaw = a->yaw;
    }
    a->wep = 0; a->wep_hits = 0;
}
static void try_swing(W *a, W *d)
{
    if (!a->wep || a->state != S_IDLE || a->cool) return;
    a->yaw = face_to(a, d);
    set_state(a, S_SWING, 34); a->cool = 6;
}

// ---------------------------------------------------------------- TV presentation (WP-7.216)
// The always-on move hints are gone. The bottom message box now shows only live status (kick-out, escape and
// reversal windows, finisher ready) and the commentary line. The full move list lives in the START pause menu.
static char comm_text[64];
static int comm_hold;
static int strip_on;
static void comment(const char *txt, int hold)
{
    if (!tv_commentary) return;
    strncpy(comm_text, txt, 63); comm_text[63] = 0;
    comm_hold = hold;
}
static void tv_strip(void)
{
    if (match_over) return;
    if (comm_hold > 0) comm_hold--;
    if (banner_shown != 0 && banner_shown != 101) { strip_on = 0; return; }
    W *p = &w[0], *o = nearest_rival(p);
    int show = 0, bar = -1, maxbar = 1;
    char l1[64] = "", l2[48] = "";
    if (p->state == S_PINNED) {
        show = 1; strcpy(l1, "KICK OUT!  PRESS A OR TAP SCREEN");
        bar = 150 - pin_esc; if (bar < 0) bar = 0; maxbar = 150;
        sprintf(l2, "MASH %d%%", bar * 100 / maxbar);
    } else if (p->state == S_SUB_D) {
        show = 1; strcpy(l1, sub_ph == 0 ? "HOLD LOCKING IN..." : "ESCAPE!  PRESS A OR TAP SCREEN");
        bar = p->esc; maxbar = SUB_ESCAPE; if (bar > maxbar) bar = maxbar;
        sprintf(l2, "ESCAPE %d%%", bar * 100 / maxbar);
    } else if (lms_down == 0) {
        int need = 6 + (100 - p->health) / 4 + 8 * (lms_downs[0] - 1);
        show = 1; strcpy(l1, "GET UP!  PRESS A OR TAP SCREEN");
        bar = lms_mash; maxbar = need > 0 ? need : 1;
        sprintf(l2, "MASH %d%%", bar * 100 / maxbar);
    } else if (p->state == S_LOCK_D && p->t < wr_rev) {
        show = 1; strcpy(l1, "COUNTER NOW!  PRESS A");
        bar = wr_rev - p->t; maxbar = wr_rev;
        sprintf(l2, "REVERSAL WINDOW %d", bar);
    } else if (p->state == S_BLOCK) {
        show = 1;
        if (o && attacking(o) && dist(p, o) < 1.8f)
            strcpy(l1, wr_reversal(p->t, wr_rev) ? "REVERSAL WINDOW!" : "GUARD UP - RELEASE AND TAP L LATE");
        else strcpy(l1, "GUARD UP");
        strcpy(l2, "HOLD L: GUARD   TAP L IN TIME: REVERSE");
    } else if (p->fin_ready) {
        show = 1; strcpy(l1, "FINISHER READY!");
        strcpy(l2, "LOCK UP (B) THEN B + DIRECTION");
    } else if (comm_hold > 0) {
        show = 1; strcpy(l1, comm_text);
    }
    if (!show) { if (strip_on) { banner(0); strip_on = 0; } return; }
    banner(0); banner_shown = 101; strip_on = 1;
    fill_rect(sub, 4, 76, 252, 112, RGB15(2, 2, 6));
    fill_rect(sub, 4, 76, 252, 78, RGB15(29, 23, 7));
    draw_text_c(sub, font_ui_bin, 128, 82, l1, RGB15(31, 28, 14));
    if (bar >= 0) {
        int w = bar * 180 / (maxbar ? maxbar : 1); if (w < 0) w = 0; if (w > 180) w = 180;
        fill_rect(sub, 38, 96, 218, 106, RGB15(5, 5, 10));
        fill_rect(sub, 40, 98, 40 + w, 104, RGB15(31, 22, 6));
        draw_text_c(sub, font_ui_bin, 128, 108, l2, RGB15(24, 26, 31));
    } else if (l2[0]) draw_text_c(sub, font_ui_bin, 128, 98, l2, RGB15(22, 24, 30));
}

// START pause menu: resume, the full move list, live status, presentation options and leave match.
static int match_pause(void)
{
    int page = 0, sel = 0, dirty = 1;
    static const char *const OPN[5] = { "MATCH CARD BEFORE THE BELL", "RING ANNOUNCER VOICE", "COMMENTARY BAR", "CROWD AUDIO", "CROWD CHANTS" };
    int *opv[5] = { &tv_card, &tv_announcer, &tv_commentary, &tv_crowd, &tv_chants };
    while (1) {
        u16 *fb = sub;
        if (dirty) {
            dirty = 0;
            if (page == 0) {
                for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 2 + y / 60, 7 + y / 26));
                fill_rect(fb, 0, 0, 256, 26, RGB15(8, 3, 14)); fill_rect(fb, 0, 26, 256, 28, RGB15(29, 23, 7));
                draw_text_c(fb, font_big_bin, 128, 4, "PAUSED", RGB15(31, 31, 31));
                static const char *const IT[5] = { "RESUME", "MOVE LIST", "STATUS", "OPTIONS", "LEAVE MATCH" };
                for (int i = 0; i < 5; i++) {
                    int y0 = 34 + i * 28;
                    fill_rect(fb, 12, y0, 244, y0 + 23, i == sel ? RGB15(24, 18, 4) : RGB15(5, 5, 10));
                    draw_text_c(fb, font_ui_bin, 128, y0 + 6, IT[i], RGB15(31, 31, 31));
                }
                draw_text_c(fb, font_ui_bin, 128, 176, "TAP, OR UP/DOWN + A      START: RESUME", RGB15(20, 21, 27));
            } else if (page == 1) {
                for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 44, 2 + y / 70, 6 + y / 28));
                fill_rect(fb, 0, 0, 256, 26, RGB15(8, 3, 14)); fill_rect(fb, 0, 26, 256, 28, RGB15(29, 23, 7));
                draw_text_c(fb, font_big_bin, 128, 4, "MOVE LIST", RGB15(31, 31, 31));
                static const char *const ML[12] = {
                    "A: STRIKE   TAP A: STRIKE CHAIN",
                    "B + DIRECTION: GRAPPLE / SLAM / DDT",
                    "Y: PIN (RIVAL DOWN)   X: TAUNT",
                    "B + DIR (DOWNED RIVAL): SUBMISSION HOLD",
                    "A ON A DOWNED RIVAL: STOMP / ELBOW / LEG DROP",
                    "X IN A CORNER, RIVAL DOWN: TOP ROPE DIVE",
                    "WEAPONS (NO DQ): X PICK UP, A SWING",
                    "HOLD R + DIRECTION: RUN   (A: CLOTHESLINE)",
                    "HOLD L: GUARD   INCOMING: TAP L TO REVERSE",
                    "KICK OUT: PRESS A OR TAP SCREEN",
                    "MASH A + B: KICK OUT / ESCAPE A HOLD",
                    "SPIRIT 100: FINISHER READY (B, THEN B + DIR)"
                };
                for (int i = 0; i < 12; i++)
                    draw_text(fb, font_ui_bin, 6, 34 + i * 12, ML[i], i < 9 ? RGB15(26, 28, 31) : RGB15(31, 27, 10));
                draw_text_c(fb, font_ui_bin, 128, 176, "A, B OR TAP: BACK TO PAUSE MENU", RGB15(20, 21, 27));
            } else if (page == 2) {
                for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 44, 2 + y / 70, 6 + y / 28));
                fill_rect(fb, 0, 0, 256, 26, RGB15(8, 3, 14)); fill_rect(fb, 0, 26, 256, 28, RGB15(29, 23, 7));
                draw_text_c(fb, font_big_bin, 128, 4, "STATUS", RGB15(31, 31, 31));
                char b[64];
                sprintf(b, "YOUR HEALTH %d%%   SPIRIT %d%%", w[0].health, w[0].spirit);
                draw_text(fb, font_ui_bin, 8, 36, b, RGB15(26, 28, 31));
                sprintf(b, "RIVAL HEALTH %d%%   SPIRIT %d%%", w[1].health, w[1].spirit);
                draw_text(fb, font_ui_bin, 8, 48, b, RGB15(26, 28, 31));
                draw_text(fb, font_ui_bin, 8, 64, w[0].fin_ready ? "FINISHER READY: YES (B, THEN B + DIR)" : "FINISHER READY: NO (FILL SPIRIT TO 100)", w[0].fin_ready ? RGB15(31, 27, 10) : RGB15(20, 22, 28));
                sprintf(b, "REVERSAL WINDOW %d FRAMES   GUARD %d FRAMES", wr_rev, wr_guard);
                draw_text(fb, font_ui_bin, 8, 76, b, RGB15(24, 26, 31));
                draw_text(fb, font_ui_bin, 8, 88, "GUARD: HOLD L   KICK OUT: A OR TOUCH MASH", RGB15(24, 26, 31));
                sprintf(b, "COUNTERS %d   HEAT %d   SELLING %d", crit_rev, crit_heat, crit_sell);
                draw_text(fb, font_ui_bin, 8, 100, b, RGB15(24, 26, 31));
                sprintf(b, "CROWD LEVEL %d%%", crowd_hype > 100 ? 100 : crowd_hype);
                draw_text(fb, font_ui_bin, 8, 112, b, RGB15(24, 26, 31));
                draw_text(fb, font_ui_bin, 8, 128, "KICK-OUT: PIN A OR B, OR TAP THE TOUCHSCREEN.", RGB15(20, 22, 28));
                draw_text(fb, font_ui_bin, 8, 140, "SUB: MASH A OR TAP. COUNTER: TAP L / A IN TIME.", RGB15(20, 22, 28));
                draw_text_c(fb, font_ui_bin, 128, 176, "A, B OR TAP: BACK TO PAUSE MENU", RGB15(20, 21, 27));
            } else {
                for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 44, 2 + y / 70, 6 + y / 28));
                fill_rect(fb, 0, 0, 256, 26, RGB15(8, 3, 14)); fill_rect(fb, 0, 26, 256, 28, RGB15(29, 23, 7));
                draw_text_c(fb, font_big_bin, 128, 4, "OPTIONS", RGB15(31, 31, 31));
                for (int i = 0; i < 6; i++) {
                    int y0 = 36 + i * 22;
                    fill_rect(fb, 10, y0, 246, y0 + 18, i == sel ? RGB15(24, 18, 4) : RGB15(5, 5, 10));
                    if (i < 5) {
                        draw_text(fb, font_ui_bin, 16, y0 + 3, OPN[i], RGB15(31, 31, 31));
                        draw_text(fb, font_ui_bin, 204, y0 + 3, *opv[i] ? "ON" : "OFF", *opv[i] ? RGB15(14, 30, 16) : RGB15(30, 12, 12));
                    } else draw_text_c(fb, font_ui_bin, 128, y0 + 3, "BACK", RGB15(31, 31, 31));
                }
                draw_text_c(fb, font_ui_bin, 128, 176, "A OR TAP: CHANGE      B: BACK", RGB15(20, 21, 27));
            }
        }
        input_scan();
        u32 k = keys_down();
        int pick = -1, tx = -1, ty = -1;
        if (k & KEY_TOUCH) { touchPosition tp; touch_get(&tp); tx = tp.px; ty = tp.py; }
        if (page == 0) {
            if (k & KEY_UP) { sel = (sel + 4) % 5; dirty = 1; }
            if (k & KEY_DOWN) { sel = (sel + 1) % 5; dirty = 1; }
            if (k & (KEY_A | KEY_START)) pick = sel;
            if (k & KEY_B) return 0;
            if (tx >= 0 && tx < 256 && ty >= 34 && ty < 34 + 5 * 28) pick = (ty - 34) / 28;
            if (pick >= 0) {
                if (pick == 0) return 0;
                if (pick == 1) { page = 1; dirty = 1; }
                if (pick == 2) { page = 2; dirty = 1; }
                if (pick == 3) { page = 3; sel = 0; dirty = 1; }
                if (pick == 4) return 2;
            }
        } else if (page == 1 || page == 2) {
            if (k & (KEY_A | KEY_B | KEY_START | KEY_TOUCH)) { page = 0; sel = page == 1 ? 1 : 2; dirty = 1; }
        } else {
            if (k & KEY_UP) { sel = (sel + 5) % 6; dirty = 1; }
            if (k & KEY_DOWN) { sel = (sel + 1) % 6; dirty = 1; }
            if (k & KEY_B) { page = 0; sel = 3; dirty = 1; }
            if (k & KEY_A) { if (sel < 5) { *opv[sel] ^= 1; dirty = 1; } else { page = 0; sel = 3; dirty = 1; } }
            if (tx >= 0 && tx < 256 && ty >= 36 && ty < 36 + 6 * 22) {
                int r = (ty - 36) / 22;
                if (r < 5) { *opv[r] ^= 1; sel = r; dirty = 1; }
                else { page = 0; sel = 3; dirty = 1; }
            }
        }
        frame++;
        swiWaitForVBlank();
    }
}

// Wide arena shot and a VS card on the bottom screen before the bell.
static void prematch_card(int player, int opp)
{
    if (!tv_card) return;
    int t = 0;
    static const char *const SHORT[MT_COUNT] = { "THROWDOWN", "NO DQ", "RUMBLE ROYALE", "STEEL CAGE", "LAST MAN STANDING" };
    announcer_say(0);
    if (cast_heel(opp) && !cast_heel(player)) crowd_boo(1);
    else if (!cast_heel(opp) && cast_heel(player)) crowd_cheer(1);
    while (1) {
        frame++; t++;
        input_scan();
        u32 kd = keys_down();
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float ang = t * 0.008f;
        gluLookAt(sinf(ang) * 5.2f * SC, 4.0f * SC, (8.6f + cosf(ang) * 1.2f) * SC, 0, 1.4f * SC, 0, 0, 1, 0);
        draw_scene();
        glFlush(0);
        u16 *fb = sub;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 36, 2 + y / 64, 7 + y / 22));
        fill_rect(fb, 0, 0, 256, 28, RGB15(22, 4, 8));
        fill_rect(fb, 0, 28, 256, 30, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 6, "ICW TONIGHT", RGB15(31, 31, 31));
        draw_text_c(fb, font_ui_bin, 128, 22, SHORT[match_type], RGB15(31, 27, 10));
        fill_rect(fb, 6, 36, 122, 148, RGB15(8, 10, 20));
        fill_rect(fb, 134, 36, 250, 148, RGB15(20, 8, 10));
        fill_rect(fb, 6, 36, 122, 38, RGB15(40, 120, 220));
        fill_rect(fb, 134, 36, 250, 38, RGB15(200, 40, 40));
        int ids[2] = { player, opp }, xs[2] = { 14, 142 };
        for (int s = 0; s < 2; s++) {
            const u16 *pp = cast_portrait(ids[s]);
            for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(44 + y) * 256 + xs[s] + x] = pp[y * 46 + x] | BIT(15);
            draw_text_fit(fb, font_big_bin, xs[s] + 54, 44, cast_name(ids[s]), RGB15(31, 31, 31), 104);
            draw_text(fb, font_ui_bin, xs[s] + 54, 68, cast_heel(ids[s]) ? "HEEL" : "FACE", cast_heel(ids[s]) ? RGB15(31, 12, 10) : RGB15(14, 28, 16));
            draw_text_fit(fb, font_ui_bin, xs[s] + 56, 94, FIN_NAME[cast_fin(ids[s]) & 3], RGB15(31, 27, 10), 104);
            if (ent_belt_of(ids[s]) >= 0) draw_text_fit(fb, font_ui_bin, xs[s] + 56, 108, BELT_NAME[ent_belt_of(ids[s])], RGB15(31, 24, 8), 104);
            draw_text_fit(fb, font_ui_bin, xs[s] + 56, 122, ent_line(ids[s]), RGB15(24, 26, 31), 104);
        }
        fill_rect(fb, 112, 68, 144, 100, RGB15(0, 0, 0));
        draw_text_c(fb, font_big_bin, 128, 76, "VS", RGB15(31, 27, 10));
        fill_rect(fb, 0, 152, 256, 192, RGB15(2, 2, 5));
        fill_rect(fb, 0, 152, 256, 154, RGB15(29, 23, 7));
        if (title_belt >= 0) draw_text_fit(fb, font_ui_bin, 128, 160, BELT_NAME[title_belt], RGB15(31, 26, 8), 240);
        else draw_text_c(fb, font_ui_bin, 128, 160, "ONE FALL - PIN OR SUBMIT", RGB15(31, 28, 12));
        draw_text_c(fb, font_ui_bin, 128, 176, "A OR TAP TO START", ((t >> 4) & 1) ? RGB15(31, 31, 31) : RGB15(18, 20, 26));
        swiWaitForVBlank();
        if (t > 150 || (t > 12 && (kd & (KEY_A | KEY_START | KEY_TOUCH)))) break;
    }
}

// Instant finisher replay: the same two-man animation plays again from where it started, with a REPLAY caption.
static int rep_req, rep_a, rep_d, rep_mv, rep_fin;
static int chant_a, chant_b;
static int chant_a, chant_b;
static float rep_ax, rep_az, rep_ay, rep_dx, rep_dz, rep_dy;
static void draw_shadow(float x, float z, float base, float r);
static void draw_cage(void);
static void run_finisher_replay(void)
{
    W ra = w[rep_a], rd = w[rep_d];
    ra.x = rep_ax; ra.z = rep_az; ra.yaw = rep_ay; ra.pairmv = rep_mv; ra.fin = rep_fin; ra.state = S_FIN_A;
    rd.x = rep_dx; rd.z = rep_dz; rd.yaw = rep_dy; rd.pairmv = rep_mv; rd.fin = rep_fin; rd.state = S_FIN_D;
    int hit = (rep_mv == 0) ? 80 : (rep_mv == 4) ? 88 : 46;
    int total = hit + 22;
    comment("LET'S TAKE ANOTHER LOOK AT THAT!", 150);
    for (int t = 0; t <= total; t += 2) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        banner(0);
        fill_rect(sub, 0, 64, 256, 120, RGB15(2, 2, 6));
        fill_rect(sub, 0, 64, 256, 67, RGB15(29, 23, 7));
        fill_rect(sub, 0, 117, 256, 120, RGB15(29, 23, 7));
        draw_text(sub, font_big_bin, 8, 70, "REPLAY", RGB15(31, 26, 8));
        draw_text_fit(sub, font_ui_bin, 128, 90, rep_mv == 4 ? "CHOKESLAM!" : FIN_NAME[rep_fin & 3], RGB15(31, 31, 31), 236);
        draw_text_c(sub, font_ui_bin, 128, 104, "A OR START: SKIP", RGB15(20, 21, 26));
        pair_frame(&ra, &rd, t);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float mx = (rd.x + ra.x) * 0.5f, mz = (rd.z + ra.z) * 0.5f;
        gluLookAt((mx + 2.0f) * SC, (MAT_Y + 1.35f) * SC, (mz + 2.8f) * SC, mx * SC, (MAT_Y + 0.5f) * SC, mz * SC, 0, 1, 0);
        draw_scene();
        lights_on();
        draw_cage();
        draw_shadow(rd.x, rd.z, 0, 0.44f); draw_shadow(ra.x, ra.z, 0, 0.44f);
        draw_wrestler(rd.look, rd.x, rd.z, rd.yaw, &rd.pose, 3);
        draw_wrestler(ra.look, ra.x, ra.z, ra.yaw, &ra.pose, 2);
        glFlush(0);
        swiWaitForVBlank();
        if (t > 8 && (kd & (KEY_START | KEY_A | KEY_TOUCH))) break;
    }
    banner(0);
}

// Steel cage: a wrestler climbing the wall can be dragged back down by an opponent standing under him.
static int pull_down(W *a, W *d)
{
    if (d->state != S_CLIMB || dist(a, d) > 1.5f) return 0;
    set_state(a, S_STRIKE, 40); a->cool = 20;
    d->base = 0; d->pose = P_LYING; hurt(d, 8); thud(2);
    set_state(d, S_DOWN, 110);
    banner_text("PULLED OFF THE CAGE!", RGB15(31, 26, 10));
    return 1;
}

static void try_strike(W *a, W *d)
{
    if (a->state == S_STRIKE && a->t >= 14 && a->t <= 36) { a->combo = 1; return; }   // A again: follow with a kick
    if (a->state == S_CHAIN && a->cn < 3) {
        const WrestleMove *m = wmv(WM_STRIKE, a->cn);
        if (a->t >= whit(m) - 2 && a->t <= wdur(m) - 2) { a->combo = 1; return; }   // chain the next blow
    }
    if (a->state != S_IDLE || a->cool) return;
    if (!a->run && standing(d) && d->state != S_HIT && dist(a, d) < 1.35f) a->yaw = face_to(a, d);   // he turns into the swing
    if (pull_down(a, d)) return;
    if (d->state == S_DOWN && dist(a, d) < 1.7f) {                 // ground attacks: A stomps, UP + A drops an elbow
        a->yaw = face_to(a, d); a->mv = in_dir == 1 ? 1 : in_dir == 2 ? 2 : 0;     // A stomps, UP+A elbow drop, DOWN+A leg drop
        set_state(a, S_GROUND, a->mv == 1 ? 56 : a->mv == 2 ? 50 : 40); a->cool = 6; return;
    }
    if (a->run) { a->chit = 0; if (in_dir == 1) set_state(a, S_SPEAR, wdur(wmv(WM_RUN, 2))); else set_state(a, S_LARIAT, wdur(wmv(WM_RUN, 0))); a->run = 0; a->cool = 20; return; }   // running: A clothesline, UP+A spear
    a->rake = (a != &w[0]) && cast_heel(a->id) && ref_distracted;   // heels only cheat when the ref looks away
    if (match_type == MT_NODQ && (rand() & 3) == 0) a->rake = 1;     // anything goes
    a->combo = 0;
    if (in_dir == 2 && !a->rake) { set_state(a, S_BOOT, wdur(wmv(WM_STRIKE, 3))); a->cool = 10; return; }   // DOWN+A: big boot
    if (a->rake) { set_state(a, S_STRIKE, 40); a->cool = 10; return; }
    a->cn = 0; a->chit = 0; set_state(a, S_CHAIN, wdur(wmv(WM_STRIKE, 0))); a->cool = 0;
}

static int land_hit(W *a, W *d, int dmg, int knock, int kind)
{
    float rel = fabsf(wrap180(face_to(a, d) - a->yaw));
    if (dist(a, d) > 1.25f || !standing(d) || rel > 55) return 0;
    if (d->state == S_BLOCK) {
        if (wr_reversal(d->t, wr_rev)) {                      // guard started in time: counter
            crit_rev++;
            set_state(a, S_KNOCK, 24); hurt(a, 6); gain(d, 12); thud(1); crowd_react(1);
            set_state(d, S_IDLE, 0); d->cool = 4; banner_text("REVERSAL!", RGB15(31, 26, 10));
            crowd_gasp(); comment("COUNTER! HE READ IT ALL THE WAY!", 120);
            motion_hit(&a->mo, 1.0f);
        } else { hurt(d, dmg / 4); thud(0); a->x -= sinf(a->yaw / 57.2958f) * 0.04f; a->z -= cosf(a->yaw / 57.2958f) * 0.04f; motion_hit(&d->mo, 0.25f); }
        return 0;
    }
    if (match_type == MT_NODQ || match_type == MT_CAGE || match_type == MT_LMS) dmg += dmg / 3;
    if (a->id != player_id) dmg = dmg * cpu_pct() / 100;   // the rival hits softer in chapter 1 and harder in chapter 8
    else dmg = dmg * (100 + (1 - match_diff) * 12) / 100;  // and the player hits harder on EASY, softer on HARD
    hurt(d, dmg);
    thud(weight_of(dmg));
    gain(a, (dmg * 3 + 2) / 4);                 // momentum follows the kit's table (about 3/4 of the damage)
    crit_sell += knock ? 4 : 2;                  /* a blow that is sold properly reads better than one that is not */
    if (knock) set_state(d, S_KNOCK, 26);
    else { d->sell = kind; set_state(d, S_HIT, kind == 2 ? 34 : kind == 1 ? 30 : (a->rake ? 40 : 24)); }
    float fx = sinf(a->yaw / 57.2958f), fz = cosf(a->yaw / 57.2958f);
    d->x += fx * (knock ? 0.3f : 0.15f); d->z += fz * (knock ? 0.3f : 0.15f);
    motion_hit(&a->mo, 0.25f + dmg * 0.03f);
    return 1;
}

static void try_grapple(W *a, W *d)
{
    if (a->state != S_IDLE || a->cool) return;
    if (pull_down(a, d)) return;
    /* Near the ropes: throw him out. The CPU has to wear a man down first (health 55 or less): a fresh
     * player cannot be tossed out in the opening seconds, before the next entrant walks down. */
    if (match_type == MT_RUMBLE && rope_near(d) && dist(a, d) < 1.45f && (a == &w[0] || d->health <= 55)) { toss_out(a, d); return; }
    if (d->state == S_DOWN && dist(a, d) < 1.7f) { try_submit(a, d); return; }   // B on a downed rival: lock a submission
    if (a->run) { set_state(a, S_DROP, wdur(wmv(WM_RUN, 1))); a->run = 0; a->cool = 24; return; }   // running + grapple: dropkick
    if (dist(a, d) < 1.35f && standing(d) && d->state != S_HIT) {
        a->mv = in_dir; d->mv = rand() % 5;
        set_state(a, S_LOCK_A, 24);
        set_state(d, S_LOCK_D, 24);
        a->yaw = face_to(a, d); d->yaw = wrap180(a->yaw + 180);
        float fx = sinf(a->yaw / 57.2958f), fz = cosf(a->yaw / 57.2958f);
        d->x = a->x + fx * 0.55f; d->z = a->z + fz * 0.55f;
    } else {
        set_state(a, S_STRIKE, 40);    // whiffed grapple: throws a forearm instead
    }
    a->cool = 12;
}

// Submissions: kneel on the downed rival and lock a hold. He has to mash A or B to escape, or he taps out.
static int sub_started;
static void try_submit(W *a, W *d)
{
    if (match_type == MT_RUMBLE) return;              // a rumble has no tap outs: only the top rope eliminates
    if (a->state != S_IDLE || a->cool) return;
    if (d->state != S_DOWN || dist(a, d) > 1.7f) return;
    a->sub = in_dir == 1 ? 0 : in_dir == 2 ? 2 : 1;              // UP arm bar, DOWN sleeper, LEFT/RIGHT leg lock
    d->sub = a->sub;
    a->yaw = face_to(a, d);
    float fx = sinf(a->yaw / 57.2958f), fz = cosf(a->yaw / 57.2958f);
    if (a->sub == 2) {                                            // sleeper: he sits in front, back to the attacker
        d->yaw = a->yaw;
        d->x = a->x + fx * 0.42f; d->z = a->z + fz * 0.42f;
    } else if (a->sub == 0) {                                     // arm bar: on his back, head toward the attacker
        d->yaw = a->yaw;
        d->x = a->x + fx * 0.52f; d->z = a->z + fz * 0.52f;
    } else {                                                      // leg lock: on his back, feet toward the attacker
        d->yaw = wrap180(a->yaw + 180);
        d->x = a->x + fx * 0.52f; d->z = a->z + fz * 0.52f;
    }
    a->mv = d->mv = 0; a->esc = d->esc = 0; d->facedown = 0;
    sub_ph = 0; sub_tot = 0;
    set_state(a, S_SUB_A, SUB_HOLD[a->sub].in);
    set_state(d, S_SUB_D, SUB_HOLD[a->sub].in);
    a->cool = 12;
    char b[32]; strcpy(b, SUB_NAME[a->sub]); strcat(b, " LOCKED IN!");
    banner_text(b, RGB15(31, 26, 10));
    comment("HE'S GOT IT LOCKED IN! HE HAS TO TAP OR GET TO THE ROPES!", 150);
    crowd_hype += 8; if (crowd_hype > 120) crowd_hype = 120;
    sub_started = 1;
}

static void try_pin(W *a, W *d)
{
    if (a->state != S_IDLE || d->state != S_DOWN || dist(a, d) > 1.6f) return;
    if (match_type == MT_LMS) return;                 // no pinfalls: the ref counts to ten instead
    if (match_type == MT_RUMBLE) return;              // a rumble is won by throwing men over the top rope
    set_state(a, S_COVER, 9999);
    set_state(d, S_PINNED, 9999);
    d->facedown = 0;
    a->yaw = wrap180(d->yaw + 180);                    // both men flat, head to head, chest on chest
    float hx = sinf(d->yaw / 57.2958f), hz = cosf(d->yaw / 57.2958f);
    a->x = d->x - hx * 0.15f; a->z = d->z - hz * 0.15f;
    pin_count = 0; pin_kick = 0; mash = 0; pin_mash_seen = 0;
    /* The cover is a race with the referee, as in WWF No Mercy: the escape clock starts well under the 3 count for
     * a fresh man, so his first cover is a 1 count, and it grows past the 3 count as he wears down. Momentum and
     * the flurry he just took matter too; a man at full momentum can always kick out at 2.9. */
    pins_taken[widx(d)]++;
    pin_esc = 48 + a->spirit / 3 + (a->fin_ready ? 25 : 0) + 4 * pins_taken[widx(d)]
              + (100 - d->health) * 14 / 10 - d->spirit * 6 / 10 - d->recent * 3 / 2;
    if (widx(d) != 0) pin_esc += cpu_skill() * 3;     // a late-story rival fights the cover harder
    if (pin_esc < 25) pin_esc = 25;
    if (pin_esc >= 150 && d->spirit >= 90) pin_esc = 145;      // a hot man cannot be beaten by a pin
    set_state(&ref, S_COVER, 9999);
}

static void try_block(W *a, W *d)
{
    if (a->state != S_IDLE || a->cool) return;
    a->yaw = face_to(a, d);
    set_state(a, S_BLOCK, wr_guard); a->cool = 8;
}

static void try_taunt(W *a)
{
    if (a->state != S_IDLE || a->cool) return;
    W *rival = nearest_rival(a);
    if (match_type == MT_CAGE && (fabsf(a->x) > 2.1f || fabsf(a->z) > 2.1f)) {   // at the wall: start climbing out
        W *o = rival;
        if (o && (!standing(o) || o->state == S_HIT)) {
            if (fabsf(a->x) > fabsf(a->z)) a->yaw = a->x > 0 ? 90 : -90; else a->yaw = a->z > 0 ? 0 : 180;
            set_state(a, S_CLIMB, 210);
            banner_text("CLIMBING THE CAGE!", RGB15(31, 31, 31));
            return;
        }
    }
    if (match_type != MT_CAGE && fabsf(a->x) > 2.0f && fabsf(a->z) > 2.0f) {       // in a corner: climb to the top rope and fly at a downed rival
        W *o = rival;
        if (o && o->state == S_DOWN && dist(a, o) > 1.8f && dist(a, o) < 5.4f) {
            a->yaw = face_to(a, o);
            set_state(a, S_TOPR, TOPR_DUR);
            banner_text("TOP ROPE!", RGB15(31, 31, 31));
            return;
        }
    }
    set_state(a, S_TAUNT, 70);
    gain(a, 12);
}

// ---------------------------------------------------------------- per-frame update
static void update_w(W *a, W *d, int idx)
{
    a->t++;
    if (a->cool) a->cool--;
    if (a->state != S_TOPR && a->state != S_CLIMB && a->state != S_TOSSED && a->base > 0) a->base = 0;   // knocked off the ropes
    switch (a->state) {
    case S_IDLE:
        walk_pose(a);
        break;
    case S_STRIKE: {
        static const int fr[5] = { 0, 10, 18, 26, 40 };   // stance, cock the arm, land it, hold the extension, recover
        const Pose *ps[5] = { &P_STANCE, &P_WIND, &P_PUNCH, &P_PUNCH, &P_STANCE };
        keys(&a->pose, a->t, 5, fr, ps);
        if (a->t == 18 && a->rake && dist(a, d) < 1.25f && standing(d)) banner(12);
        if (in_hitwin(a->t, 18) && !a->hit_done && land_hit(a, d, a->rake ? 9 : 5 + (rand() & 3), 0, 0)) a->hit_done = 1;
        if (a->t >= a->dur) { if (a->combo) { set_state(a, S_KICK, 46); a->combo = 0; } else set_state(a, S_IDLE, 0); }
        break;
    }
    case S_KICK: {
        static const int fr[5] = { 0, 12, 18, 28, 46 };   // knee up, foot snaps out, hold, recover
        const Pose *ps[5] = { &P_STANCE, &P_KICKW, &P_KICK, &P_KICK, &P_STANCE };
        keys(&a->pose, a->t, 5, fr, ps);
        if (in_hitwin(a->t, 18) && !a->hit_done && land_hit(a, d, 9, 0, 1)) a->hit_done = 1;
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_LARIAT: {
        const WrestleMove *m = wmv(WM_RUN, 0);            // the running clothesline row
        int dur = wdur(m), hit = whit(m);
        int fr[5] = { 0, dur * 30 / 100, dur * 45 / 100, dur * 65 / 100, dur };   // arm cocked back, swept through, held across the chest
        const Pose *ps[5] = { &P_STANCE, &P_LARIATW, &P_LARIAT, &P_LARIAT, &P_STANCE };
        keys(&a->pose, a->t, 5, fr, ps);
        if (a->t < hit) { float fx = sinf(a->yaw / 57.2958f), fz = cosf(a->yaw / 57.2958f); a->x += fx * 0.04f; a->z += fz * 0.04f; }
        if (in_hitwin(a->t, hit) && !a->hit_done && land_hit(a, d, m->dmg, 1, 2)) a->hit_done = 1;
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_SWING: {
        static const int fr[4] = { 0, 8, 16, 34 };
        const Pose *ps[4] = { &P_STANCE, &P_SWINGW, &P_SWING, &P_STANCE };
        keys(&a->pose, a->t, 4, fr, ps);
        if (in_hitwin(a->t, 16) && !a->hit_done) {
            int kind = a->wep;
            if (land_hit(a, d, 13, 1, 2)) {
                a->hit_done = 1;
                motion_hit(&a->mo, 0.8f);
                d->bleed = 1;                                        // the first blow draws blood
                if (++a->wep_hits >= WEP_HITS) {
                    banner_text(kind == 1 ? "THE CHAIR BROKE!" : "THE STICK SNAPPED!", RGB15(31, 12, 8));
                    prop_break(a); hurt(d, 4); gain(a, 6);
                }
            }
        }
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_BOOT: {
        const WrestleMove *m = wmv(WM_STRIKE, 3);         // the big boot row
        int dur = wdur(m), hit = whit(m);
        int fr[4] = { 0, dur * 28 / 100, dur * 44 / 100, dur };
        const Pose *ps[4] = { &P_STANCE, &P_BOOTW, &P_BOOT, &P_STANCE };
        keys(&a->pose, a->t, 4, fr, ps);
        if (a->t < hit && dist(a, d) > 0.9f) { a->x += sinf(a->yaw / 57.2958f) * 0.04f; a->z += cosf(a->yaw / 57.2958f) * 0.04f; }
        if (a->t == hit) motion_hit(&a->mo, 0.5f);
        if (in_hitwin(a->t, hit) && !a->hit_done && land_hit(a, d, m->dmg, 1, 2)) a->hit_done = 1;
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_SPEAR: {
        const WrestleMove *m = wmv(WM_RUN, 2);             // the spear row
        int dur = wdur(m), hit = whit(m);
        int fr[4] = { 0, dur * 17 / 100, dur * 35 / 100, dur };
        const Pose *ps[4] = { &P_STANCE, &P_SPEARW, &P_SPEAR, &P_SPEAR };
        keys(&a->pose, a->t, 4, fr, ps);
        if (a->t >= dur * 9 / 100 && a->t < hit) { a->x += sinf(a->yaw / 57.2958f) * 0.12f; a->z += cosf(a->yaw / 57.2958f) * 0.12f; }
        if (a->t == hit) motion_hit(&a->mo, 0.9f);
        if (in_hitwin(a->t, hit) && !a->hit_done) { a->chit = land_hit(a, d, m->dmg, 1, 2); if (a->chit) { a->hit_done = 1; banner_text("SPEAR!", RGB15(31, 26, 10)); } }
        if (a->t >= a->dur) {
            if (a->chit) set_state(a, S_IDLE, 0);
            else { a->pose = P_LYINGFD; a->facedown = 1; set_state(a, S_GETUP, 70); motion_fall(&a->mo, 0.3f, 1.2f); }   // missed: he hits the mat
        }
        break;
    }
    case S_CHAIN: {
        int c = a->cn;
        const WrestleMove *m = wmv(WM_STRIKE, c);          // A chain step c comes from the book
        int dur = wdur(m), hit = whit(m);
        /* the blow keeps its shape at any length: the key frames are a share of the kit's frame count */
        static const unsigned char KF[4][5] = { { 0, 23, 45, 100, 100 }, { 0, 25, 46, 100, 100 },
                                                { 0, 29, 54, 100, 100 }, { 0, 25, 40, 65, 100 } };
        int fr[5], n = c == 3 ? 5 : 4;
        const Pose *ps[5];
        if (c == 0) { ps[0] = &P_STANCE; ps[1] = &P_JABW; ps[2] = &P_JAB; ps[3] = &P_STANCE; }
        else if (c == 1) { ps[0] = &P_STANCE; ps[1] = &P_HOOKW; ps[2] = &P_HOOK; ps[3] = &P_STANCE; }
        else if (c == 2) { ps[0] = &P_STANCE; ps[1] = &P_KNEEW; ps[2] = &P_KNEE; ps[3] = &P_STANCE; }
        else { ps[0] = &P_STANCE; ps[1] = &P_ROUNDW; ps[2] = &P_ROUND; ps[3] = &P_ROUND; ps[4] = &P_STANCE; }
        for (int k = 0; k < n; k++) fr[k] = dur * KF[c][k] / 100;
        fr[n - 1] = dur;
        keys(&a->pose, a->t, n, fr, ps);
        if (a->t < hit && a->t > 3 && dist(a, d) > 0.85f) {            // step into range with the blow
            float fx = sinf(a->yaw / 57.2958f), fz = cosf(a->yaw / 57.2958f); a->x += fx * 0.045f; a->z += fz * 0.045f;
        }
        if (a->t < hit) a->yaw = wrap180(a->yaw + wrap180(face_to(a, d) - a->yaw) * 0.25f);
        if (a->t == hit) motion_hit(&a->mo, 0.2f + 0.1f * c);
        if (in_hitwin(a->t, hit) && !a->hit_done) {
            if (land_hit(a, d, m->dmg, c == 3, c == 2 ? 1 : c == 3 ? 2 : 0)) {
                a->hit_done = 1; a->chit++;
                if (c == 3 && a->chit == 4) { banner_text("4-HIT COMBO!", RGB15(31, 26, 10)); hurt(d, 4); gain(a, 8); }
            }
        }
        if (a->t >= a->dur) {
            if (a->combo && c < 3) { a->combo = 0; a->cn = c + 1; set_state(a, S_CHAIN, wdur(wmv(WM_STRIKE, c + 1))); }
            else { a->combo = 0; a->cool = 8; set_state(a, S_IDLE, 0); }
        }
        break;
    }
    case S_GROUND: {
        float fx = sinf(a->yaw / 57.2958f), fz = cosf(a->yaw / 57.2958f);
        const WrestleMove *m = wmv(WM_GROUND, a->mv);      // 0 stomp, 1 elbow drop, 2 leg drop
        int dur = wdur(m), hit = whit(m);
        if (!a->mv) {                                   // two stomps, both in the stomp row's frame count
            int fr[6] = { 0, dur * 20 / 100, dur * 35 / 100, dur * 55 / 100, dur * 70 / 100, dur };
            const Pose *ps[6] = { &P_STANCE, &P_STOMPU, &P_STOMP, &P_STOMPU, &P_STOMP, &P_STANCE };
            keys(&a->pose, a->t, 6, fr, ps);
            if (a->t == fr[2] || a->t == fr[4]) motion_hit(&a->mo, 0.4f);
            if (a->t == fr[3]) a->hit_done = 0;                // the second stomp is its own blow
            if (!a->hit_done && ((a->t >= fr[2] && a->t < fr[3]) || in_hitwin(a->t, fr[4])) && d->state == S_DOWN && dist(a, d) < 1.8f) {
                hurt(d, m->dmg); gain(a, m->mom); thud(1); motion_hit(&d->mo, 0.5f); a->hit_done = 1;
            }
        } else if (a->mv == 1) {                        // leap and drop the elbow
            int a0 = dur * 25 / 100, b0 = dur * 50 / 100, c0 = dur * 65 / 100;
            int fr[5] = { 0, a0, b0, c0, dur };
            const Pose *ps[5] = { &P_STANCE, &P_ELBU, &P_ELBU, &P_ELBD, &P_STANCE };
            keys(&a->pose, a->t, 5, fr, ps);
            float k = a->t < a0 ? a->t / (float)a0 : a->t < b0 ? 1.0f : a->t < c0 ? 1.0f - (a->t - b0) / (float)(c0 - b0) : 0;
            a->pose.py += 0.55f * k;
            if (a->t < hit && dist(a, d) > 0.7f) { a->x += fx * 0.03f; a->z += fz * 0.03f; }
            if (a->t == hit) motion_hit(&a->mo, 0.8f);
            if (in_hitwin(a->t, hit) && !a->hit_done && d->state == S_DOWN && dist(a, d) < 1.6f) {
                hurt(d, m->dmg); gain(a, m->mom); thud(2); motion_hit(&d->mo, 0.9f); a->hit_done = 1;
            }
        } else {                                        // leg drop: jump, fall back across his chest
            int a0 = dur * 24 / 100, b0 = dur * 48 / 100, c0 = dur * 68 / 100;
            int fr[5] = { 0, a0, b0, c0, dur };
            const Pose *ps[5] = { &P_STANCE, &P_ELBU, &P_ELBU, &P_LEGD, &P_STANCE };
            keys(&a->pose, a->t, 5, fr, ps);
            float k = a->t < a0 ? a->t / (float)a0 : a->t < b0 ? 1.0f : a->t < c0 ? 1.0f - (a->t - b0) / (float)(c0 - b0) : 0;
            a->pose.py += 0.5f * k;
            if (a->t < hit && dist(a, d) > 0.7f) { a->x += fx * 0.03f; a->z += fz * 0.03f; }
            if (a->t == hit) motion_hit(&a->mo, 0.7f);
            if (in_hitwin(a->t, hit) && !a->hit_done && d->state == S_DOWN && dist(a, d) < 1.6f) {
                hurt(d, m->dmg); gain(a, m->mom); thud(2); motion_hit(&d->mo, 0.9f); a->hit_done = 1;
            }
        }
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_DROP: {
        float fx = sinf(a->yaw / 57.2958f), fz = cosf(a->yaw / 57.2958f);
        const WrestleMove *m = wmv(WM_RUN, 1);             // the dropkick row (running + grapple)
        int dur = wdur(m), hit = whit(m);
        int cr = dur * 15 / 100, ra = dur * 20 / 100, fa = dur * 55 / 100;
        if (a->t < cr) {                                 // crouch first: the leap reads as a decision, not a twitch
            Pose w = P_DROPKW; pose_lerp(&a->pose, &a->pose, &w, 0.55f);
            break;
        }
        Pose q = P_DROPK;
        if (a->t < ra) { float k = a->t / (float)ra; q.body = -72 * k; q.py = 0.30f * k; }
        else if (a->t > fa) { float k = (a->t - fa) / (float)ra; if (k > 1) k = 1; q.body = -72 - 18 * k; q.py = 0.30f - 1.22f * k * k; }
        pose_lerp(&a->pose, &a->pose, &q, 0.7f);
        if (a->t < hit && dist(a, d) > 0.6f) { a->x += fx * 0.075f; a->z += fz * 0.075f; }   // stop in front of him: a dropkick that flew past always whiffed
        if (a->t == hit) motion_hit(&a->mo, 0.8f);
        if (in_hitwin(a->t, hit) && !a->hit_done) { if (land_hit(a, d, m->dmg, 1, 2)) { a->hit_done = 1; motion_hit(&d->mo, 1.0f); } }
        if (a->t >= a->dur) { a->pose = P_LYING; set_state(a, S_GETUP, 70); a->facedown = 0; motion_fall(&a->mo, 0.3f, 1.2f); }
        break;
    }
    case S_BLOCK:
        pose_lerp(&a->pose, &a->pose, &P_BLOCK, 0.45f);
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    case S_KNOCK: {
        if (a->wep) prop_drop(a);                                    // he lets go of the weapon when he goes down
        static const int fr[3] = { 0, 6, 24 };
        const Pose *ps[3] = { &P_STANCE, &P_HIT, &P_LYING };
        keys(&a->pose, a->t, 3, fr, ps);
        if (a->t >= a->dur) { a->pose = P_LYING; set_state(a, S_DOWN, 110 + (100 - a->health) / 2); }
        break;
    }
    case S_FIN_A: case S_FIN_D: case S_SUPLEX_A: case S_SUPLEX_D: {
        int att_side = (a->state == S_FIN_A || a->state == S_SUPLEX_A);
        W *att = att_side ? a : d, *def = att_side ? d : a;
        int mv = att->pairmv;
        int hit = (mv == 0) ? 80 : (mv == 4) ? 88 : 46;      // the frame the man on the move lands it
        /* SvR 2010 gives a two-man move two clips: the giver's is short (median 20 frames) and the taker's is long
         * (median 117). So the giver is free a short beat after it lands while the taker sells the rest of the bump
         * from his own timer. Forehead Tap plays out to the cover instead. */
        int tail = (a->state == S_FIN_A && a->fin == 3) ? a->dur : hit + PAIR_TAIL;
        if (att == def || def->pairmv != mv || (!att_side && att->state != S_FIN_A && att->state != S_SUPLEX_A && att->state != S_IDLE && att->state != S_GETUP)) {
            set_state(a, S_GETUP, 70);                  // the other half is gone: stand up
            break;
        }
        pair_frame(att, def, a->t);
        if (att_side) {
            if (a->t == hit) {
                int dmg = a->fdmg ? a->fdmg : (mv == 5 ? 16 : 28);   // signature finishers keep their own damage
                hurt(def, dmg);
                thud(3);
                motion_fall(&def->mo, 0.35f, 1.2f);
                if (att->was_fin && !rep_req && def != att) {        // finisher: cut to the instant replay after this move
                    rep_req = 1; rep_a = widx(att); rep_d = widx(def);
                    rep_mv = mv; rep_fin = att->fin;
                    rep_ax = att->fx0; rep_az = att->fz0; rep_ay = att->fy0;
                    rep_dx = def->x; rep_dz = def->z; rep_dy = def->yaw;
                }
            }
            if (a->t >= a->dur) {
                if (a->state == S_FIN_A && a->fin == 3) { set_state(a, S_IDLE, 0); a->wantpin = 1; }   // Forehead Tap: into the cover
                else set_state(a, S_IDLE, 0);
            } else if (a->t >= tail) {
                if (mv == 1 || mv == 2) { a->pose = P_LYING; a->facedown = 0; set_state(a, S_GETUP, 70); }   // he went down with him
                else set_state(a, S_IDLE, 0);           // the giver is up, free to move
            }
        } else if (a->t >= a->dur) {
            a->pose = a->pairmv == 1 ? P_LYINGFD : P_LYING;
            a->facedown = (a->pairmv == 1);
            set_state(a, S_DOWN, DOWN_BASE + (100 - a->health));
        }
        break;
    }
    case S_HIT: {
        static const int fr[4] = { 0, 6, 16, 32 };
        const Pose *ps[4] = { &P_STANCE, &P_HIT, &P_HIT, &P_STANCE };
        if (a->sell == 1) { ps[1] = &P_SELLB; ps[2] = &P_SELLB; }          // body shot: he folds over the ribs
        else if (a->sell == 2) { ps[1] = &P_STAG; ps[2] = &P_STAG; }       // heavy hit: knocked off balance, arms wide
        keys(&a->pose, a->t, 4, fr, ps);
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_LOCK_A: case S_LOCK_D: {
        Pose tp = mk();                                  // collar and elbow: hands on his shoulders, elbows out
        tp.torso = 8; tp.head = 4; tp.py = -0.06f;
        tp.sh[0] = 66; tp.sh[1] = 62; tp.roll[0] = 24; tp.roll[1] = 20; tp.el[0] = 86; tp.el[1] = 92;
        tp.hip[0] = 18; tp.kn[0] = 24; tp.hip[1] = -4; tp.kn[1] = 16;
        if (a->state == S_LOCK_D) { tp.torso = 12; tp.sh[0] = 58; tp.sh[1] = 64; tp.head = 8; tp.py = -0.08f; }
        pose_lerp(&a->pose, &a->pose, &tp, 0.35f);
        if (a->t >= a->dur) {
            if (a->state == S_LOCK_A) {
                // the attacker wins the lockup unless the defender has much more spirit
                int win = (a->spirit + 30 + (rand() % 40)) >= (d->spirit + (rand() % 40));
                W *att = win ? a : d, *def = win ? d : a;
                def->yaw = wrap180(att->yaw + 180);
                /* B + a direction picks a row of the move book: the row gives the name, the damage and the pose */
                const WrestleMove *gm = wmv(WM_GRAPPLE, att->mv);
                int pose = gm->pose;
                if (pose == 1 && att->spirit >= 50) pose = 4;                    // a DDT at half momentum becomes the chokeslam
                const WrestleMove *g2 = wmv(WM_GRAPPLE, pose);
                att->fx0 = att->x; att->fz0 = att->z; att->fy0 = att->yaw;
                if (att->spirit >= 100) {
                    att->fdmg = def->fdmg = 0;
                    att->fin = cast_fin(att->id);   // 0 slam, 1 DDT, 2 neckbreaker
                    def->fin = att->fin;
                    set_state(att, S_FIN_A, att->fin ? 100 : 130);
                    set_state(def, S_FIN_D, att->fin ? 100 : 130);
                    att->spirit = 0; att->fin_ready = 0;
                    att->was_fin = 1; def->was_fin = 1;
                    crowd_cheer(1); comment("FINISHER! THIS COULD BE IT!", 120);
                    banner_text(FIN_NAME[att->fin], RGB15(31, 26, 10));
                    att->pairmv = def->pairmv = (att->mv == 2) ? 3 : (att->fin == 1) ? 1 : (att->fin == 2) ? 2
                                              : (att->fin == 3) ? 5 : 0;
                } else {
                    att->fin = def->fin = pose;
                    att->fdmg = def->fdmg = g2->dmg;                            // damage from the move book
                    if (pose == 0 || pose == 3) { set_state(att, S_SUPLEX_A, 130); set_state(def, S_SUPLEX_D, 130); }
                    else { set_state(att, S_FIN_A, pose == 4 ? 130 : 100); set_state(def, S_FIN_D, pose == 4 ? 130 : 100); }
                    gain(att, 14);
                    att->was_fin = 0; def->was_fin = 0;
                    banner_text(g2->name, RGB15(31, 26, 10));
                    att->pairmv = def->pairmv = pose;
                }
            }
        }
        break;
    }
    case S_SUB_A: {
        W *def = d;
        for (int i = 0; i < NR; i++) if (i != idx && w[i].state == S_SUB_D) { def = &w[i]; break; }
        hold_frame(a, def);
        break;                                        // the phases and the bell are run by update_sub()
    }
    case S_SUB_D: {
        W *att = d;
        if (att->state != S_SUB_A) { set_state(a, S_GETUP, 70); break; }   // the hold is over
        a->sub = att->sub;
        hold_frame(att, a);
        break;
    }
    case S_DOWN:
        if (a->wep) prop_drop(a);
        pose_lerp(&a->pose, &a->pose, a->facedown ? &P_LYINGFD : &P_LYING, 0.2f);
        a->pose.head = 10 + sinf(frame * 0.05f) * 6;
        if (a->t >= a->dur) set_state(a, S_GETUP, 70);
        break;
    case S_GETUP: {
        static const int fr[4] = { 0, 25, 50, 70 };
        const Pose *ps[4] = { &P_LYING, &P_SIT, &P_KNEEL, &P_STANCE };
        if (a->facedown) {                               // push up to a knee instead of sitting up
            static const int fr2[3] = { 0, 40, 70 };
            const Pose *ps2[3] = { &P_LYINGFD, &P_KNEEL, &P_STANCE };
            keys(&a->pose, a->t, 3, fr2, ps2);
        } else keys(&a->pose, a->t, 4, fr, ps);
        if (a->t >= a->dur) { set_state(a, S_IDLE, 0); a->facedown = 0; }
        break;
    }
    case S_COVER:
        if (a->wantpin) {                                 // kneel on the chest and tap the forehead in time with the count
            Pose p = P_KNEEL; p.torso = 40; p.head = 14; p.sh[1] = 70 + sinf(frame * 0.5f) * 22; p.el[1] = 40; p.py = -0.5f;
            pose_lerp(&a->pose, &a->pose, &p, 0.4f);
        } else pose_lerp(&a->pose, &a->pose, &P_COVER, 0.3f);
        break;
    case S_PINNED: {
        Pose p = P_LYING;
        p.sh[0] = 30 + sinf(frame * 0.3f) * 15;             // struggling
        p.kn[1] = 30 + sinf(frame * 0.25f) * 20;
        pose_lerp(&a->pose, &a->pose, &p, 0.3f);
        break;
    }
    case S_TAUNT: {
        Pose p; taunt_pose(a, &p);
        pose_lerp(&a->pose, &a->pose, &p, 0.30f);
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_CLIMB: {
        float k = a->t / (float)a->dur;
        a->base = 3.3f * k;
        Pose p = P_CLIMB; p.sh[(a->t / 14) & 1] += 30; p.hip[(a->t / 14) & 1] += 25;
        pose_lerp(&a->pose, &a->pose, &p, 0.25f);
        if (a->t >= a->dur && !match_over) {          // over the top and down to the floor: escaped
            float ox = sinf(a->yaw / 57.2958f), oz = cosf(a->yaw / 57.2958f);
            a->x += ox * 1.2f; a->z += oz * 1.2f; a->base = -MAT_Y; a->yaw = wrap180(a->yaw + 180);
            a->pose = P_STAND; set_state(a, S_IDLE, 0);
            end_match(idx, "ESCAPED THE STEEL CAGE");
        }
        break;
    }
    case S_TOPR: {                                        // top-rope dive: climb 28, pose 12, fly 20, land at TOPR_HIT 60 (TNA AerialCrossBody clip 60 frames)
        const float TOP = 1.55f;
        if (a->t < 28) {
            float k = a->t / 28.0f; a->base = TOP * k;
            Pose p = P_CLIMB; p.sh[(a->t / 7) & 1] += 30; p.hip[(a->t / 7) & 1] += 25;
            pose_lerp(&a->pose, &a->pose, &p, 0.25f);
        } else if (a->t < 40) {
            a->base = TOP; a->yaw = face_to(a, d);
            Pose p = P_TAUNT; p.py = 0.0f; pose_lerp(&a->pose, &a->pose, &p, 0.25f);
            if (a->t == 32) sfx(SFX_CROWD);
            a->ox = a->x; a->oz = a->z; a->tx = d->x; a->tz = d->z;
        } else if (a->t < TOPR_HIT) {
            float k = (a->t - 40) / (float)(TOPR_HIT - 40);
            a->x = a->ox + (a->tx - a->ox) * k; a->z = a->oz + (a->tz - a->oz) * k;
            a->base = TOP * (1 - k * k) * 0.8f + 0.05f;
            a->yaw = face_to(a, d);
            Pose q = P_SPEAR; q.py = 0.1f; pose_lerp(&a->pose, &a->pose, &q, 0.5f);
        } else if (a->t == TOPR_HIT) {
            a->base = 0;
            if (dist(a, d) < 1.3f && (d->state == S_DOWN || !standing(d) || d->state == S_HIT)) {
                hurt(d, 20); gain(a, 14); gain(d, 6); thud(3); motion_hit(&d->mo, 1.0f); motion_hit(&a->mo, 0.8f);
                banner_text("TOP ROPE CROSSBODY", RGB15(31, 26, 10));
                a->pose = P_LYING; a->facedown = 0; a->wantpin = 1;
            } else { hurt(a, 8); thud(2); motion_hit(&a->mo, 0.9f); a->pose = P_LYINGFD; a->facedown = 1; banner_text("MISSED!", RGB15(31, 12, 8)); }
            a->t = a->dur - 70;
        } else {
            if (a->t >= a->dur - 1) { set_state(a, S_GETUP, 70); }
        }
        break;
    }
    case S_TOSS: {                                     // shove him over the top rope
        Pose p = P_STANCE; p.torso = -10; p.head = -8;
        PAIR(p.sh, 120, 120); PAIR(p.roll, 20, 20); PAIR(p.el, 20, 20);
        p.hip[1] = 20; p.kn[1] = 10;
        pose_lerp(&a->pose, &a->pose, &p, 0.35f);
        if (a->t >= a->dur) set_state(a, S_IDLE, 0);
        break;
    }
    case S_TOSSED: {                                   // over the ropes and down to the floor: out of the match
        float k = a->t / 34.0f; if (k > 1) k = 1;
        float e = k * k;
        a->x = a->ox + (a->tx - a->ox) * e; a->z = a->oz + (a->tz - a->oz) * e;
        a->base = (a->t < 34) ? 1.05f * sinf(k * 3.14159f) : -MAT_Y;
        Pose p = P_STIFF; p.body = -80 * k; p.head = 20; p.py = -0.2f;
        PAIR(p.sh, 140, 150); PAIR(p.roll, 40, 34); PAIR(p.el, 20, 26);
        PAIR(p.hip, 20, 30); PAIR(p.kn, 30, 40);
        pose_lerp(&a->pose, &a->pose, &p, 0.4f);
        if (a->t == 34) { sfx(SFX_SLAM); motion_fall(&a->mo, 0.6f, 2.0f); }
        if (a->t >= a->dur) { a->alive = 0; a->base = -MAT_Y; set_state(a, S_GETUP, 90); }
        break;
    }
    case S_WIN: {
        Pose p; taunt_pose(a, &p);
        pose_lerp(&a->pose, &a->pose, &p, 0.15f);
        break;
    }
    }
    (void)idx;
}

static void separate(void)
{
    for (int i = 0; i < NR; i++)
        for (int j = i + 1; j < NR; j++) {
            W *a = &w[i], *b = &w[j];
            if (!a->alive || !b->alive || !standing(a) || !standing(b)) continue;
            float dx = b->x - a->x, dz = b->z - a->z, d = sqrtf(dx * dx + dz * dz);
            if (d < 0.62f && d > 0.001f) {
                float push = (0.62f - d) * 0.5f;
                dx /= d; dz /= d;
                a->x -= dx * push; a->z -= dz * push;
                b->x += dx * push; b->z += dz * push;
            }
        }
}

static void clamp_ring(W *a)
{
    const float lim = 2.6f;
    if (a->x < -lim) a->x = -lim;
    if (a->x > lim) a->x = lim;
    if (a->z < -lim) a->z = -lim;
    if (a->z > lim) a->z = lim;
}

/* Walking used to start and stop at one speed and never turn the body, so a man slid sideways at full speed and
 * stopped dead. Now he leans into the first step, coasts to a stop, turns to the way he walks, and the stride
 * follows the ground speed, so the feet do not skate. */
static void move(W *a, float dx, float dz)
{
    if (a->state != S_IDLE) { a->speed = 0; return; }
    float len = sqrtf(dx * dx + dz * dz);
    if (len < 0.001f) {                                  // no direction held: coast instead of a dead stop
        a->speed -= 0.006f;
        if (a->speed < 0.0f) a->speed = 0.0f;
        return;
    }
    float target = a->run ? 0.074f : 0.036f;
    float rate = a->run ? 0.009f : 0.005f;
    a->speed += (a->speed < target) ? rate : -rate * 1.6f;
    if (a->speed > target) a->speed = target;
    if (a->speed < 0.006f) a->speed = 0.006f;
    a->x += dx / len * a->speed; a->z += dz / len * a->speed;
    turn_to(a, atan2f(dx, dz) * 57.2958f, a->run ? 15 : 9);   // the body turns into the step
    a->walk += a->speed * 6.2f;                          // stride length is the same at any speed
}

// CPU: Viper is a heel - stalks, sneaks cheap shots, taunts the crowd, goes for the cover when you're hurt.
static void ai(W *a, W *d)
{
#ifdef MOVE_TEST
    (void)a; (void)d; return;
#endif
    if (a->state == S_CHAIN) { const WrestleMove *m = wmv(WM_STRIKE, a->cn); if (a->cn < 3 && a->t >= whit(m) - 2 && !a->combo && (rand() % 5) == 0) a->combo = 1; a->speed = 0; return; }
    if (a->state == S_LOCK_D) { if (a->t < wr_rev - 1 && (rand() % 4) == 0) reverse_lock(a, d); a->speed = 0; return; }   // he can counter the lockup too
    if (a->state != S_IDLE) { a->speed = 0; return; }
    int sk = cpu_skill();                             // 0 at chapter 1, 7 at chapter 8: how sharp he is
    if (match_type == MT_NODQ) {                      // he wants a weapon too
        if (a->wep) {
            if (dist(a, d) < 1.5f && !a->cool && (rand() % 3) == 0) { in_dir = 0; try_swing(a, d); return; }
        } else {
            int bi = -1; float bd = 6.0f;
            for (int i = 0; i < PROP_N; i++) if (!props[i].state) {
                float dx = props[i].x - a->x, dz = props[i].z - a->z, q = sqrtf(dx * dx + dz * dz);
                if (q < bd) { bd = q; bi = i; }
            }
            if (bi >= 0 && bd < 0.85f) { prop_take(a, bi); return; }
            if (bi >= 0 && bd < 3.2f && d->state != S_DOWN && !a->cool) { move(a, props[bi].x - a->x, props[bi].z - a->z); return; }
        }
    }
    if (attacking(d) && dist(a, d) < 1.5f && !a->cool && (rand() % (12 - sk)) == 0) { try_block(a, d); return; }
    float dd = dist(a, d);
    if (d->state == S_CLIMB) {                        // drag him back down
        if (dd > 1.2f) move(a, d->x - a->x, d->z - a->z);
        else if (!a->cool && (rand() % 24) == 0) try_strike(a, d);
        return;
    }
    if (match_type == MT_CAGE && d->state == S_DOWN && !climb[1] && (rand() % 160) == 0) climb[1] = 1;
    if (climb[1]) {                                   // head for the nearest wall and climb out
        if (d->state != S_DOWN && d->state != S_GETUP) climb[1] = 0;
        else {
            float gx = a->x, gz = a->z;
            if (fabsf(a->x) > fabsf(a->z)) gx = a->x > 0 ? 2.35f : -2.35f; else gz = a->z > 0 ? 2.35f : -2.35f;
            if (fabsf(gx - a->x) + fabsf(gz - a->z) > 0.08f) { move(a, gx - a->x, gz - a->z); return; }
            climb[1] = 0; a->cool = 0; try_taunt(a); return;
        }
    }
    if (d->state == S_DOWN) {
        if (dd > 1.2f) { move(a, d->x - a->x, d->z - a->z); return; }
        if (!a->cool && (rand() % 45) == 0) { in_dir = rand() & 1; try_strike(a, d); a->cool = 30; return; }
        if (!a->cool && d->health < 34 + sk * 2 && (rand() % 90) == 0) { in_dir = 1 + (rand() % 2); try_submit(a, d); return; }   // only a beaten man gets a hold
        if (!a->cool && (rand() & 63) == 0) {
            int gate = 35 + (sk - 3) * 5;                                   // 20% health in chapter 1, 55% in chapter 8
            int pick = 30 + (sk - 3) * 6;                                   // and he takes the cover more often late on
            if (d->health < gate || (d->health < gate + 25 && (rand() % 100) < pick)) try_pin(a, d);   // cover him only when he looks beaten
            else try_taunt(a);
        }
        a->speed = 0;
        return;
    }
    if (dd > 2.4f) a->run = 1;
    if (a->run && dd < 1.15f) { in_dir = 0; if (rand() & 1) try_strike(a, d); else try_grapple(a, d); return; }
    if (dd > 0.95f) { move(a, d->x - a->x, d->z - a->z); return; }
    a->run = 0;
    a->speed = 0;
    if (a->cool) return;
    int r = rand() % 100;
    int atk = 2 + (sk - 3) / 2;                     // chapter 1 swings rarely; chapter 8 swings almost every chance
    in_dir = rand() % 5;
    if (ref_distracted && r < 6) { try_strike(a, d); a->cool = 40; }
    else if (r < atk) { try_strike(a, d); a->cool = 70 - (sk - 3) * 5; }
    else if (r < atk + 1 && (rand() & 1)) { try_grapple(a, d); a->cool = 110 - (sk - 3) * 6; }
    else if (r < atk + 3 && a->spirit < 60 && dd > 0.8f) try_taunt(a);
}

static void update_ref(void)
{
    ref.t++;
    if (ref.state == S_COVER) {
        W *pinned = &w[1];
        for (int i = 0; i < NR; i++) if (w[i].state == S_PINNED) { pinned = &w[i]; break; }
        // kneel by the pinned wrestler's shoulders
        float hx = sinf(pinned->yaw / 57.2958f), hz = cosf(pinned->yaw / 57.2958f);
        float tx = pinned->x - hx * 0.9f + hz * 0.55f, tz = pinned->z - hz * 0.9f - hx * 0.55f;
        ref.x += (tx - ref.x) * 0.2f; ref.z += (tz - ref.z) * 0.2f;
        ref.yaw = face_to(&ref, pinned);
        Pose p = P_REFKNEEL;
        int ph = ref.t % 50;
        float k = ph < 38 ? ph / 38.0f : 1.0f;
        p.sh[1] = 165 - 105 * k * k;                         // hand comes down on the mat
        pose_lerp(&ref.pose, &ref.pose, &p, ref.t < 20 ? 0.15f : 0.6f);
        if (ref.t >= 20 && ph == 38) {
            pin_count++;
            sfx(SFX_COUNT);
            banner(pin_count);
        }
    } else if (ref_distracted) {
        // arguing with someone at ringside: back turned to the action
        if (--ref_distracted == 0) ref_timer = 420 + rand() % 360;
        turn_to(&ref, atan2f(ref.x * 3, ref.z * 3 + 0.01f) * 57.2958f, 5);
        Pose p = P_STAND; p.sh[1] = 95; p.el[1] = 10; p.roll[1] = 30; p.head = -10 + sinf(frame * 0.2f) * 8;
        p.sh[0] = 40 + sinf(frame * 0.25f) * 25; p.el[0] = 60;
        pose_lerp(&ref.pose, &ref.pose, &p, 0.2f);
    } else {
        if (--ref_timer <= 0 && !match_over && w[1].state != S_ENTER) { ref_distracted = 110; banner(15); }
        // stay off the action, on the camera side, facing the wrestlers
        float sx = 0, sz = 0; int n = 0;
        for (int i = 0; i < NR; i++) if (w[i].alive) { sx += w[i].x; sz += w[i].z; n++; }
        if (n == 0) n = 1;
        float mx = sx / n, mz = sz / n;
        float tx = mx + 1.7f, tz = mz - 1.2f;
        if (tx > 2.5f) tx = mx - 1.7f;
        if (tz < -2.5f) tz = -2.5f;
        float dx = tx - ref.x, dz = tz - ref.z;
        ref.speed = 0;
        if (dx * dx + dz * dz > 0.04f) { ref.x += dx * 0.04f; ref.z += dz * 0.04f; ref.speed = 0.02f; ref.walk += 0.18f; }
        turn_to(&ref, atan2f(mx - ref.x, mz - ref.z) * 57.2958f, 6);
        Pose p = P_STAND;
        float s = sinf(ref.walk), amp = ref.speed > 0 ? 1.0f : 0.0f;
        p.hip[0] += 20 * s * amp; p.hip[1] -= 20 * s * amp;
        p.kn[0] += (s < 0 ? -s * 28 : 3) * amp; p.kn[1] += (s > 0 ? s * 28 : 3) * amp;
        p.sh[0] = 30; p.sh[1] = 30; p.el[0] = 70; p.el[1] = 70; p.roll[0] = 14; p.roll[1] = 14;  // hands on knees-ish
        p.torso = 18;
        pose_lerp(&ref.pose, &ref.pose, &p, 0.3f);
    }
}

// Submissions, five phases as in TNA Impact DS: In (lock it in, no escape), Cyc (the defender fights the hold),
// Wrench (tighter, damage twice as fast), Out (let go, both men get up) and Win (the tap-out ending before the bell).
static void sub_release(W *a, W *d)
{
    if (sub_ph == 3 || sub_ph == 4) return;
    sub_ph = 3;
    set_state(a, S_SUB_A, SUB_HOLD[a->sub].out);
    set_state(d, S_SUB_D, SUB_HOLD[a->sub].out);
}

static void update_sub(void)
{
    if (match_over) return;
    int di = -1, ai = -1;
    for (int i = 0; i < NR; i++) if (w[i].alive && w[i].state == S_SUB_D) { di = i; break; }
    for (int i = 0; i < NR; i++) if (i != di && w[i].state == S_SUB_A) { ai = i; break; }
    if (di < 0 || ai < 0) {                          // nobody in the hold: free the holder and forget the phases
        if (ai >= 0) { set_state(&w[ai], S_IDLE, 0); w[ai].cool = 18; }
        sub_ph = 0; sub_started = 0;
        return;
    }
    W *d = &w[di], *a = &w[ai];
    const SubHold *h = &SUB_HOLD[a->sub];
    if (!sub_started) sub_started = 1;
    sub_tot++;
    if (sub_ph == 3) {                               // Out: the hold is released, both men come up
        if (a->t >= a->dur) {
            set_state(a, S_IDLE, 0); a->cool = 18;
            set_state(d, S_GETUP, 70); d->esc = 0;
            sub_ph = 0; sub_started = 0;
        }
        return;
    }
    if (sub_ph == 4) {                               // Win: the tap-out ending plays, then the bell
        if (a->t >= a->dur) {
            static char how[32]; strcpy(how, SUB_NAME[a->sub]); strcat(how, " - TAPPED OUT");
            set_state(d, S_DOWN, 99999);
            end_match(ai, how);
            sub_ph = 0; sub_started = 0;
        }
        return;
    }
    if (sub_ph == 0) {                               // In: the hold is locked in; no escape yet
        if (a->t >= a->dur) {
            sub_ph = 1;
            set_state(a, S_SUB_A, h->cyc);
            set_state(d, S_SUB_D, h->cyc);
        }
        return;
    }
    if (di == 1) {                                   // the CPU fights the hold, but a worn-down rival cannot keep it up:
        int hp = d->health, chance = hp > 60 ? 4 : hp > 35 ? 8 : 14;   // at full health he escapes, at half he just fails
        if ((rand() % chance) == 0) d->esc += 3;
    }
    if (match_type != MT_NODQ && match_type != MT_CAGE && (fabsf(d->x) > 2.25f || fabsf(d->z) > 2.25f) && sub_tot > 40) {
        banner_text("ROPE BREAK!", RGB15(31, 26, 10));       // the ropes save him
        sub_release(a, d);
        return;
    }
    if (d->esc >= SUB_ESCAPE) {
        banner_text("ESCAPED THE HOLD", RGB15(31, 31, 31));
        crowd_cheer(1); comment("HE FOUGHT HIS WAY OUT OF IT!", 110);
        hurt(d, 3);
        sub_release(a, d);
        return;
    }
    if (sub_tot >= SUB_TAP) {                         // the ref has seen enough: he calls for the bell
        if (match_type == MT_RUMBLE) {                  // safety net: a rumble hold never wins the match
            banner_text("ROPE BREAK!", RGB15(31, 26, 10));
            sub_release(a, d);
            return;
        }
        banner_text("TAP OUT!", RGB15(31, 26, 10));
        sub_ph = 4;
        set_state(a, S_SUB_A, h->win);
        set_state(d, S_SUB_D, h->win);
        return;
    }
    if (sub_ph == 1) {                                // Cyc: the hold stays on; one point of damage every half second
        if (a->t % 30 == 0) { hurt(d, 1); gain(a, 1); }
        if (a->t >= a->dur) {                         // and then the attacker wrenches it in
            sub_ph = 2;
            set_state(a, S_SUB_A, h->wrench);
            set_state(d, S_SUB_D, h->wrench);
            banner_text("WRENCHING IT IN!", RGB15(31, 26, 10));
        }
    } else {                                          // Wrench: tighter, damage twice as fast, then back to the loop
        if (a->t % 15 == 0) { hurt(d, 1); gain(a, 1); }
        if (a->t >= a->dur) {
            sub_ph = 1;
            set_state(a, S_SUB_A, h->cyc);
            set_state(d, S_SUB_D, h->cyc);
        }
    }
}

// A wrestler in a lockup can turn it around with a quick press: the most satisfying thing in a wrestling game.
static void reverse_lock(W *me, W *them)
{
    if (me->state != S_LOCK_D || me->t >= wr_rev || them->state != S_LOCK_A) return;
    me->yaw = face_to(me, them); them->yaw = face_to(them, me);
    me->state = S_LOCK_A; me->t = 0; me->dur = 24; me->cool = 0;
    them->state = S_LOCK_D; them->t = 0; them->dur = 24; them->cool = 0;
    me->mv = in_dir; them->mv = rand() % 5;
    hurt(them, 4); gain(me, 10); sfx(SFX_HIT); crit_rev++;
    crowd_gasp(); comment("TURNED IT AROUND! GREAT COUNTER!", 110);
    banner_text("COUNTERED THE LOCKUP!", RGB15(31, 26, 10));
    motion_hit(&me->mo, 0.4f);
}

// Resolve a pin attempt: kickouts depend on health; the player mashes A/B to escape.
static void update_pin(void)
{
    if (ref.state != S_COVER) return;
    int pi = -1;
    for (int i = 0; i < NR; i++) if (w[i].state == S_PINNED) { pi = i; break; }
    if (pi < 0) return;
    W *p = &w[pi], *a = NULL;
    for (int i = 0; i < NR; i++) if (i != pi && w[i].state == S_COVER) a = &w[i];
    if (!a) return;
    int ph = ref.t % 50;
    int kick = 0;
    if (pin_esc > 0) {
        pin_esc--;
        if (pi == 0) {                                 // the player: each press of A or B buys several frames
            int presses = mash - pin_mash_seen; pin_mash_seen = mash;
            if (presses > 0) pin_esc -= presses * (pin_count >= 2 ? 12 : 8);
        }
    }
    if (pin_esc <= 0) kick = 1;
    int ropes = fabsf(p->x) > 2.25f || fabsf(p->z) > 2.25f;
    if (match_type == MT_NODQ || match_type == MT_CAGE) ropes = 0;   // no rope breaks
    if (ropes && ph == 34 && pin_count >= 1) {           // foot on the ropes: count stops
        banner(14);
        kick = 2;
    }
    if (kick) {
        if (kick == 1) banner(4);
        if (kick == 1 && pin_count >= 2) { crit_near += 15; banner_text("KICKED OUT AT 2!", RGB15(31, 26, 10));
            crowd_gasp(); crowd_cheer(1); comment("KICKED OUT AT TWO! THE CROWD IS ON THEIR FEET!", 140); }   // the near fall
        set_state(p, S_GETUP, 70);
        set_state(a, S_GETUP, 70);
        a->pose = P_SIT;
        set_state(&ref, S_IDLE, 0);
        a->cool = 30;
        return;
    }
    if (pin_count >= 3) end_match(widx(a), NULL);
}

static void end_match(int wi, const char *how)
{
    W *win = &w[wi], *los = NULL;
    for (int i = 0; i < NR; i++) if (i != wi && w[i].alive) { los = &w[i]; break; }
    if (!los) los = &w[0];
    /* ---- the critic: heat, selling, near falls and the finish, into one grade and one line */
    {
        int fin = crit_big ? 25 : 8;                       /* a finish off a big move is worth more than a roll-up */
        int revb = crit_rev > 3 ? 15 : crit_rev * 5;        /* timed counters lift a match, up to 15 */
        int sc = crit_heat + crit_sell + crit_near + revb + fin;
        if (crit_heat > 45) sc -= crit_heat - 45;          /* heat plateaus: a hundred strikes is not a classic */
        if (sc > 100) sc = 100; if (sc < 0) sc = 0;
        crit_score = sc;
        crit_grade = sc >= 88 ? 'S' : sc >= 74 ? 'A' : sc >= 58 ? 'B' : sc >= 40 ? 'C' : 'D';
        crit_line = crit_grade == 'S' ? "The crowd never sat down. That is a main event."
                  : crit_grade == 'A' ? "Hot finish. They bought every near fall."
                  : crit_grade == 'B' ? "Solid work. More heat in the middle lifts it."
                  : crit_grade == 'C' ? "They watched. They did not stand up."
                  : "Too quiet. Work the crowd first.";
    }
    match_over = 1; win_idx = wi; sub_ph = 0; sub_started = 0; sfx(SFX_BELL); sfx(SFX_CROWD); bgm_stop();
    announcer_say(1);
    if (cast_heel(win->id)) crowd_boo(1); else crowd_cheer(2);
    { char cb[64]; strcpy(cb, "IT'S OVER! "); strcat(cb, cast_name(win->id)); strcat(cb, " TAKES IT!"); comment(cb, 400); }
    exit_sx = fabsf(win->x) > fabsf(win->z);                 // which side he will leave the ring by
    exit_sg = (exit_sx ? win->x : win->z) < 0 ? -1 : 1;
    char b[40]; strcpy(b, cast_name(win->id)); strcat(b, " WINS!  GRADE "); b[strlen(b)] = crit_grade; b[strlen(b) + 1] = 0;
    banner_text(b, wi == 0 ? RGB15(16, 24, 31) : RGB15(31, 14, 14)); ban_timer = 0; won = (wi == 0);
    /* ---- the belts. A title changes hands on a singles result only, and the winner must be allowed to hold it. */
    if (title_belt >= 0 && match_type != MT_RUMBLE) {
        int b = title_belt;
        if (wi == 0 && !(player_belts & BIT(b))) {          // the player is the new champion
            belt_holder[b] = (signed char)win->id; player_belts |= (u8)BIT(b);
            char t[64]; strcpy(t, "NEW CHAMPION: "); strcat(t, BELT_NAME[b]);
            fill_rect(sub, 0, 172, 255, 191, RGB15(2, 2, 6)); draw_text(sub, font_ui_bin, 6, 178, t, RGB15(31, 26, 6));
        } else if (wi != 0 && (player_belts & BIT(b)) && belt_ok(b, win->id, los->id)) {   // the player drops it
            belt_holder[b] = (signed char)win->id; player_belts &= (u8)~BIT(b);
            char t[64]; strcpy(t, "TITLE LOST: "); strcat(t, BELT_NAME[b]);
            fill_rect(sub, 0, 172, 255, 191, RGB15(2, 2, 6)); draw_text(sub, font_ui_bin, 6, 178, t, RGB15(31, 12, 8));
        }
    }
    if (how) draw_text_c(sub, font_ui_bin, 128, 104, how, RGB15(31, 28, 12));
    draw_text_c(sub, font_ui_bin, 128, 101, crit_line, RGB15(26, 27, 31));   /* the report card line */
    set_state(&ref, S_IDLE, 0);
    if (win->state == S_COVER) { set_state(win, S_GETUP, 70); win->pose = P_SIT; }
    if (win->state == S_SUB_A) { set_state(win, S_GETUP, 70); win->pose = P_KNEEL; }   // let go of the hold and stand up to win
    if (!standing(los) && los->state != S_DOWN) { los->state = S_DOWN; los->t = 0; }
    if (los->state == S_DOWN || los->state == S_PINNED) { los->state = S_DOWN; los->dur = 99999; }
}

/* ---- the match report: the critic's card and the numbers behind it, shown after the bell ---- */
static void match_report(void)
{
    u16 *fb = sub;
    char b[80];
    int secs = (int)((frame - match_start) / 60);
    fill_rect(fb, 4, 70, 252, 170, RGB15(2, 2, 6));
    fill_rect(fb, 4, 70, 252, 71, RGB15(29, 23, 7));
    draw_text(fb, font_big_bin, 8, 74, "MATCH REPORT", RGB15(31, 26, 8));
    sprintf(b, "%s WINS  GRADE %c", cast_name(w[win_idx].id), crit_grade);
    draw_text(fb, font_ui_bin, 8, 96, b, RGB15(31, 31, 31));
    sprintf(b, "TIME %d:%02d   SCORE %d", secs / 60, secs % 60, crit_score);
    draw_text(fb, font_ui_bin, 8, 108, b, RGB15(26, 28, 31));
    sprintf(b, "HEAT %d  SELLING %d  NEAR FALLS %d", crit_heat, crit_sell, crit_near);
    draw_text(fb, font_ui_bin, 8, 120, b, RGB15(24, 26, 31));
    sprintf(b, "COUNTERS %d  BIG FINISH %s", crit_rev, crit_big ? "YES" : "NO");
    draw_text(fb, font_ui_bin, 8, 132, b, RGB15(24, 26, 31));
    draw_text_fit(fb, font_ui_bin, 128, 146, crit_line, RGB15(31, 28, 12), 240);
    draw_text(fb, font_ui_bin, 8, 160, "START: CONTINUE", RGB15(20, 21, 27));
}

// After the bell the winner steps between the ropes and leaves the ring the way he came in.
static void ring_exit(W *p)
{
    float s = exit_sx ? p->x : p->z, a = fabsf(s);
    p->yaw = exit_sx ? (exit_sg > 0 ? 90.0f : -90.0f) : (exit_sg > 0 ? 0.0f : 180.0f);
    if (a < 3.62f) { if (exit_sx) p->x += exit_sg * 0.012f; else p->z += exit_sg * 0.012f; }
    p->speed = 0.012f;
    if (a < 2.40f) {                                     // walk to the ropes
        p->walk += 0.14f;
        Pose q = P_STAND; float sn = sinf(p->walk);
        q.hip[0] += 22 * sn; q.hip[1] -= 22 * sn; q.kn[0] += sn < 0 ? -sn * 30 : 3; q.kn[1] += sn > 0 ? sn * 30 : 3;
        q.sh[0] -= 16 * sn; q.sh[1] += 16 * sn; q.torso = -4; q.head = -6;
        pose_lerp(&p->pose, &p->pose, &q, 0.3f);
    } else if (a < 3.10f) {                              // step between the middle and the top rope
        float k = (a - 2.40f) / 0.70f; if (k < 0) k = 0; if (k > 1) k = 1;
        Pose q;
        if (k < 0.35f) pose_lerp(&q, &P_APRON, &P_ROPEA, k / 0.35f);
        else if (k < 0.80f) pose_lerp(&q, &P_ROPEA, &P_ROPEB, (k - 0.35f) / 0.45f);
        else pose_lerp(&q, &P_ROPEB, &P_STAND, (k - 0.80f) / 0.20f);
        pose_lerp(&p->pose, &p->pose, &q, 0.25f);
    } else if (a < 3.62f) {                              // step down off the apron to the floor
        p->walk += 0.18f;
        float k = (a - 3.38f) / 0.24f; if (k < 0) k = 0; if (k > 1) k = 1;
        p->base = -MAT_Y * k;
        Pose q = P_STEP; float sn = sinf(p->walk);
        q.hip[0] = sn < 0 ? 50 : 4; q.kn[0] = sn < 0 ? 60 : 10;
        q.hip[1] = sn > 0 ? 50 : 4; q.kn[1] = sn > 0 ? 60 : 10;
        pose_lerp(&p->pose, &p->pose, &q, 0.3f);
    } else {
        p->base = -MAT_Y;                                // on the floor, out of the ring
        pose_lerp(&p->pose, &p->pose, &P_STAND, 0.2f);
    }
}

// One frame of the walk from the stage to the ring: the ramp, the steel steps, the apron and the step between the
// ropes. Returns 1 when he has reached the mark.
static int walk_in(W *p, float goal)
{
    const float foot = -4.90f;                            // foot of the ring steps
    const float deck = -(HALF + 0.42f);                   // top step, level with the apron
    const float apron = -(HALF + 0.10f);                  // on the apron, just outside the ropes
    if (p->z < foot) {                                    // walk the ramp
        p->speed = 0.055f; p->z += p->speed; p->walk += 0.30f; p->yaw = 0;
        Pose q = P_STAND; float s = sinf(p->walk);
        q.hip[0] += 22 * s; q.hip[1] -= 22 * s; q.kn[0] += s < 0 ? -s * 30 : 3; q.kn[1] += s > 0 ? s * 30 : 3;
        q.sh[0] -= 16 * s; q.sh[1] += 16 * s; q.torso = -4; q.head = -6;
        pose_lerp(&p->pose, &p->pose, &q, 0.3f);
        return 0;
    }
    if (p->z < deck) {                                    // climb the steel steps up to the apron
        p->speed = 0.040f; p->z += p->speed; p->walk += 0.38f; p->yaw = 0;
        float k = (p->z - foot) / (deck - foot); if (k < 0) k = 0; if (k > 1) k = 1;
        float st = k * 3.0f;
        int tr = (int)st; float fr = st - tr;
        if (fr < 0.70f) fr = 0; else fr = (fr - 0.70f) / 0.30f;
        p->base = -MAT_Y + MAT_Y * ((tr + fr) / 3.0f);
        Pose q = P_STEP; float s = sinf(p->walk);
        q.hip[0] = s < 0 ? 62 : 4; q.kn[0] = s < 0 ? 74 : 10;
        q.hip[1] = s > 0 ? 62 : 4; q.kn[1] = s > 0 ? 74 : 10;
        pose_lerp(&p->pose, &p->pose, &q, 0.3f);
        return 0;
    }
    if (p->z < apron) {                                   // stand on the apron and reach for the top rope
        p->base = 0; p->speed = 0.030f; p->z += p->speed; p->walk += 0.26f; p->yaw = 0;
        pose_lerp(&p->pose, &p->pose, &P_APRON, 0.2f);
        return 0;
    }
    if (p->z < -2.35f) {                                  // step between the middle and the top rope
        p->base = 0; p->speed = 0.014f; p->z += p->speed; p->yaw = 0;
        float k = (p->z - apron) / (-2.35f - apron); if (k < 0) k = 0; if (k > 1) k = 1;
        Pose q;
        if (k < 0.40f) pose_lerp(&q, &P_APRON, &P_ROPEA, k / 0.40f);
        else if (k < 0.78f) pose_lerp(&q, &P_ROPEA, &P_ROPEB, (k - 0.40f) / 0.38f);
        else pose_lerp(&q, &P_ROPEB, &P_STAND, (k - 0.78f) / 0.22f);
        pose_lerp(&p->pose, &p->pose, &q, 0.25f);
        return 0;
    }
    p->base = 0;
    if (p->z < goal) { p->z += 0.045f; p->walk += 0.26f; pose_lerp(&p->pose, &p->pose, &P_STAND, 0.2f); return 0; }
    return 1;
}

// ---------------------------------------------------------------- Rumble Royale
// Four men in the ring at once. A new wrestler walks down every sixty seconds, and the only way out is over the top
// rope: a grapple close to the ropes throws the rival out, and the last man in the ring wins the match.
#define RUMBLE_TICK 1800                                  // frames between entrants (30 seconds)
#define RUMBLE_MEN  5                                     // how many come down after the first two
static int rumble_t, rumble_queue, rumble_next;
static const int RUMBLE_ROSTER[] = { C_VIPER, C_JOE, C_MICHELLE, C_DANNY, C_REBECCA, C_CLIFF, C_SQUID, C_VANE, C_THIEF, C_MONTE, C_HEATHER, C_DEX, C_AUSTIN, C_STEVE };
#define RUMBLE_N ((int)(sizeof RUMBLE_ROSTER / sizeof RUMBLE_ROSTER[0]))

static int rope_near(const W *p) { return fabsf(p->x) > 2.15f || fabsf(p->z) > 2.15f; }

static void toss_out(W *a, W *d)
{
    a->yaw = face_to(a, d);
    set_state(a, S_TOSS, 30);
    set_state(d, S_TOSSED, 120);
    d->ox = d->x; d->oz = d->z;
    if (fabsf(d->x) > fabsf(d->z)) { d->tx = d->x > 0 ? 4.4f : -4.4f; d->tz = d->z; }
    else { d->tx = d->x; d->tz = d->z > 0 ? 4.4f : -4.4f; }
    d->health -= 6; if (d->health < 0) d->health = 0;
    banner_text("OVER THE TOP ROPE!", RGB15(31, 26, 10));
    sfx(SFX_SLAM);
}

static int free_slot(void)
{
    for (int i = 1; i < NR; i++) if (!w[i].alive && !w[i].look) return i;              // never used yet
    for (int i = 1; i < NR; i++) if (!w[i].alive && w[i].state == S_IDLE) return i;    // out and standing outside
    return -1;
}

// 1 if that wrestler is already part of this rumble (in the ring, eliminated, or still to come's slot).
static int rumble_taken(int id)
{
    for (int i = 0; i < NR; i++) if (w[i].look && w[i].id == id) return 1;
    return 0;
}

static void rumble_enter(void)
{
    int s = free_slot();
    if (s < 0 || rumble_queue <= 0) return;
    int guard = 0;
    while (guard++ < RUMBLE_N && rumble_taken(RUMBLE_ROSTER[rumble_next % RUMBLE_N])) rumble_next++;
    int id = RUMBLE_ROSTER[rumble_next % RUMBLE_N]; rumble_next++;
    w[s] = (W){ .look = cast_look(id), .id = id, .alive = 1, .x = 0, .z = -7.0f, .yaw = 0, .base = -MAT_Y,
                .health = 100, .spirit = 30, .pose = P_STAND };
    set_state(&w[s], S_ENTER, 0);
    rumble_queue--; rumble_t = 0;
    char b[40]; strcpy(b, cast_name(id)); strcat(b, " IS IN!");
    banner_text(b, RGB15(31, 26, 10));
}

// Who walks down next, without taking him out of the queue.
static int rumble_next_id(void)
{
    int guard = 0, n = rumble_next;
    while (guard++ < RUMBLE_N && rumble_taken(RUMBLE_ROSTER[n % RUMBLE_N])) n++;
    return RUMBLE_ROSTER[n % RUMBLE_N];
}

// The countdown clock and the name of the next entrant, on the bottom screen beside the health bars.
static void rumble_clock(u16 *fb)
{
    char b[48];
    fill_rect(fb, 128, 29, 254, 65, RGB15(2, 2, 6));
    if (rumble_queue > 0) {
        if (free_slot() < 0) strcpy(b, "NEXT IN: RING FULL");
        else {
            int s = (RUMBLE_TICK - rumble_t + 59) / 60; if (s < 0) s = 0;
            sprintf(b, "NEXT IN 0:%02d", s);
        }
        draw_text_c(fb, font_ui_bin, 190, 34, b, RGB15(31, 28, 8));
        strcpy(b, "NEXT: "); strcat(b, cast_name(rumble_next_id()));
        draw_text_fit(fb, font_ui_bin, 190, 48, b, RGB15(31, 31, 31), 122);
    } else {
        draw_text_c(fb, font_ui_bin, 190, 34, "ALL IN!", RGB15(31, 28, 8));
        draw_text_c(fb, font_ui_bin, 190, 48, "LAST MAN WINS", RGB15(31, 31, 31));
    }
}

static void rumble_setup(void)
{
    w[0].alive = w[1].alive = 1;
    w[0].x = 0; w[0].z = 1.2f; w[0].yaw = 180; w[0].base = 0; w[0].pose = P_STANCE; set_state(&w[0], S_IDLE, 0);
    w[1].x = 0; w[1].z = -1.2f; w[1].yaw = 0; w[1].base = 0; w[1].pose = P_STANCE; set_state(&w[1], S_IDLE, 0);
    rumble_queue = RUMBLE_MEN; rumble_t = 0; rumble_next = 0;
}

static void rumble_tick(void)
{
    if (match_over || rumble_queue <= 0) return;
    if (rumble_t < RUMBLE_TICK) { rumble_t++; return; }
    rumble_enter();                                   // waits here while all four corners are taken
}

static void rumble_check(void)
{
    if (match_over || match_type != MT_RUMBLE) return;
    int last = -1, n = 0;
    for (int i = 0; i < NR; i++) if (w[i].alive) { last = i; n++; }
    if (!w[0].alive) { end_match(n ? last : 1, "THROWN OUT OF THE RING"); return; }
    if (n == 1 && rumble_queue == 0) end_match(last, "LAST MAN IN THE RING");
}

// Last Man Standing: whenever someone is down the ref counts to ten; the player mashes A/B to beat it.
static void update_lms(void)
{
    if (match_type != MT_LMS || match_over) return;
    if (lms_down < 0) {
        for (int i = 0; i < 2; i++)
            if (w[i].state == S_DOWN && w[i].t > 20) { lms_down = i; lms_count = 0; lms_t = 0; lms_mash = 0; w[i].dur = 99999; lms_downs[i]++; break; }
        return;
    }
    W *d = &w[lms_down];
    if (d->state != S_DOWN) { lms_down = -1; return; }
    if (++lms_t % 50 == 0) {
        lms_count++; sfx(SFX_COUNT);
        char b[4]; if (lms_count >= 10) strcpy(b, "10"); else { b[0] = '0' + lms_count; b[1] = 0; }
        banner_text(b, RGB15(31, 31, 31)); ban_timer = 45;
        if (lms_count >= 10) { end_match(1 - lms_down, "COULD NOT ANSWER THE 10 COUNT"); lms_down = -1; return; }
    }
    int up;
    if (lms_down == 1) {
        int need = (d->health > 60 ? 2 : d->health > 40 ? 4 : d->health > 25 ? 6 : d->health > 12 ? 8 : 11) + lms_downs[1] - 1;
        up = lms_count >= need && lms_t % 50 == 25;
    } else up = lms_mash >= 6 + (100 - d->health) / 4 + 8 * (lms_downs[0] - 1);
    if (up) { set_state(d, S_GETUP, 70); lms_down = -1; }
}

// Steel cage: dark mesh walls on all four sides of the ring with bars and rails.
static void draw_cage(void)
{
    if (match_type != MT_CAGE) return;
    const float e = HALF + 0.02f, y0 = MAT_Y, y1 = MAT_Y + 3.6f;
    glBindTexture(0, 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(12));
    BEGIN(GL_QUADS);
    C(70, 72, 80);
    for (int side = 0; side < 4; side++) {
        for (int i = 0; i <= 12; i++) {                       // vertical bars
            float u = -e + i * (2 * e / 12), t = 0.035f;
            float ax, az, bx, bz;
            if (side < 2) { float z = side ? e : -e; ax = u - t; bx = u + t; az = bz = z; }
            else { float x = side == 3 ? e : -e; az = u - t; bz = u + t; ax = bx = x; }
            V(ax, y0, az); V(bx, y0, bz); V(bx, y1, bz); V(ax, y1, az);
        }
        for (int j = 0; j < 3; j++) {                         // rails
            float yy = y0 + 0.05f + j * 1.75f, h = 0.06f;
            if (side < 2) { float z = side ? e : -e; V(-e, yy, z); V(e, yy, z); V(e, yy + h, z); V(-e, yy + h, z); }
            else { float x = side == 3 ? e : -e; V(x, yy, -e); V(x, yy, e); V(x, yy + h, e); V(x, yy + h, -e); }
        }
    }
    END();
    glPolyFmt(POLY_ALPHA(7) | POLY_CULL_NONE | POLY_ID(13));    // chain-link haze
    BEGIN(GL_QUADS);
    C(40, 42, 50);
    V(-e, y0, -e); V(e, y0, -e); V(e, y1, -e); V(-e, y1, -e);
    V(-e, y0, e); V(e, y0, e); V(e, y1, e); V(-e, y1, e);
    V(-e, y0, -e); V(-e, y0, e); V(-e, y1, e); V(-e, y1, -e);
    V(e, y0, -e); V(e, y0, e); V(e, y1, e); V(e, y1, -e);
    END();
}

static void draw_shadow(float x, float z, float base, float r)
{
    poly(10, 40);
    glBindTexture(0, 0);
    BEGIN(GL_QUADS);
    C(0, 0, 0);
    float y = (base < -0.5f ? 0.03f : MAT_Y + 0.012f);
    for (int i = 0; i < 8; i += 2) {
        float a0 = i * 0.785f, a1 = (i + 1) * 0.785f, a2 = (i + 2) * 0.785f;
        V(x, y, z); V(x + cosf(a0) * r, y, z + sinf(a0) * r);
        V(x + cosf(a1) * r, y, z + sinf(a1) * r); V(x + cosf(a2) * r, y, z + sinf(a2) * r);
    }
    END();
}

// Weapons on the mat, a weapon in a hand, and blood on a bleeding wrestler.
static void draw_props(void)
{
    if (match_type != MT_NODQ) return;
    glBindTexture(0, 0);
    for (int i = 0; i < PROP_N; i++) {
        Prop *p = &props[i];
        if (p->state) continue;
        glPushMatrix();
        glTranslatef(p->x * SC, MAT_Y * SC, p->z * SC);
        glRotateY(p->yaw);
        if (p->kind == 0) {                              // steel chair, folded flat on the canvas
            box(-0.22f, 0.02f, -0.20f, 0.22f, 0.05f, 0.20f, 152, 154, 162);
            box(-0.22f, 0.05f, -0.26f, 0.22f, 0.46f, -0.20f, 132, 134, 142);
            for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2)
                box(sx * 0.22f - 0.02f, 0.0f, sz * 0.20f - 0.02f, sx * 0.22f + 0.02f, 0.03f, sz * 0.20f + 0.02f, 108, 110, 118);
        } else {                                        // kendo stick, lying across the canvas
            box(-0.03f, 0.01f, -0.55f, 0.03f, 0.05f, 0.55f, 198, 158, 96);
            box(-0.04f, 0.01f, 0.42f, 0.04f, 0.06f, 0.55f, 120, 86, 52);
        }
        glPopMatrix(1);
    }
}
static void draw_wear(const Look *lk, float x, float z, float yaw, const Pose *p, int wep, int bleed)
{
    if (!wep && !bleed) return;
    float h = lk->height;
    glBindTexture(0, 0);
    glPushMatrix();
    glTranslatef(x * SC, (MAT_Y + 1.02f * h) * SC, z * SC);
    glRotateY(yaw);
    glTranslatef(p->px * SC, p->py * SC, p->pz * SC);
    glRotateZ(p->bank); glRotateY(p->hipy); glRotateX(p->body);
    glScalef(h, h, h);
    if (bleed) {                                        // blood from the hairline, the nose and a smear on the chest
        box(-0.10f, 0.66f, 0.05f, 0.01f, 0.70f, 0.09f, 150, 8, 12);
        box(-0.03f, 0.61f, 0.07f, 0.05f, 0.66f, 0.10f, 172, 14, 18);
        box(-0.005f, 0.55f, 0.075f, 0.03f, 0.61f, 0.10f, 128, 6, 10);
        box(-0.15f, 0.28f, 0.10f, 0.02f, 0.40f, 0.13f, 138, 10, 12);
    }
    if (wep) {                                          // the weapon sits in the right hand: walk the same chest and
        float sx = (lk->fem ? 0.172f : 0.218f) * lk->build;   // arm chain that draw_wrestler uses, then the forearm, so
        glPushMatrix();                                 // it follows the arm through the whole swing
        glTranslatef(0, 0.06f, 0);
        glRotateY(p->twist);
        glRotateX(p->torso);
        glTranslatef(sx, 0.47f, 0);
        glRotateZ(p->roll[0]);
        glRotateX(-p->sh[0]);
        glTranslatef(0, -0.30f, 0);
        glRotateX(-p->el[0]);
        glTranslatef(0, -0.30f, 0);                     // the hand
        glRotateZ(-12); glRotateX(-8);                  // tilt it out and away from the ribs
        if (wep == 1) {                                 // folded steel chair, gripped by the top of the back
            box(-0.035f, -0.05f, -0.05f, 0.035f, 0.05f, 0.05f, 96, 98, 106);
            box(-0.20f, -0.52f, -0.03f, 0.20f, -0.06f, 0.03f, 152, 154, 162);   // seat and back, folded flat
            box(-0.22f, -0.57f, -0.04f, 0.22f, -0.50f, 0.04f, 130, 132, 140);   // far rail
            box(-0.17f, -0.46f, 0.03f, -0.12f, -0.14f, 0.07f, 108, 110, 118);   // the folded legs
            box(0.12f, -0.46f, 0.03f, 0.17f, -0.14f, 0.07f, 108, 110, 118);
        } else {                                        // kendo stick, a metre of bamboo out of the fist
            box(-0.03f, -0.14f, -0.03f, 0.03f, 0.05f, 0.03f, 120, 86, 52);      // wrapped grip
            box(-0.025f, -1.04f, -0.025f, 0.025f, -0.10f, 0.025f, 198, 158, 96);
            box(-0.06f, -0.12f, -0.06f, 0.06f, -0.09f, 0.06f, 60, 54, 44);      // tsuba ring
        }
        glPopMatrix(1);
    }
    glPopMatrix(1);
}

static void draw_people(void)
{
    lights_on();
    draw_props();
    for (int i = 0; i < NR; i++) {
        W *q = &w[i];
        if (!q->look) continue;
        if (q->state != q->mstate) {                      // state edges trigger the physical reactions
            W *foe = nearest_rival(q);
            float bx = foe ? q->x - foe->x : 0, bz = foe ? q->z - foe->z : 1;   // direction the blow travels (attacker -> victim)
            if (q->state == S_HIT) motion_hit_dir(&q->mo, 0.6f, bx, bz, q->yaw);
            else if (q->state == S_KNOCK) { motion_hit_dir(&q->mo, 1.0f, bx, bz, q->yaw); motion_fall(&q->mo, 0.15f, 0.8f); }
            else if (q->state == S_DOWN && q->mstate != S_GETUP && q->mstate != S_COVER && q->mstate != S_PINNED) motion_fall(&q->mo, 0.45f, 1.6f);
            else if (q->state == S_SUPLEX_D || q->state == S_FIN_D) motion_hit(&q->mo, 0.8f);
            q->mstate = q->state;
        }
        static const signed char CLS[S_TOSSED + 1] = {                // one motion class per state, indexed by the state
            [S_IDLE] = MC_IDLE, [S_STRIKE] = MC_STRIKE, [S_HIT] = MC_DODGE, [S_LOCK_A] = MC_GRAPPLE, [S_LOCK_D] = MC_GRAPPLE,
            [S_SUPLEX_A] = MC_THROW, [S_SUPLEX_D] = MC_THROW, [S_DOWN] = MC_FALL, [S_GETUP] = MC_GETUP, [S_COVER] = MC_PIN,
            [S_PINNED] = MC_PIN, [S_TAUNT] = MC_TAUNT, [S_ENTER] = MC_TAUNT, [S_WIN] = MC_TAUNT, [S_KICK] = MC_KICK,
            [S_LARIAT] = MC_STRIKE, [S_KNOCK] = MC_FALL, [S_FIN_A] = MC_THROW, [S_FIN_D] = MC_THROW, [S_CLIMB] = MC_CLIMB,
            [S_CHAIN] = MC_STRIKE, [S_GROUND] = MC_KICK, [S_DROP] = MC_AERIAL, [S_BLOCK] = MC_DODGE, [S_BOOT] = MC_KICK,
            [S_SPEAR] = MC_STRIKE, [S_TOPR] = MC_AERIAL, [S_SUB_A] = MC_GRAPPLE, [S_SUB_D] = MC_GRAPPLE,
            [S_SWING] = MC_STRIKE, [S_TOSS] = MC_GRAPPLE, [S_TOSSED] = MC_FALL };
        int cls = CLS[q->state]; if (cls == MC_IDLE && q->run && q->speed > 0.005f) cls = MC_RUN;
        motion_phys(&q->mo, q->x, q->z, q->yaw, q->look->build * q->look->height * q->look->height, q->health < 30 ? (30 - q->health) / 30.0f : 0);
        Pose p; motion_step(&q->mo, &q->pose, cls, &p); p.py += q->base;
        /* A body that is down takes its height from its own pose, not from a fixed drop: the lowest part of the pose
         * touches the surface every frame, so it cannot sink into the mat or float above it, and the same pose works on
         * the mat, the apron or the floor. The cover pose is left alone: that body lies across another one, and the
         * thrown body (S_TOSSED) is still in the air. */
        if (q->state == S_DOWN || q->state == S_GETUP || q->state == S_PINNED)
            p.py = pose_ground(q->look, &p, MAT_Y + q->base);
        draw_wrestler(w[i].look, w[i].x, w[i].z, w[i].yaw, &p, 2 + i);
        draw_wear(w[i].look, w[i].x, w[i].z, w[i].yaw, &p, w[i].wep, w[i].bleed);
    }
    draw_wrestler(cast_look(C_REF), ref.x, ref.z, ref.yaw, &ref.pose, 4);
    if (movein >= 0) {                                   // the partner at ringside, cheering or barking orders
        int cid = npc_cast_at(movein);
        if (cid >= 0) {
            Pose mp = mk(); mp.torso = 6; mp.head = -6;
            PAIR(mp.sh, 40, 40); PAIR(mp.roll, 18, 18); PAIR(mp.el, 80, 80);
            mp.kn[0] = 8; mp.kn[1] = 8;
            float ch = sinf(frame * 0.16f);
            if (crowd_hype > 45) { mp.sh[0] = 150 + 20 * ch; mp.sh[1] = 150 - 20 * ch; mp.el[0] = mp.el[1] = 20;
                mp.py = fabsf(ch) * 0.05f; }
            draw_wrestler(cast_look(cid), 3.15f, 2.35f, atan2f(-3.15f, -2.35f) * 57.2958f, &mp, 5);
            draw_shadow(3.15f, 2.35f, 0, 0.36f);
        }
    }
    for (int i = 0; i < NR; i++) {
        int id = w[i].id;
        if (id != C_MONTE || w[i].state != S_ENTER || w[i].base > -0.3f) continue;
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(6)); glBindTexture(0, 0);
        glPushMatrix();
        glTranslatef(w[i].x * SC, (MAT_Y + w[i].base) * SC, w[i].z * SC);
        box(-0.45f, 0, 0.1f, 0.45f, 0.18f, 0.9f, 60, 110, 200);            // buffer deck
        box(-0.5f, 0, 0.9f, 0.5f, 0.1f, 1.1f, 230, 230, 60);               // pad
        box(-0.04f, 0.18f, 0.12f, 0.04f, 1.1f, 0.2f, 150, 150, 160);       // handle
        box(-0.3f, 1.05f, 0.1f, 0.3f, 1.13f, 0.22f, 40, 40, 44);
        glPopMatrix(1);
    }
    for (int i = 0; i < NR; i++) if (w[i].look && w[i].base > -MAT_Y - 1) draw_shadow(w[i].x, w[i].z, w[i].base, 0.42f);
    draw_shadow(ref.x, ref.z, 0, 0.36f);
}

// ---------------------------------------------------------------- camera
static float cx, cy = 4.4f, cz = 9, tx, ty = 1.4f, tzz;
static void cam_follow(float ex, float ey, float ez, float lx, float ly, float lz, float k)
{
    cx += (ex - cx) * k; cy += (ey - cy) * k; cz += (ez - cz) * k;
    tx += (lx - tx) * k; ty += (ly - ty) * k; tzz += (lz - tzz) * k;
    cam_jolt *= 0.90f; if (cam_jolt < 0.01f) cam_jolt = 0;      /* a blow rings the camera, then it settles */
    float jx = ((frame & 1) ? cam_jolt : -cam_jolt) * 0.24f, jy = ((frame & 2) ? cam_jolt : -cam_jolt) * 0.13f;
    gluLookAt((cx + jx) * SC, (cy + jy) * SC, cz * SC, (tx + jx * 0.55f) * SC, (ty + jy * 0.55f) * SC, tzz * SC, 0, 1, 0);
}

// ---------------------------------------------------------------- the match
static const int BTN[4][4] = { { 8, 128, 58, 42 }, { 70, 128, 58, 42 }, { 132, 128, 58, 42 }, { 194, 128, 54, 42 } };

static void end_match(int wi, const char *how);

/* The stage pyro for an entrance: two columns that fire as the wrestler comes through the curtain and burn
 * out as he reaches the ramp, like the entrance in WrestleMania 2000. `scale` is 0 for a heel (house lights
 * drop to a red strobe instead of fireworks), 1 for most of the card and 2 for the household names (taller
 * columns, side jets and falling sparks). */
static int ent_belt = -1, ent_pyro = 1;      // the belt this entrance shows off, and how much pyro it earns
static int ent_cam_shot = -1;                // the camera shot the entrance is on, so cuts snap
/* Ramp edge lights: a chase of warm bulbs along both sides of the carpet, red for a heel. */
static void entrance_ramp(int t, int scale)
{
    poly(31, 0);
    for (int i = 0; i < 10; i++) {
        float z0 = -7.05f + i * 0.20f, z1 = z0 + 0.13f;
        int ph = (i * 2 - (t >> 2)) & 7;
        int on = ph < 3;
        int rr = scale <= 0 ? (on ? 150 : 46) : (on ? 255 : 70);
        int gg = scale <= 0 ? (on ? 24 : 18) : (on ? 214 - ph * 30 : 60);
        int bb = scale <= 0 ? (on ? 40 : 24) : (on ? 120 : 42);
        box(-1.10f, 0.015f, z0, -1.00f, 0.08f, z1, rr, gg, bb);
        box(1.00f, 0.015f, z0, 1.10f, 0.08f, z1, rr, gg, bb);
    }
}
/* A follow spot from the rig onto the wrestler, plus a pool of light on the floor. */
static void entrance_spot(const W *p)
{
    float px = p->x, pz = p->z;
    BIND(0);
    poly(12, 14);
    BEGIN(GL_TRIANGLES);
    C(255, 244, 210); V(-1.7f, 7.4f, -4.2f); C(255, 244, 210); V(-1.0f, 7.4f, -4.2f);
    C(255, 226, 160); V(px + 0.55f, 0.06f, pz + 0.55f); C(255, 226, 160); V(px - 0.55f, 0.06f, pz - 0.55f);
    END();
    BEGIN(GL_QUADS);
    C(255, 232, 170); V(px - 0.75f, 0.05f, pz - 0.75f); V(px + 0.75f, 0.05f, pz - 0.75f);
    V(px + 0.75f, 0.05f, pz + 0.75f); V(px - 0.75f, 0.05f, pz + 0.75f);
    END();
    poly(31, 0);
}
static void entrance_pyro(int t, int scale)
{
    if (t < 6 || t > 110) return;
    if (scale <= 0) {                             // heel: the house lights drop and pulse red
        if (t < 8 || t > 96) return;
        poly(6 + (int)(8 * fabsf(sinf(t * 0.35f))), 12);
        BIND(0);
        box(-1.05f, 0.02f, -7.15f, 1.05f, 0.05f, -5.35f, 150, 18, 26);
        box(-2.9f, 0.02f, -7.15f, -2.5f, 0.07f, -5.35f, 110, 12, 18);
        box(2.5f, 0.02f, -7.15f, 2.9f, 0.07f, -5.35f, 110, 12, 18);
        poly(31, 0);
        return;
    }
    if (scale > 1 && t < 14) t += (14 - t) / 2;      // a bigger name: the columns reach higher, sooner
    float k = (t - 6) / 90.0f;
    if (k > 1) k = 1;
    poly(k < 0.6f ? 31 : (int)(31 * (1.0f - k) * 1.7f), 9);
    for (int s = 0; s < 2; s++) {
        float x = s ? 1.7f : -1.7f;      /* inside the curtain line, so the camera keeps both columns in shot */
        if (scale > 1) x *= 1.25f;
        int ncol = scale > 1 ? 8 : 6;
        for (int i = 0; i < ncol; i++) {
            float u = k * 1.4f - i * 0.07f;
            if (u <= 0) continue;
            if (u > 1) u = 1;
            float y = 1.0f + u * (1.8f + i * (scale > 1 ? 0.26f : 0.20f)), sz = 0.10f - i * 0.008f;
            int c = 255 - i * 22;
            box(x - sz, y, -6.6f - sz, x + sz, y + sz * 3.0f, -6.6f + sz, c, (int)(c * 0.85f), (int)(c * 0.30f));
        }
    }
    poly(31, 0);
    if (scale > 1 && t > 10 && t < 90) {          // side jets on the stage for a big name
        float jk = (t - 10) / 80.0f;
        poly(22, 9);
        for (int s = 0; s < 2; s++) {
            float x = s ? -4.1f : 4.1f;
            for (int i = 0; i < 4; i++) {
                float y = 0.95f + jk * (1.2f + i * 0.25f);
                box(x - 0.06f, y, -8.0f, x + 0.06f, y + 0.42f, -7.88f, 250, 232 - i * 18, 170 - i * 20);
            }
        }
        poly(31, 0);
    }
    if (t > 14 && t < 106) {                      // falling sparks and confetti along the ramp
        int n = scale > 1 ? 26 : 12;
        for (int i = 0; i < n; i++) {
            u32 h = (u32)(i * 2654435761u) ^ (u32)(t * 97);
            float x = ((int)(h & 255) / 255.0f - 0.5f) * 5.0f;
            float z = -7.0f + ((int)((h >> 8) & 255) / 255.0f) * 6.0f;
            float y = 4.2f - (float)((t * (3 + (i & 3)) + (int)(h >> 16)) % 140) * 0.028f;
            if (y < 0.1f) continue;
            int c = (int)(h >> 24) & 3;
            int rr = c == 0 ? 255 : c == 1 ? 255 : c == 2 ? 200 : 255;
            int gg = c == 0 ? 214 : c == 1 ? 120 : c == 2 ? 160 : 250;
            int bb = c == 0 ? 70 : c == 1 ? 60 : c == 2 ? 240 : 250;
            box(x - 0.035f, y, z, x + 0.035f, y + 0.07f, z + 0.035f, rr, gg, bb);
        }
    }
}
/* The entrance camera director: a push-in on the stage, a side dolly along the ramp, a low ringside
 * angle on the steps and a tight shot as he steps between the ropes. Cuts snap; moves stay smooth. */
static void entrance_cam(const W *p, int t)
{
    float feet = MAT_Y + p->base;
    float tx0 = p->x, ty0 = feet + 1.05f, tz0 = p->z;
    float ex, ey, ez, k = 0.09f;
    int shot;
    if (t <= 1) ent_cam_shot = -1;
    if (t < 60) shot = 0;
    else if (p->z < -4.9f) shot = 1;
    else if (p->z < -3.05f) shot = 2;
    else shot = 3;
    if (shot != ent_cam_shot) { ent_cam_shot = shot; k = 1.0f; }
    if (shot == 0) {                              // stage: slow push-in under the tron
        float u = t / 60.0f;
        ex = sinf(t * 0.022f) * 1.9f;
        ey = 1.20f + 0.25f * u;
        ez = -1.35f - 1.25f * u;
        tx0 = 0; ty0 = 1.42f; tz0 = -7.0f;
    } else if (shot == 1) {                       // ramp: tracking dolly on his left
        ex = p->x - 2.65f - 0.25f * sinf(t * 0.06f);
        ey = 1.05f + 0.12f * sinf(t * 0.045f);
        ez = p->z + 1.25f;
    } else if (shot == 2) {                       // steps and apron: low ringside angle
        ex = 2.95f;
        ey = feet + 0.95f;
        ez = p->z + 1.35f;
    } else {                                      // through the ropes: tight ring shot
        ex = 0.55f * sinf(t * 0.03f);
        ey = MAT_Y + 1.05f;
        ez = p->z + 2.35f;
        if (ez > 2.75f) ez = 2.75f;
    }
    cam_follow(ex, ey, ez, tx0, ty0, tz0, k);
}

int match_run(u16 *subfb, int player, int opp)
{
    sub = subfb;
    player_id = player; opp_id = opp; won = 0; title_belt = -1;
    tv_in_match = 1; crowd_hype = 22 + cast_fame(player) * 7 + cast_fame(opp) * 7;
    comm_hold = 0; strip_on = 0; rep_req = 0; rep_a = rep_d = 0; chant_a = chant_b = 0;
    match_start = frame;
    crit_heat = crit_sell = crit_near = crit_big = crit_score = crit_rev = 0; crit_grade = 'C'; crit_line = "";
    init_poses();
    memset(w, 0, sizeof w);
    memset(&ref, 0, sizeof ref);
    w[0] = (W){ .look = cast_look(player), .id = player, .alive = 1, .x = 0, .z = 1.4f, .yaw = 180, .health = 100, .spirit = SPIRIT0 + (spirit_bonus > 70 ? 70 : spirit_bonus), .pose = P_STANCE };
    int rival_spirit = match_level < 0 ? 30 : 10 + cpu_skill() * 7;   // he starts with more momentum late in the story
    w[1] = (W){ .look = cast_look(opp), .id = opp, .alive = 1, .x = 0, .z = -7.0f, .yaw = 0, .health = 100, .spirit = rival_spirit, .pose = P_STAND, .base = -MAT_Y };
    w[0].hp_max = w[1].hp_max = 100;
    for (int i = 0; i < NR; i++) pins_taken[i] = 0;
    pin_esc = 0; pin_mash_seen = 0;
    ref = (W){ .look = cast_look(C_REF), .x = 1.8f, .z = 0.2f, .yaw = -90, .pose = P_STAND };
    if (match_type != MT_RUMBLE) set_state(&w[1], S_ENTER, 0);
    /* WrestleMania 2000 gives every wrestler a walk to the ring, not only the ones with their own music:
     * the name goes up, the pyro goes off, and the crowd answers. */
    int caw_entrance = match_type != MT_RUMBLE && !skip_player_entrance;
    if (caw_entrance) {                       // created wrestler walks out to their own theme first
        w[0].x = 0; w[0].z = -7.0f; w[0].yaw = 0; w[0].base = -MAT_Y; w[0].pose = P_STAND;
        set_state(&w[0], S_ENTER, 0);
        w[1].z = -14.0f; w[1].base = -MAT_Y - 6;  // Viper waits backstage, out of sight
    }
    spirit_bonus = 0;
    match_over = 0; banner_shown = -1; ref_distracted = 0; ref_timer = 600; ban_timer = 0;
    falls[0] = falls[1] = 0; lms_downs[0] = lms_downs[1] = 0; lms_down = -1; climb[0] = climb[1] = 0; win_idx = 0;
    sub_started = 0; sub_ph = 0; sub_tot = 0;
    w[0].wep = w[1].wep = 0; w[0].bleed = w[1].bleed = 0;
    if (match_type == MT_RUMBLE) { rumble_setup(); skip_player_entrance = 0; }   // four in the ring, more to come
    props_reset();                                    // chairs and sticks for a No DQ match
    if (match_type == MT_NODQ) ref_timer = 1 << 30;   // nothing to distract the ref from
    title_belt = match_type == MT_RUMBLE ? -1 : belt_on_line(player, opp);
    prematch_card(player, opp);
    blit_pal8(sub, hud_genp_bin);
    for (int s = 0; s < 2; s++) {
        int id = s ? opp : player, x0 = s ? 134 : 8;
        const u16 *pp = cast_portrait(id);
        for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) sub[(8 + y) * 256 + x0 + x] = pp[y * 46 + x] | BIT(15);
        const char *nm = cast_name(id);
        draw_text(sub, text_width(font_big_bin, nm) <= 64 ? font_big_bin : font_ui_bin, x0 + 50, 7, nm, RGB15(31, 31, 31));
    }
    { static const char *const SHORT[MT_COUNT] = { "THROWDOWN", "NO DQ", "RUMBLE ROYALE", "STEEL CAGE", "LAST MAN STANDING" };
      char b[64]; strcpy(b, SHORT[match_type]); strcat(b, "  -  "); strcat(b, cast_name(opp));
      if (title_belt >= 0) { strcat(b, "  *  "); strcat(b, BELT_NAME[title_belt]); strcat(b, " *"); }   // the stakes, on the cue card
      draw_text(sub, font_ui_bin, 6, 178, b, RGB15(25, 26, 30)); }
    banner(0);
    bars();

    soundEnable();
    int theme = -1;
    if (caw_entrance) seq_start(cast_theme(player));
    else if (opp == C_VIPER) theme = soundPlaySample(theme_python_bin, SoundFormat_8Bit, theme_python_bin_size, 11025, 110, 64, false, 0);
    else if (cast_theme(opp)) seq_start(cast_theme(opp));
    int enter_t = 0, enter_who = -1, fight_t = 0, over_t = 0, buf = -1, buf_t = 0, leave_match = 0;
    cx = 2.5f; cy = 1.8f; cz = -3.0f; tx = 0; ty = 1.0f; tzz = -7;

    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        int act = -1;
        if (kd & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            for (int i = 0; i < 4; i++)
                if (tp.px >= BTN[i][0] && tp.px < BTN[i][0] + BTN[i][2] && tp.py >= BTN[i][1] && tp.py < BTN[i][1] + BTN[i][3]) act = i;
        }
        if (kd & KEY_A) act = 0;
        if (kd & KEY_B) act = 1;
        if (kd & KEY_Y) act = 2;
        if (kd & KEY_X) act = 3;

        if (act >= 0) { buf = act; buf_t = 30; } else if (buf_t > 0 && --buf_t == 0) buf = -1;
        int pre_enter = -1;
        for (int i = 0; i < NR; i++) if (w[i].alive && w[i].state == S_ENTER) { pre_enter = i; break; }
        // ---- pause menu (START, or the PAUSE tab at the bottom-left corner)
        if (!match_over && pre_enter < 0 && fight_t >= 90 &&
            ((kd & KEY_START) || ((kd & KEY_TOUCH) && act < 0))) {
            int pt = 0;
            if (kd & KEY_TOUCH) { touchPosition tp; touch_get(&tp); pt = (tp.px >= 4 && tp.px < 64 && tp.py >= 172) ? 1 : 0; }
            if ((kd & KEY_START) || pt) {
                int pr = match_pause();
                buf = -1; buf_t = 0;
                if (pr == 2) { leave_match = 1; break; }
                swiWaitForVBlank();
                continue;
            }
        }

        // ---- entrances: down the ramp, up the steel steps, across the apron, then between the ropes
        if (pre_enter >= 0 && match_type != MT_RUMBLE) {
            /* Each man's entrance starts at his own frame 1, so the name, the line and the belt go up for the
             * second man too, and not only the player. */
            if (pre_enter != enter_who) { enter_who = pre_enter; enter_t = 0; }
            enter_t++;
            int ei = pre_enter;
            W *p = &w[ei], *other = &w[1 - ei];
            float goal = ei ? -1.6f : 1.4f;
            seq_tick();
            if (enter_t == 1) {                       // the name, then his own line, then the belt if he has one
                ent_belt = ent_belt_of(p->id);
                ent_pyro = cast_heel(p->id) ? 0 : (cast_fame(p->id) >= 3 ? 2 : 1);   // a heel gets boos, not fireworks
                banner_text(cast_name(p->id), RGB15(31, 27, 10));
                announcer_say(0);
                if (cast_heel(p->id)) { crowd_boo(ent_pyro ? 1 : 2); comment("LISTEN TO THOSE BOOS! NOBODY LIKES THIS ONE!", 110); }
                else { crowd_cheer(ent_pyro >= 2 ? 2 : 1); comment("A BIG POP FOR THE FAN FAVOURITE!", 110); }
                sfx(ent_pyro ? SFX_CROWD : SFX_BELL);
            }
            if (enter_t == 32) banner_text(ent_line(p->id), RGB15(28, 31, 31));      // who he is
            if (enter_t == 56 && ent_belt >= 0) banner_text(BELT_NAME[ent_belt], RGB15(31, 26, 6));   // and what he won
            if (enter_t < 60) {                       // pose on the stage: his own taunt, or the belt held over his head
                Pose q; taunt_pose(p, &q);
                if (ent_belt >= 0 && enter_t > 44) {
                    q.sh[0] = q.sh[1] = 172; q.el[0] = q.el[1] = 6; q.roll[0] = q.roll[1] = 28;
                    q.head = -16; q.torso = -6; q.hipy = 0; q.twist = 0;
                }
                pose_lerp(&p->pose, &p->pose, &q, 0.08f);
            }
            else if (walk_in(p, goal)) { set_state(p, S_TAUNT, 70); if (ei) fight_t = 1; }
            if (other->base == 0) { walk_pose(other); other->yaw = face_to(other, p); }
            update_ref();
            if (kd & KEY_START) {                     // skip entrance
                p->base = 0; p->z = goal; set_state(p, S_IDLE, 0);
                if (ei) fight_t = 1;
            }
            if (ei == 0 && w[0].state != S_ENTER) {   // created wrestler is in: cue Viper
                seq_stop();
                w[0].yaw = 180; w[0].x = 0; w[0].z = 1.4f;
                w[1].z = MOVE_Z; w[1].x = 0; w[1].base = -MAT_Y;
                set_state(&w[1], S_ENTER, 0); enter_who = 1; enter_t = 0;   // the rival's own walk starts now
                if (opp == C_VIPER) theme = soundPlaySample(theme_python_bin, SoundFormat_8Bit, theme_python_bin_size, 11025, 110, 64, false, 0);
                else if (cast_theme(opp)) seq_start(cast_theme(opp));
            }
        } else if (hit_stop > 0) {
            hit_stop--;                              /* the picture holds: nothing moves, the camera still shakes */
        } else if (!match_over) {
            if (fight_t > 0 && fight_t < 90) { if (fight_t == 1) { banner(7); sfx(SFX_BELL); } fight_t++;
                if (fight_t == 40 && title_belt >= 0) banner_text(BELT_NAME[title_belt], RGB15(31, 26, 6));
                else if (fight_t == 40 && match_type) banner_text(MATCH_TYPE_NAME[match_type], RGB15(31, 26, 10));
                if (fight_t == 90) { banner(0); if (theme >= 0) soundKill(theme); theme = -1; bgm_start(4); } }

            // ---- player
            W *s = &w[0], *o = nearest_rival(s);
            if (!o) o = &w[1];
            if (kd & KEY_A) reverse_lock(s, o);            // A on the first frames of a lockup: counter it
            float dx = 0, dz = 0;
            if (kh & KEY_LEFT) dx -= 1;
            if (kh & KEY_RIGHT) dx += 1;
            if (kh & KEY_UP) dz -= 1;
            if (kh & KEY_DOWN) dz += 1;
            in_dir = (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? 2 : (kh & KEY_LEFT) ? 3 : (kh & KEY_RIGHT) ? 4 : 0;
            /* The tie-up steers like the AKI games: B locks up, then pointing the pad during the lock decides which
             * move comes out of it, instead of the choice being frozen at the moment B was pressed. */
            if (s->state == S_LOCK_A && s->t > 6 && in_dir) s->mv = in_dir;
            int there = (kd & (KEY_A | KEY_B)) || (kd & KEY_TOUCH);   // the touchscreen is a mash button too
            if (s->state == S_PINNED) {
                if (there) mash++;
            }
            else if (s->state == S_SUB_D) { if (sub_ph >= 1 && sub_ph <= 2 && there) s->esc += SUB_MASH; }   // mash out: not while the hold is still being locked in
            else if (s->state == S_SUB_A) { if ((kd & (KEY_A | KEY_B)) && sub_ph != 3 && sub_ph != 4) { sub_release(s, o); banner_text("LET HIM GO", RGB15(31, 31, 31)); } }
            else if (s->state == S_DOWN && lms_down == 0) { if (there) lms_mash++; }
            else {
                // camera-relative: UP walks away from the camera, RIGHT walks screen-right
                float fx = tx - cx, fz = tzz - cz, fl = sqrtf(fx * fx + fz * fz);
                if (fl > 0.001f) { fx /= fl; fz /= fl; }
                s->run = (kh & KEY_R) && (dx != 0 || dz != 0) && s->state == S_IDLE;
                move(s, dx * -fz - dz * fx, dx * fx - dz * fz);
                if (!dx && !dz && s->state == S_IDLE) turn_to(s, face_to(s, o), 5);   // standing still: he keeps his eyes on the man
#ifdef MOVE_TEST
                { static int mt; mt++;
                  #define TP() do { set_state(o, S_IDLE, 0); o->pose = P_STANCE; o->x = 0; o->z = 0; s->x = 0; s->z = 1.0f; s->yaw = 180; o->yaw = 0; s->cool = 0; } while (0)
                  if (mt == 20 || mt == 33 || mt == 46 || mt == 59) { if (mt == 20) TP(); in_dir = 0; try_strike(s, o); }
                  if (mt == 200) { TP(); in_dir = 1; try_grapple(s, o); }
                  if (mt == 400) { TP(); in_dir = 4; try_grapple(s, o); }
                  if (mt == 600) { TP(); in_dir = 3; try_grapple(s, o); }
                  if (mt == 800) { TP(); in_dir = 2; try_grapple(s, o); }
                  if (mt == 1000) { TP(); set_state(o, S_DOWN, 400); o->pose = P_LYING; in_dir = 0; try_strike(s, o); }
                  if (mt == 1100) { TP(); set_state(o, S_DOWN, 400); o->pose = P_LYING; in_dir = 1; try_strike(s, o); }
                  if (mt == 1200) { TP(); s->z = 3.5f; s->run = 1; }
                  if (mt == 1212) { in_dir = 0; try_grapple(s, o); }
                  if (mt == 1300) { TP(); s->run = 0; try_strike(s, o); }
                  if (mt == 1308) { try_block(o, s); }
                  if (mt == 1400) { TP(); set_state(s, S_IDLE, 0); o->health = 100; s->z = 1.1f; in_dir = 2; try_strike(s, o); }              // big boot
                  if (mt == 1500) { TP(); set_state(s, S_IDLE, 0); o->health = 100; s->z = 2.4f; s->run = 1; in_dir = 1; try_strike(s, o); }   // spear
                  if (mt == 1600) { TP(); set_state(o, S_DOWN, 9999); o->pose = P_LYING; o->health = 100; in_dir = 2; try_grapple(s, o); }   // sleeper hold, rival fresh: In -> Cyc -> Wrench -> Out
                  if (mt == 1650) { TP(); set_state(s, S_IDLE, 0); o->health = 100; set_state(o, S_DOWN, 400); o->pose = P_LYING; in_dir = 2; try_strike(s, o); }  // leg drop
                  if (mt == 1800) { TP(); set_state(s, S_IDLE, 0); o->health = 100; s->spirit = 60; in_dir = 1; try_grapple(s, o); }                    // chokeslam
                  if (mt == 2000) { TP(); set_state(o, S_DOWN, 400); o->pose = P_LYING; in_dir = 0; try_strike(s, o); }   // two stomps: hit window and hit_done reset
                  if (mt == 2100) { TP(); set_state(o, S_DOWN, 400); o->pose = P_LYING; in_dir = 1; try_strike(s, o); }   // elbow drop
                  if (mt == 2200) { TP(); s->z = 1.4f; s->run = 1; in_dir = 0; try_grapple(s, o); }                               // running dropkick
                  if (mt == 2400) { TP(); set_state(s, S_IDLE, 0); o->health = 100; s->health = 100; s->x = 2.4f; s->z = 2.4f; set_state(o, S_DOWN, 600); o->pose = P_LYING; try_taunt(s); }  // top rope dive
                  if (mt == 2700) { TP(); set_state(s, S_IDLE, 0); set_state(o, S_DOWN, 9999); o->pose = P_LYING; o->health = 30; in_dir = 2; try_grapple(s, o); }   // sleeper hold, rival worn: Win phase and tap out
                  #undef TP
                }
                if (frame == 1600) {                           // fixed-frame heavy blow: the freeze and shake are measurable
                    static int fired; if (!fired) { fired = 1; set_state(s, S_IDLE, 0); s->cool = 0; s->z = o->z + 1.0f; s->x = o->x; s->yaw = face_to(s, o); in_dir = 2; try_strike(s, o); }
                }
#endif
                if (buf == 0 && s->state == S_CHAIN) { try_strike(s, o); buf = -1; buf_t = 0; }   // A again: next blow
                if (buf >= 0 && s->state == S_IDLE && !s->cool) {
                    if (buf == 0) { if (s->wep) try_swing(s, o); else try_strike(s, o); }   // A: strike
                    if (buf == 1) try_grapple(s, o);                   // B: grapple (on a downed man: a hold)
                    if (buf == 2) { if (o->state == S_DOWN) try_pin(s, o); else try_taunt(s); }   // Y: pin / taunt
                    if (buf == 3) {
                        int pi = s->wep ? -1 : prop_near(s);
                        if (pi >= 0) prop_take(s, pi);                   // X next to a chair or a stick: pick it up
                        else try_taunt(s);                              // otherwise: top rope dive, cage climb, taunt
                    }
                    buf = -1; buf_t = 0;
                }
                if (kh & KEY_L) {                                     // hold L: guard up; tap late inside the window: reverse
                    if (s->state == S_BLOCK) s->dur = wr_guard_held_dur(s->t, s->dur, 1);
                    else try_block(s, o);
                }
            }
            if (match_type == MT_RUMBLE) {                    // the men already here fight on while the next one walks down
                for (int i = 1; i < NR; i++)
                    if (w[i].alive && w[i].state == S_ENTER && walk_in(&w[i], -1.0f)) set_state(&w[i], S_IDLE, 0);
                rumble_tick();
            }
            for (int i = 1; i < NR; i++) if (w[i].alive && w[i].state != S_ENTER) { W *t = nearest_rival(&w[i]); if (t) ai(&w[i], t); }
            for (int i = 0; i < NR; i++) {
                if (!w[i].alive) continue;
                W *a = &w[i], *b = nearest_rival(a);
                if (!b) b = a;
                if (a->state == S_IDLE && !a->run) turn_to(a, face_to(a, b), 9);
                update_w(a, b, i);
                /* Recovery and momentum drift, as in No Mercy: a standing man wins a little health back every 3 s,
                 * but never past the damage cap; momentum drifts toward 50 so a beaten man is not helpless. */
                if ((frame % 90) == 0 && standing(a) && !attacking(a) && a->health < a->hp_max) a->health++;
                if (a->recent_t && --a->recent_t == 0) a->recent = 0;
                if ((frame % 120) == 0) {
                    if (a->spirit < 31) gain(a, 3);
                    else if (a->spirit < 50) gain(a, 2);
                    else if (a->spirit > 50 && !a->fin_ready) gain(a, -1);
                }
                if (w[i].alive && a->state != S_TOSSED) clamp_ring(a);
            }
            for (int i = 0; i < NR; i++) {
                W *r = nearest_rival(&w[i]);
                if (!r) continue;
                if (w[i].wantpin == 1 && r->state == S_DOWN && w[i].state == S_IDLE) { try_pin(&w[i], r); w[i].wantpin = 2; }
                if (w[i].wantpin == 2 && w[i].state != S_COVER) w[i].wantpin = 0;
            }
            separate();
            update_ref();
            update_pin();
            update_sub();
            update_lms();
            rumble_check();
#ifdef SHOW_TEST
            { static int st; if (!match_over && ++st == 900) end_match(0, NULL); }   /* test: the show ends itself */
            if (!match_over && frame == 1500) end_match(0, NULL);                    /* test: a known bell for the frame shots */
#endif
            if (banner_shown == 4 && ref.state == S_IDLE && (frame & 63) == 0) banner(0);
            if (ban_timer > 0 && --ban_timer == 0 && !match_over) banner(0);
            if (!match_over && fight_t >= 90) {
                if (!chant_a && crit_heat >= 20 && (frame & 63) == 0) { chant_a = 1; crowd_chant(0); comment("THIS IS AWESOME!  (clap, clap, clap-clap-clap)", 170); }
                if (!chant_b && fight_t > 420 && (w[0].health < 24 || w[1].health < 24)) { chant_b = 1; crowd_chant(1); comment("HEY HEY GOODBYE!", 170); }
            }
            tv_strip();
        } else {
            over_t++;
            W *win = &w[win_idx], *los = NULL;
            for (int i = 0; i < NR; i++) if (i != win_idx && w[i].alive) { los = &w[i]; break; }
            if (!los) for (int i = 0; i < NR; i++) if (i != win_idx && w[i].look) { los = &w[i]; break; }
            if (!los) los = win;
            update_w(los, win, widx(los));                // the loser stays where he fell
            if (over_t < 70) {                           // the bell, then the hand goes up
                if (win->state != S_WIN) set_state(win, S_WIN, 9999);
                update_w(win, los, win_idx);
            } else if (match_type == MT_LMS) {           // then he steps between the ropes and leaves the ring
                if (win->state != S_IDLE) { set_state(win, S_IDLE, 0); win->pose = P_STAND; }
                ring_exit(win);
            } else {
                if (win->state != S_WIN) set_state(win, S_WIN, 9999);
                update_w(win, los, win_idx);
            }
            update_ref();
            if (over_t > 120 && (kd & (KEY_START | KEY_TOUCH))) break;
#ifdef SHOW_TEST
            if (over_t > 140) break;                                      /* test: return to the town on its own */
#endif
        }

        // ---- camera
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        int cam_enter = -1;
        for (int i = 0; i < NR; i++) if (w[i].alive && w[i].state == S_ENTER) { cam_enter = i; break; }
        W *cam_rival = nearest_rival(&w[0]);
        if (!cam_rival) cam_rival = &w[1];
        if (cam_enter >= 0) {
            W *p = &w[cam_enter];
            if (match_type == MT_RUMBLE) {
                float py = MAT_Y + p->base + 1.4f;
                cam_follow(p->x + 1.3f, py + 2.1f, p->z + 3.4f, p->x, py - 0.1f, p->z, 0.06f);
            } else entrance_cam(p, enter_t);
        } else if (ref.state == S_COVER) {
            W *pn = &w[1];
            for (int i = 0; i < NR; i++) if (w[i].state == S_PINNED) { pn = &w[i]; break; }
            cam_follow(pn->x + 2.4f, MAT_Y + 1.6f, pn->z + 2.8f, pn->x, MAT_Y + 0.3f, pn->z, 0.05f);
        } else {
            float mx = (w[0].x + cam_rival->x) * 0.5f, mz = (w[0].z + cam_rival->z) * 0.5f;
            float sep = dist(&w[0], cam_rival);
            float lx = cam_rival->x - w[0].x, lz = cam_rival->z - w[0].z;
            if (sep < 0.01f) { lx = 1; lz = 0; sep = 0.01f; }
            float px = -lz / sep, pz = lx / sep;         // perpendicular to the wrestlers' line
            if (pz < 0) { px = -px; pz = -pz; }          // keep the hard-cam side of the ring
            static float spx = 0, spz = 1;
            spx += (px - spx) * 0.02f; spz += (pz - spz) * 0.02f;
            float n = sqrtf(spx * spx + spz * spz); float ux = spx / n, uz = spz / n;
            float back = 3.6f + sep * 0.8f;              // closer and lower than before: the bodies read on a small screen
            cam_follow(mx + ux * back, 3.7f + sep * 0.26f, mz + uz * back, mx, MAT_Y + 0.55f, mz, 0.05f);
        }
        draw_scene();
        draw_people();
        draw_cage();
        if (pre_enter >= 0) {
            entrance_ramp(enter_t, ent_pyro);            // chasing lights along the ramp
            entrance_spot(&w[pre_enter]);                // follow spot on the wrestler
            entrance_pyro(enter_t, ent_pyro);            // the pyro on the stage while a man walks out
            if (ent_belt >= 0 && enter_t > 44 && enter_t < 100) {   // the belt itself, over the banner, like a TV graphic
                fill_rect(sub, 96, 64, 160, 80, RGB15(26, 20, 4));
                fill_rect(sub, 98, 66, 158, 78, RGB15(31, 27, 9));
                fill_rect(sub, 106, 70, 150, 74, RGB15(20, 15, 3));
                draw_text_c(sub, font_ui_bin, 128, 66, "ICW", RGB15(24, 18, 4));
            }
            if (ent_belt >= 0 && enter_t > 44 && enter_t < 70) {   // the champion holds the belt up
                float bxp = w[pre_enter].x, bzp = w[pre_enter].z;
                box(bxp - 0.32f, 2.32f, bzp - 0.07f, bxp + 0.32f, 2.58f, bzp + 0.07f, 252, 208, 68);   // the gold plate
                box(bxp - 0.46f, 2.38f, bzp - 0.05f, bxp - 0.32f, 2.52f, bzp + 0.05f, 46, 30, 22);    // the strap
                box(bxp + 0.32f, 2.38f, bzp - 0.05f, bxp + 0.46f, 2.52f, bzp + 0.05f, 46, 30, 22);
            }
        }
        glFlush(0);
        swiWaitForVBlank();
        bars();
        if (!match_over && rep_req) { rep_req = 0; run_finisher_replay(); }
        if (match_over && over_t >= 45) match_report();
    }
    tv_in_match = 0;
    bgm_stop();
    if (theme >= 0) soundKill(theme);
    match_type = MT_SINGLES;
    return leave_match ? -1 : won;
}
