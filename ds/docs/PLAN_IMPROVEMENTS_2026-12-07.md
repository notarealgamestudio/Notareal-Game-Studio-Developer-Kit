# Improvement plan: every game, every engine (written 2026-12-07 from the merged main)

Basis: `docs/ENGINE_INVENTORY.md`, the three handoffs, `STATUS_AND_REMAINING.md`, and the commits Freebuff landed since 2 Dec. Nothing here has been run on real hardware (RG DS Plus); audio has never been heard. Items are ordered by what the owner has reported or will notice first.

## 0. Process fixes first (they caused the "told you it was fixed" failures)
1. **Template ROM freshness.** `engine/skate64/nr_skate64_n64.z64` (the file `tools/build_soprano.js` patches) is not written by `make` in `n64/`; it was stale, so shipped N64 skate ROMs lacked every source change. Add a test per engine: the template ROM must be newer than its sources, and the artifact must be rebuilt from the template (done for skate; do the same for cruise64, wrestling64, store64, richmond64, bmac64).
2. **Artifact vs engine parity.** `artifacts/*/source` copies drift from `engine/*` (Get Away Drivers did). One source of truth per game (the engine dir); artifacts hold only ROM + README.
3. **Verify the thing the owner runs.** Each fix is checked headless on the shipped artifact ROM (`tools/dsrun.py`, `tools/emurun.py`) with a screenshot of the exact complaint, not only a host test.
4. **Grep literals when a size becomes data** (the +-15 m clamp survived the 76 x 68 m resize). Add a lint test that flags numeric arena constants in skate/kart/racer sources.

## 1. Reported and just fixed (re-verify on hardware)
- **Skate DS + N64 (Tony Soprano Pro Skater).** Enlarged levels were walled off by a fixed +-15 m clamp (DS); N64 had no real vert. Now: arena-sized clamp, vert launch/hang/apex/drop-in on DS (verified: Bada Bing Z-31, 3.6 m air, kickflip+indy) and ported to N64 (verified: lip, ~5 m, kickflip, 250/630 pts). Left: grind-from-the-lip and revert on N64; N64 camera hugs the wall during vert.
- **Get Away Drivers (Cruise 64 engine).** Solid cliffs and sea edge fall/respawn verified headless on the merged artifact. Left: respawn spot after a sea fall looks close to the water edge; tune; add roadside art and car meshes (still boxy).

- **Cosmos Keeper Stage I.** Rebuilt as an open sea on the touch screen (tap to swim, 16-screen world, camera, sonar, meat/diet, part shards, outgrown hunters become food); the ROM now carries Stages II-V too. Bot cleared the campaign in DeSmuME. Left: hardware, humanoid mode layout, studio preview.
- **Moonlight Holler DS / ICW cameras.** Follow cameras (Moonlight swings behind and pulls in before walls; ICW rooms follow 100%). Left: Moonlight camera not yet seen in real play (the naming-screen taps did not register in the headless run).
- **N64 crashes on the RG DS Plus.** Bmac, Get Away Drivers, Richmond 64 and Squared Circle Icons crashed on the ARM64 dynarec (no LWU). Fixed with the assembler wrapper and 16-byte float types; checked on an ARM64 build of the stock core under qemu. Left: the handheld itself.
- **Convenience Store 64.** Cars are solid on foot. It already has traffic, carjacking, cops and wanted stars; left: more GTA feel by playtest.

## 2. N64 engines
| Game / engine | Next improvements |
|---|---|
| Wrestling 64 / ICW (Freebuff) | RDP rewrite per `HANDOFF_WRESTLING64.md`; hardware frame rate; do not break `cruise64/render.h` dependency on `wrestling64/source/soft.h`. |
| Cruise 64 / Get Away Drivers | Car meshes and roadside art, adaptive quality tuned on hardware, editor tab, off-track and wrong-way polish, 12 stages of story content. |
| Skate 64 | Port the rest of the DS feature set: coping grind, revert, manual balance feel, goals per level, second-floor mall and gap list parity, camera in vert. |
| Convenience Store 64 / Richmond 64 / Bmac 64 | Interiors (store), 32-bit display verified on ParaLLEl, Richmond traffic and cast (Freebuff in progress), Bmac career polish. |
| Mini N64 / world3d N64 | Race and RPG builds (only platformer exists), save support. |

## 3. DS engines
| Game / engine | Next improvements |
|---|---|
| Skate 3D | Goals per level (still from base park), more park pieces in the builder, rail/vert tuning on hardware. |
| Moonlight Holler DS | World/building/character editors, music, textures, more animals than guinea pigs, Dirt Road Brawler, 2-player, farm layout editable, camera vs farmhouse roof, verify Continue on hardware. |
| Cosmos Keeper (god sim) | Stages II-V now playable (Freebuff); next stage content, Cell stage balance, saves on hardware. |
| Job sim, life 3D, baseball, basketball, kart, side3d, rail shooter | Real touch UI (pause/restart/stats/minimap) beyond the panels; rail shooter playfield checked on hardware; 2-player modes; ratings/rosters editable. |
| monrpg DS | HAL_BOTTOM BG3 check, `ARM7ELF` path, explain the ~1 KB size difference before replacing the ROM, nds_mon save. |
| world3d DS | Box geometry only: textures, store/dialogue/music. |
| Bracelet DS, coloring DS | Save file, 3D town; coloring is fill-only. |
| Arcade, fight, puzzle, side2d | 2-player fight, remaining arcade modes, per-mode editors. |

## 4. Other consoles
- **SNES kart / basketball:** circuit layout and player ratings are compiled in; make them data.
- **GB/GBC/NES/GBA/PSX mini engines:** race and RPG builds, GBA/PSX/N64 platformer-only today.
- **PSX:** Mr. Domino level, wrestling starter, `.bin`+`.cue` exports (done by Freebuff), performance.

## 5. Kit, editor, Joy
- Every engine workspace shows only its own tools plus timeline mode; audit remaining templates that drop into the wrong editor.
- Joy notes for every fix (this batch added `skate-arena-clamp-vert-n64`); add the freshness/parity lessons above.
- Keep `STATUS_AND_REMAINING.md`, `ENGINE_INVENTORY.md` and the handoffs in step with each push; CI must stay green.

## 6. Suggested order for the next sessions
1. Process fixes (section 0) across all engines, one commit.
2. Hardware-facing checks the owner can do and report: skate vert and big levels, Get Away Drivers off-track, N64 display on RG DS Plus.
3. Skate 64 feature parity and goals; Get Away Drivers art; Moonlight Holler editors.
4. Touch UIs and 2-player modes on the DS engines; mini-engine race/RPG builds.
