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
