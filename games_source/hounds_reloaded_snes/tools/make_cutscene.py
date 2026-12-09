#!/usr/bin/env python3
"""25-frame pre-rendered 3D battle trailer shown between the ANBERNIC splash and the title.
A small offline ray tracer renders the game's own 3D world (Mode 7 ground textures from build/, the skyline
panoramas cut from the reference scenes, real 3D shaded crates/containers/barriers with sun shadows),
lit by muzzle flashes and explosions, with the user's character art as lit billboards, depth haze and bloom.
Every frame is then encoded as a 256x144 Mode 1 BG1 picture (8 palettes x 15 colours)."""
import os, sys, math, struct
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from sklearn.cluster import KMeans
sys.path.insert(0, os.path.dirname(__file__))
from gfxlib import tile_bytes, rgb15
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build'); ART = os.path.join(ROOT, 'assets', 'art'); PREV = os.path.join(B, 'preview')
src = open(os.path.join(os.path.dirname(__file__), 'make_art3d.py')).read()
exec(src[src.index('def figures'):src.index('def quantize_group')])   # figure cutter (user's sheets)
front = figures('soldiers_front.jpg'); back = figures('soldiers_back.jpg')
inf = figures('infected.jpg'); ali = figures('aliens.jpg', grid=(2, 2))
W, H = 256, 144
SS = 2                       # supersampling
RW, RH = W * SS, H * SS
rng = np.random.default_rng(7)
THEMES = ['checkpoint', 'subway', 'city', 'airbase', 'hive', 'alien']

# ------------------------------------------------------------------ world assets from the game build
def ground_texture(theme, room):
    chars = np.frombuffer(open(os.path.join(B, 'g3_%s_chr.bin' % theme), 'rb').read(), np.uint8).reshape(256, 8, 8)
    pal = np.frombuffer(open(os.path.join(B, 'g3_%s_pal.bin' % theme), 'rb').read(), '<u2')
    cols = np.stack([(pal & 31) * 255 / 31, ((pal >> 5) & 31) * 255 / 31, ((pal >> 10) & 31) * 255 / 31], -1)
    m = np.frombuffer(open(os.path.join(B, 'm3_room%d_map.bin' % room), 'rb').read(), np.uint8).reshape(128, 128)
    m = np.where((m >= 128) & (m < 192), m - 128, m)
    tex = chars[m].transpose(0, 2, 1, 3).reshape(1024, 1024)
    return cols[tex.astype(int) - 96]
def panorama(theme):
    chrb = open(os.path.join(B, 'bd_%s_chr.bin' % theme), 'rb').read()
    mp = np.frombuffer(open(os.path.join(B, 'bd_%s_map.bin' % theme), 'rb').read(), '<u2')[:1024].reshape(32, 32)
    pal = np.frombuffer(open(os.path.join(B, 'bd_%s_pal.bin' % theme), 'rb').read(), '<u2')
    cols = np.stack([(pal & 31) * 255 / 31, ((pal >> 5) & 31) * 255 / 31, ((pal >> 10) & 31) * 255 / 31], -1)
    img = np.zeros((72, 256, 3)); alpha = np.zeros((72, 256))
    for ty in range(9):
        for tx in range(32):
            v = int(mp[ty, tx]); t = v & 0x3FF; p = (v >> 10) & 7
            if t == 0: continue
            tb = chrb[t * 32:t * 32 + 32]
            for y in range(8):
                p0, p1, p2, p3 = tb[y * 2], tb[y * 2 + 1], tb[16 + y * 2], tb[16 + y * 2 + 1]
                for x in range(8):
                    b = 7 - x; c = ((p0 >> b) & 1) | (((p1 >> b) & 1) << 1) | (((p2 >> b) & 1) << 2) | (((p3 >> b) & 1) << 3)
                    if c: img[ty * 8 + y, tx * 8 + x] = cols[(p - 2) * 16 + c]; alpha[ty * 8 + y, tx * 8 + x] = 1
    return img, alpha
