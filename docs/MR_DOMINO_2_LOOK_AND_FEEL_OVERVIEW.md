# No One Can Stop Mr. Domino 2 — Original ROM and Sequel Look-and-Feel Overview

Date: 29 December 2026. Author: Freebuff. Request from the owner: "I want you to do an overview of
the entire original ROM and doing overview of our ROM and determine what we can do to make our
ROM look and feel more like the original so that it feels like a real sequel".

This is a presentation review, not a rules review. The rules, scoring, day clock, pause flow and
buttons were measured earlier (`MR_DOMINO_FUNCTION_DEEP_DIVE.md`, `MR_DOMINO_ORIGINAL_DEEP_DIVE.md`).
This pass compares what the two discs contain and what the screens look like.

Original material stayed in `/tmp` scratch (`/tmp/orig4`, `/tmp/ov_orig`, `/tmp/ov_boot`,
`/tmp/ov_orig2`, `/tmp/ov_str`). No original disc file, screenshot or sprite is added to this repo.

---

## 1. Method and evidence

- **Original disc (US, `SLUS_008.04`)**: read the ISO 9660 directory and file sizes from the owner's
  track 1 image, extracted sample `.STR` films to `/tmp` and decoded sample frames with `ffmpeg`
  (`psxstr`).
- **Original running**: pcsx_rearmed (HLE BIOS) through `ds/tools/emurun.py`, 320x240. Frames seen:
  boot 500/1000/1500/2500/4000/6200/6480; menu 6600; select 6750/6900/7050; loading 7200/7600;
  stage card 7700-8100; run 8250/8300/8800; pause 8550/8700; `ARE YOU SURE?` 8900/9100.
- **Our ROM**: shipped disc `downloads/private_real_build/mr_domino_2.bin`
  (md5 `8d81bb8bfae90316476677e5b248be1e`, 243,563,712 B, cue md5
  `d77de8bd787beff877e140a4f479c94b`), run in the same harness. Frames seen: title 150, menu 650,
  number 1050, speed 1250, stage card 1400, run 1700/2300, pause 2700.
- **Source**: `games_source/mr_domino_2_psx/src/main.c`, `src/movie.c`, `src/se.h`, and the asset
  tools `tools/gen_stage_art.py`, `tools/make_title.py`, `tools/make_movies.py`,
  `tools/make_music.py`, `tools/make_se.py`, plus the eight `stages/stage*.json` files.
- **Film style**: original frames decoded from the disc; our sample frames rendered by calling the
  drawing functions in `tools/make_movies.py` (the `.STR` files themselves were not decoded again in
  this pass).

**Not checked in this pass:** the original results/name-entry screen (needs a full original clear),
the original option/ranking screens, the sound by ear, the films played on pcsx_rearmed/swanstation,
the RG DS Plus itself.

---

## 2. Original ROM at a glance

### 2.1 Disc contents

| Item | Original (US) | Mr. Domino 2 (ours) |
|---|---|---|
| Files in data track | 116 | 74 |
| ISO file bytes | 200,933,155 | 33,521,503 |
| Raw image | track 1 230,959,344 B + track 2 CD-DA 37,239,216 B | 243,563,712 B (data + 7 CD-DA tracks) |
| `.STR` total | 189,282,304 B (94.2% of data) | 28,774,400 B (85.8% of data) |
| `.STR` files | 10: OPENING, END1-5, ADLOGO, STAFF, COMMON, STAGE | 9: OPENING, ENDING, TAG0-5, STAFF |
| Stage / art data | STAGE01-06 1.4-1.8 MB each, STAGE13 (characters) 1.35 MB, STAGE14 72 KB | STG4-6/STG8 + root FLR/Sxx files, 3.9 MB total |
| Geometry | `.TMD` 2,666,116 B | generated floor/prop/gadget TMD-style files in the stage sets |
| Textures | `.TH4` 2,359,296 B, `.TIM` 354,112 B | generated 4-bit pages, 3-4 per stage |
| Sound data | `.VH/.VB` 3,667,184 B, `.SET` 64,055 B, `.DMN` 223,952 B | original character DMN files; original SE samples via `se_bank.bin`; owner's CD-DA music |
| Boot flow | copyright text -> Acclaim logo -> Artdink logo -> memory-card wooden-sign notice -> white character close-up -> title | NOTAREAL splash -> title |

