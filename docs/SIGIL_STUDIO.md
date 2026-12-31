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
| NORTHSIDE | 808 kick, snare, clap, metal hat, open hat, tom, cowbell |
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
`ds/engine/sigil/source` and `ds/engine/northmemphis/source`, so both studios read and write the same files.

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

## Gear modes (P1 handoff)

- **Triplet grid (`SEQ`).** The `16TH` / `12TRP` button switches the sequencer between 16 steps of 24 ticks and 12 steps of 32 ticks per bar (both 384 ticks at 96 PPQ), so the bar stays the same length and the hats get a triplet feel. `grid_mode` is saved in v4. The top screen shows the 12 cells and `12T GRID`.
- **Roll (`SEQ`).** `ROLL` arms the DR-660-style stutter: every closed-hat hit plays three extra hits, 12 ticks apart (32nd notes) in straight grid or 16 ticks apart in triplet grid. `ROLL` is a live performance switch (not stored in v4).
- **808 cowbell scale lock (`MEL`).** `CBEL OFF / CBEL MIN / CBEL PHR` switches the melody voice to the pitched 808 cowbell sample and locks the note rows to C natural minor or C phrygian; tapping a row snaps to the nearest scale note and dimmed rows are out of scale. `mel_cb` is a live switch (not stored in v4).
- **808 decay (`MIX`).** `- / +` around `808 DEC` sets `SHRT` (4,000 samples), `MID` (9,000) or `LONG` (full 808 sample): short punch vs sustained sub-boom on row 7 (both the 808 sample and the pattern bass voices get shorter note lengths). `bass_decay` is a live knob (not stored in v4).
- **Grit (`MIX`).** `GRIT OFF / GRIT 12B / GRIT 8B` cycles `grit_mode` and re-renders the drum and key buffers with integer bit-shift quantisation (6 bits for 12B, 4 bits for 8B) plus 2-sample hold (22050 -> 11025 Hz). `grit_mode` is saved in v4.
- **Screwed master speed (`TPE`).** `SPD 100 / SPD 85 / SPD 75` cycles `screwed_speed`: the sequencer timer, drum/bass/melody/keys/sampler playback rates and the vocal take playback all scale by the same percentage, so tempo and pitch move together. `screwed_speed` is saved in v4.
- **Tape DSP (`TPE`).** CLEAN / WARM / WORN / RADIO / DEAD now apply per-mode drive gain, soft-clip saturation knee, low-pass smoothing, a gentle deterministic hiss floor, quantisation, and slow wow/flutter via the sine LUT (WORN and DEAD wobble the most). `tape` is saved in v2+.
- **Row FX sends (`MIX`).** Each of the 8 rows has a level bar, a Tape Dirt send bar (upper nibble) and a Slapback send bar (lower nibble). Tape Dirt plays an overdriven copy of the row sample on channel 12 at the send level; Slapback schedules two echoes on channel 11 (19 and 37 ticks later). `row_fx_send[8]` is saved in v4.

## What is tested, and what is not

- `ds/tests/test_sigil_c.c` - 42 host checks: v4 round trip byte for byte, every field including vocal/gear
  fields, clamping, all refusals, and real v1-v3 files loading with their defaults.
- `ds/tests/test_voc_c.c` - 16 host checks on `voc.h`: IMA round trips (sine max error 27/255, mean 0.5), silence,
  single-block decode, square wave, overflow and partial-tail handling, and the 60 s 6 kHz size budget.
- `ds/tests/test_sigil.js` - 103 checks: v4 codec, the synth parity hashes (unchanged), starters, WAV render, the
  ROM block, the new vocal/gear fields, v1-v3 compatibility built from real byte layouts, and the P3 WAV
  renderer (Crypt Keys hashes, scale lock, triplet grid, ROLL, 808 decay, hat choke, row FX sends, grit,
  tape + grit, screwed speed, melody layer and all 12 voices, cowbell lock, mute, solo, bass voice, vocal take
  with reverse/trim). `ds/tests/test_keys_c.c` - host C parity test for `keys.h`: 20 voices, 0 failed; every
  voice FNV hash equals `S.keys()` in `ds/kit/nrsigil.js`.
- **Built and run in headless DeSmuME (22 Dec 2026).** `ds/engine/sigil/nr_sigil.nds` is the v4 engine:
  boot menu -> FREE STUDIO -> VOC, REC fills the mic ring (`mic_state=1`, `mic_hz=6000`, `mic_wr` 19750 at
  ~220 frames, 41519 at stop), REC stops -> `TAKE 6.9 S 20K`, SAVE -> `SAVED TO RAM`, TAKE 2 records/saves
  (1.5 S 5K), LOAD -> `TAKE LOADED` (6.9 S 20K), REV and PIT- update (P-3, REV), trim 0.0-58.0, PLAY posts a
  channel-10 command. Screens in `ds/artifacts/memphis_sigil/screens/memphis_sigil_voc_*.png`. The Hollow was
  rebuilt with the same v4 `msig.h` (`north_memphis.nds`).
- **Gear modes seen in headless DeSmuME (22 Dec 2026).** SEQ: `16TH` -> `12TRP` reads `P.grid_mode=1`, step runs 0..11
  (vs 0..15 straight) and playback commands over 180 frames drop from 46 to 38; `ROLL` reads `roll_on=1` and
  playback commands rise to 106. TAPE: `SPD` cycles `screwed_speed` 0/1/2; WORN/RADIO redraw the tape strip and the
  wav buffer hash changes from CLEAN while `wavd` stays dirty. MIX: `GRIT` cycles 0/1/2 and changes both `wav`
  and `kw` hashes (OFF restores CLEAN); decay `+/-` changes the 808 decay (2/1/0); dragging row 0 gives
  `D12 E13` (`0xCD`) and row 1 gives `E13` (`0x0D`), and playback with sends adds echo/dirt commands (62 vs 46
  over 180 frames). MEL: `CBEL` cycles 0/1/2, row C4 enters note 0 then rest then note 0 with cowbell. FIL: save
  slot 0, NEW, LOAD restores grid 1, grit 2, speed 1 and sends `0xCD 0x0D`. Screens in
  `ds/artifacts/memphis_sigil/screens/memphis_sigil_gear_*.png`. `ds/tests/test_gear_c.c` 18/0.
- **MS-5 part 2 seen in headless DeSmuME (25 Dec 2026).** ROM `nr_sigil.nds` 350,832 B md5
  `83b46cc9d2c8020bbf9b5f6436b11ed7` (same file copied to `ds/artifacts/memphis_sigil/memphis_sigil.nds` and
  `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil.nds`): frame 120 shows the title/wheel and main menu;
  FREE STUDIO opens the SEQ screen. MIX: tapping `M` on row 0 sets `row_mute` 1 (top screen shows KICK in red
  with an empty meter) and tapping again clears it; tapping `S` on row 2 sets `row_solo` 4 (top screen shows
  CLAP in gold). Melody sustain: pattern cleared, PLAY for 400 frames, all 14 `MB_SAMPLE` commands in the
  mailbox ring are channel 9 (melody) with the loop bit (w3 bit 18) set, timer 65348 (before the fix they were
  one-shot 128-sample blips). Screens in `ds/artifacts/memphis_sigil/screens/memphis_sigil_ms13_*.png`.
- **Editor / kit (25 Dec 2026).** `ds/kit/nrsigil.js` `renderWav` now mirrors the DS ISR rules for the melody
  layer, gear modes, row sends, mute/solo and the v4 vocal take (optional `o.take`); `ds/editor/editor_sigil.js`
  adds the kit, grid, ROLL, grit, speed, 808 decay and cowbell lock rows, per-row M/S buttons and D/E send
  inputs, the melody layer editor (preset, octave, LOW/HIGH pages, 25-note grid with scale dimming/snap) and the
  vocal take controls (take 1-4/NONE, rate, trim, pitch, reverse). `ds/dist/notareal_studio.html` rebuilt; all
  three inline scripts parse. A node DOM-stub smoke run of the editor tab passed 20/20 (button clicks, melody
  cell click/toggle, mute/solo, D/E inputs, `sigilOpts`, WAV render, .msig round trip). The editor was NOT
  opened in a browser (no Playwright here).
- **Not verified:** cart Flash erase/write/verify on a real type-3 chip, real DS microphone audio (headless
  DeSmuME feeds an emulated mic), sound by ear, RG DS Plus / DraStic, and a full `ds/tests/sigil_rom_e2e.py`
  run (paths and tab coordinates updated, not re-run).

Not built (still open): melody polyphony, sample chopping, save persistence for 808 decay, ROLL, MEL cowbell lock
and mute/solo (live controls, the v4 format has no fields for them; triplet, grit, screwed speed and row FX sends
persist in v4). The 3D Crypt Studio now carries the same ten studio tabs (see "The Crypt Studio in North Memphis"
below). The North Memphis street campaign is built under MS-6 (see below).

## The Crypt Studio in North Memphis (3D game): the full studio gear (25 Dec 2026)

Owner: "okay on the music part of the game I want people to have access to similar tools as the rappers
mentioned earlier, not just the drum machine part". The Crypt Studio behind the red door in Smokey City
(`ds/engine/northmemphis/source/studio.c`, opened from the `K_STUDIO` door) had only SEQ, 808 bass and FILES.
It now has the 2D studio's ten tabs, in the 2D order:

