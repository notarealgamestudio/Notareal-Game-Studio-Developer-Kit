#!/usr/bin/env node
/* build_soprano.js - build the Tony Soprano Pro Skater (Glorified Crew) skate game for both consoles the studio
 * ships it on, without opening the editor. It is the same path the Build & export buttons take:
 *   kit/nrkit.buildDSSkate -> NRGDATA1 block (SKCF park/run, SKLV four-level campaign, SKCH coach, SKLM landmarks)
 *   NRKit.patchROM into the engine/skate3d template (.nds) and the engine/skate64 template (.z64)
 *   NRKit.patchBanner for the DS menu title
 * Both ROMs are verified with NRVerify before they are written.
 *
 *   node tools/build_soprano.js [--out dir] [--title "TITLE"]
 */
const fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..');
const K = require('../kit/nrenginekit.js'), NR = require('../kit/nrkit.js'), V = require('../kit/nrverify.js'), R = require('./n64romid.js');

const arg = (name, dflt) => { const i = process.argv.indexOf('--' + name); return i > 0 && process.argv[i + 1] ? process.argv[i + 1] : dflt; };
const outDir = arg('out', path.join(root, 'artifacts', 'tony_soprano_pro_skater'));
const title = arg('title', 'TONY SOPRANO PRO SKATER');

/* the project: the studio's skate starter, switched to the four-level Glorified Crew campaign with the combo coach */
const P = K.start('ds_skate3d', { seed: 4 });
P.meta.title = 'Tony Soprano Pro Skater';
P.arcade.cfg.title = title;
P.arcade.cfg.campaign = 'glorified';
P.arcade.cfg.coachOn = true;
if (!Array.isArray(P.cast) || !P.cast.length) P.cast = [NR.CAST_NEW(0)];
/* Soundtrack: the nine full songs the game shipped with - intro, menu and seven level songs - live in
 * tools/tony_soundtrack.musc (the MUSC song data the older ROM builds carried, minus the bass-only Primus song the owner
 * said was supposed to be taken out). The owner asked for the original music back after six composed songs replaced it,
 * so the builder attaches that file. NRMidi.stripBare drops any bare stem (drums only, or one instrument alone) from
 * every music source. A --music folder of MIDI files still wins when it is present, and the editor's own songs (the
 * Music tab) still reach the ROM through buildDSSkate. */
const musicDir = arg('music', path.join(__dirname, '..', 'examples', 'tony_music'));
const originalMusic = path.join(__dirname, 'tony_soundtrack.musc');
const built = NR.buildDSSkate(P, { campaign: true, music: false });   /* the N64 engine has no music player: do not waste its data block */
/* the DS build carries five more levels built in code by the DS engine - the mall and the four unlockable levels (Penitentiary,
   Mountain Trail, Movie Theater, Leather and Lace); the N64 build keeps the four neighbourhoods */
const builtDS = NR.buildDSSkate(P, { campaign: true, levels: NR.skateLevels(P).concat([NR.SKATE_MALL], NR.SKATE_UNLOCK_LEVELS) });
/* the shared asset library (ASET): skyline, ground and wall textures. The editor attaches these on export (withAssets); the headless builder
   skipped it, so the DS ROM drew a flat gradient sky and a plain green plane. North Caldwell uses the Downtown pack's textures with a lawn-green sky-to-haze and brick. */
const NRP = require('../kit/nrpacks.js'), NRA = require('../kit/nrassets.js');
const pack = JSON.parse(JSON.stringify(NRP.get3d('downtown')));
const tx = NRP.textures3d(pack), img = t => ({ w: t.w, h: t.h, data: t.pixels });
let blockDS = NRA.attach(builtDS.block, NRA.payload({ sky: img(tx.sky), land: img(tx.land), wall: img(tx.wall) }, 'ds'));
/* Extra songs the owner added for Tony Soprano: MIDI files in tools/tony_extra_music (the .gm.mid.rtx uploads keep
 * their names). They are appended to the nine-song soundtrack, so the level playlist carries all of them.
 * The 64 KB data block is shared with the levels and textures, so the new songs are thinned to what is left. */
