#!/usr/bin/env python3
"""ICW storefronts, second sheet: the back roads, the farms and the homes.

Each shop is drawn as a real ground-floor storefront: a fascia band with the name, plate
glass subdivided by mullions, a door with a handle, a stallriser at the base and one
recognisable detail from that kind of business (roll-up units, a chain-link yard, barred
pawnshop windows, neon VACANCY, a barn hay door and so on).

The palette is explicit: every scene declares at most 16 colours and only those colours
are painted, so no sign colour is ever lost in a quantise step.  Byte layout matches the
shipped fa_*.bin files: 16 RGB15 palette entries (u16 little-endian) then 128x64 4bpp
pixels, two per byte, low nibble = left pixel.

Run from ds/icw_source:   python3 tools/gen_town_signs_b.py
Contact sheet:            /tmp/town_signs_b_sheet.png  (and /tmp/ts_b/<name>.png)
"""
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 128, 64
BIN_BYTES = 4128                      # 32 palette + 4096 pixels
SHEET = "/tmp/town_signs_b_sheet.png"
PREVIEW_DIR = "/tmp/ts_b"

_fonts = {}


def font(size):
    if size not in _fonts:
        _fonts[size] = ImageFont.load_default(size)
    return _fonts[size]


def measure(s, size):
    return font(size).getlength(s)


# ---------------------------------------------------------------- drawing helpers
def rect(im, c, x0, y0, x1, y1):
    ImageDraw.Draw(im).rectangle([x0, y0, x1, y1], fill=c)


def line(im, c, pts, w=1):
    ImageDraw.Draw(im).line(pts, fill=c, width=w)


def poly(im, c, pts):
    ImageDraw.Draw(im).polygon(pts, fill=c)


def ell(im, c, x0, y0, x1, y1):
    ImageDraw.Draw(im).ellipse([x0, y0, x1, y1], fill=c)


def txt(im, c, s, size, y, x=None, maxw=118, bold=True):
    """Solid painted lettering: rendered to a mask, thresholded, thickened, pasted in one colour."""
    while size > 7 and measure(s, size) > maxw:
        size -= 1
    w = int(measure(s, size))
    if x is None:
        x = (W - w) // 2
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    md.text((x, y), s, font=font(size), fill=255)
    if bold:                                       # the bundled face is a light face: add a second pass
        md.text((x + 1, y), s, font=font(size), fill=255)
        if size >= 11:
            md.text((x, y + 1), s, font=font(size), fill=255)
    mask = mask.point(lambda v: 255 if v >= 100 else 0)
    im.paste(c, (0, 0), mask)
    return x, w, size


