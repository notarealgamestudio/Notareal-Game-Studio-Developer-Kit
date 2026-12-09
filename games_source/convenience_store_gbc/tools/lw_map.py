"""Lakewood Daydream: map layouts. Each map is a grid of metatile names plus doors and named spots.

Lakewood, WA (fictionalised): American Lake to the south-west, Gravelly Lake mid-north, Lake Steilacoom north-west,
the International District along South Tacoma Way on the east side, Towne Center in the middle, the base fence along
the south edge and I-5 down the east edge (north exit leads to Tacoma).
"""

import lw_art as A

W, H = 80, 64


def S(prefix):
    return [f"{prefix}{i}" for i in range(A.SIGN_N[prefix])]


class Map:
    def __init__(self, name, w, h, fill):
        self.name, self.w, self.h = name, w, h
        self.g = [[fill] * w for _ in range(h)]
        self.doors = []   # (x, y, to_map, to_x, to_y)
        self.spots = {}   # NAME -> (x, y)

    def put(self, x, y, m):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.g[y][x] = m

    def rect(self, x0, y0, x1, y1, m):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.put(x, y, m)

    def get(self, x, y):
        return self.g[y][x]


def road_h(m, y, x0, x1):
    for x in range(x0, x1 + 1):
        if m.get(x, y).startswith("road_n") or m.get(x, y).startswith("road_s") or m.get(x, y) == "road_x":
            m.put(x, y, "road_x"); m.put(x, y + 1, "road_x")
        else:
            m.put(x, y, "road_w"); m.put(x, y + 1, "road_e")


def road_v(m, x, y0, y1):
    for y in range(y0, y1 + 1):
        if m.get(x, y) in ("road_w", "road_e", "road_x"):
            m.put(x, y, "road_x"); m.put(x + 1, y, "road_x")
        else:
            m.put(x, y, "road_s"); m.put(x + 1, y, "road_n")


def sidewalks(m):
    """Every walkable non-road cell touching a road becomes sidewalk."""
    roads = {"road_w", "road_e", "road_n", "road_s", "road_x", "cross_h", "cross_v"}
    for y in range(m.h):
        for x in range(m.w):
            if m.get(x, y) in ("grass", "grass2", "flowers"):
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    xx, yy = x + dx, y + dy
                    if 0 <= xx < m.w and 0 <= yy < m.h and m.get(xx, yy) in roads:
                        m.put(x, y, "sidewalk")
                        break


def crosswalks(m):
    """Mark the cells just outside each intersection as crosswalks."""
    for y in range(1, m.h - 1):
        for x in range(1, m.w - 1):
            if m.get(x, y) != "road_x":
                continue
            for dx, dy, kind in ((1, 0, "cross_v"), (-1, 0, "cross_v"), (0, 1, "cross_h"), (0, -1, "cross_h")):
                xx, yy = x + dx, y + dy
                if m.get(xx, yy) in ("road_w", "road_e") and kind == "cross_v":
                    pass
            # keep simple: crosswalks are painted by explicit calls


def lake(m, x0, y0, x1, y1):
    m.rect(x0, y0, x1, y1, "water")
    for x in range(x0 + 1, x1):
        m.put(x, y0, "shore_n"); m.put(x, y1, "shore_s")
    for y in range(y0 + 1, y1):
        m.put(x0, y, "shore_w"); m.put(x1, y, "shore_e")
    m.put(x0, y0, "shore_nw"); m.put(x1, y0, "shore_ne"); m.put(x0, y1, "shore_sw"); m.put(x1, y1, "shore_se")


def house(m, x, y):
    """2x2 house, door at (x+1, y+1) facing south."""
    m.put(x, y, "roof_l"); m.put(x + 1, y, "roof_r"); m.put(x, y + 1, "house_win"); m.put(x + 1, y + 1, "house_door")


def building(m, x0, y0, w, h, front=None):
    """Flat-roofed block; bottom row is the front wall. front: list of metatile names for the front row."""
    m.rect(x0, y0, x0 + w - 1, y0 + h - 3, "flat_roof")
    m.rect(x0, y0 + h - 2, x0 + w - 1, y0 + h - 2, "roof_edge")
    for i in range(w):
        m.put(x0 + i, y0 + h - 1, (front[i] if front and i < len(front) else "office"))


