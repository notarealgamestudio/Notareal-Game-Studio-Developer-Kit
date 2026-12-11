/* BMAC GOES TO WAR - every tunable of the game lives in this one file, as plain tables.
 * Change a number, rebuild, and the game changes: no logic code needs touching.
 *   WEAPONS  - the nine guns (damage, fire rate, magazine, spread, pellets, reach, auto)
 *   MELEE    - Bmac's hand-to-hand list (fists are his only weapon until he finds a gun)
 *   ETYPES   - the enemy kinds (health, speed, gun, accuracy, size, colours)
 *   MISSIONS - four missions: map size, enemy mix, goal, which guns lie near the start, area names, theme
 *   THEMES   - sky, fog, floor, wall and prop colours of each mission
 *   CAST     - Bmac, Sgt. Ruiz, Doyle and Colonel Kane (colours)
 *   STORY    - every line of text the player reads: prologue, briefings, radio calls, debriefs, ending
 * Colours are RGB 0..31 (15-bit). World units: one map cell = CELL units, a person is about 1.8 tall. */
#ifndef BM_DATA_H
#define BM_DATA_H

/* ---- world / player tuning (60 logic ticks per second) ---- */
#define CELL 3.0f            /* world units per map cell */
#define WALL_H 3.6f          /* wall height */
#define CRATE_H 1.25f        /* crate height (blocks walking, not bullets) */
#define BAG_H 0.8f           /* sandbag height */
#define P_RADIUS 0.42f       /* body radius used for walking into walls */
#define P_SPEED 0.078f       /* walking speed, units per tick (4.7 units a second: Call of Duty's g_speed is 4.8 m/s) */
#define P_BACK 0.65f         /* backwards speed scale (the camera-relative walk turns him instead) */
#define P_TURN 0.046f        /* old tank turn rate, kept for reference */
#define P_ACCEL 0.32f        /* 0..1: share of the gap to walking speed closed each tick (1 = instant, 0.32 = a soft start) */
#define P_TURN_MAX 0.115f    /* how fast the body turns to face the way it walks, radians per tick (third person only) */

/* ---- first person: the Halo and Call of Duty model. The left-hand control moves, the right-hand one looks, and the
 * view NEVER turns by itself: walking, strafing and backpedalling leave the camera where the player put it. That is
 * what lets him strafe round a man while his aim stays on him. Values are per 60 Hz tick.
 *   look yaw     Halo CE at sensitivity 3 runs 114 -> 234 degrees a second, so 0.033 -> 0.068 rad a tick. The rate
 *                ramps up while the control is held, like CoD's 0.2 s aim acceleration, so a short tap is a fine aim
 *                and a long hold is a fast turn.
 *   movement     CoD4: strafe 0.8 of forward speed, backpedal 0.7 (Halo: 0.89). Diagonals are normalised, never faster.
 *   bob          CoD4 camera bob is 0.007 standing and 0.02 sprinting; the aim is not moved by it.
 *   recoil       a shot lifts the view and the view settles back (CoD viewkick). Shots still go to the crosshair. ---- */
#define LOOK_YAW_MIN 0.030f  /* rad/tick at the start of a hold (114 deg/s) */
#define LOOK_YAW_MAX 0.062f  /* rad/tick at full ramp (213 deg/s) */
#define LOOK_ACCEL 0.008f    /* share of the ramp gained per tick held: about 0.2 s to full rate */
#define LOOK_PITCH_MIN 0.020f
#define LOOK_PITCH_MAX 0.042f
#define PITCH_MAX 1.15f      /* how far up or down the head can tilt (66 degrees) */
#define STRAFE_MUL 0.85f     /* sideways speed against forward speed */
#define BACK_MUL 0.75f       /* backpedal speed against forward speed */
#define CAM_BOB_Y 0.030f     /* the lens rises and falls this much at a walk (about 3 cm) */
#define CAM_BOB_X 0.020f
#define RECOIL_VIEW 0.011f   /* the view climbs this much per shot */
#define RECOIL_VIEW_MAX 0.055f
#define RECOIL_VIEW_RECOVER 0.004f  /* ... and settles back at this rate, so the player can also pull it down */
#define P_HP 100
#define P_SHIELD 60
#define SHIELD_DELAY 150     /* ticks without damage before the shield refills */
#define SHIELD_RATE 0.35f    /* shield points back per tick while refilling */
#define SPRINT_TICKS 150
#define SPRINT_COOL 210
#define SPRINT_MUL 1.7f
#define START_GRENADES 3
#define GRENADE_DMG 14.0f
#define GRENADE_RADIUS 4.2f
#define AUTOAIM 0.20f        /* radians either side of the aim the shots may bend to reach an enemy */
#define AIM_CONE 0.62f       /* radians off the camera forward: the man inside this and in sight is aimed at, and the
                              * body and the shot turn onto him (0 = only what the body already faces) */
