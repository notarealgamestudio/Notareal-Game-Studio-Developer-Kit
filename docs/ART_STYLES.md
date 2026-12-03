# Art doctrine: how each console's best-looking games were made, and how the studio bakes it

The studio does not apply a generic "retro filter". Every console has a doctrine in `ds/kit/nrartstyle.js`: the
specific technique the best-looking games on that hardware used, taken from developer interviews and the hardware
documentation, and code that applies it to **any** image — pre-rendered art, seamless textures, ground tiles, wall
and building tiles, and the face and body wraps every 3D character now carries.

The same data is what the internal AI gets: `art_knowledge` (the doctrine and its sources), `art_prompt` (the brief an
image generator must follow), `art_bake` (make or convert art in one console's technique, returned as a picture) and
`char_wrap` (attach face + body wraps to every 3D character). The 3D sprite builder has the same controls as buttons
("4 · Face and body wrap").

## The table

| Console | Colours / shades a material | The technique | Games the rule comes from |
| --- | --- | --- | --- |
| Game Boy | 4 colours, one strict ramp | Four shades only, three on a sprite (index 0 is transparent); a 2×2 checker stands in for a half tone, small areas only | *Link's Awakening DX*, *Donkey Kong* (1994), *Shantae* |
| Game Boy Color | 4 per palette, 8 bg + 8 sprite palettes | Palette animation for light, damage, fades; one palette per tile | *Pokémon Crystal*, *Wario Land 3* |
| NES | 12, 3–4 a material | 8×8 2bpp tiles; palette changes snap to 16×16 attribute blocks; sparse checker for a mid tone | *Battletoads*, *Kirby's Adventure*, *Ninja Gaiden* |
| SNES | 16 (15 visible), 3–5 a material | 4bpp tiles pick one 16-entry palette; **pre-render in 3D, light it, convert to tiles** and reuse patches; HDMA scanline bands for skies; irregular hand-drawn outlines | *Donkey Kong Country*, *Yoshi's Island*, *Super Metroid* |
| GBA | 16, 3–5 a material | 4bpp ramps; depth from stacked parallax + transparency; big readable sprites, rotation/scale as accent | *Golden Sun*, *Metroid Fusion*, *Mother 3* |
| DS | 32, stepped toon ramp | Mix crisp 2D layers with a small 3D budget (~2,048 polys / 6,144 verts); toon-shaded stepped lighting | *Phantom Hourglass*, *Mario Kart DS*, *Dawn of Sorrow* |
| N64 | 16 per texture, 4 shades | 4 KB texture memory → small pieces; **bake light into textures** from a high-res model, overlay a second texture; coloured distance fog; no dither, the filter smooths | *Banjo-Kazooie*, *Ocarina of Time*, *Star Fox 64* |
| PlayStation | 16 (4-bit CLUT), 5 shades | **4×4 ordered dither** before 15-bit quantise; Gouraud vertex colours; affine UVs warp, so subdivide long polygons | *Metal Gear Solid*, *Vagrant Story*, *WipEout* |
| PC / web | full colour, 8 shades | Same ramps and value structure as the console build, plus baked ambient occlusion | the studio's own look |

## What the code does

One entry point, one pass per console. `ART.bake(image, console)` runs the console's own pass on the picture, so the
same source becomes a different picture on each machine:

- **GB** — luminance cut to the four DMG greens, a hard dark outline on the silhouette, and a thin 2×2 half-tone seam
  where a gradient crosses the middle values (a field of checker would be noise).
- **GBC** — the four-colour palette is chosen per 8×8 tile, so neighbouring tiles shift palette instead of blending.
- **NES** — four colours stepped per 16×16 attribute block, sparse half-tone only inside gradients.
- **SNES** — the DKC pipeline: the picture's own luminance is a height field, lit from the upper left with a rim and a
  contact shadow, then reduced to five-step ramps with ordered dither. `ART.skyBands(image, n)` cuts skies into HDMA
  scanline bands, and `ART.background(kind, 'snes')` uses it.
- **PSX** — half-resolution texels upscaled nearest, the GPU's 4×4 ordered dither, an affine row shear (the warping
  texture look), then 15-bit quantise.
