# Tony Soprano Pro Skater - Glorified Crew: polish plan

Sources distilled: owner's stated wishes (30 Nov, 2 Dec 2026), `docs/TONY_SOPRANO_SKATER_FIXES.md` (full log),
`docs/SKATE_UPDATE.md`, `docs/THPS_STUDY.md`, `docs/ICW_FIXES.md`, `AUDIT_CHECKLIST.md`, `kit/nrknowledge.js`
(`skate-big-levels`, `skate-arena-clamp-vert-n64`, `ds-3d-*`, `ds-midi-*`, `ds-music-drowned-by-sfx`, `ds-stuck-on-solids`,
`ds-fatinit-freezes-input`, `ds-greyscale-flashback`, `ds-harness-keys-held`), headless runs on 2026-12-07.

## 1. What the owner asked for (every detail)
- A Tony Hawk clone built on a Sopranos meme. **Only for him**, for a social-media video of himself playing it; it must
  **look like a real game** (that is the video's appeal). Only he will have it.
- Title: **TONY SOPRANO PRO SKATER**, subtitle **GLORIFIED CREW**. Title footer reads **NOTAREAL GAME STUDIO 2026**, not a
  fan-parody label; his own logo art on the title screen.
- Tony Hawk moveset. Skate movement data (ramps, grinds, tricks) from the **DS Tony Hawk games** (not GBC/GBA); feel
  reference **Tony Hawk's American Sk8land (DS)**: wide streets, buildings well back, ramps/rails far apart with real
  run-ups, skater large on screen (camera ~4.8 m back, 2.7 m up).
- Music: Sopranos theme MIDI on intro and press-start; Goldfinger "Superman" MIDI on the menu; Dre and Primus during
  levels (now a 7-song set: `intro_sopranos_theme`, `menu_goldfinger_superman`, `level1_dre_whats_the_difference`,
  `level2_primus_jerry`, `level3_creed_one_last_breath`, `level4_nickelback_rockstar`, `level5_drake_knife_talk`; level n
  plays its own song, wrapping). MIDIs are copyrighted, live in git-ignored `ds/examples/tony_music/`, never committed.
- Intro storyboard: Tony grinds the rim of the Soprano pool while ducks fly off; cut to him crashing through the Bada Bing
  doors and kickflipping onto the stage with two women dancing; title = Tony eating a sandwich in front of Satriale's pork
  store with his board against the building.
- Four levels that look like the show; functionally and graphically improved skate engines (compared against the
  ICW-based skate engine). Both consoles (DS and N64).

## 2. What exists now
### DS (`engine/skate3d/source/skate3d.c`, `wrestler.c`, `icw.h`, `theme.c`; ROM `artifacts/tony_soprano_pro_skater/glorified_crew.nds`)
- Boot: NOTAREAL logo → intro (pool rim grind, ducks by distance; club doors as two rotating leaves + splinters, kickflip arc
  `sy = 0.5f + 1.35 sin(pi f)` onto the 0.5 m stage lip; title scene with sandwich in raised arm, board on its nose rotated 75°)
  → PRESS START over the sandwich scene → menu.
- Menu: START GAME / LEVEL / SKATER / FREE SKATE / STATS + RECORDS / CREDITS. Waterfront/Bada Bing menu backdrop, owner's logo
  art, footer NOTAREAL GAME STUDIO 2026. Skaters: Tony, Junior, Paulie, Chris, Vito (`set_sk_look`), user-supplied cartoon
  face art as head textures.
- Campaign (SKLV, 5 records: title[24], seconds, goal, 224-byte park blob): North Caldwell (qh 2.2), Satriale's (qh 2.2),
  Bada Bing (qh 3.0), Waste Management (qh 2.2), The Mall (qh 0, DS only, `NR.SKATE_MALL`). Arena 76 x 68 m (ax 38, az 34;
  SKPK bytes 222/223 in 0.5 m units). Ramps per level (from Follow-up 7): NC `(0,-10) h1.6 spine, (-18,0) h1.3 kicker,
  (20,2) h2.0 spine, (0,12) h2.8 spine`; Satriale's `(0,-6) h1.5, (-16,6) h1.2 kicker, (18,0) h2.0, (8,12) h2.8`; Bada Bing
  `(0,0) h1.6 kicker, (-20,4) h1.6, (22,-4) h1.8, (0,-12) h2.8`; Waste Mgmt `(0,-5) h1.7, (-22,-2) h1.4 kicker, (24,-4) h2.2,
  (-6,12) h2.8`; Mall `(12.5,-1) h0.7`. Landmark buildings as backdrops at the far wall (ahead 57-64 m, width 22, height 9-12),
  solid. Level dressing per level (`level_dress`: Soprano hedge/trees/pool; Satriale's brick row; Bada Bing dark brick +
  neon; Barone yard + truck), facade signs (`txt_lm`).
- Extras (`xtras_setup`): XBox decks/blocks, XWedge kickers/escalators, XGap pits: DRIVEWAY GAP 600, DELI ALLEY GAP 700,
  STAGE DOOR GAP 800, TRUCK YARD GAP 800, VERT GAP 2000 (Bada Bing, Waste Mgmt), FOUNTAIN JUMP 1500; falling short bails
  ("FELL IN THE GAP!"). Mall: two storeys (deck height 3.2), pillars, fountain with live spray, up/down escalators, shop fronts.
- Bada Bing: bikini dancers at the door, three girls walking in/out; touching one bails ("WATCH THE LADIES!").
- Vert (engine C): quarter circle transition 16 slices `y = qh(1-cos(t pi/2))`, coping rail kind 2 at qh+0.05, transition
  gravity (climb sheds speed, down gains, crouch pumps), lip launch `vy = 0.075 + spd*0.9` cap 0.2, vert gravity 0.0075
  (0.0045 near apex), apex turn, `vz_air` drift back onto the wall, flat rollable deck, VERT AIR (>22 frames) / BIG AIR (>44).
  2026-12-07 fixes: z clamp `AZ-1.2` (was literal ±15 m, which walled off the expanded areas and every vert lip); drop-in at
  `AZ-2.3` (was 13.9); vert flag clears below `AZ-4.2` (was 12). Verified headless on Bada Bing: reached z −31, launched 3.6 m,
  KICKFLIP + INDY + KICKFLIP in one air (307 x 3).
- Moveset: ollie, nollie, kickflip, heelflip, impossible, pop shove-it, varial heelflip, hardflip, treflip, 360 shove-it,
  double kickflip, grabs (6, incl. vert grab), grinds/slides, manual/nose manual (forgiving balance), manual ollie, revert (R
  within 22 frames of a vert/wall landing, +150), wallie (+120), wall ride (X at side wall, +250), wall plant (A, +150), lip
  tricks AXLE STALL / ROCK TO FAKIE / DISASTER, handplant (Y during stall, +300), drop in, JABRONI DRIVER special. Spins counted
  per 180 on landing; delayed combo bank (`bank_t`).
- Collectables: S-K-A-T-E-R-S letters (+250, all 7 +5000), up to 18 gabagool slices (+150, all +3000), 3 goals per level.
- Bottom screen: overhead map (letters yellow, gabagool pink, red cross + heading dot), TRICKS list (pauses), LEVEL SELECT
  (two taps).
- Career: best score per level, goals ever, clean levels; one stat point per first-time goal and per clean level → SPEED / AIR
  / BALANCE / SPIN (0-5). Free skate: no timer, keeps nothing. Progress is saved: the cart's save chip first (EEPROM/FLASH,
  read back after every write), the SD card file `<rom>.sav` only when there is no chip and with `dldiSetMode(DLDI_MODE_ARM9)`
  so the driver never waits on the kit's own ARM7. RAM-only when neither answers (the stats page says so).
