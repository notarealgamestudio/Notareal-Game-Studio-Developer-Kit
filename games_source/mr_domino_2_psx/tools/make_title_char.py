#!/usr/bin/env python3
"""Mr. Domino title screen character silhouette: the real in-game Mr. Domino model, rendered front-on as a white/grey figure.

Uses the real hero mesh, animation clips and 4bpp texture sheet from build_assets_local (chars.bin, anim_1.bin,
char_tex.bin) through render_movies.HeroLib, with the title's white body palette, the standing pose (clip 0, frame 0:
arms out, feet apart, the quiff on top of his head) and a horizontal flip so the quiff points up-left as on the 1998
title screen sticker.  Written to tools/title_char.png (transparent background), used by make_title.py for the
cut-out sticker only: the title mascot itself is drawn live in 3D by the game (src/main.c title_hero).

Usage: make_title_char.py
"""
import os
import sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import render_movies as rm

OUT = os.path.join(HERE, 'title_char.png')
BG = (255, 0, 255)

rm.W, rm.H = 1280, 960
rm.HERO_STYLE[0] = dict(body=(250, 250, 248), ink=(20, 20, 26), accent=(255, 214, 96),
                        deep=(40, 40, 60), mid=(140, 140, 160))
img = Image.new('RGB', (rm.W, rm.H), BG)
cam = rm.Camera((0, 62, 360), (0, 62, 0), fov=46.0)
sc = rm.Scene3D(cam, fog_col=None)
rm.heroes().add(sc, 0, (0, 0, 0), yaw_deg=0.0, clip=0, frame=0, scale=1.0)
sc.flush(img, ImageDraw.Draw(img))
px = img.load()
x0, y0, x1, y1 = rm.W, rm.H, -1, -1
for y in range(rm.H):
    for x in range(rm.W):
        if px[x, y] != BG:
            if x < x0: x0 = x
            if x > x1: x1 = x
            if y < y0: y0 = y
            if y > y1: y1 = y
out = Image.new('RGBA', (x1 - x0 + 1, y1 - y0 + 1), (0, 0, 0, 0))
op = out.load()
for y in range(y0, y1 + 1):
    for x in range(x0, x1 + 1):
        c = px[x, y]
        if c != BG:
            op[x - x0, y - y0] = (c[0], c[1], c[2], 255)
out = out.transpose(Image.FLIP_LEFT_RIGHT)      # quiff up-left, as on the original title screen
out.save(OUT)
print('title character ok', out.size, '->', OUT)
