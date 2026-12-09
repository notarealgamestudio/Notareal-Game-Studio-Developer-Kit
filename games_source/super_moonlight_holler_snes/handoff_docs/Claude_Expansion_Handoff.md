# Super Moonlight Holler — Stardew-like Systems Expansion Handoff for Claude
**Source-grounded design + implementation specification | 2026-11-16**
**Goal:** Expand *Super Moonlight Holler* with farming-life town areas, NPC depth, relationship/marriage options, analogous-but-original items/food effects, business signage, and fix the observed two-console LAN Netplay Player 1/Player 2 desynchronization/control issue.

## Source files reviewed
This plan is informed by the supplied `Super_Moonlight_Holler_Expansion_Plan(1).zip`, `Stardew_Valley_Reference_Guide(1)(1).zip`, and source ZIP (`super-moonlight-holler-source(1).zip`). The ROM `.sfc` was also supplied, but a complete ROM-level NPC/text decoding was not established here. Names/roles below are grounded in source `tools/villagers.py` and `src/life.c`, `src/npc.c`, `src/player.c`, `src/world.c`, `src/main.c`, `src/game.h`, `tools/items.py`. The source game already has a working foundation: seasonal crops, fishing, forage, mine, town, beach, lake, desert, store/QuikStop/lounge/library/cottage/clinic/smithy/church/grange/cabin, NPC schedules/gifts/friendship/2-4-heart dialogue, single spouse/family data, skills, recipes/cooking, tools/upgrades, buses/minecarts, farm machinery, coop/chickens, guinea pig hutch, community bundles and shipping.

**Important:** Stardew Valley is a broad mechanics reference. Keep Moonlight Holler's names, sprites, character histories, dialogue, map designs and items original. Do not copy Stardew character biographies, exact dialogue, names, artwork or proprietary map layout.

# Part A — Existing Holler character roster and functional roles

The roster is the 16 entries explicitly present in `tools/villagers.py` (display names, birthday, schedule places, gift tastes). The schedule locations below are translated directly from that source; character services and romance suitability are design recommendations, not claims that the current code already supports them.

| Existing character | Present schedule / functional anchor | Gift loves (source list) | Design role to preserve / extend |
|---|---|---|---|
| Mamaw Pearl | Trailer, Town | Pumpkin pie, daffodil, pig fluff | Farm elder, land lore, pig care/tutorial, family memory |
| Hobbs | Store, Lounge | Gold bar, corn bread, hazelnut | General-store merchant; stock, economy, small-town gossip |
| Austin | QuikStop, Town | Holler Jolt, hot dog, melon | Convenience store clerk; snack/drink shop and daily town info |
| Ivy | Library, Town | Moonstone, amethyst, tulip | Librarian/researcher; museum/library collections, lore, recipes |
| Daisy | Cottage, Town | Ice cream, strawberry, quartz | Cottage resident; gardening/flower and home story |
| June | Cottage, Town | Fish stew, cauliflower, garlic | Cottage resident; cooking, seasonal food, household/community story |
| Wendell | Town, Grange, Lounge | Large egg, corn, hay | Rural/community character; Grange and animal/farm support |
| Old Gus | Lake, Cabin | Catfish, moon minnow, coffee | Fisher/cabin resident; fishing lore, bait/rod advice |
| Rosa | Lounge, Town | Wine, hot pepper, ruby | Lounge social anchor; drink menu, event/social story |
| Doc Marlow | Clinic, Town | Coffee, omelet, crystal fruit | Doctor; healing/recovery services and health-related quests |
| Hattie | Smithy | Gold bar, iron bar, spice berry | Smith; tool upgrades, smelting, geodes (confirmed in `src/life.c`) |
| Earl | Town, Grange | Wood, pancakes, melon | Rancher; coop construction and chicken purchase (confirmed `src/life.c`) |
| Jesse | Town, Beach, Lounge | Blackberry, pumpkin pie, amethyst | Beach/town traveler; beach fishing/forage, social quests |
| Lena | Mountain, Town | Sunflower, sweet pea, ruby | Mountain resident; mining/quarry resources, outdoor lore |
| Brother Amos | Church | Coffee, corn bread, tulip | Chapel resident; blessing system, community/story support |
| Big Jim | Lake, Lounge | Moon pie, corn, wine | Lake/lounging resident; fishing and festival/contest character |

