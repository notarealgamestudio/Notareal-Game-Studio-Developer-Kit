# Mr. Domino 2 (mirror)

The main home of this project is the private repo `notarealgamestudio/No-One-Can-Stop-Mr-Domino-2`.
This folder mirrors it so Joy and Freebuff can see the code. Freebuff cannot open the private repo, so the
2026-12-09 front-end and rules work (character select, SLOW/FAST, pause, results, chain tuning) was made
here and must be copied back there.

## Current disc: 46th build (2 January 2027)

`mr_domino_2.bin` 388,905,552 B (165,351 sectors, md5 `c16f9fcf6942b5fcbb9ca847e7c42958`) + `mr_domino_2.cue`
347 B (8 tracks: 1 data + 7 audio, md5 `8ed549c842d2a8f32be84abcdc8133d8`), built from this folder. The songs
are raw SPU ADPCM in the data track (`MOV/MUSIC.VAG`) played by the SPU through ordinary 2x `CdRead` data
reads on voices 20/21, so the music plays with CD-XA decoding off and CD audio off. The seven CD-DA audio
tracks 2..8 are kept, so it is the complete 300+ MB disc. It is too large for GitHub: the GoFile download is
`mr_domino_2.zip` (337,525,693 B, md5 `83781ae8b36baa89e7d65b569065dd2c`) at https://gofile.io/d/Hqlmmttp
(see `downloads/README.md`). On the RG DS Plus: copy `mr_domino_2.bin` and `mr_domino_2.cue` to `roms/PSX` and
open the `.cue` with RetroArch pcsx_rearmed. This build compares every original stage's fork structure with the
sequel levels and makes every branch leave and rejoin the main loop on the main tangent (cubic fork/join ramps,
fillet 500), with the camera rail mapped from fork to join so the view is continuous at both ends: the Video
Arcade gains two original-style forks (PRIZE CORNER CUT with optional CHANGE MACHINE and the raised HIGH SCORE
LOOP with optional JOYSTICK), the Beach Boardwalk sand ramp (side corrected to -1) carries HOT DOG STAND and
LIFEGUARD CHAIR, and the Train Station footbridge carries PORTER BELL and STEAM VENT. It
keeps the 45th build's rounded loops, curved board cells, no room flash, no-skip laying, room-varied camera
rails, single-shot 30-frame trick cutscenes, 45-frame popup and 30 fps play. Details and checks:
"Forty-sixth build" below, `docs/MR_DOMINO_2_FORK_COMPARISON.md`, "Forty-fifth build" below and
`docs/SESSION_LOG.md`.

## What this build is (base: 26 December 2026, fourth build: own stage art and trick cutscene chains; the current disc is the 46th build, see above)

A faithful rules build on the original's own engine assets: the NOTAREAL splash, then the original-style front
end and the seven new sequel stages from `docs/MR_DOMINO_2_SEQUEL_PLAN.md` section 5: Stage 1 **QUICK MART**,
Stage 2 Toy Store, Stage 3 Diner Kitchen, Stage 4 Video Arcade, Stage 5 Beach Boardwalk, Stage 6 Train Station
and Stage 7 Domino Factory (three parts: conveyor hall, press and kiln hall, mother-domino chamber). The rules,
chain, trick switches, ranks, continues, pause, characters, unlocks, save and card UI are the original's.

Since 26 December 2026 every stage has its **own art**, made by `tools/gen_stage_art.py` (Pillow; it runs at the
end of `tools/export_assets.py` and rewrites the stage JSONs): a 4 x 16-colour palette bank, 4-bit texture pages
(3-4 S files a stage), floor tiles and kerbs, a continuous floor slab with low kerb walls under the whole course
(and floor ribbons on raised branch routes), 7-9 scenery props and one gadget model per trick switch (26 total).
The library art and the original casino are gone: stage 1 is the Quick Mart (shelves, chiller, counter, sign,
milk, cereal, soda; tricks SODA TOWER, REGISTER JACKPOT, CART RUN, SLUSHIE GEYSER, FIREWORKS, ICE CREAM FREEZE,
BARCODE SCAN; branch STOCKROOM DETOUR; rivals SODA, CHIPS, MILK, CEREAL, CART, TILL, SLUSH, DONUT, PIZZA,
COFFEE). The Domino Factory has its own files in `STG6/` (FLR7.BIN, PRP7.BIN, S70..S73.BIN, S7Y.BIN, PAL7.BIN).
Music is in the build: the owner's seven songs as raw SPU ADPCM chunks in the data track, `MOV/MUSIC.VAG` (4,096 B left + 4,096 B right per 7,168-sample chunk = 0.16254 s at 44,100 Hz; four 2,048-byte sectors per chunk), mapped to stages in `src/bgm.h` `BGM_TRACK` (stages 1-8 use songs 2, 6, 4, 3, 5, 7, 8, 2; title, menu, opening, ending and the memory-card screens use song 8 "12 - C4"; BATTLEFIELD uses song 2). The seven songs are the owner's own supplied music, not from the 1998 disc (its soundtrack is Shingo Murakami's). The game reads the chunks with ordinary `CdRead` 2x data reads into a 64 KB RAM ring and streams them into two 8 KB SPU buffers on voices 20 (left) and 21 (right); it never calls `CdlPlay`, never uses CD-XA decoding and never reads the seven CD-DA audio tracks 2..8 (kept to give the complete 300+ MB disc; `mr_domino_2.bin` 388,827,936 B, `.cue` 347 B, 8 tracks = 1 data + 7 audio). Copy `mr_domino_2.bin` and `mr_domino_2.cue` to `roms/PSX` and open the `.cue` on the RG DS Plus with pcsx_rearmed. A stage JSON may override its song with the optional `music` field (2..8); no shipped stage sets it. The movies are in the build as real PSX films (`MOV/*.STR`, MDEC video + XA audio): `OPENING.STR` (600 frames, 40 s, a 3D opening), one 3D ending film per character `ENDING0.STR`..`ENDING5.STR` (375 frames, 25 s each; 0 Mr. Domino, 1 Miss Domino, 2 Bruce, 3 Pierre, 4 D-M-?0, 5 AIDOM; six different scenes) and `STAFF.STR` (1900 frames, 127 s, a 3D staff roll); the in-engine opening, ending and staff roll stay as the fallback when a film is missing.

The full study of the original game (ROM tables and code, online sources, and the sequel scope) is in
[`docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md`](../../docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md). The detailed sequel plan and
improvement roadmap is in [`docs/MR_DOMINO_2_SEQUEL_PLAN.md`](../../docs/MR_DOMINO_2_SEQUEL_PLAN.md) (its §0 lists
what is built and what is still open).

- Title attract demo (`attract_tick`, `attract`): after 600 frames (10 s) of an untouched title the game plays a
  real run by itself. Each demo rotates to the next demo stage (the stage JSON `"demo"` flag: stages 1-7 are in
  the rotation, the hidden BATTLEFIELD is not) and to the next unlocked character (in order; the player's own
  chosen character is saved and put back when the demo ends). The demo keeps to lane 0 and steers round the
  reset tiles near it; the lay button (the BUTTON ASSIGN choice, CROSS by default) is held from the GO, so the
  line lays along the lane, the trick gadgets fire and `STAGE CLEAR!` ends it; the game then goes back to the
  title (stage best, ranks and unlocks are not touched by the demo). Any pad button returns to the title at once
  and does not count as a title press; the demo stops at 5400 frames if it has not ended. The demo stage's song
  plays during the demo. The first demo is the Quick Mart with Mr. Domino, as before.
- Splash: NOTAREAL logo, about 100 frames, skippable with START / CROSS / SELECT.
- Title screen: laid out like the 1998 original's own title screen so it reads as a sequel, not a reimagining: the
  flecked tan paper board, the torn green zigzag band across the middle, the big white bubble logo
  `NO ONE CAN STOP / Mr. DOMINO 2` (gold 2) top left with the small gold `BACK FROM THE BONEYARD` line under it, the
  blue-white cut-out sticker top right in the shape of Mr. Domino himself (blue rim, white fill, `BACK FROM THE
  BONEYARD` on his body), the `© 2026 NOTAREAL GAME STUDIO` / `TEST MODEL NOT FOR RESALE` lines bottom left.
  There is no painted street, moon, shops or other added
  scene. The title holds **one** picture and **one** screen, as in the original: `ST_TITLE` and `ST_MENU` are the
  same drawn board. `tools/make_title.py` draws the board, band, sticker, logo and credits at 4x size (copyright
  lines at 1:1), then shrinks to the 320x240 15-bit picture `build_assets_local/titlebg.bin`
  (`tools/fonts/Fredoka.ttf`, SIL Open Font License; `EXE_ASSETS titlebg`; `tools/export_assets.py` runs
  `make_title_char.py` then `make_title.py`). No character or prompt is baked into the picture: `tools/make_title_char.py`
  (the real model through `render_movies.HeroLib`, output `tools/title_char.png`) only supplies the sticker's
  silhouette. The game draws the character you play as live in 3D on the title (`title_hero()` in `src/main.c`:
  `draw_hero()` with the run's own hero mesh, `char_tex` sheet and grey CLUT, standing pose clip 0 frame 0, front
  view turned a little with the quiff up-left, camera `set_camera_p(520, 340, 0, 2048, 22)` and
  `gte_SetGeomOffset(96, 146)`, which puts him at x 58..131, feet y 207 like the original's figure), plus the red
  `PRESS ANY BUTTON!!` line (y 188) and the changed `BEST n` line bottom right. The start menu shows the same picture
  with only the menu lines on the green band (`START` / `CONTINUE` / `RESTART Xn` / `OPTION`, y 136 and 22 or 27 px
  apart) and no figure, as the original's menu does. `LoadImage` puts the picture into both framebuffers whenever
  `ST_TITLE` or `ST_MENU` opens and the background clear stays off while either shows.
- Title `PRESS ANY BUTTON!!`, then the opening film `MOV/OPENING.STR` once a boot (600 frames, 40 s, 3D MDEC video
  + XA audio cut from "12 - C4", skippable with START or any face button; if the film is missing or fails to
  start the in-engine opening below plays instead).  `src/movie.c` uploads the MDEC's two tables itself
  (`mv_mdec_setup`: the IDCT matrix, then the quantisation tables, each with a DMA wait between the two commands)
  instead of `DecDCTReset(0)`: on pcsx_rearmed the core never raises the MDEC busy flag for the table commands, so
  `DecDCTReset(0)` dropped the quantisation table and every film decoded to flat grey.  The decode loop writes one
  16-pixel MDEC slice at a time (`DecDCTout` -> `DecDCToutSync` -> `LoadImage`) while sectors are pumped in
  between slices.  XA audio sectors also raise the data-ready callback (their buffer holds ADPCM, not an STR
  header), so the sector handler ignores any sector that is not an STR header instead of stopping there; each film
  ends with one extra data sector appended by `tools/make_movies.py` (magic `0xC0DE`, type `0xFFFF`) so the last
  frame is handed over and the player stops cleanly.  Skip is checked as a held START or face button after 20 shown
  frames, because `read_pad()` is not called while the film loops and the title press can leave a stale edge state.
  The in-engine opening is the fallback if the film is missing or fails to start.  Contents: the original's beige
  `NO ONE CAN STOP Mr. DOMINO 2!!` / `NOW LOADING!!` card, rings of light, white flash,
  Mr. Domino rising out of the mist, Mr. Domino on the hills at dusk, the four heroes on their colour bands,
  logo card `GET READY!` (910 frames, `intro_render`).
- Menu: START / CONTINUE (only when a card save has been loaded) / RESTART Xn (dim, cursor skips it while X0) /
  OPTION, with diamonds on both sides and the original's red / white / blue colours (CONTINUE is green).
- OPTION: SCORE RANKING (all six stages with LEFT/RIGHT; each stage shows its 10 default rivals from the ROM's
  tables at `0x80072598` plus your own row (the 3-glyph name from NAME ENTRY!, `YOU` until one is entered), 3 rows at a
  time, UP/DOWN scroll; rival names for stages 2-6 are placeholders) /
  SOUND MIXING (BGM, SE, VOICE bars; the SE bar and the BGM bar are live - BGM sets the SPU CD volume - and
  VOICE is stored only) / BUTTON ASSIGN (page 1:
  LEFT/RIGHT picks the lay button ANY FACE / CROSS / CIRCLE / SQUARE / TRIANGLE; page 2: HOW TO PLAY) / OPENING
  (replays the opening cinema; returns to OPTION) / MEMORY CARD
  (CARD 1: SAVE, LOAD, OVER WRITE, FORMAT with an ARE YOU SURE prompt, and the original's messages; "NO MEMORY CARD
  EXISTS IN MEMORY CARD SLOT 1" without a card). X, SQUARE, TRIANGLE or START picks, CIRCLE goes back (the original's OK
  and EXIT buttons: OK = Cross/Square/Triangle/START, EXIT = Circle; SELECT also goes back; START closes the option
  screens that show a back hint, as before).
- SELECT CHARACTER: the five real 3D characters (own meshes and DMN animation files), front view on the mat.
  Only Mr. and Miss Domino start unlocked; LEFT/RIGHT skip the locked three.
- SELECT NUMBER (0-9 per half; CDEF defaults 2/5, 3/4, 6/6, 1/1, 9/9, read from the original: Mr. 2/5, Miss 3/4):
  the 3D character seen from behind, closer, as in the original.  The model's baked back tiles (one pip, nine pips
  and the divider; u >= 128) are remapped to the plain white texel (160, 2) while a character is drawn, and the
  chosen number's pips are drawn in 3D on the model's back plane (z = -15, one unit behind the back face; the
  model's local +z faces the front camera) in the object's own GTE matrix: a grey ball with a dark core pushed up
  and to the right, 14 x 12 px, on the original's grid (columns 143/160/176, top rows 85/98/112, divider 130,
  bottom rows 148/164/179) - so the number also shows on the back in the run, the intro and the ending.  The pips
  ride the animated back face (`back_pose` / `back_delta`): each pip point takes the inverse-distance weighted
  delta of the four nearest back-face vertices of the current pose, less the stand pose's own delta, so the
  number stays on the body while the run sways and twists it, and the still SELECT screens keep the grid
  measured against the original.  LEFT/RIGHT
  changes the number of the picked half (9 -> 0), UP/DOWN picks the half; the arrows are only on the picked half and
  use the character's own colour (Mr. green, Miss pink).  SELECT SPEED (SLOW / FAST) shows the front view small
  above the choices, as in the original.  Stage card, then the run starts at once with the original's READY cue
  (no 3-2-1 countdown).
- Rules, as in the original: Dom runs round a closed course on his own; LEFT/RIGHT steers (LEFT moves Dom to the left of the screen, RIGHT to the right: +lat is screen RIGHT under the chase camera), UP speeds Dom up and earns points (1 every 2 frames), DOWN slows him down and loses points (1 every 2 frames), no throttle at normal speed is flat (measured on the original); a face
  button held lays dominoes as measured on the original: one domino per 100-unit floor cell, in the walker's own lane column right BEHIND him (`RAIL_OFF 0`: `rail_lat(lat) = cell_lat(lat)`; checked on the original disc in play: the trail runs straight from his feet back along the lane he walked, never in a side row), at most one every 8 frames (LAY_FRAMES), never in the same cell twice. Normal speed is the original's 7.5 units a frame (`SPD_SLOW 120`, 16ths), FAST/UP 16.5 (`SPD_FAST 264`), the decel tile 3.75 (`SPD_DECEL 60`); steering is 7 units a frame (14 frames per 100-unit lane column, the original's 12-16). The default lane half width is 300 (`LANE_DEF`, stages carry their own `lane`); the chain reaches 220 between neighbours (`MAXGAP`), so a cell skipped at fast speed and a one-column step of the row still chain (stock 300 / 300 / 340 / 330 / 360 / 400 / 170 a stage; the Domino Factory's 170 is shared by its three parts, the hidden BATTLEFIELD has 200). Each stage's stock is enough for a whole lap, so one continuous line round the loop sets every trick switch and the second-lap bump of the first domino clears the stage in one go: a full lap at 100-unit spacing takes 167 / 174 / 200 / 189 / 203 / 230 dominoes on stages 1-6, 72 / 72 / 68 in the Factory's three parts and 79 on the BATTLEFIELD (measured by the host bot, test 13b). The trick cutscene link (`chain_link`) also targets a marked domino that is already leaning in the 12-domino row the previous cutscene knocked, so pads close together at 100-unit spacing all fire. After a full lap he must bump
  the FIRST standing domino (in its lane); the line falls while he stands still. A gap stops the chain (no game
  over); standing dominoes stay for the next lap. A **hint tile** (red target) links the chain across a gap to a
  standing domino on it. Each stage has one **intruder** (jama) patrolling a stretch of lane. As in the original, a
  hit never stops or kills Dom: he reels for a second (stumble clip, cannot steer or lay) and is shoved into the lane
  next to the intruder, so the line he was laying breaks and the intruder never blocks the course. The intruder is one
  of the other unlocked heroes drawn with his or her own mesh and run clip (no number pips): with only Mr. and Miss
  Domino open, they are each other's intruder; with more heroes open the pick rotates with the stage (`intruder_who()`).
- Trick trigger tiles (`src/main.c`, `draw_world`): one whole square cell (100 x 100, snapped to the 100-unit cell
  grid by `snap_part`), yaw 0 (fortieth build: flat like the original): a flat state-colour square (44 half: red =
  required, cyan = optional, green = armed, dim grey = fired) with the gadget's own 70 x 70 picture on top
  (36 half; the `icon` field in the stage JSON, `prop_face()` as fallback). No rim, inner ring, material band or
  floating gem. The pad's stage-art rug (`build_rugs` in `tools/gen_stage_art.py`) is 128 units across on a
  144-unit dark border (one cell plus a border), in the stage art floor mesh at `ZB_FLOOR` behind the board
  cells; the pad seen in play is the one-cell pad above.
- The board (`src/main.c`, `draw_board_cell` / `draw_board`): the walkable course is a board of square cells on
  the 100-unit world grid, the same as the original's floor cells (`CELL = 100` in `tools/overlay_dis.py`;
  `shots/orig_events/orig_play_band_8300.png`, `stage1_lap_2.png`). A dark seam cell (100 x 100, bias 4) carries
  an 88 x 88 tile in one of two tones of the stage's board material (bias -4, so the tile draws in front of its
  seam and of the floor slab at 60). Forty-first build: `BMAT` / `board_mat` give eleven materials (wood
  planks, chessboard, red rug, green numbered, neon, sand, steel, iron, field, concrete slabs, glazed tile
  floor), each with a strong light/dark checker pair and a dark seam so every walkable cell is a separate
  square the player can count; printed cell detail (grain lines, gold rug trim, numbered pips, ripples,
  rivets, hazard edges, tufts, aggregate specks, tile highlights). Quick Mart turns through the first four per
  quarter of the main loop and its branch is wood planks; the other stages use one material each: Toy Store
  glazed tile floor, Diner chessboard, Arcade neon, Beach wood planks, Train concrete slabs, Factory iron,
  Battlefield field (`BM={0,10,1,4,0,9,7,8}`). The board has one outer ring cell each side of the lane, drawn
  in the same material; the stage's board-edge objects stand on that ring (lat 300, snapped to the 100 grid).
  Rows run every 100 units along the main loop and every branch; the lane columns are placed along the
  perpendicular of the way in and the way out, so a 90-degree corner is a cross of cells. The stage rule's
  floor zone (freezer, lift, spill, conveyor) is a two-tone checker of 100-unit cells on the same grid and
  parity as the board checker, in two strong tones (bias -6).
- Gold direction marker (`draw_dir_arrow`): fortieth build: a small plain two-tone gold kite lying flat on the
  lane cell two cells ahead of the player, bright gold (252,214,64) with a darker folded half (206,158,36) and
  no outline or underlay; it points from that cell to the next cell on the route, so it turns with the course at
  a corner. The original shows a small plain gold kite flat on the lane ahead of Mr. Domino
  (`orig_play_band_8300.png`, `stage1_lap_2.png`); the two-cell distance and the colours are this build's
  reading (see `docs/MR_DOMINO_2_ORIGINAL_LOOK_PASS.md`).
- Dominoes stand one per square cell: `place_cell` snaps every domino's x and z to the centre of the 100-unit
  world cell and the dominoes stay in the walker's own lane column.
- Trick switches per new stage: 7/5 (Stage 1), 8/6 (Stage 2), 9/7 (Stage 3), 9/7 (Stage 4), 9/7 (Stage 5),
  10/8 (Stage 6), and three factory parts of 5/5, 5/5 and 4/4 (all switches / required). A domino laid on a switch arms it; the
  falling line fires it (lamp lights - gold for required, pale blue for optional; the trick pays its own value from
  the original's list - 100/120/150/200/250 - times its link in the chain, doubled in FAST, as in the original; the
  switch's own refund, 16-46 dominoes) and opens its 160-frame trick cutscene. All required tricks fired =
  STAGE CLEAR.
- Trick cutscene chain rule, as in the original: when a trick fires, the cutscene first shows that gadget reacting
  (`fx` in the stage JSON: hop, topple, spin, slide, burst, rise or swing) with a flash ring, a fan of sparks and
  a reaction trail along the course; from frame 112 it cuts to the next standing domino on a marked spot (next
  flashing switch pad or hint tile) and that whole row leans over. At the end (or START skip) the cutscene pays the
  trick (value x link, doubled at FAST), the row drops, the skipped dominoes topple and the chain jumps there. When
  the next marked domino is linked, the view returns to the course on the pad that fired for 40 frames while the
  trick's value floats up, and then the next trick fires in the same chain (a combo pays value x1, value x2, value
  x3...). The cutscene shows the stage only, with no text banners, as in the original. So one domino on each main
  flashing pad and one lap bump clears a part in one go (host test 13c covers all 9 parts; the Toy Store's
  optional branch SPINNING TOP is still chained on the first lap by the bot run).
