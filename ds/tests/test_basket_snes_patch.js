const S = require('../kit/nrsnes.js'), fs = require('fs'), path = require('path'), rom = fs.readFileSync(path.join(__dirname, '../../snes/basket/nr_basket.sfc'));
let bad = 0; const ck = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) bad++; };
const o = S.patchBasket(new Uint8Array(rom), { seconds: 45, skill: 3, turbo: 2, title: 'Moon Court!' }).rom;
ck(o.length === rom.length, 'size unchanged');
ck(o[0x8008] === 45 && o[0x800A] === 3 && o[0x800B] === 2, 'seconds/skill/turbo written');
ck(String.fromCharCode(...o.subarray(0x8010, 0x8010 + 11)) === 'MOON COURT!', 'title written uppercase');
ck(((o[0x7FDE] | o[0x7FDF] << 8) ^ (o[0x7FDC] | o[0x7FDD] << 8)) === 0xFFFF, 'checksum and complement match');
const rgb15 = (r, g, b) => (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10), pal = (b, palNo, i) => b[0x16BEB + palNo * 32 + i * 2] | (b[0x16BEB + palNo * 32 + i * 2 + 1] << 8);
const designed = S.patchBasket(new Uint8Array(rom), { design: {
    home: { color: '#ff0000', trim: '#00ff00', shorts: '#0000ff', players: [{ skin: '#ffffff' }] },
    away: { color: '#ffff00', trim: '#ff00ff', shorts: '#00ffff', players: [{ skin: '#888888' }] },
    court: '#123456'
} }).rom;
ck(pal(designed, 0, 1) === rgb15(255, 255, 255) && pal(designed, 0, 2) === rgb15(255, 0, 0), 'home palette carries skin and jersey');
ck(pal(designed, 0, 3) === rgb15(0, 255, 0) && pal(designed, 0, 4) === rgb15(0, 0, 255), 'home palette carries trim and shorts');
ck(pal(designed, 1, 1) === rgb15(136, 136, 136) && pal(designed, 1, 2) === rgb15(255, 255, 0), 'away palette carries skin and jersey');
ck(pal(designed, 2, 2) === rgb15(255, 0, 0) && pal(designed, 3, 2) === rgb15(255, 255, 0), 'both copies of each team palette are written');
ck((designed[0x1726B + 2] | designed[0x1726B + 3] << 8) === rgb15(0x12, 0x34, 0x56), 'court wood colour written');
let threw = false; try { S.patchBasket(new Uint8Array(1 << 18), {}); } catch (e) { threw = true; } ck(threw, 'refuses a non-basketball ROM');
process.exit(bad ? 1 : 0);
