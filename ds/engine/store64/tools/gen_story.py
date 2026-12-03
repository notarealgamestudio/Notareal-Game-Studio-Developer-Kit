#!/usr/bin/env python3
"""Generates ../source/store_story.h: the 13 chapters of Convenience Store 64 as data, from say.json (every SAY() line of the GB game's story files).
Script entries are (who, text) or ('@CMD', arg):  @CARD n chapter card | @CASH n | @PHONE from|text | @CHOICE a|b|c (the pick is kept; @IF r,n skips the next n entries unless the pick was r) |
@SLEEP | @ROOM theme | @LEAVE | @STARS n | @SET k=v | @SKIPIF k,v,n | @END.   Beats say where to go next."""
import json, re, sys, os
here = os.path.dirname(os.path.abspath(__file__))
D = json.load(open(os.path.join(here, 'say.json')))
def clean(t):
    t = t.replace('\\n', ' ').replace('\\"', '"').replace("\\'", "'")
    t = re.sub(r'\s+', ' ', t).strip()
    return t
def X(f, i):
    w, t = D[f][i]
    t = clean(t)
    w = w.strip()
    m = re.match(r'\((text|tinychat|phone)\)\s*(.*)', t)
    if m: w = w + ' (' + m.group(1).upper() + ')'; t = m.group(2)
    return (w, t)
def S(f, *idx):
    out = []
    for i in idx:
        if isinstance(i, tuple): out.append(i)
        elif isinstance(i, str): out.append((i, ''))
        else: out.append(X(f, i))
    return out
def split(w, t, n=170):
    if len(t) <= n: return [(w, t)]
    parts = re.split(r'(?<=[.!?])\s+', t); out = []; cur = ''
    for p in parts:
        if cur and len(cur) + len(p) + 1 > n: out.append((w, cur)); cur = p
        else: cur = (cur + ' ' + p).strip()
    if cur: out.append((w, cur))
    return out
def BR(r, lines): return ('@BR', (r, lines))

