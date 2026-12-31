# North Memphis: studio-grade upgrade plan

Date: 2026-12-31. Status: plan only. No gameplay code was changed for this study.

This is a deep dive into the two halves of `ds/engine/northmemphis`: the 3D street game and the in-game
music studio. It also audits the full recipe library (`ds/kit/nrrecipes.js`): all 190 ingredients, all 22
built-in recipes and all 10 music starters. The goal is to say what separates the build from a finished DS
game, and what each upgrade will cost.

## 1. Method and references

Inspected:

- Current game screens in `ds/artifacts/memphis_sigil/screens/`: world, driving, title, opening film, pause,
  save, press desk, every studio tab, and the MS-29 Phonk House screens.
- Source: `world.c`, `street.c/.h`, `econ.c/.h`, `town_data.h`, `masters.h`, `studio.c`, `msig.h`, `synth.h`,
  `phonk.c`, `phonk_house.h`, `main.c`, `snd.c`, `arm7`, plus the editor pages `editor_sigil.js`,
  `editor_recipes.js`, `editor_games3d.js`, and the kit files `nrsigil.js`, `nrnorthmemphis.js`.
- Project state: `docs/plan/NORTH_MEMPHIS_REPLAN.md`, `NORTH_MEMPHIS_GTA_RULES.md`,
  `NORTH_MEMPHIS_PHONK_TOOLKIT.md`, `NORTH_MEMPHIS_NPC_WEAPONS.md`, `docs/SIGIL_STUDIO.md`, and the live
  MS-1..MS-29 rows in `docs/plan/tasks.json`.

Reference screens and descriptions viewed (no art or audio copied):

