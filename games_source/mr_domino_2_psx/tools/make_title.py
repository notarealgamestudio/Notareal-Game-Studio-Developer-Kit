#!/usr/bin/env python3
"""Mr. Domino 2 title screen picture (320x240, PSX 15-bit BGR555), written to build_assets_local/titlebg.bin.

Drawn in the layout and look of the 1998 original's own title screen, so the sequel reads as a sequel and not a
reimagining: a flecked tan paper board, a torn green zigzag band across the middle, the big white bubble logo
(NO ONE CAN STOP / Mr. DOMINO 2) top left, the torn blue-white cut-out sticker top right, the white domino mascot
standing bottom left, the red PRESS ANY BUTTON!! line and the small copyright lines at the bottom.  The mascot is
the real Mr. Domino model from the game (tools/title_char.png, made by make_title_char.py): chunky white domino
block, the little curled quiff of hair on top of his head, dot eyes, smile, 2-1-2 pips, arms out and short legs.

The game draws the changed "BEST n" line itself in the bottom-right corner.

Needs Pillow and tools/fonts/Fredoka.ttf (SIL Open Font License, see tools/fonts/Fredoka-OFL.txt).
Usage: make_title.py [out dir]     (default: build_assets_local next to tools/)
"""
import os
import sys
import random
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'build_assets_local')
CHAR = os.path.join(HERE, 'title_char.png')
FONT = os.path.join(HERE, 'fonts', 'Fredoka.ttf')
W, H = 320, 240
S = 4                                 # draw at 1280x960 and shrink to 320x240

TAN = (166, 139, 109)
TAN_D = (134, 110, 84)
TAN_L = (190, 164, 132)
GREEN = (104, 150, 114)
GREEN_D = (84, 128, 96)
GREEN_L = (128, 174, 136)
INK = (18, 14, 18)
SHADOW = (74, 64, 60)
WHITE_T = (255, 255, 253)
WHITE_B = (184, 188, 200)
GOLD_T = (255, 240, 130)
GOLD_B = (236, 150, 30)
BLUE = (44, 166, 224)
CYAN = (206, 238, 248)


def P(v):
    return int(round(v * S))


def font(size, weight=b'Bold'):
    f = ImageFont.truetype(FONT, P(size))
    try:
        f.set_variation_by_name(weight)
    except Exception:
        pass
    return f


def grad_text(layer, xy, text, size, top, bot, outline=INK, stroke=2.2, shadow=1.8, anchor='ls',
              weight=b'Bold'):
    """Rounded display lettering: two-tone fill, thick ink outline and a drop shadow, drawn on an RGBA layer."""
    f = font(size, weight)
    x, y = P(xy[0]), P(xy[1])
    w, h = layer.size
    mask = Image.new('L', (w, h), 0)
    ImageDraw.Draw(mask).text((x, y), text, font=f, fill=255, anchor=anchor)
    st = max(1, int(round(stroke * S)))
    om = Image.new('L', (w, h), 0)
    ImageDraw.Draw(om).text((x, y), text, font=f, fill=255, anchor=anchor, stroke_width=st, stroke_fill=255)
    if shadow > 0:
        sh = Image.new('L', (w, h), 0)
        ImageDraw.Draw(sh).text((x + P(shadow), y + P(shadow * 1.15)), text, font=f, fill=255, anchor=anchor,
                                stroke_width=st, stroke_fill=255)
        layer.paste((34, 28, 30, 235), mask=sh)
    layer.paste(outline, mask=om)
    bbox = mask.getbbox()
    if bbox:
        x0, y0, x1, y1 = bbox
        grad = Image.new('RGB', (w, h), top)
        # six horizontal bands: a crisp two-tone gradient (PSX-era lettering, no smooth shading needed)
        gp = grad.load()
        bands = 6
        for b in range(bands):
            t = b / float(bands - 1)
            c = tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3))
            ya = y0 + (y1 - y0) * b // bands
            yb = y0 + (y1 - y0) * (b + 1) // bands
            for yy in range(ya, yb):
                for xx in range(x0, x1):
                    gp[xx, yy] = c
        layer.paste(grad, mask=mask)
    return f.getlength(text) / S


