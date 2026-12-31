#!/usr/bin/env python3
# Probe the North Memphis 3D world phonk soundtrack in headless DeSmuME: read the ARM9<->ARM7 mailbox command
# ring and the phonk/studio globals (addresses from arm-none-eabi-nm of ds/engine/northmemphis/build/nr_northmemphis.elf;
# the ROM must be built from the same tree or the addresses move). Duplicate local names (step, acc, roll_left, cur)
# exist in both phonk.c and studio.c, so they are picked by their distance to the unique phonk anchors on / radio.
# The opening story cards are dismissed with A so the 3D loop runs at full rate and the 16-block (32-bar) song
# can be followed through blocks 0..15 and its wrap.
# Usage: north_phonk_probe.py [rom] [frames] [shot frames] [shot dir]
import os, sys, time, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
from collections import Counter

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
FRAMES = int(sys.argv[2]) if len(sys.argv) > 2 else 3700
SHOTS = [int(x) for x in (sys.argv[3].split(',') if len(sys.argv) > 3 and sys.argv[3] else [])]
SHOTDIR = sys.argv[4] if len(sys.argv) > 4 else 'ds/artifacts/memphis_sigil/screens'

MB = 0x02FFF800
ELF = 'ds/engine/northmemphis/build/nr_northmemphis.elf'
NM = '/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm'
if not os.path.exists(ELF):
    ELF = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'engine', 'northmemphis', 'build', 'nr_northmemphis.elf')
syms = {}
for line in subprocess.run([NM, ELF], capture_output=True, text=True).stdout.splitlines():
    p = line.split()
    if len(p) == 3 and p[1] in 'bBdDrR': syms.setdefault(p[2], []).append(int(p[0], 16))
def sym(name): return syms[name][0]
def near(name, anchor): return min(syms[name], key=lambda a: abs(a - anchor))
on_a = sym('on'); playing_a = sym('playing')
SYM = dict(on=on_a, cur=near('cur', on_a), step=near('step', on_a), want=sym('want'), radio=sym('radio'),
           slide_n=sym('slide_n'), khold_left=sym('khold_left'), roll_left=near('roll_left', on_a), acc=near('acc', on_a),
           pbooted=sym('pbooted'), playing=playing_a, s_step=near('step', playing_a), s_bass_slide=sym('bass_slide_n'),
           mel_cb=sym('mel_cb'), P=sym('P'))
SONGS = sym('PH_SONGS')
SIZEOF_SONG = 76

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rb(a): return mem.read_byte(a)
def cstr(a, n=16): return bytes(rb(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')

def track_of(cur):
    return (cur - SONGS) // SIZEOF_SONG if SONGS <= cur < SONGS + SIZEOF_SONG * 5 else -1

seen_w = rl(MB + 20)
events = []
def drain():
    # ring capture: slots stay in the mailbox after the ARM7 consumes them, so every command written since
    # the last call is in [seen_w, wr) even though rd has already advanced (<= 32 commands per frame)
    global seen_w
    w = rl(MB + 20); n = (w - seen_w) & 0xffffffff
    if n > 32: seen_w = (w - 32) & 0xffffffff; n = 32
    for k in range(n):
        a = MB + 28 + ((seen_w + k) % 32) * 16
        events.append((rl(a), rl(a + 4), rl(a + 8), rl(a + 12)))
    seen_w = w

blocks = []          # (frame, track, block, step)
last = None
f = 0
def step():
    global f, last
    emu.cycle(with_joystick=False); drain()
    if f >= 40 and (f & 7) == 0:
        st = rl(SYM['step']); cur = rl(SYM['cur'])
        key = (track_of(cur), (st >> 5) & 15)
        if key != last:
            blocks.append((f, key[0], key[1], st))
            last = key
    if f in (60, 120, 180, 240, 300, 600):
        print(f'frame {f}: on={rl(SYM["on"])} cur={rl(SYM["cur"]):#x} track={track_of(rl(SYM["cur"]))} want={rl(SYM["want"])} radio={rl(SYM["radio"])} step={rl(SYM["step"])} pbooted={rl(SYM["pbooted"])} playing={rl(SYM["playing"])} mel_cb={rl(SYM["mel_cb"])}')
    if f in SHOTS:
        emu.screenshot().convert('RGB').save(f'{SHOTDIR}/north_phonk_{f:04d}.png')
    f += 1

def key(k, n=4, gap=18):
    emu.input.keypad_add_key(keymask(k))
    for _ in range(n): step()
    emu.input.keypad_rm_key(keymask(k))
    for _ in range(gap): step()

t0 = time.time()
while f < min(420, FRAMES): step()
# dismiss the opening story cards so the 3D loop runs at full rate (see north_radio_toggle.py)
for _ in range(4):
    if f + 24 < FRAMES: key(Keys.KEY_A)
print(f'story cards dismissed at frame {f}: on={rl(SYM["on"])} track={track_of(rl(SYM["cur"]))}')
n0 = len(events)
while f < FRAMES: step()
print('elapsed %.1f s for %d frames' % (time.time() - t0, FRAMES))
P = SYM['P']
print('P name:', repr(cstr(P, 16)))

def hz_of(w3):
    # snd_t() posts the 16-bit two's complement of the timer (the ARM7 writes -d into REG_SOUNDxTMR)
    t = 0x10000 - (w3 & 0xffff)
    return 16756991.0 / t if t else 0.0

ev = events[n0:]                      # counting window: the dismissed-cards full-rate loop
ops = Counter(); chs = Counter()
for w0, w1, w2, w3 in ev:
    op = w0 & 0xff; ch = (w0 >> 8) & 15
    ops[op] += 1
    if op == 1: chs[ch] += 1
print('ops (1 sample, 4 kill, 6 timer):', dict(sorted(ops.items())))
print('sample counts per channel:', dict(sorted(chs.items())))
for ch, label in [(0, 'kick'), (1, 'snare'), (2, 'clap'), (3, 'chat'), (4, 'ohat'), (5, 'cow stab'), (6, 'rim'), (7, '808 bass'), (8, 'keys hook'), (9, 'cowbell hook'), (10, 'cowbell echo'), (15, 'hiss')]:
    s = [(w0, w1, w2, w3) for w0, w1, w2, w3 in ev if (w0 & 0xff) == 1 and ((w0 >> 8) & 15) == ch]
    if not s: continue
    hzs = sorted(set(round(hz_of(w3)) for *_, w3 in s))
    loops = sum(1 for *_, w3 in s if (w3 >> 18) & 1)
    vols = sorted(set((w0 >> 16) & 127 for w0, *_ in s))
    pans = sorted(set((w0 >> 24) & 127 for w0, *_ in s))
    addrs = sorted(set(w1 for _, w1, _, _ in s))
    print(f'ch {ch:2d} {label:13s}: n={len(s):4d} loops={loops} vol={vols} pan={pans} hz={hzs[:16]}{"..." if len(hzs) > 16 else ""} addrs={[hex(a) for a in addrs[:4]]}')
timers = [(i, hz_of(w3)) for i, (w0, w1, w2, w3) in enumerate(ev) if (w0 & 0xff) == 6 and ((w0 >> 8) & 15) == 7]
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
kills = Counter((w0 >> 8) & 15 for w0, *_ in ev if (w0 & 0xff) == 4)
print('kills per channel:', dict(sorted(kills.items())))
seen = [b[2] for b in blocks if b[1] >= 0]
print('block order seen:', seen)
print('blocks seen set:', sorted(set(seen)), 'wrapped:', seen.count(0) >= 2)
print('block changes (frame, track, block, step):', blocks[:24])