## Marriageable NPC proposal (new feature; eligibility to be explicitly set)
Current code has a `fam_t` structure with one player partner and wedding/baby states (`src/game.h`, `src/family.c`), but this source review does **not** establish a fully implemented list of marriageable townsfolk. Implement an explicit `romance_eligible[]` table and do not implicitly make every NPC marriageable. Suggested first candidate pool for an authoring pass: **Austin, Ivy, Daisy, June, Wendell, Rosa, Hattie, Jesse, Lena, Big Jim**. Treat these as proposals only: Claude should inspect the character sprite/gender presentation, any source marriage flags/dialogue, and user intent before committing. Mamaw Pearl, Old Gus, Doc Marlow, Brother Amos, Hobbs and Earl are recommended as non-romanceable by default because their current roles read as family elder, elder fisherman, doctor, clergy, merchant or ranch service anchor; this is a creative recommendation, not a source constraint.

### Per-candidate marriageable story dossier template (must fill for each selected candidate)
- Identity: display name, pronouns, age-appropriate adult confirmation, occupation, home, daily schedule.
- Original lore: family background, private ambition, community tie, defining setback, local secret or cherished memory.
- Personality/voice: cadence, vocabulary, humor, emotional openness, boundaries.
- Gift categories: 3 loves, 3 likes, 3 dislikes (retain existing exact tastes from `tools/villagers.py`; expand only via new item IDs).
- Friendship/romance flags: friendship points, dating state, event seen bits, wedding pending/married, spouse room/house schedule if implemented.
- Milestones: meet; 2-heart scene; 4-heart scene; 6-heart conflict/choice; 8-heart resolution; dating/10-heart commitment; wedding; post-marriage daily lines. Existing source heart dialogue is at 2,4,6,8 hearts; use the same structure, but write original scenes.
- Event design: trigger requirements (area, time, season/weather, relationship), one-shot flag, escape route, co-op safety, save persistence, event outcome.
- Functional change after marriage: keep business/clinic/smithy/church/Grange access stable; do not remove essential shop service from schedule.
- QA: event triggers once; no duplicated marriage; gift daily limit; birthday multiplier; season/time fallback dialogue; no softlocks.

### Original lore seeds (expand and make personal; these are new story pitches)
- **Austin:** convenience clerk who once wanted to run a roadside music booth; works late shifts and collects local stories from travelers.
- **Ivy:** library caretaker who catalogues oral histories and fears the Holler's oldest records may be lost.
- **Daisy:** cottage gardener trying to restore a flower patch her family abandoned.
- **June:** gifted cook with a family recipe notebook whose missing pages connect to town memories.
- **Wendell:** Grange organizer torn between tradition and making the gathering welcoming to newcomers.
- **Rosa:** lounge host who built a chosen-family community, while privately planning to leave town and study hospitality.
- **Hattie:** smith whose craft is a family legacy; wants to create one signature tool rather than just repair everyone's gear.
- **Jesse:** beach wanderer and amateur naturalist, discovers tide-pool clues about a local legend.
- **Lena:** mountain forager/miner who wants to map safe trails and protect rare Holler plants.
- **Big Jim:** lake angler and festival storyteller, hides a gentle, sentimental side behind tall tales.
These pitches must be checked against existing story dialogue and can be altered to fit established characterization.

# Part B — Areas, businesses, signage, NPC interaction points

