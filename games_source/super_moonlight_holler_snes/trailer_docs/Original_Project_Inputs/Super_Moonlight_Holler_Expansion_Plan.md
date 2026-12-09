# Super Moonlight Holler — Character & Systems Expansion Plan
**Project type:** ROM expansion / enhancement planning document  
**Target:** Existing SNES `.sfc` game, *Super Moonlight Holler*  
**Status:** Design plan; code-level implementation requires mapping the ROM's routines, dialogue format, data tables, and free space.

## 1. Project goals and guiding principles

1. Preserve the game's existing identity, pacing, art direction, music, and SNES-era presentation.
2. Expand character development and town relationships with original writing. Stardew Valley is a design reference for *depth and structure*, not for copying characters, dialogue, scenes, or plot.
3. Implement the requested mechanics with predictable, save-safe behavior.
4. Favor modular features and test each system before combining them.
5. Do not overwrite original content until its function and dependencies are understood. Keep a clean original ROM and a versioned patch workflow.

## 2. ROM reconnaissance and character identification

### Initial file observations
- Uploaded ROM filename: `super-moonlight-holler (1).sfc`
- File size: 2,097,152 bytes (2 MiB).
- The binary contains a printable internal title string resembling `SUPER MOONLIGHT HOLLR`.
- A quick printable-ASCII scan alone did not provide dependable NPC names or dialogue. SNES games commonly store text in custom character tables and/or compressed data; raw strings are not a reliable character roster.

### Required reverse-engineering steps
1. Confirm ROM header, mapping mode, checksum, reset vector, and whether the file includes a copier header.
2. Determine the text encoding/table and locate dialogue blocks; check for compression.
3. Identify NPC name strings, dialogue pointers, schedules, sprite IDs, portrait IDs, gift reactions, event flags, and marriage/relationship logic (if present).
4. Build a verified roster from the ROM: name, sprite/portrait, role, home/location, known dialogue, current event flags, and available story hooks.
5. Trace player movement, interaction, inventory, day/year clock, fishing state, shop transaction, save/load, and tool-use routines before changing them.
6. Map ROM free space and bank boundaries; note code/data banks and any limitations of the existing engine.
7. Produce a “current behavior” baseline and a test ROM before feature implementation.

**Important:** The NPC-specific story outlines below are intentionally written as a design framework. Do not assign them to named characters until their actual identities and existing characterization have been verified from the ROM.

## 3. Character development and relationship system

### Design reference principles (drawn from the supplied Stardew Valley guide)
The guide describes character arcs through marriage candidates and friendship/heart events, with personalities and family/community relationships revealed incrementally. It also describes gifts, social progression, town lore, seasonal/day-night ambience, and events that depend on conditions. Use these broad mechanics as inspiration while creating original content.

### Proposed relationship model
- Give each NPC a friendship value and relationship state, stored persistently.
- Gift reactions should depend on item category and character-specific tastes; avoid making every character respond identically.
- Relationship milestones unlock original dialogue, scenes, and optional quests.
- Dialogue should evolve by season, time of day, weather, current story flags, gifts received, and relationship level, with fallbacks to the original dialogue.
- Character arcs should include a personal goal, a complication, a meaningful choice or player support, and a visible outcome.
- Keep NPC voices distinct: vocabulary, sentence length, humor, emotional openness, and recurring concerns.
- Avoid cloning Stardew Valley character biographies, scenes, or dialogue. Create new character motives grounded in Moonlight Holler's existing setting.

### Event progression template (adapt per verified NPC)
- **First encounter:** establish voice, role, and one intriguing personal detail.
- **Early bond:** routine conversation and low-stakes favor reveal what matters to them.
- **Midpoint event:** expose a conflict or misconception; player response affects trust or later dialogue.
- **Growth event:** NPC takes an action themselves rather than only receiving player help.
- **Late arc:** resolution that reflects prior choices; relationship can continue to develop afterward.
- **Post-resolution dialogue:** recurring callbacks, changed schedules/behavior if supported, and relationship-specific responses.

