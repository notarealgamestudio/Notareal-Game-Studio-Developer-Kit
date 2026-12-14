#!/usr/bin/env python3
"""Lakewood's shops, part A: gym, diners, truck stop, garages, laundromats and apartments.

Every storefront is drawn from real shopfront practice: a fascia band carrying the name, big
subdivided plate-glass windows, a recessed door with a handle, a plinth at the base, and one
detail that says what the business does (weights, counter stools, a bay door, washer drums).

Format matches the shipped fa_*.bin files: a 16-entry RGB15 palette followed by 128x64 4bpp
pixels, low nibble = left pixel. Each file is 4128 bytes.

Run from ds/icw_source:  python3 tools/gen_town_signs_a.py
"""
import os
from PIL import Image, ImageDraw, ImageFont

W, H = 128, 64
FONT_CANDIDATES = ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
                   "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                   "/tmp/n64/libdragon/examples/fontgallery/assets/chunkysans.ttf"]
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
PREVIEW = "/tmp/signs_a"


def font(size):
    for path in FONT_CANDIDATES:
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            pass
    try:
        return ImageFont.load_default(size)
    except TypeError:
        return ImageFont.load_default()


def text(d, s, y, size, fill, maxw=124, x0=0):
    """Centre s inside the band starting at x0, shrinking the font until it fits maxw."""
    while size > 5:
        f = font(size)
        if d.textlength(s, font=f) <= maxw:
            break
        size -= 1
    f = font(size)
    tw = d.textlength(s, font=f)
    d.text((x0 + (maxw - tw) / 2, y), s, font=f, fill=fill)


def sign_band(d, title, sub, y0, y1, bg, fg, subfg):
    d.rectangle([0, y0, W - 1, y1], fill=bg)
    d.rectangle([0, y1, W - 1, y1 + 1], fill=subfg)
    if sub:
        text(d, title, y0 + 1, 14, fg, 122)
        text(d, sub, y0 + 13, 8, subfg, 122)
    else:
        text(d, title, y0 + 3, 15, fg, 122)


