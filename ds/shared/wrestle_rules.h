/* wrestle_rules.h - timing rules shared by the two DS wrestling match engines and the host test.
 * Guard and reversal are separate layers:
 *   - holding L keeps guard up (chip damage only) for as long as it is held;
 *   - starting guard inside the reversal window turns the blow back (wr_reversal).
 * A hit stays live for the hit window so a blow can land on any of its active frames. */
#ifndef WRESTLE_RULES_H
#define WRESTLE_RULES_H

static int wr_in_hitwin(int t, int hit, int win) { return win > 0 && t >= hit && t <= hit + win; }
static int wr_reversal(int guard_t, int rev_win) { return guard_t >= 0 && rev_win > 0 && guard_t < rev_win; }
static int wr_guard_held_dur(int t, int dur, int held) { return held ? t + 2 : dur; }
static int wr_guard_live(int t, int dur) { return t < dur; }

#endif
