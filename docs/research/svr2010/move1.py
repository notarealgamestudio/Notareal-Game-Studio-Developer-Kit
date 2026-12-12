"""move1.py - does the wrestler actually move from live.dst? Screenshot before and after holding UP, and count pixels."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
p.shot('/tmp/wr/mv_a.png')
a = np.asarray(p.emu.screenshot().convert('L'), dtype=np.int16)
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(60)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
p.cycle(10)
p.shot('/tmp/wr/mv_b.png')
b = np.asarray(p.emu.screenshot().convert('L'), dtype=np.int16)
print('changed pixels:', int((np.abs(a - b) > 12).sum()), 'of', a.size)
