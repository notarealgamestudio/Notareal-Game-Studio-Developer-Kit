#!/usr/bin/env python3
"""Generates build/text.s: mission data, waves, dialogue scripts, codex, mess hall, stat tables."""
import os, textwrap
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build')
out = []
def L(s=''): out.append(s)
def asm_str(s):
    s = s.replace('\\', '').replace('"', "'")
    return '"' + s + '"'
def strz(label, s):
    L('%s:' % label); L('  .db %s, 0' % asm_str(s))
def wrap(s, w=28):
    lines = textwrap.wrap(s, w)
    assert len(lines) <= 3, (s, lines)
    return '\\n'.join(lines)

SPK = {'KANE': 0, 'VOSS': 1, 'MERCER': 2, 'REYES': 3, 'BROOKS': 4, 'YOU': 5, 'UNKNOWN': 6, 'HQ': 7}
SPK_NAMES = ['CMDR. KANE', 'DR. VOSS', 'SGT. MERCER', 'CPL. REYES', 'BROOKS', 'HOUND', 'UNKNOWN', 'OUTPOST ZERO']
def script(label, lines):
    L('%s:' % label)
    for who, text in lines:
        t = wrap(text).replace('\\n', '", 10, "')
        L('  .db %d, "%s", 0' % (SPK[who], t))
    L('  .db $FF')

