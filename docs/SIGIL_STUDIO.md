# Memphis Sigil: the DS studio, and what v3 and v4 add

Memphis Sigil (`ds/engine/sigil`) is a DS music-production ROM: a drum machine, a bass line, a melody layer,
a tape deck and a six-track mixtape, with a small RPG layer (The Hollow) on top. Everything you hear is
synthesised at boot from integer maths - no sampled records, no KORG assets.

This page covers the studio as it works after the v3 pass (the **melody layer**, the **four drum kits**, the **mixer**, **track naming**) and the v4 pass (the **VOC tab**, ARM7 microphone capture, IMA-ADPCM vocal takes in cart flash or RAM, and `.msig` v4), plus what is still not there.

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
| **VOC** | **New (v4):** two vocal takes. TAKE 1/2 select a slot, RATE cycles 6K/4K/8K/3K, REC records from the DS microphone through the ARM7 mic mailbox, PLAY plays the decoded take on channel 10 with REV, PIT-/+ (semitone) and screwed speed. LOAD/SAVE write the take to cart flash (`VOC4` directory) or to the RAM mirror when no type-3 flash is present; IN+/OUT- trim the take in 0.1 s steps. |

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

## Project format v4

v4 keeps the v3 header (`MSIG`, u16 version, u16 payload size, payload, CRC-32) and extends the payload to
1688 bytes (1700 total, `MS_VER 4`). New fields: `vocal_slot` (0/1 or 255 none), `vocal_rate_mode` (0-3),
`vocal_trim_start`, `vocal_trim_end` (0.1 s units, default 600 = 60.0 s), `vocal_pitch` (-12..12 semitones),
`vocal_flags` (bit 0 reverse), `grid_mode`, `grit_mode`, `screwed_speed` (100/85/75), `row_fx_send[8]`.
v1-v3 files still load with defaults; out-of-range v4 fields clamp. The same `msig.h` is copied into
`ds/engine/sigil/source` and `ds/engine/hollow/source`, so both studios read and write the same files.

## Vocal takes: mic, ADPCM, storage

- **Capture.** ARM9 posts `MB_MIC_START` (ring address, sample rate, ring bytes as a power of two) in the
  shared mailbox (`ds/shared/mailbox.h`: `mic_wr`, `mic_state`, `mic_hz`). ARM7 starts TIMER3 (reload
  `0x10000 - (16777216 + hz/2)/hz`, CR = enable + divider 1 + IRQ enable bit 6), polls `REG_IF & IRQ_TIMER3`,
  reads `micReadData12() >> 4 - 128` as a signed byte into the ring and bumps `mic_wr`. ARM9 invalidates the
  ring cache before it reads. A second press posts `MB_MIC_STOP`; the take ends at the slot limit or 60 s.
- **Codec (`voc.h`).** IMA-ADPCM in 516-byte blocks: int16 predictor, u8 step index, u8 pad, then 512 nibble
  bytes = 1024 samples. Decoder clamps to signed 8-bit; predictor/step are kept at 8-bit sample scale `<< 8`.
  Block 0 is primed to the first sample (`pred = first << 8`, index 16), so a take with a short lead-in does
  not waste bits ramping from silence. Limits: `VOC_SLOT_MAX 190000`, `VOC_MAXBLOCKS 368`,
  `VOC_MAXBYTES 189888`, `VOC_MAXSAMP 376832`. 60 s at 6 kHz is 352 blocks = 181,632 B.
- **Playback.** ARM9 decodes blocks into `voc_pcm`, applies trim (0.1 s units, 4-byte aligned), optional
  reverse and pitch (`SY_SEMI_Q8`), optionally slows to 85/75% for screwed playback, then sends PCM8 on
  channel 10 (`snd_sample_ch(10, ...)`). It is software decode, not hardware ADPCM.
- **Storage.** With a type-3 cart flash of at least 0x40000 bytes (`cardEepromGetType() == 3`,
  `cardEepromGetSize()`), the `VOC4` directory lives at offset 0 (16-byte slot records at +16 and +32),
  slot 0 at 0x10000 and slot 1 at 0x40000 (needs >= 0x80000 bytes). Save erases 3 x 64 KB sectors, writes
  256-byte chunks with VBlank waits and verifies by reading back. Without flash (or in the headless emulator)
  takes are mirrored in `voc_ram[2][VOC_MAXBYTES]` and the header says `RAM 2`.

## What is tested, and what is not

- `ds/tests/test_sigil_c.c` - 42 host checks: v4 round trip byte for byte, every field including vocal/gear
  fields, clamping, all refusals, and real v1-v3 files loading with their defaults.
- `ds/tests/test_voc_c.c` - 16 host checks on `voc.h`: IMA round trips (sine max error 27/255, mean 0.5), silence,
  single-block decode, square wave, overflow and partial-tail handling, and the 60 s 6 kHz size budget.
- `ds/tests/test_sigil.js` - 61 checks: v4 codec, the synth parity hashes (unchanged), starters, WAV render, the
  ROM block, the new vocal/gear fields, and v1-v3 compatibility built from real byte layouts.
- **Built and run in headless DeSmuME (22 Dec 2026).** `ds/engine/sigil/nr_sigil.nds` is the v4 engine:
  boot menu -> FREE STUDIO -> VOC, REC fills the mic ring (`mic_state=1`, `mic_hz=6000`, `mic_wr` 19750 at
  ~220 frames, 41519 at stop), REC stops -> `TAKE 6.9 S 20K`, SAVE -> `SAVED TO RAM`, TAKE 2 records/saves
  (1.5 S 5K), LOAD -> `TAKE LOADED` (6.9 S 20K), REV and PIT- update (P-3, REV), trim 0.0-58.0, PLAY posts a
  channel-10 command. Screens in `ds/artifacts/memphis_sigil/screens/memphis_sigil_voc_*.png`. The Hollow was
  rebuilt with the same v4 `msig.h` (`hollow_world.nds`).
- **Not verified:** cart Flash erase/write/verify on a real type-3 chip, real DS microphone audio (headless
  DeSmuME feeds an emulated mic), sound by ear, RG DS Plus / DraStic, and a full `ds/tests/sigil_rom_e2e.py`
  run (paths and tab coordinates updated, not re-run).

Not built: the rest of the handoff spec's P1-P3 items - triplet/grit/screwed/decay/roll gear features and
row FX send UI, the Hollow campaign, WAV renderer and editor parity for v4 vocals; melody polyphony, sample
chopping, and Crypt Studio reaching the new VOC tab (it shares the file format only).
