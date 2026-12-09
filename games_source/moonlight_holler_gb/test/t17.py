exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase'])
tick(90); pb.memory[SYM['_br_auto']] = 5
tap("a"); tick(10); tap("right"); tap("right"); tap("a")
k = 0; lastph = -1; shots = 0
while k < 120000:
    tick(4); k += 4
    p = ph()
    if p != lastph:
        print(k, "phase", p, "ladder", mem(SYM['_forge_objective']), "kinds", fighter(0)['kind'], fighter(1)['kind'], "wins", fighter(0)['wins'], fighter(1)['wins'], flush=True)
        lastph = p
        if p == 8: tap("a")
        if p == 9: tick(30); shot("ending"); break
        if p == 4 and fighter(1)['kind'] == 4 and shots == 0: tick(200); shot("boss"); shots = 1
import os; os._exit(0)
