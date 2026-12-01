# NOTAREAL WRESTLING 64

A real Nintendo 64 wrestling engine, written for this kit and built with libdragon. It is an original
engine with original wrestlers and move names. The design was studied from AKI's N64 wrestling games and
from the public AKI Anvil notes at <https://martymonero.com/blog/aki-n64-wrestling-move-format> and
<https://martymonero.com/tools/aki-anvil>; no AKI code, ROM data, textures, music or wrestler likeness is
used.

## What is in the match

- **Spirit meter.** Strikes, taunts and moves build spirit. At 100, the next close grapple with B is the
  wrestler's finisher; a finisher spends the whole bar and cannot be reversed.
- **Weak and strong strikes.** A is the quick strike. B at range is the strong strike. Close up, B starts a
  front grapple and the stick picks the direction (up / down / left / right). From behind it is the back
  grapple.
- **Timed reversals.** Z blocks. Pressing Z as the opponent starts a move opens a short reversal window;
  the reversal chance uses technique and CPU difficulty. Finishers ignore reversals.
- **Limb damage.** Head, body, arm and leg damage accumulate. Damaged legs make movement slower and make
  kick-outs harder; head damage lengthens hit stun. The Rules toggle can turn limb damage off.
- **Pins and rope breaks.** C-down starts a pin on a downed opponent. The defender mashes A/B to kick out;
  the count is three seconds. Being near the ropes breaks the pin unless the match is No DQ.
- **Running, ground and top-rope moves.** R runs. The running slot is selected while running; the ground
  slot when the opponent is down; the top-rope slot when the attacker is in a corner and the opponent is
  down.
- **Ten match types.** Adds TLC (a ladder under a belt hung over the ring, tables that break when a fighter is thrown through them, chairs to pick up and swing; no pins, win by climbing and taking the belt, and a hit knocks the climber off) and Exploding Barbed Wire (barbed ropes that cut fighters thrown into them, no rope breaks, and every 12-17 seconds one ring edge arms and then explodes, hurting anyone standing there). Cage Escape now knocks climbers off and punishes fighters thrown into the wall. The older list:  Singles, No Disqualification, 2 out of 3 Falls, Triple Threat, Fatal 4-Way, Last
  Man Standing (ten count), Iron Man (most falls when time expires) and Cage Escape (climb out at a corner).
  In a cage and in Last Man Standing, pins are disabled. The cage AI walks to a corner and climbs too.
- **Four wrestlers on screen.** The menu picks a wrestler and an opponent; Triple Threat and Fatal 4-Way
  fill the remaining places from the roster. A wrestler's look, colours, stats, AI style and finisher all
  come from the project.

## Controls

| Input | Action |
| --- | --- |
| Stick / D-pad | Move; the stick direction picks a front-grapple direction |
| A | Weak strike / get up / kick out |
| B | Strong strike at range, grapple close, finisher at full spirit |
| Z | Block; press as a move starts to reverse |
| R | Run (changes the move slot while running) |
| C-down | Pin a downed opponent |
| C-up | Taunt (builds spirit) |
| C-left | Climb the cage at a corner (Cage Escape); in TLC pick up a chair or climb the ladder |
| Start | Pause |

The ROM opens on the NOTAREAL logo, then **Choose Wrestler → Choose Opponent → Match Type**.

## The editor: Fight tab → Nintendo 64

The N64 panel is in **Fight** for every project. It is separate from the DS wrestling panel because the two
engines have different move data and different ROMs.

- **Title, match type, arena, CPU, time and rules** are written into the ROM's `WR64` section.
- **Move Lab** shows one fold-out per wrestler. Pick a finisher and an AI style, then fill the twelve move
  slots. Only moves that fit the slot are offered (finishers for the finisher slot, ground moves for the
  ground slot, and so on). The five AKI-style presets are Balanced, Striker, Grappler, Flyer and Powerhouse.
- **Export / import move data (JSON)** moves a moveset between projects without moving the whole project.
- **Export Nintendo 64 wrestling ROM (.z64)** patches the project's section into the prebuilt engine ROM
  and downloads it. The project's title is the ROM name.

Every wrestler uses the same 24-move table; the slots choose which twelve that wrestler can use. The frame
data (startup / active / recovery, damage, body part, reversal difficulty) is fixed in C so a move cannot
be given impossible timing in the editor. A coder can change the table in
`ds/engine/wrestling64/source/match.c` and rebuild the ROM.

## Data format