def lakewood():
    m = Map("LAKEWOOD", W, H, "grass")
    # border of trees, north and west
    for x in range(W):
        m.put(x, 0, "tree")
    for y in range(H):
        m.put(0, y, "tree")
    # ---- lakes
    lake(m, 2, 2, 11, 8)            # Lake Steilacoom
    lake(m, 40, 15, 51, 25)         # Gravelly Lake
    lake(m, 2, 37, 27, 58)          # American Lake
    m.put(14, 47, "water")
    # ---- I-5 down the east edge: two lanes each way + barriers
    for y in range(0, H):
        m.put(72, y, "barrier")
        m.put(73, y, "road_s"); m.put(74, y, "road_s")
        m.put(75, y, "road_n"); m.put(76, y, "road_n")
        m.put(77, y, "barrier")
        for x in range(78, W):
            m.put(x, y, "tree")
    # ---- streets (2 wide)
    road_h(m, 10, 1, 71)            # Steilacoom Blvd
    road_h(m, 30, 1, 71)            # Gravelly Lake Dr
    road_h(m, 50, 28, 71)           # Lakewood Dr south
    road_v(m, 14, 1, 35)            # Hipkins Rd
    road_v(m, 36, 1, 59)            # Bridgeport Way
    road_v(m, 60, 1, 59)            # South Tacoma Way (International District)
    # on-ramp to I-5 at the north end of the frontage: link y=10 road to the freeway
    for x in (72, 77):
        for y in (10, 11):
            m.put(x, y, "road_x")
    for x in (73, 74, 75, 76):
        m.put(x, 10, "road_x"); m.put(x, 11, "road_x")
    sidewalks(m)
    # crosswalks next to the busiest junctions
    for (x, y) in ((60, 9), (61, 9), (60, 12), (61, 12), (36, 29), (37, 29), (36, 32), (37, 32)):
        m.put(x, y, "cross_h")
    for (x, y) in ((59, 30), (59, 31), (62, 30), (62, 31), (35, 10), (35, 11), (38, 10), (38, 11)):
        m.put(x, y, "cross_v")

    # ---- residential grid, north-west (between Hipkins and Bridgeport)
    for row, y in enumerate((14, 18, 22, 26)):
        for col, x in enumerate(range(17, 34, 4)):
            if (row, col) not in ((2, 4),):
                house(m, x, y)
            m.put(x + 2, y + 1, "tree" if (row + col) % 2 else "bush")
    # Austin's mom's place: a house a little apart
    house(m, 5, 14)
    m.spots["MOM_DOOR"] = (6, 15)
    # houses north of Steilacoom
    for x in range(17, 34, 5):
        house(m, x, 4)
        m.put(x + 2, 5, "tree")
    for x in range(42, 58, 5):
        house(m, x, 4)
    m.spots["ESTATE_DOOR"] = (58, 5)     # the last house on the row: Mrs. Okafor's estate sale (hidden quest)
    # ---- Fort Steilacoom Park (north-west, south of the little lake)
    m.rect(2, 13, 12, 28, "grass")
    for (x, y) in ((3, 20), (6, 22), (10, 19), (4, 26), (9, 25), (11, 23), (3, 17), (12, 27), (7, 18)):
        m.put(x, y, "tree")
    m.rect(5, 23, 8, 24, "flowers")
    m.put(9, 21, "produce_stand")       # Moonlight Holler Farms stand at the park market
    m.spots["MH_STAND"] = (9, 21)
    m.put(4, 21, "bench"); m.put(8, 27, "bench")
    m.spots["PARK"] = (6, 21)

    # ---- International District: east side of South Tacoma Way, x 63..71
    # Austin's store (Lakewood Mart) with apartment above it, y 13..17, front faces the road (west side) -> doors face south
    building(m, 63, 13, 2 + len(S("sign_ld")), 4, S("sign_ld") + ["shop_door", "shop_win"])
    m.spots["STORE_DOOR"] = (63 + len(S("sign_ld")), 16)
    m.put(63, 17, "sidewalk"); m.put(64, 17, "bench"); m.put(69, 17, "lamp")
    m.put(62, 15, "cam_pole")      # across the street from Quick Mart, aimed at the door (Chapter 3 clue)
    m.spots["CAM_POLE"] = (62, 15)
    for x in range(63, 72):
        if m.get(x, 17) == "grass":
            m.put(x, 17, "sidewalk")
    # Sharma Spice market
    building(m, 63, 20, 2 + len(S("sign_spice")), 4, S("sign_spice") + ["shop_door", "shop_win"])
    m.spots["SPICE_DOOR"] = (63 + len(S("sign_spice")), 23)
    # Mandir (temple) and the future network HQ
    building(m, 63, 34, 5, 4, S("sign_temple") + ["glass_door", "office"])
    m.spots["TEMPLE_DOOR"] = (63 + len(S("sign_temple")), 37)
    # taco truck and bus stop on the sidewalk
    m.put(63, 25, "taco_truck"); m.spots["TACO"] = (63, 25)
    m.put(63, 41, "bus_stop"); m.spots["BUS"] = (63, 41)
    for y in range(18, 49):
        for x in range(63, 72):
            if m.get(x, y) == "grass" and (x == 63 or y in (18, 19, 24, 25, 33, 38, 39)):
                m.put(x, y, "sidewalk")
    # west side of South Tacoma Way: gym and clinic, x 51..58
    building(m, 51, 13, 8, 4, ["office"] + S("sign_gym") + ["glass_door", "office", "office"][:7 - len(S("sign_gym"))])
    m.spots["GYM_DOOR"] = (52 + len(S("sign_gym")), 16)
    building(m, 52, 34, 6, 4, ["office"] + S("sign_clinic") + ["glass_door", "office", "office"])
    m.spots["CLINIC_DOOR"] = (53 + len(S("sign_clinic")), 37)
    # police station north of Steilacoom on Bridgeport
    building(m, 39, 3, 5, 4, S("sign_pd") + ["glass_door", "office", "office"])
    m.spots["PD_DOOR"] = (39 + len(S("sign_pd")), 6)
    # hospital (respawn) south-east
    building(m, 52, 53, 6, 4, ["office"] + S("sign_hosp") + ["glass_door", "office", "office"])
    m.spots["HOSPITAL_DOOR"] = (53 + len(S("sign_hosp")), 56)
    m.spots["HOSPITAL"] = (53 + len(S("sign_hosp")), 57)
    # Dr. Odile Vane's practice, south shore of Gravelly Lake on Bridgeport Way (Chapter 1)
    building(m, 39, 26, 5, 3, ["office"] + S("sign_vane") + ["glass_door", "office"][:5 - 1 - len(S("sign_vane"))])
    m.spots["VANE_DOOR"] = (40 + len(S("sign_vane")), 28)
    m.put(40 + len(S("sign_vane")), 29, "sidewalk")
    # Towne Center mall + parking
    building(m, 40, 34, 12, 5, (["office", "office"] + S("sign_mall") + ["glass_door", "office", "office", "shop_win", "shop_door",
                                "shop_win", "office"])[:12])
    m.spots["MALL_DOOR"] = (42 + len(S("sign_mall")), 38)
    m.rect(39, 40, 52, 47, "parking")
    m.spots["MALL_LOT"] = (46, 44)
    # ---- final edit: a gas station and the card store on South Tacoma Way, by the bus stop
    building(m, 64, 41, 4, 4, ["office"] + S("sign_gas") + ["glass_door", "office"])
    m.spots["GAS_DOOR"] = (65 + len(S("sign_gas")), 44)
    m.rect(64, 45, 71, 45, "sidewalk")
    m.rect(64, 46, 67, 48, "parking")
    m.put(64, 47, "gas_pump"); m.put(66, 47, "gas_pump")
    building(m, 68, 41, 4, 4, S("sign_cards") + ["glass_door", "office"])
    m.spots["CARDS_DOOR"] = (68 + len(S("sign_cards")), 44)
    # Moonlight Holler Farms delivery truck sign near the store (billboard)
    for i, n in enumerate(S("sign_mh")):
        m.put(64 + i, 27, n)
    m.spots["MH_BILLBOARD"] = (65, 28)
    # rail line (Sounder) east-west south of Lakewood Dr
    for x in range(28, 72):
        if m.get(x, 54).startswith("road") or m.get(x, 54) == "cross_h":
            continue
        if m.get(x, 54) in ("grass", "sidewalk"):
            m.put(x, 54, "rail")
    # base fence along the south edge with a gate on Bridgeport
    for x in range(1, 72):
        m.put(x, 61, "fence")
    m.put(36, 61, "base_gate"); m.put(37, 61, "base_gate")
    for x in range(1, 72):
        for y in (62, 63):
            m.put(x, y, "tree")
    m.spots["BASE_GATE"] = (36, 60)
    # dock on American Lake
    m.put(28, 45, "sidewalk")
    # trees sprinkled on open grass
    s = 1234
    for y in range(1, H - 3):
        for x in range(1, 71):
            s = (s * 1103515245 + 12345) & 0x7FFFFFFF
            if m.get(x, y) == "grass":
                r = (s >> 10) % 100
                if r < 5:
                    m.put(x, y, "tree")
                elif r < 8:
                    m.put(x, y, "grass2")
                elif r < 9:
                    m.put(x, y, "bush")
    # keep spots and doors clear of random trees
    m.spots["START"] = (66, 18)
    m.spots["VAN"] = (52, 11)
    m.spots["PICKUP"] = (61, 20)     # Austin's blue pickup, parked on South Tacoma Way
    m.spots["STEVE"] = (62, 18)
    m.spots["SHARMA_LOT"] = (65, 24)
    m.spots["NORTH_EXIT"] = (75, 1)
    for name, (x, y) in m.spots.items():
        for dx in (-1, 0, 1):
            for dy in (1,):
                if m.get(x + dx, y + dy) in ("tree", "bush"):
                    m.put(x + dx, y + dy, "grass")
    return m


