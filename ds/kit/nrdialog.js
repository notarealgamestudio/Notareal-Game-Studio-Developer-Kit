/* nrdialog.js - branching dialogue for every engine (WP-5.2).
 *
 * A dialogue is written as plain text and compiled to a small binary blob (NRDG) that any console's game reads with
 * engine/common/nrdialog.h. No code is needed to write one.
 *
 *   @start                      a node. The first node is where a conversation begins; other conversations use their own @name.
 *   KEEPER: Welcome to the store!    a line of speech (SPEAKER: text). Several lines in a row become separate nodes.
 *   ? Buy seeds -> shop         a choice (up to 3 per node). "-> end" or no arrow ends the talk.
 *   ? Ask about the Holler -> holler [if met]      shown only when flag "met" is set
 *   [set met]                   sets a flag when the node is reached (up to 32 flags)
 *   [do shop]                   asks the game to do something when the node is reached (open the shop, give an item...): the game names its actions
 *   -> shop                     go to another node after the line (default: the next node; "-> end" stops)
 *
 *   D.parse(src)   -> { nodes, flags, errors, warnings }
 *   D.compile(src) -> { ok, bytes (Uint8Array), entries {name: node index}, flags {name: bit}, errors, warnings, header (C text) }
 *   D.transcript(bytes, choices, entry) -> the lines a player would see choosing choices[i] at each fork (for tests and previews)
 *
 * Limits are the DS speech box: a line is at most 84 characters (3 lines of 28), a choice at most 26, three choices a node.
 */
