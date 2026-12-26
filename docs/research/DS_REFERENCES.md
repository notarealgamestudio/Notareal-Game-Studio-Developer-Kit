# DS games the owner sent, and what each one is for

The owner sends DS ROMs so real numbers can be taken from a finished game instead of guessed. This file says what each
file is, so nobody has to download and identify it twice.

**The ROMs are copyrighted game data. They stay outside the repository, in `/tmp` on the machine that ran the
extraction. No ROM, no decompressed game asset and no extracted table is committed here.**

| File the owner sent | What it really is | Size | Used for | State |
|---|---|---|---|---|
| Tony Hawk drive link (first) | **Tony Hawk's Proving Ground** (DS, 2007), title `TONY HAWK PG`, code `YT9E`, Rev.00 | 64 MB | skater movement, ramps, vert air, camera per state | boots headless; tutorial level reached and a savestate kept; no physics number yet |
| Transformers drive link (second) | **Transformers: Autobots** (DS, 2007), XenoPhobia release, file `1161 - Transformers - Autobots (U)(XenoPhobia).nds`, sent as a `.7z` | 64 MB | open 3D world: how the camera follows the player, how the world streams | downloaded and unpacked; not booted yet |
| Wrestling drive link (third) | **WWE SmackDown vs. Raw 2010** (DS, 2009), title `SMACKDOWN 10`, code `CXUE` | 128 MB | how a wrestler moves through a move, timing and impact | downloaded; not booted yet |
| Wrestling drive link (fourth) | **TNA Impact: Cross the Line** (DS), title `TNAIMPACTCRL`, code `BTXE` (`BTXES5`), Rev.00, md5 `13a49d0ddc0fddb511a1a249542b20a6` | 64 MB | two-man move timing, sell/down time, top-rope dive, move classes and clip phases | decoded statically; not booted |

## The extracted data, in one place

- `docs/research/DS_BODY_AND_LANDING_DATA.md` - **read this first.** Move sets, skeletons, falls, landings, gravity and
the rules that stop a body sinking into the floor, for both the skater and the wrestler.
- `docs/research/sk8land/MOVES_AND_RIG.md` - 107 tricks with their types, 208 animation clips, the ped rig, the measured
  ollie and landing.
- `docs/research/svr2010/CODE_AND_ANIM.md` - pass 2: the NitroFS (7,709 files), the 17 ARM9 overlays and all 2,074
  clip headers (giver median 20 frames, taker median 121; `.mpf`/`.apf` are model packages, not move tables).
- `docs/research/svr2010/MOVES_AND_RIG.md` - 2,074 move clips in pairs, the wrestler model and bone names, a measured
  throw and a body still down 2.2 s later.
- `docs/research/tna2010/CODE_AND_ANIM.md` - TNA Impact: Cross the Line (DS): the 2,892 NitroFS files, the
  single 634,520 B ARM9, the `world/structor3` move database and all 1,024 `.dsan` clips (259 `_A`, 260 `_V`, 505
  singles; 217 paired bases in lockstep, A median 120 and V median 125 frames; lying idle 75, get-up 55, aerial
  crossbody 60; phased finishers and five-phase submissions). `README.md` there has the quick numbers.
- `docs/research/transformers/OPEN_WORLD_DATA.md` - how the open world moves: 1,528 scene matrices, 30 Hz scene, 1.0-1.3
  KB of world data a frame.

## Why each one is the right pick

- **Proving Ground** is the Vicarious Visions DS Tony Hawk engine. The owner's own upgrade plan names it as the target,
  and its ARM9 carries the same skater state names as the *American Sk8land* notes (`Air off Vert`, `Vert to Ground`,
  `Vert Transition`, `Bail After Plant`), so the two games share the engine.
- **Transformers: Autobots** is a free-roaming 3D DS game from the same era with a follow camera. It is the reference
  for the ICW open world: how far the camera sits, how fast it turns, how the ground is kept under the player.
- **SmackDown vs. Raw 2010** is the last DS wrestling game before the series moved on. It is the reference for the
  wrestling side: how long a move takes, where the two bodies are at each key frame, and what the impact does.

## How to get numbers out of one

The method that works is in `docs/research/sk8land/` (`reach_game.py`, `pg.py`, `hunt.py`): boot the ROM headless in
DeSmuME, drive it with scripted pad and touch input to the place that shows the behaviour, save a snapstart, then read
memory and set read, write and exec breakpoints to follow the game's own code.

Two rules learned the hard way:

1. A DS ARM9 binary copied out of the cartridge starts at RAM `0x02000000`, so **file offset = RAM address − 0x02000000**.
   Adding the cartridge header offset (`0x4000`) on top reads the wrong bytes and makes real code look like data.
2. Some hot code is copied into the ARM9 instruction cache (ITCM) and runs from `0x01FFxxxx`. A breakpoint on the RAM
   copy of that function never fires; the breakpoint has to go on the cached copy.
