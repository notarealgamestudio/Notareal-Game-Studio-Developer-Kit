# NOTAREAL WRESTLING 64

A real Nintendo 64 wrestling engine, written for this kit and built with libdragon. It is an original
engine with original wrestlers and move names. The design was studied from AKI's N64 wrestling games and
from the public AKI Anvil notes at <https://martymonero.com/blog/aki-n64-wrestling-move-format> and
<https://martymonero.com/tools/aki-anvil>; no AKI code, ROM data, textures, music or wrestler likeness is
used.

## What is in the match

- **Grapple first (the AKI tie-up).** A starts a grapple: a tap is a weak tie-up (collar-and-elbow), held for
  about a sixth of a second it is a strong one. Locked up, the winner has about a second to pick the move: A or B
  with the stick. From a weak tie-up every wrestler has the same weak set (headlock takedown, hip toss, snap mare,
  arm wrench; knee lift, headbutt, elbow smash on B). From a strong tie-up A + stick is the wrestler's own four
  front grapples and B is his spare slot. From behind it is his back grapple. Z in a weak tie-up is an Irish whip
  toward the stick: he runs to the ropes and back, and B (his running move) or A (body slam) catches him on the
  way back. Waiting too long lets him break free. A tie-up on the ropes steps back toward the middle.
- **Weak and strong strikes.** B taps for the quick strike, held for the strong one. Running (Z) with A or B
  is the running attack.
- **Spirit and SPECIAL.** Moves you land and taunts raise spirit; moves you take lower it. When it peaks the
  wrestler is SPECIAL! for ten seconds (more momentum stretches it): the finisher is available (strong tie-up,
  then B), reversals come easier and he takes a little less damage. Then it falls back to 70. A finisher spends
  it and cannot be reversed.
- **Timed reversals.** R blocks when held. Tapping R in the last moment before a strike or move lands reverses
  it; the move's own reversal rating, the defender's technique and spirit (and SPECIAL) set the odds. Caught in
  a tie-up, one early R can turn it around so you hold him instead.
- **No health bar.** As in the AKI games the HUD shows the spirit meter (flashing SPECIAL) and a damage
  readout per body part (head, body, arms, legs), green to yellow to red. Kick-outs and taps depend on that
  damage and on spirit.
- **Downed opponents.** A at his head pulls him up into a tie-up (anywhere by the ropes, too); A at his feet is
  a leg lock; B stomps (or the top-rope move from a corner); C-down pins. Away from the ropes the CPU pins, by
  the ropes it drags him up.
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
| Stick / D-pad | Move; in a tie-up the stick picks the move |
| A | Grapple: tap weak tie-up, hold strong tie-up; in a tie-up, the A move; get up / kick out |
| B | Strike: tap weak, hold strong; in a tie-up, the B move (the finisher in a strong tie-up while SPECIAL) |
| R | Block when held; tap in time to reverse a strike, a move or a tie-up |
| Z | Run (A or B while running is the running attack); in a weak tie-up, Irish whip |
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

### Frame time: measuring it on a PC

The renderer is a CPU rasteriser, so "the frame rate is low" needs numbers, not guesses. `ds/tests/wr64_frame_bench.c`
compiles the real front end (`source/main.c`, included directly so the same static draw code is timed) against a
stub libdragon (`ds/tests/host/libdragon.h`) and plays a CPU-vs-CPU match, timing the simulation, the scene,
the HUD, the 16-bit to 32-bit present and the audio mixer separately:

```bash
cc -std=gnu99 -O2 -I ds/tests/host -I ds/engine/wrestling64/source -I n64 -Dmain=wr64_real_main \
   ds/tests/wr64_frame_bench.c ds/engine/wrestling64/source/match.c ds/engine/wrestling64/source/fig.c \
   ds/engine/wrestling64/source/assets.c ds/engine/wrestling64/source/nrg_data.c -lm -o /tmp/wr64_frame_bench
WR64_STAGES=1 /tmp/wr64_frame_bench 240 0    # 240 frames, match type 0 (singles); 4 = four-way
```

It prints a per-stage breakdown, the cost of a frame that re-projects the arena versus a frame that replays the
cached backdrop, the frame-work counters (`wr64_stat_rebuild`, `wr64_stat_crowd`, `wr64_stat_passes`,
`wr64_stat_bytes` in `main.c`), and checks that the simulation still gets 60 ticks a second at 16, 33 and 50 ms
frames. Read the numbers as **x86 ratios and counts of work**, never as N64 milliseconds: there is no RDRAM, no
cached/uncached split and no display in the host build.

`ds/tests/wr64_shot.c` renders one match frame to a PPM the same way, so an arena, crowd-lighting, figure-detail
or HUD change can be looked at without an emulator (build it against an older source tree to get a before/after
pair).

### The frame rate work (2026-12-08)

Measured with the two files above (x86, same machine, before = the source at HEAD before this work):

| Stage (240 frames, singles) | before | after |
|---|---|---|
| scene, whole frame | 0.252 ms | 0.221 ms |
| scene, a frame that re-projects the arena (43 of 240) | 0.619 ms | 0.556 ms |
| scene, a cached frame (197 of 240) | 0.172 ms | 0.148 ms |
| stands/stage (`draw_arena_static`) | 0.158 ms | 0.150 ms |
| ring, mat and apron | 0.189 ms | 0.154 ms |
| wrestlers (2 figures) | 0.120 ms | 0.088 ms |
| crowd sprites (`draw_fans`) | 0.022 ms | 0.014 ms |

Four-way match, wrestlers: 0.273 ms -> 0.205 ms for four figures.

What changed:

- **The match runs at its intended speed at any frame rate.** The loop called `wr_step` once per *drawn* frame,
  so at 20 fps the match itself ran at one third speed and reversal windows were impossible to hit. `sim_ticks()`
  accumulates real time and hands the core the 60 Hz ticks the frame owes (max 4, so a stall cannot fast-forward),
  with edge presses only on the first tick. The core still counts in ticks; no rule changed.
- **Unlit textured fills.** The stands, apron, mat and crowd are drawn at fixed light levels, so their textures are
  pre-shaded once (at load) and the rasteriser's new unlit path skips the per-pixel light multiply; the tron and the
  wrestlers keep their lit path, so the picture is unchanged (verified by rendering the same frame before and after).
- **Cheaper crowd billboards**: 16.16 texture stepping instead of a divide per pixel.
- **Figure level of detail** (`fig_detail` in `fig.c`, set from how tall the figure projects): 8-sided limbs and the
  painted face instead of the face/shirt textures below 62 px, 6-sided and flat-shaded below 34 px. The select and
  create screens are close-ups and stay at full detail; `ds/tests/fig_sheet.c` defaults to full detail.
- **Counters and a benchmark** so the next change can be measured instead of guessed.

Not verified: the rebuilt ROM is not in this repository's hands (no MIPS/libdragon toolchain here), so the device
frame rate is unknown; the numbers above are a PC's. The arena still re-projects every time the camera crosses a
1/8 m grid cell (43 of 240 frames in the benchmark) - that remains the most expensive frame and is the next target.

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

## Studio moveset: 16 slots, 85 moves and the cartridge fold-down

The cartridge's move table is fixed at 24 entries (`WR_MOVE_COUNT` in `wr64.h`, `MOVES[24]` in `match.c`), and
the prebuilt `.z64` in this kit was compiled before this work, so it still plays those 24 moves. Everything below
lives in the studio engine (`ds/kit/nraki.js`), which Test Play, the Windows page/ZIP and the PSX page all run.

- **Library.** `W.MOVES` now holds 85 moves: the original 24 plus strong strikes, running attacks, front and back
  grapples, submissions, ground and top-rope moves, a whip, corner and rebound attacks, springboards, signatures
  and eight more finishers. `W.ROM_MOVES` is still 24.
- **Studio slots.** `W.PC_SLOTS` adds four studio-only slots to the twelve cartridge ones —
  corner, springboard/aerial, rebound and signature — for sixteen in total. They are stored on the wrestler as
  `moves64` (the cartridge twelve stay in `n64moves`, which is what the ROM header writes).
- **Defaults by style.** `W.pcSlots(w)` builds a complete sixteen-slot set from the twelve cartridge slots and the
  wrestler's AI style, and drops an Irish whip into slot 4 and a submission into slot 6 so an AKI-style moveset
  works without opening the editor.
- **What each press reaches.** Strikes and grapples depend on range and stick direction; a whip sends the opponent
  into the ropes (rebound attack) or the turnbuckles (corner move); running into the corner offers the aerial; a
  full spirit bar offers the finisher and half a bar the signature. The old grapple formula returned slots 4-7,
  which left three of the four front grapples unreachable; it now returns 2-5.
- **ROM safety.** `W.romSlot()` folds any extended move onto a cartridge move of the same kind (`W.ROM_TWIN`), and
  `W.romFinisher()` only ever writes one of the cartridge finishers. `.z64` exports therefore stay valid and playable;
  they simply play the folded-down move. The card in the Wrestling tab shows both lists, and the cartridge list only
  offers cartridge moves.

## Engine features added for parity

- **Stamina.** Running, big moves and getting up spend stamina. An empty bar slows movement, cuts damage and takes
  the run away, and it refills while standing still or taunting. On-screen bar next to the spirit meters.
- **Irish whip, rebound and corner.** A whip walks the victim to the ropes or the turnbuckles; off the ropes they
  come back and can be met with a rebound attack (or reversed), and in the corner they are open to corner moves for
  two seconds. The AI uses both.
- **Submissions.** A submission holds the opponent in the middle of the ring, they mash to escape, the rope break
  rule ends it near the ropes and a held hold becomes a tap out.
- **Weapons.** TLC spawns two chairs, two tables and a ladder. Chairs are picked up with G (`pick` input), add damage
  and drop on a hit; whipped opponents crash through tables; the ladder is climbed for the belt.
- **Wake-up taunt.** V over a downed opponent builds spirit and brings them up instead of hitting them.
- **Pins.** Each of the three counts is its own mash struggle against a threshold that grows with damage and spent
  spirit, so a fresh wrestler kicks out and a worked-over one stays down. Rope breaks still apply under the rule.
  In simulated AI matches every match type now reaches a decision (singles end by pinfall in about fifteen seconds
  of match time; previously every match ran to a time-limit draw).
- **Signature moves.** Half a spirit bar; the finisher still needs a full one.
- **Graphics.** Tiered crowd with handheld signs and camera flashes, entrance stage, tron and lighting rig, ramp,
  barricades, ringside monitors, turnbuckle pads, sagging ropes, ring steps, painted mat logo, shadows, blood,
  limping, and the chair carried in hand.
- **Match feel switches.** `P.wrestle.n64.feel` holds stamina, weapons, wake-up taunt, blood, camera style, ramp,
  barricades, lighting rig, mat logo, crowd signs and reversal level. The Wrestling tab has a control for each.

## Still true

- The prebuilt `.z64` and PS-EXE cannot be rebuilt on this machine (no N64 or PS1 toolchain), so they still play
  24 moves and their own fixed rules; none of the above changes a shipped ROM.
- The studio engine is the shared match core for Test Play and the Windows exports, and `ds/tests/test_aki.js`
  covers the new states, the sixteen slots, the ROM fold-down, stamina, submissions, chairs, the ladder and a full
  simulated match per match type.
