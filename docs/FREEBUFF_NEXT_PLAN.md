# Freebuff next-steps plan (written by Claude, 2026-12-08)

This plan covers the whole project from the first Game Boy ROMs to tonight's ROM pack. It says what exists, what is weak and what to do next, in order. It does not replace `docs/MASTER_PLAN.md` or `docs/plan/tasks.json`. Those stay the source of truth, and every item below names the work package (WP) it belongs to.

Read `docs/COORDINATION.md` first. The protocol is: fetch and merge, claim the WP in `tasks.json`, then work. Push after every chunk. Add an `F()` entry to `ds/kit/nrknowledge.js` for every fix, and a `SESSION_LOG.md` entry at the top.

---

## 0. Owner rules (these override anything below)

1. **Never rename his games** or change titles or details he set: Tony Soprano Pro Skater, Get Away Drivers, Convenience Store, Cosmos Keeper, Somari Maker, Moonlight Holler, Super Moonlight Holler, ICW, Memphis Sigil, Hollow Chorus, Bmac Goes to War, Lakewood Run and the rest.
2. **No demos or placeholders sold as finished.** Every ROM is a complete storyline. If something is unfinished, say so in the README and in `STATUS.md`.
3. **Test before claiming.** Use DeSmuME (`ds/tools/dsrun.py`) and ParaLLEl through `ds/tools/emurun.py`. Never write "all done" or "tested everything". Say what was seen and in which emulator.
4. **N64 games must display correctly on his RG DS Plus**, which runs stock RetroArch ParaLLEl. That means a 32-bit display surface through `n64/nr_present32.h`, and no rdpq/rspq code unless the RSP question in §2.1 is answered.
5. **Source ships with every ROM**, and every game's source lives in this repo, ICW included (`ds/icw_source`, `ds/engine/wrestling`).
6. **Joy must not be hampered.** Approval prompts are allowed only as an optional switch that is off by default.
7. **Each engine workspace in the studio shows only tools that work for that engine.** Every engine gets timeline mode.
8. **Work in big batches.** Don't send test ROMs he didn't ask for. Send the HTML app or zip once, at the end of a big chunk.
9. **Use the ROM catalog / game physics database** as the reference for feel and physics.
10. **Faces must not look like Lego.** He wants realistic, detailed faces, especially in ICW.
11. **The no-code test from `AGENTS.md` decides when a feature is finished.** Every value in §2 (stage data, physics, levels, looks, music) needs an on-screen control in the studio, a live preview, and project persistence. A game change that still needs a `.c`, `.h` or `.json` edit is not finished.
12. **Write device hints for the RG DS Plus.** Say which `roms/` folder and which core opens each file. PlayStation builds ship as a `.bin` and `.cue` pair, opened by the `.cue`.
13. **`AGENTS.md` says this machine has no BlocksDS or ARM toolchain. That is out of date for Claude's sandbox,** which built DS and N64 ROMs tonight. Check your own machine with `make` in `ds/engine/godsim`. If you can't rebuild, say the change is data-only.

---

**Bigger picture:** `docs/ULTIMATE_TOOL_ROADMAP.md` covers the program, engines, scanner and recipes, Joy and testing, in phases.

**Source locations:** `games_source/INDEX.md` lists the final source of every game. Convenience Store GBC, Goodwill, Hounds: Reloaded, Super Moonlight Holler (SNES v3.1) and Domino Run are there. The SNES Super Moonlight Holler already exists, so the earlier 'not built' notes in §1.2 and §2.2 mean only the Game Boy port. Built ROMs: `releases/NOTAREAL_ROMS.zip`.

## 1. Where the project stands (honest summary)

### 1.1 History in one paragraph
- **Start: the mini kit (`mini/`).** One small engine built for GB, GBC, GBA, NES, N64 and PSX, plus Lakewood Run on five consoles. This is the oldest and most stable code.
- **Next: the DS studio (`ds/`).** A desktop studio (`ds/launcher`, built to `studio.html` and the offline app) with about 30 engines in `ds/engine/*`, the kit in `ds/kit/*.js`, and Joy, the offline assistant with 248 fix entries.
- **Then: N64 software-rendered engines.** These are cruise64, store64, wrestling64, skate64, w3soft, bmac64, richmond64 and monrpg, all drawn by the CPU because the handheld core mis-renders other paths.
- **Last: the Phase 7 game-upgrade track (WP-7.x)**, one graphics, gameplay and code pass per game.
- **Task board:** 30 WPs done, 30 doing, 26 todo, 1 blocked.

