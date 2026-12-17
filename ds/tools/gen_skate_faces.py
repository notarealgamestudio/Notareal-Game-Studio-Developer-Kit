#!/usr/bin/env python3
"""gen_skate_faces.py [dir] - build engine/skate3d/source/skate_faces.h from the five Glorified Crew face wraps.
Input files (default dir: engine/skate3d/refs/faces): tony_soprano_face.png, junior_soprano_face.png,
paulie_walnuts_face.png, christopher_moltisanti_face.png, vito_spatafore_face.png. The owner's uploads are
1024-pixel portraits with the head centered and a soft hair/skin border; no checkerboard cut-out is needed.

The 64x64 cylindrical head map: the face is squeezed into the front window (u 17..47, v 11..57, the same window
face_to_portrait() crops); the rows above it are filled with the hair colour and the rows below with skin, so the
back and sides of the 3D head carry the right hair and skin. Per the owner's notes:
  * Junior is bald (no hair fill) and wears big thick black glasses, painted over his eyes.
  * Paulie has black hair on top with grey streaks at the sides (hair cap + grey streak fill at both temples).
  * Tony, Chris and Vito all have brown hair (brown hair cap and brown fill).
Writes RGB555|0x8000 arrays (SKFACE_0 Tony, 1 Junior, 2 Paulie, 3 Chris, 4 Vito)."""
import sys, os
from PIL import Image, ImageDraw, ImageFilter
import numpy as np

here = os.path.dirname(os.path.abspath(__file__))
d = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'engine', 'skate3d', 'refs', 'faces')
dst = os.path.join(here, '..', 'engine', 'skate3d', 'source', 'skate_faces.h')
names = ['tony_soprano', 'junior_soprano', 'paulie_walnuts', 'christopher_moltisanti', 'vito_spatafore']
keys = ['tony', 'junior', 'paulie', 'chris', 'vito']
# hair colours (RGB) and hairline (fraction of the portrait height at the centre, and how far it sweeps down at the temples)
spec = {
    'tony':   dict(hair=(112, 74, 48), line=0.250, curve=0.30),
    'chris':  dict(hair=(92, 60, 38),  line=0.215, curve=0.34),
    'vito':   dict(hair=(106, 70, 46), line=0.255, curve=0.28),
    'paulie': dict(hair=(24, 21, 21),  line=0.250, curve=0.22, grey=True),
    'junior': dict(bald=True),
}


def paint_hair(im, haircol, line, curve, grey=False):
    """Lay a soft-edged hair cap over the top of the head, with a natural hairline (high at the centre)."""
    arr = np.array(im).astype(float)
    H, W, _ = arr.shape
    yy, xx = np.mgrid[0:H, 0:W]
    fx, fy = xx / W, yy / H
    oval = ((fx - 0.5) / 0.342) ** 2 + ((fy - 0.48) / 0.36) ** 2 < 1.0
    hairline = line + curve * ((fx - 0.5) / 0.30) ** 2
    edge = 0.004 * np.sin(fx * 720.0) + 0.003 * np.sin(fx * 1310.0 + 1.0)
    soft = np.clip((hairline + edge - fy) / 0.014, 0, 1) * np.clip((0.385 - fy) / 0.02, 0, 1) * oval
    hc = np.array(haircol, float)
    shade = 0.80 + 0.30 * np.sin(fx * 290.0 + fy * 45.0) * 0.5 + 0.14 * np.sin(fx * 127.0 + 2.0)
    strand = np.sin(fx * 330.0 + fy * 55.0) > 0.55
    cols = hc[None, None, :] * shade[..., None]
    cols[strand] *= 1.25
    if grey:                                        # grey streaks on the side hair (temples)
        side = np.abs(fx - 0.5) > 0.175
        gs = (np.sin(fx * 360.0 + fy * 80.0) > -0.05) & (np.sin(fx * 127.0 + 0.7) > -0.5)
        cols[side & gs & (fy > line - 0.02)] = (162, 160, 156)
    cols = np.clip(cols, 0, 255)
    a = soft[..., None]
    return Image.fromarray((arr * (1 - a) + cols * a).astype(np.uint8))