The editor writes an `NRGDATA1` block with one `WR64` section:

```
offset  size  field
0       4     "WR64"
4       1     version (1)
5       1     wrestler count (2-4 used by the menu)
6       1     match type 0-7
7       1     arena 0-2
8       1     difficulty 0-2
9       1     minutes
10      1     rules bits: 1 rope break, 2 count-out (reserved), 4 reversals, 8 limb damage
11      1     rounds (2 for 2 out of 3 falls)
12      32    title
44      12    ring / mat / rope / apron RGB colours
56      3     crowd / lights / logo flags
57      4     reserved
64      52*n  wrestlers
```

Each wrestler record is 52 bytes: 16-byte name, look bytes, finisher, heel flag, strength, speed, endurance,
technique, spirit gain, weight class, AI style, taunt, twelve move indices, three clothing colours and two
padding bytes. The C structs and the JavaScript writer agree at 64 and 52 bytes; the host C test asserts it.

`ds/kit/nrwrestling64.js` is the only writer/parser. `NRKit.patchROM` finds `NRGDATA1` in the prebuilt
`.z64` and copies the block over the 64 KiB data slot, so the exporter never needs to rebuild the engine.

## Building the engine

The engine needs the libdragon MIPS toolchain:

```bash
cd ds/engine/wrestling64
export N64_INST=/path/to/libdragon
export PATH="$N64_INST/bin:$PATH"
make -j4
```

The output is `nr_wrestling64.z64` (4 MiB, header `80 37 12 40`). The repository also keeps the built ROM
so the editor can export without a toolchain. `make clean` removes the build.

Tests:

```bash
# match core, host compiler (no N64 SDK)
cc -std=c99 -Wall -Wextra -Werror -I ds/engine/wrestling64/source \
   ds/tests/test_wrestling64.c ds/engine/wrestling64/source/match.c -lm -o build/wr64/test_wrestling64
./build/wr64/test_wrestling64

# data writer / parser
node ds/tests/test_wrestling64.js
```

CI runs both. The match core is deliberately separate from rendering so the rules can be tested without an
N64 emulator.

## Limits (honest)

- **Not booted on an N64 emulator here.** The ROM compiles, links, has a valid header and contains the
  expected strings; the match core and the data writer are tested on the host. No N64 emulator is installed
  on this machine, so "it boots and draws" is not claimed.
- **No pose-by-pose move editor.** The engine uses a fixed 24-move table. You choose the twelve slots and
  the finisher; adding a new animation means editing C and rebuilding.
- **No in-editor match preview.** Export the `.z64` and open it in ares, Mupen64Plus / RetroArch or on a
  flash cart.
- **Four wrestlers in the match menu**, regardless of roster size. The data format allows more, but the
  selection UI shows four.
- **The arena is software-rendered** (no RSP microcode), which keeps it compatible with stock emulator
  settings and flash carts but limits polygon counts and effects.


## Roster, story modes, unlocks and create-a-wrestler

- **Roster.** Ten wrestlers by default: four men, four women and one unlockable of each, plus a custom slot. The
  editor can send up to fifteen wrestlers. A wrestler with `unlock` 1 opens when the women's story is cleared,
  `unlock` 2 when the men's story is cleared (header byte 50 of the wrestler record, `pad[0]` in `wr64.h`).
- **Story modes.** Men's story *Road to the Iron Belt* and women's story *The Velvet Riot*: six chapters each
  with a story card, a different match type per chapter (Singles, Falls, Triple Threat, TLC, Exploding Barbed
  Wire, Cage for the men; Singles, No DQ, Falls, Barbed Wire, TLC, Cage for the women), rising CPU level. A loss
  retries the chapter. Clearing the women's story unlocks the male unlockable and the men's story unlocks the
  female one.
- **Create a wrestler.** Name, sex, skin, hair, hair colour, build, outfit, trunks/boots/accent colours, four
  stats from a 280-point pool, and a finisher, with a turntable preview. It fills the custom slot, which then
  appears in Exhibition.
- **Saving.** Unlocks and the custom wrestler are stored in cartridge EEPROM (60 bytes). The ROM is built with
  save type `eeprom4k`. If the cartridge has no EEPROM the game keeps them until power off and says so on the menu.
  This has not been tested on real hardware.
- **Figures.** Wrestlers are jointed, keyframed figures (`source/fig.c`); throws and slams move the held opponent;
  wear (sweat, bruises, torn hems) is drawn. Submissions are a mash struggle with a meter: rope break, escape or tap out.
