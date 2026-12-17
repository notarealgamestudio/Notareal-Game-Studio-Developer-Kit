# Legend Of Stevie — build and test steps

The DS toolchain is BlocksDS, installed without root. `docs/EMULATORS.md` ("Toolchains for rebuilding console ROMs")
has the full install. In this workspace it lives in `/tmp/bd`.

## Build the ROM

```sh
cd ds/engine/stevie3d
WONDERFUL_TOOLCHAIN=/tmp/bd \
BLOCKSDS=/tmp/bd/thirdparty/blocksds/core \
BLOCKSDSEXT=/tmp/bd/thirdparty/blocksds/external \
PATH=/tmp/bd/toolchain/gcc-arm-none-eabi/bin:/tmp/bd/bin:$PATH \
make -j8
md5sum nr_stevie3d.nds
```

The ROM is `ds/engine/stevie3d/nr_stevie3d.nds`. The ARM7 image is `ds/arm7/arm7_minimal.elf`; the Makefile names it in
`ARM7ELF`, so a change there needs a rebuild of the ARM7 first (`make` in `ds/arm7`).

## Run it in DeSmuME (headless)

```sh
cd ds
export LD_LIBRARY_PATH=/workspace/homes/<user>/libs/usr/lib/x86_64-linux-gnu
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
python3 tools/dsrun.py engine/stevie3d/nr_stevie3d.nds /tmp/run 900 --shots 60,120,400 --keys "300-660:Y"
```

`--keys "f0-f1:KEY+KEY"` presses buttons for a frame range. `--shots` saves 256 × 384 PNGs (top screen then panel).

## Read the panel without an eye

```sh
cd ds
python3 tools/readpanel.py /tmp/run_00400.png 157 "KILLS 0   SWORD 30/30"
```

Distance 0 means that exact string is on screen. Import `Panel` from another script to probe many candidates.

## Panel rows in this build

| Bottom-screen y | Text |
| --- | --- |
| 102 | `RUNNING` / `PAUSED` / `SHIELD UP` |
| 112 | `ASH HP n/max` |
| 130 | `HUSK   hp/max  state` |
| 139 | `BRUTE  hp/max  state` |
| 148 | `ARCHER hp/max  state` |
| 157 | `KILLS n   SWORD n/30` |
| 166 | the current message, or a standing hint |
| 174, 184 | the controls |


## Look / weather checks (WP-7.128)

1. Release day look: `python3 ds/tools/dsrun.py engine/stevie3d/nr_stevie3d.nds /tmp/x 260 --keys "145-149:A" --shots 239`
   and view `/tmp/x_00239.png` (top screen has sky, sun and cloud; bottom panel header shows `DAY CLEAR`).
2. TUNE page look rows are 67-69 (index 66-68) at the end of the page; a temporary build with `-DTUNE_START=66`
   opens on them, and a temporary change to `reset_game_state` / `slot_start` look modes can capture night/storm.
   Revert all temporary hooks and rebuild before shipping.
3. To test wet climbing, start near the cold slope (`START_X=170 START_Z=-190`) in storm mode; expect
   `THE WET SLOPE SLIPS - CLIMBING COSTS MORE` and stamina draining 26/s while climbing.
4. Note: the full run takes ~4 minutes for a day cycle and 45 s per AUTO weather change; use explicit modes in tests.


## Cooking checks (WP-7.129)

1. Run `python3 ds/engine/stevie3d/cook_check.py` (needs the built ELF at build/nr_stevie3d.elf and the ROM). It
   starts slot 1, walks onto MEADOW HERB and HEART BEET, cooks HEARTY STEW and SPICY SKEWER at the fire, pauses and
   reloads slot 1, opens the COOK page, eats dishes at low HP and checks regrow. Every check prints `ok`; screenshots
   go to `/tmp/stv_cook_*.png`.
2. The script writes game state through ELF symbols (`ingState`, `dishCount`, `ingT`, `px`, `pz`, `hp`, `stamina`);
   the pickups and cooking themselves use the real pad-free game path. Do the low-HP and regrow checks at a quiet
   spot away from fires, patrol posts and memories, or Ash dies and `landmarks_update` stops running.
