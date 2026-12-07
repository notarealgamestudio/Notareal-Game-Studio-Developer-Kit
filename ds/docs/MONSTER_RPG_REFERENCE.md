# Monster RPG reference: what the three series actually do

The collection RPG in this repository (`ds/kit/nrmon.js`, `ds/kit/nrmon_care.js`, `ds/kit/nrmon_battle.js`,
`ds/kit/nrmon_art.js`, `ds/kit/nrmon_tm.js`, `ds/kit/nrmon_romance.js`, `ds/kit/nrmon_dex.js`, `ds/engine/monrpg`)
is built from three series that each solved a different half of the genre. This page records the
mechanics we took, the numbers we use, and exactly where each one is edited in the studio.

## The split

| Series | What it contributes | Where it lives here |
|---|---|---|
| **Pokémon** (Red/Blue → Gold/Silver → Ruby/Sapphire) | A small type wheel, one damage formula, catch odds from missing HP and a species catch rate, experience with a per-level cost, evolution at a level | `engine/monrpg/source/mon.c` (the cartridge battle, catch, exp, evolution), `kit/nrmon.js` (species/moves data) and `kit/nrmon_battle.js` (the full battle loop, studio) |
| **Monster Rancher** (1 and 2) | A week at a time: drills, fatigue, stress, lifespan, loyalty, training style, combining two monsters, ranked tournaments | `kit/nrmon_care.js` + `P.mon.care` (studio Care tab and Ranch bench) |
| **Robopon** (Sun/Star/Moon, Robopon 2) | One part per monster with RAM for software, elemental software that turns into attacks, and two batteries sparked into a new monster | `kit/nrmon_care.js` + `P.mon.care.parts / sparks / batteries` |

The cartridge engines carry the first column. The care layer is studio data and runs in the studio's
Ranch bench; the console ports have not been given it yet (`docs/ROM_STATUS.md`). That split is stated
in the Care tab so nobody expects a training ROM.

## Pokémon: the battle half

Everything below is the same arithmetic in C (the cartridge) and JS (`NRMonCare`), so a studio fight
plays out like the ROM.

- **Stats from base and level** — `statHp = floor(base * 2 * lv / 100) + lv + 10`,
  `statAtk/Def/Spd = floor(base * 2 * lv / 100) + 5`. Base stats are 44–110 in the shipped dex.
