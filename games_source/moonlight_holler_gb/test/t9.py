exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase'])
def setm(a, v): pb.memory[a] = v
def approach_and_jab(maxf=600):
    for k in range(maxf // 12):
        a, b = fighter(0), fighter(1)
        if ph() != 4: return
        fwd = "right" if b['x'] > a['x'] else "left"
        if abs(b['x'] - a['x']) > 26:
            press([fwd]); tick(10); release_all(); tick(2)
        else:
            tap("a", 2, 10)
tick(80); tap("a"); tick(20); tap("a"); tick(10); tap("a")
while ph() != 4: tick(1)
shot("r1")
setm(BF + 40 + 15, 6)
approach_and_jab()
print("after KO phase", ph(), fighter(0)['wins'], fighter(1))
tick(10); shot("ko")
while ph() not in (3, 4): tick(1)
print("round2 phase", ph(), "wins", fighter(0)['wins'])
while ph() != 4: tick(1)
setm(BF + 40 + 15, 6)
approach_and_jab()
for k in range(300):
    if ph() == 6: break
    tick(1)
print("finish phase?", ph()); tick(20); shot("finish")
# walk close then DP: F, D, DF + A
for k in range(20):
    a, b = fighter(0), fighter(1)
    fwd = "right" if b['x'] > a['x'] else "left"
    if abs(b['x'] - a['x']) > 28:
        press([fwd]); tick(6); release_all(); tick(1)
fwd = "right" if fighter(1)['x'] > fighter(0)['x'] else "left"
press([fwd]); tick(2); release_all(); press(["down"]); tick(2); press([fwd]); tick(2); press(["a"]); tick(3); release_all()
for k in range(30): tick(2)
shot("hoedown"); print("hoedown", mem(SYM['_br_hoedown']), fighter(1))
for k in range(400):
    if ph() == 2: break
    tick(1)
print("next vs phase", ph()); shot("vs2")
