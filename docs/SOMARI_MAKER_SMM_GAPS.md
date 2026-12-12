# Somari Maker: what Super Mario Maker has that we do not

Written 12 December 2026. An audit of our DS maker against Super Mario Maker (2015) and Super Mario
Maker 2 (2019, with the 3.0 World Maker update), and a ranked list of upgrades that fit our engine.

Sources: Nintendo's SMM2 "Make" page, the SMM2 3.0 update notes, MarioWiki's Course Maker and
Mario Maker 2 pages, Nintendo Life's power-up guide, and Super Mario Maker's 2015 unlock guide.
Nothing here is built yet.

---

## 1. What Somari Maker has now

Read from `engine/maker2d` and `docs/SOMARI_MAKER.md`.

- **Identity:** a Sonic-style spin ball in a Mario-style maker. Roll, spin dash, slopes, boost pads,
  loops you build, tunnels, two heroes, SONICHU's one-per-level spark.
- **Modes:** 8 build slots, a 40-level campaign in 8 worlds, a 100-lives challenge, export/import of
  levels, music player, hero select.
- **Editor:** 8 tabs (LAND, BLOK, ITEM, FOES, BOSS, GIZM, SPIN, PLAT), undo/redo, stamp, fill, hand
  pan, zoom, minimap, play-from-here, course panel, start card.
- **Parts:** ground, brick, hard, ? blocks, hidden block, note block, ledge, pipe, conveyors, spikes,
  spring, coin, checkpoint, burner, fire bar, start, goal, key and door, lift, falling lift, warp
  pipe with a sub area, slopes, boost pad, loop, tunnel.
- **Power-ups:** three. Grow (a mushroom), Bolt (a monitor that fires), Star.
- **Enemies:** walker, shellback, swooper, spiker, five bosses including Dr. Gatorman.
- **Conditions:** eight clear conditions. Six themes, four art styles.

The spine is strong and unusual. Loops, tunnels and a spin dash are things Mario Maker cannot do.
The gaps below are about giving players more *verbs* and more *parts*, not about copying 3D World.

---

## 2. What the other two have that we do not

### Power-ups

| SMM power-up | Verb it adds | In Somari Maker |
|---|---|---|
| Super Mushroom | one extra hit | Yes (Grow) |
| Fire Flower | a thrown projectile | Partly (Bolt monitor) |
| Super Star | invincible run | Yes |
| Super Leaf (SMB3) | tail spin, slow fall | **No** |
| Cape Feather (SMW) | glide, dive | **No** |
| Frog Suit (SMB3, 3.0) | swim well, run on water | **No** |
| Power Balloon (SMW, 3.0) | float upward | **No** |
| SMB2 Mushroom (3.0) | pick up and throw | **No** |
| Super Acorn (NSMBU, 3.0) | glide, cling to walls | **No** |
| Boomerang Flower (3D World, 3.0) | a returning throw | **No** |
| Propeller / Cannon / POW boxes | rise, shoot, shake the screen | **No** |
| Mystery Mushroom (SMM1) | 153 costumes, a new look | **No** (two fixed heroes) |
| Yoshi | ride, eat, spit | **No** |

So the biggest single hole is this: we have three power-ups and almost every one of them is a
variant of "hit harder". Mario Maker's power-ups change *movement*: float, dive, climb, swim, throw.

### Course parts

| SMM part | Why it matters | Ours |
|---|---|---|
| ON/OFF switch | flips blocks, rails, conveyors; the best puzzle part in SMM2 | **No** |
| P-switch | bricks become coins and back | **No** |
| Seesaw | a physics toy, great with weight | **No** |
| Snake block | a platform that follows a drawn path | **No** |
| Swinging claw | a moving hook that carries you | **No** |
| Parachute | makes a falling thing slow | **No** |
| Clear pipe | a see-through route with branches | **No** |
| Track / rail | a drawn line for platforms | **No** |
| Banzai Bill, Mechakoopa, Koopalings | big set-piece enemies and real bosses | **No** |
| Angry Sun | a chasing hazard | **No** |
| Dry Bones shell | a wearable shell | **No** |
| Lava lift, burner variants | hazard timing | Partly |

### Modes and systems

| SMM feature | Ours |
|---|---|
| World map you build (8 worlds, 40 courses) | A generated campaign, no map editor |
| Local and online multiplayer (co-op and versus) | Single player |
| Story mode with jobs and rewards | Campaign only |
| Course World: upload, browse, rate, download | Export to a file on the SD card |
| Ninji speedruns and ghost racing | Best time per level |
| Costumes (Mystery Mushroom) | Two heroes |
| Shake an item for its variant | Tap again for a variant (conveyors, spring, burner) |
| Day / night themes | Six themes, no night toggle |

---

## 3. Ten upgrades, ranked for this engine

