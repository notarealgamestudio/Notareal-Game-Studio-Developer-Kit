"""N64: a character painted in the studio (RIGM section) is drawn by the w3soft engine in the stock-core emulator in place of the stock enemy figure.
Builds the data block with the studio's own writer (NRWorld3D.build), writes it into the prebuilt ROM, runs it and compares with the same world without the model."""
import os, sys, struct, subprocess, json
sys.path.insert(0, '/home/claude/tc/n64')
HERE = os.path.dirname(os.path.abspath(__file__)); KIT = os.path.join(HERE, '..')
ROM = os.path.join(KIT, 'engine/w3soft/n64/nr_w3soft_n64.z64')
from PIL import Image, ImageChops
JS = r"""
const W3 = require('%s/kit/nrworld3d.js'), S = require('%s/kit/nrsprite3d.js'), V = require('%s/kit/nrvoxrig.js'), fs = require('fs');
const base = { format: 'notareal-project', version: 2, console: 'n64', meta: { title: 'Rig test' }, arcade: { mode: 'warfare3d', cfg: {} }, sprites: {}, levels: [] };
const m = S.defaultModel('biped', 'Grunt', 'm1'); V.ensure(m);
for (const j of m.joints) { if (/^hips$/.test(j.id)) continue; const p = V.newPart(m, { bone: j.id, name: j.id, size: [4, 5, 4], cell: .05 }); p.pos = [j.x - .1, j.y - .2, j.z - .1]; V.fillBox(m, p, [0, 0, 0], [3, 4, 3], /arm|elbow|shoulder/i.test(j.id) ? 9 : /head/.test(j.id) ? 3 : 11); }
V.bake(m);
const out = process.argv[1]; if (process.argv[2] === 'rig') base.arcade.cfg.enemyModel = m;
const r = W3.build(base); fs.writeFileSync(out, Buffer.from(r.block)); console.log(JSON.stringify({ warnings: r.warnings, boxes: m.blocks.length }));
""" % (KIT, KIT, KIT)
ok = fail = 0
def chk(n, c):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n); ok += bool(c); fail += (not c)
def block(mode, path):
    r = subprocess.run(['node', '-e', JS, path, mode], capture_output=True, text=True); assert r.returncode == 0, r.stderr; return json.loads(r.stdout.strip().splitlines()[-1])
def run(blk_path, png):
    rom = bytearray(open(ROM, 'rb').read()); blk = bytearray(open(blk_path, 'rb').read())
    pos = [i for i in range(len(rom) - 12) if rom[i:i + 8] == b'NRGDATA1' and struct.unpack('<I', rom[i + 8:i + 12])[0] == 65536]
    assert pos, 'data window not found'; struct.pack_into('<I', blk, 8, 65536); rom[pos[0]:pos[0] + len(blk)] = blk
    open('/tmp/_rig.z64', 'wb').write(rom)
    r = subprocess.run([sys.executable, '-c', "import sys; sys.path.insert(0,'/home/claude/tc/n64'); from n64run import N64; n=N64('/tmp/_rig.z64'); n.run(420); n.shot(sys.argv[1])", png], capture_output=True, text=True); assert r.returncode == 0, r.stderr[-300:]
    return png
info = block('rig', '/tmp/_rig.bin'); chk('writer packs the model with no warnings (%d boxes)' % info['boxes'], not info['warnings'])
raw = open('/tmp/_rig.bin', 'rb').read(); chk('RIGM section is in the block', b'RIGM' in raw[:200])
block('none', '/tmp/_none.bin'); chk('no RIGM without a model', b'RIGM' not in open('/tmp/_none.bin', 'rb').read()[:200])
a = Image.open(run('/tmp/_none.bin', '/tmp/_n64_none.png')).convert('RGB'); b = Image.open(run('/tmp/_rig.bin', '/tmp/_n64_rig.png')).convert('RGB')
d = ImageChops.difference(a, b).getbbox(); chk('the painted character changes what the engine draws', d is not None)
px = sum(1 for p in b.getdata() if p[0] > 150 and p[1] < 120 and p[2] < 80) ; g = sum(1 for p in b.getdata() if p[1] > 110 and p[0] < 80 and p[2] < 80)
chk('its painted colours appear on screen (orange %d, green %d px)' % (px, g), px > 5 and g > 5)
print('rig n64 e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
