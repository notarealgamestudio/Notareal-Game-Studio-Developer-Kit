#!/usr/bin/env node
/* gen_trick_table.js - write ds/shared/skate_tricks.h from the kit's one move book (Sk.TRICKS in kit/nrarcade.js).
 * The two DS skaters (Tony Soprano, Jabroni Hawk) both include the header, so they play the same 107 tricks in the
 * same eight types. Run: node tools/gen_trick_table.js   (from ds/)
 *
 * Input codes (the engine maps a pad state to one code, then looks the trick up):
 *   0 none, 1 UP, 2 DOWN, 3 LEFT, 4 RIGHT, 5 UP+LEFT, 6 UP+RIGHT, 7 DOWN+LEFT, 8 DOWN+RIGHT,
 *   9 L+UP, 10 L+DOWN, 11 L+LEFT, 12 L+RIGHT, 13 R+UP, 14 R+DOWN, 15 R+LEFT, 16 R+RIGHT,
 *   17 double tap, 18 double tap + DOWN
 * Place: 0 ground, 1 air, 2 vert air, 3 rail, 4 coping, 5 lip, 6 manual.
 * Axis: 0 none, 1 long (kickflip), 2 flat (shove-it), 3 both (varial), 4 wrap (impossible).
 *
 * Every row also carries `how`: the pad input that makes the game play it. The engines use the same text in the
 * move book, so a row on the page is always a move the pad can do. The codes below are the contract between this
 * file and both engines (skate3d/source/skate3d.c and icw_source/source/house.c).
 */
const path = require('path'), fs = require('fs');
const root = path.join(__dirname, '..');
/* Sk is local to the arcade module, so read the one object literal out of the source and evaluate it as data. */
const src = fs.readFileSync(path.join(root, 'kit/nrarcade.js'), 'utf8');
const at = src.indexOf('Sk.TRICKS = {');
if (at < 0) throw new Error('Sk.TRICKS not found in kit/nrarcade.js');
let i = src.indexOf('{', at), depth = 0, end = -1;
for (let k = i; k < src.length; k++) { if (src[k] === '{') depth++; else if (src[k] === '}') { depth--; if (!depth) { end = k + 1; break; } } }
const T = eval('(' + src.slice(i, end) + ')');

const FLIP_INPUT = [0, 2, 3, 4, 5, 6, 9, 7, 1, 8, 10, 11, 12, 17, 18, 13];
const AXIS = { none: 0, long: 1, flat: 2, both: 3, wrap: 4 };
const TYPE = { grab: 0, flip: 1, grind: 2, manual: 3, misc: 4, lip: 5, flatland: 6, touch: 7 };
const PLACE = { grab: 1, flip: 1, grind: 3, manual: 6, misc: 0, lip: 5, flatland: 0, touch: 0 };
const DIR = ['', ' UP', ' DOWN', ' LEFT', ' RIGHT', ' UP+LEFT', ' UP+RIGHT', ' DOWN+LEFT', ' DOWN+RIGHT'];
const DIR_TAIL = ['', ' UP', ' DOWN', ' LEFT', ' RIGHT', ' UP+LEFT', ' UP+RIGHT', ' DOWN+LEFT', ' DOWN+RIGHT',
    ' L+UP', ' L+DOWN', ' L+LEFT', ' L+RIGHT', ' R+UP', ' R+DOWN', ' R+LEFT', ' R+RIGHT', ' TWICE', ' TWICE + DOWN'];

