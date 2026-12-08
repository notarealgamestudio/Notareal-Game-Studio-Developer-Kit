# Polish plans for the most complete games (2026-12-07)

Written because the owner wants these games to feel like real, polished, shipped games, not half-finished AI output.
**Method: distillation, not summary.** Every fact found in the repo docs, the handoffs, the code and the owner's stated
wishes about a game is carried into its plan; nothing is dropped or swapped for a vaguer word. Where a source doc holds
a long log, the plan keeps every fact from it and names the doc as the full record. Where sources disagree, both
sides are written down as a conflict to settle, not silently resolved.

## The games covered, and why these ones
These are the games that already have a complete loop (title → play → story/progression → ending) in a built ROM.

| # | Game (owner's title, never rename) | Console(s) | Engine dir | Plan |
|---|---|---|---|---|
| 1 | Tony Soprano Pro Skater - Glorified Crew | DS + N64 | `engine/skate3d`, `engine/skate64` | `01_TONY_SOPRANO_PRO_SKATER.md` |
| 2 | Get Away Drivers | N64 | `engine/cruise64` | `02_GET_AWAY_DRIVERS.md` |
| 3 | Squared Circle Icons | N64 (+ PSX exe) | `engine/wrestling64` | `03_SQUARED_CIRCLE_ICONS.md` (Freebuff owns the renderer rewrite) |
| 4 | International Champions Wrestling: Indie Promotion (ICW) | DS | `engine/wrestling`, `icw_source/` | `04_ICW_DS.md` |
| 5 | Moonlight Holler DS | DS | `engine/moonlight3d` | `05_MOONLIGHT_HOLLER_DS.md` |
| 6 | Convenience Store 64 | N64 | `engine/store64` | `06_CONVENIENCE_STORE_64.md` |
| 7 | Bmac Goes to War | N64 + studio | `engine/bmac64` | `07_BMAC_GOES_TO_WAR.md` |
| 8 | Richmond 64 | N64 | `engine/richmond64` | `08_RICHMOND_64.md` |
| 9 | Cosmos Keeper | DS | `engine/godsim` | `09_COSMOS_KEEPER.md` |

Not covered here (less complete, see `docs/ROM_STATUS.md` and `docs/PLAN_IMPROVEMENTS_2026-12-07.md`): Getaway Valley
(studio-only, no ROM), the six newer DS engines (Wreck Road, Sandlot Sluggers, Street Hoops, Odd Jobs, Corridor Patrol,
Block Avenue, Tiny Town), monster RPGs, Sigil/The Hollow (not the requested SIXTH SEAL: Memphis Underground game),
Friendship Bracelets (became a minigame instead of the DS 3D life sim from its handoff doc), world3d sandboxes, mini engines
(dropped by the owner 2026-12-01: they only matter if they work on their own).

## The owner (applies to every plan)
- Steve, aka Traplord Skybaby, NOTAREAL Game Studio. Tests every ROM on an **Anbernic RG DS Plus**: DS in **DraStic**,
  N64 in **RetroArch ParaLLEl N64 (stock core)**, on both the **stock OS and GammaOS**. Every game must work there.
- Every ROM opens on the **NOTAREAL logo** first (then the optional opening screen).
- Every game ships with source, its engine dissected into editable options in the Dev Kit (world, characters, cars,
  weapons...), a complete storyline (no demos), and is an engine/template for the kit. DS, N64 and PSX games are 3D.
- Character faces must look realistic and detailed, not blocky ("this isn't the Lego franchise"). Every engine with
  characters needs a character creator with editable face images (face wrap maker) and images on clothing, like
  WrestleMania 2000's create-a-character. Fonts must be readable (not thick blocky letters).
- **No control hints printed on the play screen**; controls live in a pause/start menu tab and in the docs.
- Use the ROM data library (ROM catalog / game physics database, `ds/library/`) for physics and references so games feel real.
- Never rename his games or change titles/details he set. Never present a placeholder as finished. Report honestly:
  hardware unverified, audio unheard, emulator fps is not hardware fps.
- Work in big batches, push every chunk to the shared GitHub (fetch/merge first), record every fix for Joy
  (`kit/nrknowledge.js` `F(...)` entries plus docs).

## The polish standard ("done" means all of these, checked on the shipped artifact ROM)
1. **Boot**: NOTAREAL logo by frame ~60 with no input (32-bit display on N64, see `n64-16bit-display-misdecode`), then
   title/attract. No black screen, no frozen menu.
2. **Front end**: title with the owner's art and footer (where he specified one), main menu, options (sound, music,
   difficulty), controls page inside a menu, credits, save/continue where the game has progress.
