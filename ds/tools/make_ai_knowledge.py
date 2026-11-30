#!/usr/bin/env python3
"""Build ds/presets/game_knowledge.json for the studio AI.

The tables below are the source of truth. They are deliberately compact: the generated JSON gives the AI
a full per-game-type blueprint (loop, goal, failure, progression, session, units, options, themes, onboarding,
ending and pitfalls), a design primer, a glossary, common themes and progression models.

Run from the repository root:  python3 ds/tools/make_ai_knowledge.py
"""
import json
import os
import textwrap

HERE = os.path.dirname(os.path.abspath(__file__))
K = os.path.dirname(HERE)
BASE = json.load(open(os.path.join(K, 'presets/genres.json')))['types']

FAMILY = {
    'Action': {
        'fail': 'Lose health or lives, fall into a hazard, or run out of time.',
        'session': '2-6 minute stages; 3-5 stages in a sitting.',
        'curve': 'Teach one verb on a safe screen, test it with one twist, combine two verbs, then add time or hazard pressure.',
        'options': 'difficulty;lives or health;level count and length;checkpoints;time limit;theme and hazards;music;controls',
        'ending': 'Final stage or boss, then credits; optional harder mode.',
        'avoid': 'Blind hazards, off-screen attacks, and difficulty spikes that add no new idea.'},
    'Adventure': {
        'fail': 'Health depleted, a key item missed, or the quest state becomes impossible.',
        'session': '10-30 minute exploration chunks; 1-2 dungeons a sitting.',
        'curve': 'Each area introduces one traversal or combat tool; later areas combine tools and ask for route planning.',
        'options': 'map size;dungeon or area count;item gating;combat difficulty;puzzle density;hint system;save points',
        'ending': 'Final area, relic or boss, then an epilogue that shows what changed.',
        'avoid': 'Unclear next objectives, one-item dungeons, and dead ends without a clue.'},
    'RPG': {
        'fail': 'The party is defeated, a resource runs out, or a quest is failed; reload or retry.',
        'session': '15-40 minute chunks; towns and one dungeon per sitting.',
        'curve': 'Each chapter adds a party member, skill or dungeon rule; encounters rise, then a boss tests resource management.',
        'options': 'party size;classes and stats;XP and gold curve;encounter rate;quest count;difficulty;inventory size;save points',
        'ending': 'Final boss, then an epilogue and optional post-game.',
        'avoid': 'Mandatory grinding, obscure objectives, and unwinnable builds.'},
    'Simulation': {
        'fail': 'Bankruptcy, collapse, happiness at zero, or a deadline missed.',
        'session': '20-60 minute sessions; one in-game day or season is a natural stop.',
        'curve': 'Needs expand in layers; each season or tier adds one system, then efficiency pressure rises.',
        'options': 'starting money;day or season length;economy difficulty;building/item count;events;goals;map size',
        'ending': 'A milestone or evaluation, with sandbox play continuing after it.',
        'avoid': 'Spreadsheet overload, hidden penalties, and no visible progress.'},
    'Fighting': {
        'fail': 'Health depleted, ring-out, or time expires with fewer points.',
        'session': '2-4 minute rounds; a 20-40 minute ladder.',
        'curve': 'One new move or opponent behaviour per fight; later opponents counter the habits the player relied on.',
        'options': 'rounds and time;health and damage;move list;AI skill;ring size;finishers;difficulty',
        'ending': 'Final rival and title defence.',
        'avoid': 'Unblockable combos, input reading, and unclear hitboxes.'},
    'Shooter': {
        'fail': 'Health or shield depleted, ammo gone at the wrong time, or the objective lost.',
        'session': '10-20 minute missions.',
        'curve': 'One new weapon, enemy or cover rule per mission; ammo and health pressure rises.',
        'options': 'weapon roster;ammo;enemy density;AI accuracy;health or shield;mission length;cover density;difficulty',
        'ending': 'Final mission or boss, then credits.',
        'avoid': 'Hitscan enemies off-screen, unclear hit feedback, and ammo starvation.'},
    'Racing': {
        'fail': 'Finish outside the required position or miss the time.',
        'session': '3-6 minute races; a 15-30 minute cup.',
        'curve': 'Track complexity and speed class rise; AI improves; one new mechanic per cup.',
        'options': 'laps;rivals;speed class;AI skill;track count;vehicles;items;weather',
        'ending': 'Final cup or championship, then an unlock.',
        'avoid': 'Unfair rubber-banding, invisible walls, and a camera that hides the corner.'},
    'Sports': {
        'fail': 'Score deficit when the clock or innings end.',
        'session': '5-15 minute matches.',
        'curve': 'A new play or opponent tactic each match; score pressure rises.',
        'options': 'match length;team size;AI skill;rules;difficulty;court or field;players',
        'ending': 'Tournament final or season end.',
        'avoid': 'Unclear rules, unfair AI steals, and slow restarts.'},
    'Puzzle': {
        'fail': 'The board fills, time runs out, or moves run out.',
        'session': '2-10 minute boards.',
        'curve': 'A new piece or rule every few boards; speed or board pressure rises.',
        'options': 'grid size;speed;piece set;level count;hints;time or move limit;difficulty',
        'ending': 'Level pack cleared or an endless score loop.',
        'avoid': 'Unreadable board states, luck-only losses, and slow animations.'},
    'Party': {
        'fail': 'A minigame is lost or the score stays behind.',
        'session': '5-20 minute rounds.',
        'curve': 'Short variety, rising stakes, then a final bonus round.',
        'options': 'round count;minigame pool;players;scoring;difficulty;bonus rounds',
        'ending': 'Score ceremony and unlock.',
        'avoid': 'Long instructions, unequal teams, and dead time between games.'},
    'Creative': {
        'fail': 'No fail state; the limits are time, pages or undo mistakes.',
        'session': '10-30 minutes of making.',
        'curve': 'New tools and materials unlock; prompts become more complex.',
        'options': 'canvas or page count;tool set;palette;undo;save slots;prompts;music',
        'ending': 'Gallery, share or save screen.',
        'avoid': 'Fiddly controls, no undo, and a palette too small to express the idea.'}
}

