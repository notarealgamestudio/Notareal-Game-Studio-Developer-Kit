"""states1.py - photograph a few savestates to find one that is a neutral, playable match."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

for name in ('live2', 'match_k', 'match_i', 'match_j'):
    try:
        p = SVR(state='/tmp/wr/%s.dst' % name)
        p.cycle(30)
        p.shot('/tmp/wr/st_%s.png' % name)
        print('shot', name)
    except Exception as e:
        print('fail', name, e)
