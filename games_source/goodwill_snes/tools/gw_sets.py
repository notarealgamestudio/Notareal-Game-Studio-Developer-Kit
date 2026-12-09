"""Goodwill metatile sets: the plaza (outdoor), the Goodwill store + apartment, and the neighbouring shops."""
from __future__ import annotations

import gw_art as G
import palettes as PL
import world_art as A
from sets import Set
from world_art import SOLID

# palette slots
S2, S3, S4, S5, S6, S7 = 2, 3, 4, 5, 6, 7


def plaza():
    s = Set("plaza", G.PLAZA_PALS)
    LOT, TREE, BRK, SGN, CAR, MSC = S2, S3, S4, S5, S6, S7
    for i in range(4):
        s.one(f"asph{i}", G.asphalt(i * 5 + 1), LOT)
    for k in ("l", "r", "h", "lh", "rh", "arrowL", "arrowR", "center"):
        s.one(f"asph_{k}", G.asphalt(3, k), LOT)
    s.one("road", G.road(2), LOT)
    s.one("road_v", G.road(4, "v"), LOT)
    s.one("road_edge", G.road(6, "edge"), LOT)
    for i in range(2):
        s.one(f"walk{i}", G.sidewalk(i), LOT)
    s.one("walk_curb_s", G.sidewalk(3, "curb_s"), LOT)
    s.one("walk_curb_n", G.sidewalk(4, "curb_n"), LOT)
    s.one("grass", G.grass_strip(1), LOT)
    s.one("grass_wall", G.grass_strip(2), LOT, SOLID)
    s.one("stop", G.curb_stop(), LOT)
    s.obj("oak", A.tree("oak"), TREE, solid_rows=(2,), prio_rows=(0, 1))
    s.obj("pine", A.tree("pine"), TREE, solid_rows=(2,), prio_rows=(0, 1))
    s.one("bush", A.bush(), TREE, SOLID)
    # storefronts are GROUND art (opaque, solid); their signs, awnings and letters are overlay objects on top
    def ground_obj(name, rows, pal, walk=()):
        ids = []
        for r, row in enumerate(rows):
            for c, pic in enumerate(row):
                ids.append(s.mt.add(f"{name}.{c}.{r}", pic, pal, 0 if (c, r) in walk else SOLID, 0))
        s.objects[name] = (len(rows[0]), len(rows), ids)

    # north building (faces south onto the lot): full storefronts like the photos
    # five-wide units share one facade (identical metatiles dedupe), so the longer row costs almost nothing
    U5 = (5, (2,), (1, 3))
    NORTH = {"papa": (6, (2,), (1, 3, 4)), "nails": U5, "clinic": U5, "buffet": (8, (4,), (1, 2, 3, 5, 6)),
             "hongkong": U5, "greatclips": U5, "shawns": (8, (5,), (1, 2, 3, 6)), "savechildren": U5}
    s.door_cols = {}
    for nm, (w, doors, glass) in NORTH.items():
        rows = G.facade(w, "", "plain", "", "none", doors, glass)
        ground_obj(f"fac_{nm}", rows, BRK, walk=[(c, 4) for c in doors])
        s.door_cols[nm] = doors
    # south building (faces north onto the lot): seen from above, front edge toward the lot
    SOUTH = {"binmart": (10, (4,), (1, 2, 3, 5, 6, 7, 8), None), "daycare": (8, (3,), (1, 2, 4, 5, 6), None),
             "goodwill": (16, (5,), (1, 2, 3, 4, 6, 7, 9, 10, 11, 12, 13, 14), "GOODWILL"),
             "empty": (10, (6,), (1, 2, 3, 4, 7, 8), None)}
    for nm, (w, doors, glass, logo) in SOUTH.items():
        rows = G.slice16(G.roof_front(w, doors, (), glass, logo))
        ground_obj(f"roof_{nm}", rows, BRK, walk=[(c, 0) for c in doors])
        s.door_cols[nm] = doors
    # signs (SIGNS palette overlays)
    s.obj("sign_papa", [G.slice16(_banner("PAPA JOHNS", 10, 5))[0]], SGN, solid_rows=())
    s.obj("sign_nails", [G.slice16(_letters("NAILS PRO", 11, 4))[0]], SGN, solid_rows=())
    s.obj("sign_buffet", G.sign_box("HONG KONG BUFFET", 2, 5, 12, "SEAFOOD STEAK SUSHI"), SGN, solid_rows=())
    s.obj("sign_clinic", [G.slice16(_banner("WALK-IN CLINIC", 12, 5))[0]], SGN, solid_rows=())
    s.obj("awn_hongkong", G.awning(5, "HONG KONG", letter_col=2), SGN, solid_rows=())
    s.obj("awn_greatclips", G.awning(5, "GREAT CLIPS", letter_col=12), SGN, solid_rows=())
    s.obj("awn_shawns", G.awning(8, "FLEA MARKET"), SGN, solid_rows=())
    s.obj("awn_savechildren", G.awning(5, "SAVE THE CHILDREN", letter_col=10), SGN, solid_rows=())
    s.obj("sign_shawns", [G.slice16(_banner("SHAWNS", 2, 5))[0]], SGN, solid_rows=())
    s.obj("sign_rent", [G.slice16(_banner("FOR RENT", 7, 5))[0]], SGN, solid_rows=())
    s.obj("sign_binmart", [G.slice16(_banner("BINMART", 12, 5))[0]], SGN, solid_rows=())
    s.obj("sign_daycare", G.gable_sign(8, "BRIGHT BEGINNINGS"), SGN, solid_rows=())
    s.obj("pylon_plaza", G.pylon_plaza(), SGN, solid_rows=(5,), prio_rows=(0, 1, 2, 3, 4))
    s.obj("space_sign", G.space_sign(), MSC, solid_rows=(1,), prio_rows=(0,))
    s.obj("portico", G.portico(), BRK, solid_rows=None)
    s.one("hatch", G.hatch(), LOT)
    s.one("bell_plate", G.bell_plate(), LOT)
    # Blakewood Apartments (east side): roof running north-south with a brick front toward the lot
    for part in ("eaveL", "m", "ridge", "eaveR"):
        for k in range(2):
            s.one(f"aroof_{part}{k}", G.apt_roof(part, k), TREE, SOLID)
    s.one("awall", G.apt_wall("plain"), TREE, SOLID)
    s.one("awall_win", G.apt_wall("window"), TREE, SOLID)
    s.one("awall_door", G.apt_wall("door"), TREE, SOLID)
    s.one("awall_home", G.apt_wall("door"), TREE, 0)
    s.one("island", G.island(1), LOT, SOLID)
    s.one("stall", G.stall_h(2), LOT)
    s.one("stall1", G.stall_h(5), LOT)
    s.obj("pylon_papa", G.pylon_papa(), SGN, solid_rows=(3,), prio_rows=(0, 1, 2))
    s.obj("lamp", G.lamp_double(), LOT, solid_rows=(2,), prio_rows=(0, 1))
    s.obj("bell", G.bell_post(), TREE, solid_rows=(1,), prio_rows=(0,))
    s.obj("donate_sign", G.donation_sign(), TREE, solid_rows=(1,), prio_rows=(0,))
    s.one("corral", G.cart_corral(), TREE, SOLID)
    for nm, col in (("red", (2, 3)), ("silver", (4, 5)), ("white", (6, 7)), ("blue", (8, 9)), ("black", (10, 11))):
        s.obj(f"carR_{nm}", [G.car_h(col, "r")], CAR)
        s.obj(f"carL_{nm}", [G.car_h(col, "l")], CAR)
    return s


