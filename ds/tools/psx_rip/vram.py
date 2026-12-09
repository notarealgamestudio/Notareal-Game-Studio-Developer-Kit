"""Stage VRAM emulation for Mr. Domino stages: TH4 = 128 hw (512px 4bpp) wide x 256 rows.
B??00..02 -> hw x 320,448,576 (y0); B??09 -> hw x 320 (y256, 224 rows). PALET = CLUT rect 704hw x 32 rows at (64,480)."""
import struct,os
class Vram:
    def __init__(s,d,stage='01',palx0=64):
        n=stage;s.idx={};s.pal=open(os.path.join(d,'PALET%s.BIN'%n),'rb').read();s.palx0=palx0
        for k,xhw in enumerate((320,448,576)):
            p=os.path.join(d,'B%s0%d.TH4'%(n,k))
            if not os.path.exists(p): continue
            t=open(p,'rb').read()
            for r in range(len(t)//256):
                row=t[r*256:(r+1)*256]
                for c,b in enumerate(row):
                    s.idx[((xhw-320)*4+c*2,r)]=b&15;s.idx[((xhw-320)*4+c*2+1,r)]=b>>4
        p=os.path.join(d,'B%s09.TH4'%n)
        if os.path.exists(p):
            t=open(p,'rb').read()
            for r in range(len(t)//256):
                row=t[r*256:(r+1)*256]
                for c,b in enumerate(row):
                    s.idx[(c*2,256+r)]=b&15;s.idx[(c*2+1,256+r)]=b>>4
    def color(s,tsb,clut,u,v):
        px=((tsb&15)*64-320)*4+u;py=((tsb>>4)&1)*256+v
        i=s.idx.get((px,py))
        if i is None: return None
        cx=(clut&63)*16;cy=clut>>6
        off=((cy-480)*704+(cx-s.palx0)+i)*2
        if off<0 or off+2>len(s.pal): return (255,0,255)
        w=struct.unpack('<H',s.pal[off:off+2])[0]
        if w==0: return None
        return ((w&31)<<3,((w>>5)&31)<<3,((w>>10)&31)<<3)
