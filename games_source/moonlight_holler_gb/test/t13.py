exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase'])
def seq(steps):
    # steps: list of (buttons, frames)
    for btns, n in steps:
        release_all(); press(btns); tick(n)
    release_all()
def watch(n=40):
    seen = []
    for k in range(n):
        tick(1); f = fighter(0)
        if f['mv'] != 255 and (not seen or seen[-1] != f['mv']): seen.append(f['mv'])
    return seen
def train(kind):
    while ph() != 0: tick(1)
    tick(5)
    tap("up"); tap("up"); tap("up"); tap("down"); tap("down"); tap("a"); tick(10)
    for k in range(kind): tap("right")
    tap("a"); tick(10); tap("a"); tick(5); tap("a")
    while ph() != 4: tick(1)
    tick(20)
tick(90)
train(2)
for k in range(25):
    if abs(fighter(0)['x']-fighter(1)['x']) < 26: break
    press(["right"]); tick(4)
release_all(); tick(10)
seq([(["left"],3),(["down","left"],2),(["down"],2),(["down","right"],2),(["right"],1),(["right","a"],3)]); print("HCF+A", watch(), fighter(1)['st'])
tick(120)
seq([(["left"],45),(["right"],2),(["right","a"],3)]); print("charge B,F+A", watch())
tick(90)
seq([(["down"],3),(["down","right"],3),(["right"],2),(["right","b"],3)]); print("QCF+B", watch())
import sys; sys.stdout.flush(); import os; os._exit(0)
