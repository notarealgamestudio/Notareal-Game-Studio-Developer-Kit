#!/usr/bin/env python3
"""Real-emulator bot for Cosmos Keeper Stages II-V (the evolution campaign). Builds a ROM that carries only the SPOR section, reads the stage data back with the
host spore_dump, then plays all four stages with stylus taps: travel along roads, talk, pick replies, recruit allies, ADVANCE.
usage: sporebot.py [shots_dir]   exit 0 = all four stages cleared"""
import os, sys, struct, subprocess, json, tempfile
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
shotdir = sys.argv[1] if len(sys.argv) > 1 else None
tmp = tempfile.mkdtemp(prefix='sporebot-')
subprocess.run(['node', '-e', '''const S=require("./kit/nrspore.js"),K=require("./kit/nrkit.js"),fs=require("fs");
const b=S.build({});fs.writeFileSync("%s/spor.nds",Buffer.from(K.patchROM(new Uint8Array(fs.readFileSync("engine/godsim/nr_godsim.nds")),b.block).rom));fs.writeFileSync("%s/sec.bin",Buffer.from(b.section));''' % (tmp, tmp)], cwd=ROOT, check=True)
subprocess.run(['cc', '-std=c99', '-I', ROOT + '/engine/godsim/source', ROOT + '/engine/godsim/source/spore.c', ROOT + '/tests/spore_dump.c', '-o', tmp + '/dump'], check=True)
W = json.loads(subprocess.check_output([tmp + '/dump', tmp + '/sec.bin']))['stages']
sym = {}
for l in subprocess.check_output(['nm', ROOT + '/engine/godsim/build/nr_godsim.elf']).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
emu = DeSmuME(); emu.open(tmp + '/spor.nds'); emu.volume_set(0)
G = sym['sgame']
def g(off, n=1): return bytes(emu.memory.unsigned[G + off:G + off + n])
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def tap(x, y, hold=4, gap=4): emu.input.touch_set_pos(x, y); step(hold); emu.input.touch_release(); step(gap)
def shot(name):
    if shotdir: os.makedirs(shotdir, exist_ok=True); emu.screenshot().convert('RGB').save(f'{shotdir}/{name}.png')
fails = []
def check(name, ok, info=''):
    print(('PASS ' if ok else 'FAIL ') + name + (' ' + str(info) if info else ''))
    if not ok: fails.append(name)
# SporeGame offsets: stage 0, node[4] 1, mode 5, talk 6, lastOpt 7, allies[4] 8, status[4] 12, visited 16 (4x16), unlocked 80, ally 144 (4x16), trust 208
def stage(): return g(0)[0]
def node(): return g(1 + stage())[0]
def mode(): return g(5)[0]
def status(s): return g(12 + s)[0]
def allies(s): return g(8 + s)[0]
def unlocked(s, i): return g(80 + s * 16 + i)[0]
def is_ally(s, c): return g(144 + s * 16 + c)[0]
def trust(s, c): return struct.unpack('b', g(208 + s * 16 + c))[0]
def spx(p): return 8 + p['x'] * 240 // 100
def spy(p): return 30 + p['y'] * 118 // 100
step(200); shot('title')
tap(128, 135); step(10)            # NEW GAME (no save: the button sits at y 120..150)
check('new campaign starts on the map', mode() == 0 and stage() == 0, (mode(), stage()))
def path(S, a, b):
    from collections import deque
    q = deque([a]); prev = {a: None}
    while q:
        n = q.popleft()
        if n == b: break
        for t in S['places'][n]['links']:
            if t in prev: continue
            if S['places'][t]['locked'] and not unlocked(stage(), t): continue
            prev[t] = n; q.append(t)
    if b not in prev: return None
    out = []; n = b
    while n != a: out.append(n); n = prev[n]
    return out[::-1]
def travel(S, dest):
    for _ in range(3):
        p = path(S, node(), dest)
        if p is None: return False
        for n in p:
            tap(spx(S['places'][n]), spy(S['places'][n])); step(6)
        if node() == dest: return True
    return node() == dest
def talk_to(S, ci):
    C = S['contacts'][ci]; s = stage()
    if not travel(S, C['node']): return False
    tap(192, 179); step(6)
    if mode() != 1: return False
    for _ in range(40):
        if is_ally(s, ci) or mode() != 1: break
        tr = trust(s, ci); opts = C['options']
        pick = None
        for i, o in enumerate(opts):
            if o['ally'] and tr >= C['allyAt']: pick = i; break
        if pick is None:
            for i, o in enumerate(opts):
                if o['unlock'] != 255 and not unlocked(s, o['unlock']) and o['trust'] >= 0: pick = i; break
        if pick is None:
            best = max(range(len(opts)), key=lambda i: opts[i]['trust'] if not opts[i]['end'] else -99); pick = best
        tap(120, 66 + pick * 13 + 6); step(8)
    tap(49, 183); step(6)          # LEAVE
    return is_ally(s, ci) == 1
for si in range(4):
    S = W[si]; assert stage() == si, (stage(), si)
    for rnd in range(4):
        for ci in range(len(S['contacts'])):
            if status(si) == 1: break
            if not is_ally(si, ci): talk_to(S, ci)
        if status(si) == 1: break
    shot('stage%d' % (si + 2))
    check('stage %d (%s) cleared' % (si + 2, S['name']), status(si) == 1, 'allies %d/%d' % (allies(si), S['goal']))
    if status(si) != 1: break
    tap(128, 121); step(10)        # ADVANCE
    if si < 3: check('advance reaches stage %d' % (si + 3), stage() == si + 1, stage())
shot('end')
sys.exit(1 if fails else 0)
