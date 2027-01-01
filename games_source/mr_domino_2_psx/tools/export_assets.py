#!/usr/bin/env python3
"""Export OWNER-DISC assets for Mr. Domino 2 (personal fan project) into build_assets_local/.
Usage: export_assets.py <extracted disc dir containing CHARA/ STAGE01/ STAGE02/ STAGE03/ STAGE13/>
Uses ds/tools/psx_rip (tmd.py, dmn.py). Output is never committed (see .gitignore)."""
import sys,os,struct
HERE=os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0,os.path.join(HERE,'..','..','..','ds','tools','psx_rip'))
from tmd import parse_tmd
import dmn
disc=sys.argv[1];out=os.path.join(HERE,'..','build_assets_local');os.makedirs(out,exist_ok=True)
import math
# light for lit textured props (the original shades them with GTE lighting; white-CLUT props such as the stage 1
# chess pieces are otherwise flat white).  Measured from the original's screenshots (stage 1, red/white board,
# /tmp/origshots2/shot_11450.raw): the white pawn's base shows three faces whose normals are known from its model
# (STAGE01/C01.TMD models 4-7: the plinth has a flat top ring and 45 degree chamfers):
#   top ring     n=(0, 1, 0)           reads (189,155,153) in the screenshot
#   west chamfer n=(-0.894, 0.447, 0)  reads (144,118,116)
#   south chamfer n=(0, 0.894, -0.447) reads (164,139,139)
# Fitted to those three faces: shade = amb + dif * |N.L| in rgb units where 128 = full texture (the render pixel is
# 248 * rgb / 128), with amb 46, dif 59, direction (-0.115, 0.927, 0.357) (from above, a little to the west and
# toward the camera) and the pink material tint (0.975, 0.80, 0.79) of the pieces.  This makes a +Y face render
# (189,155,153) and the two chamfers (144,118,116) and (160,132,130).  World Y is up.
_LX, _LY, _LZ = -0.115, 0.927, 0.357
_LN = math.sqrt(_LX * _LX + _LY * _LY + _LZ * _LZ); _LX, _LY, _LZ = _LX / _LN, _LY / _LN, _LZ / _LN
_SH_AMB, _SH_DIF = 46, 59
_SH_TINT = (0.975, 0.80, 0.79)   # the stage 1 board pieces; (1,1,1) = neutral

def prim_shade(v, p, tint=_SH_TINT):
    """flat shade of a lit textured prim from its face normal (two-sided): rgb = tint * (amb + dif * |N.L|),
    clamped to 127 (128 = full texture; higher values clip to white on the PSX)"""
    a, b, c = v[p['idx'][0]], v[p['idx'][1]], v[p['idx'][2]]
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    wx, wy, wz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    nx, ny, nz = uy * wz - uz * wy, uz * wx - ux * wz, ux * wy - uy * wx
    l = math.sqrt(nx * nx + ny * ny + nz * nz)
    if l < 1e-9: return (127, 127, 127)
    d = abs((nx * _LX + ny * _LY + nz * _LZ) / l)
    s = _SH_AMB + _SH_DIF * d
    return tuple(max(0, min(127, int(t * s + 0.5))) for t in tint)

