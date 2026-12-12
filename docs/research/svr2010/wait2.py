"""Sit through both entrances (long). Photograph twice and keep the state."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/match_e.dst')
p.cycle(700); p.shot('/tmp/wr/f1.png')
p.cycle(700); p.shot('/tmp/wr/f2.png')
p.save('/tmp/wr/match_f.dst')
print('done')