### Character roster worksheet
Create one row per confirmed in-game NPC:
| Verified NPC | Existing role/voice | Personal goal | Conflict | Milestone event(s) | Ending/outcome | New dialogue locations |
|---|---|---|---|---|---|---|
| To be filled after ROM text/sprite mapping | | | | | | |

### Dialogue writing and integration
- Write short SNES-appropriate dialogue boxes; use a strong opening line and avoid overly long text blocks.
- Maintain a dialogue style sheet and character-specific voice guide.
- Add event scripts as data-driven scenes where possible.
- Reuse existing text box, portrait, animation, and event systems rather than creating a parallel engine.
- Ensure all new lines fit the original text encoding, box width, line count, and memory constraints.
- Track localization/encoding concerns and dialogue pointer integrity.

## 4. Player 1 mode: NPC-to-NPC marriage beginning Year 3

### Intended behavior
If the player has not married an eligible NPC by the start/trigger point in Year 3, eligible NPCs begin forming relationships and may marry each other. The player should not see all pairings happen at once.

### Proposed rules
- Activate only in **Player 1 / single-player mode**, as requested.
- Trigger once when the game enters Year 3, with a short introductory town dialogue or event.
- Define eligible NPCs and compatible pairings only after the actual roster and current story are mapped.
- Use a deterministic, save-persistent pairing system (save a seed or pairing decisions) to avoid pairings changing on reload.
- Stage relationship development over time: hints/dialogue → courtship event → engagement/transition → marriage state.
- Exclude the player's spouse, already-married NPCs, unavailable characters, and pairings prohibited by story logic.
- Preserve important NPC functions (shops, quests, schedules) after marriage; marriage must not make an essential service inaccessible.
- NPC marriage should not force the player into a relationship, remove player choice, or unexpectedly overwrite existing quest progress.
- Provide a setting or patch option to disable NPC marriage if feasible.

### Acceptance checks
- No NPC marriage begins before Year 3.
- Year 3 behavior occurs once and persists across saves/reloads.
- Existing player marriage remains unchanged.
- NPC schedules, shop availability, event flags, and save integrity remain valid.

## 5. Fishing animation overlay

### Feature
Add a fishing sprite animation that layers over the player character while fishing.

### Implementation approach
- Detect the engine's actual fishing state rather than relying only on the rod sprite or a button press.
- Create/identify fishing frames matching the player's palette, dimensions, and sprite layering.
- Overlay or substitute frames while the player is in the fishing state; keep the character's base sprite and position intact.
- Define transitions for cast, wait, bite, reeling/minigame, catch, failure, and cancel—only where the game has those states.
- Ensure the overlay does not obscure UI, rod/bobber, or important effects.
- Restore the normal sprite on all exits, including scene transitions, pause, death/knockout if present, and load.

### Acceptance checks
- Overlay appears only during fishing and is directionally correct.
- It animates without flicker, palette corruption, tile overflow, or sprite-limit artifacts.
- All cancel and failure paths restore the base animation.

## 6. Gifted jewelry worn by NPCs permanently

### Feature
When an NPC receives a qualifying jewelry gift, they visibly wear it for the remainder of that save/game.

### Data model
- Define jewelry item IDs and visual variants.
- Store each NPC's equipped gift jewelry ID and a persistent “accepted/visible” flag.
- If multiple jewelry gifts are allowed, define a clear replacement rule (recommended: newer accepted jewelry replaces the prior visible item; otherwise reject duplicates with dialogue).
- Track sprite/portrait rendering support for each NPC body/sprite style.

### Visual integration
- Draw jewelry as a sprite accessory layer aligned to the NPC's body/portrait, with priority rules relative to hair, clothing, and animation.
- Match palettes and pixel scale; ensure accessories do not break NPC animation.
- Provide distinct visuals for the available jewelry types if the art budget supports it.

### Acceptance checks
- Jewelry appears immediately after the successful gift response or next appropriate render.
- It persists through day changes, NPC schedule changes, scene changes, save, and reload.
- The correct NPC wears the correct item and replacement behavior is consistent.

## 7. Tool upgrade shop / upgrade functionality

### Feature
Ensure there is a usable location and fully functioning tool-upgrade workflow.

