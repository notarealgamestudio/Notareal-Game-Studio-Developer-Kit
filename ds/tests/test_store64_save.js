'use strict';
/* Convenience Store 64 save: the PC host writes the same record the N64 writes to EEPROM. Bot to a later chapter, then start again with the same
   save file: the game must resume at the saved beat with the saved cash; B on the title erases it. */
const cp = require('child_process'), fs = require('fs'), os = require('os'), path = require('path');
const dir = path.join(__dirname, '..', 'engine', 'store64', 'source'), tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'st64s')), exe = path.join(tmp, 'sthost'), sv = path.join(tmp, 'save.bin');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const b = cp.spawnSync('gcc', ['-O1', '-w', '-o', exe, path.join(dir, 'host.c'), '-lm'], { encoding: 'utf8' });
t('the PC host compiles', b.status === 0);
const run = (frames, env) => cp.spawnSync(exe, [String(frames)], { encoding: 'utf8', env: Object.assign({}, process.env, { ST_BOT: '1', ST_PICK: '0', ST_SAVE: sv }, env), timeout: 120000 });
const beats = o => String(o.stderr).split('\n').filter(l => /^beat \d+\//.test(l)).map(l => ({ n: +l.match(/^beat (\d+)\//)[1], cash: +(l.match(/cash=(-?\d+)/) || [0, 0])[1] }));
if (b.status === 0) {
  const a = beats(run(2500)); t('the bot plays through several chapters', a.length > 10);
  t('a save file is written', fs.existsSync(sv) && fs.statSync(sv).size === 16);
  const last = a[a.length - 1], c = beats(run(300));
  t('Continue resumes the saved chapter, not chapter 1', c.length > 0 && c[0].n >= last.n && c[0].n > 5);
  t('Continue restores the saved cash', c[0].cash === last.cash || c[0].n > last.n);
  fs.writeFileSync(sv, Buffer.alloc(16)); const f = beats(run(120)); t('an empty save starts a new game', f.length > 0 && f[0].n <= 1);
  const cr = cp.spawnSync(exe, ['600'], { encoding: 'utf8', env: Object.assign({}, process.env, { ST_KEYS: '20-40:START;60-80:KICK;100-120:KICK', ST_CRASH: '400' }), timeout: 60000 });
  const m = String(cr.stderr).match(/CRASHRESULT crashes (\d+) health (\d+) dmg (\d+) speed (-?[\d.]+)/);
  t('a hard wall hit is counted, hurts the driver and damages the car', !!m && +m[1] >= 1 && +m[2] < 100 && +m[2] >= 1 && +m[3] > 0);
  t('the crashed car bounces back instead of passing through', !!m && +m[4] < 5);
  const cw = cp.spawnSync(exe, ['500'], { encoding: 'utf8', env: Object.assign({}, process.env, { ST_KEYS: '20-40:START;60-80:KICK;100-120:KICK', ST_CARPUSH: '400' }), timeout: 60000 });
  const cm = String(cw.stderr).match(/CARPUSH along (-?[\d.]+) side (-?[\d.]+)/);
  t('on foot, a car is solid: the player is pushed out of its body', !!cm && (Math.abs(+cm[1]) >= 2.3 || Math.abs(+cm[2]) >= 1.0));
  const keys = (extra) => ['20-40:START'].concat(Array.from({ length: 19 }, (_, i) => (60 + i * 30) + '-' + (63 + i * 30) + ':KICK'), extra).join(';');
  const st = cp.spawnSync(exe, ['900'], { encoding: 'utf8', env: Object.assign({}, process.env, { ST_STEAL: '700', ST_KEYS: keys(['762-766:KICK', '780-900:KICK']) }), timeout: 90000 });
  const sl = String(st.stderr).split('\n').filter(l => /^STEAL/.test(l)).map(l => ({ f: +l.match(/f\+(\d+)/)[1], car: +l.match(/in_car (-?\d+)/)[1], et: +l.match(/enter_t (\d+)/)[1], wanted: +l.match(/wanted ([\d.]+)/)[1] }));
  const at = f => sl.find(x => x.f === f) || {};
  t('walking up to a parked car and pressing A starts getting in (walk to the door first)', at(60).car === -1 && at(64).et > 0 && at(64).car === -1);
  t('a moment later the player is in the driver seat', at(90).car === 0 && at(90).et === 0);
  t('taking a car is a crime (wanted rises)', at(90).wanted >= 1);
  const tn = (env, f) => String(cp.spawnSync(exe, [String(f + 10)], { encoding: 'utf8', env: Object.assign({}, process.env, env, { ST_TURN: String(f) }), timeout: 60000 }).stderr).match(/TURN yaw (-?[\d.]+) cam (-?[\d.]+) diff (-?[\d.]+) view (\d)/);
  const wr = a => { while (a > Math.PI) a -= 2 * Math.PI; while (a < -Math.PI) a += 2 * Math.PI; return a; };
  const tm = tn({ ST_KEYS: keys(['700-730:RIGHT', '700-730:UP']) , ST_STEAL: '650' }, 730);
  t('the stick turns the player and the camera swings round behind them', !!tm && Math.abs(+tm[1] - +tm[2]) > 0 && Math.abs(wr(+tm[2] - +tm[1])) < 0.6 && Math.abs(wr(+tm[1] - 3.14159)) > 0.5);
  const fm = tn({ ST_KEYS: keys(['680-682:USE']), ST_STEAL: '650' }, 700);
  t('C-DOWN switches to first person, looking exactly where the player faces', !!fm && +fm[4] === 1 && Math.abs(+fm[3]) < 0.01);
  const src = fs.readFileSync(path.join(dir, 'store_game.h'), 'utf8'); t('the title offers CONTINUE and NEW GAME', /START: CONTINUE/.test(src) && /B: NEW GAME/.test(src));
  t('the N64 build has an EEPROM save type', /N64_ROM_SAVETYPE = eeprom4k/.test(fs.readFileSync(path.join(dir, '..', 'n64', 'Makefile'), 'utf8')) && /eeprom_write_bytes/.test(fs.readFileSync(path.join(dir, '..', 'n64', 'hal_n64.c'), 'utf8')));
}
fs.rmSync(tmp, { recursive: true, force: true }); console.log('store64 save:', ok, 'ok,', bad, 'failed'); process.exit(bad ? 1 : 0);
