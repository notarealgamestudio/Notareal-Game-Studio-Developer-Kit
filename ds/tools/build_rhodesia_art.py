#!/usr/bin/env python3
"""Build the pre-rendered art pack for Battle for Rhodesia: C Squadron.

Reads the source pictures in ds/artifacts/battle_for_rhodesia/source_art and writes
ds/kit/nrrhodesia_art.js: DS 'PT' textures ready for the world3d campaign engine:
  art[0..15]   256x192 8bpp  title screen + one loading/briefing picture per mission (15 missions)
  sprites[0..3] 64x128 4bpp enemy billboards (militia, gunner, marksman, commander), colour 0 = transparent
  weapons[0..3] 128x128 4bpp first-person weapon viewmodels (R1 rifle, MAG, AK-47, AM-180), colour 0 = transparent
  reload[0..3]  128x128 4bpp second reload pose frames (weapon dipped, fresh magazine and support hand), colour 0 = clear
  tex[0..6]    128x128 8bpp tileable textures (256 colours): granite, thatch, wood, earth, grass, water, metal

The source pictures are original pre-rendered style artworks made for this game; the flag, badge and
unit insignia overlays are drawn by ds/tools/build_rhodesia_symbols.py first. No artwork from any
commercial game is used.

Usage: python3 ds/tools/build_rhodesia_art.py [source dir] [output js]
"""
import base64, os, sys
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'artifacts', 'battle_for_rhodesia', 'source_art')
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'kit', 'nrrhodesia_art.js')

TEX_NAMES = ['Granite wall', 'Thatch roof', 'Wood planks', 'Earth ground', 'Grass ground', 'Water', 'Metal']
ART_NAMES = [
    'Title screen: C Squadron over the bush camp',
    'OP NEUTRON: the Chimoio overlook at dusk',
    'OP SHOVEL: the Tete railway bridge at dawn',
    'OP DINGO: the Chimoio camp raid',
    'OP GATLING: the Mkushi mortar pit',
    'OP DICE: the road to Lusaka by night',
    'OP AZTEC: the Zambezi pontoon crossing',
    'OP BUMPER: the Inyanga supply depot',
    'OP CAULDRON: the Manica village',
    'OP ELAND: the Tete road convoy',
    'OP GRIFFIN: the Ruya river bridgehead',
    'OP HEAVY: the Chimoio belt store',
    'OP QUARTZ: the Mutare mine track',
    'OP SNOOP: the Gorongosa campfire',
    'OP URIC: the Lupane cold trail',
    'OP WINTER: the last road to Lusaka',
]
ART_FILES = ['title.jpg'] + ['m%d.jpg' % i for i in range(1, 16)]
SPR_FILES = ['e0.jpg', 'e1.jpg', 'e2.jpg', 'e3.jpg']
WEAPON_FILES = ['gun0.jpg', 'gun1.jpg', 'gun2.jpg', 'gun3.jpg']
TEX_FILES = ['t%d.jpg' % i for i in range(7)]


