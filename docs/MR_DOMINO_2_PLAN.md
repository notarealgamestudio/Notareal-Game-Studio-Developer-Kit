# No One Can Stop Mr. Domino 2: Sequel Plan

Owner: Steve (NOTAREAL Game Studio). Platform: PlayStation (PSn00bSDK), runs on real hardware and in RetroArch.
Goal: a true-to-the-original fan sequel for the owner's own enjoyment. It should look, sound and play like
*No One Can Stop Mr. Domino* (Artdink / Acclaim, 1998) and **build on what is already there instead of
reinventing it**. Title stays exactly **No One Can Stop Mr. Domino 2**. Nothing here renames or restyles the
original characters.

Status when written (2026-12-08): asset decoding mostly done, first playable slice built
(`games_source/mr_domino_2_psx`), and the slice's gameplay is **not** yet the original's (see section 3).

---

## 1. Ground rules

1. **True to the original first.** Every new thing (map, art, video, music) is made in the original's
   formats, resolution and style: 320x240, 4-bit 512-pixel-wide texture sheets with 16-colour palettes,
   low-poly textured TMD models, Sony SEQ/VAB music, STR full-motion video.
2. **The original's own assets are the base.** Characters, animations, the domino, HUD font, menus and
   instruments come from the owner's disc through `ds/tools/psx_rip/`. New art is drawn to sit beside them.
3. **The owner's disc assets never go on GitHub.** The repo holds code, tools, plans and our own new art
   only. `tools/export_assets.py` rebuilds `build_assets_local/` from the owner's disc on any machine. The
   finished game is for the owner's personal use, not public release.
4. **Test before claiming.** Each phase ends with an emulator run (pcsx_rearmed via `ds/tools/emurun.py`)
   with screenshots compared side by side against the original running at the same point. A phase is
   not done until the owner has played it.
5. **Ask before changing the look.** If something has to differ from the original, ask first.
6. **Every fix and format finding goes in an F() entry** in `ds/kit/nrknowledge.js` and in
   `docs/SESSION_LOG.md`, so Joy and Freebuff can repeat the work.

---

## 2. What the original is (from running the owner's disc)

| Part | What we found |
|---|---|
| Game type | 3D action-puzzle. The player character runs non-stop around a looping course **laying a line of dominoes behind them**. Steering the line over trick pads sets off gadgets. At the end the whole line topples in one chain, scoring points. |
| Characters | 5 on the select screen: **Mr. Domino, Miss Domino, Bruce, Pierre** and a hidden fifth (name shown on the disc as "DAM●?0"). Each has its own mesh (`STAGE13/C13.TMD` 0-4) and animation set (`CHARA/DOMINO01-05.DMN`). |
| Endings | One ending movie per character (`STR/END1-5`), about 27 s each, plus `OPENING` (44.5 s), `ADLOGO` (9 s) and `STAFF` (3 min). |
| Stages | 6 stages, each one place seen at giant scale. Stage 1 is **Phat Tony's Casino** (roulette, blackjack, cards, chips, chess). From each stage's textures: Stage 2 snack and candy shop (Japanese snack boxes); Stage 3 house interior (kitchen, fridge, cabinets, shelves); Stage 4 outdoors (tree, stone paths, fire, ladders; to confirm in play); Stage 5 amusement park (Coaster, Train, Free Fall, Rocket, Tower, Pirates, Castle, Fireworks, Merry-go-round, Ferris Wheel); Stage 6 city street (bus stop, crossings, convenience store, parking). |
| Options | Character select, Slow/Fast speed select, memory card save. |
| HUD | Domino counter (starts at 88), points top right, gadget icons top left. Results show placing (1st-10th), "DOMINOES LEFT BEHIND", "NUMBERS LEFT". |
| Sound | Per-stage SEQ songs and VAB sound banks, XA music streams (`COMMON.STR`, `STAGE.STR`), one CD audio track. |

### File formats (all decoded unless noted)

| File | Format | Tool | State |
|---|---|---|---|
| `STAGEnn/Cnn.TMD` | floor tiles (about 40, world coordinates) | `tmd.py`, `stage_top.py` | done |
| `STAGEnn/Onn.TMD` | props: dominoes, dice, chips, pawns, rides | `tmd.py`, `view.py` | done |
| `STAGE13/C13.TMD` | container: 5 character meshes + animation and event chunks | `tmd.py` | meshes done |
| `CHARA/DOMINO0n.DMN` | vertex-morph animation: frames of `[u32 90][90 x int16 dx,dy,dz,pad]`, 732 bytes apart | `dmn.py` | 90-vertex clips done; 2 chunk kinds unmapped |
| `Bnn0x.TH4` | 4-bit texture pages, 512x256 (or 512x224 for `B..09`) | `th4.py`, `vram.py` | done |
| `STAGE13/B1305.TH4` | in-game character sheet (smile head, pip belly, other faces) | `texview.py` | done |
| `PALETnn.BIN` | palette (CLUT) area of VRAM, 704x32 at (64,480) | `vram.py` | half done: palettes past x=512 are filled at run time |
| `STAGEnn.BIN` | per-stage MIPS code overlay: gadgets, prop placement, palette changes | none yet | **not decoded** |
| `.VH/.VB` | sound banks | `export_sound.py` | done (514 WAVs) |
| `.SET` | SEQ song bank | `export_sound.py` | done (1079 MIDIs) |
| `STR/*.STR` | MDEC video + XA audio | ffmpeg `psxstr` | done (decode only) |
| `.TIM`, `.DAT` | menu and backdrop images | `export_art.py` | done |

---

## 3. Where the current slice stands, and what is wrong with it

`games_source/mr_domino_2_psx` (built and run in pcsx_rearmed):
- Right: Stage 1 floor with the real casino textures. Mr. Domino's real mesh, face, belly pips and
  animation. White dominoes with pips that topple in a chain. Points, STAGE CLEAR.
- Wrong: some table felt shows blue (runtime palettes missing). Props are not in their original places.
  The camera is not the original's. No sound yet.

**Phase A status, 2026-12-09 (Freebuff).** The first slice had Mr. Domino walk up and push a row someone
else laid; that is gone. He now **runs the Stage 1 loop and lays the line himself** (hold X), the chain
follows him, a gap in the line stops it, and the finish topples the whole line. Added in this session:
- The original's **five-character select** (all five meshes and all five animation files, L/R to choose)
  and the **SLOW/FAST** speed screen, as in the original's options.
- **Pause** with START, and a results screen with the original's wording: placing, tricks, DOMINOES LEFT
  and the final points. Boxes and trick pads now have a reach window that a player who stays on the line
  can use, so a lap no longer needs more dominoes than the line carries.
- **The chain rules are measured and winnable**: about 8-10 frames a domino against 4.8 frames for a SLOW
  runner, so a player who keeps laying stays ahead. Four fail reasons: caught, gap, out of dominoes, chain
  stopped.
- Every falling domino now finishes falling (the old code animated only four of them, so the line froze
  half-tipped behind the chain).