def pack_objs(objs, shade=False, tint=(1.0, 1.0, 1.0)):
    """model.bin: u32 nobj, per obj: u16 nv,u16 np, s16 cx,cy,cz,r, verts s16[4]*nv, prims 28B*np
    prim: u8 quad,u8 tex,u16 idx[4],u8 uv[8],u16 tsb,u16 clut,u8 rgb[3],u8 pad (=28 bytes)
    shade=True (props files): lit textured prims get rgb = their flat shade instead of neutral 128"""
    b=struct.pack('<I',len(objs))
    for o in objs:
        v=o['verts'];nv=len(v)
        if nv:
            mn=[min(a[k] for a in v) for k in range(3)];mx=[max(a[k] for a in v) for k in range(3)]
            c=[(mn[k]+mx[k])//2 for k in range(3)];c[1]=-c[1];r=int(max(((a[0]-c[0])**2+(a[1]-c[1])**2+(a[2]-c[2])**2)**.5 for a in v))+1
        else: c=[0,0,0];r=1
        if r>32767: r=32767       # stage 4's flag pole cap floats at y=20000: its culling radius would not fit s16
        b+=struct.pack('<HH4h',nv,len(o['prims']),*c,r)
        for a in v: b+=struct.pack('<4h',a[0],-a[1],a[2],0)   # world Y up (the camera matrix is the matching mirrored one)
        for p in o['prims']:
            idx=(p['idx']+[p['idx'][-1]]*4)[:4];uv=[x for q in p['uv'] for x in q]+[0]*8;uv=uv[:8]
            rgb=list(p['rgb'][0]) if p['rgb'] else [128,128,128]
            if p['tex'] and p['lit']: rgb=list(prim_shade(v, p, tint)) if shade else [128,128,128]
            b+=struct.pack('<BB4H8BHH3B3x',int(p['quad']),int(p['tex']),*idx,*uv,p['tsb'] or 0,p['clut'] or 0,*rgb)
    return b
def rd(p): return open(os.path.join(disc,p),'rb').read()
open(os.path.join(out,'floor.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE01/C01.TMD')), shade=True, tint=_SH_TINT))
open(os.path.join(out,'props.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE01/O01.TMD')), shade=True))
c13=rd('STAGE13/C13.TMD');n=struct.unpack('<I',c13[:4])[0];offs=list(struct.unpack('<%dI'%n,c13[4:4+4*n]))+[len(c13)]
open(os.path.join(out,'chars.bin'),'wb').write(pack_objs([parse_tmd(c13[offs[i]:offs[i+1]])[0] for i in range(5)]))
# animation: for DOMINO0k.DMN, the dense clips -> anim_k.bin: u16 nclips; per clip u16 nframes, u16 nv; frames
# s16[3]*nv.  nv is the character's own mesh count from C13.TMD (90, 120, 98, 88, 120), never a fixed 90.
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
for name,src in (('s1_0','STAGE01/B0100.TH4'),('s1_1','STAGE01/B0101.TH4'),('s1_2','STAGE01/B0102.TH4'),('s1_y256','STAGE01/B0109.TH4'),('pal','STAGE01/PALET01.BIN'),('char_tex','STAGE13/B1305.TH4')):
    open(os.path.join(out,name+'.bin'),'wb').write(rd(src))
# the original's floor-tile palettes: gradient ramps in row 25 of the palette rect (VRAM y 505), the same row in
# all six stage palettes.  The tile sprites are in STAGE13/B1305.TH4 (shipped as char_tex.bin, right half = tpage
# 14); their CLUTs are cols 8 (recover, mint + red cross), 15 (reset, pink R diamond), 6 (accel, blue chevrons),
# 7 (decel, orange zigzag) and 24 (hint, red target).  tiles.bin = those 5 x 16 halfwords.
_p1 = rd('STAGE01/PALET01.BIN')
open(os.path.join(out, 'tiles.bin'), 'wb').write(b''.join(
    _p1[2 * (25 * 704 + c * 16):2 * (25 * 704 + c * 16 + 16)] for c in (8, 15, 6, 7, 24)))
print('ok',os.listdir(out))

# stage 2 (the snack and candy shop): floor tiles, props, 5 texture pages + the y256 page, palette
open(os.path.join(out,'floor2.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE02/C02.TMD')), shade=True))
open(os.path.join(out,'props2.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE02/O02.TMD')), shade=True))
for k in range(5):
    open(os.path.join(out,'s2_%d.bin'%k),'wb').write(rd('STAGE02/B020%d.TH4'%k))
open(os.path.join(out,'s2_y256.bin'),'wb').write(rd('STAGE02/B0209.TH4'))
open(os.path.join(out,'pal2.bin'),'wb').write(rd('STAGE02/PALET02.BIN'))
print('stage 2 ok')

# stage 3 (grandpa's house): floor tiles, props, 5 texture pages + the y256 page, palette
open(os.path.join(out,'floor3.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE03/C03.TMD')), shade=True))
open(os.path.join(out,'props3.bin'),'wb').write(pack_objs(parse_tmd(rd('STAGE03/O03.TMD')), shade=True))
for k in range(5):
    open(os.path.join(out,'s3_%d.bin'%k),'wb').write(rd('STAGE03/B030%d.TH4'%k))
open(os.path.join(out,'s3_y256.bin'),'wb').write(rd('STAGE03/B0309.TH4'))
open(os.path.join(out,'pal3.bin'),'wb').write(rd('STAGE03/PALET03.BIN'))
print('stage 3 ok')

# stages 4-6 (the park, the amusement park, the town): floor tiles, props, texture pages + y256 page, palette
# (stage 6 has four texture pages: B0600..B0603)
for n, d in ((4, 'STAGE04'), (5, 'STAGE05'), (6, 'STAGE06')):
    open(os.path.join(out, 'floor%d.bin' % n), 'wb').write(pack_objs(parse_tmd(rd(d + '/C0%d.TMD' % n)), shade=True))
    open(os.path.join(out, 'props%d.bin' % n), 'wb').write(pack_objs(parse_tmd(rd(d + '/O0%d.TMD' % n)), shade=True))
    for k in range(5):
        fn = d + '/B0%d%02d.TH4' % (n, k)
        if os.path.exists(os.path.join(disc, fn)):
            open(os.path.join(out, 's%d_%d.bin' % (n, k)), 'wb').write(rd(fn))
    open(os.path.join(out, 's%d_y256.bin' % n), 'wb').write(rd(d + '/B0%d09.TH4' % n))
    open(os.path.join(out, 'pal%d.bin' % n), 'wb').write(rd(d + '/PALET0%d.BIN' % n))
