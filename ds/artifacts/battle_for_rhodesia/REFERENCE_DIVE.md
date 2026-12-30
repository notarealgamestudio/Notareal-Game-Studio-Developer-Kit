# Reference deep dive: C.O.R.E. and Call of Duty: MW3: Defiance (DS) + historical symbols

Scratch work only: ROM contents were unpacked under `/tmp/dive/` with `ndstool`; no ROM data or
artwork from either commercial game is copied into this project. All art here is original.

## 1. C.O.R.E. (DS) - what the code and data show

ROM layout (unpacked): 3,015 files in 14 folders - `levels`, `maps`, `textures`, `models`,
`materials`, `GamePlayObjects`, `gui`, `fx`, `particles`, `decals`, `films`, `movies`, `texts`.

- **Levels are plain-text manifests.** `levels/single/*.level` (16 files, 500-700 B) only list
  `mapFile "maps/single/N/worldN.lwrld"` and `textFile "texts/..."`. A level is a list of
  chunks, not one file.
- **World chunks** (`maps/single/N/worldN.lwrld.NNN.bin`) are binary, tagged (`LWRL`, `LRGN`)
  and reference objects and textures by name (`sciana_budynek3.ltex`).
- **Objects are text definitions.** `models/*.lobj` holds `mesh "gun.lmesh"`,
  `material "gun.lmat"`, `collidable false` - so props are assembled from shared meshes and
  material files.
- **Textures** (`textures/*.ltex`, 716 files, ~11 MB) use an `LTEX` header for small ones
  (2x2.ltex = 102 B) and a headerless/compressed block for large ones (1.ltex = 66 KB).
  Materials (237 files) bind them, GUI pictures (78 `.chbg`) are separate full-screen images.

Take-away for our game: data-driven levels plus shared textured materials, billboard sprites
and pre-rendered GUI screens is exactly the architecture our `nrrhodesia.js` packer + world3d
engine already follows (missions as boxes/entities/objectives, 7 tiled materials, 6 art
screens, sprite billboards).

## 2. Call of Duty: Modern Warfare 3: Defiance (DS) - what the ROM shows

- Header: `CALLOFDUTY8`, NTR-B5BE-USA, Activision, ARM9 0xF939C, ARM7 0x26488. The ROM is a
  virtual filesystem (`FileData.bin` 61.5 MB, `FileInfo.bin` offsets, `FileNames.bin` 2,735
  names) of Nitro 3D models/animations (`.nsbmd`, `.nsbca`, `.nsbma`) and level folders.
- **Weapon handling is modelled as four separate first-person animations per gun:** base
  idle, `_fire`, `_ads` (aim-down-sights) and `_ads_fire`, plus `_reload` and a third-person
  model. Examples: `ak47_fire/ads/ads_fire/reload`, `m4_fire/ads/...`, `deagle_*`,
  `m40a3_*`; knife has `knife_fp_idle`, `knife_slash`, `knife_stab`, `cross_knife_fade`.
- **Weapon roster** is period-modern (M4, AK-47, SCAR, M40A3, Dragunov, RPD, MP7, MAC-10,
  Skorpion, SPAS-12, RPG, M72, M79, HK G36) with separate first-person and third-person
  meshes - the game is a campaign shooter, not a reskin.
- Levels are named by mission (`m01_wild`, `m03_over`, `m05_town`, `m13_cargo`...), with
  `dialogues`, `animations`, `collisions` and `comicpanelscripts` folders: story beats
  (comic-panel briefings, radio dialogue, scripted events) are data, not hard-coded.
- In-game HUD observed from emulator screenshots: objective strip top-left, ammo box
  top-right, tactical map centre, big FIRE button left, knife button bottom-left, AIM and
  RELOAD buttons right, action bar bottom-centre; weapon name banner top-centre when a gun
  is drawn; L/R fire with real recoil; Y raises/switches weapon.

Take-away for our game (what "feel" means): gun state machine (raise, idle, fire, ADS,
reload, melee), weapon name banner, recoil, audio-visual feedback; bottom-screen touch
buttons laid out like Defiance; mission scripts with radio lines and briefing screens.

## 3. Historical symbols for the game (verified descriptions)

| Symbol | Verified description | Source |
| --- | --- | --- |
| Flag of Rhodesia, 11 Nov 1968 - 1 Sep 1979 ("the green and white") | 1:2 flag, three vertical stripes of equal width green-white-green; coat of arms centred in the white stripe, arms height = 3/5 of flag height (Flag of Rhodesia Act 1968). Also used by Zimbabwe Rhodesia 1 Jun - 1 Sep 1979. | crwflags.com/fotw/flags/zw-rhod.html; flaginstitute.org ICV27 Berry; Wikipedia Flag of Rhodesia |
| Earlier flag, 8 Apr 1964 - 10 Nov 1968 | RAF sky-blue ensign, Union Jack canton, Rhodesian shield in the fly (no disc). | crwflags.com/fotw/flags/zw-sr2.html; Britannica |
| Coat of arms (Royal Warrant 11 Aug 1924) | Green shield with a gold pick; white chief with a red lion between two thistles (from Cecil Rhodes's arms); two sable antelopes as supporters; crest: gold Zimbabwe Bird from the Great Zimbabwe soapstone birds; motto "Sit Nomine Digna". | flagdb.com/rhodesia; flaginstitute.org |
| Rhodesian SAS (C Squadron) | Beige beret with embroidered SAS winged dagger on a black shield; white metal badge: sword hilt uppermost, yellow-metal wings and scroll "WHO DARES WINS"; raised as C Squadron (Rhodesian) SAS in 1962 out of Malaya. | iwm.org.uk 30146863, 30091105 |
| Rhodesian Light Infantry | White metal badge: bugle horn with a lion above (holding a tusk in later pattern), scroll "RHODESIAN LIGHT INFANTRY". | iwm.org.uk 30146863; Ditsong Museums |
| Rhodesian African Rifles | Matabele-style shield with a knobkierie and crossed spears (assegai, digging spear), scroll "RHODESIAN AFRICAN RIFLES". | iwm.org.uk 30146863; US Army CSI paper |
| Selous Scouts | White metal osprey/eagle with raised wings on a scroll "SELOUS SCOUTS"; regimental standard motto "Pamwe Chete" (together only). | iwm.org.uk 30146863; theselousscouts.com; iwm.org.uk 30017167 |
| Grey's Scouts | Bugle horn surmounted by a horse's head, scroll "GREY SCOUTS". | iwm.org.uk 30146863 |

## 4. What was added to the game from this dive

- `ds/tools/build_rhodesia_symbols.py` draws original art from the descriptions above:
  the 1968-1979 flag (1:2, equal green-white-green bands, coat of arms at 3/5 height) and the
  C Squadron winged dagger badge ("WHO DARES WINS"). It composites a flag and badge on the
  title art and a flag ribbon on each mission briefing art. Base pictures are kept in
  `source_art/base/`.
- Bottom-screen HUD draws a small green-white-green flag with the gold bird and shield mark
  next to the mission code.
- Historical framing stays: Rhodesia was an unrecognised white-minority state; the game does
  not endorse it. Captions and notes keep that line.
- Unit insignia strip on the title art: RLI (bugle, lion, scroll RHODESIAN LIGHT INFANTRY),
  RAR (shield, crossed spears, scroll RHODESIAN AFRICAN RIFLES) and Selous Scouts (osprey,
  scroll SELOUS SCOUTS, motto PAMWE CHETE), all original drawings from the IWM descriptions.
- Owner specification controls (section 4) now in the engine: L aim, R fire, A reload,
  B interact/hold to plant or mark, X weapon switch, Y contextual knife, START pause,
  D-pad move, stylus aim, bottom-screen FIRE/KNIFE/AIM/RELOAD buttons and airstrike bar.
- Distance fog (section 5): DS hardware fog blends far scenery into the mission sky colour.
- Still to adopt from the dive (next steps): per-gun ADS/reload/melee animation poses,
  scripted radio/cutscene lines, control remap screen, 15-mission campaign, vehicles, AI
  patrol/cover/squad behaviour, unlockable historical archive, audio manager.

## 5. Campaign specification alignment (owner document, 2026-12-27)

Built on the existing world3d engine (mode 6 `rhodesia`, template `battle_for_rhodesia`):
first-person 3D on hardware, stylus/drag aim plus D-pad, weapon/ammo/health/objective HUD,
touch airstrike, synchronized bottom tactical map, mission briefings and debriefs, save of
unlocked missions on the flashcard next to the ROM, campaign data fully editable in the
C Squadron studio tab.

Built since (2026-12-27): the 15-mission campaign and scripts, cutscene/radio beats and
cameras, enemy patrol/cover/squad AI, configurable control remap with a pause-menu screen.
Not yet built: crouch/climb/swim, drivable vehicles (Alouette III, Land Rover, boats),
unlockable historical archive, baked lighting passes, audio manager with music.

## 6. Pre-rendered art pack (2026-12-27)

The inspiration ROMs both carry pre-rendered presentation art: C.O.R.E. has 78 full-screen
`.chbg` GUI pictures and Call of Duty: MW3 Defiance uses pre-rendered briefing/loading art
and per-gun first-person meshes. Our equivalent is the RART/RSPR/RTEX pack, rebuilt as an
original DS-era set with period-accurate Rhodesian Bush War subjects:

- **16 screens (256x192, 8bpp, 256 colours):** a title picture plus one loading card per
  mission, each showing that mission's place and task (overlook, railway bridge, parachute
  raid, mortar pit, night road bridge, pontoon, depot, village, convoy, river bridgehead,
  store camp, mine track, campfire, trail, last bridge in Lusaka). The title carries the
  flag, C Squadron badge and RLI/RAR/Selous Scouts strip; every mission card carries a flag
  ribbon. Rhodesian troops in the title and mission pictures are white soldiers (C Squadron
  SAS was a white unit). Source pictures in `source_art/base/`; symbols composited by
  `build_rhodesia_symbols.py`, which places the overlays inside the 4:3 frame the art builder
  keeps; packed by `build_rhodesia_art.py`.