def interior(name, w, h, rows, legend):
    m = Map(name, w, h, "void")
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            m.put(x, y, legend[ch])
    return m


LEG = {
    "#": "iwall", ".": "floor", ",": "wood_floor", "C": "counter", "$": "register", "S": "shelf", "M": "mh_crate",
    "F": "fridge", "E": "exit_mat", "B": "bed", "T": "table", "P": "plant", "X": "exam_bed", "W": "weights",
    "Z": "spice_shelf", "V": "wall_tv", "D": "desk", " ": "void", "A": "altar", "R": "rug",
    "K": "canvas", "Y": "throne", "L": "stage_light", "Q": "arcade", "G": "claw",
}

# kinds of business lobby (the door tag says which); the game code has a matching table
BIZ_KINDS = ["OFFICE", "MALL", "HOSPITAL", "LEDGER", "ANNEX", "AIRPORT", "GAS", "CARDS", "TOWER"]
BIZ = []            # (kind index, city 0 Lakewood / 1 Atlanta), in door-tag order (tag = 128 + index)
HOUSES = [0, 0]     # houses per city


def shared_interiors():
    """One interior per kind, reused by every door of that kind; the exit mat goes back out the door you used."""
    house = interior("HOUSE", 10, 9, [
        "##########",
        "#B,,,,,FF#",
        "#,,,,,,,,#",
        "#,,RRRR,,#",
        "#,,RRRR,,#",
        "#T,,,,,,P#",
        "#,,,,,,,,#",
        "#D,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor"})
    house.g[1][3] = "couch"
    house.spots.update({"IN": (8, 6), "RESIDENT": (5, 2)})
    biz = interior("BIZ", 10, 9, [
        "####V#####",
        "#P......P#",
        "#..C$CC..#",
        "#.......Q#",
        "#.D......#",
        "#........#",
        "#P.......#",
        "#.......E#",
        "##########",
    ], LEG)
    biz.spots.update({"IN": (8, 6), "CLERK": (4, 1), "ARCADE": (8, 3), "SAFE": (2, 4)})
    gas = interior("GAS", 10, 9, [
        "##########",
        "#FF.SS.SS#",
        "#........#",
        "#C$C..SS.#",
        "#........#",
        "#Q.......#",
        "#G.......#",
        "#.......E#",
        "##########",
    ], LEG)
    gas.spots.update({"IN": (8, 6), "CLERK": (2, 2), "ARCADE": (1, 5), "CLAW": (1, 6)})
    cards = interior("CARDS", 10, 9, [
        "##########",
        "#SS.SS.SS#",
        "#........#",
        "#C$C.....#",
        "#....TT..#",
        "#........#",
        "#Q.Q.Q...#",
        "#.......E#",
        "##########",
    ], LEG)
    cards.spots.update({"IN": (8, 6), "CLERK": (2, 2), "TABLE": (5, 4)})
    for m in (house, biz, gas, cards):
        m.doors.append((8, 7, 0xFE, 0, 0, 0))     # 0xFE: back out the door you came in through
    return [house, biz, gas, cards]


