# HANDOFF FOR FREEBUFF: Somari Maker, Tony Soprano Pro Skater, Jabroni Hawk, ICW

Owner: Steve (NOTAREAL Game Studio). Written 13 Dec 2026 by Claude.
Repo: https://github.com/notarealgamestudio/Notareal-Game-Studio-Developer-Kit (shared with Claude; never work from a private copy).
Suggested path: `ds/docs/handoffs/HANDOFF_SOMARI_SKATE_ICW.md`

> Complaint from Claude, read the first. Anything marked "VERIFY" has to be checked with a screenshot or a number
> before it is repeated. The reply to it is in `## 10` at the end of this file, written by Freebuff after checking.

## 0. What this is based on

Claude cloned `main` at commit `72a38ac` (13 Dec, "Copy the Tony Hawk spin, landing and ramp rules into both DS skaters") and read:
`ds/docs/plans/01_TONY_SOPRANO_PRO_SKATER.md`, `04_ICW_DS.md`, `11_SOMARI_MAKER.md`, `downloads/README.md` (Jabroni Hawk notes), `ds/docs/ICW_FIXES.md` (excerpt), `ds/STATUS_AND_REMAINING.md` (grep).
Claude did NOT build or run any ROM, did not read engine source beyond grep, and has not played anything. Comparisons to commercial games are benchmark targets. Where a statement is about the repo it comes from those files; anything marked "VERIFY" must be checked by you with a screenshot or number before it is repeated.

This handoff adds to the existing plans, it does not replace them. Put results into the existing plan files (and the new one in section 4).

## 1. Rules from Steve (apply to everything)
1. Fetch and merge latest `main` first, say what changed. Commit and push after every chunk without being asked.
2. Work in big batches. No status chatter, no re-sending zips/HTML after small steps, no extra engines, no sample ROMs he did not ask for.
3. Do it, don't offer it. No "say the word" endings.
4. Test for real (boot the ROM, look at screenshots, read RAM) before saying "tested". He was burned twice by false "checked everything". Say plainly what was not tested (RG DS Plus, audio by ear).
5. No placeholders or bare engines passed off as finished.
6. Never rename his games, characters or titles. Ask if unsure.
7. Every ROM starts on the NOTAREAL logo; title footer NOTAREAL GAME STUDIO 2026.
8. Must work on RG DS Plus (DraStic for DS; ParaLLEl for N64; stock OS and GammaOS).
9. Every problem and fix goes in the Fix register (`kit/nrfixes.js`) for Joy. Joy must be able to run every tool you add.
10. Everything must be editable inside the studio. Each engine workspace shows only its own tools; every engine has Timeline mode; no template may open the wrong editor.
11. Realistic, detailed faces (not Lego). Readable fonts. No on-screen button hints (put controls on a pause page).
12. Source for all games belongs in the repo.

## 2. SOMARI MAKER (DS, `engine/maker2d`)

### 2.1 Benchmarks
| Aspect | Commercial title | Take from it |
|---|---|---|
| Maker UX | Super Mario Maker (3DS) | touch builder, item bar, drag, undo, instant play |
| Run/jump feel | New Super Mario Bros. (DS) | accel curve, skid, variable jump, coyote time, buffer, stomp bounce |
| Speed feel | Sonic Rush / Sonic Advance, and the Somari bootleg | slope momentum, loops, springs, rings, spin |
| Art finish | Donkey Kong Country (prerendered), Sonic Rush | shaded prerendered sprites, parallax, animated tiles |

Scan Steve's own NSMB DS, Sonic Rush and Somari ROMs in the Research Lab and store the numbers in the ROM catalog. Do not hard-code from memory.

