const T=require('../kit/nrtilebrowse.js'),NP=require('../kit/nrpaint.js');let ok=0,bad=0;const t=(n,c)=>{c?ok++:(bad++,console.log('FAIL',n));};
let seed=5;const rnd=()=>(seed=(seed*1103515245+12345)&0x7fffffff)/0x7fffffff;
for(const f of T.FORMATS){const doc={w:16,h:16,px:new Uint8Array(256)};for(let i=0;i<256;i++)doc.px[i]=Math.floor(rnd()*f.colors);
 const b=T.encode(doc,f.id);const d=T.decode(b,0,f.id,2,2);t(f.id+' round trip',d.px.every((v,i)=>v===doc.px[i]));t(f.id+' size',b.length===4*f.bytes);}
// known NES tile: plane0 row0 = 0x80, plane1 row0 = 0x80 -> pixel(0,0)=3
const nes=new Uint8Array(16);nes[0]=0x80;nes[8]=0x80;t('nes known tile',T.decode(nes,0,'2bpp-nes',1,1).px[0]===3);
const gb=new Uint8Array(16);gb[0]=0x01;gb[1]=0x00;t('gb known tile',T.decode(gb,0,'2bpp-gb',1,1).px[7]===1);
const gba=new Uint8Array(32);gba[0]=0x21;const dg=T.decode(gba,0,'4bpp-gba',1,1);t('gba low nibble first',dg.px[0]===1&&dg.px[1]===2);
// scan finds a smooth block among noise
const rom=new Uint8Array(32768);for(let i=0;i<rom.length;i++)rom[i]=Math.floor(rnd()*256);
const art=T.encode({w:32,h:32,px:Uint8Array.from({length:1024},(_,i)=>((i&31)>>3)+((i>>5)>>3)&3)},'4bpp-snes');rom.set(art,0x2000);
const best=T.scan(rom,'4bpp-snes',512,3);t('scan finds the art',best.some(b=>Math.abs(b.offset-0x2000)<=512));
const P={};const it=T.toPaint(NP,P,'found',T.decode(rom,0x2000,'4bpp-snes',4,4),'snes');t('sends to paint',NP.items(P).length===1&&it.name==='found');
const R=require('../kit/nrtools.js');t('joy tools registered',R.has('tiles_formats')&&R.has('tiles_scan'));T.source=()=>({bytes:rom,name:'t.sfc'});const rr=R.run('tiles_scan',{format:'4bpp-snes'},{P:()=>({}),hooks:{}});t('joy scan answers',rr&&(rr.ok||(rr.then)));
console.log(ok+' ok, '+bad+' fail');process.exit(bad?1:0);
