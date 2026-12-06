# Engines, engine packs and program updates

Every game the program makes = a prebuilt **engine ROM** + one **data block** written into it. The program embeds each engine (gzip + base64 in `ROMS`); exporters call `gunzipB64(ROMS.<id>)`.

**Engines tab (Project group)** lists them (id, console, data section, source, size) and lets you:
- **Export ROM** - the raw engine, unpatched.
- **Replace...** - install a newer build of an engine. The new ROM must carry the same studio data marker as the built-in (`NRGDATA1`, `NRMNDATA` or `NRGSNES1`); otherwise it is refused. From then on `gunzipB64` hands out the replacement whenever an exporter asks for that engine, so every export (and the Bracelets / Sigil / 3D tabs) uses it. **Use built-in** reverts.
- **Add an engine ROM...** - register an engine under a new id for a future game (listed, exportable; an exporter for it needs a program update).
- **Export / Import engine pack** (`.nrengines`, JSON of gz+base64 ROMs) - move several engines at once; a pack is how new engine builds are delivered.
- **Program update (desktop only)** - *Install program update (.html)* stores a newer `notareal_studio.html` in `Notareal_Data/update/`; the desktop window loads it instead of the built-in page on next start. *Remove update* or *Open built-in program (safe mode)* (`/?safe=1`) go back. Projects, the ROM library and engines are untouched.

Storage: desktop program -> `Notareal_Data/engines/<id>.rom` + `.json` (served by `launcher/server.js`: `/api/engines`, `/api/engine`, `/api/engine/remove`, `/api/update-app`, `/api/update-app/remove`); browser copy -> IndexedDB `notareal_engines`.

**Limit:** a brand-new *game type* also needs editor screens and a data builder, which live in the program page - so it arrives as engine (pack) + program update together. Engines alone cover: bug fixes, new sounds / art baked into an engine, new builds of existing engines.

Tests: `tests/engines_e2e.py` (browser + desktop server: export, replace, game built on the replacement, junk refused, pack round trip, program update / safe mode).

## v1.61 — DS wrestling: body-part damage
- The DS engine (`ds/engine/wrestling`, the ICW match engine) now carries an AKI-style limb layer in `source/limb.h`: arm damage cuts damage dealt, leg damage slows movement and lengthens the kick-out mash, head damage lengthens knockdowns.
- The HUD shows HEAD / BODY / ARM / LEG bars under each spirit bar; a part past 60% is announced once.
- The WRCF rules byte (header byte 2, bit 0) turns it on or off; the Fight tab has the switch and the block defaults to on. Old blocks without the byte keep the previous balance.
- Tests: `ds/tests/test_wrestling_ds_limb.c` (host) and the rules-byte checks in `ds/tests/test_wrestle_ds.js`. The ROM is rebuilt from source; no DS emulator was available to boot it here.

## v1.60 — NOTAREAL WRESTLING 64 (N64, AKI-inspired)
- Engine: `ds/engine/wrestling64`, built with libdragon; data section `WR64`; editor kit `kit/nrwrestling64.js`.
- The match core is separate from the renderer and host-tested. Spirit meter, weak/strong strikes, front/back/side grapples, run/ground/top-rope moves, timed reversals, limb damage, pins with a kick-out mash, rope breaks, and eight match types (Singles, No DQ, 2/3 Falls, Triple Threat, Fatal 4-Way, Last Man Standing, Iron Man, Cage Escape).
- 24 fixed moves, 12 slots per wrestler, five AKI-style presets, JSON move import/export and a `.z64` export from the Fight tab. Original wrestlers, moves, arena and code.
- Tests: `ds/tests/test_wrestling64.c` (host, `-Wall -Wextra -Werror`) and `ds/tests/test_wrestling64.js` (23 checks). CI runs both.
- Not verified: no N64 emulator was available to boot the ROM; no pose-level move editor or in-editor match preview. See `ds/docs/N64_WRESTLING.md`.

