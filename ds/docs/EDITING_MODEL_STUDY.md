# Editing model study (2026-12-01)

Owner asked for a study of four references to decide how every engine's "click and edit" preview and graphics tools should work, 2D and 3D.
What each source actually gave us (and what it did not) is stated plainly.

## What was read

| Source | What it gave us | Limits |
|---|---|---|
| smm2recomp (GitHub README) | Edit-anywhere overlay menu (F1/Esc/controller Home/touch button) that opens over the running game; "Try it now" buttons beside each switch; mods are plain folders that override game files, enable/disable + load order, applied at next start; a separate tested file-format reference (`smmfmt`). It lists "edit any course" and "course test play" as working features. | The README does not describe the editor's own UI (palette, selection, property panel). That is the game's built-in maker. Only the overlay/mod model is learnable from it. |
| Retro Graphics Toolkit | Truecolour tiles kept beside the console-native tiles, so a palette change re-dithers without redrawing; palette, tile, plane/tilemap, chunk/block, sprite and level editors in one project; import any image with several dithering algorithms; auto-assign the best palette row to each tile; undo/redo; project files; Lua scripting. Genesis, NES, SMS, Game Gear. | Source page for the app itself, not a manual. |
| A-Pix DS | Pixel editor limited by the real hardware: 2bpp to direct colour, 4 brushes x 4 sizes, flip/rotate/shift-with-wrap, grid, palette editor with per-channel edit, index swap, copy/paste, colour bucket that replaces one index / one colour everywhere / one zone, per-frame palettes (palette animation), ROM explorer that browses raw tile data like YY-CHR, NES and SNES 8bpp modes. | The gbatemp thread itself could not be fetched; details came from release posts and the project wiki. |
| NitroEdit | DS file model: NitroFS, NARC archives (often LZ77), NCGR (indices; 4bpp, index 0 transparent, 15 usable colours), NCLR (RGB565 palette), NSCR (tilemap), SWAV samples, BMG text; edited files are saved separately and the ROM rebuilt with shifted FAT offsets. | A small proof of concept; NANR (animation) is not covered. |

## The editing model to build (every engine)

1. **Click-and-edit preview.** The live preview of the game is the editor. Click any object, character, tile or prop in it and a panel opens with that thing's own settings (look, size, stats, behaviour, sound), the same panel for 2D and 3D. A palette strip of everything placeable sits beside it (drag in, drag to move, Delete to remove). A Play button runs the game from where you are, and Esc returns to the same spot (the smm2recomp overlay idea).
2. **Resource tabs under the same click.** The panel's "Look" opens the graphics tool for that thing: a sprite/skin/texture/tile editor chosen from the engine's own limits.
3. **Per-engine graphics rules, not one generic painter.** Each engine declares its limits (colours per palette, tile/sprite sizes, texture size and format, palette count). The painter enforces them live and says in plain words what was snapped or refused:
   - NES/GB: 4 colours per palette, 8x8 tiles. SNES: 15 colours + transparent per 16-colour row, 4bpp tiles; Mode 7 8bpp ground. Genesis-style plane rules where used.
   - DS: 4bpp (15 + transparent) or 8bpp tiles, RGB555 palettes, sprite sizes 8-64, textures 8-1024 power of two.
   - N64: TMEM 4 KB limit per texture; PSX: 4/8/16-bit CLUT textures in the 256-wide pages.
   - PC: no limit but the same tools.
4. **Non-destructive colour (from Retro Graphics Toolkit).** Keep truecolour art as the source and the console-native tile data as the output, so a palette edit re-converts instead of redrawing. Palette tools: per-channel edit, swap, copy, replace-one-colour (index / everywhere / zone), auto-assign a palette row per tile, dithering choice.
5. **Pixel tools (from A-Pix DS).** Brush sizes and shapes, flip, rotate, shift with wrap, bucket modes, grid, zoom, undo/redo, onion-skin frames and per-frame palettes for palette animation.
6. **Resource browser (from YY-CHR / NitroEdit).** Browse the tile data of any bundled ROM or imported file, pick tiles into the project, with the format named (NCGR, NCLR, NSCR, NANR for DS).
7. **Mod folders (from smm2recomp).** A project can export its edits as a folder of replacement assets the engine loads, with enable/disable and an order, so one game can carry several reskins and users can share them.
8. **Test play with a "try it" button on every setting**, so a change is seen as it is made.

## What already exists in the kit that this builds on

Sprite and skin editors (`nrgfx`, `nrsprite3d`, `nrface`), per-engine palettes and templates, the level and 3D content builders, texture size and TMEM checks, the Research Lab presets. The gap is that these sit in separate tabs per engine instead of one click-from-the-preview workflow, and some engines (SNES kart/basketball, the DS skate and world engines) cannot yet take new graphics in their ROMs.

## Order of work

1. Finish item 1 (ROM data openness): SNES kart circuit (done, tested), SNES basketball data, DS skate parks, DS world3d.
2. Items 2 and 3 as already planned.
3. Build the shared click-and-edit shell and the per-engine graphics tools described above, engine by engine, starting with the engines whose ROMs already take new art.

Not verified: none of the above is built yet. This document is the plan only.
