# CONVENIENCE STORE DS - Notareal Game Studio (DS)

Current 23 December build (WP-7.165, hardware 3D overhaul): 559,728 B, md5 `b154fb6103805ef1442ab4ed4effc57f`.
Engine `ds/engine/storeds` (BlocksDS, DS 3D hardware top screen + mode-5 256x192 bitmap bottom screen, ARM9 `-marm`, kit ARM7 sound/touch mailbox).

A new Nintendo DS game built from the **Convenience Store 64** engine core and its Lakewood, WA world, driven by the **complete
Game Boy story**: 13 chapters, 31 beats and three endings (`store_story.h` generated from the GB dialogue), the 5 N64 songs
converted to DS PSG music, the 80x64 Lakewood world, day/night, radar, driveable traffic, police stars, shop interiors, Quick
Mart register / thief catching and the virtual Set / loft / hotel rooms.

## Hardware 3D overhaul (23 December, WP-7.165)
The old 128x96 software rasteriser (doubled to the top screen) is gone from the DS build. The town is now drawn by the DS 3D
engine with libnds GL, the same technique as the ICW open world, at the full native 256x192:
- **Top screen = mode 0 (pure 3D).** Paletted hardware textures generated from the painted art by `tools/gen_ds_art.py`
  (`data/ground_a.bin` 256x256 8bpp atlas of 16 ground tiles, `data/ground_b.bin` 256x128 8bpp atlas of 6 extra tiles,
  `data/facade.bin` 12 storefronts 128x64 8bpp, `data/sign.bin` 12 shop signs 128x32 4bpp, `data/house.bin` 4 house fronts
  128x64 4bpp). Textured ground cells, 11 box buildings with textured storefront bays / doors / signs / upper windows (lit
  at night), 27 gable-roofed houses, 3D trees, fences, benches, lamps, stands, the player / pedestrians / cars from the
  existing cuboid models, crash particles, the story beacon, third- or first-person follow camera (X) and hardware fog to the
  horizon colour of the time of day.
- **Bottom screen = mode 5 bitmap panel** (same idea as ICW): title menu, clock, day, cash, health, objective, phone text,
  big radar map, story dialog, pause and touch buttons (D-pad, L RUN, R CAR, ST PAUSE, A USE, B HIT, X VIEW, Y RUN?).
  The panel and map are cached and only repainted when their content changes (blinks still tick).
- **Speed pass** (profiled with the DS timer 0 inside the emulator, see `dbg_pt_*` symbols): camera-relative vertices and a
  single frustum-culled ground pass, per-distance level of detail for pedestrians and cars, texture-bind tracking, panel
  cache with DMA copy. At the busiest street view the frame went from 6.6 to ~2.1 vblanks (about 28-30 frames/s in the
  emulator timer; the old software renderer was about 4 vblanks/frame at 128x96).
- **Kept as before:** story, beats, endings, save (EEPROM/SD/RAM), music, Quick Mart MH produce, Holo Hits arcade cabinets
  (drawn full-screen on the bottom screen), pause, touch controls. The PC host path (`tools/host.c`, old software code
  without `STORE_DS_GL`) still compiles.

## Borrowed from earlier games (DS convenience extras)
- **Moonlight Holler**: in **Quick Mart** (room 1), stand at the left produce corner (`ix < 2, iz > 7.2`) and press **X**
  to sell Moonlight Holler produce for **+$3 once per game day** (saved).
- **Holo Hits arcade** (room 11): press **B** to open the cabinet menu; all three games from the earlier DS titles are
  playable and share saved high scores:
  1. **Viper Bros** - platformer (D-pad run, A jump, B tail shot),
  2. **Pillman** - dot maze (D-pad move, eat every dot),
  3. **Last Daydream** - dream RPG (D-pad walk, A confirm in battles).
  START returns to the cabinet menu, B leaves back to the store and saves.