## Existing named area/business anchors (do not create duplicates blindly)
| Area/building | Current function or likely code anchor | Business sign text to render outside |
|---|---|---|
| Town | town plaza, NPC schedules, festival and interaction space | `MOONLIGHT HOLLER` / `TOWN SQUARE` wayfinding |
| Store (Hobbs) | shopping interface | `HOBBS' GENERAL STORE` |
| QuikStop (Austin) | snack/drink shop | `AUSTIN'S QUIKSTOP` |
| Lounge (Rosa/Gus/Jim etc.) | food/drink and social hub | `THE MOONLIT LOUNGE` |
| Library (Ivy) | library/museum counter, artifacts/research | `HOLLER LIBRARY & ARCHIVE` |
| Clinic (Doc Marlow) | clinic interaction anchor | `DR. MARLOW — CLINIC` |
| Smithy (Hattie) | buy, tool upgrades, smelting, geode cracking | `HATTIE'S SMITHY` |
| Grange (Earl/Wendell) | coop/ranch and community bundles | `HOLLER GRANGE` / `RANCH & CO-OP` (separate if map permits) |
| Chapel (Brother Amos) | chapel NPC and blessing | `HOLLER CHAPEL` |
| Cottage (Daisy/June) | residential / NPC home | `DAISY & JUNE'S COTTAGE` (use only if they share it in map lore) |
| Cabin (Old Gus) | lake cabin/fisherman home | `OLD GUS' LAKE CABIN` |
| Beach / Driftwood Beach | beach forage, ocean fishing | `DRIFTWOOD BEACH` / `FISHING ACCESS` |
| Lake | lake fishing | `MOONLIGHT LAKE` |
| Mountain / Willow Ridge | quarry and mining resources | `WILLOW RIDGE` / `QUARRY` |
| Mine | combat, ore, mine floors | `OLD HOLLOW MINE` (proposal) |
| Desert / Sundown Flats | desert travel, oasis and sandfish | `SUNDOWN FLATS` |
| Farm | crops, shipping, coop and machines | `FARM — SHIPPING` / player farm sign |

## Proposed area additions (original concepts; maps must be based on available tiles and ROM memory)
1. **Holler Community Hall** — board for weekly requests, seasonal fair mini-games, bundle progress display, NPC gathering. Entry sign `COMMUNITY HALL`; functional board inside.
2. **Old Hollow Mine Annex** — 8–12 themed floors with new ore/monster loot, unlocked by mine depth and repair request. Sign at entrance `MINE ANNEX — HARD HAT AREA`.
3. **Pawpaw Hollow Orchard** — tree crop/forage zone; season-based pawpaw and persimmon, limited harvest and rare seedling. Sign `PAWPAW HOLLOW ORCHARD`.
4. **Moonlight Market** — weekend vendor stalls with rotating stock and social gathering; distinct from Hobbs' permanent store. Sign each stall with vendor category (`SEEDS`, `FISHING`, `FOOD`, `CRAFTS`).
5. **Chapel Garden / Memory Grove** — decorative forage and story-event space; keep Brother Amos's blessing utility at chapel. Sign `MEMORY GROVE`.
6. **Quarry Trail Overlook** — optional scenic route, collectibles and Lena event; sign `WILLOW RIDGE TRAIL`.
7. **Beach Tide Caves** — access through a repaired cave entrance; ocean fish, shells, small exploration/mining challenge; sign `TIDE CAVES — WATCH THE TIDE`.
8. **Ranch Expansion / Piglet Paddock** — builds on guinea pig/pig hutch and Earl's coop systems; sign `HOLLer RANCH` and `ANIMAL CARE`. Use original animals and outputs.

