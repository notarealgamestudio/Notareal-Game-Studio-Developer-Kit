"""art_ground.py - the 64x64 ground tiles of Convenience Store 64 (asphalt, kerbs, lane paint, crosswalks, grass, sidewalk slabs, water...).
All tiles tile seamlessly except where a road edge/line is painted on purpose."""
from artlib import *
T = 128   # painted at 128, stored 64

def asphalt(seed, base=(66, 66, 70)):
    n1 = tnoise(T, T, 4, seed, 3); n2 = tnoise(T, T, 32, seed + 1, 2); n3 = tnoise(T, T, 64, seed + 2, 1)
    img = solid(T, T, base) * (0.82 + 0.28 * n1[..., None]) * (0.9 + 0.2 * n2[..., None])
    img += (n3[..., None] - 0.5) * 0.10                       # aggregate grit
    r = rng(seed + 3)
    for _ in range(90):                                        # pale chips
        x, y = r.randint(0, T), r.randint(0, T); img[y, x] += 0.10 + r.rand() * 0.12
    for _ in range(40): x, y = r.randint(0, T), r.randint(0, T); img[y, x] *= 0.55
    # patched repairs and hairline cracks
    for _ in range(2):
        x, y, w, h = r.randint(0, T - 30), r.randint(0, T - 20), r.randint(14, 30), r.randint(8, 18)
        img[y:y + h, x:x + w] *= 0.80 + 0.06 * r.rand(); img[y, x:x + w] *= 0.6; img[y + h - 1, x:x + w] *= 0.6
    x, y = r.randint(10, T - 10), r.randint(10, T - 10)
    for _ in range(46):
        img[y % T, x % T] *= 0.45; x += r.randint(-1, 2); y += r.randint(0, 2)
    return np.clip(img, 0, 1)

def wheel_tracks(img, horizontal, seed):
    n = tnoise(T, T, 6, seed + 9, 2)
    ys = np.arange(T)[:, None] if horizontal else np.arange(T)[None, :]
    band = np.zeros((T, 1) if horizontal else (1, T), np.float32)
    for c in (T * 0.28, T * 0.72):
        band += np.exp(-((ys - c) / (T * 0.075)) ** 2)
    band = np.broadcast_to(band, (T, T)); return np.clip(img * (1 - 0.13 * band[..., None] * (0.6 + 0.8 * n[..., None])) + 0.02 * band[..., None], 0, 1)

def road(kind, dash, seed):
    """kind: HN HS VW VE X.  centre line sits on the lane's inner edge, kerb on the outer edge (matches the old quad layout)."""
    img = asphalt(seed)
    if kind in ('HN', 'HS'): img = wheel_tracks(img, True, seed)
    if kind in ('VW', 'VE'): img = wheel_tracks(img, False, seed)
    yc = (232, 190, 40)
    def paint(x0, y0, x1, y1, rgb, a=0.95):
        sub = tnoise(T, T, 24, seed + 20, 2)[int(y0):int(y1), int(x0):int(x1)]
        reg = img[int(y0):int(y1), int(x0):int(x1)]
        c = np.array(rgb, np.float32) / 255 * (0.85 + 0.2 * sub[..., None]); reg[:] = reg * (1 - a * (0.8 + 0.2 * sub[..., None])) + c * a * (0.8 + 0.2 * sub[..., None])
    kb = 12
    if kind == 'HN':
        paint(0, 0, T, 5, (150, 148, 140), 0.9); img[5:kb, :] *= 0.80; img[kb - 2:kb, :] *= 0.65     # kerb + gutter shadow at the north edge
        if dash: paint(10, T - 4, T - 10, T, yc)
    if kind == 'HS':
        paint(0, T - 5, T, T, (150, 148, 140), 0.9); img[T - kb:T - 5, :] *= 0.80; img[T - kb:T - kb + 2, :] *= 0.65
        if dash: paint(10, 0, T - 10, 4, yc)
    if kind == 'VW':
        paint(0, 0, 5, T, (150, 148, 140), 0.9); img[:, 5:kb] *= 0.80; img[:, kb - 2:kb] *= 0.65
        if dash: paint(T - 4, 10, T, T - 10, yc)
    if kind == 'VE':
        paint(T - 5, 0, T, T, (150, 148, 140), 0.9); img[:, T - kb:T - 5] *= 0.80; img[:, T - kb:T - kb + 2] *= 0.65
        if dash: paint(0, 10, 4, T - 10, yc)
    return np.clip(img, 0, 1)

