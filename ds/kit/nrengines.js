/* nrengines.js - the engine library: one machine-readable manifest per engine, generated from the REAL engine
 * directories in this repository (Makefile, sources, ROM, licence files, tests), plus a capability list and an
 * honest note on where that list comes from.
 *
 *   NREngines.list()                   -> every engine manifest
 *   NREngines.get('ds/arcade')         -> one manifest
 *   NREngines.fork('ds/arcade', dest)  -> copy the sources (no build output) into a new project
 *   NREngines.capabilities(id)         -> ['tilemaps','dialogue',...]
 *   NREngines.verify()                 -> what the registry claims vs what is on disk
 *
 * Nothing is invented: build_system, language, source files, ROM and tests are read from disk. The capability
 * lists come from ds/docs/ENGINES.md and are marked source:'docs' so nobody mistakes them for machine-proven facts.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const E = {};
    /* capability notes taken from ds/docs/ENGINES.md (declared, not tested here) */
    const CAPS = {
        side2d: ['platformer', 'cutscenes', 'banner', 'touch', 'level editor data'],
        arcade: ['minigames', 'scene router (SCNS)', 'music sequencer', 'coloring', 'maze'],
        puzzle: ['match-3', 'bracelet'],
        fight: ['fighting', 'wrestling (old 4-move engine)'],
        wrestling: ['3D ring', 'pins', 'ropes', 'finishers', 'match types', 'face painter'],
        wrestling64: ['AKI-inspired N64 match core', 'spirit meter', 'reversals', 'limb damage', '8 match types', '24-move table'],
        skate3d: ['3D skating', 'grinds', 'manuals', 'audio'],
        world3d: ['3D sandbox', 'warfare', 'wasteland'],
        bracelet: ['life sim', 'beads', 'customers', '28 days'],
        friendship: ['3D town', 'life sim', 'jewelry bench', '8 districts', '52 people', 'chapters and endings', 'data-driven from the Bracelet tab'],
        godsim: ['12 stages', 'upgrades', 'traits'],
        sigil: ['drum machine', 'bass', 'sampler', 'mixtape', 'tape deck'],
        basketball: ['2-on-2 (PC)', 'data block'],
        kart: ['Mode 7 racing', 'rivals', 'weapons'],
        w3soft: ['software 3D', 'store', 'shooter'],
        gb_moonlight: ['GB/GBC farm RPG'],
        monrpg: ['monster collection RPG', '151 species', '8 towns / 16 routes', 'gates and key items', 'turn battles', 'GBC/GBA/DS/N64/PSX'],
        mini: ['platformer/rpg mini engine', 'GB/GBC/NES/GBA/N64/PSX', 'sound driver', 'cutscenes']
    };
    const DIRS = [
        { id: 'ds/side2d', dir: 'ds/engine/side2d', platform: 'nds', type: 'platformer' },
        { id: 'ds/arcade', dir: 'ds/engine/arcade', platform: 'nds', type: 'arcade/minigames' },
        { id: 'ds/puzzle', dir: 'ds/engine/puzzle', platform: 'nds', type: 'puzzle' },
        { id: 'ds/fight', dir: 'ds/engine/fight', platform: 'nds', type: 'fighting' },
        { id: 'ds/wrestling', dir: 'ds/engine/wrestling', platform: 'nds', type: 'wrestling' },
        { id: 'n64/wrestling64', dir: 'ds/engine/wrestling64', platform: 'n64', type: 'wrestling' },
        { id: 'ds/skate3d', dir: 'ds/engine/skate3d', platform: 'nds', type: 'skating' },
        { id: 'ds/world3d', dir: 'ds/engine/world3d', platform: 'nds', type: '3d worlds' },
        { id: 'ds/bracelet', dir: 'ds/engine/bracelet', platform: 'nds', type: 'life sim' },
        { id: 'ds/friendship', dir: 'ds/engine/friendship', platform: 'nds', type: 'open world life sim' },
        { id: 'ds/godsim', dir: 'ds/engine/godsim', platform: 'nds', type: 'god sim' },
        { id: 'ds/sigil', dir: 'ds/engine/sigil', platform: 'nds', type: 'music' },
        { id: 'ds/basketball', dir: 'ds/engine/basketball', platform: 'nds', type: 'sports' },
        { id: 'ds/w3soft', dir: 'ds/engine/w3soft', platform: 'nds+n64+psx', type: 'software 3d' },
        { id: 'ds/gb_moonlight', dir: 'ds/engine/gb_moonlight', platform: 'gbc', type: 'farm rpg' },
        { id: 'ds/monrpg', dir: 'ds/engine/monrpg', platform: 'gbc+gba+nds+n64+psx', type: 'monster collection rpg' },
        { id: 'snes/side2d', dir: 'snes/side2d', platform: 'snes', type: 'platformer' },
        { id: 'snes/kart', dir: 'snes/kart', platform: 'snes', type: 'racing' },
        { id: 'snes/basket', dir: 'snes/basket', platform: 'snes', type: 'sports' },
        { id: 'mini', dir: 'mini', platform: 'gb/gbc/nes/gba/n64/psx', type: '2d mini engine' }
    ];
    const repoRoot = () => node('path').resolve(__dirname, '..', '..');
    const node = n => { if (!isNode) throw new Error('The engine registry reads the repository, so it needs node/desktop.'); return require(n); };
    const walk = (dir, skip) => { const fs = node('fs'), path = node('path'), out = [];
        const rec = d => { let list = []; try { list = fs.readdirSync(d, { withFileTypes: true }); } catch (e) { return; }
            for (const e of list) { if (skip && skip.test(e.name)) continue; const f = path.join(d, e.name); if (e.isDirectory()) rec(f); else out.push(f); } };
        rec(dir); return out; };
    E.list = () => {
        const fs = node('fs'), path = node('path'), R = repoRoot(), out = [];
        for (const d of DIRS) {
            const dir = path.join(R, d.dir); if (!fs.existsSync(dir)) continue;
            const mk = path.join(dir, 'Makefile'), mkTxt = fs.existsSync(mk) ? fs.readFileSync(mk, 'utf8') : '';
            const grab = k => { const m = mkTxt.match(new RegExp('^\\s*' + k + '\\s*:?=\\s*(.+)$', 'm')); return m ? m[1].trim() : ''; };
            const sources = walk(dir, /^(build|\.git|node_modules)$/).filter(f => /\.(c|cpp|h|s|inc)$/i.test(f));
            const roms = walk(dir, /^(build|source|data|include)$/).filter(f => /\.(nds|sfc|gb|gba|z64|exe)$/i.test(f));
            const lic = ['COPYING', 'LICENSE', 'LICENSE.txt'].map(n => path.join(dir, n)).find(f => fs.existsSync(f)) || (fs.existsSync(path.join(R, 'ds/engine/arm7/COPYING')) && d.platform === 'nds' ? path.join(R, 'ds/engine/arm7/COPYING') : null);
            const tests = (() => { try { const tf = walk(path.join(R, 'ds/tests'), /^$/).concat(walk(path.join(R, d.platform === 'snes' ? 'snes/tests' : 'mini/tools'), /^(build|\.git)$/)); const needle = new RegExp(d.id.split('/').pop().replace(/[^a-z0-9]/gi, '.'), 'i'); return tf.filter(f => needle.test(path.basename(f))).map(f => path.relative(R, f)).slice(0, 6); } catch (e) { return []; } })();
            out.push({
                engine_id: d.id, name: (grab('NAME') || d.id.split('/').pop()) + ' (' + d.type + ')', version: '1.0.0',
                platform: d.platform, engine_type: d.type,
                language: [/\.cpp$/i.test(sources.join(' ')) ? 'C++' : null, sources.some(f => /\.c$/i.test(f)) ? 'C' : null, sources.some(f => /\.s$/i.test(f)) ? 'assembly' : null].filter(Boolean),
                build_system: /rom_arm9\/Makefile/.test(mkTxt) ? 'BlocksDS' : (mkTxt ? 'make' : 'none found'),
                build_env: /BLOCKSDS/.test(mkTxt) ? 'BLOCKSDS=/opt/blocksds/core' : (grab('DEVKITARM') || ''),
                rom: roms.length ? path.relative(R, roms[0]) : null, rom_count: roms.length,
                source_files: sources.length, source_dir: d.dir,
                arm7: grab('ARM7ELF') || null, ndstool_args: grab('NDSTOOL_ARGS') || null,
                capabilities: (CAPS[d.id.split('/').pop()] || CAPS[d.id.replace(/^ds\//, '')] || ['unknown']),
                capability_source: 'docs/ENGINES.md (declared, not machine-verified)',
                ai_support: {
                    documentation: true, editable_code: sources.length > 0, editable_assets: fs.existsSync(path.join(dir, 'data')),
                    automated_tests: tests.length > 0, tests
                },
                license: lic ? { file: path.relative(R, lic), note: 'see the file; the kit ships engine code as part of the Developer Kit' } : { file: null, note: 'no licence file found in this engine directory' },
                note: 'ROM engines are DATA-DRIVEN: the studio patches a data block into this prebuilt ROM. Rebuilding it needs ' + (/BLOCKSDS/.test(mkTxt) ? 'BlocksDS' : 'the documented toolchain') + '.'
            });
        }
        return out;
    };
    E.get = id => E.list().find(m => m.engine_id === String(id)) || null;
    E.capabilities = id => { const m = E.get(id); return m ? m.capabilities.slice() : []; };
    E.byPlatform = p => E.list().filter(m => String(m.platform).split('+').some(x => x.trim() === p));
    E.search = q => { const t = String(q || '').toLowerCase(); return E.list().filter(m => (m.engine_id + ' ' + m.name + ' ' + m.capabilities.join(' ') + ' ' + m.engine_type).toLowerCase().includes(t)); };
    /* what the registry says versus what is really there */
    E.verify = () => {
        const fs = node('fs'), path = node('path'), R = repoRoot(), problems = [];
        for (const m of E.list()) {
            if (!m.source_files) problems.push(m.engine_id + ': no source files found in ' + m.source_dir);
            if (!m.rom) problems.push(m.engine_id + ': no ROM artefact in the repository (a fork still builds if the toolchain is installed).');
            if (m.rom && !fs.existsSync(path.join(R, m.rom))) problems.push(m.engine_id + ': manifest points at a missing ROM ' + m.rom);
            if (m.build_system === 'BlocksDS' && !fs.existsSync('/opt/blocksds/core')) problems.push(m.engine_id + ': needs BlocksDS at /opt/blocksds/core to rebuild (not installed on this computer).');
        }
        return { ok: problems.length === 0, engines: E.list().length, problems };
    };
    /* fork: copy sources + data + Makefile + licence, never build output or ROMs */
    E.fork = (id, destDir, opts) => {
        const fs = node('fs'), path = node('path'), R = repoRoot(), m = E.get(id);
        if (!m) return { ok: false, msg: 'There is no engine called ' + id + '. Try NREngines.list().' };
        const src = path.join(R, m.source_dir), dest = path.resolve(String(destDir || '').replace(/^~(?=$|[\\/])/, require('os').homedir()));
        if (!dest) return { ok: false, msg: 'fork needs a destination folder.' };
        if (fs.existsSync(dest) && fs.readdirSync(dest).length) return { ok: false, msg: dest + ' already has files in it; pick an empty folder.' };
        const skip = /^(\.git|build|node_modules)$/;
        let files = 0;
        const copy = (d, to) => { fs.mkdirSync(to, { recursive: true });
            for (const e of fs.readdirSync(d, { withFileTypes: true })) {
                if (skip.test(e.name)) continue;
                const f = path.join(d, e.name), t = path.join(to, e.name);
                if (e.isDirectory()) { copy(f, t); continue; }
                if (/\.(o|elf|map|nds|sfc|sym|noi|z64|exe)$/i.test(e.name) && !(opts && opts.withArtifacts)) continue;
                fs.copyFileSync(f, t); files++;
            } };
        copy(src, dest);
        fs.writeFileSync(path.join(dest, 'ENGINE.json'), JSON.stringify(Object.assign({}, m, { forked_from: m.engine_id, forked_at: new Date().toISOString() }), null, 2));
        return { ok: true, msg: 'Forked ' + id + ' into ' + dest + ' (' + files + ' files). ENGINE.json holds the manifest.', dir: dest, files };
    };
    E.doc = id => {
        const m = E.get(id); if (!m) return null;
        return ['# ' + m.name, '', 'Engine id: `' + m.engine_id + '`  Platform: ' + m.platform + '  Type: ' + m.engine_type,
            'Build: ' + m.build_system + (m.build_env ? ' (' + m.build_env + ')' : ''), 'Language: ' + m.language.join(', ') + '  Sources: ' + m.source_files,
            'ROM: ' + (m.rom || 'not built in this repository'),
            'Capabilities: ' + m.capabilities.join(', ') + '  [' + m.capability_source + ']',
            'Tests: ' + (m.ai_support.tests.join(', ') || 'none found'),
            'Licence: ' + (m.license.file || 'none found'),
            '', m.note].join('\n');
    };
    /* In the page the Engines tab already owns the global NREngines (engine packs and overrides), so the manifest
       library is published as NREngineIndex there; node still gets it as the module. */
    if (typeof module !== 'undefined') module.exports = E; else root.NREngineIndex = E;
})(typeof window !== 'undefined' ? window : globalThis);
