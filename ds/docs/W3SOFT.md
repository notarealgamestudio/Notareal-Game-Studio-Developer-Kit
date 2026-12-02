# 3D worlds on N64 and PlayStation (engine/w3soft)

One C core (`source/w3core.c`) runs the sandbox, warfare and wasteland games on both consoles. It reads the same W3DW world data as the DS engine
(boxes, ramps, enemies, pickups, weapons, physics numbers), so the game plays the same on DS, N64, PlayStation and PC.

- Renderer: software, integer projection, flat-shaded boxes in painter's order into a 160x96 buffer, doubled to 320x192. Bottom 48 lines = HUD (objective, health, ammo, minimap).
- N64: `n64/` (libdragon, custom IPL3, NOTAREAL logo first). World data is little-endian, so it is copied and byte-swapped at load.
- PlayStation: `psx/` (PSn00bSDK, PS-EXE). The R3000 has no FPU and the cross-compiler's float helpers use FPU instructions, so `psx/nr_softfloat.c`
  provides integer-only IEEE single-precision add/sub/mul/div/compare/convert (checked bit-exact against hardware floats over 2M random cases).
- Controls: N64 D-pad / stick move, L/R and C-left/right turn, A jump, B or Z fire, C-down reload, C-up third person, Start weapon switch.
  PlayStation D-pad move, L1/R1 turn, Cross jump, Square or R2 fire, Circle reload, Triangle third person, Select/Start weapon switch.
- Studio: Export ROM with the console set to Nintendo 64 or PlayStation and any 3D template (platformer_3d, open_world_3d, military_shooter, shooter_tps, survival_rpg).
- Build: N64 `cd engine/w3soft/n64 && N64_INST=/opt/libdragon PATH=$N64_INST/bin:$PATH make`; PSX `cmake -S engine/w3soft/psx -B build` with the PSn00bSDK toolchain file, then `cmake --build`. Copy the outputs to `engine/w3soft/nr_w3soft_n64.z64` and `nr_w3soft_psx.exe` (the editor build embeds those).
- Tests: `python3 tests/w3soft_rom_e2e.py` (18 checks in the N64 and PCSX emulators), `python3 tests/w3soft_editor_e2e.py`, `node tests/test_world3d.js`.

## Known limits
- Not run on real N64 / PlayStation hardware. On PlayStation the soft-float maths will be slow on big worlds; expect a low frame rate there.
- Painter's-order sorting by box centre: long walls can occasionally draw in the wrong order. No textures, no jeep / dialogue / store, no music.
- Sound is two square voices plus a noise burst (N64) or SPU squares (PlayStation); not checked by ear.

## Store mode (N64 / PlayStation): CONVENIENCE STORE 64
`store3d` is a fourth mode (3) of this engine (`source/w3store.h`, `source/w3storehud.h`). The shop, street, shelves, parked cars and lamp posts are the same boxes the PC / Xbox game uses (`NRStore.world()`), packed by `kit/nrworld3d.js`; shelf stand spots, back-room piles, register, queue, door, cashier zone, Gus and Mack are entities (types 9-17). Shift settings live in the header pad fields (shift seconds, goal, wallet, till, hours, thief rate, flags), and **flag bit 3 of `pad2[2]` turns on the story mode**: a title screen, the Mission 1 brief, the objective chain, the scripted fourth thief, the car accident and the Dr. Vane scenes.

**In the game:** story mode opens on the CONVENIENCE STORE 64 title screen, then the brief; walk in to clock in, stock a shelf, mop the spill, ring up a customer, catch three thieves, then the fourth thief shops and bolts - he cannot be tackled inside, so follow him into the road where a car hits him. Two letterboxed cutscenes follow (the accident, then Dr. Vane's office) and the mission completes. Free play continues with the open shift: shelves empty out, customers queue and wait, change is counted (up/down $1, left/right 5c, hold R for 25c), spills appear and customers slip on them, a masked robber takes the till once per shift, Ol' Gus and Mack trade tips and gear on the street, the clock runs and pay goes to the wallet at the end.

Without the story flag the mode is exactly the old open shift sandbox (`mission: false`, the Quick Mart presets).

**Reduced compared with the master handoff:** no city districts, traffic, crash damage, driving missions (a driveable Cruise-style car does exist in the street, see w3car.h), pedestrians outside the store, stealth, police, radio, missions 2-12 or the two endings; cutscenes are text pages over the live scene, not animated cameras; characters are the engine's block people. See `docs/CONVENIENCE_STORE_64.md` for the item-by-item status.

Tests: `tests/w3soft_store_host.py` (13 host checks: clock-in, register, stocking, Gus, Mack, thief caught / escaping, mopping, robber, shift end), `tests/w3soft_mission1_host.py` (9 host checks: title wait, ordered story chain, three thieves then the fourth, the accident and both cutscenes, mission complete, sandbox unaffected), `tests/w3soft_rom_e2e.py` (boots the store ROM in the N64 and PCSX emulators), `tests/w3soft_editor_e2e.py` (job sim exports on both consoles). The N64 ROM has been rebuilt with the story mode (libdragon preview + the prebuilt mips64-elf toolchain; byte-identical on a clean rebuild) but was not booted here - run `tests/w3soft_rom_e2e.py` where the emulator cores exist.
