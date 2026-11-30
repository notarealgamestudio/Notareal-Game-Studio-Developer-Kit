/* nrshell.js - the game shell every game type gets, on every console.
 *
 * A pair of (game type x console) is only a game if it opens like one: a title, a menu with something to choose,
 * a story that says who you are and what you are doing, and an ending with credits. This module writes that shell
 * into the project and checks it, for all 430 pairs, without pretending a feature an engine cannot draw.
 *
 * Where it ends up:
 *   - P.meta.title / tagline, P.story {intro, goal, ending}, P.credits: read by every kit (engine kit text, title cards).
 *   - P.menu.items: the start menu, editable in the Story tab and shipped as data.
 *   - P.timeline: title -> story card -> the game -> credits. On the DS arcade engine the timeline IS the scene
 *     router (NR.buildDSScenes -> SCNS), so the title, story and credits cards really are screens in the ROM.
 *   - P.cutscenes: intro and ending for the engines that draw CUTS (DS/SNES/PC/2D mini).
 *
 *   NRShell.complete(P, engine) -> {filled[], problems[]}
 *   NRShell.audit(P)            -> {ok, missing[]}
 *   NRShell.set(P, path, value) -> true
 */
(function (root) {
    'use strict';
    const S = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const GM = () => (isNode ? require('./nrgame.js') : root.NRGameMenus);

    const MENU = [['Start', 'play'], ['Story', 'story'], ['How to play', 'help'], ['Credits', 'credits']];

    /* Story presets are deliberately engine-shaped: a puzzle game should not open like a platformer.
       Every string is original; the player can replace any of it in the Story tab or with NRShell.set. */
    const STORY = {
        side2d: {
            name: '2D platformer',
            intro: 'The morning train into {title} never arrived. You wake at the edge of the Sunken Kingdom with one map, one empty satchel and a trail of broken lanterns leading toward the old capital.',
            goal: 'Cross the kingdom\u2019s four regions, wake the lost beacons, and reach the capital before the tide floods the last road home.',
            ending: 'The final beacon burns again. The road home is open, the people of {title} are safe, and the sun finally reaches the valley. Thanks for playing.'
        },
        world: {
            name: 'World / RPG',
            intro: 'A sealed letter arrives with your name on it and a map drawn in a hand you thought you had buried. {title} is a land of small towns, old roads and promises that outlived the people who made them.',
            goal: 'Follow the map, earn the trust of each settlement, and decide who will hold the valley when the old order finally falls.',
            ending: 'The road ends where it began, but the valley is changed. Your choices are written into {title}\u2019s future, and the next traveller will hear your name. Thanks for playing.'
        },
        money: {
            name: 'Money Stackaz',
            intro: 'The vault of {title} opens at midnight and the only way out is up. Gold and pink blocks fall faster with every line you clear, and the bank has one rule: do not let the stack reach the ceiling.',
            goal: 'Stack the falling money, clear lines and fill the vault before the blocks reach the top. Every piece in the bank can be redrawn in the Puzzle tab.',
            ending: 'The last line clears, the vault doors open and the town\u2019s money is finally counted. You built the stack. Thanks for playing.'
        },
        puzzle: {
            name: 'Puzzle',
            intro: 'Every night the same pattern appears in the window of {title}: a grid of lights, one missing piece, and a message that vanishes before you can read it twice.',
            goal: 'Clear the board, solve the pattern and uncover who has been sending the messages before the last light goes out.',
            ending: 'The final pattern clicks into place. The message is yours now, and the window is dark for the first time in years. Thanks for playing.'
        },
        fight: {
            name: 'Fighting',
            intro: 'The bell in the old arena has rung for a challenger nobody expected. {title} has one night, one ring and a crowd that remembers every mistake.',
            goal: 'Learn your opponent\u2019s rhythm, survive the rounds and claim the belt without losing the person you were before the fight.',
            ending: 'The arena falls quiet, then roars. You leave the belt on the mat and walk out with the only thing that mattered. Thanks for playing.'
        },
        wrestling: {
            name: 'Wrestling',
            intro: 'The independent circuit in {title} has one night left before the building closes for good. You have a locker, a borrowed pair of boots and a contract with no guarantees. Eight matches stand between you and the last show.',
            goal: 'Work your way up the card, earn the champion\u2019s attention and leave the last show with a name the crowd remembers.',
            ending: 'The building goes quiet, then loud enough to shake the lights. You leave the belt in the ring and walk out through the crowd with the only thing you came in with: a name they will remember. Thanks for playing.'
        },
        music: {
            name: 'Music maker',
            intro: 'The Hollow has lost its sound. In {title}, every street is a stage and every empty speaker is waiting for a song that can wake the town.',
            goal: 'Build a set from the city\u2019s broken rhythms, chain the patterns into a song, and play it loud enough to bring the Hollow back.',
            ending: 'The last pattern loops into the night and the Hollow answers with a thousand small lights. The song is yours now. Thanks for playing.'
        },
        bracelet: {
            name: 'Bracelet / life sim',
            intro: 'You inherit a tiny bead shop in {title}, a box of mismatched threads and a note: \u201cMake something people keep.\u201d The town is full of people with stories they have not told yet.',
            goal: 'Build the shop, learn what each customer needs, and turn one small counter into the place everyone comes back to.',
            ending: 'The shop window glows late into the evening. Your bracelets are on wrists all over town, and the note finally makes sense. Thanks for playing.'
        },
        godsim: {
            name: 'God sim',
            intro: 'A single spark opens in the dark. In {title} you are the hand behind the first fire, the first sea, the first creature that looks up and wonders who made the sky.',
            goal: 'Guide life from the first cell to the final age, balancing growth, wonder and the survival of everything you have made.',
            ending: 'The universe you tended looks back at you. Whatever it becomes next, it carries your choices. Thanks for playing.'
        },
        race: {
            name: 'Racing',
            intro: 'The last open road in {title} is closing at sunrise. One race, one impossible route, and a starting grid full of people who have never lost it.',
            goal: 'Master every corner, use the road and the rivals, and cross the final line before the gates close for good.',
            ending: 'The engine cuts out at the finish. Behind you the road is empty, ahead the horizon is open. You made it. Thanks for playing.'
        },
        fps: {
            name: 'Shooter',
            intro: 'The radio goes dead at exactly 04:12. {title} is a city of locked doors, broken lights and a signal that should not be coming from inside the walls.',
            goal: 'Push through the occupied sectors, recover the source of the signal and get your squad out before the city is sealed.',
            ending: 'The signal dies, the doors open, and the city takes its first clean breath in years. Your squad walks out together. Thanks for playing.'
        },
        skate: {
            name: 'Skate / trick sports',
            intro: 'The city is rebuilding {title} one block at a time, and the only thing it has not paved over is the old skate park. Tonight it belongs to whoever can still land the line.',
            goal: 'Link grinds, grabs and manuals across the park, hit the session goal and put your name on the last wall before sunrise.',
            ending: 'The last trick lands clean. The park erupts, the sun comes up, and the city remembers why it kept the concrete. Thanks for playing.'
        },
        sandbox3d: {
            name: '3D platformer',
            intro: 'The stars above {title} are going out one by one. A strange king has built his castle over the old mountain, and every road to the sky now ends in lava.',
            goal: 'Collect the stars, cross the lava course, climb the wall-kick tower and take the mountain back from the King Walker.',
            ending: 'The last star returns to the sky. The mountain is quiet, the lava cools, and {title} has its horizon back. Thanks for playing.'
        },
        side3d: {
            name: '3D side-scroller',
            intro: 'The old coastal railway of {title} has one line left, a broken bridge and a signal that keeps moving just ahead of you. The city is waiting for the last train.',
            goal: 'Run the line from end to end, clear the gaps and reach the station before the storm takes the tracks.',
            ending: 'The last train pulls in under its own power. The station lights come on, one after another, all the way home. Thanks for playing.'
        },
        store3d: {
            name: 'Store / job sim',
            intro: 'The night shift at {title} starts with three customers, one broken register and a storeroom nobody has cleaned since the last manager vanished.',
            goal: 'Keep the shop open, learn the stock, handle every customer and survive until the morning handover.',
            ending: 'The sun rises on a clean counter and a full shelf. The next shift walks in, and for the first time the shop feels like it will make it. Thanks for playing.'
        },
        warfare3d: {
            name: 'Warfare',
            intro: 'The front has moved into {title} overnight. The streets are empty, the radio is compromised, and command needs one squad to hold the line until the convoy gets out.',
            goal: 'Take the strongpoints, protect the convoy and break the enemy\u2019s hold on the city before the last bridge is lost.',
            ending: 'The convoy clears the bridge. Behind it, the city is quiet, and the line holds long enough for morning. Thanks for playing.'
        },
        rpg3d: {
            name: '3D RPG',
            intro: 'The wasteland around {title} has one working settlement and one working lie: that the old world can be rebuilt exactly as it was. You arrive with a broken radio and a name someone still remembers.',
            goal: 'Scavenge, trade, take sides and find the truth buried under the settlement before the next raid arrives.',
            ending: 'The settlement\u2019s lights stay on through the night. The wasteland is still out there, but it is no longer the only story. Thanks for playing.'
        },
        life3d: {
            name: 'Life sim',
            intro: 'You arrive in {title} with a suitcase, a notebook of designs and a key to a shop that has been closed for three years. Everyone in town has an opinion about what you should do with it.',
            goal: 'Meet the town, build the business, design something people love and make the shop part of the town\u2019s life again.',
            ending: 'The shop is full, the town is louder, and the notebook is almost out of pages. You are not a visitor anymore. Thanks for playing.'
        },
        sports: {
            name: 'Sports',
            intro: 'The season in {title} comes down to one final match, one packed stand and a team that has spent all year learning how to play for each other.',
            goal: 'Read the other side, make the plays that matter and win the final without forgetting why the team started.',
            ending: 'The final whistle goes and the stand comes down around you. The trophy is small; the season was not. Thanks for playing.'
        },
        arcade: {
            name: 'Arcade',
            intro: 'One coin, one life and a high score that has stood in {title} for longer than anyone can remember. The machine is waiting.',
            goal: 'Clear every wave, keep the combo alive and put your initials above the oldest name on the board.',
            ending: 'The board blinks, accepts three new letters and goes quiet. Somebody else will be along to try. Thanks for playing.'
        },
        military: {
            name: 'Military shooter',
            intro: 'Command has lost contact with {title}. The compound is dark, the extraction window is closing, and the only people still answering the radio are the ones who were supposed to be captured.',
            goal: 'Clear the compound, recover the black file and reach extraction before the last window closes.',
            ending: 'The chopper lifts off with the file and the squad. Below, the compound goes dark, and the war finally has a full stop. Thanks for playing.'
        },
        paint: {
            name: 'Coloring book',
            intro: 'A blank page, a box of colours and a rainy afternoon in {title}. Every page in the book is a small world waiting for someone to decide what it looks like.',
            goal: 'Finish the pages, fill the world with colour and make the book yours from the first line to the last.',
            ending: 'The book closes on a page that did not exist before you opened it. Tomorrow there will be another blank page. Thanks for playing.'
        },
        default: {
            name: 'General',
            intro: '{title} opens on a small world with one problem and one person able to fix it.',
            goal: 'Get to the end of every level in {title}.',
            ending: 'The last flag is down and {title} is over. Thanks for playing.'
        }
    };
    /* Every preset is a complete short campaign, not a blurb. Four chapters sit between the opening and the
       ending; the Story tab edits them, the in-game Story page pages through them, and the timeline/cutscene
       sync turns them into real scenes for the engines that draw story cards. */
    const ARCS = {
        side2d: [
            ['The Broken Lantern', 'A ferryman finds you at the waterline and trades his last lantern for your map. He says the beacons went dark in a single night, and that the tide is already higher than it should be.', 'Reach the first village and light the harbour beacon.'],
            ['The Sunken Road', 'The old road disappears under the water at the second gate. Fishermen have tied bells to the markers; follow the sound, not the stones, and the drowned quarter will let you pass.', 'Cross the flooded quarter without losing the bell line.'],
            ['The Keeper of the Capital', 'The capital keeper has been waiting for someone with your map. She admits the beacons were not a warning but a lock, and the thing under the palace has been pushing it open.', 'Climb the capital tower and wake the third beacon.'],
            ['The Last Light', 'The tide breaks through the lower streets as you reach the final beacon. There is only time to light it once, and the keeper asks you to choose which road home the kingdom will remember.', 'Light the final beacon and hold the road until dawn.']
        ],
        world: [
            ['The Letter', 'The letter contains a route you drew as a child and a line in your mother\u2019s hand: \u201cThe valley forgets its promises. Do not let it forget yours.\u201d The first town on the map has already barred its gates.', 'Reach the first settlement and learn why the roads are closed.'],
            ['Three Towns, Three Prices', 'Each settlement will open its road for a different price: a favour, a secret, or a name. The people who ask are not villains; they are afraid of what the valley becomes when the old order falls.', 'Earn passage through all three settlements.'],
            ['The Name Under the Map', 'At the centre of the valley you find the person who wrote the letter, alive and keeping a ledger of every promise the valley broke. They offer you the truth, but only if you agree to carry it back.', 'Decide who will hold the valley and take the ledger.'],
            ['The Road Home', 'The old order collapses faster than anyone planned. The roads you opened are the only ones still passable, and every town is waiting to see which way you walk.', 'Return through the valley and choose what survives.']
        ],
        money: [
            ['Midnight Opening', 'The bank vault opens on its own at midnight. A voice from the intercom explains the rules: clear the falling money, keep the stack below the ceiling and the vault will let one person leave rich.', 'Survive the first rush and clear ten lines.'],
            ['The Pink Block', 'The vault starts sending pink blocks that split when they land. The intercom calls them withdrawals. The bank\u2019s old manager left a note tucked inside one of them.', 'Clear a line made only of pink blocks.'],
            ['The Auditor', 'A second voice joins the intercom. The auditor says the vault is not a game but a ledger, and every block you clear is a debt someone else has to pay. The stack gets faster while she talks.', 'Reach the vault floor and read the auditor\u2019s ledger.'],
            ['Closing Time', 'The last stack reaches the ceiling and the doors start to close. There is one line left to clear and one choice: take the money, or take the ledger that proves where it came from.', 'Clear the final line and leave the vault.']
        ],
        puzzle: [
            ['The Window', 'The pattern appears in the window at exactly 2:13 every night. This time it leaves one light on, and the light is pointing at a door in your own building.', 'Recreate the window pattern and find the marked door.'],
            ['The Missing Piece', 'Behind the door is a room of half-finished grids. Each one is missing a single piece, and each missing piece matches a night you cannot remember.', 'Solve three incomplete grids and recover the missing nights.'],
            ['The Sender', 'The patterns were never messages from outside. They are a map of the building, drawn by someone who has been locked in the grid for years and needs one last line cleared.', 'Clear the central grid and open the sender\u2019s room.'],
            ['Last Light', 'The final pattern is the window itself. Completing it will free the sender, but it will also switch off every light in the building for good.', 'Finish the final pattern and decide what stays lit.']
        ],
        wrestling: [
            ['The Opener', 'The promoter puts you in the opener against a veteran, {opponent}, who has worked this building longer than the roof has held. The crowd is close enough to hear everything.', 'Win the opening match and earn a locker.'],
            ['The Enforcer', 'The champion sends his enforcer to the parking lot after the show. The cameras are off and nobody is coming to break it up.', 'Survive the enforcer and earn a title shot.'],
            ['The Cage', 'The final qualifier is a cage escape. The champion watches from the front row while the building starts taking down the chairs.', 'Escape the cage and reach the last show.'],
            ['The Last Show', 'The main event is you against the champion with no disqualification and no time limit. The locker room watches from the curtain.', 'Beat the champion and leave with your name.']
        ],
        fight: [
            ['The Challenger', 'The old arena has not sold a ticket in years. Tonight it is full, and the champion has agreed to one last defence against a challenger nobody can name.', 'Win your qualifying bout and reach the ring.'],
            ['The Champion\u2019s Rhythm', 'The champion does not fight angry. He fights like a metronome, and every round he learns one more thing about you. Your corner wants you to break the rhythm; the crowd wants you to survive it.', 'Survive three rounds and find the champion\u2019s tell.'],
            ['The Belt', 'Between rounds, the promoter offers you the belt if you take a fall. The champion hears it and does not look surprised. The arena is suddenly very quiet.', 'Refuse the deal and finish the fight on your feet.'],
            ['The Walk Out', 'The final bell is not the end of the night. The belt is on the mat, the crowd is on its feet, and the person you were before the fight is waiting in the tunnel.', 'Leave the arena the way you choose.']
        ],
        music: [
            ['The Silent Street', 'The Hollow has lost its sound. You find a working speaker in an empty shop, and when you tap it the whole street flickers like it is trying to remember a song.', 'Build your first pattern and wake the shop speaker.'],
            ['The Sample Hunt', 'The city\u2019s sounds are scattered across rooftops, drains and old machines. Each one is a piece of a larger track that somebody started and never finished.', 'Collect four city sounds and chain them into a set.'],
            ['The Night the Music Stopped', 'You find the unfinished track and the reason the Hollow went quiet: the last performer stopped playing when the crowd stopped listening. The city has been holding its breath since.', 'Finish the unfinished track and play it from the tallest rooftop.'],
            ['A Thousand Small Lights', 'The set reaches every street at once. Windows open, speakers crackle, and the Hollow answers with a sound that is not quite applause.', 'Play the final set and bring the Hollow back.']
        ],
        bracelet: [
            ['The Note', 'You inherit a bead shop, a box of mismatched thread and a note: \u201cMake something people keep.\u201d The first customer arrives before you have finished unlocking the door.', 'Open the shop and make your first bracelet.'],
            ['The Regulars', 'Each customer wants something they cannot quite describe. A nurse wants a colour for a night shift; a boy wants a bracelet that will survive a summer; an old man wants one that matches a photograph.', 'Serve five customers and learn what they keep.'],
            ['The Empty Window', 'The shop across the street starts selling the same bracelets for half the price. Your regulars stay, but the window looks emptier every morning.', 'Keep the shop open through the slow week.'],
            ['Something People Keep', 'The town fair gives you one table and one afternoon. You lay out every bracelet you have made, including the first one, and wait to see which stories come back to you.', 'Take the shop to the fair and finish the note\u2019s promise.']
        ],
        godsim: [
            ['The First Spark', 'A single spark opens in the dark. You do not have hands, but the world answers when you reach for it: fire catches, water gathers, and something small turns toward the light.', 'Shape the first land and let life begin.'],
            ['The First Question', 'A creature looks up and asks who made the sky. You can answer with a sign, a storm or silence. Whatever you choose becomes the first thing your world believes about you.', 'Guide the first civilization through its first age.'],
            ['The Fracture', 'The world splits along the places you ignored. Two peoples claim the same river; both pray to you; neither can hear the other.', 'Settle the river without ending the world.'],
            ['The Singularity', 'The universe you tended reaches the end of its age. It looks back at you, and for the first time the choice is not yours alone.', 'Guide your world into its final age.']
        ],
        race: [
            ['The Closing Road', 'The last open road closes at sunrise. The starting grid is full of drivers who have never lost it, and the route map has one corner nobody has ever taken at speed.', 'Qualify for the final race.'],
            ['The Long Corner', 'The first sector is clean and fast. The second is a trap: the road narrows where the map says it widens, and the rival in front of you is braking early on purpose.', 'Learn the long corner and stay on the lead lap.'],
            ['The Driver Behind', 'A car you have not seen all night appears in your mirrors and stays there. Its driver knows your line better than you do. The old road starts to break apart under both of you.', 'Hold the lead through the broken sector.'],
            ['The Finish', 'The gates are closing when the final straight appears. Behind you the road is empty; ahead the horizon is open. The race is no longer about the others.', 'Cross the final line before the gates close.']
        ],
        fps: [
            ['04:12', 'The radio goes dead at exactly 04:12. The last transmission came from inside the sealed sector, in a voice that belongs to someone on your squad.', 'Enter the occupied sector and find the signal source.'],
            ['The Locked Floor', 'Every door on the lower floor is locked from the inside. The cameras still work, and one of them is following you instead of the corridor.', 'Restore power and open the lower floor.'],
            ['The Voice', 'The signal is not a distress call. It is a recording of your squad\u2019s last mission, playing on a loop to keep something in the building awake.', 'Reach the broadcast room and identify the voice.'],
            ['The Clean Breath', 'The source is a transmitter wired into the city\u2019s air system. Shutting it down will open every door at once, including the ones you did not come through.', 'Destroy the signal and get the squad out.']
        ],
        skate: [
            ['The Last Concrete', 'The city is rebuilding the block one lot at a time, and the old skate park is the only thing it has not paved over. Tonight the gate is open and the lights are on.', 'Land your first line in the parking lot.'],
            ['The Bowl', 'The bowl has been resurfaced with something that is not quite concrete. The older skaters say it eats wheels; the younger ones say it is the fastest thing in the city.', 'Clear the bowl and post a session score.'],
            ['The Wall', 'The last wall in the park is a mural of every skater who ever rode here. There is one blank panel left, and the city is painting over it at sunrise.', 'Land the wall line before the paint crew arrives.'],
            ['Sunrise Session', 'The park is full and the sun is coming up. One last line will decide whose name goes on the wall, and everybody knows it.', 'Land the final line and put your name on the wall.']
        ],
        sandbox3d: [
            ['The Dimming Sky', 'The stars above {title} are going out one by one. A strange king has built his castle over the old mountain, and every road to the sky now ends in lava.', 'Reach the foot of the mountain and collect the first star.'],
            ['The Lava Course', 'The king\u2019s road runs straight through the lava fields. The platforms move when you look away, and the only safe path is the one the old mountain remembers.', 'Cross the lava course and reach the wall-kick tower.'],
            ['The King Walker', 'At the top of the tower, the King Walker is waiting in a machine built from the mountain itself. He offers you the stars if you agree to leave the sky dark.', 'Climb the tower and face the King Walker.'],
            ['The Last Star', 'The castle begins to fall the moment the machine stops. One star is left in the king\u2019s hand, and the road home is already breaking apart beneath it.', 'Return the last star to the sky and escape the castle.']
        ],
        side3d: [
            ['The Last Line', 'The coastal railway has one line left, a broken bridge and a signal that keeps moving just ahead of you. The city is waiting for the last train.', 'Reach the first station and restart the line.'],
            ['The Broken Bridge', 'The bridge is out and the storm is coming in from the sea. The old maintenance road runs beneath the tracks, close enough to jump but not close enough to trust.', 'Cross the maintenance road and repair the signal.'],
            ['The Signal', 'The moving signal is not a fault. Someone is driving the last train ahead of you, clearing the line and refusing to stop.', 'Catch the last train before the storm reaches the station.'],
            ['The Station Lights', 'The last train pulls in under its own power. The station lights come on one after another, all the way home, and the city finally exhales.', 'Bring the last train home.']
        ],
        store3d: [
            ['The Night Shift', 'The night shift starts with three customers, one broken register and a storeroom nobody has cleaned since the last manager vanished.', 'Open the shop and survive the first hour.'],
            ['The Storeroom', 'Behind the storeroom door is a stock list in the last manager\u2019s handwriting and a back room full of things the shop was never supposed to sell.', 'Clear the storeroom and restock the shelves.'],
            ['The Morning Rush', 'The morning rush arrives before the sun does. Every customer wants the one thing that is not on the shelf, and the register starts printing receipts by itself.', 'Get through the morning rush without closing.'],
            ['The Handover', 'The next shift walks in to a clean counter and a full shelf. For the first time the shop feels like it will make it; the last manager\u2019s list has one item left unchecked.', 'Finish the handover and decide what the shop becomes.']
        ],
        warfare3d: [
            ['The Front', 'The front has moved into {title} overnight. The streets are empty, the radio is compromised, and command needs one squad to hold the line until the convoy gets out.', 'Take the first strongpoint and open the convoy route.'],
            ['The Convoy', 'The convoy is moving slower than the map allows. Every bridge on the route is contested, and the enemy has started using the city\u2019s own broadcast towers to mark your position.', 'Protect the convoy through the bridge district.'],
            ['The Last Bridge', 'The last bridge is wired and the convoy is still on the wrong side. Command gives you a choice: hold the bridge or blow it and save the squad.', 'Hold the last bridge until the convoy crosses.'],
            ['Morning', 'The convoy clears the bridge. Behind it the city is quiet, and the line holds long enough for morning. Somebody on the radio finally says your squad\u2019s name.', 'Get the squad out and report the line held.']
        ],
        rpg3d: [
            ['The Broken Radio', 'The wasteland around {title} has one working settlement and one working lie: that the old world can be rebuilt exactly as it was. You arrive with a broken radio and a name someone still remembers.', 'Reach the settlement and trade for a working radio.'],
            ['The Scavenger\u2019s Map', 'A scavenger sells you a map to a pre-war cache, then warns you not to open it inside the walls. The settlement\u2019s council wants the cache for itself.', 'Find the cache and decide who gets the map.'],
            ['The Raid', 'The next raid arrives earlier than anyone predicted. The council\u2019s lie starts to come apart at the same time, and the person who remembers your name is the only one telling the truth.', 'Defend the settlement and uncover the council\u2019s secret.'],
            ['The Lights Stay On', 'The settlement\u2019s lights stay on through the night. The wasteland is still out there, but it is no longer the only story, and the radio finally answers.', 'Secure the settlement\u2019s future and choose what you rebuild.']
        ],
        life3d: [
            ['The Key', 'You arrive in {title} with a suitcase, a notebook of designs and a key to a shop that has been closed for three years. Everyone in town has an opinion about what you should do with it.', 'Open the shop and meet the neighbours.'],
            ['The Notebook', 'The notebook has more designs than the shop has shelves. A local maker offers to help, but only if you agree to sell one thing that is not your own.', 'Stock the shop and finish your first collection.'],
            ['The Town Meeting', 'The town meeting is about the empty shop on the corner. Some people want a chain store; some want the square back; nobody has asked the person who actually owns it.', 'Make the shop part of the town\u2019s plan.'],
            ['The Window', 'The shop is full, the town is louder, and the notebook is almost out of pages. You put the last design in the window and step outside to look at it from the street.', 'Finish the collection and make the shop your own.']
        ],
        sports: [
            ['The Final Week', 'The season in {title} comes down to one final match. The team has spent all year learning how to play for each other, and the final week is the first time it shows.', 'Train the team and choose your final lineup.'],
            ['The Other Side', 'The other side has studied every match you played. Their captain knows your best play and your worst habit, and the crowd knows it too.', 'Read the other side and adapt the game plan.'],
            ['The Third Quarter', 'The final turns in the third quarter. The team is behind, the bench is short, and the player who has been carrying the season asks for the ball one last time.', 'Take the lead without losing the team.'],
            ['The Final Whistle', 'The final whistle goes and the stand comes down around you. The trophy is small; the season was not. Somebody asks what happens next, and for once nobody has a plan.', 'Win the final and bring the team home.']
        ],
        arcade: [
            ['One Coin', 'One coin, one life and a high score that has stood in {title} for longer than anyone can remember. The machine is waiting, and the screen still shows the oldest name on the board.', 'Insert a coin and clear the first wave.'],
            ['The Pattern', 'The waves start repeating, but the patterns are not quite the same. Somebody has been watching you play and changing the machine between runs.', 'Clear three waves without losing a life.'],
            ['The Old Name', 'The oldest name on the board belongs to the person who built the machine. They left a message in the attract screen: the high score is a lock, not a record.', 'Reach the high score and read the message.'],
            ['Three Letters', 'The board blinks, accepts three new letters and goes quiet. Somebody else will be along to try, but tonight the machine remembers your name.', 'Set the new high score and finish the run.']
        ],
        military: [
            ['The Dark Compound', 'Command has lost contact with {title}. The compound is dark, the extraction window is closing, and the only people still answering the radio are the ones who were supposed to be captured.', 'Enter the compound and locate the black file.'],
            ['The Holding Block', 'The holding block is empty except for a radio still tuned to your squad\u2019s channel. Somebody wanted you to hear what happened here.', 'Recover the recording and find the extraction route.'],
            ['The Black File', 'The file is not a document. It is a list of names, and one of them is yours. The extraction window starts closing early.', 'Take the file and reach the extraction point.'],
            ['The Chopper', 'The chopper lifts off with the file and the squad. Below, the compound goes dark, and the war finally has a full stop, or something that will pass for one.', 'Get the squad and the file out.']
        ],
        paint: [
            ['The Blank Page', 'A blank page, a box of colours and a rainy afternoon in {title}. Every page in the book is a small world waiting for someone to decide what it looks like.', 'Finish the first page and choose a palette.'],
            ['The Colours That Were Left', 'Some pages have already been started in a hand that is not yours. The colours are strange together, and the picture only makes sense when you keep going.', 'Complete three pages in someone else\u2019s palette.'],
            ['The Last Page', 'The last page is not blank. It is a drawing of the room you are sitting in, with one empty space at the table and a pencil resting beside it.', 'Finish the last page and fill the empty space.'],
            ['Another Afternoon', 'The book closes on a page that did not exist before you opened it. Tomorrow there will be another blank page, and the rain is already starting.', 'Finish the book and start a new page.']
        ],
        default: [
            ['The Problem', '{title} opens on a small world with one problem and one person able to fix it. The first step is always smaller than the problem and harder than it looks.', 'Take the first step and meet the people who can help.'],
            ['The Detour', 'The direct road is closed. The long way is full of people who need something before they can open the next gate, and each of them remembers a different version of the truth.', 'Follow the detour and earn the next gate.'],
            ['The Cost', 'The problem is bigger than the world was told. Fixing it will cost something the hero has been carrying since the beginning, and there is no version where nobody pays.', 'Reach the heart of the problem and choose the cost.'],
            ['The Last Flag', 'The last flag is down and {title} is over. The world is not perfect, but it is open again, and the next person through the gate will find it that way.', 'Finish the last challenge and see the ending.']
        ]
    };
    const ALIAS = { platformer: 'side2d', platformer_3d: 'sandbox3d', sidescroller_3d: 'side3d', sidescroller: 'side2d',
        action_adventure: 'world', monster_rpg: 'world', jrpg: 'world', rpg_linear: 'world', open_world_2d: 'world', open_world_3d: 'world',
        farm_sim: 'world', survival_rpg: 'rpg3d', adventure_explore: 'world', puzzle_falling: 'puzzle', match3: 'puzzle',
        fighting: 'fight', wrestling: 'fight', brawler: 'fight', beat_em_up: 'fight', music_maker: 'music', crafting_sim: 'bracelet', god_sim: 'godsim',
        racing: 'race', kart_racing: 'race', shooter_fps: 'fps', shooter_tps: 'fps', military_shooter: 'military', rail_shooter: 'fps',
        shmup: 'arcade', gradius: 'arcade', breakout: 'arcade', rail: 'fps', maze: 'puzzle', memory: 'puzzle', falling: 'puzzle', money: 'puzzle', sim: 'godsim', craft: 'bracelet',
        hoops: 'sports', basketball: 'sports', baseball: 'sports', combat: 'fight', trick_sports: 'skate', snowboarding: 'skate', bmx: 'skate', job_sim: 'store3d', coloring_book: 'paint',
        store3d: 'store3d', sandbox3d: 'sandbox3d', side3d: 'side3d', warfare3d: 'warfare3d', rpg3d: 'rpg3d', life3d: 'life3d' };
    const fill = (s, title) => String(s).replace(/\{title\}/g, title || 'this game');
    S.storyKey = (P, engine) => {
        P = P || {};
        /* a wrestling project uses the wrestling story even when its engine is the shared fight engine */
        if (P.genre === 'wrestling' && STORY.wrestling) return 'wrestling';
        const mode = P.arcade && P.arcade.mode;
        if (mode && STORY[mode]) return mode;
        if (mode && ALIAS[mode] && STORY[ALIAS[mode]]) return ALIAS[mode];
        if (engine && STORY[engine]) return engine;
        const g = P.genre && (STORY[P.genre] ? P.genre : ALIAS[P.genre]);
        return g && STORY[g] ? g : 'default';
    };
    S.storyFor = (P, engine) => { const id = S.storyKey(P, engine); return { id, name: STORY[id].name }; };
    S.presets = () => Object.keys(STORY).filter(id => id !== 'default').map(id => ({ id, name: STORY[id].name }));
    const arcFor = (key, title) => (ARCS[key] || ARCS.default).map(([name, text, objective], i) => ({
        title: fill(name, title), speaker: 'Narrator', text: fill(text, title), objective: fill(objective, title), chapter: i + 1
    }));
    S.chaptersFor = (P, engine) => arcFor(S.storyKey(P || {}, engine), (P && P.meta && P.meta.title) || 'this game');
    /* the editable chapters in a project, with a complete arc filled in when there is none */
    S.chapters = P => {
        if (!P) return [];
        P.story = P.story || {};
        if (!Array.isArray(P.story.chapters) || !P.story.chapters.length) P.story.chapters = S.chaptersFor(P);
        return P.story.chapters;
    };
    S.applyStory = (P, id) => {
        const key = STORY[id] ? id : S.storyKey(P);
        if (!P || !STORY[key]) return { ok: false, msg: 'There is no story preset called ' + id + '.' };
        const title = (P.meta && P.meta.title) || (P.arcade && P.arcade.cfg && P.arcade.cfg.title) || 'this game';
        const before = Object.assign({}, P.story || {}), d = S.defaults(title, P.genre, key, P);
        P.story = Object.assign({}, P.story || {}, d);
        if (P.menu) P.menu.about = d.goal;
        if (Array.isArray(P.cutscenes)) for (const c of P.cutscenes) if (c) {
            const when = c.when === 'ending' ? 'ending' : 'intro';
            if (c.shell || !c.text || c.text === before[when]) c.text = d[when];
        }
        if (Array.isArray(P.timeline)) for (const s of P.timeline) if (s && (s.type === 'cutscene' || s.kind === 'cutscene')) {
            if (!s.text || s.text === before.intro) { s.text = d.intro; if (Array.isArray(s.lines) && s.lines[0]) s.lines[0].text = d.intro; }
        }
        S.syncChapters(P);
        return { ok: true, key, name: STORY[key].name, story: P.story };
    };

    S.defaults = (title, genre, engine, P) => {
        const key = S.storyKey(Object.assign({ genre }, P || {}), engine);
        const d = STORY[key] || STORY.default;
        return { intro: fill(d.intro, title), goal: fill(d.goal, title), ending: fill(d.ending, title),
            chapters: arcFor(key, title),
            credits: (title || 'This game') + ' was made with Notareal Game Studio. Design, art and music: you.' };
    };

    const blank = v => !v || !String(v).trim();

    /* write the shell into a project. Idempotent: what is already there is kept. */
    S.complete = (P, engine) => {
        if (!P) return { filled: [], problems: ['No project.'] };
        const filled = [], problems = [];
        const title = (P.meta && P.meta.title) || (P.arcade && P.arcade.cfg && P.arcade.cfg.title) || 'My Game';
        P.meta = P.meta || {}; if (blank(P.meta.title)) P.meta.title = title;
        if (blank(P.meta.tagline)) { const gn = String(P.genre || 'game').replace(/_/g, ' ').replace(/\bjrpg\b/g, 'role-playing').replace(/\brpg\b/g, 'role-playing').replace(/\bshmup\b/g, 'shoot-em-up').replace(/\bminigames\b/g, 'mini-game'); P.meta.tagline = 'An original ' + gn + ' for ' + String(P.console || 'DS').toUpperCase(); filled.push('tagline'); }
        const d = S.defaults(title, P.genre, engine, P);
        P.story = Object.assign({}, d, P.story || {});
        for (const k of ['intro', 'goal', 'ending']) if (blank(P.story[k])) { P.story[k] = d[k]; filled.push('story ' + k); }
        if (!Array.isArray(P.story.chapters) || P.story.chapters.length < 4) { P.story.chapters = d.chapters.map(ch => Object.assign({}, ch)); filled.push('four story chapters'); }
        if (blank(P.credits)) { P.credits = typeof P.story.credits === 'string' ? P.story.credits : d.credits; filled.push('credits'); }
        const G = GM();
        const oldDefault = G && G.isOldGeneric(P.menu && P.menu.items);
        if (!P.menu || !Array.isArray(P.menu.items) || !P.menu.items.length || oldDefault) {
            P.menu = { title: title, items: G ? G.defaultMenu(P, engine) : MENU.map(([label, action]) => ({ label, action })), about: P.story.goal };
            filled.push(oldDefault ? 'genre start menu' : 'start menu');
        } else if (!P.menu.items.some(i => i && (i.action === 'play' || i.action === 'mode'))) {
            P.menu.items.unshift({ label: 'Start', action: 'play' }); filled.push('Start menu item');
        }
        /* the engines that draw cutscenes: a real intro and ending, not just fields */
        const CUT = ['side2d', 'mini', 'rpgmini', 'race', 'puzzle', 'fight'];
        if (CUT.includes(engine)) {
            P.cutscenes = Array.isArray(P.cutscenes) ? P.cutscenes : [];
            const who = (P.cast && P.cast[0] && P.cast[0].name) || '';
            if (!P.cutscenes.some(c => c && (c.when || 'intro') === 'intro' && !blank(c.text))) {
                P.cutscenes.unshift({ when: 'intro', level: 0, speaker: who, text: P.story.intro, duration: 300, shell: true }); filled.push('intro cutscene');
            }
            if (!P.cutscenes.some(c => c && c.when === 'ending' && !blank(c.text))) {
                P.cutscenes.push({ when: 'ending', level: 0, speaker: who, text: P.story.ending, duration: 300, shell: true }); filled.push('ending cutscene');
            }
            /* the character from the Characters tab speaks the intro, so editing the cast changes the story */
            const intro = P.cutscenes.find(c => c && (c.when || 'intro') === 'intro' && !blank(c.text));
            if (intro && blank(intro.speaker) && who) { intro.speaker = who; filled.push('cast speaker'); }
        }
        /* the timeline: title, the story, the game, the credits. The DS arcade engine turns this into SCNS screens. */
        const TL = isNode ? require('./nrtimeline.js') : root.NRTimeline;
        if (TL && TL.step) {
            P.timeline = Array.isArray(P.timeline) ? P.timeline : [];
            const kind = s => s && (s.type || s.kind);
            if (!P.timeline.some(s => kind(s) === 'title')) { P.timeline.unshift(TL.step('title', { title: 'Title screen', text: title })); filled.push('title step'); }
            if (!P.timeline.some(s => kind(s) === 'credits')) { P.timeline.push(TL.step('credits', { title: 'Credits', text: P.credits })); filled.push('credits step'); }
            if (!P.timeline.some(s => ['cutscene', 'dialogue'].includes(kind(s)))) {
                const at = P.timeline.findIndex(s => ['title', 'menu'].includes(kind(s))) + 1;
                P.timeline.splice(at, 0, TL.step('cutscene', { title: 'Story', text: P.story.intro, lines: [{ speaker: '', text: P.story.intro }] }));
                filled.push('story step');
            }
        }
        S.syncChapters(P);
        if (problems.length) return { filled, problems };
        return { filled, problems };
    };

    /* Turn the editable chapters into real story scenes. Only scenes this function owns are replaced, so a
       cutscene or timeline step the author made by hand is never touched. Called after a chapter edit, so the
       ROM / page / timeline and the Story tab cannot drift apart. */
    S.syncChapters = P => {
        if (!P || !P.story || !Array.isArray(P.story.chapters)) return 0;
        const chapters = P.story.chapters.filter(c => c && (c.text || c.title));
        let n = 0;
        if (Array.isArray(P.cutscenes) && P.cutscenes.some(c => c && c.shell)) {
            P.cutscenes = P.cutscenes.filter(c => !(c && c.shell && c.chapter != null));
            /* after the last intro card, so an authored scene keeps its place and the chapters read in order */
            let at = -1;
            P.cutscenes.forEach((c, i) => { if (c && (c.when || 'intro') === 'intro') at = i; });
            at = at < 0 ? 0 : at + 1;
            const made = chapters.map((c, i) => ({ when: 'intro', level: 0, speaker: c.speaker || '', text: c.text || c.title,
                duration: Math.max(180, Math.min(600, Math.round(String(c.text || '').length / 30) * 60)), shell: true, chapter: i }));
            P.cutscenes.splice(at, 0, ...made);
            n += made.length;
        }
        const TL = isNode ? require('./nrtimeline.js') : root.NRTimeline;
        if (TL && TL.step && Array.isArray(P.timeline) && P.timeline.length) {
            P.timeline = P.timeline.filter(s => !(s && s.storyChapter != null));
            let at = P.timeline.findIndex(s => s && (s.type || s.kind) === 'cutscene');
            if (at < 0) at = P.timeline.findIndex(s => s && ['title', 'menu'].includes(s.type || s.kind));
            at = at < 0 ? 0 : at + 1;
            const made = chapters.map((c, i) => TL.step('cutscene', { title: c.title || ('Chapter ' + (i + 1)), speaker: c.speaker || '',
                text: c.text || c.title, lines: [{ speaker: c.speaker || '', text: c.text || c.title }], storyChapter: i, chapter: i }));
            P.timeline.splice(at, 0, ...made);
            n += made.length;
        }
        return n;
    };

    /* what a player would look for before calling it a game */
    S.audit = P => {
        const missing = [];
        if (!P) return { ok: false, missing: ['no project'] };
        if (blank(P.meta && P.meta.title)) missing.push('title');
        if (!P.story || blank(P.story.intro)) missing.push('story intro');
        if (!P.story || blank(P.story.goal)) missing.push('story goal');
        if (!P.story || blank(P.story.ending)) missing.push('story ending');
        if (!P.story || !Array.isArray(P.story.chapters) || P.story.chapters.length < 4) missing.push('four story chapters');
        if (blank(P.credits)) missing.push('credits');
        const it = (P.menu && P.menu.items) || [];
        if (it.length < 3) missing.push('a menu with at least three items');
        else if (!(it[0] && (it[0].action === 'play' || it[0].action === 'mode'))) missing.push('Start as the first menu item');
        const tl = P.timeline || [], kind = s => s && (s.type || s.kind);
        if (!tl.some(s => kind(s) === 'title')) missing.push('title on the timeline');
        if (!tl.some(s => kind(s) === 'credits')) missing.push('credits on the timeline');
        if (!tl.some(s => ['cutscene', 'dialogue'].includes(kind(s)))) missing.push('a story scene on the timeline');
        return { ok: missing.length === 0, missing };
    };

    /* edit one shell field by dotted path, the way the Story panel and the assistant do */
    S.set = (P, path, value) => {
        if (!P || !path) return false;
        const parts = String(path).split('.'), last = parts.pop();
        let o = P; for (const k of parts) { if (!o[k] || typeof o[k] !== 'object') o[k] = {}; o = o[k]; }
        o[last] = value;
        /* a story edit also reaches the cutscenes the shell wrote, so the ROM and the field agree */
        const intro = parts.join('.') === 'story' && last === 'intro', end = parts.join('.') === 'story' && last === 'ending';
        if ((intro || end) && Array.isArray(P.cutscenes)) for (const c of P.cutscenes) {
            if (c && c.shell && c.chapter == null && (c.when || 'intro') === (intro ? 'intro' : 'ending')) c.text = value;
        }
        if (parts.join('.') === 'story' && Array.isArray(P.story && P.story.chapters)) S.syncChapters(P);
        return true;
    };

    S.MENU_ACTIONS = Array.from(new Set(MENU.map(m => m[1]).concat(['mode', 'options', 'scores', 'levels', 'info'])));
    S.defaultMenu = (P, engine) => { const G = GM(); return G ? G.defaultMenu(P, engine) : MENU.map(([label, action]) => ({ label, action })); };
    if (typeof module !== 'undefined') module.exports = S; else root.NRShell = S;
})(typeof window !== 'undefined' ? window : globalThis);