- **Damage** — `floor((floor(2 * lv / 5) + 2) * power * atk / def / 50 + 2)`, multiplied by the type
  wheel (`x1.6` beaten, `x0.7` faded, `x0.6` same type), then a critical (`8%`, +50%) and a
  85–100% roll. One type is read (the defender's first type), exactly as `typeMul()` does.
- **The wheel in the cartridge** — twelve types, each beating one and fading against one: Bloom→Stone,
  Ember→Bloom, Tide→Ember, Frost→Spark, Stone→Frost, Spark→Tide, Gale→Bloom, Gloom→Beast, Gleam→Gloom,
  Beast→Toxic, Toxic→Bloom, Spirit→Gleam. The studio's battle uses the dense 12 x 12 matrix below instead;
  the C in `mon.c` still reads the one-beat/one-fade wheel.
- **Catch odds** — `chance = ballEffect * speciesCatch / 100`, then scaled by
  `(3 * maxHp - 2 * hp) / (3 * maxHp)`; a roll under 255 catches. Trainer battles divide by 3.
  Ball effects in the shipped data: Ball 100, Great Ball 160, Hush Ball 230, Crest Ball 320.
- **Experience** — a win gives `foeLevel * 7` (trainer fights add 12). A level costs `level * 24`;
  levelling recalculates stats and triggers `evoTo` at `evoLv`.
- **Moves** — three per species, chosen from the move table by type when the user has not picked
  three. Effects are numbered (0 damage, 1/2 lower foe atk/def, 3 heal, 4 drain, 5 double hit,
  6 high crit, 7 poison, 8/9/10 raise own def/atk/spd, 11 lower foe spd).

What the studio battle **did** take from Pokémon (and the cartridge has not): the whole 12 x 12 chart
with five immunities, dual-type damage, status conditions, stat stages, natures, abilities and held items,
and PP that is spent. What neither takes: egg groups, breeding, 17 types and the Gen-4 physical/special
split by move rather than type.

## Monster Rancher: the raising half

- **A week per action.** Training, resting, feeding and tournaments advance the calendar.
- **Drills** — light drills raise one stat for low fatigue; heavy drills raise a primary stat, add a
  smaller amount to nothing, and *take away* a third stat, at a higher fatigue and stress cost. The
  studio ships four of each (`P.mon.care.drills`).
- **Training style** — seven steps from Doting to Spartan. Gentler styles train worse and live
  longer; harsher styles gain faster and die sooner. In data: `STYLE_GAIN` 0.7→1.45,
  `STYLE_FATIGUE` 0.6→1.5 and loyalty +4→−4 per drill, driven by `P.mon.care.style`.
- **Lifespan** — a monster starts with `lifeStart` weeks (150 here). Every week costs one week, and
  the life index `fatigue + stress × 2` costs more: at or above `lifeLossAt` (70) each further
  `lifeLossPer` (35) removes an extra week. That is Monster Rancher 2's Lifespan Index, reduced to
  the same shape: `LI ≥ 70 → −1`, `≥ 105 → −2`, `≥ 140 → −3` and so on.
- **Loyalty** (0–100) — low loyalty means slacking on drills; winning fights and gentle styles raise
  it, harsh styles and losses lower it.
- **Condition words** — Fresh, Winded, Weary, Tired, Strained, Retired, from the same index, so a
  trainer reads state at a glance instead of a hidden number.
- **Combining** — two monsters become one child of a recipe species (or the first parent's line for
  an unlisted pair). The child keeps `combineKeep` (75%) of the better parent's level and
  `combineInherit` (55%) of the better parent's trained bonus, averages loyalty, starts a fresh life
  and inherits software. Monster Rancher's own version keeps techniques and compatibility instead of
  a flat share; the recipe table is the editable stand-in.
- **Tournaments** — four ranks, three foes each at the rank's level, an entry fee and a prize.
  Winning opens the next rank. That is the ranch-game ladder compressed from E–S ranks to four steps.

What we did **not** take: errantry, feeding/fullness and weight, nature/fear/spoil, the CD/DVD
monster generation, and the 250-week lifespans of the real games (150 is a playable length here).

## Robopon: the building half

- **Parts** — a monster wears one part. A part adds attack/defence/speed and holds that many
  **software** slots. In Robopon the part is the frame (`Punch`, `Armgun`, `Shotgun`, `Boots`), and
  its RAM decides which software fits.
- **Software** — a move installed into a slot, on top of the species' own three moves. In Robopon,
  software carries the element (Fire + Punch = Firepunch, Fire + Fire = Napalm, Fire + Water = Steam).
  Here software is any row from the project's move table, so the same idea is a drop-down, not a
  hard-coded list.
- **Sparking** — two batteries make a monster, and an incompatible pair makes a dud. The studio
  ships ten batteries, sixteen recipes and one dud species (`fallbackSpecies`), so a user can add a
  recipe from the Care tab the way Robopon 2's battery table works.
- **One type per species** — Robopon's Arm/Move/Boot split is the ancestor of our one-wheel, one-type
  model; the studio keeps the simpler wheel so the two halves stay compatible.

What we did **not** take: magnets (Robopon 1's catching), link sparking, 4-on-4 battles and oil
affinity.

## Editing it

Monsters tab → **Care & training**:

- rules: training style, lifespan, safe line, stress weight, rest and feeding recovery, combining
  percentages, spark level, tournament fee, dud species;
- drills (name, stat, gain, fatigue, stress, the stat a heavy drill costs and how much);
- parts (name, atk/def/spd, software slots, price);
- sparking (battery pair → species) and combining (parent pair → child);
- tournaments (name, foe level, fee, prize, three foes);
- a live preflight that flags a recipe pointing at a missing species, a drill that trains nothing,
  or a lifespan setting that cannot be played.

Monsters tab → **Ranch bench** plays it: pick a party slot, run drills, rest, feed, equip, install
software, battle from Route 1's encounter table with the engine's odds, spark batteries, combine the
first two party monsters, heal, and enter the current rank's tournament. The ledger shows week,
gold, rank, wins, dex counts and retired monsters. The bench persists while the tab is open; **New
run** starts over — except for the bestiary: the seen and caught marks are saved with the project, so a
new run keeps every monster you have met and caught.

All of it is stored in the project (`P.mon.care`) and travels in `.nrproj.json` saves. It is *not*
packed into `NRGDATA1`, so cartridge builds are byte-for-byte the size they were (a test checks
that).

## Pokémon: the full battle half (studio)

The cartridge engine above is a small Pokémon. `kit/nrmon_battle.js` is the rest of it, and it plays
in Monsters tab → **Ranch bench → ⚔ Battle**:

- **A party of six**, with switching (a switch spends the turn), fainting that asks for another
  monster, and a blackout that heals the party when the last one goes down.
- **Four moves per monster with PP.** Learnsets are data (`sp.learn`, generated from the species'
  own types when empty) and are editable per species; a move learned at a level fills an empty slot
  or replaces the weakest move. With every slot out of PP the monster uses Struggle.
- **A real type matrix** — 13 rows (the move's type) by 13 columns (a defender's type). A dual-typed
  defender multiplies both columns, so 2 and ½ cancel. Three immunities ship: Spark↔Stone,
  Stone↔Gale, Beast↔Spirit. Same-type attack bonus is ×1.5.
- **Physical and special.** A move is Physical (Attack vs Defence), Special (Sp.Atk vs Sp.Def) or
  Status. `spa`/`sdef` start as a reading of the base stats and are editable numbers.
- **Status conditions** — poison (1/8 a turn), burn (1/16 and half physical damage), paralysis (half
  speed, 25% full stop), sleep (1–3 turns), freeze (20% thaw). Every number is a field.
- **Stat stages** from −6 to +6 for Attack, Defence, Sp.Atk, Sp.Def, Speed, accuracy and evasion
  (×¼ … ×4), reset when a monster switches in.
- **Natures** (12, one neutral: +10% one stat, −10% another), **abilities** (eight kinds: damage
  reduction, the three low-HP type boosts, Sturdy, Swift, Poison Touch, Regenerator) and **held items**
  (Leftovers, a berry, a power band, a speed scarf, an amulet coin).
- **Trainer battles** with the whole team sent out one at a time, prize money, and experience that
  levels the winner, hands out level moves and evolves it by **level, item or friendship**.
- **Balls** fill the party of six and then the box, and the dex records seen and caught.
- Turn order is priority, then speed (with paralysis), then a coin toss on a tie.

Everything is `P.mon.battle` (rules, matrix, natures, abilities, held items) plus the species and move
records, and it is edited in Monsters tab → **Battle rules**: 19 damage/status numbers, the 12×12
matrix, every move (name, type, category, power, accuracy, PP, effect, amount, priority), natures,
abilities, held items, and per-species ability, special stats, evolution method and learnset. The
engine's preflight flags a matrix cell that is not 0/½/1/2, a nature that raises a stat that does not
exist, an ability or item kind the engine does not know, a learnset pointing at a missing move, and a
damage setting that cannot be played.

It is studio-only: `P.mon.battle` is not packed into `NRGDATA1`, so cartridge builds keep their size
(a test asserts it). Porting it to the ROMs means extending `mon.c` and rebuilding with an
ARM/BlocksDS/libnds toolchain, which this machine does not have.

## Monster art: one look each, six console tiers

The cartridge engines draw a monster from two bytes: a body plan (0-9) and a palette (0-15), through
`sf_creature()` in `engine/monrpg/source/softfb.h`. Before this release the 151 species shared only 65 of
those 160 pairs, so 39 groups of monsters looked identical on every console. The project now gives every
species its own pair where the space allows - **132 distinct pairs**, the most that 10 plans and 16
palettes can hold with this species mix - by keeping each authored colour family and moving the clashing
monster to the nearest free palette. That is the whole of what the shipped ROMs can show for looks, and it
is a data change: no C was touched and no ROM was rebuilt.

The studio draws the real artwork in `kit/nrmon_art.js`, a procedural renderer fed entirely by data on the
species (`sp.art`, ten features: eyes, horns, wings, tail, limbs, pattern, mouth, aura, size and build).
All 151 arrive with their own feature set, derived from the species itself by `NRMon.artDefaults` - body
plan first, then rarity and catch rate, so the early dex is round-eyed and soft and the late dex grows
fangs, single glowing eyes and auras. Every feature is then editable in Monsters tab -> species, where
**Cuter**, **Scarier** and **Surprise me** reroll it. The renderer draws the same creature at six console
detail levels:

| Tier | Machine | Pixels | Palette | What it adds |
| --- | --- | --- | --- | --- |
| `gbc` | Game Boy Color | 40 | 4 colours | flat silhouette, dot eyes, no pattern |
| `gba` | Game Boy Advance | 56 | 15 + 1 | shading band, patterns, tail and wings |
| `nds` | Nintendo DS | 64 | 15 + 1 | belly light, second highlight |
| `n64` | Nintendo 64 | 80 | 15 + 1 | sparkles, two-tone horns |
| `psx` | PlayStation | 88 | 16 | texture stipple, drop shadow |
| `pc` | desktop | 128 | 16 | gloss, rim light, full sparkle |

Every tier draws strictly more parts than the one below it for all 151 species, while the creature itself -
the body ellipse - keeps the same geometry on every tier, so a monster stays recognisable across the whole
family. The Monsters tab shows the PC drawing, a strip of the same monster at all six levels under it, the
ten feature controls and an **Art sheet** button that exports all 151 at Game Boy Advance colour; the battle
screen draws its two portraits at DS level.

Art is studio data: it adds nothing to `NRGDATA1` and cartridge builds are the same size (a test asserts
it). Improving the ROMs' own monster drawing means extending `sf_creature()` and rebuilding with the
ARM/BlocksDS/libnds/PSn00bSDK toolchains, which this machine does not have.

## The PC box screen

Six monsters travel with you; everything else waits in the boxes, exactly as in the games this one borrows
from. `kit/nrmon_pc.js` is the storage system and the Monsters tab's **PC boxes** screen is its front end:
box tabs, a 6-wide grid of the box's slots with a drawn thumbnail per monster, the party strip with a
**Store** button on each monster, a name search, and **Send to the party**, **Release**, **Sort this box**
and **Sort every box**. Clicking a stored monster and then an empty slot moves it; clicking a second occupied
slot swaps the two.

The rules are project data (`P.mon.pc`): how many boxes, how many slots a box, the default sort (dex, level,
name or type) and the name of every box. The default is the modern 14 boxes of 30 - 420 places, more than the
151 species - and every box is named. The contents are run state (`run.pc`), so a new run starts with an empty
PC while the sizes and names stay with the project. A catch goes into the first free box when the party is
full, an old run that parked spares in `run.box` has them moved in on first use, and a box made smaller moves
its stragglers to free slots instead of losing them. Depositing is refused when the party would be emptied.

## Weather

Weather is a table of data (`P.mon.weather.kinds`, nine kinds shipped) rather than a hard-coded effect. Each
row names the types it strengthens and weakens, its multipliers, how much HP it chips a turn and which types
are safe from that chip, and what it does to accuracy, catch rate and the wild encounter rate:

| Weather | Strengthens | Weakens | A turn | Accuracy | Catches | Encounters |
| --- | --- | --- | --- | --- | --- | --- |
| Clear | - | - | - | 100% | 100% | 100% |
| Rain | Tide x1.5 | Ember x0.67 | - | 95% | 100% | 115% |
| Harsh sun | Ember x1.5 | Tide x0.67 | - | 100% | 100% | 90% |
| Sandstorm | - | - | 1/16 HP (stone, frost and beast are safe) | 90% | 100% | 110% |
| Snow | Frost x1.5 | - | - | 100% | 105% | 115% |
| Storm | Spark x1.5 | - | - | 85% | 90% | 130% |
| Fog | - | - | - | 80% | 110% | 85% |
| Ashfall | Ember x1.25 | - | 1/25 HP (ember and stone are safe) | 100% | 100% | 90% |
| Hushmirk | Gloom and Spirit x1.5 | Gleam x0.67 | 3% (gloom, gleam and spirit are safe) | 95% | 115% | 135% |

A road stores which kind it runs under in the Routes tab, or **(region default)** to follow the project's
default kind; a battle started on that road begins under it and counts the spell down a turn at a time. The
battle screen shows the current weather, its turns left and a button per kind, so it can be changed mid-fight
to see what it does. Weather is studio data: it is not packed into `NRGDATA1` (a test asserts the block size
is unchanged), so the console engines keep their own simpler weather until `mon.c` is extended.

## World size: how large each console's region was

A Pokemon region is dozens of town and road maps laid edge to edge, not one map. `kit/nrmon_world.js` measures
this project the same way - areas, tiles of walking, screens - and compares it with the published size of each
generation's region. Every town, road and hidden area carries its own width and height in tiles, so the World
tab's **Size every area like ...** button sets them to that console's map size and **Add roads toward ...**
grows the area count up to the engine's table limits (24 roads, 8 hidden areas). The tab shows the result as
a percentage of the region, the number of screens of walking, a map preview drawn at that console's scale and
a table of every area with its width, height, tiles and weather.

| Console | Reference region | Map sizes used | Published size |
| --- | --- | --- | --- |
| Game Boy Color | Crystal: 54 routes + 23 towns | 30 x 30 tile maps | about 75,000 tiles of route and town |
| Game Boy Advance | FireRed with the Sevii Islands: 57 routes + 19 towns | 40 x 32 roads, 36 x 30 towns | about 111,000 tiles |
| Nintendo DS | Diamond / Pearl / Black / White | 32 x 32 maps, four loaded at once | 32 x 32 tile models, 64 x 64 of world on screen |
| Nintendo 64 / PlayStation | the 3D era | 64 x 64 courtyards | a 3D world rather than a tile grid |

What this does and does not do: the project's world, its sizes and its area count are real data that the
studio draws, measures and compares. The cartridge engines build their maps in C - a 26 x 20 tile buffer,
24 x 18 towns and 26 x 18 roads - so a larger map shows in the studio, the World tab and the project file, and
in a ROM only after `mon.c` is rebuilt with a bigger buffer and a map spawner that reads these sizes. That
needs an ARM/BlocksDS toolchain this machine does not have, and no ROM was rebuilt.

## The type chart: twelve types, dense like the real one

`P.mon.battle.chart` is 13 rows by 13 columns (row 0 and column 0 are the typeless slot) and every cell is
`0`, `0.5`, `1` or `2`. A move's type is the row; each of the defender's one or two types is a column, and the
two cells multiply. The chart is designed the way Pokémon's is: every attacking type is strong against at
least two defenders and resisted by at least two, every defending type has at least one weakness, and five
matchups are total immunities.

| Move type | Strong against | Resisted by | Immune against |
|---|---|---|---|
| Bloom | Tide, Stone | Bloom, Ember, Gale, Toxic | — |
| Ember | Bloom, Frost | Tide, Stone, Spirit | — |
| Tide | Ember, Stone | Bloom, Tide | — |
| Frost | Bloom, Frost, Gale | Ember, Tide | — |
| Stone | Ember, Spark | Bloom, Frost, Gale, Beast, Toxic | Gale |
| Spark | Tide, Gale | Ember, Spark, Stone | Stone |
| Gale | Bloom, Beast, Toxic | Frost, Stone, Spark | — |
| Gloom | Gleam, Spirit | Spark, Beast, Toxic | Gleam, Beast |
| Gleam | Gloom, Beast | Spirit | Gloom |
| Beast | Frost, Stone | Gale, Beast, Toxic | Gloom |
| Toxic | Bloom, Gloom | Stone, Beast | Stone |
| Spirit | Gloom, Beast | Ember, Toxic | — |

Every cell is edited in Monsters -> Battle rules -> Type chart, so a fan can rebuild it as any chart they
like. `B.eff` in `kit/nrmon_battle.js` reads it, and `tests/test_monlore.js` checks the shape, the density,
the weakness-per-type rule and the dual-type maths. The cartridge is unchanged (see the wheel above).

## Technical machines

A TM is a row of data (`P.mon.tms`): id, name, the move it teaches, where it comes from, a price and whether
it is reusable. There are three sources, the same three Pokémon uses:

- **gym** — the leader (or the Champion) hands it over the first time you beat them. Each of the eight gyms
  gives the TM of its own type.
- **route** — the machine lies on a road; walking that road picks it up.
- **shop** — a town sells it for gold.

`kit/nrmon_tm.js` holds the rules: `award` (a gym win), `pickup` / `pickupAll` (roads), `buy` and `shop`
(towns), `bag`, `sourceText`, `teach` and `verify`. Teaching puts the move in a free slot; when all four
slots are full it forgets the weakest move instead (the studio says which). A `reusable` machine stays in the
bag, a single-use one is consumed. Every part of it is on screen: Battle rules -> Technical machines edits
the table, and the Ranch bench has the bag, the road pickup and the shop buttons plus a teach button for the
selected party monster. The battle screen awards the gym TM the moment a leader is beaten.

## Parts that change a monster

`P.mon.care.parts` rows carry seven new columns beyond stats, software slots and price:

- **ability** — an ability id from the battle rules. While the part is fitted, `B.abilityOf` returns the
  part's ability instead of the species' one, so the power exists only while the part is worn.
- **look** — six overrides: eyes, horns, wings, aura, pattern and palette. `-1` means "keep the species'
  own". `NRMonArt.look(P, mon)` merges them, and every portrait — party strip, PC boxes, battle screen,
  save thumbnails — draws through it.
- **mark** — an accessory drawn on top: `plate` (shoulder plates), `ring` (a ring around the body), `visor`
  (a bar across the eyes) or `crown` (three spikes).

The Care tab edits all of it per part, and the Ranch bench equips parts. `tests/test_montm.js` proves a part
changes the drawing, adds drawn parts, lends its ability only while worn, and gives it back when removed.

## The roster: a cryptid bestiary

The 151 species are not invented animals. Each row of `D.SPECIES` ends with the creature it is built on —
Mothman, the Hodag, the Jackalope, the Jersey Devil, the Chupacabra, the Mongolian Death Worm, the Fresno
Nightcrawler, Sasquatch, Ogopogo, the Thunderbird, 88 different creatures in all — and its dex entry is
written as a field note about that creature living in this world. The pattern is the genre's own: the
monsters are animals with one idea added, except the animal is something people already claim to have seen.

- **Where the inspiration lives.** `P.mon.monsters[i].cryptid` (species row column 13). It is shown in the
  Monsters tab beside the lore, in the species table, and it is an ordinary text field, so a user can turn
  every monster into something else — or write "based on a heron" where the shipped dex says Mothman.
- **The dex entries.** `P.mon.monsters[i].lore`, 151 of them, edited in the same tab. They carry the tone the
  genre uses: one concrete detail, one consequence, and no explanation that would make the creature ordinary.
  They are packed into the `MONS` record's lore text and shown by any build with room for text; the Game Boy
  Color build has no room and drops them (`small` trims `TEXT`, the packer warns if it overflows).
- **Evolution lines keep their structure.** Only the names and the lore changed; stats, types, body plans,
  palettes, catch rates and the `evolveTo`/`evoLv` links are untouched, so the balance of the dex and the
  starting teams are what they were.

`tests/test_mondex.js` checks all 151 have a cryptid and an entry, that no two species share a name, that a
name fits the console's ten-byte field, that the well-known cryptids are all represented, that the packer still
fits both the DS/N64 block and the 16 KB Game Boy Color block, and that the studio edits stick.

### The in-game dex screen

The bestiary is not only an editor table. Monsters -> Dex is the playable half: every species gets a card with
its number, name, types, a drawing, its cryptid, its entry, its evolution, and one of three marks — **Caught**,
**Seen**, **Not met yet**. A progress line counts caught and seen against the roster, and four filters (every
species, caught, seen or caught, never seen) plus a search that reads names, cryptids, entry text and type names
narrow the list. The card's drawing is the same `NRMonArt` render the party, the box and the battle use.

Where the marks come from:

- **Seen** — walking into a wild battle marks the foe (`NRMonBattle.begin`), and the Ranch bench's own
  `NRMonCare.encounter` does the same. A species you have caught is also seen.
- **Caught** — a successful ball (`NRMonBattle.throwBall`, the balls on the battle screen) or any monster you
  own: the starter, a spark, a combine, a PC withdrawal. `NRMonDex.sync(P, run)` reads the party, the boxes and
  the PC and marks them, so the dex never disagrees with the party screen.
- **Everything else** is "Not met yet" until one of those happens.

The screen is model + view: `kit/nrmon_dex.js` holds `list`, `progress`, `status`, `mark`, `sync`, `find`,
`entry` and a `verify` preflight; `editor/editor_mon.js` draws the cards. The roster it lists is
`P.mon.monsters`, so an edit to a name, cryptid or entry is in the Dex tab on the next render.

The marks are player progress saved with the project in `P.mon.dex` (`{ seen: { species: 1 }, caught: {…} }`).
A run is handed that same object by `NRMonCare.newRun`, so the battle, the ball, a spark, a combine and the
PC all write into what the file saves: **New run** keeps the bestiary, and reopening a saved `.nrproj` (or the
desktop program's project) restores it. An older file whose `P.mon.dex` is array-shaped, or an old live run
that still holds marks of its own, is folded into the project notebook the first time it is read rather than
lost. `NRMonDex.verify` reports how many marks are saved and warns if one points at a species that no longer
exists. No cartridge gained this screen: the C engines carry the collection and battle game, and this one is
the studio's playable bestiary.

## The world after the golden era

The setting is data, not code: `P.mon.lore` is a list of history blocks (before the war, the resource wars,
who is left, Link Co., Team Warhead, the Hush) and `P.mon.story` is the twelve-beat plot. Both are edited in
Monsters -> Story, and `P.mon.trainers[i].bio` is each character's background, edited in the Trainers tab and
shown beside the town in the Towns tab.

The rule the content follows: the decade-long resource war drafted every man of fighting age, twice, so every
male character in the game is a grandfather or a boy — Flint at ninety-one, Gaffer Gus at eighty-two, Nils at
twelve — while the gyms, shops, council and roads are run by women. The war is over; the work is not. Team
Warhead's Link Co. factory builds the robots that took the mills and the ports, and the crest circuit is what
is left of the golden era. `tests/test_monlore.js` enforces the demographic rule on the shipped cast, checks
that every leader's story is about the war or the factory, and checks the history and the twelve beats.

## Romance: a partner after two gyms

This one has no gym-leader announcement, by design: it simply happens. `P.mon.romance` holds the rules and
`kit/nrmon_romance.js` holds the behaviour.

- **The unlock.** `unlockGyms` is 2. The battle screen calls `recordWin` for every trainer win; only names
  matching `Leader ...` or `Champion ...` count. When the second gym falls, `run.love.met` flips and a single
  quiet line goes into the log. Nothing else is said.
- **The meter.** From then on every NPC of the opposite gender has a relationship meter (`run.love.meters[id]`,
  0 to `max`). Talking adds `talkGain` (6), a gift adds `giftGain` (15) and costs `giftCost` (200 gold), and a
  won battle with them in your life adds `battleGain` (8). The meter is clamped; it cannot overflow.
- **Asking.** At `askAt` (the top of the meter) `ask` sets `run.love.partner` and writes the line into the log.
  One partner at a time: a second ask is refused with the reason. The words follow the NPC's gender — a girl
  NPC becomes your girlfriend, a boy NPC your boyfriend — so a girl player meets boys and a boy player meets
  girls by default. `onlyOpposite` can be turned off to let any NPC fill a meter.
- **Afterwards.** Each trainer carries `dating` (a line about their own life), `tip` (advice tied to their gym
  or trade) and `cheer` (encouragement). The tip is shown on the Ranch bench every time it renders, the cheer
  is pushed into the battle log when you win, and the Romance tab shows all three under "You and ...".

The player picks their gender in the Monsters header, every NPC's gender is a select in the Romance tab, and
all the numbers and every line are edited there too. `tests/test_monromance.js` checks the unlock, the gender
rule in both directions, the meter cap, the cost of a gift, asking once, and that all 32 NPCs have lines.

Like the rest of the recent layers this is studio data. `run.love` belongs to the live bench run, not to the
project, and `P.mon.romance` is not packed into `NRGDATA1`; the cartridge has no romance and no ROM was rebuilt.

## Sources

- Pokemon map dimensions, DS generations: 32 x 32 tile maps with four loaded at once,
  <https://ds-pokemon-hacking.github.io/docs/generation-v/resources/bw_b2w2-maps/> and
  <https://ds-pokemon-hacking.github.io/docs/generation-iv/guides/mapping>
- Game Boy Advance map headers (FireRed's Pallet Town is 24 x 20 tiles),
  <https://datacrystal.tcrf.net/wiki/Pok%C3%A9mon_3rd_Generation>
- Route and town map cells per region (Crystal 54 routes / 23 towns, about 75,000 cells; Emerald 41 / 16,
  about 111,000; FireRed with the Sevii Islands 57 / 19, about 124,000),
  <https://blakecrosley.com/blog/pixel-art-world-beyond-the-plaza>
- Route counts and region structure, <https://bulbapedia.bulbagarden.net/wiki/List_of_routes>

- Monster Rancher 2 web manual, Training Hints (loyalty, seven training styles, stress):
  <https://www.koeitecmoamerica.com/manual/mrdx/mr2/en/2400.html>
- Monster Rancher 2 web manual, Ranch (drill result grades, errantry):
  <https://www.koeitecmoamerica.com/manual/mrdx/mr2/en/2200.html>
- LegendCup, Monster Rancher 2 beginner's guide (light vs heavy drills, stress/fatigue):
  <https://legendcup.com/faqmr2walkthrough.php>
- LegendCup, Monster Rancher 2 training planner (Lifespan Index `fatigue + stress × 2`, 70 line):
  <https://legendcup.com/mr2trainingplanner.php>
- LegendCup, Monster Rancher 2 combining guide (technique inheritance, compatibility):
  <https://legendcup.com/faqmr2combining.php>
- GameFAQs, Monster Rancher 2 basics (stress/fatigue scales and the life-loss table):
  <https://gamefaqs.gamespot.com/ps/197977-monster-rancher-2/faqs/76372/basics>
- Wikipedia, Robopon (parts, RAM, software, elemental mixes, magnets, 12 elements):
  <https://en.wikipedia.org/wiki/Robopon>
- GameFAQs, Robopon 2 basics (sparking two batteries, twenty battery types, duds):
  <https://gamefaqs.gamespot.com/gba/557890-robopon-2-cross-version/faqs/78543/robopon-basics>
- GameFAQs, Robopon Sun Version guide (one part, RAM, software-driven attacks, Arm/Move/Boot):
  <https://gamefaqs.gamespot.com/gbc/575974-robopon-sun-version/faqs/65935>
