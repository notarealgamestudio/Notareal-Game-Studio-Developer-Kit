// Copied unchanged from ds/engine/sigil/source for the Crypt Studio in ds/engine/northmemphis.
// Memphis Sigil gear helpers: pure integer maths for the DR-660 / SP-1200 / 4-track modes (host-testable).
// Triplet grid timing, cowbell scale lock, 808 decay, grit quantisation, row FX send nibbles.
#pragma once
#include <stdint.h>

// Screwed master speed: 0 = 100%, 1 = 85%, 2 = 75% (tempo and pitch move together)
static inline int gear_speed_pct(int mode) { return mode == 1 ? 85 : mode == 2 ? 75 : 100; }
// Grid: 0 = 16 steps of 24 ticks (96 PPQ straight), 1 = 12 steps of 32 ticks (triplet bar)
static inline int gear_steps(int grid_mode) { return grid_mode ? 12 : 16; }
static inline int gear_ticks_per_step(int grid_mode) { return grid_mode ? 32 : 24; }
// Roll gap in ticks: 32nd notes (12) in straight grid, triplet 16ths (16) in triplet grid
static inline int gear_roll_gap(int grid_mode) { return grid_mode ? 16 : 12; }
// Effective BPM after screwed speed (never below 20)
static inline int gear_bpm_scaled(int bpm, int mode) { int b = (bpm * gear_speed_pct(mode) + 50) / 100; return b < 20 ? 20 : b; }

// 808 cowbell scale lock in MEL: 0 off, 1 natural minor, 2 phrygian. Note is a semitone index; pitch class is note mod 12.
static inline int gear_scale_ok(int note, int mode)
{
    static const uint8_t MIN[12] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0 };   // C D Eb F G Ab Bb
    static const uint8_t PHR[12] = { 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0 };   // C Db Eb F G Ab Bb
    if (mode != 1 && mode != 2) return 1;
    int p = note % 12; if (p < 0) p += 12;
    return (mode == 1 ? MIN : PHR)[p];
}
static inline int gear_scale_snap(int note, int mode)
{
    if (mode != 1 && mode != 2) return note;
    for (int n = note; n >= 0; n--) if (gear_scale_ok(n, mode)) return n;
    return 0;
}

// Row FX send byte: upper nibble Tape Dirt (0..15), lower nibble Slapback echo (0..15)
static inline int gear_send_dirt(uint8_t s) { return s >> 4; }
static inline int gear_send_echo(uint8_t s) { return s & 15; }

// 12-bit grit quantises the 8-bit sample to 6 bits, 8-bit grit to 4 bits; both hold every second sample (11025 Hz)
static inline int gear_grit_quant(int v, int mode)
{
    if (mode == 1) return v & ~3;
    if (mode == 2) return v & ~15;
    return v;
}

// Long-decay 808: 0 short punch (4000 samples), 1 mid (9000), 2 long (full sample)
static inline int gear_bass_len(int decay, int full_len)
{
    if (decay <= 0) return 4000 < full_len ? 4000 : full_len & ~3;
    if (decay == 1) return 9000 < full_len ? 9000 : full_len & ~3;
    return full_len & ~3;
}
