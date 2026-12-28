#!/usr/bin/env python3
# Probe the street radio (START -> RADIO: MY TRACK ON/OFF) in headless DeSmuME: the radio plays the Crypt Studio
# default project (MEMPHIS PHONK, 150 BPM) through the studio sequencer, then toggles back to the block track.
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
S = dict(on=0x020cd8a8, cur=0x020cd8ac, want=0x0206f334, radio=0x020cd8a4, pbooted=0x020e2380,
         playing=0x021c4bdc, s_step=0x021c4bd4, s_acc=0x021c4bd0, s_bass_slide=0x021c4b78, mel_cb=0x021c4b9c, P=0x021eefe0,
         bass_decay=0x0206f384)
SONGS = 0x0206c24c
SIZEOF_SONG = 76

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def hz_of(w3):
    t = 0x10000 - (w3 & 0xffff)
    return 16756991.0 / t if t else 0.0

events = []
rd = rl(MB + 24)
def drain():
    global rd
    w = rl(MB + 24)
    while rd != w:
        a = MB + 28 + (rd % 32) * 16
        events.append((rl(a), rl(a + 4), rl(a + 8), rl(a + 12)))
        rd += 1
def run(n, shots=None):
    for i in range(n):
        emu.cycle(with_joystick=False)
        drain()
        if shots and i in shots:
            emu.screenshot().convert('RGB').save(f'{SHOTDIR}/north_radio_{shots[i]}.png')
def key(k, n=6):
    emu.input.keypad_add_key(keymask(k)); run(n); emu.input.keypad_rm_key(keymask(k)); run(12)
def tap(x, y, n=12):
    emu.input.touch_set_pos(x, y); run(n); emu.input.touch_release(); run(12)
def state(tag):
    print(f'{tag}: on={rl(S["on"])} cur={rl(S["cur"]):#x} radio={rl(S["radio"])} want={rl(S["want"])} playing={rl(S["playing"])} s_step={rl(S["s_step"])} s_bass_slide={rl(S["s_bass_slide"])} mel_cb={rl(S["mel_cb"])}')

t0 = time.time()
run(650)
state('world up'); print('  s_acc', rl(S['s_acc']), 's_step', rl(S['s_step']))
print('P name:', bytes(mem.read_byte(S['P'] + i) for i in range(16)).split(b'\0')[0].decode())
# dismiss the three opening story cards (A: NEXT, A: NEXT, A: CLOSE)
for _ in range(3):
    key(Keys.KEY_A, 2); run(20)
state('story closed')
key(Keys.KEY_START); run(30, {25: 'menu'})
state('menu open')
tap(128, 124); run(20, {15: 'menu_on'})
state('after radio on tap')
key(Keys.KEY_B); run(30)
state('back in world')

# collect 1300 frames of the radio track (the studio sequencer playing P)
n0 = len(events)
run(1300)
ev = events[n0:]
def pick(ev, op, ch):
    return [(w0, w1, w2, w3) for w0, w1, w2, w3 in ev if (w0 & 0xff) == op and ((w0 >> 8) & 15) == ch]
print('RADIO ON window: events', len(ev))
for ch, lab in [(0, 'kick'), (1, 'snare'), (2, 'clap'), (3, 'chat'), (4, 'ohat'), (6, 'rim'), (7, '808 bass'), (8, 'keys'), (9, 'cowbell melody'), (10, 'voc'), (11, 'echo'), (12, 'dirt'), (15, 'hiss')]:
    smp = pick(ev, 1, ch)
    if not smp: continue
    print(f'  ch {ch:2d} {lab:14s}: n={len(smp):4d} loops={sum(1 for *_, w3 in smp if (w3 >> 18) & 1)} vols={sorted(set((w0 >> 16) & 127 for w0, *_ in smp))} hz={sorted(set(round(hz_of(w3)) for *_, w3 in smp))[:12]}')
t7 = [w3 for w0, w1, w2, w3 in pick(ev, 6, 7)]
print('  studio ch 7 slide timer commands:', len(t7), 'first hz:', [round(hz_of(w)) for w in t7[:10]])
print('  studio bass sample hz:', sorted(set(round(hz_of(w3)) for *_, w3 in pick(ev, 1, 7))))
print('  kills per channel:', dict(sorted(Counter((w0 >> 8) & 15 for w0, *_ in ev if (w0 & 0xff) == 4).items())))
state('radio running')

# switch the radio off again: block music returns
key(Keys.KEY_START); run(30, {25: 'menu_b'})
tap(128, 124); run(20, {15: 'menu_off'})
key(Keys.KEY_B); run(30)
state('radio off')
n1 = len(events)
run(800)
ev2 = events[n1:]
print('RADIO OFF window: events', len(ev2), 'samples per channel', dict(sorted(Counter((w0 >> 8) & 15 for w0, *_ in ev2 if (w0 & 0xff) == 1).items())))
print('  ch 7 slide timer commands:', len([1 for w0, *_ in ev2 if (w0 & 0xff) == 6 and ((w0 >> 8) & 15) == 7]))
state('end')
print('elapsed %.1f s' % (time.time() - t0))
