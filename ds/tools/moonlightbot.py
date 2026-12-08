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
IT = dict(ROD=12, FISH=13, WOOD=14, STONE=15, ORE=16, FLOWER=11)
def warp(a): wr('dbg_warp', a); step(90)
step(260); shot('title')
tap(128, 138); step(20)
for _ in range(40):                       # name / farm / pig screens: accept defaults
    if rd('dbg_scene') == 2: break
    tap(24, 65); tap(230, 161); step(6)
check('new game reaches play', rd('dbg_scene') == 2, rd('dbg_scene'))
step(120)
print('bag counts', [rd('dbg_cnt', i) for i in range(17)])
check('rod starts in the bag', rd('dbg_cnt', IT['ROD']) == 1)
def slot_of(it):
    # bag slots are in order of the start items; select by trying slots with the tool shown: use dbg_sel sweep and detect via cast
    return None
# fishing: stand 2 units from the pond centre facing it, cycle bag slots until a cast gives a result
import math
PX, PZ = 2000, 1000
def cast_here():
    before = sum(rd('dbg_cnt', i) for i in (IT['FISH'], IT['WOOD']))
    for slot in range(24):
        wr('dbg_sel', slot); step(3)
    return before
fish0 = 0
got = 0; tries = 0
for slot in range(12):
    wr('dbg_x', PX - 650); wr('dbg_z', PZ); wr('dbg_pos', 1); step(3); wr('dbg_face', 157); step(3); wr('dbg_sel', slot); step(3)
    n0 = rd('dbg_cnt', IT['FISH']) + rd('dbg_cnt', IT['WOOD'])
    for _ in range(40):
        press('A', 3); step(10); tries += 1
    if rd('dbg_cnt', IT['FISH']) + rd('dbg_cnt', IT['WOOD']) > n0: got = slot; break
check('casting at the pond catches fish or wood', rd('dbg_cnt', IT['FISH']) + rd('dbg_cnt', IT['WOOD']) > 0, (got, tries, rd('dbg_cnt', IT['FISH']), rd('dbg_cnt', IT['WOOD'])))
shot('fishing')
# gathering: sweep each area on a grid pressing A; wood/stone/ore must turn up in the bag
AREAS = {'MINE': (17, 20, 14), 'MOUNTAIN': (19, 0, 0), 'MEADOW': (4, 0, 0)}
def sweep(idx, w, h):
    wr('dbg_warp', idx); step(90)
    for cz in range(1, h - 1, 2):
        for cx in range(1, w - 1, 2):
            wr('dbg_x', int((cx + 0.5 - w / 2) * 150)); wr('dbg_z', int((cz + 0.5 - h / 2) * 150)); wr('dbg_pos', 1); step(2); press('A', 3)
import re
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../engine/moonlight3d/source/snes_areas.c')).read()
def dims(name):
    m = re.search(r'\{"%s", (\d+), (\d+),' % name, src); return int(m.group(1)), int(m.group(2))
for name, key in (('MINE', ('STONE', 'ORE')), ('MEADOW', ('WOOD',))):
    w, h = dims(name); sweep(AREAS[name][0], w, h)
    check('gathering in %s' % name, all(rd('dbg_cnt', IT[k]) > 0 for k in key), {k: rd('dbg_cnt', IT[k]) for k in ('STONE', 'ORE', 'WOOD')})
    shot('gather_' + name.lower())
sys.exit(1 if fails else 0)