The original is **mostly film**: almost 95% of its data track is film and streamed audio. Its stage
art is small in bytes but dense in authored detail.

### 2.2 Screen grammar

What the original does on screen, seen in the captures:

- **Mat and torn paper.** Front-end screens sit on a tan paper mat with a green torn-paper band.
  Select screens have green bands top and bottom; the title/menu has one green band through the
  upper half with torn edges.
- **Headings.** Heavy, slightly italic, outlined "bubble" letters with a drop shadow: yellow
  `SELECT CHARACTER`, blue `SELECT NUMBER`, red `SELECT SPEED`, green/white stage names, gold
  `PAUSE!`. Small text is a compact white italic face. The original's screen face is not the
  game's 5x7 block font.
- **Title/menu.** Same mat, white `NO ONE CAN STOP Mr. DOMINO` logo top left, and a torn white
  sticker top right with a black domino silhouette and `NO ONE CAN STOP MR. DOMINO !!!!!!`.
  The title shows a shaded Mr. Domino mascot standing at the bottom center. The menu has
  `START`, `RESTART X0`, `OPTION`, with diamonds beside the picked row; **no hint line at the
  bottom**.
- **Boot and front end.** Original goes through publisher/copyright screens, a wood-sign memory-card
  notice with a 3D Mr. Domino standing beside it, and a white/blue character close-up before the
  title. There is no opening film before the menu; the attract demos run on the title after idle.
- **Select screens.** The real 3D character is rendered alone on the mat, with two small arrow
  markers; the bottom line uses round button glyphs: `△ ✕ ▢ OK ◯ EXIT`.
- **NOW LOADING!!** A torn beige band top and bottom, a black panel, a little 3D showcase of
  stage objects (dice, roulette wheel, chips, horses for the casino) on a wooden disc, the character
  in the middle, and the stage name fading in.
- **Stage card.** **The live 3D course itself**, darkened, with the stage name in large green/white
  bubble letters over it (`Phat Tony's` / `Casino` on two lines). The character stands on the
  course. The stock HUD is already visible bottom right. It is not a text box.
- **Pause.** Beige torn bands top and bottom; the live course sits in the middle, darkened; large
  outlined `PAUSE!`, `RESTART ×5`, `RETIRE`, `EXIT`; button-glyph hint line. `ARE YOU SURE?` uses
  the same background, with green-white bubble words and diamond markers on YES/NO.

### 2.3 In-play presentation

- **HUD (stage 1 run, frame 8300):**
  - top left: a vertical day gauge, built like a string of grey beads with a **green gem** at the
    top; beside it a row of **five dark domino/dice-shaped trick icons** (one per required trick).
    Stage 4 also shows **5 grey trick lamps** even though it has 9 switches, so the lamp row counts
    **required tricks only**; optional switches are not extra lamps in the row.
  - top right: tall red/pink score digits with the small white italic word `points` (all lowercase).
  - bottom right: domino tile icon, small yellow triangle, stock number (88 at the start).
- **HUD in our build:** 7 round lamps (one for every switch, including optional ones), a plain
  rectangular pole with no gem, and block uppercase `POINTS`. The layout idea is right; the icons,
  count and lettering are not the original's.
- **Stage view.** Low, close chase/quarter view; the floor fills most of the frame and is slanted
  toward the camera. Camera pre-rotates and changes with the course sections (the original stage 1
  overlay has 119 lane nodes and 8 camera-rail anchors; stage 4 has 81 lane nodes and 24 anchors).
- **Floor and rooms.** The stage is assembled from **9-24 separate floor boards**, each with its own
  pattern and edge: wood planks, checkered carpet, chessboard, rugs, table felt, stone paths. There
  are raised boards and steps (stage 2 climbs to the top shelf; stage 4 has park levels; stage 5
  rides; stage 6 is sewer, street and rooftop).
