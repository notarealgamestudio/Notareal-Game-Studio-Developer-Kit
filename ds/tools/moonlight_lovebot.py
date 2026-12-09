#!/usr/bin/env python3
"""Real-emulator bot for Moonlight Holler DS: hearts, gifts and marriage (WP-7.23).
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
IT = dict(FLOWER=11, ORE=16, EGG=9, PIE=19)
def give(it, n=1):
    for _ in range(n): wr('dbg_give', it); step(3)
def talk(v, item=None):
    wr('dbg_vil', v); step(70)
    if item is not None: wr('dbg_selitem', item); step(3)
    press('A'); step(10)
step(260); tap(128, 138); step(20)
for _ in range(40):
    if rd('dbg_scene') == 2: break
    tap(24, 65); tap(230, 161); step(6)
check('new game reaches play', rd('dbg_scene') == 2)
step(120)
wr('dbg_love', 98); step(4)
check('affection set: 3 hearts for everyone', rd('dbg_hearts', 0) == 3 and rd('dbg_spouse') == 0, rd('dbg_hearts', 0))
talk(0); shot('love_talk')
check('talking raises affection a heart (98 -> 102)', rd('dbg_hearts', 0) == 3 + 1, rd('dbg_hearts', 0))
wr('dbg_love', 150); step(4)
give(IT['PIE']); talk(0, IT['PIE']); shot('love_gift')
check('a pie as a gift: 150 + 24 = 6 hearts, pie used', rd('dbg_hearts', 0) == 6 and rd('dbg_cnt', IT['PIE']) == 0, [rd('dbg_hearts', 0), rd('dbg_cnt', IT['PIE'])])
give(IT['EGG']); talk(0, IT['EGG']); shot('love_second')
check('only one gift a day (egg kept)', rd('dbg_cnt', IT['EGG']) == 1 and rd('dbg_spouse') == 0)
wr('dbg_love', 210); step(4)
talk(1)
give(IT['FLOWER']); give(IT['ORE']); talk(1, IT['FLOWER']); shot('love_propose')
check('proposal accepted at 8 hearts: married to villager 2', rd('dbg_spouse') == 2 and rd('dbg_cnt', IT['FLOWER']) == 0 and rd('dbg_cnt', IT['ORE']) == 0, [rd('dbg_spouse'), rd('dbg_cnt', IT['FLOWER']), rd('dbg_cnt', IT['ORE'])])
print('FAILS', fails); sys.exit(1 if fails else 0)
