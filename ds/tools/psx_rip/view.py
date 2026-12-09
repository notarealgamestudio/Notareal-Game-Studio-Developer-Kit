import sys,math;sys.path.insert(0,'.')
from tmd import parse_tmd
from PIL import Image,ImageDraw
def render_obj(o,S=120,yaw=0.6,pitch=0.5):
    im=Image.new('RGB',(S,S),(30,30,40));dr=ImageDraw.Draw(im)
    v=o['verts']
    if not v: return im
    cx=sum(a[0] for a in v)/len(v);cy=sum(a[1] for a in v)/len(v);cz=sum(a[2] for a in v)/len(v)
    r=max(max(abs(a[0]-cx),abs(a[1]-cy),abs(a[2]-cz)) for a in v) or 1
    cyw,syw,cp,sp=math.cos(yaw),math.sin(yaw),math.cos(pitch),math.sin(pitch)
    def pr(a):
        x,y,z=(a[0]-cx)/r,(a[1]-cy)/r,(a[2]-cz)/r
        x,z=x*cyw+z*syw,-x*syw+z*cyw
        y,z=y*cp-z*sp,y*sp+z*cp
        return (S/2+x*S*0.42,S/2+y*S*0.42,z)
    P=[pr(a) for a in v];fs=[]
    for p in o['prims']:
        pts=[P[i] for i in p['idx']]
        if len(pts)==4: pts=[pts[0],pts[1],pts[3],pts[2]]
        z=sum(q[2] for q in pts)/len(pts)
        ax,ay=pts[1][0]-pts[0][0],pts[1][1]-pts[0][1];bx,by=pts[2][0]-pts[0][0],pts[2][1]-pts[0][1]
        n=abs(ax*by-ay*bx)
        c=p['rgb'][0] if p['rgb'] else (160,160,160)
        if p['tex'] or max(c)<8: c=(150,170,190)
        fs.append((z,pts,c))
    for z,pts,c in sorted(fs,key=lambda t:-t[0]):
        dr.polygon([(q[0],q[1]) for q in pts],fill=c,outline=(0,0,0))
    return im
if __name__=='__main__':
    ob=parse_tmd(open(sys.argv[1],'rb').read());a=int(sys.argv[3]);b=int(sys.argv[4]);cols=10
    S=120;n=b-a;rows=(n+cols-1)//cols;sh=Image.new('RGB',(cols*S,rows*S))
    for k,i in enumerate(range(a,min(b,len(ob)))):
        sh.paste(render_obj(ob[i],S),((k%cols)*S,(k//cols)*S))
    sh.save(sys.argv[2])