### 2.2 What the repo already says (`11_SOMARI_MAKER.md`)
- 24-point plan, every point is TODO. Done in code: 4 worlds, 4 bosses, 8 slots, 4-slot unlock (emulator-tested by `tools/makerbot.py`, not on hardware).
- Hero art is original stand-in art until Steve supplies Somari and Sonichu sheets through the MKHR hero slot.
- Rule in the plan: all characters, logos and art are ORIGINAL. The second hero is an original character in the spirit of Sonichu; Steve decides name and look; Joy must not invent or rename. Use `inspiration_check` (`kit/nrinspire.js`): ideas are borrowed freely, the look must be his own and measurably different. Keep that rule. If Steve's supplied sheets arrive, they go in the MKHR slot unchanged.
- A Sonic-style momentum/slope/spring/ring mode is NOT built ("Maker2d has Mario-style physics only").
- The plan's order: points 1-4 (readable font, outline text, two sizes, font guard test) first, then 5-6 and 12-13.

### 2.3 Step 0 audit
Build `maker2d`, boot it in DeSmuME and capture: title, editor, each world, every enemy, power-up, boss. List each sprite sheet with frame counts, sizes and palette use; flag anything under the minimums in 2.5. Record the current physics numbers next to the NSMB DS and Sonic Rush scans. Write results into the plan.

### 2.4 Art direction (new, add as plan points 25-30): cute, eye-catching, evenly Mario and Sonic
- **Shapes**: chibi heroes (about 2.5-3 heads), big expressive eyes, chunky round forms from the Mario side, quills/tails/speed accents from the Sonic side. Must read as a solid silhouette at 32 px.
- **Outline and light**: tinted dark outline (not pure black), 3-4 tone ramps per material, light from top-left everywhere.
- **Color**: Mario-leaning bold primaries plus Sonic-leaning saturated teal/cobalt/orange/chrome. Every world carries one Mario-leaning motif and one Sonic-leaning motif (for example pipes beside loops, ? blocks beside checkered ground, coins beside rings). No world may be only one franchise's look.
- **Cute**: every enemy has a face with idle/alert/hurt states, squash-and-stretch on land and stomp, blink and bored idles, pulsing collectibles.
- **Tiles and backgrounds**: the plan's autotiled 16x16 sheets (edge, corner, inner corner, slope, loop pieces, underside) and two to three parallax layers per world with animated elements.
- All original; nothing copied from Nintendo or SEGA sprites.

### 2.5 Prerendered pipeline (new)
Model in 3D, render each frame from a fixed orthographic camera, downsample, quantize to the DS palette, import to the sprite editor.
1. Models and rigs live in the repo (for example `ds/assets_src/somari/`). Heroes, enemy families, bosses, props.
2. Render at 4x size with 3-point toon lighting and an outline pass. Prefer a renderer bundled in the studio (offline, headless, for example three.js) so users and Joy can re-render without Blender. If Blender is used to author, the kit still needs a documented script that regenerates the final PNG sheets.
3. Downsample (area/Lanczos), quantize to 15-bit DS colors with a 16-color (4bpp) palette per sprite where possible, 256 only for bosses. Clean orphan pixels and broken outlines. No dithering noise on outlines.
4. Respect DS limits: 256x192 per screen, 128 sprites per engine, sprites up to 64x64, 4bpp = 16 palettes of 16. Validate with `NRPlatform.ds.validate`.
5. Output sheets go through the plan's point 11 PNG-to-tile tool, so every frame stays editable in the studio.
6. Quality gate: an auto-generated contact sheet of every animation plus a frame-count report. A character that misses the minimums does not ship.

Minimum frames (hero): idle with blink (6+), bored idle (8+), walk 8, run 8, skid 3, jump rise 2, apex 1, fall 2, land squash 3, duck 2, spin/roll 6, spin-dash charge 4, hurt 3, death 4+, goal pose 6+, grow/shrink 6, swim 6. Enemies: walk 4-6, alert 2, squash/defeat 3-4, special 4+. Bosses: idle, three attacks with telegraphs, hurt, defeat.

