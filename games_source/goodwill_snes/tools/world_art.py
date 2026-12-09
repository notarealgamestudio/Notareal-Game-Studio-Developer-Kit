"""Procedural pixel art for Super Moonlight Holler's maps.

Ground metatiles go on BG2 (opaque terrain); everything standing on the ground goes on the overlay layer (BG1,
transparent background), so one terrain palette and one object palette can meet in the same 16x16 square.
Each function returns a 16x16 Pic (or a grid of them for big objects).  Colour numbers refer to palettes.py."""
from __future__ import annotations

import math
import random

from gfxkit import Pic

# palette slots (BG palette numbers)
P_FIELD, P_FLORA, P_WOOD, P_STONE, P_CROPS, P_MISC = 2, 3, 4, 5, 6, 7

SOLID, WATER, TILL, FLOOR = 1, 2, 4, 8
# overlay object kinds kept in the property byte's high bits (bits 4-7), read by the game
K_NONE, K_WEED, K_STONE, K_TWIG, K_STUMP, K_BOULDER, K_CROP, K_FORAGE, K_LOG, K_TREE, K_MACHINE, K_ORE, K_SAPLING, K_FEST, K_FRUIT = 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14


def kind(k):
    return k << 4


# ---------------------------------------------------------------- ground
def grass(seed):
    """Lush grass: bright base, darker tufts, little shiny blades."""
    p = Pic(16, 16, 1)
    rnd = random.Random(seed)
    for _ in range(10):
        x, y = rnd.randrange(16), rnd.randrange(16)
        p.set(x, y, 3)
        p.set(x + 1, y, 3)
        p.set(x, y - 1, 2)
    for _ in range(8):
        x, y = rnd.randrange(16), rnd.randrange(16)
        p.set(x, y, 2)
    for _ in range(4 if seed % 3 else 7):
        x, y = rnd.randrange(16), rnd.randrange(15)
        p.set(x, y, 4)
        p.set(x, y + 1, 2)
    return p


def path(seed):
    """Rounded cobbles with soft cracks between them."""
    p = Pic(16, 16, 6)
    rnd = random.Random(seed)
    for (cx, cy) in ((3, 3), (10, 2), (6, 8), (13, 9), (2, 12), (9, 14), (14, 15)):
        cx += rnd.uniform(-0.6, 0.6)
        cy += rnd.uniform(-0.6, 0.6)
        p.ellipse(cx, cy, 3.1, 2.6, 5)
        p.set(int(cx) - 1, int(cy) - 1, 4 if seed % 2 else 5)
    for y in range(16):
        for x in range(16):
            if p.get(x, y) == 6 and (x + y + seed) % 5 == 0:
                p.set(x, y, 7)
    return p


def tilled(wet):
    a, b = (10, 11) if wet else (8, 9)
    p = Pic(16, 16, a)
    for y in (3, 4, 11, 12):
        for x in range(1, 15):
            p.set(x, y, b)
    p.noise([b], 5 if wet else 3, 0.08)
    if not wet:
        for x in range(2, 14, 3):
            p.set(x, 2, 7)
            p.set(x + 1, 10, 7)
    return p


def water_set():
    """The 16 shore pieces: water with grass on the sides given by bits N=1 E=2 S=4 W=8 being land."""
    out = {}
    for mask in range(16):
        p = Pic(16, 16, 13)
        rnd = random.Random(40 + mask)
        for _ in range(10):
            x, y = rnd.randrange(14), rnd.randrange(16)
            p.set(x, y, 12)
            p.set(x + 1, y, 12)
        for _ in range(4):
            x, y = rnd.randrange(15), rnd.randrange(16)
            p.set(x, y, 14)
        for y in range(16):
            for x in range(16):
                land = ((mask & 1) and y < 4) or ((mask & 4) and y > 11) or ((mask & 8) and x < 4) or ((mask & 2) and x > 11)
                edge = ((mask & 1) and y == 4) or ((mask & 4) and y == 11) or ((mask & 8) and x == 4) or ((mask & 2) and x == 11)
                if land:
                    p.set(x, y, 1 if (x * 3 + y * 5) % 7 else 3)
                elif edge:
                    p.set(x, y, 15)
        out[mask] = p
    return out


def sand():
    p = Pic(16, 16, 5)
    p.noise([6, 15], 77, 0.12)
    return p


def rock_ground(seed):
    p = Pic(16, 16, 6)
    p.noise([5, 7], seed, 0.25)
    return p


