"""Goodwill: pixel art for the Prince Royal Dr plaza and the store interiors, drawn from the user's photos.

Strip-mall look: beige painted brick, a green standing-seam metal roof band, aluminium-framed glass storefronts,
red metal awnings, yellow-painted curbs, cracked grey asphalt with yellow stall stripes."""
from __future__ import annotations

import random

from gfxkit import Pic

OUT = (52, 44, 56)

# ---------------------------------------------------------------- palettes (slots 2-7)
LOT = [(0, 0, 0), OUT,
       (132, 132, 140), (112, 112, 120), (92, 92, 102),        # 2-4 asphalt light/mid/dark
       (72, 72, 82),                                           # 5 crack / tar seal
       (240, 208, 72), (200, 168, 48),                         # 6-7 stripe yellow / worn
       (236, 236, 236),                                        # 8 white paint
       (208, 204, 196), (176, 172, 164),                       # 9-10 concrete walk light/joint
       (116, 176, 84), (84, 140, 68),                          # 11-12 grass strip
       (252, 220, 80), (64, 64, 72), (156, 152, 148)]          # 13 curb yellow, 14 road dark, 15 concrete shade
TREES = [(0, 0, 0), OUT,
         (64, 132, 72), (88, 164, 80), (132, 196, 96), (48, 104, 64),
         (128, 92, 68), (96, 68, 56), (160, 120, 84),
         (196, 196, 204), (232, 232, 236), (80, 80, 92), (220, 64, 56),   # 9-11 metal/greys, 12 red
         (120, 168, 232), (60, 100, 176), (248, 236, 200)]                # 13-14 blue, 15 cream
BRICK = [(0, 0, 0), OUT,
         (226, 214, 184), (208, 194, 162), (184, 170, 140),    # 2-4 painted brick light/mid/shadow
         (240, 232, 212),                                      # 5 trim / column cream
         (76, 132, 104), (52, 104, 80), (36, 76, 60),          # 6-8 green metal roof band
         (52, 64, 80), (92, 116, 140),                         # 9-10 glass dark / reflection
         (176, 184, 192), (120, 128, 140),                     # 11-12 aluminium frame light/dark
         (248, 248, 244),                                      # 13 sign white
         (36, 104, 196), (24, 64, 140)]                        # 14-15 Goodwill blue
SIGNS = [(0, 0, 0), OUT,
         (216, 56, 52), (180, 40, 44), (140, 28, 36),          # 2-4 red awning light/mid/dark
         (248, 244, 236),                                      # 5 white
         (84, 84, 92), (56, 56, 64),                           # 6-7 dark grey letters / black
         (60, 156, 88), (36, 116, 64),                         # 8-9 Papa green
         (200, 40, 48),                                        # 10 Papa red
         (232, 120, 168),                                      # 11 nails pink
         (48, 80, 160),                                        # 12 blue lettering
         (248, 200, 64), (255, 96, 64), (232, 220, 196)]       # 13 gold, 14 neon, 15 cream
CARS = [(0, 0, 0), OUT,
        (196, 52, 56), (148, 36, 44),                          # 2-3 red
        (168, 172, 180), (120, 124, 136),                      # 4-5 silver
        (240, 240, 236), (196, 196, 196),                      # 6-7 white
        (60, 88, 160), (40, 60, 120),                          # 8-9 blue
        (52, 52, 60), (32, 32, 40),                            # 10-11 black / tyres
        (144, 196, 232), (88, 120, 148),                       # 12-13 windshield
        (252, 236, 160), (120, 100, 84)]                       # 14 lights, 15 brown
MISC = [(0, 0, 0), OUT,
        (196, 196, 212), (160, 160, 184), (124, 124, 152), (232, 232, 244),
        (196, 140, 92), (156, 104, 72),
        (100, 176, 76), (136, 204, 88), (68, 136, 72),
        (248, 236, 220), (220, 200, 180),
        (255, 212, 88), (232, 140, 96), (120, 228, 240)]
PLAZA_PALS = [LOT, TREES, BRICK, SIGNS, CARS, MISC]

# indoor
FLOORW = [(0, 0, 0), OUT,
          (240, 236, 224), (212, 208, 200), (184, 180, 172),   # 2-4 VCT floor tile light / speckle / grout
          (232, 220, 196), (208, 196, 172),                    # 5-6 wall beige / shade
          (76, 132, 104), (52, 104, 80),                       # 7-8 green trim
          (172, 168, 160), (144, 140, 134),                    # 9-10 backroom concrete
          (252, 252, 248),                                     # 11 white
          (220, 48, 44),                                       # 12 exit red
          (152, 52, 64), (112, 36, 52),                        # 13-14 carpet (buffet)
          (64, 60, 64)]                                        # 15 rubber base / dark
FIXT = [(0, 0, 0), OUT,
        (220, 224, 232), (176, 180, 192), (128, 132, 148),     # 2-4 chrome
        (212, 164, 116), (176, 128, 88), (136, 96, 68),        # 5-7 wood
        (204, 164, 112), (164, 124, 80),                       # 8-9 cardboard
        (40, 40, 48), (252, 252, 248),                         # 10 black 11 white
        (36, 104, 196), (216, 56, 52), (248, 208, 64), (72, 160, 96)]   # 12 blue 13 red 14 yellow 15 green
GOODS = [(0, 0, 0), OUT,
         (220, 64, 64), (248, 148, 176), (248, 156, 72), (248, 220, 88), (96, 184, 96), (72, 184, 184),
         (80, 128, 224), (48, 64, 128), (152, 96, 200), (248, 248, 244), (164, 164, 172), (44, 44, 52),
         (148, 100, 68), (96, 132, 184)]      # 2 red .. 15 denim
