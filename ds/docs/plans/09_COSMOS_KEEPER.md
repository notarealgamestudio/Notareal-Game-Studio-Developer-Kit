# Cosmos Keeper (evolution game, DS): polish plan

Sources distilled: `docs/COSMOS_KEEPER_STAGE1.md`, `docs/COSMOS_KEEPER_M1.md`, `docs/ROM_STATUS.md` §C, commits 2026-12-07
("Play all three Stage I life modes on the DS", "Carry a cleared Stage I cell into Stage II", "Play the evolution's four later
stages in the god-sim ROM"). Owner intent (memory): Freebuff logged plans for an evolution game (Cosmos Cell then later stages); he
wants it worked into the kit.

## 1. What exists now
- **Stage I CELL**: finished 6-level campaign ROM `artifacts/cosmos_keeper_stage1/cosmos_keeper_stage1.nds` (312 KB, DS-only header):
  Tide Pool (goal 48), Reef Shallows (62; currents; shell + eyespot), Kelp Forest (76; kelp hides; antenna + spikes), Open Sea (91;
  4 hunters; toxin), Deep Vents (105; burning vents; shock), The Abyss (Leviathan 14 hp, lunge ~3 s, bite 24; toxin or shock
  required). Title NEW GAME / CONTINUE, prologue, story cards, workshop with unlocks, results (DNA, time, losses, rank), PLAY AGAIN.
  Controls: drag on the bottom screen to swim (D-pad too), B/Y/STING fires, START workshop. Algae 1 point, prey 6, hunters 4; food
  drains, plants regrow 10-14 s, prey 10 s. Eleven parts in six slots, eight max, name ≤ 15, 8 colours, 4 patterns.
- Data: `CELL` 48 bytes, `CLVL` 3076 bytes (6 × 512) editable in the Cosmos tab (Campaign card); `cellcamp.h`, `cellgame.h`,
  `cell.c/.h`; save `<rom>.sav` via `fatInitDefault()` (SD only).
- Life modes (engine source): CELL, NUDIBRANCH (every body eaten keeps an ability), HUMANOID (sperm → womb → creature).
- Stages II-V (Creature / Tribe / Civilization / Space): `spore.c` (roads, conversations, trust/allies, stage advance, 256-byte save),
  `sporegame.h`, `SPOR` section from `kit/nrspore.js`; Stage I cell → Stage II creature via `evolve.c` (brute / bird / quadruped /
  biped). Commits on 2026-12-07 say the god-sim ROM now plays the four later stages — verify the shipped `engine/godsim/nr_godsim.nds`.
- Tests: `test_cell_campaign.js` (24), `cell_campaign_editor_e2e.py` (8), `test_cell_c.c` (80), `test_cell_modes.js` (31),
  `test_evolution_handoff.js` (67), `test_evolve_c.c` (24), cellbot cleared all six levels with 0 deaths (~4 min bot; 8-15 min person).
- Fixed: 20-30 fps → ~56 fps (dirty bottom repaint, fast paths, `DC_FlushRange`), food regrowth soft-lock, balance (plants 700,
  prey 1000), touch overlap (buttons in a bottom strip; steering ignores y > 164).

## 2. Gaps
Hardware, SD saving, human difficulty, sound balance unverified; prologue/ending text, unlock levels, Leviathan numbers not editable
on screen; the twelve-era game (GSDT) still the default `ds_godsim` starter; Stages II-V depth and art unknown until played.

## 3. Polish plan
- **A.** Headless playthrough of the shipped god-sim ROM Stage I → V; screenshot each stage; record what is thin.
- **B.** Art: animated cell sprites by part, creature 3D models per body plan, stage backgrounds.
- **C.** Music per stage; sound effects for eating, stinging, evolving.
- **D.** Make the full campaign the starter; one save across stages.
- **E.** Kit: expose remaining text/numbers; stage editors for II-V.
- **Acceptance**: bot clears I-V; save/continue across stages on an SD image; owner device check.

## Status 2026-12-07 (execution)
Re-ran the Stage I bot (`tools/cellbot.py`) on the rebuilt `engine/godsim/nr_godsim.nds` with the Cell block patched in. At first it died 14 times on level 0. Cause found: the bot, not the game. `CObj` in cellgame.h gained a 12th field (`kind`, for Nudibranch mode) so each object is 48 bytes; the bot still read 44-byte records, so plant and predator positions were garbage and it steered at (2,1). Fixed the bot to read 12 ints / 48 bytes. Result (30 s of emulation at ~12,400 cycles): clean six-level clear, 0 deaths, ending reached, dna 399. Same ROM, same game. The artifact ROM `artifacts/cosmos_keeper_stage1/` still cannot be bot-run because its source Makefile does not link (no `main`); not changed. If a game struct changes again, update the bot's struct format with it.