def pane(d, x0, y0, x1, y1, frame, glass, cols=2, rows=1, sheen=(236, 240, 250)):
    d.rectangle([x0, y0, x1, y1], fill=frame)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=glass)
    for c in range(1, cols):
        x = x0 + (x1 - x0) * c // cols
        d.line([x, y0 + 1, x, y1 - 1], fill=frame)
    for r in range(1, rows):
        y = y0 + (y1 - y0) * r // rows
        d.line([x0 + 1, y, x1 - 1, y], fill=frame)
    w = x1 - x0
    d.line([x0 + 2, min(y1 - 2, y0 + 2 + w // 2), x0 + 2 + w // 2, y0 + 2], fill=sheen)
    d.line([x0 + 4, y1 - 3, min(x1 - 3, x0 + 4 + w // 2), y0 + 3 + w // 4], fill=sheen)


def door(d, x0, y0, x1, y1, frame, panel, glass=None, handle=(228, 228, 208)):
    d.rectangle([x0, y0, x1, y1], fill=frame)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=panel)
    if glass:
        d.rectangle([x0 + 2, y0 + 2, x1 - 2, y0 + (y1 - y0) * 3 // 5], fill=glass)
    mx, my = x1 - 3, y0 + (y1 - y0) // 2
    d.rectangle([mx, my, mx + 1, my + 4], fill=handle)


def checker(d, y0, y1, a, b, size=4):
    d.rectangle([0, y0, W - 1, y1], fill=a)
    for row, y in enumerate(range(y0, y1, size)):
        for col, x in enumerate(range(0, W, size)):
            if (row + col) & 1:
                d.rectangle([x, y, min(x + size - 1, W - 1), min(y + size - 1, y1)], fill=b)


def brick(d, y0, y1, wall, mortar, shade, step=5):
    d.rectangle([0, y0, W - 1, y1], fill=wall)
    row = 0
    for y in range(y0, y1 + 1, step):
        d.line([0, y, W - 1, y], fill=mortar)
        off = 0 if row % 2 == 0 else step * 2
        for x in range(off, W, step * 4):
            d.line([x, y, x, min(y + step, y1)], fill=mortar)
        row += 1
    d.rectangle([0, y0, W - 1, y0 + 1], fill=shade)


def awning(d, y0, c1, c2, step=6):
    for i, x in enumerate(range(0, W, step)):
        d.rectangle([x, y0, min(x + step - 1, W - 1), y0 + 4], fill=c1 if i % 2 == 0 else c2)
        d.line([x, y0 + 5, min(x + step - 1, W - 1), y0 + 5], fill=c2 if i % 2 == 0 else c1)


# --------------------------------------------------------------------------- the shops
def gym():
    wall, trim, dark, yellow = (78, 40, 112), (28, 24, 40), (16, 14, 22), (246, 214, 48)
    glass, frame, steel = (72, 66, 104), (208, 204, 224), (176, 176, 190)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 22], fill=trim)
    text(d, "LAKEWOOD GYM", 1, 13, yellow, 122)
    text(d, "OPEN 24 HOURS", 14, 8, (255, 250, 224), 122)
    d.rectangle([0, 23, W - 1, 25], fill=yellow)
    # two window bays: a dumbbell rack and a treadmill, then the glass doors
    for x0, x1 in ((3, 55), (59, 84)):
        pane(d, x0, 27, x1, 57, frame, glass, cols=2, rows=1)
    # dumbbell rack in the left bay
    d.rectangle([7, 44, 51, 46], fill=steel)
    for i in range(4):
        x = 11 + i * 10
        d.rectangle([x, 39, x + 6, 43], fill=dark)
        d.rectangle([x - 2, 37, x, 45], fill=steel)
        d.rectangle([x + 6, 37, x + 8, 45], fill=steel)
    # a treadmill in the right bay
    d.rectangle([61, 48, 82, 53], fill=dark)
    d.rectangle([64, 36, 80, 38], fill=steel)
    d.line([78, 38, 81, 48], fill=steel)
    d.line([64, 38, 62, 48], fill=steel)
    # glass doors with a yellow 24 plate
    door(d, 88, 27, 122, 61, yellow, (36, 42, 58), glass)
    d.rectangle([90, 29, 120, 31], fill=yellow)
    d.rectangle([0, 58, W - 1, 63], fill=trim)
    d.rectangle([0, 58, W - 1, 59], fill=yellow)
    return im


def diner():
    wall, chrome, red = (198, 202, 210), (150, 154, 164), (172, 28, 34)
    cream, neon, floor = (250, 242, 222), (64, 190, 240), (60, 56, 60)
    glass, frame = (196, 216, 226), (232, 232, 236)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 22], fill=red)
    text(d, "CROSSROADS DINER", 1, 13, cream, 122)
    text(d, "OPEN ALL NIGHT", 14, 8, (250, 214, 120), 122)
    d.rectangle([0, 23, W - 1, 24], fill=neon)
    d.rectangle([0, 25, W - 1, 26], fill=chrome)
    # the long window with the counter and stools behind it
    pane(d, 2, 27, 100, 55, frame, glass, cols=4, rows=1)
    d.rectangle([4, 44, 98, 46], fill=chrome)
    for i in range(6):
        x = 8 + i * 15
        d.ellipse([x, 38, x + 7, 45], fill=red)
    d.rectangle([4, 47, 98, 51], fill=chrome)
    d.line([4, 51, 98, 51], fill=(120, 124, 134))
    d.line([2, 25, 100, 55], fill=(236, 240, 248))
    # a neon OPEN tag and the door
    d.rectangle([20, 28, 46, 34], fill=(20, 20, 26))
    text(d, "OPEN", 27, 7, neon, 26, 20)
    checker(d, 57, 63, red, cream, 4)
    door(d, 104, 27, 123, 60, chrome, (140, 30, 36), glass)
    return im


def diner2():
    wall, navy, gold = (240, 228, 198), (30, 42, 88), (238, 196, 96)
    cream, glass, frame = (252, 246, 230), (198, 218, 230), (246, 240, 226)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 22], fill=navy)
    text(d, "THE BLOCKS DINER", 1, 13, gold, 122)
    text(d, "BREAKFAST ALL DAY", 14, 8, cream, 122)
    d.rectangle([0, 23, W - 1, 24], fill=gold)
    awning(d, 25, navy, cream)
    # booth in the window, door on the right
    pane(d, 3, 28, 80, 55, frame, glass, cols=2, rows=1)
    d.rectangle([8, 38, 74, 47], fill=navy)
    d.rectangle([10, 35, 26, 47], fill=navy)
    d.rectangle([56, 35, 72, 47], fill=navy)
    d.rectangle([32, 41, 50, 43], fill=(226, 226, 226))
    door(d, 88, 28, 112, 60, frame, navy, glass)
    d.rectangle([116, 30, 124, 60], fill=navy)
    d.rectangle([117, 33, 123, 38], fill=gold)
    d.rectangle([0, 57, W - 1, 63], fill=navy)
    d.rectangle([0, 61, W - 1, 62], fill=gold)
    return im


def diner3():
    wall, cream, dark = (34, 82, 62), (238, 232, 210), (20, 46, 36)
    glass, frame = (200, 220, 216), (250, 246, 230)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 23], fill=cream)
    text(d, "WEST END DINER", 1, 13, dark, 122)
    text(d, "COFFEE", 15, 8, (150, 40, 36), 122)
    d.rectangle([0, 24, W - 1, 25], fill=dark)
    # two small cottage windows with curtains
    for x0, x1 in ((6, 44), (50, 78)):
        pane(d, x0, 27, x1, 54, frame, glass, cols=2, rows=1)
        d.rectangle([x0 + 2, 28, x0 + 8, 40], fill=(248, 240, 226))
        d.rectangle([x1 - 8, 28, x1 - 2, 40], fill=(248, 240, 226))
    # door with a coffee cup over it
    door(d, 86, 27, 110, 60, frame, dark, glass)
    d.rectangle([113, 31, 123, 41], fill=cream)
    d.rectangle([114, 33, 122, 37], fill=(120, 72, 40))
    d.line([123, 34, 125, 34], fill=cream)
    d.rectangle([0, 56, W - 1, 63], fill=dark)
    d.rectangle([0, 56, W - 1, 57], fill=cream)
    return im


