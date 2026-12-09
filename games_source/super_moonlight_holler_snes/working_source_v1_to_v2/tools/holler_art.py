"""Art for the Holler Road expansion: Rebecca & Stephen's single-wide and property, the Walton Market district,
the Chocolate Works ruins, and the new indoor pieces (trailer bathrooms, laundry, animal room, store back rooms).

Outdoor pieces use the HOLLER palette layout (palettes.TRAILER) unless noted; indoor pieces use FURN."""
from __future__ import annotations

from gfxkit import Pic
from world_art import split

# TRAILER palette indices
OUTL, SID, SID2, SID3, TIN, TIN2, TIN3, GL, GL2, TRIM, DOOR, WB, WB2, YEL, BRICK = range(1, 16)

# 3x5 pixel font for signage
F3 = {
    "A": ["010", "101", "111", "101", "101"], "B": ["110", "101", "110", "101", "110"], "C": ["011", "100", "100", "100", "011"],
    "E": ["111", "100", "110", "100", "111"], "H": ["101", "101", "111", "101", "101"], "K": ["101", "110", "100", "110", "101"],
    "L": ["100", "100", "100", "100", "111"], "M": ["101", "111", "111", "101", "101"], "N": ["101", "111", "111", "111", "101"],
    "O": ["010", "101", "101", "101", "010"], "R": ["110", "101", "110", "101", "101"], "S": ["011", "100", "010", "001", "110"],
    "T": ["111", "010", "010", "010", "010"], "W": ["101", "101", "111", "111", "101"], "P": ["110", "101", "110", "100", "100"],
    "I": ["111", "010", "010", "010", "111"], "U": ["101", "101", "101", "101", "111"], "D": ["110", "101", "101", "101", "110"],
    "&": ["010", "101", "010", "101", "011"], " ": ["000"] * 5, "'": ["010", "010", "000", "000", "000"],
}


def text(p, x, y, s, c):
    for ch in s:
        g = F3.get(ch, F3[" "])
        for r, row in enumerate(g):
            for k, v in enumerate(row):
                if v == "1":
                    p.set(x + k, y + r, c)
        x += 4


# ------------------------------------------------------------------ the single-wide (7 x 3 cells)
def single_wide():
    """White single-wide mobile home seen from the front: brown corrugated tin roof (ribbed), white lap siding,
    brown trim on the corners, skirting, windows and the front door (cell 5 of the bottom row)."""
    W, H = 112, 48
    p = Pic(W, H, 0)
    # roof: shallow tin with vertical ribs and a dark drip edge
    p.rect(0, 2, W - 1, 15, TIN)
    for x in range(1, W - 1, 4):
        p.rect(x, 2, x, 14, TIN2)
        p.rect(x + 1, 2, x + 1, 14, TIN3 if x % 8 == 1 else TIN2)
    p.rect(0, 0, W - 1, 1, TIN3)
    p.rect(0, 15, W - 1, 16, TIN3)
    # siding with lap lines
    p.rect(0, 17, W - 1, 44, SID)
    for y in range(20, 44, 4):
        p.rect(1, y, W - 2, y, SID2)
    # skirting (brown) along the bottom and trim
    p.rect(0, 43, W - 1, 47, TRIM)
    for x in range(2, W - 2, 6):
        p.rect(x, 44, x + 2, 46, DOOR)
    p.rect(0, 17, 1, 44, TRIM)
    p.rect(W - 2, 17, W - 1, 44, TRIM)
    # windows (brown trim, two panes)
    for wx in (10, 30, 52, 92):
        p.rect(wx - 1, 22, wx + 12, 33, TRIM)
        p.rect(wx, 23, wx + 11, 32, GL)
        p.rect(wx + 6, 23, wx + 6, 32, TRIM)
        p.rect(wx, 23, wx + 5, 25, 15 if False else GL2)
    # front door (cell 5 -> x 80..95), brown with a little window and a storm-door frame
    p.rect(81, 20, 94, 44, TRIM)
    p.rect(83, 22, 92, 44, DOOR)
    p.rect(85, 24, 90, 29, GL)
    p.set(91, 34, YEL)
    p.outline(OUTL)
    return split(p)