| Tab | In the Crypt Studio |
|---|---|
| **SEQ** | 8 rows x 16 steps or 12-step triplet grid (`16TH` / `12TRP`), 36 M01 grooves (GRV- / GRV+), ROLL, CLR, RND, SWG- / SWG+, row labels audition, tap a cell to place or remove a hit (tap a placed step to clear, row 0 hits at 127), transport PLAY/STOP, REC, - BPM +, patterns A-E. |
| **PAD** | 8 pads (tap to play), KIT< / KIT>, SND- / SND+, PIT- / PIT+, VOL- / VOL+, row readout. |
| **808** | 13-note bass roll (tap to set/clear), OCT- / OCT+, BSV- / BSV+ cycles the eight Black Bass voices and the 808 SAMPLE, 808 decay SHT / MID / LONG. |
| **MEL** | 25-note melody roll (LOW / HIGH pages), 12 Crypt Keys presets < >, CBEL OFF / MIN / PHR scale lock, OCT- / OCT+, CLR MEL. |
| **SNG** | 16-slot song chain A-E (tap empty to add, tap filled to cycle), SONG:ON / OFF, LEN- / LEN+. |
| **MIX** | 8 rows with draggable LEVEL, DIRT (Tape Dirt) and ECHO (Slapback) bars, M mute, S solo, GRIT OFF / 12B / 8B, 808 DEC - / +. |
| **FIL** | 8 `.msig` track slots with SAVE / LOAD, NEW TRACK, NAME (letter keyboard) and OUT (leave the studio); SD `fat:/MEMPHIS_SIGIL/PROJECTS/SONG_nnn.msig` with a `.tmp` verify and `.bak` fallback, RAM mirror per slot when no SD card is present. |
| **TPE** | Tape deck CLEAN / WARM / WORN / RADIO / DEAD (re-renders `sy_render` -> `clean` -> coloured `wav`, applies grit and rebuilds the keys and Bone pads) and screwed speed SPEED 100 / 85 / 75. |
| **KEY** | KEYS (12 Crypt Keys voices), BASS (8 Black Bass voices, BASS: THIS VOICE / BASS: 808 SAMPLE toggle), BONE (12-pad Bone Sampler on channel 14). 8 white / 5 black piano keys with touch-hold and an envelope; with REC on and the sequencer playing, played keys write the melody and bass keys write row 7. |
| **VOC** | TAKE 1 / 2, RATE 6K / 4K / 8K / 3K, waveform box, REC / STOP, PLAY / STOP, REV, PIT- / PIT+, LOAD / SAVE, IN+ / OUT- trim (0.1 s), 6 s cap per take. |

- **Mic and ARM7.** The North Memphis Makefile now uses `ARM7ELF := ../../arm7/arm7_minimal.elf` (the tracked
  mic-capable ARM7 from `ds/arm7` that the 2D ROM uses); `snd.c` gained `snd_mic_start/stop/count/state`
  wrappers that post `MB_MIC_START` / `MB_MIC_STOP` and read `mic_wr`, `mic_state`, `mic_hz` from the mailbox
  (`icw.h` declares them). `gear.h`, `keys.h` and `voc.h` are copied unchanged from `ds/engine/sigil/source`.
- **Vocal takes.** Captured through the mic ring into `voc_ring`, encoded with the shared IMA-ADPCM `voc.h`
  into `voc_buf` (6 s cap: `VC_MAXSAMP 48000`, `VC_MAXBYTES 25000`; 3.2 s at 6 kHz is 9804 bytes = 19 blocks).
  Playback decodes, trims, optionally reverses, applies pitch and screwed speed, and plays on **channel 10**.
  TAKE 1 is mirrored in RAM (`voc_ram`) for LATER LOAD in the same run; TAKE 2 needs the SD card (`TAKE 2 NEEDS SD`).
  SD files: `fat:/MEMPHIS_SIGIL/PROJECTS/TAKE_1.voc` and `TAKE_2.voc` (header `VOC1`, rate, pitch, flags,
  nblocks, samples, payload, CRC). There is no cart-flash path in the 3D game. If the mic stays down 30 frames
  the tab says `NO MIC INPUT`.
- **Channels and RAM.** Drum rows 0-7, live keys 8, melody 9, vocal 10, Slapback echo bus 11, Tape Dirt 12,
  Bone Sampler 14; leaving the studio stops channels 0-14 and restores the town music. The new buffers
  (`clean` 20 KB, `dirtpl` 20 KB, `kw` 2.5 KB, `bone` 50 KB, `voc_buf` + `voc_ram` 50 KB, `voc_ring` 2 KB) leave
  `.bss` ending at `0x0236FED0` with the EW RAM heap starting at `0x02380000` (about 65 KB spare).
- **Blocking re-renders.** Tapping GRIT or a tape colour re-renders the drum and key buffers, which takes
  about 0.7 s of DS time; taps during that window are dropped (same as the 2D studio).

**Seen in headless DeSmuME (25 Dec 2026, py-desmume, real touch and keypad input, `/tmp/studio_test.py` and
`/tmp/studio_probe2.py`)** on `ds/artifacts/memphis_sigil/north_memphis.nds` 1,910,384 B md5
`ae1b70da3ad9580ce78a41e2c0351be7` (= `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - North Memphis.nds`):
walked to the Crypt Studio mat (32.5, -9.1) in Smokey City, A opened the studio (`tSign` 11, `P.name`
`CRYPT SESSION`, 92 BPM). SEQ: cell row 1 step 2 -> 105 then 0; PLAY runs (`playing` 1, STOP on screen, step
column advancing, `north_studio_seq_play.png`), 12TRP sets `grid_mode` 1 and shows 12 columns, RND fills 16
cells, CLR empties the pattern, GRV+ -> groove 1. PAD: pad plays and selects row, KIT> switches kit. 808: BSV
cycles voices (`bassv` 0xFF -> 0 -> 1 -> 0), decay cycles 2 -> 0, note step set (note 5). MEL: note 12 on
LOW, CBEL cycles 0/1/0, HIGH page writes 24. SNG: LEN- 4 -> 3, SONG:ON 1. MIX: level drag -> `vol[0]` 99, dirt
drag -> `row_fx_send[0]` 0x80, echo drag -> 0x8a, GRIT 0 -> 1 (`GRIT 12-BIT`), M tap `ROW MUTED`. FIL: SAVE ->
`trkused[0]` 1 (`SAVED - THIS RUN ONLY`, no SD in the emulator). TPE: WORN -> `tape` 2 then CLEAN 0; SPEED 85 /
75 / 100 -> `screwed_speed` 1 / 2 / 0. KEY: holding white key 0 gives `keyhold` 0 (gold key, `north_studio_key_rec.png`),
release -1; holding x=150 hits black key 8; BASS mode 1, BONE mode 2, Bone pad plays. VOC: REC with mic
capture (`mic_state` 1, `mic_hz` 6000, `mic_wr` 21482 = 3.5 s) -> STOP `TAKE 3.5 S` (`voc_len` 10836); SAVE ->
`SAVED TO RAM`; LOAD TAKE 2 -> `SLOT EMPTY`; LOAD TAKE 1 -> `TAKE LOADED` (9804 B, 3.2 s); PLAY -> `voc_play` 1,
STOP -> 0; REV -> `vocal_flags` 1; IN+ / OUT- trim 1.0-59.0 s. REC + PLAY on SEQ then holding a Crypt Keys key
for 25 frames wrote melody notes into `P.mel[0]` (steps 3, 5, 8, 11) while `playing` 1; B (or OUT on FIL)
returned to the street with the HUD and the town music (`north_studio_left.png`). The full story campaign was re-run
on the same ROM afterwards (`/tmp/campaign.py`): `CAMPAIGN OK in 451.9 s` (4 chapters, relic 0x3F, tape 0xFF, money 4917). Tab shots:
`ds/artifacts/memphis_sigil/screens/north_studio_{seq,seq_play,pad,808,mel,sng,mix,fil,tpe,key,bone,voc,left}.png`.


## The North Memphis street campaign (MS-6)

The 3D open world now plays as a GTA-style street slice driven by `ds/engine/northmemphis/source/street.c` / `street.h`, called from `world_run`:

- **Turf and gangs**: four original gangs own four real North Memphis districts - SMOKE CITY CREW (Smokey City: Jackson and Chelsea, Manassas to Watkins), FRAYSER HOUNDS (Frayser), RALEIGH SYNDICATE (Raleigh), HYDE PARK KINGS (Hyde Park). Four members each (leader 95 HP, others 50) chase, strafe and shoot on foot inside 16 m; bodies use four `npc_look` gang looks and show up as red dots (leaders gold) on the phone map. Entering a district prints its turf line and resets that district's crew.
- **Guns**: start with PISTOL (24 rounds). SHOTGUN (+10) and SMG (+30) pickups, plus ammo boxes, sit in the world (blue/grey blips). X cycles owned guns, Y fires with auto-aim on the nearest hostile in front (12 m pistol / 9 m shotgun / 11 m SMG; 10% headshot crit). Hits show an impact spark; shots show a muzzle flash. Empty gun: click, or a close pistol-whip.
- **Talismans, rings and jewelry**: six relics with one equip slot (L, RELICS tab, A to equip/unequip): CASKET NAIL (+50% gun damage), OBSIDIAN SIGNET RING (+25 max HP), 808 COWBELL CHARM (35% faster fire), WOLF RIVER TOOTH (fast health regen), RED-LIGHT BAND RING (+50% cash from kills), GOLD GRILL CHAIN (-35% damage taken). Pickups are green map blips and floating 3D items.
- **The eight Memphis Rap Sigils**: the eight real tape titles are used as artifact names only; all fatalities, gangs and cult lore are original fiction. Each tape is a floating 3D cassette and a pink map blip; walking over it pays $150 and records it. The eighth pays +$1000 and prints "ALL EIGHT TAPES FOUND. THE SEAL IS BROKEN." (`st_tape_mask == 0xFF`). The satchel's TAPES page lists all eight (MANIAC - WORLD OF A PSYCHO 94, LIL RAMSEY - GOIN UNDACOVA 94, PSYCHO - THE RETURN OF PSYCHO 95, TEN WANTED MEN - WANTED D.O.A. 95, CHILDREN OF CORN - THE SINGLE 95, H.O.H. - LIVIN IN A CASKET 95, MR TINIMAINE - 19 TINI 5 95, N.O.D. - NIGGAZ OF DESTRUCTION 96) with a legend/truth detail per found tape. The LORE page tells the 2017 4chan /x/ legend (souls trapped in the tape; sickness, dread, hallucinations) and debunks it: cheap 4-track recorders, worn cassettes, a TR-808 and horrorcore imagery as rebellion/metaphor for poverty and violence. The real tape titles are not presented as evidence against the real artists.
- **HUD and controls**: the phone header gains a second row: HP number + bar, weapon/ammo, TAPES n/8, five heat pips (kill heat decays), gold marker when a relic is equipped. X cycles guns, Y fires, L opens the SIGIL CASE (L/B close, LEFT/RIGHT tabs, UP/DOWN pick, A equip on RELICS). The satchel freezes the street. Pickup messages appear in the MSG strip. Kill cash goes into the normal money variable and saves with the rest of the game; tape/relic/ammo/equip state is session RAM only for now.

**Seen in headless DeSmuME (22 Dec 2026)**, release ROM `hollow_world.nds` 1,825,156 B md5 `306767b2734e8419fafe68d0b754e932`: frame 120 title card; Hollow boot HUD; 6x Y on a Casket Crew member -> shots 6/hits 3/kills 1/heat 1/ammo 24->18/HP 100->93/money 120->157; walk to (0,4) picks GOIN UNDACOVA (mask 0x2, money ->307); satchel TAPES/RELICS/LORE screens render (shots in `ds/artifacts/memphis_sigil/screens/hollow_street_*.png`). Test builds with `WORLD_START_DISTRICT/PX/PZ`: Crump Avenue relic OBSIDIAN SIGNET picked and equipped -> HP/maxHP 100->125; ammo box 24->36; SMG pickup have mask 1->5, weapon 2, ammo 30; X cycles 2->0->2; Y fires SMG 30->29.

**Not verified / still open**: collecting all eight tapes in one run (the 0xFF reward branch only code-reviewed), wasted/respawn, exit/road district transitions, the other relic effects individually, SHOTGUN pickup directly, Orange Mound/Wolf River visuals, saving street state, real DS/RG DS Plus/DraStic, sound by ear. MS-6 remains `doing`: scripted mission chapters/violent story scenes, save persistence, and a Crypt Studio pass for the supplied phonk production notes (130-160 BPM or half-time 65-80, pitched 808 cowbell melodies, fast hat rolls, 808 slides, tape saturation/wobble, 8-16/16-32/8-16/16-32/4-8 bar arrangement).


### Story mission chapters: THE EIGHTH PRESSING (first arc)

`street.c` adds a four-chapter scripted arc (THE EIGHTH PRESSING). An unknown number texts that D-Ray is dead and four crews took his tapes. Each chapter targets one gang's turf: kill four members of its crew, recover the talisman/ring/jewelry they took, and take back both tapes the crew kept. The final message flips the legend: "EIGHT TAPES. THE CURSE WAS A LEGEND." All gangs, deaths and the arc are original fiction; the 1990s history quoted in the cards is real (see the 25 Dec 2026 rename section below).

| Chapter | District / gang | Objectives (in order) | Reward |
|---|---|---|---|
| CH1 SMOKEY CITY | Smokey City / SMOKE CITY CREW | kill 4 Smoke City Crew; find CASKET NAIL; take tapes 0+1 | $200 |
| CH2 FRAYSER | Frayser / FRAYSER HOUNDS | kill 4 Frayser Hounds; find OBSIDIAN SIGNET + RED-LIGHT BAND; take tapes 2+3 | $300 |
| CH3 RALEIGH | Raleigh / RALEIGH SYNDICATE | kill 4 Raleigh Syndicate; find 808 COWBELL CHARM; take tapes 4+5 | $400 |
| CH4 HYDE PARK | Hyde Park / HYDE PARK KINGS | kill 4 Hyde Park Kings; find WOLF RIVER TOOTH + GOLD GRILL CHAIN; take tapes 6+7 | $1000 |

- The arc uses all four gangs, all six relic pickups and all eight sigil tapes.
- The phone shows the current objective in the bottom bar (gold; green when complete): e.g. "CH1 KILL SMOKE CITY CREW 0/4", "CH1 FIND THE CASKET NAIL", "CH2 FIND BOTH FRAYSER RELICS 1/2", "CH1 TAKE SMOKEY CITY TAPES 1/2", then "STORY COMPLETE: THE BLOCK IS YOURS". Phone footers moved up to y=181 to make room for the objective line at y=171.
- Scripted messages appear in the phone's MSG strip: the intro ("UNKNOWN: D-RAY DEAD. GET THE TAPES."), a message when each objective completes, and a chapter-clear message that names the next crew ("SMOKEY CITY CLEAR. FRAYSER HOUNDS NEXT.", "FRAYSER CLEAR. RALEIGH SYNDICATE NEXT.", "RALEIGH CLEAR. HYDE PARK IS LAST.", "EIGHT TAPES. THE CURSE WAS A LEGEND.").
- State is in globals `ms_chapter`, `ms_step`, `ms_gang_kills`, `ms_complete` (session RAM, like the rest of the street layer). The starting district message is replaced on the first frame by the intro text. After a mission message the objective logic holds for 120-300 ticks before sending the next one, so chained messages do not overwrite each other.

**Seen in headless DeSmuME (22 Dec 2026)**, release ROM md5 `e973dcf2b9645f3a7cd9cd83c663ebdd`, 1,827,204 B: boot objective and intro message; 8x Y killed a Casket Crew member and `ms_gang_kills` went 0->1. Test builds (`WORLD_START_DISTRICT/PX/PZ`): Hollow start (-30,4) picked tape 0, poked kills reached the relic step, real walk picked the Casket Nail, real walk picked tape 1 and cleared CH1 -> CH2 KILL CRUMP HOUNDS 0/4, money 270->620; Crump start (-5,6) picked the Obsidian Signet, 10x Y gave 2 real Crump Hound kills (`ms_gang_kills=2`), poked kills/masks showed CH2 FIND BOTH CRUMP RELICS 1/2, CH2 TAKE CRUMP TAPES 0/2, CH3 KILL MOUND SYNDICATE 0/4, then poked CH3/CH4 masks reached `ms_complete=1` with "STORY COMPLETE: THE BLOCK IS YOURS" and the final message. Screens in `ds/artifacts/memphis_sigil/screens/hollow_story_*.png`.

**Not verified / still open (first arc, before the 25 Dec follow-up)**: full un-poked playthrough of the four chapters; kills for CH1/CH3/CH4 and several relic/tape pickups for CH2-CH4 were set by probe pokes rather than earned by walking and shooting; travel between districts during a mission; mission state saving (not in SaveData); real hardware/sound. The 25 Dec follow-up below closes the playthrough and travel gaps. Still open in MS-6: save persistence for street and mission state, more chapters, and the Crypt Studio phonk pass.

### The playable storyline: story cards, waypoints, travel fixes (25 Dec 2026)

Owner: "there doesn't seem to be any 3D world segment to where you can actually play the storyline that's supposed to be based on the lore". The lore story is the 3D game `ds/engine/hollow` (artifact `ds/artifacts/memphis_sigil/hollow_world.nds`, also `Memphis Sigil - The Hollow.nds` in downloads). The ROM that opens from Memphis Sigil's THE HOLLOW menu item is the 2D music-career mode; its screen now says so and points at the 3D story ROM. This follow-up turns THE EIGHTH PRESSING into a full playable campaign and repairs the travel that made every chapter after CH2 unreachable.

**Story cards on the bottom screen** (`street.c`: `street_story_draw`, `street_story_input`, `ms_scene`, `ms_page`, `ms_scene_ch`, `STY_PROLOGUE/STY_CHAPTER/STY_CLEAR/STY_ENDING`; `world_run` calls `street_story_input(kd)` before movement and locks the street while a card is up; the 3D world keeps drawing on the top screen):
- PROLOGUE "THE EIGHTH PRESSING" (3 pages) opens on the first frame in the Hollow: the 2017 /x/ legend, D-Ray's 4-track and borrowed 808, eight dubbed tapes, four crews.
- CHAPTER scene (3 pages) at a story spot in the chapter's district (the footer becomes "A: LISTEN TO D-RAY" within 2.2 m, or "A: LISTEN"): CH1 SIGIL RECORDS (16,-4); CH2 TAPE ROOM (-22,6); CH3 THE PAYPHONE (0,22); CH4 THE RIVER END (0,-26). D-Ray's tape names the crew, the relic(s) and the tapes.
- CHAPTER n CLEAR (2 pages) names the next district and how to get there.
- ENDING "EIGHT TAPES. THE CURSE WAS A LIE." (3 pages) debunks the legend (a cheap 4-track pushed into the red, a borrowed 808, the 2017 /x/ thread, "a curse sells dubbed copies") and ends "STORY COMPLETE: THE BLOCK IS YOURS".
- A / START / touch: next page; B: skip the card. The MSG strip says "UNKNOWN: D-RAY DEAD. GET THE TAPES." after the prologue and each crew's start line after its scene ("CASKET CREW: 4 IN THE HOLLOW.", "CRUMP HOUNDS: 4 ON THE STRIP.", "MOUND SYNDICATE: 4 IN THE LOT.", "WOLF RIVER KINGS: 4 AT THE WATER.").

