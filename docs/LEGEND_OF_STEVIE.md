# Legend Of Stevie — engine decision and first 3D prototype

Added 2026-12-13. This is the working plan for the owner's *Legend Of Stevie* specification: a 3D open-world
adventure for the original Nintendo DS, Ash as the player, Stevie as the sister he is looking for.

The first thing the specification asks for is proof, not menus: **three small experiments** (A: large textured
terrain with distant mountains, B: an animated character with a camera and collision, C: several loaded terrain
sectors with stable performance) before the engine is locked. Those three now run in one ROM and are measured below.

The first fight loop runs in the same ROM since 2026-12-13: **one husk** (patrol, sight, chase, attack, hit reaction,
death, respawn), **one sword** with a light and a heavy swing, and **one chest** that opens when a swing reaches it.
That is the specification's first playable build, not only movement. **Two enemy types** run since the same day: the
husk above and a **slow armoured brute** with 180 health that raises a shield guard, so a plain swing bounces off it.
The same day added a **third type, an archer** that keeps its distance and shoots arrows, a **shield for Ash** (`Y` on
the ground), and a **sword that wears out** until it breaks.

## 2026-12-17 — Opening cutscenes, goal guidance and touch fix (WP-7.147)

Owner: the game dropped you into the plateau with little explanation and no cutscene showing what to do or where to
go, and the bottom touch screen did not work. Fixed in `ds/engine/stevie3d/source/main.c` and `story_data.h`.

- **Opening cutscene**: a new game (title/slot screen, not a loaded save) plays six illustrated cards over the
  slowly orbiting plateau: THE PLATEAU, THE HOLLOW KING, ASH AND STEVIE, FIND OLD MAN STEVE (Old Man Steve's pixel
  face), YOUR QUEST and CONTROLS. A, RIGHT or a tap turns the page; B, START or SELECT skips. The world and Ash stay
  still during the scene. The last page sets `SF_INTRO`; a loaded slot skips the scene.
- **Midpoint cutscene**: when Ash's four missions finish, a two-page THE HOLLOW KING WAKES scene plays once before
  the sky darkens. The five ending pages now share the cutscene's dimmed title art and gold frame.
- **Guidance**: `mission_now()` reads `NEXT: TALK TO OLD MAN STEVE` on a new game, and `mission_target()` sends the
  gold beacon, map marker and inventory arrow to Old Man Steve `(2, 16)` until the Anbernic Slate is owned, then
  to the chest `(4, 11)` and the existing chain. The inventory NEXT line shows a gold camera-relative arrow and the
  distance in metres (`xd`/`zd` from `dbgGoalX`/`dbgGoalZ`).
- **Touch fix**: `step()` brace-initialized `touchPosition` as `{ mb->px, mb->py, mb->rawx, mb->rawy }`, but
  libnds's struct order is `rawx, rawy, px, py`. Raw ADC values (2400, 288) landed in `px/py` and failed the
  256x192 test, so no tap ever fired. `step()` now reads libnds buttons masked to `0x03FF` (X/Y from the mailbox),
  takes the pen from `mb->keyxy & KEY_TOUCH` and `mb->rawx/rawy/px/py`, fills `touchPosition` field by field and
  latches a valid position (`rawx && rawy && px < 256 && py < 192`) so `penNew` fires on the first frame. Pause menu
  rows also answer taps. Tabs, CLOSE, slot cards, cutscene pages and pause rows respond to simulated pen taps.
- **Checks**: new `ds/engine/stevie3d/intro_check.py` (all pass); `story_check.py` updated and passing; gfx, face,
  tune, cook, chem, region, shrine and camp checks updated to skip the opening cutscene and all pass.
  Release ROM 490,372 B md5 `b33aa162c481211da610294241319cef`; shots `shots/stevie3d_intro_plateau.png`,
  `stevie3d_intro_steve.png`, `stevie3d_intro_controls.png`, `stevie3d_goal_arrow.png`, `stevie3d_cut_midpoint.png`,
  `stevie3d_touch_tune.png`, `stevie3d_touch_map.png`, `stevie3d_touch_pause.png`, `story_intro.png`,
  `story_midpoint.png`. Not verified: RG DS Plus, DraStic, real hardware, audio by ear, real-pad play, EEPROM
  power-off saves; the level-page marker drag was not separately run.

## 1. Decision: BlocksDS + libnds 3D, with Nitro Engine kept optional

| Option | Verdict | Why |
| --- | --- | --- |
| **BlocksDS + libnds 3D** | **Chosen** | Installs here, builds a bootable `.nds`, documents the DS 3D hardware directly, and gives full control of the vertex budget, fog, culling and fixed-point maths. The prototype below is built and booted with it. |
| Nitro Engine | Not adopted yet | It gives models, animations and collision, but it would decide the scene architecture for us and it is not installed in this workspace. It is still the best candidate for the *model and animation layer* once Ash's mesh and rig exist (see `docs/STEVIE_ASSET_SPEC.md`). |
| Custom software renderer | Rejected | The DS 3D core rasterises for free; a software renderer would spend the CPU the open world needs. |

The engine lives in `ds/engine/stevie3d/` and is built exactly like the other DS engines:

```
cd ds/engine/stevie3d
WONDERFUL_TOOLCHAIN=/tmp/bd BLOCKSDS=/tmp/bd/thirdparty/blocksds/core \
BLOCKSDSEXT=/tmp/bd/thirdparty/blocksds/external \
PATH=/tmp/bd/toolchain/gcc-arm-none-eabi/bin:$PATH make -j8
```

Result: `nr_stevie3d.nds`, **268,164 bytes**, md5 `35562a2af17a88d8d05a9e00dbdf8d30`. It boots on the Notareal logo/title
screen (a no-key boot at frame 120 is that title) and auto-moves to the three-slot save menu at about 0.5 s of play.

## 2. What the prototype proves

### Experiment A — large textured terrain with distant mountains

- One heightfield of **384 × 384 m**, sampled every 2 m (193 × 193 heights), generated at boot from a sine mix plus
  a northern ridge and an eastern rise. Boot is instant because the height function uses a 512-entry sine table
  instead of `sinf()` (the first version spent 2–4 s in `sinf()` and broke the two-second rule).
- Terrain is drawn as textured quads, 2 m cells near the player, 4 m cells past the first sector ring. The texture is
  a **64 × 64 direct-colour grass tile (8 KB of VRAM)** built in RAM at boot and uploaded once. Since 2026-12-16 the
  tile repeats every eight 2 m cells (16 m) on the world grid, so the bluegrass texture is visible instead of
  stretching over the whole map.
- Each quad is tinted by height (rich valley bluegrass → sunlit pasture → upland grass → limestone ridge) and by
  slope, and hazed toward the sky colour with distance, so the far edge of the world blends into the backdrop instead
  of ending in a visible square. There is no snow tint on this Kentucky-style foothill palette.
- The mountain range is a **two-ridge ring drawn around the camera** at 380 m and 480 m, 64 segments per ridge,
  generated once. Since 2026-12-16 the ridge heights are lowered to rolling foothill profiles (about 15 m front,
  22 m back), the bases drop to −90 m behind the terrain, and both rings use a **64 × 64 direct-colour rock tile
  (8 KB of VRAM)** with tan sandstone ledges, cool gray seams, moss and dark bedding cracks. It is a backdrop, not
  world geometry: it never moves relative to the player, so it cannot be walked to. Real distant terrain must use the
  streaming system instead (see §6).

### Experiment B — Ash, camera and collision

- Ash is 10 coloured boxes (about 60 quads): boots, tunic, head, hair, two arms, and a paraglider wing when gliding.
- Third-person camera 6.5 m behind, pitch 0.42, clamped above the ground so a hill cannot swallow it.
- Movement is camera-relative (D-pad), walk 5 m/s, run 9 m/s (X), jump (B), climb steep ground while stamina lasts
  (A), glide in the air (Y). Stamina drains when climbing and gliding and refills on the ground.
- Collision: heightfield sampling for the ground, circle collision for the four stone pillars. Ash can walk every
  slope (steep ground is slower), which matches the "climb anything" goal better than invisible walls.

### Experiment C — sector streaming

- The world is **16 × 16 sectors of 24 m**. Only sectors inside the draw radius are emitted; each sector is drawn at
  2 m cells inside the first ring and 4 m cells outside it.
- `SELECT` cycles the draw radius 1 → 4, which also flips the near-ring detail between fine and coarse. The touch
  screen shows the count of drawn sectors, polygons and vertices, and the geometry load against the DS limit.

### Experiment D — the first fight loop

- **One husk.** It walks a three-post patrol at 1.5 m/s, sees Ash inside 16 m (or 4 m in any direction), says
  `THE HUSK SAW YOU`, chases at 3.6 m/s, winds up for 0.45 s and strikes for 12 damage inside 2.9 m, then recovers.
  A sword hit stuns it, and a heavy one knocks it back 1.8 m. At 0 health it sinks into the ground, the panel counts a
  kill, and a new husk wakes at the first post 6 s later.
- **One armoured brute.** It runs the same states and the same code as the husk, with different numbers: 180 health,
  14 damage, sight 13 m, patrol 1.0 m/s, chase 1.8 m/s, a 0.85 s wind-up, a 1.05 s recovery, a 3.1 m strike and a
  1.32× body. Its first
  post is in view of the spawn, so it arrives while Ash is busy with the husk. It **blocks**: inside 3.6 m and in front
  of Ash it raises an iron shield, and the guard meter (100 of 100) takes the hit. A blocked light swing does 4 damage
  and costs 30 guard; a blocked heavy does 9 and costs 56. At 0 guard the guard breaks: the brute is stunned for 1.3 s,
  the panel says `GUARD BROKEN - STRIKE NOW` and shows `OPEN`, and full damage lands. Guard builds back at 55 a second
  after 1.4 s without a hit, so a light swing is wasted on a fresh guard. A hit from behind is never blocked. It falls,
  sinks, and wakes at its first post 9 s later. The frame 120 boot check shows both melee enemies on the plateau, and
  the panel counts all three from the first frame.
