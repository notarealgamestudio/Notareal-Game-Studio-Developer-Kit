#!/usr/bin/env python3
"""Memphis Sigil: North Memphis - the street's storefronts, drawn for the night.

New facades in the same format as the shipped fa_*.bin files: a 16-entry RGB15 palette
followed by 128x64 4bpp pixels, low nibble = left pixel. Each file is 4128 bytes.

Mood: Memphis street after dark. Charcoal and black walls, dark purple fascia, muted gold lettering,
dirty silver frames, red for the one light that is still on. Every sign uses 16 colours or fewer
so the palette never snaps.

Run from ds/engine/northmemphis:  python3 tools/gen_north_signs.py
Preview PNGs: /tmp/north_signs/
"""
import os
from PIL import Image, ImageDraw, ImageFont

W, H = 128, 64
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
PREVIEW = "/tmp/north_signs"

FONT_CANDIDATES = ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
                   "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"]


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


def sign_band(d, title, sub, y0, y1, bg, fg, subfg, rule):
    d.rectangle([0, y0, W - 1, y1], fill=bg)
    d.rectangle([0, y1, W - 1, y1 + 1], fill=rule)
    if sub:
        text(d, title, y0 + 1, 14, fg, 118, 5)
        text(d, sub, y0 + 13, 7, subfg, 118, 5)
    else:
        text(d, title, y0 + 3, 15, fg, 118, 5)


