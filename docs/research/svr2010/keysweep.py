"""Press each button once from the in-ring state and photograph the result, to find what starts the match."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/match_d.dst')
p.cycle(30)
for k in ('A', 'B', 'X', 'Y', 'L', 'R'):
    p.tap(k, 8, 40)
    p.cycle(80)
    p.shot('/tmp/wr/ks_%s.png' % k)
    print('pressed', k)
p.save('/tmp/wr/match_e.dst')