**Chapter steps**: `ms_step` = MS_SCENE (walk to the spot, press A) -> MS_KILL (4) -> MS_RELIC (1 or 2) -> MS_TAPES (2) -> clear card -> next chapter (MS_DONE).

**Waypoint**: `ms_target()` points at the story spot, the nearest living gang member, the nearest missing relic/tape, or - when the chapter's district is not the current one - the exit that leads toward it (`NEXT_EXIT` table in street.c + `world_exit_pos()` in world.c). It draws a gold pillar of light in the 3D world, a flashing gold marker on the phone map and appends the distance to the objective line ("CH1 GO TO THE SIGIL RECORDS 27M", "CH2 TRAVEL TO CRUMP AVENUE 34M", "CH1 KILL CASKET CREW 1/4 6M", "CH2 FIND BOTH CRUMP RELICS 1/2 17M").

**Travel fixes (the chapters after CH2 were unreachable before)**:
- `ROAD[].to[]`: Hollow {2,1,1,3}, Crump {0,255,255,0}, Orange Mound {255,0,255,255}, Wolf River {0,255,255,255}. Old value 4 indexed DIST[4]/ROAD[4] out of bounds.
- `E_OM[0]` Orange Mound bus stop moved from (0,-36) (behind the Mound Homes row, unreachable) to (0,36) in the lot; Route 9 back to Crump arrives at (0,28).
- `E_CA[1]` Crump bus now arrives at Orange Mound (0,30) (was (0,-30), inside Mound Homes).
- `SAFE[1]` (WASTED respawn in Crump) moved from (0,36) (on the bus stop, whose prompt pins the walker) to (0,30).

**Discoverability**: the Memphis Sigil ROM "THE HOLLOW" screen now ends with "3D OPEN-WORLD STORY: PLAY / MEMPHIS SIGIL - THE HOLLOW.NDS" (`ds/engine/sigil/source/main.c` `hollow_bottom`); the Studio's Hollow panel hint names the story ROM and engine (`ds/editor/editor_games3d.js` `hollowPanel`); the Hollow ROM now opens on the NOTAREAL studio mark on the top screen (70 frames, A/START/touch skips) before the title card (`ds/engine/hollow/source/main.c`).

**Seen in headless DeSmuME (25 Dec 2026, py-desmume, real keypad input only, autopilot `/tmp/campaign.py`; ROM `ds/artifacts/memphis_sigil/hollow_world.nds` 1,884,548 B md5 `fa2cbf7da6b53db1f58042410751ade4`, same file as `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - The Hollow.nds`)**:
- Boot: NOTAREAL mark on the top screen (`hollow_story_logo_boot.png`); title card "MEMPHIS SIGIL / THE HOLLOW / LOADING THE BLOCK..."; prologue card at cycle ~334; A pages 1/3 -> 2/3 -> 3/3 -> closed; MSG "UNKNOWN: D-RAY DEAD. GET THE TAPES."; objective "CH1 GO TO THE SIGIL RECORDS 27M".
- The whole campaign played from boot to ending with real input: walked to every story spot, opened and paged all 4 chapter scenes, killed all 4 crew members in each district with Y (pistol 24 rounds, then the SMG pickup from Crump; 3x WASTED and respawn along the way), picked up all 6 relics (mask 0x3F), all 8 tapes (mask 0xFF), read each clear card and the ending card, `ms_complete = 1`, money 120 -> 4875. Travel by walking: Hollow east exit -> Crump (0,24); Crump bus (0,36) -> Orange Mound (0,30); Orange Mound bus (0,36) -> Crump (0,28); Crump west exit -> Hollow (33,0); Hollow west exit -> Wolf River (0,-24). Autopilot log: `CAMPAIGN OK in 455.2 s` (final state `done 1, ch 3, step 4, relic 0x3f, tape 0xff, wasted 3`).
- Driving: from the release ROM, walk to the parked car in the Hollow, A to get in, hold UP: the car reaches the north road end and `road_travel` lands in Orange Mound at (0,33) (district 2), then A steps out at (0,32). (The old ROAD ids would have read DIST[4] there.)
- Memphis Sigil ROM `ds/artifacts/memphis_sigil/memphis_sigil.nds` 350,832 B md5 `4607a7229875a4a2fa6217eb336c3323`: the THE HOLLOW screen shows the two hint lines (`screens/memphis_sigil_hollow_hint.png`).
- Shots in `ds/artifacts/memphis_sigil/screens/`: `hollow_story_logo_boot.png`, `hollow_story_prologue.png`, `hollow_story_ch1_scene.png`, `hollow_story_ch1_fight.png`, `hollow_story_ch1_clear.png`, `hollow_story_ch2_scene.png`, `hollow_story_ch2_clear.png`, `hollow_story_ch3_scene.png`, `hollow_story_ch4_scene.png`, `hollow_story_ending.png`, `hollow_story_complete.png`, `memphis_sigil_hollow_hint.png`.

**Not verified / still open**: driving to the road ends other than the Hollow north end (south/east/west road ends and Crump/Orange Mound/Wolf River road ends: only the to[] ids and arrival parking were checked in code; the foot exits and buses were exercised in the run); sound by ear; real hardware; the Studio page in a real browser; mission/street state is still session RAM (a reload restarts the campaign at the prologue); CH4 ammo is tight for a player who sprays (the run finished with 29 SMG rounds left after using the Hollow pistol, the Crump SMG and the Crump ammo box).

### North Memphis: the invented name removed, real districts and real-lore story (25 Dec 2026)

Owner: "I did tell you that I didn't want that name in the game at all this is supposed to be based in North Memphis with real areas being depicted with the story based on the lore of Memphis phonk murder sigil from 4chan and real events that happened according to Memphis phonk rappers from the '90s with references to evil pimp, juicy j, dj Paul, crunchy black, and tommy wright iii". "The Hollow" was invented in an earlier pass (from the ICW town data) and is removed from the game.

- **Renamed**: engine `ds/engine/hollow` -> `ds/engine/northmemphis` (`NAME := nr_northmemphis`, `GAME_SUBTITLE := North Memphis`); artifact `hollow_world.nds` -> `north_memphis.nds` (= `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - North Memphis.nds`); tools `build_north_memphis.js` (banner `MEMPHIS SIGIL / NORTH MEMPHIS`, title card and pause menu NORTH MEMPHIS) and `build_memphis_sigil.js`; kit `nrhollow.js` -> `nrnorthmemphis.js` (global `NRNorthMemphis`); barber facade regenerated with `gen_north_signs.py` (sign NORTH CUTS). Neither ROM contains the string "hollow" (`grep -a -i`).
- **Real districts (`town_data.h`)**, all coordinates, building rects, pickups and exits unchanged so the campaign still works: **0 SMOKEY CITY** (main crossroads; Jackson and Chelsea, Manassas to Watkins; SIGIL RECORDS, CRYPT STUDIO, NORTH CUTS, SMOKEY CITY APTS; exits east to Frayser, west to Hyde Park), **1 FRAYSER** (Frayser Motel, Frayser Flats, Frayser Funeral, Tape Room, Wash House, Pawn and Gold; west to Smokey City, bus south on Austin Peay Hwy to Raleigh), **2 RALEIGH** (Raleigh Grocery / Bar-B-Q / Homes / Tapes / Liquor / Fades; bus back to Frayser), **3 HYDE PARK** (the river end south of Chelsea: Hyde Park House, Hyde Park Apts, Hyde Park Mission; road north to Smokey City). Gangs: SMOKE CITY CREW, FRAYSER HOUNDS, RALEIGH SYNDICATE, HYDE PARK KINGS. Roads (`ROAD[].to[]`) unchanged.
- **Real history in the streets and the story**, told factually and never as an accusation: Juicy J a North Memphis DJ before he rapped, grabbing the mic when friends got locked up; Juicy J and DJ Paul met in 1991 (Backyard Posse first); horror samples from Halloween and Friday the 13th; Crunchy Black out of North Memphis, joining in 1995; Tommy Wright III cutting Memphis Massacre at 15 in one day and selling dubs out of a backpack, Street Smart Records, Ten Wanted Men (Lil Ramsey, Princess Loko, Project Pimp), the real Runnin-N-Gunnin mugshot cover (1994), Four Corners past Whitehaven; Children of the Corn and Lil Grimm ("it was never Satanism, it was about surviving the streets"); Evil Pimp, Krucifix Klan, Slaughterhouse Records (recording from 1996, Da Exorcist Returns). Story cards rewritten: prologue = a 2017 4chan /x/ post calling eight Memphis rap tapes "sigils" and naming a copy of Niggaz of Destruction; chapters CH1 SMOKEY CITY, CH2 FRAYSER, CH3 RALEIGH, CH4 HYDE PARK; ending "EIGHT TAPES. THE CURSE WAS A LEGEND." debunks the curse (4-track pushed into the red, borrowed 808, VHS samples, a 2017 /x/ thread; a curse sells dubbed copies). LORE page: the 2017 /x/ legend and the truth (cheap 4-tracks, worn cassettes, TR-808, horror film samples, horrorcore as rebellion and metaphor). D-Ray, the four crews, the deaths, the relics and the curse stay original fiction.
- **2D Sigil ROM**: menu button and career title NORTH MEMPHIS ("NORTH MEMPHIS OPEN", "WELCOME BACK"); studio FILE tab button CAREER; career hint "3D OPEN-WORLD STORY: PLAY / MEMPHIS SIGIL - NORTH MEMPHIS" (the full file name with .NDS was 3 characters too wide and clipped); kit 3 NORTHSIDE (both engines, `nrsigil.js`, `nrcaps.js`); bass voice NORTH SQUARE; sigil RED EYE (id `red_eye`: `nrsixthseal.js`, `nrnorthmemphis.js`, engine `SIG_NAME` and lock text); preset Grave Choir. Sixth Seal career area id `hollow` -> `north`, name North Memphis (tests updated).
- **Editor / tools / knowledge**: panel labels, export file `north_memphis_content.json`, hint paragraph (`editor_games3d.js`); `nrtools.js` about texts; `nrcapabilities.js` label; new knowledge entry `ms-north-memphis-rename`. Editor rebuilt (`python3 ds/editor/build_editor.py`), `ds/launcher/studio.html` copied from the fresh build and `ds/launcher/desktop/launcher.cjs` rebuilt with esbuild (installed to `/tmp/ntools`): `node ds/tests/test_build_stamp.js` 14 passed / 0 failed. Old `hollow_*` screens removed; new `north_*` screens written.

