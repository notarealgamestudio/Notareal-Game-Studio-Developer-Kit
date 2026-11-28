# Four game handoffs: what exists, what changed, what is still open

Reference documents: `Berea_After_the_Fall`, `Friendship_Bracelets`, `Cuddle_and_Color` and
`Operation_Overwatch` developer handoffs (28 November 2026). This page records the actual state of
the kit against those plans. "Playable" means an engine and a way to start it exist; it does not mean
every content target is met.

## Status matrix

| Game | Playable today | Customisable today | Biggest remaining gap |
| --- | --- | --- | --- |
| Berea: After the Fall | PC / Xbox 3D `rpg3d` now consumes the Berea campaign data; small consoles run the 2D `W.berea` world; DS has the 3D `rpg3d` mode. | Berea tab: SPECIAL, factions, settlement grid, government, quests, regions/maps, NPC roster, cybernetics, real-game numbers; settlement and quests are now live in play. | The 3D world is the existing wasteland map, not 30-50 hand-built Berea maps; DS/N64/PSX are not boot-tested from this machine. |
| Friendship Bracelets | PC / Xbox 3D `life3d` town, people, relationships, jewelry bench, commissions, shop progression; DS `bracelet` ROM is a menu/bead-shop version. | Bracelet tab and life-sim data tables; jewelry parts, patterns, customers, business settings. | The DS ROM does not contain the 3D town or walk-around social sim; that needs a native DS 3D build, not a config change. |
| Cuddle & Color | PC / Xbox `coloring` engine with fill, brush, erase, stamps, glitter, 5 fill styles, undo and custom pages; DS `COLR` ROM is tap-to-fill. | Coloring tab edits pages, shapes, hints, custom page packs, mandalas and stained glass. | 41 built-in pages now, but the handoff's 8 tools, 60 colours, 80 stickers, 12 backgrounds, 10 frames and notebook/gallery are not all present; DS remains fill-only. |
| Operation Overwatch | PC / Xbox `military` campaign (4 missions) and zombie rounds; `warfare3d` large-map shooter for the 3D console route; DS routing is not a 3D Overwatch campaign. | Arcade tab edits mode, mission, rounds, health, colours; missions/weapons are data arrays. | Mission select/replay, weapon rack and saved loadouts, flare waypoint map, 12-15 missions, zombie maps/objectives and persistent records are not built. |

## Berea runtime (new)

`cfg.berea` (the Berea tab's data, attached automatically by the `survival_rpg` template) is read by
`rpg3d`. The Pip-Boy gains three tabs:

- **FACTIONS** - the eight factions and their current standing/attitude. Standing changes when quests
  are solved.
- **TOWN** - the 8x8 settlement. Donate caps, wait a day (runs the same `settleDay` simulation as the
  editor), build any of the 32 structures in the next free plot, and declare the new Berea once the
  government reaches stage 6.
- **OPS** - every example quest and each of its approaches. The approach's skill check uses the
  character's SPECIAL stats; success grants XP, caps and the approach's reputation changes.

`B` opens the Berea tabs directly. Settlement days also advance while exploring (one day per eight
in-game hours), so food, water, morale, population and government stage keep moving. The ending
screen comes from `NRBerea.endingFor`, so the human/machine/cure/warlord/caravan/holler outcomes all
depend on the campaign state rather than a fixed script.

Tests: `node ds/tests/test_rpg.js` (47 checks, including build, donation, simulation, quest and
ending) and `node ds/tests/test_berea.js` (67 data/rule checks).

## Cuddle & Color content

The built-in pack is now 41 pages. New pages cover a puppy, hedgehog, frog, turtle, strawberry,
donut, tea party, mushroom, cozy bedroom, stationery, tiny bakery, snow day, fantasy garden, cloud
castle and picnic. All pages are original shape compositions. Custom pages, generated mandalas and
stained glass are unchanged, and the DS `COLR` export uses the same page data.

Test: `node ds/tests/test_color.js` (14 checks) plus `tests/color_rom_e2e.py` when DeSmuME is
available.

## What "fully customisable" still needs

1. **Overwatch**: build the hub, weapon rack/loadouts, mission select with replay variants, tactical
   map with flare placement, and the 12-15 mission campaign. The existing `military` engine is the
   place to add the hub and map; `warfare3d` is the 3D route.
2. **Cuddle & Color**: add the remaining tools (pencil, crayon, marker, fine pen, eyedropper), expand
   the palette to 60, add the sticker catalogue plus move/resize/remove, backgrounds/frames and the
   notebook/gallery save.
3. **Bracelets**: the PC life sim already carries the handoff's social/business design. The missing
   piece is the DS 3D town; without the devkitARM/BlocksDS toolchain it cannot be built or boot-tested
   here.
4. **Berea**: replace or extend the generic 3D wasteland map with the generated Berea regions/maps,
   and add the 22-mission main story as playable objectives rather than editor data.
