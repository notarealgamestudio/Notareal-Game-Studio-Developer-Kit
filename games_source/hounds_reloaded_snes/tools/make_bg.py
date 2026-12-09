#!/usr/bin/env python3
"""Programmatic background generation: side-scroll themes (parallax BG2 + streamed BG1 levels),
top-down rooms/arenas, Mode 7 perspective maps, title logo/insignia, font."""
import os, sys, math, random
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
from gfxlib import *
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build'); PREV = os.path.join(B, 'preview'); os.makedirs(PREV, exist_ok=True)
KIT = os.path.join(ROOT, 'assets', 'kit')
inc = []

def write(name, data): open(os.path.join(B, name), 'wb').write(data)

# =================================================================== FONT (2bpp, tile = ASCII)
FONT5x7 = {
'A':["01110","10001","10001","11111","10001","10001","10001"],'B':["11110","10001","10001","11110","10001","10001","11110"],
'C':["01110","10001","10000","10000","10000","10001","01110"],'D':["11100","10010","10001","10001","10001","10010","11100"],
'E':["11111","10000","10000","11110","10000","10000","11111"],'F':["11111","10000","10000","11110","10000","10000","10000"],
'G':["01110","10001","10000","10111","10001","10001","01111"],'H':["10001","10001","10001","11111","10001","10001","10001"],
'I':["01110","00100","00100","00100","00100","00100","01110"],'J':["00111","00010","00010","00010","00010","10010","01100"],
'K':["10001","10010","10100","11000","10100","10010","10001"],'L':["10000","10000","10000","10000","10000","10000","11111"],
'M':["10001","11011","10101","10101","10001","10001","10001"],'N':["10001","10001","11001","10101","10011","10001","10001"],
'O':["01110","10001","10001","10001","10001","10001","01110"],'P':["11110","10001","10001","11110","10000","10000","10000"],
'Q':["01110","10001","10001","10001","10101","10010","01101"],'R':["11110","10001","10001","11110","10100","10010","10001"],
'S':["01111","10000","10000","01110","00001","00001","11110"],'T':["11111","00100","00100","00100","00100","00100","00100"],
'U':["10001","10001","10001","10001","10001","10001","01110"],'V':["10001","10001","10001","10001","10001","01010","00100"],
'W':["10001","10001","10001","10101","10101","10101","01010"],'X':["10001","10001","01010","00100","01010","10001","10001"],
'Y':["10001","10001","10001","01010","00100","00100","00100"],'Z':["11111","00001","00010","00100","01000","10000","11111"],
'0':["01110","10001","10011","10101","11001","10001","01110"],'1':["00100","01100","00100","00100","00100","00100","01110"],
'2':["01110","10001","00001","00010","00100","01000","11111"],'3':["11111","00010","00100","00010","00001","10001","01110"],
'4':["00010","00110","01010","10010","11111","00010","00010"],'5':["11111","10000","11110","00001","00001","10001","01110"],
'6':["00110","01000","10000","11110","10001","10001","01110"],'7':["11111","00001","00010","00100","01000","01000","01000"],
'8':["01110","10001","10001","01110","10001","10001","01110"],'9':["01110","10001","10001","01111","00001","00010","01100"],
'.':["00000","00000","00000","00000","00000","01100","01100"],',':["00000","00000","00000","00000","01100","00100","01000"],
'!':["00100","00100","00100","00100","00100","00000","00100"],'?':["01110","10001","00001","00010","00100","00000","00100"],
':':["00000","01100","01100","00000","01100","01100","00000"],"'":["00100","00100","01000","00000","00000","00000","00000"],
'-':["00000","00000","00000","11111","00000","00000","00000"],'/':["00001","00010","00010","00100","01000","01000","10000"],
'(':["00010","00100","01000","01000","01000","00100","00010"],')':["01000","00100","00010","00010","00010","00100","01000"],
'+':["00000","00100","00100","11111","00100","00100","00000"],'%':["11000","11001","00010","00100","01000","10011","00011"],
'"':["01010","01010","01010","00000","00000","00000","00000"],'#':["01010","01010","11111","01010","11111","01010","01010"],
'*':["00000","10101","01110","11111","01110","10101","00000"],'=':["00000","00000","11111","00000","11111","00000","00000"],
'<':["00010","00100","01000","10000","01000","00100","00010"],'>':["01000","00100","00010","00001","00010","00100","01000"],
'[':["01110","01000","01000","01000","01000","01000","01110"],']':["01110","00010","00010","00010","00010","00010","01110"],
'_':["00000","00000","00000","00000","00000","00000","11111"],'&':["01100","10010","10100","01000","10101","10010","01101"],
}
def font_tiles():
    tiles = []
    for code in range(128):
        t = np.zeros((8, 8), int)
        ch = chr(code)
        g = FONT5x7.get(ch.upper()) if 32 <= code < 127 else None
        if ch.islower() and ch.upper() in FONT5x7:
            g = FONT5x7[ch.upper()]
        if g:
            for y, row in enumerate(g):
                for x, b in enumerate(row):
                    if b == '1': t[y][x + 1] = 1
            # drop shadow (color 2) for legibility over art
            sh = np.zeros_like(t)
            sh[1:, 1:] = t[:-1, :-1]
            t = np.where(t == 1, 1, np.where(sh == 1, 2, 0))
        tiles.append(t)
    # UI glyphs in 0..31
    def g(i, rows):
        tiles[i] = np.array([[int(c) for c in r] for r in rows])
    g(1, ["33333333","32222222","32000000","32000000","32000000","32000000","32000000","32000000"])  # panel TL
    g(2, ["33333333","22222222","00000000","00000000","00000000","00000000","00000000","00000000"])  # top
    g(3, ["33333333","22222223","00000023","00000023","00000023","00000023","00000023","00000023"])  # TR
    g(4, ["32000000"] * 8)                                      # left
    g(5, ["00000023"] * 8)                                      # right
    g(6, ["32000000","32000000","32000000","32000000","32000000","32000000","32222222","33333333"])  # BL
    g(7, ["00000000"] * 6 + ["22222222", "33333333"])          # bottom
    g(8, ["00000023"] * 6 + ["22222223", "33333333"])          # BR
    g(9, ["00000000","11111111","13333331","13333331","13333331","13333331","11111111","00000000"])  # bar full
    g(10, ["00000000","11111111","13333001","13333001","13333001","13333001","11111111","00000000"]) # bar half
    g(11, ["00000000","11111111","10000001","10000001","10000001","10000001","11111111","00000000"]) # bar empty
    g(12, ["00000000","00011000","00122100","00122100","00122100","00122100","00111100","00000000"]) # bullet icon
    g(13, ["00011000","00111100","01133110","01133110","01111110","01111110","00111100","00000000"]) # grenade
    g(14, ["00000000","01100110","13311331","13333331","01333310","00133100","00011000","00000000"]) # heart
    g(15, ["00010000","00131000","01333100","13333310","00131000","00131000","00131000","00000000"]) # up arrow / skill
    g(16, ["00000000","00100000","00130000","00133000","00133300","00133000","00130000","00100000"]) # cursor right
    g(17, ["00000000","00000010","00000110","00001310","00013310","00001310","00000110","00000010"]) # cursor left
    g(18, ["22222222"] * 8)  # solid dark (panel fill)
    g(19, ["11111111"] * 8)  # solid
    g(20, ["00000000","00000011","00000110","00001100","11011000","01110000","00100000","00000000"]) # check
    g(21, ["11111111","12222221","12000021","12000021","12000021","12000021","12222221","11111111"]) # box
    g(22, ["00000000","00000000","00111100","01333310","01333310","00111100","00000000","00000000"]) # dot
    g(23, ["33300000","33300000","33300000","00000000","00000000","00000000","00000000","00000000"])
    return [tile_bytes(t, 2) for t in tiles]

