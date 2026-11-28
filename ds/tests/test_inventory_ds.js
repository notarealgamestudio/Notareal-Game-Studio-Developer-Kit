/* Feature: Inventory on the Nintendo DS side.
 * The rpg3d data block now carries an INVT section (items + starting slots) that engine/world3d/source/inv.c
 * reads, and the AI gets inventory_list / inventory_validate / inventory_inspect / inventory_edit.
 * Run from ds/tools: node ../tests/test_inventory_ds.js
 */
const fs = require('fs'), os = require('os'), path = require('path');
const W = require('../kit/nrworld3d.js'), K = require('../kit/nrkit.js'), D = require('../kit/nrdevtools.js'), T = require('../kit/nrtools.js');
require('../kit/nr3d_rpg.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };

const rom = new Uint8Array(fs.readFileSync(__dirname + '/../engine/world3d/nr_world3d.nds'));
/* The engine stores the name in `char name[10]` and the packer writes 10 bytes, so a longer name is silently
 * cut (and a compiler that checks initialisers refuses it outright). Guard the shipped table, not just the test. */
t('every shipped item name fits the 10-byte engine field', W.DS_ITEMS.every(it => typeof it.name === 'string' && it.name.length > 0 && it.name.length < 10));
const sections = blk => { const dv = new DataView(blk.buffer, blk.byteOffset), out = {}; for (let i = 0; i < dv.getUint32(16, true); i++) out[Buffer.from(blk.slice(20 + i * 12, 24 + i * 12)).toString()] = { off: dv.getUint32(24 + i * 12, true), size: dv.getUint32(28 + i * 12, true) }; return out; };
const rpg = cfg => W.build({ arcade: { mode: 'rpg3d', cfg: cfg || {} } });

/* ---------------------------------------------------------------- the block */
let r = rpg({ title: 'Wasteland' }), sec = sections(r.block);
t('rpg3d block carries an INVT section', !!sec.INVT && sec.INVT.size === 2 + 8 * 12 + 4 * 2);
t('the W3DW section is unchanged', sec.W3DW && sec.W3DW.size === r.stats.bytes);
t('stats report the packed inventory', r.stats.items === 8 && r.stats.inventorySlots === 4);
const iv = r.block.subarray(sec.INVT.off, sec.INVT.off + sec.INVT.size);
t('INVT header: 8 items, 4 starting slots', iv[0] === 8 && iv[1] === 4);
const itemAt = i => ({ name: Buffer.from(iv.subarray(2 + i * 12, 12 + i * 12)).toString().replace(/\0/g, ''), kind: iv[12 + i * 12], amount: iv[13 + i * 12] });
t('items match the shared table', W.inventoryTable().every((it, i) => { const a = itemAt(i); return a.name === it.name && a.kind === it.kind && a.amount === it.amount; }));
t('item names fit the 10-byte field', W.DS_ITEMS.every(it => it.name.length <= 10));
const slotAt = i => ({ id: iv[2 + 8 * 12 + i * 2], count: iv[3 + 8 * 12 + i * 2] });
t('default slots are stimpak x2, rad-x, rounds x36, cola', JSON.stringify([0, 1, 2, 3].map(slotAt)) === JSON.stringify([{ id: 1, count: 2 }, { id: 3, count: 1 }, { id: 5, count: 36 }, { id: 4, count: 1 }]));
t('every packed slot points at a real item', [0, 1, 2, 3].map(slotAt).every(s => s.id >= 1 && s.id <= 8 && s.count >= 1));
t('the block still fits the 64 KB data area', r.block.length < 60000 && K.patchROM(rom, r.block).rom.length === rom.length);

/* overrides and refusal */
r = rpg({ inventory: [{ item: 'stim', count: 5 }, { item: 'shells', count: 12 }] }); sec = sections(r.block);
let iv2 = r.block.subarray(sec.INVT.off, sec.INVT.off + sec.INVT.size);
t('a project inventory replaces the defaults', iv2[1] === 2 && iv2[2 + 96] === 1 && iv2[3 + 96] === 5 && iv2[2 + 98] === 6 && iv2[3 + 98] === 12);
r = rpg({ inventory: [{ item: 'stim', count: 2 }, { item: 'nope', count: 1 }, { item: 'radx', count: 0 }] }); sec = sections(r.block);
iv2 = r.block.subarray(sec.INVT.off, sec.INVT.off + sec.INVT.size);
t('bad slots are dropped and reported', iv2[1] === 1 && r.warnings.join(' ').indexOf('unknown item nope') >= 0 && r.warnings.join(' ').indexOf('count must be 1-255') >= 0);
r = rpg({ inventory: Array.from({ length: 10 }, (_, i) => ({ item: ['stim', 'radaway', 'radx', 'soda', 'bullets', 'shells', 'scrap', 'chip'][i % 8], count: 1 })) });
t('more than 8 slots is capped and reported', r.stats.inventorySlots === 8 && /10 slots/.test(r.warnings.join(' ')));
t('other game types carry no INVT', !sections(W.build({ arcade: { mode: 'sandbox3d', cfg: { title: 'Star Rush' } } }).block).INVT && !sections(W.build({ arcade: { mode: 'warfare3d', cfg: {} } }).block).INVT);

/* validator, shared by the packer and the tools */
const v = W.validateInventory([{ item: 'stim', count: 0 }, { item: 'nope', count: 2 }, { item: 'stim', count: 3 }]);
t('validator reports counts and unknown items', !v.ok && v.problems.length === 2);
t('validator rejects a duplicate item', !W.validateInventory([{ item: 'stim', count: 1 }, { item: 'stim', count: 2 }]).ok);
t('validator caps counts at 255', W.validateInventory([{ item: 'bullets', count: 255 }]).ok && !W.validateInventory([{ item: 'bullets', count: 256 }]).ok);
t('validator rejects a non-inventory game type', !W.validateInventory([{ item: 'stim', count: 1 }], 'sandbox3d').ok);
t('validator accepts the defaults', W.validateInventory(W.inventoryDefault()).ok);

/* ---------------------------------------------------------------- the developer tools */
D.register(T);
const tool = id => D.list().find(x => x.id === id);
t('inventory tools are registered in the tool registry', ['inventory_list', 'inventory_validate', 'inventory_inspect', 'inventory_edit'].every(id => T.has(id)));
t('permissions: reading is read, editing is workspace', tool('inventory_list').permission === 'read' && tool('inventory_inspect').permission === 'read' && tool('inventory_validate').permission === 'read' && tool('inventory_edit').permission === 'workspace');
t('tools declare their arguments', !!tool('inventory_edit').args.slots && !!tool('inventory_inspect').args.dir && !!tool('inventory_list').args.mode);

let lr = D.run('inventory_list', {});
t('inventory_list returns the DS table', lr.ok && lr.data.items.length === 8 && lr.data.items[0].name === 'STIMPAK');
t('inventory_list refuses a game type without an inventory', D.run('inventory_list', { mode: 'warfare3d' }).ok === false);
t('inventory_validate reports problems without writing', !D.run('inventory_validate', { slots: [{ item: 'nope', count: 1 }] }).ok);

const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nr-inv-'));
const writeProject = project => fs.writeFileSync(path.join(dir, 'project.json'), JSON.stringify(project, null, 2));
writeProject({ format: 'notareal.project/1', platform: 'nds', title: 'Wasteland', arcade: { mode: 'rpg3d', cfg: { title: 'Wasteland' } } });

let ins = D.run('inventory_inspect', { dir });
t('inspect reports the defaults before anything is set', ins.ok && ins.data.configured === false && ins.data.slots.length === 4);

let ed = D.run('inventory_edit', { dir, slots: [{ item: 'stim', count: 3 }, { item: 'bullets', count: 60 }] });
t('edit writes the starting inventory', ed.ok && ed.data.after.length === 2 && ed.data.after[1].count === 60);
let saved = JSON.parse(fs.readFileSync(path.join(dir, 'project.json'), 'utf8'));
t('edit stores {item,count} in project.json', JSON.stringify(saved.arcade.cfg.inventory) === JSON.stringify([{ item: 'stim', count: 3 }, { item: 'bullets', count: 60 }]));
t('edit keeps the rest of the project file', saved.title === 'Wasteland' && saved.arcade.cfg.title === 'Wasteland');
ins = D.run('inventory_inspect', { dir });
t('inspect reads back what edit wrote', ins.ok && ins.data.configured === true && ins.data.slots[0].name === 'STIMPAK' && ins.data.slots[1].count === 60);

const before = fs.readFileSync(path.join(dir, 'project.json'), 'utf8');
t('edit refuses an invalid inventory and leaves the file alone', D.run('inventory_edit', { dir, slots: [{ item: 'nope', count: 1 }] }).ok === false && fs.readFileSync(path.join(dir, 'project.json'), 'utf8') === before);
t('edit needs slots', D.run('inventory_edit', { dir }).ok === false);
writeProject({ format: 'notareal.project/1', platform: 'nds', title: 'Star Rush', arcade: { mode: 'sandbox3d', cfg: {} } });
t('edit refuses a game type without an inventory', D.run('inventory_edit', { dir, slots: [{ item: 'stim', count: 1 }] }).ok === false);
t('inspect explains a project with no inventory file', D.run('inventory_inspect', { dir: fs.mkdtempSync(path.join(os.tmpdir(), 'nr-empty-')) }).ok === false);

fs.rmSync(dir, { recursive: true, force: true });

/* the engine source must read what the block writes */
const mainc = fs.readFileSync(__dirname + '/../engine/world3d/source/main.c', 'utf8'), invh = fs.readFileSync(__dirname + '/../engine/world3d/source/inv.h', 'utf8');
t('engine parses the INVT section', /memcmp\(h->sec\[i\]\.id, "INVT", 4\)/.test(mainc) && /inv_read_section/.test(mainc));
t('engine uses the shared inventory core', /#include "inv.h"/.test(mainc) && /inv_use\(/.test(mainc) && /inv_pack\(/.test(mainc));
t('engine saves next to the ROM', /strcpy\(dot, "\.sav"\)/.test(mainc) && /fatInitDefault\(\)/.test(mainc));
t('the item record is the 12 bytes the packer writes', /char name\[INV_NAME\]; uint8_t kind, amount;/.test(invh) && invh.includes('#define INV_NAME 10'));

console.log(`inventory DS: ${ok} passed, ${bad} failed`); process.exit(bad ? 1 : 0);