### 1.2 Per game, as of tonight's ROM pack

| Game | Console | State | Biggest gap |
|---|---|---|---|
| Lakewood Run | GB/GBC/GBA/NES/SNES | Complete, oldest | Looks dated next to the newer games; no shared front end |
| Moonlight Holler | GB | Built | No upgrade pass |
| Super Moonlight Holler | SNES/GB | **Not built.** Owner's SNES source is in `snes/games/super_moonlight_holler` | No SNES toolchain was installed (WP-7.19 to 7.21) |
| Moonlight Holler DS | DS | Farming, 20 villagers, interiors, cooking, hearts, gifts and marriage (bots pass) | Art pass not done (WP-7.22); SNES-map spots, NPC farm and story incomplete (WP-7.47); save untested on device |
| Cosmos Keeper | DS | Stages I–V play through (bots); Stage II–V backdrops added tonight | Stage II–V gameplay is thin (travel, talk, recruit); creatures are blobs; cross-stage save untested on device |
| Somari Maker | DS | 40 levels, 100-lives challenge, editor | The bot beats only about 10 of 40, so level beatability is unproven; menu crowding; pipes to sub-areas unverified |
| Tony Soprano Pro Skater | DS + N64 | Career, skater select, grinds; intro freeze and beeps fixed | Sound not checked by ear; graphics pass (WP-7.13) |
| ICW wrestling | DS | Plays; camera shake wired | Faces (owner complaint); WP-7.16 to 7.18 untouched |
| Notareal Wrestling 64 | N64 + PSX | Plays | Frame rate (WP-7.44) |
| Get Away Drivers | N64 | Plays, **slow**: about 4 game loops per second in the harness at 106x80 upscaled | 79% speed goal not met; see §2.1 |
| Convenience Store 64 | N64 | Boots into Lakewood street | 9–12 fps in the emulator; 79% goal not met |
| Bmac Goes to War | N64 | Freebuff's work: no crash found | Kit section (WP-7.36) |
| Hollow Chorus | DS/GBA/N64 | Built | No upgrade WP |
| Memphis Sigil | DS | **Not the 3D world it was meant to be** | Needs a real 3D build (no WP yet; add one) |
| DS basketball, baseball, kart, fight, etc. | DS | Engine templates | Not games yet |

---

## 2. Priority order for Freebuff

Work these in order. Each item gives what to do, how to prove it, and the WP.

### 2.1 N64 speed (Get Away Drivers, Convenience Store 64): WP-7.28, 7.29, 7.31
**UPDATE 2026-12-08 21:31: the owner played Get Away Drivers (CPU build, 106x80 upscaled) on the RG DS Plus and says it runs fine. GAD speed is OK; stop optimising it. The RDP build crashes on the handheld, so skip it. Remaining speed question: Convenience Store 64 (ask the owner how it feels on the handheld).** The notes below are the older analysis.

Measured facts, all from the ParaLLEl harness with the `CR_PROF` build:
- Per game frame: render 72 ms at 160x120, mixer (`nrm_fill`) 40 ms, present plus vsync wait 57 ms, HUD 10 ms, physics 7.5 ms.
- Dropping to 106x80 (`CR_DIV 3`) gave +20%. A mixer at 11 kHz gave only +3%, so it was reverted. Rewriting the edge setup gained nothing.
- The hardware RDP build runs 463 vs 211 loops in the harness, but **crashes with an RSP CRASH in a browser emulator**, and Store 64's RDP build froze on the handheld.

