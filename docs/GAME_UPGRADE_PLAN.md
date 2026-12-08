# Game upgrade plan: make nine games feel like studio releases (2026-12-08)

Owner: Steve (NOTAREAL Game Studio). Written for **Claude and Freebuff** to work in parallel. Task claims live in
`docs/plan/tasks.json` (Phase 7, ids `WP-7.x`); the protocol is `docs/COORDINATION.md`. This plan sits beside the
per-game polish plans in `ds/docs/plans/01..11` (which hold each game's full history and every owner request) and the
polish standard in `ds/docs/plans/00_INDEX_AND_POLISH_STANDARD.md`. Where they disagree with this file on *what the
owner asked for*, the per-game plan wins; this file adds the next layer: **graphics, gameplay and code upgrades**, and
the **video-ready** goal.

## 1. Why this plan exists

The owner will record gameplay videos of these games for his YouTube channel. The videos tell viewers about the GitHub
repo, so anyone can download the Dev Kit and make their own games. The games are the advertisement. A viewer decides in
the first 20 seconds whether it looks like "a real game from a studio" or "a tech demo". So the target is not "bug free"
but **shipped-feeling**: a first minute that looks designed, a loop that feels good, no placeholder anywhere, and a
repo front door that works for someone who has never seen it.

Every game below is therefore upgraded on three fronts and then signed off as **video-ready** (section 5).

## 2. The nine games and where each stands

Status is from the per-game plans and `ds/docs/ROM_STATUS.md` (2026-12-07/08). Nothing here has been verified on the
owner's RG DS Plus by anyone but him; every claim below is emulator or headless-bot evidence unless stated.

| Game (never rename) | Console | Engine | Today, in one line |
|---|---|---|---|
| Somari Maker | DS | `engine/maker2d` | Editor + export + run/test work end to end in an emulator; art is placeholder-level, 1 style, small item set, no campaign |
| Tony Soprano Pro Skater - Glorified Crew | DS + N64 | `engine/skate3d`, `engine/skate64` | Complete loop with Tony Hawk rules; N64 lags DS (no revert/wallride/skater select/career), blocky skater, DS saves off |
| ICW (International Champions Wrestling: Indie Promotion) | DS | `engine/wrestling` | Matches and roster work; faces low detail, hints on screen, no career/story, fixed move set. Game files live in the owner's separate private repo; this repo holds only the engine and notes |
| Super Moonlight Holler | GB (SNES original) | `engine/gb_moonlight` | GB build exists with farm, pigs, windmill; no sound; the SNES source is not available to us |
| Moonlight Holler DS | DS | `engine/moonlight3d` | 3D farm, touch menus, 3 crops, shop, pets; far from one-for-one with the original |
| Cosmos Keeper | DS | `engine/godsim` | Stage I cell game plays; stages II-V thin or unknown; one save across stages not proven |
| Get Away Drivers | N64 | `engine/cruise64` | 8 races, shop, EEPROM save; boxy cars, sparse roadside, missing arcade-racer presentation, RDP-on-handheld question open |
| Convenience Store 64 | N64 | `engine/store64` | Story + EEPROM save; 9-12 fps in emulator, blocky interiors, minigame cabinets absent |
| Bmac Goes to War | N64 | `engine/bmac64` | Rebuilt ROM never run in an emulator or on hardware; too easy; thin sound; "cobbled together" feel |

## 3. Shared work first (it lifts all nine games at once)

These come before or alongside the per-game work because a single fix helps every title.

- **WP-7.1 Front end kit.** One shared boot to title to menu to options to controls page to credits flow, in each
  console's HAL. NOTAREAL logo first (existing rule), then the owner's opening screen, then title with his art and the
  footer he chose (`NOTAREAL GAME STUDIO 2026`). Controls live on a pause/menu tab, never on the play screen. Credits
  end on a **"Made with the NOTAREAL Game Studio Dev Kit - github.com/notarealgamestudio/Notareal-Game-Studio-Developer-Kit"**
  card (text is data, so the owner can change it).
- **WP-7.2 Game-feel library.** Hit-stop, screen shake, camera damping and look-ahead, squash-and-stretch on landings,
  particles (dust, sparks, splash), screen transitions (wipes/fades), impact flashes. Data-driven strengths so the owner
  can tune them. Cheap enough for the DS and for the CPU-only N64 path (no RSP/RDP unless proven, see the index plan).
- **WP-7.3 Audio pass.** Music in every scene, effects mixed under music, no stuck voices, a documented mixer budget per
  console. The owner makes his own audio; the pipeline must accept his files (WAV/MIDI to console format). Say "not heard
  by ear" until he confirms.
- **WP-7.4 Readable font and HUD kit.** One readable font per console (the owner dislikes thick blocky letters), one HUD
  layout vocabulary (health, timer, score, objective, prompt), consistent safe margins on 256x192 and 320x240.
- **WP-7.5 Save and continue standard.** EEPROM on N64, SD `.sav` on DS (DraStic), one tiny API, versioned records, erase
  save, and a "Continue" on every title. DS skate saves are off today because `fatInitDefault()` froze input; this WP owns
  that fix or documents why it cannot be fixed.
- **WP-7.6 Playthrough bots and golden screenshots.** For each game a scripted bot that plays the first five minutes and
  saves screenshots; a regression test compares them to approved "golden" frames with a tolerance. This is how a change to
  shared code is proven not to break a game, and it produces the capture material for videos.
- **WP-7.7 Video capture mode.** A build flag that strips debug text, runs a 60-second attract loop, and a "clip mode"
  that hides prompts. Pairs with the in-kit clip recorder. Nothing here changes the shipped game.
- **WP-7.8 Repo front door.** The README a YouTube visitor lands on: what this is, a 10-minute "make your first game"
  path, where to download the studio, one page per game with screenshots and what you can edit in it. Honest about what is
  and is not hardware-tested.

## 4. Per-game upgrade plans

Each game has three work packages: **G** graphics, **P** gameplay, **C** code and kit. All three must keep the per-game
acceptance in its `ds/docs/plans/0x` file. "Edit it in the kit" is part of done: every number, text and picture the
player sees is data the studio edits and exports (polish standard item 9).

### 4.1 Somari Maker (DS, `engine/maker2d`; plan `ds/docs/plans/11_SOMARI_MAKER.md`)
Inspirations (owner): Mario Maker (build, play, share) **plus** Somari, the 1994 unlicensed NES port of Sonic with Mario
as the hero: speed, momentum, slopes, loops, springs, rings. The second hero is inspired by Sonichu; the owner wants to
borrow as much as possible **while keeping a unique look** (tool: `inspiration_check`, `kit/nrinspire.js`). He supplies the
Somari and second-hero art himself; Joy never invents or renames a character.
- **G (WP-7.10):** replace placeholder tiles and sprites with a pre-drawn pack for four world looks plus the four game
  styles; animated hero (run, skid, jump, spin, hurt); background parallax per world; level-clear and title animation;
  the shared readable font (lettering is item A of plan 11).
- **P (WP-7.11):** a **speed-platforming mode**: momentum, slopes, springs, rings and loops alongside Mario-style physics;
  the built-in campaign (about 40 levels) that unlocks items and bosses; random 100-lives challenge; four-slot unlock of the
  second hero; sub-areas through pipes; the logic blocks (WP-3.x) wired to more triggers/actions. Keep the 8 save slots.
- **C (WP-7.12):** break `main.c` into level, hero, enemy, editor and menu modules; every constant into the NRGDATA1
  sections (tile/object tables, physics per style); export record lists exactly what a level used; bot (`tools/makerbot`)
  plays every campaign level.

### 4.2 Tony Soprano Pro Skater - Glorified Crew (DS + N64; plan `01_*`)
Owner intent: a Tony Hawk clone for a Sopranos meme that **looks like a real game** in a social video; Tony Hawk (DS)
rules for ramps, grinds, tricks; MIDIs (Sopranos intro, Goldfinger menu, Dre and Primus in levels); intro storyboard
(pool-rim grind with ducks, Bada Bing door crash and kickflip, Satriale's title with Tony eating a sandwich); footer
`NOTAREAL GAME STUDIO 2026`; his logo art on the title. Never rename, never add "fan parody" footer text.
- **G (WP-7.13):** a proper skater model and animation set on N64 (it is blocky today); trick animation blending; board
  and grab variants; level dressing and lighting for levels 2-4 (unverified in-game); intro storyboard as a real cutscene
  with camera work; trick-name pop-ups and combo meter styled like the reference; vert camera that never sits in walls.
- **P (WP-7.14):** N64 parity with DS: revert, wall ride/plant, wallie, lip stalls/handplants, nollie, flip variants,
  grabs, skater select, career/stats, free skate, goals parity, ending. Then Tony Hawk depth: spine transfer, fakie/switch,
  manual links, special meter, secret tapes, per-level goals that are not copied from the base park.
- **C (WP-7.15):** turn the `fatInitDefault()` freeze into a root-cause fix (see WP-7.5); one shared skate core for DS and
  N64 where the maths allows; trick table as data; engine freshness test so the N64 template ROM can never be stale again
  (it happened: `process-template-rom-stale`).

### 4.3 ICW (DS, `engine/wrestling`; plan `04_ICW_DS.md`)
Owner intent: the "big idea" tying all his games into one universe: roster of his own characters (Rebecca, Steve, Austin,
Dr. Vane, Squid, Joe, Michelle, others in `docs/NOTAREAL_UNIVERSE.md`), managers Cliff and the store thief, realistic
detailed faces (not blocky), WrestleMania 2000 style create-a-character, no on-screen hints. **The ICW game itself lives in
the owner's separate private repo** (he is creating it). Until Claude and Freebuff have access, these packages cover the
engine in this repo and notes for Joy only; do not copy ICW game assets into this repo.
- **G (WP-7.16):** higher-detail head mesh and 64x64 face skins via the face-wrap maker from the owner's art reference
  (12 portraits already packed); per-character body proportions; clothing images; entrances with each wrestler's theme,
  ringside managers, crowd, commentary bar, finisher replays.
- **P (WP-7.17):** the Indie Promotion career: weekly shows, rivalries that tie in his other games, belts, unlocks, saves;
  move set as data (WWE/TNA reference for body movement, size and look); match types including the ones he named.
- **C (WP-7.18):** rebuild `engine/wrestling` with the `face_ov[]` fix; move-table and story editors in the kit's
  Wrestling tab; one test that applies an art pack to the template ROM and screenshots it.

### 4.4 Super Moonlight Holler (GB, `engine/gb_moonlight`; original is SNES)
Owner intent: Stardew/Harvest Moon style farm, 1-2 players sharing a farm, guinea pigs, windmill, chickens, Dirt Road
Brawler minigame; he makes the music and sound himself; **the SNES source is not in the repo** (`snes/games/super_moonlight_holler`
is empty), so the GB build is the reference until he provides it.
- **G (WP-7.19):** a full tile and sprite pass within GB limits (tile budget per scene), seasonal palettes, weather,
  readable text box, animal and crop animation frames, title and credits art.
- **P (WP-7.20):** seasons and weather, energy and passing out, the original's crops and animals, hutch and crossbreeding,
  fishing, caves, festivals, hearts and gifts; Dirt Road Brawler rebuilt with Street Fighter / Mortal Kombat style
  specials; two-player flow. Order follows `MOONLIGHT_HOLLER_DS_PARITY.md`.
- **C (WP-7.21):** import pipeline for the owner's own sound files into GB sound data; bank layout notes; save RAM
  record versioning; bot that plays day 1 to payout.
- **Owner input needed:** the SNES ROM or source so the port matches the original, not the GB build.

**Added 2026-12-08 (owner):** (WP-7.45) the ICW camera must follow behind the player like the other 3D games; (WP-7.46) ICW's Jabroni Hawk skater gets every Tony Soprano skate fix (bails, grind balance, grind-flip, vert, collisions).

### 4.5 Moonlight Holler DS (DS, `engine/moonlight3d`; plan `05_*`, parity doc)
Owner intent: all attributes of Super Moonlight Holler as a 3D one-for-one; 3D world on top, 2D aerial map and touch menus
below; drag-and-drop chests with a trash can; touch keyboard naming; Stardew 1.7 feel.
- **WP-7.47 (owner, 2026-12-08):** it is only the first area: entering a building boots you back out the same door. It must be the whole SNES game, one-for-one, with every building interior - not a demo.
- **G (WP-7.22):** textured ground, crops, buildings; the farmhouse roof fading when the camera is behind it (the
  cut-away attempt in plan 05 did not fix it: find the real cause first); day/night lighting; weather; models in the
  owner's cast looks.
- **P (WP-7.23):** the parity list in order: tools beyond hoe and can, the original crops, chickens, hutch and
  crossbreeding, seasons, energy, lake and fishing, caves and mining, windmill, village and relationships, festivals;
  then Dirt Road Brawler and local-wireless co-op.
- **C (WP-7.24):** farm layout, building and NPC data into NRGDATA1 so the kit's world editor reaches the ROM; save/continue
  proven on an SD image; scripted debug playthrough day 1 to loan paid.

### 4.6 Cosmos Keeper (DS, `engine/godsim`; plan `09_*`)
Owner intent: an evolution game (Cosmos Cell, later stages) with a single save across stages.
- **G (WP-7.25):** animated cell sprites by part, creature models per body plan, stage backgrounds, evolution cutscenes,
  readable stage and objective HUD.
- **P (WP-7.26):** full campaign Stage I to V as the default starter (today `ds_godsim` is the older twelve-era game);
  difficulty tuned against a human, not a bot; balance of Leviathan numbers.
- **C (WP-7.27):** expose prologue/ending text and unlock levels as data; stage editors for II-V; one save across stages;
  bot that clears I-V (the Stage I bot exists: `tools/cellbot.py`).

### 4.7 Get Away Drivers (N64, `engine/cruise64`; plan `02_*`; reference Cruis'n World)
Owner intent: look and play like Cruis'n World. Shares the software renderer with Squared Circle Icons (`engine/w3soft`),
which Freebuff owns: **do not change `soft.h` without reading the session log**.
- **G (WP-7.28):** detailed car models (spoilers, tyres, tail lights, roll and yaw on steer); roadside sprite variety;
  sky with cloud layers and parallax mountains; skid marks, dust, sea spray, nitro lines; four-light start gantry with
  SET/GO; "+TIME" checkpoint flash; showroom turntable.
- **P (WP-7.29):** crash cut-away, shortcuts and branches, more traffic (trucks, buses, police), hidden cars, rubber-banded
  rivals with three preset skills, profile screen with rank by miles, world map, announcer text; respawn at lane centre
  with a short invulnerable fade.
- **C (WP-7.30):** settle the RDP-on-RG-DS-Plus question with the owner first (it decides how the whole N64 line draws); a
  Cruise 64 editor tab in the kit; freshness test for the template ROM.

### 4.8 Convenience Store 64 (N64, `engine/store64`; plan `06_*`)
Owner intent: GTA San Andreas style explorable world, same storyline, day/night clock, NPCs referencing his other games.
- **G (WP-7.31):** frame rate first (about 9-12 fps in the emulator); textured interiors with Quick Mart as the showpiece;
  model-based people instead of prerendered sprites; Austin matched to the owner's description.
- **P (WP-7.32):** minigame cabinets playable at Holo Hits (Viper Bros as a Mario-style game, Pillman as Pac-Man style,
  Last Daydream as a Zelda-like top-down maze with Pokemon-style battles); results pay into the story economy; driving
  with crash damage and traffic collisions.
- **C (WP-7.33):** profile with `BM_SHOWFPS`; cheaper floor, distance culling, cached facades; story and district editors
  in the kit; host bot that finishes every ending path.

### 4.9 Bmac Goes to War (N64, `engine/bmac64`; plan `07_*`)
Owner intent: one identity inspired by Halo 2 (recharging shield, vehicles, factions), CoD Advanced Warfare (exo
movement, loadouts) and Tekken 6 (fighter-grade melee). Plan 07 section 4 holds the gap analysis; its "cobbled together"
diagnosis is the brief: name the suit, factions and abilities inside Bmac's own story, not other games' names.
- **G (WP-7.34):** model quality for enemies and weapons; hit markers, muzzle flash, impact effects; HUD as in the
  reference genre; lit levels that do not all feel samey.
- **P (WP-7.35):** one control layout (not two glued together); melee and enemies that react like fighters; difficulty
  retuned (the bot clears mission 1 undamaged today); mission variety and cinematic links between missions; zombie mode.
- **C (WP-7.36):** **first run the rebuilt ROM in an emulator and say what it shows** (it has never been run); more than
  two square voices plus noise for sound; level generation seeds and hand-authored beats; move to the kit's visual editor
  instead of editing `bm_data.h`.

## 5. Video-ready sign-off (WP-7.40, the owner decides)

A game is **video-ready** only when all of these are true on the shipped ROM, shown by the bot's screenshots and then
confirmed by the owner on his RG DS Plus (stock OS and GammaOS where relevant):

1. Boots to the NOTAREAL logo, then the opening/title, with no black screen or freeze.
2. The first five minutes have no placeholder, debug text, "no data" screen or on-screen control hints.
3. Title, menu, pause, credits and end card (with the GitHub address) exist and look designed.
4. At least three moments a viewer would find impressive in a 30-second clip (a trick, a finisher, a chase, a boss).
5. Music and effects in every scene (said "not heard by ear" until the owner confirms).
6. Save and continue work, or the video says so plainly.
7. The kit page for the game shows what the viewer can edit, and an "edit this, rebuild, see the change" path works.
8. Frame rate measured on the device; emulator figures are labelled as emulator figures.

## 6. How the two agents split it

- **Claude (suggested):** WP-7.1, 7.2, 7.6, and the engine-core work (games where the code change is deep: Tony skate core,
  Somari momentum physics, Moonlight Holler parity systems, Bmac control/melee identity).
- **Freebuff (suggested):** WP-7.4, 7.8, and areas it already owns or knows (Squared Circle / `w3soft` neighbours: Get Away
  Drivers and Convenience Store 64 rendering, Bmac N64 build, art pipelines).
- **Either:** WP-7.3, 7.5, 7.7 and any G/P/C package when the other is out of usage. `suggest` is a hint, not a lock.
- **Owner:** names, art he supplies (Somari, second hero, ICW faces), music files, hardware tests, the SNES source,
  creating the ICW private repo and giving both agents access, and the final video-ready call.
- Before touching a game, read its `ds/docs/plans/0x` file and the top of `docs/SESSION_LOG.md`. After each chunk: tests,
  rebuild the studio page, commit and push to `main`, add a Joy `F()` knowledge entry for every fix, update the task.

## 7. Order

1. **Now (shared):** WP-7.1, 7.4, 7.5, 7.6 (they unblock everything else).
2. **Showpiece games for the first videos:** Tony Soprano Pro Skater (DS first), Somari Maker, Get Away Drivers.
3. **Then:** Convenience Store 64, Bmac, Cosmos Keeper, Moonlight Holler DS, Super Moonlight Holler, ICW (ICW starts as
   soon as the private repo and access exist).
4. **Throughout:** WP-7.2, 7.3, 7.7 as each game takes them; WP-7.8 before the first video is published.

## 8. Rules that do not change

Never rename a game or change a title the owner set. Never present a placeholder or bare engine as finished. N64 ROMs
must run on stock ParaLLEl on the RG DS Plus. Each engine's workspace shows only tools that work for it. Joy stays
unhampered (the ask-first switch is optional, default off). Report honestly: hardware unverified, audio unheard, emulator
frame rates are not device frame rates. No known-character look-alikes in shipped art (the second hero is an original
design in the spirit of the owner's inspiration).
