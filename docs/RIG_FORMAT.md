# .rig character format (RIG1)

Made by the Character builder (Sprite3D tab → steps 5–8). One small file holds a skeleton, how far each joint may turn, the painted body as boxes, and the animations. Code: `ds/kit/nrvoxrig.js` (`exportRig`, `parseRig`). All numbers are little-endian.

## Model data (project JSON, `P.sprite3d.models[]`)
- `joints[]`, `chains`, `limbs`, `blocks[]`: the existing skeleton and box model.
- `limits[joint] = {x:[lo,hi], y:[lo,hi], z:[lo,hi]}` radians: no pose may leave this range (`NRVoxRig.clampPose`, applied by `NRSprite3D.pose`).
- `palette[]` up to 32 RGB colours; index 0 means empty.
- `voxels[]` parts `{id,name,bone,pos,cell,size:[w,h,d],cells:{"i,j,k":paletteIndex}}`, painted one block at a time.
- `clips[]` animations `{id,name,loop,ms,keys:[{t,rots:{joint:{x,y,z}}}]}`.
- Baking (`NRVoxRig.bake`) merges same-colour neighbours into boxes (`blocks[]` with `from:<partId>`).

## Binary layout
Header 12 bytes: `'RIG1'`, u8 version (1), u8 joints, u16 boxes, u8 clips, u8 pad, u16 height in mm.
Joint, 14 bytes each: u8 parent (255 = root), u8 pad, i16 x,y,z (mm), i8 lo x,y,z, i8 hi x,y,z (1/40 radian).
Box, 16 bytes each: u8 joint, u8 pad, i16 centre x,y,z (mm), u16 width,height,depth (mm), u16 colour (RGB555).
Clip: 8-byte name, u8 key count, u8 loop, u16 length in ms, then per key: u16 time, then 3 × i8 (1/40 radian) per joint.

## Console budgets (`NRVoxRig.BUDGET`)
N64 160 boxes / 24 joints / 8 clips · PlayStation 200 / 24 / 8 · DS 120 / 20 / 6 · PC 2000 / 64 / 32. The builder shows Fits / Too big for each.

## Status
- Studio: done and tested (`tests/test_voxrig.js`, `tests/rig_editor_e2e.py`). The browser and PC builds draw rigged models through NRSprite3D.
- Game data: `NRWorld3D.build` writes a `RIGM` section (u8 count = 1, u8 enemy type 255 = all enemies, u16 size, then the RIG1 file with one walk clip) when the model set for all enemies fits the console budget; otherwise it keeps the stock figure and says why.
- N64: the w3soft engine (`engine/w3soft/source/w3core.c`, `rig_draw`) reads RIGM and draws every enemy as the painted character. Tested in the stock-core emulator with `tests/rig_n64_e2e.py` (the painted colours appear and the picture differs from the stock figure).
- PlayStation: the same C file is used, but the PlayStation program was not rebuilt or run here (no PSn00bSDK compiler in this workspace), so it is untested.
- Not yet: a model set for one enemy type only (console engines use the all-enemies model), the hero in third person, per-box textures, more than the walk clip, model scale from the studio (`m.scale`).
