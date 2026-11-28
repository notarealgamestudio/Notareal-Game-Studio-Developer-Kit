/* Engine rules for ds/world3d: the RULS section, its presets, and the validator the tools share.
 * These are the knobs a user turns to make a different game out of the same engine - Fallout 4 systems
 * (tougher world, richer loot), Red Dead Redemption feel (long days, honor that moves on a kill) and
 * Garry's Mod sandbox (flood the map with enemies) - so the numbers, the refusals and the packed bytes
 * all have to be right. */
const W = require('../kit/nrworld3d.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const section = (block, id) => {
    const dv = new DataView(block.buffer, block.byteOffset), n = dv.getUint32(16, true);
    for (let i = 0; i < n; i++) {
        const at = 20 + i * 12;
        if (Buffer.from(block.slice(at, at + 4)).toString() === id) return { off: dv.getUint32(at + 4, true), size: dv.getUint32(at + 8, true) };
    }
    return null;
};
const build = (mode, rules) => W.build({ arcade: { mode, cfg: Object.assign({ title: 'Rules' }, rules === undefined ? {} : { rules }) } });

/* defaults and presets */
const d = W.rulesDefault();
t('defaults are a playable, unmodified game', d.enemyScale === 100 && d.lootChance === 40 && d.dayLen === 0 && d.honorStart === 0 && d.extraSpawns === 0);
t('three presets exist', Object.keys(W.PRESETS).length === 3 && !!W.PRESETS.wasteland && !!W.PRESETS.frontier && !!W.PRESETS.mayhem);
t('no game type config means the wasteland preset', (() => { const r = W.resolveRules({}, 'rpg3d'); return r.ok && r.rules.preset === 'wasteland' && r.rules.lootChance === W.PRESETS.wasteland.lootChance; })());
t('a preset can be chosen by name', (() => { const r = W.resolveRules({ rules: { preset: 'frontier' } }, 'rpg3d'); return r.ok && r.rules.dayLen === 900 && r.rules.honorStart === 25; })());
t('explicit fields win over the preset', (() => { const r = W.resolveRules({ rules: { preset: 'mayhem', enemyScale: 120 } }, 'rpg3d'); return r.ok && r.rules.enemyScale === 120 && r.rules.extraSpawns === W.PRESETS.mayhem.extraSpawns; })());
t('an unknown preset is refused but does not throw', (() => { const r = W.validateRules({ preset: 'nope' }); return r.ok === false && /unknown preset/.test(r.problems.join(' ')) && r.rules.enemyScale === 100; })());

/* the validator clamps and explains */
const loud = W.validateRules({ enemyScale: 999, lootChance: -5, dayLen: 'soon', extraSpawns: 3.6 });
t('out-of-range values are clamped and reported', loud.rules.enemyScale === 300 && loud.rules.lootChance === 0 && loud.rules.extraSpawns === 4 && loud.problems.length === 3);
t('a non-number falls back to the default and says so', loud.rules.dayLen === 0 && /dayLen must be a number/.test(loud.problems.join(' ')));
t('in-range values pass cleanly', W.validateRules({ enemyScale: 150, lootChance: 80, dayLen: 300, honorStart: -40, honorStep: -5, extraSpawns: 8 }).ok);

/* the packed section */
const r = build('rpg3d', { preset: 'frontier' }), s = section(r.block, 'RULS');
t('the rules section is packed', !!s && s.size === 16);
t('it is a versioned RULS record', s && Buffer.from(r.block.slice(s.off, s.off + 4)).toString() === 'RULS' && r.block[s.off + 4] === 1);
t('the numbers travel', (() => {
    const at = s.off, dv = new DataView(r.block.buffer, r.block.byteOffset);
    return r.block[at + 6] === 90 && r.block[at + 7] === 35 && dv.getUint16(at + 8, true) === 900 && dv.getInt16(at + 10, true) === 25 && dv.getInt16(at + 12, true) === 3 && r.block[at + 14] === 0;
})());
t('honor is flagged when it can move', s && (r.block[s.off + 5] & 1) === 1);
t('the build reports the rules it used', r.stats.rules && r.stats.rules.preset === 'frontier' && r.stats.rules.dayLen === 900);
t('the block is still a valid game block', Buffer.from(r.block.slice(0, 8)).toString() === 'NRGDATA1' && r.block.length < 60000);

