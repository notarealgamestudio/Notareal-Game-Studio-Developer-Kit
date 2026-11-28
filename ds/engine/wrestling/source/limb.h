// Body-part damage for the DS wrestling engine: an AKI-style limb layer where a worked-over
// arm swings weaker, hurt legs walk slower and make kick-outs harder, and head damage keeps a
// wrestler down longer. Plain integer rules in a header so a host compiler can test them
// without libnds (tests/test_wrestling_ds_limb.c).
#ifndef NR_LIMB_H
#define NR_LIMB_H

enum { LIMB_HEAD, LIMB_BODY, LIMB_ARM, LIMB_LEG, LIMB_COUNT };
#define LIMB_MAX 100

static inline int limb_clamp(int v) { return v < 0 ? 0 : v > LIMB_MAX ? LIMB_MAX : v; }

// Damage accumulates per part and stops at 100; a negative hit is ignored.
static inline int limb_add(int cur, int dmg) { return limb_clamp(cur + (dmg < 0 ? 0 : dmg)); }

// A hurt arm hits softer: 100% at 0 damage, 75% at 100.
static inline int limb_power_pct(int arm) { return 100 - limb_clamp(arm) / 4; }

// Hurt legs walk slower: 100% at 0 damage, 67% at 100.
static inline int limb_speed_pct(int leg) { return 100 - limb_clamp(leg) / 3; }

// Hurt legs make the kick-out mash longer (extra presses needed).
static inline int limb_kick_add(int leg) { return limb_clamp(leg) / 12; }

// Head damage adds frames to the knockdown before a wrestler can get up.
static inline int limb_stun_add(int head) { return limb_clamp(head) / 2; }

#endif