def crosswalk(horizontal, seed):
    img = wheel_tracks(asphalt(seed), horizontal, seed); r = rng(seed)
    for i in range(5):
        o = int((0.4 + i * 1.15) / 6.0 * T); w = int(0.55 / 6.0 * T)
        x0, y0, x1, y1 = (o, int(0.3 / 6 * T), o + w, T - int(0.3 / 6 * T)) if horizontal else (int(0.3 / 6 * T), o, T - int(0.3 / 6 * T), o + w)
        sub = tnoise(T, T, 40, seed + 5, 2)[y0:y1, x0:x1]
        wear = 0.80 + 0.2 * sub[..., None]
        img[y0:y1, x0:x1] = img[y0:y1, x0:x1] * 0.15 + np.array([0.93, 0.93, 0.9]) * wear * 0.85
    return np.clip(img, 0, 1)

def grass(seed, base=(70, 112, 48), flowers=False):
    n1 = tnoise(T, T, 3, seed, 3); n2 = tnoise(T, T, 24, seed + 1, 2); r = rng(seed)
    img = solid(T, T, base) * (0.75 + 0.45 * n1[..., None]) * (0.85 + 0.3 * n2[..., None])
    img[..., 0] *= 0.95 + 0.1 * tnoise(T, T, 5, seed + 4, 2); img[..., 2] *= 0.9
    for _ in range(900):                                                     # blades
        x, y = r.randint(0, T), r.randint(0, T); l = r.randint(2, 5); k = 0.7 + r.rand() * 0.7
        for j in range(l): img[(y - j) % T, (x + (j > 2)) % T] = np.clip(np.array([0.22, 0.45 + 0.2 * k, 0.12]) * (0.6 + 0.4 * j / l + 0.3), 0, 1)
    for _ in range(35): x, y = r.randint(0, T), r.randint(0, T); disc(img, x, y, 2.2, (50, 80, 30), 0.35)
    if flowers:
        cols = [(250, 240, 80), (240, 240, 245), (230, 90, 130), (170, 120, 230)]
        for _ in range(26):
            x, y = r.uniform(4, T - 4), r.uniform(4, T - 4); c = cols[r.randint(0, 4)]; disc(img, x, y, 2.3, c, 1, 0.8); disc(img, x, y, 0.8, (255, 200, 40), 1, 0.6)
    return np.clip(img, 0, 1)

