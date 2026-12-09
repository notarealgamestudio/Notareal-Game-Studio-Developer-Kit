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
- Allocate new save fields for NPC relationships, marriage pairings, jewelry appearance, tool tiers, coffee timer, bicycle ownership/state, and chest records.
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

### Phase 5 — Year 3 NPC marriage
- Implement eligibility, pairings, staged courtship, marriage, schedule changes, and persistent decisions.
- Regression-test Player 1 mode and existing marriage/quest states.

### Phase 6 — Integration and QA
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
| Save system | New fields persist | Old save migration, malformed/missing flags, version compatibility |

## 15. Decisions still needed after ROM analysis

- Verified NPC roster and which are romance/marriage-eligible.
- Whether Year 3 marriage pairings should be fixed authored couples or randomized among approved candidates.
- Exact coffee duration and whether timer pauses in menus/fishing.
- Bicycle price, shop, and whether riding can be used indoors (recommended: no).
- Chest capacity, prices, and which existing shops sell which styles.
- Tool tiers, costs, and exact upgrades supported by the engine.
- Jewelry types, appearance art, and replacement rule.
- Which original character arcs should be expanded first.

## 16. Source boundaries

**Supplied source:** `Stardew_Valley_Complete_Reference_Guide.md` from the uploaded Stardew Valley reference ZIP. It provides broad item/drink behavior, coffee speed reference, friendship/heart-event character-story framing, town lore, and day/night/event context.

**ROM observations:** file size and printable internal title string from a preliminary binary check. This is not a full disassembly or proof of NPC identities.

**Design proposals/inference:** the feature specifications, mechanics, acceptance tests, implementation phases, and character-arc template in this document. They are proposals to be validated against the actual ROM engine and current gameplay.

