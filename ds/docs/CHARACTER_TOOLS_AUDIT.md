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
