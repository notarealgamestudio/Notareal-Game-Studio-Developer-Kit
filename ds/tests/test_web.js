/* Joy's web research: parsing, address safety, the on/off switch, redirects, size limits, the tools and the saved notes. No real network. */
const fs = require('fs'), os = require('os'), path = require('path');
const W = require('../kit/nrweb.js'), T = require('../kit/nrtools.js'), createWeb = require('../launcher/web.js');
let pass = 0, fail = 0; const t = (n, c) => { c ? pass++ : (fail++, console.log('FAIL', n)); };

/* ---- pure text work */
const page = '<html><head><title>Drift &amp; Grip</title><style>.x{}</style><script>alert(1)</script></head><body><nav>menu</nav><h1>Arcade drifting</h1><p>Cars slide &lt;wide&gt; &#38; recover.</p><ul><li>one</li><li>two</li></ul><footer>foot</footer></body></html>';
const tx = W.htmlToText(page, 4000);
t('title decoded', tx.title === 'Drift & Grip'); t('script/style/nav dropped', !/alert|\.x|menu|foot/.test(tx.text)); t('entities decoded', /Cars slide <wide> & recover\./.test(tx.text)); t('list kept', /- one\n- two/.test(tx.text));
t('long page is cut', W.htmlToText('<p>' + 'word '.repeat(5000) + '</p>', 1000).text.length <= 1000);
const ddg = '<a class="result__a" href="//duckduckgo.com/l/?uddg=https%3A%2F%2Fexample.com%2Fa%3Fx%3D1&rut=zz">Kart <b>drifting</b></a><a class="result__snippet" href="x">How <b>karts</b> slide.</a><a class="result__a" href="https://example.org/b">Second</a><div class="result__snippet">Two</div><a class="result__a" href="https://duckduckgo.com/y.js?ad=1">Ad</a>';
const pr = W.parseSearch(ddg);
t('search parsed, ad dropped', pr.length === 2 && pr[0].title === 'Kart drifting' && pr[0].url === 'https://example.com/a?x=1' && /karts slide/.test(pr[0].snippet) && pr[1].url === 'https://example.org/b');
const wk = W.parseWiki({ query: { search: [{ title: 'Mario Kart', snippet: 'a <span>racing</span> series' }] } });
t('wikipedia parsed', wk.length === 1 && wk[0].url === 'https://en.wikipedia.org/wiki/Mario_Kart' && wk[0].snippet === 'a racing series');
t('garbage parses to nothing', W.parseSearch('').length === 0 && W.parseWiki(null).length === 0);

/* ---- address safety */
const bad = ['http://localhost/x', 'http://127.0.0.1/', 'http://10.0.0.5/', 'http://192.168.1.1/', 'http://172.20.1.1/', 'http://169.254.169.254/latest/meta-data', 'http://[::1]/', 'http://2130706433/', 'http://0x7f000001/', 'http://router/', 'http://printer.local/', 'file:///etc/passwd', 'ftp://example.com/', 'https://user:pw@example.com/', 'javascript:alert(1)', 'not a url', 'http://100.64.0.1/', 'http://[fd00::1]/'];
t('every private or odd address is refused: ' + bad.filter(u => W.safeUrl(u).ok).join(' '), bad.every(u => !W.safeUrl(u).ok));
t('public https passes and drops the fragment', W.safeUrl('https://example.com/a#b').url === 'https://example.com/a');

