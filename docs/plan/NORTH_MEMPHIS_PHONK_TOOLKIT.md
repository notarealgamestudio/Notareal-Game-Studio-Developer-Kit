# North Memphis music: the Phonk Producer Toolkit pass (MS-29)

Owner: "Maybe this will help you get the music production part of the game lined up a little better. https://github.com/GareBear99/Phonk_Producer_Toolkit"

Source: `https://github.com/GareBear99/Phonk_Producer_Toolkit` (a free phonk production pack: MIDI files, one-shot drum/FX WAVs, a 132 BPM F minor template and demo tracks). The pack is free for music production but not for resale or redistribution of its audio, so **no WAV, MIDI or template file from the pack is copied into this repository**. MS-29 uses only its note lists, arrangement facts and measured sound shapes; every sound the DS plays is this engine's own integer synth (`synth.h`, `synth.c`-free header voices, Crypt Keys, `phonk_house.h`).

## What the pack contains (measured from the download)

| Item | Pack fact | Used in MS-29 as |
|---|---|---|
| Template | 132 BPM, F minor, 4/4, 8 bars | `PHONK HOUSE 132` project in `phonk_house.h` / `S.phonkHouse()` |
| Tracks | Kick, Clap/Snare, Hi-Hats, 808 Bass, Cowbell Lead, FX, Texture | rows 0-7: 808 kick, clap, snare, closed hat, open hat, cowbell, riser, 808 bass; vinyl texture on DS channel 15 |
| Drums | Kick 4-on-the-floor, clap on beats 2 and 4, 1/8 hat pattern | kick steps 0/4/8/12, clap steps 4/12, closed hats on even steps, open hat at step 14 |
| Cowbell melodies | `F F G Ab`, `F G Ab C`, `F Ab G F` (MIDI JSON note lists) | `PHK_HOOK_NOTE[3]` / `S.HOOKS` on the melody layer (cowbell lock 2 = C phrygian = F minor set) |
| Bass grooves | `F F F C`, `F G Ab F` (MIDI JSON note lists) | `PHK_BASS_NOTE[2]` / `S.GROOVES` as 808 notes 0/0/0/7 and 0/2/3/0 on steps 0/4/8/12 |
| Song sections | Intro, Drums, Bass, Cowbell Lead, Drop, Variation, Drop, Outro | chain `A A B C C D C E` (8 bars, ~14.5 s at 132 BPM) |
| Master chain | Saturation -> Soft Clipper -> Limiter | WARM tape drive + soft-clip knee (`tape_apply`), master level (`P.master`, MIX slider), 8-bit hardware output; WAV export peak-normalises to 30000 |
| 808_F.wav | 1.5 s, F1 (~43.6 Hz), harmonics 220/800 Hz, slow decay | existing `S_BASS808` sample bass at root F1 (`P.bassnote = 29`, 808 LONG decay) |
| Cowbell_F.wav | 0.30 s, partials ~350/995/1745/3145 Hz | existing `S_COWBELL` partial pair 540/800 Hz, played pitched on melody channel 9 |
| HouseKick_1.wav | 0.60 s, ~110 Hz sweep | existing `S_KICK808` |
| Clap_1.wav | 0.35 s | existing `S_CLAP` |
| PhonkRiser.wav | 2.0 s rising noise, zero-crossing rate ~1.4k -> 19k/s, RMS -27 dB rising | new `S_RISER` (sound 12): 0.9 s (19845 samples = 8 steps at 132 BPM) noise + 110 -> 870 Hz tone sweep, low-pass opening, squared swell, soft release |
| VinylNoise.wav | 4.0 s, ~-20 dB broadband crackle, zcr ~22k/s | `phk_vinyl_render` / `S.vinyl()`: 4096-sample (0.186 s) 22.05 kHz int8 loop of dark hiss with sparse crackle pops and dust ticks, channel 15 at volume 28 |
| GamePhonk demo | 60 s, ~133 BPM, steady RMS | confirms the 132 BPM straight-grid target |

## What changed in the game

### 1. `S_RISER`, the 13th studio sound (`ds/engine/northmemphis/source/synth.h`)

