#!/usr/bin/env python3
"""Export OWNER-DISC assets for Mr. Domino 2 (personal fan project) into build_assets_local/.
Usage: export_assets.py <extracted disc dir containing CHARA/ STAGE01/ STAGE13/>
Uses ds/tools/psx_rip (tmd.py, dmn.py). Output is never committed (see .gitignore)."""
import sys,os,struct
HERE=os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0,os.path.join(HERE,'..','..','..','ds','tools','psx_rip'))
from tmd import parse_tmd
import dmn
disc=sys.argv[1];out=os.path.join(HERE,'..','build_assets_local');os.makedirs(out,exist_ok=True)
def pack_objs(objs):
    """model.bin: u32 nobj, per obj: u16 nv,u16 np, s16 cx,cy,cz,r, verts s16[4]*nv, prims 28B*np
    prim: u8 quad,u8 tex,u16 idx[4],u8 uv[8],u16 tsb,u16 clut,u8 rgb[3],u8 pad (=28 bytes)"""
    b=struct.pack('<I',len(objs))
    for o in objs:
        v=o['verts'];nv=len(v)
        if nv:
            mn=[min(a[k] for a in v) for k in range(3)];mx=[max(a[k] for a in v) for k in range(3)]
            c=[(mn[k]+mx[k])//2 for k in range(3)];c[1]=-c[1];r=int(max(((a[0]-c[0])**2+(a[1]-c[1])**2+(a[2]-c[2])**2)**.5 for a in v))+1
        else: c=[0,0,0];r=1
        b+=struct.pack('<HH4h',nv,len(o['prims']),*c,r)
        for a in v: b+=struct.pack('<4h',a[0],-a[1],a[2],0)   # world Y up (the camera matrix is the matching mirrored one)
        for p in o['prims']:
            idx=(p['idx']+[p['idx'][-1]]*4)[:4];uv=[x for q in p['uv'] for x in q]+[0]*8;uv=uv[:8]
            rgb=list(p['rgb'][0]) if p['rgb'] else [128,128,128]
            if p['tex'] and p['lit']: rgb=[128,128,128]
            b+=struct.pack('<BB4H8BHH3B3x',int(p['quad']),int(p['tex']),*idx,*uv,p['tsb'] or 0,p['clut'] or 0,*rgb)
    return b
def rd(p): return open(os.path.join(disc,p),'rb').read()
open(os.path.join(out,'floor.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE01/C01.TMD'))))
open(os.path.join(out,'props.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE01/O01.TMD'))))
c13=rd('STAGE13/C13.TMD');n=struct.unpack('<I',c13[:4])[0];offs=list(struct.unpack('<%dI'%n,c13[4:4+4*n]))+[len(c13)]
open(os.path.join(out,'chars.bin'),'wb').write(pack_objs([parse_tmd(c13[offs[i]:offs[i+1]])[0] for i in range(5)]))
# animation: for DOMINO0k.DMN, chunks with 90-vertex frames -> anim_k.bin: u16 nclips; per clip u16 nframes; frames s16[3]*90
for k in range(1,6):
    x=rd('CHARA/DOMINO0%d.DMN'%k);clips=[]
    for i,ty,c in dmn.chunks(x):
        fr=dmn.frames(c)
        if fr: clips.append(fr)
    b=struct.pack('<H',len(clips))
    for fr in clips:
        b+=struct.pack('<HH',len(fr),len(fr[0]))
        for f in fr:
            for d in f: b+=struct.pack('<3h',d[0],-d[1],d[2])
    open(os.path.join(out,'anim_%d.bin'%k),'wb').write(b)
    print('anim',k,[len(c) for c in clips])
# textures: stage 1 pages (3 x 64KB) + casino y256 page, palette rect, character page
for name,src in (('s1_0','STAGE01/B0100.TH4'),('s1_1','STAGE01/B0101.TH4'),('s1_2','STAGE01/B0102.TH4'),('s1_y256','STAGE01/B0109.TH4'),('pal','STAGE01/PALET01.BIN'),('char_tex','STAGE13/B1301.TH4')):
    open(os.path.join(out,name+'.bin'),'wb').write(rd(src))
print('ok',os.listdir(out))