def back_steps():
    """Little wooden steps peeking out behind the trailer (the kitchen's back door)."""
    p = Pic(16, 16, 0)
    p.rect(2, 4, 13, 7, TRIM)
    p.rect(2, 9, 13, 12, TRIM)
    p.rect(2, 8, 13, 8, DOOR)
    p.rect(2, 13, 13, 13, DOOR)
    p.rect(2, 4, 2, 13, DOOR)
    p.rect(13, 4, 13, 13, DOOR)
    p.outline(OUTL)
    return p


def front_steps():
    p = Pic(16, 16, 0)
    p.rect(1, 0, 14, 5, TRIM)
    p.rect(1, 6, 14, 6, DOOR)
    p.rect(1, 7, 14, 11, TRIM)
    p.rect(1, 12, 14, 12, DOOR)
    p.outline(OUTL)
    return p


def gate_open():
    """An open fence gate swung back against the post (walk-through)."""
    p = Pic(16, 16, 0)
    p.rect(0, 2, 2, 14, 11)
    p.rect(1, 3, 1, 13, 12)
    return p


def gate_closed():
    """A chained iron gate (STONE palette greys + a padlock)."""
    p = Pic(16, 16, 0)
    p.rect(0, 1, 15, 2, 15)
    p.rect(0, 13, 15, 14, 15)
    for x in range(1, 16, 3):
        p.rect(x, 1, x, 14, 14)
    p.line(0, 7, 15, 9, 13)
    p.rect(6, 8, 9, 11, 13)
    p.set(7, 9, 1)
    p.outline(1)
    return p


def clothesline():
    p = Pic(16, 16, 0)
    p.rect(1, 3, 1, 15, TRIM)
    p.rect(14, 3, 14, 15, TRIM)
    p.line(1, 4, 14, 4, OUTL)
    p.rect(3, 5, 6, 10, WB)
    p.rect(9, 5, 12, 9, SID)
    return p


# ------------------------------------------------------------------ Walton Market (10 x 4 cells)
def walton_front():
    W, H = 160, 64
    p = Pic(W, H, 0)
    p.rect(0, 0, W - 1, H - 1, SID2)                 # concrete block front
    for y in range(4, H, 8):
        p.rect(0, y, W - 1, y, SID3)
    p.rect(0, 0, W - 1, 3, SID3)
    # blue sign band with yellow lettering
    p.rect(8, 6, W - 9, 21, WB)
    p.rect(8, 6, W - 9, 7, WB2)
    p.rect(8, 20, W - 9, 21, WB2)
    text(p, 30, 10, "WALTON MARKET", YEL)
    p.rect(14, 10, 22, 16, YEL)
    p.rect(16, 12, 20, 14, WB)                       # little star-ish logo box
    # big windows with shelf silhouettes
    for wx in (6, 104):
        p.rect(wx, 28, wx + 49, 55, TRIM)
        p.rect(wx + 1, 29, wx + 48, 54, GL)
        for sy in (36, 46):
            p.rect(wx + 3, sy, wx + 46, sy + 1, GL2)
        p.rect(wx + 24, 29, wx + 24, 54, TRIM)
        text(p, wx + 6, 31, "SALE", BRICK)
    # sliding doors (cells 4..5 -> x 64..95) with a blue awning
    p.rect(60, 24, 99, 27, WB2)
    p.rect(64, 30, 95, 63, SID3)
    p.rect(66, 32, 79, 63, GL)
    p.rect(80, 32, 93, 63, GL)
    p.rect(79, 32, 80, 63, SID3)
    p.rect(66, 44, 93, 44, GL2)
    # loading dock door on the right (decor)
    p.rect(W - 6, 26, W - 1, 63, TIN3)
    p.outline(OUTL)
    return split(p)


def asphalt(seed):
    p = Pic(16, 16, SID3)
    import random
    r = random.Random(seed)
    for _ in range(14):
        p.set(r.randrange(16), r.randrange(16), SID2 if r.random() < 0.6 else OUTL)
    return p


