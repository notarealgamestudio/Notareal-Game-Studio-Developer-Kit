"""Lakewood Daydream: pixel art definitions (tiles, metatiles, sprites, palettes, font).

Everything is drawn with characters. Background characters name both a palette and a colour index, so a 16x16
metatile can mix palettes per 8x8 quadrant (the Game Boy Color allows one palette per 8x8 tile).
"""
import re
from pathlib import Path

# ----------------------------------------------------------------------------------------------- palettes
# BG palettes 0-6 are the world, 7 is the UI (dialogue, HUD, phone).
BG_PALS = [
    ("NATURE", "gGdt", [(17, 26, 10), (9, 19, 7), (3, 10, 5), (9, 6, 3)]),
    ("STREET", "wakq", [(25, 25, 23), (12, 12, 14), (5, 5, 7), (17, 26, 10)]),
    ("WATER", "lbBp", [(22, 28, 31), (8, 16, 28), (3, 7, 18), (17, 26, 10)]),
    ("HOUSE", "crRx", [(29, 27, 21), (25, 9, 6), (13, 4, 3), (4, 3, 4)]),
    ("CITY", "emMv", [(26, 26, 24), (13, 15, 19), (6, 7, 10), (15, 23, 31)]),
    ("SHOP", "fToK", [(30, 29, 22), (3, 20, 20), (31, 17, 4), (5, 3, 3)]),
    ("INSIDE", "hnWD", [(30, 29, 23), (17, 27, 21), (20, 12, 5), (6, 4, 3)]),
    ("UI", "0123", [(2, 3, 8), (12, 13, 17), (31, 27, 6), (31, 31, 31)]),
]
PIP_PAL = [(1, 5, 2), (4, 13, 5), (10, 27, 10), (21, 31, 18)]
NIGHT_TINT = None

CHAR = {}
for pi, (_, chars, _) in enumerate(BG_PALS):
    for ci, ch in enumerate(chars):
        if pi < 7:
            assert ch not in CHAR, ch
            CHAR[ch] = (pi, ci)

# sprite palettes: index 0 is transparent
SPR_PALS = [
    ("AUSTIN", [(5, 3, 2), (21, 12, 6), (31, 27, 4)]),
    ("STEVE", [(3, 2, 3), (25, 17, 11), (16, 6, 22)]),
    ("PED_A", [(4, 3, 3), (27, 20, 14), (3, 20, 20)]),
    ("PED_B", [(4, 3, 3), (15, 9, 5), (31, 11, 19)]),
    ("COP", [(2, 2, 4), (24, 16, 10), (5, 8, 20)]),
    ("SAFFRON", [(3, 2, 2), (22, 14, 8), (30, 15, 3)]),
    ("CAR_A", [(3, 3, 4), (20, 26, 31), (28, 5, 4)]),
    ("CAR_B", [(3, 3, 4), (20, 26, 31), (6, 11, 28)]),
]


def rows16(text):
    rows = [r for r in text.strip("\n").split("\n")]
    rows = [r.strip() for r in rows]
    for r in rows:
        assert len(r) == 16, (len(r), r)
    assert len(rows) == 16, len(rows)
    return rows


def fill(ch):
    return [ch * 16 for _ in range(16)]


def stamp(base, x, y, art):
    b = [list(r) for r in base]
    for dy, row in enumerate(art):
        for dx, ch in enumerate(row):
            if ch != " " and 0 <= y + dy < len(b) and 0 <= x + dx < len(b[0]):
                b[y + dy][x + dx] = ch
    return ["".join(r) for r in b]


def speckle(base, ch, seed, n):
    b = [list(r) for r in base]
    s = seed
    for _ in range(n):
        s = (s * 1103515245 + 12345) & 0x7FFFFFFF
        x = (s >> 8) % 16
        s = (s * 1103515245 + 12345) & 0x7FFFFFFF
        y = (s >> 8) % 16
        b[y][x] = ch
    return ["".join(r) for r in b]


def hflip(rows):
    return [r[::-1] for r in rows]


def rot_cw(rows):
    h, w = len(rows), len(rows[0])
    return ["".join(rows[h - 1 - y][x] for y in range(h)) for x in range(w)]


# ----------------------------------------------------------------------------------------------- tiny sign font
SMALL = {
    "A": [".x.", "x.x", "xxx", "x.x", "x.x"], "B": ["xx.", "x.x", "xx.", "x.x", "xx."],
    "C": [".xx", "x..", "x..", "x..", ".xx"], "D": ["xx.", "x.x", "x.x", "x.x", "xx."],
    "E": ["xxx", "x..", "xx.", "x..", "xxx"], "F": ["xxx", "x..", "xx.", "x..", "x.."],
    "G": [".xx", "x..", "x.x", "x.x", ".xx"], "H": ["x.x", "x.x", "xxx", "x.x", "x.x"],
    "I": ["x", "x", "x", "x", "x"], "K": ["x.x", "x.x", "xx.", "x.x", "x.x"], "L": ["x..", "x..", "x..", "x..", "xxx"],
    "M": ["x...x", "xx.xx", "x.x.x", "x...x", "x...x"], "N": ["x..x", "xx.x", "x.xx", "x..x", "x..x"],
    "O": [".x.", "x.x", "x.x", "x.x", ".x."], "P": ["xx.", "x.x", "xx.", "x..", "x.."],
    "R": ["xx.", "x.x", "xx.", "x.x", "x.x"], "S": [".xx", "x..", ".x.", "..x", "xx."],
    "T": ["xxx", ".x.", ".x.", ".x.", ".x."], "U": ["x.x", "x.x", "x.x", "x.x", "xxx"],
    "V": ["x.x", "x.x", "x.x", "x.x", ".x."], "W": ["x...x", "x...x", "x.x.x", "xx.xx", "x...x"],
    "Y": ["x.x", "x.x", ".x.", ".x.", ".x."], "$": [".xx", "xx.", ".x.", ".xx", "xx."],
    "Q": [".x.", "x.x", "x.x", "xxx", ".xx"],
    "X": ["x.x", "x.x", ".x.", "x.x", "x.x"],
}


def sign_text(base, x, y, text, ink):
    for ch in text:
        if ch == " ":
            x += 2
            continue
        g = SMALL[ch]
        base = stamp(base, x, y, [r.replace("x", ink).replace(".", " ") for r in g])
        x += len(g[0]) + 1
    return base