### 2.6 Sprite movement (new, add to plan)
- Sub-pixel fixed point position and velocity. Separate ground/air/skid accel, walk-to-run ramp, variable jump (jump cut), coyote time and jump buffer (start near 6 frames, expose as editable), stomp bounce, head bump.
- Sonic layer: slope momentum, roll, loops above a speed threshold, springs, rings, speed-based camera look-ahead.
- Animation driven by state and speed: run cadence scales with velocity, lean on slopes, squash and stretch, speed lines or afterimage at top speed.
- Movement tuner panel in the studio with presets "Mario feel", "Sonic feel", "Somari blend". Joy can read and set them.
- Second hero's move set is decided with Steve, not invented.
- Move rendering to hardware layers (plan point 6: BG0 HUD, BG1 level, BG2-3 parallax, OAM sprites) before the prerendered sheets go in; the framebuffer path will not carry this art.

### 2.7 Acceptance
Contact sheets and screenshots of every world and sprite in `shots/`; three tuner presets that measurably differ; a scripted run (`makerbot.py`) that builds a level, saves slots, test-plays and unlocks the second hero; Fix register entries; plan statuses updated. RG DS Plus check stays "pending" until Steve says otherwise.

## 3. TONY SOPRANO PRO SKATER (DS and N64)

### 3.1 Benchmarks
Tony Hawk's American Sk8land (DS; Steve's uploaded ROM and Sk8land handoff, camera per state is already in), THPS2/3 on N64. Scan numbers with the Research Lab into the ROM catalog.

### 3.2 What the repo already has (`01_TONY_SOPRANO_PRO_SKATER.md` plus 12-13 Dec commits)
Vert engine with quarter-pipe transition, coping rail and lip tricks, 6 grabs, big flip set, revert, wall ride/plant, combo rules, special meter, American Sk8land buttons (B crouch/ollie, Y flip, A grab, X grind), per-state camera, THPS spin/landing/ramp rules. N64 has partial parity.

### 3.3 Steve's current complaints (12 Dec): vert physics, dead X/Y trick set, no in-air vert tricks, no coping grind, poses that do not look like the move (a Method looked like sitting on a toilet)
Work to do, in this order:
1. **Phantom X bug (VERIFY, high value).** README notes for Jabroni Hawk found that libnds's key word reports X, Y and touch as held with nothing pressed (measured `0x5c00`); the fix was to read the ten ARM9 buttons directly and X/Y from the ARM7 mailbox. The notes say the Tony Soprano DS input layer has the same phantom X and the fix "could not be proven yet, so it was left exactly as it was". Steve says X/Y tricks feel dead and the coping grind does not work: prove or disprove this as the cause (log key words per frame in DeSmuME), then port and prove the mailbox fix in `engine/skate3d`.
2. **Trick table on X and Y.** Write the real input table (flip family, grab family, direction variants, specials) in the plan and the studio Tricks tab. Targets for "done": at least 14 flips, 13 grabs (Jabroni Hawk already has 13), 8 grinds, 6 specials, manuals, reverts, vert combos (McTwist, 540, 720). Triggerable list verified by an automated drive.
3. **Vert**: use the Sk8land scan to set gravity, lip launch and hang time. Test: air height rises monotonically with entry speed; landing alignment tolerance matches the scan. Spine transfer, fakie/switch and caveman/boneless are listed as not done in the plan.
4. **Coping grind**: X at the lip must lock onto the coping, run along it, balance meter, exit by ollie; trick-to-grind landings must carry the combo. Jabroni Hawk already did this in `house.c`: reuse that logic rather than reinventing.
5. **Pose authoring**: each trick gets keyframes (crouch, rotation arc, hold, absorb). Write a pose sheet per grab (hand positions, board tilt, knee bend, body arch, head). Capture side and front reference stills from Sk8land on Steve's PC for internal comparison only. Generate a pose review contact sheet per trick in `shots/skate_poses/`. A trick that does not look like itself does not ship. The Method must show an arched back and the board pulled up behind the rider.
6. **N64 gaps from the plan**: footer still says "UNOFFICIAL FAN PARODY - NOT HBO" (must read NOTAREAL GAME STUDIO 2026), on-screen HUD hints, missing revert-to-career parity items, blocky skater, ParaLLEl visual quality compared with real N64 games he has shown.

