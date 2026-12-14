#!/usr/bin/env python3
"""Kit DS test harness (DeSmuME, headless). Usage:
dsrun.py rom.nds outprefix frames --shots 100,200 --keys "300-305:START,400-900:RIGHT+B" --taps "f,x,y" """
import os, sys, argparse
# Headless: DeSmuME still initialises SDL video, and CI (and any server) has no video device.
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
from PIL import Image
ap = argparse.ArgumentParser(); ap.add_argument('rom'); ap.add_argument('out'); ap.add_argument('frames', type=int)
ap.add_argument('--shots', default=''); ap.add_argument('--keys', default=''); ap.add_argument('--taps', default='')
ap.add_argument('--save', type=int, default=None, help='force a DeSmuME save type (2 = EEPROM 64kbit)')
ap.add_argument('--savin', default='', help='.dsv to import before the run (proves a saved edit is loaded)')
ap.add_argument('--savout', default='', help='.dsv to export after the run')
a = ap.parse_args()
NAMES = {'A': Keys.KEY_A, 'B': Keys.KEY_B, 'X': Keys.KEY_X, 'Y': Keys.KEY_Y, 'L': Keys.KEY_L, 'R': Keys.KEY_R, 'START': Keys.KEY_START,
         'SELECT': Keys.KEY_SELECT, 'UP': Keys.KEY_UP, 'DOWN': Keys.KEY_DOWN, 'LEFT': Keys.KEY_LEFT, 'RIGHT': Keys.KEY_RIGHT}
script = []
for tok in filter(None, a.keys.split(',')):
    rng, btns = tok.split(':'); f0, f1 = map(int, rng.split('-')); script.append((f0, f1, [NAMES[b] for b in btns.split('+')]))
taps = {}   # f,x,y[,len]: pen held for len frames (default 1)
for t in filter(None, a.taps.split(';')):
    v = list(map(int, t.split(','))); n = v[3] if len(v) > 3 else 1
    for k in range(n): taps[v[0] + k] = (v[1], v[2])
shots = set(int(s) for s in filter(None, a.shots.split(',')))
import time as _t; _t0 = _t.time()
emu = DeSmuME(); emu.open(a.rom); emu.volume_set(0)
if a.save is not None:
    emu.set_savetype(a.save)
if a.savin:
    emu.backup.import_file(a.savin)
held = set()
for f in range(a.frames):
    want = set()
    for f0, f1, ks in script:
        if f0 <= f <= f1: want.update(ks)
    for k in held - want: emu.input.keypad_rm_key(keymask(k))
    for k in want - held: emu.input.keypad_add_key(keymask(k))
    held = want
    if f in taps: emu.input.touch_set_pos(*taps[f])
    elif f - 1 in taps: emu.input.touch_release()
    emu.cycle(with_joystick=False)
    if f in shots: emu.screenshot().convert('RGB').save(f'{a.out}_{f:05d}.png')
emu.screenshot().convert('RGB').save(f'{a.out}_last.png')
if a.savout:
    emu.backup.export_file(a.savout)
    print(f'backup exported to {a.savout}')
print(f'speed: {a.frames} frames in {_t.time() - _t0:.1f} s on this computer ({a.frames / max(_t.time() - _t0, 1e-6):.0f} frames/s). Host speed, not console FPS.')
