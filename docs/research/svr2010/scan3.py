"""Six samples while walking: a wrestler's position should ramp steadily in 1.3.12 fixed point."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_i.dst')
p.cycle(40)
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(5):
    p.cycle(24)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
p.shot('/tmp/wr/k1.png')
A = np.stack(snaps).astype(np.int64)
d = np.diff(A, axis=0)
sg = np.sign(d)
same = ((sg == sg[0:1]) | (sg == 0)).all(0)
step = np.abs(d).max(0)
mn = np.abs(d).min(0)
# 1.3.12: a unit is 4096; a walk of 1 unit in 24 frames is 4096
sel = same & (mn > 200) & (step < 8192) & (np.abs(A).max(0) < 819200)
idx = np.where(sel)[0]
print('1.3.12 ramps', len(idx))
for s, i in sorted(((int(step[i]), int(i)) for i in idx), reverse=True)[:18]:
    print('  %#x  %s' % (0x02000000 + i * 4, ' '.join('%.2f' % (v / 4096.0) for v in A[:, i])))
# 16.16 too
sel = same & (mn > 3000) & (step < 131072) & (np.abs(A).max(0) < 13107200)
idx = np.where(sel)[0]
print('16.16 ramps', len(idx))
for s, i in sorted(((int(step[i]), int(i)) for i in idx), reverse=True)[:12]:
    print('  %#x  %s' % (0x02000000 + i * 4, ' '.join('%.2f' % (v / 65536.0) for v in A[:, i])))
print('done')
