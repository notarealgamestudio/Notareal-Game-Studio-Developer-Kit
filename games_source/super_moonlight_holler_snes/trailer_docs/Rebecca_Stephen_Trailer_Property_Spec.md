# Rebecca & Stephen — White Single-Wide Trailer and Property Specification

## Design intent
Create a lived-in, modest rural Kentucky/Holler home for Rebecca, Stephen, and their
young son Stephen Jr. It should read clearly as a **white single-wide mobile trailer**,
not a conventional house. The visual language should fit Super Moonlight Holler's
existing SNES pixel-art scale, palettes, tile budget, and map collision conventions.

## Exterior — mandatory visual features
- Trailer: white siding/body.
- Roof: brown roofing tin (visibly corrugated/ribbed if the art budget allows).
- Trim: brown trim around corners, doors, and windows.
- The chicken coop sits beside the trailer.
- A fence encloses the chicken coop and connects/extends toward the trailer's front yard,
  making the coop-to-front-yard enclosure legible as one property boundary.
- Keep the front door and any path to it clear of fence segments, solid props, warp tiles,
  and NPC standing points.
- Use grounded rural details only where tile/memory budget allows: simple porch/steps,
  yard grass, path, coop, fence gate, and restrained clutter. These are optional embellishments,
  not mandatory geometry.

## Interior — user-authored spatial requirements
The interior should be a walkable, readable single-wide floor plan. Respect the user’s
left-to-right ordering and adjacency statements; do not silently replace it with a generic
house layout.

### Main left-to-right sequence
1. Bathroom at the left end.
2. Bedroom with a walk-in closet.
3. Laundry located in the hallway.
4. Kitchen with a back door.
5. Living room with the front door.

### Front-door / opposite-side relationships
- Just past the front door, and across from it, is another bathroom.
- To the right of the living room/front-door zone is another room.
- The walls have been cut out/opened to connect this zone to the trailer interior.
- At that opened connection, the passage immediately branches into a left door and a right door:
  - Left door leads to a bedroom.
  - Right door leads to the chicken-and-guinea-pig room.

### Chicken-and-guinea-pig room — mandatory contents
- Chicken incubator.
- Baby chickens (chicks) in a glass tank/enclosure.
- The chick enclosure includes a feeder and waterer.
- A floor mat with wood shavings/bedding.
- A guinea-pig grid/cage enclosure.
- The room must visually and spatially communicate that it is used for both chickens
  (including chicks/incubation) and guinea pigs.
- Props must not block movement, doors, interaction tiles, or collision-safe NPC paths.

## Suggested abstract layout sketch (not exact tile dimensions)

LEFT END                                                        RIGHT END
┌──────────┬─────────────────┬──────────────┬────────────┬───────────────────┐
│ Bathroom │ Bedroom +       │ Hall laundry │ Kitchen    │ Living room       │
│          │ walk-in closet  │              │ back door  │ front door        │
└──────────┴─────────────────┴──────────────┴────────────┴───────────────────┘

Near/across the front-door zone: second bathroom.
Beyond/right of living room: open-cut-through connector with immediate branches:
    LEFT DOOR  → Bedroom
    RIGHT DOOR → Chicken + guinea-pig room

This sketch is only an adjacency guide. Implement a map that preserves all listed
relationships and remains coherent at the game’s tile scale. If exact orientation
needs a clarification during map authoring, report the ambiguity and offer a preview
rather than changing the requirements silently.

## Gameplay / NPC behavior
- Rebecca, Stephen, and Stephen Jr should have authored home schedule anchors that
  place them in appropriate accessible zones; avoid door thresholds and solid props.
- Do not spawn an NPC in a narrow passage or on a warp/interaction tile.
- Interior doors should use the existing warp/area system only where appropriate.
- For local two-player mode, test both player spawn points inside the trailer and make
  sure a second player cannot obstruct the front/back exit or cause a repeated transition.
- The coop and animal-room props should be decorative/interactive only if their data
  and interaction functions are explicitly implemented. Do not imply a chick incubator
  system exists merely by drawing it.

## Art / technical constraints
- Follow current map and art generator architecture in the supplied source snapshot.
- Inspect `tools/maps.py`, `tools/world_art.py`, `tools/sets.py`, `tools/make_all.py`,
  and map serialization in `src/world.c` before implementation.
- Source-generated art and map definitions are the authoritative edits; regenerate
  `src/gen.h` / `data.asm` and assets using the documented build workflow.
- Keep BG ground and overlay objects in their correct layers; ensure walls, doors,
  coop/fence, room props and furniture have accurate property/collision values.
- Use palette colors consistent with current assets. Brown roof tin and brown trim
  must remain distinguishable from the white siding at SNES resolution.
- Audit tile IDs, graphics bank/ROM space, metatile properties, map dimensions,
  warp capacity, and asset allocation before adding new art.
- Use the newer .sfc build as behavioral reference for reported fixes: door-entry
  glitches, NPCs walking through walls, and corrected on-screen text. Do not
  overwrite or regress those fixes when rebuilding from the older source snapshot.

## Acceptance checklist
- [ ] Exterior reads as a white single-wide trailer.
- [ ] Brown roofing tin and brown trim are visibly represented.
- [ ] Coop is beside the trailer.
- [ ] Fence visibly runs/encloses from coop toward front yard; gate/path is usable.
- [ ] Front door, back door, and all interior doors are accessible.
- [ ] Main interior left-to-right sequence matches requirements.
- [ ] Bedroom walk-in closet is represented and accessible.
- [ ] Laundry is placed in hallway.
- [ ] Kitchen has a functional/accessible back door.
- [ ] Living room has the front door.
- [ ] Second bathroom is just past/across from front-door zone as specified.
- [ ] Open-cut wall/connector leads to immediate left and right door branches.
- [ ] Left branch leads to bedroom; right branch leads to animal room.
- [ ] Animal room shows incubator, glass chick tank, feeder, waterer, bedding mat,
      wood shavings, and guinea-pig grid.
- [ ] Collision: players and NPCs cannot walk through solid walls/fence/closed props.
- [ ] Warp transitions do not spawn players on blocked tiles or trigger loops.
- [ ] NPC schedules and co-op spawn positions are collision-safe.
- [ ] Rebuild output and source changes are documented; no untested fix is called complete.

## Required developer report
Return:
1. Changed source files and the role of each.
2. Screenshot/map preview (if available) of exterior and interior.
3. Tile and collision/property audit.
4. Warp endpoints and spawn cells.
5. Build result, toolchain version, and exact tests performed.
6. Explicit note about anything that could not be verified against the newer ROM.
