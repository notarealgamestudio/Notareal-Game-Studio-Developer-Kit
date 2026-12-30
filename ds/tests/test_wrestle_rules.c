#include <stdio.h>
#include "../shared/wrestle_rules.h"

int main(void)
{
    int pass = 0, fail = 0;
#define CK(c, m) do { if (c) pass++; else { fail++; printf("FAIL %s\n", m); } } while (0)

    /* Hit window is inclusive from hit to hit + win. */
    CK(!wr_in_hitwin(9, 10, 8), "one frame before the hit is not live");
    CK(wr_in_hitwin(10, 10, 8), "the hit frame is live");
    CK(wr_in_hitwin(18, 10, 8), "the last frame of the window is live");
    CK(!wr_in_hitwin(19, 10, 8), "one frame after the window is dead");
    CK(!wr_in_hitwin(10, 10, 0), "a zero hit window is off");

    /* Only the first frames of guard reverse; the frame the window closes is a plain block. */
    CK(wr_reversal(0, 9), "guard on frame 0 reverses");
    CK(wr_reversal(8, 9), "guard on the last reversal frame reverses");
    CK(!wr_reversal(9, 9), "guard on frame 9 is a plain block");
    CK(!wr_reversal(-1, 9), "no guard never reverses");

    /* Holding guard extends it; letting go lets it end two frames later. */
    CK(wr_guard_held_dur(10, 22, 1) == 12, "held guard extends the duration");
    CK(wr_guard_held_dur(10, 22, 0) == 22, "released guard keeps its duration");
    {
        int t = 0, dur = 22, live = 1;
        for (int f = 0; f < 60; f++) {
            dur = wr_guard_held_dur(t, dur, 1);
            t++;
            if (!wr_guard_live(t, dur)) { live = 0; break; }
        }
        CK(live, "holding guard from frame 0 keeps it live for 60 frames");
    }
    {
        int t = 0, dur = 22, live = 1;
        for (int f = 0; f < 60; f++) {
            if (wr_guard_live(t, dur)) { t++; continue; }
            live = 0;
            break;
        }
        CK(!live && t == 22, "a tapped guard ends after its 22 frames");
    }
    {
        /* A tap at frame 40 reverses a blow that lands 5 frames later; holding since frame 0 does not. */
        int tap_t = 5, held_t = 45;
        CK(wr_reversal(tap_t, 9), "a late tap reverses the incoming blow");
        CK(!wr_reversal(held_t, 9), "a held guard blocks without reversing");
    }

    printf("wrestle rules: %d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