R = 'lw_story_ch1.c'; ST = 'lw_story.c'; C6 = 'lw_story_ch6.c'; C8 = 'lw_ch8.c'; C9 = 'lw_ch9.c'; C10 = 'lw_ch10.c'; C11 = 'lw_ch11.c'; EN = 'lw_end.c'; SD = 'lw_side.c'; SV = 'lw_story_steve.c'; CA = 'lw_case.c'
A = lambda t: ('AUSTIN', t)
SC = {}
SC['intro'] = [('@CARD', '0'), ('@PHONE', 'STEVE|Sharma Spice got robbed. Go see Mr. Sharma. -S'), ('', 'LAKEWOOD, WA. SOUTH TACOMA WAY.')]
SC['sharma1'] = [('MR. SHARMA', 'Austin! They took the register and a whole case of cardamom. Who steals cardamom?'), X(R, 39), ('MR. SHARMA', 'The police say it is petty. Prove it is not. Catch three thieves at your own store.')]
SC['sharma2'] = [('MR. SHARMA', 'Three? Then it is not just me. Somebody is testing this whole street.'), X(R, 40), ('@CASH', '50')]
SC['pandit'] = S(R, 43, 44, 45) + [('@PHONE', 'DR. O. VANE|Your first session is today. Bridgeport Way, south shore of Gravelly Lake.'), ('@CARD', '1')]
SC['vane1'] = S(R, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10) + [('@CHOICE', 'Just Austin|Always watched|I do not know'), BR(0, [X(R, 12)]), BR(1, [X(R, 14)]), BR(2, [('DR. VANE', 'Honest. Hold on to that.')])] + S(R, 17, 18, 20, 21) + [('@PHONE', 'STEVE|ICW Throwdown Friday. You better be front row. -S'), ('@CARD', '2')]
SC['mom'] = S(ST, 1, 12, 11) + [('@SLEEP', '8')] + [('', 'NIGHTMARES.'), ('', 'PARANOIA.'), ('', "SCRIPTS I DON'T REMEMBER AGREEING TO."), X(SV, 4)]
SC['van'] = S(ST, 3, 4) + S(ST, 6, 7)
SC['anand'] = S(R, 48, 49, 50, 51, 52)
SC['vane2'] = S(R, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37) + [('@CARD', '3')]
SC['pole'] = S(ST, 14, 15) + S(CA, 5, 6, 7, 8, 9)
SC['basement'] = S(ST, 2) + [X(C9, 11)] + S(ST, 22, 23) + [('GRAVE', 'You are the store guy. The one from the video. Sit. We have been watching you watch us.'), A('Who put the camera on my door?'), ('GRAVE', 'Everybody. Nobody. That is the whole point of a set.')]
SC['hdl'] = S(R, 46, 47) + S(SV, 32) + [('PANDIT-JI', 'Thursday at the mandir. Every shopkeeper on the road. We are calling it the Hindu Defense League.'), ('@CARD', '4')]
SC['teo'] = S(C6, 0, 1) + [('@CHOICE', 'Take the deal|Refuse|Who sends you?'), BR(0, [X(C6, 2)]), BR(1, [X(C6, 3)]), BR(2, [X(C6, 4)])]
SC['price'] = S(C6, 9, 10, 11, 12, 13, 14) + [('@CARD', '5')]
SC['envelope'] = S(C6, 6, 7, 8) + [('@CASH', '150')]
SC['deliver'] = [A("Price sent this. He said discreetly."), ('DR. VANE', 'Of course he did. Everyone invests in you, Austin. Some of us just do it in person.'), ('@CARD', '6')]
SC['dani'] = S(C6, 24, 25, 26, 28, 29, 30) + [('@CHOICE', 'Forgive her|Leave it there|Say goodbye'), BR(0, [X(C6, 32)]), BR(1, [X(C6, 31)]), BR(2, [X(C6, 23)])]
SC['loft'] = S(C6, 36, 37, 38, 39, 41, 42) + [('@ROOM', 'loft')] + S(C6, 43, 44, 45, 46, 47, 49, 50, 51, 52, 53) + [('@LEAVE', '')]
SC['seatac'] = S(C6, 34, 35) + [('@CASH', '-100'), X(SV, 11), ('@CARD', '7')]
SC['hotel1'] = [('@ROOM', 'hotel')] + S(C8, 13, 14, 15, 16, 17, 18, 19, 20, 0, 1, 2, 3, 4) + [('@CHOICE', 'Tear it down|Leave the string up|Ask Ben'), BR(0, [X(C8, 6)]), BR(1, [X(C8, 7)]), BR(2, [X(C8, 24)])] + S(C8, 8, 12, 21, 22, 26) + [('@LEAVE', ''), ('@CARD', '8'), ('@STARS', '3')]
SC['sedan'] = S(C8, 28, 29) + [X(SV, 15)]
SC['extra'] = S(C9, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 13, 14)
SC['grave2'] = S(C9, 11, 12) + [('@CHOICE', 'Expose them|Recruit them|Leave them alone'), BR(0, [X(C9, 15)]), BR(1, [X(C9, 16)]), BR(2, [X(C9, 21)])] + S(C9, 17, 18, 19, 20, 22, 25, 26) + [('@CARD', '9')]
SC['studio'] = S(C10, 15, 16, 17, 18, 0, 1, 2, 3, 5, 6, 7, 8, 10, 11, 12, 13, 14) + [('@CARD', '10')]
SC['sharma_b'] = S(SD, 0, 1)
SC['okafor'] = S(SD, 3, 4, 5, 6, 7) + [('@CHOICE', 'Buy it ($400)|Burn it|Not now'), BR(0, [X(SD, 9), X(SD, 10), X(SD, 11), ('@SET', 'basq=1')]), BR(1, [X(SD, 13), X(SD, 12), X(SD, 14), ('@SET', 'basq=2')]), BR(2, [A('...I need time.')])]
SC['vane3'] = [('@PHONE', 'HARLAN PRICE|Everyone has Bitcoin money now, Austin. Wealth is the power to write reality. Start writing.')] + S(C11, 21, 22, 23, 24, 25, 26, 30)
SC['price2'] = S(C11, 6, 7, 8) + [('@CASH', '-150'), ('@CARD', '11')]
SC['teo_job'] = S(C11, 9) + [A('A package. To the base gate. Do not open it.')]
SC['gate'] = S(C11, 10, 11, 31, 32, 33) + [X(C11, 18), ('@CARD', '12')]
SC['set'] = [('@ROOM', 'set')] + S(EN, 29, 25, 26, 27, 28) + [('@CHOICE', 'Take the throne|Write it yourself|Tear down the set'),
  BR(0, S(EN, 1, 2, 3, 4, 5) + [('@SET', 'end=1')]),
  BR(1, S(EN, 6, 7, 8, 9, 10, 11, 12, 13) + [('@SET', 'end=2')]),
  BR(2, S(EN, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24) + [('@SET', 'end=3')])] + [('@LEAVE', ''), ('@END', '')]