**How that is verified without a PSX.** `ds/tests/domino2_host_dump.c` compiles the whole engine against
stand-in PlayStation headers (`ds/tests/host/psx/`) and stand-in asset blobs, then plays the game on the PC:
`node ds/tests/test_domino2.js` → 48 checks, 0 failed (title, select, speed, a full lap at both speeds, pause,
every fail reason, a gadget firing, results, and every domino flat behind the chain). **Not verified:** the
console build (no PSn00bSDK here and the owner's disc is not in the repo) and everything visual and audible on
the handheld. The host harness checks the rules and the screen flow, not the 1998 look.

**Domino Run base build, 2026-12-24 (Freebuff).** The owner asked to implement this plan in Domino Run and use
it as the base for the new ROM. `games_source/domino_run_psx` now builds **No One Can Stop Mr. Domino 2**
(`mr_domino_2.bin` + `.cue`, 2,718,912 B, md5 e96133de9f3df6e68f51639b29247717, kept in `ds/artifacts/mr_domino_2/`).
Done on the self-contained Domino Run engine (no owner-disc assets): title NO ONE CAN STOP MR. DOMINO 2, five
characters, SLOW/FAST speed, seven stage cards and themes (QUICK MART plus the section 6 proposals TOY STORE,
DINER KITCHEN, VIDEO ARCADE, BEACH BOARDWALK, TRAIN STATION, DOMINO FACTORY), 88 dominoes at the start with four
crates of +60, pause/resume/quit, fail-and-retry, results with PLACE / TRICKS / DOMINOES LEFT BEHIND / NUMBERS LEFT
/ SCORE / RANK, and an ending screen with the final score. Verified with `node ds/tests/test_mrdom2_run.js`
(39 checks, 0 failed: `ds/tests/mrdom2_host_dump.c` compiles the whole engine against `ds/tests/host/psx` and the
test bot clears all seven stages in 16,142 frames, grand total 88,340). **Not done:** the 1998 look and the
owner-disc assets (textured floors, character meshes and DMN clips, VAB music, STR movies), separate gadget
visuals per theme, different loop shapes per stage, the memory-card save, and the art/map tools of section 7.
**Not verified:** the ROM was built here with PSn00bSDK 0.24 but not booted in an emulator or on the RG DS Plus
(no PSX BIOS/emulator here).

**Original-rule pass, 2026-12-25 (Freebuff).** The owner asked for the ROM to function more like the original
and linked the original disc's `.cue`. `games_source/domino_run_psx` now plays with the original's core rules:
D-pad UP/DOWN changes speed (SLOW/FAST only sets the start); any face button held lays dominoes (no jump, no
dash); Dom runs laps and, on returning to the first standing domino, bumps it and stands still while the chain
falls; a gap stops the chain but is not a game over (fallen dominoes go, standing ones past the gap stay); five
trick switches per stage must be armed by a laid domino and hit by the chain, and the stage clears only when all
five have fired; stamina drains while running and darkens Dom, recover tiles refill it, zero is GAME OVER; reset
tile wipes standing dominoes and re-arms unfired tricks; 88 dominoes at the start with four boxes of +60. Test:
`node ds/tests/test_mrdom2_run.js` 63 checks, 0 failed (61 in `ds/tests/mrdom2_host_dump.c`; the bot clears all
seven stages with 0 game overs in 24,686 frames, grand 188,930). ROM rebuilt: `ds/artifacts/mr_domino_2/`
`mr_domino_2.bin` 2,723,616 B, md5 cd0383abd72aebd60f5794a704a2a93c. Still not done: original assets/look,
per-theme gadget models, different loop shapes, accel/decel tiles, hint tiles, the original's obstacle
characters, save, movies. Still not verified: not booted in an emulator or on the RG DS Plus.

**Front end and cinematic intro pass, 2026-12-25 (Freebuff).** The owner asked for a cinematic intro, a title
screen and a menu like the real game, with our new levels. Added in `games_source/domino_run_psx/src/main.c`:
new title screen with a drawn domino logo and attract scene; main menu (NEW GAME, OPENING, OPTIONS, HOW TO
PLAY); OPTIONS (default speed, sound, opening play/skip); HOW TO PLAY; a skippable 26-second in-engine cinematic
intro (six shots: table domino, line race through Quick Mart, seven stage cards, five character hero shots,
giant chain, logo sting); restyled character select (character tag and orbit camera), speed select cards, stage
cards, and an ending card with per-character ending tags and credits. Boot still shows the NOTAREAL splash, then
the title; the intro plays after the title from NEW GAME or OPENING and START/X/SELECT skips it. Tests:
`node ds/tests/test_mrdom2_run.js` 90 pass, 0 fail (87 harness checks; bot clears all seven stages with 0 game
overs, grand 188,930); `node ds/tests/test_domino2.js` still 48 pass. ROM rebuilt: `ds/artifacts/mr_domino_2/`
`mr_domino_2.bin` 2,751,840 B, md5 3bda91cce33a70d2d4e1d700c8d5d578. Not an STR movie and no owner assets; no
memory card save; still not booted in an emulator or on the RG DS Plus.

**Original-style front end pass, 2026-12-25 evening (Freebuff).** The owner played the 24 December ROM and
said the start and menu were nothing like the original and there were no options for different dominoes. The
ROM was booted in pcsx_rearmed here: the menu text was off screen (the `text_xy` helper emitted leading newlines
into a shared FntPrint buffer, so rows cascaded) and the logo tiles were drawn in the wrong order (one LIFO
bucket). The original disc (archive.org `psx_mrdomino` CHD, for viewing only) was booted to study the flow, and
the front end was rewritten to match it: NOTAREAL splash (now drawn with Pillow; it was blank before) -> title
`PRESS ANY BUTTON!` with block-letter logo, badge and a small white Dom -> menu `START / RESTART X0 / OPTION`
-> intro plays once (skippable, OPENING PLAY/SKIP) -> `SELECT CHARACTER` (5, white Mr. Domino with face) ->
`SELECT NUMBER` (dots on the back's top and bottom halves, 0-9, per-character defaults) -> `SELECT SPEED`
(SLOW/FAST) -> stage card with `NUMBER - n AND m`. OPTION: MEMORY CARD (NO CARD), SCORE RANKING, SOUND MIXING,
OPENING, CONTROLS, EXIT. 2D tiles are queued and flushed in reverse (background to the far OT bucket so the 3D
domino draws over them); face quads and back dots have the right winding and depth bias; front-screen cameras
sit high to centre the domino under the game's 25-degree camera. ROM rebuilt: `ds/artifacts/mr_domino_2/`
`mr_domino_2.bin` 2,744,784 B, md5 496ff9d0070e79a0f538e3165f6c223f; pack `downloads/Notareal_ROMs_all_updated_2026-12-24.zip`
rebuilt (9,717,090 B, md5 ff772c03595fe899c914c2a7d0852b33). Checks: `node ds/tests/test_mrdom2_run.js` 101
pass, 0 fail; `node ds/tests/test_domino2.js` 48 pass. Seen in pcsx_rearmed: splash, title, menu, options,
ranking, controls, intro, character/number/speed select, stage card, run, pause. NOT verified: RG DS Plus, sound
by ear, full campaign on the console core.

---

## 4. Engine work (PlayStation, PSn00bSDK)

Built in `games_source/mr_domino_2_psx/src/`. Each system is listed with how we match the original.

1. **Course system.** Each stage is a closed loop: a centre-line spline with a width, plus the stage's
   floor-tile TMD for looks. Start from `domino_run_psx` `track.h` / `track_pos()`. Data comes from the
   original's floor maps for remakes, and from our map editor for new stages (section 6).
2. **Runner.** The character always moves forward along the loop, steered left and right, with Slow and
   Fast speeds as in the original. Mesh and animation from the DMN clips (map each clip to run, turn,
   trip, cheer and fall by comparing with the running original).
3. **Domino laying.** Hold the button to drop a domino every fixed distance, using the counter (88 at the
   start, refilled by pickups). Gaps break the chain. Dominoes stand on the floor height under them.
4. **Chain.** After the start trigger (or when the runner finishes), dominoes fall in order with a fixed
   per-domino delay. The rule "a gap stops the chain" must match the original exactly.
5. **Trick pads and gadgets.** Chevron tiles and coloured pads (seen on the casino floor) start gadgets
   when the chain passes over them: dice roll, roulette spins, cards flip, and so on. Gadget behaviour
   lives in `STAGEnn.BIN`, so decode it (section 8) or rebuild each gadget by watching it.
6. **Scoring.** Points per domino plus gadget bonuses. Results screen with placing, "DOMINOES LEFT
   BEHIND" and "NUMBERS LEFT", using the original's own sheets from `B1305`.
7. **Camera.** Behind-and-above follow camera with the original's height, distance and lag, measured
   from emulator footage.
8. **Renderer.** GTE transforms, ordering table, textured FT3/FT4 prims, palettes uploaded per stage
   (including the runtime ones once found), fog to the stage colour, LOD by distance. Target 30 fps
   like the original.
9. **Front end.** Boot logos, title screen, character select (all 5 characters), speed select, stage
   intro card ("Phat Tony's Casino"-style title), pause, results, ending movie, staff roll. All drawn
   from the original sheets (`B1300`, `B1305`, `B1306`, the TIMs).
10. **Sound.** SEQ playback with the original VAB instruments (PSn00bSDK SPU and our sequencer), XA
    streaming for long music, SFX from the stage VABs.
11. **Save.** Memory card save of best scores, unlocked stages and hidden character, using the
    original's memory card icons (`MEM001-003.TIM`).
12. **Movies.** STR playback (MDEC) for the intro, endings and staff roll.

---

## 5. Intro video (comparable to the original OPENING)

Original reference: `OPENING.STR`, 44.5 s, 320x240, MDEC with XA stereo audio. Watch
`movies/OPENING.mp4` from the art pack frame by frame and match its pacing, camera style and length.

**Storyboard (about 45 s, owner approves before rendering):**
1. 0-4 s: dark tabletop, a single domino falls into frame and ticks over. Title sting.
2. 4-12 s: low camera racing along a domino line through a montage of the **new** stages, each a
   half-second flash (giant snack boxes, a ride, a street crossing...).
3. 12-24 s: the 5 characters each get a quick hero shot, running and laying dominoes (original meshes and
   animations, exactly as they look in game).
4. 24-36 s: the "sequel hook": something new threatens the domino world (story beat chosen by the
   owner; options in section 9).
5. 36-42 s: a huge chain reaction across a giant set piece; the camera pulls back.
6. 42-45 s: logo **NO ONE CAN STOP Mr. DOMINO 2**, built from the original logo lettering style
   (`B1305` / title TIM) with a "2" drawn in the same style.

**How it is made:**
- Pre-rendered in Blender (free, offline) at 320x240, using the OBJ models and texture sheets
  exported by `export_art.py`, with flat PlayStation-style lighting and no smoothing, so it matches
  the 1998 look and the in-game models.
- Music: a new 45 s cue in the original's style, played through the original VAB instruments, recorded
  to WAV.
- Encode to STR with **psxavenc** (MDEC video + XA audio). It is not installed in the sandbox yet, so
  build it from source as part of phase 4. Check the result with ffmpeg `psxstr` and in pcsx_rearmed.
- Fallback if STR encoding fails on hardware: an in-engine real-time cutscene using the same storyboard.

---

## 6. New maps

Six new stages plus a final stage, each **one ordinary place at giant scale**, the same idea as the original but
nowhere the original already went. The *first* game's six stages are the casino ("Phat Tony's Casino"), snack shop,
house, outdoors, amusement park and city street, so none of those places is a sequel stage: the owner corrected that
on 2026-12-09, because a sequel stage list that repeats them is the first game with a "2" on the box. The themes
below are **proposals for the owner to pick from or replace**:

| # | Proposed theme | Gadget ideas (trick-pad payoffs) |
|---|---|---|
| 1 | **Owner to pick** — this slot has no theme yet; the earlier "high-roller room" idea was the first game's casino under another name, and the stage names come from the owner | - |
| 2 | Toy store | wind-up robots march, train set loop, building-block tower |
| 3 | Diner kitchen | toaster pops, stacked plates wobble, ketchup bottle squirt |
| 4 | Video arcade | pinball flippers, claw machine grab, light-up dance pads |
| 5 | Beach boardwalk | sand-castle wave, Ferris-wheel cars, beach-ball bounce |
| 6 | Train station | turnstiles, departure board flip, model locomotive |
| 7 (final) | Domino factory: the place every domino comes from | conveyor belts, giant stamping press, the "mother domino" |

Per stage, matching the original:
- One closed loop, about the original's length (measure Stage 1's loop in units), with 2-3 short cuts
  and 8-12 gadgets.
- Floor tiles about 40 TMD objects, props 50-90 objects, 3 texture pages plus one 224-row page, one
  palette area, the same sizes as the original so the same memory budget works.
- Stage title card, stage music, stage SFX bank.

**Map tools** (Dev Kit, so Joy can make more stages later):
- `tools/map_editor`: draw the loop spline over a grid, place trick pads, gadgets and pickups, and set the
  floor height. Save to a `stageNN.json` that the build turns into `stageNN.bin`.
- Preview by building the ISO and running it in `emurun`. Joy can call the same steps.

---

## 7. New art (in the original's style)

| Asset | How |
|---|---|
| Characters | Keep the 5 originals exactly (mesh, faces, pips, animations). Optional new 6th character only if the owner wants one, drawn on the same body shape and face sheet. |
| Stage textures | Paint new 512x256 4-bit sheets with 16-colour palettes in the original's style: bold flat colours, chunky signage, wood and felt grain. Use the grey and colour sheets in the art pack as style references. |
| Stage models | Low-poly props built in Blender to the original's polygon counts (a die is 24 verts, a domino 28). |
| Front end | Title "2" logo, stage title cards and new results text, drawn on the original sheets' grid so they share the font. |
| Movies | Intro (section 5) and final ending (section 8b). |

**Pipeline tools to write** (in `ds/tools/psx_rip/`, reverse of the rippers):
- `png2th4.py`: indexed PNG to TH4 page plus palette, with a check that each 16-colour block fits.
- `obj2tmd.py`: Blender OBJ with UVs to a TMD the game loads, with page and palette per material.
- `mid2seq.py`: MIDI to SEQ, so new music plays through the original instruments.
- Round-trip test: rip, then rebuild, then compare byte for byte on the original files to prove the
  writers are right.

---

## 8. Ending

### 8a. Per-character endings
The original has one ending per character (END1-5). The sequel keeps that structure. Each character's
ending is the final-stage video below, with a short character-specific tag at the end.

### 8b. Final level ending video (about 30 s, like END1-5)
1. The last chain in the domino factory reaches the "mother domino". It tips, and the camera follows a
   chain that runs out of the factory.
2. The chain races back through every new stage in reverse order (one-second shots).
3. It ends on the final stage, toppling the last domino on the roulette wheel. The place is the sequel's own: **not** the first game's casino (owner, 2026-12-09).
4. All 5 characters cheer together. Then the character-specific tag (about 5 s) for whoever was played.
5. Fade into the staff roll in the original STAFF style.

Made the same way as the intro: Blender at 320x240, new music cue, psxavenc to STR.

---

## 9. Decisions the owner makes

1. Pick or change the seven stage themes in section 6.
2. The sequel's story hook for the intro (for example: a rival domino gang, a runaway factory, a
   sequel tour of the world).
3. Keep 5 characters, or add a 6th.
4. Stage count: 7 new stages, or new stages plus remixes of the original 6.

---

## 10. Reverse engineering still needed

| Item | Why | Method |
|---|---|---|
| Runtime palettes | CHECKED: not the cause of the white props (see below) | VRAM read from pcsx_rearmed savestates (`retro_serialize`; the VRAM sits in the state at the offset that matches the `PALETnn.BIN` rows, stride 2048 B), stage 1 at f10900, f11400, f12000, f12600: the palette rect (64..768, 480..512) equals `PALET01.BIN` except the animation CLUTs at (64..432, 503/505/506/509). The CLUTs at x=512..768 (e.g. (576,480) of prop models 16/18/23, (752,480)) stay white `0xFFFF` in the original too. The white props are lit textured prims (TMD `gour`/`lit`, no `rgb`): the original shades them per vertex (normals + light); `draw_obj` draws every textured prim at rgb 128 flat. Fix = lighting for lit prims, not a palette table; done as a flat face shade in the eleventh build (section 32) |
| Prop placement | remakes and gadget positions | disassemble `STAGEnn.BIN` with capstone or r2 and find the placement tables, or log object positions from RAM |
| Gadget behaviour | true-to-game feel | watch each gadget in the emulator frame by frame; decode the overlay where needed |
| Laying and chain rules | exact feel | measure spacing, chain delay and gap rule from emulator footage and RAM |
| Camera | exact feel | measure from footage |
| DMN chunk types 3 and 6, C13 entries 5-24 | rest of the move set and events | compare with the emulator |

---

## 11. Phases (each ends with an emulator check and the owner playing it)

| Phase | Deliverable | Done when |
|---|---|---|
| A. Faithful core | Stage 1 remake with the **original** gameplay: run the loop, lay, chain, trick pads, 3 gadgets, HUD, results. All 5 characters selectable. Slow/Fast. | Side-by-side screenshots match the original at the same moments. Owner says it feels like the original. |
| B. Sound and front end | Title, select screens, stage card, original music and SFX playing, pause, memory card save. | Plays start to finish with sound in pcsx_rearmed and on the owner's handheld. |
| C. Art and map tools | `png2th4`, `obj2tmd`, `mid2seq` with round-trip tests passing. Map editor. Palettes fully solved. | One test stage made entirely with the new tools runs. |
| D. New stages 1-3 | Three new stages with all gadgets and music. | Each beatable. Owner signs off on each theme. |
| E. New stages 4-7 | Remaining stages including the final. | Full game beatable start to finish. |
| F. Movies | Intro and final ending as STR, character tags, staff roll. | Movies play from the disc on hardware or RetroArch with sound in sync. |
| G. Polish | Balance, best-score saves, hidden character unlock, rank screen. | Owner plays the full game and approves. |

Each phase: commit and push, a SESSION_LOG entry, and an F() entry per fix.

---

## 12. Risks

- **The STAGE overlay is game code.** Decoding gadgets and placement from MIPS takes time. Fallback:
  rebuild by observation. That is slower to make exact, but always possible.
- **psxavenc and STR on hardware.** If MDEC video gives trouble, use in-engine cutscenes.
- **Memory.** The original fits a stage in 2 MB RAM plus 1 MB VRAM. New stages must keep to the same
  page counts.
- **Look drift.** New art is always checked next to original screenshots before it goes in.

---

## 13. Files

