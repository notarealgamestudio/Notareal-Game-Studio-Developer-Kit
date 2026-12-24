# No One Can Stop Mr. Domino 2 (built on the Domino Run engine)

Fan sequel for the owner's own enjoyment, PlayStation (PSn00bSDK). The folder keeps its old name
(`domino_run_psx`) because it started life as Domino Run, the Quick Mart level. The owner asked on
2026-12-24 to use Domino Run as the base for the new ROM; this is that build. The plan is
`docs/MR_DOMINO_2_PLAN.md`.

## What is in this build (2026-12-24)

- Boot splash, then the title **NO ONE CAN STOP MR. DOMINO 2** with the controls and the studio name.
- **Character select** with five characters (MR. DOMINO, MISS DOMINO, BRUCE, PIERRE, DAM?), each with its own
  body colour and headband. **SPEED SELECT** with SLOW and FAST.
- **Seven stages**, each with a stage card, its own backdrop/fog/floor/track colours, its own set of fixtures,
  five gadget names and a music transpose:
  1. QUICK MART (the Domino Run stage)
  2. TOY STORE
  3. DINER KITCHEN
  4. VIDEO ARCADE
  5. BEACH BOARDWALK
  6. TRAIN STATION
  7. DOMINO FACTORY (final)
  Themes 2-7 are the proposals in the plan (section 6); the owner can still pick or replace them.
- Stage rules from the plan: **88 dominoes** at the start of each stage, refilled by the four crates (+60 each);
  SLOW/FAST speed, dash with CIRCLE, jump with SQUARE, hold X to lay, steer with LEFT/RIGHT; the chain starts
  after the first dominoes and stops at a gap or catches Dom.
- **Pause** with START (RESUME or SELECT for TITLE). Results screen with **PLACE**, TRICKS, **DOMINOES LEFT
  BEHIND**, **NUMBERS LEFT**, SCORE and RANK, then the next stage. Clearing stage 7 shows the ending screen
  with the final score. START on the fail screen retries the current stage.
- Synth music and sound effects from the Domino Run engine (no owner-disc assets are in this repo).

## What is NOT in this build yet

The original 1998 look: textured stage floors, the ripped character meshes and DMN animations, the original VAB
music and SFX, the STR intro/ending movies, the memory-card save and the stage tools (`png2th4`, `obj2tmd`,
`mid2seq`, map editor). The flat-shaded boxes, the reused gadget visuals (a soda tower, register, cart,
slushie and fireworks in every stage, only renamed per theme), and the single Quick Mart loop shape are all
from Domino Run. See `games_source/mr_domino_2_psx/` for the owner-disc-asset version and the plan sections 4-8.

## Build

Needs PSn00bSDK 0.24 (prebuilt Linux zip, bundled mipsel toolchain), CMake and Ninja:

    python3 tools/make_assets.py build_assets
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake -DPSN00BSDK_TC=<sdk> \
          -DCMAKE_BUILD_TYPE=Release -B build .
    cmake --build build        # build/mr_domino_2.bin + .cue

`tools/make_assets.py` writes the splash, sine table, synth sounds and track into `build_assets/`; Pillow is
optional (on this machine it is missing, so the splash raw is blank in a host test build; with Pillow it draws
the NOTAREAL logo from `n64/nr_logo.png`).

## Testing without a console

    node ds/tests/test_mrdom2_run.js

It generates the synthetic assets, compiles the whole engine against the stand-in PlayStation headers in
`ds/tests/host/psx/` with `-DNR_AUTOTEST`, and plays it on the PC: 39 checks cover the title, all five characters
and wrap-around, SLOW/FAST, stage card and 88-domino supply, pause and resume, a stopped chain and retry, the
stage palette and gadget names, and the test bot playing all seven stages to the ending screen. The harness
checks rules and screen flow, not the console's pictures, timing or sound. The built ROM has NOT been booted in
an emulator or on the RG DS Plus (no PSX BIOS/emulator here).