def lot_line():
    p = asphalt(5)
    p.rect(7, 0, 8, 15, SID)
    return p


def car(color):
    """2 x 1 cells: a parked car seen from above-front."""
    p = Pic(32, 16, 0)
    p.rect(1, 3, 30, 13, color)
    p.rect(8, 1, 23, 7, color)
    p.rect(9, 2, 22, 6, GL)
    p.rect(15, 2, 16, 6, GL2)
    p.rect(3, 12, 7, 15, OUTL)
    p.rect(24, 12, 28, 15, OUTL)
    p.set(2, 9, YEL)
    p.set(29, 9, YEL)
    p.outline(OUTL)
    return split(p)


def cart_corral():
    p = Pic(32, 16, 0)
    p.rect(1, 5, 30, 6, SID3)
    p.rect(1, 12, 30, 13, SID3)
    p.rect(1, 5, 2, 15, SID3)
    for x in (6, 14, 22):
        p.rect(x, 7, x + 6, 11, SID)
        p.rect(x, 7, x + 6, 7, BRICK)
    p.outline(OUTL)
    return split(p)


# ------------------------------------------------------------------ the Chocolate Works ruins (STONE palette)
# STONE: 2-4 blues, 5-7 greens, 8-10 creams, 11 white, 12 red, 13 yellow, 14 brown, 15 dark
def brick_wall(broken=0):
    p = Pic(16, 16, 0)
    top = 2 + broken * 5
    p.rect(0, top, 15, 15, 12)
    for y in range(top + 3, 16, 4):
        p.rect(0, y, 15, y, 14)
        off = 0 if (y // 4) % 2 else 4
        for x in range(off, 16, 8):
            p.rect(x, y - 3, x, y, 14)
    if broken:
        for x in range(0, 16, 3):
            p.rect(x, top, x + 1, top + (x * 7 % 5), 0)
    p.outline(1)
    return p


def smokestack():
    """1 x 4: a tall brick smokestack with a broken top."""
    p = Pic(16, 64, 0)
    p.rect(3, 4, 12, 63, 12)
    for y in range(8, 64, 4):
        p.rect(3, y, 12, y, 14)
    p.rect(2, 4, 13, 7, 14)
    for x in range(3, 13, 3):
        p.rect(x, 4, x + 1, 4 + x % 4, 0)
    p.rect(6, 50, 9, 56, 15)
    p.outline(1)
    return split(p)


def rubble():
    p = Pic(16, 16, 0)
    for (x, y, r, c) in ((4, 11, 3, 10), (10, 12, 3, 14), (7, 8, 2, 9), (12, 7, 2, 10), (3, 6, 1.5, 15)):
        p.disc(x, y, r, c)
    p.outline(1)
    return p


def conveyor():
    p = Pic(16, 16, 0)
    p.rect(0, 6, 15, 10, 15)
    for x in range(1, 16, 4):
        p.disc(x + 1, 8, 1.5, 9)
    p.rect(2, 11, 3, 15, 15)
    p.rect(12, 11, 13, 15, 15)
    p.outline(1)
    return p


def old_sign():
    """2 x 1: the overgrown factory sign (CHOC WORKS) with vines."""
    p = Pic(32, 16, 0)
    p.rect(1, 1, 30, 11, 14)
    p.rect(2, 2, 29, 10, 8)
    text(p, 4, 4, "CHOC WORKS", 14)
    p.rect(5, 12, 6, 15, 14)
    p.rect(25, 12, 26, 15, 14)
    for (x, y) in ((2, 3), (3, 6), (28, 4), (27, 8), (4, 9), (16, 10)):
        p.set(x, y, 6)
        p.set(x + 1, y + 1, 5)
    p.outline(1)
    return split(p)


def concrete(seed):
    p = Pic(16, 16, 9)
    import random
    r = random.Random(seed)
    for _ in range(10):
        p.set(r.randrange(16), r.randrange(16), 10 if r.random() < 0.7 else 6)
    if seed % 3 == 0:
        p.line(2, 3, 9, 11, 10)
    return p


def bridge():
    p = Pic(16, 16, 0)
    p.rect(0, 1, 15, 14, 14)
    for y in range(1, 15, 3):
        p.rect(0, y, 15, y, 8)
    p.rect(0, 0, 15, 0, 15)
    p.rect(0, 15, 15, 15, 15)
    return p


def letter_on_ground():
    p = Pic(16, 16, 0)
    p.rect(4, 6, 12, 12, 11)
    p.line(4, 6, 8, 9, 10)
    p.line(12, 6, 8, 9, 10)
    p.set(8, 11, 12)
    p.outline(1)
    return p


# ------------------------------------------------------------------ indoor (FURN palette)
# FURN: 2-4 wood, 5 white, 6 appliance grey, 7 pink, 8 blue, 9 green, 10 gold, 11-12 greys, 13 lamp, 14 orange, 15 dark
def toilet():
    p = Pic(16, 16, 0)
    p.rect(4, 1, 11, 5, 5)
    p.rect(5, 2, 10, 3, 6)
    p.ellipse(8, 10, 5, 4, 5)
    p.ellipse(8, 10, 3, 2.5, 8)
    p.outline(1)
    return p


def bathtub():
    p = Pic(32, 16, 0)
    p.rect(1, 2, 30, 14, 5)
    p.rect(3, 4, 28, 12, 8)
    p.rect(4, 5, 27, 6, 12 if False else 13)
    p.rect(26, 1, 28, 3, 11)
    p.outline(1)
    return split(p)


def vanity():
    p = Pic(16, 16, 0)
    p.rect(1, 5, 14, 15, 3)
    p.rect(1, 4, 14, 6, 5)
    p.ellipse(8, 5, 4, 1.5, 8)
    p.rect(7, 1, 8, 4, 11)
    p.rect(3, 9, 6, 13, 2)
    p.rect(9, 9, 12, 13, 2)
    p.outline(1)
    return p


def closet_rack():
    """Walk-in closet: a hanging rail of clothes."""
    p = Pic(16, 16, 0)
    p.rect(0, 2, 15, 2, 11)
    for x, c in ((1, 7), (4, 8), (7, 9), (10, 14), (13, 8)):
        p.rect(x, 3, x + 2, 12, c)
        p.set(x + 1, 2, 12)
    p.rect(0, 13, 15, 15, 3)
    p.outline(1)
    return p


def washer(dryer=False):
    p = Pic(16, 16, 0)
    p.rect(1, 1, 14, 15, 5)
    p.rect(1, 1, 14, 3, 6)
    p.set(3, 2, 14 if dryer else 9)
    p.set(5, 2, 11)
    p.disc(8, 9, 4.5, 11)
    p.disc(8, 9, 3.2, 8 if not dryer else 15)
    p.set(6, 7, 5)
    p.outline(1)
    return p


def incubator():
    """A countertop egg incubator with a warm orange window and eggs inside."""
    p = Pic(16, 16, 0)
    p.rect(1, 4, 14, 14, 5)
    p.rect(1, 3, 14, 5, 6)
    p.rect(3, 6, 12, 11, 14)
    for x in (4, 7, 10):
        p.ellipse(x + 1, 9, 1.5, 2, 13)
    p.set(13, 12, 9)
    p.rect(1, 15, 14, 15, 3)
    p.outline(1)
    return p


def chick_tank():
    """2 x 1: a glass tank of baby chicks with a feeder and a waterer, on wood shavings."""
    p = Pic(32, 16, 0)
    p.rect(0, 1, 31, 15, 8)
    p.rect(1, 2, 30, 14, 13)
    import random
    r = random.Random(7)
    for _ in range(30):
        p.set(1 + r.randrange(30), 9 + r.randrange(6), 2 if r.random() < 0.5 else 3)
    for (x, y) in ((6, 9), (11, 8), (16, 10), (20, 8)):
        p.disc(x, y, 2, 10)
        p.set(x + 2, y, 14)
        p.set(x, y - 1, 15)
    p.rect(23, 9, 28, 13, 11)                        # feeder
    p.rect(24, 8, 27, 9, 12)
    p.rect(2, 9, 4, 13, 8)                           # waterer
    p.rect(2, 8, 4, 8, 5)
    p.rect(0, 1, 31, 1, 5)
    p.outline(1)
    return split(p)


def shavings(seed):
    """Floor mat with wood shavings (walkable)."""
    p = Pic(16, 16, 2)
    import random
    r = random.Random(seed)
    for _ in range(40):
        x, y = r.randrange(16), r.randrange(16)
        p.set(x, y, 3 if r.random() < 0.6 else 13)
    p.rect(0, 0, 15, 0, 4)
    p.rect(0, 15, 15, 15, 4)
    return p


def pig_grid():
    """2 x 2: a wire grid (C&C-style) guinea pig enclosure with two pigs, hay and a hidey house."""
    p = Pic(32, 32, 0)
    p.rect(0, 0, 31, 31, 13)
    for x in range(0, 32, 4):
        p.rect(x, 0, x, 31, 11)
    for y in range(0, 32, 4):
        p.rect(0, y, 31, y, 11)
    p.rect(2, 2, 29, 29, 13)
    p.rect(2, 22, 29, 29, 9)
    p.rect(20, 4, 28, 12, 3)
    p.rect(22, 8, 25, 12, 15)
    for (x, y, a, b) in ((8, 15, 14, 5), (15, 22, 5, 14)):
        p.ellipse(x, y, 4, 2.6, a)
        p.disc(x - 1, y, 1.2, b)
        p.set(x - 3, y - 1, 15)
    p.outline(1)
    return split(p)


def desk_pc():
    p = Pic(16, 16, 0)
    p.rect(0, 9, 15, 11, 3)
    p.rect(1, 12, 2, 15, 4)
    p.rect(13, 12, 14, 15, 4)
    p.rect(3, 1, 12, 7, 15)
    p.rect(4, 2, 11, 6, 8)
    p.rect(7, 8, 8, 9, 11)
    p.outline(1)
    return p


def lockers():
    p = Pic(16, 16, 0)
    for x in (0, 8):
        p.rect(x, 0, x + 7, 15, 8)
        p.rect(x + 1, 2, x + 6, 3, 15)
        p.rect(x + 1, 5, x + 6, 5, 15)
        p.set(x + 5, 9, 11)
    p.outline(1)
    return p


def pallet():
    p = Pic(16, 16, 0)
    p.rect(1, 12, 14, 15, 3)
    p.rect(2, 3, 13, 11, 2)
    p.rect(2, 7, 13, 7, 4)
    p.rect(7, 3, 8, 11, 4)
    p.outline(1)
    return p


def walton_counter():
    """Checkout with a scanner and a blue belt."""
    p = Pic(16, 16, 0)
    p.rect(0, 5, 15, 15, 6)
    p.rect(0, 3, 15, 6, 8)
    p.rect(10, 1, 13, 4, 15)
    p.rect(11, 2, 12, 2, 7)
    p.outline(1)
    return p


# ---------------------------------------------------------------- storage chests (MISC palette, farm set)
# style: 0 general store wood, 1 smithy iron, 2 grange timber, 3 trading post painted, 4 Walton tote
CHEST_COLS = [(6, 7, 13), (3, 4, 2), (7, 6, 13), (15, 11, 14), (15, 4, 5)]


def chest(style):
    body, dark, band = CHEST_COLS[style]
    p = Pic(16, 16, 0)
    if style == 4:      # a plastic tote with a snap lid
        p.rect(2, 5, 13, 14, body)
        p.rect(1, 3, 14, 5, dark)
        p.rect(3, 8, 12, 8, dark)
        p.rect(6, 3, 9, 4, band)
    else:
        p.rect(2, 6, 13, 14, body)
        p.ellipse(7.5, 6, 6, 3, body)
        p.rect(2, 6, 13, 7, dark)
        p.rect(2, 11, 13, 11, dark)
        p.rect(4, 3, 4, 14, band)
        p.rect(11, 3, 11, 14, band)
        p.rect(7, 7, 8, 9, 13)
        if style == 3:
            for x in (5, 9):
                p.set(x, 9, 14)
                p.set(x + 1, 13, 8)
    p.outline(1)
    return p
