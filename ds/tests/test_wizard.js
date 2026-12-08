const W = require('../kit/nrwizard.js'), T = require('../kit/nrtemplates.js'), F = require('../kit/nrfit.js');
let ok = 0, bad = 0; const t = (n, c) => { console.log((c ? 'PASS ' : 'FAIL ') + n); c ? ok++ : bad++; };
t('empty idea suggests nothing', W.suggest('').length === 0 && W.suggest('the a of').length === 0);
t('zombie idea finds survival', W.suggest('zombie survival game').some(x => /survival/.test(x.id)));
t('race idea finds a racing type', W.suggest('I want to make a car racing game').some(x => /rac/.test(x.id)));
t('platformer idea', W.suggest('jump on platforms').some(x => /platformer/.test(x.id)));
t('suggestions are scored and sorted', (() => { const r = W.suggest('fighting game punch'); return r.every((x, i) => !i || r[i - 1].score >= x.score); })());
let allOk = true; for (const g of T.all()) { const pf = W.platformsFor(g.id); if (!pf.length) { console.log('no platform for', g.id); allOk = false; continue; } const r = W.report(g.id, pf[0].id); if (!r.name || !Array.isArray(r.warnings)) allOk = false; const rec = W.recommend(g.id, ''); if (!pf.some(p => p.id === rec.platform) || !rec.why) allOk = false; if (!W.starts(g.id, pf[0].id).length) allOk = false; }
t('every one of the ' + T.all().length + ' game types has platforms, a recommendation, a report and starts', allOk);
t('naming a console is honoured', W.recommend('platformer', 'for the SNES').platform === 'snes' && W.recommend('platformer', 'a game boy advance game').platform === 'gba');
t('a console that cannot build it is not recommended', (() => { const g = T.all().find(x => F.consolesFor(x.id).length === 2 && !F.consolesFor(x.id).includes('nes')); if (!g) return true; return W.recommend(g.id, 'on the nes').platform !== 'nes'; })());
t('report on an unsupported platform warns', W.report('money_stackaz', 'nes').warnings.length > 0);
t('N64 report mentions the box budget', W.report('platformer', 'n64').warnings.some(w => /box budget/.test(w)));
t('sample start only where an engine exists', (() => { const s = W.starts('money_stackaz', 'nes').find(x => x.id === 'sample'); return s && s.ok === false && !!s.why; })());
console.log('wizard: ' + ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
