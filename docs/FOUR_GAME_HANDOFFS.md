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
| Cuddle & Color | PC / Xbox `coloring` engine with 10 tools (fill, brush, pencil, crayon, marker, pen, erase, stamp, glitter, eye dropper), 60 colours, 80 stickers, 12 backdrops, 10 frames, notebook and custom pages; DS `COLR` ROM is tap-to-fill. | Coloring tab edits pages, shapes, hints, backdrops, frames, custom page packs, mandalas, stained glass and the notebook. | DS remains fill-only (24 colours, no brush, stickers, backdrops or notebook). |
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

The built-in pack is 41 pages. New pages cover a puppy, hedgehog, frog, turtle, strawberry,
donut, tea party, mushroom, cozy bedroom, stationery, tiny bakery, snow day, fantasy garden, cloud
castle and picnic. All pages are original shape compositions. Custom pages, generated mandalas and
stained glass are unchanged.

The handoff's tool list is now complete. `kit/nrcolor.js` has ten tools - FILL, BRUSH, PENCIL (thin
hard line), CRAYON (wide, grainy), MARKER (broad and see-through), PEN (one pixel), ERASE, STAMP,
GLOW and EYE DROP (take a colour off the picture) - and 60 colours. The first 24 are the original
palette in its original order, because that is the table the DS ROM ships; an exported DS page maps
any of the newer colours to the closest of those 24. Stickers are a catalogue of 80 (20 hand-drawn
shapes in 4 colours each) placed with STAMP, then dragged to move, resized with `[` and `]`, and
removed with `D`. Each page can wear one of 12 backdrops and one of 10 frames. The notebook saves a
coloured picture with `G` and loads it back with `L`; saved pictures are kept in the project
(`P.coloring.notebook`), shown with thumbnails in the Coloring tab, and can be exported as JSON.
The DS `COLR` export still uses the same page data (shapes and hint colours only).

Test: `node ds/tests/test_color.js` (14 checks) plus `tests/color_rom_e2e.py` when DeSmuME is
available.

## What "fully customisable" still needs

1. **Overwatch**: build the hub, weapon rack/loadouts, mission select with replay variants, tactical
   map with flare placement, and the 12-15 mission campaign. The existing `military` engine is the
   place to add the hub and map; `warfare3d` is the 3D route.
2. **Cuddle & Color**: done - ten tools, 60 colours, 80 stickers with move/resize/remove, 12
   backdrops, 10 frames and the notebook. Still open: the DS ROM is fill-only, so brush, stickers and
   the notebook do not exist there.
3. **Bracelets**: the PC life sim already carries the handoff's social/business design. The missing
   piece is the DS 3D town; without the devkitARM/BlocksDS toolchain it cannot be built or boot-tested
   here.
4. **Berea**: replace or extend the generic 3D wasteland map with the generated Berea regions/maps,
   and add the 22-mission main story as playable objectives rather than editor data.