3. Evidence shots: `shots/stevie3d_cook_page.png` (cookbook, STORM TONIC highlighted), `shots/stevie3d_cook_cooked.png`
   (COOKED SPICY SKEWER), `shots/stevie3d_cook_cold_guard.png` (COLD 90S after eating SPICY SKEWER).


## Chemistry checks (WP-7.130)

1. Run `python3 ds/engine/stevie3d/chem_check.py` (needs `build/nr_stevie3d.elf` and the ROM). It starts slot 1, checks
   the three foe hp values, charges each element stone, hits the husk with FIRE (burn tick), turns on rain and hits with
   LIGHTNING (CHAIN SHOCK to a nearby brute), does WATER then ICE (FROZEN SOLID, husk stays still), does FIRE then WIND
   (WILDFIRE spread to the brute), saves by RETURN TO MENU and reloads (SWORD WIND restored), and switches to ICE.
2. The script writes `px/pz`, weather variables, and the foe struct (positions, hp, state, status) through ELF symbols
   for setup; the swings, hits, reactions, status ticks, HUD and save run through the game. Foe struct size is 76 bytes
   with hp at 40, state 44, kind 52, guarding 56, elem 64, elemT 68, burnAcc 72.
3. Keep the brute 4-5 m from the primary for spread/chain tests (inside the 8 m reaction radius, outside the 2.6 m
   sword reach) or a blocked hit on the brute can overwrite the message with BLOCKED. Evidence shots:
   `shots/stevie3d_chem_stone.png`, `stevie3d_chem_fire_sword.png`, `stevie3d_chem_chain_shock.png`,
   `stevie3d_chem_frozen.png`, `stevie3d_chem_wildfire.png`.


## Shrine puzzle checks (WP-7.131)

1. Run `python3 ds/engine/stevie3d/shrine_check.py`. It starts slot 1, checks the sealed pad, lights shrine 1's three
   glyphs with real A swings, clears it on the pad, checks the fire-glyph refusal and FIRE sword on shrine 2, saves
   and reloads (cleared shrine + glyph progress + sword element), finishes shrine 2, checks ICE on shrine 4, then
   uses the TUNE page to bump `SHRINE STAMINA +` and lower `SHRINE GLYPHS NEEDED` and reloads.
2. `light_hit()` waits for `dur` to drop and `swT` to return to 0, because a fixed 26-cycle wait can end before the
   swing finishes when the emulator runs a frame slower. Do not use fixed waits for back-to-back swings.
3. Glyphs are drawn as crossed quads for frame pacing; if you add boxes near shrines, re-check frame pacing at the
   fire stone (-24,6) with a frame-counter delta over 65 cycles (expect about 57 game frames).


## Enemy camp checks (WP-7.132)

1. Run `python3 ds/engine/stevie3d/camp_check.py`. It starts slot 1, checks the three camps are closed, walks into
   camp 1 to check linked wake, checks the locked chest message, sets both guards' hp to 1 and kills them with real A
   swings, checks the cleared message, opens the chest for +20 max HP and checks the reward is once only, saves and
   reloads (cleared/chest flags, maxhp, guards down), then checks linked wake on camps 2 and 3.
2. Foe layout for symbol reads: 10 floats (x,z,y,yaw,t,anim,hurt,lost,guard,gcd) = 40 bytes, 6 ints (hp,state,post,
   kind,guarding,broke) at 40..63, 3 bytes (elem,camp,campSlot) at 64..66, 2 floats at 68..75; size 76.
3. Re-check frame pacing at the fire stone (-24,6) and at each camp centre after changing camp guards or props.


## Region and spin checks (WP-7.133)

1. Run `python3 ds/engine/stevie3d/region_check.py`. It starts slot 1, checks spawn region discovery, checks a long
   A hold before unlock is a heavy swing that misses a foe behind Ash, teleports through all eight regions and
   checks each banner and discovered bit, collects the eight tokens and checks the eighth unlocks the spin, checks a
   long A hold after unlock is a spin that hits the foe behind Ash (hp 100 -> 64), saves and reloads (regions,
   tokens, spin unlock, spin still hits), then opens the MAP page with the slate.
2. The emulator advances about half a game step per `cycle`; hold A for 100 cycles to pass the 0.55 s spin hold, and
   wait about 20 cycles after a teleport before a screenshot so the 10 Hz bottom-screen HUD refreshes.