- **Props.** Dense, detailed 3D objects placed close to the lane: shelves, snack boxes, counters,
  dice stacks, roulette wheel, chess pieces, park trees and benches. They frame the route and pass
  close to the camera.
- **Light and colour.** Outdoor/dark surroundings with bright pools of light on the play area.
  Measured on one stage 1 run frame (o_08300): **739 unique colours**, top 16 colours cover **50%**
  of pixels, average colour **(76, 67, 59)**. It reads dark, warm and rich.
- **Trick pads.** Painted floor tiles in the stage's own materials (red switch tile, green ring,
  wavy deceleration tile, blue chevron, etc.) drawn with the original's gradient CLUTs. A fired
  trick gives a white flash and a camera cut to the gadget's own animation.
- **Attract demo.** Plays a full chain with floating point numbers (`300`, `673 point`), not just a
  score line.

### 2.4 Films and sound

- **Films are pre-rendered 3D CGI** at 320x240, 15 fps, MDEC video + XA stereo audio:
  - `OPENING.STR` 13.68 MB, 44.5 s: slow white fade -> Mr. Domino in a grassy landscape with hills
    under a blue sky -> chain -> logo.
  - `END1.STR`..`END5.STR` 7.8-8.4 MB each, about 27 s each: one separate 3D ending per character
    (`END1` sample: character silhouette on a rooftop, then an ordinary domino lying on a real
    tiled floor).
  - `STAFF.STR` 55.3 MB, about 3 minutes; `ADLOGO.STR` 2.77 MB, about 9 s.
  - `COMMON.STR` (38.7 MB) and `STAGE.STR` (37.7 MB) are streamed audio/XA companions.
- **Music and effects:** original XA/SEQ compositions by Shingo Murakami; per-stage VAB banks and
  tiny SEQ sound-effect sequences. Our build already uses the original SE samples and event lists
  (`make_se.py` reads STAGE04 VAB/SET); the seven stage songs are the owner's own MP3s on CD-DA
  (deliberate choice, keep them).

---

## 3. Our ROM at a glance

### 3.1 What already matches or comes close

- **Format:** PlayStation, 320x240, 15-bit, PSn00bSDK, real PSX `.STR` films (MDEC + XA), CD-DA,
  memory-card block save, original characters, meshes and DMN animations.
- **Rules and flow:** already measured against the original: any face button lays, lane steering,
  UP +1 / DOWN -1 per 2 frames, day clock 6000 / 3900, HURRY UP, pause rows and `ARE YOU SURE?`,
  GAME OVER / CONTINUE?, OK/EXIT button groups, rank ladder, unlock rules, trick cutscenes with
  camera cut, tile sprites and CLUTs from the original sheet.
- **Front end:** title layout (tan/green torn mat, white logo, subtitle `BACK FROM THE BONEYARD`,
  torn sticker, mascot, copyright lines), menu rows, select screens with the 3D character, SLOW/FAST
  screen, OPTION set, ranking, memory-card screen, NOTAREAL splash (studio rule).
- **Sound effects:** same VAB samples and sequence shapes as the original.
- **Stage load/showcase:** the engine already draws the real 3D course and character; all the parts
  for a live stage card and loading screen exist.

### 3.2 What differs (seen in the captures)