- **One archer.** Same states, same code, another table row: 70 health, sight 13.5 m, patrol 1.2 m/s, chase 2.6 m/s, a
  0.95 s draw and a 2.20 s recovery, so it fires about every 3.2 s. It holds a **stand-off of 8.5 m**: it walks in until
  it is that far away, backs off if Ash closes, and shoots an **arrow** at 15 m/s aimed at his chest for 5 damage. The
  arrow is a drawn shaft that flies and lands, and the shield blocks it like any other blow. At 0 health it falls and
  is back at its first post 7 s later. Its first post is 19 m from the spawn, outside its own sight, so the archer
  joins the fight after the husk and the brute and not at the same moment.
- **A shield for Ash.** Holding `Y` on the ground raises a **round shield**: 6 stamina a second while it is up, 35 %
  walking speed, and a blow that comes at his front **or either shoulder** (about 220°) costs no health (the arms pay
  60 % of the damage in stamina plus 2.5). While the shield is up Ash turns to face the nearest enemy at any distance,
  so the pad alone keeps the shield between him and the fight, and only a blow from behind the shoulder line lands. The
  stamina number now sits next to the bar on the panel, so a shield that is running out can be seen.
- **The fight is tuned for a shield player.** These are the second-pass numbers. The first pass killed Ash on the
  plateau in about 20 s of sword work, and a player who held `Y` from the spawn lost 7 health to every arrow that came
  at his side and went down at about 90 s. The second pass gives the archer 5 damage and a 3.2 s cycle, the brute
  14 damage behind a 0.85 s wind-up and a 1.05 s recovery, and the shield the wide arc and the low block cost. Same
  scripted input in both runs (hold `Y` from frame 60, no attack, stand at the spawn), read back from the panel:

  | Time with the shield up | First pass | Second pass |
  | --- | --- | --- |
  | 25 s | 72 | 95 |
  | 45–50 s | 34 at 50 s | 80 at 45 s |
  | 60–65 s | 14 at 60 s | 65 at 65 s |
  | 80 s | 2 | 65 |
  | 90 s | 2, then Ash went down | 65 |
  | 120 s | 100 after the respawn | 65 |

  The second pass loses some health while the three enemies settle around the shield, then holds 65 from 65 s to 120 s,
  and Ash never went down. Evidence: `shots/stevie3d_tuning_before.png` (2/100 at 80 s) and
  `shots/stevie3d_tuning_after.png` (65/100 at 120 s).
- **One sword.** `A` is the sword. A tap swings light (0.34 s, 16 damage, 2.6 m, 4 stamina, 1 point of wear); holding
  `A` for 0.3 s and letting go swings heavy (0.62 s, 36 damage, 3.3 m, 20 stamina, a wide 72° arc, 3 points of wear).
  The swing turns Ash toward the nearest target inside 4 m, so the pad alone can land a hit. The blade is a drawn box
  with a gold guard, and it sweeps through 3.2 radians.
- **The sword wears out.** It lasts **30 points**, shown as `SWORD n/30` on the panel. At 0 it breaks: no more swings,
  the row turns red and the message reads `SWORD BROKEN - GO TO THE CHEST`. A broken sword is replaced by walking within
  3 m of the chest, or by going down and coming back at the spawn, so the loop never leaves Ash unarmed.
- **One chest.** It sits between the spawn point and the patrol. Any swing inside 2.6 m opens it: the lid stands up and
  the light inside shows. It gives **+25 maximum health** and heals Ash fully, once. It also holds a fresh sword.
- **Ash can lose.** At 100 health the husk needs nine blows. At 0 Ash is down for 2 s, then he is back at the spawn
  point with full health and a fresh sword, so the loop always continues.
- Everything above is drawn relative to Ash (see rule 7), including the husk's health bar, which turns to face the
  camera.

Measured in DeSmuME on this machine with the panel on screen:

| Draw radius | Sectors | Polygons | Vertices | Vertex load at 60 fps | Vertex load at 30 fps |
| --- | --- | --- | --- | --- | --- |
| 2 | 25 | 2,154 | 7,860 | 76 % | 38 % |
| 3 | 49 | 3,540 | 13,856 | 135 % | 67 % |

The DS 3D engine accepts about **614,400 vertices per second**; the table converts the counted vertices at 60 and at
30 frames per second against that figure. That is a hard number from the hardware, not a timing from an emulator.

**Frame time is not claimed.** The on-screen millisecond readout in DeSmuME moved between 1.6 and 33 ms for the same
scene and the same counts, so the emulator's timing is not a DS measurement. The polygon and vertex counts, the
sector count and the memory use are exact; the frame rate must be measured on the RG DS Plus.

### Experiment E — the level page (move the layout on the bottom screen)

- `SELECT` swaps the bottom screen for a **level page**: a top-down map of the 120 m around Ash, with the spawn point,
  the nine patrol posts (red husk, gold brute, green archer), the chest and the four stone props. Enemies are drawn
  where they stand and Ash is a cyan square, so a moved post or prop is seen at once.
- **L / R** pick a marker, the **D-pad** moves it at 26 m/s, **A** puts Ash 2.2 m south of it for a close look, **B**
  puts it back to its default, **X** changes the draw radius and `SELECT` closes the page. The panel's `LEVEL` tab and
  the page's `RADIUS` and `CLOSE` buttons are touch controls; the stylus path is written and not yet seen (§7).
- The map shows **120 m**, not the whole 384 m world: at world scale every marker fell inside a 13 px blob. A marker
  outside the window stops on the map edge but can still be picked and moved back in, so a post can be sent anywhere.
- The page edits the **same variables the game reads**: `POST` (copied from `POST_DEF` at boot), `chest`, `PILL`, and
  `spawnX/spawnZ` (used when Ash goes down). Nothing is copied on close, so the 3D view and every enemy change live.
- **Seen:** `SELECT` at frame 60 shows the page (`shots/stevie3d_level_page.png`); one 60-frame `RIGHT` hold moved the
  husk's first post from x = -3.5 to x = 9 and the page read `X 9  Z 4`; a test build with the chest selected moved it
  from `(3.5, 10.5)` to `(3.5, 2)`, `A` put Ash beside it, and a swing opened it: `CHEST OPEN: MAX HP +25`, Ash
  `125/125` (`shots/stevie3d_level_page_chest_open.png`).
- **The layout is not saved.** A reboot restores every default; `B` restores one marker at a time. The save file in
  §2F is written for it and untested (see §7).

### Experiment F — the fight-number page, so the game's numbers are not in the source (2026-12-14)

- `SELECT` now cycles three bottom screens: the panel, the level map and the **fight-number page**. The page lists all
  **49 numbers** the fight reads: 13 for Ash and the sword (light and heavy damage, reach and time, sword wear, chest
  health, walk, run, jump, stamina maximum, shield drain) and 12 for each enemy kind (health, damage, sight, patrol,
  chase, strike, body scale, radius, wind-up, wake, recover, ranged stand-off).
- **UP/DOWN** picks a row, and holding it scrolls (0.35 s, then every 0.05 s). **LEFT/RIGHT** changes the value, with the
  same hold to repeat. **B** puts one row back to its default. The values snap to their step, so a 0.05 s field cannot
  drift into `0.30000001`. **SELECT** closes the page and writes the save.
- The page edits the **same variables the fight reads**, and the macros that used to hold these numbers
  (`LIGHT_DMG`, `HEAVY_TIME`, `DUR_MAX`, the `FK[]` table) are gone: `FK` is a live copy of `FK_DEF`. So a new number is
  in the next swing with no rebuild and nothing copied on close.
- **Seen:** `shots/stevie3d_tune_page.png` (the page with row 14 `HUSK HP 100` picked out of 49), and
  `shots/stevie3d_tune_live.png` (after one `LEFT` the panel reads `HUSK 90/90 CHASE`, so the changed number is the one
  the fight is using). `shots/stevie3d_boot_tune.png` is frame 120 of a no-key boot: the plateau, as the boot rule needs.

### The save file (written, not verified)

- Closing a page writes a **264-byte record** to the cartridge EEPROM: a magic word, a checksum, the spawn, the nine
  posts, the four props, the chest, the 13 player numbers and the 36 enemy numbers. A blank or damaged record is
  refused and the game starts from the defaults.
- `ds/tools/dsrun.py` gained `--save`, `--savin` and `--savout`, so the harness can force a save type and carry a
  `.dsv` between runs. **The save is not proven:** in DeSmuME this ROM reports save chip type `-1` (no EEPROM) both
  with the ID probe and with the 8-byte write-and-read test the code falls back to, at save types 1, 2 and 5, and the
  probe was repeated at frames 60, 180 and 400 in case the chip was only ready later. Until a run shows the chip, the
  page prints `NO SAVE CHIP (TYPE -1) - LIVE ONLY` and nothing survives a power-off.

### Memory and assets in the ROM

| Item | Size |
| --- | --- |
| Heights (193 × 193 × 2 bytes) | 72.5 KB |
| Grass texture (64 × 64 direct colour) | 8 KB VRAM |
| Rock texture (64 × 64 direct colour) | 8 KB VRAM |
| Pre-built pine meshes (4 sizes) | 0.9 KB |
| Tree positions (up to 720 trees) | 5.7 KB |
| Mountain ring (2 × 65 points) | 0.8 KB |
| ROM | 115,588 bytes |

