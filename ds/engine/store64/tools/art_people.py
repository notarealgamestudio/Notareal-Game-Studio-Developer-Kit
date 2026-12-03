"""art_people.py - pre-rendered pedestrian sprites: 8 directions x (stand, 4 walk frames, lying) + hair / beard / glasses overlay layers.
Regions: 1 skin 2 shirt 3 pants 4 hair 5 shoes 6 dark (eyes, mouth, belt, glasses) 7 spare"""
import numpy as np
from sdfr import *
PW, PH = 48, 72
def person_scene(phase=None, lying=False, hair=-1, beard=False, glasses=False, bulky=False, with_body=True, long_hair=False):
    s = Scene(); sw = 0 if phase is None else np.sin(phase); w = 1.0
    bob = 0.0 if phase is None else -0.02 * abs(np.sin(phase)) * 0
    legA = 0.22 * sw * 1.0; leg_len = 0.9
    def rotx(y, z, a): return (y * np.cos(a) - z * np.sin(a), y * np.sin(a) + z * np.cos(a))
    if with_body:
        if lying: pass
        for side, sg in ((-1, -1), (1, 1)):
            ang = sg * (0.0 if phase is None else 0.62 * sw)
            hip = np.array([0.105 * side, 0.92 + bob, 0.0]); dy, dz = rotx(-0.86, 0, ang)[0], np.sin(ang) * 0.86
            knee = hip + np.array([0, -0.45 * np.cos(ang), 0.45 * np.sin(ang) * (1.0)]); foot = hip + np.array([0, -0.86 * np.cos(ang), 0.86 * np.sin(ang)])
            if phase is not None and ang > 0: knee[2] += 0.0
            s.add('cap', 3, a=hip, b=foot, r=0.075, smooth=0.0)                     # trouser leg
            s.add('box', 5, c=foot + np.array([0, 0.035, 0.05]), h=[0.055, 0.04, 0.13], r=0.035)    # shoe
            arm_ang = -sg * (0.0 if phase is None else 0.55 * sw)
            sh = np.array([0.215 * side * (1.3 if bulky else 1.0), 1.46 + bob, 0.0]); hand = sh + np.array([0.0, -0.62 * np.cos(arm_ang), 0.62 * np.sin(arm_ang)])
            s.add('cap', 2, a=sh, b=sh + (hand - sh) * 0.55, r=0.055 * (1.2 if bulky else 1.0))                 # sleeve
            s.add('cap', 1, a=sh + (hand - sh) * 0.5, b=hand, r=0.045)                                           # forearm
            s.add('sph', 1, c=hand, r=0.055)                                                                      # hand
        tw = 0.17 * (1.35 if bulky else 1.0)
        s.add('bul', 2, c=[0, 1.26 + bob, 0], h=[tw + 0.02, 0.27, 0.115 * (1.3 if bulky else 1.0)], r=0.07, taper=0.12, smooth=0.03)    # torso
        s.add('box', 6, c=[0, 0.98 + bob, 0], h=[tw * 0.98, 0.028, 0.115 * (1.3 if bulky else 1.0)], r=0.01)                            # belt
        s.add('box', 3, c=[0, 0.92 + bob, 0], h=[tw * 0.95, 0.09, 0.11], r=0.05)                                                        # hips
        s.add('cap', 1, a=[0, 1.52 + bob, 0], b=[0, 1.60 + bob, 0.005], r=0.052)                                                       # neck
        s.add('sph', 1, c=[0, 1.69 + bob, 0.01], r=[0.105, 0.125, 0.115])                                                              # head
        s.add('sph', 1, c=[0, 1.665 + bob, 0.115], r=0.026)                                                                            # nose
        s.add('sph', 1, c=[-0.104, 1.69 + bob, 0.0], r=0.022); s.add('sph', 1, c=[0.104, 1.69 + bob, 0.0], r=0.022)                      # ears
        s.add('sph', 6, c=[-0.045, 1.705 + bob, 0.1], r=0.018); s.add('sph', 6, c=[0.045, 1.705 + bob, 0.1], r=0.018)                    # eyes
        s.add('box', 6, c=[0, 1.628 + bob, 0.105], h=[0.035, 0.006, 0.01], r=0.004)                                                      # mouth
    if hair == 0:    s.add('sph', 4, c=[0, 1.735 + bob, -0.012], r=[0.112, 0.105, 0.118])                                                 # short hair cap
    if hair == 1:
        s.add('sph', 4, c=[0, 1.735 + bob, -0.01], r=[0.114, 0.108, 0.12]); s.add('cap', 4, a=[-0.095, 1.70 + bob, -0.03], b=[-0.09, 1.42 + bob, -0.08], r=0.045); s.add('cap', 4, a=[0.095, 1.70 + bob, -0.03], b=[0.09, 1.42 + bob, -0.08], r=0.045); s.add('box', 4, c=[0, 1.58 + bob, -0.1], h=[0.1, 0.17, 0.03], r=0.02)
    if hair == 3:
        s.add('sph', 4, c=[0, 1.745 + bob, -0.01], r=[0.114, 0.085, 0.12]); s.add('box', 4, c=[0, 1.715 + bob, 0.13], h=[0.095, 0.01, 0.07], r=0.008)    # cap + brim
    if beard: s.add('sph', 4, c=[0, 1.64 + bob, 0.055], r=[0.09, 0.07, 0.065]); 
    if glasses:
        s.add('box', 6, c=[-0.048, 1.705 + bob, 0.11], h=[0.034, 0.024, 0.006], r=0.004); s.add('box', 6, c=[0.048, 1.705 + bob, 0.11], h=[0.034, 0.024, 0.006], r=0.004); s.add('box', 6, c=[0, 1.708 + bob, 0.11], h=[0.02, 0.004, 0.005], r=0.002)
    return s

