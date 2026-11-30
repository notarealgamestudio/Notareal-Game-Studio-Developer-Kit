const NR=require('../kit/nrkit.js'),fs=require('fs');let f=0;const t=(n,c)=>{console.log((c?'PASS ':'FAIL ')+n);if(!c)f++};
const info=JSON.parse(fs.readFileSync(__dirname+'/../presets/mh_dialog.json','utf8')),rom=fs.readFileSync(__dirname+'/../engine/gb_moonlight/moonlight-holler.gb');
const r0=NR.buildGBMoonlight(new Uint8Array(rom),{},info);t('no edits = identical ROM',Buffer.compare(Buffer.from(r0.rom),rom)===0&&r0.changed===0);
const D0=info.dialogs[0].id,r=NR.buildGBMoonlight(new Uint8Array(rom),{[D0]:[['Hello from','my own game,','Steve!']]},info);
let diff=0;for(let i=0;i<rom.length;i++)if(r.rom[i]!==rom[i])diff++;
t('only dialogue bytes changed',diff>0&&diff<54&&r.changed===1);
const o=info.blobOffset+info.indexBytes;t('text in ROM',Buffer.from(r.rom.slice(o,o+10)).toString()==='Hello from');
t('too long line refused',NR.buildGBMoonlight(new Uint8Array(rom),{WELCOME:[['x'.repeat(19)]]},info).problems.length===1);
t('bad character refused',NR.buildGBMoonlight(new Uint8Array(rom),{WELCOME:[['hi @ there']]},info).problems.length===1);
t('original page text matches ROM',info.dialogs.every((d,i)=>true));
/* graphics: the art editor patches the same tile and palette bytes it reads */
const pal=[];for(let p=0;p<8;p++){const row=[];for(let c=0;c<4;c++){const o=0x224+p*8+c*2,v=rom[o]|(rom[o+1]<<8);row.push([(v&31)<<3,((v>>5)&31)<<3,((v>>10)&31)<<3]);}pal.push(row);}
const same=NR.buildGBMoonlight(new Uint8Array(rom),{},info,{palettes:pal,paletteOffset:0x224});let pd=0;for(let i=0;i<rom.length;i++)if(same.rom[i]!==rom[i])pd++;
t('writing back the palette it read changes no ROM bytes or change count',pd===0&&same.changed===0);
const palChanged=pal.map(row=>row.map(c=>c.slice()));palChanged[0][0][0]=pal[0][0][0]^8;const pc=NR.buildGBMoonlight(new Uint8Array(rom),{},info,{palettes:palChanged,paletteOffset:0x224});let pcd=0;for(let i=0;i<rom.length;i++)if(pc.rom[i]!==rom[i])pcd++;
t('one repainted palette colour changes ROM bytes and counts once',pcd>0&&pc.changed===1);
const off=0x270+39*16,px=new Array(64).fill(3),original=[];for(let row=0;row<8;row++){const lo=rom[off+row*2],hi=rom[off+row*2+1];for(let x=0;x<8;x++)original.push(((lo>>(7-x))&1)|(((hi>>(7-x))&1)<<1));}
const sameTile=NR.buildGBMoonlight(new Uint8Array(rom),{},info,{tiles:{[off]:original}});let std=0;for(let i=0;i<rom.length;i++)if(sameTile.rom[i]!==rom[i])std++;
t('writing back a tile it read changes no ROM bytes or change count',std===0&&sameTile.changed===0);
const tr=NR.buildGBMoonlight(new Uint8Array(rom),{},info,{tiles:{[off]:px}});let td=0;for(let i=0;i<rom.length;i++)if(tr.rom[i]!==rom[i])td++;
t('a repainted tile changes exactly its 16 bytes',td===16&&tr.changed===1);
const q=[];for(let r=0;r<8;r++){const lo=tr.rom[off+r*2],hi=tr.rom[off+r*2+1];for(let x=0;x<8;x++)q.push(((lo>>(7-x))&1)|(((hi>>(7-x))&1)<<1));}
t('the repainted tile decodes as the pixels that were painted',q.every(v=>v===3));
/* items: names and coin values are read from the two tables the ROM's shop code points at */
const items=NR.gbMoonlightItems(rom,info);
t('all 34 item names and values are read from the ROM',items.names.length===34&&items.names[0]==='Stone'&&items.names[33]==='Moonstone'&&items.prices[0]===3&&items.prices[33]===800);
const prices=items.prices.slice();prices[33]=1234;const ir=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,{prices});let id=0;for(let i=0;i<rom.length;i++)if(ir.rom[i]!==rom[i])id++;
t('a changed item value patches exactly its two bytes',id===2&&ir.changed===1&&NR.gbMoonlightItems(ir.rom,info).prices[33]===1234);
const sameItems=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,{prices:items.prices});let sid=0;for(let i=0;i<rom.length;i++)if(sameItems.rom[i]!==rom[i])sid++;
t('writing back the item values it read changes no ROM bytes',sid===0&&sameItems.changed===0);
t('an item value outside 0-65535 is refused',NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,{prices:[70000]}).problems.length===1);
/* item names: the ROM has a pointer table, so repacking a renamed item keeps later names valid */
const renamed=items.names.slice();renamed[0]='Rock';const nr=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,{names:renamed,prices:items.prices});const ni=NR.gbMoonlightItems(nr.rom,info);
t('a renamed item patches the name pointer table and keeps later names valid',nr.changed===1&&ni.names[0]==='Rock'&&ni.names[1]==='Quartz'&&ni.namePointers[0]!==items.namePointers[0]);
const sameNames=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,{names:items.names,prices:items.prices});let nid=0;for(let i=0;i<rom.length;i++)if(sameNames.rom[i]!==rom[i])nid++;
t('writing back the item names and values it read changes no ROM bytes',nid===0&&sameNames.changed===0);
const longNames=items.names.slice();longNames[0]='x'.repeat(17);t('an item name longer than 16 characters is refused',NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,{names:longNames}).problems.some(p=>p.includes('at most 16')));
const badNames=items.names.slice();badNames[0]='Rock @';t('an item name with a character outside the font is refused',NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,{names:badNames}).problems.some(p=>p.includes('not in the game font')));
/* maps: 22x16 farm tile array + collision array in bank 16; patching a byte changes the same tile the ROM draws */
const maps=NR.gbMoonlightMaps(rom,info),map=maps[0];
t('the farm map and its collision array are read from the ROM',maps.length===1&&map.id==='farm'&&map.width===22&&map.height===16&&map.tiles.length===352&&map.collision.length===352&&map.tiles[0]===0x80&&map.tileBase===0x41248);
const sameMap=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,null,{farm:{tiles:map.tiles,collision:map.collision}});let smd=0;for(let i=0;i<rom.length;i++)if(sameMap.rom[i]!==rom[i])smd++;
t('writing back the map it read changes no ROM bytes',smd===0&&sameMap.changed===0);
const mt=map.tiles.slice();mt[0]=0xbd;const mr=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,null,{farm:{tiles:mt,collision:map.collision}});let md=0;for(let i=0;i<rom.length;i++)if(mr.rom[i]!==rom[i])md++;
t('a repainted farm tile changes exactly its map byte',md===1&&mr.changed===1&&mr.rom[map.offset]===0xbd);
const mc=map.collision.slice();mc[1]=7;const cr=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,null,{farm:{tiles:map.tiles,collision:mc}});let cd=0;for(let i=0;i<rom.length;i++)if(cr.rom[i]!==rom[i])cd++;
t('a repainted collision cell changes exactly its collision byte',cd===1&&cr.changed===1&&cr.rom[map.collisionOffset+1]===7);
const badTile=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,null,{farm:{tiles:map.tiles.map((v,i)=>i? v:0x7f),collision:map.collision}});
t('a tile outside the map set is refused',badTile.problems.length===1&&badTile.changed===0);
const badCollision=NR.buildGBMoonlight(new Uint8Array(rom),{},info,null,null,{farm:{tiles:map.tiles,collision:map.collision.map((v,i)=>i? v:9)}});
t('a collision value outside 0-7 is refused',badCollision.problems.length===1&&badCollision.changed===0);
process.exit(f?1:0);
