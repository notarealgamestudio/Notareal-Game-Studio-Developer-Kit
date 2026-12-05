# Getaway Valley — one game out of six engines

Getaway Valley is a single open-world town that borrows one working system from six of the studio's engines. It is
not six demos in a menu: every loop pays into one cash goal, and the town is one walkable 3D place.

| Borrowed from | Where it lives | What it does in the valley |
| --- | --- | --- |
| **Cruise / Richmond car physics** | `kit/nrphys.js` (`Ph.car`, the handling table) | The car you steal jobs in. Mass, top speed, accel, grip, slide and gears all come from the real table, so choosing another car in the Getaway tab really changes how it drives. |
| **Wrestling 64** | `kit/nrwrestling64.js` (`W.MOVES`) | The gym bout: Z jab, X body slam, C stunner with a spirit meter. Damage, startup and range are the wrestling move table's, not new numbers. |
| **Skateboarding** | `kit/nrarcade.js` (`Sk.TRICKS` values) | The park: Z ollie, X flip in the air (Kickflip 150, 360 Flip 300, Impossible 260…), grind the rails, then bank the points for cash. |
| **3D job simulator (Convenience Store)** | `kit/nr3d_store.js` shift loop | The diner shift: a sweeping bar, press Z in the green, three mistakes and you are done for the day. |
| **ICW open world** | `kit/nr3d.js` (grid, collision, first-person town) | The town itself: nine blocks of streets, six places (garage, diner, farm, park, gym, plaza) generated from one seed. |
| **Moonlight Holler DS** | `kit/nrmoonlight.js` (`M.DEFAULT.crops`) | The farm plot: Moonlight's turnips, pumpkins and carrots with their days-to-grow and sell prices; water them and they grow when the day turns. |

## How to play (studio or desktop window)

You start outside the garage. **Z** gets in the car, **Up/Down** drive, **C** handbrake. On foot **Z** acts (enter
the car, clock in, fight, plant/water/harvest), **X** is the second action (slam in a fight, flip on the board), **V**
gets on or off the board, **C** sprints.

- **Plaza (centre of town):** take a timed getaway job. Reach the marker before the timer for the pay; finishing it
  raises heat and a police car comes after you. Lose it by distance; get caught on foot and you drop 20% of your cash.
- **Diner:** clock in for a shift.
- **Gym:** fight the house wrestler for a purse.
- **Park:** skate, then bank the trick points.
- **Farm:** plant, water, harvest; watered crops grow at each day turn (every two minutes).
- Reach the cash goal to clear the valley.

## Where it is editable

Everything is data in the **Getaway** tab (`editor/editor_getaway.js`): title, cash goal, start cash, seed, day,
police on/off, which car (with the live handling numbers beside it), job pay and timer, diner pay/customers/window,
opponent name/HP/purse/pace, skate bank rate, crop days/yield/sell, and the six town colours. The tab previews the
real engine, and the Assistant can read and change the same data with `getaway_data` / `getaway_set`.

Template: **Getaway Valley** in the Templates list (`nrtemplates.js`, id `getaway_valley`) starts a whole project on
the Getaway tab with the mode already linked (`project.arcade = { mode: 'getaway', cfg: project.getaway }`).

## Honest limits

- This is a **studio / desktop-window** game (PC/Xbox package runs the same page). There is **no DS ROM** for it:
  that would mean writing this open-world engine in C, and this computer has no BlocksDS/ARM toolchain, so no
  cartridge is built or booted here.
- Each borrowed system is deliberately one working verb, not a deep port of that engine.
- The engine is verified headlessly (`tests/test_getaway.js`: car handling, job, shift, bout, farm, skate, template,
  tab wiring, tools). It has not been played in a browser on this machine.
