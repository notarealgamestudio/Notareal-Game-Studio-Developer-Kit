# Claude Implementation Prompt — Trailer Property and Expansion Work

You are continuing development of the user's original SNES game, Super Moonlight Holler.
Use the attached source project as a source snapshot and the supplied .sfc as a newer
reference build. The ROM may contain later fixes not present in the source archive.

## First: establish a safe baseline
1. Inspect all included project files and the existing expansion handoff.
2. Preserve original source ZIP and reference ROM untouched; checksum both.
3. Identify build environment/toolchain and perform a baseline build if possible.
4. Compare build behavior with reference ROM where a suitable emulator is available.
5. Explicitly list source-vs-ROM gaps and avoid claiming equivalence without evidence.

## Highest priority: implement Rebecca & Stephen's property
Implement the detailed specification in `Rebecca_Stephen_Trailer_Property_Spec.md`.
Key required design:
- white single-wide trailer; brown roofing-tin roof; brown trim
- chicken coop beside trailer
- fence enclosure from coop toward front yard
- interior left-to-right: bathroom; bedroom with walk-in closet; laundry in hall;
  kitchen with back door; living room with front door
- a second bathroom just past/across from front-door zone
- to the right of living room another room, with cut-out/open wall connection and
  immediate left/right door branches: left bedroom, right chicken-and-guinea-pig room
- animal room includes incubator; baby chicks in glass tank with feeder/waterer;
  bedding mat with wood shavings; guinea-pig grid/cage

Do not replace the specified floor plan with a generic layout. If the directional/
adjacency phrasing cannot be translated unambiguously to the game's map coordinate
system, create a map preview and state the interpretation used.

## Source implementation practices
- Make changes in source inputs and generators (maps/art/tools) instead of only
  generated outputs.
- Inspect map blob serialization, metatile/property bits, warp data, NPC schedules,
  and actor collision code before placing the structures.
- Audit memory, tile IDs, bank allocation, generated data sizes, map capacities,
  and save format impacts.
- Preserve the newer ROM's reported improvements to door transitions, NPC wall
  collision, and on-screen text. Do not assume these fixes are present in the source ZIP.
- Ensure all door and backdoor warp points have safe destinations; prevent immediate
  retrigger loops. In local co-op, spawn both players on separate walkable cells.
- Do not claim gameplay behavior for an incubator, chick tank, guinea-pig grid,
  or other props unless an actual interaction/system is implemented. Visual props can
  be marked decorative in the report.

## Expansion handoff already included
The supplied `Claude_Expansion_Handoff.md` is the larger blueprint for signage,
NPC roster/relationship system, original items/food buffs, area expansion, and LAN
Netplay diagnosis. Treat that document as an existing plan; do not overwrite or
duplicate it. Prioritize trailer map/property and safe door/collision handling first,
then continue phased work.

## Deliverables
- Patch/source files and/or a clearly organized modified project ZIP.
- Exterior and interior preview images if tooling permits.
- Build output or exact build errors.
- List of files changed and rationale.
- Acceptance checklist with each item marked tested, untested, or blocked.
- Any uncertainty, especially mismatch with the newer ROM, clearly stated.