- Game (owner-disc-asset version): `games_source/mr_domino_2_psx/` (code, `tools/export_assets.py`, CMake, `iso.xml`).
- Game (Domino Run base, builds in this repo with PSn00bSDK 0.24, 2026-12-24): `games_source/domino_run_psx/`,
  built ROM in `ds/artifacts/mr_domino_2/mr_domino_2.bin` + `.cue`, test `ds/tests/test_mrdom2_run.js`.
- Rippers and writers: `ds/tools/psx_rip/` (`tmd.py`, `dmn.py`, `th4.py`, `vram.py`, `texview.py`,
  `view.py`, `stage_top.py`, `export_art.py`, `export_sound.py`).
- Mechanic reference: `games_source/domino_run_psx/` (run-and-lay loop, chain, trick pads).
- Build: `PSN00BSDK_TC=/ PSN00BSDK_TARGET=mipsel-linux-gnu`, toolchain file
  `.../PSn00bSDK/build/tree/lib/libpsn00b/cmake/sdk.cmake`, `cmake -G Ninja` then `ninja`. Needs
  `build_assets_local/` from `tools/export_assets.py <extracted disc dir>` first.
- On the RG DS Plus: copy `mr_domino_2.bin` + `mr_domino_2.cue` to `roms/PSX` and open the `.cue` with the
  RetroArch PlayStation core. Never ship a bare PS-EXE.

---

## 14. 2026-12-25 — real-asset remake build

The owner asked for the real characters and the look of the original game. `games_source/mr_domino_2_psx`
(real-asset engine) now boots as a remake-style fan sequel:

- NOTAREAL splash, then title -> menu (START / RESTART X0 / OPTION) -> OPTION (MEMORY CARD, SCORE RANKING,
  CONTROLS 2 pages, EXIT) -> SELECT CHARACTER (real mesh, front view) -> SELECT NUMBER (real back + pip overlay,
  CDEF defaults) -> SELECT SPEED -> PHAT TONY'S CASINO stage card -> 3-2-1 -> run -> STAGE CLEAR / fail card.
- Engine notes for whoever continues: `glyph_index()` must return -1 for a space; the title screen needs about
  1720 tiles (`MAXUI` 3600); the select camera is distance 440 / height 295 with the fixed 25 degree pitch;
  `anim_4.bin` (DAM?0) has no clips, so the select scenes and the world use the rest pose for him; the results
  "DOMINOES LEFT BEHIND" counts laid dominoes still standing.
- Private ROM (real assets, gitignored): `downloads/private_real_build/mr_domino_2.bin` + `.cue`.
- Still to do: the rest of the stages (STAGE02-06, 13, 14 are on the disc), real gadget behaviour, sound and
  music, intro/cutscenes, the original's full rule set in this engine (the Domino Run rule port is in
  `games_source/domino_run_psx`), multi-lap stages, save/ranking data.

---

## 15. 2026-12-25 — Stage 2 (snack and candy shop) real-asset build

The real-asset engine now carries two stages from the disc and goes from the end of Stage 1 into Stage 2.

- Stage 2 = `STAGE02/` (snack and candy shop). Assets exported to gitignored `build_assets_local/`:
  `floor2.bin` (C02.TMD), `props2.bin` (O02.TMD), `s2_0..s2_4.bin` (B0200..B0204), `s2_y256.bin` (B0209),
  `pal2.bin` (PALET02.BIN).
- Course (`src/tracks.h`, `tools/make_track.py`): `T2_X/Z/A/Y`, rounded rectangle (-2380,-3260)..(2480,3380),
  r 520, start (-2380,-2586) heading +z, 22112 units (Stage 1: 15776). `T2_Y` is a feet-height profile
  (0 -> 300 -> 600 -> 900 -> 1200 top shelf -> drop to 0), because the 50-unit height grid of the stage picks
  up the tall shelf boxes and cannot be used as floor.
- VRAM: Stage 2 needs five pages at x 320..832 and the y256 page at (832,256) (tpage 29/30), so the character
  sheet moves to (320,256) (tpage 21) in Stage 2 only; character/domino CLUTs stay at (832,480/481).
- `STAGES[2]` table in `src/main.c`: card text, course, blobs, texture pages, palette, character place/tpage,
  gadgets, boxes, prop indices, trick names; `load_stage(n)` uploads and loads one stage. `ground_y(s, lat)`:
  Stage 1 = height grid, Stage 2 = `T2_Y`.
- Stage 2 tricks: LOLLIPOP SPIN, CANDY DROP, JELLY BEAN, GUMBALL; 8 boxes, 4 pads, pads/boxes inside the
  corridors (lats +-110).
- Flow: Stage 1 STAGE CLEAR -> START -> Stage 2 card -> run -> ALL STAGES CLEAR (FINAL + TOTAL) -> START ->
  title; `total` keeps the two-stage score, `grand` holds it for the ranking screen.
- Tests: `node ds/tests/test_domino2.js` 83 pass, 0 fail. Private ROM: `downloads/private_real_build/`
  4,238,304 B md5 bd19934207c0f65065483df75069775a.
- Next: stages 3-6 (STAGE03..06, 13, 14 on the disc), Stage 2 SOUND/real gadget behaviour, camera touching
  the shelves (near prims are skipped), a played side-by-side check of the Stage 2 route against the original.

## 16. 2026-12-25 — Stage 3 (Grandpa's in the House) real-asset build, stage assets on the CD

- Stage 3 = disc `STAGE03/`, "Grandpa's in the House". `export_assets.py` adds floor3 (C03.TMD, 30 tiles),
  props3 (O03.TMD, 296 props), s3_0..4 (B0300..B0304), s3_y256 (B0309), pal3 (PALET03.BIN).
- `make_track.py` adds `T3_*` + `T3_Y[764]`: rounded rect (-2450,-4300)..(1800,4250) r 700, start (-2450,-2991),
  len 24416 (763 samples); feet profile T3_Y: 0 flat, 11550..12060 up the bottom stairs to the raised 200
  floor, 17060..17470 down the top stairs. Every sample is on real floor.
- `STAGES[3]` in `src/main.c`: VRAM as Stage 2 (5 pages at x 320..832, y256 at (832,256), character sheet at
  (320,256) tpage 21, palette at (64,480)). O03 prop indices: domino 148, trick pad 252, gadgets 176 chair,
  177 table, 249 toy car, 79 salt shaker -> CHAIR TUMBLE, TABLE TOPPLE, TOY CAR CRASH, SALT SPILL. Pads ST3_GAD
  `{3000,110},{8900,-110},{13500,110},{18600,-110}`, boxes ST3_BOX (8). MAXOBJ 100 -> 320.
- Flow: Stage 2 STAGE CLEAR ("NEXT STAGE 3") -> START -> Stage 3 card -> run -> ALL STAGES CLEAR (FINAL +
  TOTAL of three stages) -> START -> title.
- EXE size: three stages incbin'd made the EXE 2,332,672 B (`_end` 0x8028FDB8, past 2 MB RAM) and the ROM hung.
  Stage assets are now CD files (25 names, see `iso.xml`) read in `load_stage(n)` via `cd_load()` (CdSearchFile,
  CdControl(CdlSetloc, &f.pos, 0), CdRead, CdReadSync) into floorbuf/propsbuf/texbuf (192/200/64 K). EXE 372,736 B,
  `_end` 0x80123d58. Host stand-in `<psxcd.h>` + CD hooks in `ds/tests/host/psx/psx_host.h`.
- Tests: `node ds/tests/test_domino2.js` 97 pass, 0 fail. Private ROM: `downloads/private_real_build/` 5,160,288 B
  md5 05a85dbc0bb012d591c55114801e7a14.
- Seen in pcsx_rearmed: Stage 2 result -> START -> Stage 3 card -> run on the real house floor -> tricks ->
  ALL STAGES CLEAR FINAL 10830 TOTAL 25600 -> START -> title.
- Next: stages 4-6 (STAGE04..06, 13, 14 on the disc), sound, a loading cue during the CD reads, camera
  touching walls, a played side-by-side check of the Stage 3 route against the original.

## 17. 2026-12-25 — rules reworked to the original game (closed loop, lap bump, trick switches, tiles, stamina)

Researched from the manual, FAQ 4684, the Japanese wiki, HG101, the speedrun guide and the original disc played in
an emulator. The Domino Run rules (finish line, getting caught, gap = fail, stopping = fail, pickup boxes) are
replaced in `src/main.c`:

- Run: Dom runs round the closed course on his own (`SPD_SLOW` 200/16, `SPD_FAST` 280/16 units a frame; UP/DOWN
  override, START speed selection as before). LEFT/RIGHT move `plat` 7 a frame (limit 380). A held face button
  lays a domino every 60 units (`SPACING`) behind him; stock `supply0` = 88 / 130 / 140.
- Lap bump: when `PS >= dom[0].us + L` and `|plat - dom[0].lat| <= BUMP_LAT 90` the run enters `ST_CHAIN`; Dom
  stands still (ps16 frozen). `update_chain` lays the head down, adds `10 + min(chain_len, 60)` points, advances
  every ~8 frames (`FALL_NEXT 460`, `CHAIN_GROW 46`, `CHAIN_DIV 10`), stops at a neighbour further than
  `MAXGAP 150` ("GAP! THE CHAIN STOPPED"), and fires the trick of any domino laid on a switch.
- Trick switches: `gad_t` (4 per stage, `STn_GAD`); a domino laid within 70 along / 130 to the side arms it once.
  Firing gives `500 * chain_tricks` points (tricks in one chain double, triple...), `TRICK_BONUS 70` dominoes
  back, lights lamp `g`; `tricks == NGAD` sets `cleared`. End of chain: state 2 (flat) dominoes are removed,
  state 0 (beyond a gap) stay; cleared -> clear bonus `2000 - 10 * standing`, results; else back to `ST_RUN`.
- Floor tiles: `tile_t` + `STn_TILE` (8 a stage, at the old box positions): `TK_RECOVER` (one use, stamina full),
  `TK_RESET` (line, armed and fired tricks cleared, score kept, 90-frame cooldown), `TK_ACCEL` / `TK_DECEL`
  (150 frames of fast / slow). Drawn by `draw_floor_tile()` as flat quads (white, yellow, flashing blue, flashing
  red). The disc's floor tiles carry no usable positions for these, so they are drawn, not disc objects.
- Stamina: `STAM_MAX 4800` frames of running, 1 a frame; `draw_character` darkens the body (`rgb_ov`) as it
  drains. Zero -> `ST_FAIL` reason 1, "OUT OF DOMINOES" dead end (supply 0, ndom 0, not cleared) -> reason 2;
  GAME OVER screen, START retries via the stage card, SELECT goes to the title.
- Scoring: +1 per 4 fast frames, -1 per 16 slow frames (floor 0), chain points, trick bonus, clear bonus; the
  results screen (PLACE, TRICKS n/4, DOMINOES LEFT BEHIND, FINAL, NEXT/TOTAL) is unchanged.
- HUD: 4 trick lamps (dark / amber armed / gold fired) and the domino power gauge (`min(chain_len, 60)`).
- Not modelled from the original yet: hint tiles that continue a chain across a gap, obstacle characters, the
  original's HUD art and rank titles. Constants (`STAM_MAX`, `SPACING`, `TRICK_BONUS`) chosen from the host bot
  clearing all three stages, not tuned by hand on the console.
- Tests: `node ds/tests/test_domino2.js` 117 pass, 0 fail (new `bot_pad()`/`bot_play()` player; sections 5-15
  cover every rule above and the full Stage 1 -> 2 -> 3 clear).
- ROM: 5,162,640 B md5 d06893c4ac4162544aa9d28dfdec2c85; EXE 374,784 B, `_end` 0x801258d4.
- Seen in pcsx_rearmed: Stage 1 laying with CIRCLE, lap bump, chain with gauge + points, trick armed -> fired
  (+500, DOM +70), next line, OUT OF DOMINOES -> GAME OVER -> START -> card -> 3-2-1 -> fresh run.
- Next: RG DS Plus play test and tuning, hint tiles, original HUD art, stages 4-6, sound.

## 18. 2026-12-25 — original look: opening cinema, menu/OPTION, back view, trick cutscenes

The owner asked for the original game as the reference for the cinematic, the menu and its options, the
characters' facing and the reaction of the trick switches. Original disc studied in pcsx_rearmed.

- Opening cinema (`ST_INTRO`, `intro_render()`, 910 frames, in-engine, after the title once a boot, any pad button
  skips): beige `NO ONE CAN STOP / MR. DOMINO 2! / NOW LOADING!!` card with dashed line, rings of light + white
  flash, Mr. Domino rising out of the mist (`set_camera(0,247,-330,1024)`), dusk hills, four heroes with names,
  logo card + `GET READY!`. Then the menu.
- Menu = original: START (red) / RESTART Xn (dim, skipped by the cursor while 0; grows on GAME OVER retry) / OPTION
  (blue); diamonds both sides. OPTION = original: SCORE RANKING (STAGE 1 RANKING rivals + YOU, scroll), SOUND
  MIXING (BGM/SE/VOICE bars, stored only), BUTTON ASSIGN (page 2 HOW TO PLAY), MEMORY CARD (no card). X/START = OK,
  TRIANGLE = back.
