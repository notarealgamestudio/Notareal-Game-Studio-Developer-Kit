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