def truckstop():
    wall, red, blue = (238, 238, 232), (186, 34, 36), (30, 54, 122)
    white, dark = (252, 252, 248), (34, 34, 40)
    glass, frame, chrome = (200, 214, 224), (230, 230, 232), (168, 172, 180)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    # the pylon sign that reads from the highway
    d.rectangle([2, 6, 24, 62], fill=blue)
    d.rectangle([4, 8, 22, 60], fill=red)
    text(d, "9", 16, 30, white, 20, 3)
    d.rectangle([6, 48, 20, 50], fill=white)
    d.rectangle([6, 53, 20, 55], fill=white)
    d.rectangle([25, 0, W - 1, 19], fill=red)
    text(d, "ROUTE 9", 0, 13, white, 96, 28)
    text(d, "TRUCK STOP", 11, 9, white, 96, 28)
    d.rectangle([25, 20, W - 1, 22], fill=blue)
    text(d, "DIESEL + DINER", 23, 7, blue, 100, 26)
    # truck through the window
    pane(d, 30, 32, 88, 55, frame, glass, cols=2, rows=1)
    d.rectangle([34, 40, 60, 50], fill=white)
    d.rectangle([60, 36, 84, 50], fill=chrome)
    d.rectangle([66, 38, 78, 44], fill=(120, 150, 172))
    for x in (38, 56, 70, 82):
        d.ellipse([x, 48, x + 5, 53], fill=dark)
    # door and a fuel pump
    door(d, 92, 30, 112, 60, frame, blue, glass)
    d.rectangle([116, 34, 126, 58], fill=red)
    d.rectangle([118, 36, 124, 42], fill=(220, 236, 240))
    d.rectangle([118, 46, 124, 47], fill=white)
    d.line([126, 40, 125, 52], fill=dark)
    d.rectangle([27, 56, W - 1, 63], fill=(196, 196, 196))
    d.rectangle([27, 56, W - 1, 57], fill=blue)
    return im


