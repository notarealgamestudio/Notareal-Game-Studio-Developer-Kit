# Tony Soprano Pro Skater - Glorified Crew

**DS and N64.** A Tony Hawk style 3D skater with a story.

## Screens (emulator captures)

![Tony Soprano Pro Skater - Glorified Crew frame 100](img/tony_soprano_pro_skater_glorified_crew_100.png)
![Tony Soprano Pro Skater - Glorified Crew frame 450](img/tony_soprano_pro_skater_glorified_crew_450.png)
![Tony Soprano Pro Skater - Glorified Crew frame 900](img/tony_soprano_pro_skater_glorified_crew_900.png)

## Build and source

Engine: `ds/engine/skate3d`. Build with `make` in that folder (BlocksDS for DS).

## Plan

[ds/docs/plans/01_TONY_SOPRANO_PRO_SKATER.md](../../ds/docs/plans/01_TONY_SOPRANO_PRO_SKATER.md)

## Performance

Bada Bing and the mall draw under the DS 60 fps vertex budget (10,240 vertices a frame): background NPCs use a cheaper body and are culled outside the camera view cone or beyond 26-28 m, the 3D letters use 5 layers and the skater head is 8x6 (WP-7.148). Per-frame vertices: North Caldwell 6,376, Satriale's 6,728, Bada Bing 8,584, Waste Management 7,024, mall 9,512 worst case / about 7,700 typical.

## Soundtrack (DS)

The DS ROM carries 13 MUSC songs: intro, menu and 11 level songs (the original nine-song soundtrack plus the four MIDI songs in `ds/tools/tony_extra_music/`). The bass-only Primus track was removed on 20 December 2026 (WP-7.159), and `NRMidi.stripBare` now drops any drums-only or one-instrument track from every music source.

## Skaters and unlockable levels (DS, WP-7.150)

Seven playable skaters: Tony, Junior, Paulie, Chris, Vito, Adriana (red tennis outfit) and Feech (brown and charcoal).
An unlockable skater replaces Tony in the level cut scenes. All gabagool in a neighbourhood unlocks the next skater
(Junior, Paulie, Chris, Vito). Each of those four skaters taking the first five levels (four neighbourhoods and the
mall) to the results screen opens one new level: Junior -> New Jersey State Penitentiary (drained pool bowl, coping
rails, WEIGHT BENCH GAP, snipers), Paulie -> Mountain Trail (sloped snow, logs and guardrails, poison ivy, INTERIOR
DECORATOR GAP with Chris in the SUV), Chris -> Movie Theater (CHRIS'S DEBUT screen, audience under MOVIE DEBUT GAP,
FILM REELS pickups), Vito -> Leather and Lace (leathermen, bar, stage, DANCE FLOOR bonus). When all four new levels are
open, Adriana and Feech unlock. The DS save is now v3 (9 levels, 20-bit skater progress, nine stats including SWITCH) and migrates v2, v1 and old saves.

## Movement improvements (WP-7.160)
The DS engine now has UP push, crouch-charge ollies (hold B longer for more pop), air attitude and R level-out, double-tap LEFT/RIGHT quick 180, lip release on all ramps, per-state camera rules (no turn at rest, speed distance, air lag, big-air pull-back/tilt), spine and hip transfers with R, switch stance with a +10% switch bonus and SWITCH stat, a staged bail chain, manual speed bleed, rail speed bleed and tighter fresh rail snap, and the DS movement values are editable in the studio (SKCF fields and editor rows). The N64 source has the same movement rules and passes the PC rule harness, but the shipped N64 ROM still uses the old engine binary (no libdragon build here); it reads the new data block.

## Building signs and wall rides (WP-7.163)
Building signs no longer flash or cut lines through each other: the camera far plane went from 180 GL units (1,125 m) to 24 GL units (150 m), so the DS depth step drops from 3.4 cm to 4.6 mm, and the sign boards and lettering are spread in layers 4-14 cm apart (landmark signs, level facade sign boards, the deck railing, the mall storefronts, the prison, leather club stage and pork store fronts and the club/pork boot scenes). Holding X in the air beside a building wall now starts a WALLRIDE (250 pts) along the wall, held 0.36 m from the face: nearest face of a solid box or prop at least 1 m long and 0.7 m above the skater; it rides along the wall, spins with X (NATAS), kicks off with B (WALLIE) and ends at a corner or when the 30-frame ride timer runs out. The arena side walls keep their old wall ride. In the headless emulator the facade, mall storefront, food court back wall and side wall rides all start and run; a 1 m planter and a concave corner do not lock.