- **ICW / maker2d platform bits**: kit ARM7 mailbox audio/input (`ds/arm7/arm7_minimal.elf`), snd.c PSG sound,
  base-bottom-screen panel and touch layout, EEPROM chip -> SD file -> RAM mirror save pattern, libnds GL setup.

## Save
EEPROM type 1/2/3 (probed; same code as the maker/ICW engines), else `/convenience_store_ds.sav` on SD, else RAM mirror.
Saves are written on leaving the arcade, on story beats and on pause exit; the title shows CONTINUE when a beat > 0 save exists.

## Controls
Physical: D-pad UP/DOWN walk (forward/back), LEFT/RIGHT turn or steer, hold L run, A talk / door / gas / jump, B
punch / tackle / brake / arcade menu, X view / MH produce, Y handbrake / run, R enter/leave car, START pause.
Touch (bottom screen): D-pad, L RUN, R CAR, ST PAUSE, A USE, B HIT, X VIEW, Y RUN?; title big TAP HERE / CONTINUE and B NEW.

## Verified in headless DeSmuME on this ROM (`ds/tests/store_ds_probe.py`, 38/38 PASS)
Boot title in 81 vblanks / 28 rendered frames (well under 2 s), both screens drawn, title music playing; touch START ->
chapter card -> A skip -> intro dialog -> done and beat 1; physical UP walks, touch D-pad UP walks; Quick Mart door prompt
and A entry, interior with dialog cleared, X produce pays +$3 and refuses a second time the same day; Holo Hits door and A
entry, B opens the cabinet menu; Viper Bros starts/runs/START->menu, Pillman selected/starts/runs/START->menu, Last
Daydream selected/starts/runs/START->menu, B returns to room 11 and writes the save (RAM mirror); START pauses/resumes;
touch START pauses; touch A accepted; reload title and CONTINUE restore beat/cash (the probe re-seeds the stored SaveRec
after reset because headless DeSmuME's ROM reports no usable cartridge chip to libnds; the chip/SD writer is the same code
as maker2d/ICW and was **not** verified on a real cart or DraStic).

Tour script `ds/tests/store_ds_tour.py` (teleports through Lakewood, day and night, prints the timer profile):
frame rate 0.46 frames/vblank (~2.1 vblanks per frame) on the street and road views; shots `screens/18`..`22`.
Host story bot (`tools/host.c`, old software path): builds with host gcc; `ST_BOT=1 ST_PICK=0` started and walked the
story to beat 4 within a 120 s timeout (the full 31-beat run takes longer and was not repeated this session).
Shots: `screens/01_title.png` ... `screens/17_continue.png` (probe: 3D Quick Mart title, chapter card, dialog, walk, Quick
Mart interior, MH produce, Holo Hits, arcade menu, all 3 cabinets, pause, CONTINUE) and `screens/18_road_east.png` ...
`screens/22_day_meadow.png` (road, houses, lake park, night storefront, noon meadow).

## NOT verified
- Real hardware (RG DS Plus, DraStic, DSi/3DS): not booted here. Sound is PSG via the ARM7 mailbox and was not checked by ear.
- Real-pad full run: not hand-played; only the probe plus the tour script.
- Frame rate on hardware: measured only with the DS timer 0 inside headless DeSmuME (~2.1 vblanks/frame at the busiest
  street view); the RG DS Plus was not measured.
- Cartridge EEPROM/SD save persistence across a real power cycle (see Save / Verified above).
- Horizon: ground is drawn out to 54 m and blends into the horizon colour through the fog colour; the flat-colour sky has no
  painted gradient, clouds or Mount Rainier (the old software sky was not ported to the 3D screen).

`source/` is the complete engine copy (C, BlocksDS, `source/st_gl.h` + `source/st_gl_scene.h` are the new 3D layer,
`data/` holds the generated texture binaries, `tools/gen_ds_art.py` regenerates them) and `tools/` has the PC host/bot
(`host.c`). Probes: `ds/tests/store_ds_probe.py`, `ds/tests/store_ds_tour.py`.
