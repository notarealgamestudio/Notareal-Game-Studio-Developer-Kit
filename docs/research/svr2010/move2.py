"""move2.py - clear the card panel with X, then check that UP moves the player."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
p.tap('X', 8, 40)
p.cycle(20)
p.shot('/tmp/wr/mv_c.png')
a = np.asarray(p.emu.screenshot().convert('L'), dtype=np.int16)
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(60)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
p.cycle(10)
p.shot('/tmp/wr/mv_d.png')
b = np.asarray(p.emu.screenshot().convert('L'), dtype=np.int16)
print('changed pixels after X:', int((np.abs(a - b) > 12).sum()))
p.save('/tmp/wr/live3.dst')
