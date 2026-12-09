"""Last Daydream V map builder.

Draws the 32x32 world, two towns and eleven dungeon floors, checks that every door, stair, chest and shop can
be reached, then writes src/ldv/ldv_maps.inc (included by src/ldv/ldv_data.c).  Run it through
tools/make_assets.py or directly:  python3 tools/ldv_maps.py
"""

from __future__ import annotations

import random
import sys
from collections import deque
from pathlib import Path

# metatile ids (must match src/ldv/ldv_defs.h)
GRASS, FOREST, MOUNT, WATER, SNOW, TOWN, CAVE, CASTLE, BRIDGE, ROAD = range(10)
FLOOR, WALL, STAIRS, CHEST, CHESTO, DOOR, COUNTER, INN, SHOPI, SHOPW, SHOPA, NPC, ORB, DECOR, VOID = range(10, 25)

CK_GOLD, CK_ITEM, CK_WPN, CK_ARM = range(4)
I_POTION, I_HIPOT, I_ANTIDOTE, I_REVIVE, I_TENT, I_EXIT = range(6)

PLAIN = {
    ".": GRASS, "f": FOREST, "M": MOUNT, "~": WATER, "s": SNOW, "=": BRIDGE, ",": ROAD,
    "_": FLOOR, "#": WALL, "x": DECOR, "n": NPC, "I": INN, "i": SHOPI, "w": SHOPW, "a": SHOPA,
    "c": CHEST, "O": ORB, "|": COUNTER, " ": VOID,
}
PASSABLE = {GRASS, FOREST, SNOW, TOWN, CAVE, CASTLE, BRIDGE, ROAD, FLOOR, STAIRS, DOOR}
WARP_TILES = {TOWN, CAVE, CASTLE, STAIRS, DOOR}

# map ids
(WORLD, DREAMTON, FROSTHOLM, WOOD1, WOOD2, CAVE1, CAVE2, ICE1, ICE2, CAS1, CAS2, SET1, SET2, SET3) = range(14)
NAMES = ["WORLD", "DREAMTON", "FROSTHOLM", "WOOD B1", "WOOD B2", "CAVE B1", "CAVE B2", "CRYPT B1", "CRYPT B2",
         "CASTLE 1F", "CASTLE 2F", "SET 1", "SET 2", "THE STAGE"]
KINDS = [0, 1, 1] + [2] * 11
# palette variant: 0 world 1 town 2 forest 3 cave 4 ice 5 castle 6 set
PALS = [0, 1, 4, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 6]
ZONES = [0, 0, 0, 1, 1, 3, 3, 5, 5, 6, 6, 7, 7, 7]
INN = [0, 20, 60] + [0] * 11

# links: char -> (map a, map b, tile on a, tile on b, orbs needed to go a->b)
LINKS = {
    "1": (WORLD, DREAMTON, TOWN, DOOR, 0),
    "2": (WORLD, FROSTHOLM, TOWN, DOOR, 0),
    "3": (WORLD, WOOD1, CAVE, DOOR, 0),
    "4": (WOOD1, WOOD2, STAIRS, STAIRS, 0),
    "5": (WORLD, CAVE1, CAVE, DOOR, 0),
    "6": (CAVE1, CAVE2, STAIRS, STAIRS, 0),
    "7": (WORLD, ICE1, CAVE, DOOR, 0),
    "8": (ICE1, ICE2, STAIRS, STAIRS, 0),
    "9": (WORLD, CAS1, CASTLE, DOOR, 0),
    "$": (CAS1, CAS2, STAIRS, STAIRS, 0),
    "0": (WORLD, SET1, CASTLE, DOOR, 4),
    "%": (SET1, SET2, STAIRS, STAIRS, 0),
    "^": (SET2, SET3, STAIRS, STAIRS, 0),
}