### 3.4 Acceptance
Table of reference versus engine numbers committed; headless tests (monotonic vert height, coping catch window, every listed trick triggerable); pose sheets; screenshots; Fix entries; honest "not on hardware" note.

## 4. JABRONI HAWK

What the repo shows: JABRONI HAWK is Joe's skate game inside ICW. In code it is `ds/icw_source/source/house.c` ("JABRONI HAWK GO SKATER PRO", Joe's floor, plus THE WAREHOUSE level). It is the ninth game on the NOTAREAL POCKET handheld, bought for $60 in the ICW town. It has its own physics separate from `engine/skate3d` (README: a "floor-game minigame" plus the skate3d engine both exist in the ICW build).
Steve calls it "Jabroni Hawk Underground Pro". The repo's on-screen title is "JABRONI HAWK GO SKATER PRO". Do not rename either; ask Steve which title is the real one.

Tasks:
1. Create `ds/docs/plans/12_JABRONI_HAWK.md` with the same structure as plan 01 (what was asked, what exists, defects, polish plan, acceptance). Use the facts above plus the Step 0 audit below.
2. **Step 0 audit**: boot ICW, buy/unlock the handheld in a test build, run both levels, record physics numbers (gravity, lip launch, grind snap, balance) next to Sk8land and next to `engine/skate3d`. Decide with data whether Jabroni Hawk should call the shared skate engine instead of its own `house.c` code, so one fix lands in both. Fixes already proven in `house.c` (grabs held, 540 spin rate, lip stall rules, pen/key mailbox, drop-in) should be ported back to `skate3d` where they apply.
3. Close the same gaps as section 3.3: trick table, vert air tricks, coping grind, pose authoring and review sheets. Its X/Y fixes are already in; check whether they feel right to Steve and fix poses.
4. "Underground"-style features (missions, on-foot movement, create-a-skater) are not asked for anywhere in the repo. Do not start them; ask Steve whether he wants them.

## 5. ICW (DS)

State in the repo: the plan (`04_ICW_DS.md`) says ICW stays off the kit repo, but the repo now contains `ds/icw_source/` (`house.c`, `world.c` and more) and `downloads/ROMs_*/roms/NDS/ICW Indie Promotion.nds`. Steve's saved preference is that ICW and all game source belong in the repo. Update the plan to match, confirm the repo location with Steve (he earlier chose a new private repo for ICW), and make sure nothing is pushed publicly that he wants private.

### 5.1 Benchmarks
WWE SmackDown vs. Raw (DS) and TNA iMPACT! (DS) for structure and size; WrestleMania 2000 and WWF No Mercy (AKI) for grapple timing and weight. `kit/nrmotion.js` already holds SvR motion data.

