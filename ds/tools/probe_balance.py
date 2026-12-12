#!/usr/bin/env python3
"""Probe: the three balance meters (rail, lip, manual) and the eight stats.
Checks that a lip trick moves lbal and leaves gbal alone, that a grind moves gbal, and that the career
record now carries eight stat bytes."""
import os, sys
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from skatebot import Bot

rom = sys.argv[1] if len(sys.argv) > 1 else 'ds/engine/skate3d/nr_skate3d.nds'
elf = sys.argv[2] if len(sys.argv) > 2 else 'ds/engine/skate3d/build/nr_skate3d.elf'
b = Bot(rom, elf)
b.start_game(1)

def meters():
    return (b.get('grind', 'i'), b.get('gtype', 'i'), round(b.get('gbal'), 3), round(b.get('lbal'), 3), round(b.get('mbal'), 3))

print('SV record: magic %08x' % b.get('SV', 'I'))
sv = b.sym['SV']
raw = bytes(b.emu.memory.unsigned[sv:sv + 41])
print('SV bytes %d, stats st[0..7] = %s' % (len(raw), list(raw[29:37])))
print('statics present:', [n for n in ('gbal', 'lbal', 'mbal', 'gvel', 'lvel') if n in b.sym])

# 1) a manual: UP then DOWN, then hold DOWN to correct
b.place(0.0, 0.0, 90.0, 0.12); b.step(3)
b.tap('UP', 4, 3); b.tap('DOWN', 4, 3)
last = None
for i in range(40):
    b.step(1)
    m = meters()
    if m != last: print('manual %2d grind %d gtype %d gbal %.3f lbal %.3f mbal %.3f' % (i, m[0], m[1], m[2], m[3], m[4]))
    last = m

# 2) a lip trick: ride at the ramp holding X, the coping catch takes a direction for the stall
b.place(0.0, 11.0, 0.0, 0.22); b.step(3)
last = None; seen_lip = False; seen_rail = False
for i in range(220):
    keys = ['B'] if i > 40 and i < 50 else ['UP', 'X'] if i < 40 else []
    b.step(1, keys)
    g, gt, gb, lb, mb = meters()
    lip = gt in (10, 11, 12, 13, 16, 17)
    if lip and abs(lb) > 0.001: seen_lip = True
    if g >= 0 and not lip and abs(gb) > 0.001: seen_rail = True
    m = (g, gt, round(gb, 2), round(lb, 2), round(mb, 2))
    if m != last: print('grind %3d grind %d gtype %d gbal %.3f lbal %.3f mbal %.3f %s' % (i, m[0], m[1], m[2], m[3], m[4], 'LIP' if lip else ''))
    last = m
print('LIP meter moved:', seen_lip, ' RAIL meter moved:', seen_rail)
