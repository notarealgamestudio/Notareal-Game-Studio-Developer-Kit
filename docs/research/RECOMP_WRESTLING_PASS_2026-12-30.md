# Recomp reference pass for ICW wrestling (2026-12-30)

**Owner request:** deep-dive `RetroPortingToolKit/ndsrecomp`, `nefariousjosiah/WWE-SVR2010-RECOMP` and
`HollywoodAkeem/SVR07-Recomp`, then use what fits to improve ICW wrestling gameplay.

**Work package:** WP-7.215. **Rule followed:** no reference code, game code, data, textures, audio or other game assets
were copied. The three projects are runtimes, recompilation wrappers and PC port layers; their game content belongs to
the original publishers or is not in the repositories. Only behavior ideas, public documentation and measurements were
used, and every implementation below is original to this repo.

## Repositories inspected

Shallow clones were made under `/tmp/icw-refs` for reading only.

| Repo | Revision inspected | Repo licence | What it is |
|---|---|---|---|
| `RetroPortingToolKit/ndsrecomp` | `e7e7053b325549986de8ee5081d8f04c21f18db7` | PolyForm Noncommercial 1.0.0 for project code; bundled parts carry MIT, GPL-3.0-or-later and their own terms | Static ARM-to-C + JIT Nintendo DS runtime and recompilation tooling |
| `nefariousjosiah/WWE-SVR2010-RECOMP` | `e9e8bc622f21cf0232bdbc8b65458a71bea022fc` | GPL-3.0 (other bundled code keeps its own terms) | Native PC wrapper and renderer around re-compiled SmackDown vs. Raw 2010 |
| `HollywoodAkeem/SVR07-Recomp` | `2cd2793d5d235c83f90f109410ad75dad2aee857` | BSD-3-Clause wrapper on the RexGlue runtime; the game remains proprietary | Static recompilation wrapper for SmackDown vs. Raw 2007 on Windows |

## Findings and decisions

### `ndsrecomp`

- The README describes a dual-CPU scheduler, bus, CP15, 2D engines and a vendored 3D device. Whole-machine save states
  are explicitly not implemented because a correct state would need an atomic boundary across both CPUs, scheduler,
  memory, DMA, timers, IRQs, 2D/3D and audio.
- `docs/frame_interpolation.md` is a plan for smoother presentation only: run one real guest frame to the next DS frame
  boundary, sample input/audio/timers normally, never call `scheduler_run_round()` for synthetic frames and never run
  game logic faster than 60 Hz.
- **Taken:** the separation of fixed 60 Hz simulation from presentation. ICW guard, reversal, hit and coach timing stay
  in guest frames; hints may redraw every 4 frames, but the match simulation is never stepped faster to make a prompt
  easier to see. Reversal and guard are counted per simulation frame.
- **Not taken:** frame interpolation (ICW has one presentation per 60 Hz game frame, with no separate high-refresh
  present loop), whole-machine save-state work and runtime/JIT code. None of its code is linked or adapted.

### `WWE-SVR2010-RECOMP`

- The README and inspected wrapper files (`src/fps_hooks.cpp`, `src/ringside_camera.cpp`, `src/pad_icons.cpp`,
  `src/keyboard_setup.h`, `src/mods.cpp`, `src/crash_guards.cpp`, `config/default.toml`) show a PC wrapper that runs the
  game's own 60 fps mode, offers a Classic ringside camera, isolates mod saves, unlocks content, skips intros, guards
  against crashes and shows button prompts for the player's pad (Xbox/PlayStation/Switch/keyboard) with remappable keys.
- **Taken:** input-aware coaching. A prompt should describe the control for the state the player is in, not a static
  rotating tip. ICW now prioritizes the frame-sensitive defensive prompts (lockup counter, incoming blow, reversal
  window, guard held, submission escape, kick-out) over general move hints, and refreshes them every 4 frames. The
  full game and studio engine also teach the two defensive layers directly: hold `L` to keep guard (chip damage only),
  or tap `L` in time for a reversal. The studio engine gains the missing player guard and lockup counter plus CPU
  lockup counters.
- **Not taken:** the PC ringside-camera toggle (ICW already uses its fixed hard-cam around the ring and the standalone
  camera follows the match; there is no separate outside-ring broadcast cut to restore), mod folders/save isolation,
  unlock-all, intro skipping, keyboard/mouse remapping and update/backup plumbing. Those are wrapper features for a PC
  port, not DS match rules, and ICW already has its own save, control and boot flow. No GPL code or game assets copied.

