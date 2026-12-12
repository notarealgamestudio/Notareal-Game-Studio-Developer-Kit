"""padtest.py - does the pad reach the match? START should pause it."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
p.shot('/tmp/wr/pt_0.png')
p.tap('START', 8, 40)
p.shot('/tmp/wr/pt_1.png')
p.tap('START', 8, 40)
p.tap('A', 8, 20)
p.tap('A', 8, 20)
p.shot('/tmp/wr/pt_2.png')
print('done')
