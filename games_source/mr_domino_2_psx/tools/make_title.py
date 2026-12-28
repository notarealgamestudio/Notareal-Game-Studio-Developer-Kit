#!/usr/bin/env python3
"""Mr. Domino 2 title screen picture (our own 2D art, 320x240, PSX 15-bit BGR555), written to build_assets_local/titlebg.bin.

The title is one drawn picture the game shows with LoadImage, like the NOTAREAL splash, so it comes out exactly as
drawn here on every emulator and on the handheld.  Layout follows the 1998 original: a tan paper mat, a torn green
paper band, the white rounded title lettering top left, a torn paper cut-out top right and the white domino mascot
(face, smile, 2-2-1 pips, arms and legs) bottom right.  New for this sequel: the subtitle BACK FROM THE BONEYARD.
The game draws the changed "BEST n" line itself on top, so the picture leaves that spot empty.

Needs Pillow and tools/fonts/Fredoka.ttf (SIL Open Font License, see tools/fonts/Fredoka-OFL.txt).
Usage: make_title.py [out dir]     (default: build_assets_local next to tools/)
"""
import os
import sys
import random
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'build_assets_local')
FONT = os.path.join(HERE, 'fonts', 'Fredoka.ttf')
W, H, S = 320, 240, 2                 # final size and supersampling factor (draw at 640x480, shrink to 320x240)

TAN = (208, 192, 160)
TAN_FIBRE = (188, 170, 138)
GREEN = (108, 166, 122)
GREEN_FIBRE = (92, 148, 106)
INK = (24, 20, 24)
WHITE = (252, 251, 247)
SHADE = (190, 190, 200)
BLUE = (48, 140, 230)
RED = (234, 52, 44)
GOLD = (255, 214, 84)
GREY = (214, 214, 218)


def P(v):
    return int(round(v * S))


def font(size, weight=b'Bold'):
    f = ImageFont.truetype(FONT, P(size))
    try:
        f.set_variation_by_name(weight)
    except Exception:
        pass
    return f


def tri(u):
    u = u % 2.0
    return 1.0 - abs(u - 1.0)


def paper(size, base, fibre, seed):
    """Coloured paper with a little visible grain (deterministic)."""
    rnd = random.Random(seed)
    im = Image.new('RGB', size, base)
    px = im.load()
    for y in range(0, size[1], 2):
        for x in range(0, size[0], 2):
            k = rnd.random()
            if k < 0.16:
                c = fibre
            elif k < 0.22:
                c = tuple(min(255, v + 12) for v in base)
            else:
                continue
            d = rnd.randint(-6, 6)
            px[x, y] = tuple(max(0, min(255, c[i] + d)) for i in range(3))
    return im


def bubble(img, xy, text, size, top=WHITE, bot=SHADE, outline=INK, stroke=2.2, anchor='ls', shadow=1.2,
           weight=b'Bold'):
    """Rounded display lettering: two-tone fill, thick outline and a small drop shadow, like the original logo."""
    f = font(size, weight)
    x, y = P(xy[0]), P(xy[1])
    w, h = img.size
    mask = Image.new('L', (w, h), 0)
    ImageDraw.Draw(mask).text((x, y), text, font=f, fill=255, anchor=anchor)
    st = max(1, int(round(stroke * S)))
    om = Image.new('L', (w, h), 0)
    ImageDraw.Draw(om).text((x, y), text, font=f, fill=255, anchor=anchor, stroke_width=st, stroke_fill=255)
    if shadow > 0:
        sh = Image.new('L', (w, h), 0)
        ImageDraw.Draw(sh).text((x + P(shadow), y + P(shadow)), text, font=f, fill=255, anchor=anchor, stroke_width=st,
                                stroke_fill=255)
        img.paste((60, 46, 40), mask=sh)
    img.paste(outline, mask=om)
    bbox = mask.getbbox()
    if bbox:
        x0, y0, x1, y1 = bbox
        grad = Image.new('RGB', (w, h), top)
        gp = grad.load()
        mid = y0 + int((y1 - y0) * 0.45)
        for yy in range(y0, y1):
            if yy < mid:
                continue
            t = (yy - mid) / max(1, (y1 - mid))
            c = tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3))
            for xx in range(x0, x1):
                gp[xx, yy] = c
        img.paste(grad, mask=mask)
    return f.getlength(text) / S