BEATS = [  # kind, where (door fac | spot name), objective, script, arg
 ('DOOR', 2, 'Check on Mr. Sharma at Sharma Spice', 'sharma1', 0),
 ('THIEVES', 1, 'Catch 3 shoplifters at Quick Mart', 'caught3', 3),
 ('DOOR', 2, 'Tell Mr. Sharma what happened', 'sharma2', 0),
 ('DOOR', 3, 'Go see Pandit-ji at the mandir', 'pandit', 0),
 ('DOOR', 8, 'Your first session with Dr. Vane', 'vane1', 0),
 ('DOOR', 226, 'Go home. Get some sleep', 'mom', 0),
 ('SPOT', 'van', 'A van is parked on Bridgeport. Look at it', 'van', 0),
 ('DOOR', 5, "Dr. Anand at the clinic says come in", 'anand', 0),
 ('DOOR', 8, 'Session two with Dr. Vane', 'vane2', 0),
 ('SPOT', 'pole', 'The camera pole across from Quick Mart', 'pole', 0),
 ('DOOR', 11, 'The Basement: the chat wants to meet you (Holo Hits)', 'basement', 0),
 ('DOOR', 3, 'Thursday at the mandir', 'hdl', 0),
 ('DOOR', 10, 'A man at the Fuel Stop wants a word', 'teo', 0),
 ('DOOR', 9, 'A man in a suit waits at Towne Center', 'price', 0),
 ('DOOR', 9, 'Harlan Price has a favor for you', 'envelope', 0),
 ('DOOR', 8, "Take Price's envelope to Dr. Vane", 'deliver', 0),
 ('DOOR', 9, 'Dinner with Dani at Towne Center', 'dani', 0),
 ('SPOT', 'lofts', "Rhett's loft, east of the net cafe", 'loft', 0),
 ('SPOT', 'bus', 'Catch the flight at SeaTac ($100)', 'seatac', 100),
 ('SPOT', 'hotel', 'Ben and Samurai are waiting at the hotel', 'hotel1', 0),
 ('STARS', 0, 'Lose the gray sedan: get the stars down to zero', 'sedan', 0),
 ('SPOT', 'park', 'A masked stranger waits in the park', 'extra', 0),
 ('DOOR', 11, 'Tell Grave what you found', 'grave2', 0),
 ('DOOR', 8, "Dr. Vane's studio: tonight we shoot", 'studio', 0),
 ('DOOR', 2, 'Mr. Sharma wants to tell you something', 'sharma_b', 0),
 ('DOOR', 206, "Mrs. Okafor's house, past the police station", 'okafor', 0),
 ('DOOR', 8, 'Session four with Dr. Vane: money', 'vane3', 0),
 ('DOOR', 9, 'The Ledger collects: Harlan Price', 'price2', 150),
 ('DOOR', 10, 'Teo wants his favor: collect the package', 'teo_job', 0),
 ('DRIVE', 'gate', 'Drive to the base gate on Bridgeport', 'gate', 0),
 ('SPOT', 'set', 'The Set is open. Walk in', 'set', 0),
]
def esc(s): return s.replace('\\', '\\\\').replace('"', '\\"')
def expand(lines):
    out = []
    for w, t in lines:
        if w == '@BR':
            r, body = t; sub = expand(body); out.append(('@IF', '%d,%d' % (r, len(sub)))); out += sub; continue
        if w.startswith('@'): out.append((w, t)); continue
        for ww, tt in split(w, t): out.append((ww, tt))
    return out
