"""Items: tools, seeds, crops, resources, forage, fish, food, animal products.  Icons are 16x16 sprites drawn
in the item palette (sprite palette 7)."""
from __future__ import annotations

import math

from gfxkit import Pic

ICON_PAL = [(0, 0, 0), (36, 28, 36), (248, 248, 240), (176, 176, 188), (104, 104, 120),   # 1 outline 2 white 3-4 greys
            (184, 132, 80), (120, 80, 52),                                               # 5-6 browns
            (224, 64, 56), (240, 148, 48), (248, 216, 72),                               # 7 red 8 orange 9 yellow
            (120, 196, 80), (52, 128, 60), (72, 128, 220), (156, 88, 188), (240, 160, 196), (232, 200, 160)]
# 10 light green 11 dark green 12 blue 13 purple 14 pink 15 tan

# item kinds
K_TOOL, K_SEED, K_CROP, K_RES, K_FORAGE, K_FISH, K_FOOD, K_ANIMAL, K_PIG, K_CRAFT, K_GIFT = range(11)
SEASONS = {"spring": 1, "summer": 2, "fall": 4, "winter": 8}

# crops: name, seasons, days to grow, regrow days (0 = one harvest), seed price, sell price, colour, shape
CROPS = [
    ("turnip", "spring", 4, 0, 20, 35, 15, "root"), ("potato", "spring", 6, 0, 50, 80, 5, "root"),
    ("cauliflower", "spring", 12, 0, 80, 175, 2, "head"), ("kale", "spring", 6, 0, 70, 110, 11, "leafy"),
    ("garlic", "spring", 4, 0, 40, 60, 2, "root"), ("strawberry", "spring", 8, 4, 100, 120, 7, "berry"),
    ("green bean", "spring", 10, 3, 60, 40, 10, "pod"), ("tulip", "spring", 6, 0, 20, 30, 14, "flower"),
    ("tomato", "summer", 11, 4, 50, 60, 7, "round"), ("corn", "summer fall", 14, 4, 150, 50, 9, "cob"),
    ("blueberry", "summer", 13, 4, 80, 50, 12, "berry"), ("melon", "summer", 12, 0, 80, 250, 10, "big"),
    ("hot pepper", "summer", 5, 3, 40, 40, 7, "pepper"), ("radish", "summer", 6, 0, 40, 90, 7, "root"),
    ("wheat", "summer fall", 4, 0, 10, 25, 9, "grain"), ("sunflower", "summer fall", 8, 0, 200, 80, 9, "flower"),
    ("pumpkin", "fall", 13, 0, 100, 320, 8, "big"), ("yam", "fall", 10, 0, 60, 160, 13, "root"),
    ("eggplant", "fall", 5, 5, 20, 60, 13, "pepper"), ("cranberry", "fall", 7, 5, 240, 75, 7, "berry"),
    ("grape", "fall", 10, 3, 60, 80, 13, "berry"),
    ("rhubarb", "spring", 13, 0, 100, 220, 7, "pod"), ("starapple", "summer", 13, 0, 400, 750, 9, "berry"),
    ("beet", "fall", 6, 0, 20, 100, 13, "root"), ("moon melon", "spring summer fall winter", 16, 0, 0, 900, 2, "big"),
]

TOOLS = ["hoe", "watering can", "axe", "pickaxe", "scythe", "fishing rod", "sword"]
RES = [("wood", 2, 5), ("stone", 2, 3), ("fiber", 1, 10), ("sap", 2, 15), ("clay", 20, 15), ("coal", 15, 4),
       ("copper ore", 5, 8), ("iron ore", 10, 3), ("gold ore", 25, 9), ("copper bar", 60, 8), ("iron bar", 120, 3),
       ("gold bar", 250, 9), ("quartz", 25, 2), ("amethyst", 100, 13), ("ruby", 250, 7), ("moonstone", 400, 12), ("slime", 5, 10), ("bat wing", 15, 6),
       ("geode", 50, 4), ("jade", 200, 10), ("topaz", 80, 9), ("emerald", 250, 11), ("aquamarine", 180, 12),
       ("diamond", 750, 2), ("spirit essence", 60, 13), ("shadow shard", 150, 13)]
