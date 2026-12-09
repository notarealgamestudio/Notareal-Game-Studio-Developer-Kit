"""The world of Super Moonlight Holler: every area as code (ground, overlay objects, warps, things to use).

Area blob layout (read by src/world.c):
  u8 w, h, set, music, nwarps, nspots, flags, pad
  ground  w*h bytes      overlay  w*h bytes
  warps   nwarps * 8:  x, y, w, h, dest area, dest x, dest y, facing
  spots   nspots * 4:  x, y, kind, arg
"""
from __future__ import annotations

import random

import sets as SETS

# facing
D_DOWN, D_UP, D_LEFT, D_RIGHT = 0, 1, 2, 3
# spot kinds
SP_SIGN, SP_BED, SP_BIN, SP_SHOP, SP_MAIL, SP_TV, SP_HUTCH, SP_MILL, SP_ARCADE, SP_BOARD, SP_BUNDLE, SP_WELL, \
    SP_MINE, SP_STOVE, SP_COUNTER, SP_RANCH, SP_COOP, SP_CART, SP_BUS, SP_STAND, SP_LETTER, SP_CHEST, SP_GATE, SP_FRIDGE = range(24)
# minecart stops (where you step off) and the bus: filled in by build()
CARTS = []
BUS = []
# area flags
F_INDOOR, F_FARM, F_FISH = 1, 2, 4

AREAS = []
NAMES = {}


