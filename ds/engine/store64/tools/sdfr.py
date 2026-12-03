"""sdfr.py - tiny signed-distance-field renderer used to PRE-RENDER the sprites of Convenience Store 64 (people, cars, trees, street furniture).
Orthographic camera at a fixed elevation, sphere tracing in numpy, soft key light + AO + rim + spec, 2x supersampled.
Output per sprite: uint8 array, high nibble = region id (0 = transparent), low nibble = shade 0..15  (recoloured by the game at draw time)."""
import numpy as np

def smin(a, b, k): h = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1); return b * (1 - h) + a * h - k * h * (1 - h)
def rot_y(p, yaw):
    c, s = np.cos(yaw), np.sin(yaw); x = p[:, 0] * c - p[:, 2] * s; z = p[:, 0] * s + p[:, 2] * c; return np.stack([x, p[:, 1], z], 1)

class Prim:
    def __init__(self, kind, region, **kw): self.kind = kind; self.region = region; self.kw = kw
    def d(self, p):
        k = self.kw
        if self.kind == 'sph':
            c = np.array(k['c'], np.float32); r = np.array(k['r'], np.float32)
            if r.ndim == 0: return np.linalg.norm(p - c, axis=1) - r
            q = (p - c) / r; return (np.linalg.norm(q, axis=1) - 1.0) * float(r.min())
        if self.kind == 'cap':
            a = np.array(k['a'], np.float32); b = np.array(k['b'], np.float32); pa = p - a; ba = b - a
            h = np.clip((pa @ ba) / (ba @ ba), 0, 1); return np.linalg.norm(pa - h[:, None] * ba, axis=1) - k['r']
        if self.kind == 'box':
            c = np.array(k['c'], np.float32); hb = np.array(k['h'], np.float32); q = np.abs(p - c) - hb + k.get('r', 0)
            return np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(axis=1), 0) - k.get('r', 0)
        if self.kind == 'cyx':   # cylinder with axis along x (wheels)
            c = np.array(k['c'], np.float32); q = p - c; dr = np.sqrt(q[:, 1] ** 2 + q[:, 2] ** 2) - k['r']; dx = np.abs(q[:, 0]) - k['hw']
            return np.minimum(np.maximum(dr, dx), 0) + np.linalg.norm(np.stack([np.maximum(dr, 0), np.maximum(dx, 0)], 1), axis=1) - k.get('round', 0.0)
        if self.kind == 'bul':   # bulged box: box whose half-size tapers (cabin)
            c = np.array(k['c'], np.float32); q = p - c; t = np.clip((q[:, 1] / k['h'][1] + 1) / 2, 0, 1)
            hx = k['h'][0] * (1 - k.get('taper', 0.0) * t); hz = k['h'][2] * (1 - k.get('taperz', 0.0) * t)
            qq = np.stack([np.abs(q[:, 0]) - hx + k['r'], np.abs(q[:, 1]) - k['h'][1] + k['r'], np.abs(q[:, 2]) - hz + k['r']], 1)
            return np.linalg.norm(np.maximum(qq, 0), axis=1) + np.minimum(qq.max(axis=1), 0) - k['r']
        raise ValueError(self.kind)

class Scene:
    def __init__(self): self.prims = []; self.groups = []   # groups: list of (smooth k, [prim idx]) merged by smooth-min
    def add(self, kind, region, **kw): self.prims.append(Prim(kind, region, **kw)); return len(self.prims) - 1
    def eval(self, p, want_region=False):
        best = np.full(len(p), 1e9, np.float32); reg = np.zeros(len(p), np.uint8)
        for pr in self.prims:
            d = pr.d(p); sm = pr.kw.get('smooth', 0)
            if sm: d2 = smin(best, d, sm)
            else: d2 = np.minimum(best, d)
            if want_region:
                closer = d < best - (0 if not sm else 0.0); reg = np.where(closer, pr.region, reg)
            best = d2
        return (best, reg) if want_region else best

