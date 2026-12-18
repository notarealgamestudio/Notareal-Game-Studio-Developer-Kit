#!/usr/bin/env python3
"""gen_skate_faces.py [wrap dir] - build engine/skate3d/source/skate_faces.h for Tony Soprano Pro Skater.

Two sets of pictures come out of this script:

* 128x128 cylindrical 3D face maps (SKFACE_0..6) from the owner's seven face wraps in
  engine/skate3d/refs/faces (tony, junior, paulie, chris, vito, adriana, feech).  The face
  stays intact in a wide front window (u 38..90, v 20..124) and the hair is painted only
  above a natural hairline, so the forehead and eyes stay clear.  Tony, Chris and Vito have
  short brown hair (Tony and Vito with a receding hairline and some grey); Paulie has dark
  swept-back hair with silver wings at the sides; Junior is bald with black glasses like the
  photo; Adriana has long brown curls with blonde highlights; Feech has combed-back white hair.
* 92x92 dialogue portraits (SKPORTRAIT_0..6) cropped straight from the owner's cut scene
  photos in the repo root (tony cutscene.jpg, Chris cutscene.webp, Juniorcutscene.webp,
  vito cutscenes.jpg, paulir cutscene 2.jpg, Adriana_La_Cerva cutscene.jpg,
  feech cut scene.webp), not from the face wraps.  The face wrap crops were too small to
  recognise anyone.

Writes RGB555|0x8000 arrays; index order is Tony (0), Junior (1), Paulie (2), Chris (3), Vito (4),
Adriana (5), Feech (6).
"""
import sys, os
from PIL import Image, ImageDraw, ImageFilter, ImageEnhance
import numpy as np

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.join(here, '..', '..')
d = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'engine', 'skate3d', 'refs', 'faces')
dst = os.path.join(here, '..', 'engine', 'skate3d', 'source', 'skate_faces.h')
names = ['tony_soprano', 'junior_soprano', 'paulie_walnuts', 'christopher_moltisanti', 'vito_spatafore', 'adriana_la_cerva', 'feech_la_manna']
keys = ['tony', 'junior', 'paulie', 'chris', 'vito', 'adriana', 'feech']

# front face window in the 128x128 cylindrical map (u0, v0, width, height)
U0, V0, WW, HH = 38, 20, 52, 104
S = 8                       # author the 128 map at 1024x1024, then downsample
R = 1024                    # author the hair/glasses at 1024x1024

# hair notes from the five cut scene photos:
#   hl/mid/side = hairline height (fraction of portrait height) at the centre, at the temples
#   and above the ears; peak/recede shape the hairline; grey adds silver flecks; wing is
#   Paulie's silver sweep at the sides.
spec = {
    'tony':   dict(hair=(48, 34, 25), hl=0.095, mid=0.175, side=0.335, peak=0.000, recede=0.012, grey=0.34, wing=0.0, backv=42),
    'chris':  dict(hair=(30, 20, 14), hl=0.072, mid=0.155, side=0.350, peak=0.012, recede=0.000, grey=0.00, wing=0.0, backv=48),
    'vito':   dict(hair=(68, 50, 36), hl=0.100, mid=0.180, side=0.340, peak=0.004, recede=0.008, grey=0.26, wing=0.0, backv=43),
    'paulie': dict(hair=(34, 28, 24), silver=(138, 133, 126), hl=0.078, mid=0.155, side=0.330, peak=0.010, recede=0.006, grey=0.10, wing=1.0, backv=43),
    'junior': dict(bald=True, backv=43),
    # Adriana (S3): long brown curls with blonde highlights, full glam (the face wrap is her own portrait)
    'adriana': dict(hair=(40, 24, 12), highlight=(224, 186, 102), hlstr=0.42, hl=0.050, mid=0.140, side=0.365, peak=0.000, recede=0.000, grey=0.00, wing=0.0, backv=44),
    # Feech La Manna: combed-back white hair, clean-shaven
    'feech': dict(hair=(198, 196, 190), hl=0.090, mid=0.170, side=0.335, peak=0.004, recede=0.010, grey=0.00, wing=0.0, backv=44),
}