- Ending (levels 1-4 each with all letters + all gabagool at the end of a run): street, car, slow-motion bullet through the
  juice carton, shoulder hit, black-and-white flashback (`g_bw`), 3 s black, THE END, back to menu. Plays once.
- Audio: `nrmidi.js` MIDI→MUSC (drums→kick/snare/hat/clap; bass/pad/lead; 60 Hz clock; ≤13,000 B and ≤180 s per song);
  music louder, effects at 40%, one-shot cut-off timers (ringing fixed), 60 Hz timer-based song clock. Dre/Goldfinger MIDIs
  are sparse and will sound thin.
- Polygon budget 2048 polys / 6144 verts; world scale SC 0.2 → nothing beyond ±39.5 m (DS 4.12 fixed vertices).

### N64 (`engine/skate64/source/skate64.c`, `n64/hal_n64.c`; ROM `glorified_crew.z64`)
- 4 levels (no Mall). Title: TONY SOPRANO / PRO SKATER / GLORIFIED CREW, START GAME / LEVEL / CREDITS; footer still
  **"UNOFFICIAL FAN PARODY - NOT HBO"**, credits still "AN UNOFFICIAL FAN PARODY / NOT AFFILIATED WITH HBO".
- HUD prints control hints ("HOLD A, RELEASE", "B IN THE AIR").
- Moveset: ollie, kickflip/heelflip/impossible/pop shove-it, INDY grab, grind (5 types), manual, spins, letters, JABRONI DRIVER.
- 2026-12-07: real vert ported (lip launch, hang, apex turn, drop back, VERT AIR/BIG AIR); verified headless on Bada Bing:
  rose ~5 m, kickflip, landed for points (250 → 630). Camera hugs the wall during the air. Template now refreshed.