- Facing: standing dominoes draw `(1024 - a)` so pips face along the line and the player sees the plain back; Dom's
  run yaw stays `(1024 - a)` (back to the camera; a 180 flip test showed his face, reverted). Facing is not checked
  in the host harness (visual only).
- Trick cutscene (`ST_CUT`, 110 frames): camera on the switch's gadget, hop + spin, trick name / `+500 x tricks`,
  skip with X or START after 10 frames, chain resumes. Camera `gad.s + 40 - 480 + cut_t*2`, height ground + 500.
- Tests: `node ds/tests/test_domino2.js` 144 pass, 0 fail. ROM: 5,174,400 B md5 830f114b5d4a223e885c68f170b22c86.
- Next: real sound under SOUND MIXING, saved ranking scores, stages 4-6, RG DS Plus check.

## 19. 2026-12-25 — Stages 4-6 from the disc: Tripping in the Park, Fun Park Massive, No One Can Stop Mr. Domino

The owner's disc has six stages; stages 1-3 were in the build and the flow ended at Stage 3's ALL STAGES CLEAR.
Stages 4-6 added the same way as 2-3 (official names from GameFAQs FAQ 4684; subtitles, blurbs and trick names ours).

- Stage 4 TRIPPING IN THE PARK: STAGE04/C04.TMD floor (283,488 B, 30 objects) and O04.TMD (165 props), S40..S44 + S4Y
  + PAL4. Loop = rounded rectangle (-2800,600)-(2800,3600) r700, T4_NS 500, T4_LEN 16000; heights from the real park
  floor (0..15, max step 15). Domino prop 6 (`dom_dy` +205), pad 123; gadgets SKATEBOARD 67, PICNIC FLIP 74,
  PARASOL SPIN 119, TREE TOPPLE 0; 8 domino boxes; supply 150. VRAM as Stage 3.
- Stage 5 FUN PARK MASSIVE: C05.TMD (82,984 B), O05.TMD (177 props), S50..S54 + S5Y + PAL5. Loop = the park's middle
  walkway, 78 hand-traced waypoints resampled to T5_NS 651, T5_LEN 20832; 0 misses on the real C05 floor, heights
  450..750, max step 16 (bottom loops, top rings and the h=0 start pad are not on it). Domino prop 59, pad 40;
  gadgets CAROUSEL SPIN 14, ROCKET RIDE 25, BUMPER CAR 30, BIG TOP 90; supply 160.
- Stage 6 NO ONE CAN STOP MR. DOMINO: C06.TMD (231,944 B), O06.TMD (159 props), S60..S63 (four pages) + S6Y + PAL6.
  Loop = rounded rectangle (-2100,-2100)-(2100,2100) r350 on the town rooftop level, flat T6_Y 1185; T6_NS 507,
  T6_LEN 16224. Domino prop 41 (`dom_dy` -23), pad 11; gadgets TAXI HONK 49, SCOOTER ROLL 29, STREET SIGN 26,
  BUILDING 112; supply 170. VRAM: pages x 320..704, y256 page at (320,256), character sheet at (832,0) (tpage 13).