# =================================================================== THEMES (side-scroll)
# BG palette rows: 2 = BG2 far layer, 3 = BG1 level, 4 = BG1 with animated lights (copy of 3, colors 13-15 cycle)
THEMES = {}
def T(name, bg2, bg1, sky, lights, dark=False):
    THEMES[name] = dict(bg2=[hexc(h) for h in bg2], bg1=[hexc(h) for h in bg1], sky=[hexc(h) for h in sky],
                        lights=[[hexc(h) for h in row] for row in lights], dark=dark)
T('checkpoint',
  ['000000', '0a0c12', '141820', '1e2430', '2a3240', 'a06030', 'e0a050', '161a1e', '22282e', '30383e', '3e464c', '602018', '0e1014', '505860', '808890', 'c0b080'],
  ['000000', '0a0b0d', '2a2e30', '3e4446', '5a6264', '2c3226', '424a36', '5e684a', '24221e', '3a362e', 'b09020', '1a1c1e', '4a2a22', '403010', '806020', 'e0c060'],
  ['1a0608', '4a1010', '802418', 'a83c1c', 'b85028', '6a2a20'], [['403010', '806020', 'e0c060'], ['504018', 'a08030', 'fff0a0'], ['403010', '806020', 'e0c060'], ['302410', '604818', 'a08040']])
T('subway',
  ['000000', '06080a', '0e1216', '161c22', '20282e', '30383c', '4a5458', '0a0e10', '141a1e', '1c2428', '28323a', '3a2020', '080a0c', '2a3a40', '3a5058', '506870'],
  ['000000', '060708', '20282a', '34403e', '506058', '2a2c30', '40444a', '5c6068', '1a1a1a', '2c2c2a', '8a6a20', '182020', '3a2a20', '202830', '60a0a0', 'd0fff0'],
  ['020304', '04060a', '060a10', '0a0e14', '0c1218', '060a0e'], [['202830', '60a0a0', 'd0fff0'], ['101418', '304848', '608080'], ['202830', '60a0a0', 'd0fff0'], ['202830', '70b0b0', 'e0fff8']], dark=True)
T('city',
  ['000000', '120a08', '1e1210', '2a1a16', '38241e', 'd06020', 'ffb040', '1a1410', '2a201a', '3a2c22', '4a3a2c', '801808', '0e0a08', '604030', '906040', 'c08850'],
  ['000000', '0c0a08', '3a3430', '544c44', '726860', '2e2622', '463a32', '62524a', '262220', '3c3632', 'a04018', '1c1816', '502018', '602008', 'c05010', 'ffb040'],
  ['200404', '501008', '8a2808', 'c04810', 'd86a20', '702010'], [['602008', 'c05010', 'ffb040'], ['702810', 'e06818', 'ffd060'], ['501808', 'a04010', 'f09030'], ['702810', 'd86020', 'ffc050']])
T('airbase',
  ['000000', '303846', '485466', '647488', '8a9ab0', 'c8d4e0', 'f0f8ff', '2a303a', '3c4450', '505a68', '6a7686', '202630', '182028', '7a8a9a', 'a0b0c0', 'd0dce8'],
  ['000000', '14181e', '4a5462', '687686', '90a0b2', '3a4048', '545c66', '788290', 'c8d4e0', 'eef4fa', 'b04020', '283038', '5a4a3a', '402018', 'c03018', 'ff6040'],
  ['283448', '3a4a62', '50647e', '6a7e98', '8496ae', '465a74'], [['402018', 'c03018', 'ff6040'], ['200c08', '601810', '902818'], ['402018', 'c03018', 'ff6040'], ['200c08', '601810', '902818']])
T('hive',
  ['000000', '0c0610', '180c1e', '24122c', '34183c', '4a2250', '6a3070', '100814', '1e1026', '2c1636', '3c1e48', '602040', '080408', '308070', '40c0a0', '80ffe0'],
  ['000000', '0a050c', '2a1430', '42204a', '5e3068', '301a1c', '4c2a2c', '6e3e3e', '1e1018', '30182a', 'a0a040', '200c24', '501830', '206050', '40c0a0', 'a0ffe0'],
  ['08020a', '10041a', '1a0828', '220c34', '2a103e', '140620'], [['206050', '40c0a0', 'a0ffe0'], ['308060', '60e0b0', 'c0fff0'], ['184840', '309080', '70d0b0'], ['104038', '207060', '50b090']], dark=True)
T('alien',
  ['000000', '040c0c', '0a1818', '102424', '163232', '1a5050', '30a0a0', '0c1416', '142024', '1c2c32', '263a42', '502080', '06080a', '6030a0', '9050e0', 'd0a0ff'],
  ['000000', '060a0a', '1a2e2e', '2a4646', '3e6464', '2a1a3a', '402a58', '5c3e7c', '141c1e', '20302e', 'c0a040', '101818', '602030', '203080', '4080ff', 'b0e0ff'],
  ['04060c', '081020', '0c1a34', '102448', '142e5a', '0a1428'], [['203080', '4080ff', 'b0e0ff'], ['302090', '7060ff', 'e0c0ff'], ['104060', '30a0e0', 'a0f0ff'], ['203080', '5070ff', 'c0d0ff']])

