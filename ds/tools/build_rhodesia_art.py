#!/usr/bin/env python3
"""Build the pre-rendered art pack for Battle for Rhodesia: C Squadron.

Reads the source pictures (source_art/*.jpg, generated pre-rendered style art) and writes
ds/kit/nrrhodesia_art.js: DS 'PT' textures ready for the world3d campaign engine:
  art[0..5]   256x192 8bpp  title screen + one loading/briefing picture per mission
  sprites[0..3] 64x128 4bpp enemy billboards (militia, gunner, marksman, commander), colour 0 = transparent
  weapon      128x128 4bpp first-person weapon viewmodel, colour 0 = transparent
  tex[0..6]   64x64 4bpp tileable textures: stone, thatch, wood, earth, grass, water, metal

Usage: python3 ds/tools/build_rhodesia_art.py [source dir] [output js]
"""
import base64, io, os, sys
from PIL import Image, ImageEnhance, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'artifacts', 'battle_for_rhodesia', 'source_art')
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'kit', 'nrrhodesia_art.js')

TEX_NAMES = ['Stone wall', 'Thatch roof', 'Wood planks', 'Earth ground', 'Grass ground', 'Water', 'Metal']
ART_NAMES = ['Title screen: bush camp at dusk', 'OP NEUTRON: the overlook at dusk', 'OP SHOVEL: the railway bridge',
             'OP DINGO: the camp at night', 'OP GATLING: the mortar pit', 'OP DICE: the road to Lusaka']


def rgb15(r, g, b, opaque=True):
    v = (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
    return (v | 0x8000) if opaque else v


def pt8(img, w, h, opaque=True):
    """RGB image -> PT 8bpp texture (256 colours)."""
    q = img.convert('RGB').quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:256 * 3]
    pal += [0] * (768 - len(pal))
    idx = q.tobytes()
    out = bytearray(4 + 512 + w * h)
    out[0], out[1], out[2], out[3] = ord('P'), ord('T'), 8, 0
    for i in range(256):
        v = rgb15(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2], opaque and i != 0)
        out[4 + i * 2] = v & 255
        out[5 + i * 2] = v >> 8
    out[4 + 512:4 + 512 + w * h] = idx
    return bytes(out)


def fit_cover(img, w, h):
    """Scale and centre-crop to the exact 4:3 frame."""
    iw, ih = img.size
    s = max(w / iw, h / ih)
    nw, nh = int(round(iw * s)), int(round(ih * s))
    im = img.resize((nw, nh), Image.LANCZOS)
    x0, y0 = (nw - w) // 2, (nh - h) // 2
    return im.crop((x0, y0, x0 + w, y0 + h))


