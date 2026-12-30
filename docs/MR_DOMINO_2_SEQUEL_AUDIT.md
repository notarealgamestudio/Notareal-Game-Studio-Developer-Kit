# No One Can Stop Mr. Domino 2 — Sequel vs. Original Audit and "Real Sequel" List

Date: 30 December 2026. Author: Freebuff. Request from the owner: "check everything on mine against the
original both function wise gameplay and visually and come up with a list of ways to improve upon things
to make it feel more like a real sequel rather than a fan remake".

This pass re-ran both discs in pcsx_rearmed, measured frames, and read the current code and stage data
against the repo's deep dives (`MR_DOMINO_ORIGINAL_DEEP_DIVE.md`, `MR_DOMINO_FUNCTION_DEEP_DIVE.md`,
`MR_DOMINO_2_LOOK_AND_FEEL_OVERVIEW.md`, `MR_DOMINO_2_SEQUEL_PLAN.md`). Original disc material stayed in
`/tmp` scratch only.

**Short answer.** The rules and the screen flow already match the 1998 game closely, and the sequel
does have its own content (8 new stages, a 6th hero, a 3-part factory, new films, a new title). The
things that still read as "fan remake" are: (1) **no new gameplay rules** — the same generic loop for
all 8 stages, no stage has its own behaviour; (2) **stages 2-8 still look flat and procedural** next
to the original's dark, furnished rooms; (3) **placeholder content** — rival scores, trick refunds,
trick values, soundtrack mapping; plus the front-end screens that are still block-font or blocky
(NOW LOADING, stage card, hint glyphs, HUD gauge).

---

## 1. Method

- **Original**: US disc `SLUS_008.04` (`/tmp/orig4.cue`) run in pcsx_rearmed (HLE BIOS, 320x240) through
  `ds/tools/emurun.py`. Frames compared: title, menu, select character/number, NOW LOADING, stage card,
  stage 1 run, pause.
- **Ours**: shipped disc `downloads/private_real_build/mr_domino_2.cue` in the same harness. Frames
  captured: NOTAREAL, title, opening film, menu, OPTION (5 rows), SCORE RANKING, SOUND MIXING, BUTTON
  ASSIGN, MEMORY CARD, OPENING, select character/number/speed, NOW LOADING, stage card, run on every
  stage 1-8, pause, plus a 132,000-frame idle attract run (all 7 demo stages and the return to title).
- **Measured image stats** on one run frame per stage (unique colours, top-16 share, average colour).
- **Code/data read**: `src/main.c`, `src/stages.h`, `stages/stage01..08.json`, `tools/gen_stage_art.py`,
  `tools/gen_routes.py`, `tools/gen_camera.py`, `tools/render_movies.py`, `tools/make_movies.py`,
  `tools/make_music.py`, `tools/make_se.py`, `tools/make_aidom.py`, `tools/make_title.py`, `src/save.h`.
- **Not checked this pass**: sound by ear; the RG DS Plus itself; the original's results/name-entry,
  option, ranking and ending screens; a human playthrough of our stages 2-8.

---

## 2. Side by side

### 2.1 Functions and gameplay