# ------------------------------------------------------------------ missions
MISSIONS = [
 dict(name='FIRST CONTACT', loc='ABANDONED CHECKPOINT', obj='RECOVER THE RELAY', theme=0, mode=1, boss=0, objt=1,
      enemies=[0, 1, 2, 4], elite=9, music=2, reward=(6, 2, 1, 1),
      brief=[('KANE', 'Hounds, listen up. Checkpoint Echo went dark nine days ago.'), ('KANE', 'Their relay holds the last data the patrol sent. I want it back.'),
             ('REYES', 'I will be on comms the whole way. Try not to make me listen to you die.'), ('MERCER', 'Welcome to the Hounds, rookie. Stay behind the shield.'),
             ('YOU', 'Copy that.')],
      radio=['Contact front! Infected, lots of them.', 'Movement on your six. And no, it is not friendly. I checked.', 'Relay signal is close. Push through!', 'Big contact ahead... that thing was one of ours.'],
      debrief=[('REYES', 'Command, we have recovered the relay.'), ('KANE', 'What did you find?'), ('REYES', "The last transmission wasn't a distress call. It was coordinates."),
               ('MERCER', 'Someone was telling them where to go.')]),
 dict(name='DEAD FREQUENCY', loc='SUBWAY COMMS HUB', obj='RESTORE POWER', theme=1, mode=1, boss=1, objt=2,
      enemies=[0, 3, 2, 5], elite=9, music=2, reward=(5, 3, 2, 1),
      brief=[('KANE', 'The subway hub still routes half the military frequencies in the sector.'), ('VOSS', 'If we restore power we can listen to their network. I need that data.'),
             ('REYES', 'Lights are out down there. Flashlights on, Hounds.')],
      radio=['Mercer: I hate tunnels.', 'You: You hate everything.', 'Mercer: No. I like ammunition. We are about to run out.', 'Hold the console until the power is back!'],
      debrief=[('VOSS', 'The frequency is full of patterns. They are talking to each other.'), ('KANE', 'Then we learn their language. Good work.')]),
 dict(name='CITY OF ASHES', loc='RUINED CITY', obj='REACH THE SURVIVOR', theme=2, mode=1, boss=2, objt=1,
      enemies=[0, 1, 6, 7], elite=10, music=2, reward=(6, 3, 2, 1),
      brief=[('REYES', "I've got human life signs."), ('KANE', 'How many?'), ('REYES', 'One.'), ('MERCER', "Then we're going in for one.")],
      radio=['Watch the rooftops. Something is moving up there.', 'Spitters! Keep moving, do not let them pin you.', 'Survivor is two blocks east.', 'It is coming down from above!'],
      debrief=[('VOSS', 'She says the infected took her family underground. Alive.'), ('MERCER', 'Alive is worse. Alive means they want something.')]),
 dict(name='PROJECT EDEN', loc='BIO RESEARCH FACILITY', obj='SEARCH THE LABS', theme=1, mode=2, boss=3, objt=0,
      enemies=[0, 1, 6, 4], elite=10, music=2, reward=(4, 5, 3, 2),
      brief=[('VOSS', 'Project Eden. A government lab sealed before the arrival.'), ('VOSS', 'This facility was operational before the first attack.'),
             ('YOU', "You're telling me we knew?"), ('VOSS', "I'm telling you somebody knew.")],
      radio=['Lab one clear. Doors are opening.', 'Containment breach in the next wing.', 'Something big in the final chamber. It is regenerating!', ''],
      debrief=[('VOSS', 'The Experiment... the records say it was a volunteer.'), ('MERCER', 'Four missions. Four nightmares. And we are still breathing.'),
               ('YOU', 'You sound disappointed.'), ('MERCER', 'I am beginning to think the universe has a sense of humor.')]),
 dict(name='FROZEN HELL', loc='NORTHERN AIRBASE', obj='RECOVER THE FLIGHT DATA', theme=3, mode=1, boss=4, objt=3,
      enemies=[1, 2, 8, 3], elite=9, music=2, reward=(6, 4, 3, 2),
      brief=[('KANE', 'A transport went down at the northern airbase. Its flight recorder survived.'), ('REYES', 'Storm is closing in. You have one window.')],
      radio=['Mercer: You ever notice how everything out here wants to kill us?', 'You: Hostile environment.', 'Mercer: No. It is personal.', 'Sonic signature! Cover your ears!'],
      debrief=[('REYES', 'Flight data shows the transport was carrying samples. From Eden.'), ('KANE', 'Then someone moved the infection on purpose.')]),
 dict(name='THE HIVE', loc='UNDERGROUND COLONY', obj='DESTROY THE TRANSMITTER', theme=4, mode=1, boss=5, objt=3,
      enemies=[3, 7, 5, 8], elite=11, music=2, reward=(4, 6, 4, 2),
      brief=[('VOSS', 'The signal is coming from beneath the old quarry. A colony.'), ('KANE', 'Burn it down, Hounds.')],
      radio=['It is warm down here. Like breathing.', "Voss: This isn't a nest.", 'Kane: Then what is it?', 'Voss: A transmitter.'],
      debrief=[('VOSS', 'The colony was relaying orders. Something higher is giving them.'), ('REYES', 'And we just made it angry.')]),
 dict(name='LAST TRANSMISSION', loc='STRATEGIC FACILITY', obj='FIND THE SIGNAL SOURCE', theme=5, mode=2, boss=6, objt=0,
      enemies=[1, 2, 10, 9], elite=11, music=2, reward=(5, 5, 5, 3),
      brief=[('REYES', 'Something just answered our emergency broadcast.'), ('KANE', 'Friendly?'), ('REYES', 'It used your voice, sir.'), ('KANE', 'Then it is a trap. Spring it anyway.')],
      radio=['Sector one clear. It knew we were coming.', 'Commander signatures. Alien elites!', 'The signal source is inside. It is waiting for us.', ''],
      debrief=[('REYES', 'The Harbinger was coordinating the whole sector.'), ('VOSS', 'Its death showed us the way to their command structure.')]),
 dict(name='THE LAST HOPE', loc='ALIEN COMMAND STRUCTURE', obj='DESTROY THE OVERMIND', theme=5, mode=1, boss=7, objt=1,
      enemies=[9, 10, 8, 7], elite=11, music=3, reward=(8, 8, 8, 4),
      brief=[('KANE', 'Hounds, we have one shot. Make it count.'), ('MERCER', "That's the sound of humanity refusing to die."), ('YOU', "Then let's finish this!"), ('KANE', 'For Earth. HOUNDS, ATTACK!')],
      radio=['The whole structure is alive. Keep moving!', 'Their command signal is spiking!', 'Overmind ahead. This is it!', 'The reactor is destabilizing!'],
      debrief=[('REYES', 'The infected are dropping! All of them!'), ('KANE', 'It is over. Bring them home, Mercer.'), ('VOSS', 'Not over. Just quiet.')]),
 # ---------------- COVERT OPS (unlocked after the campaign): stealth extractions inside occupied buildings
 dict(name='CO1 SILENT FLOOR', loc='MERIDIAN OFFICE TOWER', obj='EXTRACT 3 SURVIVORS', theme=6, mode=2, boss=0, objt=9,
      enemies=[10, 9, 10, 9], elite=10, music=2, reward=(6, 4, 4, 3),
      brief=[('KANE', 'Covert Ops, Hounds. Three civilians are hiding on the twelfth floor.'), ('VOSS', 'Alien sentries patrol the halls. They see in a cone ahead of them.'),
             ('REYES', 'Stay out of sight. Hide behind cover, or inside the closets. A opens them.'), ('MERCER', 'Sneak up behind one and press B. Quietly.'),
             ('VOSS', 'Survivors are locked in cells. A warden guards the key.'),
             ('MERCER', 'No closet? A puts you under a cardboard box. Freeze!'),
             ('KANE', 'One shot and the whole floor knows you are there. If they spot you, we abort.')],
      radio=['Sentries ahead. Use the walls.', 'The warden turns every few seconds. Time it.', 'Extraction is open. Go!', ''],
      debrief=[('REYES', 'Three civilians out, not a shot fired.'), ('MERCER', 'Ghosts. I could get used to this.')]),
 dict(name='CO2 GLASS CORRIDOR', loc='RESEARCH ANNEX', obj='EXTRACT 3 SURVIVORS', theme=6, mode=2, boss=0, objt=9,
      enemies=[10, 9, 10, 9], elite=10, music=2, reward=(6, 5, 4, 3),
      brief=[('VOSS', 'The annex staff barricaded themselves in the labs.'), ('REYES', 'More patrols this time. Watch their routes before you move.')],
      radio=['Patrol rotation is tight here.', 'Hold in a closet until it passes.', 'All out. Extraction is open!', ''],
      debrief=[('VOSS', 'The scientists confirm it. The aliens are cataloguing us.'), ('KANE', 'Then we stop being easy to find.')]),
 dict(name='CO3 DARK ARCHIVE', loc='CITY RECORDS HALL', obj='EXTRACT 3 SURVIVORS', theme=6, mode=2, boss=0, objt=9,
      enemies=[10, 9, 10, 9], elite=10, music=2, reward=(7, 5, 5, 3),
      brief=[('KANE', 'The records hall has survivors and files we need.'), ('MERCER', 'Lizards are on patrol. They are fast. Do not let them turn around.')],
      radio=['Quiet. Something is pacing the stacks.', 'Second survivor located.', 'That is everyone. Get to the exit!', ''],
      debrief=[('REYES', 'Files recovered, survivors safe.'), ('VOSS', 'The archive lists every shelter in the city. They were hunting the list.')]),
 dict(name='CO4 NIGHT SHIFT', loc='ORBITAL RELAY STATION', obj='EXTRACT 3 SURVIVORS', theme=6, mode=2, boss=0, objt=9,
      enemies=[10, 9, 10, 9], elite=10, music=3, reward=(9, 7, 7, 5),
      brief=[('KANE', 'Last covert op. The relay crew is trapped under a full garrison.'), ('YOU', 'Full garrison, no shooting.'), ('MERCER', 'Now you are getting it, rookie.')],
      radio=['Heavy patrols. Patience.', 'Crew located. Keep low.', 'Everyone is out. Extraction is open!', ''],
      debrief=[('KANE', 'Crew home. The Vertibird is up.'), ('KANE', 'From today, you wear the Foxhound patch.'),
               ('MERCER', 'Solid Hound medal. Beaten by a box!'), ('VOSS', 'Two new skins are in your locker.')]),
]
L('; generated by make_text.py')
L('MISSION_COUNT = %d' % len(MISSIONS))
for i, m in enumerate(MISSIONS):
    strz('mis_name_%d' % i, m['name']); strz('mis_loc_%d' % i, m['loc']); strz('mis_obj_%d' % i, m['obj'])
    script('mis_brief_%d' % i, m['brief']); script('mis_debrief_%d' % i, m['debrief'])
    for k, r in enumerate(m['radio']):
        who = 3
        txt = r
        for nm in ('Mercer', 'You', 'Voss', 'Kane'):
            if r.startswith(nm + ':'):
                who = SPK[nm.upper()]; txt = r.split(':', 1)[1].strip()
        lines = textwrap.wrap(txt, 29)[:2]
        L('mis_radio_%d_%d:' % (i, k)); L('  .db %d, "%s", 0' % (who, '", 10, "'.join(l.replace('"', "'") for l in lines) if lines else ''))
