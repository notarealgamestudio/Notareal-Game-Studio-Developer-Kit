/* 3D sprite builder: draw a skeleton with the mouse, give each chain a movement, then build the body block by block.
   The model is saved in the project (P.sprite3d) and can be assigned to the hero or to enemies in the 3D engines.
   Everything here is data and on-screen controls; no code is needed to make or use a character. */

const SPR3D = { view: 'front', sel: 'hips', block: '', demo: 'walk', orbit: .42, bone: 'chest', drawBone: false, newKind: 'arm' };

function spr3dModels() {
    P.sprite3d = P.sprite3d || { models: [] };
    const D = P.sprite3d;
    if (!Array.isArray(D.models)) D.models = [];
    if (!D.models.length) D.models.push(NRSprite3D.defaultModel('biped', 'Hero', 'model_hero'));
    if (!D.models.some(m => m.id === D.active)) D.active = D.models[0].id;
    return D;
}
function spr3dModel() { const D = spr3dModels(); return D.models.find(m => m.id === D.active) || D.models[0]; }
function spr3dNewId() { return 'model_' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5); }
function spr3dHex(c) { return '#' + (c || [0, 0, 0]).map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join(''); }
function spr3dRgb(h) { return [1, 3, 5].map(i => parseInt(String(h || '#000000').slice(i, i + 2), 16) || 0); }
function spr3dNum(label, value, onchange, o) {
    o = o || {};
    return el('label', { style: 'white-space:nowrap' }, label + ' ', el('input', { type: 'number', step: o.step || .01, min: o.min == null ? -9 : o.min, max: o.max == null ? 9 : o.max, value: value, style: 'width:' + (o.w || 62) + 'px', onchange: e => onchange(+e.target.value) }));
}
function spr3dEnemyIds() {
    try { const S = NRArcade && NRArcade.NRSandbox; return S && S.ENEMY_IDS ? S.ENEMY_IDS.slice() : []; } catch (e) { return []; }
}
function spr3dTargetName(target) {
    if (target === 'hero') return 'main character (hero)';
    if (target === 'both') return 'hero and all enemies';
    if (/^enemy:/.test(target)) return target.slice(6) + ' enemies';
    return 'all enemies';
}
function spr3dApplyNow(m) {
    const r = NRSprite3D.assign(P, m, m.target || 'hero');
    if (!r.ok) { notify(r.why); return false; }
    dirty = true;
    const usedAs = r.where === 'hero' ? 'the main character' : r.where === 'hero and enemies' ? 'the main character and all enemies' : r.where === 'all enemies' ? 'all enemies' : 'the ' + r.where;
    notify('The model "' + m.name + '" is now used for ' + usedAs + ' in this project’s 3D game. The browser / PC build draws it; the prebuilt DS / N64 / PSX ROMs only carry the data sections their engines already read, so they need a rebuilt console engine to draw a custom skeleton.');
    return true;
}

