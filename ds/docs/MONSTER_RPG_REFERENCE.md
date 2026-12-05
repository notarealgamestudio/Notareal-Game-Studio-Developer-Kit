# Monster RPG reference: what the three series actually do

The collection RPG in this repository (`ds/kit/nrmon.js`, `ds/kit/nrmon_care.js`, `ds/kit/nrmon_battle.js`, `ds/engine/monrpg`)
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
- **The wheel** — twelve types, each beating one and fading against one: Bloom→Stone, Ember→Bloom,
  Tide→Ember, Frost→Spark, Stone→Frost, Spark→Tide, Gale→Bloom, Gloom→Beast, Gleam→Gloom,
  Beast→Toxic, Toxic→Bloom, Spirit→Gleam. This is deliberately smaller than Pokémon's 17-type chart.
- **Catch odds** — `chance = ballEffect * speciesCatch / 100`, then scaled by
  `(3 * maxHp - 2 * hp) / (3 * maxHp)`; a roll under 255 catches. Trainer battles divide by 3.
  Ball effects in the shipped data: Ball 100, Great Ball 160, Hush Ball 230, Crest Ball 320.
- **Experience** — a win gives `foeLevel * 7` (trainer fights add 12). A level costs `level * 24`;
  levelling recalculates stats and triggers `evoTo` at `evoLv`.
- **Moves** — three per species, chosen from the move table by type when the user has not picked
  three. Effects are numbered (0 damage, 1/2 lower foe atk/def, 3 heal, 4 drain, 5 double hit,
  6 high crit, 7 poison, 8/9/10 raise own def/atk/spd, 11 lower foe spd).

What we did **not** take from Pokémon: the 17-type chart, status conditions beyond poison, held
items, natures and abilities, egg groups, dual-type damage (the engine reads the first type only),
and PP is stored but not spent.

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
run** starts over.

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

## Sources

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
