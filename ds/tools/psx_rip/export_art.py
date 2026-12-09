#!/usr/bin/env python3
"""Export ALL art from an extracted Mr. Domino disc folder (owner's personal use; never committed).
usage: export_art.py <disc dir> <out dir>"""
import os,sys,struct,glob,math
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tmd import parse_tmd
from PIL import Image
disc,out=sys.argv[1],sys.argv[2]
def c15(w): return ((w&31)<<3,((w>>5)&31)<<3,((w>>10)&31)<<3)
def mk(p): os.makedirs(p,exist_ok=True); return p
# ---- TIM images
def tim(path):
    d=open(path,'rb').read();m,fl=struct.unpack('<II',d[:8]);p=8;bpp=fl&3;clut=None
    if fl&8:
        sz,x,y,w,h=struct.unpack('<IHHHH',d[p:p+12]);clut=[struct.unpack('<H',d[p+12+2*i:p+14+2*i])[0] for i in range(w*h)];p+=sz
    sz,x,y,w,h=struct.unpack('<IHHHH',d[p:p+12]);img=d[p+12:p+sz]
    if bpp==0:
        W=w*4;px=[];[px.extend((b&15,b>>4)) for b in img]
        im=Image.new('RGB',(W,h));pal=[c15(c) for c in (clut or [0]*16)[:16]];im.putdata([pal[i] for i in px[:W*h]]);return im
    if bpp==1:
        W=w*2;pal=[c15(c) for c in (clut or [0]*256)[:256]];im=Image.new('RGB',(W,h));im.putdata([pal[b] for b in img[:W*h]]);return im
    im=Image.new('RGB',(w,h));im.putdata([c15(struct.unpack('<H',img[2*i:2*i+2])[0]) for i in range(w*h)]);return im
n_tim=0
for p in glob.glob(disc+'/**/*.TIM',recursive=True):
    try:
        tim(p).save(os.path.join(mk(out+'/ui_images'),os.path.basename(os.path.dirname(p))+'_'+os.path.basename(p)[:-4]+'.png'));n_tim+=1
    except Exception as e: print('tim fail',p,e)
# ---- texture sheets (TH4 = 4bpp, 512 px wide)
n_tex=0
for st in sorted(glob.glob(disc+'/STAGE*')):
    sn=os.path.basename(st);palp=st+'/PALET'+sn[-2:]+'.BIN';pal=open(palp,'rb').read() if os.path.exists(palp) else None
    for p in sorted(glob.glob(st+'/*.TH4')):
        t=open(p,'rb').read();h=len(t)//256;px=[];[px.extend((b&15,b>>4)) for b in t]
        base=os.path.basename(p)[:-4]
        g=Image.new('L',(512,h));g.putdata([i*17 for i in px]);g.save(os.path.join(mk(out+'/textures_gray'),sn+'_'+base+'.png'))
        # colour versions: a handful of populated CLUTs from the stage palette rect
        if pal:
            shown=0
            for ci in range(0,len(pal)//32):
                ws=struct.unpack('<16H',pal[ci*32:ci*32+32])
                if len(set(ws))<6: continue
                if ci%11!=0: continue
                cl=[c15(w) for w in ws];im=Image.new('RGB',(512,h));im.putdata([cl[i] for i in px])
                im.save(os.path.join(mk(out+'/textures_color'),'%s_%s_palette%04d.png'%(sn,base,ci)));shown+=1
                if shown>=6: break
        n_tex+=1
# ---- models: OBJ (+ texture u/v), per object
def write_obj(path,o,name,tex):
    v=o['verts']
    with open(path,'w') as f:
        f.write('# %s  (units from the original; texture sheet: %s)\n'%(name,tex))
        for a in v: f.write('v %d %d %d\n'%(a[0],-a[1],a[2]))
        vt=[]
        for p in o['prims']:
            q=[(u/255.0,1-w/255.0) for u,w in p['uv']] if p['tex'] else [(0,0)]*4
            vt.append(q)
        for q in vt:
            for u,w in q: f.write('vt %.4f %.4f\n'%(u,w))
        k=0
        for p,q in zip(o['prims'],vt):
            idx=p['idx'];n=len(idx)
            if n==4: idx=[idx[0],idx[1],idx[3],idx[2]];ref=[0,1,3,2]
            else: ref=[0,1,2]
            f.write('f '+' '.join('%d/%d'%(i+1,k+r+1) for i,r in zip(idx,ref))+'\n');k+=len(q)
n_obj=0
for st in sorted(glob.glob(disc+'/STAGE*')):
    sn=os.path.basename(st)
    for t in glob.glob(st+'/*.TMD'):
        d=open(t,'rb').read()
        try: objs=parse_tmd(d)
        except AssertionError:
            n=struct.unpack('<I',d[:4])[0];offs=list(struct.unpack('<%dI'%n,d[4:4+4*n]))+[len(d)];objs=[]
            for i in range(n):
                try: objs+=parse_tmd(d[offs[i]:offs[i+1]])
                except Exception: pass
        b=os.path.basename(t)[:-4]
        for i,o in enumerate(objs):
            if o['verts']: write_obj(os.path.join(mk('%s/models_obj/%s_%s'%(out,sn,b)),'%s_%s_%03d.obj'%(sn,b,i)),o,b,'see textures_*/')
            n_obj+=1
print('tim',n_tim,'texture sheets',n_tex,'objects',n_obj)
