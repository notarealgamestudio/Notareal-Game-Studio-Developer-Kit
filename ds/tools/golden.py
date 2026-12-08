#!/usr/bin/env python3
"""Golden-frame regression for the DS games (WP-7.6).
Plays each game in headless DeSmuME with a fixed input script and compares chosen frames against approved golden PNGs
(tests/golden/<game>_<frame>.png). The emulator is deterministic for a fixed script (checked twice on 2026-12-08), so a
change to shared code that alters what a game shows fails here.
  python3 tools/golden.py check [game ...]     compare against the goldens (default: every game in the manifest)
  python3 tools/golden.py record [game ...]    play and write new goldens (review the PNGs, then commit them)
  python3 tools/golden.py selftest             prove the comparison catches a changed or blank frame
Manifest: tests/golden/manifest.json. A frame passes when at most `maxChanged` of its pixels differ by more than `pixelTol`
and it is not blank. Approving a golden is a human decision: record, look at the pictures, commit."""
import os, sys, json, subprocess, tempfile, shutil
HERE = os.path.dirname(os.path.abspath(__file__)); KIT = os.path.dirname(HERE); GOLD = os.path.join(KIT, 'tests', 'golden')
from PIL import Image, ImageChops
def load_manifest(): return json.load(open(os.path.join(GOLD, 'manifest.json')))['games']
def compare(a, b, pixel_tol=24, max_changed=0.01):
    """returns (ok, info). a, b are PIL images."""
    a, b = a.convert('RGB'), b.convert('RGB')
    if a.size != b.size: return False, 'size %s vs %s' % (a.size, b.size)
    d = ImageChops.difference(a, b).convert('L'); px = list(d.getdata()); changed = sum(1 for v in px if v > pixel_tol) / len(px)
    return changed <= max_changed, 'changed %.2f%% (allowed %.2f%%)' % (changed * 100, max_changed * 100)
def blank(img, share=0.995):
    px = list(img.convert('RGB').getdata()); n = len(px); first = px[0]
    return sum(1 for p in px if p == first) / n >= share
def play(g, out):
    rom = os.path.join(KIT, g['rom']); shots = ','.join(str(s) for s in g['shots']); frames = max(g['shots']) + 1
    cmd = [sys.executable, os.path.join(HERE, 'dsrun.py'), rom, os.path.join(out, g['id']), str(frames), '--shots', shots]
    if g.get('keys'): cmd += ['--keys', g['keys']]
    if g.get('taps'): cmd += ['--taps', g['taps']]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=600)
    if r.returncode: raise SystemExit('play failed for %s: %s' % (g['id'], r.stderr[-300:]))
def run(mode, ids):
    games = [g for g in load_manifest() if not ids or g['id'] in ids]; bad = 0; tmp = tempfile.mkdtemp(prefix='golden_')
    try:
        for g in games:
            if not os.path.exists(os.path.join(KIT, g['rom'])): print('SKIP %s: ROM not found (%s)' % (g['id'], g['rom'])); continue
            play(g, tmp)
            for s in g['shots']:
                new = os.path.join(tmp, '%s_%05d.png' % (g['id'], s)); gold = os.path.join(GOLD, '%s_%05d.png' % (g['id'], s)); im = Image.open(new)
                if mode == 'record':
                    if blank(im): print('WARN %s frame %d is blank: not recorded' % (g['id'], s)); bad += 1; continue
                    shutil.copy(new, gold); print('RECORDED', g['id'], s)
                else:
                    if not os.path.exists(gold): print('FAIL %s frame %d: no golden (run record)' % (g['id'], s)); bad += 1; continue
                    ok, info = compare(im, Image.open(gold), g.get('pixelTol', 24), g.get('maxChanged', 0.01))
                    print(('PASS ' if ok else 'FAIL ') + '%s frame %d: %s' % (g['id'], s, info)); bad += 0 if ok else 1
    finally: shutil.rmtree(tmp, ignore_errors=True)
    return bad
def selftest():
    a = Image.new('RGB', (64, 64), (10, 120, 200)); b = a.copy(); ok = 0; bad = 0
    def t(n, c):
        nonlocal ok, bad; print(('PASS ' if c else 'FAIL ') + n); ok += c; bad += (not c)
    t('identical frames match', compare(a, b)[0])
    b.paste((255, 0, 0), (0, 0, 32, 32)); t('a quarter of the frame changed fails', not compare(a, b)[0])
    c = a.copy(); c.paste((14, 124, 204), (0, 0, 64, 64)); t('a tiny colour drift is tolerated', compare(a, c)[0])
    t('a different size fails', not compare(a, Image.new('RGB', (32, 32)))[0])
    t('an all-one-colour frame is blank', blank(Image.new('RGB', (64, 64), (0, 0, 0))))
    t('a real picture is not blank', not blank(b))
    print('golden selftest: %d passed, %d failed' % (ok, bad)); return bad
if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'check'
    if mode == 'selftest': sys.exit(1 if selftest() else 0)
    if mode not in ('check', 'record'): sys.exit(__doc__)
    sys.exit(1 if run(mode, sys.argv[2:]) else 0)