SKY = {'checkpoint': ((40, 48, 66), (150, 160, 176)), 'city': ((120, 96, 40), (230, 200, 120)), 'hive': ((24, 6, 30), (120, 50, 130)),
       'alien': ((8, 20, 30), (60, 120, 140)), 'airbase': ((120, 130, 150), (220, 226, 236)), 'subway': ((4, 6, 12), (30, 40, 60))}
HAZE = {'checkpoint': (150, 160, 180), 'city': (210, 180, 110), 'hive': (110, 40, 120), 'alien': (50, 110, 130), 'airbase': (220, 228, 240), 'subway': (30, 40, 60)}

def box_style(kind):
    return {'container': ((54, 110, 60), 'ribs'), 'crate': ((140, 82, 44), 'planks'), 'barrier': ((165, 166, 160), 'stripe'),
            'sandbag': ((178, 150, 96), 'bags'), 'wall': ((150, 70, 52), 'bricks'), 'pillar': ((90, 92, 96), 'plain')}[kind]
def boxes_from_room(room, scale=2):
    # the game's own collision rects become real 3D cover (texels: TD px x 2)
    src = open(os.path.join(B, 'td_rects.s')).read().split('td_rect_')[1:][room]
    vals = [list(map(int, l.strip()[4:].split(','))) for l in src.splitlines()[1:] if l.strip().startswith('.db')][1:]
    out = []
    for k, (x0, y0, x1, y1) in enumerate(vals):
        h = [52, 30, 22, 40][k % 4]; kind = ['container', 'crate', 'barrier', 'sandbag'][k % 4]
        out.append(((x0 * scale, 0, y0 * scale), (x1 * scale, h, y1 * scale), kind))
    return out

# ------------------------------------------------------------------ renderer
class Scene:
    def __init__(s, theme, room, sun=(-0.5, 0.75, -0.45), amb=0.45, sunc=(1.0, 0.95, 0.85), boxes=None):
        s.theme = theme; s.tex = ground_texture(theme, room); s.pan, s.pan_a = panorama(theme)
        s.boxes = boxes if boxes is not None else []; s.lights = []; s.bills = []; s.tracers = []
        s.sun = np.array(sun) / np.linalg.norm(sun); s.amb = amb; s.sunc = np.array(sunc)
        s.sky = SKY[theme]; s.haze = np.array(HAZE[theme], float); s.fog = 0.0012
    def light(s, pos, col, inten, rad): s.lights.append((np.array(pos, float), np.array(col, float) / 255, inten, rad))
    def bill(s, img, pos, height, flip=False, glow=0.0, dark=0.0): s.bills.append((img, np.array(pos, float), height, flip, glow, dark))

def look(cam, yaw, pitch, fov):
    cy, sy, cp, sp = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch)
    fwd = np.array([sy * cp, sp, cy * cp])
    right = np.array([-fwd[2], 0, fwd[0]]); right /= np.linalg.norm(right)
    up = np.cross(right, fwd)
    return np.array(cam, float), fwd, right, up, math.tan(fov / 2)

def ray_boxes(o, d, boxes, tmax):
    """o: (3,) or (N,3); d: (N,3). returns t, normal(N,3), box index"""
    N = d.shape[0]; best = np.full(N, np.inf); nrm = np.zeros((N, 3)); idx = np.full(N, -1)
    inv = 1 / np.where(np.abs(d) < 1e-9, 1e-9, d)
    for k, (bmin, bmax, kind) in enumerate(boxes):
        t1 = (np.array(bmin) - o) * inv; t2 = (np.array(bmax) - o) * inv
        tn = np.minimum(t1, t2); tf = np.maximum(t1, t2)
        tnear = tn.max(-1); tfar = tf.min(-1)
        hit = (tnear <= tfar) & (tfar > 0.01) & (tnear < best) & (tnear > 0.01) & (tnear < tmax)
        if hit.any():
            best[hit] = tnear[hit]; idx[hit] = k
            ax = tn[hit].argmax(-1); sgn = -np.sign(d[hit][np.arange(hit.sum()), ax])
            n = np.zeros((hit.sum(), 3)); n[np.arange(hit.sum()), ax] = sgn; nrm[hit] = n
    return best, nrm, idx