def garage():
    wall, yellow, band = (34, 66, 140), (246, 202, 44), (20, 34, 72)
    slat, slat2, car = (150, 154, 160), (122, 126, 134), (46, 80, 138)
    glass, dark = (150, 176, 196), (26, 26, 34)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 22], fill=yellow)
    text(d, "BODY SHOP", 1, 13, band, 122)
    text(d, "COLLISION + PAINT", 14, 8, band, 122)
    d.rectangle([0, 23, W - 1, 25], fill=band)
    # the wide bay door, with a car up on the lift inside
    d.rectangle([4, 27, 76, 62], fill=band)
    for i, y in enumerate(range(26, 62, 4)):
        d.rectangle([5, y, 75, y + 3], fill=slat if i % 2 == 0 else slat2)
    d.rectangle([8, 44, 74, 45], fill=(90, 94, 100))
    d.rectangle([18, 32, 66, 44], fill=car)
    d.rectangle([22, 28, 46, 36], fill=car)
    d.rectangle([24, 29, 34, 34], fill=glass)
    d.rectangle([36, 29, 44, 34], fill=glass)
    d.ellipse([22, 41, 32, 51], fill=dark)
    d.ellipse([52, 41, 62, 51], fill=dark)
    # shop door with a window, and a tube of the compressor hose
    door(d, 82, 28, 100, 61, (232, 232, 236), band, (170, 200, 216))
    d.rectangle([104, 28, 122, 55], fill=(196, 198, 202))
    d.rectangle([106, 30, 120, 40], fill=(120, 124, 132))
    for i in range(3):
        d.rectangle([106, 43 + i * 4, 120, 44 + i * 4], fill=(90, 94, 100))
    d.rectangle([0, 58, W - 1, 63], fill=band)
    d.rectangle([0, 58, W - 1, 59], fill=yellow)
    return im


def garage2():
    wall, mortar, shade = (128, 126, 120), (146, 144, 138), (110, 108, 104)
    band, white, slat = (42, 42, 48), (238, 238, 232), (156, 158, 162)
    dark, steel = (28, 28, 34), (176, 178, 182)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    brick(d, 0, 63, wall, mortar, shade)
    d.rectangle([0, 0, W - 1, 22], fill=band)
    text(d, "GARAGE", 1, 13, white, 122)
    text(d, "REPAIRS", 14, 8, (196, 196, 200), 122)
    d.rectangle([0, 23, W - 1, 25], fill=dark)
    # two bay doors
    for x0 in (3, 55):
        d.rectangle([x0, 27, x0 + 48, 62], fill=(70, 70, 78))
        for i, y in enumerate(range(27, 62, 4)):
            d.rectangle([x0 + 1, y, x0 + 47, y + 3], fill=slat if i % 2 == 0 else (138, 140, 146))
        d.rectangle([x0 + 1, 27, x0 + 47, 30], fill=(96, 96, 104))
    # tyre stack and a drum
    for y in (44, 50, 56):
        d.ellipse([105, y, 121, y + 7], fill=dark)
        d.ellipse([109, y + 2, 117, y + 5], fill=(96, 96, 104))
    d.rectangle([105, 26, 121, 40], fill=(150, 60, 40))
    d.rectangle([105, 31, 121, 32], fill=steel)
    d.rectangle([0, 59, W - 1, 63], fill=(92, 90, 86))
    return im


