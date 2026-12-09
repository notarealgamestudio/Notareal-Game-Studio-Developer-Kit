"""Metatile sets.  Each set is up to 256 metatiles and 768 8x8 tiles, loaded with its own six palettes."""
from __future__ import annotations

import palettes as PL
import world_art as A
import holler_art as HA
from gfxkit import Metatiles, TileSet
from world_art import (K_BOULDER, K_CROP, K_FORAGE, K_LOG, K_MACHINE, K_ORE, K_SAPLING, K_FEST, K_FRUIT, K_STONE, K_STUMP, K_TREE, K_TWIG, K_WEED, SOLID, TILL, WATER,
                       kind)

P_FIELD, P_FLORA, P_B1, P_B2, P_B3, P_MISC = 2, 3, 4, 5, 6, 7

# building palettes in the WOOD layout: planks 2-4, roof 5-7, glass 8-9, trim 10, door 11, stone 12-14, light 15
def wood_variant(planks, roof):
    p = list(PL.WOOD)
    p[2:5] = planks
    p[5:8] = roof
    return p


B_RED = PL.WOOD
B_BLUE = wood_variant([(236, 224, 196), (212, 196, 164), (172, 156, 128)], [(96, 132, 196), (68, 100, 164), (48, 72, 128)])
B_GREEN = wood_variant([(164, 156, 140), (136, 128, 116), (104, 96, 88)], [(100, 160, 100), (72, 128, 76), (52, 96, 60)])
B_PURPLE = wood_variant([(196, 144, 92), (164, 112, 72), (124, 80, 52)], [(156, 100, 172), (120, 72, 140), (88, 52, 108)])


class Set:
    def __init__(self, name, pals):
        self.name = name
        self.pals = pals  # six palettes for BG palettes 2-7
        self.tiles = TileSet(first=0, limit=768)
        self.tiles.add([0] * 64)
        self.mt = Metatiles(self.tiles)
        self.mt.add("void", A.Pic(16, 16, 0), P_FIELD)
        self.objects = {}  # name -> (w, h, [metatile ids row-major])

    def one(self, name, pic, pal, prop=0, prio=0):
        return self.mt.add(name, pic, pal, prop, prio)

    def obj(self, name, grid, pal, solid_rows=None, prio_rows=(), prop_extra=0, open_cells=()):
        """A multi-metatile object; solid_rows: rows that block (default all)."""
        ids = []
        h = len(grid)
        for r, row in enumerate(grid):
            for c, pic in enumerate(row):
                solid = SOLID if ((solid_rows is None or r in solid_rows) and (c, r) not in open_cells) else 0
                ids.append(self.mt.add(f"{name}.{c}.{r}", pic, pal, solid | prop_extra, 1 if r in prio_rows else 0))
        self.objects[name] = (len(grid[0]), h, ids)

    def __getitem__(self, name):
        return self.mt[name]


def nature(s: Set):
    for i in range(3):
        s.one(f"grass{i}", A.grass(i * 7 + 1), P_FIELD)
    s.one("path0", A.path(3), P_FIELD)
    s.one("path1", A.path(8), P_FIELD)
    s.one("sand", A.sand(), P_FIELD)
    for mask, pic in A.water_set().items():
        s.one(f"water{mask}", pic, P_FIELD, SOLID | WATER)
    s.obj("oak", A.tree("oak"), P_FLORA, solid_rows=(2,), prio_rows=(0, 1), prop_extra=kind(K_TREE))
    s.obj("pine", A.tree("pine"), P_FLORA, solid_rows=(2,), prio_rows=(0, 1), prop_extra=kind(K_TREE))
    for k in range(4):
        s.one(f"forage{k}", A.forage(k), P_FLORA, SOLID | kind(K_FORAGE))
    s.one("bush", A.bush(), P_FLORA, SOLID)
    s.one("bush_berry", A.bush(True), P_FLORA, SOLID)
    for c, n in ((9, "red"), (10, "yellow"), (11, "white"), (12, "pink")):
        s.one(f"flowers_{n}", A.flowers(c), P_FLORA)
    s.one("bed_pink", A.flower_bed(9, 12), P_FLORA, 0)      # walk-through: doorways stay roomy
    s.one("bed_sun", A.flower_bed(10, 11), P_FLORA, 0)
    for part in ("l", "m", "r"):
        s.one(f"hedge_{part}", A.hedge(part), P_FLORA, SOLID)
    s.one("weeds0", A.weeds(1), P_MISC, SOLID | kind(K_WEED))
    s.one("weeds1", A.weeds(5), P_MISC, SOLID | kind(K_WEED))
    s.one("stone0", A.stone(1), P_MISC, SOLID | kind(K_STONE))
    s.one("stone1", A.stone(6), P_MISC, SOLID | kind(K_STONE))
    s.one("twig", A.twig(), P_MISC, SOLID | kind(K_TWIG))
    s.obj("stump", A.stump(), P_MISC, prop_extra=kind(K_STUMP))
    s.obj("boulder", A.boulder(), P_MISC, prop_extra=kind(K_BOULDER))
    s.one("fence_h", A.fence("h"), P_MISC, SOLID)
    s.one("fence_v", A.fence("v"), P_MISC, SOLID)
    s.one("fence_post", A.fence("post"), P_MISC, SOLID)
    # the ground under the woods along the map edges: looks the same, but nobody walks into the trees
    s.one("grass_wall", A.grass(1), P_FIELD, SOLID)
    s.one("sand_wall", A.sand(), P_FIELD, SOLID)