- **Title-screen bottom panel (2026-12-27):** the first version was a plain text mission list.
  It is now drawn as a briefing panel: header banner with flag, title and a C Squadron shield;
  a 3 x 5 grid of operation plates (number tab, padlock glyph for locked missions, gold frame
  and bright green text for the selected plate); a dossier with a live 49 px mini-map, code,
  date, name, place and brief of the selected mission; and a DEPLOY button. Touch and D-pad
  select on the grid; tapping the selected plate or the DEPLOY button starts the mission.
- **4 enemy sprites (64x128, 4bpp):** militia, gunner, marksman and commander drawn as
  1970s guerrilla fighters (olive or khaki cotton, bush hats or caps, AK-pattern and
  drum-fed machine guns) instead of generic modern soldiers.
- **4 weapon viewmodels (128x128, 4bpp):** R1 (FN FAL-pattern) rifle, FN MAG, AK-47 and
  AM-180; the engine picks the viewmodel for the selected weapon instead of showing one
  AK-pattern gun for all four.
- **7 textures (64x64, 4bpp):** granite, thatch, wood, earth, dry grass, river water,
  riveted olive metal plate.
- **Data window:** raised from 512 KB to 1 MB (`NRG_CAPACITY`) because 16 screens at
  49,668 bytes each plus sprites, viewmodels, textures and the campaign block come to about
  929 KB. RART clamp 16, RSPR clamp 8 (sprites 0-3 are 64x128, 4-7 are 128x128).

Accuracy limits to state plainly: the pictures are stylised illustrations, not photographs.
Figure-held weapons and the Ruya helicopter are approximate; some figures carry small
shoulder patches the prompts did not ask for. The flag, badge and unit strip are original
vector-style drawings from the descriptions in section 3, and the framing note still stands.

## 7. Adopted from the dive: cinematic flow and replay value (2026-12-27, WP-7.182)

Call of Duty: MW3 Defiance DS tells its story with pre-rendered briefing/loading art, radio
dialogue and scripted camera moments between fights; C.O.R.E. is an intense corridor FPS with
touch controls. Built into the world3d campaign engine from that study:

- **ST_INTRO cinematic insert:** after the loading card the engine loads the mission, shows a
  wide high camera over the real map (enemies, huts and pickups included), glides it down into
  the player's eyes with smoothstep easing (~3.5 s), draws black letterbox bars with camera-space
  overlay quads, and runs a bottom-screen title card: operation code and name, place and date,
  "COMMAND // RADIO" with the opening script beat typed out, objective and hostile counts,
  difficulty, control hints, "A/START: SKIP" and a progress bar. A, B, START or touch skips.
- **Debrief medals and records:** wins are rated BRONZE/SILVER/GOLD (par time = objectives x 50 s
  + 40 s; GOLD = par time and >= 50% accuracy, SILVER = one, BRONZE = neither), drawn with a
  medal disc; the debrief shows NEW BEST! or the stored best. A 53-byte profile file
  `<rom>.prof` (magic RPF1) stores difficulty, unlocked mission count and per-mission best score
  and medal; the title grid shows cleared missions in gold and "BEST <score> <medal>" for the
  selected mission.
- **Difficulty:** RECRUIT / REGULAR / VETERAN chosen with SELECT or by tapping the DIFF label
  on the title; scales damage taken (x0.6 / x1.0 / x1.5), enemy hit chance (-0.10 / 0 / +0.09)
  and the final score (x0.8 / x1.0 / x1.25).
- **Combat feedback (C.O.R.E.-style intensity):** alerted enemies throw grenades (max 4 live,
  fuse 95 frames, slides toward the player, blinking charge box, "GRENADE!" HUD flash, radius
  damage to the player, cooldown 150-420 frames by difficulty), screen shake on firing, damage
  and blasts, and a weapon-switch raise delay (12 frames).
- **Not built yet:** quick-time touch moments in the insert, more than one briefing picture per
  mission, a comic-panel story screen, drivable vehicles and the unlockable archive.

## 8. Screen comparison with the inspiration ROMs and improvement plan (2026-12-27)

Compared our shipped screens (`screens/01..14`: title, loading card, play, pause, insert, debrief) with what the dive recorded for C.O.R.E. and CoD MW3: Defiance DS (sections 1, 2). The inspiration ROMs are not in this workspace, so the right-hand side comes from those notes, not from fresh captures.

### Top screen (the 3D view)

Play view today (`03_play`, `04_fire`): one red-earth tile repeated to the horizon, a low ring of grey blocks as the edge of the world, a few blob trees, a single flat blue sky and a soft orange-brown gun sprite. The engine already has face shading, depth fog, textured ground and walls, and an explosion effect. The flat look comes from repetition and from missing layers, not from a missing renderer.

| Gap seen in the screenshot | Change |
| --- | --- |
| Flat single-colour sky | Sky gradient in bands (deep blue to pale horizon), horizon set to the fog colour so land melts into sky |
| One ground tile everywhere | 2-3 earth/grass tiles picked by position, worn dirt tracks, small grass-tuft and stone billboards |
| Empty mid-ground | Set dressing in the mission data: round thatched huts, kraal fences, poles, wrecks, trees with a trunk and a wider canopy, a distant hill silhouette layer |
| Gun sprite looks soft and static | Per-weapon frames for idle, fire, aim and reload, muzzle flash sprite plus a short light flash on the world, recoil kick, tracer streaks |
| Enemy sprites are small and identical | Larger drawing, stand and fire poses, white hit flash, falling death frame, dark blob shadow under each enemy and pickup |
| Bullets hit nothing visible | Dust puff on ground, spark on walls, red edge vignette on the top screen when the player is hit |
| Top-screen HUD | Keep it to crosshair, hit marker and the damage vignette (already close) |

### Bottom screen (the touch panel)

CoD Defiance DS layout from the dive: objective strip top-left, ammo box top-right, tactical map centre, big FIRE left, knife bottom-left, AIM and RELOAD right, action bar bottom-centre, weapon name banner. C.O.R.E. uses large thumb zones.

Our panel today (`03_play`): one dark-green slab in one big pixel font, all text the same weight and colour. Visible defects:

- The objective sentence spans the whole width under the weapon tabs and wraps into a stray "CAMP" that crashes into the next row.
- "OP NEUTRON" is printed twice (objective strip and under the radar).
- Every touch control is a box with a word: FIRE, KNIFE, AIM, RELOAD, X/TAP; no icons. "NO AIR SUPPORT" is a long text bar.
- No state colours: low ammo, low health and a ready airstrike all look like everything else.

Plan:

1. **Two font sizes and real icons.** Small face for labels and the objective, icons inside the touch buttons (bullet, crosshair, knife, reload arrows, radio mast). Big digits only for ammo and HP.
2. **Four clear zones.** Slim objective bar with a single short line; weapon plate with the gun silhouette and ammo count; large left/right touch buttons with a pressed glow; centre radar kept; bottom context bar where the airstrike slot shows an aircraft icon and lights only when strikes remain.
3. **State colours.** HP bar green, amber, red; ammo turns amber below a quarter; airstrike button pulses when ready; disabled controls dimmed.
4. **No clipped or doubled text.** Short objective text for the bar, clamped lines, mission code shown once.
5. **Weapon tabs as silhouettes** taken from the four viewmodel sprites.

### Other panels

- Loading card bottom (`02_loading`): the date is printed twice (header and list) and the brief runs to five lines. Use one date line, a three-line brief, a progress bar and "A: SKIP".
- Intro card (`11_intro`): reads well; keep.
- Title bottom (`01_title`): already a designed panel; add the mission art thumbnail in the dossier and small medal pips on cleared plates.

### Priority

- **P1, biggest gain per effort:** bottom HUD redesign; sky gradient; crisp viewmodels with fire/aim/muzzle flash; enemy blob shadows.
- **P2:** ground tile variation and dirt tracks, grass and prop billboards, distant hills, impact puffs and damage vignette.
- **P3:** comic-panel briefing, extra pictures per mission, quick-time touch moments, drivable vehicles, historical archive.

## 9. Fresh play test of both linked ROMs (2026-12-27, WP-7.192)

Both linked ROMs were downloaded again (C.O.R.E. "CREEHG", 64 MiB; Call of Duty: MW3 Defiance DS "CALLOFDUTY8", 64 MiB) and run in the headless DeSmuME harness (`ds/tools/dsrun.py`). The notes below are what the captures showed this session. No ROM data or artwork is copied into this project.

### Call of Duty: MW3: Defiance (DS)

- Boot: publisher/developer logos, then a menu sequence. The main menu lists SINGLE PLAYER first (then Options, Statistics, Leaderboards).
- Choosing Single Player first opens a control-scheme screen. **Stylus Controls** is the default: D-pad moves, L aims down sights, R fires, and the stylus aims and presses actions on the touch screen. **Button Controls** replaces stylus aiming with tilting the DS to turn the camera.
- The story opens with a real-time 3D cutscene on the top screen: snowy hills, pines, wooden houses, a truck, a helicopter and paratroopers dropping in; the bottom screen carries text, and the game waits for "Touch the Touch Screen to Continue".
- In-game captures from the earlier dive (`ds/.core_ref/cod2/j_02000.png`, `s_02150.png`): the top screen is a full 3D landscape with a hillside horizon, snow-covered ground, wooden walls and crates, tank traps, trees, soldiers and a first-person rifle model. The bottom screen has large touch button panels down the left and right edges (icon and label), a tactical map at top centre, ammo top-right and one action icon bottom-centre.
- Guns are 3D first-person models with separate fire, ADS and reload poses; each shot has recoil and a muzzle flash.