# artifacts for the museum (found in mine rocks and tilled soil)
ARTIFACTS = [("arrowhead", 40, 5), ("old coin", 80, 9), ("clay doll", 60, 7), ("rusty spoon", 25, 6),
             ("bone flute", 120, 2), ("founders' compass", 200, 9), ("moon tablet", 300, 12), ("fossil fern", 150, 11)]
MUSEUM = [a[0] for a in ARTIFACTS] + ["quartz", "jade", "topaz", "amethyst", "aquamarine", "emerald", "ruby",
                                       "moonstone", "diamond"]
FORAGE = [("wild leek", "spring", 60, 10), ("daffodil", "spring", 30, 9), ("dandelion", "spring", 40, 9),
          ("wild berries", "spring summer", 25, 14), ("morel", "spring", 150, 6),
          ("spice berry", "summer", 80, 7), ("sweet pea", "summer", 50, 13), ("grape leaf", "summer", 40, 13),
          ("hazelnut", "fall", 90, 5), ("blackberry", "fall", 20, 13), ("chanterelle", "fall", 160, 8),
          ("wild plum", "fall", 80, 13), ("holly", "winter", 80, 7), ("snow yam", "winter", 100, 15),
          ("winter root", "winter", 70, 5), ("crystal fruit", "winter", 150, 12)]
# fish: name, seasons, where (1 lake 2 river 4 pond 8 mine), time (1 day 2 night 3 any), price, difficulty 1-9, colour
FISH = [("sunfish", "spring summer", 1 | 4, 1, 30, 2, 9), ("bluegill", "spring summer fall", 1 | 2 | 4, 1, 40, 2, 12),
        ("largemouth bass", "spring summer fall", 1, 3, 100, 5, 11), ("catfish", "spring fall", 2, 3, 200, 7, 4),
        ("rainbow trout", "summer", 2, 1, 65, 4, 14), ("carp", "spring summer fall", 1 | 4, 3, 30, 3, 5),
        ("perch", "winter", 1 | 2, 1, 55, 3, 9), ("pike", "summer winter", 1, 3, 100, 6, 11),
        ("walleye", "fall winter", 1 | 2, 2, 105, 6, 9), ("eel", "spring fall", 1, 2, 85, 6, 4),
        ("cave fish", "spring summer fall winter", 8, 3, 75, 4, 3),
        ("moon minnow", "spring summer fall winter", 1, 2, 1500, 9, 12),
        # the ocean at Driftwood Beach
        ("sardine", "spring fall winter", 16, 1, 40, 3, 3), ("anchovy", "spring fall", 16, 3, 30, 3, 12),
        ("red snapper", "summer fall", 16, 3, 50, 4, 7), ("tuna", "summer winter", 16, 1, 100, 7, 12),
        ("flounder", "spring summer", 16, 1, 100, 5, 5), ("pufferfish", "summer", 16, 1, 200, 8, 9),
        ("squid", "winter", 16, 2, 80, 6, 14), ("halibut", "spring summer winter", 16, 3, 80, 5, 4),
        # the oasis out at Sundown Flats
        ("sandfish", "spring summer fall winter", 32, 1, 75, 6, 8)]
# fruit trees: fruit, season, sell, colour
FRUIT_TREES = [("cherry", "spring", 80, 7), ("peach", "summer", 140, 8), ("apple", "fall", 100, 7),
               # Kentucky natives: the pawpaw (late summer), the persimmon (fall, sweet after frost), and the
               # Kentucky coffeetree, whose pods hold beans folks roasted for coffee
               ("pawpaw", "summer", 150, 10), ("persimmon", "fall", 130, 8), ("coffeetree pod", "fall", 45, 6)]
SAPLING_NAME = {"coffeetree pod": "kentucky coffee tree sapling"}
SAPLING_PRICE = {"pawpaw": 1600, "persimmon": 1600, "coffeetree pod": 1200}
# beach and desert finds (not in the season forage tables)
BEACH = [("clam", 50, 3), ("cockle", 50, 15), ("mussel", 30, 12), ("coral", 80, 7), ("sea urchin", 160, 13),
         ("rainbow shell", 300, 14)]