# cut scene photos for the dialogue cards: path and head-and-shoulders square crop (left, top, right, bottom)
cups = {
    'tony':   ('tony cutscene.jpg',       (130, 0, 660, 530)),
    'junior': ('Juniorcutscene.webp',     (2, 0, 356, 354)),
    'paulie': ('paulir cutscene 2.jpg',   (250, 0, 810, 560)),
    'chris':  ('Chris cutscene.webp',     (5, 0, 343, 338)),
    'vito':   ('vito cutscenes.jpg',      (0, 0, 480, 480)),
    'adriana': ('Adriana_La_Cerva cutscene.jpg', (47, 5, 217, 175)),
    'feech':   ('feech cut scene.webp',   (380, 100, 1060, 780)),
}


def smoothstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def rgb(c):
    return np.array(c, float)


def hair_colour(u, v, sp, phase=0.0, lum=None, wing_on=True):
    """Hair colour field on a unit square (u, v); shared by the painted photo and the 3D wrap."""
    strand = 0.5 + 0.5 * np.sin(u * 95.0 + 6.0 * np.sin(v * 10.0 + phase) + u * v * 25.0)
    strand2 = 0.5 + 0.5 * np.sin(u * 190.0 + v * 18.0 + 1.3 + phase)
    big = 0.5 + 0.5 * np.sin(u * 23.0 + 2.0 * np.sin(v * 7.0 + 0.4) + phase * 0.7)
    shade = 0.78 + 0.24 * strand + 0.10 * strand2 + 0.10 * big
    cols = rgb(sp['hair'])[None, None, :] * shade[..., None]
    if 'highlight' in sp:
        hl = np.clip((strand2 - 0.52) / 0.28, 0, 1) * sp.get('hlstr', 0.35)
        cols = cols * (1 - hl[..., None]) + rgb(sp['highlight'])[None, None, :] * shade[..., None] * hl[..., None]
    if lum is not None:
        cols = cols * (0.86 + 0.28 * lum[..., None])
    grey = np.array([150, 144, 136], float)
    g = sp.get('grey', 0.0)
    if g > 0:
        fleck = np.clip((strand2 - 0.48) / 0.28, 0, 1) * (0.25 + 0.75 * smoothstep(0.16, 0.30, np.abs(u - 0.5)))
        cols = cols * (1 - g * fleck[..., None]) + grey * (g * fleck[..., None]) * shade[..., None]
    if wing_on and sp.get('wing', 0) > 0:
        # Paulie: dark swept-back top with silver wings over the temples and ears (not the crown)
        wing = smoothstep(0.220, 0.320, np.abs(u - 0.5)) * smoothstep(0.050, 0.130, v)
        top_streak = np.clip((strand - 0.55) / 0.30, 0, 1) * 0.20 * (1 - 0.5 * wing)
        s_mix = np.clip(wing * 0.95 + top_streak, 0, 1)
        silver = rgb(sp['silver'])[None, None, :] * (0.72 + 0.30 * shade[..., None])
        cols = cols * (1 - s_mix[..., None]) + silver * s_mix[..., None]
    return np.clip(cols, 0, 255)


