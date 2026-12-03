"""art_houses.py - suburban house walls (front 12 m, side 6 m cells) and shingle roofs for Convenience Store 64."""
from art_facade import *
HOUSE_COLS = [((214, 204, 170), (120, 150, 120)), ((150, 172, 196), (230, 230, 232)), ((196, 150, 142), (240, 236, 228)), ((170, 192, 160), (110, 70, 56))]  # siding, shutter/trim
def siding(c, rgb):
    h, w = c.h, c.w; n = tnoise(h, w, 6, c.seed, 2); c.img[:] = np.clip(solid(h, w, rgb) * (0.9 + 0.18 * n[..., None]), 0, 1)
    for y in range(0, h, 5 * S): c.img[y:y + S] *= 0.72; c.img[y + S:y + 2 * S] *= 1.08
def house_front(v, seed):
    sid, trim = HOUSE_COLS[v]; c = Canvas(256, 80, (0, 0, 0), seed); siding(c, sid); tr = tuple(int(t) for t in trim)
    c.R(0, 70, 256, 80, (110, 108, 102)); c.R(0, 70, 256, 71.5, (180, 178, 170))                                   # foundation
    c.R(0, 0, 256, 3, (235, 235, 230)); c.R(0, 3, 256, 5, (30, 30, 34), 0.3)                                       # fascia
    for i, x in enumerate((24, 132)):                                                                               # two windows with shutters
        c.R(x - 8, 20, x - 2, 56, tr); c.R(x + 40, 20, x + 46, 56, tr)
        glass_pane(c, x, 20, x + 38, 56, 1, (0.6, 0.76, 0.88), 'room' if i == 0 else 'blinds', (240, 240, 236), 2.0); c.R(x + 18, 20, x + 20, 56, (240, 240, 236)); c.R(x - 2, 56, x + 40, 59, (240, 240, 236))
    dx = 176                                                                                                         # door + porch
    c.R(dx - 12, 18, dx + 34, 70, (235, 235, 230)); c.R(dx - 8, 24, dx + 30, 70, tr); c.R(dx - 6, 26, dx + 28, 70, (90, 56, 36) if v % 2 == 0 else (150, 40, 40))
    c.R(dx, 32, dx + 22, 48, (60, 50, 44)); glass_pane(c, dx + 1, 33, dx + 21, 47, 1, (0.6, 0.76, 0.88), 'room', (235, 235, 230), 1.0); disc(c.img, (dx + 24) * S, 52 * S, 1.4 * S, (230, 190, 70), 1.0, 0.6)
    c.R(dx - 16, 14, dx + 38, 18, (60, 56, 52)); lamp_fixture(c, dx - 14, 20)
    c.R(dx - 14, 70, dx + 36, 76, (160, 158, 150))                                                                  # step
    weather(c); return c.out()
def house_side(v, seed, windows=True):
    sid, trim = HOUSE_COLS[v]; c = Canvas(128, 80, (0, 0, 0), seed); siding(c, sid); tr = tuple(int(t) for t in trim)
    c.R(0, 70, 128, 80, (110, 108, 102)); c.R(0, 70, 128, 71.5, (180, 178, 170)); c.R(0, 0, 128, 3, (235, 235, 230))
    if windows: glass_pane(c, 40, 22, 88, 56, 1, (0.6, 0.76, 0.88), 'room', (240, 240, 236), 2.0); c.R(62, 22, 66, 56, (240, 240, 236)); c.R(36, 56, 92, 59, (240, 240, 236))
    weather(c); return c.out()
def roof_tex(v, seed):
    T = 128; r = rng(seed); base = [(78, 60, 52), (60, 66, 76)][v % 2]; img = solid(T, T, base); n = tnoise(T, T, 10, seed, 3)
    img = img * (0.8 + 0.4 * n[..., None])
    for row in range(0, T, 8):
        off = 6 if (row // 8) % 2 else 0
        for x in range(-off, T, 12): img[row:row + 8, max(0, x):max(0, x + 11)] *= 0.86 + 0.28 * r.rand(); img[row + 7:row + 8, max(0, x):max(0, x + 11)] *= 0.6
    moss = np.clip((tnoise(T, T, 8, seed + 3, 3) - 0.62) * 3, 0, 1); img = img * (1 - 0.5 * moss[..., None]) + np.array([0.18, 0.3, 0.12]) * 0.5 * moss[..., None]
    return down2(np.clip(img, 0, 1))
