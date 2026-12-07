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
Re-ran the Stage I bot (`tools/cellbot.py`) on a Cell-patched `engine/godsim/nr_godsim.nds` (kit/nrcell.js default block) for 40,000 frames: it did NOT reproduce the earlier claim of a clean six-level clear with 0 deaths. It died 14 times and was still on level 0 (dna 167). The shipped `engine/godsim` ROM without a CELL block boots the twelve-era god-sim (mode 0 throughout), as the gaps list says. The artifact ROM `artifacts/cosmos_keeper_stage1/cosmos_keeper_stage1.nds` could not be run with the bot because its source Makefile does not link (no `main`; builds as nr_godsim) so no matching ELF exists for the RAM symbols. Needs: find out whether the bot or the game changed (frame-rate/DMA fixes changed timing), then re-establish a reproducible clear. Nothing else on this plan was changed.
