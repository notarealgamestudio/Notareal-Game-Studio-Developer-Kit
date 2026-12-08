"""WP-2.4 + WP-3.1: a level made with the studio's NRMaker is written as an 'MKLV' section, the Somari Maker ROM loads it into its build slots and it plays in DeSmuME.
Level: flat ground, start at column 3, nine coins in a row on the path, goal near the end. Control ROM (no MKLV) has no slots. Emulator only, no hardware."""
import os, sys, struct, subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); KIT = os.path.join(HERE, '..')
ROM0 = os.path.join(KIT, 'engine/maker2d/nr_maker2d.nds'); ELF = os.path.join(KIT, 'engine/maker2d/build/nr_maker2d.elf')
JS = r"""
const M = require('%s/kit/nrmaker.js'); const L = M.blank(1); L.name = 'STUDIO ONE'.slice(0,13); for (let c = 6; c < 15; c++) L.t[9][c] = 10;
const b = M.section([L]), total = 32 + ((b.length + 15) & ~15), blk = new Uint8Array(total), v = new DataView(blk.buffer);
blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(8, 65536, true); v.setUint32(12, total, true); v.setUint32(16, 1, true); blk.set([...'MKLV'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, 32, true); v.setUint32(28, b.length, true); blk.set(b, 32);
process.stdout.write(Buffer.from(blk).toString('hex'));
""" % KIT
blk = bytes.fromhex(subprocess.check_output(['node', '-e', JS]).decode())
rom = bytearray(open(ROM0, 'rb').read())
pos = [i for i in range(len(rom) - 12) if rom[i:i + 8] == b'NRGDATA1' and struct.unpack('<I', rom[i + 8:i + 12])[0] == 65536]
assert pos, 'data window not found'; rom[pos[0]:pos[0] + len(blk)] = blk; open('/tmp/_levels_maker.nds', 'wb').write(rom)
child = r"""
import os, sys, struct, subprocess
os.environ['SDL_VIDEODRIVER']='dummy'; os.environ['SDL_AUDIODRIVER']='dummy'
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
rom, elf = sys.argv[1], sys.argv[2]; sym = {}
for l in subprocess.check_output(['nm', elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
rd = lambda n: struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n] + 4]))[0]
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def tap(x, y, hold=5, gap=4): emu.input.touch_set_pos(x, y); step(hold); emu.input.touch_release(); step(gap)
def press(k, n=3): emu.input.keypad_add_key(keymask(k)); step(n); emu.input.keypad_rm_key(keymask(k)); step(3)
step(90); tap(128, 96); step(20); tap(128, 30); step(10)
slots = rd('dbg_slots'); mode = rd('dbg_mode')
press(Keys.KEY_A); step(20); playing = rd('dbg_mode') == 9
px0 = rd('dbg_px'); emu.input.keypad_add_key(keymask(Keys.KEY_RIGHT)); step(170); emu.input.keypad_rm_key(keymask(Keys.KEY_RIGHT)); step(5)
print(slots, mode, int(playing), px0, rd('dbg_px'), rd('dbg_coins'))
"""
def run(path):
    r = subprocess.run([sys.executable, '-c', child, path, ELF], capture_output=True, text=True); assert r.returncode == 0, r.stderr[-400:]
    return [int(x) for x in r.stdout.split()[-6:]]
ok = fail = 0
def chk(n, c, i=''):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n + (' ' + str(i) if i else '')); ok += bool(c); fail += (not c)
a = run(ROM0); chk('control ROM has no studio level (0 slots used)', a[0] == 0 and a[1] == 2, a)
b = run('/tmp/_levels_maker.nds'); chk('ROM with MKLV has 1 level in the build slots', b[0] == 1 and b[1] == 2, b)
chk('pressing play on that slot starts the level', b[2] == 1, b)
chk('the hero runs along the studio level and collects its coins', b[4] > b[3] + 40 and b[5] >= 5, b)
print('maker levels e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