3. Spin `minDot` is -1.01f: a foe directly behind Ash gives dot exactly -1.0 and strict `>` would miss it.

## TUNE row checks (WP-7.134)

1. Run `python3 ds/engine/stevie3d/tune_check.py`. It starts slot 1, opens TUNE with SELECT twice, nudges rows 69-80
   and checks each live variable, sets cook 4.0 s / regrow 80 s / dish cap 4 / timers 8,7,6,5,4 / burn 7 / camp +35 /
   shrine +30 / 2 glyphs, closes TUNE with SELECT three times, then checks cooking (`brewT` 4.0), fire status
   (7.7 s, 7 dps), camp chest (+35 max HP), shrine clear (+30 stamina) and save/reload round-trip.
2. The TUNE page runs only `combat_update`; close it back to the inventory page before testing cooking, camps or
   shrines (SELECT cycles TUNE -> MISSIONS -> COOK -> INV).
3. `chemT` is a float array: read element `e` at `sym['chemT'] + e*4`, not `rd('chemT', 'f')` (that reads index 0).

## Face art checks (WP-7.135)

1. Run `python3 ds/engine/stevie3d/face_check.py`. It grabs the title screen before the 0.45 s auto-advance, checks
   Ash/Stevie hair pixels in the title face boxes, checks empty slot cards, starts a new game, checks Old Man Steve's
   talk face, sets `ghostStage` 1 and teleports near the ghost to check Stevie's talk face, then saves as Stevie and
   checks the Stevie slot card and empty slot 2 card.
2. Emulator screenshots are 256x384 (top screen 0..191, bottom screen 192..383); add `BOT = 192` to bottom-screen
   pixel boxes. RGB15(r,g,b) appears as (r*8, g*8, b*8) in the screenshot.
3. Wait about 20 cycles after a teleport or state change before grabbing, so the 10 Hz bottom-screen HUD redraws.
4. `shots/stevie3d_face_reference.png` is rendered from `face_data.h` with PIL (8x scale, labels and palette swatches).

## Story checks (WP-7.136)

1. Run `python3 ds/engine/stevie3d/story_check.py`. It starts a new game, checks the opening card timer and
   auto-fade while moving, sets Ash's four mission flags to trigger the midpoint, teleports to the north ring,
   damages and defeats the Hollow King, advances the ending pages, saves and reloads the slot.
2. The check reads `storyFlags`, `introT`, `endingT`, `hollowState`, `hollowHp`, `hollowHpMax`, `hollowDmg`,
   `slotInfo` and `ramSlot` by symbol. `slotInfo.ending` is at offset 24 (seven ints before `frames`).
3. `ramSlot` is a 2D byte array; read the magic at `sym['ramSlot']` (SLT6 = `0x36544C53`).
4. Shots go to `shots/story_*.png`.

## Graphics checks (WP-7.137)

1. Run `python3 ds/engine/stevie3d/gfx_check.py`. It checks the title art sky/sun/foreground pixels, texture IDs,
   spawn grass tile and tree billboard green, UI background and gold frame, sword/shield icons, polygon/vertex
   budget, desert sand, ash, stone, snow, Hollow King robe/crown, hit-stop/shake/sparks, inventory icon and story
   page background.
2. The check reads `H` (193x193 s16 height grid) after starting a new game to place the player at the right height
   for each biome; `tp()` sets `py` from `H` so the camera is not left high above the ground.
3. Screenshots go to `shots/gfx_*.png`. Bottom-screen pixel boxes add `BOT = 192`.
4. If a texture looks wrong, check `glBindTexture(0, 0)` after `draw_trees()` so the tree texture does not leak
   onto the boss, player and props.

## ICW friendship checks (WP-7.138)

1. Build the release ROM with the usual BlocksDS command (`make -B BLOCKSDS=/tmp/bd/thirdparty/blocksds/core BLOCKSDSEXT=/tmp/bd/thirdparty/blocksds/external -j8`). The release ROM boots to the slot picker in DeSmuME.
2. Janice/Rhonda test build:
   `DEFINES="-DWORLD_TEST=0 -DWORLD_START_DISTRICT=8 -DWORLD_START_TALK=0 -DWORLD_START_FRIEND=4 -DWORLD_SLEEP_FORCE=1"`
   (use `WORLD_START_TALK=8` for Rhonda). Talk to the person, choose ACCEPT HER OFFER, advance the three beats;
   `dating` becomes 46 (Janice) or 26 (Rhonda) and the friendship slot rises 4 -> 6.