## v1.19 engines (added this chunk)
- **Cosmos Keeper (god sim)**: DS ROM (`engine/godsim`) and PC version (`A.godsim`). 12 stages Big Bang to Singularity; tap, buy upgrades, pick one trait per slot (traits matching the stage environment give +25%). Pacing set by `cfg.pace` (seconds per stage for a player buying upgrades).
- **Frontier shooter (N64 / PSX)**: over-the-shoulder, horse, factions (LAW / OUTLAWS / SETTLERS) with reputation and bounty, dialogue trees, quests, duels, focus aim. Data in `kit/nr3d_frontier.js`. See `docs/W3SOFT.md`.
- **Side-scroller progression**: `presets/progression.json` is measured from 16-bit platformer sprite lists (enemy mix and level width per level number); the builder uses it. a classic platformer levels were not parsed.
- **Multi-sport trick engine**: skate, snowboard, BMX in one engine (`Sk.SPORTS`): grinds, big air, half pipe, slope style, street / dirt / vert spots.
- **Rail shooter** (`rail`): aim, fire, hold X for cover to reload, enemies telegraph shots, civilians, headshot weak points, boss with a moving core. PC / Xbox / desktop only.
- **Baseball** (`baseball`): bat against fastball / curve / changeup, strikes, balls, outs, innings. PC / Xbox / desktop only.

- **Vehicle combat** (`combat`, PC / Xbox / desktop only): armed lap race. Machine gun with heat, homing missiles, mines, pickup crates (missiles / mines / repair / nitro), rivals that shoot back and drop mines, win by top-3 finish or wrecking everyone. Modelled on armed vehicle combat, armed vehicle combat, platformer Kart items.
- **3D side-scroller** (`side3d`, PC / Xbox / desktop only): the classic 3D platformer style 3D hero and physics locked to one plane with a side camera, on a generated course whose gaps widen along its length.
- **3D platformer** (`sandbox3d`): the real 3D engine on PC / Xbox / DS / N64 / PSX; the 2D-only consoles no longer list it.

Still stand-ins: shooter_tps on PC / DS (first person; the frontier shooter is the over-the-shoulder version on N64 / PSX). Vehicle combat is not on DS / N64 / PSX / GBA (Racing and Kart Racing still are).

## v1.20 (jewelry 3D, coloring book, over-the-shoulder shooter)
- **3D jewels, beads and charms** (`kit/nrgems.js`): round / oval / pear / heart / marquise / emerald / cushion gem cuts built facet by facet with twinkling sparkle and glints; cabochons (opal, moonstone, labradorite sheen); pearls with a pearly sheen; mirror-like gold / silver / platinum; faceted, bicone, glass, sea glass, wood, ceramic, pony and vintage beads; letter cubes; 22 puffy enamel charms with a metal rim and shine spot (heart, star, flower, moon, sun, butterfly, key, feather, anchor, cloud, bolt, smiley, crown, gear, skull, shell, compass, dice, rose, infinity, leaf, stud). Used by the Friendship Bracelets workbench preview (PC / desktop) and as small sprites in its bead palette and strand. The DS Bracelets ROM keeps its flat tiles.
- **Coloring book** (`kit/nrcolor.js`, mode `coloring`): 40+ hand-built pages plus endless mandalas and stained glass; 10 tools (fill, brush, pencil, crayon, marker, pen, erase, stamp, glitter, eye dropper), 60 colours, 80 stickers (move / resize / remove), 12 backdrops, 10 frames and a notebook (`G` saves, `L` loads); 5 fill styles; undo; stars; mouse / touch / keys; `snapshot()` draws the finished picture for saving. The DS ROM keeps the simpler paint-by-number grid (`paint`) with its own 24-colour table, so a page exported to DS maps newer colours to the closest of those 24.
- **Third-person shooter**: `cfg.camera = 'third'` in the warfare engine gives an over-the-shoulder camera (V toggles first person, zoom pulls it in). The DS ROM starts over the shoulder too (Y toggles first person); N64 / PSX run the frontier shooter.

## Monster-collection RPG (one engine, five consoles)

- Engine: `ds/engine/monrpg`, one portable core (`source/mon.c`) plus five HALs; data block `NRGDATA1`
  (96 KB) for GBA / DS / N64 / PSX and `NRMDATA1` (16 KB) for GBC.
- Games: 151 species, 8 towns, 16 routes, 4 hidden areas, 15 gates (crest count + key item), 32 trainers,
  24 items, 12 story beats. All editable in the Monsters tab; packer `kit/nrmon.js`, content `kit/nrmon_data.js`.
- Built and checked here: `engine/monrpg/gba/nr_mon_gba.gba` (arm-none-eabi), `engine/monrpg/nds/nr_mon.nds`
  (BlocksDS), `engine/monrpg/nr_mon_n64.z64` (libdragon). Each verifies and carries 11 game sections.