| Area | Original (1998) | Ours now | Status |
|---|---|---|---|
| Boot, title, menu, attract | logos, memory-card notice, hero close-up, title, menu START/RESTART/OPTION, attract demo after idle | NOTAREAL splash (studio rule) -> title -> menu (+ OPENING row) -> attract demo | Match, boot notice missing |
| OPTION | ranking, sound (BGM/SE/voice), full 5-action button assign, memory card | 5 rows (adds OPENING); BUTTON ASSIGN changes only the lay button; VOICE stored only | Partial |
| Select / card / countdown | live course card, READY/GO/HURRY UP, day clock 6000/3900 | same, hint tiles, ready/go/hurry up 1000 f | Match |
| Movement | 7.5 u/f normal, 16.5 fast, 3.75 decel; UP +1, DOWN -1 per 2 f | same speeds and rule | Match |
| Dominoes | trail behind the walker along his lane | trail straight behind (`RAIL_OFF 0`) | Match (owner-confirmed) |
| Stock | 88 (stage 1), 130-150 later; running dry fails | 170-400 per stage; a full lap fits stock | **Differs – no stock pressure** |
| Trick refunds | per-switch refund values | every trick refunds 70 | **Placeholder** |
| Trick value | per-trick 100/120/150/200/250 x chain link | flat 500 x chain tricks | **Differs** |
| Domino Power Gauge | gauge that fills with the chain | none visible; chain only changes the formula | **Missing** |
| Clear bonus | 2000 - 10 x standing (text confirms bonus + penalty) | same | Own number, unverified |
| Rank wording | `YOU ARE THE BEST IN/ON THE ...`, ON only for EARTH | same, ROM table rule | Match |
| Rank thresholds | 6 x 8 ROM thresholds | per-stage numbers authored by us | Own numbers |
| Rivals / ranking | 10 ROM rival scores per stage, colour/pattern rows | same `[5000..1100]` table on stages 1-7 (`stages.h:32-40`); names are themed new words | **Placeholder – every first clear is 1st** |
| Results / name entry | PLACE, tricks, dominoes left, numbers left, rank line, final, `NAME ENTRY!`, initials | same fields and order; 43-glyph 3-slot entry | Match |
| Save | 1 block, mapped payload | 1 block `BASLUS-DOMINO2` v4, 8 stages / 6 characters | Match (own format) |
| Unlocks | Bruce only after Mr./Miss beat the game; Pierre, D-M-?0 by rank sets | Bruce after **any** character; Pierre/D-M over the 7 stages; AIDOM after both | Mostly match |
| Continues | 5; GAME OVER / pause RESTART spends one | 5; pause RESTART spends one **only if > 0, free at 0** (`main.c:3008`) | **Check / likely bug** |
| Pause, retire, game over | torn bands, dim live course, bubble words, glyph hint | rows and dialogs match; hint hidden by band; HUD still drawn behind pause | Close |
| Intruder | other unlocked heroes, reel + shove, no death | same | Match |
| Stage mechanics | each stage has its own (freezer/panels, family reactions, park levels/forks, 3-part town with tanks) | one generic rule for all 8; stage differences are data only (loop, tricks, tiles) | **Biggest gameplay gap** |
| Tiles | recover, reset, accel, decel (+ score bursts), hint | five kinds implemented; jump/drop/drain/stall/drag unused; one hint tile per stage, on a branch for stages 1-2 | Partial |
| Extras | ranking, sound mixing, memory card | + OPENING replay, AIDOM, BATTLEFIELD, no-code stage editor | Sequel additions |

### 2.2 Presentation and audio

| Area | Original (1998) | Ours now | Status |
|---|---|---|---|
| Title / menu | one picture, white logo + sticker, shaded Dom bottom left, `PRESS ANY BUTTON!!`, then menu on the same picture | one picture, live in-game hero + `PRESS ANY BUTTON!!`, menu on same picture | Match (hero overlaps the PRESS line and credit line) |
| Screen font | bubble italic outlined headings + compact small italic text + round button glyphs | sheared/scaled 5x7 block glyphs; round glyphs on buttons only | **Differs** |
| Hint line | `△ ✕ ▢ OK ◯ EXIT` at the bottom of every screen | OK and EXIT draw as solid black blobs on 6 screens; hidden by the band on PAUSE | **Bug** |
| NOW LOADING | torn band top/bottom, black panel, 3D hero + stage props on a wood disc, big green `NOW LOADING!!` | dim overlay on the live course, block text, blurb, HUD drawn on top | **Differs** |
| Stage card | live darkened course, big green/white two-line stage name, HUD | live course + yellow block `READY`; no big stage name on the card | **Differs** |
| HUD | green gem on a grey beaded day pole, one dark domino lamp per required trick, tall red digits + lowercase `points`, stock bottom right | green gem, 5 round lamps + 2 small, yellow-red bar pole, red digits + `points`, stock bottom right | Close; gauge differs, HUD shows during NOW LOADING and PAUSE |
| Run look | 739 colours in a frame, top-16 = 50%, avg (76,67,59): dark warm rooms, 9-24 textured boards, dense multi-part props near the lane | Quick Mart 70-116 colours, top-16 86-91%, avg ~(175,178,172); stages 2-7 49-113 colours; one flat slab per stage (raised ribbons on some), simple box props kept at ~470 units | **Biggest visual gap (stages 2-8)** |
| Trick pads / cutscene | painted stage-material tiles; white flash, camera cut to the prop's own animation | generic light pad + icon; camera cut, 7 stock reactions (hop/swing/slide/burst/topple/spin/rise) | Differs |
| Camera | low, close, slanted, rail anchors (8-24 per stage) | chase cam, rail on stages 3-8, closer than before | Close |
| Films | pre-rendered CGI: opening 44.5 s, 5 endings ~27 s, staff ~3 min, 9 s logo; streamed XA audio per film | real MDEC films: opening 40 s, 6 endings 18 s, staff 70 s; flat-shaded low-poly look; burned captions `HERO n OF 6` / `STAGE n`; all audio cut from one song | Differs |
| Music | Shingo Murakami, cheerful arcade tracks per stage + XA ambience | 7 owner MP3s as CD-DA, mapped by number, not by mood | Owner's choice; mapping is arbitrary |
| Sound effects | per-stage VAB/SET | original STAGE04 SE bank (27 sequences, 29 samples) | Match, one bank for all |

