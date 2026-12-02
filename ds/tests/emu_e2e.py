import sys, os, base64, time
from playwright.sync_api import sync_playwright
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cases = [('snes', os.path.join(ROOT, '../snes/kart/nr_kart.sfc')), ('nds', os.path.join(ROOT, 'engine/skate3d/nr_skate3d.nds'))]
which = sys.argv[1:] or [c[0] for c in cases]
with sync_playwright() as p:
    b = p.chromium.launch(args=['--enable-unsafe-swiftshader', '--use-gl=swiftshader', '--autoplay-policy=no-user-gesture-required'])
    for sysname, path in cases:
        if sysname not in which: continue
        pg = b.new_page(); logs = []
        pg.on('console', lambda m: logs.append(m.text)); pg.on('pageerror', lambda e: logs.append('ERR ' + str(e)))
        pg.goto('http://127.0.0.1:8791/'); pg.wait_for_function('typeof emuOpen==="function"', timeout=30000)
        data = base64.b64encode(open(path, 'rb').read()).decode()
        r = pg.evaluate('''async ([d,n]) => { const b = Uint8Array.from(atob(d), c => c.charCodeAt(0)); try { await emuOpen(b, n); return 'started'; } catch (e) { return 'FAIL ' + e.message; } }''', [data, os.path.basename(path)])
        print(sysname, r)
        if r == 'started':
            res = []
            for i in range(4):
                if i == 1: pg.evaluate('emuCmd("press",{btn:"start",frames:8})')
                pg.evaluate('emuCmd("wait",{frames:120})'); time.sleep(2)
                t = pg.evaluate('NRTools.run("emu_screenshot",{})'); res.append(str(t.get('msg') if isinstance(t, dict) else t))
            print('\n'.join(res))
        else: print('\n'.join(logs[-15:]))
        pg.close()
    b.close()