3. While the test build runs, read/write `love_pts`, `friend_pts`, `dating`, `money`, `club_num`, `talk_*` and
   `offer_ok` by symbol (`arm-none-eabi-nm -n build/icw.elf`). To reach the answer list directly set
   `talk_stage=1`; to complete the typewriter text press A once, then A again to continue.
4. Enemy/family states: write `love_pts[1]` or `friend_pts[26]` to -4 / 9 and set `talk_npc`, `talk_line=0`,
   `talk_stage=0`, `talk_chars=0`; wait for the talk box. Enemy shows APOLOGIZE/INSULT; family shows
   ASK FOR A TIP / ACCEPT A GIFT / INSULT THEM. Gift adds $120 and sets `club_num` bit 7; a second gift the
   same day adds nothing.
5. Home lap dance test build: `DEFINES="-DROOM_TEST=16 -DROOM_PARTNER=26 -DROOM_AT_USE=5"`; press A at THE BEDROOM
   marker; the private dance starts with no bouncer, catch or money. Family discount test build:
   `DEFINES="-DROOM_TEST=13 -DROOM_FAMILY"`; the Palomino header shows `FAMILY -25%`.
6. `alt_used` (town geometry pool usage) can be read after a `WORLD_TEST=8` boot; Ponyville used 6138 words.

## ICW NPC work checks (WP-7.139)

1. Run `python3 ds/icw_source/tools/audit_town.py`. It must print `49 NpcDefs set .work explicitly` and
   `OK: every door has clear ground and every NpcDef sets .work.` An omitted `.work` becomes 0 in C, so the
   check fails if any NpcDef lacks it.
2. Test build with `DEFINES="-D__NDS__ -D__BLOCKSDS__ -DARM9 -DROOM_TEST=4 -DROOM_FAMILY"`: Binmart (the
   first Prince Royal Plaza building) must show `CASH $120` with **no** `FAMILY -25%`; the old default made
   the jobless plaza NPCs give that discount. `ROOM_TEST=3 -DROOM_FAMILY` (Goodwill) must show `FAMILY -25%`
   because CODY now has `.work = 2`.
3. No-job tip check: build with
   `DEFINES="-D__NDS__ -D__BLOCKSDS__ -DARM9 -DWORLD_TEST=0 -DWORLD_START_DISTRICT=1 -DWORLD_START_FRIEND=9 -DWORLD_START_TALK=1 -DWORLD_START_ASK"`.
   Wait about 200 frames for the world, press DOWN four times to `ASK FOR A TIP`, then A; LENA shows the
   generic `TIP: Talk to everyone and watch the FRIEND...` line, not a workplace tip.
4. Family talk line for `.work = -1` shows the no-shop line, not `At my work ... family price`.

## ICW jobs, rentals and feature audit checks (WP-7.140)

1. Run `python3 ds/icw_source/tools/audit_town.py`. It now also checks every `K_ROOM` building points at a real
   room, `ROOMS[]` size matches its rows, all `JOB_*` tables have `JOB_COUNT` entries, every job has a
   `U_JOB` sign and a `U_SHIFT` marker, and the 6 `HOMES` names match rental building doors (room 16 flat,
   room 29 house). It should report 13 jobs, 3 apartments and 3 houses.
2. New job signs and shifts: test build with `DEFINES="-D__NDS__ -D__BLOCKSDS__ -DARM9 -DROOM_TEST=<room> -DROOM_AT_USE=<index>"`
   (press A on boot) or `-DROOM_JOB=<id>` for a shift. Sign/shift use indices: room 8 (2/3), 12 (2/3),
   27 (2/3), 28 (2/3), 13 (1/2), 14 (2/3), 21 (3/4), 25 (3/4), 26 (3/4). Job ids: AUTO 6, LAUNDRY 7,
   FARM 8, PAL 9, BELTS 10, PAWN 11, PIZZA 12. After the first A, press A again to dismiss the note before
   another action. Payday test: shift, dismiss note, set `day_no` to the payday and `clock_min=1439` in RAM,
   press A on the shift marker; the shift calls `life_advance(240)` so the day rolls and pays the banked wage.
