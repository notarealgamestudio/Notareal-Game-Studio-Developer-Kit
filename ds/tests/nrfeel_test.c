#include <stdio.h>
#include <math.h>
#include "../engine/common/nrfeel.h"
static int fails;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s\n", m); fails++; } else printf("PASS %s\n", m); } while (0)
int main(void)
{
    Feel f; feel_init(&f);
    feel_hit(&f, 4, 0.2f); CHECK(feel_frozen(&f), "hit freezes the simulation");
    for (int i = 0; i < 4; i++) feel_tick(&f);
    CHECK(!feel_frozen(&f), "hit-stop ends after its ticks");
    feel_hit(&f, 500, 0); CHECK(f.stop == 12, "hit-stop is capped at 12 ticks");
    feel_init(&f); feel_hit(&f, 0, 1.0f); for (int i = 0; i < 60; i++) feel_tick(&f);
    float ox, oy; feel_shake_xy(&f, &ox, &oy); CHECK(ox == 0 && oy == 0, "shake dies away");
    feel_init(&f); feel_hit(&f, 0, 1.0f); float mx = 0; for (int i = 0; i < 20; i++) { feel_shake_xy(&f, &ox, &oy); if (fabsf(ox) > mx) mx = fabsf(ox); if (fabsf(ox) > 1.0f || fabsf(oy) > 1.0f) mx = 99; feel_tick(&f); }
    CHECK(mx > 0.05f && mx <= 1.0f, "shake moves but never exceeds its amplitude");
    Spring s = { 0, 0 }; float peak = 0; int settled = -1;
    for (int i = 0; i < 200; i++) { float p = spring_step(&s, 10.0f); if (p > peak) peak = p; if (settled < 0 && fabsf(p - 10) < 0.05f && fabsf(s.vel) < 0.01f) settled = i; }
    CHECK(peak < 10.8f, "camera spring barely overshoots"); CHECK(settled > 0 && settled < 80, "camera spring settles quickly");
    feel_init(&f); feel_burst(&f, 0, 0, 0, 200, 0.3f, 20, 1); CHECK(f.pn == FEEL_NPART, "particle pool is bounded");
    for (int i = 0; i < 25; i++) { feel_tick(&f); }
    CHECK(f.pn == 0, "particles expire");
    feel_wipe(&f, 1, 10); for (int i = 0; i < 12; i++) feel_tick(&f); CHECK(feel_wipe_amount(&f) == 1.0f, "wipe closes fully");
    feel_wipe(&f, -1, 10); for (int i = 0; i < 12; i++) feel_tick(&f); CHECK(feel_wipe_amount(&f) == 0.0f, "wipe opens fully");
    printf("%d failed\n", fails); return fails != 0;
}
