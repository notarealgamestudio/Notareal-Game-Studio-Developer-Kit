#!/usr/bin/env python3
"""Cuts the full-screen 16-bit UI art down to 8-bit paletted images so the belt art fits in memory.

The EWRAM load region is nearly full (0x02380000 is the end of it), and three new belt paintings need 80 KB.
A 256x192 RGB555 screen is 96 KB; the same screen as a 256-entry palette plus one index byte per pixel is 48 KB.
Three screens move over: the studio logo, the create-a-wrestler background and the match HUD. Each one is still
copied to the screen once, with blit_pal8() in ui.c, so nothing about the game changes except the bytes on the
cartridge.

    python3 tools/gen_ui_pal.py      # writes data/<name>p.bin next to the old files

Format: 256 little-endian u16 palette entries (bit 15 set, as the raw screens have it), then 256*192 index bytes.
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, '..', 'data')
NAMES = ['studio_logo', 'caw_bg', 'hud_gen', 'menu_0']
W, H = 256, 192


def read_raw(path):
    d = open(path, 'rb').read()
    assert len(d) == W * H * 2, (path, len(d))
    im = Image.new('RGB', (W, H))
    px = im.load()
    opaque = 0
    for i in range(W * H):
        v = d[i * 2] | (d[i * 2 + 1] << 8)
        if v & 0x8000:
            opaque += 1
        px[i % W, i // W] = ((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3)
    return im, opaque


def main():
    for n in NAMES:
        src = os.path.join(DATA, n + '.bin')
        if not os.path.exists(src):
            continue                                  # the raw screens are dropped once their paletted copy ships
        im, opaque = read_raw(src)
        if opaque != W * H:
            raise SystemExit(f'{n}: {W * H - opaque} pixels have no alpha bit; keep this one raw')
        q = im.quantize(colors=256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG)
        pal = q.getpalette()[:256 * 3]
        ix = q.tobytes()
        out = bytearray()
        for i in range(256):
            r, g, b = pal[i * 3:i * 3 + 3]
            v = ((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10) | 0x8000
            out += bytes((v & 255, v >> 8))
        out += ix
        path = os.path.join(DATA, n + 'p.bin')
        open(path, 'wb').write(out)
        print(f'{path}: {len(out)} B (was {W * H * 2} B)')


if __name__ == '__main__':
    main()
