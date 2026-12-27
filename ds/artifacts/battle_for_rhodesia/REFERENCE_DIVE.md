# Reference deep dive: C.O.R.E. and Call of Duty: MW3: Defiance (DS) + historical symbols

Scratch work only: ROM contents were unpacked under `/tmp/dive/` with `ndstool`; no ROM data or
artwork from either commercial game is copied into this project. All art here is original.

## 1. C.O.R.E. (DS) - what the code and data show

ROM layout (unpacked): 3,015 files in 14 folders - `levels`, `maps`, `textures`, `models`,
`materials`, `GamePlayObjects`, `gui`, `fx`, `particles`, `decals`, `films`, `movies`, `texts`.

- **Levels are plain-text manifests.** `levels/single/*.level` (16 files, 500-700 B) only list
  `mapFile "maps/single/N/worldN.lwrld"` and `textFile "texts/..."`. A level is a list of
  chunks, not one file.
- **World chunks** (`maps/single/N/worldN.lwrld.NNN.bin`) are binary, tagged (`LWRL`, `LRGN`)
  and reference objects and textures by name (`sciana_budynek3.ltex`).
- **Objects are text definitions.** `models/*.lobj` holds `mesh "gun.lmesh"`,
  `material "gun.lmat"`, `collidable false` - so props are assembled from shared meshes and
  material files.
- **Textures** (`textures/*.ltex`, 716 files, ~11 MB) use an `LTEX` header for small ones
  (2x2.ltex = 102 B) and a headerless/compressed block for large ones (1.ltex = 66 KB).
  Materials (237 files) bind them, GUI pictures (78 `.chbg`) are separate full-screen images.

Take-away for our game: data-driven levels plus shared textured materials, billboard sprites
and pre-rendered GUI screens is exactly the architecture our `nrrhodesia.js` packer + world3d
engine already follows (missions as boxes/entities/objectives, 7 tiled materials, 6 art
screens, sprite billboards).

## 2. Call of Duty: Modern Warfare 3: Defiance (DS) - what the ROM shows

- Header: `CALLOFDUTY8`, NTR-B5BE-USA, Activision, ARM9 0xF939C, ARM7 0x26488. The ROM is a
  virtual filesystem (`FileData.bin` 61.5 MB, `FileInfo.bin` offsets, `FileNames.bin` 2,735
  names) of Nitro 3D models/animations (`.nsbmd`, `.nsbca`, `.nsbma`) and level folders.
- **Weapon handling is modelled as four separate first-person animations per gun:** base
  idle, `_fire`, `_ads` (aim-down-sights) and `_ads_fire`, plus `_reload` and a third-person
  model. Examples: `ak47_fire/ads/ads_fire/reload`, `m4_fire/ads/...`, `deagle_*`,
  `m40a3_*`; knife has `knife_fp_idle`, `knife_slash`, `knife_stab`, `cross_knife_fade`.
- **Weapon roster** is period-modern (M4, AK-47, SCAR, M40A3, Dragunov, RPD, MP7, MAC-10,
  Skorpion, SPAS-12, RPG, M72, M79, HK G36) with separate first-person and third-person
  meshes - the game is a campaign shooter, not a reskin.
- Levels are named by mission (`m01_wild`, `m03_over`, `m05_town`, `m13_cargo`...), with
  `dialogues`, `animations`, `collisions` and `comicpanelscripts` folders: story beats
  (comic-panel briefings, radio dialogue, scripted events) are data, not hard-coded.
- In-game HUD observed from emulator screenshots: objective strip top-left, ammo box
  top-right, tactical map centre, big FIRE button left, knife button bottom-left, AIM and
  RELOAD buttons right, action bar bottom-centre; weapon name banner top-centre when a gun
  is drawn; L/R fire with real recoil; Y raises/switches weapon.

Take-away for our game (what "feel" means): gun state machine (raise, idle, fire, ADS,
reload, melee), weapon name banner, recoil, audio-visual feedback; bottom-screen touch
buttons laid out like Defiance; mission scripts with radio lines and briefing screens.

## 3. Historical symbols for the game (verified descriptions)

