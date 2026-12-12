"""Press A to start a move and look for counting words: an animation frame counter is a +1 ramp that resets."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_i.dst')
p.cycle(40)
p.shot('/tmp/wr/l0.png')
p.emu.input.keypad_add_key(keymask(Keys.KEY_A))
p.cycle(6)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_A))
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(39):
    p.cycle(1)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
p.shot('/tmp/wr/l1.png')
A = np.stack(snaps).astype(np.int64)
d = np.diff(A, axis=0)
plus1 = (d == 1)
# longest run of +1 starting anywhere
n = A.shape[0]
best = np.zeros(A.shape[1], dtype=np.int32)
run = np.zeros(A.shape[1], dtype=np.int32)
for f in range(n - 1):
    run = np.where(plus1[f], run + 1, 0)
    best = np.maximum(best, run)
idx = np.where((best >= 6) & (A.max(0) < 400))[0]
print('counting words', len(idx))
for i in idx[:20]:
    print('  %#x  %s' % (0x02000000 + i * 4, ' '.join(str(int(v)) for v in A[:, i])))
p.save('/tmp/wr/match_j.dst')
print('done')
