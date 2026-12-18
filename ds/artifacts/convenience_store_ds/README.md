# CONVENIENCE STORE DS - Notareal Game Studio (DS)

Current 18 December build (WP-7.153): 1,993,092 B, md5 `677464ccd3c88df8184293896ca6d3c2`.
Engine `ds/engine/storeds` (BlocksDS, mode-5 256x192 bitmap on both screens, ARM9 `-marm`, kit ARM7 sound/touch mailbox).

A new Nintendo DS game built from the **Convenience Store 64** engine core and its **painterly Lakewood, WA look**, driven by the
**complete Game Boy story**: 13 chapters, 31 beats and three endings (`store_story.h` generated from the GB dialogue), the 5
N64 songs converted to DS PSG music, the 80x64 Lakewood world with Mount Rainier sky, day/night, glow, radar, driveable
traffic, police stars, shop interiors, Quick Mart register / thief catching and the virtual Set / loft / hotel rooms.
Both screens are drawn every frame from the same core: top screen 3D world (128x96 buffer doubled) or interior, bottom
screen live panel with the big map, clock, cash, health, objective, phone and touch controls (D-pad, L/R, START, A/B/X/Y).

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
  base-bottom-screen panel and touch layout, EEPROM chip -> SD file -> RAM mirror save pattern.

## Save
EEPROM type 1/2/3 (probed; same code as the maker/ICW engines), else `/convenience_store_ds.sav` on SD, else RAM mirror.
Saves are written on leaving the arcade, on story beats and on pause exit; the title shows CONTINUE when a beat > 0 save exists.

## Controls
Physical: D-pad UP/DOWN walk (forward/back), LEFT/RIGHT turn or steer, hold L run, A talk / door / gas / jump, B
punch / tackle / brake / arcade menu, X view / MH produce, Y handbrake / run, R enter/leave car, START pause.
Touch (bottom screen): D-pad, L RUN, R CAR, ST PAUSE, A USE, B HIT, X VIEW, Y RUN?; title big TAP HERE / CONTINUE and B NEW.

## Verified in headless DeSmuME on this ROM (`ds/tests/store_ds_probe.py`, 38/38 PASS)
Boot title in 82 vblanks / 13 rendered frames (well under 2 s), both screens drawn (non-black extrema), title music playing;
touch START -> chapter card -> A skip -> intro dialog -> done and beat 1; physical UP walks, touch D-pad UP walks; Quick Mart
door prompt and A entry, interior with dialog cleared, X produce pays +$3 and refuses a second time the same day; Holo Hits
door and A entry, B opens the cabinet menu; Viper Bros starts/runs/START->menu, Pillman selected/starts/runs/START->menu,
Last Daydream selected/starts/runs/START->menu, B returns to room 11 and writes the save (RAM mirror); START pauses/resumes;
touch START pauses; touch A accepted; reload title and CONTINUE restore beat/cash (the probe re-seeds the stored SaveRec
after reset because headless DeSmuME's ROM reports no usable cartridge chip to libnds; the chip/SD writer is the same code
as maker2d/ICW and was **not** verified on a real cart or DraStic).
Host story bot (`tools/host.c`): `ST_BOT=1 ST_PICK=0,1,2` each log all 31 beats and reach the ending (GS_END).
Shots: `screens/01_title.png` ... `screens/17_continue.png` (title, chapter card, dialog, walk, Quick Mart, MH produce,
Holo Hits, arcade menu, all 3 cabinets, pause, CONTINUE title and restored play).

## NOT verified
- Real hardware (RG DS Plus, DraStic, DSi/3DS): not booted. Sound is PSG via the ARM7 mailbox and was not checked by ear.
- Real-pad full run: not hand-played; only the probe plus host bot.
- Frame rate on hardware: headless emulator shows ~4 vblanks per world frame after the ARM9 fixed-point rewrite
  (`-marm`, 128x96 world buffer, fixed-point wall fill, frustum culling, panel/dma skip); not measured on a DS.
- Cartridge EEPROM/SD save persistence across a real power cycle (see Save / Verified above).

`source/` is the complete engine copy (C, BlocksDS) and `tools/` has the PC host/bot (`host.c`). Probe: `ds/tests/store_ds_probe.py`.
