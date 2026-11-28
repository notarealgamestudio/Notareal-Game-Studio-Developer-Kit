# Convenience Store 64, Mission 1 "The Night Shift" (engine/w3soft store mode) on the host build.
# Proves the story chain end to end: title -> brief -> clock in -> stock -> mop -> ring up -> 3 thieves ->
# the scripted fourth thief -> the street -> the car accident cutscene -> Dr. Vane -> mission complete.
# Also proves the sandbox (no mission flag) is untouched.
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # ds/
BIN = '/tmp/w3host_m1_test'
ok = bad = 0
def chk(n, c):
    global ok, bad; ok += bool(c); bad += not c; print('PASS' if c else 'FAIL', n)

def build_block(mission):
    cfg = "{title:'CONVENIENCE STORE 64',shiftSeconds:300" + (',mission:1' if mission else '') + '}'
    code = ('const W=require("./kit/nrworld3d.js"),fs=require("fs");'
            'fs.writeFileSync("/tmp/cs64_m1_test.bin",Buffer.from(W.build({arcade:{mode:"store3d",cfg:' + cfg + '}}).block));')
    subprocess.run(['node', '-e', code], cwd=ROOT, check=True)

def run(frames, keys='', env=None, data='/tmp/cs64_m1_test.bin'):
    e = dict(os.environ); e.pop('W3DBG', None); e.update(env or {})
    return subprocess.run([BIN, data, str(frames), '--', keys], capture_output=True, text=True, env=e)

r = subprocess.run(['gcc', '-O1', '-w', '-o', BIN, 'engine/w3soft/source/host.c', '-lm'], cwd=ROOT, capture_output=True, text=True)
chk('the store host build compiles', r.returncode == 0)
if r.returncode:
    print(r.stderr[-2000:]); sys.exit(1)

def steps(out):
    return [(int(m[1]), int(m[2]), int(m[3])) for m in re.finditer(r'M1STEP f(\d+) step (\d+) caught (\d+)', out.stderr)]

# ---- the title screen waits for the player, and the official title is in the data
build_block(True)
r = run(40, '')
s0 = steps(r)
chk('boot lands on the title screen and waits (no input, no shift)', len(s0) == 1 and s0[0][1] == 0 and s0[0][2] == 0)

# ---- the whole mission, driven by real game actions plus the test hooks (catch 3, mop, page turns)
r = run(17000,
        '520-522:A;720-722:A;1100-1102:A;1500-1502:A;1900-1902:A;2300-2302:A;2700-2702:A;3100-3102:A;3500-3502:A;3900-3902:A;4300-4302:A',
        {'W3M1AUTO': '1', 'W3M1CATCH': '3', 'W3M1MOP': '1',
         'W3POS': '500:-12.6:9.8:3.14,700:-8:-3.2:3.14,1000:8:-4.4:3.14'})
seen = [s[1] for s in steps(r)]
order = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
chk('the story runs in order: brief, clock in, stock, clean, serve, thieves, fourth, chase, accident, both cutscenes, done',
    seen == order)
chk('the three mission thieves are counted before the fourth appears', any(s[1] == 7 and s[2] == 3 for s in steps(r)))
chk('the fourth thief runs and the accident plays (step 9)', 9 in seen)
chk('the first cutscene plays (step 10) and Dr. Vane follows (step 11)', 10 in seen and 11 in seen)
chk('the mission finishes (step 12)', seen and seen[-1] == 12)
chk('the shift did not end early while the story was running', 'SHIFT OVER' not in r.stdout)

# ---- without the flag the same world is still the open shift sandbox
build_block(False)
r = run(400, '')
chk('sandbox exports (no mission flag) never enter the story chain', steps(r) == [])

print('convenience store 64 mission 1', ok, 'pass', bad, 'fail')
sys.exit(1 if bad else 0)
