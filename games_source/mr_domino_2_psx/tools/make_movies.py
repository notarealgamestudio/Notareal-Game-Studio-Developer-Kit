#!/usr/bin/env python3
"""Pre-rendered movies for Mr. Domino 2 (PlayStation .STR: MDEC video + CD-XA audio).

Makes the nine films the engine plays from the disc folder MOV (src/movie.c):

  OPENING.STR   the opening film (title first press, and OPTION > OPENING)     ~26 s
  ENDING.STR    the final ending after the last stage                          ~16 s
  TAG0..TAG5    one tag film per character (Mr., Miss, Bruce, Pierre, DAM?0, Aidom)  4 s each
  STAFF.STR     the staff roll                                                 ~27 s

Every film is 320x240 at 15 fps, drawn here with Pillow (chunky 5x7 pixel lettering, flat
15-bit-like colours) into PNG frames, muxed with a WAV soundtrack cut from the owner's
"12 - C4.mp3" (the song of the intro, title, menu, ending and staff roll), encoded to an
MJPEG AVI and turned into a .STR by psxavenc.  The old in-engine opening and ending stay
in src/main.c as the fallback when a film is not on the disc.

Needs: Pillow, ffmpeg and psxavenc (https://github.com/WonderfulToolchain/psxavenc).
  PSXAVENC=/path/to/psxavenc PSXAVENC_LIB=/path/to/ffmpeg/lib python3 tools/make_movies.py
Outputs go to build_assets_local/mov/ (not committed); iso.xml puts them on the disc.
"""
import math, os, shutil, subprocess, sys, tempfile
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(PROJ, '..', '..'))
OUT = os.path.join(PROJ, 'build_assets_local', 'mov')
MUSIC = os.path.join(ROOT, '12 - C4.mp3')
W, H, FPS = 320, 240, 15

# ------------------------------------------------------------------ 5x7 pixel font
_F = {
    'A': ".###./#...#/#...#/#####/#...#/#...#/#...#", 'B': "####./#...#/#...#/####./#...#/#...#/####.",
    'C': ".####/#..../#..../#..../#..../#..../.####", 'D': "####./#...#/#...#/#...#/#...#/#...#/####.",
    'E': "#####/#..../#..../####./#..../#..../#####", 'F': "#####/#..../#..../####./#..../#..../#....",
    'G': ".####/#..../#..../#.###/#...#/#...#/.###.", 'H': "#...#/#...#/#...#/#####/#...#/#...#/#...#",
    'I': "#####/..#../..#../..#../..#../..#../#####", 'J': "..###/....#/....#/....#/....#/#...#/.###.",
    'K': "#...#/#..#./#.#../##.../#.#../#..#./#...#", 'L': "#..../#..../#..../#..../#..../#..../#####",
    'M': "#...#/##.##/#.#.#/#.#.#/#...#/#...#/#...#", 'N': "#...#/##..#/#.#.#/#..##/#...#/#...#/#...#",
    'O': ".###./#...#/#...#/#...#/#...#/#...#/.###.", 'P': "####./#...#/#...#/####./#..../#..../#....",
    'Q': ".###./#...#/#...#/#...#/#.#.#/#..#./.##.#", 'R': "####./#...#/#...#/####./#.#../#..#./#...#",
    'S': ".####/#..../#..../.###./....#/....#/####.", 'T': "#####/..#../..#../..#../..#../..#../..#..",
    'U': "#...#/#...#/#...#/#...#/#...#/#...#/.###.", 'V': "#...#/#...#/#...#/#...#/#...#/.#.#./..#..",
    'W': "#...#/#...#/#...#/#.#.#/#.#.#/##.##/#...#", 'X': "#...#/#...#/.#.#./..#../.#.#./#...#/#...#",
    'Y': "#...#/#...#/.#.#./..#../..#../..#../..#..", 'Z': "#####/....#/...#./..#../.#.../#..../#####",
    '0': ".###./#...#/#..##/#.#.#/##..#/#...#/.###.", '1': "..#../.##../..#../..#../..#../..#../#####",
    '2': ".###./#...#/....#/...#./..#../.#.../#####", '3': "####./....#/....#/.###./....#/....#/####.",
    '4': "...#./..##./.#.#./#..#./#####/...#./...#.", '5': "#####/#..../####./....#/....#/#...#/.###.",
    '6': ".###./#..../#..../####./#...#/#...#/.###.", '7': "#####/....#/...#./..#../.#.../.#.../.#...",
    '8': ".###./#...#/#...#/.###./#...#/#...#/.###.", '9': ".###./#...#/#...#/.####/....#/....#/.###.",
    ' ': "...../...../...../...../...../...../.....", '.': "...../...../...../...../...../.##../.##..",
    ',': "...../...../...../...../.##../.##../.#...", '!': "..#../..#../..#../..#../..#../...../..#..",
    '?': ".###./#...#/....#/...#./..#../...../..#..", '-': "...../...../...../#####/...../...../.....",
    ':': "...../.##../.##../...../.##../.##../.....", "'": "..#../..#../...../...../...../...../.....",
    '*': "...../#.#.#/.###./#####/.###./#.#.#/.....", '/': "....#/...#./...#./..#../.#.../.#.../#....",
    '+': "...../..#../..#../#####/..#../..#../.....", '(': "...#./..#../.#.../.#.../.#.../..#../...#.",
    ')': ".#.../..#../...#./...#./...#./..#../.#...", '#': ".#.#./.#.#./#####/.#.#./#####/.#.#./.#.#.",
    '=': "...../...../#####/...../#####/...../.....", '&': ".##../#..#./#.#../.#.../#.#.#/#..#./.##.#",
}
GLYPH = {k: v.split('/') for k, v in _F.items()}


