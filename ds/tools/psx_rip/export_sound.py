import struct,os,glob,wave
disc='/tmp/dom/disc';out='/tmp/dom/snd'
K=[(0,0),(60,0),(115,-52),(98,-55),(122,-60)]
def vag_decode(b):
    s1=s2=0;pcm=[]
    for i in range(0,len(b)-15,16):
        sh=b[i]&15
        if sh>12: sh=9
        fi=min(b[i]>>4,4);fl=b[i+1]
        if fl==7: break
        for k in range(14):
            for nib in (b[i+2+k]&15,b[i+2+k]>>4):
                v=(nib-16 if nib>7 else nib)<<(12-sh)
                v=v+((K[fi][0]*s1+K[fi][1]*s2+32)>>6)
                v=max(-32768,min(32767,v));pcm.append(v);s2=s1;s1=v
        if fl==1: break
    return pcm
nw=0
for st in sorted(glob.glob(disc+'/STAGE*')):
    sn=os.path.basename(st);vh=st+'/%s.VH'%sn;vb=st+'/%s.VB'%sn
    if not os.path.exists(vh): continue
    h=open(vh,'rb').read();v=open(vb,'rb').read()
    ver,vid,fsz,res,nprog,ntone,nvag=struct.unpack('<IIIHHHH',h[4:24])
    tab=0x20+2048+nprog*512;sz=struct.unpack('<256H',h[tab:tab+512]);o=0
    d=out+'/sound_effects/'+sn;os.makedirs(d,exist_ok=True)
    for i in range(1,nvag+1):
        n=sz[i]*8
        if n:
            pcm=vag_decode(v[o:o+n]);o+=n
            if pcm:
                w=wave.open(d+'/%s_sound_%03d.wav'%(sn,i),'wb');w.setnchannels(1);w.setsampwidth(2);w.setframerate(22050);w.writeframes(struct.pack('<%dh'%len(pcm),*pcm));w.close();nw+=1
    # SEQ music from .SET
    sp=st+'/%s.SET'%sn
    if os.path.exists(sp):
        s=open(sp,'rb').read();n=struct.unpack('<I',s[:4])[0];offs=list(struct.unpack('<%dI'%n,s[4:4+4*n]))+[len(s)]
        d=out+'/music_midi/'+sn;os.makedirs(d,exist_ok=True)
        for i in range(n):
            q=s[offs[i]:offs[i+1]]
            if q[:4]!=b'pQES': continue
            res=struct.unpack('>H',q[8:10])[0];tempo=q[10:13];ev=q[15:]
            trk=b'\x00\xff\x51\x03'+tempo+b'\x00\xff\x58\x04'+bytes([q[13],q[14],24,8])+ev
            if not trk.endswith(b'\xff\x2f\x00'): trk+=b'\x00\xff\x2f\x00'
            open(d+'/%s_song_%03d.mid'%(sn,i),'wb').write(b'MThd'+struct.pack('>IHHH',6,0,1,res)+b'MTrk'+struct.pack('>I',len(trk))+trk)
print('wav',nw)