/* grind: the rail direction picks the row (dn 0..8, then X twice steps through the rest) */
const GRIND_HOW = [
    'ON A RAIL: X', 'ON A RAIL: X + DOWN', 'ON A RAIL: X + UP', 'ON A RAIL: X ACROSS THE RAIL',
    'ON A RAIL: X TWICE', 'ON A RAIL: X + DOWN+RIGHT', 'ON A RAIL: X + DOWN+LEFT', 'ON A RAIL: X + RIGHT',
    'ON A RAIL: X + UP+LEFT', 'ON A RAIL: X TWICE', 'ON A RAIL: X TWICE', 'ON A RAIL: X TWICE',
    'ON A RAIL: X TWICE', 'ON A RAIL: X TWICE', 'ON A RAIL: X + UP+RIGHT',
];
/* manual family: the key combo in a manual */
const FLAT_HOW = [
    'IN A MANUAL: B + Y', 'IN A MANUAL: X, X', 'IN A MANUAL: A, A', 'IN A MANUAL: Y, Y', 'IN A MANUAL: Y + X',
    'IN A MANUAL: X + A', 'IN A MANUAL: L + Y', 'IN A MANUAL: L + X', 'IN A MANUAL: R + Y', 'IN A MANUAL: R + X',
];
/* misc: the event or key that starts it */
const MISC_HOW = [
    'GROUND: UP, UP, RELEASE B', 'GROUND: UP, RELEASE B', 'LIP STALL: DOWN', 'OVER A SPINE: B',
    'WALLRIDE: LEFT/RIGHT', 'R ON A RAMP LANDING', 'GROUND: B + LEFT', 'GROUND: B + RIGHT',
    'B INTO A WALL', 'HOLD X AT A WALL', 'AIR: B + UP', 'AIR: B + DOWN',
    'AIR: B + UP TWICE', 'AIR: B + DOWN TWICE', 'BANK: B', 'BANK: B TWICE',
    'GROUND: A + DOWN', 'WALL IN THE AIR: A', 'BANK EDGE: A', 'AFTER A BAIL: B',
    'MANUAL: HOLD 1 SECOND', 'GRIND: HOLD 3 SECONDS', 'GROUND NEAR A PED: Y', 'HIT A PED: ANY',
];
const TOUCH_HOW = ['TOUCH LOW ON THE LOWER SCREEN', 'TOUCH THE MIDDLE', 'TOUCH HIGH ON THE LOWER SCREEN'];
/* `key`: the same input in 9 letters or fewer, so the book can print a button beside every row. */
const FLIP_KEY = ['', '+UP', '+DN', '+LT', '+RT', '+UL', '+UR', '+DL', '+DR',
    '+L+UP', '+L+DN', '+L+LT', '+L+RT', '+R+UP', '+R+DN', '+R+LT', '+R+RT', 'x2', 'x2+DN'];
const GRIND_KEY = ['X', 'X+DN', 'X+UP', 'X ACROSS', 'Xx2', 'X+DR', 'X+DL', 'X+RT', 'X+UL',
    'Xx2', 'Xx2', 'Xx2', 'Xx2', 'Xx2', 'X+UR'];
const LIP_KEY = ['LIP:X', 'LIP:X+UP', 'LIP:X+DN', 'LIP:X+LT', 'LIP:X+RT', 'LIP:X+UL', 'LIP:X+UR', 'LIP:Xx2'];
const FLAT_KEY = ['B+Y', 'X,X', 'A,A', 'Y,Y', 'Y+X', 'X+A', 'L+Y', 'L+X', 'R+Y', 'R+X'];
const MISC_KEY = ['UP,UP,B', 'UP,B', 'DN@LIP', 'B@SPINE', 'L/R@WALL', 'R@LAND', 'B+LT', 'B+RT',
    'B@WALL', 'X@WALL', 'B+UP', 'B+DN', 'B+UPx2', 'B+DNx2', 'B@BANK', 'Bx2@BANK',
    'A+DN', 'A@WALL', 'A@BANK', 'B@BAIL', 'HOLD 1s', 'HOLD 3s', 'Y@PED', 'HIT@PED'];
const TOUCH_KEY = ['TOUCH LO', 'TOUCH MID', 'TOUCH HI'];
const GD = ['', '+UP', '+DN', '+LT', '+RT', '+UL', '+UR', '+DL', '+DR'];