def box_albedo(kind, p, n):
    col, pat = box_style(kind); c = np.tile(np.array(col, float), (len(p), 1))
    u = np.where(np.abs(n[:, 0]) > 0.5, p[:, 2], p[:, 0]); v = p[:, 1]
    if pat == 'ribs': c *= (0.8 + 0.2 * (np.sin(u * 0.9) > 0))[:, None]; c[np.abs(n[:, 1]) > 0.5] *= 1.1
    elif pat == 'planks': c *= (0.78 + 0.22 * ((v.astype(int) // 6) % 2))[:, None]; c *= (1 - 0.3 * (np.abs(((u + v) % 24) - 12) < 1.2))[:, None]
    elif pat == 'stripe':
        st = (v > 10) & (v < 15); yel = ((u // 5).astype(int) % 2 == 0)
        c[st & yel] = (225, 185, 30); c[st & ~yel] = (30, 30, 30)
    elif pat == 'bags': c *= (0.75 + 0.25 * np.abs(np.sin(u * 0.25)) * np.abs(np.sin(v * 0.45)))[:, None]
    elif pat == 'bricks': c *= (0.8 + 0.2 * (((v // 4).astype(int) + (u // 8).astype(int)) % 2))[:, None]
    return c

def render(sc, cam, yaw, pitch, fov=1.15, shake=(0, 0)):
    o, fwd, right, up, tf = look(cam, yaw, pitch, fov)
    xs = (np.arange(RW) + 0.5 + shake[0] * SS) / RW * 2 - 1; ys = 1 - (np.arange(RH) + 0.5 + shake[1] * SS) / RH * 2
    X, Y = np.meshgrid(xs * tf, ys * tf * RH / RW)
    d = fwd[None, None] + X[..., None] * right[None, None] + Y[..., None] * up[None, None]
    d = (d / np.linalg.norm(d, axis=-1, keepdims=True)).reshape(-1, 3)
    N = d.shape[0]
    # sky: gradient + panorama on a cylinder
    elev = d[:, 1]; ang = (np.arctan2(d[:, 0], d[:, 2]) / (2 * np.pi)) % 1
    t = np.clip(elev * 2.2 + 0.1, 0, 1)[:, None]
    col = np.array(sc.sky[1], float) * (1 - t) + np.array(sc.sky[0], float) * t
    py = ((0.0 - elev) * 260 + 66).astype(int); px = (ang * 1024).astype(int) % 256
    okp = (py >= 0) & (py < 72)
    pa = np.zeros(N); pa[okp] = sc.pan_a[py[okp], px[okp]]
    pc = np.zeros((N, 3)); pc[okp] = sc.pan[py[okp], px[okp]]
    m = pa > 0; col[m] = pc[m] * 0.85 + sc.haze * 0.15
    depth = np.full(N, np.inf)
    # ground
    tg = np.where(d[:, 1] < -1e-4, -o[1] / np.where(d[:, 1] < -1e-4, d[:, 1], -1), np.inf)
    tb, nb, ib = ray_boxes(o, d, sc.boxes, 3000)
    hitg = np.isfinite(tg) & (tg < tb); hitb = np.isfinite(tb) & ~hitg
    P = o + d * np.where(hitg, tg, np.where(hitb, tb, 0))[:, None]
    alb = np.zeros((N, 3)); nrm = np.zeros((N, 3))
    gi = np.where(hitg)[0]
    tx = P[gi, 0].astype(int) & 1023; tz = P[gi, 2].astype(int) & 1023
    alb[gi] = sc.tex[tz, tx]; nrm[gi] = (0, 1, 0)
    bi = np.where(hitb)[0]
    for k in np.unique(ib[bi]):
        sel = bi[ib[bi] == k]; alb[sel] = box_albedo(sc.boxes[k][2], P[sel], nb[sel]); nrm[sel] = nb[sel]
    surf = np.where(hitg | hitb)[0]
    # sun + shadows
    ndl = np.clip((nrm[surf] * sc.sun).sum(-1), 0, 1)
    ts, _, _ = ray_boxes(P[surf] + nrm[surf] * 0.5, np.tile(sc.sun, (len(surf), 1)), sc.boxes, 2000)
    lit = np.where(np.isfinite(ts), 0.0, 1.0)
    # character contact shadows (soft discs) on the ground
    shadow = np.ones(len(surf))
    for img, pos, h, *_ in sc.bills:
        if pos[1] > 4: continue
        r = h * 0.28; dd = np.hypot(P[surf, 0] - pos[0], P[surf, 2] - pos[2])
        shadow *= np.clip(0.45 + 0.55 * dd / r, 0.45, 1)
    L = sc.amb * shadow[:, None] + (ndl * lit * shadow)[:, None] * sc.sunc[None] * 0.8
    for lp, lc, li, lr in sc.lights:
        v = lp - P[surf]; dist = np.linalg.norm(v, axis=-1); v /= dist[:, None] + 1e-6
        f = np.clip((nrm[surf] * v).sum(-1), 0, 1) * li / (1 + (dist / lr) ** 2)
        L += f[:, None] * lc[None]
    c = alb[surf] * L
    dist = np.where(hitg, tg, tb)[surf]
    fog = 1 - np.exp(-dist * sc.fog)
    c = c * (1 - fog[:, None]) + sc.haze * fog[:, None]
    col[surf] = c; depth[surf] = dist
    img = col.reshape(RH, RW, 3); depth = depth.reshape(RH, RW)
    # billboards (far to near), depth tested, lit
    cam_rel = []
    for b in sc.bills:
        v = b[1] - o; z = (v * fwd).sum(); cam_rel.append(z)
    for k in np.argsort(cam_rel)[::-1]:
        img_, pos, h, flip, glow, dark = sc.bills[k]
        v = pos - o; z = (v * fwd).sum()
        if z < 4: continue
        sx = (v * right).sum() / (z * tf); sy = (v * up).sum() / (z * tf * RH / RW)
        cx = (sx + 1) / 2 * RW; by = (1 - sy) / 2 * RH
        ph = h / (z * tf * RH / RW) / 2 * RH
        w0, h0 = img_.size; pw = ph * w0 / h0
        if ph < 2 or pw < 2 or ph > 4000: continue
        bimg = img_.resize((max(1, int(pw)), max(1, int(ph))), Image.LANCZOS)
        if flip: bimg = bimg.transpose(Image.FLIP_LEFT_RIGHT)
        a = np.array(bimg).astype(float) / 255
        x0, y0 = int(cx - pw / 2), int(by - ph)
        xa, ya = max(0, x0), max(0, y0); xb, yb = min(RW, x0 + a.shape[1]), min(RH, y0 + a.shape[0])
        if xa >= xb or ya >= yb: continue
        sub = a[ya - y0:yb - y0, xa - x0:xb - x0]
        al = sub[..., 3] * (depth[ya:yb, xa:xb] > z)
        rgb = sub[..., :3] * 255
        Lb = sc.amb + 0.55 * sc.sunc
        for lp, lc, li, lr in sc.lights:
            dist = np.linalg.norm(lp - pos); Lb = Lb + lc * li * 0.8 / (1 + (dist / lr) ** 2)
        rgb = rgb * Lb * (1 - dark) + glow * 255
        fog = 1 - math.exp(-z * sc.fog); rgb = rgb * (1 - fog) + sc.haze * fog
        img[ya:yb, xa:xb] = img[ya:yb, xa:xb] * (1 - al[..., None]) + rgb * al[..., None]
        depth[ya:yb, xa:xb] = np.where(al > 0.5, z, depth[ya:yb, xa:xb])
    # glowing 3D tracers
    for p0, p1, c in sc.tracers:
        pts = []
        for p in (p0, p1):
            v = np.array(p, float) - o; z = (v * fwd).sum()
            if z < 2: break
            pts.append(((((v * right).sum() / (z * tf)) + 1) / 2 * RW, (1 - (v * up).sum() / (z * tf * RH / RW)) / 2 * RH))
        if len(pts) == 2:
            im = Image.new('L', (RW, RH)); dr = ImageDraw.Draw(im); dr.line(pts, fill=255, width=2 * SS)
            g = np.array(im.filter(ImageFilter.GaussianBlur(1.5 * SS))).astype(float) / 255
            img += g[..., None] * np.array(c, float)[None, None] * 1.4
    return img

def emissive(sc, pos, r, stage, seed):
    """explosion: cluster of lit emissive puffs as billboards + strong point light"""
    rr = np.random.default_rng(seed)
    a = np.zeros((128, 128, 4), np.uint8); yy, xx = np.mgrid[0:128, 0:128]
    for k in range(34):
        ang = rr.random() * 6.28; d = rr.random() * 46
        cx, cy = 64 + math.cos(ang) * d, 84 - abs(math.sin(ang)) * d * 1.2
        rad = 12 + rr.random() * 18
        m = (xx - cx) ** 2 + (yy - cy) ** 2 < rad ** 2
        t = d / 46 + stage * 0.25
        col = (255, 250, 210) if t < 0.3 else (255, 205, 80) if t < 0.6 else (240, 120, 40) if t < 0.9 else (90, 70, 64)
        shade = 1 - 0.35 * np.clip(((xx - cx) + (yy - cy)) / rad, 0, 1)
        a[m, :3] = (np.array(col)[None] * shade[m][:, None]).astype(np.uint8); a[m, 3] = 255
    sc.bill(Image.fromarray(a), pos, r * 2, glow=0.25 if stage == 0 else 0.1)
    sc.light((pos[0], pos[1] + r, pos[2]), (255, 170, 80), 2.6 - stage * 0.8, r * 3)
def muzzle(sc, pos, s=1.0):
    a = np.zeros((32, 32, 4), np.uint8); im = Image.fromarray(a); d = ImageDraw.Draw(im)
    for k in range(8):
        ang = k * math.pi / 4; L = 15 if k % 2 == 0 else 8
        d.polygon([(16, 16), (16 + math.cos(ang - 0.3) * 4, 16 + math.sin(ang - 0.3) * 4), (16 + math.cos(ang) * L, 16 + math.sin(ang) * L),
                   (16 + math.cos(ang + 0.3) * 4, 16 + math.sin(ang + 0.3) * 4)], fill=(255, 230, 140, 255))
    d.ellipse([10, 10, 22, 22], fill=(255, 255, 240, 255))
    sc.bill(im, (pos[0], pos[1] - 6 * s, pos[2]), 12 * s, glow=0.6)
    sc.light(pos, (255, 200, 110), 2.2, 60)

def bloom(img):
    b = np.clip(img - 200, 0, None)
    bi = Image.fromarray(np.clip(b, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(6 * SS))
    return img + np.array(bi).astype(float) * 0.9
def finish(img, vig=0.35):
    img = bloom(img)
    yy, xx = np.mgrid[0:RH, 0:RW]
    v = 1 - vig * (((xx - RW / 2) / (RW / 2)) ** 2 + ((yy - RH / 2) / (RH / 2)) ** 2) * 0.5
    img = np.clip(img * v[..., None], 0, 255)
    return Image.fromarray(img.astype(np.uint8)).resize((W, H), Image.LANCZOS)
def silhouette(im, col):
    a = np.array(im).astype(float); m = a.mean(-1) > 105
    out = np.zeros_like(a); out[m] = col; return Image.fromarray(out.astype(np.uint8))

A, T, S_, P = 0, 3, 1, 2           # sheet order: assault, specialist, support, tech
def bx(x0, z0, x1, z1, h, kind): return ((x0, 0, z0), (x1, h, z1), kind)
YARD = [bx(150, 380, 206, 470, 52, 'container'), bx(150, 500, 206, 590, 52, 'container'), bx(306, 330, 362, 420, 52, 'container'),
        bx(306, 600, 362, 690, 52, 'container'), bx(212, 440, 234, 462, 22, 'crate'), bx(212, 466, 230, 484, 16, 'crate'),
        bx(292, 520, 314, 542, 22, 'crate'), bx(274, 360, 300, 372, 18, 'sandbag'), bx(206, 300, 232, 306, 16, 'barrier'),
        bx(150, 150, 206, 240, 52, 'container'), bx(306, 160, 362, 250, 52, 'container')]
CANYON = [bx(120, 0, 180, 760, 120, 'wall'), bx(332, 0, 392, 760, 120, 'wall'), bx(190, 520, 214, 540, 16, 'sandbag'),
          bx(300, 470, 322, 486, 18, 'sandbag'), bx(196, 300, 222, 326, 22, 'crate'), bx(180, 180, 200, 300, 60, 'pillar')]
ARENA = [bx(140, 300, 196, 390, 52, 'container'), bx(316, 300, 372, 390, 52, 'container'), bx(200, 470, 226, 476, 16, 'barrier'),
         bx(290, 430, 316, 436, 16, 'barrier'), bx(150, 520, 206, 610, 52, 'container')]
frames = []
# ---- 0-2: checkpoint yard, low dolly down the street between containers, aliens at the far end
for i in range(3):
    sc = Scene('checkpoint', 0, sun=(-0.6, 0.55, 0.4), amb=0.5, boxes=YARD)
    for k, (x, z) in enumerate([(238, 270), (262, 250), (288, 280)]): sc.bill(ali[[0, 2, 0][k]], (x, 0, z), 64)
    if i == 1: sc.light((260, 220, 300), (210, 220, 255), 4.0, 500)       # lightning flash
    frames.append(finish(render(sc, (256 + i * 3, 26 - i * 2, 720 - i * 45), math.pi, -0.03, 1.0)))
# ---- 3-5: over the shoulder of the Assault soldier, he opens fire
for i in range(3):
    sc = Scene('checkpoint', 0, sun=(-0.6, 0.55, 0.4), amb=0.45, boxes=YARD)
    sc.bill(back[A], (272, 0, 560), 50)
    for k, (x, z) in enumerate([(232, 400), (276, 385), (252, 360), (300, 350)]): sc.bill(inf[1], (x, 0, z), 50, flip=k % 2 == 1)
    if i > 0:
        muzzle(sc, (284, 34, 552))
        sc.tracers += [((284, 34, 550), (232 + i * 6, 30, 404), (255, 210, 120)), ((284, 34, 550), (276, 30, 389), (255, 210, 120))]
    frames.append(finish(render(sc, (254, 42, 650), math.pi + 0.08, -0.06, 1.0, shake=((0, 0), (2, -1), (-2, 1))[i])))
frames.append(silhouette(frames[-1], (255, 255, 255)))                    # 6 impact frame
# ---- 7-9: ruined city canyon, infected horde charging the low camera
for i in range(3):
    sc = Scene('city', 9, sun=(0.35, 0.55, 0.6), amb=0.5, sunc=(1.0, 0.85, 0.55), boxes=CANYON)
    for k, (x, z) in enumerate([(226, 420), (288, 400), (256, 440), (206, 360), (306, 350), (246, 330)]):
        f = inf[0] if k == 2 else inf[[1, 1, 0, 3, 1, 1][k]]
        sc.bill(f, (x, 0, z + i * 45), 74 if k == 2 else 50, flip=k % 2 == 1)
    frames.append(finish(render(sc, (256, 14, 660), math.pi, 0.05, 1.05, shake=((0, 0), (3, 1), (-3, -2))[i]), 0.5))
# ---- 10-11: an explosion tears through them
for i in range(2):
    sc = Scene('city', 9, sun=(0.35, 0.55, 0.6), amb=0.4, sunc=(1.0, 0.85, 0.55), boxes=CANYON)
    for k, (x, z) in enumerate([(226, 500), (288, 490), (206, 470), (306, 460)]): sc.bill(inf[1], (x, 0, z), 50, dark=0.4)
    emissive(sc, (256, 0, 500), 45 + i * 35, i, 30 + i)
    frames.append(finish(render(sc, (256, 14, 660), math.pi, 0.05, 1.05, shake=((4, 2), (-4, -2))[i]), 0.5))
lum = np.array(frames[9]).astype(float).mean(-1, keepdims=True) / 255
frames.append(Image.fromarray(np.clip(np.concatenate([lum * 300, lum * 40, lum * 30], -1) ** 1.0, 0, 255).astype(np.uint8)))   # 12 red alert duotone
# ---- 13-15: the squad advances towards a dolly-back camera, low angle
for i in range(3):
    sc = Scene('checkpoint', 0, sun=(0.5, 0.6, -0.5), amb=0.5, boxes=YARD)
    for k, (fi, x) in enumerate([(T, 220), (A, 246), (S_, 270), (P, 294)]): sc.bill(front[fi], (x, 0, 470 - abs(k - 1.5) * 10 - i * 12), 50)
    if i == 2: muzzle(sc, (258, 32, 452))
    frames.append(finish(render(sc, (257, 16, 300 + i * 10), 0.0, 0.08, 1.0)))
# ---- 16-18: an alien brute leaps at the Tech soldier, she fires
for i in range(3):
    sc = Scene('alien', 11, sun=(-0.4, 0.6, 0.5), amb=0.42, sunc=(0.7, 0.9, 1.0), boxes=ARENA)
    sc.bill(back[P], (226, 0, 565), 50)
    sc.bill(ali[2], (300 - i * 6, i * 16, 420 + i * 36), 70 + i * 6)
    muzzle(sc, (236, 32, 557)); sc.tracers.append(((236, 32, 555), (298 - i * 6, 40 + i * 16, 424 + i * 36), (255, 90, 90)))
    frames.append(finish(render(sc, (226, 38, 640), math.pi + 0.1, -0.03, 1.0)))
frames.append(Image.new('RGB', (W, H), (255, 255, 255)))                  # 19 white flash
# ---- 20-22: the Overmind rises over the hive; the squad fires up at it
for i in range(3):
    sc = Scene('hive', 11, sun=(0.2, 0.7, 0.6), amb=0.45, sunc=(0.9, 0.6, 1.0), boxes=ARENA[:2])
    sc.bill(ali[3], (256, 36 + i * 5, 250), 210, glow=0.05)
    for k, x in enumerate((214, 242, 270, 298)):
        sc.bill(back[k], (x, 0, 540 - (k % 2) * 8), 46)
        sc.tracers.append(((x + 4, 30, 536), (256 + (x - 256) * 0.3, 120 + rng.integers(0, 60), 254), (120, 255, 255)))
    sc.light((256, 140, 260), (200, 120, 255), 1.5 + (1.8 if i == 1 else 0), 260)
    frames.append(finish(render(sc, (256, 24, 660), math.pi, 0.2, 1.1)))
# ---- 23: the final blast
sc = Scene('hive', 11, amb=0.3, boxes=ARENA[:2]); emissive(sc, (256, 0, 470), 95, 0, 99); emissive(sc, (226, 0, 500), 55, 1, 98)
frames.append(finish(render(sc, (256, 18, 660), math.pi, 0.08, 1.1, shake=(3, 2)), 0.3))
# ---- 23/24: the blast burns into the HOUNDS logo (the start screen picks up from here)
logo = Image.open(os.path.join(ART, 'hounds_logo.png')).convert('RGB')
lw = int(logo.size[0] * H / logo.size[1]); logo_s = logo.resize((lw, H), Image.LANCZOS)
fin = Image.new('RGB', (W, H), (0, 0, 0)); fin.paste(logo_s, ((W - lw) // 2, 0))
la = np.array(fin).astype(float)
ex = np.array(frames[-1]).astype(float)
frames[-1] = Image.fromarray(np.clip(ex * 0.75 + la * 0.9 + 30, 0, 255).astype(np.uint8))
frames.append(fin)
assert len(frames) == 25, len(frames)
HOLD = [3] * 23 + [4, 30]
SFX = [255, 25, 255, 255, 0, 0, 7, 10, 10, 10, 6, 6, 24, 0, 0, 0, 11, 0, 11, 6, 255, 25, 0, 6, 255]

def to15(a): return np.round(a / 255 * 31) * (255 / 31)
def encode(img, npal=8, seed=3):
    a = to15(np.array(img.convert('RGB')).astype(float))
    tiles = a.reshape(H // 8, 8, W // 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 64, 3); nt = len(tiles)
    feat = np.concatenate([tiles.mean(1), tiles.std(1)], 1)
    grp = KMeans(npal, n_init=3, random_state=seed).fit_predict(feat)
    for it in range(4):
        pals = []
        for g in range(npal):
            px = tiles[grp == g].reshape(-1, 3)
            if len(px) < 16: px = np.vstack([px, np.zeros((16, 3))])
            k = KMeans(15, n_init=1, random_state=seed, max_iter=40).fit(px[np.random.default_rng(seed).choice(len(px), min(len(px), 4000), replace=False)])
            pals.append(np.vstack([[0, 0, 0], to15(k.cluster_centers_)]))
        pals = np.array(pals)
        err = np.stack([((tiles[:, :, None, :] - pals[g][None, None]) ** 2).sum(-1).min(-1).sum(-1) for g in range(npal)], 1)
        grp = err.argmin(1)
    idx = np.stack([((tiles[t][:, None, :] - pals[grp[t]][None]) ** 2).sum(-1).argmin(-1) for t in range(nt)])
    chrs = [bytes(32)]; seen = {bytes(64): 0}; mp = []
    rec = np.zeros_like(tiles)
    for t in range(nt):
        key = bytes(idx[t].astype(np.uint8))
        if key not in seen: seen[key] = len(chrs); chrs.append(tile_bytes(idx[t].reshape(8, 8), 4))
        mp.append(seen[key] | (int(grp[t]) << 10)); rec[t] = pals[grp[t]][idx[t]]
    mapb = b''.join(struct.pack('<H', v) for v in mp)
    pal = b''.join(struct.pack('<H', rgb15(tuple(int(v) for v in c))) for p in pals for c in p)
    rec = rec.reshape(H // 8, W // 8, 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(H, W, 3)
    return b''.join(chrs), mapb, pal, rec
asm = ['; generated by make_cutscene.py', 'CUT_FRAMES = 25', 'cut_tab:      ; chr long, chr bytes, map long, pal long, hold, sfx']
files = []; recs = []
for i, f in enumerate(frames):
    chrb, mapb, pal, rec = encode(f)
    for k, d_ in (('chr', chrb), ('map', mapb), ('pal', pal)):
        fn = 'cs%02d_%s.bin' % (i, k); open(os.path.join(B, fn), 'wb').write(d_); files.append(fn)
    asm.append('  .dl cs%02d_chr\n  .db 0\n  .dw %d\n  .dl cs%02d_map\n  .db 0\n  .dl cs%02d_pal\n  .db 0\n  .db %d, %d' % (i, len(chrb), i, i, HOLD[i], SFX[i]))
    recs.append(rec)
open(os.path.join(B, 'cutscene.s'), 'w').write('\n'.join(asm) + '\n')
open(os.path.join(B, 'cutscene_files.txt'), 'w').write('\n'.join(files))
sheet = np.zeros((H * 5, W * 5, 3))
for i, r in enumerate(recs): sheet[(i // 5) * H:(i // 5 + 1) * H, (i % 5) * W:(i % 5 + 1) * W] = r
Image.fromarray(sheet.astype(np.uint8)).save(os.path.join(PREV, 'cutscene.png'))
print('cutscene: max chr bytes', max(os.path.getsize(os.path.join(B, f)) for f in files if 'chr' in f))
