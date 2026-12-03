"""art_cars.py - pre-rendered cars for Convenience Store 64: sedan, pickup, police cruiser, 9 views (0..180 deg, the rest are mirrored in game).
Regions: 1 body paint 2 glass 3 tyre 4 chrome/trim 5 headlight 6 taillight 7 dark (arches, grille, underbody) 8 accent (police white, plate) 9 red lamp 10 blue lamp"""
import numpy as np
from sdfr import *
CW, CH, PPM, CY = 128, 72, 26.0, 0.55
def car_scene(kind):
    s = Scene(); L = 2.2 if kind != 'pickup' else 2.45
    # underbody + body shell
    s.add('box', 7, c=[0, 0.22, 0], h=[0.80, 0.08, L - 0.15], r=0.05)
    if kind == 'pickup':
        s.add('bul', 1, c=[0, 0.58, 0.95], h=[0.90, 0.30, 1.50], r=0.22, taper=0.04, smooth=0.1)             # hood + engine bay + cab floor
        s.add('bul', 1, c=[0, 0.62, -1.15], h=[0.92, 0.30, 1.15], r=0.12)                                       # bed outer
        s.add('box', 7, c=[0, 0.82, -1.15], h=[0.76, 0.07, 1.00], r=0.02)                                       # bed floor (dark liner)
        s.add('bul', 2, c=[0, 1.12, 0.35], h=[0.78, 0.30, 0.62], r=0.18, taper=0.22, taperz=0.28, smooth=0.05)  # cab glass
        s.add('box', 1, c=[0, 1.43, 0.33], h=[0.68, 0.035, 0.45], r=0.03)                                       # cab roof
        for sx in (-1, 1): s.add('box', 1, c=[sx * 0.88, 0.95, -1.15], h=[0.04, 0.12, 1.1], r=0.03)             # bed walls
        s.add('box', 1, c=[0, 0.95, -2.24], h=[0.88, 0.12, 0.04], r=0.03)                                       # tailgate
    else:
        s.add('bul', 1, c=[0, 0.58, 0], h=[0.90, 0.30, L], r=0.24, taper=0.05, smooth=0.1)
        s.add('bul', 2, c=[0, 1.08, -0.25], h=[0.78, 0.30, 0.95], r=0.20, taper=0.24, taperz=0.30, smooth=0.05)
        s.add('box', 1, c=[0, 1.385, -0.27], h=[0.66, 0.035, 0.62], r=0.03)
        for sx in (-1, 1): s.add('cap', 1, a=[sx * 0.72, 0.9, -0.65], b=[sx * 0.62, 1.34, -0.55], r=0.035); s.add('cap', 1, a=[sx * 0.75, 0.9, 0.22], b=[sx * 0.66, 1.34, 0.12], r=0.03)
    zf = 2.2 if kind != 'pickup' else 2.45
    # wheels with dark arch ring behind
    zs = (1.35, -1.35) if kind != 'pickup' else (1.45, -1.55)
    for sx in (-1, 1):
        for z in zs:
            s.add('cyx', 7, c=[sx * 0.84, 0.36, z], hw=0.14, r=0.41); s.add('cyx', 3, c=[sx * 0.86, 0.33, z], hw=0.115, r=0.33, round=0.04); s.add('cyx', 4, c=[sx * 0.97, 0.33, z], hw=0.02, r=0.19)
    # lamps, grille, bumpers, plate, mirrors
    for sx in (-1, 1):
        s.add('box', 5, c=[sx * 0.62, 0.66, zf - 0.03], h=[0.2, 0.07, 0.04], r=0.02); s.add('box', 6, c=[sx * 0.66, 0.68, -zf + 0.03], h=[0.2, 0.07, 0.035], r=0.02)
        s.add('box', 1, c=[sx * 0.9, 1.05 if kind != 'pickup' else 1.2, 0.35 if kind != 'pickup' else 0.78], h=[0.07, 0.05, 0.08], r=0.03)
    s.add('box', 7, c=[0, 0.58, zf - 0.02], h=[0.34, 0.1, 0.04], r=0.02); s.add('box', 4, c=[0, 0.33, zf + 0.02], h=[0.84, 0.06, 0.06], r=0.03); s.add('box', 4, c=[0, 0.34, -zf - 0.02], h=[0.84, 0.06, 0.06], r=0.03)
    s.add('box', 8, c=[0, 0.5, -zf - 0.06], h=[0.2, 0.07, 0.01], r=0.005)
    if kind == 'cop':
        for sx in (-1, 1): s.add('box', 8, c=[sx * 0.915, 0.62, -0.02], h=[0.02, 0.2, 1.0], r=0.01)
        s.add('box', 7, c=[0, 1.45, -0.27], h=[0.5, 0.05, 0.1], r=0.03); s.add('box', 9, c=[-0.25, 1.52, -0.27], h=[0.22, 0.045, 0.085], r=0.03); s.add('box', 10, c=[0.25, 1.52, -0.27], h=[0.22, 0.045, 0.085], r=0.03)
    return s
SHINE = {1: 0.55, 2: 0.9, 4: 1.0, 5: 0.7}
def build():
    out = {}
    for kind in ('sedan', 'pickup', 'cop'):
        sc = car_scene('sedan' if kind == 'sedan' else kind)
        out[kind] = [render(sc, k * np.pi / 8, W=CW, H=CH, ppm=PPM if kind != 'pickup' else PPM * 0.96, cy=CY, shine=SHINE, rim=0.22) for k in range(9)]
    return out
if __name__ == '__main__':
    from PIL import Image
    o = build(); pal = {1: (200, 40, 40), 2: (70, 100, 130), 3: (28, 28, 30), 4: (200, 200, 205), 5: (255, 250, 200), 6: (230, 30, 30), 7: (20, 20, 24), 8: (240, 240, 240), 9: (255, 30, 30), 10: (40, 80, 255)}
    sheet = np.zeros((CH * 3, CW * 9, 3), np.uint8)
    for ki, kind in enumerate(o):
        for k, im in enumerate(o[kind]):
            sh = np.zeros((CH, CW, 3), np.uint8)
            for r, c in pal.items():
                m = (im >> 4) == r; sf = (0.3 + 0.9 * (im & 15) / 15.0)[m][:, None]; sh[m] = np.clip(np.array(c) * sf, 0, 255)
            sheet[ki * CH:(ki + 1) * CH, k * CW:(k + 1) * CW] = sh
    Image.fromarray(sheet).save('/tmp/cars.png')