#define AIM_SNAP 0.14f       /* radians per tick the body swings onto that man */
#define SQUAD_REVIVE 70      /* ticks Bmac stands next to a downed squad mate to bring them back */

/* ---- execution: Halo's assassination, Call of Duty's execution and Tekken's camera in one move.
 * Trigger: the suplex command (1+2) while standing behind an unaware man, or over one who is already down.
 * Bmac steps in behind him, the camera swings to a side angle, letterbox bars come in and the man is finished.
 * Works with fists and with the energy sword; the boss is never executable. ---- */
#define EXEC_TICKS 76        /* how long the cinematic runs, in 60 Hz ticks */
#define EXEC_RANGE 1.95f     /* how close the man has to be, in world units */
#define EXEC_SCORE 400       /* bonus for a standing finish, on top of the kill */
#define EXEC_BEHIND 1.85f    /* radians his back has to be turned for a silent finish */
/* Four situational finishes, picked from how the man went down (precedence: air, ground, wall, standing):
 *   AIR     he is still off the floor from a launcher  - Bmac catches him, holds him up, drives him down
 *   GROUND  he is already on the floor from a stagger   - Bmac kneels over him and finishes it there
 *   WALL    his back is to Bmac and a wall is right in front of him - a shove that puts him into it
 *   STAND   his back is turned in the open               - the silent drop
 * Each pays its own bonus, so the riskier setup is worth more. 0 switches one off (it falls back to STAND). */
#define EXEC_SCORE_AIR 700
#define EXEC_SCORE_GROUND 500
#define EXEC_SCORE_WALL 550
#define EXEC_SLOW 18         /* ticks the picture holds on the impact, the slow-motion beat on the blow */
#define EXEC_ALLOW_AIR 1
#define EXEC_ALLOW_GROUND 1
#define EXEC_ALLOW_WALL 1
#define EXEC_WALL_DIST 2.2f /* how far in front of him the wall has to be for a slam */

/* ---- weapon feel and the unarmed view model (all read by the renderer) ---- */
#define RECOIL_TICKS 6       /* frames the in-hand weapon kicks for after a shot */
#define RECOIL_RISE 0.20f    /* how far the muzzle climbs at the peak of the kick */
#define RELOAD_DIP 0.55f     /* how far the weapon drops while reloading */
#define HAND_REST_Y 188      /* HUD height of the resting fists when unarmed */
#define HAND_REST_L 108      /* HUD x of the left fist at rest */
#define HAND_REST_R 212      /* HUD x of the right fist at rest */
#define HAND_REACH 52        /* how far a punch throws the fist across the screen */
#define CAM_DIST 5.2f        /* third-person camera: distance behind, height, shoulder offset */
#define CAM_H 3.3f
#define CAM_SIDE 0.7f
#define EYE_H 1.62f          /* first-person camera height above his feet: his eyes, not his hat */
#define CAM_FOLLOW 0.055f    /* how fast the camera swings behind the way he walks (was a hard snap every tick) */
#define CAM_AIM 0.10f        /* extra easing toward the man he is aiming at, so the shot stays in frame */

/* ---- weapons: a UNSC / Covenant arsenal. Every field is read by the game, not decoration.
 * kind: WK_BULLET hitscan, WK_ROCKET a slow rocket with a blast, WK_NEEDLE a needler shard that homes a little
 *       (7 shards on one target supercombine), WK_PLASMA a blue bolt with a small blast.
 * burst: shots per trigger pull (0 or 1 = single). zoom: C-down shows a scope overlay and tightens the group.
 * heat: overheat added per shot (0 = the gun uses magazines, >0 = the gun vents instead of reloading).
 * splash / splashr: blast damage and radius on a hit (rockets, needles, plasma, the sword's shockwave). ---- */
