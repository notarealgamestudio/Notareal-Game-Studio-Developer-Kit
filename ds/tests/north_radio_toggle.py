#!/usr/bin/env python3
# Toggle the street radio ON then OFF through the pause menu (START -> RADIO: MY TRACK) in headless DeSmuME
# and check the music switches between the block phonk track and the Crypt Studio default project (P).
# Addresses from arm-none-eabi-nm of ds/engine/northmemphis/build/nr_northmemphis.elf.
import os, sys, time
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
from collections import Counter

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
SHOTDIR = sys.argv[2] if len(sys.argv) > 2 else 'ds/artifacts/memphis_sigil/screens'
MB = 0x02FFF800
S = dict(on=0x020cd8a8, cur=0x020cd8ac, radio=0x020cd8a4, playing=0x021c4bdc, s_step=0x021c4bd4, s_bass_slide=0x021c4b78, P=0x021eefe0)
SONGS = 0x0206c24c
SIZEOF_SONG = 76
emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
events = []; rd = rl(MB + 24)
def drain():
    global rd
    w = rl(MB + 24)
    while rd != w:
        a = MB + 28 + (rd % 32) * 16
        events.append((rl(a), rl(a + 4), rl(a + 8), rl(a + 12))); rd += 1
def run(n, shots=None):
    for i in range(n):
        emu.cycle(with_joystick=False); drain()
        if shots and i in shots: emu.screenshot().convert('RGB').save(f'{SHOTDIR}/north_radio_{shots[i]}.png')
def key(k, n=6):
    emu.input.keypad_add_key(keymask(k)); run(n); emu.input.keypad_rm_key(keymask(k)); run(12)
def tap(x, y, n=12):
    emu.input.touch_set_pos(x, y); run(n); emu.input.touch_release(); run(12)
def state(tag):
    cur = rl(S['cur']); tr = (cur - SONGS) // SIZEOF_SONG if SONGS <= cur < SONGS + SIZEOF_SONG * 5 else -1
    print(f'{tag}: on={rl(S["on"])} track={tr} radio={rl(S["radio"])} playing={rl(S["playing"])} s_step={rl(S["s_step"])} s_bass_slide={rl(S["s_bass_slide"])}')

def toggle():
    before = rl(S['radio'])
    key(Keys.KEY_START); run(45)
    tap(128, 124); run(30)
    after = rl(S['radio'])
    key(Keys.KEY_B); run(60)
    print(f'  toggle attempt: radio {before} -> {after} (after B: {rl(S["radio"])})')
    return after != before

t0 = time.time()
run(700)
state('world up')
for _ in range(4): key(Keys.KEY_A, 3); run(25)      # dismiss the opening story cards
run(60)
state('story closed')
ok = False
for i in range(4):
    if toggle(): ok = True; break
    run(60)
state('after ON toggle')
n0 = len(events); run(700)
ev = events[n0:]
print('RADIO ON window: events', len(ev), 'samples per channel', dict(sorted(Counter((w0 >> 8) & 15 for w0, *_ in ev if (w0 & 0xff) == 1).items())))
print('  ch 7 slide timer commands:', len([1 for w0, *_ in ev if (w0 & 0xff) == 6 and ((w0 >> 8) & 15) == 7]))
state('radio on')
ok2 = False
for i in range(4):
    if toggle(): ok2 = True; break
    run(60)
state('after OFF toggle')
n1 = len(events); run(700)
ev2 = events[n1:]
print('BLOCK window: events', len(ev2), 'samples per channel', dict(sorted(Counter((w0 >> 8) & 15 for w0, *_ in ev2 if (w0 & 0xff) == 1).items())))
print('  ch 7 slide timer commands:', len([1 for w0, *_ in ev2 if (w0 & 0xff) == 6 and ((w0 >> 8) & 15) == 7]))
print('  ch 10 echo samples (phonk only):', len([1 for w0, *_ in ev2 if (w0 & 0xff) == 1 and ((w0 >> 8) & 15) == 10]))
state('end')
print('toggle ok:', ok, ok2, 'elapsed %.1f s' % (time.time() - t0))
