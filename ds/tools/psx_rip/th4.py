"""TH4 texture reader: 4bpp, 256px wide, rows stacked (two 256x256 pages per 64 KB file).
PALET*.BIN = VRAM rect of 16-colour CLUTs, 704 halfwords wide x 32 rows (starts x=64,y=480)."""
import struct
from PIL import Image
def c15(v): return ((v&31)<<3,((v>>5)&31)<<3,((v>>10)&31)<<3)
def load_th4(path,pal_path,clut=0):
    t=open(path,'rb').read();pal=open(pal_path,'rb').read()
    cl=[c15(struct.unpack('<H',pal[clut*32+2*i:clut*32+2*i+2])[0]) for i in range(16)]
    px=[]
    for b in t: px+= [cl[b&15],cl[b>>4]]
    im=Image.new('RGB',(256,len(t)//128));im.putdata(px);return im
if __name__=='__main__':
    import sys;load_th4(sys.argv[1],sys.argv[2]).save(sys.argv[3])