### 2.3 Content and identity

- **Genuinely new (sequel content):** 8 new stages with own names, blurbs, trick names, rival words,
  ranks (QUICK MART, TOY STORE, DINER KITCHEN, VIDEO ARCADE, BEACH BOARDWALK, TRAIN STATION, DOMINO
  FACTORY in 3 parts, hidden BATTLEFIELD); 6th hero AIDOM (own mesh, sheet, clips, stats, select entry,
  ending); `BACK FROM THE BONEYARD` branding; 6 per-hero endings; title live hero; attract demo
  rotation; route variety pass (chicanes, ramps, second branches, camera rail); no-code stage editor.
- **Reused original content:** 5 hero meshes and DMN animations, `char_tex`, tile sprites/CLUT rows,
  SE bank, all front-end/results/rank wording, unlock rules, title layout, HUD ideas.
- **Placeholder / filler:** rival scores (same on 1-7), rival names for stages 2-8, all refunds 70,
  flat 500 trick value, clear bonus, character speed/breath traits, one of 7 canned reactions for all
  74 tricks, music mapping, `SOUND MIXING` voice bar, ranking strip (4 fixed diamonds).

---

## 3. Problems found in this pass (bugs and placeholders)

1. **FIXED in this build — title broken after an attract demo and after a run returns to the title.**
   The title picture only reloaded when `title_bg_on` differed from the screen id, and nothing reset
   `title_bg_on` during the 3D path. After a demo ended (or pause RETIRE / GAME OVER NO), the title
   came back with the old gameplay frame plus the title hero and `PRESS ANY BUTTON!!` drawn on it, no
   board, for the full 600-frame idle. Seen in the idle attract run at frames 17000-18000, 109000-110000
   and 129000-131000. Fix: `title_bg_on = 0;` at the top of the 3D path (`src/main.c`). Seen after the
   fix: demo at frame 15000, correct title again at 16500-17500.
2. **Hint line blobs.** `glyph_hint()` draws `OK` and `EXIT` as solid black bars on OPTION, SCORE
   RANKING, SOUND MIXING, BUTTON ASSIGN, MEMORY CARD, SELECT NUMBER and SELECT SPEED.
3. **PAUSE hint line** sits under the bottom torn band, so it cannot be read.
4. **HUD during NOW LOADING and PAUSE**: the original hides the in-play HUD on both; ours draws the
   gauge, lamps, score and stock on top (seen on the NOW LOADING frame and the pause frame).
5. **Rival score table identical for stages 1-7** (`[5000,4200,3600,3000,2600,2200,1800,1500,1300,1100]`).
6. **Every one of the 74 trick refunds is 70**; every trick scores flat `500 x chain tricks`.
7. **Pause RESTART is free when continues reach 0** (`if (continues > 0) continues--;` then restarts).
8. **BUTTON ASSIGN** only cycles the lay button out of 5; **SOUND MIXING > VOICE** is stored but drives
   nothing. Ranking strip is 4 fixed diamonds for every entry.
