#include <stdio.h>
#include "../engine/common/nrcapture.h"
static int fails;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s\n", m); fails++; } else printf("PASS %s\n", m); } while (0)
int main(void)
{
    static const CapStep script[] = { { 0, 1 }, { 10, 2 }, { 20, 0 }, { 3000, 4 } };
    CapMode c; cap_init(&c, script, 4);
    CHECK(cap_debug_ok(&c), "debug overlays are allowed when capture mode is off");
    CHECK(cap_tick(&c, 0) == 0 && cap_tick(&c, 8) == 8, "when disabled the real pad passes straight through");
    cap_enable(&c, 1); CHECK(!cap_debug_ok(&c), "capture mode hides debug overlays");
    for (int i = 0; i < CAP_IDLE_TICKS - 2; i++) cap_tick(&c, 0);
    CHECK(!c.playing, "no loop before the idle time is up");
    unsigned k = 0; for (int i = 0; i < 3; i++) k = cap_tick(&c, 0);
    CHECK(c.playing && cap_wants_reset(&c), "after the idle time the loop starts and asks for a restart");
    CHECK(cap_wants_reset(&c) == 0, "the restart request is read once");
    (void)k; k = 0; int t0 = c.t;
    for (int i = 0; i < 12 - t0; i++) k = cap_tick(&c, 0);
    CHECK(k == 2, "the script plays its inputs on time");
    CHECK(cap_tick(&c, 16) == 16 && !c.playing, "a real button press takes control back at once");
    for (int i = 0; i < CAP_IDLE_TICKS + 5; i++) cap_tick(&c, 0);
    cap_wants_reset(&c); int resets = 0; for (int i = 0; i < CAP_LOOP_TICKS * 2 + 10; i++) { cap_tick(&c, 0); resets += cap_wants_reset(&c); }
    CHECK(resets == 2, "the loop restarts every 60 seconds");
    printf("%d failed\n", fails); return fails != 0;
}
