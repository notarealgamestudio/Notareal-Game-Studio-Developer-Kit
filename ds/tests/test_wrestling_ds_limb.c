// Host test for the DS wrestling body-part damage rules (source/limb.h). No DS toolchain needed.
#include <stdio.h>
#include "limb.h"

static int fails;
#define CK(c, m) do { printf((c) ? "PASS %s\n" : "FAIL %s\n", m); if (!(c)) fails++; } while (0)

int main(void)
{
    CK(LIMB_COUNT == 4, "four body parts: head, body, arm, leg");
    CK(limb_add(0, 4) == 4, "damage accumulates");
    CK(limb_add(90, 30) == LIMB_MAX, "part damage stops at 100");
    CK(limb_add(10, -5) == 10, "negative damage is ignored");
    CK(limb_clamp(-3) == 0, "clamp floors at zero");
    CK(limb_power_pct(0) == 100 && limb_power_pct(40) == 90 && limb_power_pct(100) == 75, "a hurt arm hits at 90% / 75%");
    CK(limb_power_pct(150) == 75, "an over-damaged arm is clamped");
    CK(limb_speed_pct(0) == 100 && limb_speed_pct(60) == 80 && limb_speed_pct(100) == 67, "hurt legs slow movement to 80% / 67%");
    CK(limb_kick_add(0) == 0 && limb_kick_add(48) == 4 && limb_kick_add(96) == 8, "hurt legs add kick-out presses");
    CK(limb_stun_add(0) == 0 && limb_stun_add(40) == 20 && limb_stun_add(100) == 50, "head damage adds 20 / 50 frames of stun");
    printf(fails ? "test_wrestling_ds_limb: %d FAILED\n" : "test_wrestling_ds_limb: OK\n", fails);
    return fails ? 1 : 0;
}
