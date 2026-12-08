"""Playwright: the character builder panels in the Sprite3D tab (limits, paint, animations, export)."""
import os, sys, json
from playwright.sync_api import sync_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); PAGE = os.path.join(HERE, '..', 'dist', 'notareal_studio.html')
ok = fail = 0
def chk(n, c):
    global ok, fail
    print(('PASS ' if c else 'FAIL ') + n); ok += c; fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(viewport={'width': 1400, 'height': 1000}); errs = []
    pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto('file://' + os.path.abspath(PAGE)); pg.wait_for_timeout(1200)
    r = pg.evaluate("""() => { try { P = NRTemplates ? undefined : P; } catch(e){}; return typeof rigPanels + ',' + typeof NRVoxRig; }""")
    chk('rig panels and kit module are in the page', r == 'function,object')
    pg.evaluate("""() => { window.__t = {}; const P0 = (typeof NRProject!=='undefined' && NRProject.blank) ? NRProject.blank() : {name:'T', format:'notareal-project', version:2}; P = P0; dirty=false;
        const main = document.createElement('div'); document.body.appendChild(main); sprite3dTab(main); window.__main = main; }""")
    pg.wait_for_timeout(500)
    chk('panels render', pg.evaluate("['How far each joint can move','Paint the body block by block','Your own animations','Will it fit, and export'].every(t => window.__main.textContent.includes(t))"))
    chk('no page errors', not errs)
    # make a part and paint
    n = pg.evaluate("""() => { const m = spr3dModel(); const before = m.blocks.length; const btn = [...document.querySelectorAll('button')].find(b => b.textContent.includes('+ Add part')); btn.click();
        return [before, m.voxels.length, m.blocks.length]; }""")
    chk('add part creates a voxel part', n[1] == 1)
    pg.evaluate("() => [...document.querySelectorAll('canvas')].find(c => c.style.cursor === 'crosshair').scrollIntoView({block:'center'})"); pg.wait_for_timeout(200)
    box = pg.evaluate("""() => { const c = [...document.querySelectorAll('canvas')].find(c => c.style.cursor === 'crosshair'); const r = c.getBoundingClientRect(); return [r.x, r.y, r.width, r.height]; }""")
    x, y, w, h = box
    pg.mouse.move(x + w * .5, y + h * .5); pg.mouse.down(); pg.mouse.move(x + w * .9, y + h * .5, steps=6); pg.mouse.up()
    st = pg.evaluate("() => { const m = spr3dModel(); return [Object.keys(m.voxels[0].cells).length, m.blocks.filter(b => b.from).length]; }")
    chk('dragging paints blocks and bakes boxes', st[0] > 0 and st[1] > 0)
    pg.mouse.click(x + w * .5, y + h * .5, button='right')
    st2 = pg.evaluate("() => Object.keys(spr3dModel().voxels[0].cells).length")
    chk('right-click erases', st2 == st[0] - 1 or st2 < st[0])
    # limits
    r = pg.evaluate("""() => { const m = spr3dModel(); const j = m.joints.find(j => /knee/i.test(j.id)) || m.joints[1]; NRVoxRig.setLimit(m, j.id, 'x', 0, .5); const o = NRVoxRig.pose(m, {speed:3,t:.3}, {motion:'run', t:.3}); const v = o.rots[j.id]; return v ? v.x <= .5 + 1e-9 : true; }""")
    chk('limit clamps live pose', r)
    # clip
    r = pg.evaluate("""() => { const m = spr3dModel(); [...document.querySelectorAll('button')].find(b => b.textContent === '+ New').click(); return m.clips.length; }""")
    chk('new animation made', r == 1)
    pg.evaluate("""() => { const m = spr3dModel(); const c = m.clips[0]; NRVoxRig.setKey(m, c, 400, m.joints[1].id, {x:.4,y:0,z:0}); }""")
    r = pg.evaluate("""() => { const m = spr3dModel(); const o = NRSprite3D.pose(m, {t:.4}, {clip: m.clips[0].id, t: .4}); return Math.abs(o.rots[m.joints[1].id].x - .4) < .05; }""")
    chk('clip drives the pose', r)
    # export
    r = pg.evaluate("""() => { const m = spr3dModel(); const u = NRVoxRig.exportRig(m); const q = NRVoxRig.parseRig(u); return [u.length, q.boxes.length === m.blocks.length, q.joints.length === m.joints.length]; }""")
    chk('export round trips', r[0] > 40 and r[1] and r[2])
    pg.screenshot(path='/tmp/rig_editor.png', full_page=False)
    chk('no page errors at end', not errs)
    if errs: print(errs[:3])
    b.close()
print('rig editor e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