const rows = [];
const push = (list, type) => list.forEach((t, i) => {
    let input = 0, place = PLACE[type], axis = 0, deg = 0, pose = 0, how = '', key = '';
    if (type === 'flip') { input = FLIP_INPUT[i]; axis = AXIS[t.axis] || 0; deg = Math.round((t.turns || 0) * 360); pose = 1 + (i % 8); how = 'IN THE AIR: Y' + DIR_TAIL[input]; key = 'Y' + FLIP_KEY[input]; }
    else if (type === 'grind') { input = i; pose = i; how = GRIND_HOW[i]; key = GRIND_KEY[i]; }
    else if (type === 'grab') {
        input = i; pose = i + 1;
        how = i < 27 ? 'IN THE AIR: HOLD A' + DIR[i / 3 | 0] + (i % 3 === 1 ? ' + L' : i % 3 === 2 ? ' + R' : '')
                     : (i === 27 ? 'IN THE AIR: A TWICE' : 'IN THE AIR: A TWICE + DOWN');
        key = i < 27 ? 'A' + GD[i / 3 | 0] + (i % 3 === 1 ? '+L' : i % 3 === 2 ? '+R' : '') : (i === 27 ? 'Ax2' : 'Ax2+DN');
    }
    else if (type === 'lip') { input = i; pose = i; how = 'AT THE LIP: X' + (i === 0 ? '' : i === 7 ? ' TWICE' : DIR[i]); key = LIP_KEY[i]; }
    else if (type === 'manual') { input = i + 1; pose = i + 1; how = i === 0 ? 'GROUND: UP, DOWN' : 'GROUND: DOWN, UP'; key = i === 0 ? 'UP,DN' : 'DN,UP'; }
    else if (type === 'flatland') { input = i; pose = i; how = FLAT_HOW[i]; key = FLAT_KEY[i]; }
    else if (type === 'misc') { input = i; pose = i; how = MISC_HOW[i]; key = MISC_KEY[i]; }
    else if (type === 'touch') { input = i; pose = i; how = TOUCH_HOW[i]; key = TOUCH_KEY[i]; }
    rows.push({ name: t.name.toUpperCase(), how, key, type: TYPE[type], input, place, axis, deg, pts: t.pts, pose });
});
for (const k of ['grab', 'flip', 'grind', 'manual', 'misc', 'lip', 'flatland', 'touch']) push(T[k], k);

const esc = s => s.replace(/"/g, '\\"');
let out = `/* skate_tricks.h - GENERATED by ds/tools/gen_trick_table.js from ds/kit/nrarcade.js Sk.TRICKS. Do not edit.
 * ${rows.length} tricks in the reference's eight types. Both DS skaters include this file, so they share one move book.
 * Fields: name, how (the pad input in words), key (the same input in 9 letters, printed beside every book row),
 * type, input (see the generator), place, axis, deg (board rotation), pts, pose (the engine's pose id).
 *
 * The family rules below are the contract for both engines. Every row must be reachable with its how text:
 *   FLIP     input 0..18 = Y alone, Y + a direction, Y + L/R, Y twice (the flip_code table)
 *   GRIND    input = the n-th grind; the rail direction picks it, X twice steps through the rest
 *   GRAB     input = the n-th grab; A held + direction (none, 8 pads) x L / R, then A twice
 *   LIP      input = the n-th lip; X at the coping, direction picks it, X twice steps through
 *   MANUAL   input 1 UP then DOWN, 2 DOWN then UP
 *   FLATLAND input = the n-th flat trick, a key combo inside a manual (see how)
 *   MISC     input = the n-th misc trick, started by the event or key in how
 *   TOUCH    input = the n-th touch special, the height of a touch on the lower screen
 */
#ifndef SKATE_TRICKS_H
#define SKATE_TRICKS_H
#define TRICK_COUNT ${rows.length}
enum { TT_GRAB = 0, TT_FLIP, TT_GRIND, TT_MANUAL, TT_MISC, TT_LIP, TT_FLAT, TT_TOUCH };
enum { TP_GROUND = 0, TP_AIR, TP_VERT, TP_RAIL, TP_COPING, TP_LIP, TP_MANUAL };
typedef struct { const char *name, *how, *key; unsigned char type, input, place, axis, pose; short deg; unsigned short pts; } Trick;
static const Trick TRICKS[TRICK_COUNT] = {
`;
for (const r of rows) out += `    { "${esc(r.name)}", "${esc(r.how)}", "${esc(r.key)}", ${r.type}, ${r.input}, ${r.place}, ${r.axis}, ${r.pose}, ${r.deg}, ${r.pts} },\n`;
out += `};
/* first trick of a type with this input code, or 0 */
static inline const Trick *trick_by_input(int type, int input)
{
    for (int i = 0; i < TRICK_COUNT; i++) if (TRICKS[i].type == type && TRICKS[i].input == input) return &TRICKS[i];
    return 0;
}
/* the n-th trick of a type (0 based), or 0 */
static inline const Trick *trick_nth(int type, int n)
{
    for (int i = 0; i < TRICK_COUNT; i++) if (TRICKS[i].type == type && n-- == 0) return &TRICKS[i];
    return 0;
}
static inline int trick_count_of(int type)
{
    int n = 0; for (int i = 0; i < TRICK_COUNT; i++) if (TRICKS[i].type == type) n++; return n;
}
#endif
`;
fs.writeFileSync(path.join(root, 'shared/skate_tricks.h'), out);
console.log('wrote shared/skate_tricks.h', rows.length, 'tricks');
