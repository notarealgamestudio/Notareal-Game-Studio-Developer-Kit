const A=require('../kit/nrarcade.js');require('../kit/nr3d.js');require('../kit/nr3d_frontier.js');require('../kit/nr3d_frontier_play.js');
const F=require('../kit/nr3d_frontier.js');let ok=0,bad=0;const t=(n,c)=>{c?ok++:(bad++,console.log('FAIL',n));};
const g=A.create('frontier3d',{},{seed:7});const s=g.s;
t('mode registered',!!A.MODES.frontier3d);
for(let i=0;i<120;i++)g.step({ArrowUp:1});t('walks',Math.hypot(s.x-F.world(7,{}).spawn.x,s.z-F.world(7,{}).spawn.z)>3);
const m=s.weapons[0].mag;g.step({z:1});g.step({});t('fires',s.weapons[0].mag===m-1);
for(let i=0;i<400;i++)g.step({x:i%2?1:0,ArrowLeft:i%3==0});
for(let q=0;q<s.weapons.length;q++){g.step({q:1});g.step({});}
// talk: teleport next to first npc
const n=s.npcs.find(n=>n.n.kind!==4&&n.n.d!=null&&n.n.d!==255);t('has talker',!!n);
s.status='play';s.hp=100;if(n){s.x=n.x+1;s.z=n.z;g.step({});g.step({x:1});t('dialogue opens',!!s.talk);g.step({});g.step({z:1});g.step({});}
{const q=A.create('frontier3d',{},{seed:7}),qs=q.s,sh=qs.npcs[0];qs.x=sh.x+1;qs.z=sh.z;q.step({});q.step({x:1});q.step({});q.step({z:1});q.step({});
t('quest accepted from dialogue',qs.quests[0]===1&&!qs.talk);}
const c={fillRect(){},strokeRect(){},fillText(){},beginPath(){},moveTo(){},lineTo(){},stroke(){},fill(){},arc(){},save(){},restore(){},translate(){},scale(){},clip(){},rect(){},drawImage(){},createLinearGradient(){return{addColorStop(){}}},putImageData(){},getImageData(){return{data:new Uint8ClampedArray(4)}},measureText(){return{width:1}},canvas:{width:A.W,height:A.H}};
let drew=true;try{g.draw(c);}catch(e){drew=false;console.log(e.message);}t('draws',drew);
s.hp=0;s.status='play';g.step({ArrowUp:1});
console.log(ok+' ok, '+bad+' fail');process.exit(bad?1:0);
