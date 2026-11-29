const N = require('../kit/nrpresets.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
t('art styles', N.ART.length >= 10 && N.art('roadtrip').palette.sky[0] > 200);
t('sprite looks', N.SPRITES.length >= 8 && N.sprite('chibi').look.head > 1.2);
t('gameplay packs', N.PLAY.length >= 8 && N.play('hard').rules.difficulty > 1);
t('one-click packs', N.PACKS.length >= 10 && N.pack('sunset').art === 'roadtrip' && N.pack('noir').sprite === 'noir');

const P = { arcade: { cfg: { laps: 2, difficulty: 1 } }, level3d: { objs: [{}] } };
N.apply(P, 'sunset');
t('pack sets all three layers', P.presetStyle.art === 'roadtrip' && P.presetStyle.sprite === 'chunky' && P.presetStyle.play === 'roadtrip');
t('pack reaches the arcade cfg', P.arcade.cfg.color === '#ffaa3c' && P.arcade.cfg.laps === 4 && P.arcade.cfg.camera === 'hood');
t('pack reaches the 3D world', Array.isArray(P.level3d.sky) && P.level3d.sky[0][0] === 255);
t('theme resolves the pack palette', N.theme(P).accent[0] === 255 && N.theme(P).ground.length === 3);

N.set(P, 'palette', 'ground', '#123456');
t('custom palette colour', N.theme(P).ground.join(',') === '18,52,86');
N.set(P, 'rules', 'laps', 2);
t('custom gameplay rule', N.rules(P).laps === 2 && P.arcade.cfg.laps === 2);
N.set(P, 'sprite', 'outline', 2);
t('custom sprite option', N.spriteLook(P).outline === 2);

N.applyArt(P, 'noir');
t('art style swap', P.presetStyle.art === 'noir' && N.artLook(P).saturation === 0 && P.presetStyle.pack === '');
N.applySprites(P, 'chibi');
t('sprite style swap', P.presetStyle.sprite === 'chibi' && N.spriteLook(P).head > 1.2);
N.applyPlay(P, 'hard');
t('gameplay swap', N.rules(P).difficulty === 1.4 && P.arcade.cfg.difficulty === 1.4);

t('summary and describe', N.summary(P).art === 'Noir' && JSON.parse(N.describe(P)).sprite === 'chibi');
N.reset(P);
t('reset', P.presetStyle.art === 'arcade' && P.arcade.cfg.gameplay === 'normal' && JSON.parse(N.describe(P)).rules.lives === 3);
console.log(ok + ' ok, ' + bad + ' fail'); process.exit(bad ? 1 : 0);
