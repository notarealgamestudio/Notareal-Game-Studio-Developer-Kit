// Content-based ROM freshness: committed ROMs must contain strings their current source defines.
const fs=require('fs'),path=require('path');let ok=0,bad=0;
function chk(rom,marks){const f=path.join(__dirname,'..',rom);if(!fs.existsSync(f)){console.log('SKIP',rom);return;}
 const b=fs.readFileSync(f).toString('latin1');for(const m of marks){if(b.includes(m)){ok++;}else{bad++;console.log('FAIL',rom,'missing',m);}}}
chk('engine/skate64/nr_skate64_n64.z64',['NOTAREAL GAME STUDIO 2026','PAUSED']);
chk('engine/skate64/n64/nr_skate64_n64.z64',['NOTAREAL GAME STUDIO 2026','PAUSED']);
chk('engine/bmac64/n64/nr_bmac64.z64',['HOLDOUT OVER','THROW BREAK']);
console.log('rom markers:',ok,'ok,',bad,'failed');process.exit(bad?1:0);
