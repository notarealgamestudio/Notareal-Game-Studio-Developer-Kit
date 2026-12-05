# Handoff from Claude, 2026-12-03 (everything except wrestling)

Wrestling (Squared Circle Icons, N64) is Freebuff's: see `HANDOFF_WRESTLING64.md`. Claude does not touch `engine/wrestling64` or `n64/nr_present32.h` until handed back.

## Done and pushed today (all tested; CI was green on earlier pushes, latest runs not confirmed)
- **Moonlight Holler DS** (`engine/moonlight3d`, rules in `source/mh_core.h`, studio in `kit/nrmoonlight.js` + `editor/editor_moonlight.js`):
  - People with editable dialogue, errands that pay gold (earlier).
  - General store by the road: buy seeds and hay; buy prices editable (item row bytes 18-19).
  - Guinea pig care: feed HAY daily, love bars, fed pigs with love >= 60 leave a wildflower in the chest.
  - Story: bank loan (default 2000 due day 28; editable, MHDT header bytes 6-7 debt, 8 due day, 9 = 1). Pay at the bank post. Beats at 25/50/75/100%, one extension (+10%, +14 days), paid-off ending, foreclosure ending with restart. Save version is 3 (older saves are discarded).
  - Fixed: item name with no terminator (name[13]), two dialogue lines longer than their buffers.
  - Tests: `tests/test_moonlight_core.c` (73 checks), `tests/test_moonlight.js` (14).
- **Rail shooter DS**: the playfield layer was never switched on (invisible); fixed with `DISPLAY_BG3_ACTIVE`, test added.
- Joy notes added in `kit/nrknowledge.js` for all of the above.

## How to test a DS game headless
`python3 tools/dsrun.py rom.nds /tmp/out FRAMES --shots a,b --keys "100-130:START" --taps "f,x,y,len"`. Saves do not work under the emulator (no argv), so to reach a late-game spot build a throwaway copy of the engine dir with a debug start hook (never commit it). Hold buttons/taps 8+ frames.

## Still to do (not wrestling)
1. **Touch screens** (done for six games with `shared/nr_panel.h`: job sim and Tiny Town mirror the top screen so taps line up; baseball, basketball, kart and side3d show a controls panel). Still just controls text with no touch input: a real touch UI (pause, restart, stats, minimap) would be better. Other DS engines were not checked.
2. **monrpg DS** (`engine/monrpg/nds/source/hal_nds.c`, HAL_BOTTOM) has the same missing BG3 switch; unconfirmed there. Its Makefile `ARM7ELF` path is one level too shallow (build with `ARM7ELF=../../../arm7/arm7_minimal.elf`) and a rebuild came out ~1 KB smaller than the committed ROM, so find out why before replacing the ROM.
3. **Moonlight Holler DS**: world/building/character editors, music, textures, animal care beyond pigs, Dirt Road Brawler minigame, 2-player co-op, farm layout/pen still fixed, camera is blocked by the farmhouse roof when walking the road (the store has no roof for this reason). Verify sleep/bin payout and Continue on hardware (Continue is unverified; saves only work with a real argv).
4. **Inventory gaps**: SNES kart circuit and basketball ratings; skate goals; mini engines (GB/NES/GBA/N64/PSX) lack race/RPG builds; ds_world3d box geometry only; nds_mon/n64_mon have no save; Get Away Drivers car meshes and roadside art; coloring DS fill-only; Cosmos Keeper has only stage I (12 stages planned, Cell stage ROM missing); evolution stages II-V; Convenience Store 64 interiors; 31-beat bot test; vehicle headlight direction.
5. **Housekeeping**: refresh packaged `launcher/studio.html` (HANDOFF.md section 4b recipe; sparse checkout makes `test_build_stamp` fail locally, CI is fine) — **done 3 Dec, page and `launcher.cjs` rebuilt, `test_build_stamp` 11/0**; Joy capability/needs checklist — **done 3 Dec: `NRCapabilities.JOY` + `joyNeeds`/`joyNeedsText`/`joyMissingText`, the `joy_needs` tool (a refused tool gets its own line, which the dock logs after a failed step), a "What Joy needs" Research Lab card, `NRTools.GUIDE` telling Joy to ask after an `ok:false`, and `tests/test_joy_needs.js` (59 checks)**; empty dangling submodule `snes/games/super_moonlight_holler` (needs the owner's OK to delete) and real SNES source.
6. Never verified on real hardware: every ROM. Audio never heard. Report that honestly.

## Rules (from the owner)
Do the work instead of offering; big batches; test before saying tested; commit and push each chunk to main (fetch/merge first); never rename his games; never present placeholders as finished; every fix goes into Joy's notes.
