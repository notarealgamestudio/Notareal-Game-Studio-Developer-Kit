#!/usr/bin/env python3
"""Read a line of bottom-screen text from a DeSmuME shot by pixel matching, not by eye.

The panel draws 8 x 8 glyphs with a 6 px advance, so glyphs overlap by two columns and an
ordinary per-cell OCR misreads them. The reliable way is to render a candidate string with
the ROM's own `font.bin` and compare it with the row: distance 0 means that exact text is on
screen. Import `Panel` from another script, or run the file directly for a quick check.

    python3 ds/tools/readpanel.py shot.png 166 "CHEST OPEN" "A FRESH SWORD FROM THE CHEST"
"""
import os
import sys
from PIL import Image

FONT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'engine', 'stevie3d', 'data', 'font.bin')
ADV, W, H = 6, 8, 8


def glyphs(path=FONT):
    d = open(path, 'rb').read()
    return [d[i * 64:(i + 1) * 64] for i in range(len(d) // 64)]


class Panel:
    """The bottom screen of a shot: 256 x 192 starting at PNG row 192."""

    def __init__(self, path, top=192, font=FONT):
        self.im = Image.open(path).convert('L')
        self.im.load()
        self.top = top
        self.font = glyphs(font)

    def _on(self, x, y):
        if x < 0 or y < 0 or x >= self.im.width or y + self.top >= self.im.height:
            return False
        return self.im.getpixel((x, y + self.top)) > 74

    def score(self, hud_y, x0, s):
        """Pixels that differ between the row and `s` drawn at (x0, hud_y). Lower is better."""
        want = set()
        for k, ch in enumerate(s):
            c = ord(ch.upper())
            if c < 33 or c > 127:
                continue
            g = self.font[c - 32]
            x = x0 + k * ADV
            for j in range(H):
                row = g[j * W:(j + 1) * W]
                for i in range(W):
                    if row[i]:
                        want.add((x + i, hud_y + j))
        xs = [x for x, _ in want] or [x0]
        xs = [x for x, _ in want] or [x0]
        x1 = x0 + len(s) * ADV + W
        bad = 0
        for y in range(hud_y, hud_y + H):
            for x in range(x0, x1):
                if self._on(x, y) != ((x, y) in want):
                    # ignore anything outside the drawn band, e.g. a colour bar beside the text
                    bad += 1
        return bad

    def matches(self, hud_y, x0, candidates):
        """The candidates that match the row exactly, best first as (distance, text)."""
        return sorted(((self.score(hud_y, x0, s), s) for s in candidates))


if __name__ == '__main__':
    if len(sys.argv) < 4:
        print(__doc__)
        sys.exit(2)
    p = Panel(sys.argv[1])
    y = int(sys.argv[2])
    for dist, s in p.matches(y, 78, sys.argv[3:]):
        print(f'{dist:5d}  {s}')
