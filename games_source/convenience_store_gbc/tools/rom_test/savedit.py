"""Edit a Convenience Store .sav (slot 0). usage: savedit.py in out key=val ...
keys: chapter reality watched map x y money flags=byte:val,... card
v5 only: day=0-6 inv=item:count,... armor=n"""
import sys
d=bytearray(open(sys.argv[1],'rb').read())
GS=98 if d[4]>=5 else 55; LIFE=16
def find():
    for base in (0x100,0x200):
        if d[base+3]==0x5A: return base
base=find()
def csum(b):
    s=0x1234
    for x in b:
        s=((s<<1)|(s>>15))&0xFFFF; s^=x
    return s
pay=slice(base+3, base+3+1+GS+LIFE+6)
assert csum(d[pay])==d[base+1]|(d[base+2]<<8), "checksum layout mismatch"
g=base+4; lf=g+GS; tail=lf+LIFE
for kv in sys.argv[3:]:
    k,v=kv.split('=',1)
    if k=='chapter': d[g+1]=int(v); d[g+4]=int(v)-1 if '!' in kv else d[g+4]
    elif k=='card': d[g+4]=int(v)
    elif k=='reality': d[g+2]=int(v)
    elif k=='watched': d[g+3]=int(v)
    elif k=='flags':
        for p in v.split(','):
            a,b=p.split(':'); d[g+11+int(a)]=int(b)
    elif k=='money': d[lf]=int(v)&255; d[lf+1]=int(v)>>8
    elif k=='map': d[tail+2]=int(v); d[tail+5]=1
    elif k=='x': d[tail+3]=int(v)
    elif k=='y': d[tail+4]=int(v)
    elif k=='day': d[g+83]=int(v)
    elif k=='armor': d[g+89]=int(v)
    elif k=='inv':
        for p in v.split(','):
            a,b=p.split(':'); d[g+59+int(a)]=int(b)
c=csum(d[pay]); d[base+1]=c&255; d[base+2]=c>>8
open(sys.argv[2],'wb').write(d)
print('ok base',hex(base),'chapter',d[g+1],'map',d[tail+2],d[tail+3],d[tail+4],'active',d[tail+5])