def render(scene, yaw=0.0, el=np.radians(15), W=48, H=72, ppm=35.5, cx=0.0, cy=0.9, ss=2, light=(-0.55, 0.75, 0.62), shine=None, rim=0.18, ao_k=1.0, tilt_z=0.0):
    """Render scene rotated by `yaw` about +y; view centre (cx, cy) in metres at the screen centre.  Returns (H,W) uint8 region<<4|shade."""
    w, h = W * ss, H * ss
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float32); u = (xs - w / 2 + 0.5) / (ppm * ss); v = (h / 2 - ys - 0.5) / (ppm * ss)
    d = np.array([0, -np.sin(el), -np.cos(el)], np.float32); right = np.array([1, 0, 0], np.float32); up = np.array([0, np.cos(el), -np.sin(el)], np.float32)
    centre = np.array([0, cy, 0], np.float32) + np.array([cx, 0, 0], np.float32)
    o = centre + u.reshape(-1, 1) * right + v.reshape(-1, 1) * up - d * 6.0
    o = o.astype(np.float32); n = o.shape[0]; t = np.zeros(n, np.float32); alive = np.ones(n, bool); hit = np.zeros(n, bool)
    # rotate the *scene* by rotating sample points the opposite way
    def S(pw): return scene.eval(rot_y(pw, -yaw))
    for it in range(56):
        idx = np.nonzero(alive)[0]
        if len(idx) == 0: break
        pp = o[idx] + d * t[idx][:, None]; dd = S(pp)
        h_ = dd < 0.004; hit[idx[h_]] = True; alive[idx[h_]] = False
        t[idx] += np.maximum(dd, 0.004) * 0.9
        far = t > 12.0; alive[far] = False
    out = np.zeros(n, np.uint8); hi = np.nonzero(hit)[0]
    if len(hi):
        P = o[hi] + d * t[hi][:, None]; Po = rot_y(P, -yaw)
        _, reg = scene.eval(Po, True)
        e = 0.01; nx = scene.eval(Po + [e, 0, 0]) - scene.eval(Po - [e, 0, 0]); ny = scene.eval(Po + [0, e, 0]) - scene.eval(Po - [0, e, 0]); nz = scene.eval(Po + [0, 0, e]) - scene.eval(Po - [0, 0, e])
        N = np.stack([nx, ny, nz], 1); N /= (np.linalg.norm(N, axis=1, keepdims=True) + 1e-9)
        Nw = rot_y(N, yaw)                               # world-space normal
        L = np.array(light, np.float32); L /= np.linalg.norm(L); dif = np.clip(Nw @ L, 0, 1)
        sky = 0.5 + 0.5 * Nw[:, 1]                       # hemisphere ambient
        ao = np.ones(len(hi), np.float32)
        for k, dist in enumerate((0.06, 0.16, 0.32)):
            dd = scene.eval(Po + N * dist); ao -= np.clip(dist - dd, 0, 1) * (0.9 / (k + 1)) * ao_k
        ao = np.clip(ao, 0.25, 1)
        view = -d; rimv = np.clip(1 - np.clip(Nw @ view, 0, 1), 0, 1) ** 3 * rim
        spec = np.zeros(len(hi), np.float32)
        if shine:
            hv = L + view; hv /= np.linalg.norm(hv); sp = np.clip(Nw @ hv, 0, 1); gl = np.array([shine.get(int(r), 0) for r in reg], np.float32); spec = (sp ** 28) * gl * 1.1
        lum = (0.20 + 0.62 * dif + 0.22 * sky) * ao + rimv + spec
        sh = np.clip(np.round(lum * 12.0), 0, 15).astype(np.uint8)
        out[hi] = (reg.astype(np.uint8) << 4) | sh
    img = out.reshape(h, w)
    # supersample down: coverage >= half -> opaque; region = most common among covered; shade = mean
    img4 = img.reshape(H, ss, W, ss).transpose(0, 2, 1, 3).reshape(H, W, ss * ss); cov = (img4 > 0)
    cnt = cov.sum(axis=2); regs = (img4 >> 4); shs = (img4 & 15).astype(np.float32)
    best = np.zeros((H, W), np.uint8); bestc = np.zeros((H, W), np.int32)
    for r in range(1, 16):
        c = ((regs == r) & cov).sum(axis=2); m = c > bestc; best[m] = r; bestc[m] = c[m]
    shm = (shs * cov).sum(axis=2) / np.maximum(cnt, 1); res = np.where(cnt * 2 >= ss * ss, (best << 4) | np.clip(np.round(shm), 0, 15).astype(np.uint8), 0).astype(np.uint8)
    return res