def text_w(text, size, weight=b'Bold'):
    return font(size, weight).getlength(text) / S


def grain(img, x0, y0, x1, y1, base, dark, light, seed, density=0.30):
    """Flecked paper grain like the original's board: small dark and light specks and short fibres."""
    rnd = random.Random(seed)
    px = img.load()
    for y in range(y0, y1, 2):
        for x in range(x0, x1, 2):
            k = rnd.random()
            if k < density * 0.62:
                c = dark
            elif k < density:
                c = light
            else:
                continue
            d = rnd.randint(-7, 7)
            c = tuple(max(0, min(255, v + d)) for v in c)
            for yy in range(y, min(y + 2, y1)):
                for xx in range(x, min(x + 2, x1)):
                    px[xx, yy] = c


def tri(u):
    u = u % 2.0
    return 1.0 - abs(u - 1.0)


# ---------------------------------------------------------------- flecked tan board and torn green zigzag band
im = Image.new('RGB', (W * S, H * S), TAN)
grain(im, 0, 0, W * S, H * S, TAN, TAN_D, TAN_L, 11, 0.34)

gm = Image.new('L', (W * S, H * S), 0)
gd = ImageDraw.Draw(gm)
cols = []
for fx in range(0, W * S + 3, 3):
    x = fx / S
    top = 47 + 5.5 * tri(x / 17.0 + 0.20) + 1.2 * tri(x / 5.3)
    bot = 199 + 5.0 * tri(x / 19.0 + 0.60) + 1.0 * tri(x / 4.7 + 0.4)
    cols.append((fx, P(top), P(bot)))
gd.polygon([(fx, t) for fx, t, b in cols] + [(fx, b) for fx, t, b in reversed(cols)], fill=255)
green = Image.new('RGB', (W * S, H * S), GREEN)
grain(green, 0, 0, W * S, H * S, GREEN, GREEN_D, GREEN_L, 23, 0.36)
# a soft darker edge just under the top tear and above the bottom tear
gp = green.load()
for fx, t, b in cols:
    for dy in range(0, P(2.0)):
        for xx in range(fx, min(fx + 3, W * S)):
            c = gp[xx, t + dy]
            gp[xx, t + dy] = tuple(int(v * 0.86) for v in c)
            c = gp[xx, b - 1 - dy]
            gp[xx, b - 1 - dy] = tuple(int(v * 0.86) for v in c)
im.paste(green, mask=gm)

# ---------------------------------------------------------------- blue-white cut-out sticker in the shape of Mr. Domino, top right
# The sticker is the same character art as the mascot (tools/title_char.png): a white Mr. Domino cut-out with a
# cyan-blue rim and a dark torn shadow behind it, and the text BACK FROM THE BONEYARD on his body.
layer = Image.new('RGBA', (W * S, H * S), (0, 0, 0, 0))
st_h = P(74)
st_char = Image.open(CHAR).convert('RGBA')
st_w = int(round(st_char.size[0] * st_h / float(st_char.size[1])))
st_char = st_char.resize((st_w, st_h), Image.LANCZOS)
st_x0 = P(314) - st_w
st_y0 = P(6)
st_mask = Image.new('L', (W * S, H * S), 0)
st_mask.paste(st_char.split()[3], (st_x0, st_y0))
st_blue = st_mask.filter(ImageFilter.MaxFilter(17))       # cyan-blue rim round the character shape
st_shadow = Image.new('L', (W * S, H * S), 0)
st_shadow.paste(st_blue, (P(5), P(4)))                    # dark torn shadow behind it
layer.paste((16, 12, 16, 235), mask=st_shadow)
layer.paste(BLUE + (255,), mask=st_blue)
layer.paste((252, 248, 244, 255), mask=st_mask)
d = ImageDraw.Draw(layer)
st_cx = (st_x0 + st_w / 2.0) / S
f_back = font(5.8, b'Bold')
d.text((P(st_cx), P(st_y0 / S + 0.39 * 74)), "BACK FROM", font=f_back, fill=(26, 20, 24, 255), anchor='ms')
d.text((P(st_cx), P(st_y0 / S + 0.51 * 74)), "THE", font=font(5.0, b'Bold'), fill=(26, 20, 24, 255), anchor='ms')
d.text((P(st_cx), P(st_y0 / S + 0.64 * 74)), "BONEYARD", font=f_back, fill=(26, 20, 24, 255), anchor='ms')
im = Image.alpha_composite(im.convert('RGBA'), layer).convert('RGB')