def pane(d, x0, y0, x1, y1, frame, glass, cols=2, rows=1, sheen=None):
    d.rectangle([x0, y0, x1, y1], fill=frame)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=glass)
    for c in range(1, cols):
        x = x0 + (x1 - x0) * c // cols
        d.line([x, y0 + 1, x, y1 - 1], fill=frame)
    for r in range(1, rows):
        y = y0 + (y1 - y0) * r // rows
        d.line([x0 + 1, y, x1 - 1, y], fill=frame)
    if sheen:
        w = x1 - x0
        d.line([x0 + 2, min(y1 - 2, y0 + 2 + w // 3), x0 + 2 + w // 3, y0 + 2], fill=sheen)


def bars(d, x0, y0, x1, y1, col, step=6):
    """Iron bars over a shop window - the pawn shop / liquor store look."""
    for x in range(x0 + 2, x1, step):
        d.line([x, y0 + 1, x, y1 - 1], fill=col)


def boards(d, x0, y0, x1, y1, wood, nail):
    """Nailed boards across a broken window."""
    d.rectangle([x0, y0, x1, y1], fill=wood)
    for i, y in enumerate(range(y0 + 2, y1 - 1, 5)):
        d.line([x0, y, x1, y + (1 if i % 2 else -1)], fill=nail)
        d.point((x0 + 3, y), fill=nail)
        d.point((x1 - 3, y), fill=nail)


def door(d, x0, y0, x1, y1, frame, panel, glass=None, handle=(190, 176, 120)):
    d.rectangle([x0, y0, x1, y1], fill=frame)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=panel)
    if glass:
        d.rectangle([x0 + 2, y0 + 2, x1 - 2, y0 + (y1 - y0) * 3 // 5], fill=glass)
    mx, my = x1 - 3, y0 + (y1 - y0) // 2
    d.rectangle([mx, my, mx + 1, my + 4], fill=handle)


def wall(d, base, seam, rows=(5, 11, 17, 23, 29, 35, 41, 47, 53, 59)):
    """Grime and a faint brick course on a flat wall."""
    d.rectangle([0, 0, W - 1, H - 1], fill=base)
    for y in rows:
        d.line([0, y, W - 1, y], fill=seam)


# --------------------------------------------------------------------------- the seven places
def sigil():
    # dark record shop: purple fascia, gold lettering, a small sigil (ring + cross) on the glass
    pal = {"wall": (18, 14, 26), "seam": (26, 20, 38), "band": (34, 22, 54), "gold": (214, 172, 72),
           "bone": (196, 190, 178), "frame": (84, 78, 96), "glass": (10, 8, 16), "sheen": (66, 58, 92),
           "glow": (128, 40, 40), "door": (28, 18, 40), "crate": (52, 36, 30), "crate2": (84, 60, 38),
           "rule": (128, 96, 40), "silver": (150, 150, 160)}
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    wall(d, pal["wall"], pal["seam"], rows=(23, 31, 39, 47, 55))
    sign_band(d, "SIGIL RECORDS", "TAPES - VINYL - BONES", 0, 21, pal["band"], pal["gold"], pal["bone"], pal["rule"])
    # left window: record crates and a hanging sigil
    pane(d, 3, 27, 78, 55, pal["frame"], pal["glass"], cols=2, rows=1, sheen=pal["sheen"])
    for i in range(4):
        x = 7 + i * 17
        d.rectangle([x, 42, x + 13, 53], fill=pal["crate"])
        d.rectangle([x, 42, x + 13, 43], fill=pal["crate2"])
        for k in range(1, 4):
            d.line([x + 2, 44 + k * 2, x + 11, 44 + k * 2], fill=(110, 96, 80) if k % 2 else pal["crate2"])
    # the sigil: a gold ring with a bar through it, over the door
    cx, cy, r = 66, 36, 8
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=pal["gold"], width=1)
    d.line([cx, cy - r, cx, cy + r], fill=pal["gold"])
    d.line([cx - r + 2, cy, cx + r - 2, cy], fill=pal["gold"])
    d.point((cx - 2, cy - 2), fill=pal["glow"])
    d.point((cx + 2, cy + 2), fill=pal["glow"])
    # door with a small red OPEN sign, still buzzing
    door(d, 92, 27, 120, 59, pal["frame"], pal["door"], pal["glass"], handle=pal["silver"])
    d.rectangle([96, 29, 116, 35], fill=(30, 8, 10))
    text(d, "OPEN", 31, 7, pal["glow"], 20, 96)
    d.rectangle([0, 58, W - 1, 63], fill=pal["band"])
    d.rectangle([0, 58, W - 1, 59], fill=pal["rule"])
    # a stack of flyers taped to the wall by the door
    d.rectangle([82, 40, 88, 52], fill=pal["bone"])
    d.line([83, 43, 87, 43], fill=pal["seam"])
    d.line([83, 46, 87, 46], fill=pal["seam"])
    return im, pal


def crypt():
    # the recording studio in a basement: black brick, one red light, no window at all
    pal = {"wall": (12, 11, 16), "seam": (22, 20, 28), "band": (16, 12, 20), "gold": (188, 160, 86),
           "bone": (150, 140, 126), "red": (214, 36, 36), "red2": (112, 20, 22), "frame": (62, 60, 72),
           "door": (8, 8, 12), "metal": (128, 128, 138), "glass": (20, 18, 28), "sheen": (52, 50, 68),
           "candle": (222, 190, 110), "rule": (110, 24, 24), "leg": (160, 40, 40), "deep": (4, 4, 8)}
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    wall(d, pal["wall"], pal["seam"], rows=(6, 12, 18, 24, 30, 36, 42, 48, 54, 60))
    sign_band(d, "CRYPT STUDIO", "RECORDING DOWNSTAIRS", 0, 21, pal["band"], pal["gold"], pal["bone"], pal["rule"])
    # narrow frosted window on the left with light leaking through the bottom edge
    pane(d, 6, 28, 40, 50, pal["frame"], pal["glass"], cols=1, rows=2, sheen=pal["sheen"])
    d.rectangle([8, 47, 38, 49], fill=pal["red2"])
    d.line([10, 48, 36, 48], fill=pal["red"])
    # the red RECORDING lamp box above the door
    d.rectangle([86, 27, 122, 35], fill=pal["deep"])
    d.rectangle([86, 27, 122, 28], fill=pal["frame"])
    text(d, "RECORDING", 29, 7, pal["red"], 34, 87)
    d.point((89, 32), fill=pal["red"])
    d.point((119, 32), fill=pal["red"])
    # black steel door with a little step and a dim bulb
    door(d, 88, 37, 118, 60, pal["frame"], pal["door"], pal["glass"], handle=pal["metal"])
    d.rectangle([86, 61, 122, 63], fill=pal["frame"])
    d.rectangle([103, 24, 111, 26], fill=pal["candle"])
    d.line([107, 26, 107, 27], fill=pal["metal"])
    # a stencilled sigil and a hand-written 2am sign on the right wall
    d.rectangle([120, 40, 127, 52], fill=pal["bone"])
    d.line([121, 43, 126, 43], fill=pal["wall"])
    d.line([121, 46, 126, 46], fill=pal["wall"])
    d.rectangle([0, 59, W - 1, 63], fill=pal["deep"])
    d.rectangle([0, 59, 44, 60], fill=pal["red2"])
    # a small candle in the window
    d.rectangle([14, 42, 15, 45], fill=pal["candle"])
    d.point((14, 41), fill=pal["red"])
    return im, pal


def liquor():
    # corner liquor store: yellow-gold fascia, bars on the glass, neon sign, green beer poster
    pal = {"wall": (38, 30, 24), "seam": (26, 20, 16), "band": (56, 16, 16), "gold": (240, 204, 64),
           "white": (232, 224, 196), "frame": (112, 104, 92), "glass": (14, 12, 16), "sheen": (78, 72, 70),
           "neon": (64, 224, 180), "red": (222, 48, 40), "bar": (30, 28, 34), "door": (40, 26, 22),
           "crate": (72, 52, 32), "blue": (60, 96, 176), "rule": (200, 30, 30)}
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    wall(d, pal["wall"], pal["seam"], rows=(23, 31, 39, 47, 55))
    sign_band(d, "LIQUOR", "COLD BEER - LOTTO", 0, 21, pal["band"], pal["gold"], pal["white"], pal["rule"])
    pane(d, 3, 26, 80, 54, pal["frame"], pal["glass"], cols=2, rows=1, sheen=pal["sheen"])
    bars(d, 3, 26, 80, 54, pal["bar"], step=7)
    # poster behind the glass and a stack of cases
    d.rectangle([9, 32, 26, 48], fill=pal["blue"])
    d.rectangle([12, 35, 23, 42], fill=pal["white"])
    d.line([13, 40, 22, 40], fill=pal["red"])
    for i in range(3):
        d.rectangle([46 + i * 10, 42, 54 + i * 10, 51], fill=pal["crate"])
        d.rectangle([46 + i * 10, 42, 54 + i * 10, 43], fill=pal["gold"])
    # neon OPEN in red and a green arrow
    d.rectangle([34, 28, 62, 35], fill=(8, 8, 10))
    text(d, "OPEN", 30, 8, pal["neon"], 26, 35)
    d.line([88, 27, 124, 27], fill=pal["neon"])
    # door
    door(d, 86, 28, 120, 59, pal["frame"], pal["door"], pal["glass"], handle=pal["gold"])
    d.rectangle([90, 30, 116, 34], fill=pal["gold"])
    text(d, "LOTTO", 31, 7, pal["band"], 26, 90)
    d.rectangle([0, 58, W - 1, 63], fill=pal["seam"])
    d.rectangle([0, 58, W - 1, 59], fill=pal["gold"])
    return im, pal


def tapes():
    # cramped tape stall: black wall, gold fascia, cassette cases in the window, red price tags
    pal = {"wall": (20, 18, 20), "seam": (34, 30, 32), "band": (28, 24, 16), "gold": (226, 190, 96),
           "cream": (214, 200, 170), "frame": (96, 88, 74), "glass": (12, 10, 12), "sheen": (74, 66, 58),
           "case": (58, 44, 34), "case2": (128, 96, 48), "reel": (160, 150, 136), "red": (210, 44, 40),
           "door": (26, 22, 18), "purple": (76, 44, 108), "silver": (176, 170, 158), "rule": (150, 116, 48)}
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    wall(d, pal["wall"], pal["seam"], rows=(23, 31, 39, 47, 55))
    sign_band(d, "TAPE ROOM", "MIXTAPES AND DUBS", 0, 21, pal["band"], pal["gold"], pal["cream"], pal["rule"])
    # long window with rows of cassette cases on a shelf
    pane(d, 3, 26, 100, 55, pal["frame"], pal["glass"], cols=3, rows=1, sheen=pal["sheen"])
    d.line([5, 40, 98, 40], fill=pal["case2"])
    d.line([5, 52, 98, 52], fill=pal["case2"])
    for row, y in enumerate((30, 42)):
        for i in range(8):
            x = 7 + i * 12
            d.rectangle([x, y, x + 9, y + 8], fill=pal["case"])
            d.rectangle([x + 1, y + 1, x + 8, y + 2], fill=pal["cream"] if (i + row) % 2 else pal["purple"])
            d.rectangle([x + 2, y + 4, x + 7, y + 6], fill=pal["glass"])
            d.point((x + 3, y + 5), fill=pal["reel"])
            d.point((x + 6, y + 5), fill=pal["reel"])
    # a hand-lettered MIXTAPES card with a red price tag
    d.rectangle([78, 29, 98, 36], fill=pal["cream"])
    d.line([80, 32, 96, 32], fill=pal["wall"])
    d.line([80, 34, 96, 34], fill=pal["wall"])
    d.rectangle([88, 35, 98, 39], fill=pal["red"])
    # door
    door(d, 104, 27, 124, 59, pal["frame"], pal["door"], pal["glass"], handle=pal["silver"])
    d.rectangle([107, 29, 121, 34], fill=pal["gold"])
    text(d, "DUBS", 30, 7, pal["band"], 12, 107)
    d.rectangle([0, 58, W - 1, 63], fill=pal["band"])
    d.rectangle([0, 58, W - 1, 59], fill=pal["rule"])
    return im, pal


def barber():
    # barber shop at night: bare bulb, barber pole, dark glass with one empty chair
    pal = {"wall": (26, 26, 32), "seam": (38, 38, 46), "band": (18, 22, 42), "white": (228, 224, 210),
           "gold": (206, 170, 78), "frame": (120, 112, 104), "glass": (10, 12, 18), "sheen": (68, 70, 84),
           "red": (196, 34, 36), "blue": (48, 74, 176), "white2": (240, 238, 228), "chair": (34, 28, 30),
           "chrome": (180, 180, 190), "door": (20, 22, 30), "bulb": (250, 226, 130), "rule": (150, 120, 50)}
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    wall(d, pal["wall"], pal["seam"], rows=(23, 31, 39, 47, 55))
    sign_band(d, "NORTH CUTS", "BARBER", 0, 21, pal["band"], pal["gold"], pal["white"], pal["rule"])
    # barber pole, red/white/blue stripes
    d.rectangle([6, 26, 13, 58], fill=pal["white2"])
    for i in range(0, 32, 4):
        col = pal["red"] if (i // 4) % 3 == 0 else (pal["blue"] if (i // 4) % 3 == 1 else pal["white2"])
        d.line([7, 28 + i, 12, 25 + i], fill=col)
    d.rectangle([5, 25, 14, 27], fill=pal["chrome"])
    d.rectangle([5, 58, 14, 59], fill=pal["chrome"])
    # one big window with the chair and a mirror
    pane(d, 18, 27, 88, 55, pal["frame"], pal["glass"], cols=2, rows=1, sheen=pal["sheen"])
    d.rectangle([26, 34, 34, 50], fill=pal["chair"])
    d.rectangle([26, 34, 30, 38], fill=pal["chair"])
    d.rectangle([24, 39, 32, 40], fill=pal["chrome"])
    d.rectangle([25, 50, 29, 54], fill=pal["chrome"])
    d.rectangle([58, 31, 80, 49], fill=(36, 44, 62))
    d.line([60, 33, 78, 33], fill=pal["chrome"])
    d.line([62, 36, 62, 46], fill=pal["sheen"])
    # the bare bulb over the door
    d.rectangle([112, 25, 120, 27], fill=pal["chrome"])
    d.line([116, 27, 116, 28], fill=pal["chrome"])
    d.ellipse([112, 28, 120, 34], fill=pal["bulb"])
    door(d, 96, 27, 124, 59, pal["frame"], pal["door"], pal["glass"], handle=pal["gold"])
    d.rectangle([0, 58, W - 1, 63], fill=pal["band"])
    d.rectangle([0, 58, W - 1, 59], fill=pal["rule"])
    return im, pal


def bbq():
    # smokehouse: red brick stained by smoke, gold fascia, warm dim window, smoke drifting off the roof
    pal = {"brick": (66, 32, 26), "mortar": (30, 16, 14), "band": (30, 18, 12), "gold": (232, 178, 80),
           "cream": (226, 204, 164), "frame": (124, 92, 64), "glass": (38, 22, 12), "glow": (200, 120, 40),
           "smoke": (70, 66, 70), "smoke2": (104, 100, 104), "ember": (224, 64, 32), "door": (34, 20, 14),
           "table": (72, 46, 30), "neon": (240, 80, 44), "rule": (190, 60, 36)}
    im = Image.new("RGB", (W, H), pal["brick"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    # brick courses
    for y in range(0, H, 5):
        d.line([0, y, W - 1, y], fill=pal["mortar"])
        off = 5 if (y // 5) % 2 else 0
        for x in range(off, W, 10):
            d.line([x, y, x, y + 5], fill=pal["mortar"])
    # smoke off the top edge
    for i, (x, y, w) in enumerate(((10, 2, 14), (20, 5, 12), (96, 2, 16), (110, 6, 12))):
        d.ellipse([x, y, x + w, y + 6], fill=pal["smoke2"] if i % 2 else pal["smoke"])
    sign_band(d, "SMOKEHOUSE", "RIBS - HOT LINKS", 0, 21, pal["band"], pal["gold"], pal["cream"], pal["rule"])
    # warm window with a counter and hanging links
    pane(d, 4, 27, 76, 55, pal["frame"], pal["glass"], cols=2, rows=1, sheen=pal["glow"])
    d.rectangle([6, 47, 74, 49], fill=pal["table"])
    d.line([8, 28, 8, 30], fill=pal["ember"])
    for i in range(3):
        x = 12 + i * 20
        d.line([x, 28, x, 31], fill=pal["table"])
        d.rectangle([x, 31, x + 2, 37], fill=(170, 60, 40) if i != 1 else pal["ember"])
    d.rectangle([56, 40, 72, 46], fill=pal["ember"])
    # neon sign in the right window bay and the door
    d.rectangle([80, 29, 92, 48], fill=(14, 8, 8))
    text(d, "Q", 32, 10, pal["neon"], 12, 80)
    d.point((86, 44), fill=pal["gold"])
    door(d, 96, 27, 124, 59, pal["frame"], pal["door"], pal["glass"], handle=pal["gold"])
    d.rectangle([0, 58, W - 1, 63], fill=pal["band"])
    d.rectangle([0, 58, W - 1, 59], fill=pal["rule"])
    return im, pal


def church():
    # old wooden church: dark timber, pale gold lettering, stained glass with candles, a cross
    pal = {"wall": (30, 22, 18), "seam": (48, 36, 28), "band": (16, 12, 14), "gold": (218, 186, 102),
           "cream": (206, 194, 168), "frame": (92, 70, 48), "glass": (20, 26, 52), "sheen": (74, 82, 128),
           "red": (160, 30, 34), "blue": (56, 88, 160), "amber": (224, 168, 60), "purple": (90, 50, 120),
           "candle": (244, 226, 160), "door": (52, 34, 22), "dark": (12, 9, 10), "rule": (160, 130, 62)}
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    # vertical timber boards
    for x in range(0, W, 9):
        d.line([x, 0, x, H - 1], fill=pal["seam"])
    sign_band(d, "MT ZION CHURCH", "COME AS YOU ARE", 0, 21, pal["band"], pal["gold"], pal["cream"], pal["rule"])
    # tall stained-glass windows either side of the door
    for x0, x1 in ((6, 30), (98, 122)):
        d.rectangle([x0, 26, x1, 55], fill=pal["frame"])
        d.rectangle([x0 + 2, 28, x1 - 2, 53], fill=pal["glass"])
        d.rectangle([x0 + 2, 28, (x0 + x1) // 2, 40], fill=pal["blue"])
        d.rectangle([(x0 + x1) // 2, 28, x1 - 2, 40], fill=pal["red"])
        d.rectangle([(x0 + x1) // 2 - 3, 40, (x0 + x1) // 2 + 3, 53], fill=pal["amber"])
        d.rectangle([x0 + 2, 46, x0 + 8, 53], fill=pal["purple"])
        d.rectangle([x1 - 8, 46, x1 - 2, 53], fill=pal["purple"])
        d.line([(x0 + x1) // 2, 27, (x0 + x1) // 2, 54], fill=pal["frame"])
    # double wooden door with a gold cross above it and two candles
    d.rectangle([42, 26, 86, 60], fill=pal["frame"])
    d.rectangle([45, 29, 63, 59], fill=pal["door"])
    d.rectangle([65, 29, 83, 59], fill=pal["door"])
    d.line([64, 29, 64, 59], fill=pal["frame"])
    d.line([54, 38, 54, 52], fill=pal["dark"])
    d.line([50, 43, 58, 43], fill=pal["dark"])
    d.line([74, 38, 74, 52], fill=pal["dark"])
    d.line([70, 43, 78, 43], fill=pal["dark"])
    d.point((60, 44), fill=pal["gold"])
    d.point((68, 44), fill=pal["gold"])
    # cross over the door
    d.rectangle([62, 23, 66, 29], fill=pal["gold"])
    d.rectangle([59, 24, 69, 26], fill=pal["gold"])
    # candles in the windows
    d.rectangle([14, 46, 15, 50], fill=pal["candle"])
    d.point((14, 45), fill=pal["amber"])
    d.rectangle([112, 46, 113, 50], fill=pal["candle"])
    d.point((112, 45), fill=pal["amber"])
    d.rectangle([0, 60, W - 1, 63], fill=pal["dark"])
    d.rectangle([0, 60, W - 1, 61], fill=pal["frame"])
    return im, pal


def tapelab():
    # the always-open tape lab: black wall, gold fascia, a lit control-room window with a reel deck,
    # a red neon OPEN sign and warm light under the door - the one music door that never closes
    pal = {"wall": (14, 13, 17), "seam": (26, 24, 30), "band": (26, 20, 10), "gold": (236, 198, 104),
           "cream": (220, 208, 182), "frame": (104, 94, 78), "glass": (26, 22, 14), "sheen": (76, 68, 56),
           "glow": (244, 206, 116), "red": (224, 40, 38), "red2": (120, 22, 24), "door": (14, 12, 16),
           "silver": (186, 180, 168), "reel": (150, 140, 128), "case": (58, 44, 34), "rule": (156, 120, 50)}
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    wall(d, pal["wall"], pal["seam"], rows=(22, 30, 38, 46, 54))
    sign_band(d, "TAPE LAB", "MAKE A TAPE - OPEN ALL NIGHT", 0, 21, pal["band"], pal["gold"], pal["cream"], pal["rule"])
    # the lit control room window: a tape deck with two big reels and a red REC lamp
    pane(d, 4, 26, 66, 56, pal["frame"], pal["glass"], cols=1, rows=1, sheen=pal["sheen"])
    d.rectangle([9, 42, 61, 54], fill=pal["case"])
    d.rectangle([9, 42, 61, 43], fill=pal["gold"])
    for cx in (22, 48):
        d.ellipse([cx - 9, 49 - 9, cx + 9, 49 + 9], fill=pal["reel"])
        d.ellipse([cx - 4, 49 - 4, cx + 4, 49 + 4], fill=pal["glass"])
        d.point((cx, 49), fill=pal["reel"])
    d.rectangle([31, 45, 39, 47], fill=pal["gold"])
    d.point((12, 45), fill=pal["red"])
    # the neon OPEN sign in the glass
    d.rectangle([41, 27, 65, 37], fill=pal["door"])
    text(d, "OPEN", 28, 10, pal["glow"], 22, 42)
    # the door, with warm light spilling under it
    door(d, 82, 28, 112, 60, pal["frame"], pal["door"], pal["glass"], handle=pal["silver"])
    d.rectangle([85, 30, 109, 42], fill=pal["glass"])
    d.line([86, 36, 108, 36], fill=pal["frame"])
    d.rectangle([86, 61, 108, 63], fill=pal["glow"])
    d.rectangle([116, 28, 125, 37], fill=pal["red2"])
    d.rectangle([117, 29, 124, 36], fill=pal["red"])
    d.rectangle([0, 58, W - 1, 63], fill=pal["band"])
    d.rectangle([0, 58, W - 1, 59], fill=pal["rule"])
    return im, pal


# --------------------------------------------------------------------------- the new venues and markets
# Bright, centred-door facades so every club, gambling room and market on the block can be found from the road.
def venue(title, sub, pal, motif):
    im = Image.new("RGB", (W, H), pal["wall"])
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    wall(d, pal["wall"], pal["seam"], rows=(22, 30, 38, 46, 54))
    d.rectangle([0, 0, W - 1, H - 1], outline=pal["rule"])
    sign_band(d, title, sub, 2, 23, pal["band"], pal["fg"], pal["sub"], pal["rule"])
    d.rectangle([0, 24, W - 1, 25], fill=pal["fg"])
    for bx in range(4, 124, 8):
        d.rectangle([bx, 25, bx + 2, 26], fill=pal["light"])
    wins = ((4, 44), (84, 124))
    for x0, x1 in wins:
        pane(d, x0, 29, x1, 58, pal["frame"], pal["glass"], cols=2, rows=1, sheen=pal["sheen"])
        if motif == "crystal":
            for k in range(5):
                cx = x0 + 5 + k * 7
                cy = 35 + (k % 2) * 9
                col = pal["accent"] if k % 2 else pal["glow"]
                d.polygon([(cx, cy - 3), (cx + 2, cy), (cx, cy + 3), (cx - 2, cy)], fill=col)
            d.rectangle([x0 + 2, 52, x1 - 2, 53], fill=pal["sheen"])
            d.rectangle([x0 + 2, 54, x1 - 2, 56], fill=pal["frame"])
        elif motif == "palomino":
            for sx in range(x0 + 3, x1 - 1, 6):
                d.line([sx, 30, sx, 57], fill=pal["accent"])
            d.rectangle([x0 + 2, 30, x1 - 2, 33], fill=pal["fg"])
            d.polygon([(x0 + 12, 37), (x0 + 19, 37), (x0 + 26, 56), (x0 + 5, 56)], fill=pal["sheen"])
            d.line([x0 + 16, 38, x0 + 16, 57], fill=pal["rule"])
            d.rectangle([x0 + 24, 34, x0 + 26, 36], fill=pal["glow"])
        elif motif == "dice":
            for cx, cy in ((14, 42), (34, 46), (94, 42), (114, 46)):
                d.rectangle([cx - 7, cy - 7, cx + 7, cy + 7], fill=pal["light"])
                for px2, py2 in ((-3, -3), (3, 3)) if (cx + cy) % 2 else ((-3, -3), (0, 0), (3, 3)):
                    d.rectangle([cx + px2 - 1, cy + py2 - 1, cx + px2 + 1, cy + py2 + 1], fill=pal["accent"])
        elif motif == "poker":
            for cx, cy in ((16, 43), (33, 45), (96, 43), (113, 45)):
                d.rectangle([cx - 6, cy - 9, cx + 6, cy + 9], fill=pal["light"])
                d.rectangle([cx - 1, cy - 3, cx + 1, cy + 3], fill=pal["accent"])
                d.point((cx - 3, cy - 6), fill=pal["accent"])
                d.point((cx + 3, cy + 6), fill=pal["accent"])
        elif motif == "juke":
            for k, (cx, cy) in enumerate(((12, 43), (26, 48), (38, 41), (92, 44), (106, 49), (118, 42))):
                col = pal["accent"] if k % 2 else pal["fg"]
                d.ellipse([cx - 3, cy, cx + 3, cy + 5], fill=col)
                d.line([cx + 2, cy + 1, cx + 2, cy - 9], fill=col)
                d.line([cx + 2, cy - 9, cx + 8, cy - 7], fill=col)
            d.rectangle([x0 + 2, 54, x1 - 2, 57], fill=pal["sheen"])
        elif motif == "tapes":
            for i in range(3):
                bx = x0 + 4 + i * 12
                d.rectangle([bx, 36, bx + 9, 49], fill=pal["frame"])
                d.rectangle([bx + 1, 37, bx + 8, 39], fill=pal["accent"])
                d.rectangle([bx + 2, 40, bx + 7, 46], fill=pal["glass"])
                d.point((bx + 3, 43), fill=pal["light"])
                d.point((bx + 6, 43), fill=pal["light"])
            d.rectangle([x0 + 2, 52, x1 - 2, 53], fill=pal["sheen"])
        else:
            d.rectangle([x0 + 3, 48, x1 - 3, 52], fill=pal["frame"])
            for i in range(5):
                cx = x0 + 7 + i * 6
                cy = 43 + (i % 2)
                col = pal["accent"] if i % 2 else pal["glow"]
                d.ellipse([cx - 2, cy - 2, cx + 2, cy + 2], fill=col)
            d.rectangle([x0 + 3, 54, x1 - 3, 57], fill=pal["sheen"])
    # centred doorway: exactly where the doormat and the A prompt sit
    d.rectangle([46, 26, 82, 63], fill=pal["frame"])
    d.rectangle([48, 28, 80, 62], fill=pal["door"])
    d.rectangle([52, 30, 76, 46], fill=pal["glass"])
    d.line([53, 35, 68, 35], fill=pal["sheen"])
    d.rectangle([46, 26, 48, 63], fill=pal["fg"])
    d.rectangle([80, 26, 82, 63], fill=pal["fg"])
    d.rectangle([46, 25, 82, 27], fill=pal["fg"])
    d.rectangle([73, 49, 76, 54], fill=pal["light"])
    d.rectangle([49, 61, 79, 63], fill=pal["glow"])
    return im, pal


def crystal():
    pal = {"wall": (16, 10, 24), "seam": (28, 16, 40), "band": (56, 18, 72), "fg": (255, 84, 190),
           "sub": (226, 196, 240), "rule": (188, 120, 52), "frame": (96, 78, 124), "glass": (10, 8, 22),
           "sheen": (124, 74, 156), "door": (38, 20, 58), "glow": (255, 170, 220), "accent": (60, 178, 190),
           "light": (230, 222, 255)}
    return venue("CRYSTAL PALACE", "LIVE DUB NIGHTS", pal, "crystal")


def palomino():
    pal = {"wall": (22, 10, 12), "seam": (38, 18, 18), "band": (72, 16, 20), "fg": (255, 196, 96),
           "sub": (238, 210, 170), "rule": (196, 140, 56), "frame": (108, 80, 58), "glass": (22, 10, 10),
           "sheen": (150, 52, 50), "door": (48, 16, 20), "glow": (255, 84, 108), "accent": (214, 42, 42),
           "light": (246, 236, 206)}
    return venue("THE PALOMINO", "DANCERS - STAGE - LIVE", pal, "palomino")


def dicehouse():
    pal = {"wall": (10, 20, 16), "seam": (18, 34, 26), "band": (14, 48, 30), "fg": (236, 228, 176),
           "sub": (176, 214, 186), "rule": (104, 162, 96), "frame": (88, 112, 92), "glass": (8, 16, 14),
           "sheen": (64, 104, 82), "door": (20, 42, 28), "glow": (252, 242, 206), "accent": (210, 54, 48),
           "light": (240, 240, 224)}
    return venue("DICE HOUSE", "FIVE A POINT - $10 ROLL", pal, "dice")


def pokerroom():
    pal = {"wall": (22, 8, 10), "seam": (38, 14, 16), "band": (64, 14, 18), "fg": (255, 214, 96),
           "sub": (232, 204, 180), "rule": (176, 132, 48), "frame": (104, 78, 60), "glass": (14, 8, 10),
           "sheen": (112, 36, 38), "door": (42, 14, 18), "glow": (255, 224, 150), "accent": (196, 40, 46),
           "light": (242, 232, 214)}
    return venue("POKER ROOM", "FIVE CARD DRAW - $10 HAND", pal, "poker")


def jukejoint():
    pal = {"wall": (12, 14, 28), "seam": (22, 26, 46), "band": (26, 24, 72), "fg": (110, 236, 222),
           "sub": (224, 206, 248), "rule": (196, 142, 60), "frame": (86, 88, 118), "glass": (10, 12, 26),
           "sheen": (62, 68, 124), "door": (24, 22, 58), "glow": (255, 178, 96), "accent": (194, 88, 214),
           "light": (238, 236, 248)}
    return venue("JUKE JOINT", "DANCE ALL NIGHT", pal, "juke")


def rmarket():
    pal = {"wall": (26, 22, 18), "seam": (42, 36, 28), "band": (18, 52, 34), "fg": (244, 226, 160),
           "sub": (224, 224, 200), "rule": (196, 150, 64), "frame": (104, 92, 72), "glass": (14, 20, 18),
           "sheen": (80, 104, 84), "door": (30, 44, 32), "glow": (252, 218, 132), "accent": (214, 72, 44),
           "light": (242, 238, 220)}
    return venue("RALEIGH GROCERY", "FRESH FOOD - OPEN LATE", pal, "market")


def rtapes():
    pal = {"wall": (20, 16, 26), "seam": (36, 28, 44), "band": (46, 24, 70), "fg": (242, 196, 108),
           "sub": (226, 210, 236), "rule": (156, 120, 56), "frame": (96, 84, 104), "glass": (12, 10, 18),
           "sheen": (88, 72, 112), "door": (32, 22, 44), "glow": (196, 128, 236), "accent": (238, 96, 130),
           "light": (236, 230, 240)}
    return venue("RALEIGH TAPES", "DUBS - MIXTAPES - VINYL", pal, "tapes")


def htapes():
    pal = {"wall": (12, 16, 24), "seam": (22, 28, 40), "band": (14, 30, 54), "fg": (230, 196, 110),
           "sub": (204, 216, 232), "rule": (120, 140, 172), "frame": (80, 92, 108), "glass": (8, 12, 20),
           "sheen": (60, 80, 104), "door": (20, 32, 46), "glow": (130, 204, 236), "accent": (222, 88, 74),
           "light": (224, 232, 238)}
    return venue("HYDE PARK TAPES", "DUBS - MIXTAPES - VINYL", pal, "tapes")


def river():
    pal = {"wall": (28, 18, 12), "seam": (46, 30, 20), "band": (18, 48, 50), "fg": (252, 216, 126),
           "sub": (210, 232, 220), "rule": (192, 112, 52), "frame": (108, 88, 64), "glass": (12, 18, 20),
           "sheen": (76, 96, 88), "door": (24, 42, 38), "glow": (252, 206, 116), "accent": (214, 104, 48),
           "light": (240, 232, 210)}
    return venue("RIVER MARKET", "FOOD AND DRINK", pal, "market")


def cmarket():
    pal = {"wall": (24, 20, 16), "seam": (40, 34, 26), "band": (104, 32, 28), "fg": (250, 224, 128),
           "sub": (238, 224, 192), "rule": (214, 170, 70), "frame": (104, 90, 70), "glass": (16, 18, 16),
           "sheen": (84, 92, 76), "door": (50, 28, 22), "glow": (248, 204, 120), "accent": (64, 152, 84),
           "light": (242, 236, 216)}
    return venue("CORNER MARKET", "COLD DRINKS - HOT WINGS", pal, "market")


def whgarage():
    pal = {"wall": (26, 18, 14), "seam": (44, 32, 24), "band": (96, 48, 18), "fg": (255, 220, 122),
           "sub": (238, 214, 176), "rule": (196, 144, 64), "frame": (108, 88, 68), "glass": (18, 14, 12),
           "sheen": (122, 92, 58), "door": (42, 28, 20), "glow": (255, 196, 104), "accent": (212, 70, 42),
           "light": (242, 232, 208)}
    return venue("FOUR CORNERS GARAGE", "WHITEHAVEN RECORDS", pal, "market")


def whtapes():
    pal = {"wall": (18, 14, 26), "seam": (32, 26, 44), "band": (48, 26, 72), "fg": (244, 200, 120),
           "sub": (228, 214, 238), "rule": (160, 124, 62), "frame": (94, 84, 106), "glass": (12, 10, 18),
           "sheen": (86, 72, 110), "door": (32, 22, 44), "glow": (202, 136, 238), "accent": (240, 96, 132),
           "light": (236, 230, 240)}
    return venue("WHITEHAVEN TAPES", "DUBS - MIXTAPES - VINYL", pal, "tapes")


def whmart():
    pal = {"wall": (24, 18, 16), "seam": (40, 32, 26), "band": (92, 30, 26), "fg": (252, 226, 130),
           "sub": (238, 224, 194), "rule": (210, 166, 70), "frame": (104, 90, 72), "glass": (16, 18, 16),
           "sheen": (86, 94, 78), "door": (50, 28, 22), "glow": (250, 204, 122), "accent": (66, 154, 86),
           "light": (244, 238, 218)}
    return venue("FOUR CORNERS MART", "COLD DRINKS - HOT WINGS", pal, "market")


def docks():
    pal = {"wall": (28, 18, 14), "seam": (48, 32, 24), "band": (34, 42, 56), "fg": (236, 210, 150),
           "sub": (212, 214, 214), "rule": (152, 104, 58), "frame": (96, 82, 66), "glass": (12, 14, 18),
           "sheen": (74, 88, 96), "door": (28, 36, 44), "glow": (140, 190, 220), "accent": (216, 112, 46),
           "light": (232, 224, 204)}
    return venue("RIVER DOCKS", "LOADING BAY 3", pal, "market")


def warehouse():
    pal = {"wall": (22, 12, 14), "seam": (40, 22, 24), "band": (92, 18, 24), "fg": (255, 220, 128),
           "sub": (242, 206, 184), "rule": (192, 124, 56), "frame": (100, 76, 64), "glass": (14, 10, 12),
           "sheen": (112, 48, 44), "door": (40, 18, 22), "glow": (255, 130, 70), "accent": (224, 64, 44),
           "light": (244, 230, 204)}
    return venue("RIVERSIDE WAREHOUSE", "THE LAST PRESSING", pal, "poker")


def pyramid():
    pal = {"wall": (20, 16, 36), "seam": (36, 30, 60), "band": (54, 40, 100), "fg": (255, 214, 110),
           "sub": (228, 216, 244), "rule": (196, 152, 70), "frame": (92, 84, 128), "glass": (12, 12, 32),
           "sheen": (102, 96, 168), "door": (36, 28, 64), "glow": (255, 198, 102), "accent": (74, 180, 220),
           "light": (238, 232, 252)}
    return venue("THE PYRAMID", "BASS PRO - MEMPHIS", pal, "crystal")


SHOPS = [("fa_sigil", sigil), ("fa_crypt", crypt), ("fa_liquor", liquor), ("fa_tapes", tapes),
         ("fa_barber", barber), ("fa_bbq", bbq), ("fa_church", church), ("fa_tapelab", tapelab),
         ("fa_crystal", crystal), ("fa_palomino", palomino), ("fa_dice", dicehouse), ("fa_poker", pokerroom),
         ("fa_juke", jukejoint), ("fa_rmarket", rmarket), ("fa_rtapes", rtapes), ("fa_htapes", htapes),
         ("fa_river", river), ("fa_cmarket", cmarket), ("fa_garage", whgarage), ("fa_corners", whmart),
         ("fa_whtapes", whtapes), ("fa_docks", docks), ("fa_warehouse", warehouse), ("fa_pyramid", pyramid)]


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
                dd = dr * dr + dg * dg + db * db
                if dd < bd:
                    best, bd = c, dd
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


def preview(name):
    """Decode back from the written file so the PNG shows what the console will show."""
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
    return out


def kblk_board():
    """MS-15: the K-BLK 97.1 street billboard, 128x64 in the same palette format as the storefronts."""
    im = Image.new("RGB", (W, H), (9, 6, 11))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, H - 1], outline=(196, 152, 58))
    d.rectangle([1, 1, W - 2, H - 2], outline=(70, 14, 18))
    d.rectangle([0, 0, W - 1, 15], fill=(116, 12, 20))
    f = font(17)
    d.text((5, -3), "K-BLK", font=f, fill=(252, 228, 150))
    d.text((66, -3), "97.1", font=f, fill=(252, 252, 244))
    d.rectangle([0, 16, W - 1, 17], fill=(196, 152, 58))
    text(d, "THE BLOCK RADIO", 20, 10, (250, 214, 120))
    text(d, "NORTH MEMPHIS 1997", 32, 7, (206, 160, 84))
    for i in range(18):
        h = 3 + (i * 7) % 6
        col = (252, 240, 200) if i == 11 else ((196, 152, 58) if i % 3 else (120, 34, 34))
        d.rectangle([9 + i * 6, 61 - h, 11 + i * 6, 61], fill=col)
    text(d, "PLAY IT LOUD", 42, 9, (226, 64, 60))
    return im, None


def main():
    os.makedirs(PREVIEW, exist_ok=True)
    tiles = []
    for name, fn in SHOPS:
        im, _pal = fn()
        path = os.path.join(HERE, name + ".bin")
        size = write_bin(im, path)
        assert size == 4128, (name, size)
        print("%s %d bytes" % (name, size))
        tiles.append((preview(name), name))
    bpath = os.path.join(HERE, "bo_kblk.bin")
    bsize = write_bin(kblk_board()[0], bpath)
    assert bsize == 4128, ("bo_kblk", bsize)
    print("bo_kblk %d bytes" % bsize)
    preview("bo_kblk")
    cell_w, cell_h = W * 4, H * 4 + 22
    rows = (len(tiles) + 3) // 4
    sheet = Image.new("RGB", (cell_w * 4, cell_h * rows), (14, 14, 18))
    d = ImageDraw.Draw(sheet)
    for i, (img, label) in enumerate(tiles):
        cx, cy = (i % 4) * cell_w, (i // 4) * cell_h
        sheet.paste(img, (cx, cy + 22))
        d.text((cx + 8, cy + 4), label, font=font(16), fill=(255, 255, 255))
    sheet = sheet.resize((sheet.width * 3 // 4, sheet.height * 3 // 4), Image.LANCZOS)
    sheet.save(os.path.join(PREVIEW, "contact.png"))
    print("previews in", PREVIEW)


if __name__ == "__main__":
    main()
