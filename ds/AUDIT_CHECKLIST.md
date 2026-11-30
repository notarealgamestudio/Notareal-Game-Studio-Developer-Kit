# Audit: what was asked vs what the kit does (honest)

Legend: DONE = works and tested here; PART = exists but incomplete; MISSING = not built.

## Friendship Bracelets (bracelet handoff)
- DONE 8 districts (some unlock by reputation), 52 NPCs, 8 social circles, 7 relationship stages with trust/liking/tension, daily NPC schedules
- DONE 305 components, 150 patterns, 28 jewelry types in 4 tiers, pattern detection and quality score (grades Rough..Masterwork)
- DONE touch-style designer (top 3D preview, bottom workbench; pointer/stylus or D-pad), naming, pricing, remix
- DONE business ladder (bedroom, stall, kiosk, boutique, designer, brand), staff, rent, commissions, rivals, contests, calendar (4 seasons), home upgrades, 8 chapters, 8 endings
- DONE NPCs remember and wear what you gave them
- PART hero customization (skin, hair, colour, shirt, trousers, glasses); NPC bracelet is an approximate bead ring; no audio
- MISSING DS port of this game (PC / Xbox / desktop only)

## Editor organisation (Master Plan)
- DONE grouped nav: Project / World / Assets / Game Studio / Test / Research; Game Studio shows only tools for the current game type (no Fighting tab for a jewelry sim)
- PART per-game-type studios: the type-specific tabs are filtered, but each type does not yet have its own full studio panel
- PART built-in testing: Test play button runs the game in the desktop window; no emulator-style device profile panel for the RG DS Plus yet

## Open-world Fallout-style RPG, warfare as open world, first/third person
- DONE rpg3d engine (SPECIAL, perks, VATS-style targeting, companion, radiation, dialogue checks, barter, quests); PART: no factions/endings, no save, no vehicles
- PART warfare3d is a large first-person map; third-person toggle and drivable vehicles not added
## Skate engine replacement + Glorified Crew
- DONE PC / studio skate engine is 3D (third-person course, rigged skater and board, rails, ledges, gaps, flips, grabs, grinds, manuals, specials); the old side-view engine code was removed, not just left unused
- DONE four-level Tony Soprano Pro Skater: Glorified Crew campaign in the engine: North Caldwell, Satriale's, Bada Bing and Waste Management, with story cards, gabagool pickups, Bada Bing hoors and the crack-ho shooter
- DONE editor controls and project persistence for the campaign, levels, story cards and seven-card combo coach
- DONE DS bottom screen: the engine was rebuilt with BlocksDS and draws the seven coach cards from SKCH; booted in DeSmuME
- DONE the DS ROM packs all four Glorified Crew levels (SKLV) and advances North Caldwell > Satriale's > Bada Bing > Waste Management with A after a run; the built ROM is ds/build/glorified_crew.nds
## Presets from research
- PART presets/design_refs.json records the research; presets not yet generated from it