### `SVR07-Recomp`

- The README reports a prior clock-rate desync: rendering well above 100 fps while the simulation clock ran at half
  speed, now resolved for stable 60 FPS and 1:1 retail timing. It also lists persistent saves and XInput. The inspected
  wrapper files (`src/main.cpp`, `src/svr07_app.h`, config) hold the host loop and settings, not match logic.
- **Taken:** the fixed-clock lesson: never trade simulation steps for a smoother or faster-feeling presentation, and
  keep timing windows in frames. The host test asserts the exact inclusive hit window, the reversal boundary and held
  guard lifetime in frames.
- **Not taken:** wrapper save/config/XInput implementation (the DS uses its own EEPROM save and DS input) and the
  recompiled game itself. No BSD wrapper code or game code/assets copied.

## What shipped in WP-7.215

- **Shared timing rules** (`ds/shared/wrestle_rules.h`, new): inclusive hit window, reversal window check, held-guard
  duration extension and guard-liveness helpers. Both match engines and `ds/tests/test_wrestle_rules.c` include it.
- **Guard and reversal are two layers (both match engines):** `L` held keeps guard up for as long as it is held; the
  first frames from the start of guard (default 9) reverse an incoming blow, later guard only chips 1/4 damage. A tap
  still lasts 22 frames; a held guard stays live and ends 2 frames after release. `wr_guard`, `wr_rev`, `wr_hitwin`
  are globals in each engine (defaults 22, 9, 8).
- **Full-game coach and critic** (`ds/icw_source/source/match.c`): new priority hints for lockup counter (`A`), incoming
  blow (`L`), reversal-window confirmation, held-guard chip warning, submission escape and kick-out. Reversals (guard
  and lockup) increment `crit_rev`; the match score adds 5 per counter up to 15, and the report shows
  `COUNTERS n  BIG FINISH ...`. Hint refresh is every 4 frames instead of 16.
- **Studio engine** (`ds/engine/wrestling/source/match.c`, `main.c`): the player can now hold `L` to guard and press
  `A` to counter a lockup; the CPU can counter lockups too. `WTMG` grows from 3 to 6 little-endian `u16` values:
  floor time, top-rope length, dive landing frame, reversal window, guard duration, hit window (clamped 1..24,
  5..60 with reversal <= guard - 1, 1..24). Older 3-value `WTMG` blocks still load with guard defaults 9/22/8.
- **No-code controls** (`ds/kit/nrkit.js`, `ds/editor/editor_fight.js`): `NR.WRESTLE_TIMING()` defaults now include
  `reverseFrames: 9`, `guardFrames: 22`, `hitWindow: 8`; `buildDSWrestling` writes and clamps all six values when any
  timing field is set; the Wrestling tab adds "Hold L guard lasts", "Reversal window from guard start" and "Strike
  stays live after hit frame". These fields tune the studio's exported DS wrestling ROM (the template); the full ICW
  story game keeps compile-time defaults.

## Verification and limits

- Host: `gcc ds/tests/test_wrestle_rules.c` → 15 passed, 0 failed; `test_wrestle_ds.js`, `test_wrestle_table.js`,
  `test_wrestling.js`, `test_docs.js`, `test_tasks.js`, `test_knowledge.js` green; editor bundle rebuilt and build-stamp
  test green.
- DS builds with BlocksDS 2.1.0: `ds/engine/wrestling/nr_wrestling.nds` 1,489,008 B md5
  `07fd43cec77849d93bd85056bd9d995a`; `ds/icw_source/icw.nds` 2,272,644 B md5
  `ac7cc1f658501a2ff51e16b6c39a3fd9`; copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds`.
- **Not verified:** no DS emulator or handheld run was available here, so the new guard/reversal behavior, coach text,
  critic report and editable timings were not observed in a running game. `NRVerify` accepts the standalone engine
  template with the usual bare-template warnings (no packed game data yet, no game code); it does not accept the full
  game because that ROM is not a packed-`NRGDATA1` engine build. Real-pad feel, DraStic/RG DS Plus and sound were not
  checked. The editor fields were added to the rebuilt studio bundle but the page was not opened in a browser.
