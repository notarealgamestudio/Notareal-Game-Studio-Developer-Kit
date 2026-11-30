const F=require('../kit/nrfit.js'),B=require('../kit/nrbalance.js'),Bd=require('../kit/nrbuilder.js'),fs=require('fs');
let ok=0,bad=0;const t=(n,c)=>{c?ok++:(bad++,console.log('FAIL',n))};
/* counts include the PSX wrestling exporter added alongside the N64/Windows match core */
const cov=F.coverage();t('ds42',cov.ds===42);t("snes7",cov.snes===7);t('mini consoles 15',cov.gba===15&&cov.gbc===15&&cov.gb===15&&cov.nes===15);t('psx/n64 22/22',cov.psx===22&&cov.n64===22);t('supports',F.supports('fighting','ds')&&F.supports('fighting','pc')&&!F.supports('fighting','snes')&&!F.supports('fighting','n64')&&F.supports('wrestling','n64')&&F.supports('platformer','psx')&&!F.supports('music_maker','pc'));t('matrix46',F.matrix().length===46);
const ex=JSON.parse(fs.readFileSync(__dirname+'/../examples/lakewood_run.json'));
t('ds ok',F.check(ex,'ds').status==='ok');t('n64 checked',['ok','warn'].includes(F.check(ex,'n64').status));
const r=F.report(ex);t('report',r.levels.length>0&&r.levels.every(l=>l.seconds>0));
for(const m of B.MODES){const e=B.tune(m,{},'easy',{runs:8}),h=B.tune(m,{},'hard',{runs:8});t(m+' easy>=hard',e.winRate>=h.winRate);t(m+' cfg',e.cfg&&typeof e.cfg==='object')}
try{B.tune('fps',{},'easy');t('unsupported throws',false)}catch(e){t('unsupported throws',true)}
const m=JSON.parse(fs.readFileSync(__dirname+'/../presets/measured.json'));t('measured',Object.keys(m.genres).length>=20);
console.log('fit tests',ok,'pass',bad,'fail');process.exit(bad?1:0)
