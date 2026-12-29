#!/usr/bin/env python3
"""Mr. Domino 2 title screen picture (320x240, PSX 15-bit BGR555), written to build_assets_local/titlebg.bin.

Base art: tools/title_art.jpg, a painted night-time cover illustration (Mr. Domino running down a checkerboard road
past a toppling line of dominoes, toy shops, street lamps and a golden moon).  This script lays the logo lettering,
the BACK FROM THE BONEYARD ribbon and the PRESS ANY BUTTON!! prompt over it at 4x size, then shrinks to 320x240 and
packs the pixels for LoadImage, so the picture comes out the same on every emulator and on the handheld.  The game
draws the changed "BEST n" line itself in the bottom-right corner.

Needs Pillow and tools/fonts/Fredoka.ttf (SIL Open Font License, see tools/fonts/Fredoka-OFL.txt).
Usage: make_title.py [out dir]     (default: build_assets_local next to tools/)
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'build_assets_local')
ART = os.path.join(HERE, 'title_art.jpg')
FONT = os.path.join(HERE, 'fonts', 'Fredoka.ttf')
W, H = 320, 240
S = 4                                 # draw at 1280x960, shrink to 320x240

INK = (16, 10, 34)
DEEP = (28, 16, 56)
WHITE_T = (255, 255, 252)
WHITE_B = (196, 208, 236)
PINK_B = (236, 196, 210)
GOLD_T = (255, 244, 150)
GOLD_B = (246, 156, 34)
RED_T = (255, 210, 150)


def P(v):
    return int(round(v * S))


def font(size, weight=b'Bold'):
    f = ImageFont.truetype(FONT, P(size))
    try:
        f.set_variation_by_name(weight)
    except Exception:
        pass
    return f


def grad_text(layer, xy, text, size, top, bot, outline=INK, stroke=2.2, shadow=1.6, anchor='ls',
              weight=b'Bold', outline2=None, stroke2=0.0):
    """Gradient-filled display lettering with a thick ink outline and a drop shadow, drawn on an RGBA layer."""
    f = font(size, weight)
    x, y = P(xy[0]), P(xy[1])
    w, h = layer.size
    mask = Image.new('L', (w, h), 0)
    ImageDraw.Draw(mask).text((x, y), text, font=f, fill=255, anchor=anchor)
    st = max(1, int(round(stroke * S)))
    om = Image.new('L', (w, h), 0)
    ImageDraw.Draw(om).text((x, y), text, font=f, fill=255, anchor=anchor, stroke_width=st, stroke_fill=255)
    if stroke2 > 0:
        o2 = Image.new('L', (w, h), 0)
        ImageDraw.Draw(o2).text((x, y), text, font=f, fill=255, anchor=anchor,
                                stroke_width=st + max(1, int(round(stroke2 * S))), stroke_fill=255)
    if shadow > 0:
        sh = Image.new('L', (w, h), 0)
        ImageDraw.Draw(sh).text((x + P(shadow), y + P(shadow * 1.15)), text, font=f, fill=255, anchor=anchor,
                                stroke_width=st + max(1, int(round(stroke2 * S))), stroke_fill=255)
        layer.paste((8, 5, 20, 235), mask=sh)
    if stroke2 > 0:
        layer.paste(outline2 or (252, 240, 200), mask=o2)
    layer.paste(outline, mask=om)
    bbox = mask.getbbox()
    if bbox:
        x0, y0, x1, y1 = bbox
        grad = Image.new('RGB', (w, h), top)
        gp = grad.load()
        mid = y0 + int((y1 - y0) * 0.40)
        for yy in range(y0, y1):
            if yy < mid:
                continue
            t = (yy - mid) / max(1, (y1 - mid))
            c = tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3))
            for xx in range(x0, x1):
                gp[xx, yy] = c
        layer.paste(grad, mask=mask)
        # a soft white gloss band across the top third of each glyph
        gl = Image.new('L', (w, h), 0)
        gd = ImageDraw.Draw(gl)
        gy = y0 + int((y1 - y0) * 0.24)
        gd.rectangle([x0, gy, x1, gy + max(1, int((y1 - y0) * 0.05))], fill=95)
        gl = Image.composite(Image.new('L', (w, h), 0), gl, mask)
        layer.paste((255, 255, 255, 120), mask=Image.composite(gl, Image.new('L', (w, h), 0), mask))
    return f.getlength(text) / S


def text_w(text, size, weight=b'Bold'):
    return font(size, weight).getlength(text) / S


# ---------------------------------------------------------------- base illustration, cropped to 4:3
art = Image.open(ART).convert('RGB')
aw, ah = art.size
tw = int(round(ah * 4 / 3))
if tw <= aw:
    x0 = (aw - tw) // 2
    art = art.crop((x0, 0, x0 + tw, ah))
else:
    th = int(round(aw * 3 / 4))
    y0 = (ah - th) // 2
    art = art.crop((0, y0, aw, y0 + th))
base = art.resize((W * S, H * S), Image.LANCZOS).convert('RGBA')

# a soft dark wash along the very top for the logo and along the bottom for the prompt
wash = Image.new('RGBA', base.size, (0, 0, 0, 0))
wd = ImageDraw.Draw(wash)
for yy in range(0, P(118)):
    t = yy / P(118)
    a = int(150 * (1.0 - t) ** 1.6)
    wd.line([(0, yy), (W * S, yy)], fill=(10, 8, 30, a))
for yy in range(P(196), H * S):
    t = (yy - P(196)) / max(1, (H * S - P(196)))
    a = int(190 * t ** 1.3)
    wd.line([(0, yy), (W * S, yy)], fill=(8, 6, 22, a))
base = Image.alpha_composite(base, wash)

# ---------------------------------------------------------------- logo block, tilted slightly
layer = Image.new('RGBA', base.size, (0, 0, 0, 0))

# small top line with a warm cream ink ring around the dark outline
grad_text(layer, (62, 25), "NO ONE CAN STOP", 14.5, (255, 250, 220), (255, 196, 96),
          outline=INK, stroke=2.0, shadow=1.4, outline2=(54, 26, 86), stroke2=1.4)

# main line: Mr. DOMINO 2
x = 16
b2 = 68
w_mr = grad_text(layer, (x, b2), "Mr.", 24, WHITE_T, PINK_B, stroke=2.4, shadow=1.8)
x += w_mr + 1.5
w_dom = grad_text(layer, (x, b2), "DOMINO", 40, WHITE_T, WHITE_B, stroke=2.8, shadow=2.0)
x += w_dom + 3.0
grad_text(layer, (x, b2), "2", 42, GOLD_T, GOLD_B, stroke=2.8, shadow=2.0)

# red ribbon with the subtitle
rb = Image.new('RGBA', base.size, (0, 0, 0, 0))
rd = ImageDraw.Draw(rb)
ry0, ry1 = 82, 102
rx0, rx1 = 38, 292
notch = 9
rd.polygon([(P(rx0), P(ry0)), (P(rx1), P(ry0)), (P(rx1 - notch), P((ry0 + ry1) / 2)), (P(rx1), P(ry1)),
            (P(rx0), P(ry1)), (P(rx0 + notch), P((ry0 + ry1) / 2))], fill=(196, 34, 48, 255))
rd.line([(P(rx0 + 2), P(ry0 + 2)), (P(rx1 - 2), P(ry0 + 2))], fill=(255, 132, 110, 255), width=P(1.4))
rd.line([(P(rx0 + 4), P(ry1 - 2)), (P(rx1 - 4), P(ry1 - 2))], fill=(112, 16, 36, 255), width=P(1.8))
rd.line([(P(rx0), P(ry0)), (P(rx1), P(ry0)), (P(rx1 - notch), P((ry0 + ry1) / 2)), (P(rx1), P(ry1)),
         (P(rx0), P(ry1)), (P(rx0 + notch), P((ry0 + ry1) / 2)), (P(rx0), P(ry0))], fill=INK, width=P(1.8))
sub = "BACK FROM THE BONEYARD"
sw = text_w(sub, 11.5)
grad_text(rb, (160 - sw / 2, 97.5), sub, 11.5, (255, 250, 225), (255, 214, 120), outline=(72, 12, 26),
          stroke=1.3, shadow=0.9)
rb = rb.rotate(-2.2, resample=Image.BICUBIC, center=(P(160), P(92)))
layer = Image.alpha_composite(layer, rb)

layer = layer.rotate(-3.2, resample=Image.BICUBIC, center=(P(150), P(58)))
base = Image.alpha_composite(base, layer)

# ---------------------------------------------------------------- prompt and credits
d = ImageDraw.Draw(base)
# pulsing-style prompt in a torn dark band at the bottom
pband = Image.new('RGBA', base.size, (0, 0, 0, 0))
pd = ImageDraw.Draw(pband)
px0, px1, py0, py1 = 52, 268, 198, 219
pd.rounded_rectangle([P(px0), P(py0), P(px1), P(py1)], radius=P(5), fill=(16, 12, 38, 205),
                     outline=(255, 214, 96, 255), width=P(1.6))
base = Image.alpha_composite(base, pband)
pr = "PRESS ANY BUTTON!!"
pw = text_w(pr, 12.5)
grad_text(base, (160 - pw / 2, 214), pr, 12.5, (255, 252, 200), (255, 170, 52), outline=INK,
          stroke=1.6, shadow=1.0)

f = font(5.6, b'SemiBold')
d = ImageDraw.Draw(base)
d.text((P(7), P(231)), "© 2026 NOTAREAL GAME STUDIO", font=f, fill=(232, 226, 214, 235))

# ---------------------------------------------------------------- shrink, sharpen a touch and pack as PSX 15-bit BGR555
small = base.convert('RGB').resize((W, H), Image.LANCZOS)
small = small.filter(ImageFilter.UnsharpMask(radius=0.7, percent=55, threshold=2))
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
