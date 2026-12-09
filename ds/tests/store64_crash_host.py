# Convenience Store 64 (engine/store64, N64 core) traffic crashes on the PC host build.
# Proves three things the owner asked for: a car that reaches the player knocks them down and throws them,
# a car that reaches a pedestrian knocks the body down and slides it, and an NPC car cannot pass through
# the player's car. Effects are counted by the particle pool in source/st_fx.h.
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

def run(frames, env):
    e = dict(os.environ); e.update(env); e.setdefault('ST_MIN', '540')
    e.setdefault('ST_KEYS', '100-102:START')
    return subprocess.run([BIN, str(frames)], capture_output=True, text=True, env=e).stderr

# ---- a traffic car reaches the player on foot: knockdown, damage, throw, particles, the car is stopped
out = run(500, {'ST_HITCAR': '400'})
rows = re.findall(r'HITRESULT f\+(\d+) down (\d+) health (\d+) fx (\d+) carspeed ([\d.]+) player ([\d.-]+),([\d.-]+)', out)
hit = [r for r in rows if 40 <= int(r[0]) <= 60]
chk('the traffic car runs at the player (setup printed)', 'HITSET' in out)
chk('the player is knocked down by the car', bool(hit) and int(hit[0][1]) > 0)
chk('the car hurts the player', bool(hit) and int(hit[0][2]) < 100)
chk('the crash throws sparks, glass, smoke or debris', bool(hit) and int(hit[0][3]) > 0)
chk('the car is stopped by the player it hit', bool(hit) and float(hit[0][4]) < 6.0)
first, last = (hit[0], rows[-1]) if hit else (None, None)
chk('the knocked-down player slides along the road', bool(first) and
    abs(float(last[5]) - float(first[5])) + abs(float(last[6]) - float(first[6])) > 0.5)

# ---- a car reaches a pedestrian: the body goes down, slides, and the hit throws particles
out = run(440, {'ST_HITPED': '400'})
m = re.search(r'PEDRESULT down (\d+) moved ([\d.]+) fx (\d+)', out)
chk('a car knocks a pedestrian down', bool(m) and int(m.group(1)) == 1)
chk('the pedestrian is thrown along the road', bool(m) and float(m.group(2)) > 0.5)
chk('the pedestrian hit throws particles', bool(m) and int(m.group(3)) > 0)

# ---- an NPC car drives at the player's stopped car: it must not pass through it
out = run(450, {'ST_CARPASS': '400'})
m = re.search(r'PASSRESULT gap ([\d.]+) dmg (\d+) fx (\d+) npcspeed ([\d.]+)', out)
chk('an NPC car does not pass through the player car', bool(m) and float(m.group(1)) > 3.0)

print('\n%d passed, %d failed' % (ok, bad))
sys.exit(1 if bad else 0)