- **N64** — the RDP's 3-tap filter applied twice, no dither, a 16-colour CLUT, and coloured distance fog blended per
  pixel *after* the ramp (a 16-colour CLUT eats a 25-step fog wash, so it cannot be folded in).
- **GBA** — a clean 16-colour base plus a second translucent layer: rim light, haze band and sheen with real alpha.
- **DS** — a five-band toon ramp, no dither, saturated, crisp ramps per material.
- **PC** — smooth full colour with ambient occlusion from the relief, no quantise.

`ART.spec(console).technique` is the one-line summary of each pass and `ART.techniques()` the whole table.

Generators keep their own pipelines on top of the pass:

- `ART.tileset(kind, console)` — the 16 edge tiles with crevice shading and a lit top lip, then the console's pass.
- `ART.prerender(kind, console)` — the DKC pipeline in miniature: a height field lit by a key light with occlusion and
  a rim, contact shadow on the silhouette, then the console's pass.
- `NREngineKit.prerender(P)` on the wrestling starters (`n64_wrestling64`, `ds_wrestling`) — the game's own opening
  screen at the engine's resolution (320×240 N64, 256×192 DS), rendered as a **capture of the low-poly 3D** rather than
  an illustration: the arena, crowd, tron, ramp, barricades and ring are built from boxes, prisms and spheres in the
  kit's software rasteriser (`NR3D`), the mat, apron, ropes and posts take the project's colours, and the two cast
  members are the animated `NRAnim` models in their own skin, trunks and boots, posed the way `nraki.js` poses a match
  wrestler (one double-biceps flex, one arms folded) with the faces toward the camera. Over that capture sits the period
  framing: letterbox bars, the chunky 5×7 gold logo from `meta.title`, a blinking triangle and PRESS START, and a
  licence line, so renaming the game or recolouring the arena redraws the screen. A window without the 3D modules gets
  a flat dithered arena with the same logo and framing. The studio's Prerendered graphics panel draws the same buffer
  through canvas, so the preview PNG and the exported PNG are the same pixels; the title card for these engines is the
  same screen under a credit bar, not a second logo.
- `ART.faceWrap / ART.bodyWrap` — the create-a-wrestler layout drawn **from the character's data**, for **every 3D
  engine**: eight hair styles, beards (stubble, goatee, full), four eye shapes with iris colours, eyebrows from the heel
  flag, mouth, eye-stripe and cheek paints, a scar and the costume collar; the body is one of four costumes (singlet,
  trunks, shirt, suit) with waistband, side stripes, chest emblem, wristbands, shorts cuffs and boots with soles and
  laces. The face is 32×64 with the eyes at 31.5/64 of the height, 11/64 apart and plain skin at the seam; the body is
  a 64×64 atlas with torso, arm and leg islands layered like the AKI games.
