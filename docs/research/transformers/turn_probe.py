"""turn_probe.py - turn on the spot and find the heading numbers.

Walking changes hundreds of buffers, but turning in place changes very little: the player's heading, and the camera's
heading as it trails it. Both are angles, so both climb steadily while the left key is held. Two such words in one
struct, one fast and one slow, are the player and the camera, and the ratio of their steps is the camera's follow rate.
"""
import sys
import numpy as np

sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

SAMPLES = 10
GAP = 2


def main():
    p = TF(state='/tmp/tf/play.dst')
    p.cycle(30)
    s0 = np.frombuffer(p.raw(), dtype='<u4').copy()
    p.cycle(20)
    s1 = np.frombuffer(p.raw(), dtype='<u4').copy()
    still = s0 != s1

    p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))
    snaps = []
    for _ in range(SAMPLES):
        p.cycle(GAP)
        snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
    p.shot('/tmp/tf/turn.png')
    A = np.stack(snaps)
    moved = (A[0] != A[-1]) & ~still
    print('words changing while turning but not while standing: %d' % int(moved.sum()))

    I = A.astype(np.int64)
    F = A.view('<f4')
    dI = np.diff(I, axis=0)
    dF = np.diff(F, axis=0)
    steady = ((np.sign(dI) == np.sign(dI[0:1])) | (dI == 0)).all(0) & (np.abs(dI).min(0) > 4)
    with np.errstate(invalid='ignore'):
        fin = np.isfinite(F).all(0)
        fsteady = ((np.sign(dF) == np.sign(dF[0:1])) | (dF == 0)).all(0) & (np.abs(dF).min(0) > 0.0002) & fin
    pick = np.where(moved & (steady | fsteady))[0]
    print('steady angle-like movers: %d' % len(pick))
    for i in pick[:30]:
        print('  %#x stepI %5d | I: %s | F: %s' % (
            0x02000000 + i * 4, int(np.abs(dI[:, i]).max()),
            ' '.join('%d' % v for v in I[:, i]), ' '.join('%.3f' % v for v in F[:, i])))


if __name__ == '__main__':
    main()