def link_everything(maps, idx):
    """Every door tile on the two city maps that isn't linked yet becomes enterable (except the police station)."""
    near = lambda a, b, r=0: abs(a[0] - b[0]) <= r and a[1] == b[1]
    for city, name in ((0, "LAKEWOOD"), (1, "ATLANTA")):
        m = maps[idx[name]]
        used = set((d[0], d[1]) for d in m.doors)
        skip = {m.spots[k] for k in ("PD_DOOR",) if k in m.spots}
        for y in range(m.h):
            for x in range(m.w):
                t = m.g[y][x]
                if t not in ("house_door", "glass_door", "shop_door") or (x, y) in used or (x, y) in skip:
                    continue
                if t == "house_door":
                    tag = sum(HOUSES)
                    HOUSES[city] += 1
                    assert tag < 128
                    to = idx["HOUSE"]
                else:
                    kind = "TOWER" if city == 1 and y <= 6 and x >= 50 else "OFFICE"
                    for spot, k in (("MALL_DOOR", "MALL"), ("HOSPITAL_DOOR", "HOSPITAL"), ("LEDGER_DOOR", "LEDGER"),
                                    ("ANNEX_DOOR", "ANNEX"), ("AIRPORT_DOOR", "AIRPORT"), ("GAS_DOOR", "GAS"),
                                    ("CARDS_DOOR", "CARDS")):
                        if spot in m.spots and near((x, y), m.spots[spot], 6 if k == "MALL" else 0):
                            kind = k
                    tag = 128 + len(BIZ)
                    BIZ.append((BIZ_KINDS.index(kind), city))
                    to = idx["GAS" if kind == "GAS" else "CARDS" if kind == "CARDS" else "BIZ"]
                ix, iy = maps[to].spots["IN"]
                m.doors.append((x, y, to, ix, iy, tag))


