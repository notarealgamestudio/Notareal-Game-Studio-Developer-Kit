'use strict';
/* test_n64_compat.js - N64 builds must not contain instructions the stock RG DS Plus core (ARM64 ParaLLEl new_dynarec)
   cannot run. 1) n64/aswrap/as rewrites every LWU into lw+dsll32+dsrl32 (and moves one out of a branch delay slot);
   2) every engine Makefile goes through n64/notareal.mk, which turns the wrapper on; 3) where a built ELF exists,
   n64/compat_scan.py must pass (it fails on LWU/LDL/LDR/LWL/LWR/SDL/SDR/SWL/SWR in game code). */
const cp = require('child_process'), fs = require('fs'), os = require('os'), path = require('path');
const kit = path.join(__dirname, '..', '..', 'n64'); let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'n64c')), s = path.join(tmp, 'x.s');
fs.writeFileSync(s, '\t.set\tnoreorder\n\tlwu\t$4,8($16)\n\tbne\t$2,$3,1f\n\tlwu\t$5,12($sp)\n\tnop\n1:\n');
const fake = path.join(tmp, 'fakeas'); fs.writeFileSync(fake, '#!/bin/sh\nfor a; do case "$a" in *.s) cat "$a";; esac; done\n'); fs.chmodSync(fake, 0o755);
const r = cp.spawnSync(path.join(kit, 'aswrap', 'as'), [s], { encoding: 'utf8', env: Object.assign({}, process.env, { NR_REAL_AS: fake }) });
const out = String(r.stdout);
t('the wrapper runs', r.status === 0);
t('no lwu is left', !/\blwu\b/.test(out));
t('lwu becomes lw + dsll32 + dsrl32', /lw\t\$4,8\(\$16\)\n\tdsll32\t\$4,\$4,0\n\tdsrl32\t\$4,\$4,0/.test(out));
t('a delay-slot lwu moves ahead of its branch, and the slot gets a nop', /dsrl32\t\$5,\$5,0\n\tbne\t\$2,\$3,1f\n\tnop/.test(out));
t('notareal.mk turns the wrapper on', /-B\$\(NOTAREAL_KIT\)\/aswrap\//.test(fs.readFileSync(path.join(kit, 'notareal.mk'), 'utf8')));
const eng = path.join(__dirname, '..', 'engine');
const games = [['bmac64/n64', 'nr_bmac64'], ['cruise64', 'nr_cruise64'], ['richmond64/n64', 'nr_richmond64'], ['store64/n64', 'nr_store64'], ['skate64/n64', 'nr_skate64_n64'], ['wrestling64', 'nr_wrestling64']];
for (const [d, n] of games) {
    t(d + ' builds through notareal.mk', /include \$\(NOTAREAL_KIT\)\/notareal\.mk/.test(fs.readFileSync(path.join(eng, d, 'Makefile'), 'utf8')));
    const elf = path.join(eng, d, 'build', n + '.elf');
    if (fs.existsSync(elf) && fs.existsSync('/opt/libdragon/bin/mips64-elf-objdump')) {
        const c = cp.spawnSync('python3', [path.join(kit, 'compat_scan.py'), elf], { encoding: 'utf8' });
        t(n + ' passes the compat scan (no LWU / unaligned ops in game code)', c.status === 0);
    }
}
fs.rmSync(tmp, { recursive: true, force: true });
console.log('n64 compat:', ok, 'ok,', bad, 'failed'); process.exit(bad ? 1 : 0);
