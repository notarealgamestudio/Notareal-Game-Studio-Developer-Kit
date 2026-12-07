/* NOTAREAL Wrestling 64 - AKI-inspired match core.
 * The match rules and move data live here so the N64 front end and the host
 * regression test run exactly the same logic. */
#ifndef WR64_H
#define WR64_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

#define WR_MAX_FIGHTERS 4
#define WR_MOVE_COUNT 24          /* the moves a roster entry can name (the studio writes these ids) */
#define WR_MOVE_TOTAL 32          /* plus 8 engine-only weak-grapple moves (24-31) the AKI lockup uses */

/* ROM section "WR64". All fields are little-endian on disk; the N64 loader
 * byte-swaps the multi-byte fields once. */
#pragma pack(push, 1)
typedef struct {
    char magic[4];              /* WR64 */
    u8 version;
    u8 wrestler_count;
    u8 match_type;
    u8 arena;
    u8 difficulty;
    u8 time_minutes;
    u8 rules;                   /* bit0 rope break, bit1 count out, bit2 reversals, bit3 limb damage */
    u8 rounds;                  /* 0 = one fall, 2 = two out of three */
    char title[32];
    u8 ring_r, ring_g, ring_b;
    u8 mat_r, mat_g, mat_b;
    u8 rope_r, rope_g, rope_b;
    u8 apron_r, apron_g, apron_b;
    u8 crowd, lights, logo, reserved;
    u8 reserved2[4];
} WrHeader;                     /* 64 bytes */

typedef struct {
    char name[16];
    u8 sex, skin, hair, hairc, eyes, beard, top, pants, boots;
    u8 finisher;                /* move index, 0-23 */
    u8 heel;
    u8 strength, speed, endurance, technique;
    u8 spirit_gain;
    u8 weight_class;            /* 0 cruiser, 1 heavyweight, 2 superheavy */
    u8 ai_style;                /* 0 balanced, 1 striker, 2 grappler, 3 high flyer, 4 powerhouse */
    u8 taunt;
    /* 0 weak strike, 1 strong strike, 2-5 front grapples (up/down/left/right),
     * 6 back grapple, 7 ground, 8 top rope, 9 finisher, 10 running, 11 spare */
    u8 moves[12];
    u8 trunks_color, boot_color, accent_color;
    u8 pad[2];
} WrWrestler;                   /* 52 bytes */
#pragma pack(pop)

enum {
    WR_SINGLES = 0, WR_NODQ, WR_FALLS, WR_TRIPLE, WR_FATAL,
    WR_LMS, WR_IRONMAN, WR_CAGE, WR_TLC, WR_BARB, WR_MATCH_TYPES
};

enum { WR_HEAD = 0, WR_BODY, WR_ARM, WR_LEG };

enum {
    WR_STRIKE_WEAK = 0, WR_STRIKE_STRONG, WR_GRAPPLE, WR_BACK,
    WR_RUN, WR_GROUND, WR_TOP, WR_FINISHER, WR_SUBMISSION
};

typedef struct {
    const char *name;
    u8 type;
    u8 dmg;
    u8 startup;
    u8 active;
    u8 recovery;
    u8 range;                   /* tenths of a metre */
    u8 part;
    u8 spirit;
    u8 reversal;                /* 0-100, how easy it is to reverse */
    u8 knockdown;
    u8 prone;                   /* the victim lands face down */
} WrMove;

enum {
    FS_IDLE = 0, FS_WALK, FS_RUN, FS_STRIKE, FS_GRAPPLE, FS_HELD,
    FS_HIT, FS_DOWN, FS_GETUP, FS_PIN, FS_PINNED, FS_BLOCK,
    FS_TAUNT, FS_CLIMB, FS_WIN, FS_LOSE,
    FS_SUB, FS_SUBHELD,         /* the submission struggle: holder / held */
    FS_LOCK, FS_LOCKED,         /* AKI tie-up: the wrestler who won the grapple / the one caught in it */
    FS_WHIP,                    /* Irish-whipped: running to the ropes and back */
    FS_DAZED                    /* groggy on the feet after a big move: a free grapple */
};

typedef struct {
    u8 a, b, z, z_edge, run, pin, taunt, climb, start;
    u8 a_held, b_held;          /* AKI: tap = weak strike / weak grapple, hold = strong */
    int x, y;                   /* stick, -100..100; y is forward */
} WrInput;

enum { WR_OBJ_NONE = 0, WR_OBJ_TABLE, WR_OBJ_LADDER, WR_OBJ_CHAIR };
typedef struct { int kind; float x, z; int hp; } WrObj;   /* TLC props */
#define WR_MAX_OBJ 8

typedef struct {
    int id;
    int hp, max_hp, spirit;
    int state, t, dur, move, hit_done;
    float x, z, yaw;
    int limb[4];
    int stun, down_t, getup_at, wins;
    int pin_mash, pin_count;
    int reversing, reversal_t;
    int blocking;
    int target;
    int ai_cool, ai_style, difficulty;
    int strength, speed, endurance, technique, spirit_gain;
    int climbing, climb_t;
    int hit_flash, taunt_t;
    int last_hit_by;
    int human;
    int frozen;                 /* tests and scripted entrances */
    int prev_a, prev_b;
    int prone, dn_blend, sweat;
    int chair;                  /* chair hits left in hand */
    int out_t;                  /* frames spent outside the ring (count-out) */
    /* AKI engine state */
    int ah, bh;                 /* frames A / B have been held (tap vs hold) */
    int lock_t, lock_strong, lock_back;   /* tie-up: frames in, strong grapple, from behind */
    int special_t;              /* SPECIAL! frames left (spirit maxed): finisher available */
    int whip_t; float whip_dx, whip_dz; int whip_bounced, whip_by;
    int rev_frame;              /* m->frames when R was last pressed (timed reversals) */
    int ai_hold;                /* AI: frames left holding A for a strong grapple */
} WrFighter;

typedef struct {
    WrHeader hdr;
    WrWrestler roster[WR_MAX_FIGHTERS];
    WrFighter f[WR_MAX_FIGHTERS];
    int n;
    int type, rules, arena, difficulty;
    int state;                  /* 0 intro, 1 live, 2 over */
    int timer;                  /* frames left */
    int frames;
    int over, winner;
    int pinner, pinned, pin_t, pin_count;
    int msg_t;
    char msg[48];
    int bell_t;
    int camera_mode, camera_t;
    int falls[WR_MAX_FIGHTERS];
    int ironman;
    int last_fall_by;
    int lms_count, lms_who;
    int hit_stop;
    WrObj obj[WR_MAX_OBJ]; int belt;        /* TLC props; belt 1 = retrieved */
    int boom_t, boom_side, boom_fire;       /* barbed wire: frames to the next blast, which side (0 -x,1 +x,2 -z,3 +z), blast flash */
    int dom_a, dom_d, dom_meter, dom_t, dom_part;     /* submission struggle: holder, held, grip 0..100, frames, body part worked */
} WrMatch;

const WrMove *wr_move(int index);
int wr_move_count(void);
const char *wr_match_name(int type);
const char *wr_part_name(int part);

/* Fill a match from a parsed section. picks[] holds roster indexes. */
int wr_begin(WrMatch *m, const WrHeader *h, const WrWrestler *roster,
             int roster_count, const int *picks, int pick_count);
void wr_step(WrMatch *m, WrInput *in, int input_count);
void wr_ai(WrMatch *m, int who, WrInput *out);
const char *wr_state_name(int state);

/* Host tests need the same deterministic RNG. */
void wr_seed(u32 seed);
u32 wr_rand(void);

#endif