/* the section is optional and only where it means something */
t('rules:false packs no section', !section(build('rpg3d', false).block, 'RULS'));
t('sandbox and warfare get rules too', (() => { const a = section(build('sandbox3d', { preset: 'mayhem' }).block, 'RULS'), b = section(build('warfare3d', {}).block, 'RULS'); return !!a && !!b && a.size === 16; })());
t('a mode without a rules block gets none', (() => { const r2 = build('store3d', {}); return !section(r2.block, 'RULS') && !r2.stats.rules; })());
t('an invalid rules block still builds, with a warning', (() => { const r3 = build('rpg3d', { enemyScale: 9999 }); return /rules:/.test(r3.warnings.join(' ')) && r3.stats.rules.enemyScale === 300; })());

/* every preset produces a usable game */
for (const p of Object.keys(W.PRESETS)) {
    const out = build('rpg3d', { preset: p });
    const hdr = new DataView(out.block.buffer, out.block.byteOffset), off = hdr.getUint32(24, true), sz = hdr.getUint32(28, true);
    const h = new DataView(out.block.buffer, out.block.byteOffset + off, sz), nb = h.getUint16(2, true), ne = h.getUint16(4, true), nw = h.getUint8(6), nt = h.getUint8(7);
    t(p + ' preset packs a real world', sz === 80 + nb * 24 + ne * 8 + nw * 24 + nt * 16 && ne > 10 && !!section(out.block, 'RULS'));
}

/* ---- the AI tools: set the rules on a project and read them back ---- */
const fs = require('fs'), os = require('os'), path = require('path');
const D = require('../kit/nrdevtools.js'), T = require('../kit/nrtools.js'), WS = require('../kit/nrworkspace.js');
D.register(T);
const mkProject = (mode, cfg) => {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'rules-'));
    fs.writeFileSync(path.join(dir, 'project.json'), JSON.stringify({ title: 'Rules', arcade: { mode, cfg: cfg || {} } }, null, 2));
    return dir;
};
const read = dir => JSON.parse(fs.readFileSync(path.join(dir, 'project.json'), 'utf8'));
const dir = mkProject('rpg3d');
const set = D.run('world3d_set_rules', { dir, preset: 'mayhem', rules: { extraSpawns: 6 } }, { ws: WS.open(dir) });
t('the set tool writes the rules', set.ok === true && read(dir).arcade.cfg.rules.preset === 'mayhem' && read(dir).arcade.cfg.rules.extraSpawns === 6);
t('the preset values come along', read(dir).arcade.cfg.rules.enemyScale === 150 && read(dir).arcade.cfg.rules.lootChance === 80);
const inspect = D.run('world3d_rules', { dir }, { ws: WS.open(dir) });
t('the read tool reports what the engine will get', inspect.ok === true && inspect.data.rules.extraSpawns === 6 && /mayhem/.test(inspect.msg));	const after = JSON.stringify(read(dir));
const badSet = D.run('world3d_set_rules', { dir, rules: { enemyScale: 9999 } }, { ws: WS.open(dir) });
t('an out-of-range value is refused and the file is untouched', badSet.ok === false && JSON.stringify(read(dir)) === after);
const unknown = D.run('world3d_set_rules', { dir, preset: 'nope' }, { ws: WS.open(dir) });
t('an unknown preset is refused', unknown.ok === false && /no preset/.test(unknown.msg));
const empty = D.run('world3d_set_rules', { dir }, { ws: WS.open(dir) });
t('an empty call is refused', empty.ok === false && /needs a preset or rules/.test(empty.msg));
const flat = mkProject('store3d');
t('a mode without rules is refused', D.run('world3d_set_rules', { dir: flat, preset: 'mayhem' }, { ws: WS.open(flat) }).ok === false && !read(flat).arcade.cfg.rules);
const patch = W.build({ arcade: read(dir).arcade });
t('the project rules reach the game block', patch.stats.rules.preset === 'mayhem' && patch.stats.rules.extraSpawns === 6 && !!section(patch.block, 'RULS'));
[dir, flat].forEach(d => fs.rmSync(d, { recursive: true, force: true }));

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