3. Rent test: `DEFINES="... -DWORLD_TEST=0 -DWORLD_START_DISTRICT=<d> -DWORLD_START_PX=<x> -DWORLD_START_PZ=<z> -DWORLD_START_MONEY=1000"`,
   wait ~500 frames, stand at a rental door (0.1 m outside) and press A then A. Doors: Block 7 Apartments
   district 9 (-26,-14.9); Lakewood Lofts district 0 (-30,26.9); West End Apts district 10 (-28,-14.9);
   Maple St Houses district 9 (-25,14.9); House 9 district 10 (0,16.9); Creek House district 6 (17,6.9).
   Check `apartment` byte: `1 | (home_id << 1)`; home ids 0 Block 7, 1 Lakewood, 2 West End, 3 Maple St,
   4 House 9, 5 Creek. For rent due, set `day_no = life_rent_day` and `clock_min = 1439`, step ~130 frames;
   `money` falls by rent + 20 power. With too little money, `apartment` clears and the note says behind on rent.
4. House interior: `ROOM_TEST=29 -DROOM_AT_BED` sleeps to 07:00 next day; `ROOM_TEST=29 -DROOM_PARTNER=26
   -DROOM_DECOR -DROOM_AT_USE=6` shows the private dance at THE BEDROOM (nearest marker fix lets uses 1.2 m
   apart pick the right one); SELECT opens ARRANGE.
5. Geometry pool: boot each `WORLD_TEST=0 -DWORLD_START_DISTRICT=0..10` and read `alt_used`; current maximum
   is South Farm 9581 words of the 16000-word `town_geom_pool`.

## Tony Soprano cut scenes and face wrap checks (WP-7.141)

1. Faces offline: `python3 ds/tools/gen_skate_faces.py` rewrites `ds/engine/skate3d/source/skate_faces.h` from the
   five PNGs in `ds/engine/skate3d/refs/faces/` (Tony, Junior, Paulie, Chris, Vito); a quick check decodes
   `SKFACE_0..4` back to 64x64 and crops rows 11..57 / cols 17..47 for the portrait.
2. Build DS: from `ds/engine/skate3d` run `make` with the BlocksDS toolchain, then `node tools/build_soprano.js`
   from `ds/` (writes `artifacts/tony_soprano_pro_skater/glorified_crew.nds`).
3. Cut scenes in DeSmuME (`ds/tools/dsrun.py`; needs `LD_LIBRARY_PATH` to the host GL/glib libs): either build
   with `#define CS_TEST <1..4>` and shoot frames ~380/850/1100 for each level, or run the release ROM with keys
   `1000-1005:START,1300-1305:START,1600-1602:A` (slot picker -> menu -> North Caldwell cut scene), A to advance
   and B to skip into play. Bottom cards show `1/4..4/4`, portraits and the speaker names.
4. Run `node ds/tests/test_rom_markers.js`; the DS skate ROMs must contain `B: SKIP SCENE` and the cut scene lines.

## Tony Soprano trick callout and spin checks (WP-7.142)

1. Build DS from `ds/engine/skate3d` with the BlocksDS toolchain, then `node tools/build_soprano.js` from `ds/`;
   the DS ROM must contain `BANKED!`, `COMBO LOST` and the combo/banked format strings.
2. Debug drive: in `ds/engine/skate3d` remove `build/nr_skate3d/source/skate3d.c.o` and run `make` with
   `DEFINES="-DSK_DBG -DSK_QUICK"`; copy the ROM and ELF. One `emu.cycle` is about half a game frame, so hold keys
   for 4 cycles (2 game frames): Y starts KICKFLIP; a fresh Y at `air_t >= 6` and `>= 12` gives DOUBLE and TRIPLE;
   DOWN+Y starts HEELFLIP; LEFT+Y starts POP SHOVE-IT; B then held A starts INDY. Read `call_name`, `call_pts`,
   `call_t`, `call_bank`, `spin_acc` and `air_last` from the ELF symbols through `skatebot.Bot`; force a bail with
   `sy 0.005`, `vy -0.02` just after a flat flip. Delete the object and rebuild without `DEFINES` for release.