### C.O.R.E. (DS)

- Boot logos (Guilty, NoWay) -> title -> language select (English, Deutsch, ...) with an on-screen OK button.
- The harness stylus does not register (the same limit already recorded for our own game), so the OK button on the language screen could not be pressed in the emulator this session and play was not reached. The C.O.R.E. play notes therefore stay as recorded in sections 1 and 7: corridor/lab first-person shooter, large touch zones, 3D gun and textured rooms.
- Plainly: C.O.R.E. gameplay was not watched this session; the CoD Defiance DS notes above come from fresh captures plus the earlier in-game captures.

### What changed in our game because of this (WP-7.192)

- **OP NEUTRON is now one real 3D place:** a track from the landing zone to a walled camp with a gate, a store hut you can walk into (thick walls, door gap, roof, crates), living huts, tents, two watchtowers, a truck, a yard of crates and sandbags, plus scrub and granite. Walls and ground keep their textures.
- **Enemies are 3D soldiers, not pictures:** striding legs and boots, torso with webbing and pack, head with a bush hat, arms and rifle, muzzle flash when firing, white hit flash, and a fallen body with a dropped rifle when killed.
- **The gun is a 3D first-person rifle:** stock, receiver, grip, magazine, handguard, barrel, front sight, carry handle, both hands and sleeves, drawn in camera space with walk bob, ADS shift, recoil, raise, reload dip, knife swing and muzzle flash at the barrel tip.
- **Bug fixed:** the insert camera wrote its downward pitch into the player's `pit`, so play always started looking at the ground. `pit` is reset to 0 when the insert ends.
- **Side features are off for now:** the comic briefing is skipped, the archive button and X/B archive open are removed, quick-time prompts and air-strike calling are disabled, and mission 1 has no vehicles or rail.
- **Sound:** master volume 70, blips quieter, no hit blip.
- Not verified: frame rate on hardware, sound heard, C.O.R.E. gameplay this session, touch buttons in the harness.

## 10. ICW and Tony Soprano Pro Skater renderer dive (WP-7.193)

Owner direction after WP-7.192: the look and feel must come from the two good DS 3D engines in the repo, **ICW** (`ds/engine/northmemphis`) and **Tony Soprano Pro Skater** (`ds/engine/skate3d`), not from stevie3d. Their source and captures were read again (`ds/artifacts/icw_wrestling/screens/04_in_ring.png`, `docs/games/img/tony_soprano_pro_skater_glorified_crew_900.png`).

### What ICW and Tony Soprano Pro Skater actually do

- **Display-list recorder:** geometry is recorded once into a packed GPU command list (command + data words in a RAM pool, `g_rec[0] = length - 1`, then commands) and replayed every frame with `glCallList`. The ARM9 only pushes matrices and calls a handful of lists; the DS geometry engine does transforms and lighting.
- **Command opcodes used (ICW `icw.h`):** `0x20` vertex colour, `0x21` normal, `0x22` texcoord, `0x23` vertex, `0x29` poly format, `0x2A` tex param, `0x2B` palette base, `0x30` diffuse/ambient, `0x40`/`0x41` begin/end primitive.
- **Hardware transforms:** `glPushMatrix` / `glTranslatef` / `glRotateY` / `glRotateX` / `glScalef` for the model, `gluLookAt` for the camera, FOV about 48.
- **Hardware lighting:** two lights enabled with `glLight` (`lights_on()` values copied from ICW), `glMaterialf` specular/emission, per-vertex `DIFAMB` (packed diffuse + ambient) and packed normals (`NORMAL_PACK`). Lathed smooth-shaded body parts (legs, torso, arms, head) with a 64x64 face-wrap texture; bush hat as a lathed brim and crown.
- **Outline:** `GL_OUTLINE` dark silhouette edges around the lit soldier lists (outline colours set with `glSetOutlineColor`), enabled only for the soldier pass while the world, gun and HUD are drawn with calculated colours.
- **World:** static world split into display-list chunks (ground chunks, building cells, ridge, rocks) and culled per frame so the GPU only gets nearby lists.

### What was changed in our engine (`ds/engine/world3d/source/main.c`)

- Added a display-list recorder (`rec_begin/rec_end`, `RV/RT/RC/RN/RFmt/RDifAmb/RB/RBegin/REnd`), pools (`rhod_pool`, `sd_pool`), `lights_on()`, `gluLookAt` camera, FOV 48 (minus 8 when aiming down sights).
- `DIFAMB` on DS needs `0x80008000 | dif | (amb << 16)` (bit 15 set diffuse, bit 31 set ambient). The literal ICW `dif | (amb << 16)` value made DeSmuME segfault in the lighting stage.
- Soldiers rebuilt ICW-style: lathed smooth-shaded parts with hardware normals, 64x64 face wrap, bush hat, two LODs (near SEG 8 / far SEG 4), per-type gear palettes, recorded into display lists, hardware lit and outlined; frustum and 34 m distance culling; hip swing and muzzle flash billboards kept.
- World recorded into chunks once per mission: far skirt, 16 ground chunks (5x5 tiles), 64 building cells (16 m), ridge, rocks; per frame only ground chunks within 56 m (not far behind) and building cells within 38 m are called.
- HUD: fast-path pointer writes in `text()`/`sfont()`, precomputed circle clip table for `mapclip`/`disc`, trig calls removed from the radar sweep, player arrow and reload icon (table lookup), bottom-screen DMA only when the HUD changed.
- Fixed white title/loading/debrief top screen: the 256x192 8bpp art texture (64 KB) plus the shot and ground textures filled the 128 KB VRAM_A texture bank. `vramSetBankB(VRAM_B_TEXTURE)` gives the art a second texture bank; art screens now show (screen 53).
- FPS readout kept in the engine for diagnostics: hold SELECT in play to see `FPS nn` bottom-left.

### Emulator measurements (DeSmuME harness, not hardware)

- 900-frame mission-1 combat run with SELECT held: frames per second readout 53-56 (earlier stevie3d-era build read about 28).
- Timer-tick split per frame (523657 Hz timer, 8738 ticks = one vblank): logic about 3.4-4.0 k ticks, render about 3.3-4.1 k ticks (body about 7.4 k, fits one vblank), HUD software redraw about 8 k ticks every 12 frames, which makes every 12th frame take two vblanks.
- World, soldiers, gun sprite viewmodel, HUD and menu art all render; screens 53-55 added.

### Getting to 60 fps in mission 1 (WP-7.194)

- **Play HUD slices:** the play HUD is drawn in 7 disjoint band groups, one per frame, each with its own repaint rectangle (`hud_band`) and a row-DMA flush of only those rows (`hud_flush_slice`). Full-screen bottom DMA now only happens on menus/full-redraw frames.
- **Overlays:** radio, banner and pause redraw the whole HUD only when their content changes (key hash), not every 12 frames; bounce/grenade warning lives inside the radar slice; key presses no longer force a full redraw in play.
- **World/AI:** `blocked()`/`floor_at()` use a compact per-cell box list (`glist`, 48-box cap, bitset fallback); fast math helpers (`fast_sqrtf`, `fast_atan2f`, `fast_sinf`, `fast_cosf`); `has_los` bbox reject; heavy enemy AI every 4th frame with step scaling; far soldier LOD 3 sides; culls 26 m for soldiers and trees.
- **Emulator readout (DeSmuME, timer 523657 Hz):** SELECT-held mission-1 test ROM shows `FPS 59` (true 60; the integer readout truncates 59.99) in idle, movement, reload, combat and grenade-warning windows; one 56 window at the first transition. Screens 56-57.
- **Not verified:** real DS hardware FPS/feel, sound, touch, other 14 missions.

## 11. Long-play search + in-emulator deep dive (2026-12-28, WP-7.195)

### Long-play and video search

- **Call of Duty: MW3 - Defiance full long-plays found:** LongplayArchive `https://www.youtube.com/watch?v=X6QKtMFIJrY` (2 h 08 m 44 s); also `WluY0DA7p6A` (4K full game, 2 h 04 m), `Jy78KuslpnI`, the 27-part playlist `PL5D2772577F8172EA`, and `2h1-J09rQfk` (one-sitting run).
- **C.O.R.E. DS:** no full long-play found. Gameplay recordings found: `eWYl3_1DTlw` (John GodGames, 22 m 38 s), `hNfhx6lms1E` (8 m 19 s), `8FDBi-aRSmc` (11 m 15 s), review `hfusw3uP01k`; GameSpot clips "Storming the Halls With a Shotgun", "Going Door to Door", "Bad Guys in the Subway".
- **Limits:** direct YouTube download from this VM is blocked by the "Sign in to confirm you're not a bot" check (web/Safari/mobile/tv/iOS/creator clients, Invidious, Piped and cobalt all failed). So the notes below come from playing both ROMs in the emulator, OCR and screenshot review, and written control guides/walkthroughs; the long-play streams themselves were not watched here.

### C.O.R.E. (ROM `/tmp/ref_core.bin`, 64 MiB, code CREE)

- Route: boot -> language (English, OK) -> CHOOSE YOUR DS -> main menu -> Singleplayer -> New Game -> difficulty -> loading -> first mission with squad in a corridor.
- Bottom HUD: silver/grey arched metal frame, five weapon slots across the top (three bullets lit for the rifle, two empty), red vertical health pipe at left with 100, round green scanline grid radar in the centre with white objective text above it, "AMMO 150" and an orange vertical ammo pipe at right. White objective text sits top-left on the 3D screen.
- Controls: D-pad move, stylus look, L/R fire, A/B jump, X/Y crouch; pause menu OPTIONS / EXIT TO MENU / RESUME. There is no separate FIRE button; the bottom screen is the aim/action surface.
- Holding L for 80 frames dropped ammo 150 -> 137 and left a bullet-hole decal on the corridor wall. Squadmates ran forward down the corridor; the gun model with hands sits bottom-right.