def tw(s, sc=1):
    return len(s) * 6 * sc - sc


def text(d, x, y, s, sc=1, col=(255, 255, 255), center=False, shadow=None):
    s = s.upper()
    if center:
        x = (W - tw(s, sc)) // 2
    layers = ([(sc, sc, shadow)] if shadow else []) + [(0, 0, col)]
    for ox, oy, c in layers:
        cx = x + ox
        for ch in s:
            g = GLYPH.get(ch, GLYPH['?'])
            for ry, row in enumerate(g):
                for rx, px in enumerate(row):
                    if px == '#':
                        d.rectangle([cx + rx * sc, y + oy + ry * sc, cx + rx * sc + sc - 1, y + oy + ry * sc + sc - 1], fill=c)
            cx += 6 * sc


def vgrad(img, top, bot):
    d = ImageDraw.Draw(img)
    for y in range(H):
        k = y / (H - 1)
        d.line([(0, y), (W, y)], fill=(int(top[0] + (bot[0] - top[0]) * k), int(top[1] + (bot[1] - top[1]) * k), int(top[2] + (bot[2] - top[2]) * k)))


def box(d, x0, y0, x1, y1, fill=None, outline=None, w=1):
    d.rectangle([x0, y0, x1, y1], fill=fill, outline=outline, width=w)


