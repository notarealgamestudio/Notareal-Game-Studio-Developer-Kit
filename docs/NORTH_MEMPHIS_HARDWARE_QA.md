# North Memphis hardware and sound QA checklist

Date: 2027-01-02. This is the owner checklist for the North Memphis release ROM on the
Anbernic RG DS Plus. Emulator checks do not replace a real device check.

## ROM to copy

- Release ROM (MS-34E, display-list safety fix): `ds/artifacts/memphis_sigil/north_memphis_ms34d.nds`
- Same file with the usual name: `ds/artifacts/memphis_sigil/north_memphis.nds`
- Download copies: `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - North Memphis MS34E.nds` (new name, use this one on the device) and `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - North Memphis.nds`
- Record the final size and md5 from the build report or `md5sum` before copying.
- Release build: 1,318,512 bytes, md5 `fb452b2b99d706c924951ac08a6f9d3d`. All five copies match:
  `ds/engine/northmemphis/nr_northmemphis.nds`, both artifact copies and both download copies above.
- Build stamp: the loading card shows `MS-34E` and the title card footer ends with `MS-34E`. If neither shows, the device is running an old file or an old save state, not this build.

## Open it on the RG DS Plus

1. Connect the RG DS Plus by USB or remove its SD card. Copy `Memphis Sigil - North Memphis MS34E.nds` into the device's `roms/NDS` folder.
2. Start RetroArch. Use **Load Content** and pick `Memphis Sigil - North Memphis MS34E.nds` from `roms/NDS`.
3. Pick the **DraStic** core when RetroArch asks for a core.
4. If the emulator offers to resume a save state or "Continue", choose a fresh start instead: close the content, then load the ROM again. An old save state skips the boot and the film.
5. On the title card check the footer reads `NOTAREAL GAME STUDIO  MS-34E`. If it does not, the device is running an old copy or an old save state.
6. Do not rename the ROM inside the folder unless RetroArch still finds it. Keep the `.nds` extension.
7. Use the touch screen for the bottom panel (map, prompts, studio controls). Use the D-pad and buttons for play.
8. Saves use three slots. Check that the save survives a full app exit and a new boot.

## Controls to check

| Input | Street | Driving | Studio |
|---|---|---|---|
| D-pad | Walk and turn the camera | Gas, brake and steer | Menus |
| A | Talk, enter, confirm, save | Step out of the car | Confirm and press buttons |
| B | Run, cancel, leave a menu | Cancel menu | Back to street |
| X | Reload the gun | Reload / menu back | Play or stop the song |
| L | Switch weapon / next radio station | Next radio station | Change page |
| R | Fire / hold on a fresh body to record | Fire a drive-by | — |
| START | Pause menu (save/load/radio/quit) | Pause menu | Back to street |
| Touch | Bottom-screen map and prompts | Bottom-screen panel | Bottom-screen controls |

## Pass/fail checklist

Fill in Pass, Fail or Notes for the real device. Mark anything you could not hear or feel as Not checked.

