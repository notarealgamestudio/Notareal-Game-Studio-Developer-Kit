# Cosmos Keeper - Stage I: CELL (finished campaign)

Built 2026-12-02. This is the first stage of the evolution game as a **complete playable DS game**, not the old one-pool prototype.
ROM: `artifacts/cosmos_keeper_stage1/cosmos_keeper_stage1.nds` (DS-only header, 312 KB). Source ships beside it.

## What the player gets
Title (NEW GAME / CONTINUE) -> prologue card -> six levels, each with a story card in and out -> a workshop between levels where
newly unlocked parts appear -> the Leviathan boss -> ending card and results screen (DNA, time, losses, rank) -> PLAY AGAIN.

| # | Level | Goal (x CELL goal 24) | What is new |
|---|-------|-----------------------|-------------|
| 1 | Tide Pool | 48 | algae, drifters, one slow hunter (10 damage) |
| 2 | Reef Shallows | 62 | currents push you sideways; two hunters; shell + eyespot unlocked |
| 3 | Kelp Forest | 76 | kelp patches: a cell inside one cannot be tracked; antenna + spikes unlocked |
| 4 | Open Sea | 91 | strong currents, four hunters; toxin unlocked |
| 5 | Deep Vents | 105 | toxic vents burn, algae grows thick around them; shock unlocked |
| 6 | The Abyss | boss | the Leviathan (14 hp, lunges every ~3 s, bite 24); toxin or shock required |

Controls: drag on the bottom screen to swim toward where you touch (D-pad also swims), B / Y / the STING button fires toxin or shock
(or bites prey with a jaw), START opens the workshop. Eating algae gives 1 mutation point, prey 6, hunters 4. Food (energy) drains
all the time and plants/prey refill it; a fed cell slowly heals; at 0 food you lose health. Plants regrow after 10-14 s, prey after 10 s.
Losing a level offers TRY AGAIN or WORKSHOP; the build is kept.

## Where everything lives (all editable source)
- `engine/godsim/source/cellcamp.h` - **the campaign data**: level table (goal %, plants, prey, hunters, hunter HP, current, vents, kelp,
  boss, water colours, vent/kelp positions), all story text, `CELL_UNLOCK` (the level each part opens at). Change a number, rebuild.
- `engine/godsim/source/cellgame.h` - the game: pool simulation, hazards, boss AI, workshop with locks, cards, results, ending, save.
- `engine/godsim/source/cell.c/.h` - the tested rules (parts, stats, damage, save record). Unchanged format.
- `engine/godsim/source/main.c` - boot, title, input, draw loop (bottom screen repaints only when something changed).
- `kit/nrcell.js` writes the 48-byte `CELL` section (starting build, goal, plant/prey counts, drain) into the ROM; the shipped ROM has the
  default section baked in (`NRKit.patchROM` + `NRCell.build`). The goal in that section scales every level.

## Editing the campaign without code (no-code path)
The editor's Cosmos tab has a **Campaign: the six levels** card: a tab per level with name, goal %, algae, prey, hunters, hunter HP, current,
vents, kelp, water colours, vent/kelp positions and the story lines in and out, a live preview, validation, **Export Stage I ROM** and
**Reset**. It writes a `CLVL` section (3076 bytes: version, 6 records of 512; layout in `cellcamp.h` and `kit/nrcell.js` `C.packCampaign`)
beside `CELL`. The engine starts from the built-in table and overlays `CLVL`, clamping everything, so a hand-edited or damaged section cannot
overrun an array. Not yet editable on screen: the prologue/ending text, the part unlock levels and the Leviathan's numbers (all in `cellcamp.h`/`cellgame.h`).
Tests: `tests/test_cell_campaign.js` (24, compiles the engine's unpack with `cc` and round-trips the kit's bytes, incl. hostile 0xFF input) and
`tests/cell_campaign_editor_e2e.py` (8, real browser: edit on screen -> export -> text inside the .nds). A ROM with an edited level 1 goal was also
played in DeSmuME (cleared at the edited goal of 4).

## Save
`<rom>.sav` next to the ROM via `fatInitDefault()` (needs a DLDI/SD card; emulators without a FAT card play without saves).
It is the tested 48-byte cell record; the campaign position rides in the 16-bit mutation field (`level << 12 | total DNA`).
Host-tested: `tests/test_cell_c.c` (60 checks, includes the position round trip and the data sanity of cellcamp.h).