## 3. Defects and gaps (all known)
1. N64 footer/credits say "UNOFFICIAL FAN PARODY - NOT HBO" against the owner's footer request (DS credits also keep the
   parody lines: decide with the owner whether credits keep them; footer must not).
2. N64 HUD control hints (owner dislikes on-screen hints).
3. N64 lacks: revert, wall ride/plant, wallie, lip stalls/handplant, coping grind from the lip, nollie, flip variants, grab set,
   gabagool, goals parity, skater select (Tony only), career/stats, free skate, Mall, intro/storyboard, ending, music set
   (check what N64 audio plays), bottom-screen equivalents (pause-menu map/trick list).
4. N64 camera in vert (inside/against the wall); N64 skater is a blocky figure.
5. DS save works only where a medium answers: the freeze was the DLDI driver handed to the kit's ARM7, now forced to the ARM9;
   a save was not seen on hardware yet, only that neither attempt hangs in DeSmuME.
6. Unverified everywhere: real hardware (DraStic, ParaLLEl), audio by ear, levels 2-4 dressing/tints in-game, stair blocks,
   revert/grab-hold in vert, Bowl layout, spine transfer and fakie/switch not done.
7. Goals come from the base park for custom parks (`ds_skate3d` starter limitation).
8. Studio Sk3 engine (`kit/nrarcade.js`) is a separate HTML engine; parity with the ROM is by hand.

## 4. Polish plan
### Phase A - presentation the video will show (DS first, then N64)
- N64: footer NOTAREAL GAME STUDIO 2026 + owner logo art on title; remove HUD hints and put controls in a pause-menu page.
- Camera: American Sk8land framing on both consoles; vert camera pulls back and up (N64: keep camera out of the wall by
  clamping its z to `AZ-2.6` and raising it while the skater is above the lip).
- Skater model: smoother tapered limbs (use `tprism`/`tbox` approach from Bmac), real head textures on N64 too, board with
  trucks/wheels, shadow.
- Trick presentation: trick name + points popup in the THPS style, combo multiplier meter, special meter that glows full,
  landing grades (PERFECT / SLOPPY), bail ragdoll and board tumble.