### Call of Duty: MW3 - Defiance (ROM `/tmp/ref_cod.bin`, 64 MiB, code B5BE)

- Route: boot -> main menu -> Campaign -> Control scheme (Button Controls) -> Continue -> Recruit -> mission 1 "Wild" (Alaska, 0700 Hrs). D-pad moves, A/B/X/Y turn/look, L aims, R fires, touch action buttons.
- Opening is a tutorial: top screen "Walk forward by holding Up on the +Control Pad." + "Touch the Touch Screen to Continue". Tapping the touch screen dismisses it; the player has no weapon yet; a 3D squadmate runs past; the heading changes with A/Y look.
- Bottom HUD: compass strip N/NE/E with a centre marker and the numeric heading top-right (seen: 22, 51), round compass rose, red-grid square radar with a white player triangle, yellow pulsing objective marker and a green friendly marker, ammo count top-right (25), big left/right touch buttons with a circle-slash icon when an action is not available, knife bottom-left, reload arrow bottom-centre. Top-left chapter box (Sgt. Wilson / Alaska / 0700 Hrs) and a yellow "New Objective Added" strip on the top screen.
- Pause menu: Resume / Exit / Options.

### What changed in mission 1 (WP-7.195)

- **Top-screen text layer** built from an 8x8 font atlas texture (`build_topfont`, `top_text`, `overlay_qz`): a Defiance-style two-step tutorial at mission 1 start ("HOLD UP ON THE +CONTROL PAD TO WALK." / "TOUCH THE TOUCH SCREEN TO CONTINUE", then "LOOK: STYLUS OR HOLD L + D-PAD" / "FIRE: R / FIRE BUTTON. TAP TO GO ON.") that advances on a real touch; after it the live objective shows top-left on the top screen.
- **Compass strip** above the radar (sliding N/NE/E labels every 45 degrees, ticks every 15 degrees, centre marker, 3-digit heading) as in Defiance; the radar keeps CORE's green round scanline look but now uses a white triangle player marker. The radar area is rearranged to fit both.
- **CORE-style 5-slot weapon strip** beside the two weapon plates (filled slots lit, current slot in gold), CORE red health pipe (amber/red warning at low HP), beveled touch buttons and plates, and an amber new-objective strip in the objective bar for 2.5 s after an objective changes (it waits for any active radio line, because the sliced HUD is paused during radio overlays).
- **Two C Squadron sentries** (same lit 3D lathe soldier model) stand at the landing zone as squad presence in mission 1.
- **Clipping fix:** camera-space overlays live in x +/-0.059, y +/-0.044 at z = -0.1 with the 48 degree FOV; the older +/-0.07 overlay coordinates were outside the frustum. Top text and HUD pieces now stay inside it.
- **Emulator checks:** tutorial steps 0 -> 1 -> 2 seen at frames 480 / 560 / 660; amber objective-change strip seen at frame 960 in a temporary 5000-HP test build (not shipped; shipping HP restored to 100); SELECT-held frame shows `FPS 59` (true 60) at frame 744. Campaign ROM 1,405,552 B, md5 36844eff9042b27903d0cb0c031f52e1, both copies equal, NRVerify true. Screens 58-61.
- **Not verified:** the video streams themselves (download blocked), a full playthrough of either reference game, real DS hardware FPS/feel/sound/touch, other 14 missions (untouched).

## 12. Control fix and cinematic mission opener with title card + flag (2026-12-28, WP-7.196)

Owner feedback after playing the WP-7.195 ROM: pressing L1/L2 pointed the view at the sky; shoulder buttons should fire the gun; the D-pad/joystick should be for movement/directional input; and the game needs an intro cutscene with the game title on the top screen at the end and the Rhodesian flag in it, with a cinematic look instead of plain text.