def glasses_junior(im, K):
    """Big black frames like the photo: rounded lenses, thick bridge and temple arms."""
    d = ImageDraw.Draw(im)
    P = lambda v: int(v * K)
    dark = (10, 10, 12)
    fw = max(2, int(0.026 * K))
    for cx in (0.386, 0.614):
        d.rounded_rectangle([P(cx - 0.103), P(0.352), P(cx + 0.103), P(0.507)],
                            radius=int(0.030 * K), outline=dark, width=fw)
    d.rounded_rectangle([P(0.470), P(0.396), P(0.530), P(0.434)], radius=int(0.010 * K), fill=dark)
    d.line([(P(0.283), P(0.416)), (P(0.045), P(0.406))], fill=dark, width=fw)
    d.line([(P(0.717), P(0.416)), (P(0.955), P(0.406))], fill=dark, width=fw)
    hl = (86, 86, 86)
    for cx in (0.386, 0.614):
        d.arc([P(cx - 0.093), P(0.361), P(cx + 0.093), P(0.498)], 200, 260, fill=hl, width=max(1, fw // 3))


def hairify(im, key):
    """Paint natural hair above the hairline (and Junior's glasses) on a face-wrap photo."""
    sp = spec[key]
    K = R
    im = im.convert('RGB').resize((K, K), Image.LANCZOS)
    im = ImageEnhance.Contrast(im).enhance(1.08)
    im = ImageEnhance.Color(im).enhance(1.05)
    im = im.filter(ImageFilter.UnsharpMask(radius=2.5, percent=90, threshold=2))
    src = np.array(im).astype(float)
    yy, xx = np.mgrid[0:K, 0:K]
    fx, fy = xx / K, yy / K
    if sp.get('bald'):
        glasses_junior(im, K)
        return im
    a = np.abs(fx - 0.5)
    yline = sp['hl'] + (sp['mid'] - sp['hl']) * smoothstep(0.02, 0.30, a) + (sp['side'] - sp['mid']) * smoothstep(0.26, 0.33, a)
    yline = yline + sp.get('peak', 0.0) * np.exp(-(a / 0.055) ** 2) - sp.get('recede', 0.0) * np.exp(-((a - 0.19) / 0.055) ** 2)
    yline = yline + 0.0025 * np.sin(fx * 70.0 + 0.7) + 0.0015 * np.sin(fx * 160.0 + 1.9)
    mask = np.clip((yline - fy) / 0.013 + 0.5, 0, 1)
    g = Image.fromarray(src.mean(axis=2).astype(np.uint8)).filter(ImageFilter.GaussianBlur(K // 28))
    lum = np.array(g).astype(float)
    lum = np.clip(lum / max(lum.mean(), 1.0), 0.65, 1.30)
    hc = hair_colour(fx, fy, sp, phase=0.4, lum=lum)
    root = np.clip(1.0 - (yline - fy) / 0.035, 0, 1) * 0.18
    hc = hc * (1.0 - root[..., None])
    out = src * (1 - mask[..., None]) + hc * mask[..., None]
    return Image.fromarray(np.clip(out, 0, 255).astype(np.uint8))


def build_wrap(im, key):
    """Make the 128x128 cylindrical map: face window plus matching hair/back-of-head fill."""
    sp = spec[key]
    C = 128
    N = C * S
    yy, xx = np.mgrid[0:N, 0:N]
    u = xx / N * C
    v = yy / N * C
    win = im.resize((WW * S, HH * S), Image.LANCZOS)
    wa = np.array(win).astype(float)
    # Start from the window's own edge colours so the sides and back match the face at the seam.
    canvas = np.zeros((N, N, 3), float)
    x0, y0 = U0 * S, V0 * S
    x1, y1 = x0 + WW * S, y0 + HH * S
    canvas[y0:y1, x0:x1] = wa
    canvas[y0:y1, :x0] = wa[:, :1]
    canvas[y0:y1, x1:] = wa[:, -1:]
    canvas[:y0, :] = canvas[y0:y0 + 1, :]
    canvas[y1:, :] = canvas[y1 - 1:y1, :]
    du = np.where(u < U0, U0 - u, np.where(u > U0 + WW, u - (U0 + WW), 0.0))
    un = u / C
    vn = v / C
    if sp.get('bald'):
        # Junior: bald crown with a short grey fringe around the sides and back
        side_m = smoothstep(0.0, 10.0, du)
        band = smoothstep(58.0, 66.0, v) * (1 - smoothstep(sp['backv'] * 2 - 6.0, sp['backv'] * 2 + 4.0, v)) * side_m
        band *= 0.50 + 0.18 * np.sin(un * 20.0 + vn * 6.0)
        grey = np.array([164, 159, 151], float)[None, None, :]
        canvas = canvas * (1 - band[..., None]) + grey * band[..., None]
    else:
        # Hair cap on the back and sides: meets the painted side hairline at the window edge and
        # runs down to the nape at the back of the head.
        edge_v = V0 + sp['side'] * HH
        vbot = edge_v + (sp['backv'] * 2 - edge_v) * smoothstep(0.0, 30.0, du)
        vbot = vbot + 1.1 * np.sin(un * 20.0 + 0.5) + 0.7 * np.sin(un * 48.0 + 1.2)
        hm = np.clip((vbot - v) / 3.6 + 0.5, 0, 1)
        hc = hair_colour(un * 1.6, vn * 0.9, sp, phase=1.1, wing_on=False)
        if sp.get('wing', 0) > 0:
            wing = (1 - smoothstep(2.0, 16.0, du)) * smoothstep(0.04, 0.14, vn)
            top_s = np.clip((0.5 + 0.5 * np.sin(un * 95.0 + vn * 14.0) - 0.55) / 0.3, 0, 1) * 0.14 * (1 - 0.5 * wing)
            s_mix = np.clip(wing * 0.95 + top_s, 0, 1)
            silver = np.array(sp['silver'], float)[None, None, :] * (0.78 + 0.22 * (1 - vn))[..., None]
            hc = hc * (1 - s_mix[..., None]) + silver * s_mix[..., None]
        canvas = canvas * (1 - hm[..., None]) + np.clip(hc, 0, 255) * hm[..., None]
    canvas_im = Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8))
    mask = Image.new('L', (WW * S, HH * S), 0)
    ImageDraw.Draw(mask).rounded_rectangle([int(1.0 * S), int(1.0 * S), WW * S - int(1.0 * S), HH * S - int(1.0 * S)],
                                           radius=int(3.0 * S), fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(2.0 * S))
    canvas_im.paste(win, (x0, y0), mask)
    return canvas_im.resize((C, C), Image.LANCZOS)


def build_portrait(key):
    """92x92 dialogue portrait straight from the owner's cut scene photo."""
    fn, box = cups[key]
    path = os.path.join(root, fn)
    im = Image.open(path).convert('RGB').crop(box)
    side = max(im.size)
    tile = Image.new('RGB', (side, side), (12, 12, 16))
    tile.paste(im, ((side - im.width) // 2, (side - im.height) // 2))
    im = tile.resize((92, 92), Image.LANCZOS)
    im = ImageEnhance.Contrast(im).enhance(1.05)
    im = ImageEnhance.Color(im).enhance(1.04)
    return im.filter(ImageFilter.UnsharpMask(radius=1.1, percent=70, threshold=2))


BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], float) / 16.0 - 0.5


def quant555(im):
    arr = np.array(im.convert('RGB')).astype(float)
    h, w, _ = arr.shape
    dith = BAYER[(np.arange(h)[:, None] % 4), (np.arange(w)[None, :] % 4)]
    arr = arr + dith[..., None] * 7.0
    arr = np.clip(arr, 0, 255).astype(int)
    r, g, b = arr[..., 0] >> 3, arr[..., 1] >> 3, arr[..., 2] >> 3
    return r | (g << 5) | (b << 10) | 0x8000


def arr_c(vals):
    return '{' + ','.join(str(int(x)) for x in vals.reshape(-1)) + '}'


out = [
    '// Generated by tools/gen_skate_faces.py: Glorified Crew 3D face wraps (128x128) and cut scene portraits (92x92).',
    '// 3D wraps: Tony (0), Junior (1), Paulie (2), Chris (3), Vito (4), Adriana (5), Feech (6) from refs/faces.',
    "// Portraits: cropped from the owner's cut scene photos in the repo root (not from the face wrap).",
    '#define SKFACE_W 128',
    '#define SKPORTRAIT_W 92',
]
preview = []
for k, (n, key) in enumerate(zip(names, keys)):
    src = os.path.join(d, n + '_face.png')
    wrapped = hairify(Image.open(src), key)
    wrap = build_wrap(wrapped, key)
    ta = quant555(wrap)
    out.append('static const unsigned short SKFACE_%d[16384] = %s;' % (k, arr_c(ta)))
    por = build_portrait(key)
    pa = quant555(por)
    out.append('static const unsigned short SKPORTRAIT_%d[8464] = %s;' % (k, arr_c(pa)))
    preview.append((key, wrap, por))
open(dst, 'w').write('\n'.join(out) + '\n')
print('wrote', dst, 'from', d, '(3D wraps) and the cut scene photos (portraits)')

# optional visual check sheet: SKATE_FACE_PREVIEW=/path/sheet.png
pv = os.environ.get('SKATE_FACE_PREVIEW')
if pv:
    sheet = Image.new('RGB', (len(preview) * 200, 600), (18, 18, 22))
    for i, (key, wrap, por) in enumerate(preview):
        sheet.paste(wrap.resize((184, 184), Image.NEAREST), (i * 200 + 8, 8))
        sheet.paste(por.resize((184, 184), Image.NEAREST), (i * 200 + 8, 408))
        # approximate 3D head front: screen x -> angle -> u, head width 0.7 of height
        H, Wd = 184, 128
        xs = np.linspace(-1, 1, Wd)
        a = np.arcsin(np.clip(xs, -0.96, 0.96))
        ucol = (64.0 + a / (2 * np.pi) * 128.0).astype(int)
        wmap = np.array(wrap)
        head = wmap[:, np.clip(ucol, 0, 127)]
        shade = 0.72 + 0.28 * np.sqrt(np.clip(1 - xs ** 2, 0, 1))
        head = np.clip(head * shade[None, :, None], 0, 255).astype(np.uint8)
        sheet.paste(Image.fromarray(head).resize((Wd, H), Image.LANCZOS), (i * 200 + 36, 208))
    sheet.save(pv)