### Experiment G — the music, in the grime/industrial style of Wolverine: Adamantium Rage (2026-12-14)

- The brief is the owner's: a **grime / industrial** feel like the SNES *Wolverine: Adamantium Rage* soundtrack (1994,
  Dylan Beale). That music is now treated as the reference for the game: a **staccato square bass** answered by a
  **detuned copy** of itself, **short string-stab chords**, thin high **bleeps**, and **gated noise drums**, all raw and
  bass-heavy. Its own track "Tri-Fusion" is remembered as the sound grime would make eight years later.
- Two tracks of **32 steps** (two bars of 4/4 in sixteenths), written as note tables in `source/music.c`: **GRIME** at
  145 BPM (A minor: A–C–G–E) for the plateau, and **BOSS** at 168 BPM (E minor, chromatic bass, tritone stab, high E
  blips) for a fight. **The BOSS track comes in by itself** when a live enemy is within 9 m, so the music follows the
  game rather than a menu.
- The channel map is fixed and small: 8 bass, 9 the detuned bass (about ten cents high, so the two beat against each
  other), 10 and 11 the two notes of a stab, 12 bleeps, 13 the kick, 14 noise for the snare and the hats. Every note is
  **gated to its step**, which is what keeps the bass staccato and the drums from ringing into each other.
- Everything is **generated in code**: square waves, detuning and noise, so the ROM carries **no sample bank** and grew
  by about 3 KB. The notes go to the custom ARM7 through the same shared mailbox the input already uses; the ARM7
  writes the DS sound registers. No ARM7 change was needed.
- The music is **on the game-numbers page** as eight rows, so a player can change it without a rebuild: `MUSIC ON`
  (0/1), `MUSIC TRACK` (0 = auto, 1 = GRIME, 2 = BOSS), `TEMPO` (60–220 BPM), and the volume of the whole mix, the
  bass, the stabs, the bleeps and the drums (0–127 each). The page's footer prints the live state, e.g.
  `GRIME BAR 1 STEP 15  MUSIC ON`, and the same numbers go into the save record with the layout.
- **Seen in DeSmuME:** the eight rows on the page, and the footer counting the sequencer on:
  `GRIME BAR 1 STEP 16` at frame 150 and `STEP 29` at frame 225 (`shots/stevie3d_tune_music.png`). Frame 120 of a
  no-key boot is still the plateau (`shots/stevie3d_boot_music.png`).
- **The tempo does not follow the frame rate.** `music_tick()` is given the frame time the ROM measures with its own
timer, not the fixed 1/60 s the game logic uses, and a hitch is capped at 0.1 s. Before that fix the same emulator run
advanced only five steps in sixty-five frames, because the scene renders slower than the emulator's frame counter.
- **Not heard:** the harness runs DeSmuME with the sound muted and captures no audio, so not one note of this track has
  been listened to here. The notes, the volumes and the drum timings are written, and the sequencer is proven to run;
  whether it sounds like the reference is a question for the owner's RG DS Plus (DraStic, sound on).

### Experiment H — the Breath of the Wild loop, scaled to one plateau (2026-12-14)

- The owner asked for detailed research on *Breath of the Wild* and for an adaptation of it. The research and the full
  mapping are in **`docs/LEGEND_OF_STEVIE_BOTW.md`**; this section is the part that runs in the ROM.
- Four rules do the work, and they feed each other the way BoTW's do:
  - **A shrine.** Stand on the pad and it clears: **+25 maximum stamina**, once. That is BoTW's stamina vessel for a
    spirit orb, and the first permanent upgrade in the ROM after the chest.
  - **A tower.** Standing at its base costs **40 stamina** and **reveals the map** on the panel. That is the tower's
    climb, paid in the same resource the high ground needs.
  - **A campfire.** Within 3.2 m it cooks a meal that **heals 25 and refills stamina**, once every 20 s. It is warmth
    and a safe point, as a pot is in BoTW.
  - **The cold band.** Above **30 m** the cold bites for **4 health every 3 s** unless Ash is at the fire. It sits on
    the northern ridge and the eastern rise, so the rule follows the terrain, not a drawn border.
- All three landmarks are **markers on the level page** (15 campfire, 16 shrine, 17 tower), so a player can move them
  and test the loop live; they are also in the save record, and the flags are progress, so going down keeps them.
- **Seen in DeSmuME:** the shrine marker reads `STAMINA TAKEN` after `A` puts Ash on the pad
  (`shots/stevie3d_botw_shrine.png`); the tower marker reads `MAP REVEALED` and the tower stands 12 m over the plateau
  (`shots/stevie3d_botw_tower.png`); after the shrine, the tower and a meal at the fire, the panel shows `STAMINA 125`,
  `MAP KNOWN - TOWER ACTIVE` and `COOKED MEAL: HEALED, STAMINA F…` (`shots/stevie3d_botw_panel.png`). A test build that
  starts at (170, −190), an eastern corner above 30 m, showed `Y 39`, `ASH HP 96/100` and `THE COLD BITES`
  (`shots/stevie3d_botw_cold.png`).
- **Not verified:** the landmarks in a save (the emulator still reports no chip), the reward choice BoTW offers (heart
  or stamina), rain, and any ingredient or cooking beyond the campfire meal.

### Experiment I — the story: two siblings, a ghost, and the word he never says (2026-12-14)

- The owner gave the story: **Stevie** is a tan white woman with red hair and **Ash** is her brother, the same skin tone,
  dark brown hair. **Old Man Steve** is hinted to be their father and never says it. Their mother is never mentioned.
  After Ash's missions Steve returns, half there, and Stevie becomes playable; her four missions end with him saying
  nothing but love. The bible for all of it is **`docs/LEGEND_OF_STEVIE_STORY.md`**.
- In the ROM:
  - **Two characters on one model.** `person()` reads `hero` for the hair and the tunic: Ash dark brown hair and a green
    tunic, Stevie red hair with a long fall down her back and a deep red tunic. One skin tone,
    `RGB15(26,20,14)`, for both.
  - **Missions.** Ash's four are open chest, clear shrine, climb tower, put down one of each foe; each is read from the
    world's own flag, and the panel shows the next one (`NEXT: OPEN THE CHEST`). Stevie's four are find his lantern, find
    his coat, find the letter, tell Steve. All eight are on a new **missions page** (the fourth page under `SELECT`).
  - **Steve's ghost.** When Ash's four are done he is back: drawn in his own polygon batch at `POLY_ALPHA(13)` and bobbing,
    so he is partly transparent. Within 3.5 m his dialogue takes the bottom of the panel and `A` turns the page. Stage 1
    is six hints that never name him father; stage 2, after Stevie's four, is five lines of plain parental love.
  - **Stevie unlocks** through the HERO row, the last row of the game-numbers page (`HERO 0 ASH 1 STEVIE`), and it stays
    at 0 with `STEVIE UNLOCKS WHEN ASH FINISHES` before then.
  - **The tokens** (lantern, coat, letter) and the ghost are level-page markers 18, 19, 20 and 21, so all of it can be
    moved and tested live. The story is in the save as `story[26]`, and the record magic is now `STV4`.
- **Seen in DeSmuME:** Stevie standing where Ash stood, red hair and red tunic, with the pale ghost beside her and his
  line `I AM PROUD OF WHO YOU BECAME` (`shots/stevie3d_stevie.png`, `shots/stevie3d_steve_love.png`); the same ghost
  saying `I WAS CLOSER THAN YOU THOUGHT` to Ash (`shots/stevie3d_steve_hint.png`); the missions page listing Ash's four
  as `OPEN` and Stevie as locked (`shots/stevie3d_missions.png`); and the panel line `NEXT: OPEN THE CHEST`
  (`shots/stevie3d_next.png`).
- **Not verified:** the live unlock in one run (it needs the chest, the shrine, the tower and all three kinds of foe in a
  single session, which the 1 frame/s harness cannot reach), and the story after a power-off, because the chip still does
  not answer here.

### Experiment J — Greenwild Grove: the first guardian dungeon and Stevie's memories (2026-12-15)

- **A walk-in dungeon, not a menu.** The north-east plateau (x 100..140, z 88..132) is flattened to an 8 m
  courtyard with an 18 m blended slope around it. Stone walls 5 m high enclose two rooms and a boss room; the
  entrance is a gap in the south wall at x 116..124 under a stone arch with the grove's heart light. Trees are kept
  out of the footprint. Wall and gate collision is a rectangle push-out (`collide_rect`) for the player.
- **Two gates, three rune stones.** Room 1 holds rune 1 (106, 125); a sword hit lights it and opens the first gate
  (z 117). Room 2 holds runes 2 and 3 at (106, 108) and (134, 108); lighting both opens the inner gate (z 101)
  to the boss room. Closed gates are full-width gold bars; open gates retract to short teal stubs in the floor.
  A closed gate and the side walls stop Ash (checked by walking into them).
- **The Forest Guardian.** A giant moss-covered stone machine (240 HP, 16 damage default) waits at (120, 95).
  Stepping into the boss room wakes it. It walks at Ash, winds up 0.9 s and slams the ground inside 4.6 m
  (`hurt_ash`, so the shield blocks it); below half health it moves faster (3.1 m/s) and winds up in 0.65 s.
  A sword hit does light/heavy damage and staggers it for 0.25/0.55 s. At 0 HP it is restored: `guardianDone[0]`
  is set, Ash gets **+25 maximum HP** and a full heal, memory 6 wakes, and the message reads
  `GUARDIAN RESTORED: HEART +25, A MEMORY`. The cleansed guardian stays as a calm stone seed with a teal bloom.
  Going down resets the living guardian to dormant and full HP; the runes and the restored flag are progress.
