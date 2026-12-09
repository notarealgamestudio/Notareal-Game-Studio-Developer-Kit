import sys, struct
from pyboy import PyBoy
ROM = sys.argv[1]
OUT = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith("[") else "/tmp/br"
SYM = {}
for line in open(ROM.replace("moonlight-holler.gb", "game.noi")):
    p = line.split()
    if len(p) == 3 and p[0] == "DEF":
        SYM[p[1]] = int(p[2], 16)
BF = SYM["_bf"]
pb = PyBoy(ROM, window="null", cgb=True)
pb.set_emulation_speed(0)
held = set()
def press(btns):
    for b in btns:
        if b not in held:
            pb.button_press(b); held.add(b)
def release_all():
    for b in list(held):
        pb.button_release(b)
    held.clear()
def tick(n=1):
    for _ in range(n): pb.tick()
def mem(a): return pb.memory[a]
def s16(a): v = mem(a) | mem(a+1) << 8; return v - 65536 if v & 0x8000 else v
def fighter(i):
    b = BF + i*40
    return dict(x=s16(b)>>4, y=s16(b+2)>>4, kind=mem(b+8), face=mem(b+10), st=mem(b+11), mv=mem(b+12),
                hp=mem(b+15), meter=mem(b+16), combo=mem(b+21), pose=mem(b+25), wins=mem(b+32))
def shot(name):
    pb.screen.image.save(f"{OUT}_{name}.png")
def tap(b, hold=2, gap=4):
    press([b]); tick(hold); release_all(); tick(gap)