CHEST_CONTENT = {
    WOOD1: [(CK_ITEM, I_POTION, 2), (CK_GOLD, 0, 80), (CK_ITEM, I_ANTIDOTE, 2)],
    WOOD2: [(CK_WPN, 2, 1), (CK_ITEM, I_TENT, 1)],
    CAVE1: [(CK_GOLD, 0, 150), (CK_ITEM, I_POTION, 3), (CK_ARM, 3, 1)],
    CAVE2: [(CK_WPN, 3, 1), (CK_ITEM, I_HIPOT, 1), (CK_GOLD, 0, 300)],
    ICE1: [(CK_ITEM, I_HIPOT, 2), (CK_ARM, 6, 1), (CK_GOLD, 0, 400)],
    ICE2: [(CK_WPN, 7, 1), (CK_ARM, 4, 1), (CK_ITEM, I_REVIVE, 1)],
    CAS1: [(CK_GOLD, 0, 600), (CK_ITEM, I_HIPOT, 3), (CK_WPN, 6, 1)],
    CAS2: [(CK_ARM, 7, 1), (CK_ITEM, I_REVIVE, 2), (CK_WPN, 8, 1)],
    SET1: [(CK_ITEM, I_HIPOT, 3), (CK_ARM, 8, 1), (CK_GOLD, 0, 1200)],
    SET2: [(CK_ITEM, I_REVIVE, 2), (CK_WPN, 10, 1), (CK_ITEM, I_TENT, 2)],
    SET3: [(CK_WPN, 11, 1), (CK_ARM, 9, 1)],
}
# (map, boss formation, flag, text before the fight)
BOSSES = [(WOOD2, 40, 56, 12), (CAVE2, 41, 57, 13), (ICE2, 42, 58, 14), (CAS2, 43, 59, 15), (SET3, 44, 60, 16)]
NPC_TEXT = {DREAMTON: [3, 4, 5, 6], FROSTHOLM: [8, 9, 10, 7]}

TOWN_A = [
    "################",
    "#______________#",
    "#_###_###_###__#",
    "#_#I#_#w#_#a#__#",
    "#______________#",
    "#_xx__n___xx___#",
    "#______________#",
    "#_####_####____#",
    "#_####_####_n__#",
    "#______________#",
    "#_xx___n____xx_#",
    "#______________#",
    "#______n_______#",
    "#______________#",
    "#______________#",
    "#######1########",
]
TOWN_B = [
    "################",
    "#______xx______#",
    "#_###_###_###__#",
    "#_#I#_#w#_#a#__#",
    "#______________#",
    "#__x_____n___x_#",
    "#______________#",
    "#_####_####____#",
    "#_####_####_n__#",
    "#_____n________#",
    "#__xx______xx__#",
    "#______________#",
    "#________n_____#",
    "#______________#",
    "#______________#",
    "#######2########",
]


def paint_world() -> list[list[str]]:
    g = [["."] * 32 for _ in range(32)]

    def rect(x0, y0, x1, y1, ch):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                g[y][x] = ch

    rect(0, 0, 31, 1, "~")
    rect(0, 30, 31, 31, "~")
    rect(0, 0, 1, 31, "~")
    rect(30, 0, 31, 31, "~")
    for x in range(2, 30):
        g[15][x] = "~"
    for y in range(2, 30):
        g[y][16] = "~"
    for x, y in ((8, 15), (23, 15), (16, 8), (16, 24)):
        g[y][x] = "="
    # south-west plains: Dreamton and the forest
    rect(9, 19, 14, 24, "f")
    rect(2, 17, 4, 18, "M")
    rect(5, 27, 7, 28, "f")
    rect(12, 27, 14, 28, "M")
    rect(3, 21, 4, 22, "f")
    g[22][12] = "3"
    g[26][6] = "1"
    for y in range(23, 26):
        g[y][6] = ","
    # south-east: a mountain ring around the cave
    rect(20, 20, 28, 28, "M")
    rect(21, 21, 27, 27, ".")
    g[28][24] = ","
    g[20][24] = "."
    rect(24, 18, 24, 20, ".")
    g[23][24] = "5"
    rect(18, 17, 19, 18, "f")
    rect(18, 26, 19, 28, "f")
    # north-west snowfields: Frostholm and the crypt
    rect(2, 2, 15, 14, "s")
    rect(4, 9, 9, 10, "M")
    rect(12, 5, 14, 12, "M")
    rect(10, 3, 11, 4, "M")
    g[6][6] = "2"
    g[9][11] = "7"
    rect(11, 10, 11, 12, "s")
    g[10][11] = "s"
    rect(2, 12, 6, 13, "M")
    rect(10, 13, 14, 13, "s")
    # north-east: the hollow castle and the gate to the set
    rect(20, 3, 28, 4, "M")
    rect(17, 9, 19, 12, "f")
    rect(21, 8, 23, 10, "M")
    rect(25, 9, 28, 10, "M")
    g[6][24] = "9"
    for y in range(7, 10):
        g[y][24] = ","
    g[11][24] = ","
    rect(26, 12, 28, 13, ".")
    rect(17, 5, 18, 6, "f")
    rect(25, 13, 29, 14, "M")
    g[12][27] = "0"
    g[11][27] = "."
    for ch, (x, y) in {"1": (6, 26), "2": (6, 6), "3": (12, 22), "5": (24, 23), "7": (11, 9), "9": (24, 6)}.items():
        g[y][x] = ch
    return g