Next steps:
1. **UPDATE 2026-12-08 21:28: the owner ran the RDP test ROM on the RG DS Plus and it crashed. The RDP route is dead for his handheld; skip this step and do items 2 to 5 on the CPU renderer.** (Older note follows.) **Owner reported (2026-12-08): ParaLLEl N64 2.0-rc2 on RetroArch 1.22.2; RSP setting not yet read (it is in Core Options with a ROM loaded).** Ask the owner one question: in RetroArch, under Quick Menu → Core Options for ParaLLEl N64 on the RG DS Plus, what is the RSP setting (parallel, cxd4 or HLE)? If it can be set to parallel-RSP and `get_away_drivers_RDP_test.z64` then runs, the RDP path becomes the real fix (more than 2x). Log the answer as an `F()` entry. If it can't, the RDP path stays dead.
2. **Find the 57 ms "present" wait.** `display_get()` blocks when both buffers are busy. Try `display_init(..., 3, ...)` (triple buffering), and time `display_get` separately from the copy. If the wait is vsync, the CPU loop is effectively waiting a full refresh every frame. Measure with `CR_PROF` slot 12.
3. **Cut the mixer.** 40 ms is too much. Count the active voices in `nrm_fill`, cap music at 4 voices while racing, and mix SFX at a lower rate. Re-measure.
4. **Dirty-rectangle HUD:** draw the HUD into the full-res buffer only when its values change.
5. Report the result as loops per 3600 frames (the method is in `F("n64-harness-frame-profile")`). Say plainly that the harness does not model the data cache, and ask the owner for handheld feel (smooth, choppy or slideshow).

Done when the owner reports it feels playable on the handheld, or the RSP answer settles the route.

### 2.2 Super Moonlight Holler (SNES, then GB): WP-7.19, 7.20, 7.21, 7.47
- Install a SNES toolchain (PVSnesLib or WLA-DX plus libSFX) and record the steps in `docs/EMULATORS.md` or a new `snes/README.md`.
- Build the owner's source unchanged first, and boot it in the snes9x libretro core through `emurun.py --platform snes`.
- Then the GB version: reuse `ds/engine/gb_moonlight` as the base and port the map data with `snes/games/super_moonlight_holler/tools/export_areas.py`.
- Moonlight Holler DS also still needs, from the SNES code: spots that change area, the NPC farm, the shop schedule and the story beats (WP-7.47).

### 2.3 Somari Maker: prove every level is beatable (WP-7.11, 7.12)
- Upgrade `ds/tools/makerbot.py` from "moves 100 px" to a route-following bot. Record a button script per level once, store it in `ds/tests/somari_routes/`, and replay it. A level passes when the goal flag is reached.
- Fix the levels the routes show to be impossible.
- Graphics (WP-7.10): uncrowd the two-line menu buttons, animate the title, and verify pipes to separate sub-areas.

### 2.4 Cosmos Keeper Stages II–V: real gameplay (WP-7.25, 7.26, 7.27)
- Stage I (cell) is a real game. Stages II–V are a map with talk and recruit. For each stage, add one active mini-game on the top screen, using the touch screen:
  - Creature: hunting and fleeing.
  - Tribe: gathering and defending the camp.
  - Civilization: trade routes and taking cities.
  - Space: a docking and planet-hopping shooter.
- Creatures are built from circles today. Build them from the Stage I cell's parts (`evolve_from_cell` already carries the look) and give them limbs, eyes and animation frames.
- Make the stage values data in `kit/nrspore.js` that the studio can edit (WP-7.27), and add tests in `ds/tests/`.
- Prove it with `ds/tools/sporebot.py` extended to each mini-game.

### 2.5 Moonlight Holler DS art pass (WP-7.22)
- Villagers are drawn with `draw_person` from boxes. Do proper sprites or textured 3D figures, per `/areas/game-characters` looks (Rebecca, Steve and the others) and `docs/ART_STYLES.md`.
- Add building facades and textured interiors, crop growth stages and seasonal palettes.
- Re-record golden screenshots (`ds/tools/golden.py record`) after owner review.

### 2.6 ICW (WP-7.16, 7.17, 7.18)
- **Faces first:** this is a repeated owner complaint. Use higher-resolution face textures from `kit/nrimport.js` face import, with more polys on the head and proper eyes, brows and jaw.
- Gameplay: wire hit-stop from `ds/engine/common/nrfeel.h` (only shake is wired today), and add reversals and finisher timing.
- Remember that ICW's private build must be rebuilt from `ds/engine/wrestling` to take engine fixes.