## Sign system specification
- Every building with a shop/service/interactable business MUST have exterior readable signage. Each sign should include business name and optionally a simple icon (basket, hammer, cross/chapel symbol, book, bottle, medical cross, chicken).
- Signs are map tiles/overlays positioned adjacent to entrance, not occluding doors, NPC paths or warp tiles.
- Maintain an authored registry: `map_id`, tile x/y, business label ID, sign tile graphic ID, destination warp, business owner/service ID.
- Labels must fit SNES tile-width constraints. Use concise labels; where full label is too long, use sign graphic + shorter words, with full title in interior.
- Wayfinding should distinguish business signs from area signs. Put directional signs at forks, bus stop, minecart and town exits.
- Add map signage to Claude's implementation acceptance checklist. Audit every new and existing service building after map changes.

# Part C — Item families, analogous functions, Holler-original items

## Functional parity principle
Use the supplied Stardew reference for broad item roles (farm produce, artisan goods, fish, forage, minerals, artifacts, food/drink, equipment, rings/utility equipment, machines, rare progression items), but map functions to Holler's existing mechanics and vocabulary. The code's current item data is authored in `tools/items.py`; generation occurs through `tools/make_all.py` into generated `src/gen.h`/data, so change source generator inputs rather than generated files alone.

### Existing Holler items (keep, improve, classify)
- Tools: hoe, watering can, axe, pickaxe, scythe, fishing rod, sword. Tool upgrade levels currently support tiers via Hattie's smithy.
- Seeds/crops: turnip, potato, cauliflower, kale, garlic, strawberry, green bean, tomato, corn, blueberry, melon, hot pepper, radish, wheat, sunflower, pumpkin, yam, eggplant, cranberry, grape, rhubarb, starapple, beet, moon melon. Source tables include grow duration, regrow period, buy/sell values.
- Resource/mineral: wood, stone, fiber, sap, clay, coal, copper/iron/gold ore and bars, quartz, amethyst, ruby, moonstone, slime, bat wing, geode, jade, topaz, emerald, aquamarine, diamond, spirit essence, shadow shard.
- Artifacts: arrowhead, old coin, clay doll, rusty spoon, bone flute, founders' compass, moon tablet, fossil fern. Museum set is present.
- Seasonal forage: wild leek, daffodil, dandelion, wild berries, morel, spice berry, sweet pea, grape leaf, hazelnut, blackberry, chanterelle, wild plum, holly, snow yam, winter root, crystal fruit; beach finds clam/cockle/mussel/coral/sea urchin/rainbow shell; desert cactus fruit/coconut.
- Fish: sunfish, bluegill, largemouth bass, catfish, rainbow trout, carp, perch, pike, walleye, eel, cave fish, moon minnow; Driftwood Beach fish sardine, anchovy, red snapper, tuna, flounder, pufferfish, squid, halibut; Sundown Flats sandfish.
- Food currently in `tools/items.py`: soda, Holler Jolt, chips, jerky, coffee, hot dog, candy bar, ice cream, salad, fried egg, omelet, pancakes, pumpkin pie, fish stew, corn bread, moon pie, persimmon pudding, pawpaw bread.
- Animal outputs: egg, large egg, milk, truffle, pig fluff; pig pellets, veggie treat, hay.
- Crafted/processed: quality sprinkler, sprinkler, scarecrow, chest, fertilizer, jar, keg, furnace, flour, pickles, jam, wine, juice.

## Food and drink effect specification (recommend extending, not assuming current code already has buffs)
Current `tools/items.py` FOOD rows include buy price, sell price, and **energy**; `src/player.c` consumes held edible items to restore energy capped at `energy_max`. The source observed here does not show a generalized food buff or health-restoration pipeline. Add effect fields with backward-compatible defaults and route all eating through a single item-effect function.

Suggested item record extension:
`name, kind, sell, buy, energy, health, buff_id, buff_strength, buff_minutes, drink_slot, icon`