def txtc(im, c, s, size, cx, y, maxw=124):
    while size > 7 and measure(s, size) > maxw:
        size -= 1
    w = int(measure(s, size))
    return txt(im, c, s, size, y, x=cx - w // 2, maxw=maxw)


def band(im, p, main, sub, bg, fg, subc, trim=None):
    """The fascia: the shop's name on a board over the windows."""
    rect(im, bg, 0, 0, W - 1, 19)
    if trim:
        rect(im, trim, 0, 0, W - 1, 1)
        rect(im, trim, 0, 19 if sub else 18, W - 1, 19)   # a one-pixel base line leaves the small line room
    if sub:
        txt(im, fg, main, 11, 0)
        txt(im, subc, sub, 8, 9)
    else:
        txt(im, fg, main, 14, 2)


def pane(im, x0, y0, x1, y1, glass, refl, frame, cols=3, rows=1, sill=None, bars=0, barcol=None):
    """A window: frame, glass, mullions, diagonal reflections, optional bars."""
    rect(im, frame, x0, y0, x1, y1)
    rect(im, glass, x0 + 1, y0 + 1, x1 - 1, y1 - 1)
    for k in range(1, cols):
        x = x0 + (x1 - x0) * k // cols
        line(im, frame, [(x, y0 + 1), (x, y1 - 1)])
    for k in range(1, rows):
        y = y0 + (y1 - y0) * k // rows
        line(im, frame, [(x0 + 1, y), (x1 - 1, y)])
    for off in range(5, (x1 - x0) + 8, 9):
        for yy in range(y0 + 2, y1 - 1):
            xx = x0 + off - (yy - y0)
            if x0 + 2 <= xx <= x1 - 2:
                im.putpixel((xx, yy), refl)
    if bars and barcol:
        step = (x1 - x0) // (bars + 1)
        for k in range(1, bars + 1):
            line(im, barcol, [(x0 + k * step, y0 + 1), (x0 + k * step, y1 - 1)])
    if sill:
        rect(im, sill, x0 - 1, y1, x1 + 1, y1 + 1)


def door(im, x0, y0, x1, y1, face, frame, glass, handle, knob=None, glass_h=0):
    rect(im, frame, x0, y0, x1, y1)
    rect(im, face, x0 + 1, y0 + 1, x1 - 1, y1 - 1)
    if glass_h:
        rect(im, glass, x0 + 2, y0 + 2, x1 - 2, y0 + glass_h)
    rect(im, handle, x1 - 4, (y0 + y1) // 2, x1 - 3, (y0 + y1) // 2 + 3)
    if knob:
        rect(im, knob, x0 + 2, y0 + 2, x1 - 2, y0 + 3)


def plinth(im, p, c, y=60):
    rect(im, c, 0, y, W - 1, 63)


def clapboard(im, c, y0, y1, step=4):
    for y in range(y0, y1, step):
        line(im, c, [(0, y), (W - 1, y)])


def corrugate(im, c, x0, y0, x1, y1, step=3):
    for x in range(x0, x1, step):
        line(im, c, [(x, y0), (x, y1)])


def mesh(im, c, x0, y0, x1, y1, step=4):
    for x in range(x0, x1, step):
        line(im, c, [(x, y0), (x, y1)])
    for y in range(y0, y1, step):
        line(im, c, [(x0, y), (x1, y)])


def bricks(im, brick, mortar, y0=21, y1=60):
    rect(im, brick, 0, y0, W - 1, y1)
    for y in range(y0 + 4, y1, 4):
        line(im, mortar, [(0, y), (W - 1, y)])
        for x in range((y // 4) % 2 * 8, W, 16):
            im.putpixel((x, y - 2), mortar)
            im.putpixel((x, y - 1), mortar)


# ---------------------------------------------------------------- the 14 facades
def fa_apts2():
    p = dict(wall=(152, 152, 156), mortar=(124, 124, 130), lintel=(102, 102, 110), sill=(198, 198, 202),
             white=(240, 240, 242), glass=(56, 74, 96), refl=(126, 158, 184), frame=(70, 72, 80),
             door=(46, 52, 64), sign=(44, 62, 110), yellow=(228, 184, 58), dark=(32, 32, 38))
    im = Image.new("RGB", (W, H), p["wall"])
    band(im, p, "WEST END APTS", "STUDIO + 1 BED", p["sign"], p["white"], p["yellow"], trim=p["sill"])
    rect(im, p["wall"], 0, 20, W - 1, 60)
    for y in range(24, 60, 8):                       # concrete block courses
        line(im, p["mortar"], [(0, y), (W - 1, y)])
    for x in range(10, W, 16):
        line(im, p["mortar"], [(x, 20), (x, 23)])
    for x0 in (6, 34, 62, 96):                       # upper floor windows
        pane(im, x0, 25, x0 + 22, 38, p["glass"], p["refl"], p["frame"], cols=2, sill=p["sill"])
    for x0 in (6, 34, 96):                           # ground floor windows
        pane(im, x0, 45, x0 + 22, 58, p["glass"], p["refl"], p["frame"], cols=2, sill=p["sill"])
    rect(im, p["lintel"], 61, 22, 87, 60)            # entry recess
    door(im, 62, 33, 78, 60, p["door"], p["frame"], p["glass"], p["sill"], glass_h=13)
    txtc(im, p["white"], "2", 9, 84, 40)             # flat number
    rect(im, p["white"], 81, 36, 88, 43)
    txtc(im, p["dark"], "2", 8, 84, 37)
    rect(im, p["dark"], 0, 60, W - 1, 63)
    return im, p


def fa_storage():
    p = dict(orange=(232, 110, 24), orange2=(188, 82, 14), white=(246, 246, 246), grey=(178, 178, 182),
             grey2=(126, 126, 132), dark=(44, 44, 50), face=(206, 206, 210), rib=(150, 150, 156),
             yellow=(252, 214, 60))
    im = Image.new("RGB", (W, H), p["grey"])
    band(im, p, "STORAGE 1-12", "SELF STORAGE", p["orange"], p["white"], p["yellow"], trim=p["orange2"])
    rect(im, p["grey"], 0, 20, W - 1, 60)
    rect(im, p["orange2"], 0, 20, W - 1, 23)
    for i in range(6):                               # six roll-up units
        x0 = 2 + i * 21
        x1 = x0 + 19
        rect(im, p["dark"], x0, 27, x1, 60)
        rect(im, p["face"], x0 + 1, 28, x1 - 1, 59)
        for y in range(31, 59, 3):
            line(im, p["rib"], [(x0 + 1, y), (x1 - 1, y)])
        rect(im, p["white"], x0 + 4, 27, x0 + 9, 32)
        txtc(im, p["dark"], str(i + 1), 8, x0 + 7, 27)
        rect(im, p["dark"], x0 + 13, 40, x0 + 15, 43)     # handle
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_haul():
    p = dict(cream=(216, 206, 182), corr=(150, 152, 146), corr2=(116, 118, 114), fence=(176, 180, 184),
             dark=(52, 54, 58), red=(178, 58, 44), truck=(200, 198, 190), tyre=(38, 38, 42),
             glass=(78, 96, 116), yellow=(232, 190, 60), green=(70, 108, 70))
    im = Image.new("RGB", (W, H), p["cream"])
    band(im, p, "HAUL YARD", "TRUCK + TRAILER", p["cream"], p["dark"], p["red"], trim=p["corr2"])
    rect(im, p["corr"], 70, 20, W - 1, 60)                   # the shed
    corrugate(im, p["corr2"], 72, 24, W - 1, 60)
    rect(im, p["dark"], 70, 20, W - 1, 24)
    rect(im, p["dark"], 76, 28, 106, 60)                      # roll-up bay
    rect(im, p["truck"], 77, 29, 105, 59)
    for y in range(32, 59, 3):
        line(im, p["corr2"], [(77, y), (105, y)])
    door(im, 110, 32, 122, 60, p["dark"], p["corr2"], p["glass"], p["yellow"], glass_h=14)
    rect(im, p["truck"], 26, 34, 54, 48)                      # the flatbed
    rect(im, p["dark"], 26, 46, 54, 48)
    rect(im, p["yellow"], 29, 36, 51, 37)
    rect(im, p["red"], 52, 24, 70, 46)                        # the cab
    rect(im, p["glass"], 56, 27, 68, 34)
    rect(im, p["corr2"], 68, 32, 70, 44)
    rect(im, p["dark"], 4, 46, 70, 49)                        # chassis
    for x in (10, 42, 64):
        ell(im, p["tyre"], x - 5, 46, x + 5, 56)
        ell(im, p["corr2"], x - 2, 49, x + 2, 53)
    rect(im, p["corr2"], 0, 54, 70, 62)                       # the yard tarmac
    for x in range(0, 72, 8):                                 # chain-link fence in front of the yard
        for y in range(55, 62, 3):
            im.putpixel((x + (y % 6), y), p["fence"])
            im.putpixel((x + 3 + (y % 6), y), p["fence"])
    for x in (0, 24, 47, 70):
        rect(im, p["dark"], x, 53, x + 1, 61)
    line(im, p["fence"], [(0, 54), (71, 54)])
    plinth(im, p, p["dark"], 62)
    return im, p


def fa_bait():
    p = dict(green=(46, 78, 58), green2=(34, 58, 42), wood=(122, 84, 50), wood2=(92, 62, 36),
             cream=(240, 228, 198), straw=(226, 190, 112), warm=(236, 190, 100), dark=(26, 30, 26),
             red=(186, 66, 50), white=(244, 244, 238))
    im = Image.new("RGB", (W, H), p["green"])
    band(im, p, "BAIT AND TACKLE", "MINNOWS + RODS", p["green"], p["cream"], p["straw"], trim=p["wood2"])
    rect(im, p["green"], 0, 20, W - 1, 60)
    for x in range(0, W, 4):
        line(im, p["green2"], [(x, 26), (x, 60)])
    rect(im, p["wood"], 0, 21, W - 1, 26)                     # porch eave
    rect(im, p["wood2"], 0, 26, W - 1, 27)
    rect(im, p["cream"], 5, 30, 30, 42)                       # hanging fish plaque
    rect(im, p["wood2"], 5, 30, 30, 31)
    ell(im, p["red"], 9, 33, 22, 40)
    poly(im, p["red"], [(23, 36), (28, 33), (28, 40)])
    im.putpixel((11, 36), p["cream"])
    for x0 in (36, 92):
        rect(im, p["wood2"], x0 - 1, 29, x0 + 21, 49)
        rect(im, p["warm"], x0, 30, x0 + 20, 48)
        line(im, p["wood2"], [(x0, 39), (x0 + 20, 39)])
        line(im, p["wood2"], [(x0 + 7, 30), (x0 + 7, 48)])
        line(im, p["wood2"], [(x0 + 15, 30), (x0 + 15, 48)])
    door(im, 66, 28, 82, 60, p["wood"], p["wood2"], p["warm"], p["cream"], glass_h=12)
    rect(im, p["wood2"], 64, 60, 84, 62)
    for k, x in enumerate((114, 119, 124)):                   # rod rack
        line(im, p["cream"], [(x, 28), (x - 2, 58)])
        line(im, p["cream"], [(x + 1, 28), (x - 1, 58)])
        ell(im, p["wood2"], x - 3, 38 + k * 4, x + 1, 42 + k * 4)
        ell(im, p["straw"], x - 2, 39 + k * 4, x, 41 + k * 4)
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_creekhouse():
    p = dict(white=(238, 236, 228), white2=(206, 204, 194), roof=(74, 78, 84), roof2=(54, 58, 64),
             glass=(86, 110, 130), refl=(156, 182, 200), dark=(44, 46, 52), screen=(88, 104, 86),
             wood=(140, 110, 74), wood2=(108, 84, 56), green=(72, 100, 72))
    im = Image.new("RGB", (W, H), p["white"])
    band(im, p, "CREEK HOUSE", "1928", p["white"], p["green"], p["dark"], trim=p["roof2"])
    rect(im, p["roof"], 0, 20, W - 1, 24)                     # shingle edge
    for x in range(0, W, 8):
        line(im, p["roof2"], [(x, 20), (x + 4, 20)])
    rect(im, p["white"], 0, 24, W - 1, 60)
    clapboard(im, p["white2"], 28, 60, 4)
    rect(im, p["wood"], 0, 27, W - 1, 30)                     # porch beam
    for x0 in (14, 110):
        rect(im, p["wood"], x0, 30, x0 + 3, 58)
    pane(im, 3, 32, 21, 44, p["glass"], p["refl"], p["wood2"], cols=2)
    pane(im, 105, 32, 123, 44, p["glass"], p["refl"], p["wood2"], cols=2)
    rect(im, p["wood"], 0, 47, W - 1, 50)                     # railing
    for x in range(4, W, 6):
        line(im, p["white2"], [(x, 50), (x, 58)])
    rect(im, p["wood2"], 54, 30, 74, 60)
    rect(im, p["screen"], 55, 31, 73, 59)
    rect(im, p["glass"], 56, 32, 72, 42)
    for y in range(44, 59, 2):                                # fly screen
        line(im, p["dark"], [(56, y), (72, y)])
    rect(im, p["white"], 66, 46, 68, 49)                      # handle
    rect(im, p["white"], 54, 60, 74, 62)                      # the step
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_pawn():
    p = dict(yellow=(240, 206, 66), yellow2=(196, 162, 38), red=(150, 48, 42), dark=(40, 36, 34),
             brass=(216, 170, 64), brass2=(166, 120, 36), white=(240, 238, 228), glass=(70, 84, 96),
             brick=(124, 86, 72), brick2=(104, 68, 58), sill=(150, 110, 90))
    im = Image.new("RGB", (W, H), p["brick"])
    band(im, p, "PAWN AND PAWN", "WE BUY GOLD", p["yellow"], p["dark"], p["red"], trim=p["yellow2"])
    bricks(im, p["brick"], p["brick2"], 20, 60)
    for x0 in (6, 90):                                        # barred windows
        rect(im, p["dark"], x0 - 1, 29, x0 + 33, 53)
        pane(im, x0, 30, x0 + 32, 51, p["glass"], p["brass2"], p["dark"], cols=2, sill=p["sill"])
        for k in range(1, 6):
            x = x0 + k * 5
            line(im, p["dark"], [(x, 30), (x, 51)])
            line(im, p["dark"], [(x + 1, 30), (x + 1, 51)])
    door(im, 54, 30, 74, 60, p["red"], p["dark"], p["glass"], p["brass"], glass_h=12)
    line(im, p["dark"], [(64, 38), (64, 56)])                 # door bars
    # the three brass balls on their bracket
    line(im, p["dark"], [(42, 26), (50, 26)])
    line(im, p["dark"], [(50, 26), (50, 33)])
    for cx, cy, r in ((50, 36, 2), (50, 44, 3), (51, 53, 4)):
        ell(im, p["dark"], cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1)
        ell(im, p["brass"], cx - r, cy - r, cx + r, cy + r)
        ell(im, p["brass2"], cx - r, cy + r - 1, cx + r, cy + r)
        im.putpixel((cx - r + 1, cy - r + 1), p["white"])
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_motel():
    p = dict(pink=(236, 178, 190), pink2=(204, 142, 158), teal=(36, 120, 124), teal2=(24, 86, 90),
             white=(244, 244, 236), dark=(40, 40, 46), glass=(96, 120, 140), refl=(166, 194, 208),
             red=(240, 62, 50), red2=(142, 28, 28), cream=(250, 240, 220))
    im = Image.new("RGB", (W, H), p["pink"])
    band(im, p, "MOTEL OFFICE", "OPEN ALL NIGHT", p["teal"], p["white"], p["cream"], trim=p["pink"])
    rect(im, p["pink"], 0, 20, W - 1, 60)
    for y in range(24, 60, 5):
        line(im, p["pink2"], [(0, y), (W - 1, y)])
    rect(im, p["teal2"], 82, 22, 126, 36)                     # the neon VACANCY box
    rect(im, p["dark"], 83, 23, 125, 35)
    txtc(im, p["red2"], "VACANCY", 10, 104, 22)
    txtc(im, p["red"], "VACANCY", 10, 104, 21)
    pane(im, 6, 34, 44, 56, p["glass"], p["refl"], p["white"], cols=3, rows=2)
    rect(im, p["dark"], 7, 46, 43, 47)                        # the office counter
    door(im, 52, 30, 68, 60, p["glass"], p["white"], p["glass"], p["cream"], glass_h=20)
    rect(im, p["white"], 96, 40, 114, 60)                     # ice machine
    rect(im, p["teal"], 97, 41, 113, 47)
    rect(im, p["dark"], 99, 49, 111, 57)
    txtc(im, p["cream"], "ICE", 8, 105, 41)
    rect(im, p["cream"], 100, 51, 110, 52)
    rect(im, p["cream"], 100, 54, 110, 55)
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_motel2():
    p = dict(cream=(238, 226, 200), cream2=(206, 190, 160), red=(168, 48, 44), red2=(128, 32, 30),
             dark=(44, 40, 40), glass=(88, 106, 124), refl=(156, 180, 196), white=(244, 242, 234),
             teal=(60, 120, 120), ice=(214, 214, 210), yellow=(236, 200, 90))
    im = Image.new("RGB", (W, H), p["cream"])
    band(im, p, "PONYVILLE MOTEL", "ROOMS - ICE - PHONE", p["red"], p["cream"], p["yellow"], trim=p["red2"])
    rect(im, p["cream"], 0, 20, W - 1, 60)
    for y in range(23, 60, 5):
        line(im, p["cream2"], [(0, y), (W - 1, y)])
    rect(im, p["red"], 0, 20, W - 1, 22)                      # awning stripe
    for x in range(0, W, 10):
        rect(im, p["cream"], x + 4, 20, x + 9, 22)
    rect(im, p["dark"], 76, 23, 126, 31)                      # the neon vacancy board
    txtc(im, p["red2"], "VACANCY", 8, 102, 24)
    txtc(im, p["red"], "VACANCY", 8, 101, 23)
    for x0, num in ((6, "3"), (104, "4")):                    # the room doors
        door(im, x0, 32, x0 + 18, 60, p["red2"], p["dark"], p["glass"], p["white"], glass_h=10)
        rect(im, p["white"], x0 + 6, 33, x0 + 12, 38)
        txtc(im, p["dark"], num, 8, x0 + 9, 33)
    door(im, 60, 32, 76, 60, p["cream"], p["dark"], p["glass"], p["dark"], glass_h=16)
    pane(im, 34, 34, 54, 54, p["glass"], p["refl"], p["dark"], cols=2)
    pane(im, 80, 34, 94, 54, p["glass"], p["refl"], p["dark"], cols=2)
    rect(im, p["ice"], 97, 40, 101, 58)                       # the ice machine
    rect(im, p["teal"], 97, 40, 101, 44)
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_haybarn():
    p = dict(red=(150, 52, 40), red2=(118, 38, 30), white=(238, 232, 220), dark=(44, 36, 32),
             wood=(110, 76, 44), hay=(214, 180, 84), hay2=(176, 140, 56), roof=(70, 62, 56))
    im = Image.new("RGB", (W, H), p["red"])
    band(im, p, "HAY BARN", "FEED + SEED", p["red"], p["white"], p["hay"], trim=p["red2"])
    rect(im, p["red"], 0, 20, W - 1, 60)
    for x in range(0, W, 5):
        line(im, p["red2"], [(x, 22), (x, 60)])
    rect(im, p["roof"], 0, 20, W - 1, 23)                     # roof edge
    rect(im, p["white"], 44, 26, 84, 27)
    rect(im, p["white"], 34, 26, 35, 60)
    rect(im, p["white"], 94, 26, 95, 60)
    rect(im, p["white"], 34, 59, 95, 60)
    rect(im, p["red2"], 36, 28, 93, 58)                       # the big hay door
    line(im, p["white"], [(36, 28), (93, 58)], 2)
    line(im, p["white"], [(93, 28), (36, 58)], 2)
    rect(im, p["wood"], 100, 36, 116, 60)                     # side door
    rect(im, p["white"], 99, 35, 117, 36)
    for bx, by in ((2, 50), (14, 50), (8, 42)):               # hay bales
        rect(im, p["hay"], bx, by, bx + 11, by + 9)
        line(im, p["hay2"], [(bx, by + 4), (bx + 11, by + 4)])
        line(im, p["hay2"], [(bx + 5, by), (bx + 5, by + 9)])
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_silo():
    p = dict(galv=(178, 182, 186), galv2=(136, 140, 146), galv3=(206, 210, 214), grey=(120, 124, 128),
             dark=(54, 56, 62), white=(240, 240, 236), red=(156, 52, 42), wood=(120, 90, 56),
             sack=(206, 190, 150), sack2=(176, 158, 120))
    im = Image.new("RGB", (W, H), p["grey"])
    band(im, p, "SILO SHED", "GRAIN", p["grey"], p["white"], p["red"], trim=p["galv2"])
    rect(im, p["grey"], 0, 20, W - 1, 60)
    corrugate(im, p["galv2"], 48, 24, W - 1, 60)
    rect(im, p["dark"], 46, 20, W - 1, 24)
    ell(im, p["galv3"], 4, 20, 42, 38)                        # the silo dome
    rect(im, p["galv"], 4, 28, 42, 60)
    rect(im, p["galv2"], 34, 30, 42, 60)                      # its shaded side
    for x in range(6, 43, 3):
        line(im, p["galv2"], [(x, 30), (x, 60)])
    for y in range(38, 60, 10):
        line(im, p["galv3"], [(4, y), (42, y)])
    for y in range(32, 58, 5):                                # the ladder
        line(im, p["dark"], [(37, y), (41, y)])
    line(im, p["dark"], [(39, 31), (39, 59)])
    rect(im, p["dark"], 58, 30, 98, 60)                       # sliding door
    rect(im, p["galv"], 59, 31, 97, 59)
    line(im, p["dark"], [(59, 31), (97, 59)])
    line(im, p["dark"], [(97, 31), (59, 59)])
    rect(im, p["white"], 103, 48, 115, 55)                     # grain sacks
    rect(im, p["sack"], 104, 49, 114, 54)
    rect(im, p["white"], 112, 54, 124, 60)
    rect(im, p["sack"], 113, 55, 123, 59)
    line(im, p["sack2"], [(108, 49), (108, 54)])
    line(im, p["sack2"], [(118, 55), (118, 59)])
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_coop():
    p = dict(wood=(132, 98, 62), wood2=(100, 72, 44), wood3=(168, 132, 88), dark=(48, 40, 34),
             wire=(158, 158, 154), white=(244, 244, 238), red=(196, 60, 46), straw=(214, 186, 112),
             yellow=(232, 186, 60), green=(84, 108, 66))
    im = Image.new("RGB", (W, H), p["wood"])
    band(im, p, "CHICKEN COOP", "FRESH EGGS", p["wood"], p["white"], p["straw"], trim=p["wood2"])
    rect(im, p["wood"], 0, 20, W - 1, 60)
    for x in range(0, 78, 4):
        line(im, p["wood2"], [(x, 26), (x, 60)])
    poly(im, p["wood2"], [(0, 28), (39, 19), (78, 28)])
    poly(im, p["wood3"], [(6, 27), (39, 20), (72, 27)])
    rect(im, p["wood2"], 10, 33, 34, 60)                      # the pop hole door
    rect(im, p["dark"], 13, 36, 31, 52)
    rect(im, p["wood3"], 12, 56, 32, 58)
    poly(im, p["wood3"], [(12, 58), (32, 58), (28, 62), (8, 62)])   # the ramp
    rect(im, p["green"], 78, 30, 127, 60)                     # the wire run
    mesh(im, p["wire"], 78, 30, 127, 60, 5)
    line(im, p["dark"], [(78, 30), (78, 60)], 2)
    ell(im, p["white"], 96, 43, 112, 53)                      # the hen
    ell(im, p["white"], 106, 38, 116, 48)
    rect(im, p["red"], 109, 36, 113, 38)
    poly(im, p["yellow"], [(116, 42), (120, 43), (116, 44)])
    im.putpixel((112, 42), p["dark"])
    line(im, p["yellow"], [(103, 53), (103, 57)])
    line(im, p["yellow"], [(108, 53), (108, 57)])
    ell(im, p["dark"], 84, 52, 94, 57)                        # feed pan
    ell(im, p["straw"], 85, 52, 93, 55)
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_house2():
    p = dict(white=(238, 236, 228), white2=(206, 202, 192), roof=(86, 88, 94), roof2=(64, 66, 72),
             glass=(84, 104, 122), refl=(152, 178, 194), dark=(46, 46, 52), door=(110, 84, 60),
             wood=(156, 124, 84), green=(74, 102, 74))
    im = Image.new("RGB", (W, H), p["white"])
    band(im, p, "MAPLE ST HOUSES", None, p["white"], p["dark"], p["dark"], trim=p["roof2"])
    for i in range(3):                                        # three clapboard houses
        x0 = i * 43
        x1 = x0 + 42
        rect(im, p["white"], x0, 30, x1, 60)
        clapboard(im, p["white2"], 34, 60, 5)
        poly(im, p["roof"], [(x0, 32), (x0 + 21, 24), (x1, 32)])
        poly(im, p["roof2"], [(x0 + 1, 32), (x0 + 21, 27), (x1 - 1, 32)])
        rect(im, p["wood"], x0 + 2, 35, x1 - 2, 37)
        line(im, p["wood"], [(x0 + 3, 37), (x0 + 3, 57)])
        door(im, x0 + 6, 39, x0 + 18, 59, p["door"], p["dark"], p["glass"], p["white"], glass_h=8)
        pane(im, x0 + 24, 39, x0 + 36, 51, p["glass"], p["refl"], p["dark"], cols=2)
        rect(im, p["green"], x0 + 23, 52, x0 + 37, 54)
        line(im, p["dark"], [(x1, 30), (x1, 60)])
    # the house numbers go on the doors, so the name on the fascia has the board to itself
    for n, nx in ((12, 0), (14, 1), (16, 2)):
        rect(im, p["dark"], nx * 43 + 8, 42, nx * 43 + 16, 48)
        txtc(im, p["white"], str(n), 7, nx * 43 + 12, 41, maxw=9)
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_house3():
    p = dict(brick=(150, 84, 66), brick2=(124, 66, 52), white=(240, 236, 226), dark=(48, 42, 40),
             roof=(72, 66, 62), glass=(86, 104, 120), refl=(154, 178, 194), door=(72, 94, 84),
             wood=(150, 118, 80), yellow=(244, 206, 110), green=(78, 104, 78))
    im = Image.new("RGB", (W, H), p["brick"])
    band(im, p, "HOUSE 12", None, p["white"], p["dark"], p["dark"], trim=p["roof"])
    rect(im, p["roof"], 0, 20, W - 1, 23)
    bricks(im, p["brick"], p["brick2"], 23, 60)
    rect(im, p["white"], 58, 24, 72, 31)                      # the number plate
    txtc(im, p["dark"], "12", 9, 65, 24)
    for x0 in (8, 96):
        rect(im, p["green"], x0 - 4, 30, x0 - 1, 51)          # shutters
        rect(im, p["green"], x0 + 25, 30, x0 + 28, 51)
        pane(im, x0, 30, x0 + 24, 51, p["glass"], p["refl"], p["white"], cols=2, rows=2)
        rect(im, p["white"], x0 - 1, 52, x0 + 25, 53)
    door(im, 52, 32, 72, 60, p["door"], p["white"], p["glass"], p["yellow"], glass_h=14)
    rect(im, p["yellow"], 77, 33, 83, 39)                     # the porch light
    rect(im, p["wood"], 77, 39, 83, 40)
    rect(im, p["white"], 47, 60, 77, 62)                      # step
    plinth(im, p, p["dark"], 60)
    return im, p


def fa_house4():
    p = dict(pale=(206, 214, 196), pale2=(178, 186, 170), white=(240, 240, 232), dark=(48, 48, 52),
             roof=(76, 78, 82), glass=(84, 102, 120), refl=(152, 176, 190), door=(100, 74, 52),
             garage=(172, 178, 182), garage2=(142, 148, 152), yellow=(240, 206, 110))
    im = Image.new("RGB", (W, H), p["pale"])
    band(im, p, "HOUSE 9", None, p["pale"], p["dark"], p["dark"], trim=p["roof"])
    rect(im, p["roof"], 0, 20, W - 1, 23)
    rect(im, p["pale"], 0, 23, W - 1, 60)
    clapboard(im, p["pale2"], 26, 60, 4)
    door(im, 8, 34, 24, 60, p["door"], p["white"], p["glass"], p["white"], glass_h=10)
    rect(im, p["white"], 27, 36, 39, 44)                      # the number plate
    txtc(im, p["dark"], "9", 9, 33, 36)
    pane(im, 43, 34, 61, 52, p["glass"], p["refl"], p["white"], cols=2, rows=2)
    rect(im, p["white"], 42, 53, 62, 54)
    rect(im, p["white"], 65, 27, 125, 28)                     # garage frame
    rect(im, p["white"], 65, 27, 66, 60)
    rect(im, p["garage"], 67, 29, 123, 59)
    for y in range(33, 59, 4):                                # the sectional door
        line(im, p["garage2"], [(67, y), (123, y)])
    rect(im, p["white"], 78, 36, 92, 44)                      # its little window
    rect(im, p["glass"], 79, 37, 91, 43)
    rect(im, p["garage2"], 112, 44, 118, 46)
    plinth(im, p, p["dark"], 60)
    return im, p


SHOPS = [
    ("fa_apts2", fa_apts2),
    ("fa_storage", fa_storage),
    ("fa_haul", fa_haul),
    ("fa_bait", fa_bait),
    ("fa_creekhouse", fa_creekhouse),
    ("fa_pawn", fa_pawn),
    ("fa_motel", fa_motel),
    ("fa_motel2", fa_motel2),
    ("fa_haybarn", fa_haybarn),
    ("fa_silo", fa_silo),
    ("fa_coop", fa_coop),
    ("fa_house2", fa_house2),
    ("fa_house3", fa_house3),
    ("fa_house4", fa_house4),
]


# ---------------------------------------------------------------- the game format
def rgb15(c):
    return ((c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10))


def to_bin(im, pal, path):
    cols = list(pal.values())
    if len(cols) > 16:
        raise ValueError("%s: %d colours, the format allows 16" % (path, len(cols)))
    keys = [rgb15(c) for c in cols]
    if len(set(keys)) != len(keys):
        raise ValueError("%s: two palette entries share one RGB15 value" % path)
    index = dict((rgb15(c), i) for i, c in enumerate(cols))
    out = bytearray()
    for v in keys:
        out += bytes((v & 255, v >> 8))
    while len(out) < 32:                     # the palette block is always 16 RGB15 words
        out += b"\x00\x00"
    for y in range(H):
        for x in range(0, W, 2):
            i0 = index.get(rgb15(im.getpixel((x, y))))
            i1 = index.get(rgb15(im.getpixel((x + 1, y))))
            if i0 is None:
                raise ValueError("%s: colour %s at %d,%d is not in the palette" % (path, im.getpixel((x, y)), x, y))
            if i1 is None:
                raise ValueError("%s: colour %s at %d,%d is not in the palette" % (path, im.getpixel((x + 1, y)), x + 1, y))
            out.append((i0 & 15) | ((i1 & 15) << 4))
    assert len(out) == BIN_BYTES, "%s: %d bytes, expected %d" % (path, len(out), BIN_BYTES)
    open(path, "wb").write(out)
    return len(out)


def from_bin(path):
    """Decode a written file back, so the check is on the shipped bytes, not the drawing."""
    raw = open(path, "rb").read()
    assert len(raw) == BIN_BYTES, "%s is %d bytes" % (path, len(raw))
    pal = []
    for i in range(16):
        v = raw[i * 2] | (raw[i * 2 + 1] << 8)
        pal.append(((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3))
    im = Image.new("RGB", (W, H))
    px = im.load()
    for y in range(H):
        for x in range(0, W, 2):
            b = raw[32 + y * (W // 2) + x // 2]
            px[x, y] = pal[b & 15]
            px[x + 1, y] = pal[b >> 4]
    return im


def main():
    here = os.path.join(os.path.dirname(__file__), "..", "data")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    names = []
    for name, fn in SHOPS:
        im, pal = fn()
        path = os.path.join(here, name + ".bin")
        n = to_bin(im, pal, path)
        back = from_bin(path)
        back.save(os.path.join(PREVIEW_DIR, name + ".png"))
        print("%-16s %4d bytes  %2d colours  %s" % (name + ".bin", n, len(pal), path))
        names.append(name)

    # contact sheet: every shipped file decoded back, scaled 4x, labelled
    cols, cell_w, cell_h, label_h = 4, W * 4, H * 4, 22
    rows = (len(names) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * cell_w, rows * (cell_h + label_h)), (24, 24, 28))
    sd = ImageDraw.Draw(sheet)
    for i, name in enumerate(names):
        im = from_bin(os.path.join(here, name + ".bin")).resize((cell_w, cell_h), Image.NEAREST)
        cx, cy = (i % cols) * cell_w, (i // cols) * (cell_h + label_h)
        sheet.paste(im, (cx, cy + label_h))
        sd.text((cx + 6, cy + 4), name, font=font(16), fill=(255, 220, 120))
    sheet.save(SHEET)
    print("contact sheet:", SHEET)


if __name__ == "__main__":
    main()