- **Eight memories.** Glowing wisps at (-14, 20), (16, -12), (-30, -24), (34, 30), (-40, 44), (120, 92),
  (-60, 60) and (60, -60). Walking within 1.9 m collects one and prints its story line on the bottom screen
  (`MEM_TEXT`, from the handoff's eight memories). Memory 6 is the guardian's reward; the other seven are optional.
  The STORY page now shows `GUARDIANS 0/4  MEMORIES 0/8`, the latest memory line, and the existing missions and
  Steve status. The slate map and shrine page show the grove (restored teal / corrupted green) and memory count.
- **Progress rebalanced to 100:** slate 5, chest 8, four shrines 4 each (16), tower 8, three foe kinds 3 each (9),
  Stevie's unlock 8, her four missions 6 each (24), her last ghost stage 4, Forest Guardian 10, memories 1 each (8).
  The horse still unlocks at the default 25%.
- **On the tune page:** two new rows at the end of the 62-row list: row 61 `GUARDIAN HP` (10..999, step 10,
  default 240) and row 62 `GUARDIAN DAMAGE` (1..60, step 1, default 16). `settings_pack/unpack` keep them at
  settings offsets 214 and 216 (x10 fixed point; a zero from an older record falls back to the defaults).
- **In the save:** the 96-byte slot record is unchanged in size. Byte 17 is the 8-bit memory mask, byte 80 holds
  the four guardian bits and byte 81 the three rune bits; older `SLT5` slots read those as zero and still load.
- **Seen in DeSmuME (headless):** walking north through the south gap enters the grove at y 8; closed gate 1 stops
  Ash at z 118.45 and the west wall at x 102.45; a sword hit lights rune 1 (message `RUNE 1 LIT - THE FIRST GATE
  OPENS`) and Ash then walks to z 114.3; closed gate 2 stops him at z 102.45; runes 2 and 3 light and the inner gate
  opens; walking in wakes the guardian (`THE FOREST GUARDIAN AWAKENS`) and its slam takes Ash 100 -> 84 HP; a light
  swing takes it 240 -> 224; 15 light hits in all restore it (max HP 125, memory mask 0x20, state cleansed at 0 HP);
  walking to memory 1 sets mask 0x21 and prints `MEMORY: TWO CHILDREN RAN IN THE FIELDS`; the STORY page reads
  `GUARDIANS 1/4  MEMORIES 2/8`; the tune rows change 240 -> 230 -> 240 -> 250 and damage 16 -> 17 and settings
  bytes at 214/216 read 2500 and 170; pause-B saves slot 1 with summary (valid, Ash, 17%, 0 shrines, slate, no
  horse, 2 memories, 1 guardian); reloading slot 1 restores the guardian, mask 0x21, runes 1/1/1, max HP 125 and the
  tuned 250/17. Shots: `shots/stevie3d_grove_entrance.png`, `stevie3d_grove_room1.png`, `stevie3d_grove_rune.png`,
  `stevie3d_grove_room2.png`, `stevie3d_grove_guardian.png`, `stevie3d_grove_restored.png`,
  `stevie3d_story_guardian.png`, `stevie3d_map_grove.png`, `stevie3d_shrines_grove.png`, `stevie3d_tune_guardian.png`,
  `stevie3d_slots_grove.png`, `stevie3d_boot_grove.png`. The room camera is pulled in along the line to Ash so it
  never sits inside a wall (seen in the room shots after the fix).
- **Not verified:** the RG DS Plus, sound, real-pad play, a full manual run from spawn to the grove, the remaining
  three guardians/regions, and a cartridge chip surviving power-off (slots work in the RAM mirror here).

### Experiment K — Sunken Desert: the second guardian dungeon and the shared structure (2026-12-15)

- **Shared structure.** Both walk-in dungeons are rows in one `DUN[2]` table: footprint, floor height, three rune
  spots, two gate depths, guardian home, name word and palette. Walls and collision (`dun_wall`, `dun_near`), gates
  (`gate_open(d, g)`), runes (`runeLit[2][3]`), live guardian state (`guard[2]`) and drawing loop over the table, so
  both dungeons follow the same rooms, gates, arch, rune stones and boss code.
- **Sunken Desert.** The south-west plateau (x -140..-100, z 88..132) is flattened to 8 m with the same 18 m blend
  and no trees. The entrance is at about (-120, 134), marked DESERT on the slate map. The palette is sandstone and
  gold with sand ridges inside and two step pyramids flanking the approach outside. Sword-lit runes at (-134, 125),
  (-134, 108) and (-106, 108) open the two gates at the same z depths (117, 101).
- **The Desert Guardian.** A sandstone-and-gold stone machine at (-120, 95) with a sun-fire core and a small sand
  crown. Defaults: 320 HP, 20 damage. Same states and timing as the Forest Guardian (wake in the boss room, chase,
  wind-up, slam blocked by the shield, stagger, enrage below half). At 0 HP it is restored: `guardianDone[1] = 1`,
  **+25 maximum HP** and a full heal, and the message reads `DESERT GUARDIAN RESTORED: HEART +25`. It wakes no
  memory; all eight memories stay as in Experiment J. The Forest Guardian's reward is unchanged.
- **Progress:** each restored guardian is worth 5 points (10 for the pair, the same total as before), so the total
  stays 100: slate 5, chest 8, shrines 16, tower 8, foes 9, Stevie unlock 8, missions 24, all done 4, two guardians
  10, memories 8. The horse still unlocks at 25%; slot summaries add 5 per guardian.
- **Tune and save:** rows 63 and 64 of the 64-row tune page are `DESERT GUARDIAN HP` (10..999, step 10, default 320)
  and `DESERT GUARDIAN DAMAGE` (1..60, step 1, default 20); the Forest rows are labelled `FOREST GUARDIAN HP` and
  `FOREST GUARDIAN DAMAGE` (defaults 240/16). Settings bytes 218 and 220 hold the desert values (x10 fixed point;
  zero falls back to defaults). Slot byte 84 holds the three Sunken Desert rune bits; byte 80 already had the four
  guardian bits (bit 1 = Desert Guardian). Records keep their sizes (224 + 3 x 96).
- **Pages:** the STORY page counts both flags (`GUARDIANS x/4`); the next mission line is `NEXT: RESTORE THE DESERT
  GUARDIAN` after the Forest Guardian; the shrine page lists `FOREST: RESTORED/CORRUPTED` and `DESERT:
  RESTORED/CORRUPTED`; the slate map adds a DESERT marker and legend entry, and explored sectors over either dungeon
  are tinted to match its floor.
- **Seen in DeSmuME (headless):** walking north through the south gap enters the Sunken Desert at y 8; closed gate 1
  stops Ash at z 118.45 and the west wall at x -137.55; a sword hit lights desert rune 1 (grove runes stay 0/0);
  gate 1 opens (walked to z 114.33); closed gate 2 stops him at z 102.45; desert runes 2 and 3 open it; walking in
  wakes the guardian (`THE DESERT GUARDIAN AWAKENS`) and its slam takes Ash 100 -> 80 HP; a light swing takes it
  320 -> 304; 19 more light hits restore it at 0 HP with max HP 125, `guardianDone` [0, 1, 0, 0] and memory mask
  still 0; a memory wisp then sets mask 0x01; tune rows change desert 320 -> 310 -> 320 -> 330 and damage 20 -> 21
  and settings bytes 214..221 read forest 2400/160 and desert 3300/210 (`60 09 A0 00 E4 0C D2 00`); pause-B saves
  slot 1 with summary (valid, 11%, 0 shrines, slate, no horse, 1 memory, 1 guardian); reloading restores desert calm,
  forest dormant at 240, desert runes 1/1/1, grove runes 0/0/0, max HP 125 and tuned 330/21. Shots:
  `shots/stevie3d_desert_entrance.png`, `stevie3d_desert_room1.png`, `stevie3d_desert_rune.png`,
  `stevie3d_desert_room2.png`, `stevie3d_desert_runes_lit.png`, `stevie3d_desert_guardian.png`,
  `stevie3d_desert_restored.png`, `stevie3d_story_desert.png`, `stevie3d_map_desert.png`,
  `stevie3d_shrines_desert.png`, `stevie3d_tune_desert.png`, `stevie3d_slots_desert.png`, `stevie3d_boot_desert.png`.
- **Not verified:** the RG DS Plus, sound, real-pad play, a full manual walk from spawn, the last two guardians and
  regions, and cartridge chip saves across a power-off (this emulator reports no save chip).

## 3. Controls in this build

| Control | Action |
| --- | --- |
| D-pad | Move Ash, camera-relative |
| A | Sword: tap = light swing, hold 0.3 s and release = heavy swing |
| B | Jump |
| Y | **Shield on the ground** (blocks a blow from the front), **paraglider in the air** (drains stamina) |
| X | Run |
| L / R | Turn the camera |
| SELECT | Cycle the bottom screen: panel → level page → fight numbers → missions → panel (a page close writes the save) |
| X on the level page | Next draw radius (1–4), then coarser near detail |
| Fight numbers: UP/DOWN | Pick a row (hold to scroll) |
| Game numbers: LEFT/RIGHT | Change the value (hold to repeat), B puts the row back |
| Game numbers: music rows | 8 rows at the end: `MUSIC ON`, `MUSIC TRACK`, `TEMPO`, and the master, bass, stab, bleep and drum volumes |
| Level page: L / R | Pick the previous / next marker (spawn, 9 posts, chest, 4 props, campfire, shrine, tower) |
| Level page: D-pad | Move the picked marker (26 m/s) |
| Level page: A / B | Put Ash beside the marker / restore the marker's default |
| LEVEL tab (touch) | Open the page; its `RADIUS` and `CLOSE` buttons are touch controls (written, not verified) |
| TUNE tab (touch) | Open the fight-number page (written, not verified) |
| START | Pause: UP/DOWN + A picks RESUME or RETURN TO MENU (touch works too); B in the pause saves and returns to the slot menu |
| Greenwild Grove | Walk in through the arch at (120, 134) in the north-east; sword hits light the rune stones and open the gates; the Forest Guardian wakes in the boss room |
| Sunken Desert | Walk in through the arch at (-120, 134) in the south-west; the same three runes and two gates lead to the Desert Guardian |
| STORY page | Missions, `GUARDIANS 0/4`, `MEMORIES 0/8` and the latest memory line |
| Steep ground | Climb is automatic now: it is slow and it drains stamina (it was the `A` key) |
| Stylus drag | Turn the camera (wired, **not verified** — see §7) |

The bottom screen shows Ash's health, the health and state of **all three enemies** (a white `HUSK` row, a gold `BRUTE`
row and a green `ARCHER` row; `GUARD` while the brute's shield is up, `OPEN` when its guard is down), the kill count,
the sword wear as `SWORD n/30`, the stamina bar, the streamed-sector map and the polygon, vertex and sector counts. All
three are drawn on the top screen with a bar over the head; the brute's bar is steel, the husk's is red, the archer's
is green, and a second thin teal bar shows how much brute guard is left. The archer also draws its bow, and its arrow
is a shaft that crosses the plateau.

## 4. What is in the ROM, and what is not

Working now: terrain, texture, distance haze, mountain backdrop, sector streaming with a live budget panel, Ash with
walk/run/jump/climb/glide animation, third-person camera, ground and pillar collision, on-screen map of the streamed
sectors, timer, and the fight loop: three enemy types on one state machine (a quick patrolling husk, a slow armoured
brute that blocks, breaks and wakes again, and an archer that shoots arrows from a stand-off), one sword with light and
heavy swings that wears out and breaks, Ash's own shield, one chest with a reward and a spare sword, Ash's health,
death and respawn, a level page that moves the spawn, the nine patrol posts, the chest, the four props and the three
landmarks of the Breath of the Wild loop (campfire, shrine, tower), and that loop itself: a stamina vessel from the
shrine, the map from the tower, a cooked meal and warmth at the fire, and a cold band above 30 m.

Not in the ROM yet, and not claimed: a save that is proven on a chip (written, see §2F and §7), a dodge roll, combos,
a second weapon, a bow for Ash, item drops and an inventory, cooking, shrines, towers, NPCs, Stevie, horses, quests,
dialogue, models loaded from a file, a streaming loader that reads sectors from NitroFS (heights are generated at
boot), and the bottom-screen menus the specification lists. Music now runs (§2G) and every fight number, every music
setting and the layout are on one page and in the save record — but the defaults also live in `source/main.c`, so a
different starting plateau still means a source edit. Sound effects are still not in the ROM: the music is the only
sound, and it has not been heard here.

**Update 2026-12-15:** the Greenwild Grove dungeon, the Forest Guardian boss (tunable HP and damage), the +25 heart
reward and eight collectible Stevie memories are in the ROM too (Experiment J above). The Sunken Desert and the
Desert Guardian are the second dungeon and boss on the same structure (Experiment K above). Two more guardians and
regions from the handoff are not built yet.

## 5. Rules that came out of this prototype

These are now project rules for `stevie3d`, because each one cost a broken build in this session:

1. **One GL fixed-point scale.** GL vertices are 20.12 fixed point. At `SC = 1/64` one metre is 64 v16 units, so a
   vertex can sit up to **±512 m** from the camera origin. Every distant object must be drawn relative to the
   camera, never in absolute world coordinates, or it silently lands behind the player.
2. **No `sinf()`/`cosf()` per vertex.** Build tree, mountain and pillar meshes once at boot; per-frame trig on a DS
   costs more than the geometry it produces (it was 50 ms of a 66 ms frame).
3. **No antialiasing.** `glEnable(GL_ANTIALIAS)` is the most expensive option on this GPU and is off.
4. **Draw the touch panel at 10 Hz**, not 60; redrawing 49,152 pixels and 98 KB of DMA every frame is a visible cost.
5. **Cull the back faces of terrain** (`POLY_CULL_BACK`) and leave props `POLY_CULL_NONE`.
6. **Count and show the budget.** Every scene prints polygons, vertices, sectors and the load against
   614,400 vertices/s. A scene that cannot show its budget is not finished.
7. **One coordinate convention, and the camera follows it.** All world geometry is drawn relative to Ash (x and z
   minus his position, y minus his height) and the camera sits at its offset from him, looking at the origin. The
   first version drew terrain, trees and pillars relative to Ash but placed the camera at his absolute position, so
   the whole world slid past at twice the walking speed. Any new object — the husk, the chest, its health bar — uses
   the same subtraction; a prop drawn in coordinates of its own would drift away.
8. **Hold and release needs a long enough hold on the emulator.** The harness presses a key for N frames, but the ROM
   runs slower than the emulator's frame counter here, so a 27-frame hold was not 0.3 s of game time and the swing
   came out light. Test a held input with 60 frames before believing it, and keep the rule itself in game seconds.
9. **A second enemy is a table row, not a second state machine.** The husk and the brute share patrol → alert → chase →
   wind-up → recover → stun → dead. Only the `FoeKind` numbers (health, damage, sight, speeds, strike reach, body scale,
   radius, wake time) and one `blocks` flag differ. Copy the state machine for a new enemy and the two drift apart;
   add a row and they stay in step. Anything the panel prints for one must be printed per enemy (both rows, both bars).
   A ranged enemy is the same rule again: one `ranged` flag plus a `keep` distance, and the shot replaces the sword
   blow inside `FOE_WINDUP` — no new state, no new function.
10. **`keysHeld()` does not carry X, Y or the stylus in this engine.** The custom ARM7 (`ds/arm7`) publishes those
    bits in the shared mailbox (`shared/mailbox.h`) and never writes libnds's key word, so `X` (run), `Y` (shield and
    paraglider) and the pen did nothing in this ROM until `step()` read `MAILBOX->keyxy` too. Any DS engine that uses
    this ARM7 must read the mailbox for those three, or its controls are silently dead. Verified by the panel: `Y`
    did nothing (`SHIELD UP` never appeared, stamina never moved) until the mailbox read was added.
