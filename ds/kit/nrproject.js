/* nrproject.js - project schema: validate(P) and migrate(P).
   The editor's project JSON stays the single source of truth (format 'notareal-project', version 2). This module adds a
   small `nr` block (schema number, engine id, target platforms, build record slot) and checks the shape. It never
   removes or renames a key the editor saves. See docs/adr/0001-project-format.md.
   validate(P) -> { ok, errors:[...], warnings:[...] }      migrate(P, lib) -> list of what was added (also runs NRTemplates.migrate) */
(function (root) {
    'use strict';
    const S = {}, node = typeof require === 'function' && typeof module !== 'undefined';
    S.SCHEMA = 1; S.FORMAT = 'notareal-project'; S.VERSION = 2;
    S.CONSOLES = ['ds', 'n64', 'psx', 'snes', 'gb', 'gbc', 'gba', 'nes', 'pc', 'xbox'];
    const isObj = v => v && typeof v === 'object' && !Array.isArray(v);
    S.engineId = P => P.miniMode ? 'mini/' + P.miniMode : P.preset || (P.arcade && P.arcade.mode ? 'arcade/' + P.arcade.mode : null) || P.genre || 'unknown';
    S.validate = P => {
        const errors = [], warnings = [], e = m => errors.push(m), w = m => warnings.push(m);
        if (!isObj(P)) return { ok: false, errors: ['project is not an object'], warnings };
        if (P.format !== S.FORMAT) e('format is "' + P.format + '", expected "' + S.FORMAT + '"');
        if (typeof P.version !== 'number') e('version is missing or not a number'); else if (P.version > S.VERSION) w('project version ' + P.version + ' is newer than this studio (' + S.VERSION + ')');
        if (P.console !== undefined && !S.CONSOLES.includes(P.console)) w('unknown console "' + P.console + '"');
        if (!isObj(P.meta)) e('meta block is missing'); else if (!P.meta.title || typeof P.meta.title !== 'string') w('meta.title is empty');
        if (P.levels !== undefined) {
            if (!Array.isArray(P.levels)) e('levels is not a list');
            else P.levels.forEach((L, i) => {
                if (!isObj(L)) return e('levels[' + i + '] is not an object');
                if (Array.isArray(L.map) && Number.isInteger(L.w) && Number.isInteger(L.h) && L.map.length !== L.w * L.h) e('levels[' + i + '] map has ' + L.map.length + ' cells, expected ' + L.w * L.h);
                if (L.objects !== undefined && !Array.isArray(L.objects)) e('levels[' + i + '].objects is not a list');
            });
        }
        if (P.sprites !== undefined && !isObj(P.sprites)) e('sprites is not an object');
        if (P.songs !== undefined && !Array.isArray(P.songs)) e('songs is not a list');
        if (P.nr !== undefined) { if (!isObj(P.nr)) e('nr block is not an object'); else if (typeof P.nr.schema !== 'number') e('nr.schema is missing'); else if (P.nr.schema > S.SCHEMA) w('nr.schema ' + P.nr.schema + ' is newer than this studio'); }
        return { ok: !errors.length, errors, warnings };
    };
    S.migrate = (P, lib) => {
        const done = [];
        if (!isObj(P) || P.format !== S.FORMAT) return done;
        const NT = node ? require('./nrtemplates.js') : root.NRTemplates;
        if (NT && NT.migrate) NT.migrate(P, lib).forEach(x => done.push(x));
        if (typeof P.version === 'number' && P.version < S.VERSION) P.version = S.VERSION;
        if (!isObj(P.nr)) { P.nr = { schema: S.SCHEMA }; done.push('project block'); }
        const N = P.nr;
        if (!N.engine) { N.engine = { id: S.engineId(P) }; done.push('engine id'); }
        if (!Array.isArray(N.targets)) { N.targets = P.console ? [P.console] : []; done.push('target platforms'); }
        if (N.build === undefined) N.build = null;      // filled by the exporter: tool versions, hash (WP-3.2)
        if (N.schema < S.SCHEMA) N.schema = S.SCHEMA;
        return done;
    };
    if (typeof module !== 'undefined') module.exports = S; else root.NRProject = S;
})(typeof window !== 'undefined' ? window : globalThis);
