"""One hand-made 16x16 icon for every item (shop shelves, the bag, the HUD).

Item palette: 1 outline, 2 white, 3 light grey, 4 dark grey, 5 brown, 6 dark brown, 7 red, 8 orange, 9 yellow,
10 light green, 11 dark green, 12 blue, 13 purple, 14 pink, 15 tan."""
from __future__ import annotations

import math

from gfxkit import Pic

OUT, WHITE, LG, DG, BR, DBR, RED, ORA, YEL, LGR, DGR, BLU, PUR, PNK, TAN = range(1, 16)


def new():
    return Pic(16, 16)


def done(p):
    p.outline(OUT)
    return p


# ------------------------------------------------------------------ crops and fruit
def leaves(p, x, y, n=3, c=LGR):
    for k in range(n):
        dx = (k - (n - 1) / 2) * 2
        p.line(x, y + 3, int(x + dx), y, c)


def crop(name):
    p = new()
    if name == "turnip":
        p.ellipse(8, 10, 4.5, 4, WHITE); p.ellipse(8, 8, 4.5, 2, PUR); p.line(8, 14, 8, 15, TAN); leaves(p, 8, 2, 3)
    elif name == "potato":
        p.ellipse(8, 9, 6, 4.5, BR); p.ellipse(7, 8, 4, 3, TAN)
        for x, y in ((5, 9), (10, 7), (9, 11)):
            p.set(x, y, DBR)
    elif name == "cauliflower":
        p.ellipse(8, 10, 7, 4, DGR); p.ellipse(8, 8, 5, 4, WHITE)
        for x, y in ((6, 7), (9, 6), (10, 9), (7, 10)):
            p.set(x, y, LG)
    elif name == "kale":
        for a in range(0, 360, 60):
            r = math.radians(a)
            p.ellipse(8 + math.cos(r) * 3, 8 + math.sin(r) * 3, 3, 2.5, DGR if a % 120 else LGR)
        p.line(8, 9, 8, 15, LGR)
    elif name == "garlic":
        p.ellipse(8, 10, 5, 4.5, WHITE); p.line(8, 6, 8, 14, LG); p.line(5, 8, 6, 13, LG); p.line(11, 8, 10, 13, LG)
        p.rect(7, 2, 9, 5, TAN)
    elif name == "strawberry":
        p.ellipse(8, 9, 5, 5, RED)
        for x, y in ((6, 8), (9, 7), (8, 11), (10, 10), (6, 11)):
            p.set(x, y, YEL)
        p.rect(5, 3, 11, 4, DGR); p.set(8, 2, DGR)
    elif name == "green bean":
        p.line(4, 2, 7, 14, LGR); p.line(5, 2, 8, 14, LGR); p.line(9, 1, 12, 13, DGR); p.line(10, 1, 13, 13, DGR)
        for y in (4, 7, 10):
            p.set(6 + y // 5, y, DGR)
    elif name == "tulip":
        p.line(8, 9, 8, 15, DGR); p.ellipse(11, 12, 2, 1.2, LGR)
        p.ellipse(8, 6, 4, 4, PNK); p.rect(5, 2, 6, 6, PNK); p.rect(10, 2, 11, 6, PNK); p.rect(8, 2, 8, 6, PUR)
    elif name == "tomato":
        p.disc(8, 9, 5.5, RED); p.set(6, 6, WHITE); p.line(5, 4, 11, 4, DGR); p.line(8, 2, 8, 4, DGR)
    elif name == "corn":
        p.ellipse(8, 8, 3, 6.5, YEL); p.line(4, 14, 7, 4, LGR); p.line(12, 14, 9, 4, LGR)
        for y in range(3, 14, 2):
            p.set(7, y, ORA); p.set(9, y + 1, ORA)
    elif name == "blueberry":
        for x, y in ((5, 9), (10, 9), (8, 12), (8, 6), (11, 5)):
            p.disc(x, y, 2.6, BLU); p.set(x - 1, y - 1, WHITE)
        p.set(8, 6, PUR)
    elif name == "melon":
        p.ellipse(8, 9, 6.5, 5.5, LGR)
        for x in (4, 7, 10, 13):
            p.line(x, 5, x - 1, 14, DGR)
        p.rect(7, 2, 8, 4, DBR)
    elif name == "hot pepper":
        p.line(4, 4, 11, 13, RED); p.line(5, 4, 12, 12, RED); p.line(4, 5, 10, 13, RED); p.line(3, 2, 4, 4, DGR)
        p.set(6, 6, PNK)
    elif name == "radish":
        p.ellipse(8, 10, 4.5, 4, RED); p.line(8, 14, 8, 15, WHITE); p.ellipse(8, 12, 2, 1, PNK); leaves(p, 8, 2, 2, DGR)
    elif name == "wheat":
        for x in (5, 8, 11):
            p.line(x, 15, x, 4, YEL)
            for y in (4, 6, 8):
                p.set(x - 1, y, ORA); p.set(x + 1, y + 1, ORA)
    elif name == "sunflower":
        for a in range(0, 360, 40):
            r = math.radians(a)
            p.disc(8 + math.cos(r) * 4.5, 7 + math.sin(r) * 4.5, 2, YEL)
        p.disc(8, 7, 3, DBR); p.line(8, 11, 8, 15, DGR)
    elif name == "pumpkin":
        p.ellipse(8, 9, 6.5, 5.5, ORA)
        for x in (5, 8, 11):
            p.line(x, 5, x, 14, BR)
        p.rect(7, 2, 9, 4, DGR)
    elif name == "yam":
        p.line(3, 11, 13, 7, PUR); p.ellipse(8, 9, 6, 3, PUR); p.ellipse(7, 8, 4, 1.5, PNK); p.set(13, 6, BR)
    elif name == "eggplant":
        p.ellipse(9, 10, 4, 5, PUR); p.ellipse(6, 6, 3, 3, PUR); p.set(6, 6, PNK); p.rect(3, 2, 6, 4, DGR)
    elif name == "cranberry":
        for x, y in ((5, 10), (10, 10), (7, 6), (11, 5), (4, 5)):
            p.disc(x, y, 2.4, RED); p.set(x, y - 1, PNK)
    elif name == "grape":
        for x, y in ((5, 5), (8, 5), (11, 5), (6, 8), (9, 8), (8, 11), (7, 13)):
            p.disc(x, y, 1.9, PUR); p.set(x - 1, y - 1, PNK)
        p.line(8, 1, 10, 3, DBR); p.ellipse(11, 2, 2, 1, LGR)
    elif name == "rhubarb":
        for x in (5, 8, 11):
            p.line(x, 15, x + 1, 6, RED); p.line(x + 1, 15, x + 2, 6, PNK)
        p.ellipse(8, 4, 6, 2.5, LGR)
    elif name == "starapple":
        for a in range(0, 360, 72):
            r = math.radians(a - 90)
            p.line(8, 9, int(8 + math.cos(r) * 6), int(9 + math.sin(r) * 6), YEL)
        p.disc(8, 9, 3.5, YEL); p.disc(8, 9, 1.5, ORA); p.set(7, 7, WHITE)
    elif name == "beet":
        p.disc(8, 10, 4.5, PUR); p.ellipse(7, 9, 2, 2, RED); p.line(8, 14, 8, 15, PUR); leaves(p, 8, 2, 3, DGR)
    elif name == "moon melon":
        p.disc(8, 9, 6, BLU); p.disc(8, 9, 4, WHITE); p.disc(10, 8, 3.5, BLU); p.set(5, 7, YEL); p.rect(7, 2, 8, 3, DGR)
    elif name == "cherry":
        p.disc(5, 11, 3, RED); p.disc(11, 11, 3, RED); p.line(5, 8, 8, 2, DGR); p.line(11, 8, 8, 2, DGR)
        p.set(4, 10, PNK); p.set(10, 10, PNK); p.ellipse(10, 2, 2, 1, LGR)
    elif name == "peach":
        p.disc(8, 9, 5.5, ORA); p.ellipse(10, 8, 3, 4, PNK); p.line(8, 4, 8, 13, RED); p.ellipse(10, 3, 2, 1, LGR)
    elif name == "pawpaw":
        p.ellipse(8, 9, 4, 6, LGR); p.ellipse(9, 10, 2.5, 4, YEL); p.set(6, 6, WHITE)
        p.set(10, 12, BR); p.set(7, 13, BR); p.rect(7, 2, 9, 3, DBR)
    elif name == "persimmon":
        p.ellipse(8, 10, 5.5, 4.5, ORA); p.ellipse(9, 11, 3, 2, RED); p.set(6, 8, YEL)
        for x in (5, 8, 11):
            p.line(8, 5, x, 4, DGR)
        p.rect(7, 4, 9, 6, DGR)
    elif name == "coffeetree pod":
        p.line(3, 12, 12, 3, DBR); p.line(4, 13, 13, 4, DBR); p.line(3, 13, 13, 3, DBR)
        p.ellipse(8, 8, 6.5, 2.5, BR)
        for x, y in ((5, 10), (8, 8), (11, 6)):
            p.disc(x, y, 1.2, OUT)
    elif name == "apple":
        p.disc(8, 9, 5.5, RED); p.set(6, 6, WHITE); p.line(8, 2, 8, 4, DBR); p.ellipse(10, 3, 2, 1, LGR)
        p.ellipse(10, 11, 2, 2, ORA)
    else:
        return None
    return done(p)


SEED_PAPER = {"spring": TAN, "summer": YEL, "fall": ORA, "winter": LG}


def seed_packet(crop_name, season, crop_pic):
    """A paper packet with a small picture of what it grows."""
    p = new()
    p.rect(2, 1, 13, 15, SEED_PAPER.get(season.split()[0], TAN))
    p.rect(2, 1, 13, 2, BR)
    p.rect(3, 4, 12, 13, WHITE)
    if crop_pic is not None:
        for y in range(0, 16, 2):
            for x in range(0, 16, 2):
                c = crop_pic.get(x, y) or crop_pic.get(x + 1, y + 1)
                if c and c != OUT:
                    p.set(4 + x // 2, 5 + y // 2, c)
    return done(p)


# ------------------------------------------------------------------ fish
FISH = {
    # body, belly, shape, markings
    "sunfish": (YEL, ORA, "deep", "dots"), "bluegill": (BLU, YEL, "deep", "bars"),
    "largemouth bass": (DGR, LGR, "normal", "stripe"), "catfish": (DG, LG, "whisker", "none"),
    "rainbow trout": (LGR, PNK, "normal", "rainbow"), "carp": (BR, TAN, "normal", "scales"),
    "perch": (YEL, LGR, "normal", "bars"), "pike": (DGR, YEL, "long", "dots"),
    "walleye": (TAN, WHITE, "normal", "eye"), "eel": (DBR, TAN, "eel", "none"),
    "cave fish": (LG, WHITE, "normal", "blind"), "moon minnow": (BLU, WHITE, "slim", "moon"),
    "sardine": (BLU, LG, "slim", "stripe"), "anchovy": (LG, WHITE, "slim", "none"),
    "red snapper": (RED, PNK, "deep", "none"), "tuna": (BLU, LG, "big", "fins"),
    "flounder": (TAN, BR, "flat", "dots"), "pufferfish": (YEL, WHITE, "puffer", "spikes"),
    "squid": (PNK, WHITE, "squid", "none"), "halibut": (BR, WHITE, "flat", "none"),
    "sandfish": (ORA, TAN, "normal", "sand"),
}


def fish(name):
    body, belly, shape, mark = FISH[name]
    p = new()
    if shape == "squid":
        p.ellipse(8, 5, 4, 4.5, body); p.rect(6, 1, 10, 3, body)
        for x in (5, 7, 9, 11):
            p.line(x, 9, x + (1 if x > 8 else -1), 15, body)
        p.set(6, 6, OUT); p.set(10, 6, OUT)
        return done(p)
    if shape == "flat":
        p.ellipse(8, 8, 6.5, 5, body); p.line(13, 8, 15, 5, body); p.line(13, 8, 15, 11, body)
        p.set(5, 6, WHITE); p.set(6, 6, OUT); p.set(5, 9, WHITE); p.set(6, 9, OUT)
    elif shape == "eel":
        for x in range(1, 15):
            y = 8 + int(round(math.sin(x / 2.2) * 3))
            p.rect(x, y - 1, x, y + 1, body)
            p.set(x, y + 1, belly)
        p.set(2, 7, OUT)
        return done(p)
    elif shape == "puffer":
        p.disc(7, 8, 5.5, body); p.ellipse(7, 10, 4, 2.5, belly)
        for a in range(0, 360, 45):
            r = math.radians(a)
            p.set(int(7 + math.cos(r) * 7), int(8 + math.sin(r) * 7), DBR)
        p.line(12, 8, 15, 6, body); p.line(12, 8, 15, 10, body); p.set(5, 6, OUT)
        return done(p)
    else:
        rx, ry = {"deep": (5, 4.5), "normal": (5.5, 3.2), "long": (6.5, 2.2), "slim": (5.5, 2), "big": (6, 4),
                  "whisker": (5.5, 3)}[shape]
        p.ellipse(7, 8, rx, ry, body)
        p.ellipse(7, 8 + ry * 0.5, rx - 1, max(1, ry * 0.45), belly)
        p.line(12, 8, 15, 4 if shape != "slim" else 6, body); p.line(12, 8, 15, 12 if shape != "slim" else 10, body)
        p.set(3, 7, OUT)
        if shape == "big":
            p.line(7, 4, 10, 2, DG); p.line(7, 12, 10, 14, DG)
        if shape == "whisker":
            p.line(1, 9, 3, 8, DG); p.line(1, 11, 3, 9, DG)
    if mark == "dots":
        for x, y in ((6, 7), (9, 8), (7, 9), (10, 6)):
            p.set(x, y, DBR if body != DBR else TAN)
    elif mark == "bars":
        for x in (6, 8, 10):
            p.line(x, 6, x, 10, DGR if body != DGR else DG)
    elif mark == "stripe":
        p.line(3, 8, 12, 8, DG if body != DG else BLU)
    elif mark == "rainbow":
        p.line(3, 8, 12, 8, PNK); p.line(4, 7, 11, 7, RED)
    elif mark == "scales":
        for x in range(4, 12, 2):
            p.set(x, 7, DBR); p.set(x + 1, 9, DBR)
    elif mark == "eye":
        p.disc(3, 7, 1.5, WHITE); p.set(3, 7, OUT)
    elif mark == "blind":
        p.set(3, 7, WHITE)
    elif mark == "moon":
        p.disc(8, 7, 2, YEL); p.disc(9, 6, 1.5, body)
    elif mark == "sand":
        for x, y in ((5, 7), (8, 6), (10, 8), (7, 9)):
            p.set(x, y, YEL)
    return done(p)


# ------------------------------------------------------------------ minerals, resources, artifacts
def gem(cut, c, hi=WHITE):
    p = new()
    if cut == "diamond":
        for y in range(3, 14):
            hw = (y - 2) if y < 7 else int((13 - y) * 0.85)
            p.rect(8 - hw, y, 8 + hw, y, c)
        p.line(3, 7, 13, 7, hi); p.set(6, 5, hi)
    elif cut == "round":
        p.disc(8, 8, 5.5, c); p.disc(7, 7, 2.5, hi); p.disc(7, 7, 1.5, c); p.set(6, 6, hi)
    elif cut == "oval":
        p.ellipse(8, 8, 4, 6, c); p.line(6, 4, 6, 7, hi)
    elif cut == "square":
        p.rect(3, 4, 12, 12, c); p.rect(5, 6, 10, 10, hi); p.rect(6, 7, 9, 9, c)
    elif cut == "hex":
        for y in range(3, 14):
            hw = 5 - max(0, abs(y - 8) - 2)
            p.rect(8 - hw, y, 8 + hw, y, c)
        p.set(5, 5, hi); p.set(6, 4, hi)
    elif cut == "tear":
        p.disc(8, 10, 4.5, c); p.line(8, 2, 8, 6, c); p.line(7, 4, 9, 6, c); p.set(6, 9, hi)
    elif cut == "cluster":
        for x, h in ((5, 7), (8, 10), (11, 6)):
            p.rect(x - 1, 14 - h, x + 1, 14, c); p.set(x, 13 - h, c); p.set(x - 1, 14 - h, hi)
        p.rect(2, 13, 13, 14, LG)
    return done(p)


def ore(c):
    p = new()
    p.ellipse(8, 10, 6.5, 4.5, DG); p.ellipse(7, 9, 5, 3, LG)
    for x, y in ((5, 9), (9, 8), (11, 11), (7, 11), (10, 10)):
        p.rect(x, y, x + 1, y, c)
    return done(p)


def bar(c, shine):
    p = new()
    for y, x in ((9, 1), (4, 5)):
        p.rect(x, y, x + 9, y + 4, c); p.rect(x + 1, y, x + 8, y, shine); p.rect(x, y + 4, x + 9, y + 4, DG)
    return done(p)


def misc(name):
    p = new()
    if name == "wood":
        p.rect(2, 7, 13, 12, BR); p.ellipse(13, 9.5, 2, 3, TAN); p.set(13, 9, BR); p.rect(2, 11, 13, 12, DBR)
        p.rect(4, 3, 11, 6, BR); p.ellipse(11, 4.5, 1.5, 2, TAN)
    elif name == "stone":
        p.ellipse(8, 10, 6, 4.5, DG); p.ellipse(7, 9, 4, 3, LG); p.set(5, 8, WHITE)
    elif name == "fiber":
        for x in range(4, 13, 2):
            p.line(x, 14, x + 1, 2, LGR if x % 4 else DGR)
        p.line(3, 9, 13, 9, TAN)
    elif name == "sap":
        p.disc(8, 10, 4.5, ORA); p.line(8, 2, 8, 7, ORA); p.set(6, 9, YEL)
    elif name == "clay":
        p.ellipse(8, 10, 6, 4, ORA); p.ellipse(8, 9, 4, 2.5, TAN); p.set(6, 9, BR)
    elif name == "coal":
        p.ellipse(8, 10, 5.5, 4.5, OUT); p.ellipse(7, 9, 3, 2.5, DG); p.set(6, 8, LG)
    elif name == "slime":
        p.ellipse(8, 11, 6, 3.5, LGR); p.disc(8, 8, 3.5, LGR); p.set(7, 6, WHITE); p.rect(4, 13, 12, 13, DGR)
    elif name == "bat wing":
        p.line(1, 6, 8, 10, PUR); p.line(15, 6, 8, 10, PUR)
        for x in (2, 5, 11, 14):
            p.line(x, 7, 8, 12, PUR)
        p.line(1, 6, 15, 6, DG)
    elif name == "geode":
        p.disc(8, 9, 6, BR); p.disc(8, 9, 4, DBR); p.disc(8, 9, 2.5, PUR); p.set(7, 8, WHITE)
    elif name == "spirit essence":
        p.ellipse(8, 10, 4, 4.5, WHITE); p.line(8, 2, 8, 6, WHITE); p.line(6, 3, 8, 6, LG); p.set(7, 9, BLU)
    elif name == "shadow shard":
        for y in range(2, 15):
            hw = (y - 1) // 3 if y < 9 else (15 - y) // 2
            p.rect(8 - hw, y, 8 + hw, y, PUR)
        p.line(8, 3, 8, 13, OUT); p.set(7, 5, PNK)
    elif name == "tree seed":
        p.ellipse(8, 10, 3.5, 4, BR); p.rect(5, 5, 11, 7, DBR); p.set(8, 4, DBR); p.set(7, 9, TAN)
    elif name == "arrowhead":
        for y in range(2, 12):
            p.rect(8 - (y - 2) // 2, y, 8 + (y - 2) // 2, y, DG)
        p.rect(7, 12, 9, 15, BR); p.set(7, 6, LG)
    elif name == "old coin":
        p.disc(8, 8, 6, YEL); p.disc(8, 8, 4, ORA); p.rect(7, 5, 9, 11, YEL); p.set(5, 5, WHITE)
    elif name == "clay doll":
        p.disc(8, 4, 3, ORA); p.rect(5, 7, 11, 14, ORA); p.rect(3, 8, 13, 9, ORA)
        p.set(7, 4, OUT); p.set(9, 4, OUT); p.line(6, 11, 10, 11, BR)
    elif name == "rusty spoon":
        p.ellipse(5, 5, 3, 4, ORA); p.line(7, 8, 14, 15, BR); p.line(8, 8, 15, 15, ORA); p.set(4, 4, TAN)
    elif name == "bone flute":
        p.rect(2, 6, 14, 9, WHITE); p.rect(2, 6, 14, 6, TAN)
        for x in (5, 8, 11):
            p.set(x, 8, OUT)
    elif name == "founders' compass":
        p.disc(8, 8, 6, YEL); p.disc(8, 8, 4.5, WHITE); p.line(8, 4, 8, 8, RED); p.line(8, 8, 8, 12, DG)
        p.set(8, 8, OUT)
    elif name == "moon tablet":
        p.rect(3, 2, 12, 14, LG); p.rect(3, 2, 12, 3, WHITE); p.disc(8, 8, 3, YEL); p.disc(9, 7, 2.2, LG)
        p.line(4, 12, 11, 12, DG)
    elif name == "fossil fern":
        p.ellipse(8, 8, 6, 6, TAN); p.line(4, 12, 12, 4, DBR)
        for k in range(5, 12, 2):
            p.line(k, 16 - k, k + 2, 16 - k, DBR)
    elif name == "clam":
        p.ellipse(8, 10, 6, 4, TAN); p.line(2, 10, 14, 10, BR); p.ellipse(8, 8, 5, 2.5, WHITE)
    elif name == "cockle":
        p.ellipse(8, 9, 5.5, 5, PNK)
        for x in range(4, 13, 2):
            p.line(8, 14, x, 5, WHITE)
        p.rect(6, 13, 10, 14, PNK)
    elif name == "mussel":
        p.ellipse(8, 8, 3.5, 6.5, OUT); p.ellipse(8, 8, 2.5, 5.5, BLU); p.line(7, 3, 7, 12, PUR)
    elif name == "coral":
        p.line(8, 15, 8, 4, RED); p.line(8, 10, 4, 5, RED); p.line(8, 8, 12, 3, RED); p.line(4, 5, 3, 3, PNK)
        p.line(12, 3, 13, 2, PNK); p.line(8, 4, 8, 2, PNK)
    elif name == "sea urchin":
        p.disc(8, 9, 4, PUR)
        for a in range(0, 360, 30):
            r = math.radians(a)
            p.line(8, 9, int(8 + math.cos(r) * 7), int(9 + math.sin(r) * 7), PUR)
        p.set(7, 8, PNK)
    elif name == "rainbow shell":
        p.ellipse(8, 9, 6, 5, WHITE)
        for k, c in enumerate((RED, ORA, YEL, LGR, BLU, PUR)):
            p.line(8, 14, 3 + k * 2, 5, c)
    elif name == "cactus fruit":
        p.ellipse(8, 9, 4.5, 5.5, PNK); p.ellipse(8, 10, 3, 3.5, RED)
        for x, y in ((6, 6), (10, 7), (7, 12)):
            p.set(x, y, YEL)
        p.rect(7, 2, 9, 4, LGR)
    elif name == "coconut":
        p.disc(8, 9, 5.5, BR); p.disc(7, 8, 3, DBR); p.set(6, 6, OUT); p.set(9, 6, OUT); p.set(8, 8, OUT)
    elif name == "pig fluff":
        for x, y in ((6, 8), (10, 8), (8, 6), (8, 10)):
            p.disc(x, y, 3, TAN)
        p.disc(8, 8, 2, WHITE)
    elif name == "hay":
        for x in range(3, 14):
            p.line(x, 14, x + (1 if x % 2 else -1), 4, YEL if x % 3 else ORA)
        p.rect(2, 9, 14, 10, BR)
    elif name == "truffle":
        p.disc(8, 9, 5.5, DBR)
        for x, y in ((5, 7), (9, 6), (10, 10), (6, 11)):
            p.set(x, y, OUT)
        p.set(6, 6, BR)
    else:
        return None
    return done(p)


GEMS = {"quartz": ("cluster", WHITE), "amethyst": ("cluster", PUR), "ruby": ("diamond", RED),
        "moonstone": ("round", BLU), "jade": ("oval", LGR), "topaz": ("hex", YEL), "emerald": ("square", DGR),
        "aquamarine": ("tear", BLU), "diamond": ("diamond", WHITE)}


# ------------------------------------------------------------------ forage
def forage(name):
    p = new()
    if name == "wild leek":
        p.rect(6, 9, 10, 14, WHITE); p.line(7, 9, 5, 1, LGR); p.line(9, 9, 11, 1, DGR); p.line(8, 9, 8, 2, LGR)
    elif name == "daffodil":
        p.line(8, 8, 8, 15, DGR)
        for a in range(0, 360, 60):
            r = math.radians(a)
            p.disc(8 + math.cos(r) * 3.5, 6 + math.sin(r) * 3.5, 2, WHITE)
        p.disc(8, 6, 2.2, YEL)
    elif name == "dandelion":
        p.line(8, 8, 8, 15, LGR)
        for a in range(0, 360, 30):
            r = math.radians(a)
            p.set(int(8 + math.cos(r) * 4), int(6 + math.sin(r) * 4), YEL)
        p.disc(8, 6, 3, YEL); p.ellipse(5, 13, 2, 1, DGR)
    elif name == "wild berries":
        for x, y in ((5, 9), (9, 8), (7, 12), (11, 11)):
            p.disc(x, y, 2.2, PUR); p.set(x - 1, y - 1, PNK)
        p.line(3, 3, 12, 6, DGR); p.ellipse(4, 4, 2, 1, LGR)
    elif name == "morel":
        p.ellipse(8, 6, 4, 5, TAN)
        for y in range(2, 11, 2):
            p.line(5, y, 11, y, BR)
        p.rect(7, 10, 9, 14, WHITE)
    elif name == "spice berry":
        for x, y in ((6, 9), (10, 9), (8, 12), (8, 6)):
            p.disc(x, y, 2.3, ORA); p.set(x, y - 1, YEL)
        p.line(8, 2, 8, 5, DGR)
    elif name == "sweet pea":
        p.disc(6, 8, 3.5, PNK); p.disc(10, 8, 3.5, PUR); p.disc(8, 6, 2.5, PNK); p.line(8, 10, 8, 15, LGR)
    elif name == "grape leaf":
        p.ellipse(8, 8, 6, 5.5, LGR); p.line(8, 14, 8, 4, DGR); p.line(8, 8, 4, 5, DGR); p.line(8, 8, 12, 5, DGR)
        p.set(2, 6, 0); p.set(14, 6, 0)
    elif name == "hazelnut":
        p.ellipse(8, 10, 5, 4.5, BR); p.ellipse(8, 6, 4.5, 2, DBR); p.set(6, 9, TAN); p.set(8, 3, DBR)
    elif name == "blackberry":
        for x, y in ((6, 6), (9, 6), (5, 9), (8, 9), (11, 9), (7, 12), (10, 12)):
            p.disc(x, y, 1.6, OUT); p.set(x, y, PUR)
        p.rect(6, 2, 10, 3, DGR)
    elif name == "chanterelle":
        p.ellipse(8, 6, 6, 3, ORA); p.ellipse(8, 5, 4, 1.5, YEL); p.line(7, 8, 8, 14, ORA); p.line(9, 8, 9, 14, ORA)
    elif name == "wild plum":
        p.disc(8, 9, 5, PUR); p.ellipse(10, 8, 2, 3, PNK); p.line(8, 2, 8, 4, DBR); p.ellipse(10, 3, 2, 1, LGR)
    elif name == "holly":
        p.ellipse(5, 7, 4, 2.5, DGR); p.ellipse(11, 7, 4, 2.5, DGR); p.line(1, 7, 15, 7, LGR)
        for x, y in ((7, 10), (9, 10), (8, 12)):
            p.disc(x, y, 1.5, RED)
    elif name == "snow yam":
        p.ellipse(8, 9, 6, 3.5, WHITE); p.ellipse(8, 10, 5, 2, BLU); p.set(5, 8, LG); p.set(12, 9, LG)
    elif name == "winter root":
        p.line(8, 2, 8, 14, BR); p.ellipse(8, 7, 3.5, 5, TAN); p.line(4, 12, 8, 9, BR); p.line(12, 12, 8, 9, BR)
        p.set(7, 5, WHITE)
    elif name == "crystal fruit":
        for y in range(2, 15):
            hw = (y - 1) // 2 if y < 8 else (15 - y) // 1.4
            p.rect(int(8 - hw), y, int(8 + hw), y, BLU)
        p.line(8, 2, 8, 14, WHITE); p.set(6, 6, WHITE)
    else:
        return None
    return done(p)


# ------------------------------------------------------------------ food, animal goods, artisan goods
def food(name):
    p = new()
    plate = lambda: (p.ellipse(8, 12, 7, 3, WHITE), p.ellipse(8, 12, 5, 1.8, LG))
    if name == "soda":
        p.rect(4, 3, 11, 14, RED); p.rect(4, 3, 11, 4, LG); p.rect(5, 7, 10, 10, WHITE); p.set(7, 8, RED)
    elif name == "holler jolt":
        p.rect(4, 3, 11, 14, LGR); p.rect(4, 3, 11, 4, LG); p.line(6, 7, 9, 10, YEL); p.line(9, 7, 6, 12, YEL)
    elif name == "chips":
        p.rect(3, 3, 12, 14, YEL); p.rect(3, 3, 12, 4, RED); p.ellipse(8, 9, 3, 2, ORA); p.rect(3, 13, 12, 14, RED)
    elif name == "jerky":
        p.line(3, 4, 12, 13, DBR); p.line(4, 4, 13, 13, BR); p.line(3, 5, 11, 13, DBR); p.set(6, 7, RED)
    elif name == "coffee":
        p.rect(3, 6, 11, 14, WHITE); p.rect(4, 6, 10, 8, DBR); p.ellipse(12, 10, 2, 2.5, WHITE)
        p.line(6, 2, 6, 4, LG); p.line(8, 1, 8, 4, LG)
    elif name == "hot dog":
        p.ellipse(8, 9, 7, 3, TAN); p.ellipse(8, 8, 6, 1.5, RED); p.line(3, 8, 13, 8, YEL)
    elif name == "candy bar":
        p.rect(2, 5, 13, 11, RED); p.rect(5, 5, 10, 11, WHITE); p.rect(6, 7, 9, 9, DBR)
    elif name == "ice cream":
        p.disc(8, 5, 4, PNK); p.disc(8, 4, 2, WHITE)
        for y in range(8, 15):
            hw = (15 - y) // 2
            p.rect(8 - hw, y, 8 + hw, y, TAN)
        p.set(10, 3, RED)
    elif name == "salad":
        p.ellipse(8, 10, 6.5, 4, WHITE); p.ellipse(8, 8, 5, 3, LGR); p.set(6, 7, RED); p.set(10, 8, ORA)
        p.set(8, 6, DGR)
    elif name == "fried egg":
        plate(); p.ellipse(8, 10, 5, 3, WHITE); p.disc(8, 10, 1.8, YEL)
    elif name == "omelet":
        plate(); p.ellipse(8, 10, 5.5, 3, YEL); p.line(4, 10, 12, 10, ORA); p.set(7, 9, LGR)
    elif name == "pancakes":
        plate()
        for y in (11, 9, 7):
            p.ellipse(8, y, 5, 1.5, TAN); p.line(4, y + 1, 12, y + 1, BR)
        p.rect(7, 5, 9, 6, YEL)
    elif name == "pumpkin pie":
        plate(); p.ellipse(8, 10, 6, 3, ORA); p.ellipse(8, 10, 6, 3, TAN)
        p.ellipse(8, 9.5, 4.5, 2, ORA); p.set(8, 8, WHITE)
    elif name == "fish stew":
        p.ellipse(8, 10, 7, 4.5, BLU); p.ellipse(8, 8, 6, 2.5, ORA); p.set(6, 7, LGR); p.set(10, 8, WHITE)
        p.line(5, 3, 5, 5, LG); p.line(9, 2, 9, 5, LG)
    elif name == "corn bread":
        p.rect(3, 6, 12, 12, YEL); p.rect(3, 6, 12, 7, ORA)
        for x, y in ((5, 9), (8, 10), (10, 8)):
            p.set(x, y, ORA)
    elif name == "persimmon pudding":
        plate(); p.ellipse(8, 9, 5, 3, ORA); p.ellipse(8, 8, 4, 1.5, BR); p.set(8, 6, WHITE); p.set(9, 6, WHITE)
    elif name == "pawpaw bread":
        p.rect(3, 7, 12, 13, TAN); p.ellipse(7.5, 7, 4.5, 2.5, BR); p.set(5, 10, LGR); p.set(9, 11, YEL)
    elif name == "moon pie":
        p.disc(8, 8, 6, TAN); p.disc(8, 8, 4.5, DBR); p.disc(9, 7, 2.5, YEL); p.disc(10, 6, 2, DBR)
    elif name == "egg":
        p.ellipse(8, 9, 4, 5, WHITE); p.set(6, 7, WHITE); p.ellipse(9, 11, 2, 2, TAN)
    elif name == "large egg":
        p.ellipse(8, 9, 5, 6.5, TAN); p.set(6, 6, WHITE); p.ellipse(9, 11, 2.5, 3, BR)
    elif name == "milk":
        p.rect(4, 5, 11, 14, WHITE); p.rect(5, 2, 10, 5, WHITE); p.rect(4, 8, 11, 10, BLU); p.rect(6, 1, 9, 2, BLU)
    elif name == "flour":
        p.ellipse(8, 10, 5.5, 4.5, WHITE); p.rect(5, 3, 10, 6, WHITE); p.rect(5, 6, 10, 6, TAN)
        p.disc(8, 10, 1.8, YEL)
    elif name == "pickles":
        p.rect(4, 5, 11, 14, LG); p.rect(4, 3, 11, 4, RED); p.ellipse(7, 10, 1.5, 3, DGR); p.ellipse(10, 10, 1.5, 3, LGR)
    elif name == "jam":
        p.rect(4, 5, 11, 14, LG); p.rect(4, 3, 11, 4, YEL); p.rect(5, 8, 10, 13, RED); p.rect(6, 9, 9, 10, WHITE)
    elif name == "wine":
        p.rect(6, 5, 9, 14, PUR); p.rect(7, 1, 8, 5, PUR); p.rect(6, 9, 9, 11, WHITE); p.set(7, 1, RED)
    elif name == "juice":
        p.rect(4, 5, 11, 14, ORA); p.rect(5, 2, 10, 5, ORA); p.rect(4, 8, 11, 10, WHITE); p.disc(8, 12, 1.5, LGR)
    elif name == "pig pellets":
        p.ellipse(8, 10, 5.5, 4.5, BR); p.rect(5, 3, 10, 6, BR)
        for x, y in ((6, 9), (9, 10), (8, 12)):
            p.set(x, y, LGR)
    elif name == "veggie treat":
        p.line(4, 13, 12, 3, ORA); p.line(5, 13, 13, 3, ORA); p.line(4, 12, 12, 2, ORA)
        p.line(12, 3, 14, 1, LGR); p.line(12, 3, 15, 3, LGR)
    else:
        return None
    return done(p)


def craft(name):
    p = new()
    if name == "sprinkler":
        p.ellipse(8, 12, 5.5, 2.5, DG); p.rect(7, 5, 9, 12, ORA); p.rect(5, 4, 11, 5, LG); p.set(3, 3, BLU); p.set(13, 3, BLU)
    elif name == "quality sprinkler":
        p.ellipse(8, 12, 5.5, 2.5, DG); p.rect(7, 5, 9, 12, YEL); p.rect(4, 4, 12, 5, LG)
        for x, y in ((2, 3), (14, 3), (8, 1), (2, 7), (14, 7)):
            p.set(x, y, BLU)
    elif name == "scarecrow":
        p.line(8, 6, 8, 15, BR); p.line(2, 8, 14, 8, BR); p.disc(8, 4, 2.5, TAN); p.rect(5, 1, 11, 2, DBR)
        p.rect(6, 7, 10, 11, RED)
    elif name == "chest":
        p.rect(2, 5, 13, 13, BR); p.rect(2, 5, 13, 7, DBR); p.rect(7, 7, 8, 9, YEL); p.line(2, 10, 13, 10, DBR)
    elif name == "fertilizer":
        p.ellipse(8, 10, 5.5, 4.5, TAN); p.rect(5, 3, 10, 6, TAN); p.rect(5, 6, 10, 6, BR); p.line(6, 10, 10, 10, LGR)
        p.line(8, 8, 8, 12, LGR)
    elif name == "jar":
        p.rect(4, 5, 11, 14, LG); p.rect(4, 3, 11, 4, YEL); p.rect(5, 7, 10, 13, WHITE); p.set(6, 8, LG)
    elif name == "keg":
        p.ellipse(8, 9, 5.5, 6, BR)
        for y in (5, 9, 13):
            p.line(3, y, 13, y, DG)
        p.rect(12, 9, 14, 10, LG)
    elif name == "furnace":
        p.ellipse(8, 10, 6, 5, DG); p.ellipse(8, 8, 5, 4, LG); p.rect(6, 10, 10, 13, OUT); p.rect(7, 11, 9, 13, ORA)
        p.rect(7, 1, 9, 4, DG)
    elif name.endswith("sapling"):
        c = {"cherry": RED, "peach": ORA, "apple": RED, "pawpaw": LGR, "persimmon": ORA, "kentucky": BR, "grafted": LGR}[name.split()[0]]
        p.rect(5, 12, 10, 15, BR); p.line(8, 12, 8, 6, DBR); p.ellipse(8, 5, 4, 3, LGR)
        p.disc(6, 5, 1.2, c); p.disc(10, 4, 1.2, c if name not in ("apple sapling", "persimmon sapling") else YEL)
        if name.startswith("kentucky"):
            p.line(4, 3, 7, 1, DBR); p.line(9, 2, 12, 1, DBR)
    elif name == "bouquet":
        for (x, y, c) in ((5, 5, PNK), (10, 4, YEL), (8, 7, RED), (4, 8, YEL), (11, 8, PNK)):
            p.disc(x, y, 2, c)
        p.line(8, 9, 8, 14, LGR); p.line(8, 10, 5, 14, LGR); p.line(8, 10, 11, 14, LGR); p.rect(6, 11, 10, 12, WHITE)
    else:
        return None
    return done(p)


def make(name, kind, season=None, crop_pics=None):
    """The icon for an item, or None to keep what items.py drew."""
    if name.endswith(" seeds") and crop_pics is not None:
        base = name[:-6]
        return seed_packet(base, season or "spring", crop_pics.get(base))
    if name in FISH:
        return fish(name)
    if name in GEMS:
        return gem(*GEMS[name])
    if name in ("copper ore", "iron ore", "gold ore"):
        return ore({"copper ore": ORA, "iron ore": TAN, "gold ore": YEL}[name])
    if name in ("copper bar", "iron bar", "gold bar"):
        return bar({"copper bar": ORA, "iron bar": LG, "gold bar": YEL}[name],
                   {"copper bar": TAN, "iron bar": WHITE, "gold bar": WHITE}[name])
    for fn in (crop, misc, forage, food, craft):
        p = fn(name)
        if p is not None:
            return p
    return None
