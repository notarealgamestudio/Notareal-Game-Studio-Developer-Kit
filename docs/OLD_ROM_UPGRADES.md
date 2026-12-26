# Older ROMs in the 24 December 2026 pack: not worked on in the last two weeks

List made 2026-12-24 for the owner. Cutoff: no git change to the ROM or its source since
10 December 2026 (more than two weeks). Dates are the last commit that touched the ROM or its source.
The pack is `downloads/Notareal_ROMs_all_updated_2026-12-24.zip`.

## Not touched for more than two weeks (15 games, 17 files)

| Game | Console | Pack file | Last change | State and where to start |
|---|---|---|---|---|
| Moonlight Holler | GB | `roms/GB/Moonlight Holler.gb` | 2026-11-24 | 512 KB build from `ds/engine/gb_moonlight/moonlight-holler.gb`. The upgrade plan (WP-7.19..7.21) says: farm, pigs, windmill, **no sound**. `games_source/moonlight_holler_gb` (a GBC life-sim with breeding, Dirt Road Brawler 2 and air hockey, imported 8 December) is a separate, richer source tree and its 64 KB MBC5 ROM is **not** the file in the pack. Needs GBDK-2020 to rebuild. |
| Hollow Chorus | GBA | `roms/GBA/Hollow Chorus.gba` | 2026-11-30 | `ds/engine/monrpg/games/hollow_chorus.gba`, the monster RPG engine. |
| Hollow Chorus 64 | N64 | `roms/N64/Hollow Chorus 64.z64` | 2026-11-30 | `ds/engine/monrpg/games/hollow_chorus.z64`, same engine. |
| Notareal Wrestling | PSX | `roms/PSX/notareal_wrestling_psx.bin` + `.cue` | 2026-12-06 | `ds/engine/wrestling64/psx/`. Open note: the 4th-gen N64/PSX renderer frame rate. |
| Notareal Wrestling 64 | N64 | `roms/N64/Notareal Wrestling 64.z64` | 2026-12-07 | `ds/artifacts/notareal_wrestling_64/`. Open note: frame rate and fixed-timestep match; rebuild needs libdragon. |
| Lakewood Run | GB, GBC, GBA, NES, SFC | `roms/<console>/Lakewood Run.*` (5 files) | 2026-12-08 | `ds/artifacts/lakewood_run/`. One game on five consoles: get to the Quick Mart before close, three levels (Steilacoom Blvd, Gravelly Lake, South Tacoma Way), story screens, music, extra life per 25 coins. Source is `source/lakewood_run.json` plus the mini engine and a PVSnesLib SNES engine; tested in emulators, audio not heard. |
| Convenience Store | GBC | `roms/GBC/Convenience Store.gbc` | imported 2026-12-08 | `games_source/convenience_store_gbc`. Store sim plus town, Chapter 1 story, three save slots, pause phone, gym and Last Daydream V; `EXPANSION.md` lists milestones 1-16. Needs GBDK-2020 to rebuild. |
| Goodwill | SFC | `roms/SFC/Goodwill.sfc` | imported 2026-12-08 | `games_source/goodwill_snes`, forked from the Super Moonlight Holler engine. Needs PVSnesLib to rebuild. |
| Hounds: Reloaded | SFC | `roms/SFC/Hounds Reloaded.sfc` | imported 2026-12-08 | `games_source/hounds_reloaded_snes`, 65816/SPC700 assembly with its own assembler, tools and test emulator in the folder. |
| Super Moonlight Holler | SFC | `roms/SFC/Super Moonlight Holler.sfc` | imported 2026-12-08 | `games_source/super_moonlight_holler_snes` (v3.1). The owner's original SNES source was uploaded 8 December; `snes/README.md` has the PVSnesLib rebuild steps. |
| Domino Run | PSX | `roms/PSX/domino_run.bin` + `.cue` | 2026-12-08 (source now the Mr. Domino 2 base, 2026-12-24) | `games_source/domino_run_psx`, now the base for No One Can Stop Mr. Domino 2: the first pass (title, five characters, SLOW/FAST, seven stage themes, 88-domino supply, pause, results, ending) is in `ds/artifacts/mr_domino_2/mr_domino_2.bin` + `.cue`; see `docs/MR_DOMINO_2_PLAN.md`. |

## Almost two weeks (last changed 11-12 December)

| Game | Console | Pack file | Last change |
|---|---|---|---|
| Get Away Drivers | N64 | `roms/N64/Get Away Drivers.z64` | 2026-12-11 |
| Bmac Goes to War | N64 | `roms/N64/BMac Goes to War.z64` | 2026-12-11 |
| Convenience Store 64 | N64 | `roms/N64/Convenience Store 64.z64` | 2026-12-11 |
| Cosmos Keeper | DS | `roms/NDS/Cosmos Keeper.nds` | 2026-12-12 |

## Touched in the last ten days (for comparison)

All ten DS games except Cosmos Keeper (Convenience Store DS 18 December, Friendship Bracelets 22,
ICW 22, Legend of Stevie 23, Memphis Sigil 22, Memphis Sigil - The Hollow 22, Moonlight Holler DS 16,
Somari Maker 18, Tony Soprano Pro Skater DS 22) and Tony Soprano Pro Skater N64 (20 December).

## Suggested order for the first pass

1. **Super Moonlight Holler GB** (oldest, no sound, planned WP-7.19..7.21) and check which GB source
   should be the shipped game.
2. **Lakewood Run** (all five console builds, easy to grow: levels, modes, endings).
3. **Hollow Chorus GBA and N64** (last touched 30 November, engine work only).
4. **Notareal Wrestling PSX and N64**.
5. The three SNES early-chat games (**Goodwill**, **Hounds: Reloaded**, **Super Moonlight Holler**) and
   **Convenience Store GBC**.

Every rebuild here would be unplayed until the owner tries it on the RG DS Plus or in an emulator.