# id|core loop|goal|progression|content units|genre options|themes|signature moments|onboarding|ending|avoid
GENRES = r'''
platformer|Run, read the gap and enemy pattern, jump or attack, land, repeat.|Reach the goal at the end of each level.|Worlds introduce one movement idea at a time; later levels combine ideas under time and hazard pressure.|Levels, worlds, checkpoints, boss stages.|jump height and gravity;run speed;level length;enemy types and density;coin and secret count;checkpoints;boss or goal type|forest,castle,cave,ice,fire,factory,city|first wide gap;secret high route;boss chase|Safe first screen: walk, one shallow pit, one jump.|Final castle or boss, then credits and optional harder worlds.|Blind jumps, off-screen enemies, and spikes after a blind drop.
puzzle_platformer|Read the single screen, move blocks or switches, and solve the route with careful jumps.|Reach the exit or unlock the door.|Each screen teaches one interaction; later screens chain two or three interactions.|Single-screen rooms, world floors, boss puzzle.|room size;block and switch types;time or move limit;hint system;retry speed|castle,cave,factory,ice|aha switch chain;one-block-left solution;timed door|One key, one door, no hazards.|Final multi-step vault.|Unreadable switch state, soft-locks, and a hidden reset.
runner|The hero runs automatically; jump, slide or attack at the right moment.|Survive to the distance or time goal, or chase a high score.|Speed and obstacle density rise; new obstacle patterns combine old verbs.|Runs, distance bands, score ranks.|speed;obstacle density;jump and slide timing;power-ups;distance or time goal;authored vs procedural|city,forest,factory,space|first triple obstacle;near-miss chain;speed burst|Ten seconds of empty track, then one obstacle.|Distance milestone or endless score loop.|Unavoidable obstacle clusters and speed changes without warning.
collectathon2d|Explore wide levels, defeat or avoid enemies, and collect the required items.|Collect the quota or all secrets and reach the exit.|Levels grow wider and hide collectibles behind movement upgrades.|Levels, secret rooms, worlds, 100% completion.|collectible count;level size;secret count;movement upgrades;enemy density;map or compass|forest,cave,city,ocean|hidden alcove;100% route;upgrade unlock|One visible coin trail and one easy secret.|Final vault with the full set.|Invisible collectibles and backtracking without shortcuts.
kids_first|Move, jump and collect with generous timing and clear goals.|Finish a short level and see a cheerful reward.|One new button or hazard per level; no failure pressure at first.|Short levels, picture rewards, stickers.|assist mode;level length;hazard count;reading amount;character;reward art|forest,city,ocean,space|first jump;sticker reward;character high-five|No enemies; a character says the one button to press.|Celebration screen with all stickers.|Timers, dense text, punishing pits, and small hitboxes.
platformer_3d|Move in 3D, jump between platforms, collect items and reach the goal.|Collect the star or key and reach the exit.|Each world adds a movement verb or camera challenge; later worlds ask for chains.|Worlds, missions or stars, boss arenas.|camera behaviour;jump and air control;collectible count;world size;mission types;hazards|castle,space,ice,fire,city|first long jump;camera reveal;star chase|Open plaza, one visible platform path, no enemies.|Final boss star.|Bad camera angles, imprecise landings, and unmarked pits.
sidescroller_3d|Run along a 3D path, jump gaps and fight enemies with 2.5D depth.|Reach the end of the course.|Gaps widen and enemy patterns combine; visual depth cues become the challenge.|Courses, chapters, boss chase.|path width;depth cues;gap width;enemy density;speed;camera distance|city,factory,cave,fire|narrow beam;wall kick;chase camera|Wide straight path with one gap.|Final gauntlet.|Depth ambiguity and objects that look reachable but are not.
action_adventure|Explore an overworld or dungeon, fight enemies, solve locks and find key items.|Defeat the boss or recover the relic.|Dungeons gate new tools; each tool opens old and new routes.|Overworld regions, dungeons, keys, boss rooms.|map size;dungeon count;item gating;combat difficulty;puzzle density;hint system|forest,castle,cave,desert,ocean|item that opens the map;dungeon shortcut;boss weakness|One village, one cave, one sword.|Final dungeon and relic restored.|Unclear next objectives, one-item dungeons, and dead ends without clues.
monster_rpg|Explore, catch creatures, build a team, and win turn-based battles.|Beat the league or rival and complete the team.|New areas add types and evolutions; gyms and bosses test team composition.|Routes, towns, gyms, evolutions, legendary quest.|creature count;type chart;team size;catch rate;XP curve;evolution levels;trainer difficulty|forest,cave,ocean,city,ice|first catch;evolution;type-advantage win|One weak creature, one catch tutorial, one easy trainer.|Champion battle and credits.|Hidden type rules, grind walls, and one dominant creature.
jrpg|Explore towns and dungeons, manage a party, and win turn-based battles.|Defeat the final boss and finish the story.|Chapters add party members, skills and world access; bosses test resource management.|Chapters, towns, dungeons, party members, side quests.|party size;classes;XP and gold curve;encounter rate;difficulty;quest count;save points|castle,forest,desert,ice,fire,space|party joins;first summon or skill;final boss|Small town, one fetch quest, one safe battle.|Final boss, epilogue, optional post-game.|Mandatory grinding, obscure objectives, and long unskippable scenes.
rpg_linear|Follow a story path through 3D areas, fight and solve quests.|Reach the next story beat and defeat the chapter boss.|Chapters unlock areas and party tools; combat adds one rule at a time.|Chapters, areas, bosses, party members.|chapter count;party size;combat speed;difficulty;quest density;camera|castle,city,forest,factory,space|area reveal;party banter;boss twist|Guided path with one companion.|Story finale.|Backtracking without a map and unclear quest markers.
open_world_2d|Roam a large map, take quests, fight, and discover towns and secrets.|Complete the main quest or explore freely.|Regions gate by level or items; side quests fill gaps; fast travel opens.|Regions, towns, quests, dungeons, secrets.|map size;quest count;level gating;fast travel;encounter rate;faction or reputation|forest,desert,city,ocean,cave|first horizon;secret town;faction choice|Starting town with one local quest and a safe road.|Main quest finale; the world remains open.|Empty map, level walls without warning, and quest-log overload.
open_world_3d|Explore a living 3D town or world, take jobs, build relationships and routines.|Reach a life or business milestone, or follow the main story.|Days and seasons plus reputation unlock districts, jobs and upgrades.|Days, districts, jobs, relationships, business tiers.|day length;season length;job count;relationship depth;economy difficulty;map size|city,forest,ocean,desert,factory|first paycheck;district unlock;relationship milestone|One district, one job, one friendly NPC.|Business or life milestone, with sandbox continue.|Long commutes, hidden timers, and shallow jobs.
farm_sim|Plant, water, harvest, sell, raise animals, and improve the farm.|Meet seasonal and community goals and grow the farm.|Seasons unlock crops, animals and tools; money and relationships open upgrades.|Days, seasons, crops, animals, festivals, upgrades.|day length;season length;crop count;animal count;starting money;energy drain;festival count|forest,city,ocean,desert|first harvest;first animal;festival|One plot, one seed, one shipping bin.|Year-end evaluation or open-ended farm.|Waiting without tasks, obscure shipping rules, and energy walls.
city_builder|Place roads, zones and services, balance the budget, and watch the city grow.|Reach a population, happiness or profit milestone.|Needs layer (power, water, jobs, health); new buildings unlock as population rises.|Tiles, zones, buildings, districts, milestones.|map size;starting funds;tax rate;service costs;disaster frequency;milestone goals|city,desert,ocean,forest|first skyline;traffic fix;budget crisis|Flat plot, one road, one power plant, one house.|Metropolis milestone; sandbox continues.|Hidden demand formulas and death spirals without warnings.
god_sim|Shape a world with broad tools and watch life and civilisation respond.|Guide a species or civilisation to a target stage.|Eras unlock new tools and hazards; the world grows more complex.|Eras, species, biomes, disasters, milestones.|planet size;era length;disaster rate;species traits;intervention cost;win condition|space,ocean,desert,forest,ice|first life;first city;mass extinction|One continent, one tool, one simple organism.|Singularity or space age.|Opaque simulation, no feedback, and runaway collapse.
fighting|Read the opponent, move, block, strike and use specials to win rounds.|Win the match by KO, ring-out or time.|Opponents add behaviours and counters; the ladder tests defence and matchup knowledge.|Rounds, matches, arcade ladder, training.|rounds and time;health and damage;move list;AI skill;ring size;finishers|city,castle,factory,space|first combo;perfect round;finisher|Training dummy that telegraphs one punch.|Final rival and title.|Unblockable combos, input reading, and unclear hitboxes.
wrestling|Grapple, strike, reverse, wear down and pin or submit the opponent.|Win by pinfall, submission or judges decision.|Opponents counter more; stipulations add rules; the title ladder rises.|Matches, events, title ladder, create-a-wrestler.|match rules;AI skill;health and damage;reversal window;finisher count;roster size|city,factory,castle|first reversal;finisher;title win|One slow opponent that teaches grapple and reversal.|Title defence.|Mash-only reversals, unclear stamina, and long dead time.
beat_em_up|Walk right, fight waves of enemies with combos, throws and crowd control.|Clear the stage and beat the boss.|New enemy types and weapons appear; waves grow and mix.|Stages, waves, bosses, playable characters.|wave count;enemy mix;combo length;weapon drops;health pickups;difficulty|city,factory,cave,castle|first crowd;weapon pickup;boss|Two slow enemies and one combo.|Final boss.|Off-screen attacks, stun-lock, and repetitive waves.
shooter_fps|Move, aim, shoot, take cover and manage ammo and health.|Complete the mission objective and reach extraction.|Missions add weapons, enemy behaviours and cover rules; ammo and health pressure rises.|Missions, objectives, weapons, enemy types.|weapon roster;ammo;enemy density;AI accuracy;health or shield;mission length;cover density|factory,city,space,cave,desert|first firefight;new weapon;set-piece|One corridor, one target, one reload.|Final mission or boss.|Hitscan enemies off-screen, unclear hit feedback, and ammo starvation.
shooter_tps|Move in third person, use cover, aim and push with a squad.|Take the objective and survive the counterattack.|New cover layouts, squad tools and enemy flankers; objectives chain.|Missions, squads, cover arenas, bosses.|camera shoulder;squad size;cover density;enemy flanking;weapon roster;mission length|city,desert,factory,forest|first flank;squad revive;last stand|One cover lane and one enemy.|Final push.|Camera occlusion, allies blocking shots, and unclear cover.
rail_shooter|Fly a set path, aim and shoot, dodge hazards, and manage bombs.|Survive the route and beat the boss.|Routes add enemy formations and hazards; speed and bullet density rise.|Routes, waves, bosses, score ranks.|route length;enemy density;bullet speed;bomb count;lock-on;score multiplier|space,city,factory,ocean|first boss;barrel roll;score chain|Empty route with one slow target.|Final boss.|Off-screen bullets, unclear hitbox, and no dodge feedback.
shmup|Fly, dodge bullet patterns, shoot and collect power-ups.|Survive the waves, beat the boss and score.|Patterns layer and speed up; power-ups change the shot; bosses test routing.|Stages, waves, bosses, loops.|ship speed;shot type;power-up rate;bullet density;lives;bombs;score chain|space,ocean,factory,fire|first dense pattern;power-up;boss|Slow single bullets and one weak enemy.|Final boss and score.|Unreadable bullets, tiny hitboxes, and unfair spawns.
vehicle_combat|Drive, aim and fire while managing speed and armour.|Destroy the opposing vehicles or capture the objective.|Arenas add weapons, hazards and faster opponents.|Arenas, vehicles, weapons, tournaments.|vehicle handling;weapon loadout;armour;arena size;AI skill;match length|desert,city,factory,fire|first takedown;weapon pickup;last car|Open arena and one slow target.|Final tournament.|Bad handling, camera spin, and unreadable damage.
racing|Drive the racing line, brake or drift, manage speed and overtake.|Finish first or beat the target time.|Tracks add corners, weather and speed classes; AI improves.|Races, cups, championships, time trials.|laps;rivals;speed class;AI skill;track count;vehicles;weather|city,desert,ice,forest,factory|first overtake;final lap;photo finish|Wide oval, no rivals, one lap.|Final cup or championship.|Rubber-band AI, invisible walls, and a camera that hides the corner.
kart_racing|Race cute karts, drift, collect items and use shortcuts.|Win the cup or the battle.|Cups add track complexity, items and faster classes.|Cups, tracks, battle arenas, characters.|laps;rivals;items;drift;speed class;track count;battle mode|forest,city,ice,fire,space|first drift;item hit;final lap|Wide track, no items, one lap.|Final cup and unlock.|Unfair items, rubber-banding, and unclear shortcuts.
trick_sports|Ride, find a line, chain tricks and grinds, and land cleanly for score.|Hit the score target or complete the run.|Parks add bigger obstacles and trick types; combos require linking.|Parks, runs, goals, score ranks.|park layout;timer;trick list;grind rails;score target;bail penalty|city,factory,desert,ice|first combo;big air;perfect line|Flat park, one ramp, one trick.|Final park or session.|Fiddly inputs, unclear landings, and camera clipping.
basketball|Pass, dribble, shoot or dunk, defend and manage the clock.|Score more points before the buzzer.|Opponents defend better; new plays and shot types unlock.|Matches, tournaments, challenge modes.|match length;team size;AI skill;shot meter;turbo;rules|city,factory|first dunk;buzzer beater;on-fire streak|Practice shot, then a short match.|Tournament final.|Unclear shot timing, unfair steals, and slow restarts.
baseball|Pitch, read the ball, swing and field through innings.|Score more runs over the innings.|Pitchers add speed and breaking balls; fielding situations get harder.|Innings, games, season.|innings;pitch speed;AI skill;bat window;field size;difficulty|city,forest|first home run;double play;final out|Batting practice with slow pitches.|Final game or season.|Tiny timing windows and an unclear strike zone.
puzzle_falling|Move and rotate falling pieces, clear lines or matches, and keep the board alive.|Survive, score, and clear the target.|Speed rises and new pieces appear; board pressure grows.|Levels, speed tiers, endless score.|grid size;fall speed;piece set;garbage;level target;hold and next pieces|city,space,factory,ocean|first combo;four-line clear;speed peak|Slow pieces, empty board, one line target.|Level 99 or endless.|Unreadable pieces, unfair garbage, and lag.
breakout|Move the paddle, bounce the ball, break blocks and catch power-ups.|Clear all blocks without losing the ball.|Layouts add armoured blocks, movers and multiple balls; speed rises.|Levels, worlds, boss blocks.|paddle size;ball speed;block layout;power-ups;lives;level count|space,cave,factory,city|first multi-ball;last block;boss|Wide paddle, slow ball, one row.|Final layout.|Tiny paddles, blind angles, and unwinnable layouts.
memory_puzzle|Flip cards, remember positions, and match pairs or patterns.|Match all pairs in as few moves or as little time as possible.|Grids grow and patterns get subtler; limits tighten.|Boards, levels, themes, daily puzzles.|grid size;time limit;move limit;card art;hints;peek time|forest,city,ocean,space|first perfect board;memory chain;last pair|2x2 board with two pairs.|Final board.|Too many cards too soon and unreadable art.
minigames|Switch between short, self-contained challenges with one rule each.|Win enough rounds or points across the set.|Minigames rotate and combine; later rounds add speed or rule twists.|Rounds, minigames, cups, score.|round count;minigame pool;players;scoring;difficulty;bonus rounds|city,space,forest,factory|first win;surprise mode;final bonus|One simple minigame with a demo.|Award ceremony.|Long instructions, dead time, and unequal teams.
music_maker|Place notes and steps, choose instruments, and build loops into a song.|Create and save a song, or complete a challenge track.|Tools unlock (instruments, effects, pattern length); challenges add constraints.|Patterns, tracks, songs, challenges.|tempo;instruments;pattern length;effects;song chain;metronome|city,space,factory|first loop;drop;full song|One drum loop with four steps.|Save or share the song.|Tiny touch targets, no undo, and confusing transport.
adventure_explore|Explore 3D ruins, climb, solve traps and find treasure.|Recover the relic and escape.|Areas add traversal tools and trap types; puzzles combine.|Areas, tombs, puzzles, treasures.|area size;trap density;climb and jump;puzzle count;camera;hint system|cave,desert,castle,ocean,forest|first tomb;trap escape;relic|One corridor, one jump, one switch.|Relic secured and escape.|Unclear ledges, instant deaths, and mazes without landmarks.
survival_rpg|Scavenge, fight, manage hunger and health, build settlements and choose factions.|Survive and complete the main faction or robot-war story.|Regions and factions unlock gear, allies and settlement systems; threats scale.|Maps, settlements, quests, factions, chapters.|survival needs;combat difficulty;faction reputation;settlement count;quest count;resource rate|desert,forest,factory,city,cave|first settlement;faction choice;robot war|One ruined town, one scavenge run, one safe NPC.|Final faction choice and epilogue.|Resource starvation, unclear reputation, and unwinnable builds.
crafting_sim|Gather materials, design and craft items, take commissions and grow a business.|Reach a business or friendship milestone.|Materials and tools unlock; customers ask for more complex designs; shop tiers rise.|Days, commissions, designs, shop tiers, relationships.|day length;material count;design parts;customer difficulty;rent and economy;friendship depth|city,forest,ocean|first sale;first big commission;shop upgrade|One material, one simple design, one customer.|Luxury brand milestone.|Fiddly editors, unclear pricing, and grind.
coloring_book|Pick a page, choose a tool and colour, fill or draw, and save.|Finish a picture or complete a set.|More pages and tools unlock; complex line art and glitter effects.|Pages, books, tool sets, saves.|page count;tool set;palette;fill styles;undo;save slots|forest,ocean,city,space|first fill;glitter;gallery|One large shape and one colour.|Gallery of finished pages.|Tiny regions, no undo, and slow fill.
military_shooter|Move with a squad, use cover, complete mission objectives and manage the loadout.|Complete the campaign mission or survive the zombie waves.|Missions add weapons, drones, enemy types and objectives; zombie waves escalate.|Missions, loadouts, waves, unlocks.|weapon rack;loadout;enemy density;AI accuracy;drone support;mission length;zombie waves|factory,city,desert,forest|first breach;drone call;zombie wave|One corridor, one target, one reload.|Final mission.|Off-screen hits, unclear objectives, and ammo starvation.
job_sim|Clock in, serve customers, stock, mop and ring up while keeping reputation and money up.|Finish the shift with the job and reputation intact.|Shifts add duties, rush periods, thieves and upgrades.|Shifts, days, job ranks, store upgrades.|shift length;customer rate;pay;reputation;thieves;store layout|city,factory|first rush;thief;perfect shift|One customer, one register, one task.|Promotion or store ownership.|Confusing task priority, no feedback, and long waits.
snowboarding|Ride downhill, carve, jump and chain tricks for score or time.|Finish the course or hit the score target.|Slopes add jumps, rails and weather; trick chains score more.|Slopes, events, score ranks.|slope length;jump count;trick list;timer;weather;bail penalty|ice,forest,city|first big air;rail chain;perfect run|Wide slope and one jump.|Final event.|Fiddly landings and camera clipping.
bmx|Ride, pump, jump and chain tricks and grinds in a park.|Hit the score target or complete the run.|Parks add bigger lines and trick types; combos link.|Parks, runs, goals, score ranks.|park layout;timer;trick list;grind rails;score target;bail penalty|city,factory,desert|first combo;big air;perfect line|Flat park and one ramp.|Final park.|Fiddly inputs and unclear landings.
maze_chase|Move through a maze, eat all dots, avoid ghosts and use power pellets.|Clear the maze or survive the wave.|Mazes add dead ends, faster ghosts and new ghost behaviours.|Mazes, waves, score ranks.|maze size;ghost speed;ghost count;power pellet time;fruit bonus;wave count|city,cave,space|first power pellet;ghost chain;last dot|Small maze and one slow ghost.|Final maze.|Unfair ghost traps and blind corners.
'''

