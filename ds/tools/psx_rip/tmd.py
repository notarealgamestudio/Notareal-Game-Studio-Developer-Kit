"""Sony PSX TMD parser (used to read an owner's own disc for a personal fan project).
Yields objects: dict(verts=[(x,y,z)], prims=[dict(kind,idx,uv,rgb,tsb,clut)])"""
import struct
def parse_tmd(d):
    magic,flags,n=struct.unpack('<3I',d[:12])
    assert magic==0x41,'not TMD'
    base=12 if flags&1==0 else 0
    objs=[]
    for i in range(n):
        vt,nv,nt,nn,pt,npr,sc=struct.unpack('<7I',d[12+i*28:12+i*28+28])
        vt+=base;pt+=base
        verts=[struct.unpack('<3h',d[vt+j*8:vt+j*8+6]) for j in range(nv)]
        prims=[];p=pt
        for j in range(npr):
            olen,ilen,flag,mode=struct.unpack('<4B',d[p:p+4]);p+=4
            code=mode>>5;opt=mode&31
            body=d[p:p+ilen*4];p+=ilen*4
            if code!=1: continue  # only polygons
            quad=bool(opt&8);tex=bool(opt&4);gour=bool(opt&16)
            lit=not (flag&1)
            nvx=4 if quad else 3
            o=0;uv=[];rgb=[];tsb=clut=None
            if tex:
                u0,v0,clut,u1,v1,tsb=struct.unpack('<BBHBBH',body[:8])
                uv=[(u0,v0),(u1,v1),(body[8],body[9])]
                if quad: uv.append((body[12],body[13]))
                o=12 if quad else 8+4
                o=16 if quad else 12
            if not lit: nrgb=nvx if gour else 1
            elif tex: nrgb=0
            else: nrgb=nvx if (flag&4 or gour and False) else 1
            for k in range(nrgb): rgb.append(tuple(body[o+k*4:o+k*4+3]))
            o+=nrgb*4
            vals=struct.unpack('<%dH'%((len(body)-o)//2),body[o:o+(len(body)-o)//2*2])
            if not lit: idx=list(vals[:nvx])
            elif gour: idx=[vals[k*2+1] for k in range(nvx)]
            else: idx=list(vals[1:1+nvx])
            prims.append(dict(lit=lit,quad=quad,tex=tex,gour=gour,idx=idx,uv=uv,rgb=rgb,tsb=tsb,clut=clut,opt=opt))
        objs.append(dict(verts=verts,prims=prims,scale=sc))
    return objs
if __name__=='__main__':
    import sys
    d=open(sys.argv[1],'rb').read();ob=parse_tmd(d)
    for i,o in enumerate(ob[:int(sys.argv[2]) if len(sys.argv)>2 else 10]):
        v=o['verts'];print(i,len(v),len(o['prims']),o['scale'],
          [(min(a[k] for a in v),max(a[k] for a in v)) for k in range(3)] if v else None, set(p['opt'] for p in o['prims']))
