# Bmac Goes to War (N64): build, engine, tunable data, and every fix

Reference for the kit's internal AI (Joy) and for anyone reusing this engine for a third-person 3D shooter / brawler on N64 (and, because the core is libm-free and console-neutral, PSX later).
It is a complete game, not a demo: title, prologue, four briefed missions, a boss, ending, pause, game over/retry, mission select, controls screen.

Status in one line: builds with libdragon, boots and plays in the N64 emulator (walk, punch, kick, kill, score, pause/resume) at about 21 fps there. **Not measured on real hardware. Not yet wired into the kit's visual editor (data is edited in `source/bm_data.h` and rebuilt). No save data. No PSX build (no PSn00bSDK in the workspace).**

The 5 December 2026 pass rebuilt the soldiers as jointed, tapered operators (helmet, goggles, plate carrier, gloves, boots, per-weapon models), gave the game a modern-warfare HUD (compass, segmented health, ammo/heat block, kill feed, hit markers, combo counter, vignette, scope overlay) and replaced the present-day gun table with a Halo-style UNSC/Covenant arsenal and the fist/kick list with a Tekken-style move book (strings, launchers, sweeps, suplex, parry, air juggles). **The committed `.z64` was NOT rebuilt for that pass**: it needs libdragon on a machine that has it. See §7.

The 7 December 2026 showpiece pass gave the game its signature shot. Both engines turn **1+2 over a man who is still reeling** (stunned, launched or flinching, never a boss) into an **EXECUTION**: the world freezes, the camera swings to a side angle, letterbox bars and grain close in, `EXECUTION` drops on the caption and the blow lands at the halfway frame for `EXEC_SCORE` (N64) or `cfg.execScore` (studio). `1+2` is still the suplex on anyone who is not reeling, and the ten-hit string's own finisher keeps its button. The N64 build also gained ash drifting through the air, embers off the burning drum, a warm grade for Cinder Row and a cold one for Dark Site, cracked ground, scrub, rubble, burnt cars, a leaning telephone pole with its wire, fort fencing and signage, rooftop AC units and a tipped dish. The studio build gained the falling ash overlay and an **establishing crane shot** over the valley for the first second and a half of every mission briefing, with the mission name and region on the bars. All of it is data-driven (`EXEC_*` in `bm_data.h`, `cfg.executions`/`execTicks`/`execScore`/`ash` in `A.DEFAULTS.military`, editable in the Arcade tab).

That finish now has four situational versions, picked from how the man was put there: **AIR CATCH** (still off the floor from a launcher — Bmac catches him, holds him up, drives him into the ground), **GROUND FINISH** (already down from a knockdown or a heavy stagger — Bmac kneels over him), **WALL SLAM** (his back is to Bmac and a wall is right in front of him — a shove that puts him into it) and the silent **EXECUTION** in the open. Each has its own camera lens (steep and high over the ground, low and rising for the air catch, tight and level at the wall), its own Bmac pose (uppercut catch, knee/stomp, shove), its own caption and its own bonus: N64 `EXEC_SCORE_AIR 700` / `EXEC_SCORE_GROUND 500` / `EXEC_SCORE_WALL 550` / `EXEC_SCORE 400`, switchable with `EXEC_ALLOW_*` and detected with `EXEC_WALL_DIST 2.2` (one cell); studio `cfg.execScoreAir 400` / `execScoreGround 300` / `execScoreWall 350` / `execScore 250` with `cfg.execAir`/`execGround`/`execWall` switches. Switching one off falls back to the silent drop instead of refusing the finish. At the blow the picture takes a short **slow-motion beat**: the frame holds on the impact (N64 `EXEC_SLOW 18` ticks, studio `cfg.execSlow 16` frames, editable in the Arcade tab) while the sparks crawl at a third speed, then the shot resumes. Each setup also fires its own **impact sound**: N64 builds it from the two square voices and the noise voice (a low thud plus rubble for the wall, a knee/stomp for the ground, a 150 Hz drop into a 45 Hz slam for the air catch, a sharp 1 kHz snap for the silent drop); the studio build synthesises the four hits with WebAudio (a filtered noise burst plus a sliding square tone per setup), so no sample files ship and node/tests stay silent. The studio engine marks a knockdown with `e.down` (set by `knockdown` moves and on landing from a launch), so the ground finish needs a man who is actually on the floor. In the N64 host harness, `BM_FINISH=air|ground|wall|stand` stages one enemy in that state and presses 1+2, which is how the four cameras were checked.

## 0.1 First person: the Halo and Call of Duty movement model (11 December 2026)