# id|name|planner theme|mood|palette|motifs|hazards|enemies|music|mechanics|story hooks|avoid
THEMES = r'''
forest|Forest / woodland|forest|alive, sheltered, ancient|moss green,bark brown,sunlit yellow,deep teal|trees,roots,streams,mushrooms,ruins under leaves|falling branches,thorn vines,deep water,mist|walkers,hoppers,bees,wolves|world_celtic,chip_adventure|climb roots,hide in bushes,ride a log,gather herbs|a village under threat,a lost shrine,the forest remembers|Generic green walls with no landmarks.
castle|Castle / fortress|castle|grand, cold, secretive|stone grey,royal purple,blood red,torch gold|banners,portcullis,stained glass,candles,dungeons|spikes,crushing gates,fire jets,long falls|knights,bats,gargoyles,guards|orchestral_epic,metal_gallop|raise gates,light braziers,secret passages,ring bells|a stolen crown,a cursed bloodline,the last loyal guard|Endless identical grey corridors.
space|Space / orbital|space|vast, clean, dangerous|deep navy,cyan,magenta,star white|stars,planets,airlocks,solar panels,nebula|vacuum,meteors,laser grids,low gravity|drones,aliens,turrets,hunters|cloud_static,metal_thrash|low gravity,airlock puzzles,ship sections,oxygen|the last signal,a colony gone quiet,first contact|A black background with no scale cues.
cave|Cave / underground|cave|close, echoing, hidden|charcoal,limestone,crystal blue,lava orange|stalactites,crystals,mine carts,underground lakes|pits,falling rocks,water,gas|crawlers,bats,golems,miners|world_andes,cloud_static|light radius,echo location,mine cart rides,crystal switches|a lost expedition,a buried city,the thing below|Dark screens with no light source or landmarks.
city|City / streets|city|busy, vertical, full of stories|asphalt grey,neon pink,taxi yellow,window blue|skylines,alleys,rooftops,subway,shop signs|traffic,cranes,security lasers,crowds|thugs,drones,security,rival crews|vapor_mall,vapor_sunset|rooftop routes,traffic timing,shop economy,fast travel|one bad night,a missing friend,the city never sleeps|Empty streets and buildings that cannot be entered.
ice|Ice / tundra|ice|sharp, quiet, fragile|pale blue,white,deep teal,aurora green|glaciers,icicles,snowdrifts,frozen ships,aurora|slippery floor,thin ice,avalanche,blizzards|frost beasts,ice golems,birds,poachers|cloud_static,orchestral_epic|slide physics,break ice,warmth meter,ice bridges|a frozen expedition,the long winter,a voice under the ice|Low-contrast white-on-white play spaces.
fire|Fire / volcano / forge|fire|urgent, industrial, primal|charcoal,ember orange,magma red,smoke grey|lava flows,forges,ash,chimneys,obsidian|lava,steam vents,collapsing floor,heat|fire imps,golems,forgers,drakes|metal_doom,metal_thrash|heat meter,cooling vents,forge crafting,rising lava|the forge that never cools,a bargain with a dragon,the last smith|Constant screen-shake and orange-on-orange hazards.
ocean|Ocean / island|ocean|open, rhythmic, mysterious|turquoise,deep blue,coral,sand|reefs,waves,ships,lighthouses,underwater ruins|currents,deep water,storms,sea creatures|crabs,sharks,pirates,jellyfish|world_caribbean,world_latin|swim and dive,tides,boats,underwater breathing|a message in a bottle,the island that moves,a lighthouse keeper|Slow swimming with no current or oxygen tension.
desert|Desert / ruins|desert|exposed, timeless, harsh|sand,terracotta,sky blue,sun white|dunes,obelisks,caravans,oases,buried temples|heat,quicksand,sandstorms,collapsing floors|scorpions,raiders,mummies,sand worms|world_mideast,world_mexico|water supply,buried doors,sand currents,night travel|a lost tomb,the last oasis,a caravan debt|Featureless sand and invisible walls.
factory|Factory / industrial|factory|mechanical, loud, relentless|steel grey,warning yellow,rust,coolant blue|conveyors,pipes,gears,smokestacks,control rooms|crushers,steam,conveyors,electrical floors|machines,drones,workers,security|metal_gallop,cloud_screw|conveyor belts,magnet cranes,power routing,assembly puzzles|the plant that never stops,a missing shift,the machine that learned|Mazes of identical pipes with no function.
jungle|Jungle / overgrowth|forest|dense, hot, watching|emerald,vine green,earth brown,flower red|vines,canopy,waterfalls,temple steps,fireflies|poison plants,quicksand,falling fruit,hidden pits|apes,snakes,beetles,poachers|world_caribbean,world_brazil|vine swing,camouflage,canopy layers,river routes|a temple swallowed by green,a missing biologist,the jungle answers|A green wall where every path looks the same.
haunted|Haunted / ghost house|castle|eerie, playful, unstable|bruised purple,candle gold,bone white,black|portraits,dust sheets,candles,mirrors,creaking doors|vanishing floors,possessed furniture,cold spots,darkness|ghosts,poltergeists,dolls,shadows|cloud_purple,vapor_rain|lights,mirrors,hidden rooms,sanity or courage|the house remembers,a family portrait,one room that should not exist|Cheap jumpscares with no rules.
cyberpunk|Cyberpunk / neon future|city|electric, unequal, fast|black,neon cyan,hot magenta,amber|neon signs,implants,rain,data towers,night markets|security grids,drones,traffic,black ice|corps,hackers,drones,gangs|cloud_screw,vapor_sunset|hacking,augments,reputation,data theft|a stolen identity,the corpo tower,one last job|Neon everywhere with no readable interactables.
underwater|Underwater / abyss|ocean|weightless, dark, immense|abyss blue,bio-luminescent green,coral pink,silt|reefs,wrecks,thermal vents,giant creatures|pressure,currents,oxygen,darkness|jellyfish,anglerfish,submersibles,leviathans|cloud_static,world_caribbean|oxygen,sonar,pressure doors,light|the signal below,a sunken city,the thing in the trench|Murky screens where the player cannot see the path.
volcano|Volcano / eruption|fire|explosive, urgent, survival|black rock,lava orange,ash grey,sulphur yellow|craters,lava tubes,ash clouds,obsidian,geysers|lava,ashfall,earthquakes,heat|fire beasts,ash wraiths,scavengers|metal_doom,orchestral_epic|escape timer,cooling,lava flow,ash visibility|the evacuation,a city below the mountain,the last eruption|A timer with no visible route or feedback.
tundra|Tundra / frozen north|ice|lonely, huge, survival|white,slate blue,pine green,sunset pink|snowfields,pine forests,frozen lakes,aurora|cold,whiteouts,thin ice,wolves|wolves,hunters,ice giants,birds|cloud_static,world_celtic|warmth,tracking,shelter,dog sled|a missing caravan,the long dark,a light on the ridge|Endless white with no shelter or landmark.
wasteland|Wasteland / post-apocalypse|desert|scarred, scavenged, stubborn|dust brown,rust,sickly green,bleached white|wrecks,shantytowns,rad zones,road signs,craters|radiation,raiders,unstable ruins,storms|raiders,mutants,machines,scavengers|metal_doom,cloud_purple|scavenging,radiation,faction rep,settlement building|the last working machine,a cure,who fired first|Brown mush with no safe haven.
western|Western / frontier|desert|quiet, tense, wide|sun-bleached tan,dust red,denim blue,gunmetal|saloon,railroad,canyons,dust,hitching posts|gunfights,horses,rockfalls,heat|outlaws,bounty hunters,wildlife,rival gangs|world_mexico,metal_gallop|duels,horse travel,bounty board,reputation|the bounty,a town with no sheriff,the railroad comes|Empty desert and a duel with no telegraph.
mall|Mall / retail|city|bright, social, slightly surreal|tile white,neon sale red,plastic blue,plant green|storefronts,food court,escalators,signs,arcade|crowds,security,closing time,broken escalators|rival shoppers,security,robots,thieves|vapor_mall,vapor_sunset|shopping,jobs,reputation,store upgrades|the night shift,a contest,the mall after dark|A maze of identical shops with nothing to do.
school|School / campus|city|nostalgic, social, pressured|chalk green,notebook white,locker blue,marker red|classrooms,lockers,gym,cafeteria,notice board|cliques,detention,locked doors,time limits|rivals,bullies,strict teachers|vapor_rain,chip_adventure|schedule,friendship,grades,clubs|the big exam,a secret club,the last day|Endless fetch tasks with no social consequence.
farm|Farm / countryside|forest|patient, seasonal, warm|wheat gold,field green,barn red,sky blue|fields,barns,fences,windmills,market stalls|weather,mud,market prices,energy|crows,pests,rivals|world_celtic,world_mexico|seasons,crops,animals,festivals|the old farm,a town in decline,the harvest festival|Waiting with no task and no visible season change.
'''

