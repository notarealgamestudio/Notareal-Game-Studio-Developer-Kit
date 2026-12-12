"""pad6.py - find the pad struct the direct way: words that differ only while a key is held.

Dump with nothing held, with UP held, and again with nothing held. A word that is equal in the first and last dump and
different in the middle one is a key state. That is the pad struct, without tracing the library at all.
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
p.cycle(10)


def d():
    return np.frombuffer(p.raw(), dtype='<u4').copy()


a = d()
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(3)
b = d()
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
p.cycle(4)
c = d()
same_ac = (a == c)
diff_ab = (a != b)
idx = np.where(same_ac & diff_ab)[0]
print('words that change only while UP is held:', len(idx))
for i in idx[:40]:
    print('  %#x  %08x -> %08x -> %08x' % (0x02000000 + i * 4, a[i], b[i], c[i]))