11. **An honest reset beats a dead end.** A sword that breaks with no way back leaves the player with no attack, so a
    break has to hand out a new sword: the chest is the repair point, and going down also restores it with health.
    Test the break by driving the wear counter to 0 and reading the panel, not by pressing `A` a few times.

## 6. Next three steps

0. **Prove the save.** Open the page on the RG DS Plus in DraStic and see whether it prints a chip type above 0. If it
   does, change one number, power off, and check it is still there; if it does not, the chip probe needs the emulator's
   save type forced, and the layout stays in RAM until then. Everything else below waits on money and art, not code.
1. **Ash from a file, not from boxes.** Build the mesh and rig to `docs/STEVIE_ASSET_SPEC.md`, convert it to a
   `.nr3d` binary, and load it from NitroFS. That is the real test of the model pipeline and the point where Nitro
   Engine gets benchmarked against plain libnds on the same model.
2. **Stream sectors from ROM.** Move heights, textures and object lists out of the boot code and into one file per
   sector; load the sectors the player is about to enter, keep a small cache, and prove the seams are invisible.
3. ~~**One enemy, one sword, one chest.**~~ **Done** (Experiment D). ~~**Two enemy types.**~~ **Done** (the armoured
   brute). ~~**A third enemy, a player block and weapon durability.**~~ **Done** (the archer, the shield, the wear
   counter). Next in the fight: a dodge roll, a bow for Ash, and an item that the chest actually puts in an inventory.
   The numbers still live in `source/main.c`, so the next engine job is to move them into an editable data file with an
   on-screen tuning page, as the handoff's rule 4 and the studio's no-code rule both require. The level page already
   moves the spawn, posts, chest and props; the fight numbers are the next group to put on a page, and the layout needs
   a save file before an edit survives a reboot.

## 7. Verification, honestly

- Seen in DeSmuME: the plateau, grass texture, mountain band, trees, Ash, walking, jump, climb and the pause,
  `SELECT` changing the radius (25 → 49 sectors) with the polygon count rising from 2,154 to 3,540.
- **Corrected claim:** `X` (run), `Y` (glide) and the stylus were listed as working in earlier entries of this document.
  They were not: the key word that libnds gives this ROM carries neither bit (rule 10). The run and glide code was
  written, but nothing proved it until the mailbox read went in.
- Seen in DeSmuME, the archer and the shield, on this ROM (`09532bad…`): from the first panel the archer is at
  `70/70`, prints `THE ARCHER SAW YOU`, and the panel reads `CHASE → ATTACK → RECOVER` as it draws and fires; Ash
  loses 7 a hit (`AN ARROW HIT YOU`). Holding `Y` shows `SHIELD UP` in the state row, and blows at his front print
  `SHIELD BLOCKED THE BLOW` while his health holds; blows from the side still land. Screenshots:
  `shots/stevie3d_archer.png` (all three enemies engaged, archer `ATTACK`), `shots/stevie3d_shield.png` (`SHIELD UP`,
  `SHIELD BLOCKED THE BLOW`), `shots/stevie3d_three_enemies_boot.png` (frame 120, no keys).