- Disc layout: the ISO9660 root holds 30 entries and stages 1-3 already use 23, so the new files sit in the folders
  STG4/ STG5/ STG6/ (`iso.xml` dirs; `STAGES[]` names `STG4\\FLR4.BIN` ...; `cd_load()` builds `\` + name).
- Flow: STAGE CLEAR -> next stage, Stage 6 -> ALL STAGES CLEAR with the total of all six, START = title.
- Fixes found on the way: `floorbuf` raised 192 KB -> 288 KB (C04.TMD overflows 192 KB; on pcsx_rearmed
  `load_stage(3)` froze and then died at PC 0x00c30101, the host test never noticed because its floor blobs are
  empty); `export_assets.py` clamps a culling radius above 32767 (C04 object 24, the flag pole cap at y=20000,
  has r 40001); host stand-in blobs props4/5/6 sized 100 B per object (16640/17920/16000 B; the old 16384/17408
  sizes overflowed into the next blob at -O1).
- Tests: `node ds/tests/test_domino2.js` 178 pass, 0 fail (bot clears all six stages; checks props 165/177/159,
  supply 150/160/170, Stage 5 heights 440..760, Stage 6 py > 1000, the cards, ALL STAGES CLEAR and grand == total).
- ROM: `downloads/private_real_build/mr_domino_2.bin` 7,850,976 B md5 20ef0df88e3b7191f93b3613f319636b; EXE
  401,408 B, _end 0x801439a4.
- Seen in pcsx_rearmed (temporary stage-start patch, reverted): Stage 4 card / 3-2-1 / run laying dominoes (DOM
  150 -> 137); Stage 5 card / run (DOM 160 -> 105; the walkway loop passes through tree props in front of the camera);
  Stage 6 card / run (DOM 170 -> 159, rooftop ring); final ROM boot -> title -> menu -> Stage 1 run.
- NOT VERIFIED: full six-stage playthrough on the console / emulator (host test only), Stage 4-6 trick cutscenes
  in the emulator, RG DS Plus, sound. Next: sound, saved ranking, RG DS Plus check.

## 20. 2026-12-25 — Sound effects: the original's SE bank on the SPU

Next stated item after Stages 4-6: "sound, saved ranking, RG DS Plus check". The original's music is on the XA
streams of STAGE.STR / COMMON.STR (mkpsxiso cannot put XA in the image) and SET "songs" 0/75 are only 2-5 s
jingles. Its sound effects are small pQES sequences in the stage SET played on the stage's VAB bank (programs
3..16 are the same SE instruments in every stage bank; STAGE04 SET songs 1..39 match STAGE01's and STAGE13's
1..16), so they fit in the EXE.

- `tools/make_se.py <extract>`: VAB (VH header, ProgAtr 128x16, VagAtr, u16 size table, VB bodies) + SET (pQES
  header res/tempo at [8:10]/[10:13], events at 15 with var-length deltas and running status, meta 0x2F/0x51,
  9n/8n notes, Cn program, Bn ctrl 7) -> `src/se.h` + `build_assets_local/se_bank.bin`. Tone pick: first with
  min<=note<=max else nearest centre; pitch 4096*2^((note-centre+shift/128)/12), clamped 64..0x3FFF; note
  volume = vel*ctrl7*tone.vol*prog.mvol/127^3; tick -> frames = tick*tempo/res*0.00006 (60 Hz); note-off at
  least 3 frames after note-on. Bank: 29 samples, 86,176 B; 150 events, 27 sequences. `se_smp_t.off` is 32-bit
  (offsets pass 65535). `export_assets.py` calls it.
- Map (our choice by shape): MOVE=1, OK=4, BACK=3, LAY=15, CHAIN0..15 = songs 16..31, TRICK=36, CLEAR=0 (the
  stage's ~4 s jingle), FAIL=12, COUNT=35, BUMP=11, ARM=37, GO=9.
- Engine (`src/main.c`): SE player at `SE_BASE 0x4000`, 16 SPU voices round robin; `se_init()` in `game_init()`
  after `load_vram()` (SpuInit, DMA, SpuWrite, wait, master volume 0x3FFF); `se_play(id)` cuts voices of other
  sequences; `se_tick()` each frame first thing in `game_frame()`; key on writes ADSR1/2, ADDR (getSPUAddr),
  FREQ, VOL L/R = ev.vol*sound_se/10 (clamped 0x3FFF), then `BARRIER(); SpuSetKey(1, 1<<v)`; key off matches
  the sequence's voice by channel+pitch; sequence ends after its last event.
- Triggers: title/menu/OPTION/ranking/sound/select/number/speed/card/pause confirmations, moves and backs;
  countdown 3-2-1 (timer 1/61/121) and GO; `place_domino` SE_ARM on a trick pad else SE_LAY; bump SE_BUMP;
  chain falling every 2nd domino SE_CHAIN0..15 (index chain_len>>1, clamped 15); ST_CUT start SE_TRICK;
  stage clear SE_CLEAR; GAME OVER SE_FAIL; sound mixer RIGHT plays SE_LAY as a level tick.
- `CMakeLists.txt`: `se_bank` in EXE_ASSETS (incbin `se_bank_bin`). Host: `se_bank_bin[SE_BANK_LEN]` stand-in
  in `domino2_host_assets.c` (se.h with `SE_LEN_ONLY`), SpuWrite byte count and SpuSetKey on/off counters in
  `ds/tests/host/psx/psx_host.h`, `SpuSetCommonMasterVolume` stub; `domino2_host_dump.c` section 16 (bank
  uploaded at boot, 27 sequences, title confirm, menu moves, sequence ends, laying, bot clears Stage 1 with
  sound on, SE_CLEAR on the results screen, countdown ticks).
- Tests: `node ds/tests/test_domino2.js` 188 pass, 0 fail.
- ROM: `downloads/private_real_build/mr_domino_2.bin` 7,954,464 B md5 a9d07669cd065e2f05fe9d6f93a71577; EXE
  771,936 B, `_end` 0x80159d88.
- pcsx_rearmed audio counter: 0 nonzero samples with no pad input; 3,116 with one title START; 9,348 after the
  front end; 28,156 after front end + laying + pause. NOT VERIFIED: by ear on the RG DS Plus, XA music (not in
  the image), saved ranking, BGM/VOICE bars (stored only). Next: saved ranking, RG DS Plus check.

## 21. 2026-12-25 — Original-game deep dive and sequel scope (ROM + sources)

The owner asked for a deep dive on the original ROM in code and online sources to fix the full scope of the
sequel. Full study: **`docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md`**. No game code changed.

- Online (manual, FAQ 4684, speedrun guide, TCRF, Wikipedia, HG101, reviews): release facts (JP SLPS-01095,
  US SLUS-00804, EU SLES-01354; 1 player; 1 block save), official stage names (Phat Tony's Casino, Shop Till
  You Drop, Grandpa's in the House, Tripping in the Park, Fun Park Massive, No One Can Stop Mr. Domino),
  trick counts (5, 7, 5, 5+extras, 8+extras, 3-part stage 6), unlocks (Bruce = beat game; Pierre = County all
  six + beat; D△M•?0 = U.S. all six + beat), five endings, JP/US/EU differences, rules (hold a face button,
  lap bump, hint tiles link tricks, reset keeps score, speed is score, continues, pause RESTART/RETIRE/EXIT),
  and the `YOU ARE THE BEST …` rank ladder.
- ROM (SLUS_008.04): 8 rank names at 0x80073440 and **6 stages × 8 thresholds at 0x800734C4** (decoded table
  in the doc; matches the speedrun guide for stages 1, 2, 5, 6); rank compare 0x80036F10, results draw
  0x80038FB8. Save: product `BASLUS-00804DOM`, 8 KB card buffer 0x800B0CC0, checksum of 0x1FFC bytes at
  0x800B2CBC, builder 0x800307EC, load 0x80030D4C, 0x898-byte payload at 0x800B3748 (stage, char, speed,
  volumes, config, 6 per-stage best-rank bytes, 5 unlock bytes, 6×10 ranking entries); default rival scores
  0x80072598 (10 per stage) with colour tables 0x80072688 / 0x8007291C / 0x80072B74. Stage advance 0x800130DC.
  Disc: STR list (OPENING, END1-5, STAFF, ADLOGO, STAGE.STR, COMMON.STR), per-stage overlays at 0x800C0000
  (gadget + obstacle "Jama" code), STAGE13/STAGE14 front-end/title overlays, STAGEnn.DAT palette bank
  (undecoded), object budgets (C/O 40/91, 57/96, 30/296, 54/165, 60/177, 86/159), DMN per-character vertex
  counts and frame layout.
- Scope for the sequel (§9 of the doc): a gap table original → current build → needed, covering hint tiles,
  per-stage trick counts, obstacle intruders, continues, pause menu, scoring/rank thresholds, unlocks,
  stage fidelity (real placements, alternate routes, stage-specific mechanics, multipart stage 6), full
  OPTION (6×10 ranking, real button remap, memory-card save/load/format/overwrite), music route (XA/CD-DA
  vs VAB-sequenced), cinematics (OPENING, 5 endings, STAFF), then the seven new stages and editor controls;
  build order S0–S7 and open owner decisions (stage 1 theme, story hook, 5 or 6 characters, keep original
  stages, music route, QoL departures, save layout).
- Checks: docs only (`node -e require nrknowledge`, `node tools/gen_taskboard.js`); no ROM rebuild or
  emulator run. Next: owner answers the open questions; then S1 (rules complete) or saved ranking/memory
  card in the current build.

## 22. 2026-12-25 — Detailed sequel plan and improvement roadmap

The owner asked for a detailed sequel plan and how to improve the current build. Full plan:
**`docs/MR_DOMINO_2_SEQUEL_PLAN.md`** (new document; no game code changed).

- Work backlog with priority/size/acceptance: engine rules R1–R11 (per-stage trick count and required
  count, hint tiles, real scoring shapes, trick refunds, ROM rank thresholds + `YOU ARE THE BEST …`,
  results with `NUMBERS LEFT`, obstacle intruders, continues + pause RESTART/RETIRE/EXIT, character
  traits + unlock gating, camera), original-stage fidelity S1–S8 (stage JSON as one source of truth,
  official titles and counts 5/7/5/5+/8+/3-part, real switch/tile placement, alternate routes,
  stage mechanics incl. the three-part Stage 6, palettes from `STAGEnn.DAT`), front end/save F1–F5 +
  B1–B3 (CONTINUE row, full OPTION, 6×10→7×10 ranking with rival tables, name entry, real BUTTON
  ASSIGN, memory-card UI, 1-block save `BASLUS-DOMINO2` over the BIOS card functions in `psxapi.h`),
  audio/movies A1–A6, tooling/tests T1–T7 (manifest build, png2th4/obj2tmd/mid2seq, overlay
  disassembler, no-code stage editor, host harness to 260+ checks).
- Seven new stage specs: owner slot (recommended The Giant Library; alternatives Movie Theater, The Big
  Bathroom), Toy Store, Diner Kitchen, Video Arcade, Beach Boardwalk, Train Station, Domino Factory
  (3 parts). Each: loop, 5–8 required + 2 optional tricks with names/gadgets, intruder, supply, tiles,
  music, palette, object budget; rank thresholds per stage proposed.
- Foundation: stage JSON schema v1, `tools/stage_data.py` → generated `stages.h`/`tracks.h`/`ranks.h`;
  disc layout `STG1..STG7` + `MOV/` + `XA/` keeps the ISO root under 30 entries.
- Milestones M0–M10 with exit checks; first five steps: ROM rank thresholds/results line, stage JSON +
  generator, host checks, memory-card save, XA/STR feasibility spike.
- Correction found while writing (updated in the deep-dive §9.4 and README): mkpsxiso 2.03 DOES support
  `<file type="mixed">` XA/STR files and `<track type="audio">`; PSn00bSDK ships `cdrom/cdxa` and
  `mdec/strvideo` (psxpress) examples. Music and movies are feasible; the earlier "mkpsxiso cannot"
  note was wrong.
- Checks: docs only (`node --check ds/kit/nrknowledge.js`, `node tools/gen_taskboard.js`); no ROM rebuild,
  no emulator run; host result (188 pass) untouched.

## 23. 2026-12-25 — Sequel plan started: rules, ranks, unlocks, save and memory card (second build)

The owner asked to implement the sequel plan. First slice landed in the engine (the parts that need no new art,
music or movie files):

- Per-stage trick data: `MAXGAD 12`, `NTILE 10`, `stage_t.ngad/need`; switch names and positions in `STn_GAD`
  (Stage 1: 5; Stage 2: 7, title now `SHOP TILL YOU DROP`; Stage 3: 5; Stage 4: 5 + 2 optional; Stage 5: 8 + 2
  optional; Stage 6: 4). Each switch has its own refund (70) and a `required` flag; clear = all required fired.
- Hint tiles (`TK_HINT`, cyan): a standing domino on a hint tile links the chain across a gap (up to `HINT_LINK`).
- ROM rank ladder: `RANK_THR[6][8]` (0x800734C4), `RANKWORD` TOWN..UNIVERSE, `rank_for()`; results now show
  PLACE (from the 10 ROM rival scores per stage, `RIVAL_SCORE`), TRICKS n/need, DOMINOES LEFT BEHIND, NUMBERS
  LEFT, `YOU ARE THE BEST IN/ON THE ...`, `RANK IN THE ...` on a new best, FINAL, NEXT/TOTAL; per-stage best
  score and best rank tracked.
- Intruders: `OBS[6]` one per stage patrols a lane stretch (`obs_s16`); a hit makes Dom reel 60 frames (no death,
  no laying). Drawn with the stage's domino prop for now.
- Continues: `continues` (3 per new game via START; GAME OVER START spends one and retries from the card, none ->
  title; menu `RESTART Xn`); pause menu RESUME / RESTART / RETIRE (UP/DOWN + X; START resumes; SELECT title).
- Characters: speed/breath traits (Bruce +8%, Pierre -15% +150% breath drain, D-M-?0 +20% +90% drain); unlocks
  start with Mr./Miss, Bruce on beating the game, Pierre on County all six + beat, D-M-?0 on U.S. all six + beat;
  select screen skips locked characters.
- Save: `src/save.h` (`save_data_t`, pack/unpack, sum checksum, 64-byte blob in one 8 KB block); memory card in
  `main.c`: `BASLUS-DOMINO2` block file over 128-byte sectors with the standard directory entry (0x51, size
  0x2000, name at +10, XOR checksums), format (header, free dir 0xA0, broken-sector list, write-test frame),
  save/load/overwrite; BIOS card calls on PSX (`InitCARD`, `StartCARD`, `_bu_init`, `_card_read`, `_card_write`,
  `_card_info`), in-memory card on the host (`host_card`). MEMORY CARD screen: FORMAT with ARE YOU SURE, SAVE,
  LOAD, OVER WRITE, original messages; LOAD sets `have_save` and the menu gains a CONTINUE row that reloads the
  saved stage card.
- Front end: ranking all six stages (LEFT/RIGHT), 10 ROM rivals + YOU, 11 entries scrolled 3 rows; BUTTON ASSIGN
  page 1 real lay-button remap (ANY FACE / CROSS / CIRCLE / SQUARE / TRIANGLE), stored in the save and used by
  `lay_held()`; HOW TO PLAY text updated.
- Tests: `ds/tests/domino2_host_dump.c` grown from 188 to 281 checks (stage counts, names, rank boundaries,
  placing, results values, hint link, continues, traits, unlocks, remap, save block, card format/checksums, menu
  flow with FORMAT/SAVE/LOAD, CONTINUE, no-card case, intruder stumble); `ds/tests/host/psx/psx_host.h` gains
  `#define NR_HOST 1`.
- Build and emulator: real-asset ROM rebuilt with PSn00bSDK 0.24 (ISO 7,970,928 B, md5
  `550e291793deedd669570391f5e05737`, EXE 505,856 B), copied to the private `downloads/private_real_build/`.
  pcsx_rearmed (HLE BIOS) shots showed the new menu, OPTION, STAGE 1 and STAGE 2 rankings (RIGHT switches
  stage), BUTTON ASSIGN page, MEMORY CARD (CARD 1, FORMAT confirm, SAVE -> DATA EXISTS ON MEMORY CARD with LOAD /
  OVER WRITE / FORMAT, LOAD) and the menu with CONTINUE. Not verified: hardware, a real card on the RG DS Plus,
  save persistence across emulator runs, the new rules in the emulator, sound by ear.
- Still open from the plan: stage JSON + generator, real placements/mechanics/three-part Stage 6, palettes,
  camera, music (XA) and movies (STR), seven new stages, endings/staff, editor and tools. All listed in the
  sequel plan's new §0 status.

## 24. 2026-12-25 — M1 data foundation: stage JSON + generators; OPENING row in OPTION (third build)

- Stage data moved out of `src/main.c` into `games_source/mr_domino_2_psx/stages/stage01.json`..`stage06.json`:
  title, subtitle, blurb, loop (rounded_rect or waypoints, rotate_to, heights none/knots/list/const), asset file
  names and placement, prop indices, supply, trick switches, 10 tiles, intruder, 8 rank thresholds, 10 rivals
  (name + score each).
- `tools/make_track.py` now builds `src/tracks.h` from the JSON loops; it also checks that every trick, tile and
  the intruder patrol sits inside the loop. Regenerated tracks.h is byte-identical to the old one below its header.
- New `tools/stage_data.py`: validates the JSON (font-safe text lengths, 8.3 asset names, switch/tile/rival/rank
  counts, one or more required tricks, rising ranks, descending rival scores, rival name lengths) and writes
  `src/stages.h` (NSTAGE, MAXGAD, NTILE, RANKWORD, RANK_THR, RIVAL_NAME[NSTAGE][10], RIVAL_SCORE, obs_def_t + OBS,
  STn_GAD, STn_TILE, STAGES). Both tools take `--check`.
- `main.c`: the hand-written switch/tile/STAGES/OBS/rank/rival tables are gone; it includes stages.h after the
  `stage_t` typedef, and the ranking screen reads `RIVAL_NAME[rank_stage][i]`.
- Tests: `ds/tests/test_domino2.js` runs `make_track.py --check` and `stage_data.py --check`; harness gains two
  checks (rival names per stage, generated switch names/required flags) -> 291 pass, 0 fail.
- M4 slice: OPTION has a fifth row `OPENING` (purple). X replays the in-engine opening cinema; skip or end returns to
  OPTION (`intro_ret`). Host checks: wrap UP/DOWN to and from OPENING, replay, skip back to OPTION, replay again,
  timeout back to OPTION. Seen in pcsx_rearmed (OPTION with five rows and OPENING selected; the opening replaying).
- ROM: ISO 7,970,928 B, md5 e645002e29edbdcc5f5746d2e2b283bf, EXE 505,856 B; private copy + README updated.
- Still open, in the plan's §0.1 "Next" list: S3 real placements, S5 mechanics, S6 camera, R7 character intruders,
  F1 attract loop, F2 name entry, M5 audio, M6 movies, M7 tools, M8 seven new stages.

## 25. 2026-12-25 — M3: overlay decoder, stage 1 start and tiles (fourth build)

- New `games_source/mr_domino_2_psx/tools/overlay_dis.py`: pure Python decoder for the stage overlays
  `STAGEnn.BIN` (loaded at 0x800C2000, file offset = VA - base). Header: u32 gadget count, strings, handler
  pointer table; each stub `j tail; addiu s1, zero, K` gives the switch score K. The tool finds the init calls
  to the EXE helpers (0x80017424 switches, 0x80016714 floor boards, 0x80018e64 props, 0x80019080 actors,
  0x80014ec8 start, 0x8002cc50 settings + lane grid), reads a0..a3 and stack words from the instructions before
  each call and its delay slot, and decodes: switch cells (map, col, row) + tile numbers, 11 floor boards
  (w, h, 32-bit cells), 24 props (position, model, variant, angle), 4 actors, start, 119 lane nodes (24 bytes
  each) and the 8 anchors after the grid. Options `--switches --maps --props --anchors --json --check
  --selftest`; `--selftest` builds a synthetic overlay and is run by the host test.
- STAGE01.BIN: 5 switches on boards (2,1,7), (4,19,3), (7,2,1), (9,13,2), (10,3,2); icon tiles 9/20/24/32/36;
  scores 100/120/150/200/250; 11 boards, 835 cells; start (-1250,0,-1750) map 0 cell (2,9); 24 props, 4 actors;
  119 nodes; 8 anchors. STAGE03 and STAGE04 decode the same way; stages 2, 5, 6 partly.
- `stages/stage01.json`: `loop.rotate_to = [-1250, -1750]` (decoded start, T1 length stays 15776); tiles 0..7 =
  the 8 anchors as (s, lat) (2880,150) (3936,171) (5984,-17) (7136,266) (10656,50) (11648,222) (13664,75)
  (14752,352), kinds assigned by us; tiles 8..9 extra for NTILE=10. Switches and intruder keep our layout,
  re-based for the rotated start (tricks become HIGH ROLLER 2048, ROULETTE SPIN 3448, DICE ROLL 6624,
  CHIP TOWER 10224, LUCKY DICE 14024; intruder s 11824). Switch world positions remain open: the switch cells
  are floor board cells and the board cell -> world table is not decoded yet.
- Tests: `ds/tests/domino2_host_dump.c` recover-tile, switch-name and intruder-position checks follow the new
  data; `ds/tests/test_domino2.js` runs `overlay_dis.py --selftest`: 292 pass, 0 fail.
- Docs: sequel plan §0.2, this section, README, nrknowledge `domino2-overlay-dis`, WP-9.1 notes, taskboard.
- Not done: board cell -> world mapping (real switch s/lat), the anchor's role (tiles vs. other track marks),
  stage 1 tile kinds, real props/tiles from the 24-prop table, ROM rebuild.

## 26. 2026-12-25 — M3: board cell -> world, stage 1's real switch positions (fifth build)

- Board cell -> world, measured from the original running in pcsx_rearmed with a headless frontend that logged
  world x/y/z, cell map/col/row and the pad every frame: `world_x = X0[map] + 100*col`, `world_z = Z0[map] -
  100*row`; 100 units a cell, y from the floor heights. Board origins (X0, Z0): 0 (-1450,-850), 1 (-1650,-50),
  2 (-1450,1450), 3 (-1450,2250), 4 (-650,2350), 5 (1350,2150), 6 (1950,1250), 7 (1850,550), 8 (1350,-2150),
  9 (-550,-2550), 10 (-1450,-2050). The origins are not plain literal tables in the overlay, STAGE01.DAT or the
  EXE; they come from the trace.
- Routes seen in the trace: the no-input lap walks map0 col 2 rows 9..0, map1 (4,7)..(4,4)..(5,4)..(5,0), map2
  col 3 rows 14..0, map3 diag (3,7)..(7,3), map4 row 4 cols 0..19, map5 diag (0,2)..(6,8), map6 col 0 rows 0..3
  and stops at (6,0,3) (world 1950, 950) for about 160 frames before the lap restarts. Holding D-pad LEFT leaves
  the lane at the junction cells (cell bit 31 with pad bit 0x8000): map4 row 4 to (19,2), map5 (0,0)..(8,8),
  map6 col 2 rows 0..6, map7 col 4 rows 0..26, map8 diag (8,0)..(0,8), map9 (19,4)..(14,4)..(2,3) where it
  stops. LEFT to map9 col 14 then RIGHT (cell bit 30 with pad bit 0x2000) climbs map9's diagonal to (10,0),
  row 0 to (8,0).., map10 (8,5)..(3,0) (world -1150,-2050) and map0 (3,11) up col 3 into map1. `0x8001b9e0` does
  the junction turn on the pad word `0x800b76fc` (LEFT 0x8000, RIGHT 0x2000, UP 0x1000, DOWN 0x4000, A/B/X/Y
  0x20/0x40/0x10/0x80); the cell's direction bits 13..15 are the 8-step heading.
- Switch world points and their T1 (s, lat) (nearest sample, signed lateral offset, rounded): (2,1,7) -> (-1350,
  750) -> s 2496, lat 100; (4,19,3) -> (1250, 2050) -> 6272, 50; (7,2,1) -> (2050, 450) -> 8480, 50; (9,13,2) ->
  (750, -2750) -> 12800, 75; (10,3,2) -> (-1150, -2250) -> 15200, 281. `stages/stage01.json` tricks become
  HIGH ROLLER 2496/100, ROULETTE SPIN 6272/50, DICE ROLL 8480/50, CHIP TOWER 12800/75, LUCKY DICE 15200/281
  (the old order kept; it is the switch table's score order 100/120/150/200/250).
- The invented extra tile at (15000, -150) lay on the approach to the real LUCKY DICE switch; its recover kind
  pulled the host bot off the switch lane and FAST missed arming it on lap 1. Moved to (9600, -180). The 8
  anchor tiles keep their (s, lat); all tile kinds and the 2 extra tiles remain ours.
- `tools/overlay_dis.py`: `BOARD_ORIGINS`, `cell_world(map, col, row)`, switch records carry `world`, new
  `--world` option (also shown by `--switches` and the default report), docstring, selftest assertion.
- Checks: `node ds/tests/test_domino2.js` 292 pass 0 fail; `overlay_dis.py --selftest` and `--check` OK.
- Not done: stage 1 tile kinds, the intruder position, the 24 props / 4 actors placement in the engine, stages
  2-6 overlays (other init layouts), ROM rebuild.

## 27. 2026-12-25 — M3: real stage 1 tile kinds from the board cells (sixth build)

- The 8 anchors are NOT floor tiles: they are the camera rail. The EXE global `0x800909cc` points to the anchor
  table and only the camera code reads it (`0x8002d1c8` sets GTE registers and calls `0x8002d940`, `0x8002dc90`,
  `0x8002de94`, `0x8002e858`, `0x8002e94c`); no floor or tile code touches them.
- The real floor tiles are bits 19..22 of the board cells (a 4-bit tile/event number). The per-cell handler
  `0x800197d0` reads `(cell >> 19) & 0xf` and calls `0x80019b24` on it; `0x80015b54` writes it back. STAGE01 has
  30 special cells: 1 (9 cells), 2 (11), 3 (2), 14 (6), 15 (2).
- Kinds, measured in a frame trace of the original running in pcsx_rearmed (world position and pad, no input,
  and with D-pad LEFT held):
  - 1 = **accel**: (2,3,5) @(-1150,950) at f12606 and (2,0,5) @(-1450,950) at f12952..13076 double the walker
    speed (7.5 -> 16.5 units a frame) for about 40 frames.
  - 2 = **decel**: (4,3,4) @(-350,1950) at f12700..12840 and (8,3,5) @(1650,-2650) halve the speed to 3.5
    units a frame for about 120 frames.
  - 15 = **lap end (goal)**: the 2 cells (6,0,3) @(1950,950) and (9,2,3) @(-350,-2850); the walker stops for
    about 160 frames, then restarts at the start cell (0,2,9). It is not one of the engine's 5 tile kinds.
  - 14 = not verified: slows to 4.5 units a frame for about 45 frames, screen fade (`0x2e94`), freezes the stage
    timer (`0x2ecf=1`, checked at `0x8001ca64`), SE 0xe, pushes child proc 4.
  - 3 = not verified: the 2 cells (6,1,3) @(2050,950) and (9,2,0) @(-350,-2550) next to the lap ends; sets
    `0x2cc0=1`, zeroes struct 0, SE 0xd, pushes child proc 1.
- `stages/stage01.json` tiles are now 10 real cells converted to T1 (s, lat) (nearest sample, signed lat): the
  9 accel cells 1297/-100, 2697/0, 2697/300, 5074/-50, 7574/-50, 9674/150, 10474/-150, 12036/371, 15573/0 and
  the decel cell 4646/150 (map 4 (3,4)). NTILE is 10, so the other 10 decel cells, the goal cells and the kinds
  3/14 are not in the JSON yet. The invented tiles on the anchors and the 2 extra tiles are gone. `tracks.h` and
  `stages.h` regenerated.
- `tools/overlay_dis.py`: `TILE_KINDS`, `tile_cells()`, `--tiles`; `--check` rejects an unknown tile number;
  the selftest asserts the tile cell decode; docstring: anchors = camera rail, not tiles.
- Host test: tests 9 (recover), 10 (reset) and 19 (hint) read stage 2's tile list through a new helper
  `stage_data(n)` because stage 1 has no such tile now; the reset tile check uses `STAGES[stage].supply0`.
- Checks: `node ds/tests/test_domino2.js` 292 pass 0 fail; `overlay_dis.py --selftest` and `--check` OK;
  `--tiles` prints 30 tile cells (1 x 9, 2 x 11, 3 x 2, 14 x 6, 15 x 2).
- Not done: the kinds 3 and 14, the real cells left out by NTILE=10, the intruder position, stages 2-6 overlays,
  ROM rebuild.

## 28. 2026-12-25 — M3: stages 2-6 overlays, the jama decode, stage 1 scenery props (seventh build)

- `tools/overlay_dis.py` decodes all six overlays (`--check` OK for STAGE01..06.BIN): `header()` finds a pointer
  run of any length, `check()` does not demand header count == switch count, `tile_cells()` leaves `world` out
  for maps without origins, anchor bounds are +-8000 (stage 3 reaches 4500).
- Decoded (owner's release, not in the repo):

  | stage | header count | handler pointers | switches (scores) | boards | props | actors | lane nodes / anchors | tile cells |
  |---|---|---|---|---|---|---|---|---|
  | 1 | 5 | 5 score stubs | 5 (100/120/150/200/250) | 11 | 24 | 4 | 119 / 8 | 30 (1,2,3,14,15) |
  | 2 | 9 | 7 pointers to functions | 7 (no score constants) | 9 | 31 | 5 | 49 / 4 | 40 (1,2,3,14,15) |
  | 3 | 6 | 6 score stubs | 5 (300/100/150/200/250) | 11 | 38 | 4 | 22 / 10 | 6 (1,2) |
  | 4 | 7 | 9 score stubs | 9 (100/110/120/130/150/170/200/250/300) | 18 | 51 | 8 | 81 / 24 | 74 (1,2,3,14,15) |
  | 5 | 11 | binary start, no stubs | 10 (no scores) | 20 | 33 | 9 | 104 / 55 | 0 |
  | 6 | 12 | pointer tables | 11 (no scores) | 24 | 34 | 11 | 15 / 6 | 11 (values 6,7,8, not decoded) |

  Switch cells: stage 2 (0,2,35,t3) (0,3,6,t10) (2,16,0,t20) (4,1,2,t31) (4,2,15,t34) (7,35,2,t45)
  (7,24,2,t49); stage 3 (9,2,21,t27) (2,2,19,t6) (4,1,15,t12) (8,3,29,t23) (8,3,13,t21); stage 4
  (5,1,0,t9) (5,11,1,t10) (8,2,2,t18) (10,12,16,t25) (2,1,2,t0) (11,21,2,t26) (12,2,1,t36) (3,7,1,t35)
  (14,20,0,t40); stage 5 (9,6,11,t26) (10,6,1,t12) (12,1,4,t30) (12,6,19,t43) (14,4,8,t39) (16,4,5,t9)
  (0,7,17,t13) (1,21,2,t10) (4,2,7,t46) (6,21,2,t45); stage 6 (1,11,1) (2,2,10) (3,7,1) (10,16,3)
  (11,3,12) (12,18,4) (13,2,9) (21,3,10) (22,14,4) (22,3,2) (23,3,13), tile numbers 0. Starts: stage 2
  (-2450,0,-1750) map 0 (2,45); stage 3 (-1350,0,-3650) map 10 (4,3); stage 4 (-3150,0,850) map 4 (1,30);
  stage 5 (-250,-450,-950) map 8 (2,6); stage 6 first start (950,1000,-450) map 0 (2,11) (3 start calls, the
  3 sub-stages).
- Intruder / obstacle (jama): the `0x80019080` actor table is NOT the obstacle. It lists animated prop ids: the
  render code at `0x8001f568` draws an id when byte 0 of its 20-byte entry in `0x800b06c0` is 1; in the stage 1
  RAM dumps actor ids 22 and 24 flip active during the run. Stage 1's 4 actors are at (-1450,0,1250),
  (1950,0,1550), (2050,100,-650), (150,0,-2850) with ids 11, 22, 24, 34.
- The jama is a task inside the overlay: STAGE01's init `0x800c79d8` sets 4 slot records at
  `0x800d3938 + (0x80..0x83) * 0x50` to speed 370 (23.1 units a frame; the JSON intruder speed is 24) and
  position 2150, sets `0x800d3748 = -900`, and picks the active slot `0x800d36f0` = 0x82, or 0x83 when the
  halfword `0x800b36b6` is 2. The state machine `0x800c7a6c..0x800c82d0` reads the walker direction
  (`0x800b2ec1` via `0x800153c4`), the walker position (`0x800b2e80/82/84` via `0x80015354`) and the pointer
  `0x800b2cf8` (`0x80015394`), jumps on the direction through the 8-entry table `0x800c2108`, and moves the
  position field by |cell - walker coordinate| clamped to 100 units (0x65) a step. Live in the stage 1 run (RAM
  dumps f10600..f14600) the speed stayed 370 and the position moved 2150 -> 2093 -> 2050 -> 1950 ... in 100-unit
  cell steps. Not decoded: the coordinate meaning and the patrol; the JSON intruder stays ours.
- Stage 1 props: the 24 overlay props (world x, y, z, model, variant, angle 0/90/180/270 degrees) are `scenery`
  in `stages/stage01.json` (first (-1550,-50,-450) model 5 variant 5 angle 0; last (1950,100,-1050) model 27
  variant 7 angle 180; models 0..34 of O01.TMD's 91 objects). `stage_data.py` validates `scenery` and emits
  `scen_t ST1_SCEN[]`; `stage_t` gains `scen`/`nscen`; `draw_world()` draws them (`model < nprop`, range 220,
  yaw = angle * 4096 / 360).
- Host test block 23b checks the scenery; `node ds/tests/test_domino2.js` 297 pass 0 fail; `overlay_dis.py
  --selftest` OK; `stage_data.py --check` OK.
- Not verified: the on-screen scenery (the PSX build was not rebuilt or run), the angle sign and variant meaning,
  the stage 2-6 switch and tile positions in the JSONs (no board origins for those maps), the jama meaning, the
  STAGE06 tile values 6/7/8.

## 34. 2026-12-25 — M3: the prop light fitted to named faces of a chess pawn (thirteenth build)

- The light of section 33 rested on a left/right half comparison of a piece. Redone against faces whose normals are
  known from the model: the white pawn on the red/white board (`/tmp/origshots2/shot_11450.raw`, pixel box
  x 204..246, y 128..176). Its plinth (STAGE01/C01.TMD models 4-7) has a flat top ring and 45 degree chamfers:
  - top ring, n = (0, 1, 0): mean colour (189,155,153);
  - west chamfer, n = (-0.894, 0.447, 0): mean (144,118,116);
  - south chamfer, n = (0, 0.894, -0.447): mean (164,139,139).
  The camera looks toward +Z, so these are the three faces the camera sees on the near side of the plinth.
- The piece has a pink material tint (the white squares next to it read (240,240,240) neutral, so the tint is the
  piece, not the light). Fit: shade = 46 + 59 * |N.L| in rgb units (128 = full texture), L = (-0.115, 0.927, 0.357)
  (from above, a little to the west and toward the camera), tint = (0.975, 0.80, 0.79). This gives rgb
  (98,80,79) for a +Y face -> pixel (189,155,153), (160,132,130) for the south chamfer and (144,118,116) for the west.
- `tools/export_assets.py`: `prim_shade` returns three channels (amb 46, dif 59, L above, tint), capped at 127;
  `pack_objs(objs, shade, tint)`; only `floor.bin` (stage 1 C01.TMD, the pieces and the clock) gets the pink tint,
  the other floor/props files stay neutral with the same light. `src/main.c` `draw_obj`: textured prims now use
  all three rgb bytes (the stamina override stays grey).
- Check: PSX build, stage 1 shot 2300. The piece faces in our render read (188,152,148) on the lit side and
  (148,120,120) on the chamfer, against the measured (189,155,153) and (144,118,116). Host test 324 pass 0 fail;
  `stage_data.py --check`, `make_track.py --check` OK. Stages 2-6 were not re-run after this change; their files
  keep the neutral tint and a +Y face there now renders 195 instead of 215.

## 33. 2026-12-25 — M3: the prop shade light measured from the original screenshots; stages 2-6 checked on screen (twelfth build)

- Light measured from the original's raw screenshots of stage 1 (`/tmp/origshots2/shot_11410.raw`, `shot_11380.raw`):
  - The white-CLUT props (chess pieces, clock) draw as NEUTRAL greys: top faces about (240,240,240), the sides
    (176..208) and the dark faces about 136; the clock's bright parts tilt only slightly blue ((198,193,217)).
    So the light colour is white (the invented light was neutral too; now it is measured).
  - The right half of a piece is brighter than the left half (mean (210,204,207) against (184,165,165)), so the
    light comes from above and tilts toward the right-front of the screen.
  - Shade range in rgb units where 128 = full texture: 240/255*128 = 120 (lit) and 136/255*128 = 68 (dark).
- `tools/export_assets.py`: `_LX, _LY, _LZ = 0.30, 0.80, 0.45`, `_SH_AMB, _SH_DIF = 68, 52` (was 0.25/0.80/0.45 and
  54, 74). Everything else of the face shade is the same as section 32. The GTE light setup in the EXE
  (CTC2 writes to control regs 0x08..0x0E) was not decoded; the measurement comes from the screenshots.
- Stages 2-6 on screen (PSX build in pcsx_rearmed, temporary `load_stage(n)` at the card confirm, reverted and
  rebuilt): stage 2 shows the snack boxes with a light top face and a darker side face (the shade works there
  too); stages 3, 4, 5 and 6 start and draw their scenes and props (stage 3 white blocks, stage 4 the pale
  park ground and a lamp post, stage 5 the tile ring, stage 6 the red floor and white props). No crash in any.
- Host test 324 pass 0 fail; `stage_data.py --check` OK. Not verified: the light in the original is per-vertex
  gouraud with its own GTE setup; ours is one flat shade per face and ignores the prop yaw.

## 32. 2026-12-25 — M3: lit textured props get a face shade; the white props stop being flat (eleventh build)

- Cause (checked earlier): the original's CLUTs at x=512..768 stay white `0xFFFF` too, so the flat white props are
  lit textured prims drawn with rgb 128 and no light. The chess pieces, the clock and the big white slabs are
  objects of the FLOOR file (C01.TMD models 3-11, 22, 24-27, 32-35), not only of the props file.
- `tools/export_assets.py`: `pack_objs(objs, shade=True)` gives each lit textured prim `rgb =` one flat shade from
  its face normal: `shade = 54 + 74 * |N.L|` (L = (0.25, 0.80, 0.45) world, Y up, two-sided) = 54..128. The floor
  (`floor*.bin`) and props (`props*.bin`) files are packed with shade=True; the character sheet and the
  untextured prims keep their own rgb.
- `src/main.c` `draw_obj`: a textured prim now uses `pr->rgb[0]` for its colour (was the constant 128); the
  character still overrides it with `rgb_ov`.
- PSX build rebuilt (assets re-exported from the owner disc, ISO rebuilt) and run in pcsx_rearmed (stage 1,
  shots 2150..2600): shot 2300 shows the chess pieces and the clock with grey shaded faces and the wooden floor
  a bit darker; no crash. First try with shade 112..176 showed no change because shade >= 128 clips to white.
- Not done: gouraud (per-vertex) shading like the original, the colour tint of the original's light (ours is
  neutral grey), the white CLUT props in stages 2-6 not checked on screen.
- Host test 324 pass 0 fail; `stage_data.py --check` OK; `make_track.py --check` OK.

## 31. 2026-12-25 — M3: the real jama patrol in the engine (tenth build)

- `stages/stage01.json` intruder = the original's patrol: `{"lo": 1950, "hi": 2150, "lat": -320}` (the lane lat is
  still ours). Stages 2-6 keep our stretches as `lo`/`hi` = the old s ± 700 on the same walk.
- `stage_data.py` validates lo < hi and (hi - lo) % 100 == 0, and emits `obs_def_t { lo, hi, lat }`.
- `src/main.c` patrol (from the original RAM dumps f10850..f11400 and the 1-frame dumps f10920..f10970): idle at
  hi; wakes when Dom leaves the start cell (ps >= 200); walks 100-unit legs in 7 steps of 100/7 units, one step
  every 2 frames (14 frames a leg), the position kept in 1/14 units (leg 1400, step 200) so the shown value
  rounds like the original (2050, 2036, 2021, 2007, 1993, 1979, 1964, 1950); at each waypoint it waits at least
  16 frames and until Dom has entered a new 200-unit board cell; it turns around at lo and hi. The hit rule
  (55 units) and the 60-frame stumble are unchanged.
- Host tests block 24 updated (lo/hi/lat, idle at hi, patrol after Dom runs on, the hit and the stumble);
  `node ds/tests/test_domino2.js` 324 pass 0 fail; `stage_data.py --check` OK; `make_track.py --check` OK.
- PSX build rebuilt and run in pcsx_rearmed (stage 1, inputs of the earlier run, shots 2150..2600): the run starts
  and plays (shot 2450). The stumble on screen was not seen in these shots.
- Not verified: the wake threshold (ps >= 200 is our reading of "Dom leaves the start cell"), the exact cell
  gate (we use ps / 200), the stage 1 lane lat (ours), the jama prop (still the stage's domino prop).

## 30. 2026-12-25 — M3: stages 2-6 scenery props, scenery rotation checked, the jama patrol measured (ninth build)

- Stages 2-6 scenery: `stages/stage02.json`..`stage06.json` hold `scenery` lists from `overlay_dis.py` props():
  31, 38, 51, 33, 34 props (angles 0/90/180/270; variants 1..8; models up to 54). `stages.h` has ST2_SCEN..
  ST6_SCEN; `stage_data.py --check` OK.
- Scenery rotation: verified, not changed. The 24 stage 1 records in the original's live RAM (0x800b45b4 record
  table, dumps f10600..f24000) equal the JSON angles and positions: 0 = identity, 90 = [[0,0,4096],[0,4096,0],
  [-4096,0,0]], 180 = diag(-4096,4096,-4096), 270 = [[0,0,-4096],[0,4096,0],[4096,0,0]]. EXE: yaw =
  (angle << 12) × 0xb60b60b7 / 4096 = angle × 4096 / 360, RotMatrix({0, yaw, 0}) = [[cy,0,sy],[0,1,0],
  [-sy,0,cy]] (psxgte.h doc; GTE applies rows to the vertex) = `set_object(tilt 0)`.
- PSX build run (pcsx_rearmed; temp `load_stage(n)` at the card confirm, reverted): stages 2-6 start and show
  their props on screen.
- JAMA patrol (original disc RAM, 10-frame dumps f10850..f11400 and 1-frame dumps f10920..f10970):
  - position 0x800d61a8 walks 1950..2150 in 100-unit legs; one leg = 7 steps of 100/7 (14.3) units, one step
    every 2 frames (2050, 2036, 2021, 2007, 1993, 1979, 1964, 1950 in f10938..f10952) = 100 units in 14 frames
    (7.1 units a frame); holds 16 frames at 2050 and 16 frames at 1950; 0x800d61a0 = 370, 0x800d36f0 = 0x82.
  - state 0x800d2ca8 1 = rising, 2 = falling; target 0x800d2cf0 = 1950/2050/2150; aim coordinate 0x800d2ce4
    = walker's board cell coordinate (200-unit steps), move needs |cell - 0x2ce4| < 101.
  - stage01.json intruder unchanged (ours).
- Host test block 23b covers all six scenery lists; `node ds/tests/test_domino2.js` 324 pass 0 fail.
- Not verified: stage 2-6 board origins, variant meaning, 370 versus 7.1 units a frame, texture look of props
  that draw as flat white shapes (stage 1 clock and chess pieces).

## 29. 2026-12-25 — M3: all 30 real stage 1 tile cells, kinds 3 and 14 decoded (eighth build)

- Kinds 3 and 14 (traces `tl.txt`, `te2.txt`, `te.txt` + dispatch `0x80019b24`):
  - 3 = `stall`: the walker stops about 50 frames at (9,2,0), then runs on at normal speed; `0x80015d80` sets
    walk mode 1, state 1, timer 0 and zeroes `0x3ff4` (pending chain points), `0x3ffc` (banked chain bonus) and
    `0x2e92`; SE 0xd, event 1.
  - 14 = `drag`: speed drops to about 30% of the entry speed for about 45 frames ((6,2,1) 16.75 -> 4.5 u/f,
    (0,0,5) 7.2 -> 2.25 u/f), then normal; `0x2e98` 1/2, `0x2e9a` 2/3 (3,2,1,0 after fast entry; 2,1,0 after
    normal entry), `0x2cc0` 4/5, `0x80014bb0(4)`.
  - Correction: the fade `0x2e94`, the timer freeze `0x2ecf`=1, SE 0xe and event 4 are kind 15 (lap end), not 14.
- `stages/stage01.json` tiles = all 30 real board cells (T1 s/lat): 9 accel, 11 decel, 2 stall, 6 drag, 2 goal
  (the old 10 entries keep their values).
- Engine: `TK_STALL` (stand still 50 frames, 40 frame cooldown), `TK_DRAG` (speed x 30/100 for 45 frames, on
  entering), `TK_GOAL` (marker only; our lap rule is the domino bump). `stage_t` gains `ntile`; tile loops use
  `STAGES[stage].ntile`; `NTILE` is the 32 cap (JSON 1..32 tiles).
- Host tests: the stage 1 rule checks 6, 7, 11 run on the clear lane `plat = -300` (the real drag cell (0,0,5) is
  T1 397/0, at the start lane); new block 11b checks the 30 cells, the drag, the stall and the goal marker.
  `node ds/tests/test_domino2.js` 308 pass 0 fail; `overlay_dis.py --selftest` OK; `--check` OK for six stages;
  `stage_data.py --check` OK.
- Not verified: the tiles on screen (no PSX build run), the meaning of `0x3ff4`/`0x3ffc` (read as chain points),
  whether 3/14/15 are the manual's Reset/Recover/Hint tiles, STAGE06 tile values 6/7/8.

## 35. 2026-12-26 — Stage 4 and stage 6 overlay re-decode from the owner's disc (deep dive follow-up)

- The owner sent the original US disc (`No One Can Stop Mr. Domino (USA) (Track 1).bin`, 220 MB, from
  Google Drive) after the stage 4/6 deep dive. `STAGE04.BIN` and `STAGE06.BIN` are re-decoded with
  `tools/overlay_dis.py` (owner-disc files stay out of git; the dumps are in `build_assets_local/`).
- `tools/overlay_dis.py`: new `starts()` (all start calls), `grids()` (all settings blocks + lane grids +
  anchors), `--grid`; `report()` carries `starts` and `grids`; duplicate calls of the same start/settings block
  (stage 4 calls them twice/three times from re-used init paths) are merged; `check()` checks every grid and
  every start. Board cell -> world is stage-aware: stage 1 uses the measured `BOARD_ORIGINS`, any other stage
  derives the origin of each start board from its start cell (`X0 = x - 100*col`, `Z0 = z + 100*row`); the
  old code applied stage 1 origins to equal map numbers of stages 4/6 (wrong `world` points, now gone).
  Overlay Y is Y-down for lane nodes, anchors, props and starts (world y = -overlay y).
- Stage 4 decoded: 81 lane nodes, one main 38-node cycle following `next`, 7 fork nodes (1, 18, 22, 42, 51,
  62, 69). The big branch at 18 drops to overlay y -450 (world +450, raised deck), runs through 20-22-69-70-75
  and rejoins at 48, or continues 24..29-30..40-0 (whole south-west outer loop); 42 has a west bypass
  44-76..80-51; 1 and 62 have equal-length corner variants; 51/69 link to the outer loop. 9 switches with
  score stubs in table order: (5,1,0) 100, (5,11,1) 110, (8,2,2) 120, (10,12,16) 130, (2,1,2) 150,
  (11,21,2) 170, (12,2,1) 200, (3,7,1) 250, (14,20,0) 300 (tile 9/10/18/25/0/26/36/35/40). Start
  (-3150,0,850) map 4 (1,30) gives board 4 origin (-3250, 3850).
- Stage 6 decoded: 3 sub-stages in play order, each with a start, settings block and lane grid:
  6-1 sewer start (950,1000,-450) overlay = world (950,-1000,-450) map 0 (2,11), grid 15 nodes / 6 anchors,
  fork 2 to tail 9..14; 6-2 street start (-850,0,-1350) map 10 (8,2), grid 4 nodes / 4 anchors (square
  +-1400); 6-3 rooftop start (-50,-2800,-950) overlay = world (-50,2800,-950) map 20 (12,2), grid 16 nodes /
  7 anchors, forks 3 and 10. 11 switches 3+4+4 by part (maps 1-3, 10-13, 21-23). 11 tile cells: kind 8 x2 on
  board 4 (sewer tail), kind 14 x1 on board 12 (street), kind 6 x7 on boards 20-23 and kind 7 x1 on board 23
  (rooftop). (Earlier note "12 cells, 6/7/8 only" was wrong.)
- `tools/stage_map.py --lanes <overlay_json>` draws the real lane grid over the floor map (white node, orange
  fork, cyan `next`, magenta `branch`, green start; stage 6 one grid per layer). New maps:
  `shots/domino_stage4_lane_map.png`, `shots/domino_stage6_lane_{sewer,street,rooftop}.png`.
- `docs/MR_DOMINO_STAGES_4_6_DEEP_DIVE.md` updated with the re-decoded facts and corrected stage 4 height
  shares (low channel world y -50..-40 ~13 %, path ~49 %, raised terrace ~15 %, upper deck y 400..450 ~13 %).
- Checks: `node ds/tests/test_domino2.js` 324 pass 0 fail (runs `overlay_dis.py --selftest`);
  `overlay_dis.py --selftest` OK; `--check` OK for STAGE01..06.BIN from the disc; `stage_data.py --check`,
  `make_track.py --check` OK. No engine code changed. Open: which 4 stage 4 switches are optional, board
  origins for non-start maps, tile kinds 6/7/8 handlers.

## 36. 2026-12-26 — Multi-part stages and the real stage 4 / stage 6 courses in the game

- Correction to section 35: following `next` from stage 4 node 0 is an 11-node lead-in into the 29-node
  inner cycle 12..67->12 (not a closed 38-node cycle). Fork 18 branch 20 gives the closed outer lap:
  0..11-12..18-20-21-22-24..40->0 (37 nodes), which is the lap the real start (-3150,850) lies on.
- Engine: `part_t` + `stage_t.parts/nparts`; `cp` is the part in play; `start_part()` resets the part's line,
  switches and tiles; `chain_end()` on a cleared part advances to the next part and keeps score, stock and
  stamina, with the final part showing ST_RESULT. HUD shows `STAGE 6-1` etc. `stage_data.py` / `make_track.py`
  accept `"parts"` (tracks `T6A/B/C`), legacy flat fields still hold part 0.
- Stage 4 JSON: outer-lap waypoints with fillet 380 (radius must exceed the 225 lane or inner-lane points
  fold back), decoded raised-deck height list (0..448), 9 tricks 5 required + 4 optional, 10 tiles.
- Stage 6 JSON: `parts` sewer (13 nodes, y -1000..-950, 3 switches, 2 recover), street (square, 4 switches,
  1 drag), rooftop (9-node ring, y 2800, 4 switches, 7 speed tiles + 1 hint); 11 switches 3+4+4 all required.
- Checks: host test 327 pass 0 fail; tools --check OK. Not verified on PSX/emulator; board origins for
  non-start maps and tile kinds 6/7/8 handlers still open.

## 37. 2026-12-26 — Real fork and branch choice in the course engine (stage 4 and stage 6 alternate routes)

- Engine: `br_t` branches in `part_t`; route state (`route`, `phase0`, `fork_us`); `cur_s()`, `track_at_r()`,
  `track_pos_r()`, `track_y_r()`, `ground_y_r()`, `wrap_r()`, `sdiff_r()` make every track lookup route aware.
  A branch is an open course from `fork_s` to `join_s` on the main loop; the player picks it at the fork by
  steering to its side (`side` +1 left, -1 right; `FORK_SIDE` 50 units). At the branch end the main phase is
  set from the join, so the lap continues without a jump. Switches and floor tiles carry a `route` number
  (0 main, k+1 branch k); dominoes store their route; the intruder and its patrol stay on the main loop; the
  cutscene camera and painter use each switch/tile's own route.
- Stage 4 JSON: two decoded branches from the graph: PARK CORNER CUT (fork node 1, branch 5-6-7 -> join node 8,
  1760 units) with optional KITE FLY (s 900, route 1), and RAISED DECK LOOP (fork node 22, branch
  23-69-70-75-48-49-50-51-53-54-55 -> join node 40, 7936 units, decoded heights 450/300/0) with optional
  FIRE HYDRANT (s 3500, route 2). Main loop keeps 7 switches (5 required, 2 optional). Required flags for
  BENCH SLIDE (optional) and BALLOON POP (required) swapped so a clear needs the last main switch and the
  bot fires all 9 tricks. Main tiles stay on the main loop.
- Stage 6 JSON: sewer main loop is now the decoded 9-node ring (7264 units, nodes 0..8) with the south tail
  as branch SEWER TAIL (fork node 3, branch 9-10-11-12-13-14 -> join node 5, 8000 units, world y -950); its 3
  switches and 2 recover tiles sit on the main ring outside the skipped stretch; intruder 3600..6000. Street
  has no fork (4 nodes). Rooftop keeps the outer ring (7776 units) and adds branch ROOFTOP INNER (fork node
  10/0, branch 3-5-6-7-8-9 -> join node 11, 4288 units, decoded heights 2800..3300); 2 switches stay on the
  main ring (TV AERIAL, WATER TOWER) and 2 move to the branch (LAUNDRY LINE, SKYLIGHT), still 4 required.
- Tools: `make_track.py` accepts `"branches"` (open track `TnBk_*`, `FORK_S`, `JOIN_S`, fillet_open,
  resample_open); `stage_data.py` validates branches (points, side, heights, own tricks/tiles, totals) and
  emits `br_t` tables and route-tagged switches/tiles; `tracks.h`/`stages.h` regenerated.
- Tests: host bot tracks the route, keys off branch switches and avoids a fork side it does not want. New
  host checks: branch counts and fork/join/len values against the decoded lane grids, route tags of the
  branch switches, steering off the side stays on the main loop, steering to the side enters the stage 4
  corner cut and raised deck loop, the stage 6 sewer tail and rooftop inner route (climbing above 2950 at
  the roof deck), alternate course is apart from the main line, and every branch rejoins at its join.
  `node ds/tests/test_domino2.js` 343 pass 0 fail. Not verified on PSX/emulator; no disc rebuild here.


## 38. 2026-12-26 — Stage 6 tile kinds 6, 7 and 8 decoded and placed (jump, drop, drain)

- Decoded handlers in `STAGE06.BIN` (overlay base `0x800c2000`; dispatcher `0x800cb298` reads the cell kind,
  jump table `0x800c2260`, continuations `0x800c2280`):
  - **Kind 6 = rooftop jump.** Handler `0x800ccd48` / continuation `0x800cce68`: stalls, event 6, searches the
    7-entry table `0x800e5cb0` (stride `0x1c`: s16 x0,z0,x1,z1; u16 dest map/col/row; s16 f3; s16 axis), moves
    linearly along the axis at `100*f3` over `100*f3/30` frames, arcs upward `f3*32*sin(t*2048/dur)/4096`
    (engine Y-up), then places the walker on the dest cell and resets the camera. 7 cells, all outer/left lane:
    map20 (3,4) `(-950,-1150)->(-450,-1150)` f3 5 +x; map20 (9,4) `(-350,-1150)->(350,-1150)` f3 7 +x;
    map20 (17,4) `(450,-1150)->(950,-1150)` f3 5 +x; map21 (4,14) `(1150,-750)->(1150,750)` f3 15 +z;
    map22 (16,1) `(950,1150)->(450,1150)` f3 5 -x; map22 (2,1) `(-450,1150)->(-950,1150)` f3 5 -x;
    map23 (1,7) `(-1150,550)->(-1150,-550)` f3 11 -z. Flight 16/23/36/50 frames, arc 160..480.
  - **Kind 7 = rooftop inner-branch drop.** Handler `0x800cd170` / continuation `0x800cd1b4`: map23 (4,9)
    `(-850,350)`; stalls, event 6; phase 0 slides z 350->250 over 6 frames, phase 1 waits 8 frames, phase 2
    lowers world y 3300->2800 over 16 frames (`y = 2800 + 500*cos(k*64)/4096`), then places at map23 (4,10)
    `(-850,2800,250)`. The elevated inner route keeps height 3300 until s 3008 and drops to 2800 at s 3104.
  - **Kind 8 = sewer tail drain.** Handler `0x800cda20` / continuation `0x800cda94`: map4 (1,1),(2,1)
    at x 950/1050, row 1 z 3900 (map4 origin 850,4000 inferred from the floor tail end); stalls and freezes;
    phase 0 moves x 950 or 1050 -> 1000 over 20 frames, event 6; phase 2 over 60 frames rises 400 units
    (world -950 -> -550) and fades `255*frame/60`; at 60 frames unfreezes, sets current kind to 0 and sets
    the part index (`-0xfb8`) to 1 (street).
- Engine: `tile_t` gains `to_s`/`to_lat`; `TK_JUMP`, `TK_DROP`, `TK_DRAIN`; `start_tile_fx`/`update_tile_fx`
  stall controls during the move, do the jump arc, the 30-frame slide+wait+cosine drop, and the 20+60-frame
  drain that advances to the next part. `draw_world` shows green jump, violet drop and steel-blue drain tiles.
- Tools/data: `stage_data.py` allows an empty main tile list, validates `to_s`/`to_lat`, emits
  `{%d, %d, %s, %d, %d, %d, 0}` rows; `make_track.py` validates `to_s`; `tracks.h`/`stages.h` regenerated.
  `stage06.json`: sewer main placeholders gone, SEWER TAIL branch 2 drains at s 2928 lat -100/0 -> -50;
  street drag at s 5024; rooftop main 7 jumps (`512/150->928/215`, `1184/168->2688/164`,
  `2944/202->3360/122`, `4256/77->4768/55`, `5376/72->6496/127`, `6976/202->7392/150`,
  `7488/150->416/150`); ROOFTOP INNER 1 drop at s 3008 -> 3104, lat 0.
- Tests: host checks for tile counts (2 drain / 7 jump / 1 drop, no placeholders), jump arc and landing,
  drop timing and height 3300->2800, drain lane pull/rise/part switch; sewer branch bypass holds left to
  avoid the drain. `node ds/tests/test_domino2.js` 355 pass 0 fail. Not verified on PSX/emulator: no disc
  rebuilt and no PSX run here.

## 39. 2026-12-26 — Trick cutscene chain reaction, combos and one-bump clears

- Rule (deep dive §4.2/§9.1): a domino on a flashing trick switch fires its trick; the cutscene that follows shows
  the gadget reacting and ends with the next row falling at the next marked tile, so the next trick fires in the
  same chain and the combo grows.
- Engine (`src/main.c`): `dom_t.hit`; `dom_marked` (switch pad or hint tile), `chain_link` (next standing marked
  domino in lay order), `knock_between`, `cut_row_tilt`, `cut_finish`; `CUT_LEN 160`, `CUT_CUT 112`; `FX_HOP/
  TOPPLE/SPIN/SLIDE/BURST/RISE/SWING` and `gad_t.fx`; `draw_cut_fx` (flash ring, 10-spark fan, 12-square
  reaction trail, second-shot ring); second camera shot at `dom[cut_link]`; HUD `COMBO Xn`, `BONUS n`,
  `CHAIN REACTION TO ...!`. Gap handling now links through `chain_link(chain_i)`; the old `HINT_LINK` search is
  gone. Cutscene skip is START only.
- Data/editor: `fx` in stage JSON (all 57 switches mapped in `gen_stage_art.py` `GAD_FX`), `stage_data.py`
  validates and emits `FX_*`; `stages.h` and `editor/stages-data.js` regenerated; editor `Cutscene reaction`
  dropdown.
- Tests: host 13c (stage 1 two-pad cutscene link + one-bump full chain for all 9 parts with combo bonus
  500*N*(N+1)/2), 388 pass; editor 80 pass. Disc 7,044,240 B md5 `590e8035f4d2729e2a68992002e1e9f9`, pack 26e.
  Not run on PSX/emulator; cutscenes not viewed.