- Source only in this checkout: the GBC port (needs GBDK + a tile renderer for 8 KB WRAM) and the
  PlayStation port (needs PSn00bSDK + CMake). The studio's Monsters tab states those gaps instead of
  exporting a file it cannot build.
- Battle presentation: flat 2D on GBC/GBA, and a perspective arena (horizon, converging floor, monsters at
  depth) on DS/N64/PSX via `-DHAL_3D_BATTLE`.
- Care layer (studio): `kit/nrmon_care.js` adds Monster Rancher's weekly drills, fatigue/stress, lifespan,
  loyalty, training styles, combining and ranked tournaments, and Robopon's parts, software slots, battery
  sparking and duds. Every number is editable in the Monsters tab's Care & training screen and played on the
  Ranch bench; see `docs/MONSTER_RPG_REFERENCE.md`. It is project data (`P.mon.care`) and is **not** packed into
  `NRGDATA1`: the cartridge keeps the collection and battle game, and the console ports have no training screens
  yet, so a training game cannot be exported to a ROM.
- Battle core (studio): `kit/nrmon_battle.js` is the Pokemon battle loop - a party of six with switching, four
  moves with PP and per-species learnsets, a 13x13 type matrix read against both of a defender's types,
  physical/special/status categories, five status conditions, stat stages, natures, ability kinds, held items,
  trainer teams that send out the whole team, prize money, balls and the box, and evolution by level, item or
  friendship. It is edited in the Monsters tab's Battle rules screen and played on the Ranch bench; like the care
  layer it is project data (`P.mon.battle`) and is not packed into the cartridge block.
- Monster art (studio): `kit/nrmon_art.js` draws each species from ten data features at six console detail
  levels (GBC 4 colours, GBA/DS 15+1, N64/PSX/PC 16), and the project now gives every species its own
  body-plan/palette pair for the cartridge renderer - 132 distinct of the 160 possible, up from 65, with no
  two species sharing a shape and palette while the space lasts. The Monsters tab shows the drawing, a
  per-console strip, the feature controls and an art-sheet export; the art is project data (`sp.art`) and is
  not packed into `NRGDATA1`. `sf_creature()` itself is unchanged and still draws one of ten shapes in one of
  sixteen palettes: improving the ROMs' own art needs C and an ARM toolchain this machine does not have.
- Collection storage (studio): `kit/nrmon_pc.js` is the PC - 14 boxes of 30 by default, every box named, a
  grid screen with drawn thumbnails, deposit, withdraw, swap, release, four sort orders and a search. The box
  rules are project data (`P.mon.pc`); the contents are the live run, and a catch goes to the first free box
  once the party is full.
- Weather (studio): `kit/nrmon_weather.js` holds nine weather kinds as data - the types each strengthens and
  weakens, per-turn chip, accuracy, catch rate and encounter rate - and every road picks one. A battle on that
  road runs under it, counts the spell down and shows it; the battler's own `mon.c` keeps its simpler weather
  until it is extended.
- World scale (studio): `kit/nrmon_world.js` measures the project as a Pokemon region is measured (areas,
  tiles, screens) against the published size of each console generation, sizes every area for a console and
  grows the area count to the table limits. The cartridge's map size is a C constant (26 x 20 buffer), so a
  larger world is project data and the studio preview, not a bigger ROM map.

## Arcade racer (N64): Cruise 64

- Engine: `ds/engine/cruise64` (true 3D, RDP hardware rasteriser), ROM `nr_cruise64.z64` (libdragon). Data writer
  `kit/nrcruise64.js` (sections `CR64` cars/stages/track pieces and `CRST` story text in `NRGDATA1`, 64 KB window).
- Game: Coast to Coast story (8 stages, rival, intro/outro cards), arcade, garage, 10 cars, unlocks, EEPROM save.
- Editable: cars (stats, body style, paint), stages (theme, time of day, weather, traffic, rival, time, width, seed),
  track pieces (length, curve, hill, flags, scenery), story text, title. Full guide: `docs/N64_CRUISE64.md`; physics, AI, mechanics, build and reuse notes: `docs/CRUISE64_ENGINE_GUIDE.md`. Draws with the N64 RDP (libdragon rdpq); software rasteriser kept for host tests.
- Checked here: host sim test, data round-trip test, emulator boot to race, pause and results screens, patched data.
  Real hardware speed is not measured; the engine adapts draw distance and detail to the frame time.

