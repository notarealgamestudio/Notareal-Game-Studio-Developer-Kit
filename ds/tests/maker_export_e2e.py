"""WP-3.2: export from the studio page -> ROM that nrverify accepts + build record -> the exported ROM boots in DeSmuME, shows the studio level, and runs the studio's logic rule.
Emulator only, no hardware."""
import os, sys, json, base64, hashlib, subprocess, struct
from playwright.sync_api import sync_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); KIT = os.path.join(HERE, '..'); PAGE = 'file://' + os.path.abspath(os.path.join(KIT, 'launcher/studio.html'))
ELF = os.path.join(KIT, 'engine/maker2d/build/nr_maker2d.elf')
ok = fail = 0
def chk(n, c, i=''):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n + (' ' + str(i) if i else '')); ok += bool(c); fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(); errs = []; pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(PAGE); pg.wait_for_timeout(800); pg.evaluate('localStorage.clear()')
    pg.evaluate("useTemplate('somari_maker', { console: 'ds', title: 'EXPORT TEST' })"); pg.wait_for_timeout(400)
    pg.evaluate("""(() => { const L = P.maker.levels[0]; L.name = 'STUDIO ONE'; for (let c = 6; c < 15; c++) L.t[9][c] = 10;
      P.logic = NRLogic.empty(); P.logic.rules.push({ id: 'r1', name: 'start bonus', trigger: { type: 'level_start' }, conditions: [], actions: [{ type: 'add_score', amount: 7 }], else: [] }); })()""")
    bad = pg.evaluate("(async () => { const q = JSON.parse(JSON.stringify(P)); q.logic.rules.push({ id: 'x', name: 'jump', trigger: { type: 'level_start' }, conditions: [], actions: [{ type: 'load_level', level: 1 }], else: [] }); const r = await makerExport(q); return { ok: r.ok, e: r.errors }; })()")
    chk('a rule the ROM cannot run blocks the export with a plain reason', bad['ok'] is False and 'cannot' in ' '.join(bad['e']), bad['e'][:1])
    nol = pg.evaluate("(async () => { const q = JSON.parse(JSON.stringify(P)); q.maker = null; const r = await makerExport(q); return { ok: r.ok, e: r.errors }; })()")
    chk('a project with no levels is refused', nol['ok'] is False and 'no Somari Maker levels' in ' '.join(nol['e']), nol['e'][:1])
    r = pg.evaluate("(async () => { const r = await makerExport(P); return { ok: r.ok, e: r.errors, w: r.warnings, name: r.name, rec: r.record, b64: btoa(String.fromCharCode.apply(null, r.rom.subarray(0, 0))) , rom: Array.from(r.rom.subarray(0, 4)), n: r.rom.length }; })()")
    chk('export succeeds', r['ok'], r['e'])
    rom = pg.evaluate("(async () => { const r = await makerExport(P); let s = ''; const a = r.rom; for (let i = 0; i < a.length; i += 8192) s += String.fromCharCode.apply(null, a.subarray(i, i + 8192)); return btoa(s); })()")
    data = base64.b64decode(rom); open('/tmp/_export_maker.nds', 'wb').write(data)
    rec = r['rec']
    chk('build record has the output hash and it matches the file', rec['outputSha256'] == hashlib.sha256(data).hexdigest() and rec['outputBytes'] == len(data), rec['outputSha256'][:12])
    chk('record names the engine hash, studio version, sections and levels', len(rec['engine']['romSha256']) == 64 and rec['studio']['sourceHash'] != 'unknown' and [s['id'] for s in rec['sections']] == ['MKLV', 'LOGC'] and rec['levels'][0]['name'] == 'STUDIO ONE', json.dumps(rec['sections']))
    chk('record shows the post-build check passed and says hardware was not tested', rec['verify']['ok'] and 'Not run on hardware' in rec['tested'], rec['verify'].get('brief'))
    nv = subprocess.run(['node', '-e', "const V=require('%s/kit/nrverify.js'),fs=require('fs');const d=new Uint8Array(fs.readFileSync('/tmp/_export_maker.nds'));const r=V.rom(d,{file:'x.nds'});console.log(JSON.stringify({ok:r.ok,e:r.errors,s:V.nrg(d).sections.map(s=>s.id)}))" % KIT], capture_output=True, text=True)
    nj = json.loads(nv.stdout.strip().splitlines()[-1]) if nv.returncode == 0 else {'ok': False, 'e': [nv.stderr[-200:]], 's': []}
    chk('nrverify (node) accepts the exported ROM and sees MKLV + LOGC', nj['ok'] and nj['s'] == ['MKLV', 'LOGC'], nj)
    chk('no page errors', not errs, errs[:2]); b.close()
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
step(90); tap(128, 96); step(20); tap(128, 30); step(10); slots = rd('dbg_slots'); press(Keys.KEY_A); step(20); playing = rd('dbg_mode') == 9
c0 = rd('dbg_coins'); emu.input.keypad_add_key(keymask(Keys.KEY_RIGHT)); step(170); emu.input.keypad_rm_key(keymask(Keys.KEY_RIGHT)); step(5)
print(slots, int(playing), c0, rd('dbg_coins'))
"""
rr = subprocess.run([sys.executable, '-c', child, '/tmp/_export_maker.nds', ELF], capture_output=True, text=True); assert rr.returncode == 0, rr.stderr[-300:]
s, pl, c0, c1 = [int(x) for x in rr.stdout.split()[-4:]]
chk('exported ROM boots with the studio level in its build slot and plays it', s == 1 and pl == 1, (s, pl))
chk('the studio logic rule ran in the exported ROM (score 7 at level start)', c0 == 7, c0)
chk('the hero collected the studio level coins on top of it (7 + 9)', c1 == 16, c1)
print('maker export e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
