# No One Can Stop Mr. Domino 2 (built on the Domino Run engine)

Fan sequel for the owner's own enjoyment, PlayStation (PSn00bSDK). The folder keeps its old name
(`domino_run_psx`) because it started life as Domino Run, the Quick Mart level. The owner asked on
2026-12-24 to use Domino Run as the base for the new ROM; this is that build. The plan is
`docs/MR_DOMINO_2_PLAN.md`.

## Front end like the original (2026-12-25)

The front end copies the flow and look of the 1998 game (checked against the original disc booted in
pcsx_rearmed):

- **Boot:** the NOTAREAL logo splash (about 1.7 s, START/X/SELECT skips it), then the **title**.
- **Title:** tan stone border, green zigzag mat, `NO ONE CAN STOP` / `MR. DOMINO` in chunky white block letters
  with a black outline, the blue-outlined domino badge top right, a small white Dom bouncing in the middle,
  blinking red `PRESS ANY BUTTON!`, and the credits `FAN SEQUEL - NOTAREAL GAME STUDIO` /
  `BASED ON THE 1998 ARTDINK GAME`. Any face button or START opens the menu.
- **Menu:** `START`, `RESTART X0` (dim, not selectable), `OPTION`. The selected row is red with diamond
  bullets. UP/DOWN moves between START and OPTION; START/X/OK chooses; TRIANGLE returns to the title.
- **Intro:** `START` plays the in-engine intro once (26 s, 6 shots), then goes to SELECT CHARACTER. START/X/O
  or any confirm skips it; after it has played once it is skipped in later games; `OPENING` in OPTION can set
  it to SKIP.
- **OPTION:** MEMORY CARD (NO CARD - there is no save yet), SCORE RANKING (best stage score and last game
  total), SOUND MIXING (ON/OFF), OPENING (PLAY/SKIP), CONTROLS (the how-to-play list), EXIT. START goes back.
- **SELECT CHARACTER:** the 3D character facing the camera between green arrows, name in green below, the tag
  (`THE HERO - NORMAL SPEED`, ...), `CIRCLE/X/SQUARE OK   TRIANGLE EXIT`. LEFT/RIGHT cycles all five.
- **SELECT NUMBER:** the character seen from behind with the dots on its back. UP/DOWN picks the top or bottom
  half (the green arrows move to the chosen half), LEFT/RIGHT changes that half's count 0-9 with wrap. Each
  character starts on its own dots (Mr. Domino 2 and 5, Miss Domino 5 and 2, Bruce 6 and 6, Pierre 1 and 1,
  DAM? 9 and 9). OK goes on; TRIANGLE goes back to SELECT CHARACTER.
- **SELECT SPEED:** the character from behind, `SLOW` and `FAST` at the bottom with diamonds on the selected
  one. LEFT/RIGHT changes; OK starts the stage; TRIANGLE goes back to SELECT NUMBER.
- **Stage card:** shows the stage, blurb, `CHARACTER - ...`, `NUMBER - n AND m`, `SPEED - ...`, `PRESS START`.
- **Ending:** shows the final score, best stage score, the chosen number, a per-character ending tag and
  credits.

Mr. Domino is a white domino with dark eyes, a smile and dark dots like the original; the other four are
tinted with their own colours and small caps. The back dots in the front end are drawn with the chosen counts;
the running dominoes on the track keep their fixed pips. The intro is flat-shaded in-engine drawing, not
STR/MDEC video, and uses no owner-disc assets. The option screen and ranking text are 8x8 FntPrint lines on a
dark panel; the titles, logo, menu and character names are drawn with a 5x7 block font (TILE prims).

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
`ds/tests/host/psx/` with `-DNR_AUTOTEST`, and plays it on the PC: 98 harness checks (101 in the JS runner) cover
the title, the menu (START / RESTART X0 skipped / OPTION), the option screen (ranking, sound, opening, controls,
exit), the intro (plays once, six shots, skip, OPENING SKIP), SELECT CHARACTER (five names, wrap), SELECT NUMBER
(dots, half select, counting and wrap, Miss Domino's own dots), SELECT SPEED, the stage card with the chosen
number, 88-domino supply, laying with all four face buttons, pause and resume, a full-lap bump with Dom standing
still, a gap stopping the chain without a game over, trick pads armed and fired, the stage clearing only when all
five tricks fire, stamina drain/recover/GAME OVER, the reset tile, the stage palette and gadget names, the ending
card and the bot clearing all seven stages to the ending. The harness checks rules and screen flow, not the
console's pictures, timing or sound.

The built ROM was booted here in the `pcsx_rearmed` core (HLE BIOS) via `ds/tools/emurun.py`: splash, title,
menu, option screen, score ranking, controls, intro, SELECT CHARACTER, SELECT NUMBER, SELECT SPEED, stage card,
run and pause were seen (contact sheet: `ds/artifacts/mr_domino_2/screens_frontend.png`). In that core the
libretro button names map to PSX: A = CIRCLE, B = CROSS, X = TRIANGLE. Not verified: the RG DS Plus, sound by
ear, a complete stage through the final ending on the console core.