## How it was tested (and what was not)
- Built with BlocksDS `make` in `engine/godsim`; a real DeSmuME run with an emulated stylus bot (`tools/cellbot.py`) that reads game RAM,
  taps the workshop buttons, advances cards and fights: it cleared all six levels and the Leviathan to the ending screen with 0 deaths
  (the bot is better than a first-time player, so the campaign is about 4 minutes for it; expect 8-15 for a person).
- Losing, TRY AGAIN, locked parts, kelp hiding, vents, currents and the boss were all seen in screenshots/RAM traces.
- NOT verified: real DS hardware, saving to an SD card (no FAT in the emulator), feel/difficulty with a human player, sound balance.

## 2026-12-07: the open sea (made to play like Spore's cell stage)
Steve's report: the cell stage was one small square on the wrong screen. Now:
- **The pool is on the touch screen.** Tap anywhere in the water and the cell swims to that spot and keeps going until it gets there
  (hold to steer continuously; the D-pad also steers). EDIT (bottom left) opens the workshop; STING (bottom right) appears once the cell has
  toxin or shock (B / Y also fire). Thin bars along the top of the touch screen: health, food, mutations (or the Leviathan's health).
- **A vast ocean.** Each level is a 1024 x 768 sea (16 screens) with a camera that keeps the cell centred and dark rock at the edges.
  The level table still uses one-screen numbers; the engine scales vent and kelp positions x4 and puts 4x the algae, 3x the drifters and
  2x the hunters in it. Three depth layers: giant silhouettes drifting in the dark below (a third of your speed), specks, plankton.
- **The top screen** is the HUD plus a sonar map of the whole sea. It only shows what is inside your sense range (eyes and antennae widen
  it); the Leviathan, vents, kelp and part shards always show.
- **Spore rules:** a filter mouth eats algae, a jaw eats meat (a mixed mouth eats both); every dead cell breaks into meat chunks that drift
  and rot; a jaw bites what it swims into; hunters come in sizes, and the ones you have outgrown turn pale, flee, and become food;
  glowing meteor shards unlock a workshop part early (they come back each level until the part opens by level).
- Food drain is half the old rate because food is spread over sixteen screens (the bot starved at the old rate).
- Speed: 60 fps in DeSmuME. The top HUD is drawn in three slices on three frames straight into VRAM (no 98 KB copy), and `rect()` uses
  32-bit stores. A bug from that change (an empty clipped span still wrote one pixel past the buffer and corrupted `clevel`) was caught by the
  bot and fixed: `rect()` returns when the clipped width or height is 0.
- **The shipped ROM now holds all five stages** (CELL + SPOR sections in one data block; `tools/build_cosmos_keeper.js`). The earlier zip's
  README said the later stages were in the ROM; that was wrong (it was CELL only). Clearing Stage I offers CONTINUE: STAGE II.
- Tested: `tools/cellbot.py` (now taps world target minus camera) cleared all six levels in DeSmuME; `tests/test_cosmos_ocean.js` (12).
  Not tested: real hardware, the humanoid mode (still the old screen layout), the studio's in-browser Stage I preview (still the one-screen pool).

## Problems hit (for Joy)
- Frame rate: the first build ran 20-30 fps in DeSmuME. Cause: full repaint of both 256x192 screens plus two 98 KB DMA copies per frame.
  Fix: 32-bit stores in `grad()`, clipped `rect()` and `glyph()` fast paths, and the pool's bottom screen only repaints when a number or
  message changed (or on a touch edge) and skips its DMA copy otherwise -> ~56 fps. Also added `DC_FlushRange` before each `dmaCopy` (real
  hardware data cache; the emulator does not need it).
- Soft-lock risk: the old prototype never regrew food, so a level could become unwinnable. Plants and prey now respawn.
- Balance: plant-only play starved (400 energy per plant vs 7 drain per frame); plants now give 700 and prey 1000. Level 1 and 2 hunters are
  deliberately slower than the cell and bite for 10.
- Touch overlap: STING/WORKSHOP buttons used to sit in the swim area and fired when the stylus started a swim; they are now a bottom strip
  and steering ignores touches below y=164.
- Test-bot lessons: a bot that walks into hunters without a weapon dies forever (that was the bot, not the game); a flee target needs
  hysteresis or it oscillates; emulator cycles are frames only when the game holds 60 fps - measure with a loop counter (`cdbg_loops`).
