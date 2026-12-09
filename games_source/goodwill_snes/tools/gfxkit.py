"""Building blocks for Super Moonlight Holler's art: palettes, a deduplicating 4bpp tile set with
flip detection, 16x16 metatiles drawn as pixel pictures, and sprite sheets."""
from __future__ import annotations

import random

from snesgfx import pal_bytes, tile4


class Palette:
    """16 colours; index 0 is transparent / backdrop."""

    def __init__(self, cols):
        cols = list(cols)
        assert len(cols) <= 16, len(cols)
        self.cols = cols + [(255, 0, 255)] * (16 - len(cols))

    def bytes(self):
        return pal_bytes(self.cols)


def _flipx(px):
    return [px[y * 8 + (7 - x)] for y in range(8) for x in range(8)]


def _flipy(px):
    return [px[(7 - y) * 8 + x] for y in range(8) for x in range(8)]


class TileSet:
    """8x8 4bpp tiles with deduplication (including flipped copies)."""

    def __init__(self, first=0, limit=1024):
        self.first = first
        self.limit = limit
        self.data = []
        self.index = {}

    def add(self, px):
        key = tuple(px)
        if key in self.index:
            return self.index[key]
        for fl, fpx in ((0x4000, _flipx(px)), (0x8000, _flipy(px)), (0xC000, _flipy(_flipx(px)))):
            k = tuple(fpx)
            if k in self.index:
                t = self.index[k]
                return (t & 0x3FF) | ((t & 0xC000) ^ fl)
        n = self.first + len(self.data)
        if n >= self.first + self.limit:
            raise ValueError("tile set full")
        self.data.append(tile4(px))
        self.index[key] = n
        return n

    def bytes(self):
        return b"".join(self.data)


class Pic:
    """A small picture of colour indices, with drawing helpers."""

    def __init__(self, w, h, fill=0):
        self.w, self.h = w, h
        self.px = [[fill] * w for _ in range(h)]

    def set(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h and c is not None:
            self.px[y][x] = c

    def get(self, x, y):
        return self.px[y][x]

    def rect(self, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.set(x, y, c)

    def disc(self, cx, cy, r, c):
        for y in range(int(cy - r - 1), int(cy + r + 2)):
            for x in range(int(cx - r - 1), int(cx + r + 2)):
                if (x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r:
                    self.set(x, y, c)

    def ellipse(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry - 1), int(cy + ry + 2)):
            for x in range(int(cx - rx - 1), int(cx + rx + 2)):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1:
                    self.set(x, y, c)

    def line(self, x0, y0, x1, y1, c):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for i in range(n + 1):
            t = i / n
            self.set(int(round(x0 + (x1 - x0) * t)), int(round(y0 + (y1 - y0) * t)), c)

    def noise(self, colours, seed, density=1.0, x0=0, y0=0, x1=None, y1=None):
        rnd = random.Random(seed)
        x1 = self.w - 1 if x1 is None else x1
        y1 = self.h - 1 if y1 is None else y1
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                if rnd.random() < density:
                    self.set(x, y, rnd.choice(colours))

    def blit(self, other, ox, oy, transparent=0):
        for y in range(other.h):
            for x in range(other.w):
                c = other.px[y][x]
                if c != transparent:
                    self.set(ox + x, oy + y, c)

    def copy(self):
        p = Pic(self.w, self.h)
        p.px = [row[:] for row in self.px]
        return p

    def tile(self, tx, ty):
        return [self.px[ty * 8 + y][tx * 8 + x] for y in range(8) for x in range(8)]

    def outline(self, col, inside_only=False):
        """Dark outline around non-zero pixels (drawn on empty neighbours)."""
        filled = {(x, y) for y in range(self.h) for x in range(self.w) if self.px[y][x]}
        for (x, y) in filled:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                q = (x + dx, y + dy)
                if q not in filled and 0 <= q[0] < self.w and 0 <= q[1] < self.h:
                    self.px[q[1]][q[0]] = col


class Metatiles:
    """16x16 metatiles: each is 4 tile words for the map (tile | palette << 10 | priority << 13 | flips)."""

    def __init__(self, tiles: TileSet):
        self.tiles = tiles
        self.words = []
        self.props = []
        self.names = {}

    def add(self, name, pic: Pic, pal: int, prop=0, prio=0):
        if name in self.names:
            raise ValueError("duplicate metatile " + name)
        ws = []
        for ty in range(2):
            for tx in range(2):
                t = self.tiles.add(pic.tile(tx, ty))
                ws.append((t & 0x3FF) | (pal << 10) | (prio << 13) | (t & 0xC000))
        for k, (w0, p0) in enumerate(zip(self.words, self.props)):
            if w0 == ws and p0 == prop:          # identical art and properties: share the metatile
                self.names[name] = k
                return k
        self.names[name] = len(self.words)
        self.words.append(ws)
        self.props.append(prop)
        if len(self.words) > 256:
            raise ValueError("more than 256 metatiles")
        return self.names[name]

    def __getitem__(self, name):
        return self.names[name]

    def words_bytes(self):
        out = bytearray()
        for ws in self.words:
            for w in ws:
                out += bytes((w & 0xFF, w >> 8))
        out += bytes(8 * (256 - len(self.words)))
        return bytes(out)

    def props_bytes(self):
        return bytes(self.props + [0] * (256 - len(self.props)))
