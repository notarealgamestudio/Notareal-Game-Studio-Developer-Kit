#!/usr/bin/env python3
"""Historical symbols for Battle for Rhodesia: C Squadron (original artwork, drawn here).

Draws, from period descriptions, the Rhodesian flag of 1968-1979 and the Rhodesian SAS
(C Squadron) winged dagger badge, then composites them into the source art:
  source_art/flag.png       Rhodesian flag 1968-1979: 1:2, vertical green-white-green
                            triband, coat of arms in the centre of the white band,
                            arms height = 3/5 of the flag height (Flag of Rhodesia Act 1968)
  source_art/badge_csq.png  SAS winged dagger: sword, wings, scroll "WHO DARES WINS"
  source_art/title.jpg      base + flag (top left) + badge (top right) + unit badge strip (bottom left)
  source_art/m1..m15.jpg    base + small flag ribbon (bottom left), one screen per mission
Originals of the composited files are kept in source_art/base/.
The heraldry is a stylised original drawing: green shield with gold pick, white chief with a
red lion between two thistles, two sable antelope supporters, a gold Zimbabwe Bird crest and
the motto "SIT NOMINE DIGNA".
Sources: crwflags.com/fotw/flags/zw-rhod.html, flaginstitute.org (Berry, ICV27),
iwm.org.uk collection 30146863 and 30091105.
"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'artifacts', 'battle_for_rhodesia', 'source_art')
BASE = os.path.join(SRC, 'base')


def font(sz):
    try:
        return ImageFont.load_default(size=sz)
    except TypeError:
        return ImageFont.load_default()


def draw_flag(w=512, h=256):
    im = Image.new('RGBA', (w, h), (242, 242, 236, 255))
    d = ImageDraw.Draw(im)
    grn = (0, 100, 50, 255)
    bw = w // 3
    d.rectangle([0, 0, bw - 1, h - 1], fill=grn)
    d.rectangle([w - bw, 0, w - 1, h - 1], fill=grn)
    ah = int(h * 3 / 5)
    cx, top = w // 2, (h - ah) // 2
    s = ah / 150.0
    P = lambda x, y: (cx + x * s, top + y * s)
    dark = (28, 24, 18, 255)
    sable = (52, 38, 26, 255)
    def E(x0, y0, x1, y1, **kw):
        a, b = P(x0, y0), P(x1, y1)
        d.ellipse([min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1])], **kw)
    gold = (206, 166, 40, 255)
    for side in (-1, 1):          # supporters: sable antelopes, rampant
        E(side * 42 - 14, 64, side * 42 + 6, 96, fill=sable, outline=dark)
        for ax, ay, bx, by in [(side * 34, 92, side * 30, 112), (side * 38, 94, side * 40, 113), (side * 50, 92, side * 50, 113)]:
            d.line([P(ax, ay), P(bx, by)], fill=sable, width=max(2, int(3 * s)))
        d.line([P(side * 42, 70), P(side * 30, 46)], fill=sable, width=max(3, int(6 * s)))
        E(side * 36, 34, side * 23, 48, fill=sable, outline=dark)
        for k in range(2):
            d.line([P(side * (27 + k * 2), 38), P(side * (33 + k * 2), 24), P(side * (46 + k * 3), 16), P(side * (58 + k * 3), 22)], fill=dark, width=max(1, int(2 * s)))
    sh = [P(-22, 44), P(22, 44), P(22, 84), P(12, 98), P(0, 104), P(-12, 98), P(-22, 84)]
    d.polygon(sh, fill=(12, 96, 48, 255), outline=dark)
    d.line(sh + [sh[0]], fill=gold, width=max(2, int(2 * s)))
    d.polygon([P(-21, 45), P(21, 45), P(21, 60), P(-21, 60)], fill=(242, 242, 236, 255))
    d.line([P(-21, 60), P(21, 60)], fill=dark, width=max(1, int(s)))
    red = (170, 24, 24, 255)
    d.rectangle([P(-6, 48), P(6, 57)], fill=red)
    E(-8, 47, -3, 52, fill=red)
    for sx in (-15, 15):
        E(sx - 3, 49, sx + 3, 56, fill=(120, 40, 100, 255))
        d.line([P(sx, 56), P(sx, 59)], fill=(40, 90, 40, 255), width=max(1, int(s)))
    d.line([P(-13, 92), P(13, 64)], fill=gold, width=max(2, int(4 * s)))
    d.line([P(6, 62), P(18, 70)], fill=gold, width=max(2, int(4 * s)))
    E(-12, 30, 12, 40, fill=(40, 96, 48, 255), outline=gold)
    d.polygon([P(-9, 32), P(-6, 14), P(2, 10), P(9, 16), P(6, 32)], fill=gold, outline=dark)
    E(2, 6, 11, 15, fill=gold, outline=dark)
    d.polygon([P(9, 9), P(16, 12), P(9, 13)], fill=gold)
    d.polygon([P(-8, 22), P(-18, 18), P(-8, 28)], fill=gold)
    d.rectangle([P(-46, 120), P(46, 142)], fill=(232, 220, 178, 255), outline=dark)
    d.polygon([P(-52, 120), P(-46, 131), P(-52, 142)], fill=(214, 198, 150, 255), outline=dark)
    d.polygon([P(52, 120), P(46, 131), P(52, 142)], fill=(214, 198, 150, 255), outline=dark)
    d.text(P(0, 131), 'SIT NOMINE DIGNA', font=font(max(7, int(9 * s))), fill=dark, anchor='mm')
    return im


def draw_badge(w=256, h=256):
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    gold, lgold, dgold = (196, 158, 52, 255), (232, 200, 96, 255), (128, 98, 28, 255)
    steel = (212, 214, 220, 255)
    sh = [(128, 6), (240, 30), (240, 146), (128, 250), (16, 146), (16, 30)]
    d.polygon(sh, fill=(18, 18, 20, 255))
    d.line(sh + [sh[0]], fill=gold, width=6)
    for side in (-1, 1):          # wings: three tiers of feathers each side
        for tier, (y0, y1, ln) in enumerate([(82, 100, 98), (104, 122, 88), (126, 144, 70)]):
            x_in, x_out = 128 + side * 10, 128 + side * (10 + ln)
            tipy = y0 - 6 + tier * 4
            poly = [(x_in, y0), (x_out, tipy), (x_out - side * 4, tipy + 12), (x_out - side * 22, y1), (x_in, y1)]
            d.polygon(poly, fill=gold if tier != 1 else lgold, outline=dgold)
            for k in range(1, 5):
                fx = x_in + side * (ln * k // 5)
                d.line([(fx, y0 + 2), (fx - side * 8, y1 - 2)], fill=dgold, width=1)
    d.ellipse([118, 22, 138, 40], fill=gold, outline=dgold)
    d.rectangle([121, 38, 135, 66], fill=lgold, outline=dgold)
    for yy in range(42, 64, 6):
        d.line([(122, yy), (134, yy + 4)], fill=dgold, width=2)
    d.rectangle([94, 64, 162, 74], fill=gold, outline=dgold)
    d.polygon([(112, 74), (144, 74), (144, 160), (128, 190), (112, 160)], fill=steel, outline=(70, 72, 80, 255))
    d.line([(128, 78), (128, 184)], fill=(150, 152, 160, 255), width=2)
    d.rectangle([38, 196, 218, 226], fill=(206, 168, 58, 255), outline=dgold, width=2)
    d.rectangle([38, 204, 50, 218], fill=(170, 134, 40, 255))
    d.rectangle([206, 204, 218, 218], fill=(170, 134, 40, 255))
    d.text((128, 211), 'WHO DARES WINS', font=font(15), fill=(22, 18, 10, 255), anchor='mm')
    return im


def badge_rli(w=256):
    im = Image.new('RGBA', (w, w), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    wm, dk = (222, 222, 216, 255), (40, 40, 40, 255)
    d.arc([56, 86, 200, 190], 200, 340, fill=wm, width=14)            # bugle horn
    d.polygon([(60, 110), (30, 86), (48, 128)], fill=wm, outline=dk)  # bell
    d.rectangle([56, 118, 196, 130], fill=wm, outline=dk)
    d.ellipse([96, 46, 160, 96], fill=wm, outline=dk)                # lion
    d.ellipse([130, 34, 166, 68], fill=wm, outline=dk)
    d.polygon([(160, 50), (188, 60), (160, 66)], fill=wm)
    for x in (108, 130, 148): d.line([(x, 92), (x, 112)], fill=dk, width=5)
    d.rectangle([26, 198, 230, 226], fill=wm, outline=dk, width=3)
    d.text((128, 212), 'RHODESIAN LIGHT INFANTRY', font=font(12), fill=dk, anchor='mm')
    return im


def badge_rar(w=170):
    im = Image.new('RGBA', (w, w), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    wm, dk = (222, 222, 216, 255), (40, 40, 40, 255)
    sh = [(85, 22), (146, 40), (140, 112), (85, 156), (30, 112), (24, 40)]
    d.polygon(sh, fill=(232, 228, 214, 255), outline=dk); d.line(sh + [sh[0]], fill=dk, width=5)
    d.line([(38, 50), (132, 130)], fill=dk, width=6); d.line([(132, 50), (38, 130)], fill=dk, width=6)
    d.polygon([(126, 124), (140, 138), (130, 134)], fill=wm, outline=dk)   # spear tips
    d.polygon([(44, 124), (30, 138), (40, 134)], fill=wm, outline=dk)
    d.rectangle([85, 46, 89, 140], fill=dk)                                # knobkierie
    d.rectangle([18, 162, 152, 168], fill=(170, 170, 164, 255), outline=dk)
    d.text((85, 150), 'RHODESIAN AFRICAN RIFLES', font=font(9), fill=dk, anchor='mm')
    return im


def badge_selous(w=256):
    im = Image.new('RGBA', (w, w), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    wm, dk = (226, 226, 220, 255), (40, 40, 40, 255)
    for side in (-1, 1):                                               # osprey wings raised
        for k, (dy, ln) in enumerate([(0, 96), (16, 86), (32, 70)]):
            x0, x1 = 128 + side * 10, 128 + side * ln
            d.polygon([(x0, 112 + dy), (x1, 70 + dy), (x1 - side * 8, 92 + dy), (x0, 132 + dy)], fill=wm, outline=dk)
    d.ellipse([108, 62, 148, 136], fill=wm, outline=dk)                # body
    d.ellipse([114, 34, 150, 70], fill=wm, outline=dk)                 # head
    d.polygon([(146, 50), (176, 58), (146, 64)], fill=(200, 160, 60, 255), outline=dk)
    d.rectangle([28, 176, 228, 204], fill=wm, outline=dk, width=3)
    d.text((128, 190), 'SELOUS SCOUTS', font=font(15), fill=dk, anchor='mm')
    d.text((128, 220), 'PAMWE CHETE', font=font(12), fill=wm, anchor='mm', stroke_width=2, stroke_fill=dk)
    return im


def visible_box(iw, ih, w=256, h=192, trim_bottom=0.06):
    """Source-pixel box that build_rhodesia_art.fit_cover keeps: bottom trim, then cover-scale and centre crop."""
    cut = int(ih * trim_bottom)
    if 0 < cut < ih - 32:
        ih -= cut
    s = max(w / iw, h / ih)
    vw, vh = w / s, h / s
    x0, y0 = (iw - vw) / 2, 0
    return int(x0), int(y0), int(x0 + vw), int(ih)


def compose_title(base, badge):
    """Title screen: the bush-camp picture with a dark lower scrim, typeset title and the C Squadron badge baked in."""
    W, H = 768, 576
    iw, ih = base.size
    s = max(W / iw, H / ih)
    nw, nh = int(round(iw * s)), int(round(ih * s))
    im = base.resize((nw, nh), Image.LANCZOS)
    x0, y0 = (nw - W) // 2, (nh - H) // 2
    im = im.crop((x0, y0, x0 + W, y0 + H)).convert('RGBA')
    scrim = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(scrim)
    top = 290
    for y in range(top, H):
        t = (y - top) / float(H - top)
        sd.line([(0, y), (W, y)], fill=(6, 8, 6, int(246 * (t ** 1.10))))
    im = Image.alpha_composite(im, scrim)
    d = ImageDraw.Draw(im)
    cream, gold, grn = (242, 234, 210, 255), (214, 180, 96, 255), (150, 198, 120, 255)

    def tracked(x, y, text, sz, fill, track=0, stroke=0):
        f = font(sz)
        sx = x
        for ch in text:
            d.text((sx + 2, y + 3), ch, font=f, fill=(8, 8, 6, 180))
            sx += (f.getbbox(ch)[2] - f.getbbox(ch)[0]) + track
        for ch in text:
            d.text((x, y), ch, font=f, fill=fill, stroke_width=stroke, stroke_fill=fill)
            bb = f.getbbox(ch)
            x += (bb[2] - bb[0]) + track

    d.rectangle([44, 352, 150, 355], fill=gold)
    tracked(44, 364, 'THE RHODESIAN BUSH WAR  1972 - 1980', 19, gold, 2)
    tracked(42, 386, 'BATTLE FOR', 58, cream, 1, 2)
    tracked(40, 438, 'RHODESIA', 88, cream, 2, 3)
    tracked(46, 536, 'C SQUADRON  //  SPECIAL AIR SERVICE', 21, grn, 2)
    im.alpha_composite(badge.resize((104, 104), Image.LANCZOS), (632, 452))
    return im.convert('RGB').resize((256, 192), Image.LANCZOS)


def main():
    os.makedirs(BASE, exist_ok=True)
    for n in ['title.jpg'] + ['m%d.jpg' % i for i in range(1, 16)]:
        p, b = os.path.join(SRC, n), os.path.join(BASE, n)
        if not os.path.exists(b):
            Image.open(p).convert('RGB').save(b, quality=94)
    flag, badge = draw_flag(), draw_badge()
    flag.save(os.path.join(SRC, 'flag.png'))
    badge.save(os.path.join(SRC, 'badge_csq.png'))

    def bordered(img, w, h, border=2):
        s = img.resize((w, h), Image.LANCZOS)
        out = Image.new('RGBA', (w + border * 2, h + border * 2), (18, 16, 12, 255))
        out.paste(s, (border, border), s)
        return out

    compose_title(Image.open(os.path.join(BASE, 'title.jpg')).convert('RGB'), badge).save(os.path.join(SRC, 'title.jpg'), quality=95)
    for i in range(1, 16):
        m = Image.open(os.path.join(BASE, 'm%d.jpg' % i)).convert('RGBA')
        mx0, my0, mx1, my1 = visible_box(*m.size)
        m.alpha_composite(bordered(flag, 108, 54), (mx0 + 12, my1 - 54 - 14))
        m.convert('RGB').save(os.path.join(SRC, 'm%d.jpg' % i), quality=94)
    print('symbols written: flag.png, badge_csq.png, title.jpg, m1..m15.jpg')


if __name__ == '__main__':
    main()
