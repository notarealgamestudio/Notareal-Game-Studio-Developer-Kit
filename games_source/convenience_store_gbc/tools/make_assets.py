# Built with love and passion on retroable.dev

"""Writes src/assets.h, src/art.h, and build/music.json. Change the tile pictures and the melody here.

Every picture is drawn with letters; each tile names its palette and the palette's legend turns letters into
colour indices. Characters are 16x16 (four sprite tiles: top-left, top-right, bottom-left, bottom-right) with
one palette for the top half and one for the bottom half; most are drawn as a left half and mirrored."""

from __future__ import annotations

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gbasset import build_song, c_array, c_externs, note_hz, rgb15, tile_2bpp

FONT = 190

CREAM = (30, 29, 22)
DARK = (8, 5, 3)
TEAL = (3, 20, 20)
NAVY = (3, 5, 12)
GREY = (14, 15, 17)
BG_PALS = {
    "HUD": ((2, 9, 10), (31, 27, 6), (8, 24, 8), CREAM),
    "HUD2": ((2, 9, 10), (8, 28, 31), (31, 17, 4), (14, 7, 3)),
    "FLOOR": (CREAM, DARK, (15, 28, 21), (21, 12, 6)),
    "WALL": ((31, 26, 10), DARK, (30, 14, 3), TEAL),
    "WIN": ((17, 21, 26), (31, 31, 31), (6, 20, 8), (2, 9, 5)),
    "STREET": ((26, 21, 14), GREY, (5, 19, 8), (9, 6, 3)),
    "BLUE": (GREY, (6, 12, 28), (2, 4, 12), (31, 31, 31)),
    "PHONE": (CREAM, NAVY, (8, 14, 30), TEAL),
    "GFLOOR": ((8, 10, 14), (11, 13, 17), (16, 18, 22), (6, 12, 28)),
    "GWALL": ((24, 24, 27), (10, 10, 14), (31, 31, 31), (28, 6, 6)),
    "GEQUIP": ((8, 10, 14), (2, 2, 3), (22, 22, 24), (28, 6, 6)),
    "GMIRROR": ((20, 26, 31), (31, 31, 31), (12, 18, 26), (10, 10, 14)),
    "DSKY": ((14, 22, 31), (31, 31, 31), (10, 16, 22), (3, 6, 10)),
    "DGROUND": ((10, 22, 8), (7, 16, 6), (3, 8, 3), (16, 26, 12)),
    "DTREE": ((10, 22, 8), (4, 16, 6), (2, 8, 4), (12, 7, 3)),
    "DMENU": (NAVY, (31, 31, 31), (8, 14, 30), TEAL),
}
LEGEND = {
    "HUD": ".ygc",
    "HUD2": ".aob",
    "FLOOR": "ckms",
    "WALL": "ykot",
    "WIN": "xwgd",
    "STREET": "trgk",
    "BLUE": "rbnw",
    "PHONE": "cnbt",
    "GFLOOR": "fgls",
    "GWALL": "wkhr",
    "GEQUIP": "fkgr",
    "GMIRROR": "mwlk",
    "DSKY": "swmk",
    "DGROUND": "gdkl",
    "DTREE": "glkt",
    "DMENU": "nwbt",
}
SETS = {
    "town": ["HUD", "HUD2", "FLOOR", "WALL", "WIN", "STREET", "BLUE", "PHONE"],
    "gym": ["HUD", "HUD2", "GFLOOR", "GWALL", "GEQUIP", "GMIRROR", "BLUE", "PHONE"],
    "dream": ["HUD", "HUD2", "DSKY", "DGROUND", "DTREE", "DMENU", "BLUE", "PHONE"],
}
AREA_PALS = [
    [((14, 22, 31), (31, 31, 31), (10, 16, 22), (3, 6, 10)), ((10, 22, 8), (7, 16, 6), (3, 8, 3), (16, 26, 12)),
     ((10, 22, 8), (4, 16, 6), (2, 8, 4), (12, 7, 3))],
    [((6, 5, 10), (14, 12, 18), (10, 8, 14), (2, 2, 4)), ((14, 11, 8), (10, 8, 6), (4, 3, 2), (18, 15, 11)),
     ((14, 11, 8), (18, 16, 14), (10, 9, 8), (4, 3, 2))],
    [((20, 26, 31), (31, 31, 31), (14, 18, 26), (4, 6, 12)), ((28, 30, 31), (22, 26, 30), (10, 12, 18), (31, 31, 31)),
     ((28, 30, 31), (6, 16, 14), (3, 9, 9), (10, 7, 4))],
    [((10, 4, 14), (26, 16, 8), (16, 6, 16), (3, 1, 4)), ((12, 12, 14), (9, 9, 11), (4, 4, 5), (16, 16, 18)),
     ((12, 12, 14), (20, 8, 10), (10, 3, 5), (4, 4, 5))],
]

SKIN = (21, 12, 6)
SPR_PALS = [
    (DARK, SKIN, (31, 27, 4)),
    (DARK, (31, 31, 31), (6, 12, 28)),
    (DARK, (24, 15, 9), (31, 11, 19)),
    ((31, 11, 19), (31, 31, 31), (6, 14, 31)),
    ((2, 2, 3), (28, 20, 14), (30, 3, 3)),
    ((2, 2, 3), (12, 14, 3), (30, 3, 3)),
    (DARK, (24, 15, 9), (2, 22, 20)),
    (DARK, (20, 12, 7), (5, 24, 6)),
]
DREAM_SPR_PALS = [
    (DARK, (26, 18, 12), (28, 6, 6)),
    (DARK, (20, 12, 7), (8, 14, 30)),
    (DARK, (26, 18, 12), (5, 22, 6)),
    (DARK, (21, 12, 6), (31, 27, 4)),
    ((4, 2, 8), (6, 24, 10), (28, 31, 28)),
    ((4, 2, 8), (17, 8, 24), (29, 18, 26)),
    ((2, 2, 3), (31, 31, 31), (30, 3, 3)),
    ((2, 2, 3), (31, 27, 4), (30, 3, 3)),
]
BOSS_PALS = [
    ((4, 2, 8), (17, 8, 24), (29, 18, 26)),
    ((4, 3, 2), (15, 14, 13), (31, 18, 4)),
    ((2, 4, 12), (14, 24, 31), (31, 31, 31)),
    ((2, 1, 3), (14, 4, 18), (31, 26, 4)),
]
SPR_LEGEND = ".123"