def endgame_interiors():
    """Appended after the Atlanta maps so earlier map ids (and saves) keep their numbers."""
    estate = interior("ESTATE", 10, 9, [
        "####K#####",
        "#,,,,,,,P#",
        "#,DD,,,,,#",
        "#,,,,R,,,#",
        "#,,,,,,,,#",
        "#T,,,,,,,#",
        "#,,,,,,,,#",
        "#P,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor"})
    estate.g[5][1] = "armchair"
    estate.spots.update({"IN": (8, 6), "CANVAS": (4, 0), "OKAFOR": (5, 2)})
    stage = interior("SET", 10, 9, [
        "#L#L##L#L#",
        "#....Y...#",
        "#........#",
        "#.RRRRRR.#",
        "#........#",
        "#V......V#",
        "#........#",
        "#.......E#",
        "##########",
    ], {**LEG, "V": "wall_tv"})
    stage.spots.update({"IN": (8, 6), "THRONE": (5, 1), "DIRECTOR": (3, 2)})
    return [estate, stage, blacksite()]


def blacksite():
    """Region 3: the secret CIA blacksite behind the JBLM fence. No name on any sign. A hangar in the middle with The
    Set inside it, two bunkers, camera poles, contractors. Walk-on mats: the hangar door and the gate."""
    W2, H2 = 24, 18
    b = Map("BLACKSITE", W2, H2, "grass")
    for x in range(W2):
        b.put(x, 0, "fence"); b.put(x, H2 - 2, "fence"); b.put(x, H2 - 1, "tree")
    for y in range(H2):
        b.put(0, y, "fence"); b.put(W2 - 1, y, "fence")
    # the hangar
    building(b, 2, 2, 20, 5, ["office"] * 10 + ["glass_door"] + ["office"] * 9)
    b.put(12, 7, "exit_mat")                    # into The Set
    # apron and the road to the gate
    b.rect(2, 8, 21, 9, "road_x")
    b.rect(12, 10, 13, 15, "road_x")
    # bunkers
    building(b, 2, 11, 4, 3)
    building(b, 18, 11, 4, 3)
    for (x, y) in ((4, 10), (19, 10), (10, 13), (15, 13)):
        b.put(x, y, "cam_pole")
    b.put(11, 15, "barrier"); b.put(14, 15, "barrier")
    b.put(12, 16, "exit_mat"); b.put(13, 16, "exit_mat")     # the gate, back to Lakewood
    b.spots.update({"IN": (12, 14), "HANGAR": (12, 7), "GATE": (12, 16), "GUARD1": (11, 10), "GUARD2": (17, 9),
                    "GUARD3": (7, 14)})
    return b