def sidewalk(seed):
    img = solid(T, T, (172, 170, 162)); n = tnoise(T, T, 5, seed, 3); n2 = tnoise(T, T, 48, seed + 2, 2)
    img = img * (0.86 + 0.22 * n[..., None]) * (0.93 + 0.12 * n2[..., None]); r = rng(seed)
    for k in (0, T // 2):                                                   # slab joints
        img[k:k + 2, :] *= 0.6; img[:, k:k + 2] *= 0.6; img[k + 2:k + 3, :] *= 1.12; img[:, k + 2:k + 3] *= 1.12
    for sx in (0, 1):                                                       # each slab slightly different
        for sy in (0, 1): img[sy * 64:sy * 64 + 64, sx * 64:sx * 64 + 64] *= 0.94 + 0.12 * r.rand()
    for _ in range(14): x, y = r.randint(0, T), r.randint(0, T); disc(img, x, y, r.uniform(1, 2.5), (95, 92, 85), 0.5)   # stains / gum
    x, y = r.randint(0, T), r.randint(0, T)
    for _ in range(30): img[y % T, x % T] *= 0.55; x += r.randint(-1, 2); y += r.randint(0, 2)
    return np.clip(img, 0, 1)

def parking(seed, line):
    img = asphalt(seed, (82, 82, 88)); r = rng(seed)
    for _ in range(5): disc(img, r.randint(10, T - 10), r.randint(20, T - 20), r.uniform(5, 9), (28, 28, 34), 0.5, 3)    # oil stains
    if line:
        sub = tnoise(T, T, 30, seed + 5, 2); x0 = int(0.1 / 6 * T)
        reg = img[int(0.5 / 6 * T):T - int(0.5 / 6 * T), x0:x0 + 3]; reg[:] = reg * 0.15 + np.array([0.9, 0.9, 0.88]) * (0.82 + 0.2 * sub[:reg.shape[0], :3, None]) * 0.85
    return np.clip(img, 0, 1)

def water(seed, phase=0):
    img = vgrad(solid(T, T, (0, 0, 0)), 0, 0, T, T, (40, 100, 150), (24, 80, 130)) if False else solid(T, T, (34, 92, 140))
    n = tnoise(T, T, 4, seed, 3); n2 = tnoise(T, T, 12, seed + 1, 3)
    ys, xs = np.mgrid[0:T, 0:T].astype(np.float32)
    ripple = np.sin((xs * 0.35 + n * 9 + phase) + np.sin(ys * 0.2 + n2 * 6) * 1.5) * 0.5 + 0.5
    img = img * (0.8 + 0.4 * n[..., None]); img += (ripple[..., None] ** 4) * 0.20 * np.array([0.7, 0.9, 1.0])
    img += (np.clip(n2 - 0.72, 0, 1) * 3.0)[..., None] * 0.35                 # sun glints
    return np.clip(img, 0, 1)

def sand(seed):
    n = tnoise(T, T, 6, seed, 3); n2 = tnoise(T, T, 64, seed + 1, 1); img = solid(T, T, (190, 172, 124)) * (0.86 + 0.25 * n[..., None]) * (0.92 + 0.15 * n2[..., None])
    ys, xs = np.mgrid[0:T, 0:T].astype(np.float32); rip = np.sin((xs * 0.15 + n * 8)) * 0.5 + 0.5; img *= 0.96 + 0.07 * rip[..., None]
    return np.clip(img, 0, 1)

def dirt(seed):
    n = tnoise(T, T, 5, seed, 4); n2 = tnoise(T, T, 48, seed + 1, 2); r = rng(seed); img = solid(T, T, (118, 90, 62)) * (0.7 + 0.5 * n[..., None]) * (0.85 + 0.3 * n2[..., None])
    for _ in range(60): x, y = r.randint(0, T), r.randint(0, T); disc(img, x, y, r.uniform(1, 3), (150, 140, 130) if r.rand() < 0.5 else (70, 52, 36), 0.6)
    return np.clip(img, 0, 1)

def rail(seed):
    img = dirt(seed) * 0.8; img = img * 0.7 + (tnoise(T, T, 40, seed, 2)[..., None] * 0.35 + 0.35) * np.array([0.55, 0.55, 0.57]) * 0.3
    for i in range(0, T, 22): rect(img, 0, i + 4, T, i + 12, (60, 42, 28))          # sleepers
    for y0 in (T * 0.3, T * 0.64): rect(img, 0, y0, T, y0 + 6, (110, 108, 112)); rect(img, 0, y0 + 1, T, y0 + 2.5, (190, 190, 196))
    return np.clip(img, 0, 1)

def all_ground():
    """returns list of (name, array 64x64x3) in the order of the C enum GT_* (see gen_store_art.py)"""
    out = []
    def add(n, im): out.append((n, down2(im)))
    add('grass', grass(11)); add('grass2', grass(12, (82, 120, 52))); add('flowers', grass(13, (72, 114, 50), True))
    add('sidewalk', sidewalk(14))
    for k in ('HN', 'HS', 'VW', 'VE'): add('road_' + k, road(k, True, 21 + len(out)))
    for k in ('HN', 'HS', 'VW', 'VE'): add('plain_' + k, road(k, False, 21 + len(out)))
    add('road_X', asphalt(41)); add('cross_H', crosswalk(True, 42)); add('cross_V', crosswalk(False, 43))
    add('parking', parking(44, False)); add('parking_line', parking(45, True))
    add('water0', water(46, 0)); add('water1', water(46, 2.2))
    add('sand', sand(47)); add('rail', rail(48)); add('dirt', dirt(49))
    return out
