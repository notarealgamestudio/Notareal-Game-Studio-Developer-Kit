/* Host tests for the ds/arcade power-up rules (engine/arcade/source/pwr.c).
 * Build: cc -std=c99 -Wall -Wextra -Werror -I ds/engine/arcade/source ds/engine/arcade/source/pwr.c ds/tests/test_arcade_c.c -o /tmp/t_pwr
 */
#include <stdio.h>
#include "pwr.h"

static int pass, fail;
static void ck(const char *name, int cond) {
    if (cond) pass++;
    else { fail++; printf("FAIL %s\n", name); }
}

int main(void) {
    PwrRack r;
    PwrDrop d[PWR_MAX_DROPS];
    int i, cycle;

    /* ---- caps and the rack ---- */
    ck("caps are the documented ones", pwr_cap(PW_SPEED) == 3 && pwr_cap(PW_RAPID) == 2 && pwr_cap(PW_SHIELD) == 3
        && pwr_cap(PW_OPTION) == 2 && pwr_cap(PW_MISSILE) == 1 && pwr_cap(PW_SPREAD) == 1 && pwr_cap(PW_NOVA) == 1);
    ck("unknown kinds have no cap", pwr_cap(-1) == 0 && pwr_cap(PW_KINDS) == 0 && pwr_cap(99) == 0);
    pwr_rack_reset(&r);
    ck("a new rack is empty", pwr_count(&r, PW_SPEED) == 0 && pwr_count(&r, PW_NOVA) == 0);
    ck("gaining one charge works", pwr_gain(&r, PW_SPEED, 1) == 1 && pwr_count(&r, PW_SPEED) == 1);
    ck("gaining to the cap works", pwr_gain(&r, PW_SPEED, 2) == 2 && pwr_count(&r, PW_SPEED) == 3);
    ck("a full power-up adds nothing", pwr_gain(&r, PW_SPEED, 1) == 0 && pwr_count(&r, PW_SPEED) == 3);
    ck("a full power-up is not silently overfilled", pwr_gain(&r, PW_SPEED, 9) == 0 && pwr_count(&r, PW_SPEED) == 3);
    ck("an unknown kind is refused", pwr_gain(&r, 99, 1) == 0);
    ck("a zero or negative amount means one", pwr_gain(&r, PW_SPREAD, 0) == 1 && pwr_gain(&r, PW_SPREAD, -4) == 0);

    /* ---- speed and fire rate ---- */
    pwr_rack_reset(&r);
    ck("base speed without Speed Up", pwr_ship_speed(&r, 3) == 3);
    pwr_gain(&r, PW_SPEED, 1); ck("one Speed Up is one pixel", pwr_ship_speed(&r, 3) == 4);
    pwr_gain(&r, PW_SPEED, 2); ck("three Speed Ups is base + 3", pwr_ship_speed(&r, 3) == 6);
    ck("speed never exceeds base + 3", pwr_ship_speed(&r, 5) == 5 + 3);
    ck("fire interval without Rapid", pwr_fire_interval(&r, 8) == 8);
    pwr_gain(&r, PW_RAPID, 1); ck("one Rapid is two frames faster", pwr_fire_interval(&r, 8) == 6);
    pwr_gain(&r, PW_RAPID, 1); ck("two Rapids is four frames faster", pwr_fire_interval(&r, 8) == 4);
    ck("fire interval never goes below 4", pwr_fire_interval(&r, 5) == 4);

    /* ---- shield and nova are consumable ---- */
    pwr_rack_reset(&r);
    ck("no shield means no absorb", pwr_shield_take(&r) == 0);
    pwr_gain(&r, PW_SHIELD, 2);
    ck("a shield absorbs the first hit", pwr_shield_take(&r) == 1 && pwr_count(&r, PW_SHIELD) == 1);
    ck("a shield absorbs the second hit", pwr_shield_take(&r) == 1 && pwr_count(&r, PW_SHIELD) == 0);
    ck("then the hit lands", pwr_shield_take(&r) == 0);
    ck("a shield pickup is worth two hits", pwr_cost(&r, PW_SHIELD) == 2 && pwr_cost(&r, PW_SPEED) == 1);
    ck("no nova means no bomb", pwr_nova_take(&r) == 0);
    ck("one nova bomb, once", (pwr_gain(&r, PW_NOVA, 1) == 1) && pwr_nova_take(&r) == 1 && pwr_nova_take(&r) == 0);

    /* ---- the capsule cycle ---- */
    cycle = 0;
    ck("the capsule cycles speed, rapid, shield", pwr_common_next(&cycle) == PW_SPEED && pwr_common_next(&cycle) == PW_RAPID
        && pwr_common_next(&cycle) == PW_SHIELD && pwr_common_next(&cycle) == PW_SPEED);

    /* ---- carriers ---- */
    cycle = 0;
    ck("a plain enemy drops nothing", pwr_carrier_kind(PWR_CARRIER_NONE, PW_NOVA, &cycle) == -1);
    ck("the common carrier drops the cycle", pwr_carrier_kind(PWR_CARRIER_COMMON, PW_NOVA, &cycle) == PW_SPEED);
    ck("the common carrier is not the stage special", pwr_carrier_kind(PWR_CARRIER_COMMON, PW_NOVA, &cycle) == PW_RAPID);
    ck("the special carrier drops its stage's exclusive", pwr_carrier_kind(PWR_CARRIER_SPECIAL, PW_OPTION, &cycle) == PW_OPTION);
    ck("the same carrier code on another stage drops that stage's power", pwr_carrier_kind(PWR_CARRIER_SPECIAL, PW_NOVA, &cycle) == PW_NOVA);
    ck("a special carrier with no power set drops nothing", pwr_carrier_kind(PWR_CARRIER_SPECIAL, -1, &cycle) == -1);
    ck("the special does not consume the common cycle", cycle == 2);

    /* ---- drops ---- */
    for (i = 0; i < PWR_MAX_DROPS; i++) d[i].on = 0;
    ck("a drop spawns at its carrier", pwr_spawn(d, PWR_MAX_DROPS, 40, 20, PW_OPTION) == 0 && d[0].on && d[0].kind == PW_OPTION && d[0].x == 40 && d[0].y == 20);
    ck("the second drop takes the next slot", pwr_spawn(d, PWR_MAX_DROPS, 60, 20, PW_SHIELD) == 1 && d[1].kind == PW_SHIELD);
    for (i = 2; i < PWR_MAX_DROPS; i++) d[i].on = 1;
    ck("a full drop list refuses instead of overwriting", pwr_spawn(d, PWR_MAX_DROPS, 10, 10, PW_SPEED) == -1);
    ck("an unknown kind never spawns", pwr_spawn(d, PWR_MAX_DROPS, 10, 10, 42) == -1);
    ck("a bad list is refused", pwr_spawn(d, 0, 10, 10, PW_SPEED) == -1);
    for (i = 0; i < PWR_MAX_DROPS; i++) d[i].on = 0;
    pwr_spawn(d, PWR_MAX_DROPS, 30, 10, PW_SPEED);
    pwr_step(d, PWR_MAX_DROPS, 240);
    ck("a drop falls one pixel a frame and ages", d[0].y == 11 && d[0].t == 1);
    for (i = 0; i < 300; i++) pwr_step(d, PWR_MAX_DROPS, 240);
    ck("a drop that reaches the bottom is gone", d[0].on == 0);

    /* ---- collecting ---- */
    pwr_rack_reset(&r);
    pwr_spawn(d, PWR_MAX_DROPS, 100, 100, PW_SPEED);
    ck("a drop is not collected from across the screen", pwr_collect(d, PWR_MAX_DROPS, 200, 100, &r) == -1 && d[0].on == 1);
    ck("a drop is collected on contact", pwr_collect(d, PWR_MAX_DROPS, 105, 108, &r) == PW_SPEED && r.n[PW_SPEED] == 1 && d[0].on == 0);
    ck("a collected drop cannot be collected twice", pwr_collect(d, PWR_MAX_DROPS, 105, 108, &r) == -1);
    pwr_spawn(d, PWR_MAX_DROPS, 100, 100, PW_SHIELD);
    ck("a shield pickup adds two charges", pwr_collect(d, PWR_MAX_DROPS, 100, 100, &r) == PW_SHIELD && r.n[PW_SHIELD] == 2);
    pwr_gain(&r, PW_SHIELD, 1);     /* full */
    pwr_spawn(d, PWR_MAX_DROPS, 100, 100, PW_SHIELD);
    ck("a full rack reports a wasted pickup, not a crash", pwr_collect(d, PWR_MAX_DROPS, 100, 100, &r) == -2 && d[0].on == 0 && r.n[PW_SHIELD] == 3);

    printf("%d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
