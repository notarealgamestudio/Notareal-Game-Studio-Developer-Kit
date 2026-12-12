"""Is the match live, and does holding UP move the wrestler? Dump RAM before and after the walk."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR

p = SVR(state='/tmp/wr/match_c.dst')
p.cycle(240)
p.shot('/tmp/wr/x0.png')
a = np.frombuffer(p.raw(), dtype='<u4').copy()
p.cycle(90, 'UP')
p.shot('/tmp/wr/x1.png')
b = np.frombuffer(p.raw(), dtype='<u4').copy()
print('words changed', int((a != b).sum()))
fa = a.view('<f4'); fb = b.view('<f4')
d = fb - fa
ok = np.isfinite(fa) & np.isfinite(fb) & (np.abs(d) > 0.05) & (np.abs(d) < 40) & (np.abs(fa) < 300)
idx = np.where(ok)[0]
print('float moves', len(idx))
for i in idx[:25]:
    print('  %#x  %.3f -> %.3f' % (0x02000000 + i * 4, fa[i], fb[i]))
p.save('/tmp/wr/match_d.dst')
print('done')
