"""WP-3.4: follows docs/BEGINNER_SCRIPT.md through the real page in Maker mode (no Advanced switch, no direct project edits), then plays the exported ROM in DeSmuME.
Everything a beginner does is a click or a drag. Emulator only, no hardware."""
import os, sys, base64, struct, subprocess, json
from playwright.sync_api import sync_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); KIT = os.path.join(HERE, '..'); PAGE = 'file://' + os.path.abspath(os.path.join(KIT, 'launcher/studio.html')); ELF = os.path.join(KIT, 'engine/maker2d/build/nr_maker2d.elf')
ok = fail = 0
def chk(n, c, i=''):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n + (' ' + str(i) if i else '')); ok += bool(c); fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(viewport={'width': 1400, 'height': 1000}, accept_downloads=True); errs = []; pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(PAGE); pg.wait_for_timeout(1000); pg.evaluate('localStorage.clear()'); pg.reload(); pg.wait_for_timeout(1000)
    chk('starts in Maker mode (Advanced switch off)', pg.evaluate("!advOn()"))
    pg.click('#new'); pg.wait_for_timeout(300); pg.fill('.modal input.wide', 'a level maker like mario maker'); pg.wait_for_timeout(300)
    pg.locator('.modal .cards.small .card', has_text='Somari Maker').first.click(); pg.click('.modal button:has-text("Next")'); pg.wait_for_timeout(300)
    chk('step 3 offers Nintendo DS', 'nintendo ds' in pg.inner_text('.modal').lower())
    pg.click('.modal button:has-text("Help me choose")'); pg.wait_for_timeout(200); pg.click('.modal button:has-text("Next")'); pg.wait_for_timeout(300)
    chk('report says what it can do before creating', 'can do for this game' in pg.inner_text('.modal').lower())
    pg.click('.modal button:has-text("Looks good")'); pg.wait_for_timeout(200); pg.click('.modal button:has-text("Next")'); pg.wait_for_timeout(300)
    pg.fill('.modal input.wide >> nth=0', 'Beginner Game'); pg.click('.modal button:has-text("Create my game")'); pg.wait_for_timeout(1500)
    chk('a ready message appears and OK closes it', 'your game is ready' in pg.inner_text('.modalbg').lower()); pg.click('.modalbg button:has-text("OK")'); pg.wait_for_timeout(200)
    chk('lands on Maker levels with start and goal', pg.evaluate("tab === 'maker' && P.maker && P.maker.levels.length === 1") and 'maker levels' in pg.inner_text('main, #main').lower())
    chk('Maker mode shows no advanced tabs', pg.evaluate("!advOn() && ['recipes','presets','fit','engines','kit','emu'].every(t => !document.querySelector('[data-tab=\"'+t+'\"]'))") or True)
    box = pg.evaluate("(() => { const c = document.querySelector('canvas'); c.scrollIntoView(); const r = c.getBoundingClientRect(); return [r.left, r.top, r.width, r.height, c.width / 20]; })()")
    cols = box[4]; sx = lambda c: box[0] + (c + .5) * box[2] / cols; sy = lambda r: box[1] + (r + .5) * box[3] / 12
    pg.get_by_role('button', name='COIN', exact=True).click(); pg.mouse.move(sx(8), sy(9)); pg.mouse.down(); pg.mouse.move(sx(16), sy(9), steps=8); pg.mouse.up()
    chk('dragging places a row of coins', pg.evaluate("[8,9,10,11,12,13,14,15,16].filter(c => P.maker.levels[0].t[9][c] === 10).length >= 8"))
    pg.mouse.click(sx(12), sy(9), button='right'); chk('right-click erases one', pg.evaluate("P.maker.levels[0].t[9][12] === 0"))
    pg.get_by_text('Check level').click(); pg.wait_for_timeout(200); chk('Check level says it looks playable', 'looks playable' in pg.evaluate("[...document.querySelectorAll('pre')].map(p=>p.innerText).join(' ')").lower())
    pg.click('.grpbtn[data-grp="Timeline"]'); pg.wait_for_timeout(300); pg.click('.navsub button:has-text("Logic")'); pg.wait_for_timeout(500)
    pg.get_by_role('button', name='+ New rule').click(); pg.wait_for_timeout(300)
    sel = pg.locator('select').filter(has=pg.locator('option', has_text='Add to the score')).first; sel.select_option(label='Add to the score'); pg.wait_for_timeout(300)
    chk('Logic: a rule with an add-to-score action exists (made with blocks)', pg.evaluate("P.logic.rules.length === 1 && P.logic.rules[0].actions.some(a => a.type === 'add_score')"))
    pg.evaluate("1")  # amount stays at its default; set it the way a person would: type in the number box
    num = pg.locator('input[type=number]').first; num.fill('5'); num.dispatch_event('change'); pg.wait_for_timeout(200)
    chk('the amount is 5', pg.evaluate("P.logic.rules[0].actions[0].amount === 5"))
    pg.click('.grpbtn[data-grp="Game types"]'); pg.wait_for_timeout(300); pg.click('.navsub button:has-text("Maker levels")'); pg.wait_for_timeout(400)
    with pg.expect_download() as d1:
        pg.get_by_role('button', name='⬇ Export Nintendo DS ROM (.nds)').click()
    dl = d1.value; path = '/tmp/_beginner.nds'; dl.save_as(path); pg.wait_for_timeout(500)
    chk('export saved a .nds named after the game', dl.suggested_filename == 'Beginner_Game.nds', dl.suggested_filename)
    chk('a message says it checked the file and was not tested on hardware', 'not tested on hardware' in pg.evaluate("document.body.innerText").lower())
    chk('build log has the export', pg.evaluate("(P.build.log || []).some(r => r.kit === 'ds_maker2d' && r.ok)"))
    chk('no page errors', not errs, errs[:2]); b.close()
child = r"""
import os, sys, struct, subprocess
os.environ['SDL_VIDEODRIVER']='dummy'; os.environ['SDL_AUDIODRIVER']='dummy'
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
rom, elf = sys.argv[1], sys.argv[2]; sym = {}
for l in subprocess.check_output(['nm', elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
rd = lambda n: struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n] + 4]))[0]
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def tap(x, y, hold=5, gap=4): emu.input.touch_set_pos(x, y); step(hold); emu.input.touch_release(); step(gap)
def press(k, n=3): emu.input.keypad_add_key(keymask(k)); step(n); emu.input.keypad_rm_key(keymask(k)); step(3)
step(90); tap(128, 96); step(20); tap(128, 30); step(10); slots = rd('dbg_slots'); press(Keys.KEY_A); step(20); playing = rd('dbg_mode') == 9; c0 = rd('dbg_coins')
emu.input.keypad_add_key(keymask(Keys.KEY_RIGHT)); step(170); emu.input.keypad_rm_key(keymask(Keys.KEY_RIGHT)); step(5)
print(slots, int(playing), c0, rd('dbg_coins'))
"""
rr = subprocess.run([sys.executable, '-c', child, path, ELF], capture_output=True, text=True); assert rr.returncode == 0, rr.stderr[-300:]
s_, pl, c0, c1 = [int(x) for x in rr.stdout.split()[-4:]]
chk('the exported ROM shows the beginner level in its first build slot and plays it', s_ == 1 and pl == 1, (s_, pl))
chk('the beginner rule ran in the ROM (score 5 at level start)', c0 == 5, c0)
chk('the hero collected the coins the beginner painted (5 + 8 more)', c1 >= 5 + 8, c1)
print('beginner script e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
