"""pg.py - poke at Tony Hawk's Proving Ground (DS, YT9E) in headless DeSmuME.

The ROM and the savestate stay outside the repository (they are copyrighted game data). Set PG_ROM and
PG_STATE, or keep the defaults below. The savestate holds the tutorial level, so one run costs about three
seconds instead of two minutes of menus. See reach_game.py for the path that made the state.

Nothing this file prints is committed unless it is a measured number and its address.
"""
import os
import struct

os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROM = os.environ.get('PG_ROM', '/tmp/sk8land/rom.bin')
STATE = os.environ.get('PG_STATE', '/tmp/sk8land/game1.dst')
MAIN = 0x02000000
SIZE = 0x400000


class PG:
    def __init__(self, state=STATE, rom=ROM):
        self.emu = DeSmuME()
        self.emu.open(rom)
        self.emu.volume_set(0)
        if state:
            self.emu.savestate.load_file(state)
            self.cycle(3)

    def cycle(self, n, key=None):
        m = keymask(Keys.__dict__['KEY_' + key]) if key else None
        if m:
            self.emu.input.keypad_add_key(m)
        for _ in range(n):
            self.emu.cycle(with_joystick=False)
        if m:
            self.emu.input.keypad_rm_key(m)

    def tap(self, key, n=6, gap=60):
        self.cycle(n, key)
        self.cycle(gap)

    def touch(self, x, y, n=14):
        self.emu.input.touch_set_pos(x, y)
        self.cycle(n)
        self.emu.input.touch_release()
        self.cycle(30)

    def raw(self):
        return bytes(self.emu.memory.unsigned[MAIN:MAIN + SIZE])

    def floats(self):
        return struct.unpack('<%df' % (SIZE // 4), self.raw())

    def words(self):
        return struct.unpack('<%dI' % (SIZE // 4), self.raw())

    def f(self, addr):
        return struct.unpack('<f', bytes(self.emu.memory.unsigned[addr:addr + 4]))[0]

    def w(self, addr):
        return struct.unpack('<I', bytes(self.emu.memory.unsigned[addr:addr + 4]))[0]

    def shot(self, path):
        self.emu.screenshot().convert('RGB').save(path)

    def save(self, path):
        self.emu.savestate.save_file(path)


def scan(a, b, lo=-60.0, hi=80.0, dlo=0.05, dhi=6.0):
    """Addresses whose float value moved between two dumps, inside a world-size range."""
    out = []
    for i, (x, y) in enumerate(zip(a, b)):
        if x != x or y != y:
            continue
        if not (lo <= x <= hi and lo <= y <= hi):
            continue
        d = y - x
        if dlo < abs(d) < dhi:
            out.append((MAIN + i * 4, x, y))
    return out
