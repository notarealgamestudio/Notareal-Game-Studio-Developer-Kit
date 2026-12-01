const S = require('../kit/nrsnes.js'), fs = require('fs'), path = require('path'), rom = fs.readFileSync(path.join(__dirname, '../../snes/basket/nr_basket.sfc'));
let bad = 0; const ck = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) bad++; };
const o = S.patchBasket(new Uint8Array(rom), { seconds: 45, skill: 3, turbo: 2, title: 'Moon Court!' }).rom;
ck(o.length === rom.length, 'size unchanged');
ck(o[0x8008] === 45 && o[0x800A] === 3 && o[0x800B] === 2, 'seconds/skill/turbo written');
ck(String.fromCharCode(...o.subarray(0x8010, 0x8010 + 11)) === 'MOON COURT!', 'title written uppercase');
ck(((o[0x7FDE] | o[0x7FDF] << 8) ^ (o[0x7FDC] | o[0x7FDD] << 8)) === 0xFFFF, 'checksum and complement match');
const BGP = (rom[0x8037] & 0x7F) * 0x8000 + ((rom[0x8035] | rom[0x8036] << 8) & 0x7FFF);
const rgb15 = (r, g, b) => (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10), OB = (rom[0x8034] & 0x7F) * 0x8000 + ((rom[0x8032] | rom[0x8033] << 8) & 0x7FFF), pal = (b, palNo, i) => b[OB + palNo * 32 + i * 2] | (b[OB + palNo * 32 + i * 2 + 1] << 8);
const designed = S.patchBasket(new Uint8Array(rom), { design: {
    home: { color: '#ff0000', trim: '#00ff00', shorts: '#0000ff', players: [{ skin: '#ffffff' }] },
    away: { color: '#ffff00', trim: '#ff00ff', shorts: '#00ffff', players: [{ skin: '#888888' }] },
    court: '#123456'
} }).rom;
ck(pal(designed, 0, 1) === rgb15(255, 255, 255) && pal(designed, 0, 2) === rgb15(255, 0, 0), 'home palette carries skin and jersey');
ck(pal(designed, 0, 3) === rgb15(0, 255, 0) && pal(designed, 0, 4) === rgb15(0, 0, 255), 'home palette carries trim and shorts');
ck(pal(designed, 1, 1) === rgb15(136, 136, 136) && pal(designed, 1, 2) === rgb15(255, 255, 0), 'away palette carries skin and jersey');
ck(pal(designed, 2, 2) === rgb15(255, 0, 0) && pal(designed, 3, 2) === rgb15(255, 255, 0), 'both copies of each team palette are written');
ck((designed[BGP + 2] | designed[BGP + 3] << 8) === rgb15(0x12, 0x34, 0x56), 'court wood colour written');
let threw = false; try { S.patchBasket(new Uint8Array(1 << 18), {}); } catch (e) { threw = true; } ck(threw, 'refuses a non-basketball ROM');
const ex = S.patchBasket(new Uint8Array(rom), { points: { basket: 3, three: 5, dunk: 4 }, shotClock: 14, callouts: { dunk: 'Boom!' }, design: { home: { name: 'Moon', color: '#ff0000', players: [{ name: 'Ace', speed: 1.4, shooting: 1.2, three: 1.2 }, { name: 'Big' }] }, away: { name: 'Sun', color: '#00f', players: [{ name: 'Flash' }, { name: 'Tank', defense: 1.5, stealing: 1.5 }] }, court: '#123456' } }).rom;
const str = (a, n) => String.fromCharCode(...ex.subarray(a, a + n)).replace(/\0.*$/, '');
ck(ex[0x8040] === 1 && ex[0x8041] === 3 && ex[0x8042] === 5 && ex[0x8043] === 4 && ex[0x8044] === 14, 'points and shot clock written');
ck(str(0x8054, 6) === 'MOON' && str(0x805A, 6) === 'SUN' && str(0x8060, 8) === 'ACE' && str(0x8078, 8) === 'TANK', 'team and player names written');
ck(ex[0x8048] === 2 && ex[0x804C] > 50 && ex[0x8053] > 50, 'speed, shooting and defence ratings written');
ck(str(0x8080, 12) === 'BOOM!', 'call-out text written');
ck(((ex[0x7FDE] | ex[0x7FDF] << 8) ^ (ex[0x7FDC] | ex[0x7FDD] << 8)) === 0xFFFF, 'checksum still valid with the extended block');
process.exit(bad ? 1 : 0);