class Area:
    def __init__(self, name, w, h, tset, music=0, flags=0):
        self.name, self.w, self.h, self.set, self.music, self.flags = name, w, h, tset, music, flags
        self.g = [[0] * w for _ in range(h)]
        self.o = [[0] * w for _ in range(h)]
        self.warps = []
        self.spots = []
        self.npc_spots = {}
        self.rnd = random.Random(name)
        NAMES[name] = len(AREAS)
        AREAS.append(self)

    # -- ground
    def ground(self, x, y, mt):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.g[y][x] = self.set[mt] if isinstance(mt, str) else mt

    def fill(self, x0, y0, x1, y1, names):
        names = names if isinstance(names, (list, tuple)) else [names]
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.ground(x, y, self.rnd.choice(names))

    def water(self, cells):
        cells = set(cells)
        for (x, y) in cells:
            m = 0
            if (x, y - 1) not in cells: m |= 1
            if (x + 1, y) not in cells: m |= 2
            if (x, y + 1) not in cells: m |= 4
            if (x - 1, y) not in cells: m |= 8
            self.ground(x, y, f"water{m}")
            self.o[y][x] = 0

    def water_rect(self, x0, y0, x1, y1):
        self.water([(x, y) for y in range(y0, y1 + 1) for x in range(x0, x1 + 1)])

    def water_blob(self, cx, cy, rx, ry):
        self.water([(x, y) for y in range(cy - ry, cy + ry + 1) for x in range(cx - rx, cx + rx + 1)
                    if ((x - cx) / (rx + 0.5)) ** 2 + ((y - cy) / (ry + 0.5)) ** 2 <= 1])

    # -- overlay
    def put(self, name, x, y):
        if name in self.set.objects:
            w, h, ids = self.set.objects[name]
            for r in range(h):
                for c in range(w):
                    if 0 <= x + c < self.w and 0 <= y + r < self.h:
                        self.o[y + r][x + c] = ids[r * w + c]
        else:
            self.o[y][x] = self.set[name]

    def free(self, x, y, w=1, h=1):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                if not (0 <= xx < self.w and 0 <= yy < self.h):
                    return False
                if self.o[yy][xx] or self.set.mt.props[self.g[yy][xx]] & 1:
                    return False
        return True

    def scatter(self, names, n, x0, y0, x1, y1, w=1, h=1, avoid=()):
        names = names if isinstance(names, (list, tuple)) else [names]
        placed = 0
        tries = 0
        while placed < n and tries < n * 30:
            tries += 1
            x, y = self.rnd.randint(x0, x1), self.rnd.randint(y0, y1)
            if any(ax0 <= x <= ax1 and ay0 <= y <= ay1 for ax0, ay0, ax1, ay1 in avoid):
                continue
            if self.free(x, y, w, h):
                self.put(self.rnd.choice(names), x, y)
                placed += 1

    def tree_border(self, gaps=(), kinds=("oak", "pine"), depth=2):
        """Trees along the edges (each tree is 2x3), leaving gaps (x0, y0, x1, y1) for exits."""
        def gap(x, y):
            return any(x0 <= x <= x1 and y0 <= y <= y1 for x0, y0, x1, y1 in gaps)
        for y in range(-1, self.h, 2):
            for x in list(range(0, depth * 2, 2)) + list(range(self.w - depth * 2, self.w, 2)):
                if not gap(x, y) and not gap(x + 1, y + 2):
                    self.put(self.rnd.choice(kinds), x, y)
        for x in range(0, self.w, 2):
            for y in list(range(-1, depth * 2 - 1, 2)) + list(range(self.h - depth * 2 - 1, self.h - 2, 2)):
                if not gap(x, y + 2) and not gap(x + 1, y + 2):
                    self.put(self.rnd.choice(kinds), x, y)
        self._woods = (gap, depth)

    def seal_woods(self):
        """The border trees overlap, so their trunks get covered: make the woods themselves solid
        (done last, after every fill, path and lake has been laid)."""
        if not hasattr(self, "_woods"):
            return
        gap, depth = self._woods
        sand = self.set["sand"]
        soft = {self.set[n] for n in ("grass0", "grass1", "grass2", "sand")}
        for y in range(self.h):
            for x in range(self.w):
                edge = x < depth * 2 or x >= self.w - depth * 2 or y < depth * 2 - 1 or y >= self.h - depth * 2 + 1
                if edge and self.o[y][x] and self.g[y][x] in soft and not gap(x, y):
                    self.g[y][x] = self.set["sand_wall" if self.g[y][x] == sand else "grass_wall"]

    def building(self, x, y, w, tag, door=None, windows=(), sign=None, chimney=None):
        """A house front w wide, 5 tall; (x, y) is where a 4-tall house would start (it grows one row up)."""
        y -= 1
        for c in range(w):
            part = "L" if c == 0 else ("R" if c == w - 1 else "M")
            for r in range(5):
                p = part
                if r == 0 and c == chimney: p = "chim"
                if r == 1 and c == sign: p = "sign"
                if r in (2, 3) and c in windows: p = "win"
                if r == 3 and c == door: p = "doortop"
                if r == 4 and c == door: p = "door"
                self.o[y + r][x + c] = self.set[f"b{tag}.{p}.{r}"]
        return (x + door, y + 4) if door is not None else None

    def yard(self, x, y, w, door=None, beds=("bed_pink", "bed_sun")):
        """Sims-style front yard for the house built at (x, y) w wide: flower beds along the front, a mailbox."""
        row = y + 4
        for c in range(w):
            if door is not None and abs(c - door) <= 0:
                continue
            if 0 <= row < self.h and not self.o[row][x + c]:
                self.o[row][x + c] = self.set[beds[c % 2]]
        if door is not None and x + door + 2 < self.w and "mailbox" in self.set.mt.names:
            mx = x + door + 1
            if row + 1 < self.h and not self.o[row + 1][mx]:
                self.o[row + 1][mx] = self.set["mailbox"]

    def hedge_row(self, x0, x1, y):
        for x in range(x0, x1 + 1):
            self.o[y][x] = self.set["hedge_l" if x == x0 else ("hedge_r" if x == x1 else "hedge_m")]

    def clear_o(self, x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                if 0 <= x < self.w and 0 <= y < self.h:
                    self.o[y][x] = 0

    # -- links
    def warp(self, x, y, w, h, dest, dx, dy, face):
        self.warps.append((x, y, w, h, dest, dx, dy, face))

    def door(self, cell, dest, dx, dy):
        """A building door: stepping into it goes inside.  The door cell itself is made walkable."""
        x, y = cell
        self.warps.append((x, y, 1, 1, dest, dx, dy, D_UP))
        self.door_cells = getattr(self, "door_cells", []) + [(x, y)]

    def spot(self, x, y, kind, arg=0):
        self.spots.append((x, y, kind, arg))

    def npc(self, who, x, y):
        self.npc_spots[who] = (x, y)

    def pad(self):
        """Rooms smaller than the screen are centred in a 16x14 frame of empty (black) cells."""
        self.seal_woods()
        W, H = max(self.w, 16), max(self.h, 14)
        self.ox, self.oy = (W - self.w) // 2, (H - self.h) // 2
        if (W, H) == (self.w, self.h):
            return
        g = [[0] * W for _ in range(H)]
        o = [[0] * W for _ in range(H)]
        for y in range(self.h):
            for x in range(self.w):
                g[y + self.oy][x + self.ox] = self.g[y][x]
                o[y + self.oy][x + self.ox] = self.o[y][x]
        self.g, self.o, self.w, self.h = g, o, W, H

    def blob(self, areas_by_name):
        ox, oy = self.ox, self.oy
        out = bytearray([self.w, self.h, SET_IDS[self.set.name], self.music, len(self.warps), len(self.spots),
                         self.flags, 0])
        doors = {(x + ox, y + oy) for x, y in getattr(self, "door_cells", [])}
        for y in range(self.h):
            out += bytes(self.g[y])
        for y in range(self.h):
            out += bytes(self.o[y])
        for (x, y, w, h, dest, dx, dy, face) in self.warps:
            d = areas_by_name[dest]
            out += bytes((x + ox, y + oy, w, h, NAMES[dest], dx + d.ox, dy + d.oy, face))
        for (x, y, k, a) in self.spots:
            out += bytes((x + ox, y + oy, k, a))
        return bytes(out)


SET_IDS = {"farm": 0, "town": 1, "indoor": 2, "mine": 3, "holler": 4}


def build(sets):
    farmset, townset, inset, mineset = sets["farm"], sets["town"], sets["indoor"], sets["mine"]
    holset = sets["holler"]
    G = ["grass0", "grass0", "grass1", "grass2"]

    # ------------------------------------------------------------------ the farm
    f = Area("farm", 64, 48, farmset, music=0, flags=F_FARM | F_FISH)
    f.fill(0, 0, 63, 47, G)
    f.tree_border(gaps=[(60, 18, 63, 23), (28, 44, 33, 47), (0, 22, 3, 27)])
    f.fill(10, 8, 16, 9, "path0")              # porch path
    f.fill(12, 9, 13, 19, ["path0", "path1"])  # path down to the field
    f.fill(13, 19, 63, 20, ["path0", "path1"])  # road east to town
    f.fill(30, 20, 31, 47, ["path0", "path1"])  # road south to the lake
    f.fill(0, 24, 9, 25, ["path0", "path1"])   # trail west to the meadow
    f.fill(9, 20, 10, 25, ["path0"])
    house_door = f.building(8, 4, 6, "r", door=2, windows=(1, 4), chimney=4)
    f.door(house_door, "farmhouse", 4, 9)
    f.yard(8, 4, 6, door=2)
    f.put("mailbox", 15, 7)
    f.put("bin", 16, 7)
    f.spot(15, 7, SP_MAIL)
    f.spot(16, 7, SP_BIN)
    f.spot(17, 7, SP_BIN)
    # guinea pig hutch and its pen
    f.put("hutch", 23, 5)
    for x in range(21, 30):
        f.put("fence_h", x, 3)
        f.put("fence_h", x, 10)
    for y in range(4, 10):
        f.put("fence_v", 21, y)
        f.put("fence_v", 29, y)
    f.clear_o(25, 10, 25, 10)  # pen gate
    f.door((24, 6), "hutch", 4, 8)
    f.spot(23, 6, SP_HUTCH)
    f.spot(25, 6, SP_HUTCH)
    f.put("sign", 26, 11)
    f.spot(26, 11, SP_SIGN, 1)
    # the coop goes here once Earl builds it (C draws it in; the door only works after that)
    f.door((34, 6), "coop", 4, 8)
    # a couple of fruit trees by the house
    f.put("fruit", 4, 6)
    f.put("fruit", 4, 11)
    # the field: overgrown with weeds, stones, twigs, stumps, logs, a boulder
    field = (14, 22, 52, 41)
    f.scatter(["weeds0", "weeds1"], 110, *field, avoid=[(29, 20, 32, 47)])
    f.scatter(["stone0", "stone1"], 60, *field, avoid=[(29, 20, 32, 47)])
    f.scatter("twig", 45, *field, avoid=[(29, 20, 32, 47)])
    f.scatter("stump", 8, *field, w=2, h=2, avoid=[(28, 19, 33, 47)])
    f.scatter("log", 3, *field, w=2, avoid=[(28, 19, 33, 47)])
    f.put("boulder", 46, 36)
    f.scatter(["oak", "pine"], 10, 40, 6, 58, 16, w=2, h=3)
    f.scatter(["flowers_red", "flowers_yellow", "flowers_white"], 20, 4, 14, 60, 44)
    f.water_blob(54, 33, 4, 3)                   # farm pond
    f.put("sign", 59, 21)
    f.spot(59, 21, SP_SIGN, 2)
    f.warp(63, 18, 1, 4, "busstop", 1, 9, D_RIGHT)
    f.warp(28, 47, 6, 1, "lake", 23, 1, D_DOWN)
    f.warp(0, 22, 1, 6, "meadow", 46, 15, D_LEFT)

    # ------------------------------------------------------------------ the farmhouse
    h = Area("farmhouse", 12, 11, inset, music=6, flags=F_INDOOR)
    interior(h, 12, 11, "wall", windows=(3, 8))
    h.put("bed", 1, 2)
    h.spot(1, 2, SP_BED)        # either half of the bed
    h.spot(1, 3, SP_BED)
    h.put("tv", 5, 2)
    h.spot(5, 2, SP_TV)
    h.put("fridge", 9, 1)
    h.spot(9, 1, SP_FRIDGE)
    h.spot(9, 2, SP_FRIDGE)
    h.put("stove", 10, 2)
    h.spot(10, 2, SP_STOVE)
    for x in range(8, 11):
        for y in range(2, 5):
            h.ground(x, y, "tiles")
    h.put("table_one", 9, 6)
    h.put("chair", 8, 6)
    h.put("plant", 1, 8)
    rug(h, 3, 5, 6, 8, "r")
    h.put("sofa_l", 3, 4)
    h.put("sofa_m", 4, 4)
    h.put("sofa_r", 5, 4)
    h.put("flamp", 7, 3)
    h.ground(4, 10, "exit")
    h.warp(4, 10, 1, 1, "farm", 10, 8, D_DOWN)

    # ------------------------------------------------------------------ the guinea pig hutch (inside)
    hu = Area("hutch", 10, 10, inset, music=6, flags=F_INDOOR)
    interior(hu, 10, 10, "wall_g", windows=(2, 7))
    for x in (1, 2, 7, 8):
        hu.put("hay", x, 2)
    hu.put("bowl_food", 4, 2)
    hu.put("bowl_water", 5, 2)
    hu.put("crate", 1, 7)
    hu.ground(4, 9, "exit")
    hu.warp(4, 9, 1, 1, "farm", 24, 7, D_DOWN)
    hu.spot(4, 2, SP_HUTCH, 1)
    hu.spot(5, 2, SP_HUTCH, 1)

    co = Area("coop", 10, 10, inset, music=6, flags=F_INDOOR)
    interior(co, 10, 10, "wall_g", windows=(2, 7))
    co.put("hay", 1, 2)
    co.put("hay", 2, 2)
    co.put("bowl_food", 4, 2)
    co.put("crate", 7, 2)
    co.put("crate", 8, 2)
    co.ground(4, 9, "exit")
    co.warp(4, 9, 1, 1, "farm", 34, 7, D_DOWN)
    co.spot(4, 2, SP_COOP, 0)     # the feeder: put hay in
    co.spot(1, 2, SP_COOP, 0)
    co.spot(2, 2, SP_COOP, 0)
    co.spot(7, 2, SP_COOP, 1)     # nest boxes: eggs
    co.spot(8, 2, SP_COOP, 1)

    # ------------------------------------------------------------------ Mill Meadow (the old windmill, wild pigs)
    m = Area("meadow", 48, 32, farmset, music=1, flags=F_FISH)
    m.fill(0, 0, 47, 31, G)
    m.tree_border(gaps=[(44, 13, 47, 18)])
    m.fill(20, 15, 47, 16, ["path0", "path1"])
    m.put("windmill", 18, 7)
    # wild Kentucky fruit trees: a pawpaw patch and a persimmon by the meadow's edge
    m.put("fruit", 34, 9)
    m.put("fruit", 37, 9)
    m.put("fruit", 30, 21)
    m.spot(20, 12, SP_MILL)
    m.spot(21, 12, SP_MILL)
    m.put("sign", 24, 13)
    m.spot(24, 13, SP_SIGN, 3)
    m.scatter(["flowers_red", "flowers_yellow", "flowers_white", "flowers_pink"], 40, 4, 4, 44, 28)
    m.scatter(["bush", "bush_berry"], 10, 5, 18, 42, 27)
    m.water_blob(34, 24, 4, 2)
    m.scatter(["oak"], 6, 4, 4, 14, 26, w=2, h=3)
    m.warp(47, 13, 1, 5, "farm", 1, 24, D_RIGHT)

    # ------------------------------------------------------------------ Moonlight Holler (the town)
    t = Area("town", 64, 48, townset, music=2)
    t.fill(0, 0, 63, 47, G)
    t.tree_border(gaps=[(0, 20, 3, 25), (30, 44, 35, 47), (60, 20, 63, 25), (30, 0, 35, 3)])
    t.fill(32, 0, 33, 11, ["path0", "path1"])          # north road to the mountain
    t.fill(0, 22, 63, 23, ["path0", "path1"])          # main street
    t.fill(26, 12, 38, 21, ["path0", "path1"])          # town square
    t.fill(32, 23, 33, 47, ["path0", "path1"])          # south road to the lake
    t.fill(8, 12, 9, 21, "path0")
    t.fill(18, 12, 19, 21, "path0")
    t.fill(43, 12, 44, 21, "path0")
    t.fill(8, 24, 9, 30, "path0")
    t.fill(18, 24, 19, 30, "path0")
    t.fill(28, 24, 31, 31, "path0")
    t.fill(42, 24, 43, 30, "path0")
    t.fill(52, 24, 53, 36, "path0")
    store = t.building(5, 8, 7, "r", door=3, windows=(1, 5), sign=3)
    t.door(store, "store", 6, 9)
    quik = t.building(15, 8, 6, "b", door=3, windows=(1,), sign=3)
    t.door(quik, "quikstop", 5, 8)
    lounge = t.building(40, 8, 7, "g", door=3, windows=(1, 5), sign=3, chimney=5)
    t.door(lounge, "lounge", 6, 9)
    clinic = t.building(5, 27, 6, "b", door=3, windows=(1, 4), sign=2)
    t.door(clinic, "clinic", 5, 8)
    smith = t.building(15, 27, 6, "g", door=3, windows=(1,), sign=4, chimney=1)
    t.door(smith, "smithy", 5, 8)
    grange = t.building(24, 28, 9, "r", door=5, windows=(1, 3, 7), sign=5, chimney=2)
    t.door(grange, "grange", 7, 9)
    cottage = t.building(39, 27, 5, "r", door=3, windows=(1,), chimney=1)
    t.door(cottage, "cottage", 4, 8)
    library = t.building(49, 33, 7, "b", door=3, windows=(1, 5), sign=3)
    t.door(library, "library", 6, 9)
    trailer = t.building(50, 8, 5, "g", door=2, windows=(4,))
    t.door(trailer, "trailer", 4, 8)
    t.yard(5, 8, 7, door=3)
    t.yard(15, 8, 6, door=3)
    t.yard(40, 8, 7, door=3)
    t.yard(5, 27, 6, door=3)
    t.yard(15, 27, 6, door=3)
    t.yard(24, 28, 9, door=5)
    t.yard(39, 27, 5, door=3)
    t.yard(49, 33, 7, door=3)
    t.yard(50, 8, 5, door=2)
    t.hedge_row(26, 29, 12)
    t.hedge_row(35, 38, 21)
    t.put("well", 31, 14)
    t.spot(31, 15, SP_WELL)
    t.spot(32, 15, SP_WELL)
    t.put("board", 35, 13)
    t.spot(35, 14, SP_BOARD)
    t.spot(36, 14, SP_BOARD)
    t.put("bench", 27, 19)
    t.put("bench", 36, 19)
    for x, y in ((39, 12), (25, 21), (39, 21), (12, 21), (47, 21), (20, 32), (47, 32)):
        t.put("lamp", x, y - 1)
    t.scatter(["flowers_red", "flowers_yellow", "flowers_pink", "flowers_white"], 30, 4, 4, 60, 44,
              avoid=[(0, 21, 63, 24), (25, 11, 39, 22)])
    t.scatter(["bush", "oak", "pine"], 12, 4, 36, 46, 42, avoid=[(31, 24, 34, 47)])
    t.put("sign", 61, 21)
    t.spot(61, 21, SP_SIGN, 4)
    t.put("sign", 34, 44)
    t.spot(34, 44, SP_SIGN, 5)
    t.put("barrel", 12, 11)
    t.put("crate", 13, 11)
    # the Holler Chapel, north of the square
    chapel = t.building(21, 8, 7, "b", door=3, windows=(1, 5), sign=4)
    t.door(chapel, "church", 7, 11)
    t.yard(21, 8, 7, door=3)
    t.warp(0, 20, 1, 6, "busstop", 38, 9, D_LEFT)
    t.warp(30, 0, 6, 1, "mountain", 24, 30, D_UP)
    t.warp(63, 20, 1, 6, "hollerroad", 1, 12, D_RIGHT)
    t.put("minecart", 22, 19)
    t.spot(22, 19, SP_CART, 1)
    t.spot(23, 19, SP_CART, 1)
    t.warp(30, 47, 6, 1, "lake", 45, 18, D_LEFT)
    t.npc("pearl", 54, 13)
    t.npc("daisy", 30, 18)
    t.npc("wendell", 46, 24)
    t.npc("hattie", 20, 31)

    # ------------------------------------------------------------------ Owsley Fork Lake
    l = Area("lake", 48, 40, townset, music=3, flags=F_FISH)
    l.fill(0, 0, 47, 39, G)
    l.tree_border(gaps=[(21, 0, 26, 3), (44, 18, 47, 23), (40, 36, 45, 39)])
    l.fill(40, 21, 41, 39, ["path0", "path1"])
    l.fill(23, 0, 24, 14, ["path0", "path1"])
    l.fill(24, 13, 47, 14, ["path0", "path1"])
    l.fill(40, 14, 41, 21, "path0")
    l.fill(42, 20, 47, 21, "path0")
    lake_cells = [(x, y) for y in range(18, 36) for x in range(4, 36)
                  if ((x - 19) / 15.5) ** 2 + ((y - 27) / 8.5) ** 2 <= 1]
    l.fill(3, 17, 37, 37, ["sand"])
    l.water(lake_cells)
    for y in range(17, 23):  # the dock
        l.ground(20, y, "path0")
        l.ground(21, y, "path0")
    cabin = l.building(30, 6, 5, "g", door=2, windows=(4,), chimney=1)
    l.door(cabin, "cabin", 4, 8)
    l.put("sign", 26, 15)
    l.spot(26, 15, SP_SIGN, 6)
    # Whisper Mine: a cave mouth in the rocks to the east
    l.put("boulder", 41, 4)
    l.put("boulder", 45, 4)
    l.put("boulder", 39, 6)
    l.fill(42, 8, 43, 12, "path0")
    l.scatter(["bush", "bush_berry", "flowers_white", "flowers_yellow"], 18, 4, 4, 44, 16, avoid=[(22, 0, 25, 16)])
    l.warp(21, 0, 6, 1, "farm", 30, 46, D_UP)
    l.warp(47, 18, 1, 5, "town", 30, 46, D_UP)
    l.warp(40, 39, 6, 1, "beach", 28, 1, D_DOWN)
    l.npc("gus", 21, 20)

    # ------------------------------------------------------------------ shop and home interiors
    shop = Area("store", 14, 11, inset, music=4, flags=F_INDOOR)
    interior(shop, 14, 11, "wall", windows=(3, 10))
    for x in range(1, 13):
        shop.put(f"shelf{x % 4}", x, 1)
    for x in range(3, 11):
        shop.put("counter_m" if x != 6 else "counter_reg", x, 4)
    shop.put("counter_l", 2, 4)
    shop.put("counter_r", 11, 4)
    for x in range(1, 6):
        shop.put("crate" if x % 2 else "barrel", x, 7)
    shop.put("plant", 12, 8)
    shop.spot(6, 4, SP_SHOP, 0)
    shop.spot(7, 4, SP_SHOP, 0)
    shop.npc("hobbs", 6, 3)
    shop.ground(6, 10, "exit")
    shop.warp(6, 10, 1, 1, "town", 8, 12, D_DOWN)

    q = Area("quikstop", 12, 10, inset, music=5, flags=F_INDOOR)
    interior(q, 12, 10, "wall_g", windows=(5,))
    q.put("cooler", 1, 1)
    q.put("cooler", 2, 1)
    q.put("cooler", 3, 1)
    for x in range(7, 11):
        q.put(f"shelf{x % 4}", x, 1)
    q.put("counter_l", 6, 4)
    q.put("counter_reg", 7, 4)
    q.put("counter_r", 8, 4)
    q.put("shelf2", 2, 6)
    q.put("shelf3", 3, 6)
    q.put("plant", 10, 7)
    q.spot(7, 4, SP_SHOP, 1)
    q.npc("austin", 7, 3)
    q.ground(5, 9, "exit")
    q.warp(5, 9, 1, 1, "town", 18, 12, D_DOWN)

    lo = Area("lounge", 14, 11, inset, music=5, flags=F_INDOOR)
    interior(lo, 14, 11, "wall", windows=(10,))
    for x in range(1, 8):
        lo.put("counter_m", x, 3)
    lo.put("counter_r", 8, 3)
    for x in range(1, 8, 2):
        lo.put("stool", x, 4)
    lo.put("shelf1", 2, 1)
    lo.put("shelf3", 4, 1)
    lo.put("arcade", 11, 1)
    lo.put("arcade", 12, 1)
    lo.spot(11, 2, SP_ARCADE)
    lo.spot(12, 2, SP_ARCADE)
    lo.put("fireplace", 9, 1)
    lo.put("sofa_l", 5, 8)
    lo.put("sofa_r", 6, 8)
    lo.put("table_one", 3, 7)
    lo.put("table_one", 9, 7)
    lo.put("chair", 2, 7)
    lo.put("chair", 10, 7)
    lo.spot(4, 3, SP_SHOP, 2)
    lo.npc("rosa", 4, 2)
    lo.ground(6, 10, "exit")
    lo.warp(6, 10, 1, 1, "town", 43, 12, D_DOWN)

    cl = Area("clinic", 12, 10, inset, music=4, flags=F_INDOOR)
    interior(cl, 12, 10, "wall_g", windows=(3, 8))
    cl.put("bed", 9, 2)
    cl.put("bed", 10, 2)
    for x in range(2, 7):
        cl.put("counter_m", x, 4)
    cl.put("books0", 1, 1)
    cl.put("plant", 1, 7)
    cl.spot(4, 4, SP_SHOP, 3)
    cl.npc("marlow", 4, 3)
    cl.ground(5, 9, "exit")
    cl.warp(5, 9, 1, 1, "town", 8, 31, D_DOWN)

    sm = Area("smithy", 12, 10, inset, music=4, flags=F_INDOOR)
    interior(sm, 12, 10, "wall", windows=(9,))
    sm.put("furnace", 1, 1)
    sm.put("furnace", 2, 1)
    sm.put("anvil", 5, 3)
    for x in range(6, 10):
        sm.put("counter_m", x, 5)
    sm.put("barrel", 10, 7)
    sm.put("crate", 1, 7)
    sm.spot(7, 5, SP_SHOP, 4)
    sm.npc("hattie", 7, 4)
    sm.ground(5, 9, "exit")
    sm.warp(5, 9, 1, 1, "town", 18, 31, D_DOWN)

    gr = Area("grange", 16, 11, inset, music=6, flags=F_INDOOR)
    interior(gr, 16, 11, "wall", windows=(3, 12))
    gr.put("bundles", 7, 1)
    gr.spot(7, 2, SP_BUNDLE)
    gr.spot(8, 2, SP_BUNDLE)
    gr.put("crate", 1, 6)
    gr.put("crate", 2, 6)
    gr.put("barrel", 13, 7)
    gr.put("table_l", 4, 6)
    gr.put("table_r", 5, 6)
    gr.spot(4, 6, SP_RANCH)       # Earl's livestock & building counter
    gr.spot(5, 6, SP_RANCH)
    gr.ground(7, 10, "exit")
    gr.warp(7, 10, 1, 1, "town", 29, 32, D_DOWN)

    co = Area("cottage", 10, 10, inset, music=6, flags=F_INDOOR)
    interior(co, 10, 10, "wall_g", windows=(2, 7))
    co.put("bed", 1, 2)
    co.put("stove", 7, 2)
    co.put("fridge", 8, 1)
    co.put("table_one", 5, 5)
    co.put("chair", 4, 5)
    co.npc("june", 6, 3)
    co.ground(4, 9, "exit")
    co.warp(4, 9, 1, 1, "town", 42, 31, D_DOWN)

    li = Area("library", 14, 11, inset, music=6, flags=F_INDOOR)
    interior(li, 14, 11, "wall", windows=(6,))
    for x in range(1, 13):
        if x not in (6, 7):
            li.put(f"books{x % 3}", x, 1)
    for x in (2, 3, 10, 11):
        li.put(f"books{x % 3}", x, 4)
    li.put("table_l", 5, 6)
    li.put("table_r", 6, 6)
    li.put("chair", 4, 6)
    li.put("counter_m", 8, 7)
    li.put("counter_r", 9, 7)
    li.spot(8, 7, SP_COUNTER, 0)
    li.npc("ivy", 8, 6)
    li.ground(6, 10, "exit")
    li.warp(6, 10, 1, 1, "town", 52, 37, D_DOWN)

    tr = Area("trailer", 10, 10, inset, music=6, flags=F_INDOOR)
    interior(tr, 10, 10, "wall_g", windows=(5,))
    tr.put("bed", 1, 2)
    tr.put("tv", 4, 2)
    tr.put("stove", 7, 2)
    tr.put("table_one", 6, 5)
    tr.put("sofab_l", 3, 6)
    tr.put("sofab_r", 4, 6)
    tr.put("plant", 8, 7)
    tr.ground(4, 9, "exit")
    tr.warp(4, 9, 1, 1, "town", 52, 12, D_DOWN)

    ca = Area("cabin", 10, 10, inset, music=6, flags=F_INDOOR)
    interior(ca, 10, 10, "wall", windows=(3,))
    ca.put("bed", 1, 2)
    ca.put("stove", 7, 2)
    ca.put("barrel", 8, 6)
    ca.put("crate", 1, 7)
    ca.put("table_one", 5, 5)
    ca.spot(5, 5, SP_SHOP, 5)
    ca.ground(4, 9, "exit")
    ca.warp(4, 9, 1, 1, "lake", 32, 10, D_DOWN)

    # the mine floors are made by the game (src/mine.c); this is the entrance cave
    mi = Area("mine", 20, 14, mineset, music=7, flags=0)
    mi.fill(0, 0, 19, 13, ["mfloor0", "mfloor1", "mfloor2"])
    for x in range(20):
        mi.ground(x, 0, "mwall0")
        mi.ground(x, 13, "mwall1")
    for y in range(14):
        mi.ground(0, y, "mwall1")
        mi.ground(19, y, "mwall0")
    mi.ground(9, 13, "stairs_up")
    mi.put("ladder", 10, 3)
    mi.warp(9, 13, 1, 1, "mountain", 10, 8, D_DOWN)

    # ------------------------------------------------------------------ the Bus Stop (between the farm and town)
    b = Area("busstop", 40, 24, townset, music=2)
    b.fill(0, 0, 39, 23, G)
    b.tree_border(gaps=[(0, 9, 3, 14), (36, 9, 39, 14)])
    b.fill(0, 9, 39, 12, ["path0", "path1"])
    b.fill(14, 7, 24, 8, "path0")
    b.put("bus", 15, 4)
    b.put("sign", 21, 7)
    b.spot(21, 7, SP_SIGN, 8)
    b.spot(18, 7, SP_BUS, 0)
    b.spot(19, 7, SP_BUS, 0)
    b.fill(6, 13, 11, 15, "path1")
    b.put("minecart", 8, 14)
    b.spot(8, 14, SP_CART, 0)
    b.spot(9, 14, SP_CART, 0)
    b.put("sign", 11, 14)
    b.spot(11, 14, SP_SIGN, 9)
    b.scatter(["flowers_red", "flowers_yellow", "bush"], 14, 4, 14, 35, 19, avoid=[(5, 12, 12, 16)])
    # the farm stand lot: travellers on the road stop here on Saturdays
    b.fill(25, 13, 32, 16, "path1")
    b.put("trailer", 26, 13)
    for x in (26, 27, 28):
        b.spot(x, 14, SP_STAND)
    b.put("sign", 30, 15)
    b.spot(30, 15, SP_SIGN, 13)
    b.warp(0, 9, 1, 4, "farm", 62, 18, D_LEFT)
    b.warp(39, 9, 1, 6, "town", 1, 20, D_RIGHT)

    # ------------------------------------------------------------------ Willow Ridge (the mountain: mine, quarry, lake)
    mt = Area("mountain", 56, 32, townset, music=1, flags=F_FISH)
    mt.fill(0, 0, 55, 31, G)
    mt.tree_border(gaps=[(24, 28, 31, 31)])
    mt.fill(26, 18, 27, 31, ["path0", "path1"])
    mt.fill(8, 17, 52, 18, ["path0", "path1"])
    mt.fill(9, 7, 10, 17, "path0")
    for x, y in ((7, 4), (12, 4), (6, 6), (12, 6)):
        mt.put("boulder", x, y)
    mt.ground(10, 6, "path0")
    mt.spot(10, 6, SP_MINE)
    mt.spot(9, 6, SP_MINE)
    mt.put("sign", 12, 8)
    mt.spot(12, 8, SP_SIGN, 7)
    mt.water_blob(30, 9, 8, 4)
    mt.fill(42, 6, 52, 15, ["path1"])                 # the quarry floor (rocks come back every morning)
    mt.put("sign", 41, 16)
    mt.spot(41, 16, SP_SIGN, 12)
    mt.put("minecart", 16, 15)
    mt.spot(16, 15, SP_CART, 2)
    mt.spot(17, 15, SP_CART, 2)
    mt.scatter(["oak", "pine"], 8, 4, 20, 22, 26, w=2, h=3)
    mt.scatter(["bush", "flowers_white", "flowers_pink"], 16, 4, 19, 50, 27, avoid=[(25, 17, 28, 31)])
    mt.warp(24, 31, 6, 1, "town", 30, 1, D_DOWN)

    # ------------------------------------------------------------------ Driftwood Beach
    be = Area("beach", 56, 28, townset, music=3, flags=F_FISH)
    be.fill(0, 0, 55, 27, ["sand"])
    be.fill(0, 0, 55, 2, G)
    for x in range(0, 56, 4):
        if not 26 <= x <= 33:
            be.put("palm", x, -1)
    be.water_rect(0, 18, 55, 27)
    be.water_blob(44, 12, 3, 2)                       # a tide pool
    for y in range(14, 24):                           # the pier
        be.ground(30, y, "path0")
        be.ground(31, y, "path0")
    be.put("sign", 33, 4)
    be.spot(33, 4, SP_SIGN, 10)
    be.put("minecart", 8, 4)
    be.spot(8, 4, SP_CART, 3)
    be.spot(9, 4, SP_CART, 3)
    be.put("log", 20, 9)
    be.put("log", 38, 14)
    be.warp(28, 0, 6, 1, "lake", 40, 38, D_UP)

    # ------------------------------------------------------------------ Sundown Flats (the desert, by bus)
    de = Area("desert", 48, 32, townset, music=3, flags=F_FISH)
    de.fill(0, 0, 47, 31, ["sand"])
    de.tree_border(kinds=("palm",))
    de.put("bus", 6, 4)
    de.spot(9, 7, SP_BUS, 1)
    de.spot(8, 7, SP_BUS, 1)
    de.water_blob(30, 20, 5, 3)                       # the oasis
    post = de.building(18, 7, 6, "r", door=3, windows=(1,), sign=4)
    de.door(post, "tradepost", 5, 8)
    de.put("sign", 25, 9)
    de.spot(25, 9, SP_SIGN, 11)
    de.scatter("cactus", 22, 4, 4, 43, 27, w=1, h=2, avoid=[(4, 3, 12, 9), (16, 3, 26, 11), (24, 16, 36, 24)])

    tp = Area("tradepost", 12, 10, inset, music=4, flags=F_INDOOR)
    interior(tp, 12, 10, "wall", windows=(9,))
    for x in range(4, 8):
        tp.put("counter_m", x, 4)
    tp.put("barrel", 1, 2)
    tp.put("crate", 10, 7)
    tp.put("plant", 1, 7)
    tp.spot(5, 4, SP_SHOP, 6)
    tp.spot(6, 4, SP_SHOP, 6)
    tp.ground(5, 9, "exit")
    tp.warp(5, 9, 1, 1, "desert", post[0], post[1] + 1, D_DOWN)   # just outside the trading post door

    ch = Area("church", 16, 13, inset, music=6, flags=F_INDOOR)
    interior(ch, 16, 13, "wall", windows=())
    for x in (3, 6, 9, 12):
        ch.put("stained", x, 0)
    ch.put("altar", 7, 1)
    ch.put("pulpit", 8, 3)
    for y in (6, 8, 10):
        for x in (2, 3, 4, 5, 10, 11, 12, 13):
            ch.put("pew", x, y)
    ch.put("plant", 1, 1)
    ch.put("plant", 14, 1)
    ch.ground(7, 12, "exit")
    ch.warp(7, 12, 1, 1, "town", 24, 12, D_DOWN)
    ch.npc("amos", 7, 3)

    # the Dirt Road Brawler stage (what's on the arcade screen)
    st = Area("arcadestage", 16, 14, townset, music=5)
    st.fill(0, 0, 15, 13, G)
    for x in range(-1, 16, 2):
        st.put("pine" if x % 4 else "oak", x, -1)
        st.put("oak" if x % 4 else "pine", x + 1, 1)
    for x in range(16):
        st.put("fence_h", x, 8)
    st.fill(0, 9, 15, 13, ["path0", "path1"])


    # ------------------------------------------------------------------ Holler Road (east of town)
    hr = Area("hollerroad", 56, 30, holset, music=2)
    hr.fill(0, 0, 55, 29, G)
    hr.tree_border(gaps=[(0, 12, 3, 17), (52, 17, 55, 20)])
    hr.fill(0, 12, 55, 13, ["path0", "path1"])               # Holler Road itself
    hr.fill(44, 14, 55, 19, ["path0", "path1"])             # the lane down to the old works
    # Rebecca & Stephen's single-wide: white siding, brown tin roof, brown trim
    hr.put("singlewide", 8, 6)
    hr.door((13, 8), "rstrailer", 33, 9)
    hr.put("front_steps", 13, 9)
    hr.put("back_steps", 11, 5)
    hr.warp(11, 5, 1, 1, "rstrailer", 24, 2, D_DOWN)
    hr.fill(13, 10, 13, 11, "path0")
    # the coop beside the trailer, inside the fenced yard that runs to the front
    hr.put("coop", 17, 6)
    for x in range(6, 24):
        hr.put("fence_h", x, 3)
        if x != 13:
            hr.put("fence_h", x, 11)
    for y in range(4, 11):
        hr.put("fence_v", 6, y)
        hr.put("fence_v", 23, y)
    for x, y in ((6, 3), (23, 3), (6, 11), (23, 11)):
        hr.put("fence_post", x, y)
    hr.put("gate_open", 13, 11)
    hr.put("clothesline", 19, 9)
    hr.put("clothesline", 20, 9)
    hr.put("mailbox", 15, 10)
    hr.put("sign", 11, 10)
    hr.spot(11, 10, SP_SIGN, 14)
    hr.scatter(["flowers_yellow", "flowers_white"], 5, 7, 4, 22, 10, avoid=[(8, 4, 15, 10), (16, 5, 21, 8)])
    # Walton Market and its parking lot
    hr.put("walton", 34, 2)
    hr.door((38, 5), "walton", 8, 9)
    hr.door((39, 5), "walton", 9, 9)
    hr.fill(28, 6, 53, 11, ["asphalt0", "asphalt1"])
    for x in range(30, 53, 3):
        hr.ground(x, 8, "lot_line")
        hr.ground(x, 9, "lot_line")
    hr.fill(38, 6, 39, 11, "asphalt0")
    hr.put("car_blue", 31, 8)
    hr.put("car_red", 46, 9)
    hr.put("car_blue", 49, 8)
    hr.put("corral", 42, 7)
    hr.put("sign", 33, 5)
    hr.spot(33, 5, SP_SIGN, 15)
    # the chained gate down to the Chocolate Works (Eric has the key)
    for y in range(17, 21):
        hr.put("gate_chain", 52, y)
    hr.put("sign", 50, 16)
    hr.spot(50, 16, SP_SIGN, 16)
    hr.scatter(["bush", "oak", "pine", "flowers_red", "flowers_pink"], 22, 4, 16, 42, 26, avoid=[(0, 11, 55, 14)])
    hr.warp(0, 12, 1, 6, "town", 62, 20, D_LEFT)
    hr.warp(55, 17, 1, 4, "chocworks", 1, 13, D_RIGHT)
    hr.npc("stephenjr", 10, 10)

    # ------------------------------------------------------------------ the single-wide, inside
    # left to right: bath | bedroom + walk-in closet | hall laundry | kitchen (back door) | living room
    # (front door, second bath across from it) | cut-out wall -> connector -> bedroom 2 (left/up) and the
    # chicken & guinea pig room (right/down)
    rs = Area("rstrailer", 52, 12, inset, music=6, flags=F_INDOOR)
    interior(rs, 52, 12, "wall_g", windows=(9, 26, 46))
    def wallv(x, y0, y1, gaps=()):
        for y in range(y0, y1 + 1):
            if y not in gaps:
                rs.ground(x, y, "wall_top")
    def wallh(y, x0, x1, gaps=()):
        for x in range(x0, x1 + 1):
            if x not in gaps:
                rs.ground(x, y, "wall_top")
    # hallway runs along rows 8-10; rooms open onto it
    wallv(6, 1, 10, gaps=(9,))           # bath 1 | bedroom
    wallv(16, 1, 7)                      # bedroom | laundry hall
    wallh(7, 7, 15, gaps=(11,))          # bedroom door to the hall
    wallv(13, 2, 4, gaps=())             # the walk-in closet wall
    wallh(5, 13, 15, gaps=(14,))
    rs.fill(1, 2, 5, 8, "tiles")
    rs.fill(30, 2, 35, 4, "tiles")
    rs.put("toilet", 1, 2)
    rs.put("tub", 3, 2)
    rs.put("vanity", 1, 5)
    rs.put("bed", 8, 2)
    rs.put("bed", 9, 2)
    rs.put("tv", 11, 2)
    rs.put("closet", 14, 2)
    rs.put("closet", 15, 2)
    rs.put("washer", 17, 2)
    rs.put("dryer", 18, 2)
    rs.put("stove", 22, 2)
    rs.put("fridge", 21, 2)
    rs.put("counter_l", 25, 2)
    rs.put("counter_r", 26, 2)
    rs.spot(22, 3, SP_STOVE)
    rs.put("table_one", 24, 5)
    rs.put("chair", 23, 5)
    rs.ground(24, 1, "exit")             # the kitchen back door
    rs.warp(24, 1, 1, 1, "hollerroad", 11, 4, D_UP)
    wallv(29, 1, 7)                      # kitchen | living room
    # second bathroom, across from the front door
    wallh(5, 30, 35, gaps=(32,))
    wallv(36, 1, 5)
    rs.put("toilet", 30, 2)
    rs.put("vanity", 34, 2)
    rs.put("sofab_l", 31, 7)
    rs.put("sofab_m", 32, 7)
    rs.put("sofab_r", 34, 7)
    rs.put("tv", 37, 2)
    rs.put("plant", 37, 6)
    rs.ground(33, 11, "exit")            # the front door
    rs.warp(33, 11, 1, 1, "hollerroad", 13, 10, D_DOWN)
    # the cut-out: the wall right of the living room is open from row 2 to 10
    wallv(39, 1, 1)
    # connector, then the branch: bedroom 2 up/left, the animal room down/right
    wallv(41, 1, 10, gaps=(4, 8))
    wallh(6, 42, 50)
    rs.put("bed", 43, 2)
    rs.put("books0", 46, 2)
    rs.put("chair", 48, 3)
    rs.put("incubator", 42, 7)
    rs.put("chicktank", 44, 7)
    rs.put("bowl_food", 47, 7)
    rs.put("bowl_water", 48, 7)
    rs.fill(42, 9, 45, 10, ["shavings0", "shavings1"])
    rs.put("piggrid", 48, 9)
    rs.npc("rebecca", 32, 9)
    rs.npc("stephen", 25, 9)

    # ------------------------------------------------------------------ Walton Market
    wm = Area("walton", 18, 11, inset, music=5, flags=F_INDOOR)
    interior(wm, 18, 11, "wall_g", windows=(4, 13))
    wm.fill(1, 2, 16, 9, "tiles")
    for x in range(1, 7):
        wm.put(f"shelf{x % 4}", x, 2)
    for x in range(11, 17):
        wm.put(f"shelf{(x + 1) % 4}", x, 2)
    wm.put("cooler", 1, 5)
    wm.put("cooler", 2, 5)
    for x in range(11, 15):
        wm.put("walton_counter", x, 6)
    wm.spot(12, 6, SP_SHOP, 7)
    wm.spot(13, 6, SP_SHOP, 7)
    wm.put("pallet", 5, 6)
    wm.put("lockers", 16, 5)
    wm.put("desk_pc", 16, 7)
    wm.put("plant", 8, 2)
    wm.ground(8, 10, "exit")
    wm.warp(8, 10, 1, 1, "hollerroad", 38, 7, D_DOWN)
    wm.npc("eric", 12, 5)

    # ------------------------------------------------------------------ the Chocolate Works ruins
    cw = Area("chocworks", 40, 28, holset, music=17)
    cw.fill(0, 0, 39, 27, G)
    cw.tree_border(gaps=[(0, 11, 3, 15)])
    cw.fill(0, 12, 14, 14, ["path0", "path1"])
    cw.fill(8, 4, 33, 23, ["concrete0", "concrete1", "concrete0"])
    for x in range(8, 34):
        cw.put("brick" if x % 5 else "brick_broken", x, 4)
    for y in range(5, 24):
        if not 11 <= y <= 15:
            cw.put("brick" if y % 4 else "brick_broken", 8, y)
        cw.put("brick", 33, y)
    for x in range(8, 34):
        if not 18 <= x <= 22:
            cw.put("brick" if x % 3 else "brick_broken", x, 23)
    cw.put("smokestack", 12, 1)
    cw.put("smokestack", 28, 1)
    cw.put("factory_sign", 19, 5)
    cw.spot(19, 6, SP_SIGN, 17)
    cw.spot(20, 6, SP_SIGN, 17)
    for x in range(12, 22):
        cw.put("conveyor", x, 9)
    cw.scatter(["rubble"], 18, 10, 6, 31, 21, avoid=[(8, 11, 33, 15), (12, 9, 22, 9)])
    cw.water_rect(18, 24, 22, 27)
    for y in range(24, 28):
        for x in (19, 20, 21):
            cw.ground(x, y, "bridge")
    # Grandpa Walt's three letters, hidden in the ruins
    for k, (x, y) in enumerate(((11, 7), (30, 19), (27, 8))):
        cw.put("letter", x, y)
        cw.spot(x, y, SP_LETTER, k)
    cw.warp(0, 11, 1, 5, "hollerroad", 54, 17, D_LEFT)

    CARTS[:] = [("busstop", 8, 15), ("town", 22, 20), ("mountain", 16, 16), ("beach", 8, 5)]
    BUS[:] = [("busstop", 18, 8), ("desert", 8, 8)]
    widen_exits()
    return AREAS


def widen_exits():
    """Indoor exits are three tiles wide (the gap in the bottom wall and the warp), so nobody has to
    line up exactly with the doorway."""
    for a in AREAS:
        new = []
        for (x, y, w, h, dest, dx, dy, face) in a.warps:
            if w == 1 and h == 1 and "exit" in a.set.mt.names and a.g[y][x] == a.set["exit"]:
                for xx in (x - 1, x + 1):
                    if 0 < xx < a.w - 1:
                        a.g[y][xx] = a.set["exit"]
                        a.o[y][xx] = 0
                new.append((x - 1, y, 3, 1, dest, dx, dy, face))
            else:
                new.append((x, y, w, h, dest, dx, dy, face))
        a.warps[:] = new


def interior(a, w, h, wallname, windows=()):
    a.fill(0, 0, w - 1, h - 1, ["floor0", "floor1"])
    for x in range(w):
        a.ground(x, 0, "wall_top")
        a.ground(x, 1, (wallname + "_win") if x in windows else (wallname + "_dots" if x % 2 else wallname))
        a.ground(x, h - 1, "wall_top")
    for y in range(h):
        a.ground(0, y, "wall_top")
        a.ground(w - 1, y, "wall_top")


def rug(a, x0, y0, x1, y1, c):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            v = ("t" if y == y0 else ("b" if y == y1 else "")) + ("l" if x == x0 else ("r" if x == x1 else ""))
            a.ground(x, y, f"rug_{c}_{v or 'c'}")