def glyph(ch: str) -> int:
    if "a" <= ch <= "z":
        return 1 + ord(ch) - 97
    if "A" <= ch <= "Z":
        return 27 + ord(ch) - 65
    if "0" <= ch <= "9":
        return 53 + ord(ch) - 48
    return {",": 63, ".": 64, "-": 65}.get(ch, 0)


def mirror(half: list[str]) -> list[str]:
    return [row + row[::-1] for row in half]


def grid(w: int, h: int, ch: str) -> list[list[str]]:
    return [[ch] * w for _ in range(h)]


def stamp(canvas: list[list[str]], x: int, y: int, rows: list[str]) -> None:
    for dy, row in enumerate(rows):
        for dx, ch in enumerate(row):
            if ch != " " and y + dy < len(canvas) and x + dx < len(canvas[0]):
                canvas[y + dy][x + dx] = ch


def cut(canvas: list[list[str]], tx: int, ty: int) -> list[str]:
    return ["".join(canvas[ty * 8 + r][tx * 8 : tx * 8 + 8]) for r in range(8)]


def encode(rows: list[str], legend: str) -> bytes:
    digits = []
    for row in rows:
        if len(row) != 8:
            raise ValueError(f"row {row!r} is not 8 wide")
        digits.append("".join(ch if ch in "0123" else str(0 if ch == "." else legend.index(ch)) for ch in row))
    return tile_2bpp(digits)


def sprite16(rows: list[str], top: str = SPR_LEGEND, bottom: str = SPR_LEGEND) -> bytes:
    if len(rows) != 16 or any(len(r) != 16 for r in rows):
        raise ValueError("a figure is 16 rows of 16")
    out = b""
    for ty, tx in ((0, 0), (0, 1), (1, 0), (1, 1)):
        part = [rows[ty * 8 + r][tx * 8 : tx * 8 + 8] for r in range(8)]
        out += encode(part, top if ty == 0 else bottom)
    return out


def figure(top_half: list[str], bottom_half: list[str], overrides=()) -> list[str]:
    rows = [list(r) for r in mirror(top_half) + mirror(bottom_half)]
    for x, y, text in overrides:
        for i, ch in enumerate(text):
            if ch != " ":
                rows[y][x + i] = ch
    return ["".join(r) for r in rows]


A_TOP = ".123"
AUSTIN_TOP = ["....1111", "...11111", "..111111", "..112222", "..122122", "..122122", "...12222", ".1333322"]
AUSTIN_BOT = ["..122222", ".1122222", ".1122122", "..122112", "..122222", "..133333", "..13331.", "..1111.."]
AUSTIN = figure(AUSTIN_TOP, AUSTIN_BOT)
AUSTIN_WALK = figure(AUSTIN_TOP, AUSTIN_BOT[:6] + ["..13331.", "...11..."])
LIFT_TOP = ["11......", "11111111", "11.2....", "...2.111", "...21111", "...12122", "...12222", ".1333322"]
AUSTIN_LIFT = figure(LIFT_TOP, AUSTIN_BOT)

GIRL = figure(
    ["....1111", "..111111", ".1111111", "11112222", "11.12122", "...12222", "....1222", "...33333"],
    ["..111111", "..112111", ".1111121", ".1211111", "11111211", "11111111", "...22...", "...33..."],
    [(12, 9, "3  3"), (12, 10, "3333"), (12, 11, "3233"), (12, 12, "3333")],
)
SHOPPER = figure(
    ["....1111", "...11111", "...11111", "..112222", "..122122", "..122222", "...12222", ".1333333"],
    ["13333333", "13313333", "13313333", "12213333", "..133333", "..111111", "..1111..", "..111..."],
)
THIEF = figure(
    ["....1111", "...11111", "..111111", "..111111", "..121111", "..122222", "...12222", ".1111111"],
    ["11111111", "11111111", "11111111", ".1111111", "..222222", "..222222", "..2222..", "..111..."],
    [(4, 8, "33333333"), (4, 9, "31333313"), (4, 10, "33133133"), (4, 11, "33333333")],
)
MAYA = figure(
    ["....1111", "..111111", ".1111111", ".1112222", ".1122122", ".1122222", ".1112222", "..122222"],
    ["..333333", ".2333333", ".2333333", "..333333", ".3333333", "33333333", "...22...", "...11..."],
    [(1, 1, "33"), (0, 2, "323"), (1, 3, "3")],
)
LEO = figure(
    ["........", "....3333", "...33333", "..333333", ".3333333", "..122122", "...12222", "..111111"],
    [".2111111", ".2133333", ".2111111", "..111111", "..333333", "..333...", "..22....", "..11...."],
)
RAY = figure(
    ["........", "....1111", "...12222", "..122222", "..122122", "..122222", "...12222", "12222222"],
    ["11.22222", "11.22222", ".1.22222", "...22222", "...33333", "...33333", "...33...", "...11..."],
)
HERO = figure(
    ["....1111", "...13333", "..133333", "..132222", "..122122", "..122222", "...12222", ".1333333"],
    ["13333333", "13133333", "13133333", ".1.33333", "...33333", "...31333", "...33...", "...11..."],
    [(14, 4, "1"), (14, 5, "1"), (14, 6, "1"), (13, 7, "111"), (14, 8, "1")],
)
SLIME = figure(
    ["........"] * 6 + [".....111", "...11222"],
    ["..122222", ".1223222", ".1222222", "12221222", "12221222", "12222222", "12222222", ".1111111"],
)
BEAR = figure(
    [".11.....", "1221.111", "1232.122", ".1222222", ".1221222", ".1222222", "..122233", "..122231"],
    [".1222222", "12222222", "12223333", "12223333", "12223333", ".1222222", ".1221...", ".111...."],
)
GOLEM = figure(
    ["...11111", "..122222", ".1222222", ".1233222", ".1222222", "..112222", "11222222", "12222122"],
    ["12222212", "12232222", "12222222", ".1122222", "..122222", "..122.22", "..1221..", ".11111.."],
)
WYRM = figure(
    ["1.......", "11...111", ".11.1222", "..112222", "...12322", "...12222", "11..1222", "121.1222"],
    ["12212233", "12222233", "12222233", ".1222223", "..122222", "...1222.", "..122...", "..11...."],
)
KING = figure(
    ["..3.3.3.", "..333333", "..313333", "..111111", "..111311", "..111111", ".1211111", "12221111"],
    ["12221111", "12221131", "12221111", "12221111", "12222111", "12222211", "12222222", "11111111"],
)
ICON_ALERT = ["..1111..", ".122221.", ".123321.", ".123321.", ".122221.", ".123321.", "..1111..", "........"]
ICON_HEART = ["........", ".33..33.", "33333333", "33333333", ".333333.", "..3333..", "...33...", "........"]
ICON_SPARK = ["...1....", ".1.2.1..", "..222...", "1222221.", "..222...", ".1.2.1..", "...1....", "........"]

