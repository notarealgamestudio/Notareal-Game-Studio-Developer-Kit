#!/usr/bin/env python3
"""Mr. Domino 2 clean 2D Mr. Domino sprites for the title screen and the boot notice.

The owner asked for the Mr. Domino at the start (the boot memory-card notice) and on the title screen to look
like Mr. Domino, not a crude drawn domino block.  This tool turns the real playable character's own model
render (tools/title_char.png, made by make_title_char.py from the game's Mr. Domino mesh, texture sheet and
standing pose) into two small crisp 2D pictures drawn by src/main.c from flat 2D tiles:

    build_assets_local/titlespr.bin   title screen mascot, kTitleH pixels tall
    build_assets_local/noticespr.bin  boot notice mascot, kNoticeH pixels tall

The sprite is quantised to three colours (white body, light grey shade, dark ink) with a 1-pixel dark outline
and run-length packed as vertical-merged rectangles, so each sprite is only a few hundred 2D tiles and a few
kilobytes.  File format: uint16 count, then count records of 8 bytes: x, y, w, h, r, g, b, 0.

Usage: make_hero_sprite.py [out dir]
"""
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'build_assets_local')
SRC = os.path.join(HERE, 'title_char.png')
TITLE_H = 88
NOTICE_H = 60
WHITE = (250, 248, 242)
SHADE = (172, 174, 194)
INK = (24, 20, 34)


def quantise(target_h):
    src = Image.open(SRC).convert('RGBA')
    w, h = src.size
    tw = int(round(w * target_h / float(h)))
    th = target_h
    im = src.resize((tw, th), Image.LANCZOS)
    px = im.load()
    grid = [[None] * tw for _ in range(th)]
    for y in range(th):
        for x in range(tw):
            r, g, b, a = px[x, y]
            if a < 110:
                continue
            lum = (r * 3 + g * 6 + b) // 10
            if lum < 110:
                col = INK
            elif lum < 200:
                col = SHADE
            else:
                col = WHITE
            grid[y][x] = col
    ring = [[False] * tw for _ in range(th)]
    for y in range(th):
        for x in range(tw):
            if grid[y][x] is None:
                continue
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    yy, xx = y + dy, x + dx
                    if 0 <= yy < th and 0 <= xx < tw and grid[yy][xx] is None:
                        ring[yy][xx] = True
    for y in range(th):
        for x in range(tw):
            if ring[y][x]:
                grid[y][x] = INK
    runs = {}
    for y in range(th):
        x = 0
        while x < tw:
            c = grid[y][x]
            if c is None:
                x += 1
                continue
            x0 = x
            while x < tw and grid[y][x] == c:
                x += 1
            runs.setdefault((x0, x - x0, c), []).append(y)
    rects = []
    for (x0, w0, c), ys in runs.items():
        ys.sort()
        i = 0
        while i < len(ys):
            j = i
            while j + 1 < len(ys) and ys[j + 1] == ys[j] + 1:
                j += 1
            rects.append((x0, ys[i], w0, ys[j] - ys[i] + 1, c))
            i = j + 1
    rects.sort(key=lambda r: (r[1], r[0]))
    return tw, th, rects


def write_sprite(name, target_h, preview_bg, preview_path):
    tw, th, rects = quantise(target_h)
    out = bytearray()
    out += bytes((len(rects) & 255, len(rects) >> 8))
    for (x, y, w, h, c) in rects:
        out += bytes((x, y, w, h, c[0], c[1], c[2], 0))
    path = os.path.join(OUT, name + '.bin')
    os.makedirs(OUT, exist_ok=True)
    with open(path, 'wb') as fh:
        fh.write(out)
    prev = Image.new('RGB', (tw + 16, th + 16), preview_bg)
    p = prev.load()
    for (x, y, w, h, c) in rects:
        for yy in range(y + 8, y + 8 + h):
            for xx in range(x + 8, x + 8 + w):
                p[xx, yy] = c
    prev.resize(((tw + 16) * 2, (th + 16) * 2), Image.NEAREST).save(preview_path)
    print('%s: %dx%d, %d tiles, %d bytes -> %s' % (name, tw, th, len(rects), len(out), path))
    return tw, th


if __name__ == '__main__':
    write_sprite('titlespr', TITLE_H, (104, 150, 114), os.path.join(OUT, 'titlespr_preview.png'))
    write_sprite('noticespr', NOTICE_H, (170, 146, 108), os.path.join(OUT, 'noticespr_preview.png'))