# id|name|structure|pacing|difficulty|content unit|best for|watch out
PROGRESSION = r'''
linear_stages|Linear stages|Stage 1 -> 2 -> 3, each a short self-contained test.|One idea per stage; 3-5 stages per sitting.|Rise by combining verbs, not by inflating numbers.|A stage with a safe teach, one twist and a finish.|platformer,shooter_fps,beat_em_up,puzzle_falling|Repetition without a new idea.
world_map|World map / overworld|A map of nodes; each node opens stages or towns.|Player chooses order inside a chapter; bosses gate the next region.|Region levels and optional harder nodes.|A node with a stage, reward and shortcut.|platformer,jrpg,monster_rpg,action_adventure|Backtracking without fast travel.
hub_spoke|Hub and spokes|A safe hub connects to missions or dungeons that return to it.|Short visits to the hub between 10-20 minute spokes.|Each spoke teaches one tool; hub upgrades widen options.|A spoke with a goal, a hazard and a reward that changes the hub.|action_adventure,open_world_3d,adventure_explore|A hub that is only a menu.
metroidvania|Metroidvania / ability gates|One connected map; new abilities open shortcuts and old areas.|Explore, find an ability, revisit, reach the next layer.|Navigation and combat mastery, not stat walls.|A room cluster with one lock and one key ability.|action_adventure,platformer,open_world_2d|A lock with no clue and a long walk back.
open_world|Open world|Many regions and activities reachable in any order.|Main quest plus side stories; the player sets the session.|Region danger bands and optional challenges.|A landmark, a quest, a secret and a fast-travel point.|open_world_2d,open_world_3d,survival_rpg|Empty space and level walls without warning.
chapters|Story chapters|Ordered chapters with a town, a dungeon and a boss each.|15-40 minute chapters; a clear stop after each.|One new party or combat rule per chapter.|A chapter with a goal, a complication and a boss.|jrpg,rpg_linear,monster_rpg|Long cutscenes before the player has agency.
waves|Waves / arenas|Enemies arrive in waves; survive or clear the room.|2-5 minute waves with a breather between.|Wave composition and simultaneous threats.|A wave with one new enemy behaviour.|shmup,beat_em_up,military_shooter,maze_chase|A wave that is only more HP.
endless_score|Endless / score attack|One run, rising pressure, score and rank.|1-10 minute runs; instant restart.|Speed and density rise until failure.|A run with a new pattern band every minute.|runner,puzzle_falling,breakout,shmup|Runs that end in luck, not a readable mistake.
seasons_days|Days and seasons|A calendar of days; each day has tasks, weather and events.|A day is 5-20 minutes; a season is 5-10 days.|Energy, money and weather pressure; festivals as checks.|A day with one goal, one surprise and one relationship beat.|farm_sim,crafting_sim,open_world_3d,job_sim|Waiting with nothing to do.
tiered_unlocks|Tiered unlocks|Spend currency or reputation on tiers of tools and buildings.|A new tier every 2-4 sessions.|Costs and needs rise; old systems stay useful.|A tier with 2-4 meaningful choices.|city_builder,god_sim,crafting_sim,job_sim|Straight-line upgrades with no trade-off.
xp_levels|XP and levels|Actions grant XP; levels grant stats, skills or perks.|A level every 10-30 minutes early, slower later.|Enemy stats and new abilities; avoid pure HP scaling.|A level with one meaningful choice.|jrpg,survival_rpg,monster_rpg,rpg_linear|Grind walls and trap builds.
quest_chain|Quest chain|A leads to B leads to C, with choices and faction reactions.|One quest per 10-20 minute session.|Quest complexity, not just enemy level.|A quest with a goal, a twist and a consequence.|open_world_2d,open_world_3d,survival_rpg|Fetch chains with no character or choice.
roguelike_run|Roguelike run|Procedural rooms, permadeath or meta-unlocks between runs.|20-40 minute runs; short meta progression.|Random combinations and resource scarcity.|A room with a risk/reward choice.|action_adventure,shmup,survival_rpg,maze_chase|Runs decided by an unlucky first room.
sandbox|Sandbox|Tools, no required order, player-set goals.|Open-ended; a session is one project.|Self-imposed and systemic, not scripted.|A tool, a material set or a building type.|city_builder,god_sim,coloring_book,music_maker|No feedback and no visible progress.
tournament|Tournament / ladder|A bracket or series of matches; each opponent adds a tactic.|3-6 minute matches; a cup in 15-30 minutes.|Opponent skill and counterplay.|A match with one new tactic to answer.|fighting,wrestling,racing,kart_racing,basketball,baseball|The same match repeated with higher stats.
puzzle_pack|Puzzle pack|A sequence of hand-made boards with one new rule each.|2-10 minutes per board; a world in 20-40 minutes.|Rule combinations and tighter limits.|A board with a teach, a twist and an aha.|puzzle_platformer,memory_puzzle,puzzle_falling,breakout|Difficulty from hidden rules instead of clever ones.
'''