9. **Tomato Bruce unlock**: after any character in ours; the original needs Mr./Miss to beat the game.
10. **Stale text**: README still says "seven stages", "three continues", and describes the original
    casino overlay driving stage 1; `make_music.py` docstring names old stages (DEPT. STORE, CHAINSAW
    YARD).

---

## 4. Improvement list — what would make it a real sequel

Impact: *** = largest player-visible effect. Effort is rough (S = a day of work, M = a few days,
L = a week or more).

### A. Gameplay that is new, not copied (the biggest gap) — the sequel's own rules

| # | Change | Why | Effort |
|---|---|---|---|
| A1 *** | **Bring back stock pressure**: stage stock in the original's 88-150 range, and a per-trick refund (one number per switch, editable in the editor) instead of 70 for everything | With 300+ stock and one lap = one bump, there is no routing choice and no risk; the original's tension is gone | S |
| A2 *** | **Real trick values + visible Domino Power Gauge**: 100/120/150/200/250 x chain link per trick, a gauge that fills with the chain and changes colour, and the original's accel/decel score bursts | Turns the chain from a binary into a score chase; gives the HUD the missing original element | M |
| A3 *** | **One rule per stage** (the thing the original did on every level): Quick Mart freezer door (a cold lane slows the day), Toy Store lift shelf (ramp + ride), Diner Kitchen spill (slippery decel lane), Video Arcade screen flip (controls mirror for a few seconds), Beach Boardwalk high tide (lane reset wave on a timer), Train Station timetable (intruder speed ramp + crossing signal), Domino Factory conveyor (drag strip that carries dominoes a cell), BATTLEFIELD play-room hazard | This is what makes stage 2 feel like a new level, not stage 1 with new colours; data-driven `stage_rule` in JSON | M-L |
| A4 *** | **Tricks deliver their names**: give each trick its own gadget motion (travel direction/distance, spin count, fall axis, prop target) instead of the 7 stock reactions (`hops/swing/slide/...`) | Today "REGISTER JACKPOT" and "SANDCASTLE WAVE" are only a name and a box; the original's cutscenes show the thing itself falling/spinning | L |
| A5 ** | **Rival tables per stage**: 10 real rival scores per stage (scale from the ROM table by stage difficulty, or tune in the editor); 1st place must be earned | Currently every stage's first clear is 1st with the same board | S |
| A6 ** | **AIDOM's own rule**: give the 6th hero one mechanic the original cast lacks (e.g. a short "rewind" of the last chain, or no breath loss but half refunds) | A new character should be a new way to play, not a reskin | M |
| A7 ** | **A sequel-only mode**: a row on the menu after the first clear, e.g. Time Attack (one lap, clock), Endless Chain, or stage select | The original had no such mode; it is the clearest "this is a sequel" signal in play | M |
| A8 * | **Hint tiles on the main loop**: 2-3 per stage on the main line, not only on branches (stages 1-2) | Lets the chain-combo routing be a real decision | S |
| A9 * | **Finish the option screens**: full 5-action BUTTON ASSIGN saved in the block; make VOICE drive something or drop the bar; pause RESTART must spend a continue at 0; Bruce unlock only via Mr./Miss | Removes the stubs and matches the original's option depth | S-M |
| A10 * | **Tuned rank thresholds** per stage that sit above a normal clear | Right now ranks are arbitrary; with A1/A2 the numbers should follow the score economy | S |

### B. Presentation parity — make it look like a 1998 Artdink disc