| Area | Original | Mr. Domino 2 now |
|---|---|---|
| Boot | Publisher logos, wood-sign memory-card notice, white character close-up, title | NOTAREAL splash directly to title (studio rule; splash stays) |
| Title mascot | Shaded 3D render of Mr. Domino | Flat 2D drawn mascot |
| Menu | Torn sticker top right; no bottom hint line | Blue-framed domino badge top right; extra bottom hint line |
| Fonts | Bubble italic outlined headings + small italic text + round button glyphs | 5x7 block font with outline; ASCII `X SQ TRI OK O EXIT` |
| Select screens | One clean bottom glyph hint line | Extra instruction lines, including on SELECT NUMBER |
| Loading screen | `NOW LOADING!!` with 3D object showcase and stage name | None; goes straight to the stage card |
| Stage card | Live darkened course + big green/white two-line title + HUD | Brown text box, yellow block title, blurb and character/speed list, no course |
| Pause / dialog | Torn beige bands, dimmed live course, large bubble words, glyph hint | Greys the screen, dark panel box, small block text |
| Results / name entry | Not captured this pass; likely the same live/torn-paper grammar | Same `panel()` box + block text as pause |
| HUD | Green gem on beaded day pole; 5 required-trick domino icons; lowercase `points` | 7 round switch lamps, plain pole, uppercase `POINTS` |
| In-stage palette | 739 colours, 50% in top 16, average (76,67,59) | 75 colours, 94% in top 16, average (165,178,170) |
| Floor | 9-24 textured boards, rugs, beams, steps, multiple rooms | One big flat slab with checker/stripe tiles; all stages flat (`heights` = const) |
| Props | Detailed multi-part 3D objects close to the lane, forming rooms | Simple flat-shaded shapes 16-54 per stage, kept at least 450 units from the route |
| Camera | Close, low, slanted view; camera rail anchors; pre-rotation | Fixed chase: 680 back (pulled to 320 near props), `py + 520` high |
| Trick pads | Painted tiles in stage materials with icon | Generic white light pad + dark rim + 32x32 icon + state colour |
| Trick cutscene | White flash, camera cut to the gadget's own animated reaction | Camera cut + hop/spin/slide etc.; extra flash rings, spark fans, reaction trails |
| Films | 3D CGI; 44.5 s opening, five 27 s character endings, 3 min staff, 9 s logo | Flat 2D pixel-art cards: 26 s opening, one 16 s shared ending, 4 s tags, 29 s staff |
| Stage routes | 9-24 floor boards, up to 119 lane nodes, 7 forks in the park, multi-level sections | 6 of 8 stages are rounded rectangles (2 are waypoints), 0-1 branch, all one level |

Measured look numbers are from one comparable frame each: original stage 1 run (o_08300) and our
Quick Mart run (m_02300). The title is already close in richness (original 87 colours, ours 938
because the title uses smooth Fredoka lettering); the in-play gap is much larger.

Our stage list: Quick Mart, Toy Store, Diner Kitchen, Video Arcade, Beach Boardwalk, Train Station,
Domino Factory (3 parts), hidden BATTLEFIELD. Props per stage: 50 / 41 / 54 / 26 / 51 / 54 / 16 / 35.
Tricks per part: 7/5, 7/6, 9/7, 9/7, 9/7, 10/8, 5/5 + 5/5 + 4/4, 8/6 (all switches / required).
Branches: 1 each on stages 1, 2, 5, 6; none on stages 3, 4, 7, 8.

---

## 4. What to do, in priority order

### 4.1 First pass: screen grammar parity (small code, high payoff)

These are low-risk code/2D-art changes in `games_source/mr_domino_2_psx/src/main.c` and
`tools/gen_stage_art.py` / `tools/make_title.py`. They make the front end and overlays read as the
same series at first glance.

1. **Use an original-style screen font.** Add a bubble italic outlined glyph atlas for headings
   (`SELECT CHARACTER`, `PAUSE!`, `GAME OVER!!`, stage names) and a compact small italic font for
   hints. Best source: decode the original's menu font from the owner's disc during export (same
   `build_assets_local` path as `tiles.bin` / `char_tex.bin`, never committed) into a 15-bit font
   sheet; fallback is a drawn bubble font in the style of the original. Keep the 5x7 font only for
   small body text that needs it. Replace `big_text` / `big_text2` use for headings.
2. **Fix the HUD (`hud_play`, around line 2228).**
   - Show **one lamp per required trick**, shaped like the original's dark domino/dice icon with
     pips; show optional tricks with a small separate mark (or not at all, as the original does).
   - Rebuild the day gauge: beaded grey pole with a **green gem** at the top, left of the lamps.
   - Score: tall narrow red/pink digits and lowercase white italic `points`; keep the stock
     `domino tile + yellow triangle + number` bottom right.
   - Keep the gauge/lamps within the original's top-left footprint so they do not cover play.
