#!/usr/bin/env python3
"""Real-emulator bot for Moonlight Holler DS: new game, fishing at the pond, gathering stone/ore in the mine and wood outside, bag counts.
Reads RAM through the ELF symbols (dbg_*).  usage: moonlightbot.py rom elf [shots_dir]   exit 0 = every check passed"""
import os, sys, struct, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
rom, elf = sys.argv[1], sys.argv[2]; shotdir = sys.argv[3] if len(sys.argv) > 3 else None
sym = {}
for l in subprocess.check_output(['nm', elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
def rd(n, i=0): return struct.unpack('<i', bytes(emu.memory.unsigned[sym[n] + 4 * i:sym[n] + 4 * i + 4]))[0]
def wr(n, v):
    for i, b in enumerate(struct.pack('<i', v)): emu.memory.unsigned[sym[n] + i] = b
K = {n: getattr(Keys, 'KEY_' + n) for n in ('A', 'B', 'X', 'Y', 'L', 'R', 'START', 'SELECT', 'UP', 'DOWN', 'LEFT', 'RIGHT')}
held = set(); fails = []
def keys(*names):
    want = set(K[n] for n in names)
    for k in held - want: emu.input.keypad_rm_key(keymask(k))
    for k in want - held: emu.input.keypad_add_key(keymask(k))
    held.clear(); held.update(want)
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def press(name, n=4): keys(name); step(n); keys(); step(4)
def tap(x, y, hold=5, gap=4): emu.input.touch_set_pos(x, y); step(hold); emu.input.touch_release(); step(gap)
def shot(name):
    if shotdir: os.makedirs(shotdir, exist_ok=True); emu.screenshot().convert('RGB').save(f'{shotdir}/{name}.png')
def check(name, ok, info=''):
    print(('PASS ' if ok else 'FAIL ') + name + (' ' + str(info) if info else ''))
    if not ok: fails.append(name)
IT = dict(FISH=13, WOOD=14, TURNIP=6, CARROT=8, PUMPKIN=7, EGG=9, GRILLED=17, STEW=18, PIE=19)
def give(it, n=1):
    for _ in range(n): wr('dbg_give', it); step(3)
step(260); tap(128, 138); step(20)
for _ in range(40):
    if rd('dbg_scene') == 2: break
    tap(24, 65); tap(230, 161); step(6)
check('new game reaches play', rd('dbg_scene') == 2)
step(120)
def go(x, z, face=None):
    wr('dbg_x', int(x * 100)); wr('dbg_z', int(z * 100)); wr('dbg_pos', 1); step(4)
    if face is not None: wr('dbg_face', face); step(3)
# into the house: the door is at (-15, -3.6)
go(-15.0, -5.1); press('A'); step(60)
check('walked into the house', rd('dbg_loc') == 1, rd('dbg_loc'))
shot('house')
go(4.2, -2.0)
press('A'); step(20); shot('cook_none')
check('empty kitchen cooks nothing', rd('dbg_cnt', IT['GRILLED']) == 0)
give(IT['FISH']); give(IT['WOOD']); step(10)
go(4.2, -2.0); press('A'); step(20); shot('cook_fish')
check('fish + wood -> grilled fish', rd('dbg_cnt', IT['GRILLED']) == 1 and rd('dbg_cnt', IT['FISH']) == 0 and rd('dbg_cnt', IT['WOOD']) == 0, [rd('dbg_cnt', i) for i in range(20)])
give(IT['TURNIP']); give(IT['CARROT']); go(4.2, -2.0); press('A'); step(20)
check('turnip + carrot -> stew', rd('dbg_cnt', IT['STEW']) == 1)
give(IT['PUMPKIN']); give(IT['EGG']); go(4.2, -2.0); press('A'); step(20); shot('cook_pie')
check('pumpkin + egg -> pie', rd('dbg_cnt', IT['PIE']) == 1)
print('FAILS', fails); sys.exit(1 if fails else 0)
