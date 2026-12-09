# Convenience Store 64 (engine/store64, N64 core): pedestrian personalities on the PC host build.
# Proves that an unnamed pedestrian has a personality with its own lines, that a hothead fights back,
# and that a coward cowers instead of swinging. ST_NPC places one pedestrian 1.6 m in front of the
# player; ST_PERS picks the personality index (0 coward, 1 hothead, 2 strange, 3 smartass, 4 kind, 5 loudmouth).
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # ds/
BIN = '/tmp/store64_crash_host'
ok = bad = 0
def chk(n, c):
    global ok, bad; ok += bool(c); bad += not c; print('PASS' if c else 'FAIL', n)

r = subprocess.run(['gcc', '-O1', '-w', '-o', BIN, 'engine/store64/source/host.c', '-lm'], cwd=ROOT, capture_output=True, text=True)
chk('the store64 host build compiles', r.returncode == 0)
if r.returncode:
    print(r.stderr[-2000:]); sys.exit(1)

def run(env, keys, frames=520):
    e = dict(os.environ); e.update(env); e['ST_MIN'] = '540'
    e['ST_KEYS'] = '100-102:START;405-408:' + keys
    return subprocess.run([BIN, str(frames)], capture_output=True, text=True, env=e).stderr

def result(out):
    m = re.search(r'NPCRESULT fight (\d+) cower (\d+) down (\d+) hp (\d+) health (\d+) who \[([^\]]*)\] line \[([^\]]*)\]', out)
    return m.groups() if m else None

# ---- a hothead fights back: stays on their feet, swings, and hurts the player
out = run({'ST_NPC': '400', 'ST_PERS': '1'}, 'RELOAD')
g = result(out)
chk('a hothead is placed and reacts', g is not None)
chk('the hothead fights back instead of going down', g is not None and int(g[0]) > 0 and int(g[2]) == 0)
chk('the hothead says a line of their own', g is not None and g[5] == 'HOTHEAD' and len(g[6]) > 8)
chk('the hothead hurts the player', g is not None and int(g[4]) < 100)

# ---- a coward cowers: no swing, a line, and the player keeps full health
out = run({'ST_NPC': '400', 'ST_PERS': '0'}, 'RELOAD')
g = result(out)
chk('a coward is placed and reacts', g is not None)
chk('the coward cowers instead of swinging', g is not None and int(g[1]) > 0 and int(g[0]) == 0)
chk('the coward says a line of their own', g is not None and g[5] == 'NERVE-RACKED GUY' and len(g[6]) > 8)
chk('the coward does not hurt the player', g is not None and int(g[4]) == 100)

# ---- the same pedestrian has a personality when you just talk to them
out = run({'ST_NPC': '400', 'ST_PERS': '4'}, 'KICK')
g = result(out)
chk('a kind stranger answers with their own voice', g is not None and g[5] == 'KIND STRANGER' and len(g[6]) > 8)

print('\n%d passed, %d failed' % (ok, bad))
sys.exit(1 if bad else 0)