- `SY_N` goes from 12 to 13; `S_RISER = 12`, `"PHONK RISER"` / `"RISER"`, length 19845 samples (0.9 s at 22.05 kHz).
- `sy_render(S_RISER)`: low-passed noise (cutoff opens 16/256 -> 143/256) plus a sine sweep 110 -> 870 Hz, amplitude swell `(i/n)^2`, 180-sample release. Deterministic integer math, mirrored in `nrsigil.js` (`S.render(12)`, FNV parity `4260245598`, see `test_phonk_house.c`).
- Sounds 0..11 are untouched: `wav[100000]` now holds all 13 tape-coloured sounds; the block soundtrack bank (`phonk.c`, `pwav[80000]`) still renders only the first 12 (`for i < S_RISER`).
- `S.SOUNDS` has 13 entries; PAD SND-/SND+ cycles 0..12 plus recorded street samples. The standalone 2D `ds/engine/sigil` ROM is not rebuilt and still knows 12: a `.msig` row using sound 12 plays as the 808 kick there (same documented limit as the MS-28 sample rows).

### 2. `phonk_house.h` (new, host-testable)

- `phk_build(Proj *)`: the `PHONK HOUSE 132` template (MSIG v4, 1700 bytes): 132 BPM, swing 0, master 112, 5 patterns, chain length 8 `0,0,1,2,2,3,2,4`, song mode 1, bass root 29 (F1), WARM tape, `bassv = 0xFF`, `meloct = 4`.
  - Rows: 0 808 kick, 1 clap, 2 snare, 3 closed hat, 4 open hat, 5 cowbell, 6 PHONK RISER, 7 808 bass; volumes 122/108/96/82/86/88/96/118.
  - A = Intro (drums only); B = Bass (A + bass `F F F C`, snare ghost at 15, riser at step 8); C = Cowbell Lead / Drop (B's groove without riser + 16th hat pickups at 3/11, snare ghosts 7/15, hook `F F G Ab`); D = Variation (like C + snare fill 13/14/15, riser at step 8, bass `F G Ab F`, hook `F G Ab C`); E = Outro (softer kick/clap, 1/8 hats, open hat, riser at step 8, softer bass `F F F C`, hook `F Ab G F`).
  - Melody notes 17/19/20/24 at `meloct = 4` sound F5/G5/Ab5/C6; all 24 notes are in the C phrygian set used by `mel_cb = 2`. Hooks are 16-step patterns: hooks 1 and 2 are straight 8th notes; hook 3 (`F Ab G F`) adds syncopated 16th pickups on steps 5 and 15 (the pack's MIDI files only hold the note order).
- `phk_apply_hook(P, pat, hook)` / `phk_apply_bass(P, pat, groove)`: write hook/groove into any pattern (steps 16..31 rest; bass hits on steps 0/4/8/12 with levels 118/108/108/112). A bad pattern or index falls to 0, and the JS helpers `S.applyHook` / `S.applyBassGroove` follow the same rule.
- `phk_vinyl_render(int8_t *)`: the 4096-sample vinyl loop (seed `0xC4A7C10`, low-passed noise + crackle pops ~1/114 samples + dust ticks).
- The chain order is also exposed in JS as `S.PHONK_SECTIONS` (INTRO, DRUMS, BASS, COWBELL LEAD, DROP, VARIATION, DROP, OUTRO) for tests and the editor.

### 3. Studio UI (`ds/engine/northmemphis/source/studio.c`)

- **SNG:** new `PHONK 132` button (196..254, 126..142) calls `phonk_house_load()`: stops transport, `phk_build`, sets live switches `vinyl_on = 1`, `mel_cb = 2` (C phrygian), `bass_decay = 2`, clears mute/solo/roll, selects pattern A, `snd_master(P.master)`, `tape_apply(WARM)`, restarts if it was playing. Hint: "TAP PHONK 132: PHONK HOUSE TEMPLATE".
- **MEL:** bottom row now has `HOOK F F G Ab` (150..252, 171..187) which writes the current hook into the edited pattern and cycles F F G Ab -> F G Ab C -> F Ab G F; the OCT text was shortened to `O4` to make room.
- **808:** two groove buttons at y 160..174: `808 F F F C` and `808 F G Ab F`, writing the groove into the edited pattern's row 7.
- **MIX:** `VINYL ON/OFF` button (194..252, 143..159) toggles the looping vinyl bed on channel 15 live (starts/stops immediately while playing); the missing **MASTER** level slider (bar 34..150, y 162..174) drags `P.master` 0..127, calls `snd_master()`, shows the value and is saved in `.msig` master byte. Hint updated to "DRAG LEVEL/DIRT/ECHO/MST. M=MUTE S=SOLO". Previously the MIX tab was documented as nine levels but had no master control; now it has one.
- **TPE:** WARM description now reads "WARM TAPE - SAT + CLIP (DRUMS)" and the note under the speed buttons reads "WARM = TAPE SAT + SOFT CLIP ON DRUMS" (the tape colour is applied to the 12 rendered drum/bass/FX rows only; keys, vocal takes and the vinyl loop bypass it; master level and the 8-bit output ceiling handle the mix, and there is no look-ahead limiter on the DS hardware).
- **Transport/radio:** `transport(1)` starts the vinyl loop on channel 15 when `vinyl_on`; `transport(0)`, leaving the studio and the radio hand-off stop channels 0..15 (previously 0..14). The studio project (including the template) is what the car radio plays, so the PHONK 132 template plays in the street too. `studio_radio_start()` now applies `snd_master(P.master)` and starts transport only if it is not already playing (world.c calls `phonk_radio(1)` and then `bgm_start()` in the same frame); `studio_radio_stop()` stops transport and restores `snd_master(127)` for the block soundtrack. The block soundtrack (`phonk.c`) keeps its own hiss on channel 15 when the radio is off.
- `default_project()` (NEW TRACK) resets `vinyl_on = 0` and `hook_sel = 0`, like the other live switches. Live switches are not in `.msig` v4 (same as ROLL, cowbell lock, 808 decay, mute/solo).

### 4. Mirror in the kit and editor

- `ds/kit/nrsigil.js`: `S.SOUNDS` 13 entries, `LEN/TUNE`, `S.render(12)` riser, `S.vinyl()` loop, `S.HOOKS`, `S.GROOVES`, `S.applyHook`, `S.applyBassGroove`, `S.PHONK_SECTIONS`, `S.phonkHouse()`, `S.starter('phonk-house')`; `renderWav` handles sound 12 and the `vinyl` option (channel 15 bed at volume 28, scaled by master); `sanitize` clamps synth rows to 0..12 (out-of-range values now clamp to 12, covered by the updated test).
- `ds/editor/editor_sigil.js`: starter button `Phonk House 132` (sets cowbell lock PHR, decay LONG, vinyl on); `VINYL` toggle in the gear row; `Hook: ...` buttons in the melody section; `Phonk toolkit 808 grooves` buttons under the 808 notes; `sigilOpts` passes `vinyl`; `sigilResetLive()` resets the live switches (decay, ROLL, cowbell lock, vinyl, mute/solo) when a `.msig` is opened or a starter is loaded; hint text updated.
- `ds/kit/nrrecipes.js`: ingredient `sigil:phonk-house` (132 BPM, swing 0, origin Phonk Producer Toolkit) and recipe `r_sigil_phonk_house`.
- Packed template, riser and vinyl loop are byte-identical between C and JS: packed `.msig` FNV-1a `2350219129`, riser `4260245598`, vinyl `9004732` (checked in both `test_phonk_house.c` and `test_sigil.js`).

## Master chain and limits

- Pack chain: Saturation -> Soft Clipper -> Limiter. DS: tape WARM/WORN drive and soft-clip knee on the 12 rendered drum/bass/FX sounds (saturation + soft clip; melody keys, live keys, vocal takes and the vinyl loop are not sent through the tape pass), master level (`P.master`, saved) scales the hardware mixer (`MB_MASTER`), 8-bit samples and the 16-channel sum clip at the DAC; the WAV export normalises the peak to 30000/32767 (a brick-wall ceiling, not a look-ahead limiter). No true look-ahead limiter was added to the DS mixer.
- DS limits kept: 5 patterns x 16 steps (grid 16), 3 melody-note pages in the editor / 32-step .msig patterns, 8-bar template loop (14.5 s), riser 0.9 s (half a bar at 132 BPM) instead of the pack's 2.0 s file, vinyl loop 0.186 s on channel 15, no audio or MIDI files from the pack.
- 2D `ds/engine/sigil` ROM: it has 12 sounds and no sample rows. `after_load()` now clamps `P.snd[r]` to `< SY_N` (else 0) so a North Memphis `.msig` or an exported DS ROM with sound 12 or a 0x80 sample row loads and plays as the 808 kick instead of indexing past the 12-entry name/sound tables; the 2D ROM was rebuilt (350,832 B, md5 `4a819fbc31aefdce93f4ecb479e980ea`, ELF text 314,472 / data 452 / bss 1,514,648) and copied to `ds/artifacts/memphis_sigil/memphis_sigil.nds` and `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil.nds`.

## Checks

- `ds/tests/test_phonk_house.c` (new): 35 checks, all pass. Covers template fields and rows, drums (kick 4-floor, clap 2/4, 1/8 hats, open hat), bass grooves in B/C/D/E, riser placement (B/D/E step 8), hooks in C/D/E and the C phrygian/F minor set, hook/bass helpers, `.msig` round-trip and packed hash, riser length/peak/swell/zero-crossing rise/soft ends, vinyl loop determinism/level/pops.
- `ds/tests/test_sigil.js`: 129 passed, 0 failed (was 110): 13 sounds including the C riser hash, `phonk-house` template and packed-byte parity, drums/bass/riser/hooks/sections, helpers (including bad pattern/index clamp parity with C and the hook 3 pickup steps), WAV render with riser/melody and vinyl option, vinyl hash, editor starter/hook/groove/vinyl/live-reset wiring.
- `ds/tests/test_recipes.js`: 31 pass, 0 fail (new ingredient and recipe do not break the set).
- ROM rebuild: 511,600 B, md5 `c78f4832ca6bee82c6602780aca3e956`; ELF text 474,636 / data 828 / bss 1,752,768 (vs the MS-28 build: text -112 B, data same, bss +16 B; the wav buffer grew 80k -> 100k and the 4 KB vinyl loop was added; still ~1.4 MB below `__ewram_end`).
- Headless DeSmuME probe `ds/tests/north_replan_probe.py` -> **MS-29 OK (71 PASS, 0 FAIL)** on the rebuilt ROM. Section 9 output: `PHONK 132` loads `PHONK HOUSE 132`, bpm 132, chainlen 8, song 1, root 29, tape 1, chain `[0,0,1,2,2,3,2,4]`, snd `[0,3,2,4,5,6,12,10]`, vinyl 1, cb 2, decay 2. PLAY: chain positions `[0,1,2,3,4,5,6,7,0]`; sample starts `{0: 33, 1: 16, 2: 11, 3: 65, 4: 8, 6: 3, 7: 24, 9: 40, 15: 1}`, vinyl loops 1, kills `{4: 65}` (kick/clap/snare/hats/open hat, riser 3, 808 24, cowbell lead 40, vinyl ch 15 loop). STOP kills channel 15. MEL HOOK -> `hook_sel 1`, pattern A melody `[17,255,17,255,19,255,20,255]` (F F G Ab). 808 grooves -> hits `[0,4,8,12]`, notes `[0,0,0,7]` then `[0,2,3,0]`. MIX opens with master 112 and vinyl on; VINYL toggles off/on; master slider touch x=59 (gx 60) -> `P.master` 27 and `MB_MASTER` vol 27; touch x=135 (gx 136) -> 112. Screenshots `ms29_sng.png` (chain A A B C C D C E, PHONK 132 button, load toast) and `ms29_mix.png` (rows, VINYL ON, MST bar 112) viewed.
- `ds/tests/north_phonk_probe.py`: updated to read its symbols from the same ELF (duplicate local names `step`, `acc`, `roll_left`, `cur` picked by the phonk cluster near `on` / `playing`) and to capture the mailbox ring from `wr` instead of a stale `rd` copy. Host `phonk_render` (song 1 SMOKEY CITY, 400 steps) still fires all channels after the `for i < S_RISER` bank loop: kick 11, snare 4, clap 2, chat 72, open hat 4, stab 4, rim 6, 808 bass 16 (30 slide timers), keys 17 (182 timers), cowbell 16, echo 29, hiss 1. The headless `north_phonk_probe.py` run on the rebuilt ROM (3700 frames, 83.7 s) printed track 0 then track 1 (SMOKEY CITY), sample starts `{0:48, 1:19, 2:10, 3:233, 4:16, 5:24, 6:26, 7:62, 8:75 looped, 9:63, 10:121}`, 141 slide timers (28/29 runs monotonic), blocks 0..6 plus the 15 -> 0 wrap, EXIT 0; the hiss loop start fell before the counting window.
- The playback ran slower than wall-clock bar time because the studio's sequencer advances once per studio loop and the 3D room draw takes about two DS frames per loop (~34 fps in the emulator); the chain still ran in order through all 8 bars plus the wrap to A. On hardware at 60 fps the 8-bar loop is ~14.5 s.

## Not verified

- Sound by ear: there is no audio output in the headless emulator (volume 0) and no DS hardware here. The riser, vinyl bed, master level change, cowbell hooks and 808 grooves are verified as rendered PCM (peak/RMS/zero-crossings/hashes), `.msig` bytes, mailbox commands and UI state, not by listening.
- Hardware or DraStic playback, the editor page in a real browser, `ds/tests/test_kit.js` (missing `ds/tools/node_modules/pngjs`, pre-existing), `test_world_games.js` (2 pre-existing `nrnorthmemphis.js` plan-table failures, untouched).