enum { W_FISTS = 0, W_MA5B, W_BR55, W_M6D, W_M90, W_SRS99, W_M41, W_M7, W_NEEDLER, W_PLASMA, W_SWORD, W_COUNT };
enum { WK_BULLET, WK_ROCKET, WK_NEEDLE, WK_PLASMA };
typedef struct { const char *name; float dmg; int rate, mag, reserve; float spread; int pellets; float range; int autofire, reload; int burst, kind, zoom, heat; float splash, splashr; } WeaponDef;
static WeaponDef WEAPONS[W_COUNT] = {
    { "FISTS",       0.0f,  0,   0,   0, 0.000f, 1,  0.0f, 0,   0, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "MA5B AR",     1.8f,  4,  60, 240, 0.045f, 1, 40.0f, 1,  95, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "BR55 BATTLE", 3.2f,  7,  36, 144, 0.010f, 1, 55.0f, 0,  85, 3, WK_BULLET, 1, 0,  0.0f, 0.0f },
    { "M6D MAGNUM",  6.5f, 22,  12,  72, 0.012f, 1, 45.0f, 0,  65, 0, WK_BULLET, 1, 0,  0.0f, 0.0f },
    { "M90 SHOTGUN", 1.5f, 40,   8,  40, 0.170f, 8, 16.0f, 0, 110, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "SRS99 SNIPER",21.0f,70,   4,  28, 0.001f, 1, 90.0f, 0, 120, 0, WK_BULLET, 1, 0,  0.0f, 0.0f },
    { "M41 SPNKR",  24.0f, 60,   2,   8, 0.010f, 1, 70.0f, 0, 150, 0, WK_ROCKET, 0, 0, 26.0f, 5.2f },
    { "M7 SMG",      1.1f,  3,  60, 240, 0.090f, 1, 22.0f, 1,  80, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "NEEDLER",     1.6f,  7,  24,  96, 0.050f, 1, 32.0f, 1, 100, 0, WK_NEEDLE, 0, 0,  9.0f, 3.0f },
    { "PLASMA RIFLE",2.2f,  8, 100,   0, 0.030f, 1, 30.0f, 1,   0, 0, WK_PLASMA, 0, 7,  3.5f, 1.8f },
    { "ENERGY SWORD",0.0f,  0,   0,   0, 0.000f, 1,  0.0f, 0,   0, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
};
/* one-handed guns can be dual wielded: pick up a second one while holding one and A fires the off hand */
static const unsigned char ONEHAND[W_COUNT] = { 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 0 };
#define NEEDLE_FUSE 7        /* shards on one target before the needler supercombines */
#define HEAT_MAX 100         /* plasma rifle heat before it vents */
#define OVERHEAT_TICKS 110

/* ---- melee: the same move book the studio engine ships (kit/nrarcade.js A.MELEE), so the N64 version and the
 * browser/desktop version play the same hand-to-hand game. Four limbs, Tekken style: 1 = Z left punch,
 * 2 = A right punch, 3 = C-left left kick, 4 = C-right right kick; f (C-up) and d (C-down) go in front of a
 * button, holding back (stick down) guards, 1+2 is the suplex and b+1+3 is the parry. Each row names the move
 * that follows it in the ten-hit string when the matching limb lands inside COMBO_WINDOW.
 *   cmd      the fighting-game notation the start menu prints (1 2 3 4 limbs, f/d/b prefixes, 1+2 together)
 *   limb     the button the ten-hit string expects on this row
 *   hits     the hit level the move list prints: h high, m mid, l low, t throw, - none
 *   dmg, reach, arc (radians either side of facing), frames the blow lasts, stun ticks, launch (knock into the air),
 *   lunge (step-in per tick), low (goes under a guard), knockdown, parry (catches a blow), air (juggle tool),
 *   stringOnly (only reachable through the string, not by its command). */
enum { M_JAB, M_STRAIGHT, M_HOOK, M_UPPER, M_ELBOW, M_FRONT, M_KNEE, M_LAUNCH, M_LOW, M_ROUND, M_SWEEP, M_THROW, M_PARRY, M_FINISH, M_COUNT };
typedef struct { const char *name, *cmd, *limb, *hits; float dmg, reach, arc, lunge; int frames, stun, launch, next, low, knockdown, parry, air, stringOnly; } MeleeDef;
static const MeleeDef MELEE[M_COUNT] = {
    { "JAB",           "1",     "1",   "h", 2.2f, 2.2f, 0.55f, 0.05f,  9,  0,  0, M_STRAIGHT, 0, 0, 0, 0, 0 },
    { "STRAIGHT",      "2",     "2",   "h", 2.9f, 2.3f, 0.50f, 0.07f, 11,  0,  0, M_HOOK,     0, 0, 0, 0, 0 },
    { "HOOK",          "f+1",   "1",   "h", 3.4f, 2.1f, 0.52f, 0.07f, 13, 10,  0, M_ELBOW,    0, 0, 0, 0, 0 },
    { "UPPERCUT",      "f+2",   "2",   "m", 5.4f, 2.1f, 0.60f, 0.05f, 18, 45, 46, M_FINISH,   0, 0, 0, 0, 0 },
    { "ELBOW",         "d+2",   "2",   "m", 3.8f, 1.9f, 0.46f, 0.04f, 15, 24,  0, M_KNEE,     0, 0, 0, 0, 0 },
    { "LEFT KICK",     "3",     "3",   "m", 3.4f, 2.6f, 0.50f, 0.06f, 14, 14,  0, M_KNEE,     0, 0, 0, 0, 0 },
    { "KNEE",          "f+3",   "3",   "m", 3.1f, 2.0f, 0.48f, 0.06f, 14,  0, 34, M_ROUND,    0, 0, 0, 0, 1 },
    { "KNEE LAUNCHER", "f+3",   "3",   "m", 3.2f, 2.0f, 0.48f, 0.06f, 20,  0, 46, M_LOW,      0, 0, 0, 0, 0 },
    { "LOW KICK",      "d+3",   "3",   "l", 2.4f, 2.5f, 0.65f, 0.05f, 12,  0,  0, M_SWEEP,    1, 0, 0, 0, 0 },
    { "ROUNDHOUSE",    "4",     "4",   "m", 4.2f, 2.8f, 0.50f, 0.06f, 16, 20,  0, M_LOW,      0, 0, 0, 0, 0 },
    { "LEG SWEEP",     "d+4",   "4",   "l", 3.6f, 2.8f, 0.70f, 0.03f, 18, 55,  0, M_UPPER,    1, 1, 0, 0, 0 },
    { "SUPLEX",        "1+2",   "1+2", "t", 9.0f, 1.7f, 0.90f, 0.00f, 26, 70, 40, M_JAB,      0, 1, 0, 0, 0 },
    { "PARRY",         "b+1+3", "1+3", "-", 0.0f, 2.4f, 0.80f, 0.00f, 10,  0,  0, M_JAB,      0, 0, 1, 0, 0 },
    { "10-HIT FINISHER", "1+2", "1+2", "m", 8.0f, 2.3f, 0.70f, 0.03f, 24, 60, 58, M_JAB,      0, 1, 0, 0, 1 },
};
/* the ten-hit string, in order: the `next` fields above walk it, and the move list prints its limb buttons */
#define COMBO_WINDOW 24      /* ticks after a blow in which the next limb press chains into the next hit */
#define COMBO_BONUS 0.20f    /* extra damage per hit already landed in the chain */
#define JUGGLE_SCALE 0.78f   /* each extra air hit does less: the Tekken juggle rule */
#define SWORD_MULT 2.6f      /* energy sword hits this much harder than fists */
#define SWORD_REACH 1.4f     /* ... and lunges this much further */
#define BLOCK_CUT 3          /* damage divider while C-down guards */

/* ---- difficulty: Halo's Easy / Normal / Heroic / Legendary, chosen on the title screen and saved with the career.
 * edmg scales every enemy bullet, eacc their accuracy, ehp their health (and shield), score what a kill pays,
 * shdelay is how long Bmac's shield waits before it refills. ---- */
enum { D_EASY, D_NORMAL, D_HEROIC, D_LEGENDARY, D_COUNT };
typedef struct { const char *name; float edmg, eacc, ehp, score; int shdelay; } DiffDef;
static const DiffDef DIFFS[D_COUNT] = {
    { "EASY",      0.60f, 0.75f, 0.80f, 0.80f, 120 },
    { "NORMAL",    1.00f, 1.00f, 1.00f, 1.00f, 150 },
    { "HEROIC",    1.40f, 1.15f, 1.25f, 1.50f, 190 },
    { "LEGENDARY", 2.00f, 1.30f, 1.60f, 2.50f, 240 },
};
#define DIFF_DEFAULT D_NORMAL

/* ---- the exo rig: Bmac's company-issue security suit (Advanced Warfare movement). Every move spends exo charge,
 * which refills while he is on his feet. L sprints; sprinting then L boosts a jump; holding C-left/C-right and
 * tapping L is a boost dodge (invulnerable for a moment); C-down while sprinting slides (knocks men down);
 * C-down in the air slams (a blast where he lands). ---- */
#define EXO_MAX 100
#define EXO_REGEN 0.45f      /* charge per tick on the ground */
#define EXO_JUMP_COST 30
#define EXO_JUMP_VY 0.19f    /* launch speed; with EXO_GRAV the apex is about 2.4 units, enough to clear crates and sandbags */
#define EXO_AIR_MUL 1.35f    /* forward thrust of the boost jump: speed multiplier while airborne */
#define EXO_GRAV 0.0075f
#define EXO_DODGE_COST 22
#define EXO_DODGE_TICKS 11
#define EXO_DODGE_SPEED 0.30f
#define EXO_DODGE_INV 16     /* ticks of invulnerability from the start of a dodge */
#define EXO_SLIDE_COST 18
#define EXO_SLIDE_TICKS 32
#define EXO_SLIDE_SPEED 0.17f
#define EXO_SLAM_COST 12
#define EXO_SLAM_DMG 10.0f
#define EXO_SLAM_RADIUS 3.4f

/* ---- Tekken 6 extras layered on the four-limb book ---- */
#define RAGE_PCT 25          /* rage starts at or below this percent of health: melee x RAGE_MULT, a little faster, red aura */
#define RAGE_MULT 1.5f
#define BOUND_AT 3           /* air hits taken before a 2-limb blow binds him: slams him to the floor and bounces him up again */
#define BOUND_VY 0.14f
#define BOUND_MULT 1.4f
#define SPLAT_DIST 1.3f      /* a heavy blow with a wall this close behind the man is a wall splat */
#define SPLAT_DMG 3.5f
#define SPLAT_STUN 70
#define COUNTER_MULT 1.5f    /* hitting a man in the middle of his own swing or shot */
#define GRAB_TICKS 40        /* a Berserker's grab: telegraph, then the throw break window, then it lands */
#define BREAK_OPEN 8         /* the window opens this many ticks after the grab starts */
#define BREAK_CLOSE 4        /* ... and shuts this many ticks before it lands; press 1 or 2 inside it */
#define GRAB_DMG 16

/* ---- Halo 2 extras ---- */
#define SHIELD_POP_TICKS 40  /* the flare when the shield goes down */
#define PLASMA_FUSE 70       /* ticks a sticky plasma grenade burns after it sticks */
#define PLASMA_GR_DMG 24.0f
#define PLASMA_GR_RADIUS 3.6f
#define START_PLASMA 1

/* ---- enemies: name, hp, speed, shoot range, fire rate (ticks), bullet damage, bullets per shot, accuracy 0..1, height scale, colours ---- */
/* Kane's mercenaries are SOLDIER / HEAVY / SNIPER / COL. KANE. The salvage crews fight with scavenged energy weapons and
 * behave like Halo 2's factions: SCAVENGERS are small and panic (they run when a leader falls), VANGUARDS carry an
 * energy shield and dodge, BERSERKERS charge, block and grab (Tekken's throw break). The three names are placeholders
 * the owner can rename: they are plain strings in this table. shield = energy shield points, block = chance to guard a
 * frontal blow, panic = flees, melee = charges and grabs instead of shooting. */
enum { E_GRUNT, E_HEAVY, E_SNIPER, E_KANE, E_SCAV, E_VANG, E_BERSERK, E_TYPES };
typedef struct { const char *name; int hp; float speed, range; int rate, dmg, pellets; float acc, scale; int body[3], pants[3], head[3]; int shield; float block; int panic, melee; } EType;
static EType ETYPES[E_TYPES] = {
    { "SOLDIER", 4,  0.040f, 16.0f, 30,  5, 1, 0.55f, 1.00f, { 12, 14, 8 },  { 9, 10, 6 },  { 22, 17, 13 } },
    { "HEAVY",   9,  0.026f, 11.0f, 52,  4, 3, 0.45f, 1.18f, { 8, 8, 10 },   { 6, 6, 8 },   { 20, 15, 11 } },
    { "SNIPER",  3,  0.020f, 34.0f, 105, 22, 1, 0.80f, 1.00f, { 6, 10, 6 },  { 5, 8, 5 },   { 22, 17, 13 } },
    { "COL. KANE", 44, 0.034f, 20.0f, 22, 7, 1, 0.60f, 1.12f, { 20, 4, 4 },  { 8, 3, 3 },   { 24, 19, 15 } },
    { "SCAVENGER", 3,  0.052f, 14.0f, 38,  3, 1, 0.50f, 0.82f, { 22, 12, 5 }, { 12, 7, 4 },  { 20, 15, 11 }, 0,  0.00f, 1, 0 },
    { "VANGUARD", 12,  0.044f, 18.0f, 34,  6, 1, 0.60f, 1.22f, { 8, 10, 22 }, { 6, 7, 16 },  { 19, 14, 11 }, 14, 0.30f, 0, 0 },
    { "BERSERKER", 16, 0.060f, 3.0f,  60,  0, 1, 0.00f, 1.28f, { 18, 5, 5 },  { 9, 4, 4 },   { 21, 15, 11 }, 0,  0.40f, 0, 1 },
};

/* ---- cast: body, trousers, skin, hair/helmet colours (muted combat fatigues, not pixels) ---- */
enum { C_BMAC, C_RUIZ, C_DOYLE, C_KANE, C_COUNT };
typedef struct { const char *name; int body[3], pants[3], skin[3], hair[3]; } CastDef;
static const CastDef CAST[C_COUNT] = {
    { "BMAC",      { 12, 17, 9 },  { 10, 11, 7 }, { 21, 15, 11 }, { 9, 10, 8 } },
    { "SGT. RUIZ", { 15, 14, 8 },  { 11, 11, 7 }, { 20, 14, 10 }, { 8, 9, 6 } },
    { "DOYLE",     { 12, 13, 14 }, { 9, 10, 11 }, { 24, 18, 14 }, { 7, 8, 6 } },
    { "COL. KANE", { 17, 6, 5 },   { 9, 5, 5 },   { 22, 16, 12 }, { 4, 4, 4 } },
};

/* ---- themes (one per mission): modern-warfare grade, i.e. desaturated dirt, olive, dust and haze, a hot sun.
 * Nothing here is a cartoon primary colour; the fog is matched to the sky so distance reads as dust, not paint. ---- */
/* burnt: charred house walls; fortA / fortB: the two factions' barricades; rack: data-centre server cabinets;
 * ember: the fire still burning in the rubble. All five are read by the wall and prop drawing in bmac.c. */
typedef struct { const char *name; int sky0[3], sky1[3], fog[3], floorA[3], floorB[3], wall[3], wallLow[3], crate[3], bag[3], accent[3], sun[3]; int burnt[3], fortA[3], fortB[3], rack[3], ember[3]; int sunx, suny; float fogk; } ThemeDef;
static const ThemeDef THEMES[4] = {
    /* Cinder Row: a wildfire suburb. Dry gold grass, a smoke-orange sky, black house walls. */
    { "CINDER ROW",  { 9, 8, 15 },  { 31, 21, 11 }, { 23, 18, 12 }, { 20, 17, 9 },  { 17, 14, 8 },  { 12, 10, 8 },  { 8, 7, 6 },    { 12, 10, 6 },  { 16, 14, 9 },  { 24, 9, 5 },   { 31, 25, 16 }, { 9, 7, 5 }, { 7, 11, 15 }, { 16, 7, 5 },  { 9, 10, 11 }, { 30, 14, 4 }, 215, 92, 0.0135f },
    /* Dark Site: the gutted data centre under smoke. */
    { "DARK SITE",   { 4, 6, 10 },  { 15, 15, 14 }, { 10, 12, 14 }, { 18, 16, 9 },  { 15, 13, 8 },  { 10, 11, 11 }, { 7, 8, 8 },    { 10, 8, 6 },   { 14, 13, 10 }, { 9, 13, 18 },  { 22, 22, 20 }, { 8, 8, 8 }, { 7, 11, 15 }, { 16, 7, 5 },  { 8, 10, 12 }, { 27, 12, 4 }, 70, 50, 0.0160f },
    /* Company Store: dusk over the fortified market, both factions' colours on the barricades. */
    { "COMPANY STORE", { 7, 6, 11 }, { 21, 15, 12 }, { 16, 13, 10 }, { 19, 16, 8 },  { 16, 13, 7 },  { 12, 11, 9 },  { 8, 8, 6 },    { 11, 9, 6 },   { 15, 13, 9 },  { 10, 11, 16 }, { 27, 18, 11 }, { 9, 7, 5 }, { 6, 10, 15 }, { 17, 7, 4 },  { 9, 10, 11 }, { 29, 13, 4 }, 240, 40, 0.0145f },
    /* Fort Kane: sunset at the freeway fort, Kane's red barricades against the gold hills. */
    { "FORT KANE",   { 8, 6, 12 },  { 30, 17, 10 }, { 19, 13, 9 },  { 20, 17, 8 },  { 17, 14, 7 },  { 11, 10, 7 },  { 7, 7, 5 },    { 11, 9, 5 },   { 15, 13, 8 },  { 26, 12, 4 },  { 31, 22, 12 }, { 9, 7, 5 }, { 6, 10, 15 }, { 18, 7, 4 },  { 9, 10, 11 }, { 31, 15, 4 }, 160, 112, 0.0140f },
};

/* ---- missions: layout style (0 burnt suburb, 1 data centre, 2 fortified businesses, 3 freeway fort), size in
 * cells, enemy counts, goal flags, guns near the start. The last three numbers are the salvage crews (scavengers,
 * vanguards, berserkers) fighting beside Kane's soldiers; the goals are the original campaign's. ---- */
#define SURV_MISSION 2       /* survival ("HOLDOUT") plays on the fortified-market map of this mission */
typedef struct { const char *name, *brief; int layout, size, soldiers, heavies, snipers, boss, need_kill, need_intel, need_exit; int find[2]; const char *areas[4]; unsigned seed; int scavs, vangs, bersks; } MissionDef;
static MissionDef MISSIONS[4] = {
    { "CINDER ROW",    "CLEAR THE BURNT SUBURB. EXTRACT.",        0, 32, 10, 0, 0, 0, 1, 0, 1, { W_M6D, W_MA5B },   { "BURNT HOUSES", "ASH STREET", "WRECKED CONVOY", "EXTRACTION" }, 1111u, 2, 0, 0 },
    { "DARK SITE",     "KILL THE GARRISON IN THE DATA CENTRE.",   1, 34, 11, 3, 0, 0, 1, 0, 0, { W_M7, W_M90 },    { "SERVER YARD", "COOLING ROW", "RACK HALL", "REAR EXIT" },   2222u, 3, 1, 0 },
    { "COMPANY STORE", "RECOVER THE BLACK FILE FROM THE FORT.",    2, 36, 11, 3, 2, 0, 0, 1, 1, { W_MA5B, W_BR55 },  { "BOARDED STORES", "MILITIA LINE", "FORTIFIED MARKET", "ROOFTOP" }, 3333u, 3, 2, 1 },
    { "FORT KANE",     "TAKE THE FREEWAY FORT. KILL KANE.",        3, 38, 12, 4, 2, 1, 1, 0, 1, { W_SRS99, W_M41 },  { "BURNT OVERPASS", "FORT KANE", "MOTOR YARD", "HELIPAD" },    4444u, 3, 3, 2 },
};

/* ---- career: saved progress and a medal per mission. Clearing a mission is bronze; clearing it above the silver
 * or gold score earns the better medal. Later missions put more score on the map, so the bars step up by mission. */
#define MEDAL_NONE 0
#define MEDAL_BRONZE 1
#define MEDAL_SILVER 2
#define MEDAL_GOLD 3
#define MEDAL_SILVER_BASE 900
#define MEDAL_GOLD_BASE 1500
#define MEDAL_STEP 250
#define CAREER_MAGIC 0x424D4353u   /* 'BMCS' in the first four bytes of the save */

/* ---- story text: max 38 characters per line ---- */
static const char *STORY_PROLOGUE[] = {
    "BMAC RODE CONVOY FOR A PRIVATE",
    "SECURITY COMPANY. GOOD PAY, NO",
    "QUESTIONS, AND A BAD NIGHT COMING.",
    "",
    "THE TRANSPORT WENT DOWN OFF THE COAST.",
    "BMAC WOKE UP ON THE SAND. NO GUN. NO",
    "RADIO. NO IDEA HOW HE GOT HERE.",
    "",
    "SGT. RUIZ AND DOYLE DRAGGED HIM OUT OF",
    "THE SURF. THE ISLAND BELONGS TO",
    "COLONEL KANE NOW, AND KANE SOLD THE",
    "COMPANY'S CONVOY ROUTES TO THE HIGHEST",
    "BIDDER.",
    "",
    "BMAC IS NO SOLDIER. BUT HE HAS FISTS,",
    "A BIG MOUTH, AND NOWHERE ELSE TO GO.",
    0 };
#define STORY_PROLOGUE_N 16  /* lines drawn: the prologue screen has room for every one */
static const char *STORY_BRIEF[4][5] = {
    { "RUIZ: THE SUBURB IS STILL BURNING.", "KANE'S MEN HOLD THE STREET BEYOND", "THE HOUSES. GRAB A GUN.", "DOYLE: OR USE THE FISTS. YOU'RE", "GOOD AT THAT." },
    { "DOYLE: KANE'S RADIO POST IS IN THE", "GUTTED DATA CENTRE. RUIZ: THEN WE", "CUT IT. EVERY RACK, EVERY MAN.", "DOYLE: MIND THE COOLING ROW.", "" },
    { "RUIZ: THE MARKET IS A FORT NOW.", "KANE'S BLACK FILE IS INSIDE IT.", "DOYLE: BOARDED WINDOWS, SANDBAGS,", "AND A MAN ON THE ROOF.", "RUIZ: GRAB IT AND GET OUT." },
    { "RUIZ: THE FILE NAMES KANE'S BUYERS.", "HE'S AT THE FREEWAY FORT, PAST THE", "BURNT OVERPASS. DOYLE: THERE'S A", "HELIPAD BEHIND IT.", "BMAC: THAT'S MY LINE." },
};
static const char *STORY_CLEAR[4][4] = {
    { "SUBURB CLEARED.", "DOYLE: NOT BAD FOR A GUY WHO", "STARTED WITH HIS FISTS.", "" },
    { "DATA CENTRE SECURED.", "RUIZ: KANE'S BUYERS ARE ON A MAP", "IN THE FORTIFIED MARKET. WE MOVE NOW.", "" },
    { "BRIEFCASE RECOVERED.", "RUIZ: THE FILE HAS EVERY NAME.", "DOYLE: HE'S AT THE FREEWAY FORT.", "LET'S END HIM." },
    { "COLONEL KANE IS DOWN.", "", "", "" },
};
static const char *STORY_ENDING[] = {
    "KANE LAY IN THE DIRT OF HIS HELIPAD,",
    "THE BLACK FILE BURNING IN BMAC'S FIST.",
    "",
    "RUIZ CALLED IT IN. CONVOYS ARE SAFE.",
    "DOYLE SAID BMAC SHOULD ENLIST.",
    "",
    "BMAC SAID HE WANTED A SANDWICH.",
    "",
    "THE END",
    0 };
/* radio calls during a mission: first-kill, intel found, boss warning, low health, squad down, squad back */
static const char *RADIO[] = {
    "DOYLE: NICE SWING, BMAC!",
    "RUIZ: GOT THE BRIEFCASE! EXTRACT NOW!",
    "RUIZ: THAT'S KANE! HE'S THE TARGET!",
    "RUIZ: BMAC, YOU'RE HURT! GET TO COVER!",
    "BMAC: RUIZ IS DOWN! REVIVE HIM!",
    "DOYLE: THANKS, BIG GUY.",
    "COVER ME, I'M RELOADING!",
    "ALL HOSTILES DOWN. GO TO EXTRACTION.",
    "BMAC: FOUND A GUN. NOW WE'RE TALKING.",
    "KANE: FAR FROM HOME, AREN'T YOU BOY?",
};
#endif
