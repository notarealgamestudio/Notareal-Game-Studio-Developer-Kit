# Memphis Sigil: the DS studio, and what v3 adds

Memphis Sigil (`ds/engine/sigil`) is a DS music-production ROM: a drum machine, a bass line, a melody layer,
a tape deck and a six-track mixtape, with a small RPG layer (The Hollow) on top. Everything you hear is
synthesised at boot from integer maths - no sampled records, no KORG assets.

This page covers the studio as it works after the v3 pass: the new **melody layer**, the **four drum kits**,
the **mixer** and **track naming**, plus the project format change and what is still not there.

## The studio at a glance

| Tab | What it does |
|---|---|
| **SEQ** | 8 rows x 16 steps. Tap a cell to place a hit, drag to paint, hold to cycle 127/100/64/32. Tap the row label to audition it. GRV\< / GRV\> load the 36 KORG M01 groove skeletons. SWG sets swing. |
| **PAD** | The eight pads, one per row: tap to play, SND\< / SND\> pick the sound, PIT-/+ transpose, VOL-/+ set the level, KIT\< / KIT\> switch drum kit. |
| **808** | The bass piano roll (13 notes up from ROOT). OCT and KEY set the bass root; the row plays the 808 BASS sample or one of the eight bass voices (KEYS tab, BASS mode). |
| **MEL** | **New:** the melody piano roll. 25 notes (low and high page), sixteen steps, twelve presets, its own octave. Tapping a note plays it so you can hear what you are writing. |
| **SNG** | The song chain: up to sixteen pattern slots (A-E), SONG on/off, length. |
| **MIX** | **New:** nine levels - the eight rows plus master - as draggable bars, with a percentage readout. |
| **FIL** | Eight project slots on the SD card (`fat:/MEMPHIS_SIGIL/PROJECTS/SONG_nnn.msig`), with a RAM copy, a verify-before-replace write and a `.bak` fallback. |
| **TPE** | The six-track mixtape. SAVE / LOAD the selected track, **NAME** to rename it, and the tape deck: CLEAN, WARM, WORN, RADIO, DEAD (the last two are locked behind sigils in career mode). |
| **KEY** | Live instruments: Crypt Keys (12 presets), Black Bass (8 presets) and the Bone Sampler (12 pads). With REC on, a key records into the melody layer and a bass note records into row 7. |

Transport is always at the bottom: PLAY/STOP, REC, BPM, master volume, pattern A-E, COPY/PSTE/CLR/RND.
Buttons: X play/stop, Y record, L/R pattern, START play, SELECT stop, up/down BPM.

## The melody layer

The brief asks for a drum machine, a bass and a melody that can be written independently. Until v3 the bass
and the "keys" shared row 7, so a melody overwrote the bass line. Now:

- `P.mel[pattern][step]` holds a melody note (0-24 semitones above the melody octave) or 255 for a rest.
- The melody has its own preset (`P.melv`, one of the twelve Crypt Keys voices) and its own octave
  (`P.meloct`, 2-5), so changing the bass preset or the melody preset never changes the other.
- It plays on **channel 9**, the bass on 7 and live keys on 8, so the three never cut each other off.
- The MEL tab enters notes; the KEYS tab records them live while the sequencer runs.
- A pattern can now hold drums, bass and melody together; the song chain plays all three.

## Drum kits

Four kits, each a full set of eight rows (row 7 is always the bass):

| Kit | Character |
|---|---|
| GRAVEYARD | 808 kick, snare, clap, closed/open hats, cowbell, rim - the default |
| CASSETTE | punch kick, snap snare, clap, hats, rim, tom - drier and tape-worn |
| HOLLOW | 808 kick, snare, clap, metal hat, open hat, tom, cowbell |
| CLUB | punch kick, snare, clap, hats, cowbell, tom - straighter, for gigs |

Switching a kit rewrites the eight row sounds and remembers the choice in the project (`P.kit`). Pattern data
is untouched, so a kit switch re-voices the beat without rewriting it.

## Track naming

The six mixtape slots show the saved project's name. **TPE -> NAME** opens a letter keyboard (A-Z, space,
delete, 15 characters). Confirming renames the project and, if that slot holds a saved track, saves it again
so the file and the tape label agree. Six tracks with six real names is what the mixtape screen was missing.

## Project format v3

`.msig` is little endian, `MSIG` + u16 version + u16 payload size, payload, then a CRC-32 of everything
before it.

| Version | Payload | What it holds |
|---|---|---|
| 1 | 1504 | name, tempo, swing, master, chain, row sounds/pitch/level, 5 patterns of drums + bass notes |
| 2 | 1506 | v1 + tape colour + bass voice |
| 3 | 1669 | v2 + kit, melody preset, melody octave + 5 x 32 melody steps |

v3 is written by both the DS and `kit/nrsigil.js`. **v1 and v2 files still load**: the reader checks the
payload size that belongs to the file's own version, then fills the missing fields with defaults (kit 0,
melody preset 0, octave 4, every melody step a rest), so an old save opens and plays as it did.

Refusals are explicit: too short, bad magic, version 0 or newer than the build, CRC mismatch, payload size
that disagrees with the version, impossible tempo, and out-of-range kit/voice/octave (clamped) or melody note
(turned into a rest).

## What is tested, and what is not

- `ds/tests/test_sigil_c.c` - 32 host checks on the codec (new): v3 round trip byte for byte, every field
  including melody/kit/octave, all refusals, and real v1 and v2 files loading with their defaults.
- `ds/tests/test_sigil.js` - 56 checks: codec, the synth parity hashes (unchanged), starters, WAV render, the
  ROM block, the new kits/melody fields, and v1/v2 compatibility built from real byte layouts.
- `ds/engine/sigil/source/main.c` was type/syntax checked against stub DS headers, because there is no
  BlocksDS toolchain on this machine. The ROM in the repo (`nr_sigil.nds`) is the older build: the MEL/MIX
  screens, kits, naming and v3 saves are **source only** until it is rebuilt. Until then an exported ROM
  still runs the old engine, which reads v1/v2 only and ignores the melody and kit fields.

Not built: melody polyphony (one melody voice), sample trimming and chopping (the Bone Sampler plays whole
one-shots), per-track effect sends, a PC preview of the melody layer (the WAV renderer still plays drums and
bass only, so an exported preview will be missing the melody), and any RPG district art beyond The Hollow's
menus.