def gas():
    wall, red, cream = (240, 226, 196), (186, 36, 38), (250, 244, 226)
    blue, dark, glass = (34, 62, 128), (34, 34, 40), (186, 210, 222)
    frame, steel = (236, 232, 216), (160, 162, 168)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 22], fill=red)
    text(d, "GAS + GARAGE", 1, 13, cream, 122)
    text(d, "SELF SERVE", 14, 8, (250, 220, 160), 122)
    d.rectangle([0, 23, W - 1, 25], fill=(30, 40, 70))
    # shop window with shelves, then the door
    pane(d, 26, 26, 84, 55, frame, glass, cols=3, rows=2)
    for i in range(3):
        d.rectangle([28, 32 + i * 8, 82, 33 + i * 8], fill=(120, 120, 126))
        for k in range(6):
            d.rectangle([30 + k * 8, 27 + i * 8, 33 + k * 8, 32 + i * 8], fill=(220, 200, 120) if k % 2 else (180, 60, 60))
    door(d, 88, 26, 108, 60, frame, blue, glass)
    # the pump out front
    d.rectangle([10, 30, 24, 57], fill=red)
    d.rectangle([12, 32, 22, 42], fill=(226, 236, 240))
    d.rectangle([12, 45, 22, 46], fill=cream)
    d.rectangle([10, 57, 24, 59], fill=steel)
    d.line([24, 44, 24, 56], fill=dark)
    d.line([24, 56, 20, 56], fill=dark)
    d.rectangle([18, 55, 21, 57], fill=dark)
    d.rectangle([0, 58, W - 1, 63], fill=cream)
    d.rectangle([0, 58, W - 1, 59], fill=red)
    return im


def laundry():
    wall, white, navy = (26, 84, 148), (250, 250, 248), (20, 44, 96)
    glass, frame = (176, 202, 220), (240, 240, 240)
    drum, dial = (216, 218, 222), (60, 60, 68)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 22], fill=white)
    text(d, "WASH AND DRY", 1, 13, navy, 122)
    text(d, "LAUNDROMAT", 14, 8, (60, 96, 150), 122)
    d.rectangle([0, 23, W - 1, 25], fill=navy)
    # washer drums behind the glass
    pane(d, 3, 26, 88, 56, frame, glass, cols=1, rows=1)
    for i in range(3):
        x = 10 + i * 26
        d.rectangle([x, 28, x + 22, 52], fill=(238, 238, 240))
        d.ellipse([x + 3, 32, x + 19, 48], fill=drum)
        d.ellipse([x + 6, 35, x + 16, 45], fill=(120, 180, 214))
        d.rectangle([x + 14, 29, x + 20, 31], fill=dial)
    door(d, 94, 26, 118, 60, frame, navy, glass)
    d.rectangle([94, 26, 118, 28], fill=white)
    d.rectangle([0, 57, W - 1, 63], fill=navy)
    d.rectangle([0, 57, W - 1, 58], fill=white)
    return im


def laundry2():
    wall, white, teal = (0, 118, 118), (250, 252, 250), (0, 74, 78)
    glass, frame = (170, 214, 214), (246, 248, 246)
    drum, hot = (236, 236, 230), (238, 168, 78)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.rectangle([0, 0, W - 1, 22], fill=white)
    text(d, "WEST END LAUNDRY", 1, 13, teal, 122)
    text(d, "COIN OP", 14, 8, (150, 80, 40), 122)
    d.rectangle([0, 23, W - 1, 25], fill=teal)
    # dryers: two rows of round doors
    pane(d, 3, 27, 86, 57, frame, glass, cols=1, rows=1)
    for r in range(2):
        for c in range(3):
            x = 8 + c * 26
            y = 27 + r * 16
            d.rectangle([x, y, x + 21, y + 14], fill=drum)
            d.ellipse([x + 3, y + 2, x + 17, y + 13], fill=hot)
            d.ellipse([x + 6, y + 4, x + 14, y + 11], fill=(250, 214, 150))
    door(d, 92, 26, 116, 60, frame, teal, glass)
    d.rectangle([120, 28, 126, 40], fill=white)
    d.rectangle([121, 30, 125, 32], fill=teal)
    d.rectangle([0, 58, W - 1, 63], fill=teal)
    d.rectangle([0, 58, W - 1, 59], fill=white)
    return im


