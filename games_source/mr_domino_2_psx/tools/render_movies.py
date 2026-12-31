#!/usr/bin/env python3
"""Rendered 3D-style frames for the Mr. Domino 2 films (320x240, 15 fps).

The old films were flat 2D pixel cards.  This module draws every frame from a small pure-Python
software 3D renderer: perspective camera, per-face directional lighting, depth sorting, distance
fog, polygon fills through Pillow, real hero meshes and animation clips from build_assets_local
(chars.bin, aidom.bin, anim_1..6.bin + their 4bpp sheets), plus procedural 3D sets (Quick Mart,
Toy Store, Diner Kitchen, Domino Factory, rooftops, beach, street, station, searchlight night,
chrome laboratory, skyline).

Tools/make_movies.py renders the frames and encodes them to PSX .STR (MDEC + XA) films:
OPENING.STR (~40 s), ENDING0..ENDING5.STR (~25 s each, one per hero: Mr. Domino, Miss Domino,
Bruce, Pierre, D-M-?0, AIDOM; each ends on the Mother Domino falling in the Domino Factory) and
STAFF.STR (~2 minutes).  Every film has its own audio cut from the owner's seven songs.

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

    def _facing(self, p0, p1, p2):
        """Unit normal of the plane (p0,p1,p2) pointing toward the camera eye."""
        ux, uy, uz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        bx, by, bz = p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]
        nx, ny, nz = uy * bz - uz * by, uz * bx - ux * bz, ux * by - uy * bx
        l = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
        nx /= l; ny /= l; nz /= l
        cx = p0[0] - self.cam.eye[0]; cy = p0[1] - self.cam.eye[1]; cz = p0[2] - self.cam.eye[2]
        if nx * cx + ny * cy + nz * cz > 0:
            nx, ny, nz = -nx, -ny, -nz
        return nx, ny, nz

    def tex_quad(self, p0, p1, p2, p3, base, nx=6, ny=2, accent=None, seed=0, inset=0.10, bump=1.2):
        """A textured-look wall/panel: base quad split into nx by ny inset tiles with grout lines, a light top
        strip and highlight/speckle slivers.  p0 bottom-left, p1 bottom-right, p2 top-right, p3 top-left."""
        self.quad([p0, p1, p2, p3], shade_c(base, 0.86))
        nrm = self._facing(p0, p1, p2)

        def B(u, v, off=0.0):
            ax = p0[0] + (p1[0] - p0[0]) * u; ay = p0[1] + (p1[1] - p0[1]) * u; az = p0[2] + (p1[2] - p0[2]) * u
            bx = p3[0] + (p2[0] - p3[0]) * u; by = p3[1] + (p2[1] - p3[1]) * u; bz = p3[2] + (p2[2] - p3[2]) * u
            return (ax + (bx - ax) * v + nrm[0] * off, ay + (by - ay) * v + nrm[1] * off, az + (bz - az) * v + nrm[2] * off)
        gu = inset / nx; gv = inset / ny
        for j in range(ny):
            for i in range(nx):
                h = (i * 7 + j * 13 + seed * 5 + i * j) & 31
                c = shade_c(base, 0.92 + (h & 3) * 0.045)
                if accent and ((i + j * 2 + seed) % 5 == 0):
                    c = mix(c, accent, 0.50)
                u0 = i / float(nx) + gu; u1 = (i + 1) / float(nx) - gu
                v0 = j / float(ny) + gv; v1 = (j + 1) / float(ny) - gv
                self.quad([B(u0, v0, bump), B(u1, v0, bump), B(u1, v1, bump), B(u0, v1, bump)], c, lit=False)
                self.quad([B(u0, v1 - gv * 0.8, bump * 1.15), B(u1, v1 - gv * 0.8, bump * 1.15), B(u1, v1, bump * 1.15), B(u0, v1, bump * 1.15)],
                          shade_c(c, 1.14), lit=False)
                if h & 4:
                    self.quad([B(u0, v0, bump * 1.3), B(u1, v0, bump * 1.3), B(u1, v0 + gv * 1.5, bump * 1.3), B(u0, v0 + gv * 1.5, bump * 1.3)],
                              shade_c(c, 0.82), lit=False)
                if (h & 7) == 3:
                    um = (u0 + u1) / 2; vm = (v0 + v1) / 2; su = (u1 - u0) * 0.30; sv = (v1 - v0) * 0.30
                    self.quad([B(um - su, vm, bump * 1.4), B(um, vm - sv, bump * 1.4), B(um + su, vm, bump * 1.4), B(um, vm + sv, bump * 1.4)],
                              shade_c(c, 0.72), lit=False)

    def tex_wall(self, p0, p1, p2, p3, base, nx=8, ny=3, accent=None, seed=0, inset=0.12):
        self.tex_quad(p0, p1, p2, p3, base, nx, ny, accent, seed, inset)

    def floor(self, x0, z0, x1, z1, nx, nz, cols, y=0.0, checker=True, accent=None, tex=True):
        """Textured-look tiled floor: nx by nz tiles, each a grout-edged slab with a random shade, a grain strip
        and (on every third tile) an accent motif, so the floor reads as laid boards instead of one flat colour."""
        dx = (x1 - x0) / float(nx); dz = (z1 - z0) / float(nz)
        for j in range(nz):
            for i in range(nx):
                c = cols[(i + j * checker) & 1] if checker else cols[0]
                if accent and (i % 4 == 0 or j % 4 == 0):
                    c = mix(c, accent, 0.35)
                xa = x0 + i * dx; xb = xa + dx; za = z0 + j * dz; zb = za + dz
                h = (i * 7 + j * 13 + i * j * 3) & 31
                c = shade_c(c, 0.93 + (h & 3) * 0.035)
                self.quad([(xa, y, za), (xa, y, zb), (xb, y, zb), (xb, y, za)], shade_c(c, 0.84))
                if not tex:
                    continue
                gx = dx * 0.08; gz = dz * 0.08
                fc = shade_c(c, 1.04)
                self.quad([(xa + gx, y + 0.8, za + gz), (xa + gx, y + 0.8, zb - gz), (xb - gx, y + 0.8, zb - gz), (xb - gx, y + 0.8, za + gz)], fc, lit=False)
                if h & 4:
                    self.quad([(xa + gx, y + 1.0, za + gz), (xb - gx, y + 1.0, zb - gz * 3.0), (xb - gx, y + 1.0, zb - gz * 2.2), (xa + gx, y + 1.0, za + gz * 0.8)],
                              shade_c(fc, 1.10), lit=False)
                else:
                    self.quad([(xa + gx, y + 1.0, zb - gz * 2.2), (xb - gx, y + 1.0, zb - gz * 2.2), (xb - gx, y + 1.0, zb - gz), (xa + gx, y + 1.0, zb - gz)],
                              shade_c(fc, 0.88), lit=False)
                if accent and (h & 7) == 3:
                    mx = (xa + xb) / 2.0; mz = (za + zb) / 2.0; s = min(dx, dz) * 0.20
                    self.quad([(mx - s, y + 1.2, mz), (mx, y + 1.2, mz - s), (mx + s, y + 1.2, mz), (mx, y + 1.2, mz + s)],
                              accent, lit=False)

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
             "THE ACE - COOL HEAD", "THE MYSTERY - NO ONE KNOWS", "THE MACHINE - NEVER TIRES, HALF REFUNDS"]
# each hero's own beat in the factory finale of their ending film (one line, 34 glyphs or fewer)
HERO_BEATS = ["MR. DOMINO LIGHTS THE LAST SWITCH.", "MISS DOMINO SPINS THE LINE HOME.",
              "BRUCE STOMPS THE PRESS TO SILENCE.", "PIERRE CATCHES THE LAST TRAIN OUT.",
              "D-M-?0 TURNS THE MASTER KEY.", "AIDOM NEVER TIRES. THE LINE IS DONE."]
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


# ------------------------------------------------------------------ small 3D props (textured-look set dressing)
def prop_crate(sc, x, z, w=80, h=80, col=(156, 112, 68), yaw=0.0, y=0.0):
    """A wooden crate: darkened body, lighter lid rim, corner posts and a front cross brace."""
    sc.box(x, y, z, w, h, w, col, yaw=yaw, top=shade_c(col, 1.22), front=shade_c(col, 0.95))
    ca, sa = math.cos(yaw), math.sin(yaw)
    hw = w / 2.0
    fz = hw + 0.5
    p = [(x + (-hw) * ca - fz * sa, y + h * 0.12, z + (-hw) * sa + fz * ca), (x + hw * ca - fz * sa, y + h * 0.12, z + hw * sa + fz * ca),
         (x + hw * ca - fz * sa, y + h * 0.88, z + hw * sa + fz * ca), (x + (-hw) * ca - fz * sa, y + h * 0.88, z + (-hw) * sa + fz * ca)]
    sc.quad(p, shade_c(col, 0.70), lit=False)
    for k in range(2):
        bx = -hw + 6 + k * (w - 12)
        sc.box(x + bx * ca, y, z + bx * sa, 7, h + 3, w + 4, shade_c(col, 0.78), yaw=yaw, top=shade_c(col, 1.1))
    sc.quad([(x - hw * 0.7 * ca - fz * sa, y + h * 0.2, z - hw * 0.7 * sa + fz * ca), (x + hw * 0.7 * ca - fz * sa, y + h * 0.78, z + hw * 0.7 * sa + fz * ca),
             (x + hw * 0.65 * ca - fz * sa, y + h * 0.84, z + hw * 0.65 * sa + fz * ca), (x - hw * 0.75 * ca - fz * sa, y + h * 0.26, z - hw * 0.75 * sa + fz * ca)],
            shade_c(col, 1.05), lit=False)


def prop_barrel(sc, x, z, r=34, h=92, col=(120, 84, 150), bands=(210, 196, 150), yaw=0.0, y=0.0, sides=8):
    """A round drum/barrel: faceted body with top and bottom hoop bands and a darker lid."""
    for k in range(sides):
        a0 = 2 * math.pi * k / sides + yaw; a1 = 2 * math.pi * (k + 1) / sides + yaw
        x0, z0 = x + math.cos(a0) * r, z + math.sin(a0) * r; x1, z1 = x + math.cos(a1) * r, z + math.sin(a1) * r
        sc.quad([(x0, y, z0), (x1, y, z1), (x1, y + h, z1), (x0, y + h, z0)], shade_c(col, 0.86 + 0.10 * (k & 1)))
        for by in (y + h * 0.14, y + h * 0.80):
            sc.quad([(x0 * 0.99 + x * 0.01, by, z0 * 0.99 + z * 0.01), (x1 * 0.99 + x * 0.01, by, z1 * 0.99 + z * 0.01),
                     (x1 * 0.99 + x * 0.01, by + h * 0.07, z1 * 0.99 + z * 0.01), (x0 * 0.99 + x * 0.01, by + h * 0.07, z0 * 0.99 + z * 0.01)], bands, lit=False)
        sc.tri((x, y + h, z), (x0, y + h, z0), (x1, y + h, z1), shade_c(col, 1.25))


def prop_lamp(sc, x, z, y0=0.0, h=210, shade=(250, 226, 130), post=(46, 44, 58), r=30):
    """A hanging/work lamp: dark post, a glowing shade box and a light pool quad on the floor."""
    sc.box(x, y0, z, 9, h, 9, post, top=shade_c(post, 1.4))
    sc.box(x, y0 + h, z, r * 2, 22, r * 2, shade, top=shade_c(shade, 1.15))
    sc.quad([(x - r * 2.2, y0 + 1.0, z - r * 1.6), (x + r * 2.2, y0 + 1.0, z - r * 1.6), (x + r * 2.2, y0 + 1.0, z + r * 1.6), (x - r * 2.2, y0 + 1.0, z + r * 1.6)],
            mix(shade, (90, 80, 60), 0.55), lit=False, fog=False)


def prop_pillar(sc, x, z, w=70, h=330, col=(72, 70, 94), cap=None, y=0.0, stripe=None):
    """A square column with a lighter cap and base plinth, and an optional hazard-stripe collar."""
    sc.box(x, y, z, w, h, w, col, top=cap or shade_c(col, 1.25))
    sc.box(x, y, z, w + 16, 16, w + 16, shade_c(col, 0.7), top=shade_c(col, 1.05))
    if stripe:
        sc.box(x, y + h - 46, z, w + 6, 20, w + 6, stripe, top=stripe)


def prop_rug(sc, x, z, w, d, col, border, y=0.8, yaw=0.0, seed=0):
    """A flat rug: dark border, inner field and a diamond motif (all slightly above the floor)."""
    ca, sa = math.cos(yaw), math.sin(yaw)

    def P(lx, lz, yy):
        return (x + lx * ca - lz * sa, yy, z + lx * sa + lz * ca)
    hw, hd = w / 2.0, d / 2.0
    sc.quad([P(-hw, -hd, y), P(-hw, hd, y), P(hw, hd, y), P(hw, -hd, y)], border, lit=False)
    sc.quad([P(-hw * 0.86, -hd * 0.82, y + 0.3), P(-hw * 0.86, hd * 0.82, y + 0.3), P(hw * 0.86, hd * 0.82, y + 0.3), P(hw * 0.86, -hd * 0.82, y + 0.3)], col, lit=False)
    for k in range(3):
        s = 0.62 - k * 0.20
        c = mix(col, border, 0.35 + 0.2 * k) if k else shade_c(col, 1.2)
        sc.quad([P(-hw * s, 0, y + 0.6), P(0, -hd * s, y + 0.6), P(hw * s, 0, y + 0.6), P(0, hd * s, y + 0.6)], c, lit=False)


def prop_poster(sc, x, y, z, w, h, col, ink=(250, 232, 180), yaw=0.0, frame=(40, 34, 44)):
    """A framed poster/banner on a wall (flat, no lighting)."""
    ca, sa = math.cos(yaw), math.sin(yaw)

    def P(lx, ly):
        return (x + lx * ca, y + ly, z + lx * sa)
    sc.quad([P(-w / 2 - 6, -6), P(w / 2 + 6, -6), P(w / 2 + 6, h + 6), P(-w / 2 - 6, h + 6)], frame, lit=False, fog=False)
    sc.quad([P(-w / 2, 0), P(w / 2, 0), P(w / 2, h), P(-w / 2, h)], col, lit=False, fog=False)
    for k in range(3):
        yy = h * (0.24 + k * 0.24)
        sc.quad([P(-w * 0.34, yy), P(w * (0.34 - k * 0.14), yy), P(w * (0.34 - k * 0.14), yy + h * 0.10), P(-w * 0.34, yy + h * 0.10)], ink, lit=False, fog=False)


def orbit_cam(t, cx, cz, mid, ang0, ang1, r0, r1, h0, h1, ty=100.0, tz=None, fov=62.0, ease=True):
    """Camera that swings around a point (cx, cz) along an angle/radius/height arc as the shot plays."""
    u = clamp(t)
    if ease:
        u = u * u * (3 - 2 * u)
    a = math.radians(ang0 + (ang1 - ang0) * u)
    r = r0 + (r1 - r0) * u
    h = h0 + (h1 - h0) * u
    eye = (cx + math.cos(a) * r, h, cz + math.sin(a) * r)
    tgt = (cx + mid[0], ty, (cz if tz is None else tz) + mid[1])
    return Camera(eye, tgt, fov)


def subtitle(d, s, y=216, col=(250, 244, 214)):
    """Small story subtitle at the bottom of a film frame (outlined, no caption box)."""
    text(d, 0, y + 1, s, 1, (20, 16, 24), center=True)
    text(d, 0, y, s, 1, col, center=True)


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
    # back wall: tiled panels, a lit sign band and framed posters
    sc.tex_wall((-1500, 0, -560), (1500, 0, -560), (1500, 420, -560), (-1500, 420, -560), (78, 66, 86), 12, 4, accent=(112, 92, 112), seed=1)
    sc.quad([(-1500, 300, -558), (1500, 300, -558), (1500, 360, -558), (-1500, 360, -558)], (196, 60, 48), lit=False)
    for i in range(6):
        sc.quad([(-1420 + i * 500, 312, -556), (-1330 + i * 500, 312, -556), (-1330 + i * 500, 348, -556), (-1420 + i * 500, 348, -556)], (250, 226, 150), lit=False)
    for i, pc in enumerate(((240, 196, 80), (90, 170, 210), (230, 96, 90), (120, 190, 120))):
        prop_poster(sc, -1120 + i * 720, 190, -556, 150, 84, pc, frame=(46, 38, 48))
    prop_rug(sc, 0, 60, 620, 300, (150, 68, 62), (236, 214, 160), y=1.0)
    for lx in (-760, 0, 760):
        prop_lamp(sc, lx, -430, 0.0, 300, (250, 228, 150), r=34)
    prop_crate(sc, 1230, 300, 96, 90, (150, 112, 68), yaw=0.3)
    prop_crate(sc, 1330, 250, 74, 70, (132, 98, 60), yaw=-0.2)
    prop_barrel(sc, -1320, 250, 44, 96, (150, 70, 60), (236, 214, 150))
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
    sc.tex_wall((-1500, 0, -600), (1500, 0, -600), (1500, 430, -600), (-1500, 430, -600), (48, 78, 128), 10, 3, accent=(196, 150, 76), seed=2)
    for i, pc in enumerate(((240, 120, 110), (250, 206, 100), (110, 190, 230), (130, 200, 140))):
        prop_poster(sc, -1100 + i * 760, 300, -596, 170, 88, pc, ink=(250, 246, 230), frame=(28, 40, 66))
    prop_rug(sc, 0, 40, 700, 330, (236, 204, 120), (60, 110, 170), y=1.0, yaw=0.0)
    for lx in (-800, 800):
        prop_lamp(sc, lx, -470, 0.0, 320, (255, 236, 160), r=36)
    prop_crate(sc, -1330, 330, 90, 90, (226, 78, 64), yaw=0.2)
    prop_crate(sc, 1320, 300, 86, 86, (242, 198, 70), yaw=-0.2)
    prop_barrel(sc, 1380, 150, 46, 92, (84, 168, 208), (240, 224, 150), sides=10)
    prop_barrel(sc, -1390, 140, 42, 84, (226, 130, 206), (240, 224, 150), sides=10)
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
    sc.tex_wall((-1500, 0, -620), (1500, 0, -620), (1500, 440, -620), (-1500, 440, -620), (52, 86, 86), 12, 4, accent=(210, 190, 150), seed=3)
    # lower wall tiles band, red and cream
    for i in range(15):
        sc.quad([(-1500 + i * 200, 20, -618), (-1340 + i * 200, 20, -618), (-1340 + i * 200, 170, -618), (-1500 + i * 200, 170, -618)],
                (222, 210, 184) if i % 2 else (176, 62, 56), lit=False)
    prop_rug(sc, 60, 80, 640, 300, (86, 120, 110), (240, 222, 186), y=1.0)
    for lx in (-820, 820):
        prop_lamp(sc, lx, -480, 0.0, 310, (255, 232, 150), r=34)
    prop_crate(sc, -1310, 320, 90, 84, (176, 62, 56), yaw=0.2)
    prop_barrel(sc, 1330, 260, 40, 88, (210, 214, 214), (150, 70, 60))
    prop_barrel(sc, 1380, 340, 34, 72, (210, 214, 214), (150, 70, 60))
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


def scene_factory(sc, t, hero_x=None, chain_t0=0.0, stamp=True, big=True):
    """Domino Factory: a textured dark hall with hazard-collared pillars, pipes, consoles, a roller conveyor
    and (stamp=True) the giant press coming down on a huge domino."""
    sc.floor(-1400, -540, 1400, 540, 14, 6, [(74, 70, 94), (52, 50, 72)], accent=(120, 88, 56))
    sc.tex_wall((-1400, 0, -540), (1400, 0, -540), (1400, 600, -540), (-1400, 600, -540), (34, 34, 58), 12, 5, accent=(70, 70, 106), seed=4)
    # hazard kerb strip along the back wall and two long pipes
    for i in range(14):
        c = (196, 160, 62) if i % 2 else (38, 34, 46)
        sc.quad([(-1400 + i * 200, 1.2, -540), (-1400 + i * 200, 1.2, -500), (-1300 + i * 200, 1.2, -500), (-1300 + i * 200, 1.2, -540)], c, lit=False)
    for py in (336, 416):
        sc.box(0, py, -520, 2800, 20, 20, (58, 62, 92), top=(98, 104, 144))
    # columns with hazard collars
    for i in range(6):
        prop_pillar(sc, -1250 + i * 500, -430, 84, 470, (50, 52, 82), (78, 82, 122), stripe=(216, 178, 70))
    # tool boards and warning posters on the wall
    for i, pc in enumerate(((240, 200, 70), (220, 90, 70), (110, 160, 220), (240, 200, 70))):
        prop_poster(sc, -1000 + i * 640, 210, -538, 150, 84, pc, ink=(28, 26, 40), frame=(70, 74, 104))
    # conveyor table with rollers and legs
    sc.box(0, 0, 190, 1500, 56, 250, (40, 40, 60), top=(92, 90, 114), front=(150, 120, 60))
    for i in range(20):
        sc.box(-690 + i * 72, 58, 190, 22, 10, 220, (186, 152, 58), top=(226, 192, 88))
    for lx in (-650, -220, 220, 650):
        sc.box(lx, 0, 300, 26, 58, 26, (52, 52, 74), top=(86, 86, 116))
    if stamp:
        v = (t - 20)
        drop = clamp(v / 14.0); rise = clamp((v - 36) / 18.0)
        py = 300 - int(150 * drop) + int(150 * rise)
        shake = 5 if 14 <= v < 30 and (v % 2) else 0
        for sx in (-150, 150):
            sc.box(sx + shake, 0, 190, 60, 500, 150, (74, 78, 110), top=(112, 118, 158), front=(60, 62, 92))
            sc.box(sx + shake, 100, 196, 70, 22, 160, (196, 160, 62), top=(224, 190, 84))
        sc.box(shake, 460, 190, 400, 64, 170, (90, 94, 130), top=(126, 132, 176))
        sc.box(0 + shake, py + 140, 190, 196, 66, 136, (196, 160, 62), top=(226, 192, 86), front=(170, 134, 48))
        sc.box(0 + shake, py + 206, 190, 60, 40, 60, (64, 62, 80), top=(100, 98, 120))
    # the huge domino on the belt
    if big:
        add_domino(sc, 0, 68, 200, tilt_deg=0, w=140, h=220, d=40, top_col=(234, 196, 74), bot_col=(226, 92, 66), ptop=3, pbot=5, shadow=False)
    # control consoles by the wall with lit panels
    for cx in (-520, 520):
        sc.box(cx, 0, -420, 230, 112, 92, (52, 54, 82), top=(84, 88, 122), front=(44, 46, 72))
        for k in range(4):
            sc.quad([(cx - 88 + k * 44, 70, -373), (cx - 62 + k * 44, 70, -373), (cx - 62 + k * 44, 98, -373), (cx - 88 + k * 44, 98, -373)],
                    (250, 206, 90) if k % 2 else (90, 210, 220), lit=False, fog=False)
    # small chain along the belt to the left
    if chain_t0 is not None:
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
        cam = orbit_cam(u / 136.0, hx, 0, (0, 20), 80, 36, 430, 300, 178, 252, ty=104 + 10 * math.sin(u * 0.07), fov=65 - 4 * u / 136.0)
        bg = sky_image((34, 26, 54), (88, 70, 92))
        sc = Scene3D(cam, fog_col=(70, 56, 78), fog_start=650, fog_end=2400)
        scene_quickmart(sc, t, hx, 0, hero_clip=1, chain_t0=8, chain_n=12)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        # top sign
        d.rectangle([0, 0, W, 26], fill=(24, 18, 30))
        text(d, 8, 6, "QUICK MART", 2, (250, 226, 120), shadow=(90, 30, 24))
        subtitle(d, "BACK FROM THE BONEYARD, THE LINE RETURNS.")
        if u < 20:
            im = Image.blend(Image.new('RGB', (W, H), (255, 255, 255)), im, ramp(u, 0, 20)); d = ImageDraw.Draw(im)
    elif t < 326:                                            # Toy Store
        u = t - 214
        hx = 620 - u * 6.4
        cam = orbit_cam(u / 112.0, hx, 0, (0, 20), 102, 142, 440, 310, 246, 172, ty=102 + 10 * math.sin(u * 0.08), fov=65 - 4 * u / 112.0)
        bg = sky_image((22, 48, 96), (86, 140, 190))
        sc = Scene3D(cam, fog_col=(64, 108, 152), fog_start=650, fog_end=2500)
        scene_toystore(sc, t, hx, 1, chain_t0=0, chain_n=12)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        d.rectangle([0, 0, W, 26], fill=(18, 34, 66))
        text(d, 8, 6, "TOY STORE", 2, (255, 226, 110), shadow=(80, 36, 20))
        subtitle(d, "THE TOY SHELVES POINT TO THE DOMINO FACTORY.")
    elif t < 418:                                            # Diner Kitchen
        u = t - 326
        hx = -620 + u * 6.2
        cam = orbit_cam(u / 92.0, hx, 0, (0, 20), 78, 34, 440, 310, 182, 256, ty=104 + 10 * math.sin(u * 0.08), fov=65 - 4 * u / 92.0)
        bg = sky_image((54, 26, 22), (150, 86, 62))
        sc = Scene3D(cam, fog_col=(120, 70, 56), fog_start=650, fog_end=2500)
        scene_diner(sc, t, hx, 2, chain_t0=0, chain_n=11)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        d.rectangle([0, 0, W, 26], fill=(72, 22, 20))
        text(d, 8, 6, "DINER KITCHEN", 2, (255, 226, 110), shadow=(80, 30, 20))
        subtitle(d, "THE MOTHER DOMINO IS CALLING FROM THE FACTORY.")
    elif t < 512:                                            # Domino Factory: chain and press
        u = t - 418
        cam = Camera((36 + u * 0.55, 318 - u * 1.15, 900 - u * 3.4), (0, 176 - u * 0.2, 170), 63 - u * 0.09)
        bg = sky_image((12, 14, 30), (40, 38, 58))
        sc = Scene3D(cam, fog_col=(34, 32, 52), fog_start=750, fog_end=2600)
        scene_factory(sc, t)
        im = bg; d = ImageDraw.Draw(im)
        sc.flush(im, d)
        hazard(d, 222, 240)
        d.rectangle([0, 0, W, 26], fill=(18, 18, 34))
        text(d, 8, 6, "DOMINO FACTORY", 2, (255, 226, 110), shadow=(70, 24, 18))
        subtitle(d, "AT THE FACTORY THE MOTHER DOMINO WAITS.", y=207)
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
        d.rectangle([0, 176, W, 202], fill=(22, 18, 36))
        cam = orbit_cam(u / 48.0, -60, 0, (70, 6), 104, 62, 520, 390, 128, 214, ty=92, fov=64)
        sc = Scene3D(cam, fog_col=(40, 32, 60), fog_start=700, fog_end=2400)
        sc.floor(-1500, -160, 1500, 220, 16, 3, [(48, 40, 74), (34, 28, 54)], y=0, accent=(120, 84, 60))
        for lx in (-620, 40, 700):
            prop_lamp(sc, lx, 120, 0.0, 190, (250, 222, 130), r=26)
        add_chain(sc, -560, 0, 40, 13, 92, u, 0, 4.0, w=70, h=126, d=34,
                  cols=((240, 200, 76), (226, 92, 66)), ptop=2, pbot=5, stagger=1.6, max_tilt=80.0)
        sc.flush(im, d)
        d.rectangle([0, 0, W, 26], fill=(24, 18, 44))
        text(d, 8, 6, "THE CHAIN RUNS ON!", 2, (255, 228, 120), shadow=(60, 24, 40))
        subtitle(d, "ONE LINE MUST REACH THE FACTORY.")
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
        text(d, 0, 146, "THE LINE REACHES THE MOTHER DOMINO.", 1, (236, 226, 200), center=True, shadow=(60, 16, 16))
        if (u // 4) & 1:
            text(d, 0, 220, "GET READY!", 2, (255, 250, 230), center=True, shadow=(120, 20, 20))
    return im


# ------------------------------------------------------------------ film: ENDINGS (6 x 375 frames, 25 s)
# Three acts per hero: the hero's own vignette (0..END_ACT1), the Mother Domino falling in the Domino
# Factory with the hero's own beat (END_ACT1..END_ACT2), then the finale card over the factory with the
# fallen Mother Domino (END_ACT2..END_LEN).  No hero/stage counter captions.
END_LEN = 375
END_ACT1 = 132
END_ACT2 = 300


def _hero_finale(im, d, who, t, text_top=True):
    if text_top:
        bubble_text(d, 0, 8, "CONGRATULATIONS!", 2, center=True, top=(255, 232, 110), bot=(222, 140, 40))
    name = HERO_NAMES[who]
    bubble_text(d, 0, 166, name, 2, center=True, top=(255, 255, 250), bot=(210, 214, 224))
    text(d, 0, 193, HERO_TAGS[who], 1, (250, 240, 210), center=True, shadow=(20, 16, 26))
    text(d, 0, 207, HERO_BEATS[who], 1, (255, 226, 130), center=True, shadow=(20, 16, 26))
    if (t // 5) & 1 or t > 48:
        text(d, 0, 221, "THE END", 2, (255, 255, 255), center=True, shadow=(90, 30, 40))


def ending_scene(who, t):
    """Returns the PIL frame for character `who` at film frame t."""
    st = HERO_STYLE[who]
    deep, mid, acc = st["deep"], st["mid"], st["accent"]
    # ---------------- act 1: each hero's own vignette (textured set, moving camera)
    if t < END_ACT1:
        u = t / float(END_ACT1)
        wob = math.sin(t * 0.06)
        if who == 0:                                         # sunset rooftop finale
            im = sky_image(mix(deep, (116, 44, 74), 0.55), (248, 160, 84)); d = ImageDraw.Draw(im)
            d.ellipse([196, 70, 286, 160], fill=(255, 214, 136)); d.ellipse([210, 84, 272, 146], fill=(255, 242, 204))
            rnd = random.Random(3); x = -8
            while x < W:
                bw = rnd.randint(20, 46); bh = rnd.randint(30, 86)
                d.rectangle([x, 168 - bh, x + bw, 178], fill=(72, 40, 80)); x += bw + rnd.randint(1, 6)
            cam = orbit_cam(u, 0, 40, (0, 10), 118, 64, 520, 380, 148, 214, ty=102 + 8 * math.sin(t * 0.05), fov=64)
            sc = Scene3D(cam, fog_col=(120, 60, 80), fog_start=650, fog_end=2300)
            sc.floor(-900, -180, 900, 240, 12, 3, [(84, 56, 78), (62, 40, 62)], y=0, accent=(150, 90, 80))
            sc.box(-160, 0, 215, 680, 44, 38, (120, 82, 96), top=(164, 120, 128), front=(100, 68, 82))
            for i in range(6):
                sc.box(-450 + i * 150, 44, 215, 12, 54, 12, (154, 114, 118), top=(190, 144, 140))
            sc.box(380, 0, 255, 136, 196, 136, (96, 70, 90), top=(150, 112, 124), front=(84, 60, 80), back=(74, 52, 72))
            sc.box(380, 196, 255, 156, 16, 156, (70, 52, 70), top=(124, 92, 104))
            prop_crate(sc, -330, 150, 84, 78, (150, 108, 80), yaw=0.3)
            prop_lamp(sc, 250, 150, 0.0, 190, (250, 222, 140), r=26)
            prop_rug(sc, 20, 62, 360, 170, (150, 60, 66), (240, 196, 96), y=1.0)
            add_chain(sc, -430, 0, 20, 9, 78, t, 10, 4.6, w=58, h=106, d=28, cols=((240, 200, 80), (224, 92, 68)), stagger=1.8, max_tilt=80.0)
            sc.shadow(20, 60, 96, 58)
            heroes().add(sc, 0, (20, 0, 60), yaw_deg=-14 + 20 * wob, clip=2, frame=t // 3, scale=1.12)
            sc.flush(im, d)
            if t > 8:
                bubble_text(d, 0, 196, "MR. DOMINO", 2, center=True, top=(255, 232, 120), bot=(224, 120, 70))
        elif who == 1:                                       # beach boardwalk at sunset
            im = sky_image((46, 108, 152), (252, 190, 130)); d = ImageDraw.Draw(im)
            d.ellipse([40, 80, 108, 148], fill=(255, 232, 168)); d.ellipse([52, 92, 96, 136], fill=(255, 246, 212))
            d.rectangle([0, 148, W, 186], fill=(26, 104, 132))
            for k in range(1, 7):
                d.rectangle([0, 148 + k * 6, W, 149 + k * 6], fill=(44 + k * 8, 128 + k * 8, 148 + k * 4))
            for k in range(5):
                yy = 154 + k * 6
                for xx in range(-20 + int((t * (1 + k * 0.4)) % 40), W, 40):
                    d.line([xx, yy, xx + 16, yy], fill=(130, 200, 210), width=1)
            cam = orbit_cam(u, 10, 40, (0, 10), 74, 124, 520, 390, 136, 208, ty=100 + 8 * wob, fov=64)
            sc = Scene3D(cam, fog_col=(214, 176, 144), fog_start=650, fog_end=2400)
            sc.floor(-900, -180, 900, 240, 12, 3, [(236, 214, 170), (214, 184, 134)], y=0, accent=(246, 230, 192))
            for i in range(6):
                sc.box(-390 + i * 156, 0, 220, 24, 128 + (i & 1) * 14, 24, (132, 94, 62), top=(178, 132, 90), front=(112, 78, 52))
            sc.box(250, 0, 118, 14, 196, 14, (240, 226, 200), top=(255, 244, 220))
            sc.quad([(168, 190, 118), (332, 190, 118), (332, 210, 118), (168, 210, 118)], (240, 96, 150), lit=False)
            sc.quad([(168, 210, 118), (332, 210, 118), (300, 232, 118), (200, 232, 118)], (250, 220, 230), lit=False)
            prop_crate(sc, -260, 130, 86, 70, (240, 236, 224), yaw=0.25)
            prop_barrel(sc, -330, 110, 26, 30, (120, 200, 220), (250, 236, 210), y=70, sides=10)
            prop_rug(sc, 10, 66, 340, 170, (240, 176, 200), (200, 76, 136), y=1.0)
            add_chain(sc, -430, 0, 30, 9, 76, t, 8, 4.2, w=56, h=102, d=26, cols=((252, 226, 230), (238, 100, 160)), ptop=3, pbot=4, stagger=1.8, max_tilt=80.0)
            sc.shadow(10, 70, 94, 56)
            heroes().add(sc, 1, (10, 0, 70), yaw_deg=12 - 22 * wob, clip=2, frame=t // 3, scale=1.1)
            sc.flush(im, d)
            if t > 8:
                bubble_text(d, 0, 196, "MISS DOMINO", 2, center=True, top=(255, 236, 244), bot=(236, 100, 160))
        elif who == 2:                                       # night street, Bruce smashes a domino stack
            im = sky_image((10, 12, 40), (44, 34, 86)); d = ImageDraw.Draw(im)
            d.ellipse([236, 30, 276, 70], fill=(236, 236, 210)); d.ellipse([246, 34, 282, 68], fill=(16, 16, 48))
            draw_stars(d, t, 28, 8, ymax=90)
            bhx = -80 + t * 1.15
            cam = Camera((bhx - 340 - 30 * math.sin(t * 0.04), 152 + 30 * math.sin(t * 0.05), 205 + 60 * math.sin(t * 0.035)), (bhx + 160, 88, -90), 64)
            sc = Scene3D(cam, fog_col=(40, 36, 80), fog_start=650, fog_end=2300)
            sc.floor(-900, -340, 900, 340, 14, 5, [(62, 64, 88), (48, 50, 70)], y=0, accent=(126, 110, 80))
            for i in range(8):
                sc.box(-660 + i * 190, 1.5, 40, 86, 4, 16, (230, 214, 150), top=(244, 230, 176))
            for bz in (196, -196):
                for i in range(5):
                    sc.box(-660 + i * 300, 0, bz, 240, 22, 40, (120, 112, 120), top=(164, 152, 152))
            for side in (-1, 1):
                for i in range(4):
                    bx = -480 + i * 290; bz = side * 430
                    bh = 300 + ((i * 7 + (side + 1) * 5) % 4) * 54
                    sc.box(bx, 0, bz, 250, bh, 120, (72, 40, 70), top=(100, 62, 92), front=(92, 52, 78))
                    wz = bz - side * 61
                    for r in range(3):
                        for k in range(3):
                            if (i + r + k + (side + 1)) % 3:
                                wx = bx - 76 + k * 76; wy = 80 + r * 78
                                sc.quad([(wx - 18, wy, wz), (wx + 18, wy, wz), (wx + 18, wy + 44, wz), (wx - 18, wy + 44, wz)],
                                        (250, 214, 110) if (r + k) % 2 else (110, 190, 230), lit=False, fog=False)
            prop_lamp(sc, 180, 112, 0.0, 236, (250, 226, 130), r=30)
            prop_barrel(sc, 300, 160, 34, 74, (70, 84, 110), (160, 170, 190))
            prop_barrel(sc, 360, 176, 30, 62, (70, 84, 110), (160, 170, 190))
            for i in range(4):
                k = ramp(t, 20 + i * 5, 34 + i * 5)
                add_domino(sc, -200 + i * 70 + k * 110, 0, -20, tilt_deg=(84 if i == 0 else 62) * k, w=58, h=108, d=26,
                           top_col=(244, 240, 230), bot_col=(232, 228, 214), ptop=6, pbot=6)
            fl = clamp((t - 26) / 14.0)
            if 0 < fl < 1:
                prop_crate(sc, -320 - fl * 160, -60 - fl * 40, 54, 50, (250, 190, 90), yaw=fl * 1.6, y=30 + 90 * math.sin(fl * math.pi))
            sc.shadow(bhx, -40, 104, 62)
            stomp = 6 * abs(math.sin(t * 0.28))
            heroes().add(sc, 2, (bhx, 0, -40), yaw_deg=52, clip=2, frame=t // 3, scale=1.12, bob=stomp * 0.4)
            sc.flush(im, d)
            if 24 < t < 60:
                text(d, 0, 38, "SMASH!", 3, (255, 244, 160), center=True, shadow=(110, 40, 30))
            if t > 8:
                bubble_text(d, 0, 196, "BRUCE", 2, center=True, top=(240, 226, 255), bot=(166, 122, 232))
        elif who == 3:                                       # station platform at night, steam and rails
            im = sky_image((14, 18, 52), (86, 62, 92)); d = ImageDraw.Draw(im)
            draw_stars(d, t, 32, 12, ymax=100)
            cam = Camera((-16 + t * 0.9, 150 + t * 0.55, 372 - t * 0.55), (24 + t * 0.5, 100, 50), 63)
            sc = Scene3D(cam, fog_col=(70, 56, 88), fog_start=650, fog_end=2400)
            sc.floor(-1000, -200, 1000, 240, 14, 4, [(196, 176, 150), (146, 126, 106)], y=0, accent=(232, 216, 192))
            for i in range(5):
                sc.box(-620 + i * 310, 0, 150, 34, 334, 34, (92, 70, 58), top=(136, 106, 86), front=(74, 56, 46))
            sc.box(0, 334, 150, 1500, 34, 150, (70, 54, 48), top=(108, 84, 68))
            for i in range(3):
                sc.box(-420 + i * 420, 0, -60, 230, 46, 60, (110, 84, 66), top=(150, 118, 92))
            for i in range(5):
                cx = -680 + i * 330
                sc.box(cx, 30, -330, 290, 190, 150, (64, 96, 76), top=(90, 130, 100), front=(52, 84, 62))
                for k in range(3):
                    wx = cx - 100 + k * 76
                    sc.quad([(wx, 100, -252), (wx + 56, 100, -252), (wx + 56, 156, -252), (wx, 156, -252)], (250, 220, 130), lit=False, fog=False)
                sc.box(cx, 30, -254, 30, 190, 6, (46, 70, 56))
            prop_crate(sc, 330, 110, 64, 58, (140, 104, 76), yaw=0.2)
            prop_crate(sc, 392, 96, 48, 44, (120, 88, 64), yaw=-0.2)
            prop_lamp(sc, -230, 130, 0.0, 250, (250, 226, 150), r=30)
            for i in range(7):
                px = int((240 + i * 34 + t * 2) % (W + 80)) - 40
                py = 140 - (i * 11 + t * 1.4) % 70
                rr = 12 + (i % 3) * 6
                d.ellipse([px - rr, py - rr, px + rr, py + rr], fill=(210, 206, 214))
            add_chain(sc, -440, 0, 40, 9, 78, t, 8, 4.2, w=56, h=102, d=26, cols=((244, 168, 86), (120, 76, 196)), ptop=1, pbot=1, stagger=1.8, max_tilt=80.0)
            sc.shadow(20, 76, 94, 56)
            heroes().add(sc, 3, (20, 0, 76), yaw_deg=8 - 10 * wob, clip=1, frame=t // 2, scale=1.08)
            sc.flush(im, d)
            if t > 8:
                bubble_text(d, 0, 196, "PIERRE", 2, center=True, top=(255, 232, 190), bot=(238, 150, 64))
        elif who == 4:                                       # searchlight night: D-M-?0 in the beams
            im = sky_image((6, 8, 16), (26, 32, 26)); d = ImageDraw.Draw(im)
            draw_stars(d, t, 26, 20, ymax=110, col=(240, 236, 190))
            for k, bx in enumerate((70, 250)):
                ang = math.radians(-70 + 20 * math.sin(t * 0.06 + k * 1.6))
                x1 = bx + math.cos(ang) * 320; y1 = 170 + math.sin(ang) * 320
                d.polygon([(bx - 10, 176), (bx + 10, 176), (x1 + 34, y1), (x1 - 34, y1)], fill=(74, 80, 52))
            cam = orbit_cam(u, -10, 40, (0, 10), 104, 62, 520, 385, 128, 204, ty=98 + 7 * wob, fov=64)
            sc = Scene3D(cam, fog_col=(24, 30, 24), fog_start=650, fog_end=2200)
            sc.floor(-900, -180, 900, 240, 12, 3, [(58, 56, 42), (38, 36, 28)], y=0, accent=(160, 132, 52))
            for i in range(6):
                a = i * math.pi / 3 + 0.4
                px = math.cos(a) * 390; pz = -30 + math.sin(a) * 120
                prop_pillar(sc, px, pz, 58, 264, (44, 42, 36), (224, 190, 78), stripe=(160, 134, 52))
            prop_crate(sc, -260, 120, 80, 72, (150, 128, 60), yaw=0.3)
            prop_crate(sc, -300, 190, 60, 56, (110, 96, 48), yaw=-0.2)
            prop_barrel(sc, 300, 150, 38, 84, (80, 90, 50), (232, 200, 96))
            prop_rug(sc, 10, 66, 350, 170, (70, 92, 50), (240, 208, 90), y=1.0)
            add_chain(sc, -420, 0, 30, 8, 82, t, 8, 4.2, w=56, h=104, d=26, cols=((244, 216, 96), (140, 196, 120)), ptop=9, pbot=9, stagger=1.8, max_tilt=80.0)
            sc.shadow(10, 66, 96, 58)
            heroes().add(sc, 4, (10, 0, 66), yaw_deg=10 * wob, clip=0, frame=t // 4, scale=1.1)
            sc.flush(im, d)
            if t > 8:
                bubble_text(d, 0, 196, "D-M-?0", 2, center=True, top=(255, 238, 140), bot=(222, 176, 52))
        else:                                                # AIDOM: chrome corridor with neon rings
            im = sky_image((4, 12, 36), (16, 52, 96)); d = ImageDraw.Draw(im)
            draw_stars(d, t, 46, 30, ymax=170, col=(180, 236, 255))
            cam = orbit_cam(u, 0, 50, (0, 10), 100, 58, 520, 385, 142, 216, ty=100 + 8 * wob, fov=64)
            sc = Scene3D(cam, fog_col=(10, 40, 80), fog_start=650, fog_end=2400)
            sc.floor(-1000, -200, 1000, 240, 14, 4, [(30, 82, 122), (16, 52, 84)], y=0, accent=(90, 220, 255))
            for i in range(4):
                gx = -520 + i * 300
                sc.box(gx - 110, 0, 60, 22, 250, 22, (26, 96, 150), top=(90, 220, 255))
                sc.box(gx + 110, 0, 60, 22, 250, 22, (26, 96, 150), top=(90, 220, 255))
                sc.box(gx, 250, 60, 242, 22, 22, (26, 96, 150), top=(90, 220, 255))
                sc.box(gx, 0, 60, 242, 10, 30, (20, 70, 110), top=(60, 170, 220))
            prop_pillar(sc, -250, 170, 46, 190, (30, 84, 130), (120, 226, 255), stripe=(90, 220, 255))
            prop_pillar(sc, 250, 170, 46, 190, (30, 84, 130), (120, 226, 255), stripe=(90, 220, 255))
            prop_rug(sc, 10, 66, 350, 170, (40, 110, 160), (90, 220, 255), y=1.0)
            add_chain(sc, -440, 0, 30, 9, 78, t, 8, 4.2, w=56, h=102, d=26, cols=((210, 230, 242), (84, 190, 236)), ptop=1, pbot=0, stagger=1.8, max_tilt=80.0)
            sc.shadow(20, 72, 94, 56, col=(6, 24, 44))
            heroes().add(sc, 5, (20, 0, 72), yaw_deg=8 * wob, clip=2, frame=t // 3, scale=1.12)
            sc.flush(im, d)
            q = cam.project((20, 238, 72))
            if q:
                r = 5 + 2 * math.sin(t * 0.3)
                d.ellipse([q[0] - r * 2, q[1] - r * 2, q[0] + r * 2, q[1] + r * 2], fill=(70, 190, 240))
                d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=(220, 250, 255))
            if t > 8:
                bubble_text(d, 0, 196, "AIDOM", 2, center=True, top=(226, 248, 255), bot=(80, 190, 236))
        return im
    # ---------------- act 2: the Mother Domino falls in the factory, the hero's beat, the stage row lights
    if t < END_ACT2:
        u = t - END_ACT1
        un = u / float(END_ACT2 - END_ACT1)
        push = smooth(un)
        im = sky_image(deep, mid); d = ImageDraw.Draw(im)
        if who in (4, 5):
            draw_stars(d, t, 30, 7 + who, ymax=110)
        cam = Camera((-150 + 290 * push, 332 - 116 * push, 740 - 300 * push), (12, 148 - 18 * push, 140), 63 - 5 * push)
        sc = Scene3D(cam, fog_col=shade_c(deep, 1.0), fog_start=700, fog_end=2800)
        scene_factory(sc, t, stamp=False, big=False, chain_t0=None)
        drop = ramp(u, 12, 54)
        tilt = -66 * drop
        after = u > 54
        add_domino(sc, -112, 0, 162, tilt_deg=tilt + (5 * abs(math.sin(u * 0.5)) if after and u < 70 else 0), w=172, h=304, d=52,
                   top_col=(246, 212, 94), bot_col=(230, 106, 74), ptop=3, pbot=5, ink=(34, 24, 26))
        stages8 = STAGE_DEFS + [("THE TOY-SOLDIER PLAY ROOM", (210, 140, 90))]
        for i, (nm, col) in enumerate(stages8):
            k = ramp(u, 16 + i * 5, 28 + i * 5)
            add_domino(sc, 236 + (i % 4) * 68, 0, 40 + (i // 4) * 96, tilt_deg=72 * k, w=44, h=88, d=20,
                       top_col=shade_c(col, 1.3), bot_col=(242, 234, 214), ptop=1, pbot=1, shadow=False)
        if who == 2:
            prop_crate(sc, 250, 40, 72, 66, (150, 112, 68), yaw=0.4)
        elif who == 1:
            prop_rug(sc, 112, 96, 300, 150, (236, 176, 196), (240, 96, 170), y=1.2)
        elif who == 3:
            prop_rug(sc, 112, 96, 300, 150, (240, 170, 90), (120, 76, 196), y=1.2)
        elif who == 4:
            prop_rug(sc, 112, 96, 300, 150, (240, 214, 96), (110, 190, 120), y=1.2)
        elif who == 5:
            prop_rug(sc, 112, 96, 300, 150, (150, 210, 240), (90, 220, 255), y=1.2)
        else:
            prop_rug(sc, 112, 96, 300, 150, (230, 110, 90), (255, 214, 96), y=1.2)
        sc.shadow(112, 92, 98, 60, col=shade_c(deep, 0.5))
        heroes().add(sc, who, (112, 0, 92), yaw_deg=-12 + 10 * math.sin(u * 0.07), clip=2 if who != 2 else 1, frame=t // 3, scale=1.04)
        if who == 5:
            q = cam.project((112, 250, 92))
            if q:
                r = 5 + 2 * math.sin(u * 0.3)
                d.ellipse([q[0] - r * 2, q[1] - r * 2, q[0] + r * 2, q[1] + r * 2], fill=(70, 190, 240))
                d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=(220, 250, 255))
        sc.flush(im, d)
        if 50 <= u < 78:
            age = u - 50
            for i in range(14):
                a = i * 0.449 + age * 0.11
                rr = 30 + age * 4.6
                px = 130 + math.cos(a) * rr * 1.5; py = 150 + math.sin(a) * rr * 0.7
                if 4 < px < W - 4 and 30 < py < H - 34:
                    d.rectangle([px, py, px + 3, py + 3], fill=(255, 234, 150))
        if u < 56:
            if u >= 4:
                text(d, 0, 8, "THE MOTHER DOMINO FALLS!", 2, (250, 248, 240), center=True, shadow=(20, 14, 26))
            if u >= 26:
                subtitle(d, "THE LINE REACHES THE FACTORY.", y=32, col=(255, 226, 110))
        else:
            text(d, 0, 8, "THE LINE IS COMPLETE!", 2, (255, 232, 110), center=True, shadow=(20, 14, 26))
            subtitle(d, HERO_BEATS[who], y=34, col=(250, 246, 232))
            if u >= 98:
                subtitle(d, "THE CITY IS SAFE... FOR NOW!", y=52, col=(250, 246, 232))
        return im
    # ---------------- act 3: finale card over the factory, the fallen Mother Domino behind the hero
    v = t - END_ACT2
    span = END_LEN - END_ACT2
    if who == 1:
        im = sky_image((34, 78, 110), (180, 120, 96))
    elif who == 4:
        im = sky_image((8, 12, 10), (38, 52, 34))
    elif who == 5:
        im = sky_image((4, 12, 36), (20, 70, 120))
    else:
        im = sky_image(shade_c(deep, 0.95), shade_c(mid, 0.72))
    d = ImageDraw.Draw(im)
    draw_stars(d, t, 34, 3 + who, ymax=120, col=(240, 240, 255) if who not in (0, 1, 3) else (255, 236, 200))
    cam = Camera((-18 + v * 0.45, 176 - v * 0.35, 512 - v * 1.0), (0, 118, 60), 61)
    sc = Scene3D(cam, fog_col=shade_c(deep, 1.0), fog_start=700, fog_end=2700)
    scene_factory(sc, 30, stamp=False, big=False, chain_t0=None)
    add_domino(sc, -192, 0, 196, tilt_deg=-74, w=172, h=304, d=52, top_col=(246, 212, 94), bot_col=(230, 106, 74), ptop=3, pbot=5, shadow=False)
    add_domino(sc, 196, 0, 214, tilt_deg=68, w=70, h=130, d=28, top_col=shade_c(acc, 1.2), bot_col=(240, 232, 210), ptop=2, pbot=2, shadow=False)
    sc.shadow(0, 72, 104, 64, col=shade_c(deep, 0.5))
    heroes().add(sc, who, (0, 0, 72), yaw_deg=8 * math.sin(v * 0.09), clip=2, frame=t // 3, scale=1.2)
    sc.flush(im, d)
    if who == 5:
        q = cam.project((0, 272, 72))
        if q:
            r = 6 + 2 * math.sin(t * 0.3)
            d.ellipse([q[0] - r * 2, q[1] - r * 2, q[0] + r * 2, q[1] + r * 2], fill=(70, 190, 240))
            d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=(220, 250, 255))
    _hero_finale(im, d, who, v)
    if v > span - 16:
        k = ramp(v, span - 16, span - 2)
        im = Image.blend(im, Image.new('RGB', (W, H), (0, 0, 0)), k)
    return im


# ------------------------------------------------------------------ film: STAFF (~2 minutes)
STAFF_LEN = 1900
STAFF_GAP = 19
STAFF_LINES = [
    # the game title is the one heading drawn at double size: split over two lines so it fits the 320-pixel picture
    "*NO ONE CAN STOP", "*MR. DOMINO 2", "",
    "*BACK FROM THE BONEYARD", "",
    "*GAME DESIGN AND PROGRAMMING", "NOTAREAL GAME STUDIO", "",
    "*CAST", "MR. DOMINO   MISS DOMINO", "BRUCE   PIERRE   D-M-?0", "AIDOM   THE CHROME ONE", "",
    "*STAGES", "QUICK MART   TOY STORE", "DINER KITCHEN   VIDEO ARCADE", "BEACH BOARDWALK   TRAIN STATION", "DOMINO FACTORY   BATTLEFIELD", "",
    "*STAGE RULES", "FREEZER   LIFT SHELF   SPILL", "SCREEN FLIP   HIGH TIDE", "TIMETABLE   CONVEYOR   PLAY ROOM", "",
    "*AIDOM", "NEVER TIRES - HALF REFUNDS", "",
    "*MUSIC", "THE OWNER'S SEVEN SONGS", "PLAYED AS CD-DA TRACKS", "",
    "*MOVIES", "RENDERED 3D FILMS", "MDEC PICTURE, XA SOUND", "",
    "*STAGE ART", "EIGHT STAGES AND A PLAY ROOM", "",
    "*THANK YOU FOR PLAYING!", "THE LINE REACHED THE MOTHER DOMINO.", "SEE YOU IN THE NEXT CHAIN!", "",
]


def staff_big(i, line):
    """True for the double-size bubble heading lines: the first two entries are the two lines of the game title."""
    return line.startswith('*') and i < 2


def staff_fit_check():
    """Return the staff-roll lines that are too wide for the 320-pixel picture (uses the same rule as staff_frame).

    The dark side bands take 46 pixels each side, so a line must be at most W - 92 wide, plus 2 pixels of
    outline on each side for the bubble lines.
    """
    bad = []
    for i, line in enumerate(STAFF_LINES):
        if not line:
            continue
        big = staff_big(i, line)
        s = line[1:] if line.startswith('*') else line
        if tw(s, 2 if big else 1) + (4 if big else 0) > W - 92:
            bad.append(line)
    return bad


def staff_frame(t):
    im = sky_image((4, 6, 22), (22, 22, 60)); d = ImageDraw.Draw(im)
    draw_stars(d, t, 54, 5, ymax=200, drift=t * 0.02)
    # slowly orbiting 3D backdrop: the fallen gold domino, a row of stage dominoes and hazard pillars
    ang = math.radians(118 + 36 * math.sin(t * 0.0045))
    cam = Camera((math.cos(ang) * 520, 176 + 30 * math.sin(t * 0.006), 90 + math.sin(ang) * 520), (0, 120, 90), 62)
    sc = Scene3D(cam, fog_col=(16, 16, 44), fog_start=800, fog_end=2600)
    sc.floor(-1200, -140, 1200, 420, 12, 4, [(24, 28, 56), (16, 20, 42)], y=-30, accent=(50, 46, 86))
    for px in (-620, 620):
        prop_pillar(sc, px, 300, 90, 420, (32, 34, 62), (60, 64, 100), stripe=(196, 160, 62))
    add_domino(sc, -170, -30, 210, yaw_deg=(t * 0.8) % 360, tilt_deg=8 * math.sin(t * 0.04), w=150, h=280, d=46,
               top_col=(240, 204, 84), bot_col=(222, 96, 70), ptop=3, pbot=5, shadow=False)
    add_domino(sc, 120, -30, 250, yaw_deg=-(t * 0.55) % 360, tilt_deg=6 * math.sin(t * 0.05 + 1), w=90, h=170, d=30,
               top_col=(120, 190, 236), bot_col=(236, 238, 244), ptop=1, pbot=0, shadow=False)
    for i, (nm, col) in enumerate(STAGE_DEFS + [("PLAY ROOM", (210, 140, 90))]):
        add_domino(sc, -330 + i * 94, -30, 330, tilt_deg=(0 if (t // 30 + i) % 2 else 56), w=34, h=66, d=16,
                   top_col=shade_c(col, 1.3), bot_col=(240, 232, 210), ptop=1, pbot=1, shadow=False)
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
            if staff_big(i, line):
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
    if args == ["--check"]:
        bad = staff_fit_check()
        for line in bad:
            print("too wide for the picture:", line)
        print("staff roll lines fit" if not bad else "%d staff roll lines too wide" % len(bad))
        raise SystemExit(1 if bad else 0)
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