3. **Restyle the stage card (`ST_CARD`, around line 2451).** Draw the loaded stage live behind it
   with a darkening overlay, character on the start cell, HUD bottom right, then the stage title in
   big green/white outlined bubble letters (two lines for long names), with the stage sub-line and
   blurb in small text. No brown box. Fade the dimming out over the first ~40 frames.
4. **Add the `NOW LOADING!!` beat before the card.** Torn beige band top and bottom, black panel,
   3D showcase: the character plus 3 stage props from the stage's own prop file spinning slowly on
   a wooden disc, with the stage name. Keep it short (60-90 frames) and skippable by OK. The pieces
   (`propO`, `draw_obj`, `draw_character`, `set_camera`) already exist; add a `ST_LOAD` state or a
   first phase of `ST_CARD`.
5. **Restyle pause / `ARE YOU SURE?` / GAME OVER / results / name entry (`ST_PAUSE`,
   `ST_RESULT`, `ST_FAIL`, `ST_NAME`, around lines 2451-2535).** Replace `panel()` boxes with the
   original's grammar: torn beige bands top and bottom, the live course or a dimmed static stage
   behind, large bubble words, gold diamond markers, and the round button glyph hint `△ ✕ ▢ OK ◯ EXIT`.
   Keep all current focus/selection logic and tests unchanged. Check results against a real original
   stage-clear capture first (open item).
6. **Small front-end fixes.**
   - Menu: replace the blue-framed domino badge in `front_logo(1)` with the torn white sticker
     (same as the title), remove the bottom hint line from `ST_MENU`, and give the selected row
     the original's gold diamond markers and colours.
   - Select screens: one bottom glyph hint line with `△ ✕ ▢ ◯` button icons; remove duplicate
     instruction lines on SELECT NUMBER. Keep the character tag as a small sequel addition.
   - Title mascot: render the real Mr. Domino mesh (or a shaded offline render of it) instead of
     the flat drawn mascot in `tools/make_title.py`; keep the layout, `BACK FROM THE BONEYARD` and
     the copyright lines.

### 4.2 Second pass: in-stage look and camera (the biggest in-game gap)

This is where the sequel currently reads as "flat and bright" next to the original. The PSX format
is already right; the missing part is authored detail and placement.

7. **Art direction pass in `tools/gen_stage_art.py` (all stages, start with Quick Mart).**
   - Draw every material with 3-4 tone ramps, dithered gradients, grain, grout, wood grain, paper
     and shadow edges instead of one flat fill per face. Use more CLUTs/texture pages if needed
     (the engine already uploads 3-4 pages; stay within VRAM budget).
   - Make lighting directional: lit top/left faces, dark underside/right faces, bright edge
     highlights, darker floor under and behind props (simple blob/quad shadow decals).
   - Target measured on a comparable run frame: unique colours above 250 (original 739), top-16
     pixel share below 70% (original 50%), average brightness closer to the original's warm dark
     look for indoor stages while keeping bright stages (Beach Boardwalk) bright.
8. **Rebuild stage spaces, not just textures.**
   - Break each single slab into 4-8 floor boards/rooms with distinct patterns (store aisles,
     tiled counter, storeroom, freezer; toy shelves, play rug; diner booths, checkered kitchen;
     arcade carpet, neon floor; boardwalk planks, sand, pier; platform, carriage, track; factory
     belts, catwalk, press pit). Reuse the original's multi-board idea (9-24 boards per stage).
   - Add at least one raised section or step/ramp and one optional side area per stage; give the
     camera something to move around. Add 1-2 more branches on stages without them.
   - Bring detailed props close to the route: fewer, larger, multi-part models that frame the lane
     (counters, shelving, booths, arches, gates, trees, lamps) at roughly 150-350 units from the
     lane where safe, with overhead pieces. Keep the current 450-unit clearance only where a prop
     would block the view; use the `chase_back` pull-in for tight spots.
   - Add ambient motion: conveyor belts, blinking signs, ceiling fans, ripples, neon, swaying
     plants, spinning set pieces. The original's places feel alive.
