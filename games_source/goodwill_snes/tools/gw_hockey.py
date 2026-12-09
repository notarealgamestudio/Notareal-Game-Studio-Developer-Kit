"""Goodwill: art for the air hockey table at Shawn's arcade (BG2 picture + sprites)."""
from __future__ import annotations

import random
import sys

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, "tools")
import gw_m7 as M  # noqa: E402

# playfield (screen pixels) - src/hockey.c uses the same numbers
L, R, T, B = 40, 216, 24, 216
MID = (T + B) // 2
GL, GR = 96, 160


def table():
    img = Image.new("RGB", (256, 224), (36, 28, 44))
    d = ImageDraw.Draw(img)
    rnd = random.Random(4)
    # cabinet wood and chrome rails
    d.rectangle((24, 12, 231, 223), fill=(120, 72, 48))
    for y in range(12, 224, 6):
        d.line((24, y, 231, y), fill=(104, 60, 40))
    d.rectangle((L - 8, T - 8, R + 7, B + 7), fill=(200, 204, 212))
    d.rectangle((L - 6, T - 6, R + 5, B + 5), fill=(150, 154, 164))
    # the ice: white with a blue tint, air holes
    d.rectangle((L, T, R - 1, B - 1), fill=(232, 240, 248))
    for y in range(T + 4, B, 8):
        for x in range(L + 4 + (y // 8 % 2) * 4, R, 8):
            d.point((x, y), fill=(176, 196, 220))
    # markings
    d.rectangle((L, MID - 1, R - 1, MID), fill=(216, 56, 52))
    d.ellipse((128 - 24, MID - 24, 128 + 23, MID + 23), outline=(216, 56, 52))
    d.ellipse((128 - 23, MID - 23, 128 + 22, MID + 22), outline=(216, 56, 52))
    for y0, sgn in ((T, 1), (B - 1, -1)):
        d.arc((128 - 32, y0 - 32, 128 + 31, y0 + 31), 0 if sgn > 0 else 180, 180 if sgn > 0 else 360, fill=(48, 96, 200))
        d.line((L, y0 + sgn * 44, R - 1, y0 + sgn * 44), fill=(48, 96, 200))
    # goal slots
    d.rectangle((GL, T - 8, GR - 1, T - 1), fill=(20, 16, 24))
    d.rectangle((GL, B, GR - 1, B + 7), fill=(20, 16, 24))
    # score lamps area
    d.rectangle((24, 0, 231, 11), fill=(28, 24, 36))
    M.text(d, 80, 3, "SHAWNS AIR HOCKEY", (248, 200, 64))
    return img


def sprites():
    """64x32: red mallet (big, tile 0), blue mallet (big, tile 4), puck (small, tile 8), puck glow (tile 10)."""
    sh = np.zeros((32, 128), np.int32)
    for k, (c1, c2, c3) in enumerate(((2, 3, 4), (5, 6, 7))):
        ox = k * 32
        for y in range(32):
            for x in range(32):
                r2 = (x - 15.5) ** 2 + (y - 15.5) ** 2
                if r2 <= 11.5 ** 2:
                    sh[y, ox + x] = c2
                if r2 <= 11.5 ** 2 and y < 14 and r2 > 9 ** 2:
                    sh[y, ox + x] = c1
                if r2 <= 11.5 ** 2 and y > 18 and r2 > 8 ** 2:
                    sh[y, ox + x] = c3
                if r2 <= 5 ** 2:
                    sh[y, ox + x] = c1 if y < 15 else c2
                if 11.5 ** 2 < r2 <= 12.6 ** 2:
                    sh[y, ox + x] = 1
    sh[0:8, 0:8] = 0
    for y in range(16):
        for x in range(16):
            r2 = (x - 7.5) ** 2 + (y - 7.5) ** 2
            if r2 <= 6 ** 2:
                sh[y, 64 + x] = 9 if r2 > 4 ** 2 else 8
                if y < 6 and r2 < 3 ** 2:
                    sh[y, 64 + x] = 10
            elif r2 <= 7 ** 2:
                sh[y, 64 + x] = 1
    pal = [(0, 0, 0), (24, 20, 28), (255, 112, 104), (216, 40, 48), (140, 24, 36), (120, 176, 255), (48, 96, 216),
           (24, 52, 140), (40, 40, 48), (80, 80, 92), (180, 180, 196), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0),
           (0, 0, 0)]
    return sh, pal


def emit(MA):
    img = table()
    tb, mp, tw, th, pals = M._cached(img.tobytes() + b"hk1",
                                     lambda: M.bg_pack(img, npal=4, pal0=2, max_tiles=900, base_tile=1))
    MA.blob("hk_tiles", bytes(32) + tb)
    MA.blob("hk_map", M.map64(mp, tw, th))
    MA.blob("hk_pal", b"".join(M.palb(p, 16) for p in pals))
    sh, pal = sprites()
    MA.blob("hk_spr", M.sheet_bytes(sh))
    MA.blob("hk_spr_pal", M.palb(pal, 16))
    MA.table("hk_ptr", ["lo:hk_tiles", "bank:hk_tiles", len(tb) + 32, "lo:hk_map", "bank:hk_map", "lo:hk_pal",
                        "bank:hk_pal", "lo:hk_spr", "bank:hk_spr", len(M.sheet_bytes(sh)), "lo:hk_spr_pal",
                        "bank:hk_spr_pal"])
    for k, v in (("HK_L", L), ("HK_R", R), ("HK_T", T), ("HK_B", B), ("HK_MID", MID), ("HK_GL", GL), ("HK_GR", GR)):
        MA.define(k, v)