**Seen in headless DeSmuME (25 Dec 2026, py-desmume, real keypad input only)**:
- 3D ROM `ds/artifacts/memphis_sigil/north_memphis.nds` 1,886,596 B md5 `19c45614bcf674219b1b7e8520adc932` (= `Memphis Sigil - North Memphis.nds`): NOTAREAL mark on the top screen at boot; title card "MEMPHIS SIGIL / NORTH MEMPHIS / LOADING THE BLOCK..."; prologue 1/3..3/3 read; SIGIL CASE TAPES / RELICS / LORE; SMOKEY CITY boot HUD and map (`north_boot_logo.png`, `north_title_card.png`, `north_prologue_1..3.png`, `north_world_smokey.png`, `north_satchel_tapes/relics/lore.png`).
- Full campaign from boot to ending with real input (autopilot `/tmp/campaign.py`): CAMPAIGN OK in 383.9 s; 4 chapters (Smokey City, Frayser, Raleigh, Hyde Park), 4 kills x 4 districts, 3x WASTED and respawn, 6 relics (0x3F), 8 tapes (0xFF), every story card paged including the ending, money 120 -> 4938, STORY COMPLETE (`north_story_*.png`, `north_street_frayser/raleigh/hyde_park.png`).
- 2D ROM `ds/artifacts/memphis_sigil/memphis_sigil.nds` 350,832 B md5 `26b1b861de9fc95dc66ffb36cb46b45b`: boot NOTAREAL mark, menu "NORTH MEMPHIS", career screen "NORTH MEMPHIS / SAVE 6 TRACKS TO ENTER / 3D OPEN-WORLD STORY: PLAY / MEMPHIS SIGIL - NORTH MEMPHIS" (`north_sigil_boot_30.png`, `north_sigil_title_120.png`, `north_sigil_career.png`).

**Checks**: `test_sigil.js` 103/0, `test_sixthseal.js` 38/0, `test_ai_knowledge.js` 17/0, `test_capabilities.js` 27/0, `test_templates.js` 341/0, `test_faces.js` 50/0, `test_build_stamp.js` 14/0, editor Sigil DOM-stub smoke 20/20; `test_world_games.js` 71 passed / 2 failed, both pre-existing Friendship Town failures (plan-table counts and the `row` stuck report) in `nrlifeedit.js` data this pass did not touch.

**Not verified**: real DS / RG DS Plus / DraStic; sound by ear (volume 0); driving to road ends by car (code-checked only); the Studio page in a real browser; save persistence for street/mission state (still session RAM); `ds/tests/sigil_rom_e2e.py` not re-run (its menu label was updated to NORTH MEMPHIS). Internal C identifiers (`pg.hollow`, `SC_HOLLOW`, `hollow_bottom`, `hollowPanel`, `hollow_content`/`hollow_set`/`hollow_world` tool ids) keep their old spelling; they are not shown in either game.

### PR #3 record (25 Dec 2026)

PR #3 (https://github.com/notarealgamestudio/Notareal-Game-Studio-Developer-Kit/pull/3) is closed and merged with the old Friendship Bracelets FB-12 title and body, not the North Memphis text. It could not be edited: the PR tool can only open a new PR, no GitHub credential exists in the VM, and a push meant to open a fresh PR landed directly on `main` (`33f00481..76f919e3`), which made GitHub mark #3 merged. `main` and `freebuff/815a23656fe0847716b0b6ac` are both at `76f919e3`, and history was not rewritten. The correct title and body are kept here for reference only.

**Title**

`Memphis Sigil: North Memphis rename, full ten-tab Crypt Studio gear, and the playable story campaign`

**Body**

```text
## North Memphis rename
- "The Hollow" is removed from the game, the 2D Sigil ROM, the editor and the release ROM. The 3D game is North Memphis (ds/engine/northmemphis, Memphis Sigil - North Memphis.nds).
- Real North Memphis districts replace the invented ones: Smokey City, Frayser, Raleigh, Hyde Park. Same coordinates, exits and pickups.
- The story uses real Memphis phonk lore (the 2017 4chan /x/ prologue, Juicy J, DJ Paul, Crunchy Black, Tommy Wright III, Street Smart Records, Evil Pimp and others) told factually. The ending debunks the curse legend. D-Ray, the crews and the relics are original fiction.
- 2D Sigil ROM menu and career screen show NORTH MEMPHIS; editor, tools and knowledge updated.

## Full Crypt Studio gear in the 3D game
The Crypt Studio in Smokey City had only SEQ, 808 and FILES. It now has all ten tabs of the 2D Sigil studio:
SEQ (16TH/12TRP grid, 36 grooves, ROLL, swing), PAD (4 kits), 808 (13-note roll, 8 bass voices, decay), MEL (25-note roll, 12 presets, cowbell lock), SNG (16-slot chain), MIX (LEVEL/DIRT/ECHO bars, mute, solo, GRIT), FIL (8 .msig slots on SD), TPE (5 tape modes, SPEED 100/85/75), KEY (Crypt Keys, bass, Bone Sampler, piano, live record into melody or bass) and VOC (two mic takes, IMA-ADPCM, 6 s cap, reverse, pitch, trim, SD TAKE_1/2.voc, channel 10).

## Playable story campaign
- Story cards: the 3-page prologue "THE EIGHTH PRESSING", chapter scenes in each district, clear cards, and the 3-page ending "EIGHT TAPES. THE CURSE WAS A LIE."
- Waypoints: gold pillar in the world, marker on the map, distance in the objective line.
- Travel fixes: road exit ids, Orange Mound and Crump bus stops, Crump respawn.
- Full campaign re-run in headless DeSmuME from boot to ending: CAMPAIGN OK in 451.9 s (4 chapters, 4 kills x 4 districts, 6 relics, 8 tapes).
- Every game opens on the NOTAREAL mark.

## Also in this branch
- Memphis Sigil MS-5 P3: WAV renderer and editor parity, melody sustain fix, MIX mute/solo.
- Friendship Bracelets FB-12: frame rate, faces and people, hyperpop music.
- Legend of Stevie WP-7.164: DS look hardware, low-poly hero, L+R counter overlay.
- AGENTS.md rule: every game opens on the NOTAREAL logo.

## Checks
- BlocksDS make passes; both ROMs built; North Memphis ROM has no "hollow" string.
- Headless DeSmuME with touch and keypad: walked to the studio, opened it, exercised all ten tabs, returned OUT to the street. Screens in ds/artifacts/memphis_sigil/screens/north_studio_*.png.
- Tests: test_ai_knowledge.js 17/0, gen_taskboard.js --check OK, test_sigil.js 103/0, test_sixthseal.js 38/0, test_friendship.js 82/0, host C tests test_keys_c.c, test_gear_c.c, test_voc_c.c pass.

## Not verified
- Real DS / RG DS Plus / DraStic hardware, the microphone on a real device, sound by ear (volume 0), SD TAKE_*.voc files on a real card, other road ends by car (code-checked only), save persistence for street and mission state (session RAM).
```

### Street and mission progress saved (25 Dec 2026)

Owner: "save mission progress and brainstorm follow-ups". Until now the street layer was session RAM only, and the North Memphis boot loop (`for (;;) world_run(sub, C_JOE);`) never loaded a save.