### Shop requirements
- Identify whether an existing blacksmith/workshop/store can be repurposed before adding a new location.
- Shop UI must show tool, current tier, next tier, cost, required materials, and expected effect.
- Upgrade transaction must validate funds and materials, deduct them exactly once, and set a persistent upgrade state.
- Define upgrade effects per tool: faster action, larger area, increased capacity, or ability to affect new obstacle tiers—based on what the current engine supports.
- Define upgrade duration/return process only if the game already supports time-based shop services; otherwise prefer a straightforward transaction.
- Handle missing materials/funds, full inventory, cancel, duplicate input, and save/load safely.

### Acceptance checks
- No currency/material duplication or loss on cancel/error.
- Tool tier persists after reload.
- Tool actions actually change according to tier; menu text alone is not considered functional.
- Shop remains accessible and NPC schedules remain valid.

## 8. Coffee: consumable with movement-speed buff

### Intended behavior
Coffee increases player movement speed temporarily. The supplied Stardew Valley guide states coffee provides a +1 Speed buff for 1m 23s real time in Stardew Valley; use this as a reference point, not as a literal conversion for Moonlight Holler.

### Proposed Moonlight Holler balance
- Coffee grants a clear, temporary movement-speed bonus.
- Duration should be calibrated against the game's real-time/in-game clock and movement engine; proposed initial tuning target: approximately 90 seconds of real time, subject to testing.
- Display an icon/timer if the existing UI can support it; otherwise provide a clear status indicator.
- Define whether multiple coffees refresh duration or extend it. Recommended: refresh duration, no stacking of speed magnitude.
- Coffee is consumed only on successful use; handle inventory and pause semantics.
- Ensure movement-speed changes do not disrupt collision, tile transitions, fishing, menus, scripted scenes, or NPC pathing.

### Acceptance checks
- Coffee measurably increases player movement speed and returns to baseline at expiry.
- Repeated use follows the defined refresh rule.
- Speed buff persists correctly across the intended pause behavior and does not corrupt save data.

## 9. Buyable bicycle: 4× base speed

### Feature and requested tuning
- Add a purchasable bicycle.
- Bicycle travel speed is **4× normal baseline movement speed**.
- Coffee is **2× baseline speed** in the requested balance, so bicycle speed is 2× the coffee-boosted speed.
- Resolve any ambiguity by treating these as explicit target multipliers: base = 1×, coffee = 2×, bicycle = 4×. (This makes coffee a stronger-than-Stardew-inspired buff; adjust only if user changes the intended tuning.)

### Purchase and use
- Add bicycle to a suitable shop with price, stock availability, and ownership persistence.
- Define whether the bicycle is an inventory item, equipment toggle, or mount state; recommended: owned item with a dedicated ride toggle.
- Add riding/dismount animation and collision behavior if the engine supports it; if not, use a simple sprite-state change and speed modifier.
- Dismount automatically in interiors, fishing, scripted scenes, menus, and restricted tiles.
- Prevent bicycle speed from multiplying again with coffee; recommended speed precedence: bicycle 4×, coffee 2×, normal 1×, with bicycle overriding coffee (not stacking to 8×).
- Ensure all collision and map boundaries remain safe at higher speed.

### Acceptance checks
- Bike purchase is paid once and ownership persists.
- Riding speed measures 4× base in controlled tile/time tests.
- Coffee speed measures 2× base.
- Riding with coffee remains 4×, not 8×.
- No clipping through walls, skipped triggers, or uncontrollable acceleration.

## 10. Farm storage chests purchasable at stores, each shop with distinct style

### Feature
Allow purchase and placement of storage chests on the farm. Different stores sell different chest designs.

### Proposed chest catalog (new original styles; final shop mapping subject to existing store roster)
- General store: simple wooden chest.
- Blacksmith/workshop: metal-banded industrial chest.
- Carpenter/building shop: carved timber chest.
- Specialty/rare vendor: decorative painted or ornate chest.

