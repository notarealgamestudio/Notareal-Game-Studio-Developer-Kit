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


SHOPS = [("fa_sigil", sigil), ("fa_crypt", crypt), ("fa_liquor", liquor), ("fa_tapes", tapes),
         ("fa_barber", barber), ("fa_bbq", bbq), ("fa_church", church), ("fa_tapelab", tapelab)]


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
    sheet = Image.new("RGB", (cell_w * 4, cell_h * 2), (14, 14, 18))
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
