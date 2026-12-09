"""Goodwill's world: the Prince Royal Dr plaza (one big parking lot between two rows of stores), Goodwill inside
(sales floor, back room, processing), the apartment, and the neighbouring shops."""
from __future__ import annotations

import maps as M
from maps import Area, D_DOWN, D_LEFT, D_RIGHT, D_UP

M.SET_IDS.clear()
M.SET_IDS.update({"plaza": 0, "store": 1, "shops": 2, "plat": 3})
PLAT_INFO = []

# spot kinds
SP_SIGN, SP_BED, SP_CLOCK, SP_STATION, SP_REGISTER, SP_FRIDGE, SP_COUNTER, SP_ARCADE, SP_TV, SP_BELL, SP_FITTING, \
    SP_DESK, SP_CART, SP_BOOTH, SP_RENT = range(15)
SPOTS = ["SP_SIGN", "SP_BED", "SP_CLOCK", "SP_STATION", "SP_REGISTER", "SP_FRIDGE", "SP_COUNTER", "SP_ARCADE", "SP_TV",
         "SP_BELL", "SP_FITTING", "SP_DESK", "SP_CART", "SP_BOOTH", "SP_RENT"]
# work stations (SP_STATION arg)
ST_DONATIONS, ST_CLOTHES_SORT, ST_CLOTHES_PRICE, ST_WARES, ST_REGISTER, ST_FITTING = range(6)
# counters (SP_COUNTER arg)
SHOP_BUFFET, SHOP_PAPA, SHOP_BINMART, SHOP_FLEA, SHOP_NAILS, SHOP_DAYCARE, SHOP_VENDING = range(7)
# arcade games (SP_ARCADE arg)
GAME_HOCKEY, GAME_RACER, GAME_CLAW, GAME_OLD = range(4)
# area flags
F_INDOOR, F_WORK = 1, 2
# music
MU_PLAZA, MU_STORE, MU_HOME, MU_BUFFET, MU_PAPA, MU_FLEA, MU_SHOP = range(7)

AREAS = M.AREAS


def interior(a, floor, wall="wall"):
    a.fill(0, 0, a.w - 1, a.h - 1, floor)
    for x in range(a.w):
        a.ground(x, 0, "wall_top")
        a.ground(x, 1, wall)
        a.ground(x, a.h - 1, "wall_top")
    for y in range(a.h):
        a.ground(0, y, "wall_top")
        a.ground(a.w - 1, y, "wall_top")


def exit_door(a, x, dest, dx, dy, width=2, face=D_DOWN):
    for k in range(width):
        a.ground(x + k, a.h - 1, "door")
        a.ground(x + k, a.h - 2, "mat")
    a.warp(x, a.h - 1, width, 1, dest, dx, dy, face)


def table_row(a, x, y, n, name="table"):
    if n == 1:
        a.put(f"{name}_one", x, y)
        return
    for k in range(n):
        a.put(f"{name}_" + ("l" if k == 0 else ("r" if k == n - 1 else "m")), x + k, y)


