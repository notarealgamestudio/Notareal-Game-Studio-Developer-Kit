/* The no-model planner must recognise every supported game type. It used to default to 'platformer' for anything
 * it did not know, so many requests became a 2D platformer even when the studio had the real game type. */
const AI = require('../kit/nrai.js');
const GENRES = require('../presets/genres.json').types;
let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL', m); } };

for (const g of GENRES) {
    const plan = AI.heuristicPlan(g.name);
    ok(plan.genre === g.id, 'name "' + g.name + '" -> ' + g.id + ' (got ' + plan.genre + ')');
}

const CASES = [
    ['a 3d platformer with stars and a hub', 'platformer_3d'],
    ['a puzzle platformer with switches', 'puzzle_platformer'],
    ['a 3d side-scroller with depth', 'sidescroller_3d'],
    ['a first game for kids', 'kids_first'],
    ['a rail shooter on rails', 'rail_shooter'],
    ['a vehicle combat game with guns', 'vehicle_combat'],
    ['a snowboarding game', 'snowboarding'],
    ['a bmx freestyle game', 'bmx'],
    ['a maze chase with ghosts', 'maze_chase'],
    ['a mini game collection', 'minigames'],
    ['a music maker', 'music_maker'],
    ['a coloring book', 'coloring_book'],
    ['a job sim at a convenience store', 'job_sim'],
    ['a baseball game', 'baseball'],
    ['a memory card game', 'memory_puzzle'],
    ['a breakout game', 'breakout'],
    ['a wrestling game', 'wrestling'],
    ['a third-person shooter', 'shooter_tps'],
    ['a military shooter with a zombie mode', 'military_shooter'],
    ['a horror game', 'action_adventure'],
    ['a fishing game', 'adventure_explore'],
    ['a tower defense game', 'city_builder'],
    ['a cooking game', 'job_sim'],
    ['a rhythm game', 'music_maker'],
    ['a card game', 'memory_puzzle'],
    ['a board game', 'minigames'],
    ['a soccer game', 'minigames'],
    ['a farm game', 'farm_sim'],
    ['a skate game', 'trick_sports']
];
for (const [text, genre] of CASES) {
    const plan = AI.heuristicPlan(text);
    ok(plan.genre === genre, text + ' -> ' + genre + ' (got ' + plan.genre + ')');
}
ok(AI.heuristicPlan('make me a game').genre !== 'platformer', 'a completely vague request no longer defaults to a 2D platformer');

console.log('ai type tests ' + pass + ' pass ' + fail + ' fail');
process.exit(fail ? 1 : 0);
