/* Berea tables -> physical 3D world: map size/kind/danger/loot/settle/exits and NPC rows must reach rpg3d. */
const A = require('../kit/nrarcade.js'), NB = require('../kit/nrberea.js');
require('../kit/nr3d_rpg.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const ctx = new Proxy({}, { get: (o, p) => p === 'measureText' ? () => ({ width: 10 }) : (typeof o[p] === 'undefined' ? () => {} : o[p]), set: (o, p, v) => { o[p] = v; return true; } });
const press = (g, n) => { g.step({ [n]: 1 }); g.step({}); };

const bc = NB.defaults(7);
bc.maps = NB.buildMaps(7);
bc.npcs = NB.buildNPCs(7);
const home = bc.maps.find(m => m.home);
const before = NB.world(bc);
t('Berea starts on the edited home map', before.map.id === home.id && before.isBerea);
t('the physical world is compiled, not the built-in wasteland', before.B.length > 10 && !before.npcs.some(n => n.id === 'sheriff'));
t('default NPC rows appear in the world', before.npcs.every(n => bc.npcs.some(x => x.id === n.id)));

/* map name, width/height, kind, danger, loot, settlement flag and exits all change the physical map */
Object.assign(home, { n: 'TEST HOLLOW', w: 20, h: 26, kind: 'camp', danger: 5, loot: 4, settleSite: true, exits: ['town_0'] });
const camp = NB.world(bc);
t('edited map name reaches the HUD/world', camp.map.n === 'TEST HOLLOW');
t('edited width and height become the world bounds', camp.bounds.x1 === 20 && camp.bounds.z1 === 26);
t('edited kind builds its physical props', camp.B.filter(b => b.kind === 'tent').length >= 5);
t('settleSite adds homes, a well and a stall', camp.B.some(b => b.kind === 'house') && camp.B.some(b => b.kind === 'well') && camp.B.some(b => b.kind === 'stall'));
t('edited loot sets the crate count', camp.crates.length === 4);
t('edited exits become a physical gate', camp.exits.length === 1 && camp.exits[0].to === 'town_0' && camp.B.some(b => b.exit === 'town_0'));
home.danger = 1; const calm = NB.world(bc);
t('edited danger changes the enemy population', camp.spawns.length > calm.spawns.length);
home.kind = 'farm'; home.w = 40; home.h = 34; const farm = NB.world(bc);
t('edited kind swaps the layout', farm.B.some(b => b.kind === 'barn') && !farm.B.some(b => b.kind === 'tent'));
t('edited size changes again', farm.bounds.x1 === 40 && farm.bounds.z1 === 34);

/* NPC name, region, role, trait and flags reach the map and the dialogue */
const n0 = bc.npcs[0];
Object.assign(n0, { n: 'TEST PERSON', region: 'town', role: 'cook', trait: 'kind', vendor: true, companion: true, questGiver: true });
const target = bc.maps.find(m => NB.world(bc, m.id).npcs.some(n => n.id === n0.id));
t('edited NPC region moves the person to a map in that region', !!target && target.region === 'town');
const tw = NB.world(bc, target.id), wn = tw.npcs.find(n => n.id === n0.id);
t('edited NPC name and role appear in the physical map', !!wn && wn.n === 'TEST PERSON' && wn.role === 'cook');
t('NPC stand inside the edited map bounds', !!wn && Math.abs(wn.x) <= tw.bounds.x1 && Math.abs(wn.z) <= tw.bounds.z1);
t('NPC flags survive into the world row', !!wn && wn.vendor && wn.companion && wn.questGiver);

/* play a session on that map so dialogue, shop, companion, work and travel are live */
bc.maps.forEach(m => { m.home = false; });
target.home = true;
target.exits = [bc.maps.find(m => m.id !== target.id).id];
const g = A.create('rpg3d', { berea: bc, enemies: 0 }, { seed: 2 });
g.step({}); g.start();
t('rpg3d opens the edited map', g.world.map.id === target.id && g.world.map.n === target.n);
t('rpg3d uses the edited person, not a built-in NPC', g.world.npcs.some(n => n.id === n0.id && n.n === 'TEST PERSON') && !g.world.npcs.some(n => n.id === 'sheriff'));
g.s.x = wn.x; g.s.z = wn.z + 1; press(g, 'z');
t('walking up to the edited person opens their dialogue', g.s.talk && g.s.talk.name === 'TEST PERSON');
press(g, 'z');
t('the vendor flag opens their shop', g.s.shop && /TEST PERSON/.test(g.s.shop.name));
g.draw(ctx);
press(g, 'x');
g.s.talk = null; g.s.x = wn.x; g.s.z = wn.z + 1; press(g, 'z'); press(g, 'ArrowDown'); press(g, 'z');
t('the companion flag offers recruitment in the info node', !!g.s.talk && g.s.talk.node === 'info');
press(g, 'z');
t('the companion joins and follows', g.s.followers.indexOf(n0.id) >= 0 && g.world.npcs.find(n => n.id === n0.id).following);
g.s.talk = null; g.s.x = wn.x; g.s.z = wn.z + 1; press(g, 'z'); press(g, 'ArrowDown'); press(g, 'z'); press(g, 'ArrowDown'); press(g, 'z'); press(g, 'z');
t('the questGiver flag starts a physical-map contract', !!g.s.contracts[n0.id] && g.s.contracts[n0.id].need >= 4);
press(g, 'x');
const ex = g.world.exits[0];
g.s.x = ex.x; g.s.z = ex.z; press(g, 'z');
t('walking into the edited exit travels to its map', g.world.map.id === ex.to && g.s.berea.map === ex.to);
t('a recruited companion travels with the player', g.s.followers.indexOf(n0.id) >= 0 && g.world.npcs.some(n => n.id === n0.id));
g.s.menu = { tab: 4, sel: 0 }; g.draw(ctx);

console.log(ok + ' ok, ' + bad + ' fail');
process.exit(bad ? 1 : 0);