def hazard(d, y0, y1, c1=(232, 190, 44), c2=(24, 22, 26), step=18):
    d.rectangle([0, y0, W, y1], fill=c2)
    for x in range(-(y1 - y0) - step, W + step, step):
        d.polygon([(x, y1), (x + step // 2, y1), (x + step // 2 + (y1 - y0), y0), (x + (y1 - y0), y0)], fill=c1)


def stars(d, t, n=34, seed=7):
    for i in range(n):
        sx = (i * 53 + seed * 17 + (t // 3 if i % 3 == 0 else 0)) % (W - 2)
        sy = (i * 37 + seed * 11) % (H - 40)
        b = 150 + 80 * ((i * 7 + t // 6) % 3 == 0)
        d.rectangle([sx, sy, sx + 1, sy + 1], fill=(b, b, min(255, b + 20)))


def pips_layout(n):
    L = {0: [], 1: [(0, 0)], 2: [(-1, -1), (1, 1)], 3: [(-1, -1), (0, 0), (1, 1)],
         4: [(-1, -1), (1, -1), (-1, 1), (1, 1)], 5: [(-1, -1), (1, -1), (0, 0), (-1, 1), (1, 1)],
         6: [(-1, -1), (1, -1), (-1, 0), (1, 0), (-1, 1), (1, 1)],
         7: [(-1, -1), (0, -1), (1, -1), (-1, 0), (1, 0), (-1, 1), (1, 1)],
         8: [(-1, -1), (0, -1), (1, -1), (-1, 0), (1, 0), (-1, 1), (0, 1), (1, 1)],
         9: [(-1, -1), (0, -1), (1, -1), (-1, 0), (0, 0), (1, 0), (-1, 1), (0, 1), (1, 1)]}
    return L.get(n, [])


def domino(w, h, top, bot, ptop=2, pbot=5, pip=(250, 248, 240), edge=(30, 26, 34), eyes=False, chrome=False):
    """A hero domino as an RGBA sprite with a centre line and pips."""
    im = Image.new('RGBA', (w + 6, h + 6), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    r = max(2, w // 6)
    d.rounded_rectangle([3, 3, 3 + w, 3 + h], radius=r, fill=top, outline=edge, width=max(1, w // 14))
    d.rectangle([4, 3 + h // 2 - 1, 2 + w, 3 + h // 2 + 1], fill=edge)
    if chrome:
        for k in range(1, 5):
            d.line([(5 + (w - 4) * k // 5, 5), (5 + (w - 4) * (k - 1) // 5 + 3, h + 1)], fill=(210, 240, 255, 90))
    pr = max(1, w // 9)
    for (cx, cy, pts) in ((-1, 0.25, ptop), (1, 0.75, pbot)):
        px0 = 3 + w // 2 + cx * (w // 5)
        py0 = 3 + int(h * cy)
        dx, dy = w // 5.2, h // 5.6
        for (a, b) in pips_layout(pts):
            d.ellipse([px0 + a * dx - pr, py0 + b * dy - pr, px0 + a * dx + pr, py0 + b * dy + pr], fill=pip)
    if eyes:
        for ex in (w * 0.36, w * 0.64):
            d.ellipse([3 + ex - w * 0.10, 3 + h * 0.14, 3 + ex + w * 0.10, 3 + h * 0.14 + w * 0.20], fill=(250, 250, 250), outline=edge)
            d.ellipse([3 + ex - w * 0.04, 3 + h * 0.17, 3 + ex + w * 0.04, 3 + h * 0.17 + w * 0.08], fill=(20, 20, 30))
    return im


def paste_rot(img, spr, cx, cy, angle):
    if angle:
        r = spr.rotate(angle, resample=Image.BICUBIC, expand=True)
    else:
        r = spr
    img.paste(r, (int(cx - r.width / 2), int(cy - r.height / 2)), r)


HEROES = [
    ('MR. DOMINO', (146, 52, 40), (226, 190, 58), (228, 52, 48), 2, 5, True, False),
    ('MISS DOMINO', (26, 96, 112), (236, 214, 210), (214, 60, 120), 3, 4, True, False),
    ('BRUCE', (74, 44, 118), (140, 132, 146), (196, 60, 44), 6, 6, False, False),
    ('PIERRE', (128, 68, 30), (240, 236, 226), (96, 60, 150), 1, 1, False, False),
    ('DAM?0', (30, 62, 42), (232, 196, 60), (26, 26, 26), 9, 9, False, False),
    ('AIDOM', (22, 48, 80), (206, 230, 240), (150, 200, 236), 1, 0, False, True),
]
TAGS = ["THE HERO - SURE AND STEADY", "THE STAR - QUICK AND LIGHT", "THE BRUTE - HEAVY HANDS",
        "THE ACE - COOL HEAD", "THE MYSTERY - NO ONE KNOWS", "THE MACHINE - BUILT TO RUN"]
STAGES = [('QUICK MART', (150, 46, 40)), ('TOY STORE', (30, 92, 150)), ('DINER KITCHEN', (24, 112, 100)),
          ('VIDEO ARCADE', (92, 44, 140)), ('BEACH BOARDWALK', (176, 104, 40)), ('TRAIN STATION', (40, 110, 60)),
          ('DOMINO FACTORY', (34, 46, 96))]
STAFF = ["*NO ONE CAN STOP MR. DOMINO 2", "",
         "*GAME DESIGN AND PROGRAMMING", "NOTAREAL GAME STUDIO", "",
         "*ORIGINAL GAME", "NO ONE CAN STOP MR. DOMINO", "1998", "",
         "*CAST", "MR. DOMINO   MISS DOMINO", "BRUCE   PIERRE   DAM?0", "AIDOM   THE CHROME ONE", "",
         "*MOVIES", "PRE-RENDERED ON THE CONSOLE", "MDEC PICTURE, XA SOUND", "",
         "*MUSIC", "12 - C4", "",
         "*STAGE ART", "THE SEVEN NEW STAGES", "AND THE HIDDEN BATTLEFIELD", "",
         "*SOUND EFFECTS", "THE SE BANK", "",
         "*THANK YOU FOR PLAYING!", "ALL SEVEN STAGES ARE CLEAR.", "AIDOM, THE CHROME ONE, IS YOURS.", "SEE YOU IN THE NEXT CHAIN!", ""]

# ------------------------------------------------------------------ films


def opening_frame(t):
    im = Image.new('RGB', (W, H)); d = ImageDraw.Draw(im)
    if t < 60:                                              # the beige loading card, word by word
        d.rectangle([0, 0, W, H], fill=(198, 180, 136))
        for i in range(40):
            d.rectangle([i * 8, 150 + (3 if i & 1 else -3), i * 8 + 7, 152 + (3 if i & 1 else -3)], fill=(40, 36, 34))
        for i, wd in enumerate(("NO", "ONE", "CAN", "STOP")):
            if t >= 3 + i * 8:
                text(d, (30, 92, 152, 214)[i], 26, wd, 3, (250, 248, 240), shadow=(70, 58, 40))
        if t >= 36:
            text(d, 0, 76, "MR. DOMINO 2!", 3, (250, 248, 240), center=True, shadow=(70, 58, 40))
        if t >= 44 and (t < 52 or (t // 3) & 1):
            text(d, 0, 168, "NOW LOADING!!", 2, (250, 248, 240), center=True, shadow=(70, 58, 40))
        return im
    if t < 120:                                             # rings of light grow into a white flash
        u = t - 60
        if u >= 52:
            d.rectangle([0, 0, W, H], fill=(255, 255, 255)); return im
        d.rectangle([0, 0, W, H], fill=(8, 14, 44))
        g = 26 + u * 2.2
        d.rectangle([160 - g, 120 - g, 160 + g, 120 + g], fill=(246, 240, 255))
        for k in range(6):
            rr = 20 + ((u * 3 + k * 44) % 150)
            br = 110 + 100 * k // 5
            d.ellipse([160 - rr, 120 - rr, 160 + rr, 120 + rr], outline=(br, br, 255), width=4)
        return im
    if t < 210:                                             # the Domino Factory: chain and press
        u = t - 120
        vgrad(im, (14, 16, 32), (46, 42, 60))
        text(d, 12, 10, "DOMINO FACTORY", 2, (250, 220, 120), shadow=(20, 16, 30))
        # background machines
        for i in range(5):
            x0 = 12 + i * 62
            box(d, x0, 56 + (i % 2) * 10, x0 + 40, 150, fill=(30, 32, 54), outline=(70, 74, 104))
            d.rectangle([x0 + 6, 66 + (i % 2) * 10, x0 + 14, 74 + (i % 2) * 10], fill=(90 + 40 * ((u // 4 + i) % 2), 200, 120))
        hazard(d, 196, 222)
        d.rectangle([0, 222, W, H], fill=(28, 26, 34))
        if u < 48:                                          # domino chain falls along the floor
            base = 190
            for i in range(12):
                ang = min(1.0, max(0.0, (u - 10 - i * 3) / 6.0)) * 82
                x = 30 + i * 23
                spr = domino(14, 34, (218, 180, 60), (224, 78, 56), 2, 5)
                paste_rot(im, spr, x + ang * 0.12, base - 17, -ang)
            if u > 38:
                text(d, 0, 150, "CLACK! CLACK! CLACK!", 1, (250, 244, 200), center=True)
        else:                                               # the giant press stamps a huge domino
            v = u - 48
            drop = min(1.0, v / 10.0)
            py = -90 + int(150 * drop)
            if v >= 10:
                sh = (v - 10) % 10
                if v - 10 < 8:
                    py += 4 if sh % 2 else -4
            box(d, 104, 0, 216, 34 + py + 90, fill=(52, 56, 78), outline=(96, 102, 138))
            box(d, 118, 34 + py + 90, 202, 46 + py + 90, fill=(224, 190, 60), outline=(30, 26, 34))
            big = domino(74, 122, (232, 196, 60), (220, 72, 52), 3, 5)
            paste_rot(im, big, 160, 190 - 61, 0 if v < 12 else (4 if v < 16 else 0))
            if v >= 12:
                text(d, 0, 54, "STAMP!", 2, (255, 250, 230), center=True, shadow=(150, 40, 30))
            for i in range(8):
                if v >= 12:
                    a = i * 0.785 + v * 0.15
                    rr = 30 + (v - 12) * 4
                    d.rectangle([160 + math.cos(a) * rr, 150 + math.sin(a) * rr * 0.7, 160 + math.cos(a) * rr + 3, 150 + math.sin(a) * rr * 0.7 + 3], fill=(255, 232, 150))
        return im
    if t < 280:                                             # tiles rain over the seven stages
        u = t - 210; i = min(6, u // 10); k = u % 10
        nm, col = STAGES[i]
        vgrad(im, (col[0] // 3, col[1] // 3, col[2] // 3), col)
        for j in range(14):
            x = (j * 53 + i * 29) % W
            y = ((k * 26 + j * 41) % (H + 60)) - 30
            ang = (k * 24 + j * 37) % 180 - 90
            col2 = STAGES[(i + 1 + j % 3) % 7]
            spr = domino(12, 24, col2[1], (240, 232, 210), 2, 3)
            paste_rot(im, spr, x + 6, y + 12, ang)
        box(d, 0, 92, W, 124, fill=(14, 14, 22))
        text(d, 10, 100, "STAGE %d" % (i + 1), 2, (255, 222, 90))
        text(d, 0, 140, nm, 3, (250, 248, 240), center=True, shadow=(16, 12, 24))
        return im
    if t < 350:                                             # the five heroes + AIDOM drop in
        u = t - 280; who = min(5, u // 12); k = u % 12
        nm, bg, body, acc, pt, pb, eyes, chrome = HEROES[who]
        vgrad(im, (bg[0] // 2, bg[1] // 2, bg[2] // 2), (bg[0] + 40, bg[1] + 40, bg[2] + 46))
        box(d, 0, 190, W, H, fill=(14, 16, 32))
        hr = min(1.0, k / 6.0)
        y = -60 + int(200 * hr) - (6 if k in (7, 9) else 0)
        spr = domino(60, 96, body, acc, pt, pb, eyes=eyes, chrome=chrome)
        paste_rot(im, spr, 160, y, (3 if k == 8 else 0))
        text(d, 0, 200, nm, 2, (250, 248, 240), center=True, shadow=(10, 10, 20))
        text(d, 12, 14, "HERO %d OF 6" % (who + 1), 1, (250, 240, 200))
        return im
    # the logo card
    d.rectangle([0, 0, W, H], fill=(10, 10, 16))
    for i in range(8):
        d.polygon([(0, 40 + i * 26), (W, 6 + i * 26), (W, 16 + i * 26), (0, 50 + i * 26)], fill=(40 + i * 4, 12, 16))
    text(d, 0, 68, "NO ONE CAN STOP", 2, (250, 248, 240), center=True, shadow=(120, 20, 20))
    box(d, 26, 100, W - 26, 102, fill=(240, 190, 60))
    text(d, 0, 112, "MR. DOMINO 2", 4, (255, 218, 76), center=True, shadow=(160, 36, 28))
    if (t // 4) & 1:
        text(d, 0, 196, "GET READY!", 2, (255, 250, 230), center=True, shadow=(120, 20, 20))
    return im


def ending_frame(t):
    im = Image.new('RGB', (W, H)); d = ImageDraw.Draw(im)
    if t < 90:                                              # the mother domino falls in the dark factory
        u = t
        vgrad(im, (10, 12, 34), (50, 38, 56))
        hazard(d, 186, 206)
        d.rectangle([0, 206, W, H], fill=(30, 26, 36))
        for i in range(10):
            x0 = 8 + i * 32
            box(d, x0, 60 + (i % 3) * 12, x0 + 20, 150, fill=(28, 30, 52), outline=(64, 68, 96))
        ang = -min(1.0, max(0.0, (u - 16) / 40.0)) ** 1.6 * 78
        spr = domino(84, 148, (226, 188, 56), (234, 206, 80), 3, 5, edge=(24, 20, 28))
        paste_rot(im, spr, 196 - ang * 1.1, 184 - 74 + abs(ang) * 0.3, ang)
        if u >= 8:
            text(d, 0, 12, "THE MOTHER DOMINO FALLS!", 2, (250, 248, 240), center=True, shadow=(18, 14, 30))
        if u >= 42:
            text(d, 0, 150, "THE CHAIN RUNS THROUGH", 1, (255, 222, 90), center=True)
        if u >= 58:
            text(d, 0, 164, "ALL SEVEN STAGES!", 1, (255, 222, 90), center=True)
        return im
    if t < 180:                                             # colour bands sweep past: every stage falls
        u = t - 90
        d.rectangle([0, 0, W, H], fill=(16, 14, 28))
        for i in range(7):
            nm, col = STAGES[i]
            x = W - ((u * 6 + i * 46) % (W + 170)) + 40
            box(d, x, 70 + i * 14, x + 150, 82 + i * 14, fill=col, outline=(240, 232, 210))
            text(d, x + 10, 72 + i * 14, nm, 1, (250, 248, 240))
        if u >= 20:
            text(d, 0, 22, "THE CITY IS SAFE...", 2, (250, 248, 240), center=True, shadow=(10, 10, 20))
        if u >= 52 and (u >= 60 or (u // 3) & 1):
            text(d, 0, 180, "FOR NOW!", 3, (255, 218, 76), center=True, shadow=(150, 36, 28))
        return im
    # congratulations card
    t2 = t - 180
    vgrad(im, (6, 8, 26), (16, 18, 48))
    stars(d, t, 40, 3)
    text(d, 0, 34, "CONGRATULATIONS!", 2, (255, 222, 90), center=True, shadow=(20, 16, 40))
    if (t2 // 4) & 1 or t2 > 40:
        text(d, 0, 100, "THE END", 4, (250, 248, 240), center=True, shadow=(60, 40, 100))
    spr = domino(40, 64, (232, 196, 60), (220, 72, 52), 2, 5, eyes=True)
    paste_rot(im, spr, 160, 194, 0)
    return im


def tag_frame(t, who):
    nm, bg, body, acc, pt, pb, eyes, chrome = HEROES[who]
    im = Image.new('RGB', (W, H)); d = ImageDraw.Draw(im)
    vgrad(im, (bg[0], bg[1], bg[2]), (min(255, bg[0] + 46), min(255, bg[1] + 46), min(255, bg[2] + 52)))
    box(d, 0, 186, W, H, fill=(14, 16, 32))
    box(d, 0, 62, W, 64, fill=(250, 240, 200))
    text(d, 0, 12, nm, 2, (250, 248, 240), center=True, shadow=(12, 10, 22))
    bob = 4 * math.sin(t * 0.22)
    spr = domino(66, 104, body, acc, pt, pb, eyes=eyes, chrome=chrome)
    paste_rot(im, spr, 160, 122 + bob, 3 * math.sin(t * 0.11))
    text(d, 0, 202, TAGS[who], 1, (250, 244, 220), center=True)
    if t >= 30 and ((t // 4) & 1):
        text(d, 0, 172, "THE END", 1, (255, 255, 255), center=True)
    if t > 50:
        k = (t - 50) * 14
        d.rectangle([0, 0, W, k], fill=(0, 0, 0)); d.rectangle([0, H - k, W, H], fill=(0, 0, 0))
    return im


def staff_frame(t, total):
    im = Image.new('RGB', (W, H)); d = ImageDraw.Draw(im)
    vgrad(im, (6, 8, 26), (16, 18, 48))
    stars(d, t, 46, 5)
    GAP = 20
    span = H + 30 + (len(STAFF) - 1) * GAP
    y0 = H - (t * span) // total
    for i, line in enumerate(STAFF):
        if not line:
            continue
        y = y0 + i * GAP
        if y < -10 or y > H:
            continue
        if line.startswith('*'):
            text(d, 0, y, line[1:], 2 if i < 2 else 1, (255, 222, 90), center=True, shadow=(30, 20, 10))
        else:
            text(d, 0, y, line, 1, (244, 244, 236), center=True)
    return im


# ------------------------------------------------------------------ encoding


def find_tool(env, names, extra=()):
    for n in (os.environ.get(env),) + tuple(names) + tuple(extra):
        if not n:
            continue
        p = shutil.which(n) or (n if os.path.isfile(n) else None)
        if p:
            return p
    return None


def ffmpeg_bin():
    p = find_tool('FFMPEG', ('ffmpeg', '/opt/freebuff/ffmpeg/b6.1.1/ffmpeg', '/usr/bin/ffmpeg'))
    if not p:
        sys.exit("ffmpeg not found (set FFMPEG)")
    return p


def wav_cut(out, start, dur):
    subprocess.run([ffmpeg_bin(), '-hide_banner', '-loglevel', 'error', '-ss', '%.2f' % start, '-t', '%.2f' % dur, '-i', MUSIC,
                    '-af', 'afade=t=in:d=0.6,afade=t=out:st=%.2f:d=1.2' % (dur - 1.4), '-ar', '37800', '-ac', '2', '-c:a', 'pcm_s16le', '-y', out], check=True)


def encode(name, frame_fn, nframes, audio_start, audio_dur, tmp):
    fdir = os.path.join(tmp, name)
    os.makedirs(fdir, exist_ok=True)
    for i in range(nframes):
        frame_fn(i).save(os.path.join(fdir, 'f%04d.png' % i))
    wav = os.path.join(tmp, name + '.wav'); avi = os.path.join(tmp, name + '.avi')
    wav_cut(wav, audio_start, audio_dur)
    subprocess.run([ffmpeg_bin(), '-hide_banner', '-loglevel', 'error', '-framerate', str(FPS), '-i', os.path.join(fdir, 'f%04d.png'),
                    '-i', wav, '-c:v', 'mjpeg', '-q:v', '2', '-pix_fmt', 'yuvj420p', '-c:a', 'pcm_s16le', '-y', avi], check=True)
    out = os.path.join(OUT, name + '.STR')
    env = os.environ.copy()
    lib = os.environ.get('PSXAVENC_LIB')
    if lib:
        env['LD_LIBRARY_PATH'] = lib + (':' + env['LD_LIBRARY_PATH'] if env.get('LD_LIBRARY_PATH') else '')
    r = subprocess.run([psxavenc_bin(), '-q', '-t', 'str', '-v', 'v2', '-f', '37800', '-b', '4', '-c', '2', '-s', '320x240',
                        '-r', str(FPS), '-x', '2', avi, out], env=env, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit("psxavenc failed for %s: %s" % (name, (r.stderr or r.stdout)[-800:]))
    shutil.rmtree(fdir, ignore_errors=True)
    with open(out, 'rb') as f:
        sectors = f.read(2336 * 8)
    if sectors.find(b'\x60\x01\x01\x80') < 0:               # an MDEC video sector header (magic 0x0160, type 0x8001)
        sys.exit("%s is not an STR stream (no 0x0160/0x8001 video sector in the first 8 sectors)" % name)
    print("%-8s %5d frames %6.1f s  %7.2f MB" % (name + '.STR', nframes, nframes / FPS, os.path.getsize(out) / 1048576.0))


def psxavenc_bin():
    p = find_tool('PSXAVENC', ('psxavenc', '/tmp/psxbuild/psxavenc'), ('/usr/local/bin/psxavenc',))
    if not p:
        sys.exit("psxavenc not found (set PSXAVENC; build https://github.com/WonderfulToolchain/psxavenc)")
    return p


def main():
    if not os.path.isfile(MUSIC):
        sys.exit("missing %s" % MUSIC)
    os.makedirs(OUT, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='domino2_mov_')
    try:
        encode('OPENING', opening_frame, 390, 4.0, 390 / FPS, tmp)
        encode('ENDING', ending_frame, 240, 42.0, 240 / FPS, tmp)
        for w in range(6):
            encode('TAG%d' % w, lambda t, w=w: tag_frame(t, w), 60, 58.0 + w * 1.5, 60 / FPS, tmp)
        total = 430
        encode('STAFF', lambda t: staff_frame(t, total), total, 72.0, total / FPS, tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("movies written to", OUT)


if __name__ == '__main__':
    main()
