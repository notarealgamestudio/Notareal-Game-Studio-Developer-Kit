/* nrpackfile.js - asset and recipe pack files (WP-6.2): export parts of one project to a .nrpack JSON file and import it into another.
 *   NRPackFile.exportPack(project, {name, author, licence:{id,text,commercial}, parts:['sprites','tileset','assets','songs','recipes']}) -> pack
 *   NRPackFile.check(pack) -> {ok, problems}          NRPackFile.importPack(project, pack, {allowNoLicence}) -> {ok, added, renamed, problems}
 * A pack always carries licence metadata (id + text + whether commercial use is allowed); an import without one is refused unless the owner
 * says so. Imported things keep their data; a name that already exists in the target is renamed (name_2) so nothing is overwritten, and every
 * import is recorded in project.packs (name, author, licence, what came in) so the credits and licence notice list stays honest. */
(function (root) {
    'use strict';
    const K = {}, FORMAT = 'NRPACK1';
    const PARTS = { sprites: 'obj', tileset: 'obj', assets: 'obj', songs: 'list', recipes: 'list' };
    const clone = v => JSON.parse(JSON.stringify(v === undefined ? null : v));
    K.PARTS = Object.keys(PARTS);
    K.exportPack = (P, o) => {
        o = o || {}; const parts = (o.parts && o.parts.length ? o.parts : K.PARTS).filter(p => PARTS[p]);
        const lic = o.licence || {}, pack = { format: FORMAT, name: String(o.name || 'pack').slice(0, 40), author: String(o.author || '').slice(0, 40), made: o.made || 0,
            licence: { id: String(lic.id || ''), text: String(lic.text || '').slice(0, 400), commercial: lic.commercial === undefined ? null : !!lic.commercial }, parts: {} };
        for (const p of parts) if (P[p] !== undefined && P[p] !== null) {
            const v = P[p]; if (PARTS[p] === 'list' ? (Array.isArray(v) && v.length) : (typeof v === 'object' && Object.keys(v).length)) pack.parts[p] = clone(v);
        }
        return pack;
    };
    K.check = pack => {
        const problems = [];
        if (!pack || pack.format !== FORMAT) problems.push('not a ' + FORMAT + ' pack');
        else {
            if (!pack.name) problems.push('pack has no name');
            if (!pack.licence || !pack.licence.id) problems.push('pack has no licence id');
            if (pack.licence && pack.licence.commercial === null) problems.push('pack does not say if commercial use is allowed');
            if (!pack.parts || !Object.keys(pack.parts).length) problems.push('pack is empty');
            for (const p of Object.keys(pack.parts || {})) if (!PARTS[p]) problems.push('unknown part ' + p);
        }
        return { ok: problems.length === 0, problems };
    };
    const fresh = (name, taken) => { if (!taken.has(name)) return name; let i = 2; while (taken.has(name + '_' + i)) i++; return name + '_' + i; };
    K.importPack = (P, pack, o) => {
        o = o || {}; const c = K.check(pack);
        const fatal = c.problems.filter(x => !(o.allowNoLicence && /licence|commercial/.test(x)));
        if (fatal.length) return { ok: false, added: 0, renamed: [], problems: fatal };
        let added = 0; const renamed = [];
        for (const p of Object.keys(pack.parts)) {
            const v = clone(pack.parts[p]);
            if (PARTS[p] === 'obj') {
                P[p] = P[p] || {}; const taken = new Set(Object.keys(P[p]));
                for (const k of Object.keys(v)) { const n = fresh(k, taken); taken.add(n); if (n !== k) renamed.push(p + ':' + k + '->' + n); P[p][n] = v[k]; added++; }
            } else {
                P[p] = P[p] || []; const taken = new Set(P[p].map(x => x && x.name).filter(Boolean));
                for (const it of v) { if (it && it.name) { const n = fresh(it.name, taken); taken.add(n); if (n !== it.name) { renamed.push(p + ':' + it.name + '->' + n); it.name = n; } } P[p].push(it); added++; }
            }
        }
        P.packs = P.packs || [];
        P.packs.push({ name: pack.name, author: pack.author, licence: pack.licence, parts: Object.keys(pack.parts), added });
        return { ok: true, added, renamed, problems: c.problems };
    };
    K.notices = P => (P.packs || []).map(k => k.name + (k.author ? ' by ' + k.author : '') + ' - ' + (k.licence && k.licence.id || 'no licence'));
    if (typeof module !== 'undefined' && module.exports) module.exports = K; else root.NRPackFile = K;
})(typeof window !== 'undefined' ? window : globalThis);
