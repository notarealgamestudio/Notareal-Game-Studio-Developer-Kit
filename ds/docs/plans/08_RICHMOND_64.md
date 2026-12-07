# Richmond 64: polish plan

Sources distilled: `docs/RICHMOND64_ENGINE_GUIDE.md` (full log). Owner intent: not stated in Claude's notes — this game came from
Freebuff's work fusing Get Away Drivers handling with Bmac gunplay (memory mentions Freebuff's plan for "Convenience Store 3D car
function"). **Confirm with the owner that Richmond 64 is a keeper and what it should become.**

## 1. What exists now (`engine/richmond64`: `source/richmond.c`, `rich_data.h`, `rich_default.h`, `city.h`, `rgfx.h`, `host.c`, `n64/hal_n64.c`; data `kit/nrrichmond64.js` RG64/RGST; tab `editor/editor_richmond.js` 🚗)
- 1 km x 1 km low-poly Richmond, Kentucky (100 x 100 cells of 10 m, 60 m blocks; Main Street grid, EKU campus north, Miller Park,
  river west, Bybee Pottery works east). Six runs (getaway / shakedown), six named contacts with mugshot briefings, five wanted stars
  (`heat / star_heat`), heat from speed (> ~45 mph) and bodies, patrol cars with greedy four-way seek, ram, bust distance/time
  ("BUSTED"), car radio station + six track names, crowd from the studio cast (ICW wrestlers, Bmac, Moonlight farm, the store)
  who walk, turn corners (`ped_turn`), cross at kerbs (`ped_gap`, `ped_wait`), flee gunfire/speeding cars; traffic yields to
  pedestrians and queues (`traffic_yield`, `traffic_queue`). Player is a named driver (Steve by default).
- Controls: on foot stick walk, Z fire, A punch, B reload, R car, L sprint, C-up next gun, C-left/right camera; car Z throttle,
  A brake/reverse, R handbrake / tap to exit; START pause.
- Everything editable on screen (districts, streets, car, guns, crews, runs + contact, police numbers, look, 48 rules, driver,
  cast up to 12, story, radio); export patches the `.z64`.
- ~19 fps emulator at street level. Fixes logged: pad never read, no depth clear, menu edge on slow frames, `h_stick` int/float,
  stale splash sprite, missing mkdfs, polygon cuts, HUD layout.

## 2. Gaps
North-up minimap only; no lights/roadblocks/helicopter; one car; three crew kinds; **no save**; crowd has no routes/doors;
traffic never overtakes; **no interiors, no day/night, no music** (radio is text); square-wave sound; `CW/CH/CELL/BLOCK_PERIOD`,
player radius, sprint timers and traffic paint still constants; hardware unverified.

## 3. Polish plan (after the owner confirms direction)
- **A.** Music via the CPU mixer for the radio (real songs from his own files), day/night clock.
- **B.** Save (EEPROM): runs cleared, cash.
- **C.** More cars and a garage; roadblocks and a helicopter at 4-5 stars; rotating minimap.
- **D.** Expose remaining constants in the tab (no-code rule).
- **E.** Consider merging into Convenience Store 64's world tech or making it the Kentucky chapter of the universe.
- **Acceptance**: all six runs completed headless; save/reload; owner device check.

## Status 2026-12-07 (execution)
Owner direction for Richmond 64 is still unconfirmed (asked in plan header); only direction-neutral work was done. Done: plan item B, EEPROM save: record (next run, score) written when a run is cleared; title shows START CONTINUE / Z NEW GAME when a save exists; `RichSave`, `save_write/save_probe` in richmond.c, `h_save_read/h_save_write` in hal_n64.c (eeprom) and host.c (RICH_SAVE file); Makefile `N64_ROM_SAVETYPE = eeprom4k`; 7 new checks in tests/test_richmond64.c (host test passes: empty save, round trip, Continue at the saved run with the saved score, Z erases, finished game leaves nothing to continue); ROM rebuilt and boots to the first mission brief in the emulator. NOT verified: the real EEPROM path in an emulator or on hardware. Not done: A music/day-night, C cars/roadblocks/helicopter, D constants in the tab, E merge decision.