def lying_scene():
    s = Scene()
    s.add('cap', 3, a=[-0.10, 0.12, -0.78], b=[-0.10, 0.12, -0.1], r=0.085); s.add('cap', 3, a=[0.10, 0.12, -0.74], b=[0.12, 0.12, -0.06], r=0.085)
    s.add('box', 5, c=[-0.1, 0.1, -0.88], h=[0.06, 0.05, 0.13], r=0.04); s.add('box', 5, c=[0.1, 0.1, -0.85], h=[0.06, 0.05, 0.13], r=0.04)
    s.add('box', 2, c=[0, 0.16, 0.28], h=[0.20, 0.13, 0.30], r=0.09, smooth=0.03); s.add('box', 3, c=[0, 0.14, -0.1], h=[0.19, 0.12, 0.1], r=0.07)
    s.add('cap', 2, a=[-0.24, 0.14, 0.45], b=[-0.34, 0.1, 0.0], r=0.06); s.add('cap', 2, a=[0.24, 0.14, 0.45], b=[0.36, 0.1, 0.2], r=0.06)
    s.add('sph', 1, c=[-0.34, 0.1, -0.05], r=0.055); s.add('sph', 1, c=[0.37, 0.1, 0.16], r=0.055)
    s.add('sph', 1, c=[0, 0.14, 0.7], r=[0.11, 0.115, 0.125]); s.add('sph', 4, c=[0, 0.2, 0.72], r=[0.115, 0.08, 0.12])
    return s

def build():
    """returns dict: frames[8][6] (stand, w0..w3, lie) uint8 arrays PHxPW (body, no hair), overlays: hair[style 0,1,3][8], beard[8], glasses[8]"""
    frames = []; ov = {'hair0': [], 'hair1': [], 'hair3': [], 'beard': [], 'glass': []}
    for k in range(8):
        yaw = k * np.pi / 4; row = []
        row.append(render(person_scene(None), yaw, W=PW, H=PH))
        for ph in (0.0, np.pi / 2, np.pi, 1.5 * np.pi): row.append(render(person_scene(ph), yaw, W=PW, H=PH))
        row.append(render(lying_scene(), yaw, W=PW, H=PH, cy=0.2, el=np.radians(15)))
        frames.append(row)
        base = render(person_scene(None, hair=-1), yaw, W=PW, H=PH)
        for name, kw in (('hair0', dict(hair=0)), ('hair1', dict(hair=1)), ('hair3', dict(hair=3)), ('beard', dict(beard=True)), ('glass', dict(glasses=True))):
            full = render(person_scene(None, **kw), yaw, W=PW, H=PH); reg = {'hair0': 4, 'hair1': 4, 'hair3': 4, 'beard': 4, 'glass': 6}[name]
            m = ((full >> 4) == reg) & ((base >> 4) != reg) if name != 'glass' else ((full >> 4) == 6)
            if name == 'glass': m = ((full >> 4) == 6) & (full != base)
            ov[name].append(np.where(m, full, 0).astype(np.uint8))
    return frames, ov

if __name__ == '__main__':
    from PIL import Image
    fr, ov = build(); sheet = np.zeros((PH * 6, PW * 8, 3), np.uint8)
    pal = {1: (230, 180, 140), 2: (200, 60, 60), 3: (50, 70, 130), 4: (60, 40, 25), 5: (30, 30, 30), 6: (15, 15, 20), 7: (200, 200, 60)}
    for k in range(8):
        for f in range(6):
            im = fr[k][f]; layers = [im]
            if f < 5: layers += [ov['hair0'][k], ov['beard'][k] * 0, ov['glass'][k]]
            sh = np.zeros((PH, PW, 3), np.uint8)
            for L in layers:
                for r, c in pal.items():
                    m = (L >> 4) == r; sf = (0.35 + 0.85 * (L & 15) / 15.0)[m][:, None]; sh[m] = np.clip(np.array(c) * sf, 0, 255)
            sheet[f * PH:(f + 1) * PH, k * PW:(k + 1) * PW] = sh
    Image.fromarray(sheet).resize((PW * 8 * 2, PH * 6 * 2), Image.NEAREST).save('/tmp/people.png')