def carve_dungeon(rng: random.Random, floor_chars: dict, seed_tries: int = 200):
    """Rooms and corridors on a 16x16 grid.  Returns (grid, rooms)."""
    for _ in range(seed_tries):
        g = [["#"] * 16 for _ in range(16)]
        rooms = []
        for _ in range(40):
            if len(rooms) >= 6:
                break
            w, h = rng.randint(3, 5), rng.randint(3, 5)
            x, y = rng.randint(1, 15 - w), rng.randint(1, 15 - h)
            if any(x - 1 < r[0] + r[2] and r[0] - 1 < x + w and y - 1 < r[1] + r[3] and r[1] - 1 < y + h for r in rooms):
                continue
            rooms.append((x, y, w, h))
        if len(rooms) < 5:
            continue
        for x, y, w, h in rooms:
            for yy in range(y, y + h):
                for xx in range(x, x + w):
                    g[yy][xx] = "_"
        centres = [(x + w // 2, y + h // 2) for x, y, w, h in rooms]
        for (ax, ay), (bx, by) in zip(centres, centres[1:]):
            x, y = ax, ay
            while x != bx:
                g[y][x] = "_"
                x += 1 if bx > x else -1
            while y != by:
                g[y][x] = "_"
                y += 1 if by > y else -1
            g[by][bx] = "_"
        return g, rooms
    raise RuntimeError("no dungeon")


def build_dungeons() -> dict[int, list[list[str]]]:
    maps = {}
    spec = {
        WOOD1: ("3", "4", 11), WOOD2: ("4", None, 12), CAVE1: ("5", "6", 13), CAVE2: ("6", None, 14),
        ICE1: ("7", "8", 15), ICE2: ("8", None, 16), CAS1: ("9", "$", 17), CAS2: ("$", None, 18),
        SET1: ("0", "%", 19), SET2: ("%", "^", 20), SET3: ("^", None, 21),
    }
    for m, (first, last, seed) in spec.items():
        rng = random.Random(seed * 7919 + m)
        g, rooms = carve_dungeon(rng, {})
        cx = [(x + w // 2, y + h // 2) for x, y, w, h in rooms]
        ex, ey = cx[0]
        g[ey][ex] = first
        lx, ly = cx[-1]
        boss = next((b for b in BOSSES if b[0] == m), None)
        if last:
            g[ly][lx] = last
        if boss:
            g[ly][lx] = "O"
        free = []
        for ri, (x, y, w, h) in enumerate(rooms):
            if ri in (0, len(rooms) - 1):
                continue
            for yy in range(y, y + h):
                for xx in range(x, x + w):
                    if g[yy][xx] == "_" and (xx in (x, x + w - 1)) and (yy in (y, y + h - 1)):
                        free.append((xx, yy))
        rng.shuffle(free)
        for (kind, ident, qty), (xx, yy) in zip(CHEST_CONTENT[m], free):
            g[yy][xx] = "c"
        # if there were too few corner cells, use any floor away from the markers
        need = len(CHEST_CONTENT[m]) - sum(row.count("c") for row in g)
        if need > 0:
            spare = [(xx, yy) for yy in range(16) for xx in range(16) if g[yy][xx] == "_"
                     and abs(xx - ex) + abs(yy - ey) > 3 and abs(xx - lx) + abs(yy - ly) > 3]
            rng.shuffle(spare)
            for xx, yy in spare[:need]:
                g[yy][xx] = "c"
        maps[m] = g
    return maps


def to_tiles(m: int, rows: list[str]) -> list[list[int]]:
    out = []
    for y, row in enumerate(rows):
        if len(row) != (32 if m == WORLD else 16):
            raise ValueError(f"map {m} row {y} has {len(row)} columns: {row!r}")
        line = []
        for ch in row:
            if ch in LINKS:
                a, b, ta, tb, _ = LINKS[ch]
                line.append(ta if m == a else tb)
            else:
                line.append(PLAIN[ch])
        out.append(line)
    return out


def neighbours(x, y):
    return ((x, y + 1), (x, y - 1), (x - 1, y), (x + 1, y))


def arrival(tiles, x, y):
    h, w = len(tiles), len(tiles[0])
    for nx, ny in neighbours(x, y):
        if 0 <= nx < w and 0 <= ny < h and tiles[ny][nx] in PASSABLE and tiles[ny][nx] not in WARP_TILES:
            return nx, ny
    raise RuntimeError(f"no arrival cell next to {(x, y)}")


def main(root: Path | None = None) -> None:
    root = root or Path(__file__).resolve().parent.parent
    rows_by_map: dict[int, list[str]] = {}
    rows_by_map[WORLD] = ["".join(r) for r in paint_world()]
    rows_by_map[DREAMTON] = TOWN_A
    rows_by_map[FROSTHOLM] = TOWN_B
    for m, g in build_dungeons().items():
        rows_by_map[m] = ["".join(r) for r in g]

    tiles = {m: to_tiles(m, rows_by_map[m]) for m in range(14)}
    chars = rows_by_map

    # warps
    warps = []
    for ch, (a, b, ta, tb, need) in LINKS.items():
        pa = [(x, y) for y, row in enumerate(chars[a]) for x, c in enumerate(row) if c == ch]
        pb = [(x, y) for y, row in enumerate(chars[b]) for x, c in enumerate(row) if c == ch]
        if len(pa) != 1 or len(pb) != 1:
            raise RuntimeError(f"link {ch!r} needs exactly one marker per map, found {len(pa)} and {len(pb)}")
        (ax, ay), (bx, by) = pa[0], pb[0]
        arr_b = arrival(tiles[b], bx, by)
        arr_a = arrival(tiles[a], ax, ay)
        warps.append((a, ax, ay, b, arr_b[0], arr_b[1], need))
        warps.append((b, bx, by, a, arr_a[0], arr_a[1], 0))

    # chests and bosses
    chests, flag = [], 0
    for m in range(14):
        cells = [(x, y) for y, row in enumerate(tiles[m]) for x, t in enumerate(row) if t == CHEST]
        content = CHEST_CONTENT.get(m, [])
        if len(cells) != len(content):
            raise RuntimeError(f"map {m}: {len(cells)} chests drawn, {len(content)} contents listed")
        for (x, y), (kind, ident, qty) in zip(cells, content):
            chests.append((m, x, y, kind, ident, qty, flag))
            flag += 1
    if flag > 56:
        raise RuntimeError("too many chests for the flag space")
    bosses = []
    for m, form, fl, text in BOSSES:
        cells = [(x, y) for y, row in enumerate(tiles[m]) for x, t in enumerate(row) if t == ORB]
        if len(cells) != 1:
            raise RuntimeError(f"map {m} needs one orb tile")
        bosses.append((m, cells[0][0], cells[0][1], form, fl, text))
    npcs = []
    for m, texts in NPC_TEXT.items():
        cells = [(x, y) for y, row in enumerate(tiles[m]) for x, t in enumerate(row) if t == NPC]
        if len(cells) != len(texts):
            raise RuntimeError(f"map {m}: {len(cells)} npcs drawn, {len(texts)} texts listed")
        for (x, y), t in zip(cells, texts):
            npcs.append((m, x, y, t))

    # reachability: from the start, every warp, chest, shop, npc and orb must be reachable
    start = arrival(tiles[DREAMTON], *[(x, y) for y, row in enumerate(chars[DREAMTON]) for x, c in enumerate(row) if c == "1"][0])
    reach = {m: set() for m in range(14)}

    def flood(m, sx, sy):
        q = deque([(sx, sy)])
        seen = reach[m]
        while q:
            x, y = q.popleft()
            if (x, y) in seen:
                continue
            seen.add((x, y))
            for nx, ny in neighbours(x, y):
                if 0 <= nx < len(tiles[m][0]) and 0 <= ny < len(tiles[m]):
                    t = tiles[m][ny][nx]
                    if t in PASSABLE and (nx, ny) not in seen and t not in WARP_TILES:
                        q.append((nx, ny))

    progress = True
    flood(DREAMTON, *start)
    done_warps = set()
    while progress:
        progress = False
        for i, (a, ax, ay, b, bx, by, need) in enumerate(warps):
            if i in done_warps:
                continue
            if any((nx, ny) in reach[a] for nx, ny in neighbours(ax, ay)):
                done_warps.add(i)
                if (bx, by) not in reach[b]:
                    flood(b, bx, by)
                progress = True
    problems = []
    for m in range(14):
        h, w = len(tiles[m]), len(tiles[m][0])
        for y in range(h):
            for x in range(w):
                t = tiles[m][y][x]
                if t in (CHEST, ORB, INN, SHOPI, SHOPW, SHOPA, NPC) or t in WARP_TILES:
                    if not any((nx, ny) in reach[m] for nx, ny in neighbours(x, y)):
                        problems.append(f"{NAMES[m]} ({x},{y}) tile {t} is unreachable")
    if problems:
        raise RuntimeError("\n".join(problems))

    # emit
    blob, offs = [], []
    for m in range(14):
        offs.append(len(blob))
        for row in tiles[m]:
            blob.extend(row)
    out = ["/* generated by tools/ldv_maps.py - do not edit */\n"]
    out.append(f"#define N_WARPS {len(warps)}\n#define N_CHESTS {len(chests)}\n#define N_NPCS {len(npcs)}\n#define N_BOSSES {len(bosses)}\n")
    out.append("static const ldv_mapinfo_t map_info[N_MAPS] = {\n")
    for m in range(14):
        w, h = len(tiles[m][0]), len(tiles[m])
        out.append(f'    {{"{NAMES[m]}", {w}, {h}, {KINDS[m]}, {PALS[m]}, {ZONES[m]}, {INN[m]}}},\n')
    out.append("};\n")
    out.append("static const uint16_t map_off[N_MAPS] = {" + ", ".join(str(o) for o in offs) + "};\n")
    vals = [str(v) for v in blob]
    lines = [",".join(vals[i:i + 32]) for i in range(0, len(vals), 32)]
    out.append("static const uint8_t map_tiles[] = {\n" + ",\n".join(lines) + "\n};\n")
    out.append("static const ldv_warp_t warps[N_WARPS] = {\n" + "".join(
        "    {%d, %d, %d, %d, %d, %d, %d},\n" % w for w in warps) + "};\n")
    out.append("static const ldv_chest_t chests[N_CHESTS] = {\n" + "".join(
        "    {%d, %d, %d, %d, %d, %d, %d},\n" % c for c in chests) + "};\n")
    out.append("static const ldv_npc_t npcs[N_NPCS] = {\n" + "".join(
        "    {%d, %d, %d, %d},\n" % n for n in npcs) + "};\n")
    out.append("static const ldv_boss_t bosses[N_BOSSES] = {\n" + "".join(
        "    {%d, %d, %d, %d, %d, %d},\n" % b for b in bosses) + "};\n")
    (root / "src" / "ldv").mkdir(parents=True, exist_ok=True)
    (root / "src" / "ldv" / "ldv_maps.inc").write_text("".join(out), encoding="utf-8")

    print(f"start cell {start}, {len(warps)} warps, {len(chests)} chests, {len(npcs)} npcs, {len(blob)} map bytes")
    if "--show" in sys.argv:
        for m in range(14):
            print(f"--- {m} {NAMES[m]}")
            print("\n".join(chars[m]))


if __name__ == "__main__":
    main()