Ranked by "new play per line of code", not by fame. Each one names where it lands.

### 1. The Feather: glide and dive (new power-up)

A cape on the hero. In the air, hold A to glide: fall speed drops to a quarter, forward speed holds.
Tap DOWN to dive: a fast diagonal that bounces off an enemy like a roll does, and breaks bricks on
landing. This gives the maker a whole course genre: long gaps, high routes, dive-through-brick
shortcuts. It is the closest fit to a spin-heavy game, because the dive can chain into a roll.

Where: one new item id in the ITEM tab, a state flag on the hero, and the physics line that already
handles the Underwater world's slow fall. Art: one sheet row in `tools/gen_maker_art.py`.

### 2. ON/OFF switch and ON/OFF blocks (new part and block)

A switch you hit, and a second block type that is solid only when the switch is ON (or only when it
is OFF). SMM2's best puzzle part. With our conveyors and lifts, one switch already gives real
contraptions. Also flips conveyor direction.

Where: GIZM tab gets the switch; BLOK tab gets the red and blue block, each with a tap-again
"solid when ON / solid when OFF" variant. The collision pass already asks "is this solid".

### 3. P-switch and coin bricks (new part)

Hit the P-switch and every brick of that kind turns into coins for eight seconds, then back. It
turns collecting into a timed route, which is exactly what a speed game wants.

Where: GIZM tab, one new item; the block table needs a "swap on timer" flag.

### 4. Costumes: more than two heroes (SMM1's Mystery Mushroom)

Let a level place a costume pickup that swaps the hero's look for that level only. Our art pipeline
already draws any 16x16 sheet, and the hero select already swaps looks. Ten costumes, each with one
small trait, is a cheap way to make levels feel different: a heavy one who cannot jump high, a fast
one, one who floats.

Where: ITEM tab, a costume item; a small table of look + trait; the build script already accepts
custom hero art (`--heroA`).

### 5. Build a world map (SMM2's Super World)

We generate a campaign. Let players place their own eight slots on a 7x4 map with paths, a castle at
the end, and Toad houses. This is the feature that turns eight levels into a game, and it uses the
editor we already have.

Where: a new mode in the slot menu, a second grid, and a save block after the slots.

### 6. Co-op on one cartridge (SMM2 multiplayer)

Two heroes, one screen, one camera: player 2 is a second spin ball. The DS has local wireless and
the pad; nothing else in the game needs it. A two-player run of a built level is the most social
thing a handheld maker can do.

Where: `mk_game.h` already loops one hero; the second slot exists in the hero table.

### 7. Throwing: pick up, carry, throw (SMM2's SMB2 mushroom)

A power-up that lets the hero pick up a shellback or a block, walk with it, and throw it. New verb,
new puzzles (carry a spring to a wall), and it makes our existing enemies into tools.

Where: one item + a "held" pointer on the hero + a throw arc.

### 8. Track: draw a line for a platform (SMM2)

Draw a path with the stylus; a platform follows it, at one of three speeds. We already draw and
store polylines for the loop rail. This is the largest of the cheap ones.

Where: PLAT tab; a path list per level; the lift code becomes a follower.

### 9. Night mode per theme (SMM2)

A single toggle in COURSE settings that darkens the palette, turns on the fire bar glow, and adds
one hazard. Cheap to build because every colour is a palette index, and it doubles the look of six
themes.

### 10. Ghost racing against your own best run (Ninji speedruns)

Record the hero's position every frame for the best time, replay it as a translucent ball. Speed
games are the heart of a Sonic-style maker and we already store best times.

Where: a small ring buffer on the SD card, one extra draw.

---

## 4. Three power-ups that fit Somari better than Mario's

Copying the Fire Flower is the weak move. These are ours:

1. **Spark Bloom** — the ranged flower, but it fires a short bolt that also charges the spin. Three
   shots, then it fades. Ties shooting to the roll instead of replacing it.
2. **Ring Shield** — one hit is absorbed, and the shield can be thrown (it becomes a rolling ring
   that kills on the way out). A defensive power-up that still rewards aggression.
3. **Feather** — glide and dive, as above. The double of the cape but tuned to chain into a roll.

A rule for all of them: a power-up must not make rolling pointless. Grow and Star already sit on
top of the spin; a new one should add a route, not a safer way to walk.

---

## 5. What I would build first

**The Feather, end to end.** One item in the tab, one sheet row, one state, and three physics lines:
glide, dive, brick break. It is the smallest change that adds a new kind of course, and it proves
the power-up pipeline (art, tab, save, start card, HUD) before the bigger parts.

Then **ON/OFF switch and block**, because it is the cheapest real puzzle part and it pairs with the
conveyors we already have.

Leave alone: a 3D World style (our engine is 2D by design), online services, and a 100-course
Course World. Those are platform features, not ours.