# ---------------------------------------------------------------- overlay: nature
def tree(kind_="oak"):
    """2 wide x 3 tall: rows 0-1 canopy (priority, drawn over the player), row 2 trunk (solid)."""
    big = Pic(32, 48, 0)
    if kind_ == "pine":
        for i, (cy, r) in enumerate(((10, 7), (18, 10), (27, 13), (34, 15))):
            for y in range(cy - r // 2, cy + r // 2 + 2):
                half = int((y - (cy - r // 2)) * 1.1) + 2
                for x in range(16 - half, 16 + half):
                    big.set(x, y, 2 if (x + y) % 5 else 5)
        big.outline(1)
        for y in range(2, 38):
            for x in range(32):
                if big.get(x, y) == 2 and x > 16 and (x + y) % 3 == 0:
                    big.set(x, y, 5)
                elif big.get(x, y) == 2 and x < 13 and (x * y) % 5 == 0:
                    big.set(x, y, 3)
        big.rect(13, 38, 18, 45, 6)
        big.rect(17, 38, 18, 45, 7)
    else:
        blobs = ((16, 15, 12), (8, 21, 8), (24, 21, 8), (16, 7, 8), (16, 27, 9), (9, 11, 6), (23, 11, 6))
        for cx, cy, r in blobs:
            big.disc(cx, cy, r, 3)
        # light from the top left: each leafy clump is lit on its upper left and shaded below
        for y in range(40):
            for x in range(32):
                if big.get(x, y) != 3:
                    continue
                best = min(blobs, key=lambda b: ((x - b[0]) ** 2 + (y - b[1]) ** 2) / b[2] ** 2)
                dx, dy = (x - best[0]) / best[2], (y - best[1]) / best[2]
                lit = -dx * 0.6 - dy * 0.8
                if lit > 0.45:
                    big.set(x, y, 4)
                elif lit < -0.55:
                    big.set(x, y, 5)
                elif lit < -0.2:
                    big.set(x, y, 2)
                if y > 30:
                    big.set(x, y, 5 if big.get(x, y) != 4 else 2)
        rnd = random.Random(9 if kind_ == "oak" else 11)
        for _ in range(28):
            x, y = rnd.randrange(32), rnd.randrange(34)
            if big.get(x, y) in (3, 4):
                big.set(x, y, 2)
                big.set(x + 1, y - 1, 4 if big.get(x + 1, y - 1) else 0)
        big.outline(1)
        if kind_ == "fruit":
            for (x, y) in ((8, 14), (20, 10), (24, 22), (12, 26), (17, 19)):
                big.disc(x, y, 1.8, 9)
                big.set(x - 1, y - 1, 11)
        big.rect(13, 34, 18, 44, 6)
        big.rect(16, 34, 18, 44, 7)
        big.rect(11, 42, 20, 45, 6)
        big.set(14, 37, 8)
        big.set(14, 40, 8)
    for y in range(32, 48):
        for x in range(32):
            if big.get(x, y) == 0 and y >= 40:
                pass
    big.outline(1)
    # soft ground shadow around the trunk
    for y in range(43, 48):
        for x in range(4, 28):
            if big.get(x, y) == 0 and ((x - 16) / 12) ** 2 + ((y - 45) / 2.6) ** 2 <= 1:
                big.set(x, y, 5)
    return split(big)


def split(big):
    rows = []
    for my in range(big.h // 16):
        row = []
        for mx in range(big.w // 16):
            p = Pic(16, 16, 0)
            for y in range(16):
                for x in range(16):
                    p.set(x, y, big.get(mx * 16 + x, my * 16 + y))
            row.append(p)
        rows.append(row)
    return rows


def bush(berries=False):
    p = Pic(16, 16, 0)
    p.disc(8, 9, 7, 3)
    p.disc(5, 8, 4, 4)
    p.noise([2, 5], 21, 0.2, 2, 4, 13, 14)
    for x, y in ((3, 7), (6, 5)):
        p.set(x, y, 4)
    if berries:
        for x, y in ((5, 9), (10, 7), (9, 12), (12, 10)):
            p.set(x, y, 9)
    p.outline(1)
    return p


def flowers(c):
    p = Pic(16, 16, 0)
    rnd = random.Random(c)
    for _ in range(4):
        x, y = rnd.randrange(2, 13), rnd.randrange(3, 13)
        p.set(x, y + 1, 3)
        p.set(x, y + 2, 3)
        p.set(x - 1, y, c)
        p.set(x + 1, y, c)
        p.set(x, y - 1, c)
        p.set(x, y + 1, c)
        p.set(x, y, 10 if c != 10 else 11)
    return p


def flower_bed(c1, c2):
    """A tidy bed of flowers with leaves, edged with soil."""
    p = Pic(16, 16, 0)
    p.rect(0, 10, 15, 15, 7)
    p.rect(0, 10, 15, 10, 6)
    for i, x in enumerate(range(1, 16, 3)):
        c = c1 if i % 2 else c2
        p.line(x, 13, x, 8, 3)
        p.set(x + 1, 10, 4)
        p.disc(x + 0.5, 6.5 + (i % 2), 1.8, c)
        p.set(x, 6 + (i % 2), 11 if c != 11 else 10)
    p.outline(1)
    return p


def hedge(part):
    """Trimmed hedge, tiles left to right: l, m, r."""
    p = Pic(16, 16, 0)
    x0 = 2 if part == "l" else 0
    x1 = 13 if part == "r" else 15
    p.rect(x0, 3, x1, 14, 3)
    p.rect(x0, 3, x1, 5, 4)
    p.rect(x0, 11, x1, 14, 2)
    rnd = random.Random(len(part))
    for _ in range(14):
        x, y = rnd.randint(x0, x1), rnd.randint(4, 13)
        p.set(x, y, 5 if y > 8 else 4)
    p.outline(1)
    return p


def weeds(seed):
    p = Pic(16, 16, 0)
    rnd = random.Random(seed)
    for i in range(7):
        x = 3 + i * 1.6 + rnd.random()
        h = rnd.randint(5, 9)
        p.line(x, 14, x + rnd.uniform(-2, 2), 14 - h, 8 if i % 2 else 9)
        p.set(int(x), 14 - h, 10)
    p.outline(1)
    return p


def stone(seed):
    p = Pic(16, 16, 0)
    p.ellipse(8, 10, 6, 4.5, 3)
    p.ellipse(7, 9, 4.5, 3, 2)
    p.set(5, 8, 5)
    p.set(6, 7, 5)
    p.noise([4], seed, 0.1, 3, 9, 13, 13)
    p.outline(1)
    return p


def twig():
    p = Pic(16, 16, 0)
    p.line(2, 11, 13, 7, 6)
    p.line(3, 12, 13, 8, 7)
    p.line(8, 9, 10, 5, 6)
    p.outline(1)
    return p


def stump():
    big = Pic(32, 32, 0)
    big.ellipse(16, 21, 12, 8, 6)
    big.rect(4, 14, 27, 22, 6)
    big.ellipse(16, 14, 12, 6, 11)
    big.ellipse(16, 14, 9, 4, 12)
    big.ellipse(16, 14, 5, 2, 11)
    big.rect(4, 18, 27, 25, 7)
    big.ellipse(16, 25, 12, 4, 7)
    big.outline(1)
    return split(big)


def boulder():
    big = Pic(32, 32, 0)
    big.ellipse(16, 18, 14, 11, 3)
    big.ellipse(13, 15, 9, 7, 2)
    big.ellipse(11, 12, 4, 3, 5)
    big.noise([4], 99, 0.08, 4, 18, 28, 28)
    big.outline(1)
    return split(big)


def log():
    big = Pic(32, 16, 0)
    big.rect(2, 4, 29, 13, 6)
    big.rect(2, 10, 29, 13, 7)
    big.ellipse(29, 8, 3, 5, 11)
    big.ellipse(29, 8, 1.5, 3, 12)
    big.outline(1)
    return split(big)[0]


# ---------------------------------------------------------------- overlay: farm & village objects (WOOD palette)
def fence(kind_):
    """White picket fence."""
    p = Pic(16, 16, 0)
    if kind_ == "h":
        p.rect(0, 7, 15, 8, 11)
        p.rect(0, 11, 15, 11, 12)
        for x in (1, 6, 11):
            p.rect(x, 3, x + 2, 14, 11)
            p.set(x + 1, 2, 11)
            p.rect(x + 2, 4, x + 2, 14, 12)
    elif kind_ == "post":
        p.rect(6, 2, 9, 14, 11)
        p.rect(9, 3, 9, 14, 12)
        p.set(7, 1, 11)
        p.set(8, 1, 11)
    else:
        p.rect(6, 0, 9, 15, 11)
        p.rect(9, 0, 9, 15, 12)
        for y in (3, 11):
            p.rect(5, y, 10, y + 1, 11)
    p.outline(1)
    return p


def sign():
    p = Pic(16, 16, 0)
    p.rect(7, 9, 8, 15, 3)
    p.rect(2, 2, 13, 9, 2)
    p.rect(2, 8, 13, 9, 3)
    for x in range(4, 12, 2):
        p.set(x, 5, 11)
    p.outline(1)
    return p


def mailbox():
    p = Pic(16, 16, 0)
    p.rect(7, 8, 8, 15, 4)
    p.rect(3, 2, 12, 8, 13)
    p.rect(3, 2, 12, 3, 14)
    p.rect(11, 3, 12, 5, 5)
    p.outline(1)
    return p


def shipping_bin():
    big = Pic(32, 16, 0)
    big.rect(1, 4, 30, 15, 3)
    big.rect(1, 4, 30, 6, 2)
    for x in range(4, 30, 5):
        big.rect(x, 7, x, 15, 4)
    big.rect(1, 1, 30, 4, 4)
    big.rect(13, 8, 18, 11, 15)
    big.outline(1)
    return split(big)[0]


def lamp():
    big = Pic(16, 32, 0)
    big.rect(7, 8, 8, 30, 12)
    big.rect(4, 2, 11, 8, 13)
    big.rect(5, 3, 10, 7, 15)
    big.rect(5, 29, 10, 31, 13)
    big.outline(1)
    return [r[0] for r in split(big)]


def barrel():
    p = Pic(16, 16, 0)
    p.ellipse(8, 9, 6, 6, 3)
    p.rect(2, 6, 13, 12, 3)
    p.rect(2, 7, 13, 7, 12)
    p.rect(2, 11, 13, 11, 12)
    p.ellipse(8, 4, 6, 2, 2)
    p.outline(1)
    return p


def crate():
    p = Pic(16, 16, 0)
    p.rect(2, 3, 13, 14, 2)
    p.line(2, 3, 13, 14, 3)
    p.line(13, 3, 2, 14, 3)
    p.rect(2, 3, 13, 4, 4)
    p.outline(1)
    return p


def bench():
    big = Pic(32, 16, 0)
    big.rect(2, 3, 29, 6, 2)
    big.rect(2, 8, 29, 10, 3)
    big.rect(4, 11, 5, 15, 4)
    big.rect(26, 11, 27, 15, 4)
    big.outline(1)
    return split(big)[0]


def well():
    big = Pic(32, 32, 0)
    big.rect(4, 2, 27, 5, 6)
    big.rect(6, 5, 7, 18, 3)
    big.rect(24, 5, 25, 18, 3)
    big.ellipse(16, 22, 12, 7, 12)
    big.rect(4, 18, 27, 27, 12)
    big.ellipse(16, 18, 10, 4, 9)
    big.ellipse(16, 18, 8, 3, 1)
    for x in range(5, 28, 5):
        big.rect(x, 20, x, 27, 13)
    big.outline(1)
    return split(big)


def notice_board():
    big = Pic(32, 32, 0)
    big.rect(3, 26, 5, 31, 4)
    big.rect(26, 26, 27, 31, 4)
    big.rect(1, 4, 30, 26, 3)
    big.rect(3, 6, 28, 24, 2)
    for (x, y) in ((6, 9), (16, 8), (8, 16), (19, 15)):
        big.rect(x, y, x + 6, y + 5, 10)
        big.set(x + 3, y, 5)
    big.rect(0, 2, 31, 4, 4)
    big.outline(1)
    return split(big)


# ---------------------------------------------------------------- buildings (WOOD layout palettes)
def building_pic(w, door=None, windows=(), sign=None, chimney=None):
    """A cute house front w metatiles wide and 4 tall: roof rows 0-1, wall rows 2-3.  Colours in the WOOD
    layout: siding 2-4, roof 5-7, glass 8-9, trim 10, door 11, stone 12-14, light 15."""
    W, H = w * 16, 80
    big = Pic(W, H, 0)
    roof_bottom = 34
    # walls: horizontal siding
    big.rect(2, roof_bottom - 2, W - 3, H - 4, 2)
    for y in range(roof_bottom, H - 4, 3):
        big.rect(2, y, W - 3, y, 3)
    big.rect(W - 5, roof_bottom - 2, W - 3, H - 4, 3)
    big.rect(2, roof_bottom - 1, W - 3, roof_bottom, 4)     # shadow under the eaves
    big.rect(1, H - 4, W - 2, H - 1, 13)                   # stone foundation
    for x in range(2, W - 2, 5):
        big.rect(x, H - 3, x + 3, H - 2, 12)
    # roof: rounded shingle rows in pastel, with a lighter ridge
    for y in range(0, roof_bottom):
        inset = max(0, 5 - y)
        for x in range(inset, W - inset):
            row = y // 4
            big.set(x, y, 5 if (x + (row % 2) * 3) % 6 else 6)
        if y % 4 == 3:
            for x in range(inset, W - inset):
                big.set(x, y, 6)
    big.rect(3, 0, W - 4, 1, 10)
    big.rect(0, roof_bottom - 4, W - 1, roof_bottom - 2, 7)
    big.rect(0, roof_bottom - 5, W - 1, roof_bottom - 5, 6)
    if chimney is not None:
        x0 = chimney * 16 + 4
        big.rect(x0, 0, x0 + 7, 13, 13)
        big.rect(x0 - 1, 0, x0 + 8, 2, 12)
        big.rect(x0 + 5, 3, x0 + 7, 13, 14)
    for wx in windows:
        x0 = wx * 16 + 2
        y0 = roof_bottom + 5
        big.rect(x0 - 2, y0, x0 - 1, y0 + 14, 6)           # shutters
        big.rect(x0 + 12, y0, x0 + 13, y0 + 14, 6)
        big.rect(x0, y0, x0 + 11, y0 + 14, 10)
        big.rect(x0 + 1, y0 + 1, x0 + 10, y0 + 13, 9)
        big.rect(x0 + 1, y0 + 1, x0 + 5, y0 + 6, 8)
        big.rect(x0 + 2, y0 + 2, x0 + 3, y0 + 2, 10)
        big.rect(x0 + 6, y0 + 1, x0 + 6, y0 + 13, 10)
        big.rect(x0 + 1, y0 + 7, x0 + 10, y0 + 7, 10)
        big.rect(x0 - 1, y0 + 15, x0 + 12, y0 + 17, 4)     # flower box
        for fx in range(x0, x0 + 12, 2):
            big.set(fx, y0 + 14, 5 if fx % 4 else 10)
            big.set(fx + 1, y0 + 13, 5 if fx % 4 else 10)
    if door is not None:
        x0 = door * 16 + 2
        big.rect(x0 - 1, H - 31, x0 + 12, H - 4, 10)
        big.rect(x0 + 1, H - 29, x0 + 10, H - 4, 11)
        big.rect(x0 + 2, H - 28, x0 + 9, H - 4, 5)
        big.rect(x0 + 2, H - 28, x0 + 9, H - 27, 6)
        big.rect(x0 + 3, H - 25, x0 + 8, H - 19, 8)        # door window
        big.rect(x0 + 3, H - 25, x0 + 5, H - 23, 10)
        big.rect(x0 + 2, H - 16, x0 + 9, H - 16, 6)
        big.set(x0 + 8, H - 12, 15)
        big.set(x0 + 8, H - 11, 15)
        big.rect(x0 - 2, H - 3, x0 + 13, H - 1, 12)        # front step
    if sign is not None:
        x0 = sign * 16 + 1
        big.rect(x0, 19, x0 + 13, 28, 11)
        big.rect(x0 + 1, 20, x0 + 12, 27, 10)
        for x in range(x0 + 3, x0 + 11, 2):
            big.set(x, 22, 7)
            big.set(x, 24, 7)
            big.set(x + 1, 23, 7)
    big.outline(1)
    return split(big)


def building_parts():
    """Pieces that build any building: (row, part) -> Pic.  part: L, M, R, win, door, sign, chim."""
    base = building_pic(3)
    deco = building_pic(3, door=1, sign=1, chimney=1)
    win = building_pic(3, windows=(1,))
    parts = {}
    for r in range(5):
        parts[(r, "L")] = base[r][0]
        parts[(r, "M")] = base[r][1]
        parts[(r, "R")] = base[r][2]
    parts[(0, "chim")] = deco[0][1]
    parts[(1, "sign")] = deco[1][1]
    parts[(2, "win")] = win[2][1]
    parts[(3, "win")] = win[3][1]
    parts[(4, "door")] = deco[4][1]
    parts[(3, "doortop")] = deco[3][1]
    return parts


def windmill():
    """The Old Holler Mill: 4 wide x 6 tall.  Stone tower, wooden cap, four lattice sails (WOOD layout)."""
    big = Pic(64, 96, 0)
    for y in range(38, 94):
        half = 11 + (y - 38) // 6
        big.rect(32 - half, y, 31 + half, y, 13)
        big.set(32 - half, y, 14)
        big.set(31 + half, y, 14)
        big.set(33 - half, y, 12)
    for y in range(42, 94, 6):
        off = (y // 6) % 2 * 4
        for x in range(14 + off, 50, 8):
            if big.get(x, y) == 13:
                big.rect(x, y, x + 4, y, 14)
    big.rect(26, 77, 37, 93, 11)
    big.ellipse(31.5, 77, 5.5, 3.5, 11)
    big.rect(28, 79, 35, 93, 4)
    big.rect(31, 79, 32, 93, 11)
    big.rect(29, 54, 34, 61, 10)
    big.rect(30, 55, 33, 60, 9)
    big.ellipse(32, 38, 15, 8, 6)
    big.rect(17, 36, 46, 40, 7)
    big.ellipse(32, 35, 12, 5, 5)
    hub = (32, 30)
    for ang in (40, 130, 220, 310):
        a = math.radians(ang)
        for t in range(4, 31):
            cx, cy = hub[0] + math.cos(a) * t, hub[1] + math.sin(a) * t
            for sdev in range(0, 6):
                px, py = cx - math.sin(a) * sdev, cy + math.cos(a) * sdev
                frame = sdev in (0, 5) or t % 5 == 0 or t == 30
                big.set(int(round(px)), int(round(py)), 4 if frame else 10)
    big.disc(32, 30, 3, 11)
    big.disc(32, 30, 1.5, 15)
    big.outline(1)
    return split(big)


def hutch():
    """Guinea pig hutch: 3 x 2, a little red barn with a ramp."""
    big = Pic(48, 32, 0)
    big.rect(4, 10, 43, 29, 5)
    for x in range(4, 44, 4):
        big.rect(x, 10, x, 29, 6)
    big.rect(2, 4, 45, 10, 7)
    big.rect(8, 0, 39, 4, 7)
    big.rect(18, 14, 29, 29, 11)
    big.rect(19, 15, 28, 29, 1)
    big.line(30, 29, 40, 24, 3)
    big.line(30, 30, 41, 25, 2)
    big.rect(36, 14, 41, 19, 10)
    big.rect(37, 15, 40, 18, 8)
    big.outline(1)
    return split(big)


def coop():
    return building_pic(4, door=1, windows=(2,))[1:]


# ---------------------------------------------------------------- crops (CROPS palette); stage 0..4
CROP_LOOK = {
    # name: (leaf colour, fruit colour, fruit shape)
    "turnip": (3, 12, "root"), "potato": (2, 13, "root"), "cauliflower": (3, 12, "head"), "kale": (15, 2, "leafy"),
    "garlic": (4, 12, "root"), "strawberry": (3, 7, "berry"), "green bean": (2, 3, "pole"), "tulip": (3, 7, "flower"),
    "tomato": (2, 7, "pole"), "corn": (3, 5, "tall"), "blueberry": (2, 10, "berry"), "melon": (3, 4, "big"),
    "hot pepper": (2, 8, "berry"), "radish": (3, 7, "root"), "wheat": (6, 5, "grain"), "sunflower": (3, 5, "sun"),
    "pumpkin": (2, 9, "big"), "yam": (3, 8, "root"), "eggplant": (2, 11, "berry"), "cranberry": (2, 8, "berry"),
    "grape": (2, 10, "pole"), "moon melon": (3, 12, "moon"),
    "rhubarb": (3, 7, "tall"), "starapple": (2, 5, "berry"), "beet": (3, 13, "root"),
}


def crop(name, stage):
    leaf, fruit, shape = CROP_LOOK[name]
    p = Pic(16, 16, 0)
    if stage == 0:
        for x, y in ((5, 11), (10, 11), (7, 8)):
            p.set(x, y, 13)
        return p
    if stage == 1:
        p.line(8, 13, 8, 9, 3)
        p.set(7, 9, 4)
        p.set(9, 8, 4)
        p.set(6, 10, 3)
        p.outline(1)
        return p
    tall = {"pole": 14, "tall": 14, "sun": 14, "grain": 12}.get(shape, 9)
    h = 4 + (tall - 4) * (stage - 1) // 3
    base = 14
    if shape in ("pole",) and stage >= 2:
        p.rect(3, base - h - 1, 3, base, 14)
        p.rect(12, base - h - 1, 12, base, 14)
    for i in range(stage + 2):
        x = 5 + (i * 5) % 7
        p.line(8, base, x, base - h + (i % 2) * 2, leaf)
        p.set(x, base - h + (i % 2) * 2, 4)
    if shape in ("head", "leafy", "big", "moon"):
        p.ellipse(8, base - 3, 2 + stage * 1.2, 1.5 + stage * 0.6, leaf)
    if stage == 4:
        if shape == "root":
            p.ellipse(8, base - 1, 3, 2.5, fruit)
            p.set(7, base - 2, 12)
        elif shape == "head":
            p.ellipse(8, base - 4, 4, 3, fruit)
            p.noise([13], 3, 0.15, 5, base - 6, 11, base - 2)
        elif shape == "berry":
            for x, y in ((5, 7), (10, 6), (7, 10), (11, 10), (4, 11)):
                p.disc(x, y, 1.2, fruit)
        elif shape == "pole":
            for x, y in ((6, 4), (10, 6), (7, 9), (10, 11)):
                p.disc(x, y, 1.6, fruit)
        elif shape == "tall":
            p.ellipse(10, 6, 1.5, 3.5, fruit)
            p.ellipse(6, 8, 1.5, 3, fruit)
        elif shape == "big":
            p.ellipse(8, base - 3, 6, 4, fruit)
            p.line(4, base - 4, 12, base - 4, leaf)
        elif shape == "moon":
            p.ellipse(8, base - 3, 6, 4.5, fruit)
            p.disc(10, base - 5, 2, 5)
        elif shape == "flower":
            p.disc(8, 5, 3, fruit)
            p.set(8, 4, 12)
        elif shape == "sun":
            p.disc(8, 4, 4, fruit)
            p.disc(8, 4, 2, 14)
        elif shape == "grain":
            for x in (4, 7, 10, 13):
                p.line(x, 13, x, 3, 5)
                p.set(x, 2, 6)
        elif shape == "leafy":
            p.noise([4, 15], 7, 0.3, 4, 6, 12, 13)
    p.outline(1)
    return p


# ---------------------------------------------------------------- indoors (FLOOR palette for floors/walls,
# FURN palette for furniture: wood 2-4, cloth/metal 5-6, red 7, blue 8, green 9, gold 10, greys 11-12, light 13,
# orange 14, dark 15)
def wood_floor(seed=0):
    p = Pic(16, 16, 3)
    for y in range(0, 16, 4):
        p.rect(0, y, 15, y, 4)
        off = (y // 4 * 5 + seed) % 16
        p.rect(off, y, off, y + 3, 4)
    p.noise([2], 11 + seed, 0.06)
    return p


def wall(paper=5, trim=True, window=False):
    p = Pic(16, 16, paper)
    for x in range(0, 16, 4):
        p.rect(x, 0, x, 11, paper + 1)
    if trim:
        p.rect(0, 12, 15, 15, 14)
        p.rect(0, 12, 15, 12, 2)
    if window:
        p.rect(3, 1, 12, 10, 13)
        p.rect(4, 2, 11, 9, 11)
        p.rect(4, 2, 7, 5, 12)
        p.rect(7, 2, 8, 9, 13)
    return p


def wall_top():
    p = Pic(16, 16, 15)
    p.rect(0, 12, 15, 15, 14)
    return p


def rug(c1, c2, part):
    p = Pic(16, 16, c1)
    if part in ("tl", "tr", "bl", "br", "t", "b", "l", "r"):
        if "t" in part:
            p.rect(0, 1, 15, 1, c2)
        if "b" in part:
            p.rect(0, 14, 15, 14, c2)
        if "l" in part:
            p.rect(1, 0, 1, 15, c2)
        if "r" in part:
            p.rect(14, 0, 14, 15, c2)
    for x in range(2, 14, 4):
        for y in range(2, 14, 4):
            p.set(x + 1, y + 1, c2)
    return p


def mat():
    p = wood_floor(3)
    p.rect(2, 4, 13, 13, 9)
    p.rect(3, 5, 12, 12, 10)
    return p


def counter(part):
    p = Pic(16, 16, 0)
    p.rect(0, 2, 15, 15, 3)
    p.rect(0, 2, 15, 5, 2)
    p.rect(0, 14, 15, 15, 4)
    if part == "l":
        p.rect(0, 2, 1, 15, 4)
    if part == "r":
        p.rect(14, 2, 15, 15, 4)
    if part == "reg":
        p.rect(4, 0, 12, 4, 12)
        p.rect(5, 1, 11, 2, 9)
        p.rect(4, 5, 12, 6, 11)
    p.outline(1)
    return p


def shelf(goods):
    p = Pic(16, 16, 0)
    p.rect(0, 0, 15, 15, 4)
    p.rect(1, 1, 14, 14, 3)
    for y in (6, 13):
        p.rect(1, y, 14, y + 1, 2)
    rnd = random.Random(goods * 7)
    for y0 in (1, 8):
        for x in range(2, 14, 3):
            c = rnd.choice([7, 8, 9, 10, 14, 5])
            hgt = rnd.randint(3, 5)
            p.rect(x, y0 + 5 - hgt, x + 1, y0 + 4, c)
    p.outline(1)
    return p


def bookshelf(seed):
    p = Pic(16, 16, 0)
    p.rect(0, 0, 15, 15, 4)
    p.rect(1, 1, 14, 14, 3)
    rnd = random.Random(seed)
    for y0 in (1, 8):
        x = 2
        while x < 14:
            w = rnd.randint(1, 2)
            c = rnd.choice([7, 8, 9, 10, 14, 15])
            p.rect(x, y0 + rnd.randint(0, 1), x + w - 1, y0 + 5, c)
            x += w + (rnd.random() < 0.3)
        p.rect(1, y0 + 6, 14, y0 + 6, 2)
    p.outline(1)
    return p


def bed():
    big = Pic(16, 32, 0)
    big.rect(1, 1, 14, 30, 2)
    big.rect(2, 2, 13, 8, 5)
    big.rect(2, 9, 13, 29, 7)
    big.rect(2, 9, 13, 10, 13)
    for y in range(12, 29, 4):
        big.rect(2, y, 13, y, 14)
    big.rect(1, 0, 14, 1, 4)
    big.outline(1)
    return [r[0] for r in split(big)]


def table(part):
    p = Pic(16, 16, 0)
    p.rect(0, 2, 15, 10, 2)
    p.rect(0, 9, 15, 10, 3)
    if part in ("l", "one"):
        p.rect(1, 11, 2, 15, 4)
    if part in ("r", "one"):
        p.rect(13, 11, 14, 15, 4)
    if part == "one":
        p.disc(8, 5, 2.5, 5)
        p.disc(8, 5, 1.2, 14)
    p.outline(1)
    return p


def chair():
    p = Pic(16, 16, 0)
    p.rect(4, 1, 11, 7, 3)
    p.rect(4, 8, 11, 10, 2)
    p.rect(4, 11, 5, 15, 4)
    p.rect(10, 11, 11, 15, 4)
    p.outline(1)
    return p


def stool():
    p = Pic(16, 16, 0)
    p.ellipse(8, 7, 5, 2.5, 7)
    p.rect(7, 9, 8, 15, 11)
    p.rect(5, 14, 10, 14, 11)
    p.outline(1)
    return p


def plant():
    p = Pic(16, 16, 0)
    p.rect(5, 10, 10, 15, 14)
    p.rect(5, 10, 10, 11, 4)
    for ang in range(0, 360, 50):
        a = math.radians(ang)
        p.line(8, 9, 8 + math.cos(a) * 6, 6 + math.sin(a) * 4, 9)
    p.outline(1)
    return p


def fridge():
    big = Pic(16, 32, 0)
    big.rect(1, 1, 14, 31, 5)
    big.rect(1, 12, 14, 12, 6)
    big.rect(12, 4, 12, 9, 11)
    big.rect(12, 15, 12, 22, 11)
    big.outline(1)
    return [r[0] for r in split(big)]


def drinks_cooler():
    big = Pic(16, 32, 0)
    big.rect(1, 1, 14, 31, 8)
    big.rect(2, 3, 13, 28, 12)
    for y in (8, 14, 20, 26):
        big.rect(2, y, 13, y, 11)
        for x in range(3, 13, 3):
            big.rect(x, y - 4, x + 1, y - 1, [7, 10, 9, 14][(x + y) % 4])
    big.rect(1, 1, 14, 2, 13)
    big.outline(1)
    return [r[0] for r in split(big)]


def stove():
    p = Pic(16, 16, 0)
    p.rect(1, 2, 14, 15, 11)
    p.rect(1, 2, 14, 5, 12)
    p.disc(5, 3.5, 1.5, 15)
    p.disc(11, 3.5, 1.5, 15)
    p.rect(3, 8, 12, 13, 15)
    p.rect(4, 9, 11, 12, 14)
    p.outline(1)
    return p


def tv():
    p = Pic(16, 16, 0)
    p.rect(1, 2, 14, 13, 15)
    p.rect(2, 3, 13, 11, 8)
    p.rect(3, 4, 6, 6, 13)
    p.rect(6, 13, 9, 15, 4)
    p.outline(1)
    return p


def fireplace():
    big = Pic(32, 32, 0)
    big.rect(1, 2, 30, 31, 12)
    big.rect(0, 0, 31, 3, 4)
    for y in range(6, 31, 5):
        for x in range(2 + (y // 5) % 2 * 4, 30, 8):
            big.rect(x, y, x + 5, y + 3, 11)
    big.rect(8, 14, 23, 31, 15)
    big.disc(15.5, 26, 5, 14)
    big.disc(15.5, 27, 3, 10)
    big.outline(1)
    return split(big)


def arcade():
    """Dirt Road Brawler 2 cabinet, 1 x 2."""
    big = Pic(16, 32, 0)
    big.rect(1, 0, 14, 31, 15)
    big.rect(2, 1, 13, 4, 7)
    big.rect(3, 2, 12, 3, 10)
    big.rect(3, 6, 12, 14, 8)
    big.rect(4, 8, 6, 12, 14)
    big.rect(9, 8, 11, 12, 9)
    big.rect(2, 16, 13, 19, 11)
    big.set(5, 17, 7)
    big.set(9, 17, 10)
    big.set(11, 18, 8)
    big.outline(1)
    return [r[0] for r in split(big)]


def anvil():
    p = Pic(16, 16, 0)
    p.rect(2, 4, 13, 7, 12)
    p.rect(0, 4, 3, 5, 12)
    p.rect(6, 8, 10, 12, 12)
    p.rect(4, 13, 12, 15, 15)
    p.rect(2, 4, 13, 4, 11)
    p.outline(1)
    return p


def furnace():
    big = Pic(16, 32, 0)
    big.rect(1, 2, 14, 31, 11)
    for y in range(4, 31, 4):
        big.rect(1, y, 14, y, 12)
    big.rect(4, 16, 11, 26, 15)
    big.rect(5, 18, 10, 25, 14)
    big.rect(6, 21, 9, 25, 10)
    big.rect(5, 0, 10, 2, 12)
    big.outline(1)
    return [r[0] for r in split(big)]


def hay():
    p = Pic(16, 16, 0)
    p.rect(1, 3, 14, 14, 10)
    for y in range(4, 14, 3):
        p.rect(1, y, 14, y, 14)
    p.rect(1, 8, 14, 8, 4)
    p.outline(1)
    return p


def bowl(c):
    p = Pic(16, 16, 0)
    p.ellipse(8, 10, 5, 3, 11)
    p.ellipse(8, 9, 4, 1.5, c)
    p.outline(1)
    return p


def bundle_board():
    big = Pic(32, 32, 0)
    big.rect(1, 1, 30, 30, 4)
    big.rect(3, 3, 28, 28, 2)
    for i, c in enumerate((9, 10, 8, 7, 14, 5)):
        x, y = 5 + (i % 3) * 8, 6 + (i // 3) * 11
        big.rect(x, y, x + 5, y + 7, c)
        big.rect(x + 1, y + 1, x + 4, y + 2, 13)
    big.outline(1)
    return split(big)


def door_exit():
    p = wood_floor(1)
    p.rect(3, 6, 12, 15, 9)
    p.rect(4, 7, 11, 15, 10)
    p.rect(6, 9, 9, 12, 13)
    return p


def stairs_down():
    p = Pic(16, 16, 6)
    for i, y in enumerate(range(2, 16, 3)):
        p.rect(2 + i, y, 13 - i, y + 1, 7 - (i % 2))
    p.outline(1)
    return p


# ---------------------------------------------------------------- mine (MINE palette: floor 2-5, wall 6-7, rock 8-10,
# ore colours 11-15)
def mine_floor(seed):
    p = Pic(16, 16, 3)
    p.noise([2, 4], seed, 0.25)
    rnd = random.Random(seed)
    for _ in range(3):
        x, y = rnd.randrange(14), rnd.randrange(14)
        p.set(x, y, 5)
        p.set(x + 1, y + 1, 4)
    return p


def mine_wall(seed):
    p = Pic(16, 16, 6)
    rnd = random.Random(seed)
    for _ in range(9):
        x, y = rnd.randrange(14), rnd.randrange(14)
        p.ellipse(x + 1, y + 1, 2.5, 1.5, 7)
        p.set(x, y, 2)
    return p


def mine_rock(ore, seed):
    p = Pic(16, 16, 0)
    p.ellipse(8, 10, 6.5, 5, 9)
    p.ellipse(7, 8.5, 5, 3.5, 8)
    p.set(5, 7, 10)
    p.set(6, 6, 10)
    if ore:
        rnd = random.Random(seed)
        for _ in range(4):
            x, y = rnd.randrange(4, 12), rnd.randrange(6, 13)
            p.rect(x, y, x + 1, y, ore)
            p.set(x, y - 1, ore)
    p.outline(1)
    return p


def ladder():
    p = Pic(16, 16, 0)
    p.rect(2, 2, 13, 14, 1)
    p.rect(4, 0, 5, 15, 2)
    p.rect(10, 0, 11, 15, 2)
    for y in range(2, 15, 4):
        p.rect(4, y, 11, y, 2)
    return p


def tile_floor():
    p = Pic(16, 16, 13)
    p.rect(0, 0, 7, 7, 12)
    p.rect(8, 8, 15, 15, 12)
    p.rect(0, 7, 15, 7, 6)
    p.rect(7, 0, 7, 15, 6)
    return p


def wall_dots(paper=5):
    p = Pic(16, 16, paper)
    for (x, y) in ((3, 2), (11, 2), (7, 6), (15, 6), (3, 10), (11, 10)):
        p.set(x % 16, y, paper + 1)
        p.set((x + 1) % 16, y, paper + 1)
    p.rect(0, 12, 15, 15, 14)
    p.rect(0, 12, 15, 12, 2)
    return p


def sofa(part, c=7):
    p = Pic(16, 16, 0)
    p.rect(0, 2, 15, 9, c)
    p.rect(0, 9, 15, 14, c)
    p.rect(0, 6, 15, 7, 13 if c != 13 else 5)
    if part == "l":
        p.rect(0, 2, 3, 14, c)
        p.rect(0, 2, 1, 14, 15)
    if part == "r":
        p.rect(12, 2, 15, 14, c)
        p.rect(14, 2, 15, 14, 15)
    p.rect(1, 3, 14, 3, 5)
    p.rect(0, 14, 15, 15, 4)
    p.outline(1)
    return p


def floor_lamp():
    big = Pic(16, 32, 0)
    big.ellipse(8, 6, 6, 5, 13)
    big.rect(2, 6, 13, 10, 13)
    big.rect(3, 9, 12, 10, 14)
    big.rect(7, 11, 8, 29, 12)
    big.ellipse(8, 30, 4, 1.5, 12)
    big.outline(1)
    return [r[0] for r in split(big)]


# ---------------------------------------------------------------- forage (FLORA palette) and farm machines (MISC)
def forage(season):
    p = Pic(16, 16, 0)
    if season == 0:      # spring: a wild leek / sprout
        p.ellipse(8, 13, 3, 1.5, 11)
        for x, h in ((6, 6), (8, 4), (10, 6)):
            p.line(8, 12, x, h, 3)
            p.set(x, h, 4)
        p.set(7, 9, 2); p.set(9, 9, 2)
    elif season == 1:    # summer: a berry sprig
        p.line(8, 14, 8, 6, 5)
        p.ellipse(5, 8, 2.5, 1.5, 3); p.ellipse(11, 7, 2.5, 1.5, 3)
        for (x, y) in ((6, 11), (10, 11), (8, 9), (7, 13), (9, 13)):
            p.disc(x, y, 1.3, 9)
            p.set(x - 1, y - 1, 11)
    elif season == 2:    # fall: a mushroom
        p.rect(7, 9, 9, 14, 11)
        p.ellipse(8, 8, 5.5, 3, 7)
        p.ellipse(8, 7, 4.5, 2, 6)
        p.set(6, 7, 8); p.set(10, 6, 8)
    else:                # winter: holly
        for (x, y) in ((5, 9), (11, 9), (8, 6)):
            p.ellipse(x, y, 3, 1.8, 5)
            p.set(x, y, 2)
        for (x, y) in ((7, 11), (9, 11), (8, 12)):
            p.disc(x, y, 1.2, 9)
    p.outline(1)
    p.set(13, 3, 10); p.set(12, 4, 10); p.set(14, 4, 10); p.set(13, 5, 10)   # a little sparkle
    return p


def sprinkler(quality=False):
    p = Pic(16, 16, 0)
    p.ellipse(8, 12, 6, 2.5, 4)
    p.ellipse(8, 11, 5, 2, 3)
    p.rect(6, 5, 10, 11, 13 if quality else 14)
    p.rect(7, 5, 7, 10, 5 if quality else 13)
    p.rect(5, 3, 11, 5, 2)
    p.set(4, 2, 15); p.set(12, 2, 15); p.set(8, 1, 15)
    p.outline(1)
    return p


def jar():
    p = Pic(16, 16, 0)
    p.rect(4, 5, 11, 14, 2)
    p.rect(5, 7, 10, 13, 8)
    p.rect(5, 9, 10, 13, 10)
    p.rect(6, 7, 6, 12, 5)
    p.rect(4, 2, 11, 4, 13)
    p.outline(1)
    return p


def keg():
    p = Pic(16, 16, 0)
    p.ellipse(8, 9, 6, 6, 6)
    p.rect(2, 4, 13, 14, 6)
    for y in (5, 9, 13):
        p.rect(2, y, 13, y, 4)
    p.rect(4, 4, 4, 14, 7)
    p.rect(11, 9, 13, 10, 3)
    p.outline(1)
    return p


def farm_furnace():
    p = Pic(16, 16, 0)
    p.ellipse(8, 10, 6.5, 5.5, 3)
    p.rect(2, 9, 13, 15, 3)
    p.ellipse(8, 8, 5.5, 5, 2)
    p.rect(5, 10, 10, 14, 1)
    p.rect(6, 11, 9, 14, 14)
    p.rect(7, 12, 8, 14, 13)
    p.rect(7, 1, 9, 4, 4)
    p.outline(1)
    return p


# ---------------------------------------------------------------- travel: the Holler bus and the minecarts
def bus():
    """4 x 3 metatiles in a WOOD-layout palette: cream body, blue stripe and roof, windows, wheels."""
    big = Pic(64, 48, 0)
    big.rect(2, 8, 61, 40, 2)           # body
    big.rect(2, 4, 61, 9, 6)            # roof
    big.rect(4, 2, 59, 4, 5)
    big.rect(2, 26, 61, 30, 6)          # stripe
    big.rect(2, 36, 61, 40, 3)
    for x in range(6, 50, 11):          # windows
        big.rect(x, 12, x + 8, 22, 8)
        big.rect(x, 12, x + 2, 15, 9)
    big.rect(52, 12, 59, 34, 11)        # door
    big.rect(53, 13, 58, 22, 8)
    big.rect(60, 30, 62, 33, 15)        # headlight
    for cx in (14, 48):                 # wheels
        big.disc(cx, 41, 5.5, 1)
        big.disc(cx, 41, 2.5, 13)
    big.outline(1)
    return split(big)


def minecart():
    """2 x 1: a little cart on rails (MISC palette)."""
    big = Pic(32, 16, 0)
    big.rect(0, 13, 31, 14, 4)          # rails
    for x in range(1, 32, 5):
        big.rect(x, 12, x + 1, 15, 7)
    big.rect(5, 3, 26, 10, 3)
    big.rect(5, 3, 26, 4, 2)
    big.rect(7, 5, 24, 9, 4)
    big.rect(6, 6, 25, 6, 13)
    big.disc(10, 11, 2, 1)
    big.disc(21, 11, 2, 1)
    big.outline(1)
    return split(big)


def cactus():
    """1 x 2 (FLORA palette)."""
    big = Pic(16, 32, 0)
    big.rect(6, 4, 10, 30, 3)
    big.rect(7, 4, 7, 30, 4)
    big.rect(2, 12, 5, 14, 3)
    big.rect(2, 8, 4, 13, 3)
    big.rect(11, 16, 14, 18, 3)
    big.rect(12, 10, 14, 17, 3)
    for y in range(6, 30, 4):
        big.set(9, y, 5)
    big.disc(8, 4, 1.5, 9)
    big.outline(1)
    return split(big)


def palm():
    """2 x 3 like the trees: fronds on top (drawn over you), trunk at the bottom."""
    big = Pic(32, 48, 0)
    for i in range(7):
        y = 18 + i * 4
        big.rect(14 + (i % 2), y, 18 + (i % 2), y + 4, 7 if i % 2 else 6)
    for dx, dy in ((-12, 6), (12, 6), (-10, -4), (10, -4), (0, -8)):
        big.line(16, 14, 16 + dx, 14 + dy, 2)
        big.line(16, 15, 16 + dx, 15 + dy, 3)
        big.line(16, 13, 16 + dx // 2, 12 + dy // 2, 4)
    big.disc(14, 17, 2, 7)
    big.disc(18, 17, 2, 7)
    big.outline(1)
    big.ellipse(16, 46, 7, 2, 5)
    return split(big)


def ore_rock(colour):
    p = Pic(16, 16, 0)
    p.ellipse(8, 10, 6.5, 5, 3)
    p.ellipse(7, 8.5, 5, 3.5, 2)
    p.set(5, 7, 5)
    for (x, y) in ((5, 10), (9, 8), (11, 11), (7, 12)):
        p.rect(x, y, x + 1, y + 1, colour)
    p.outline(1)
    return p


def shell():
    p = Pic(16, 16, 0)
    p.ellipse(8, 10, 5, 4, 12)
    for x in range(4, 13, 2):
        p.line(8, 13, x, 7, 9)
    p.rect(6, 13, 10, 14, 9)
    p.outline(1)
    p.set(13, 3, 10); p.set(12, 4, 10); p.set(14, 4, 10); p.set(13, 5, 10)
    return p


def desert_forage():
    p = Pic(16, 16, 0)
    p.ellipse(8, 11, 4, 3.5, 3)
    p.disc(6, 6, 2, 9)
    p.disc(10, 6, 2, 9)
    p.set(8, 9, 4)
    p.outline(1)
    p.set(13, 3, 10); p.set(12, 4, 10); p.set(14, 4, 10); p.set(13, 5, 10)
    return p



def golden_statue():
    """The Golden Guinea Pig Statue on its little pedestal (MISC palette: 13 gold, 5 shine)."""
    p = Pic(16, 16, 0)
    p.rect(3, 12, 12, 15, 3)
    p.rect(3, 12, 12, 12, 2)
    p.ellipse(8, 8, 5.5, 3.5, 13)
    p.disc(4, 7, 2.2, 13)
    p.set(3, 6, 1)
    p.set(6, 5, 13); p.set(7, 4, 13)
    p.rect(6, 6, 9, 6, 5)
    p.set(11, 3, 5); p.set(12, 2, 5); p.set(13, 3, 5); p.set(12, 4, 5)
    p.outline(1)
    return p



def sapling():
    p = Pic(16, 16, 0)
    p.line(8, 14, 8, 7, 7)
    p.ellipse(8, 6, 4, 3, 3)
    p.ellipse(7, 5, 2.5, 1.8, 4)
    p.set(5, 9, 2); p.set(11, 9, 2)
    p.ellipse(8, 14, 3, 1, 5)
    p.outline(1)
    return p


def fest_egg(colour):
    p = Pic(16, 16, 0)
    p.ellipse(8, 9, 4, 5, colour)
    p.rect(5, 8, 11, 9, 11)
    p.set(6, 6, 11)
    p.outline(1)
    return p


# ---------------------------------------------------------------- the church (FURN palette)
def pew():
    p = Pic(16, 16, 0)
    p.rect(0, 3, 15, 8, 3)
    p.rect(0, 3, 15, 4, 2)
    p.rect(0, 9, 15, 11, 4)
    p.rect(1, 12, 2, 15, 4)
    p.rect(13, 12, 14, 15, 4)
    p.outline(1)
    return p


def pulpit():
    p = Pic(16, 16, 0)
    p.rect(3, 4, 12, 15, 3)
    p.rect(2, 2, 13, 5, 2)
    p.rect(7, 7, 8, 13, 10)
    p.rect(5, 9, 10, 10, 10)
    p.rect(4, 1, 9, 3, 5)
    p.outline(1)
    return p


def stained_glass(paper=5):
    """A wall tile with a stained-glass window (the wall's top row)."""
    p = wall(paper)
    p.rect(4, 1, 11, 11, 15)
    p.rect(5, 3, 10, 10, 8)
    p.rect(5, 3, 7, 6, 7)
    p.rect(8, 7, 10, 10, 9)
    p.rect(8, 3, 10, 6, 10)
    p.rect(7, 2, 8, 11, 15)
    p.rect(5, 6, 10, 6, 15)
    return p


def altar():
    p = Pic(16, 16, 0)
    p.rect(1, 6, 14, 15, 5)
    p.rect(1, 6, 14, 8, 10)
    p.rect(3, 1, 3, 5, 5); p.set(3, 0, 13)
    p.rect(12, 1, 12, 5, 5); p.set(12, 0, 13)
    p.outline(1)
    return p


def hitch_trailer():
    """3 x 2: a little white farm-stand trailer with a red and white awning, fruit crates and a hitch."""
    big = Pic(48, 32, 0)
    big.rect(4, 8, 43, 27, 10)          # body (cream trim colour of the building palette)
    big.rect(4, 8, 43, 9, 11)
    for x in range(2, 46, 6):           # striped awning
        big.rect(x, 2, x + 2, 7, 5)
        big.rect(x + 3, 2, x + 5, 7, 10)
    big.rect(2, 7, 45, 7, 6)
    big.rect(8, 12, 39, 19, 8)          # serving window
    big.rect(8, 20, 39, 22, 3)          # counter
    for x, c in ((10, 5), (16, 9), (22, 7), (28, 5), (34, 9)):
        big.disc(x + 2, 18, 2, c)       # fruit on the counter
    big.disc(13, 28, 3.5, 1)            # wheels
    big.disc(34, 28, 3.5, 1)
    big.disc(13, 28, 1.5, 12)
    big.disc(34, 28, 1.5, 12)
    big.rect(44, 22, 47, 23, 13)        # hitch
    big.outline(1)
    return split(big)
