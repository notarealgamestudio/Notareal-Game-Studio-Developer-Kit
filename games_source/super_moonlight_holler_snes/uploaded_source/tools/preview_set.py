import sys
sys.path.insert(0, "tools")
from PIL import Image
import sets


def render(s, path, cols=16, scale=3):
    n = len(s.mt.words)
    rows = (n + cols - 1) // cols
    img = Image.new("RGB", (cols * 17 * scale, rows * 17 * scale), (255, 0, 255))
    tiles = s.tiles.data
    from snesgfx import tile4
    def untile(b):
        px = []
        for y in range(8):
            b0, b1, b2, b3 = b[y * 2], b[y * 2 + 1], b[16 + y * 2], b[16 + y * 2 + 1]
            for x in range(8):
                bit = 7 - x
                px.append(((b0 >> bit) & 1) | (((b1 >> bit) & 1) << 1) | (((b2 >> bit) & 1) << 2) | (((b3 >> bit) & 1) << 3))
        return px
    dec = [untile(t) for t in tiles]
    for i, ws in enumerate(s.mt.words):
        ox, oy = (i % cols) * 17, (i // cols) * 17
        for k, w in enumerate(ws):
            t = w & 0x3FF
            pal = s.pals[((w >> 10) & 7) - 2]
            fx, fy = w & 0x4000, w & 0x8000
            px = dec[t]
            for y in range(8):
                for x in range(8):
                    sx, sy = (7 - x) if fx else x, (7 - y) if fy else y
                    c = px[sy * 8 + sx]
                    col = pal[c] if c else (120, 180, 230)
                    X = ox + (k % 2) * 8 + x
                    Y = oy + (k // 2) * 8 + y
                    for a in range(scale):
                        for b in range(scale):
                            img.putpixel((X * scale + a, Y * scale + b), col)
    img.save(path)


if __name__ == "__main__":
    for f in sets.ALL:
        s = f()
        print(s.name, "metatiles", len(s.mt.words), "tiles", len(s.tiles.data))
        render(s, f"/tmp/set_{s.name}.png")