3. Release flow: `ds/tools/dsrun.py` with keys
   `1000-1006:START,1300-1306:START,1600-1606:A,2200-2206:B,2960-3200:LEFT,3260-3272:Y` and shots around
   3000 (BANKED!) and 3272/3300 (KICKFLIP callout). Shots are about a game frame behind the state.
4. Run `node ds/tests/test_rom_markers.js` and `node ds/tests/test_skate_levels.js`.

## Tony Soprano cut scene photo and hair checks (WP-7.143)

1. Regenerate: `python3 ds/tools/gen_skate_faces.py` (from the repo root) writes `source/skate_faces.h`; check
   `SKFACE_W 128`, `SKPORTRAIT_W 92`, five `SKFACE_n[16384]` and five `SKPORTRAIT_n[8464]` arrays.
2. Build DS from `ds/engine/skate3d` with BlocksDS, then `node tools/build_soprano.js` from `ds/`; the release ROM
   grows to about 809 KB (the 128x128 wraps add 160 KB of texture data and the portraits 85 KB).
3. Cut scenes: build with `DEFINES="-DCS_TEST=1"` .. `4` (delete `build/nr_skate3d/source/skate3d.c.o` first) and
   run `ds/tools/dsrun.py` for 900-1400 frames with shots at 500 (friend line 1/4), 750 (line 2/4) and 1100 (Tony
   3/4); the bottom card must show the photo portrait and the 3D actors must show the new hair. Rebuild without
   `DEFINES` for release.
4. Run `node ds/tests/test_skate_levels.js` (two WP-7.143 checks) and `node ds/tests/test_rom_markers.js`.

## Tony Soprano Bada Bing dancer checks (WP-7.144)

1. Build DS from `ds/engine/skate3d` with BlocksDS, then `node tools/build_soprano.js` from `ds/`; the release ROM
   is 811,396 B (the four full dancer models add about 2 KB over WP-7.143).
2. Run level 3 (Bada Bing) with `ds/engine/skate3d/build/nr_skate3d.elf` and the release ROM: start with
   `skatebot.Bot.start_game(level=2)`, tap `B` to skip the cut scene, wait until `cs_play == 0 && scene == 0 &&
   timer > 0`, then `place(-12, 12, 0, 0)`. Read `DN` (each `Dancer` is 6 floats + int = 28 bytes) to check that
   dancer 0 follows the player's right side and dancers 1..3 follow the dancer before them; they should arc around
   the centre ramp, stop and dance in a line, and walk at about 0.03 m/frame.
3. Shots `ds/artifacts/tony_soprano_pro_skater/screens/tony_bada_bing_dancers_walk.png`,
   `tony_bada_bing_dancers_dance.png`, `tony_bada_bing_dancers_dance2.png`.
4. Run `node ds/tests/test_skate_levels.js` (two WP-7.144 checks) and `node ds/tests/test_rom_markers.js`.

## Tony Soprano clean trick callout checks (WP-7.145)

1. Build DS from `ds/engine/skate3d` with BlocksDS, then `node tools/build_soprano.js` from `ds/`; the release ROM
   is still 811,396 B (the callout panel and BANKED strings are gone, the drop-shadow glyph pass adds a little code).
2. In DeSmuME with `ds/engine/skate3d/build/nr_skate3d.elf` and the release ROM: start level 1, wait for
   `cs_play == 0 && scene == 0 && timer > 0`, `place(0, 14, 0, 0.18)`, tap `B` then `Y`; read `call_name`,
   `call_bank`, `combo_n` and `score` each frame. `call_name` must never be `BANKED!`, `call_bank` must stay 0 for
   tricks and go 2 only on a bail, and the score must still rise when the combo banks (840 in the check run).
3. Shot `ds/artifacts/tony_soprano_pro_skater/screens/tony_trick_callout_transparent.png` shows the move name and
   combo line directly over the pavement, with no dark panel.
4. Run `node ds/tests/test_skate_levels.js` (one WP-7.145 check) and `node ds/tests/test_rom_markers.js`.