- Scoring and ranks from the ROM: speed points (as measured on the original: UP +1 point every 2 frames, DOWN -1
  point every 2 frames, flat at normal speed, independent of the character and of the SLOW/FAST start, clamped to
  0..999,999), chain gauge points, trick bonus, clear bonus 2000 less 10 a
  standing domino. Results screen: PLACE (from the stage's ten rival scores), TRICKS n/need, DOMINOES LEFT BEHIND,
  NUMBERS LEFT, `YOU ARE THE BEST IN/ON THE <rank>` from the ROM's 6 x 8 thresholds (`0x800734C4`; TOWN, CITY,
  COUNTY, COUNTRY, U.S., WORLD, EARTH, UNIVERSE; the ROM's own phrase table at `0x80073480` picks `ON THE` only for
  `EARTH`, so it reads `IN THE TOWN`, `IN THE U.S.`, `IN THE WORLD`, `ON THE EARTH`, `IN THE UNIVERSE`),
  `RANK IN THE <rank>` on a new best, FINAL, NEXT/TOTAL. The results screen comes before `NAME ENTRY!`, which blinks
  there on a new best score and opens the initials entry on START.
  Per-stage best score and best rank are kept. A new best score on a stage lights `NAME ENTRY!` on the results screen;
  START then opens NAME ENTRY before moving on (UP/DOWN picks one of the 3 slots, LEFT/RIGHT cycles the glyph through
  `NAME_SET` - A-Z, 0-9 and `. ! ? - : '` -, X or START confirms, default `YOU`). The ranking's YOU row shows that name.
- Floating score popup and close camera: when a trick's cutscene ends (or is skipped), a gold popup (`150`, `200X2`,
  ...: the trick's own value, doubled at FAST, and the chain link from the second trick of a chain) floats up over the
  trick pad and fades (`pop_t`, `pop_bonus`, `pop_mul`, drawn in `hud()` through
  `world_to_screen()` and clamped to the screen) instead of a text banner. The camera rail follows the original's high
  quarter view: `gen_camera.py` anchors sit at about 940 back, 900 high, pitch 42 degrees and yaw offset 22 degrees
  (fallback in `rail_cam` 940/900/42/22); `chase_back_to()` pulls in up to 180 units (to 700 at most) when a prop is
  within 260 units of the camera. `stage_data.py`, the editor and `model.js` accept back 200..1200, height 120..1200,
  pitch 0..70, yaw -45..45.
- Ending and staff roll (`src/movie.c`, `ST_ENDING`): START on the last stage's STAGE CLEAR screen plays
  the played character's own ending film `MOV/ENDINGn.STR` (375 frames, 25 s; ENDING0..ENDING5 = Mr., Miss, Bruce,
  Pierre, D-M-?0, AIDOM; six different 3D scenes with XA audio), then `MOV/STAFF.STR` (1900 frames, 127 s, 3D staff
  roll with XA audio), then back to the title. START or a face button skips a film (after a 20-frame guard):
  skipping the ending goes straight to STAFF, skipping STAFF goes to the title. The
  in-engine finale (`ending_render`) stays as the fallback when `ENDINGn.STR` or `STAFF.STR` is missing: the mother domino falls in the dark factory and the hero walks out (170
  frames, `THE MOTHER DOMINO FALLS! / THE CHAIN RUNS THROUGH ALL SEVEN STAGES!`), then the played character's own
  tag over his or her colour with `CONGRATULATIONS!` / `THE END` and name / tagline (250 frames), then a credit
  crawl under the stars (`STAFF[]`, 27 lines, 848 frames). START skips (once to the staff roll, once more to the
  title); the last stage's song ("12 - C4") plays throughout; the title comes back at the end.
- Stamina drains while Dom runs and his body darkens; zero = GAME OVER. START spends one of the three continues
  and retries from the stage card; with none left it returns to the title. Up to 32 (NTILE) floor tiles a stage:
  the 1998 original's own tile sprites for every kind the original has, drawn with the original's gradient CLUTs:
  mint-green cross RECOVER (vanishes when used), pink diamond R RESET (wipes line and tricks, keeps score), blue
  chevrons ACCEL (flashing), orange zigzag DECEL (flashing), red target HINT (flashing). The sprites live in the
  original character sheet (`STAGE13/B1305.TH4`, right half = tpage 14, uploaded as `char_tex.bin` at VRAM
  832,0); their 5 CLUTs are row 25 of the original stage palette (`STAGE01/PALET01.BIN`, cols 8, 15, 6, 7, 24;
  exported as `tiles.bin` at VRAM 864,480). The other decoded kinds (STALL, DRAG, GOAL, JUMP, DROP, DRAIN) have
  no original sprite and keep a plain colour pad; no shipped stage uses them. Each new stage carries 8 planned
  tiles (recover, reset, accel, decel, hint; the library and toy store hints sit on their detour branches).
  Stages 2-8 floor art is dark so the white hero and the white dominoes stand out: room patterns x0.62/0.52, the road checker
  x0.58 with dark distance bands (road to 330, edge to 430 so the 300-unit lane stays on dark road) and darker ribbons
  (ca x0.44, cb x0.36, accent x0.50). Stage 1 QUICK MART is the exception (fortieth build): `theme_quickmart`
  returns `floor_flat: True` with `floor_dim` (0.90, 0.86) and the room floor is a dark wood parquet: flat planks
  painted in the palette's one wood tone C(132,92,52) with black seams (four plain plank boards: 4 horizontal,
  4 vertical, 3 horizontal with grain, 3 vertical with grain; road and edge strips in the same tone), no dither
  and no accent dots, so it reads as a wood room. The bright shop floor is gone. Room walls are 240 high (kerb
  walls at the slab edge).
  Every switch pad and every floor tile is snapped to the same 100-unit cell grid the dominoes stand on
  (`snap_part`: `cell_s` along the course, `cell_lat` to the lane columns) and drawn one cell wide (100x100):
  fortieth build: a floor tile is the original sprite alone (40 half = 80 x 80, bias -11, a white flash behind
  it when hit) and a switch pad is the flat state-colour square (44 half) with the gadget picture (36 half) on
  it; no rim, ring, glow or gem. Each one covers exactly one floor cell in a lane column; side tiles sit at
  lat +-200. The old floating gem over each floor
  tile is removed: the one-cell tile reads on the checker and no longer hides rows ahead.
- START pauses: `PAUSE!` with `RESTART Xn` / `RETIRE` / `EXIT` (UP/DOWN picks). START or CIRCLE resumes the run;
  OK (X / SQUARE / TRIANGLE / START) on EXIT resumes at once; OK on RESTART or RETIRE asks `ARE YOU SURE?  YES  NO`
  with NO picked first (LEFT/RIGHT picks, OK answers, CIRCLE cancels back to the rows). YES on RESTART spends one
  continue and opens the stage card; YES on RETIRE returns to the title. As in the original. HUD, as in the original,
  icons and numbers only (fortieth build): a green gem over a vertical chain of seven links top left (silver,
  turning orange then red when stamina is low; the links dim as the dominoes fall), the REQUIRED tricks as a
  row of round silver beads (gold = fired, orange = a domino arms it, grey ring with dark centre = open), the
  orange score with the small word `points` top right, and the domino tile with a yellow triangle and yellow
  piece count bottom right. The old dark panels, POWER bar and map are gone; the mini-map is off by default and
  OPTION has a `MINI-MAP OFF/ON` row (fifth row, OPENING sixth). `READY` flashes at the start of a run and
  `HURRY UP` when about 1000 frames (17 s) are left (measured on the original).
  Audio cues from the original's unused STAGE04 SE songs: `SE_READY` on the stage card confirm, `SE_GO` with `GO!!`
  when the READY beat ends (timer 50), `SE_HURRY` once per run when the day drops under 1000 frames, `SE_RANK`
  on the results only when a new best rank beats the old one (else `SE_CLEAR`), and `SE_NAME` when NAME ENTRY!
  opens.
  The day is 6000 frames at SLOW and 3900 at FAST (the original's FAST day is about 65% of the SLOW day). No message banners in play, in trick cutscenes
  or on tiles.
- Characters: Mr. Domino and Miss Domino 100% speed; Bruce +8% speed; Pierre -15% speed and faster breath drain;
  D-M-?0 +20% speed and slower breath drain. Unlocks as in the original: Bruce for beating the game, Pierre for
  County on all seven campaign stages + beating it, D-M-?0 for U.S. on all seven + beating it.
- AIDOM, the sixth character (character index 5, `tools/make_aidom.py`): the Domino Factory's own chrome machine and
  the extra hero that makes this sequel bigger than the 1998 original. He is Mr. Domino's shape (same 2x5 domino
  build, 182-unit slab with a raised front plate, antenna mast with a glowing orb, robot arms and legs) in a polished
  metal chrome ramp (16-colour CLUT at VRAM 768,480; his own 256x224 4bpp sheet at 832,256 = tpage 29): dark visor
  with two LED eyes, grille smile, two chrome forehead rivets (the old `AI` chip is gone), cyan divider bar, 5 LED
  pips, cyan hinge rivets. 92 vertices, 134 textured triangles (the mesh goes out as triangles only), 6 clips: stand 7,
  run 8, cheer 4, jump 7, stumble 8, result 1 (`anim_6.bin`). Stats: +25% speed (fastest), his day gauge never drains
  ("never tires"), and each fired trick gives him half the normal refund. Select tables: number 1 and 0, theme colour
  (120, 200, 235), tag `THE MACHINE - NEVER TIRES, HALF REFUNDS`. **Unlock:** Pierre and D-M-?0 both unlocked (so Mr.
  Domino, Miss Domino, Pierre and D-M-?0 are all in) opens AIDOM and the hidden stage 8 at once; nothing else is
  needed and the bonus stage has no rank. His chrome CLUT is packed `(b<<10)|(g<<5)|r` (PSX 15-bit 0bbbbbgggggrrrrr),
  and the slab's hidden `frame` front face is the last prim in the mesh so it never shows through the back at close
  range (`SELECT NUMBER`). His **back** is his own brushed-chrome plate (sheet `u 128..191, v 0..63`, `paint_back`):
  bright sky rows for the top pips, a dark horizon band behind the divider bar, bright ground-reflection rows for the
  bottom pips, a beveled rim, four corner rivets and two diagonal sheen strokes. The engine skips the `char_back_clean`
  remap for him (`char_back_clean = !aid` in `draw_character`, `idx != NCHAR - 1` in `draw_hero`), so the camera sees
  chrome from behind (SELECT NUMBER and the whole run) with `draw_back_pips` drawing his number pips and divider bar
  on top; the five original heroes keep the plain white back with pips.
- Hidden stage 8, BATTLEFIELD (`stages/stage08.json`, `STG8/FLR8.BIN, PRP8.BIN, S80-83.BIN, S8Y.BIN, PAL8.BIN`,
  loop 7872 units, 200 dominoes, eight switches: six required + two optional, 35 scenery props, ten rivals
  TEDDY..BALL, the play-room set): the bushveld bonus run that follows the Domino Factory once AIDOM is open. `STG8` art comes from
  `theme_battlefield()` in `tools/gen_stage_art.py`: checkered bushveld floor, sandbag walls, a watchtower, tents,
  a convoy truck, a gold mine headframe, village huts, an aloe, tall grass, a radio mast, an ammo dump and a
  `BATTLEFIELD` sign. The stage card reads `BATTLEFIELD - STAGE 8 - THE BUSHVELD BONUS RUN / HIDDEN STAGE: UNLOCKED
  BY THE FOUR HEROES / RUN THE FIREBASE RING PAST THE OLD GOLD MINE.`; its music is `BGM_ST7` (CD track 8, "12 - C4", the same as the last stage).
  With the bonus open, START on the factory's STAGE CLEAR screen opens the BATTLEFIELD card first and   the BATTLEFIELD's clear screen opens the ending; with it closed the factory goes straight to the ending.
- Save: one 8 KB block file `BASLUS-DOMINO2` on the memory card in slot 1 (`src/save.h`: magic DMN2, version 4
  for six characters and eight stages, stage, character, speed, lay mode, volumes, continues, unlock flags (6),
  per-stage best rank and best score for 8 stages, the 3-glyph player name (bytes 61..63), sum checksum at bytes
  64..67 over bytes 0..63; version 3 blocks (checksum at 60) and version 2 blocks (5 characters, 7 stages) still
  load with the name `YOU`, and version 2 leaves AIDOM and the BATTLEFIELD locked) written through the card's own 128-byte sectors (directory frame state 0x51, name at +10, XOR
  checksums; 64 data sectors at block*64). On the console it uses the BIOS card calls (`InitCARD`, `StartCARD`,
  `_bu_init`, `_card_read`, `_card_write`, `_card_info`); the host harness uses an in-memory card.
- The stages in this mirror now carry their own generated art sets (`tools/gen_stage_art.py`): stage 1
  FLR1/PRP1/S10-12/PAL1, stages 2-3 the same names with their number, stages 4-5 `STG4`/`STG5`, stage 6
  `STG6/FLR6,PRP6,S60-63,...`, stage 7 `STG6/FLR7,PRP7,S70-73,S7Y,PAL7`, stage 8 `STG8/FLR8,PRP8,S80-83,S8Y,PAL8`.
  Current routes (46th build, `tools/gen_routes.py`): Quick Mart 14400 + Stockroom Detour 5216; Toy Store 15200 +
  Shelf Climb 2976; Diner Kitchen 19200 (no branch); Video Arcade 16800 + Prize Corner Cut 3776 + High Score
  Loop 11232; Beach Boardwalk 20000 + Sand Ramp 4064; Train Station 20000 + Footbridge 3872; Domino Factory
  parts 6400, 7200, 7200 (three parts, no branches); BATTLEFIELD 6400 (no branch). Main loops are rounded with
  curved board cells; every branch leaves and rejoins on the main tangent through cubic entry/exit ramps with
  fillet corners, and the camera rail maps branch course position from fork to join so the view is continuous at
  every fork and join (see "Forty-sixth build" above and `docs/MR_DOMINO_2_FORK_COMPARISON.md`). The floor slabs
  and rooms are rebuilt for the current loops; scenery is placed beside each loop at least 450 units from every
  route on flat y=0 (53, 41, 48, 23, 48, 66, 12, 26 props). Stage JSON `"demo"` flags and the routes are editable
  in the stage editor. Stage 8 is the owner's hidden bonus level after his "Battle for Rhodesia" RTS idea (bushveld
  firebase ring, gold mine, huts, convoy truck); the Rhodesia project itself is not in this repository, so the
  battle art is a new bushveld theme here. The old six-stage overlay text below describes the original-asset source
  data kept in the tools and history. Courses, switch positions and intruder positions are still ours, apart from
  stage 1: `tools/overlay_dis.py` decodes the stage overlay `STAGEnn.BIN` (header, switch cells, floor boards,
  tile cells, props, actors, start, lane grid, camera-rail anchors; `--check`, `--json`, `--world`, `--tiles`,
  `--selftest`), and stage 1 now starts at the original's start (-1250, 0, -1750), puts its 5 switches at the
  decoded cells, all 30 of its tile cells (T1 s/lat) and its 24 scenery props at the overlay's world points
  (`scenery`: x, y, z, model, angle, variant; stages 2-6 hold their own lists too: 31, 38, 51, 33, 34 props;
  `draw_world()` draws them with the stage's prop file; the angle is `angle * 4096 / 360` as in the original,
  checked against the original's live prop records). The tile number is cell bits 19..22: 1 = accel, 2 = decel, 3 = stall (walker stops about 50 frames;
  the handler zeroes the pending/banked chain points 0x3ff4/0x3ffc), 14 = drag (about 30% speed for about 45
  frames), 15 = goal (the original's lap end: stop, fade, restart at the start cell; a marker in our rules),
  all measured from the original's frame trace; the 8 overlay anchors are the camera rail, not tiles.
  `overlay_dis.py` also decodes
  STAGE02..06.BIN (`--check` OK for all six: switches, floor boards, tile cells, props, actors, starts, lane
  grids; `--grid` prints lane nodes with `next`/`branch`); their headers differ (scores only for stages 1, 3,
  4; STAGE05 has no header score stubs; STAGE06 tile values 6/7/8 are not decoded). STAGE06 holds three
  sub-stages: three start calls (maps 0, 10, 20), three settings blocks and three lane grids (15, 4 and 16
  nodes; 6, 4 and 7 anchors). Overlay Y is Y-down (world y = -overlay y) for lane nodes, props, anchors and
  starts. Board origins are measured for stage 1 only (`BOARD_ORIGINS`); another stage derives the origin of
  each start board from its start cell (`X0 = x - 100*col`, `Z0 = z + 100*row`). The actors are animated prop ids,
  not the obstacle. The obstacle (jama) code in STAGE01 is a task of 4 slots (speed 370, shown position 0x800d61a8);
  measured in the original: it walks 1950..2150 in 100-unit legs of 7 steps (one step every 2 frames, 100 units
  in 14 frames), holds 16 frames at 2050 and at 1950, and moves only while the walker's board cell is within
  100 units. The stage intruder positions still stay ours. A board
  cell is 100 units wide, `world_x = X0[map] + 100*col`, `world_z = Z0[map] - 100*row`, with the 11 map origins
  in `BOARD_ORIGINS` (measured from the original in pcsx_rearmed; a lap with D-pad LEFT / RIGHT steering visits
  every map). The switches are (s, lat) 2496/100, 6272/50, 8480/50, 12800/75, 15200/281 on the course; the
  intruder position is still ours. The stage data lives in `stages/stage01.json`..
  `stage06.json` (card text, loop, assets, props, tricks, tiles, intruder, ranks, rivals); `tools/make_track.py`
  builds `src/tracks.h` from the JSON loops and `tools/stage_data.py` builds `src/stages.h` (STAGES, STn_GAD,
  STn_TILE, STn_SCEN, OBS, RANK_THR, RIVAL_NAME, RIVAL_SCORE, RANKWORD). Both validate the JSON and both have
  `--check`, which the host test runs (together with `overlay_dis.py --selftest`).
- Stage data, asset loading (textures, palette, floor `FLRn.BIN`, props `PRPn.BIN`, height grid / `T2_Y`..`T6_Y`
  from `src/tracks.h`), VRAM layout and the disc folders `STG4/`..`STG6/` are as before.
- Sound effects: the original's SE bank on SPU (27 sequences, 29 samples, 86,176 B at 0x4000), scaled by the SE
  bar: menu, countdown, lay, arm, bump, chain scale, trick, STAGE CLEAR, GAME OVER.
- Music (`src/main.c`, SPU ADPCM stream): the owner's seven MP3 songs (in the repo root) are the game's music
  (the owner's own picks, not the 1998 disc's soundtrack). They are raw PlayStation SPU ADPCM in the data track,
  in `MOV/MUSIC.VAG` (`<file name="MUSIC.VAG" type="data">` in `iso.xml`, in the `MOV` folder): each 4,096-byte
  mono chunk is 256 ADPCM blocks (28 samples each = 7,168 samples = 0.16254 s at 44,100 Hz), and each sound chunk
  is 4,096 B left + 4,096 B right = 8,192 B = four 2,048-byte CD sectors; the last block of each channel chunk
  carries loop flag 0x03. `tools/make_music.py` converts the MP3s to 44.1 kHz stereo WAVs in
  `build_assets_local/music/`, encodes each with `tools/vag_encode.c` (its own SPU ADPCM encoder) and
  concatenates them into `MUSIC.VAG` (57,188,352 B, 27,924 sectors), writing `src/bgm.h` (`BGM_TRACK`,
  `BGM_OFF`, `BGM_SECT` per BGM id). The disc has eight tracks: track 1 is the data track (with `MOV/MUSIC.VAG`)
  and tracks 2..8 are the seven songs again as CD-DA audio (`iso.xml` tracks `t2_stage1`..`t8_c4`; the 44.1 kHz
  WAVs); the `.cue` is 347 B. In `src/main.c` a 64 KB RAM ring holds eight chunks; `bgm_feed()` reads up to six
  chunks (24 sectors) at a time with ordinary `CdRead` 2x data reads (`CdlModeSpeed` only, no `CdlModeRT`/
  `CdlModeSF`) and refills when two chunks are free. Voices 20 (left) and 21 (right) play the stream at 44,100 Hz
  from two 8 KB SPU buffers at 0x30000; an SPU interrupt (`IRQ_SPU`) moves the next chunk into the other buffer
  and points both voices' loop address at it (`DMACallback(DMA_SPU)` re-enables the interrupt after the DMA). The
  IRQ address sits one 16-byte ADPCM block into each buffer (not at the loop address), which avoids an
  immediate false IRQ at key-on in pcsx_rearmed when the IRQ address equals the loop address. The stream never
  calls `CdlPlay` and never uses CD-XA decoding, so the music plays with CD-XA decoding off and CD audio off;
  the CD-DA tracks are kept only to give the complete 300+ MB disc. Mapping: stage 1 QUICK MART =
  `05DrugWorshipersfeaturingGoreElohim-Music (Cover)`, stage 2 = `06ImEvilPK (Cover)`, stage 3 = `Chainsawz`,
  stage 4 = `Dreamin`, stage 5 = `Sativa inhale`, stage 6 = `Sativa rollercoaster-rebalanced-`, stage 7 DOMINO
  FACTORY (last stage) = `12 - C4`; `12 - C4` also plays on the opening, title screen, menu / OPTION / select
  screens / ranking / how to play / memory card, the ending and the hidden BATTLEFIELD (stage 8). The results
  screen keeps the song of the stage that just ended (same BGM id, so the stream plays on); GAME OVER fades the
  voice volume down over 45 frames and then parks the voices on the silent dummy sample. When the stream reaches
  the song's last chunk (`BGM_SECT` in `src/bgm.h`), `bgm_next_sect` wraps to 0 and the ring keeps feeding from
  the top of the same song, so the loop is seamless and does not depend on the CD drive position. The SOUND
  MIXING BGM bar sets the left/right voice volumes (bar x 0x3FFF / 10, default 8); voices 20/21 have volume only
  on their own side. `bgm_hold()` stops and cancels the stream around a disc data read (and around each film);
  the next `bgm_tick()` restarts the wanted song. Checked from captured emulator sound (`--audio out.wav` with
  `ds/tools/emurun.py`, pcsx_rearmed with `pcsx_rearmed_noxadecoding=enabled,pcsx_rearmed_nocdaudio=enabled`):
  the title audio starts at 2.968 s and matches `t8_c4.wav` from source 0.000 s (waveform correlation 0.99 at
  start, 0.5 s and 1.0 s); the Quick Mart song matches `t2_stage1.wav` at 1:1 speed (correlation 1.00 at output
  30 s, 36 s and 42 s); a 200 s gameplay run consumed 1,096 chunks with `bgm_underrun` 0, and a 183 s attract run
  consumed 1,029 chunks with `bgm_underrun` 0. The eight films are in `MOV/` on the disc: `OPENING.STR`,
  `ENDING0.STR`..`ENDING5.STR` and `STAFF.STR` (see the opening and ending bullets above); the films use the XA
  path (XA file 0, channel 0 inside each `.STR`), so the films are silent when XA decoding is off. The old XA
  streams (`STR/COMMON.STR`, `STR/STAGE.STR`) are no longer on the disc.
- All text is the original-style 5x7 block font with outline (`GFONT`, `big_text`, `mat_bg`, `front_logo`).

The real-asset disc is the owner's private copy (it carries the original's models, textures, animation and
splash): `downloads/private_real_build/mr_domino_2.bin` + `.cue` in the workspace, gitignored, never in the repo
or a ROM pack. Without the disc assets only the host test (`ds/tests/test_domino2.js`) builds. The current disc was
rebuilt on 29 December 2026 from the eight stages, the eight films, the drawn title picture and the seven
songs (`build/mr_domino_2.bin` in `downloads/private_real_build/` 287,995,344 B, 122,447 sectors) with PSn00bSDK
0.24, including look-and-feel steps 1-7: whole-lap domino stocks, the original's buttons, speed-scoring rule,
pause dialog and day clock, the intruder reel-and-shove hit, the AIDOM visual fixes and chrome back, the pips
riding the animated back, Bruce's horn tips tapered to points, the alternate routes rejoining before the start
line and the per-route bump, the six 3D endings and the 3D opening and staff roll, the rotating attract demo,
the READY/GO/HURRY UP/RANK/NAME audio cues and the route variety pass (chicanes, raised sections, side lanes),
md5 `0deea322ef3605d58db6ab7274bcdf1e`, rebuilt again with the original-layout title screen and its Mr. Domino-shaped sticker: see the twenty-third build note below);
it has no debug keys and boots in pcsx_rearmed to the NOTAREAL title and the attract demo (pcsx_rearmed cannot
display MDEC video, so the films were checked by decoding them with ffmpeg instead).

