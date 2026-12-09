"""DMN vertex-morph animation reader (Mr. Domino fan project).
File: u32 table_size, 16x u32 (type<<24|offset), end. Each chunk = 12-byte header then frames;
frame = [u32 count(90)][count x (int16 dx,dy,dz,pad)], frames 732 bytes apart (8 extra bytes/frame).
Pose = base TMD vertices (C13.TMD entry n) + per-vertex delta. Chunks 0-2,4,5,7 are 90-vertex
(Domino); 3 and 6 have other vertex counts and are still unmapped."""
import struct
def chunks(x):
    t=struct.unpack('<19I',x[:0x4c]);ch=[(w>>24,w&0xffffff) for w in t[1:17]]
    for i,(ty,o) in enumerate(ch):
        e=ch[i+1][1] if i<15 else len(x);yield i,ty,x[o:e]
def frames(c):
    out=[]
    for p in range(12,len(c)-3,4):
        n=struct.unpack('<I',c[p:p+4])[0]
        if n==90 and p+4+n*8<=len(c): out.append([struct.unpack('<3h',c[p+4+i*8:p+4+i*8+6]) for i in range(n)])
    return out