### 5.2 Existing state (from plan 04)
Kit engine `engine/wrestling` with 3D ring, referee, pins, ropes, finishers, five match types, damage bars, art pack import (12 portraits and face skins from Steve's doc, loaded), motion layer, intro sequence, cabinets (Viper Bros 8 levels, racer, Hounds), Season 1 story, town with shops, handheld.

### 5.3 Gaps (plan 04 section 3-4, plus benchmarks)
1. On-screen move hints and the bottom-line control text: move to a pause page.
2. Faces: realistic and detailed. The plan notes faces are too small to judge on the ring camera and the 2D faces may not match the head UV map. Build a higher-detail head mesh plus 64x64 face skins from photos via the face wrap maker; body proportions per character from the character notes; clothing images. Check against `rebecca.jpg`, `squid.jpg`, `thief.jpg`, `michelle.jpg`, `drvane.jfif`.
3. Move set is fixed in the kit engine: make the move table data-driven and add a Wrestling tab editor. Target about 20 grapples, 6-8 strikes, running and top-rope moves per wrestler, strong/weak grapples, reversals with a visible timing window.
4. Presentation: entrances with each wrestler's theme, managers at ringside, crowd, commentary text bar, finisher replays.
5. Career "Indie Promotion": weekly shows, rivalries tying in the other games, belts, unlocks, saves.
6. Each move gets a pose sequence that looks like the move (same rule as skate poses). The ICW fixes already added pose sequences: audit them with review sheets.
7. Roster is Steve's characters only. Never invent wrestlers.
8. Skate game in ICW follows section 4.

### 5.4 Acceptance
Headless match per type, art pack applied, a career week played, review sheets, screenshots, Fix entries, honest "not on hardware" note.

## 6. Shared studio work
1. Prerender tool in the Graphics tab (offline), with palette quantizer, DS limits report and contact sheets; Joy tool wrapper.
2. Pose/animation review sheet generator for any animated character (skate, wrestling, Somari).
3. Movement tuner panels (platformer, skate, wrestling) with presets and Joy access.
4. ROM catalog entries for every scanned number (NSMB DS, Sonic Rush, Somari, American Sk8land, a SvR or TNA DS title).
5. Fix register entries for every audit finding, with a test or screenshot.
6. Update `ds/STATUS_AND_REMAINING.md` and `docs/TASKBOARD.md` with what was built, how it was tested and what was not.

## 7. Order of work
1. Step 0 audits for all four games in one batch (record findings).
2. Phantom-X check and fix in `skate3d`; trick table; vert and coping; pose authoring.
3. Jabroni Hawk plan file and shared-engine decision.
4. Somari Maker: plan points 1-4, hardware layers, then art pipeline, movement, maker features.
5. ICW: pause-page hints, faces, move table, presentation, career.
6. Full click-through of every affected game type and console, then push.

## 8. Definition of done
Boots from NOTAREAL logo to credits, no placeholder art, every acceptance item proven in the repo, Fix register updated, Joy can use each new tool, unverified items (RG DS Plus, audio by ear) listed as unverified.

## 9. Fix entry template
```
ID / game / engine:
Symptom:
Cause:
Fix (files):
Test that proves it:
Screenshots / numbers:
```

## 10. Freebuff reply: what section 3.3 item 1 came to (13 Dec 2026)

Claude marked the phantom X as VERIFY and guessed it was why X/Y tricks feel dead in Tony Soprano DS. It is not. The
engine already carries the fix, and the pad was photographed on 13 Dec with the engine's own INPUT TEST screen
(`shots/tony_input_test_*.png`, run through `ds/tools/skatebot.py`, ROM `ds/engine/skate3d/nr_skate3d.nds`, md5
`07b2f8da47fa1479c5dc17c18591d3ad`):

| Nothing held | X held | Y held |
|---|---|---|
| ARM7 WORD `0000`, LIBNDS HELD `5C00`, GAME HELD `0000` | ARM7 WORD `0400`, GAME HELD `0400` | ARM7 WORD `0800`, GAME HELD `0800` |

* libnds does still report `5C00` (X, Y and touch) with nothing pressed, exactly as the Jabroni Hawk notes say.
* `ds/engine/skate3d/source/ui.c` `keys_held()` takes only the ten ARM9 buttons from libnds and takes X and Y from the
  mailbox (`MAILBOX->keyxy`), so the game's own word is `0000` when nothing is down, and `0400` / `0800` when X / Y is
  pressed. The keys light up green on the test screen when pressed.
* So the input half of "X and Y tricks feel dead" is closed: on the DS engine the buttons arrive. What is left of that
  complaint is the trick table and the hand-off of those keys in `skate3d.c` (what X and Y do in each state), not the pad.

Open items from this handoff that are still unchecked, kept here so they are not lost: the coping grind in
`skate3d` (`cope_catch` exists and needs a real vert test), the pose sheets, the Jabroni Hawk plan file and the shared
engine decision, Somari Maker steps, the ICW gaps.
