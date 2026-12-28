#!/usr/bin/env python3
# Probe the North Memphis phonk soundtrack in headless DeSmuME: read the ARM9<->ARM7 mailbox command ring and
# the phonk/studio globals (addresses from arm-none-eabi-nm of ds/engine/northmemphis/build/nr_northmemphis.elf;
# the ROM must be built from the same tree or the addresses move).
import os, sys, time
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from collections import Counter

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
FRAMES = int(sys.argv[2]) if len(sys.argv) > 2 else 900
SHOTS = [int(x) for x in (sys.argv[3].split(',') if len(sys.argv) > 3 and sys.argv[3] else [])]
SHOTDIR = sys.argv[4] if len(sys.argv) > 4 else 'ds/artifacts/memphis_sigil/screens'

MB = 0x02FFF800
SYM = dict(on=0x020cd0c8, cur=0x020cd0cc, step=0x020cd0c0, want=0x0206eb50, radio=0x020cd0c4,
           slide_n=0x020cd0ac, pad_t=0x020cd0a8, roll_left=0x020cd0a4, acc=0x020cd0bc,
           pbooted=0x020e11a0,
           playing=0x021c35dc, s_step=0x021c35d4, s_bass_slide=0x021c3578, mel_cb=0x021c359c,
           P=0x021ed9e0)
SONGS = 0x0206bc84
SIZEOF_SONG = 44

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rb(a): return mem.read_byte(a)
def cstr(a, n=16): return bytes(rb(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')

def track_of(cur):
    return (cur - SONGS) // SIZEOF_SONG if SONGS <= cur < SONGS + SIZEOF_SONG * 5 else -1

rd = rl(MB + 24)
events = []
def drain():
    global rd
    w = rl(MB + 24)
    while rd != w:
        a = MB + 28 + (rd % 32) * 16
        events.append((rl(a), rl(a + 4), rl(a + 8), rl(a + 12)))
        rd += 1

t0 = time.time()
blocks = []          # (frame, track, block, step)
last = None
for f in range(FRAMES):
    emu.cycle(with_joystick=False)
    drain()
    if f >= 40 and (f & 7) == 0:
        st = rl(SYM['step']); cur = rl(SYM['cur'])
        key = (track_of(cur), (st >> 5) & 7)
        if key != last:
            blocks.append((f, key[0], key[1], st))
            last = key
    if f in (60, 120, 180, 240, 300, 600):
        print(f'frame {f}: on={rl(SYM["on"])} cur={rl(SYM["cur"]):#x} track={track_of(rl(SYM["cur"]))} want={rl(SYM["want"])} radio={rl(SYM["radio"])} step={rl(SYM["step"])} pbooted={rl(SYM["pbooted"])} playing={rl(SYM["playing"])} mel_cb={rl(SYM["mel_cb"])}')
    if f in SHOTS:
        emu.screenshot().convert('RGB').save(f'{SHOTDIR}/north_phonk_{f:04d}.png')
print('elapsed %.1f s for %d frames' % (time.time() - t0, FRAMES))
print('studio P at end: bytes', bytes(rb(SYM['P'] + i) for i in range(48)).hex())
# studio project fields: name[16] then bpm/swing... print the raw name and scan for the expected numbers
P = SYM['P']
print('P name:', repr(cstr(P, 16)))
print('P first ints:', [rl(P + 4 * i) for i in range(12)])

def hz_of(w3):
    # snd_t() posts the 16-bit two's complement of the timer (the ARM7 writes -d into REG_SOUNDxTMR)
    t = 0x10000 - (w3 & 0xffff)
    return 16756991.0 / t if t else 0.0

ops = Counter(); chs = Counter()
for w0, w1, w2, w3 in events:
    op = w0 & 0xff; ch = (w0 >> 8) & 15
    ops[op] += 1
    if op == 1: chs[ch] += 1
print('ops (1 sample, 4 kill, 5 vol, 6 timer, 7 master):', dict(sorted(ops.items())))
print('sample counts per channel:', dict(sorted(chs.items())))
for ch, label in [(0, 'kick'), (1, 'snare'), (2, 'clap'), (3, 'chat'), (4, 'ohat'), (5, 'cow stab'), (6, 'rim'), (7, '808 bass'), (8, 'pad'), (9, 'cowbell hook'), (10, 'cowbell echo'), (15, 'hiss')]:
    s = [(w0, w1, w2, w3) for w0, w1, w2, w3 in events if (w0 & 0xff) == 1 and ((w0 >> 8) & 15) == ch]
    if not s: continue
    hzs = sorted(set(round(hz_of(w3)) for *_, w3 in s))
    loops = sum(1 for *_, w3 in s if (w3 >> 18) & 1)
    vols = sorted(set((w0 >> 16) & 127 for w0, *_ in s))
    pans = sorted(set((w0 >> 24) & 127 for w0, *_ in s))
    addrs = sorted(set(w1 for _, w1, _, _ in s))
    print(f'ch {ch:2d} {label:13s}: n={len(s):4d} loops={loops} vol={vols} pan={pans} hz={hzs[:14]}{"..." if len(hzs) > 14 else ""} addrs={[hex(a) for a in addrs[:3]]}')
timers = [(i, hz_of(w3)) for i, (w0, w1, w2, w3) in enumerate(events) if (w0 & 0xff) == 6 and ((w0 >> 8) & 15) == 7]
runs = []; cur = []; last_idx = -10
for i, hz in timers:
    if i - last_idx > 8 and cur:
        runs.append(cur); cur = []
    cur.append(hz); last_idx = i
if cur: runs.append(cur)
long_runs = [r for r in runs if len(r) >= 3]
mono = sum(1 for r in long_runs if all(b >= a for a, b in zip(r, r[1:])) or all(b <= a for a, b in zip(r, r[1:])))
print(f'ch 7 MB_TIMER (slide) commands: {len(timers)}, runs >=3: {len(long_runs)}/{len(runs)}, monotonic: {mono}')
if runs: print('first runs:', [[round(h) for h in r] for r in runs[:5]])
kills = Counter((w0 >> 8) & 15 for w0, *_ in events if (w0 & 0xff) == 4)
print('kills per channel:', dict(sorted(kills.items())))
print('block changes seen (frame, track, block, step):', blocks[:40])
