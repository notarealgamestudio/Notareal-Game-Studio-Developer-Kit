import sys
sys.path.insert(0,'test')
from mkinput import script
def build(menu_moves, gameplay, out, start=200):
    ev=[(160,'S'),(200,'S'),(300,'S'),(330,'D'),(345,'D'),(365,'A')]
    f=480
    for mv in menu_moves: ev.append((f,mv)); f+=14
    ev.append((f+10,'A'))
    g=f+220
    for (t,b,h) in gameplay: ev.append((g+t,b,'-',h))
    script(ev,out); return g
if __name__=='__main__':
    g=build(['D']*7,[(0,'U',60),(70,'UR',40),(120,'B',30),(160,'UL',50),(220,'UB',80),(320,'RB',60)],'test/in_3d_rl.txt')
    print(g)
