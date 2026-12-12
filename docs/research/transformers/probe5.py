"""probe5.py - the same walk-only hunt with a longer walk, plus proof on screen that the player really moved.

Eight frames was probably too short for the character to start walking, which would explain why probe4 found no steady
mover. This walk lasts 40 frames, samples every 5, and compares the first and last screenshot so the movement is not
assumed.
"""
import sys
import numpy as np
from PIL import Image, ImageChops

sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask


def main():
    p = TF(state='/tmp/tf/play.dst')
    p.cycle(30)

    s0 = np.frombuffer(p.raw(), dtype='<u4').copy()
    p.cycle(20)
    s1 = np.frombuffer(p.raw(), dtype='<u4').copy()
    still = s0 != s1

    p.shot('/tmp/tf/p5_0.png')
    p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
    snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
    for _ in range(7):
        p.cycle(5)
        snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    p.shot('/tmp/tf/p5_1.png')

    a = Image.open('/tmp/tf/p5_0.png')
    b = Image.open('/tmp/tf/p5_1.png')
    diff = np.asarray(ImageChops.difference(a, b)).mean()
    print('mean pixel difference over the walk: %.2f (0 would be no movement on screen)' % diff)

    A = np.stack(snaps)
    moved = (A[0] != A[-1]) & ~still
    print('words changing only while walking: %d' % int(moved.sum()))
    F = A.view('<f4')
    I = A.astype(np.int64)
    dF = np.diff(F, axis=0)
    dI = np.diff(I, axis=0)
    with np.errstate(invalid='ignore'):
        fs = ((np.sign(dF) == np.sign(dF[0:1])) | (dF == 0)).all(0) & (np.abs(dF).min(0) > 0.0005)
        fin = np.isfinite(F).all(0)
    is_ = ((np.sign(dI) == np.sign(dI[0:1])) | (dI == 0)).all(0) & (np.abs(dI).min(0) > 8)
    pick = np.where(moved & ((fs & fin) | is_))[0]
    print('steady movers among them: %d' % len(pick))
    for i in pick[:24]:
        print('  %#x float %s | 16.16 %s' % (
            0x02000000 + i * 4,
            ' '.join('%.3f' % v for v in F[:, i]),
            ' '.join('%d' % v for v in I[:, i])))


if __name__ == '__main__':
    main()