- **Save block.** 24 bytes at the end of `SaveData` (`caw.c`; `STREET_SAVE_BYTES` in `street.h`): pickup taken bits (PKDEF index, 32 bits), spot in quarter metres (two s16), HP, ammo (3), guns owned, current gun, tapes, relics, equipped relic + 1 (0 none), story complete, chapter, step, chapter kills, prologue done, district, one zero byte. `SaveData` is 480 bytes (was 456); `SV_CACHE` in `save.c` is 480 and still fits a 512-byte chip record.
- **Old saves.** `save_slot_read` accepts a shorter record and zero-fills the tail: a 456-byte save loads as before and starts the street fresh (HP byte 0 = no block).
- **Boot / resume.** `main.c` loads slot 1 before every `world_run`; QUIT TO TITLE in the pause menu saves, leaves the world and the loop reloads it. `world_run` resumes in the saved district (`street_resume_district`) and at the saved spot and heading (`street_resume_place`). An open story card is never restored: a save in MS_SCENE returns at the story spot.
- **Autosave (`game_save()`).** pickup, kill, relic equip/unequip, WASTED respawn, story card close, chapter step changes, foot exit/bus travel, car road travel; SAVE GAME in the pause menu stays.
- **Not saved:** gang members' positions/HP/alive state (each district's four members respawn on load), heat, kill/shot/wasted counters, car position, the open card page.
- **Seen in headless DeSmuME** (`/tmp/save_test.py`, `/tmp/save_old_test.py`; ROM `ds/artifacts/memphis_sigil/north_memphis.nds` 1,913,456 B md5 `baff25fac3d6685b247051384bc72dee`): tape 0 pickup autosaved (record 480 B); a poked mid-mission state (hp 63, max HP 125, Obsidian Signet equipped, pistol ammo 7, step KILL, kills 2) survived SAVE GAME -> QUIT TO TITLE -> reload at the saved spot in Smokey City, with the prologue not replayed and the tape not paid twice; a 456-byte old save (name OLDSAVE, cash 999) loaded with cash and name kept and a fresh street. `SAVE TEST OK`, `OLD SAVE TEST OK`. Campaign re-run on the same ROM: `CAMPAIGN OK in 443.3 s` (done 1, ch 3, step 4, relic 0x3f, tape 0xff, wasted 3, money 4834).
- **Not verified:** backup chip or SD persistence across power-off on real hardware (headless DeSmuME has no chip: `svt` -2), the 512-byte chip (type 1) RLE fit with a full block, car-position resume, mid-chapter gang bodies.

**Follow-up ideas (brainstorm, not built):**

- Save the four gang members' alive/HP/dead timers so a reload cannot refill bodies already dropped in the current chapter.
- A three-slot LOAD/GAME screen in the game (pause menu, and at boot when slot 1 is empty) with name, day, cash, chapter and tapes.
- A SAVED / SAVED THIS RUN ONLY toast on autosave and a last-save marker on the pause screen.
- Save the open story card (scene, chapter, page) so a save on a clear card resumes on it.
- Save the Crypt Studio project (.msig) and vocal take with the street save.
- Persist heat, kill/wasted stats and the car position.
- A second arc / NG+ after STORY COMPLETE (add a version byte or grow the block to 32 bytes).
- Bring back the 2D Sigil boot menu flow (slot picker, EXPLORE AS, story career) now that saves load, or remove that dead ICW menu code.
- Check chip and SD saves across power-off on the RG DS Plus (DraStic and RetroArch).


### Crew, car and in-game save screen (25 Dec 2026)

Owner: "save gang and car state, add in game save screen".

- **Save block, 44 bytes.** `SaveData` 480 -> 500 B (`SV_CACHE` 500, the largest record that fits a 512-byte chip block with its 12-byte header; `sv_size_check` in `caw.c` pins the size). Bytes 0-23 are unchanged. Bytes 24-39: the crew of the saved district, 4 bytes a member - HP (0..95) | 0x80 alive, dead timer / 8, x and z in half metres (s8). Byte 40 = 1 when these bytes and the car are present. Bytes 41-43: car x, z (s8 half metres) and heading / 2, written by `world_car_save` (`world.c`).
- **Restore.** `street_load_state` queues the crew; `street_restore_gang()` puts it over the fresh spawn in `world_run` after `street_enter_district` (only for the saved district). `world_car_load` queues the car spot; `world_run` applies it after `car_park` when the resumed district matches. `leader`/`maxhp` of the crew and the car speed are not stored (speed 0 on load).
- **Old saves.** A 456-byte save (no block) and a 480-byte save (24-byte block, byte 40 = 0) load as before: street bytes kept, crew fresh, car parked at the road spot.
- **In-game save screen.** Pause menu: RESUME / SAVE GAME / LOAD GAME / QUIT TO TITLE. SAVE GAME and LOAD GAME open a three-slot screen (slot name, day, cash, chapter or STORY COMPLETE, tapes found; the slot in play is marked (NOW)). A saves (slot in play: immediate; another occupied slot: press A again to overwrite) or loads; X erases (press X again; erasing the slot in play leaves the world and starts fresh); B goes back; touch works. Helpers: `caw_slot_info`, `caw_save_slot`, `caw_active_slot` (`caw.c`), `street_block_info` (`street.c`). LOAD GAME leaves the world; the boot loop is `for (;;) { caw_load_slot(caw_active_slot()); world_run(sub, C_JOE); }`, so it reloads the slot just loaded. Slot 1 is still the boot slot: a save into slot 2 or 3 stays active for QUIT TO TITLE and autosaves in that run, but a fresh power-on boots slot 1 again.
- **Seen in headless DeSmuME** (`/tmp/save_test3.py`, `/tmp/old480_test.py`, `/tmp/save_old_test.py`; ROM `ds/artifacts/memphis_sigil/north_memphis.nds` 1,917,552 B md5 `479de8763713244537ffbd7bcf095679`): save screen saved slot 1 (500 B, crew + ext marker + car bytes) and slot 2, armed an overwrite on the other occupied slot with the first A, overwrote it with the second A; LOAD GAME refused the empty slot 3 (SLOT IS EMPTY) and loaded slot 2: cash 4321, HP 77, saved spot, dead crew member alive 0 at (-6.5, 22.5) with its timer continuing (dead_t 751), hurt members hp 33 and 40 at the saved spots (not the poked ones), car at (-14.5, 9.5) facing 94 and stopped, slot 2 active, no prologue; QUIT TO TITLE saved and reloaded slot 2 with the crew and car. Old 480-byte save (24-byte block) kept HP 77, pistol 11, tapes 0x03, chapter 1 and the spot, with fresh crew and the car parked at (0, 10, 180); old 456-byte save unchanged. ``CAMPAIGN OK in 436.0 s` (done 1, ch 3, step 4, relic 0x3f, tape 0xff, wasted 3, money 4834, hp 44)`. Screens: `ds/artifacts/memphis_sigil/screens/north_save_*.png`, `north_load_*.png`.
- **Checks:** BlocksDS `make` exit 0; `node ds/tools/build_north_memphis.js`; 0 `hollow` strings in the ROM; editor and launcher rebuilt; `test_ai_knowledge.js` 17/0; `test_build_stamp.js` 14/0; `gen_taskboard.js --check` OK.
- **Not verified:** backup chip or SD persistence across power-off on real hardware (headless DeSmuME has no chip: `svt` -2); the 512-byte chip (type 1) RLE fit with a 500-byte record; touch input on the slot screen and the X-twice erase; the screen on real hardware; the boot slot staying slot 1 when another slot was saved last.

### North Memphis soundtrack and street radio (26 Dec 2026)

Owner: the 3D ROM played ICW's music and was an ICW reskin; it now has its own soundtrack from the Crypt Studio kit and plays the player's own track as the street radio.

- **Soundtrack (`source/phonk.c`):** five 16-step phonk tracks built from the same rendered bank as the Crypt Studio (`studio_boot`, `studio_drum`, `studio_key`, `studio_note_hz`, `studio_kit_snd` in `studio.c`): 0 NORTH MEMPHIS (86 BPM, title), 1 SMOKEY CITY (78), 2 FRAYSER (84, cassette kit), 3 RALEIGH (94), 4 HYDE PARK (70). 808 kick/snare/hat/rim/cowbell from the kit, 808 bass on row 7 with per-track decay, Crypt Keys melody on channel 9. `bgm_start`, `bgm_stop`, `bgm_now`, `phonk_tick` (from `sfx_tick`), `phonk_radio`, `phonk_radio_on`; `town_data.h` district bgm 1..4; `theme.c` ICW bgm removed.
- **Street radio:** pause menu RESUME / SAVE GAME / LOAD GAME / RADIO: MY TRACK ON|OFF / QUIT TO TITLE. ON starts the studio sequencer on the player's project `P` (`studio_radio_start/stop/tick`, `studio_track_name`), OFF returns the district phonk track. The Crypt Studio door handler turns the radio on after `studio_run`.
- **ICW removal:** `main.c` boots the NOTAREAL logo, the title card and the world loop only; `world.c` handles K_STUDIO/K_LOCKED doors only; `player_look()` replaces `cast_look`; `cast.c` and the other old ICW modules are not linked. ROM 1,917,552 -> 489,072 B, md5 `d3704d910e7db20d6b07545cdb2d3047`.
- **Seen in headless DeSmuME** (`/tmp/music_test.py` MUSIC TEST OK, `/tmp/radio_auto_test.py` RADIO AUTO TEST OK, `/tmp/save_test3.py` SAVE2 TEST OK): phonk track 1 on boot, radio toggle on/off with sample commands sent to the ARM7, radio auto-on after leaving the Crypt Studio, save screen working. Screens `ds/artifacts/memphis_sigil/screens/north_music_*.png`, `north_pause_radio_*.png`, `north_radio_*.png`.
- **Not verified:** sound by ear (volume 0), real hardware/DraStic, tracks 2..4 in their districts, SD save files `/memphis_save*.bin`.

### North Memphis phonk upgrade and 26 December pack (26 Dec 2026, later session)

