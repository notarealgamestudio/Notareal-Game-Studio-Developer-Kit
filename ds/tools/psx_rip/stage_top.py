"""Top-down plot of a stage's C??.TMD floor tiles (world coords). usage: stage_top.py C01.TMD out.png"""
import sys;sys.path.insert(0,'.')
from tmd import parse_tmd
from PIL import Image,ImageDraw
ob=parse_tmd(open(sys.argv[1],'rb').read())
allv=[v for o in ob for v in o['verts']]
xs=[v[0] for v in allv];zs=[v[2] for v in allv]
S=900;x0,x1,z0,z1=min(xs),max(xs),min(zs),max(zs);sc=(S-40)/max(x1-x0,z1-z0)
im=Image.new('RGB',(S,S),(25,25,35));dr=ImageDraw.Draw(im)
for i,o in enumerate(ob):
    for p in o['prims']:
        pts=[o['verts'][k] for k in p['idx']]
        if len(pts)==4: pts=[pts[0],pts[1],pts[3],pts[2]]
        dr.polygon([(20+(q[0]-x0)*sc,20+(q[2]-z0)*sc) for q in pts],fill=(60+(i*37)%150,90+(i*53)%120,120+(i*71)%100),outline=(0,0,0))
im.save(sys.argv[2])