| Area | What to check | Result | Notes |
|---|---|---|---|
| Boot mark | No keys: NOTAREAL studio mark shows for about one to two seconds, then the title or game appears. A, START or touch skips it. | | |
| Opening film | After the NOTAREAL mark the bottom card reads `LOADING THE OPENING FILM...` / `MS-34E` for about three seconds, then the five-beat film plays: armed robbery, drive-by, dancer and money toss, pimp suit with the crew on the street, pistol to camera with a flash that fades to the title. The first two seconds of the film ignore all buttons and taps, so pressing through the loading card cannot skip it; a fresh START/A/B/touch press after that skips to the title. Check the motion reads clearly and the film is not slow on the device. | | |
| Title and start | Title shows cleanly; START enters SMOKEY CITY without a crash or frozen screen. | | |
| World loop | Walk 20 steps, turn the camera, open the map, wait 30 seconds. No freeze or garbled screen. | | |
| Streets and venues | Clear signs and centred doors at CRYSTAL PALACE, THE PALOMINO, DICE HOUSE, POKER ROOM, JUKE JOINT, TAPE LAB, CORNER STORE. | | |
| New districts | Reach WHITEHAVEN - FOUR CORNERS, RIVERSIDE and THE PYRAMID by road; no road loops back into itself. | | |
| NPC talk | Walk up to a person: `A: TALK TO <NAME>` shows. A opens the talk; `WHAT NEXT?` gives progress and club directions. | | |
| Story loop | Kill a producer, hold R on the fresh body, press at the TAPE LAB, sell on the corner. Master count rises. | | |
| All eight masters | Check every district has its producer and all eight tape names can be captured. | | |
| Final night | With 8/8 masters, the warehouse night opens. Both burn and keep choices finish and change the street. | | |
| First job | The first job teaches kill, record, press and sell with clear steps, fail/retry and a payout card. | | |
| Clubs and games | CRYSTAL PALACE, JUKE JOINT and THE PALOMINO open and run; dice and poker open and take bets. | | |
| Strip club dance | In THE PALOMINO private room pay for RONDA, hold A/X through all six moves: at move 3/6 the top comes off and the top screen keeps drawing the room and dancer (no black screen). Press B, choose another dance, leave and come back, and do the same with MARIAH. The game keeps playing and the street draws after leaving. | | |
| Driving | Gas, brake, steer, handbrake feel stable; traffic and parked cars collide; cars do not pass through the map edge. | | |
| Combat | Gun is visible in the player's hand; shots, hits, reload and weapon switch read clearly; police react. | | |
| Studio timing | Open the TAPE LAB studio, play a 132 BPM song for 30 seconds beside a metronome or tap count. Tempo stays steady when the room is on screen. | | |
| Studio pages | Bottom-screen studio pages have clear groups and large buttons; every old tool is still reachable. | | |
| Audio by ear | Boot mark, title, street music, radio, gun, cars, doors, clubs and studio playback have no loud crackle, silence or cut-out. Check both speakers and headphones. | | |
| Save and reload | Pause > SAVE GAME > active slot. Quit to title or turn off the device. Boot again and load: cash, district, masters, FEAR and pimping state return. | | |
| Frame feel | Try the game at the device's 30, 45 and 60 fps limits if available. Controls and studio tempo stay usable. | | |
| Touch | Bottom-screen taps hit the intended button; no tap is lost after releasing the pen. | | |
| Long run | Play for 10 minutes across two districts, open the studio and return to the street. No crash or memory error. | | |

## Verified in emulator and still open

- Headless DeSmuME checks: `bash ds/tests/run_north_release_checks.sh` runs the release probe, node tests and screenshot capture.
- Release probe (`--strict`): 11 PASS, 0 FAIL. It checks the NOTAREAL boot mark, title, SMOKEY CITY start, 600-frame world loop, pause-menu save/load of cash and of ending/show-night/guided-job progress, plus district, master-tape, ending, studio-timing and feature content.
- Opening film probe (`ds/tests/north_intro_probe.py`): 18 PASS, 0 FAIL plus three child runs (START-skip after the first two seconds, START held from the boot LOADING card, START mashed through the boot LOADING card) 1 PASS, 0 FAIL each. It captures and checks the five beats, the pistol shot, the white flash, the fade, the title, the skip path, and that presses from the boot LOADING card do not skip the film; screenshots are `ds/artifacts/memphis_sigil/screens/intro_*.png` (loading card `intro_00_loading_card.png`, title footer `intro_09_title.png`).
- Strip club memory fix (MS-34D numbers, kept in MS-34E): headless DeSmuME on the real path boot -> film -> title -> Frayser -> Palomino room 13 -> private room: display-list pool 127,406 words at the pick screen, +3,252 words once per dancer at the topless move (Ronda 130,658, Mariah 133,910), +0 on repeat dances and room returns, tex_fail 0, no empty list pointers, top screen drawn through all six moves; a forced near-full pool test shows a truncated torso list becomes the safe no-op list and the game keeps running. Not verified on the device.
- Display-list safety guards (MS-34E): headless DeSmuME title-screen symbol check forces the street player look to rebuild through style 0 -> 1 -> pimp suit -> 2 -> 0: the far look takes 2,361 / 3,505 / 2,361 / 2,361 / 2,361 words in its own `player_pool[8000]` (list pointer equal to `player_pool` every time), the shared display-list pool stays flat at 45,568 words across every rebuild, and the face texture id swaps 13/12/13/12/13 with tex_fail 0 (the old texture is deleted, the free id is reused). `rec_end()` now returns the no-op list unless a list has at least one command, and all 25 draw calls go through `dl_draw()`, which skips a NULL pointer or a list with `list[0] == 0`. Not verified on the device.
- Other headless runs on the release ROM: `north_nightlife_probe.py` PASS 20/0; `north_replan_probe.py` RESULT: MS-29 OK 71/0. Editor and kit tests pass (36/0 and 50/0).
- Emulator checks can show boot, title, world loop, save/reload, symbols, district names, 8-master content, endings and studio timing code. They cannot prove real speaker sound, real button feel, touch-panel accuracy, SD-card saving or RG DS Plus frame rate.
- Audio by ear and the RG DS Plus device run are **not verified** until the owner fills the table above.
- If the touch screen or save fails, note the exact step and the screen shown; that is the first thing to fix.
