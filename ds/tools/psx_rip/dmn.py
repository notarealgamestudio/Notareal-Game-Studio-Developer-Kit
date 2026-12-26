"""DMN vertex-morph animation reader (Mr. Domino fan project).
File: u32 table_size, 16x u32 (type<<24|offset), end. Each chunk = 12-byte header then frames.
A dense clip's frames start at chunk offset 12: frame = [u32 vertex_count][vertex_count x (int16 dx,dy,dz,pad)]
followed by 8 bytes of metadata (0). Frames are 12 + vertex_count*8 bytes apart; the last frame has no metadata.
The morphing vertex count matches the character's own mesh (C13.TMD entry n): 90 Mr. Domino, 120 Miss Domino and
DAM?0, 98 Bruce, 88 Pierre.  Chunk types 3 and 6 also hold partial/sparse clips (sub-part morphs) that do not use
this layout; frames() returns [] for them.  Pose = base TMD vertices (C13.TMD entry n) + per-vertex delta.
"""
import struct
def chunks(x):
    t=struct.unpack('<19I',x[:0x4c]);ch=[(w>>24,w&0xffffff) for w in t[1:17]]
    for i,(ty,o) in enumerate(ch):
        e=ch[i+1][1] if i<15 else len(x);yield i,ty,x[o:e]
def frames(c, nv=None):
    """Decode a dense clip's frames.  nv=None takes the vertex count from the first frame (per character);
    pass nv to require that count.  Returns [frames][vertices] of (dx,dy,dz); [] if the chunk is not a dense clip."""
    if len(c) < 16: return []
    v=struct.unpack('<I',c[12:16])[0]
    if not 16<=v<=256 or (nv is not None and v!=nv): return []
    out=[];p=12;step=4+v*8
    while p+step<=len(c):
        n=struct.unpack('<I',c[p:p+4])[0]
        if n!=v: break
        out.append([struct.unpack('<3h',c[p+4+i*8:p+4+i*8+6]) for i in range(v)])
        p+=step+8
    if not out: return []
    if len(c)-(p-8)>8: return []          # trailing data that is not a frame trailer: not a dense clip
    return out
