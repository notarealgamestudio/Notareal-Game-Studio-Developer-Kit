/* pwr.h - Gradius-style power-up rack, carrier drops and pickups for ds/arcade.
 *
 * Why this is its own file: the DS runtime (main.c) cannot be built on this machine, but the rules that
 * decide what a carrier drops, what a pickup gives, how many charges a power-up holds, how much faster the
 * ship gets and when a shield absorbs a hit are plain C with no DS headers. Keeping them here means the
 * host test (ds/tests/test_arcade_c.c) proves the rules, and main.c only has to call them.
 */
#pragma once
#include <stdint.h>

#define PWR_MAX_DROPS 8

enum { PW_SPEED, PW_RAPID, PW_SHIELD, PW_OPTION, PW_MISSILE, PW_SPREAD, PW_NOVA, PW_KINDS };

typedef struct { uint8_t n[PW_KINDS]; } PwrRack;
typedef struct { int16_t x, y; uint8_t on, kind, t; } PwrDrop;

/* carrier codes as packed in a SHMP/CMP4 enemy type (byte 7) */
enum { PWR_CARRIER_NONE = 0, PWR_CARRIER_COMMON = 1, PWR_CARRIER_SPECIAL = 2 };

void pwr_rack_reset(PwrRack *r);
int  pwr_cap(int kind);                              /* max charges of one power-up (0 = unknown kind) */
int  pwr_gain(PwrRack *r, int kind, int amount);     /* charges actually added; 0 = capped or unknown */
int  pwr_count(const PwrRack *r, int kind);
int  pwr_fire_interval(const PwrRack *r, int base);  /* base - 2 per Rapid, never below 4 frames */
int  pwr_ship_speed(const PwrRack *r, int base);     /* base + Speed, at most base + 3 */
int  pwr_shield_take(PwrRack *r);                    /* 1 = a hit was absorbed, 0 = no shield left */
int  pwr_nova_take(PwrRack *r);                      /* 1 = the bomb was spent, 0 = none in the rack */
int  pwr_cost(PwrRack *r, int kind);                 /* what a pickup of this kind gives (Shield gives 2) */

int  pwr_common_next(int *cycle);                    /* the capsule cycle: speed, rapid, shield, speed... */
int  pwr_carrier_kind(int carrier, int stage_special, int *cycle);   /* power kind dropped, or -1 */

int  pwr_spawn(PwrDrop *d, int n, int x, int y, int kind);           /* index used, or -1 when full */
void pwr_step(PwrDrop *d, int n, int floor_y);                       /* fall, expire at the bottom */
int  pwr_collect(PwrDrop *d, int n, int px, int py, PwrRack *r);      /* kind collected, or -1 */