- Seen in DeSmuME, the sword wear, on the same ROM: the panel counts down `SWORD 30/30 → 27/30` on a heavy swing and
  `→ 18/30 → 3/30` over a run of them; at `0/30` the row is red, no swing starts, and the message reads
  `SWORD BROKEN - GO TO THE CHEST`; after Ash went down the panel showed `30/30` again at the spawn. Screenshot:
  `shots/stevie3d_sword_broken.png` (`SWORD 0/30`, the broken message).
- Not seen: the chest repair of a broken sword. In every run where the wear reached 0 Ash was pushed off the chest or
  went down in the same second, so the `within 3 m of the chest` path is written and not proven.
- Seen in DeSmuME, fight loop, with the scripted pad in `ds/tools/dsrun.py`: the husk patrols, prints `THE HUSK SAW YOU`,
  chases and strikes (Ash 100 → 88); a light tap takes the husk 100 → 84 (`HIT`); a held swing takes it 84 → 48
  (`HEAVY HIT`); repeated hits reach 0/100 `DEAD`, the panel counts `KILLS 1` and prints `THE HUSK FALLS`; 6 s later a
  new husk is back at 100/100 and chasing. A swing next to the chest opens it: `CHEST OPEN: MAX HP +25`, the lid stands
  up, and Ash is at 125/125. Left standing, Ash falls to 16/100 and comes back at the spawn point with full health.
  Screenshots: `shots/stevie3d_fight.png` (light swing, 84/100), `shots/stevie3d_heavy.png` (heavy hit, 48/100),
  `shots/stevie3d_chest.png` (chest open, 125/125).
- Seen in DeSmuME, the armoured brute, on this ROM (`590a4aab…`): the panel shows `BRUTE 180/180` from the first frame
  and prints `THE BRUTE SAW YOU`; a blocked heavy takes it 180 → 171 with `BLOCKED - SWING AGAIN` and state `GUARD`;
  the second blocked heavy breaks the guard at 162/180 with `GUARD BROKEN - STRIKE NOW` and state `OPEN`; it hits Ash
  for 20 (`THE BRUTE HIT YOU`, Ash 100 → 80); a light tap on the guard shows `BLOCKED`; at 0/180 it prints
  `THE BRUTE FALLS`, the panel counts `KILLS 2`, and the brute is back at `180/180 PATROL` at its first post 9 s later.
  Screenshots: `shots/stevie3d_brute.png` (guard up, 171/180, `BLOCKED`), `shots/stevie3d_brute_open.png` (guard
  broken, 162/180 `OPEN`), `shots/stevie3d_brute_down.png` (`THE BRUTE FALLS`, 0/180). Frame 120 of a no-key boot is
  the plateau with both enemies on it.
- The harness also drops short key presses: taps of 2–3 frames landed about half the time, so every claim above comes
  from a frame where the panel shows the result, never from the number of presses sent.
- The emulator runs this ROM at about 30 frames a second, so a scripted hold of 27 frames was not 0.3 s of game time.
  The fight numbers above are from frames where the panel showed them; the frame rate itself is still not a DS measure.
- Seen in the ROM bytes: 107,396 bytes, md5 above, builds from a clean `make`.
- Seen in DeSmuME, the level page, on this ROM (`a3294d…`): `SELECT` opens it, the map draws the spawn, all nine posts,
  the chest, four props, three live enemies and Ash; a 60-frame `RIGHT` hold moved the husk's first post to `X 9  Z 4`
  on the page; `SELECT` closes it again and the panel returns. On a test build whose only difference was `sel = 10`,
  the chest moved from `(3.5, 10.5)` to `(3.5, 2)`, `A` put Ash 2.2 m from it, and a swing after closing the page read
  `CHEST OPEN: MAX HP +25` with `ASH HP 125/125`. Shots: `shots/stevie3d_level_page.png`,
  `shots/stevie3d_level_page_chest.png`, `shots/stevie3d_level_page_chest_open.png`.
- **Not verified:** the stylus on the level page, and the page's touch buttons. `dsrun.py --taps` put pen down on the
  panel's `LEVEL` tab and on the chest marker, but no tap changed the page, so the pad path is the proven one and the
  touch path is written and untested. The same applies to the camera drag.
- **Not verified:** the spawn and prop markers individually (they use the same pick-and-move code as the chest and the
  posts, but no frame showed Ash respawning at a moved spawn, or a moved pillar).
- **Not verified:** any frame rate or performance on real hardware; audio (this ROM has no sound); the DSi and 3DS.
- Seen in DeSmuME, the fight-number page, on this ROM (`fbd14d…`): `SELECT` twice opens it, the list shows all 49 rows
  with their values, thirteen `DOWN` presses leave row 14 (`HUSK HP 100`, printed as `ROW 14 OF 49`), one `LEFT` shows
  `90`, `SELECT` closes it and the panel reads `HUSK 90/90 CHASE`. `SELECT` a third time returns to the panel, so the
  three-screen cycle works in both directions. Shots: `shots/stevie3d_tune_page.png`, `shots/stevie3d_tune_live.png`.
  Frame 120 of a no-key boot is still the plateau (`shots/stevie3d_boot_tune.png`).
- Seen in DeSmuME, the music, on this ROM (`06597e…`): the game-numbers page lists `MUSIC ON 1`, `MUSIC TRACK 0`,
  `TEMPO 145`, `MUSIC VOLUME 118`, `BASS VOLUME 108`, `STAB VOLUME 80`, `BLEEP VOLUME 74`, `DRUM VOLUME 112`, and its
  footer advanced from `GRIME BAR 1 STEP 16` at frame 150 to `GRIME BAR 1 STEP 29` at frame 225, so the sequencer is
  stepping the patterns. Frame 120 of a no-key boot is the plateau (`shots/stevie3d_boot_music.png`).
- **Not heard:** no audio was listened to or captured. The harness mutes DeSmuME, so the pitch of every note, the
  balance of the mix and the drum sounds are unproven. The BOSS track's automatic switch (an enemy inside 9 m) is
  written and unproven too: no run stayed near an enemy long enough to read the footer after the switch.
- Seen in DeSmuME, the Breath of the Wild loop, on this ROM (`9b615e…`): on the level page with the shrine marker
  picked, `A` put Ash on the pad and the marker then read `STAMINA TAKEN`; the tower marker read `MAP REVEALED` beside
  the 12 m tower; and after the shrine, the tower and a meal the panel read `STAMINA 125`, `MAP KNOWN - TOWER ACTIVE`
  and `COOKED MEAL`. On a test build whose only difference was the start point (170, −190), the panel read `Y 39`,
  `ASH HP 96/100` and `THE COLD BITES`. Shots: `shots/stevie3d_botw_shrine.png`, `shots/stevie3d_botw_tower.png`,
  `shots/stevie3d_botw_panel.png`, `shots/stevie3d_botw_cold.png`.
- **Not verified: the shrine, tower and fire in a save.** The flags are in the record with the layout, and the chip
  still does not answer here, so no restart has shown the shrine still cleared.
- Seen in DeSmuME, the story, on this ROM (`cfab15…`): Stevie standing where Ash stood, red hair and deep red tunic, the
  pale ghost beside her saying `I AM PROUD OF WHO YOU BECAME` (`shots/stevie3d_stevie.png`, `shots/stevie3d_steve_love.png`);
  the same ghost saying `I WAS CLOSER THAN YOU THOUGHT` to Ash (`shots/stevie3d_steve_hint.png`); the missions page with
  Ash's four `OPEN` and Stevie locked (`shots/stevie3d_missions.png`); and the panel line `NEXT: OPEN THE CHEST`
  (`shots/stevie3d_next.png`). `A` advanced the ghost's dialogue in both stages.
- **Not verified: the live unlock.** It needs the chest, the shrine, the tower and all three kinds of foe in one session,
  and the harness runs at about one frame a second, so the switch was reached with a test build (`-DSTORY_TEST`) instead.
- Seen in DeSmuME, the save refusal, on this ROM (`6d20b57…`): the tune page reads `NO SAVE CHIP (TYPE -1) - THIS RUN
  ONLY`. The probe now waits three frames for the chip to commit and reads the pattern back before it accepts a type,
  and a save is only called a save when the record reads back equal; both are written and neither can pass here, because
  DeSmuME gives this homebrew ROM no chip. The options for all three games are in `docs/SAVES.md`.
- **Not verified: the save file.** `cardEepromGetType()` and the write-and-read fallback both return `-1` in this
  emulator at save types 1, 2 and 5, and a retry at frames 60, 180 and 400 does not change that, so the tune page prints
  `NO SAVE CHIP (TYPE -1) - LIVE ONLY`. The record, its checksum and the refusal of a bad record are written and not
  run; no frame has shown a number surviving a restart. `--savout` also exported no `.dsv` (`backup.export_file`
  returned False), so the harness could not carry a save between two runs either.

## 15 December 2026: Anbernic Slate bottom screen, ridable horse, Notareal start and save slots