DESERT = [("cactus fruit", 75, 10), ("coconut", 100, 5)]
FOOD = [  # name, price (buy), sell, energy, colour; Quik Stop and Lounge sell these
    ("soda", 40, 10, 20, 7), ("holler jolt", 120, 30, 60, 10), ("chips", 30, 8, 15, 9), ("jerky", 60, 20, 35, 6),
    ("coffee", 50, 15, 30, 6), ("hot dog", 80, 25, 50, 8), ("candy bar", 25, 6, 12, 14), ("ice cream", 60, 20, 30, 14),
    ("salad", 0, 110, 45, 10), ("fried egg", 0, 35, 40, 9), ("omelet", 0, 125, 60, 9), ("pancakes", 0, 80, 70, 5),
    ("pumpkin pie", 0, 385, 110, 8), ("fish stew", 0, 175, 90, 12), ("corn bread", 0, 90, 60, 9),
    ("moon pie", 0, 600, 200, 2), ("persimmon pudding", 0, 420, 120, 8), ("pawpaw bread", 0, 260, 90, 10)]
ANIMAL = [("egg", 50, 2), ("large egg", 95, 2), ("milk", 125, 2), ("truffle", 625, 6), ("pig fluff", 80, 15)]
PIG = [("pig pellets", 30, 5), ("veggie treat", 60, 10), ("hay", 20, 9)]
CRAFT = [("quality sprinkler", 250, 9), ("sprinkler", 100, 3), ("scarecrow", 50, 5), ("chest", 60, 5), ("fertilizer", 10, 6), ("jar", 100, 5),
         ("keg", 200, 6), ("furnace", 150, 4), ("flour", 50, 2), ("pickles", 120, 11), ("jam", 150, 13),
         ("wine", 300, 13), ("juice", 200, 8)]

# expansion foods: name, sell, energy, colour (cooked unless sold somewhere); effects live in FOOD_FX
NEW_FOOD = [("holler skillet", 160, 95, 9), ("blackberry cobbler", 210, 110, 13), ("pawpaw custard", 280, 125, 10),
            ("lakewarden chowder", 260, 145, 2), ("quarryman's stew", 240, 135, 6), ("chapel garden tea", 70, 35, 10),
            ("ridge trail mix", 90, 55, 5), ("moon melon sorbet", 700, 160, 14), ("restorative broth", 150, 85, 9),
            ("chocolate", 120, 50, 6), ("hot cocoa", 80, 40, 6)]
BUYABLE_FOOD = {"hot cocoa": 90}
# food effects: name -> (hp, buff, minutes).  buffs: 1 speed 2 luck 3 farming 4 fishing 5 mining 6 foraging 7 defense
FOOD_FX = {
    "coffee": (0, 1, 90), "holler jolt": (0, 1, 120), "hot cocoa": (10, 1, 60),
    "holler skillet": (35, 3, 180), "blackberry cobbler": (30, 2, 120), "pawpaw custard": (45, 0, 0),
    "lakewarden chowder": (55, 4, 180), "quarryman's stew": (60, 7, 180), "chapel garden tea": (10, 2, 120),
    "ridge trail mix": (15, 6, 120), "moon melon sorbet": (30, 1, 120), "restorative broth": (80, 0, 0),
    "chocolate": (20, 2, 120), "fish stew": (40, 4, 120), "omelet": (30, 3, 120), "pumpkin pie": (50, 2, 180),
    "persimmon pudding": (40, 5, 180), "pawpaw bread": (30, 6, 120), "moon pie": (80, 2, 240),
    "corn bread": (30, 0, 0), "pancakes": (25, 0, 0), "salad": (20, 0, 0), "fried egg": (15, 0, 0),
    "hot dog": (20, 0, 0), "jerky": (15, 7, 60),
}
CHESTS = [("wood chest", 150), ("iron chest", 450), ("timber chest", 300), ("painted chest", 600), ("walton tote", 120)]
JEWELRY = [("gold necklace", 1500, 9), ("pearl necklace", 2000, 3), ("ruby pendant", 2500, 13)]

ITEMS = []  # (name, kind, sell price, buy price, energy, extra, icon pic)


def add(name, kind, sell, buy=0, energy=0, extra=0, icon=None):
    ITEMS.append((name, kind, sell, buy, energy, extra, icon))
    return len(ITEMS) - 1