def village_bits(s: Set, pal, square=True):
    s.one("sign", A.sign(), pal, SOLID)
    s.one("mailbox", A.mailbox(), pal, SOLID)
    s.one("barrel", A.barrel(), pal, SOLID)
    s.one("crate", A.crate(), pal, SOLID)
    if not square:
        return
    lamp = A.lamp()
    s.one("lamp.0.0", lamp[0], pal, 0, 1)
    s.one("lamp.0.1", lamp[1], pal, SOLID)
    s.objects["lamp"] = (1, 2, [s["lamp.0.0"], s["lamp.0.1"]])
    s.obj("bench", [A.bench()], pal)
    s.obj("well", A.well(), pal)
    s.obj("board", A.notice_board(), pal)


def building_set(s: Set, tag, pal):
    parts = A.building_parts()
    for (r, part), pic in parts.items():
        s.one(f"b{tag}.{part}.{r}", pic, pal, 0 if part == "door" else SOLID, 1 if r == 0 else 0)


def outdoor_farm():
    s = Set("farm", [PL.FIELD, PL.FLORA, B_RED, PL.CROPS, B_GREEN, PL.MISC])
    s.one("till_dry", A.tilled(False), P_FIELD, TILL)
    s.one("till_wet", A.tilled(True), P_FIELD, TILL)
    nature(s)
    s.obj("fruit", A.tree("fruit"), P_FLORA, solid_rows=(2,), prio_rows=(0, 1), prop_extra=kind(K_FRUIT))
    s.one("sapling", A.sapling(), P_FLORA, SOLID | kind(K_SAPLING))
    village_bits(s, P_B1, square=False)
    s.obj("bin", [A.shipping_bin()], P_B1)
    s.obj("hutch", A.hutch(), P_B1, prio_rows=(0,), open_cells=((1, 1),))
    s.obj("windmill", A.windmill(), P_B3, solid_rows=(3, 4, 5), prio_rows=(0, 1, 2))
    building_set(s, "r", P_B1)
    s.obj("log", [A.log()], P_MISC, prop_extra=kind(K_LOG))
    s.obj("coop", A.hutch(), P_B3, prio_rows=(0,), open_cells=((1, 1),))
    s.one("m_sprinkler", A.sprinkler(), P_MISC, SOLID | kind(K_MACHINE))
    s.one("m_qsprinkler", A.sprinkler(True), P_MISC, SOLID | kind(K_MACHINE))
    s.one("m_jar", A.jar(), P_MISC, SOLID | kind(K_MACHINE))
    s.one("m_keg", A.keg(), P_MISC, SOLID | kind(K_MACHINE))
    s.one("m_furnace", A.farm_furnace(), P_MISC, SOLID | kind(K_MACHINE))
    s.one("m_statue", A.golden_statue(), P_MISC, SOLID | kind(K_MACHINE))
    for c in range(5):
        s.one(f"m_chest{c}", HA.chest(c), P_MISC, SOLID | kind(K_MACHINE))
    for name in A.CROP_LOOK:
        for st in range(1, 5):
            s.one(f"crop.{name}.{st}", A.crop(name, st), 5, kind(K_CROP))
    s.one("crop.seed", A.crop("turnip", 0), 5, kind(K_CROP))
    return s


