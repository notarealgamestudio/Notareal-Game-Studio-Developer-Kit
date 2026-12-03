"""art_facade.py - painted building fronts for Convenience Store 64.
Each facade gives three 128-px-wide wall tiles (one 6 m cell wide): G ground-floor window bay, D door bay, U upper-floor bay (also used on side walls),
plus a window mask per tile (0 none, 1 warm interior light, 2 cool light, 3 neon) used to light the building at night, and a sign board.
Painted at 2x and averaged down so edges are clean."""
from artlib import *
GW, GH, UH = 128, 80, 72          # tile pixel sizes (final)
S = 2                              # supersample

class Canvas:
    def __init__(self, w, h, base, seed): self.w, self.h = w * S, h * S; self.img = solid(self.h, self.w, (0, 0, 0)); self.img[:] = base; self.mask = np.zeros((self.h, self.w), np.uint8); self.seed = seed; self.r = rng(seed)
    def R(self, x0, y0, x1, y1, rgb, a=1.0): rect(self.img, x0 * S, y0 * S, x1 * S, y1 * S, rgb, a)
    def G(self, x0, y0, x1, y1, top, bot): vgrad(self.img, x0 * S, y0 * S, x1 * S, y1 * S, top, bot)
    def M(self, x0, y0, x1, y1, v): self.mask[int(y0 * S):int(y1 * S), int(x0 * S):int(x1 * S)] = v
    def shade(self, x0, y0, x1, y1, k): self.img[int(y0 * S):int(y1 * S), int(x0 * S):int(x1 * S)] *= k
    def out(self):
        im = down2(self.img); m = self.mask.reshape(self.h // S, S, self.w // S, S).max(axis=(1, 3)); return np.clip(im, 0, 1), m

# ---- wall materials: fill the canvas with a surface ----
def mat_brick(c, rgb, mortar=(175, 170, 160)):
    h, w = c.h, c.w; img = solid(h, w, mortar); bh, bw = 6 * S, 14 * S; r = c.r
    n = tnoise(h, w, 8, c.seed + 1, 3)
    for row in range(0, h // bh + 1):
        off = (bw // 2) if row % 2 else 0
        for col in range(-1, w // bw + 2):
            x0 = col * bw + off; y0 = row * bh; v = 0.78 + 0.4 * r.rand(); tint = np.array(rgb, np.float32) / 255 * v
            tint = tint * (0.95 + 0.1 * r.rand(3))
            x1 = min(w, x0 + bw - 1); y1 = min(h, y0 + bh - 1); xs0 = max(0, x0)
            if x1 > xs0 and y1 > y0: img[y0:y1, xs0:x1] = tint
    img *= (0.85 + 0.3 * n[..., None]); c.img[:] = np.clip(img, 0, 1)
def mat_stucco(c, rgb):
    n = tnoise(c.h, c.w, 6, c.seed, 3); n2 = tnoise(c.h, c.w, 90, c.seed + 2, 1); c.img[:] = np.clip(solid(c.h, c.w, rgb) * (0.88 + 0.22 * n[..., None]) * (0.93 + 0.14 * n2[..., None]), 0, 1)
    ys = np.linspace(0, 1, c.h, dtype=np.float32)[:, None, None]; c.img *= (1.0 - 0.18 * ys ** 3)        # dirt creeps up from the footing
def mat_panel(c, rgb, seams=16):
    n = tnoise(c.h, c.w, 5, c.seed, 2); c.img[:] = np.clip(solid(c.h, c.w, rgb) * (0.92 + 0.15 * n[..., None]), 0, 1)
    for x in range(0, c.w, seams * S): c.img[:, x:x + 1] *= 0.7; c.img[:, x + 1:x + 2] *= 1.12
    for y in range(0, c.h, 24 * S): c.img[y:y + 1, :] *= 0.75
def mat_stone(c, rgb):
    mat_stucco(c, rgb); h, w = c.h, c.w; r = c.r
    for y in range(0, h, 12 * S):
        c.img[y:y + 1] *= 0.72
        x = r.randint(0, 20 * S)
        while x < w: c.img[y:y + 12 * S, x:x + 1] *= 0.78; x += r.randint(14, 30) * S
def mat_concrete(c, rgb):
    mat_stucco(c, rgb); c.img *= (0.95 + 0.1 * tnoise(c.h, c.w, 60, c.seed + 5, 2)[..., None])
    for x in range(0, c.w, 32 * S): c.img[:, x:x + 2] *= 0.7

# ---- parts ----
def glass_pane(c, x0, y0, x1, y1, lit=1, tint=(0.55, 0.72, 0.85), interior='room', frame=(235, 235, 235), fw=1.5):
    """a window pane: sky reflection gradient + interior + diagonal sheen; mask marks the lit interior for night."""
    X0, Y0, X1, Y1 = [int(v * S) for v in (x0, y0, x1, y1)]; h, w = Y1 - Y0, X1 - X0
    if h < 2 or w < 2: return
    t = np.linspace(0, 1, h, dtype=np.float32)[:, None, None]; sky = np.array(tint, np.float32) * (1.1 - 0.5 * t); room = np.array([0.20, 0.17, 0.15], np.float32) * (1.0 - 0.3 * t)
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float32)
    if interior == 'room':      # warm lamp + shelf/furniture silhouettes
        lamp = np.exp(-(((xs - w * 0.5) / (w * 0.5)) ** 2 + ((ys - h * 0.2) / (h * 0.5)) ** 2)); room = room + lamp[..., None] * np.array([0.30, 0.22, 0.10])
        sh = tnoise(h, w, 4, c.seed + x0.__int__(), 2) > 0.62; room = room * (1 - 0.5 * sh[..., None])
    elif interior == 'shelves':
        room = np.zeros((h, w, 3), np.float32) + np.array([0.82, 0.78, 0.7], np.float32) * 0.45
        for k in range(1, 5): yy = int(k * h / 5); room[max(0, yy - 1):yy + 1] *= 0.4
        r = c.r
        for k in range(5):
            for xx in range(0, w, max(3, S * 3)): room[int(k * h / 5) + 2:int((k + 1) * h / 5) - 1, xx:xx + max(2, S * 2)] = np.array(r.choice([0.9, 0.2, 0.15, 0.2, 0.85, 0.15]) * np.array([1.0, 0.3 + 0.7 * r.rand(), 0.25 + 0.6 * r.rand()])) if r.rand() < 0.7 else room[0, 0]
    elif interior == 'dark': room = np.array([0.07, 0.08, 0.11], np.float32) * np.ones((h, w, 3), np.float32)
    elif interior == 'blinds':
        room = np.array([0.85, 0.85, 0.8], np.float32) * np.ones((h, w, 3), np.float32) * 0.62
        for yy in range(0, h, max(2, S * 2)): room[yy:yy + 1] *= 0.55
    refl = 0.34 if interior != 'shelves' else 0.20
    img = sky * refl + room * (1 - refl) + 0.0
    streak = np.clip(1 - np.abs((xs + ys * 0.6) % (w * 0.9) - w * 0.35) / (w * 0.12), 0, 1) * 0.10; img += streak[..., None]
    c.img[Y0:Y1, X0:X1] = np.clip(img, 0, 1)
    if lit: c.mask[Y0:Y1, X0:X1] = lit
    fwp = int(fw * S)
    c.img[Y0:Y0 + fwp, X0:X1] = np.array(frame) / 255; c.img[Y1 - fwp:Y1, X0:X1] = np.array(frame) / 255 * 0.85; c.img[Y0:Y1, X0:X0 + fwp] = np.array(frame) / 255; c.img[Y0:Y1, X1 - fwp:X1] = np.array(frame) / 255 * 0.85
    c.mask[Y0:Y0 + fwp, X0:X1] = 0; c.mask[Y1 - fwp:Y1, X0:X1] = 0; c.mask[Y0:Y1, X0:X0 + fwp] = 0; c.mask[Y0:Y1, X1 - fwp:X1] = 0

def sill(c, x0, y, x1, rgb=(190, 188, 180)): c.R(x0 - 1, y, x1 + 1, y + 2.2, rgb); c.R(x0 - 1, y + 2.2, x1 + 1, y + 3.4, (60, 58, 56), 0.5)
def lintel(c, x0, y, x1, rgb=(190, 188, 180)): c.R(x0 - 1.5, y - 2.5, x1 + 1.5, y, rgb); c.R(x0 - 1.5, y, x1 + 1.5, y + 1, (40, 38, 36), 0.35)
def awning(c, x0, y0, x1, y1, col1, col2, stripes=8, drop=6):
    w = x1 - x0
    for i in range(stripes):
        a = x0 + w * i / stripes; b = x0 + w * (i + 1) / stripes; c.R(a, y0, b, y1, col1 if i % 2 == 0 else col2)
    c.G(x0, y0, x1, y1, (255, 255, 255), (0, 0, 0)) if False else None
    c.img[int(y0 * S):int(y1 * S), int(x0 * S):int(x1 * S)] *= np.linspace(1.12, 0.78, int((y1 - y0) * S), dtype=np.float32)[:, None, None]
    for i in range(stripes * 3):                                                  # scalloped valance
        a = x0 + w * i / (stripes * 3); b = x0 + w * (i + 1) / (stripes * 3); c.R(a, y1, b, y1 + drop * (0.6 + 0.4 * ((i % 2) == 0)), col1 if (i // 3) % 2 == 0 else col2)
    c.R(x0, y1 + drop, x1, y1 + drop + 4, (20, 20, 22), 0.45)                    # cast shadow on the glass below
def poster(c, x, y, w, h, rgb): c.R(x, y, x + w, y + h, rgb); c.R(x + 1, y + 1, x + w - 1, y + 3, (255, 255, 255), 0.7); c.R(x + 1, y + h * 0.5, x + w - 1, y + h * 0.5 + 1.2, (255, 255, 255), 0.5)
def lamp_fixture(c, x, y): c.R(x - 1, y, x + 1, y + 3, (60, 60, 60)); disc(c.img, x * S, (y + 4) * S, 3.0 * S, (255, 235, 170), 0.9, 2.0); c.mask[int((y + 1) * S):int((y + 7) * S), int((x - 3) * S):int((x + 3) * S)] = 1
def downspout(c, x): c.R(x, 0, x + 2.2, c.h / S, (110, 112, 116)); c.R(x + 0.4, 0, x + 1, c.h / S, (190, 192, 196), 0.6)
def ac_unit(c, x, y): c.R(x, y, x + 12, y + 8, (210, 210, 205)); c.R(x, y + 8, x + 12, y + 10, (80, 80, 80), 0.6); [c.R(x + 1.5 + i * 2, y + 2, x + 2.3 + i * 2, y + 6, (110, 110, 110)) for i in range(5)]
def neon_line(c, x0, y0, x1, y1, rgb):
    n = int(max(abs(x1 - x0), abs(y1 - y0)) * S * 2) + 1
    for i in range(n + 1):
        t = i / n; disc(c.img, (x0 + (x1 - x0) * t) * S, (y0 + (y1 - y0) * t) * S, 1.1 * S, rgb, 1.0, 0.8)
    xs = np.linspace(x0, x1, n + 1); ys = np.linspace(y0, y1, n + 1)
    for x, y in zip(xs, ys): c.mask[max(0, int(y * S) - 1):int(y * S) + 2, max(0, int(x * S) - 1):int(x * S) + 2] = 3

def weather(c):
    """grime streaks and edge darkening that make every tile look lived-in"""
    n = tnoise(c.h, c.w, 14, c.seed + 77, 2); streak = np.clip((tnoise(c.h, c.w, 40, c.seed + 78, 1) - 0.6) * 2.2, 0, 1) * (np.linspace(0.2, 1, c.h)[:, None] ** 2) * 0.35
    c.img *= (1 - streak[..., None] * 0.6); c.img *= (0.92 + 0.12 * n[..., None]); c.img[:, :S * 2] *= 0.88; c.img[:, -S * 2:] *= 0.88

# ---- design table ----
# name: (material, colour, trim, window kind, accent)
DESIGNS = {
 'office': dict(mat='panel', col=(120, 130, 142), trim=(70, 76, 86), win='curtain', accent=(90, 150, 200), floors=2),
 'ld':     dict(mat='brick', col=(168, 52, 44), trim=(235, 235, 230), win='shop', accent=(220, 40, 40), floors=1),
 'spice':  dict(mat='stucco', col=(214, 128, 52), trim=(250, 228, 190), win='arch', accent=(236, 150, 30), floors=1),
 'temple': dict(mat='stone', col=(232, 214, 176), trim=(210, 140, 40), win='jali', accent=(235, 120, 20), floors=1),
 'gym':    dict(mat='panel', col=(58, 84, 150), trim=(230, 230, 235), win='wide', accent=(255, 210, 40), floors=1),
 'clinic': dict(mat='stucco', col=(88, 168, 160), trim=(240, 244, 244), win='blinds', accent=(40, 190, 90), floors=1),
 'pd':     dict(mat='brick', col=(54, 64, 98), trim=(190, 192, 205), win='bars', accent=(220, 190, 70), floors=2),
 'hosp':   dict(mat='concrete', col=(228, 230, 232), trim=(120, 150, 190), win='strip', accent=(220, 40, 50), floors=4),
 'vane':   dict(mat='panel', col=(98, 62, 116), trim=(40, 28, 52), win='fins', accent=(200, 110, 255), floors=1),
 'mall':   dict(mat='stone', col=(206, 184, 148), trim=(120, 92, 70), win='shop', accent=(70, 160, 200), floors=2),
 'gas':    dict(mat='stucco', col=(238, 236, 228), trim=(200, 40, 40), win='shop', accent=(250, 200, 20), floors=1),
 'cards':  dict(mat='panel', col=(30, 28, 44), trim=(120, 60, 180), win='neonshop', accent=(80, 230, 255), floors=1),
}
MATS = {'brick': mat_brick, 'stucco': mat_stucco, 'panel': mat_panel, 'stone': mat_stone, 'concrete': mat_concrete}

def window_bay(c, d, x0, y0, x1, y1, kind=None, idx=0, ground=False):
    wk = kind or d['win']; tr = d['trim']
    if wk == 'curtain':
        for i in range(3):
            a = x0 + (x1 - x0) * i / 3.0; b = x0 + (x1 - x0) * (i + 1) / 3.0; glass_pane(c, a + 1, y0, b - 1, y1, 2, (0.45, 0.65, 0.82), 'blinds' if (i + idx) % 2 else 'dark', tr, 1.2)
        for k in (0.5,): c.R(x0, (y0 + y1) * k, x1, (y0 + y1) * k + 1.4, tr)
    elif wk in ('shop', 'wide', 'neonshop'):
        n = 2 if wk != 'wide' else 1
        for i in range(n):
            a = x0 + (x1 - x0) * i / n; b = x0 + (x1 - x0) * (i + 1) / n
            glass_pane(c, a + 1.5, y0, b - 1.5, y1, 3 if wk == 'neonshop' else 1, (0.6, 0.78, 0.9), 'shelves' if wk == 'shop' else ('dark' if wk == 'neonshop' else 'room'), tr, 2.0)
        if wk == 'shop':
            poster(c, x0 + 6, y0 + 4, 12, 16, d['accent']); poster(c, x1 - 20, y0 + 5, 10, 9, (240, 220, 60)); poster(c, x0 + 28, y0 + 3, 9, 6, (240, 240, 240))
    elif wk == 'arch':
        glass_pane(c, x0 + 8, y0 + 8, x1 - 8, y1, 1, (0.65, 0.7, 0.75), 'room', tr, 2)
        for i in range(10): c.R(x0 + 8 + i, y0 + 8 - (i * 0.6) * 0 - (4 - abs(i - 4.5)) * 0.0, x0 + 9 + i, y0 + 8, tr) if False else None
        c.R(x0 + 6, y0 + 4, x1 - 6, y0 + 9, tr); c.R(x0 + 6, y0 + 9, x0 + 9, y1, tr); c.R(x1 - 9, y0 + 9, x1 - 6, y1, tr)
    elif wk == 'jali':
        glass_pane(c, x0 + 10, y0 + 6, x1 - 10, y1, 1, (0.7, 0.62, 0.45), 'dark', tr, 2.0)
        for i in range(0, int(x1 - x0 - 20), 3): c.R(x0 + 10 + i, y0 + 6, x0 + 10.7 + i, y1, tr, 0.9)
        for j in range(0, int(y1 - y0 - 6), 3): c.R(x0 + 10, y0 + 6 + j, x1 - 10, y0 + 6.7 + j, tr, 0.9)
    elif wk == 'blinds':
        for i in range(2): a = x0 + (x1 - x0) * i / 2.0; b = x0 + (x1 - x0) * (i + 1) / 2.0; glass_pane(c, a + 4, y0, b - 4, y1, 1, (0.6, 0.78, 0.85), 'blinds', tr, 1.8)
    elif wk == 'bars':
        for i in range(2):
            a = x0 + (x1 - x0) * i / 2.0 + 6; b = x0 + (x1 - x0) * (i + 1) / 2.0 - 6; glass_pane(c, a, y0, b, y1, 1, (0.55, 0.65, 0.75), 'room', tr, 1.6)
            for xx in np.linspace(a, b, 6): c.R(xx - 0.4, y0, xx + 0.4, y1, (20, 22, 26))
    elif wk == 'strip':
        for i in range(4): a = x0 + (x1 - x0) * i / 4.0; glass_pane(c, a + 2, y0 + 2, a + (x1 - x0) / 4 - 2, y1 - 2, 1 if (i + idx) % 3 else 2, (0.6, 0.76, 0.9), 'blinds', tr, 1.4)
    elif wk == 'fins':
        glass_pane(c, x0 + 6, y0, x1 - 6, y1, 2, (0.5, 0.4, 0.7), 'dark', tr, 1.2)
        for xx in np.linspace(x0 + 6, x1 - 6, 9): c.R(xx - 0.9, y0 - 2, xx + 0.9, y1 + 2, tr); c.R(xx - 0.2, y0 - 2, xx + 0.4, y1 + 2, d['accent'], 0.55)

def cornice(c, d, y):
    tr = d['trim']; c.R(0, y, c.w / S, y + 3, tr); c.R(0, y + 3, c.w / S, y + 5, (30, 30, 34), 0.35); c.R(0, y - 1.2, c.w / S, y, tuple(min(255, v + 25) for v in tr))

def make_upper(name, seed):
    d = DESIGNS[name]; c = Canvas(GW, UH, (0, 0, 0), seed); MATS[d['mat']](c, d['col'])
    window_bay(c, d, 14, 14, GW - 14, UH - 20, idx=seed)
    if d['win'] in ('shop', 'wide', 'neonshop', 'arch', 'jali'): window_bay(c, d, 14, 14, GW - 14, UH - 20, kind='blinds', idx=seed)
    if d['mat'] in ('brick', 'stucco', 'stone', 'concrete') and d['win'] not in ('strip', 'curtain'): sill(c, 14, UH - 20, GW - 14, d['trim']); lintel(c, 14, 14, GW - 14, d['trim'])
    if name in ('pd', 'ld', 'spice'): downspout(c, 2)
    if name in ('hosp', 'office', 'mall'): ac_unit(c, 100, UH - 14) if name == 'mall' else None
    c.R(0, UH - 6, GW, UH - 4, d['trim'], 0.6); weather(c); return c.out()

def make_ground(name, seed, door):
    d = DESIGNS[name]; c = Canvas(GW, GH, (0, 0, 0), seed); MATS[d['mat']](c, d['col']); tr = d['trim']; acc = d['accent']
    c.R(0, GH - 7, GW, GH, (120, 118, 112)); c.R(0, GH - 7, GW, GH - 6, (190, 188, 180)); c.R(0, GH - 4, GW, GH, (30, 30, 30), 0.25)       # plinth / footing
    top = 22
    if not door:
        window_bay(c, d, 10, top, GW - 10, GH - 12)
        if d['win'] not in ('curtain', 'strip', 'fins'): sill(c, 10, GH - 12, GW - 10, tr); lintel(c, 10, top, GW - 10, tr)
        if name == 'ld':
            awning(c, 4, 8, GW - 4, 20, (210, 40, 40), (245, 245, 245), 9, 5)
            c.R(12, GH - 18, 36, GH - 8, (130, 135, 142)); c.R(12, GH - 18, 36, GH - 16.5, (220, 224, 230)); c.R(14, GH - 14, 34, GH - 11, (90, 160, 220), 0.7)   # ice chest
            c.R(100, GH - 20, 112, GH - 8, (200, 60, 50)); c.R(100, GH - 20, 112, GH - 18, (255, 255, 255), 0.7)                                         # propane cage
        if name == 'spice':
            awning(c, 4, 6, GW - 4, 18, (216, 120, 30), (250, 232, 190), 8, 6)
            for i in range(9): disc(c.img, (8 + i * 14) * S, (26 + 3 * np.sin(i * 0.9)) * S, 2.2 * S, (255, 224, 140), 0.95, 1.5); c.mask[int(24 * S):int(31 * S), int((6 + i * 14) * S):int((11 + i * 14) * S)] = 1
        if name == 'gas': c.R(0, 6, GW, 16, (205, 42, 42)); c.R(0, 16, GW, 18, (250, 205, 30))
        if name == 'gym': c.R(0, 12, GW, 18, acc); c.R(0, 12, GW, 13.5, (255, 245, 180))
        if name == 'mall': c.R(0, 6, GW, 20, (140, 108, 82)); [c.R(6 + i * 20, 8, 22 + i * 20, 11, (230, 200, 120)) for i in range(6)]
        if name == 'cards':
            neon_line(c, 8, 12, GW - 8, 12, (255, 80, 200)); neon_line(c, 8, GH - 14, GW - 8, GH - 14, (80, 230, 255))
        if name == 'clinic': c.R(GW - 26, 26, GW - 12, 40, (240, 244, 244)); c.R(GW - 21, 28, GW - 17, 38, (30, 170, 80)); c.R(GW - 24, 31.5, GW - 14, 34.5, (30, 170, 80))
        if name == 'pd': c.R(GW - 24, 30, GW - 10, 44, (10, 12, 30)); disc(c.img, (GW - 17) * S, 37 * S, 5 * S, (220, 190, 70), 1, 1.2)
        if name == 'temple':
            for i in range(0, GW, 14): c.R(i + 2, 8, i + 8, 12, acc); c.R(i + 3, 6, i + 7, 8, acc)
    else:   # door bay: a recessed double door with transom
        dx0, dx1 = 34, GW - 34; mat_c = (60, 62, 66) if name not in ('temple', 'spice') else (110, 70, 40)
        if name == 'ld': awning(c, 4, 8, GW - 4, 22, (210, 40, 40), (245, 245, 245), 9, 5)
        window_bay(c, d, 6, top + 2, dx0 - 2, GH - 14, kind='blinds' if name not in ('ld', 'gas', 'mall') else 'shop')
        window_bay(c, d, dx1 + 2, top + 2, GW - 6, GH - 14, kind='blinds' if name not in ('ld', 'gas', 'mall') else 'shop')
        c.R(dx0 - 3, top, dx1 + 3, GH - 6, (20, 20, 24)); c.R(dx0 - 3, top, dx1 + 3, top + 3, tr)
        for i in range(2):
            a = dx0 + (dx1 - dx0) * i / 2.0 + 1; b = dx0 + (dx1 - dx0) * (i + 1) / 2.0 - 1
            if name in ('temple', 'spice'): c.R(a, top + 4, b, GH - 7, mat_c); c.R(a + 3, top + 8, b - 3, GH - 16, (140, 90, 50)); [c.R(a + 6, top + 12 + k * 7, b - 6, top + 13 + k * 7, (210, 160, 60)) for k in range(5)]
            else: glass_pane(c, a, top + 4, b, GH - 7, 1, (0.62, 0.78, 0.9), 'room' if name != 'ld' else 'shelves', (200, 205, 210), 1.8)
            c.R(b - 5 if i == 0 else a + 3, GH * 0.52, b - 3.5 if i == 0 else a + 4.5, GH * 0.52 + 8, (220, 220, 225))                      # handles
        c.R(dx0 - 5, GH - 8, dx1 + 5, GH - 6, (150, 148, 140)); c.R(dx0 - 5, GH - 6, dx1 + 5, GH, (96, 94, 90))                        # step
        poster(c, 8, 12, 10, 12, acc) if name == 'ld' else None
        if name == 'ld': c.R(40, top - 12, GW - 40, top - 4, (20, 20, 24)); neon_line(c, 44, top - 8, GW - 44, top - 8, (255, 70, 60))      # OPEN sign
        lamp_fixture(c, 20, 6); lamp_fixture(c, GW - 20, 6)
    weather(c); return c.out()

def make_sign(name, text, seed, w=256, h=40):
    d = DESIGNS[name]; c = Canvas(w // S + 0, h // S + 0, (0, 0, 0), seed)
    c.w, c.h = w, h; c.img = solid(h, w, (0, 0, 0)); c.mask = np.zeros((h, w), np.uint8)
    base = np.array(d['trim'], np.float32) / 255; dark = {'ld': (150, 30, 30), 'spice': (120, 50, 20), 'temple': (150, 80, 20), 'gym': (20, 30, 60), 'clinic': (30, 100, 100), 'pd': (20, 24, 50), 'hosp': (40, 70, 130), 'vane': (40, 24, 56), 'mall': (90, 66, 48), 'gas': (180, 36, 36), 'cards': (14, 12, 26), 'office': (40, 44, 52)}[name]
    c.img[:] = np.array(dark, np.float32) / 255; vgrad(c.img, 0, 0, w, h, tuple(min(255, v * 1.25) for v in dark), tuple(v * 0.7 for v in dark))
    c.img[:3] = base; c.img[-3:] = base * 0.8; c.img[:, :3] = base; c.img[:, -3:] = base * 0.8
    col = {'ld': (255, 240, 200), 'spice': (255, 224, 140), 'temple': (255, 220, 140), 'gym': (255, 214, 50), 'clinic': (230, 250, 250), 'pd': (230, 235, 255), 'hosp': (250, 250, 255), 'vane': (230, 190, 255), 'mall': (255, 240, 210), 'gas': (255, 235, 90), 'cards': (90, 235, 255), 'office': (210, 230, 250)}[name]
    m = text_mask(w, h, text.upper(), 21 if len(text) < 12 else 17, True, 1); sh = np.roll(np.roll(m, 1, 0), 1, 1)
    paste_mask(c.img, sh, (0, 0, 0), 0.6); paste_mask(c.img, m, col, 1.0)
    c.mask[m > 0.35] = 3 if name in ('cards', 'ld', 'spice', 'gas', 'gym') else 1
    c.img *= (0.92 + 0.12 * tnoise(h, w, 20, seed, 2)[..., None])
    return np.clip(c.img, 0, 1), c.mask