FIGURES = [
    ("austin_spr", AUSTIN), ("walk_spr", AUSTIN_WALK), ("lift_spr", AUSTIN_LIFT), ("girl_spr", GIRL),
    ("shopper_spr", SHOPPER), ("thief_spr", THIEF), ("maya_spr", MAYA), ("leo_spr", LEO), ("ray_spr", RAY),
    ("hero4_spr", HERO), ("slime_spr", SLIME), ("boss_spr", BEAR), ("golem_spr", GOLEM), ("wyrm_spr", WYRM),
    ("king_spr", KING),
]

TILES: list[tuple[str, str, list[str]]] = []
NAMES: dict[str, int] = {}


def tile(name: str, pal: str, rows: list[str]) -> None:
    NAMES[name] = len(TILES)
    TILES.append((name, pal, rows))


def canvas_tiles(prefix: str, pal: str, canvas: list[list[str]]) -> None:
    for ty in range(len(canvas) // 8):
        for tx in range(len(canvas[0]) // 8):
            tile(f"{prefix}{tx}_{ty}", pal, cut(canvas, tx, ty))


SMALL = {
    "W": ["x...x", "x...x", "x.x.x", "xx.xx", "x...x"], "A": [".x.", "x.x", "xxx", "x.x", "x.x"],
    "S": ["xxx", "x..", "xxx", "..x", "xxx"], "H": ["x.x", "x.x", "xxx", "x.x", "x.x"], "I": ["x", "x", "x", "x", "x"],
    "N": ["x..x", "xx.x", "x.xx", "x..x", "x..x"], "G": ["xxx", "x..", "x.x", "x.x", "xxx"],
    "T": ["xxx", ".x.", ".x.", ".x.", ".x."], "O": ["xxx", "x.x", "x.x", "x.x", "xxx"],
    "E": ["xxx", "x..", "xx.", "x..", "xxx"],
}


def small_text(canvas, x, y, text, ink):
    for ch in text:
        if ch == " ":
            x += 2
            continue
        rows = SMALL[ch]
        stamp(canvas, x, y, [r.replace("x", ink).replace(".", " ") for r in rows])
        x += len(rows[0]) + 1


def pine(canvas, x, y, leaf, dark):
    stamp(canvas, x, y, [f"  {leaf}  ", f" {leaf}{leaf}{leaf} ", f"{leaf}{leaf}{dark}{leaf}{leaf}", f"  {dark}  "])


tile("hud_bg", "HUD", ["........"] * 8)
tile("cash", "HUD", ["........", "gggggggg", "gcggggcg", "ggcyycgg", "gcggggcg", "gggggggg", "cccccccc", "gggggggg"])
tile("dollar", "HUD", ["...y....", "..yyyy..", ".yy.y...", "..yyy...", "...y.yy.", "..yyyy..", "...y....", "........"])
tile("burger", "HUD2", ["........", "..oooo..", ".oooooo.", "aaaaaaaa", "bbbbbbbb", ".oooooo.", "..oooo..", "........"])
tile("bolt", "HUD", ["....yy..", "...yy...", "..yy....", ".yyyyyy.", "....yy..", "...yy...", "..yy....", "........"])
tile("dumb", "HUD", ["........", "cc....cc", "cc....cc", "cccccccc", "cccccccc", "cc....cc", "cc....cc", "........"])
tile("heart", "HUD2", ["........", ".oo..oo.", "oooooooo", "oooooooo", ".oooooo.", "..oooo..", "...oo...", "........"])
tile("box", "HUD2", ["........", "bbbbbbbb", "boooooob", "bobbbbob", "boooooob", "boooooob", "bbbbbbbb", "........"])
tile("house", "HUD", ["...yy...", "..yyyy..", ".yyyyyy.", "yyyyyyyy", ".yccccy.", ".yc.ccy.", ".yc.ccy.", "........"])
for n in range(9):
    fill = "".join("1" if i < n else "0" for i in range(8))
    tile(f"bar{n}", "HUD", ["00000000", "33333333", fill, fill, fill, fill, "33333333", "00000000"])

tile("wall", "WALL", ["yyyyyyyy", "yyyyyyyy", "yyyyoyyy", "yyyyyyyy", "yyyyyyyy", "yyyyyyyy", "oyyyyyyy", "yyyyyyyy"])
tile("wall_base", "WALL", ["yyyyyyyy", "yyyyyyyy", "yyyyyyyy", "yyyyyyyy", "oooooooo", "oooooooo", "kkkkkkkk", "kkkkkkkk"])
tile("side_l", "WALL", ["yyyyyykk"] * 8)
tile("side_r", "WALL", ["kkyyyyyy"] * 8)
sign = grid(48, 16, "g")
for x in range(48):
    sign[0][x] = sign[15][x] = "d"
for y in range(16):
    sign[y][0] = sign[y][47] = "d"
small_text(sign, 4, 3, "WASHINGTON", "w")
small_text(sign, 15, 9, "STATE", "w")
pine(sign, 4, 9, "d", "d")
pine(sign, 38, 9, "d", "d")
canvas_tiles("sign", "WIN", sign)


def window(frame: int) -> list[list[str]]:
    win = grid(24, 16, "x")
    for x in range(24):
        win[0][x] = win[15][x] = "d"
    for y in range(16):
        win[y][0] = win[y][23] = win[y][12] = "d"
    stamp(win, 5, 4, ["  w  ", " www ", "wwwww"])
    for px in (2, 7, 14, 19):
        pine(win, px, 10, "g", "d")
    for i in range(10):
        rx = (i * 7 + frame * 3) % 22 + 1
        ry = (i * 5 + frame * 4) % 13 + 1
        if win[ry][rx] == "x":
            win[ry][rx] = "w"
    return win


canvas_tiles("win", "WIN", window(0))
tile("floor_a", "FLOOR", ["cccccccc"] * 8)
tile("floor_b", "FLOOR", ["mmmmmmmm"] * 8)
tile("counter", "WALL", ["kkkkkkkk", "oooooooo", "oooooooo", "kkkkkkkk", "tttttttt", "tktttktt", "tttttttt", "kkkkkkkk"])
tile("register", "WALL", [".kkkkkk.", "kttttttk", "kkkkkkkk", "kkokokkk", "tttttttt", "tktttktt", "tttttttt", "kkkkkkkk"])
tile("shelf3", "WALL", ["kkkkkkkk", "kotkotok", "kotkotok", "kkkkkkkk", "ktotoytk", "ktotoytk", "kkkkkkkk", "k.k..k.k"])
tile("shelf1", "WALL", ["kkkkkkkk", "kyyyyyyk", "kyyyyotk", "kkkkkkkk", "kyyyyyyk", "kotyyyyk", "kkkkkkkk", "k.k..k.k"])
tile("shelf0", "WALL", ["kkkkkkkk", "kyyyyyyk", "kyyyyyyk", "kkkkkkkk", "kyyyyyyk", "kyyyyyyk", "kkkkkkkk", "k.k..k.k"])
# Moonlight Holler Farms produce shelves (carrots, greens, corn)
tile("mh3", "WALL", ["kkkkkkkk", "kotyotok", "ktottyok", "kkkkkkkk", "ktyootyk", "koytotok", "kkkkkkkk", "k.k..k.k"])
tile("mh1", "WALL", ["kkkkkkkk", "kyyyyyyk", "kyyyyyyk", "kkkkkkkk", "kyyotyyk", "kyotoyyk", "kkkkkkkk", "k.k..k.k"])
tile("crate", "WALL", ["kkkkkkk.", "koooook.", "kokkkok.", "kkkkkkkk", "kooookok", "kokkkook", "koooooo k".replace(" ", ""), "kkkkkkkk"])
tile("awning", "PHONE", ["nnnnnnnn", "ttccttcc", "ttccttcc", "ttccttcc", "ttccttcc", "ttccttcc", "tnctnctn", "nnnnnnnn"])
tile("door", "PHONE", ["nccccccn", "nccccccn", "nttttttn", "ntcttctn", "ntttttn ".replace(" ", "n"), "nccccccn", "nccccccn", "nccccccn"])

def street(frame: int) -> list[list[str]]:
    walk = ["tttttttt", "tttttttt", "tttttttt", "tttttttt", "tttttttt", "tttttttt", "tttttttt", "rrrrrrrr"]
    walk = [r[:7] + "r" for r in walk]
    road = ["rrrrrrrr"] * 8
    line = ["rrrrrrrr"] * 6 + ["tttttttt", "rrrrrrrr"]
    out = []
    for i, rows in enumerate((walk, road, line)):
        rows = [list(r) for r in rows]
        drop = "r" if i == 0 else "t"
        for k in range(2):
            x = (i * 3 + k * 4 + frame * 5) % 8
            y = (k * 4 + frame * 3 + i) % 6
            rows[y][x] = drop
            rows[y + 1][(x + 7) % 8] = drop
        out.append(["".join(r) for r in rows])
    return out


for name, rows in zip(("walk", "road", "road_line"), street(0)):
    tile(name, "STREET", rows)
ANIM_FIRST = NAMES["win0_0"]
tile("tree_t", "STREET", ["...gg...", "..gggg..", "..gkgg..", ".gggggg.", ".ggkggg.", "gggggggg", ".gggkgg.", "..gggg.."])
tile("tree_b", "STREET", [".gggggg.", "gggkgggg", "gggggggg", "ggggggkg", ".gggggg.", "...kk...", "...kk...", "..kkkk.."])
tile("taco0", "WALL", ["kkkkkkkk", "oyoyoyoy", "oyoyoyoy", "kkkkkkkk", "k......k".replace(".", "y"), "kyyoooyy", "kyoyyyoy", "kyyyyyyy"])
tile("taco1", "WALL", ["kkkkkkkk", "oyoyoyoy", "oyoyoyoy", "kkkkkkkk", "yyyyyyyk", "ykkykkyk", "ykyyyykk".replace("kk", "yk"), "ykkykkyk"])
tile("taco2", "WALL", ["kyoooooy", "kyyyyyyy", "kkkkkkkk", "ktttttttt"[:8], "ktkkkkkk", "ktktttkt", "kkkkkkkk", ".kk..kk."])
tile("taco3", "WALL", ["yyyyyyyk", "yyyyyyyk", "kkkkkkkk", "tttttttk", "kkkkkktk", "tktttktk", "kkkkkkkk", ".kk..kk."])
tile("rack0", "PHONE", ["nnnnnnnn", ".n..n...", "bbb.ttt.", "bbbbtttt", "bbbbtttt", ".bb..tt.", ".bb..tt.", "n......."])
tile("rack1", "PHONE", ["nnnnnnnn", "..n..n..", ".bbb.ttt", "bbbbtttt", "bbbbtttt", ".bb..tt.", ".bb..tt.", ".......n"])
tile("bench0", "STREET", ["tttttttt", "kkkkkkkk", "tttttttt", "kkkkkkkk", "tttttttt", "kkkkkkkk", "tktttttt", "tktttttt"])
tile("bench1", "STREET", ["tttttttt", "kkkkkkkk", "tttttttt", "kkkkkkkk", "tttttttt", "kkkkkkkk", "ttttttkt", "ttttttkt"])

tile("gym_roof", "BLUE", ["nnnnnnnn", "nnnnnnnn", "rrrrrrrr", "bbbbbbbb", "bbbbbbbb", "nnnnnnnn", "bbbbbbbb", "bbbbbbbb"])
tile("gym_wall", "BLUE", ["bbbbbbbb", "bbbbbbbb", "nnnnnnnn", "bbbbbbbb", "bbbbbbbb", "bbbbbbbb", "nnnnnnnn", "bbbbbbbb"])
tile("gym_win", "BLUE", ["bbbbbbbb", "bnnnnnnb", "bnwnnnnb", "bnnwnnnb", "bnnnnnnb", "bnnnnnnb", "bbbbbbbb", "nnnnnnnn"])
letters = grid(40, 16, "b")
stamp(letters, 1, 3, ["ww....ww", "ww....ww", "wwwwwwww", "wwwwwwww", "ww....ww", "ww....ww"])
stamp(letters, 9, 2, [".wwwwww.", "ww....ww", "ww......", "ww......", "ww..wwww", "ww....ww", "ww....ww", "ww....ww",
                      "ww....ww", ".wwwwww."])
stamp(letters, 17, 2, ["ww....ww", "ww....ww", "ww....ww", ".ww..ww.", "..wwww..", "...ww...", "...ww...", "...ww...",
                       "...ww...", "...ww..."])
stamp(letters, 25, 2, ["ww....ww", "www..www", "wwwwwwww", "ww.ww.ww", "ww.ww.ww", "ww....ww", "ww....ww", "ww....ww",
                       "ww....ww", "ww....ww"])
stamp(letters, 33, 3, ["ww....ww", "ww....ww", "wwwwwwww", "wwwwwwww", "ww....ww", "ww....ww"])
letters = [["b" if ch == "." else ch for ch in row] for row in letters]
for x in range(40):
    letters[0][x] = letters[15][x] = "n"
canvas_tiles("gymsign", "BLUE", letters)
tile("gdoor0", "BLUE", ["nnnnnnnn", "nwwwwwwn", "nwnnnnnn", "nwnwnnnn", "nwnnnnnn", "nwnnnnnn", "nwnnnnwn", "nwnnnnwn"])
tile("gdoor1", "BLUE", ["nnnnnnnn", "nwwwwwwn", "nnnnnnwn", "nnnnwnwn", "nnnnnnwn", "nnnnnnwn", "nwnnnnwn", "nwnnnnwn"])
tile("gdoor2", "BLUE", ["nwnnnnnn", "nwnnnnnn", "nwnnnnnn", "nwnnnnnn", "nwnnnnnn", "nwnnnnnn", "nwnnnnnn", "rrrrrrrr"])
tile("gdoor3", "BLUE", ["nnnnnnwn", "nnnnnnwn", "nnnnnnwn", "nnnnnnwn", "nnnnnnwn", "nnnnnnwn", "nnnnnnwn", "rrrrrrrr"])
truck = grid(24, 16, "r")
stamp(truck, 0, 1, [
    "....nnnnnnn.............",
    "...nbwwwwbn.............",
    "..nbwwwwwwbn............",
    ".nbbbbbbbbbbnnnnnnnnnnn.",
    "nbbbbbbbbbbbbbbbbbbbbbbn",
    "nwbbbbbbbnbbbbbbbbbbbbbn",
    "nbbbbbbbbnbbbbbbbbbbbbbn",
    "nbbbbbbbbnbbbbbbbbbbbbwn",
    "nnbbbbbbbnbbbbbbbbbbbbnn",
    ".nnnnnnnnnnnnnnnnnnnnnn.",
    "..nnnnn..........nnnnn..",
    ".nnwwwnn........nnwwwnn.",
    ".nnwnwnn........nnwnwnn.",
    "..nnnnn..........nnnnn..",
])
canvas_tiles("truck", "BLUE", truck)

tile("sb_tl", "FLOOR", ["..kkkkkk", ".kcccccc", "kccccccc", "kccccccc", "kccccccc", "kccccccc", "kccccccc", "kccccccc"])
tile("sb_t", "FLOOR", ["kkkkkkkk", "cccccccc", "cccccccc", "cccccccc", "cccccccc", "cccccccc", "cccccccc", "cccccccc"])
tile("sb_tr", "FLOOR", ["kkkkkk..", "cccccck.", "cccccccm", "cccccccm".replace("m", "k"), "ccccccck", "ccccccck", "ccccccck",
                        "ccccccck"])
tile("sb_l", "FLOOR", ["kccccccc"] * 8)
tile("sb_r", "FLOOR", ["ccccccck"] * 8)
steve = grid(16, 16, "c")
stamp(steve, 0, 0, [
    "cccckkkkkkkccccc",
    "cckkkkkkkkkkkccc",
    "ckkkkkkkkkkkkkcc",
    "ckkksssssssskkcc",
    "ckksssssssssskcc",
    "ckkskksssskkskcc",
    "cckssssssssssccc",
    "cckssskssskssccc",
    "ccksssssssssscccc"[:16],
    "cccksskkkkssccc"[:15] + "c",
    "ccccsssssssccccc",
    "cccmmmssssmmmccc",
    "ccmmmmmmmmmmmmcc",
    "cmmmmmmkmmmmmmmc",
    "cmmmmmmkmmmmmmmc",
    "cmmmmmmmmmmmmmmc",
])
canvas_tiles("steve", "FLOOR", steve)
tile("ph_tl", "PHONE", ["..tttttt", ".ttttttt", "tttttttt", "tttnnttt", "tttttttt", "tttttttt", "ttt.....".replace(".", "c"),
                        "ttcccccc"])
tile("ph_t", "PHONE", ["tttttttt", "tttttttt", "tttttttt", "tttttttt", "tttttttt", "tttttttt", "cccccccc", "cccccccc"])
tile("ph_tr", "PHONE", ["tttttt..", "ttttttt.", "tttttttt", "tttbbttt", "tttttttt", "tttttttt", "cccccttt", "cccccctt"])
tile("ph_l", "PHONE", ["ttcccccc"] * 8)
tile("ph_r", "PHONE", ["cccccctt"] * 8)
tile("ic_chat", "PHONE", ["........".replace(".", "c"), "cbbbbbbc", "bbccccbb", "bbnbnbbb".replace("bbnbnbbb", "bcnnnncb"),
                          "bbccccbb", "cbbbbbbc", "cbbccccc", "cbcccccc"])
tile("ic_pad", "PHONE", ["cccccccc", "cnnnnnnc", "nncnnbnn", "ncccnnnn", "nncnnbnn", "nnnnnnnn", "nnccccnn", "cccccccc"])
tile("ic_dumb", "PHONE", ["cccccccc", "nnccccnn", "nnccccnn", "nnnnnnnn", "nnnnnnnn", "nnccccnn", "nnccccnn", "cccccccc"])
tile("ic_tree", "PHONE", ["cccttccc", "ccttttcc", "ctttttc c".replace(" ", ""), "cttttttc", "tttttttt", "cccnnccc",
                          "cccnnccc", "cccccccc"])

tile("g_floor_a", "GFLOOR", ["ffffffff", "ffgfffff", "ffffffff", "fffffgff", "ffffffff", "fgffffff", "ffffffff", "gggggggg"])
tile("g_floor_b", "GFLOOR", ["gggggggg", "gglggggg", "gggggggg", "gggggfgg", "gggggggg", "gfgggggg", "gggggggg", "ffffffff"])
tile("g_wall", "GWALL", ["wwwwwwww", "wwwwwwww", "wwwwwwww", "wwwwwwww", "wwwwwwww", "rrrrrrrr", "rrrrrrrr", "kkkkkkkk"])
tile("g_wall_top", "GWALL", ["kkkkkkkk", "wwwwwwww", "wwwwwwww", "wwwwwwww", "wwwwwwww", "wwwwwwww", "wwwwwwww", "wwwwwwww"])
tile("g_mirror0", "GMIRROR", ["kkkkkkkk", "kmmmmmmm", "kmwmmmmm", "kmmwmmmm", "kmmmwmml", "kmmmmmll", "kmmmmlll", "kmmmllll"])
tile("g_mirror1", "GMIRROR", ["kmmlllll", "kmllllll", "kmmmmmmm", "kmmmmmwm", "kmmmmmmm", "kmmmmmmm", "kmmmmmmm", "kkkkkkkk"])
tile("g_rack", "GEQUIP", ["ffffffff", "kk.kk.kk".replace(".", "f"), "kkgkkgkk", "kk.kk.kk".replace(".", "f"), "gggggggg",
                          "gfffffffg"[:8], "gffffffg", "gffffffg"])
bench = grid(16, 16, "f")
stamp(bench, 0, 0, [
    "kk............kk",
    "kk............kk",
    "kkggggggggggggkk",
    "kk............kk",
    "kk.g........g.kk",
    "...g........g...",
    "....rrrrrrrr....",
    "....rrrrrrrr....",
    "....rrrrrrrr....",
    "....rrrrrrrr....",
    "....rrrrrrrr....",
    "....rrrrrrrr....",
    "....rrrrrrrr....",
    ".....g....g.....",
    ".....g....g.....",
    "....kk....kk....",
])
canvas_tiles("bench", "GEQUIP", bench)
tread = grid(16, 16, "f")
stamp(tread, 0, 0, [
    "..kkkkkkkkkkkk..",
    "..kggggrrggggk..",
    "..kkkkkkkkkkkk..",
    "...g........g...",
    "..kkkkkkkkkkkk..",
    "..kggggggggggk..",
    "..kkgkkgkkgkkk..",
    "..kkkkkkkkkkkk..",
    "..kgkkgkkgkkgk..",
    "..kkkkkkkkkkkk..",
    "..kkgkkgkkgkkk..",
    "..kkkkkkkkkkkk..",
    "..kgkkgkkgkkgk..",
    "..kkkkkkkkkkkk..",
    "..kggggggggggk..",
    "..kkkkkkkkkkkk..",
])
canvas_tiles("tread", "GEQUIP", tread)

tile("d_sky", "DSKY", ["ssssssss"] * 8)
tile("d_cloud", "DSKY", ["ssssssss", "sswwssss", "swwwwwss", "wwwwwwws", "ssssssss", "ssssssss", "ssssssss", "ssssssss"])
tile("d_mtn0", "DSKY", ["ssssssss", "sssssssm", "ssssssmm", "sssssmmm", "sssswmmm", "sssmmmmm", "ssmmmmmk", "smmmmmkk"])
tile("d_mtn1", "DSKY", ["ssssssss", "msssssss", "wmssssss", "mmmsssss", "mmmmssss", "mmmmmsss", "kmmmmmss", "kkmmmmms"])
tile("d_gnd", "DGROUND", ["gggggggg", "gggdgggg", "gggggggg", "gggggggl", "gggggggg", "gdgggggg", "gggggggg", "gggggggg"])
tile("d_gnd2", "DGROUND", ["gggggggg", "ggglgggg", "gggggggg", "gggggggg", "dggggggg", "gggggdgg", "gggggggg", "gggggggg"])
tile("d_edge", "DGROUND", ["gggggggg", "gggggggg", "dddddddd", "kkkkkkkk", "kkkkkkkk", "kkkkkkkk", "kkkkkkkk", "kkkkkkkk"])
tile("d_tree0", "DTREE", ["...ll...", "..llll..", ".llklll.", "llllllll", ".lllkll.", "llllllll", "lllllkll", ".llllll."])
tile("d_tree1", "DTREE", ["llllllll", "lkllllll", ".llllll.", "...tt...", "...tt...", "...tt...", "..tttt..", "gggggggg"])
tile("m_line", "DMENU", ["nnnnnnnn", "nnnnnnnn", "nnnnnnnn", "tttttttt", "tttttttt", "nnnnnnnn", "nnnnnnnn", "nnnnnnnn"])
tile("m_cursor", "DMENU", ["nnnnnnnn", "nwnnnnnn", "nwwnnnnn", "nwwwnnnn", "nwwwwnnn", "nwwwnnnn", "nwwnnnnn", "nwnnnnnn"])
if len(TILES) > FONT:
    raise SystemExit(f"{len(TILES)} background tiles overlap the font at {FONT}")


class Screen:
    def __init__(self, set_name: str, fill: str):
        self.pals = SETS[set_name]
        self.tiles = [[NAMES[fill]] * 20 for _ in range(18)]
        self.attrs = [[self.pal_of(fill)] * 20 for _ in range(18)]

    def pal_of(self, name: str) -> int:
        return self.pals.index(TILES[NAMES[name]][1])

    def put(self, x: int, y: int, name: str) -> None:
        self.tiles[y][x] = NAMES[name]
        self.attrs[y][x] = self.pal_of(name)

    def block(self, x: int, y: int, prefix: str, w: int, h: int) -> None:
        for ty in range(h):
            for tx in range(w):
                self.put(x + tx, y + ty, f"{prefix}{tx}_{ty}")

    def text(self, x: int, y: int, words: str, pal: str) -> None:
        for i, ch in enumerate(words):
            self.tiles[y][x + i] = FONT + glyph(ch)
            self.attrs[y][x + i] = self.pals.index(pal)

    def emit(self, name: str) -> str:
        flat = bytes(v for row in self.tiles for v in row)
        attr = bytes(v for row in self.attrs for v in row)
        return c_array(f"{name}_map", flat) + c_array(f"{name}_attr", attr)


def hud(s: Screen) -> None:
    for x in range(20):
        s.put(x, 0, "hud_bg")
        s.put(x, 1, "hud_bg")
    for x, name in ((0, "cash"), (1, "dollar"), (5, "burger"), (9, "bolt"), (13, "dumb"), (17, "heart")):
        s.put(x, 0, name)
    for x, name in ((0, "box"), (4, "dollar"), (8, "house")):
        s.put(x, 1, name)
    for x in (10, 11, 12, 18, 19):
        s.attrs[0][x] = 1
    for x in (1, 2):
        s.attrs[1][x] = 1


town = Screen("town", "floor_a")
hud(town)
for y in range(4, 8):
    for x in range(1, 12):
        town.put(x, y, "floor_a" if (x + y) % 2 else "floor_b")
for x in range(13):
    town.put(x, 2, "wall")
    town.put(x, 3, "wall_base")
town.block(1, 2, "sign", 6, 2)
town.block(8, 2, "win", 3, 2)
for y in range(4, 8):
    town.put(0, y, "side_l")
    town.put(12, y, "side_r")
for x in range(1, 5):
    town.put(x, 5, "counter")
town.put(2, 5, "register")
for x in (7, 10):
    town.put(x, 5, "shelf3")
    town.put(x, 6, "shelf3")
town.put(11, 4, "crate")
for x in range(13):
    town.put(x, 8, "awning")
town.put(5, 8, "door")
town.put(6, 8, "door")
for x in range(13, 20):
    town.put(x, 2, "gym_roof")
    for y in range(5, 9):
        town.put(x, y, "gym_wall")
for x in (14, 15, 18):
    town.put(x, 5, "gym_win")
town.block(14, 3, "gymsign", 5, 2)
town.put(13, 3, "gym_wall")
town.put(13, 4, "gym_wall")
town.put(19, 3, "gym_wall")
town.put(19, 4, "gym_wall")
town.put(16, 7, "gdoor0")
town.put(17, 7, "gdoor1")
town.put(16, 8, "gdoor2")
town.put(17, 8, "gdoor3")
for x in range(20):
    town.put(x, 9, "walk")
    town.put(x, 10, "walk")
    town.put(x, 11, "road_line" if x % 3 else "road")
    town.put(x, 12, "road")
for x in (0, 19):
    town.put(x, 9, "tree_t")
    town.put(x, 10, "tree_b")
town.put(1, 9, "taco0")
town.put(2, 9, "taco1")
town.put(1, 10, "taco2")
town.put(2, 10, "taco3")
town.put(9, 9, "rack0")
town.put(10, 9, "rack1")
town.put(11, 9, "bench0")
town.put(12, 9, "bench1")
town.block(14, 11, "truck", 3, 2)
town.put(0, 13, "sb_tl")
for x in range(1, 9):
    town.put(x, 13, "sb_t")
town.put(9, 13, "sb_tr")
for y in range(14, 18):
    town.put(0, y, "sb_l")
    town.put(9, y, "sb_r")
    town.text(1, y, "        ", "FLOOR")
town.block(1, 14, "steve", 2, 2)
town.text(3, 14, "STEVE", "FLOOR")
town.put(10, 13, "ph_tl")
town.text(11, 13, "PHONE", "PHONE")
for x in range(16, 19):
    town.put(x, 13, "ph_t")
town.put(19, 13, "ph_tr")
for i, (icon, label) in enumerate((("ic_chat", "STEVE  "), ("ic_pad", "DREAM V"), ("ic_dumb", "GYM    "),
                                   ("ic_tree", "TOWN   "))):
    town.put(10, 14 + i, "ph_l")
    town.put(11, 14 + i, icon)
    town.text(12, 14 + i, label, "PHONE")
    town.put(19, 14 + i, "ph_r")

gym = Screen("gym", "g_floor_a")
hud(gym)
for y in range(4, 13):
    for x in range(20):
        gym.put(x, y, "g_floor_a" if (x // 2 + y // 2) % 2 else "g_floor_b")
for x in range(20):
    gym.put(x, 2, "g_wall_top")
    gym.put(x, 3, "g_wall")
    gym.put(x, 13, "g_wall")
for x in range(1, 8):
    gym.put(x, 2, "g_mirror0")
    gym.put(x, 3, "g_mirror1")
gym.block(13, 2, "gymsign", 5, 2)
for x in range(10, 14):
    gym.put(x, 4, "g_rack")
gym.block(4, 6, "bench", 2, 2)
gym.block(14, 6, "tread", 2, 2)
gym.put(9, 13, "door")
gym.put(10, 13, "door")
for y in range(14, 18):
    gym.text(0, y, " " * 20, "HUD")
gym.text(1, 14, "A  LIFT AT BENCH", "HUD")
gym.text(1, 15, "B  BACK TO TOWN", "HUD")
gym.text(1, 16, "MUSCLE", "HUD")
gym.text(1, 17, "LIFTS", "HUD")

dream = Screen("dream", "d_gnd")
for y in range(1, 3):
    for x in range(20):
        dream.put(x, y, "d_sky")
for x in (3, 13):
    dream.put(x, 1, "d_cloud")
for x in range(1, 19, 4):
    dream.put(x, 2, "d_mtn0")
    dream.put(x + 1, 2, "d_mtn1")
for y in range(3, 9):
    for x in range(20):
        dream.put(x, y, "d_gnd" if (x * 3 + y) % 5 else "d_gnd2")
for x in (1, 2, 9, 10, 17, 18):
    dream.put(x, 3, "d_tree0")
    dream.put(x, 4, "d_tree1")
for x in range(20):
    dream.put(x, 9, "d_edge")
for y in range(10, 18):
    dream.text(0, y, " " * 20, "DMENU")
for x in range(20):
    dream.put(x, 10, "m_line")
dream.text(0, 0, " " * 20, "PHONE")
dream.text(2, 0, "LAST DAYDREAM V", "PHONE")
dream.text(3, 11, "FIGHT", "DMENU")
dream.text(3, 12, "ITEM", "DMENU")
dream.text(3, 13, "RUN", "DMENU")
dream.text(3, 14, "SKILLS", "DMENU")
dream.text(11, 11, "PARTY", "DMENU")
dream.text(11, 12, "HP", "DMENU")
dream.text(11, 13, "MP", "DMENU")
dream.text(11, 14, "FOE", "DMENU")
for y in range(18):
    dream.put(0, y, "ph_l")
    dream.put(19, y, "ph_r")
dream.put(0, 0, "ph_tl")
dream.put(19, 0, "ph_tr")


MELODY = [
    17, 0, 20, 0, 22, 20, 17, 0, 15, 0, 13, 15, 17, 0, 0, 0,
    17, 0, 20, 0, 25, 24, 22, 0, 20, 0, 17, 15, 13, 0, 0, 0,
    18, 0, 22, 0, 25, 0, 22, 20, 17, 0, 20, 22, 20, 0, 17, 0,
    15, 17, 20, 17, 15, 0, 13, 0, 15, 0, 17, 0, 13, 0, 0, 0,
]
STEP_FRAMES = 8


def palette_array(name: str, colors) -> str:
    body = ", ".join(f"0x{rgb15(*c):04X}" for c in colors)
    return f"const palette_color_t {name}[] = {{{body}}};\n"


def main() -> None:
    root = Path(__file__).resolve().parents[1]
    bg = b"".join(encode(rows, LEGEND[pal]) for _, pal, rows in TILES)
    anim_b = window(1)
    rain_b = b"".join(encode(rows, LEGEND["STREET"]) for rows in street(1))
    win_b = b"".join(encode(cut(anim_b, tx, ty), LEGEND["WIN"]) for ty in range(2) for tx in range(3))
    parts = [c_array("bg_tiles", bg), c_array("anim_b_tiles", win_b + rain_b)]
    for name, rows in FIGURES:
        parts.append(c_array(name, sprite16(rows)))
    parts.append(c_array("icon_tiles", b"".join(encode(t, SPR_LEGEND) for t in (ICON_ALERT, ICON_HEART, ICON_SPARK))))
    parts.append(town.emit("town"))
    parts.append(gym.emit("gym"))
    parts.append(dream.emit("dream"))
    for set_name, pals in SETS.items():
        parts.append(palette_array(f"{set_name}_bg_pal", [c for p in pals for c in BG_PALS[p]]))
    parts.append(palette_array("area_pal", [c for area in AREA_PALS for p in area for c in p]))
    parts.append(palette_array("spr_pal", [c for p in SPR_PALS for c in ((0, 0, 0),) + p]))
    parts.append(palette_array("dream_spr_pal", [c for p in DREAM_SPR_PALS for c in ((0, 0, 0),) + p]))
    parts.append(palette_array("boss_pal", [c for p in BOSS_PALS for c in ((0, 0, 0),) + p]))
    parts.append(c_array("melody", bytes(MELODY)))
    arrays = "".join(parts)
    (root / "src" / "assets.h").write_text("#include <gb/cgb.h>\n" + arrays, encoding="utf-8")
    defines = (
        f"#define BG_TILE_COUNT {len(TILES)}\n#define ANIM_FIRST {ANIM_FIRST}\n#define ANIM_WALK {NAMES['walk']}\n"
        f"#define MELODY_STEPS {len(MELODY)}\n#define STEP_FRAMES {STEP_FRAMES}\n#define FONT_TILE {FONT}\n"
        + "".join(f"#define T_{n.upper()} {NAMES[n]}\n" for n in ("shelf0", "shelf1", "shelf3", "mh1", "mh3", "bar0", "hud_bg", "m_cursor"))
        + "".join(f"#define FIG_{n[:-4].upper()} {i * 4}\n" for i, (n, _) in enumerate(FIGURES))
        + f"#define FIG_COUNT {len(FIGURES)}\n#define ICON_ALERT {len(FIGURES) * 4}\n"
        f"#define ICON_HEART {len(FIGURES) * 4 + 1}\n#define ICON_SPARK {len(FIGURES) * 4 + 2}\n"
    )
    (root / "src" / "art.h").write_text(c_externs(arrays).replace("#endif\n", defines + "#endif\n"), encoding="utf-8")
    song = build_song([{"frame": i * STEP_FRAMES, "hz": note_hz(47 + n)} for i, n in enumerate(MELODY) if n])
    build = root / "build"
    build.mkdir(parents=True, exist_ok=True)
    (build / "music.json").write_text(json.dumps(song, sort_keys=True), encoding="utf-8")
    # the Lakewood open world, the HDL splash and its maps
    import lw_assets
    lw_assets.main(root)
    # Last Daydream V art (field, party, monsters)
    import ldv_art
    ldv_art.emit(root)
    # arcade cabinets: Space Force III, Pillman, Viper Bros
    import arcade_art
    arcade_art.main(root)
    # music: the four MIDI songs in music/ -> src/lw/gen_music*
    import subprocess
    subprocess.run([sys.executable, str(Path(root) / "tools" / "midi2gb.py"), str(Path(root) / "src" / "lw"),
                    "title=" + str(Path(root) / "music" / "title.mid"), "store=" + str(Path(root) / "music" / "accepted.mid"),
                    "gym=" + str(Path(root) / "music" / "file.mid"), "city=" + str(Path(root) / "music" / "coochie_getter.mid"),
                    "viper=" + str(Path(root) / "music" / "viper.mid")], check=True)


if __name__ == "__main__":
    main()