Recommended stat policy:
- Basic snacks: small Energy recovery, no buffs.
- Cooked meals: medium/high Energy + HP restoration, one short-duration buff.
- Coffee/Holler Jolt: speed buff, small Energy recovery; drinks use separate drink slot if supported, otherwise effect timer cannot overlap stacking.
- Meals buff farming, fishing, mining, foraging, luck or defense by a small integer (e.g. +1 skill/defense or +5–10% luck), lasting in-game 2–4 hours (120–240 game minutes). Cap one food buff and one drink buff; new effect replaces same slot only after player confirmation.
- Effects must not scale infinitely with item price; late game should be helpful but not trivialize mine/boss encounters.

### Proposed original recipes and coherent stats
Numbers below are proposed and should be calibrated to existing Energy/HP max and price economy. Use baseline snack restoration around the existing range (food energy currently spans 12 candy bar to 200 moon pie).

| Original Holler item | Recipe ingredients (proposal) | Energy | HP | Effect (proposal) | Reason |
|---|---|---:|---:|---|---|
| Holler Skillet | Egg + potato + oil | 95 | 35 | Farming +1 for 180 game min | sturdy breakfast |
| Moonshine-free Blackberry Cobbler | Blackberry + flour + egg | 110 | 30 | Luck +1 for 120 min | seasonal dessert, no alcohol |
| Pawpaw Custard | Pawpaw + milk + egg | 125 | 45 | Max Energy +10 for 180 min | nutritious orchard specialty |
| Persimmon Pudding | Persimmon + milk + flour | 120 | 40 | Mining +1 for 180 min | fall comfort food |
| Lakewarden Chowder | Catfish + milk + potato | 145 | 55 | Fishing +1 for 180 min | local fish dish |
| Quarryman's Stew | Cave fish + potato + mushroom (new) | 135 | 60 | Defense +1 for 180 min | hearty mine meal |
| Chapel Garden Tea | Sweet pea + wild leek (new processing) | 35 | 10 | Luck +1 for 120 min (drink slot) | calm non-combat utility |
| Ridge Trail Mix | Hazelnut + blackberry | 55 | 15 | Foraging +1 for 120 min | portable snack |
| Tide Cave Bento | Squid + rice (new crop) + sea shell | 150 | 50 | Fishing +1 and speed small, 120 min | exploration meal |
| Moon Melon Sorbet | Moon melon + ice (seasonal recipe item) | 160 | 30 | Speed +1 for 120 min | rare crop, premium but bounded |
| Grange Cornbread | Corn + flour + milk | 90 | 30 | no buff | inexpensive community recipe |
| Clinic Restorative Broth | Mushroom + egg + wild leek | 85 | 80 | removes ailment/status (if status system added) | clinic support, HP emphasis |

## Additional original item ideas, effects and crafting
| Item | Use | Proposed stats / function |
|---|---|---|
| Holler Moonstone Pendant | wearable/quest gift | +1 luck or friendship event key; avoid stacking beyond cap |
| Founder's Compass (existing artifact) | museum + once obtained utility | points to nearest daily artifact/forage clue; limited once/day |
| Ridge Copper Charm | ring/equipment | +1 defense, early mine tier |
| Moonlit Magnet | utility equipment | expands item pickup radius; modest |
| Piglet Treat | animal product/care | increases pig/guinea-pig hearts one point, once/day |
| Orchard Graft Knife | tool upgrade/quest item | unlock grafted fruit tree seedlings, not combat |
| Holler Recipe Book | library completion reward | unlock 3 cooking recipes; permanent flag |
| Grange Ribbon | contest reward | decorative and modest shop discount (one-time, capped) |
| Cave Lantern | craftable | brighter mine light; no damage advantage |
| Tideglass | cave artifact/material | museum, crafting, Jesse/Lena gift category |
| Moon Melon Seed | existing crop unique | very slow/high value crop, balance seed rarity |
| Spirit Essence | existing mineral/loot | crafting, quest, high-tier recipe ingredient |

