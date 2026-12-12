"""probe4.py - words that change ONLY while the player walks.

Standing still the scene still animates (the world may be rebuilt around the player), so a plain "what changed" scan is
noise. This takes three snapshots standing still to learn what moves on its own, then walks and keeps the words that
change while walking but were frozen while standing. Anything that tracks the player or the camera must be in that set.

Prints, for each such word, eight frames of the walk read as float and as 16.16, so a position (steady ramp) stands out
from a buffer refill (jump to a new block).
"""
import sys
import numpy as np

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
    print('words changing while standing still: %d' % int(still.sum()))

    p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
    snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
    for _ in range(7):
        p.cycle(1)
        snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    p.shot('/tmp/tf/probe4.png')
    A = np.stack(snaps)
    moved = (A[0] != A[-1]) & ~still
    print('words changing only while walking: %d' % int(moved.sum()))

    F = A.view('<f4')
    I = A.astype(np.int64)
    dF = np.diff(F, axis=0)
    dI = np.diff(I, axis=0)
    fs = ((np.sign(dF) == np.sign(dF[0:1])) | (dF == 0)).all(0) & (np.abs(dF).min(0) > 0.0005)
    is_ = ((np.sign(dI) == np.sign(dI[0:1])) | (dI == 0)).all(0) & (np.abs(dI).min(0) > 8)
    pick = np.where(moved & (fs | is_))[0]
    print('steady movers among them: %d' % len(pick))
    for i in pick[:24]:
        print('  %#x float %s | 16.16 %s' % (
            0x02000000 + i * 4,
            ' '.join('%.3f' % v for v in F[:, i]),
            ' '.join('%d' % v for v in I[:, i])))


if __name__ == '__main__':
    main()