## 2026-12-17: Tony Soprano two-storey mall checks (WP-7.146)

1. Build the engine and release ROM: `cd ds/engine/skate3d` with
   `WONDERFUL_TOOLCHAIN=/tmp/bd PATH=/tmp/bd/bin:/tmp/bd/toolchain/gcc-arm-none-eabi/bin:$PATH`, run `make
   BLOCKSDS=/tmp/bd/thirdparty/blocksds/core BLOCKSDSEXT=/tmp/bd/thirdparty/blocksds/external -j8`, then from the
   repo root `node ds/tools/build_soprano.js`. Release `glorified_crew.nds` 818,564 B md5
   `45cc53fc34378a284afa1737cb65d6fc`; template `nr_skate3d.nds` 818,564 B md5
   `0660ea2717a15eb0aecac1a2b1c8395f`.
2. Headless DeSmuME probe (skatebot, level 4): `is_mall 1 AX 38 AZ 34 nXB 21 nXW 6`; `g_mark` geometry is about
   9760 words and the total draw is lighter than the old room. Rolling off the left deck at z 12 with `spd 0.22`
   lands at x -1.15 with `call_name 'BALCONY GAP'`, `combo_pts 1500`, `combo_n 1`, then banks +1500; an ollie in
   place on the deck lands `PERFECT LANDING` only. The escalator at x -12.8 from z 21.5 reaches y 3.2 at z 9.76
   with `air 0`; the shop wall stops the skater at x 14.01; shopper 0 walks z 2.81 -> 1.66.
3. Shots `ds/artifacts/tony_soprano_pro_skater/screens/tony_mall_concourse.png`, `_storefronts.png`,
   `_escalators.png`, `_upper_balcony.png`, `_food_court.png`, `_shopper_ground.png`, `_shopper_upper.png`,
   `_balcony_gap.png` (shows the `BALCONY GAP +1500` / `COMBO 1500 x 1 = 1500` overlay).
4. Run `node ds/tests/test_skate_levels.js` (5 new WP-7.146 checks), `node ds/tests/test_rom_markers.js`,
   `node ds/tests/test_fixes.js`, `node ds/tests/test_knowledge.js`, `node ds/tests/test_packfile.js`.

## 2026-12-17: Legend of Stevie cutscene and touch checks (WP-7.147)

1. Build: `cd ds/engine/stevie3d && export WONDERFUL_TOOLCHAIN=/tmp/bd PATH=/tmp/bd/bin:/tmp/bd/toolchain/gcc-arm-none-eabi/bin:$PATH && make BLOCKSDS=/tmp/bd/thirdparty/blocksds/core BLOCKSDSEXT=/tmp/bd/thirdparty/blocksds/external -j8`.
   Release `nr_stevie3d.nds` 490,372 B md5 `b33aa162c481211da610294241319cef`.
2. Headless DeSmuME: `intro_check.py` taps slot 1 with `emu.input.touch_set_pos(120, 114)`, checks `cutMode 1`,
   pages 0..5, tap turn, intro flag, `dbgGoalX/Z` (2,16 then 4,11 after slate), touch TUNE/MAP/INV tabs, CLOSE,
   pause row RETURN TO MENU, reload with no cutscene and midpoint `cutMode 2`; `story_check.py` checks the story
   flow with cutscene advance/skip; gfx, face, tune, cook, chem, region, shrine and camp checks skip the cutscene
   with `if rd('cutMode') != 0: press('B'); cycles(4)`. `region_check.py` holds A for 8 cycles after long holds
   so the key-release poll catches up.
3. Shots `shots/stevie3d_intro_plateau.png`, `stevie3d_intro_steve.png`, `stevie3d_intro_controls.png`,
   `stevie3d_goal_arrow.png`, `stevie3d_cut_midpoint.png`, `stevie3d_touch_tune.png`, `stevie3d_touch_map.png`,
   `stevie3d_touch_pause.png`, `story_intro.png`, `story_midpoint.png`.
4. Run `node ds/tests/test_rom_markers.js` (Legend of Stevie markers added), `node ds/tests/test_fixes.js`,
   `node ds/tests/test_knowledge.js`, `node ds/tests/test_packfile.js`.
