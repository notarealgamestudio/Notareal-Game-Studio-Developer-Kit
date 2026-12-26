# CONVENIENCE STORE DS

Engine: `ds/engine/storeds` (BlocksDS). Artifact: `ds/artifacts/convenience_store_ds/Convenience Store DS.nds`
(646,768 B, md5 `b398680f0f9d61c60c37f1ba1592a493`). WP-7.153, WP-7.167 (DS hardware 3D), WP-7.166 (art polish),
WP-7.172 (NOTAREAL boot logo + in-game save).

## Boot logo and in-game save (26 December, WP-7.172)
- **NOTAREAL boot mark** (`main.c` `boot_logo()`): the shared `data/studio_logop.bin` (49,664 B, the same image as
  Friendship Bracelets and North Memphis) is drawn on the lower-screen bitmap (bottom screen in the 3D build; the 3D top
  screen stays dark) for 30 frames with a fade-in. A, START or touch skips it. Headless DeSmuME: logo at frame 40, title
  first frame at vblank 93, frame 120 is the title; START skips to the title at vblank 43.
- **In-game save** (`store_game.h` pause menu): START pauses to **RESUME / SAVE GAME / EXIT TO TITLE** (D-pad, A, START/B,
  and touch row taps on the lower screen). SAVE GAME writes the save anywhere and shows `SAVED TO CART CHIP` /
  `SAVED TO SD CARD` / `SAVED - NO SAVE CHIP` (`h_save_media()` in `main.c`); EXIT TO TITLE saves then goes to the title.
  A or B on the title is NEW GAME (B erases the old save), START is CONTINUE.
- **Save record**: `SV_DATA` 32 -> 64; `SaveRec` 24 -> 40 B adds `px16`, `pz16`, `yaw100`, `room`, `room_door`, `ix100`,
  `iz100`. CONTINUE restores the chapter, clock, cash, health, rep, MH day, arcade highs and the player's position (or the
  room and interior spot). Old 24-byte records still load (stats kept, player at the Quick Mart start).

## What it is
A Nintendo DS port of the **Convenience Store 64** core with the **full Game Boy storyline** and the **64 look**:
- Reused store64 headers unchanged: `store_data.h` (Lakewood 80x64), `store_story.h` (13 chapters, 31 beats, 3 endings),
  `store_art.h`, `st_scene.h`, `st_fx.h`, `store_songs.h`.
- DS renderer `st_gfx.h` (mode 7 ground, textured walls, prerendered sprites, Mount Rainier sky, day/night, glow) and
  `st_bm.h` interiors at 160x120 upscaled to 256x192.
- `store_game.h` adds the DS HUD/title/chapter card/ending/pause, `radar_at`, `SaveRec` (magic `0x53445343`),
  MH produce (`mh_day`), arcade high scores, and `ds_hook()`.
- `arcade_ds.h`: three borrowed cabinets at Holo Hits (room 11, B): Viper Bros (platformer), Pillman (dot maze),
  Last Daydream (dream RPG).
- `music_ds.h`: the 5 N64 songs as DS PSG; `snd.c` from maker2d; ARM7 `ds/arm7/arm7_minimal.elf` mailbox for sound + X/Y/touch.
- `main.c`: platform layer (both 256x192 screens, panel, touch buttons), bottom panel with big map / clock / cash /
  health / objective / phone and D-pad + L/R/ST/A/B/X/Y touch buttons.
- Save: cartridge EEPROM type 1/2/3 -> `/convenience_store_ds.sav` -> RAM mirror; `save_game` from pause SAVE GAME /
  EXIT TO TITLE, on beats and on arcade exit.

## Borrowed extras
- Moonlight Holler produce: Quick Mart room 1, `ix < 2.0, iz > 7.2`, X -> +$3 once per game day.
- Holo Hits arcade: Viper Bros, Pillman, Last Daydream, with shared saved high scores.
- Shared platform pieces from maker2d / ICW (snd.c mailbox, EEPROM probe pattern, touch panel geometry).

## Important DS fixes found on the way
1. **Bitmap palette bit 15**: DS mode-5 bitmap pixels with bit 15 clear draw black. Every colour now goes through
   `RGB15`/`HD` with `0x8000` set (`st_bm.h`, `st_gfx.h world_to_fb`). Symptom was a black top screen even though the
   framebuffer held correct RGB15 values.
2. **Input phantom keys**: libnds `keysHeld()` in DeSmuME reports X/Y/TOUCH bits stuck high, which made K_USE/K_FIRE
   appear held forever (so physical X never gave a new `K_USE` edge and MH produce did nothing). Fix: only the 10
   face/shoulder buttons come from `keysHeld() & 0x03FF`; X, Y and the pen come from the ARM7 mailbox `snd_keys`.
3. **World frame time**: Thumb soft-float was ~160 ms/frame at title. Fixes kept: `CFLAGS += -marm` after the BlocksDS
   include (Thumb -> ARM), 128x96 world buffer doubled to 256x192, fixed-point `wall_fill()` with reciprocal tables,
   glow disc incremental + glow palette cache, 3D frustum culling and barrier pieces 1, `rect()` u32 row fill,
   `world_to_fb` 64-bit stores, fast `radar_at`, and `panel_skip()` (skip panel redraw + bottom DMA when its signature
   is unchanged). Result in headless DeSmuME: title frame 4 vblanks (~15 fps emulated) from ~161 ms busy work; still to
   measure on hardware.

## Verification
- `ds/tests/store_ds_probe.py <rom> <elf> <shotdir>` (py-desmume, frame-synced input): 51/51 PASS on the shipped ROM.
  Covers boot logo + START skip, title < 2 s, frame 120 title, both screens drawn, music, touch START, chapter card skip,
  intro dialog/beat 1, physical + touch walking, Quick Mart + MH produce (once per day), Holo Hits + arcade menu + all
  three games, arcade save, pause menu (SAVE GAME, touch SAVE GAME row, EXIT TO TITLE), CONTINUE restoring room/spot,
  street save and reload CONTINUE restore (saved record bytes re-seeded after reset; see limits). Screens: `00_logo.png`,
  `01b_frame120.png`, `15_pause.png`, `16_pause_saved.png`, `17_title_continue.png`, `18_continue_in_room.png`,
  `19_title_continue_reload.png`, `20_continue_outside.png`.
- Host bot: `gcc -O2 -w -o /tmp/stdc_host ds/engine/storeds/tools/host.c -lm`; `ST_BOT=1 ST_PICK=0..2` -> all 31 beats
  and GS_END for all three picks.
- Screenshots in `ds/artifacts/convenience_store_ds/screens/` reviewed: title, dialog, Quick Mart, Holo Hits, arcade
  menu and three cabinets, pause, CONTINUE title. Bottom-panel text overlaps/truncations fixed (header shortened, arcade
  panel laid out around the touch buttons).

## NOT verified
- RG DS Plus / DraStic / real hardware; sound by ear; real-pad full play; full hand-played run; frame rate on hardware.
- Cartridge EEPROM / SD persistence across a real power cycle: headless DeSmuME exposes no usable chip to libnds here, so
  the probe verifies the save write call (RAM mirror) and CONTINUE restore path, not chip persistence.