def emit(name, lines):
    out = expand(lines)
    s = 'static const SL SC_%s[] = {\n' % name
    for w, t in out: s += '  {"%s", "%s"},\n' % (esc(w), esc(t))
    return s + '  {0, 0}\n};\n'
SC['caught3'] = [A("That's three. Mr. Sharma's going to want to hear this.")]
with open(os.path.join(here, '..', 'source', 'store_story.h'), 'w') as f:
    f.write('/* GENERATED by tools/gen_story.py from tools/say.json - do not edit. The 13 chapters of the GB game as scripts and beats. */\n#pragma once\ntypedef struct { const char *w, *t; } SL;\n')
    for k in list(SC.keys()) + []: f.write(emit(k, SC[k]))
    f.write('typedef struct { int kind, where; const char *obj; const SL *script; int arg; } Beat;\n')
    f.write('enum { BK_DOOR, BK_SPOT, BK_THIEVES, BK_STARS, BK_DRIVE };\nenum { SP_VAN, SP_POLE, SP_LOFTS, SP_BUS, SP_HOTEL, SP_PARK, SP_GATE, SP_SET, SP_N };\n')
    f.write('static const Beat BEATS[] = {\n')
    sp = {'van': 'SP_VAN', 'pole': 'SP_POLE', 'lofts': 'SP_LOFTS', 'bus': 'SP_BUS', 'hotel': 'SP_HOTEL', 'park': 'SP_PARK', 'gate': 'SP_GATE', 'set': 'SP_SET'}
    for kind, where, obj, sc, arg in BEATS:
        w = sp[where] if isinstance(where, str) else str(where)
        f.write(' {BK_%s, %s, "%s", SC_%s, %d},\n' % (kind, w, esc(obj), sc, arg))
    f.write('};\n#define NBEATS (int)(sizeof BEATS / sizeof BEATS[0])\n')
    f.write('static const char *const CH_TITLE[14] = {"THE CONVENIENCE|STORE", "GOING INTO ANALYSIS", "IT GETS WORSE", "THE CONSPIRACY|REVEALED", "FACTIONS FORM", "THE FACTIONS", "DECONSTRUCTING|THE GAME", "ATLANTA", "INTERVENTIONS", "PAID TELEVISION|ACTORS", "THE GAZE AND|THE SCENE", "BITCOIN MILLIONAIRES", "FLOWS OF CAPITAL", "THE [PLACEHOLDER]"};\n')
    f.write('static const char *const CH_QUOTE[14] = {"NOBODY BELONGS HERE.", "\\"I DON\'T KNOW WHAT|I\'M DOING ANYMORE.\\"", "SCRIPTS I DON\'T|REMEMBER AGREEING|TO.", "AND WHO\'S WATCHING?", "THEY JUST KNOW|THEIR ROLE.", "EVERYONE HAS|AN AGENDA.", "MISSION PASSED:|SYSTEM REINFORCED.", "NEW STATE.|SAME SCRIPT.", "NOT TO SAVE ME.|TO PLACE THEIR BET.", "DOES IT MATTER?", "CECI N\'EST PAS MOI.", "WEALTH IS THE POWER|TO WRITE REALITY.", "CONTROL THE FLOW.|CONTROL THE STORY.", "I WANT TO BE|THE WHOLE GAME."};\n')
print('beats', len(BEATS), 'scripts', len(SC))
