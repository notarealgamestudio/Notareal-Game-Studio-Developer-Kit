"""Hold UP and look for floats that ramp steadily: a wrestler's position should look like that."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR

p = SVR(state='/tmp/wr/match_d.dst')
p.cycle(30)
p.emu.input.keypad_add_key(__import__('desmume.controls', fromlist=['Keys']).keymask(
    __import__('desmume.controls', fromlist=['Keys']).Keys.KEY_UP))
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(5):
    p.cycle(20)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
A = np.stack(snaps).view('<f4')
d = np.diff(A, axis=0)
sgn = np.sign(d)
same = ((sgn == sgn[0:1]) | (sgn == 0)).all(0)
step = np.abs(d).max(0)
mn = np.abs(d).min(0)
sel = same & (mn > 0.004) & (step < 3.0) & np.isfinite(A).all(0) & (np.abs(A).max(0) < 500)
idx = np.where(sel)[0]
print('steady ramps', len(idx))
for i in sorted(((float(step[i]), int(i)) for i in idx), reverse=True)[:20]:
    print('  %#x step %.3f : %s' % (0x02000000 + i[1] * 4, i[0], ' '.join('%.2f' % v for v in A[:, i[1]])))
print('done')