### Functional requirements
- Each chest has an item ID, art/sprite, shop source, price, capacity, and save record.
- Chests can be placed, opened, closed, moved, and removed with safeguards.
- Persist chest coordinates, style, inventory contents, and state.
- Prevent placement on occupied/blocked tiles, entrances, crops, NPC path nodes, or important triggers.
- Ensure chest contents cannot be duplicated through opening/closing, scene transitions, or save/load.
- If the engine has a limited inventory capacity, define whether chest capacity is fixed or tiered.
- Provide shop-specific descriptions and price/material balancing.

### Acceptance checks
- Every shop's chest has a visibly distinct style.
- Purchased chest is added/placed correctly.
- Contents and placement survive day transition and save/reload.
- Invalid placement is rejected safely.
- Multiple chests have independent inventories.

## 11. Items, stats, and gameplay economy

Use the attached Stardew Valley reference guide as a source for design patterns—not as a requirement to import Stardew's item list or exact values.

Potential Moonlight Holler additions:
- Coffee item with speed buff.
- Jewelry gifts that can be visibly equipped by NPCs.
- Bicycle purchase item and ride state.
- Multiple chest items/styles.
- Tool-upgrade tiers and required materials.
- Gift/event rewards tied to original character arcs.

For each new item, document:
- Item ID and name
- Sprite and palette
- Purchase/craft/gift sources
- Sell value (if applicable)
- Use/effect
- Duration/stat modifier (if applicable)
- NPC gift reaction rules
- Inventory stack rules
- Save persistence
- Acquisition and loss conditions

Avoid adding large numbers of items before the item table, inventory rules, and save format are understood.

## 12. Save data, technical safeguards, and patch management

- Keep an untouched source ROM and a separately named working ROM.
- Use a patch format (e.g. IPS/BPS) for distribution rather than redistributing copyrighted ROM contents.
- Back up save data and document version compatibility.
- Allocate new save fields for NPC relationships, marriage pairings, jewelry appearance, tool tiers, coffee timer, bicycle ownership/state, chest records, phone ownership/installation, phone call cooldowns and branch flags, Battlefield Highway/Alexander Road unlocks, adjacent property ownership, family age stages and farm succession, and local Player 2 join/session state where appropriate.
- Add versioning or migration logic for older saves if the current engine has a save structure.
- Confirm all new flags are initialized and reset correctly for new games.
- Check bank boundaries, pointer tables, free space, sprite/tile capacity, palette slots, and event/script limits.
- Keep a feature toggle/build option for riskier additions where practical.

## 13. Implementation order

### Phase 0 — Discovery and baseline
- Map ROM format, engine, text encoding, NPCs, shops, item tables, day/year state, fishing logic, save format, and free space.
- Produce a character roster and system map.
- Capture baseline behavior and create a clean backup.

### Phase 1 — Data and foundational systems
- Define new item IDs and stat/state records.
- Establish save extensions and safe initialization.
- Implement shared relationship/event flag infrastructure where absent.

### Phase 2 — Character storylines and dialogue
- Draft verified NPC voice sheets and original arc outlines.
- Implement milestone events and conditional dialogue.
- Test event flags and dialogue pointers.

### Phase 3 — Functional economy and tools
- Implement coffee, bicycle purchase/use, chest catalog/placement/storage, and tool upgrades.
- Test transaction integrity, speed, collision, and save persistence.

### Phase 4 — Visual features
- Add fishing overlay animation and jewelry accessory layers.
- Verify palettes, priorities, and sprite limits.

### Phase 5 — Player 1 social phone and local co-op
- Implement phone purchase/install, at-home call scheduling, personality-aware multiple-choice dialogue, and persistent outcomes.
- Prototype controller-2 detection and phone-triggered local join as a separate high-risk milestone.
- Confirm engine feasibility before committing to a full co-op implementation.

### Phase 6 — Expanded lakeside map and generational farm
- Build Battlefield Highway, Alexander Road, Alexander Farm, and the neighboring purchasable player parcel.
- Implement the four-season parcel unlock and long-term 18-year age/succession milestones.
- Validate calendar width, map data, NPC schedules, and save capacity.

### Phase 7 — Year 3 NPC marriage
- Implement eligibility, pairings, staged courtship, marriage, schedule changes, and persistent decisions.
- Regression-test Player 1 mode and existing marriage/quest states.

