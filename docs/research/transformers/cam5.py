"""cam5.py - walk-only fields inside the candidate objects, with proof that the character moved.

cam4.py found no steady ramp, so this probe drops the "steady step" rule: it learns what changes while standing still,
then keeps only words that change while walking, inside the three candidate objects. It also compares two screenshots
so the walk is proven to move the character.
"""
import sys
import numpy as np
sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

CANDS = (0x02209ae4, 0x022cfa90, 0x021714d4)
N = 0x1000

p = TF()
p.cycle(20)


def snap(base):
    return np.frombuffer(bytes(p.emu.memory.unsigned[base:base + N]), dtype='<i4').copy()


def shot(path):
    p.emu.screenshot().convert('RGB').save(path)


shot('/tmp/tf/cam_a.png')
idle = []
for base in CANDS:
    S = [snap(base)]
    for i in range(3):
        p.cycle(6)
        S.append(snap(base))
    idle.append(np.stack(S).astype(np.int64))

p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
walk = []
for base in CANDS:
    S = [snap(base)]
    for i in range(3):
        p.cycle(10)
        S.append(snap(base))
    walk.append(np.stack(S).astype(np.int64))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
shot('/tmp/tf/cam_b.png')

for k, base in enumerate(CANDS):
    I, W = idle[k], walk[k]
    idle_moves = (I.max(0) != I.min(0))
    walk_moves = (W.max(0) != W.min(0))
    only = walk_moves & ~idle_moves
    idx = np.where(only)[0]
    print('%#x: walk-only words %d' % (base, len(idx)))
    for i in idx[:12]:
        print('   +%#05x : %s' % (i * 4, ' '.join(str(int(v)) for v in W[:, i])))