function sprite3dTab(main) {
    if (!P) return;
    const D = spr3dModels(), m = spr3dModel();
    const box = el('div', { class: 'pane' });
    main.append(box);
    if (!m.joints.length) { const d = NRSprite3D.defaultModel('biped', m.name || 'Hero', m.id); Object.assign(m, d); }
    const isObj = NRSprite3D.isObject(m), wi = NRSprite3D.modeInfo(P), canPlace = wi.objects;
    let selectedId = SPR3D.sel && NRSprite3D.joint(m, SPR3D.sel) ? SPR3D.sel : (m.joints[0] || {}).id;
    let selectedBlock = m.blocks.some(b => b.id === SPR3D.block) ? SPR3D.block : '';

    /* ---------------------------------------------------------------- header and model picker */
    const modelKindLabel = x => x.name + '  ·  ' + (NRSprite3D.isObject(x) ? ('object · ' + (x.object || x.template)) : x.template);
    const modelSel = el('select', { onchange: e => { D.active = e.target.value; SPR3D.sel = null; SPR3D.block = ''; dirty = true; renderAll(); } },
        ...D.models.map(x => { const op = el('option', { value: x.id }, modelKindLabel(x)); if (x.id === m.id) op.selected = true; return op; }));
    const nameInput = el('input', { value: m.name || 'Model', maxlength: 28, style: 'width:150px', onchange: e => { m.name = e.target.value.slice(0, 28) || 'Model'; dirty = true; modelSel.options[modelSel.selectedIndex].textContent = modelKindLabel(m); updateStatus(); } });
    const templateSel = isObj ? null : el('select', {}, ...NRSprite3D.TEMPLATE_IDS.map(id => { const T = NRSprite3D.template(id), op = el('option', { value: id }, T.name); if (m.template === id) op.selected = true; return op; }));
    const objectSel = isObj ? el('select', { title: 'The block shape this object was started from' }, ...NRSprite3D.OBJECT_IDS.map(id => { const T = NRSprite3D.objectInfo(id), op = el('option', { value: id }, T.name); if ((m.object || m.template) === id) op.selected = true; return op; })) : null;
    const newObjKind = el('select', { title: 'The shape a new object starts from' }, ...NRSprite3D.OBJECT_IDS.map(id => { const T = NRSprite3D.objectInfo(id), op = el('option', { value: id }, T.name); return op; }));
    const newObjBtn = el('button', { class: 'alt mini', title: 'Make a new world object (crate, tree, lamp, sign...) out of blocks: place it in a 3D platformer or side-scroller map', onclick: () => {
        const nm = NRSprite3D.defaultObject(newObjKind.value, NRSprite3D.objectInfo(newObjKind.value).name, spr3dNewId());
        D.models.push(nm); D.active = nm.id; SPR3D.sel = null; SPR3D.block = ''; dirty = true; renderAll();
    } }, '＋ Object');
    /* only the targets this game type really draws from a model: the store wears a hero but its customers and thieves
       keep their own look, so it is not offered an enemy model it would ignore */
    const targetList = [['hero', 'Main character (hero)']];
    if (wi.enemies) targetList.push(['both', 'Hero and all enemies'], ['enemy', 'All enemies']);
    const targetSel = el('select', { onchange: e => { m.target = e.target.value; dirty = true; } },
        ...targetList.map(([v, n]) => { const op = el('option', { value: v }, n); if (m.target === v) op.selected = true; return op; }),
        ...(wi.enemies ? spr3dEnemyIds().map(id => { const op = el('option', { value: 'enemy:' + id }, 'Only ' + id + ' enemies'); if (m.target === 'enemy:' + id) op.selected = true; return op; }) : []));
    if (![...targetSel.options].some(o => o.value === m.target)) targetSel.value = 'hero';
    const useBtn = el('button', { class: 'go', onclick: () => { m.target = targetSel.value; if (spr3dApplyNow(m)) renderAll(); } }, '➜ Use in this 3D game');
    const placeYaw = el('input', { type: 'number', min: 0, max: 359, step: 15, value: 0, style: 'width:58px', title: 'Which way it faces in the 3D world (degrees)' });
    const placeScale = el('input', { type: 'number', min: .2, max: 4, step: .1, value: 1, style: 'width:58px', title: 'How big it is in the 3D world' });
    const placeBtn = canPlace ? el('button', { class: 'go', title: 'Put this character or object into the 3D map next to the spawn', onclick: () => {
        if (!P) return;
        const threeD = !!P.level3d || !!(P.arcade && /3d/i.test(String(P.arcade.mode || '')));
        if (!threeD) return notify('This project has no 3D world yet. Pick a 3D game type on the Minigames tab first, then place the model.');
        const r = NRSprite3D.placeInLevel(P, m, { yaw: (+placeYaw.value || 0) * Math.PI / 180, scale: Math.max(.2, Math.min(4, +placeScale.value || 1)) });
        if (!r.ok) return notify(r.why);
        dirty = true;
        notify('Placed “' + m.name + '” in the 3D world at ' + r.object.x + ', ' + r.object.z + '. Open the Level / content builder to move, turn or resize it, or press ▶ Test the 3D world to walk around it.');
    } }, '➕ Place in the 3D world') : null;
    /* this game type builds a world of its own, so the button would promise something that never appears: say what a
       built model really does here, and where objects are drawn instead */
    const placeNote = canPlace ? null : el('p', { class: 'hint' },
        (isObj ? 'This object can’t be placed: this project plays ' : 'Objects can’t be placed: this project plays ')
        + wi.about + ', which builds a world of its own and never draws the 3D map, so a placed object would not appear in the game.'
        + (wi.chars ? ' A built character still works here as ' + wi.chars + '.' : '')
        + ' Objects are drawn in the 3D platformer and the 3D side-scroller: switch to one of those game types on the Minigames tab to place them here, or use the Built model tool in the Level / content builder of such a project.');
    const exportBtn = el('button', { class: 'alt', onclick: () => download((m.name || 'sprite3d').replace(/\W+/g, '_') + '.sprite3d.json', NRSprite3D.serialize(m, true), 'application/json') }, '⬇ Export model JSON');
    const importBtn = el('button', { class: 'alt', onclick: async () => {
        const f = await pickFile('.json,application/json'); if (!f) return;
        try {
            const nm = NRSprite3D.parse(await f.text());
            const v = NRSprite3D.validate(nm); if (!v.ok) throw new Error(v.issues[0]);
            nm.id = spr3dNewId(); nm.name = nm.name || f.name.replace(/\.json$/i, ''); D.models.push(nm); D.active = nm.id; dirty = true; renderAll();
            notify('Imported "' + nm.name + '" with ' + nm.blocks.length + ' blocks. It is ready to use or edit.');
        } catch (e) { notify('Could not import that model: ' + e.message); }
    } }, '⬆ Import model JSON');

    box.append(el('h2', {}, '🧱 3D sprite builder'),
        el('p', { class: 'hint' }, 'Build the characters and the objects a 3D world is made of. A character is a skeleton you draw with your mouse: choose Front or Side, drag any joint, give each chain a limb movement, then add blocks straight onto a bone. An object is the same block model on one base joint — pick a crate, barrel, chest, tree, rock, street lamp, sign board, fence panel or torch and reshape it. The right-hand preview is the actual 3D engine renderer, not a picture. A character can be the main character or the enemies of the 3D game types that draw characters from a model. A model (character or object) can be placed in a 3D map, and that map is drawn by the 3D platformer and the 3D side-scroller; the warfare, RPG and store engines build a world of their own. Everything saves in the project and exports as JSON.'),
        el('div', { class: 'row wrap', style: 'align-items:center;gap:8px;border-bottom:1px solid #3a3a46;padding-bottom:8px;margin-bottom:10px' },
            el('b', {}, 'Model '), modelSel, el('button', { class: 'alt mini', title: 'Make a new character from the selected skeleton', onclick: () => { const nm = NRSprite3D.defaultModel('biped', 'New character', spr3dNewId()); D.models.push(nm); D.active = nm.id; dirty = true; renderAll(); } }, '＋ Character'),
            el('button', { class: 'alt mini', title: 'Copy this model, including its blocks and movements', onclick: () => { const nm = NRSprite3D.clone(m); nm.id = spr3dNewId(); nm.name = (m.name || 'Model') + ' copy'; D.models.push(nm); D.active = nm.id; dirty = true; renderAll(); } }, '⧉ Clone'),
            el('button', { class: 'mini alt', title: 'Delete this model from the project', onclick: () => { if (D.models.length < 2) return notify('Keep at least one model in the project.'); if (!confirm('Delete "' + m.name + '" and its blocks?')) return; D.models = D.models.filter(x => x.id !== m.id); D.active = D.models[0].id; dirty = true; renderAll(); } }, '✕ Delete'),
            el('span', { class: 'hint' }, 'Name '), nameInput,
            isObj ? el('span', {}, el('span', { class: 'hint' }, 'Object shape '), objectSel) : el('span', {}, el('span', { class: 'hint' }, 'Skeleton '), templateSel),
            el('span', { class: 'hint' }, 'Make an object '), newObjKind, newObjBtn),
        el('div', { class: 'row wrap', style: 'align-items:center;gap:8px' },
            isObj ? (canPlace ? el('span', { class: 'hint' }, 'Place it: facing ') : '') : el('span', { class: 'hint' }, 'Use as '), isObj ? '' : targetSel, isObj ? '' : useBtn,
            isObj && canPlace ? placeYaw : '', isObj && canPlace ? el('span', { class: 'hint' }, 'size ') : '', isObj && canPlace ? placeScale : '', placeBtn || '', exportBtn, importBtn,
            typeof playWorld3D === 'function' ? el('button', { class: 'alt', onclick: () => playWorld3D() }, '▶ Test the 3D world') : ''),
        placeNote || '');

    /* ---------------------------------------------------------------- skeleton and 3D preview */
    const skel = el('canvas', { width: 460, height: 460, style: 'width:100%;max-width:460px;display:block;background:#151821;border:1px solid #3a3a46;border-radius:8px;cursor:grab;touch-action:none' });
    const preview = el('canvas', { width: 480, height: 360, style: 'width:100%;max-width:480px;display:block;background:#10131b;border:1px solid #3a3a46;border-radius:8px;cursor:grab;touch-action:none' });
    const status = el('p', { class: 'hint' }, '');
    const controls = el('div', { class: 'row wrap', style: 'gap:4px;align-items:center;margin:4px 0' });
    const frontBtn = el('button', { class: 'mini', onclick: () => { SPR3D.view = 'front'; drawSkel(); } }, 'Front');
    const sideBtn = el('button', { class: 'mini alt', onclick: () => { SPR3D.view = 'side'; drawSkel(); } }, 'Side');
    const newKindSel = el('select', { title: 'What the new bone does', style: 'max-width:78px' }, ...['arm', 'leg', 'wing', 'tail', 'body', 'head'].map(k => { const o = el('option', { value: k }, k); if (SPR3D.newKind === k) o.selected = true; return o; }));
    newKindSel.onchange = () => { SPR3D.newKind = newKindSel.value; };
    const drawBoneBtn = el('button', { class: 'mini alt', title: 'Click a joint, then drag out to draw a new bone', onclick: () => { SPR3D.drawBone = !SPR3D.drawBone; drawBoneBtn.classList.toggle('on', SPR3D.drawBone); skel.style.cursor = SPR3D.drawBone ? 'crosshair' : 'grab'; } }, '✏ Draw bone');
    const addJointBtn = el('button', { class: 'mini alt', title: 'Add a new joint branching off the selected joint', onclick: () => {
        const parent = NRSprite3D.joint(m, selectedId); if (!parent) return;
        const j = NRSprite3D.addJoint(m, selectedId, { x: parent.x + .18, y: parent.y - .18, z: parent.z, name: 'New ' + SPR3D.newKind, kind: SPR3D.newKind, side: 1 });
        selectedId = j.id; SPR3D.sel = j.id; dirty = true; drawSkel(); refreshLimbs(); refreshBones(); updateStatus();
    } }, '＋ Joint');
    const delJointBtn = el('button', { class: 'mini alt', title: 'Delete the selected joint, its children and their blocks', onclick: () => {
        if (!NRSprite3D.joint(m, selectedId)) return;
        if (!NRSprite3D.joint(m, selectedId).parent) return notify('The root joint cannot be deleted. Delete a joint below it instead.');
        if (m.joints.length < 2) return notify('The skeleton needs at least one joint.');
        if (!confirm('Delete the selected joint, everything below it and the blocks attached to them?')) return;
        NRSprite3D.removeJoint(m, selectedId);
        selectedId = (m.joints[0] || {}).id; SPR3D.sel = selectedId; SPR3D.block = ''; selectedBlock = ''; dirty = true; drawSkel(); refreshLimbs(); refreshBones(); refreshBlockList(); updateStatus();
    } }, '✕ Joint');
    if (isObj) controls.append(frontBtn, sideBtn, el('span', { class: 'hint' }, 'An object has one base joint and stands still: use the Front and Side views to check its shape, and the block buttons below to build it.'));
    else controls.append(frontBtn, sideBtn, drawBoneBtn, newKindSel, addJointBtn, delJointBtn,
        el('span', { class: 'hint', style: 'margin-left:6px' }, 'Preview:'),
        ...['idle', 'walk', 'run', 'jump', 'attack', 'wave', 'clip'].map(mode => el('button', { class: 'mini alt spr3d-demo', 'data-mode': mode, onclick: () => { SPR3D.demo = mode; [...controls.querySelectorAll('.spr3d-demo')].forEach(b => b.classList.toggle('on', b.dataset.mode === mode)); drawPreview(); } }, mode[0].toUpperCase() + mode.slice(1))));
    controls.querySelectorAll('.spr3d-demo').forEach(b => b.classList.toggle('on', b.dataset.mode === SPR3D.demo));
    const previewHint = el('p', { class: 'hint' }, 'Drag the 3D preview to orbit. The camera keeps the character on the ground; the grey line is the skeleton in the chosen view.');
    box.append(el('div', { class: 'row wrap', style: 'align-items:flex-start;gap:14px;margin-top:8px' },
        el('div', { style: 'flex:1 1 420px;min-width:280px' }, el('h3', {}, isObj ? '1 · Block out the object' : '1 · Draw the skeleton'), controls, skel,
            el('p', { class: 'hint' }, isObj ? 'The boxes are this object’s blocks seen from the front or the side. Add, resize, recolour and delete them in step 3; every block stays editable and is saved with the project.' : 'Front view drags left/right and up/down. Side view drags depth and up/down. Each joint is a hinge; moving one changes the rest of its bone, never the blocks you already added.')),
        el('div', { style: 'flex:1 1 420px;min-width:280px' }, el('h3', {}, 'Live 3D preview'), preview, previewHint, status)));

    /* ---------------------------------------------------------------- movement panel */
    const limbBox = el('div', {});
    function refreshLimbs() {
        limbBox.innerHTML = '';
        if (!m.chains.length) { limbBox.append(el('p', { class: 'hint' }, 'This skeleton has no movement chains. Add a joint to make one.')); return; }
        for (const c of m.chains) {
            const l = m.limbs[c.id] = Object.assign({ motion: 'auto', amp: 1, speed: 1 }, m.limbs[c.id] || {});
            const motionSel = el('select', { onchange: e => { NRSprite3D.setMotion(m, c.id, e.target.value); dirty = true; drawPreview(); } },
                ...NRSprite3D.MOTIONS.map(x => { const o = el('option', { value: x.id, title: x.about }, x.name); if ((l.motion || 'auto') === x.id) o.selected = true; return o; }));
            const amp = el('input', { type: 'range', min: .2, max: 2, step: .05, value: l.amp == null ? 1 : l.amp, style: 'width:100px', oninput: e => { l.amp = +e.target.value; dirty = true; drawPreview(); } });
            const spd = el('input', { type: 'range', min: .3, max: 2.5, step: .05, value: l.speed == null ? 1 : l.speed, style: 'width:90px', oninput: e => { l.speed = +e.target.value; dirty = true; drawPreview(); } });
            limbBox.append(el('div', { class: 'row wrap', style: 'align-items:center;gap:6px;border-top:1px solid #2c2f3a;padding:3px 0' },
                el('b', { style: 'min-width:100px' }, c.name), el('span', { class: 'hint' }, c.kind), motionSel,
                el('span', { class: 'hint' }, 'amount'), amp, el('span', { class: 'hint' }, 'speed'), spd));
        }
    }
    if (!isObj) box.append(el('h3', {}, '2 · Limb movement'), el('p', { class: 'hint' }, 'Each chain can move differently: one arm can wave while the other punches, the legs can walk, and the tail can swish. “Auto” uses idle when standing and a walk or run when the game moves the character.'), limbBox);

    /* ---------------------------------------------------------------- block builder */
    const boneSel = el('select', { onchange: e => { SPR3D.bone = e.target.value; selectedId = e.target.value; SPR3D.sel = e.target.value; fillBlockForm(); drawSkel(); } });
    const blockName = el('input', { value: 'Block', maxlength: 28, style: 'width:120px' });
    const blockColor = el('input', { type: 'color', value: '#3e78c4', style: 'width:38px;height:26px;padding:0' });
    const sizeX = el('input', { type: 'number', step: .01, min: .01, max: 3, value: .12, style: 'width:62px' });
    const sizeY = el('input', { type: 'number', step: .01, min: .01, max: 3, value: .12, style: 'width:62px' });
    const sizeZ = el('input', { type: 'number', step: .01, min: .01, max: 3, value: .12, style: 'width:62px' });
    const posX = el('input', { type: 'number', step: .01, min: -5, max: 5, value: 0, style: 'width:62px' });
    const posY = el('input', { type: 'number', step: .01, min: -1, max: 5, value: 1, style: 'width:62px' });
    const posZ = el('input', { type: 'number', step: .01, min: -5, max: 5, value: 0, style: 'width:62px' });
    const blockAlign = el('input', { type: 'checkbox' });
    const blockList = el('div', { style: 'max-height:240px;overflow:auto;border-top:1px solid #2c2f3a;margin-top:6px' });

    function fillBoneSelect() {
        boneSel.innerHTML = '';
        for (const b of NRSprite3D.bones(m)) {
            const op = el('option', { value: b.id }, b.name + '  ·  ' + NRSprite3D.boneName(m, b.a) + ' → ' + b.name);
            if (b.id === (SPR3D.bone || selectedId)) op.selected = true;
            boneSel.append(op);
        }
        if (!NRSprite3D.bones(m).length && m.joints[0]) {
            const root = m.joints[0], op = el('option', { value: root.id }, root.name + '  ·  base of the object');
            if ((SPR3D.bone || root.id) === root.id) op.selected = true;
            boneSel.append(op);
        }
        if (!NRSprite3D.joint(m, SPR3D.bone) || !NRSprite3D.joint(m, SPR3D.bone).parent) {
            const first = NRSprite3D.bones(m)[0]; SPR3D.bone = first ? first.id : (m.joints[0] || {}).id;
        }
        boneSel.value = SPR3D.bone;
    }
    function fillBlockForm() {
        const b = m.blocks.find(q => q.id === selectedBlock);
        if (!b) {
            const j = NRSprite3D.joint(m, SPR3D.bone) || m.joints[0];
            blockName.value = 'Block'; sizeX.value = .12; sizeY.value = .12; sizeZ.value = .12;
            posX.value = j ? (+j.x).toFixed(2) : 0; posY.value = j ? (+j.y).toFixed(2) : 1; posZ.value = j ? (+j.z).toFixed(2) : 0;
            blockColor.value = '#3e78c4'; blockAlign.checked = false; return;
        }
        blockName.value = b.name || 'Block'; sizeX.value = b.size[0]; sizeY.value = b.size[1]; sizeZ.value = b.size[2];
        posX.value = b.pos[0]; posY.value = b.pos[1]; posZ.value = b.pos[2]; blockColor.value = spr3dHex(b.color); blockAlign.checked = !!b.align;
        SPR3D.bone = b.bone; boneSel.value = b.bone;
    }
    function readBlock() {
        const j = NRSprite3D.joint(m, boneSel.value) || m.joints[0];
        return { bone: boneSel.value, name: blockName.value.slice(0, 28) || 'Block', color: spr3dRgb(blockColor.value), size: [Math.max(.005, +sizeX.value || .01), Math.max(.005, +sizeY.value || .01), Math.max(.005, +sizeZ.value || .01)], pos: [+posX.value || 0, +posY.value || 0, +posZ.value || 0], align: blockAlign.checked, joint: j };
    }
    function selectedBlockObj() { return m.blocks.find(b => b.id === selectedBlock) || null; }
    function refreshBlockList() {
        blockList.innerHTML = '';
        if (!m.blocks.length) { blockList.append(el('p', { class: 'hint' }, 'No blocks yet. Pick a bone, set a size and press “Add block”.')); return; }
        for (const b of m.blocks) {
            const on = b.id === selectedBlock;
            blockList.append(el('button', { class: 'mini ' + (on ? 'go' : 'alt'), style: 'display:flex;align-items:center;gap:6px;width:100%;text-align:left;margin:1px 0', onclick: () => { selectedBlock = b.id; SPR3D.block = b.id; SPR3D.bone = b.bone; selectedId = b.bone; SPR3D.sel = b.bone; fillBlockForm(); drawSkel(); refreshBlockList(); } },
                el('span', { style: 'display:inline-block;width:12px;height:12px;background:' + spr3dHex(b.color) + ';border:1px solid #000;border-radius:2px' }), b.name || 'Block', el('span', { class: 'hint' }, '· ' + (NRSprite3D.boneName(m, b.bone) || b.bone) + ' · ' + b.size.map(v => (+v).toFixed(2)).join('×'))));
        }
    }
    function statusUpdate() {
        const v = NRSprite3D.validate(m), b = NRSprite3D.bounds(m);
        status.textContent = isObj ? ('Object · ' + m.blocks.length + ' blocks · ' + (v.ok ? 'valid model' : '⚠ ' + v.issues[0]) + ' · ' + b.width.toFixed(2) + ' × ' + b.height.toFixed(2) + ' × ' + b.depth.toFixed(2) + ' m.') : (m.joints.length + ' joints · ' + m.chains.length + ' movement chains · ' + m.blocks.length + ' blocks · ' + (v.ok ? 'valid model' : '⚠ ' + v.issues[0]) + ' · height ' + b.height.toFixed(2) + ' m.');
    }
    const refreshBones = fillBoneSelect, updateStatus = statusUpdate;

    const originBtn = el('button', { class: 'alt mini', title: 'Put the block at the selected joint', onclick: () => { const j = NRSprite3D.joint(m, boneSel.value); if (!j) return; posX.value = j.x; posY.value = j.y; posZ.value = j.z; } }, 'Centre on joint');
    const addBlock = el('button', { class: 'go', onclick: () => {
        const r = readBlock();
        const b = NRSprite3D.addBlock(m, r.bone, { pos: r.pos, size: r.size, color: r.color, name: r.name, align: r.align });
        selectedBlock = b.id; SPR3D.block = b.id; SPR3D.bone = b.bone; SPR3D.sel = b.bone; selectedId = b.bone; dirty = true; fillBlockForm(); refreshBlockList(); drawSkel(); statusUpdate();
    } }, '＋ Add block');
    const updateBlock = el('button', { class: 'alt', onclick: () => {
        const b = selectedBlockObj(); if (!b) return notify('Select a block in the list first.');
        const r = readBlock(); if (r.bone !== b.bone) { /* moving between bones: keep the world position */ }
        b.bone = r.bone; b.pos = r.pos; b.size = r.size; b.color = r.color; b.name = r.name; b.align = r.align; dirty = true; refreshBlockList(); drawSkel(); statusUpdate();
    } }, 'Update selected');
    const deleteBlock = el('button', { class: 'alt', onclick: () => {
        const b = selectedBlockObj(); if (!b) return notify('Select a block in the list first.');
        NRSprite3D.removeBlock(m, b.id); selectedBlock = ''; SPR3D.block = ''; dirty = true; refreshBlockList(); fillBlockForm(); drawSkel(); statusUpdate();
    } }, 'Delete selected');
    const mirrorBlock = el('button', { class: 'alt', title: 'Add the same block on the opposite arm / leg, mirrored', onclick: () => {
        const r = readBlock(), j = r.joint; if (!j) return;
        const mateId = /FL$/.test(j.id) ? j.id.replace(/FL$/, 'FR') : /FR$/.test(j.id) ? j.id.replace(/FR$/, 'FL') : /BL$/.test(j.id) ? j.id.replace(/BL$/, 'BR') : /BR$/.test(j.id) ? j.id.replace(/BR$/, 'BL') : /L$/.test(j.id) ? j.id.replace(/L$/, 'R') : /R$/.test(j.id) ? j.id.replace(/R$/, 'L') : j.id;
        const mate = NRSprite3D.joint(m, mateId); if (!mate || mate.id === j.id) return notify('No opposite bone found for ' + j.name + '.');
        const b = NRSprite3D.addBlock(m, mate.id, { pos: [mate.x - (r.pos[0] - j.x), mate.y + (r.pos[1] - j.y), mate.z + (r.pos[2] - j.z)], size: r.size, color: r.color, name: r.name + ' R', align: r.align });
        selectedBlock = b.id; SPR3D.block = b.id; SPR3D.bone = b.bone; dirty = true; fillBlockForm(); refreshBlockList(); drawSkel(); statusUpdate();
    } }, 'Mirror to other side');
    const partRow = el('div', { class: 'row wrap', style: 'gap:3px;margin:4px 0' }, el('span', { class: 'hint' }, 'Quick blocks:'),
        ...NRSprite3D.PARTS.map(part => el('button', { class: 'mini alt', title: part.name + ' — ' + part.size.join('×'), onclick: () => {
            sizeX.value = part.size[0]; sizeY.value = part.size[1]; sizeZ.value = part.size[2]; blockName.value = part.name;
            const j = NRSprite3D.joint(m, boneSel.value); if (j) { posX.value = j.x; posY.value = j.y; posZ.value = j.z; }
        } }, part.name)));
    const swatchRow = el('div', { class: 'row wrap', style: 'gap:3px;margin:4px 0' }, el('span', { class: 'hint' }, 'Palette:'),
        ...NRSprite3D.PALETTE.map(p => el('button', { class: 'mini alt', title: p.name, style: 'padding:2px 4px', onclick: () => { blockColor.value = spr3dHex(p.color); } }, el('span', { style: 'display:inline-block;width:14px;height:14px;background:' + spr3dHex(p.color) + ';border-radius:2px' }))));

    box.append(el('h3', {}, '3 · Build the body block by block'), el('p', { class: 'hint' }, 'Pick the bone the block hangs from, choose a size and colour, then add it. The block moves with that joint in every pose. A mirrored pair makes arms and legs fast; the selected block stays editable below.'),
        el('div', { class: 'row wrap', style: 'align-items:center;gap:6px' }, el('b', {}, 'Bone '), boneSel, el('span', { class: 'hint' }, 'Name'), blockName, el('span', { class: 'hint' }, 'Colour'), blockColor),
        el('div', { class: 'row wrap', style: 'align-items:center;gap:6px;margin-top:4px' }, el('span', { class: 'hint' }, 'Size W H D'), sizeX, sizeY, sizeZ, el('span', { class: 'hint' }, 'Position X Y Z'), posX, posY, posZ, originBtn, el('label', { class: 'hint', title: 'Turn the block so its height follows the bone' }, blockAlign, ' follow bone')),
        partRow, swatchRow,
        el('div', { class: 'row wrap', style: 'gap:5px' }, addBlock, updateBlock, mirrorBlock, deleteBlock,
            el('button', { class: 'alt', onclick: () => { if (!m.blocks.length) return; if (!confirm('Remove every block and leave just the skeleton?')) return; m.blocks = []; selectedBlock = ''; SPR3D.block = ''; dirty = true; refreshBlockList(); drawSkel(); statusUpdate(); } }, 'Clear body')),
        blockList);

    /* ---------------------------------------------------------------- skeleton drawing / mouse joints */
    const SKIN = { body: '#ffd23c', head: '#ff9a6a', arm: '#65b8ff', leg: '#83e37d', wing: '#b892ff', tail: '#ff88c8' };
    function chainOf(jointId) { return m.chains.find(c => c.joints.includes(jointId)); }
    function viewMetrics() {
        const b = NRSprite3D.bounds(m), span = Math.max(b.width, b.depth, b.height, .6), pad = 34;
        const s = Math.min((skel.width - pad * 2) / Math.max(.4, span), (skel.height - pad * 2) / Math.max(.4, b.height + .2));
        const cx = (b.min[0] + b.max[0]) / 2, cz = (b.min[2] + b.max[2]) / 2;
        const groundY = skel.height - pad - (b.min[1] < 0 ? -b.min[1] * s : 0);
        return { s, cx, cz, groundY, pad, b };
    }
    function toScreen(j) {
        const v = viewMetrics(), front = SPR3D.view === 'front';
        return [skel.width / 2 + ((front ? j.x : j.z) - (front ? v.cx : v.cz)) * v.s, v.groundY - (j.y - Math.min(0, v.b.min[1])) * v.s];
    }
    function fromScreen(px, py) {
        const v = viewMetrics(), front = SPR3D.view === 'front';
        return { a: (px - skel.width / 2) / v.s + (front ? v.cx : v.cz), y: (v.groundY - py) / v.s + Math.min(0, v.b.min[1]) };
    }
    function drawSkel() {
        const g = skel.getContext('2d'), v = viewMetrics(), front = SPR3D.view === 'front';
        g.clearRect(0, 0, skel.width, skel.height); g.fillStyle = '#151821'; g.fillRect(0, 0, skel.width, skel.height);
        /* grid */
        g.strokeStyle = 'rgba(255,255,255,.045)'; g.lineWidth = 1;
        for (let i = 0; i < 8; i++) { const y = v.groundY - i * v.s * .25; g.beginPath(); g.moveTo(0, y); g.lineTo(skel.width, y); g.stroke(); }
        g.strokeStyle = '#68748c'; g.beginPath(); g.moveTo(0, v.groundY); g.lineTo(skel.width, v.groundY); g.stroke();
        g.fillStyle = '#68748c'; g.font = '10px monospace'; g.fillText(front ? 'front · x / y' : 'side · z / y', 8, 14);
        /* block footprints behind the skeleton */
        for (const b of m.blocks) {
            const j = NRSprite3D.joint(m, b.bone); if (!j) continue;
            const c = toScreen({ x: b.pos[0], y: b.pos[1], z: b.pos[2] });
            const w = (front ? b.size[0] : b.size[2]) * v.s, h = b.size[1] * v.s;
            g.fillStyle = 'rgba(' + b.color[0] + ',' + b.color[1] + ',' + b.color[2] + ',.24)';
            g.strokeStyle = 'rgba(' + b.color[0] + ',' + b.color[1] + ',' + b.color[2] + ',.7)';
            g.fillRect(c[0] - w / 2, c[1] - h / 2, w, h); g.strokeRect(c[0] - w / 2, c[1] - h / 2, w, h);
        }
        /* bones */
        for (const j of m.joints) {
            if (!j.parent) continue; const p = NRSprite3D.joint(m, j.parent); if (!p) continue;
            const a = toScreen(p), b = toScreen(j), ch = chainOf(j.id), col = ch ? (SKIN[ch.kind] || '#cfd5e4') : '#cfd5e4';
            g.strokeStyle = col; g.globalAlpha = (selectedId === j.id || selectedId === p.id) ? 1 : .7;
            g.lineWidth = (selectedId === j.id) ? 5 : 3; g.beginPath(); g.moveTo(a[0], a[1]); g.lineTo(b[0], b[1]); g.stroke();
            g.globalAlpha = 1;
        }
        /* joints */
        for (const j of m.joints) {
            const p = toScreen(j), on = j.id === selectedId;
            g.beginPath(); g.arc(p[0], p[1], (j.r || .04) * v.s + (on ? 5 : 3), 0, Math.PI * 2);
            g.fillStyle = on ? '#ffd23c' : '#e9edf6'; g.fill(); g.strokeStyle = on ? '#fff' : '#293040'; g.lineWidth = 2; g.stroke();
            if (on) { g.fillStyle = '#ffd23c'; g.font = 'bold 11px monospace'; g.fillText(j.name, p[0] + 10, p[1] - 9); }
        }
        /* preview of a bone being drawn */
        if (ghost) { const p = toScreen(NRSprite3D.joint(m, ghost.parent) || m.joints[0]); g.strokeStyle = '#ffd23c'; g.lineWidth = 2; g.setLineDash([5, 4]); g.beginPath(); g.moveTo(p[0], p[1]); g.lineTo(ghost.x, ghost.y); g.stroke(); g.setLineDash([]); g.beginPath(); g.arc(ghost.x, ghost.y, 5, 0, Math.PI * 2); g.fillStyle = '#ffd23c'; g.fill(); }
        g.fillStyle = '#9aa4b8'; g.font = '10px monospace'; g.fillText(SPR3D.drawBone ? 'draw: click a joint and drag a new bone' : 'drag a joint · ' + (SPR3D.view === 'front' ? 'side view for depth' : 'front view for width'), 8, skel.height - 8);
    }
    function nearestJoint(px, py) {
        let best = null, bd = 18;
        for (const j of m.joints) { const p = toScreen(j), d = Math.hypot(p[0] - px, p[1] - py); if (d < bd) { bd = d; best = j; } }
        return best;
    }
    let drag = null, ghost = null;
    const localPoint = e => { const r = skel.getBoundingClientRect(); return [(e.clientX - r.left) * skel.width / r.width, (e.clientY - r.top) * skel.height / r.height]; };
    skel.addEventListener('pointerdown', e => {
        const [px, py] = localPoint(e); const j = nearestJoint(px, py);
        if (SPR3D.drawBone) {
            const parent = j || NRSprite3D.joint(m, selectedId) || m.joints[0]; if (!parent) return;
            selectedId = parent.id; SPR3D.sel = parent.id; ghost = { parent: parent.id, x: px, y: py }; drag = { draw: true, parent: parent.id };
            skel.setPointerCapture(e.pointerId); drawSkel(); return;
        }
        if (!j) return;
        selectedId = j.id; SPR3D.sel = j.id; SPR3D.bone = j.parent ? j.id : SPR3D.bone; selectedBlock = ''; SPR3D.block = '';
        fillBoneSelect(); fillBlockForm(); refreshBlockList(); drawSkel(); skel.setPointerCapture(e.pointerId);
        drag = { id: j.id };
    });
    skel.addEventListener('pointermove', e => {
        if (!drag) return;
        const [px, py] = localPoint(e);
        if (drag.draw) { ghost = { parent: drag.parent, x: px, y: py }; drawSkel(); return; }
        const j = NRSprite3D.joint(m, drag.id); if (!j) return;
        const q = fromScreen(px, py), ox = j.x, oy = j.y, oz = j.z;
        if (SPR3D.view === 'front') j.x = Math.max(-3, Math.min(3, q.a)); else j.z = Math.max(-3, Math.min(3, q.a));
        j.y = Math.max(-.2, Math.min(4, q.y));
        /* blocks hang from the joint, so they travel with it instead of being left behind */
        const dx = j.x - ox, dy = j.y - oy, dz = j.z - oz;
        if (dx || dy || dz) for (const b of m.blocks) if (b.bone === j.id) b.pos = [b.pos[0] + dx, b.pos[1] + dy, b.pos[2] + dz];
        dirty = true; drawSkel(); statusUpdate();
    });
    function finishDrag(e, cancelled) {
        if (!drag) return;
        if (drag.draw) {
            const parent = NRSprite3D.joint(m, drag.parent), [px, py] = e ? localPoint(e) : [0, 0];
            if (parent && !cancelled && Math.hypot(px - toScreen(parent)[0], py - toScreen(parent)[1]) > 9) {
                const q = fromScreen(px, py), front = SPR3D.view === 'front';
                const j = NRSprite3D.addJoint(m, parent.id, { x: front ? q.a : parent.x, y: q.y, z: front ? parent.z : q.a, name: 'New ' + SPR3D.newKind, kind: SPR3D.newKind, side: parent.x < 0 ? -1 : 1 });
                selectedId = j.id; SPR3D.sel = j.id; SPR3D.bone = j.id; selectedBlock = ''; SPR3D.block = ''; dirty = true; fillBoneSelect(); refreshLimbs(); refreshBlockList(); fillBlockForm();
            }
        }
        drag = null; ghost = null; drawSkel(); drawPreview(); statusUpdate();
    }
    skel.addEventListener('pointerup', e => finishDrag(e, false)); skel.addEventListener('pointercancel', e => finishDrag(e, true)); skel.addEventListener('pointerleave', e => { if (drag && e.buttons === 0) finishDrag(e, false); });
    frontBtn.onclick = () => { SPR3D.view = 'front'; frontBtn.classList.add('on'); sideBtn.classList.remove('on'); drawSkel(); };
    sideBtn.onclick = () => { SPR3D.view = 'side'; sideBtn.classList.add('on'); frontBtn.classList.remove('on'); drawSkel(); };
    if (SPR3D.view === 'side') { sideBtn.classList.add('on'); frontBtn.classList.remove('on'); } else { frontBtn.classList.add('on'); sideBtn.classList.remove('on'); }
    if (templateSel) templateSel.onchange = () => {
        if (!confirm('Replace this model’s skeleton, movement chains and blocks with the ' + NRSprite3D.template(templateSel.value).name + ' template?')) { templateSel.value = m.template; return; }
        const d = NRSprite3D.defaultModel(templateSel.value, m.name, m.id);
        Object.assign(m, d); SPR3D.sel = (m.joints[0] || {}).id; selectedId = SPR3D.sel; selectedBlock = ''; SPR3D.block = ''; dirty = true; renderAll();
    };
    if (objectSel) objectSel.onchange = () => {
        const T = NRSprite3D.objectInfo(objectSel.value);
        if (!confirm('Replace this object’s blocks with the ' + T.name + ' shape?')) { objectSel.value = m.object || m.template; return; }
        const d = NRSprite3D.defaultObject(objectSel.value, m.name, m.id);
        m.joints = d.joints; m.chains = []; m.limbs = {}; m.blocks = d.blocks; m.object = d.object; m.template = d.template;
        m.kind = 'object'; m.role = 'object'; m.target = 'world'; m.height = d.height;
        selectedId = 'root'; SPR3D.sel = 'root'; selectedBlock = ''; SPR3D.block = ''; dirty = true; renderAll();
    };

    /* ---------------------------------------------------------------- 4 · face and body wrap (every 3D engine)
       The create-a-wrestler layout, on every character in every 3D game: a face texture and a body atlas. The art
       doctrine (kit/nrartstyle.js) makes them in the project console's technique; a picture you upload replaces
       either one. The head block wears the face and the torso wears the body in the live preview. */
    const wrapBox = isObj ? el('div', {}) : el('div', { class: 'row wrap', style: 'align-items:flex-start;gap:14px;margin-top:6px' });   /* objects have no face / body wrap */
    const wrapNote = el('p', { class: 'hint' }, '');
    const W = () => (typeof NRArtStyle === 'undefined' ? null : NRArtStyle);
    /* The style the wraps are drawn in: the character's own choice, else the project's art style, else the console
       the project exports to. A ROM export uses the console; the picker is for looking at the same character on
       another machine, and it is saved with the project. */
    function wrapConsole() { return (m.art && m.art.console) || (P && P.artStyle) || (P && P.console) || 'ds'; }
    m.art = m.art || {};
    function wrapRegen(which) {
        const A = W(); if (!A) return notify('The art doctrine is not loaded in this build.');
        const look = A.modelLook(m);                        // colours from the blocks, features from m.art
        if (which !== 'body') m.face = Object.assign({ src: A.dataURL(A.faceWrap(wrapConsole(), look)), console: wrapConsole(), look: look });
        if (which !== 'face') m.body = Object.assign({ src: A.dataURL(A.bodyWrap(wrapConsole(), look)), console: wrapConsole(), look: look });
        dirty = true; wrapRefresh(); NRSprite3D.loadTextures(m, () => drawPreview());
    }
    function artColour(key, label) {
        const cur = m.art[key];
        const hex = Array.isArray(cur) ? '#' + cur.map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join('') : '#c83c32';
        return el('label', {}, label + ' ', el('input', { type: 'color', value: hex, onchange: e => {
            const h = String(e.target.value).replace('#', '');
            m.art[key] = [0, 2, 4].map(i => parseInt(h.slice(i, i + 2), 16) || 0); dirty = true; wrapRegen();
        } }));
    }
    function artPick(key, label, names, fallback) {
        const cur = m.art[key] == null ? -1 : m.art[key] | 0;
        return el('label', {}, label + ' ', el('select', { onchange: e => { m.art[key] = +e.target.value; dirty = true; wrapRegen(); } },
            ...names.map((n, i) => { const o = el('option', { value: i }, n); if (cur === i) o.selected = true; return o; }),
            (() => { const o = el('option', { value: -1 }, '(' + fallback + ')'); if (cur < 0) o.selected = true; return o; })()));
    }
    function artOpts() {
        const A = W(); if (!A) return el('span', {});
        return el('div', { class: 'row wrap', style: 'gap:8px;align-items:center;margin:4px 0' },
            el('b', {}, 'Look: '),
            artPick('hairStyle', 'Hair', A.hairStyles(), 'from the name'),
            artPick('beard', 'Beard', A.beards(), 'none'),
            artPick('eyes', 'Eyes', A.eyeShapes(), 'from the name'),
            artPick('paint', 'Paint', A.paints(), 'none'),
            artPick('costume', 'Outfit', A.costumes(), 'from the name'),
            artColour('accent', 'Accent'),
            el('label', {}, el('input', { type: 'checkbox', checked: !!m.art.scar, onchange: e => { m.art.scar = e.target.checked; dirty = true; wrapRegen(); } }), ' Scar'),
            el('label', {}, el('input', { type: 'checkbox', checked: !!m.art.heel, onchange: e => { m.art.heel = e.target.checked; dirty = true; wrapRegen(); } }), ' Heel'));
    }
    function artStyleRow() {
        const A = W(); if (!A) return el('span', {});
        const con = wrapConsole(), opts = A.consoles();
        return el('label', {}, 'Console technique ', el('select', { onchange: e => { m.art.console = e.target.value === '' ? null : e.target.value; dirty = true; wrapRegen(); } },
            (() => { const o = el('option', { value: '' }, 'Project console'); if (!(m.art && m.art.console)) o.selected = true; return o; })(),
            ...opts.map(c => { const o = el('option', { value: c }, A.spec(c).name); if (con === c && m.art.console) o.selected = true; return o; })));
    }
    function wrapUpload(which) {
        const inp = el('input', { type: 'file', accept: 'image/png,image/*' });
        inp.onchange = () => { const f = inp.files && inp.files[0]; if (!f) return; const rd = new FileReader(); rd.onload = () => { m[which] = { src: String(rd.result), console: wrapConsole(), manual: true }; dirty = true; wrapRefresh(); NRSprite3D.loadTextures(m, () => drawPreview()); notify((which === 'face' ? 'Face' : 'Body') + ' wrap set from ' + f.name + '.'); }; rd.readAsDataURL(f); };
        inp.click();
    }
    function wrapRefresh() {
        if (isObj) return;
        wrapBox.innerHTML = '';
        [['face', 'Face wrap (head)', 96], ['body', 'Body wrap (torso, arms, legs)', 128]].forEach(([k, label, px]) => {
            const art = m[k];
            wrapBox.append(el('div', { style: 'min-width:150px' }, el('b', {}, label),
                art && art.src ? el('img', { src: art.src, style: 'display:block;width:' + px + 'px;image-rendering:pixelated;border:1px solid #3d3460;border-radius:4px;margin:4px 0;background:#111' }) : el('p', { class: 'hint' }, 'not made yet'),
                el('div', { class: 'row wrap' }, el('button', { class: 'mini alt', onclick: () => wrapRegen(k) }, '↻ Make new'), el('button', { class: 'mini alt', onclick: () => wrapUpload(k) }, '⬆ Upload'))));
        });
        const A = W(), spec = A && A.spec(wrapConsole());
        if (A) wrapBox.append(el('div', { style: 'flex-basis:100%' }, el('b', {}, '😀 Character look'), artOpts(), artStyleRow()));
        wrapNote.textContent = spec ? 'Made for the ' + spec.name + ': ' + spec.character.face.join('×') + ' face, ' + spec.character.body.join('×') + ' body, ' + spec.character.colours + ' colours, laid out like the wrestling games (eyes at 31.5/64 of the height, 11/64 apart, plain skin all around so the head has no seam). Every 3D engine draws this model with them.' : 'The art doctrine is not loaded here.';
    }
    if (!isObj) box.append(el('h3', {}, '4 · Face and body wrap (every 3D engine)'),
        el('p', { class: 'hint' }, 'Every 3D character carries the two textures the wrestling games use: a face for the head and a body atlas for the torso, arms and legs. The look controls below are what the face and body are drawn from — hair style, beard, eyes, paint, outfit, accent colour — and each is saved with the character. The console technique picker redraws the same character in another console’s art style; a ROM export remakes generated wraps in its own console’s technique, and an uploaded picture is never replaced. The live preview wears both.'),
        wrapBox, el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { const A = W(); if (!A) return; const r = A.ensureChars(P, wrapConsole()); dirty = true; wrapRefresh(); NRSprite3D.loadTextures(m, () => drawPreview()); notify(r.ok ? 'Face and body wraps made for ' + r.made.length + ' character(s).' : r.why); } }, '★ Make for every character'), el('button', { class: 'alt', onclick: () => { wrapRegen(); } }, '↻ Make for this character')), wrapNote);
    try { if (!isObj && W() && (!m.face || !m.body)) W().ensureChars(P, wrapConsole()); } catch (e) { }
    wrapRefresh();

    try { if (!isObj && typeof rigPanels === 'function' && window.NRVoxRig) rigPanels(m, box, () => drawPreview()); } catch (e) { console.error(e); }
    /* ---------------------------------------------------------------- 3D preview loop */
    let t = 0, last = 0, raf = 0;
    function drawPreview() {
        const g = preview.getContext('2d'); if (!g) return;
        const a = SPR3D.orbit, d = 3.4, R = NR3D.create(preview.width, preview.height); R.fx = true; R.sun = true;
        R.begin({ x: Math.sin(a) * d, y: 1.35, z: -Math.cos(a) * d, yaw: -a, pitch: -.11, fov: 1.08 }, { top: [42, 70, 116], bottom: [166, 196, 218], fog: [166, 196, 218], fogNear: 12, fogFar: 50, ambient: .5 });
        R.floor(-6, -6, 6, 6, 0, [72, 116, 82], [62, 104, 72], 1.5);
        const demo = SPR3D.demo;
        const actor = { x: 0, y: 0, z: 0, yaw: Math.PI + .18, style: { model: m }, t: t, phase: t * (demo === 'run' ? 6 : 4), speed: demo === 'walk' ? 2.2 : demo === 'run' ? 5 : 0, grounded: demo !== 'jump' };
        const opts = { model: m };
        const rc = (typeof RIG !== 'undefined' && RIG.clip && (m.clips || []).find(c => c.id === RIG.clip));
        if (rc && demo === 'clip') { opts.clip = rc.id; opts.t = (RIG.play ? t * 1000 % rc.ms : RIG.scrub) / 1000; }
        else if (demo === 'idle') opts.motion = 'idle'; else if (demo === 'walk') opts.motion = 'walk'; else if (demo === 'run') opts.motion = 'run'; else if (demo === 'jump') opts.motion = 'jump'; else if (demo === 'attack') opts.motion = 'attack'; else if (demo === 'wave') opts.motion = 'wave';
        NRSprite3D.draw(R, actor, opts);
        R.end(g);
    }
    const loop = ts => {
        if (!preview.isConnected) return;
        if (!last) last = ts;
        t += Math.min(.05, (ts - last) / 1000); last = ts;
        drawPreview(); raf = requestAnimationFrame(loop);
    };
    raf = requestAnimationFrame(loop);
    preview.addEventListener('pointerdown', e => { preview._drag = { x: e.clientX, orbit: SPR3D.orbit }; preview.setPointerCapture(e.pointerId); });
    preview.addEventListener('pointermove', e => { if (!preview._drag) return; SPR3D.orbit = preview._drag.orbit + (e.clientX - preview._drag.x) * .012; drawPreview(); });
    preview.addEventListener('pointerup', () => { preview._drag = null; });
    preview.addEventListener('pointercancel', () => { preview._drag = null; });

    /* initial state */
    fillBoneSelect(); fillBlockForm(); refreshLimbs(); refreshBlockList(); drawSkel(); statusUpdate();
    NRSprite3D.loadTextures(m, () => drawPreview()); drawPreview();
    return box;
}