def interiors():
    out = []
    store = interior("STORE", 10, 9, [
        "##########",
        "#FF.....P#",
        "#........#",
        "#.SS.SS..#",
        "#........#",
        "#.MM.SS..#",
        "#C$C.....#",
        "#.......E#",
        "##########",
    ], LEG)
    mh = S("sign_mh")
    store.g[0] = (["iwall"] + mh + ["iwall"] * 10)[:10]
    store.spots.update({"IN": (8, 6), "REGISTER": (2, 6), "MH_CRATE": (2, 5), "SHELF": (2, 3)})
    out.append(store)
    spice = interior("SPICE", 10, 9, [
        "#####V####",
        "#ZZ.ZZ.ZZ#",
        "#........#",
        "#.ZZ..MM.#",
        "#........#",
        "#C$C..ZZ.#",
        "#........#",
        "#.P.....E#",
        "##########",
    ], LEG)
    spice.spots.update({"IN": (8, 6), "REGISTER": (2, 5), "MH_CRATE": (6, 3)})
    out.append(spice)
    clinic = interior("CLINIC", 10, 9, [
        "##########",
        "#P..D...X#",
        "#........#",
        "#RR......#",
        "#RR...X..#",
        "#........#",
        "#C.C.....#",
        "#.......E#",
        "##########",
    ], LEG)
    clinic.spots.update({"IN": (8, 6), "DOCTOR": (5, 2)})
    out.append(clinic)
    gym = interior("GYM", 10, 9, [
        "####V#####",
        "#,,,,,,,,#",
        "#,WW,,WW,#",
        "#,,,,,,,,#",
        "#,WW,,WW,#",
        "#,,,,,,,,#",
        "#,P,,,,,,#",
        "#,,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor"})
    gym.spots.update({"IN": (8, 6), "WEIGHTS": (2, 2), "COACH": (4, 5)})
    out.append(gym)
    home = interior("HOME", 10, 9, [
        "####V#####",
        "#B,,,,,,P#",
        "#B,,,,,,,#",
        "#,,,RR,,,#",
        "#,,,RR,T,#",
        "#,,,,,,,,#",
        "#F,,D,,,,#",
        "#,,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor"})
    home.spots.update({"IN": (8, 6), "BED": (1, 1), "DESK": (4, 6)})
    out.append(home)
    temple = interior("TEMPLE", 10, 9, [
        "####A#####",
        "#P,,,,,,P#",
        "#,RRRRRR,#",
        "#,RRRRRR,#",
        "#,,,,,,,,#",
        "#T,,,,,,T#",
        "#,,,,,,,,#",
        "#,,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor"})
    temple.spots.update({"IN": (8, 6), "ALTAR": (4, 0), "PRIEST": (4, 3)})
    out.append(temple)
    office = interior("OFFICE", 10, 9, [
        "####V#####",
        "#S,,,,,,P#",
        "#S,RRRR,,#",
        "#,,RRRR,,#",
        "#P,,,,,,,#",
        "#,,,,,,,,#",
        "#D,,,,,,,#",
        "#,,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor", "V": "painting"})
    office.g[2][3] = "couch"
    office.g[2][6] = "armchair"
    office.spots.update({"IN": (8, 6), "COUCH": (3, 2), "VANE": (6, 3), "CHAIR": (6, 2)})
    out.append(office)
    return out