- **KORG DS-10** (DS, 2008): persistent signal-flow map on one screen, one editor per device on the other;
  hardware-panel look with big knobs, switches, patch cables, keyboard, KAOSS pad, per-step note/gate/volume/
  pan lanes. Sources: [Game Watch lesson](https://game.watch.impress.co.jp/docs/20080818/ds10.htm),
  [AV Watch test](https://av.watch.impress.co.jp/docs/20080827/zooma374.htm),
  [IGN DS-10 Plus review](https://www.ign.com/articles/2010/04/07/korg-ds-10-plus-review).
- **KORG M01 / M01D** (DS, 2010 / 3DS, 2013): sequencing first. M01D has 8 tracks, up to 64 steps per scene,
  separate scenes with their own tempo/FX, copy/insert/delete, keyboard and KAOSS input, mixer. Sources:
  [Nintendo Life](https://www.nintendolife.com/reviews/3ds-eshop/korg_m01d),
  [CDM](https://cdm.link/korg-m01d-nintendo-3ds-surprising-sequencing-mobile-music-workstation),
  [GameFAQs review](https://gamefaqs.gamespot.com/3ds/711179-korg-m01d/reviews/158288).
- **GTA: Chinatown Wars** (DS, 2009): clean action on top, PDA on the bottom with a live map/GPS; touch only
  for short, contextual actions (hotwire, cut a lock, pour a Molotov). Sources:
  [Kikizo hands-on](https://games.kikizo.com/features/gta-chinatown-wars-handson-p2.asp),
  [Eurogamer hands-on](https://www.eurogamer.net/grand-theft-auto-chinatown-wars-hands-on),
  [GameSpot Q&A](https://www.gamespot.com/articles/grand-theft-auto-chinatown-wars-qanda/1100-6205684).

## 2. Verdict

The build has an unusual amount of working content for a home-brew DS game: a 3D city, driving, traffic,
wanted stars, crew AI, recording, pressing, selling, a 13-sound synth, a 36-groove bank and a full editor
mirror. The "patched ROM hack" feeling does **not** come from a lack of features. It comes from five things:

1. **The two screens do not have one clear job each.** In the street the bottom screen holds the HUD, the
   map, two message strips, the objective, control hints and popups at once. In the studio the top screen is
   a decorative 3D room and the bottom screen is 11 equal, tiny tabs. Korg and GTA each make one screen the
   instrument and the other the workspace.
2. **The UI is a debug panel, not a product.** Tabs are 23 x 15 px, most buttons are 16 px high, every
   label uses the same small font, and every new feature was added as another tab or another line of text.
   The reference screens use large targets, clear grouping, one accent colour and real objects (pads,
   knobs, reels, map, cassette).
3. **The core story is unfinished.** The real map is still four North Memphis blocks. Four Corners,
   Whitehaven, Riverside and the Pyramid are not in the game. All 8 masters exist as rows, but the all-8
   night and the two endings are not done (MS-23/24/25 are open). FEAR does not yet fully drive the radio
   and boombox mix (MS-22 is open).
4. **The creator side is disconnected from the game.** The editor's "North Memphis" panel still describes
   an old game ("THE EIGHTH PRESSING", four crews, relics, story cards) and builds a different career map
   on the `world3d` sandbox. MS-26 has not started. The recipe library has almost nothing for this game.
5. **Music timing depends on drawing speed.** `studio.c` advances the sequencer once per rendered frame
   (`acc += P.bpm` inside `seq_frame`). The MS-29 notes already record the studio running at about 34 fps
   in the headless emulator because the 3D room is drawn every frame, so the song runs at about 57% of its
   real BPM. A music tool must keep time even when drawing is slow.

No new feature should be added before those five are addressed.

## 3. Current state at a glance

| System | What exists | Limit that hurts the feel |
|---|---|---|
| City | 4 districts (`NDIST 4`): Smokey City, Frayser, Raleigh, Hyde Park; four ~80 x 80 m blocks | No Whitehaven/Four Corners, Riverside warehouses, Pyramid; road-end loading |
| Masters | 8 rows in `masters.h`, two producers per district, leader + crew | 8/8 final gate and endings are open; MS-24 is partly done |
| Street life | 16 NPC slots per block, schedules, walking, dancers, dice player, leaner; 2 traffic cars + 1 parked; 1 player car (Regal body, 5 paints); 1 MPD car | Thin traffic, one car shape, no foot police, no vehicle classes |
| World HUD | Bottom screen: HP, ammo, masters, stars, cash, FEAR, dub counts, full map, message strip, prompt strip, objective strip, hint | Too many text layers; looks like a debug overlay; map has little room |
| World art | Procedural boxes, 128x64 facade textures, horizon bands, skyline, lamps, glow discs, rain, headlights | Dark flat planes and low contrast; districts share most geometry; little landmark detail |
| Loop | Kill/take down -> hold R on fresh body -> press at Tape Lab -> sell on corner -> FEAR and price rise -> masters unlock beats | Only one gold waypoint and line prompts; no job card, fail/retry, payout card, side jobs |
| Studio | 11 tabs (`PRS SEQ PAD 808 MEL SNG MIX FIL TPE KEY VOC`), 8 rows x 16 shown steps, 5 patterns, 13 sounds, 4 kits, 12 keys, 8 basses, 12 FX samples, vocal takes, 8 .msig slots | Tabs and buttons are tiny; top screen is static room; sequencer timing follows frame rate; live switches reset |
| `.msig` v4 | 1700 B: BPM, swing, master, chain, 5 x 32-step patterns, notes, melody, kit, tape, vocal, grid, grit, speed, row FX | Does not save vinyl, ROLL, 808 decay, cowbell lock, mute/solo, row pan, pattern length or names |
| Editor | Full pattern grid, kits, FX, starter songs, WAV and ROM export; Korg data browser | Sigil preset buttons change only BPM/swing; North Memphis panel is obsolete; MS-26 open |
| Recipes | 190 ingredients, 22 built-in recipes | Only 9 Sigil ingredients, 3 Sigil recipes; all set BPM/swing only; no North Memphis target |

## 4. Recipe and preset audit

### 4.1 Full inventory

Counted from `NRRecipes.ingredients()` and `NRRecipes.RECIPES()` with Node on 2026-12-31.

| Ingredient group | Ingredients | Built-in recipes | What the recipe actually changes | Verdict |
|---|---:|---:|---|---|
| Hero movement | 4 | 3 (`r_classic`, `r_floaty`, `r_snappy`) | Gravity, jump, run, acceleration, fall speed | Works for platformer projects; unused by North Memphis |
| Vehicles | 114 (57 vehicles x race/combat) | 3 (`r_sports`, `r_hauler`, `r_taxi`) | **Only `maxSpeed`**; grip, mass and handling are not applied | Weak preset: a sports car is only a speed number |
| 3D game presets | 27 (store 9, RPG 6, skate 5, warfare 4, sandbox 3) | 4 (`r_rookie_war`, `r_vet_war`, `r_wasteland`, `r_skatepro`) | Mode config objects | Works for the 3D sandbox/arcade engines; no North Memphis target |
| Minigame difficulty | 28 (14 modes x 2) | 2 (`r_easy`, `r_hard`, 14 items each) | Lives, HP, waves, speed, timers, AI skill, machines | Good universal packs; not connected to the street game |
| Cell stage | 4 | 3 | Goal, evolution point, plants, prey, predators, energy drain | Complete for its engine |
| Bracelet shop | 4 | 2 | Starting money, days | Complete for its engine |
| Sigil / music | 9 | 3 (`r_sigil_dnb`, `r_sigil_lofi`, `r_sigil_phonk_house`) | **Only BPM and swing** | Not production presets; see below |
| **Total** | **190** | **22** | | |

The other 2 recipes are the two Frankenstein bundles (`r_franken1`, `r_franken2`), which mix physics,
vehicle and difficulty items. Recipes are flat ID lists. They have no version, dependency list, required
assets, setup steps, preview, test or known-limitations field, although handoff section 12 asks for those.

### 4.2 The Sigil/music ingredients

| Ingredient | Values | Origin | In a built-in recipe? |
|---|---|---|---|
| `sigil:boom-bap` | 92 BPM, swing 3 | Studio starter | No |
| `sigil:drum-and-bass` | 174 BPM, swing 0 | Studio starter | Yes (`r_sigil_dnb`) |
| `sigil:lo-fi` | 78 BPM, swing 5 | Studio starter | Yes (`r_sigil_lofi`) |
| `sigil:house` | 126 BPM, swing 1 | Studio starter | No |
| `sigil:phonk-house` | 132 BPM, swing 0 | Phonk Producer Toolkit | Yes (`r_sigil_phonk_house`) |
| `sigil:tempo:130` | 130 BPM | DS-10 demo `DEMO01` | No |
| `sigil:tempo:126` | 126 BPM | DS-10 demo `DEMO-1` | No |
| `sigil:tempo:132` | 132 BPM | DS-10 demo `DEMO-2` | No |
| `sigil:tempo:120` | 120 BPM | DS-10 `INIT` | No |

Findings:

- Only 3 of 9 ingredients appear in a recipe. Boom-bap and house exist as buttons but have no recipe.
- Every Sigil recipe changes only two fields (`bpm`, `swing`). None loads drums, kit, sounds, bass line,
  melody, chain, FX sends, tape, grit, speed or master. The "Phonk House 132" recipe text admits this and
  tells the user to load the starter separately.
- `NRRecipes.targets(P)` has no target for `.msig` or for the `northmemphis` engine. If a project has
  `P.sigil`, recipes write `P.sigil.bpm` / `P.sigil.swing`; that is the standalone 2D Sigil project, not
  the North Memphis `.msig` project or its street content.
- `r_easy` / `r_hard` apply 14 difficulty ingredients each, but North Memphis's district danger, crew size
  and FEAR prices are not among them.
- Recipe undo is an in-memory stack. The recipe log is stored in the project, but undo is lost on reload.

### 4.3 Starters

`nrsigil.js` has 10 "Start from" buttons: 4 genre starters and 6 Korg DS-10 demo buttons.

- `phonk-house` is a real full template: 8-bar chain `A A B C C D C E`, 100 drum hits, 40 bass notes, 3 hooks
  and a riser. It is the only complete multi-section arrangement.
- `boom-bap`, `trap` and `house` build 4-bar loops. Only patterns A and B are hand-written; C, D and E are
  filled automatically from the M01 groove bank. All three chains are `A A B A`.
- The 6 "DS-10 Demo" buttons load the **boom-bap** beat and then copy only the DS-10 demo's tempo and
  section order. They are layouts, not the DS-10 demo songs. Four of the six map to only four unique
  tempos; one is `INIT` (120 BPM, the empty starting state).
- The 36 M01 grooves and 24 DS-10 patches are used as pattern and tuning material. The "300+ M01 program
  names" are mostly names in a browser, not playable sounds.

A studio-grade product must label these honestly ("DS-10 layout", "Korg groove") or turn them into real
presets. It must not present a tempo change as a full song preset.

### 4.4 What a real recipe should be

Replace BPM/swing ingredients with versioned **producer packs** that are complete, previewable and
testable, while keeping tempo ingredients as small mix-and-match units. A pack should carry:

```text
id, version, name, about, targets (northmemphis.music, sigil, northmemphis.world)
bpm, key/root, swing, grid mode, pattern length, pattern count
kit, row sounds, pitch, volumes, row pan, row FX sends
5 or 8 full patterns (drums, bass notes, melody/hooks)
chain and section names
tape, grit, screwed speed, master
preview (rendered in the editor), tests (C/JS packed hash parity), known limits
```

The UI should show a preview, what will change, and an Apply button that writes the full `.msig` fields and
can be undone. Recommended first packs: **Phonk House 132** (complete), **Boom Bap 92**, **Trap 140**,
**Lo-fi 78**, **Club 124**, then one pack for each of the 8 master beats. `northmemphis.world` packs can
carry difficulty, economy and FEAR settings, not only music.

Stop calling recipes "Research Lab formulas" until they carry real behavior. A recipe that says "132 BPM"
is a parameter, not a production preset.

## 5. What the reference screens get right

| Reference | Screen use | Why it feels finished | Copy this | Do not copy |
|---|---|---|---|---|
| Korg DS-10 | One screen is a persistent signal-flow map; the other is the selected device (synth edit, sequencer, keyboard, KAOSS, mixer) | You always know where you are; big hardware-style controls; one job per page | Persistent top status/flow map; grouped devices; large knobs/pads; live input | Its 8-bit retro LCD for its own sake; analog patch cables without a DS use |
| KORG M01D | Sequencer-first; 8 tracks; scenes up to 64 steps; per-scene tempo/FX; copy/insert/delete; mixer | Structure is visible; patterns feel like reusable blocks; editing is fast with a stylus | Scene/section blocks, clear pattern tools, 8 patterns, copy/paste, preview | 342 sampled sounds, 99 scenes, 24 voices: too much for this DS engine |
| GTA: Chinatown Wars | Top screen is the action; bottom is the PDA with map/GPS; touch is used for short contextual actions | Clean action view; one job for the lower screen; touch actions are physical and fun | One-screen action, one-screen PDA; contextual stylus action for hotwire/record/press; GPS route | Full 3D traffic density and open-world scale on DS |
| North Memphis today | Top: 3D world/room. Bottom: all HUD text, map, prompts, or 11 flat tabs | Function is all there, but presentation is a debug tool | Keep the cassette identity, radio, radar, waypoint ring, WASTED/BUSTED cards | Adding one more tab when a new feature appears |

## 6. World gameplay: findings and upgrades

### 6.1 What is strong and should stay

- The top-down-to-third-person night street is a clear idea, and the sunset horizon, skyline, lamp pools,
  rain, headlights, title cassette, radio popup, radar, wanted stars and WASTED/BUSTED cards give it a
  recognisable identity.
- The sigil loop is a real game, not a menu. Recording a body, pressing a dub and selling it on a corner is
  a specific hook that Korg and GTA do not have.
- Controls are already close to GTA: B run, R fire, L gun, A interact, car radio on L, drive-by on R.

### 6.2 What makes it feel patched

- **No job layer.** One gold ring moves with state. There is no job card that says what to do, who the
  target is, the reward, or the fail condition. Success appears as a one-line `life_note` (47 characters,
  6 seconds). There is no mission passed/failed card, no retry at a checkpoint, no side job.
- **The bottom screen carries everything.** `street_hud_draw` puts HP, weapon, masters, stars, cash, FEAR
  and dub counts in two text rows. The map then has legends, prompt strips and objective bars below it.
  It still redraws only every 8 frames and is cached from a static base. That was good for speed, but the
  result is a dense control panel, not a phone/PDA.
- **Top-screen art is flat.** Buildings are coloured boxes with one facade texture. Districts differ mostly
  by sky tint. There are few landmarks, almost no lit windows or neon on the street, weak silhouette
  contrast, and character bodies come from the old wrestling rig. At 256 x 192 dark-on-dark shapes are hard
  to read.
- **Driving is one car.** The Regal has a nice model, but all traffic uses the same body; handling is one
  acceleration curve with a faster top speed when the CAR gear is bought. There is no engine/horn sound,
  suspension lean, skid, damage state, lane logic, or crash spark. Two traffic cars per block is thin.
- **Police are one car.** One MPD squad car, no foot police, no roadblocks, no multiple cars at high heat.
  WASTED/BUSTED appear in a separate card flow rather than as a smooth transition.
- **Buildings are mostly shut.** The studio, record shop, tape lab and corner store open. Other facades are
  visual only, and legacy rooms/shops remain in the binary. The world promises a city but only a few doors
  work.
- **Legacy code is still compiled in.** Old dating, drinks, jobs, legacy talk topics, old story strings and
  the old career campaign still sit in `world.c` and the editor panel. Some are unreachable; all add code
  size, confuse maintainers, and increase the chance of a feature belonging to a different game showing up.
- **No first-run teaching.** After the title the player is dropped into the block with bottom hints. The
  loop is not taught as a 30-60 second guided sequence. "No lore text" does not mean "no teaching".
- **The real Memphis map is not finished.** MS-23 is still `todo`: no Four Corners, no Riverside warehouse
  robed scene, no Pyramid destination and fence, and no 8 producer turf spawns in their lore places.
  MS-24 is `doing`; MS-25 endings are `todo`.

### 6.3 World upgrades

- Add a **Job layer** with data tables and 3-4 templates: hit, tail/ambush, deliver a dub under heat, escape
  a BUSTED chase. Every job has a card, 3 readable steps, payout, failure rule, completion card and retry.
- Rebuild the **bottom screen as one PDA** with a frame, icon header, larger map, GPS line, a single
  contextual panel and tap-to-pin waypoints. Show control hints only when the player is in a new context
  (first car, first gun, first body).
- Give each district **one landmark and one palette** from the lore: a Four Corners crossroads, a warehouse
  loading dock, a Pyramid fence and lit cap, a Frayser track, a Smokey City corner. Use the existing facade
  generator for more storefronts, signs, lit windows, roofline props and road markings. Keep VRAM and poly
  budget in check.
- Make **driving feel like driving**: steering that builds and returns, speed-sensitive steering, brake and
  reverse, handbrake, body roll, tire sound, engine pitch, horn, brake lights, engine damage and two more
  car shapes (a van and a hatchback/coupe). Traffic should use lanes and turn at block corners.
- Make **combat readable**: target ring, hit marker, hit flash, knockback, muzzle light, blood/impact
  decals, clear ammo count, reload indicator. Add foot police at 4-5 stars and two squad cars only if the
  frame-rate budget allows.
- Add a **short diegetic tutorial** as the first job: the HUD marks the target, shows "R", shows the reel
  hold, points to the TAPE LAB, then to the buyer. Use icons and a few words, not story pages.
- Add **street life**: 2-4 more ambient pedestrians if the frame budget permits, corner crowds, a boombox
  on the buyer corner, payphones, passing trains, storefront flicker, lit windows that react to FEAR, and
  small crowd reactions to gunshots.
- Finish **MS-23, MS-24, MS-25 and MS-22**. These are not optional polish; they are the game's content.

## 7. Music studio: findings and upgrades

### 7.1 What is strong and should stay

- It is a real sequencer: 8 rows, 16 displayed steps (32 stored), 5 patterns, chain, swing, triplet grid,
  ROLL, 808 bass with slides, a melody layer with scale lock, 4 kits, 12 keys, 8 bass voices, 12 FX samples,
  tape modes, grit, screwed speed, row FX sends, vocal takes, `.msig` save/load and WAV/ROM export.
- The `.msig` codec is solid: versioned, CRC-checked, old files load, and C/JS parity is tested by hashes.
- The Phonk House 132 template is the first arrangement that feels composed rather than generated.
- Vocal takes and recorded death samples make the studio part of the game world, not a bolted-on toy.

### 7.2 What makes it feel patched

- **Timing follows frame rate.** `seq_frame()` uses one call per studio loop; the top-screen 3D room is
  redrawn every loop. At 34 fps the tempo is about 57% of the real BPM. This makes the sequencer unusable as
  a music tool on slow frames and on hardware that drops a frame.
- **11 equal tabs.** `PRS SEQ PAD 808 MEL SNG MIX FIL TPE KEY VOC` are all 23 x 15 px. There is no grouping
  (make sound / make pattern / arrange / mix / save), no back button, and no "current screen" title.
  Most action buttons are 16 px high, below a comfortable stylus target.
- **The top screen is decoration.** A static 3D room with a desk and red lamp is drawn every frame and shows
  no useful state. Korg's second screen is the map of the instrument. The room could be an entry/exit
  transition, or a small corner; the rest should be live status.
- **A wall of text instead of controls.** PAD and MIX use tiny bars and three-letter labels. Faders, knobs,
  meters, waveform, tape reels and pad lighting are missing or minimal. `ROW PAN` is hardcoded. The mix has
  no peak/clip meter. The master slider was only added in MS-29 and exists only on the DS.
- **State is lost.** `.msig` v4 does not save vinyl, ROLL, 808 decay, cowbell lock, mute/solo, row pan,
  pattern length or names. The editor's live switches reset on open or starter load. A player cannot trust
  a saved song to reload the same sound.
- **Limited editing on the DS.** No undo/redo. No pattern copy/paste/fill/transpose (the editor has Copy and
  Paste; the DS does not). Only 5 patterns, no per-pattern length, only 16 of 32 stored steps shown, melody
  is one note per step with no gate or chord, and drums have no per-note length.
- **PRS is a spreadsheet.** It has speed, loop, hiss, beat, test/stop/press and stock counts, but no cassette
  label, sample waveform, A/B compare or physical press moment. "Press a dub" is the heart of the game and
  should feel like an event.
- **No perform screen.** The KEY tab plays keys and records live, and the PAD tab fires drums, but there is
  no KAOSS-style XY pad, no scale-locked jam surface, no live quantise, no loop capture and no way to
  perform a pattern while switching mute/solo. That is the main reason Korg feels like an instrument.
- **Presets are thin.** Phonk House is the only full template. Boom-bap/trap/house reuse the same
  auto-filled grooves, and the "DS-10 Demo" buttons are only a tempo and section order on the boom-bap beat.
- **Files are plain.** 8 fixed slots with minimal metadata; no tape-card browser with BPM/bars/time/preview.
  Save names and dates are not presented as a collection.
- **Editor and recipe mismatch.** The editor is a good mirror for patterns, but its Sigil presets only set
  BPM/swing, and its North Memphis panel edits a different game. No-code completion fails.

### 7.3 Music upgrades

- **Fix time first.** Drive the sequencer from elapsed time (frame counter accumulator that catches up, or
  an ARM7 timer tick). Drawing speed must not change tempo. Verify BPM drift at 30, 45 and 60 fps.
- **Rebuild the studio around 5 devices, not 11 tabs.**
  `TRACK` (pattern grid + per-row tools), `SOUND` (pads, keys, kits, knobs), `SONG` (chain, sections,
  preview), `MIX` (levels, pan, sends, meters, master, FX), `LIBRARY` (files, press, samples, templates).
  Each device gets at most 2 sub-pages. `PRESS` becomes part of the library/press flow. Big title, back
  chip and a persistent top status board with pattern/section, transport, VU and tape reels.
- **Make the top screen useful.** Show signal flow and live state: selected row/instrument, note, level,
  chain progress, master meter, a small scope or waveform and a turning reel. Keep the 3D room as the
  entry/exit transition, or cache it as a still background. This also removes the FPS hit.
- **Touch ergonomics.** Use a minimum 24 px target, 28-32 px for pads and main buttons, 8 px grid. Replace
  16 px rows with paged controls. Support drag-paint in the grid, drag sliders, tap-and-hold repeat and
  clear press states. Make all text at least the existing UI font at 1x, with a clear 3-size hierarchy.
- **Full-state `.msig` v5.** Save vinyl, ROLL, 808 decay, cowbell lock, mute/solo, row pan, pattern length,
  pattern names and current edit state. Keep v1-v4 loading byte-identically. Add 8-12 snapshots of
  undo/redo on the DS (about 1.7 KB per snapshot; 14-20 KB RAM) and an undo button in every editor.
- **Pattern workflow.** 8 patterns (A-H), 32-step (2-bar) patterns with a 16-step page toggle, copy/paste/
  duplicate/clear/fill/transpose, per-pattern length, chain of 16 with visual section blocks, section
  names (Intro, Drop, etc.) and section mute. Add groove templates and probability-free humanize only if
  timing permits.
- **Performance input.** A `JAM` page with 8 pads, one-octave keyboard, a KAOSS-style XY pad with the
  Phrygian/minor scale lock, octave/scale buttons, live quantise and hold-to-record. It should write into
  the current pattern the same way step entry does.
- **Sound design knobs.** Give each voice 3-5 real controls: kick tune/decay/tone, snare tune/snap/noise,
  hat decay/metal, cowbell tune/decay, 808 sub/decay/glide/distortion, keys attack/filter/tremolo, FX
  length/tone. Persist them in the kit or pack. Keep C and JS renderers byte-identical with a hash test.
- **Mix and master.** Per-row pan and level faders, mute/solo, Dirt and Echo sends, a master fader, live
  VU meters per row and for the sum, a clip LED and a selectable soft-clip/limiter mode. Add a real
  A/B compare in the editor WAV preview. Keep the existing honest limits text.
- **Pressing plant screen.** Show a cassette with a label the game fills in (song name, sample kind, BPM,
  dub count), a waveform of the recorded sample, beat/loop/speed/hiss controls, A/B preview, and a short
  reels-and-duplicator press animation that ends in a result card with price and FEAR change. This ties
  the studio to the street.
- **Library and teaching.** Replace the flat track list with cassette cards (name, BPM, bars, duration,
  date, kit, preview). Add duplicate/delete (with confirm), autosave of the current project and a short
  "make a beat in 60 seconds" guide: load a pack, edit one cell, add a bass note, press play, save. Add
  complete packs for Boom Bap, Trap, Lo-fi and Club, plus one full 8-bar pack per master beat.
- **Recipe packs and no-code.** See section 4.4. Replace the stale North Memphis editor panel with controls
  for the real loop: districts, leaders and tapes, prices/FEAR, beats, sound kits, mix presets, samples and
  show rules. Apply a pack to both the editor's `.msig` and the in-game studio. Prove the no-code test:
  change a leader name, tape name, price, kit, BPM, drum row, chain and master on screen, save, export, and
  see the change in the ROM.

## 8. Prioritised upgrade list

Effort is in focused developer-days for one person, including code, tests, art/audio variants where noted
and the emulator probe. It excludes real hardware testing and external music/art commissioning. Ranges are
planning estimates, not promises. Dependencies are listed because several items are cheap only after the
UI kit and timing fix exist.

### Release A - make it one finished game (prerequisite)

| ID | Upgrade | Why it matters | Main work | Effort | Depends |
|---|---|---|---|---|---|
| U01 | Finish the core story (MS-22/23/24/25) | The game is not yet the Memphis story it claims to be | New map data and landmarks; all 8 master captures + 8/8 gate; two endings; FEAR on radio/boomboxes; saves; probes and screens | 13-20 d | - |
| U02 | Replace the stale editor panel + MS-26 | The editor must edit this game, not an older one | New `nrnorthmemphis.js` data for loop/districts/leaders/prices/beats; editor panel; round-trip save/load; C data generation or NRGDATA block; pack application | 4-7 d | U01 |
| U03 | Timing and performance foundation | A music tool must keep time; the studio currently loses ~43% tempo at 34 fps | Frame-time accumulator or ARM7 tick; skip redundant draws; cache top room/bitmaps; dirty-rect 2D UI; 60 fps probe at 30/45/60 fps | 3-5 d | - |
| U04 | UI kit and style guide | One system is what makes screens look like one game | Palette, 2 fonts, 16/24/32 px components (tab, button, card, slider, knob, toggle, modal, toast), icon sheet, 8 px grid, transitions; document in `docs` | 4-6 d | - |

### Release B - the street feels like a GTA-like game, not a debug demo

| ID | Upgrade | Why it matters | Main work | Effort | Depends |
|---|---|---|---|---|---|
| U05 | Bottom-screen PDA rebuild | The busiest screen becomes the clearest | New phone frame; icon header; larger map; GPS route line; tap waypoints; one contextual panel; hints only when needed; cached regions | 3-5 d | U04 |
| U06 | World art pass | Dark flat boxes hide the city and the action | Per-district palette/skyline; new facades/signs/lit windows/neon; road markings; stronger silhouette and lamp pools; wet-road glints; 1 landmark per district; VRAM budget | 6-9 d | U01, U04 |
| U07 | Job and mission layer | The loop needs direction, reward and failure | New `job.c` tables; 3-4 job types; job card, step tracking, fail/retry, payout card, mission-passed card; first job doubles as tutorial | 5-7 d | U04, U05 |
| U08 | Driving and traffic pass | Driving is half the GTA promise | 3 vehicle shapes/classes; steering/brake/handbrake handling; engine/horn/skid feedback; body roll; lane traffic; crash sparks/damage; camera; touch hotwire mini-game | 6-9 d | U03, U07 |
| U09 | Combat and police feel | Gunfights must read at 256 x 192 | Target ring, hit marker, hit flash, knockback, muzzle light, impact decals; clear reload/ammo; foot police + 2 cars at high heat if FPS allows; cleaner WASTED/BUSTED transition | 4-7 d | U04, U06 |
| U10 | Street life and first-run tutorial | The city should feel alive and teach the loop without lore pages | First 30-60 s guided job with icon hints; 2-4 ambient NPCs if budget allows; corner crowd/boombox/payphones/trains/window flicker; FEAR reactions | 4-6 d | U01, U07 |

### Release C - the studio feels like an instrument, not a form

| ID | Upgrade | Why it matters | Main work | Effort | Depends |
|---|---|---|---|---|---|
| U11 | `.msig` v5 full state + undo/redo | Saved songs must reload unchanged; editing needs safety | Save live switches, pan, pattern length/names, edit state; v1-v4 compatibility; C/JS parity; undo stack on DS and editor | 3-4 d | - |
| U12 | Studio information architecture | The single biggest visual gap | 5 devices instead of 11 tabs; persistent top status/signal-flow board; big titles and back chip; room as transition/still; 24 px minimum controls | 5-8 d | U03, U04, U11 |
| U13 | Sequencer workflow | More music with fewer taps | 8 patterns, 16/32-step page, copy/paste/duplicate/fill/transpose, 16-slot visual chain, section names/mute; per-pattern length | 4-6 d | U11, U12 |
| U14 | JAM performance page | Korg's instrument feel comes from live input | 8 pads, keyboard, XY KAOSS pad with scale lock, octave/scale, quantised live record into pattern | 4-6 d | U03, U12 |
| U15 | Sound design knobs | The synth should be shaped, not only chosen | 3-5 macros per voice for drums, bass, keys, FX; knob/slider widgets; live audition; parameter persistence; C/JS hash parity | 6-9 d | U11, U12 |
| U16 | Mix, FX and master | The mix is currently three-letter labels and bars | Per-row pan/level, sends, master, live VU meters, clip LED, soft-clip/limiter mode, A/B preview | 4-6 d | U12, U15 |
| U17 | Pressing plant screen | Pressing is the game's signature action | Cassette label build, waveform, controls, A/B, reels/duplicator press animation, price/FEAR result card; binds to PRS logic | 3-5 d | U12, U05 |
| U18 | Library, templates and music tutorial | Players need a clear way in and a place to keep songs | Cassette-card file browser with preview/metadata, duplicate/delete/rename with confirms, autosave, 5 complete producer packs, 60-second guide | 4-7 d | U11, U12, U17 |

### Release D - creator product and final finish

| ID | Upgrade | Why it matters | Main work | Effort | Depends |
|---|---|---|---|---|---|
| U19 | Full recipe/producer-pack system | Recipes must deliver real sound and game data | New pack schema and validator; preview renderer; apply/undo to `.msig` and world data; cards; complete Boom Bap/Trap/Lo-fi/Club packs; 8 master packs; rename DS-10 layouts honestly; tests | 5-8 d | U02, U18 |
| U20 | Finish and QA pass | Prevents another pile of unreviewed features | Golden screen set, probe for each new flow, 30/45/60 fps runs, save/load and no-code round trips, audio-level checks, owner RG DS Plus checklist | 3-5 d | all |

Totals: **about 93-145 focused developer-days** for the full list, or roughly 4.5-7 months for one
developer. A realistic **minimum studio-grade cut** is U01-U05, U11, U12, U17, U18: **42-67 days**.
A fast **first visible win** is U03, U04, U05, U11, U12: **18-28 days**, but it cannot fix the story gap.

Suggested release order: U01 -> U03/U04 -> U05/U12 -> U02/U11/U19 -> U07/U17/U18 -> U06/U08/U09/U10 ->
U13-U16 -> U20. Put the art style guide (U04) before any texture or UI art. Put timing (U03) before any
sequencer feature.

## 9. What it will take

### Skills and workstreams

- **DS C/3D**: procedural world, camera, cars, combat, collision, VRAM/texture budget, 60 fps optimisation.
- **DS 2D/UI**: bitmap/tile UI, icons, palettes, cached panels, dirty-rect redraw, touch input.
- **Audio**: ARM7 mixer, 16-channel allocation, PCM8/22050/8000 formats, tempo clock, synth parameter
  rendering, C/JS parity.
- **Art**: pixel UI kit, icons, storefront facades, title/cassette/press art, animated reels/meters.
- **Game design**: job templates, economy/FEAR pacing, tutorial flow, fail/retry rules.
- **Music content**: 5-9 complete packs with distinct drums, bass, hooks, chain and mix.
- **Editor/Javascript**: `nrsigil.js`, `nrrecipes.js`, `nrnorthmemphis.js`, `editor_sigil.js`,
  `editor_recipes.js`, `editor_games3d.js`.
- **QA**: headless DeSmuME probes, editor/WAV parity tests, and the owner's RG DS Plus in DraStic
  (RetroArch's DS core is not the target here).

### Constraints to plan around

- Two 256 x 192 screens, touch only on the bottom. Top is 3D; bottom is 2D.
- ARM9 at about 67 MHz, ARM7 at about 33 MHz, 4 MB main RAM, 656 KB VRAM. Current ELF BSS is about 1.75 MB
  before new assets, so RAM is available but not unlimited. The 100 KB studio WAV buffer, 80 KB block
  soundtrack bank, 4 KB vinyl loop and sample buffers must stay accounted for.
- 16 audio channels (8 PCM + 8 PSG/noise in the minimal ARM7 used here). Eight drum rows, bass, keys,
  melody, vocal, vinyl and FX all compete for channels. More layers need a voice-allocation rule.
- No look-ahead limiter on the DS mixer. Be honest in UI: "SOFT CLIP" or "CLIP" is a mode, not a studio
  brick-wall limiter.
- Headless emulator is silent. Every audio claim must stay "rendered PCM/mailbox checked, not heard", and
  the owner must test on hardware.
- Existing probes read exact struct offsets (`Proj` fields, `Npc`, touch gx = x + 1). Any layout change
  needs the probe constants and host tests updated in the same change.
- Do not copy Korg or GTA art, sound, branding or large content. Borrow only interface ideas, numbers and
  structure.
- Do not add a 342-sound library, 99 scenes, 24-voice polyphony, multiplayer or a DAW export. Those do not
  fit this DS engine and would create new false promises.

### What "studio game" means as acceptance tests

1. A new player can finish the first kill -> record -> press -> sell -> FEAR rise without reading a manual.
2. The top screen is readable at a glance in a dark scene: player, target, waypoint and car are distinct.
3. The bottom screen shows one clear device: map, objective and one prompt, not five competing text bars.
4. Every visible button on the DS is at least 24 px tall and does something immediate (or says why not).
5. Studio playback runs at the written BPM at 30, 45 and 60 fps.
6. Saving a song and loading it back produces the exact same sound and the exact same WAV hash.
7. A full producer pack can be previewed, applied and undone on DS and in the editor.
8. A non-coder can change the city, leaders, prices, a kit, a pattern and a chain on screen and see the
   changes in the exported ROM.
9. The shipped binary contains no unreachable legacy dating/wrestling/story systems or stale editor text.
10. The owner can tell which checks ran and which were only emulator/code checks.

## 10. Files this work will touch

| Area | Files |
|---|---|
| World and jobs | `ds/engine/northmemphis/source/world.c`, `street.c/.h`, `econ.c/.h`, `town_data.h`, `masters.h`, `motion.c`, `wrestler.c`, `ui.c`, new `job.c/.h`, new `car.c/.h` if driving is split out |
| World art | `ds/engine/northmemphis/tools/gen_north_signs.py`, `data/fa_*.bin`, `data/w_*.bin`, new facade/icon/LUT assets |
| Audio and clock | `snd.c`, `ds/arm7` mailbox/timer, `phonk.c`, `studio.c`, `synth.h`, `msig.h` |
| Studio UI | `studio.c`, `msig.h`, `synth.h`, `phonk_house.h`, `groove_bank.h`, `nrsigil.js`, `ds/engine/sigil` compatibility clamp |
| Editor and recipes | `ds/kit/nrsigil.js`, `nrrecipes.js`, `nrnorthmemphis.js`, `ds/editor/editor_sigil.js`, `editor_recipes.js`, `editor_games3d.js`, `ds/editor/build_editor.py` if modules change |
| Tests and docs | `ds/tests/north_replan_probe.py`, `test_sigil.js`, `test_sigil_c.c`, `test_phonk_house.c`, `test_recipes.js`, new probes; this plan, `NORTH_MEMPHIS_REPLAN.md`, `SIGIL_STUDIO.md`, `tasks.json`, `TASKBOARD.md` |

## 11. Recommendation

Do not start with more sounds, more tabs or more city size. Start with:

1. **U01** (finish MS-22..25) so there is a complete game to polish.
2. **U03 + U04** (real-time clock and UI kit) so every later screen is cheap and consistent.
3. **U05 + U12** (PDA and studio shell) so both halves look like products.
4. **U11 + U19** (full state and real producer packs) so the music side and the creator side are honest.
5. **U07 + U17 + U18** (jobs, press and library) so the loop and the music studio both have a proper
   beginning, middle and end.

Then add the art, driving, combat, street life, JAM page and sound knobs in that order. Re-check the
one-job-per-screen rule after every release: if a new feature needs another tab, another strip of text or
another tiny button, the design is going backwards.