### Machine analogues and functional loops
| Broad reference function | Holler system/item | Implementation extension |
|---|---|---|
| Artisan processing | Jar/Keg | Fruit → jam/wine; vegetable → pickles/juice; display progress and output |
| Smelting | Furnace / Hattie | ore + coal → bar; support metal tier, recipe and cost |
| Irrigation | Sprinkler/Quality Sprinkler | crop watering, tile coverage; prevent water use on invalid tiles |
| Seed production | proposed Seed Sifter | crop → 1–3 seeds, use bounded chance |
| Animal goods | Coop/chicken, pig/guinea pig hutch | fed/petted → eggs/truffle/pig fluff on daily tick |
| Artisan dairy | proposed Butter Churn | milk → butter, butter used in meals or sells at higher value |
| Fishing processing | proposed Smoke Rack | fish → smoked fish, quality/value multiplier, but does not replace fishing |
| Resource recycle | proposed Salvage Bench | trash/low-value material → small resource, random bounded yield |
| Cooking | stove/cook recipes | ingredients consumed once; output gets Energy/HP/buff fields |

# Part D — Buildings and business functions for Claude
1. Keep services accessible on their established NPC schedule. Add clear labels, shop/service menus, and consistent interaction tiles.
2. A shop needs its own stock table (item ID, quantity or infinite, price, time/season, unlock condition) and a purchase check (funds, inventory capacity, item quantity).
3. Sign/door interaction must be spatially consistent. Entrance should not be obstructed by signs, NPC solids, decorations, or player spawn.
4. Provide business signs for each shop/service and named directions for new destinations.
5. Extend town businesses only after audit of existing shop routines to avoid accidental duplicated merchants and map exits.
6. Add sign tile art with same tile-set/palette style and bank/memory-safe allocations; don't casually consume SNES tile budget.
7. Sign strings should be data IDs in text system, with short versions for sign boards and full version for UI.

# Part E — LAN Netplay / two-player bug report and required fix

## User-reported reproduction
- Two RGDS Plus devices were connected over LAN Netplay.
- Both devices appeared to control Player 1.
- The second player's character was standing in a position that obstructed passage; the players could only enter the pig hutch building, then got stuck.
- Characters seemed to move independently / state appeared inconsistent between the two devices.
- On each device, Player 2 seemed to be Player 1, causing controls and movement to disagree.

## Source-grounded diagnosis
The source implements **local two-controller co-op**, not an explicit network protocol:
- `src/main.c`: input polling reads `padsCurrent(i)` for indices 0 and 1; `pad_now[0/1]` and `pad_hit[0/1]` are local emulator/controller inputs.
- Title menu sets `two_player`; player creators are called for player indices 0 and 1.
- `main()` player 2 joins on `pad_hit[1] & KEY_START`; each frame calls `player_frame(0)` then `player_frame(1)`.
- `src/player.c`: `player_frame(i)` uses `pad_now[i]`, `pad_hit[i]` and the `pl[i]` state.
- `src/world.c`: `world_load()` clears actor table and spawns Player 1 and Player 2 at computed local positions. `world_frame()` iterates both player positions and, on a warp, calls `world_load()` once for the whole shared world. Camera centers on midpoint of both.
- A warp transition's player positions are based on one passed destination position, then Player 2 is spawned with a nearby offset. In the current implementation, this may place player 2 in a doorway/collision location if warp data or offset is unsuitable.
- No network peer ownership, network input serialization, remote state authority, or divergence reconciliation was identified in these inspected routines. A Netplay emulator must map each peer to a distinct pad index and synchronize frame inputs; the ROM alone cannot assume each console's pad 1/pad 2 topology is identical.
**Do not conclude the LAN fault is only a game bug:** it could be Netplay controller-port mapping, peer input forwarding, emulator state divergence, or ROM-local warp/actor handling. Diagnose both.