9. **Camera rail (`main.c` camera block, around line 2850, plus stage JSON/editor).**
   - Replace the fixed `back 680 / height py+520` chase with per-stage camera anchors: `(s, back,
     height, pitch, yaw_offset)`. Blend between anchors; lower and closer base (about 420-500
     back, 300-380 high); pre-rotate into corners as the course turns.
   - Keep `chase_back()` prop avoidance and cutscene cameras. Add a small camera bump and a white
     flash frame when a trick fires.
   - Put the anchors in the stage JSON and expose them in `editor/` (no-code rule); `make_track.py`
     / `stage_data.py` emit them to `tracks.h` / `stages.h`.
10. **Trick pads and floor tiles.** Make the switch pad an inlaid floor tile in the stage's own
    material (red/green/yellow switch tile like the original) with the gadget icon printed on it;
    keep the state edge as a small lamp/reticle, not a white plate. Keep the original tile sprites
    for recover/reset/accel/decel/hint (already in use). Add the original's white flash when a
    gadget fires and let the cutscene show the gadget's own motion first (already partly done).
11. **Backdrop and atmosphere.** Darken or vignette the far background, add a per-stage background
    colour/fog, and pool light around the route. On PSX this is mostly pre-shaded texture and
    per-prim colour, not runtime lights. Check HUD and floor tile readability on the RG DS Plus.

### 4.3 Third pass: films and audio (largest "real sequel" leap)

12. **Replace the 2D pixel-card films with rendered 3D-style films.** The original's strongest
    identity is its pre-rendered CGI chain film and per-character endings. Our current films are
    readable but read as a different, cheaper medium.
    - Keep the same pipeline: 320x240, 15 fps, 4-bit/XA, `.STR` via `psxavenc`, played by
      `src/movie.c`. Replace the drawing functions in `tools/make_movies.py` with rendered frames.
    - **Recommended option A (offline 3D render):** a small Python/software renderer (or Blender if
      installed later) that loads our own TMD-style meshes from `build_assets_local` (characters,
      stage props, floor boards, gadgets), lights and dithers them to 320x240, and writes PNG frames
      for `make_movies.py` to encode. This matches the original's pre-rendered look and keeps the
      game engine untouched.
      - `OPENING.STR` about 40 s: beige card -> a domino chain through Quick Mart and two more
        stages -> Domino Factory press -> chain runs across the city -> logo card `MR. DOMINO 2`.
      - `END0..END5.STR` about 15-20 s each, one per character (Mr., Miss, Bruce, Pierre, D-M-?0,
        AIDOM): each hero gets a small 3D vignette in the spirit of original END1-5, then staff.
        Keep a short `TAGn` only if needed as a transition.
      - `STAFF.STR` 60-90 s with rendered background; no need for a publisher logo film because
        the NOTAREAL splash already covers the studio mark.
    - **Option B (real-time in-engine 3D films):** script cameras over the loaded 3D course and
      characters and play them in-engine. Lower disc cost, same assets, but harder to get the
      cinematic lighting and free camera movement of the original. Good fallback for per-character
      endings if offline rendering is too large.
    - Keep the current films in place until the new ones are tested; add `ENDING_0..5` hooks to
      `ST_ENDING` and the ending metadata to stage/character data so the editor can pick them.
13. **Audio polish without replacing the owner's songs.** Keep the seven CD-DA songs (owner's
    choice) and the original SE bank. Match the original's flow: loop points and clean fades,
    title/menu/stage/clear transitions, a short clear/rank/name-entry jingle from the original SET
    (or composed in its style), and the `READY` / `GO!!` / `HURRY UP` cues. Original XA streams are
    not required if CD-DA keeps working on the handheld.
14. **Attract demo.** Rotate the demo stage and character (Quick Mart, Toy Store, ...), play a
    scripted full chain with a one-bump clear, and show floating point numbers as the original
    does. Keep the 600-frame idle delay and any-button exit.