- **Root cause found:** in `step_player` the AIM button (default L) enabled `lookmode`, which changed the D-pad from walking to looking. Holding L (or catching it while walking with UP) made UP pitch the camera to the sky.
- **Controls now:** D-pad always moves and strafes (it never changes the view); the stylus drag (or the handheld's right stick mapped to the DS stylus) looks left/right and up/down; both shoulders L and R always fire (`fb = rhod_kb[0] | KEY_L | KEY_R`); ADS is the right touch AIM button (or a remapped non-shoulder AIM button); A reload, B use/plant, X weapon, Y knife, START pause. Pause CONTROLS screen notes "L / R ALWAYS FIRE". Tutorial step 2 reads "LOOK: STYLUS OR RIGHT STICK. / FIRE: L / R BUTTONS. TAP TO GO ON."
- **Cinematic intro:** extended to 480 frames (8 s, skippable with A/B/START/touch): 150 frames wide orbiting shot of the approach to the camp, 150 frames low push toward the LZ/camp ending at eye level, then 180 frames (3 s) title card. Top screen has letterbox bars with top caption (operation code + name) and bottom caption (place + date). The end card shows the original title art with the Rhodesian flag and 91st badge, a dark band and top-screen text "BATTLE FOR RHODESIA / C SQUADRON". Bottom screen shows the typed COMMAND // RADIO line during the 3D shots, then the title card panel: large flag, "BATTLE FOR RHODESIA / C SQUADRON", operation code/name/place/date, "MISSION 01 OF 15" and blinking "TOUCH TO DEPLOY".
- **Art screens fixed:** the full-screen RART quads were drawn at +/-0.0945 x +/-0.0708 while the camera frustum at z = -0.1 only shows about +/-0.0594 x +/-0.0445, so title/loading/debrief were cropped and the flag on the title screen was lost. Quads now use the visible bounds, so the full 256x192 art (with the flag) shows on the title, loading and end card. Letterbox bars and captions were also moved inside those bounds.
- **Emulator checks (DeSmuME, shipping ROM):** title screen and OP NEUTRON loading card show the full art with the flag; intro frames show the orbit, low push, captions and title card; tutorial shows the new text; holding L + UP moved forward with a level view and ammo 60 -> 53 (then 51 after release); holding R fired (ammo 45, TARGET DOWN); stylus drag changed the vertical view. Campaign ROM 1,407,600 B, md5 ae0e00129ada00859d31368f3b85b8aa, both copies equal, NRVerify true. Screens 62-69.
- **Not verified:** real RG DS Plus hardware (button mapping, right-stick-as-stylus setting, touch, sound, FPS), a full playthrough, and the other 14 missions (untouched).

## 13. Historical 3D uniforms: C Squadron SAS, ZANLA and ZIPRA (2026-12-28, WP-7.197)

Owner reminder: C Squadron SAS was an all-white squadron; the Mozambique (ZANLA) and Zambian (ZIPRA) fighters must look as historically accurate as possible; do not stray from the agreed details. The title and loading art already showed white Rhodesian troops, but the in-engine 3D soldiers did not match: the two C Squadron sentries at the LZ drew palette 0 with dark African skin, all three enemy palettes shared the same dark face wrap, and there was no bush-hat versus soft-cap difference by type.

### What the 3D soldiers now show (`ds/engine/world3d/source/main.c`)

- **C Squadron SAS (palette 4, `sdl[4]` for friendly sentries):** white/fair skin (`RGB15(30,23,19)`) with the fair face wrap `faceTex`; olive-green jungle fatigues (tunic, trousers and sleeves); khaki/olive floppy bush hat (wide brim and crown); khaki webbing and belt; dark boots; rifle. This matches the period field dress for SAS bush patrols and the white troops in the pre-rendered title and mission art.
- **ZANLA militia, Mozambique (palette 0):** dark African skin with the dark face wrap `faceTexAf` (base `RGB15(14,9,6)`); olive-green cotton tunic and trousers; floppy bush hat; boots.
- **ZANLA gunner, Mozambique (palette 1):** dark African skin; brown-khaki cotton uniform; soft cap with a small peak; dark boots.
- **ZIPRA marksman, Zambia (palette 2):** dark African skin; light khaki cotton uniform; floppy bush hat; boots.
- **ZIPRA commander, Zambia (palette 3):** dark African skin; brown-khaki uniform; soft cap; cross strap over the tunic; boots.
- **Enemy type mapping:** enemy `type` 0..3 picks palettes 0..3; any type above 3 falls back to palette 2. The pre-rendered 2D enemy billboards (olive/khaki cotton, bush hats or caps, AK-pattern and drum-fed guns) are unchanged and still unused in the 3D play view.

### Emulator evidence (DeSmuME, not hardware)

- **Close SAS check (temporary test ROM, spawn beside the LZ sentry, enemies removed):** the sentry at about 3.4 m shows a fair white face, olive-green fatigues, bush hat, webbing, boots and rifle; screens `70_sas_white_olive_sentry_test.png` and `72_sas_white_sentry_zoom.png`.
- **Enemy line-up (temporary test ROM, one of each enemy type at the LZ):** four dark-skinned fighters with the period headgear and uniform colours listed above, in clear contrast to the white SAS sentry; screens `71_zanla_zipra_fighters_test.png` and `73_zanla_zipra_fighters_zoom.png`.
- **Shipping ROM:** the LZ sentry in olive with a pale face is visible from the player start; screen `74_shipping_lz_sentry.png` (captured before the final darkening of the enemy face wrap; the SAS palette did not change).
- **Limits stated plainly:** the 3D soldiers are a low-poly shared mesh; only palette, headgear and face wrap differ. There are no shoulder patches or unit insignia on the 3D figures, all carry the same box rifle, and this is a stylised game, not a uniform reenactment. The historical framing note stands: Rhodesia was an unrecognised white-minority state; this game does not endorse it; Zimbabwe became independent in 1980; casualty claims are disputed.
- **ROM and tests:** campaign ROM 1,407,600 B, md5 `209d8c1289454a8083547bee44645416`, both copies equal, NRVerify true. Tests: rhodesia 43, build_stamp 14, kit 50, world3d 71, tasks 36, knowledge 41. Screens 70-74.
- **Not verified:** real RG DS Plus hardware, a full playthrough, and the other 14 missions (untouched).

## 14. WP-7.206 deep dive on the inspiration ROMs and the visual upgrade pass (2026-12-29)

Owner: "doing a deep dive on the inspiration ROMs I want you to find ways to make battle for Rhodesia look more like a real game."

### Method and sources

- Both inspiration ROMs were loaded again in headless DeSmuME from the owner's Google Drive copies: **C.O.R.E.** (`CREEHG`) and **Call of Duty: Modern Warfare 3 - Defiance** (`B5BE52`). All reference captures stayed in `/tmp`; no reference ROM data and no commercial screenshots are stored in this repository.
- **CoD Defiance:** stored captures re-read for the play field and HUD (snowy valley with pines, rocks, bridge, house, squadmates and distance haze; small top-left chapter card and amber "New Objective" strip on the top screen; bottom screen dark translucent panels, large icon touch buttons, compass strip over a red-grid radar, ammo top-right, very little text, whites/greens/yellow accents).
- **C.O.R.E.:** boot and menu frames captured again (green CRT/metal frame style). The emulator button script did not get past the menu into gameplay this pass, so C.O.R.E. play-field comparison relies on the earlier dive notes in this file, not on new gameplay captures.
- **Our ROM:** captured at the same beats (boot, title, loading, four intro shots, spawn, walking, firing, combat);
  the first pass showed the visual gaps below with exact frames.

### What makes the references read as "a real DS game"

1. **One coherent ground material at natural scale.** Grass and earth tiles are muted, fine-grained and tileable; no single flat rectangle of another colour sits in the field.
2. **Distance atmosphere.** Haze fades the mid ground and hills into the sky colour, the sky is one warm tone with soft clouds, and the far terrain never pops against it.
3. **Restrained UI.** Small chapter/objective cards in a corner, subtitles in a dark band, and a persistent bottom HUD whose panels stay dark and let a few bright accents (selected weapon, active button, objective pips) draw the eye.
4. **Readable, modest combat effects.** Muzzle flashes are small stars at the weapon, tracers are thin short streaks, and a blast is a soft translucent fireball, never a screen-filling slab.
5. **Big clear touch targets** with simple icons; icons read at a glance and the HUD never covers them with messages.
6. **Dressed first view.** The spawn view has foreground framing (vehicles, crates, bushes, rocks) and mid-ground silhouettes (trees, huts, towers) so it looks like a place, not an empty tile plane.

### Gaps found in our ROM before this pass

- **Ground tiles:** the base was a cracked red-orange clay tile repeated everywhere, and the random 25 % grass tiles appeared as isolated flat bright-green rectangles; scatter was sparse (40 tufts + 12 shrubs + 6 rocks out of 256 picks) and was allowed on road slabs.
- **Fog:** the density table was inverted (full fog at 36 m, clear beyond), so there was no real distance haze.
- **Top cards:** the FIELD NOTE / OBJECTIVE cards covered about a quarter of the 3D view at 1.0 scale; small lines were drawn at 0.5 scale from the 2x font atlas and lost glyph strokes ("TAP" read as "TFF", "COMMAND" as "C0MM=ND").
- **Radio and banner overlays:** the COMMAND radio box was drawn on the bottom screen over FIRE / KNIFE / the bottom bar and the HUD slice redraw froze while it was up; the weapon banner was drawn across the compass/radar top.
- **HUD:** the FIRE button icon was a green cartridge that read as a bottle and was similar to the AIM reticle; a stale line of intro text ("OP NEUTRON THE LONG WALK") remained visible between the weapon row and the buttons because the HUD slice flush stopped at row 36 while the next zone started at row 41; panel frames were bright olive and busy.
- **Effects:** a grenade/charge blast was two large opaque qboxes (giant yellow/white slabs in combat captures); the player muzzle flash was a 29 px opaque orange plus floating above the barrel; tracer streaks were wide pale wedges passing the camera; enemy muzzle flashes were oversized.
- **Textures:** `t3.jpg` (earth) was cracked red-orange clay and `t4.jpg` (grass) was flat yellow-olive noise.
- **Mission 1 first view:** the landing zone was almost empty apart from two sentries and a watchtower.

### Changes built

- **Sky, haze and light (`ds/engine/world3d/source/main.c`, `ds/kit/nrrhodesia.js`):** fog is now a forward ramp: shift 7, offset 52, density `fi * 127 / 21` capped at 127 (haze starts at 26 m and thickens toward the hills in 4 m steps); fog colour is the sky colour plus a little warm lift (r+3, g+2, b+4); clouds are flatter and warm-tinted (30,27,23 / 24,22,20); mission 1 sky is a warm late-afternoon tone `rgb(198, 154, 110)`.
- **Ground (`main.c`):** pass 0 is worn earth and pass 1 is grass (independent of the mission ground colour when the art pack has 5+ textures). Tiles are grass by default; earth is worn 4 m either side of the track with a ragged 7 m edge, so no isolated flat tiles appear. Scatter density is up (52 tufts, 18 shrubs, 8 rocks out of 256) and the array/cap grew to 560/520; scatter is kept off the track dirt and off every authored ground slab (any box with y1 > 0.03) as well as buildings and water. Ground palette tints were tuned toward the new textures.
- **Top-screen text and cards (`main.c`):** all top text is drawn at 0.8 scale from the 2x font atlas (the smallest scale that keeps every glyph stroke: 10 texels over 8 px still samples every column) with glyph x snapped to whole pixels, and wrapped at word breaks (`top_wrap`). FIELD NOTE cards are now three compact lines (tag + two instructions: "HOLD + UP TO WALK / TAP TO GO ON", "LOOK: STYLUS / R STICK / FIRE: L / R BUTTON"); OBJECTIVE cards show the tag with progress pips and one or two wrapped lines; card body alpha is 18. Intro letterbox captions wrap to two centred lines instead of shrinking below legibility.
- **Subtitles instead of overlays (`main.c`):** the bottom-screen radio box and the weapon banner over the radar are gone. A new `top_subtitle()` draws a translucent band at the bottom of the 3D view with the speaker prefix in gold and the line in white (wrapped to two lines, e.g. "COMMAND: SUNRAY, MARK THE CAMP AND REPORT."). Radio and banner no longer force full HUD redraws, so the HUD slices keep animating (compass, radar, grenade warning) while a line is up.
- **Bottom HUD (`main.c`):** FIRE icon redrawn as a muzzle-flash starburst (long rays, hot core, diagonal sparks) inside the button ring, distinct from the AIM crosshair; reserve ammo shown as a single number under the ammo pipe; HUD palette toned down (metal 12,14,11; dark metal 7,8,7; panel 3,4,4; grid 2,4,3); HUD slice 1 now repaints and flushes rows 19-41 (and slice 6 repaints to row 192), removing the stale intro text band.
- **Combat effects (`main.c`):** blast qboxes are replaced by a three-layer camera-facing triangle-fan billboard (dark smoke outer, orange mid, yellow-white core) with `POLY_ALPHA` fade over 30 frames; the visual radius is capped (0.42 x blast radius, max 2.2 m) and clamped to 0.55 x camera distance so the fireball never wraps around the camera; the player muzzle flash is a small three-quad star at the barrel tip; tracer streaks are 4x thinner, shorter, clipped to start at least 0.8 m from the camera and their muzzle bloom is halved; enemy muzzle flash radii are 0.15 / 0.065.
- **Ground textures (`source_art/t3.jpg`, `t4.jpg` rebuilt procedurally, then `ds/tools/build_rhodesia_art.py`):** earth is a muted dry soil (base 114,88,62) with seamless cloud noise, pebbles and dry-grass flecks; grass is dry bush grass (base 86,96,54) with layered noise, thousands of short wrapped blades and straw clumps; both tile seamlessly and were checked on a 3x3 sheet.
- **Mission 1 set dressing (`ds/kit/nrrhodesia.js`):** the LZ beside the spawn now has a parked truck, four ammo crates and a sandbag post, plus 27 more bushes, 6 rocks and 8 trees along the track and off-road (props stay under 170 and the spawn path stays clear).

### Seen in headless DeSmuME (256x384 captures, not shipped)

- **Shipping ROM:** title, loading card and intro are unchanged in flow; intro captions now read cleanly ("OP NEUTRON // THE LONG WALK" on one top line; "CHIMOIO, MOZAMBIQUE - MARCH 1979" and "SUNRAY, MARK THE CAMP AND REPORT" wrapped). Play at spawn: warm sky with soft clouds, mixed grass/earth ground with an earth track, dense trees, bushes, rocks and the new LZ staging (truck, crates, sandbags, sentries); compact FIELD NOTE 1/2 and 2/2 cards and the wrapped OBJECTIVE card ("REACH THE OVERLOOK ABOVE / THE CAMP") are readable; the COMMAND subtitle sits in its own band at the bottom of the 3D view; the bottom HUD has no ghost text, a starburst FIRE icon, a clean ammo/reserve readout and no overlay on the controls. Firing works (ammo 60 -> 52) and the muzzle flash is a small star on the barrel. In a 2400-frame combat run advancing to the camp, enemies fire with small muzzle flashes, CONTACT lines wrap cleanly and no giant tracer wedge or blast slab appears. Screens `75_world_new_look_objective.png`, `76_field_note_compact.png`.
- **Temporary test ROM (not shipped):** mission 1 objective replaced by a short-hold charge at the spawn so the blast path runs immediately. The explosion is now a small translucent orange fireball in front of the camera that grows and fades over about 30 game frames instead of yellow slabs; screen `77_fireball_test.png`.
- **Limits:** headless DeSmuME only (not RG DS Plus hardware, handheld or sound); C.O.R.E. gameplay was not re-captured this pass; the enemy grenade explosion was not caught in the shipping-ROM combat run, so the blast visual is verified through the test ROM charge, which calls the same `rhod_blast` and billboard code.

## 15. WP-7.207: visual depth pass, ranked items 1-5

The owner asked for the top five next visual improvements after WP-7.206, in ranked order: (1) foliage as pre-rendered cut-out sprites, (2) better soldiers (2D sprite frames at range and improved near model), (3) real building detail and mission-1 landmarks, (4) scene lighting and depth, (5) near-ground detail. All five were built in the world3d engine (`ds/engine/world3d/source/main.c`), a new original art generator (`ds/tools/build_rhodesia_foliage.py` -> `foliage_art.h`, `source_art/fol_tree.png`, `fol_bush.png`) and mission 1 in `ds/kit/nrrhodesia.js`.

- **1 Foliage cut-outs:** original 64x128 acacia and 64x64 thorn-bush sprites drawn with supersampled flat palette shading and keyed to a clear palette index 0; uploaded as 16-colour PT textures (`make_pt4_idx`). Acacia trees draw as three crossed cut-out quads, bushes as two, so they have volume from every angle and no longer read as dark blobs; the old tree/bush display lists are kept for memory only and no longer called. Collision boxes are unchanged.
- **2 Soldiers:** enemy fighters beyond 13 m now use the existing pre-rendered 64x128 RSPR billboards (one per enemy type, camera-facing, hit tint, walk bob) instead of the 3-sided far lathe; mid range keeps the 6-side lit mesh and close range the 8-side lathe with face wrap, bush hat, soft cap, webbing and pack. Fallen fighters still use the lit model on the ground. The old scatter/2D `person()` path is unchanged for non-Rhodesia modes.
- **3 Buildings and landmarks:** the round hut gains a timber door frame, threshold step, two shuttered windows with sills and lintels, a roof finial and eave poles; the tent gains six guy ropes, pegs and a rolled canvas door flap; the watchtower gains a full ladder and a searchlight box. Four new landmark prop types were added to the RPRP type byte (7 flagpole, 8 radio mast, 9 camp gate arch, 10 fuel drums; `mdl_dl` widened to 24 slots, kit `PT` and packing updated): mission 1 now has a timber gate arch with painted sign board, corrugated hood and hanging lantern over the track, a flagpole with a live waving green/white flag just inside the gate, a 9 m lattice radio mast with dipole and red beacon behind the store hut, and two fuel-drum dumps by the store and the truck.
- **4 Lighting and depth:** key light now comes from a lower, warmer side angle with a cooler dimmer fill, emission lowered and lathe ambient cut from 0.4 to about 0.29 for stronger form; box face lighting table widened (top 32, lit side 31/30, shadow side 19/22, underside 11). Contact shadows are drawn under every prop (trees, bushes, huts, tents, rocks, towers, trucks, arch, flagpole, mast, drums) and translucent worn-dirt aprons under buildings, towers, tents, the arch, mast, truck and drums. A subtle dark screen-edge vignette sits under the top cards; the red hurt edge frame is stronger and a slow red edge pulse appears below 2/3 health, alongside the existing shooter-direction tick.
- **5 Near-ground detail:** twin tire ruts (0.26 m wide, 0.56 m either side of the track centre) are drawn on authored road slabs along the patrol track; scatter adds a taller dry grass clump with golden seed heads (type 3) and five-blade tufts with sunlit tips, about 35 % of 3 m cells up to 620 items; worn dirt aprons around props add grounded near-field colour.

### Seen in headless DeSmuME (256x384 captures; `/tmp/y9`, `/tmp/z9`, `/tmp/f9`, test ROMs not shipped)

- Shipping ROM at spawn and walking up the track: cut-out acacia canopies and thorn bushes give real foliage silhouettes; gate arch, sign, flagpole with green/white flag, watchtowers, LZ crates and parked truck are visible; enemies at range read as full riflemen; ground and props stay grounded with shadows and dirt aprons; ruts show on the road slab.
- Temporary spawn ROMs inside the camp and on the approach (not shipped): round huts show door frame, windows, finial, eave poles; arch posts and sign board read up close; mid-range LOD1 fighter and far sprite fighters both display with threat diamonds.
- **Limits:** headless DeSmuME only; flag/pole cloth is a live 12-quad loop and was seen waving only in stills; the radio mast and fuel drums were placed and visible in the gate/approach views but not captured in a dedicated close-up; wind-blown sprite orientation of the 2D enemy billboards always faces the camera (no 8-direction frames).

## 16. WP-7.208: visual polish pass 2, ranked items 6-9

The owner asked for items 6-9 of the ranked visual list: (6) weapon viewmodel upgrade, (7) more motion in the world, (8) HUD and feedback polish, (9) mission-specific set dressing for missions 2-15. All four were built in the world3d engine (`ds/engine/world3d/source/main.c`), the art generators (`ds/tools/build_rhodesia_art.py`, `ds/tools/build_rhodesia_foliage.py`) and the kit (`ds/kit/nrrhodesia.js`).

### 6 Weapon viewmodel upgrade

- The four 128x128 weapon viewmodels already carried hands and olive sleeves from WP-7.207; this pass adds a **second reload frame** per weapon (`ART.reload[0..3]`, 128x128 4bpp PT, colour 0 clear): the keyed weapon art is rotated down-left and shifted down while a fresh magazine and gloved support hand with an olive sleeve are drawn over the magazine well. RSPR now holds 12 sprites (4 enemy sprites + 4 weapons + 4 reload frames); the engine `rSprT` array grew from 8 to 16, `rSprN` cap to 16, and the upload loop loads all 12.
- `draw_gun` swaps to `rSprT[8 + wi]` during the middle of a reload (progress 14-90 %) and the reload dip was reduced to 0.018 so the frame stays on screen.
- **Knife swing frame:** `build_rhodesia_foliage.py` now also emits an original 64x64 combat-knife cut-out (`fol_knife_px/pal`, `source_art/fol_knife.png`, `FOL_KNIFE_W/H`), drawn as a gloved hand with an olive sleeve gripping a steel blade. `draw_gun` hands off to `draw_knife_swing` while `rhod_melee > 0`: the knife cut-out sweeps across the view on a rotating quad with a five-quad pale slash arc, instead of swinging the rifle.
- The warm world light flash on firing was already in place (`rhod_flash = 5` in `fire()`, drawn as a warm full-view overlay); it stays.

### 7 More motion in the world

- **Campfire prop (type 11):** `mdl_dl[20]` holds a stone ring of seven rocks, three crossed logs, an ash bed and embers; `PT.fire = 11` helper `fire(a,x,z)` adds a small 1 m collider. In the prop loop each campfire draws flickering crossed orange and yellow flame quads, six rising smoke puffs that drift, grow and fade, and a warm ground glow. RPRP packing accepts types 0-11. The model pool was raised from 52,000 to 60,000 words because the 21st model overflowed it and starved the later vehicle/rail lists (trains in Op Shovel were the first visible failure).
- **Drifting dust motes and birds:** 22 small warm translucent quads drift around the player in sin/cos paths; six dark birds circle at 14-24.5 m radius, 10.5-13.8 m up, with flapping two-triangle wings, around the camp area. Both are drawn unlit after the props.
- **Moving river water:** water boxes (texture index 5) are skipped in the static cell display lists and drawn live each frame by `draw_water` with a scrolling UV (`frames * 5`); all five faces are drawn with the roof/cut texture bound.
- The existing waving flag cloth (four segments, three bands) remains the other moving landmark.

### 8 HUD and feedback polish

- **Radar blips:** each enemy blip now draws a heading tick in its facing direction (computed from `en[i].yaw`) that turns as the soldier turns, and a pulsing ring around the blip when the soldier faces the player within 28 m.
- **Hit and kill confirm:** the crosshair block adds diagonal red X ticks on any hit (`hitm`), and a larger gold X with a white inner core on a kill (`rhod_killm = 16` set in `hurt_enemy` when HP reaches 0, decremented alongside `hitm`).
- **Pause and debrief cards:** new `hud_card` helper draws the top-card smoked-glass style (dark body, accent outer frame, inner metal frame, 3 px accent bar, top highlight, stepped cut corner). The pause menu (`hud_card(22,28,212,150,bgrn)`, gold PAUSED title) and the win/dead debrief (`hud_card(2,2,252,188, win?bgrn:red)` with accent header band and gold marker) use it.

### 9 Mission landmarks and set dressing

- Every shared `opCamp` mission gets the universal landmark set: gate arch at (0, -8.75), HQ flagpole (-7.6, -34.5), radio mast (7.2, -40.6), fuel-drum dumps (10.5, -31.5) and (-9.5, -25.5), and a yard cook fire (4.0, -17.5). Per-mission extras: Aztec bank drums/fire; Bumper fuel-dump drums/fire; Cauldron two village fires; Eland convoy drums/fire; Griffin bridgehead drums/flag/fire; Heavy ammo-dump drums/fire; Quartz mine drums/flag/fire; Snoop campfire site with three fires, flagpole and drums; Uric cache drums/fire; Winter road-block drums and bridge fire.
- Missions 1-5: Neutron gets the yard fire; Shovel adds gate arch, flagpole, mast, two drum dumps and two fires; Dingo adds gate arch, flagpole, mast, drums and two fires; Gatling adds entrance arch, flagpole, mast, mortar-pit and ammo-dump drums and two fires; Dice adds outpost flagpole, mast, drums and two fires.
- The studio palette gains Flagpole, Radio mast, Camp gate arch, Fuel drums and Campfire entries so the props can be placed without code.

### Seen in headless DeSmuME (256x384 captures; `/tmp/fin`, `/tmp/w208`, `/tmp/h208`, `/tmp/win208`, test ROMs not shipped)

- Camp spawn test: campfire ring, logs, orange flame and smoke visible in the yard; knife swing frame shows the steel blade, grip and sleeve clearly at mid swing; mid-reload frame shows the dipped weapon with the magazine hand; pause card, pause header and cut corner render cleanly.
- Shovel test (shipped mission data in slot 0, temporary spawn): river water shows scrolling wave texture between captures; intro cutscene renders trains without crash after the MDL pool fix.
- Win test (objectives moved to spawn, temporary test data): debrief renders as the green card with header band, gold marker and cut corner.
- **Limits:** headless DeSmuME only; dust motes and birds are subtle at 256x192 and were not captured in a tight close-up; all 15 missions were validated in the kit but only a subset was rendered in the emulator; reload and knife frames were captured from stills, not motion video; the data window is at 1,048,416 of 1,048,576 bytes (160 bytes spare), so further shipped-data additions need a trim first.

## 17. WP-7.209: traditional Rhodesian-style audio, soldier motion, live animated title (2026-12-29)

### 1 Music and ambience (`tools/build_rhodesia_audio.py`, `rhodesia_audio.h`, `main.c`)

- All music is original and in a traditional Rhodesian idiom: D major pentatonic (D E F# A B), mbira lead and ostinato parts with a short bright pluck, ngoma drum with the 3-3-2 cross-rhythm, hosho shaker on the off-beats. No recordings or copyrighted tunes.
- Sample pack generated as 8-bit mono at about 15-22 kHz (61,096 bytes, 41 samples: mbira notes, ngoma high/low, hosho, wind loop, rifle shot, enemy shot, knife, reload stages, hit, kill, radio blip, chime, deaths, win arpeggio) and compiled into the ARM9 binary as `rhodesia_audio.h`, so the 1 MB data window keeps its 160 spare bytes.
- Engine sequencer: two note tables (song 0 "Bush Dawn" for title/menus, 16th = 9 frames; song 1 "Bush Patrol" for missions, 16th = 12 frames) stepped every frame on sample channels 0-3; looping wind ambience on channel 4 keyed by state (stronger in missions, quiet on menus); one-shot effects on channels 5 (player rifle/boom), 6 (enemy shot) and 7 (UI, radio, knife, reload, hits, deaths); win sting plays the mbira arpeggio when the debrief opens.

### 2 Soldier motion and poses (`main.c`)

- Each soldier type gets its own arm/weapon geometry list (`SMP_ARM`): shoulders are the pivot, `rotateX(-armA)` swings the arms and their gun (AK for ZANLA riflemen, drum gun for gunners, long scoped rifle for ZIPRA marksmen, SMG for commanders, R1/SLR for SAS troopers), and the muzzle flash is placed at the raised rifle muzzle.
- `En.aim` eases 0..1: unalerted fighters carry the rifle low across the body (hip carry), alerted fighters with line of sight raise it to the shoulder and fire from the aim pose with a small recoil kick per shot; walking adds an arm swing, sentries sway, the horse trooper keeps an arm raised, and dead soldiers fall over in 18 frames (`En.dt`).

### 3 Animated title and menus (`main.c`)

- Title top screen: live 3D orbit camera around the mission-0 objective (gate arch, flagpole with waving flag, trees, sky, clouds) drawn through the normal world path instead of the static poster; `per` = 4 for ST_TITLE and ST_WIN.
- Title bottom screen: pulsing selected plate frame, moving sweep bar under the header, waving flag icon, pulsing DEPLOY button with moving chevrons, blinking archive arrows; DEPLOY fades out to black before the loading card (which fades in).
- Cards: loading, title art and debrief art screens drift (slow pan/zoom in the 224x168 window); pause menu rows pulse with the frame counter; the debrief card draws an animated medal (`hud_medal`) that drops in and settles beside the mission stats.
- Also fixed: the art screens sampled white because texture VRAM (banks A+B = 256 KB) was full; banks D (texture) and G (palette) are now mapped too.

### Seen in headless DeSmuME (256x384 captures; `/tmp/s1`, `/tmp/p1`, `/tmp/p2`, `/tmp/w6`, test ROM not shipped)

- Shipping ROM: live 3D title orbiting with animated plates/flag/DEPLOY chevrons; fade to black on DEPLOY; loading card with mission art fading in and drifting between captures; intro card; play from the landing zone with the camp gate; pause card with pulsing RESUME plate; debrief with mission art on top and the animated medal on the card.
- Test ROM (spawn 3.4 m from a mission-0 rifleman): hip-carry idle pose, arms easing up to the shoulder aim pose when alerted, muzzle flash at the raised muzzle when firing (and the enemy falls after a kill).
- **NOT VERIFIED:** sound output (headless DeSmuME is silent; music, ambience and effects can only be confirmed on hardware), motion on real handheld, and the full 15-mission campaign on hardware.

## 18. WP-7.210: playable controls and fair enemy fire (owner video feedback)

Owner clip feedback on the WP-7.209 build: "pretty much unplayable, I can't look to the side, I can't look behind me, I can only move forward... the enemy start shooting me before they even show up on my screen and then by the time I can see them I'm already dead".

- **Why it happened.** The D-pad sides option defaulted to STRAFE and look input existed only on the bottom touch screen, so on the handheld the player had no button to turn the camera; the player could walk forward and strafe but never face the camp. Enemies also used a 16 m detection radius in every direction, shared alerts inside 26 m and opened bursts at range + 8 m (24 m for militia, 26 m for gunners, 42 m for marksmen) without asking whether the shooter was on screen. The 48-degree perspective is about 61 degrees wide and its far plane is 22 m, so enemies behind the player or far off to the side could shoot while invisible; grenades could be thrown from 28 m away by an enemy the player could not see.
- **Controls fix.** Defaults are now FIRE A, AIM B, RELOAD X, USE Y, WEAPON L, KNIFE R; D-pad up/down walks and left/right turns the view (turn default, eased at 0.050 rad/frame, about 170 degrees a second). L and R no longer auto-fire. The mission-1 field notes, pause hints, vehicle hints and plant/mark hints show the bound button names. `.remap` saves carry a 0x52 marker; older files (saved with STRAFE) are ignored so the new layout applies to existing players too. `nrrhodesia.js` `KEYS_DEFAULT` and its validator fallback now return [0,1,2,3,4,5].
- **Fair fire fix.** New `rhod_onscreen()`: enemy must be in front of the player within about the screen's horizontal half-angle plus a small margin and within 18.5 m (inside the 22 m far plane). `En.vis`/`En.vist` record on-screen state and visible frames in the 4-frame heavy pass. An enemy opens or continues a burst only when `vis`, `aim` > 0.85 (rifle at the shoulder) and `vist` >= 28 (about 0.5 s on screen); grenade throws require the thrower to be visible (`vis && vist >= 28`); squad mates woken by a shout or by a hit get the same 50-86 frame reaction delay as a fresh sighting.
- **Seen in headless DeSmuME (shipping ROM):** holding D-pad RIGHT for 70 frames turns about 90 degrees (compass N to NE/E, field note 2/2); turning to face the trees and standing still for 1800 frames keeps HP at 100 (enemies off screen never fire); facing the camp, sentries at the gate are visible, fire and land a grenade, HP falls 100 -> 90 -> 85; pause CONTROLS shows the new layout; A fires (ammo 60 -> 59). Screens 98-100.
- **NOT VERIFIED:** real RG DS Plus run (checked in headless DeSmuME only), sound, and the full 15-mission run.

## 19. WP-7.211: action intro - the Rhodesian army hits the camp (owner feedback)

Owner: "the intro cutscene should be a little more action-packed just an overview of a base or a jungle is not very exciting this should be the Rhodesian army kicking ass on the battlefield".

- **What the old insert showed:** four quiet shots - a high vista over the bush toward the objective, a low sweep along the south wall, a close-up of two standing sentries, then a push in behind the player. Nothing moved except the camera.
- **What it shows now (same 560 frames, same skip, still visual only):**
  1. **Air strike (0-150).** Two jets (boxes for fuselage, nose, wings, tail, canopy and exhaust glow) pass low ahead of the camera with thin trail streaks, head for the camp and ripple-fire rockets (bright streak, then blast six frames later) into the gate, yard, store-hut area, watchtower, huts and the outside sentries. Each blast is a growing three-layer camera-facing fireball with a rising two-tone smoke column (46 frames) and sets the existing warm screen flash for 4 frames. Shot-1 camera pitch is raised (-0.26 + 0.05) so the sky and the jets stay below the letterbox bar.
  2. **Assault (150-300).** Five SAS troopers drawn with the lit palette-4 lathe model advance from the bush toward the camp, legs swinging and rifles shouldered, firing 8-frame bursts (muzzle-flash billboards, gold tracer streaks to points in the camp). The four camp guards nearest the yard raise their real 3D models (`En.aim`), flash their own muzzles (`En.burst`) and send red-gold streaks back at the troopers; two blasts hit the gate and a watchtower.
  3. **Gate (300-440).** The two sentries nearest the track look-out point fire toward the camera, are hit at frames 344 and 352 (white `En.hurt` flash), fall (`alive = 0`, `dt = 16` uses the existing fallen-body model) and a friendly burst from the bush is traced onto them; blasts at 372 and 384 blow the gate and the yard.
  4. **Move out (440-560).** Three more troopers advance ahead of the player firing; the jet returns for a low pass across the camp (visible above the gate) with two more blasts and three enemy tracer streaks snap past the camera; the view settles into the player's eye line as before.
- **Text and sound:** reel headers REEL 1 // AIR STRIKE, REEL 2 // THE ASSAULT, REEL 3 // THE GATE, REEL 4 // MOVE OUT; letterbox/touch captions "AIR STRIKE INBOUND // GUNS ON THE CAMP", "C SQUADRON STORMS THE CAMP. GUNS AND GRENADES.", "SENTRIES DOWN. THE GATE IS OPEN.", "MOVE OUT." `rhod_intro_step` plays the boom sample on every blast start and rifle/enemy-shot cracks during the bursts.
- **Bookkeeping:** the intro schedule lives in a small table (`rhod_fxb[]`, `rhod_fg2[]`, `rhod_fg4[]` near `rhod_intro_begin`); `rhod_intro_fx` and helpers sit before the soldier-mesh section of `main.c`. The hot path uses fixed 8- and 16-step trig tables instead of libm calls. Enemy bursts, hits, falls and the flash are reset when the intro ends, so play is unchanged. The world cull is centred on the intro camera (46/42 m cells, 64 m ground chunks; biased toward the camp in shots 1 and 4) so the whole camp renders for the cut shots; play keeps the old player-centred cull.
- **Measured pacing note:** in the headless harness the intro advances about 0.35 game frames per emulator cycle, the same as before this change (the insert was already the slowest state in the emulator); no FPS claim is made for hardware.
- **Seen in headless DeSmuME (shipping ROM, 256x384 captures):** dark jets crossing the sky with trails, fireballs and smoke columns across the camp, two fireballs on the camp, SAS troopers firing with tracers and guards returning fire, both sentries falling and the gate blast, the return pass above the gate in shot 4, and clean play with FIELD NOTE 1/2 and the radio line after the cut. Screens 101-105.
- **NOT VERIFIED:** real RG DS Plus hardware (frame rate, look, feel), sound by ear, and the other 14 missions' camp layouts (all use the same hard-coded shot-1 coordinates as before; only mission 1 was captured).

## 20. WP-7.212: Rhodesian-era music replaces the Shona/Ndebele-style tunes (owner correction)

Owner: "when I say traditional Rhodesian music I mean music listened to by the Rhodesian people, not the Zimbabwe people that live there today". The WP-7.209 music (mbira, ngoma, hosho in D major pentatonic) was modern Zimbabwean/Shona-Ndebele style and is replaced. No recordings or existing tunes are used; every sample and note is still generated in `ds/tools/build_rhodesia_audio.py` and `main.c`.

- **Samples (`rhodesia_audio.h`, 82,708 bytes total; music samples 33,852 bytes):** `cornet` (brass harmonic stack, formant at 1.2-2.5 kHz, light vibrato, f0 523.25 Hz), `lowbrass` (tenor horn / trombone / tuba, warm stack, played slower for low notes), `snare` (186/331 Hz skin tones plus high-passed wire buzz), `bassdrum` (52-96 Hz pitch-drop thump with beater noise), `pipe` (bagpipe chanter, 12 reedy harmonics, two detuned reeds) and `drone` (seamless looping A2+octave bass drone, 1.2 s, crossfaded). mbira/drum/hosho are removed.
- **Song 0 "C Squadron on the March" (title, loading, archive, menus):** brass-band quick march, B-flat major, 2/4, 16th = 8 frames (about 112 bpm), 16 bars = 128 steps, 16.9 s loop. Cornet melody (Bb4-A5 range), tenor horn off-beat oom-pah, tuba root-fifth bass, snare accents with 16th drags in bars 8 and 16, bass drum on both beats. Five voices on channels 0, 1, 2, 3, 8.
- **Song 1 "Green Line Patrol" (intro, missions):** pipe-band retreat air, A mixolydian, 3/4, 16th = 12 frames, 16 bars = 192 steps, 38 s loop. Chanter melody in the A4-A5 range (top note A5), constant A drone (looping channel 1), snare eighths with full 16th rolls at bars 4, 8, 12, 16, one bass drum beat per bar. Quiet (mix peak 0.59) so the action intro and gunfire stay on top. The intro now plays pipes over the jets, troopers and blasts.
- **Win fanfare:** cornet G4-C5-E5-G5 at 12-frame spacing with low brass G chord, snare roll every 3 frames and bass drum at start and end; player death is a bass drum thud.
- **Engine change:** `RhVoice`/`RhSong` voice table, `mus_trigger` per instrument, `mus_stop_ch` stops channels 0-3 and 8-11, `mus_set` starts looping drones; music is unchanged in pacing (status-driven by `rhod_audio_step`).
- **Checks:** autocorrelation pitch of cornet, low brass, chanter = 525 Hz and drone = 110 Hz; every tune table sums to its bar total (128/192 steps); an offline software mix of the two songs (same 60 fps sequencer logic, 11025 Hz) peaks at 0.902 and 0.589 of full scale, RMS 0.257 and 0.102, no clipping; headless DeSmuME boots the ROM to the NOTAREAL logo (frame 30), the title (frame 120, march playing) and the action intro (frame 520, pipe tune playing) without a hang.
- **NOT VERIFIED:** how the music sounds by ear (the headless emulator has no audio), real RG DS Plus hardware, and the win fanfare/death sound in play (not captured).

## 21. WP-7.213: deep-dive fix list implementation (2026-12-30)

Owner: "implement all these" (the whole ranked list from the WP-7.212 deep-dive review).

- **P0 presentation:** title logo card; top-screen play cards rebuilt (field-note band with auto-fit, slim objective strip, subtitle card); pause card moved onto the clean screen with centred hints; loading brief word-wrapped and the RART picture fixed; intro captions wrapped to two lines with bars sized to match; HUD plates, key badges, HP colours, ammo tint, state row, radar squad blips and stealth hiding, checkpoint toast.
- **P1 gameplay:** ten authored missions replace `opCamp`; objective target flags with radius fallback and editor Target select; marksman 20 m; stealth crouch on SELECT; two SAS squadmates; checkpoints with restore/restart/missions on death; ghost bonus.
- **P2 polish:** dynamic intro anchors from spawn/objective/enemies; ADS viewmodel; slimmer head and face wrap detail.
- **RART compression:** LZSS with 4 KB window. The first u16 length format broke on compressed entries over 32,767 bytes (bit 15 collided with the flag) and showed noise; entries now carry a u32 length with bit 31 = compressed. Block 965,760 B (was 1,048,416 B).
- **Seen in headless DeSmuME:** title logo, loading art, intro captions and action, play HUD, pause card, ADS and crouch states (mission 1 only; a fresh profile unlocks one mission).
- **NOT VERIFIED:** sound by ear, real hardware, missions 2-15 in the emulator, checkpoint restore/ghost/squad fire/death screen live.

## 22. WP-7.214: war art pass from the Call of Duty: World at War DS reference (2026-12-30)

Owner: "maybe this link can help you better develop this game to make it look more like a real warfare game - https://github.com/ElJaviLuki/COD_WAW_DS".

- **What the reference is:** a reverse-engineering asset dump of Call of Duty: World at War DS (models/*.nsbmd, animations/*.nsbca/nsbta/nsbma, NitroCHR textures/screens, 44 level folders with NSBMD terrain, CVHM collision and scripts, sounds/Sound_All.sdat, ftc/rom.nds plus ARM binaries). It contains no engine source and README says it is for educational analysis. Activision owns the art, sound and code, so nothing from it is used in this game.
- **What was measured:** the dump ROM (ftc/rom.nds) boots in headless DeSmuME and was cycled through the menu, campaign choice, briefing and training. Reference briefing pages show a sepia photo on the 3D screen and, below, an olive metal console with a dark map panel and condensed white text. In play the lower touch screen is an olive-drab metal plate: lighter bevel edges, dark seams, round recessed buttons with icons, a round compass with a tick ring, small stencil labels; the 3D screen is full-bleed with a warm, low-sun, high-contrast palette. Title/menus are weathered dark panels with stencil headings and rivets.
- **What was taken (technique only):** the field-console language for the lower screen and the golden-hour palette for the 3D view.
- **Engine changes (`ds/engine/world3d/source/main.c`):** `console_bg` paints the olive console base as banded brushed grain plus hash-placed wear flecks from absolute (x, y), so sliced and full HUD redraws give identical pixels; `hscrew` draws 3 px rivets; `hud_back` and `hud_band` now use the console base (title, loading, pause, archive, briefing and play all share it). Play HUD palette moved from black/green glass to olive metal: khaki plate rims (`metal` 20,19,11), raised key caps (`dmetal` 15,16,10) with bevels, brass gold (31,23,8), bone white (31,30,25), muted red, kiwi green lit. FIRE/KNIFE/AIM/RELOAD are raised keys with corner rivets; HP and AMMO plates are beveled gauges with tick marks beside the tubes; the radar got a metal bezel, glass radius 31, a 15-degree tick ring (long cardinal marks, gold north marker) and the state row moved to y 133; the airstrike bar is a recessed plate; KILLS/SCR text uses the bone grey. Title mission select: olive plates, dark locked plates, lighter metal header band, selected plate still lime-framed.
- **Sky and terrain:** the sky band gradient keeps the mission sky colour at the horizon and cools the zenith (violet on warm skies, deep blue on day skies) instead of turning the OP NEUTRON khaki sky teal. Warm skies get pink cloud lumps and a four-pass gold sun halo; day skies keep the two-pass pale ring. Sun light (31,25,17) and fill (6,6,10). Ground tiles (24,20,13 / 21,22,13 / 25,21,15), ridge hills (29,26,18 to 16,17,14), far mountains (23,18,22 to 15,12,17) and acacia/bush tint (26,25,19 / 27,26,20) retinted for golden hour; fog still follows the sky colour.
- **Checked:** engine rebuilt with BlocksDS; ROM 1,587,824 B, md5 `945fa832d5fd92543ba1f49aaaa88e6b`, data block 965,760 B, NRVerify ok; tests pass; headless DeSmuME shows the new title, loading, intro, play and pause screens (screens 114-119).
- **NOT VERIFIED:** sound by ear, real RG DS Plus hardware, missions 2-15 rendered in the emulator (day-light missions not viewed with the new sky), and the reference ROM was only played to the training room (its later campaign missions were not reached).
