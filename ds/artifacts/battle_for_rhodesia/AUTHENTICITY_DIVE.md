# Battle for Rhodesia: authenticity deep dive

Research for WP-7.216, 2026-12-30. Two questions from the owner: what do the "recomp" projects for
*Call of Duty: World at War* contain that a small DS war shooter can copy, and what did pro-Rhodesian
propaganda of 1965-1980 sound, say and look like so the game feels more authentic? The result is the
ranked upgrade list in part 3 (work packages WP-7.217 to WP-7.222 are open for the main items).

Sources are web pages read on 2026-12-30; they are linked per claim. Nothing from any game or from
any period poster, record or film is copied. Facts, numbers and paraphrased rules only, and every new
art, jingle or line of text is written for this game.

**Framing.** Rhodesia was an unrecognised white-minority state. This game is a fictionalised historical
treatment and does not endorse it, its racial policies or the propaganda methods it used. The
propaganda should appear as an object of study inside the game, with its own labels and sources, not
as an unmarked voice.

---

## Part 1 - The "recomp": what the projects actually contain

### 1.1 The named projects

| Project | What it is | What it documents |
|---|---|---|
| [TheBozos/Call_Of_Duty_World_At_War_Recomp](https://github.com/TheBozos/Call_Of_Duty_World_At_War_Recomp) ([notes](https://github.com/TheBozos/Call_Of_Duty_World_At_War_Recomp/blob/main/docs/RECOMP_NOTES.md)) | Static recompilation of *Call of Duty: World at War - Final Fronts* (PS2, SLUS-21746), a **different** game by Rebellion on the Asura engine; 14 levels, no multiplayer folder | Engine and toolchain; style and UI details: mission-end card write vs in-memory checkpoint ("Restart from Checkpoint"); compass with an objective star that leaves the HUD after the tutorial; M1 Garand 8-round clip; "Objective Complete"; "Mission Failed: You were killed by a Grenade"; "Find cover before taking more damage"; console vocabulary `MissionCutscene, Checkpoint, Respawn, Restart`; difficulty names Regular, Veteran, Easy, Hardened; 30 fps game clock; pitch clamp about 1.3 rad |
| [yassinsolim/waw-recomp](https://github.com/yassinsolim/waw-recomp) ([bring-up log](https://github.com/yassinsolim/waw-recomp/blob/main/docs/WAW-BRINGUP.md)) | Static recompilation of the Xbox 360 *World at War* (Treyarch) for Android; runtime and port log; no game data | FOV `cg_fov` 65 on a 4:3 screen; ADS blends the weapon's own zoom FOV and slows turn rate by the zoom ratio; **HUD ammo counter semantics**: ticks for rounds loaded, number for rounds carried, hidden until the first shot; grenades 4; crouch eye height 99.6 to 79.6; autosaves `AUTOSAVE_LEVELSTART` and `AUTOSAVE_AUTOSAVE`, Resume returns to the checkpoint; measured HUD strings ("Press & hold X ...", "Checkpoint reached!") |
| [ElJaviLuki/COD_WAW_DS](https://github.com/ElJaviLuki/COD_WAW_DS) | Asset dump of the DS game (also the look reference for WP-7.214); reversed names only | `MAV.txt` lists per-faction animation and sound events, so the DS game itself implemented: aim down sights (`base_c_aim`, `Aimdown`, `Aimfire`), last stand, crouch/prone, grenade toss, melee, reload, per-faction fire/reload/death sets, radar HUD art, stat screens. No numbers |
| [AryaBlue/CoD-RE](https://github.com/AryaBlue/CoD-RE) ([notes index](https://github.com/AryaBlue/CoD-RE/blob/main/NOTES.md)) | Plaintext reverse-engineering notes for several Call of Duty titles, with `[V]` verified / `[M]` measured / `[I]` inferred marks and no game files | The **quantified** source for *World at War* (T4): [weapons and economy](https://github.com/AryaBlue/CoD-RE/blob/main/games/t4-waw/notes/zombies/nacht_weapons_economy.md), [hits and damage](https://github.com/AryaBlue/CoD-RE/blob/main/games/t4-waw/notes/engine/hits_damage.md), [viewmodel](https://github.com/AryaBlue/CoD-RE/blob/main/games/t4-waw/notes/engine/viewmodel.md), [effects and sound](https://github.com/AryaBlue/CoD-RE/blob/main/games/t4-waw/notes/engine/effects_sound.md), [movement](https://github.com/AryaBlue/CoD-RE/blob/main/games/t4-waw/notes/engine/pmove.md), [Nacht AI](https://github.com/AryaBlue/CoD-RE/blob/main/games/t4-waw/notes/zombies/nacht_ai.md) |

Short answer: the recomp projects are engine and port logs. They give the **flow and UI conventions**
(checkpoint saves, objective star, ammo counter as ticks, "Checkpoint reached!", ADS zoom, 30 fps).
The **numbers** come from the CoD-RE notes for the same game.

### 1.2 Numbers worth copying

**Weapon spread model** (CoD-RE, T4 notes, combining rule marked `[I]`):
hip cone = `min + (max - min) * aimSpreadScale`; the scale rises by `fireAdd` per shot, `moveAdd` times
move speed while moving, `turnAdd` times turn rate, and decays at `decayRate` per second; aiming blends
the cone to `adsSpread`; the shot goes to a random point inside the cone.
Colt pistol: hip 3 deg min / 6 deg max, decay 4, fireAdd 1, moveAdd 4.5, **adsSpread 0.2 deg**, ADS
0.245 s in / 0.25 s out. Kar98k bolt rifle: hip 8/10 deg, decay 5, fireAdd 1, moveAdd 5, **adsSpread
0.05 deg**, ADS 0.2/0.4 s. Lesson: hip fire is a panic cone, aiming is marksmanship.

**Damage falloff and hit zones** (CoD-RE `hits_damage.md`, weapon table):
full `damage` out to `maxDamageRange`, linear down to `minDamage` at `minDamageRange`, flat after; a
per-part multiplier by hit location (head x2.7 to x4 for most weapons, scoped rifle x10, shotguns x1,
explosives x0; hitting the weapon x0). Examples: M1 Garand 68 to 50 (10.2 to 24 m), Thompson 120 to 80
(8 to 18 m), MP40 100 to 60, MG42 130 to 90, bolt rifle 100 to 80. Shotguns fire 8 pellets with full
falloff. Pistol 20 flat. No weapon uses burst fire; empty and partial reloads differ (Garand en-bloc:
1.6 s empty vs 3.4 s partial).

**Player health and recovery** (CoD-RE): max 100 HP; melee damage x0.4; a hit that would leave 1 HP or
less leaves 2 HP and opens a short invulnerability window; regular difficulty has a 2.4 s regen delay,
Hardened and Veteran 1.2 s; at or below the "very hurt" cut-off (20% / 30% / 50% of max by difficulty)
the red overlay flashes and health climbs 10% of max every 0.05 s only after delay + 5 s.

**Movement** (CoD-RE `pmove.md`, all verified defaults): run 190 u/s, sprint x1.5 (285) with a 4 s
meter, 1 s minimum start and refill, must release and press again to sprint; stance speed x0.65
crouched, x0.15 prone; backward x0.7; strafe x0.8; strafe while sprinting x0.667; acceleration 9
(stand) / 12 (crouch) / 19 (prone); stance change 200 ms crouch-stand, 400 ms prone-crouch; jump
height 39. No lean mechanic in this data.

**Sound** (CoD-RE `effects_sound.md`): per-weapon slots `fire`, `fire_plr`, `emptyFire`, `reload`
(mag out / mag in / charge), `rechamber`, `meleeSwipe`, `meleeHit`; timings come from animation
notetracks and are rescaled to the reload time; the impact table has 16 weapon rows x 31 surface types
plus **four flesh columns** (body non-fatal, body fatal, head non-fatal, head fatal); tracers are a
global 1 in 5 bullets, not per weapon.

**HUD and flow** (TheBozos, waw-recomp, CoD-RE): ticks in the clip and a number for reserve, hidden
until the first shot; "Checkpoint reached!"; "Objective Complete"; "Find cover before taking more
damage" on the easiest difficulty only; checkpoint kept in memory, card write at mission end;
"Checkpoint, Respawn, Restart".

**Attackers rule chain** (CoD-RE Nacht, zombies): pick one of the 3 closest entrances, 3 attack spots
per opening, one board per tear animation, chase goal refreshed every 0.1 s, retarget every 1-3 s,
melee 64 units, 30 s stuck failsafe. This is the "push of attackers" template for a camp assault
mission, not campaign squad AI.

### 1.3 What the docs do not contain

- WaW **campaign** squad AI numbers (bounding, suppressive fire, flanking, grenade AI, sight or
  hearing radii). The cover/suppression function names found come from later titles (IW8/IW9), not
  T4; treat them as design ideas only.
- **Recoil and view kick** numbers for T4 (the notes have them for Black Ops 2 only), and no oscillating
  aim sway; only viewmodel stance offsets (stand / ducked / prone / sprint) and move rates.
- Campaign checkpoint trigger rules and mission scripts (the notes deliberately omit script bodies).
- The DS game's own parameters: that repo has asset names only.

### 1.4 Licence limits

| Repo | Licence | Use |
|---|---|---|
| TheBozos recomp | MIT for repo files | Findings only; no game files; the PS2 disc is needed to run it |
| yassinsolim/waw-recomp | GPL-3.0-only | Findings only; it ships no game code or data |
| ElJaviLuki/COD_WAW_DS | no licence file | Contains Activision assets; observe only, copy nothing |
| AryaBlue/CoD-RE | GPL-3.0 | Notes are scrubbed numbers and paraphrased rules; cite, do not copy text wholesale |

We copy **rules and constants**, not code, assets, sounds or art from any of them.

---

## Part 2 - Pro-Rhodesian propaganda, 1965-1980

### 2.1 Who made it and where it appeared

- **Ministry of Information, Immigration and Tourism** (MOIIT), Causeway, Salisbury. Masthead line
  on its pamphlets: "Published by Ministry of Information, Immigration and Tourism, P.O. Box 8232,
  Causeway, Salisbury, Rhodesia, for distribution at home and abroad. Printed by the Government
  Printer, Salisbury." ([No Hide-Out, Oct 1966](https://rhodesiansecurityforces.com/pdf/NO-HIDE-OUT.pdf))
- **Rhodesian Commentary**: first issue January 1966, fortnightly, 8 pages, blue banner until
  December 1968 then green to match the new flag, monthly from November 1975, last issue December
  1975; renamed **Focus on Rhodesia** in 1976 and ran to 1979; over 275 issues ([rhodesia.me.uk](https://www.rhodesia.me.uk/rhodesian-commentary)).
- **Pamphlets**: *Rhodesia's Case for Independence* (Oct 1965), *Rhodesia in the Context of Africa*
  (June 1966), *No Hide-Out* (Oct 1966), *Anatomy of Terror* (Jan 1974), *Red for Danger*, *Massacre
  of the Innocents* (1978) ([Wikipedia: Propaganda in the Rhodesian Bush War](https://en.wikipedia.org/wiki/Propaganda_in_the_Rhodesian_Bush_War)).
- **Overseas posts and mail**: Rhodesian Information Office, Washington, opened February 1966,
  registered under the US Foreign Agents Registration Act; Rhodesia House, London; government-funded
  **propaganda aerogrammes** for the public to post abroad ([psywarrior.com](https://www.psywarrior.com/RhodesiaPSYOP.html), [Rhodesian Study Circle](https://www.rhodesianstudycircle.org.uk/wp-content/uploads/2019/11/09.12.03-Propaganda-Aerogrammes-of-Rhodesia.pdf)).
- **Press**: pro-government *Rhodesia Herald* and *Bulawayo Chronicle*; the fortnightly *African
  Times* aimed at African readers (claimed 350,000 copies read by 1970).
- **Radio, Rhodesian Broadcasting Corporation (RBC)**: on-air formula "This is the Rhodesian
  Broadcasting Corporation" ([rhodesia.me.uk/rbc](https://www.rhodesia.me.uk/rbc)). General Service
  in English and an African Service / Radio 2 in Shona and Ndebele. Programme titles: *Music at
  Sundowner Time* (early evening), *Making for Midnight* (late night, a 1977 recording survives),
  Radio Jacaranda's *The Now Sound*, *Jacaranda Jukebox*, *Saturday Scene*; Radio Rhodesia breakfast
  radio with a 6 a.m. ident giving the meter band and wavelength, "Six-thirty - get up up up up
  up!" and a slot welcoming new immigrants by name ([Wikipedia: Leslie Sullivan](https://en.wikipedia.org/wiki/Leslie_Sullivan),
  [Morning Mirror](https://morningmirror.africanherd.com/mirrors/mirror466.htm)). Sponsors ran record
  shows (*Gallo Chartbusters Saturday Show*, *Lyons Maid "Hits of the Week"*, 1976).
  Black announcers were told to call guerrillas "terrorists" and "armed thugs, criminals bent on
  taking Africa back to another age, when it was known as the Dark Continent" (Frederikse 1982, quoted
  in a [UCT thesis](https://open.uct.ac.za/server/api/core/bitstreams/461d3cb9-674e-483d-a4f2-e0e1dc7d3165/content)).
- **Television and film**: Rhodesia Television from 15 November 1960 (Salisbury), taken under
  government control by the end of 1964; the vocal national anthem played at closedown about 11 p.m.
  Newsreel series *This is Rhodesia*; films *Face of Rhodesia* (1974, 18 min), *Fifty Years* (1973),
  *What A Time* (1978), *Rhodesia Unafraid* (1978, Army chaplain Capt. Stan Hannan, under the
  propaganda effort called Operation Springboard) ([colonialfilm.org.uk](http://www.colonialfilm.org.uk/node/371),
  [UGA Russell Library](https://sclfind.libs.uga.edu/sclfind/view?docId=ead%2FRBRL232SHR.xml)).
  **Mobile film units** ran into war zones for "hearts and minds", and cameras were banned from
  Protected Villages ([Fifty Years of Film-Making in Zimbabwe](https://cls.sites.mtu.edu/film-africa/2003/11/14/fifty-years-of-film-making-in-zimbabwe)).
- **National anthem**: "Rise, O Voices of Rhodesia", adopted 1974, set to Beethoven's Ode to Joy.

### 2.2 Slogans and phrases (with dates)

| Phrase | Where and when |
|---|---|
| **"Forward Rhodesia"** | Called the country's official slogan by the New York Times, 25 March 1966 |
| **"Support Rhodesia"** | Car stickers from Rhodesia House, London, about October 1965; later a bumper sticker from the Washington office |
| **"not in a thousand years"** | Ian Smith, Salisbury press conference, 20 March 1976: "I don't believe in black majority rule ever in Rhodesia, not in a thousand years." |
| **"Jewel of Africa"** | Used by a Department of Information pamphlet author (Richard Haw), quoted in the *Journal of Imperial and Commonwealth History* (2023) |
| **"the happiest Africans in the world"** | Smith's stock claim (NYT, 13 May 1977) |
| **"countries to the north of us"** | Constant official euphemism for black-ruled Africa |
| **"Be A Man Among Men"** | Rhodesian Army recruitment poster ([rhodesianservices.org](https://www.rhodesianservices.org/posters.htm)) |
| **"Terrorism Stops Here"** | Set of six Army recruitment posters |
| **"a service career in the sun"** | 1976 newspaper ads abroad, P.O. Box 44262, Linden, Salisbury (NYT, 25 July 1976) |
| **"Rhodesia is super"** | National Tourist Board campaign aimed at South Africa, from January 1977 |
| **"There's never been a better time to see Rhodesia"** | Tourism jingle in South African cinema and TV ads; the campaign ended February 1979 |
| **"Your tongue could pull a trigger" / "What you've just said may blow up a truck" / "An open mouth makes a big target" / "Is your conversation killing?" / "Think about national security. Don't talk about it."** | Self-censorship sticker campaign, start of 1976 (Robin Wright, "Propaganda: The Other Rhodesian War", 17 May 1976) |
| **"mad-dog communist terrorists"** | 1976 government leaflets (MSU African Activist Archive) |

### 2.3 Themes, vocabulary and institutions

- **Official term for the enemy**: "terrorists", shortened in forces slang to **"terrs"** and **"Charlie
  Tango"** (radio speak), **"floppies"** (from how they fall when hit), **"bombshell"** (scatter on
  contact), **"hot extraction"**, **"casevac"** (blue smoke), **"sticks"** (4-man teams), **"stops"**,
  **"land tail"**, **"Sunray"** (commander), **"crow"/"blue job"** (air force), **"troopie"**
  ([DSAE](https://dsae.co.za/entry/terr/e07114), [Cocks, *Fireforce* glossary](https://archive.org/stream/fireforce-rhodesian/vdoc.pub_fireforce-one-mans-war-in-the-rhodesian-light-infantry_djvu.txt)).
- **Pseudo operations**: captured "turned" guerrillas working for the Selous Scouts (formed February
  1973; osprey crest; motto *pamwe chete*, "forward together"; brown beret; training at Wafa Wafa on
  Lake Kariba) ([Rand R-3998](https://www.rand.org/content/dam/rand/pubs/reports/2005/R3998.pdf), [theselousscouts.com](https://www.theselousscouts.com/history.php)).
- **Protected Villages**: Operation Overload announced 25 July 1974 moved 49,960 people into 21
  protected villages in Chiweshe in six weeks; official framing: "havens of safety welcomed by the
  local people", to "deprive terrorists of their vital contact with the civilian population"
  ([MSU African Activist Archive](https://africanactivist.msu.edu/recordFiles/210-849-30476/al.sff.document.af000181.pdf)).
- **"Hearts and minds"** was used by the Rhodesians themselves in Ministry of Information memos.
- **The Green Leader broadcast**, 19 October 1978 (Operation Gatling, Lusaka raid): strike leader
  Squadron Leader Chris Dixon, No. 5 Squadron Canberra, callsign **Green Leader**, spoke to Lusaka
  Tower: "We are attacking the terrorist base at Westlands Farm at this time. This attack is against
  Rhodesian dissidents and not against Zambia. Rhodesia has no quarrel, repeat no quarrel, with Zambia
  or her security forces...". The cockpit recording was broadcast by the RBC on 22 October 1978 and
  became the government's most effective radio propaganda of the war. A Kenya Airways captain asked
  who had priority; Lusaka tower answered: "Well, I think the Rhodesians do at this time."
  ([Wikipedia: Operation Gatling](https://en.wikipedia.org/wiki/Operation_Gatling)).
- **Censorship**: imposed 11 November 1965 (UDI); February 1966 the *Herald* and *Chronicle* printed
  blank white spaces where the censor had cut copy, and the government made the blank spaces an
  offence themselves; Law and Order (Maintenance) Act wording against "alarm and despondency";
  D-notices April 1976; January 1978 rules made official statements the only legal source for war
  news ([NYT, 10 Feb 1966](https://www.nytimes.com/1966/02/10/archives/strict-censorship-defied-in-rhodesia.html),
  [NYT, 8 Jan 1978](https://www.nytimes.com/1978/01/08/archives/rhodesia-imposes-strict-news-censorship-rules.html)).

### 2.4 Music and radio sound

- Real period titles, useful as programme names or archive entries only: Clem Tholet, "Rhodesians
  Never Die" (1973); John Edmond, "The U.D.I. Song" (1966) and the *Troopiesongs* albums (1976-1979),
  "The Green Leader Theme"; unit songs "The Saints" and "The Incredibles" (RLI), "Sweet Banana"
  (Rhodesian African Rifles), "Let's Have a Hooley" (Selous Scouts); the national anthem.
- The game's existing original brass-band march and pipe-band tune fit the period idiom already
  (regimental bands, pipe bands). Suggested framing: label them as RBC programming (e.g. *Music at
  Sundowner Time*, *Making for Midnight*, *Radio Jacaranda*) with original jingles and a station ident.
- Do **not** reproduce any of the real recordings, lyrics, record sleeves or the Green Leader cockpit
  audio.

### 2.5 Corrections to the current game text

- **"The Saints" and "The Incredibles" are RLI nicknames**, not SAS. Our game has "C Squadron" right;
  keep the SAS identity to sand beret, blue stable belt, 4-man callsigns, C Squadron (Rhodesian) SAS
  from 1962, renamed 1 (Rhodesian) SAS Regiment in June 1978, Kabrit barracks in 1979.
- **"DUSTOFF INBOUND"** in the default extraction beat is a US Vietnam-era term. Use **"casevac"** or
  "hot extraction" and the blue smoke signal instead.
- **"Flame Lily"** is not a documented operation codename or slogan. It is fine as a decorative motif,
  not as a quoted period term.
- **"Rhodesian Record"** is not a verified publication title. Use *Rhodesian Commentary* / *Focus on
  Rhodesia* for a real title, or a clearly fictional masthead.
- **"mujibha"** is reported in a counter-insurgency case study as young guerrilla supporters and
  messengers ("eyes and ears", the bush telegraph), not as a generic term for fighters; use it
  sparingly and only in village context.
- The game's current radio speakers (Squad, C Squadron, Command, Exfil) are a good base: let
  **Command** speak in the official language ("terrorists") and the **squad** in forces slang
  ("terrs", "floppies", "Charlie Tango"), so the gap between the two is visible.

### 2.6 Ethics and copyright rules for this pass

1. Keep the non-endorsement line visible inside the game (title or pause credits) and in the store
   text, not only in the README.
2. Label propaganda as propaganda inside the game: an "official line" block next to "the record" block,
   with dates and source names.
3. Original art only in a period idiom: yellow "RHODESIA" lettering, green-white-green, flame lily,
   bold plain type, brush-stroke camo. No scans of posters, record sleeves, photographs, film frames
   or insignia artwork.
4. Original music and jingles only; quote titles and dates, never lyrics or recordings.
5. Show the cost and the failure of the propaganda where documented: Split-Shot leaflets backfired;
   protected villages were forced resettlement; censorship hid losses; the Green Leader broadcast was a
   media operation. Do not turn atrocity propaganda into spectacle.
6. No racial dehumanisation as unmarked narrative voice; where period quotes use it (RBC
   instructions), frame it as a quoted document with its source.

---

## Part 3 - Upgrade list

Sizes: S about one sitting, M one session with a build, L a larger feature. "Where" names the files
the change would touch. Items A come from the recomp / CoD-RE study; items B from the propaganda and
period-detail study.

### A. Combat feel and survival (from the recomp notes)

**A1. Two-cone spread model (hip vs aimed)** - M - WP-7.219
Give each weapon a hip cone min/max in degrees, an `adsSpread` (0.05 deg bolt rifle, 0.2 deg SMG and
pistol), a per-shot add, a move add, a turn add and a decay per second. Hip fire becomes a 3-10 deg
cone, aiming collapses it to a fraction of a degree; moving and turning widen it; waiting narrows it.
Weapons now: `spread` 6 (R1), 15 (MAG), 14 (AM-180), 12 (AK). Where: `main.c` shot and accuracy path,
`nrrhodesia.js` weapon defaults and validator. Check: probe logs the cone before and after a burst and
while moving.

**A2. Range falloff and hit-location multipliers** - M - WP-7.219
Damage full to `maxDamageRange`, linear down to `minDamage` at `minDamageRange`, flat after; multiply
by hit zone (head x2.7-3.5, torso x1, limbs below 1, shotgun pellets x1, explosions no head bonus).
Examples to copy in spirit: rifle 68 to 50 over 10-24 m, SMG 120 to 80 over 8-18 m. Our R1 28 and MAG
22 become near/far values for the scale of a 60 m DS map. Where: `main.c` hit tests (head height vs
body), `nrrhodesia.js` weapon fields and editor labels.

**A3. Aim and reload timings with sound stages** - S - WP-7.219
ADS time 0.2-0.4 s by weapon; aiming slows the turn rate by the zoom ratio (measured 0.9063 zoom
factor, about 0.73 in tighter sights); reload plays 3 timed stages (mag out, mag in, charge/bolt) with
the audio locked to the reload length; empty reload differs from partial. Where: `main.c` viewmodel,
audio header via `build_rhodesia_audio.py`.

**A4. Survival rules from the CoD-RE table** - S - WP-7.220
100 HP; regen delay 2.4 s on Regular, 1.2 s on Hardened and Veteran; below 20/30/50% max HP a 5 s
long regen (10% of max per 0.05 s); a hit that would leave 1 HP or less leaves 2 HP plus a short
invulnerability window; melee x0.4. The game already has RECRUIT / REGULAR / VETERAN; keep the names
and map the numbers onto them.

**A5. Stance, acceleration and sprint meter** - M - WP-7.220
Speed x1.0 stand, x0.65 crouch, x0.15 prone; backward x0.7, strafe x0.8; acceleration 9 / 12 / 19 by
stance; sprint x1.5 with a 4 s meter (1 s minimum start, refills, release and press again to sprint);
strafing while sprinting x0.667; crouch-stand change 200 ms. Where: `main.c` `step_player`.

**A6. Layered weapon audio and the four-column impact table** - M - WG-7.219
Per-weapon fire (enemy/third-person variant), empty click, reload stages, rechamber; impact sounds
split by fatal vs non-fatal and body vs head; own tracers on 1 in 5 shots (enemy tracers already
exist). Adds real sounds to `build_rhodesia_audio.py`, so the ROM data block grows a little (now
965,760 B of 1,048,576 B).

**A7. Grenade counter-play** - S (small) - WP-7.221 or later
Keep the enemy grenade throw and the HUD "GRENADE!" flash; add a direction marker on the radar bezel
for a live grenade and an interact option to throw it back (DS game had toss and pickup events). Add
a small grenade count to the HUD if the player gets grenades.

**A8. HUD and flow details (low priority)** - S
Ammo as ticks in the clip plus a number for reserve (partly there), "Checkpoint reached!" banner,
objective star on the compass strip, "Checkpoint, Respawn, Restart" wording on the pause card. Small
polish only.

### B. Propaganda and period authenticity

**B1. Pamphlet briefing cards: "THE OFFICIAL LINE" vs "THE RECORD"** - M - WP-7.217
Restyle the loading/briefing card as a Ministry of Information publication: masthead line
(*RHODESIAN COMMENTARY*, blue banner before December 1968 and green after; *FOCUS ON RHODESIA* from
1976), the address block ("Published by Ministry of Information, Immigration and Tourism, P.O. Box
8232, Causeway, Salisbury, Rhodesia"), the mission brief under **THE OFFICIAL LINE**, and the
historical note under **THE RECORD** with its source. Original typesetting, no copied covers. Where:
HUD text in `main.c`, briefing text in `nrrhodesia.js`.

**B2. RBC radio framing: ident, jingles, programme names** - M - WP-7.217
Title boot and loading card: "This is the Rhodesian Broadcasting Corporation" over a tuning static
burst; name the music slots after RBC programmes (*Music at Sundowner Time* for the march, *Making
for Midnight* for the night mission, *Radio Jacaranda* for the pop-flavoured one); add an original
5-second station jingle and a closedown chime. Real titles only; all melodies are original. Where:
`build_rhodesia_audio.py`, `main.c` title/loading HUD.

**B3. In-world stickers and posters** - M - WP-7.217
Flat signage quads on walls, vehicles and LZ huts using documented short lines, original plain-text
art: "Support Rhodesia" on a truck bumper; self-censorship stickers in the canteen/wall ("Your tongue
could pull a trigger", "An open mouth makes a big target", "What you've just said may blow up a
truck"); recruitment pastiche ("Be A Man Among Men", "Terrorism Stops Here", "A service career in
the sun"); tourism poster pastiche with bold yellow "RHODESIA", flame lily and "Rhodesia is super".
Where: `main.c` prop meshes/textures, `nrrhodesia.js` mission scenery.

**B4. Radio voice procedure and two vocabularies** - S - WP-7.218
Rewrite the default radio beats in clipped Rhodesian voice procedure: "Three One Charlie, this is
Three Zero... Roger... Stand by for Sunray... Sunray, this is Three One Charlie... Copied?";
"romeo victor", "alpha sierra papa", "on the tracks", "hot extraction", "casevac", "sticks", "stops",
"Charlie Tango", "terrs", "floppies", "bombshell". Command uses official wording, the squad uses
slang. Replace "DUSTOFF INBOUND. HOLD THE LZ." with a casevac line. Limits: 39 characters per beat,
12 beats, 4 speakers. Where: `nrrhodesia.js` default script and mission beats.

**B5. Green Leader-style broadcast for OP GATLING** - S - WP-7.218
OP GATLING is the October 1978 Zambia raid (Mkushi and Lusaka), the operation of the Green Leader
exchange. Put a short paraphrased version on the mission briefing as a typed radio call from "Green
Leader" to Lusaka Tower, with the RBC broadcast date (22 October 1978) and the Lusaka tower reply as
the second line. Paraphrase, do not paste the full transcript or the recording. Where:
`nrrhodesia.js` briefing/typed call, `main.c` typing effect already exists.

**B6. Fireforce air support rework** - L - WP-7.221
Turn the airstrike bar and scripted air strike into the Fireforce system: K-car (Alouette III with
20 mm) marks the target and orbits at 800 ft, G-cars drop 4-man stops with twin .303, Cessna Lynx does
the strike run, Dakota "Paradak" drops 20 paras; Stop One/Two/Three and Yellow callsigns; stops
dropped counter-clockwise; smoke colours white = contact, blue = casevac, orange = radio failure. Add
a touch call-out checklist from the 1977 Tactical Aide Handbook (grid reference, OP callsign, number
of CTs, position and direction, escape routes, LZ/DZ) with a bonus for a complete, correct call.
Where: `main.c` airstrike flow and HUD, `nrrhodesia.js` mission scripts.

**B7. Propaganda archive with dated sources and critical notes** - M - WP-7.222
One card per won mission in the existing archive screen: the official line vs the record, a real
dated slogan or publication, a source name, and the outcome (Operation Overload and the protected
villages, the 1976 leaflet campaign and Split-Shot backfire, the 1966 blank spaces in the Herald and
Chronicle, the Green Leader broadcast). Add a Sources page and the non-endorsement line.

**B8. Unit-name and badge correction pass** - S - WP-7.222
Fix and record: C Squadron (Rhodesian) SAS 1962 to June 1978, then 1 (Rhodesian) SAS; sand beret,
blue stable belt, 4-man callsigns; RLI = "The Saints"/"The Incredibles", cheetah mascot, green beret;
Rhodesian African Rifles; Selous Scouts = osprey crest, *pamwe chete*, brown beret; BSAP Support
Unit lettered companies (Golf etc.). Remove any "Flame Lily" codename or "Rhodesian Record" title.
Where: README, mission notes, archive text.

**B9. Vehicle and aircraft markings** - S - part of B3 / B6
Stop numbers on the G-car door, "Yellow One" nose art, MAG stock name ("Maggy"), the white DZ smoke
generator. Pure texture work on existing meshes.

**B10. In-game non-endorsement and sources screen** - S - WP-7.217
Title footer line and a sources/credits page reachable from the title or pause: "A fictionalised
historical treatment. It does not endorse Rhodesia or its propaganda. Sources are listed for study."
Where: `main.c` title/pause/archive HUD.

### C. Suggested order

1. **Phase 1, look and sound (low risk):** B1, B2, B4, B5, B8, B10, then B3 and B9.
2. **Phase 2, combat feel (numbers from part 1):** A1, A2, A3, A4, A5; then A6.
3. **Phase 3, larger features:** B6 (Fireforce), B7 (archive), A7; then the older backlog (QTE touch
   moments, comic-panel briefing art, drivable vehicles).

### D. Source index

- Recomp and reverse-engineering: TheBozos `Call_Of_Duty_World_At_War_Recomp` `docs/RECOMP_NOTES.md`;
  yassinsolim `waw-recomp` `docs/WAW-BRINGUP.md` and `docs/gameplay.md`; ElJaviLuki `COD_WAW_DS`
  `MAV.txt`; AryaBlue `CoD-RE` `games/t4-waw/notes/` (weapons, hits, viewmodel, effects/sound, pmove,
  zombies/nacht, nacht_ai, nacht_round_flow).
- Propaganda: *Rhodesian Commentary* archive (rhodesia.me.uk); "No Hide-Out" and "Anatomy of Terror"
  scans; MSU African Activist Archive "Rhodesia: The Propaganda War"; Wikipedia "Propaganda in the
  Rhodesian Bush War", "Operation Gatling", "Rhodesian Special Air Service", "Rhodesian Light
  Infantry", "Rhodesian Television", "Leslie Sullivan", "Rhodesians Never Die", "The U.D.I. Song";
  NYT archive items of 25 Mar 1966, 10 and 13 Feb 1966, 30 Sep 1969, 12 Jan 1977, 13 May 1977,
  25 Jul 1976, 8 Jan 1978, 28 Feb 1979, 10 Apr 2018; Robin Wright, "Propaganda: The Other Rhodesian
  War" (17 May 1976); *Journal of Imperial and Commonwealth History* (2023) on the Department of
  Information; colonialfilm.org.uk entries; UGA Russell Library RBRL232SHR; the Rhodesian Study Circle
  aerogramme chapter; `psywarrior.com/RhodesiaPSYOP.html`; "Rhodesian Conflict 1972-1979" thesis.
- Period detail: J.R.T. Wood "Fire Force" (rhodesia.nl/firefor2.htm); therli.com Fireforce pages;
  Cocks, *Fireforce*; Rand R-3998; the 1977 Rhodesia Tactical Aide Handbook; "Top Secret War";
  rhodesianforces.org Operation Uric; Rhodesian Air Force operations site; DSAE "terr"; Rhodesian
  weapons list (Wikipedia); csqnsas.com and therhodesiansas.com for SAS detail; breachbangclear.com
  and SOFREP SAS/Fireforce articles; theselousscouts.com; megacamo and KommandoPost camouflage
  references.
