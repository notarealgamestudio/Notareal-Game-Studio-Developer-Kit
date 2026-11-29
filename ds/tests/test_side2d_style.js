/* ds/side2d style presets: 16-bit platformer movement + block-theme platformer themes, packed for real.
 * The claim is data-only, so this test packs the example project with the kit's own assets and reads the
 * META section back: backdrop colour, lives and every physics number have to be the chosen ones.
 */
const fs = require('fs'), path = require('path');
const NR = require('../kit/nrkit.js'), S = require('../kit/nrside2d.js');
const { PNG } = require(path.join(__dirname, '../tools/node_modules/pngjs'));
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const LIB = path.join(__dirname, '../library/');
const assets = { img: r => { const p = PNG.sync.read(fs.readFileSync(LIB + r.slice(4))); return { w: p.width, h: p.height, data: p.data }; }, snd: r => NR.toPCM8(NR.parseWav(new Uint8Array(fs.readFileSync(LIB + r.slice(4))))) };
const EX = () => JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/lakewood_run.json')));
const section = (block, id) => {
    const dv = new DataView(block.buffer, block.byteOffset), n = dv.getUint32(16, true);
    for (let i = 0; i < n; i++) if (Buffer.from(block.slice(20 + i * 12, 24 + i * 12)).toString() === id) return { off: dv.getUint32(24 + i * 12, true), size: dv.getUint32(28 + i * 12, true) };
    return null;
};

/* themes and feels */
t('four block-theme editor themes', S.THEME_IDS().length === 4 && ['grass', 'cave', 'castle', 'ghost'].every(k => !!S.THEMES[k]));
t('themes use real movement presets', S.describe().every(x => S.FEEL_IDS().includes(x.feel)));
t('every theme has a backdrop and lives', S.describe().every(x => x.backdrop.length === 3 && x.backdrop.every(v => v >= 0 && v <= 255) && x.lives >= 1));
t('classic is 16-bit platformer', /16-bit platformer/.test(NR.PHYSICS.classic.source));

/* validation */
t('an unknown theme is refused', (() => { const v = S.validate({ theme: 'water' }); return !v.ok && /unknown theme/.test(v.problems.join(' ')); })());
t('an unknown feel is refused', (() => { const v = S.validate({ feel: 'moon' }); return !v.ok && /unknown feel/.test(v.problems.join(' ')); })());
t('lives outside 1-9 are refused', !S.validate({ lives: 0 }).ok && !S.validate({ lives: 12 }).ok && S.validate({ lives: 5 }).ok);
t('an empty call is refused', !S.validate({}).ok && /nothing to set/.test(S.validate({}).problems.join(' ')));
t('apply refuses cleanly and returns no project', (() => { const r = S.apply(EX(), { theme: 'nope' }); return r.ok === false && r.project === null; })());

/* applying to the real example, then packing it */
const base = EX(); const beforeJSON = JSON.stringify(base);
const cave = S.apply(base, { theme: 'cave', feel: 'floaty', lives: 5 });
t('apply sets the backdrop', cave.ok && cave.project.meta.backdrop.join(',') === '14,14,24');
t('apply sets the lives', cave.project.meta.lives === 5);
t('apply copies the movement numbers', cave.project.meta.physics.preset === 'floaty' && cave.project.meta.physics.gravity === NR.PHYSICS.floaty.gravity && cave.project.meta.physics.jump === NR.PHYSICS.floaty.jump);
t('apply remembers the style it chose', cave.project.style.theme === 'cave' && cave.project.style.feel === 'floaty');
t('the input project is not mutated', beforeJSON === JSON.stringify(base));

const packed = NR.buildDS(cave.project, assets), m = section(packed.block, 'META');
t('the project still packs with its assets', packed.block.length > 1000 && !!m && m.size === 128);
t('META carries the lives', m && packed.block[m.off + 64] === 5);
t('META carries the physics', m && (() => {
    const dv = new DataView(packed.block.buffer, packed.block.byteOffset), at = m.off;
    return dv.getUint16(at + 68, true) === Math.round(NR.PHYSICS.floaty.gravity * 256)
        && dv.getUint16(at + 70, true) === Math.round(NR.PHYSICS.floaty.jump * 256)
        && dv.getUint16(at + 72, true) === Math.round(NR.PHYSICS.floaty.run * 256)
        && dv.getUint16(at + 74, true) === Math.round(NR.PHYSICS.floaty.accel * 256)
        && packed.block[at + 81] === Math.round(NR.PHYSICS.floaty.maxFall);
})());
t('META carries the backdrop', m && packed.block[m.off + 78] === 14 && packed.block[m.off + 79] === 14 && packed.block[m.off + 80] === 24);

/* a theme alone leaves the feel at the project's own preset unless the theme has one */
const grass = S.apply(base, { theme: 'grass' });
t('a theme supplies its own feel and lives', grass.ok && grass.project.meta.physics.preset === 'classic' && grass.project.meta.lives === 3);
const only = S.apply(base, { lives: 7 });
t('lives alone change nothing else', only.ok && only.project.meta.lives === 7 && JSON.stringify(only.project.meta.physics) === JSON.stringify(base.meta.physics || only.project.meta.physics));

/* docs and the shape the tools print */
t('describe lists what each theme is', S.describe().every(x => x.name && x.source && x.note && x.feel_name));
t('the doc names the engine and the packer', /side2d/.test(S.doc()) && /META/.test(S.doc()));

/* ---- the AI tools: set a style on a project and read it back ---- */
const os = require('os'), D = require('../kit/nrdevtools.js'), T = require('../kit/nrtools.js'), WS = require('../kit/nrworkspace.js');
D.register(T);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'style-'));
fs.writeFileSync(path.join(dir, 'project.json'), JSON.stringify(EX(), null, 2));
const setStyle = D.run('side2d_set_style', { dir, theme: 'ghost', lives: 6 }, { ws: WS.open(dir) });
const after = JSON.parse(fs.readFileSync(path.join(dir, 'project.json'), 'utf8'));
t('the set tool writes the theme', setStyle.ok === true && after.style.theme === 'ghost' && after.meta.lives === 6);
t('the theme brings its backdrop', after.meta.backdrop.join(',') === '30,22,46' && after.meta.physics.preset === 'floaty');
t('the read tool reports the current style', (() => { const r = D.run('side2d_style', { dir }, { ws: WS.open(dir) }); return r.ok && r.data.current.theme === 'ghost' && r.data.current.feel === 'floaty' && r.data.themes.length === 4 && r.data.feels.length >= 4; })());
const snapshot = JSON.stringify(after);
const refused = D.run('side2d_set_style', { dir, theme: 'water' }, { ws: WS.open(dir) });
t('an unknown theme is refused and the file is untouched', refused.ok === false && /unknown theme/.test(refused.msg) && JSON.stringify(JSON.parse(fs.readFileSync(path.join(dir, 'project.json'), 'utf8'))) === snapshot);
t('an empty call is refused', D.run('side2d_set_style', { dir }, { ws: WS.open(dir) }).ok === false);
t('lives outside 1-9 are refused', D.run('side2d_set_style', { dir, lives: 40 }, { ws: WS.open(dir) }).ok === false);
const packedAgain = NR.buildDS(after, assets), meta2 = section(packedAgain.block, 'META');
t('the tool output still packs', !!meta2 && packedAgain.block[meta2.off + 64] === 6);
fs.rmSync(dir, { recursive: true, force: true });

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