WARES = [(0, 0, 0), OUT,
         (244, 240, 228), (208, 200, 184),                     # 2-3 ceramic white / shade
         (160, 208, 220), (112, 168, 188),                     # 4-5 glass
         (60, 60, 72), (100, 104, 116),                        # 6-7 electronics black / grey
         (232, 180, 72), (196, 132, 52),                       # 8-9 brass / amber
         (196, 88, 72), (120, 168, 104), (104, 136, 208),      # 10 terracotta 11 sage 12 cobalt
         (240, 200, 216), (168, 120, 88), (248, 236, 176)]     # 13 pink 14 wood 15 cream


# ---------------------------------------------------------------- helpers
FONT = {
    "A": ["010", "101", "111", "101", "101"], "B": ["110", "101", "110", "101", "110"], "C": ["011", "100", "100", "100", "011"],
    "D": ["110", "101", "101", "101", "110"], "E": ["111", "100", "110", "100", "111"], "F": ["111", "100", "110", "100", "100"],
    "G": ["011", "100", "101", "101", "011"], "H": ["101", "101", "111", "101", "101"], "I": ["111", "010", "010", "010", "111"],
    "J": ["001", "001", "001", "101", "010"], "K": ["101", "110", "100", "110", "101"], "L": ["100", "100", "100", "100", "111"],
    "M": ["10001", "11011", "10101", "10001", "10001"], "N": ["1001", "1101", "1011", "1001", "1001"], "O": ["010", "101", "101", "101", "010"],
    "P": ["110", "101", "110", "100", "100"], "Q": ["010", "101", "101", "110", "011"], "R": ["110", "101", "110", "101", "101"],
    "S": ["011", "100", "010", "001", "110"], "T": ["111", "010", "010", "010", "010"], "U": ["101", "101", "101", "101", "111"],
    "V": ["101", "101", "101", "101", "010"], "W": ["10001", "10001", "10101", "11011", "10001"], "X": ["101", "101", "010", "101", "101"],
    "Y": ["101", "101", "010", "010", "010"], "Z": ["111", "001", "010", "100", "111"], "'": ["1", "1", "0", "0", "0"],
    "0": ["111", "101", "101", "101", "111"], "1": ["010", "110", "010", "010", "111"], "2": ["110", "001", "010", "100", "111"],
    "3": ["110", "001", "010", "001", "110"], "4": ["101", "101", "111", "001", "001"], "5": ["111", "100", "110", "001", "110"],
    "6": ["011", "100", "110", "101", "010"], "7": ["111", "001", "010", "010", "010"], "8": ["010", "101", "010", "101", "010"],
    "9": ["010", "101", "011", "001", "110"], "-": ["000", "000", "111", "000", "000"], ".": ["0", "0", "0", "0", "1"],
    " ": ["00", "00", "00", "00", "00"], "&": ["0100", "1010", "0100", "1011", "0110"], "$": ["011", "110", "010", "011", "110"],
}


def text_w(s, scale=1):
    return sum((len(FONT[ch][0]) + 1) * scale for ch in s.upper()) - scale


def draw_text(p, x, y, s, c, scale=1, shadow=None):
    for ch in s.upper():
        g = FONT[ch]
        for r, row in enumerate(g):
            for k, bit in enumerate(row):
                if bit == "1":
                    for dy in range(scale):
                        for dx in range(scale):
                            if shadow is not None:
                                p.set(x + k * scale + dx + 1, y + r * scale + dy + 1, shadow)
                            p.set(x + k * scale + dx, y + r * scale + dy, c)
        x += (len(g[0]) + 1) * scale
    return x