def outdoor_town():
    s = Set("town", [PL.FIELD, PL.FLORA, B_RED, B_BLUE, B_GREEN, PL.MISC])
    s.one("pad0", A.Pic(16, 16, 0), P_FIELD)    # keeps the shared nature metatiles at the farm set's numbers
    s.one("pad1", A.Pic(16, 16, 0), P_FIELD)
    nature(s)
    village_bits(s, P_B1)
    building_set(s, "r", P_B1)
    building_set(s, "b", P_B2)
    building_set(s, "g", P_B3)
    s.obj("windmill", A.windmill(), P_B3, solid_rows=(3, 4, 5), prio_rows=(0, 1, 2))
    s.obj("log", [A.log()], P_MISC, prop_extra=kind(K_LOG))
    # travel and the wider world
    bus = A.bus()
    s.obj("bus", bus, P_B2, solid_rows=(1, 2), prio_rows=(0,))
    s.obj("minecart", A.minecart(), P_MISC)
    s.obj("cactus", A.cactus(), P_FLORA, solid_rows=(1,), prio_rows=(0,))
    s.obj("palm", A.palm(), P_FLORA, solid_rows=(2,), prio_rows=(0, 1))
    s.one("ore_copper", A.ore_rock(14), P_MISC, SOLID | kind(K_ORE))
    s.one("ore_iron", A.ore_rock(5), P_MISC, SOLID | kind(K_ORE))
    s.one("ore_gold", A.ore_rock(13), P_MISC, SOLID | kind(K_ORE))
    s.one("forage_shell", A.shell(), P_FLORA, SOLID | kind(K_FORAGE))
    s.one("forage_desert", A.desert_forage(), P_FLORA, SOLID | kind(K_FORAGE))
    s.one("fest_egg", A.fest_egg(12), P_FLORA, SOLID | kind(K_FEST))
    s.obj("trailer", A.hitch_trailer(), P_B1, prio_rows=())
    return s


def outdoor_holler():
    """Holler Road and the Chocolate Works: the single-wide, the coop, Walton Market, the ruins."""
    s = Set("holler", [PL.FIELD, PL.FLORA, PL.TRAILER, B_GREEN, PL.STONE, PL.MISC])
    s.one("pad0", A.Pic(16, 16, 0), P_FIELD)
    s.one("pad1", A.Pic(16, 16, 0), P_FIELD)
    nature(s)
    village_bits(s, P_B2)
    T, ST = P_B1, P_B3      # TRAILER palette in slot 4, STONE in slot 6
    s.obj("singlewide", HA.single_wide(), T, prio_rows=(0,), open_cells=((5, 2),))
    s.one("back_steps", HA.back_steps(), T, 0)
    s.one("front_steps", HA.front_steps(), T, 0)
    s.one("clothesline", HA.clothesline(), T, SOLID)
    s.obj("coop", A.hutch(), P_B2, prio_rows=(0,))
    s.one("gate_open", HA.gate_open(), P_MISC, 0)
    s.obj("walton", HA.walton_front(), T, prio_rows=(0,), open_cells=((4, 3), (5, 3)))
    s.one("asphalt0", HA.asphalt(1), T, 0)
    s.one("asphalt1", HA.asphalt(2), T, 0)
    s.one("lot_line", HA.lot_line(), T, 0)
    s.obj("car_blue", HA.car(12), T)
    s.obj("car_red", HA.car(15), T)
    s.obj("corral", HA.cart_corral(), T)
    s.one("brick", HA.brick_wall(0), ST, SOLID)
    s.one("brick_broken", HA.brick_wall(1), ST, SOLID)
    s.obj("smokestack", HA.smokestack(), ST, solid_rows=(3,), prio_rows=(0, 1, 2))
    s.one("rubble", HA.rubble(), ST, SOLID)
    s.one("conveyor", HA.conveyor(), ST, SOLID)
    s.obj("factory_sign", HA.old_sign(), ST)
    s.one("concrete0", HA.concrete(1), ST, 0)
    s.one("concrete1", HA.concrete(3), ST, 0)
    s.one("bridge", HA.bridge(), ST, 0)
    s.one("letter", HA.letter_on_ground(), ST, SOLID)
    s.one("gate_chain", HA.gate_closed(), ST, SOLID)
    return s


