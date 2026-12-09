import sys, random
sys.path.insert(0, "tools")
from snesgfx import tile4, pal_bytes
random.seed(1)
tiles = bytearray()
# tile 0 grass, 1 dirt
for base in ((1, 2, 3), (4, 5, 6)):
    px = [random.choice(base) for _ in range(64)]
    tiles += tile4(px)
pal = [(0, 0, 0), (60, 150, 60), (80, 180, 70), (40, 120, 50), (150, 110, 60), (170, 130, 80), (120, 90, 50)] + [(255, 255, 255)] * 9
spr = bytearray()
for k in range(4):  # 16x16 sprite = 4 tiles, but VRAM layout needs row of 16 tiles; store separately
    spr += tile4([7 if (x + y) % 4 else 8 for y in range(8) for x in range(8)])
open("build/sp_tiles.bin", "wb").write(tiles)
open("build/sp_pal.bin", "wb").write(pal_bytes(pal))
open("build/sp_spr.bin", "wb").write(spr)
open("build/sp_sprpal.bin", "wb").write(pal_bytes([(0, 0, 0)] + [(255, 0, 0)] * 7 + [(255, 255, 0)] * 8))
