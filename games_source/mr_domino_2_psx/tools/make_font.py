#!/usr/bin/env python3
"""B1: the sequel's screen font atlas (original-style rounded italic headings and a compact small italic body face).

Builds build_assets_local/font.bin: one 256x256 4bpp texture page (tpage 0, VRAM (0, 0)) holding every glyph of
the block font's character set in two faces, rendered from tools/fonts/Fredoka.ttf (OFL):
  - HEAD (heading bubble letters): cells 16x20 texels, rows at y = 0, 20, 40
  - BODY (small italic text):      cells 16x16 texels, rows at y = 64, 80, 96
Texel codes: 0 = transparent, 1 = fill, 2 = shade (lower part of the glyph), 3 = dark outline.  src/main.c keeps
eight 16-colour CLUTs at VRAM (784, 482)..(912, 482) (white, gold, red, green, blue, cyan, pink, grey) and picks
the nearest one for every text colour, so callers keep their own colours.  The engine draws every glyph as an
opaque POLY_FT4 whose texel 0 is transparent (4bpp colour 0 is always skipped by the GPU).

Usage: python3 tools/make_font.py [--preview out.png]   (the preview is a PNG of the packed page)
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
OUT = os.path.join(PROJ, 'build_assets_local', 'font.bin')
FONT = os.path.join(HERE, 'fonts', 'Fredoka.ttf')
CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?-:'/"
CELL_W = 16
HEAD_H, BODY_H = 20, 16
BODY_Y = 64


def load(size, weight):
    f = ImageFont.truetype(FONT, size)
    try:
        axes = f.get_variation_axes()
        vals = []
        for a in axes:
            nm = a['name'] if isinstance(a, dict) else getattr(a, 'name', '')
            vals.append(weight if 'eight' in str(nm) else (a.get('default', 0) if isinstance(a, dict) else 0))
        f.set_variation_by_axes(vals)
    except Exception:
        pass
    return f


def glyph_cell(ch, font, cell_w, cell_h, fit_w, fit_h, shear, ol):
    """render one glyph into a cell_w x cell_h index grid: 0 empty, 1 fill, 2 shade, 3 outline"""
    img = Image.new('L', (240, 240), 0)
    ImageDraw.Draw(img).text((80, 60), ch, font=font, fill=255)
    bbox = img.getbbox()
    cell = [[0] * cell_w for _ in range(cell_h)]
    if not bbox:
        return cell
    crop = img.crop(bbox)
    w, h = crop.size
    if shear:
        sw = w + int(shear * h) + 2
        sh = Image.new('L', (sw, h), 0)
        src = crop.load()
        dst = sh.load()
        for y in range(h):
            off = int(round(shear * (h - 1 - y)))
            for x in range(w):
                if src[x, y] > 110:
                    dst[x + off, y] = 255
        crop = sh
    s = min(fit_w / crop.size[0], fit_h / crop.size[1])
    nw, nh = max(1, int(round(crop.size[0] * s))), max(1, int(round(crop.size[1] * s)))
    crop = crop.resize((nw, nh), Image.LANCZOS)
    mask = crop.point(lambda v: 255 if v >= 110 else 0)
    fill = Image.new('L', (cell_w, cell_h), 0)
    fill.paste(mask, ((cell_w - nw) // 2, (cell_h - nh) // 2))
    fp = fill.load()
    # outline = dilation of the fill mask (grows by ol texels all round but stays inside the cell)
    outl = fill.filter(ImageFilter.MaxFilter(2 * ol + 1)).load()
    rows = [y for y in range(cell_h) if any(fp[x, y] for x in range(cell_w))]
    if not rows:
        return cell
    y0, y1 = rows[0], rows[-1]
    span = max(1, y1 - y0 + 1)
    for y in range(cell_h):
        for x in range(cell_w):
            if fp[x, y]:
                cell[y][x] = 2 if (y - y0) >= span * 2 // 3 else 1
            elif outl[x, y]:
                cell[y][x] = 3
    return cell


def main():
    fb = load(132, 640.0)      # heading: heavy rounded face
    fs = load(112, 520.0)      # body: medium rounded face
    page = [[0] * 256 for _ in range(256)]
    for gi, ch in enumerate(CHARS):
        col, row = gi & 15, gi >> 4
        head = glyph_cell(ch, fb, CELL_W, HEAD_H, 12, 15, 0.20, 2)
        hy = row * HEAD_H
        for y in range(HEAD_H):
            for x in range(CELL_W):
                page[hy + y][col * CELL_W + x] = head[y][x]
        body = glyph_cell(ch, fs, CELL_W, BODY_H, 11, 11, 0.14, 2)
        by = BODY_Y + row * BODY_H
        for y in range(BODY_H):
            for x in range(CELL_W):
                page[by + y][col * CELL_W + x] = body[y][x]
    out = bytearray()
    for y in range(256):
        row = page[y]
        for xb in range(128):
            out.append((row[xb * 2] & 15) | ((row[xb * 2 + 1] & 15) << 4))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, 'wb').write(bytes(out))
    print('font ok', len(out), 'bytes ->', os.path.relpath(OUT, PROJ))
    if '--preview' in sys.argv:
        path = sys.argv[sys.argv.index('--preview') + 1]
        col = {0: (46, 34, 72), 1: (250, 248, 240), 2: (200, 196, 190), 3: (14, 10, 20)}
        im = Image.new('RGB', (256, 256), col[0])
        px = im.load()
        for y in range(256):
            for x in range(256):
                px[x, y] = col[page[y][x]]
        im = im.resize((512, 512), Image.NEAREST)
        im.save(path)
        print('preview', path)


if __name__ == '__main__':
    main()
