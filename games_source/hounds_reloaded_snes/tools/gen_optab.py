import sys; sys.path.insert(0,'.')
from asm import OP816
tab=[None]*256
for mn,modes in OP816.items():
    if mn in ('blt','bge'): continue
    for mode,op in modes.items():
        if mn=='jml' and mode=='abs': continue
        if mn=='jsl' and mode=='abs': continue
        if mn=='pei' and mode=='dp': continue
        if tab[op] and tab[op]!=(mn,mode): 
            if not (mn in('jmp','jml')): print('dup',hex(op),tab[op],mn,mode)
            continue
        tab[op]=(mn,mode)
missing=[hex(i) for i in range(256) if tab[i] is None]
print('missing',missing, file=sys.stderr)
mns=sorted(set(t[0] for t in tab if t)); modes=sorted(set(t[1] for t in tab if t))
with open('../emu/optab.h','w') as f:
    f.write('enum{'+','.join('I_'+m.upper() for m in mns)+'};\n')
    f.write('enum{'+','.join('M_'+m.upper() for m in modes)+'};\n')
    f.write('static const char* mnname[]={'+','.join('"%s"'%m for m in mns)+'};\n')
    f.write('static const unsigned char opmn[256]={'+','.join('I_'+t[0].upper() for t in tab)+'};\n')
    f.write('static const unsigned char opmode[256]={'+','.join('M_'+t[1].upper() for t in tab)+'};\n')