def theme_bg2(name, rnd):
    """512x224 far layer. Rows 0-63 sky (transparent, HDMA gradient shows), 64-127 far, 128-183 near."""
    c = Canvas(512, 224)
    if name in ('checkpoint', 'city'):
        # far skyline (tile aligned)
        x = 0
        while x < 512:
            w = rnd.choice([16, 24, 32, 40]); h = rnd.choice([40, 56, 72, 88, 104])
            top = 160 - h
            top -= top % 8
            c.rect(x, top, x + w - 1, 183, 2 if name == 'checkpoint' else 3)
            for wy in range(top + 8, 176, 8):
                for wx in range(x + 2, x + w - 3, 6):
                    if rnd.random() < (0.30 if name == 'checkpoint' else 0.18):
                        c.rect(wx, wy, wx + 1, wy + 2, 5 if rnd.random() < 0.7 else 6)
            if name == 'city' and rnd.random() < 0.5:  # broken tops
                c.poly([(x, top), (x + w // 2, top - 8), (x + w - 1, top + 6)], 0)
            x += w
        # near layer: fence posts / rubble mounds
        for x in range(0, 512, 32):
            if name == 'checkpoint':
                c.rect(x + 2, 136, x + 3, 183, 8); c.rect(x, 136, x + 5, 137, 9)
                for yy in range(140, 184, 4): c.line(x + 4, yy, x + 32, yy + 4, 7)
            else:
                c.ellipse(x + 16, 186, 22, 18, 8); c.ellipse(x + 10, 182, 8, 6, 9)
        if name == 'checkpoint':
            for x in (60, 300):   # watchtowers
                c.rect(x, 96, x + 23, 103, 9); c.rect(x + 2, 104, x + 3, 183, 8); c.rect(x + 20, 104, x + 21, 183, 8)
                c.line(x + 2, 110, x + 21, 140, 8); c.line(x + 21, 110, x + 2, 140, 8); c.rect(x + 4, 88, x + 19, 95, 10); c.px(x + 12, 90, 15)
        else:
            for x in (40, 200, 380):  # smoke columns
                for k in range(6): c.ellipse(x + k * 3, 100 - k * 10, 10 + k, 6, 12 if k % 2 else 7)
    elif name == 'subway':
        for x in range(0, 512, 64):  # tunnel arches into darkness
            c.rect(x, 40, x + 63, 183, 2)
            c.ellipse(x + 32, 120, 26, 60, 1); c.ellipse(x + 32, 124, 20, 52, 0)
            c.rect(x + 6, 40, x + 9, 183, 4); c.rect(x + 54, 40, x + 57, 183, 4)
            for yy in range(48, 180, 8): c.rect(x + 10, yy, x + 53, yy, 3) if yy % 16 == 0 else None
            c.rect(x + 26, 50, x + 37, 52, 14)
    elif name == 'airbase':
        # mountains
        pts = [(0, 140)]
        for x in range(0, 520, 32): pts.append((x, rnd.choice([72, 88, 104, 96, 80])))
        pts += [(512, 183), (0, 183)]
        c.poly(pts, 3)
        for (x, y) in pts[1:-2]: c.poly([(x - 10, y + 12), (x, y), (x + 10, y + 12)], 5)
        pts2 = [(0, 150)] + [(x, rnd.choice([128, 136, 120, 144])) for x in range(0, 520, 24)] + [(512, 183), (0, 183)]
        c.poly(pts2, 10)
        for x in range(0, 512, 128):
            c.rect(x + 20, 136, x + 99, 183, 8); c.poly([(x + 16, 136), (x + 60, 112), (x + 104, 136)], 9)
            c.rect(x + 36, 152, x + 83, 183, 11); c.rect(x + 20, 136, x + 99, 137, 14)
    elif name == 'hive':
        for x in range(0, 512, 32):
            h = rnd.choice([60, 80, 100]); c.ellipse(x + 16, 183, 18, h, 3); c.ellipse(x + 16, 183, 12, h - 16, 2)
            c.ellipse(x + 16, 40, 14, rnd.choice([30, 40, 50]), 4)
            for k in range(3): c.ellipse(x + 8 + k * 8, 120 + k * 12, 3, 4, 14 if k == 1 else 13)
    else:  # alien
        for x in range(0, 512, 64):
            c.poly([(x + 8, 183), (x + 20, 60), (x + 32, 40), (x + 44, 60), (x + 56, 183)], 3)
            c.poly([(x + 16, 183), (x + 26, 70), (x + 38, 70), (x + 48, 183)], 2)
            c.rect(x + 30, 50, x + 33, 183, 6); c.px(x + 31, 46, 15); c.px(x + 32, 46, 15)
            c.poly([(x + 24, 100), (x + 40, 100), (x + 32, 92)], 14)
    return c

SEG_W = 64
def seg_checkpoint(c, x, kind, rnd, theme):
    floor(c, x, 'concrete')
    if kind == 'barrier':
        for bx in (x + 8, x + 40):
            c.poly([(bx, 184), (bx + 4, 160), (bx + 12, 160), (bx + 16, 184)], 3); c.rect(bx + 4, 160, bx + 12, 161, 4)
            c.rect(bx + 2, 170, bx + 14, 172, 10)
    elif kind == 'fence':
        c.rect(x, 120, x + 1, 183, 7); c.rect(x + 32, 120, x + 33, 183, 7)
        for yy in range(124, 184, 6):
            for xx in range(x, x + 64, 6): c.px(xx + (yy // 6) % 2 * 3, yy, 6)
        c.rect(x, 118, x + 63, 119, 7)
        for xx in range(x, x + 64, 4): c.px(xx, 116, 3); c.px(xx + 1, 117, 3)
    elif kind == 'sandbags':
        for row in range(3):
            for k in range(5 - row):
                bx = x + 6 + row * 5 + k * 10; by = 176 - row * 7
                c.ellipse(bx + 5, by + 4, 5.5, 4, 6); c.rect(bx + 1, by + 6, bx + 9, by + 7, 5)
    elif kind == 'booth':
        c.rect(x + 8, 128, x + 55, 183, 3); c.rect(x + 6, 124, x + 57, 129, 4); c.rect(x + 14, 136, x + 49, 155, 1)
        c.rect(x + 16, 138, x + 47, 153, 11); c.rect(x + 20, 162, x + 34, 183, 2)
        c.rect(x + 24, 116, x + 39, 123, 10); c.rect(x + 26, 118, x + 37, 121, 1)
        c.rect(x + 50, 118, x + 53, 123, 13); c.rect(x + 51, 119, x + 52, 122, 15)   # light
    elif kind == 'gate':
        c.rect(x + 4, 120, x + 11, 183, 4); c.rect(x + 5, 121, x + 10, 183, 3)
        for k in range(7): c.rect(x + 12 + k * 7, 140, x + 18 + k * 7, 145, 10 if k % 2 else 1)
        c.rect(x + 5, 112, x + 10, 119, 13); c.rect(x + 6, 113, x + 9, 118, 14)
    elif kind == 'truck':
        c.rect(x + 2, 136, x + 47, 175, 5); c.rect(x + 4, 138, x + 45, 160, 6); c.rect(x + 48, 148, x + 61, 175, 6)
        c.rect(x + 50, 150, x + 58, 160, 11); c.ellipse(x + 14, 178, 7, 7, 1); c.ellipse(x + 50, 178, 7, 7, 1)
        c.ellipse(x + 14, 178, 3, 3, 3); c.ellipse(x + 50, 178, 3, 3, 3); c.rect(x + 8, 144, x + 40, 146, 7)
    elif kind == 'lightpole':
        c.rect(x + 30, 96, x + 32, 183, 3); c.rect(x + 24, 92, x + 39, 97, 4); c.rect(x + 26, 98, x + 37, 101, 14)
        c.rect(x + 28, 99, x + 35, 100, 15)
    elif kind == 'sign':
        c.rect(x + 10, 140, x + 11, 183, 3); c.rect(x + 50, 140, x + 51, 183, 3)
        c.rect(x + 6, 124, x + 57, 143, 10); c.rect(x + 8, 126, x + 55, 141, 1)
        for i, ch in enumerate('STOP'): draw_text(c, x + 16 + i * 8, 130, ch, 10)
    else:
        pass

def floor(c, x, kind):
    if kind == 'concrete':
        c.rect(x, 184, x + 63, 223, 8); c.rect(x, 184, x + 63, 185, 4); c.rect(x, 186, x + 63, 187, 3)
        for xx in range(x, x + 64, 32): c.rect(xx, 188, xx, 223, 11)
        for yy in (196, 208): c.rect(x, yy, x + 63, yy, 11)
        for xx in range(x + 8, x + 64, 16): c.px(xx, 200, 9); c.px(xx + 4, 214, 9)
    elif kind == 'tiles':
        c.rect(x, 184, x + 63, 223, 8); c.rect(x, 184, x + 63, 186, 6)
        for xx in range(x, x + 64, 16):
            c.rect(xx, 200, xx + 15, 203, 9); c.rect(xx + 6, 204, xx + 9, 223, 9)    # rail sleepers
        c.rect(x, 206, x + 63, 207, 7); c.rect(x, 216, x + 63, 217, 7)
        c.rect(x, 190, x + 63, 191, 10)
    elif kind == 'rubble':
        c.rect(x, 184, x + 63, 223, 8); c.rect(x, 184, x + 63, 185, 3)
        for xx in range(x, x + 64, 16):
            c.rect(xx + 2, 192, xx + 7, 195, 9); c.rect(xx + 9, 206, xx + 13, 208, 2); c.px(xx + 5, 214, 3)
    elif kind == 'snow':
        c.rect(x, 184, x + 63, 223, 8); c.rect(x, 184, x + 63, 187, 9)
        for xx in range(x, x + 64, 16):
            c.rect(xx + 4, 196, xx + 9, 197, 4); c.rect(xx + 10, 210, xx + 14, 211, 4); c.px(xx + 2, 204, 9)
    elif kind == 'organic':
        c.rect(x, 184, x + 63, 223, 8); c.rect(x, 184, x + 63, 186, 4)
        for xx in range(x, x + 64, 16):
            c.ellipse(xx + 8, 198, 6, 3, 9); c.ellipse(xx + 4, 212, 4, 2, 9); c.px(xx + 8, 197, 14)
    elif kind == 'alien':
        c.rect(x, 184, x + 63, 223, 8); c.rect(x, 184, x + 63, 185, 4)
        for xx in range(x, x + 64, 32):
            c.rect(xx, 192, xx + 31, 193, 9); c.rect(xx + 4, 194, xx + 27, 195, 14); c.rect(xx + 15, 196, xx + 16, 223, 9)

def draw_text(c, x, y, ch, col):
    g = FONT5x7.get(ch)
    if not g: return
    for yy, row in enumerate(g):
        for xx, b in enumerate(row):
            if b == '1': c.px(x + xx, y + yy, col)

def seg_subway(c, x, kind, rnd, theme):
    floor(c, x, 'tiles')
    c.rect(x, 104, x + 63, 183, 3)
    for yy in range(104, 184, 8):
        for xx in range(x, x + 64, 16): c.rect(xx, yy, xx + 15, yy, 2); c.rect(xx + (8 if (yy // 8) % 2 else 0), yy, xx + (8 if (yy // 8) % 2 else 0), yy + 7, 2)
    c.rect(x, 104, x + 63, 107, 6); c.rect(x, 176, x + 63, 183, 5)
    if kind == 'pillar':
        c.rect(x + 24, 96, x + 39, 183, 5); c.rect(x + 26, 96, x + 37, 183, 6); c.rect(x + 22, 96, x + 41, 103, 7)
    elif kind == 'ad':
        c.rect(x + 8, 120, x + 55, 159, 1); c.rect(x + 10, 122, x + 53, 157, 11)
        c.rect(x + 14, 126, x + 49, 136, 12); c.rect(x + 14, 140, x + 30, 152, 10)
        for i, ch in enumerate('EXIT'): draw_text(c, x + 33 + i * 6 - 6, 144, ch, 15)
    elif kind == 'train':
        c.rect(x, 116, x + 63, 183, 13); c.rect(x, 118, x + 63, 120, 14); c.rect(x + 6, 128, x + 25, 150, 1); c.rect(x + 38, 128, x + 57, 150, 1)
        c.rect(x + 8, 130, x + 23, 148, 11); c.rect(x + 40, 130, x + 55, 148, 11); c.rect(x, 168, x + 63, 170, 7)
    elif kind == 'light':
        c.rect(x + 16, 96, x + 47, 99, 6); c.rect(x + 18, 100, x + 45, 101, 14); c.rect(x + 20, 100, x + 43, 100, 15)
    elif kind == 'bench':
        c.rect(x + 12, 166, x + 51, 169, 10); c.rect(x + 14, 170, x + 15, 183, 7); c.rect(x + 48, 170, x + 49, 183, 7)
        c.rect(x + 12, 152, x + 51, 155, 10)
    elif kind == 'gate':
        c.rect(x + 8, 112, x + 55, 183, 1)
        for xx in range(x + 10, x + 54, 4): c.rect(xx, 114, xx + 1, 183, 6)
        c.rect(x + 8, 112, x + 55, 115, 7)

def seg_city(c, x, kind, rnd, theme):
    floor(c, x, 'rubble')
    if kind == 'shop':
        c.rect(x, 96, x + 63, 183, 3); c.rect(x + 2, 98, x + 61, 183, 2); c.rect(x + 6, 128, x + 57, 175, 1)
        c.poly([(x + 6, 128), (x + 30, 128), (x + 20, 150), (x + 12, 140)], 11); c.rect(x + 4, 112, x + 59, 123, 6)
        c.rect(x + 6, 114, x + 57, 121, 12); c.poly([(x + 40, 96), (x + 63, 96), (x + 63, 110)], 0)
    elif kind == 'car':
        c.poly([(x + 4, 178), (x + 8, 162), (x + 20, 154), (x + 44, 154), (x + 56, 164), (x + 60, 178)], 5)
        c.rect(x + 20, 156, x + 42, 164, 1); c.ellipse(x + 16, 180, 6, 5, 1); c.ellipse(x + 48, 180, 6, 5, 1)
        for k in range(3): c.ellipse(x + 30 + k * 4, 148 - k * 6, 4, 3, 13 if k == 0 else 14)
        c.px(x + 32, 152, 15)
    elif kind == 'lamp':
        c.rect(x + 30, 104, x + 31, 183, 3); c.line(x + 31, 104, x + 42, 100, 3); c.rect(x + 40, 100, x + 45, 102, 4)
        c.rect(x + 41, 103, x + 44, 104, 14)
    elif kind == 'wall':
        c.rect(x, 136, x + 63, 183, 6)
        for yy in range(136, 184, 8):
            for xx in range(x + (4 if (yy // 8) % 2 else 0), x + 64, 16): c.rect(xx, yy, xx, yy + 7, 5)
            c.rect(x, yy, x + 63, yy, 5)
        c.poly([(x + 20, 136), (x + 36, 136), (x + 30, 150)], 0); c.rect(x, 136, x + 63, 137, 7)
    elif kind == 'fire':
        c.ellipse(x + 32, 180, 14, 6, 9)
        for k in range(4): c.poly([(x + 22 + k * 6, 180), (x + 25 + k * 6, 160 - (k % 2) * 8), (x + 28 + k * 6, 180)], 13 + (k % 3))
    elif kind == 'debris':
        for k in range(4): c.rect(x + 4 + k * 14, 172 - k % 2 * 6, x + 14 + k * 14, 183, 7 if k % 2 else 9)
        c.line(x + 6, 150, x + 50, 176, 3, 2)

def seg_airbase(c, x, kind, rnd, theme):
    floor(c, x, 'snow')
    if kind == 'hangar':
        c.rect(x, 104, x + 63, 183, 6); c.rect(x, 104, x + 63, 107, 7)
        for xx in range(x, x + 64, 8): c.rect(xx, 108, xx, 183, 5)
        c.rect(x + 8, 136, x + 55, 183, 11); c.rect(x, 100, x + 63, 103, 9)
    elif kind == 'wreck':
        c.poly([(x + 2, 180), (x + 30, 150), (x + 62, 160), (x + 50, 182)], 5); c.poly([(x + 30, 150), (x + 40, 120), (x + 46, 155)], 6)
        c.rect(x + 20, 160, x + 26, 166, 1); c.rect(x + 34, 162, x + 40, 168, 1); c.poly([(x + 40, 120), (x + 50, 128), (x + 44, 140)], 10)
        c.ellipse(x + 10, 182, 10, 4, 9)
    elif kind == 'barrels':
        for k in range(3):
            bx = x + 8 + k * 16; c.rect(bx, 164, bx + 11, 183, 10); c.rect(bx, 168, bx + 11, 169, 13); c.rect(bx, 176, bx + 11, 177, 13)
            c.rect(bx, 162, bx + 11, 163, 9)
    elif kind == 'tower':
        c.rect(x + 26, 88, x + 37, 183, 6); c.rect(x + 20, 80, x + 43, 91, 7); c.rect(x + 22, 82, x + 41, 88, 1)
        c.rect(x + 30, 72, x + 33, 79, 13); c.rect(x + 31, 73, x + 32, 78, 15)
    elif kind == 'drift':
        c.ellipse(x + 32, 186, 30, 10, 9); c.ellipse(x + 20, 184, 12, 6, 8)
    elif kind == 'fence':
        for xx in range(x, x + 64, 16): c.rect(xx + 2, 144, xx + 3, 183, 5)
        for yy in (150, 162, 174): c.rect(x, yy, x + 63, yy, 7)

def seg_hive(c, x, kind, rnd, theme):
    floor(c, x, 'organic')
    c.ellipse(x + 32, 60, 40, 40, 2)
    if kind == 'eggs':
        for k in range(3):
            ex = x + 10 + k * 20; c.ellipse(ex, 172, 7, 11, 6); c.ellipse(ex - 1, 170, 4, 7, 7); c.px(ex, 168, 14)
    elif kind == 'vein':
        c.rect(x, 96, x + 63, 183, 3)
        for k in range(4):
            c.line(x + k * 16, 96, x + k * 16 + 10, 183, 5, 2); c.line(x + k * 16 + 4, 120, x + k * 16 + 14, 150, 13)
        c.ellipse(x + 32, 140, 6, 6, 14); c.ellipse(x + 32, 140, 3, 3, 15)
    elif kind == 'pillar':
        c.ellipse(x + 32, 140, 12, 50, 3); c.ellipse(x + 30, 140, 7, 44, 4); c.ellipse(x + 34, 120, 3, 3, 13)
    elif kind == 'pod':
        c.ellipse(x + 32, 150, 20, 18, 5); c.ellipse(x + 32, 148, 14, 12, 6); c.ellipse(x + 32, 150, 6, 6, 14); c.px(x + 32, 150, 15)
    elif kind == 'roots':
        for k in range(5): c.line(x + k * 13, 96, x + k * 13 + 6, 184, 4, 3)
    elif kind == 'body':
        c.ellipse(x + 30, 178, 14, 5, 12); c.ellipse(x + 20, 176, 4, 3, 7); c.line(x + 36, 176, x + 46, 170, 7, 2)

def seg_alien(c, x, kind, rnd, theme):
    floor(c, x, 'alien')
    if kind == 'conduit':
        c.rect(x, 104, x + 63, 183, 3); c.rect(x + 4, 108, x + 59, 179, 2)
        c.rect(x + 28, 104, x + 35, 183, 6); c.rect(x + 30, 104, x + 33, 183, 14); c.rect(x + 31, 104, x + 32, 183, 15)
    elif kind == 'arch':
        c.poly([(x, 183), (x + 8, 96), (x + 32, 80), (x + 56, 96), (x + 63, 183), (x + 52, 183), (x + 48, 104), (x + 32, 94), (x + 16, 104), (x + 12, 183)], 4)
        c.px(x + 32, 86, 15); c.px(x + 31, 86, 14); c.px(x + 33, 86, 14)
    elif kind == 'console':
        c.poly([(x + 12, 183), (x + 16, 150), (x + 48, 150), (x + 52, 183)], 5); c.rect(x + 18, 152, x + 46, 160, 14)
        c.rect(x + 20, 154, x + 44, 158, 15); c.rect(x + 22, 165, x + 42, 167, 6)
    elif kind == 'spire':
        c.poly([(x + 20, 183), (x + 32, 100), (x + 44, 183)], 7); c.poly([(x + 26, 183), (x + 32, 120), (x + 38, 183)], 6); c.px(x + 32, 130, 15)
    elif kind == 'pod':
        c.ellipse(x + 32, 160, 14, 22, 5); c.ellipse(x + 32, 160, 10, 18, 13); c.ellipse(x + 32, 156, 5, 8, 14)
    elif kind == 'wall':
        c.rect(x, 120, x + 63, 183, 2)
        for k in range(4): c.poly([(x + k * 16, 183), (x + k * 16 + 8, 120), (x + k * 16 + 16, 183)], 3)

SEGS = {
    'checkpoint': (seg_checkpoint, ['barrier', 'fence', 'sandbags', 'booth', 'gate', 'truck', 'lightpole', 'sign', 'empty']),
    'subway': (seg_subway, ['pillar', 'ad', 'train', 'light', 'bench', 'gate', 'empty']),
    'city': (seg_city, ['shop', 'car', 'lamp', 'wall', 'fire', 'debris', 'empty']),
    'airbase': (seg_airbase, ['hangar', 'wreck', 'barrels', 'tower', 'drift', 'fence', 'empty']),
    'hive': (seg_hive, ['eggs', 'vein', 'pillar', 'pod', 'roots', 'body', 'empty']),
    'alien': (seg_alien, ['conduit', 'arch', 'console', 'spire', 'pod', 'wall', 'empty']),
}
LEVEL_SEGS = 34          # 34*64 = 2176 px
LEVEL_COLS = LEVEL_SEGS * 8

def light_palette_tiles(arr):
    """returns per-tile flag: tile contains light colours (13-15) -> palette 4"""
    h, w = arr.shape
    f = np.zeros((h // 8, w // 8), bool)
    for ty in range(h // 8):
        for tx in range(w // 8):
            t = arr[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            f[ty, tx] = (t >= 13).any()
    return f

def tilemap_words(mp, pal_flags, pal_lo, pal_hi, prio=False):
    out = []
    for ty, row in enumerate(mp):
        r = []
        for tx, (t, hf, vf) in enumerate(row):
            pal = pal_hi if pal_flags is not None and pal_flags[ty, tx] else pal_lo
            w = (t & 0x3FF) | (pal << 10) | (hf << 14) | (vf << 15) | ((1 << 13) if prio else 0)
            r.append(w)
        out.append(r)
    return out

side_themes = ['checkpoint', 'subway', 'city', 'airbase', 'hive', 'alien']
SECTION_SEGS = [0, 7, 14, 21, 28]   # wave lock positions (segment index); boss arena = last 4 segs (30..33)
for ti, name in enumerate(side_themes):
    th = THEMES[name]; rnd = random.Random(1000 + ti)
    bg2 = theme_bg2(name, rnd)
    level = Canvas(LEVEL_SEGS * SEG_W, 224)
    fn, kinds = SEGS[name]
    seq = []
    for s in range(LEVEL_SEGS):
        k = rnd.choice(kinds)
        if s >= LEVEL_SEGS - 4: k = 'empty' if s % 2 else kinds[0]   # boss arena: open
        seq.append(k)
        fn(level, s * SEG_W, k, rnd, th)
    # shared tile set: BG2 first then BG1
    tiles = [bytes(32)]; index = {np.zeros((8, 8), np.int32).tobytes(): (0, 0, 0)}
    tiles, index, mp2 = dedupe_tiles(bg2.a[:224], 4, tiles, index)
    n2 = len(tiles)
    tiles, index, mp1 = dedupe_tiles(level.a, 4, tiles, index)
    lf = light_palette_tiles(level.a)
    lf2 = light_palette_tiles(bg2.a)
    w2 = tilemap_words(mp2, None, 2, 2)
    w1 = tilemap_words(mp1, lf, 3, 4)
    # BG2 map 64x32 (two 32x32 screens), rows 28-31 empty
    bg2map = bytearray()
    for scr in range(2):
        for ty in range(32):
            for tx in range(32):
                v = w2[ty][scr * 32 + tx] if ty < 28 else 0
                bg2map += bytes([v & 0xFF, v >> 8])
    # BG1 level: column-major, 28 words per column (rows 0-27), padded to 32 words (64 bytes) for simple addressing
    colmap = bytearray()
    for tx in range(LEVEL_COLS):
        for ty in range(32):
            v = w1[ty][tx] if ty < 28 else 0
            colmap += bytes([v & 0xFF, v >> 8])
    print('%-10s tiles=%d (bg2 %d) bg1 cols=%d' % (name, len(tiles), n2, LEVEL_COLS))
    assert len(tiles) <= 896, 'too many tiles for theme ' + name
    write('bg_%s_chr.bin' % name, b''.join(tiles))
    write('bg_%s_bg2.bin' % name, bytes(bg2map))
    write('bg_%s_lvl.bin' % name, bytes(colmap))
    pal = bytearray(32 * 3)
    pal[0:32] = pal_bytes(th['bg2']); pal[32:64] = pal_bytes(th['bg1'])
    p4 = list(th['bg1']); p4[13:16] = th['lights'][0]; pal[64:96] = pal_bytes(p4)
    write('bg_%s_pal.bin' % name, bytes(pal))
    # light cycle frames (3 colours x 4 frames), sky gradient (6 key colours)
    write('bg_%s_lights.bin' % name, b''.join(pal_bytes(r, 3) for r in th['lights']))
    sky = th['sky']
    grad = bytearray()
    for y in range(224):   # per-line backdrop colour (HDMA): interpolate key colours over 0..183
        f = min(1.0, y / 183.0) * (len(sky) - 2)
        i = int(f); fr = f - i
        a, b = sky[i], sky[min(i + 1, len(sky) - 1)]
        col = tuple(int(a[k] + (b[k] - a[k]) * fr) for k in range(3))
        v = rgb15(col); grad += bytes([v & 0xFF, v >> 8])
    write('bg_%s_sky.bin' % name, bytes(grad))
    inc.append('THEME_%s = %d' % (name.upper(), ti))
    # preview
    pv = Image.new('RGB', (768, 224))
    skyimg = np.array([[tuple(int(sky[min(int(min(1, y / 183) * (len(sky) - 2)), len(sky) - 1)][k]) for k in range(3))] * 768 for y in range(224)], np.uint8)
    base = Image.fromarray(skyimg)
    b2 = bg2.to_image(th['bg2']).crop((0, 0, 512, 224)); m2 = Image.fromarray(((bg2.a[:224] > 0) * 255).astype(np.uint8))
    base.paste(b2, (0, 0), m2); base.paste(b2.crop((0, 0, 256, 224)), (512, 0), m2.crop((0, 0, 256, 224)))
    b1 = level.to_image(th['bg1']).crop((0, 0, 768, 224)); m1 = Image.fromarray(((level.a[:, :768] > 0) * 255).astype(np.uint8))
    base.paste(b1, (0, 0), m1)
    base.resize((768 * 2, 448), Image.NEAREST).save(os.path.join(PREV, 'theme_%s.png' % name))
inc.append('LEVEL_COLS = %d\nSEG_W = %d' % (LEVEL_COLS, SEG_W))

# =================================================================== TOP-DOWN rooms / arenas (256x224 single screen)
# collision rects in pixels (x0,y0,x1,y1), exported for the game
TD_ROOMS = {}
def td_room(name, palkey, floor_kind, rects, deco):
    c = Canvas(256, 224)
    th = THEMES[palkey]
    # floor
    for ty in range(28):
        for tx in range(32):
            x, y = tx * 8, ty * 8
            if floor_kind == 'grid':
                c.rect(x, y, x + 7, y + 7, 8); c.rect(x, y, x + 7, y, 9); c.rect(x, y, x, y + 7, 9)
                if (tx * 7 + ty * 3) % 11 == 0: c.px(x + 4, y + 4, 12)
            elif floor_kind == 'plates':
                c.rect(x, y, x + 7, y + 7, 9 if (tx + ty) % 2 else 8); c.px(x + 1, y + 1, 4)
            elif floor_kind == 'concrete':
                c.rect(x, y, x + 7, y + 7, 8)
                if tx % 4 == 0: c.rect(x, y, x, y + 7, 11)
                if ty % 4 == 0: c.rect(x, y, x + 7, y, 11)
            elif floor_kind == 'organic':
                c.rect(x, y, x + 7, y + 7, 8)
                if (tx * 5 + ty * 7) % 9 == 0: c.ellipse(x + 4, y + 4, 3, 2, 9)
    # outer walls (top HUD rows 0-2 reserved: playfield y 24..215)
    c.rect(0, 16, 255, 23, 3); c.rect(0, 16, 255, 17, 4); c.rect(0, 216, 255, 223, 3); c.rect(0, 216, 255, 217, 2)
    c.rect(0, 16, 7, 223, 3); c.rect(248, 16, 255, 223, 3); c.rect(6, 16, 7, 223, 2); c.rect(248, 16, 249, 223, 4)
    c.rect(0, 0, 255, 15, 1)
    for (x0, y0, x1, y1) in rects:
        c.rect(x0, y0, x1, y1, 5); c.rect(x0, y0, x1, y0 + 1, 7); c.rect(x0, y1 - 1, x1, y1, 1)
        c.rect(x0 + 2, y0 + 3, x1 - 2, y1 - 3, 6)
        c.rect(x1 - 1, y0, x1, y1, 2)
    for d in deco: d(c)
    TD_ROOMS[name] = (c, palkey, rects)

def lights_at(pts):
    def f(c):
        for x, y in pts: c.rect(x, y, x + 3, y + 3, 14); c.rect(x + 1, y + 1, x + 2, y + 2, 15)
    return f
def door_top(c): c.rect(112, 16, 143, 23, 10); c.rect(116, 18, 139, 21, 1)
def hazard(c):
    for x in range(8, 248, 8): c.rect(x, 208, x + 3, 211, 10)
td_room('lab1', 'subway', 'grid', [(40, 48, 103, 79), (152, 48, 215, 79), (56, 136, 111, 167), (152, 136, 207, 167)], [door_top, lights_at([(24, 32), (224, 32), (24, 196), (224, 196)])])
td_room('lab2', 'subway', 'grid', [(32, 40, 63, 103), (192, 40, 223, 103), (96, 120, 159, 143), (32, 160, 79, 191), (176, 160, 223, 191)], [door_top, lights_at([(120, 96), (24, 120), (224, 120)])])
td_room('lab3', 'subway', 'grid', [(64, 64, 95, 95), (160, 64, 191, 95), (64, 144, 95, 175), (160, 144, 191, 175)], [door_top, lights_at([(124, 120)])])
td_room('facility1', 'alien', 'plates', [(24, 40, 87, 63), (168, 40, 231, 63), (104, 104, 151, 135), (24, 168, 87, 191), (168, 168, 231, 191)], [door_top, hazard, lights_at([(124, 32)])])
td_room('facility2', 'alien', 'plates', [(48, 56, 79, 151), (176, 56, 207, 151), (104, 40, 151, 63), (104, 160, 151, 183)], [door_top, hazard, lights_at([(24, 120), (224, 120)])])
td_room('facility3', 'alien', 'plates', [(40, 96, 71, 127), (184, 96, 215, 127), (112, 48, 143, 71)], [door_top, hazard])
td_room('bossroom_lab', 'subway', 'grid', [(24, 40, 47, 63), (208, 40, 231, 63), (24, 176, 47, 199), (208, 176, 231, 199)], [lights_at([(124, 32), (124, 200)])])
td_room('bossroom_fac', 'alien', 'plates', [(24, 40, 47, 63), (208, 40, 231, 63), (24, 176, 47, 199), (208, 176, 231, 199)], [hazard, lights_at([(24, 120), (224, 120)])])
# Reloaded arenas (from mockup: 4 cover blocks + centre)
td_room('arena_warehouse', 'checkpoint', 'concrete', [(56, 56, 103, 79), (152, 56, 199, 79), (56, 160, 103, 183), (152, 160, 199, 183), (112, 104, 143, 135)], [lights_at([(24, 32), (224, 32), (24, 196), (224, 196)])])
td_room('arena_urban', 'city', 'concrete', [(40, 40, 71, 87), (184, 40, 215, 87), (40, 152, 71, 199), (184, 152, 215, 199), (96, 112, 159, 127)], [lights_at([(124, 32), (124, 200)])])
td_room('arena_underground', 'subway', 'grid', [(72, 40, 87, 103), (168, 40, 183, 103), (72, 136, 87, 199), (168, 136, 183, 199), (112, 112, 143, 127)], [lights_at([(24, 120), (224, 120)])])
td_room('arena_alien', 'alien', 'plates', [(48, 48, 79, 79), (176, 48, 207, 79), (48, 160, 79, 191), (176, 160, 207, 191), (104, 96, 151, 143)], [lights_at([(124, 32), (124, 200), (24, 120), (224, 120)])])
TD_ORDER = ['lab1', 'lab2', 'lab3', 'bossroom_lab', 'facility1', 'facility2', 'facility3', 'bossroom_fac',
            'arena_warehouse', 'arena_urban', 'arena_underground', 'arena_alien']
td_rect_asm = ['td_rects:']
for i, name in enumerate(TD_ORDER):
    c, palkey, rects = TD_ROOMS[name]
    tiles = [bytes(32)]; index = {np.zeros((8, 8), np.int32).tobytes(): (0, 0, 0)}
    tiles, index, mp = dedupe_tiles(c.a, 4, tiles, index)
    lf = light_palette_tiles(c.a)
    w = tilemap_words(mp, lf, 3, 4)
    mapb = bytearray()
    for ty in range(32):
        for tx in range(32):
            v = w[ty][tx] if ty < 28 else 0
            mapb += bytes([v & 0xFF, v >> 8])
    write('td_%s_chr.bin' % name, b''.join(tiles)); write('td_%s_map.bin' % name, bytes(mapb))
    th = THEMES[palkey]; pal = bytearray(64); pal[0:32] = pal_bytes(th['bg1']); p4 = list(th['bg1']); p4[13:16] = th['lights'][0]; pal[32:64] = pal_bytes(p4)
    write('td_%s_pal.bin' % name, bytes(pal))
    inc.append('TD_%s = %d' % (name.upper(), i))
    td_rect_asm.append('td_rect_%d:' % i)
    td_rect_asm.append('  .db %d' % len(rects))
    for r in rects: td_rect_asm.append('  .db %d,%d,%d,%d' % r)
    print('td %-18s tiles=%d' % (name, len(tiles)))
    c.to_image(th['bg1'], 2).save(os.path.join(PREV, 'td_%s.png' % name))
inc.append('TD_ROOM_COUNT = %d' % len(TD_ORDER))
open(os.path.join(B, 'td_rects.s'), 'w').write('\n'.join(td_rect_asm) + '\n')

# =================================================================== MODE 7 maps (1024x1024 px, 128x128 tiles, 8bpp)
# colour indices restricted to 32..127 (avoid BG3 palettes 0-31 and sprite palettes 128-255)
def m7_build(name, painter, colors):
    """painter(set_tile(tx,ty,tilename)) ; tile vocab drawn as 8x8 arrays"""
    vocab = {}; order = []
    def tile(nm, arr):
        if nm not in vocab: vocab[nm] = len(order); order.append(np.array(arr, np.int32))
        return vocab[nm]
    grid = np.zeros((128, 128), np.int32)
    painter(grid, tile)
    assert len(order) <= 256, len(order)
    vram = bytearray(32768)
    for i in range(128 * 128):
        vram[i * 2] = int(grid[i // 128, i % 128])
    for t, arr in enumerate(order):
        flat = arr.flatten()
        for p in range(64):
            vram[(t * 64 + p) * 2 + 1] = int(flat[p])
    write('m7_%s.bin' % name, bytes(vram))
    pal = bytearray(512)
    for idx, col in colors.items():
        v = rgb15(col); pal[idx * 2] = v & 0xFF; pal[idx * 2 + 1] = v >> 8
    write('m7_%s_pal.bin' % name, bytes(pal[64:256]))   # colours 32..127
    # preview (downscaled)
    cols = np.zeros((256, 3), np.uint8)
    for idx, col in colors.items(): cols[idx] = col
    img = np.zeros((1024, 1024), np.int32)
    for ty in range(128):
        for tx in range(128): img[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] = order[grid[ty, tx]]
    Image.fromarray(cols[img]).resize((512, 512), Image.NEAREST).save(os.path.join(PREV, 'm7_%s.png' % name))
    print('mode7 %s: %d tiles' % (name, len(order)))

def noise_tile(base, alt, seed, density=0.12):
    r = random.Random(seed); a = np.full((8, 8), base)
    for y in range(8):
        for x in range(8):
            if r.random() < density: a[y][x] = alt
    return a

# wasteland / ruined city (title, deployment flyover)
WCOL = {32: hexc('3a2a1e'), 33: hexc('4e3a28'), 34: hexc('624a32'), 35: hexc('765a3c'), 36: hexc('2e2a28'), 37: hexc('44403a'),
        38: hexc('6a625a'), 39: hexc('8a8070'), 40: hexc('101010'), 41: hexc('c05010'), 42: hexc('ffb040'), 43: hexc('1e2a1e'),
        44: hexc('2e3a28'), 45: hexc('8a8070'), 46: hexc('602010'), 47: hexc('e0c060'), 48: hexc('0a0a0c')}
def paint_waste(grid, tile):
    dirt = [tile('dirt%d' % i, noise_tile(33, 34 if i % 2 else 32, i, 0.18)) for i in range(4)]
    rd = tile('road', noise_tile(36, 37, 99, 0.08))
    lane = np.full((8, 8), 36); lane[:, 3:5] = 47; lane[0:3, 3:5] = 36
    rdl = tile('roadl', lane)
    lane2 = np.full((8, 8), 36); lane2[3:5, :] = 47; lane2[3:5, 0:3] = 36
    rdh = tile('roadh', lane2)
    roofs = []
    for k in range(4):
        a = np.full((8, 8), [38, 37, 39, 45][k]); a[0, :] = 40; a[:, 0] = 40
        if k == 2: a[3:5, 3:5] = 40
        roofs.append(tile('roof%d' % k, a))
    edge = np.full((8, 8), 40); edge[0:2, :] = 39
    redge = tile('roofedge', edge)
    crater = np.full((8, 8), 32); crater[2:6, 2:6] = 40; crater[3:5, 3:5] = 48
    cr = tile('crater', crater)
    fire = np.full((8, 8), 46); fire[2:6, 2:6] = 41; fire[3:5, 3:5] = 42
    fi = tile('fire', fire)
    grass = [tile('scrub%d' % i, noise_tile(43, 44, 50 + i, 0.3)) for i in range(2)]
    r = random.Random(7)
    for ty in range(128):
        for tx in range(128):
            grid[ty, tx] = dirt[(tx * 3 + ty * 5 + r.randrange(2)) % 4]
            if r.random() < 0.05: grid[ty, tx] = grass[r.randrange(2)]
    # road grid
    for k in range(0, 128, 24):
        for i in range(128):
            for w in range(3): grid[i, k + w] = rd; grid[k + w, i] = rd
            grid[i, k + 1] = rdl if i % 2 else rd
            grid[k + 1, i] = rdh if i % 2 else rd
    # city blocks
    for by in range(4, 128, 24):
        for bx in range(4, 128, 24):
            for n in range(r.randrange(2, 5)):
                w, h = r.randrange(3, 9), r.randrange(3, 9); x0, y0 = bx + r.randrange(0, 18 - w), by + r.randrange(0, 18 - h)
                kk = r.randrange(4)
                for y in range(y0, y0 + h):
                    for x in range(x0, x0 + w): grid[y % 128, x % 128] = roofs[kk]
                for x in range(x0, x0 + w): grid[(y0 + h) % 128, x % 128] = redge
            for n in range(r.randrange(0, 3)): grid[(by + r.randrange(18)) % 128, (bx + r.randrange(18)) % 128] = cr
            if r.random() < 0.4: grid[(by + r.randrange(18)) % 128, (bx + r.randrange(18)) % 128] = fi
m7_build('waste', paint_waste, WCOL)

# Outpost Zero base (hub): helipad, buildings for each facility around a central yard
OCOL = {32: hexc('34402e'), 33: hexc('44503a'), 34: hexc('546046'), 35: hexc('647052'), 36: hexc('3a3a3e'), 37: hexc('545458'),
        38: hexc('50525a'), 39: hexc('6a6e78'), 40: hexc('101214'), 41: hexc('c0a030'), 42: hexc('e0d8b0'), 43: hexc('802020'),
        44: hexc('205080'), 45: hexc('40a040'), 46: hexc('a06020'), 47: hexc('c0c0c0'), 48: hexc('5a4a30'), 49: hexc('8a7a50')}
# Outpost Zero stations (as in the original game's town): ring of 9 buildings around the yard
HUB_NAMES = ['OPERATIONS', 'SHOP', 'PRODUCTION', 'ELECTRONICA', 'FRAGMENTATION', 'STORAGE', 'SKILL TRAINER', 'PRIVATE ROOM', 'PVP LOBBY']
HUB_ANG = [0, 4, 7, 11, 14, 18, 21, 25, 28]
HUB_ROOF = [43, 46, 41, 44, 45, 49, 47, 39, 43]
import math as _m
HUB_SPOTS = []
for nm, a_, rc in zip(HUB_NAMES, HUB_ANG, HUB_ROOF):
    th = a_ * 2 * _m.pi / 32
    HUB_SPOTS.append((nm, int(round(64 + _m.sin(th) * 30)), int(round(64 - _m.cos(th) * 30)), rc))
OCOL[50] = hexc('e0e0e0'); OCOL[51] = hexc('202020')
def paint_base(grid, tile):
    ground = [tile('g%d' % i, noise_tile(33, 34 if i else 32, 200 + i, 0.15)) for i in range(3)]
    conc = tile('conc', noise_tile(37, 38, 300, 0.06))
    line = np.full((8, 8), 37); line[3:5, :] = 41; cl = tile('cline', line)
    pad = np.full((8, 8), 36); padt = tile('pad', pad)
    hmark = np.full((8, 8), 36); hmark[1:7, 1] = 42; hmark[1:7, 6] = 42; hmark[3:5, 1:7] = 42; hm = tile('H', hmark)
    wall = np.full((8, 8), 39); wall[0, :] = 47; wall[7, :] = 40; wl = tile('wall', wall)
    fence = np.full((8, 8), 33); fence[3, :] = 38; fence[:, 3] = 38; fe = tile('fence', fence)
    sand = np.full((8, 8), 48); sand[2:4, :] = 49; sand[6:8, :] = 49; sd = tile('sand', sand)
    r = random.Random(3)
    for ty in range(128):
        for tx in range(128): grid[ty, tx] = ground[(tx + ty * 3 + r.randrange(2)) % 3]
    for i in range(14, 114):
        grid[14, i] = fe; grid[113, i] = fe; grid[i, 14] = fe; grid[i, 113] = fe
    for i in range(18, 110, 6):
        grid[18, i] = sd; grid[109, i] = sd
    for ty in range(40, 89):
        for tx in range(40, 89):
            if (tx - 64) ** 2 + (ty - 64) ** 2 < 22 ** 2: grid[ty, tx] = conc
    for tx in range(44, 85): grid[64, tx] = cl
    for ty in range(58, 70):
        for tx in range(58, 70): grid[ty, tx] = padt
    grid[63, 63] = hm; grid[63, 64] = hm; grid[64, 63] = hm; grid[64, 64] = hm
    for i, (nm, cx, cy, rc) in enumerate(HUB_SPOTS):
        roof = np.full((8, 8), rc); roof[0, :] = 40; roof[:, 0] = 40; rt = tile('roof_%d' % i, roof)
        stripe = np.full((8, 8), rc); stripe[3:5, :] = 42; st = tile('stripe_%d' % i, stripe)
        for ty in range(cy - 5, cy + 5):
            for tx in range(cx - 6, cx + 6): grid[ty % 128, tx % 128] = rt
        for tx in range(cx - 6, cx + 6): grid[(cy + 5) % 128, tx % 128] = wl; grid[cy % 128, tx % 128] = st
        # big station number painted on the roof (readable in perspective)
        g = FONT5x7[str(i + 1)]
        for yy, row in enumerate(g):
            for xx, bch in enumerate(row):
                if bch == '1':
                    t2 = np.full((8, 8), 50); grid[(cy - 4 + yy) % 128, (cx - 2 + xx) % 128] = tile('num', t2)
m7_build('base', paint_base, OCOL)
inc.append('; hub spots (map tile coords)')
inc.append('HUB_N = %d' % len(HUB_SPOTS))

# =================================================================== Title logo + insignia (BG3 2bpp, tiles 128-255)
def logo_tiles():
    c = Canvas(256, 64)
    # big blocky "HOUNDS" (each letter 5x7 glyph scaled x4/x5)
    word = 'HOUNDS'; sx, sy = 5, 5
    total = len(word) * 6 * sx - sx
    x0 = (256 - total) // 2
    for i, ch in enumerate(word):
        g = FONT5x7[ch]
        for yy, row in enumerate(g):
            for xx, b in enumerate(row):
                if b == '1':
                    X = x0 + (i * 6 + xx) * sx; Y = 2 + yy * sy
                    c.rect(X, Y, X + sx - 1, Y + sy - 1, 1)
                    c.rect(X + sx - 1, Y, X + sx - 1, Y + sy - 1, 2)
    c.outline(3)
    # subtitle drawn by text engine (RELOADED) in red
    tiles = [bytes(16)]; index = {np.zeros((8, 8), np.int32).tobytes(): (0, 0, 0)}
    tiles, index, mp = dedupe_tiles(c.a, 2, tiles, index, allow_flip=False, base=128)
    return tiles, mp
def insignia_tiles():
    src = Image.open(os.path.join(KIT, 'hound_doghead_insignia_pixel.png')).convert('RGBA').resize((48, 48), Image.NEAREST)
    a = np.array(src)
    c = Canvas(48, 48)
    for y in range(48):
        for x in range(48):
            r, g, b, al = a[y, x]
            if al < 128: continue
            if r > 140 and g < 90: c.a[y, x] = 3        # red
            elif r > 150 and g > 150: c.a[y, x] = 2     # cream
            elif r + g + b > 150: c.a[y, x] = 2 if r + g + b > 300 else 1
            else: c.a[y, x] = 1
    return c
lt, lmp = logo_tiles()
ins = insignia_tiles()
it = [bytes(16)]; iidx = {np.zeros((8, 8), np.int32).tobytes(): (0, 0, 0)}
it, iidx, imp = dedupe_tiles(ins.a, 2, it, iidx, allow_flip=False, base=128 + len(lt))
all_logo = lt + it[1:]
ib = 128 + len(lt)
imp = [[((t - 1) if t > ib else 0, h, v) for (t, h, v) in row] for row in imp]
assert 128 + len(all_logo) <= 256, len(all_logo)
write('logo_chr.bin', b''.join(all_logo))
def mapbytes(mp, pal):
    out = bytearray()
    for row in mp:
        for (t, h, v) in row:
            w = (t | (pal << 10) | (1 << 13)) if t else 0x0020
            out += bytes([w & 0xFF, w >> 8])
    return bytes(out)
write('logo_map.bin', mapbytes(lmp, 6))     # 32x8
write('insignia_map.bin', mapbytes(imp, 7)) # 6x6
print('logo tiles', len(lt), 'insignia', len(it) - 1)

# font
ft = font_tiles(); write('font.bin', b''.join(ft))
# BG3 palettes (8 x 4 colours): 0 white, 1 red, 2 olive, 3 amber, 4 grey, 5 blue, 6 logo, 7 insignia
BG3P = [['000000', 'e8e4d4', '101010', '7a7a70'], ['000000', 'e04030', '200808', '802018'], ['000000', 'a0b070', '101408', '505a38'],
        ['000000', 'f0c050', '201808', '806020'], ['000000', '8a8e94', '101010', '40444a'], ['000000', '70a0f0', '080c18', '304870'],
        ['000000', 'd8d4c4', '8a8678', '0a0a0c'], ['000000', '2a2e32', 'c8c4b0', 'b02428']]
write('pal_bg3.bin', b''.join(pal_bytes([hexc(h) for h in p], 4) for p in BG3P))
open(os.path.join(B, 'bg.inc'), 'w').write('; generated by make_bg.py\n' + '\n'.join(inc) + '\n')
