"""tf.py - drive Transformers: Autobots (DS, USA) in headless DeSmuME and read its memory.

The ROM is copyrighted game data and stays outside the repository (default /tmp/tf/out/...). Set TF_ROM or TF_STATE
to point somewhere else. Nothing this file prints is committed unless it is a measured number with its address.

Method notes come from docs/research/sk8land/README.md, which did the same job for Tony Hawk's Proving Ground:
  * the ARM9 image starts at RAM 0x02000000, so file offset = RAM address - 0x02000000;
  * some hot code runs from the instruction cache at 0x01ffxxxx, so a breakpoint on the RAM copy never fires;
  * memory reads go through a per-byte C call, so always copy with bytes() and never slice live memory twice;
  * the game keeps world coordinates as 16.16 fixed point, not floats.
"""
import os
import struct

os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROM = os.environ.get('TF_ROM', '/tmp/tf/out/1161 - Transformers - Autobots (U)(XenoPhobia).nds')
STATE = os.environ.get('TF_STATE', '/tmp/tf/play.dst')
MAIN = 0x02000000
SIZE = 0x400000


class TF:
    def __init__(self, state=STATE, rom=ROM):
        self.emu = DeSmuME()
        self.emu.open(rom)
        self.emu.volume_set(0)
        if state and os.path.exists(state):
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

    def tap(self, key, n=6, gap=40):
        self.cycle(n, key)
        self.cycle(gap)

    def touch(self, x, y, n=14):
        """The touch screen needs a held tap; a one-frame tap is ignored (Proving Ground finding)."""
        self.emu.input.touch_set_pos(x, y)
        self.cycle(n)
        self.emu.input.touch_release()
        self.cycle(30)

    def raw(self):
        return bytes(self.emu.memory.unsigned[MAIN:MAIN + SIZE])

    def w(self, addr):
        return struct.unpack('<I', bytes(self.emu.memory.unsigned[addr:addr + 4]))[0]

    def i(self, addr):
        return struct.unpack('<i', bytes(self.emu.memory.unsigned[addr:addr + 4]))[0]

    def shot(self, path):
        self.emu.screenshot().convert('RGB').save(path)

    def save(self, path):
        self.emu.savestate.save_file(path)