MODES = r'''
campaign|Campaign|Ordered story levels with a beginning and ending.|The player should feel an authored journey.
endless|Endless|One run that continues until failure.|The core verb is fun in short bursts.
time_attack|Time attack|Finish a known course as fast as possible.|Mastery and replay matter.
survival|Survival|Hold out against rising waves.|Combat or movement tension is the point.
versus|Versus|Two or more players compete.|The rules are readable at a glance.
co_op|Co-op|Players share a goal and split roles.|Roles create talk, not just extra damage.
challenge|Challenge rooms|Short optional tests of one skill.|The main game needs optional mastery.
sandbox|Sandbox|Tools and no required order.|Creation or systems are the fantasy.
new_game_plus|New Game+|Replay with carried tools and harder remixes.|The ending should not be the end.
boss_rush|Boss rush|Back-to-back boss tests.|Bosses are the best content.
practice|Practice / training|A safe place to learn one verb.|The main game is execution-heavy.
'''


def rows(text):
    for raw in text.strip().splitlines():
        raw = raw.strip()
        if raw:
            yield [x.strip() for x in raw.split('|')]


def flags(text):
    return [x.strip() for x in text.split(';') if x.strip()]


def commas(text):
    return [x.strip() for x in text.split(',') if x.strip()]


out = {
    '_note': 'Internal design knowledge for the studio AI. Options are design choices, not legal project paths: use caps_list/get_design for the paths this project actually exposes. All text is original guidance, not copied game content.',
    'version': 1,
    'basics': {
        'core_loop': 'Every game is a loop: the player reads a situation, chooses a verb, gets immediate feedback, and earns progress that changes the next choice. If any part is missing, the loop feels dead.',
        'pillars': [
            {'id': 'fantasy', 'name': 'Player fantasy', 'what': 'The thing the player wants to feel: clever, fast, brave, caring, powerful, creative.', 'test': 'Does every mechanic feed that feeling?'},
            {'id': 'goal', 'name': 'Clear goal', 'what': 'A visible short-term goal and a larger reason to keep playing.', 'test': 'Can the player say what to do next without reading a manual?'},
            {'id': 'verbs', 'name': 'Readable verbs', 'what': 'A small set of actions with distinct outcomes.', 'test': 'Does each button have a job the player can see?'},
            {'id': 'feedback', 'name': 'Immediate feedback', 'what': 'Sound, animation, numbers and screen response that confirm what happened.', 'test': 'Can the player tell a hit from a miss?'},
            {'id': 'fairness', 'name': 'Fair challenge', 'what': 'Failure comes from a readable mistake, not hidden information.', 'test': 'Can the player explain why they lost?'},
            {'id': 'progress', 'name': 'Visible progress', 'what': 'New places, tools, numbers or story that prove the time mattered.', 'test': 'What changed in the last five minutes?'},
            {'id': 'surprise', 'name': 'Surprise within a rule', 'what': 'A new combination of familiar pieces, not a random rule change.', 'test': 'Is the twist understandable in one attempt?'},
            {'id': 'rest', 'name': 'Rest and pace', 'what': 'Quiet beats, safe rooms and breathers make tension work.', 'test': 'Is there a moment to breathe between spikes?'}
        ],
        'feedback': ['Hit: flash, freeze-frame, sound, knockback and a number.', 'Miss: clear whiff sound and no false hit spark.', 'Pickup: sound rises in pitch with value; show the total.', 'Danger: telegraph before damage with colour, sound or animation.', 'Success: short celebration, then get out of the way.'],
        'fairness': ['Telegraph every damaging action.', 'Never spawn a hazard on the player without warning.', 'Keep the camera showing the next decision.', 'Make failure cost time, not the whole run, unless the run is the point.', 'Put checkpoints before difficulty, not after it.'],
        'pacing': ['Alternate tension and release.', 'Introduce, test, combine, surprise.', 'Put the hardest beat near the end of a session, not the start.', 'Let the player stop after a clear win.'],
        'difficulty': ['Easy: one threat at a time, generous timing, clear tells.', 'Normal: two threats, one twist, fair punishment.', 'Hard: combined threats, tighter timing, optional.', 'Never use hidden stat inflation as the only difficulty.'],
        'onboarding': ['Teach by doing, not by a wall of text.', 'One new verb per screen.', 'Put the safe version before the dangerous version.', 'Let the player fail once cheaply, then show the fix.'],
        'economy': ['Every price needs a visible income source.', 'Make the first upgrade affordable in one session.', 'Give the player a meaningful choice between two upgrades at the same tier.', 'Avoid one dominant strategy that makes the rest pointless.'],
        'narrative': ['Story is a reason to act, not a replacement for acting.', 'Give the player a want, an obstacle and a cost.', 'Use environment and NPC behaviour before cutscenes.', 'End on a choice or image that pays off the theme.'],
        'audio': ['One clear sound per verb.', 'Music states: explore, tension, victory, rest.', 'Silence is a tool; use it before a reveal.', 'Never let music hide a needed warning.'],
        'accessibility': ['Remappable controls and a pause that actually pauses.', 'Colour is never the only signal.', 'Text size and contrast options.', 'Assist modes do not need to be hidden or punished.'],
        'scope': ['One strong loop beats five shallow ones.', 'Cut features that do not feed the pillar.', 'Build the smallest complete game first: title, loop, fail, win, credits.', 'Every added system needs a tutorial, a counter and a payoff.'],
        'playtest': ['Watch a new player without explaining.', 'Ask what they were trying to do, not whether they liked it.', 'Note the first confusion, the first unfair death and the first bored moment.', 'Fix the earliest confusion first.']
    },
    'glossary': [
        {'term': 'verb', 'meaning': 'A distinct action the player can take.'},
        {'term': 'core loop', 'meaning': 'The repeated action-feedback-reward cycle.'},
        {'term': 'affordance', 'meaning': 'A visual cue that suggests what can be done.'},
        {'term': 'telegraph', 'meaning': 'A warning before a dangerous action.'},
        {'term': 'hitstop', 'meaning': 'A brief freeze on impact that makes a hit feel heavy.'},
        {'term': 'i-frames', 'meaning': 'Brief invulnerability after damage or a dodge.'},
        {'term': 'checkpoint', 'meaning': 'A safe restart point.'},
        {'term': 'difficulty curve', 'meaning': 'How challenge rises across the game.'},
        {'term': 'power curve', 'meaning': 'How the player’s options and strength grow.'},
        {'term': 'economy', 'meaning': 'Sources and sinks of money, XP or resources.'},
        {'term': 'sink', 'meaning': 'Something that spends a resource so it stays meaningful.'},
        {'term': 'gate', 'meaning': 'A lock that requires a tool, key or skill.'},
        {'term': 'hub', 'meaning': 'A safe central place that connects to missions.'},
        {'term': 'run', 'meaning': 'One attempt in an endless or roguelike game.'},
        {'term': 'build', 'meaning': 'A chosen combination of stats, gear or skills.'},
        {'term': 'meta progression', 'meaning': 'Permanent progress between runs.'},
        {'term': 'juice', 'meaning': 'Feedback effects that make actions feel good.'},
        {'term': 'set-piece', 'meaning': 'A scripted spectacle or unique action sequence.'},
        {'term': 'boss', 'meaning': 'A climax enemy that tests the chapter’s lesson.'},
        {'term': 'post-game', 'meaning': 'Optional content after the main ending.'}
    ],
    'themes': [],
    'progression_models': [],
    'modes': [],
    'genres': {}
}

