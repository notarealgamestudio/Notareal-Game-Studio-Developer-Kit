"""WP-2.6: visual-logic rules compiled by the studio (LOGC) run inside the real Somari Maker ROM in DeSmuME.
Rules: level start -> add 7 to the score (coins); after 150 ticks -> add 100; button A -> add 3; entering tile (3,*) region is not used here.
A ROM without the LOGC section is the control: nothing is added."""
import os, sys, struct, subprocess, json
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
HERE = os.path.dirname(os.path.abspath(__file__)); KIT = os.path.join(HERE, '..')
ROM0 = os.path.join(KIT, 'engine/maker2d/nr_maker2d.nds'); ELF = os.path.join(KIT, 'engine/maker2d/build/nr_maker2d.elf')
JS = r"""
const L = require('%s/kit/nrlogic.js');
const P = { logic: { symbols: { vars: [], items: [], switches: [], objects: [], sfx: [], dialogues: [] }, rules: [
 { id: 'r1', name: 'start bonus', trigger: { type: 'level_start' }, conditions: [], actions: [{ type: 'add_score', amount: 7 }], else: [] },
 { id: 'r2', name: 'timed bonus', trigger: { type: 'timer', ticks: 150 }, conditions: [], actions: [{ type: 'add_score', amount: 100 }], else: [] },
 { id: 'r3', name: 'A bonus', trigger: { type: 'button', button: 0 }, conditions: [], actions: [{ type: 'add_score', amount: 3 }], else: [] } ] } };
const b = L.compile(P), secs = [['LOGC', b]], hdr = 20 + 12, total = ((hdr + 15) & ~15) + ((b.length + 15) & ~15), blk = new Uint8Array(total), v = new DataView(blk.buffer);
blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(8, 65536, true); v.setUint32(12, total, true); v.setUint32(16, 1, true); blk.set([...'LOGC'].map(c => c.charCodeAt(0)), 20); const off = (hdr + 15) & ~15; v.setUint32(24, off, true); v.setUint32(28, b.length, true); blk.set(b, off);
process.stdout.write(Buffer.from(blk).toString('hex'));
""" % KIT
blk = bytes.fromhex(subprocess.check_output(['node', '-e', JS]).decode())
rom = bytearray(open(ROM0, 'rb').read())
pos = [i for i in range(len(rom) - 12) if rom[i:i + 8] == b'NRGDATA1' and struct.unpack('<I', rom[i + 8:i + 12])[0] == 65536]
assert pos, 'data window not found'; rom[pos[0]:pos[0] + len(blk)] = blk; open('/tmp/_logic_maker.nds', 'wb').write(rom)
child = r"""
import os, sys, struct, subprocess
os.environ['SDL_VIDEODRIVER']='dummy'; os.environ['SDL_AUDIODRIVER']='dummy'
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
rom, elf = sys.argv[1], sys.argv[2]
sym = {}
for l in subprocess.check_output(['nm', elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
rd = lambda n: struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n] + 4]))[0]
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def tap(x, y, hold=5, gap=4): emu.input.touch_set_pos(x, y); step(hold); emu.input.touch_release(); step(gap)
step(90); tap(128, 96); step(20); tap(128, 63); step(10); tap(60, 178); step(6)
assert rd('dbg_mode') == 9, 'not playing'
c0 = rd('dbg_coins'); step(40); c1 = rd('dbg_coins')
step(200); c2 = rd('dbg_coins')
emu.input.keypad_add_key(keymask(Keys.KEY_A)); step(3); emu.input.keypad_rm_key(keymask(Keys.KEY_A)); step(3); c3 = rd('dbg_coins')
print(c0, c1, c2, c3)
"""
def run(path):
    r = subprocess.run([sys.executable, '-c', child, path, ELF], capture_output=True, text=True); assert r.returncode == 0, r.stderr[-400:]
    return [int(x) for x in r.stdout.split()[-4:]]
ok = fail = 0
def chk(n, c, i=''):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n + (' ' + str(i) if i else '')); ok += bool(c); fail += (not c)
a = run(ROM0); chk('control ROM (no LOGC): the score stays at its start value', a[0] == a[1] == a[2] == a[3], a)
b = run('/tmp/_logic_maker.nds'); chk('level-start rule adds 7 as the level begins', b[0] - a[0] >= 7 and b[1] - a[1] == 7, (a, b))
chk('timer rule adds 100 after 150 ticks', b[2] - a[2] == 107, b)
chk('button rule adds 3 when A is pressed', b[3] - a[3] == 110, b)
print('logic rom e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