3. **No placeholders**: no "no data" screens, no stand-in names or art presented as final, no debug text, no unofficial
   disclaimers the owner asked to remove.
4. **Feel**: movement and physics checked against the reference games he named; camera never stuck in walls; no
   invisible walls in places the art says are open; every area the level shows is reachable or visibly blocked.
5. **Presentation**: readable font, consistent HUD layout matching the reference genre, effects (impacts, dust, sparks),
   transitions between screens, a story card or cutscene at each beat.
6. **Audio**: music in every scene, effects mixed under the music, no stuck/ringing voices. State "not heard by ear"
   until the owner confirms.
7. **Progression**: complete story to an ending, unlocks, saves that survive power-off on the device (EEPROM on N64,
   SD `.sav` on DS; both still unverified on hardware for every game).
8. **Performance**: target a steady frame rate on the RG DS Plus; until measured there, report emulator numbers as
   emulator numbers. N64: avoid RSP/rdpq/mixer init unless the build is proven on the handheld (see conflict below).
9. **Editable in the kit**: every number and text the player sees is data the studio tab edits and exports.
10. **Joy notes + docs** for every fix; tests that fail if a fix regresses; artifact ROM rebuilt from the engine.

## Process rules learned the hard way (from 2026-12-04..07)
- **Template staleness**: `engine/skate64/nr_skate64_n64.z64` (what `tools/build_soprano.js` patches) is not written by
  `make` in `engine/skate64/n64/`; shipped N64 skate ROMs lacked every source change until 2026-12-07. Same risk in every
  engine whose template lives outside its build dir. Add a freshness test per engine.
- **Artifact drift**: `artifacts/get_away_drivers/source/` was an old fork (2026-12-02); its `render.h` includes
  `../../wrestling64/source/soft.h` so it only builds from the engine tree. One source of truth: the engine dir.
- **Studio page staleness**: `ds/launcher/studio.html` is build output; the owner played a stale page twice. Guard:
  `NR_SRC_HASH` + `tests/test_build_stamp.js`.
- **Literal sizes**: the DS skate ±15 m clamp survived the 76 x 68 m resize. Grep literals whenever a size becomes data.
- **Verify the complaint on the shipped ROM** with headless screenshots (`tools/dsrun.py`, `tools/emurun.py`) before
  saying fixed.

## Cross-game conflict to settle first: RDP/RSP on the RG DS Plus
- `docs/CONVENIENCE_STORE_64.md`: the first music build of Convenience Store 64 used libdragon's rdpq present and the RSP
  mixer; it **froze on the owner's RG DS Plus before the NOTAREAL logo**. That ROM is now CPU-only (Joy
  `n64-no-rsp-on-handheld`, `n64-cpu-software-mixer`); an RDP blit for the present also froze on the handheld.
- `docs/N64_CRUISE64.md` / `HANDOFF_CRUISE64_AND_LIBRARIES.md`: Get Away Drivers draws through rdpq (`-DCR_RDP`); the
  handoff said the owner was testing it on the device; no report of success or freeze is recorded.
- `docs/HANDOFF_WRESTLING64.md` recommends moving Squared Circle Icons to rdpq for speed.
- **Action**: ask the owner whether Get Away Drivers boots and runs on the RG DS Plus (stock OS and GammaOS). If yes,
  rdpq drawing works there and the store's freeze was the RSP mixer/rdpq present combination; if no, the wrestling RDP
  plan must change before anyone builds it. Record the answer in Joy.

## Joy (the built-in assistant) can follow this standard
Added 2026-12-07 so Joy can do what Claude and Freebuff do on these games: `screen_read` (turns a screenshot into words:
OCR text via tesseract, brightness, black share, main colours, % changed against a second shot, expected words found/missing;
game fonts in big stylised lettering often do not OCR, so use compare/colours too) and `rom_freshness` (lists template ROMs
older than their engine source). Joy's guide (`T.GUIDE` in `kit/nrtools.js`) now carries the work method: read the plan,
reproduce on the shipped ROM, change, rebuild, `rom_freshness`, replay + `screen_read`, report what was not checked,
`fix_record`. Knowledge entries `process-template-rom-stale`, `process-verify-on-shipped-rom`, `process-rdp-on-rg-ds-plus`.
On first run `rom_freshness` listed 9 stale ROMs (basketball, cruise64, godsim, monrpg x5, store64) - file times can lie after
a clone, so each needs a rebuild check. Remaining Joy gaps: `docs/plans/10_JOY.md`.
- [11_SOMARI_MAKER.md](11_SOMARI_MAKER.md): Somari Maker 24-point plan (readable kit-wide font, real art, Mario Maker 3DS editor and modes).
