/* nrwizard.js - WP-2.1: the logic behind the New Game Wizard (the screen is editor/editor_wizard.js).
 *   NRWizard.suggest(idea, n)           -> [{id, name, family, about, score}] game types that fit a plain-language idea
 *   NRWizard.platformsFor(genre)        -> [{id, name, dedicated, kit}] platforms that can build that type (dedicated = it has its own engine there)
 *   NRWizard.recommend(genre, idea)     -> {platform, why, alternatives:[ids]} the "help me choose" answer, with a reason
 *   NRWizard.report(genre, platform)    -> {platform, engine, screen, colours, spriteLimit, audio, memory, features:[{label,status}], limits:[...], warnings:[...]}   shown BEFORE anything is created
 *   NRWizard.starts(genre, platform)    -> which starting points exist: blank / template / sample (+ why not)
 * It only reads the studio's own data (templates, platform profiles, engine kits, the plan), so the answer always matches what the studio can build. */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const L = (n, g) => isNode ? require('./' + n + '.js') : root[g];
    const Tpl = () => L('nrtemplates', 'NRTemplates'), Fit = () => L('nrfit', 'NRFit'), Plat = () => L('nrplatforms', 'NRPlatforms'), Kit = () => L('nrenginekit', 'NREngineKit'), Plan = () => L('nrplan', 'NRPlan');
    const W = {};
    const STOP = new Set('a an the and or of to for in on with my me i want make game games like that is it be can you your about some something where who what'.split(' '));
    const words = s => String(s || '').toLowerCase().replace(/[^a-z0-9 ]+/g, ' ').split(/\s+/).filter(w => w.length > 2 && !STOP.has(w));
    /* a few plain words people use that the type names do not contain */
    const SYN = { jump: 'platformer', jumping: 'platformer', mario: 'platformer', run: 'runner', cars: 'race', car: 'race', kart: 'race', driving: 'race', racing: 'race', zombies: 'survival', zombie: 'survival', shoot: 'fps', shooter: 'fps', gun: 'fps', guns: 'fps', fight: 'fighting', punch: 'fighting', wrestle: 'wrestling', pokemon: 'rpg', monsters: 'rpg', quest: 'rpg', story: 'adventure', farm: 'farm', farming: 'farm', puzzle: 'puzzle', blocks: 'falling', tetris: 'falling', skate: 'skate', skateboard: 'skate', basketball: 'basketball', baseball: 'baseball', music: 'music', rhythm: 'music', draw: 'paint', coloring: 'paint', shop: 'store3d', store: 'store3d', life: 'life3d', god: 'godsim', explore: 'open', world: 'open', war: 'military', space: 'gradius', spaceship: 'gradius' };
    W.suggest = (idea, n) => {
        const ws = words(idea); if (!ws.length) return [];
        const syn = ws.map(w => SYN[w]).filter(Boolean);
        return Tpl().all().map(t => {
            const hay = words([t.id.replace(/_/g, ' '), t.name, t.family, t.kind, t.about].join(' ')), name = words(t.name + ' ' + t.id.replace(/_/g, ' '));
            let s = 0; for (const w of ws) { if (name.includes(w)) s += 4; else if (hay.includes(w)) s += 1; }
            for (const w of syn) if (t.kind === w || t.id === w || t.engine === w || name.includes(w)) s += 5;
            return { id: t.id, name: t.name, family: t.family, about: t.about, score: s };
        }).filter(x => x.score > 0).sort((a, b) => b.score - a.score).slice(0, n || 3);
    };
    const DEFAULT_ORDER = ['ds', 'pc', 'snes', 'gba', 'gbc', 'n64', 'psx', 'nes', 'gb'];
    W.platformsFor = genre => {
        const F = Fit(), P = Plat(), K = Kit(), t = Tpl().get(genre);
        return F.consolesFor(genre).slice().sort((a, b) => DEFAULT_ORDER.indexOf(a) - DEFAULT_ORDER.indexOf(b)).map(id => {
            const prof = P.get(id) || {}, kit = (K.KITS || []).find(k => k.console === id && t && (k.engine === t.engine || k.genre === t.kind || k.genre === genre)) || null;
            return { id, name: prof.name || id.toUpperCase(), dedicated: !!kit, kit: kit ? kit.id : null };
        });
    };
    const RETRO = { nes: /\bnes\b|8.?bit|famicom/, snes: /\bsnes\b|16.?bit|super nintendo/, gb: /game ?boy(?! (color|advance))|\bgb\b/, gbc: /game ?boy color|\bgbc\b/, gba: /\bgba\b|advance/, n64: /\bn64\b|nintendo 64/, psx: /playstation|\bpsx\b|\bps1\b/, ds: /\bnds\b|nintendo ds|\bds\b/, pc: /\bpc\b|windows|computer|steam/ };
    W.recommend = (genre, idea) => {
        const pf = W.platformsFor(genre); if (!pf.length) return { platform: null, why: 'No platform can build this type yet.', alternatives: [] };
        const said = Object.keys(RETRO).filter(k => RETRO[k].test(String(idea || '').toLowerCase()) && pf.some(p => p.id === k));
        let pick, why;
        if (said.length) { pick = said[0]; why = 'You named ' + (Plat().get(pick) || {}).name + ' and it can build this type.'; }
        else { const d = pf.find(p => p.dedicated) || pf[0]; pick = d.id; why = d.dedicated ? 'The ' + d.name + ' has its own engine for this type, so it plays and exports like the real thing.' : 'The ' + d.name + ' is the first console that can build this type; it uses a general engine, so expect fewer special features.'; }
        return { platform: pick, why, alternatives: pf.map(p => p.id).filter(i => i !== pick) };
    };
    W.report = (genre, platform) => {
        const P = Plat().get(platform) || {}, t = Tpl().get(genre), pf = W.platformsFor(genre).find(p => p.id === platform), K = Kit(), kit = pf && pf.kit ? K.get(pf.kit) : null;
        const features = []; if (kit) { try { for (const c of Plan().capsFor(kit)) features.push({ label: c.label, status: 'engine' }); } catch (e) { } }
        const warnings = [];
        if (!pf) warnings.push('This platform cannot build "' + (t && t.name) + '" yet; pick another or the studio makes the nearest supported version.');
        else if (!pf.dedicated) warnings.push('There is no engine made only for this game type on ' + P.name + '; it is built on the general ' + P.name + ' engine, so type-specific features may be missing.');
        if (['n64', 'psx'].includes(platform)) warnings.push('3D on ' + P.name + ' is drawn by the software engine: keep characters and worlds inside the box budget (the character builder shows it).');
        if (platform === 'nes' || platform === 'gb') warnings.push('Very small screen and colour limits: ' + ((P.fit || {}).colors || '?') + ' colours per sprite palette.');
        return { platform, name: P.name, engine: kit ? kit.name : null, screen: P.screen || null, colours: (P.fit || {}).colors || null, spriteLimit: (P.fit || {}).maxSprite || null, audio: P.audio || null, memory: P.memory || null, save: P.save || null, features, limits: (P.hard_limits || []).slice(0, 4), warnings };
    };
    W.starts = (genre, platform) => {
        const pf = W.platformsFor(genre).find(p => p.id === platform), out = [{ id: 'blank', label: 'Blank', about: 'One empty level and a hero. You build everything.', ok: true }, { id: 'template', label: 'Generated starter', about: 'Three playable levels made for this type, ready to change.', ok: true }];
        out.push({ id: 'sample', label: 'Finished sample', about: 'The studio\'s own complete game for this engine: title, play, ending, music.', ok: !!(pf && pf.kit), why: pf && pf.kit ? '' : 'No finished sample for this type on this platform.' });
        return out;
    };
    if (isNode) module.exports = W; else root.NRWizard = W;
})(typeof window !== 'undefined' ? window : globalThis);