- Level art: textures for ground (asphalt cracks, driveway, deli tiles, club carpet/stage, junkyard dirt), per-level skybox,
  more show-accurate props (Satriale's awning + pig sign, Bada Bing neon + pole, Soprano house pool/ducks in level 1, Barone
  trucks/dumpsters), lamp glow at Bada Bing.
- Readable HUD font on both consoles.
### Phase B - feel (from the DS Tony Hawk data)
- Tune with the ROM library: speed cap, pop, gravity, spin rates, landing window vs THPS/American Sk8land frame data.
- Add spine transfer, fakie/switch stance, caveman, boneless, stall grinds on ledges, grind balance meter, manual meter.
- Make every area reachable test: an automated headless drive per level to each corner, each letter and each gabagool on the
  shipped ROM (fail on any unreachable target).
### Phase C - N64 parity
- Port DS moves/collectables/goals/career/free skate/skater select/intro/ending (shared data from SKLV/SKCH), Mall as level 5
  if the poly budget allows, MIDI music via the CPU mixer (no RSP, see index conflict).
### Phase D - progression and saves
- DS: **done for the skate game** - the freeze was DLDI autodetect running the driver on the kit's ARM7; the career now lives on
  the cart's save chip (FAT only as a fallback, ARM9 mode). Give the same two-medium path to the other engines that save
  (Somari Maker, Moonlight Holler, Cosmos Keeper, world3d, maker2d). N64: EEPROM 4k career, already in place.
  Test: save, power-cycle, Continue; on the handheld, check that the stats page says `(SAVED)`.
