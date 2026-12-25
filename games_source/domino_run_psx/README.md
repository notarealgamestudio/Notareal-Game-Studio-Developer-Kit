# No One Can Stop Mr. Domino 2 (built on the Domino Run engine)

Fan sequel for the owner's own enjoyment, PlayStation (PSn00bSDK). The folder keeps its old name
(`domino_run_psx`) because it started life as Domino Run, the Quick Mart level. The owner asked on
2026-12-24 to use Domino Run as the base for the new ROM; this is that build. The plan is
`docs/MR_DOMINO_2_PLAN.md`.

## Rules (original-style pass, 2026-12-25)

The rules now follow *No One Can Stop Mr. Domino* (1998), using the plan's measurements and the game manual:

- **Controls:** LEFT/RIGHT steer. D-pad UP speeds Dom up, DOWN slows him down (the SLOW/FAST screen sets the
  starting speed). **Hold any face button (X, O, SQUARE or TRIANGLE) to lay dominoes behind Dom.** No jump, no
  dash.
- **One lap, then bump:** Dom never stops. When he completes a full lap back to the first standing domino he
  bumps it, and he **stands still while the chain falls**. He then runs on for the next lap.
- **Gaps:** dominoes fall in order; a gap bigger than a domino step stops the chain. A gap does not end the run.
  Fallen dominoes are removed; dominoes past the gap stay standing for the next lap.
- **Trick switches:** five per stage. Laying a domino on a trick pad arms it. The chain hitting that domino
  fires the gadget. The HUD shows all five (`#` fired, `*` armed, `.` open). **The stage is cleared only when
  all five trick switches have fired**, at the end of a chain.
- **Supply:** 88 dominoes at the start of each stage. Four domino boxes on the course give +60 each. No dominoes
  and no standing line is a fail (OUT OF DOMINOES!).
- **Stamina:** drains while Dom runs. His body gets darker as it falls. Two recover tiles put it back to full.
  Zero stamina is GAME OVER (OUT OF STAMINA!); START retries the stage with full stamina and supply.
- **Reset tile:** wipes standing dominoes and re-arms tricks that were armed but not fired. It sits off the
  racing line; do not cross it by accident.
- **Score:** each fallen domino scores more as the chain gets longer, plus 1000 for each trick, plus a clear
  bonus (and an extra 3000 for all five tricks in one chain). Results show PLACE, TRICKS x/5, DOMINOES LEFT
  BEHIND, NUMBERS LEFT and SCORE, then the next stage. Clearing stage 7 shows the ending with the final score.
- **Pause:** START (resume, or SELECT for the title).
- Five characters (MR. DOMINO, MISS DOMINO, BRUCE, PIERRE, DAM?) and seven stages with their own palettes,
  fixtures, gadget names and music pitch: QUICK MART, TOY STORE, DINER KITCHEN, VIDEO ARCADE, BEACH BOARDWALK,
  TRAIN STATION, DOMINO FACTORY. Themes 2-7 are still proposals for the owner.

## What is NOT in this build yet

The original 1998 look and assets (textured floors, character meshes and DMN clips, VAB music and SFX, STR
movies), the memory-card save, separate gadget visuals per theme, different loop shapes per stage, acceleration
and deceleration tiles, hint tiles, the original's obstacle characters and stage code. The flat-shaded boxes and
the reused gadget visuals (a soda tower, register, cart, slushie and fireworks in every stage, only renamed per
theme) are from Domino Run. See `games_source/mr_domino_2_psx/` for the owner-disc-asset version and the plan
sections 4-8.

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
`ds/tests/host/psx/` with `-DNR_AUTOTEST`, and plays it on the PC: 63 checks cover the title, all five characters
and wrap-around, SLOW/FAST and D-pad speed, the 3-2-1 countdown and 88-domino supply, laying with all four face
buttons, pause and resume, a full-lap bump with Dom standing still, a gap stopping the chain without a game over,
trick pads armed and fired, the stage clearing only when all five tricks fire, stamina drain/recover/GAME OVER,
the reset tile, the stage palette and gadget names, and the test bot clearing all seven stages to the ending. The harness
checks rules and screen flow, not the console's pictures, timing or sound. The built ROM has NOT been booted in
an emulator or on the RG DS Plus (no PSX BIOS/emulator here).
