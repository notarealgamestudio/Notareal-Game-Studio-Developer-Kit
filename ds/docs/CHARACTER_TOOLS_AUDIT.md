# Character tools audit (2026-12-01)

The requirement, from the start of the project: **every engine with characters needs a character creator, a face image
(from the studio's Face wrap maker) and an image on the clothing.** This is where each engine actually stands, from the
source (not from memory).

| Engine | Character creator in the ROM | Face image | Clothing image |
|---|---|---|---|
| wrestling64 (N64) | yes (body, hair, outfit, build, print, face) | yes: studio face wrap -> 16x16 image on the head; 7 built-in faces | flat printed slab on chest/back (kind + colour); **no real image yet** |
| wrestling (DS) | yes | yes (FACE section, 64x64 wrap) | no |
| skate3d (DS) | yes | yes (FACE section) | no |
| basketball (DS) | yes | yes (FACE section) | no |
| cruise64, skate64, w3soft (store/Convenience Store), world3d, sigil | no creator | no | no |
| fight, side2d, arcade, puzzle, godsim, monrpg, bracelet, kart | no creator | no | no |

Not done anywhere: a clothing *image* (a picture mapped onto a shirt), and a creator on the non-wrestling/skate/basketball engines.

Plan: one shared character record (look + face wrap + clothing wrap) in the studio's cast, a clothing-wrap maker next to
the Face wrap maker, and each 3D engine's figure renderer reads both from its data block.

## Menu pictures (2026-12-07)

The roster grid, the select screen and the match HUD used to crop their picture out of the head texture (`face_to_portrait`
in `engine/wrestling/source/ui.c`), so the man on the menu and the face on the model were always the same image.

Now they are two pictures:

- **Studio**: the Face tools panel has a **🎬 Menu picture** row (a different photo, an uploaded picture, or “Use the face
  again”) with its own preview beside the face. `kit/nrfaces.js` keeps it on the cast character as `portraitSrc` /
  `portraitWrap`, and `menuPicture(im)` makes the engine’s own 46x46 crop as the starting point, so the default is unchanged.
- **ROM**: `kit/nrkit.js` writes a `PORT` section next to `FACE` (count, then 46x46 RGB555 records: slot, 3 pad, 4232 bytes).
  `engine/wrestling/source/main.c` reads it and `cast.c` `cast_set_portrait` swaps the menu picture only; the head keeps
  the `FACE` wrap.
- **Capacity**: the DS wrestling template’s data block grew from 64 KB to 128 KB (`nrg.h` `NRG_CAPACITY`) so eight face
  wraps and eight menu pictures fit together; `test_facewrap` builds that full roster and patches it into the ROM.

Checked here: `make` in `engine/wrestling` (BlocksDS; `nr_wrestling.nds` 1,344,380 bytes, data block capacity 131072),
`test_faces`, `test_facewrap`, `test_cast`, `test_wrestle_ds`, `test_wrestling`, `test_wrestling64`, `test_kit`,
`test_build_stamp`, `test_capabilities`, `test_verify`, `test_enginekit`, `test_export_console`. Not checked: the menu on
hardware or an emulator (there is no DS emulator here), so the picture is proven in the data block and the code, not seen
on a screen.

## Roster photos in one go (2026-12-07)

Giving eight wrestlers eight photos meant eight trips through the file picker, so the Face tools panel now takes a whole
folder at once. Nothing about a single photo changed: this is the same face wrap and the same 46x46 menu picture, just
placed for the whole roster in one action.

- **Studio**: the cast panels (both wrestling tabs and the skate tab, so any game with more than one person) have
  **📷 Photos for the faces…** and **🎬 Photos for the menus…**. Each opens one multi-select picker; every photo becomes
  that person's `faceWrap` (the head skin) or `portraitWrap` (the roster / select / HUD picture) and is saved with the
  project. The previews and the notes update, and the notification says how many were set and how many people were left
  alone.
- **Pairing**: `kit/nrfaces.js` `photoPairs(names, files)` reads the file names. A photo whose name holds a wrestler's
  name wins (`hero.png`, `Hero ring gear.jpg` → Hero); the photos nobody claimed fill the people still waiting in roster
  order; a photo is never used twice, and a person with no photo left keeps what they had. Every match is a normalised
  comparison (`Character 1` = `character1.png`), so no renaming dance is needed beyond naming photos after people.
- Menu pictures go through `menuPicture(im)`, so a promo shot is cropped exactly the way the engine crops a face: the
  ROM's `PORT` section and the DS engine are unchanged.

Checked: `node ds/tests/test_faces.js` (34 pass, 0 fail: four new pairing tests and the panel wiring test), `test_kit`,
`test_build_stamp` after regenerating `launcher/studio.html` and `launcher/desktop/launcher.cjs`. Not checked: the file
picker itself was never opened in a browser here, so the multi-select flow is proven by the pairing maths and the code,
not by clicking it.

## A whole art pack in one pick (2026-12-07)

The reference character art pack comes as two folders: `portraits/Name.png` (128x160, the player-menu picture) and
`face_skins/Name.png` (64x64, the picture on the head), one pair per character, files named after the character. Picking
that pack one picture at a time would have been 24 visits to the file picker, so the Face tools panel now reads the pack
itself.

- **Studio**: **📦 Use an art pack folder…**, next to the two photo buttons on any game with more than one person. It
  opens a folder picker (the pack folder, or the folder above it); a file's place in the pack decides what it is, its
  name decides whose it is. Portraits become `portraitWrap` (the menu picture), face skins become `faceWrap` (the head
  skin), both are saved with the project, and the notification counts what was set and what was left alone.
- **Sorting**: `kit/nrfaces.js` `packFolder(path)` reads the folders a file sits in - `portraits`, `menus`, `select`,
  `promo`, `shot` are menu pictures; `faces`, `heads`, `skins`, `wrap` are face skins; Windows backslashes are fine.
  `artPack(files)` groups a pack into `{ shots, faces, loose, flat }`. A file outside both folders is reported and left
  alone. A folder with no such subfolder (one flat folder of photos) comes back `flat`, and those photos are offered as
  face skins, which is what the flat pickers already did.
- **Pairing** is the same `photoPairs` as before, run on each half of the pack, so `Rebecca.png` reaches Rebecca and
  unclaimed pictures fill the roster in order.
- **Portraits are not squashed**: a 128x160 portrait put through the head crop would be stretched thin and zoomed onto
  its own nose, so a picture picked as a *menu picture* now takes `menuPicture(im, { whole: true })`: the middle square
  of the picture (128x128 of a 128x160 frame) fills the 46x46 picture, undistorted. The default - a face skin, or a head
  photo run through the old buttons - still uses the engine's own crop, so existing projects and the ROM's `PORT`
  section are untouched. `F.square(im)` does the centre crop and is a no-op on square pictures; `F.fromWrap` uses it too,
  in case a face skin arrives non-square.

Checked: `node ds/tests/test_faces.js` (41 pass, 0 fail: folder sorting, pack splitting, flat packs, Windows paths,
pairing inside a pack, the 128x160 centre crop, and the panel wiring), `test_kit`, `test_build_stamp` after rebuilding
`launcher/studio.html` and `launcher/desktop/launcher.cjs`. Not checked: no pack was picked in a browser here and no DS
or N64 emulator exists in this container, so the folder picker and the pictures on the roster/select screen are proven
by the maths and the code, not by eye.

## Twelve wrestlers, not eight (2026-12-07)

The corrected Ice Wrestling reference has twelve characters, so the roster grew to match: every slot is a real wrestler
on the DS select screen instead of the last four being dropped.

- **Engine** (C, rebuilt): `engine/wrestling/source/main.c` `SLOT[12]` maps twelve roster slots onto twelve of the baked
  cast - the first eight are the ids the eight-slot screen used, so an existing project's picture for slot 2 still lands
  on the same head; slots 8-11 add SQUID, DR. VANE, THE THIEF and MONTE (the last of those moved when slot 11 became the Rookie placeholder - see below). `roster[12]`, `face_ov[12]`, the FACE and PORT
  readers take slot bytes 0-11 (`& 15`, records beyond twelve ignored), the empty-template cast fills twelve, and
  `cast.c` keeps `POR_N 12` menu pictures. `pick_cast` already drew six columns above ten entries, so the select screen
  lays twelve out 6 x 2 with no layout change.
- **Capacity**: twelve face wraps (8196 B) and twelve menu pictures (4236 B) is ~150 KB, so `nrg.h` `NRG_CAPACITY` went
  from 128 KB to 256 KB. `NR.patchROM` already accepts blocks up to 4 MB, and the rebuilt `nr_wrestling.nds` is
  1,475,452 bytes.
- **Studio**: `kit/nrkit.js` exports `NR.WRESTLE_MAX = 12` and `buildDSWrestling` slices to it; the Fight tab's
  **+ Add wrestler** button stops at twelve and its hint says so. The cast tab already allowed twelve characters.

Checked: the ROM was rebuilt with BlocksDS (`make -j4`, exit 0; the only warnings are the pre-existing ones in
`motion.c`, `snd.c`, `theme.c`, `caw.c`) and the page and desktop launcher were regenerated from it.
`test_wrestle_ds` (now 16 checks: twelve records written, a longer cast cut at twelve, twelve faces + twelve menu
pictures inside the block and patching the ROM, engine sources holding `SLOT[12]` / `POR_N 12` / 256 KB),
`test_cast`, `test_facewrap`, `test_faces` 42, `test_kit` 49, `test_devtools` 49, `test_verify`, `test_build_stamp` 14 -
all 0 failures. Not checked: no DS emulator here, so the 6 x 2 select screen with twelve portraits has not been seen on
a screen; that is the first thing to look at on the RG DS Plus.

## The twelfth slot is a placeholder, not somebody else (2026-12-07)

The reference roster's twelfth character, Rookie, has no art in the engine, so slot 11 was showing Monte's face and
portrait. Worse, `cast_look` gave *any* wrestler without a face texture the Thief's head. Both are the one thing the
reference is emphatic about: never show the wrong person's face.

- **A slot of his own**: `icw.h` has `C_ROOKIE`, and `main.c` `SLOT[12]` ends with it: STEVE, AUSTIN, PYTHON, JOE,
  MICHELLE, DANNY, REBECCA, MONTE, SQUID, DR. VANE, THE THIEF, ROOKIE. That is the reference's twelve; CLIFF, who is not
  in the reference, is no longer on the roster, and slot 7 is now MONTE (the first seven slots still map to the ids they
  always did).
- **Placeholder art, generated in the engine** (`cast.c` `make_blank()`): a flat grey 64x64 head and a 46x46 tile that is
  a dark panel with a grey head-and-shoulders silhouette - the usual "no picture" avatar. No asset files, no art pack
  needed for the placeholder itself.
- **A gap shows as a gap**: `cast_look` uses `face_thief_bin` only for `C_THIEF` now; every other wrestler without a
  face texture gets the flat head. `cast_define` keeps `C_ROOKIE` on the blank head and blank tile when the data block
  brings no face picture for him, so a missing art-pack file is visible rather than silently borrowing someone. As soon
  as the pack sends a face or a menu picture for slot 11, the normal FACE / PORT path replaces it.

Checked: the ROM was rebuilt with BlocksDS (`make -j4`, exit 0, no new warnings) and the page and desktop launcher were
regenerated from it; `test_wrestle_ds` gained four checks (the new cast id and slot, the placeholder arrays,
`C_THIEF`-only Thief fallback, the Rookie blank path) and passes, as do `test_cast`, `test_facewrap`, `test_faces` 42,
`test_kit` 49, `test_devtools` 49, `test_verify` and `test_build_stamp` 14. Both tiles were also drawn offline from the
same maths and looked at: the portrait reads as a "no picture" avatar, the head is a plain grey - the first version
shaded the head with a soft diamond and was changed to a flat tone after looking at it.

Not checked: no DS emulator here, so the blank head on the model and the placeholder tile in the 6 x 2 select screen
have not been seen on a screen; that is the thing to look at on the RG DS Plus.

## The face on the actual head (2026-12-07)

The reference warns that a 64x64 face tile may not match the model's UV map, and nothing in the studio showed that.
Worse, the two renderers disagree: the studio's Test Play pastes the face as a flat decal on the front of the head
(`kit/nranim.js` `R.texQuad`), while the DS wraps the picture right round an ellipsoid lathe
(`engine/wrestling/source/wrestler.c` `head()`: H 0.27, RX 0.094, RZ 0.106, jaw narrowing below y 0.07, u = angle right
round the head, v = height, picture top edge at the crown, wrapping in both directions). A tile can therefore look
perfect in Test Play and land its eyes at the ears in the cartridge.

- **`NRFaces.headImage(im, o)`** (`kit/nrfaces.js`) draws the engine's own head: the same surface and the same UV
  mapping, rasterised with a z-buffer, nearest texel sampling and a little shading, at any size. `o` carries `yaw`,
  `zoom`, `panX`, `panY` and `size`.
- **`NRFaces.alignWrap(im, o)`** bakes a nudge into a fresh 64x64 picture, sampled with the same wrap. The engine's
  mapping is a plain function of u and v, so warping the picture is exactly what moving its UVs would have done: the
  `FACE` record stays 8196 bytes and **no engine or ROM format change was needed**.
- **Studio**: the Face tools panel now shows a 176x176 **on the head** preview beside the 64x64 picture and the menu
  picture, with **Pan ↔**, **Pan ↕** and **Size** sliders, **✔ Save this alignment** and **↺ Reset**. The sliders move
  the picture on the head live and change nothing in the project; saving bakes the nudge into the stored face picture
  (`setFace`, which also follows through to the menu picture) and the panel resets to square, so a nudge is never applied
  twice. It sits on every picture-based target (the wrestling cast, the skater, the 3D level people) and is hidden on
  games whose faces are drawn from numbers.

Checked: `node ds/tests/test_faces.js` (49 pass, 0 fail, six new: preview size, the middle of the picture landing on the
front of the head, an empty nudge changing nothing, pan and zoom moving the picture, the pan wrapping round the edge,
and the panel wiring), `test_kit` 49, `test_build_stamp` 14, `test_wrestle_ds` all green after regenerating
`launcher/studio.html` and `launcher/desktop/launcher.cjs`; the bundled page script was extracted and passed
`node --check`. A landmark tile (eyes, nose, mouth, red border) was rendered through `headImage` offline and looked at:
the eyes land on the sides of the head, the mouth band at the jaw, and the border wraps as a band across the crown and
chin - which is the tile's whole width going once round the head, exactly what the reference is warning about. The same
tile nudged (`zoom 1.3`, down 12%) moved as expected.

Not checked: the panel was never opened in a browser here, so dragging the sliders and pressing Save is proven by the
mapping maths, the page syntax and the wiring test, not by clicking it. No DS emulator, so the baked picture has not
been seen on the handheld either.

## Clicking the head preview (2026-12-07)

The panel above was wired but had never been clicked. It has now been driven in a real browser (headless Chromium in the
build VM, page served from `ds/dist/notareal_studio.html`): welcome screen -> **Start from a template** -> the Wrestling
(3D) tab -> open **Face tools — the DS wrestlers** -> **★ Faces for everyone** so the roster has 64x64 pictures -> pick
Rival in the **Who** list -> drag **Pan ↔**, **Pan ↕** and **Size** with the mouse -> **✔ Save this alignment** -> OK on
the note.

- **Bug found and fixed: the panel shut itself every time it kept something.** Every button that writes to the project
  ("Use this face", "Faces for everyone", "Save this alignment", "Reset") ends in `renderAll()`, which rebuilds the tab
  and with it a fresh `<details>` - closed. The preview the button was about vanished as it was pressed, taking the
  sliders and the Save button with it. `editor_faces.js` now remembers which face panels the user opened (by title, in
  `FACE_OPEN`, kept current with a `toggle` listener) and opens the rebuilt panel the same way. Nothing else moved.
- **The save is exactly the nudge, once.** Pan ↔ 18 (panX -0.28125), Pan ↕ -11 (panY 0.171875), Size 150:
  the stored 64x64 picture is pixel-for-pixel `NRFaces.alignWrap` of the picture that was there before (mean |diff| 0.00,
  0 of 4,096 pixels off), while the same nudge applied a second time differs from it across the picture (mean |diff|
  34.1, 2,556 of 4,096) - so nothing was applied twice. Panning alone (zoom 100%) also leaves the head canvas after the
  save pixel-for-pixel equal to the preview before it (0.00 over 30,976 pixels); at Size 150 the bake resamples the tile
  once at 64x64, which moves 1,298 of 30,976 head pixels by more than a rounding step (mean |diff| 1.45) and is not
  visible in the two screenshots.
- The sliders come back to 0 / 0 / 100, the panel stays open, the face is stored with its RGB555 wrap (`faceWrap`) and
  the project is marked dirty. No console error and no page error during the run.
- Also seen, and left alone: the wrap is honest. Panning up and zooming to 150% shows a second copy of the face bands
  lower on the head - that is what sampling a wrapped 64x64 tile does, and it is the thing this preview exists to show.

Checked: `test_faces` (50 pass, 0 fail; one new - the panel keeps its open state), `test_build_stamp` 14,
`test_kit` 49, `test_wrestle_ds`, `test_devtools`, `test_verify`, with `launcher/studio.html` and
`launcher/desktop/launcher.cjs` regenerated from the new source.

Not checked: no DS emulator, so the baked picture still has not been seen on the handheld; and the run used Chromium only,
at one window size.