## Required implementation direction (Claude must inspect actual emulator environment/config first)
### 1. Define controller ownership contract
- Single-console 2P: host/controller slot 0 owns player 1; local slot 1 owns player 2.
- LAN peer mode: assign each peer a unique player slot (peer A → player 1; peer B → player 2) and only route each peer's inputs to its owned slot. Never forward both peer controls into `pad_now[0]`.
- If RGDS Plus Netplay exposes only pad-1 input from remote peer, verify settings and emulator input mapping. Do not blindly change game input reads before confirming mapping.
- Add an input diagnostic build overlay/log: device/peer identity, controller slot, raw current/pressed input per frame, `two_player`, player `on`, actor coordinates, current area, warp cooldown.
- Validate test pattern: peer A presses LEFT only, peer B presses RIGHT only; each must move exactly its respective actor.

### 2. Shared deterministic simulation
For actual netplay:
- Every peer must execute identical simulation from the same initial ROM/save/state, frame number, and merged inputs.
- Define an input packet/frame (at minimum frame counter + player-specific button bitmask; network implementation likely belongs to emulator/netplay layer, not standard SNES ROM).
- Ensure no peer-local random seed/time/interrupt differences drive world-affecting outcomes without deterministic synchronization. In source, `rnd()` seed advances with frame count and `wait_frame`; confirm identical frame cadence and initial seed across peers.
- Prevent duplicated host-only operations from being applied twice; decide single authority for save/new-day/menus and replicate or synchronize results.
- If emulator handles lockstep, make game deterministic and ensure both input ports receive same canonical remote/local merged values on all peers.

### 3. Fix warp/door transition for co-op
- Treat area transition as a shared event triggered by one player. Use a `warp_pending` guard so both players crossing door zones cannot call `world_load` twice in a frame.
- Determine trigger player and destination; set P1 and P2 to two separate, valid, non-solid spawn cells inside destination (prefer authored paired spawn positions per warp; fallback search nearby walkable tiles).
- Preserve player ownership/index: after transition P1 actor stays `SLOT_P1`/pl[0], P2 stays `SLOT_P2`/pl[1].
- Validate destination tile passability and collision around both spawn points. Do not spawn one actor on a warp/door tile or NPC.
- If player 2 is far away, define behavior: screen-bound rule, proximity gating, or pull-together warp. Use one consistent documented rule.
- Make both players transition atomically and synchronize `area`, `warp_cool`, camera, NPC spawn, pig/animal spawn and farm state.
- Prevent player2's proximity to pig hutch entrance from trapping P1; ensure the two-player spawn offset isn't blocked by building collision.

### 4. Input/menu ownership
- Current `ui_pad = i` is set by player frame interaction, but confirm UI consumes the intended controller index throughout menus/dialogue.
- When one peer opens dialogue/shop/pause, define synchronized pause semantics; both consoles must freeze on same frame and accept same owner input.
- Player2 should not be able to accidentally trigger local player1 creator or Start-join logic in LAN peer mode. Split `local_2p_join` from `netplay_2p_active` if possible.

### 5. Regression and acceptance tests
- Same console, 2 pads: P1/P2 each move separately; all existing gameplay remains.
- LAN peer test, 2 devices: P1 controls only P1, P2 only P2; verify all four directions, A/B, inventory, pause.
- Door test: enter/exit farmhouse, pig hutch, town businesses, mine, beach; both emerge in distinct clear cells and do not clip/block.
- One player enters a door while other is offscreen: defined behavior, no repeated area-load loops.
- Camera follows midpoint; screen boundary/proximity constraint does not freeze either player unexpectedly.
- Interactions: one player opens shop, other presses inputs; no duplicate transaction or item loss.
- Day roll: both peers advance day exactly once, shipping/gold, animal outputs and save state match.
- RNG test: compare state hash/visible world after 1,000 frames and at each transition. If state hash tooling unavailable, compare deterministic events and actor coords.
- Save/load: same player identities and position semantics after continue.
- Pig hutch deadlock: reproduce exact user report and ensure no spawn overlap, collision trap or warp cycle.
- Test each scenario with diagnostics on, then remove debug overlay from release build.