def text_width(text):
    return sum(2 if c == " " else len(SMALL[c][0]) + 1 for c in text) - 1


# ----------------------------------------------------------------------------------------------- metatiles
# flags
F_SOLID, F_WATER, F_ROAD, F_WALK, F_DOOR, F_USE = 1, 2, 4, 8, 16, 32
# lane direction in bits 6-7 for road tiles: 0 E, 1 W, 2 N, 3 S; intersections have F_ROAD and no lane (bit 5 used)
LANE_E, LANE_W, LANE_N, LANE_S, LANE_X = 0x00, 0x40, 0x80, 0xC0, 0x20

META = []          # (name, rows, flags)
META_ID = {}


def meta(name, rows, flags):
    META_ID[name] = len(META)
    META.append((name, rows, flags))


GRASS = speckle(speckle(fill("g"), "G", 7, 14), "G", 99, 6)
meta("grass", GRASS, F_WALK)
meta("grass2", stamp(GRASS, 0, 0, ["", "  t      ", " ttt   ", "  t       t", "         ttt", "          t"]), F_WALK)
FIR = rows16("""
gggggggddggggggg
ggggggdGGdgggggg
gggggdGGGGdggggg
ggggdGGdGGGdgggg
gggggdGGGGdggggg
ggggdGGGGdGdgggg
gggdGGdGGGGGdggg
ggggdGGGGGGdgggg
gggdGGGGdGGGdggg
ggdGGdGGGGGGGdgg
gdGGGGGGGGdGGGdg
ggdddGGGGGGdddgg
gggggddttddggggg
ggggggGttGgggggg
gggggGGttGGggggg
gggggggggggggggg
""")
meta("tree", FIR, F_SOLID)
BUSH = rows16("""
gggggggggggggggg
gggggggggggggggg
gggggdddddgggggg
ggggdGGGGGddgggg
gggdGGGdGGGGdggg
ggdGGGGGGGdGGdgg
ggdGdGGGGGGGGdgg
ggdGGGGGdGGGGdgg
gggdGGGGGGGGdggg
ggggddGGGGddgggg
ggggggddddgggggg
gggggggggggggggg
gggggGgggggggggg
gggggggggggGgggg
gggggggggggggggg
gggggggggggggggg
""")
meta("bush", BUSH, F_SOLID)
meta("flowers", stamp(GRASS, 0, 0, ["", "  t   t", " ttt ttt", "  t   t", "", "", "      t   t", "     ttt ttt", "      t   t"]), F_WALK)

WALKW = [("w" * 15 + "k") if y < 15 else "k" * 16 for y in range(16)]
SIDEWALK = rows16("""
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
wwwwwwwwwwwwwwwk
kkkkkkkkkkkkkkkk
""")
meta("sidewalk", SIDEWALK, F_WALK)
ASPH = speckle(fill("a"), "k", 3, 10)
meta("road_x", ASPH, F_ROAD | LANE_X | F_WALK)
DASH_BOTTOM = stamp(ASPH, 0, 15, ["wwww    wwww    "])
DASH_TOP = stamp(ASPH, 0, 0, ["wwww    wwww    "])
meta("road_w", DASH_BOTTOM, F_ROAD | LANE_W | F_WALK)      # upper lane of an E-W road, westbound
meta("road_e", DASH_TOP, F_ROAD | LANE_E | F_WALK)         # lower lane, eastbound
DASH_RIGHT = ["".join(("w" if (y % 8) < 4 and x == 15 else c) for x, c in enumerate(r)) for y, r in enumerate(ASPH)]
DASH_LEFT = ["".join(("w" if (y % 8) < 4 and x == 0 else c) for x, c in enumerate(r)) for y, r in enumerate(ASPH)]
meta("road_s", DASH_RIGHT, F_ROAD | LANE_S | F_WALK)       # left lane of a N-S road, southbound
meta("road_n", DASH_LEFT, F_ROAD | LANE_N | F_WALK)        # right lane, northbound
CROSS_H = ["".join("w" if (x % 4) < 2 and 2 <= y <= 13 else c for x, c in enumerate(r)) for y, r in enumerate(ASPH)]
meta("cross_h", CROSS_H, F_ROAD | LANE_X | F_WALK)
meta("cross_v", rot_cw(CROSS_H), F_ROAD | LANE_X | F_WALK)
PARK = stamp(ASPH, 0, 0, ["w", "w", "w", "w", "w", "w", "w", "w", "w", "w", "w", "w", "w", "w", "w", "w"])
meta("parking", PARK, F_WALK | F_ROAD | LANE_X)

WATER = speckle(speckle(fill("b"), "l", 11, 8), "B", 5, 10)
meta("water", WATER, F_WATER | F_SOLID)
SHORE = stamp(WATER, 0, 0, ["pppppppppppppppp", "pppppppppppppppp", "pppppppppppppppp", "lppplpplpppplppl", "llllllllllllllll"])
meta("shore_n", SHORE, F_WATER | F_SOLID)
meta("shore_s", SHORE[::-1], F_WATER | F_SOLID)
meta("shore_w", rot_cw(SHORE[::-1]), F_WATER | F_SOLID)
meta("shore_e", hflip(rot_cw(SHORE[::-1])), F_WATER | F_SOLID)
CORNER = [list(r) for r in WATER]
for y in range(16):
    for x in range(16):
        if x < 4 or y < 4:
            CORNER[y][x] = "p"
        elif x == 4 or y == 4:
            CORNER[y][x] = "l"
CORNER = ["".join(r) for r in CORNER]
meta("shore_nw", CORNER, F_WATER | F_SOLID)
meta("shore_ne", hflip(CORNER), F_WATER | F_SOLID)
meta("shore_sw", CORNER[::-1], F_WATER | F_SOLID)
meta("shore_se", hflip(CORNER[::-1]), F_WATER | F_SOLID)
DOCK = rows16("""
bbbbbbbbbbbbbbbb
bbllllllllllllbb
bBccRccRccRccRBb
bBccRccRccRccRBb
bBRRRRRRRRRRRRBb
bBccRccRccRccRBb
bBccRccRccRccRBb
bBRRRRRRRRRRRRBb
bBccRccRccRccRBb
bBccRccRccRccRBb
bBRRRRRRRRRRRRBb
bBccRccRccRccRBb
bBccRccRccRccRBb
bBRRRRRRRRRRRRBb
bbllllllllllllbb
bbbbbbbbbbbbbbbb
""")

