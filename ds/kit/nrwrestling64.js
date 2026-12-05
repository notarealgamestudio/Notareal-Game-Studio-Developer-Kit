/* NOTAREAL Wrestling 64: the editor-facing half of the AKI-inspired N64 engine.
 * It writes the WR64 data section the engine reads and exposes the same move
 * table to the Move Lab. The engine fixes the frame data; this layer chooses
 * which of the 24 moves fill each of a wrestler's 12 slots. */
(function (root) {
'use strict';
const W = {};
W.FORMAT = 'notareal-wrestling64';
W.VERSION = 1;

/* type: weak strike, strong strike, front grapple, back grapple, run, ground,
 * top rope, finisher, submission. part: head/body/arm/leg. */
W.MOVES = [
    { id: 0,  name: 'Jab',             type: 'weak',    dmg: 4,  startup: 5,  active: 3, recovery: 8,  range: 1.4, part: 'head', spirit: 4,  reversal: 55, knock: 0 },
    { id: 1,  name: 'Knife Chop',      type: 'weak',    dmg: 6,  startup: 7,  active: 3, recovery: 10, range: 1.5, part: 'head', spirit: 5,  reversal: 50, knock: 0 },
    { id: 2,  name: 'Big Boot',        type: 'strong',  dmg: 11, startup: 13, active: 4, recovery: 16, range: 1.8, part: 'head', spirit: 8,  reversal: 35, knock: 1 },
    { id: 3,  name: 'Dropkick',        type: 'strong',  dmg: 12, startup: 14, active: 4, recovery: 18, range: 1.8, part: 'body', spirit: 9,  reversal: 40, knock: 1 },
    { id: 4,  name: 'Clothesline',     type: 'run',     dmg: 13, startup: 12, active: 4, recovery: 16, range: 1.9, part: 'head', spirit: 10, reversal: 30, knock: 1 },
    { id: 5,  name: 'Spear',           type: 'run',     dmg: 16, startup: 16, active: 5, recovery: 22, range: 2.0, part: 'body', spirit: 12, reversal: 25, knock: 1 },
    { id: 6,  name: 'Snap Suplex',     type: 'front',   dmg: 15, startup: 18, active: 5, recovery: 26, range: 1.5, part: 'body', spirit: 11, reversal: 30, knock: 1 },
    { id: 7,  name: 'Body Slam',       type: 'front',   dmg: 13, startup: 16, active: 5, recovery: 24, range: 1.5, part: 'body', spirit: 10, reversal: 35, knock: 1 },
    { id: 8,  name: 'DDT',             type: 'front',   dmg: 17, startup: 15, active: 4, recovery: 24, range: 1.4, part: 'head', spirit: 12, reversal: 28, knock: 1 },
    { id: 9,  name: 'Powerbomb',       type: 'front',   dmg: 21, startup: 24, active: 6, recovery: 34, range: 1.5, part: 'body', spirit: 14, reversal: 18, knock: 1 },
    { id: 10, name: 'Piledriver',      type: 'front',   dmg: 22, startup: 26, active: 6, recovery: 36, range: 1.4, part: 'head', spirit: 14, reversal: 16, knock: 1 },
    { id: 11, name: 'Back Suplex',     type: 'back',    dmg: 18, startup: 20, active: 5, recovery: 28, range: 1.5, part: 'body', spirit: 12, reversal: 22, knock: 1 },
    { id: 12, name: 'Neckbreaker',     type: 'front',   dmg: 16, startup: 16, active: 4, recovery: 26, range: 1.5, part: 'head', spirit: 11, reversal: 30, knock: 1 },
    { id: 13, name: 'Elbow Drop',      type: 'ground',  dmg: 9,  startup: 12, active: 4, recovery: 20, range: 2.2, part: 'body', spirit: 8,  reversal: 45, knock: 0 },
    { id: 14, name: 'Leg Drop',        type: 'ground',  dmg: 10, startup: 13, active: 4, recovery: 20, range: 2.2, part: 'leg',  spirit: 8,  reversal: 45, knock: 0 },
    { id: 15, name: 'Stomp',           type: 'ground',  dmg: 5,  startup: 7,  active: 3, recovery: 10, range: 1.8, part: 'leg',  spirit: 5,  reversal: 60, knock: 0 },
    { id: 16, name: 'Top Rope Splash', type: 'top',     dmg: 20, startup: 26, active: 7, recovery: 30, range: 3.0, part: 'body', spirit: 15, reversal: 15, knock: 1 },
    { id: 17, name: 'Moonsault',       type: 'top',     dmg: 23, startup: 28, active: 7, recovery: 32, range: 3.0, part: 'body', spirit: 16, reversal: 12, knock: 1 },
    { id: 18, name: 'Stunner',         type: 'finish',  dmg: 30, startup: 16, active: 5, recovery: 30, range: 1.6, part: 'head', spirit: 0,  reversal: 8,  knock: 1 },
    { id: 19, name: 'Jabroni Driver',  type: 'finish',  dmg: 34, startup: 22, active: 6, recovery: 34, range: 1.5, part: 'head', spirit: 0,  reversal: 6,  knock: 1 },
    { id: 20, name: 'The Sixth Seal',  type: 'finish',  dmg: 36, startup: 26, active: 7, recovery: 38, range: 1.8, part: 'body', spirit: 0,  reversal: 5,  knock: 1 },
    { id: 21, name: 'Sleeper Hold',    type: 'submit',  dmg: 8,  startup: 18, active: 12, recovery: 30, range: 1.5, part: 'head', spirit: 8,  reversal: 25, knock: 0 },
    { id: 22, name: 'Irish Whip',      type: 'front',   dmg: 0,  startup: 8,  active: 3, recovery: 12, range: 1.6, part: 'body', spirit: 3,  reversal: 55, knock: 0 },
    { id: 23, name: 'Shining Wizard',  type: 'run',     dmg: 17, startup: 14, active: 4, recovery: 20, range: 2.0, part: 'head', spirit: 12, reversal: 25, knock: 1 },

    /* ------------------------------------------------------------------ the extended move library
     * These are the moves the studio match and the Windows / PlayStation ports play. The N64 cartridge holds a
     * fixed 24-move table in C, so the ROM exporter maps any of these back onto the closest ROM move of the same
     * kind (see W.romSlot); the studio engine uses them as they are. Every one carries the same frame data the
     * fixed table does: startup / active / recovery, damage, the body part it marks, the spirit it builds and how
     * hard it is to reverse. `limb` is the body part a hold or a limb-killer actually works over. */

    /* corner work: the opponent is against the turnbuckles */
    { id: 24, name: 'Turnbuckle Smash', type: 'corner', dmg: 12, startup: 10, active: 4, recovery: 14, range: 1.6, part: 'head', spirit: 8,  reversal: 45, knock: 0, limb: 'head' },
    { id: 25, name: 'Corner Clothesline', type: 'corner', dmg: 15, startup: 12, active: 4, recovery: 16, range: 1.7, part: 'head', spirit: 10, reversal: 38, knock: 1 },
    { id: 26, name: 'Corner Kick',      type: 'corner', dmg: 13, startup: 11, active: 4, recovery: 15, range: 1.7, part: 'body', spirit: 9,  reversal: 42, knock: 0 },
    { id: 27, name: 'Superplex',        type: 'corner', dmg: 26, startup: 26, active: 6, recovery: 34, range: 1.7, part: 'body', spirit: 15, reversal: 20, knock: 1 },
    { id: 28, name: 'Avalanche',        type: 'corner', dmg: 22, startup: 22, active: 6, recovery: 30, range: 1.7, part: 'body', spirit: 14, reversal: 22, knock: 1 },
    { id: 29, name: 'Corner Stomp',     type: 'corner', dmg: 10, startup: 9,  active: 3, recovery: 12, range: 1.6, part: 'leg',  spirit: 6,  reversal: 50, knock: 0 },

    /* Irish whip: send the opponent into the ropes or the turnbuckles */
    { id: 30, name: 'Whip to Ropes',    type: 'whip',   dmg: 0,  startup: 8,  active: 4, recovery: 12, range: 1.7, part: 'body', spirit: 5,  reversal: 60, knock: 0 },
    { id: 31, name: 'Whip to Corner',   type: 'whip',   dmg: 0,  startup: 8,  active: 4, recovery: 12, range: 1.7, part: 'body', spirit: 5,  reversal: 60, knock: 0 },

    /* springboard and aerial attacks on a standing opponent */
    { id: 32, name: 'Springboard Crossbody', type: 'aerial', dmg: 19, startup: 20, active: 5, recovery: 24, range: 2.6, part: 'body', spirit: 14, reversal: 18, knock: 1 },
    { id: 33, name: 'Missile Dropkick', type: 'aerial', dmg: 17, startup: 18, active: 5, recovery: 22, range: 2.4, part: 'head', spirit: 13, reversal: 20, knock: 1 },
    { id: 34, name: 'Springboard Lariat', type: 'aerial', dmg: 20, startup: 22, active: 5, recovery: 26, range: 2.4, part: 'head', spirit: 15, reversal: 16, knock: 1 },
    { id: 35, name: 'Top Rope Crossbody', type: 'aerial', dmg: 21, startup: 24, active: 6, recovery: 28, range: 2.8, part: 'body', spirit: 16, reversal: 14, knock: 1 },

    /* rebound attacks: the opponent is coming back off the ropes */
    { id: 36, name: 'Rebound Lariat',   type: 'rebound', dmg: 18, startup: 12, active: 4, recovery: 18, range: 2.0, part: 'head', spirit: 12, reversal: 20, knock: 1 },
    { id: 37, name: 'Rebound Spinebuster', type: 'rebound', dmg: 20, startup: 14, active: 5, recovery: 22, range: 1.9, part: 'body', spirit: 13, reversal: 18, knock: 1 },
    { id: 38, name: 'Rebound Powerslam', type: 'rebound', dmg: 21, startup: 15, active: 5, recovery: 24, range: 1.9, part: 'body', spirit: 14, reversal: 16, knock: 1 },

    /* front grapples the fixed table has no room for */
    { id: 39, name: 'Arm Drag',         type: 'front',  dmg: 7,  startup: 10, active: 4, recovery: 16, range: 1.6, part: 'arm',  spirit: 7,  reversal: 45, knock: 0, limb: 'arm' },
    { id: 40, name: 'Drop Toe Hold',    type: 'front',  dmg: 8,  startup: 12, active: 4, recovery: 18, range: 1.6, part: 'leg',  spirit: 8,  reversal: 40, knock: 1, limb: 'leg' },
    { id: 41, name: 'Snapmare',         type: 'front',  dmg: 8,  startup: 10, active: 4, recovery: 16, range: 1.5, part: 'body', spirit: 8,  reversal: 45, knock: 1 },
    { id: 42, name: 'Hip Toss',         type: 'front',  dmg: 12, startup: 14, active: 4, recovery: 20, range: 1.5, part: 'body', spirit: 9,  reversal: 38, knock: 1 },
    { id: 43, name: 'Russian Leg Sweep', type: 'front', dmg: 13, startup: 14, active: 4, recovery: 20, range: 1.5, part: 'head', spirit: 10, reversal: 38, knock: 1 },
    { id: 44, name: 'Fisherman Suplex', type: 'front',  dmg: 20, startup: 22, active: 5, recovery: 30, range: 1.5, part: 'body', spirit: 13, reversal: 25, knock: 1 },
    { id: 45, name: 'Tiger Suplex',     type: 'front',  dmg: 22, startup: 24, active: 5, recovery: 32, range: 1.5, part: 'body', spirit: 14, reversal: 22, knock: 1 },
    { id: 46, name: 'Brainbuster',      type: 'front',  dmg: 24, startup: 26, active: 5, recovery: 32, range: 1.4, part: 'head', spirit: 15, reversal: 18, knock: 1 },
    { id: 47, name: 'Hurricane DDT',    type: 'front',  dmg: 19, startup: 16, active: 5, recovery: 24, range: 1.4, part: 'head', spirit: 12, reversal: 26, knock: 1 },
    { id: 48, name: 'Sit-Out Powerbomb', type: 'front', dmg: 23, startup: 26, active: 6, recovery: 34, range: 1.5, part: 'body', spirit: 14, reversal: 20, knock: 1 },

    /* back grapples */
    { id: 49, name: 'Reverse DDT',      type: 'back',   dmg: 18, startup: 16, active: 5, recovery: 24, range: 1.5, part: 'head', spirit: 12, reversal: 30, knock: 1 },
    { id: 50, name: 'Full Nelson Slam', type: 'back',   dmg: 20, startup: 20, active: 5, recovery: 28, range: 1.5, part: 'body', spirit: 13, reversal: 26, knock: 1 },
    { id: 51, name: 'Atomic Drop',      type: 'back',   dmg: 14, startup: 14, active: 4, recovery: 20, range: 1.5, part: 'leg',  spirit: 10, reversal: 38, knock: 1, limb: 'leg' },
    { id: 52, name: 'Inverted Suplex',  type: 'back',   dmg: 21, startup: 22, active: 5, recovery: 30, range: 1.5, part: 'body', spirit: 14, reversal: 24, knock: 1 },

    /* running attacks */
    { id: 53, name: 'Hurricanrana',     type: 'run',    dmg: 18, startup: 16, active: 5, recovery: 22, range: 2.0, part: 'head', spirit: 13, reversal: 20, knock: 1 },
    { id: 54, name: 'Baseball Slide',   type: 'run',    dmg: 11, startup: 10, active: 4, recovery: 16, range: 2.0, part: 'body', spirit: 8,  reversal: 40, knock: 0 },
    { id: 55, name: 'Running Knee',     type: 'run',    dmg: 15, startup: 12, active: 4, recovery: 18, range: 1.9, part: 'head', spirit: 11, reversal: 32, knock: 1 },
    { id: 56, name: 'Running Senton',   type: 'run',    dmg: 17, startup: 14, active: 5, recovery: 22, range: 2.0, part: 'body', spirit: 12, reversal: 26, knock: 1 },

    /* submissions: each one works a named limb, which is what the limb-damage rule is for */
    { id: 57, name: 'Armbar',           type: 'submit', dmg: 6,  startup: 14, active: 10, recovery: 26, range: 1.5, part: 'arm',  spirit: 7,  reversal: 30, knock: 0, limb: 'arm' },
    { id: 58, name: 'Leg Lock',         type: 'submit', dmg: 6,  startup: 14, active: 10, recovery: 26, range: 1.5, part: 'leg',  spirit: 7,  reversal: 30, knock: 0, limb: 'leg' },
    { id: 59, name: 'Figure Four',      type: 'submit', dmg: 9,  startup: 18, active: 12, recovery: 30, range: 1.5, part: 'leg',  spirit: 9,  reversal: 20, knock: 0, limb: 'leg' },
    { id: 60, name: 'Boston Crab',      type: 'submit', dmg: 10, startup: 18, active: 12, recovery: 32, range: 1.5, part: 'body', spirit: 10, reversal: 18, knock: 0, limb: 'body' },
    { id: 61, name: 'Bow and Arrow',    type: 'submit', dmg: 8,  startup: 16, active: 10, recovery: 28, range: 1.5, part: 'body', spirit: 8,  reversal: 24, knock: 0, limb: 'body' },
    { id: 62, name: 'Crossface',        type: 'submit', dmg: 9,  startup: 16, active: 12, recovery: 30, range: 1.4, part: 'head', spirit: 9,  reversal: 22, knock: 0, limb: 'head' },
    { id: 63, name: 'Choke Hold',       type: 'submit', dmg: 11, startup: 18, active: 12, recovery: 30, range: 1.4, part: 'head', spirit: 10, reversal: 18, knock: 0, limb: 'head' },

    /* ground attacks */
    { id: 64, name: 'Double Stomp',     type: 'ground', dmg: 8,  startup: 10, active: 3, recovery: 14, range: 1.9, part: 'leg',  spirit: 6,  reversal: 50, knock: 0 },
    { id: 65, name: 'Knee Drop',        type: 'ground', dmg: 8,  startup: 11, active: 4, recovery: 16, range: 2.0, part: 'head', spirit: 7,  reversal: 50, knock: 0 },
    { id: 66, name: 'Elbow to the Arm', type: 'ground', dmg: 7,  startup: 12, active: 4, recovery: 18, range: 2.0, part: 'arm',  spirit: 6,  reversal: 50, knock: 0, limb: 'arm' },
    { id: 67, name: 'Fist Drop',        type: 'ground', dmg: 6,  startup: 9,  active: 3, recovery: 12, range: 1.9, part: 'head', spirit: 5,  reversal: 55, knock: 0 },

    /* top rope */
    { id: 68, name: 'Corkscrew Moonsault', type: 'top', dmg: 25, startup: 30, active: 7, recovery: 34, range: 3.0, part: 'body', spirit: 17, reversal: 12, knock: 1 },
    { id: 69, name: 'Shooting Star Press', type: 'top', dmg: 26, startup: 30, active: 7, recovery: 34, range: 3.0, part: 'body', spirit: 17, reversal: 10, knock: 1 },
    { id: 70, name: '450 Splash',       type: 'top',    dmg: 24, startup: 28, active: 6, recovery: 32, range: 3.0, part: 'body', spirit: 16, reversal: 14, knock: 1 },
    { id: 71, name: 'Diving Headbutt',  type: 'top',    dmg: 22, startup: 26, active: 6, recovery: 30, range: 2.8, part: 'head', spirit: 15, reversal: 16, knock: 1 },

    /* signatures: they land once the spirit bar is over half, before the finisher is ready */
    { id: 72, name: 'Diamond Cutter',   type: 'signature', dmg: 26, startup: 14, active: 4, recovery: 22, range: 1.5, part: 'head', spirit: 0, reversal: 20, knock: 1 },
    { id: 73, name: 'Ace Crusher',      type: 'signature', dmg: 24, startup: 14, active: 4, recovery: 22, range: 1.5, part: 'head', spirit: 0, reversal: 22, knock: 1 },
    { id: 74, name: 'Michinoku Driver', type: 'signature', dmg: 25, startup: 20, active: 5, recovery: 28, range: 1.5, part: 'body', spirit: 0, reversal: 20, knock: 1 },
    { id: 75, name: 'Go To Sleep',      type: 'signature', dmg: 28, startup: 18, active: 5, recovery: 26, range: 1.5, part: 'head', spirit: 0, reversal: 16, knock: 1 },
    { id: 76, name: 'Black Hole Slam',  type: 'signature', dmg: 27, startup: 20, active: 5, recovery: 28, range: 1.5, part: 'body', spirit: 0, reversal: 18, knock: 1 },

    /* more finishers, so a roster does not share three of them */
    { id: 77, name: 'Tombstone Piledriver', type: 'finish', dmg: 38, startup: 28, active: 6, recovery: 38, range: 1.4, part: 'head', spirit: 0, reversal: 4, knock: 1 },
    { id: 78, name: 'Canadian Destroyer', type: 'finish', dmg: 36, startup: 22, active: 6, recovery: 34, range: 1.4, part: 'head', spirit: 0, reversal: 8,  knock: 1 },
    { id: 79, name: 'Sweet Chin Music', type: 'finish',   dmg: 34, startup: 14, active: 5, recovery: 24, range: 1.7, part: 'head', spirit: 0, reversal: 10, knock: 1 },
    { id: 80, name: 'Pedigree',         type: 'finish',   dmg: 35, startup: 20, active: 5, recovery: 30, range: 1.4, part: 'head', spirit: 0, reversal: 6,  knock: 1 },
    { id: 81, name: 'Rock Bottom',      type: 'finish',   dmg: 33, startup: 18, active: 5, recovery: 28, range: 1.6, part: 'body', spirit: 0, reversal: 8,  knock: 1 },
    { id: 82, name: 'Chokeslam',        type: 'finish',   dmg: 32, startup: 22, active: 5, recovery: 30, range: 1.7, part: 'body', spirit: 0, reversal: 10, knock: 1 },
    { id: 83, name: 'Spear (Finisher)', type: 'finish',   dmg: 31, startup: 16, active: 5, recovery: 26, range: 1.9, part: 'body', spirit: 0, reversal: 12, knock: 1 },
    { id: 84, name: 'Sharpshooter',     type: 'finish',   dmg: 30, startup: 20, active: 6, recovery: 30, range: 1.5, part: 'leg',  spirit: 0, reversal: 8,  knock: 0, limb: 'leg', submit: true }
];
/* the cartridge's fixed table is the first 24 entries; the exporter maps everything else onto one of them */
W.ROM_MOVES = 24;
W.SLOTS = [
    ['weak', 'Weak strike'], ['strong', 'Strong strike'], ['up', 'Front grapple - up'],
    ['down', 'Front grapple - down'], ['left', 'Front grapple - left'], ['right', 'Front grapple - right'],
    ['back', 'Back grapple'], ['ground', 'Ground attack'], ['top', 'Top-rope attack'],
    ['finisher', 'Finisher'], ['run', 'Running attack'], ['spare', 'Spare / taunt']
];
W.TYPES = {
    weak: 'Weak strike', strong: 'Strong strike', front: 'Front grapple', back: 'Back grapple',
    run: 'Running', ground: 'Ground', top: 'Top rope', finish: 'Finisher', submit: 'Submission',
    corner: 'Corner', whip: 'Irish whip', aerial: 'Springboard / aerial', rebound: 'Rebound', signature: 'Signature'
};
W.MATCHES = [
    { id: 0, name: 'Singles', hint: 'Pinfall or submission. Rope breaks.' },
    { id: 1, name: 'No Disqualification', hint: 'No rope breaks. Anything goes.' },
    { id: 2, name: '2 out of 3 Falls', hint: 'First to two falls.' },
    { id: 3, name: 'Triple Threat', hint: 'Three wrestlers, one winner.' },
    { id: 4, name: 'Fatal 4-Way', hint: 'Four wrestlers, one winner.' },
    { id: 5, name: 'Last Man Standing', hint: 'A ten count decides it.' },
    { id: 6, name: 'Iron Man', hint: 'Most falls when time expires.' },
    { id: 7, name: 'Cage Escape', hint: 'Climb out at a corner to win. A hit knocks a climber off.' },
    { id: 8, name: 'TLC', hint: 'Tables, ladders, chairs. Climb the ladder and take the belt; no pins.' },
    { id: 9, name: 'Exploding Barbed Wire', hint: 'Barbed ropes, no rope breaks, and ring edges that blow up.' }
];
W.DEFAULT_MOVES = [0, 2, 6, 7, 8, 9, 11, 13, 16, 18, 4, 22];
/* How the studio match (kit/nraki.js) and the Windows / PlayStation ports feel. None of this goes into the N64
 * cartridge: its rules are fixed in C, which this machine cannot rebuild. Every switch here is something the
 * studio engine and the PC export read, and the Fight tab writes them into the project. */
W.FEEL_DEFAULT = () => ({ stamina: true, weapons: true, wakeTaunt: true, blood: true, camStyle: 1, ramp: true, barricades: true, rig: true, matLogo: true, signs: true, reversal: 1 });

/* ------------------------------------------------------------------ Create-a-Match
 * The cartridge's rules live in C and cannot change; the studio match builds a stipulation out of the same pieces
 * instead, so a player can make matches the retail games never shipped — submissions only, knockout only, hardcore
 * with disqualifications, an untimed iron man. Each entry is saved in the project as `wrestle.custom`. */
W.CUSTOM_DEFAULT = () => ({
    name: 'My Match', base: 0, minutes: 5, quit: false,
    win: { pin: true, sub: true, ko: false, escape: false },
    rules: { dq: false, ropeBreak: true, countOut: true, weapons: true, blood: true, stamina: true, reversals: true }
});
W.CUSTOM_BASES = [[0, 'Singles'], [2, '2 out of 3 Falls'], [3, 'Triple Threat'], [4, 'Fatal 4-Way'], [5, 'Last Man Standing'], [6, 'Iron Man'], [7, 'Cage Escape'], [8, 'TLC']];
W.CUSTOM_PRESETS = [
    { name: 'I Quit', base: 0, minutes: 0, quit: true, win: { pin: false, sub: true, ko: false, escape: false }, rules: { dq: true, ropeBreak: false, weapons: true, blood: true, stamina: true, reversals: true } },
    { name: 'Submission Only', base: 0, minutes: 10, quit: false, win: { pin: false, sub: true, ko: false, escape: false }, rules: { dq: true, ropeBreak: true, weapons: false, blood: false, stamina: true, reversals: true } },
    { name: 'Knockout Only', base: 0, minutes: 15, quit: false, win: { pin: false, sub: false, ko: true, escape: false }, rules: { dq: true, ropeBreak: true, weapons: false, blood: true, stamina: true, reversals: true } },
    { name: 'Hardcore Rules', base: 0, minutes: 0, quit: false, win: { pin: true, sub: true, ko: true, escape: false }, rules: { dq: false, ropeBreak: false, countOut: false, weapons: true, blood: true, stamina: true, reversals: true } },
    { name: 'Iron Man 15', base: 6, minutes: 15, quit: false, win: { pin: true, sub: true, ko: false, escape: false }, rules: { dq: true, ropeBreak: true, weapons: true, blood: true, stamina: true, reversals: true } }
];
W.DEFAULT = () => ({
    title: 'Squared Circle Icons', matchType: 0, arena: 0, difficulty: 1, minutes: 5,
    rules: { ropeBreak: true, countOut: true, reversals: true, limbDamage: true },
    colors: { ring: [24, 8, 10], mat: [8, 18, 30], rope: [30, 24, 8], apron: [12, 12, 16] },
    crowd: 1, lights: 1, logo: 1, feel: W.FEEL_DEFAULT()
});

/* ------------------------------------------------------------------ the N64 hardware rules this engine imitates
 * Everything in W.AKI is a published fact about the AKI wrestling cartridges (product codes, cart sizes, the damage
 * formula, the pin rule, the music format and the Z64 header layout), so the editor, the preview and the assistant
 * share one description of what the game is supposed to feel like. Sources are in docs/WRESTLING_AKI.md. */
W.AKI = {
    games: [
        { code: 'NWNE', name: 'WCW vs. nWo: World Tour', cart: '12 MB', rate: 22050, player: 'libultra' },
        { code: 'NVPJ', name: 'Virtual Pro-Wrestling 64', cart: '16 MB', rate: 22050, player: 'libultra' },
        { code: 'NW2E', name: 'WCW/nWo Revenge', cart: '16 MB', rate: 28800, player: 'libmus' },
        { code: 'NWXE', name: 'WWF WrestleMania 2000', cart: '32 MB', rate: 28800, player: 'libmus' },
        { code: 'NA2J', name: 'Virtual Pro-Wrestling 2', cart: '32 MB', rate: 28800, player: 'libmus' },
        { code: 'NW4E', name: 'WWF No Mercy', cart: '32 MB', rate: 28800, player: 'libmus' }
    ],
    hp: 255, hpFloor: 64, condition: 50, special: 1.2,
    level: [0.5, 0.625, 0.75, 0.875, 1, 1.16, 1.33],
    pinLead: 70, pinCount: 3, pinMashPerPress: 1,
    slots: 4, costumes: 4,
    audio: { rate: 28805.8, themeRate: 7200, themeBytesPerSec: 4050, tickHz: 60, voices: 4, rightDelayTicks: 4, channels: [4, 18], maxTheme: 93.2 },
    cart: { magic: [0x80, 0x37, 0x12, 0x40], productAt: 0x3B, revisionAt: 0x3F, checksum1At: 0x10, checksum2At: 0x14 }
};

/* AKI damage: three sums and a clamp. base is the move's damage, cond the attacking body part's condition (0..50, a
 * fresh limb is 50), atk/def the parameter slots the move names (1..5), spirit the two meters (0..100). Returns the
 * health taken and the permanent maximum-health loss (a quarter of the hit, clamped by the engine). */
W.akiDamage = o => {
    o = o || {};
    const base = Math.max(0, Math.round(+o.base || 0)), special = o.special ? 1 : 0;
    const cond = special ? 50 : Math.max(0, Math.min(50, o.cond == null ? 50 : +o.cond));
    const atk = Math.max(1, Math.min(5, o.atk == null ? 3 : +o.atk)), def = Math.max(1, Math.min(5, o.def == null ? 3 : +o.def));
    const sA = Math.max(0, Math.min(100, +o.spiritA || 0)), sD = Math.max(0, Math.min(100, +o.spiritD || 0));
    const p1 = Math.trunc((cond + 50) * base / 100);
    const p2 = Math.trunc((atk - def) * base / 10);
    const p3 = base ? Math.trunc((sA - sD) / 20) : 0;
    let sum = Math.max(0, p1) + Math.max(0, p2) + Math.max(0, p3);
    if (special) sum = Math.trunc(sum * W.AKI.special);
    if (o.level != null) sum = Math.trunc(sum * Math.max(0, +o.level));
    return { sum: sum, parts: [p1, p2, p3], maxLoss: Math.floor(sum / 4), special: !!special };
};

/* A move's AKI row: base damage, the body part it marks, the two parameter slots it names, the spirit it builds and
 * the flag bits that make it behave like its kind (a hold needs rope_break, a splash needs splash, a slam giant). */
W.FLAGS = {
    reverse: 0, no_stance: 1, splash: 4, roll: 6, submission: 7, rope_break: 8, pin: 9,
    to_ropes: 11, to_corner: 12, giant: 13, run: 16, far_corner: 17, leap: 20, no_crawl: 21, no_track: 22, no_health: 27
};
const AKI_ROWS = {
    0: { base: 6, body: 1, atk: 1, def: 2, spirit: 6, flags: ['reverse'] },
    1: { base: 8, body: 1, atk: 1, def: 2, spirit: 7, flags: ['reverse'] },
    2: { base: 14, body: 1, atk: 2, def: 2, spirit: 9, flags: ['reverse', 'giant'] },
    3: { base: 15, body: 2, atk: 2, def: 2, spirit: 10, flags: ['reverse', 'giant'] },
    4: { base: 18, body: 1, atk: 3, def: 2, spirit: 12, flags: ['reverse', 'run', 'giant'] },
    5: { base: 24, body: 2, atk: 3, def: 2, spirit: 14, flags: ['reverse', 'run', 'giant'] },
    6: { base: 20, body: 2, atk: 3, def: 2, spirit: 12, flags: ['reverse', 'giant'] },
    7: { base: 18, body: 2, atk: 3, def: 3, spirit: 11, flags: ['reverse', 'giant'] },
    8: { base: 26, body: 1, atk: 3, def: 3, spirit: 14, flags: ['reverse', 'giant'] },
    9: { base: 32, body: 2, atk: 4, def: 3, spirit: 16, flags: ['reverse', 'giant'] },
    10: { base: 34, body: 1, atk: 4, def: 3, spirit: 16, flags: ['reverse'] },
    11: { base: 28, body: 2, atk: 4, def: 3, spirit: 14, flags: ['reverse', 'giant'] },
    12: { base: 22, body: 1, atk: 3, def: 2, spirit: 12, flags: ['reverse'] },
    13: { base: 10, body: 2, atk: 2, def: 2, spirit: 8, flags: ['splash'] },
    14: { base: 11, body: 3, atk: 2, def: 2, spirit: 8, flags: ['splash'] },
    15: { base: 5, body: 3, atk: 1, def: 2, spirit: 5, flags: [] },
    16: { base: 30, body: 2, atk: 3, def: 2, spirit: 16, flags: ['splash', 'giant'] },
    17: { base: 35, body: 2, atk: 4, def: 2, spirit: 18, flags: ['splash'] },
    18: { base: 44, body: 1, atk: 4, def: 3, spirit: 0, flags: ['reverse', 'roll'] },
    19: { base: 50, body: 1, atk: 4, def: 3, spirit: 0, flags: ['roll'] },
    20: { base: 53, body: 2, atk: 5, def: 3, spirit: 0, flags: ['roll', 'giant'] },
    21: { base: 12, body: 1, atk: 3, def: 3, spirit: 9, flags: ['reverse', 'submission', 'rope_break', 'no_crawl', 'no_track'] },
    22: { base: 0, body: 2, atk: 1, def: 1, spirit: 4, flags: ['reverse', 'no_health', 'to_ropes'] },
    23: { base: 25, body: 1, atk: 3, def: 2, spirit: 14, flags: ['reverse', 'run', 'giant'] }
};
W.MOVES.forEach(m => { m.aki = AKI_ROWS[m.id]; });
W.moveFlags = m => (m && m.aki) ? m.aki.flags.map(f => ({ flag: f, bit: W.FLAGS[f] })) : [];

/* The 16-bit colours the engine actually has, so the editor can show the real thing instead of a guessed name. */
const rgb5hex = v => '#' + [(v & 31), (v >> 5 & 31), (v >> 10 & 31)].map(x => Math.round(x * 255 / 31).toString(16).padStart(2, '0')).join('');
W.rgb5hex = rgb5hex;
/* the engine's own skin_color() / hair_color() tables (engine/wrestling64/source/main.c). These used to hold
 * unrelated colours, so every wrestler in the studio read grey or red while the ROM drew skin tones. */
W.SKIN_555 = [0xD2FD, 0xCEFC, 0xC29A, 0xB637, 0xA5D3, 0x9D50, 0x950C, 0x90C9];
W.HAIR_555 = [0x8843, 0x8CA7, 0x950C, 0x9D91, 0xB6DA, 0x94D2, 0xCA31, 0xF7BD];
W.SKIN = W.SKIN_555.map(rgb5hex);
W.HAIR = W.HAIR_555.map(rgb5hex);
/* trunks and boots are index -> colour formulas in the engine (main.c), so the palette is fixed and narrow: these are
 * every colour the hardware can actually show for each index, which is why an index, not a free colour picker, is right. */
W.TRUNKS = Array.from({ length: 32 }, (_, i) => rgb5hex((18 + (i * 7) % 12) | ((4 + (i * 3) % 12) << 5) | ((8 + (i * 5) % 16) << 10)));
W.BOOTS = Array.from({ length: 32 }, (_, i) => rgb5hex((5 + (i * 3) % 10) | ((5 + (i * 2) % 10) << 5) | ((5 + (i * 4) % 10) << 10)));
/* the index whose rendered colour is nearest a wanted colour, so a designer picks a colour and the ROM gets the
   closest thing the engine can draw instead of a wrong name */
const near = (pal, hex) => {
    const want = [1, 3, 5].map(i => parseInt(String(hex || '#000000').slice(i, i + 2), 16) || 0);
    let best = 0, bd = 1e9;
    pal.forEach((p, i) => { const c = [1, 3, 5].map(j => parseInt(p.slice(j, j + 2), 16)); const d = (c[0] - want[0]) ** 2 * .3 + (c[1] - want[1]) ** 2 * .59 + (c[2] - want[2]) ** 2 * .11; if (d < bd) { bd = d; best = i; } });
    return best;
};
W.nearestTrunks = hex => near(W.TRUNKS, hex);
W.nearestBoots = hex => near(W.BOOTS, hex);

/* ------------------------------------------------------------------ the wardrobe, by name
 * One art table per thing in the cartridge: 16 shirt designs (0 = bare chest; a woman always wears the crop top),
 * 12 trunk styles, 12 painted faces plus Auto, four body builds and three weight classes. The editor picks by these
 * names and writes the byte the engine reads, so the card, the preview and the ROM run out the same drawer. */
W.SHIRTS = ['Bare chest', 'Plain tee', 'Logo tee', 'Chest stripe', '69 tee', 'Tank top', 'Gold stars', 'Flame hem',
    'Star print', 'Crop top', 'Bikini top', 'X straps', 'Polka dots', 'Skull tee', 'Tricolour', 'Half-and-half'];
W.TRUNK_STYLES = ['Plain', 'Side stripes', 'Zigzag', 'Star', 'Checkerboard', 'Bottom trim', 'Badge', 'Half black',
    'Diagonal stripes', 'Gold trim', '69', 'Dots'];
W.FACES = ['Auto', 'Clean', 'Stubble', 'Beard', 'Goatee', 'Scar', 'Mask', 'War paint', 'Skull', 'Woman', 'Glam',
    'Eye patch', 'Shades'];
W.BUILDS = ['Normal', 'Lean', 'Muscle', 'Massive'];
W.WEIGHTS = ['Light', 'Medium', 'Heavy'];
W.HAIR_STYLES = ['Short', 'Long', 'Bun', 'Curly', 'Bald', 'Mohawk', 'Ponytail', 'Crew cut'];
W.EYE_COLOURS = ['Brown', 'Blue', 'Green', 'Dark'];
const wrap = (v, n, d) => { v = Math.round(+v); return Number.isFinite(v) ? ((v % n) + n) % n : d; };

/* The look the cartridge reads, resolved from the project's wrestler. `trunks` is the trunk colour and `pants` the
 * trunk style in the ROM, which is the opposite of what the first studio editor assumed, so every reader goes through
 * here and falls back on the older fields rather than packing a colour as a style. */
W.lookOf = (w, i) => {
    w = w || {}; const d = i | 0;
    return {
        sex: int(w.sex, 0, 1, 0), skin: wrap(w.skin, 8, d % 8), hair: wrap(w.hair, 8, d % 8), hairColor: wrap(w.hairc, 8, d % 8),
        eyes: int(w.eyes, 0, 3, 1), face: int(w.beard, 0, 12, 0), shirt: int(w.top, 0, 15, 0),
        trunkStyle: int(w.pants, 0, 11, 0),
        trunkColor: w.trunks != null ? wrap(w.trunks, 32, (d + 1) % 32) : wrap(w.n64trunks, 32, (d + 1) % 32),
        bootColor: w.n64boots != null ? wrap(w.n64boots, 32, 3) : wrap(w.boots, 32, 3),
        accent: wrap(w.accent, 32, 5), build: int(w.n64build, 0, 3, 0), weight: int(w.weight, 0, 2, 1)
    };
};
/* the field and range behind each named control */
W.LOOK_FIELD = {
    sex: 'sex', skin: 'skin', hair: 'hair', hairColor: 'hairc', eyes: 'eyes', face: 'beard', shirt: 'top',
    trunkStyle: 'pants', trunkColor: 'trunks', bootColor: 'n64boots', accent: 'accent', build: 'n64build', weight: 'weight'
};
W.LOOK_RANGE = {
    sex: [0, 1], skin: [0, 7], hair: [0, 7], hairColor: [0, 7], eyes: [0, 3], face: [0, 12], shirt: [0, 15],
    trunkStyle: [0, 11], trunkColor: [0, 31], bootColor: [0, 31], accent: [0, 31], build: [0, 3], weight: [0, 2]
};
W.setLook = (w, k, v) => {
    const f = W.LOOK_FIELD[k], r = W.LOOK_RANGE[k];
    if (!f) throw new Error('no look field ' + k);
    const n = Math.max(r[0], Math.min(r[1], Math.round(+v || 0)));
    w[f] = n;
    if (k === 'bootColor') w.boots = n;   /* the studio engine's boot field follows the ROM one */
    return n;
};
/* a plain sentence for the card, the way a track piece reads its flags */
W.lookText = (w, i) => {
    const L = W.lookOf(w, i);
    return W.WEIGHTS[L.weight] + ' ' + (L.sex ? 'woman' : 'man') + ' · ' + W.BUILDS[L.build].toLowerCase() + ' build · '
        + W.SHIRTS[L.shirt] + ' · ' + W.TRUNK_STYLES[L.trunkStyle] + ' trunks · face ' + W.FACES[L.face].toLowerCase();
};
/* the match as the cartridge will play it: type, clock and the four rule bits it reads from the header */
W.matchText = cfg => {
    cfg = cfg || {};
    const m = W.MATCHES[cfg.matchType | 0] || W.MATCHES[0], r = cfg.rules || {};
    const on = [r.ropeBreak && 'rope breaks', r.countOut && 'count out', r.reversals && 'reversals', r.limbDamage && 'limb damage'].filter(Boolean);
    return m.name + ' · ' + (cfg.minutes ? cfg.minutes + ' min' : 'no time limit') + ' · ' + (on.length ? on.join(', ') : 'no extra rules');
};

/* 5-bit colours: the WR64 header stores the palette the way the N64 hardware wants it (0..31 a channel). Anything
 * given in 0..255 is quantised on the way in, so what the editor shows is what the ROM draws. */
W.col5 = v => { v = Math.round(+v || 0); return v > 31 ? Math.round(v * 31 / 255) : Math.max(0, v); };
W.col8 = v => Math.round(Math.max(0, Math.min(31, +v || 0)) * 255 / 31);
W.col8x3 = c => (Array.isArray(c) ? c : [0, 0, 0]).map(W.col8);
W.fromHex = h => [1, 3, 5].map(i => W.col5(parseInt(String(h || '#000000').slice(i, i + 2), 16)));
W.hex = c => '#' + W.col8x3(c).map(v => Math.max(0, Math.min(255, v)).toString(16).padStart(2, '0')).join('');
W.normColors = c => ({ ring: W.fromHex(W.hex(c.ring)), mat: W.fromHex(W.hex(c.mat)), rope: W.fromHex(W.hex(c.rope)), apron: W.fromHex(W.hex(c.apron)) });

/* Three venue looks that read like AKI's arenas on a 320x240 N64 screen: one dark big-show set, one daylight
 * backyard and one cage/underground. Colours are already 5-bit; the switches are real engine flags. */
W.ARENAS = [
    { id: 0, name: 'Arena (dark big show)', hint: 'Black mat, deep blue apron, gold ropes, spotlights and the tron logo.',
      colors: { ring: [6, 7, 14], mat: [3, 4, 9], rope: [28, 22, 5], apron: [4, 5, 15] }, crowd: 1, lights: 1, logo: 1 },
    { id: 1, name: 'Backyard (daylight)', hint: 'Tarpaulin blue apron, dirt-brown mat, white ropes, no spotlights.',
      colors: { ring: [9, 9, 10], mat: [14, 10, 6], rope: [28, 28, 28], apron: [6, 10, 16] }, crowd: 1, lights: 0, logo: 0 },
    { id: 2, name: 'Cage / underground', hint: 'Near-black frame, grey mat, blood-red ropes, hard key light.',
      colors: { ring: [4, 4, 5], mat: [11, 11, 12], rope: [24, 3, 4], apron: [5, 5, 6] }, crowd: 1, lights: 0, logo: 1 }
];
W.arenaPreset = id => W.ARENAS[+id] || W.ARENAS[0];
W.applyArena = (P, id) => {
    const a = W.arenaPreset(id), cfg = W.settings(P);
    cfg.arena = a.id; cfg.colors = { ring: a.colors.ring.slice(), mat: a.colors.mat.slice(), rope: a.colors.rope.slice(), apron: a.colors.apron.slice() };
    cfg.crowd = a.crowd; cfg.lights = a.lights; cfg.logo = a.logo;
    return cfg;
};

/* Audio and cartridge facts: an AKI entrance theme is one mono sample played at a quarter of the output rate (7,200 Hz,
 * 4,050 bytes a second) and a song is a 60 Hz note list with a loop that never ends. A theme this long needs this many
 * bytes of cartridge, which is what decides whether it fits in the free tail. */
W.ticksPerFrame = bpm => Math.trunc(Math.trunc((+bpm || 120) * 24576 / 120) / 60);
W.themeBytes = sec => Math.ceil(Math.max(0, +sec || 0) * W.AKI.audio.themeBytesPerSec);
W.themeFits = (sec, freeBytes) => W.themeBytes(sec) <= Math.max(0, +freeBytes || 0);
/* Z64 header: magic 80 37 12 40, product code at 0x3B, mask revision at 0x3F, the two checksums at 0x10/0x14. */
W.checkCart = bytes => {
    let b;
    try { b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes); } catch (e) { return { ok: false, why: 'not bytes' }; }
    if (!b || b.length < 0x40) return { ok: false, why: 'shorter than a ROM header' };
    const be = o => ((b[o] << 24) | (b[o + 1] << 16) | (b[o + 2] << 8) | b[o + 3]) >>> 0, hex = v => (v >>> 0).toString(16).padStart(8, '0').toUpperCase();
    const magic = [...b.slice(0, 4)].map(v => v.toString(16).padStart(2, '0')).join(' ');
    const product = String.fromCharCode(b[0x3B], b[0x3C], b[0x3D], b[0x3E]).replace(/[^ -~]/g, '?');
    const known = W.AKI.games.find(g => g.code === product) || null;
    return { ok: magic === '80 37 12 40', magic: magic, productCode: product, revision: b[0x3F], checksum1: hex(be(0x10)), checksum2: hex(be(0x14)), known: known ? known.name : null, size: b.length };
};

/* The complete story mode the wrestling game ships with. It is data, not code: the Story Mode editor and the
   in-game Story Mode both read and write these fields. {player} and {opponent} are filled from the roster, so
   changing a wrestler's name changes the story around them. */
W.STORY_DEFAULT = () => ({
    title: 'The First Bell',
    protagonist: 'A rookie with one borrowed pair of boots and a name nobody in the building knows yet.',
    intro: 'The independent circuit has one night left before it closes for good. You have a locker, a borrowed pair of boots and a contract with no guarantees. Eight matches stand between you and the last show in the building.',
    ending: 'The building goes quiet, then loud enough to shake the lights. You leave the belt in the ring and walk out through the crowd with the only thing you came in with: a name they will remember. Thanks for playing.',
    chapters: [
        { title: 'The Local Show', opponent: 1, venue: 'A converted warehouse with one working spotlight', stipulation: 0,
          objective: 'Win the opening match and earn a locker.',
          intro: 'The promoter puts you in the opener against {opponent}, a veteran who has worked this building longer than the roof has held. The crowd is small, tired and close enough to hear everything.',
          win: '{opponent} shakes your hand and points at the locker room door. The promoter writes your name on the board for the next show.',
          loss: 'The promoter tears your name off the board before the crowd has cleared. He offers you one more opener if you can walk back to the locker room.' },
        { title: 'The Tag Team That Wasn\u2019t', opponent: 2, venue: 'The county fair, between the livestock hall and the ride line', stipulation: 1,
          objective: 'Survive a no-disqualification grudge match.',
          intro: 'Your scheduled partner takes the money and leaves before the bell. {opponent} is already in the ring, and the fair crowd has been promised a fight with no rules.',
          win: 'You walk out through the ride line with the crowd chanting a name that is finally starting to stick.',
          loss: 'The fair closes around you. {opponent} leaves a hand out and pulls you up before the lights go off.' },
        { title: 'The Second Bell', opponent: 3, venue: 'The old armory, with the roof leaking over the ring', stipulation: 2,
          objective: 'Win two falls before the roof gives out.',
          intro: 'The armory show is a two-out-of-three falls match and the roof is leaking on the far corner. {opponent} has been waiting for this since the fair, and the promoter has put the last of the budget into the lights.',
          win: 'The second fall lands in the puddle and the crowd loses its mind. The promoter starts talking about a main event.',
          loss: 'The third fall slips away in the wet corner. {opponent} helps you up, but the promoter is already looking past you.' },
        { title: 'The Champion\u2019s Shadow', opponent: 1, venue: 'The regional television taping', stipulation: 5,
          objective: 'Survive the Last Man Standing match and get noticed.',
          intro: 'The champion sends {opponent} to soften you up on television. Last Man Standing means there is no bell until one of you stays down, and the cameras are rolling for the first time.',
          win: 'You beat the ten count and the champion finally looks at you from the ramp. The locker room changes after that.',
          loss: 'The ten count is the loudest thing in the building. The champion walks past you without a word.' },
        { title: 'The Alliance', opponent: 2, venue: 'The parking lot behind the regional taping', stipulation: 1,
          objective: 'Take the champion\u2019s enforcer out of the equation.',
          intro: 'The champion\u2019s enforcer, {opponent}, jumps you before the next taping. The cameras are off, the parking lot is empty, and nobody is coming to break it up.',
          win: 'You leave the enforcer on the asphalt and the champion\u2019s locker room goes quiet when you walk past.',
          loss: 'You wake up on the asphalt with the champion\u2019s card in your pocket and a title match clause you did not agree to.' },
        { title: 'The Iron Man', opponent: 3, venue: 'The last independent show before the building closes', stipulation: 6,
          objective: 'Score the most falls in fifteen minutes.',
          intro: 'The building is closing and the promoter books an Iron Man match to send it out. {opponent} is the only wrestler who has been here every night, and fifteen minutes is a long time to be alone with someone who knows you.',
          win: 'The final fall comes with ten seconds left. The crowd counts the last three together.',
          loss: 'The clock runs out with you one fall short. The building starts taking down the chairs before you are on your feet.' },
        { title: 'The Cage', opponent: 2, venue: 'The final show, under a steel cage', stipulation: 7,
          objective: 'Escape the cage and earn the title match.',
          intro: 'The promoter makes the final qualifier a cage escape. {opponent} has the door key, and the champion is watching from the front row.',
          win: 'You hit the floor first. The champion stands up, takes off his jacket and nods once.',
          loss: 'The cage door closes with you still inside. The champion leaves before the announcement.' },
        { title: 'The Last Show', opponent: 0, venue: 'The main event, one night only', stipulation: 5,
          objective: 'Beat the champion and leave the building with your name.',
          intro: 'The last show in the building is you against the champion, {opponent}, with no disqualification and no time limit. The locker room watches from the curtain. The crowd knows this is the end of something.',
          win: 'The champion stays down for the ten count. The building shakes, and for the first time the name on the marquee is yours.',
          loss: 'The champion stays on his feet. The lights go down, the building empties, and the story waits for the next person who walks in with borrowed boots.' }
    ]
});

const byte = (v) => Math.max(0, Math.min(255, Math.round(+v || 0)));
const int = (v, lo, hi, d) => { v = Math.round(+v); return Number.isFinite(v) ? Math.max(lo, Math.min(hi, v)) : d; };
function wstr(dst, off, s, n) { const t = String(s == null ? '' : s).slice(0, n - 1); for (let i = 0; i < t.length; i++) dst[off + i] = t.charCodeAt(i) & 127; }

W.settings = P => {
    if (!P.wrestle) P.wrestle = {};
    const d = W.DEFAULT();
    if (!P.wrestle.n64) P.wrestle.n64 = d;
    const c = P.wrestle.n64;
    for (const k of ['matchType', 'arena', 'difficulty', 'minutes', 'crowd', 'lights', 'logo']) if (c[k] == null) c[k] = d[k];
    if (!c.rules) c.rules = d.rules;
    if (!c.colors) c.colors = d.colors;
    if (!Array.isArray(c.custom)) c.custom = [];
    if (!c.feel || typeof c.feel !== 'object') c.feel = W.FEEL_DEFAULT();
    const fd = W.FEEL_DEFAULT();
    for (const k in fd) if (c.feel[k] == null) c.feel[k] = fd[k];
    return c;
};
W.feel = P => W.settings(P).feel;

W.roster = P => {
    let list = [];
    if (typeof NRKit !== 'undefined' && NRKit.castFor) list = NRKit.castFor(P, 'wrestling');
    else if (P.cast) list = P.cast.filter(c => !c.games || c.games.wrestling !== false);
    if (!list || list.length < 2) list = (P.wrestle && P.wrestle.roster) || [];
    return list.slice(0, 15);
};

/* the studio / PC engine has sixteen slots: the twelve the cartridge knows plus four context moves */
W.PC_SLOTS = W.SLOTS.concat([['corner', 'Corner attack'], ['aerial', 'Springboard / aerial'], ['rebound', 'Rebound attack'], ['signature', 'Signature (half spirit)']]);
W.slotType = slot => (W.PC_SLOTS[slot] && W.PC_SLOTS[slot][0]) || 'front';
/* every move in the extended library also fits one of the cartridge's kinds, so an N64 export always has a real
   move to write. A "whip" becomes the Irish Whip, a signature a finisher, a corner move a strong strike. */
W.ROM_TWIN = { corner: 2, whip: 22, aerial: 16, rebound: 4, signature: 18 };
W.romSlot = id => { const m = W.MOVES[id]; if (!m) return 0; if (m.id < W.ROM_MOVES) return m.id; const twin = W.ROM_TWIN[m.type]; return twin == null ? 0 : twin; };
W.romFinisher = id => { const m = W.MOVES[id]; if (m && m.id < W.ROM_MOVES && m.type === 'finish') return m.id; return 18; };
/* the twelve cartridge slots, always ROM-safe */
W.romSlots = w => W.slots(w).map(W.romSlot);
/* the sixteen studio slots. A wrestler without a PC moveset gets one built from their cartridge slots and their
   AI style, so the extended moves appear without anyone opening an editor. */
W.PC_STYLE = {
    0: { corner: 24, aerial: 33, rebound: 36, signature: 73, whip: 30, sub: 60 },
    1: { corner: 25, aerial: 34, rebound: 36, signature: 72, whip: 30, sub: 57 },
    2: { corner: 28, aerial: 32, rebound: 37, signature: 74, whip: 31, sub: 59 },
    3: { corner: 26, aerial: 32, rebound: 36, signature: 75, whip: 30, sub: 58 },
    4: { corner: 28, aerial: 35, rebound: 38, signature: 76, whip: 31, sub: 63 }
};
W.pcSlots = w => {
    const base = W.slots(w);
    const s = W.PC_STYLE[(w && w.ai) | 0] || W.PC_STYLE[0];
    const out = base.concat([s.corner, s.aerial, s.rebound, s.signature]);
    /* every default studio moveset carries an Irish whip and a submission, the way an AKI moveset does */
    if (!Array.isArray(w && w.moves64)) { out[3] = s.whip; out[5] = s.sub; }
    if (Array.isArray(w && w.moves64)) for (let i = 0; i < 16; i++) if (W.MOVES[w.moves64[i]]) out[i] = +w.moves64[i];
    return out;
};
/* only the moves the cartridge can actually play, for the N64 panel */
W.romChoices = slot => W.moveChoices(slot).filter(m => m.id < W.ROM_MOVES);

W.moveChoices = slot => {
    const s = W.slotType(slot);
    if (s === 'corner') return W.MOVES.filter(m => m.type === 'corner');
    if (s === 'aerial') return W.MOVES.filter(m => m.type === 'aerial');
    if (s === 'rebound') return W.MOVES.filter(m => m.type === 'rebound');
    if (s === 'signature') return W.MOVES.filter(m => m.type === 'signature');
    if (s === 'whip') return W.MOVES.filter(m => m.type === 'whip');
    if (s === 'finisher') return W.MOVES.filter(m => m.type === 'finish');
    if (s === 'ground') return W.MOVES.filter(m => m.type === 'ground');
    if (s === 'top') return W.MOVES.filter(m => m.type === 'top');
    if (s === 'run') return W.MOVES.filter(m => m.type === 'run');
    if (s === 'back') return W.MOVES.filter(m => m.type === 'back');
    if (s === 'weak') return W.MOVES.filter(m => m.type === 'weak');
    if (s === 'strong') return W.MOVES.filter(m => m.type === 'strong');
    if (s === 'finisher') return W.MOVES.filter(m => m.type === 'finish');
    return W.MOVES.filter(m => m.type === 'front' || m.type === 'submit');
};

W.finisherIndex = w => {
    const n = +w.fin64;
    if (Number.isFinite(n) && W.MOVES[n] && W.MOVES[n].type === 'finish') return n;
    return [18, 19, 20, 18][Math.abs(+w.fin || 0) % 4];
};

W.slots = w => {
    const out = W.DEFAULT_MOVES.slice();
    if (Array.isArray(w.n64moves)) for (let i = 0; i < 12; i++) if (W.MOVES[w.n64moves[i]]) out[i] = +w.n64moves[i];
    out[9] = W.finisherIndex(w);
    return out;
};

/* ------------------------------------------------------------------ AKI music: the sng sequence format
 * AKI's six N64 wrestling games store no recorded music. A song is a list of notes and commands a player routine
 * reads sixty times a second and mixes with a bank of short samples
 * (https://martymonero.com/blog/aki-n64-wrestling-music-format). These are those bytes:
 *
 *   byte < 0x80          a note (MIDI number, 0x60 rest), then its length
 *        length           1 byte while under 0x80, else 15 bits over two bytes, high byte first with bit 7 set
 *   byte 0x80 .. 0xAC    a command
 *        0x80 stop            0x81 wave n          0x8B fixed_length (two-byte length for the notes after it)
 *        0x90 envelope n      0x95 loop_start c   0x9C pan p (p >> 1)      0xA6 volume v
 *
 * The player has four voices (No Mercy's themes use four, two left and two right), so a song here has at most four
 * tracks. Lengths are counted in the player's 60 Hz ticks and the writer turns beats per minute into ticks, so a
 * length byte means the same thing in the ROM as it does here. A looping track opens with loop_start 0xFF and ends
 * with it: the player jumps back to the marker it met first, which is the endless-loop track shape the format uses.
 * The ROM reads this through source/akim.c; ds/kit/nrwrestling64.js is what writes it.
 */
W.SNG = { REST: 0x60, STOP: 0x80, WAVE: 0x81, FIXED: 0x8B, ENVELOPE: 0x90, LOOP: 0x95, PAN: 0x9C, VOLUME: 0xA6 };
W.SNG_VOICES = 4;
W.SNG_TICK_HZ = 60;
/* 7 bytes the envelope command loads: rate, start, attack, peak, decay, sustain, release. The rate divides a 1024
 * step into (1024 / rate), the same scaling the game code uses. */
W.ENVELOPES = {
    lead: [255, 0, 3, 210, 14, 120, 70],
    pad: [150, 0, 24, 120, 40, 110, 90],
    bass: [255, 0, 1, 190, 10, 150, 60],
    perc: [255, 0, 0, 230, 8, 0, 40]
};
const sngLen = n => { n = Math.max(1, Math.min(0x7FFF, Math.round(+n || 1))); return n < 0x80 ? [n] : [(n >> 8) | 0x80, n & 0xFF]; };
W.sngLength = sngLen;
W.sngNote = (note, ticks) => [note == null ? W.SNG.REST : Math.max(0, Math.min(0x7F, note | 0)), ...sngLen(ticks)];
W.sngCommand = (cmd, arg) => arg == null ? [cmd] : [cmd, arg & 0xFF];
/* beats at a tempo become the player's ticks */
W.sngTicks = (bpm, beats) => Math.max(1, Math.round(beats * W.SNG_TICK_HZ * 60 / Math.max(20, +bpm || 120)));

W.songStream = track => {
    const out = [];
    if (track.wave != null) out.push(...W.sngCommand(W.SNG.WAVE, track.wave));
    if (track.envelope != null) out.push(...W.sngCommand(W.SNG.ENVELOPE, track.envelope));
    if (track.pan != null) out.push(...W.sngCommand(W.SNG.PAN, track.pan));
    if (track.volume != null) out.push(...W.sngCommand(W.SNG.VOLUME, track.volume));
    if (track.loop) out.push(...W.sngCommand(W.SNG.LOOP, track.loop === true ? 0xFF : track.loop & 0xFF));
    for (const [note, ticks] of track.notes || []) out.push(...W.sngNote(note, ticks));
    if (track.loop) out.push(...W.sngCommand(W.SNG.LOOP, track.loop === true ? 0xFF : track.loop & 0xFF));
    else out.push(W.SNG.STOP);
    return Uint8Array.from(out);
};

/* SONG header: 'SONG' 01 bpm ntracks nenv, nenv x 7 envelope bytes, ntracks u16 track offsets, then the streams. */
W.songEncode = song => {
    song = song || {};
    const tracks = (song.tracks || []).slice(0, W.SNG_VOICES);
    const envs = (song.envelopes || []).slice(0, 16).map(e => (Array.isArray(e) ? e : W.ENVELOPES[e] || W.ENVELOPES.lead));
    if (!envs.length) envs.push(W.ENVELOPES.lead);
    const streams = tracks.map(W.songStream);
    const head = 8 + envs.length * 7 + tracks.length * 2;
    let total = head; for (const s of streams) total += s.length;
    const out = new Uint8Array(total), dv = new DataView(out.buffer);
    out.set([...'SONG'].map(c => c.charCodeAt(0)), 0);
    out[4] = 1; out[5] = Math.max(20, Math.min(255, Math.round(+song.bpm || 120))); out[6] = tracks.length; out[7] = envs.length;
    envs.forEach((e, i) => e.slice(0, 7).forEach((v, k) => { out[8 + i * 7 + k] = Math.max(0, Math.min(255, v | 0)); }));
    let at = head;
    streams.forEach((s, i) => { dv.setUint16(8 + envs.length * 7 + i * 2, at, true); out.set(s, at); at += s.length; });
    return { bytes: out, bpm: out[5], tracks: tracks.length, envelopes: envs.length };
};

/* AKIM section: 'AKIM' 01 00 nsongs 00, nsongs x (id[4], u32 offset, u32 size) relative to the section, songs. */
W.songBank = entries => {
    const list = (entries || []).filter(e => e && e.song).slice(0, 16);
    const songs = list.map(e => ({ id: String(e.id || 'SONG').toUpperCase().slice(0, 4).padEnd(4, ' '), bytes: W.songEncode(e.song).bytes }));
    const head = 8 + songs.length * 12;
    let total = head; for (const s of songs) total += s.bytes.length;
    const out = new Uint8Array(total), dv = new DataView(out.buffer);
    out.set([...'AKIM'].map(c => c.charCodeAt(0)), 0); out[4] = 1; out[6] = songs.length;
    let at = head;
    songs.forEach((s, i) => {
        const o = 8 + i * 12;
        out.set([...s.id].map(c => c.charCodeAt(0)), o);
        dv.setUint32(o + 4, at, true); dv.setUint32(o + 8, s.bytes.length, true);
        out.set(s.bytes, at); at += s.bytes.length;
    });
    return out;
};

/* Eight-bar entrance theme built from the wrestler's preset, key and tempo: a lead, a bass and, for rock and punk,
 * a noise drum. Everything is deterministic, so the same wrestler always gets the same tune in the ROM. */
const SCALES = { minor: [0, 2, 3, 5, 7, 8, 10], major: [0, 2, 4, 5, 7, 9, 11] };
W.themeSong = (preset, key, bpm) => {
    const p = [0, 1, 2].includes(preset | 0) ? preset | 0 : 0;
    const k = ((key | 0) % 12 + 12) % 12, tempo = Math.max(60, Math.min(200, Math.round(+bpm || 120)));
    const style = [
        { bpm: Math.round(tempo * 1.08), scale: 'minor', lead: 0, bass: 2, drums: true, eighth: 2, pad: false },
        { bpm: Math.round(tempo * 0.74), scale: 'minor', lead: 1, bass: 1, drums: true, eighth: 4, pad: true },
        { bpm: Math.round(tempo * 1.22), scale: 'major', lead: 2, bass: 2, drums: true, eighth: 1, pad: false }
    ][p];
    const sc = SCALES[style.scale], root = 45 + k;   // A2..G#3: bass sits here, the lead two octaves up
    const riff = [0, 4, 2, 5, 4, 2, 7, 2];
    const tick = (n, b) => W.sngTicks(style.bpm, b * n);
    const lead = [], bass = [], drums = [];
    for (let bar = 0; bar < 8; bar++) {
        for (let s = 0; s < 8; s++) {
            const deg = riff[(s + bar * 3) % riff.length];
            const note = bar === 7 && s > 5 ? null : root + 12 + sc[deg % sc.length] + 12 * Math.floor(deg / sc.length);
            lead.push([note, tick(style.eighth, 0.5)]);
        }
        for (let q = 0; q < 4; q++) bass.push([root + sc[[0, 0, 4, 2][q] % sc.length] - 12, tick(style.eighth, 1)]);
        drums.push([null, tick(style.eighth, 1)], [0x60, tick(style.eighth, 0.5)], [0x60, tick(style.eighth, 0.5)], [null, tick(style.eighth, 2)]);
    }
    const tracks = [
        { wave: style.lead, envelope: 0, pan: 84, volume: 190, loop: true, notes: lead },
        { wave: style.bass, envelope: 2, pan: 44, volume: 170, loop: true, notes: bass }
    ];
    if (style.drums) tracks.push({ wave: 3, envelope: 3, pan: 64, volume: 130, loop: true, notes: drums });
    if (style.pad) tracks.push({ wave: 1, envelope: 1, pan: 120, volume: 90, loop: true, notes: lead.map(([n, t]) => [n == null ? null : n + 12, t * 2]) });
    return { bpm: style.bpm, envelopes: [W.ENVELOPES.lead, W.ENVELOPES.pad, W.ENVELOPES.bass, W.ENVELOPES.perc], tracks };
};
W.menuSong = () => W.themeSong(0, 4, 118);

/* Reads the bytes back the way the ROM's player does: useful to the editor and to the tests, and the check that a
 * track is well formed is the one the AKI reader uses (it has to end in stop, or in an endless loop with no bytes
 * left over). */
W.songParse = bytes => {
    const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
    if (String.fromCharCode(...b.slice(0, 4)) !== 'SONG') throw new Error('Not a SONG');
    const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
    const bpm = b[5], ntracks = b[6], nenv = b[7], envAt = 8, tableAt = envAt + nenv * 7;
    const envelopes = []; for (let i = 0; i < nenv; i++) envelopes.push([...b.slice(envAt + i * 7, envAt + i * 7 + 7)]);
    const tracks = [];
    for (let t = 0; t < ntracks; t++) {
        const start = dv.getUint16(tableAt + t * 2, true), end = t + 1 < ntracks ? dv.getUint16(tableAt + (t + 1) * 2, true) : b.length;
        const tr = { wave: 0, volume: 255, pan: 64, envelope: 0, notes: [], events: 0, loops: 0, ended: '', problems: [] };
        let p = start, guard = 0;
        while (p < end && guard++ < 20000) {
            const c = b[p++];
            if (c < 0x80) {
                let len = b[p++]; tr.events++;
                if (len & 0x80) { len = ((len & 0x7F) << 8) | b[p++]; }
                if (!len) { tr.problems.push('note with no length'); break; }
                tr.notes.push({ note: c === W.SNG.REST ? null : c, ticks: len });
                continue;
            }
            tr.events++;
            switch (c) {
                case W.SNG.STOP: tr.ended = 'stop'; p = end; break;
                case W.SNG.WAVE: tr.wave = b[p++]; break;
                case W.SNG.ENVELOPE: tr.envelope = b[p++]; break;
                case W.SNG.PAN: tr.pan = b[p++] >> 1; break;
                case W.SNG.VOLUME: tr.volume = b[p++]; break;
                case W.SNG.LOOP: { const n = b[p++]; tr.loops++; if (tr.loops > 1) tr.ended = 'loop'; tr.loopCount = n; break; }
                case W.SNG.FIXED: p += 2; break;
                default: tr.problems.push('unknown command 0x' + c.toString(16)); p = end; break;
            }
        }
        if (!tr.ended) tr.problems.push('track ends without stop or loop');
        if (p !== end && tr.ended === 'stop' && p > end) tr.problems.push('track overran its stream');
        tracks.push(tr);
    }
    return { bpm, tracks, envelopes };
};

/* the face image the ROM paints on the head: the 32 x 36 face area of a 64 x 64 RGB555 face wrap (eyes at row 31.5), box-filtered to FACE_W x FACE_H, little-endian u16 */
W.FACE_W = 32; W.FACE_H = 32;
W.faceImage = raw => {
    const out = new Uint8Array(W.FACE_W * W.FACE_H * 2);
    for (let dy = 0; dy < W.FACE_H; dy++) for (let dx = 0; dx < W.FACE_W; dx++) {
        const x0 = 16 + Math.floor(dx * 32 / W.FACE_W), x1 = 16 + Math.floor((dx + 1) * 32 / W.FACE_W), y0 = 14 + Math.floor(dy * 36 / W.FACE_H), y1 = 14 + Math.floor((dy + 1) * 36 / W.FACE_H);
        let r = 0, g = 0, b = 0, n = 0;
        for (let y = y0; y < y1; y++) for (let x = x0; x < x1; x++) { const v = raw[(y * 64 + x) * 2] | (raw[(y * 64 + x) * 2 + 1] << 8); r += v & 31; g += (v >> 5) & 31; b += (v >> 10) & 31; n++; }
        n = n || 1; const c = 0x8000 | Math.floor(r / n) | (Math.floor(g / n) << 5) | (Math.floor(b / n) << 10), o = (dy * W.FACE_W + dx) * 2; out[o] = c & 255; out[o + 1] = c >> 8;
    }
    return out;
};
W.encode = (P) => {
    const cfg = W.settings(P), list = W.roster(P);
    if (list.length < 2) throw new Error('The N64 wrestling engine needs at least 2 wrestlers.');
    const hdr = new Uint8Array(64), hr = new Uint8Array(52 * list.length);
    hdr.set([87, 82, 54, 52], 0); hdr[4] = 1; hdr[5] = list.length; hdr[6] = int(cfg.matchType, 0, 9, 0);
    hdr[7] = int(cfg.arena, 0, 2, 0); hdr[8] = int(cfg.difficulty, 0, 2, 1); hdr[9] = int(cfg.minutes, 1, 30, 5);
    hdr[10] = (cfg.rules.ropeBreak ? 1 : 0) | (cfg.rules.countOut ? 2 : 0) | (cfg.rules.reversals ? 4 : 0) | (cfg.rules.limbDamage ? 8 : 0);
    hdr[11] = cfg.matchType === 2 ? 2 : 0;
    wstr(hdr, 12, P.meta && P.meta.title || cfg.title || 'Squared Circle Icons', 32);
    /* the engine's rgb() masks each channel with 31, so the header must carry 5-bit values, not 0..255 bytes */
    const col = W.normColors(cfg.colors || W.DEFAULT().colors);
    ['ring', 'mat', 'rope', 'apron'].forEach((k, i) => { const c = col[k] || [0, 0, 0]; hdr[44 + i * 3] = c[0]; hdr[45 + i * 3] = c[1]; hdr[46 + i * 3] = c[2]; });
    hdr[56] = cfg.crowd ? 1 : 0; hdr[57] = cfg.lights ? 1 : 0; hdr[58] = cfg.logo ? 1 : 0;
    list.forEach((w, i) => {
        const o = i * 52, mv = W.romSlots(w), L = W.lookOf(w, i);
        wstr(hr, o, w.name || ('WRESTLER ' + (i + 1)), 16);
        hr[o + 16] = L.sex; hr[o + 17] = L.skin; hr[o + 18] = L.hair; hr[o + 19] = L.hairColor;
        hr[o + 20] = L.eyes; hr[o + 21] = L.face;   /* face style: 0 auto, 1..12 = the prerendered faces (clean, stubble, beard, goatee, scar, luchador, warpaint, skull, woman, glam, eyepatch, shades) */
        hr[o + 22] = L.shirt; hr[o + 23] = L.trunkStyle; hr[o + 24] = L.bootColor;   /* shirt design 0 bare, 1..15 / trunk style 0..11 / boot colour (the engine draws from the colour byte) */
        hr[o + 25] = W.romFinisher(W.finisherIndex(w)); hr[o + 26] = w.heel ? 1 : 0;
        hr[o + 27] = int(w.power, 0, 100, 70) * 100 / 100; hr[o + 28] = int(w.speed, 0, 100, 70);
        hr[o + 29] = int(w.tough, 0, 100, 70); hr[o + 30] = int(w.tech, 0, 100, 70);
        hr[o + 31] = int(w.gain, 0, 100, 70); hr[o + 32] = L.weight;
        hr[o + 33] = int(w.ai, 0, 4, 0); hr[o + 34] = int(w.n64taunt, 0, 255, 0);
        for (let k = 0; k < 12; k++) hr[o + 35 + k] = W.MOVES[mv[k]] ? mv[k] : 0;
        hr[o + 47] = L.trunkColor; hr[o + 48] = L.bootColor; hr[o + 49] = L.accent;
        hr[o + 50] = int(w.unlock, 0, 2, 0);   /* low nibble: 0 open; 1 opens when the women's story is cleared; 2 when the men's is.  High nibble: built-in face image 1-7 (0 = none, or the studio face wrap) */
        hr[o + 51] = L.build;   /* body build */
    });
    const payload = new Uint8Array(64 + hr.length); payload.set(hdr, 0); payload.set(hr, 64);
    /* the music bank: the menu tune plus one entrance theme per wrestler, so a pick switches the song in the ROM */
    const music = W.songBank([{ id: 'MENU', song: W.menuSong() }].concat(list.slice(0, W.SNG_VOICES).map((w, i) => ({
        id: 'THM' + i, song: W.themeSong(w.preset, w.key, w.tempo)
    }))));
    /* FACE section: the Face wrap maker's 64x64 RGB555 wraps (c.faceWrap.b64), one record per wrestler that has one; the engine lays the face area on the head */
    const faces = [];
    list.forEach((w, i) => { if (w.faceWrap && w.faceWrap.b64) { const raw = typeof Buffer !== 'undefined' ? Uint8Array.from(Buffer.from(w.faceWrap.b64, 'base64')) : Uint8Array.from(atob(w.faceWrap.b64), ch => ch.charCodeAt(0)); if (raw.length === 8192) faces.push([i, W.faceImage(raw)]); } });
    const extra = [['AKIM', music]], FR = 4 + W.FACE_W * W.FACE_H * 2;
    if (faces.length) { const fb = new Uint8Array(4 + faces.length * FR); fb[0] = faces.length; faces.forEach(([slot, img], k) => { fb[4 + k * FR] = slot; fb.set(img, 4 + k * FR + 4); }); extra.push(['FACE', fb]); }
    const out = W.wrap(payload, extra);
    return { block: out, roster: list.length, bytes: payload.length, cfg, music: music.length, faces: faces.length };
};

W.build = W.encode;
/* sections: [['WR64', payload], ['AKIM', music]] - the engine walks the table, so a game can carry game data and a
 * music bank, or either one on its own. */
W.wrap = (payload, extra) => {
    const secs = [['WR64', payload]].concat(extra || []);
    const hdr = 20 + 12 * secs.length;
    let off = (hdr + 15) & ~15;
    const offs = secs.map(([, d]) => { const o = off; off = (off + d.length + 15) & ~15; return o; });
    const total = off, block = new Uint8Array(total), dv = new DataView(block.buffer);
    block.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0);
    dv.setUint32(12, total, true); dv.setUint32(16, secs.length, true);
    secs.forEach(([id, d], k) => {
        block.set([...id].map(c => c.charCodeAt(0)), 20 + k * 12);
        dv.setUint32(24 + k * 12, offs[k], true); dv.setUint32(28 + k * 12, d.length, true);
        block.set(d, offs[k]);
    });
    return block;
};

