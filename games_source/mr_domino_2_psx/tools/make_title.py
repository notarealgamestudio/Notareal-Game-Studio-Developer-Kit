#!/usr/bin/env python3
"""Mr. Domino 2 title screen picture (320x240, PSX 15-bit BGR555), written to build_assets_local/titlebg.bin.

Drawn in the layout and look of the 1998 original's own title screen, so the sequel reads as a sequel and not a
reimagining: a flecked tan paper board, a torn green zigzag band across the middle, the big white bubble logo
(NO ONE CAN STOP / Mr. DOMINO 2) top left, the torn blue-white cut-out sticker top right (in the shape of the real
Mr. Domino model, tools/title_char.png from make_title_char.py) and the small copyright lines at the bottom.

This picture is the title board and the start menu board: the game draws Mr. Domino on the title screen as a
crisp 2D sprite made from the real playable character's own model render (tools/make_hero_sprite.py), and adds
the red PRESS ANY BUTTON!! line, the menu lines and the changed "BEST n" line.  The title screen therefore
shows Mr. Domino as he looks in the game (face, quiff, arms, legs and pips), not a low-resolution 3D draw or a
plain domino block.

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
# The sticker is bigger and carries legible text (the old 74 px sticker squeezed 3 lines into 5.8 px letters that
# could not be read on the handheld): 96 px tall, white body with the face kept from the render, and a white
# belly label where BACK FROM / THE / BONEYARD is written in bold 8 px dark lettering.
ST_H = 96
st_h = P(ST_H)
st_char = Image.open(CHAR).convert('RGBA')
st_w = int(round(st_char.size[0] * st_h / float(st_char.size[1])))
st_char = st_char.resize((st_w, st_h), Image.LANCZOS)
st_x0 = P(314) - st_w
st_y0 = P(4)
st_mask = Image.new('L', (W * S, H * S), 0)
st_mask.paste(st_char.split()[3], (st_x0, st_y0))
st_blue = st_mask.filter(ImageFilter.MaxFilter(17))       # cyan-blue rim round the character shape
st_shadow = Image.new('L', (W * S, H * S), 0)
st_shadow.paste(st_blue, (P(5), P(4)))                    # dark torn shadow behind it
layer.paste((16, 12, 16, 235), mask=st_shadow)
layer.paste(BLUE + (255,), mask=st_blue)
layer.paste((252, 248, 244, 255), mask=st_mask)
# keep the face (eyes and smile, the dark pixels in the top third of the render) on the white cut-out
st_px = st_char.load()
st_dark = Image.new('L', (W * S, H * S), 0)
st_dp = st_dark.load()
for yy in range(0, int(st_h * 0.36)):
    for xx in range(st_w):
        r, g, b, a = st_px[xx, yy]
        if a > 128 and (r * 3 + g * 6 + b) // 10 < 130:
            st_dp[st_x0 + xx, st_y0 + yy] = 255
# the white belly label (inside the body silhouette only), then the 3 text lines in bold dark lettering
label = Image.new('L', (W * S, H * S), 0)
ld = ImageDraw.Draw(label)
lx0 = st_x0 + int(st_w * 0.20); lx1 = st_x0 + int(st_w * 0.80)
ly0 = st_y0 + int(st_h * 0.34); ly1 = st_y0 + int(st_h * 0.78)
ld.rounded_rectangle([lx0, ly0, lx1, ly1], radius=P(5), fill=255)
label = Image.composite(label, Image.new('L', (W * S, H * S), 0), st_mask)
layer.paste((252, 248, 244, 255), mask=label)
layer.paste(INK + (255,), mask=st_dark)
d = ImageDraw.Draw(layer)
st_cx = (st_x0 + st_w / 2.0) / S
f_back = font(8.0, b'Bold')
d.text((P(st_cx), P(st_y0 / S + 0.49 * ST_H)), "BACK FROM", font=f_back, fill=(22, 16, 34, 255), anchor='ms')
d.text((P(st_cx), P(st_y0 / S + 0.60 * ST_H)), "THE", font=font(7.2, b'Bold'), fill=(22, 16, 34, 255), anchor='ms')
d.text((P(st_cx), P(st_y0 / S + 0.73 * ST_H)), "BONEYARD", font=font(7.6, b'Bold'), fill=(22, 16, 34, 255), anchor='ms')
im = Image.alpha_composite(im.convert('RGBA'), layer).convert('RGB')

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

# the game draws PRESS ANY BUTTON!! and the menu lines over this picture, so neither is baked in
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
small((6, 238), "TEST MODEL NOT FOR RESALE", (206, 238, 248))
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
