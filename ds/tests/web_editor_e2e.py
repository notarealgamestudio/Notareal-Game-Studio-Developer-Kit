#!/usr/bin/env python3
"""Joy + web research in the real page, served by the real desktop launcher (no internet needed: proves the switch, the refusals,
the notes kept with the game, the dock button and that Joy's name shows). Run: python3 tests/web_editor_e2e.py"""
import asyncio, os, subprocess, sys, tempfile, time, urllib.request
from playwright.async_api import async_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); DS = os.path.dirname(HERE); R = []
def rec(n, ok, note=''): R.append(bool(ok)); print('PASS' if ok else 'FAIL', n, note)
async def main():
    data = tempfile.mkdtemp(prefix='nrweb-e2e-'); env = dict(os.environ, NR_DATA=data, NR_PORT='18765', NR_DEV_ROOT=os.path.join(data, 'projects'))
    srv = subprocess.Popen(['node', os.path.join(DS, 'launcher', 'server.js')], cwd=os.path.join(DS, 'launcher'), env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        for _ in range(60):
            try: urllib.request.urlopen('http://127.0.0.1:18765/', timeout=1); break
            except Exception: time.sleep(0.5)
        url = 'http://127.0.0.1:18765/'
        async with async_playwright() as p:
            b = await p.chromium.launch(); pg = await b.new_page(viewport={'width': 1500, 'height': 1100}); errs = []
            pg.on('pageerror', lambda e: errs.append(str(e))); await pg.goto(url); await pg.wait_for_timeout(1500)
            await pg.evaluate("() => document.querySelectorAll('.modalbg').forEach(m => m.remove())")
            rec('the desktop bridge is up', await pg.evaluate("() => DESK.ok === true"))
            rec('Joy is named in the dock', await pg.evaluate("() => document.getElementById('aidIn').placeholder.includes('Joy') && document.getElementById('aidChip').textContent.includes('Joy')"))
            rec('web research starts OFF', await pg.evaluate("async () => (await NRWeb.status()).enabled === false"))
            rec('dock button says off', await pg.evaluate("() => document.getElementById('aidWeb').textContent.includes('off')"))
            await pg.evaluate("() => { P = JSON.parse(JSON.stringify(EXAMPLE)); tab = 'lab'; renderAll(); }"); await pg.wait_for_timeout(500)
            wp = await pg.evaluate("() => { const e = document.getElementById('webPanel'); return e ? e.innerText.slice(0, 80) : 'NO PANEL'; }"); rec('Research Lab shows the web panel', 'eb research' in wp.lower(), wp)
            off = await pg.evaluate("async () => (await NRWeb.search('kart drifting')).msg")
            rec('search refuses while off, in plain words', 'switched off' in off, off)
            rec('the assistant tool refuses while off', await pg.evaluate("async () => { const r = await NRTools.run('web_search', { query: 'kart' }, aiCtx()); return r.ok === false && /switched off/.test(r.msg); }"))
            await pg.click('#aidWeb'); await pg.wait_for_timeout(600)
            rec('the dock switch turns it ON', await pg.evaluate("() => document.getElementById('aidWeb').textContent.includes('ON')"))
            rec('the switch is remembered by the program', await pg.evaluate("async () => (await deskCall('/api/web/status')).enabled === true"))
            rec('a private address is refused even when on', await pg.evaluate("async () => { const r = await NRTools.run('web_read', { url: 'http://127.0.0.1:18765/api/dev/tools' }, aiCtx()); return r.ok === false && /computer|network|refused/i.test(r.msg); }"))
            rec('a file address is refused', await pg.evaluate("async () => (await NRWeb.read('file:///etc/passwd')).ok === false"))
            await pg.evaluate("async () => { await NRTools.run('research_save', { title: 'Mario 64 jump', url: 'https://example.com/m64', text: 'Triple jump is about 3 times the single jump height.', tags: 'mario jump' }, aiCtx()); tab = 'lab'; renderAll(); }"); await pg.wait_for_timeout(400)
            rec('a saved note shows in the Lab panel', await pg.evaluate("() => document.getElementById('webPanel').innerText.includes('Mario 64 jump')"))
            rec('the note travels with the game file', await pg.evaluate("() => JSON.stringify(P).includes('Triple jump')"))
            await pg.evaluate("() => { const b = [...document.querySelectorAll('#webPanel button')].find(x => x.textContent === '✕'); b.click(); }")
            rec('the on-screen delete button removes it', await pg.evaluate("() => P.research.length === 0"))
            await pg.click('#aidWeb'); await pg.wait_for_timeout(500)
            rec('switching off works from the dock', await pg.evaluate("async () => (await deskCall('/api/web/status')).enabled === false"))
            rec('the keyword assistant routes "research ..." to the search tool', await pg.evaluate("() => NRTools.route('research how kart games drift').some(s => s.tool === 'web_search')"))
            rec('no page errors', not errs, errs[:2])
            await b.close()
    finally:
        srv.terminate()
    print('web editor e2e', sum(R), 'pass', len(R) - sum(R), 'fail'); sys.exit(0 if all(R) else 1)
asyncio.run(main())