def atlanta():
    """Atlanta, GA (fictionalised): the Downtown Connector down the middle, Downtown and Midtown east of it,
    the Westside and the Annex west of it, the airport along the south edge."""
    m = Map("ATLANTA", W, H, "grass")
    for x in range(W):
        m.put(x, 0, "tree")
    for y in range(H):
        m.put(0, y, "tree")
        m.put(W - 1, y, "tree")
    # Downtown Connector (I-75/85): 4 lanes with barriers
    for y in range(0, H - 6):
        m.put(36, y, "barrier")
        m.put(37, y, "road_s"); m.put(38, y, "road_s")
        m.put(39, y, "road_n"); m.put(40, y, "road_n")
        m.put(41, y, "barrier")
    # streets
    road_h(m, 8, 1, 78)      # North Ave
    road_h(m, 22, 1, 78)     # Marietta St / Edgewood
    road_h(m, 40, 1, 78)     # MLK Jr Dr
    road_v(m, 14, 1, 52)     # Westside
    road_v(m, 26, 1, 52)
    road_v(m, 50, 1, 52)     # Peachtree St
    road_v(m, 66, 1, 52)
    # connector crossings
    for y in (8, 9, 22, 23, 40, 41):
        for x in range(36, 42):
            m.put(x, y, "road_x")
    sidewalks(m)
    # ---- Downtown strip (east of Peachtree): Quick Mart #2, hotel, Rhett's lofts, the net cafe (the Basement)
    building(m, 53, 25, 2 + len(S("sign_ld")), 4, S("sign_ld") + ["shop_door", "shop_win"])
    m.spots["QM2_DOOR"] = (53 + len(S("sign_ld")), 28)
    building(m, 53, 31, 6, 5, ["office"] + S("sign_hotel") + ["glass_door", "office", "office"])
    m.spots["HOTEL_DOOR"] = (54 + len(S("sign_hotel")), 35)
    building(m, 68, 25, 6, 5, ["office"] + S("sign_lofts") + ["glass_door", "office", "office"])
    m.spots["LOFT_DOOR"] = (69 + len(S("sign_lofts")), 29)
    building(m, 68, 32, 6, 4, ["office"] + S("sign_netcafe") + ["shop_door", "office", "office"])
    m.spots["BASEMENT_DOOR"] = (69 + len(S("sign_netcafe")), 35)
    # ---- Midtown towers (north-east): the Ledger Alliance
    for bx in (53, 59, 68):
        building(m, bx, 1, 5, 6, ["office", "office", "glass_door", "office", "office"])
    building(m, 59, 11, 6, 8, ["office"] + S("sign_ledger") + ["glass_door", "office", "office"])
    m.spots["LEDGER_DOOR"] = (60 + len(S("sign_ledger")), 18)
    # ---- the Annex (north-west): movement compound
    building(m, 4, 2, 8, 5, ["office", "office"] + S("sign_annex") + ["glass_door", "office", "office"])
    m.spots["ANNEX_DOOR"] = (6 + len(S("sign_annex")), 6)
    # ---- Westside blocks: houses (the Hierarchy's turf)
    for y in (26, 31, 35):
        for x in range(17, 25, 4):
            house(m, x, y)
        for x in (3, 7):
            house(m, x, y)
    m.spots["WESTSIDE"] = (20, 30)
    # Centennial-style park between the connector and Peachtree
    m.rect(43, 26, 48, 37, "grass")
    for (x, y) in ((44, 27), (47, 29), (45, 33), (43, 36), (48, 35)):
        m.put(x, y, "tree")
    m.put(45, 30, "bench"); m.put(46, 34, "bench")
    m.put(44, 31, "produce_stand")          # Moonlight Holler ships to Atlanta too
    m.spots["ATL_STAND"] = (44, 31)
    # ---- airport along the south edge
    m.rect(1, 54, 78, 63, "parking")
    building(m, 30, 55, 20, 5, ["office"] * 8 + S("sign_airport") + ["glass_door"] + ["office"] * 8)
    m.spots["AIRPORT_DOOR"] = (38 + len(S("sign_airport")), 59)
    m.put(38 + len(S("sign_airport")) + 2, 60, "bus_stop")
    m.spots["AIRPORT_KIOSK"] = (38 + len(S("sign_airport")) + 2, 60)
    m.spots["ARRIVE"] = (38 + len(S("sign_airport")), 61)
    for x in range(1, 79):
        m.put(x, 53, "sidewalk")
    # denser city: towers east of the connector, houses west of it
    for (bx, by, bw, bh) in ((43, 11, 5, 5), (43, 2, 5, 5), (53, 11, 5, 8), (68, 11, 9, 8), (53, 43, 10, 6),
                             (68, 43, 9, 6), (43, 43, 5, 6), (59, 32, 5, 4)):
        front = ["office"] * bw
        front[bw // 2] = "glass_door"          # every building can be entered now
        building(m, bx, by, bw, bh, front)
    building(m, 18, 2, 4, 4, ["office"] + S("sign_gas") + ["glass_door", "office"])
    m.spots["GAS_DOOR"] = (19 + len(S("sign_gas")), 5)
    m.put(18, 6, "gas_pump"); m.put(20, 6, "gas_pump")
    for (hx, hy) in ((3, 44), (7, 44), (3, 48), (7, 48), (17, 44), (21, 44), (17, 48), (21, 48), (29, 44), (29, 48),
                     (29, 12), (29, 16), (17, 12), (21, 12), (17, 16), (21, 16), (3, 12), (7, 12), (3, 16), (7, 16),
                     (29, 27), (29, 31), (29, 35)):
        house(m, hx, hy)
    # random trees on open grass
    s = 777
    for y in range(1, 52):
        for x in range(1, 78):
            s = (s * 1103515245 + 12345) & 0x7FFFFFFF
            if m.get(x, y) == "grass" and (s >> 10) % 100 < 6:
                m.put(x, y, "tree")
    for name, (x, y) in m.spots.items():
        for dx in (-1, 0, 1):
            if m.get(x + dx, y + 1) in ("tree", "bush"):
                m.put(x + dx, y + 1, "grass")
    return m


def atlanta_interiors():
    out = []
    qm2 = interior("QM2", 10, 9, [
        "##########",
        "#FF.....P#",
        "#........#",
        "#.SS.SS..#",
        "#........#",
        "#.MM..SS.#",
        "#C$C.....#",
        "#.......E#",
        "##########",
    ], LEG)
    mh = S("sign_mh")
    qm2.g[0] = (["iwall"] + mh + ["iwall"] * 10)[:10]
    qm2.g[3][6] = "spice_shelf"          # the slightly wrong shelf
    qm2.spots.update({"IN": (8, 6), "REGISTER": (2, 6), "RHETT": (5, 4), "WRONG_SHELF": (6, 3)})
    out.append(qm2)
    hotel = interior("HOTEL", 10, 9, [
        "####V#####",
        "#B,,,,,,P#",
        "#B,,,,,,,#",
        "#,,,RR,,,#",
        "#,,,RR,T,#",
        "#,,,,,,,,#",
        "#F,,D,,,,#",
        "#,,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor"})
    hotel.spots.update({"IN": (8, 6), "BED": (1, 1)})
    out.append(hotel)
    loft = interior("LOFT", 10, 9, [
        "####V##V##",
        "#,,,,,,,P#",
        "#,RRRR,,,#",
        "#,RRRR,,,#",
        "#,,,,,,,,#",
        "#D,,,,,,,#",
        "#,,,,,,,,#",
        "#P,,,,,,E#",
        "##########",
    ], {**LEG, ",": "wood_floor"})
    loft.g[2][3] = "couch"
    loft.g[2][6] = "armchair"
    loft.spots.update({"IN": (8, 6), "RHETT": (6, 3), "DESK": (1, 5), "COUCH": (3, 2)})
    out.append(loft)
    base = interior("BASEMENT", 10, 9, [
        "#V#V#V#V##",
        "#D,D,D,D,#",
        "#,,,,,,,,#",
        "#D,D,D,D,#",
        "#,,,,,,,,#",
        "#,,,,,,,,#",
        "#P,,,,,,,#",
        "#,,,,,,,E#",
        "##########",
    ], {**LEG, ",": "floor", "V": "wall_tv"})
    base.spots.update({"IN": (8, 6), "GRAVE": (5, 4)})
    out.append(base)
    return out


def all_maps():
    lw = lakewood()
    ins = interiors()
    atl = atlanta()
    maps = [lw] + ins + [atl] + atlanta_interiors() + endgame_interiors() + shared_interiors()
    idx = {m.name: i for i, m in enumerate(maps)}
    # doors: outside spot -> interior IN spot; interior exit mat -> outside, one cell below the door
    link = [("STORE_DOOR", "STORE"), ("SPICE_DOOR", "SPICE"), ("CLINIC_DOOR", "CLINIC"), ("GYM_DOOR", "GYM"),
            ("MOM_DOOR", "HOME"), ("TEMPLE_DOOR", "TEMPLE"), ("VANE_DOOR", "OFFICE")]
    for spot, inside in link:
        ox, oy = lw.spots[spot]
        im = maps[idx[inside]]
        ix, iy = im.spots["IN"]
        lw.doors.append((ox, oy, idx[inside], ix, iy))
        # the exit mat is at (8, 7) in every interior
        im.doors.append((8, 7, idx["LAKEWOOD"], ox, oy + 1))
    # the estate: an ordinary house door. The Set has no outside door (Chapter 13 takes you there); its exit mat
    # drops you back on South Tacoma Way.
    ox, oy = lw.spots["ESTATE_DOOR"]
    est = maps[idx["ESTATE"]]
    lw.doors.append((ox, oy, idx["ESTATE"], *est.spots["IN"]))
    est.doors.append((8, 7, idx["LAKEWOOD"], ox, oy + 1))
    # The Set lives inside the blacksite hangar; the blacksite gate opens onto the JBLM fence in Lakewood
    bs = maps[idx["BLACKSITE"]]
    st = maps[idx["SET"]]
    bs.doors.append((12, 7, idx["SET"], *st.spots["IN"]))
    st.doors.append((8, 7, idx["BLACKSITE"], 12, 8))
    for gx in (12, 13):
        bs.doors.append((gx, 16, idx["LAKEWOOD"], lw.spots["BASE_GATE"][0], lw.spots["BASE_GATE"][1]))
    for spot, inside in (("QM2_DOOR", "QM2"), ("HOTEL_DOOR", "HOTEL"), ("LOFT_DOOR", "LOFT"),
                         ("BASEMENT_DOOR", "BASEMENT")):
        ox, oy = atl.spots[spot]
        im = maps[idx[inside]]
        ix, iy = im.spots["IN"]
        atl.doors.append((ox, oy, idx[inside], ix, iy))
        im.doors.append((8, 7, idx["ATLANTA"], ox, oy + 1))
    link_everything(maps, idx)
    return maps