The bottom screen now starts as **inventory only** until Old Man Steve, standing three metres from the spawn, gives Ash the
**Anbernic Slate** (the game's Sheikah Slate). The bottom-screen tabs are `INV MAP SHRN LEVEL TUNE STORY`; `MAP` and
`SHRN` are locked before the slate, and `SELECT` skips them. Once the slate is owned, `SELECT` and touch tabs cycle all six
pages: inventory (sword durability, shield, paraglider, slate, horse, herbs, meals, stamina vessels, Stevie tokens, stats),
the map of explored sectors (5x5 sectors revealed around the player, tower reveals all, markers for player, horse, fire,
tower and shrines), the shrine locations list (four shrines: Plateau, Grove, Ridge, East, each +25 stamina, CLEARED/OPEN
with distance and direction), the existing level page, game-numbers tune page and missions page. Old Man Steve hands over
the slate in dialogue; if the ghost appears without the slate, `story_update()` guarantees it is owned.

The **wild horse** waits near (10, 24). At 25% journey progress (slate 5, chest 10, four shrines 5 each, tower 10, three
foe kinds 4 each, Stevie unlock 10, her four missions 7 each, last ghost stage 5 = 100) it is ready: `A` near it tames
and mounts, `X` gallops, `A` dismounts, `B` jumps. The rider has no sword, shield or paraglider; the camera pulls back
and rises a little. Both **horse unlock %** and **horse speed** are rows on the tune page (60 rows total), so the no-code
rule still holds.

The boot screen is the shared **Notareal logo** bitmap (`data/splash.bin`, copied from the skate engine) with the game
title over it, auto-advancing after 0.45 s (or `A`/`START`/tap) to the **save-slot menu**. There are three slots, each
showing empty/new game or hero, progress %, shrines cleared, slate and horse; UP/DOWN picks, A/START loads or starts,
X twice erases, touch picks and starts. START pauses into a small menu: RESUME or RETURN TO MENU (UP/DOWN + A, or touch on the button). RETURN TO MENU saves the active slot and goes back to the slot menu; B also saves and returns to the slot menu.

The save chip layout is now **settings (224 B) + three slots (96 B each) = 512 B**, fitting a 4 Kbit EEPROM; a 64 Kbit
chip uses 128-byte aligned pages at 1024/1152/1280. Records carry magic (`STS5` / `SLT5`) and checksums; an old `STV4`
record at address 0 is read once and moved into slot 1. With no chip (this DeSmuME setup returns type -1), the same
records are mirrored in RAM for the current run, so the slot menu still saves/loads/erases; power-off persistence is
untested here.

## 16 December 2026: Appalachian foothill rock and grass textures

The owner asked for Legend of Stevie's mountains to have **rock textures** and the ground to have **grass textures**, so
the world resembles the **foothills of the Appalachian mountains in rural Kentucky**. Two problems made the old look
flat: the 64 × 64 grass tile advanced only 4 t16 (0.25 texel) per 2 m cell, stretching one tile over about 512 m so
each cell sampled nearly one texel, and the mountain ring drew with vertex colours only. The old upload also used
`glTexImageNtr2D(GL_RGB, …)` with `GL_TEXTURE_2D` toggled around each draw, while the working DS engines upload
direct-colour textures as `GL_RGBA` through `glTexImage2D` and enable `GL_TEXTURE_2D` once at start-up.

- **Grass ground.** `mk_grass()` now paints a richer bluegrass pasture tile from seamless value noise (`thash`,
  `tnoise`): deep green base, bright blades, clover patches, dry straw flecks and rare pale wildflowers. Terrain UVs
  repeat the tile every eight 2 m cells (16 m) aligned to the world grid, and `gramp[]` uses valley bluegrass, sunlit
  pasture, upland grass/moss and limestone tones; the 3D slope shading is gentler and the map colours match.
- **Rock mountains.** New `mk_rock()` paints a 64 × 64 limestone/sandstone tile with layered horizontal bedding, tan
  ledges, cool shadow seams, moss/lichen patches and dark cracks. `draw_mountains()` maps two rock tiles across each
  segment and layers vertically by ridge height, uses a wooded green-gray toe colour and pale limestone crest, and
  hauls the ring bases down to −90 m so the terrain hides them without a sky gap. Ridge heights were reduced to rolling
  foothill profiles (front about 15 m ± 6.5 m, back 22 m ± 9.5 m).
- **Texture setup.** `main()` enables `GL_TEXTURE_2D` once after `glInit()`. `render()` binds `rockTex` for the
  mountain ring, `grassTex` for terrain and `0` for the untextured trees and props. Both 64 × 64 textures upload with
  `glTexImage2D(0, 0, GL_RGBA, …)` after `DC_FlushRange`; `GL_RGB16` is a 16-colour paletted format, not direct
  colour.
- **Build and ROM.** Release `ds/engine/stevie3d/nr_stevie3d.nds` is **273,284 bytes**, md5
  `6c7b59dc1fd5021711b4039c2ec46c01`, copied into `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds` and the
  15 December zip; both READMEs updated.
- **Seen in DeSmuME (release ROM):** boot title, SLOT 1, the spawn plateau and walking frames show the tiled green
  grass ground and layered limestone rock ridges (`shots/stevie3d_appalachian_foothills.png`).
- **Not verified:** the RG DS Plus, DraStic and real hardware; texture look on the DS 3D core's actual filtering and
  at other spots/dungeons beyond the spawn and first 250 frames.

**Seen in DeSmuME (headless):** boot on the Notareal logo/title, auto-transition to the slot menu, starting slot 1 on
inventory with no slate, `SELECT` skipping map/shrines before the slate (`0 -> 3 -> 4 -> 5 -> 0`), the Old Man Steve
dialogue and A giving the slate, full cycle `0 -> 1 -> 2 -> 3 -> 4 -> 5 -> 0` with the slate, the explored map, four
shrine rows, the locked horse below 25%, taming/riding/gallop/dismount at 28%, the tune horse rows (25 -> 30 -> default
25 -> 20) and settings bytes saved, pause-B saving slot 1, slot 2 fresh then saved at 5%, slot 1 reload restoring slate,
horse, chest and shrine 1, slot 3 saved and erased with X twice. Shots: `shots/stevie3d_start_logo.png`,
`stevie3d_slots.png`, `stevie3d_inventory_noslate.png`, `stevie3d_inventory_slate.png`, `stevie3d_map.png`,
`stevie3d_shrines.png`, `stevie3d_riding.png`, `stevie3d_tune_horse.png`, `stevie3d_slots_saved.png`,
`stevie3d_shrines_loaded.png`. **Not verified:** the RG DS Plus, sound, real-pad play, cartridge EEPROM types 1/2/3
surviving a restart, old `STV4` migration on real chip data, and full completion of all four shrines in one playthrough.


## 2026-12-16 — BoTW Handoff 02 look foundation (WP-7.128)

Handoff 02 v2 progress and the remaining gaps are tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. WP-7.128 adds
20 time/weather presets (`source/look_data.h`), a gradient sky ring with sun/moon and cloud billboards, manual
distance haze and ambient tint over terrain/mountains/trees/props, rain/pollen particles and storm lightning,
wet-weather climbing penalties, TUNE rows 67-69 (`SKY TIME`, `WEATHER`, `FOG AMOUNT`) and slot save bytes 86-91.
Release ROM at this point: 282,500 B md5 `776ffdb772cccdb672c2ca8302b8b196`. The build is a vertical slice, not
the complete Handoff 02 game. The detailed notes and limits are in `docs/LEGEND_OF_STEVIE_BOTW2.md`.


## 2026-12-16 — BoTW Handoff 02 cooking (WP-7.129)

Second Handoff 02 v2 slice, tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. New `source/cook_data.h` holds six named
wild ingredients (MEADOW HERB, SUN PEPPER, STOUT SHROOM, STORM BERRY, FROST MINT, HEART BEET) and six recipes
(HEARTY STEW, SPICY SKEWER, STORM TONIC, FROST ELIXIR, EMBER BROTH, TRAIL MIX) with heal, stamina, bonus heart and
cold guard effects. Ingredients are picked by walking over them; the campfire cooks the matching pair into a named
dish and both ingredients regrow after 60 s; low HP auto-eats a stored dish. A seventh bottom-screen tab, COOK, is
the cookbook: recipes with effects, pairs and counts on the left, ingredient states and regrow countdown on the
right, next recipe highlighted. Slot bytes 92-95 save ingredient states and dish counts. Release ROM at this point:
284,548 B md5 `fbd7f84f153ddd4400ac862252b90071`. Seen in DeSmuME with `build/cook_check.py` (30 checks pass) and
shots `shots/stevie3d_cook_page.png`, `stevie3d_cook_cooked.png`, `stevie3d_cook_cold_guard.png`. Recipes are not
yet editable on screen. Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off
saves, cold guard tested by standing in the cold band.


## 2026-12-16 — BoTW Handoff 02 elemental chemistry (WP-7.130)

Third Handoff 02 v2 slice, tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. New `source/chem_data.h` holds five
elements (fire, water, ice, lightning, wind), status timers, five charge stone positions and a 6x6 reaction table
(STEAM BURST, CHAIN SHOCK, WILDFIRE, FROST GALE, FROZEN SOLID, ICE SHATTERS, MELT, BLOWOUT and others). Five tall
charge stones stand on the plateau and charge the sword when Ash walks over them; the inventory shows
`SWORD <ELEMENT>` and the blade tints. Sword hits apply burn (4 dmg/s, 4 s), soak (6 s), freeze (3 s, foe cannot
move, +50% sword damage), lightning or wind; a hit on a foe that already carries an element fires the reaction,
and rain/storm wetness counts as WATER so LIGHTNING chains between foes and FIRE steams. Foes tint to their
element. The sword element saves in slot byte 15 bits 3-5. Release ROM at this point: 287,620 B md5
`76ccc684a877ab24339c3910aa4883f1`. Seen in DeSmuME with `ds/engine/stevie3d/chem_check.py` (34 checks pass) and
shots `shots/stevie3d_chem_stone.png`, `stevie3d_chem_fire_sword.png`, `stevie3d_chem_chain_shock.png`,
`stevie3d_chem_frozen.png`, `stevie3d_chem_wildfire.png`. Chemistry is a C table, not yet editable on screen. Not
verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves.


## 2026-12-16 — BoTW Handoff 02 shrine puzzles (WP-7.131)

Fourth Handoff 02 v2 slice, tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. New `source/shrine_data.h` gives each of
the four shrines three glyph stones around its pad with an optional element lock (PLATEAU any; GROVE FIRE; RIDGE
FIRE+ICE; EAST FIRE+WATER+ICE). Strike a glyph with the sword to light it; a wrong or plain sword shows
`GLYPH NEEDS <ELEMENT> SWORD`. With enough glyphs lit (3 by default) the pad awakens and stepping on it clears the
shrine for a stamina vessel (+25 by default). Sealed pads show `SHRINE n SEALED - LIGHT ITS GLYPHS`; the SHRN page
shows glyph progress. Two new TUNE rows (`SHRINE STAMINA +`, `SHRINE GLYPHS NEEDED`) change the live values and save
with glyph progress in spare slot bits (`SV_SLOT` stays 96, settings 224). Release ROM at this point: 290,692 B md5
`a3773ef4841f36fd08d0c98d073a83cd`. Seen in DeSmuME with `ds/engine/stevie3d/shrine_check.py` (35 checks pass) and
shots `shots/stevie3d_shrine_glyphs.png`, `stevie3d_shrine_cleared.png`, `stevie3d_shrine_tune.png`. Glyphs are a C
table, not yet editable on screen. Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM
power-off saves.


## 2026-12-16 — BoTW Handoff 02 enemy camps (WP-7.132)

Fifth Handoff 02 v2 slice, tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. New `source/camp_data.h` defines three camps
(SOUTH CAMP 60,-20 husk+archer; WEST CAMP -70,-10 husk+brute; NORTH CAMP 70,60 archer+brute) with two guards each,
tent, camp fire and reward chest. Walking within 10 m wakes both guards together; the camp chest is locked until both
guards are down; a swing at the cleared chest opens it once for +20 max HP. Cleared camps stay cleared and their
guards stay down. Camp flags save in spare slot bits (byte 80 bits 4-6, byte 81 bits 6-7, byte 84 bit 6; `SV_SLOT`
stays 96, settings 224). Release ROM at this point: 292,740 B md5 `98f1b5c647dc10cb8c2aec5a14ab9228`. Seen in DeSmuME
with `ds/engine/stevie3d/camp_check.py` (30 checks pass) and shots `shots/stevie3d_camp_alert.png`,
`stevie3d_camp_cleared.png`, `stevie3d_camp_chest.png`; `chem_check.py` 34/34, `cook_check.py` 30/30 and
`shrine_check.py` 35/35 still pass. Camps are a C table, not yet editable on screen. Not verified: RG DS Plus, DraStic,
real hardware, audio, real-pad play, EEPROM power-off saves, full-health camp fights, camps 2 and 3 cleared end to end.


## 2026-12-16 — BoTW Handoff 02 pixel face art (WP-7.135)

Eighth Handoff 02 v2 slice, tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. New `source/face_data.h` holds three 16 x 16
pixel faces (ASH, STEVIE, OLD MAN STEVE) as editable row strings plus 8-colour palettes; `draw_face()` draws each run
as one rect on the bottom screen. The title screen shows Ash and Stevie faces, every save slot card shows the matching
face (Ash for Ash/empty slots, Stevie for a Stevie slot), and the talk line shows Old Man Steve's white hair/beard face
when talking to him and Stevie's auburn hair face when talking to the ghost. Release ROM at this point: 297,860 B md5
`58ba96687c7d9c9284d259c3e14fcaff`. Seen in DeSmuME with `ds/engine/stevie3d/face_check.py` (all checks pass) and
shots `shots/stevie3d_face_title.png`, `stevie3d_face_slots_empty.png`, `stevie3d_face_slots_stevie.png`,
`stevie3d_face_talk_steve.png`, `stevie3d_face_talk_ghost.png` and the hand-built pixel reference sheet
`shots/stevie3d_face_reference.png`; `tune_check.py` 38/38, `cook_check.py` 29/29, `chem_check.py` 34/34,
`shrine_check.py` 36/36, `camp_check.py` 27/27 and `region_check.py` 50/50 still pass. Faces are 2D bottom-screen art,
not 3D models. Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves.


## 2026-12-16 — BoTW Handoff 02 TUNE rows for new content (WP-7.134)

Seventh Handoff 02 v2 slice, tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. The TUNE page gains live rows for the new
content: `COOK TIME SEC` (0.5-4.0, default 2.0), `REGROW TIME SEC` (10-80, default 60), `DISH CAP PER RECIPE` (1-4,
default 3), `FIRE/WATER/ICE/SHOCK/WIND STATUS SEC` (1-8, defaults 4/6/3/3/3), `BURN DAMAGE PER SEC` (1-8, default 4),
`SHRINE STAMINA +` (5-100, default 25), `SHRINE GLYPHS NEEDED` (1-3, default 3) and `CAMP CHEST MAX HP` (5-40,
default 20). Each row changes the value the game reads on the next frame. The new values save in spare slot bits
(byte 24, upper bits of look bytes 86/87/89/91, byte 80 bit 7, byte 84 bit 7, byte 85 bits 6-7 and ingPack bits
30-31; `SV_SLOT` stays 96, settings 224; old saves load defaults). Release ROM at this point: 295,812 B md5
`829e01dd25ae4d46f8828c16164fadff`. Seen in DeSmuME with `ds/engine/stevie3d/tune_check.py` (all checks pass) and
shot `shots/stevie3d_tune_new_rows.png`; `cook_check.py` 29/29, `chem_check.py` 34/34, `shrine_check.py` 36/36,
`camp_check.py` 27/27 and `region_check.py` 50/50 still pass. The data tables are still C files. Not verified: RG DS
Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves.


## 2026-12-16 — BoTW Handoff 02 regions, tokens and spin attack (WP-7.133)

Sixth Handoff 02 v2 slice, tracked in `docs/LEGEND_OF_STEVIE_BOTW2.md`. New `source/region_data.h` splits the
plateau into eight named regions (4 x 2 grid: SUNKEN DESERT, WHISPER GROVE, PLATEAU HEART, GREENWILD GROVE, ASHEN
WILDS, TOWER HILLS, SOUTH FIELDS, STARFALL SPIRE) with one collectible gold token in each. Entering a region shows
`REGION: <NAME> - DISCOVERED` and marks it discovered; collecting a token shows `REGION TOKEN n/8`; the eighth
unlocks the spin attack (`TOKEN 8/8 - SPIN ATTACK UNLOCKED (HOLD A)`). Holding A for 0.55 s with the spin unlocked
does a 360-degree spin (35 stamina, heavy damage to every foe within 3.6 m, also lights glyphs/runes and hits
guardians). The MAP page shows the current region, `REGIONS x/8`, `TOKENS y/8`, boundary lines and token markers.
Regions save in slot byte 19 and tokens in slot byte 25 (`SV_SLOT` stays 96, settings 224; old saves load none).
Release ROM at this point: 294,788 B md5 `5a84d4a458ce82d4e20971d63ad0d26a`. Seen in DeSmuME with
`ds/engine/stevie3d/region_check.py` (all checks pass) and shots `shots/stevie3d_region_banner.png`,
`stevie3d_region_token.png`, `stevie3d_region_spin.png`, `stevie3d_region_map.png`; `camp_check.py` 30/30,
`chem_check.py` 34/34, `cook_check.py` 30/30 and `shrine_check.py` 35/35 still pass. Regions/tokens are a C table,
not yet editable on screen. Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off
saves, walking all regions by pad, spin on groups/guardians/glyphs.


## 2026-12-23 — DS look hardware and device counter (WP-7.164)

The DS look hardware pass on the 3D prototype, and the first step on Claude's five suggestions (2026-12-23):

- **Done:** toon table + hardware lights driven by the time/weather presets, tinted edge marking (`GL_OUTLINE`
  with dark ink, warm player ink and violet boss ink), hardware fog colour/density table, low-poly face-textured
  3D models for Ash, Stevie and Old Man Steve (`draw_person`, face textures `tex_face_*.bin`, colour swatch atlas
  `tex_actor.bin`), and a hold-L+R top-screen overlay (`P#### V#### F##`).
- **Boot:** the ROM boots straight to the title; it has no NOTAREAL logo screen yet. The owner made "every game
  opens on the NOTAREAL logo" a standing rule on 2026-12-23 (WP-7.165), replacing the earlier no-boot-film rule.
- **Details and limits:** `docs/LEGEND_OF_STEVIE_BOTW2.md` (WP-7.164 section), which is now the single source of
  truth for Handoff 02 status; `docs/LEGEND_OF_STEVIE_BOTW.md` is the Handoff 01 research archive.
- **Not done / needs the owner:** release zips and CI-built bundles (`repo size`), history rewrite (destructive),
  moving tracked binaries to GitHub Releases, ROM data blocks for story/chemistry/camps/regions, splitting
  `main.c`, 2D sky/mountain background layers, full enemy/boss models, anti-aliasing.
- **Verified:** build + headless DeSmuME (`gfx_check.py` all checks pass, counter overlay and hero model seen in
  screenshots); not on RG DS Plus, DraStic or real hardware.