Owner: Memphis Sigil is supposed to have 90s Memphis phonk music; Friendship Bracelets hyperpop / lo-fi bedroom pop; the FB touch controls still changed the audio.

- **`phonk.c` rewrite:** the 808 bass was silent in the first pass (row 7 velocities zero); now active with per-track decay. Each track is a 32-step super-bar (16-step A bar + 16-step B answer, `bn2`/`mel2`, `sizeof(Phonk)` 204, `SONGS` 0x3fc), with 808 kick/snare/hats/rim/cowbell hooks and a Crypt Keys melody on eerie voices (MINOR PIANO, HAUNTED ORGAN, DETUNED BELLS, VINYL KEYS, CHAPEL CHOIR; HYDE PARK uses bells). Tape hiss bed rendered at boot (2048 B, channel 15, volume 22) plays under all phonk tracks and stops in `song_stop` (now stops channels 0..15). Tracks: NORTH MEMPHIS 86 BPM (title), SMOKEY CITY 78, FRAYSER 84, RALEIGH 94, HYDE PARK 70. Radio unchanged.
- **Seen:** `/tmp/music_test.py` MUSIC TEST OK, `/tmp/radio_auto_test.py` RADIO AUTO TEST OK, `/tmp/phonk_check.py` PHONK CHECK OK (hiss rms 6.95 peak 33, SAMPLE ch 7 808 bass present, hiss on ch 15 at restart, all 5 tracks send kick/snare/hats/bass/melody).
- **Delivered:** `ds/artifacts/memphis_sigil/north_memphis.nds` 489,072 B md5 `abbf03be72b7354377e4618e68d66e1f`, copies in `downloads/ROMs_2026-12-12/roms/NDS/` and the new pack `downloads/Notareal_ROMs_all_updated_2026-12-26.zip` (9,929,883 B, md5 `56aa6edcf581be0ed8bc4f228a19e11b`).
- **Not verified:** sound by ear (volume 0), real hardware/DraStic, mix balance of hiss and 808 bass against SFX.

### North Memphis frame-rate pass (26 Dec 2026, later session, MS-8)

Owner: "try to improve frame rate while maintaining cool graphic effects".

- **Baseline (headless DeSmuME, game frames per 120 emulated):** street idle 96 (48/60), walk 96, run 96, rain 96.
- **Changes:** `world.c` caches the static phone base (header, roads, building blocks and names, exits, bottom bar) in `phone_base[256*192]` once per district and restores it before each live HUD pass; parked-car blip drawn live for ground 4; phone redraw every 16 frames instead of 8 (plus `redraw` flag); `draw_rain` precomputes 40 wx/wz and uses integer phase instead of 40 `sinf`/`cosf`/`fmodf` per frame; `ui_flip` uses 32-bit `dmaCopyWords`, new `ui_flip_rows`; `street.c` waypoint blink half-period 32 frames.
- **Measured:** idle 113/120 (56.5/60) twice, walk 113, run 113, rain 113 on the banner-patched artifact. Screens viewed: walk, run, rain (map, labels, player blip, clock advancing, rain streaks).
- **Delivered:** `ds/artifacts/memphis_sigil/north_memphis.nds` 489,072 B md5 `8feb6ca29aa121bf5c1323620060bc85`, copies in `downloads/ROMs_2026-12-12/roms/NDS/` and `downloads/Notareal_ROMs_all_updated_2026-12-26b.zip` (9,961,138 B, md5 `0e24e19da8cdcd7f30be8ab72032d5e8`).
- **Not verified:** real RG DS Plus / DraStic hardware frame rate, sound by ear, other districts, talk/pause/satchel screens under the cached phone.

### North Memphis phonk sound pass (28 Dec 2026, MS-9)

Owner: "continue on development and we're going to have to do better than that music wise to stay true to the Memphis phonk sound".

- **Pattern bank `source/phonk_bank.h`:** 6 drum patterns (INTRO, HOOK, HOOK2, VERSE, BREAK, FILL) over rows kick, snare, clap, closed hat, open hat, cowbell stab, rim; half-time snare + clap on step 8 of each 16 and no snare on the half-time 4/12; hat roll flags (1 = one extra 8th, 2 = triplet, 3 = 32nds, 4 = five extra). 5 808 bass lines (A minor semitones above A1, notes 0..7) with slide flags; 4 pitched 808 cowbell hooks (semitones above C4, A minor / C major white keys); 4 Crypt Keys pad lines (A3-C4-G3, fifths, bells, low) on voices 1 HAUNTED ORGAN, 6 CHAPEL CHOIR, 4 DETUNED BELLS, 9 VINYL KEYS. 5 songs of 8 two-bar blocks (16 bars): NORTH MEMPHIS 148 BPM (title/fallback), SMOKEY CITY 150, FRAYSER 144 transpose +3, RALEIGH 156 transpose -2, HYDE PARK 138 transpose -4, each with swing and pad level.
- **Soundtrack `source/phonk.c`:** `pboot()` calls `studio_boot()`, builds the bank and renders the 808 bank through a fixed phonk tape pass (drive 21/16, soft-clip knee at 98, warm roll-off, 12-bit grit) into `pwav[80000]`, plus a 2048-byte hiss loop. Channels: 0 kick, 1 snare, 2 clap, 3 closed hat, 4 open hat, 5 cowbell stab, 6 rim (all sampled from `pwav`, pans 64/64/78/42/88/100/30), 7 808 bass (pan 64, slide glides via `snd_pitch` 5 frames from the previous note pitch when the step is flagged and the last note was < 44 frames ago), 8 Crypt Keys pad (looped, stopped after 44 frames, level = song padvol 40..52), 9 pitched 808 cowbell hook (vol 112, pan 74, floored at 220 Hz), 10 cowbell echo (4 and 8 frames later, vol 52 / 34, pan 46 / 92), 15 tape hiss (vol 22). Fire order per step: drums, rolls, bass, cowbell, pad. Arrangement: intro, hook, hook answer, verse, hook, hook answer, break, fill. API unchanged (`bgm_start`, `bgm_stop`, `bgm_now`, `phonk_tick`, `phonk_radio`, `phonk_radio_on`).
- **Crypt Studio `source/studio.c`:** 808 slide for sample bass: `fire()` row 7 with `P.bassv >= 8` plays the note at the previous pitch when `bass_idle < 44` frames and the pitch changed, then `seq_frame()` moves the pitch to the new note over 5 frames with `snd_pitch(7, ...)`; reset in `transport()`. `default_project()` is now MEMPHIS PHONK: 150 BPM, swing 2, master 112, chain 0,1,0,1, bassnote 33, `bassv = 0xFF` (808 sample), `tape = 2` (WORN) via `tape_apply(2)`, `grit_mode = 1`, `mel_cb = 1`, `bass_decay = 2`; melody layer = cowbell hook (A: 12, 19, 17, 16, 12, 14; B: 12, 19, 21, 19, 17, 16, 12); kick, snare + clap on step 8, muffled 16th hats (`88,32,54,...`) with open hat on 14, rim on 11; 808 bass on steps 0/6/10/14 (A, 0/0/3/0) and 0/4/7/10/12/14 (B, 0/0/3/5/3/0) with slides; patterns C-E M01 grooves. The street radio therefore plays phonk out of the box.
- **Host test `ds/tests/test_phonk_c.c`:** `gcc -O2 -Wall -Wextra -o /tmp/test_phonk ds/tests/test_phonk_c.c && /tmp/test_phonk` -> PHONK BANK TEST OK: 5 songs, 6 drum / 5 bass / 4 cowbell / 4 pad patterns.
- **Emulator probes:** `ds/tests/north_phonk_probe.py ROM frames "shots" screensdir` (mailbox ring + phonk globals; symbol addresses from `build/nr_northmemphis.elf`), `ds/tests/north_radio_probe.py`, `ds/tests/north_radio_toggle.py` (dismiss the 3 opening story cards with A, START, tap (128, 124) = RADIO: MY TRACK, B). Headless DeSmuME needs `LD_LIBRARY_PATH` with glib/GL/X11 (extracted debs in the 28 Dec session).
- **Seen:** full 16-bar cycle of SMOKEY CITY (blocks 0..7 and wrap): kick 69, snare 20, clap 15, closed hat 339, open hat 22, cowbell stab 34, rim 37, 808 bass 89 (22049/26183/29347/32986 Hz), pad 36, cowbell hook 101 (37073..88195 Hz), echo 199, hiss 1; 200 ch 7 `MB_TIMER` slide commands in 38 runs of 5 (36 monotone). Radio ON: studio MEMPHIS PHONK track (kick 28, snare 7, clap 7, closed hat 103, open hat 7, rim 7, 808 bass 28, cowbell melody 41, echo/dirt sends, 84 ch 7 slide timer commands in 700 frames); OFF: track 1 block phonk returns with cowbell stabs, pad, echo and slides.
- **Not verified:** sound by ear, tracks 2..4 in their districts, radio auto-on after the studio door, studio UI with the new starter, real hardware.

### North Memphis 3D world phonk pass (28 Dec 2026, MS-10)

Owner: "the background music in the 3D world also needs an authentic Memphis phonk soundtrack".

