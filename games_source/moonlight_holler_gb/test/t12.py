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
train(0)
seq([(["down"],3),(["down","right"],3),(["right"],2),(["right","a"],3)]); print("QCF+A", watch())
tick(60)
seq([(["right"],3),(["down"],3),(["down","right"],2),(["down","right","a"],3)]); print("DP+A", watch())
tick(80)
seq([(["down"],3),(["down","left"],3),(["left"],2),(["left","b"],3)]); print("QCB+B", watch())
tick(60)
seq([(["down"],3),(["right"],3),(["down"],3),(["right"],2),(["right","a"],3)]); print("SUPER", watch(60))
tick(80)
seq([(["a"],2)]); print("tap A", watch(20))
tick(30)
seq([(["a"],12)]); print("hold A", watch(30))
tick(30)
seq([(["down"],4),(["down","b"],2)]); print("crouch tap B", watch(20))
tick(30)
seq([(["right"],3),([],3),(["right"],20)]); f=fighter(0); print("run st", f['st'])
tick(30)
seq([(["left"],3),([],3),(["left"],4)]); print("dash st", [ (tick(1), fighter(0)['st'])[1] for k in range(6)])
# Bubba
release_all(); tick(30); tap("start"); tick(5); tap("select"); tick(30)
while ph() not in (0,): tick(1)
pb.memory[SYM['_br_phase']]
