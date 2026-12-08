# ADR 0006: Vertical slice engine

Status: proposed, **the owner decides** (WP-0.5). Nothing in Phase 3 starts before this is answered.

**Options.**
1. **2D side-scroller on DS, `maker2d` engine (Somari Maker).** Already has a level format (`Slot`), an in-ROM editor, user hero art in `NRGDATA1` (`MKH9`) and a regression bot (`ds/tools/makerbot.py`). The slice only adds the studio side. It is a stated 2D game, so it fits the rule that DS games are 3D unless stated.
2. **`moonlight3d` (3D).** Closer to the 3D-first preference, but there is no bot yet, so the slice would also have to build the test harness.
3. **Mini platformer on GB/GBC/NES/GBA** (`mini/`). Already data-driven with a CLI (`mini-cli.js`), a 16-check emulator suite (`mini_e2e.py`) and story screens; but it is not a DS game.

**Recommendation.** Option 1.

**Consequences.** WP-2.4, 2.6 and 3.x target the chosen engine; the visual-logic interpreter (ADR 0003) lands there first.