- **Pattern bank `source/phonk_bank.h`:** 8 drum patterns (INTRO, HOOK, HOOK2, VERSE, BREAK, FILL, SPARSE breakdown with kick+rim only and no backbeat snare, BUILD with ghost snares and a hat roll run), 7 808 bass lines (+ SLIDE, STOMP), 8 pitched 808 cowbell hooks (+ SMOKE, FRAY, RALEIGH, HYDE), 8 Crypt Keys hooks with per-hook voice, level and hold (PAD fog pad, PIANO_A/B minor piano, BELLS_A/B detuned bells, ORGAN, VINYL keys, CHOIR pad). Ghost snares in HOOK/HOOK2/VERSE. Songs are 16 blocks of 2 bars (32 bars): NORTH MEMPHIS 148 BPM swing 2 trans 0 snr -2; SMOKEY CITY 150/2/+3/-3; FRAYSER 146/3/-2/-1; RALEIGH 156/1/+5/-4; HYDE PARK 138/4/-4/-2 - five different minor keys, each with its own cowbell, piano/bell and arrangement (intro, hook A, verse, hook B, break, build, fill).
- **Soundtrack `source/phonk.c`:** `pboot()` also renders tape-coloured copies of the 20 Crypt Keys cycles (`pkey[20][128]`: drive 19/16, soft knee 86, roll-off 226/256, 12-bit grit, two passes). Channel 8 plays the keys hook (looped cycle at `studio_note_hz(48 + note + trans)`, level from the hook, stopped after its hold); the snare is pitched down by the song `snr` through `sy_rate`; mix trims `ROWMUL` 55/58/52/48/50/54/52, bass 58, cowbell 64, echoes 28/18, hiss 22, keys 31..44. Channels 11-14 stay free for sfx.
- **Host render/mix check `ds/tests/phonk_render.c` + `phonk_host_shim.h`:** `gcc -O2 -Wall -Wextra -I ds/tests -DPHONK_HOST -o /tmp/phonk_render ds/tests/phonk_render.c -lm`; `/tmp/phonk_render <song 0..4> [frames] <out.wav>` compiles the real engine source against a 16-channel software mixer, writes a stereo 22050 Hz WAV and prints peak/RMS/clip plus per-channel counts. SMOKEY CITY loop: peak 1.43, 0.06% clipped, RMS about -12.7 dBFS, keys hook 179 triggers.
- **Audio previews:** `ds/artifacts/memphis_sigil/audio/00_title_north_memphis.mp3` .. `04_hyde_park.mp3`, 64 kbps mono, one full 32-bar loop each.
- **Seen in headless DeSmuME (`north_phonk_probe.py` 3800 frames, story cards dismissed with A):** track 1 SMOKEY CITY, blocks 0..15 and wrap; kick 110, snare 50 (18516 Hz), clap 26, closed hat 540, open hat 38, stab 48, rim 56, 808 bass 162 (4 pitches), keys hook 177 (looped, 14 pitches 29817..106057 Hz, 131 ch 8 stops), cowbell 157, echo 304, hiss 1, 395 ch 7 slide timers in 77 runs (76 monotone). Radio toggle still OK: ON -> studio MEMPHIS PHONK, OFF -> block phonk.
- **District playthrough (`ds/tests/north_phonk_districts.py`, 28 Dec follow-up):** fresh boot in SMOKEY CITY; walked the real exits with closed-loop steering and took them with A. East exit -> FRAYSER (district 1): `on=1 track=2 song='FRAYSER'` at `(0,24)`, window blocks 0..4, snare 20790 Hz, bass 19645/23338/26183/29347 Hz, keys hook 49 (looped), cowbell 36, echo 69, 90 slide timers. Bus stop -> RALEIGH (district 2): `on=1 track=3 song='RALEIGH'` at `(0,30)`, blocks 0..4, snare 17492 Hz, bass 29347/34983/39244/44097 Hz, keys hook 62, cowbell 59, echo 105, 135 slide timers. West exit on a fresh boot -> HYDE PARK (district 3): `on=1 track=4 song='HYDE PARK'` at `(0,-24)`, blocks 0..4, snare 19645 Hz, bass 17492/20790/23338/26183 Hz, keys hook 39, cowbell 29, echo 58, 85 slide timers. All music channels fired and the track stayed on each song after the 900-frame window.
- **Not verified:** sound by ear (previews for the owner), real hardware/DraStic.

### Phonk Producer Toolkit pass (30 Dec 2026, MS-29)

Owner: "Maybe this will help you get the music production part of the game lined up a little better. https://github.com/GareBear99/Phonk_Producer_Toolkit". Full notes in `docs/plan/NORTH_MEMPHIS_PHONK_TOOLKIT.md`. The pack is free for music production but not for resale or redistribution, so no audio, MIDI or template file from it is copied: only its note lists, 132 BPM F minor template arrangement and measured sound shapes.

- **PHONK RISER sound 12 (`synth.h`):** `SY_N` 13, `S_RISER` 19845 samples (0.9 s = 8 steps at 132 BPM), low-passed noise opening 16/256 -> 143/256 plus a 110 -> 870 Hz sine sweep, squared swell and 180-sample release. Sounds 0..11 keep their bytes; `wav[100000]` holds 13 sounds, `phonk.c` borrows only the first 12 (`i < S_RISER`). PAD SND-/SND+ includes RISER. Limit: the 2D `ds/engine/sigil` ROM has 12 sounds; its `after_load()` now clamps unknown row sounds to 0 (so sound 12 and 0x80 sample rows play as the 808 kick) and the 2D ROM was rebuilt (350,832 B, md5 `4a819fbc31aefdce93f4ecb479e980ea`).
- **`phonk_house.h` (new):** `phk_build` = `PHONK HOUSE 132` (.msig v4): 132 BPM, F minor root F1 (MIDI 29), master 112, WARM tape, LONG 808 decay, rows 808 kick / clap / snare / closed hat / open hat / cowbell / PHONK RISER / 808 bass, chain length 8 `A A B C C D C E` (Intro, Drums, Bass, Cowbell Lead, Drop, Variation, Drop, Outro), kick on every beat, clap on 2 and 4, 1/8 hats + open hat at step 14, bass `F F F C` in B/C/E and `F G Ab F` in D, riser at step 8 of B/D/E, cowbell hooks `F F G Ab` (C), `F G Ab C` (D), `F Ab G F` (E) on the melody layer with C phrygian lock (`mel_cb = 2`), 24 melody notes total. Helpers `phk_apply_hook`, `phk_apply_bass`, `phk_vinyl_render` (4096-sample 22.05 kHz int8 loop with crackle pops and dust ticks).
- **Studio controls (`studio.c`):** SNG `PHONK 132` button loads the template (`phonk_house_load`: stops transport, sets vinyl on, C phrygian lock, LONG decay, pattern A, WARM tape); MEL `HOOK F F G Ab` button cycles the three hooks into the edited pattern; 808 `808 F F F C` / `808 F G Ab F` buttons write the grooves into row 7; MIX `VINYL ON/OFF` toggles the looping channel 15 bed live and the MASTER slider (y 162..174, previously missing although MIX was documented as nine levels) drags `P.master`, calls `snd_master()` and saves it in the `.msig` master byte; TPE labels the WARM mode as tape saturation + soft clip on the drum and 808 rows (keys, vocal takes and the vinyl loop bypass the tape pass); the master level and 8-bit output ceiling handle the mix. The vinyl loop starts with `transport(1)` (studio and street radio) and channel 15 is killed by STOP, leaving the studio and the radio hand-off; the radio applies `P.master` when it starts (only once, not twice on the world hand-off) and restores master 127 when it stops; block songs keep their own hiss. Live switches (`vinyl_on`, `hook_sel`, cowbell lock, 808 decay, ROLL, mute/solo) are not in `.msig` v4 and reset on NEW TRACK / template load.
- **Kit and editor (`nrsigil.js`, `editor_sigil.js`, `nrrecipes.js`):** 13th sound and `S.render(12)` (FNV parity 4260245598), `S.vinyl()` (FNV parity 9004732), `S.HOOKS`, `S.GROOVES`, `S.applyHook`, `S.applyBassGroove`, `S.phonkHouse()`, `S.starter('phonk-house')` (packed bytes parity 2350219129 with C), `renderWav` riser rows and `vinyl` option, `sanitize` clamps synth rows to 0..12. Editor: `Phonk House 132` starter (sets PHR lock, LONG decay and vinyl on), VINYL gear toggle, hook and 808 groove buttons, `sigilResetLive()` resets the live switches on opening a `.msig` or loading a starter, `sigil:phonk-house` ingredient and `r_sigil_phonk_house` recipe. Hooks 1-2 are 8th-note 16-step patterns; hook 3 (`F Ab G F`) has syncopated 16th pickups on steps 5 and 15.
- **Checks:** `test_phonk_house.c` 35 passed 0 failed; `test_sigil.js` 129 passed 0 failed; `test_recipes.js` 31 pass 0 fail; `test_docs.js` 86 checks; `test_tasks.js` 36 passed; `test_knowledge.js` 41 pass; `gen_taskboard.js --check` up to date; ROM 511,600 B md5 `c78f4832ca6bee82c6602780aca3e956`; `north_replan_probe.py` -> MS-29 OK (71 PASS, 0 FAIL) including section 9 (see `docs/SESSION_LOG.md` MS-29 for output); screens `ms29_sng.png`, `ms29_mix.png` viewed.
- **Not verified:** sound by ear (headless emulator volume 0, no hardware); the DS has no look-ahead limiter, so the pack's master chain is tape saturation + soft clip on the drum/bass rows + master level + 8-bit output ceiling (keys, vocal takes and the vinyl loop bypass the tape pass; WAV export peak-normalises to 30000).
