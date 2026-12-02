#!/usr/bin/env python3 -I
"""Notareal Wrestling 64 prerendered art.  Draws every face, clothing item, fan, apron, mat, tron and ramp texture at 4x
and filters it down, then writes ds/engine/wrestling64/source/assets.c / assets.h (RGB555 u16, 0 = transparent; clothing
and arena pieces are 'indexed + shade' u8 so a wrestler's own colours recolour them).  Run: python3 -I ds/tools/wr64_assets.py [--sheet out.png]"""
import sys, math, random, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
S = 4
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'engine', 'wrestling64', 'source')
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def font(sz): return ImageFont.truetype(FONT, int(sz))
def c555(r, g, b): return 0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
def from555(v): return ((v & 31) << 3 | 7, ((v >> 5) & 31) << 3 | 7, ((v >> 10) & 31) << 3 | 7)
SKIN = [0xD2FD, 0xCEFC, 0xC29A, 0xB637, 0xA5D3, 0x9D50, 0x950C, 0x90C9]       # main.c skin_color()
HAIR = [0x8843, 0x8CA7, 0x950C, 0x9D91, 0xB6DA, 0x94D2, 0xCA31, 0xF7BD]
def down(im, w, h): return im.resize((w, h), Image.LANCZOS)
def to555(im):
    im = im.convert('RGBA'); px = im.load(); w, h = im.size; out = []
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            out.append(c555(r, g, b) if a >= 128 else 0)
    return out
def shade_rgb(c, f): return tuple(max(0, min(255, int(v * f))) for v in c)
def grad_ellipse(d, box, c_hi, c_lo, steps=24, hl=(0.38, 0.3)):
    x0, y0, x1, y1 = box
    for i in range(steps):
        t = i / (steps - 1); k = 1 - t * 0.55
        cx = x0 + (x1 - x0) * (0.5 + (hl[0] - 0.5) * t * 0.5); cy = y0 + (y1 - y0) * (0.5 + (hl[1] - 0.5) * t * 0.5)
        rx = (x1 - x0) / 2 * k; ry = (y1 - y0) / 2 * k
        col = tuple(int(c_lo[j] + (c_hi[j] - c_lo[j]) * t) for j in range(3))
        d.ellipse((cx - rx, cy - ry, cx + rx, cy + ry), fill=col)

# ------------------------------------------------------------------ faces (32x32 per skin tone)
FACE_STYLES = ['clean', 'stubble', 'beard', 'goatee', 'scar', 'luchador', 'warpaint', 'skull', 'woman', 'glam', 'eyepatch', 'shades']
import numpy as np
def _g(u, v, cx, cy, sx, sy): return np.exp(-(((u - cx) / sx) ** 2 + ((v - cy) / sy) ** 2))
def _blur(a, r):
    im = Image.fromarray(np.clip(a * 255, 0, 255).astype('uint8')); return np.asarray(im.filter(ImageFilter.GaussianBlur(r)), float) / 255
def _ov(im, fn, blur=0):
    L = Image.new('RGBA', im.size, (0, 0, 0, 0)); fn(ImageDraw.Draw(L))
    if blur: L = L.filter(ImageFilter.GaussianBlur(blur))
    return Image.alpha_composite(im, L)