### Phase 8 — Integration and QA
- Test all features together and at boundary conditions.
- Balance prices, buff durations, dialogue pacing, and event triggers.
- Create release notes and a patch, with instructions for applying it to a legally obtained ROM.

## 14. Test matrix / definition of done

| System | Core tests | Edge/regression tests |
|---|---|---|
| Dialogue/story | Correct NPC, milestone, and original text | Wrong flag, text overflow, reload, seasonal fallback |
| Year 3 marriages | Player 1 Year 3 trigger and staged pairing | Married player, reload, unavailable NPC, shop/service continuity |
| Fishing overlay | State-based animation during fishing | Cancel, failed catch, scene transition, palette/sprite limits |
| Jewelry appearance | NPC wears gifted item | Day change, schedule change, reload, replacement/duplicate |
| Tool upgrades | Cost, materials, tier, actual tool effect | Cancel, insufficient funds, duplicate input, reload |
| Coffee | 2× base speed for defined duration | Refresh, expiration, pause, fishing/scene state |
| Bicycle | 4× base movement, buy once | Coffee while riding, collisions, interiors, blocked tiles, reload |
| Chests | Shop-specific art, placement, independent storage | Invalid tile, full storage, reload, repeated interaction |
| Home phone | Buy/install; calls at home with choice branches | Decline, cooldown, NPC personality gating, reload, non-home states |\n| Battlefield Highway / Alexander Farm | Lake-side route, side street, farm schedules and parcel unlock after four seasons | Map collision, calendar rollover, parcel boundaries, reload |\n| Family aging / succession | Stephen Jr. adulthood and Rebecca/Stephen grey hair at 18 years; farm handover | Year counter capacity, trigger exactly once, schedules and save/load over long time |\n| Local Player 2 join | Phone-triggered controller-2 join in Player 1 mode | Controller disconnect, pause/menu ownership, transitions, save safety |\n| Save system | New fields persist | Old save migration, malformed/missing flags, version compatibility |

## 15. Decisions still needed after ROM analysis

- Verified NPC roster and which are romance/marriage-eligible.
- Whether Year 3 marriage pairings should be fixed authored couples or randomized among approved candidates.
- Exact coffee duration and whether timer pauses in menus/fishing.
- Bicycle price, shop, and whether riding can be used indoors (recommended: no).
- Chest capacity, prices, and which existing shops sell which styles.
- Tool tiers, costs, and exact upgrades supported by the engine.
- Jewelry types, appearance art, and replacement rule.
- Which original character arcs should be expanded first.\n- Phone price/vendor, call frequency and cooldown.\n- Local co-op Player 2 inventory and camera behavior (subject to hardware/engine feasibility).\n- Battlefield Highway map size and access conditions.\n- Price and exact trigger anchor for the neighboring farm parcel after four seasons.\n- Whether the 18-year aging milestone is measured from a new game start or a family introduction event (recommended: from family introduction).

## 16. Source boundaries

**Supplied source:** `Stardew_Valley_Complete_Reference_Guide.md` from the uploaded Stardew Valley reference ZIP. It provides broad item/drink behavior, coffee speed reference, friendship/heart-event character-story framing, town lore, and day/night/event context.

**ROM observations:** file size and printable internal title string from a preliminary binary check. This is not a full disassembly or proof of NPC identities.

**Design proposals/inference:** the feature specifications, mechanics, acceptance tests, implementation phases, and character-arc template in this document. The phone/social-call feature, Battlefield Highway and Alexander family/farm details, four-season property unlock, 18-year aging/succession, and phone-triggered local Player 2 join are based on the user's newly supplied expansion requirements. They are proposals to be validated against the actual ROM engine and current gameplay.


## 17. Player 1 mode: purchasable home phone and NPC relationship calls

### Feature
In **Player 1 mode**, the player can purchase and install a phone in their house. When the player is home, NPCs may call. Calls offer multiple-choice conversation options that can deepen friendship and may lead to flirtation or upset depending on the NPC's established personality, relationship level, and current context.

