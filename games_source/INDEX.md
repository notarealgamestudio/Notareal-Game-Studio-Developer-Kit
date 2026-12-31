# Final sources of every game (for Joy, Freebuff and Claude)

Where each game's final source lives. Built ROMs are in `releases/NOTAREAL_ROMS.zip`.

| Game | Console | Source | Toolchain |
|---|---|---|---|
| Convenience Store (Goodwill series) | GBC | `games_source/convenience_store_gbc` | GBDK-2020 (needs `make release CART=0x1B EXTRA="-autobank -Wb-ext=.rel -Wm-yoA -Wm-ya1"`) |
| Moonlight Holler | GB | `games_source/moonlight_holler_gb`, also `ds/engine/gb_moonlight` | GBDK-2020 |
| Goodwill | SNES | `games_source/goodwill_snes` (forked from the Super Moonlight Holler engine) | 65816 asm + SPC700 |
| Hounds: Reloaded | SNES | `games_source/hounds_reloaded_snes` | own 65816/SPC700 assembler in `tools/`, own test emulator in `emu/` |
| Super Moonlight Holler | SNES | `games_source/super_moonlight_holler_snes` (v3.1) and the owner's original in `snes/games/super_moonlight_holler` | 65816 asm + SPC700 |
| No One Can Stop Mr. Domino 2 (built on the Domino Run engine since 2026-12-24; the plan is `docs/MR_DOMINO_2_PLAN.md`) | PSX | `games_source/mr_domino_2_psx` (current complete disc: GoFile link in `downloads/README.md` and `ds/artifacts/mr_domino_2/SOURCE.md`; too large for GitHub, no ROM in `ds/artifacts/`) | PSn00bSDK |
| Lakewood Run | GB/GBC/GBA/NES/SNES | `ds/artifacts/lakewood_run/source`, `mini/` | see `mini/` |
| ICW wrestling | DS | `ds/icw_source`, `ds/engine/wrestling` | BlocksDS |
| Tony Soprano Pro Skater | DS, N64 | `ds/engine/skate3d`, `ds/engine/skate64`, built by `ds/tools/build_soprano.js` | BlocksDS, libdragon |
| Cosmos Keeper | DS | `ds/artifacts/cosmos_keeper_stage1/source`, `ds/engine/godsim` | BlocksDS |
| Somari Maker | DS | `ds/artifacts/somari_maker/source`, `ds/engine/maker2d` | BlocksDS |
| Moonlight Holler DS | DS | `ds/engine/moonlight3d` | BlocksDS |
| Get Away Drivers | N64 | `ds/artifacts/get_away_drivers/source`, `ds/engine/cruise64` | libdragon |
| Convenience Store 64 | N64 | `ds/engine/store64` | libdragon |
| Notareal Wrestling 64 | N64, PSX | `ds/engine/wrestling64` | libdragon, PSn00bSDK |
| Bmac Goes to War | N64 | `ds/engine/bmac64` | libdragon |
| Friendship Bracelets | DS | `ds/engine/bracelet` | BlocksDS |
| Hollow Chorus | DS, GBA, N64 | `ds/engine/monrpg` | BlocksDS, libdragon |

Not in the repo as source: Berea exports (studio output, unverified) and Mr. Domino 2 (never found).
All hard-coded `/home/claude/...` paths are gone. Where a tool is needed: SNES Makefiles use `PVSNESLIB_HOME` (default `~/tc/snes/pvsneslib`), the SNES test scripts use `SNES_TC_DIR` (default `~/tc/snes`), and Domino Run uses `NR_KIT_PSX` (default `ds/engine/w3soft/psx`). Toolchains themselves are not in the repo.