| # | Change | Why | Effort |
|---|---|---|---|
| B1 *** | **Original-style screen font**: import the bubble italic heading set, the small italic face and the round button glyphs from the disc during `export_assets` (same path as tiles/`char_tex`, keep out of the repo); use the 5x7 only for small body text | Every heading, hint and dialog still reads as a home-made block font; also fixes the black `OK`/`EXIT` blobs | M |
| B2 *** | **NOW LOADING + stage card**: torn beige band, black panel, 3D hero and 3 stage props on a wood disc with big green `NOW LOADING!!`; then the live darkened course with the stage name in big green/white two-line bubble letters; hide the HUD until READY | Two of the most-seen screens are the least like the original; the original frames are already captured for reference | M |
| B3 ** | **HUD**: grey beads under the green gem (only the last beads turn red), one lamp per required trick, hide HUD on NOW LOADING and PAUSE | Matches the original screenshot; removes clutter over the pause course | S |
| B4 *** | **Stage art pass 2 for stages 2-8** (repeat what fixed Quick Mart): several floor boards/rooms per stage with borders and steps, multi-part props close to the lane (250-350), warm/dark lighting with bright pools on the play area; target 300+ colours per frame, avg near (80,70,60) for indoor stages | Measured: 49-113 colours vs 739 in the original; this is the single largest visual gap | M-L |
| B5 ** | **Trick pads painted in stage materials** (like the original's red/green/blue painted tiles) instead of the white light pad + icon | Pads currently look like a debug widget | S-M |
| B6 * | **Title nits**: lift the hero a little or move `PRESS ANY BUTTON!!` down so they do not overlap; keep the credit line clear of the feet; figure a touch larger like the original mascot | Small, but it is the first screen | S |
| B7 * | **Boot notice**: after the NOTAREAL splash, a short torn-paper memory-card notice with the 3D Dom (skippable), as the original has | Completes the original's boot flow while keeping the studio splash | S |
| B8 ** | **Films pass**: strip the burned captions (`HERO n OF 6`, `STAGE n`, `ORIGINAL GAME ...` credit lines), add textured/shaded floors and props and more camera moves in `render_movies.py`, lengthen endings toward ~25 s and STAFF toward 2-3 min, give each film its own audio cut | Films are 85% of our data track; flat solid-colour sets with captions read as a mock-up | M-L |
| B9 ** | **Audio polish** (keep the owner's songs): map songs to stage mood instead of by number, one own track for BATTLEFIELD; short rank/name-entry/clear jingles from the original SET; fade on GAME OVER instead of a hard cut; per-ending audio beds | Removes the arbitrary mapping and the silent game over | S-M |
| B10 * | **Camera closer and lower** on stages 1-2 with their rail anchors | The original's camera is lower and hugs the lane; ours still reads as a top-down diorama | S |

### C. Content and identity — make it the sequel, not a tribute

| # | Change | Why | Effort |
|---|---|---|---|
| C1 *** | **Thread one story line** through the opening, the stage cards and the ending: the line goes `BACK FROM THE BONEYARD` and must reach the Domino Factory (the Mother Domino). One small line per stage card is enough | The factory hook exists only at the end; a sequel has its own story, a tribute only has stages | S-M |
| C2 ** | **Decide AIDOM's fiction**: drop the `AI` forehead chip and the "made by AI" bio (or replace with a story reason); keep the chrome hero, name and stats | The in-joke dates the character and breaks the 1998 toy-world tone | S |
| C3 ** | **Decide BATTLEFIELD's dressing**: keep the owner's map and rival names if wanted, but dress it as a toy-soldier battlefield in a play room (sandbags = cushions, watchtower = books, convoy = toy trucks) so it belongs to the same giant-everyday-objects world | Today it reads as a different game inside the disc | M |
| C4 ** | **Per-hero endings with their own beats** (6 different scenes, each ending on the Mother Domino / factory image) | The original gives each hero a separate 27 s film; ours are six variations of one vignette | M |
| C5 * | **Clean the stale text** (README counts, casino sentence, `make_music.py` docstring) | The docs currently contradict the game | S |
| C6 * | **Editor one-click export -> build** (plan T4), and add character/text/music-mapping fields | Keeps the studio's no-code promise real for everything a sequel adds | M |

### D. Do not change (owner's standing rules)

- The owner's seven songs stay as the soundtrack (B9 only remaps them and adds jingles).
- `NOTAREAL` splash stays first at boot.
- Stage themes and names 1-8, the stage editor, AIDOM and BATTLEFIELD stay (C2/C3 are art/fiction
  choices for the owner to confirm, not removals).
- Dominoes stay straight behind the player along his lane; the title keeps the live playable hero;
  the clear phrase keeps the original's `IN THE` / `ON THE` rule.

---

## 5. Suggested order

1. **Now / small**: B1/B3 quick wins (hint glyphs, HUD hidden on NOW LOADING + PAUSE, pause hint above
   the band) — these are defects, not design.
2. **Data/code**: A1 + A2 + A5 + A10 together (stock, refunds, trick values/gauge, rival tables,
   thresholds); they only touch stage JSON, `stage_data.py`, `main.c` scoring and `hud_play`, and the
   host tests already cover scoring and flow. This changes how the game *plays*.
3. **Look**: B4 stage art pass for stages 2-8 + B2 NOW LOADING/stage card + B1 font. This changes how
   the game *looks* the most.
4. **Sequel rules**: A3 stage rules one stage at a time (factory conveyor, boardwalk tide, diner spill
   first), A4 real trick motions.
5. **Identity**: C1-C4 (story thread, AIDOM, BATTLEFIELD dressing, per-hero endings) + B8/B9 films and
   audio + A7 extra mode.

## 6. What is unverified

- Exact original chain-point formula, clear bonus value, character speed/breath numbers, and whether
  pause RESTART is allowed at 0 continues (own reads only).
- The original's results/name-entry, option, ranking screens (never captured from the original).
- Sound by ear; the RG DS Plus; films played on real hardware.
- A full human playthrough of stages 2-8 in this pass (frame samples and attract demos only).

---

## 7. Implementation status (29th build, 30 December 2026)

The 26 items of section 4 are implemented in code, data and art, data-first (stage JSON -> `tools/stage_data.py`
-> `src/stages.h` -> `src/main.c`). Several presentation items were adapted rather than copied literally:

- **A (new gameplay):** A1/A2 per-stage supply (88/112/126/132/140/150/150/130), refunds 16-46 and trick values
  100/120/150/200/250; A3 eight stage rules as a JSON `rule` object (`kind`, `s`, `len`; top level for stages 1-6,
  per part for stages 7-8): FREEZER (speed cut in the zone), LIFT (lifts Dom 200 units), SPILL (steering slips),
  MIRROR (steer swapped every 300 frames), TIDE (slows 20 % and drags to lane centre, steering off), TIMETABLE
  (hazard windows), CONVEYOR (zone drags the walker), PLAYROOM (spinning toy rolls down a lane and reels Dom), with
  tinted 200-unit bands and a HUD cue; A4 twelve FX kinds, eleven in use (FX_POUR unused), each gadget has
  `fx`/`fa`/`fb`; A5 AIDOM never tires and gets half refunds; A6 Bruce unlocks only for heroes 0/1; A7 TIME ATTACK
  and BATTLEFIELD modes (+ save v5 `ta_best[8]`, `btn[5]`); A8 pause RESTART spends a continue (`RESTART X0` dim at
  zero); A9 AIDOM's own mesh and palette, "THE MACHINE - NEVER TIRES, HALF REFUNDS"; A10 retuned rank thresholds
  and rival tables for all 8 stages (stage 8 rivals TEDDY..BALL).
- **B (presentation parity):** B1 generated bubble/small font atlas (`tools/make_font.py`: 16x20 headings, 16x16
  body, VRAM 960,0, UV clamp; 5x7 glyph hints kept — not the disc's own glyphs); B2 NOW LOADING and stage card show
  the live darkened course with stage name, story line, blurb and hint (adapted: no prop-disc panel); B3 HUD hidden
  on NOW LOADING and PAUSE, pause hint above the band; B4 stages 2-8 art pass (rooms, authored props, floor tiles);
  B5 painted trick pads and gadget pictures; B6 title hero + `PRESS ANY BUTTON!!` layout; B7 memory-card notice as a
  torn-paper dialog (adapted: no 3D Dom); B8 new films (opening 600 f / 40 s, six endings 375 f / 25 s, staff 1900 f
  / 127 s); B9 per-stage music map (`BGM_TRACK`: stages 1-8 tracks 2, 6, 4, 3, 5, 7, 8, 2, BATTLEFIELD track 2; stage
  JSON `music` override accepted, none set); B10 camera rail anchors (stage 1 back 700-800, height 660-760, pitch
  36-42, yaw 22).
- **C (sequel identity):** C1 story thread lines on the cards; C2 AIDOM as the sixth hero; C3 BATTLEFIELD dressing
  and play-room rivals; C4 per-hero endings; C5 `AI` chip and stale text removed (forehead rivets, new tag); C6
  editor build helper `tools/editor_build.py` and the new JSON fields.

Found and fixed while checking the build in the emulator: the rule-zone band is drawn before the floor and its
`draw_floor_tile()` left the GTE object matrix on the last zone cell, so when the zone passed the distance cull
test the floor was projected with the wrong matrix and vanished (Quick Mart start, frames ~1590-1860).
`draw_world()` now resets `set_object(0, 0, 0, 0, 0)` before the floor loop.

Checks: host harness `ALL OK` (694 pass); `node ds/tests/test_domino2_editor.js` 144 pass 0 fail;
`node ds/tests/test_domino2.js` 699 pass 0 fail; `stage_data.py --check` and `make_editor_data.py --check` pass;
PSn00bSDK build OK. Seen in pcsx_rearmed: on the pre-fix build splash, title, opening film, menu, select screens,
stage card and the Quick Mart run; on the final ISO the Quick Mart READY/GO start with the floor steady. Still
unverified in the emulator: stage 2-8 art, any rule band on screen, trick cutscene/fired FX, results, TIME ATTACK,
BATTLEFIELD, the new endings/staff film; also RG DS Plus, sound by ear and a human playthrough of stages 2-8.

Music facts (checked 30 December 2026): the seven songs are the owner's own music, not on the 1998 disc (its
soundtrack is Shingo Murakami's). On our disc they are CD-DA tracks 2..8 in the `.bin`, indexed by the `.cue`,
not files in the ISO image; open the `.cue` (a `.bin` copied without its `.cue` beside it has no music). Captured emulator sound of the final
disc (`AUDIOOUT` in `n64/armrig_fe.c`): title = track 8 (`12 - C4`, 0.94-0.97 waveform match), Quick Mart run
= track 2 (`05DrugWorshipersfeaturingGoreElohim-Music (Cover)`, 0.98), data-only cue silent.

Owner playtest fixes (30 December 2026, thirtieth build): the owner played the shipped disc and reported that the reset tiles did not work, that he could not tell
when he was coming back to the start of his line, and that the tiles could not be seen and had no animation. Causes: off-centre floor tiles were authored at
lat +-150 and snapped to +-200 (the lane edge, half outside the 220 lane) with a 60-unit reach, so a reset tile only fired at the extreme lane edge - they now sit
at lat +-100 (`TILE_SIDE` 75) in stages 1-8; the chain gap was the world distance (`MAXGAP` 220) and broke at fast speed with lane changes (9 false gaps in a
steered fast lap) - now the run distance between lays (`MAXGAP` 180: fast laying is 132-152 apart, a 15-frame lay pause is 247); READY/GO ran on `timer`, which an uncleared chain and a pause resume reset to 0 - they now run on `run_intro_t`, reset only at part start; a gold gem marks the first
standing domino and `STEER INTO THE LINE!` shows when the player comes round outside its lane; floor tiles have a dark rim, a pulsing coloured rim, a bobbing gem,
a white trigger flash and banner cues (`STAMINA FULL!`, `LINE RESET!`, `SLOW DOWN!`); pads have bobbing gems; dominoes have foot shadows. The day
length and stamina drain and the freezer lane were checked and left as they are. Checks: host harness 711 pass; editor test 144 pass; rules test
711 pass; ISO 323,195,376 B md5 `adfdf39636fdcd48c99b5d9bbd4a9bed`. Seen in pcsx_rearmed (on the ISO built just before the `run_intro_t`/`MAXGAP`
fixes): tile gems/rims, the first-domino gem, `STAMINA FULL!`, `SPEED BONUS +100`, the line fall with no READY replay. Not verified: a reset hit in the
emulator, pause resume, RG DS Plus, sound by ear.

Title hero face (30 December 2026, thirty-first build): the owner said dots were over Mr. Domino's face on the start screen. The live title hero (and the opening
film's front shot, yaw under 1024) drew the whole domino number on the back plane, which lands across the face from the front. draw_hero() now sets
`pips_low_only` for front views: only the belly half of the number shows and the face stays clean, as on the original title. Host harness 711 pass; ISO md5
`446c5051e67f44ad6db274965e1356cf`. Seen in pcsx_rearmed: title face clean, pips on the belly. Not verified: the opening-film front shot in the emulator, RG DS Plus.