L('mis_name_ptrs:'); L('  .dw ' + ','.join('mis_name_%d' % i for i in range(len(MISSIONS))))
L('mis_loc_ptrs:'); L('  .dw ' + ','.join('mis_loc_%d' % i for i in range(len(MISSIONS))))
L('mis_obj_ptrs:'); L('  .dw ' + ','.join('mis_obj_%d' % i for i in range(len(MISSIONS))))
L('mis_brief_ptrs:'); L('  .dw ' + ','.join('mis_brief_%d' % i for i in range(len(MISSIONS))))
L('mis_debrief_ptrs:'); L('  .dw ' + ','.join('mis_debrief_%d' % i for i in range(len(MISSIONS))))
L('mis_radio_ptrs:')
for i in range(len(MISSIONS)): L('  .dw ' + ','.join('mis_radio_%d_%d' % (i, k) for k in range(4)))
# mission record: 16 bytes
L('mis_tab:')
for m in MISSIONS:
    L('  .db %d,%d,%d,%d, %d,%d,%d,%d, %d,%d, %d,%d,%d,%d, 0,0' % (m['theme'], m['mode'], m['boss'], m['objt'], *m['enemies'], m['elite'], m['music'], *m['reward']))
# waves: per mission 4 sections x 3 waves, each wave = 4 bytes (typeA cntA typeB cntB) ; type $FF = elite slot
L('mis_waves:')
for mi, m in enumerate(MISSIONS):
    e = m['enemies']; el = m['elite']
    base = 3 + mi // 2
    for s in range(4):
        if mi >= 8:      # covert ops: no waves, only the patrols placed by the level
            L('  .db 0,0,0,0, 0,0,0,0, 0,0,0,0'); continue
        w1 = (e[0], base + s, e[1], 1 + s // 2)
        w2 = (e[2], 2 + s, e[0], base)
        w3 = (e[3], 1 + s // 2, el, 1 if s >= 1 else 0)
        L('  .db %d,%d,%d,%d, %d,%d,%d,%d, %d,%d,%d,%d' % (*w1, *w2, *w3))

# ------------------------------------------------------------------ hub conversations (gated by missions completed)
MESS = {
 'MERCER': [(0, [('MERCER', 'You new around here?'), ('YOU', 'Something like that.'), ('MERCER', "Don't eat the green stuff."), ('YOU', "What's wrong with it?"), ('MERCER', 'Nobody knows. It was green yesterday, too.')]),
            (2, [('MERCER', 'You did good out there. Do not let it go to your head.'), ('MERCER', 'Heads are what the infected go for first.')]),
            (4, [('MERCER', 'Four missions. Four nightmares. And we are still breathing.'), ('YOU', 'You sound disappointed.'), ('MERCER', 'I am beginning to think the universe has a sense of humor.')]),
            (6, [('MERCER', 'When this is over I am going to sleep for a week.'), ('MERCER', 'Then I am going to find something that is not green and eat it.')])],
 'REYES': [(0, [('REYES', 'I run comms and intel. If I say move, you move.'), ('REYES', 'If I say run... you are already too late.')]),
           (3, [('REYES', 'The signals are getting organised. Like a chain of command.'), ('YOU', 'They have officers?'), ('REYES', 'They have something.')]),
           (6, [('REYES', 'I keep hearing the commander voice in the static.'), ('REYES', 'Tell me that is just fatigue, rookie.')])],
 'BROOKS': [(0, [('BROOKS', 'Imagine what happens when I attach this alien power cell to a shotgun.'), ('YOU', 'It explodes?'), ('BROOKS', 'Only if you do it wrong.')]),
            (2, [('BROOKS', 'Bring me blueprints and I can build you something with real teeth.')]),
            (5, [('BROOKS', 'Alien tissue makes a fantastic armor liner. Do not ask how I know.')])],
 'VOSS': [(0, [('VOSS', 'They retain fragments of neurological activity.'), ('YOU', 'Meaning?'), ('VOSS', 'Somewhere inside that thing... there may still be a person.')]),
          (1, [('VOSS', "The infection isn't killing them. It's repurposing them.")]),
          (4, [('VOSS', 'Eden was not an accident. I intend to find out who signed off on it.')])],
 'KANE': [(0, [('KANE', 'Outpost Zero is the last confirmed clean base on this continent.'), ('KANE', 'Every person here is alive because the Hounds keep going out there.')]),
          (3, [('KANE', 'Somebody knew about Eden. When we find out who, they answer to me.')]),
          (7, [('KANE', 'Whatever happens next, it has been an honour, Hound.')])],
}
MESS_ORDER = ['MERCER', 'REYES', 'BROOKS', 'VOSS', 'KANE']
for ci, who in enumerate(MESS_ORDER):
    for k, (gate, lines) in enumerate(MESS[who]):
        script('talk_%d_%d' % (ci, k), lines)
L('talk_tab:')   # per character: up to 4 entries (gate byte, ptr word) padded
for ci, who in enumerate(MESS_ORDER):
    ents = MESS[who] + [(99, None)] * (4 - len(MESS[who]))
    for k, (g, lines) in enumerate(ents):
        L('  .db %d' % g); L('  .dw %s' % ('talk_%d_%d' % (ci, k) if lines else '0'))

# ------------------------------------------------------------------ codex
CODEX = [
 ('INFECTED CIVILIAN', 'Baseline horde host. Slow, relentless, never alone.'),
 ('INFECTED SOLDIER', 'Former military. Gear makes it tougher to put down.'),
 ('RUNNER', 'Fast flanker. Lunges from the edge of the screen.'),
 ('CRAWLER', 'Low ambusher. Fast and hard to see coming.'),
 ('EXPLODER', 'Bloated host. Swells and bursts when close. Shoot early.'),
 ('SCREAMER', 'Its cry draws the horde. Kill it first.'),
 ('SPITTER', 'Lobs corrosive bile from range. Keep moving.'),
 ('STALKER', 'Hides in shadow until it is close enough to strike.'),
 ('BRUTE', 'Armoured heavy infected. Massive health, crushing blows.'),
 ('ALIEN HUNTER', 'Wickbroke melee unit. Leaps across the battlefield.'),
 ('ALIEN GUARD', 'Armoured Wickbroke with a plasma arm. Holds the line.'),
 ('ALIEN COMMANDER', 'Elite tactician. Teleports and directs the swarm.'),
 ('RAVAGER', 'A soldier fused with alien tissue. Charges and slams.'),
 ('BURROWER', 'Tunnelling worm. Watch the ground for tremors.'),
 ('WIDOW', 'Attacks from above and births smaller organisms.'),
 ('EXPERIMENT', 'Eden subject. Regenerates unless damage is sustained.'),
 ('HOWLER', 'Quadruped predator with a sonic shriek.'),
 ('BROODMOTHER', 'Spawning organism. Its central organ is the weak point.'),
 ('HARBINGER', 'Alien commander. Teleports and mimics human voices.'),
 ('OVERMIND', 'Local command organism of the Wickbroke network.'),
]
for i, (n, d) in enumerate(CODEX):
    strz('codex_n_%d' % i, n); L('codex_d_%d:' % i); L('  .db "%s", 0' % wrap(d, 28).replace('\\n', '", 10, "'))
L('codex_n_ptrs:'); L('  .dw ' + ','.join('codex_n_%d' % i for i in range(len(CODEX))))
L('codex_d_ptrs:'); L('  .dw ' + ','.join('codex_d_%d' % i for i in range(len(CODEX))))
L('CODEX_COUNT = %d' % len(CODEX))

# ------------------------------------------------------------------ names
for i, n in enumerate(SPK_NAMES): strz('spk_%d' % i, n)
L('spk_ptrs:'); L('  .dw ' + ','.join('spk_%d' % i for i in range(len(SPK_NAMES))))
CLASSES = ['ASSAULT', 'TECH', 'SPECIALIST', 'SUPPORT']
for i, n in enumerate(CLASSES): strz('cls_%d' % i, n)
L('cls_ptrs:'); L('  .dw ' + ','.join('cls_%d' % i for i in range(4)))
CLS_DESC = ['TANK. SHIELD + PISTOL.\nR: RUSH   X: POISON SHOT', 'TEAM SUPPLY. FAST RELOAD.\nR: SENTRY X: AMMO SUPPLY',
            'ONE MAN ARMY. HEALS.\nR: HEAL   X: SMOKE GRENADE', 'TOP DAMAGE, LOW DEFENSE.\nR: SCAN   X: FREEZE GRENADE']
for i, d in enumerate(CLS_DESC): L('cls_desc_%d:' % i); L('  .db "%s", 0' % d.replace('\n', '", 10, "'))
L('cls_desc_ptrs:'); L('  .dw ' + ','.join('cls_desc_%d' % i for i in range(4)))
SKILL = ['RUSH', 'SENTRY GUN', 'HP RECOVERY', 'ENEMY DETECT']; GADGET = ['POISON SHOT', 'AMMO SUPPLY', 'SMOKE GRENADE', 'FREEZE GRENADE']
for i in range(4): strz('skill_%d' % i, SKILL[i]); strz('gadget_%d' % i, GADGET[i])
L('skill_ptrs:'); L('  .dw ' + ','.join('skill_%d' % i for i in range(4)))
L('gadget_ptrs:'); L('  .dw ' + ','.join('gadget_%d' % i for i in range(4)))
WEAPONS = [  # name short dmg cd mag res reload speed pellets spread life sfx flags bullet
 ('ASSAULT RIFLE', 'AR', 10, 6, 30, 180, 70, 128, 1, 0, 40, 0, 0, 0),
 ('SHOTGUN', 'SG', 9, 24, 8, 48, 90, 112, 5, 24, 16, 1, 0, 1),
 ('SNIPER RIFLE', 'SR', 60, 40, 5, 30, 110, 192, 1, 0, 40, 2, 1, 2),
 ('MINIGUN', 'MG', 7, 3, 90, 360, 140, 128, 1, 12, 36, 3, 0, 0),
 ('GRENADE LAUNCHER', 'GL', 45, 36, 6, 24, 120, 72, 1, 0, 60, 4, 6, 3),
 ('SHIELD PISTOL', 'SP', 14, 10, 14, 999, 50, 128, 1, 0, 36, 5, 0, 0),   # assault's signature: frontal shield
 ('X9 RAILGUN', 'RG', 34, 12, 16, 96, 80, 224, 1, 0, 44, 2, 1, 2),     # veteran medal reward
]
for i, w in enumerate(WEAPONS): strz('wep_n_%d' % i, w[0]); strz('wep_s_%d' % i, w[1])
L('wep_n_ptrs:'); L('  .dw ' + ','.join('wep_n_%d' % i for i in range(len(WEAPONS))))
L('wep_s_ptrs:'); L('  .dw ' + ','.join('wep_s_%d' % i for i in range(len(WEAPONS))))
L('; weapon record 16 bytes: dmg cd mag res(w) reload speed pellets spread life sfx flags bullet pad')
L('wep_tab:')
for w in WEAPONS:
    dmg, cd, mag, res, rel, spd, pel, spr, life, sfx, fl, bul = w[2:]
    L('  .db %d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,0,0,0' % (dmg, cd, mag, res & 0xFF, res >> 8, rel, spd, pel, spr, life, sfx, fl, bul))
# class record 8 bytes: hp, speed(12.4), armor%, default primary, skill cd(sec), gadget cd(sec), dmg mult (x/8), reload mult(x/8)
L('cls_tab:')
L('  .db 120, 20, 30, 5, 12, 10, 8, 8')    # assault: shield pistol, rush (+sonic wave), poison shot
L('  .db 100, 21, 15, 4, 20, 18, 8, 5')    # tech: grenade launcher, sentry gun, ammo supply, fast reload
L('  .db 100, 21, 10, 3, 18, 14, 8, 8')    # specialist: minigun, heal, smoke
L('  .db 80, 22, 0, 2, 15, 14, 11, 8')     # support: sniper, scan, freeze, +dmg
# enemy record 16 bytes: hp, speed, dmg, w, h, pal, behaviour, salvage chance, codex, xp, frames-kind, wide, pad...
ENEMY = [  # name hp spd dmg w h pal beh drop
 (30, 10, 8, 6, 28, 2, 0, 10), (55, 10, 10, 6, 28, 2, 0, 20), (22, 26, 7, 6, 26, 2, 1, 10), (20, 22, 6, 7, 18, 2, 2, 10),
 (35, 9, 30, 7, 28, 2, 3, 25), (30, 8, 4, 6, 28, 2, 4, 30), (30, 9, 8, 6, 28, 2, 5, 25), (40, 18, 14, 6, 28, 2, 6, 30),
 (260, 7, 22, 12, 30, 2, 7, 60), (80, 24, 14, 6, 28, 3, 8, 50), (120, 8, 12, 6, 30, 3, 9, 60), (200, 10, 16, 6, 30, 3, 10, 100),
]
L('enemy_tab:')
for i, e in enumerate(ENEMY):
    hp, spd, dmg, w, h, pal, beh, drop = e
    L('  .db %d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,0,0,0,0,0' % (hp & 0xFF, hp >> 8, spd, dmg, w, h, pal, beh, drop, i, 1 if i == 8 else 0))
L('ENEMY_TYPES = %d' % len(ENEMY))
BOSS = [  # hp, attack pattern ids phase1 (4), phase2 (4), w,h(px), y-offset, pal
 (2200, (0, 1, 0, 6), (0, 1, 2, 6)), (2400, (4, 2, 4, 6), (4, 2, 4, 2)), (2500, (5, 2, 3, 6), (5, 3, 2, 5)), (2800, (0, 7, 3, 6), (7, 0, 3, 7)),
 (3000, (8, 0, 8, 6), (8, 0, 8, 1)), (3200, (2, 3, 2, 6), (2, 3, 3, 2)), (3400, (9, 3, 9, 6), (9, 3, 2, 9)), (4200, (3, 2, 8, 6), (3, 2, 8, 9)),
]
L('boss_tab:')
for hp, p1, p2 in BOSS:
    L('  .db %d,%d, %d,%d,%d,%d, %d,%d,%d,%d, 0,0,0,0,0,0' % (hp & 0xFF, hp >> 8, *p1, *p2))
# Ending + credits
script('ending_script', [('REYES', 'Signal collapse confirmed. The infected are dropping across the sector.'), ('KANE', 'Outpost Zero, this is Kane. The Hounds did it.'),
                         ('MERCER', 'Told you, rookie. Stay behind the shield.'), ('VOSS', 'Earth has a chance now. A real one.')])
script('postcredit_script', [('HQ', 'Deep-space signal detected...'), ('UNKNOWN', 'Harvest unsuccessful. Prepare the second arrival.')])
L('credits_text:')
L('  .db "HOUNDS: RELOADED", 10, 10, "AN UNOFFICIAL FAN DEMAKE", 10, "INSPIRED BY HOUNDS:", 10, "THE LAST HOPE (2016)", 10, 10, "NOT ENDORSED BY THE", 10, "ORIGINAL DEVELOPERS", 10, 10, "ALL ART, MUSIC AND CODE", 10, "NEWLY CREATED", 0')
L('fan_notice:')
L('  .db "UNOFFICIAL FAN PROJECT", 10, 10, "INSPIRED BY HOUNDS:", 10, "THE LAST HOPE", 10, 10, "NOT AFFILIATED WITH OR", 10, "ENDORSED BY THE ORIGINAL", 10, "DEVELOPERS OR PUBLISHER", 0')
open(os.path.join(B, 'text.s'), 'w').write('\n'.join(out) + '\n')
print('text.s lines', len(out))
