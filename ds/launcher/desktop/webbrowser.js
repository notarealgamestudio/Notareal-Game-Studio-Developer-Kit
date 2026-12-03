/* launcher/desktop/webbrowser.js - the browser Joy researches with.
 *
 * The desktop program is the only place a real browser exists (Electron's Chromium). Joy's web tools used to read a page
 * with a plain HTTP fetch, so a site that builds its text with JavaScript came back empty or half drawn. This loads the
 * page in a hidden window of the app's own browser and hands back the rendered HTML; launcher/web.js keeps the plain
 * fetcher as the fallback when there is no browser (a server-only run) or the load fails.
 *
 * Safety (launcher/web.js has already checked the address before this is called):
 *  - http/https only, and only the SAME host the read started on: a redirect or script that tries another host is cancelled
 *  - literal private / loopback / link-local / LAN addresses are refused
 *  - the window is hidden, images off, no node in the page, and it is destroyed as soon as the HTML is read
 *  - a page that never finishes is stopped by a timeout
 */
'use strict';

const PRIVATE = h => {
    h = String(h || '').replace(/^\[|\]$/g, '').toLowerCase();
    if (!h) return true;
    if (h === 'localhost' || h.endsWith('.localhost') || h.endsWith('.local') || h === '::1') return true;
    if (h.startsWith('fd') || h.startsWith('fe80') || h.startsWith('::ffff:')) return true;
    if (/^\d+\.\d+\.\d+\.\d+$/.test(h)) {
        const p = h.split('.').map(Number);
        return p[0] === 0 || p[0] === 10 || p[0] === 127 || (p[0] === 100 && p[1] >= 64 && p[1] <= 127)
            || (p[0] === 169 && p[1] === 254) || (p[0] === 172 && p[1] >= 16 && p[1] <= 31) || (p[0] === 192 && p[1] === 168);
    }
    return false;
};

/* May this page navigate from `start` to `target`? Same host, http(s), not a private address. */
function allowNav(start, target) {
    let a, b;
    try { a = new URL(String(start)); b = new URL(String(target)); } catch (e) { return false; }
    if (!/^https?:$/.test(b.protocol)) return false;
    if (PRIVATE(b.hostname)) return false;
    return b.hostname === a.hostname;
}

/* makeBrowserLoader(BrowserWindow) -> (url, {timeout}) -> Promise<{status, contentType, url, body}> */
function makeBrowserLoader(BrowserWindow, opts) {
    opts = opts || {};
    const timeout = +opts.timeout || 15000;
    return function load(url, o) {
        o = o || {};
        const start = String(url), wait = +o.timeout || timeout;
        return new Promise((resolve, reject) => {
            let win;
            try {
                win = new BrowserWindow({ show: false, width: 1024, height: 768,
                    webPreferences: { contextIsolation: true, nodeIntegration: false, images: false, javascript: true, backgroundThrottling: false, spellcheck: false } });
            } catch (e) { return reject(e); }
            const wc = win.webContents;
            let done = false;
            const finish = (err, val) => { if (done) return; done = true; clearTimeout(timer); try { win.destroy(); } catch (e) { } err ? reject(err) : resolve(val); };
            const timer = setTimeout(() => finish(new Error('The page took too long to load.')), wait);
            const guard = e => { try { e.preventDefault(); } catch (x) { } finish(new Error('The page tried to go to another site, which research does not follow.')); };
            if (wc.on) {
                wc.on('will-navigate', (e, target) => { if (!allowNav(start, target)) guard(e); });
                wc.on('will-redirect', (e, target) => { if (!allowNav(start, target)) guard(e); });
                wc.on('did-fail-load', (e, code, desc) => { if (code !== -3 && !done) finish(new Error('The browser could not load that page (' + (desc || code) + ').')); });
                wc.on('did-finish-load', async () => {
                    try {
                        const html = await wc.executeJavaScript('document.documentElement ? document.documentElement.outerHTML : ""', true);
                        const got = wc.getURL ? wc.getURL() : start;
                        if (!allowNav(start, got)) return finish(new Error('The page ended up on another site, which research does not follow.'));
                        finish(null, { status: 200, contentType: 'text/html', url: got, body: String(html || '') });
                    } catch (e) { finish(e); }
                });
            }
            if (wc.setWindowOpenHandler) wc.setWindowOpenHandler(() => ({ action: 'deny' }));
            try { const p = win.loadURL(start); if (p && p.catch) p.catch(e => finish(e)); } catch (e) { finish(e); }
        });
    };
}

module.exports = makeBrowserLoader;
module.exports.allowNav = allowNav;
module.exports.PRIVATE = PRIVATE;
