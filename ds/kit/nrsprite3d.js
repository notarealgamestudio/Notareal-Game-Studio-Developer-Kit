/* nrsprite3d.js (v1.0) - buildable block characters on a skeleton you draw yourself.
 *
 * A model is plain project data:
 *   {v:1,type:'sprite3d',name,template,joints:[{id,parent,x,y,z,r}],
 *    chains:[{id,name,kind,joints,side,offset}], limbs:{armL:{motion,amp,speed}},
 *    blocks:[{id,bone,pos:[x,y,z],size:[w,h,d],color:[r,g,b],name}], scale}
 *
 * The skeleton is the moving part. Each joint is an absolute rest position in metres (x right, y up, z forward),
 * with a parent link. A block is a box attached to one joint; posing that joint carries the block with it. This is
 * deliberately the same idea as a block-built 3D sprite: draw a stick figure, give each chain a movement, then add
 * boxes until it reads as a character. The renderer uses the same NR3D software renderer as the 3D engines.
 *
 *   const m = NRSprite3D.defaultModel('biped','Hero');
 *   NRSprite3D.addBlock(m, 'chest', {pos:[0,1.3,0], size:[.3,.4,.2], color:[60,120,200]});
 *   NRSprite3D.draw(R, NRSprite3D.actor(m));
 *
 * Engine use: put the model in a style, `style.model = m`, and NRAnim.draw routes the actor through this module.
 * NRSandbox also accepts cfg.enemyModel / cfg.enemyModels[type] for enemies. Everything is data, so a project can
 * save it, copy it between 3D games and export it as JSON. The prebuilt console ROMs do not read arbitrary model
 * sections; this is a browser / PC engine feature unless a console engine is rebuilt to read the same data.
 */
