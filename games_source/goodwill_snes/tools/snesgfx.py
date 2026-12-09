"""SNES graphics helpers: 4bpp / 2bpp tile encoding and BGR555 palettes."""


def tile4(px):
    """64 colour indices (0-15), row by row -> 32-byte SNES 4bpp tile."""
    out = bytearray(32)
    for y in range(8):
        b0 = b1 = b2 = b3 = 0
        for x in range(8):
            c = px[y * 8 + x]
            bit = 7 - x
            b0 |= (c & 1) << bit
            b1 |= ((c >> 1) & 1) << bit
            b2 |= ((c >> 2) & 1) << bit
            b3 |= ((c >> 3) & 1) << bit
        out[y * 2] = b0
        out[y * 2 + 1] = b1
        out[16 + y * 2] = b2
        out[16 + y * 2 + 1] = b3
    return bytes(out)


def tile2(px):
    out = bytearray(16)
    for y in range(8):
        b0 = b1 = 0
        for x in range(8):
            c = px[y * 8 + x]
            b0 |= (c & 1) << (7 - x)
            b1 |= ((c >> 1) & 1) << (7 - x)
        out[y * 2] = b0
        out[y * 2 + 1] = b1
    return bytes(out)


def bgr15(r, g, b):
    """r, g, b 0-255 -> SNES colour word."""
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def pal_bytes(cols):
    out = bytearray()
    for r, g, b in cols:
        v = bgr15(r, g, b)
        out += bytes((v & 0xFF, v >> 8))
    return bytes(out)
