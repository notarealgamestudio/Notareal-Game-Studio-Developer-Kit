#!/usr/bin/env python3
"""Rendered 3D-style frames for the Mr. Domino 2 films (320x240, 15 fps).

The old films were flat 2D pixel cards.  This module draws every frame from a small pure-Python
software 3D renderer: perspective camera, per-face directional lighting, depth sorting, distance
fog, polygon fills through Pillow, real hero meshes and animation clips from build_assets_local
(chars.bin, aidom.bin, anim_1..6.bin + their 4bpp sheets), plus procedural 3D sets (Quick Mart,
Toy Store, Diner Kitchen, Domino Factory, rooftops, beach, street, station, searchlight night,
chrome laboratory, skyline).

Tools/make_movies.py renders the frames and encodes them to PSX .STR (MDEC + XA) films:
OPENING.STR (~40 s), ENDING0..ENDING5.STR (~18 s each, one per hero: Mr. Domino, Miss Domino,
Bruce, Pierre, D-M-?0, AIDOM) and STAFF.STR (~70 s).

Run this file directly only for previews:
    python3 tools/render_movies.py --preview /tmp/prev          # sample frames of every film
    python3 tools/render_movies.py --preview /tmp/prev --film ending3 --frames 10,60,150,240
"""
import math, os, random, struct, sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
ASSETS = os.path.join(PROJ, "build_assets_local")
W, H, FPS = 320, 240, 15

# ------------------------------------------------------------------ 5x7 block font + text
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


def text(d, x, y, s, sc=1, col=(255, 255,255), center=False, shadow=None, bold=False):
    s = s.upper()
    if center:
        x = (W - tw(s, sc)) // 2
    layers = ([(max(1, sc // 2 + 1), max(1, sc // 2 + 1), shadow)] if shadow else []) + [(0, 0, col)]
    for ox, oy, c in layers:
        cx = x + ox
        for ch in s:
            g = GLYPH.get(ch, GLYPH['?'])
            for ry, row in enumerate(g):
                for rx, px in enumerate(row):
                    if px == '#':
                        d.rectangle([cx + rx * sc, y + oy + ry * sc, cx + rx * sc + sc - 1, y + oy + ry * sc + sc - 1], fill=c)
            cx += 6 * sc
    if bold:
        cx = x + 1
        for ch in s:
            g = GLYPH.get(ch, GLYPH['?'])
            for ry, row in enumerate(g):
                for rx, px in enumerate(row):
                    if px == '#':
                        d.rectangle([cx + rx * sc, y + ry * sc, cx + rx * sc + sc - 1, y + ry * sc + sc - 1], fill=col)
            cx += 6 * sc


def bubble_text(d, x, y, s, sc=2, top=(255, 226, 90), bot=(226, 132, 36), ink=(34, 18, 22), center=False):
    """Outlined heavy heading: dark outline, bright top row and darker bottom rows (bubble letters)."""
    s = s.upper()
    if center:
        x = (W - tw(s, sc)) // 2
    for ox, oy in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, -1), (-1, 1), (1, 1), (2, 2)):
        text(d, x + ox, y + oy, s, sc, ink)
    cx = x
    for ch in s:
        g = GLYPH.get(ch, GLYPH['?'])
        for ry, row in enumerate(g):
            for rx, px in enumerate(row):
                if px == '#':
                    t = ry / 6.0
                    c = tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3))
                    d.rectangle([cx + rx * sc, y + ry * sc, cx + rx * sc + sc - 1, y + ry * sc + sc - 1], fill=c)
        cx += 6 * sc


# ------------------------------------------------------------------ colour / math helpers
def clamp(v, a=0.0, b=1.0):
    return a if v < a else (b if v > b else v)


def mix(a, b, t):
    t = clamp(t)
    return (int(a[0] + (b[0] - a[0]) * t), int(a[1] + (b[1] - a[1]) * t), int(a[2] + (b[2] - a[2]) * t))


def shade_c(c, f):
    return (max(0, min(255, int(c[0] * f))), max(0, min(255, int(c[1] * f))), max(0, min(255, int(c[2] * f))))


def smooth(t):
    t = clamp(t)
    return t * t * (3 - 2 * t)


def ramp(t, f0, f1):
    return smooth((t - f0) / float(f1 - f0)) if f1 != f0 else (1.0 if t >= f1 else 0.0)


def lerp(a, b, t):
    return a + (b - a) * t


def pulse(t, n, a=0.0, b=1.0):
    u = (t % n) / float(n)
    return a + (b - a) * (0.5 - 0.5 * math.cos(u * 2 * math.pi))


# ------------------------------------------------------------------ cached sky gradients
_GRAD = {}


def sky_image(top, bot, bands=48):
    key = (top, bot)
    im = _GRAD.get(key)
    if im is None:
        im = Image.new("RGB", (W, H))
        d = ImageDraw.Draw(im)
        for i in range(bands):
            y0 = i * H // bands; y1 = (i + 1) * H // bands
            c = mix(top, bot, (i + 0.5) / bands)
            d.rectangle([0, y0, W, y1], fill=c)
        _GRAD[key] = im
    return im.copy()