def slice16(big):
    """A big Pic cut into rows of 16x16 Pics."""
    rows = []
    for ty in range(big.h // 16):
        row = []
        for tx in range(big.w // 16):
            p = Pic(16, 16, 0)
            for y in range(16):
                for x in range(16):
                    p.set(x, y, big.get(tx * 16 + x, ty * 16 + y))
            row.append(p)
        rows.append(row)
    return rows


# ---------------------------------------------------------------- the lot
def asphalt(seed, stripe=None):
    """Grey asphalt with speckle and a few tar-sealed cracks.  stripe: 'l'/'r' yellow stall line at that edge,
       'h' a stall end line along the top, 'arrowL'/'arrowR' painted lane arrows."""
    rnd = random.Random(seed)
    p = Pic(16, 16, 3)
    p.noise([2, 4], seed, 0.35)
    if seed % 3 == 0:
        x, y = rnd.randrange(16), 0
        while y < 16:
            p.set(x, y, 5)
            x = max(0, min(15, x + rnd.choice((-1, 0, 1))))
            y += 1
    if stripe in ("l", "lh"):
        p.rect(0, 0, 1, 15, 6)
        p.noise([7], seed + 1, 0.2, 0, 0, 1, 15)
    if stripe in ("r", "rh"):
        p.rect(14, 0, 15, 15, 6)
        p.noise([7], seed + 1, 0.2, 14, 0, 15, 15)
    if stripe in ("h", "lh", "rh"):
        p.rect(0, 0, 15, 1, 6)
    if stripe == "arrowR":
        p.rect(2, 7, 11, 8, 8)
        for k in range(4):
            p.rect(9 + k, 4 + k, 9 + k, 11 - k, 8)
    if stripe == "arrowL":
        p.rect(4, 7, 13, 8, 8)
        for k in range(4):
            p.rect(6 - k, 4 + k, 6 - k, 11 - k, 8)
    if stripe == "center":
        p.rect(0, 7, 6, 8, 6)
        p.rect(10, 7, 15, 8, 6)
    return p


def road(seed, line=None):
    p = Pic(16, 16, 14)
    p.noise([4, 5], seed, 0.25)
    if line == "v":
        for y in (1, 2, 3, 4, 9, 10, 11, 12):
            p.rect(7, y, 8, y, 6)
    if line == "edge":
        p.rect(14, 0, 15, 15, 8)
    return p


def sidewalk(seed, edge=None):
    p = Pic(16, 16, 9)
    p.rect(0, 15, 15, 15, 10)
    p.rect(15, 0, 15, 15, 10)
    p.noise([15], seed, 0.06)
    if edge == "curb_s":           # yellow curb along the bottom
        p.rect(0, 12, 15, 15, 13)
        p.rect(0, 12, 15, 12, 7)
    if edge == "curb_n":
        p.rect(0, 0, 15, 3, 13)
        p.rect(0, 3, 15, 3, 7)
    return p


def grass_strip(seed):
    p = Pic(16, 16, 11)
    p.noise([12], seed, 0.3)
    return p


def curb_stop():
    """A concrete parking block (wheel stop)."""
    p = asphalt(5, None)
    p.rect(1, 9, 14, 12, 9)
    p.rect(1, 12, 14, 12, 15)
    p.outline(1)
    return p


# ---------------------------------------------------------------- storefronts (top row, facing the lot)
def facade(w, name, kind, sign_text, sign_style, door_cols, glass_cols, roof="green"):
    """A strip-mall unit w metatiles wide and 5 tall: green roof band, sign band, glass storefront, base.
       kind: 'goodwill' | 'plain' | 'empty'.  Returns rows of 16x16 Pics."""
    W, H = w * 16, 80
    p = Pic(W, H, 2)
    # brick courses
    for y in range(16, H):
        for x in range(W):
            if y % 4 == 3:
                p.set(x, y, 3)
            elif (x + ((y // 4) % 2) * 4) % 8 == 0:
                p.set(x, y, 3)
    # green standing-seam roof band
    p.rect(0, 0, W - 1, 11, 6)
    for x in range(0, W, 4):
        p.rect(x, 0, x, 11, 7)
    p.rect(0, 11, W - 1, 12, 8)
    p.rect(0, 13, W - 1, 15, 4)      # shadow under the band
    # sign band 16..31
    if sign_style == "goodwill":
        # blue square "g" logo then white letters
        # the blue square with its smiling white g, then the white letters (dark edge, like the photo)
        tw = text_w(sign_text, 2)
        x0 = (W - tw - 20) // 2
        p.rect(x0, 17, x0 + 15, 30, 14)
        p.rect(x0, 30, x0 + 15, 30, 15)
        p.ellipse(x0 + 7.5, 22.5, 3.5, 3.5, 13)
        p.ellipse(x0 + 7.5, 22.5, 1.6, 1.6, 14)
        p.rect(x0 + 10, 20, x0 + 11, 27, 13)
        p.line(x0 + 4, 27, x0 + 8, 28, 13)
        p.line(x0 + 8, 28, x0 + 11, 26, 13)
        draw_text(p, x0 + 20, 19, sign_text, 13, 2, shadow=12)
    elif sign_style == "box":       # white sign box with coloured letters (Binmart / daycare)
        tw = text_w(sign_text, 1)
        x0 = (W - tw) // 2 - 4
        p.rect(x0, 18, x0 + tw + 7, 29, 13)
        p.rect(x0, 29, x0 + tw + 7, 29, 12)
        draw_text(p, x0 + 4, 21, sign_text, 14)
    elif sign_style == "rent":
        p.rect(W // 2 - 26, 19, W // 2 + 25, 28, 13)
        draw_text(p, W // 2 - 22, 21, "FOR RENT", 9)
    # columns and glass storefront 32..71
    for c in range(w):
        x = c * 16
        if c in glass_cols or c in door_cols:
            p.rect(x, 34, x + 15, 69, 9)
            p.rect(x, 34, x + 15, 35, 11)
            p.rect(x, 68, x + 15, 69, 11)
            p.rect(x, 34, x + 1, 69, 11)
            p.line(x + 3, 60, x + 11, 38, 10)
            p.line(x + 6, 62, x + 13, 42, 10)
            if c in door_cols:
                p.rect(x + 2, 40, x + 13, 69, 9)
                p.rect(x + 7, 40, x + 8, 69, 12)
                p.rect(x + 5, 52, x + 6, 56, 11)
                p.rect(x + 9, 52, x + 10, 56, 11)
                if kind == "goodwill":
                    p.rect(x + 3, 44, x + 6, 47, 13)     # store hours card
        if c % 4 == 0 and c not in door_cols:
            p.rect(x, 32, x + 3, 71, 5)                  # cream column
            p.rect(x + 1, 40, x + 2, 64, 7)              # green inset stripe
    # base: yellow curb edge of the walk is drawn by the sidewalk; brick sill here
    p.rect(0, 72, W - 1, 75, 4)
    p.rect(0, 76, W - 1, 79, 3)
    if kind == "empty":
        for c in glass_cols:
            p.rect(c * 16 + 2, 38, c * 16 + 13, 66, 4)   # papered-over windows
    return slice16(p)


# ---------------------------------------------------------------- bottom row (facing the lot, seen from above)
def roof_front(w, doors, awning_cols, glass_cols, logo=None):
    """A bottom-row store seen from the lot, looking down on it: the covered entrance edge (glass doors, awnings),
       then the parapet with its green metal band (signs go over it), then the flat roof.  4 rows."""
    W, H = w * 16, 64
    p = Pic(W, H, 11)
    # row 0: the storefront edge under the overhang
    p.rect(0, 0, W - 1, 15, 5)
    for c in range(w):
        x = c * 16
        if c in glass_cols or c in doors:
            p.rect(x, 2, x + 15, 13, 9)
            p.rect(x, 2, x + 15, 2, 11)
            p.line(x + 3, 12, x + 9, 4, 10)
        if c in doors:
            p.rect(x + 2, 2, x + 13, 15, 9)
            p.rect(x + 7, 2, x + 8, 15, 12)
            p.rect(x + 2, 13, x + 13, 15, 3)     # door mat
        if c % 4 == 0 and c not in doors:
            p.rect(x, 0, x + 3, 15, 5)
    p.rect(0, 0, W - 1, 0, 4)
    # row 1: fascia / parapet with the green standing-seam band
    p.rect(0, 16, W - 1, 31, 2)
    for y in range(16, 32):
        if y % 4 == 3:
            p.rect(0, y, W - 1, y, 3)
    p.rect(0, 26, W - 1, 31, 6)
    for x in range(0, W, 4):
        p.rect(x, 26, x, 31, 7)
    p.rect(0, 31, W - 1, 31, 8)
    if logo:
        # Goodwill's blue square "g" and white letters, readable from the lot
        tw = text_w(logo, 2)
        x0 = (W - tw - 16) // 2
        p.rect(x0, 15, x0 + 11, 26, 14)
        p.ellipse(x0 + 5.5, 19.5, 3, 3, 13)
        p.ellipse(x0 + 5.5, 19.5, 1.2, 1.2, 14)
        p.rect(x0 + 8, 17, x0 + 8, 24, 13)
        p.line(x0 + 3, 24, x0 + 7, 25, 13)
        draw_text(p, x0 + 16, 16, logo, 13, 2, shadow=12)
    # rows 2-3: flat gravel roof with rooftop units
    for y in range(32, 64):
        for x in range(W):
            if ((x % 16) * 7 + y * 13) % 11 == 0:
                p.set(x, y, 12)
    for k in range(w // 6):
        x = 16 + k * 96
        if x + 16 < W:
            p.rect(x + 1, 40, x + 14, 52, 11)
            p.rect(x + 1, 52, x + 14, 53, 12)
    return p


# a second palette set lets the bottom row use SIGNS for awnings: helpers draw into a big Pic with BRICK colours,
# awnings/letters are separate overlay objects in the SIGNS palette (see sets).
def awning(w, text, letter_col=6, style="red"):
    """A red standing-seam metal awning w wide (2 rows) with big letters above it on the wall (Shawn's)."""
    W = w * 16
    p = Pic(W, 32, 0)
    if text:
        sc = 2 if text_w(text, 2) <= W - 8 else 1
        tw = text_w(text, sc)
        draw_text(p, (W - tw) // 2, 2 if sc == 2 else 6, text, letter_col, sc, shadow=7)
    p.rect(0, 16, W - 1, 26, 2 if style == "red" else 8)
    for x in range(0, W, 4):
        p.rect(x, 16, x, 26, 3 if style == "red" else 9)
    p.rect(0, 25, W - 1, 26, 4 if style == "red" else 9)
    return slice16(p)


def awning_n(w, text, letter_col=6, letter_shadow=7):
    """North-facing version for the bottom row, seen from above: the red awning sticking out over the storefront
       edge (row 0) and big letters on the parapet behind it (row 1)."""
    W = w * 16
    p = Pic(W, 32, 0)
    p.rect(0, 0, W - 1, 9, 2)
    for x in range(0, W, 4):
        p.rect(x, 0, x, 9, 3)
    p.rect(0, 8, W - 1, 9, 4)
    if text:
        tw = text_w(text, 2)
        draw_text(p, (W - tw) // 2, 16, text, letter_col, 2, shadow=letter_shadow)
    return slice16(p)


def sign_box(text, c_text, c_box=5, c_rule=12, sub=None):
    """A white roof sign box like HONG KONG BUFFET with a blue sub-line."""
    tw = text_w(text, 2)
    W = ((tw + 12) // 16 + 1) * 16
    p = Pic(W, 32, 0)
    p.rect(1, 1, W - 2, 30, c_box)
    p.rect(0, 0, W - 1, 0, 6)
    p.rect(0, 31, W - 1, 31, 6)
    p.rect(0, 0, 0, 31, 6)
    p.rect(W - 1, 0, W - 1, 31, 6)
    draw_text(p, (W - tw) // 2, 4, text, c_text, 2)
    if sub:
        sw = text_w(sub)
        draw_text(p, (W - sw) // 2, 22, sub, c_rule)
    return slice16(p)


def pylon_papa():
    """The Papa John's pylon: green arch cap, white panel with red letters, on a cream post (2 wide x 4 tall)."""
    p = Pic(32, 64, 0)
    p.rect(2, 6, 29, 14, 8)
    p.ellipse(15.5, 8, 13, 6, 8)
    p.rect(4, 8, 27, 9, 9)
    p.rect(3, 14, 28, 34, 5)
    p.rect(3, 14, 28, 15, 9)
    p.rect(3, 33, 28, 34, 9)
    draw_text(p, 5, 18, "PAPA", 10)
    draw_text(p, 4, 26, "JOHNS", 10) if False else draw_text(p, 6, 26, "JOHNS", 10)
    p.rect(13, 35, 18, 60, 15)
    p.rect(13, 35, 13, 60, 6)
    p.rect(9, 60, 22, 63, 6)
    p.outline(1)
    return slice16(p)


def car(colour, facing="up"):
    """A parked car seen from above, 1 wide x 2 tall.  colour: (body, shade) indices in CARS."""
    b, s = colour
    p = Pic(16, 32, 0)
    p.rect(2, 2, 13, 29, b)
    p.rect(2, 2, 13, 3, s)
    p.rect(2, 28, 13, 29, s)
    p.rect(3, 8, 12, 12, 12)      # windshield
    p.rect(3, 21, 12, 24, 13)     # rear glass
    p.rect(4, 13, 11, 20, s)      # roof
    p.rect(1, 6, 1, 10, 11)
    p.rect(14, 6, 14, 10, 11)
    p.rect(1, 21, 1, 25, 11)
    p.rect(14, 21, 14, 25, 11)
    if facing == "up":
        p.set(3, 2, 14)
        p.set(12, 2, 14)
    else:
        p.set(3, 29, 14)
        p.set(12, 29, 14)
    p.outline(1)
    return slice16(p)


def car_h(colour, facing="r"):
    """A car parked sideways in a north-south row (2 wide x 1 tall), seen from above."""
    b, sh = colour
    p = Pic(32, 16, 0)
    p.rect(2, 2, 29, 13, b)
    p.rect(2, 2, 3, 13, sh)
    p.rect(28, 2, 29, 13, sh)
    if facing == "r":
        p.rect(19, 3, 23, 12, 12)
        p.rect(7, 3, 9, 12, 13)
        p.set(29, 3, 14)
        p.set(29, 12, 14)
    else:
        p.rect(8, 3, 12, 12, 12)
        p.rect(22, 3, 24, 12, 13)
        p.set(2, 3, 14)
        p.set(2, 12, 14)
    p.rect(12, 4, 18, 11, sh) if facing == "r" else p.rect(13, 4, 19, 11, sh)
    for x in (6, 24):
        p.rect(x, 1, x + 3, 1, 11)
        p.rect(x, 14, x + 3, 14, 11)
    p.outline(1)
    return slice16(p)[0]


def stall_h(seed, top=False):
    """Asphalt with a white-yellow stall line along the top (rows of east-west stalls)."""
    p = asphalt(seed)
    p.rect(0, 0, 15, 1, 6)
    p.noise([7], seed + 2, 0.2, 0, 0, 15, 1)
    return p


def island(seed):
    """The grass strip down the middle of a double parking row."""
    p = Pic(16, 16, 11)
    p.noise([12], seed, 0.3)
    p.rect(0, 0, 0, 15, 13)
    p.rect(15, 0, 15, 15, 13)
    return p


def apt_roof(part, seed):
    """Blakewood Apartments: dark shingle roof running north-south (TREES palette: 11 dark grey, 9 light grey)."""
    p = Pic(16, 16, 11)
    for y in range(0, 16, 3):
        if (y // 3 + seed) % 2:
            p.rect(0, y, 15, y, 9)
    if part == "ridge":
        p.rect(7, 0, 8, 15, 9)
    if part == "eaveL":
        p.rect(0, 0, 1, 15, 7)
    if part == "eaveR":
        p.rect(14, 0, 15, 15, 7)
    return p


def apt_wall(kind):
    """The lot-facing (west) side of an apartment block: red brick with doors and windows."""
    p = Pic(16, 16, 6)
    for y in range(0, 16, 3):
        p.rect(0, y, 15, y, 7)
    if kind == "door":
        p.rect(4, 2, 11, 15, 8)
        p.rect(5, 3, 10, 15, 7)
        p.set(9, 9, 15)
        p.rect(3, 0, 12, 1, 15)
    if kind == "window":
        p.rect(4, 3, 11, 11, 15)
        p.rect(5, 4, 10, 10, 13)
        p.rect(7, 4, 8, 10, 15)
    return p


def cart_corral():
    p = Pic(16, 16, 0)
    p.rect(1, 2, 14, 13, 3)
    p.rect(2, 3, 13, 12, 0)
    for x in range(3, 13, 3):
        p.rect(x, 4, x + 1, 11, 2)
    p.outline(1)
    return p


def bell_post():
    """The drive-thru donation bell on a post."""
    p = Pic(16, 32, 0)
    p.rect(7, 10, 8, 30, 10)
    p.rect(4, 2, 11, 11, 13)
    p.rect(5, 3, 10, 10, 14)
    p.disc(7.5, 7, 2, 12)
    p.rect(5, 30, 10, 31, 11)
    p.outline(1)
    return slice16(p)


def donation_sign():
    p = Pic(32, 32, 0)
    p.rect(1, 2, 30, 18, 14)
    draw_text(p, 4, 4, "DONATE", 15)
    draw_text(p, 4, 11, "HERE", 15)
    p.rect(14, 18, 17, 31, 10)
    p.outline(1)
    return slice16(p)


def lamp_pole():
    p = Pic(16, 48, 0)
    p.rect(7, 6, 8, 46, 10)
    p.rect(3, 2, 12, 6, 9)
    p.rect(4, 6, 11, 7, 15)
    p.rect(5, 46, 10, 47, 11)
    p.outline(1)
    return slice16(p)


# ---------------------------------------------------------------- interiors
def vct(seed):
    p = Pic(16, 16, 2)
    p.noise([3], seed, 0.12)
    p.rect(0, 15, 15, 15, 4)
    p.rect(15, 0, 15, 15, 4)
    return p


def concrete(seed):
    p = Pic(16, 16, 9)
    p.noise([10], seed, 0.15)
    if seed % 2:
        p.line(0, 9, 15, 11, 10)
    return p


def carpet(seed):
    p = Pic(16, 16, 13)
    for y in range(16):
        for x in range(16):
            if (x * 3 + y * 5 + seed) % 7 == 0:
                p.set(x, y, 14)
    return p


def wall_in(trim=True, kind=None):
    p = Pic(16, 16, 5)
    p.rect(0, 0, 15, 1, 6)
    if trim:
        p.rect(0, 11, 15, 12, 7)
        p.rect(0, 13, 15, 15, 15)
    if kind == "exit":
        p.rect(3, 2, 12, 15, 12)
        p.rect(4, 3, 11, 15, 11)
        p.rect(4, 3, 11, 3, 12)
        p.rect(9, 8, 10, 9, 15)
    if kind == "clock":      # the time clock
        p.rect(4, 2, 11, 10, 15)
        p.disc(7.5, 5.5, 2.6, 11)
        p.line(7, 5, 7, 4, 15)
        p.line(8, 6, 9, 6, 15)
        p.rect(5, 9, 10, 9, 12)
    if kind == "window":
        p.rect(2, 2, 13, 10, 11)
        p.rect(3, 3, 12, 9, 15)
    return p


def wall_top():
    p = Pic(16, 16, 15)
    p.rect(0, 12, 15, 15, 6)
    return p


def door_glass():
    p = Pic(16, 16, 15)
    p.rect(1, 0, 14, 15, 11)
    p.rect(2, 1, 13, 15, 3)
    p.rect(7, 1, 8, 15, 4)
    return p


def mat():
    p = Pic(16, 16, 15)
    p.rect(1, 1, 14, 14, 10)
    for y in range(2, 14, 2):
        p.rect(2, y, 13, y, 15)
    return p


def rack(cols, seed, orient="h"):
    """A round-bar clothing rack loaded with hangers; colours from GOODS."""
    rnd = random.Random(seed)
    p = Pic(16, 16, 0)
    if orient == "h":
        p.rect(0, 3, 15, 3, 12)
        for x in range(0, 16, 2):
            c = rnd.choice(cols)
            p.rect(x, 4, x + 1, 13, c)
            p.set(x, 13, 1)
        p.rect(0, 14, 15, 15, 1) if False else None
    else:
        p.rect(7, 0, 8, 15, 12)
        for y in range(0, 16, 2):
            c = rnd.choice(cols)
            p.rect(2, y, 13, y + 1, c)
    p.outline(1)
    return p


def zrack():
    """The rolling Z rack (2 wide x 2 tall): chrome Z base, top bar."""
    p = Pic(32, 32, 0)
    p.rect(2, 2, 29, 3, 2)
    p.rect(2, 2, 3, 28, 3)
    p.rect(28, 2, 29, 28, 3)
    p.line(3, 28, 28, 20, 4)
    p.rect(1, 28, 30, 29, 4)
    for x in (2, 28):
        p.disc(x + 0.5, 30, 1.5, 10)
    p.outline(1)
    return slice16(p)


def gondola(seed, kind="wares"):
    """A free-standing shelf unit seen from above at an angle: top shelf edge plus goods on two levels."""
    rnd = random.Random(seed)
    p = Pic(16, 16, 0)
    p.rect(0, 0, 15, 15, 7)
    p.rect(1, 1, 14, 6, 3)
    p.rect(1, 8, 14, 14, 3)
    p.rect(0, 7, 15, 7, 6)
    p.rect(0, 15, 15, 15, 6)
    for y0 in (1, 8):
        x = 1
        while x < 14:
            w = rnd.choice((2, 3, 3, 4))
            c = rnd.choice((2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 15))
            hgt = rnd.randint(3, 5)
            p.rect(x, y0 + 5 - hgt, min(14, x + w - 2), y0 + 5, c)
            x += w
    p.outline(1)
    return p


def wall_shelf(kind, seed):
    """Wall shelving with a goods type: pillows, electronics, bags, kids, books, housewares."""
    rnd = random.Random(seed + hash(kind) % 100)
    p = Pic(16, 16, 3)
    for y in (5, 10, 15):
        p.rect(0, y, 15, y, 7)
    for y0 in (0, 5, 10):
        if kind == "pillows":
            for x in range(0, 16, 5):
                p.ellipse(x + 2, y0 + 2.5, 2.4, 2, rnd.choice((3, 5, 8, 11, 13)))
        elif kind == "electronics":
            for x in range(0, 16, 6):
                p.rect(x, y0 + 1, x + 4, y0 + 4, rnd.choice((6, 7)))
                p.set(x + 1, y0 + 2, 4)
        elif kind == "bags":
            for x in range(0, 16, 4):
                c = rnd.choice((10, 14, 8, 9, 13))
                p.rect(x, y0 + 2, x + 3, y0 + 4, c)
                p.line(x, y0 + 2, x + 1, y0, 7)
                p.line(x + 3, y0 + 2, x + 2, y0, 7)
        elif kind == "books":
            x = 0
            while x < 16:
                p.rect(x, y0 + 1, x, y0 + 4, rnd.choice((10, 11, 12, 13, 14, 8)))
                x += 1 + rnd.randrange(2)
        else:   # housewares
            for x in range(0, 16, 4):
                c = rnd.choice((2, 4, 10, 11, 12, 8))
                p.rect(x, y0 + 2, x + 2, y0 + 4, c)
                p.set(x + 1, y0 + 1, c)
    return p


def table(part="m"):
    p = Pic(16, 16, 0)
    p.rect(0, 2, 15, 11, 5)
    p.rect(0, 2, 15, 3, 2) if False else None
    p.rect(0, 11, 15, 12, 7)
    if part in ("l", "one"):
        p.rect(1, 12, 2, 15, 4)
    if part in ("r", "one"):
        p.rect(13, 12, 14, 15, 4)
    p.outline(1)
    return p


def gaylord(fill_cols, seed, label=None):
    """The big cardboard donation box (2x2): brown sides, contents heaped on top."""
    rnd = random.Random(seed)
    p = Pic(32, 32, 0)
    p.rect(1, 6, 30, 31, 8)
    p.rect(1, 6, 30, 9, 9)
    for x in range(4, 30, 8):
        p.rect(x, 10, x, 31, 9)
    for _ in range(40):
        x, y = rnd.randrange(3, 29), rnd.randrange(1, 9)
        p.disc(x, y, rnd.uniform(1, 2.5), rnd.choice(fill_cols))
    if label:
        draw_text(p, 6, 18, label, 10)
    p.outline(1)
    return slice16(p)


def compactor():
    """The clothing compactor/baler (2 wide x 3 tall): steel box, door, warning stripes."""
    p = Pic(32, 48, 0)
    p.rect(1, 1, 30, 46, 3)
    p.rect(1, 1, 30, 4, 2)
    p.rect(4, 8, 27, 34, 4)
    p.rect(5, 9, 26, 33, 2)
    for x in range(1, 31, 4):
        p.rect(x, 40, x + 1, 45, 14)
    p.rect(24, 12, 26, 14, 13)
    p.outline(1)
    return slice16(p)


def cart(full=True, seed=0):
    """A shopping cart (from above), loaded with priced wares."""
    rnd = random.Random(seed)
    p = Pic(16, 16, 0)
    p.rect(1, 2, 14, 12, 3)
    p.rect(2, 3, 13, 11, 0)
    for x in range(2, 14, 2):
        p.rect(x, 3, x, 11, 2)
    if full:
        for _ in range(9):
            p.disc(rnd.randrange(3, 13), rnd.randrange(4, 11), 1.6, rnd.choice((12, 13, 14, 15, 5, 8)))
    p.rect(0, 12, 15, 13, 4)
    p.set(2, 14, 10)
    p.set(13, 14, 10)
    p.outline(1)
    return p


def register():
    p = Pic(16, 16, 0)
    p.rect(0, 6, 15, 15, 6)
    p.rect(0, 6, 15, 7, 5)
    p.rect(3, 0, 12, 6, 10)
    p.rect(4, 1, 11, 3, 15)
    p.rect(4, 4, 11, 5, 3)
    p.outline(1)
    return p


def counter(part):
    p = Pic(16, 16, 0)
    p.rect(0, 3, 15, 15, 6)
    p.rect(0, 3, 15, 6, 5)
    p.rect(0, 14, 15, 15, 7)
    if part == "l":
        p.rect(0, 3, 1, 15, 7)
    if part == "r":
        p.rect(14, 3, 15, 15, 7)
    p.outline(1)
    return p


def fitting_room():
    """A fitting-room stall with its curtain (1 wide x 2 tall)."""
    p = Pic(16, 32, 0)
    p.rect(0, 0, 15, 31, 5)
    p.rect(1, 2, 14, 31, 12)
    for x in range(2, 14, 3):
        p.rect(x, 3, x, 31, 1)
    p.rect(0, 0, 15, 2, 4)
    p.outline(1)
    return slice16(p)


def desk():
    p = Pic(32, 16, 0)
    p.rect(0, 3, 31, 15, 6)
    p.rect(0, 3, 31, 6, 5)
    p.rect(4, 0, 12, 5, 10)        # monitor
    p.rect(5, 1, 11, 3, 12)
    p.rect(18, 4, 27, 5, 11)      # papers
    p.rect(20, 1, 22, 4, 13)      # mug
    p.outline(1)
    return slice16(p)


def fridge():
    p = Pic(16, 32, 0)
    p.rect(1, 1, 14, 31, 11)
    p.rect(1, 12, 14, 12, 3)
    p.rect(11, 4, 12, 9, 3)
    p.rect(11, 15, 12, 22, 3)
    p.outline(1)
    return slice16(p)


def toaster_counter():
    p = counter("m")
    p.rect(4, 0, 11, 4, 2)
    p.rect(5, 0, 6, 1, 10)
    p.rect(9, 0, 10, 1, 10)
    return p


def lunch_table():
    p = Pic(32, 16, 0)
    p.rect(0, 2, 31, 11, 11)
    p.rect(0, 11, 31, 12, 3)
    p.rect(2, 12, 3, 15, 4)
    p.rect(28, 12, 29, 15, 4)
    p.outline(1)
    return slice16(p)


def bin_cage():
    """A rolling clothing bin (canvas hamper on a frame)."""
    p = Pic(16, 16, 0)
    p.rect(1, 3, 14, 14, 12)
    p.rect(1, 3, 14, 5, 2)
    p.rect(3, 6, 12, 13, 15) if False else None
    p.rect(1, 14, 14, 15, 4)
    p.outline(1)
    return p


# ---------------------------------------------------------------- Street View pass (ref/streetview)
def pylon_plaza():
    """The Prince Royal Plaza pylon at the entrance: green frame with a crown cap, script name, stacked tenant panels,
       on a green post.  3 wide x 6 tall, SIGNS palette."""
    p = Pic(48, 96, 0)
    # crown cap
    p.rect(3, 4, 44, 15, 8)
    for k, cx in enumerate((10, 23.5, 37)):
        p.disc(cx, 4, 3, 13)
        p.disc(cx, 4, 1.2, 10)
    draw_text(p, 24 - text_w("PRINCE") // 2, 6, "PRINCE", 5)
    draw_text(p, 24 - text_w("ROYAL") // 2, 12, "ROYAL", 13)
    p.rect(3, 18, 44, 18, 9)
    # frame + panels
    p.rect(3, 16, 44, 84, 8)
    p.rect(3, 16, 4, 84, 9)
    panels = [("HONG KONG", 2, 5), ("BUFFET", 2, 5), ("NAILS PRO", 12, 5), ("CLIPS", 6, 5),
              ("CLINIC", 12, 5), ("FLEA MKT", 6, 15), ("GOODWILL", 5, 12), ("DAYCARE", 11, 5), ("FOR LEASE", 2, 5)]
    y = 20
    for text, c, bg in panels:
        p.rect(5, y, 42, y + 5, bg)
        tw = text_w(text)
        draw_text(p, 24 - tw // 2, y, text, c)
        y += 7
    # post on a planter
    p.rect(20, 85, 27, 92, 9)
    p.rect(21, 85, 21, 92, 8)
    p.rect(14, 92, 33, 95, 15)
    p.outline(1)
    return slice16(p)


def lamp_double():
    """Tall lot light: two shoebox heads on a T arm, grey pole on a yellow-painted concrete base (1x3, LOT palette)."""
    p = Pic(16, 48, 0)
    p.rect(1, 3, 14, 3, 15)
    p.rect(0, 1, 4, 4, 9)
    p.rect(11, 1, 15, 4, 9)
    p.rect(0, 4, 4, 4, 8)
    p.rect(11, 4, 15, 4, 8)
    p.rect(7, 4, 8, 40, 3)
    p.rect(7, 4, 7, 40, 2)
    p.rect(5, 40, 10, 47, 13)
    p.rect(5, 40, 5, 47, 6)
    p.rect(10, 41, 10, 47, 7)
    p.outline(1)
    return slice16(p)


def space_sign():
    """The wooden SPACE AVAILABLE sign on two posts (2x2, MISC palette)."""
    p = Pic(32, 32, 0)
    p.rect(2, 3, 29, 20, 11)
    p.rect(2, 3, 29, 4, 6)
    p.rect(2, 19, 29, 20, 7)
    draw_text(p, 7, 6, "SPACE", 7)
    draw_text(p, 4, 12, "AVAILABLE", 7)
    p.rect(5, 21, 6, 31, 7)
    p.rect(25, 21, 26, 31, 7)
    p.outline(1)
    return slice16(p)


def gable_sign(w, text):
    """Bright Beginnings: a green metal gable over the entrance with its name board (w x 2, SIGNS palette)."""
    W = w * 16
    p = Pic(W, 32, 0)
    for y in range(0, 14):
        half = int((W / 2) * (y + 1) / 14)
        p.rect(W // 2 - half, y, W // 2 + half - 1, y, 8 if y < 12 else 9)
    for x in range(W // 2 % 4, W, 4):
        for y in range(14):
            if p.get(x, y) == 8:
                p.set(x, y, 9)
    p.rect(4, 15, W - 5, 25, 5)
    p.rect(4, 25, W - 5, 25, 6)
    tw = text_w(text)
    draw_text(p, (W - tw) // 2, 18, text, 11)
    p.outline(1)
    return slice16(p)


def portico():
    """Goodwill's west end seen from above: the cream pillared portico roof over the side double doors (2x3, BRICK)."""
    p = Pic(32, 48, 0)
    p.rect(2, 0, 31, 47, 3)                 # beige siding wall top edge
    p.rect(0, 4, 23, 43, 5)                 # portico slab
    p.rect(0, 4, 23, 5, 13)
    p.rect(0, 42, 23, 43, 4)
    for y in (6, 20, 34):                   # columns peeking past the slab edge
        p.rect(0, y, 3, y + 5, 13)
        p.rect(3, y, 3, y + 5, 4)
    p.rect(24, 14, 31, 33, 9)               # double doors in the side wall
    p.rect(27, 14, 28, 33, 12)
    p.rect(24, 14, 31, 14, 11)
    p.outline(1)
    return slice16(p)


def hatch():
    """Yellow hatched no-parking zone (LOT palette)."""
    p = asphalt(9, None)
    for k in range(-16, 16, 6):
        for i in range(16):
            x, y = i, i + k
            if 0 <= y < 16:
                p.set(x, y, 6)
                if y + 1 < 16:
                    p.set(x, y + 1, 6)
    return p


def bell_plate():
    """The drive-thru bell trigger: a black rubber hose strip across the lane with yellow edging (LOT palette)."""
    p = asphalt(11, None)
    p.rect(0, 6, 15, 9, 1)
    p.rect(0, 5, 15, 5, 13)
    p.rect(0, 10, 15, 10, 13)
    for x in range(1, 16, 4):
        p.rect(x, 7, x + 1, 8, 3)
    return p
