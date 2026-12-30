#!/usr/bin/env python3
# Street-life screenshots and checks for the North Memphis ROM: boot through the title and film (skip),
# dismiss the prologue cards, count the people in SMOKEY CITY (N array, nn), then walk north past the
# corner where CUTTY dances and DEE-DEE rolls dice at the crate, taking shots for review.
# Usage: north_life_probe.py [rom] [shotdir]
import os, sys, time
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
SHOTDIR = sys.argv[2] if len(sys.argv) > 2 else 'ds/artifacts/memphis_sigil/screens'
SYM = dict(on=0x0219f330, pcur=0x0219f334, wcur=0x021fbcb8, dd=0x021fbcb4,
           st_px=0x02187170, st_pz=0x0218716c, ms_scene=0x02187184, nn=0x021fbcbc, N=0x021fbcc0)
SONGS = 0x02073594
GF = 0x02186a40

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rs(a):
    v = rl(a)
    return v - (1 << 32) if v & 0x80000000 else v
def rf(a):
    import struct
    return struct.unpack('<f', struct.pack('<I', rl(a)))[0]
def cstr(a, n=24):
    return bytes(mem.read_byte(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')
def track():
    c = rl(SYM['pcur'])
    return (c - SONGS) // 76 if SONGS <= c < SONGS + 76 * 5 else -1
f = 0
def run(n=1):
    global f
    for _ in range(n):
        emu.cycle(with_joystick=False); f += 1
def tap(k, hold=3, gap=20):
    emu.input.keypad_add_key(keymask(k)); run(hold)
    emu.input.keypad_rm_key(keymask(k)); run(gap)
def hold(keys, n):
    for k in keys: emu.input.keypad_add_key(keymask(k))
    run(n)
    for k in keys: emu.input.keypad_rm_key(keymask(k))
def shot(name):
    emu.screenshot().convert('RGB').save(f'{SHOTDIR}/{name}.png')
    print('  shot', name, 'at emu frame', f, flush=True)

# boot to the title, START, skip the film, dismiss the story cards
for _ in range(1000):
    if rl(SYM['on']) == 1 and track() == 0: break
    run(1)
run(20); tap(Keys.KEY_START, 3, 20)
for _ in range(150):
    if track() == 1 and rl(SYM['wcur']) == 0: break
    run(1)
tap(Keys.KEY_A, 3, 20)
for _ in range(1500):
    if rl(SYM['ms_scene']) != 0: break
    run(1)
run(20)
for _ in range(6):
    if rl(SYM['ms_scene']) == 0: break
    tap(Keys.KEY_A, 3, 24)
run(40)
nn = rl(SYM['nn'])
print('district:', rl(SYM['wcur']), cstr(rl(rl(SYM['dd']))), 'people:', nn,
      'pos:', round(rf(SYM['st_px']), 2), round(rf(SYM['st_pz']), 2), flush=True)
# list the people by their dialogue name (NpcDef pointer is the last field of Npc; print name via a known layout is
# fragile, so just print the count and positions read from N: lk, x, z, yaw, hx, hz, walk, speed, timer, d)
if nn >= 9: print('PASS: SMOKEY CITY has', nn, 'people (5 original + CUTTY, DEE-DEE, TRICE, PORK CHOP = 9)', flush=True)
else: print('WARN: expected 10 people in SMOKEY CITY, got', nn, flush=True)
shot('north_life_start')
# walk north toward the corner/dice area
hold([Keys.KEY_UP, Keys.KEY_B], 55); run(6); shot('north_life_walk1')
hold([Keys.KEY_UP, Keys.KEY_B], 55); run(6); shot('north_life_walk2')
hold([Keys.KEY_UP, Keys.KEY_B], 45); run(6); shot('north_life_walk3')
print('pos after walk:', round(rf(SYM['st_px']), 2), round(rf(SYM['st_pz']), 2), 'elapsed %.1f s' % (time.time() - (f * 0)), flush=True)
print('RESULT: LIFE SHOTS DONE', flush=True)
os._exit(0)
