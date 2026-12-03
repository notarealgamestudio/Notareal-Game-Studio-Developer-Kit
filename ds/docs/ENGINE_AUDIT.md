# Engine boot audit and fixes (2026-11-30)

Every engine ROM was booted headlessly (snes9x, pcsx_rearmed, ParaLLEl/parallel-n64, DeSmuME) and a screenshot checked. `ds/tests/engine_boot_check.py` repeats this: it flags blank and crash screens.

| ROM | Finding | Fix |
|---|---|---|
| 3D World (N64, PSX, DS) | One flat green plane with a single block, no floor tiles | Default tiled ground texture built from the ground colour when no ASET land texture is picked (`default_land()` in `w3core.c` and `world3d/source/main.c`). Store mode keeps its flat night-shaded floor |
| Monster RPG N64 + `games/hollow_chorus.z64` | Boot assertion `File not found: rom:/nr_logo.sprite` | `hal_init` never called `dfs_init`; added. Rebuilt ROM, game data re-patched into it, boots to the Hollow Chorus title |
| Monster RPG (all) | NULL dereference at `game_boot` in an unpatched ROM | `no_game()` notice when the data block is empty |
| SNES side-scroller (`side2d`) | Garbled title ("BY UUUUUUUT") then GAME OVER in an unpatched ROM | `no_game()` notice screen; patched games are unaffected |
| Mini PSX/N64 template | Blank screen unpatched | Not changed: title text lives in the data block, so the bare template has nothing to draw. Verified only that it is blank, not that a patched mini ROM works on PSX |
| SNES basket, kart | Boot, title, play, pause all draw | none |
| Convenience Store 64 red bottom band | Not reproduced under angrylion or the GL plugin (HUD band is navy). Reported on stock OS ParaLLEl only | Fixed 2 Dec 2026 by switching to the 32-bit display: `engine/fbtest` showed the 16-bit modes (1-5) wrong and mode 6 (32BPP, 2 buffers) right, so each game keeps its 16-bit colour buffer and converts it to a 32-bit surface (`n64/nr_present32.h`; the store build lets the RDP blit it) (Joy: `n64-16bit-display-misdecode`, `n64-cpu-framebuffer-flush`). Not re-observed in the emulator: these WebAssembly cores decode 16-bit correctly |

Not verified: a kit-patched side2d ROM after the `no_game()` change (change is inert when META exists), the GBA/DS/PSX monster RPG builds, hardware (RG DS Plus) runs.
