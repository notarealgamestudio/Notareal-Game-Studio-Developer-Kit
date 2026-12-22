// Host checks for the Memphis Sigil gear helpers (ds/engine/sigil/source/gear.h)
#include <stdio.h>
#include <string.h>
#include "gear.h"

static int pass = 0, fail = 0;
static void ck(const char *n, int ok) { if (ok) pass++; else { fail++; printf("FAIL %s\n", n); } }

int main(void)
{
    ck("speed 100/85/75", gear_speed_pct(0) == 100 && gear_speed_pct(1) == 85 && gear_speed_pct(2) == 75);
    ck("grid 16 steps straight", gear_steps(0) == 16 && gear_ticks_per_step(0) == 24);
    ck("grid 12 steps triplet", gear_steps(1) == 12 && gear_ticks_per_step(1) == 32);
    ck("both grids are 384 ticks a bar", gear_steps(0) * gear_ticks_per_step(0) == 384 && gear_steps(1) * gear_ticks_per_step(1) == 384);
    ck("roll gap 32nd vs triplet", gear_roll_gap(0) == 12 && gear_roll_gap(1) == 16);
    ck("screwed bpm scales down", gear_bpm_scaled(100, 0) == 100 && gear_bpm_scaled(100, 1) == 85 && gear_bpm_scaled(100, 2) == 75);
    ck("screwed bpm never zero", gear_bpm_scaled(40, 2) == 30 && gear_bpm_scaled(1, 2) == 20);

    ck("minor scale lock", gear_scale_ok(0, 1) && gear_scale_ok(2, 1) && gear_scale_ok(3, 1) && gear_scale_ok(10, 1) && !gear_scale_ok(1, 1) && !gear_scale_ok(4, 1));
    ck("phrygian scale lock", gear_scale_ok(1, 2) && !gear_scale_ok(2, 2) && gear_scale_ok(3, 2) && gear_scale_ok(10, 2));
    ck("scale lock off lets every note through", gear_scale_ok(1, 0) && gear_scale_snap(13, 0) == 13);
    ck("minor snaps black keys down", gear_scale_snap(13, 1) == 12 && gear_scale_snap(16, 1) == 15 && gear_scale_snap(18, 1) == 17);
    ck("phrygian snaps D down to Db", gear_scale_snap(14, 2) == 13 && gear_scale_snap(16, 2) == 15);
    ck("scale snap stays in range", gear_scale_snap(0, 1) == 0 && gear_scale_snap(24, 2) == 24);

    ck("send nibbles split", gear_send_dirt(0xF3) == 15 && gear_send_echo(0xF3) == 3 && gear_send_dirt(0x00) == 0 && gear_send_echo(0x0F) == 15);
    ck("grit quantisation", gear_grit_quant(13, 0) == 13 && gear_grit_quant(13, 1) == 12 && gear_grit_quant(13, 2) == 0);
    ck("grit keeps sign", gear_grit_quant(-13, 2) == -16 && gear_grit_quant(-1, 1) == -4 && gear_grit_quant(-128, 2) == -128);
    ck("808 decay lengths", gear_bass_len(0, 19844) == 4000 && gear_bass_len(1, 19844) == 9000 && gear_bass_len(2, 19844) == 19844);
    ck("808 decay short full sample", gear_bass_len(0, 1003) <= 1000 && gear_bass_len(0, 1003) % 4 == 0);

    printf("%d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
