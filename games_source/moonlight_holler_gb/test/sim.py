exec(open('brawl_run.py').read())
import collections, itertools
def ph(): return mem(SYM['_br_phase'])
tick(90)
pb.memory[SYM['_br_auto']] = 2
results = []
import sys
pairs = eval(sys.argv[2])
movecount = collections.Counter()
for p, q in pairs:
    while ph() != 0: tick(1)
    tick(5)
    # cursor to VERSUS
    tap("up"); tap("up"); tap("up"); tap("down"); tap("a"); tick(10)
    for k in range(p): tap("right")
    tap("a"); tick(10)
    # rival: cursor starts at 0 (or 1 if p==0)
    start = 1 if p == 0 else 0
    cur = start
    while cur != q:
        tap("right"); cur = (cur + 1) % 5
    tap("a"); tick(5); tap("a")
    frames = 0; last = [None, None]; rounds = []
    rf = 0; stuck = 0
    while True:
        tick(3); frames += 3; rf += 3
        if ph() == 0 or frames > 40000: break
        for i in range(2):
            f = fighter(i)
            key = (f['st'], f['mv'])
            if f['st'] in (2, 3) and f['mv'] != 255 and key != last[i]:
                movecount[(f['kind'], f['mv'])] += 1
            last[i] = key
        if ph() == 7 and rf > 50:
            rounds.append((rf, fighter(0)['hp'], fighter(1)['hp'])); rf = -100000
        if ph() == 3: rf = 0
    w0, w1 = fighter(0)['wins'], fighter(1)['wins']
    results.append((p, q, w0, w1, frames, rounds))
    print(p, q, "wins", w0, w1, "frames", frames, "rounds", rounds, flush=True)
print(sorted(movecount.items()))