### 6. Netplay findings Claude must return
- Is RGDS Plus LAN Netplay using emulator-level synchronized inputs, or does it need game-specific link protocol?
- Actual pad mapping at both ends (which physical controls feed padsCurrent(0), padsCurrent(1)).
- First divergent frame/state and responsible subsystem if determinable.
- Concrete files/functions modified, why, and regression test evidence.
- If netplay synchronization is external to ROM and not controllable in this codebase, report that boundary and provide precise emulator configuration steps; do not claim a ROM-side fix that cannot make peer inputs synchronized.

# Part F — Implementation phases and deliverables

## Phase 0: Baseline / no regressions
- Build clean baseline from source ZIP; checksum ROM and preserve original.
- Generate NPC, map, item, building and event registry from `tools/villagers.py`, `tools/items.py`, map generator and `src/gen.h`.
- Map all current business entrances and warp coordinates; inspect NPC schedule points and collision flags.
- Produce a verified inventory of available text space, graphics tile space, ROM banks and save data layout.

## Phase 1: Content and signs
- Add sign tile assets and business label text IDs.
- Place signage on all existing business/service buildings and newly added areas.
- Audit sign legibility, door clearance and NPC movement.

## Phase 2: NPC depth and relationship/marriage
- Select eligible candidate roster after explicit audit.
- Implement persistent dating/romance flags and distinct events, keeping friendship gift system compatible.
- Add lore and dialogue by season/weather/time/relationship using original text fitting existing line constraints (current villagers.py docs: line up to 3 rows of 28 characters, `|` line break, `^` page break).
- Marriage must not strand player or remove service NPC role. Co-op rules: relationships should be shared world state, no duplicate event trigger across players.

## Phase 3: Items/food/effects
- Add item data in source tables and generated ROM output.
- Implement central food effect handler (energy, HP, buffs) with save-safe timers and max caps.
- Add recipes, machine functions, prices and item descriptions.
- Tune against existing values from `tools/items.py`; test economy and bag-full behavior.

## Phase 4: Area additions
- Add one area at a time with map, warp, collision, sign, NPC schedule, forage/fish/resource spawn and unlock quest.
- Validate return path and day/night/weather behavior; avoid map bloat and tile overflow.

## Phase 5: Netplay and regression
- Diagnose controller port mapping + synchronized frame input.
- Implement deterministic two-player shared transitions/spawn safety as appropriate.
- Test all previous areas, shops, items, marriage events and save/load in both local co-op and LAN Netplay.

# Definition of done
- A source-grounded roster and each selected marriageable NPC has complete lore, gift reactions, milestone event design, schedule, marriage outcomes and safe service continuity.
- All existing/new business buildings have readable exterior signs with appropriate labels.
- Items have clear role descriptions and balanced stats; foods restore Energy/HP and apply specified buffs without unlimited stacking.
- Newly added maps have entry/exit, collision, sign, progression gate and useful repeatable function.
- LAN co-op maps each peer to a unique character; movement does not split into divergent states; transitions do not trap players or repeatedly reload area.
- Claude documents exactly what was changed, files touched, assumptions, builds and actual tests performed. No unverified “fixed” claim.

## Attachments and reference basis
- `Stardew_Valley_Reference_Guide(1)(1).zip`: supplied Stardew item functions, rings, clothes, rare/progression items, machines, drinks, lore and event reference.
- `Super_Moonlight_Holler_Expansion_Plan(1).zip`: prior planning document and marriage framework.
- `super-moonlight-holler-source(1).zip`: source code, item generator, NPC roster/voice/gift tables, map/system routines.
- `super-moonlight-holler (1)(1).sfc`: supplied ROM for Claude to cross-check against built source.