### Purchase, placement, and availability
- Add a phone as a purchasable home furnishing from an appropriate store; choose the store and price after mapping the existing shop roster/economy.
- Phone ownership and installation persist in the save.
- Calls can be received only while the player is at home, as requested. Calls should not interrupt fishing, menus, scripted events, sleep transitions, or other critical actions.
- Define call windows and a cooldown to avoid excessive or repetitive calls. Calls should be conditional on NPC schedule, relationship, event flags, and availability.
- Add an answer/decline option; declining should generally not penalize friendship unless an authored character-specific event clearly establishes a consequence.
- The call UI should reuse existing dialogue boxes and choice menus if possible, with SNES-friendly short options.

### Conversation choice and personality response
- Each eligible NPC gets a personality response profile: warmth, humor, directness, sensitivity, romantic openness, and boundaries. These are narrative parameters, not real-world psychological claims.
- Choices may be friendly, curious, playful, flirtatious, dismissive, or boundary-respecting.
- NPC response outcomes may include friendship gain, no change, a flirtatious reply, awkwardness, or temporary upset. Outcomes must be authored per NPC and relationship state, not random punishment.
- Flirting is gated by compatibility, existing relationship status, and sufficient relationship progress. An NPC who is not interested should communicate this clearly and respectfully.
- Upset outcomes should be proportionate, have clear dialogue feedback, and recover through normal relationship play; avoid hidden, irreversible friendship damage from ordinary conversation.
- Calls can reveal personal stories, family history, ambitions, rumors, and follow-up event invitations. Use original Moonlight Holler writing; do not reproduce Stardew Valley dialogue or scenes.
- Store call/event flags so conversations are not repeated incorrectly, and allow a small pool of routine calls to recur with context-sensitive variations.

### Acceptance checks
- Phone can be purchased, installed, and persists after saving/reloading.
- Calls are received only at home in Player 1 mode and do not interrupt critical game states.
- Choice branches reflect each NPC's personality and relationship context.
- Friendly and flirtatious outcomes, as well as potential upset, have explicit authored conditions and feedback.
- Declining a call has no default friendship penalty.
- Call flags, cooldowns, and relationship changes persist correctly.

## 18. Expanded lakeside area: Battlefield Highway, Alexander Road, and Alexander Farm

### New area and geography
- Expand the playable world with a region named **Battlefield Highway**, positioned along the lake.
- Add a side street branching from Battlefield Highway named **Alexander Road**.
- Place **Alexander Farm** on Alexander Road. The household consists of Rebecca, Stephen, and their young son Stephen Jr.
- Treat these locations and residents as user-specified original content for the expansion. Integrate them with the game's established map style, tile scale, travel routes, NPC schedule format, and world lore.

### Rebecca, Stephen, and Stephen Jr. — character design requirements
- **Rebecca:** woman with dark brown hair, brown eyes, and very fair skin.
- **Stephen:** man with light brown hair, green eyes, and a medium beige skin tone.
- **Stephen Jr.:** their young son; begins as a child and grows into an adult after 18 in-game years.
- Rebecca and Stephen age over that timeline, with their hair turning grey. Their aging should be gradual or represented at meaningful age milestones, depending on sprite and data capacity.
- Keep their dialogue, family events, farm activities, and visual aging original and consistent with the requested family. Do not infer additional biography details unless developed as part of the story design.

### Alexander Farm operation and generational progression
- Alexander Farm is a functioning NPC-owned farm. Rebecca and Stephen run it during the early years, with routines, farm-related dialogue, and interactions appropriate to the existing simulation.
- At the 18-year in-game milestone, Stephen Jr. becomes an adult and takes over the farm operation. Rebecca and Stephen become grey-haired and transition out of the primary farm-running role while remaining present as family members/NPCs if the engine supports it.
- The handover should be represented through an authored event and visible schedule/role change, not merely a name or text flag.
- Persist the family age stage and farm leadership state in save data. The milestone must trigger exactly once and remain correct after reload.
- Age/time simulation must use the game's actual calendar/year counter. Confirm whether 18 years of game time is technically representable before implementation; if the current engine's year field is limited, extend it safely and test all systems that rely on the year value.