def draw_stars(d, t, n=40, seed=1, ymax=150, col=(230, 236, 255), drift=0.0):
    for i in range(n):
        sx = (i * 53 + seed * 37 + int(drift * (1 + (i % 3)))) % (W - 2)
        sy = (i * 37 + seed * 19) % ymax
        tw_ = ((t // 4 + i * 3) % 5)
        if tw_ == 0:
            continue
        b = 150 + 80 * (i % 3 == 0)
        c = mix((90, 100, 130), col, b / 230.0)
        d.rectangle([sx, sy, sx + (1 if i % 5 else 2), sy + (1 if i % 5 else 2)], fill=c)


# ------------------------------------------------------------------ 3D camera + renderer
class Camera:
    def __init__(self, eye, target, fov=64.0):
        ex, ey, ez = eye; tx, ty, tz = target
        fx, fy, fz = tx - ex, ty - ey, tz - ez
        l = math.sqrt(fx * fx + fy * fy + fz * fz) or 1.0
        fx /= l; fy /= l; fz /= l
        rx, ry, rz = -fz, 0.0, fx                    # cross(forward, up) with up = (0, 1, 0)
        rl = math.sqrt(rx * rx + rz * rz) or 1.0
        rx /= rl; rz /= rl
        ux, uy, uz = ry * fz - rz * fy, rz * fx - rx * fz, rx * fy - ry * fx
        self.eye = (ex, ey, ez); self.f = (fx, fy, fz); self.r = (rx, ry, rz); self.u = (ux, uy, uz)
        self.focal = (H / 2.0) / math.tan(math.radians(fov) / 2.0)

    def project(self, p):
        ex, ey, ez = self.eye
        vx = p[0] - ex; vy = p[1] - ey; vz = p[2] - ez
        f = self.f; r = self.r; u = self.u
        cz = vx * f[0] + vy * f[1] + vz * f[2]
        if cz < 24.0:
            return None
        cx = vx * r[0] + vy * r[1] + vz * r[2]
        cy = vx * u[0] + vy * u[1] + vz * u[2]
        k = self.focal / cz
        return (W / 2.0 + cx * k, H / 2.0 - cy * k, cz)


class Scene3D:
    def __init__(self, cam, light=(-0.45, 0.82, 0.36), amb=0.52, fog_col=None, fog_start=700.0, fog_end=3600.0):
        self.cam = cam
        ll = math.sqrt(sum(c * c for c in light)) or 1.0
        self.light = (light[0] / ll, light[1] / ll, light[2] / ll)
        self.amb = amb
        self.fog_col = fog_col; self.fog_start = fog_start; self.fog_end = fog_end
        self.faces = []
        self.heroes = []

    def _fog(self, col, depth):
        if self.fog_col is None:
            return col
        k = clamp((depth - self.fog_start) / (self.fog_end - self.fog_start))
        return mix(col, self.fog_col, k)

    def quad(self, pts, col, lit=True, fog=True):
        cam = self.cam
        proj = []
        for p in pts:
            q = cam.project(p)
            if q is None:
                return
            proj.append(q)
        xs = [q[0] for q in proj]; ys = [q[1] for q in proj]
        if max(xs) < -2 or min(xs) > W + 2 or max(ys) < -2 or min(ys) > H + 2:
            return
        z = sum(q[2] for q in proj) / len(proj)
        c = col
        if lit:
            ax, ay, az = pts[0]
            ux, uy, uz = pts[1][0] - ax, pts[1][1] - ay, pts[1][2] - az
            bx, by, bz = pts[2][0] - ax, pts[2][1] - ay, pts[2][2] - az
            nx, ny, nz = uy * bz - uz * by, uz * bx - ux * bz, ux * by - uy * bx
            nl = math.sqrt(nx * nx + ny * ny + nz * nz)
            if nl > 1e-6:
                nx /= nl; ny /= nl; nz /= nl
                cx = ax - cam.eye[0]; cy = ay - cam.eye[1]; cz = az - cam.eye[2]
                if nx * cx + ny * cy + nz * cz > 0:      # two-sided: face the light toward the camera
                    nx, ny, nz = -nx, -ny, -nz
                dif = nx * self.light[0] + ny * self.light[1] + nz * self.light[2]
                if dif < 0:
                    dif = -dif * 0.35
                c = shade_c(col, self.amb + (1.0 - self.amb) * 0.92 * dif)
        if fog:
            c = self._fog(c, z)
        self.faces.append((z, proj, c))

    def tri(self, a, b, c, col, lit=True, fog=True):
        self.quad([a, b, c], col, lit, fog)

    def quad2(self, pts, col, z_bias=0.0, lit=False, fog=True):
        """A flat 2D polygon at an explicit z (screen-space-ish UI or pixel-billboard faces)."""
        proj = [self.cam.project(p) for p in pts]
        if any(q is None for q in proj):
            return
        z = sum(q[2] for q in proj) / len(proj) + z_bias
        c = self._fog(col, z) if fog else col
        self.faces.append((z, proj, c))

    def box(self, x, y, z, w, h, d, col, yaw=0.0, top=None, side=None, front=None, back=None):
        """Axis-aligned (optionally yawed) box; (x, y, z) is the bottom centre."""
        ca, sa = math.cos(yaw), math.sin(yaw)

        def P(lx, ly, lz):
            return (x + lx * ca - lz * sa, y + ly, z + lx * sa + lz * ca)
        hw, hd = w / 2.0, d / 2.0
        c_top = top or shade_c(col, 1.12); c_side = side or shade_c(col, 0.78)
        c_front = front or col; c_back = back or shade_c(col, 0.62)
        self.quad([P(-hw, h, -hd), P(hw, h, -hd), P(hw, h, hd), P(-hw, h, hd)], c_top)
        self.quad([P(-hw, 0, hd), P(hw, 0, hd), P(hw, h, hd), P(-hw, h, hd)], c_front)
        self.quad([P(hw, 0, -hd), P(-hw, 0, -hd), P(-hw, h, -hd), P(hw, h, -hd)], c_back)
        self.quad([P(-hw, 0, -hd), P(-hw, 0, hd), P(-hw, h, hd), P(-hw, h, -hd)], c_side)
        self.quad([P(hw, 0, hd), P(hw, 0, -hd), P(hw, h, -hd), P(hw, h, hd)], c_side)

    def floor(self, x0, z0, x1, z1, nx, nz, cols, y=0.0, checker=True, accent=None):
        """Textured-look tiled floor: nx by nz quads with alternating colours (and optional accent seam)."""
        dx = (x1 - x0) / float(nx); dz = (z1 - z0) / float(nz)
        for j in range(nz):
            for i in range(nx):
                c = cols[(i + j * checker) & 1] if checker else cols[0]
                if accent and (i % 4 == 0 or j % 4 == 0):
                    c = mix(c, accent, 0.35)
                xa = x0 + i * dx; xb = xa + dx; za = z0 + j * dz; zb = za + dz
                self.quad([(xa, y, za), (xa, y, zb), (xb, y, zb), (xb, y, za)], c)

    def shadow(self, x, z, rx, rz, y=2.0, col=(22, 18, 24)):
        pts = [(x + rx * math.cos(a * math.pi / 4), y, z + rz * math.sin(a * math.pi / 4)) for a in range(8)]
        self.quad(pts, col, lit=False, fog=False)

    def flush(self, img, d):
        self.faces.sort(key=lambda f: -f[0])
        for z, proj, c in self.faces:
            pts = [(int(q[0] + 0.5), int(q[1] + 0.5)) for q in proj]
            if len(pts) >= 3:
                d.polygon(pts, fill=c, outline=c)
        for (who, pos, yaw_deg, clip, frame, scale, light, bob, tilt_deg) in self.heroes:
            heroes().draw(img, self.cam, who, pos, yaw_deg=yaw_deg, clip=clip, frame=frame, scale=scale,
                          light=light, bob=bob, tilt_deg=tilt_deg, light_dir=self.light)


# ------------------------------------------------------------------ hero meshes + textures
CHROME = [(0, 0, 0), (22, 26, 36), (42, 50, 68), (64, 76, 102), (88, 104, 136), (114, 134, 170),
          (142, 164, 200), (172, 194, 228), (204, 222, 248), (250, 252, 255), (10, 12, 18), (90, 220, 255),
          (30, 130, 210), (255, 196, 64), (236, 244, 252), (255, 255, 255)]
HERO_NAMES = ["MR. DOMINO", "MISS DOMINO", "BRUCE", "PIERRE", "D-M-?0", "AIDOM"]
HERO_TAGS = ["THE HERO - SURE AND STEADY", "THE STAR - QUICK AND LIGHT", "THE BRUTE - HEAVY HANDS",
             "THE ACE - COOL HEAD", "THE MYSTERY - NO ONE KNOWS", "THE MACHINE - BUILT TO RUN"]
# per-hero film colours: body tint, ink, accent, deep backdrop, mid backdrop
HERO_STYLE = [
    dict(body=(242, 104, 80), ink=(48, 16, 20), accent=(255, 214, 96), deep=(52, 18, 30), mid=(196, 84, 58)),
    dict(body=(248, 212, 220), ink=(78, 28, 70), accent=(240, 96, 170), deep=(24, 54, 84), mid=(76, 144, 170)),
    dict(body=(168, 126, 232), ink=(32, 18, 56), accent=(250, 190, 90), deep=(26, 14, 52), mid=(118, 76, 176)),
    dict(body=(244, 168, 84), ink=(58, 28, 14), accent=(120, 76, 196), deep=(44, 24, 16), mid=(182, 108, 48)),
    dict(body=(244, 216, 96), ink=(24, 24, 20), accent=(110, 190, 120), deep=(16, 24, 20), mid=(88, 132, 72)),
    dict(chrome=True, body=(196, 230, 250), ink=(10, 14, 26), accent=(90, 220, 255), deep=(8, 20, 46), mid=(34, 96, 150)),
]


def _parse_models(path):
    d = open(path, 'rb').read()
    cnt = struct.unpack('<I', d[:4])[0]; off = 4; objs = []
    for _ in range(cnt):
        nv, np_, cx, cy, cz, r = struct.unpack('<HH4h', d[off:off + 12]); off += 12
        vs = [struct.unpack('<3h2x', d[off + k * 8:off + k * 8 + 8])[:3] for k in range(nv)]; off += nv * 8
        ps = []
        for _k in range(np_):
            q, t = struct.unpack('<BB', d[off:off + 2]); idx = struct.unpack('<4H', d[off + 2:off + 10])
            uv = struct.unpack('<8B', d[off + 10:off + 18]); off += 28
            ps.append((q, t, idx, uv))
        objs.append((vs, ps))
    return objs


def _parse_anim(path, objs):
    d = open(path, 'rb').read()
    ncl = struct.unpack('<H', d[:2])[0]; off = 2; clips = []
    for _ in range(ncl):
        nf, nv = struct.unpack('<HH', d[off:off + 4]); off += 4
        raw = d[off:off + nf * nv * 6]; off += nf * nv * 6
        frames = []
        for f in range(nf):
            base = f * nv * 6
            frames.append([struct.unpack('<3h', raw[base + v * 6:base + v * 6 + 6]) for v in range(nv)])
        clips.append((nf, nv, frames))
    return clips


def _load_nibbles(path, width):
    d = open(path, 'rb').read()
    return (d, width // 2)


def _tex_index(tex, u, v, width):
    d, rb = tex
    rows = len(d) // rb
    u = 0 if u < 0 else (width - 1 if u >= width else int(u))
    v = 0 if v < 0 else (rows - 1 if v >= rows else int(v))
    b = d[v * rb + (u >> 1)]
    return (b >> 4) if (u & 1) == 0 else (b & 15)


class HeroLib:
    def __init__(self):
        chars = _parse_models(os.path.join(ASSETS, "chars.bin"))
        aidom = _parse_models(os.path.join(ASSETS, "aidom.bin"))
        self.mesh = [c[0] for c in chars] + [aidom[0][0]]
        self.prims = [c[1] for c in chars] + [aidom[0][1]]
        self.anim = []
        for w in range(6):
            ap = os.path.join(ASSETS, "anim_%d.bin" % (w + 1))
            self.anim.append(_parse_anim(ap, None)[:6])
        self.sheet = [_load_nibbles(os.path.join(ASSETS, "char_tex.bin"), 512)] * 5 + \
                     [_load_nibbles(os.path.join(ASSETS, "aidom_tex.bin"), 256)]
        self.swidth = [512] * 5 + [256]

    def colour(self, who, idx, lum=1.0):
        st = HERO_STYLE[who]
        if st.get("chrome"):
            c = CHROME[idx]
            return shade_c(c, lum)
        ink = st["ink"]; body = st["body"]; acc = st["accent"]
        l = idx / 15.0
        if idx == 0:
            c = mix(ink, (0, 0, 0), 0.35)
        elif l < 0.62:
            c = mix(ink, body, (l / 0.62) ** 1.25 * 0.92)
        else:
            c = mix(body, mix(body, (255, 255, 250), 0.5), (l - 0.62) / 0.38)
        return shade_c(c, lum)

    def add(self, sc, who, pos, yaw_deg=0.0, clip=0, frame=0, scale=1.0, light=1.0, bob=0.0, tilt_deg=0.0, glow=None):
        """Queue one hero mesh to be drawn (textured, z-buffered) when the scene flushes."""
        sc.heroes.append((who, pos, yaw_deg, clip, frame, scale, light, bob, tilt_deg))

    def draw(self, img, cam, who, pos, yaw_deg=0.0, clip=0, frame=0, scale=1.0, light=1.0, bob=0.0, tilt_deg=0.0,
             light_dir=(-0.45, 0.82, 0.36), zb=None):
        """Rasterise the real hero mesh with its 4bpp sheet (per-pixel texture, per-face lighting)."""
        who = max(0, min(5, int(who)))
        vs = self.mesh[who]; prims = self.prims[who]; tex = self.sheet[who]; sw = self.swidth[who]
        clips = self.anim[who]
        ci = max(0, min(len(clips) - 1, clip))
        nf, nv, frames = clips[ci]
        deltas = frames[frame % nf]
        ca, sa = math.cos(math.radians(yaw_deg)), math.sin(math.radians(yaw_deg))
        ct, st_ = math.cos(math.radians(tilt_deg)), math.sin(math.radians(tilt_deg))
        px0, py0, pz0 = pos
        wv = []
        for i, v in enumerate(vs):
            d = deltas[i] if i < len(deltas) else (0, 0, 0)
            lx = (v[0] + d[0]) * scale; ly = (v[1] + d[1]) * scale + bob; lz = (v[2] + d[2]) * scale
            if tilt_deg:
                lx, ly = lx * ct - ly * st_, lx * st_ + ly * ct
            wv.append((px0 + lx * ca - lz * sa, py0 + ly, pz0 + lx * sa + lz * ca))
        pv = [cam.project(w) for w in wv]
        ex, ey, ez = cam.eye
        Lx, Ly, Lz = light_dir
        pix = img.load()
        zb = zb if zb is not None else {}
        for (q, t, idx, uv) in prims:
            n = 4 if q else 3
            if not t:
                continue
            a3 = wv[idx[0]]; b3 = wv[idx[1]]; c3 = wv[idx[2]]
            ux, uy, uz = b3[0] - a3[0], b3[1] - a3[1], b3[2] - a3[2]
            vx, vy, vz = c3[0] - a3[0], c3[1] - a3[1], c3[2] - a3[2]
            nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
            nl = math.sqrt(nx * nx + ny * ny + nz * nz)
            if nl < 1e-6:
                continue
            nx /= nl; ny /= nl; nz /= nl
            cx = a3[0] - ex; cy = a3[1] - ey; cz = a3[2] - ez
            if nx * cx + ny * cy + nz * cz > 0:
                nx, ny, nz = -nx, -ny, -nz
            dif = nx * Lx + ny * Ly + nz * Lz
            if dif < 0:
                dif = -dif * 0.4
            factor = min(1.16, 0.72 + 0.46 * dif) * light
            lut = [self.colour(who, k, factor) for k in range(16)]
            tris = ((0, 1, 2),) if n == 3 else ((0, 1, 2), (0, 2, 3))
            for (ta, tb, tc) in tris:
                pa = pv[idx[ta]]; pb = pv[idx[tb]]; pc = pv[idx[tc]]
                if pa is None or pb is None or pc is None:
                    continue
                X0, Y0, Z0 = pa; X1, Y1, Z1 = pb; X2, Y2, Z2 = pc
                den = (Y1 - Y2) * (X0 - X2) + (X2 - X1) * (Y0 - Y2)
                if abs(den) < 1e-4:
                    continue
                minx = max(0, int(min(X0, X1, X2))); maxx = min(W - 1, int(max(X0, X1, X2)) + 1)
                miny = max(0, int(min(Y0, Y1, Y2))); maxy = min(H - 1, int(max(Y0, Y1, Y2)) + 1)
                if minx > maxx or miny > maxy:
                    continue
                ua = (uv[ta * 2], uv[ta * 2 + 1]); ub = (uv[tb * 2], uv[tb * 2 + 1]); uc = (uv[tc * 2], uv[tc * 2 + 1])
                inv = 1.0 / den
                for yy in range(miny, maxy + 1):
                    fy = yy + 0.5
                    row = yy * W
                    for xx in range(minx, maxx + 1):
                        fx = xx + 0.5
                        w0 = ((Y1 - Y2) * (fx - X2) + (X2 - X1) * (fy - Y2)) * inv
                        if w0 < -0.002:
                            continue
                        w1 = ((Y2 - Y0) * (fx - X2) + (X0 - X2) * (fy - Y2)) * inv
                        if w1 < -0.002:
                            continue
                        w2 = 1.0 - w0 - w1
                        if w2 < -0.002:
                            continue
                        z = w0 * Z0 + w1 * Z1 + w2 * Z2
                        key = row + xx
                        if z >= zb.get(key, 1e9):
                            continue
                        u = w0 * ua[0] + w1 * ub[0] + w2 * uc[0]
                        v = w0 * ua[1] + w1 * ub[1] + w2 * uc[1]
                        pix[xx, yy] = lut[_tex_index(tex, u, v, sw)]
                        zb[key] = z


_HERO = None


def heroes():
    global _HERO
    if _HERO is None:
        _HERO = HeroLib()
    return _HERO


# ------------------------------------------------------------------ 3D domino prop
_PIP = {0: [], 1: [(0.5, 0.5)], 2: [(0.25, 0.78), (0.75, 0.22)], 3: [(0.25, 0.78), (0.5, 0.5), (0.75, 0.22)],
        4: [(0.25, 0.78), (0.75, 0.78), (0.25, 0.22), (0.75, 0.22)],
        5: [(0.25, 0.78), (0.75, 0.78), (0.5, 0.5), (0.25, 0.22), (0.75, 0.22)],
        6: [(0.25, 0.8), (0.75, 0.8), (0.25, 0.5), (0.75, 0.5), (0.25, 0.2), (0.75, 0.2)],
        7: [(0.25, 0.82), (0.5, 0.82), (0.75, 0.82), (0.25, 0.5), (0.75, 0.5), (0.25, 0.18), (0.75, 0.18)],
        8: [(0.25, 0.82), (0.5, 0.82), (0.75, 0.82), (0.25, 0.5), (0.75, 0.5), (0.25, 0.18), (0.5, 0.18), (0.75, 0.18)],
        9: [(0.25, 0.82), (0.5, 0.82), (0.75, 0.82), (0.25, 0.5), (0.5, 0.5), (0.75, 0.5), (0.25, 0.18), (0.5, 0.18), (0.75, 0.18)]}


def add_domino(sc, x, y, z, yaw_deg=0.0, tilt_deg=0.0, w=64, h=116, d=26, top_col=(232, 196, 76), bot_col=(224, 96, 70),
               ptop=2, pbot=5, pip_col=(252, 250, 242), ink=(30, 24, 30), shadow=True, glow=None):
    if shadow and tilt_deg < 60:
        sc.shadow(x, z, w * 0.62, d * 1.3, y=y + 1.5, col=(20, 16, 22))
    ta = math.radians(tilt_deg); ca, sa = math.cos(math.radians(yaw_deg)), math.sin(math.radians(yaw_deg))
    hw, hd = w / 2.0, d / 2.0

    def P(lx, ly, lz):
        tx = lx * math.cos(ta) + ly * math.sin(ta)
        ty = -lx * math.sin(ta) + ly * math.cos(ta)
        return (x + tx * ca - lz * sa, y + ty, z + tx * sa + lz * ca)
    c_hi = shade_c(top_col, 1.08); c_lo = shade_c(bot_col, 1.0)
    c_side = shade_c(mix(top_col, bot_col, 0.5), 0.72); c_top = shade_c(top_col, 1.16)
    # side, top, back faces
    sc.quad([P(-hw, 0, -hd), P(-hw, 0, hd), P(-hw, h, hd), P(-hw, h, -hd)], c_side)
    sc.quad([P(hw, 0, hd), P(hw, 0, -hd), P(hw, h, -hd), P(hw, h, hd)], c_side)
    sc.quad([P(-hw, h, -hd), P(hw, h, -hd), P(hw, h, hd), P(-hw, h, hd)], c_top)
    sc.quad([P(hw, 0, -hd), P(-hw, 0, -hd), P(-hw, h, -hd), P(hw, h, -hd)], shade_c(c_side, 0.8))
    # front face: two tone halves + divider + pips, slightly in front of the face
    fz = hd + 0.4
    sc.quad([P(-hw, h / 2, fz), P(hw, h / 2, fz), P(hw, h, fz), P(-hw, h, fz)], c_hi)
    sc.quad([P(-hw, 0, fz), P(hw, 0, fz), P(hw, h / 2, fz), P(-hw, h / 2, fz)], c_lo)
    sc.quad([P(-hw, h / 2 - 2.2, fz + 0.3), P(hw, h / 2 - 2.2, fz + 0.3), P(hw, h / 2 + 2.2, fz + 0.3), P(-hw, h / 2 + 2.2, fz + 0.3)], ink, lit=False)
    r = max(2.6, w * 0.062)
    for (cx, cy, n, half) in ((0.5, 0.755, ptop, 0.20), (0.5, 0.245, pbot, 0.20)):
        for (ux, uy) in _PIP.get(n, []):
            px_ = (ux - 0.5) * w * 0.62 + (cx - 0.5) * w
            py_ = (cy + (uy - 0.5) * 0.36) * h
            if ptop == 0 and n and False:
                pass
            sc.quad([P(px_ - r, py_, fz + 0.8), P(px_, py_ - r, fz + 0.8), P(px_ + r, py_, fz + 0.8),
                     P(px_, py_ + r, fz + 0.8)], pip_col, lit=False, fog=False)
    if glow is not None:
        sc.quad([P(-hw * 1.02, 0, fz + 1.0), P(hw * 1.02, 0, fz + 1.0), P(hw * 1.02, h, fz + 1.0), P(-hw * 1.02, h, fz + 1.0)], glow, lit=False, fog=False)


def add_chain(sc, x0, y0, z0, n, spacing, t, t0, speed, axis=(1, 0), w=48, h=88, d=24, cols=((232, 196, 76), (224, 96, 70)),
              stagger=2.2, max_tilt=84.0, ptop=2, pbot=5, topple_dir=1.0, yaw_deg=0.0):
    """A row of 3D dominoes along (`axis` x,z) from x0,z0; each starts to topple at t0+i*speed."""
    ax, az = axis
    for i in range(n):
        k = (t - (t0 + i * speed)) / stagger
        ang = clamp(k, 0.0, 1.0)
        ang = ang * ang * (3 - 2 * ang) * max_tilt
        px = x0 + ax * spacing * i * topple_dir; pz = z0 + az * spacing * i * topple_dir
        c0 = cols[i % len(cols)]; c1 = cols[(i + 1) % len(cols)]
        add_domino(sc, px, y0, pz, yaw_deg=yaw_deg, tilt_deg=ang * topple_dir if False else ang, w=w, h=h, d=d,
                   top_col=c0, bot_col=c1, ptop=ptop, pbot=pbot)


# ------------------------------------------------------------------ 2D helper shapes
def hazard(d, y0, y1, c1=(232, 190, 44), c2=(24, 22, 26), step=18, x0=0, x1=W):
    d.rectangle([x0, y0, x1, y1], fill=c2)
    for x in range(x0 - (y1 - y0) - step + (x0 % step), x1 + step, step):
        d.polygon([(x, y1), (x + step // 2, y1), (x + step // 2 + (y1 - y0), y0), (x + (y1 - y0), y0)], fill=c1)


def soft_glow(d, cx, cy, r, col, steps=5, bg=None):
    for k in range(steps, 0, -1):
        rr = int(r * k / steps)
        c = col if bg is None else col
        d.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], fill=c)


# ------------------------------------------------------------------ shared stage sets (3D)
STAGE_DEFS = [
    ("QUICK MART", (150, 46, 40)), ("TOY STORE", (30, 92, 150)), ("DINER KITCHEN", (24, 112, 100)),
    ("VIDEO ARCADE", (92, 44, 140)), ("BEACH BOARDWALK", (176, 104, 40)), ("TRAIN STATION", (40, 110, 60)),
    ("DOMINO FACTORY", (34, 46, 96)),
]


def scene_quickmart(sc, t, hero_x, hero_who, hero_clip=1, chain_t0=0.0, chain_n=12, shelves=True):
    """Aisles of the Quick Mart: checkered floor, shelves with colourful stock on both sides, hero + chain."""
    sc.floor(-1500, -560, 1500, 560, 15, 6, [(214, 204, 178), (92, 128, 118)], accent=(236, 226, 196))
    # back wall with a sign band
    sc.quad([(-1500, 0, -560), (1500, 0, -560), (1500, 420, -560), (-1500, 420, -560)], (64, 54, 74))
    sc.quad([(-1500, 300, -558), (1500, 300, -558), (1500, 360, -558), (-1500, 360, -558)], (196, 60, 48), lit=False)
    if shelves:
        for i in range(9):
            sx = -1250 + i * 310
            for side in (-1, 1):
                z = side * 400
                sc.box(sx, 0, z + side * 58, 250, 330, 110, (122, 96, 68), top=(160, 130, 90), front=(112, 88, 62))
                for r in range(4):
                    for k in range(5):
                        bx = sx - 96 + k * 48
                        col = [(226, 74, 58), (238, 196, 66), (72, 150, 200), (92, 176, 96), (236, 140, 64), (230, 210, 190)][(i * 3 + r * 2 + k + (side + 1)) % 6]
                        sc.box(bx, 24 + r * 78, z - side * 2, 38, 58, 14, col, top=shade_c(col, 1.2), front=col)
    # hero + shadow
    sc.shadow(hero_x, 0, 92, 58)
    heroes().add(sc, hero_who, (hero_x, 0, 0), yaw_deg=-35.0, clip=hero_clip, frame=t // 2, scale=1.05)
    if chain_n:
        add_chain(sc, hero_x - 520, 0, 120, chain_n, 62, t, chain_t0, 5.0, w=52, h=94, d=24,
                  cols=((234, 200, 80), (224, 90, 66)), ptop=2, pbot=5)


def scene_toystore(sc, t, hero_x, hero_who, chain_t0=0.0, chain_n=12):
    """Toy Store: bright blue and cream checker, giant alphabet blocks and a striped ball, hero + multicolour chain."""
    sc.floor(-1500, -600, 1500, 600, 14, 6, [(232, 224, 198), (74, 130, 190)], accent=(250, 242, 214))
    sc.quad([(-1500, 0, -600), (1500, 0, -600), (1500, 430, -600), (-1500, 430, -600)], (40, 66, 112))
    # tall shelf units at the back and sides
    for side in (-1, 1):
        for i in range(7):
            sx = -1200 + i * 400
            z = side * 430
            sc.box(sx, 0, z + side * 40, 330, 300, 90, (206, 178, 120), top=(236, 212, 156), front=(196, 166, 110))
            for r in range(3):
                for k in range(4):
                    col = [(230, 84, 70), (246, 204, 72), (84, 168, 208), (104, 188, 110), (222, 130, 206)][(i + r + k + (side + 1)) % 5]
                    sc.box(sx - 108 + k * 72, 30 + r * 88, z - side * 2, 52, 62, 16, col, top=shade_c(col, 1.25))
    # giant building blocks
    for (bx, bz, bw, bh, bd, col) in ((-560, 200, 150, 150, 150, (226, 78, 64)), (-450, -120, 130, 130, 130, (242, 198, 70)),
                                      (500, 190, 160, 160, 160, (70, 150, 210)), (600, -100, 120, 120, 120, (94, 178, 104)),
                                      (-620, -260, 120, 120, 120, (230, 130, 206))):
        sc.box(bx, 0, bz, bw, bh, bd, col, yaw=0.25)
    sc.shadow(hero_x, 0, 92, 58)
    heroes().add(sc, hero_who, (hero_x, 0, 0), yaw_deg=0.0, clip=1, frame=t // 2, scale=1.05)
    if chain_n:
        add_chain(sc, hero_x - 540, 0, 130, chain_n, 64, t, chain_t0, 5.0, w=50, h=92, d=24,
                  cols=((232, 84, 70), (246, 204, 72), (84, 168, 208), (104, 188, 110), (226, 130, 206)), ptop=3, pbot=4, stagger=2.6)


def scene_diner(sc, t, hero_x, hero_who, chain_t0=0.0, chain_n=11):
    """Diner Kitchen: red and cream checker, long chrome counter with stools, fridge and giant breakfast props."""
    sc.floor(-1500, -620, 1500, 620, 14, 6, [(236, 226, 206), (176, 62, 56)], accent=(250, 240, 220))
    sc.quad([(-1500, 0, -620), (1500, 0, -620), (1500, 440, -620), (-1500, 440, -620)], (62, 96, 92))
    # back wall tiles band
    for i in range(15):
        sc.quad([(-1500 + i * 200, 40, -618), (-1340 + i * 200, 40, -618), (-1340 + i * 200, 180, -618), (-1500 + i * 200, 180, -618)],
                (222, 210, 184) if i % 2 else (176, 62, 56), lit=False)
    # counter along the left/back with stools
    sc.box(-520, 0, -360, 1100, 150, 130, (232, 214, 180), top=(250, 238, 212), front=(210, 104, 84))
    for i in range(5):
        sc.box(-940 + i * 210, 0, -240, 54, 92, 54, (176, 52, 46), top=(226, 90, 76))
        sc.box(-962 + i * 210, 84, -262, 98, 22, 98, (232, 76, 62), top=(246, 110, 92))
    # fridge and oven blocks on the right
    sc.box(780, 0, -380, 300, 430, 170, (208, 214, 214), top=(236, 240, 240), front=(186, 196, 198))
    sc.quad([(650, 210, -292), (668, 210, -292), (668, 330, -292), (650, 330, -292)], (90, 96, 100), lit=False)
    sc.box(460, 0, -430, 230, 210, 140, (64, 62, 66), top=(96, 94, 98), front=(52, 50, 56))
    sc.quad([(360, 120, -358), (560, 120, -358), (560, 190, -358), (360, 190, -358)], (244, 190, 70), lit=False)
    sc.shadow(hero_x, 0, 92, 58)
    heroes().add(sc, hero_who, (hero_x, 0, 0), yaw_deg=0.0, clip=1, frame=t // 2, scale=1.05)
    if chain_n:
        add_chain(sc, hero_x - 500, 0, 140, chain_n, 62, t, chain_t0, 5.0, w=52, h=94, d=24,
                  cols=((244, 228, 200), (214, 76, 62)), ptop=1, pbot=6, stagger=2.4)


def scene_factory(sc, t, hero_x=None, chain_t0=0.0):
    """Domino Factory: dark hall, conveyor, hazard stripes and the giant press stamping a huge domino."""
    sc.floor(-1400, -520, 1400, 520, 12, 5, [(70, 66, 86), (54, 52, 70)], accent=(108, 84, 60))
    sc.quad([(-1400, 0, -520), (1400, 0, -520), (1400, 560, -520), (-1400, 560, -520)], (28, 28, 46))
    for i in range(6):
        sc.box(-1250 + i * 500, 0, -470, 90, 520, 90, (46, 48, 72), top=(70, 74, 104))
    # conveyor table
    sc.box(0, 0, 190, 1500, 60, 240, (40, 40, 58), top=(86, 84, 106), front=(150, 120, 60))
    for i in range(20):
        sc.box(-680 + i * 70, 60, 190, 20, 8, 210, (196, 160, 62), top=(224, 190, 84))
    # press frame: two columns + beam + moving stamp block
    v = (t - 20)
    drop = clamp(v / 14.0)
    rise = clamp((v - 36) / 18.0)
    py = 300 - int(150 * drop) + int(150 * rise)
    shake = 5 if 14 <= v - 0 < 30 and (v % 2) else 0
    for sx in (-150, 150):
        sc.box(sx + shake, 0, 190, 54, 470, 140, (78, 82, 112), top=(110, 116, 154))
    sc.box(shake, 430, 190, 380, 60, 160, (92, 96, 130), top=(124, 130, 170))
    sc.box(0 + shake, py + 140, 190, 190, 60, 130, (196, 160, 62), top=(224, 190, 84), front=(170, 134, 48))
    # the huge domino on the belt
    tip = ramp(t, 4.0, 16.0) * 0.0
    add_domino(sc, 0, 64, 200, tilt_deg=0, w=140, h=220, d=40, top_col=(234, 196, 74), bot_col=(226, 92, 66),
               ptop=3, pbot=5, shadow=False)
    # impact sparks are a 2D overlay in opening_frame()
    # small chain along the belt to the left
    add_chain(sc, -640, 68, 190, 8, 62, t, chain_t0, 5.0, w=46, h=84, d=22, cols=((226, 190, 70), (216, 84, 62)), stagger=2.0)


# ------------------------------------------------------------------ film: OPENING (600 frames, 40 s)
OPEN_LEN = 600
LOGO_SUB = "BACK FROM THE BONEYARD"


def opening_frame(t, render=True):
    im = None
    if t < 46:                                               # beige loading card, word by word
        im = Image.new('RGB', (W, H), (198, 180, 136)); d = ImageDraw.Draw(im)
        for i in range(40):
            d.rectangle([i * 8, 150 + (3 if i & 1 else -3), i * 8 + 7, 152 + (3 if i & 1 else -3)], fill=(40, 36, 34))
        for i, wd in enumerate(("NO", "ONE", "CAN", "STOP")):
            if t >= 3 + i * 7:
                text(d, (30, 92, 152, 214)[i], 24, wd, 3, (250, 248, 240), shadow=(70, 58, 40))
        if t >= 30:
            text(d, 0, 74, "MR. DOMINO 2!", 3, (250, 248, 240), center=True, shadow=(70, 58, 40))
        if t >= 38 and (t < 42 or (t // 3) & 1 or True):
            text(d, 0, 170, "NOW LOADING!!", 2, (250, 248, 240), center=True, shadow=(70, 58, 40))
        return im
    if t < 78:                                               # rings of light grow into a white flash
        u = t - 46
        if u >= 26:
            return Image.new('RGB', (W, H), (255, 255, 255))
        im = sky_image((8, 12, 40), (40, 34, 92)); d = ImageDraw.Draw(im)
        g = 18 + u * 4.2
        d.rectangle([160 - g, 120 - g, 160 + g, 120 + g], fill=(246, 240, 255))
        for k in range(6):
            rr = 16 + ((u * 7 + k * 40) % 160)
            br = 110 + 100 * k // 5
            d.ellipse([160 - rr, 120 - rr * 0.8, 160 + rr, 120 + rr * 0.8], outline=(br, br, 255), width=4)
        return im
    fade = 1.0 - ramp(t, 78, 90) if t < 90 else 0.0          # white fade-in from the flash
    if t < 214:                                              # Quick Mart aisle
        u = t - 78
        hx = -640 + u * 7.2
        cam = Camera((hx + 355, 202 + 12 * math.sin(u * 0.08), 215), (hx, 108, 10), 62)
        bg = sky_image((34, 26, 54), (88, 70, 92))
        sc = Scene3D(cam, fog_col=(70, 56, 78), fog_start=650, fog_end=2400)
        scene_quickmart(sc, t, hx, 0, hero_clip=1, chain_t0=8, chain_n=12)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        # top sign
        d.rectangle([0, 0, W, 26], fill=(24, 18, 30))
        text(d, 8, 6, "QUICK MART", 2, (250, 226, 120), shadow=(90, 30, 24))
        text(d, W - 86, 10, "STAGE 1", 1, (240, 236, 220))
        if u < 20:
            im = Image.blend(Image.new('RGB', (W, H), (255, 255, 255)), im, ramp(u, 0, 20)); d = ImageDraw.Draw(im)
    elif t < 326:                                            # Toy Store
        u = t - 214
        hx = 620 - u * 6.4
        cam = Camera((hx - 355, 200 + 12 * math.sin(u * 0.09), 215), (hx, 104, 10), 62)
        bg = sky_image((22, 48, 96), (86, 140, 190))
        sc = Scene3D(cam, fog_col=(64, 108, 152), fog_start=650, fog_end=2500)
        scene_toystore(sc, t, hx, 1, chain_t0=0, chain_n=12)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        d.rectangle([0, 0, W, 26], fill=(18, 34, 66))
        text(d, 8, 6, "TOY STORE", 2, (255, 226, 110), shadow=(80, 36, 20))
        text(d, W - 86, 10, "STAGE 2", 1, (240, 236, 220))
    elif t < 418:                                            # Diner Kitchen
        u = t - 326
        hx = -620 + u * 6.2
        cam = Camera((hx + 355, 200 + 12 * math.sin(u * 0.09), 215), (hx, 106, 10), 62)
        bg = sky_image((54, 26, 22), (150, 86, 62))
        sc = Scene3D(cam, fog_col=(120, 70, 56), fog_start=650, fog_end=2500)
        scene_diner(sc, t, hx, 2, chain_t0=0, chain_n=11)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        d.rectangle([0, 0, W, 26], fill=(72, 22, 20))
        text(d, 8, 6, "DINER KITCHEN", 2, (255, 226, 110), shadow=(80, 30, 20))
        text(d, W - 86, 10, "STAGE 3", 1, (240, 236, 220))
    elif t < 512:                                            # Domino Factory: chain and press
        u = t - 418
        push = u * 1.4
        cam = Camera((30 + push * 0.35, 252, 840 - push * 0.6), (0, 188, 150), 60)
        bg = sky_image((12, 14, 30), (40, 38, 58))
        sc = Scene3D(cam, fog_col=(34, 32, 52), fog_start=750, fog_end=2600)
        scene_factory(sc, t)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        hazard(d, 222, 240)
        d.rectangle([0, 0, W, 26], fill=(18, 18, 34))
        text(d, 8, 6, "DOMINO FACTORY", 2, (255, 226, 110), shadow=(70, 24, 18))
        v = u - 20
        if 16 <= v < 40:                                     # press impact: pop text + sparks
            age = v - 16
            if age < 10:
                text(d, 0, 78, "STAMP!", 3, (255, 250, 232), center=True, shadow=(160, 44, 30))
            for i in range(12):
                a = i * 0.524 + age * 0.12
                rr = 34 + age * 5
                px = 160 + math.cos(a) * rr * 1.3; py = 150 + math.sin(a) * rr * 0.75
                if 4 < px < W - 4 and 30 < py < H - 20:
                    d.rectangle([px, py, px + 3, py + 3], fill=(255, 230, 140))
    elif t < 560:                                            # the chain runs across the city at dusk
        u = t - 512
        im = sky_image((22, 18, 58), (232, 132, 76)); d = ImageDraw.Draw(im)
        # sun + glow
        d.ellipse([196, 96, 268, 168], fill=(255, 214, 130))
        d.ellipse([208, 108, 256, 156], fill=(255, 240, 200))
        draw_stars(d, t, 22, 4, ymax=70)
        # far skyline and near skyline silhouettes with lit windows
        rnd = random.Random(11)
        x = -10
        while x < W:
            bw = rnd.randint(18, 40); bh = rnd.randint(34, 82)
            d.rectangle([x, 176 - bh, x + bw, 186], fill=(58, 44, 86))
            x += bw + rnd.randint(1, 6)
        x = -14
        while x < W:
            bw = rnd.randint(24, 52); bh = rnd.randint(46, 108)
            col = (30, 24, 56)
            d.rectangle([x, 192 - bh, x + bw, 202], fill=col)
            for wy in range(192 - bh + 8, 194, 14):
                for wx in range(x + 5, x + bw - 5, 12):
                    if (wx * 7 + wy * 3 + t // 6) % 5:
                        d.rectangle([wx, wy, wx + 4, wy + 5], fill=(250, 206, 110))
            x += bw + rnd.randint(2, 10)
        d.rectangle([0, 198, W, H], fill=(22, 18, 36))
        cam = Camera((-180 + u * 9, 150, 470), (-120 + u * 9, 96, 0), 62)
        sc = Scene3D(cam, fog_col=(40, 32, 60), fog_start=700, fog_end=2400)
        sc.floor(-1500, -160, 1500, 220, 16, 3, [(44, 36, 68), (34, 28, 54)], y=0)
        add_chain(sc, -560, 0, 40, 13, 92, u, 0, 4.0, w=70, h=126, d=34,
                  cols=((240, 200, 76), (226, 92, 66)), ptop=2, pbot=5, stagger=1.6, max_tilt=80.0)
        sc.flush(im, d)
        text(d, 8, 6, "THE CHAIN RUNS ON!", 2, (255, 228, 120), shadow=(60, 24, 40))
    else:                                                    # the logo card
        u = t - 560
        im = Image.new('RGB', (W, H), (10, 10, 18)); d = ImageDraw.Draw(im)
        for i in range(9):
            yb = 34 + i * 28 + int((u * 0.7) % 28)
            d.polygon([(0, yb), (W, yb - 34), (W, yb - 24), (0, yb + 10)], fill=(52 + i * 3, 12, 16))
        # little domino chain along the bottom
        for i in range(9):
            ang = 18 * math.sin(u * 0.2 + i * 0.5)
            d.rectangle([26 + i * 31, 172, 26 + i * 31 + 18, 172 + 46], fill=(230, 194, 74), outline=(30, 24, 30))
            d.line([26 + i * 31 + 2, 195, 26 + i * 31 + 16, 195], fill=(30, 24, 30), width=2)
            for k in range(2):
                d.ellipse([26 + i * 31 + 6, 180 + k * 8, 26 + i * 31 + 12, 180 + k * 8 + 6], fill=(252, 248, 236))
        text(d, 0, 54, "NO ONE CAN STOP", 2, (250, 248, 240), center=True, shadow=(120, 20, 20))
        d.rectangle([26, 84, W - 26, 87], fill=(240, 190, 60))
        text(d, 0, 94, "MR. DOMINO 2", 4, (255, 218, 76), center=True, shadow=(160, 36, 28), bold=True)
        text(d, 0, 132, LOGO_SUB, 1, (250, 214, 120), center=True, shadow=(90, 20, 18))
        if (u // 4) & 1:
            text(d, 0, 220, "GET READY!", 2, (255, 250, 230), center=True, shadow=(120, 20, 20))
    return im


# ------------------------------------------------------------------ film: ENDINGS (6 x 270 frames, 18 s)
END_LEN = 270
END_TAG_F = 96            # scene 2 starts
END_FIN_F = 190           # scene 3 (finale card) starts


def _hero_finale(im, d, who, t, text_top=True, alpha_fade=False):
    st = HERO_STYLE[who]
    if text_top:
        bubble_text(d, 0, 8, "CONGRATULATIONS!", 2, center=True, top=(255, 232, 110), bot=(222, 140, 40))
    name = HERO_NAMES[who]
    bubble_text(d, 0, 170, name, 2, center=True, top=(255, 255, 250), bot=(210, 214, 224))
    text(d, 0, 196, HERO_TAGS[who], 1, (250, 240, 210), center=True, shadow=(20, 16, 26))
    if (t // 5) & 1 or t > 60:
        text(d, 0, 216, "THE END", 2, (255, 255, 255), center=True, shadow=(90, 30, 40))


def ending_scene(who, t):
    """Returns the PIL frame for character `who` at film frame t."""
    u = t - END_TAG_F
    v = t - END_FIN_F
    st = HERO_STYLE[who]
    deep, mid, acc = st["deep"], st["mid"], st["accent"]
    # ---------------- scene 1: each hero's own vignette (frames 0 .. END_TAG_F)
    if t < END_TAG_F:
        if who == 0:                                         # sunset rooftop finale
            im = sky_image(mix(deep, (116, 44, 74), 0.55), (248, 160, 84)); d = ImageDraw.Draw(im)
            d.ellipse([196, 70, 286, 160], fill=(255, 214, 136)); d.ellipse([210, 84, 272, 146], fill=(255, 242, 204))
            # skyline
            rnd = random.Random(3); x = -8
            while x < W:
                bw = rnd.randint(20, 46); bh = rnd.randint(30, 86)
                d.rectangle([x, 168 - bh, x + bw, 178], fill=(72, 40, 80)); x += bw + rnd.randint(1, 6)
            cam = Camera((-60 + t * 1.6, 168, 500), (-20 + t * 1.2, 104, 0), 62)
            sc = Scene3D(cam, fog_col=(120, 60, 80), fog_start=650, fog_end=2300)
            sc.floor(-900, -180, 900, 240, 12, 3, [(78, 52, 74), (62, 40, 62)], y=0)
            sc.box(-160, 0, 210, 620, 44, 34, (120, 82, 96), top=(160, 116, 124))
            sc.box(300, 0, 208, 40, 110, 44, (120, 82, 96))
            add_chain(sc, -420, 0, 20, 9, 78, t, 10, 4.0, w=58, h=106, d=28, cols=((240, 200, 80), (224, 92, 68)), stagger=1.8, max_tilt=80.0)
            sc.shadow(20, 60, 96, 58)
            heroes().add(sc, 0, (20, 0, 60), yaw_deg=-14 + 10 * math.sin(t * 0.07), clip=2, frame=t // 3, scale=1.12)
            sc.flush(im, d)
            text(d, 8, 6, "HERO 1 OF 6", 1, (250, 240, 200), shadow=(40, 20, 30))
            if t > 8:
                bubble_text(d, 0, 196, "MR. DOMINO", 2, center=True, top=(255, 232, 120), bot=(224, 120, 70))
        elif who == 1:                                       # beach boardwalk sunset
            im = sky_image((46, 108, 152), (252, 190, 130)); d = ImageDraw.Draw(im)
            d.ellipse([40, 84, 104, 148], fill=(255, 232, 168))
            # sea band + wave lines
            d.rectangle([0, 148, W, 184], fill=(26, 104, 132))
            for k in range(5):
                yy = 152 + k * 6
                for xx in range(-20 + int((t * (1 + k * 0.4)) % 40), W, 40):
                    d.line([xx, yy, xx + 16, yy], fill=(120, 190, 200), width=1)
            cam = Camera((-40 + t * 1.5, 166, 500), (-10 + t * 1.0, 100, 0), 62)
            sc = Scene3D(cam, fog_col=(210, 170, 140), fog_start=650, fog_end=2400)
            sc.floor(-900, -180, 900, 240, 10, 3, [(236, 214, 170), (220, 192, 142)], y=0, accent=(244, 228, 190))
            # boardwalk posts and parasol
            for i in range(5):
                sc.box(-360 + i * 150, 0, 190, 22, 120, 22, (132, 94, 62), top=(176, 130, 88))
            sc.box(250, 0, 120, 12, 190, 12, (240, 226, 200), top=(255, 244, 220))
            sc.quad([(170, 190, 120), (330, 190, 120), (330, 208, 120), (170, 208, 120)], (240, 96, 150), lit=False)
            add_chain(sc, -430, 0, 30, 9, 76, t, 8, 4.0, w=56, h=102, d=26, cols=((252, 226, 230), (238, 100, 160)), ptop=3, pbot=4, stagger=1.8, max_tilt=80.0)
            sc.shadow(10, 70, 94, 56)
            heroes().add(sc, 1, (10, 0, 70), yaw_deg=12 - 10 * math.sin(t * 0.08), clip=2, frame=t // 3, scale=1.1)
            sc.flush(im, d)
            text(d, 8, 6, "HERO 2 OF 6", 1, (250, 240, 210), shadow=(20, 50, 70))
            if t > 8:
                bubble_text(d, 0, 196, "MISS DOMINO", 2, center=True, top=(255, 236, 244), bot=(236, 100, 160))
        elif who == 2:                                       # night street, Bruce smashes a domino stack
            im = sky_image((10, 12, 40), (44, 34, 86)); d = ImageDraw.Draw(im)
            d.ellipse([236, 30, 276, 70], fill=(236, 236, 210)); d.ellipse([246, 34, 282, 68], fill=(16, 16, 48))
            draw_stars(d, t, 26, 8, ymax=90)
            bhx = -80 + t * 1.0
            cam = Camera((bhx - 330, 150, 195), (bhx + 160, 88, -90), 64)
            sc = Scene3D(cam, fog_col=(40, 36, 80), fog_start=650, fog_end=2300)
            # road + sidewalks
            sc.floor(-900, -340, 900, 340, 12, 4, [(58, 60, 82), (50, 52, 72)], y=0)
            for i in range(7):
                sc.box(-600 + i * 200, 2, 40, 90, 4, 16, (230, 214, 150), top=(240, 226, 170))
            # brick buildings on both sides of the street with lit windows
            for side in (-1, 1):
                for i in range(4):
                    bx = -480 + i * 290
                    bz = side * 400
                    bh = 300 + ((i * 7 + (side + 1) * 5) % 4) * 54
                    sc.box(bx, 0, bz, 250, bh, 120, (72, 40, 70), top=(100, 62, 92), front=(92, 52, 78))
                    wz = bz - side * 61
                    for r in range(3):
                        for k in range(3):
                            if (i + r + k + (side + 1)) % 3:
                                wx = bx - 76 + k * 76; wy = 80 + r * 78
                                sc.quad([(wx - 18, wy, wz), (wx + 18, wy, wz), (wx + 18, wy + 44, wz), (wx - 18, wy + 44, wz)],
                                        (250, 214, 110) if (r + k) % 2 else (110, 190, 230), lit=False, fog=False)
            # streetlamp
            sc.box(180, 0, 110, 12, 230, 12, (40, 44, 62), top=(80, 86, 110))
            sc.box(180, 230, 110, 46, 16, 30, (250, 226, 130), top=(255, 236, 160))
            # falling stack of dominoes (Bruce knocked them over)
            for i in range(4):
                k = ramp(t, 20 + i * 5, 34 + i * 5)
                add_domino(sc, -200 + i * 70 + k * 110, 0, -20, tilt_deg=(84 if i == 0 else 62) * k, w=58, h=108, d=26,
                           top_col=(244, 240, 230), bot_col=(232, 228, 214), ptop=6, pbot=6)
            sc.shadow(bhx, -40, 104, 62)
            stomp = 6 * abs(math.sin(t * 0.28))
            heroes().add(sc, 2, (bhx, 0, -40), yaw_deg=52, clip=2, frame=t // 3, scale=1.12, bob=stomp * 0.4)
            sc.flush(im, d)
            if t > 24 and t < 60:
                text(d, 0, 38, "SMASH!", 3, (255, 244, 160), center=True, shadow=(110, 40, 30))
            text(d, 8, 6, "HERO 3 OF 6", 1, (250, 240, 210), shadow=(20, 16, 44))
            if t > 8:
                bubble_text(d, 0, 196, "BRUCE", 2, center=True, top=(240, 226, 255), bot=(166, 122, 232))
        elif who == 3:                                       # station platform at night, steam and rails
            im = sky_image((14, 18, 52), (86, 62, 92)); d = ImageDraw.Draw(im)
            draw_stars(d, t, 30, 12, ymax=100)
            cam = Camera((-10 + t * 0.9, 156, 360), (20 + t * 0.5, 100, 50), 62)
            sc = Scene3D(cam, fog_col=(70, 56, 88), fog_start=650, fog_end=2400)
            sc.floor(-1000, -200, 1000, 240, 12, 3, [(196, 176, 150), (150, 130, 110)], y=0, accent=(230, 214, 190))
            # platform canopy: columns and roof beam
            for i in range(5):
                sc.box(-620 + i * 310, 0, 150, 34, 330, 34, (92, 70, 58), top=(132, 104, 84))
            sc.box(0, 330, 150, 1500, 34, 150, (70, 54, 48), top=(104, 80, 66))
            # train on the far track (lit windows)
            for i in range(5):
                cx = -680 + i * 330
                sc.box(cx, 30, -330, 290, 190, 150, (64, 96, 76), top=(90, 130, 100), front=(52, 84, 62))
                for k in range(3):
                    wx = cx - 100 + k * 76
                    sc.quad([(wx, 100, -252), (wx + 56, 100, -252), (wx + 56, 156, -252), (wx, 156, -252)], (250, 220, 130), lit=False, fog=False)
            # steam puffs
            for i in range(7):
                px = int((260 + i * 34 + t * 2) % (W + 80)) - 40
                py = 140 - (i * 11 + t * 1.4) % 70
                rr = 12 + (i % 3) * 6
                d.ellipse([px - rr, py - rr, px + rr, py + rr], fill=(210, 206, 214))
            add_chain(sc, -440, 0, 40, 9, 78, t, 8, 4.0, w=56, h=102, d=26, cols=((244, 168, 86), (120, 76, 196)), ptop=1, pbot=1, stagger=1.8, max_tilt=80.0)
            sc.shadow(20, 76, 94, 56)
            heroes().add(sc, 3, (20, 0, 76), yaw_deg=8 - 8 * math.sin(t * 0.08), clip=1, frame=t // 2, scale=1.08)
            sc.flush(im, d)
            text(d, 8, 6, "HERO 4 OF 6", 1, (250, 240, 210), shadow=(20, 16, 44))
            if t > 8:
                bubble_text(d, 0, 196, "PIERRE", 2, center=True, top=(255, 232, 190), bot=(238, 150, 64))
        elif who == 4:                                       # searchlight night: DAM?0 in the beams
            im = sky_image((6, 8, 16), (26, 32, 26)); d = ImageDraw.Draw(im)
            draw_stars(d, t, 26, 20, ymax=110, col=(240, 236, 190))
            # sweeping searchlight beams
            for k, bx in enumerate((70, 250)):
                ang = math.radians(-70 + 20 * math.sin(t * 0.06 + k * 1.6))
                x1 = bx + math.cos(ang) * 320; y1 = 170 + math.sin(ang) * 320
                d.polygon([(bx - 10, 176), (bx + 10, 176), (x1 + 34, y1), (x1 - 34, y1)], fill=(74, 80, 52))
            cam = Camera((-20 + t * 1.1, 152, 470), (-10 + t * 0.7, 98, 0), 62)
            sc = Scene3D(cam, fog_col=(24, 30, 24), fog_start=650, fog_end=2200)
            sc.floor(-900, -180, 900, 240, 12, 3, [(52, 50, 38), (40, 38, 30)], y=0, accent=(150, 126, 48))
            # ring of dark pillars with gold caps
            for i in range(6):
                a = i * math.pi / 3 + 0.4
                px = math.cos(a) * 380; pz = -30 + math.sin(a) * 120
                sc.box(px, 0, pz, 54, 260, 54, (42, 40, 34), top=(220, 186, 74))
            add_chain(sc, -420, 0, 30, 8, 82, t, 8, 4.0, w=56, h=104, d=26, cols=((244, 216, 96), (140, 196, 120)), ptop=9, pbot=9, stagger=1.8, max_tilt=80.0)
            sc.shadow(10, 66, 96, 58)
            heroes().add(sc, 4, (10, 0, 66), yaw_deg=6 * math.sin(t * 0.06), clip=0, frame=t // 4, scale=1.1)
            sc.flush(im, d)
            text(d, 8, 6, "HERO 5 OF 6", 1, (250, 240, 200), shadow=(20, 20, 16))
            if t > 8:
                bubble_text(d, 0, 196, "D-M-?0", 2, center=True, top=(255, 238, 140), bot=(222, 176, 52))
        else:                                                # AIDOM: chrome corridor with neon rings
            im = sky_image((4, 12, 36), (16, 52, 96)); d = ImageDraw.Draw(im)
            draw_stars(d, t, 46, 30, ymax=170, col=(180, 236, 255))
            cam = Camera((-30 + t * 1.4, 150, 500), (-10 + t * 0.9, 104, 0), 62)
            sc = Scene3D(cam, fog_col=(10, 40, 80), fog_start=650, fog_end=2400)
            sc.floor(-1000, -200, 1000, 240, 12, 3, [(24, 74, 110), (16, 52, 84)], y=0, accent=(90, 220, 255))
            # neon ring gates (boxes forming portals)
            for i in range(4):
                gx = -520 + i * 300
                sc.box(gx - 110, 0, 60, 22, 250, 22, (26, 96, 150), top=(90, 220, 255))
                sc.box(gx + 110, 0, 60, 22, 250, 22, (26, 96, 150), top=(90, 220, 255))
                sc.box(gx, 250, 60, 242, 22, 22, (26, 96, 150), top=(90, 220, 255))
            add_chain(sc, -440, 0, 30, 9, 78, t, 8, 4.0, w=56, h=102, d=26, cols=((210, 230, 242), (84, 190, 236)), ptop=1, pbot=0, stagger=1.8, max_tilt=80.0)
            sc.shadow(20, 72, 94, 56, col=(6, 24, 44))
            heroes().add(sc, 5, (20, 0, 72), yaw_deg=6 * math.sin(t * 0.07), clip=2, frame=t // 3, scale=1.12)
            sc.flush(im, d)
            # antenna glow
            gx, gy, gz = 20, 0, 72
            # project an approximate orb position above the head
            q = cam.project((gx, 238, gz))
            if q:
                r = 5 + 2 * math.sin(t * 0.3)
                d.ellipse([q[0] - r * 2, q[1] - r * 2, q[0] + r * 2, q[1] + r * 2], fill=(70, 190, 240))
                d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=(220, 250, 255))
            text(d, 8, 6, "HERO 6 OF 6", 1, (220, 246, 255), shadow=(8, 26, 50))
            if t > 8:
                bubble_text(d, 0, 196, "AIDOM", 2, center=True, top=(226, 248, 255), bot=(80, 190, 236))
        return im
    # ---------------- scene 2: the mother domino falls, the chain runs through all stages (tint per hero)
    if t < END_FIN_F:
        im = sky_image(deep, mid); d = ImageDraw.Draw(im)
        if who in (4, 5):
            draw_stars(d, t, 34, 7 + who, ymax=140)
        if who == 3:
            d.rectangle([0, 148, W, 180], fill=(26, 104, 132))
        cam = Camera((-20 + u * 0.9, 168, 520), (0 + u * 0.5, 120, 120), 62)
        sc = Scene3D(cam, fog_col=deep, fog_start=700, fog_end=2400)
        sc.floor(-1200, -140, 1200, 260, 12, 3, [shade_c(mid, 0.62), shade_c(deep, 1.15)], y=0)
        # giant golden mother domino falls
        drop = ramp(u, 14, 58)
        tilt = -62 * drop
        add_domino(sc, -40, 0, 150, tilt_deg=tilt, w=150, h=270, d=46, top_col=(244, 210, 92), bot_col=(230, 106, 74), ptop=3, pbot=5, ink=(34, 24, 26))
        # row of coloured stage dominoes that light up in turn
        for i, (nm, col) in enumerate(STAGE_DEFS):
            k = ramp(u, 18 + i * 6, 30 + i * 6)
            add_domino(sc, 250 + i * 62, 0, 60 + (i % 2) * 40, tilt_deg=70 * k, w=42, h=84, d=20,
                       top_col=shade_c(col, 1.25), bot_col=(240, 230, 206), ptop=1, pbot=1, shadow=False)
        # hero beside the mother domino, cheering
        sc.shadow(110, 80, 90, 56)
        heroes().add(sc, who, (110, 0, 80), yaw_deg=-10, clip=2, frame=t // 3, scale=1.02)
        sc.flush(im, d)
        if u < 56:
            if u >= 4:
                text(d, 0, 10, "THE MOTHER DOMINO FALLS!", 2, (250, 248, 240), center=True, shadow=(20, 14, 26))
        else:
            text(d, 0, 8, "THE CITY IS SAFE...", 2, (250, 248, 240), center=True, shadow=(20, 14, 26))
            text(d, 0, 30, "FOR NOW!", 2, (255, 226, 110), center=True, shadow=(20, 14, 26))
        if u >= 30:
            text(d, 0, 62, "THE CHAIN RUNS THROUGH", 1, (255, 226, 110), center=True, shadow=(20, 14, 26))
        if u >= 40:
            text(d, 0, 76, "ALL SEVEN STAGES!", 1, (255, 226, 110), center=True, shadow=(20, 14, 26))
        return im
    # ---------------- scene 3: per-hero finale card
    if who == 1:
        im = sky_image((46, 100, 140), (246, 178, 130))
    elif who == 4:
        im = sky_image((8, 12, 10), (38, 52, 34))
    elif who == 5:
        im = sky_image((4, 12, 36), (20, 70, 120))
    else:
        im = sky_image(deep, mid)
    d = ImageDraw.Draw(im)
    draw_stars(d, t, 36, 3 + who, ymax=150, col=(240, 240, 255) if who not in (0, 1, 3) else (255, 236, 200))
    cam = Camera((0, 132, 470), (0, 108, 0), 62)
    sc = Scene3D(cam, fog_col=mid, fog_start=700, fog_end=2600)
    sc.floor(-700, -160, 700, 200, 10, 3, [shade_c(mid, 0.55), shade_c(deep, 1.1)], y=0)
    sc.shadow(0, 40, 100, 60, col=shade_c(deep, 0.6))
    heroes().add(sc, who, (0, 0, 40), yaw_deg=8 * math.sin(v * 0.08), clip=2, frame=t // 3, scale=1.22)
    sc.flush(im, d)
    if who == 5:
        q = cam.project((0, 272, 40))
        if q:
            r = 6 + 2 * math.sin(t * 0.3)
            d.ellipse([q[0] - r * 2, q[1] - r * 2, q[0] + r * 2, q[1] + r * 2], fill=(70, 190, 240))
            d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=(220, 250, 255))
    _hero_finale(im, d, who, v)
    # fade to black at the end
    if v > END_LEN - END_FIN_F - 16:
        k = ramp(v, END_LEN - END_FIN_F - 16, END_LEN - END_FIN_F - 2)
        im = Image.blend(im, Image.new('RGB', (W, H), (0, 0, 0)), k)
    return im


# ------------------------------------------------------------------ film: STAFF (1050 frames, 70 s)
STAFF_LEN = 1050
STAFF_GAP = 19
STAFF_LINES = [
    "*NO ONE CAN STOP MR. DOMINO 2", "",
    "*GAME DESIGN AND PROGRAMMING", "NOTAREAL GAME STUDIO", "",
    "*ORIGINAL GAME", "NO ONE CAN STOP MR. DOMINO", "1998", "",
    "*CAST", "MR. DOMINO   MISS DOMINO", "BRUCE   PIERRE   D-M-?0", "AIDOM   THE CHROME ONE", "",
    "*STAGES", "QUICK MART   TOY STORE", "DINER KITCHEN   VIDEO ARCADE", "BEACH BOARDWALK   TRAIN STATION", "DOMINO FACTORY   BATTLEFIELD", "",
    "*MOVIES", "RENDERED 3D FILMS", "MDEC PICTURE, XA SOUND", "",
    "*MUSIC", "12 - C4", "",
    "*STAGE ART", "THE SEVEN NEW STAGES", "AND THE HIDDEN BATTLEFIELD", "",
    "*SOUND EFFECTS", "THE ORIGINAL GAME'S SE BANK", "",
    "*THANK YOU FOR PLAYING!", "ALL SEVEN STAGES ARE CLEAR.", "AIDOM, THE CHROME ONE, IS YOURS.", "SEE YOU IN THE NEXT CHAIN!", "",
]


def staff_frame(t):
    im = sky_image((4, 6, 22), (22, 22, 60)); d = ImageDraw.Draw(im)
    draw_stars(d, t, 54, 5, ymax=200, drift=t * 0.02)
    # slowly rotating 3D domino in the backdrop
    cam = Camera((0, 150, 560), (0, 120, 0), 62)
    sc = Scene3D(cam, fog_col=(16, 16, 44), fog_start=800, fog_end=2600)
    sc.floor(-1200, -100, 1200, 420, 12, 4, [(18, 22, 46), (14, 18, 38)], y=-120)
    yaw = (t * 0.9) % 360
    add_domino(sc, 150, -40, 190, yaw_deg=yaw, tilt_deg=8 * math.sin(t * 0.04), w=150, h=280, d=46,
               top_col=(240, 204, 84), bot_col=(222, 96, 70), ptop=3, pbot=5, shadow=False)
    add_domino(sc, -180, -60, 240, yaw_deg=-yaw * 0.7, tilt_deg=6 * math.sin(t * 0.05 + 1), w=90, h=170, d=30,
               top_col=(120, 190, 236), bot_col=(236, 238, 244), ptop=1, pbot=0, shadow=False)
    sc.flush(im, d)
    # darkened centre band behind the credits for legibility (the 3D backdrop shows through)
    im.paste(Image.blend(im.crop((46, 0, W - 46, H)), Image.new('RGB', (W - 92, H), (8, 8, 22)), 0.66), (46, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 46, H], fill=(20, 20, 48))
    d.rectangle([W - 46, 0, W, H], fill=(20, 20, 48))
    span = H + 40 + len(STAFF_LINES) * STAFF_GAP
    y0 = H + 10 - (t * span) // STAFF_LEN
    for i, line in enumerate(STAFF_LINES):
        if not line:
            continue
        y = y0 + i * STAFF_GAP
        if y < -14 or y > H:
            continue
        if line.startswith('*'):
            sc_ = 2 if i == 0 else 1
            if i == 0:
                bubble_text(d, 0, y, line[1:], 2, center=True, top=(255, 232, 110), bot=(224, 140, 40))
            else:
                text(d, 0, y, line[1:], 1, (255, 222, 90), center=True, shadow=(60, 30, 14))
        else:
            text(d, 0, y, line, 1, (244, 244, 236), center=True)
    d.rectangle([0, 222, W, H], fill=(6, 6, 18))
    if (t // 6) & 1:
        text(d, 0, 227, "THE END", 1, (255, 226, 120), center=True)
    return im


# ------------------------------------------------------------------ film table + frame dispatch
FILMS = [
    ("OPENING", OPEN_LEN, lambda t: opening_frame(t)),
    ("ENDING0", END_LEN, lambda t: ending_scene(0, t)),
    ("ENDING1", END_LEN, lambda t: ending_scene(1, t)),
    ("ENDING2", END_LEN, lambda t: ending_scene(2, t)),
    ("ENDING3", END_LEN, lambda t: ending_scene(3, t)),
    ("ENDING4", END_LEN, lambda t: ending_scene(4, t)),
    ("ENDING5", END_LEN, lambda t: ending_scene(5, t)),
    ("STAFF", STAFF_LEN, lambda t: staff_frame(t)),
]
FILM_BY_NAME = {f[0]: f for f in FILMS}


def preview(outdir, film=None, frames=None):
    os.makedirs(outdir, exist_ok=True)
    for name, n, fn in FILMS:
        if film and name != film.upper():
            continue
        fs = frames or [int(n * k) for k in (0.06, 0.25, 0.5, 0.75, 0.94)]
        tiles = []
        for f in fs:
            im = fn(f)
            im.save(os.path.join(outdir, "%s_%04d.png" % (name.lower(), f)))
            tiles.append(im.resize((W // 2, H // 2)))
        sheet = Image.new("RGB", (W // 2 * len(tiles), H // 2), (0, 0, 0))
        for i, im in enumerate(tiles):
            sheet.paste(im, (i * (W // 2), 0))
        sheet.save(os.path.join(outdir, "%s_sheet.png" % name.lower()))
        print(name, "preview frames", fs)


if __name__ == '__main__':
    args = sys.argv[1:]
    out = "/tmp/films_prev"; film = None; frames = None
    i = 0
    while i < len(args):
        if args[i] == "--preview":
            out = args[i + 1]; i += 2
        elif args[i] == "--film":
            film = args[i + 1]; i += 2
        elif args[i] == "--frames":
            frames = [int(x) for x in args[i + 1].split(",")]; i += 2
        else:
            raise SystemExit("unknown argument: " + args[i])
    preview(out, film, frames)
