# Getaway Valley — one game out of the whole studio

Getaway Valley is a single open-world town that borrows working systems from the studio's engines. It is not a menu of
demos: every loop pays into one cash goal, one XP track and one town.

| Borrowed from | Where it lives | What it does in the valley |
| --- | --- | --- |
| **Cruise / Richmond car physics** | `kit/nrphys.js` (`Ph.car`, the handling table) | The car, the police car and the race rival all drive the real handling table (mass, top speed, accel, grip, slide, gears). |
| **Racing / kart rivals** | same table plus checkpoints | The street race: four checkpoints, a timer, a rival car on the same physics, a purse. |
| **Wrestling 64** | `kit/nrwrestling64.js` (`W.MOVES`) | The gym bout: Z jab, X body slam, C stunner with a spirit meter; table damage and startup. |
| **Skateboarding** | `kit/nrarcade.js` (`Sk.TRICKS` values) | The park: Z ollie, X flip, grind the rails, bank the points. |
| **3D job sim (Convenience Store)** | shift loop | The diner shift: sweeping bar, Z in the green, three mistakes and you are done. |
| **Puzzle engine** | box-pushing | The museum: three crates, three plates, arrows push, Z resets. |
| **God sim** | shrine | The plaza shrine: pay for a permanent speed blessing (stacks). |
| **Platformer** | jump | Space hops on foot, with gravity and a landing clip. |
| **RPG / XP** | levelling | Jobs, bouts, crops, tricks, fish, puzzles, races and relics give XP; each level is +3% foot speed. |
| **ICW open world** | `kit/nr3d.js` | Nine blocks of streets, nine places, a minimap, a day/night clock. |
| **Moonlight Holler DS** | `kit/nrmoonlight.js` | The farm plot: Moonlight's turnips, pumpkins and carrots, days and sell prices. |
| **Every other game** | relics, faces, radio | Twelve relics (one per engine) with a line of canon each, six named faces with spoken lines, five radio station names. |

## How to play (studio or desktop window)

Start outside the garage.

- **On foot:** Up/Down walk, Left/Right turn, C sprint, **Space jump**, Z act, X second action, V board.
- **In the car:** Up gas, Down brake, C handbrake, Z out, **X street race** (near the garage), **R radio**.
- **Z acts** at: garage (get in), diner (clock in), gym (fight), farm (plant/water/harvest), museum (crate puzzle),
  pond (fish), plaza (getaway job), and beside a face (talk).
- **X acts** at: plaza (shrine blessing), park while on the board (bank points), in a fight (body slam), in the air on
  the board (flip), at the garage in the car (race).
- **Getaway jobs:** reach the marker before the timer, then lose the police; get caught on foot and you drop 20%.
- **Relics:** twelve, on road intersections, marked cyan on the minimap; all twelve pay the relic bonus.
- **The clock:** the sky dims and the fog closes in at night; the day turns at the configured length, and watered
  crops grow a day each turn.
- Reach the cash goal to clear the valley.

## Where it is editable

Everything is data in the **Getaway** tab (`editor/editor_getaway.js`) and in `project.getaway`:
title, cash goal, start cash, seed, day, police, day length, all-relic bonus, which car (with the live handling
numbers), job pay/customers/window, diner, opponent name/HP/purse/pace, skate bank, crop days/yield/sell, the race
purse/timer, fish price/casts/window, puzzle prize, shrine cost/speed, the **twelve relic names and lines**, the
**six faces' names and lines**, the **five radio stations**, and the nine town colours. The tab previews the real
engine.

Assistant tools: `getaway_data` (read it) and `getaway_set` (change any path, e.g. `race.pay`, `relics.0.name`,
`cast.2.line`, `fish.window`, `goalCash`).

Template: **Getaway Valley** (`nrtemplates.js`, id `getaway_valley`) starts a whole project on the Getaway tab with
`project.arcade = { mode: 'getaway', cfg: project.getaway }`.

## Honest limits

- This is a **studio / desktop-window** game (PC/Xbox package runs the same page). There is **no DS ROM**: that needs
  this open-world engine in C, and this machine has no BlocksDS/ARM toolchain.
- Each borrowed system is one working verb, not a deep port: no kart items, no real audio (radio is station names), no
  shoplifters in the diner queue, no dungeon under the museum.
- Verified headlessly by `tests/test_getaway.js` (56 checks: car handling, job, shift, bout, farm, skate, race, fish,
  puzzle, shrine, relics, faces, jump, levels, clock, template, tab wiring, tools). Not played in a browser here.