## Creating your own stage (no-code editor)

A standalone stage editor lives in `editor/`: open `editor/index.html` through a static HTTP server (for
example run `python3 -m http.server` in the repo root and browse to
`games_source/mr_domino_2_psx/editor/index.html`). It starts with the seven current stages loaded. Pick a tool
on the left, then click the course map to place:

- required and optional trick switches (gold/blue);
- every floor tile kind: recover, reset, accel, decel, hint, stall, drag, goal, jump, drop and drain;
- the intruder patrol obstacle (click its start, then its end on the loop);
- branch routes (click the fork, then the join, then edit waypoints, side, fillet and heights);
- scenery props (set the prop model number).

The right inspector edits every field of the real `stages/stage*.json` schema: switch names/s/lat/prop/refund/
required, tile s/lat and jump/drop/drain landing fields, loop shapes and waypoints, lane width, heights,
multi-part stages of up to three parts, stage card text, supply, needed tricks, ranks, rivals, assets, prop
and floor files, music and thumbnails. Undo/redo, live validation and Fit view are in the toolbar.
**Export stage JSON** downloads `stageNN.json` for `stages/`; **Load stage JSON** opens an exported file back
into the editor; **Copy JSON** copies it to the clipboard. After exporting, put the file in `stages/` and
regenerate `src/tracks.h` and `src/stages.h` with `python3 tools/make_track.py` and
`python3 tools/stage_data.py`, then rebuild the disc as below. `python3 tools/make_editor_data.py --check`
verifies the editor's bundled stage data; `python3 tools/make_editor_data.py` refreshes it after stage edits.

## Building

Needs PSn00bSDK 0.24 (the prebuilt Linux zip, which carries the mips toolchain and mkpsxiso) plus `cmake`,
`ninja`, Python 3 with Pillow (for the splash) and the original disc extracted to a folder. The eight films are
made by `tools/make_movies.py` (scenes drawn by `tools/render_movies.py`, a pure-Python 3D renderer that
loads the real hero meshes from the local asset builds) into `build_assets_local/mov/` (needs Pillow, `ffmpeg`
and `psxavenc`: `PSXAVENC=/path/to/psxavenc PSXAVENC_LIB=/path/to/ffmpeg/lib python3 tools/make_movies.py`);
the CMake configure stops with an error if any of the eight `.STR` files is missing.

```
python3 tools/export_assets.py <extracted disc dir>   # real assets from the owner's disc (never committed); also
                                                      # writes se.h + se_bank.bin (tools/make_se.py), splash.bin,
                                                      # and runs tools/make_aidom.py (AIDOM) and tools/gen_stage_art.py (own art for all 8 stages)
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake \
      -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release
cmake --build build                                   # build/mr_domino_2.bin + .cue
```

The owner's handheld opens the `.cue` from `roms/PSX` with the PlayStation core (pcsx_rearmed).