def lofts():
    wall, mortar, shade = (150, 72, 56), (170, 92, 74), (128, 58, 44)
    band, cream = (30, 48, 40), (240, 226, 196)
    frame, glass, lit = (56, 44, 40), (86, 118, 138), (248, 218, 130)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    brick(d, 0, 63, wall, mortar, shade)
    d.rectangle([0, 0, W - 1, 22], fill=band)
    text(d, "LAKEWOOD LOFTS", 1, 13, cream, 122)
    text(d, "APARTMENTS", 14, 8, (206, 190, 150), 122)
    d.rectangle([0, 23, W - 1, 25], fill=(20, 34, 28))
    # a grid of flat windows, some of them lit
    for r in range(3):
        for c in range(5):
            x = 4 + c * 18
            y = 27 + r * 11
            d.rectangle([x, y, x + 12, y + 8], fill=frame)
            on = (r * 5 + c) % 3 == 0
            d.rectangle([x + 1, y + 1, x + 11, y + 7], fill=lit if on else glass)
            d.line([x + 6, y + 1, x + 6, y + 7], fill=frame)
    # fire escape between the windows and the entrance
    d.line([92, 22, 92, 60], fill=(52, 52, 56))
    d.line([101, 22, 101, 60], fill=(52, 52, 56))
    for y in (30, 42, 54):
        d.line([92, y, 101, y], fill=(52, 52, 56))
        d.line([92, y, 98, y + 6], fill=(52, 52, 56))
    # entrance with a small awning
    d.rectangle([104, 26, 122, 29], fill=(60, 92, 72))
    door(d, 106, 30, 120, 61, (70, 52, 42), (44, 56, 48), (110, 140, 154))
    d.rectangle([0, 57, W - 1, 63], fill=(96, 90, 84))
    return im


def apts():
    wall, mortar, shade = (196, 158, 108), (210, 176, 130), (170, 134, 88)
    band, cream = (74, 48, 32), (246, 234, 208)
    frame, glass, lit = (70, 58, 48), (92, 120, 140), (246, 218, 140)
    rail = (86, 74, 62)
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    brick(d, 0, 63, wall, mortar, shade)
    d.rectangle([0, 0, W - 1, 22], fill=band)
    text(d, "BLOCK 7 APARTMENTS", 1, 12, cream, 122)
    text(d, "NOW RENTING", 14, 8, (238, 196, 120), 122)
    d.rectangle([0, 23, W - 1, 25], fill=band)
    # two floors of balconies
    for r in range(2):
        y = 26 + r * 12
        for c in range(3):
            x = 4 + c * 40
            d.rectangle([x, y, x + 30, y + 11], fill=frame)
            d.rectangle([x + 2, y + 2, x + 28, y + 9], fill=lit if (r + c) % 3 == 1 else glass)
            d.line([x + 15, y + 2, x + 15, y + 9], fill=frame)
            d.rectangle([x - 1, y + 11, x + 31, y + 12], fill=rail)
            for k in range(6):
                d.line([x - 1 + k * 6, y + 11, x - 1 + k * 6, y + 14], fill=rail)
    # the rented office door with a light above it
    door(d, 56, 50, 72, 62, (240, 220, 160), (58, 62, 58), glass)
    d.rectangle([60, 46, 68, 49], fill=(250, 236, 170))
    d.rectangle([0, 59, W - 1, 63], fill=(120, 100, 80))
    return im