print('stages 4-6 ok')

# floor height grid for stage 1 (50-unit cells, s16 height, -32768 = no floor)
def heights(tmd,X0=-2400,Z0=-3900,C=50,NX=113,NZ=144):
    tris=[]
    for o in parse_tmd(tmd):
        for p in o['prims']:
            q=[o['verts'][i] for i in p['idx']];tris.append((q[0],q[1],q[2]))
            if len(q)==4: tris.append((q[1],q[3],q[2]))
    H=[[-32768]*NX for _ in range(NZ)]
    for a,b,c in tris:
        xs=[a[0],b[0],c[0]];zs=[a[2],b[2],c[2]]
        d=(b[2]-c[2])*(a[0]-c[0])+(c[0]-b[0])*(a[2]-c[2])
        if abs(d)<1e-6: continue
        for gz in range(max(0,int((min(zs)-Z0)//C)),min(NZ,int((max(zs)-Z0)//C)+2)):
            for gx in range(max(0,int((min(xs)-X0)//C)),min(NX,int((max(xs)-X0)//C)+2)):
                x=X0+gx*C+C/2;z=Z0+gz*C+C/2
                l1=((b[2]-c[2])*(x-c[0])+(c[0]-b[0])*(z-c[2]))/d;l2=((c[2]-a[2])*(x-c[0])+(a[0]-c[0])*(z-c[2]))/d;l3=1-l1-l2
                if min(l1,l2,l3)<-0.02: continue
                y=int(-(l1*a[1]+l2*b[1]+l3*c[1]))
                if y>100: y=100      # chess pieces etc. are obstacles, not floor
                if y>H[gz][gx]: H[gz][gx]=y
    return struct.pack('<4h',X0,Z0,C,NX)+struct.pack('<h',NZ)+b''.join(struct.pack('<%dh'%NX,*r) for r in H)
open(os.path.join(out,'heights.bin'),'wb').write(heights(rd('STAGE01/C01.TMD')))
print('heights ok')

# the NOTAREAL splash (our own logo art, shown first as the studio rule says): made by the Domino Run asset tool
import subprocess
HERE = os.path.dirname(os.path.abspath(__file__))
try:
    subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'domino_run_psx', 'tools', 'make_assets.py'), out], check=True)
    import shutil
    shutil.move(os.path.join(out, 'splash.raw'), os.path.join(out, 'splash.bin'))   # CMakeLists wants <name>.bin
    print('splash ok', os.path.exists(os.path.join(out,'splash.bin')))
except Exception as e:
    print('splash FAILED (needs Pillow + the Domino Run asset tool):', e)

# the title screen: the real Mr. Domino model rendered as the title figure (tools/title_char.png, make_title_char.py),
# then our own 320x240 15-bit title picture (build_assets_local/titlebg.bin), drawn by make_title.py, and the
# crisp 2D Mr. Domino sprites for the title screen and the boot notice (titlespr.bin, noticespr.bin)
subprocess.run([sys.executable, os.path.join(HERE, 'make_title_char.py')], check=True)
subprocess.run([sys.executable, os.path.join(HERE, 'make_title.py'), out], check=True)
subprocess.run([sys.executable, os.path.join(HERE, 'make_hero_sprite.py'), out], check=True)

# the owner's music: the seven MP3s in the repo root become CD-DA WAVs in build_assets_local/music/ and
# src/bgm.h (CD track numbers and lengths); iso.xml puts the WAVs on the disc as audio tracks 2..8
subprocess.run([sys.executable, os.path.join(HERE, 'make_music.py')], check=True)

# the sound effects: SE tables (src/se.h) and the VAG bank (build_assets_local/se_bank.bin) from the disc's sound data
subprocess.run([sys.executable, os.path.join(HERE, 'make_se.py'), disc], check=True)
# AIDOM, the sixth character (the chrome domino, the factory's own machine): his own mesh, sheet and clips
subprocess.run([sys.executable, os.path.join(HERE, 'make_aidom.py')], check=True)
# the sequel's own stage art: floors, kerbs, scenery, gadgets, textures and palettes for all eight stages (stage 8
# is the hidden BATTLEFIELD bonus stage)
subprocess.run([sys.executable, os.path.join(HERE, 'gen_stage_art.py')], check=True)
# B1: the screen font atlas (heading and body faces from tools/fonts/Fredoka.ttf) -> build_assets_local/font.bin
subprocess.run([sys.executable, os.path.join(HERE, 'make_font.py')], check=True)
