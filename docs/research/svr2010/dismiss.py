"""The card overlay is in the way during the entrance. Try the pad and the touch screen to close it."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/match_a.dst')
p.cycle(20)
p.tap('B', 8, 60); p.cycle(60); p.shot('/tmp/wr/d0.png')
p.tap('A', 8, 60); p.cycle(60); p.shot('/tmp/wr/d1.png')
p.touch(240, 20); p.cycle(60); p.shot('/tmp/wr/d2.png')
p.touch(24, 240); p.cycle(60); p.shot('/tmp/wr/d3.png')
p.cycle(300); p.shot('/tmp/wr/d4.png')
p.save('/tmp/wr/match_b.dst')
print('done')