# houses: 2x2 metatiles. roof red, cream wall, door.
ROOF_L = rows16("""
RRRRRRRRRRRRRRRR
RRRRRRRrrrrrrrrr
RRRRRRrrRrrrrRrr
RRRRRrrrrrrrrrrr
RRRRrrrRrrrrRrrr
RRRrrrrrrrrrrrrr
RRrrRrrrrrRrrrrr
Rrrrrrrrrrrrrrrr
RrrrrRrrrrrRrrrr
Rrrrrrrrrrrrrrrr
RrRrrrrrrRrrrrrr
Rrrrrrrrrrrrrrrr
RrrrrrRrrrrrrRrr
RRRRRRRRRRRRRRRR
xxxxxxxxxxxxxxxx
cccccccccccccccc
""")
WALL_L = rows16("""
cccccccccccccccc
cccccccccccccccc
ccxxxxxxxxcccccc
ccxrrrxrrxcccccc
ccxrrrxrrxcccccc
ccxxxxxxxxcccccc
ccxrrrxrrxcccccc
ccxrrrxrrxcccccc
ccxxxxxxxxcccccc
cccccccccccccccc
cccccccccccccccc
cccccccccccccccc
cccccccccccccccc
cccccccccccccccc
RRRRRRRRRRRRRRRR
xxxxxxxxxxxxxxxx
""")
DOOR_R = rows16("""
cccccccccccccccc
cccccccccccccccc
cccccxxxxxxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
cccccxRRxRxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
cccccxRRRRxccccc
RRRRRxRRRRxRRRRR
xxxxxxxxxxxxxxxx
""")
meta("roof_l", ROOF_L, F_SOLID)
meta("roof_r", hflip(ROOF_L), F_SOLID)
meta("house_win", WALL_L, F_SOLID)
meta("house_door", DOOR_R, F_SOLID | F_DOOR)

# commercial building: flat roof, wall with windows, glass door
FLAT = speckle(fill("m"), "M", 21, 12)
meta("flat_roof", FLAT, F_SOLID)
FLAT_EDGE = stamp(FLAT, 0, 12, ["MMMMMMMMMMMMMMMM", "eeeeeeeeeeeeeeee", "eeeeeeeeeeeeeeee", "eeeeeeeeeeeeeeee"])
meta("roof_edge", FLAT_EDGE, F_SOLID)
OFFICE = rows16("""
eeeeeeeeeeeeeeee
eMMMMMMeeMMMMMMe
eMvvvvMeeMvvvvMe
eMvevvMeeMvevvMe
eMvvvvMeeMvvvvMe
eMvvvvMeeMvvvvMe
eMMMMMMeeMMMMMMe
eeeeeeeeeeeeeeee
eeeeeeeeeeeeeeee
eMMMMMMeeMMMMMMe
eMvvvvMeeMvvvvMe
eMvevvMeeMvevvMe
eMvvvvMeeMvvvvMe
eMMMMMMeeMMMMMMe
MMMMMMMMMMMMMMMM
kkkkkkkkkkkkkkkk
""")
OFFICE = [r for r in OFFICE[:15]] + ["MMMMMMMMMMMMMMMM"]
meta("office", OFFICE, F_SOLID)
GLASS_DOOR = rows16("""
eeeeeeeeeeeeeeee
eeeeeeeeeeeeeeee
eeeMMMMMMMMMMeee
eeeMvvvvMvvvvMee
eeeMvevvMvevvMee
eeeMvvvvMvvvvMee
eeeMvvvvMvvvvMee
eeeMvvvvMvvvvMee
eeeMvvvMMMvvvMee
eeeMvvvvMvvvvMee
eeeMvvvvMvvvvMee
eeeMvvvvMvvvvMee
eeeMvvvvMvvvvMee
eeeMvvvvMvvvvMee
MMMMMMMMMMMMMMMM
MMMMMMMMMMMMMMMM
""")
meta("glass_door", GLASS_DOOR, F_SOLID | F_DOOR)
# shop front: teal awning, window, door
AWNING = rows16("""
TTffTTffTTffTTff
TTffTTffTTffTTff
TTffTTffTTffTTff
TTffTTffTTffTTff
KTKfKTKfKTKfKTKf
KKKKKKKKKKKKKKKK
ffffffffffffffff
fKKKKKKKKKKKKKKf
fKoooooooooooooK
fKoffoffoffoffoK
fKoooooooooooooK
fKfffffffffffffK
fKoooooooooooooK
fKKKKKKKKKKKKKKf
ffffffffffffffff
KKKKKKKKKKKKKKKK
""")
meta("shop_win", AWNING, F_SOLID)
SHOP_DOOR = stamp(AWNING, 0, 6, ["ffffffffffffffff", "ffffKKKKKKKKffff", "ffffKTTTTTTKffff", "ffffKTffffTKffff",
                                 "ffffKTffffTKffff", "ffffKTTTTKTKffff", "ffffKTffffTKffff", "ffffKTTTTTTKffff",
                                 "ffffKKKKKKKKffff", "KKKKKKKKKKKKKKKK"])
meta("shop_door", SHOP_DOOR, F_SOLID | F_DOOR)


