/* launcher/web.js - the desktop program's web fetcher for Joy's research tools (kit/nrweb.js).
 * OFF until the user switches it on (stored in Notareal_Data/web_enabled.json). Only search words and page addresses go out.
 * Safety rules, all enforced here and not just in the page:
 *  - http/https only; the host is resolved and EVERY address must be public (no localhost, LAN, link-local, metadata addresses)
 *  - redirects are followed by hand (max 4) and each hop is checked again
 *  - 15 s timeout, 1.5 MB cap, text-like content types only
 *  - the project and its files are never sent; requests carry no cookies and no identifying headers beyond a plain user agent */
const fs = require('fs'), path = require('path'), dns = require('dns').promises, NRWeb = require('../kit/nrweb.js');
const UA = 'Mozilla/5.0 (compatible; NotarealStudio-Joy/1.0; +research)';
const MAX_BYTES = 1500000, TIMEOUT = 15000, HOPS = 4;
const TEXTY = /^(text\/|application\/(json|xml|xhtml\+xml|rss\+xml|atom\+xml)|application\/.*\+(json|xml))/i;

module.exports = function createWeb(dataDir, log, opts) {
    opts = opts || {};
    const file = path.join(dataDir, 'web_enabled.json'), doFetch = opts.fetch || globalThis.fetch, lookup = opts.lookup || (h => dns.lookup(h, { all: true }));
    const L = typeof log === 'function' ? log : () => {};
    /* the desktop program's own browser (launcher/desktop/webbrowser.js) reads pages that need JavaScript; without it
       (a server-only run) every page goes through the plain fetcher below */
    let browser = typeof opts.browser === 'function' ? opts.browser : null;
    const setBrowser = fn => { browser = typeof fn === 'function' ? fn : null; return !!browser; };
    let enabled = false; try { enabled = !!JSON.parse(fs.readFileSync(file, 'utf8')).on; } catch (e) { enabled = false; }
    const status = () => ({ ok: true, enabled, browser: !!browser, note: enabled ? 'Online research is on. Only search words and page addresses are sent.' : 'Online research is off.' });
    const setEnabled = on => { enabled = !!on; try { fs.mkdirSync(dataDir, { recursive: true }); fs.writeFileSync(file, JSON.stringify({ on: enabled, at: new Date().toISOString() })); } catch (e) { /* keep in memory */ } L('web research ' + (enabled ? 'ON' : 'OFF')); return status(); };
    const off = () => ({ ok: false, msg: 'Online research is switched off. Turn it on in the Research Lab tab (or the 🌐 button by the assistant box) first.' });

    async function checkHost(u) {
        const s = NRWeb.safeUrl(u); if (!s.ok) throw new Error(s.why);
        const host = new URL(s.url).hostname.replace(/^\[|\]$/g, '');
        if (/^[\d.]+$/.test(host) || host.includes(':')) return s.url;          /* literal address already judged by safeUrl */
        let addrs; try { addrs = await lookup(host); } catch (e) { throw new Error('Could not find that site (' + host + ').'); }
        if (!addrs || !addrs.length) throw new Error('Could not find that site (' + host + ').');
        for (const a of addrs) if (NRWeb.privateHost(a.address)) throw new Error('That site points at this computer or a private network, so it is refused.');
        return s.url;
    }
    async function get(url, accept) {
        let cur = url;
        for (let hop = 0; hop <= HOPS; hop++) {
            cur = await checkHost(cur);
            /* an HTML page is read in the app's browser first, so JavaScript-built text arrives; JSON/API reads skip it */
            if (browser && accept == null) {
                try {
                    const r = await browser(cur, { timeout: TIMEOUT });
                    if (r && r.status >= 200 && r.status < 300 && r.body) {
                        const final = await checkHost(r.url || cur), body = String(r.body).slice(0, MAX_BYTES);
                        L('web page read in the app browser: ' + final + ' (' + body.length + ' chars)');
                        return { url: final, type: 'text/html', body };
                    }
                } catch (e) { L('app browser could not read ' + cur + ': ' + e.message + ' (using the plain fetcher)'); }
            }
            const res = await doFetch(cur, { redirect: 'manual', headers: { 'user-agent': UA, accept: accept || 'text/html,text/plain,application/json;q=0.9,*/*;q=0.1', 'accept-language': 'en' }, signal: AbortSignal.timeout(TIMEOUT) });
            if (res.status >= 300 && res.status < 400 && res.headers.get('location')) { cur = new URL(res.headers.get('location'), cur).toString(); continue; }
            if (!res.ok) throw new Error('The site answered ' + res.status + '.');
            const ct = res.headers.get('content-type') || 'text/plain'; if (!TEXTY.test(ct)) throw new Error('That is not a text page (' + ct.split(';')[0] + ').');
            const rd = res.body && res.body.getReader ? res.body.getReader() : null; let buf = Buffer.alloc(0);
            if (rd) { for (;;) { const { done, value } = await rd.read(); if (done) break; buf = Buffer.concat([buf, Buffer.from(value)]); if (buf.length > MAX_BYTES) { try { await rd.cancel(); } catch (e) {} buf = buf.subarray(0, MAX_BYTES); break; } } }
            else buf = Buffer.from(await res.text()).subarray(0, MAX_BYTES);
            return { url: cur, type: ct.split(';')[0].toLowerCase(), body: buf.toString('utf8') };
        }
        throw new Error('Too many redirects.');
    }
    async function search(query, max) {
        if (!enabled) return off();
        const q = String(query || '').replace(/\s+/g, ' ').trim().slice(0, 200), n = Math.max(1, Math.min(+max || 6, 10)); if (q.length < 2) return { ok: false, msg: 'Give some words to search for.' };
        let results = [], via = 'duckduckgo', err = '';
        try { const r = await get('https://html.duckduckgo.com/html/?q=' + encodeURIComponent(q)); results = NRWeb.parseSearch(r.body); } catch (e) { err = e.message; }
        if (!results.length) { try { via = 'wikipedia'; const r = await get('https://en.wikipedia.org/w/api.php?action=query&list=search&format=json&srlimit=' + n + '&srsearch=' + encodeURIComponent(q), 'application/json'); results = NRWeb.parseWiki(JSON.parse(r.body)); } catch (e) { err = err || e.message; } }
        L('web search "' + q + '" -> ' + results.length + ' via ' + via);
        if (!results.length && err) return { ok: false, msg: 'The search failed: ' + err + ' (is this computer online?)' };
        return { ok: true, via, query: q, results: results.slice(0, n) };
    }
    async function read(url, max) {
        if (!enabled) return off();
        try { const r = await get(url), t = /html|xml/.test(r.type) ? NRWeb.htmlToText(r.body, max) : { title: '', text: String(r.body).slice(0, Math.max(500, Math.min(+max || 5000, 12000))) };
            L('web read ' + r.url + ' (' + t.text.length + ' chars)'); if (!t.text) return { ok: false, msg: 'The page has no readable text.' };
            return { ok: true, url: r.url, title: t.title, text: t.text }; }
        catch (e) { return { ok: false, msg: e.message }; }
    }
    return { status, setEnabled, search, read, setBrowser };
};
