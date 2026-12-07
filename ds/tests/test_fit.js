const F=require('../kit/nrfit.js'),B=require('../kit/nrbalance.js'),Bd=require('../kit/nrbuilder.js'),fs=require('fs');
let ok=0,bad=0;const t=(n,c)=>{c?ok++:(bad++,console.log('FAIL',n))};
/* counts include the PSX wrestling exporter added alongside the N64/Windows match core */
const cov=F.coverage();t('ds47',cov.ds===47);/* the seven dedicated DS engines are packed by the DS game settings tab, so their game types export on DS */
t('ds games',F.supports('rail_shooter','ds')&&F.supports('baseball','ds')&&F.supports('job_sim','ds')&&F.supports('sidescroller_3d','ds')&&F.supports('basketball','ds'));t("snes7",cov.snes===8);t('mini consoles 16',cov.gba===16&&cov.gbc===16&&cov.gb===16&&cov.nes===16);t('psx/n64 23/23',cov.psx===23&&cov.n64===23);t('supports',F.supports('fighting','ds')&&F.supports('fighting','pc')&&!F.supports('fighting','snes')&&!F.supports('fighting','n64')&&F.supports('wrestling','n64')&&F.supports('platformer','psx')&&!F.supports('music_maker','pc'));t('matrix47',F.matrix().length===47);
const ex=JSON.parse(fs.readFileSync(__dirname+'/../examples/lakewood_run.json'));
t('ds ok',F.check(ex,'ds').status==='ok');t('n64 checked',['ok','warn'].includes(F.check(ex,'n64').status));
const r=F.report(ex);t('report',r.levels.length>0&&r.levels.every(l=>l.seconds>0));
for(const m of B.MODES){const e=B.tune(m,{},'easy',{runs:8}),h=B.tune(m,{},'hard',{runs:8});t(m+' easy>=hard',e.winRate>=h.winRate);t(m+' cfg',e.cfg&&typeof e.cfg==='object')}
try{B.tune('fps',{},'easy');t('unsupported throws',false)}catch(e){t('unsupported throws',true)}
const m=JSON.parse(fs.readFileSync(__dirname+'/../presets/measured.json'));t('measured',Object.keys(m.genres).length>=20);
console.log('fit tests',ok,'pass',bad,'fail');process.exit(bad?1:0)