def rgb15(r, g, b, opaque=True):
    v = (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
    return (v | 0x8000) if opaque else v


def resample():
    return getattr(Image, 'Resampling', Image).LANCZOS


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


def fit_cover(img, w, h, trim_bottom=0.06):
    """Scale and centre-crop to the exact 4:3 frame; trims the bottom strip (corner marks stay out of frame)."""
    iw, ih = img.size
    cut = int(ih * trim_bottom)
    if 0 < cut < ih - 32:
        img = img.crop((0, 0, iw, ih - cut))
        iw, ih = img.size
    s = max(w / iw, h / ih)
    nw, nh = int(round(iw * s)), int(round(ih * s))
    im = img.resize((nw, nh), resample())
    x0, y0 = (nw - w) // 2, (nh - h) // 2
    return im.crop((x0, y0, x0 + w, y0 + h))


def key_magenta(img):
    """Turn the flat magenta sheet into alpha 0 and despill the edges."""
    img = img.convert('RGB')
    px = img.load()
    w, h = img.size
    # sample the flat background colour from the border so the key handles any magenta shade
    samples = []
    for x in range(0, w, max(1, w // 24)):
        samples.append(px[x, 0]); samples.append(px[x, h - 1])
    for y in range(0, h, max(1, h // 24)):
        samples.append(px[0, y]); samples.append(px[w - 1, y])
    mr = sum(c[0] for c in samples) / len(samples)
    mg = sum(c[1] for c in samples) / len(samples)
    mb = sum(c[2] for c in samples) / len(samples)
    out = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    op = out.load()
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y]
            m = min(r, b) - g
            # strong red + blue with weak green: the magenta screen (or a blend with it)
            if m > 46 and r > 70 and b > 70 and abs(r - b) < 130:
                continue
            d = abs(r - mr) + abs(g - mg) + abs(b - mb)
            if d < 70:
                continue
            # despill: pull the magenta cast out of near-edge pixels
            if m > 18:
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
    im = rgba.resize((nw, nh), resample())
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


def reload_frame(keyed):
    """Second viewmodel frame: the weapon dips down-left while the support hand lifts a fresh magazine."""
    big = Image.new('RGBA', keyed.size, (0, 0, 0, 0))
    rot = keyed.rotate(-24, resample=Image.BICUBIC, expand=False)
    big.paste(rot, (-34, 78), rot)
    d = ImageDraw.Draw(big)
    sleeve, sleeve_s, sleeve_h = (88, 100, 56, 255), (60, 70, 38, 255), (114, 126, 76, 255)
    glove, glove_s, glove_h = (122, 82, 52, 255), (84, 54, 32, 255), (160, 114, 76, 255)
    mag, mag_h, mag_s = (44, 46, 42, 255), (100, 106, 98, 255), (24, 26, 24, 255)
    # forearm rising from the bottom edge, support hand and a fresh magazine over the mag well
    d.polygon([(150, 1024), (640, 1024), (566, 760), (480, 676), (352, 764)], fill=sleeve)
    d.polygon([(150, 1024), (320, 1024), (432, 812), (352, 764)], fill=sleeve_s)
    d.polygon([(480, 676), (566, 760), (640, 1024), (682, 1024), (604, 738)], fill=sleeve_h)
    d.polygon([(492, 640), (556, 428), (642, 456), (588, 696)], fill=mag)
    d.polygon([(492, 640), (504, 596), (556, 462), (566, 468), (512, 644)], fill=mag_h)
    d.polygon([(590, 694), (640, 520), (642, 456), (588, 696)], fill=mag_s)
    for i in range(4):
        d.line([(512 + i * 22, 474 + i * 8), (500 + i * 20, 508 + i * 8)], fill=mag_s, width=7)
    d.ellipse([522 - 92, 658 - 76, 522 + 92, 658 + 76], fill=glove)
    d.pieslice([430, 582, 614, 734], 120, 250, fill=glove_s)
    for i in range(4):
        d.ellipse([486 + i * 34 - 26, 612 - i * 8 - 34, 486 + i * 34 + 26, 612 - i * 8 + 34], fill=glove_h)
        d.ellipse([474 + i * 34 - 24, 674 + i * 4 - 24, 474 + i * 34 + 24, 674 + i * 4 + 24], fill=glove_s)
    return big


def pt_tex(img, w=128, h=128):
    """RGB image -> 128x128 8bpp PT with 256 colours (wraps cleanly, richer than the old 16-colour tiles)."""
    im = img.convert('RGB').resize((w, h), resample())
    im = ImageEnhance.Contrast(im).enhance(1.08)
    im = ImageEnhance.Sharpness(im).enhance(1.15)
    return pt8(im, w, h)


def proc_water():
    """Fallback river water tile used only if source_art/t5.jpg is missing."""
    import math, random
    random.seed(7)
    im = Image.new('RGB', (64, 64))
    p = im.load()
    for y in range(64):
        for x in range(64):
            a = math.sin(x * 0.39 + y * 0.21) * 0.5 + math.sin((x + y * 2) * 0.26) * 0.5
            b = math.sin(y * 0.55 - x * 0.17 + 1.3) * 0.35
            k = max(0.0, min(1.0, a * 0.35 + b * 0.35 + 0.5 + (random.random() - 0.5) * 0.08))
            p[x, y] = (int(18 + 26 * k), int(46 + 52 * k), int(74 + 78 * k))
    return im


def b64(data):
    return base64.b64encode(data).decode('ascii')


def main():
    if not os.path.isdir(SRC):
        raise SystemExit('source art folder not found: ' + SRC)
    op = lambda name: Image.open(os.path.join(SRC, name)).convert('RGB')

    # --- pre-rendered screens (256x192, 8bpp, 256 colours): title + one per mission
    art = []
    for f in ART_FILES:
        if not os.path.exists(os.path.join(SRC, f)):
            raise SystemExit('missing screen art: ' + f)
        im = op(f)
        if f == 'title.jpg':                      # composed title screen: already 256x192, keep its lettering crisp
            im = im.resize((256, 192), resample())
        else:
            im = ImageEnhance.Contrast(im).enhance(1.07)
            im = ImageEnhance.Color(im).enhance(1.08)
            im = fit_cover(im, 256, 192)
            im = im.filter(ImageFilter.UnsharpMask(radius=1.1, percent=60, threshold=2))
        art.append(pt8(im, 256, 192))
    # --- enemy billboards (64x128, 4bpp, colour 0 transparent)
    spr = [pt_sprite(key_magenta(op(f)), 64, 128) for f in SPR_FILES]
    # --- first-person weapon viewmodels (128x128, 4bpp, colour 0 transparent)
    weapons = [pt_sprite(key_magenta(op(f)), 128, 128) for f in WEAPON_FILES]
    reloads = [pt_sprite(reload_frame(key_magenta(op(f))), 128, 128) for f in WEAPON_FILES]
    # --- tileable textures (128x128, 8bpp, 256 colours)
    tex = []
    for i, f in enumerate(TEX_FILES):
        if os.path.exists(os.path.join(SRC, f)):
            tex.append(pt_tex(op(f)))
        elif i == 5:
            tex.append(pt_tex(proc_water()))
        else:
            raise SystemExit('missing texture art: ' + f)

    js = []
    js.append('/* nrrhodesia_art.js - pre-rendered art pack for Battle for Rhodesia: C Squadron (generated by ds/tools/build_rhodesia_art.py).')
    js.append(' * art: 16 x 256x192 8bpp PT screens (0 title, 1-15 mission loading art). sprites: 4 x 64x128 4bpp PT enemy billboards.')
    js.append(' * weapons: 4 x 128x128 4bpp PT first-person viewmodels (R1 rifle, MAG, AK-47, AM-180).')
    js.append(' * reload: 4 x 128x128 4bpp PT reload pose frames (weapon dipped, fresh magazine in the support hand). tex: 7 x 128x128 8bpp PT tileable textures.')
    js.append(' * Colour 0 of sprites and weapons is transparent. All art is original, drawn for this game. */')
    js.append('(function (root) {')
    js.append("    'use strict';")
    js.append('    const A = { version: 2,')
    js.append('        artNames: ' + repr(ART_NAMES).replace("'", '"') + ',')
    js.append('        texNames: ' + repr(TEX_NAMES).replace("'", '"') + ',')
    js.append('        art: [')
    for i, d in enumerate(art):
        js.append("            { name: %s, data: '%s' }%s" % (repr(ART_NAMES[i]).replace("'", '"'), b64(d), ',' if i < len(art) - 1 else ''))
    js.append('        ],')
    js.append('        sprites: [' + ', '.join("'%s'" % b64(d) for d in spr) + '],')
    js.append('        weapons: [' + ', '.join("'%s'" % b64(d) for d in weapons) + '],')
    js.append('        reload: [' + ', '.join("'%s'" % b64(d) for d in reloads) + '],')
    js.append("        weapon: '%s'," % b64(weapons[0]))
    js.append('        tex: [' + ', '.join("'%s'" % b64(d) for d in tex) + ']')
    js.append('    };')
    js.append("    if (typeof module !== 'undefined') module.exports = A; else root.NRRhodesiaArt = A;")
    js.append("})(typeof window !== 'undefined' ? window : globalThis);")
    text = '\n'.join(js) + '\n'
    with open(OUT, 'w') as f:
        f.write(text)
    print('wrote %s (%d bytes): %d screens %d bytes each, %d sprites %d bytes each, %d weapons + %d reload frames %d bytes each, %d textures' % (
        OUT, len(text), len(art), len(art[0]), len(spr), len(spr[0]), len(weapons), len(reloads), len(weapons[0]), len(tex)))


if __name__ == '__main__':
    main()