def indoor():
    s = Set("indoor", [PL.FLOOR, PL.FURN, B_RED, PL.CROPS, B_GREEN, PL.MISC])
    F, U = P_FIELD, P_FLORA  # palette slots 2 and 3 hold FLOOR and FURN here
    for i in range(2):
        s.one(f"floor{i}", A.wood_floor(i), F, 8)
    s.one("wall", A.wall(5), F, SOLID)
    s.one("wall_win", A.wall(5, window=True), F, SOLID)
    s.one("wall_g", A.wall(7), F, SOLID)
    s.one("wall_g_win", A.wall(7, window=True), F, SOLID)
    s.one("wall_top", A.wall_top(), F, SOLID)
    s.one("wall_dots", A.wall_dots(5), F, SOLID)
    s.one("wall_g_dots", A.wall_dots(7), F, SOLID)
    s.one("tiles", A.tile_floor(), F, 8)
    for part in ("l", "m", "r"):
        s.one(f"sofa_{part}", A.sofa(part, 7), U, SOLID)
        s.one(f"sofab_{part}", A.sofa(part, 8), U, SOLID)
    fl = A.floor_lamp()
    s.one("flamp.0.0", fl[0], U, 0, 1)
    s.one("flamp.0.1", fl[1], U, SOLID)
    s.objects["flamp"] = (1, 2, [s["flamp.0.0"], s["flamp.0.1"]])
    s.one("exit", A.door_exit(), F, 0)
    for part in ("tl", "t", "tr", "l", "c", "r", "bl", "b", "br"):
        s.one(f"rug_r_{part}", A.rug(9, 10, part), F, 8)
        s.one(f"rug_b_{part}", A.rug(11, 12, part), F, 8)
    for part in ("l", "m", "r", "reg"):
        s.one(f"counter_{part}", A.counter(part), U, SOLID)
    for g in range(4):
        s.one(f"shelf{g}", A.shelf(g), U, SOLID)
    for g in range(3):
        s.one(f"books{g}", A.bookshelf(g), U, SOLID)
    b = A.bed()
    s.one("bed.0.0", b[0], U, SOLID)
    s.one("bed.0.1", b[1], U, SOLID)
    s.objects["bed"] = (1, 2, [s["bed.0.0"], s["bed.0.1"]])
    for part in ("l", "m", "r", "one"):
        s.one(f"table_{part}", A.table(part), U, SOLID)
    s.one("chair", A.chair(), U, SOLID)
    s.one("pew", A.pew(), U, SOLID)
    s.one("pulpit", A.pulpit(), U, SOLID)
    s.one("altar", A.altar(), U, SOLID)
    s.one("stained", A.stained_glass(), U, SOLID)
    s.one("stool", A.stool(), U, SOLID)
    s.one("plant", A.plant(), U, SOLID)
    for name, fn in (("fridge", A.fridge), ("cooler", A.drinks_cooler), ("arcade", A.arcade), ("furnace", A.furnace)):
        t = fn()
        s.one(f"{name}.0.0", t[0], U, SOLID, 1)
        s.one(f"{name}.0.1", t[1], U, SOLID)
        s.objects[name] = (1, 2, [s[f"{name}.0.0"], s[f"{name}.0.1"]])
    s.one("stove", A.stove(), U, SOLID)
    s.one("tv", A.tv(), U, SOLID)
    s.one("anvil", A.anvil(), U, SOLID)
    s.one("hay", A.hay(), U, SOLID)
    s.one("bowl_food", A.bowl(14), U, SOLID)
    s.one("bowl_water", A.bowl(8), U, SOLID)
    s.obj("fireplace", A.fireplace(), U)
    s.obj("bundles", A.bundle_board(), U)
    s.one("fence_h", A.fence("h"), P_MISC, SOLID)
    s.one("fence_v", A.fence("v"), P_MISC, SOLID)
    s.one("fence_post", A.fence("post"), P_MISC, SOLID)
    s.one("barrel", A.barrel(), P_B1, SOLID)
    s.one("crate", A.crate(), P_B1, SOLID)
    # the single-wide: bathrooms, closet, laundry, the chicken & guinea pig room; Walton Market's back rooms
    s.one("toilet", HA.toilet(), U, SOLID)
    s.obj("tub", [HA.bathtub()[0]], U)
    s.one("vanity", HA.vanity(), U, SOLID)
    s.one("closet", HA.closet_rack(), U, SOLID)
    s.one("washer", HA.washer(), U, SOLID)
    s.one("dryer", HA.washer(True), U, SOLID)
    s.one("incubator", HA.incubator(), U, SOLID)
    s.obj("chicktank", [HA.chick_tank()[0]], U)
    s.one("shavings0", HA.shavings(1), U, 8)
    s.one("shavings1", HA.shavings(2), U, 8)
    s.obj("piggrid", HA.pig_grid(), U)
    s.one("desk_pc", HA.desk_pc(), U, SOLID)
    s.one("lockers", HA.lockers(), U, SOLID)
    s.one("pallet", HA.pallet(), U, SOLID)
    s.one("walton_counter", HA.walton_counter(), U, SOLID)
    return s


def mine():
    s = Set("mine", [PL.MINE, PL.FLORA, B_RED, PL.CROPS, B_GREEN, PL.MISC])
    M = P_FIELD
    for i in range(3):
        s.one(f"mfloor{i}", A.mine_floor(i * 5 + 2), M, 0)
    for i in range(2):
        s.one(f"mwall{i}", A.mine_wall(i * 3 + 1), M, SOLID)
    for i, ore in enumerate((0, 0, 11, 12, 13, 14, 15)):
        s.one(f"mrock{i}", A.mine_rock(ore, i), M, SOLID | kind(K_STONE))
    s.one("ladder", A.ladder(), M, 0)
    s.one("stairs_up", A.stairs_down(), M, 0)
    return s


ALL = [outdoor_farm, outdoor_town, indoor, mine, outdoor_holler]
