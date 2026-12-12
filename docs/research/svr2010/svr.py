"""svr.py - poke at WWE SmackDown vs. Raw 2010 (DS, CXUE) in headless DeSmuME.

The ROM and any savestate stay outside the repository (copyrighted game data). Set SVR_ROM / SVR_STATE or keep the
defaults: the ROM is at /tmp/wr/b.bin, the savestate the harness writes is /tmp/wr/match1.dst.

Trap from the Proving Ground work that still applies here: the ARM9 image in the ROM starts at RAM 0x02000000, so for a
decrypted dump taken out of the emulator, file offset = RAM address - 0x02000000. The first 0x4000 bytes of the ROM's
ARM9 area are the encrypted secure area, so read code from the emulator's RAM, not from /tmp/wr/arm9.bin.
"""
import os
import struct

os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROM = os.environ.get('SVR_ROM', '/tmp/wr/b.bin')
STATE = os.environ.get('SVR_STATE', '/tmp/wr/match1.dst')
MAIN = 0x02000000
SIZE = 0x400000


class SVR:
    def __init__(self, state=STATE, rom=ROM, boot_frames=0):
        self.emu = DeSmuME()
        self.emu.open(rom)
        self.emu.volume_set(0)
        if state and os.path.exists(state):
            self.emu.savestate.load_file(state)
            self.cycle(3)
        elif boot_frames:
            self.cycle(boot_frames)

    def cycle(self, n, key=None):
        m = keymask(Keys.__dict__['KEY_' + key]) if key else None
        if m:
            self.emu.input.keypad_add_key(m)
        for _ in range(n):
            self.emu.cycle(with_joystick=False)
        if m:
            self.emu.input.keypad_rm_key(m)

    def tap(self, key, n=8, gap=40):
        self.cycle(n, key)
        self.cycle(gap)

    def touch(self, x, y, n=16, gap=40):
        self.emu.input.touch_set_pos(x, y)
        self.cycle(n)
        self.emu.input.touch_release()
        self.cycle(gap)

    def raw(self, lo=MAIN, hi=MAIN + SIZE):
        return bytes(self.emu.memory.unsigned[lo:hi])

    def w(self, addr):
        return struct.unpack('<I', bytes(self.emu.memory.unsigned[addr:addr + 4]))[0]

    def i(self, addr):
        return struct.unpack('<i', bytes(self.emu.memory.unsigned[addr:addr + 4]))[0]

    def f(self, addr):
        return struct.unpack('<f', bytes(self.emu.memory.unsigned[addr:addr + 4]))[0]

    def shot(self, path):
        self.emu.screenshot().convert('RGB').save(path)

    def save(self, path):
        self.emu.savestate.save_file(path)