SHOPS = [
    ("fa_gym", gym),
    ("fa_diner", diner),
    ("fa_diner2", diner2),
    ("fa_diner3", diner3),
    ("fa_truckstop", truckstop),
    ("fa_garage", garage),
    ("fa_garage2", garage2),
    ("fa_gas", gas),
    ("fa_laundry", laundry),
    ("fa_laundry2", laundry2),
    ("fa_lofts", lofts),
    ("fa_apts", apts),
]


def rgb15(c):
    return (c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10)


def write_bin(im, path):
    """Ship the image as the game's format: RGB15 palette, then 4bpp pixels."""
    px = [[rgb15(im.getpixel((x, y))) for x in range(W)] for y in range(H)]
    order = []
    for y in range(H):
        for x in range(W):
            if px[y][x] not in order:
                order.append(px[y][x])
    if len(order) > 16:
        # keep the sixteen most-used colours and snap the rest to the nearest
        count = {}
        for y in range(H):
            for x in range(W):
                count[px[y][x]] = count.get(px[y][x], 0) + 1
        order = [c for c, _ in sorted(count.items(), key=lambda kv: -kv[1])[:16]]
        def near(v):
            r, g, b = v & 31, (v >> 5) & 31, (v >> 10) & 31
            best, bd = order[0], 1 << 30
            for c in order:
                dr, dg, db = r - (c & 31), g - ((c >> 5) & 31), b - ((c >> 10) & 31)
                d = dr * dr + dg * dg + db * db
                if d < bd:
                    best, bd = c, d
            return best
        px = [[near(px[y][x]) for x in range(W)] for y in range(H)]
        print("WARN", os.path.basename(path), "more than 16 colours, snapped")
    pal = order + [0] * (16 - len(order))
    out = bytearray()
    for v in pal:
        out += bytes((v & 255, v >> 8))
    for y in range(H):
        for x in range(0, W, 2):
            out.append((order.index(px[y][x]) & 15) | ((order.index(px[y][x + 1]) & 15) << 4))
    open(path, "wb").write(out)
    return len(out)


def preview(im, name, label):
    """Decode path back from the written file so the PNG shows what the console will show."""
    path = os.path.join(HERE, name + ".bin")
    raw = open(path, "rb").read()
    pal = [raw[i] | (raw[i + 1] << 8) for i in range(0, 32, 2)]
    out = Image.new("RGB", (W, H))
    for y in range(H):
        for x in range(W):
            b = raw[32 + y * 64 + x // 2]
            v = pal[(b >> 4) if x & 1 else (b & 15)]
            out.putpixel((x, y), ((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3))
    out = out.resize((W * 4, H * 4), Image.NEAREST)
    out.save(os.path.join(PREVIEW, name + ".png"))
    return out, label


def main():
    os.makedirs(PREVIEW, exist_ok=True)
    tiles = []
    for name, fn in SHOPS:
        im = fn()
        path = os.path.join(HERE, name + ".bin")
        size = write_bin(im, path)
        print("%s %d bytes" % (name, size))
        tiles.append(preview(im, name, name))
    # a labelled contact sheet, four across, so every sign can be read at once
    cell_w, cell_h = W * 4, H * 4 + 22
    sheet = Image.new("RGB", (cell_w * 3, cell_h * 4), (18, 18, 22))
    d = ImageDraw.Draw(sheet)
    for i, (img, label) in enumerate(tiles):
        cx, cy = (i % 3) * cell_w, (i // 3) * cell_h
        sheet.paste(img, (cx, cy + 22))
        d.text((cx + 8, cy + 4), label, font=font(16), fill=(255, 255, 255))
    sheet.save(os.path.join(PREVIEW, "contact.png"))
    print("previews in", PREVIEW)


if __name__ == "__main__":
    main()