def icon_tool(name):
    p = Pic(16, 16)
    if name == "hoe":
        p.line(3, 13, 11, 5, 5); p.line(4, 13, 12, 5, 6)
        p.rect(10, 2, 14, 4, 3); p.rect(13, 2, 14, 7, 4)
    elif name == "watering can":
        p.ellipse(7, 10, 5, 4, 12); p.rect(2, 8, 12, 13, 12); p.line(12, 9, 15, 5, 12)
        p.rect(4, 5, 9, 6, 4); p.set(15, 4, 2)
    elif name == "axe":
        p.line(4, 14, 11, 3, 5); p.line(5, 14, 12, 3, 6)
        p.ellipse(11, 5, 3.5, 3, 3); p.rect(10, 2, 11, 8, 4)
    elif name == "pickaxe":
        p.line(4, 14, 10, 4, 5); p.line(5, 14, 11, 4, 6)
        for t in range(-6, 7):
            p.set(8 + t, 4 + abs(t) // 2, 3)
            p.set(8 + t, 5 + abs(t) // 2, 4)
    elif name == "scythe":
        p.line(3, 14, 9, 3, 5); p.line(4, 14, 10, 3, 6)
        for t in range(0, 10):
            p.set(9 - t, 3 + int(math.sin(t / 3) * 3), 3)
            p.set(9 - t, 4 + int(math.sin(t / 3) * 3), 2)
    elif name == "fishing rod":
        p.line(2, 14, 13, 2, 6); p.line(3, 14, 14, 2, 5)
        p.line(13, 2, 14, 12, 2); p.disc(14, 13, 1.2, 7)
        p.rect(3, 11, 5, 13, 4)
    else:  # sword
        p.line(4, 12, 13, 3, 3); p.line(5, 12, 14, 3, 2)
        p.line(2, 10, 6, 14, 6); p.rect(2, 13, 3, 14, 5)
    p.outline(1)
    return p


def icon_seed(colour):
    p = Pic(16, 16)
    p.rect(3, 2, 12, 14, 15)
    p.rect(3, 2, 12, 4, 5)
    p.disc(8, 9, 3, colour)
    p.set(7, 8, 2)
    p.outline(1)
    return p


def icon_crop(colour, shape):
    p = Pic(16, 16)
    if shape == "root":
        p.ellipse(8, 10, 4.5, 4, colour); p.line(8, 14, 8, 15, 6)
        for x in (6, 8, 10):
            p.line(8, 6, x, 1, 10)
    elif shape == "head":
        p.ellipse(8, 10, 6, 4, 11); p.ellipse(8, 8, 4.5, 3.5, colour); p.noise([15], 2, 0.2, 5, 6, 11, 10)
    elif shape == "leafy":
        for a in range(0, 360, 60):
            r = math.radians(a)
            p.ellipse(8 + math.cos(r) * 3, 8 + math.sin(r) * 3, 3, 2.5, 11 if a % 120 else 10)
    elif shape == "berry":
        for x, y in ((6, 8), (10, 8), (8, 11), (8, 6)):
            p.disc(x, y, 2.6, colour)
        p.set(7, 6, 2); p.line(8, 3, 9, 1, 11)
    elif shape == "pod":
        p.ellipse(8, 9, 2.2, 6, colour); p.line(7, 4, 7, 14, 11)
    elif shape == "flower":
        for a in range(0, 360, 72):
            r = math.radians(a)
            p.disc(8 + math.cos(r) * 3.5, 7 + math.sin(r) * 3.5, 2.5, colour)
        p.disc(8, 7, 2, 9 if colour != 9 else 6); p.line(8, 10, 8, 15, 11)
    elif shape == "round":
        p.disc(8, 9, 5.5, colour); p.set(6, 6, 2); p.rect(7, 3, 9, 4, 11)
    elif shape == "cob":
        p.ellipse(8, 8, 3, 6.5, colour); p.line(4, 14, 7, 4, 10); p.line(12, 14, 9, 4, 10)
        for y in range(3, 14, 2):
            p.set(7, y, 8); p.set(9, y + 1, 8)
    elif shape == "big":
        p.ellipse(8, 9, 6.5, 5.5, colour)
        for x in (5, 8, 11):
            p.line(x, 5, x, 14, 11 if colour == 10 else 6)
        p.rect(7, 2, 8, 4, 11)
    elif shape == "pepper":
        p.ellipse(8, 9, 3, 5.5, colour); p.line(8, 3, 9, 1, 11); p.set(7, 6, 2)
    elif shape == "grain":
        for x in (5, 8, 11):
            p.line(x, 15, x, 4, 9); p.ellipse(x, 5, 1.2, 3, 8)
    else:
        p.disc(8, 8, 5, colour)
    p.outline(1)
    return p


def icon_blob(colour, shape="rock"):
    p = Pic(16, 16)
    if shape == "rock":
        p.ellipse(8, 10, 6, 4.5, 3); p.ellipse(7, 9, 4, 3, colour if colour != 3 else 2); p.set(5, 8, 2)
    elif shape == "wood":
        p.rect(2, 6, 13, 11, 5); p.ellipse(13, 8.5, 2, 3, 15); p.rect(2, 10, 13, 11, 6)
    elif shape == "fiber":
        for x in range(4, 13, 2):
            p.line(x, 14, x + 1, 2, 10 if x % 4 else 11)
    elif shape == "bar":
        for y, x in ((9, 2), (5, 5)):
            p.rect(x, y, x + 9, y + 4, colour); p.rect(x + 1, y, x + 8, y, 2)
    elif shape == "gem":
        for y in range(4, 13):
            hw = 5 - abs(y - 7) if y < 7 else int((12 - y) * 1.2)
            p.rect(8 - hw, y, 8 + hw, y, colour)
        p.set(6, 6, 2); p.set(7, 5, 2)
    elif shape == "drop":
        p.disc(8, 10, 4, colour); p.line(8, 2, 8, 7, colour); p.set(7, 9, 2)
    elif shape == "fish":
        p.ellipse(7, 8, 5.5, 3, colour); p.line(12, 8, 15, 5, colour); p.line(12, 8, 15, 11, colour)
        p.set(4, 7, 1); p.line(5, 10, 10, 10, 2)
    elif shape == "egg":
        p.ellipse(8, 9, 4, 5, colour); p.set(6, 7, 2)
    elif shape == "bottle":
        p.rect(5, 5, 10, 14, colour); p.rect(6, 2, 9, 5, colour); p.rect(5, 8, 10, 10, 2)
    elif shape == "can":
        p.rect(4, 3, 11, 14, colour); p.rect(4, 3, 11, 4, 3); p.rect(5, 7, 10, 10, 2)
    elif shape == "bag":
        p.ellipse(8, 10, 5.5, 4.5, colour); p.rect(5, 3, 10, 6, colour); p.rect(5, 6, 10, 6, 6)
    elif shape == "plate":
        p.ellipse(8, 11, 6.5, 3, 2); p.ellipse(8, 8, 4.5, 3, colour)
    elif shape == "mushroom":
        p.ellipse(8, 7, 6, 4, colour); p.rect(6, 8, 9, 14, 15); p.set(5, 6, 2)
    elif shape == "leaf":
        p.ellipse(8, 8, 3.5, 6, colour); p.line(8, 2, 8, 15, 11)
    elif shape == "box":
        p.rect(2, 4, 13, 13, colour); p.rect(2, 4, 13, 5, 5); p.line(2, 4, 13, 13, 6)
    p.outline(1)
    return p


def icon_zone():
    p = Pic(16, 16)
    p.rect(3, 0, 12, 15, 10)
    p.rect(3, 0, 4, 15, 11)
    p.rect(11, 0, 12, 15, 11)
    return p


def icon_track():
    p = Pic(16, 16)
    p.rect(3, 0, 12, 15, 4)
    p.rect(4, 0, 11, 15, 3)
    return p


def icon_progress():
    p = Pic(16, 16)
    p.rect(6, 0, 9, 15, 9)
    return p


def build():
    ITEMS.clear()
    add("nothing", K_TOOL, 0, icon=Pic(16, 16))
    for t in TOOLS:
        add(t, K_TOOL, 0, icon=icon_tool(t))
    crop_seed = {}
    for (name, seasons, days, regrow, sprice, price, colour, shape) in CROPS:
        crop_seed[name] = add(name + " seeds", K_SEED, sprice // 2, sprice, 0, 0, icon_seed(colour))
    crop_item = {}
    for (name, seasons, days, regrow, sprice, price, colour, shape) in CROPS:
        crop_item[name] = add(name, K_CROP, price, 0, max(5, price // 8), 0, icon_crop(colour, shape))
    for (name, price, colour) in RES:
        shape = {"wood": "wood", "fiber": "fiber", "sap": "drop", "clay": "rock"}.get(name)
        if shape is None:
            shape = "bar" if "bar" in name else ("gem" if name in ("quartz", "amethyst", "ruby", "moonstone") else "rock")
        add(name, K_RES, price, 0, 0, 0, icon_blob(colour, shape))
    for (name, seasons, price, colour) in FORAGE:
        shape = "mushroom" if name in ("morel", "chanterelle") else ("leaf" if name in ("grape leaf", "holly") else "berry")
        if name in ("wild leek", "snow yam", "winter root"):
            shape = "root"
        if name in ("daffodil", "dandelion", "sweet pea"):
            shape = "flower"
        add(name, K_FORAGE, price, 0, max(5, price // 6), SEASONS_MASK(seasons),
            icon_crop(colour, shape) if shape in ("root", "berry", "flower") else icon_blob(colour, shape))
    for (name, seasons, price, colour) in FRUIT_TREES:
        add(name, K_CROP, price, 0, max(5, price // 6), 0, icon_blob(colour, "drop"))
    for (name, seasons, price, colour) in FRUIT_TREES:
        p = Pic(16, 16); p.line(8, 14, 8, 6, 6); p.ellipse(8, 6, 4, 3, 11); p.disc(6, 5, 1.2, colour); p.outline(1)
        buy = SAPLING_PRICE.get(name, 1500)
        add(SAPLING_NAME.get(name, name + " sapling"), K_CRAFT, buy // 6, buy, 0, 0, p)
    p = Pic(16, 16); p.ellipse(8, 10, 3.5, 4, 6); p.rect(5, 5, 11, 7, 5); p.outline(1)
    add("tree seed", K_RES, 5, 0, 0, 0, p)
    p = Pic(16, 16)
    for (x, y, c) in ((5, 5, 14), (10, 4, 9), (8, 7, 12), (4, 8, 9), (11, 8, 14)):
        p.disc(x, y, 2, c)
    p.line(8, 9, 8, 14, 11); p.line(8, 10, 5, 14, 11); p.line(8, 10, 11, 14, 11); p.outline(1)
    add("bouquet", K_GIFT, 50, 200, 0, 0, p)
    for (name, price, colour) in BEACH + DESERT:
        add(name, K_FORAGE, price, 0, max(5, price // 6), 15, icon_blob(colour, "drop" if name == "cactus fruit" else ("egg" if name in ("clam", "cockle", "mussel", "coconut") else "gem")))
    for (name, price, colour) in ARTIFACTS:
        add(name, K_RES, price, 0, 0, 0, icon_blob(colour, "bar" if name in ("old coin", "moon tablet") else "gem"))
    for (name, seasons, where, time, price, diff, colour) in FISH:
        add(name, K_FISH, price, 0, max(10, price // 5), diff, icon_blob(colour, "fish"))
    for (name, buy, sell, energy, colour) in FOOD:
        shape = {"soda": "can", "holler jolt": "can", "coffee": "bottle", "chips": "bag", "candy bar": "box",
                 "jerky": "bag"}.get(name, "plate")
        add(name, K_FOOD, sell, buy, energy, 0, icon_blob(colour, shape))
    for (name, price, colour) in ANIMAL:
        add(name, K_ANIMAL, price, 0, 25, 0, icon_blob(colour, "egg" if "egg" in name else (
            "bottle" if name == "milk" else ("mushroom" if name == "truffle" else "fiber"))))
    for (name, price, colour) in PIG:
        add(name, K_PIG, price // 2, price, 0, 0, icon_blob(colour, "bag" if name != "hay" else "fiber"))
    p = Pic(16, 16)
    p.disc(8, 10, 4, 12); p.disc(8, 10, 2.2, 2); p.line(4, 2, 8, 6, 9); p.line(12, 2, 8, 6, 9); p.outline(1)
    add("moon pendant", K_GIFT, 500, 3000, 0, 0, p)
    p = Pic(16, 16)
    p.rect(3, 12, 12, 15, 3); p.ellipse(8, 8, 5.5, 3.5, 9); p.disc(4, 7, 2.2, 9); p.set(3, 6, 1)
    p.rect(6, 6, 9, 6, 2); p.set(12, 2, 2); p.outline(1)
    add("golden guinea pig statue", K_CRAFT, 0, 0, 0, 0, p)
    p = Pic(16, 16)
    p.rect(3, 8, 12, 12, 9); p.rect(3, 5, 4, 8, 9); p.rect(7, 4, 8, 8, 9); p.rect(11, 5, 12, 8, 9)
    p.set(8, 10, 12); p.set(5, 10, 7); p.set(10, 10, 14); p.outline(1)
    add("moon crown", K_GIFT, 5000, 0, 0, 0, p)
    add("ui zone", K_CRAFT, 0, icon=icon_zone())
    add("ui track", K_CRAFT, 0, icon=icon_track())
    add("ui progress", K_CRAFT, 0, icon=icon_progress())
    for (name, price, colour) in CRAFT:
        add(name, K_CRAFT, price, 0, 0, 0, icon_blob(colour, "box" if name not in ("flour", "pickles", "jam", "wine", "juice") else "bottle"))
    # ---- the Holler Road expansion (appended so older item ids never move)
    for (name, sell, energy, colour) in NEW_FOOD:
        add(name, K_FOOD, sell, 0 if name not in BUYABLE_FOOD else BUYABLE_FOOD[name], energy, 0,
            icon_blob(colour, "bottle" if name in ("chapel garden tea", "hot cocoa") else ("box" if name == "chocolate" else "plate")))
    import holler_art as HA
    for c, (name, price) in enumerate(CHESTS):
        add(name, K_CRAFT, price // 4, price, 0, 0, HA.chest(c))
    p = Pic(16, 16)
    p.disc(4, 11, 3, 4); p.disc(12, 11, 3, 4); p.disc(4, 11, 1.4, 0); p.disc(12, 11, 1.4, 0)
    p.line(4, 11, 8, 6, 7); p.line(8, 6, 12, 11, 7); p.line(6, 6, 10, 6, 7); p.line(11, 4, 12, 11, 3); p.outline(1)
    add("bicycle", K_CRAFT, 600, 2500, 0, 0, p)
    for (name, price, colour) in JEWELRY:
        p = Pic(16, 16)
        p.ellipse(8, 7, 5, 5, colour); p.ellipse(8, 7, 3.6, 3.6, 0); p.rect(3, 0, 12, 4, 0)
        p.disc(8, 12, 2.4, 7 if "ruby" in name else (2 if "pearl" in name else 9)); p.outline(1)
        add(name, K_GIFT, price // 3, price, 0, 0, p)
    p = Pic(16, 16)
    p.rect(3, 4, 12, 12, 15); p.line(3, 4, 7, 8, 6); p.line(12, 4, 8, 8, 6); p.set(8, 9, 7); p.outline(1)
    add("old letter", K_RES, 0, 0, 0, 0, p)
    p = Pic(16, 16)
    p.rect(7, 8, 8, 14, 15); p.rect(5, 6, 10, 9, 6); p.disc(8, 4, 3, 6); p.disc(5, 3, 2, 7); p.disc(11, 3, 2, 8); p.disc(8, 1, 2, 3); p.outline(1)
    add("grafted sapling", K_CRAFT, 0, 0, 0, 0, p)
    p = Pic(16, 16)
    p.ellipse(8, 8, 6, 6, 2); p.ellipse(8, 8, 4.4, 4.4, 0); p.rect(2, 1, 13, 3, 0); p.disc(8, 13, 1.6, 3); p.outline(1)
    add("platinum kada", K_GIFT, 0, 0, 0, 0, p)
    # every item gets its own hand-drawn icon (icons.py); anything it doesn't know keeps the one above
    import icons as ICONS
    season_of = {c[0]: c[1] for c in CROPS}
    crop_pics = {}
    for k, it in enumerate(ITEMS):
        if it[1] == K_CROP:
            pic = ICONS.crop(it[0])
            if pic is not None:
                crop_pics[it[0]] = pic
    for k, it in enumerate(ITEMS):
        name = it[0]
        base = name[:-6] if name.endswith(" seeds") else name
        pic = ICONS.make(name, it[1], season_of.get(base), crop_pics)
        if pic is not None:
            ITEMS[k] = it[:6] + (pic,)
    return crop_seed, crop_item


def SEASONS_MASK(s):
    return sum(SEASONS[w] for w in s.split())


def ids():
    return {name: i for i, (name, *_r) in enumerate(ITEMS)}


# crafting (from the START menu) and cooking (the farmhouse stove): result, [(ingredient, count)] up to 3.
# "any fish" takes whatever fish you have.
CRAFT_RECIPES = [
    ("sprinkler", [("copper bar", 1), ("iron bar", 1)]),
    ("quality sprinkler", [("iron bar", 1), ("gold bar", 1), ("quartz", 1)]),
    ("jar", [("wood", 50), ("stone", 40), ("coal", 8)]),
    ("keg", [("wood", 30), ("copper bar", 1), ("iron bar", 1)]),
    ("furnace", [("copper ore", 20), ("stone", 25)]),
]
COOK_RECIPES = [
    ("fried egg", [("egg", 1)]),
    ("omelet", [("egg", 2)]),
    ("pancakes", [("flour", 1), ("egg", 1)]),
    ("salad", [("wild leek", 1), ("dandelion", 1)]),
    ("corn bread", [("corn", 1), ("flour", 1)]),
    ("fish stew", [("any fish", 1), ("tomato", 1)]),
    ("coffee", [("coffeetree pod", 2)]),
    ("persimmon pudding", [("persimmon", 2), ("flour", 1), ("egg", 1)]),
    ("pawpaw bread", [("pawpaw", 1), ("flour", 1)]),
    ("pumpkin pie", [("pumpkin", 1), ("flour", 1), ("egg", 1)]),
    ("moon pie", [("moon melon", 1), ("flour", 1), ("egg", 1)]),
    ("holler skillet", [("egg", 1), ("potato", 1)]),
    ("blackberry cobbler", [("blackberry", 1), ("flour", 1), ("egg", 1)]),
    ("pawpaw custard", [("pawpaw", 1), ("milk", 1), ("egg", 1)]),
    ("lakewarden chowder", [("catfish", 1), ("milk", 1), ("potato", 1)]),
    ("quarryman's stew", [("any fish", 1), ("potato", 1), ("morel", 1)]),
    ("chapel garden tea", [("sweet pea", 1), ("wild leek", 1)]),
    ("ridge trail mix", [("hazelnut", 1), ("blackberry", 1)]),
    ("moon melon sorbet", [("moon melon", 1), ("milk", 1)]),
    ("restorative broth", [("morel", 1), ("egg", 1), ("wild leek", 1)]),
    ("hot cocoa", [("chocolate", 1), ("milk", 1)]),
]
# learned from Eric once his three letters come home (index into COOK_RECIPES of the first locked one)
CHOC_RECIPE = ("chocolate", [("milk", 1), ("sap", 3)])
# what a jar / keg makes from a crop (fruit -> jam / wine, the rest -> pickles / juice), and how many days
FRUITS = ("cherry", "peach", "apple", "pawpaw", "persimmon", "strawberry", "blueberry", "melon", "cranberry", "grape", "wild berries", "blackberry", "wild plum",
          "spice berry", "crystal fruit")
# the Grange's community bundles: name, four items, reward item, reward count
BUNDLES = [
    ("Spring Crops", ["turnip", "potato", "cauliflower", "kale"], "sprinkler", 3),
    ("Summer Crops", ["tomato", "corn", "blueberry", "melon"], "quality sprinkler", 1),
    ("Fall Crops", ["pumpkin", "yam", "eggplant", "cranberry"], "keg", 1),
    ("Foragers", ["wild leek", "spice berry", "chanterelle", "holly"], "jar", 2),
    ("Fishers", ["sunfish", "bluegill", "largemouth bass", "catfish"], "holler jolt", 10),
    ("Ranchers", ["egg", "large egg", "pig fluff", "hay"], "veggie treat", 10),
    ("Smiths", ["copper bar", "iron bar", "gold bar", "quartz"], "furnace", 1),
    ("Artisans", ["jam", "pickles", "wine", "juice"], "moon melon seeds", 3),
    ("Kentucky", ["pawpaw", "persimmon", "coffeetree pod", "hazelnut"], "golden guinea pig statue", 1),
    ("Beachcombers", ["clam", "coral", "sardine", "rainbow shell"], "quality sprinkler", 2),
]