/* ---- the desktop fetcher with a fake network */
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nrweb-')), hits = [];
const resp = (status, body, headers) => ({ status, ok: status >= 200 && status < 300, headers: { get: k => (headers || {})[k.toLowerCase()] || null }, text: async () => body, body: { getReader() { let done = false; return { read: async () => done ? { done: true } : (done = true, { done: false, value: Buffer.from(body) }), cancel: async () => {} }; } } });
const net = {
    'https://html.duckduckgo.com/html/?q=kart%20drifting': () => resp(200, ddg, { 'content-type': 'text/html' }),
    'https://example.com/page': () => resp(200, page, { 'content-type': 'text/html; charset=utf-8' }),
    'https://example.com/hop': () => resp(302, '', { location: 'http://169.254.169.254/latest' }),
    'https://example.com/loop': () => resp(302, '', { location: 'https://example.com/loop' }),
    'https://example.com/bin': () => resp(200, 'xx', { 'content-type': 'image/png' }),
    'https://example.com/big': () => resp(200, 'a'.repeat(3000000), { 'content-type': 'text/plain' }),
    'https://sneaky.example.net/': () => resp(200, 'secret', { 'content-type': 'text/plain' })
};
const web = createWeb(dir, null, { fetch: async u => { hits.push(u); const h = net[u]; return h ? h() : resp(404, 'no', { 'content-type': 'text/plain' }); }, lookup: async h => h === 'sneaky.example.net' ? [{ address: '10.1.2.3' }] : [{ address: '93.184.216.34' }] });
(async () => {
    t('research is OFF by default', web.status().enabled === false);
    const offS = await web.search('kart drifting'); t('search refuses while off, and nothing was fetched', offS.ok === false && /switched off/.test(offS.msg) && hits.length === 0);
    t('read refuses while off', (await web.read('https://example.com/page')).ok === false && hits.length === 0);
    t('switching on is remembered on disk', web.setEnabled(true).enabled && createWeb(dir, null, {}).status().enabled === true);
    const s = await web.search('kart drifting', 5); t('search returns parsed results', s.ok && s.via === 'duckduckgo' && s.results.length === 2);
    const r = await web.read('https://example.com/page', 3000); t('read returns readable text', r.ok && r.title === 'Drift & Grip' && /Arcade drifting/.test(r.text));
    const h = await web.read('https://example.com/hop'); t('a redirect into a private address is refused', h.ok === false && /refused/.test(h.msg) && !hits.includes('http://169.254.169.254/latest'));
    t('a redirect loop ends', (await web.read('https://example.com/loop')).ok === false);
    t('non-text content is refused', (await web.read('https://example.com/bin')).ok === false);
    const sn = await web.read('https://sneaky.example.net/'); t('a public name that resolves to a private address is refused', sn.ok === false && !hits.includes('https://sneaky.example.net/'));
    t('a localhost address is refused before any request', (await web.read('http://localhost:8080/api/dev')).ok === false);
    const bg = await web.read('https://example.com/big', 12000); t('a huge page is cut, not loaded whole', bg.ok && bg.text.length <= 12001);
    web.setEnabled(false); t('switching off stops it again', (await web.read('https://example.com/page')).ok === false);

    /* ---- the tools, through a bridge to that fetcher */
    web.setEnabled(true);
    W.setBridge(async (p, b) => p === '/api/web/status' ? web.status() : p === '/api/web/enable' ? web.setEnabled(b.on) : p === '/api/web/search' ? web.search(b.query, b.max) : p === '/api/web/read' ? web.read(b.url, b.max) : { ok: false, msg: 'no route' });
    const P = { meta: { title: 'Test' } }, ctx = { P: () => P, hooks: { markDirty() { P._dirty = 1; } } };
    const ids = T.list().map(x => x.id); t('all six research tools are in the tool box', ['web_status', 'web_search', 'web_read', 'research_save', 'research_list', 'research_delete'].every(i => ids.includes(i)));
    t('web tools are marked as going online', T.list().filter(x => /^web_(search|read)$/.test(x.id)).every(x => x.permission === 'network'));
    const ws = await T.run('web_search', { query: 'kart drifting' }, ctx); t('web_search tool wraps results as untrusted', ws.ok && /untrusted text from the internet/.test(ws.msg) && /example\.com\/a/.test(ws.msg));
    const wr = await T.run('web_read', { url: 'https://example.com/page' }, ctx); t('web_read tool returns the page', wr.ok && /Arcade drifting/.test(wr.msg));
    t('web_read refuses a private address', (await T.run('web_read', { url: 'http://192.168.0.1/' }, ctx)).ok === false);
    const sv = await T.run('research_save', { title: 'Drift', url: 'https://example.com/a', text: 'Karts slide wide then recover.', tags: 'kart, drift' }, ctx); t('research_save keeps a note with the game', sv.ok && P.research.length === 1 && P._dirty === 1);
    await T.run('research_save', { title: 'Drift again', url: 'https://example.com/a', text: 'Updated text.' }, ctx); t('saving the same address updates, not duplicates', P.research.length === 1 && P.research[0].text === 'Updated text.');
    t('empty notes are refused', (await T.run('research_save', { title: 'x', text: '' }, ctx)).ok === false);
    t('research_list finds by words', /Drift again/.test((await T.run('research_list', { query: 'updated' }, ctx)).msg));
    t('saved research reaches the assistant prompt', /Research notes saved/.test(T.know(ctx, 'how should karts drift')) || /Updated text/.test(T.know(ctx, 'updated text')));
    t('research_delete removes it', (await T.run('research_delete', { index: 1 }, ctx)).ok && P.research.length === 0);
    t('research_delete refuses a bad number', (await T.run('research_delete', { index: 9 }, ctx)).ok === false);
    t('keyword Joy routes "research ..." to web_search', T.route('research how kart games handle drifting').some(s => s.tool === 'web_search' && /kart games/.test(s.args.query)));
    t('Joy has a name', T.NAME === 'Joy' && /You are Joy/.test(T.GUIDE));
    W.setBridge(null); const nb = await T.run('web_search', { query: 'anything' }, ctx); t('with no desktop bridge the tool refuses honestly', nb.ok === false && /desktop program/.test(nb.msg));
    for (let i = 0; i < 230; i++) W.addNote(P, { title: 'n' + i, text: 'x' + i, url: 'u' + i }); t('notes are capped', P.research.length === 200);

    /* ---- research in the app's own browser (Electron): rendered pages, fallback, and the same-site rule */
    const mk = require('../launcher/desktop/webbrowser.js');
    t('the browser may follow the same site', mk.allowNav('https://example.com/a', 'https://example.com/bc') && mk.allowNav('https://example.com/a', 'http://example.com/x'));
    t('the browser may not follow another site', !mk.allowNav('https://example.com/a', 'https://evil.example.net/'));
    t('the browser refuses private and odd addresses', !mk.allowNav('https://example.com/a', 'http://127.0.0.1/') && !mk.allowNav('https://example.com/a', 'http://10.0.0.5/') && !mk.allowNav('https://example.com/a', 'javascript:alert(1)') && !mk.allowNav('https://example.com/a', 'file:///etc/passwd'));
    class FakeWC { constructor(html) { this.handlers = {}; this.html = html; this.url = ''; } on(n, f) { (this.handlers[n] = this.handlers[n] || []).push(f); } emit(n, ...a) { (this.handlers[n] || []).forEach(f => f(...a)); } setWindowOpenHandler() { } async executeJavaScript() { return this.html; } getURL() { return this.url; } }
    const fakeWindow = (html, nav) => class { constructor() { this.webContents = new FakeWC(html); this.destroyed = false; } loadURL(u) { this.webContents.url = u; setImmediate(() => { if (nav) { const e = { prevented: false, preventDefault() { this.prevented = true; } }; this.webContents.emit('will-redirect', e, nav); if (!e.prevented) this.webContents.emit('did-finish-load'); } else this.webContents.emit('did-finish-load'); }); return Promise.resolve(); } destroy() { this.destroyed = true; } };
    const got = await mk(fakeWindow('<html><body><p>from the window</p></body></html>'))('https://example.com/x');
    t('the hidden browser returns the rendered HTML', got.status === 200 && /from the window/.test(got.body) && got.url === 'https://example.com/x');
    let jumped = false; try { await mk(fakeWindow('<p>x</p>', 'https://elsewhere.example.net/'))('https://example.com/x'); } catch (e) { jumped = /another site/.test(e.message); }
    t('the hidden browser cancels a jump to another site', jumped);
    const browsed = [], hits2 = [];
    const web2 = createWeb(dir, null, {
        lookup: async () => [{ address: '93.184.216.34' }],
        fetch: async u => { hits2.push(u); const h = net[u]; return h ? h() : resp(404, 'no', { 'content-type': 'text/plain' }); },
        browser: async u => {
            browsed.push(u);
            if (/js-only/.test(u)) return { status: 200, contentType: 'text/html', url: u, body: '<html><head><title>Scripted</title></head><body><h1>Rendered by the browser</h1></body></html>' };
            if (/private-final/.test(u)) return { status: 200, contentType: 'text/html', url: 'http://10.0.0.5/', body: '<p>secret</p>' };
            throw new Error('the browser is not available');
        }
    });
    web2.setEnabled(true);
    const br = await web2.read('https://example.com/js-only', 3000);
    t('a page that needs JavaScript is read in the browser', br.ok && /Rendered by the browser/.test(br.text) && browsed.includes('https://example.com/js-only') && !hits2.includes('https://example.com/js-only'));
    t('the status says research uses the app browser', web2.status().browser === true && web.status().browser === false);
    const fb = await web2.read('https://example.com/page', 3000);
    t('when the browser fails the plain fetcher still reads the page', fb.ok && /Arcade drifting/.test(fb.text) && hits2.includes('https://example.com/page'));
    const pf = await web2.read('https://example.com/private-final', 3000);
    t('a browser that ends on a private address is not used', !(pf.ok && /secret/.test(pf.text)));
    t('the same-site rule is the loader\'s, not the page\'s', typeof mk.allowNav === 'function' && mk.allowNav('https://example.com/a', 'https://example.com/a') === true);
    fs.rmSync(dir, { recursive: true, force: true });
    console.log('web tests', pass, 'pass', fail, 'fail'); process.exit(fail ? 1 : 0);
})();