const extraMusicDir = path.join(__dirname, 'tony_extra_music');
if (!fs.existsSync(musicDir)) {
    if (fs.existsSync(originalMusic)) {
        const NRM = require('../kit/nrmidi.js');
        const base = NRM.stripBare(new Uint8Array(fs.readFileSync(originalMusic)));
        const sec = base.section;
        const extraNames = fs.existsSync(extraMusicDir) ? fs.readdirSync(extraMusicDir).filter(n => /\.(mid|midi|rtx)$/i.test(n)).sort() : [];
        let note = 'original soundtrack, ' + sec.length + ' B, ' + sec[0] + ' songs';
        if (base.dropped.length) note += ' (dropped bare song ' + base.dropped.join(',') + ')';
        if (extraNames.length) {
            const files = extraNames.map(n => new Uint8Array(fs.readFileSync(path.join(extraMusicDir, n))));
            let fit = false;
            for (let total = 7600; total >= 4000; total -= 100) {
                const ext = NRM.stripBare(NRM.extend(sec, files, { total, maxSec: 150 }));
                const cand = NRA.attach(blockDS, ext.section, 'MUSC');
                if (cand.length <= 65536) {
                    blockDS = cand; fit = true;
                    note = 'original soundtrack + ' + extraNames.length + ' new songs (' + extraNames.join(', ') + '), ' + total + ' B budget';
                    if (ext.dropped.length) note += ' (dropped bare song ' + ext.dropped.join(',') + ')';
                    break;
                }
            }
            if (!fit) { blockDS = NRA.attach(blockDS, sec, 'MUSC'); note = 'original soundtrack only - no room for the new songs'; }
        } else blockDS = NRA.attach(blockDS, sec, 'MUSC');
        console.log('  music: ' + note + ', ' + blockDS.length + '/65536 data');
    } else console.log('  music: skipped - missing ' + originalMusic);
}
const block = built.block;
/* Music: MIDI files in --music <dir> become the game's MUSC section (DS only). Order: intro + press-start screen, menu, then the level songs.
 * Files are matched by name: intro*.mid, menu*.mid, level1*.mid ... level9*.mid (level1 and level2 are required; each further level file adds a song).
 * In the game, level n starts on level(n); when a song ends the next level song plays (a THPS-style soundtrack), so every song is heard. The folder is git-ignored: the MIDIs are not ours to commit. */
if (fs.existsSync(musicDir)) {
    const names = fs.readdirSync(musicDir), pick = k => names.find(n => n.toLowerCase().startsWith(k) && /\.midi?$/i.test(n)), want = ['intro', 'menu', 'level1', 'level2', 'level3', 'level4', 'level5', 'level6', 'level7', 'level8', 'level9'].map(pick).filter(Boolean);
    if (want.length >= 4 && pick('intro') && pick('menu') && pick('level1') && pick('level2')) {
        const NRM = require('../kit/nrmidi.js'), files = want.map(n => new Uint8Array(fs.readFileSync(path.join(musicDir, n))));
        const per = Math.min(13000, Math.floor((64000 - blockDS.length - 64) / files.length));      /* the whole data block is 64 KB: share what the park/assets leave */
        /* short songs whole, long ones share the rest; songs are thinned below their budget, so grow the pot until the block is nearly full */
        let pot = 64000 - blockDS.length - 64 - files.length * 12, budgets, withMusic;
        for (let k = 0; k < 6; k++) {
            const b = NRM.fitBudgets(files, pot, 150), stripped = NRM.stripBare(NRM.musc(files, { perSong: per, budgets: b, maxSec: 150 })), m = NRA.attach(blockDS, stripped.section, 'MUSC');
            if (m.length > 64000) break;
            budgets = b; withMusic = m; if (64000 - m.length < 600) break; pot += 64000 - m.length - 300;
        }
        blockDS = withMusic;
        console.log('  music: ' + want.map((n, i) => n + ' ' + budgets[i]).join(', ') + '  (data ' + blockDS.length + '/65536)');
    } else console.log('  music: skipped - need intro*, menu*, level1*, level2* .mid in ' + musicDir);
}

const checks = [];
function build(name, template, ext, banner, blk) {
    const tpl = path.join(root, template);
    if (!fs.existsSync(tpl)) throw new Error('missing engine template ' + tpl);
    const patched = NR.patchROM(new Uint8Array(fs.readFileSync(tpl)), blk || block);
    let rom = patched.rom;
    if (banner) rom = NR.patchBanner(rom, { title: banner });
    /* the N64 cartridge header: a real title, product code and revision instead of the linker's placeholder */
    if (ext === 'z64') {
        rom = R.patch(rom, { title: 'TONY SOPRANO PRO SKAT', code: 'TSPE', revision: 1 });
        const h = R.read(rom);
        if (!h.ok) throw new Error('the N64 header does not read back: ' + h.problems.join('; '));
    }
    const file = path.join(outDir, name + '.' + ext);
    fs.mkdirSync(outDir, { recursive: true });
    fs.writeFileSync(file, rom);
    const v = V && V.rom ? V.rom(rom, { console: ext === 'nds' ? 'nds' : 'n64' }) : null;
    checks.push({ file, size: rom.length, used: patched.used, capacity: patched.capacity, verify: v });
    return { file, rom, v };
}

const ds = build('glorified_crew', process.env.NR_SKATE_TPL || 'engine/skate3d/nr_skate3d.nds', 'nds', 'TONY SOPRANO\nPRO SKATER\nGLORIFIED CREW', blockDS);
const n64 = build('glorified_crew', 'engine/skate64/nr_skate64_n64.z64', 'z64', null);

for (const c of checks) {
    const v = c.verify || {};
    console.log(path.relative(root, c.file) + '  ' + c.size + ' bytes  data ' + c.used + '/' + c.capacity);
    console.log('  verify: ' + (v.ok === false ? 'FAILED ' + (v.why || '') : 'ok') + (v.sections && v.sections.length ? '  sections ' + v.sections.map(s => s.id).join(',') : ''));
    if (v.ok === false) process.exitCode = 1;
}
if (built.warnings && built.warnings.length) console.log('warnings: ' + built.warnings.join(' '));