def _render_base(sk, N, fem, seed, blush=False, grp=0):
    """a lit head-on face: a height field (brow, sockets, nose, cheekbones, lips, chin) shaded from the upper left"""
    yy, xx = np.mgrid[0:N, 0:N]; u = (xx + .5) / N * 2 - 1; v = (yy + .5) / N * 2 - 1
    a = (0.78 if fem else 0.86) * (1 - (0.34 if fem else 0.24) * np.clip(v - 0.2, 0, 1.2) ** 1.3); b = 0.96
    r2 = (u / a) ** 2 + (v / b) ** 2; inside = r2 < 1
    H = np.sqrt(np.clip(1 - r2, 0, 1)) * 0.9
    s = -1 if False else 1
    for sg in (-1, 1):
        H -= _g(u, v, sg * 0.38, -0.14, 0.18, 0.10) * 0.17          # eye sockets
        H += _g(u, v, sg * 0.38, -0.31, 0.22, 0.05) * (0.03 if fem else 0.08)   # brow ridge
        H += _g(u, v, sg * 0.55, 0.14, 0.17, 0.15) * 0.08           # cheekbones
        H += _g(u, v, sg * 0.14, 0.34, 0.06, 0.05) * 0.11          # nostril wings
        H -= _g(u, v, sg * 0.30, 0.43, 0.04, 0.16) * 0.04           # nasolabial fold
    nw = (0.062, 0.075, 0.09, 0.105)[grp]; na = (0.17, 0.18, 0.19, 0.2)[grp]; tw_ = (0.085, 0.105, 0.13, 0.15)[grp]
    H += _g(u, v, 0, 0.12, nw, 0.32) * na + _g(u, v, 0, 0.31, tw_, 0.07) * 0.2      # nose bridge, tip (wider and flatter-bridged by group)
    for sg in (-1, 1): H += _g(u, v, sg * (0.14 + 0.02 * grp), 0.34, 0.05 + 0.012 * grp, 0.05) * 0.05 * (1 + grp * 0.5)   # fuller nostril wings
    H += _g(u, v, 0, 0.545, 0.17, 0.045 + 0.008 * grp) * (0.03 + 0.03 * grp) + _g(u, v, 0, 0.645, 0.15, 0.05 + 0.008 * grp) * ((0.08 if fem else 0.06) + 0.035 * grp)   # lips
    H -= _g(u, v, 0, 0.598, 0.2, 0.012) * 0.09                       # mouth groove
    H += _g(u, v, 0, 0.80, 0.16, 0.09) * 0.09 - _g(u, v, 0, 0.73, 0.14, 0.03) * 0.04   # chin
    k = N / 2.0; dv, du = np.gradient(H); n = np.dstack([-du * k * 1.7, -dv * k * 1.7, np.ones_like(H)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
    L = np.array([-0.42, -0.55, 0.72]); L /= np.linalg.norm(L); diff = np.clip(n @ L, 0, 1)
    sh = 0.36 + 0.07 * grp + 0.82 * diff; ao = 1 - np.clip((_blur(H * 0.5 + 0.5, N * 0.02) - (H * 0.5 + 0.5)) * 5, 0, 0.35)
    rim = 0.80 + 0.20 * np.clip(np.sqrt(np.clip(1 - r2, 0, 1)) * 3, 0, 1)
    sh = sh * ao * rim
    col = np.array(sk, float)[None, None, :] * sh[..., None]
    warm = np.array([1.06, 0.86, 0.82])
    wmask = np.clip(_g(u, v, 0, 0.32, 0.12, 0.10) * 0.6 + (_g(u, v, -0.5, 0.28, 0.14, 0.12) + _g(u, v, 0.5, 0.28, 0.14, 0.12)) * (0.55 if blush else 0.28), 0, 1)
    col = col * (1 + (warm - 1) * wmask[..., None])
    rs = np.random.RandomState(seed + 3); col *= (1 + rs.normal(0, 0.018, (N, N)))[..., None]
    return np.clip(col, 0, 255), inside, (u, v, H)
def _arr_img(col, inside):
    al = np.where(inside, 255, 0).astype('uint8'); return Image.fromarray(np.dstack([col.astype('uint8'), al]), 'RGBA')
def draw_face(skin555, style, seed=0):
    R = random.Random(seed * 131 + 7); FN = 64; N = FN * 6
    sidx = SKIN.index(skin555) if skin555 in SKIN else 0; grp = (0, 0, 1, 1, 2, 2, 3, 3)[sidx]
    fem = style in ('woman', 'glam'); sk = from555(skin555); lo = shade_rgb(sk, 0.62); dk = shade_rgb(sk, 0.38)
    X = lambda u: (u + 1) / 2 * N
    Y = lambda v: (v + 1) / 2 * N
    base_sk = sk; lucha = style == 'luchador'
    if lucha: base_sk = (196, 30, 44)
    col, inside, (uu, vv, H) = _render_base(base_sk, N, fem, seed, blush=fem, grp=grp)
    im = _arr_img(col, inside)
    if lucha:
        scol, _, _ = _render_base(sk, N, fem, seed, grp=grp)
        hole = Image.new('L', (N, N), 0); hd = ImageDraw.Draw(hole)
        for sg in (-1, 1): hd.ellipse((X(sg * .38 - .17), Y(-.14 - .105), X(sg * .38 + .17), Y(-.14 + .105)), fill=255)
        hd.ellipse((X(-.2), Y(.52), X(.2), Y(.72)), fill=255); hole = hole.filter(ImageFilter.GaussianBlur(N * 0.004))
        im = Image.composite(_arr_img(scol, inside), im, hole)
        def gold(d):
            d.polygon([(X(0), Y(-.96)), (X(.14), Y(-.2)), (X(0), Y(-.3)), (X(-.14), Y(-.2))], fill=(236, 196, 40, 255))
            for sg in (-1, 1):
                d.line([(X(sg * .38 - .2), Y(-.14 - .1)), (X(sg * .38 + .2), Y(-.14 - .13)), (X(sg * .38 + .19), Y(-.14 + .12)), (X(sg * .38 - .19), Y(-.14 + .11)), (X(sg * .38 - .2), Y(-.14 - .1))], fill=(236, 196, 40, 255), width=int(N * .018))
            d.ellipse((X(-.22), Y(.5), X(.22), Y(.74)), outline=(236, 196, 40, 255), width=int(N * .018))
        im = _ov(im, gold)
    hairc = ((74, 50, 34), (58, 40, 28), (34, 24, 20), (22, 16, 14))[grp]
    skull = style == 'skull'
    if skull:
        sc, _, _ = _render_base((232, 230, 218), N, False, seed)
        m = Image.new('L', (N, N), 0); ImageDraw.Draw(m).ellipse((X(-.74), Y(-.86), X(.74), Y(.55)), fill=255); m = m.filter(ImageFilter.GaussianBlur(N * .006))
        im = Image.composite(_arr_img(sc, inside), im, m)
    # ---- beards / stubble go under the mouth
    def beard_layer(kind):
        bm = np.zeros((N, N)); au = np.abs(uu)
        if kind == 'stubble': bm = ((vv > 0.28) | ((vv > 0.1) & (au > 0.55))) * 1.0; bm *= (np.random.RandomState(seed).rand(N, N) < 0.42)
        if kind == 'beard':
            bm = ((vv > 0.44) | ((vv > 0.24) & (au > 0.5)) | (_g(uu, vv, 0, .5, .3, .07) > .45)) * 1.0
            bm *= 1 - ((_g(uu, vv, 0, .62, .17, .06)) > .5)
        if kind == 'goatee':
            bm = ((vv > .64) & (au < .26)) * 1.0 + (_g(uu, vv, 0, .5, .26, .045) > .45) + (_g(uu, vv, 0, .62, .08, .12) > .45)
        bm = np.clip(bm, 0, 1) * inside
        if kind == 'stubble': bm = _blur(bm, N * 0.004) * 0.75
        else: bm = _blur(bm, N * 0.012) * np.where(bm > 0, 1, 1)
        tx = 0.82 + 0.18 * np.random.RandomState(seed + 9).rand(N, N)
        bc = np.array((34, 24, 18), float)[None, None, :] * tx[..., None] * (0.55 + 0.6 * np.clip(H * 0.5 + 0.5, 0, 1))[..., None]
        A = (bm * (200 if kind == 'stubble' else 245)).astype('uint8')
        return Image.fromarray(np.dstack([np.clip(bc, 0, 255).astype('uint8'), A]), 'RGBA')
    if style in ('stubble', 'eyepatch'): im = Image.alpha_composite(im, beard_layer('stubble'))
    if style in ('beard', 'goatee'): im = Image.alpha_composite(im, beard_layer(style))
    ey = -0.14
    # ---- eyes
    def eyes(d):
        for sg in (-1, 1):
            cx = sg * 0.38; ew = 0.19; eh = 0.076 if not fem else 0.084
            pts = []
            for t in np.linspace(-1, 1, 24): pts.append((X(cx + t * ew), Y(ey - eh * (1 - t * t) ** 0.8 * (1.0 if sg * t > -0.2 else 0.85) + 0.012 * t * sg * -1)))
            for t in np.linspace(1, -1, 24): pts.append((X(cx + t * ew), Y(ey + eh * 0.72 * (1 - t * t) ** 0.8)))
            d.polygon(pts, fill=(238, 232, 224, 255))
    im = _ov(im, lambda d: [d.ellipse((X(sg * .38 - .2), Y(ey - .1), X(sg * .38 + .2), Y(ey + .07)), fill=dk + (75,)) for sg in (-1, 1)], blur=N * 0.012)
    if not skull and style not in ('shades',):
        L = Image.new('RGBA', (N, N), (0, 0, 0, 0)); eyes(ImageDraw.Draw(L)); em = L.split()[3]
        im = Image.alpha_composite(im, L)
        irc = [[(66, 96, 150), (92, 62, 34), (62, 112, 84), (74, 56, 40)], [(92, 62, 34), (74, 56, 40), (62, 112, 84), (92, 62, 34)], [(74, 50, 30), (60, 40, 26), (74, 50, 30), (60, 40, 26)], [(56, 36, 22), (48, 32, 20), (56, 36, 22), (48, 32, 20)]][grp][seed % 4]
        def iris(d):
            for sg in (-1, 1):
                cx = sg * 0.38 - sg * 0.012; r = 0.082
                d.ellipse((X(cx - r), Y(ey - r), X(cx + r), Y(ey + r)), fill=shade_rgb(irc, 0.55) + (255,))
                d.ellipse((X(cx - r * .82), Y(ey - r * .82), X(cx + r * .82), Y(ey + r * .82)), fill=irc + (255,))
                d.ellipse((X(cx - r * .5), Y(ey - r * .5 + .004), X(cx + r * .5), Y(ey + r * .5 + .004)), fill=shade_rgb(irc, 1.25) + (255,))
                d.ellipse((X(cx - r * .4), Y(ey - r * .4), X(cx + r * .4), Y(ey + r * .4)), fill=(10, 8, 10, 255))
        L2 = Image.new('RGBA', (N, N), (0, 0, 0, 0)); iris(ImageDraw.Draw(L2)); L2.putalpha(ImageChops.multiply(L2.split()[3], em)); im = Image.alpha_composite(im, L2)
        def lids(d):
            for sg in (-1, 1):
                cx = sg * 0.38; ew = 0.19; eh = 0.076 if not fem else 0.084; lw = int(N * (0.022 if fem else 0.014))
                up = [(X(cx + t * ew), Y(ey - eh * (1 - t * t) ** 0.8 * (1.0 if sg * t > -0.2 else 0.85) + 0.012 * t * sg * -1)) for t in np.linspace(-1, 1, 24)]
                d.line(up, fill=(28, 20, 18, 255), width=lw, joint='curve')
                lowr = [(X(cx + t * ew), Y(ey + eh * 0.72 * (1 - t * t) ** 0.8)) for t in np.linspace(-1, 1, 24)]
                d.line(lowr, fill=dk + (120,), width=max(2, lw // 2))
                crease = [(X(cx + t * ew * 1.02), Y(ey - eh * 1.75 * (1 - t * t) ** 0.7)) for t in np.linspace(-.9, .9, 20)]
                d.line(crease, fill=dk + (95,), width=max(2, lw // 2))
                if fem: d.line([(X(cx + sg * ew), Y(ey - .003)), (X(cx + sg * (ew + .045)), Y(ey - .03))], fill=(24, 16, 16, 255), width=lw)
        im = _ov(im, lids)
        if style == 'glam': im = _ov(im, lambda d: [d.ellipse((X(sg * .38 - .19), Y(ey - .12), X(sg * .38 + .19), Y(ey - .02)), fill=(118, 66, 176, 110)) for sg in (-1, 1)], blur=N * 0.01)
    # ---- brows: individual hairs
    def brows(d):
        for sg in (-1, 1):
            n = 70 if not fem else 46; hw = 0.052 if not fem else 0.028
            for i in range(n):
                t = R.random(); x = sg * (0.14 + 0.5 * t); arch = -0.30 - 0.05 * np.sin(t * np.pi) * (1.4 if fem else 0.8) + 0.05 * t
                w = hw * (1 - 0.55 * t) * R.uniform(.4, 1.0); y = arch + R.uniform(-w, w)
                ang = -sg * 0.15 + R.uniform(-.2, .2); dx = sg * 0.05 * np.cos(ang); dy = -0.012 * np.sin(ang) - 0.004
                c = shade_rgb(hairc, R.uniform(.8, 1.25)); d.line([(X(x), Y(y)), (X(x + dx), Y(y + dy))], fill=c + (225,), width=max(2, int(N * 0.007)))
    if not skull: im = _ov(im, brows, blur=N * 0.0015)
    # ---- nostrils + nose shadow
    im = _ov(im, lambda d: [d.ellipse((X(sg * .085 - .045), Y(.355 - .02), X(sg * .085 + .045), Y(.355 + .028)), fill=dk + (215,)) for sg in (-1, 1)] if not skull else None, blur=N * 0.003)
    if skull:
        def sk_(d):
            for sg in (-1, 1): d.ellipse((X(sg * .37 - .17), Y(ey - .12), X(sg * .37 + .17), Y(ey + .13)), fill=(10, 8, 10, 255))
            d.polygon([(X(0), Y(.14)), (X(-.07), Y(.34)), (X(0), Y(.3)), (X(.07), Y(.34))], fill=(14, 12, 14, 255))
            for k in range(8):
                x0 = -.32 + k * .08; d.rectangle((X(x0), Y(.56), X(x0 + .065), Y(.78)), fill=(236, 232, 218, 255) if k % 2 else (14, 12, 14, 255), outline=(14, 12, 14, 255))
        im = _ov(im, sk_, blur=N * 0.002)
    # ---- mouth
    else:
        my = 0.598; mw = (0.17 if not fem else 0.15) * (1 + 0.07 * grp)
        lipc = shade_rgb(tuple(int(sk[i] * 0.6 + (150, 66, 70)[i] * 0.4) for i in range(3)), 0.95)
        if fem: lipc = tuple(int(sk[i] * 0.45 + (196, 70, 88)[i] * 0.55) for i in range(3))
        if style == 'glam': lipc = (178, 24, 62)
        def lips(d):
            up = [(X(-mw), Y(my)), (X(-mw * .5), Y(my - .03)), (X(-mw * .16), Y(my - .042)), (X(0), Y(my - .026)), (X(mw * .16), Y(my - .042)), (X(mw * .5), Y(my - .03)), (X(mw), Y(my)), (X(0), Y(my + .004))]
            d.polygon(up, fill=shade_rgb(lipc, 0.85) + (255,))
            lowh = (0.062 if not fem else 0.074) * (1 + 0.16 * grp)
            lw_ = [(X(-mw), Y(my)), (X(0), Y(my + .004)), (X(mw), Y(my)), (X(mw * .7), Y(my + lowh * .85)), (X(0), Y(my + lowh)), (X(-mw * .7), Y(my + lowh * .85))]
            d.polygon(lw_, fill=shade_rgb(lipc, 1.1) + (255,))
            d.ellipse((X(-mw * .35), Y(my + .012), X(mw * .35), Y(my + lowh * .5)), fill=shade_rgb(lipc, 1.35) + (150,))
            d.line([(X(-mw * 1.03), Y(my - .004)), (X(0), Y(my + .006)), (X(mw * 1.03), Y(my - .004))], fill=(56, 18, 22, 255), width=int(N * .011))
            d.line([(X(-mw * 1.03), Y(my - .004)), (X(-mw * 1.1), Y(my - .018))], fill=dk + (170,), width=int(N * .008)); d.line([(X(mw * 1.03), Y(my - .004)), (X(mw * 1.1), Y(my - .018))], fill=dk + (170,), width=int(N * .008))
        im = _ov(im, lips, blur=N * 0.002)
        im = _ov(im, lambda d: d.ellipse((X(-.1), Y(my + .09), X(.1), Y(my + .14)), fill=dk + (45,)), blur=N * 0.012)
    # ---- the rest of the styles
    if style == 'scar':
        def sc(d):
            d.line([(X(.5), Y(-.5)), (X(.6), Y(-.2)), (X(.52), Y(.2))], fill=(158, 70, 66, 255), width=int(N * .02)); d.line([(X(.49), Y(-.5)), (X(.59), Y(-.2)), (X(.51), Y(.2))], fill=(236, 190, 180, 160), width=int(N * .007))
            for k in range(5): yy_ = -.4 + k * .1; d.line([(X(.55 + (.01 * k)), Y(yy_ - .02)), (X(.68), Y(yy_ + .01))], fill=(150, 70, 66, 200), width=int(N * .008))
        im = _ov(im, sc, blur=N * 0.002)
    if style == 'warpaint':
        def wp(d):
            for sg in (-1, 1):
                for k, c in enumerate(((204, 26, 26), (242, 242, 242), (204, 26, 26))): d.line([(X(sg * .12), Y(.0 + k * .13)), (X(sg * .78), Y(.1 + k * .13))], fill=c + (235,), width=int(N * .05))
            d.rectangle((X(-.7), Y(ey - .07), X(.7), Y(ey + .05)), fill=(14, 14, 20, 150))
        im = _ov(im, wp, blur=N * 0.003)
    if style == 'eyepatch':
        def ep(d):
            d.line([(X(-.8), Y(-.45)), (X(.8), Y(-.55))], fill=(18, 18, 20, 255), width=int(N * .02)); d.ellipse((X(-.38 - .17), Y(ey - .13), X(-.38 + .17), Y(ey + .14)), fill=(20, 20, 22, 255))
        im = _ov(im, ep, blur=N * 0.002)
    if style == 'shades':
        def shd(d):
            for sg in (-1, 1):
                d.rounded_rectangle((X(sg * .4 - .22), Y(ey - .09), X(sg * .4 + .22), Y(ey + .14)), radius=int(N * .05), fill=(12, 12, 16, 255)); d.line([(X(sg * .4 - .16), Y(ey - .04)), (X(sg * .4 - .05), Y(ey - .05))], fill=(130, 140, 190, 255), width=int(N * .014))
            d.line([(X(-.18), Y(ey)), (X(.18), Y(ey))], fill=(12, 12, 16, 255), width=int(N * .018))
        im = _ov(im, shd, blur=N * 0.002)
    # fade the alpha at the oval edge
    return to555(down(im, FN, FN))

# ------------------------------------------------------------------ clothing (32x32 indexed+shade): idx<<5 | shade(0..31)
# palette indices: 0 clear 1 base 2 accent 3 dark 4 white 5 black 6 gold 7 skin(clear)
PAL = {1: (200, 40, 40), 2: (240, 200, 40), 3: (40, 40, 60), 4: (240, 240, 240), 5: (18, 18, 20), 6: (230, 190, 60)}
def idx_img(draw_fn, w=32, h=32):
    im = Image.new('P', (w * S, h * S), 0); palette = [0] * 768
    for k, c in PAL.items(): palette[k * 3:k * 3 + 3] = list(c)
    im.putpalette(palette); d = ImageDraw.Draw(im); draw_fn(d, w * S, h * S); return im
def idx_pack(im, w=32, h=32, shade_fn=None):
    big = im.load(); out = []
    for y in range(h):
        for x in range(w):
            votes = {}
            for yy in range(S):
                for xx in range(S): v = big[x * S + xx, y * S + yy]; votes[v] = votes.get(v, 0) + 1
            v = max(votes, key=votes.get); a = votes.get(0, 0)
            if v == 0 or a > S * S * 0.5 or v == 7: out.append(0); continue
            sh = shade_fn(x, y, w, h) if shade_fn else 24
            out.append((v << 5) | max(8, min(31, int(sh))))
    return out
def shirt_shade(x, y, w, h):
    t = abs(x - w / 2) / (w / 2); return 28 - 9 * t * t - (3 if y > h - 6 else 0) + (2 if y < 6 else 0) + ((x * 7 + y * 3) % 3 == 0) * 1
SHIRTS = []
def S_(fn): SHIRTS.append(fn); return fn
def tee(d, W, H, collar=True):
    d.rectangle((0, 0, W, H), fill=1)
    if collar: d.polygon([(W * 0.38, 0), (W * 0.62, 0), (W * 0.5, H * 0.16)], fill=0); d.line((W * 0.38, 0, W * 0.5, H * 0.16, W * 0.62, 0), fill=3, width=S)
S_(lambda d, W, H: (tee(d, W, H)))
S_(lambda d, W, H: (tee(d, W, H), d.ellipse((W * 0.3, H * 0.25, W * 0.7, H * 0.7), fill=2), d.ellipse((W * 0.36, H * 0.32, W * 0.64, H * 0.63), fill=5), d.text((W * 0.43, H * 0.35), 'N', font=font(H * 0.3), fill=4)))
S_(lambda d, W, H: (tee(d, W, H), d.rectangle((0, H * 0.35, W, H * 0.5), fill=2), d.rectangle((0, H * 0.52, W, H * 0.56), fill=4)))
S_(lambda d, W, H: (tee(d, W, H), d.rectangle((W * 0.12, 0, W * 0.2, H), fill=4), d.rectangle((W * 0.8, 0, W * 0.88, H), fill=4), d.text((W * 0.3, H * 0.28), '69', font=font(H * 0.42), fill=2)))
S_(lambda d, W, H: (d.rectangle((W * 0.12, 0, W * 0.88, H), fill=1), d.polygon([(W * 0.3, 0), (W * 0.7, 0), (W * 0.5, H * 0.25)], fill=0), d.rectangle((W * 0.12, 0, W * 0.2, H), fill=0), d.rectangle((W * 0.8, 0, W * 0.88, H), fill=0)))
S_(lambda d, W, H: (d.rectangle((0, 0, W, H), fill=5), d.polygon([(W * 0.3, 0), (W * 0.7, 0), (W * 0.5, H * 0.7)], fill=0), [d.ellipse((W * (0.08 + 0.1 * k), H * 0.1 + 0.0, W * (0.12 + 0.1 * k), H * 0.14), fill=6) for k in range(2)], d.line((W * 0.3, 0, W * 0.5, H * 0.7, W * 0.7, 0), fill=6, width=S), [d.ellipse((W * 0.8 + k * 0, H * (0.2 + 0.2 * k), W * 0.84, H * (0.24 + 0.2 * k)), fill=6) for k in range(3)]))
S_(lambda d, W, H: (tee(d, W, H), [d.polygon([(W * k / 8, H), (W * (k + 0.5) / 8, H * 0.7), (W * (k + 1) / 8, H)], fill=2 if k % 2 else 6) for k in range(8)]))
S_(lambda d, W, H: (tee(d, W, H), d.polygon([(W * 0.5, H * 0.2), (W * 0.58, H * 0.42), (W * 0.82, H * 0.42), (W * 0.62, H * 0.56), (W * 0.7, H * 0.8), (W * 0.5, H * 0.65), (W * 0.3, H * 0.8), (W * 0.38, H * 0.56), (W * 0.18, H * 0.42), (W * 0.42, H * 0.42)], fill=2)))
S_(lambda d, W, H: (d.rectangle((0, 0, W, H * 0.62), fill=1), d.polygon([(W * 0.35, 0), (W * 0.65, 0), (W * 0.5, H * 0.18)], fill=0), d.rectangle((0, H * 0.58, W, H * 0.62), fill=2)))      # crop top
def _bikini(d, W, H):
    d.rectangle((0, 0, W, H * 0.44), fill=1)
    d.rectangle((W * 0.47, 0, W * 0.53, H * 0.2), fill=0)               # gap between the cups at the top
    d.polygon([(W * 0.0, 0), (W * 0.12, 0), (W * 0.05, H * 0.44)], fill=0); d.polygon([(W * 1.0, 0), (W * 0.88, 0), (W * 0.95, H * 0.44)], fill=0)
    d.rectangle((0, H * 0.4, W, H * 0.46), fill=2)                       # band under the bust
S_(_bikini)
S_(lambda d, W, H: (tee(d, W, H), d.line((W * 0.15, 0, W * 0.85, H), fill=5, width=3 * S), d.line((W * 0.85, 0, W * 0.15, H), fill=5, width=3 * S)))                        # X straps
S_(lambda d, W, H: (tee(d, W, H), [d.ellipse((W * 0.2 + k * W * 0.15, H * 0.2 + (k % 2) * H * 0.28, W * 0.3 + k * W * 0.15, H * 0.3 + (k % 2) * H * 0.28), fill=2) for k in range(4)]))   # dots
S_(lambda d, W, H: (tee(d, W, H), d.ellipse((W * 0.3, H * 0.2, W * 0.7, H * 0.62), fill=4), d.ellipse((W * 0.38, H * 0.3, W * 0.47, H * 0.4), fill=5), d.ellipse((W * 0.53, H * 0.3, W * 0.62, H * 0.4), fill=5), d.rectangle((W * 0.42, H * 0.5, W * 0.58, H * 0.57), fill=5)))  # skull
S_(lambda d, W, H: (tee(d, W, H), d.rectangle((W * 0.2, H * 0.3, W * 0.8, H * 0.38), fill=4), d.rectangle((W * 0.2, H * 0.44, W * 0.8, H * 0.52), fill=2), d.rectangle((W * 0.2, H * 0.58, W * 0.8, H * 0.66), fill=4)))
S_(lambda d, W, H: (d.rectangle((0, 0, W, H), fill=3), d.polygon([(W * 0.3, 0), (W * 0.7, 0), (W * 0.5, H * 0.22)], fill=0), d.rectangle((0, 0, W * 0.5, H), fill=1), d.polygon([(W * 0.3, 0), (W * 0.5, 0), (W * 0.5, H * 0.22)], fill=0), d.text((W * 0.55, H * 0.3), 'W', font=font(H * 0.4), fill=2)))
def trunk_shade(x, y, w, h): t = abs(x - w / 2) / (w / 2); return 28 - 8 * t * t - (y / h) * 4 + ((x + y) % 4 == 0)
TRUNKS = []
def T_(fn): TRUNKS.append(fn); return fn
def tr_base(d, W, H): d.rectangle((0, 0, W, H), fill=1); d.rectangle((0, 0, W, H * 0.12), fill=5)
T_(lambda d, W, H: (tr_base(d, W, H),))
T_(lambda d, W, H: (tr_base(d, W, H), d.rectangle((W * 0.14, H * 0.12, W * 0.22, H), fill=2), d.rectangle((W * 0.78, H * 0.12, W * 0.86, H), fill=2), d.rectangle((W * 0.45, H * 0.12, W * 0.55, H), fill=2)))
T_(lambda d, W, H: (tr_base(d, W, H), [d.polygon([(W * k / 6, H), (W * (k + 0.5) / 6, H * 0.6), (W * (k + 1) / 6, H)], fill=2 if k % 2 else 6) for k in range(6)]))
T_(lambda d, W, H: (tr_base(d, W, H), d.polygon([(W * 0.5, H * 0.3), (W * 0.58, H * 0.52), (W * 0.82, H * 0.52), (W * 0.62, H * 0.66), (W * 0.7, H * 0.9), (W * 0.5, H * 0.75), (W * 0.3, H * 0.9), (W * 0.38, H * 0.66), (W * 0.18, H * 0.52), (W * 0.42, H * 0.52)], fill=2)))
T_(lambda d, W, H: (tr_base(d, W, H), [d.rectangle((W * (k % 4) / 4, H * (0.12 + (k // 4) * 0.22), W * ((k % 4) + 1) / 4, H * (0.12 + ((k // 4) + 1) * 0.22)), fill=4 if (k + k // 4) % 2 else 5) for k in range(16) if H * (0.12 + (k // 4) * 0.22) < H]))
T_(lambda d, W, H: (tr_base(d, W, H), d.rectangle((0, H * 0.7, W, H), fill=2), d.rectangle((0, H * 0.66, W, H * 0.7), fill=4)))
T_(lambda d, W, H: (tr_base(d, W, H), d.ellipse((W * 0.3, H * 0.28, W * 0.7, H * 0.78), fill=4), d.text((W * 0.42, H * 0.34), 'N', font=font(H * 0.38), fill=5)))
T_(lambda d, W, H: (tr_base(d, W, H), d.rectangle((0, H * 0.12, W * 0.5, H), fill=3)))
T_(lambda d, W, H: (tr_base(d, W, H), [d.line((W * k / 5 - W * 0.2, H * 0.12, W * k / 5 + W * 0.1, H), fill=2, width=2 * S) for k in range(1, 7)]))
T_(lambda d, W, H: (tr_base(d, W, H), d.rectangle((0, H * 0.12, W, H * 0.22), fill=6), d.rectangle((0, H * 0.82, W, H), fill=6)))
T_(lambda d, W, H: (tr_base(d, W, H), d.rectangle((W * 0.3, H * 0.12, W * 0.7, H), fill=3), d.text((W * 0.34, H * 0.32), '69', font=font(H * 0.34), fill=2)))
T_(lambda d, W, H: (tr_base(d, W, H), [d.ellipse((W * (0.12 + 0.2 * k), H * (0.35 + 0.22 * (k % 2)), W * (0.24 + 0.2 * k), H * (0.5 + 0.22 * (k % 2))), fill=4) for k in range(4)]))

# ------------------------------------------------------------------ fans (RGB555, 28 x 40)
SIGNS = ['HELLO MOM', 'GO IRON', 'NOTAREAL', 'BRING IT', 'WE LOVE LADY ON', 'TLC!', 'STEVE', 'VANE RULES', 'SQUID', 'REBECCA', 'MOONLIGHT HOLLER', 'WHAT?']
def draw_fan(i):
    R = random.Random(i * 977 + 3); w, h = 28, 40; W, H = w * S, h * S
    im = Image.new('RGBA', (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    sk = from555(SKIN[R.randrange(8)]); hc = from555(HAIR[R.randrange(8)]); sh = tuple(R.choice([40, 90, 150, 200, 230]) if k == 0 else R.choice([30, 80, 140, 200]) for k in range(3))
    sh = R.choice([(190, 40, 40), (40, 70, 170), (30, 30, 36), (230, 230, 230), (230, 200, 40), (40, 150, 70), (150, 60, 160)])
    cx = W / 2
    d.rounded_rectangle((cx - W * 0.38, H * 0.5, cx + W * 0.38, H), radius=int(W * 0.18), fill=sh + (255,))            # torso
    d.rectangle((cx - W * 0.08, H * 0.4, cx + W * 0.08, H * 0.52), fill=shade_rgb(sk, 0.85) + (255,))                    # neck
    arms_up = i % 3 != 0
    if arms_up:
        for s in (-1, 1):
            d.line((cx + s * W * 0.34, H * 0.56, cx + s * W * 0.44, H * 0.28, cx + s * W * 0.4, H * 0.08), fill=sk + (255,), width=int(W * 0.12)); d.ellipse((cx + s * W * 0.4 - W * 0.08, H * 0.03, cx + s * W * 0.4 + W * 0.08, H * 0.14), fill=sk + (255,))
    grad_ellipse(d, (cx - W * 0.2, H * 0.14, cx + W * 0.2, H * 0.48), shade_rgb(sk, 1.1), shade_rgb(sk, 0.75))
    d.pieslice((cx - W * 0.22, H * 0.11, cx + W * 0.22, H * 0.4), 180, 360, fill=hc + (255,))
    if i % 4 == 1: d.rectangle((cx - W * 0.2, H * 0.13, cx + W * 0.2, H * 0.2), fill=hc + (255,))
    for s in (-1, 1): d.ellipse((cx + s * W * 0.08 - W * 0.03, H * 0.29, cx + s * W * 0.08 + W * 0.03, H * 0.33), fill=(20, 16, 18, 255))
    d.arc((cx - W * 0.08, H * 0.36, cx + W * 0.08, H * 0.44), 20, 160, fill=(110, 40, 40, 255), width=S) if i % 2 == 0 else d.ellipse((cx - W * 0.05, H * 0.37, cx + W * 0.05, H * 0.43), fill=(70, 20, 24, 255))
    if i % 3 == 1:
        txt = SIGNS[i % len(SIGNS)]; sw, shh = int(W * 1.0), int(H * 0.34)
        d.rectangle((cx - sw / 2, H * 0.52, cx + sw / 2, H * 0.52 + shh), fill=(240, 236, 200, 255), outline=(60, 50, 40, 255), width=S)
        f = font(shh * 0.46)
        words = txt.split(); line = ' '.join(words) if len(words) < 2 else words[0] + '\n' + ' '.join(words[1:])
        d.multiline_text((cx - sw / 2 + S * 3, H * 0.52 + S), line, font=f if len(words) < 2 else font(shh * 0.36), fill=(200, 30, 30, 255) if i % 2 else (20, 40, 150, 255), spacing=0)
    out = down(im, w, h); return to555(out), w, h

# ------------------------------------------------------------------ arena
def noise_crowd(w, h, seed):
    R = random.Random(seed); W, H = w * 2, h * 2
    im = Image.new('RGB', (W, H), (10, 8, 14)); d = ImageDraw.Draw(im)
    for row in range(14):
        y = H * (0.06 + row * 0.07); sc = 0.6 + row * 0.035
        for k in range(int(W / (7 * sc))):
            x = k * 7 * sc + R.uniform(-2, 2) + (row % 2) * 3
            sk = from555(SKIN[R.randrange(8)]); sh = R.choice([(190, 40, 40), (40, 70, 170), (30, 30, 36), (210, 210, 210), (220, 190, 40), (40, 140, 70), (150, 60, 160)]); f = 0.35 + row * 0.04
            d.ellipse((x - 3.3 * sc, y + 6 * sc, x + 3.3 * sc, y + 16 * sc), fill=shade_rgb(sh, f)); d.ellipse((x - 2.3 * sc, y, x + 2.3 * sc, y + 5 * sc), fill=shade_rgb(sk, f + 0.1))
            if R.random() < 0.3: d.line((x + 3 * sc, y + 8 * sc, x + 4 * sc, y - 1 * sc), fill=shade_rgb(sk, f + 0.1), width=2)
    for _ in range(40):
        x = R.randrange(W); y = R.randrange(H); d.rectangle((x, y, x + 6, y + 4), fill=R.choice([(230, 230, 200), (230, 60, 60), (60, 200, 90)]))
    im = im.filter(ImageFilter.GaussianBlur(0.6)); return im.resize((w, h), Image.LANCZOS)
def make_tron(w=160, h=64):
    W, H = w * S, h * S; im = Image.new('RGB', (W, H), (8, 8, 12)); d = ImageDraw.Draw(im)
    d.rectangle((0, 0, W, H), fill=(26, 26, 34)); d.rectangle((W * 0.02, H * 0.05, W * 0.98, H * 0.95), fill=(6, 6, 10))
    sc = Image.new('RGB', (W, H), (0, 0, 0)); sd = ImageDraw.Draw(sc)
    for y in range(int(H * 0.08), int(H * 0.92)):
        t = (y - H * 0.08) / (H * 0.84); sd.line((W * 0.04, y, W * 0.96, y), fill=(int(120 - 80 * t) if t < 0.5 else int(40 + 140 * (t - 0.5)), int(10 + 30 * t), int(40 + 150 * (1 - t))))
    for k in range(30):
        x = W * (0.06 + k * 0.03); sd.line((x, H * 0.08, x + W * 0.12, H * 0.92), fill=(255, 140, 40), width=2 * S)
    sc = sc.filter(ImageFilter.GaussianBlur(S * 2)); im.paste(sc.crop((int(W * 0.04), int(H * 0.08), int(W * 0.96), int(H * 0.92))), (int(W * 0.04), int(H * 0.08)))
    d = ImageDraw.Draw(im); f = font(H * 0.34)
    for dx, col in ((S * 3, (0, 0, 0)), (0, (250, 240, 200))): d.text((W * 0.5 + dx, H * 0.5 + dx), 'NOTAREAL', font=f, fill=col, anchor='mm')
    d.text((W * 0.5, H * 0.74), 'SQUARED CIRCLE ICONS', font=font(H * 0.12), fill=(230, 60, 40), anchor='mm')
    return down(im, w, h)
def make_apron(w=128, h=32):          # indexed: 1 ring colour, 2 apron colour, 3 dark, 4 white, 5 black
    def fn(d, W, H):
        d.rectangle((0, 0, W, H), fill=2); d.rectangle((0, 0, W, H * 0.12), fill=1); d.rectangle((0, H * 0.88, W, H), fill=1)
        for k in range(0, 128, 32): d.rectangle((W * k / 128, H * 0.12, W * (k + 1.5) / 128, H * 0.88), fill=3)
        d.text((W * 0.5, H * 0.52), 'NOTAREAL', font=font(H * 0.5), fill=4, anchor='mm')
    return idx_pack(idx_img(fn, w, h), w, h, lambda x, y, w_, h_: 26 - (y / h_) * 6)
def make_mat(w=64, h=64):
    def fn(d, W, H):
        d.rectangle((0, 0, W, H), fill=2); d.rectangle((0, 0, W, H * 0.07), fill=1); d.rectangle((0, H * 0.93, W, H), fill=1); d.rectangle((0, 0, W * 0.07, H), fill=1); d.rectangle((W * 0.93, 0, W, H), fill=1)
        d.polygon([(W * 0.5, H * 0.12), (W * 0.88, H * 0.5), (W * 0.5, H * 0.88), (W * 0.12, H * 0.5)], fill=1); d.polygon([(W * 0.5, H * 0.22), (W * 0.78, H * 0.5), (W * 0.5, H * 0.78), (W * 0.22, H * 0.5)], fill=2)
        d.text((W * 0.5, H * 0.5), 'N', font=font(H * 0.34), fill=4, anchor='mm')
    return idx_pack(idx_img(fn, w, h), w, h, lambda x, y, w_, h_: 26 + ((x * 3 + y * 5) % 7 == 0) * 2 - ((x + y) % 2) * 1)
def make_ramp(w=32, h=64):
    im = Image.new('RGB', (w * S, h * S), (60, 60, 66)); d = ImageDraw.Draw(im)
    for y in range(0, h * S, 8 * S): d.rectangle((0, y, w * S, y + 4 * S), fill=(130, 130, 140)); d.rectangle((0, y + 4 * S, w * S, y + 8 * S), fill=(40, 40, 46))
    for x in (2, w - 3): d.rectangle((x * S, 0, (x + 1) * S, h * S), fill=(250, 220, 120))
    return down(im, w, h)

def pack_arr(name, data, ctype):
    lines = []; row = []
    for i, v in enumerate(data):
        row.append(str(v))
        if len(row) == 24: lines.append(','.join(row)); row = []
    if row: lines.append(','.join(row))
    return 'const %s %s[%d] = {\n%s\n};\n' % (ctype, name, len(data), ',\n'.join(lines))

def main():
    sheet = None
    if '--sheet' in sys.argv: sheet = sys.argv[sys.argv.index('--sheet') + 1]
    faces = []
    for s in range(8):
        for st in range(len(FACE_STYLES)): faces += draw_face(SKIN[s], FACE_STYLES[st], s * 12 + st)
    shirts = []; trunks = []
    for fn in SHIRTS: shirts += idx_pack(idx_img(fn), 32, 32, shirt_shade)
    for fn in TRUNKS: trunks += idx_pack(idx_img(fn), 32, 32, trunk_shade)
    fans = []; fw = fh = 0
    for i in range(12): px, fw, fh = draw_fan(i); fans += px
    crowd = to555(noise_crowd(96, 40, 5)); tron = to555(make_tron()); ramp = to555(make_ramp()); apron = make_apron(); mat = make_mat()
    c = '/* generated by ds/tools/wr64_assets.py - do not edit */\n#include "assets.h"\n'
    c += pack_arr('WR_FACES', faces, 'unsigned short') + pack_arr('WR_SHIRTS', shirts, 'unsigned char') + pack_arr('WR_TRUNKS', trunks, 'unsigned char')
    c += pack_arr('WR_FANS', fans, 'unsigned short') + pack_arr('WR_CROWD', crowd, 'unsigned short') + pack_arr('WR_TRON', tron, 'unsigned short')
    c += pack_arr('WR_RAMP', ramp, 'unsigned short') + pack_arr('WR_APRON', apron, 'unsigned char') + pack_arr('WR_MAT', mat, 'unsigned char')
    open(os.path.join(OUT, 'assets.c'), 'w').write(c)
    h = '/* generated by ds/tools/wr64_assets.py - do not edit */\n#ifndef WR_ASSETS_H\n#define WR_ASSETS_H\n'
    h += '#define WR_FACE_N 64\n#define WR_NFACE_STYLE %d\n#define WR_NSHIRT %d\n#define WR_NTRUNK %d\n#define WR_NFAN 12\n#define WR_FAN_W %d\n#define WR_FAN_H %d\n' % (len(FACE_STYLES), len(SHIRTS), len(TRUNKS), fw, fh)
    h += '#define WR_CROWD_W 96\n#define WR_CROWD_H 40\n#define WR_TRON_W 160\n#define WR_TRON_H 64\n#define WR_RAMP_W 32\n#define WR_RAMP_H 64\n#define WR_APRON_W 128\n#define WR_APRON_H 32\n#define WR_MAT_W 64\n#define WR_MAT_H 64\n'
    h += 'extern const unsigned short WR_FACES[%d], WR_FANS[%d], WR_CROWD[%d], WR_TRON[%d], WR_RAMP[%d];\nextern const unsigned char WR_SHIRTS[%d], WR_TRUNKS[%d], WR_APRON[%d], WR_MAT[%d];\n#endif\n' % (len(faces), len(fans), len(crowd), len(tron), len(ramp), len(shirts), len(trunks), len(apron), len(mat))
    open(os.path.join(OUT, 'assets.h'), 'w').write(h)
    print('faces', len(faces) // 4096, 'shirts', len(shirts) // 1024, 'trunks', len(trunks) // 1024, 'fans', len(fans) // (fw * fh), 'bytes', 2 * (len(faces) + len(fans) + len(crowd) + len(tron) + len(ramp)) + len(shirts) + len(trunks) + len(apron) + len(mat))
    if sheet:
        def dec(px, w, h, sc=3):
            im = Image.new('RGBA', (w, h)); p = im.load()
            for i, v in enumerate(px): p[i % w, i // w] = (from555(v) + (255,)) if v else (60, 90, 60, 255)
            return im.resize((w * sc, h * sc), Image.NEAREST)
        def decx(px, w, h, pal, sc=3):
            im = Image.new('RGBA', (w, h)); p = im.load()
            for i, v in enumerate(px):
                if v == 0: p[i % w, i // w] = (60, 90, 60, 255); continue
                col = pal[v >> 5]; f = (v & 31) / 28.0; p[i % w, i // w] = tuple(min(255, int(c * f)) for c in col) + (255,)
            return im.resize((w * sc, h * sc), Image.NEAREST)
        P2 = {1: (200, 40, 40), 2: (240, 200, 40), 3: (40, 40, 60), 4: (240, 240, 240), 5: (18, 18, 20), 6: (230, 190, 60), 7: (0, 0, 0)}
        sh = Image.new('RGB', (1500, 900), (30, 40, 30)); x = 0; y = 0
        for st in range(12):
            for s in (0, 3, 6): sh.paste(dec(faces[(s * 12 + st) * 4096:(s * 12 + st + 1) * 4096], 64, 64, 2), (st * 132 + 0, s // 3 * 132))
        for k in range(16): sh.paste(decx(shirts[k * 1024:(k + 1) * 1024], 32, 32, P2, 3), (k * 96, 330 if k < 15 else 330))
        for k in range(12): sh.paste(decx(trunks[k * 1024:(k + 1) * 1024], 32, 32, P2, 3), (k * 96, 440))
        for k in range(12): sh.paste(dec(fans[k * fw * fh:(k + 1) * fw * fh], fw, fh, 3), (k * 96, 560))
        sh.paste(dec(crowd, 96, 40, 2), (0, 700)); sh.paste(dec(tron, 160, 64, 2), (200, 690)); sh.paste(decx(apron, 128, 32, P2, 2), (540, 690)); sh.paste(decx(mat, 64, 64, P2, 2), (820, 690)); sh.paste(dec(ramp, 32, 64, 2), (960, 690))
        sh.save(sheet)
main()
