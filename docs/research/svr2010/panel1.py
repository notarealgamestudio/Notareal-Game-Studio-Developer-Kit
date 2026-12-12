"""panel1.py - try to clear the 'You cannot use a Card!' panel: long X hold, repeated X taps, and a touch."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
p.cycle(20, 'X')
p.cycle(40)
p.shot('/tmp/wr/pn_1.png')
for i in range(5):
    p.tap('X', 6, 20)
p.cycle(30)
p.shot('/tmp/wr/pn_2.png')
p.touch(128, 120, 16, 40)
p.shot('/tmp/wr/pn_3.png')
p.touch(60, 150, 16, 40)
p.shot('/tmp/wr/pn_4.png')
print('done')