The view is first person (the lens at Bmac's eyes, his own body not drawn) and the movement under it follows the two
console shooters the owner asked for. The rule both games keep, and the one this engine used to break, is: **look and
move are separate controls, and the view never turns by itself.**

| Control | What it does |
| --- | --- |
| Stick | Walk in the frame of the view: forward, back, strafe. Never turns the view. |
| D-pad | Look. Left/right yaw, up/down tilt (the right stick of a modern pad). |
| C buttons | The four limbs, step in, duck, weapon swap (unchanged). |

Numbers, all in `bm_data.h`: yaw ramps `LOOK_YAW_MIN` 0.030 -> `LOOK_YAW_MAX` 0.062 rad a tick while the control is held
(Halo CE at sensitivity 3 is 114 -> 234 deg/s; CoD ramps over about 0.2 s, which is what `LOOK_ACCEL` does), pitch
0.020 -> 0.042, and the tilt stops at `PITCH_MAX` 1.15 rad. `P_SPEED` is 0.078 units a tick = 4.7 units a second (CoD4
`g_speed` 190 units/s = 4.83 m/s), `STRAFE_MUL` 0.85 and `BACK_MUL` 0.75, and forward + lateral is clamped to one walk
speed so a diagonal is never faster (`P_ACCEL` gives the soft start; `p_vx/p_vz` ease in and out).

The body faces the view (`p_yaw = cam_ys`) because there is no free torso in first person: fists, the energy sword and
the gun all point at the crosshair. `cam_ys` is still the frame the stick is measured in, so "push right" always means
"walk right across the picture", whatever the aim.

Feel, from the same two games: a small camera bob at a walk (`CAM_BOB_Y` 0.03, `CAM_BOB_X` 0.02, scaled by `p_walk` and
1.8x while sprinting, stopped when he stands), weapon sway as the gun lags a turn (`p_sway`, drawn in `draw_hands`), and a
view kick per shot that climbs and settles (`RECOIL_VIEW` 0.011 rad, cap `RECOIL_VIEW_MAX` 0.055, recovery
`RECOIL_VIEW_RECOVER` 0.004 a tick). The shot still leaves along the crosshair (Halo's rule); the kick is the picture.

The features are covered by `source/feature_test.c`: the view does not turn while he walks or strafes, the look turns it
and the tilt stops at both limits, a diagonal is not faster than straight ahead, backpedal is slower, and a shot lifts
the view and settles. `source/host.c` takes `LU/LD/LL/LR` in `BM_KEYS` for the look, and prints `yaw`/`tilt` in its state
line.

## 1. What is in the repo

| Path | Purpose |
| --- | --- |
| `engine/bmac64/n64/nr_bmac64.z64` | Built ROM (2 MB, libdragon). Release build (no debug overlay). |
| `engine/bmac64/source/bmac.c` | The whole game: level generation, player, enemies, squad AI, weapons, melee, drawing, UI, state machine. Platform-neutral. |
| `engine/bmac64/source/bm_data.h` | **Every tunable number and all story text.** This is the "editable options" file (section 4). |
| `engine/bmac64/source/bm_gfx.h` | Software 3D renderer (integer rasteriser), camera, fog/light, 2D HUD and text. |
| `engine/bmac64/source/host.c` | PC harness: same game code, a bot that plays it, scripted keys, PPM screenshots. Used to test without an emulator. |
| `engine/bmac64/n64/hal_n64.c` | N64 platform layer (display, joypad, audio, timing). Includes `bmac.c`. |
| `engine/bmac64/n64/Makefile` | libdragon build; ROM title BMAC GOES TO WAR; `BM_DEFS=` passes extra defines. |

Pattern: `bmac.c` never touches the console. It calls a small HAL: `h_frame()` (320x240 buffer), `h_present()`, `h_steps()` (60 Hz ticks since last call, clamped 1..3), `h_keys()`, `h_stick()`, `h_blip()`, `h_shot()`. A new console only needs those seven functions.

## 2. Build and test

```
# N64 ROM
cd engine/bmac64/n64
export N64_INST=/opt/libdragon PATH=/opt/libdragon/bin:$PATH
make                          # release
make BM_DEFS="-DBM_SHOWFPS"   # adds the FPS / per-phase timing overlay
# do NOT override N64_CFLAGS on the make command line: it drops libdragon's own flags. Use BM_DEFS.

# PC host (fast checks, no emulator)
gcc -O1 -Wall -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation -o /tmp/bmhost engine/bmac64/source/host.c -lm
BM_START=3 BM_GOD=1 BM_BOT=1 /tmp/bmhost 4000 100 300      # mission 4 (index 3), bot plays; screenshots of frames 100 and 300 -> /tmp/bm_<frame>.ppm
```
Host env: `BM_START=n` mission, `BM_GOD=1`, `BM_BOT=1` autoplay, `BM_STOPCLEAR`/`BM_STOPOVER` exit on clear/fail, `BM_KEYS="a-b:KEY+KEY;..."`, `BM_GUN=n`, `BM_V=1` verbose.

Emulator: `python3 tools/n64run.py rom.z64 /tmp/prefix FRAMES --shots a,b --keys "380-405:START,450-475:START,520-545:START,590-615:START,640-780:UP"`. Exactly four START pulses reach gameplay (title, prologue, briefing, confirm); a fifth pauses the game. The emulator core is the local parallel_n64 build; its CPU timing is **not** calibrated to hardware.

## 3. Engine design (what Joy should copy)

- **Fixed 60 Hz logic ticks**, rendering at whatever rate it manages; game speed does not depend on fps.
- **World at 160x120, doubled to 320x240.** The 3D world draws into `wb` (16-bit colour) + `zb` (16-bit 1/z). `upscale()` doubles it into the real framebuffer, then HUD/text draw at full size. This quarters the pixel cost of everything 3D.
- **Integer rasteriser** (`poly2`): 1/z is a plane over the screen, so one gradient is computed per polygon and stepped with integer adds; edges are stepped in 16.16 fixed point. `poly_cam` clips to the near plane in camera space and projects. `cuboid()` draws only the faces that face the camera, transforms only vertices it needs, and takes a fast path for axis-aligned boxes (`abox`).
- **Characters are boxes** (`draw_person`): legs, arms, torso, head, hair, gun, with limb and body pitch, yaw, walk cycle, melee poses, knock-down fall. Far people drop boots/hands/hair (LOD), very far ones are skipped.
- **Levels are generated** from a mission definition: grid up to 26x26, cell 3.0 units. Layouts: 0 burnt suburb (roofless house blocks, ash and fallen roof), 1 gutted data centre (rack rows, roof cooling units, a blast hole in one wall), 2 fortified market (one gate-and-wall fort per faction, the shops inside turned into barracks), 3 Fort Kane (burnt overpass and gated freeway yard). Beyond walls, crates and sandbags the tiles are `T_BURNT` (charred house wall, lower), `T_FORT_A` / `T_FORT_B` (each faction's barricade), `T_RACK` (server cabinet), `T_COOL` (cooling unit) and `T_DEBRIS` (collapsed roof); the story-mode set is post-apocalyptic Northern California. A BFS fill guarantees the start and exit connect; spawn is cell (2,2), exit (N-3,N-3). A distance map (`dmap`) and a flow field to the player (`pmap`, rebuilt every 12 ticks) drive enemy and squad pathing (`nav_dir`).
- **Enemies**: grunt, heavy, sniper (laser telegraph before the shot), Colonel Kane (grenades, faster below 50% HP). States: idle, alert, down, dead, airborne.
- **Squad** (Sgt. Ruiz, Doyle): follow, shoot, revive the player by standing close.
- **Melee chain**: Z jab/cross/uppercut, A hook kick/sweep/knee launch, Z+A throw, stick back + Z low kick, combo bonus, kick works while holding a gun.
- **Weapons (9)** with magazine/reserve/reload, spread, pellets, range, auto-aim cone; the squad shouts "COVER ME, I'M RELOADING!" every third reload. Grenades, sprint (L), shield regen, pickups (weapon, ammo, health, grenade, intel).
- **Extraction**: when the objective is done an exit pad opens and a helicopter arrives.
- **States**: TITLE, PROLOGUE, BRIEF, PLAY, PAUSE, CLEAR, OVER, ENDING, SELECT, CONTROLS. Menus use a live 3D backdrop (`stage()`).

N64 controls, unarmed (the Tekken book): **stick walk, in the direction you point it on screen** (camera-relative;
Bmac turns to face the way he walks), **Z = 1 left punch**, **A = 2 right punch**, **C-left = 3 left kick**,
**C-right = 4 right kick**, **C-up = f** (step in), **C-down = d** (crouch), **hold back = guard**, **Z+A = 1+2 suplex**,
**back + Z + C-left = b+1+3 parry**, any limb on a launched man juggles him, L sprint, R grenade, Start start menu.
With a gun in hand the same pad is the shooter: Z fire, A rifle butt, C-left/C-right strafe, C-down guard/scope,
C-up swap weapon, B reload, R grenade, L sprint. Start opens a start menu with MISSION / CONTROLS / MOVE LIST tabs
(the only place the pad is spelled out - nothing on the HUD).

## 4. What to edit (turning the engine into other games)

All in `source/bm_data.h`; rebuild after editing:

- World/player: `CELL`, `WALL_H`, `P_SPEED`, `P_ACCEL` (how soft the start and stop is), `P_TURN_MAX` (how fast the body turns onto the walk), `P_HP`, `P_SHIELD`, camera (`CAM_DIST`, `CAM_H`, `CAM_SIDE`, `CAM_FOLLOW`, `CAM_AIM`), and the aim (`AUTOAIM`, `AIM_CONE`, `AIM_SNAP`).
- `WEAPONS[]` (name, damage, rate, magazine, reserve, spread, pellets, range, autofire, reload time, plus the behaviour fields `kind` (hitscan / projectile / melee), `burst`, `zoom`, `heat`, `splash`) - add a weapon = add a row, a `draw_gun()` model case and a pickup. The shipping table is the Halo-style set: MA5B assault rifle, BR55 battle rifle (3-round burst), M6D magnum, M90 shotgun, SRS99 sniper (scope), M41 SPNKR (flying rocket + splash), M7 SMG, Needler (homing needles, supercombine), Plasma Rifle (heat/vent instead of reload) and the Energy Sword (melee only, lunge).
- `MELEE[]` moves (name, `cmd`, `limb`, hit level, damage, reach, arc, frames, stun, launch, lunge, low/knockdown/parry flags, `next` for the chain), `JUGGLE_SCALE`, `COMBO_WINDOW`, `COMBO_BONUS`. The list is the **same book the studio engine ships** (`kit/nrarcade.js` `A.MELEE`): 1/2/3/4 limbs, f/d/b prefixes, 1+2 suplex, b+1+3 parry, jab/straight/hook/elbow/knee string, two launchers, roundhouse, low kick, leg sweep, ten-hit finisher and air juggles. `tests/test_bmac.js` checks the two tables row for row (command, limb, hit level) and the ten-hit string's order, so the two versions cannot drift.
- `draw_person()` proportions and kit: the tapered primitives are `tbox()` (frustum) and `tprism()` (6-sided tapered limb) in `bm_gfx.h`; the operator's helmet/vest/pouches/gloves/boots are assembled from those in `draw_person()`, and each weapon's model is `draw_gun()`.
- `ETYPES[]` enemy types (hp, speed, damage, fire rate, scale, colours), `CAST[]` named characters (body/pants/skin/hair colours).
- `THEMES[]` per-mission look: sky gradient, fog colour and strength, floor and wall colours, sun position, plus `burnt`/`fortA`/`fortB`/`rack`/`ember` for the story-mode landscape.
- `MISSIONS[]`: layout, size, counts of each enemy, objective, intel, boss, theme.
- All story text: `STORY_PROLOGUE`, `STORY_BRIEF`, `STORY_CLEAR`, `STORY_ENDING`, `RADIO`. **Each line must be at most 38 characters** or it overflows the 320x240 screen.

To repurpose: change `CAST`/`ETYPES`/`THEMES`/text for a different setting; change `MISSIONS` for different goals; swap `draw_person` proportions for other body types; swap the HAL for another console.

## 5. Problems hit and how they were fixed (Joy: read this before building a similar ROM)

Build / environment
1. Emulator core missing (download blocked by the proxy, 403): copy a local `parallel_n64_libretro.so` into `ds/.emu-libs/cores/`. Do not commit that folder.
2. Overriding `N64_CFLAGS` on the make command line removed libdragon's flags and the build broke: add `N64_CFLAGS += $(BM_DEFS)` in the Makefile and pass `BM_DEFS=` instead.
3. `u64` was not defined in the shared header: add `typedef uint64_t u64;` before using 64-bit stores.
4. Disk full (100%) made `git fetch` fail with "failed to run repack / promisor objects". Delete your own temp build outputs, then retry; check remote with `gh api repos/.../commits` meanwhile.

Code bugs
5. Duplicate struct member `b` in the trench struct: renamed `p0`/`p1`.
6. `RGB15(COL3(...))` macro misuse (macro expands to three values): pass components explicitly.
7. Stray label left in `start_mission`: removed.
8. Game started at TITLE on the host harness even with `BM_START`: `bm_run` only goes to the title when not already playing.
9. The camera pushed inside the border wall at the spawn corner: moved the start to cell (2,2) and the exit to (N-3,N-3), cleared larger zones, and let the camera rise when its boom is shortened.
10. HUD text overlapped/overflowed: message box moved to bottom centre; menu items and every story line shortened to <= 38 characters; panel margins added.
11. `PHASE()` timing macro expanded to a non-statement: use `{}`.
12. Pausing mid-test: a fifth START pulse pauses. Use exactly four to reach play.
13. A wall-run merge bug: when a run is flushed because it hit the length cap, the current cell is already inside it, so the next run must start empty (not at the current cell).

Performance (all numbers are emulator timings; real hardware not measured)
Start: about 6 fps. Now: about 21 fps at the spawn view. What mattered, in order:
- **The N64 FPU is slow.** Per-pixel and per-row float math was the first killer: rewrote the rasteriser to integer (planar 1/z gradient, 16.16 edge stepping). Large gain.
- **Render the world at half size** (160x120) and upscale; HUD at full size.
- **Render straight into the display buffer** (5551 colour, `BM_N64_5551`); `dimrect` darkens two pixels per 32-bit operation.
- **Count before you optimise.** The `BM_SHOWFPS` overlay prints, per phase, time in microseconds plus polygons, pixels and rows (Z clear, sky, ground, walls/props, characters, upscale, HUD, logic, present). That showed walls at 31 ms with 389 polygons but only ~7000 pixels, i.e. **per-polygon setup and culling cost, not fill**. A `-DBM_BENCH` micro-benchmark times shade, quad, full-screen quad, cuboid, sin/cos, sqrt, person (`get_ticks` runs at 46.875 ticks per microsecond).
- Wall faces: transform only the two base points and offset by the camera-space up vector (camera space is linear); one flat quad beyond 26 units; merge coplanar faces into runs of up to 4 cells.
- Culling: the frustum test was far wider than the camera's field of view (slope 1.05 vs 0.64 real). Tightened to 0.74, added an early "entirely off-screen sideways" reject in `poly2`, and a bounding-sphere reject at the top of `cuboid` before any vertex work.
- Visibility is computed once per frame into a byte map, and only the columns inside the view cone are tested (per-row interval from two linear inequalities).
- Ground tiles skip the depth test (`g_noz`): they are drawn first and nothing exists below them. Ground cost 8.9 ms to 3.9 ms.
- Skyline mountains from a 1024-entry table instead of three sines per column (about 2 ms saved).
- Distance LOD: crate lids/stacks and sandbag second layers only within 15 units, props beyond 44 units not drawn, boots/hands only when close.
- `upscale()` reads two pixels per load and writes 64 bits (big-endian N64 path only); no visible gain in the emulator, kept because it is cheaper on hardware.
- Remaining cost (emulator ms, spawn view): characters ~12, walls/props ~10, upscale ~6.6, HUD ~5.9, ground ~3.9, sky ~2, rest small. Ideas not done: adaptive quality from smoothed frame time (as cruise64 does), cheaper character model, RDP upscale (risky).

## 6. Honest gaps (not done or not verified)

- Not run on real hardware; the emulator's timing is not calibrated.
- Emulator play-through was: boot, splash, title, prologue/brief, walking, punching, kicking, kill, score, grenade key, pause, resume. Missions 2-4, Kane and the ending were verified only on the PC host with the bot (it clears all four, with and without god mode), not in the emulator.
- Difficulty looks too easy: the bot cleared mission 1 without taking damage.
- Sound is two square voices plus noise, minimal.
- ~~No save/progress persistence.~~ The career added on 7 December 2026 saves medals, best scores and mission unlocks in EEPROM; see §9. Whether a save survives a core restart on the RG DS Plus is still unverified.
- Not in the kit's visual editor; editing means changing `bm_data.h` and rebuilding.
- No PSX build.
- **The `.z64` is rebuilt as of 7 December 2026** (2,101,248 bytes, sha256 `739ede669c43f0aeb4798440d82bb0b6b8c040d1db41892682b024ea6b99399e`), so it now carries the model/HUD/arsenal/melee, situational-finish, career and sight-fix passes. It still has not been run in an emulator or on hardware here.
- Character cost went up with the detail (spawn view ~185 polygons before, ~363 with three close characters). Frame rate in the emulator was not measured for the new models.
- **The Fort Kane bot stall is fixed; see §10.** It was solid props being transparent to line of sight, not an unreachable spawn or a closed gate. The PC host bot now clears the whole campaign, including mission 4 and the ending.

## 7. Detail pass: hands, weapon feel and battlefield dressing (6 December 2026)

The owner asked for the graphics and movement to be as true to Call of Duty, Halo and Tekken as the engine can
manage. This pass touched the studio engine (`ds/kit/nrarcade.js`, the playable PC/browser build) and mirrored it
here in C. Both are source changes; see the gap about the ROM at the end.

- **Unarmed is now a real first-person fight.** When Bmac has no weapon the studio view draws two gloved fists on
  tapered sleeves with an elbow, wrist wrap and knuckle band, in his own uniform colours. Each strike in
  `A.MELEE` has a target pose: the jab and straight shoot the lead fist across the screen, the hook swings it wide,
  the elbow drives it in, the uppercut and finisher rise through the middle, the suplex pulls both hands in, and
  the roundhouse / sweep / knee / knee-launcher bring a boot up from the bottom of the frame. A swing arc and a
  small impact star show the blow landing. The N64 build draws the same overlay above its bottom HUD.
- **Hits have weight.** A landed strike freezes the world for a few frames (`hitStop`), spawns impact sparks at the
  body, adds a rising damage number and accumulates combo damage for the HUD. Launched enemies now have a real
  arc: `air` / `airMax` set the height, the figure rises and hangs, tucks its legs and flails its arms, and its
  ground shadow shrinks under it. Flinch lean, stun stagger and a guard's baton swing are per-entity animations,
  and each soldier's gait phase advances only while it is actually walking.
- **Weapon feel.** The view model kicks back on every shot (`viewRecoil`), the magazine drops out and back in
  during a reload, muzzle smoke puffs and brass fly, the 3D soldiers' rifles kick and smoke when they fire, and the
  silhouettes are distinct: MA5B with its on-gun teal ammo counter, BR55 with an optic, needler crystals, a plasma
  coil that glows hotter as it heats, rocket tubes, and the energy sword's two prongs.
- **Battlefield dressing.** Craters, sandbag lines, fuel drums, ammo crates, rubble and a blinking antenna are
  placed deterministically in open cells; smoke columns sit on the horizon and a transport orbits overhead. The
  sky is the graded CoD one (low sun, haze, dust) already used by the studio page.
- **Editable on screen.** Arcade → Modern military shooter now exposes a *Game feel* row: animation speed, view
  recoil and impact stop, with *Arcade punch* and *Heavy simulation* presets. The strike table, arsenal table and
  combo rules were already editable there; every new number is saved with the project.

Cost: props and dressing are one-off static geometry (~600-700 triangles worst case), the extra per-hit particles
are capped, and the hand overlay is 2D over the frame, so the N64 polygon budget is essentially unchanged.
`host.c` still clears all four missions with the bot (same frames and scores as before the pass).

**Still a source change only.** The checked-in `.z64` predates this pass; this machine has no libdragon / ARM
toolchain, so the ROM was not rebuilt. Rebuild with `make -B N64_INST=/opt/libdragon` in `engine/bmac64/n64`.

## 8. Both versions on the same book, and the security-company story (6 December 2026)

The owner asked that **both versions** (the studio engine in the browser / desktop window, and this N64 engine) play
the same Call of Duty / Halo / Tekken mixture, with the original security-company story. The studio side already had
the four-limb book; this pass brought the C engine onto it.

- **The same move book in C.** `MELEE[]` now carries the studio rows - command, limb button and hit level - with
  jab / straight / hook / uppercut / elbow / left kick / knee / knee launcher / low kick / roundhouse / leg sweep /
  suplex / parry / 10-hit finisher. A blow is picked by the command string the table holds (`cmd_move()`), so
  editing a row's `cmd` in `bm_data.h` moves the input, exactly as editing it in the Arcade tab does in the studio.
- **Four limbs on the N64 pad.** Z = 1, A = 2, C-left = 3, C-right = 4; C-up = f, C-down = d while unarmed;
  holding back (stick down) guards, which is also the Tekken guard; Z+A is the suplex, back + Z + C-left the parry.
  The ten-hit string walks its own limbs (1,2,1,2,3,4,3,4,2,1+2); any limb on an airborne enemy juggles with
  `JUGGLE_SCALE` on each hit. With a gun in hand the pad is unchanged (Z fire, A butt, C-left/right strafe,
  C-down guard/scope, C-up swap, B reload).
- **A start menu with tabs, and no button list on the HUD.** Start now opens MISSION / CONTROLS / MOVE LIST tabs over
  the frozen fight (D-pad or stick left/right switches, Start resumes, A quits to the title). The title screen gained
  a MOVE LIST entry. The move list prints CMD / MOVE / DMG / LV, the ten-hit string and the hit-level key, and the
  controls tab is the only place the pad is spelled out - there was never a legend on the play HUD, and the pause
  screen's old duplicate key list is gone.
- **The story.** The prologue now opens on Bmac's real job - convoy for a private security company - before the
  transport goes down, and Kane is selling **the company's** routes rather than a unit's. The studio start menu's
  MISSION tab prints the same three lines (`A.STORY`), so both versions tell one story.

**Verified on the PC host only.** `gcc -O1 -Wall` compiles with no new warnings; a scripted harness presses
1,2,1,2,3,4,3,4,2,1+2 on the C engine and gets JAB, STRAIGHT, HOOK, ELBOW, KNEE, ROUNDHOUSE, LOW KICK, LEG SWEEP,
UPPERCUT, 10-HIT FINISHER, and f+2 / d+4 / b+1+3 give UPPERCUT / LEG SWEEP / PARRY; the bot clears all four missions
(frames 1446 / 3022 / 1958 / 7766, scores 2810 / 2990 / 3340 / 5000). `test_bmac` 34 pass / 0 fail includes the new
row-by-row parity check against `bm_data.h`.

**The ROM has since been rebuilt** (see §9), but the N64 menu was still not seen on screen; judge the tabs, the
mission select and the medal card in an emulator or on the handheld.

## 9. Career: saved progress, mission unlocks and a medal per mission (7 December 2026)

Both versions now keep a career, so the four levels are one campaign rather than four separate runs.

- **A medal per mission.** Bronze for clearing it, silver and gold for clearing above the score bars. The bars are
  data: `MEDAL_SILVER_BASE 900`, `MEDAL_GOLD_BASE 1500` and `MEDAL_STEP 250` in `bm_data.h`, so Fort Kane asks for
  1,650 / 2,250. The studio has the same two numbers as `medalSilver` / `medalGold` in the Arcade tab; both sides use
  the same rule.
- **Mission select with unlocks.** The N64 title screen's MISSIONS entry now lists all four missions with medal,
  best score and LOCKED; mission 1 is always open and each clear opens the next. A locked mission is refused with a
  low blip. The studio opens a full campaign run on the same list (`careerMode`), drawn before the first briefing;
  a single configured mission (a timeline step) still goes straight in. The start menu's CAREER tab reopens the list
  during play and starts the chosen mission from the top.
- **Saving.** On the cartridge the career is 16 bytes in EEPROM block 0-1 (`Career` in `bmac.c`: magic `BMCS`, four
  cleared bits, two medal bits per mission, four best scores, checksum). The ROM declares `eeprom4k` through
  `N64_ROM_SAVETYPE` in `engine/bmac64/n64/Makefile` (the header's version byte reads `0x10`), and
  `eeprom_present()` is probed at boot: with no save chip the game plays on with the career in RAM. The studio keeps
  the same shape in `localStorage` under `nrarcade.career.<key>` (`careerKey`, else the project title), so the
  studio and the desktop window share it.
- **On screen, no code.** The Arcade tab's Career panel lists every mission's medal, best and open/locked state,
  exposes the silver and gold score boxes, and can unlock every mission for testing or reset the career. Switching
  career mode off plays the configured mission directly.

**Verified:** `test_bmac` 41/0 covers the medal maths, recording and re-loading a career, the boot select, a refused
lock and the N64 parity regexes. The PC host bot cleared mission 1, the career recorded it without a save chip and the
state reached `GS_CLEAR` (`END state 5, score 2720`). Since the sight fix in §10 the bot also clears Fort Kane and
the ending, so every mission in the career is proven finishable. The `.z64` was rebuilt with libdragon on this machine:
2,101,248 bytes, sha256 `739ede669c43f0aeb4798440d82bb0b6b8c040d1db41892682b024ea6b99399e`; the ELF links
`eeprom_present/read/write`.

**Not verified:** the ROM was not run in an emulator or on the RG DS Plus, so the save surviving a core restart, the
locked rows, the medal card and the career tab have not been seen. ParaLLEl N64 has to keep its EEPROM save
(`.srm`/`.eep`) next to the ROM; if the core ignores cartridge saves, the career lasts only the session.

## 10. Fort Kane stall: solid props now block sight (7 December 2026)

The PC host bot used to stop dead in mission 4 at `77.5,45.4` with 15 hostiles left, and stayed there indefinitely.
It was not a broken level. Every enemy and Kane spawn on a floor cell the start can reach (the `dmap` dump gives
17-62), the fort's north wall has a three-cell gate, the extraction courtyard is connected, and the objective is
kill-all with no exit, so a person could walk around the rubble and finish. The run still exposed a real defect:
`los()` tested only `wall_tile` (the four wall types), so rubble, crates, sandbags, server racks and cooling units -
all solid to movement - did not block sight. The nearest hostile stood at cell 32,14 behind a debris field; the bot
saw it (`vis=1`), pressed forward into the debris and never re-pathed. Enemies and the squad could also see and
engage through solid cover.

`los()` now samples every solid tile as cover, so the debris at `77.5,45.4` blocks sight as well as movement and the
bot routes around it. With that one change the unmodified PC host bot clears the whole campaign in one run: mission 4
falls with 19 kills and the game reaches the ending (`END state 7, frame 11805, score 14440`), and a direct mission 4
start still clears (`END state 5, frame 5308, 19 kills, score 5030`). Checked: `test_bmac` 41/0, `test_console` 17/0,
`test_story_view` 6/0, `test_build` 10/0, `test_build_stamp` 14/0, `test_kit` 49/0, `test_enginekit` 390/0,
`test_disc` 10/0; `test_arcade`'s one zombie-bot failure is the pre-existing failure on HEAD.

Not checked: the rebuilt ROM still has not been run in an emulator or on the RG DS Plus, so the sight change is
verified only through the host build and the bot's run.


## 11. 2026-12-07 additions (see plans/07 section 7 for the full status)
Controls (also in the in-game EXO page): L sprint; sprint + L boost jump; C-left/C-right held + L boost dodge; sprint + C-down slide;
C-down in the air slam; R + C-up sticky plasma grenade; a second one-handed gun is fired with A, C-up swaps hands; 1 or 2 breaks a grab.
Data: `DIFFS`, `EXO_*`, `RAGE_*`, `BOUND_*`, `SPLAT_*`, `COUNTER_MULT`, `GRAB_*`/`BREAK_*`, `PLASMA_*`, `ONEHAND[]`, `ETYPES` (+ shield, block,
panic, melee), `MISSIONS` (+ scavs, vangs, bersks), `SURV_MISSION`. Save (EEPROM): difficulty and best holdout wave live in the career struct,
so saves from older builds read as new (magic/crc mismatch). Testing: `gcc -O1 -w feature_test.c -o /tmp/bmft -lm && /tmp/bmft` and
`BM_BOT=1 BM_DIFF=3 BM_STOPOVER=1 ./bmhost 80000`, `BM_SURV=1 BM_BOT=1 ./bmhost 20000`, `BM_SPAWN="4,5,6"` to stage enemy types for a screenshot.

## 12. Camera-relative walking, a softer walk and an aim that finds the man (10 December 2026)

Owner, after playing the cartridge on the RG DS Plus: "bmac goes to war has really weird handling ... hard to control the
character and where you're shooting ... make movement more fluid like convenience store 64 or the wrestling and skating
games".

What was wrong: the stick was a tank control. Up and down walked forward and back along the body, left and right spun
the body, and nothing at all happened until the stick moved, so every start and stop was a step change. The camera then
copied the body yaw at 0.3 per tick, so a turn whipped the whole picture, and a shot only bent 0.16 rad (9 degrees) to
reach a man, off a body the player was still trying to point.

`source/bmac.c` and `source/bm_data.h`:
* **Stick = where to walk.** The stick vector is rotated by the camera yaw, so up walks away from the camera, left walks
  left on the screen, and a diagonal walks diagonally. `P_TURN_MAX` (0.115 rad a tick) turns the body onto that
  direction, so Bmac always faces the way he goes; pushing back walks him toward the camera instead of reversing.
* **Soft velocity.** `p_vx`/`p_vz` close `P_ACCEL` (0.30) of the gap to walking speed each tick, so a walk starts and
  stops over a few ticks; the slide and the boost dodge still set their own speed for their whole length.
* **Camera behind the walk, not the shoulders.** `cam_ys` eases toward the walk direction at `CAM_FOLLOW` (0.055 a
  tick) instead of snapping to the body every tick, so a turn is a swing, not a whip, and the picture stays calm while
  Bmac faces a man to the side. While he is aiming the camera also eases `CAM_AIM` (0.10) toward him.
* **Aim.** With a gun out, holding the trigger or C-down keeps the body turned the way the camera looks, and
  `aim_enemy()` picks the nearest man inside `AIM_CONE` (0.62 rad, about 35 degrees) who is in sight. The body swings
  onto him at `AIM_SNAP` (0.14 rad a tick) and the shot leaves along the camera, so the crosshair marks the line of
  fire. `AUTOAIM` went from 0.16 to 0.20 rad and the crosshair is drawn on the camera line instead of 10 units along
  the old body yaw.
* The controls screen says `STICK WALK (WHERE YOU POINT IT)`.

Checked: `tests/test_bmac_n64.js` 4/4 - the feature harness compiles and passes every check, and the bot still clears
all four missions to the ending on Normal with the new pad (it drives the stick in camera space, the way a hand does).
The cartridge is rebuilt with libdragon: `nr_bmac64.z64` 2,101,248 B, md5 `e4b6b68a`.
Not checked: booted, felt or played. No N64 emulator is installed on this machine today, so the new camera, the soft
walk and the aim were measured in the PC harness only, never seen on a screen or on the handheld.

## 13. The crash on the RG DS Plus when a game starts (2026-12-10)

Owner, after the new walk build: "bmac goes to war crashes when i go to play it". The same file plays in every x86 core, so
this is the ARM64 side of the stock handheld core, and the kit has a name for it: unaligned load and store pairs.

What was in the file, and why:

* `hal_n64.c` held `static joypad_inputs_t pad_in;` and did `pad_in = joypad_get_inputs(JOYPAD_PORT_1)` once a frame.
  libdragon's `joypad_inputs_t` is `__attribute__((packed))`, so GCC copies it as overlapping 8-byte pieces: `ldl`/`ldr`
  to read it and `sdl`/`sdr` to store it. The stock RG DS Plus ParaLLEl N64 core (ARM64 dynarec) breaks on those.
* The libdragon installed on this machine had been built without the kit patch, so its own `joypad_get_inputs`,
  `joypad_poll` and EEPROM code was compiled without `-mmemcpy` and used the same unaligned pieces.
* `tests/test_bmac_n64.js` cannot see any of this: it compiles the game with the PC compiler. The check that sees it is
  `n64/compat_scan.py <elf>`, which reads the MIPS instructions.

What changed:

* `h_keys()` reads the stick out of a local `joypad_inputs_t` into two ints (`pad_sx`, `pad_sy`) and `h_stick()` uses
  those. No packed struct is ever copied whole, so no `ldl`/`ldr`/`sdl`/`sdr` reaches game code.
* `n64/notareal.mk` now passes `-mmemcpy` to game code as well as to libdragon, so any block move GCC would inline
  becomes a call to the kit's `memcpy`/`memset` (`n64/nr_memfix.c`), which has no unaligned pairs.
* libdragon was rebuilt from `/tmp/n64/libdragon` with `n64/libdragon_compat.patch` applied (that patch adds the
  `-mmemcpy` line to `n64.mk` and turns the EMUX probe off) and installed into the toolchain with `make install`.
  A rebuild of an N64 ROM on a fresh machine must do this first, or the ROM silently gets the unsafe library again.

Result: `n64/compat_scan.py` went from `FAIL (148 problems)` to `PASS`. The only unaligned instructions left are in the
exception dump (`__exception_dump_*`, printf's float code `_dtoa_r`) and in the LZ4/Shrinkler decompressors this ROM
never runs, because no asset is compressed. `nr_bmac64.z64` 2,101,248 B, md5 `787a8888`.

Checked here: compat scan PASS; `test_bmac_n64` 4/4; the cartridge booted in the headless ParaLLEl N64 core
(`ds/tools/emurun.py`) through the title, the menu, the briefing and 2,400 frames of Mission 1 with the stick, the
trigger and a strafe. Not played on the handheld: the device is the only place the ARM64 recompiler runs.

## 14. The crash before the menu (2026-12-11): the game no longer calls printf

Owner: "bMac goes to war still crashes before the menu screen".

The title and menu format their lines with `snprintf` ("CAMPAIGN %d / 4 CLEARED", "BEST WAVE %d", the menu list).
libdragon's printf comes from the toolchain's prebuilt newlib, which the kit's assembler wrapper never rewrites, and its
argument fetch is `lwu`. The stock RG DS Plus ParaLLEl N64 core (ARM64 recompiler) treats `lwu` as a crash (SIGILL), so
the game died while it formatted the menu, one frame before the menu appeared. An x86 core runs the same ROM, which is
why nothing here reproduced it; the kit's `bmac-n64-lwu-in-libc` note already named this as the remaining Bmac crash.

Fix: `bm_fmt()` in `source/bmac.c`, plus `#define snprintf bm_fmt`. It takes `%s %c %d %u %x %%` with the `-`, `0` and
width flags the game uses, fits the caller's buffer and always ends the string. No game code calls printf now, so no
`lwu` from printf runs. printf.o itself cannot leave the image: libdragon's exception dump and RSP crash handler call it,
and newlib's printf is one object, so `--gc-sections` keeps all of it. It only runs after a crash.

Do not go back to `snprintf` in game code for the handheld build. If a format needs something `bm_fmt` cannot do, add
it here; do not call libc.

Result: `nr_bmac64.z64` 2,101,248 B, md5 `50508a0d`. Disassembly shows no `snprintf`/`_svfprintf_r` call from game code,
only from `__exception_dump_*` and `__rsp_crash`. `n64/compat_scan.py` PASS, `test_bmac` 16/16, `test_bmac_n64` 4/4.
Booted here in the headless ParaLLEl N64 core: logo, title, menu with all six lines, Cinder Row briefing, prologue card.
NOT PLAYED ON THE HANDHELD.

## 15. The crash that came back with an unpatched library (2026-12-11, evening)

Owner: "the getaway driver and b mock goes to war still crashes when I try to play them, but convenience store 64 does
load now".

The games were not the problem this time; the library they were built against was. `n64/libdragon_compat.patch` carries the
kit's handheld fixes, including the EMUX probe that runs a reserved COP0 opcode, the 32-bit KSEG1 form of uncached
addresses, the branch after MTC0 and the rspq/rdpq and audio corrections. The libdragon installed at `/tmp/n64/tc` was
rebuilt at 11:10:33 from an unpatched clone: `grep NOTAREAL` on the installed `n64sys.h` returned nothing.

Build times tell the rest. `nr_store64.z64` was built at 10:16, before that install, so it kept the patched library and
loads on the device. `nr_cruise64.z64` (11:15) and `nr_bmac64.z64` (11:28) were built after it and took the unpatched one.
`n64/compat_scan.py` reported FAIL with 126 problems for both - the EMUX opcode in `emux_write`/`debug_init_emulog`, and
unaligned `ldl/ldr/sdl/sdr` in `joypad_get_inputs`, `joypad_poll`, the EEPROM cache and the exception dumper. The scan on
the working store ROM said the same, so the scan is a checklist, not a verdict; the install time of the library is the
thing to check first when a ROM built after a library rebuild crashes and one built before it does not.

How to fix it again:

```
cd /tmp/n64/libdragon
python3 - <<'PY'   # rewrite the patch paths for -p1 (see docs/SESSION_LOG.md, 11 December evening)
PY
patch -p1 -i /tmp/norm.patch
./build.sh --no-examples          # N64_INST=/tmp/n64/tc/opt/libdragon
grep -c NOTAREAL $(N64_INST)/mips64-elf/include/n64sys.h    # must print 1
```

Then `make clean; make -j4` in the game and `python3 n64/compat_scan.py build/<game>.elf`, which must print PASS.

Result: `nr_bmac64.z64` 2,101,248 B md5 `033ec1fb`, `nr_cruise64.z64` 4,198,400 B md5 `956322ee`. Both booted here:
Bmac to the menu and the prologue briefing, Get Away to the title and car select. NOT TESTED on the handheld.
