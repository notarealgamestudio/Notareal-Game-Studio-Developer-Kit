const NR=require('../kit/nrkit.js');let f=0;const t=(n,c)=>{console.log((c?'PASS ':'FAIL ')+n);if(!c)f++};
const W=NR.WRESTLE_DEFAULT();const px=new Uint8Array(8192).fill(7);W.roster[1].faceWrap={b64:Buffer.from(px).toString('base64')};
const b=NR.buildDSWrestling({wrestle:W}).block,dv=new DataView(b.buffer);
t('two sections',dv.getUint32(16,true)===2);t('FACE id',String.fromCharCode(...b.slice(32,36))==='FACE');
const off=dv.getUint32(36,true);t('count 1, slot 1',b[off]===1&&b[off+4]===1);t('pixels copied',b[off+8]===7&&b[off+8+8191]===7);
t('no wrap = one section',new DataView(NR.buildDSWrestling({wrestle:NR.WRESTLE_DEFAULT()}).block.buffer).getUint32(16,true)===1);
t('wrong size ignored',new DataView(NR.buildDSWrestling({wrestle:Object.assign(NR.WRESTLE_DEFAULT(),{})}).block.buffer).getUint32(16,true)===1);
/* a menu picture is its own section, separate from the face wrap */
const W2=NR.WRESTLE_DEFAULT();W2.roster[0].portraitWrap={b64:Buffer.from(new Uint8Array(46*46*2).fill(9)).toString('base64')};
const b2=NR.buildDSWrestling({wrestle:W2}).block,dv2=new DataView(b2.buffer);
t('a menu picture adds a PORT section',dv2.getUint32(16,true)===2&&String.fromCharCode(...b2.slice(32,36))==='PORT');
const o2=dv2.getUint32(36,true);t('PORT record: count 1, slot 0, pixels',b2[o2]===1&&b2[o2+4]===0&&b2[o2+8]===9&&b2[o2+4+4235]===9);
t('a wrong-size menu picture is ignored',new DataView(NR.buildDSWrestling({wrestle:Object.assign(NR.WRESTLE_DEFAULT(),{roster:NR.WRESTLE_DEFAULT().roster.map((w,i)=>i?w:Object.assign({},w,{portraitWrap:{b64:Buffer.from(new Uint8Array(100)).toString('base64')}}))})}).block.buffer).getUint32(16,true)===1);
/* the biggest roster with a face and a menu picture on every slot still fits the engine's data block */
const big=NR.WRESTLE_DEFAULT();big.roster=[];for(let i=0;i<8;i++)big.roster.push(Object.assign({},NR.WRESTLE_DEFAULT().roster[0],{name:'W'+i,faceWrap:{b64:Buffer.from(new Uint8Array(8192).fill(3)).toString('base64')},portraitWrap:{b64:Buffer.from(new Uint8Array(46*46*2).fill(4)).toString('base64')}}));
const bb=NR.buildDSWrestling({wrestle:big}).block;
let fits=true;try{NR.patchROM(new Uint8Array(require('fs').readFileSync(__dirname+'/../engine/wrestling/nr_wrestling.nds')),bb)}catch(e){fits=false}
t('8 faces + 8 menu pictures fit the engine',bb.length<131072&&fits);
process.exit(f?1:0);
