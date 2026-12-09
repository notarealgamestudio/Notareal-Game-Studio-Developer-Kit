"""Textured software render of a TMD object with a TH4 page (grey ramp palette)."""
import math
from PIL import Image
def tex_page(th4,half=0):
    t=open(th4,'rb').read();im=Image.new('L',(256,512));px=[]
    for b in t: px+=[(b&15)*17,(b>>4)*17]
    im.putdata(px);return im
def render_tex(o,page,S=256,yaw=0.5,pitch=0.2,verts=None):
    v=verts or o['verts'];W=Image.new('RGB',(S,S),(40,40,60));pix=W.load()
    cx=sum(a[0] for a in v)/len(v);cy=sum(a[1] for a in v)/len(v);cz=sum(a[2] for a in v)/len(v)
    r=max(max(abs(a[0]-cx),abs(a[1]-cy),abs(a[2]-cz)) for a in v) or 1
    cy_,sy,cp,sp=math.cos(yaw),math.sin(yaw),math.cos(pitch),math.sin(pitch)
    P=[]
    for a in v:
        x,y,z=(a[0]-cx)/r,(a[1]-cy)/r,(a[2]-cz)/r
        x,z=x*cy_+z*sy,-x*sy+z*cy_
        y,z=y*cp-z*sp,y*sp+z*cp
        P.append((S/2+x*S*0.42,S/2+y*S*0.42,z))
    zb=[[1e9]*S for _ in range(S)];pg=page.load()
    def tri(a,b,c,ua,ub,uc):
        x0=int(min(a[0],b[0],c[0]));x1=int(max(a[0],b[0],c[0]))+1;y0=int(min(a[1],b[1],c[1]));y1=int(max(a[1],b[1],c[1]))+1
        d=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        if abs(d)<1e-6: return
        for y in range(max(y0,0),min(y1,S)):
            for x in range(max(x0,0),min(x1,S)):
                l1=((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/d;l2=((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/d;l3=1-l1-l2
                if l1<-0.001 or l2<-0.001 or l3<-0.001: continue
                z=l1*a[2]+l2*b[2]+l3*c[2]
                if z>=zb[y][x]: continue
                zb[y][x]=z;u=l1*ua[0]+l2*ub[0]+l3*uc[0];vv=l1*ua[1]+l2*ub[1]+l3*uc[1]
                g=pg[min(255,max(0,int(u))),min(511,max(0,int(vv)))];pix[x,y]=(g,g,g)
    for p in o['prims']:
        if not p['tex']: continue
        q=[P[i] for i in p['idx']];uv=p['uv']
        if len(q)==3: tri(q[0],q[1],q[2],uv[0],uv[1],uv[2])
        else: tri(q[0],q[1],q[2],uv[0],uv[1],uv[2]);tri(q[1],q[3],q[2],uv[1],uv[3],uv[2])
    return W