W.parse = block => {
    const b = block instanceof Uint8Array ? block : new Uint8Array(block);
    if (String.fromCharCode(...b.slice(0, 8)) !== 'NRGDATA1') throw new Error('Not an NRGDATA1 block');
    const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
    const used = dv.getUint32(12, true), count = dv.getUint32(16, true);
    if (!used) throw new Error('Empty data block');
    for (let i = 0; i < count; i++) {
        const s = 20 + i * 12;
        if (String.fromCharCode(...b.slice(s, s + 4)) !== 'WR64') continue;
        const off = dv.getUint32(s + 4, true), size = dv.getUint32(s + 8, true);
        const hdr = b.slice(off, off + 64), n = hdr[5];
        const roster = [];
        for (let k = 0; k < n; k++) {
            const o = off + 64 + k * 52, name = String.fromCharCode(...b.slice(o, o + 16)).replace(/\0.*$/, '');
            roster.push({ name, finisher: b[o + 25], moves: [...b.slice(o + 35, o + 47)], strength: b[o + 27], speed: b[o + 28], endurance: b[o + 29],
                technique: b[o + 30], gain: b[o + 31], heel: b[o + 26], ai: b[o + 33], taunt: b[o + 34], unlock: b[o + 50] & 15,
                look: { sex: b[o + 16], skin: b[o + 17], hair: b[o + 18], hairColor: b[o + 19], eyes: b[o + 20], face: b[o + 21],
                    shirt: b[o + 22], trunkStyle: b[o + 23], trunkColor: b[o + 47], bootColor: b[o + 48], accent: b[o + 49],
                    build: b[o + 51], weight: b[o + 32] } });
        }
        const colors = {}; ['ring', 'mat', 'rope', 'apron'].forEach((k, i) => { colors[k] = [hdr[44 + i * 3], hdr[45 + i * 3], hdr[46 + i * 3]]; });
        return { title: String.fromCharCode(...hdr.slice(12, 44)).replace(/\0.*$/, ''), matchType: hdr[6], arena: hdr[7], difficulty: hdr[8], minutes: hdr[9], rules: hdr[10], colors, crowd: hdr[56], lights: hdr[57], logo: hdr[58], size, roster };
    }
    throw new Error('No WR64 section');
};

if (typeof module !== 'undefined') module.exports = W; else root.NRWrestling64 = W;
})(typeof self !== 'undefined' ? self : this);