def text_w(text, size, weight=b'Bold'):
    return font(size, weight).getlength(text) / S


# ---------------------------------------------------------------- paper background
im = paper((W * S, H * S), TAN, TAN_FIBRE, 11)
green = paper((W * S, H * S), GREEN, GREEN_FIBRE, 23)
gm = Image.new('L', (W * S, H * S), 0)
gd = ImageDraw.Draw(gm)
cols = []
for fx in range(0, W * S + 4, 4):
    x = fx / S
    top = 42 + 5 * tri(x / 6.0 + 0.15) + 1.5 * tri(x / 2.3)
    bot = 146 + 6 * tri(x / 7.0 + 0.55) + 1.5 * tri(x / 2.7 + 0.3)
    cols.append((fx, P(top), P(bot)))
gd.polygon([(fx, t) for fx, t, b in cols] + [(fx, b) for fx, t, b in reversed(cols)], fill=255)
im.paste(green, mask=gm)

# ---------------------------------------------------------------- title logo
x1 = 13
w1 = text_w("NO ONE CAN STOP", 21)
bubble(im, (x1, 29), "NO ONE CAN STOP", 21, stroke=2.3)
base2 = 73
bubble(im, (13, base2), "Mr.", 24, stroke=2.3)
wx = 13 + text_w("Mr.", 24) + 2
bubble(im, (wx, base2), "DOMINO", 42, stroke=2.6)
w2 = text_w("DOMINO", 42)
bubble(im, (wx + w2 + 3, base2), "2", 42, top=(255, 236, 120), bot=(236, 170, 40), stroke=2.6)

# ---------------------------------------------------------------- subtitle and prompt
bubble(im, (150, 106), "BACK FROM THE BONEYARD", 15, top=(255, 240, 150), bot=GOLD, stroke=2.0, anchor='ms')
bubble(im, (136, 139), "PRESS ANY BUTTON!!", 16, top=(255, 110, 92), bot=RED, stroke=2.0, anchor='ms')

# ---------------------------------------------------------------- torn paper cut-out sticker (top right)
sx = 278
cut = Image.new('L', (W * S, H * S), 0)
cd = ImageDraw.Draw(cut)


def rr(d, box, r, fill=255):
    d.rounded_rectangle([P(box[0]), P(box[1]), P(box[2]), P(box[3])], radius=P(r), fill=fill)


rr(cd, (sx - 27, 12, sx + 27, 86), 7)                         # body
cd.ellipse([P(sx - 36), P(36), P(sx - 22), P(50)], fill=255)  # left arm
cd.ellipse([P(sx + 22), P(36), P(sx + 36), P(50)], fill=255)  # right arm
rr(cd, (sx - 22, 80, sx - 10, 96), 3)                         # left leg
rr(cd, (sx + 10, 80, sx + 22, 96), 3)                         # right leg
core = cut.filter(ImageFilter.MaxFilter(P(1.2) * 2 + 1))
edge = core.filter(ImageFilter.MaxFilter(P(3.2) * 2 + 1))
shadow = Image.new('L', (W * S, H * S), 0)
shadow.paste(edge, (P(3), P(4)))
im.paste((74, 58, 46), mask=shadow.filter(ImageFilter.MaxFilter(5)))
im.paste(BLUE, mask=edge)
im.paste(WHITE, mask=core)
d = ImageDraw.Draw(im)
f = font(9)
for i, line in enumerate(["NO ONE", "CAN STOP", "MR. DOMINO"]):
    d.text((P(sx), P(27 + i * 12)), line, font=f, fill=INK, anchor='ms')
for i in range(6):
    xx = sx - 17 + i * 6.8
    d.polygon([(P(xx), P(57)), (P(xx + 2), P(65)), (P(xx), P(69)), (P(xx - 2), P(65))], fill=INK)