### 2.7 Tony Soprano Pro Skater (WP-7.13, 7.46)
- Get the owner to listen and confirm the beeps are gone (DS and N64).
- Graphics pass: park textures, skater faces and a trick-name HUD built on `nrhud.h`.
- Push the same skate fixes to the ICW Jabroni Hawk mode (it is the same engine, `skate3d`).

### 2.8 Memphis Sigil: make it the 3D world it was supposed to be (new WP)
- Add a WP in `tasks.json`: "Memphis Sigil: real 3D world".
- Start from `ds/engine/world3d` (the DS 3D engine) rather than the current `sigil` engine. Keep the title and the owner's details exactly as he set them.

### 2.9 Saving on device (WP-7.5, blocked)
- `fatInitDefault()` froze input on the owner's device with the custom ARM7 in skate3d, maker2d, moonlight3d and godsim.
- Next experiment: initialise FAT lazily on the first save instead of at boot, behind a "SAVING..." screen, and time out cleanly.
- Write the test steps in `docs/plan/SAVE_DEVICE_TEST.md` and get the owner to run them (WP-3.5).

### 2.10 Shared systems into every game (WP-7.1 to 7.4, 5.6)
- These are built but barely wired in: `nrfeel.h`, `nrhud.h`, `nrcapture.h` and the credits card.
- Wire them into every shipped game in this order: Tony, Somari, Cosmos, Moonlight DS, ICW, then the N64 games.
- Bring Lakewood Run and the mini kit up to the same front end: title, options, controls page and credits with the repo card.

### 2.11 Studio editors (WP-5.1, 5.4, 5.5) and kit plumbing (WP-1.2, 1.6, 1.7, 6.2)
- Build the shared character and animation editor (5.1) on `nrvoxrig.js`.
- Build the audio studio (5.4) on `nrmidi.js` and the MUSC section, applying the PSG frequency rule from `ds/docs/AUDIO_STANDARD.md`.
- Generalise the timeline editor (5.5) to every engine (owner rule 7).
- Finish stable asset ids (1.2), then close the pack import (6.2).
- After each editor, click through it in Playwright and export a ROM that runs in the emulator, before marking it done.

### 2.12 Joy (last: WP-8.1)
- Only after everything above is done: build Joy's self-improvement toolkit.
- Joy should read `SESSION_LOG` and `nrknowledge`, propose new `F()` entries from failed builds, run the bots itself, and keep a scoreboard of which fixes worked.
- No forced approval prompts.

---

## 3. Lessons Freebuff must not relearn (all are in `nrknowledge.js`)
- **N64 display:** the handheld mis-decodes 16-bit framebuffers. Always present 32-bit (`nr_present32_bgr555_lut`).
- **rdpq/rspq needs an RSP.** RSP-less cores crash (RSP CRASH, `rspq_syncpoint_wait`) or freeze. The ParaLLEl harness hides this.
- **The harness is not the console.** It ignores the data cache, so the "fast" 3-table present was slower than the lut in the harness, the opposite of what was expected on console.
- **DS PSG audio was three octaves low** in every engine; the frequency rule is in `AUDIO_STANDARD.md`. Harsh SFX need a short life with a fade, and a frequency cap of about 700 Hz on squares.
- **DS stalls:** find them by reading the game's frame counter each emulated frame and looking for gaps (the Tony intro froze because the park was built twice).
- **Moonlight bot:** `area_enter` sets a 70-frame fade that ignores input, so wait it out.
- **Makefiles have no header dependencies.** `touch source/main.c` after editing a `.h`.
- **N64 builds need** `export N64_INST=/opt/libdragon PATH=$PATH:/opt/libdragon/bin`.

## 4. ROM pack rule
When the owner asks for "all the ROMs", build the pack fresh from `ds/artifacts/*` and the engine game ROMs:
- One folder per console, plus `Source/`.
- A `STATUS.md` that names every unfinished item honestly. Copy tonight's pack layout (§1.2 table).
- Leave out `mini/gb/dbg_*` and `v_*` test ROMs.