### Player property expansion beside Alexander Farm
- After **four seasons of gameplay** (one full in-game year, assuming the existing calendar defines four seasons per year), unlock the opportunity to purchase the property adjacent to Alexander Farm.
- This neighboring parcel expands the player's farming operations. It should have its own purchase event, price/terms, map boundaries, farmable tiles, entrance/connection, and save state.
- The purchase prompt and availability should be tied to elapsed seasons since the relevant start point, not to an ambiguous date. Confirm whether “four seasons” means from a new game start or from reaching Battlefield Highway; default design interpretation: four seasons after the area/property becomes available.
- Keep Alexander Farm's NPC parcel distinct from the player's purchasable adjacent property; prevent ownership flags or placement data from overlapping.
- Once purchased, the adjacent farm should be functional: planting, watering, harvesting, tool usage, chest placement, and any existing farm routines supported by the engine.

### Map, NPC, and technical implementation
- Map Battlefield Highway and Alexander Road with clear landmarks along the lake, route connections, collision maps, entrances, and room/area transitions.
- Add NPC schedule routes and home locations for Rebecca, Stephen, and Stephen Jr.; schedule transitions must be safe across seasons and age stages.
- Create family-specific dialogue/event content for farm life, the child's growth, the parents' aging, and the eventual handover.
- Add sprite stages for Stephen Jr. (child/adult) and Rebecca/Stephen (original/grey-haired). Reuse base sprites where possible with palette or hair edits while maintaining recognizability.
- Check tile/map storage, ROM bank and pointer limits, sprite tile/palette capacity, save-data size, and event script limits before finalizing the area.

### Acceptance checks
- Battlefield Highway is reachable and visibly lakeside; Alexander Road branches from it and leads to Alexander Farm.
- Rebecca, Stephen, and Stephen Jr. match the stated appearance and family relationship.
- Four-season unlock makes the adjacent player property purchasable at the intended time and never earlier.
- Player property and Alexander Farm are distinct, functional, and save-safe.
- After 18 in-game years, Stephen Jr. is an adult, Rebecca and Stephen are grey-haired, and the farm leadership handover occurs once.
- Calendar rollover, schedules, dialogue, map transitions, crops, inventory, and save/load remain stable over the long timeline.

## 19. Player 1 mode: local second-player join via the home phone

### Feature
After the player purchases the home phone, Player 1 mode should allow a second controller to be plugged in and used to join a two-player session from the phone interaction inside the player's house.

### Join flow
1. Player 1 interacts with the installed phone at home.
2. A phone menu offers a **“Invite local player” / “Connect Player 2”** option.
3. The game checks for a connected second controller and displays a join prompt.
4. Player 2 presses the designated confirm/start input on controller 2 to join.
5. The game transitions to local two-player play using the supported shared-screen or split-screen format. Prefer shared-screen if the existing engine/camera can support it.
6. Provide a clear leave/disconnect flow that returns to single-player without corrupting Player 1's progress.

### Technical requirements and constraints
- This is a local couch-co-op feature, not online multiplayer.
- The second controller join is initiated specifically through the phone while at home and only after the phone has been purchased.
- Map controller polling, input ownership, player sprite allocation, camera behavior, collision, inventory, and save handling before implementation.
- Define Player 2's identity, spawn point, movement, interaction permissions, and whether Player 2 can access Player 1's inventory or use a separate inventory. Recommended initial design: separate player control/inventory state if engine capacity permits; otherwise document a shared inventory clearly.
- Avoid allowing Player 2 to accidentally change Player 1's marriage, save slot, property ownership, or major story choices without explicit confirmation.
- If the original game is single-controller by design, confirm whether the SNES hardware/controller input and game engine can reliably support a second controller without major engine restructuring. Treat this as a high-risk technical feature until verified.
- Ensure pause/menu control ownership is clear; prevent both controllers from fighting over a single menu cursor.
- Do not claim it is implemented until a test ROM demonstrates controller-2 input and stable two-player behavior.

### Acceptance checks
- Phone purchase is required before local Player 2 join is offered.
- The join prompt is activated from the home phone in Player 1 mode.
- Controller 2 is detected and can control Player 2 independently.
- Player 1's save and story progress remain intact after Player 2 joins/leaves.
- Disconnect, pause, map transitions, collisions, and save behavior are stable.