### 4.4 Optional content pass: route variety

15. **More interesting courses.** Stages 3 and 4 are waypoint loops, the rest are rounded
    rectangles; only four stages have one branch; every stage is flat. Add a second route or
    optional side area to each stage, 2-3 bends/chicanes per loop, and one raised section with a
    ramp (like stage 2's shelf climb or the park's levels). Author them in the stage editor so the
    no-code tool stays the source of truth. This also makes the new camera rail worthwhile.

---

## 5. What stays sequel-specific (do not flatten into a copy)

The goal is "a real sequel", not a re-skin of the 1998 disc. Keep these:

- the **NOTAREAL** splash at boot (studio rule) and the studio copyright line;
- the **sequel title** `NO ONE CAN STOP Mr. DOMINO 2` and subtitle `BACK FROM THE BONEYARD`;
- the **sixth hero AIDOM** (chrome domino) and the hidden **BATTLEFIELD** stage 8;
- the **seven new stage themes** and their names, blurbs, tricks and rival names (all already
  themed: SODA/CHIPS.., TEDDY/TOP.., COOK/DISH.., PIXEL/COIN.., SURF/SAND.., PORTER/TICKET..,
  STAMP/PRESS.., SABLE/ACACIA..);
- the **owner's seven songs** and the full-lap one-bump stock/day tuning;
- the original five characters, meshes, animations, tile sprites and SE bank already in use.

No Acclaim or Artdink logos, no copying of original stage layouts, music or endings.

---

## 6. Suggested order and checks

| Step | Work | Files | Check |
|---|---|---|---|
| 1 | HUD + fonts + stage card + loading + pause/results grammar + menu/select details | `src/main.c`, `tools/gen_stage_art.py` (icons), `tools/make_title.py`, `tools/export_assets.py` | host harness ALL OK; `node ds/tests/test_domino2.js`; `node ds/tests/test_domino2_editor.js`; PSn00bSDK build; pcsx_rearmed screenshots at title/menu/select/card/pause/run; boot check NOTAREAL at 60, title at 150 |
| 2 | Stage 1 art pass: palette, textures, props, room boards, shadows | `tools/gen_stage_art.py`, `stages/stage01.json`, `editor/` | compare same-frame screenshot stats and by eye; play RG DS Plus |
| 3 | Stage 1 camera rail + editor anchors | `src/main.c`, `stages/stage01.json`, `tools/make_track.py`, `tools/stage_data.py`, `editor/` | host tests; editor tests; emulator frames at corners; RG DS Plus |
| 4 | Apply art/camera to stages 2-8 | same tools + JSONs | same checks per stage |
| 5 | 3D opening + six character endings + staff | `tools/make_movies.py` (+ new renderer), `src/main.c` `ST_ENDING` | swanstation playback (pcsx_rearmed x86_64 shows MDEC grey), frames/audio, skip path |
| 6 | Attract rotation + audio polish | `src/main.c`, stage/character data | emulator check; host tests |
| 7 | Route variety pass | `stages/*.json`, editor | host bot clears every part in one bump; editor tests |

No-code rule: any new camera anchors, pad/board data, showcase props, ending film names and stage
card lines belong in stage/character JSON and the editor, not hard-coded in `main.c`.

---

## 7. Open items

- Capture the original **results screen** (and NAME ENTRY, option, ranking screens) with a full
  original stage clear to compare layout and wording before restyling ours.
- Listen to the original and our music/SE by ear; check whether our SE timings match on hardware.
- Decode the original screen font or confirm it can be extracted from the disc assets; otherwise
  match it with a drawn bubble font.
- Verify the original HUD lamp rule on a stage with optional switches (stage 4/5): how optional
  tricks appear on the HUD, if at all.
- Measure whether the original camera anchors are per-node data or rail splines (stage 1: 8 anchors,
  stage 4: 24) before designing the per-stage camera JSON.
- Run the rebuilt disc and the new films on the RG DS Plus; pcsx_rearmed's MDEC issue is a known
  x86_64 core problem, so use swanstation for film checks until the handheld is tested.