### Phase E - kit (no-code test)
- Studio tab edits every level (pieces, gaps, goals per level, letters, gabagool), skaters (look + face image), trick list
  points, music assignment per level, story/ending text; goals of a custom park become its own (not the base park's).
### Acceptance (per phase, on the artifact ROMs)
Headless screenshots of: title footer, a vert air with trick text, each level's four corners reached, a full combo with
revert into manual, ending trigger; N64 the same; then the owner's RG DS Plus check.

## Status 2026-12-07 (Tony Hawk rules pass, both consoles)
Owner asked: make everything function like a Tony Hawk game. Checked the trick, combo and run rules in `engine/skate3d` (DS) and `engine/skate64` (N64) against THPS and changed:
- **Combos link through landings (N64 was banking on every landing, grind exit and manual exit).** Both now keep the combo alive for a short window after a landing (14 frames) so a manual or revert carries it on; a plain landing followed by an ollie or flip banks the old combo first (THPS). Out of a manual or a revert the ollie carries on. The DS window was 55 frames (too lenient; any ollie could chain) and is now the same rule.
- **Repeats decay**: the same trick again in one combo scores 100%, 75%, 50%, then 25%.
- **Special meter** fills as tricks are done (was: on bank), drains slowly when idle, empties on a bail (was: kept two thirds), and a full meter raises top speed 12%. Specials now exist in all three places: air (JABRONI DRIVER, unchanged), grind (DARKSLIDE: grab held as you lock onto a rail) and manual (CASPER: grab held as you start a manual). DARKSLIDE and CASPER are real skate trick names, chosen because no special names were given; rename if wanted.
- **Time up waits for the landing**: the run ends once the combo in progress lands or bails (DS caps this at 10 s), instead of cutting off mid-air.
- **DS START paused nothing, it ended the run.** START now pauses (START resumes, SELECT ends the run). Checked in DeSmuME: paused, B ignored, START resumed the same run and scoring went on.
- **N64 parity**: revert (L or R after a vert landing), lip tricks on the coping (Z at the lip: axle stall, UP rock to fakie, DOWN disaster; B handplant; A drops in), wall ride (Z into a side wall in the air) and wall plant (A), wallie, nollie, flip set (kickflip, heelflip, impossible, treflip, varial heelflip, hardflip, double kickflip, 360 shove-it), six grabs picked by the stick, landing before the flip comes round bails, and a fakie landing keeps the travel heading (the air heading used to drift twice the spin rate).
- **N64 buttons now match the pause page** (they did not: C-down was the grab, L was the manual, C-up did nothing). Now C-up grab, C-down manual, Z grind, L/R revert, stick-down brake.
Tests: `tests/skate64_rules.c` + `tests/test_skate_thps.js` drive the real N64 `step()` on the PC (24 checks, in CI); `tests/test_rom_markers.js` checks the new strings in both engine ROMs and both Glorified Crew ROMs. ROMs rebuilt (`engine/skate3d`, `engine/skate64`, `node tools/build_soprano.js`). Emulator: N64 nollie scored and banked after the window, pause page fits the screen; DS pause/resume and scoring checked.
Not done / not verified: spine transfer, fakie/switch stance scoring, caveman/boneless, acid drops, a DS host test of the same rules (the DS code was changed the same way but only checked by emulator screenshots), the studio's HTML skate engine (`kit/nrarcade.js` NRSkate, still the old rules), real hardware, audio by ear.

## Status 2026-12-20 (bass-only track removed, WP-7.159)
Owner asked for the drums-only / bass-only track that had come back to be taken out. Song 9 of the ten-song MUSC restored on
11 December was a single bass line: Primus "My Name Is Mud", 572 bass events and no drums, hat, clap, lead or pad, added on
7 December in place of the mistaken second Jerry. `tools/tony_soundtrack.musc` now holds nine full songs (intro, menu and
seven level songs; 38,532 B, md5 `7859ec8a62a2b479975e7246988f7a30`); `kit/nrmidi.js` `stripBare` drops any one-instrument,
drums-only or no-drums-melody song from the base soundtrack, the four extra MIDIs and a `--music` folder. The rebuilt DS
ROM has 13 MUSC songs (45,440 B), none bare; DS ROM 947,588 B md5 `ad9790c9d04264a5b2ecf104abf2f6de`, data 62,352/65,536;
N64 unchanged (2,101,248 B md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`). Not heard by ear.

## Status 2026-12-07 (soundtrack)
Owner added three MIDIs: Rage Against the Machine "Guerilla Radio" (level6), Anthrax "Bring the Noise" (level7) and Primus "My Name Is Mud" (level8; the owner first uploaded a second Jerry by mistake and replaced it). The Mud MIDI is a single fretless-bass track, so it plays as a bass line. Songs live in `examples/tony_music/` (git-ignored). The DS soundtrack is now ten songs in the 64 KB block: `NRMidi.fitBudgets` keeps short songs whole and shares the rest between the long ones (each long song keeps 150 s, hi-hat/pad parts thinned). With seven level songs and five levels, two would never play, so the DS game now plays the level songs as a THPS-style soundtrack (`mus_playlist` in theme.c): each run starts on the next song and a song that ends hands over to the next instead of looping. Checked in DeSmuME by reading `mus_song`: the run started song 2, which ended and handed over to song 3. Not heard by ear (the music is the DS MIDI synth, not the records). N64 has no music section, so these are DS only.

## Status 2026-12-07 (owner device report fixes, DS)
Owner on the RG DS Plus: B should crouch and pick up speed; it froze on vert grinds and bounced away from the ramp on tricks; objects, walls and floor tiles disappeared; skated through bushes and flower pots; landmarks should be visible on every map.
- Buttons are now the American Sk8land layout: B hold = crouch (tuck: +15% top speed on flat, pumps on ramps), release = ollie; Y flip, A grab, X grind / wall ride, R revert, B into a wall in the air = wall plant; manual = UP then DOWN (nose: DOWN then UP), L + UP/DOWN still works; a manual lasts until you ollie out or lose balance. Specials: grab held + flip / + grind / + manual.
- Vert: the landmark's solid box sat on top of the quarter pipe in three of four levels (data put it 57 m ahead). It now stands behind the far wall, rises over it and stays in view. RAM probe: vert air 2.6 m over the lip, turn at apex, land back in. X alone at the coping grinds along it; UP+X is a lip trick with a calm balance; off the coping drops back into the ramp. Running into walls bonks instead of bailing.
- Vanishing geometry: the DS draws 6144 vertices a frame; North Caldwell's level list alone was 5462 vertices. Now 3256 (strips for ramps, big tiled floor quads, single-face paint lines, flat murals, fewer posts); Satriale's 3460. Near plane 0.05 -> 0.25 (floor markings flickered).
- Solid props: lamp posts, planters/flower beds, benches, trees, hydrant, crates, velvet-rope posts, Barone dumpsters and truck.
Not verified: real hardware (DraStic), levels 2-4 vertex counts beyond Satriale's, the Mall level has no show landmark (it is indoors), feel by hand.

## 13 December 2026: the handoff's section 3.3, checked against the ROM

Claude's handoff (`ds/docs/handoffs/HANDOFF_SOMARI_SKATE_ICW.md`) marked the phantom X as "VERIFY" and guessed it was why
X and Y tricks feel dead here. **Item 1 is closed: the pad is fine and the mailbox fix is already in this engine.**

`ds/engine/skate3d/source/ui.c` takes only the ten ARM9 buttons from libnds and takes X and Y from the ARM7 mailbox
(`keys_held()`), and it carries an INPUT TEST screen (pause menu, L+R) that prints the raw ARM7 word, the libnds word and
the word the game uses. Photographed in DeSmuME with `ds/tools/skatebot.py` (`shots/tony_input_test_none.png`,
`shots/tony_input_test_x.png`, `shots/tony_input_test_y.png`):

| Input | ARM7 WORD | LIBNDS HELD | GAME HELD |
|---|---|---|---|
| nothing held | `0000` | `5C00` | `0000` |
| X held | `0400` | `5C00` | `0400` |
| Y held | `0800` | `5C00` | `0800` |

So libnds really does report X, Y and touch with nothing pressed, and the game word does not. What is left of "X and Y
tricks feel dead" is what `skate3d.c` does with those keys in each state, not the pad. No code change needed for item 1.

Also done since the handoff was written (commit `72a38ac`): the THPS spin, landing and ramp rules in both skaters - a spin
never bails, it is named with the flip or grab and pays the 1.5x/2x/3x/5x/9x multiplier, the spin builds to 20 degrees a
frame, and a ramp keeps the run-up. See `icw_fixes.md` section 19 and `docs/THPS_REFERENCE.md` section 10.

Still open from section 3.3: item 2 (the full trick table on X and Y and a drive that proves every trick), item 3 (the
Sk8land-referenced vert numbers), item 4 (the coping grind needs a real vert test), item 5 (pose sheets per trick),
item 6 (the N64 footer and HUD hints). Not tested: RG DS Plus / DraStic, audio by ear.

## Status 2026-12-20 (movement improvements WP-7.160)
Owner asked to skip suggestions 1-2 (touch specials, coach cards) and execute suggestions 3-14 from
`docs/TONY_SOPRANO_MOVEMENT_REVIEW.md`. Done in the DS engine and kit/editor: UP push, crouch charge ollie, air
attitude and R level-out, double-tap 180, lip release on all ramps, camera rules, spine/hip transfers, switch stance
with SWITCH ninth stat and save v3 (V2/V1/old converters), bail chain, manual/rail/revert tuning, SKCF movement fields
with editor rows. N64 source has the same movement rules and passes the PC rule harness; no libdragon toolchain here,
so the N64 engine binary/template was not rebuilt (shipped N64 ROM = new data block, old engine binary). DS ROM
950,660 B md5 `7e064987e45c7aaf37075853a6eb5b93`; checked in headless DeSmuME and host tests. NOT VERIFIED: real
hardware, sound, feel by hand, save v3 on cartridge; N64 107-name book/eight stats/landing clips not ported.