# ---------------------------------------------------------------- the real Mr. Domino, bottom left
ch = Image.open(CHAR).convert('RGBA')
ch_h = P(108)
ch_w = int(round(ch.size[0] * ch_h / float(ch.size[1])))
ch = ch.resize((ch_w, ch_h), Image.LANCZOS)
chx, chy = P(24), P(217) - ch_h
# faint contact shadow on the board under his feet (as the original's figure sits on the green band)
sh = Image.new('RGBA', im.size, (0, 0, 0, 0))
ImageDraw.Draw(sh).ellipse([P(24), P(210), P(24 + ch_w / S - 4), P(221)], fill=(40, 34, 34, 70))
im = Image.alpha_composite(im.convert('RGBA'), sh).convert('RGB')
im.paste(ch, (chx, chy), ch)

# ---------------------------------------------------------------- logo lettering, top left
layer = Image.new('RGBA', (W * S, H * S), (0, 0, 0, 0))
l1 = "NO ONE CAN STOP"
w1 = text_w(l1, 18.5)
grad_text(layer, (142 - w1 / 2, 42), l1, 18.5, WHITE_T, WHITE_B, stroke=2.0, shadow=1.7)

x = 10.0
b2 = 92
w_mr = grad_text(layer, (x, b2), "Mr.", 25.5, WHITE_T, WHITE_B, stroke=2.3, shadow=1.9)
x += w_mr + 0.5
w_dom = grad_text(layer, (x, b2), "DOMINO", 39.5, WHITE_T, WHITE_B, stroke=2.6, shadow=2.1)
x += w_dom + 4.5
grad_text(layer, (x, b2), "2", 40.5, GOLD_T, GOLD_B, stroke=2.6, shadow=2.1)
print('logo ends at x=%.1f' % (x + text_w("2", 40.5) + 2))

sub = "BACK FROM THE BONEYARD"
ws = text_w(sub, 10.5)
grad_text(layer, (144 - ws / 2, 111), sub, 10.5, (255, 250, 210), (255, 198, 84), stroke=1.4, shadow=0.9)

# red PRESS ANY BUTTON!!, bottom right of the character
pr = "PRESS ANY BUTTON!!"
wp = text_w(pr, 15.5)
grad_text(layer, (192 - wp / 2, 196), pr, 15.5, (255, 164, 132), (216, 44, 36), stroke=2.1, shadow=1.5)
im = Image.alpha_composite(im.convert('RGBA'), layer).convert('RGB')

# ---------------------------------------------------------------- shrink and pack as PSX 15-bit BGR555
small_img = im.resize((W, H), Image.LANCZOS)
# small copyright lines are drawn at 1:1 so the pixels stay sharp
fd = ImageDraw.Draw(small_img)
f1 = ImageFont.truetype(FONT, 8)
try:
    f1.set_variation_by_name(b'SemiBold')
except Exception:
    pass


def small(xy, s, fill):
    fd.text(xy, s, font=f1, fill=fill, anchor='ls', stroke_width=1, stroke_fill=INK)


small((6, 228), "© 2026 NOTAREAL GAME STUDIO", (240, 244, 250))
small((6, 238), "CHARACTER DESIGN FROM THE 1998 ORIGINAL", (206, 238, 248))
os.makedirs(OUT, exist_ok=True)
out = bytearray()
for y in range(H):
    for x in range(W):
        r, g, b = small_img.getpixel((x, y))
        v = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
        out += bytes((v & 255, v >> 8))
with open(os.path.join(OUT, 'titlebg.bin'), 'wb') as fh:
    fh.write(out)
small_img.save(os.path.join(OUT, 'titlebg_preview.png'))
print('title ok', len(out), 'bytes ->', os.path.join(OUT, 'titlebg.bin'))
