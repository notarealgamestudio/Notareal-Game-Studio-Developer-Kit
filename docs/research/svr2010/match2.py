"""Skip the load, land in the match, walk and look for the wrestler's position."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_g.dst')
p.tap('START', 10, 80)
p.cycle(300)
p.shot('/tmp/wr/i0.png')
p.save('/tmp/wr/match_h.dst')
p.cycle(120)
p.shot('/tmp/wr/i1.png')
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(4):
    p.cycle(25)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
p.shot('/tmp/wr/i2.png')
A = np.stack(snaps).view('<f4')
d = np.diff(A, axis=0)
sgn = np.sign(d)
with np.errstate(invalid='ignore', over='ignore'):
    same = ((sgn == sgn[0:1]) | (sgn == 0)).all(0)
    step = np.abs(d).max(0); mn = np.abs(d).min(0)
    sel = same & (mn > 0.003) & (step < 5.0) & np.isfinite(A).all(0) & (np.abs(A).max(0) < 800)
idx = np.where(sel)[0]
print('steady ramps', len(idx))
for s, i in sorted(((float(step[i]), int(i)) for i in idx), reverse=True)[:15]:
    print('  %#x step %.3f : %s' % (0x02000000 + i * 4, s, ' '.join('%.2f' % v for v in A[:, i])))
print('done')