| Symbol | Verified description | Source |
| --- | --- | --- |
| Flag of Rhodesia, 11 Nov 1968 - 1 Sep 1979 ("the green and white") | 1:2 flag, three vertical stripes of equal width green-white-green; coat of arms centred in the white stripe, arms height = 3/5 of flag height (Flag of Rhodesia Act 1968). Also used by Zimbabwe Rhodesia 1 Jun - 1 Sep 1979. | crwflags.com/fotw/flags/zw-rhod.html; flaginstitute.org ICV27 Berry; Wikipedia Flag of Rhodesia |
| Earlier flag, 8 Apr 1964 - 10 Nov 1968 | RAF sky-blue ensign, Union Jack canton, Rhodesian shield in the fly (no disc). | crwflags.com/fotw/flags/zw-sr2.html; Britannica |
| Coat of arms (Royal Warrant 11 Aug 1924) | Green shield with a gold pick; white chief with a red lion between two thistles (from Cecil Rhodes's arms); two sable antelopes as supporters; crest: gold Zimbabwe Bird from the Great Zimbabwe soapstone birds; motto "Sit Nomine Digna". | flagdb.com/rhodesia; flaginstitute.org |
| Rhodesian SAS (C Squadron) | Beige beret with embroidered SAS winged dagger on a black shield; white metal badge: sword hilt uppermost, yellow-metal wings and scroll "WHO DARES WINS"; raised as C Squadron (Rhodesian) SAS in 1962 out of Malaya. | iwm.org.uk 30146863, 30091105 |
| Rhodesian Light Infantry | White metal badge: bugle horn with a lion above (holding a tusk in later pattern), scroll "RHODESIAN LIGHT INFANTRY". | iwm.org.uk 30146863; Ditsong Museums |
| Rhodesian African Rifles | Matabele-style shield with a knobkierie and crossed spears (assegai, digging spear), scroll "RHODESIAN AFRICAN RIFLES". | iwm.org.uk 30146863; US Army CSI paper |
| Selous Scouts | White metal osprey/eagle with raised wings on a scroll "SELOUS SCOUTS"; regimental standard motto "Pamwe Chete" (together only). | iwm.org.uk 30146863; theselousscouts.com; iwm.org.uk 30017167 |
| Grey's Scouts | Bugle horn surmounted by a horse's head, scroll "GREY SCOUTS". | iwm.org.uk 30146863 |

## 4. What was added to the game from this dive

- `ds/tools/build_rhodesia_symbols.py` draws original art from the descriptions above:
  the 1968-1979 flag (1:2, equal green-white-green bands, coat of arms at 3/5 height) and the
  C Squadron winged dagger badge ("WHO DARES WINS"). It composites a flag and badge on the
  title art and a flag ribbon on each mission briefing art. Base pictures are kept in
  `source_art/base/`.
- Bottom-screen HUD draws a small green-white-green flag with the gold bird and shield mark
  next to the mission code.
- Historical framing stays: Rhodesia was an unrecognised white-minority state; the game does
  not endorse it. Captions and notes keep that line.
- Unit insignia strip on the title art: RLI (bugle, lion, scroll RHODESIAN LIGHT INFANTRY),
  RAR (shield, crossed spears, scroll RHODESIAN AFRICAN RIFLES) and Selous Scouts (osprey,
  scroll SELOUS SCOUTS, motto PAMWE CHETE), all original drawings from the IWM descriptions.
- Owner specification controls (section 4) now in the engine: L aim, R fire, A reload,
  B interact/hold to plant or mark, X weapon switch, Y contextual knife, START pause,
  D-pad move, stylus aim, bottom-screen FIRE/KNIFE/AIM/RELOAD buttons and airstrike bar.
- Distance fog (section 5): DS hardware fog blends far scenery into the mission sky colour.
- Still to adopt from the dive (next steps): per-gun ADS/reload/melee animation poses,
  scripted radio/cutscene lines, control remap screen, 15-mission campaign, vehicles, AI
  patrol/cover/squad behaviour, unlockable historical archive, audio manager.

## 5. Campaign specification alignment (owner document, 2026-12-27)

Built on the existing world3d engine (mode 6 `rhodesia`, template `battle_for_rhodesia`):
first-person 3D on hardware, stylus/drag aim plus D-pad, weapon/ammo/health/objective HUD,
touch airstrike, synchronized bottom tactical map, mission briefings and debriefs, save of
unlocked missions on the flashcard next to the ROM, campaign data fully editable in the
C Squadron studio tab.

Not yet built (open work packages): the 15-mission campaign and its scripts, cinematic
sequences/cutscene system, enemy patrol/cover/squad AI, crouch/climb/swim, vehicles
(Alouette III, Land Rover, boats), configurable control remap, unlockable historical archive,
fog and baked lighting passes, audio manager with music.
