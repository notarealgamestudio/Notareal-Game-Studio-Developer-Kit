// Content-based ROM freshness: committed ROMs must contain strings their current source defines.
const fs=require('fs'),path=require('path');let ok=0,bad=0;
function chk(rom,marks){const f=path.join(__dirname,'..',rom);if(!fs.existsSync(f)){console.log('SKIP',rom);return;}
 const b=fs.readFileSync(f).toString('latin1');for(const m of marks){if(b.includes(m)){ok++;}else{bad++;console.log('FAIL',rom,'missing',m);}}}
for(const r of ['engine/skate64/nr_skate64_n64.z64','engine/skate64/n64/nr_skate64_n64.z64','artifacts/tony_soprano_pro_skater/glorified_crew.z64'])chk(r,['NOTAREAL GAME STUDIO 2026','PAUSED','WALL RIDE','CASPER','DARKSLIDE','FULL SPECIAL: C-UP + B/Z/C-DN']);
for(const r of ['engine/skate3d/nr_skate3d.nds','artifacts/tony_soprano_pro_skater/glorified_crew.nds'])chk(r,['SELECT: END RUN','CASPER','DARKSLIDE','B: SKIP SCENE','TONY! THE WIND BLEW MY MONEY ALL OVER NORTH CALDWELL!','ENOUGH FOR MY SANDWICH. NOW GO! FIVE SLICES!','WE GET THE MONEY, THEN WE GO TO THE BADA BING. HEH HEH!','ALL YOUR MONEY? FOR FIVE SLICES?','COMBO LOST','COMBO %d x %d = %d']);
chk('engine/stevie3d/nr_stevie3d.nds',['THE HOLLOW KING WAKES','FIND OLD MAN STEVE','NEXT: TALK TO OLD MAN STEVE','A / TAP: NEXT','B / START: SKIP','TALK TO OLD MAN STEVE - PRESS A']);
chk('engine/bmac64/n64/nr_bmac64.z64',['HOLDOUT OVER','THROW BREAK']);
for(const r of ['engine/wrestling64/nr_wrestling64.z64','artifacts/notareal_wrestling_64/notareal_wrestling_64.z64'])chk(r,['SPECIAL: STRONG GRAPPLE + B','Headlock Takedown','IRISH WHIP','BROKE THE HOLD']);
console.log('rom markers:',ok,'ok,',bad,'failed');process.exit(bad?1:0);
