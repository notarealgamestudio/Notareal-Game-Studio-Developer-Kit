#!/usr/bin/env python3
"""skatebot.py - drives the DS skate game (Tony Soprano Pro Skater) in headless DeSmuME and reads its debug values every frame.
Needs a ROM built with -DSK_DBG (see docs/TONY_SOPRANO_SKATER_FIXES.md "debug build") and its ELF for the dbg_v address.
Use:  from skatebot import Bot;  b = Bot(rom, elf);  b.start_game(level=0);  b.hold('UP', 120);  print(b.v())
dbg_v = sx sz sy spd air vert vy bail_t yaw spin combo_pts combo_n grind grab"""
import os, sys, struct, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
import shutil
NM = os.environ.get('NM') or shutil.which('arm-none-eabi-nm') or shutil.which('nm') or '/opt/wonderful/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm'   # host nm reads an ARM ELF too
K = {'A': Keys.KEY_A, 'B': Keys.KEY_B, 'X': Keys.KEY_X, 'Y': Keys.KEY_Y, 'L': Keys.KEY_L, 'R': Keys.KEY_R, 'START': Keys.KEY_START, 'SELECT': Keys.KEY_SELECT,
     'UP': Keys.KEY_UP, 'DOWN': Keys.KEY_DOWN, 'LEFT': Keys.KEY_LEFT, 'RIGHT': Keys.KEY_RIGHT}
NAMES = ['sx', 'sz', 'sy', 'spd', 'air', 'vert', 'vy', 'bail', 'yaw', 'spin', 'pts', 'combo', 'grind', 'grab']
class Bot:
    def __init__(self, rom, elf):
        out = subprocess.run([NM, elf], capture_output=True, text=True).stdout
        self.addr = next((int(l.split()[0], 16) for l in out.splitlines() if l.endswith(' dbg_v')), 0)   # 0 for ROMs without the skate debug block (any engine's statics still work through get/put)
        self.sym = {l.split()[2]: int(l.split()[0], 16) for l in out.splitlines() if len(l.split()) == 3 and l.split()[1] in 'bBdD'}
        self.emu = DeSmuME(); self.emu.open(rom); self.emu.volume_set(0); self.held = set(); self.f = 0; self.trace = []
    def _set(self, keys):
        want = set(K[k] for k in keys)
        for k in self.held - want: self.emu.input.keypad_rm_key(keymask(k))
        for k in want - self.held: self.emu.input.keypad_add_key(keymask(k))
        self.held = want
    def v(self):
        vals = struct.unpack('<14f', bytes(self.emu.memory.unsigned[self.addr:self.addr + 56])); return dict(zip(NAMES, vals))
    def get(self, name, kind='f'):
        a = self.sym[name]; return struct.unpack('<' + kind, bytes(self.emu.memory.unsigned[a:a + 4]))[0]
    def put(self, name, val, kind='f'):
        a = self.sym[name]; 
        for i, byte in enumerate(struct.pack('<' + kind, val)): self.emu.memory.unsigned[a + i] = byte
    def place(self, x, z, yaw, spd=0.17):
        """teleport the skater (test only): position, heading (degrees), speed, on the ground, not grinding"""
        for n, v in (('sx', x), ('sz', z), ('yaw', yaw), ('yawvis', yaw), ('spd', spd), ('sy', 0.0), ('vy', 0.0)): self.put(n, float(v))
        for n, v in (('air', 0), ('vert', 0), ('bail_t', 0)): self.put(n, v, 'i')
        self.put('grind', -1, 'i')
    def step(self, n=1, keys=()):
        for _ in range(n):
            self._set(keys); self.emu.cycle(with_joystick=False); self.f += 1; self.trace.append((self.f, self.v()))
        return self.v()
    def tap(self, key, hold=3, gap=3): self.step(hold, [key]); self.step(gap)
    def shot(self, path): self.emu.screenshot().convert('RGB').save(path)
    def start_game(self, level=0, skater=0):
        self.step(300); self.tap('START', 5, 200); self.tap('START', 5, 80)
        if level: self.put('CAMP_I', level, 'i')   # the menu's level row reads CAMP_I when the run starts
        if skater:
            self.tap('DOWN', 4, 10); self.tap('DOWN', 4, 10)
            for _ in range(skater): self.tap('RIGHT', 4, 12)
            self.tap('UP', 4, 10); self.tap('UP', 4, 10)
        self.tap('A', 5, 60); self.step(400)
        for _ in range(3): self.tap('A', 5, 40)    # the level briefing
        self.step(60)
if __name__ == '__main__':
    rom, elf = sys.argv[1], sys.argv[2]; b = Bot(rom, elf); b.start_game(); print(b.v()); b.step(200, ['UP']); print(b.v()); b.shot('/tmp/skatebot.png')