for t in rows(THEMES):
    if len(t) != 12:
        raise SystemExit('THEMES row has %d fields (want 12): %s' % (len(t), t[0]))
    out['themes'].append({
        'id': t[0], 'name': t[1], 'planner_theme': t[2], 'mood': t[3],
        'palette': commas(t[4]), 'motifs': commas(t[5]), 'hazards': commas(t[6]),
        'enemies': commas(t[7]), 'music': commas(t[8]), 'mechanics': commas(t[9]),
        'story_hooks': commas(t[10]), 'avoid': t[11]
    })

for p in rows(PROGRESSION):
    if len(p) != 8:
        raise SystemExit('PROGRESSION row has %d fields (want 8): %s' % (len(p), p[0]))
    out['progression_models'].append({
        'id': p[0], 'name': p[1], 'structure': p[2], 'pacing': p[3],
        'difficulty': p[4], 'content_unit': p[5], 'best_for': commas(p[6]), 'watch_out': p[7]
    })

for m in rows(MODES):
    if len(m) != 4:
        raise SystemExit('MODES row has %d fields (want 4): %s' % (len(m), m[0]))
    out['modes'].append({'id': m[0], 'name': m[1], 'what': m[2], 'use_when': m[3]})

seen = set()
for g in rows(GENRES):
    if len(g) != 11:
        raise SystemExit('GENRES row has %d fields (want 11): %s' % (len(g), g[0]))
    seen.add(g[0])
    base = next((x for x in BASE if x['id'] == g[0]), None)
    if not base:
        raise SystemExit('Unknown genre id: ' + g[0])
    fam = FAMILY[base['family']]
    options = []
    for o in flags(fam['options']) + flags(g[5]):
        if o not in options:
            options.append(o)
    out['genres'][g[0]] = {
        'name': base['name'], 'family': base['family'], 'about': base['about'],
        'engine': base.get('engine'), 'status': base.get('status'), 'consoles': base.get('consoles', []),
        'controls': base.get('controls'), 'touch_layout': base.get('touch_layout'),
        'default_music': base.get('music'), 'default_art': base.get('art'),
        'core_loop': g[1], 'goal': g[2], 'fail': fam['fail'], 'progression': g[3],
        'session': fam['session'], 'curve': fam['curve'], 'units': g[4],
        'options': options, 'themes': commas(g[6]), 'signature_moments': flags(g[7]),
        'onboarding': g[8], 'ending': g[9], 'avoid': g[10]
    }

missing = set(x['id'] for x in BASE) - seen
if missing:
    raise SystemExit('Genre blueprints missing: ' + ', '.join(sorted(missing)))
if len(out['genres']) != len(BASE):
    raise SystemExit('Genre count mismatch')

path = os.path.join(K, 'presets/game_knowledge.json')
with open(path, 'w') as f:
    json.dump(out, f, indent=1, ensure_ascii=False)
    f.write('\n')
print('wrote', path)
print('genres', len(out['genres']), 'themes', len(out['themes']), 'progression', len(out['progression_models']), 'modes', len(out['modes']))
