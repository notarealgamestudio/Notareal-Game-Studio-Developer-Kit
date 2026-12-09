"""Goodwill: the claw machine at Shawn's arcade (BG2 cabinet + sprites)."""
from __future__ import annotations

import random

import numpy as np
from PIL import Image, ImageDraw

import gw_m7 as M

# the glass box (screen pixels) - src/claw.c uses the same numbers
GL, GR, GT, GB = 40, 216, 32, 168
FLOOR = 150          # top of the prize pile
CHUTE_X = 56         # centre of the prize chute (bottom left)


def cabinet():
    img = Image.new("RGB", (256, 224), (36, 28, 44))
    d = ImageDraw.Draw(img)
    rnd = random.Random(8)
    # the cabinet body: pink and purple with chasing lights
    d.rectangle((20, 0, 235, 223), fill=(200, 72, 140))
    d.rectangle((24, 4, 231, 219), fill=(160, 48, 120))
    for x in range(26, 230, 8):
        d.ellipse((x, 6, x + 4, 10), fill=(255, 236, 120) if (x // 8) % 2 else (120, 228, 255))
        d.ellipse((x, 212, x + 4, 216), fill=(120, 228, 255) if (x // 8) % 2 else (255, 236, 120))
    M.text(d, 98, 14, "CLAW", (255, 236, 120), 2, shadow=(80, 20, 60))
    M.text(d, 150, 18, "CITY", (120, 228, 255), 1)
    # the glass: dark interior, reflection streaks
    d.rectangle((GL - 4, GT - 4, GR + 3, GB + 3), fill=(200, 204, 216))
    d.rectangle((GL, GT, GR - 1, GB - 1), fill=(44, 52, 84))
    for x in range(GL, GR, 2):
        d.line((x, GT, x, GB - 1), fill=(48, 58, 92) if (x // 2) % 3 == 0 else (44, 52, 84))
    d.line((GL + 10, GT + 4, GL + 30, GT + 40), fill=(96, 112, 156))
    d.line((GL + 14, GT + 4, GL + 34, GT + 40), fill=(80, 92, 132))
    # the gantry rail along the top
    d.rectangle((GL, GT, GR - 1, GT + 5), fill=(176, 180, 196))
    d.line((GL, GT + 5, GR - 1, GT + 5), fill=(100, 104, 120))
    # the prize chute: a clear walled box in the bottom left
    d.rectangle((GL, FLOOR - 20, GL + 32, GB - 1), fill=(60, 72, 108))
    d.rectangle((GL + 32, FLOOR - 20, GL + 34, GB - 1), fill=(200, 204, 216))
    d.rectangle((GL, FLOOR - 22, GL + 34, FLOOR - 20), fill=(200, 204, 216))
    # a heap of plush peeking from the bottom (the loose prizes are sprites on top)
    for _ in range(90):
        x, y = rnd.randrange(GL + 38, GR - 4), rnd.randrange(FLOOR + 4, GB - 2)
        c = rnd.choice([(240, 120, 168), (248, 216, 96), (120, 200, 255), (140, 220, 120), (220, 160, 110)])
        d.ellipse((x - 5, y - 4, x + 5, y + 4), fill=c)
    # control panel and the win door
    d.rectangle((28, 176, 227, 206), fill=(84, 36, 92))
    d.rectangle((GL, 180, GL + 32, 202), fill=(20, 16, 24))
    M.text(d, GL + 4, 188, "PRIZE", (255, 236, 120))
    d.ellipse((150, 182, 170, 202), fill=(232, 56, 64))
    d.ellipse((152, 183, 168, 196), fill=(255, 112, 112))
    d.rectangle((188, 186, 191, 200), fill=(40, 40, 48))
    d.ellipse((184, 178, 195, 189), fill=(232, 56, 64))
    return img


def plushie(kind):
    a = np.zeros((16, 16), np.int32)
    yy, xx = np.ogrid[:16, :16]

    def disc(cx, cy, r, c):
        a[(xx - cx) ** 2 + (yy - cy) ** 2 <= r * r] = c
    body, dark = [(2, 3), (4, 5), (6, 7), (8, 9), (10, 11), (12, 13)][kind]
    disc(7.5, 10, 5, body)               # body
    disc(7.5, 5, 4, body)                # head
    if kind == 0:                        # bear
        disc(4, 2, 1.8, body)
        disc(11, 2, 1.8, body)
        disc(7.5, 6.5, 1.5, dark)
    elif kind == 1:                      # bunny
        a[0:4, 5:7] = body
        a[0:4, 9:11] = body
        a[1:3, 6] = dark
        a[1:3, 9] = dark
    elif kind == 2:                      # frog
        disc(5, 2.5, 1.8, body)
        disc(10, 2.5, 1.8, body)
        a[7, 5:11] = dark
    elif kind == 3:                      # chick
        a[5:7, 11:14] = 9
    elif kind == 4:                      # cat
        a[0:3, 4] = body
        a[0:3, 11] = body
        a[1, 4] = dark
        a[1, 11] = dark
    else:                                # alien
        a[0:3, 7:9] = dark
        disc(7.5, 0.5, 1, dark)
    a[4, 5] = 1
    a[4, 10] = 1
    a[11:13, 6:10] = dark
    o = a.copy()
    for y in range(16):
        for x in range(16):
            if a[y, x] == 0 and any(0 <= y + dy < 16 and 0 <= x + dx < 16 and a[y + dy, x + dx] not in (0, 1)
                                    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0))):
                o[y, x] = 1
    return o


def claw(closed):
    a = np.zeros((32, 32), np.int32)
    a[0:6, 14:18] = 14                   # hub
    a[4:8, 10:22] = 15
    for side in (-1, 1):
        for k in range(14):
            if closed:
                x = 16 + side * (6 + (k // 4)) - side * max(0, k - 8)
            else:
                x = 16 + side * (6 + k // 2)
            y = 8 + k
            a[y, x - 1:x + 1] = 14
            a[y, x] = 15
        tip_x = 16 + side * (4 if closed else 13)
        a[22:24, min(tip_x, tip_x - side * 2):max(tip_x, tip_x - side * 2) + 1] = 15
    return a


def sprites():
    sh = np.zeros((32, 128), np.int32)
    sh[0:32, 0:32] = claw(False)
    sh[0:32, 32:64] = claw(True)
    sh[0:8, 0:8] = 0
    cable = np.zeros((16, 16), np.int32)
    cable[:, 7:9] = 14
    cable[:, 8] = 15
    sh[0:16, 64:80] = cable
    for k in range(6):
        p = plushie(k)
        x = 80 + (k % 3) * 16
        y = (k // 3) * 16
        sh[y:y + 16, x:x + 16] = p
    pal = [(0, 0, 0), (32, 20, 32), (220, 160, 110), (150, 96, 60), (248, 176, 208), (220, 104, 152),
           (140, 220, 120), (60, 140, 72), (255, 228, 96), (232, 152, 40), (200, 200, 216), (110, 110, 140),
           (150, 212, 255), (60, 120, 220), (176, 180, 196), (232, 236, 244)]
    return sh, pal


def emit(MA):
    img = cabinet()
    tb, mp, tw, th, pals = M._cached(img.tobytes() + b"cl1",
                                     lambda: M.bg_pack(img, npal=4, pal0=2, max_tiles=900, base_tile=1))
    MA.blob("cl_tiles", bytes(32) + tb)
    MA.blob("cl_map", M.map64(mp, tw, th))
    MA.blob("cl_pal", b"".join(M.palb(p, 16) for p in pals))
    sh, pal = sprites()
    data = M.sheet_bytes(sh)
    MA.blob("cl_spr", data)
    MA.blob("cl_spr_pal", M.palb(pal, 16))
    MA.table("cl_ptr", ["lo:cl_tiles", "bank:cl_tiles", len(tb) + 32, "lo:cl_map", "bank:cl_map", "lo:cl_pal",
                        "bank:cl_pal", "lo:cl_spr", "bank:cl_spr", len(data), "lo:cl_spr_pal", "bank:cl_spr_pal"])
    for k, v in (("CL_L", GL), ("CL_R", GR), ("CL_T", GT), ("CL_B", GB), ("CL_FLOOR", FLOOR),
                 ("CL_CHUTE", CHUTE_X)):
        MA.define(k, v)
