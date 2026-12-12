"""find_player.py - find what moves steadily when the player walks, in both float and 16.16 fixed point.

The first version allowed only steps of 0.001 units or more, which is far too coarse for a float walk of about 0.05 a
frame, so it found nothing. This version samples eight frames while the run key is held and keeps any word that changes
in the same direction on every frame with a small step, read both ways:

  * as a float, step 0.002 .. 0.5;
  * as 16.16 fixed point, step 1 .. 0x4000.

A world position that follows the player, and the camera that trails it, both pass. A clock passes too, so every hit is
printed with its neighbours and must be checked against a second run in the opposite direction.
"""
import sys
import numpy as np

sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

STEPS = 8


def sweep(A, kind):
    if kind == 'float':
        V = A.copy().view('<f4')
        lo, hi = 0.002, 0.5
    else:
        V = A - (A >= 0x80000000) * 0x100000000
        lo, hi = 1, 0x4000
    d = np.diff(V, axis=0)
    with np.errstate(invalid='ignore'):
        if kind == 'float':
            good = np.isfinite(V).all(0) & np.isfinite(d).all(0)
        else:
            good = np.ones(V.shape[1], bool)
        sign = np.sign(d)
        steady = ((sign == sign[0:1]) | (sign == 0)).all(0)
        step = np.abs(d).max(0)
        low = np.abs(d).min(0)
        total = np.abs(V[-1] - V[0])
        pick = good & steady & (low >= lo) & (step <= hi) & (total > lo * 3)
    idx = np.where(pick)[0]
    print('\n--- %s: %d steady movers ---' % (kind, len(idx)))
    for i in sorted(idx, key=lambda k: -float(total[k]))[:16]:
        print('  %#x  step %.4f  total %.3f : %s' % (
            0x02000000 + i * 4, float(step[i]), float(total[i]),
            ' '.join('%.3f' % v for v in V[:, i])))
    return idx


def main():
    p = TF(state='/tmp/tf/play.dst')
    p.cycle(30)
    p.shot('/tmp/tf/fp0.png')
    p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
    snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
    for _ in range(STEPS):
        p.cycle(1)
        snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    p.cycle(20)
    p.shot('/tmp/tf/fp1.png')
    A = np.stack(snaps)
    sweep(A, 'float')
    sweep(A, '16.16')


if __name__ == '__main__':
    main()