# ---------------------------------------------------------------- the mascot (bottom right)
mx, my = 268, 0                    # body centre x
sil = Image.new('L', (W * S, H * S), 0)
sd = ImageDraw.Draw(sil)
# arms up and out
sd.polygon([(P(mx - 20), P(154)), (P(mx - 30), P(140)), (P(mx - 41), P(134)), (P(mx - 43), P(143)),
            (P(mx - 32), P(149)), (P(mx - 26), P(164))], fill=255)
sd.polygon([(P(mx + 20), P(154)), (P(mx + 30), P(140)), (P(mx + 41), P(134)), (P(mx + 43), P(143)),
            (P(mx + 32), P(149)), (P(mx + 26), P(164))], fill=255)
# legs
sd.polygon([(P(mx - 23), P(200)), (P(mx - 4), P(200)), (P(mx - 10), P(222)), (P(mx - 30), P(222))], fill=255)
sd.polygon([(P(mx + 23), P(200)), (P(mx + 4), P(200)), (P(mx + 10), P(222)), (P(mx + 30), P(222))], fill=255)
# body
rr(sd, (mx - 25, 118, mx + 25, 210), 11)
sil_sh = Image.new('L', (W * S, H * S), 0)
sil_sh.paste(sil, (P(4), P(5)))
im.paste((120, 112, 92), mask=sil_sh)
im.paste((44, 38, 36), mask=sil.filter(ImageFilter.MaxFilter(P(1.3) * 2 + 1)))   # thin dark outline
im.paste(WHITE, mask=sil)
d = ImageDraw.Draw(im)
# soft grey shading on the right side and lower edge of the body
for i in range(4):
    d.rectangle([P(mx + 25 - 2 - i * 1.6), P(124), P(mx + 25 - i * 1.2), P(204)], fill=SHADE if i < 2 else GREY)
d.rounded_rectangle([P(mx - 22), P(202), P(mx + 22), P(208)], radius=P(3), fill=GREY)
# shy rounded outline again around body edge (the shading covered a sliver of it)
# face: eyes and a wide smile
for ex in (mx - 10, mx + 10):
    d.ellipse([P(ex - 2.6), P(132), P(ex + 2.6), P(142)], fill=INK)
    d.ellipse([P(ex - 1.6), P(133.5), P(ex - 0.2), P(136)], fill=WHITE)
d.arc([P(mx - 15), P(138), P(mx + 15), P(158)], start=25, end=155, fill=INK, width=P(2.2))
# divider and the 2-2-1 pips
d.line([P(mx - 17), P(163), P(mx + 17), P(163)], fill=INK, width=P(2))
for px_, py_ in [(mx - 11, 175), (mx + 11, 175), (mx, 186), (mx - 11, 197), (mx + 11, 197)]:
    d.ellipse([P(px_ - 4.2), P(py_ - 4.2), P(px_ + 4.2), P(py_ + 4.2)], fill=INK)
    d.ellipse([P(px_ - 2.8), P(py_ - 3.0), P(px_ - 0.8), P(py_ - 1.2)], fill=(120, 120, 130))

# ---------------------------------------------------------------- footer credits
f = font(7.5, b'SemiBold')
d = ImageDraw.Draw(im)
d.text((P(148), P(218)), "COPYRIGHT 2026 NOTAREAL GAME STUDIO", font=f, fill=(64, 46, 34), anchor='ms')
d.text((P(148), P(230)), "CHARACTER DESIGN FROM THE 1998 ORIGINAL", font=f, fill=(64, 46, 34), anchor='ms')

# ---------------------------------------------------------------- shrink and pack as PSX 15-bit BGR555
small = im.resize((W, H), Image.LANCZOS)
os.makedirs(OUT, exist_ok=True)
out = bytearray()
for y in range(H):
    for x in range(W):
        r, g, b = small.getpixel((x, y))
        v = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
        out += bytes((v & 255, v >> 8))
with open(os.path.join(OUT, 'titlebg.bin'), 'wb') as fh:
    fh.write(out)
small.save(os.path.join(OUT, 'titlebg_preview.png'))
print('title ok', len(out), 'bytes ->', os.path.join(OUT, 'titlebg.bin'))
