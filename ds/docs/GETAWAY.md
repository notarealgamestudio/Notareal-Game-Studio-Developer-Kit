# Getaway Valley — one game out of the whole studio

Getaway Valley is a single open-world town that borrows working systems from the studio's engines. It is not a menu of
demos: every loop pays into one cash goal, one XP track and one town.

| Borrowed from | Where it lives | What it does in the valley |
| --- | --- | --- |
| **Cruise / Richmond car physics** | `kit/nrphys.js` (`Ph.car`, the handling table) | The car, the police car and the race rival all drive the real handling table (mass, top speed, accel, grip, slide, gears). |
| **Racing / kart rivals** | same table plus checkpoints | The street race: four checkpoints, a timer, a rival car on the same physics, a purse. |
| **Wrestling 64** | `kit/nrwrestling64.js` (`W.MOVES`) | The gym bout: Z jab, X body slam, C stunner with a spirit meter; table damage and startup. |
| **Skateboarding** | `kit/nrarcade.js` (`Sk.TRICKS` values) | The park: Z ollie, X flip, grind the rails, bank the points. |
| **3D job sim (Convenience Store)** | shift loop | Shifts at three workplaces — the diner, the store and the museum night desk — each with its own name, pay, customers, green window and bar speed; three mistakes and you are done. |
| **Third-person shooter / war game** | `kit/nr3d_war.js` (weapon, health, projectile loop) | Crew shootouts at the warehouse: waves of crew close in and shoot, three guns with their own damage, rate, magazine, spread and range, bounties, bodies left on the street, and an armed police pursuit that shoots at your car and PITs you at speed. |
| **Vehicle combat** | the same shooting loop from the car | The drive-by: X fires out of the car at the nearest crew member; hits taken in the car cost half health and raise heat. In a chase the police cruiser fires at your car and, alongside above the PIT speed, turns your rear quarter and half-spins you out. |
| **Puzzle engine** | box-pushing | The museum: three crates, three plates, arrows push, Z resets. |
| **God sim** | shrine | The plaza shrine: pay for a permanent speed blessing (stacks). |
| **Platformer** | jump | Space hops on foot, with gravity and a landing clip. |
| **RPG / XP** | levelling | Jobs, bouts, crops, tricks, fish, puzzles, races and relics give XP; each level is +3% foot speed. |
| **ICW open world** | `kit/nr3d.js` | Nine blocks of streets, ten places, a minimap, a day/night clock. |
| **Moonlight Holler DS** | `kit/nrmoonlight.js` | The farm plot: Moonlight's turnips, pumpkins and carrots, days and sell prices. |
| **Every other game** | relics, faces, radio | Twelve relics (one per engine) with a line of canon each, six named faces with spoken lines, five radio station names. |

## How to play (studio or desktop window)

Start outside the garage.

- **On foot:** Up/Down walk, Left/Right turn, C sprint, **Space jump**, Z act, **X shoot**, **R swap weapon**, V board.
- **In the car:** Up gas, Down brake, C handbrake, Z out, **X street race** (near the garage) or **X drive-by** when crew
  are close, **R radio**.
- **Z acts** at: garage (get in), diner / store (clock in), gym (fight), farm (plant/water/harvest), museum (crate
  puzzle), pond (fish), plaza (getaway job), warehouse (crew shootout), and beside a face (talk). Z also punches a crew
  member at arm's length, which wins over any other Z action.
- **X acts** at: fire the gun when crew are near or a shootout is running, otherwise the museum desk (clock in for the
  night shift), plaza (shrine blessing), park while on the board (bank points), in a fight (body slam), in the air on the
  board (flip), at the garage in the car (race).
- **Guns:** three weapons — pistol, shotgun, SMG — with their own damage, fire rate, magazine, spread and range; the
  shot auto-aims at the nearest crew member in range, empties reload automatically, and hits redden the screen and shake
  the camera. Going down costs 15% of your cash and puts you back outside the garage.
- **Getaway jobs:** reach the marker before the timer, then lose the police; get caught on foot and you drop 20%.
- **The police chase:** the cruiser opens fire at range whether you are on foot or driving, and at speed alongside it
  PITs your car (a yaw kick, a speed loss and chase damage). Outrun it by distance, or get busted on foot.
- **Relics:** twelve, on road intersections, marked cyan on the minimap; all twelve pay the relic bonus.
- **The clock:** the sky dims and the fog closes in at night; the day turns at the configured length, and watered
  crops grow a day each turn.
- Reach the cash goal to clear the valley.

## Where it is editable

Everything is data in the **Getaway** tab (`editor/editor_getaway.js`) and in `project.getaway`:
title, cash goal, start cash, seed, day, police, day length, all-relic bonus, which car (with the live handling
numbers), every **workplace shift** (place, name, pay, customers, green window, bar speed), your health, the crew's
health/damage/rate, the shootout waves, purse, bounty and heat, **the police chase** (shot damage, rate, range and spread;
PIT speed, spin, cooldown and damage), **every weapon's name, damage, rate, magazine, spread and
range**, opponent name/HP/purse/pace, skate bank, crop days/yield/sell, the race purse/timer, fish price/casts/window,
puzzle prize, shrine cost/speed, the **twelve relic names and lines**, the **six faces' names and lines**, the **five
radio stations**, and the town colours. The tab previews the real engine.

Assistant tools: `getaway_data` (read it) and `getaway_set` (change any path, e.g. `race.pay`, `relics.0.name`,
`cast.2.line`, `fish.window`, `combat.hp`, `weapons.0.dmg`, `jobs.1.pay`, `goalCash`).

Template: **Getaway Valley** (`nrtemplates.js`, id `getaway_valley`) starts a whole project on the Getaway tab with
`project.arcade = { mode: 'getaway', cfg: project.getaway }`.

## Honest limits

- This is a **studio / desktop-window** game (PC/Xbox package runs the same page). There is **no DS ROM**: that needs
  this open-world engine in C, and this machine has no BlocksDS/ARM toolchain.
- Each borrowed system is one working verb, not a deep port: no kart items, no real audio (radio is station names), no
  shoplifters in the diner queue, no dungeon under the museum, and the crew shootout is a street fight in an open town
  rather than cover-based firefights. The chase is one cruiser rather than escalating wanted levels, and the PIT is a
  scripted spin-out (yaw kick plus speed loss), not a physics-accurate hook.
- Verified headlessly by `tests/test_getaway.js` (84 checks: car handling, job, shifts at two workplaces, bout, farm,
  skate, race, fish, puzzle, shrine, relics, faces, jump, levels, clock, guns, crew shooting back, punch, weapon swap,
  the warehouse shootout and its police, the armed pursuit and its PIT, template, tab wiring, tools). Not played in a
  browser here.

## The handheld crash that came back (2026-12-11, evening)

`Get Away Drivers.z64` (md5 `956322ee`) crashes on the RG DS Plus again after the 11 December rebuild, and the cause was
the library, not the game: the libdragon installed in this machine at 11:10 was built from an unpatched clone, so every
ROM built after that time took library code the handheld's ARM64 core quits on. `n64/libdragon_compat.patch` is applied
and the library rebuilt; `n64/compat_scan.py` says PASS, and the ROM boots here through the logo, the title and car
select. The same note with the full cause is in `BMAC64_ENGINE_GUIDE.md` section 15.