def build(sets):
    M.AREAS.clear()
    M.NAMES.clear()
    pz, st, sh = sets["plaza"], sets["store"], sets["shops"]
    A_ = ["asph0", "asph1", "asph2", "asph3"]

    # ------------------------------------------------------------------ the plaza (from the aerial view)
    # north building faces south; Goodwill's building faces north; one huge lot between with north-south parking rows;
    # Prince Royal Dr on the west, Blakewood Apartments on the east.
    p = Area("plaza", 64, 48, pz, music=MU_PLAZA)
    p.fill(0, 0, 63, 47, A_)
    p.fill(0, 0, 63, 1, "grass")
    p.fill(0, 46, 63, 47, "grass")
    for y in range(48):
        p.ground(0, y, "road")
        p.ground(1, y, "road_v")
        p.ground(2, y, "road")
        p.ground(3, y, "road_edge")

    def gobj(name, x, y):
        w, h, ids = pz.objects[name]
        for r in range(h):
            for c in range(w):
                p.ground(x + c, y + r, ids[r * w + c])
    # north building: Papa John's | Nails Pro | Hong Kong Buffet | Hong Kong | Shawn's Flea Market
    x = 5
    north = {}
    for nm, w in (("papa", 6), ("nails", 5), ("clinic", 5), ("buffet", 8), ("hongkong", 5), ("greatclips", 5),
                  ("shawns", 8), ("savechildren", 5)):
        gobj(f"fac_{nm}", x, 2)
        north[nm] = x
        x += w
    p.put("sign_papa", north["papa"] + 1, 3)
    p.put("sign_nails", north["nails"] + 1, 3)
    p.put("sign_clinic", north["clinic"], 3)
    p.put("sign_buffet", north["buffet"], 2)
    p.put("awn_hongkong", north["hongkong"], 3)
    p.put("awn_greatclips", north["greatclips"], 3)
    p.put("awn_shawns", north["shawns"], 3)
    p.put("sign_shawns", north["shawns"] + 2, 2)
    p.put("awn_savechildren", north["savechildren"], 3)
    # the L: the corner wing runs down along Prince Royal Dr
    p.fill(4, 2, 4, 12, "grass_wall")
    p.fill(5, 7, 51, 7, ["walk0", "walk1"])
    p.fill(5, 8, 51, 8, "walk_curb_s")
    p.put("pylon_papa", 5, 9)
    # the Prince Royal Plaza pylon on its grass strip at the entrance off Prince Royal Dr
    p.fill(4, 13, 4, 27, "grass")
    p.put("pylon_plaza", 4, 17)
    # the lot: double rows of east-west stalls running north-south, grass island down the middle
    for xc in (10, 20, 30, 40):
        for y in range(11, 37):
            p.ground(xc - 2, y, "stall" if y % 2 else "stall1")
            p.ground(xc - 1, y, "stall" if y % 2 else "stall1")
            p.ground(xc, y, "island")
            p.ground(xc + 1, y, "stall" if y % 2 else "stall1")
            p.ground(xc + 2, y, "stall" if y % 2 else "stall1")
        p.put("lamp", xc, 21)
    colours = ["red", "silver", "white", "blue", "black", "silver", "white", "red"]
    rnd = __import__("random").Random(7)
    for xc in (10, 20, 30, 40):
        for y in range(11, 37):
            if y == 21:
                continue
            if rnd.random() < 0.55:
                p.put(f"carR_{rnd.choice(colours)}", xc - 2, y)
            if rnd.random() < 0.55:
                p.put(f"carL_{rnd.choice(colours)}", xc + 1, y)
    for y in (14, 30):
        p.ground(5, y, "asph_arrowR")
        p.ground(46, y, "asph_arrowL")
    p.put("corral", 25, 37)
    for hx in range(-1, 2):           # hatched no-parking zone in front of Goodwill's doors
        p.ground(5 + 5 + hx, 37, "hatch")
    # south building: Binmart | daycare | Goodwill | the empty storefront (where EKY Bargain Outlet closed)
    p.fill(5, 38, 49, 38, "walk_curb_n")
    p.fill(5, 39, 49, 39, ["walk0", "walk1"])
    south = {}
    x = 5
    for nm, w in (("goodwill", 16), ("empty", 10), ("daycare", 8), ("binmart", 10)):
        gobj(f"roof_{nm}", x, 40)
        south[nm] = x
        x += w
    p.put("sign_binmart", south["binmart"] + 2, 41)
    p.put("sign_daycare", south["daycare"] + 2, 41)
    p.put("sign_rent", south["empty"] + 2, 41)
    p.put("space_sign", south["empty"] + 3, 38)
    # Goodwill's west end: cream portico over the side double doors (the donation door the intro uses)
    gobj("portico", 5, 41)
    # Goodwill's drive-thru donation lane: along the building's road side, a bell strip you drive over
    p.put("donate_sign", 5, 35)
    p.spot(5, 37, SP_SIGN, 2)
    p.ground(4, 39, "bell_plate")
    p.spot(4, 39, SP_BELL)
    # Blakewood Apartments: long north-south blocks on the east side
    for (ax, y0, y1) in ((55, 3, 22), (55, 26, 45)):
        for y in range(y0, y1 + 1):
            p.ground(ax, y, "awall_win" if y % 3 == 1 else ("awall_door" if y % 3 == 2 else "awall"))
            p.ground(ax + 1, y, "aroof_eaveL" + str(y % 2))
            p.ground(ax + 2, y, "aroof_m" + str(y % 2))
            p.ground(ax + 3, y, "aroof_ridge" + str(y % 2))
            p.ground(ax + 4, y, "aroof_m" + str(y % 2))
            p.ground(ax + 5, y, "aroof_eaveR" + str(y % 2))
    p.fill(52, 2, 54, 46, A_)
    p.fill(53, 2, 54, 46, ["walk0", "walk1"])
    p.fill(61, 2, 63, 47, "grass")
    p.put("pine", 61, 6)
    p.put("oak", 61, 30)
    home_y = 11
    p.ground(55, home_y, "awall_home")
    # doors
    p.door((north["papa"] + 2, 6), "papa", 6, 8)
    p.door((north["nails"] + 2, 6), "nails", 5, 7)
    p.door((north["buffet"] + 4, 6), "buffet", 9, 11)
    p.door((north["hongkong"] + 2, 6), "buffet", 9, 11)
    p.door((north["shawns"] + 5, 6), "flea", 14, 19)
    for (nm, dest, dx, dy) in (("binmart", "binmart", 11, 13), ("daycare", "daycare", 7, 9), ("goodwill", "goodwill", 7, 27),
                               ("empty", "emptystore", 7, 9)):
        cx = south[nm] + pz.door_cols[nm][0]
        p.warps.append((cx, 40, 1, 1, dest, dx, dy, D_UP))
        p.door_cells = getattr(p, "door_cells", []) + [(cx, 40)]
    p.warps.append((55, home_y, 1, 1, "apartment", 5, 7, D_UP))
    p.door_cells = getattr(p, "door_cells", []) + [(55, home_y)]
    p.spot(south["empty"] + 6, 39, SP_RENT)
    GOODWILL_DOOR = (south["goodwill"] + pz.door_cols["goodwill"][0], 39)
    APT_DOOR = (54, home_y)
    p.npc_spots = {}

    # ------------------------------------------------------------------ Goodwill
    g = Area("goodwill", 40, 30, st, music=MU_STORE, flags=F_INDOOR | F_WORK)
    interior(g, ["vct0", "vct1", "vct2"])
    g.fill(1, 2, 25, 8, ["conc0", "conc1"])                 # back room
    g.fill(27, 2, 38, 28, ["conc0", "conc1"])               # processing
    for x in range(1, 26):
        g.ground(x, 9, "wall")
    for y in range(2, 29):
        g.ground(26, y, "wall_top")
    g.ground(3, 1, "wall_clock")
    g.spot(3, 2, SP_CLOCK)
    g.ground(13, 9, "wall_exit")                            # the fire exit, middle of the back wall
    g.spot(13, 10, SP_SIGN, 3)
    g.ground(20, 9, "door")                                 # back room <-> sales floor
    g.ground(26, 5, "door")                                 # back room <-> processing
    g.ground(26, 20, "door")                                # processing <-> sales floor
    # back room
    g.put("compactor", 1, 2)
    table_row(g, 4, 3, 3)
    g.spot(5, 4, SP_STATION, ST_CLOTHES_SORT)
    table_row(g, 8, 3, 3)
    g.spot(9, 4, SP_STATION, ST_WARES)
    g.put("box_clothes", 4, 6)
    g.put("box_wares", 8, 6)
    g.put("desk", 13, 3)
    g.spot(13, 4, SP_DESK, 0)
    g.put("desk", 17, 3)
    g.put("lunch", 13, 6)
    g.spot(14, 7, SP_SIGN, 4)
    g.put("fridge", 22, 2)
    g.put("toaster", 23, 3)
    g.spot(22, 4, SP_FRIDGE)
    # processing (drive-thru side)
    table_row(g, 29, 3, 3)
    g.ground(39, 8, "door")
    g.spot(38, 8, SP_STATION, ST_DONATIONS)
    g.put("box_clothes", 33, 10)
    g.put("box_wares", 36, 10)
    g.put("zrack", 29, 13)
    g.put("zrack", 32, 13)
    g.spot(30, 15, SP_STATION, ST_CLOTHES_PRICE)
    table_row(g, 29, 17, 3)
    table_row(g, 34, 17, 3)
    g.put("bin", 30, 21)
    g.put("cart_full", 34, 21)
    g.put("cart_full", 35, 21)
    g.put("cart_empty", 36, 21)
    for x in range(29, 35):
        g.put("rack0" if x % 2 else "rack1", x, 25)
    # sales floor
    for y in range(10, 11):
        for x in range(1, 5):
            g.put(f"ws_pillows{x % 2}", x, y)
        for x in range(5, 9):
            g.put(f"ws_electronics{x % 2}", x, y)
        for x in range(9, 13):
            g.put(f"ws_housewares{x % 2}", x, y)
        for x in range(14, 20):
            g.put(f"ws_housewares{x % 2}", x, y)
        for x in range(21, 26):
            g.put(f"ws_books{x % 2}", x, y)
    for y in range(12, 18):
        g.put(f"ws_bags{y % 2}", 1, y)
    for y in range(19, 25):
        g.put("rack_kids", 1, y)
    for k in range(10):
        x = 4 + k * 2
        for y in range(12, 17):
            g.put(f"shelf{(k + y) % 4}", x, y)
        for y in range(19, 24):
            g.put(f"rack{(k + y) % 4}" if k < 9 else f"rack{(k + y + 1) % 4}", x, y)
    g.put("fitting", 24, 18) if False else None
    g.put("fitting", 25, 21)
    g.put("fitting", 25, 23)
    g.spot(24, 22, SP_STATION, ST_FITTING)
    table_row(g, 2, 26, 4, "counter")
    g.put("register", 3, 26)
    g.spot(3, 25, SP_REGISTER, 0)
    g.spot(3, 27, SP_STATION, ST_REGISTER)
    table_row(g, 11, 26, 4, "counter")
    g.put("register", 12, 26)
    g.spot(12, 27, SP_STATION, ST_REGISTER)
    exit_door(g, 7, "plaza", 10, 39, face=D_UP)

    # ------------------------------------------------------------------ the apartment
    a = Area("apartment", 12, 9, st, music=MU_HOME, flags=F_INDOOR)
    a.fill(0, 0, 11, 8, ["floor0", "floor1"])
    for x in range(12):
        a.ground(x, 0, "wall_top")
        a.ground(x, 1, "awall_win" if x in (4, 8) else "awall")
        a.ground(x, 8, "wall_top")
    for y in range(9):
        a.ground(0, y, "wall_top")
        a.ground(11, y, "wall_top")
    a.put("bed", 1, 2)
    a.spot(1, 2, SP_BED)
    a.spot(1, 3, SP_BED)
    a.put("afridge", 9, 1)
    a.put("stove", 10, 2)
    a.spot(9, 3, SP_FRIDGE, 1)
    a.put("tv", 5, 2)
    a.spot(5, 3, SP_TV)
    for k, part in enumerate(("l", "m", "r")):
        a.put(f"sofa_{part}", 4 + k, 5)
    for y in range(3, 7):
        for x in range(3, 8):
            pass
    a.put("plant", 1, 6)
    for k in range(2):
        a.ground(5 + k, 8, "exit")
    a.warp(5, 8, 2, 1, "plaza", 54, 11, D_LEFT)

    # ------------------------------------------------------------------ the shops
    b = Area("buffet", 20, 14, sh, music=MU_BUFFET, flags=F_INDOOR)
    interior(b, ["carpet0", "carpet1"])
    for x in range(3, 15):
        b.put("steam_" + "abc"[x % 3], x, 4)
    b.spot(8, 5, SP_COUNTER, SHOP_BUFFET)
    for (x, y) in ((2, 8), (6, 8), (11, 8), (15, 8), (2, 11), (6, 11), (11, 11), (15, 11)):
        b.put("booth", x, y)
    b.put("register", 17, 3)
    b.spot(17, 4, SP_COUNTER, SHOP_BUFFET)
    b.put("plant", 1, 2)
    # north-facing stores are entered from the top of the map: the door is in the top wall
    exit_door(b, 9, "plaza", 22, 7)

    pj = Area("papa", 14, 11, sh, music=MU_PAPA, flags=F_INDOOR)
    interior(pj, ["vct0", "vct1"])
    pj.put("oven", 2, 2)
    pj.put("oven", 5, 2)
    table_row(pj, 2, 5, 9, "counter")
    pj.put("register", 9, 5)
    pj.put("menu", 9, 1) if False else None
    pj.spot(8, 6, SP_COUNTER, SHOP_PAPA)
    pj.put("cooler", 12, 2)
    for x in (3, 8):
        table_row(pj, x, 8, 2)
    exit_door(pj, 6, "plaza", 7, 7)

    fl = Area("flea", 30, 22, sh, music=MU_FLEA, flags=F_INDOOR)
    interior(fl, ["vct0", "vct1", "vct2"])
    exit_door(fl, 14, "plaza", 41, 7)
    table_row(fl, 17, 3, 4, "counter")
    fl.put("register", 18, 3)
    fl.spot(18, 4, SP_COUNTER, SHOP_FLEA)
    # booths
    for i, (x, y) in enumerate(((2, 4), (6, 4), (2, 9), (6, 9), (10, 9), (2, 14), (6, 14), (10, 14))):
        fl.put(f"peg{i % 4}", x, y - 1) if False else None
        table_row(fl, x, y, 3, "counter")
        for k in range(3):
            fl.put(f"btable{(i + k) % 4}", x + k, y)
        fl.spot(x + 1, y + 1, SP_BOOTH, i)
    for y in range(2, 20, 2):
        fl.put("ws_" + ("housewares", "books", "electronics", "pillows", "bags")[y % 5], 1, y) if y > 2 else None
    # the arcade corner
    fl.fill(18, 10, 28, 20, ["carpet0", "carpet1"])
    fl.put("hockey", 20, 12)
    fl.spot(21, 14, SP_ARCADE, GAME_HOCKEY)
    fl.put("racer", 25, 11)
    fl.spot(25, 13, SP_ARCADE, GAME_RACER)
    fl.put("claw", 19, 17)
    fl.spot(19, 19, SP_ARCADE, GAME_CLAW)
    fl.put("arcade", 22, 17)
    fl.put("arcade", 24, 17)
    fl.spot(22, 19, SP_ARCADE, GAME_OLD)
    fl.spot(24, 19, SP_ARCADE, GAME_OLD)
    fl.put("cooler", 27, 17)
    fl.spot(27, 19, SP_COUNTER, SHOP_VENDING)

    bm = Area("binmart", 24, 16, sh, music=MU_SHOP, flags=F_INDOOR)
    interior(bm, ["conc0", "conc1"])
    for y in (4, 7, 10):
        for x in (3, 7, 11, 15):
            bm.put(f"bblue{(x + y) % 3}", x, y)
            bm.spot(x, y + 1, SP_BOOTH, 10 + (x // 4))
    table_row(bm, 18, 12, 3, "counter")
    bm.put("register", 19, 12)
    bm.spot(19, 13, SP_COUNTER, SHOP_BINMART)
    exit_door(bm, 11, "plaza", 43, 39, face=D_UP)

    dc = Area("daycare", 16, 12, sh, music=MU_SHOP, flags=F_INDOOR)
    interior(dc, ["vct0", "vct1"])
    dc.fill(2, 4, 13, 8, ["mat0", "mat1", "mat2", "mat3"])
    for i, (x, y) in enumerate(((3, 5), (7, 6), (11, 5), (5, 8))):
        dc.put(f"toy{i}", x, y)
    for x in (2, 4, 6):
        dc.put("cubby", x, 2)
    table_row(dc, 10, 2, 3, "counter")
    dc.spot(11, 3, SP_COUNTER, SHOP_DAYCARE)
    exit_door(dc, 7, "plaza", 34, 39, face=D_UP)

    nl = Area("nails", 12, 10, sh, music=MU_SHOP, flags=F_INDOOR)
    interior(nl, ["vct0", "vct1"])
    nl.put("nails", 2, 4)
    nl.put("nails", 7, 4)
    nl.put("pedi", 2, 7)
    nl.put("pedi", 4, 7)
    table_row(nl, 7, 7, 3, "counter")
    nl.spot(8, 8, SP_COUNTER, SHOP_NAILS)
    exit_door(nl, 5, "plaza", 14, 7)

    es = Area("emptystore", 16, 12, st, music=MU_SHOP, flags=F_INDOOR)
    interior(es, ["conc0", "conc1"])
    es.spot(7, 4, SP_RENT)
    exit_door(es, 7, "plaza", 27, 39, face=D_UP)
    # the Cannolino cabinet's levels (areas in their own tile set)
    import gw_plat
    PLAT_INFO[:] = gw_plat.build_areas(sets["plat"])
    return list(M.AREAS)