def _letters(text, c_text, c_shadow):
    from gfxkit import Pic
    tw = G.text_w(text, 1)
    W = ((tw + 6) // 16 + 1) * 16
    p = Pic(W, 16, 0)
    G.draw_text(p, (W - tw) // 2, 5, text, c_text, 1, shadow=c_shadow)
    return p


def _banner(text, c_text, c_bg):
    from gfxkit import Pic
    tw = G.text_w(text, 1)
    W = ((tw + 10) // 16 + 1) * 16
    p = Pic(W, 16, 0)
    p.rect(1, 3, W - 2, 12, c_bg)
    G.draw_text(p, (W - tw) // 2, 5, text, c_text)
    p.outline(1)
    return p


def store():
    """Goodwill (sales floor, back room, processing), the empty storefront and the apartment."""
    s = Set("store", [G.FLOORW, G.FIXT, G.GOODS, G.WARES, PL.FURN, PL.FLOOR])
    FW, FX, GD, WR, FU, FL = S2, S3, S4, S5, S6, S7
    for i in range(3):
        s.one(f"vct{i}", G.vct(i * 3 + 1), FW, 8)
    for i in range(2):
        s.one(f"conc{i}", G.concrete(i), FW, 8)
    s.one("mat", G.mat(), FW, 8)
    s.one("wall", G.wall_in(), FW, SOLID)
    s.one("wall_top", G.wall_top(), FW, SOLID)
    s.one("wall_exit", G.wall_in(kind="exit"), FW, SOLID)
    s.one("wall_clock", G.wall_in(kind="clock"), FW, SOLID)
    s.one("wall_win", G.wall_in(kind="window"), FW, SOLID)
    s.one("door", G.door_glass(), FW, 0)
    s.one("exit", A.door_exit(), FL, 0)
    cl = [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
    for i in range(4):
        s.one(f"rack{i}", G.rack(cl, i * 11 + 3), GD, SOLID)
        s.one(f"rackv{i}", G.rack(cl, i * 13 + 5, "v"), GD, SOLID)
    s.one("rack_kids", G.rack([3, 5, 6, 7, 8, 11], 77), GD, SOLID)
    s.one("rack_empty", G.rack([0], 1), GD, SOLID)
    s.obj("zrack", G.zrack(), FX, solid_rows=(1,))
    for i in range(4):
        s.one(f"shelf{i}", G.gondola(i * 7 + 2), WR, SOLID)
    for k in ("pillows", "electronics", "bags", "books", "housewares"):
        for i in range(2):
            s.one(f"ws_{k}{i}", G.wall_shelf(k, i), WR, SOLID)
    for part in ("l", "m", "r", "one"):
        s.one(f"table_{part}", G.table(part), FX, SOLID)
        s.one(f"counter_{part}", G.counter(part), FX, SOLID)
    s.one("register", G.register(), FX, SOLID)
    s.obj("box_clothes", G.gaylord([11, 12, 13, 14, 15, 10], 3), FX)
    s.obj("box_wares", G.gaylord([2, 3, 4, 11, 12, 14], 4), FX)
    s.obj("compactor", G.compactor(), FX, solid_rows=(1, 2), prio_rows=(0,))
    s.one("cart_full", G.cart(True, 3), WR, SOLID)
    s.one("cart_empty", G.cart(False), WR, SOLID)
    s.obj("fitting", G.fitting_room(), GD, solid_rows=(0,), prio_rows=(0,))
    s.obj("desk", [G.desk()[0]], FX)
    s.obj("lunch", [G.lunch_table()[0]], FX)
    s.obj("fridge", G.fridge(), FX, solid_rows=(1,), prio_rows=(0,))
    s.one("toaster", G.toaster_counter(), FX, SOLID)
    s.one("bin", G.bin_cage(), GD, SOLID)
    # apartment (Super Moonlight Holler furniture art)
    for i in range(2):
        s.one(f"floor{i}", A.wood_floor(i), FL, 8)
    s.one("awall", A.wall(5), FL, SOLID)
    s.one("awall_win", A.wall(5, window=True), FL, SOLID)
    b = A.bed()
    s.one("bed.0.0", b[0], FU, SOLID)
    s.one("bed.0.1", b[1], FU, SOLID)
    s.objects["bed"] = (1, 2, [s["bed.0.0"], s["bed.0.1"]])
    for part in ("l", "m", "r"):
        s.one(f"sofa_{part}", A.sofa(part, 8), FU, SOLID)
    s.one("tv", A.tv(), FU, SOLID)
    s.one("stove", A.stove(), FU, SOLID)
    t = A.fridge()
    s.one("afridge.0.0", t[0], FU, SOLID, 1)
    s.one("afridge.0.1", t[1], FU, SOLID)
    s.objects["afridge"] = (1, 2, [s["afridge.0.0"], s["afridge.0.1"]])
    s.one("plant", A.plant(), FU, SOLID)
    for part in ("tl", "t", "tr", "l", "c", "r", "bl", "b", "br"):
        s.one(f"rug_{part}", A.rug(11, 12, part), FL, 8)
    return s


def shops():
    """Hong Kong Buffet, Papa John's, Shawn's flea market + arcade, Binmart, the daycare, Nails Pro."""
    s = Set("shops", [G.FLOORW, G.FIXT, G.GOODS, G.WARES, PL.FURN, PL.FLOOR])
    FW, FX, GD, WR, FU, FL = S2, S3, S4, S5, S6, S7
    for i in range(3):
        s.one(f"vct{i}", G.vct(i * 3 + 1), FW, 8)
    for i in range(2):
        s.one(f"carpet{i}", G.carpet(i), FW, 8)
        s.one(f"conc{i}", G.concrete(i), FW, 8)
    s.one("mat", G.mat(), FW, 8)
    s.one("wall", G.wall_in(), FW, SOLID)
    s.one("wall_win", G.wall_in(kind="window"), FW, SOLID)
    s.one("wall_top", G.wall_top(), FW, SOLID)
    s.one("door", G.door_glass(), FW, 0)
    for part in ("l", "m", "r", "one"):
        s.one(f"counter_{part}", G.counter(part), FX, SOLID)
        s.one(f"table_{part}", G.table(part), FX, SOLID)
    s.one("register", G.register(), FX, SOLID)
    s.one("chair", A.chair(), FU, SOLID)
    for i in range(4):
        s.one(f"shelf{i}", G.gondola(i * 9 + 4), WR, SOLID)
    for k in ("housewares", "books", "electronics", "pillows", "bags"):
        s.one(f"ws_{k}", G.wall_shelf(k, 5), WR, SOLID)
    cl = [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
    for i in range(2):
        s.one(f"rack{i}", G.rack(cl, i * 17 + 9), GD, SOLID)
    import gw_shop_art as SA
    SA.add_all(s)
    t = A.arcade()
    s.one("arcade.0.0", t[0], FU, SOLID, 1)
    s.one("arcade.0.1", t[1], FU, SOLID)
    s.objects["arcade"] = (1, 2, [s["arcade.0.0"], s["arcade.0.1"]])
    s.one("plant", A.plant(), FU, SOLID)
    t = A.drinks_cooler()
    s.one("cooler.0.0", t[0], FU, SOLID, 1)
    s.one("cooler.0.1", t[1], FU, SOLID)
    s.objects["cooler"] = (1, 2, [s["cooler.0.0"], s["cooler.0.1"]])
    return s


def plat():
    import gw_plat
    return gw_plat.plat_set()


ALL = [plaza, store, shops, plat]