(function (root) {
    'use strict';
    const D = {};
    const NONE = 255, MAXLINE = 84, MAXCH = 26, NODE_BYTES = 28, HEAD = 12;
    D.LIMITS = { line: MAXLINE, choice: MAXCH, choicesPerNode: 3, flags: 32, nodes: 250 };
    D.parse = src => {
        const errors = [], warnings = [], nodes = [], flags = {}, actions = {}; let na = 0, nf = 0, cur = null, lineNo = 0;
        const flag = (n, ln) => { n = n.trim().toLowerCase(); if (!/^[a-z0-9_]+$/.test(n)) { errors.push('line ' + ln + ': flag names are letters, digits and _ : ' + n); return NONE; } if (!(n in flags)) { if (nf >= 32) { errors.push('line ' + ln + ': more than 32 flags'); return NONE; } flags[n] = nf++; } return flags[n]; };
        const open = (name, ln) => { cur = { name, ln, who: '', text: '', next: null, set: NONE, req: NONE, act: NONE, ch: [], kind: 'say' }; nodes.push(cur); return cur; };
        let pendingName = null, auto = 0, who = '';
        String(src || '').split(/\r?\n/).forEach((raw, i) => {
            lineNo = i + 1; let l = raw.trim(); if (!l || l.startsWith('#')) return;
            let m;
            if ((m = /^@([a-z0-9_]+)\s*(\[set\s+([a-z0-9_]+)\])?$/i.exec(l))) { pendingName = m[1].toLowerCase(); cur = null; if (m[3]) pendingName = [pendingName, flag(m[3], lineNo)]; return; }
            if ((m = /^\[do\s+([a-z0-9_]+)\]$/i.exec(l))) { if (!cur) { errors.push('line ' + lineNo + ': [do] before any line'); return; } const a = m[1].toLowerCase(); if (!(a in actions)) actions[a] = na++; cur.act = actions[a]; return; }
            if ((m = /^\[set\s+([a-z0-9_]+)\]$/i.exec(l))) { if (cur) cur.set = flag(m[1], lineNo); else errors.push('line ' + lineNo + ': [set] before any line'); return; }
            if (l.startsWith('?')) {
                if (!cur) { errors.push('line ' + lineNo + ': a choice needs a line of speech above it'); return; }
                let body = l.slice(1).trim(), req = NONE; const r = /\[if\s+([a-z0-9_]+)\]\s*$/i.exec(body); if (r) { req = flag(r[1], lineNo); body = body.slice(0, r.index).trim(); }
                let go = 'end'; const a = body.lastIndexOf('->'); if (a >= 0) { go = body.slice(a + 2).trim().toLowerCase(); body = body.slice(0, a).trim(); }
                if (cur.ch.length >= 3) { errors.push('line ' + lineNo + ': more than 3 choices on one node'); return; }
                if (body.length > MAXCH) warnings.push('line ' + lineNo + ': choice longer than ' + MAXCH + ' characters will be cut: ' + body);
                cur.ch.push({ text: body.slice(0, MAXCH), go, req, ln: lineNo }); cur.kind = 'choice'; return;
            }
            if ((m = /^->\s*([a-z0-9_]+)$/i.exec(l))) { if (cur) cur.next = m[1].toLowerCase(); else errors.push('line ' + lineNo + ': -> before any line'); return; }
            if ((m = /^([A-Za-z0-9 .'_-]{1,12}):\s*(.+)$/.exec(l))) {
                who = m[1].toUpperCase(); const n = open(null, lineNo); n.who = who; n.text = m[2].trim();
                if (n.text.length > MAXLINE) warnings.push('line ' + lineNo + ': line longer than ' + MAXLINE + ' characters will be cut');
                n.text = n.text.slice(0, MAXLINE);
                if (pendingName) { if (Array.isArray(pendingName)) { n.name = pendingName[0]; n.set = pendingName[1]; } else n.name = pendingName; pendingName = null; } else n.name = '_n' + (auto++);
                return;
            }
            errors.push('line ' + lineNo + ': not understood: ' + l.slice(0, 40));
        });
        if (pendingName) errors.push('a @name with no line after it');
        if (nodes.length > D.LIMITS.nodes) errors.push('more than ' + D.LIMITS.nodes + ' nodes');
        const idx = {}; nodes.forEach((n, i) => { if (n.name in idx) errors.push('line ' + n.ln + ': the name @' + n.name + ' is used twice'); idx[n.name] = i; });
        const target = (t, ln) => { if (t === 'end' || t === null) return NONE; if (!(t in idx)) { errors.push('line ' + ln + ': nothing is called @' + t); return NONE; } return idx[t]; };
        nodes.forEach((n, i) => { n.nextIdx = n.kind === 'choice' ? NONE : (n.next ? target(n.next, n.ln) : (i + 1 < nodes.length && !/^_n/.test(nodes[i + 1].name) ? NONE : (i + 1 < nodes.length ? i + 1 : NONE))); n.ch.forEach(c => c.idx = target(c.go, c.ln)); });
        // reachability: a node nobody can reach (and that is not a named entry) is probably a mistake
        const seen = new Set(), work = []; nodes.forEach((n, i) => { if (!/^_n/.test(n.name)) { seen.add(i); work.push(i); } });
        while (work.length) { const n = nodes[work.pop()]; [n.nextIdx].concat(n.ch.map(c => c.idx)).forEach(t => { if (t !== NONE && !seen.has(t)) { seen.add(t); work.push(t); } }); }
        nodes.forEach((n, i) => { if (!seen.has(i)) warnings.push('line ' + n.ln + ': this line can never be reached'); });
        return { nodes, flags, actions, errors, warnings, idx };
    };
    D.compile = src => {
        const p = D.parse(src); if (p.errors.length) return { ok: false, errors: p.errors, warnings: p.warnings };
        const strs = [], sOff = {}, put = t => { if (!(t in sOff)) { sOff[t] = strs.reduce((a, s) => a + s.length + 1, 0); strs.push(t); } return sOff[t]; };
        const nb = p.nodes.length, strBase = HEAD + nb * NODE_BYTES; strs.push(''); sOff[''] = 0;
        const out = new Uint8Array(strBase); out.set([78, 82, 68, 71, 1, Object.keys(p.flags).length, nb & 255, nb >> 8]);
        p.nodes.forEach((n, i) => { const o = HEAD + i * NODE_BYTES; out[o] = n.kind === 'choice' ? 1 : 0; out[o + 1] = n.nextIdx; out[o + 2] = n.set; out[o + 3] = n.act; out[o + 4] = n.ch.length;
            const t = put(n.text), w = put(n.who); out[o + 6] = t & 255; out[o + 7] = t >> 8; out[o + 8] = w & 255; out[o + 9] = w >> 8;
            n.ch.forEach((c, k) => { const q = o + 10 + k * 6, ct = put(c.text); out[q] = ct & 255; out[q + 1] = ct >> 8; out[q + 2] = c.idx; out[q + 3] = c.req; out[q + 4] = NONE; }); });
        const sb = []; strs.forEach(s => { for (const ch of s) sb.push(ch.charCodeAt(0) & 127); sb.push(0); });
        const bytes = new Uint8Array(strBase + sb.length); bytes.set(out); bytes.set(sb, strBase); bytes[8] = strBase & 255; bytes[9] = strBase >> 8;
        const entries = {}; p.nodes.forEach((n, i) => { if (!/^_n/.test(n.name)) entries[n.name] = i; });
        const hdr = '/* generated by kit/nrdialog.js - do not edit */\n' + Object.keys(entries).map(k => '#define DLG_' + k.toUpperCase() + ' ' + entries[k]).join('\n') + '\n' + Object.keys(p.flags).map(k => '#define DLGF_' + k.toUpperCase() + ' ' + p.flags[k]).join('\n') + '\n' + Object.keys(p.actions).map(k => '#define DLGA_' + k.toUpperCase() + ' ' + p.actions[k]).join('\n') + '\nstatic const unsigned char NR_DIALOG[' + bytes.length + '] = {' + Array.from(bytes).join(',') + '};\n';
        return { ok: true, bytes, entries, flags: p.flags, actions: p.actions, errors: [], warnings: p.warnings, header: hdr };
    };
    /* walk a compiled blob the way nrdialog.h does, taking choice number choices[k] (0-based among the visible ones) at each fork */
    D.transcript = (bytes, choices, entry, flagsIn) => {
        const u16 = o => bytes[o] | bytes[o + 1] << 8, str = o => { let s = '', i = u16(8) + o; while (bytes[i]) s += String.fromCharCode(bytes[i++]); return s; };
        let flags = flagsIn | 0, cur = entry | 0, k = 0, out = [], guard = 0;
        while (cur !== NONE && guard++ < 500) {
            const o = HEAD + cur * NODE_BYTES; if (bytes[o + 2] !== NONE) flags |= 1 << bytes[o + 2];
            if (bytes[o + 3] !== NONE) out.push('! do ' + bytes[o + 3]); out.push((str(u16(o + 8)) ? str(u16(o + 8)) + ': ' : '') + str(u16(o + 6)));
            if (bytes[o] === 1) {
                const vis = []; for (let c = 0; c < bytes[o + 4]; c++) { const q = o + 10 + c * 6; if (bytes[q + 3] === NONE || (flags >> bytes[q + 3]) & 1) vis.push(q); }
                if (!vis.length) break; const pick = vis[Math.min(choices[k++] | 0, vis.length - 1)]; out.push('> ' + str(u16(pick))); cur = bytes[pick + 2];
            } else cur = bytes[o + 1];
        }
        return out;
    };
    if (typeof module !== 'undefined') module.exports = D; else root.NRDialog = D;
})(typeof window !== 'undefined' ? window : globalThis);