Twenty-third build (29 December 2026, title screen in the original's own layout with the real game model): the owner: the quiff cover "does not look like the character from the game" and has "all this extra stuff"; it is "like some gray headed Donald Trump hairstyle looking Domino" and the title must "look like a sequel of the original not a reimagined version of the game". Captured the original disc's own title screen in pcsx_rearmed (flecked tan paper board, torn green zigzag band, white bubble logo top left, blue-white torn sticker top right, the white domino mascot bottom left, red `PRESS ANY BUTTON!!`, small credits) and rebuilt the title to match it as a sequel: `tools/title_art.jpg` deleted; new `tools/make_title_char.py` renders the game's real Mr. Domino model (hero mesh + `char_tex`, clip 0 frame 0, white/grey palette, flipped quiff up-left) to `tools/title_char.png`; rewritten `tools/make_title.py` draws the board, band, Mr. Domino-shaped sticker with `BACK FROM THE BONEYARD`, mascot, `NO ONE CAN STOP / Mr. DOMINO 2` logo (gold 2), small gold `BACK FROM THE BONEYARD`, `PRESS ANY BUTTON!!` and credits at 4x (credits at 1:1) into 320x240 15-bit `titlebg.bin`; the owner then asked for the sticker to be the character shape with `BACK FROM THE BONEYARD` in place of `NO ONE CAN STOP MR. DOMINO 2`; `tools/export_assets.py` runs `make_title_char.py` then `make_title.py`; `src/main.c` title `BEST n` sits bottom right (`bub_text(246, 227, ...)`). Checks: host harness ALL OK; `node ds/tests/test_domino2.js` 662 pass; `node ds/tests/test_domino2_editor.js` 113 pass; PSn00bSDK 0.24 build OK: later the same day the owner asked for the top-right sticker to be in the shape of Mr. Domino with `BACK FROM THE BONEYARD` on it (done, see the sticker note above): final `mr_domino_2.bin` 287,995,344 B, md5 `0deea322ef3605d58db6ab7274bcdf1e`, cue md5 `35afa183aa23743bdf486cf44bc450d8`; copied to `downloads/private_real_build/` (gitignored). Seen in pcsx_rearmed: the title shows the real character, logo, Mr. Domino-shaped sticker with `BACK FROM THE BONEYARD`, prompt and credits. Not seen: the RG DS Plus, `BEST n` with a non-zero score, sound by ear, the tiny sticker text on real hardware.

Thirty-sixth build (30 December 2026, stages 2-8 seen in the emulator, the campaign run to the ending by the test bot, and the staff roll film title fixed): continuing the look-and-function work, the current disc was run in pcsx_rearmed with look-only builds (source patched in place for the captures, then restored; no game change): one rotated the title attract demo through all 8 stages (including the hidden BATTLEFIELD), one drove the demo with the host harness's own test player (`bot_pad()`), and one jumped to `ST_ENDING`. Seen: stages 2-8 each draw the golden band ribbon on top of their own floor with kerbs, chevrons, pads, tiles, props and dominoes - TOY STORE (blue floor, toy shelves), DINER KITCHEN (red/teal checker floor), VIDEO ARCADE (dark floor, neon shapes), BEACH BOARDWALK (starry sand, BOARDWALK sign), TRAIN STATION (orange/brown station floor), DOMINO FACTORY (machinery, conveyor) and the BATTLEFIELD play room (green star floor, toy blocks); the test-bot campaign cleared all seven stages (results screen `CLEAR STAGE!!` with PLACE / TRICKS 5/5 / DOMINOES LEFT BEHIND / NUMBERS LEFT / FINAL / NEXT STAGE, then the NOW LOADING!! stage card, READY, GO!!, trick popups seen across the runs: 150, 100X2, 120X4, 200X2, 250X3, 120X5) and played `ENDING0.STR` and `STAFF.STR` to the title. The bot runs play as the title demo (`attract = 1`), so best score, rank lines and NAME ENTRY are skipped as designed (the host harness covers those). Bug fixed: in `STAFF.STR` the first credit line, the double-size bubble title, was about 330 px wide and ran off both sides of the 320-pixel picture; `tools/render_movies.py` now holds the title as two double-size lines (`*NO ONE CAN STOP`, `*MR. DOMINO 2`, 178 and 142 px) and has `staff_fit_check()` + `--check` (guarded by a new check in `ds/tests/test_domino2.js`). The film was regenerated from the owner-local assets (1900 frames, 126.7 s, 42.31 MB, `build_assets_local/mov/STAFF.STR`, not committed) and the disc rebuilt: `mrdom2.exe` md5 `c3ded075bfee6f7cd2dd771272b8cac0` (same EXE), ISO 323,197,728 B md5 `b0426145df61b4ee38419c74dce91b39`, cue md5 `f9ced73d31e13a5d94bcf2523724efdf`, zip 280,345,548 B md5 `9b72d799164b2789cd02bf7dcbe40280`, copied to `downloads/private_real_build/`. New shots: `shots/mr_domino_2_stage2_toy_store.png` .. `mr_domino_2_stage8_battlefield.png`, `mr_domino_2_results_clear.png`, `mr_domino_2_stage_card_toy_store.png`, `mr_domino_2_ending_film.png`, `mr_domino_2_staff_credits.png`. Checks: host harness 734 pass 0 fail; real ISO boots with no keys (NOTAREAL splash frame 60, title 150-1200). Not verified: the owner playing the campaign by hand, the RG DS Plus, sound by ear.

Thirty-fifth build (30 December 2026, the golden course band drawn on top of the floor as one ribbon, and the rule-zone band made lane-wide): the owner asked whether the sequel is any closer to looking like a real game and working as it should. Running the current disc in pcsx_rearmed through the whole flow (splash, title, menu, SELECT CHARACTER / NUMBER / SPEED, NOW LOADING!!, READY / GO!!, the Quick Mart run, PAUSE!) the front end and the pause screen read as the original's series; in play, the golden band from the thirty-third build was drawn BEHIND the floor slab (band at ordering-table bias 0, floor props at +14): cream aisle tiles and grey rooms showed through the gold as holes and streaks, and the 100-unit band quads left wedge gaps at bends. `src/main.c`: new `draw_floor_quadw()` draws a flat floor quad from four world corners; the band is now one ribbon per route whose corners are the track's own lateral points at s and s+100 (shared by neighbours, so bends have no gaps) at `ZB_BAND` (-4); kerb strips at `ZB_KERB` (0, behind the gold); chevrons at `ZB_CHEV` (-5); the floor slab moves from bias 14 to `ZB_FLOOR` (60), so the floor no longer wins the depth order over the band or the markers (-6 .. -12); the stack is defined once above `draw_floor_quad`. Also fixed: the stage rule zone drew 100 x 100 tiles every 200 units instead of a band (its half-length went to `draw_floor_tile` as the size), so the FREEZER lane read as scattered blue squares; it is now a lane-wide, 200-long band (`draw_floor_quad` with `hw` and `hs`). Seen in pcsx_rearmed: a continuous golden road with dark kerbs, forward chevrons, the recover/reset tiles, step pads and the blue FREEZER lane band on top of it, dominoes and Dom over it (`shots/mr_domino_2_band_clean_go.png`, `mr_domino_2_band_clean_run.png`, `mr_domino_2_band_clean_turn.png` from the keyed run, and `mr_domino_2_freezer_zone_attract.png` from the no-key attract run at frame 8600). Known: at the tight Quick Mart corner (frames about 4300-4450) the bend's inner kerb runs across the gold as a thin brown line; it did not move when the kerb bias changed from 0 to 40 (and 40 broke the kerb into dashes), so it is the kerb of the bend in front of gold further back, not the layering. Checks: host harness 733 pass 0 fail; `mrdom2.exe` md5 `c3ded075bfee6f7cd2dd771272b8cac0`, ISO 323,197,728 B md5 `decdfa25bb55b54886f916e301079540`, cue md5 `f9ced73d31e13a5d94bcf2523724efdf`, zip 280,333,893 B md5 `f97f9a88e24fee86a33eeb3b724cca8b`. Not verified: stages 2-8 in the emulator this turn, RG DS Plus, sound by ear.

Thirty-fourth build (30 December 2026, acceleration tile matched to the recompiled original): after the DominoRecomp deep dive (`docs/DOMINORECOMP_DEEP_DIVE.md`) the recompiled C of the original showed the acceleration tile (cell tile id 1) sets 20 ticks of the fast score state (`0x800B2E98 = 20` at `0x80019B24` kind 1, timer at `0x8001B68C`): fast speed for about 40 frames and +3 a tick = +60 points, with no lump. The sequel had `fast_t = TILE_TIME` (150 frames), a one-off +100 and a `SPEED BONUS +100` popup (+325 in all). Fix in `src/main.c`: `ACCEL_TIME 40`; `TK_ACCEL` sets `fast_t = ACCEL_TIME`, banner `SPEED UP!`, no `score_add(100)`; the `tile_pop_t` popup is removed; `TILE_TIME 150` stays for the deceleration tile. The same pass checked the main-EXE score, speed-score, trick payout and clear-bonus code and the stage-1 score clear against the original: they match except the clear-bonus formula, which is still open. Checks: `node ds/tests/test_domino2.js` 733 pass 0 fail (new checks: the burst is 40 frames; the whole burst pays exactly 60 points; three bot loops 2500 -> 3200 frames; the stage 8 branch test skips the play-room dart frames); PSn00bSDK 0.24 build OK: `mrdom2.exe` 970,752 B md5 `88fb64c45bbfdb79b1e2862f3d42ef69`, ISO 323,195,376 B md5 `894dfbd05284fb6d93edbab6b6419241`, cue md5 `e1f68d38508cc891c8458f4a52e7fb9d`, zip 280,333,150 B md5 `7514b2b507f1ef3fc18c6bfedbb350cb`, copied to `downloads/private_real_build/`. Not seen: the change in pcsx_rearmed or on the RG DS Plus (host harness only).

Thirty-third build (30 December 2026, the course drawn as a track, like the original's lit strip): the owner said the floor on the path looks the same as the floor in the rest of the store, so the game reads as an open world and he cannot tell where the path goes or which way he is heading; he also said the original has to be played with the lay button held to see the real course. I ran the original in pcsx_rearmed with the stage-1 menu script and CROSS held from frame 8400: the walker lays one white domino per step in a line behind him, and the course is a bright lit strip of floor on a darker floor (`shots/orig_events/orig_play_band_8300.png`, `orig_play_lay_8600.png`, `orig_play_band_9500.png`). Fix in `src/main.c` `draw_world`: at the top of the world, before the rule-zone and the floor, the course is drawn as a golden band (two alternating tones, 100-unit segments, half width = the lane) down the centre line of route 0 and of every branch, with a dark kerb quad on each side and a dark chevron every 400 units whose point faces the direction of travel; pads, floor tiles, the rule-zone tint and the dominoes keep their nearer zbias and draw on top. Camera and floor models are unchanged. Checks: `node ds/tests/test_domino2.js` 731 pass 0 fail (drawing only, no rule change); PSn00bSDK 0.24 build OK: `mrdom2.exe` 970,752 B md5 `5c168c559598948eef8337f8230e80ab`, ISO 323,195,376 B md5 `738e41dc5dc24e848f7747a008a8b7d5`, cue md5 `e1f68d38508cc891c8458f4a52e7fb9d`, zip 280,304,790 B md5 `f2b0ac56c7c94503e93709cdd0a406f4`, copied to `downloads/private_real_build/`. Seen in pcsx_rearmed (Quick Mart, same key script): the trail of white dominoes and the walker now sit on a golden band with dark kerbs that runs round the shelves (`shots/mr_domino_2_track_band.png`); the walker view looks straight down the band with the chevrons pointing ahead (`shots/mr_domino_2_track_view.png`). Not seen: the band on stages 2-8 and on branch forks (same code path, not captured), the RG DS Plus, whether the band looks right on the light store floors of the later stages.

Thirty-second build (30 December 2026, trick payout from the original's own score stubs: per-trick value and FAST double, popup shows the value with its chain link, payout and popup at the cutscene end): after the original disc study (docs/MR_DOMINO_ORIGINAL_EVENTS_ATLAS.md) the owner asked to fix Mr. Domino 2 with what was learned. What the original does (overlay stub 0x800c2034, RAM trace): a pad pays its own value K (100/120/150/200/250), doubled when the speed mode in 0x800a5248 is FAST and times its link in the chain; the score and the popup (`K` or `KXlink`) come when the cutscene ends and the view is back on the course (attract reel: pool 150 -> `300`, score 365 -> 666; card house 200 -> `400` then `400X2` for 800, score 706 -> 1506; forced player run: score 100 during the cutscene, 200 with the `100` popup when it ends). What the sequel did wrong: the popup text was `g->val * chain_tricks` with the chain link printed again while the score added only `g->val * chain_tricks`, FAST paid no double, and `pop_t = 48` started while the 160-frame cutscene still held the camera on the gadget, so the popup was never seen over the course. Fixes in `src/main.c`: at the fire the trick books `base = val * (speed_sel ? 2 : 1)`, `cut_pay = base * chain_tricks`, `pop_bonus = base`, `pop_mul = chain_tricks`, `pop_t = 0`; `cut_finish()` (natural end or START skip) adds `cut_pay` and sets `pop_t = 48`; when the cutscene links to the next marked domino (`cut_link >= 0`) it sets `chain_hold = 40`: `update_chain()` holds the chain head, the chase view holds on the pad that fired (`flat = gad[cut_g].lat * 10 / 6`) while the popup floats, then the next row drops (or, if the link target was already flattened by the previous row, the chain walks on to it) and the next trick fires; the hold applies to every valid link; `chain_link()` now takes any marked domino the chain has not hit yet (`!dom[j].hit`, so a row the hold flattened still counts as the next target). Each hold also adds 40 frames to the TIME ATTACK clock. Checks: `node ds/tests/test_domino2.js` 731 pass 0 fail (new checks: no popup during the cutscene, no points while it plays, popup and payout at the cutscene end, START-skip still pays, combo `vX2` after the popup hold, FAST tricks pop and pay twice the SLOW value, and a three-pad BATTLEFIELD chain whose second cutscene links to a domino its row already flattened still holds the view for the popup before the third trick fires); PSn00bSDK 0.24 build OK: `mrdom2.exe` 970,752 B md5 `09e8cd16b6336376528e4ca59a80e067`, ISO 323,195,376 B md5 `2a00ad1ffb0c756376082d1ddba0a96c`, cue md5 `e1f68d38508cc891c8458f4a52e7fb9d`, zip 280,305,860 B md5 `b1e0363dae33af2a71dd2b5f3cb4d326`, copied to `downloads/private_real_build/`. Seen in pcsx_rearmed (HLE BIOS, Quick Mart, START menu presses then CROSS+UP held): the first trick fires (white flash, score 1021, stock 24 at the refund), the 160-frame cutscene plays with no popup, the view returns on the SODA TOWER pad with the gold `150` over it (score 1636, shot `shots/mr_domino_2_trick_popup_150.png`), 40 frames later the second trick's cutscene starts (~frame 6688), and at ~frame 7056 the view returns on its pad with `200X2` over it (score 2075, stock 52, shot `shots/mr_domino_2_trick_popup_200x2.png`); the third trick's cutscene starts at ~frame 7264. Not seen: a FAST run in the emulator (host harness only), the pad popup up close on the RG DS Plus, stages 2-8.

Thirty-first build (30 December 2026, title and opening-film hero: clean face): the owner saw the live title hero and said dots were over Mr. Domino's face. The title and the opening film draw the real hero with draw_hero() and put his domino number on the back plane with draw_back_pips(); from the front (title yaw 804, opening film yaw 640-880) that plane lies over the figure, so the top-half pips (local y 144-173) landed across the face. Now draw_hero() sets pips_low_only when the yaw is under 1024 (seen from the front): only the belly half of the number and no divider bar are drawn, so the face stays clean and the number sits on the belly as on the original's title; back views (yaw 1024 and up: opening-film back shots, other heroes, the run, select and results) and the intruder (pips off) are unchanged. Checks: host harness 711 pass 0 fail; PSn00bSDK 0.24 build OK (`mrdom2.exe` 970,752 B md5 `0151b65bc9d619580964538341262228`; ISO 323,195,376 B md5 `446c5051e67f44ad6db274965e1356cf`, cue md5 `e1f68d38508cc891c8458f4a52e7fb9d`; zip 280,332,221 B md5 `ec8f52a244af4fd40eb61058ee562fcc`). Seen in pcsx_rearmed on the title (frames 120-400, no keys): the hero's face shows only the eyes and the smile, the pips sit on the belly. Not verified in the emulator: the opening-film front shot (it shares the same yaw rule), RG DS Plus.

Thirtieth build (30 December 2026, owner playtest fixes: floor tiles in the lane, reset feedback, line gaps, first-domino marker, tile animation): after playing the shipped disc the owner reported that the reset tiles did not work, that he could not tell when he was coming back to the start of his line, that the tiles could not be seen and that they had no animation. Causes found and fixed data-first: (1) every off-centre floor tile was authored at lat +-150 in `stages/stage01..08.json`, and `snap_part()` (`cell_lat()`) snaps tile latitudes to whole 100-unit cells, so the reset, decel and recover tiles sat at lat +-200 - the very edge of the 220-wide lane, half outside it - and the tile reach (`TILE_SIDE` 60) only fired for a rider at |lat - 200| < 60; the tiles now sit at lat +-100 (one cell beside the domino rail, inside the lane) and `TILE_SIDE` is 75, so the Quick Mart reset tile at s 7104 fires for a rider on its side and not for the centre lane; `tools/stage_data.py` and `tools/make_editor_data.py` regenerated `src/stages.h` and `editor/stages-data.js`; (2) the chain gap was the straight-line distance between neighbouring dominoes (`MAXGAP` 220): at fast speed a skipped cell plus a lane change made a 224-unit chord and broke the line (9 false gaps in a steered fast lap), so the gap is now the run distance between the two lays (`dom[].us`, `MAXGAP` 180: laying every 8 frames at fast speed is 132 apart in run distance, up to about 150 measured with steering, while a 15-frame lay pause at fast speed is 247 and stops the chain); (3) READY/GO were drawn from `timer`, which an uncleared chain (`chain_end()`) and a pause resume both reset to 0, so READY/GO replayed after every fall (the owner's photo showed READY at 1491 points); the banners now run on their own `run_intro_t` counter that only `start_part()` resets; (4) a returning rider in the wrong lane passes the first domino and nothing happens: a gold bobbing gem now marks the first standing domino (`ST_RUN`), and coming round outside its lane shows `STEER INTO THE LINE!` (only when `dl > BUMP_LAT`, so a bump in the right lane shows no hint; the text fits 320 px); (5) tiles were static and the white dominoes washed out on the pale floors: every floor tile now has a dark cell rim, a pulsing rim in its kind colour (recover green, reset pink, accel blue, decel orange, hint yellow) and a bobbing gem above it, the rim flashes white when a tile fires (`tile_hit_t`, decremented in `game_frame` so the flash also runs through the chain and its cutscenes), tile triggers announce themselves (`STAMINA FULL!`, `LINE RESET!` with `SE_FAIL`, `SLOW DOWN!`; drawn as a centred banner in `hud()`), trick pads have a bobbing gem (red required, cyan optional, green armed), and every domino gets a dark foot shadow. Left as they are (checked, not changed): the day length and stamina drain, and the freezer lane (60 % speed, double drain) are the existing balance, not bugs. Checks: host harness 711 pass 0 fail (12 new checks: READY is not replayed after an uncleared chain nor after a pause resume; the reset tile sits at lat 100, fires in its lane with the LINE RESET! banner and does not fire in the centre lane; a fast line with lane changes has no false gap; a 15-frame lay pause at fast speed is a real gap; coming round in another lane shows STEER INTO THE LINE! and the line stays standing; a bump in the right lane shows no steer hint); `node ds/tests/test_domino2_editor.js` 144 pass 0 fail; `node ds/tests/test_domino2.js` 711 pass 0 fail; PSn00bSDK 0.24 build OK (`mrdom2.exe` 970,752 B md5 `ee48c4c6c8eb4ab764bc35535cc5d07c`; ISO 323,195,376 B md5 `adfdf39636fdcd48c99b5d9bbd4a9bed`, cue md5 `e1f68d38508cc891c8458f4a52e7fb9d`; zip 280,330,759 B md5 `74d58bf78128760460729844b811e945`). Seen in pcsx_rearmed on the disc built just before the last two logic fixes (`MAXGAP` 180 and `run_intro_t`, nothing drawn changed) (Quick Mart, held CROSS+UP from the run): tiles with rims and bobbing gems, the gold gem over the first domino, domino foot shadows, `STAMINA FULL!` on the first recover tile, `SPEED BONUS +100` on the accel tile, the freezer lane cue, the line falling at the bump with no READY replay and no stray hint, then the first trick cutscene and the run continuing. Not verified: a reset-tile hit in the emulator (host checks only; a scripted steer did not line up), the RG DS Plus, sound by ear, stages 2-8.

Twenty-ninth build (30 December 2026, the audit's 26-item sequel pass implemented): the code, data and art for all items of `docs/MR_DOMINO_2_SEQUEL_AUDIT.md` A1-A10, B1-B10, C1-C6, done data-first (stage JSON -> `tools/stage_data.py` -> `src/stages.h` -> `src/main.c`). **New rules (A):** each stage carries a `rule` object (`kind`, `s`, `len`; at top level for stages 1-6, in each part for the multi-part stages 7-8): FREEZER (a 1600-unit lane zone where Dom's speed is cut), LIFT (lifts Dom 200 units over the zone), SPILL (steering slips), MIRROR (steer swapped every 300 frames), TIDE (slows Dom 20 % in the window and drags him to the lane centre with steering off), TIMETABLE (hazard windows), CONVEYOR (a zone that drags the walker sideways), PLAYROOM (a spinning toy that rolls down a lane and reels Dom); each spatial zone draws its tinted 200-unit band and the HUD shows a rule cue. A1/A2/A10: per-stage domino supply 88/112/126/132/140/150/150/130, trick refunds 16-46 and trick values 100/120/150/200/250 in the JSON, retuned rank thresholds and rival tables, stage 8 rivals renamed to the play-room set TEDDY..BALL. A4: each gadget has an `fx`/`fa`/`fb` reaction; 11 of the 12 FX kinds are used (topple, spin, slide, burst, rise, swing, shake, flip, press, roll, hop; pour unused). A5-A9: AIDOM's day gauge never drains and his trick refund is halved, Bruce unlocks only for heroes 0/1, pause RESTART spends a continue (`RESTART X0` is dim at zero), TIME ATTACK mode and the BATTLEFIELD extra mode (`BATTLEFIELD` dressing and scoreboard, `TIME ATTACK` row and per-stage best times). Save format v5: `btn[5]` button assign at 68-72, `ta_best[8]` at 76-107, checksum at 108-111; v2-v4 cards still load. **Presentation (B):** B1 new bubble/small font atlas `build_assets_local/font.bin` (`tools/make_font.py`: 256x256 4bpp at VRAM 960,0, `FONT_TPAGE 15`, 8 CLUTs at 784..911/482, 16x20 headings, 16x16 body; the 5x7 `hint_glyph` stays for the bottom hint line), UVs clamped to 255; B2 NOW LOADING and stage card show the live darkened course with the stage name, story line, blurb and hint (not the original's prop-disc panel); B3 HUD hidden on NOW LOADING and PAUSE, pause hint above the band; B4 `tools/gen_stage_art.py` art pass for stages 2-8 (room boards, authored props, richer floor/tiles, painted trick pads, gadget pictures); B5 painted trick pads in stage materials; B6 title hero moved back below the subtitle with `PRESS ANY BUTTON!!` under his feet; B7 boot memory-card notice restyled as a torn-paper dialog (kept as a dialog, no 3D Dom); B8 films rebuilt (`OPENING.STR` 600 f / 40 s, `ENDING0..5.STR` 375 f / 25 s each, `STAFF.STR` 1900 f / 127 s); B9 `BGM_TRACK` maps each stage to its own song (stages 1-8: tracks 2, 6, 4, 3, 5, 7, 8, 2) with `BATTLEFIELD` on track 2; B10 camera rail anchors retuned (stage 1 back 700-800, height 660-760, pitch 36-42, yaw 22). **Identity (C):** C1 story thread lines on the stage cards; C2 AIDOM's tag and behaviour (never tires, half refunds); C3 BATTLEFIELD and play-room dressing, stage 8 rival names; C4 per-hero ending films; C5 stale text and the `AI` chip removed (forehead rivets now); C6 editor build helper `tools/editor_build.py` and the new JSON fields. **Bug fixed in the emulator pass:** the rule-zone band before the floor calls `draw_floor_tile()`, which leaves the GTE object matrix on the last zone cell; when the zone passed the distance cull test from far away (Quick Mart start straight), the floor was transformed with that matrix, projected off-screen and dropped. `draw_world()` now calls `set_object(0, 0, 0, 0, 0)` again right before the floor loop. Checks: host harness `ALL OK` (694 pass); `node ds/tests/test_domino2_editor.js` 144 pass 0 fail; `node ds/tests/test_domino2.js` 699 pass 0 fail; PSn00bSDK 0.24 build OK (`/tmp/d2build/mrdom2.exe` 968,704 B, ISO 323,193,024 B). Seen in pcsx_rearmed (HLE BIOS): on the build before the one-line floor fix, NOTAREAL splash, memory-card notice, title (bubble headings, live hero, PRESS ANY BUTTON!! below the feet), opening film, menu, select number and speed, stage card (NOW LOADING, live course, blurb, story line) and the Quick Mart run; on the final ISO, the Quick Mart READY/GO start with the floor holding steady through frames 1400-2000 (the fix). Music check from captured audio (`AUDIOOUT` in the rebuilt `emu_fe`; `emurun.py --audio`): on the final disc the title plays track 8 "12 - C4" (0.94-0.97 waveform match with `t8_c4.wav`) and the Quick Mart run plays track 2 `05DrugWorshipersfeaturingGoreElohim-Music (Cover)` (0.98); the same run with a data-only cue is silent; each of the seven audio tracks in the `.bin` is the decoded WAV of its MP3. Not verified: RG DS Plus; the mix by ear; a human playthrough of stages 2-8; emulator frames of the stage 2-8 art, any rule band on screen, the trick cutscene with the new FX, results, TIME ATTACK, pause layout, BATTLEFIELD and the new endings/staff film (host harness, film tool and Python art checks only); the songs of stages 2-7 in the emulator (same `CdlPlay(track)` path).

Twenty-eighth build (30 December 2026, full sequel vs. original audit, and the title-after-demo bug fixed): the owner asked for a check of everything in our game against the original, functionally, in gameplay and visually, plus a list of ways to make it feel like a real sequel instead of a fan remake. New report `docs/MR_DOMINO_2_SEQUEL_AUDIT.md`: side-by-side tables (functions and gameplay, presentation and audio, content and identity), the defects and placeholders found, and 26 prioritised improvements in three groups (new gameplay rules per stage, presentation parity, sequel identity). The audit run of the idle attract loop exposed one real bug in the previous build: the title picture only reloaded when `title_bg_on` differed from the screen id, and nothing reset it during the 3D path, so after an attract demo (or pause RETIRE / GAME OVER NO) the title came back with the old gameplay frame plus the title hero and `PRESS ANY BUTTON!!` drawn on it, no board. Fixed with `title_bg_on = 0;` at the top of the 3D path in `src/main.c`; seen in pcsx_rearmed: demo at frame 15000, correct title again at 16500-17500. Still open from the audit (list only, not changed in this build): hint glyph blobs, PAUSE hint under the band, HUD drawn on NOW LOADING and PAUSE, identical rival table on stages 1-7, flat 70 refunds / 500 trick value, pause RESTART free at 0 continues, the per-stage mechanics and art gaps.

Twenty-seventh build (30 December 2026, one title screen with the live playable character, original best phrase): the owner: the title left "a really generic looking pixel picture of a domino" and it should be "the Domino that's in the game that you play as"; "I don't want two title screens"; also, the original clear-stage screen tells the best-in-town / best-in-the-world rank by score before the initials, does the sequel do the same with the original's phrases. Ran the original disc (SLUS_008.04) in pcsx_rearmed: its title shows the live playable hero (white body, black face and pips, quiff up-left, bottom left) and `PRESS ANY BUTTON!!`, and pressing a button puts the menu on the **same** picture with no figure and only `START / RESTART X0 / OPTION` on the green band. The US ROM's own results table (`0x80073480`, 8 halfwords) selects `ON THE` only for `EARTH`; every other rank uses `IN THE` (`YOU ARE THE BEST` `0x80010DD4`, `IN THE` `0x80010DF4`, `ON THE` `0x80010DEC`). Fixes: `tools/make_title.py` no longer bakes the mascot, its shadow or `PRESS ANY BUTTON!!` into `titlebg.bin` (the picture is board, band, logo, sticker and credits; `title_char.png` is only the sticker silhouette); `src/main.c` draws the playable character live on the title (`title_hero()`: `draw_hero()` with the game's hero mesh, `char_tex` sheet and grey CLUT, clip 0 frame 0, `set_camera_p(520, 340, 0, 2048, 22)`, `gte_SetGeomOffset(96, 146)`, model yaw 804 so the quiff points up-left; figure lands at x 58..131, feet y 207 like the original's), draws `PRESS ANY BUTTON!!` in red bubble letters at y 188, and makes `ST_TITLE` and `ST_MENU` share the one picture (`title_pic` loads `titlebg.bin` into both framebuffers when either screen opens; the menu shows only the menu lines at y 136 + i*(22 or 27) with no figure); `ST_RESULT` now picks `ON` only when `clear_rank == 6` (`ON THE EARTH`, else `IN THE ...`), matching the ROM table. Checks: host harness ALL OK; `node ds/tests/test_domino2.js` 662 pass, `node ds/tests/test_domino2_editor.js` 113 pass; PSn00bSDK 0.24 build OK; disc 288,016,512 B md5 `4255ce54102e0d52344f44615b7fbce2`, cue md5 `072968c0a4ca03b145e11bfb8b6e9a68`; copied to `downloads/private_real_build/`. Seen in pcsx_rearmed (HLE BIOS): NOTAREAL logo at frame 80, title at 150 with the real in-game Dom standing bottom left and the red `PRESS ANY BUTTON!!`, the opening film, the menu at 1700 on the same picture (`START` red with diamonds, `RESTART X0`, `OPTION`, no figure), CIRCLE back to the title at 1800 with the figure again; Quick Mart run with held CROSS reaching `CLEAR STAGE!!  PLACE 1ST  TRICKS 5/5  DOMINOES LEFT BEHIND 0  NUMBERS LEFT 622  YOU ARE THE BEST ON THE EARTH / RANK IN THE EARTH  FINAL 22214  NEXT STAGE 2` with `NAME ENTRY!` blinking before the initials screen. Shots `shots/mr_domino_2_title_v6_emulator.png`, `shots/mr_domino_2_menu_v6_emulator.png`, `shots/mr_domino_2_clear_rank_v6.png`, `shots/mr_domino_2_original_vs_title_menu_v6.png`. Not seen: the RG DS Plus, the title with a character other than Mr. Domino on a real save, the results screen for WORLD/UNIVERSE scores in the emulator (host harness and the ROM table only).

Twenty-sixth build (29 December 2026, play view: dominoes behind the player, original trigger gems, clean Quick Mart floor): the owner: "why are the dominoes still to the right instead of right behind your player"; "it's like you didn't study the original game at all"; the HUD "little gems that tell you how many triggers you've cleared ... you've replaced those with dominoes"; the store floor is "dark green ... looks all glitched out". Ran the original disc (SLUS_008.04) in pcsx_rearmed with scripted pads (`6550-6570:START,6700-6720:START,6850-6870:B,7000-7020:B,7150-7170:B,7400-8700:B`): frames 8400 and 8700 on Phat Tony's Casino show Mr. Domino laying the dominoes straight behind him along the lane he walks, and the HUD top-left shows the green gem over a beaded pole with five round silver gem lamps. Fixes: `src/main.c` `RAIL_OFF 0` (dominoes stand in the walker's own lane column, `rail_lat(lat) = cell_lat(lat)`), HUD trick lamps redrawn as round silver gems (unlit dark centre, orange when armed, gold when fired) with the gem/gauge moved to the original's rows (gem centre 15,28; lamps 40 + k*16, 28; beads 42..109); `tools/gen_stage_art.py` `floor_bright` path and `theme_quickmart` cream tile (the Quick Mart floor is now warm grey-cream tile rooms with a lighter cream aisle checker, no dither, no teal edge slabs, soft prop shadows); test bot reset-tile avoidance widened (`ds >= -140`) because dominoes now share the walker's lane. Checks: host harness ALL OK; `node ds/tests/test_domino2.js` 662 pass, `node ds/tests/test_domino2_editor.js` 113 pass; PSn00bSDK 0.24 build OK; disc 288,014,160 B md5 `857a8d4e3dc9e80ff6a79bb07c8dad0e`, cue md5 `a3017e0212316f93d0561597662c9be5`; copied to `downloads/private_real_build/`. Seen in pcsx_rearmed (HLE BIOS): Quick Mart run with held CROSS, frames 1100-1700 and 1500-4200: the white domino trail runs straight from Dom's feet back along his lane, two lamps light orange as dominoes arm the pads, the five lamps show as round silver gems and the green gem sits over the beaded pole; shots `shots/mr_domino_2_quickmart_v6.png`, `shots/mr_domino_2_original_vs_quickmart_v6.png`, `shots/mr_domino_2_original_1998_dominoes_behind_player.png`. Not verified: gold fired-lamp colour in the emulator (host flow only), the other seven stages' floors (unchanged), the new floor's look on the RG DS Plus, and the floor is still generated art, not yet matched to the original's boards and rugs.

Twenty-fifth build (29 December 2026, title credit line): the owner: replace the bottom title line "CHARACTER DESIGN FROM THE 1998 ORIGINAL" with "TEST MODEL NOT FOR RESALE" (the `© 2026 NOTAREAL GAME STUDIO` line above it stays). `tools/make_title.py`: second credit line now `TEST MODEL NOT FOR RESALE`; `titlebg.bin` regenerated. Checks: host harness ALL OK; `node ds/tests/test_domino2.js` 662 pass, `node ds/tests/test_domino2_editor.js` 113 pass; PSn00bSDK 0.24 build OK; disc 288,014,160 B md5 `904ffeff1ae72e362ef236a8a2c73f85`, cue md5 `a3017e0212316f93d0561597662c9be5`; copied to `downloads/private_real_build/`. Seen in pcsx_rearmed: title shows `TEST MODEL NOT FOR RESALE` on the second bottom line; shot `shots/mr_domino_2_title_v5_emulator.png`. Not seen: the title on the RG DS Plus itself, the tiny credit line on a real screen.

Twenty-fourth build (29 December 2026, opening film played as a flat grey card): the owner: "on the last one the intro cutscene video didn't play it was just a gray screen". `src/movie.c`: the real-time CD callback also fires for interleaved XA audio sectors, whose buffer holds ADPCM data (debug read: magic `0x2525`, type `0x1414`), and the handler treated that as end of stream (`frame_ready = -1`) after the first one or two video frames (the beige loading card, which is the "grey screen"); it now ignores non-STR sectors, marks a frame ready when it completes, and stops on an end sentinel (`magic 0xC0DE`, `type 0xFFFF`) that `tools/make_movies.py` now appends as one extra 2336-byte data sector to every `MOV/*.STR` (also appended to the eight existing films in `build_assets_local/mov/`); `movie_skip_now` checks a held START or face button (stale edge state from the title press meant pressed-once skip never fired during a film). Checks: host harness ALL OK; `node ds/tests/test_domino2.js` 662 pass, `node ds/tests/test_domino2_editor.js` 113 pass; PSn00bSDK 0.24 build OK; disc 288,014,160 B, md5 `68308419e06f4687bad230bca3614a2a`, cue md5 `a3017e0212316f93d0561597662c9be5`; copied to `downloads/private_real_build/`. Seen in pcsx_rearmed (HLE BIOS): START on the title plays `OPENING.STR` through the beige card (words appear), rings of light, white flash, QUICK MART, DINER KITCHEN and DOMINO FACTORY shots, then reaches the menu by frame 2700 of a 4000-frame run; START during the film (frames 340-360) returns to the menu by frame 380; shots `shots/mr_domino_2_intro_fixed.png`, `shots/mr_domino_2_intro_fixed_movie.png`. Not seen: the film audio by ear, the films on the RG DS Plus itself, the character ending/staff films in this round (same sentinel path, not replayed).

Twenty-second build (29 December 2026, look-and-feel steps 5-7: 3D films, attract rotation and audio cues, route variety): **Step 5 (films):** new `tools/render_movies.py` (pure-Python 3D software renderer that draws the real character meshes and stage props from the local asset builds) and a rewritten `tools/make_movies.py` render and encode `OPENING.STR` (600 f, 40 s), six different character endings `ENDING0.STR`..`ENDING5.STR` (270 f, 18 s each; Mr. Domino, Miss Domino, Bruce, Pierre, D-M-?0, AIDOM) and `STAFF.STR` (1050 f, 70 s), each with XA audio; `ENDING.STR` and `TAG0..TAG5.STR` are gone. `CMakeLists.txt` and `iso.xml` list the new movie names; `ST_ENDING` plays `ENDING<character>.STR` then `STAFF.STR` (skipping the ending goes to STAFF; in-engine fallback when either file is missing). **Step 6:** stage JSON gains a `"demo"` boolean (stages 1-7 true, hidden BATTLEFIELD false; emitted as `stage_t.demo`, editable in the editor's stage meta); `attract_start`/`attract_tick` rotate the demo through the demo stages and the unlocked characters, keep lane 0 and steer round reset tiles near it, save and restore the player's character. New menus `SE_READY`/`SE_GO`/`SE_HURRY`/`SE_RANK`/`SE_NAME` come from the original's unused STAGE04 SET songs (`tools/make_se.py` now 31 sequences, 184 events, 32 samples; `src/se.h` and `build_assets_local/se_bank.bin` regenerated): READY on the stage card confirm, GO with `GO!!` at timer 50, HURRY UP once per run when the day runs low, RANK only for a new best rank (else CLEAR) and NAME on NAME ENTRY!. **Step 7 (route variety):** new `tools/gen_routes.py` (with `--check`) rewrites every part from a fixed base design into editor JSON waypoint loops with 2-3 inward chicanes, one raised section (heights knots 141-240 units, flat at the start, branch fork/join and trick pads; raised ribbons drawn) and one extra optional side branch without switches or tiles; stages 1, 2, 5, 6 now have two branches, 3, 4, 8 one each, each factory part one (factory side lanes swing outside the corner to keep the inner machines). Tricks, tiles and the intruder keep their s positions; loops: 17152, 17824, 20416, 19328, 20736, 22784, 7360/7456/7104, 8192; floors 94-232 KB; scenery 53, 41, 48, 23, 48, 66, 12, 26. Regenerated `gen_stage_art.py` (also fixed stage 1's branch rename to keep the new side lane's name), `gen_camera.py`, `make_track.py`, `stage_data.py`, `make_editor_data.py`; all five `--check`s pass. Host tests 661 pass 0 fail, editor tests 113 pass 0 fail; disc rebuilt (287,995,344 B, md5 `1ebf04d44571ff06ef8b9f245e2d606d`), pcsx_rearmed boots through the new opening film timing to the title (shots 700/820). Not verified: film playback on real hardware or an MDEC-capable emulator (films decoded with ffmpeg and checked on contact sheets only), audio by ear, route play on the handheld, RG DS Plus.
Twenty-first build (29 December 2026, no wall blocks Dom and alternate routes still bring him round to the first domino): the owner: "as I played through before on one of the older builds I noticed I got stuck on a wall, the game is called no one can stop Mr Domino, even if there's alternate routes like in tripping in the park nothing should be able to stop you or block you completely, only slow you down, and even an alternate route it circles back to the same track so you're always able to knock the blocks over on your second go around as long as you follow the same path". The movement code has no wall, prop or scenery collision to stick on (Dom is carried on the course rail): the intruder only reels and shoves (section 24) and a stall tile pauses 50 frames only. The real bug was in the four alternate routes: their fork/join points put the branch across the start line (stages 1, 2 and 6: the branch replaced the main arc that carried s=0; stage 5: the fork was at s=0 itself), so steering to the branch side and keeping to it looped the branch forever, skipped the first domino and never bumped the line; and the bump check used `PS >= dom[0].us + L` (a fixed main-loop length), so a shorter branch passed the first domino before the check could fire. Fix: reverse the branch point order in `stages/stage01.json`, `stage02.json` and `stage06.json` (right to left: STOCKROOM DETOUR forks at s=5056 joins s=13216, SHELF CLIMB 8256/10432, FOOTBRIDGE 10720/13920), move SAND RAMP's fork off the start line (points x -1700..1700, fork s=512 join s=3904) and retune the stage 2 and stage 5 height knots so the branches land back at y=0; regenerate `src/tracks.h`, `src/stages.h` and `editor/stages-data.js`. In `src/main.c` the bump now uses the first domino's own route and position (`route == dom[0].route`, `|sdiff_r(route, dom[0].s, ps)| <= BUMP_ALONG` 48, after `PS - dom[0].us >= L / 2`) and its lane (`BUMP_LAT` 160), so any branch length or path works. Host test section 32 (10 new checks: steering into the lane edge every frame never stops him; running into the intruder reels once and he still moves every frame; all four branches fork after s=0 and join after the fork; following each branch path every lap takes the branch once and bumps the first domino on the main loop before the fork comes round again). Checks: host harness ALL OK (626 PASS lines); `node ds/tests/test_domino2.js` 631 pass 0 fail; `node ds/tests/test_domino2_editor.js` 83 pass 0 fail; PSn00bSDK 0.24 clean build OK: `mr_domino_2.bin` 243,563,712 B (103,556 sectors), md5 `8d81bb8bfae90316476677e5b248be1e`, cue md5 `d77de8bd787beff877e140a4f479c94b`, zip md5 `87f9911a00c4e015df3a70c36966f1c6`, copied to `downloads/private_real_build/` (gitignored). Seen in pcsx_rearmed: the clean shipped image boots to the NOTAREAL logo (frame 60) and the title screen (frame 150); the branch laps and second-lap bump were checked on the host harness, not by hand in the emulator. Not seen: play on the RG DS Plus, stage 5 branch by eye, sound by ear.

Twentieth build (29 December 2026, Bruce's horn tips are points): the owner: "why do bruces devil horns look so round
they're supposed to be a little pointy at the ends". Bruce's original mesh (`chars.bin` char 2, 98 vertices) is a flat
cut-out: every vertex sits at z = +14 or z = -14, 28 units thick. The horn outline has a sharp inward point on both the
front and back face (tip at x = +-8, y = 178; base x = +-19..22, y = 172..177), but the 25-degree camera looks down
on the thickness, so the flat side wall at each tip projects as a vertical 7 px edge and the horn ends read as round
stubs at 320x240. Fix in `src/main.c`: `shape_bruce_horns(ch, pose)` (called after `back_pose`, so the number pips
keep their own tracking, from `draw_character` when `character == 2` and from `draw_hero` when `idx == 2`) tapers
only the horn-tip thickness (outer-top pair 14 -> 10, inner pair 14 -> 7, tip pair 14 -> 2) and pulls the two tip
vertices from (+-8, 178) to (+-5, 183), so each horn ends in a real point in depth and a small upward, inward point;
it checks the base mesh landmarks before changing anything, so no other character and no stand-in host mesh is
touched, and the original mesh data is unchanged. `shots/bruce_emu/` regenerated from a TEMPORARY all-unlocked build
(the unlock line removed again before the clean rebuild): 01-03 and 05-08 now show the pointed horn tips; 04 (the stage
card, no character) is unchanged. Checks: host harness ALL OK (616 PASS lines); `node ds/tests/test_domino2.js` 621
pass 0 fail; `node ds/tests/test_domino2_editor.js` 83 pass 0 fail; PSn00bSDK 0.24 clean build OK: `mr_domino_2.bin`
243,563,712 B (103,556 sectors), md5 `d665f2fe0a2492938fd517e4171f7db6`, cue md5 `d77de8bd787beff877e140a4f479c94b`, zip md5
`c6b22d2f94332d89479a1c0c1cbad0ec`, copied to `downloads/private_real_build/` (gitignored). Seen in pcsx_rearmed:
SELECT CHARACTER (and its 4x head zoom), SELECT NUMBER, SELECT SPEED show pointed horn ends; Bruce's run shots show the
pointed tips with the 6 + 6 pips still on his back; the clean shipped image boots to the NOTAREAL logo (frame 60) and
the title (frame 150). Not seen: Bruce's stumble and result clips in the emulator, the RG DS Plus, sound by ear.

Nineteenth build (29 December 2026, the number pips ride the animated back): the owner saw on the Bruce run shots
that the numbers slid off his body as he walked. Cause: the number pips were drawn as flat triangles on a fixed
plane at z = -15 in the object's matrix (`draw_back_pips` -> `back_proj` -> `PIP_Z`), while the mesh is drawn
from the animated pose (base vertices plus the clip's per-vertex deltas). The DMN run clips move and twist the
back: Bruce's run frame 1 swings the back-face vertices about 40 model units sideways and up to 40 deep (the left
and right sides move in opposite z, so the plane is no longer flat), frame 2 swings the other way, and Mr. Domino's
run bobs the back face 10 to 19 units up; the fixed pip plane stayed centered and did not turn. The original paints
the number into the character's own animated texture, so it moves with the mesh. Fix in `src/main.c`:
`back_pose(ch, pose)` (called from `draw_character` and `draw_hero` right after the pose is built) records the
back-face vertices of the current mesh (lowest z: 45 for Mr, 49 for Bruce, 12 for AIDOM) with their pose deltas
minus the stand-pose (clip 0 frame 0) deltas, and `back_delta(x, y)` gives the inverse-distance weighted delta of
the four nearest back vertices (weights `(1 << 20) / (d2 + 200)`); `back_proj` adds that delta to each pip point
(x, y, z = -15), so the pips follow the sway and twist and stay behind the posed back. In the stand pose the
delta is zero, so SELECT CHARACTER / NUMBER / SPEED stay pixel-identical to the shots measured against the
original (checked: 0 differing pixels in all four still screens). Host harness section 31 (6 new checks: the back
face is found, zero delta in the stand pose, the clip's delta on the run frames for Mr. Domino and Bruce): 621 pass
(ALL OK); `node ds/tests/test_domino2.js` 621 pass; `node ds/tests/test_domino2_editor.js` 83 pass. Seen in
pcsx_rearmed: on a temporary all-unlocked build, consecutive Bruce run frames (shots every 10 emulator frames) show
the 6 + 6 pips leaning and turning with his back and never leaving the white body; Mr. Domino's 2 + 5 pips do the
same in his run; the shipped image (no debug lines) boots to the NOTAREAL logo (frame 60) and the title (frame 150)
and Mr. Domino's run keeps the pips on his back. `shots/bruce_emu/` regenerated: 01-04 are the still screens (no
change), 05-08 are the run shots with the pips on the body. Disc rebuilt: `build/mr_domino_2.bin` 243,561,360 B,
103,555 sectors, md5 `0bad56677d76a1fe9b9653fdabd5ea61`, cue md5 `d77de8bd787beff877e140a4f479c94b`, zip md5
`fb85e8222cc494abb516a818c94a01d5`; bin, cue and zip copied to `downloads/private_real_build/` (gitignored). Not
seen: Bruce's stumble and result clips in the emulator (same code path, host test only), the RG DS Plus, sound by ear.

Eighteenth build (29 December 2026, Bruce as seen in the game): the owner: "I haven't seen what Bruce looks like in the game".
Bruce is locked until the campaign is beaten (as in the original, he opens when the Domino Factory is down), so on a
fresh boot SELECT CHARACTER only cycles Mr. Domino and Miss Domino, and the opening film's `HERO 3 OF 6` card is a
drawn sprite, not the real character. The screenshots in `shots/bruce_emu/` come from a TEMPORARY build with every
character unlocked (`for (int i = 0; i < NCHAR; i++) unlocked[i] = 1;` in `game_init()`, removed again and the clean
source rebuilt: all 79 disc files are byte-identical to the shipped image, only the mkpsxiso date fields differ).
Seen in pcsx_rearmed on the debug disc: SELECT CHARACTER (`BRUCE`, tag `THE BRUTE - HEAVY HANDS`, purple arrows; a
white domino with a wide head, two horn-like tufts, a smiley face, thick raised arms and 6 pips), SELECT NUMBER back
(six pips over the divider bar and six below, in two columns), SELECT SPEED (front view, small), the QUICK MART card
(`CHARACTER  BRUCE`, `NUMBER  6 AND 6`, `SPEED  SLOW`), `READY` and the run in stage 1 with the lay button held (white
back with the 6 + 6 pips, dominoes 290 -> 250 -> 190 -> 104 -> 50 laid on the Quick Mart floor with Miss Domino as
the intruder, 344 points at 50 left). No source change at the time; the nineteenth build below then fixed the drift
of the pips in the run shots (05-08) and rebuilt the disc. Not seen: the natural unlock of Bruce in the emulator
(host harness only), the RG DS Plus.

Seventeenth build (29 December 2026, enough dominoes for one lap): the owner: "each level should have enough Domino's
available so that you can connect all of the trigger tiles in one shot and make it back around on the second time and
hit the first Domino and trigger the clear stage by doing them all in one go". Before, stages 1-6 had 90 / 100 / 120 /
130 / 140 / 150 dominoes; at 60 units between dominoes that is only 5400 to 9000 units of line, while a whole lap of the
loop is 16284 to 21427 units (257 to 344 dominoes), so the stock ran out before the line could reach the last trick
switch. `stages/stage01..06.json`: `supply` 300 / 300 / 340 / 330 / 360 / 400 (measured whole-lap takes 257 / 260 / 302 /
293 / 317 / 344; the extra is the margin for steering between switch lanes). Stages 7 (Factory, 3 parts, 170 shared) and 8
(BATTLEFIELD, 200) already covered a lap (113 / 114 / 105 and 125) and stay as they were. A lane-0 line is within
`PAD_SIDE` (230) of every main switch (all sit at lane -100..100), so holding the lay button for the whole first lap sets
every trick switch; coming round, the bump of the first domino starts one chain that fires them all and clears.
`src/main.c`: `MAXD` 480 -> 512 (room for stocks up to 500). Supply is still editable in the stage editor (OPTION tab,
"Dominoes"): `editor/model.js`, `editor/editor.js` and `tools/stage_data.py` now allow 1..500 instead of 1..255;
`src/stages.h` and `editor/stages-data.js` regenerated. Host test 13b (new, every stage and every part): a full lap of
continuous laying takes N dominoes, the stage's stock is at least N, the line arms every main switch, the bump runs the
whole chain (7 / 7 / 9 / 9 / 9 / 10 tricks on stages 1-6 in 1629 / 1629 / 1906 / 1888 / 1951 / 2076 frames; 5 / 5 / 4 in
the Factory parts; 8 on the BATTLEFIELD) and the stage clears. Host harness: 610 PASS (ALL OK); `node
ds/tests/test_domino2.js` 615 pass; `node ds/tests/test_domino2_editor.js` 83 pass. Seen in pcsx_rearmed on the rebuilt
disc: stage 1 QUICK MART, Cross held from the run start for one lap with no steering (stock 300 -> 44, 256 dominoes, no
gap), the lap end bumps the first domino and the row falls round the loop (cutscene popups 1500X3, 2500X5, 3000X6...),
then `CLEAR STAGE!!  PLACE 1ST  TRICKS 5/5  DOMINOES LEFT BEHIND 0  NUMBERS LEFT 534  YOU ARE THE BEST ON THE EARTH /
RANK IN THE EARTH  FINAL 28374  NEXT STAGE 2  NAME ENTRY!  PRESS START` (RAM: `state` 12, `cleared` 1, `req_done` 5,
`tricks` 7). The accel tile on that lane gave +75 points (its 150 fast frames score 1 point every 2 frames). Not seen:
the other stages' one-lap clears in the emulator (host harness only), sound by ear.

Sixteenth build (29 December 2026, the original's functions): the owner asked for a deep dive of the original and for
Mr. Domino 2's functions to be more like it. Second pass on the original disc, written down in
`docs/MR_DOMINO_FUNCTION_DEEP_DIVE.md`: score RAM `0x8008CEE0` and routine `score_add` `0x8002272c` (+1 point every
2 frames with UP, -1 every 2 frames with DOWN, flat at normal speed, clamped 0..999,999), day clock `0x800B2D54` (SLOW
2640 units ~5900 frames, FAST ~1735 units ~3900 frames, HURRY UP ~1000 frames before the end), front-end buttons
(OK = Cross/Square/Triangle/START, EXIT = Circle), pause (`ARE YOU SURE?  YES / NO` on RESTART and RETIRE, NO picked
first, Circle cancels; YES on RESTART spends a continue) and GAME OVER (Circle exits to the title). `src/main.c`:
`day_max()` (FAST day 65% of SLOW), `HURRY_UP 1000`, `score_add()` with `SCORE_MAX 999999`, UP/DOWN throttle scoring
replacing the old `spd >= SPD_FAST` rule, the `pause_confirm` / `pause_yes` dialog, the `confirm` / `uiexit` button
groups and the hint lines `X SQ TRI OK   O EXIT`. Host harness: 530 PASS (ALL OK); `node ds/tests/test_domino2.js` 535
pass; `node ds/tests/test_domino2_editor.js` 83 pass. Seen in pcsx_rearmed on the rebuilt disc: menu hint with `O EXIT`,
Cross and Triangle = OK, UP scoring 0 -> 26 points and staying flat, Circle laying dominoes in the run (no pause),
`PAUSE!` rows, `ARE YOU SURE?` with NO first, RIGHT to YES, Circle cancel, YES on RESTART -> QUICK MART card -> run
again. Not seen: GAME OVER / CONTINUE? on the new disc, RETIRE's dialog in the emulator, stages 2-8, sound by ear.

Fifteenth build (29 December 2026, AIDOM's chrome back): the owner asked why AIDOM was solid white in the run
screenshots instead of the chrome of the previews. Cause: in the run the camera is behind him, and the engine's
`char_back_clean` remap sends every back prim (u >= 128) to the plain white texel (160, 2) because the five original
heroes' backs are baked white domino faces with the number pips drawn by `draw_back_pips()`. AIDOM now has his own
brushed mirror-chrome back plate: `tools/make_aidom.py` `paint_back()` paints `u 128..191, v 0..63` (bright sky rows
0..17 behind the top pips, a dark horizon band at rows ~21..27 behind the divider bar, bright ground-reflection
rows 30..63 behind the bottom pips, two diagonal sheen strokes, a bright-top-left/dark-bottom-right beveled rim and
four corner rivets) and `src/main.c` skips the remap for him (`char_back_clean = !aid` in `draw_character` and
`idx != NCHAR - 1` in `draw_hero`). The engine still draws his number pips and divider bar on the back plane
(z = -15). Seen in pcsx_rearmed on the fixed unlock-all/stage-8 debug disc (debug lines removed again, clean source
rebuilt as the shipped image): SELECT NUMBER with number 1 and 9 (nine grey pips with dark cores on the bright lower
chrome, the top pip in the bright sky band, the black divider bar on the dark horizon band), READY and the stage 8
run with AIDOM in brushed chrome from behind and the 1 + 9 pips showing. Clean shipped image (no debug lines) boots
in pcsx_rearmed: NOTAREAL logo at frame 60, title at frame 150. Host harness ALL OK; `node ds/tests/test_domino2.js`
511 pass, 0 fail; editor test 83 pass, 0 fail. Screenshots in `shots/aidom_emu/` and previews in
`shots/aidom_preview/` regenerated.

Fourteenth build (29 December 2026, AIDOM as seen in the game): emulator screenshots of AIDOM on SELECT CHARACTER,
SELECT NUMBER, SELECT SPEED, the BATTLEFIELD card and the stage 8 run (temporary debug disc: everything unlocked,
menu START loads stage 8; the debug lines were removed again and the clean source rebuilt into the shipped image)
showed three visual bugs, all fixed: (1) the chrome CLUT was packed with red and blue swapped (`(r>>3)<<10 |
(g>>3)<<5 | b>>3`), so the chrome looked copper and the cyan LEDs, divider and circuit glints came out amber: now
`(b>>3)<<10 | (g>>3)<<5 | r>>3` (PSX 15-bit 0bbbbbgggggrrrrr), so he is cool blue-silver chrome with cyan glow as
`tools/make_aidom.py` draws him; (2) in SELECT NUMBER (close back camera) one triangle of the slab's hidden `frame`
front face showed through the white back as a brown wedge (inside one ordering-table bucket the engine draws the
earlier prim on top): the slab front face is now emitted last in the mesh (same 92 vertices, 134 prims), so it
loses every bucket tie; (3) the chest artwork read mirrored in the real 3D front view (`IA` chip, cheek trace on
the wrong side): the plate's front u corners are flipped (FX1 -> FX0) and the preview renderer mirrors x to match
the PSX camera, so the chip reads `AI` in the game. Seen in pcsx_rearmed on the fixed debug disc: SELECT CHARACTER
(`AIDOM / THE MACHINE - BUILT TO RUN`, blue-silver chrome, cyan eyes/divider, `AI` chip), SELECT NUMBER (clean
white back with the top pip and the divider bar, no wedge), SELECT SPEED, the BATTLEFIELD card (`STAGE 8 - THE
BUSHVELD BONUS RUN`, `CHARACTER AIDOM`, `NUMBER 1 AND 0`) and the stage 8 run from behind (white back with the 1
pip, arms, legs, antenna, laying dominoes along the bushveld course). Shipped image (no debug lines) boots in
pcsx_rearmed: NOTAREAL logo at frame 60, title at frame 150. Host harness ALL OK; `node ds/tests/test_domino2.js`
511 pass, 0 fail; editor test 83 pass, 0 fail. Screenshots in `shots/aidom_emu/`, previews regenerated in
`shots/aidom_preview/`.

Thirteenth build (28 December 2026, the intruder hit): the owner ran into the intruder on the course and it blocked
his way (he could not get around it). The original's hit rule (deep dive: "Dom reels and is shoved into an adjacent
lane, breaking the chain being laid", no death) was not in the engine: `update_run()` stopped Dom in place for 60
frames on a hit, disabled steering during the reel, and armed the hit again every frame while he touched the
intruder, so the intruder became a wall. Now a hit (`!reeling`, collision radius 55) only arms once: `reel_t = 60`
with `reel_lat` set to the free 100-unit lane beside the intruder's lane (the side further from it, ties away from
Dom's side, clamped to the lane limit); during the reel Dom keeps running at his speed while `plat` slides there at
`SHOVE_STEP` 12 units a frame, steering and laying are off, and `player_clip()` draws the character's stumble clip
(clip 4). After the reel he is a cell clear of the intruder's lane and runs on; the next dominoes land in the new
lane, so the line breaks. Host test section 24 updated (8 new checks: stumble clip, keeps running while reeling, the
shove moves him at least a cell, the shove changes his domino lane, the hit does not arm again while reeling, a run
through the intruder's lane is reeled once and he runs on past it).

Third build (27 December 2026, pack 26f): the original disc was booted and played in the same harness (front end, stage 1 "Phat Tony's Casino", pause, HURRY UP, GAME OVER CONTINUE), and the sequel was changed to match: `PAUSE!` screen with `RESTART X5` / `RETIRE` / `EXIT`, five restarts per new game, 100-second day, blue `HURRY UP` warning, `GAME OVER!!` with `CONTINUE? YES / NO`. Seen in pcsx_rearmed on the new disc: pause screen, START and EXIT resuming, HURRY UP flash, GAME OVER!! CONTINUE? YES -> stage card. Not seen: the rest of a full stage with the new day length, the clear screen with the new code, RETIRE.

Twelfth build (28 December 2026, the movies): `src/movie.c` + `src/movie.h` (new) are a PSX `.STR` player built on PSn00bSDK's `mdec/strvideo` pattern (CD streaming with `CdlModeRT|CdlModeSpeed` and `CdReadyCallback`; MDEC VLC decode with `DecDCTvlcCopyTableV3`/`DecDCTvlcStart`; `DecDCTin(..., DECDCT_MODE_16BPP)`; slices through `DecDCTout` + `LoadImage` from the DMA1 callback; the game's two framebuffers at VRAM (0,0) and (0,240)); `movie_has()` (`CdSearchFile` on `\\MOV\\<name>`) and `movie_play()` (returns 0 ended / 1 skipped / -1 failed; skip with START or any face button after 20 frames); the work pool shares `stagebuf` (dead during films; `floorbuf`/`propsbuf`/`texbuf` became pointers into one `stagebuf` array). `src/main.c`: ST_INTRO at timer 1 plays `OPENING.STR` then goes to the menu (or back to OPTION for the OPTION > OPENING replay); ST_ENDING plays `ENDING.STR` -> `TAG<n>.STR` (played character, 0..5 = Mr., Miss, Bruce, Pierre, D-M-?0, AIDOM) -> `STAFF.STR` -> title; skipping ENDING skips the tag; the existing in-engine `intro_render()`/`ending_render()` stay as the fallback when a file is missing or fails to start (`timer = 2`). `tools/make_movies.py` (new): draws the nine films with Pillow (5x7 pixel font, domino sprites, stage cards, credits crawl; 320x240, 15 fps), cuts the audio from `12 - C4.mp3` (ffmpeg), muxes PNG frames + WAV into an MJPEG AVI and encodes with psxavenc (`-t str -v v2 -f 37800 -b 4 -c 2 -s 320x240 -r 15 -x 2`) into `build_assets_local/mov/` (not committed): OPENING.STR (390 frames), ENDING.STR (240), TAG0..TAG5.STR (60 each), STAFF.STR (430) - 32 MB total. `CMakeLists.txt` checks for the nine files at configure time and adds `src/movie.c`; `iso.xml` adds the folder `MOV` (`type="mixed"`). Host stand-ins `movie_has`/`movie_play` and host test section 30 (15 checks: OPENING then menu, music resumes, skip, OPTION OPENING, ending -> tag -> staff, skip ending -> staff, per-character tags, in-engine fallbacks). Build: `build/mr_domino_2.bin` 243,384,960 B (103,480 sectors), md5 `e5b73c5096a8570b260a6d8a95f6f958`. Seen in swanstation (DuckStation libretro core with its built-in OpenBIOS, `swanstation_BIOS_PatchFastBoot=true`, through `ds/.emu-libs/bin/emu_fe` with `LD_PRELOAD` libm; pcsx_rearmed x86_64 shows a grey picture for MDEC even on the SDK's own `mdec/strvideo` example, so it could not be used for the films): on the shipped image, START on the title plays the whole opening film (beige `NO ONE CAN STOP Mr. DOMINO 2!!` card word by word, `NOW LOADING!!`, rings of light and flash, DOMINO FACTORY domino chain and `STAMP!`, stage cards QUICK MART, DINER KITCHEN, TRAIN STATION, `HERO 1 OF 6`, the logo card, then the menu) and the menu's `bgm` state returns to track 8; on a TEMPORARY debug build (SELECT on the title jumps to the ending; removed, clean source restored and rebuilt) the ending film (`THE MOTHER DOMINO FALLS!`, `THE CHAIN RUNS THROUGH ALL SEVEN STAGES!`, `THE CITY IS SAFE... FOR NOW!`, `CONGRATULATIONS! THE END`), the Mr. Domino tag film and the staff roll play in turn and the title comes back; a face button during ENDING skips to the staff roll (tag skipped), and another during STAFF returns to the title. Not verified: the films on pcsx_rearmed or on the RG DS Plus (owner playtest asked), the tag films for the other five characters in the emulator (host test only), sound by ear.

Eleventh build (28 December 2026, NAME ENTRY, hero intruder, score popup, close camera): `src/save.h` version 4 adds the 3-glyph name (`uint8_t name[3]`, default `YOU`, bytes 61..63, checksum moved to bytes 64..67 over bytes 0..63; version 3 and 2 blocks still load with `YOU`). `src/main.c` gains `ST_NAME` (NAME ENTRY, state 19) with `name_new`, `player_name[3]`, `name_i`, `NAME_SET` (`" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?-:'"`), `name_str()`, `result_advance()` (next stage card, or the ending after the last stage/BATTLEFIELD); a new best score on a stage sets `name_new`, shows the blinking `NAME ENTRY!` on the results screen and START opens `ST_NAME` before `result_advance()`; the ranking's YOU row draws `name_str()`; the save stores and restores the name. The stage intruder is drawn as another unlocked hero (`intruder_who()` = an unlocked character other than the picked one, `list[stage % n]`, `draw_hero()` run clip, `hero_pips = 0` hides the back pips). Trick fire shows a floating popup (`pop_t` 48, `pop_bonus = 500 x chain_tricks`, `pop_mul = chain_tricks`) anchored over the trick pad (`ground_y_r(...) + 210`), projected by `world_to_screen()` and clamped to the screen, drawn in `hud()`. The chase camera pulls in from 680 to 320 units in 120 steps when a scenery prop is within 300 units (`chase_back()`). Difficulty/unlock tuning was reviewed and left unchanged: the bot's one-bump combo scores (16098 stage 1, 29655 stage 6, 30000+ on BATTLEFIELD) clear the U.S. thresholds (9000/12000/13000/15000/18000/24000/20000). Host test 484 pass, 0 fail (sections 12, 13c, 18, 23, 24, 28, 29: name_new on a new best, NAME ENTRY flow and glyph/slot keys, version 4 round trip + name, version 3/2 load with `YOU`, intruder hero, popup values and screen projection, chase camera distance); `node ds/tests/test_domino2.js` 489 pass, 0 fail; editor test 83 pass. Seen in pcsx_rearmed on the shipped image (no debug keys): the attract demo fires the Quick Mart tricks and shows the floating `500` over the yellow pad and `1000X2` over the magenta pad with the closer camera near props. Seen on a TEMPORARY debug build (unlock-all, SELECT steps stage cards, R1 fakes a clear of the card's stage; removed again): all 8 stage cards and all 8 runs with the right stage and CD track (`bgm_cur` 2..9), ranking `1 ZOU 15000 PTS` after entering `ZOU` at NAME ENTRY, Quick Mart clear (new best) -> NAME ENTRY -> Toy Store card, Domino Factory clear -> NAME ENTRY -> BATTLEFIELD card, BATTLEFIELD clear (`ALL STAGES CLEAR!! 32500`) -> NAME ENTRY -> ending shot (`THE MOTHER DOMINO FALLS!`) -> staff roll -> title. Not verified: a natural full seven-stage playthrough into the ending in the emulator (the unlock -> BATTLEFIELD -> ending sweep used the debug keys), save persistence across an emulator reboot (the HLE memory card lives in memory; covered by the host test), sound by ear, the RG DS Plus. Movies (item 4 of the follow-up list: MDEC/STR cutscenes) are not built.

Tenth build (28 December 2026, the owner's seven songs): `tools/make_music.py` (new) converts the seven MP3s in the repo root to 44.1 kHz stereo 16-bit WAVs in `build_assets_local/music/` (t2_stage1 .. t7_stage6, t8_c4) and writes `src/bgm.h` (`BGM_N` 10, `BGM_TRACK`, `BGM_SEC`); `iso.xml` drops the `STR` folder and adds seven `<track type="audio">` CD-DA tracks (tracks 2..8); `CMakeLists.txt` checks for the WAVs and lists them as image dependencies instead of the two STR files; `tools/export_assets.py` runs `make_music.py` instead of copying `STR/COMMON.STR` / `STR/STAGE.STR`; `tools/fix_cue.py` (new, run by CMake after mkpsxiso) drops the 2 s silent pregap (INDEX 00) from every audio track so each song starts at its first sample; `src/main.c`'s music block is now CD-DA (`BGM_TITLE, BGM_MENU, BGM_ST0..BGM_ST7`, no `BGM_RESULT`: the results screen plays the cleared stage's song; `CdlModeDA|CdlModeAP` + `CdlPlay(track)`; loop by polling `CdlNop` every 15 frames for the play bit, with a length loop fallback; `cd_load()` holds/resumes the song around data reads). Host stand-ins: `CdlNop`, `CdlPlay`, `CdlModeDA`, `CdlModeAP`, `host_cd_track`, `host_cd_plays`, `host_cd_nops`, `host_cd_noplay`; host test 453 pass, 0 fail (section 25 rewritten: title = CD track 8, CD-DA + auto-pause mode, menu = track 8, loop when the drive stops, length fallback loop, stages 1/2/6 = tracks 2/3/7, factory = track 8, BATTLEFIELD = track 8, results keep the stage song, GAME OVER stops; section 26: ending = track 8; section 27: attract demo = track 2). Disc `build/mr_domino_2.bin` 210,329,952 B (89,426 sectors: 8 MB data track + 7 CD-DA tracks, 18 min 53 s of audio). Seen in pcsx_rearmed (HLE BIOS) on the shipped image: frame 60 NOTAREAL logo, frame 150 title (`bgm_cur` 0, `CdlNop` 0x82 = drive playing), START on title then START in the opening reaches the menu (shot frame 470) with `bgm_cur` 1 (track 8) and the drive playing; after the 163 s of track 8 the drive stopped and the song restarted from the top (`bgm_t0` 146 -> 9867 at harness frame 11500, so the status loop works in the emulator); the menu key script reached a Quick Mart run (`bgm_cur` 2 = track 2, drive playing, shot frame 1300); the attract demo also plays track 2. Not verified: sound by ear (the harness has no audio out), the songs of stages 2-7 in the emulator, a real CD player / console, the RG DS Plus.
Ninth build (28 December 2026, AIDOM and the hidden BATTLEFIELD): `tools/make_aidom.py` builds AIDOM's mesh, his own 256x224 4bpp chrome sheet and `anim_6.bin` (`build_assets_local`, exported by `tools/export_assets.py`, stand-ins in `tools/stub_assets.py`); `src/main.c` gains `NCHAR 6`, `charO[5]` loaded from `aidom_bin`, the chrome CLUT at VRAM (768,480) and sheet at (832,256) tpage 29 in `load_vram`, `anim_6_bin` in `load_character_anim`, AIDOM's speed/breath multipliers and select colours, `unlock_check()` (the rank loop now covers only the 7 campaign stages; `unlocked[5] = unlocked[3] && unlocked[4]`), `bonus_open()`, `next_stage_after()` (factory -> BATTLEFIELD card when the bonus is open, else the ending; BATTLEFIELD -> ending), `campaign_done` at the factory, `BGM_ST7` (STAGE channel 1), 6-character ending/staff text; `src/save.h` version 3 (6 unlocked flags, 8 ranks, 8 best scores, checksum at 60) with version 2 load fallback; `stages/stage08.json` + `theme_battlefield()` in `tools/gen_stage_art.py` (35 props, 8 gadget switches + 8 icons, 19-model prop file), `STG8` folder in `iso.xml`, CMakeLists asset lists, regenerated `src/stages.h`, `src/tracks.h`, `editor/stages-data.js`. Host test now 449 pass, 0 fail (section 3: AIDOM stays locked with only the five heroes, wraps in once unlocked; section 13: with the bonus open the factory's clear screen -> BATTLEFIELD card -> bot clears stage 8 (8/8 switches) -> ending; section 17: stage 8 counts/rivals; section 21: AIDOM faster and longer-breathed, new unlock chain; section 23: version 3 round trip incl. unlock[5] and stage 8 rank/best, a version 2 block loads with AIDOM/BATTLEFIELD locked, `save_apply` falls back to stage 1 / Mr. Domino for an illegal save; section 23b: 35 scenery props, all 8 stages' run draws; section 25: BGM_ST7; section 26: bonus closed -> ending from the factory, bonus open -> card then BATTLEFIELD result -> ending, ending tag for 6 characters); editor test 83 pass (`test_domino2_editor.js`: 8 bundled stages, new stage takes T9); `test_domino2.js` 454 pass. Seen in pcsx_rearmed on a TEMPORARY build with everything unlocked and the menu jumping to stage 8 (shipped image is clean: frame 60 NOTAREAL logo, frame 150 title, SELECT CHARACTER shows Miss Domino after LEFT, so AIDOM is locked on a fresh boot): SELECT CHARACTER / NUMBER (back with the 1 pip) / SPEED of AIDOM in chrome, the BATTLEFIELD stage card (`CHARACTER AIDOM`, `NUMBER 1 AND 0`), and Aidom running the bushveld ring (checkered floor, huts, convoy truck, tents, watchtower, 200 dominoes, trick pads, recovery tile). Two rendering bugs were found and fixed on the way: the sheet was packed with its 4bpp nibbles swapped (even/odd texels in each byte) and the quads were mis-mapped on the PSX quad primitive, so the mesh is now emitted as triangles only and the sheet is packed even-texel-low. Not done: the full four-hero unlock -> BATTLEFIELD -> ending flow was not played in the emulator (host harness only); the new music the owner will supply is not in; the RG DS Plus was not tried. `generate_image` was unavailable (tool busy), so AIDOM's art is the procedural sheet from `tools/make_aidom.py` (preview PNGs with `--preview DIR`).

Eighth build (27 December 2026, title attract demo): `src/main.c` gains `attract_tick()` (`attract`, `attract_t`, `ATTRACT_IDLE` 600, `ATTRACT_LEN` 5400) called from `game_frame()` after `read_pad()` (which now stores `pad_real`); the demo overwrites the pad with the lay button while a run plays, ends on ST_RESULT / ST_FAIL / ST_PAUSE / the time limit, and any real pad button goes straight back to the title. `chain_end()` skips the best score, rank and unlock updates while `attract` is on. Host test: 426 pass, 0 fail (section 27: idle title stays put, demo starts on the Quick Mart after 10 s with the stage 1 music, lays dominoes by itself, a button returns to the title with the title music, the time limit returns to the title). Seen in pcsx_rearmed (HLE BIOS), no keys at all: attract starts at game frame 601 (`ST_COUNT`, `bgm_cur` 3), countdown then `ST_RUN` at frame 781; the demo lays a long line (shot at harness 11490: PTS 11914, STAGE 1, dominoes on the Quick Mart floor with chain), fires `BARCODE SCAN!! TRICK HIT! BONUS 500` (12190) and `CART RUN!! CHAIN REACTION! NEXT ROW FALLS COMBO X2 BONUS 1500` (12990), reaches STAGE CLEAR and is back at the title at frame 5912 (`state` 0, `attract` 0, `attract_t` 5096, `bgm_cur` 0, `stage_best[0]` 0, so no `BEST` line from the demo). Not verified: pressing a button during the demo in the emulator (host test only), the RG DS Plus.

Seventh build (27 December 2026, ending and staff roll): `src/main.c` gains `ST_ENDING` and `ending_render()` (three shots: the mother domino falls with the hero walking out, the played character's tag over his or her colour with name and tagline, and a 27-line credit crawl `STAFF[]` under the stars). START on the last stage's STAGE CLEAR screen opens it (it replaces the jump straight to the title); START skips to the staff roll, then to the title; the title track (COMMON ch 0) plays; the title returns by itself after 420 + 848 frames. Host test: 419 pass, 0 fail (section 26: ending opens from the last results, final total kept, track, skip, staff roll, natural end, the tag for all five characters; the old 'final results returns to the title' check now expects the ending). Seen in pcsx_rearmed on a TEMPORARY build with a SELECT-on-title debug jump (removed again; the shipped image ignores SELECT on the title, RAM state 0 at frame 420 with SELECT pressed): shots of shot 1 (`THE MOTHER DOMINO FALLS!`, yellow hazard stripes, Mr. Domino in the dark blue factory), the tag (`CONGRATULATIONS!`, red band, `MR. DOMINO / THE HERO - SURE AND STEADY`), and the staff roll (gold and white lines, `START SKIP`). The full seven-stage run into the ending was not played in the emulator (host test only).

Sixth build (27 December 2026, music): the original disc's XA music is on our disc and plays per screen. `tools/export_assets.py` copies `STR/COMMON.STR` and `STR/STAGE.STR` from the owner's disc to `build_assets_local/`; `iso.xml` adds them as `STR/COMMON.STR` + `STR/STAGE.STR` (`type="mixed"`); `CMakeLists.txt` checks for them. `src/main.c` gains the CD-XA block (`bgm_init`, `bgm_start`, `bgm_want`, `bgm_tick`, `bgm_hold`, `bgm_resume`), called from `game_frame()`; `cd_load()` pauses XA around every data read. Host stand-ins gained `CdlFILTER`, `CdlSetfilter`, `CdlSetmode`, `CdlReadS`, `CdlPause`, `CdControlB/F`, `CdStatus`, `SpuSetCommonCDVolume`; `ds/tests/test_domino2.js` -> 404 pass, 0 fail (11 new music checks: title/menu/results/stage track per screen, channel, drive mode, loop, BGM volume). Image: `downloads/private_real_build/mr_domino_2.bin` + `.cue`, 94,771,488 B (40,294 sectors; 87 MB of it the two XA files), gitignored. Seen in pcsx_rearmed (HLE BIOS): no keys, logo frames 45-100, title at frame 115-120 (frame 120 shot is the title), `bgm_cur` = title track from game frame 4 and looping at frames 4024 (title, 67 s), a run in Quick Mart shows `bgm_cur` = stage 1 track with the stage card, countdown and run and the game plays on (score 25 at harness frame 12500); holding X from frame 10500 gives `STAGE CLEAR!` (shot at frame 30500: PTS 25139, PLACE 1ST, TRICKS 5/5, NEXT STAGE 2, PRESS START) with the results track from game frame 12535 and its loop at 16078 (length 3543 frames); START on the clear screen gives the TOY STORE card (stage 1) with the stage 2 track (`bgm_cur` 4, STAGE ch 2, at harness frame 37000). Not verified: sound by ear (the harness has no audio out), stage themes 3-7 in the emulator, the original hardware, the RG DS Plus; the original's own track-to-screen map was not recovered, so the pick is ours.

Fifth build (27 December 2026, boot order and splash fix): `build_assets_local/splash.bin` was all zeros (the
splash tool ran without Pillow), so the logo was a black screen; made again with Pillow 13 and rebuilt. In
`src/main.c` `init_display()` now runs before `notareal_psx_splash()` and the title no longer waits for stage 1:
`load_stage(0)` moved from `game_init()` to the menu START (it was a 3 s disc read that cleared the screen dark
between the logo and the title), and `load_vram()` uploads the character sheet at its fixed VRAM spot (832,0,
tpage 13) so the opening cinema still draws the heroes before any stage is loaded. Host test: 393 pass, 0 fail.
Seen in pcsx_rearmed (HLE BIOS) from `downloads/private_real_build/mr_domino_2.cue` with no keys: NOTAREAL logo in
frames 15-110, title at frame 115-120 (frame 120 shot is the title). With scripted input: title -> opening
(START skips it; a full run without skipping showed the ring card, MISS DOMINO drawn with her texture, then the
menu) -> menu -> SELECT CHARACTER -> SELECT NUMBER -> SELECT SPEED -> QUICK MART card -> countdown -> Stage 1 run.
Pause (START): `PAUSE!` with `RESTART X5` / `RETIRE` / `EXIT`, UP/DOWN marks RETIRE, START resumes. Holding X from
the start lays a continuous line: SODA TOWER, CART RUN (COMBO X3, BONUS 1500) cutscenes, then `STAGE CLEAR!`
(PLACE 1ST, TRICKS 5/5, DOMINOES LEFT BEHIND 0, NUMBERS LEFT 280, FINAL 25144, NEXT STAGE 2, PRESS START).
Running the day out: blue `HURRY UP` flash, then `GAME OVER!! OUT OF STAMINA! HE BECAME A DOMINO`, `CONTINUE?`
YES/NO, YES with a face button spends one restart (RESTART X4) and goes to the stage card. RETIRE from the pause
screen goes back to the title. START on the STAGE CLEAR screen gives the TOY STORE card (STAGE 2 - TOY BOX TUMBLE),
START again the Stage 2 run (STAGE 2 HUD, laying, `OUT OF DOMINOES!` when the supply ran out). Not seen on this
build in the emulator: stages 3-6, the memory card, sound by ear, the six-stage clear (host test only), the RG DS
Plus.

Fourth build (27 December 2026, pad cell rule in `src/main.c`): built with PSn00bSDK 0.24 (Linux zip from
github.com/Lameguy64/PSn00bSDK; the ps1dev path gives 404), cmake/ninja from pip, output copied to
`downloads/private_real_build/mr_domino_2.bin` + `.cue`. Booted in pcsx_rearmed (HLE BIOS) from that `.cue`: title at
frame ~290, opening cinema after START, menu at ~900, SELECT CHARACTER ~4500, SELECT NUMBER ~5000, SELECT SPEED ~5400,
stage card "QUICK MART / PRESS START" ~5800, then Stage 1 on the floor with HUD (PTS 0, STAGE 1, DOM 90),
"STAMINA FULL!", "HOLD ANY FACE BUTTON TO LAY" ~8200; holding X 8400-9400 laid a line of dominoes beside the lane
(DOM counted down, PTS 18 at frame 9300) and by 11000 DOM was 0. Holding X 8400-9000 then walking on: the
line was bumped and fell, "CART RUN!! TRICK HIT! BONUS 500 / CHAIN REACTION TO THE HINT TILE / COMBO X2 NEXT TRICK
PAYS 1000" at frame 11500 (PTS 529), PTS 4025 at 13000, no crash. Not seen on this build: the day end, HURRY UP, pause,
clear. The NOTAREAL logo was not caught in the shots taken (frames 70-110 and 140-260
are dark, title at 290).

What was checked in pcsx_rearmed (HLE BIOS) on 25 December 2026, second build: boot, splash, title, the opening
cinema, menu (START / RESTART X0 / OPTION), OPTION, SCORE RANKING on Stage 1 and Stage 2 with LEFT/RIGHT, BUTTON
ASSIGN, MEMORY CARD on the emulator's card (CARD 1, FORMAT confirmation, SAVE -> DATA EXISTS ON MEMORY CARD with
LOAD / OVER WRITE / FORMAT, LOAD, and the menu then showing CONTINUE). Earlier builds showed the five characters,
the run on Stage 1, a trick cutscene, GAME OVER retry and Stages 4-6 from temporary patches. Not checked: the
new rules in the emulator beyond what the host test covers (ranks on the results screen, hint link, intruder,
continues, unlocks), sound by ear, a real memory card on the RG DS Plus, save persistence across emulator runs
(HLE card is in memory), and the full six-stage clear (host test only).

Thirty-first build (31 December 2026): the seven songs moved from CD-DA audio tracks to CD-XA audio in the data
track so the music no longer depends on CD audio tracks (`MOV/MUSIC.XA`, XA file 1, channels 0..6, 8-sector
interleave, `tools/xa_encode.c`; `tools/make_music.py` encodes the streams and writes `src/bgm.h` with `BGM_SECT`;
`src/main.c` streams XA with `CdlSetfilter`/`CdlReadS` and loops on `CdlGetlocP`; `iso.xml` has one `mixed` file
and no audio tracks; `CMakeLists.txt` checks `MUSIC.XA`). The `.cue` is now a 74-byte single-track data-only cue.
Disc: `mr_domino_2.bin` 197,560,944 B (83,997 sectors), md5 `0d76229aa1c191917f02da70abb068a8` (build timestamps differ on each rebuild); `mr_domino_2.cue`
74 B, md5 `1ef9dbfd8a157c6d790b12a4f3ad52c4`. Seen in pcsx_rearmed: title song and Quick Mart song match the
source WAVs at the right pitch; the Quick Mart loop restarts in time at the stream end (checked over 383 s of
attract mode, three starts); the opening film plays its own XA audio and the menu music restarts after it; with
`pcsx_rearmed_nocdaudio=disabled` the sound is unchanged, with `pcsx_rearmed_noxadecoding=disabled` it is silent,
and the `.bin` alone (no cue) plays music. Not seen: the RG DS Plus, sound by ear, loops on real hardware.

Thirty-seventh build (31 December 2026, the complete 300+ MB disc with the XA music fix): the owner asked for the
300-some MB disc and said the audio did not play on the RG DS Plus. This build combines both: the seven songs are
CD-XA audio in the data track (`MOV/MUSIC.XA`) as in the 31st build, and the disc keeps the seven CD-DA audio
tracks 2..8, so it is the complete disc. `tools/make_music.py` now writes the 44.1 kHz CD WAVs (`t*.wav`, used by
the audio tracks) and the 37,800 Hz XA sources (`t*_xa.wav`, encoded into `MUSIC.XA`); `iso.xml` has `MUSIC.XA`
in `MOV/` plus audio tracks `t2_stage1`..`t8_c4`; `CMakeLists.txt` checks both. `src/main.c` streams XA with
`CdlSetfilter`/`CdlReadS` and loops on `CdlGetlocP` (unchanged from the 31st build). Disc: `mr_domino_2.bin`
400,136,352 B (170,126 sectors), md5 `d488e14932bde7765f7661a5ac8c62fe`; `mr_domino_2.cue` 347 B, md5
`ff71017994342b6154ef1c2b2e7f8675` (track 1 data + audio tracks 2..8, no pregap before the songs); `mrdom2.exe` 972,800 B,
md5 `1918fad155eef5fda553a1e8eebc38f5` (the same EXE as the 31st build). Seen in pcsx_rearmed: the disc boots to
the title, the title music starts at 2.6 s, and the Quick Mart attract run plays its stage music (captured sound,
99 % of frames nonzero after the stage load). The host test now checks the XA stream (`ds/tests/host/psx/psx_host.h`
and `ds/tests/domino2_host_dump.c`: channel filter, stream loop on `CdlGetlocP`): 732 pass, 0 fail. Not seen: the
RG DS Plus, sound by ear, loops on real hardware.

Forty-sixth build (2 January 2027, original fork comparison and tangent forks): the owner asked to go over all
original levels and compare the way the forks in the path go, so everything works the same way as the original
other than the sequel's deliberate new features.
- **Original decode and comparison (`docs/MR_DOMINO_2_FORK_COMPARISON.md`):** re-decoded the six original stage
  overlays (`overlay_dis.py --json`): stage 1 has 119 nodes / 73 lane-grid forks on its seven-column west lane
  grid, stage 2 has 49 nodes / 2 same-point corner splits, stage 3 has 22 nodes / 0 forks, stage 4 has 81 nodes / 7 forks and
  a raised deck, stage 5 has 104 nodes / 1 fork to a 42-node alternate route, and stage 6 has 3 parts with
  forks 1/0/2. The new doc maps each original fork pattern to its sequel stage and lists the kept new features
  (stockroom detour, shelf climb, 3-part factory, BATTLEFIELD).
- **Tangent forks and joins (`tools/make_track.py`, `editor/model.js`, `tools/gen_routes.py`):** every branch
  starts and ends on the exact main-loop sample and now leaves/meets the main loop on the main tangent through
  cubic ramps; interior corners stay filleted at 500. `build_branch` and editor `branchTrack` mirror the same
  ramps, and `gen_routes.py` rescales branch height knots, tiles and tricks to the new branch length so every
  branch starts and ends at floor y 0. Branch waypoints: STOCKROOM DETOUR 5216 units, SHELF CLIMB 2976, SAND
  RAMP 4064 (side fixed from +1 to -1 to match its outward geometry), FOOTBRIDGE 3872.
- **Stage 4 forks restored (`stages/stage04.json`, `stages/stage05.json`, `stages/stage06.json`):** the Video
  Arcade now has the original stage's two fork ideas: PRIZE CORNER CUT (flat 3776-unit shortcut, optional
  CHANGE MACHINE) and HIGH SCORE LOOP (11232-unit raised outer route, deck y 420, optional JOYSTICK); all 7
  required Video Arcade switches stay on the main ring. The Beach Boardwalk SAND RAMP carries the two optional
  switches HOT DOG STAND and LIFEGUARD CHAIR (7 required stay on the main ring). The Train Station FOOTBRIDGE
  carries the two optional switches PORTER BELL and STEAM VENT (8 required stay on the main ring). `gen_stage_art.py`,
  `gen_camera.py` and the stage/track/editor headers were regenerated.
- **Camera rail through forks (`src/main.c`):** `cam_s_r` maps branch course position linearly from `fork_s`
  to `join_s` on the main loop before `rail_cam`, so the camera parameters at the fork and at the join match the
  main loop exactly and change gently along the branch (no camera pop when the route changes).
- **Tests:** host section 13b rewritten: 6 branches with planned content, optional switches on branch routes,
  arcade raised deck 420, exact fork/join endpoints and headings within 8 degrees, smooth branch samples
  (<=16 degrees per 32 units) and smooth height ramps; each branch midpoint is checked against the nearest main
  loop sample so the steering side matches the side the branch lies on. Test 29 checks the camera phase mapping
  and rail continuity through every branch fork and join. The test bot now bumps the first standing domino on
  its current route and returns to the first domino's branch when that first line sits on a branch. Host harness
  755 pass 0 fail ALL OK; `node ds/tests/test_domino2.js` 761 pass 0 fail; `node ds/tests/test_domino2_editor.js`
  148 pass 0 fail (stockroom branch 5216, every campaign branch tangent check); `gen_routes.py`, `make_track.py`,
  `gen_camera.py`, `stage_data.py` and `make_editor_data.py --check` pass; cmake build exit 0.
- **New disc (46th build, rebuilt after the camera check):** `mr_domino_2.bin` 388,905,552 B (165,351 sectors), md5
  `c16f9fcf6942b5fcbb9ca847e7c42958`; `mr_domino_2.cue` 347 B, md5 `8ed549c842d2a8f32be84abcdc8133d8`;
  `mrdom2.exe` 983,040 B, md5 `024540406789adf920bd6298a1864e13`; `mr_domino_2.zip` 337,525,693 B, md5
  `83781ae8b36baa89e7d65b569065dd2c`, GoFile https://gofile.io/d/Hqlmmttp .
- **NOT VERIFIED:** real PSX hardware and the RG DS Plus; the new forks and branches in pcsx_rearmed (host,
  editor and generator checks only); audio by ear.

Forty-fifth build (2 January 2027, smooth rounded loop tracks and no-skip domino laying): the owner said every
original track is basically a circle, the path must be clear, turns must be smooth and seamless with no flash
and no sudden new direction, and laying while running must put a domino on every tile with no skips.
- **Rounded tracks (`tools/gen_routes.py`, `tools/make_track.py`, `stages/stage01..08.json`, `editor/model.js`, `src/tracks.h`):** replaced the rectilinear chamfer loops with smooth rounded loops (no `track_corner_t` chamfers on campaign loops or branches): stage 1 rounded rect [-2400,-1900,2400,1900] r=1640 start_x=0 L=14400; stage 2 rect [-2500,-1800,2500,1800] r=1183 start_x=-1100 L=15200; stage 3 rounded rect [-3000,-2000,3000,2000] r=500 start_x=-1000 L=19200; stage 4 rect [-2500,-2200,2500,2200] r=1183 start_x=-1000 L=16800; stage 5 rect [-4300,-1000,4300,1000] r=717 start_x=-2200 L=20000; stage 6 rect [-3400,-2300,3400,2300] r=1649 start_x=-1600 L=20000; stage 7 parts A/C rect [-1100,-800,1100,800] r=708 start_x=0 L=6400 and part B rect [-1200,-900,1200,900] r=717 start_x=0 L=7200; stage 8 rect [-1200,-900,1200,900] r=717 start_x=0 lane 240 L=7200 (stage 3 Diner Kitchen is the rounded rect [-3000,-2000,3000,2000] r=500 start_x=-1000 L=19200, replacing its old L-shaped waypoints; its scenery/props were regenerated for the new loop). Tricks, tiles, intruder and rule zones were scaled to the new loop lengths. The straight STOCKROOM DETOUR branch stays straight (4800), and SHELF CLIMB, SAND RAMP and FOOTBRIDGE now use 45-degree bevels with fillet 500 (3456 / 4512 / 4320 units; their tiles, tricks and height knots scaled). `make_track.py` and `editor/model.js` skip `poly_corners` for a branch with a fillet, and closed-loop `resample` now spaces samples evenly and picks n as the nearest multiple of 25 so n*32 is a multiple of 100 (cells tile the loop with no seam). `gen_routes.py --check` enforces rounded loops (rounded_rect with r>=200 or fillet>=100), loop length a multiple of 100, one full smooth turn (max 32-unit sample turn 0.25 rad) and tiles/tricks/intruder on the route.
- **Board and objects (`src/main.c`):** `board_cell_r` now returns the curved track point itself (no world-grid snap; a legacy unfilleted chamfer loop still maps to its diagonal row). `draw_board_cell` draws the seam cell and tile as curved quads between the cell's s and lat edges (`board_quad`), with the printed detail in the cell's own frame; `draw_board`, the rule-zone checkers, pre-placed green dominoes, pads (state square, picture, prop face) and floor tiles all sit on the curved cell and take its heading; `draw_dir_arrow` points along the vector from the cell ahead to the next cell. Open branch boards draw their cells from `s=0` while `s<L` (no half-cell stop at `L-50`), add a curved end cap (`draw_board_span`) for the remainder up to the join, and draw branches before the main loop so the main loop's full 100-unit cell owns each fork/join cell. Removed `room_flash`/`room_q` and the stage 1 white room-change flash, plus the unused `snap_cell`/`LAY_FRAMES`/`lay_cool`.
- **Laying (`src/main.c`):** holding lay now places one domino in every 100-unit cell, in the walker's lane column, with no 8-frame throttle (dedupe by last cell s/lat or x/z still prevents a double on one cell). At fast speed every cell entered gets a domino; host test 13h walks a clean Quick Mart stretch with UP + lay held and checks the laid row is exactly the consecutive cells passed, and pcsx_rearmed confirms the same.
- **Tests:** host sections 13e/13f/13g rewritten for the rounded tracks (no chamfer tables, cells follow track_pos and are 100 units apart, heading turns a little per cell and <=9 degrees per 32-unit loop sample, branches <=12 degrees, Quick Mart old corner zone dynamic run with no sideways jump and no sudden heading snap, curved hint cells and lap bump, room boundary camera smoothness, branch end cells and board end coverage) and 13h added (no-skip fast laying); scenery counts updated to 128 x6 / 109 / 87, Quick Mart intruder 4800..6400 and rule/zone test positions use `cp->rs`. Editor test 4b rewritten for rounded tracks and nearest-point round-trips; default new stage loop is 16000 units. Host harness 744 pass 0 fail ALL OK; `node ds/tests/test_domino2.js` 750 pass 0 fail; `node ds/tests/test_domino2_editor.js` 141 pass 0 fail; `test_tasks.js` 36/0, `test_knowledge.js` 41/0, `test_docs.js` 86/0; `gen_routes.py`, `make_track.py`, `gen_camera.py`, `stage_data.py` and `make_editor_data.py --check` pass; cmake build exit 0.
- **Seen in pcsx_rearmed (HLE BIOS), final disc:** Quick Mart normal run emulator frames 1500..3300 (`s=487..3832`, state ST_RUN) through the big rounded top-right turn; screenshots at frames 2400, 2700, 2900, 3000 and 3300; viewed frames 2400 and 3000 show the wood and blue/white checkerboard cells curving with the track, the gold arrow following the turn, no white flash at the room boundary and no sudden view change. Holding UP + laying (fast) from frame 1420: RAM samples at frames 1600, 1800, 2000, 2040 and 2080 show 9, 17, 25, 27 and 28 dominoes in cells 300, 400, ... 3000 (every step 100 units, 0 skipped cells, all in lane 0).
- **New disc (45th build):** `mr_domino_2.bin` 388,806,768 B (165,309 sectors), md5 `02bcfee2d15ad8d7058b49ead2d59d5d`; `mr_domino_2.cue` 347 B, md5 `8c030221c7a85faecc17dbf69b1aba9b`; `mrdom2.exe` 976,896 B, md5 `f2e2c827f496012a21efe7c68ed8d7a6`; `mr_domino_2.zip` 337,497,205 B, md5 `a2566c48ebd8eed9cc125e81805d6dbe`, GoFile https://gofile.io/d/bdgAXcOd .
- **NOT VERIFIED:** real PSX hardware and the RG DS Plus; stages 2-8 (including the new stage 3 rounded loop) and branches in the emulator (host harness, editor and generator checks only); audio by ear.

Forty-fourth build (1 January 2027, the original's 45-degree diagonal corner turns at constant world speed): the
owner said the corner turns were impossible sharp moves nothing like the original game, and asked to measure how
the original turns corners. Measured from the retail disc in pcsx_rearmed: a corner is a 45-degree diagonal run
of 100-unit cells (4 diagonal steps / 400 x 400 at the centre lane from cell (3,7) to (7,3); 7 diagonal steps /
700 x 700 in the lane shifted LEFT 300 units), headings change in 45-degree steps and the diagonal runs at the
normal world speed.
- **Track (`tools/make_track.py`, `src/tracks.h`, `src/stages.h`):** `poly_corners` writes a `track_corner_t
  {s,x,z,a_in,a_out,k}` table for every 90-degree grid corner of each main loop and branch: k=400 (the last
  corner of stages 7 and 8 is k=300 because of the short leg), a branch corner's s is the engine sample nearest
  its authored waypoint. Regenerated `src/tracks.h` (corner tables and NC counts) and `src/stages.h` (part and
  branch initializers carry the corner table pointer and count).
- **Engine (`src/main.c`):** `track_pos_r` puts the walker on the chamfer `A = C - k*e1 + lat*n1` to
  `B = C + k*e2 + lat*n2` inside `[C-k, C+k]` (linear in s) and heads the 45-degree diagonal; `ang_to` was fixed
  for diagonals (512 steps per 45 degrees). `track_speed_scale_r` normalizes the s advance (`ps16 += spd *
  scale / 4096`, `scale = k*5793/m`) so the world speed is constant through the diagonal; `run_w16` is the world
  odometer for domino gaps. Branch chamfer ends use the real straight track at the zone ends, so a branch corner
  joins its leaning fork/join legs exactly for every lane. `board_cell_r` keeps board cells on the diagonal cell
  row; board rows, the gold-kite arrow (next distinct cell), rule-zone cells, pads and tiles follow it, and pads
  and dominoes match by cell (diagonal side scaled by 5793/4096). Hint tiles match dominoes by board cell as well
  as s/lat (`hint_at_dom`); the lap bump measures the world distance along and across the first domino's board
  cell (`BUMP_ALONG`/`BUMP_LAT`) instead of its rounded s; jump and drop tiles add their travel to `run_w16`;
  pads and dominoes always match by cell (no world-origin guard).
- **Editor (`editor/model.js`, `editor/editor.js`):** corners and `polyCorners` mirror the generator; `pointAt`
  follows the chamfer, `nearestOnTrack` handles the straight runs and the chamfer surface, and `pathFor` draws
  the chamfer path.
- **Checks:** host harness 746 pass 0 fail ALL OK (13e rewritten; new 13f corner geometry, continuity, diagonal
  cells, speed scale, Quick Mart first corner and a dynamic run with LEFT held: max world step 11; new 13g corner
  hint cell, corner bump cell and jump/drop odometer); `node
  ds/tests/test_domino2.js` 752 pass 0 fail; `node ds/tests/test_domino2_editor.js` 130 pass 0 fail (editor
  corners identical to tracks.h; corner pointAt/nearest round-trips); all five generator `--check` tools pass;
  `cmake --build /tmp/d2build` exit 0.
- **Seen in pcsx_rearmed (HLE BIOS), rebuilt disc:** Quick Mart first corner with LEFT held in the outside lane: 118
  game frames from s=3000 to s=3800, every frame's world step 7.467 to 7.5 units (straight 7.5), s step 6.812
  (scale 3737/4096), player heading 1024 -> 1534 (diagonal 1536) -> 2048, no sideways jump; screenshots at
  emulator frames 3000/3100/3200 show the chessboard cells running diagonally through the corner. The rebuilt
  disc's motion fields and shot frames are identical to the first 44th-build trace.
- **New disc (44th build, rebuilt after audit):** `mr_domino_2.bin` 388,832,640 B (165,320 sectors), md5 `0a8f551e0e464bbc4669b2e15ddd2058`; `mr_domino_2.cue` 347 B, md5 `8599ee0e52298bc73c937cfa2cbf0104`; `mrdom2.exe` 983,040 B, md5 `2a1c06806a92025a2e50d276f62a6d3e`; `mr_domino_2.zip` 337,454,138 B, md5 `177f22f427cf8633f29a04eae95cea2c`, GoFile https://gofile.io/d/BiqCsrI6 .
- **NOT VERIFIED:** real PSX hardware and the RG DS Plus; stages 2-8 and branch corners in the emulator (host
  harness, editor and generator checks only); audio by ear.

Forty-third build (1 January 2027, stable 30 fps, room camera and original trick cutscenes): the owner asked to
apply the original-game findings to Mr. Domino 2 because it needs a stable frame rate and must function like
the original.
- **Camera rail (`tools/gen_camera.py`, `tools/stage_data.py`, `editor/model.js`, `editor/editor.js`, `src/main.c`):** anchors now have six values `[s, back, height, pitch, yaw_offset, side]`; the editor and generators accept, edit and check the lateral `side` offset (negative = character moves right/up on screen). Stage 1 has 8 anchors (two per room quarter), stage 4 has 24, stages 2, 5, 6, 7 and 8 have 18 each and stage 3 has 22. Stage 1 cycles its room keys every loop quarter: wood `(670,650,32,32,170)`, chessboard `(660,640,32,31,160)`, rug `(690,510,32,22,20)`, green numbered board `(700,500,31,8,-105)`. The chase camera smooths yaw and side offsets and adds a white room-change flash on stage 1. Regenerated `stages/stage01..08.json`, `src/stages.h` and `editor/stages-data.js`.
- **Trick timing (`src/main.c`):** `CUT_LEN=30`, `CUT_CUT=22`, `POP_TIME=45`. Pad firing waits for `d->tilt >= FALL_NEXT`; `cut_finish` pays the chain, sets the popup timer to 45 frames, calls `knock_between(cut_from, cut_link)` and sets `chain_i=cut_link` with no post-cutscene hold. The cutscene is one continuous shot (no second fake row, no trick-name banner) with an eased push-in/out around the gadget, and the camera stays on Mr. Domino during chain fall instead of targeting the chain head. One shared side rule (`gad_side`, `gad_lat`: positive-lat pads on the + side, zero/negative pads on the - side) drives the drawn gadget, cut effects, roll direction and camera, so they cannot disagree.
- **Frame rate and cutscene framing (`src/main.c`):** close-up distance `420 - ease*10` (420 -> 340 -> 420, last frame at 420); the camera is placed directly behind the aim ray at the drawn gadget (world position from `gad_lat`, `cyaw = pa + gsign*28`, outside looking back across the board), so the reacting gadget is centred on screen. Cut effects were trimmed by one tile and eight diamonds; `ui_disc()` draws HUD discs in 2-pixel-high bands; during a cutscene only the reacting gadget, scenery, room floor and board are drawn (other dominoes, tiles, gadgets and the character are hidden). On pcsx_rearmed all four stage-1 cutscenes hold exactly 2 emulator frames per game frame (30.0 fps); the cutscene state was about 23.4 fps before the pass.
- **Tests:** `ds/tests/domino2_host_dump.c` sections 12/13/29 updated and a new 29b check projects every pad's drawn gadget through the cutscene camera on all stages and parts (including centre-lane pads), and checks the shared side rule; editor tests now check six-value anchors, side -200..220 validation, rejection of five-value anchors and `cameraAt` side interpolation. Host harness ALL OK; `node ds/tests/test_domino2.js` 737 pass 0 fail; `node ds/tests/test_domino2_editor.js` 121 pass 0 fail; `gen_camera.py --check`, `stage_data.py --check`, `make_editor_data.py --check`, `make_track.py --check` pass.
- **Seen in pcsx_rearmed (HLE BIOS), final disc:** Quick Mart run: Mr. Domino lower-left on wood and chessboard, center on the red rug, upper-right on the green numbered board (character median x about 198..200, y 90..136); fully white room-change flash at the room boundary; chain fall keeps Mr. Domino in frame; four cutscenes in the run each last 30 game frames (exactly 2 emulator frames per game frame = 30.0 fps) with the reacting gadget centred and no trick-name banner: SODA TOWER cans, REGISTER JACKPOT register, ICE CREAM FREEZE freezer and BARCODE SCAN scanner; the popup timer is 45 frames (the `150` after the first and third cutscenes is replaced when the next cutscene starts 9 game frames later; the `150` after the second cutscene and `120x4` after the last run their full 45 game frames); post-cutscene view returns to Mr. Domino; play and chain states 30 fps.
- **New disc (43rd build):** `mr_domino_2.bin` 388,827,936 B (165,318 sectors), md5 `e91d60bbc8059aa894eb17079ab4d5fc`; `mr_domino_2.cue` 347 B, md5 `2c099148e1ab6978d4a9fea92336783c`; `mrdom2.exe` 978,944 B, md5 `d9f7de9e43c10cbda7aeb2b83991a848`; `mr_domino_2.zip` 337,471,580 B, md5 `6bdfccc314b67f989345e6e02fffc266`, GoFile https://gofile.io/d/sLjlkpLf (size and md5 match the upload response).
- **NOT VERIFIED:** real PSX hardware and the RG DS Plus; stages 2-8 in the emulator (host harness and generator checks only); audio by ear; exact original hardware frame rate.

Forty-second build (1 January 2027, camera and music): the owner reported Mr. Domino off screen because the
camera was too far back, awkward corners, the game freezing or lagging on tricks, unclear tricks that took
about five minutes, and "also the audio still doesn't work". Camera: rails retuned from the real character mesh
bounds (`chars.bin`: Mr. Domino x -68..68, y 0..180, z -14..14) and the original capture framing (character box
about 38 x 50 px at x 86..123, y 135..184): chase rail back 670 - 20*at (+/-8), height 650 - 15*at, pitch
32 + at, yaw offset 32, lateral camera offset +170; removed the `chase_back_to` scenery pull-in that dragged
the camera to 190 and cut off Dom's feet on almost every lane point. Music: replaced the CD-XA stream with raw
SPU ADPCM in `MOV/MUSIC.VAG` streamed with 2x `CdRead` data reads into a 64 KB RAM ring and played on SPU
voices 20/21 from two 8 KB buffers (`tools/vag_encode.c`, rewritten `tools/make_music.py`, `src/bgm.h`,
`CMakeLists.txt`, `iso.xml`, `src/main.c`). The SOUND MIXING/credits text now says the songs play from the SPU.
Host stand-ins (`ds/tests/host/psx/psx_host.h`, `psxetc.h`, `hwregs_c.h`) gained SPU/CD-DMA/IRQ stubs;
`ds/tests/domino2_host_dump.c` section 25 now checks the SPU stream (voices 20/21 at 44,100 Hz, CdRead speed
mode without CD Audio/XA, ring fill, song loop wrap, SPU IRQ chunk moves and loop offsets, refill, per-screen
songs, GAME OVER fade and dummy park, left/right BGM voice volumes) and section 29 checks the new camera rail
ranges and framing. Checks: host harness ALL OK; `node ds/tests/test_domino2.js` 729 pass 0 fail;
`node ds/tests/test_domino2_editor.js` 114 pass 0 fail; `gen_camera.py --check`, `make_editor_data.py --check`
and `gen_routes.py --check` pass. Seen in pcsx_rearmed (HLE BIOS): decoded audio from `AUDIOOUT` with
`pcsx_rearmed_noxadecoding=enabled` and `pcsx_rearmed_nocdaudio=enabled`: title matches `t8_c4.wav` from 0.000 s
(correlation 0.99), Quick Mart matches `t2_stage1.wav` at 1:1 speed (correlation 1.00), 1,096 chunks played in
a 200 s run with zero underruns, 1,029 chunks in a 183 s attract run with zero underruns; screenshots at frames
3000, 6000 and 9000 of a run show Mr. Domino fully in frame, lower-left and upright on the checkerboard track.
New disc (42nd build): `mr_domino_2.bin` 388,830,288 B (165,319 sectors), md5
`eceaa9e784a18ef27a6d5c7e1f8f7551`; `mr_domino_2.cue` 347 B, md5 `56b75f632cb101a11c81a660d280cb3c`;
`mrdom2.exe` 980,992 B, md5 `69264fcd3221ec91003b4b6e8f913b1e`; `mr_domino_2.zip` 337,475,809 B, md5
`bb17d5dde57fc363dd6abe7c87f93d53`, GoFile https://gofile.io/d/YIsMSCnJ .
- **NOT VERIFIED:** the RG DS Plus and real hardware; sound by ear (checked by decoding the WAV and matching
the source songs, not by listening); the films' own XA audio needs CD-XA decoding, so with XA decoding off the
films are silent; trick timing/HUD were not rechecked by hand in the emulator (host chain timing checks pass).

Forty-first build (1 January 2027, clear checkerboard track tiles): the owner said the original track has a
checkerboard kind of look on every level (some like concrete, some like floor tiles), and that each walkable
tile must be clearly separate so the player can see where dominoes can be placed. All eight stage boards were
checked in the emulator (temporary one-stage boot builds, not committed; source restored).
- **Board (`src/main.c`, `BMAT` / `board_mat` / `draw_board_cell`):** `BMAT[11]`: every material now has a
  strong light/dark checker pair (host check: RGB sum gap 120 or more) and a dark seam; new material 9 concrete
  slabs (grey checker, aggregate specks) and material 10 glazed tile floor (pale aqua/teal checker, highlight
  edge), styles 9 and 10. Stage boards `BM={0,10,1,4,0,9,7,8}`: Quick Mart keeps its four original boards per
  quarter (wood, chessboard, red rug, green numbered; branch wood); Toy Store glazed tile floor; Diner
  chessboard; Arcade neon; Beach wood planks; Train concrete slabs; Factory iron; Battlefield field. The rule
  zone (freezer, lift, spill, conveyor) now uses the board's world-grid checker parity and two strong tones
  (4/8 of its colour) instead of route-row stripes.
- **Tests:** host harness 719 pass 0 fail (new check: all 11 board materials have a strong light/dark pair;
  board_mat expectations updated); `node ds/tests/test_domino2.js` 725 pass 0 fail; `test_domino2_editor.js`
  114 pass 0 fail; all five generator `--check` tools pass.
- **Seen in pcsx_rearmed (HLE BIOS), final disc:** boot notice, title, Quick Mart run: wood planks, blue/white
  chessboard, red rug (with the blue freezer-zone checker) and green numbered board as strong two-tone
  checkers with dark seams. With temporary one-stage boot builds (not committed): Toy Store glazed tile
  checker, Diner blue/white chessboard, Arcade neon checker, Beach wood planks, Train concrete slab checker,
  Factory iron checker, Battlefield green field checker; every cell is a separate square and Mr. Domino,
  dominoes, tiles and switches sit on single cells.
- **New disc (41st build):** `mr_domino_2.bin` 400,089,312 B (170,106 sectors), md5
  `23cc58b537886aae6ed5ce16394d2b1f`; `mr_domino_2.cue` 347 B, md5 `f730d238f7f4fa3ec762d6cfd135a94f`;
  `mrdom2.exe` 978,944 B, md5 `cd784f417fe690f5ab0a69d820c346dc`; `mr_domino_2.zip` 322,883,164 B, md5
  `f7a75b73ac81dfcd32223839e7fd6ba3`, https://gofile.io/d/qF7iL0si .
- **NOT VERIFIED:** the RG DS Plus and real hardware, sound by ear, the original disc re-run (not on this
  machine); the stage 2-8 material choices are this build's reading of the owner's description, not captured
  proof (only stage 1 captures exist).

Fortieth build (1 January 2027, the original-look pass): the owner: "we need to do all of those things, all of
them" after the comparison and eight-step plan. All eight steps were built:
- **Camera (`tools/gen_camera.py`, `src/main.c`):** high angled room view: back ~380, height ~1010, pitch ~54
  degrees, yaw offset +34 degrees (old: back ~760, height ~720, pitch ~39, yaw 0); the chase aims 40 units
  ahead of Mr. Domino so he sits in the lower centre; `chase_back_to`
  pulls in to 200 and the fallback rail is the new view. The lane runs diagonally up the screen like the
  original captures.
- **Board materials (`src/main.c`, `BMAT` / `board_mat` / `draw_board_cell`):** nine materials (wood planks,
  chessboard, red rug, green numbered, neon, sand, steel, iron, field) with two tones, a seam colour and cell
  detail (grain lines, gold rug trim, numbered pips, ripples, rivets, hazard edges, tufts). Quick Mart turns
  through the original's four boards per quarter of the main loop (branch wood); the other stages use one
  theme material each (Toy Store rug, Diner chessboard, Arcade neon, Beach sand, Train steel, Factory iron,
  Battlefield field). The board has one outer ring cell each side of the lane.
- **Rooms (`tools/gen_stage_art.py`):** Quick Mart room floor is dark wood parquet: `floor_flat` paints four
  plain plank room boards and the road/edge strips in the palette's one wood tone C(132,92,52) with black seams
  (no dither, no accent dots; new `pwood` painter), `floor_dim` 0.90, 0.86; six of the other seven stages' room
  floors are darkened by 0.06 to 0.20 (Train unchanged); perimeter kerb walls raised 140 -> 240. Also fixed a
  palette-cache bug in `Atlas.save`: the nearest-colour cache was keyed by colour only, so slots on palette 1
  could take palette 0's index (now keyed by palette); this was why the first plank colours came out cream and
  orange in the emulator.
- **Objects on the cells:** each stage has two `edge` scenery rows at lat 300 (the board's outer ring column for
  the 220 and 240 lanes; both sides of the lane), snapped to the 100 grid: milk/cereal/soda, blocks, ketchup,
  tokens, beach balls, tickets, barrels, marbles, soldiers. Scenery counts 128/128/128/128/128/128/121/90.
- **Flat tiles and gold kite (`src/main.c`):** floor tiles are the sprite alone on the cell (no rim, ring,
  glow or gem; white flash behind on hit); switches are a flat state-colour square with the picture; the
  arrow is a small plain two-tone gold kite (252,214,64 / 206,158,36; tip 34, back -26, side 28, notch -7)
  with no dark underlay, two cells ahead.
- **Status display (`hud_play`):** green gem over seven chain links (silver, orange, red when low); required
  tricks are silver beads; orange score and "points"; domino tile + yellow triangle + yellow count bottom
  right. POWER bar and the three dark panels removed. Mini-map off by default, new OPTION row "MINI-MAP
  OFF/ON" (fifth row, OPENING moved to sixth).
- **Details:** green pre-placed dominoes (green 16-colour domino palette uploaded at VRAM 768,481; four green
  dominoes stand on the outer ring at the start of every part, decorative); gold spark ring of ten sparks in
  `draw_cut_fx` around the firing pad.
- **Tests:** generators re-run (`gen_camera.py`, `gen_stage_art.py`), `stage_data.py`, `make_editor_data.py`;
  all five `--check` tools pass. Host harness 718 pass 0 fail (six new checks: 4 OPTION MINI-MAP and 2
  board_mat; the camera rail B10, scenery-count and arrow checks were existing checks edited);
  `node ds/tests/test_domino2.js` 724 pass 0 fail; `test_domino2_editor.js` 114 pass 0 fail.
- **New disc (40th build):** `mr_domino_2.bin` 400,089,312 B (170,106 sectors), md5
  `f6c7c9caae40cdfd9f5fdc34038c2b3f`; `mr_domino_2.cue` 347 B, md5 `f730d238f7f4fa3ec762d6cfd135a94f`;
  `mrdom2.exe` 978,944 B, md5 `480e1e22440a2787d497f60fe3906901`; `mr_domino_2.zip` 322,876,396 B, md5
  `70f6fb9d88d052f7779e91002d036a73`, https://gofile.io/d/rHH7cKme .
- **Seen in pcsx_rearmed (HLE BIOS), final disc:** boot notice, title, attract run; Quick Mart run: high
  angled view, lane diagonal, Mr. Domino fully in frame lower centre, dark wood parquet room (brown planks,
  black seams), wood board on the first quarter then blue/white chessboard, red rug and green numbered board,
  objects standing on the board's outer ring cells (lat 300), flat recover/accel/switch tiles, small two-tone
  gold kite turning with the lane, original-style HUD, green pre-placed dominoes, long row of white laid
  dominoes, "FREEZER LANE!" cue.
- **NOT VERIFIED:** RG DS Plus, sound by ear, stages 2-8 visuals in the emulator (their regenerated textures
  and edge-row positions are checked only by generators and the host harness), room walls in frame, OPTION
  mini-map row on screen, the cutscene spark ring in an emulator frame, original disc re-run. See
  `docs/MR_DOMINO_2_ORIGINAL_LOOK_PASS.md` for what is observed and what is inferred.

Thirty-ninth build (1 January 2027, the original's square-cell board): the owner: the notes were not
trustworthy, the old builds added weird curves, the single tiles could not be seen or counted, and the original
shows the direction on the square tiles under Mr. Domino with the dominoes on those tiles. The stored captures
of the original 1998 game and the earlier overlay decode were read again (`CELL = 100`, board cells 100 x 100,
tiles and switches are fields of board cells; `docs/MR_DOMINO_ORIGINAL_BOARD_AND_TILES.md`).
- **Routes (`tools/gen_routes.py`):** every part is a rectilinear loop on the 100-unit grid, corners at 90
  degrees, no fillets, flat floor: stage 1 [-2400,-1900,2400,1900] start -1000; stage 2 [-2500,-1800,2500,1800]
  start -1100; stage 3 Diner L [[-1000,2200],[2700,2200],[2700,300],[500,300],[500,-2600],[-2700,-2600],[-2700,2200]];
  stage 4 [-2500,-2200,2500,2200]; stage 5 [-4300,-1000,4300,1000] start -2200; stage 6 [-3400,-2300,3400,2300]
  start -1600; stage 7 parts [-1100,-800,1100,800] / [-1200,-900,1200,900] / [-1100,-800,1100,800]; stage 8
  [-1200,-900,1200,900] lane 240. Lengths 17216 / 17216 / 20416 / 18816 / 21216 / 22816 / 7616 / 8416 / 7616 / 8416.
  Branches rectilinear on the grid: STOCKROOM DETOUR 4800, SHELF CLIMB 4000, SAND RAMP 4992, FOOTBRIDGE 4800.
  `gen_routes.py --check` checks corners, grid steps and branch grid; `gen_stage_art.py` regenerated the stage
  art and JSON (scenery counts 92/86/79/89/80/114/83/54, no prop within lane+30); `gen_camera.py`,
  `make_track.py`, `stage_data.py` and `make_editor_data.py` regenerated `src/tracks.h`, `src/stages.h` and
  `editor/stages-data.js`; all `--check` tools pass.
- **Board and dominoes (`src/main.c`):** `draw_board` / `draw_board_cell` draw the 100-unit checkerboard of
  square cells on the main loop and every branch (world grid parity two tones, dark seam cell behind the tile;
  corner = cross of cells); `place_cell` snaps each domino to its cell centre; the rule zone is a cell checker.
  The smooth gold track band, kerbs, chevrons, the cyan heading kite and the gold gem over the first domino are
  removed.
- **Direction:** `draw_dir_arrow` draws a flat notched gold arrowhead with a dark underlay on the lane cell four
  cells ahead of the player, in world coordinates, pointing from that cell to the next grid cell; it follows the
  turns.
- **One-cell tiles and pads:** floor tiles are one 100 x 100 cell (rim 49, colour 46, ring 43, original 80 x 80
  sprite 40 half), trick pads one cell (rim 49, state band 46, ring 39, material 37, gadget picture 35 half)
  with a small state-coloured gem (radius 14) at height 140; the floating gem over floor tiles is removed; pad
  rugs in `tools/gen_stage_art.py` are 128-unit boards on a 144-unit border in the stage art floor mesh behind the
  board cells (not one cell; the visible pad is the one-cell pad drawn in `draw_world`).
- **Bug found and fixed in the emulator pass:** the seam cell and the tile were at the same ordering-table bias,
  so the seam drew in front of its tile and hid the whole far lane under a dark strip; the seam now draws at
  bias 4 behind the tile (-4). A second pass moved the gold arrowhead from 2 to 4 cells ahead and made it
  bigger and brighter, because at 2 cells it sat behind Mr. Domino's head, and removed the floating gems that
  covered the rows ahead.
- **Review fixes (same day, in the final disc):** the notes file was corrected (sections 1 and 3 now separate
  what the captures show from what is inferred; the gold marker's function and the lane width are marked
  inferred); the domino foot shadow went from a 78 x 78 dark square (24,22,36) to a 50 x 50 soft brown patch
  (58,44,26) so the cell tile shows around a standing domino; the last board row of a branch and the arrowhead
  at a branch end now step onto the join cell instead of wrapping to the fork; stale comments fixed; new host
  checks (section 13e) prove every board row and arrowhead step is one 100-unit cell along one world axis on
  all stages, parts and branches (>1500 rows, >20 corners).
- **Tests:** host harness 712 pass, 0 fail; `node ds/tests/test_domino2.js` 718 pass, 0 fail (expectations
  updated for the new grid geometry: scenery counts, snapped pad/tile positions, loop lengths, branch counts);
  `node ds/tests/test_domino2_editor.js` 114 pass, 0 fail.
- **Disc:** `mr_domino_2.bin` 400,025,808 B (170,079 sectors), md5 `b6afb5b6e175219d09bee98009a2b69f`;
  `mr_domino_2.cue` 347 B, md5 `9c9bce5cb304dc0e4917b294d7c10542`; `mrdom2.exe` 974,848 B, md5
  `fb29fc6301769ce37bd1300927c491cd`. Zip `downloads/private_real_build/mr_domino_2.zip` 322,851,574 B, md5
  `34b484bf7a18a6d2dc0fc45c5004c5a7`, on GoFile https://gofile.io/d/Sj9VO4uy (upload response md5 and size
  match).
- **Seen in pcsx_rearmed (HLE BIOS), final disc:** splash, memory-card notice, title; Quick Mart run and attract
  demo with the square-cell checkerboard, one domino per cell, the gold arrowhead ahead (up the lane, then right
  at the first corner), one-cell recover/accel tiles and one-cell trick pads (red required, green armed, gadget
  picture, small gem), the blue rule-zone cell checker, the trick cutscene camera on the board and the flow on
  to the next stage. **Not verified:** the RG DS Plus, sound by ear, stages 2-8 and branch forks/joins in the
  emulator, the original disc re-run (the disc image is not on this machine now).

Thirty-eighth build (31 December 2026, the owner's four faults fixed): the owner said the same four faults were
never fixed: (1) the domino at the start (the boot memory-card notice) and on the title screen looked like a
crude pixel domino, not Mr. Domino; (2) the title screen was still messed up; (3) the direction of travel was
impossible to read and the zigzag levels made the game unplayable; (4) the trigger tiles and trick tiles showed
only half the tile and could not be read.
- **Mr. Domino on the notice and the title (1, 2):** new `tools/make_hero_sprite.py` turns the real playable
  character's own model render (`tools/title_char.png`) into two crisp 2D flat-tile sprites
  (`build_assets_local/titlespr.bin` 67 x 88, `noticespr.bin` 46 x 60: white body, curled quiff, face, divider,
  five pips, arms and legs, 1 px dark outline; 8-byte records, read by `draw_spr()` in `src/main.c`).
  `src/main.c` draws `noticespr_bin` at (137, 124) on the boot notice instead of the drawn domino block, and
  `titlespr_bin` at (32, 112) on the title instead of the tiny live 3D model (`title_hero()` is removed).
  `tools/make_title.py` makes the sticker text three larger bold lines (fonts 8.0/7.2/7.6) in the white cut-out
  label, 96 px tall at x 227..314; the title picture was rebuilt. `tools/export_assets.py` runs the sprite tool;
  `CMakeLists.txt` `EXE_ASSETS` adds `titlespr noticespr`.
- **Course direction (3):** `tools/gen_routes.py` builds every part from the clean base ring only: rounded
  rectangles for stages 1, 2, 3, 4, 5, 7, 8 (Diner is the L-shape) with flat height 0, no chicanes and no extra
  side branches; only the four planned detours remain (library stockroom, toy store shelf climb, boardwalk sand
  ramp, station footbridge) and every other part is one clean ring. All 10 parts pass `gen_routes.py --check`.
  `tools/gen_camera.py` puts the camera straight behind the walker (yaw offset 0, was 22) at back ~730-780,
  height ~690-730, pitch 39-42 (B10 range), so the lane ahead runs up the screen. Big white road arrows with a
  dark brown underlay (160 units wide, built in one local frame so they stay whole on bends) repeat every 300
  units on every route (`ZB_ARROW -7`). A cyan diamond kite with a tail bobs over the player's head. A
  bottom-left course mini-map (76 x 58 dark panel) shows the loop in gold, the white start bar, the required
  trick pads as dots (red = not fired, orange = armed, green = fired) and the player as a white dot with a cyan
  heading arrow. The zebra band is brighter (242,202,96 / 208,166,62).
- **Trigger and trick tiles (4):** floor tiles are 188 x 168 units (dark rim, pulsing colour pad, dark inner
  ring) with the whole 128 x 128 icon on top; trick pads are 184 x 168 units (dark rim, state-coloured edge,
  dark inner ring, stage-material top) with the gadget's own 120 x 112 picture on top. Every layer sits one y
  step higher and one zbias in front of the layer below (rim -8, edge -9, ring -10, top -11, picture -12), so
  nothing clips the picture. The old tile was a 132-unit square, smaller than the 150 x 140 area that triggers
  it and half hidden by its own rim and the gold band.
- **HUD:** dark 50 % panels behind the top-left cluster (3,17,156,33), the day gauge (4,38,22,76), the score
  (SW-104,2,102,22) and the piece counter (SW-62,SH-28,60,27), so they stay readable over scenery props; the
  POWER label is pale yellow (252,232,150).
- **Stage art and data:** `tools/gen_stage_art.py` regenerated all 8 stages on the clean rings (floor, props,
  palette, gadget pictures; scenery counts 96/86/85/88/84/113/72/53); `make_track.py`, `stage_data.py` and
  `make_editor_data.py` regenerated `src/tracks.h`, `src/stages.h` and `editor/stages-data.js`; the stage JSON
  tricks, tiles, intruder and original branches are unchanged (65 switches, 14 optional; 10 parts).
- **Tests:** `node ds/tests/test_domino2.js` 715 pass 0 fail (host harness 709 checks; expectations updated for
  the clean rings: branch counts 1/1/0/0/1/1/0/0, scenery counts, centre-lane lap test, camera B10 check);
  `node ds/tests/test_domino2_editor.js` 114 pass 0 fail; `gen_routes.py --check`, `gen_camera.py --check`,
  `make_track.py --check`, `stage_data.py --check` and `make_editor_data.py --check` all pass.
- **Disc:** `mr_domino_2.bin` 400,011,696 B (170,073 sectors), md5 `9d532da008cab6dc240d1e2f5983ce28`;
  `mr_domino_2.cue` 347 B, md5 `31107d53e526366496925356f6f929be`; `mrdom2.exe` 970,752 B, md5
  `a770ac01957c1ae8255048db843285bf`. Zip `downloads/private_real_build/mr_domino_2.zip` 322,546,302 B, md5
  `207884530b2a882db300e6226ca826c6`, on GoFile https://gofile.io/d/t9J9hvaF.
- **Seen in pcsx_rearmed (HLE BIOS):** boot notice with the Mr. Domino sprite; title with the crisp Mr. Domino
  and the readable sticker; Quick Mart run and attract run with the straight-behind camera, white road arrows,
  big fully visible tiles and pads, HUD panels, the cyan head kite and the mini-map. **Not verified:** the RG DS
  Plus, sound by ear, a human playthrough of stages 2-8, the other stages' art in the emulator (host harness and
  Python checks only), trick cutscenes with the new pad art.

## Testing without a console or the disc

`node ds/tests/test_domino2.js` (from anywhere) compiles the whole engine against stand-in PlayStation headers
in `ds/tests/host/psx/` and stand-in asset blobs in `ds/tests/domino2_host_assets.c`, then plays the game on the
PC: title, opening, menu (with and without CONTINUE), OPTION rows, per-stage ranking, the lay-button assignment,
the five characters and their meshes and animation files, locks and unlocks, character traits, SELECT NUMBER pips,
SLOW/FAST, the original rules (run alone, steer, speed, lay and stop, lap bump into the chain, gap stops the chain,
hint link, stamina drain, GAME OVER and continues, recover / reset / accel / decel tiles, trick switches armed and
fired, per-stage trick counts, optional switches, intruder stumble), the ROM rank ladder and placing, results
values, the pause menu rows, and a scripted player (`bot_pad`) that clears Stage 1 -> ... -> Stage 6 by firing
every trick, then the final title with the total kept. It also tests the save block (pack, checksum, unpack), the
memory-card format/directory/checksums, the card menu (FORMAT -> SAVE -> LOAD), the CONTINUE flow, the OPTION
OPENING replay, that `src/tracks.h` and `src/stages.h` match the stage JSON files (two generator `--check`
  runs), clears all seven new stages including the three factory parts and optional branch switches, and checks
that the overlay decoder passes its selftest: 324 checks, 0 failed. The CD-ROM stand-in in `ds/tests/host/psx/` feeds the same stage files through the engine's `cd_load()`
path. It checks the rules and the screen flow, not the console's pictures or timing. `cc` is the only tool it
needs.