(function (root) {
    'use strict';
    const S = {};
    const isNode = typeof module !== 'undefined' && typeof require !== 'undefined';
    const N3 = isNode ? require('./nr3d.js') : root.NR3D;
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const clone = o => JSON.parse(JSON.stringify(o));
    const PI = Math.PI, TAU = PI * 2;
    const V = {
        add: (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]],
        sub: (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
    };

    /* ------------------------------------------------------------------ skin, palettes and movement options */
    S.PALETTE = [
        { id: 'skin', name: 'Skin', color: [198, 144, 104] },
        { id: 'shirt', name: 'Cloth', color: [62, 120, 196] },
        { id: 'pants', name: 'Trousers', color: [48, 58, 88] },
        { id: 'shoes', name: 'Shoes', color: [38, 34, 32] },
        { id: 'hair', name: 'Hair', color: [42, 30, 22] },
        { id: 'eye', name: 'Eye', color: [26, 24, 28] },
        { id: 'metal', name: 'Metal', color: [146, 152, 166] },
        { id: 'gold', name: 'Gold', color: [236, 186, 62] },
        { id: 'leaf', name: 'Leaf', color: [74, 164, 82] },
        { id: 'bone', name: 'Bone', color: [226, 218, 196] },
        { id: 'blood', name: 'Red', color: [190, 54, 50] },
        { id: 'void', name: 'Black', color: [22, 22, 28] }
    ];
    S.colour = id => (S.PALETTE.find(p => p.id === id) || S.PALETTE[0]).color;
    S.PARTS = [
        { id: 'cube', name: 'Cube', size: [.12, .12, .12] },
        { id: 'block', name: 'Body block', size: [.3, .4, .2] },
        { id: 'head', name: 'Head block', size: [.22, .24, .22] },
        { id: 'limb', name: 'Limb block', size: [.1, .3, .1] },
        { id: 'foot', name: 'Foot block', size: [.14, .1, .24] },
        { id: 'plate', name: 'Plate', size: [.26, .08, .26] },
        { id: 'eye', name: 'Eye block', size: [.035, .04, .02] },
        { id: 'tooth', name: 'Tooth / spike', size: [.05, .12, .05] }
    ];
    S.MOTIONS = [
        { id: 'auto', name: 'Auto (walk when moving)', about: 'The game decides: idle while standing, a walk or run while moving.' },
        { id: 'idle', name: 'Stand and breathe', about: 'A small idle sway, breathing and head movement.' },
        { id: 'walk', name: 'Walk swing', about: 'A repeating walk swing; the other limbs keep their own settings.' },
        { id: 'run', name: 'Run pump', about: 'A bigger, faster swing with more knee and elbow bend.' },
        { id: 'wave', name: 'Wave / flap', about: 'Arms lift and wave; good for a friendly character or a wing.' },
        { id: 'attack', name: 'Attack punch', about: 'Shoulder drives forward with a short elbow follow-through.' },
        { id: 'kick', name: 'Kick', about: 'The hip kicks forward and the knee snaps straight.' },
        { id: 'jump', name: 'Jump tuck', about: 'Arms up, knees bent; also used automatically while airborne.' },
        { id: 'float', name: 'Float', about: 'The whole body bobs and the limbs drift, for ghosts and flyers.' },
        { id: 'spin', name: 'Spin', about: 'The whole character turns in place.' },
        { id: 'still', name: 'Still', about: 'No movement at all; pose it once and keep it.' }
    ];
    S.motion = id => S.MOTIONS.find(m => m.id === id) || S.MOTIONS[0];
    S.COLOURS = S.PALETTE;

    /* ------------------------------------------------------------------ skeleton templates */
    const COL = { skin: S.colour('skin'), shirt: S.colour('shirt'), pants: S.colour('pants'), shoes: S.colour('shoes'), hair: S.colour('hair'), eye: S.colour('eye') };
    function bj(id, name, parent, x, y, z, r) { return { id, name, parent, x, y, z, r: r || .04 }; }
    function bipedJoints(o) {
        o = o || {};
        const H = o.height || 1, W = o.width || 1;
        return [
            bj('hips', 'Hips', null, 0, .95 * H, 0, .06),
            bj('chest', 'Chest', 'hips', 0, 1.33 * H, 0, .07),
            bj('neck', 'Neck', 'chest', 0, 1.53 * H, 0, .035),
            bj('head', 'Head', 'neck', 0, 1.70 * H, .01, .105),
            bj('shoulderL', 'Left shoulder', 'chest', -.28 * W, 1.45 * H, 0, .045),
            bj('elbowL', 'Left elbow', 'shoulderL', -.50 * W, 1.16 * H, 0, .035),
            bj('handL', 'Left hand', 'elbowL', -.56 * W, .90 * H, 0, .045),
            bj('shoulderR', 'Right shoulder', 'chest', .28 * W, 1.45 * H, 0, .045),
            bj('elbowR', 'Right elbow', 'shoulderR', .50 * W, 1.16 * H, 0, .035),
            bj('handR', 'Right hand', 'elbowR', .56 * W, .90 * H, 0, .045),
            bj('hipL', 'Left hip', 'hips', -.12 * W, .93 * H, 0, .045),
            bj('kneeL', 'Left knee', 'hipL', -.14 * W, .50 * H, 0, .04),
            bj('footL', 'Left foot', 'kneeL', -.16 * W, .06 * H, .03, .05),
            bj('hipR', 'Right hip', 'hips', .12 * W, .93 * H, 0, .045),
            bj('kneeR', 'Right knee', 'hipR', .14 * W, .50 * H, 0, .04),
            bj('footR', 'Right foot', 'kneeR', .16 * W, .06 * H, .03, .05)
        ];
    }
    const bipedChains = () => [
        { id: 'body', name: 'Torso', kind: 'body', joints: ['chest', 'neck'], side: 0, offset: 0 },
        { id: 'head', name: 'Head', kind: 'head', joints: ['head'], side: 0, offset: 0 },
        { id: 'armL', name: 'Left arm', kind: 'arm', joints: ['shoulderL', 'elbowL'], side: -1, offset: PI },
        { id: 'armR', name: 'Right arm', kind: 'arm', joints: ['shoulderR', 'elbowR'], side: 1, offset: 0 },
        { id: 'legL', name: 'Left leg', kind: 'leg', joints: ['hipL', 'kneeL'], side: -1, offset: 0 },
        { id: 'legR', name: 'Right leg', kind: 'leg', joints: ['hipR', 'kneeR'], side: 1, offset: PI }
    ];
    function bipedBlocks(o) {
        o = o || {};
        const H = o.height || 1, W = o.width || 1, B = o.bulk || 1, C = o.colours || COL;
        const b = (id, bone, pos, size, color, name, align) => ({ id, bone, pos: [pos[0] * W, pos[1] * H, pos[2] || 0], size: [size[0] * W * B, size[1] * H * B, size[2] * W * B], color, name, align: !!align });
        return [
            b('head', 'head', [0, 1.70, .01], [.22, .24, .21], C.skin, 'Head'),
            b('hair', 'head', [0, 1.835, -.01], [.23, .06, .22], C.hair, 'Hair'),
            b('eyeL', 'head', [-.047, 1.73, .112], [.035, .04, .018], C.eye, 'Left eye'),
            b('eyeR', 'head', [.047, 1.73, .112], [.035, .04, .018], C.eye, 'Right eye'),
            b('neck', 'neck', [0, 1.53, 0], [.10, .09, .10], C.skin, 'Neck'),
            b('torso', 'chest', [0, 1.33, 0], [.34, .40, .22], C.shirt, 'Torso'),
            b('pelvis', 'hips', [0, .94, 0], [.30, .16, .22], C.pants, 'Pelvis'),
            b('upperArmL', 'shoulderL', [-.39, 1.305, 0], [.13, .32, .12], C.shirt, 'Left upper arm', true),
            b('forearmL', 'elbowL', [-.53, 1.03, 0], [.105, .29, .105], C.skin, 'Left forearm', true),
            b('handL', 'handL', [-.56, .875, 0], [.10, .10, .10], C.skin, 'Left hand'),
            b('upperArmR', 'shoulderR', [.39, 1.305, 0], [.13, .32, .12], C.shirt, 'Right upper arm', true),
            b('forearmR', 'elbowR', [.53, 1.03, 0], [.105, .29, .105], C.skin, 'Right forearm', true),
            b('handR', 'handR', [.56, .875, 0], [.10, .10, .10], C.skin, 'Right hand'),
            b('thighL', 'hipL', [-.13, .72, 0], [.145, .38, .16], C.pants, 'Left thigh', true),
            b('shinL', 'kneeL', [-.145, .28, .01], [.125, .36, .14], C.pants, 'Left shin', true),
            b('footL', 'footL', [-.16, .065, .07], [.14, .11, .27], C.shoes, 'Left foot'),
            b('thighR', 'hipR', [.13, .72, 0], [.145, .38, .16], C.pants, 'Right thigh', true),
            b('shinR', 'kneeR', [.145, .28, .01], [.125, .36, .14], C.pants, 'Right shin', true),
            b('footR', 'footR', [.16, .065, .07], [.14, .11, .27], C.shoes, 'Right foot')
        ];
    }
    function quadrupedJoints() {
        return [
            bj('hips', 'Hips', null, 0, .74, -.12, .07),
            bj('chest', 'Chest', 'hips', 0, .78, .34, .07),
            bj('neck', 'Neck', 'chest', 0, .92, .60, .045),
            bj('head', 'Head', 'neck', 0, 1.02, .78, .10),
            bj('hipFL', 'Front left hip', 'chest', -.20, .72, .50, .045), bj('kneeFL', 'Front left knee', 'hipFL', -.22, .38, .52, .04), bj('footFL', 'Front left foot', 'kneeFL', -.23, .05, .56, .05),
            bj('hipFR', 'Front right hip', 'chest', .20, .72, .50, .045), bj('kneeFR', 'Front right knee', 'hipFR', .22, .38, .52, .04), bj('footFR', 'Front right foot', 'kneeFR', .23, .05, .56, .05),
            bj('hipBL', 'Back left hip', 'hips', -.20, .70, -.30, .045), bj('kneeBL', 'Back left knee', 'hipBL', -.22, .36, -.34, .04), bj('footBL', 'Back left foot', 'kneeBL', -.23, .05, -.30, .05),
            bj('hipBR', 'Back right hip', 'hips', .20, .70, -.30, .045), bj('kneeBR', 'Back right knee', 'hipBR', .22, .36, -.34, .04), bj('footBR', 'Back right foot', 'kneeBR', .23, .05, -.30, .05),
            bj('tail1', 'Tail', 'hips', 0, .72, -.58, .05), bj('tail2', 'Tail tip', 'tail1', 0, .58, -.80, .035)
        ];
    }
    function quadrupedBlocks() {
        const b = (id, bone, pos, size, color, name) => ({ id, bone, pos, size, color, name });
        const c = { fur: [150, 100, 64], dark: [96, 64, 42], pad: [220, 190, 150], eye: [28, 24, 24], nose: [42, 34, 34] };
        return [
            b('body', 'chest', [0, .82, .12], [.44, .34, .88], c.fur, 'Body'),
            b('chest', 'chest', [0, .80, .56], [.40, .30, .22], c.dark, 'Chest'),
            b('neck', 'neck', [0, .94, .62], [.22, .22, .18], c.fur, 'Neck'),
            b('head', 'head', [0, 1.02, .82], [.30, .30, .36], c.fur, 'Head'),
            b('snout', 'head', [0, .96, 1.02], [.20, .16, .20], c.dark, 'Snout'),
            b('nose', 'head', [0, .98, 1.14], [.07, .05, .04], c.nose, 'Nose'),
            b('eyeL', 'head', [-.075, 1.08, 1.02], [.035, .04, .02], c.eye, 'Left eye'),
            b('eyeR', 'head', [.075, 1.08, 1.02], [.035, .04, .02], c.eye, 'Right eye'),
            b('earL', 'head', [-.105, 1.20, .74], [.06, .12, .08], c.dark, 'Left ear'),
            b('earR', 'head', [.105, 1.20, .74], [.06, .12, .08], c.dark, 'Right ear'),
            b('legFL', 'hipFL', [-.21, .55, .51], [.12, .32, .14], c.fur, 'Front left leg'),
            b('shinFL', 'kneeFL', [-.22, .22, .54], [.10, .32, .12], c.dark, 'Front left shin'),
            b('pawFL', 'footFL', [-.23, .055, .58], [.15, .10, .22], c.pad, 'Front left paw'),
            b('legFR', 'hipFR', [.21, .55, .51], [.12, .32, .14], c.fur, 'Front right leg'),
            b('shinFR', 'kneeFR', [.22, .22, .54], [.10, .32, .12], c.dark, 'Front right shin'),
            b('pawFR', 'footFR', [.23, .055, .58], [.15, .10, .22], c.pad, 'Front right paw'),
            b('legBL', 'hipBL', [-.21, .53, -.31], [.12, .32, .14], c.fur, 'Back left leg'),
            b('shinBL', 'kneeBL', [-.22, .20, -.33], [.10, .30, .12], c.dark, 'Back left shin'),
            b('pawBL', 'footBL', [-.23, .055, -.29], [.15, .10, .22], c.pad, 'Back left paw'),
            b('legBR', 'hipBR', [.21, .53, -.31], [.12, .32, .14], c.fur, 'Back right leg'),
            b('shinBR', 'kneeBR', [.22, .20, -.33], [.10, .30, .12], c.dark, 'Back right shin'),
            b('pawBR', 'footBR', [.23, .055, -.29], [.15, .10, .22], c.pad, 'Back right paw'),
            b('tailA', 'tail1', [0, .65, -.67], [.10, .10, .22], c.fur, 'Tail'),
            b('tailB', 'tail2', [0, .58, -.82], [.07, .07, .18], c.dark, 'Tail tip')
        ];
    }
    function birdJoints() {
        return [
            bj('hips', 'Hips', null, 0, .66, 0, .055), bj('chest', 'Chest', 'hips', 0, .92, .02, .07), bj('neck', 'Neck', 'chest', 0, 1.10, .06, .035), bj('head', 'Head', 'neck', 0, 1.24, .10, .09),
            bj('wingL', 'Left wing', 'chest', -.24, 1.00, 0, .045), bj('wingTipL', 'Left wing tip', 'wingL', -.72, 1.08, 0, .03),
            bj('wingR', 'Right wing', 'chest', .24, 1.00, 0, .045), bj('wingTipR', 'Right wing tip', 'wingR', .72, 1.08, 0, .03),
            bj('hipL', 'Left hip', 'hips', -.10, .64, 0, .035), bj('kneeL', 'Left knee', 'hipL', -.11, .36, .01, .03), bj('footL', 'Left foot', 'kneeL', -.12, .05, .06, .04),
            bj('hipR', 'Right hip', 'hips', .10, .64, 0, .035), bj('kneeR', 'Right knee', 'hipR', .11, .36, .01, .03), bj('footR', 'Right foot', 'kneeR', .12, .05, .06, .04),
            bj('tail1', 'Tail', 'hips', 0, .66, -.22, .03), bj('tail2', 'Tail tip', 'tail1', 0, .60, -.38, .02)
        ];
    }
    function birdChains() {
        return [
            { id: 'body', name: 'Torso', kind: 'body', joints: ['chest', 'neck'], side: 0, offset: 0 },
            { id: 'head', name: 'Head', kind: 'head', joints: ['head'], side: 0, offset: 0 },
            { id: 'wingL', name: 'Left wing', kind: 'wing', joints: ['wingL', 'wingTipL'], side: -1, offset: 0 },
            { id: 'wingR', name: 'Right wing', kind: 'wing', joints: ['wingR', 'wingTipR'], side: 1, offset: 0 },
            { id: 'legL', name: 'Left leg', kind: 'leg', joints: ['hipL', 'kneeL'], side: -1, offset: 0 },
            { id: 'legR', name: 'Right leg', kind: 'leg', joints: ['hipR', 'kneeR'], side: 1, offset: PI }
        ];
    }
    function birdBlocks() {
        const b = (id, bone, pos, size, color, name) => ({ id, bone, pos, size, color, name });
        const c = { body: [86, 142, 190], belly: [232, 224, 200], wing: [64, 108, 164], beak: [238, 178, 54], eye: [24, 24, 28], leg: [190, 146, 70] };
        return [
            b('body', 'chest', [0, .92, .02], [.34, .40, .44], c.body, 'Body'),
            b('belly', 'chest', [0, .86, .20], [.25, .24, .12], c.belly, 'Belly'),
            b('neck', 'neck', [0, 1.08, .06], [.12, .16, .12], c.body, 'Neck'),
            b('head', 'head', [0, 1.24, .10], [.20, .21, .21], c.body, 'Head'),
            b('beak', 'head', [0, 1.21, .25], [.09, .07, .15], c.beak, 'Beak'),
            b('eyeL', 'head', [-.055, 1.28, .19], [.03, .035, .02], c.eye, 'Left eye'),
            b('eyeR', 'head', [.055, 1.28, .19], [.03, .035, .02], c.eye, 'Right eye'),
            b('wingL', 'wingL', [-.38, 1.02, .01], [.30, .10, .40], c.wing, 'Left wing'),
            b('wingTipL', 'wingTipL', [-.69, 1.07, .01], [.24, .08, .32], c.wing, 'Left wing tip'),
            b('wingR', 'wingR', [.38, 1.02, .01], [.30, .10, .40], c.wing, 'Right wing'),
            b('wingTipR', 'wingTipR', [.69, 1.07, .01], [.24, .08, .32], c.wing, 'Right wing tip'),
            b('thighL', 'hipL', [-.105, .52, .01], [.09, .24, .10], c.body, 'Left thigh'),
            b('shinL', 'kneeL', [-.11, .26, .02], [.07, .26, .08], c.leg, 'Left shin'),
            b('footL', 'footL', [-.12, .05, .08], [.11, .07, .18], c.leg, 'Left foot'),
            b('thighR', 'hipR', [.105, .52, .01], [.09, .24, .10], c.body, 'Right thigh'),
            b('shinR', 'kneeR', [.11, .26, .02], [.07, .26, .08], c.leg, 'Right shin'),
            b('footR', 'footR', [.12, .05, .08], [.11, .07, .18], c.leg, 'Right foot'),
            b('tail', 'tail1', [0, .62, -.30], [.12, .08, .22], c.body, 'Tail'),
            b('tailTip', 'tail2', [0, .58, -.42], [.08, .05, .14], c.wing, 'Tail tip')
        ];
    }
    S.TEMPLATES = {
        biped: { id: 'biped', name: 'Humanoid', about: 'Two arms, two legs, a torso and a head. The default character skeleton.', joints: bipedJoints, chains: bipedChains, blocks: bipedBlocks },
        brute: { id: 'brute', name: 'Brute', about: 'A wide, heavy humanoid with long arms and a small head.', joints: () => bipedJoints({ height: .96, width: 1.28 }), chains: bipedChains, blocks: () => bipedBlocks({ height: .96, width: 1.15, bulk: 1.35 }) },
        quadruped: { id: 'quadruped', name: 'Four-legged', about: 'A hound / beast skeleton with four legs, a head and a tail.', joints: quadrupedJoints, chains: () => [
            { id: 'body', name: 'Torso', kind: 'body', joints: ['chest', 'neck'], side: 0, offset: 0 },
            { id: 'head', name: 'Head', kind: 'head', joints: ['head'], side: 0, offset: 0 },
            { id: 'legFL', name: 'Front left leg', kind: 'leg', joints: ['hipFL', 'kneeFL'], side: -1, offset: 0 },
            { id: 'legFR', name: 'Front right leg', kind: 'leg', joints: ['hipFR', 'kneeFR'], side: 1, offset: PI },
            { id: 'legBL', name: 'Back left leg', kind: 'leg', joints: ['hipBL', 'kneeBL'], side: -1, offset: PI },
            { id: 'legBR', name: 'Back right leg', kind: 'leg', joints: ['hipBR', 'kneeBR'], side: 1, offset: 0 },
            { id: 'tail', name: 'Tail', kind: 'tail', joints: ['tail1', 'tail2'], side: 0, offset: 0 }
        ], blocks: quadrupedBlocks },
        bird: { id: 'bird', name: 'Bird', about: 'Wings instead of arms, two legs, a beak and a tail.', joints: birdJoints, chains: birdChains, blocks: birdBlocks }
    };
    S.TEMPLATE_IDS = Object.keys(S.TEMPLATES);
    S.template = id => S.TEMPLATES[id] || S.TEMPLATES.biped;
    S.templateInfo = id => { const t = S.template(id); return { id: t.id, name: t.name, about: t.about }; };

    /* ------------------------------------------------------------------ objects: scenery built the same way
       An object is the same model data as a character with one base joint and no movement chains: place it at a spot
       in a 3D world and it stands there. The block builder, the palette, the live preview and the JSON export all
       work unchanged, so a crate, a tree or a lamp is made with the same tool as a character. The 3D level builder
       places an object by model id (P.level3d.objs: {t:'model', model, x, z, yaw, scale}) and the 3D platformer and
       side-scroller draw it. The warfare, RPG and store engines build a world of their own and never draw the map, so
       a model placed there would not appear in them; they do wear a built character as the hero (and, except the
       store, as enemies). Prebuilt console ROMs do not carry custom block objects, so they skip them. */
    const OC = {
        wood: [168, 120, 64], darkWood: [116, 82, 44], stone: [126, 128, 134], paleStone: [172, 172, 178],
        leaf: [64, 142, 74], leafDark: [46, 118, 58], metal: [150, 156, 168], gold: [226, 182, 62],
        flame: [250, 168, 56], ember: [255, 232, 140]
    };
    const ob = (id, name, pos, size, colour) => ({ id, bone: 'root', pos, size, color: colour, name });
    S.OBJECT_COLOURS = OC;
    S.OBJECT_TEMPLATES = {
        crate: {
            id: 'crate', name: 'Crate', about: 'A wooden box to stack, hide behind or climb on.', colour: OC.wood,
            blocks: () => [
                ob('body', 'Crate body', [0, .5, 0], [1, 1, 1], OC.wood),
                ob('rimLow', 'Bottom rim', [0, .06, 0], [1.04, .12, 1.04], OC.darkWood),
                ob('rimHigh', 'Top rim', [0, .94, 0], [1.04, .12, 1.04], OC.darkWood),
                ob('plankF', 'Front plank', [0, .5, .52], [1, .16, .04], OC.darkWood),
                ob('plankB', 'Back plank', [0, .5, -.52], [1, .16, .04], OC.darkWood),
                ob('plankL', 'Left plank', [-.52, .5, 0], [.04, .16, 1], OC.darkWood),
                ob('plankR', 'Right plank', [.52, .5, 0], [.04, .16, 1], OC.darkWood)
            ]
        },
        barrel: {
            id: 'barrel', name: 'Barrel', about: 'A staved barrel with iron hoops; good for a bar, a dock or a store room.', colour: OC.wood,
            blocks: () => [
                ob('low', 'Lower staves', [0, .18, 0], [.8, .36, .8], OC.wood),
                ob('mid', 'Middle staves', [0, .5, 0], [.86, .3, .86], OC.wood),
                ob('high', 'Upper staves', [0, .82, 0], [.8, .36, .8], OC.wood),
                ob('hoopLow', 'Lower hoop', [0, .28, 0], [.9, .06, .9], OC.metal),
                ob('hoopHigh', 'Upper hoop', [0, .72, 0], [.9, .06, .9], OC.metal),
                ob('top', 'Barrel top', [0, 1, 0], [.7, .04, .7], OC.darkWood)
            ]
        },
        chest: {
            id: 'chest', name: 'Chest', about: 'A treasure chest: a hinged-looking lid, iron straps and a gold lock.', colour: OC.wood,
            blocks: () => [
                ob('base', 'Chest body', [0, .28, 0], [.9, .56, .6], OC.wood),
                ob('lid', 'Lid', [0, .62, -.02], [.92, .16, .62], OC.darkWood),
                ob('lidTop', 'Lid top', [0, .72, -.02], [.84, .06, .56], OC.wood),
                ob('strapL', 'Left strap', [-.28, .4, .31], [.08, .8, .03], OC.metal),
                ob('strapR', 'Right strap', [.28, .4, .31], [.08, .8, .03], OC.metal),
                ob('lock', 'Lock', [0, .52, .32], [.14, .16, .06], OC.gold),
                ob('footL', 'Left foot', [-.36, .04, .22], [.12, .08, .1], OC.darkWood),
                ob('footR', 'Right foot', [.36, .04, .22], [.12, .08, .1], OC.darkWood)
            ]
        },
        tree: {
            id: 'tree', name: 'Tree', about: 'A broad leafy tree with a trunk you can walk around.', colour: OC.leaf,
            blocks: () => [
                ob('trunk', 'Trunk', [0, .9, 0], [.28, 1.8, .28], OC.darkWood),
                ob('crownLow', 'Lower leaves', [0, 2.2, 0], [1.9, 1.2, 1.9], OC.leaf),
                ob('crownMid', 'Middle leaves', [.15, 2.9, -.1], [1.4, 1.1, 1.4], OC.leaf),
                ob('crownTop', 'Top leaves', [-.1, 3.5, .1], [.9, .9, .9], OC.leafDark),
                ob('branchL', 'Left bough', [-.55, 2.35, 0], [.9, .3, .4], OC.leafDark),
                ob('branchR', 'Right bough', [.55, 2.5, 0], [.9, .3, .4], OC.leafDark)
            ]
        },
        rock: {
            id: 'rock', name: 'Rock', about: 'A grey boulder made of a few tilted boxes; a cheap landmark or a step.', colour: OC.stone,
            blocks: () => [
                ob('base', 'Boulder', [0, .35, 0], [1.3, .7, 1.05], OC.stone),
                ob('upper', 'Upper rock', [.18, .78, -.05], [.85, .6, .75], OC.paleStone),
                ob('side', 'Side rock', [-.5, .22, .22], [.6, .44, .6], OC.stone),
                ob('chip', 'Chip', [.42, .18, .38], [.4, .3, .35], OC.paleStone)
            ]
        },
        lamp: {
            id: 'lamp', name: 'Street lamp', about: 'A tall post with a lit lamp head; reads as a street at night or dusk.', colour: OC.metal,
            blocks: () => [
                ob('base', 'Lamp base', [0, .08, 0], [.5, .16, .5], OC.metal),
                ob('post', 'Post', [0, 1.45, 0], [.14, 2.9, .14], OC.metal),
                ob('arm', 'Lamp arm', [0, 2.85, .18], [.12, .12, .42], OC.metal),
                ob('head', 'Lamp glass', [0, 2.75, .36], [.3, .3, .3], OC.ember),
                ob('shade', 'Lamp shade', [0, 2.92, .36], [.42, .1, .42], OC.metal)
            ]
        },
        sign: {
            id: 'sign', name: 'Sign board', about: 'A post with a board; the stripes read as lettering at a distance.', colour: OC.wood,
            blocks: () => [
                ob('post', 'Sign post', [0, 1.1, 0], [.14, 2.2, .14], OC.darkWood),
                ob('board', 'Board', [0, 1.85, 0], [1.2, .7, .1], OC.wood),
                ob('lineA', 'Top lettering', [0, 2, .06], [.95, .09, .02], OC.ember),
                ob('lineB', 'Middle lettering', [0, 1.86, .06], [.75, .09, .02], OC.ember),
                ob('lineC', 'Lower lettering', [0, 1.72, .06], [.85, .09, .02], OC.ember)
            ]
        },
        fence: {
            id: 'fence', name: 'Fence panel', about: 'Three posts and two rails, 2.5 m wide; repeat it along a path.', colour: OC.darkWood,
            blocks: () => [
                ob('postL', 'Left post', [-1.1, .6, 0], [.16, 1.2, .16], OC.darkWood),
                ob('postM', 'Middle post', [0, .6, 0], [.16, 1.2, .16], OC.darkWood),
                ob('postR', 'Right post', [1.1, .6, 0], [.16, 1.2, .16], OC.darkWood),
                ob('railLow', 'Lower rail', [0, .5, 0], [2.4, .14, .1], OC.wood),
                ob('railHigh', 'Upper rail', [0, .95, 0], [2.4, .14, .1], OC.wood)
            ]
        },
        torch: {
            id: 'torch', name: 'Torch', about: 'A post with a burning bowl: a warm light for a camp or a dungeon.', colour: OC.flame,
            blocks: () => [
                ob('post', 'Torch post', [0, .9, 0], [.14, 1.8, .14], OC.darkWood),
                ob('bowl', 'Bowl', [0, 1.84, 0], [.3, .16, .3], OC.metal),
                ob('flame', 'Flame', [0, 2.04, 0], [.22, .3, .22], OC.flame),
                ob('tip', 'Flame tip', [0, 2.24, 0], [.12, .18, .12], OC.ember)
            ]
        }
    };
    S.OBJECT_IDS = Object.keys(S.OBJECT_TEMPLATES);
    S.objectTemplate = id => S.OBJECT_TEMPLATES[id] || S.OBJECT_TEMPLATES.crate;
    S.objectInfo = id => { const t = S.objectTemplate(id); return { id: t.id, name: t.name, about: t.about, colour: t.colour }; };
    S.isObject = m => !!(m && (m.kind === 'object' || m.role === 'object' || m.object));
    S.defaultObject = (kind, name, id) => {
        const T = S.objectTemplate(kind), blocks = T.blocks();
        const maxY = Math.max(1, ...blocks.map(b => b.pos[1] + b.size[1] / 2));
        return {
            v: 1, type: 'sprite3d', id: id || 'obj_' + Math.random().toString(36).slice(2, 8), name: name || T.name,
            template: T.id, object: T.id, kind: 'object', joints: [{ id: 'root', name: 'Base', parent: null, x: 0, y: 0, z: 0, r: .06 }],
            chains: [], limbs: {}, blocks, scale: 1, role: 'object', target: 'world', height: +maxY.toFixed(3), version: 1
        };
    };
    S.newObject = S.defaultObject;
    /* the average colour of a model's blocks: the marker colour in the level map */
    S.objectColour = m => {
        const bs = (m && m.blocks) || []; if (!bs.length) return OC.wood.slice();
        const c = [0, 0, 0];
        for (const b of bs) for (let i = 0; i < 3; i++) c[i] += ((b.color || [150, 140, 120])[i] || 0);
        return c.map(v => Math.round(v / bs.length));
    };
    /* every model in a project, and the id -> model map the 3D engines are handed */
    S.library = P => (P && P.sprite3d && Array.isArray(P.sprite3d.models)) ? P.sprite3d.models : [];
    S.modelsMap = P => { const out = {}; for (const m of S.library(P)) if (m && m.id) out[m.id] = m; return out; };
    S.ensureLibrary = (P, m) => {
        P.sprite3d = P.sprite3d || {};
        if (!Array.isArray(P.sprite3d.models)) P.sprite3d.models = [];
        if (!P.sprite3d.models.some(x => x.id === m.id)) P.sprite3d.models.push(m);
        return P.sprite3d.models;
    };

    /* Which game types draw the shared 3D map (P.level3d) and what a built model does in each: the platformer and the
       side-scroller build their world from the map (NRSandbox.fromLevel), so anything placed in it is drawn in the game.
       The warfare, RPG and store engines generate a world of their own and never draw the map, so a placed object would
       never appear in them; each does wear a built character as the hero or as the enemies it draws from an actor. */
    S.LEVEL3D_MODES = ['sandbox3d', 'side3d'];
    S.MODE_INFO = {
        sandbox3d: { about: 'the 3D platformer', objects: true, enemies: true, chars: 'the main character and the enemies' },
        side3d: { about: 'the 3D side-scroller', objects: true, enemies: true, chars: 'the main character and the enemies' },
        warfare3d: { about: 'the warfare 3D shooter', objects: false, enemies: true, chars: 'the main character and the enemies' },
        rpg3d: { about: 'the open-world 3D RPG', objects: false, enemies: true, chars: 'the main character and the enemies' },
        store3d: { about: 'the convenience store job sim', objects: false, enemies: false, chars: 'the worker you play (the customers and thieves keep their own look)' }
    };
    S.gameMode = P => String((P && P.arcade && P.arcade.mode) || '');
    S.modeInfo = P => {
        const mode = S.gameMode(P), hit = S.MODE_INFO[mode];
        return hit ? Object.assign({ mode: mode }, hit) : { mode: mode, about: mode ? ('the “' + mode + '” game') : 'a 3D game', objects: !mode, enemies: true, chars: '' };
    };
    S.drawsLevel = P => S.modeInfo(P).objects;

    /* put a model (character or object) into the 3D map, next to the spawn when no spot is given. Only a project whose
       game actually draws the map can take one: anywhere else the promise of a placed object would be empty. */
    S.placeInLevel = (P, m, o) => {
        if (!P) return { ok: false, why: 'Open a project first.' };
        if (!m || !m.id) return { ok: false, why: 'Build a model first.' };
        o = o || {};
        const info = S.modeInfo(P);
        if (!info.objects) return { ok: false, why: 'This project plays ' + info.about + ', which builds a world of its own and never draws the 3D map, so a placed object would not appear in the game.' + (info.chars ? ' A built character still works there as ' + info.chars + '.' : '') + ' Objects are drawn by the 3D platformer (sandbox3d) and the 3D side-scroller (side3d): choose one of those game types on the Minigames tab, then place the model.' };
        S.ensureLibrary(P, m);
        const L = P.level3d = P.level3d || { half: 40, spawn: { x: 0, z: -30 }, yaw: 180, objs: [] };
        L.objs = Array.isArray(L.objs) ? L.objs : [];
        const sp = L.spawn || { x: 0, z: 0 }, n = L.objs.filter(q => q.t === 'model').length;
        const x = o.x != null ? Math.round(+o.x) : Math.round(sp.x + 4 + (n % 4) * 3);
        const z = o.z != null ? Math.round(+o.z) : Math.round(sp.z + 4 + Math.floor(n / 4) * 3);
        const obj = { t: 'model', model: m.id, x, z, yaw: +(o.yaw || 0), scale: Math.max(.2, Math.min(4, o.scale == null ? 1 : +o.scale)) };
        L.objs.push(obj);
        return { ok: true, object: obj, placed: L.objs.length };
    };

    function newId(prefix, list) {
        const used = new Set(list.map(x => x.id)); let i = 1;
        while (used.has(prefix + i)) i++;
        return prefix + i;
    }
    function defaultLimbs(chains) {
        const out = {};
        for (const c of chains) out[c.id] = { motion: 'auto', amp: 1, speed: 1 };
        return out;
    }
    S.defaultModel = (templateId, name, id) => {
        const T = S.template(templateId);
        const joints = T.joints(), chains = T.chains(), blocks = T.blocks();
        const maxY = Math.max(...joints.map(j => j.y), ...blocks.map(b => b.pos[1] + b.size[1] / 2));
        return {
            v: 1, type: 'sprite3d', id: id || 'rig_' + Math.random().toString(36).slice(2, 8), name: name || 'Hero',
            template: T.id, joints, chains, limbs: defaultLimbs(chains), blocks, scale: 1,
            role: 'hero', target: 'hero', height: +maxY.toFixed(3), version: 1
        };
    };
    S.newModel = S.defaultModel;

    /* ------------------------------------------------------------------ data operations */
    S.clone = m => clone(m);
    S.serialize = (m, pretty) => JSON.stringify(m, null, pretty ? 2 : 0);
    S.parse = v => {
        const m = typeof v === 'string' ? JSON.parse(v) : clone(v);
        if (!m || m.type !== 'sprite3d') throw new Error('not a 3D sprite model');
        m.joints = Array.isArray(m.joints) ? m.joints : [];
        m.chains = Array.isArray(m.chains) ? m.chains : [];
        m.blocks = Array.isArray(m.blocks) ? m.blocks : [];
        m.scale = +m.scale || 1;
        m.limbs = Object.assign(defaultLimbs(m.chains), m.limbs || {});
        return m;
    };
    S.bounds = m => {
        if (!m || !m.joints || !m.joints.length) return { min: [0, 0, 0], max: [0, 0, 0] };
        let mn = [1e9, 1e9, 1e9], mx = [-1e9, -1e9, -1e9];
        for (const j of m.joints) for (let i = 0; i < 3; i++) { mn[i] = Math.min(mn[i], j[i === 0 ? 'x' : i === 1 ? 'y' : 'z']); mx[i] = Math.max(mx[i], j[i === 0 ? 'x' : i === 1 ? 'y' : 'z']); }
        for (const b of m.blocks || []) for (let i = 0; i < 3; i++) { const p = b.pos && +b.pos[i] || 0, s = b.size && +b.size[i] || 0; mn[i] = Math.min(mn[i], p - s / 2); mx[i] = Math.max(mx[i], p + s / 2); }
        return { min: mn, max: mx, width: mx[0] - mn[0], height: mx[1] - mn[1], depth: mx[2] - mn[2] };
    };
    S.joint = (m, id) => (m.joints || []).find(j => j.id === id);
    S.chain = (m, id) => (m.chains || []).find(c => c.id === id);
    S.boneName = (m, id) => { const j = S.joint(m, id); return j ? j.name : id; };
    S.bones = m => {
        const out = [];
        for (const j of m.joints || []) if (j.parent) { const p = S.joint(m, j.parent); if (p) out.push({ id: j.id, name: S.boneName(m, j.id), a: j.parent, b: j.id, length: Math.hypot(j.x - p.x, j.y - p.y, j.z - p.z) }); }
        return out;
    };
    S.validate = m => {
        const issues = [];
        if (!m || typeof m !== 'object') return { ok: false, issues: ['No model.'] };
        if (m.type !== 'sprite3d') issues.push('Not a 3D sprite model.');
        if (!m.name || !String(m.name).trim()) issues.push('The model needs a name.');
        const js = m.joints || [], bs = m.blocks || [];
        if (!js.length) issues.push('The skeleton has no joints.');
        if (js.length > 160) issues.push('The skeleton is too big (160 joints maximum).');
        if (bs.length > 400) issues.push('The body is too big (400 blocks maximum).');
        const ids = new Set(), by = {};
        for (const j of js) {
            if (!j.id || ids.has(j.id)) issues.push('Duplicate or empty joint id: ' + j.id);
            ids.add(j.id); by[j.id] = j;
            for (const k of ['x', 'y', 'z']) if (!isFinite(+j[k])) issues.push('Joint ' + j.id + ' has a bad ' + k + '.');
        }
        for (const j of js) {
            if (j.parent != null && !by[j.parent]) issues.push('Joint ' + j.id + ' has a missing parent ' + j.parent + '.');
            if (j.parent === j.id) issues.push('Joint ' + j.id + ' is its own parent.');
        }
        for (const j of js) {
            const seen = new Set(); let p = j;
            while (p && p.parent != null) { if (seen.has(p.id)) { issues.push('The skeleton has a loop at ' + p.id + '.'); break; } seen.add(p.id); p = by[p.parent]; }
        }
        if (js.length) {
            const roots = js.filter(j => j.parent == null);
            if (roots.length !== 1) issues.push('The skeleton needs exactly one root joint (found ' + roots.length + ').');
        }
        for (const c of m.chains || []) {
            if (!c.id) issues.push('A movement chain has no id.');
            if (!Array.isArray(c.joints) || !c.joints.length) issues.push('Movement ' + (c.name || c.id) + ' has no joints.');
            else for (const id of c.joints) if (!by[id]) issues.push('Movement ' + (c.name || c.id) + ' points at missing joint ' + id + '.');
        }
        for (const b of bs) {
            if (!b.bone || !by[b.bone]) issues.push('Block ' + (b.name || b.id) + ' is attached to a missing joint ' + b.bone + '.');
            if (!Array.isArray(b.pos) || b.pos.length !== 3 || b.pos.some(v => !isFinite(+v))) issues.push('Block ' + (b.name || b.id) + ' has a bad position.');
            if (!Array.isArray(b.size) || b.size.length !== 3 || b.size.some(v => !(+v > 0))) issues.push('Block ' + (b.name || b.id) + ' has a bad size.');
            if (!Array.isArray(b.color) || b.color.length < 3) issues.push('Block ' + (b.name || b.id) + ' has no colour.');
        }
        return { ok: !issues.length, issues };
    };
    S.addBlock = (m, bone, o) => {
        o = o || {};
        const b = {
            id: o.id || newId('block', m.blocks || []), bone: bone || (m.blocks && m.blocks[0] && m.blocks[0].bone) || 'hips',
            pos: (o.pos || [0, 0, 0]).map(v => +v || 0), size: (o.size || [.12, .12, .12]).map(v => Math.max(.005, +v || .01)),
            color: (o.color || S.colour('shirt')).slice(0, 3), name: o.name || 'Block', align: !!o.align
        };
        m.blocks = m.blocks || []; m.blocks.push(b); return b;
    };
    S.removeBlock = (m, id) => { const i = (m.blocks || []).findIndex(b => b.id === id); if (i < 0) return false; m.blocks.splice(i, 1); return true; };
    S.addJoint = (m, parentId, o) => {
        o = o || {};
        const parent = S.joint(m, parentId) || (m.joints || [])[0];
        const j = { id: o.id || newId('joint', m.joints || []), name: o.name || 'New joint', parent: parent ? parent.id : null, x: +o.x || (parent ? parent.x : 0), y: +o.y || (parent ? parent.y - .18 : 0), z: +o.z || (parent ? parent.z : 0), r: +o.r || .035 };
        m.joints.push(j);
        if (o.chain !== false && parent) {
            const chain = { id: j.id + 'Chain', name: j.name + ' movement', kind: o.kind || 'arm', joints: [j.id], side: o.side == null ? 1 : o.side, offset: +o.offset || 0 };
            m.chains.push(chain); m.limbs[chain.id] = { motion: o.motion || 'auto', amp: 1, speed: 1 };
        }
        return j;
    };
    S.removeJoint = (m, id) => {
        const gone = new Set([id]); let changed = true;
        while (changed) { changed = false; for (const j of m.joints) if (j.parent && gone.has(j.parent) && !gone.has(j.id)) { gone.add(j.id); changed = true; } }
        m.joints = m.joints.filter(j => !gone.has(j.id));
        m.blocks = (m.blocks || []).filter(b => !gone.has(b.bone));
        m.chains = (m.chains || []).filter(c => !c.joints.some(j => gone.has(j)));
        for (const c of m.chains) c.joints = c.joints.filter(j => !gone.has(j));
        if (m.limbs) for (const c of Object.keys(m.limbs)) if (!m.chains.some(q => q.id === c)) delete m.limbs[c];
        return true;
    };
    S.setMotion = (m, chainId, motion) => { if (!m.limbs[chainId]) m.limbs[chainId] = { motion: 'auto', amp: 1, speed: 1 }; m.limbs[chainId].motion = S.motion(motion).id; return m.limbs[chainId]; };
    S.jointAt = (m, x, y, z) => (m.joints || []).find(j => Math.abs(j.x - x) < .02 && Math.abs(j.y - y) < .02 && Math.abs(j.z - z) < .02) || null;

    /* ------------------------------------------------------------------ 4x3 transforms */
    const I3 = [1, 0, 0, 0, 1, 0, 0, 0, 1];
    const mm = (A, B) => [A[0] * B[0] + A[1] * B[3] + A[2] * B[6], A[0] * B[1] + A[1] * B[4] + A[2] * B[7], A[0] * B[2] + A[1] * B[5] + A[2] * B[8], A[3] * B[0] + A[4] * B[3] + A[5] * B[6], A[3] * B[1] + A[4] * B[4] + A[5] * B[7], A[3] * B[2] + A[4] * B[5] + A[5] * B[8], A[6] * B[0] + A[7] * B[3] + A[8] * B[6], A[6] * B[1] + A[7] * B[4] + A[8] * B[7], A[6] * B[2] + A[7] * B[5] + A[8] * B[8]];
    const mv = (M, v) => [M[0] * v[0] + M[1] * v[1] + M[2] * v[2], M[3] * v[0] + M[4] * v[1] + M[5] * v[2], M[6] * v[0] + M[7] * v[1] + M[8] * v[2]];
    const compose = (A, B) => ({ m: mm(A.m, B.m), t: V.add(mv(A.m, B.t), A.t) });
    const ID = { m: I3.slice(), t: [0, 0, 0] };
    const trans = v => ({ m: I3.slice(), t: v.slice() });
    const scaleM = s => ({ m: [s, 0, 0, 0, s, 0, 0, 0, s], t: [0, 0, 0] });
    const RX = a => { const c = Math.cos(a), s = Math.sin(a); return { m: [1, 0, 0, 0, c, -s, 0, s, c], t: [0, 0, 0] }; };
    const RY = a => { const c = Math.cos(a), s = Math.sin(a); return { m: [c, 0, s, 0, 1, 0, -s, 0, c], t: [0, 0, 0] }; };
    const RZ = a => { const c = Math.cos(a), s = Math.sin(a); return { m: [c, -s, 0, s, c, 0, 0, 0, 1], t: [0, 0, 0] }; };
    const euler = r => compose(RZ(r.z || 0), compose(RX(r.x || 0), RY(r.y || 0)));
    const at = (M, v) => V.add(mv(M.m, v), M.t);

    /* ------------------------------------------------------------------ posing and movement */
    const sideOf = c => c.side == null ? (/(R|FR|BR)$/.test(c.id) ? 1 : -1) : c.side;
    const addRot = (r, id, x, y, z) => { r[id] = r[id] || { x: 0, y: 0, z: 0 }; r[id].x += x || 0; r[id].y += y || 0; r[id].z += z || 0; };
    function chainMotion(m, chain, actor, opts) {
        if (opts.motion) return opts.motion;
        const l = (m.limbs && m.limbs[chain.id]) || {};
        let motion = l.motion || 'auto';
        if (motion === 'auto') {
            const moving = (actor.speed || 0) > .15;
            if (actor.grounded === false) motion = 'jump';
            else motion = moving ? ((actor.speed > 3.2) ? 'run' : 'walk') : 'idle';
        }
        return motion;
    }
    S.pose = (m, actor, opts) => {
        actor = actor || {}; opts = opts || {};
        const t = opts.t != null ? opts.t : (actor.t || 0);
        const speed = +actor.speed || 0, moving = speed > .15;
        const phase = opts.phase != null ? opts.phase : (actor.phase != null && isFinite(actor.phase) ? actor.phase : t * (moving ? 4.6 : 1.8));
        const rots = {}, out = { rots, bob: 0, rootYaw: 0, rootRoll: 0, rootPitch: 0 };
        for (const chain of m.chains || []) {
            const l = (m.limbs && m.limbs[chain.id]) || {};
            const motion = chainMotion(m, chain, actor, opts);
            if (motion === 'spin') out.rootYaw = t * 2.2;
            const amp = clamp(l.amp == null ? 1 : +l.amp, 0, 2.5);
            const spd = clamp(l.speed == null ? 1 : +l.speed, .1, 4);
            const side = sideOf(chain), off = (+chain.offset || 0), ph = phase * spd + off;
            const J = chain.joints || [];
            const j0 = J[0], j1 = J[1];
            if (chain.kind === 'body') {
                if (motion === 'idle' || motion === 'still') addRot(rots, j0, Math.sin(t * 1.2) * .012, 0, Math.sin(t * .7) * .012);
                else if (motion === 'walk' || motion === 'run') { addRot(rots, j0, .02, Math.sin(ph) * .014, Math.sin(ph) * .035 * amp); out.bob += -Math.abs(Math.cos(ph)) * .018 * (motion === 'run' ? 1.7 : 1) * amp; out.rootPitch += (motion === 'run' ? .055 : .02); }
                else if (motion === 'float') { out.bob += Math.sin(t * 2) * .055 * amp; addRot(rots, j0, Math.sin(t * 1.4) * .03, 0, Math.sin(t * 1.1) * .03); }
                else if (motion === 'attack') { addRot(rots, j0, -.08, .22, 0); }
                if (opusize(chain, J) && motion !== 'idle') addRot(rots, j1, .015, 0, 0);
            } else if (chain.kind === 'head') {
                if (motion === 'idle' || motion === 'still') addRot(rots, j0, Math.sin(t * 1.1) * .025, Math.sin(t * .6) * .15, Math.sin(t * .43) * .02);
                else if (motion === 'walk' || motion === 'run') addRot(rots, j0, -.025, -Math.sin(ph) * .035, -Math.sin(ph) * .02);
                else if (motion === 'attack') addRot(rots, j0, -.12, .12, 0);
                else if (motion === 'wave') addRot(rots, j0, -.03, .12, .05);
                else if (motion === 'float') addRot(rots, j0, Math.sin(t * 1.7) * .05, Math.sin(t * .9) * .12, 0);
            } else if (chain.kind === 'arm' || chain.kind === 'wing') {
                const wing = chain.kind === 'wing';
                if (motion === 'idle' || motion === 'still') { addRot(rots, j0, Math.sin(t * 1.2) * .025, 0, side * (wing ? -.08 : -.035)); addRot(rots, j1, .08, 0, wing ? side * -.03 : 0); }
                else if (motion === 'walk' || motion === 'run') {
                    const k = motion === 'run' ? 1.6 : 1;
                    addRot(rots, j0, -Math.sin(ph) * .52 * amp * k, 0, side * (wing ? -.18 : -.045));
                    addRot(rots, j1, .18 + Math.abs(Math.sin(ph)) * .28 * k, 0, 0);
                    out.bob += -Math.abs(Math.cos(ph)) * .008 * amp * k;
                } else if (motion === 'wave') {
                    addRot(rots, j0, -.18, 0, side * (wing ? -.35 : -2.15));
                    addRot(rots, j1, 0, 0, side * (Math.sin(t * 7) * .35 + .15));
                } else if (motion === 'attack') {
                    addRot(rots, j0, -1.35 * amp, 0, side * -.08);
                    addRot(rots, j1, -.18, 0, 0);
                    addRot(rots, j0, 0, side * -.18, 0);
                } else if (motion === 'jump') {
                    addRot(rots, j0, -.65, 0, side * -.16); addRot(rots, j1, .38, 0, 0);
                } else if (motion === 'float') {
                    addRot(rots, j0, Math.sin(t * 1.8 + side) * .13, 0, side * -.28 - .06);
                    addRot(rots, j1, .12 + Math.sin(t * 1.4 + side) * .08, 0, 0);
                    out.bob += Math.sin(t * 2 + side) * .018;
                } else if (motion === 'kick') {
                    addRot(rots, j0, Math.sin(t * 1.3) * .04, 0, side * -.2); addRot(rots, j1, .2, 0, 0);
                } else if (motion === 'spin') { addRot(rots, j0, 0, 0, side * -.08); }
            } else if (chain.kind === 'leg') {
                if (motion === 'idle' || motion === 'still') { addRot(rots, j0, 0, 0, side * -.025); addRot(rots, j1, .055, 0, 0); }
                else if (motion === 'walk' || motion === 'run') {
                    const k = motion === 'run' ? 1.45 : 1;
                    addRot(rots, j0, -Math.sin(ph) * .58 * amp * k, 0, side * -.015);
                    addRot(rots, j1, .05 + Math.max(0, -Math.sin(ph)) * .7 * k, 0, 0);
                    out.bob += -Math.abs(Math.cos(ph)) * .014 * amp * k;
                } else if (motion === 'kick') {
                    addRot(rots, j0, -1.25 * amp, 0, 0); addRot(rots, j1, .12, 0, 0);
                } else if (motion === 'jump') {
                    addRot(rots, j0, side * .32, 0, 0); addRot(rots, j1, .72, 0, 0);
                } else if (motion === 'float') {
                    addRot(rots, j0, Math.sin(t * 1.3 + side) * .2, 0, side * -.12); addRot(rots, j1, .28, 0, 0);
                } else if (motion === 'attack') { addRot(rots, j0, .06, 0, 0); addRot(rots, j1, .12, 0, 0); }
            } else if (chain.kind === 'tail') {
                const sw = Math.sin(t * (motion === 'run' ? 5 : 2.1) + off) * (motion === 'still' ? 0 : .24) * amp;
                addRot(rots, j0, 0, sw, side * sw * .35); if (j1) addRot(rots, j1, 0, sw * .7, 0);
            }
        }
        /* joint limits (kit/nrvoxrig.js): every angle stays inside what the maker allowed, and a custom clip can replace the built-in motions */
        if (m.limits || opts.clip) {
            let VR = null; try { VR = (typeof require === 'function' && typeof module !== 'undefined') ? require('./nrvoxrig.js') : root.NRVoxRig; } catch (e) { VR = null; }
            if (VR) { const c = opts.clip && (m.clips || []).find(x => x.id === opts.clip); if (c) out.rots = VR.sample(m, c, (opts.t != null ? opts.t : (actor.t || 0)) * 1000); else if (m.limits) out.rots = VR.clampPose(m, out.rots); }
        }
        if (opts.motion && opts.motion !== 'still') {
            if (opts.motion === 'walk' || opts.motion === 'run') out.rootPitch += opts.motion === 'run' ? .04 : .015;
        }
        return out;
    };
    function opusize(chain, J) { return J.length > 1; }

    S.poseMatrices = (m, actor, opts) => {
        actor = actor || {}; opts = opts || {};
        const pose = S.pose(m, actor, opts);
        const scale = (+m.scale || 1) * (opts.scale || 1);
        const by = {}; for (const j of m.joints || []) by[j.id] = j;
        const root = (m.joints || []).find(j => j.parent == null) || { x: 0, y: 0, z: 0, id: 'root' };
        const yaw = (+actor.yaw || 0) + pose.rootYaw;
        const rootM = compose(trans([+actor.x || 0, (+actor.y || 0) + pose.bob * scale, +actor.z || 0]), compose(RY(yaw), compose(RZ(pose.rootRoll), compose(RX(pose.rootPitch), compose(scaleM(scale), trans([root.x, root.y, root.z]))))));
        const M = { [root.id]: rootM }, pos = { [root.id]: at(rootM, [0, 0, 0]) };
        const seen = new Set(), order = [];
        const walk = id => {
            if (seen.has(id)) return; seen.add(id);
            const j = by[id]; if (!j) return;
            if (j.parent != null) walk(j.parent);
            order.push(id);
        };
        for (const j of m.joints || []) walk(j.id);
        for (const id of order) {
            const j = by[id]; if (!j || j.parent == null) continue;
            const p = by[j.parent]; if (!p) continue;
            const d = [j.x - p.x, j.y - p.y, j.z - p.z];
            const r = (pose.rots && pose.rots[id]) || {};
            M[id] = compose(M[j.parent], compose(trans(d), euler(r)));
            pos[id] = at(M[id], [0, 0, 0]);
        }
        return { M, pos, pose, scale, root: root.id };
    };

    /* ------------------------------------------------------------------ block rendering */
    function face(R, p, colour) { R.quad(p[0], p[1], p[2], p[3], colour); }
    /* the wrap a block wears: a face texture on the head, the body atlas on the torso. They are ordinary images
       {w,h,data}, so a photo-derived face or a generated body wrap both work, and every 3D engine that draws this
       model gets them. */
    function blockBox(R, M, Mo, centre, size, colour, tex, uv) {
        const h = [size[0] / 2, size[1] / 2, size[2] / 2], c = at(M, centre);
        const ax = [Mo.m[0] * h[0], Mo.m[3] * h[0], Mo.m[6] * h[0]], ay = [Mo.m[1] * h[1], Mo.m[4] * h[1], Mo.m[7] * h[1]], az = [Mo.m[2] * h[2], Mo.m[5] * h[2], Mo.m[8] * h[2]];
        const v = [];
        for (const sz of [-1, 1]) for (const sy of [-1, 1]) for (const sx of [-1, 1]) v.push([c[0] + ax[0] * sx + ay[0] * sy + az[0] * sz, c[1] + ax[1] * sx + ay[1] * sy + az[1] * sz, c[2] + ax[2] * sx + ay[2] * sy + az[2] * sz]);
        const shade = (k) => [clamp(colour[0] * k, 0, 255), clamp(colour[1] * k, 0, 255), clamp(colour[2] * k, 0, 255)];
        const front = shade(1); const side = shade(.78); const back = shade(.62); const top = shade(1.12); const bottom = shade(.5);
        // indices: [sz][sy][sx]
        const q = (a, b, c2, d, col) => R.quad(v[a], v[b], v[c2], v[d], col);
        if (tex && tex.data && tex.w && R.texQuad) {
            /* the wrap covers the whole block face (the face texture is already padded with skin, like AKI's) */
            const U = uv || [0, 0, 1, 1], u0 = U[0] * tex.w, v0 = U[1] * tex.h, u1 = (U[0] + U[2]) * tex.w, v1 = (U[1] + U[3]) * tex.h;
            const quad = (a, b, c2, d, light) => R.texQuad(v[a], v[b], v[c2], v[d], tex, [[u0, v1], [u1, v1], [u1, v0], [u0, v0]], { light: light });
            quad(1, 3, 7, 5, .95); quad(0, 4, 6, 2, .7); quad(2, 6, 7, 3, .85); quad(0, 1, 5, 4, .85);
            q(4, 5, 7, 6, top); q(0, 2, 3, 1, bottom);
            return;
        }
        q(1, 3, 7, 5, front); q(0, 4, 6, 2, back); q(4, 5, 7, 6, top); q(0, 2, 3, 1, bottom);
        q(2, 6, 7, 3, side); q(0, 1, 5, 4, shade(.86));
    }
    /* decode the stored wraps once (browser) and keep the pixels on the model for every draw */
    const texCache = new WeakMap();
    S.textures = m => {
        if (!m) return {};
        if (texCache.has(m)) return texCache.get(m);
        const out = { face: S.raw(m.face), body: S.raw(m.body) };
        if (out.face && out.body) texCache.set(m, out);
        return out;
    };
    S.raw = w => {
        if (!w) return null;
        if (w.data && w.w) return w;
        if (typeof document === 'undefined' || !w.src) return null;
        const im = new Image(); im.src = w.src;
        return im.complete && im.naturalWidth ? (() => { const c = document.createElement('canvas'); c.width = im.naturalWidth; c.height = im.naturalHeight; const g = c.getContext('2d'); g.drawImage(im, 0, 0); return { w: c.width, h: c.height, data: g.getImageData(0, 0, c.width, c.height).data }; })() : null;
    };
    S.loadTextures = (m, done) => {
        if (!m) return done && done({});
        let left = 0, res = {};
        const finish = () => { if (--left <= 0) { done && done(res); } };
        ['face', 'body'].forEach(k => {
            const w = m[k]; if (!w || !w.src || (w.data && w.w)) { res[k] = S.raw(w); return; }
            if (typeof Image === 'undefined') { res[k] = null; return; }
            left++;
            const im = new Image();
            const got = () => { const c = document.createElement('canvas'); c.width = im.naturalWidth; c.height = im.naturalHeight; const g = c.getContext('2d'); g.drawImage(im, 0, 0); res[k] = { w: c.width, h: c.height, data: g.getImageData(0, 0, c.width, c.height).data }; if (left === 0) texCache.set(m, res); finish(); };
            im.onload = got; im.onerror = () => { res[k] = null; finish(); }; im.src = w.src;
        });
        if (!left) { texCache.set(m, res); done && done(res); }
    };
    S.draw = (R, actor, opts) => {
        opts = opts || {};
        const m = (opts.model || (actor && actor.style && actor.style.model) || (actor && actor.model));
        if (!m || !R) return false;
        const pm = S.poseMatrices(m, actor, opts);
        const scale = pm.scale;
        if (!opts.noShadow && R.shadow && actor) R.shadow(actor.x || 0, actor.y || 0, actor.z || 0, .34 * scale, .25);
        const rest = {}; for (const j of m.joints || []) rest[j.id] = j;
        for (const b of m.blocks || []) {
            if (b.hidden) continue;
            const M = pm.M[b.bone], j = rest[b.bone]; if (!M || !j) continue;
            const off = [(+b.pos[0] || 0) - j.x, (+b.pos[1] || 0) - j.y, (+b.pos[2] || 0) - j.z];
            const size = [(+b.size[0] || .01), (+b.size[1] || .01), (+b.size[2] || .01)];
            let Mo = M;
            if (b.align && j.parent) { const p = rest[j.parent]; if (p) { const a = Math.atan2(-(j.x - p.x), j.y - p.y); Mo = compose(M, RZ(a)); } }
            const tx = opts.textures || S.textures(m);
            const tex = b.id === 'head' ? tx.face : (b.id === 'torso' ? tx.body : null);
            const uv = b.id === 'torso' && m.body && m.body.uv && m.body.uv.torso ? m.body.uv.torso : null;
            blockBox(R, M, Mo, off, size, (b.color || [180, 180, 180]).slice(0, 3), tex, uv);
        }
        return true;
    };

    /* ------------------------------------------------------------------ engine assignment */
    S.actor = (m, o) => {
        o = o || {};
        const a = {
            x: o.x || 0, y: o.y || 0, z: o.z || 0, yaw: o.yaw || 0, speed: o.speed || 0, grounded: o.grounded !== false,
            t: o.t || 0, phase: o.phase, style: { model: m }, model: m
        };
        return a;
    };
    S.assign = (P, m, target) => {
        if (!P) return { ok: false, why: 'Open a project first.' };
        if (S.isObject(m) && target !== 'world') return { ok: false, why: 'That model is an object, not a character. Place it in a 3D map instead (the 3D platformer or side-scroller: “Place in the 3D world” in the builder, or the level builder’s Built model tool), or build a character for this game type.' };
        if (target === 'world') { const r = S.placeInLevel(P, m); return r.ok ? { ok: true, where: 'the 3D world' } : r; }
        if (!P.arcade) return { ok: false, why: 'This project has no 3D game to put the model in. Open a 3D game type first.' };
        P.arcade.cfg = P.arcade.cfg || {};
        const cfg = P.arcade.cfg;
        target = target || m.target || 'hero';
        if (target === 'hero' || target === 'both') {
            cfg.heroStyle = Object.assign({}, cfg.heroStyle || {}, { model: clone(m) });
            if (!m.role || m.role === 'enemy') m.role = 'hero';
        }
        if (target === 'enemy' || target === 'both') {
            cfg.enemyModel = clone(m);
            if (!m.role || m.role === 'hero') m.role = 'enemy';
        } else if (/^enemy:/.test(target)) {
            const type = target.slice(6);
            cfg.enemyModels = Object.assign({}, cfg.enemyModels || {});
            cfg.enemyModels[type] = clone(m);
            if (!m.role || m.role === 'hero') m.role = 'enemy';
        }
        m.target = target;
        return { ok: true, where: target === 'hero' ? 'hero' : target === 'both' ? 'hero and enemies' : /^enemy:/.test(target) ? target.slice(6) + ' enemies' : 'all enemies' };
    };

    if (typeof module !== 'undefined') module.exports = S; else root.NRSprite3D = S;
})(typeof window !== 'undefined' ? window : globalThis);
