"""Drive the ICW / Jabroni Hawk ROM in DeSmuME.

Usage: python3 ds/tools/jabronibot.py <rom.nds> <out-prefix> [plan]
Plan lines: steps N [KEYS] | tap KEY [n] [gap] | shot TAG | combos | goto-air N

The menu now has JABRONI HAWK on the fifth bar (footer strip), so this bot walks the main menu with
the D-pad and presses A to start the skater, then plays a run.
"""
import os, sys, re
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

K = {'A': Keys.KEY_A, 'B': Keys.KEY_B, 'X': Keys.KEY_X, 'Y': Keys.KEY_Y, 'L': Keys.KEY_L, 'R': Keys.KEY_R,
     'START': Keys.KEY_START, 'SELECT': Keys.KEY_SELECT, 'UP': Keys.KEY_UP, 'DOWN': Keys.KEY_DOWN,
     'LEFT': Keys.KEY_LEFT, 'RIGHT': Keys.KEY_RIGHT}
rom, out = sys.argv[1], sys.argv[2]
emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
held = set(); f = 0
RAM = 0x02000000


def step(keys=()):
    global f
    want = set(K[k] for k in keys)
    for k in held - want: emu.input.keypad_rm_key(keymask(k))
    for k in want - held: emu.input.keypad_add_key(keymask(k))
    held.clear(); held.update(want)
    emu.cycle(with_joystick=False); f += 1


def steps(n, keys=()):
    for _ in range(n): step(keys)


def tap(k, n=4, gap=16):
    steps(n, [k]); steps(gap)


def shot(tag):
    emu.screenshot().convert('RGB').save(f'{out}_{tag}.png'); print('shot', tag, f, flush=True)


def strings():
    ram = bytes(emu.memory.unsigned[RAM:RAM + 0x400000])
    return [m.group().decode('ascii') for m in re.finditer(rb'[ -~]{6,90}', ram)]


def combo():
    best = ''
    for s in strings():
        if ' + ' in s and 'DIR' not in s and 'TRICKS' not in s and 'A:' not in s:
            if len(s) > len(best): best = s
    return best


def held_text():
    """The combo counter line on the bottom screen, e.g. '793 x 4'."""
    for s in strings():
        if re.fullmatch(r'\d{1,5} x \d{1,3}', s): return s
    return ''


def plan(spec):
    for tok in spec.split(';'):
        p = tok.split()
        if not p: continue
        if p[0] == 'steps': steps(int(p[1]), p[2].split('+') if len(p) > 2 else ())
        elif p[0] == 'tap': tap(p[1], int(p[2]) if len(p) > 2 else 4, int(p[3]) if len(p) > 3 else 12)
        elif p[0] == 'mash':
            for _ in range(int(p[1])): tap(p[2], 4, 12)
        elif p[0] == 'shot': shot(p[1])
        elif p[0] == 'log': print('log', f, repr(combo()), repr(held_text()), flush=True)


if __name__ == '__main__':
    bare = os.environ.get('JAB_BARE') == '1'          # test build: the ROM boots straight into a level
    world = os.environ.get('JAB_WORLD') == '1'        # test build: skip the intro, then the world starts
    quiet = os.environ.get('JAB_QUIET') == '1'        # stop at the main menu and let the plan drive it
    if quiet:
        steps(120); shot('boot120')
        tap('A', 4, 30)
        steps(640); shot('menu')
    elif bare:
        steps(120); shot('boot120')
    elif world:
        steps(120); shot('boot120')
        tap('A', 4, 30)                  # skip the studio logo
        steps(640); shot('world')       # the cinematics end, then WORLD_TEST opens the world
    else:
        steps(120); shot('boot120')
        tap('A', 4, 30)                      # skip the studio logo
        steps(620); shot('menu')            # the cinematic runs to the end, then the menu drops in
        for _ in range(5): tap('DOWN', 4, 12)   # first press picks ROSTER, four more reach JABRONI HAWK
        steps(30); shot('menu_hot')
        tap('A', 4, 2); steps(2); shot('park')
        print('combo', repr(combo()), 'count', repr(held_text()), flush=True)
    if len(sys.argv) > 3: plan(sys.argv[3])
