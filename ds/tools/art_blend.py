#!/usr/bin/env python3
"""Somari Maker: repaint the art atlas in a Sonic x Mario blend, in place.

The owner asked for ground, background, items/power-ups and world objects that look both Sonic and Mario at once.
The blend used here:

  ground     Sonic Green Hill checkerboard soil under a Mario grass cap with scalloped tufts
  brick      Mario brick bond, shaded like the Sonic checker (alternating brick tones, bright top lip)
  hard block Mario bevel, Sonic checker stud in the middle
  ? block    Mario gold face, Sonic checker band along the bottom
  coin       Sonic gold RING (Mario sparkle on it of course)
  grow       Mario mushroom with a Sonic ring instead of spots and a checkered cap band
  bolt       Sonic item monitor (metal frame, dark screen) firing a Mario bolt
  star       Mario star, Sonic checker shading and a sparkle
  door/key   door panels get the checker, a gold ring knocker
  decor      Mario bushes/trees/corals with Sonic checker shading
  background rounded Mario clouds over a Sonic checker hill in every theme

Palette indices are the theme roles, so all 6 themes and 4 art styles keep recolouring the new art.

usage: python3 tools/art_blend.py [--check]      (writes data/art.bin; --check only says what it would do)
       python3 tools/art_blend.py --preview /tmp/sheet.png     (also writes a 4x preview sheet)
"""
import os
import random
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, '..', 'engine', 'maker2d', 'data')
ART = os.path.join(DATA, 'art.bin')
PAL = os.path.join(DATA, 'pal.bin')

OUTLINE, WHITE, DARK = 29, 30, 31
GT, GB, BR, HD, AC = 1, 5, 9, 13, 17          # 4-entry theme ramps (dark -> light)
GOLD, METAL = 21, 25
FIRE, BOLT, LEAF, GLOW = 84, 88, 92, 116
FAR, MID, CLOUD, DA, DB = 96, 100, 104, 108, 112


