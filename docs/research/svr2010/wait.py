"""Sit through the entrance: two long waits with a shot after each."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/match_b.dst')
p.cycle(600); p.shot('/tmp/wr/e1.png')
p.cycle(600); p.shot('/tmp/wr/e2.png')
p.save('/tmp/wr/match_c.dst')
print('done')