def glasses_junior(im, k):
    """Big thick black frames, bridge and temple arms across the eyes (positions in portrait fractions)."""
    d = ImageDraw.Draw(im)
    P = lambda v: int(v * k)
    for cx in (0.373, 0.620):
        d.rounded_rectangle([P(cx - 0.120), P(0.408 - 0.092), P(cx + 0.120), P(0.408 + 0.092)],
                            radius=24, outline=(6, 6, 8), width=int(0.036 * k))
    d.rectangle([P(0.446), P(0.386), P(0.552), P(0.430)], fill=(6, 6, 8))          # bridge
    d.line([(P(0.258), P(0.402)), (P(0.040), P(0.394))], fill=(6, 6, 8), width=int(0.032 * k))
    d.line([(P(0.735), P(0.402)), (P(0.960), P(0.394))], fill=(6, 6, 8), width=int(0.032 * k))


def make(im, key):
    sp = spec[key]
    K = 1024
    im = im.convert('RGB').resize((K, K), Image.LANCZOS)
    a = np.array(im)
    # skin fill for the crown/sides/back of the head: the forehead tone (the portrait's bottom band is a dark backdrop,
    # so sampling it made Junior's bald crown look like dark hair)
    skin = np.median(a[int(.20 * K):int(.29 * K), int(.42 * K):int(.58 * K)].reshape(-1, 3), axis=0).astype(int)
    if key == 'junior':
        glasses_junior(im, K)
    else:
        im = paint_hair(im, sp['hair'], sp['line'], sp['curve'], sp.get('grey', False))
    hairfill = tuple(int(c) for c in skin) if sp.get('bald') else sp['hair']
    S = 8                                                                           # author at 512x512 (8x the 64 map)
    canvas = Image.new('RGB', (64 * S, 64 * S), tuple(int(c) for c in skin))
    canvas.paste(Image.new('RGB', (64 * S, 40 * S), hairfill), (0, 0))
    if sp.get('grey'):                                                              # grey streaks in the side fill
        dr = ImageDraw.Draw(canvas)
        for x0 in (0, 47 * S):
            for x in range(x0, x0 + 17 * S):
                p = ((x - x0) // 3) % 8
                if p in (2, 3, 4):
                    dr.line([(x, 0), (x, 40 * S)], fill=(150, 148, 144) if p == 2 else (44, 40, 40), width=1)
    fw, fh = 30 * S, 46 * S
    face = im.resize((fw, fh), Image.LANCZOS)
    mask = Image.new('L', (fw, fh), 0)
    ImageDraw.Draw(mask).rounded_rectangle([3 * S, 3 * S, fw - 3 * S, fh - 3 * S], radius=5 * S, fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(2.5 * S))
    canvas.paste(face, (17 * S, 11 * S), mask)
    return canvas.resize((64, 64), Image.BOX)


out = ['// Generated by tools/gen_skate_faces.py: Glorified Crew face wraps (64x64 RGB555 + alpha bit), laid out for the cylindrical head map.',
       '// Tony (0), Junior (1), Paulie (2), Chris (3), Vito (4). From the owner\'s five portraits in engine/skate3d/refs/faces.']
for k, (n, key) in enumerate(zip(names, keys)):
    src = os.path.join(d, n + '_face.png')
    ta = np.array(make(Image.open(src), key))
    out.append('static const unsigned short SKFACE_%d[4096] = {' % k + ','.join(
        str((int(r) >> 3) | ((int(g) >> 3) << 5) | ((int(b) >> 3) << 10) | 0x8000) for r, g, b in ta.reshape(-1, 3)) + '};')
open(dst, 'w').write('\n'.join(out) + '\n')
print('wrote', dst, 'from', d)