def key_magenta(img):
    """Turn the flat magenta sheet into alpha 0 and despill the edges."""
    img = img.convert('RGB')
    px = img.load()
    out = Image.new('RGBA', img.size, (0, 0, 0, 0))
    op = out.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y]
            # magenta key: strong red + blue, weak green
            if r > 120 and b > 120 and g < 0.62 * min(r, b) and abs(r - b) < 110:
                continue
            # despill: pull the magenta cast out of near-edge pixels
            m = min(r, b) - g
            if m > 25:
                r = max(0, r - m // 2)
                b = max(0, b - m // 2)
            op[x, y] = (r, g, b, 255)
    return out


def crop_alpha(img):
    bb = img.split()[3].getbbox()
    return img.crop(bb) if bb else img


def pt_sprite(rgba, w, h, colors=15, bottom=True):
    """RGBA sprite -> PT 4bpp texture with colour 0 transparent and 15 opaque colours."""
    rgba = crop_alpha(rgba)
    iw, ih = rgba.size
    s = min((w - 2) / iw, (h - 1) / ih)
    nw, nh = max(1, int(round(iw * s))), max(1, int(round(ih * s)))
    im = rgba.resize((nw, nh), Image.LANCZOS)
    canvas = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    x0 = (w - nw) // 2
    y0 = (h - nh) if bottom else (h - nh) // 2
    canvas.paste(im, (x0, y0))
    # palette from the opaque pixels only
    solid = Image.new('RGB', (nw * nh, 1))
    sx = solid.load()
    ip = im.load()
    k = 0
    for y in range(nh):
        for x in range(nw):
            r, g, b, a = ip[x, y]
            if a >= 128:
                sx[k, 0] = (r, g, b)
                k += 1
    if k == 0:
        raise SystemExit('sprite has no opaque pixels')
    solid = solid.crop((0, 0, k, 1))
    q = solid.quantize(colors=colors, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    qp = q.getpalette()[:colors * 3]
    qp += [0] * (colors * 3 - len(qp))
    pal = [(qp[i * 3], qp[i * 3 + 1], qp[i * 3 + 2]) for i in range(colors)]
    out = bytearray(4 + 32 + w * h // 2)
    out[0], out[1], out[2], out[3] = ord('P'), ord('T'), 4, 0
    for i in range(16):
        if i == 0:
            v = 0
        else:
            c = pal[i - 1]
            v = rgb15(c[0], c[1], c[2])
        out[4 + i * 2] = v & 255
        out[5 + i * 2] = v >> 8
    cp = canvas.load()
    base = 4 + 32
    for y in range(h):
        for x in range(0, w, 2):
            idx = []
            for dx in (0, 1):
                r, g, b, a = cp[x + dx, y]
                if a < 128:
                    idx.append(0)
                else:
                    best, bd = 1, 1 << 30
                    for j, c in enumerate(pal):
                        d = (c[0] - r) ** 2 + (c[1] - g) ** 2 + (c[2] - b) ** 2
                        if d < bd:
                            bd, best = d, j + 1
                    idx.append(best)
            out[base + (y * w + x) // 2] = idx[0] | (idx[1] << 4)
    return bytes(out)


def pt_tex(img, w=64, h=64):
    """RGB image -> 64x64 4bpp PT with 16 colours."""
    q = img.convert('RGB').resize((w, h), Image.LANCZOS).quantize(colors=16, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:48]
    pal += [0] * (48 - len(pal))
    out = bytearray(4 + 32 + w * h // 2)
    out[0], out[1], out[2], out[3] = ord('P'), ord('T'), 4, 0
    for i in range(16):
        v = rgb15(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2])
        out[4 + i * 2] = v & 255
        out[5 + i * 2] = v >> 8
    idx = q.tobytes()
    base = 4 + 32
    for i in range(0, w * h, 2):
        out[base + (i >> 1)] = idx[i] | (idx[i + 1] << 4)
    return bytes(out)


def tinted(img, fn):
    im = img.convert('RGB').resize((64, 64), Image.LANCZOS)
    out = Image.new('RGB', (64, 64))
    ip, op = im.load(), out.load()
    for y in range(64):
        for x in range(64):
            r, g, b = ip[x, y]
            op[x, y] = fn(r, g, b)
    return out


def proc_water():
    import math, random
    random.seed(7)
    im = Image.new('RGB', (64, 64))
    p = im.load()
    for y in range(64):
        for x in range(64):
            a = math.sin(x * 0.39 + y * 0.21) * 0.5 + math.sin((x + y * 2) * 0.26) * 0.5
            b = math.sin(y * 0.55 - x * 0.17 + 1.3) * 0.35
            k = a * 0.35 + b * 0.35 + 0.5 + (random.random() - 0.5) * 0.08
            k = max(0.0, min(1.0, k))
            p[x, y] = (int(18 + 26 * k), int(46 + 52 * k), int(74 + 78 * k))
    return im


def b64(data):
    return base64.b64encode(data).decode('ascii')


def main():
    if not os.path.isdir(SRC):
        raise SystemExit('source art folder not found: ' + SRC)
    op = lambda name: Image.open(os.path.join(SRC, name)).convert('RGB')

    # --- pre-rendered screens (256x192, 8bpp, 256 colours)
    art_files = ['title.jpg', 'm1.jpg', 'm2.jpg', 'm3.jpg', 'm4.jpg', 'm5.jpg']
    art = []
    for f in art_files:
        im = op(f)
        im = ImageEnhance.Contrast(im).enhance(1.08)
        im = ImageEnhance.Color(im).enhance(1.05)
        art.append(pt8(fit_cover(im, 256, 192), 256, 192))
    # --- enemy billboards (64x128, 4bpp, colour 0 transparent)
    spr = [pt_sprite(key_magenta(op(f)), 64, 128) for f in ['e0.jpg', 'e1.jpg', 'e2.jpg', 'e3.jpg']]
    # --- first-person weapon (128x128, 4bpp, colour 0 transparent)
    weapon = pt_sprite(key_magenta(op('gun.jpg')), 128, 128, bottom=False)
    # --- tileable textures (64x64, 4bpp)
    stone = op('t0.jpg')
    tex = [
        pt_tex(stone),
        pt_tex(op('t1.jpg')),
        pt_tex(op('t2.jpg')),
        pt_tex(op('t3.jpg')),
        pt_tex(tinted(op('t3.jpg'), lambda r, g, b: (int(min(255, g * 0.62 + r * 0.18)), int(min(255, g * 0.82 + b * 0.15)), int(b * 0.32 + r * 0.10)))),
        pt_tex(proc_water()),
        pt_tex(tinted(stone, lambda r, g, b: (int((r * 0.45 + g * 0.35 + b * 0.20) * 0.62), int((r * 0.45 + g * 0.35 + b * 0.20) * 0.66), int((r * 0.45 + g * 0.35 + b * 0.20) * 0.74)))),
    ]

    js = []
    js.append('/* nrrhodesia_art.js - pre-rendered art pack for Battle for Rhodesia: C Squadron (generated by ds/tools/build_rhodesia_art.py).')
    js.append(' * art: 256x192 8bpp PT screens (0 title, 1-5 mission loading art). sprites: 64x128 4bpp PT enemy billboards. weapon: 128x128 4bpp PT.')
    js.append(' * tex: 64x64 4bpp PT tileable textures (stone, thatch, wood, earth, grass, water, metal). Colour 0 of sprites and weapon is transparent. */')
    js.append('(function (root) {')
    js.append("    'use strict';")
    js.append('    const A = { version: 1,')
    js.append('        artNames: ' + repr(ART_NAMES).replace("'", '"') + ',')
    js.append('        texNames: ' + repr(TEX_NAMES).replace("'", '"') + ',')
    js.append('        art: [')
    for i, d in enumerate(art):
        js.append("            { name: %s, data: '%s' }%s" % (repr(ART_NAMES[i]).replace("'", '"'), b64(d), ',' if i < len(art) - 1 else ''))
    js.append('        ],')
    js.append('        sprites: [' + ', '.join("'%s'" % b64(d) for d in spr) + '],')
    js.append("        weapon: '%s'," % b64(weapon))
    js.append('        tex: [' + ', '.join("'%s'" % b64(d) for d in tex) + ']')
    js.append('    };')
    js.append("    if (typeof module !== 'undefined') module.exports = A; else root.NRRhodesiaArt = A;")
    js.append("})(typeof window !== 'undefined' ? window : globalThis);")
    text = '\n'.join(js) + '\n'
    with open(OUT, 'w') as f:
        f.write(text)
    print('wrote %s (%d bytes): %d screens %d bytes each, %d sprites, weapon %d, %d textures' % (
        OUT, len(text), len(art), len(art[0]), len(spr), len(weapon), len(tex)))


if __name__ == '__main__':
    main()