def sign(name, text, bg="T", ink="f", edge="K"):
    rows = [edge * 16] + [edge + bg * 14 + edge for _ in range(14)] + [edge * 16]
    w = text_width(text)
    rows = sign_text(rows, max(1, (16 - w) // 2), 5, text, ink)
    meta(name, rows, F_SOLID)


SIGN_N = {}


def wide_sign(prefix, text, n, bg="T", ink="f", edge="K", moon=False):
    """A sign spread over enough metatiles for its text; adds metatiles prefix0..prefix{n-1}."""
    need = text_width(text) + (13 if moon else 6)
    n = max(n, (need + 15) // 16)
    SIGN_N[prefix] = n
    W = 16 * n
    rows = [edge * W] + [edge + bg * (W - 2) + edge for _ in range(14)] + [edge * W]
    x0 = 3
    if moon:
        rows = stamp(rows, 3, 4, [" ooo ", "oo   ", "oo   ", "oo   ", " ooo "])
        x0 = 10
    w = text_width(text)
    rows = sign_text(rows, x0 + max(0, (W - x0 - 3 - w) // 2), 5, text, ink)
    for i in range(n):
        meta(f"{prefix}{i}", [r[i * 16:(i + 1) * 16] for r in rows], F_SOLID)


wide_sign("sign_ld", "QUICK MART", 3, bg="o", ink="f")
wide_sign("sign_spice", "SHARMA SPICE", 3, bg="o", ink="K")
wide_sign("sign_clinic", "CLINIC", 2, bg="f", ink="T")
wide_sign("sign_gym", "IRON LAKE GYM", 3, bg="K", ink="o")
wide_sign("sign_pd", "POLICE", 2, bg="K", ink="f")
wide_sign("sign_mall", "TOWNE CENTER", 3, bg="T", ink="f")
wide_sign("sign_mh", "MOONLIGHT HOLLER", 4, bg="K", ink="f", moon=True)
wide_sign("sign_temple", "MANDIR", 2, bg="o", ink="f")
wide_sign("sign_hosp", "HOSPITAL", 2, bg="f", ink="T")
wide_sign("sign_vane", "DR VANE", 2, bg="K", ink="f")
# Atlanta
wide_sign("sign_hotel", "HOTEL", 2, bg="K", ink="o")
wide_sign("sign_lofts", "LOFTS", 2, bg="f", ink="K")
wide_sign("sign_annex", "THE ANNEX", 2, bg="o", ink="f")
wide_sign("sign_ledger", "LEDGER", 2, bg="K", ink="f")
wide_sign("sign_airport", "AIRPORT", 2, bg="T", ink="f")
wide_sign("sign_netcafe", "NET CAFE", 2, bg="K", ink="T")
wide_sign("sign_gas", "GAS", 1, bg="o", ink="f")
wide_sign("sign_cards", "CARDS", 2, bg="K", ink="o")

FENCE = rows16("""
gggggggggggggggg
xxxxxxxxxxxxxxxx
xcxcxcxcxcxcxcxc
cxcxcxcxcxcxcxcx
xcxcxcxcxcxcxcxc
cxcxcxcxcxcxcxcx
xcxcxcxcxcxcxcxc
cxcxcxcxcxcxcxcx
xxxxxxxxxxxxxxxx
gggggggggggggggg
gggggggggggggggg
gggggggggggggggg
gggggggggggggggg
gggggggggggggggg
gggggggggggggggg
gggggggggggggggg
""".replace("g", "c"))
meta("fence", FENCE, F_SOLID)
RAIL = rows16("""
gggggggggggggggg
tttttttttttttttt
gGtggGtggGtggGtg
tttttttttttttttt
gGtggGtggGtggGtg
gGtggGtggGtggGtg
gGtggGtggGtggGtg
gGtggGtggGtggGtg
gGtggGtggGtggGtg
gGtggGtggGtggGtg
gGtggGtggGtggGtg
gGtggGtggGtggGtg
tttttttttttttttt
gGtggGtggGtggGtg
tttttttttttttttt
gggggggggggggggg
""")
meta("rail", RAIL, F_WALK)
BARRIER = rows16("""
kkkkkkkkkkkkkkkk
wwwwwwwwwwwwwwww
wkwkwkwkwkwkwkwk
wwwwwwwwwwwwwwww
kkkkkkkkkkkkkkkk
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
aaaaaaaaaaaaaaaa
""")
meta("barrier", rot_cw(BARRIER), F_SOLID)
TACO = rows16("""
gggggggggggggggg
gKKKKKKKKKKKKKKg
gKooffooffooffKg
gKooffooffooffKg
gKKKKKKKKKKKKKKg
gKffffffffffffKg
gKfKKKKKKKKKKfKg
gKfKTTTTTTTTKfKg
gKfKKKKKKKKKKfKg
gKffffffffffffKg
gKoooooooooooooK
gKKKKKKKKKKKKKKg
ggKKKgggggKKKggg
ggKfKgggggKfKggg
ggKKKgggggKKKggg
gggggggggggggggg
""".replace("g", "w"))
TACO = [r.replace("w", "f") for r in TACO]
meta("taco_truck", TACO, F_SOLID | F_USE)
STAND = rows16("""
wwwwwwwwwwwwwwww
wKKKKKKKKKKKKKKw
wKffKKffKKffKKfw
wKKKKKKKKKKKKKKw
wwKwwwwwwwwwwKww
wwKwwwwwwwwwwKww
wKKKKKKKKKKKKKKw
wKoooKTTTKoooKKw
wKoKoKTKTKoKoKKw
wKoooKTTTKoooKKw
wKKKKKKKKKKKKKKw
wKffffffffffffKw
wKffffffffffffKw
wKKKKKKKKKKKKKKw
wwKwwwwwwwwwwKww
wwwwwwwwwwwwwwww
""".replace("w", "f"))
meta("produce_stand", STAND, F_SOLID | F_USE)
GATE = stamp(fill("c"), 0, 0, ["xxxxxxxxxxxxxxxx", "xrrrrrrrrrrrrrrx", "xrccccccccccccrx", "xrrrrrrrrrrrrrrx",
                                "xxxxxxxxxxxxxxxx", "  x          x  ", "  x          x  "])
GATE = [r.replace(" ", "c") for r in GATE]
meta("base_gate", GATE, F_SOLID | F_USE)
HYDRANT = stamp(SIDEWALK, 5, 4, [" rrrr ", "rRRRRr", " rrrr ", " rRRr ", " rrrr ", "RRRRRR"])
# hydrant needs HOUSE palette in one quadrant: keep it within quadrant (0..7, 0..7)? Use sidewalk + bench instead.
BENCH = stamp(SIDEWALK, 2, 5, ["kkkkkkkkkkkk", "wwwwwwwwwwww", "kkkkkkkkkkkk", "wwwwwwwwwwww", "kkkkkkkkkkkk",
                               "kw        wk"])
meta("bench", BENCH, F_SOLID | F_USE)
LAMP = stamp(SIDEWALK, 6, 1, ["kkkk", "kwwk", "kkkk", " kk ", " kk ", " kk ", " kk ", " kk ", " kk ", " kk ", "kkkk"])
meta("lamp", LAMP, F_SOLID)
CAMPOLE = stamp(SIDEWALK, 4, 0, ["kkkkkkk", "kawwwak", "kawkwak", "kkkkkkk", "   kk", "   kk", "   kk", "   kk", "   kk",
                                   "   kk", "   kk", "   kk", "  kkkk"])
CAMPOLE = [r.replace(" ", "w") for r in CAMPOLE]
meta("cam_pole", CAMPOLE, F_SOLID | F_USE)
BUS = stamp(SIDEWALK, 1, 1, ["kkkkkkkkkkkkkk", "kaaaaaaaaaaaak", "kawwwwwwwwwwak", "kaaaaaaaaaaaak", "k            k",
                             "k            k", "k            k", "kkkkkkkkkkkkkk"])
meta("bus_stop", BUS, F_SOLID | F_USE)
SAND = speckle(fill("p"), "l", 41, 4)

# ---- interiors (INSIDE palette, with CITY / SHOP for a few props)
FLOOR = ["".join("h" if ((x // 8) + (y // 8)) % 2 == 0 else "n" for x in range(16)) for y in range(16)]
meta("floor", FLOOR, F_WALK)
WOOD = ["".join("D" if (x == 0 or (y % 4 == 3)) else "W" for x in range(16)) for y in range(16)]
WOOD = [r if y % 8 < 4 else r[8:] + r[:8] for y, r in enumerate(WOOD)]
meta("wood_floor", WOOD, F_WALK)
IWALL = rows16("""
DDDDDDDDDDDDDDDD
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hnhhhhhhhnhhhhhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hhhhhnhhhhhhhhnh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hhnhhhhhhhhnhhhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
WWWWWWWWWWWWWWWW
WWWWWWWWWWWWWWWW
DDDDDDDDDDDDDDDD
DDDDDDDDDDDDDDDD
""")
meta("iwall", IWALL, F_SOLID)
COUNTER = rows16("""
DDDDDDDDDDDDDDDD
WWWWWWWWWWWWWWWW
WWWWWWWWWWWWWWWW
DDDDDDDDDDDDDDDD
nnnnnnnnnnnnnnnn
nDnnnnnDnnnnnnDn
nnnnnnnnnnnnnnnn
nnnnnnnnnnnnnnnn
nnnnnDnnnnnnnnnn
nnnnnnnnnnnnnDnn
nnnnnnnnnnnnnnnn
DDDDDDDDDDDDDDDD
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
""")
meta("counter", COUNTER, F_SOLID | F_USE)
REGISTER = stamp(COUNTER, 3, 0, [" DDDDDDDD ", "DnnnnnnnnD", "DnhhhhhhnD", "DDDDDDDDDD"])
meta("register", REGISTER, F_SOLID | F_USE)
SHELF = rows16("""
DDDDDDDDDDDDDDDD
DWWWWWWWWWWWWWWD
DnnhhnnhhWWnnhhD
DnnhhnnhhWWnnhhD
DDDDDDDDDDDDDDDD
DWWWWWWWWWWWWWWD
DhhWWnnhhnnWWhhD
DhhWWnnhhnnWWhhD
DDDDDDDDDDDDDDDD
DWWWWWWWWWWWWWWD
DnnhhWWnnhhnnhhD
DnnhhWWnnhhnnhhD
DDDDDDDDDDDDDDDD
DhhhhhhhhhhhhhhD
DDhDDDDDDDDDDhDD
hhhhhhhhhhhhhhhh
""")
meta("shelf", SHELF, F_SOLID | F_USE)
CRATE = rows16("""
hhhhhhhhhhhhhhhh
hDDDDDDDDDDDDDDh
hDWWWWWWWWWWWWDh
hDWnnWnnWnnWnnDh
hDWnnWnnWnnWnnDh
hDWWWWWWWWWWWWDh
hDWnnWDDWnnWDDDh
hDWnnWDDWnnWDDDh
hDWWWWWWWWWWWWDh
hDDDDDDDDDDDDDDh
hDWWDhhhhhhDWWDh
hDWWDhDDDDhDWWDh
hDWWDhDhhDhDWWDh
hDDDDhDDDDhDDDDh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
""")
meta("mh_crate", CRATE, F_SOLID | F_USE)
FRIDGE = rows16("""
DDDDDDDDDDDDDDDD
DnnnnnnnnnnnnnnD
DnhhhhhnDhhhhhnD
DnhWWhhnDhWWhhnD
DnhhhhhnDhhhhhnD
DnhhWWhnDhhWWhnD
DnhhhhhnDhhhhhnD
DnnnnnnnDnnnnnnD
DnhhhhhnDhhhhhnD
DnhhWWhnDhWWhhnD
DnhhhhhnDhhhhhnD
DnhWWhhnDhhWWhnD
DnhhhhhnDhhhhhnD
DnnnnnnnnnnnnnnD
DDDDDDDDDDDDDDDD
hhhhhhhhhhhhhhhh
""")
meta("fridge", FRIDGE, F_SOLID | F_USE)
MAT = stamp(FLOOR, 2, 4, ["DDDDDDDDDDDD", "DWWWWWWWWWWD", "DWDWDWDWDWWD", "DWWWWWWWWWWD", "DDDDDDDDDDDD"])
meta("exit_mat", MAT, F_WALK | F_DOOR)
BED = rows16("""
DDDDDDDDDDDDDDDD
DhhhhhhhhhhhhhhD
DhnnnnhhhhnnnnhD
DhnnnnhhhhnnnnhD
DhhhhhhhhhhhhhhD
DDDDDDDDDDDDDDDD
DWWWWWWWWWWWWWWD
DWnnWWWnnWWWnnWD
DWWWWWWWWWWWWWWD
DWWWnnWWWWnnWWWD
DWWWWWWWWWWWWWWD
DWnnWWWnnWWWnnWD
DWWWWWWWWWWWWWWD
DDDDDDDDDDDDDDDD
DhDhhhhhhhhhhDhD
hhhhhhhhhhhhhhhh
""")
meta("bed", BED, F_SOLID | F_USE)
TABLE = stamp(WOOD, 1, 3, ["DDDDDDDDDDDDDD", "DnnnnnnnnnnnnD", "DnhhhhhhhhhhnD", "DnhhhhhhhhhhnD",
                           "DnnnnnnnnnnnnD", "DDDDDDDDDDDDDD", " D          D ", " D          D "])
meta("table", TABLE, F_SOLID | F_USE)
PLANT = stamp(FLOOR, 3, 1, ["  nn nn  ", " nDnnDnn ", "nnDnnnDnn", " nnnDnnn ", "  nnnnn  ", "   DDD   ", "  DWWWD  ",
                            "  DWWWD  ", "  DWWWD  ", "   DDD   "])
meta("plant", PLANT, F_SOLID | F_USE)
EXAM = stamp(FLOOR, 1, 2, ["DDDDDDDDDDDDDD", "DhhhhhhhhhhhhD", "DhhhhhhhhhhhhD", "DnnnnnnnnnnnnD", "DnnnnnnnnnnnnD",
                           "DnnnnnnnnnnnnD", "DnnnnnnnnnnnnD", "DnnnnnnnnnnnnD", "DDDDDDDDDDDDDD", " D          D "])
meta("exam_bed", EXAM, F_SOLID | F_USE)
WEIGHTS = stamp(WOOD, 0, 4, ["DD          DD", "DD          DD", "DDDDDDDDDDDDDD", "DD          DD", "DD          DD"])
WEIGHTS = stamp(WEIGHTS, 3, 10, ["DnnnnnnnD", "DnnnnnnnD", "DDDDDDDDD"])
meta("weights", WEIGHTS, F_SOLID | F_USE)
SPICE = rows16("""
DDDDDDDDDDDDDDDD
DWWWWWWWWWWWWWWD
DWnDWhDWnDWhDWWD
DWDDWDDWDDWDDWWD
DDDDDDDDDDDDDDDD
DWWWWWWWWWWWWWWD
DWhDWnDWhDWnDWWD
DWDDWDDWDDWDDWWD
DDDDDDDDDDDDDDDD
DWWWWWWWWWWWWWWD
DWnDWhDWnDWhDWWD
DWDDWDDWDDWDDWWD
DDDDDDDDDDDDDDDD
DhhhhhhhhhhhhhhD
DDhDDDDDDDDDDhDD
hhhhhhhhhhhhhhhh
""")
meta("spice_shelf", SPICE, F_SOLID | F_USE)
TV = stamp(IWALL, 3, 2, ["DDDDDDDDDD", "DnnnnnnnnD", "DnhhhhhhnD", "DnhhnnhhnD", "DnhhhhhhnD", "DnnnnnnnnD",
                         "DDDDDDDDDD", "    DD    "])
meta("wall_tv", TV, F_SOLID | F_USE)
DESK = stamp(WOOD, 0, 2, ["DDDDDDDDDDDDDDDD", "WWWWWWWWWWWWWWWW", "WWWDDDDWWWWWWWWW", "WWWDnnDWWWWWWWWW",
                          "WWWDDDDWWWWWWWWW", "DDDDDDDDDDDDDDDD", "D              D", "D              D"])
DESK = [r.replace(" ", "W") for r in DESK]
meta("desk", DESK, F_SOLID | F_USE)
VOID = fill("D")
meta("void", VOID, F_SOLID)
ALTAR = stamp(WOOD, 2, 1, ["  WWWWWWWW  ", " WhhhhhhhhW ", "WhhhnnnnhhhW", "WhhnnWWnnhhW", "WhhhnnnnhhhW", "WhhhhhhhhhhW",
                           "WWWWWWWWWWWW", "DDDDDDDDDDDD", "D          D"])
ALTAR = [r.replace(" ", "W") for r in ALTAR]
meta("altar", ALTAR, F_SOLID | F_USE)
COUCH = rows16("""
hhhhhhhhhhhhhhhh
hhDDDDDDDDDDDDhh
hDWWWWWWWWWWWWDh
hDWnnnnnnnnnnWDh
hDWnnnnnnnnnnWDh
hDWWWWWWWWWWWWDh
DWWWWWWWWWWWWWWD
DWnnWnnnnnnnnWWD
DWnnWnnnnnnnnWWD
DWnnWnnnnnnnnWWD
DWWWWWWWWWWWWWWD
DWWWWWWWWWWWWWWD
DDDDDDDDDDDDDDDD
hDhhhhhhhhhhhhDh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
""")
meta("couch", COUCH, F_SOLID | F_USE)
CHAIR = rows16("""
hhhhhhhhhhhhhhhh
hhhhDDDDDDDDhhhh
hhhDWWWWWWWWDhhh
hhhDWnnnnnnWDhhh
hhDDWnnnnnnWDDhh
hDWWDWWWWWWDWWDh
hDWnDnnnnnnDnWDh
hDWnDnnnnnnDnWDh
hDWWDWWWWWWDWWDh
hDDDDDDDDDDDDDDh
hhDhhhhhhhhhhDhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
hhhhhhhhhhhhhhhh
""")
meta("armchair", CHAIR, F_SOLID)
EYE = stamp(IWALL, 2, 1, ["DDDDDDDDDDDD", "DhhhhhhhhhhD", "DhhhDDDDhhhD", "DhhDnnnnDhhD", "DhDnnDDnnDhD", "DhhDnnnnDhhD",
                          "DhhhDDDDhhhD", "DhhhhhhhhhhD", "DDDDDDDDDDDD"])
meta("painting", EYE, F_SOLID | F_USE)

# ---- endgame: the estate-sale canvas (one palette per 8x8 quadrant: SHOP), the throne on the Set (HOUSE),
# stage lights in the Set's rigging (CITY)
CANVAS_W = rows16("""
KKKKKKKKKKKKKKKK
KffooooofffTTTfK
KfooooooffTTTTfK
KffoooffKfTTTTfK
KfffffKKKKfffffK
KfoffKfffKffofK.
KfoffKKfKKffofKK
KfffffKKKfffffKK
KfffKKKKKKKKfffK
KffKffffKffffKfK
KfKfffffKfffffKK
KTTTffffKffffooK
KTTTfffKfKfffooK
KTTffffKfffKffoK
KfffffKffffKfffK
KKKKKKKKKKKKKKKK
""".replace(".", "K"))
meta("canvas", CANVAS_W, F_SOLID | F_USE)
THRONE = rows16("""
cccccxxxxxxccccc
ccccxrrrrrrxcccc
cccxrRrrrrRrxccc
cccxrrRrrRrrxccc
cccxrrrRRrrrxccc
cccxrrrrrrrrxccc
ccxxrrrrrrrrxxcc
cxRxrrrrrrrrxRxc
cxRxxxxxxxxxxRxc
cxRrrrrrrrrrrRxc
cxRRRRRRRRRRRRxc
cxRxccccccccxRxc
cxRxccccccccxRxc
cxxxccccccccxxxc
cxccccccccccccxc
cccccccccccccccc
""")
meta("throne", THRONE, F_SOLID | F_USE)
LIGHT = rows16("""
MMMMMMMMMMMMMMMM
mmmmmmmmmmmmmmmm
MMMMMMMMMMMMMMMM
mmmmmMMMMMMmmmmm
mmmmMeeeeeeMmmmm
mmmmMeeeeeeMmmmm
mmmmmMMMMMMmmmmm
mmmmmmeeeemmmmmm
mmmmmeeeeeemmmmm
mmmmeeeeeeeemmmm
mmmeeeeeeeeeemmm
mmeeeeeeeeeeeemm
meeeeeeeeeeeeeem
MMMMMMMMMMMMMMMM
mmmmmmmmmmmmmmmm
MMMMMMMMMMMMMMMM
""")
meta("stage_light", LIGHT, F_SOLID)

# ---- final edit: arcade cabinet (CITY palette), crane claw machine and gas pump (SHOP palette)
ARCADE = rows16("""
MMMMMMMMMMMMMMMM
MvvvvvvvvvvvvvvM
MvMMMMMMMMMMMMvM
MvMeeemmmmeeeMvM
MvMemmmvvmmmeMvM
MvMmmvvvvvvmmMvM
MvMMMMMMMMMMMMvM
MMMMMMMMMMMMMMMM
MmmmmmmmmmmmmmmM
MmMMmmmmmmeemmmM
MmMMmmmmmmeemmmM
MmmmmmmmmmmmmmmM
MMMMMMMMMMMMMMMM
MmmmmmmmmmmmmmmM
MmmmmmmmmmmmmmmM
MMMMMMMMMMMMMMMM
""")
meta("arcade", ARCADE, F_SOLID | F_USE)
CLAW = rows16("""
KKKKKKKKKKKKKKKK
KooooooooooooooK
KKKKKKKKKKKKKKKK
KffffffKfffffffK
KfffffKKKffffffK
KffffffKfffffffK
KfffffKfKffffffK
KffffffffffffffK
KfoTfToffoTfoTfK
KToTofTTfoToTofK
KKKKKKKKKKKKKKKK
KooooooooooooooK
KooKKooooooTTooK
KooKKooooooTTooK
KooooooooooooooK
KKKKKKKKKKKKKKKK
""")
meta("claw", CLAW, F_SOLID | F_USE)
PUMP = rows16("""
................
....KKKKKKKK....
....KooooooK....
....KoKKKKoK....
....KoKffKoKKK..
....KoKKKKoK.K..
....KooooooK.K..
....KoooooOK.K..
....KooooooK.K..
....KoTTTToK.K..
....KoTTTToKKK..
....KooooooK....
....KooooooK....
...KKKKKKKKKK...
................
................
""".replace("O", "o").replace(".", "f"))
meta("gas_pump", PUMP, F_SOLID | F_USE)
RUG = ["".join("W" if x in (0, 15) or y in (0, 15) else ("n" if (x + y) % 4 == 0 else "h") for x in range(16)) for y in range(16)]
meta("rug", RUG, F_WALK)


# ----------------------------------------------------------------------------------------------- sprites
# 16x16 people: '.' clear, 'o' outline/hair, 's' skin, 'c' clothes.
PERSON_DOWN = rows16("""
.....oooooo.....
....oooooooo....
...oooooooooo...
...oossssssoo...
...ossssssssoo..
...osossssosso..
...ossossosssoo.
....ossssssso...
.....ossssso....
....occcccco....
...occcccccco...
..oscccccccsoo..
..osocccccoso...
....occccccoo...
....oooooooo....
....oo....oo....
""")
PERSON_DOWN2 = PERSON_DOWN[:14] + ["....oo....oo....", "....oo..........", ]
PERSON_DOWN2 = PERSON_DOWN[:14] + ["....oo.....o....", "....oo..........", ]
PERSON_DOWN2 = [r for r in PERSON_DOWN2[:16]]
PERSON_UP = rows16("""
.....oooooo.....
....oooooooo....
...oooooooooo...
...oooooooooo...
...oooooooooo...
..soooooooooos..
...oooooooooo...
....oooooooo....
.....ossssso....
....occcccco....
...occcccccco...
..oscccccccsoo..
..osocccccoso...
....occccccoo...
....oooooooo....
....oo....oo....
""")
PERSON_UP2 = PERSON_UP[:14] + ["....o.....oo....", "..........oo...."]
PERSON_SIDE = rows16("""
.....ooooooo....
....ooooooooo...
...ooooooooooo..
...ooooosssso...
...oooossssss...
...ooosssosss...
...ooossssssso..
....oossssss....
.....osssss.....
.....occccco....
....occcccco....
....occcssco....
....occcssco....
....occccco.....
.....ooooo......
.....oo..oo.....
""")
PERSON_SIDE2 = PERSON_SIDE[:14] + ["....oo....oo....", "...oo......oo..."]

# heavyset build (Samurai): wider body and belly, beard in the hair colour
BIG_DOWN = rows16("""
.....oooooo.....
....oooooooo....
...oooooooooo...
...oossssssoo...
..ossssssssssoo.
..osossssssosso.
..osssssssssso..
...osoooooooso..
...oooooooooo...
.ooccccccccccoo.
occccccccccccco.
osccccccccccccso
osccccccccccccso
.occccccccccco..
..oooooooooooo..
...ooo....ooo...
""")
BIG_UP = rows16("""
.....oooooo.....
....oooooooo....
...oooooooooo...
...oooooooooo...
..oooooooooooo..
..soooooooooos..
...oooooooooo...
....oooooooo....
....ossssssso...
.ooccccccccccoo.
occccccccccccco.
osccccccccccccso
osccccccccccccso
.occccccccccco..
..oooooooooooo..
...ooo....ooo...
""")
BIG_SIDE = rows16("""
.....ooooooo....
....ooooooooo...
...ooooooooooo..
...ooooosssso...
...oooossssss...
...ooosssosss...
...ooossssssso..
....ooooooooo...
.....ooooooo....
...occccccccoo..
..occccccccccco.
..occcssccccccco
..occcssccccccco
...ocyccccccco..
....ooooooooo...
.....oo...oo....
""".replace("y", "c"))

CAR_RIGHT = [
    "................................",
    "....oooooooooooooooooooooo......",
    "...occcccccccccccccccccccco.....",
    "..ooccccccssssccccccccsssccoo...",
    ".ooccccccsoooosccccccsooosccoo..",
    ".occcccccsooooocccccsoooosccco..",
    ".occcccccsoooooccccccsoooscccco.",
    ".occcccccsoooooccccccsoooscccco.",
    ".occcccccsoooooccccccsoooscccco.",
    ".occcccccsoooooccccccsoooscccco.",
    ".occcccccsooooocccccsoooosccco..",
    ".ooccccccsoooosccccccsooosccoo..",
    "..ooccccccssssccccccccsssccoo...",
    "...occcccccccccccccccccccco.....",
    "....oooooooooooooooooooooo......",
    "................................",
]
# wheels poke out top and bottom
CAR_RIGHT[0] = "....ooo..............ooo........"
CAR_RIGHT[15] = "....ooo..............ooo........"
CAR_UP = [r[::-1] for r in rot_cw([r for r in CAR_RIGHT])]  # 16 wide, 32 tall, front at top
CAR_UP = ["".join(r[i] for r in [list(x) for x in CAR_RIGHT]) for i in range(31, -1, -1)]
# rot: column i of CAR_RIGHT (x) from right to left becomes row; front (right side) ends at top
CAR_UP = ["".join(CAR_RIGHT[y][x] for y in range(16)) for x in range(31, -1, -1)]

FX = {
    "bullet": ["........", "........", "...oo...", "..occo..", "..occo..", "...oo...", "........", "........"]
    + ["........"] * 8,
    "punch": ["........", ".c..c..c", "..c.c.c.", "...ccc..", "cccscccc", "...ccc..", "..c.c.c.", ".c..c..c"]
    + ["........"] * 8,
    "marker": ["...oo...", "..occo..", ".occcco.", "occcccco", "..occo..", "..occo..", "..occo..", "..oooo.."]
    + ["........"] * 8,
    "cash": ["........", ".oooooo.", "osccccso", "occssccо".replace("о", "o"), "occssccо".replace("о", "o"), "osccccso",
             ".oooooo.", "........"] + ["........"] * 8,
    "star": ["...o....", "..oco...", "ooocooo.", "occcccco"[:8], ".occcco.", ".oco.co.", "oo...oo.", "........"]
    + ["........"] * 8,
    "spark": ["........", "...s....", ".s.c.s..", "..ccc...", "sccccc.s", "..ccc...", ".s.c.s..", "...s...."]
    + ["........"] * 8,
}
FX["rain"] = ["......s.", ".....s..", "....s...", "...s....", "........", "........", "........", "........"] + ["........"] * 8
FX["cam"] = ["........", "oooooo..", "osssso.o", "osccsooo", "osssso.o", "oooooo..", "..o.....", ".ooo...."] + ["........"] * 8
FX["dot"] = ["..ccc...", ".ccccc..", ".ccccc..", ".ccccc..", "..ccc...", "........", "........", "........"] + ["........"] * 8
FX = {k: [r[:8].ljust(8, ".") for r in v] for k, v in FX.items()}

SPRITES = [  # name, 16x16 rows (or 16 tall x 8 wide for fx)
    ("p_down0", PERSON_DOWN), ("p_down1", PERSON_DOWN2), ("p_up0", PERSON_UP), ("p_up1", PERSON_UP2),
    ("p_side0", PERSON_SIDE), ("p_side1", PERSON_SIDE2),
    ("big_down", BIG_DOWN), ("big_up", BIG_UP), ("big_side", BIG_SIDE),
]


def spr_encode16(rows, legend=".osc"):
    """16x16 sprite -> four 8x8 tiles in 8x16 order: left column top/bottom then right column."""
    out = []
    for tx in (0, 1):
        for ty in (0, 1):
            out.append([rows[ty * 8 + r][tx * 8:tx * 8 + 8] for r in range(8)])
    return [[ "".join(str(legend.index(c)) for c in row) for row in t] for t in out]


def font_from_chrome(root):
    src = (Path(root) / "src" / "chrome.c").read_text()
    i = src.index("font_tiles[] = {")
    arr = src[i:src.index("};", i)]
    b = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{2})", arr)][16:]  # skip the blank glyph
    glyphs = {}
    order = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,.-"
    for k, ch in enumerate(order):
        glyphs[ch] = [format(b[k * 16 + r * 2], "08b") for r in range(8)]
    return glyphs


EXTRA_GLYPHS = {
    "!": ["00010000", "00010000", "00010000", "00010000", "00010000", "00000000", "00010000", "00000000"],
    "?": ["00111000", "01000100", "00000100", "00001000", "00010000", "00000000", "00010000", "00000000"],
    "'": ["00010000", "00010000", "00100000", "00000000", "00000000", "00000000", "00000000", "00000000"],
    ":": ["00000000", "00110000", "00110000", "00000000", "00110000", "00110000", "00000000", "00000000"],
    "/": ["00000100", "00000100", "00001000", "00010000", "00100000", "01000000", "01000000", "00000000"],
    "$": ["00010000", "00111100", "01010000", "00111000", "00010100", "01111000", "00010000", "00000000"],
    "\"": ["00101000", "00101000", "00000000", "00000000", "00000000", "00000000", "00000000", "00000000"],
    "&": ["00110000", "01001000", "00110000", "01010100", "01001000", "00110100", "00000000", "00000000"],
    "(": ["00001000", "00010000", "00100000", "00100000", "00100000", "00010000", "00001000", "00000000"],
    ")": ["00100000", "00010000", "00001000", "00001000", "00001000", "00010000", "00100000", "00000000"],
    "+": ["00000000", "00010000", "00010000", "01111100", "00010000", "00010000", "00000000", "00000000"],
    "%": ["01100100", "01101000", "00010000", "00100000", "01011000", "10011000", "00000000", "00000000"],
    "#": ["00101000", "01111100", "00101000", "00101000", "01111100", "00101000", "00000000", "00000000"],
    "*": ["00010000", "00010000", "11111110", "00111000", "01101100", "01000100", "00000000", "00000000"],  # star
    "@": ["01101100", "11111110", "11111110", "01111100", "00111000", "00010000", "00000000", "00000000"],  # heart
    "~": ["00000000", "00000000", "00110010", "01001100", "00000000", "00000000", "00000000", "00000000"],
    ">": ["00100000", "00110000", "00111000", "00111100", "00111000", "00110000", "00100000", "00000000"],  # cursor
    "^": ["00011100", "00111000", "01110000", "01110000", "01110000", "00111000", "00011100", "00000000"],  # moon
    "[": ["00111000", "00100000", "00100000", "00100000", "00100000", "00100000", "00111000", "00000000"],
    "]": ["00111000", "00001000", "00001000", "00001000", "00001000", "00001000", "00111000", "00000000"],
}
FONT_ORDER = " " + "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,.-" + "".join(EXTRA_GLYPHS)