class Img:
    """A small indexed image: one byte per pixel, 0 = transparent."""

    def __init__(s, w, h, data=None):
        s.w, s.h = w, h
        s.a = bytearray(data) if data is not None else bytearray(w * h)

    def px(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h:
            s.a[y * s.w + x] = c

    def get(s, x, y):
        if 0 <= x < s.w and 0 <= y < s.h:
            return s.a[y * s.w + x]
        return 0

    def rect(s, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                s.px(x, y, c)

    def ell(s, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / (rx + .35)) ** 2 + ((y - cy) / (ry + .35)) ** 2 <= 1:
                    s.px(x, y, c)

    def ring(s, cx, cy, r_out, r_in, c, c_hi=None):
        for y in range(int(cy - r_out) - 1, int(cy + r_out) + 2):
            for x in range(int(cx - r_out) - 1, int(cx + r_out) + 2):
                d = ((x - cx) ** 2 + (y - cy) ** 2) ** .5
                if r_in <= d <= r_out:
                    s.px(x, y, c)
                    if c_hi is not None and (x - cx) + (y - cy) < -r_out * .9:
                        s.px(x, y, c_hi)

    def checker(s, x0, y0, x1, y1, a, b, size=2):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                s.px(x, y, a if ((x // size) + (y // size)) & 1 else b)

    def outline(s, col=OUTLINE):
        """Dark edge around every drawn pixel that touches the empty background."""
        o = bytearray(s.a)
        for y in range(s.h):
            for x in range(s.w):
                if s.a[y * s.w + x]:
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < s.w and 0 <= ny < s.h:
                        v = s.a[ny * s.w + nx]
                        if v and v != col:
                            o[y * s.w + x] = col
                            break
        s.a = o
        return s

    def clear(s):
        s.a = bytearray(s.w * s.h)
        return s


# ------------------------------------------------------------------ sprites in art.bin (offset, w, h)
GROUND, BRICK, HARD, QBLOCK, USED = 0, 4096, 4352, 4608, 5632
COIN, KEY, DOOR, ITEM = 6656, 13568, 13824, 17152
BUSH, TREE, CRYSTAL, TORCH0, TOMB, DEAD, WEED0, CORAL = 40320, 40832, 42368, 44544, 45568, 45952, 47488, 48512
BG, BG_STEP, BG_W, BG_H = 61568, 24576, 256, 96
ATLAS_LEN = 251712


def ground(mask):
    """Sonic checkerboard soil + a Mario grass cap on every cell with open sky above."""
    im = Img(16, 16)
    r = random.Random(mask * 31 + 5)
    open_top = not mask & 1
    global_ = GB
    for y in range(16):
        for x in range(16):
            chk = ((x >> 3) + (y >> 3)) & 1
            im.px(x, y, GB + 2 if chk else GB + 1)
    for x in range(0, 16, 8):
        im.rect(x, 0, x, 15, GB)                 # hard checker seams, like the Green Hill soil
    for y in range(0, 16, 8):
        im.rect(0, y, 15, y, GB)
    for _ in range(10):                          # grit inside the squares
        x, y = r.randrange(16), r.randrange(16)
        if im.get(x, y) == GB + 1:
            im.px(x, y, GB + 3)
    for _ in range(3):                           # pebbles
        x, y = r.randrange(2, 13), r.randrange(9, 14)
        im.px(x, y, GB + 3)
    del global_
    if open_top:
        top = 0 if mask & 2 else 0
        im.rect(0, top, 15, top + 1, GT + 3)     # bright Mario grass lip
        im.rect(0, top + 2, 15, top + 2, GT + 2)
        im.rect(0, top + 3, 15, top + 4, GT + 1)
        for x in range(16):                      # scalloped edge + tufts
            if (x * 5 + mask) % 4 in (0, 1):
                im.px(x, top + 5, GT); im.px(x, top + 6, GT if x % 2 else GB + 2)
            if (x * 7) % 5 == 0:
                im.px(x, top + 5, GT)
            if (x * 3 + mask) % 7 == 0:
                im.px(x, top + 2, GT + 3)
        im.px(3, top + 1, GT + 3); im.px(4, top, GT + 3); im.px(11, top + 1, GT + 3)
    if not mask & 8:                             # side rims
        im.rect(0, 0, 0, 15, OUTLINE)
        im.rect(1, 6 if open_top else 0, 1, 15, GB)
    if not mask & 2:
        im.rect(15, 0, 15, 15, OUTLINE)
        im.rect(14, 6 if open_top else 0, 14, 15, GB)
    if not mask & 4:
        im.rect(0, 15, 15, 15, OUTLINE)
        im.rect(0, 14, 15, 14, GB)
    if open_top:
        im.rect(0, 0, 15, 0, OUTLINE)
        if not mask & 8: im.px(0, 0, 0); im.px(1, 0, OUTLINE); im.px(0, 1, OUTLINE)
        if not mask & 2: im.px(15, 0, 0); im.px(14, 0, OUTLINE); im.px(15, 1, OUTLINE)
        if not mask & 8: im.px(0, 5, 0); im.px(0, 6, OUTLINE)
        if not mask & 2: im.px(15, 5, 0); im.px(15, 6, OUTLINE)
    return im


def brick():
    """Mario brick bond; Sonic checker shading (neighbouring bricks sit one tone apart)."""
    im = Img(16, 16)
    im.rect(0, 0, 15, 15, BR + 2)
    for row in range(2):
        y = row * 8
        off = 4 if row else 0
        im.rect(0, y + 7, 15, y + 7, BR)          # mortar
        im.rect(0, y, 15, y, BR + 3)              # bright lip
        k = 0
        for x in range(off, 16, 8):
            k += 1
            body = BR + 1 if (row + k) & 1 else BR + 2
            im.rect(x + 1, y + 1, x + 6, y + 6, body)
            im.rect(x, y, x, y + 7, BR)           # vertical mortar
            im.rect(x + 1, y + 1, x + 6, y + 1, BR + 3)
            im.px(x + 5, y + 5, BR); im.px(x + 2, y + 6, BR)
    im.rect(0, 0, 15, 0, OUTLINE); im.rect(0, 15, 15, 15, OUTLINE)
    im.rect(0, 0, 0, 15, OUTLINE); im.rect(15, 0, 15, 15, OUTLINE)
    return im


def hard():
    """Mario bevel block with a Sonic checker stud in the middle."""
    im = Img(16, 16)
    im.rect(0, 0, 15, 15, HD + 2); im.rect(1, 1, 14, 1, HD + 3); im.rect(1, 1, 1, 14, HD + 3)
    im.rect(2, 14, 14, 14, HD + 1); im.rect(14, 2, 14, 14, HD + 1)
    for x, y in ((2, 2), (13, 2), (2, 13), (13, 13)):
        im.px(x, y, HD + 3); im.px(x, y + 1, HD + 1)
    im.rect(4, 4, 11, 11, HD)                     # inset
    im.rect(5, 5, 10, 5, HD + 1); im.rect(5, 5, 5, 10, HD + 1)
    im.checker(5, 5, 10, 10, HD + 3, HD + 1, 2)   # Sonic checker stud
    im.rect(0, 0, 15, 0, OUTLINE); im.rect(0, 15, 15, 15, OUTLINE)
    im.rect(0, 0, 0, 15, OUTLINE); im.rect(15, 0, 15, 15, OUTLINE)
    return im


QGLYPH = ['..###..', '.#...#.', '.....#.', '....#..', '...#...', '.......', '...#...']


def qblock(f):
    """Mario ? block, extra gold rim and a Sonic checker band along the bottom."""
    im = Img(16, 16)
    im.rect(0, 0, 15, 15, GOLD + 2); im.rect(1, 1, 14, 1, GOLD + 3); im.rect(1, 1, 1, 14, GOLD + 3)
    im.rect(2, 14, 14, 14, GOLD + 1); im.rect(14, 2, 14, 14, GOLD + 1)
    for x, y in ((2, 2), (13, 2), (2, 13), (13, 13)):
        im.px(x, y, GOLD + 1)
    im.checker(2, 11, 13, 13, GOLD + 1, GOLD + 2, 2)   # checker band
    for y, row in enumerate(QGLYPH):
        for x, ch in enumerate(row):
            if ch == '#':
                im.px(5 + x, 4 + y, GOLD + 1)          # shadow
                im.px(4 + x, 3 + y, GOLD + 3 if f != 3 else 24)
    for k in range(16):                                # shimmer sweep
        x = f * 6 - 4 + k
        if 0 <= x < 15 and 1 <= k < 10 and f:
            im.px(x, k, GOLD + 3 if im.get(x, k) == GOLD + 2 else im.get(x, k))
    im.rect(0, 0, 15, 0, OUTLINE); im.rect(0, 15, 15, 15, OUTLINE)
    im.rect(0, 0, 0, 15, OUTLINE); im.rect(15, 0, 15, 15, OUTLINE)
    return im


def used():
    im = Img(16, 16)
    im.rect(0, 0, 15, 15, METAL + 1); im.rect(1, 1, 14, 1, METAL + 2); im.rect(1, 1, 1, 14, METAL + 2)
    im.rect(2, 14, 14, 14, METAL); im.rect(14, 2, 14, 14, METAL)
    im.checker(4, 4, 11, 11, METAL + 1, METAL, 2)
    im.rect(0, 0, 15, 0, OUTLINE); im.rect(0, 15, 15, 15, OUTLINE)
    im.rect(0, 0, 0, 15, OUTLINE); im.rect(15, 0, 15, 15, OUTLINE)
    return im


def coin(f):
    """Sonic gold ring, thinning as it turns, with a Mario sparkle."""
    im = Img(16, 16)
    w = (6.2, 4.2, 1.0, 4.2)[f]
    if w <= 1.2:
        im.rect(7, 3, 8, 12, GOLD + 1)
        im.rect(7, 3, 7, 12, GOLD + 2)
        im.px(7, 3, GOLD + 3); im.px(8, 12, GOLD)
        im.px(12, 3, WHITE)
        return im.outline()
    r_out = w
    r_in = r_out - 2.4 if f == 0 else r_out - 1.8
    for y in range(16):
        for x in range(16):
            d = ((x - 7.5) ** 2 + (y - 7.5) ** 2) ** .5
            if r_in <= d <= r_out:
                top = (x - 7.5) + (y - 7.5) < -r_out * .7
                im.px(x, y, GOLD + 3 if top else (GOLD + 2 if (x > 7.5) == (y > 7.5) else GOLD + 1))
    im.px(5, 4, WHITE)
    if f == 0:
        im.px(12, 12, WHITE); im.px(13, 11, WHITE)
    return im.outline()


def grow_item():
    """Mario mushroom: red cap, Sonic ring markings, cream stem."""
    im = Img(16, 16)
    im.ell(7.5, 7, 6.4, 5.4, FIRE + 1)
    im.rect(1, 7, 14, 7, FIRE + 1)
    for x in range(2, 14):                            # cap dome shading
        im.px(x, 2 if 2 < x < 13 else 3, FIRE + 2)
    im.ell(7.5, 4.5, 4.4, 2.2, FIRE + 2)
    im.ring(4.5, 6, 2.2, 1.1, WHITE, GOLD + 3)        # ring spots
    im.ring(10.6, 6.2, 2.2, 1.1, WHITE, GOLD + 3)
    im.checker(2, 7, 13, 7, FIRE + 3, FIRE)
    im.rect(4, 8, 11, 13, CLOUD + 1)                  # stem
    im.rect(4, 8, 4, 13, CLOUD + 3); im.rect(11, 8, 11, 13, CLOUD)
    im.rect(5, 12, 10, 13, CLOUD + 2)
    im.px(6, 9, DARK); im.px(9, 9, DARK)
    return im.outline()


def bolt_item():
    """Sonic item monitor with a Mario bolt on the screen."""
    im = Img(16, 16)
    im.rect(1, 1, 14, 14, METAL + 1)
    im.rect(1, 1, 14, 1, METAL + 3); im.rect(1, 1, 1, 14, METAL + 3)
    im.rect(2, 14, 14, 14, METAL); im.rect(14, 2, 14, 14, METAL)
    im.rect(3, 3, 12, 12, DARK)                       # screen
    for y in range(3, 13, 2):                         # scan lines
        for x in range(3, 13):
            im.px(x, y, 31)
    for y, x in ((4, 9), (5, 8), (6, 7), (7, 8), (7, 9), (8, 10), (9, 9), (10, 8), (11, 7), (11, 8)):
        im.px(x, y, BOLT + 2); im.px(x + 1, y, BOLT + 3)
    im.px(4, 4, WHITE); im.px(5, 4, METAL + 3)        # glass glint
    return im.outline()


def star_item():
    """Mario star with Sonic checker shading and a sparkle."""
    im = Img(16, 16)
    import math
    pts = []
    for i in range(10):
        r = 7 if i % 2 == 0 else 3
        a = -math.pi / 2 + i * math.pi / 5
        pts.append((7.5 + r * math.cos(a), 8 + r * math.sin(a)))
    for y in range(16):
        for x in range(16):
            inside = False
            j = 9
            for i in range(10):
                yi, yj = pts[i][1], pts[j][1]
                if (yi > y) != (yj > y):
                    xi, xj = pts[i][0], pts[j][0]
                    if x < xi + (y - yi) * (xj - xi) / (yj - yi + 1e-9):
                        inside = not inside
                j = i
            if inside:
                im.px(x, y, GLOW + 2 if ((x >> 1) + (y >> 1)) & 1 else GLOW + 1)
    for x in range(4, 11):
        im.px(x, 7, GLOW + 3)
    im.px(7, 6, WHITE); im.px(8, 6, WHITE); im.px(13, 3, WHITE); im.px(2, 11, GLOW + 3)
    return im.outline()


def door():
    """Keep the door, add the checker to its panels and a gold ring knocker."""
    im = Img(16, 16)
    im.rect(1, 0, 14, 15, 54); im.rect(1, 0, 14, 1, 55)
    im.checker(2, 3, 13, 14, 53, 54, 2)
    im.rect(2, 2, 7, 15, 53); im.rect(8, 2, 13, 15, 54)
    im.rect(7, 2, 8, 15, 52); im.rect(2, 2, 7, 2, 55); im.rect(8, 2, 13, 2, 55)
    im.ring(11, 8, 1.8, .8, GOLD + 2, GOLD + 3)
    im.rect(0, 0, 15, 0, OUTLINE); im.rect(0, 15, 15, 15, OUTLINE)
    im.rect(0, 0, 0, 15, OUTLINE); im.rect(15, 0, 15, 15, OUTLINE)
    return im


def bush():
    """Mario bush shape with Sonic checker shading (32x16)."""
    im = Img(32, 16)
    for cx, cy, rx, ry in ((8, 10, 8, 5.5), (16, 8, 8.5, 7), (24, 10, 7.5, 5.5)):
        im.ell(cx, cy, rx, ry, DA + 1)
    im.rect(0, 11, 31, 15, DA + 1)
    im.checker(1, 6, 30, 14, DA + 2, DA + 1, 2)
    im.ell(8, 7.5, 5, 2.6, DA + 3); im.ell(16, 5.5, 5.5, 2.8, DA + 3); im.ell(24, 7.5, 4.5, 2.2, DA + 3)
    return im.outline()


def tree():
    """Green Hill tree: rounded canopy with the checker, stout trunk (32x48)."""
    im = Img(32, 48)
    im.rect(13, 26, 18, 46, DB + 1); im.rect(13, 26, 13, 46, DB + 2); im.rect(18, 26, 18, 46, DB)
    im.rect(11, 45, 20, 46, DB + 1)
    im.ell(16, 15, 14, 12, DA + 1)
    im.ell(16, 13, 13, 11, DA + 2)
    im.checker(3, 4, 28, 26, DA + 2, DA + 1, 2)
    im.ell(11, 8, 6, 3.4, DA + 3); im.ell(21, 7, 5, 2.8, DA + 3)
    for x in range(4, 29, 5):
        for y in range(12, 24, 4):
            im.px(x, y, DA + 3)
    return im.outline()


def deadtree():
    """Bare tree with a checker trunk (32x48)."""
    im = Img(32, 48)
    im.rect(14, 20, 18, 46, DB + 1)
    im.checker(14, 20, 18, 46, DB + 1, DB, 2)
    im.rect(14, 20, 14, 46, DB + 2); im.rect(18, 20, 18, 46, DB)
    for x0, y0, x1, y1 in ((15, 26, 6, 14), (17, 22, 27, 8), (15, 34, 4, 28), (18, 30, 28, 24)):
        steps = max(abs(x1 - x0), abs(y1 - y0))
        for k in range(steps + 1):
            x = x0 + (x1 - x0) * k // max(steps, 1)
            y = y0 + (y1 - y0) * k // max(steps, 1)
            im.px(x, y, DB + 1); im.px(x + 1, y, DB)
    im.px(5, 13, DB + 2); im.px(26, 7, DB + 2)
    return im.outline()


def weed(high):
    """Twin leaves with checker speckle (16x32)."""
    im = Img(16, 32)
    for base in (0, 1):
        for y in range(4 + base * 4, 32):
            t = (y - (4 + base * 4)) / 28
            w = 1 + int(3.2 * (1 - t))
            xc = 8 + (-4 if base else 4) + int((t - .5) * 2)
            im.rect(xc - w, y, xc + w, y, LEAF + 1 if w > 1 else LEAF)
    im.checker(2, 12, 13, 30, LEAF + 2, LEAF + 1, 2)
    for y in range(2, 30, 3):
        im.px(8, y, LEAF + 3)
    return im.outline()


def coral():
    """Branching coral with checker tips (32x24)."""
    im = Img(32, 24)
    bases = [(4, 6), (10, 10), (16, 14), (22, 10), (28, 6)]
    for bx, top in bases:
        for y in range(top, 24):
            im.rect(bx - 1, y, bx + 1, y, DB + 1)
        im.ell(bx, top, 2.6, 2.4, DB + 2)
    im.checker(2, 16, 29, 22, DB + 1, DB, 2)
    for bx, top in bases:
        im.px(bx - 1, top - 1, DB + 3)
    return im.outline()


def tomb():
    """Headstone with a checker plinth (16x24)."""
    im = Img(16, 24)
    im.ell(7.5, 8, 5.5, 5.5, HD + 1)
    im.rect(2, 8, 13, 19, HD + 1)
    im.rect(2, 8, 2, 19, HD + 2); im.rect(13, 8, 13, 19, HD)
    im.checker(2, 15, 13, 19, HD + 1, HD, 2)
    im.rect(6, 5, 9, 12, HD); im.rect(6, 7, 9, 8, HD)
    im.rect(1, 20, 14, 22, DB + 1); im.checker(1, 20, 14, 22, DB + 1, DB, 2)
    return im.outline()


def background(th, im):
    """Every theme gets rounded Mario clouds over Sonic checker hills."""
    r = random.Random(th * 7 + 3)

    def cloud(x, y, s):
        im.ell(x, y, 7 * s, 4 * s, CLOUD + 1)
        im.ell(x - 6 * s, y + 1.5 * s, 4.5 * s, 3 * s, CLOUD + 1)
        im.ell(x + 6 * s, y + 1 * s, 4 * s, 3.2 * s, CLOUD + 1)
        im.ell(x - 2 * s, y - 2 * s, 4 * s, 3 * s, CLOUD + 2)
        im.ell(x + 3 * s, y - 1 * s, 3 * s, 2.4 * s, CLOUD + 2)
        im.rect(x - 10 * s, y + 3 * s, x + 10 * s, y + 4 * s, CLOUD)
        im.ell(x - 2 * s, y - 3 * s, 2.5 * s, 1.6 * s, CLOUD + 3)

    for cx, cy, s in ((34, 22, 1), (104, 14, 1), (170, 28, 1), (232, 18, 1)):
        cloud(cx, cy, s)
    # checker band along the near hill, wrapped so the 256 px strip still tiles
    base = 74 if th in (0, 4, 5) else 78
    for y in range(base, BG_H):
        for x in range(BG_W):
            v = im.get(x, y)
            if v and ((x >> 3) + (y >> 3)) & 1:
                im.px(x, y, v - 1 if v > 1 else v)
            elif v:
                im.px(x, y, v + 1 if v < 127 else v)
    # solder the strip at the wrap edge: the same pattern on both sides
    for y in range(BG_H):
        im.px(BG_W - 1, y, im.get(0, y))
    for _ in range(24):
        x, y = r.randrange(4, BG_W - 4), r.randrange(20, 50)
        im.px(x, y, WHITE)
    return im


def read_atlas():
    with open(ART, 'rb') as f:
        return bytearray(f.read())


def write_sprite(buf, off, im):
    assert len(im.a) >= im.w * im.h, 'sprite buffer too small'
    buf[off:off + im.w * im.h] = im.a[:im.w * im.h]


def palette_rgb(th, st):
    with open(PAL, 'rb') as f:
        d = f.read()
    base = (th * 4 + st) * 128 * 2
    out = [(0, 0, 0)]
    for i in range(1, 128):
        v = struct.unpack_from('<H', d, base + i * 2)[0]
        out.append(((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3))
    return out


def write_png(path, w, h, rows):
    raw = b''.join(b'\0' + bytes(r) for r in rows)

    def chunk(tag, data):
        c = struct.pack('>I', len(data)) + tag + data
        return c + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)

    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')
    with open(path, 'wb') as f:
        f.write(png)


def preview(buf, path, th=0, st=1, scale=4):
    """A sheet of the repainted pieces, at 4x, so the look can be checked without a DS."""
    pal = palette_rgb(th, st)
    cells = [('ground0', GROUND, 16, 16), ('ground5', GROUND + 5 * 256, 16, 16), ('brick', BRICK, 16, 16),
             ('hard', HARD, 16, 16), ('q0', QBLOCK, 16, 16), ('used', USED, 16, 16),
             ('coin0', COIN, 16, 16), ('coin1', COIN + 256, 16, 16), ('coin2', COIN + 512, 16, 16),
             ('grow', ITEM, 16, 16), ('bolt', ITEM + 256, 16, 16), ('star', ITEM + 512, 16, 16),
             ('door', DOOR, 16, 16), ('key', KEY, 16, 16),
             ('bush', BUSH, 32, 16), ('tree', TREE, 32, 48), ('dead', DEAD, 32, 48), ('coral', CORAL, 32, 24),
             ('tomb', TOMB, 16, 24), ('weed', WEED0, 16, 32), ('torch', TORCH0, 16, 32), ('crystal', CRYSTAL, 32, 32)]
    pad = 4
    w = sum(c[2] + pad for c in cells if c[3] <= 24) + pad
    # simple two-row layout: small sprites on top, tall ones below
    row1 = [c for c in cells if c[3] <= 24]
    row2 = [c for c in cells if c[3] > 24]
    W = max(sum(c[2] + pad for c in row1), sum(c[2] + pad for c in row2)) + pad
    H = 24 + pad + max([c[3] for c in row2] + [0]) + pad
    rows = [bytearray([40, 40, 70] * (W * scale)) for _ in range(H * scale)]

    def draw(cells_, y0):
        x0 = pad
        for name, off, cw, ch in cells_:
            for y in range(ch):
                for x in range(cw):
                    v = buf[off + y * cw + x]
                    r, g, b = pal[v] if v else (0, 0, 0)
                    if not v:
                        r, g, b = 40, 40, 70
                    for sy in range(scale):
                        for sx in range(scale):
                            px_, py_ = (x0 + x) * scale + sx, (y0 + y) * scale + sy
                            if py_ < H * scale and px_ < W * scale:
                                rows[py_][px_ * 3:px_ * 3 + 3] = bytes((r, g, b))
            x0 += cw + pad

    draw(row1, pad)
    draw(row2, pad + 24 + pad)
    write_png(path, W * scale, H * scale, rows)
    # a background strip too
    bw, bh = BG_W, BG_H
    rows = [bytearray() for _ in range(bh * scale)]
    for y in range(bh):
        for x in range(bw):
            v = buf[BG + y * bw + x]
            r, g, b = pal[v] if v else (0, 0, 0)
            line = bytes((r, g, b)) * scale
            for sy in range(scale):
                rows[y * scale + sy] += line
    write_png(path.replace('.png', '_bg.png'), bw * scale, bh * scale, rows)


def main():
    args = sys.argv[1:]
    check = '--check' in args
    buf = read_atlas()
    if len(buf) != ATLAS_LEN:
        print('art.bin is %d bytes, expected %d: regenerating the whole atlas needs the old tools' % (len(buf), ATLAS_LEN))
        return 1
    for m in range(16):
        write_sprite(buf, GROUND + m * 256, ground(m))
    write_sprite(buf, BRICK, brick())
    write_sprite(buf, HARD, hard())
    for f in range(4):
        write_sprite(buf, QBLOCK + f * 256, qblock(f))
    write_sprite(buf, USED, used())
    for f in range(4):
        write_sprite(buf, COIN + f * 256, coin(f))
    write_sprite(buf, ITEM, grow_item())
    write_sprite(buf, ITEM + 256, bolt_item())
    write_sprite(buf, ITEM + 512, star_item())
    write_sprite(buf, DOOR, door())
    write_sprite(buf, BUSH, bush())
    write_sprite(buf, TREE, tree())
    write_sprite(buf, DEAD, deadtree())
    for k in range(2):
        write_sprite(buf, WEED0 + k * 512, weed(k))
    write_sprite(buf, CORAL, coral())
    write_sprite(buf, TOMB, tomb())
    for t in range(6):
        off = BG + t * BG_STEP
        im = Img(BG_W, BG_H, buf[off:off + BG_STEP])
        write_sprite(buf, off, background(t, im))
    if '--preview' in args:
        i = args.index('--preview')
        preview(buf, args[i + 1] if i + 1 < len(args) else '/tmp/art_preview.png')
        print('preview written')
    if check:
        print('art.bin repainted in memory: %d bytes' % len(buf))
        return 0
    with open(ART, 'wb') as f:
        f.write(buf)
    print('wrote %s (%d bytes)' % (os.path.relpath(ART), len(buf)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
