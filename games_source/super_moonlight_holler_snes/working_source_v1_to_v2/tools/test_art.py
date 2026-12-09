import sys
sys.path.insert(0, "tools")
from gfxkit import Pic, TileSet, Metatiles, Palette
from snesgfx import tile4
ts = TileSet()
ts.add([0] * 64)
mt = Metatiles(ts)
p = Pic(16, 16, 0); mt.add("void", p, 0)
g = Pic(16, 16, 1); g.noise([2, 3], 1, 0.3); mt.add("grass", g, 0)
d = Pic(16, 16, 4); d.noise([5, 6], 2, 0.3); mt.add("path", d, 0)
w = Pic(16, 16, 7); w.noise([8], 3, 0.15); mt.add("water", w, 0, prop=3)
t = g.copy(); t.rect(6, 0, 9, 15, 6); mt.add("trunk", t, 0, prop=1)
c = Pic(16, 16, 0); c.disc(8, 8, 7.5, 3); c.noise([2], 5, 0.3, 2, 2, 13, 13); mt.add("canopy", c, 0, prio=1)
pal = Palette([(0, 0, 0), (70, 160, 60), (90, 190, 70), (40, 110, 40), (170, 130, 80), (190, 150, 100), (120, 80, 50), (50, 90, 200), (120, 170, 240)])
W, H = 48, 40
cells = bytearray(64 * 64); oc = bytearray(64 * 64)
for y in range(H):
    for x in range(W):
        v = mt["grass"]
        if x in (0, W - 1) or y in (0, H - 1): v = mt["trunk"]; oc[(y - 1) * 64 + x] = mt["canopy"] if y else 0
        if y == 20 or x == 24: v = mt["path"]
        if 30 <= x <= 38 and 5 <= y <= 12: v = mt["water"]
        if (x * 7 + y * 3) % 23 == 0 and v == mt["grass"]: v = mt["trunk"]; oc[(y - 1) * 64 + x] = mt["canopy"]
        cells[y * 64 + x] = v
open("build/t_tiles.bin", "wb").write(ts.bytes())
open("build/t_pal.bin", "wb").write(pal.bytes())
open("build/t_mt.bin", "wb").write(mt.words_bytes())
open("build/t_prop.bin", "wb").write(mt.props_bytes())
open("build/t_cells.bin", "wb").write(bytes(cells))
open("build/t_ocells.bin", "wb").write(bytes(oc))
# player frame 16x32: 4 rows of 2 tiles, stored row-major tile pairs
s = Pic(16, 32, 0)
s.disc(8, 7, 5, 2); s.rect(4, 13, 11, 24, 3); s.rect(4, 25, 6, 31, 4); s.rect(9, 25, 11, 31, 4); s.outline(1)
spr = b"".join(tile4(s.tile(tx, ty)) for ty in range(4) for tx in range(2))
open("build/t_spr.bin", "wb").write(spr)
open("build/t_sprpal.bin", "wb").write(Palette([(0, 0, 0), (20, 20, 30), (250, 200, 160), (200, 50, 60), (60, 60, 160)]).bytes())
print("tiles", len(ts.data))