- `ART.characterLook(console, character)` hashes a character's name and palette into a look; `ART.ensureChars(P,
  console)` gives every model in `P.sprite3d.models` both wraps, remakes a generated wrap when it was made for another
  console, and never replaces a wrap the user uploaded (`manual: true`). `NRSprite3D` textures the head with the face
  and the torso with the body in the live preview.
- `NRTex.forConsole(image, console)` hands every console reduction in the studio to `ART.bake` (`NRTex.baker`), so the
  asset library, texture generation and engine exports all carry the technique.
- `NRAssets.pt/payload(image, …, console)` bakes the sky, land and wall textures through the same passes **before** the
  engine palette is built, so the `ASET` section a 3D engine uploads already carries the console's technique (no console
  passed = the old behaviour, byte for byte).

## Sources

The links are in `ART.SOURCES` in the module; the important ones:

- SNES palettes (https://snes.nesdev.org/wiki/Palettes), DKC's pre-rendered pipeline (Nintendo's DKC manual; Rare's
  asset-conversion account), Yoshi's Island's hand-drawn process (Nintendo developer interview), HDMA gradients.
- GBA: Tonc's video/palette chapter; Golden Sun battle-camera interview; Metroid Fusion transparency/scaling review.
- DS: the GDC DS graphics presentation (polygon and texture budgets); Aonuma on Phantom Hourglass's toon shading.
- N64: the programming manual's texture-memory, filtering and fog chapters; Rare on Banjo-Kazooie's 64×64 pieces and
  baked lighting.
- PlayStation: PSX-SPX on the GPU's dither matrix and texture formats; Digital Foundry's WipEout interview on
  subdividing for affine mapping; Sony's PsyQ CLUT documentation.
- NES/GB: the NESdev PPU palette pages, Pan Docs graphics and palettes, Link's Awakening DX's palette-animation notes.
- Character wraps: the AKI texture analysis (16-colour later faces, 256-colour earlier ones), the VPW Studio manual
  (face coverage per game, body layered as skin → tattoos → costume, per-vertex UVs), and the 32×64 WrestleMania 2000
  face workflow.

## Verified

`ds/tests/test_artstyle.js` (40 checks) covers the doctrine's shape and each console's signature — GB holds exactly the
four DMG colours, PSX has the highest dither churn, N64 has the lowest churn with no checkerboard and fog that
desaturates the far end, SNES is lit from the upper left and its skies are banded, GBA has translucent pixels, DS has
hard toon bands, NES steps in attribute blocks — plus character variety (four characters give four faces; hair, beard,
paint and eye colour change the face; the costume changes chest and boots), the face layout numbers, the body islands,
`ensureChars` remaking a generated wrap for the export console while keeping an uploaded one, the renderer texturing
head and torso when the wraps decode, and the four AI tools. `ds/tests/test_enginekit.js` also holds the wrestling key
art to its look and its data wiring: dark arena edges, a large gold (not white) logo band, a different picture when the
title changes, and ring colours from the project painted into the art.

`ds/kit/nrringtex.js` paints the studio match the way a 1999 cartridge painted its arena, and every surface comes from
the project's own palette and title, so recolouring the ring or renaming the show repaints all of it: a 128×128 canvas
with woven cloth, scuffs, a gold promotion ring and the show's initials; an apron skirt with pleats, trim and the show
name; 96×64 crowd billboards of drawn people, handheld signs and camera flashes; a 128×32 tron feed in a gold frame;
corner pads with piping and a star; and 32×32 faces (iris, brows set by face or heel, nose, mouth, four beards, four
paints) and trunks (seven patterns, waistband, belt line) that `NRAnim` lays on the head, chest and hips. `T.get` builds
each canvas once per look. The match now textures the mat, apron, pads, tron and two crowd billboards, lights its ropes
as boxes rather than dashed tubes, and stands its crowd tiers, ramp, stage and tron on the far side of the ring — before
this they sat between the camera and the mat and hid the lower half of the picture. `ds/tests/test_aki.js` holds the
canvases to their sizes, determinism and look changes, and draws a complete frame and the HUD headless.

Checked in a browser (the built studio served over HTTP, cloud Chromium): the Editor opens, the Engine kits page opens
the Wrestling (DS), Wrestling (N64), 3D world (DS) and Trick sports (DS) starters, their edit screens render every
canvas (text, sprites, textures, backgrounds, prerendered graphics) with no script errors, the prerendered graphics
panel draws the engine's own frame and title card, and "Play it" boots the DS trick-sports engine to its title menu,
starts the game on Enter and draws the 3D parking-lot scene. All 30 engine starters also build their prerender in
node at the engine's own resolution with clean art (`ds/build/shots/engines_all.png`), after fixing the library PNG
decoder, which had been unfiltering each row against the RGBA output instead of the previous row's channel layout and
sheared every prerender into colour noise outside the browser. Sample art: `ds/build/shots/art/`.

Not verified: the prebuilt DS / N64 / PSX ROMs only carry the data sections their engines already read — a console
engine that samples a face/body texture needs the engine rebuilt (the N64 template ROM was rebuilt for the AKIM player,
not for these textures).

